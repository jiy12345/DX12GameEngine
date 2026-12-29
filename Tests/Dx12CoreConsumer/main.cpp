#if !defined(UNICODE) || !defined(_UNICODE) || !defined(WIN32_LEAN_AND_MEAN) || !defined(NOMINMAX)
#error Missing Dx12Core Windows definitions
#endif

#include <Graphics/Device.h>
#include <Graphics/CommandQueue.h>
#include <concepts>

static_assert(std::default_initializable<DX12GameEngine::Device>);

int main()
{
    // 생성·소멸 심볼을 링크하되 GPU와 창은 초기화하지 않는다.
    DX12GameEngine::Device device;
    DX12GameEngine::CommandQueue queue;
    return 0;
}
