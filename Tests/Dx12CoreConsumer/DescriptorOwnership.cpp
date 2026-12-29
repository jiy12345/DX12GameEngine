#include <Graphics/Device.h>
#include <Graphics/DescriptorHeapManager.h>
#include "DescriptorFaults.h"
#include <cstdio>

using namespace DX12GameEngine;

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #expr); return false; } } while (false)

namespace
{
    constexpr auto kRtv = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;

    bool CheckSingleSlot(ID3D12Device* device)
    {
        DescriptorHeap a, b;
        CHECK(a.Initialize(device, kRtv, 1));
        const auto first = a.Allocate();
        CHECK(first.heapId != 0 && first.generation == 1 && a.IsLive(first));
        CHECK(!a.Allocate().IsValid());
        CHECK(!b.IsLive(first) && !b.Free(first));
        CHECK(b.Initialize(device, kRtv, 1));
        const auto other = b.Allocate();
        CHECK(first.heapId != other.heapId && first.heapIndex == other.heapIndex);
        CHECK(!a.Free(other) && !b.Free(first));
        CHECK(a.IsLive(first) && b.IsLive(other));
        CHECK(a.GetAllocatedCount() == 1 && b.GetAllocatedCount() == 1);
        CHECK(b.Free(other));

        auto invalid = first;
        invalid.heapIndex = a.GetCapacity();
        CHECK(!a.Free({}) && !a.Free(invalid));
        CHECK(a.IsLive(first) && a.GetAllocatedCount() == 1);
        const auto copy = first;
        CHECK(a.Free(first) && !a.Free(copy));
        CHECK(!a.IsLive(copy) && a.GetAllocatedCount() == 0);

        const auto current = a.Allocate();
        CHECK(current.heapIndex == copy.heapIndex && current.heapId == copy.heapId);
        CHECK(current.generation == copy.generation + 1);
        CHECK(!a.Free(copy) && a.IsLive(current));
        CHECK(!a.Allocate().IsValid() && a.GetAllocatedCount() == 1);
        CHECK(a.Free(current));
        return true;
    }

    bool CheckOrder(ID3D12Device* device)
    {
        DescriptorHeap heap;
        CHECK(heap.Initialize(device, kRtv, 3));
        const auto zero = heap.Allocate();
        const auto one = heap.Allocate();
        CHECK(heap.Free(zero) && !heap.Free(zero));
        CHECK(heap.GetAllocatedCount() == 1 && heap.IsLive(one));
        const auto two = heap.Allocate();
        const auto next = heap.Allocate();
        CHECK(two.heapIndex == 2 && next.heapIndex == 0);
        CHECK(!heap.Allocate().IsValid() && heap.GetAllocatedCount() == 3);
        CHECK(heap.Free(one) && heap.Free(two) && heap.Free(next));
        return true;
    }

    bool CheckRouting(ID3D12Device* device)
    {
        using Manager = DescriptorHeapManager;
        Manager manager;
        const auto release = { &Manager::FreeRtv, &Manager::FreeDsv,
                               &Manager::FreeCbvSrvUav, &Manager::FreeSampler };
        for (auto fn : release) CHECK(!(manager.*fn)({}));
        CHECK(manager.Initialize(device));
        const DescriptorHandle handles[] = { manager.AllocateRtv(), manager.AllocateDsv(),
                                             manager.AllocateCbvSrvUav(), manager.AllocateSampler() };
        size_t index = 0;
        for (auto fn : release)
        {
            for (size_t i = 0; i < 4; ++i)
            {
                if (i != index) CHECK(!(manager.*fn)(handles[i]));
            }
            CHECK((manager.*fn)(handles[index]));
            CHECK(!(manager.*fn)(handles[index]));
            ++index;
        }
        return true;
    }

    bool CheckExhaustion(ID3D12Device* device)
    {
        // 이 테스트는 마지막에 실행한다. 소진한 ID를 되돌리지 않는다.
        DescriptorFaults::initialGeneration = UINT64_MAX - 1;
        DescriptorFaults::lastHeapId = UINT64_MAX - 1;
        DescriptorHeap heap, exhausted;
        CHECK(heap.Initialize(device, kRtv, 2));
        const auto last = heap.Allocate();
        CHECK(last.heapId == UINT64_MAX && last.generation == UINT64_MAX);
        CHECK(heap.Free(last) && !heap.IsLive(last));
        const auto live = heap.Allocate();
        CHECK(live.heapIndex == 1 && live.generation == 1);
        CHECK(!heap.Allocate().IsValid() && heap.Free(live));
        CHECK(!exhausted.Initialize(device, kRtv, 1));
        CHECK(!exhausted.GetHeap() && !exhausted.Allocate().IsValid());
        CHECK(DescriptorFaults::lastHeapId == UINT64_MAX);
        return true;
    }

    bool RunTests()
    {
        DescriptorHandle previous;
        {
            Device device;
            CHECK(device.Initialize(false));
            auto* gpu = device.GetDevice();
            CHECK(CheckSingleSlot(gpu) && CheckOrder(gpu) && CheckRouting(gpu));
            DescriptorHeap original;
            CHECK(original.Initialize(gpu, kRtv, 1));
            previous = original.Allocate();
            CHECK(original.Free(previous));
        }

        Device replacement;
        CHECK(replacement.Initialize(false));
        DescriptorHeap recreated;
        CHECK(recreated.Initialize(replacement.GetDevice(), kRtv, 1));
        const auto current = recreated.Allocate();
        CHECK(current.heapIndex == previous.heapIndex && current.generation == previous.generation);
        CHECK(current.heapId != previous.heapId && !recreated.Free(previous));
        CHECK(recreated.IsLive(current) && recreated.Free(current));
        return CheckExhaustion(replacement.GetDevice());
    }
}

int main()
{
    return RunTests() ? 0 : 1;
}
