# 디스크립터 힙의 소유권과 할당 세대

## 목차

[두 가지 판단](#두-가지-판단) · [변경 전 동작](#변경-전-동작) · [반환 규칙](#반환-규칙) · [호출부](#호출부) · [검증](#검증) · [근거](#근거)

## 두 가지 판단

[E04 #99](https://github.com/jiy12345/DX12GameEngine/issues/99) 구현 계약 · [작업 기록](../../../Structure/Project/Dx12Core/2026-12-30-E04-디스크립터소유권.md)

    렌더러     기록 중인 참조 해소 → 마지막 사용 fence 완료 확인
                                                 ↓ 반환 요청
    Dx12Core   힙 일치 → 범위 확인 → 할당 중 → 세대 일치 → 슬롯 반환
                  └──── 하나라도 실패하면 상태를 보존하고 거부 ────┘

디스크립터는 리소스를 사용하는 방법을 담은 뷰 등의 정보를 나타낸다. 힙은 디스크립터를 슬롯 단위로 보관한다. 핸들 복사본은 같은 슬롯을 가리키며 복사할 때마다 반환 권한이 하나씩 늘어나지 않는다.

Core는 지금 반환하려는 핸들이 **현재 할당**에 해당하는지 검사한다. 렌더러는 **GPU가 사용을 끝냈는지** 판단한다. 두 조건은 독립적이다. 예를 들어 마지막 사용 신호가 42인 SRV는 핸들이 유효해도 완료값 41에서 반환해선 안 된다. 반대로 완료값이 42여도 이미 재할당된 슬롯을 예전 핸들로 반환할 수 없다.

## 변경 전 동작

기준 00b01fb의 [DescriptorHandle](../../../../Source/Graphics/DescriptorHeap.h)은 CPU·GPU 핸들과 heapIndex를 보관한다. IsValid()는 인덱스가 UINT32_MAX인지 확인한다. [Allocate와 Free](../../../../Source/Graphics/DescriptorHeap.cpp)는 가용 인덱스 큐와 할당 수를 관리한다. 변경 전 Free는 초기화와 기본값·범위를 확인한 뒤 인덱스를 큐에 넣고 할당 수를 감소시킨다.

| 반환 요청 | 현재 검사에서 빠진 정보 | 발생 가능한 문제 |
|---|---|---|
| A의 RTV 0을 B의 RTV 힙에 반환 | 같은 종류의 힙을 구별할 ID | B의 사용 중인 슬롯이 재할당됨 |
| A의 0을 두 번 반환 | 슬롯의 할당 상태 | 중복 인덱스, 부호 없는 할당 수의 언더플로 |
| A의 0을 반환하고 다시 할당한 뒤 옛 복사본 반환 | 같은 슬롯의 할당 세대 | 새 소유자의 디스크립터가 덮어써짐 |

세 사례를 변경 전 Debug에서 재현했다. 전후 할당 수는 작업 기록에 정리했다.

## 반환 규칙

### 용량 1인 힙에서의 예

~~~text
힙 A (ID 17)   슬롯 0 비어 있음, 세대 0
  Allocate  →  H1 = (17, 0, 1)    할당 수 1
  Free(H1)  →  슬롯 0 비어 있음    할당 수 0
  Free(H1)  →  거부 · 미할당       할당 수 0
  Allocate  →  H2 = (17, 0, 2)    할당 수 1
  Free(H1)  →  거부 · 세대 불일치  할당 수 1, H2 유지
힙 B (ID 18)   Free(H2) 거부 · 소유 힙 불일치
~~~

### 저장할 정보

- **힙 ID**는 초기화에 성공한 힙 인스턴스마다 발급한다. 같은 장치의 같은 종류 힙도 서로 다른 값을 받는다. 하나의 공용 모듈을 링크한 프로세스에서 64비트 증가 카운터를 사용하고 0은 무효로 둔다. 파괴한 힙의 주소나 장치 포인터는 재사용될 수 있으므로 ID로 쓰지 않는다. 장치를 다시 만들어도 카운터를 초기화하지 않는다.
- **슬롯 상태**는 할당 여부와 64비트 세대다. 최초 세대는 0이고 할당에 성공할 때마다 하나씩 증가한다. 유효한 세대는 1부터다. 힙 ID가 소진되면 새 힙 초기화를 거부한다. 최대 세대를 반환한 슬롯은 가용 큐에 다시 넣지 않고 힙을 교체할 때까지 제외한다. 0으로 순환시키지 않는다.
- **핸들**은 기존 필드에 heapId와 generation을 추가한다. 인덱스와 두 식별자가 할당의 키다. CPU·GPU 주소는 바인딩용이다. 이 설계는 오래된 복사본과 잘못된 라우팅을 검출하며 임의로 조작된 네이티브 주소의 사용을 차단하지 않는다.

### 상태 변경 순서

1. 할당할 때 가용 큐가 비어 있으면 무효 핸들을 반환한다. 성공할 때만 해당 슬롯의 세대, 할당 상태와 할당 수를 갱신한다.
2. 반환은 초기화 여부, 핸들 기본값, 힙 ID와 인덱스 범위를 검사한 뒤에만 슬롯 배열을 읽는다. 이어서 할당 여부와 세대를 비교한다.
3. 하나라도 실패하면 false를 반환한다. 큐의 내용과 순서, 현재 세대, 할당 상태와 카운트는 모두 그대로 둔다.
4. 성공하면 슬롯을 미할당으로 표시하고 할당 수를 한 번 줄인다. 세대가 소진되지 않았으면 가용 큐 뒤에 한 번만 넣는다.

정상 상태에서 **할당 수 + 가용 슬롯 수 + 세대 소진 슬롯 수 = 용량**이다. 기존 인덱스 큐를 유지하면서 슬롯별 상태 저장 공간이 용량에 비례해 추가된다. v1은 한 렌더 스레드에서 할당과 반환을 직렬화한다.

## 호출부

다음은 E04의 반환 API다. [소비자 사용법](../../../Usage/Dx12Core.md#e04-반환)에 반환 예시가 있다.

~~~cpp
// DescriptorHeap
[[nodiscard]] bool IsLive(const DescriptorHandle& handle) const;
[[nodiscard]] bool Free(const DescriptorHandle& handle);

// DescriptorHeapManager
[[nodiscard]] bool FreeRtv(const DescriptorHandle& handle);
[[nodiscard]] bool FreeDsv(const DescriptorHandle& handle);
[[nodiscard]] bool FreeCbvSrvUav(const DescriptorHandle& handle);
[[nodiscard]] bool FreeSampler(const DescriptorHandle& handle);
~~~

IsValid()는 핸들 자체의 기본값 검사로 유지한다. IsLive()는 **지정한 힙의 현재 상태**를 조회한다. Free는 내부에서도 동일한 검사를 수행한다. 반환 성공 뒤에도 남은 복사본의 IsValid()는 참일 수 있다.

[관리자](../../../../Source/Graphics/DescriptorHeapManager.cpp)는 이름에 해당하는 힙으로만 전달하고 미초기화나 하위 반환 실패를 false로 알린다. [Renderer의 ReleaseRenderTargetViews](../../../../Source/Graphics/Renderer.cpp)는 반환 성공 시 해당 핸들을 비운다. 실패하면 문제의 인덱스와 원인을 기록하고 리사이즈 도중 새 RTV 할당을 중단한다. 종료 중에는 오류를 상위로 전달하고 소멸자에서 실패한 반환을 반복하지 않는다. 핸들 크기가 달라져 엔진과 소비자를 함께 다시 빌드해야 한다.

Studio는 지연 반환 항목에 장치 세대, 힙 종류와 ID, 인덱스와 할당 세대, 마지막 사용 fence, 자원 소유 참조를 보관한다. 장치 세대가 달라지면 새 큐의 완료값과 비교하지 않는다. 제출 뒤 신호 실패나 대기 시간 초과가 발생하면 [E03 제출 규약](../Commands/FrameSubmission.md)에 따라 완료 경계를 확보할 때까지 보존한다. 지연 반환 큐와 X03은 Studio의 범위다.

## 검증

[검증표](../../../Structure/Project/Dx12Core/2026-12-30-E04-디스크립터소유권.md#검증)에서 각 거부 전후 상태와 후속 할당을 비교한다. 정상 할당과 정상 반환을 함께 확인해야 항상 false를 반환하는 구현도 걸러낼 수 있다.

## 근거

- [Microsoft · Descriptor heaps overview](https://learn.microsoft.com/en-us/windows/win32/direct3d12/descriptor-heaps-overview)
- [Microsoft · Descriptors overview](https://learn.microsoft.com/en-us/windows/win32/direct3d12/descriptors-overview)
- [Dx12Core 계획과 수명 계약](../../../Structure/Project/Dx12Core/README.md#설계)
