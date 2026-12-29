#include <Windows.h>
#include <Graphics/Renderer.h>
#include "Dx12CoreConsumer/FrameFaults.h"
#include <cstdio>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #expr); return 1; } } while (false)

int main()
{
    HWND window = CreateWindowExW(0, L"STATIC", L"Renderer test", WS_OVERLAPPEDWINDOW,
        0, 0, 320, 240, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    CHECK(window);
    {
        DX12GameEngine::Renderer renderer;
        CHECK(renderer.Initialize(window, 320, 240, {}));
        CHECK(renderer.OnResize(0, 0) == S_FALSE);
        CHECK(SUCCEEDED(renderer.BeginFrame()));
        renderer.RenderFrame();
        CHECK(SUCCEEDED(renderer.EndFrame()));
        CHECK(SUCCEEDED(renderer.OnResize(400, 300)));
        CHECK(SUCCEEDED(renderer.BeginFrame()));
        renderer.RenderFrame();
        CHECK(SUCCEEDED(renderer.EndFrame()));

        // 미완료 상태에서는 뷰를 보존하고 신규 제출을 차단한다.
        const auto rtv = renderer.GetCurrentRtvHandle().ptr;
        CHECK(rtv != 0);
        FrameFaults::pending = true;
        CHECK(renderer.Shutdown(40) == HRESULT_FROM_WIN32(WAIT_TIMEOUT));
        CHECK(renderer.GetCurrentRtvHandle().ptr == rtv);
        CHECK(FAILED(renderer.BeginFrame()));
        FrameFaults::pending = false;
        CHECK(renderer.Shutdown() == S_OK);
        CHECK(renderer.GetCurrentRtvHandle().ptr == 0);
    }
    DestroyWindow(window);
    return 0;
}
