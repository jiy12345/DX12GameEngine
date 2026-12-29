/**
 * @file Engine.cpp
 * @brief 게임 엔진 메인 클래스 구현
 */

#include "Engine.h"
#include <Graphics/Renderer.h>
#include "EngineLogging.h"

namespace DX12GameEngine
{
    Engine::Engine()
        : m_initialized(false)
        , m_running(false)
    {
    }

    Engine::~Engine()
    {
        if (!m_shutdownAttempted) Shutdown();
    }

    bool Engine::Initialize(const EngineDesc& desc)
    {
        // 0. 로거 초기화 (가장 먼저)
        Logger::Get().Initialize(MakeEngineLoggerDesc());

        if (m_initialized)
        {
            LOG_WARNING(LogCategory::Engine, L"Already initialized");
            return true;
        }

        LOG_INFO(LogCategory::Engine, L"===========================================");
        LOG_INFO(LogCategory::Engine, L"  DX12 Game Engine - Initializing...");
        LOG_INFO(LogCategory::Engine, L"===========================================");

        // 1. 윈도우 생성
        if (!m_window.Create(desc.window))
        {
            LOG_ERROR(LogCategory::Engine, L"Failed to create window");
            return false;
        }

        // 윈도우 이벤트 핸들러 설정
        SetupWindowCallbacks();

        // 2. Renderer 초기화
        m_renderer = std::make_unique<Renderer>();
        if (!m_renderer->Initialize(m_window.GetHandle(), desc.window.width, desc.window.height, desc.renderer))
        {
            LOG_ERROR(LogCategory::Engine, L"Failed to initialize Renderer");
            return false;
        }

        m_initialized = true;
        m_shutdownAttempted = false;
        m_renderResult = S_OK;
        m_running = true;

        LOG_INFO(LogCategory::Engine, L"Successfully initialized");
        LOG_INFO(LogCategory::Engine, L"Press ESC to exit");
        LOG_INFO(LogCategory::Engine, L"===========================================");

        return true;
    }

    int Engine::Run()
    {
        if (!m_initialized)
        {
            LOG_ERROR(LogCategory::Engine, L"Engine not initialized");
            return -1;
        }

        LOG_INFO(LogCategory::Engine, L"Starting game loop...");

        // 게임 루프
        while (m_running)
        {
            // 윈도우 메시지 처리 (이벤트 기반, 틱 아님)
            if (!m_window.ProcessMessages())
            {
                m_running = false;
                break;
            }

            if (!m_running || FAILED(m_renderResult)) break;
            m_renderResult = m_renderer->BeginFrame();
            if (FAILED(m_renderResult)) break;
            m_renderer->RenderFrame();
            m_renderResult = m_renderer->EndFrame();
            if (FAILED(m_renderResult)) break;

            // TODO: 나중에 추가
            // m_physics->Update(deltaTime);
            // m_audio->Update();
        }

        if (FAILED(m_renderResult))
        {
            LOG_ERROR(LogCategory::Engine, L"Rendering failed: {:#x}", static_cast<uint32_t>(m_renderResult));
        }
        const HRESULT shutdown = Shutdown();
        return FAILED(m_renderResult) || FAILED(shutdown) ? -1 : 0;
    }

    HRESULT Engine::Shutdown()
    {
        m_running = false;
        if (!m_initialized) return S_OK;
        m_shutdownAttempted = true;
        HRESULT hr = m_renderer->Shutdown();
        if (FAILED(hr))
        {
            LOG_ERROR(LogCategory::Engine, L"GPU shutdown failed: {:#x}", static_cast<uint32_t>(hr));
            return hr;
        }
        m_initialized = false;
        m_renderer.reset();
        m_window.Destroy();
        LOG_INFO(LogCategory::Engine, L"Shutdown complete");
        Logger::Get().Shutdown();
        return S_OK;
    }

    void Engine::SetupWindowCallbacks()
    {
        // 키보드 콜백
        m_window.SetKeyboardCallback([this](const KeyboardEvent& event) {
            this->OnKeyboard(event);
        });

        // 리사이즈 콜백
        m_window.SetResizeCallback([this](int width, int height) {
            this->OnResize(width, height);
        });
    }

    void Engine::OnResize(int width, int height)
    {
        if (m_renderer && m_running && SUCCEEDED(m_renderResult))
        {
            m_renderResult = m_renderer->OnResize(width, height);
            if (FAILED(m_renderResult)) m_running = false;
        }
    }

    void Engine::OnKeyboard(const KeyboardEvent& event)
    {
        // ESC 키로 종료
        if (event.isPressed && event.keyCode == VK_ESCAPE)
        {
            LOG_INFO(LogCategory::Engine, L"ESC pressed, exiting...");
            m_running = false;
        }
    }
}
