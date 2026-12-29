# 제출 실패와 fence 대기 상한

## 목차

[제출 경계](#제출-경계) · [호출 규약](#호출-규약) · [실패와 복구](#실패와-복구) · [검증](#검증) · [참고](#참고)

## 제출 경계

[E03 #93](https://github.com/jiy12345/DX12GameEngine/issues/93) 구현 계약 · [작업 기록](../../../Structure/Project/Dx12Core/2026-12-30-E03-제출동기화.md)

```text
슬롯 대기 → allocator Reset → 목록 획득 → 기록 → Close
  실패 시 슬롯 유지           └── 실패 시 AbortFrame
Close 성공 시 아래 순서로 제출
ExecuteCommandLists → 목록 반환 → Present 결과 보관 → Signal
   ├─ 신호 성공 → EndFrame(value) → 표시 결과 처리
   └─ 신호 실패 → 슬롯 정지 → 제출 자원 격리
```

DIRECT 큐 하나를 한 스레드가 관리한다. 슬롯은 프레임별 allocator와 마지막 사용 fence 값을 묶는다. 예를 들어 슬롯 0의 마지막 값이 42이면 완료값 41에서 allocator를 재설정할 수 없다. 42가 확인되면 재설정할 수 있다. 장치 제거를 뜻하는 UINT64_MAX는 이 비교에 넣지 않는다.

## 호출 규약

다음은 E03의 API다. [독립 소비자 예시](../../../Usage/Dx12Core.md)도 참고한다.

| 소유자 | 제안 호출 | 성공 조건 |
|---|---|---|
| CommandQueue | Signal(value) | 큐 신호 성공 후에만 내부 값과 출력값 갱신. 실패 출력은 0 |
| CommandQueue | GetCompletedFenceValue(completed) | 유효한 완료값만 반환 |
| CommandQueue | WaitForFenceValue(required, timeoutMs), Flush(timeoutMs) | 제한 시간 안에 실제 완료값 확인. Flush는 신호 실패 시 대기하지 않음 |
| CommandListManager | BeginFrame(queue, timeoutMs), AcquireList(&list) | 슬롯 완료와 Reset 성공 후 관리자가 소유한 목록을 빌림 |
| CommandListManager | AbortFrame(closeAttempted), ReturnCommandList(list), EndFrame(value) | 제출 전 취소, 제출한 목록 한 번 반환, 성공한 신호로만 슬롯 진행 |
| SwapChain | Present(), Resize(width, height) | HRESULT로 표시 상태와 오류 구분. 기존 bool 검사도 함께 이관 |

[Renderer](../../../../Source/Graphics/Renderer.cpp)와 [Engine](../../../../Source/Core/Engine.cpp)은 초기화, 프레임 시작과 종료, 크기 변경, 종료 경로에서 오류를 호출자까지 전달한다. HRESULT는 FAILED로 검사하고 양수 상태는 별도로 처리한다. 기존 bool 초기화 함수의 판정은 유지한다.

## 실패와 복구

- **제출 전**  BeginFrame 대기가 실패하면 Reset과 목록 획득을 생략한다. 목록 획득이나 Close가 실패하면 AbortFrame으로 기록을 취소한다. 실패한 목록을 정상 풀에 반납하지 않는다.
- **제출 후**  창이 있으면 Present 결과를 보관하고 창이 없으면 바로 Signal을 시도한다. 표시가 실패해도 신호가 성공하면 슬롯에 기록한다. 신호가 실패하면 EndFrame과 자원 회수를 금지한다. 같은 큐의 후속 신호로 완료를 확인하거나 장치 제거를 판정할 때까지 제출 자원을 보존한다.
- **대기 상한**  단조 시계로 종료 시점을 한 번 계산한다. 이벤트 등록 실패나 WAIT_FAILED는 즉시 오류로 돌려준다. 이전 요청의 이벤트가 울리면 완료값을 다시 확인하고 남은 시간만 대기한다. 시간 초과는 HRESULT_FROM_WIN32(WAIT_TIMEOUT)으로 반환한다. 시간 초과만으로 장치 제거를 판정할 수 없다.
- **크기 변경과 종료**  0 크기는 보류한다. 대기 성공 후 백버퍼 참조를 해제하고 Resize와 RTV 재생성을 검사한다. 실패하면 표시를 멈춘다. 종료 시 제출 차단 → 제한된 Flush → 자원·스왑체인·힙·목록·큐·장치 → 창과 로거 순으로 정리한다. 완료를 확인하지 못하면 정상 해제를 보류하고 종료 실패를 보고한다. 소멸자에서 무한 대기를 재시도하지 않는다.

## 검증

기존 앱과 독립 소비자를 x64 Debug·Release에서 빌드한다. 정상 경로는 빈 명령 8회 제출 후 마지막 신호와 완료값을 비교한다. 실패 경로는 테스트 전용으로 신호, 이벤트 등록, 대기 결과, 완료값, 목록 및 표시 오류를 제어한다. 입력 전후 슬롯 인덱스·저장값과 Reset·제출·회수 횟수를 비교한다. 첫 대기 이후 이전 이벤트만 울리는 경우에도 전체 시한이 늘어나지 않아야 한다. 외부 프로세스 제한 시간에 도달하면 실패로 기록한다.

## 참고

- [Microsoft GetCompletedValue](https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-id3d12fence-getcompletedvalue)
- [Microsoft CommandAllocator Reset](https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-id3d12commandallocator-reset)
- [Microsoft WaitForSingleObject](https://learn.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-waitforsingleobject)
