/**
 * @file CommandListManager.cpp
 * @brief Command Allocator와 Command List 풀링 관리 구현
 */

#include "CommandListManager.h"
#include "CommandQueue.h"
#ifdef DX12_FRAME_TESTS
#include <FrameFaults.h>
#endif
#include <Utils/Logger.h>

namespace DX12GameEngine
{
    CommandListManager::CommandListManager()
        : m_device(nullptr)
        , m_type(D3D12_COMMAND_LIST_TYPE_DIRECT)
        , m_initialized(false)
        , m_fenceValues{}
        , m_currentFrameIndex(0)
    {
    }

    CommandListManager::~CommandListManager()
    {
        if (m_initialized)
        {
            LOG_INFO(LogCategory::Renderer, L"CommandListManager destroyed");
        }
    }

    bool CommandListManager::Initialize(ID3D12Device* device, D3D12_COMMAND_LIST_TYPE type,
                                         uint32_t initialListCount)
    {
        if (m_initialized)
        {
            LOG_WARNING(LogCategory::Renderer, L"CommandListManager already initialized");
            return true;
        }

        if (!device)
        {
            LOG_ERROR(LogCategory::Renderer, L"CommandListManager::Initialize - device is null");
            return false;
        }

        m_device = device;
        m_type = type;

        // 프레임별 Allocator 생성
        for (uint32_t i = 0; i < kMaxFramesInFlight; i++)
        {
            HRESULT hr = device->CreateCommandAllocator(type, IID_PPV_ARGS(&m_allocators[i]));
            if (FAILED(hr))
            {
                LOG_ERROR(LogCategory::Renderer,
                          L"Failed to create CommandAllocator[{}] (HRESULT: {:#x})",
                          i, static_cast<uint32_t>(hr));
                return false;
            }
            m_fenceValues[i] = 0;
        }

        LOG_INFO(LogCategory::Renderer,
                 L"Created {} CommandAllocators for frame buffering",
                 kMaxFramesInFlight);

        // 초기 CommandList 풀 생성
        for (uint32_t i = 0; i < initialListCount; i++)
        {
            if (FAILED(CreateNewCommandList())) return false;
        }

        LOG_INFO(LogCategory::Renderer,
                 L"Created {} CommandLists in pool",
                 initialListCount);

        m_initialized = true;
        m_currentFrameIndex = 0;

        LOG_INFO(LogCategory::Renderer, L"CommandListManager initialized");

        return true;
    }

    HRESULT CommandListManager::BeginFrame(CommandQueue& queue, DWORD timeoutMs)
    {
        if (!m_initialized || m_phase != Phase::Idle || queue.GetType() != m_type ||
            (m_queue && m_queue != &queue)) return E_UNEXPECTED;

        HRESULT hr = queue.WaitForFenceValue(m_fenceValues[m_currentFrameIndex], timeoutMs);
        if (FAILED(hr)) return hr;
#ifdef DX12_FRAME_TESTS
        ++FrameFaults::resets;
#endif
        hr = m_allocators[m_currentFrameIndex]->Reset();
        if (FAILED(hr)) return hr;
        m_queue = &queue;
        m_phase = Phase::Recording;
        return S_OK;
    }

    HRESULT CommandListManager::AcquireList(ID3D12GraphicsCommandList** outBorrowed,
                                             ID3D12PipelineState* pipelineState)
    {
        if (!outBorrowed) return E_POINTER;
        *outBorrowed = nullptr;
        if (m_phase != Phase::Recording || m_borrowed != SIZE_MAX) return E_UNEXPECTED;
        if (m_availableIndices.empty())
        {
            HRESULT hr = CreateNewCommandList();
            if (FAILED(hr)) return hr;
        }

        m_borrowed = m_availableIndices.front();
        m_availableIndices.pop();
        auto* list = m_commandListPool[m_borrowed].Get();
#ifdef DX12_FRAME_TESTS
        if (FrameFaults::acquire) return E_FAIL;
#endif
        HRESULT hr = list->Reset(GetCurrentAllocator(), pipelineState);
        if (FAILED(hr)) return hr;
        m_recordingList = true;
        *outBorrowed = list;
        return S_OK;
    }

    void CommandListManager::AbortFrame(bool closeAttempted)
    {
        if (m_phase != Phase::Recording) return;
        if (m_borrowed != SIZE_MAX)
        {
            if (m_recordingList && !closeAttempted)
            {
                // 외부 참조가 남아 있어도 allocator에 열린 목록을 남기지 않는다.
                (void)m_commandListPool[m_borrowed]->Close();
            }
            m_recordingList = false;
            m_commandListPool[m_borrowed].Reset();
            m_borrowed = SIZE_MAX;
        }
        m_phase = Phase::Idle;
    }

    void CommandListManager::ReturnCommandList(ID3D12GraphicsCommandList* borrowed)
    {
        if (m_phase != Phase::Recording || m_borrowed == SIZE_MAX ||
            m_commandListPool[m_borrowed].Get() != borrowed) return;

        m_availableIndices.push(m_borrowed);
        m_borrowed = SIZE_MAX;
        m_recordingList = false;
        m_beforeSubmit = m_queue->GetCurrentFenceValue();
        m_phase = Phase::Submitted;
    }

    void CommandListManager::EndFrame(uint64_t fenceValue)
    {
        if (m_phase != Phase::Submitted || fenceValue <= m_beforeSubmit ||
            fenceValue > m_queue->GetCurrentFenceValue()) return;
        m_fenceValues[m_currentFrameIndex] = fenceValue;
        m_currentFrameIndex = (m_currentFrameIndex + 1) % kMaxFramesInFlight;
        m_phase = Phase::Idle;
    }

    HRESULT CommandListManager::FinishSubmission(HRESULT presentResult)
    {
        if (m_phase != Phase::Submitted) return E_UNEXPECTED;
        uint64_t value = 0;
        HRESULT hr = m_queue->Signal(value);
        if (FAILED(hr)) return hr;
        EndFrame(value);
        return presentResult;
    }

    ID3D12CommandAllocator* CommandListManager::GetCurrentAllocator() const
    {
        if (!m_initialized)
        {
            return nullptr;
        }
        return m_allocators[m_currentFrameIndex].Get();
    }

    HRESULT CommandListManager::CreateNewCommandList()
    {
        ComPtr<ID3D12GraphicsCommandList> commandList;

        // 현재 프레임의 Allocator로 생성
        HRESULT hr = m_device->CreateCommandList(
            0,
            m_type,
            m_allocators[m_currentFrameIndex].Get(),
            nullptr,
            IID_PPV_ARGS(&commandList));

        if (FAILED(hr))
        {
            LOG_ERROR(LogCategory::Renderer,
                      L"Failed to create CommandList (HRESULT: {:#x})",
                      static_cast<uint32_t>(hr));
            return hr;
        }

        // 생성 직후 Close (Initial 상태로)
        hr = commandList->Close();
        if (FAILED(hr)) return hr;

        size_t index = m_commandListPool.size();
        for (size_t i = 0; i < index; ++i)
        {
            if (!m_commandListPool[i])
            {
                m_commandListPool[i] = commandList;
                m_availableIndices.push(i);
                return S_OK;
            }
        }
        m_commandListPool.push_back(commandList);
        m_availableIndices.push(index);

        return S_OK;
    }
}
