# WNEgine

DirectX 12의 렌더링 파이프라인을 직접 설계하고 검증하기 위한 Windows 3D 렌더러입니다. 포트폴리오의 중심은 기능 수가 아니라 **PBR + Shadow Mapping + HDR 후처리** 세 기능의 구현 품질, 디버깅 과정, 측정 가능한 성능 개선입니다.

## 현재 상태

- [x] Win32 창과 DPI 대응
- [x] DX12 디버그 레이어와 고성능 어댑터 선택(WARP 폴백)
- [x] 더블 버퍼 스왑체인, RTV, 커맨드 큐/리스트, 펜스 동기화
- [x] 창 리사이즈와 기본 프레임 렌더링
- [x] x64 Debug/Release 빌드 및 GitHub Actions 구성
- [ ] 삼각형, 깊이 버퍼, 카메라와 좌표 변환
- [ ] 메시·텍스처 로딩과 재질 시스템
- [ ] Cook-Torrance PBR
- [ ] 방향광 Shadow Mapping
- [ ] HDR, Bloom, Tone Mapping
- [ ] GPU 타임스탬프와 프레임 통계 UI

전체 완료 기준과 순서는 [로드맵](docs/ROADMAP.md)에 있습니다.

## 빌드

필수 환경:

- Windows 10 20H1 이상
- Visual Studio 2019 이상
- `C++를 사용한 데스크톱 개발` 워크로드
- Windows 10 SDK 10.0.19041 이상

`WNEgine.sln`을 열고 `x64 / Debug`로 빌드합니다. 현재 단계에는 외부 패키지가 없습니다. 명령줄에서는 다음처럼 빌드할 수 있습니다.

```powershell
msbuild WNEgine.sln /m /p:Configuration=Debug /p:Platform=x64
```

실행하면 1280×720 창이 열리고 남색 백 버퍼가 표시됩니다. Debug 빌드는 DX12 검증 레이어를 활성화하며 오류와 손상 메시지에서 디버거 중단을 요청합니다.

## 핵심 설계

```text
Win32 Application
  └─ Renderer
      ├─ Shadow pass      → directional-light depth
      ├─ Forward PBR pass → HDR color + depth
      └─ Post-process     → bloom + tone mapping → swap chain
```

초기 렌더링 경로는 Forward를 사용합니다. 작은 데모의 제한된 광원 수, 투명 오브젝트 처리, G-buffer 메모리 비용을 고려한 결정이며 자세한 근거와 전환 조건은 [아키텍처](docs/ARCHITECTURE.md)에 기록합니다.

## 포트폴리오 원칙

- 행렬/좌표 변환, HLSL, 렌더 패스, 리소스 상태, 버퍼 관리는 직접 설계하고 설명합니다.
- 성능 주장은 CPU/GPU 시간, 드로우콜, 해상도, 씬 조건을 함께 기록해야 합니다.
- 버그는 결과만 고치지 않고 재현 조건, 원인, 시도, 부작용을 남깁니다.
- AI는 보일러플레이트 검토와 문서 교정 같은 제한된 보조 수단으로만 사용합니다. 범위는 [AI 사용 원칙](docs/AI_USAGE.md)에 공개합니다.
- 외부 에셋은 출처와 라이선스를 `assets/ATTRIBUTION.md`에 기록합니다.

## 저장소 구조

```text
WNEgine/src/Core       Win32 창과 애플리케이션 기반
WNEgine/src/Graphics   DX12 디바이스·프레임 실행 기반
assets                 재배포 가능한 런타임 에셋과 출처
docs                   설계, 로드맵, 실험과 회고
.github                 Windows 빌드 CI와 작업 템플릿
```

## 문서

- [기술 로드맵과 완료 기준](docs/ROADMAP.md)
- [렌더링 아키텍처](docs/ARCHITECTURE.md)
- [성능·그래픽스 실험 기록법](docs/EXPERIMENTS.md)
- [AI 사용 원칙과 기록](docs/AI_USAGE.md)
