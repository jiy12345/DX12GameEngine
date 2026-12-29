# 외부 C++20 앱에서 Dx12Core 링크하기

## 목차

[연결](#연결) · [검증](#검증) · [E03 제출](#e03-제출) · [E04 반환](#e04-반환) · [제약](#제약)

## 연결

[E01 이슈 #89](https://github.com/jiy12345/DX12GameEngine/issues/89) · [타깃별 의존성](../Concepts/Dx12CoreTargets.md)

Windows에서 CMake 3.20 이상과 C++20을 지원하는 MSVC를 사용한다. 외부 프로젝트가 실행 파일 타깃을 만든 후 다음 설정을 추가한다. ENGINE_ROOT는 엔진 저장소 루트다. 아래의 consumer를 실제 타깃 이름으로 바꾼다.

```cmake
if(NOT TARGET DX12GameEngine::Dx12Core)
    add_subdirectory("${ENGINE_ROOT}/Source/Dx12Core"
                     "${CMAKE_CURRENT_BINARY_DIR}/deps/dx12core" EXCLUDE_FROM_ALL)
endif()
target_link_libraries(consumer PRIVATE DX12GameEngine::Dx12Core)
```

[최소 소비자](../../Tests/Dx12CoreConsumer/CMakeLists.txt)와 [main.cpp](../../Tests/Dx12CoreConsumer/main.cpp)는 엔진 루트 프로젝트 없이 구성할 수 있다. 공용 cpp를 앱 소스에 다시 추가하지 않는다. 빌드 구성, 출력 위치와 CRT는 최상위 앱에서 정한다.

## 검증

엔진 루트에서 아래 명령을 실행한다. 다른 checkout을 검사할 때는 첫 명령에 `-DENGINE_ROOT="D:/path/to/DX12GameEngine"`을 추가하고 새 빌드 폴더를 선택한다.

```powershell
cmake -S Tests/Dx12CoreConsumer -B Build/E01/final/consumer -G "Visual Studio 17 2022" -A x64
foreach ($cfg in 'Debug', 'Release') {
    cmake --build Build/E01/final/consumer --config $cfg --target consumer
    if ($LASTEXITCODE) { throw "Build failed ($cfg)" }
    & "./Build/E01/final/consumer/$cfg/consumer.exe"
    if ($LASTEXITCODE) { throw "Consumer failed ($cfg)" }
}
```

정상 실행하면 Device와 CommandQueue의 생성자·소멸자를 호출하고 출력 없이 0으로 종료한다. [E01 기록](../Structure/Project/Dx12Core/2026-12-29-E01-타깃분리.md)에 구성별 결과와 링크 입력 검사 방법이 있다.

## E03 제출

[#93](https://github.com/jiy12345/DX12GameEngine/issues/93)에서 기존 정수 Signal과 인수 없는 Flush를 교체했다. DIRECT 큐와 목록 관리자를 한 스레드에서 사용하고 같은 큐를 유지한다. 아래 함수는 빈 목록을 제출한다. 반환한 finalValue는 신호 성공 시에만 유효하다.

~~~cpp
HRESULT SubmitEmpty(DX12GameEngine::CommandQueue& queue,
                    DX12GameEngine::CommandListManager& lists,
                    uint64_t& finalValue)
{
    finalValue = 0;
    HRESULT hr = lists.BeginFrame(queue, 3000);
    if (FAILED(hr)) return hr;
    ID3D12GraphicsCommandList* list = nullptr;
    hr = lists.AcquireList(&list);
    if (FAILED(hr)) {
        lists.AbortFrame();
        return hr;
    }
    hr = list->Close();
    if (FAILED(hr)) {
        lists.AbortFrame(true);
        return hr;
    }
    ID3D12CommandList* batch[] = {list};
    queue.ExecuteCommandLists(batch, 1);
    lists.ReturnCommandList(list);
    hr = queue.Signal(finalValue);
    if (FAILED(hr)) return hr;
    lists.EndFrame(finalValue);
    return S_OK;
}
~~~

표시 앱은 ReturnCommandList 뒤에 Present 결과를 보관하고 Signal과 EndFrame 대신 lists.FinishSubmission(presentResult)를 호출할 수 있다. 신호 오류가 우선하며 표시 오류가 있어도 신호 성공 시 슬롯을 기록한다. 신호 실패 후 제출한 자원을 보존하고 같은 큐에서 후속 신호로 경계를 확보한다. 제출 뒤 AbortFrame으로 슬롯을 되돌리지 않는다.

마지막 제출 후 queue.WaitForFenceValue(finalValue, 3000)과 queue.GetCompletedFenceValue(completed)가 모두 성공하고 completed가 finalValue 이상인지 확인한다. 종료 직전 신규 제출을 차단하고 queue.Flush(3000)의 성공을 확인한다. 시간 초과 시 객체를 즉시 파괴하지 말고 소유자가 보존한 상태에서 재시도한다. 큐 소멸자는 기다리지 않는다.

[제출 테스트](../../Tests/Dx12CoreConsumer/Submissions.cpp)는 위의 consumer와 별도다. 전체 테스트 빌드와 실패 사례는 [E03 기록](../Structure/Project/Dx12Core/2026-12-30-E03-제출동기화.md)을 따른다.

## E04 반환

[#99](https://github.com/jiy12345/DX12GameEngine/issues/99)부터 DescriptorHandle에 heapId와 generation이 추가됐다. 엔진과 외부 소비자를 같은 헤더로 다시 빌드한다. 이전 버전 핸들을 저장했다가 복원하지 않는다.

아래 함수는 렌더러가 현재 장치 세대를 확인한 뒤 호출하는 예다. 기록 중인 참조가 없고 DIRECT 큐의 마지막 사용 신호가 성공한 항목만 넘긴다. completed는 GetCompletedFenceValue가 성공한 경우에만 사용한다.

~~~cpp
HRESULT RetireSrv(DX12GameEngine::DescriptorHeapManager& heaps,
                  DX12GameEngine::DescriptorHandle& handle,
                  uint64_t lastUse, uint64_t completed)
{
    if (completed < lastUse) return S_FALSE;
    if (!heaps.FreeCbvSrvUav(handle)) return E_INVALIDARG;
    handle = {};
    return S_OK;
}
~~~

S_FALSE는 대기 중이다. S_OK일 때만 해당 항목을 지연 반환 큐에서 제거한다. 실패하면 원래 핸들과 리소스 참조를 유지하고 힙 ID·인덱스·세대를 대조한다. IsValid()는 복사해 둔 핸들의 현재 상태를 확인할 수 없다. 진단에는 해당 힙의 IsLive(handle)를 쓴다. Free 자체가 같은 검사를 수행한다.

[소유권 규칙](../Concepts/DX12/Descriptors/DescriptorOwnership.md) · [독립 테스트](../../Tests/Dx12CoreConsumer/DescriptorOwnership.cpp) · [E04 검증 기록](../Structure/Project/Dx12Core/2026-12-30-E04-디스크립터소유권.md)

## 제약

최소 consumer는 GPU나 창을 초기화하지 않는다. Submissions는 실제 GPU를 사용한다. Studio X01은 별도로 확인한다. Source 전체가 include 경로이므로 외부 코드에서는 Core/Engine.h, Core/BuildConfig.h, Platform/Window.h, Graphics/Renderer.h를 직접 포함하지 않는다. E02부터 Logger::Get().Initialize(LoggerDesc{})는 콘솔과 파일을 만들지 않는다. [로그 정책](../Concepts/LoggerPolicy.md)을 참고한다.
