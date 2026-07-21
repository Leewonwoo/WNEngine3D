# 그래픽스·성능 실험 기록

성능 개선과 그래픽스 버그는 아래 템플릿을 복사해 `docs/experiments/YYYY-MM-DD-topic.md`로 남깁니다. 스크린샷과 PIX 캡처 원본은 용량을 확인한 후 Releases 또는 외부 링크로 보관합니다.

## 실험 템플릿

```markdown
# 실험 제목

## 질문/가설
- 무엇이 왜 느리거나 잘못 보인다고 예상하는가?

## 고정 조건
- Commit:
- Build: Release x64
- CPU/GPU/Driver:
- Resolution/VSync:
- Scene/Camera/Light:
- Warm-up / sample count: 300 frames / 600 frames

## 변경 변수
- 한 번에 바꾼 항목과 값:

## 결과
| Variant | CPU frame ms | GPU frame ms | Target pass ms | Draw calls | Notes |
|---|---:|---:|---:|---:|---|

## 분석
- PIX event/timestamp가 가리키는 병목:
- 예상과 달랐던 점:
- 화질 또는 메모리 부작용:

## 결론/다음 실험
- 채택/기각과 근거:
```

## CPU와 GPU 병목 구분

| 관찰 | 가능한 병목 | 추가 확인 |
|---|---|---|
| CPU frame이 GPU frame보다 길고 GPU queue에 빈 구간이 있음 | CPU update/submission | 스레드별 CPU capture, draw submission 수 |
| GPU frame이 길고 queue가 연속으로 차 있음 | GPU shader/bandwidth/raster | 패스 timestamp, PIX pipeline stats |
| 해상도를 낮추자 시간이 크게 감소 | pixel fill/bandwidth | overdraw, RT format, pixel shader 비용 |
| draw 수를 줄이자 CPU 시간만 감소 | API submission | instancing/batching 전후 비교 |
| VSync를 끈 뒤 CPU/GPU 시간이 드러남 | Present 제한 | frame pacing과 raw workload 분리 |

`Present` 대기 시간을 렌더링 비용으로 오해하지 않도록 VSync on/off 결과를 구분합니다. GPU timestamp는 서로 다른 queue나 프레임을 잘못 비교하지 않도록 frequency와 fence 완료를 확인한 뒤 읽습니다.

## Shadow Mapping 질문에 답하는 실험

Shadow acne는 shadow map의 유한 해상도, light-space depth 양자화, 표면과 shadow texel의 샘플 위치 차이 때문에 같은 표면의 비교값이 어긋나 발생합니다. 이를 검증하려면 카메라/광원을 고정하고 다음을 각각 바꿉니다.

- shadow map 해상도
- constant depth bias
- slope-scaled bias
- normal offset 유무
- PCF kernel

Bias가 너무 크면 그림자가 물체에서 떨어지는 peter-panning과 접촉 그림자 손실이 생깁니다. 따라서 “acne가 없어지는 최대값”이 아니라 각도와 거리 변화에서도 분리 현상이 허용 범위인 최소값을 선택하고 캡처로 근거를 남깁니다.
