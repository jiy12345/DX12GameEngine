/**
 * @file Renderer.h
 * @brief 렌더링 서브시스템
 *
 * DX12 렌더링 전체를 관리합니다. Device, CommandQueue, SwapChain 등
 * 모든 렌더링 관련 객체를 내부적으로 캡슐화합니다.
 */

#pragma once

#include "SwapChain.h"
#include "DescriptorHeap.h"
#include <Windows.h>
#include <d3dcompiler.h>
#include <memory>
#include <string>

namespace DX12GameEngine
{
    class Device;
    class CommandQueue;
    class CommandListManager;
    class DescriptorHeapManager;

    /**
     * @brief 렌더러 설정
     *
     * 기본값은 EngineDesc에서 빌드 구성에 따라 설정됩니다.
     * 여기서는 타입만 정의합니다.
     */
    struct RendererDesc
    {
        bool enableDebugLayer;  // Debug Layer 활성화
        bool vsync;             // 수직 동기화
        int msaaSamples;        // MSAA 샘플 수 (1, 2, 4, 8)
        bool hdr;               // HDR 렌더링 (나중에)

        // TODO: Phase 2+에서 추가
        // int maxFramesInFlight;   // 동시 처리 프레임 수
        // bool raytracing;         // 레이트레이싱 활성화

        // 기본 생성자 (EngineDesc에서 설정)
        RendererDesc()
            : enableDebugLayer(false)
            , vsync(true)
            , msaaSamples(1)
            , hdr(false)
        {
        }
    };

    /**
     * @brief 렌더링 서브시스템
     *
     * DX12 렌더링 파이프라인 전체를 관리합니다.
     * Device, CommandQueue, SwapChain 등 내부 구현은 완전히 캡슐화되어
     * 외부에 노출되지 않습니다.
     */
    class Renderer
    {
    public:
        Renderer();
        ~Renderer();

        // 복사 및 이동 금지
        Renderer(const Renderer&) = delete;
        Renderer& operator=(const Renderer&) = delete;
        Renderer(Renderer&&) = delete;
        Renderer& operator=(Renderer&&) = delete;

        /**
         * @brief 렌더러 초기화
         * @param hwnd 렌더링할 윈도우 핸들
         * @param width 윈도우 너비
         * @param height 윈도우 높이
         * @param desc 렌더러 설정
         * @return 성공 시 true
         */
        bool Initialize(HWND hwnd, int width, int height, const RendererDesc& desc);

        /**
         * @brief 프레임 시작
         */
        [[nodiscard]] HRESULT BeginFrame();

        /**
         * @brief 렌더링 수행
         */
        void RenderFrame();

        /**
         * @brief 프레임 종료
         */
        [[nodiscard]] HRESULT EndFrame();

        /// 신규 제출을 막고 마지막 GPU 작업까지 기다린다. 실패하면 재시도할 수 있다.
        [[nodiscard]] HRESULT Shutdown(DWORD timeoutMs = 5000);

        /**
         * @brief 윈도우 리사이즈 처리
         * @param width 새 너비
         * @param height 새 높이
         */
        [[nodiscard]] HRESULT OnResize(int width, int height);

        /**
         * @brief 현재 백 버퍼의 RTV 핸들 가져오기
         * @return 현재 백 버퍼에 대한 CPU 디스크립터 핸들
         */
        D3D12_CPU_DESCRIPTOR_HANDLE GetCurrentRtvHandle() const;

    private:
        // DX12 객체들 (완전히 캡슐화, 외부 노출 없음)
        std::unique_ptr<Device> m_device;
        std::unique_ptr<CommandQueue> m_commandQueue;
        std::unique_ptr<CommandListManager> m_commandListManager;
        std::unique_ptr<SwapChain> m_swapChain;
        std::unique_ptr<DescriptorHeapManager> m_descriptorHeapManager;

        /**
         * @brief 백 버퍼에 대한 RTV 생성
         * @return 성공 시 true
         */
        bool CreateRenderTargetViews();

        /**
         * @brief RTV 해제
         */
        [[nodiscard]] bool ReleaseRenderTargetViews();

        /**
         * @brief HLSL 셰이더 컴파일
         * @param filename 셰이더 파일 경로
         * @param entryPoint 진입점 함수명
         * @param target 셰이더 모델 (예: "vs_5_0", "ps_5_0")
         * @return 컴파일된 셰이더 Blob (실패 시 nullptr)
         */
        ComPtr<ID3DBlob> CompileShader(const std::wstring& filename,
            const std::string& entryPoint, const std::string& target);

        /**
         * @brief Root Signature 생성
         * @return 성공 시 true
         */
        bool CreateRootSignature();

        /**
         * @brief Pipeline State Object 생성
         * @return 성공 시 true
         */
        bool CreatePipelineState();

        /**
         * @brief 삼각형 Vertex Buffer 생성
         * @return 성공 시 true
         */
        bool CreateTriangleVertexBuffer();

        // RTV 핸들 (백 버퍼별)
        DescriptorHandle m_rtvHandles[kBackBufferCount];

        // 파이프라인 객체
        ComPtr<ID3D12RootSignature> m_rootSignature;
        ComPtr<ID3D12PipelineState> m_pipelineState;

        // Vertex Buffer
        ComPtr<ID3D12Resource> m_vertexBuffer;
        D3D12_VERTEX_BUFFER_VIEW m_vertexBufferView;

        // 현재 프레임의 커맨드 리스트 (BeginFrame에서 획득, EndFrame에서 반환)
        ID3D12GraphicsCommandList* m_commandList;

        // 상태
        bool m_initialized;
        bool m_stopping = false;
        bool m_rtvReleaseFailed = false;
        bool m_shutdownAttempted = false;
        int m_width;
        int m_height;
    };
}
