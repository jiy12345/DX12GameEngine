#pragma once
#include <atomic>
#include <cstdint>

// 테스트 프로세스에서만 정수 경계와 RTV 반환 실패를 주입한다.
namespace DescriptorFaults
{
    inline std::atomic<uint64_t> lastHeapId{0};
    inline uint64_t initialGeneration = 0;
    inline bool rejectRtv = false;
    inline unsigned rtvReturns = 0;
}
