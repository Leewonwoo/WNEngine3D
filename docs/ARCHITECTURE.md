# 렌더링 아키텍처

## 목표와 비목표

WNEgine은 범용 상용 엔진이 아니라 DX12 렌더링 원리와 문제 해결 능력을 증명하는 작은 렌더러입니다. 첫 완성판은 데스크톱 Windows, 단일 Direct Queue, 제한된 방향광/점광원, 한 개의 데모 씬을 대상으로 합니다. 에디터, 네트워크, 물리, 스크립팅 시스템은 범위 밖입니다.

## 좌표와 수학 규약

M1에서 아래 규약을 코드와 셰이더 양쪽에 고정하고 단위 테스트/기준점으로 검증합니다.

- 왼손 좌표계: +X 오른쪽, +Y 위, +Z 앞
- NDC depth: 0..1
- 벡터/행렬 곱셈 순서와 HLSL `row_major` 사용 여부를 한 방식으로 통일
- CPU의 변환 순서와 HLSL 입력 계약을 `ShaderInterop` 구조체에 명시
- 모든 상수 버퍼 크기를 256바이트 경계에 맞춤

## 렌더 패스

```text
Scene update / culling
        │
        ├─ Shadow pass: DSV write
        │       └─ transition DEPTH_WRITE → PIXEL_SHADER_RESOURCE
        │
        ├─ Forward opaque PBR: HDR RTV + main DSV
        │       └─ consumes shadow map, material textures, frame/object constants
        │
        └─ Post-process
                ├─ bloom downsample/upsample
                └─ tone map → swap-chain RTV → PRESENT
```

패스는 자신의 입력, 출력, clear/load 정책과 필요한 resource state를 선언합니다. 초기에는 상태 전환을 명시적으로 기록해 학습과 디버깅 가능성을 우선하고, 실제 중복이 측정된 뒤에만 작은 Render Graph로 일반화합니다.

## Forward 선택 이유

첫 데모는 광원 수가 적고 PBR, 그림자, 투명 효과를 명확하게 설명하는 것이 목표입니다. Forward는 G-buffer 대역폭과 메모리 사용량이 없고, MSAA/투명 재질 경로가 단순하며, 패스 데이터 흐름을 추적하기 쉽습니다.

Deferred 또는 Forward+ 전환 조건은 다음과 같습니다.

- 화면에 영향을 주는 동적 광원이 수십 개 이상이고 광원 루프가 GPU 병목임을 timestamp/PIX로 확인
- G-buffer 기반 화면 공간 효과가 프로젝트 핵심이 됨
- overdraw와 재질 셰이딩 비용이 깊이 pre-pass만으로 해결되지 않음

즉, 유행이 아니라 데모의 워크로드와 측정값으로 경로를 선택합니다.

## 프레임과 리소스 수명

- Swap Chain buffer 수와 동일한 `FrameContext`를 사용합니다.
- 각 프레임은 Command Allocator, fence value, 동적 상수 버퍼 구간을 소유합니다.
- GPU fence가 완료되기 전에는 allocator와 upload memory를 재사용하지 않습니다.
- 영구 texture/mesh와 프레임 임시 render target의 소유권을 분리합니다.
- Resize/Shutdown은 GPU idle을 보장한 뒤 back buffer와 크기 종속 리소스를 다시 만듭니다.

현재 M0 코드는 위 원칙의 최소 형태입니다. M1에서 `D3D12Context`를 Device/CommandQueue/SwapChain/FrameContext로 분리하되, 실제 책임이 생기기 전에는 추상 계층을 추가하지 않습니다.

## Descriptor 전략

- RTV/DSV는 CPU-only heap에서 수명 동안 고정합니다.
- CBV/SRV/UAV는 shader-visible 전역 heap 하나에서 관리합니다.
- 영구 descriptor는 free-list, 프레임 임시 descriptor는 fence로 보호되는 linear range를 사용합니다.
- descriptor index는 디버그 이름과 소유 리소스를 추적해 dangling descriptor를 진단합니다.

## 디버깅과 관측성

- Debug 빌드는 D3D12 Debug Layer와 DXGI debug factory를 켭니다.
- 모든 주요 GPU 구간에 PIX event를 추가합니다.
- GPU timestamp query는 프레임 전체와 각 render pass를 측정합니다.
- CPU는 고해상도 타이머로 update, submission, present 구간을 분리합니다.
- Debug View: albedo, normal, roughness, metallic, N·L, shadow factor, HDR luminance.

GPU 오류가 발생하면 결과 화면보다 먼저 Info Queue 메시지, resource state, descriptor lifetime, fence ownership을 확인합니다.
