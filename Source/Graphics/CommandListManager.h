/**
 * @file CommandListManager.h
 * @brief Command Allocator와 Command List 풀링 관리
 *
 * 프레임 기반 Allocator 풀링과 CommandList 재사용을 관리합니다.
 * Triple Buffering(3프레임)을 기본으로 사용합니다.
 */

#pragma once

#include <d3d12.h>
#include <wrl/client.h>
#include <vector>
#include <queue>
#include <cstdint>

namespace DX12GameEngine
{
    class CommandQueue;
    using Microsoft::WRL::ComPtr;

    /** @brief 동시 처리 가능한 최대 프레임 수 */
    static constexpr uint32_t kMaxFramesInFlight = 3;

    /**
     * @brief Command Allocator와 Command List 풀링 관리자
     *
     * 프레임 기반으로 Allocator를 관리하고, CommandList를 풀링하여
     * 효율적인 재사용을 지원합니다.
     *
     * 사용 흐름:
     * 1. BeginFrame() - 현재 프레임의 Allocator 준비
     * 2. AcquireList() - CommandList 획득
     * 3. 명령 기록 후 Close()
     * 4. ReturnCommandList() - CommandList 반환
     * 5. EndFrame() - 프레임 종료 및 Fence 값 기록
     */
    class CommandListManager
    {
    public:
        CommandListManager();
        ~CommandListManager();

        // 복사 및 이동 금지
        CommandListManager(const CommandListManager&) = delete;
        CommandListManager& operator=(const CommandListManager&) = delete;
        CommandListManager(CommandListManager&&) = delete;
        CommandListManager& operator=(CommandListManager&&) = delete;

        /**
         * @brief 초기화
         * @param device D3D12 디바이스
         * @param type Command List 타입 (Direct, Compute, Copy)
         * @param initialListCount 초기 CommandList 풀 크기
         * @return 성공 시 true
         */
        bool Initialize(ID3D12Device* device, D3D12_COMMAND_LIST_TYPE type,
                        uint32_t initialListCount = 4);

        /**
         * @brief 슬롯 완료 후에만 allocator를 재설정한다. 동일 큐를 사용한다.
         */
        [[nodiscard]] HRESULT BeginFrame(CommandQueue& queue, DWORD timeoutMs);

        /// 한 번에 목록 하나를 빌린다. 호출자가 Release하지 않는다.
        [[nodiscard]] HRESULT AcquireList(ID3D12GraphicsCommandList** outBorrowed,
                                          ID3D12PipelineState* pipelineState = nullptr);

        /// 제출 전 실패한 목록을 풀에서 제거하고 슬롯은 유지한다.
        void AbortFrame(bool closeAttempted = false);

        /// 제출한 목록을 한 번 반환한다. 이후에는 AbortFrame으로 취소할 수 없다.
        void ReturnCommandList(ID3D12GraphicsCommandList* borrowed);

        /// 제출 이후 성공한 큐 신호로만 슬롯을 진행한다.
        void EndFrame(uint64_t fenceValue);

        /// 표시 오류가 있어도 신호를 기록한다. 실패 시 신호 오류가 우선한다.
        [[nodiscard]] HRESULT FinishSubmission(HRESULT presentResult);

        /**
         * @brief 현재 프레임의 Allocator 가져오기
         * @return 현재 프레임의 CommandAllocator
         */
        ID3D12CommandAllocator* GetCurrentAllocator() const;

        /**
         * @brief 현재 프레임 인덱스 가져오기
         * @return 현재 프레임 인덱스 (0 ~ kMaxFramesInFlight-1)
         */
        uint32_t GetCurrentFrameIndex() const { return m_currentFrameIndex; }

    private:
        /**
         * @brief 새 CommandList 생성
         * @return 목록 생성 및 초기 Close 결과
         */
        HRESULT CreateNewCommandList();

        enum class Phase { Idle, Recording, Submitted };
        Phase m_phase = Phase::Idle;
        CommandQueue* m_queue = nullptr; // 비소유, 슬롯 fence의 기준 큐
        uint64_t m_beforeSubmit = 0;
        size_t m_borrowed = SIZE_MAX;
        bool m_recordingList = false;

        ID3D12Device* m_device;
        D3D12_COMMAND_LIST_TYPE m_type;
        bool m_initialized;

        // 프레임별 Allocator (Triple Buffering)
        ComPtr<ID3D12CommandAllocator> m_allocators[kMaxFramesInFlight];
        uint64_t m_fenceValues[kMaxFramesInFlight];
        uint32_t m_currentFrameIndex;

        // CommandList 풀
        std::vector<ComPtr<ID3D12GraphicsCommandList>> m_commandListPool;
        std::queue<size_t> m_availableIndices;  // 사용 가능한 CommandList 인덱스
    };
}
