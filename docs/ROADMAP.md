# WNEgine 로드맵

각 단계는 화면이 보이는 것만으로 완료되지 않습니다. Debug Layer 무오류, 재현 가능한 캡처, 설계 설명, 측정 결과까지 갖추어야 완료로 표시합니다.

## M0 — DX12 기반 구축 (완료)

- Win32 창, 메시지 루프, DPI 및 리사이즈
- Factory, 하드웨어 어댑터, Device, WARP 폴백
- Direct Queue, 이중 버퍼 Swap Chain, RTV
- 프레임별 Command Allocator, Command List, Fence
- Debug Layer 및 Info Queue 오류 중단
- x64 Debug/Release 빌드와 Windows CI

완료 증거: 두 구성의 빌드 성공, 3초 실행 스모크 테스트, 창 리사이즈 중 Debug Layer 오류 없음.

## M1 — 좌표계와 기본 래스터 파이프라인

- Root Signature와 Graphics PSO
- HLSL 컴파일 및 오류 출력
- Vertex/Index Buffer와 Upload Buffer
- Depth Buffer와 Viewport/Scissor
- 왼손 좌표계, 행 우선/열 우선 규약 문서화
- World → View → Projection 변환을 직접 구현·검증
- 마우스/키보드 자유 카메라

완료 증거: 회전하는 인덱스 큐브, 깊이 테스트, 카메라 이동, CPU 계산과 셰이더 결과의 기준점 비교.

## M2 — 에셋과 렌더 데이터

- 최소 OBJ 로더 또는 제한된 glTF 경로
- 위치, 노멀, 탄젠트, UV 정점 포맷
- WIC 기반 2D 텍스처 로딩과 Mipmap
- Shader-visible CBV/SRV/UAV Heap
- Frame Resource와 상수 버퍼 정렬
- 재질/메시/렌더 아이템 분리

완료 증거: 출처가 명시된 테스트 모델, 노멀·탄젠트 시각화 모드, 잘못된 에셋에 대한 명시적 오류.

## M3 — Forward PBR

- Linear/sRGB 경로 검증
- Cook-Torrance BRDF: GGX NDF, Smith geometry, Schlick Fresnel
- Base Color, Metallic, Roughness, Normal, AO 재질 입력
- Directional Light와 IBL(irradiance, prefiltered environment, BRDF LUT)
- BRDF 항별 Debug View

완료 증거: roughness/metallic 구체 그리드, 기준 렌더러와 비교, 에너지 보존 및 감마 오류 분석.

## M4 — Shadow Mapping

- 방향광 뷰/투영과 전용 depth pass
- Shadow SRV, 비교 샘플러, 3×3 PCF
- Constant bias와 slope-scaled bias 실험
- Peter-panning/Shadow acne 재현 캡처
- 필요할 때만 Cascaded Shadow Maps를 확장 목표로 채택

완료 증거: bias 변화 표, 해상도/PCF별 품질·GPU 시간 비교, acne의 수치 정밀도와 샘플링 원인 설명.

## M5 — HDR 후처리

- FP16 HDR Render Target
- 밝기 추출, separable 또는 downsample-chain Bloom
- Exposure와 ACES 계열 Tone Mapping
- 렌더 타깃 리사이즈와 resource barrier 검증
- 패스별 GPU timestamp

완료 증거: HDR 값/최종 LDR 비교 캡처, bloom 단계별 비용, exposure 변경 시 안정적인 결과.

## M6 — 최적화와 발표 가능한 데모

- CPU frame time, GPU frame/pass time, draw call, triangle 통계
- PIX 캡처와 GPU event marker
- Frustum Culling과 material/PSO 정렬
- CPU 병목과 GPU 병목을 분리한 두 개 이상의 사례
- 릴리스 빌드, 사용법, 영상, 기술 회고

완료 증거: 고정 씬/해상도/하드웨어에서 변경 전후 3회 측정의 중앙값과 품질 부작용.

## 서브 프로젝트(메인 렌더러 이후)

Unity 또는 Unreal에서 5–10분 플레이 가능한 작은 3D 데모를 별도 저장소로 제작합니다.

- 메인 프로젝트에서 배운 기술 하나를 선택: 스타일라이즈드 조명, 물/안개/아웃라인, GPU 파티클 중 하나
- 아티스트가 조절할 Material/Inspector 파라미터와 안전 범위 제공
- 간단한 이동·전투·피드백 루프와 렌더링 효과 통합
- 엔진 프로파일러 캡처, 병목 수정, Windows 빌드 제공

메인 렌더러의 M5 이전에는 서브 프로젝트를 시작하지 않아 집중력을 유지합니다.
