#include <Windows.h>
#include <Graphics/Device.h>
#include <Graphics/CommandQueue.h>
#include <Graphics/CommandListManager.h>
#include "FrameFaults.h"
#include <cstdio>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #expr); return 1; } } while (false)

int main()
{
    using namespace DX12GameEngine;
    constexpr auto type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    constexpr DWORD limit = 3000;
    const HRESULT timeout = HRESULT_FROM_WIN32(WAIT_TIMEOUT);
    Device device;
    CommandQueue queue;
    CommandListManager lists;
    CHECK(device.Initialize(false));
    CHECK(queue.Initialize(device.GetDevice(), type));
    CHECK(lists.Initialize(device.GetDevice(), type, 0));

    auto submit = [&](HRESULT present, bool failClose = false) -> HRESULT {
        HRESULT hr = lists.BeginFrame(queue, limit);
        if (FAILED(hr)) return hr;
        ID3D12GraphicsCommandList* list = nullptr;
        hr = lists.AcquireList(&list);
        if (SUCCEEDED(hr))
        {
            hr = list->Close();
            if (failClose) hr = E_FAIL;
        }
        if (FAILED(hr))
        {
            lists.AbortFrame(list != nullptr);
            return hr;
        }
        ID3D12CommandList* batch[] = { list };
        queue.ExecuteCommandLists(batch, 1);
        lists.ReturnCommandList(list);
        return lists.FinishSubmission(present);
    };

    for (unsigned i = 0; i < 8; ++i)
    {
        CHECK(submit(S_OK) == S_OK);
        CHECK(lists.GetCurrentFrameIndex() == (i + 1) % kMaxFramesInFlight);
    }
    uint64_t completed = 0;
    CHECK(queue.GetCurrentFenceValue() == 8);
    CHECK(queue.WaitForFenceValue(8, limit) == S_OK);
    CHECK(queue.GetCompletedFenceValue(completed) == S_OK && completed >= 8);
    std::printf("8 submissions completed=%llu\n", static_cast<unsigned long long>(completed));

    const auto slot = lists.GetCurrentFrameIndex();
    const auto resets = FrameFaults::resets;
    FrameFaults::removed = true;
    CHECK(lists.BeginFrame(queue, limit) == DXGI_ERROR_DEVICE_REMOVED);
    FrameFaults::removed = false;
    FrameFaults::pending = true;
    FrameFaults::registration = true;
    CHECK(lists.BeginFrame(queue, limit) == E_OUTOFMEMORY);
    FrameFaults::registration = false;
    CHECK(lists.BeginFrame(queue, 0) == timeout);
    FrameFaults::pending = false;
    CHECK(lists.GetCurrentFrameIndex() == slot && FrameFaults::resets == resets);
    ID3D12GraphicsCommandList* list = nullptr;
    CHECK(FAILED(lists.AcquireList(&list)) && !list);

    // 이전 등록에서 온 이벤트는 아직 제출하지 않은 값 9의 완료를 뜻하지 않는다.
    CHECK(SetEvent(queue.GetFenceEvent()));
    const auto start = GetTickCount64();
    CHECK(queue.WaitForFenceValue(9, 40) == timeout);
    CHECK(GetTickCount64() - start < 1000);
    CHECK(queue.WaitForFenceValue(9, INFINITE) == E_INVALIDARG);

    FrameFaults::acquire = true;
    CHECK(submit(S_OK) == E_FAIL);
    FrameFaults::acquire = false;
    CHECK(submit(S_OK, true) == E_FAIL);
    CHECK(lists.BeginFrame(queue, limit) == S_OK);
    CHECK(lists.AcquireList(&list) == S_OK);
    ComPtr<ID3D12GraphicsCommandList> discarded = list;
    // 취소 후에도 참조를 유지해 아직 기록 중인 목록을 취소한다.
    lists.AbortFrame();
    CHECK(lists.GetCurrentFrameIndex() == slot);
    CHECK(lists.BeginFrame(queue, limit) == S_OK);
    CHECK(lists.AcquireList(&list) == S_OK && list != discarded.Get());
    lists.AbortFrame();

    CHECK(submit(E_FAIL) == E_FAIL);
    CHECK(queue.GetCurrentFenceValue() == 9);
    CHECK(lists.GetCurrentFrameIndex() == (slot + 1) % kMaxFramesInFlight);
    const auto submitted = lists.GetCurrentFrameIndex();
    FrameFaults::signal = true;
    CHECK(submit(S_OK) == E_FAIL);
    uint64_t failedValue = 42;
    CHECK(queue.Signal(failedValue) == E_FAIL && failedValue == 0);
    CHECK(queue.Flush(limit) == E_FAIL && queue.GetCurrentFenceValue() == 9);
    lists.AbortFrame();
    lists.EndFrame(0);
    lists.EndFrame(9);
    CHECK(FAILED(lists.BeginFrame(queue, limit)));
    CHECK(lists.GetCurrentFrameIndex() == submitted);
    FrameFaults::signal = false;
    CHECK(lists.FinishSubmission(S_OK) == S_OK);
    CHECK(queue.Flush(limit) == S_OK);
    CHECK(queue.GetCompletedFenceValue(completed) == S_OK);
    CHECK(completed >= queue.GetCurrentFenceValue());
    std::printf("recovered final=%llu completed=%llu\n",
        static_cast<unsigned long long>(queue.GetCurrentFenceValue()),
        static_cast<unsigned long long>(completed));
    return 0;
}
