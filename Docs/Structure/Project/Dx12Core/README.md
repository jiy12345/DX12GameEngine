# Dx12Core 공용 모듈 설계와 실행 계획

## 목차

[목표와 경계](#목표와-경계) · [설계](#설계) · [실행 계획](#실행-계획) · [검증과 인계](#검증과-인계) · [기록](#기록)

## 목표와 경계

2026-12-30 기준 엔진 측 빌드 검증 통과 · E01 [#89](https://github.com/jiy12345/DX12GameEngine/issues/89) · Studio X01 로컬 통과. 검토 기준 f3eb253, 구현 브랜치 feature/89. 이 계획은 기존 [엔진 로드맵](../../../ROADMAP.md)의 전체 순서를 변경하지 않는다. 외부 소비자는 3D model 프로젝트의 Studio다. 양쪽이 참조할 계약 원본은 형제 프로젝트의 `3D model/09-DX12-프로젝트-인터페이스.md` v1 초안이다. 이 저장소만 열어도 아래 기준으로 엔진 측 범위와 검증 대상을 알 수 있다.

```text
BasicSample / EngineBenchmark → Engine ┐
                                      ├→ Dx12Core → Dx12Common
외부 C++20 앱 → 자체 렌더러 ──────────┘
```

## 설계

[현재 CMake](../../../../Source/CMakeLists.txt)는 [공용 하위 디렉터리](../../../../Source/Dx12Core/CMakeLists.txt)를 추가하고 Engine 소스 3개를 명시한다. [기존 Renderer](../../../../Source/Graphics/Renderer.cpp)는 삼각형 PSO와 표시를 묶어 관리한다. Studio가 창과 렌더 정책을 독립 소유할 수 있도록 다음과 같이 분리했다.

| 타깃 | 소유 구현 | 외부 경계 |
|---|---|---|
| Dx12Common | Utils/Logger.cpp | E01은 BuildConfig 의존 유지. [E02 기록](2026-12-30-E02-로그정책.md) · [LoggerDesc 설계](../../../Concepts/LoggerPolicy.md) · [#92](https://github.com/jiy12345/DX12GameEngine/issues/92) |
| Dx12Core | Device, CommandQueue, CommandListManager, DescriptorHeap, DescriptorHeapManager, SwapChain | Source/Dx12Core에서 DX12GameEngine::Dx12Core 제공. Common과 d3d12·dxgi·dxguid 공개 링크 |
| Engine | Engine.cpp, Window.cpp, Renderer.cpp | 기존 앱의 창·루프·샘플 셰이더와 빌드별 기본값 유지 |

[E01 빌드 계약](../../../Concepts/Dx12CoreTargets.md)은 타깃 분리만 다룬다. E03과 E04는 엔진 측 검증을 통과했다.

**E03 프레임 계약**  슬롯 완료 확인 → Reset → 목록 획득·기록·제출 → Present 상태 보관 → Signal 성공 시에만 슬롯 기록. [큐](../../../../Source/Graphics/CommandQueue.cpp)의 실패가 정상 fence 값으로 보이지 않게 한다. 제출 전 취소와 제출 후 장치 오류를 구분한다. 완료값의 특수값은 [Microsoft 완료값 규약](https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-id3d12fence-getcompletedvalue), allocator 재사용은 [Reset 규약](https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-id3d12commandallocator-reset)을 참조한다.

**E04 수명 계약**  [힙](../../../../Source/Graphics/DescriptorHeap.cpp)은 핸들의 소유 힙·할당 세대를 검증한다. 호출한 렌더러가 마지막 사용 제출을 알기 때문에 실제 반환 시점을 결정한다. 예를 들어 텍스처 SRV가 fence 42에서 마지막으로 사용됐으면 41에서는 반환하지 않는다. 정상 종료 시 마지막 제출 완료를 확인한 후 뷰 자원을 해제한다.

## 실행 계획

| ID | 상태 | 작업 및 순서 | 완료 증거 |
|---|---|---|---|
| E00 | 검토 완료 | [분리 근거와 한계](2026-12-29-E00-분리검토.md) | 정적 검토와 외부 실행 증거 구분 |
| E01 | 엔진·[X01 로컬 통과](2026-12-29-E01-타깃분리.md#studio-x01) · 버전 고정 대기 · [#89](https://github.com/jiy12345/DX12GameEngine/issues/89) | [API를 유지한 1+6+3개 소스 분리](2026-12-29-E01-타깃분리.md) | BasicSample·EngineBenchmark 및 독립 소비자 양 구성 빌드, cpp 중복 0, [독립 소비자 사용법](../../../Usage/Dx12Core.md) |
| [E02](2026-12-30-E02-로그정책.md) | 엔진 검증 통과 · [#92](https://github.com/jiy12345/DX12GameEngine/issues/92) | E01 이후 Logger 초기화·출력에서 BuildConfig 분리 | Basic 기존 로그 유지, 외부 앱 자동 콘솔·파일 생성 없음 |
| [E03](2026-12-30-E03-제출동기화.md) | [엔진 검증 통과](../../../Concepts/DX12/Commands/FrameSubmission.md) · X02 대기 · [#93](https://github.com/jiy12345/DX12GameEngine/issues/93) | E02 이후 대기 상한·Signal 오류·목록 중단·종료 순서와 기존 호출부 동시 이관 | 실패 주입에서 잘못된 슬롯 진행·무한 대기 없음, X02 |
| [E04](2026-12-30-E04-디스크립터소유권.md) | 엔진 검증 통과 · Studio X03 통과 · [#99](https://github.com/jiy12345/DX12GameEngine/issues/99) | [힙 ID와 슬롯별 할당 세대 검사](../../../Concepts/DX12/Descriptors/DescriptorOwnership.md) | 이중 반환·타 힙·이전 세대 거부, X03 지연 반환 |
| [E05](2026-12-30-E05-창회귀.md) | 완료 · [#102](https://github.com/jiy12345/DX12GameEngine/issues/102) | 외부 HWND·Basic 양 구성 통과, Studio X04 통과(9bc3fc8) | X04와 Basic 표시·최소화·복원·종료 통과 |

## 검증과 인계

각 단계에서 제공자 커밋, 변경된 헤더와 호출 예시, 양 구성의 검사 결과, 깨지는 API, 미검증 항목을 기록한다. 소비자 기록은 Studio의 10-Studio-개발계획.md의 X01~X04에 연결한다. 외부 검증이 없으면 검증 대기다. 실패 시 마지막으로 양쪽이 통과한 버전으로 고정하고 실패한 단계만 재검토한다.

## 기록

[구현 기록 컨벤션](구현-컨벤션.md)에 따라 이 폴더에 작업별 기록을 만들고 표에서 연결한다. 각 단계의 이슈를 생성하면 실제 번호와 URL을 문서와 상위 인덱스에 추가한다. 기존 엔진의 문서 선행과 코드 PR 절차를 따른다.
