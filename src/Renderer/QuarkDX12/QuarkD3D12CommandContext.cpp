#include "QuarkD3D12CommandContext.hpp"
#include "../QuarkIRenderer.hpp"

#if defined(_WIN32)
#include <algorithm>
#include <cmath>
#include <cstring>

namespace qci
{
    namespace
    {
        constexpr D3D12_RESOURCE_STATES SHADER_RESOURCE_STATE =
            D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
        constexpr uint64_t OUT_OF_FRAME_UPLOAD_LIMIT = 256ull * 1024ull * 1024ull;
        constexpr UINT NO_ATTRIBUTE = 0xFFFFFFFFu;
        constexpr LONG MAX_SCISSOR = D3D12_VIEWPORT_BOUNDS_MAX;
        constexpr UINT UNTEXTURED_STRIDE_FLOATS = 16;
        constexpr UINT TEXTURED_STRIDE_FLOATS = 22;
        constexpr UINT NORMAL_MAP_SLOT = 6;
        constexpr UINT INSTANCE_SLOT = 10;

        D3D12_PRIMITIVE_TOPOLOGY_TYPE TopologyType(D3D_PRIMITIVE_TOPOLOGY topology)
        {
            switch (topology)
            {
                case D3D_PRIMITIVE_TOPOLOGY_LINELIST:
                case D3D_PRIMITIVE_TOPOLOGY_LINESTRIP:
                    return D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
                case D3D_PRIMITIVE_TOPOLOGY_POINTLIST:
                    return D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT;
                default:
                    return D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
            }
        }

        bool SameVertexBuffer(const D3D12_VERTEX_BUFFER_VIEW& left, const D3D12_VERTEX_BUFFER_VIEW& right)
        {
            return left.BufferLocation == right.BufferLocation && left.SizeInBytes == right.SizeInBytes &&
                left.StrideInBytes == right.StrideInBytes;
        }

        bool SameIndexBuffer(const D3D12_INDEX_BUFFER_VIEW& left, const D3D12_INDEX_BUFFER_VIEW& right)
        {
            return left.BufferLocation == right.BufferLocation && left.SizeInBytes == right.SizeInBytes &&
                left.Format == right.Format;
        }
    } // anonymous

    void CD3D12CommandContext::Initialize(CD3D12Device& device, CD3D12SwapChain& swapChain, CD3D12Pipeline& pipeline,
                                          CD3D12Resources& resources, int width, int height)
    {
        m_pDevice = &device;
        m_pSwapChain = &swapChain;
        m_pPipeline = &pipeline;
        m_pResources = &resources;
        m_DefaultWidth = width;
        m_DefaultHeight = height;
        m_ActiveWidth = width;
        m_ActiveHeight = height;
        m_ViewportWidth = width;
        m_ViewportHeight = height;
        m_FrameIndex = 0;

        ID3D12Device* pNativeDevice = device.Get();
        for (SFrameResources& frame : m_aFrames)
        {
            d3d12::ThrowIfFailed(
                pNativeDevice->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&frame.m_Allocator)),
                "ID3D12Device::CreateCommandAllocator");
            d3d12::ThrowIfFailed(pNativeDevice->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                                                                       IID_PPV_ARGS(&frame.m_CopyAllocator)),
                                 "ID3D12Device::CreateCommandAllocator");
            frame.m_FenceValue = 0;
        }
        d3d12::ThrowIfFailed(pNativeDevice->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
                                                              m_aFrames[0].m_Allocator.Get(), nullptr,
                                                              IID_PPV_ARGS(&m_List)),
                             "ID3D12Device::CreateCommandList");
        m_List->Close();
        d3d12::ThrowIfFailed(pNativeDevice->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
                                                              m_aFrames[0].m_CopyAllocator.Get(), nullptr,
                                                              IID_PPV_ARGS(&m_CopyList)),
                             "ID3D12Device::CreateCommandList");
        m_CopyList->Close();
        m_Recording = false;

        const D3D12_HEAP_PROPERTIES uploadHeap = d3d12::HeapProperties(D3D12_HEAP_TYPE_UPLOAD);
        const D3D12_RESOURCE_DESC nullDesc = d3d12::BufferDesc(MAX_CONSTANT_BUFFER_BYTES);
        d3d12::ThrowIfFailed(pNativeDevice->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &nullDesc,
                                                                    D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                                                                    IID_PPV_ARGS(&m_NullConstants)),
                             "ID3D12Device::CreateCommittedResource null constants");
        void* pMapped = nullptr;
        const D3D12_RANGE noRead{ 0, 0 };
        if (SUCCEEDED(m_NullConstants->Map(0, &noRead, &pMapped)))
        {
            std::memset(pMapped, 0, MAX_CONSTANT_BUFFER_BYTES);
            m_NullConstants->Unmap(0, nullptr);
        }
        m_NullConstantsGpu = m_NullConstants->GetGPUVirtualAddress();

        static constexpr uint8_t WHITE_PIXEL[4] = { 255, 255, 255, 255 };
        m_WhiteTexture = resources.CreateTexture(WHITE_PIXEL, 1, 1);
        m_pWhiteTexture = resources.ShaderResource(m_WhiteTexture.m_Id);

        m_vBatchVertices.reserve(BATCH_MAX_VERTICES);
        m_vBatchIndices.reserve(BATCH_MAX_VERTICES);
        m_vBatchDrawItems.reserve(BATCH_MAX_VERTICES);
        m_vQueued3DVertices.reserve(65536 * 22);
        m_vQueued3DConstants.reserve(65536);
        m_vQueued3DDraws.reserve(1024);
        m_vQueued3DInstances.reserve(MAX_3D_INSTANCES);

        TraceLog(LogLevel::Trace, "D3D12",
                 TextFormat("Command context initialized (%u frames in flight).", D3D12_FRAMES_IN_FLIGHT));
    }

    void CD3D12CommandContext::Shutdown()
    {
        if (m_pDevice)
        {
            if (m_Recording)
            {
                m_List->Close();
                m_Recording = false;
            }
            m_pDevice->WaitIdle();
        }
        m_vRetired.clear();
        if (m_pResources && m_WhiteTexture.m_Id != 0)
        {
            m_pResources->DestroyTexture(m_WhiteTexture.m_Id);
        }
        m_vRetired.clear();
        m_WhiteTexture = {};
        m_pWhiteTexture = nullptr;
        m_List.Reset();
        m_CopyList.Reset();
        for (SFrameResources& frame : m_aFrames)
        {
            frame = {};
        }
        m_NullConstants.Reset();
        m_NullConstantsGpu = 0;
        m_vQueued3DDraws.clear();
        m_vQueued3DVertices.clear();
        m_vQueued3DConstants.clear();
        m_vQueued3DInstances.clear();
        m_vBatchVertices.clear();
        m_vBatchIndices.clear();
        m_vBatchDrawItems.clear();
        m_vOverlayVertices.clear();
        m_vOverlayIndices.clear();
        m_vOverlayDrawItems.clear();
        m_DrawingDebugOverlay = false;
        m_ShaderOverride = {};
        m_vOverrideConstants.clear();
        m_Camera2D = {};
        m_Camera2DActive = false;
        m_FrameActive = false;
        m_BackBufferAcquired = false;
        m_HasActiveRtv = false;
        m_HasActiveDsv = false;
        m_pActiveRenderTexture = nullptr;
        m_pDevice = nullptr;
        m_pSwapChain = nullptr;
        m_pPipeline = nullptr;
        m_pResources = nullptr;

        TraceLog(LogLevel::Trace, "D3D12", "Command context shut down.");
    }

    void CD3D12CommandContext::ProcessRetired()
    {
        while (!m_vRetired.empty() && m_pDevice->IsComplete(m_vRetired.front().m_FenceValue))
        {
            m_vRetired.pop_front();
        }
    }

    void CD3D12CommandContext::Retire(std::shared_ptr<void> object)
    {
        if (!object)
        {
            return;
        }
        if (!m_pDevice)
        {
            return;
        }
        m_vRetired.push_back({ m_pDevice->NextFenceValue(), std::move(object) });
    }

    void CD3D12CommandContext::RetirePipelines(std::vector<Microsoft::WRL::ComPtr<ID3D12PipelineState>>& vPipelines)
    {
        for (Microsoft::WRL::ComPtr<ID3D12PipelineState>& pipelineState : vPipelines)
        {
            Retire(std::make_shared<Microsoft::WRL::ComPtr<ID3D12PipelineState>>(std::move(pipelineState)));
        }
        vPipelines.clear();
        if (m_Bindings.m_pPipelineState)
        {
            m_Bindings.m_pPipelineState = nullptr;
        }
    }

    CD3D12CommandContext::SUploadPage* CD3D12CommandContext::CreateUploadPage(uint64_t bytes)
    {
        SUploadPage page{};
        page.m_Size = std::max(bytes, UPLOAD_PAGE_BYTES);
        const D3D12_HEAP_PROPERTIES heap = d3d12::HeapProperties(D3D12_HEAP_TYPE_UPLOAD);
        const D3D12_RESOURCE_DESC desc = d3d12::BufferDesc(page.m_Size);
        if (FAILED(m_pDevice->Get()->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
                                                             D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                                                             IID_PPV_ARGS(&page.m_Resource))))
        {
            TraceLog(LogLevel::Error, "D3D12",
                     TextFormat("Failed to allocate upload page (%llu bytes).",
                                static_cast<unsigned long long>(page.m_Size)));
            return nullptr;
        }
        void* pMapped = nullptr;
        const D3D12_RANGE noRead{ 0, 0 };
        if (FAILED(page.m_Resource->Map(0, &noRead, &pMapped)))
        {
            return nullptr;
        }
        page.m_pCpu = static_cast<uint8_t*>(pMapped);
        page.m_Gpu = page.m_Resource->GetGPUVirtualAddress();
        std::vector<SUploadPage>& vPages = m_aFrames[m_FrameIndex].m_vUploadPages;
        vPages.push_back(std::move(page));
        return &vPages.back();
    }

    CD3D12CommandContext::SDynamicPage* CD3D12CommandContext::CreateDynamicPage(uint64_t bytes)
    {
        SDynamicPage page{};
        page.m_Size = d3d12::AlignUp(std::max(bytes, DYNAMIC_PAGE_BYTES), 65536);
        const D3D12_RESOURCE_DESC desc = d3d12::BufferDesc(page.m_Size);
        const D3D12_HEAP_PROPERTIES uploadHeap = d3d12::HeapProperties(D3D12_HEAP_TYPE_UPLOAD);
        const D3D12_HEAP_PROPERTIES defaultHeap = d3d12::HeapProperties(D3D12_HEAP_TYPE_DEFAULT);
        if (FAILED(m_pDevice->Get()->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &desc,
                                                             D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                                                             IID_PPV_ARGS(&page.m_Upload))) ||
            FAILED(m_pDevice->Get()->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &desc,
                                                             D3D12_RESOURCE_STATE_COMMON, nullptr,
                                                             IID_PPV_ARGS(&page.m_Resource))))
        {
            TraceLog(LogLevel::Error, "D3D12",
                     TextFormat("Failed to allocate dynamic page (%llu bytes).",
                                static_cast<unsigned long long>(page.m_Size)));
            return nullptr;
        }
        void* pMapped = nullptr;
        const D3D12_RANGE noRead{ 0, 0 };
        if (FAILED(page.m_Upload->Map(0, &noRead, &pMapped)))
        {
            return nullptr;
        }
        page.m_pCpu = static_cast<uint8_t*>(pMapped);
        page.m_Gpu = page.m_Resource->GetGPUVirtualAddress();
        std::vector<SDynamicPage>& vPages = m_aFrames[m_FrameIndex].m_vDynamicPages;
        vPages.push_back(std::move(page));
        return &vPages.back();
    }

    bool CD3D12CommandContext::AllocateDynamic(uint64_t bytes, uint64_t alignment, SD3D12UploadSlice& out)
    {
        if (!m_pDevice || bytes == 0)
        {
            return false;
        }
        std::vector<SDynamicPage>& vPages = m_aFrames[m_FrameIndex].m_vDynamicPages;
        SDynamicPage* pPage = vPages.empty() ? nullptr : &vPages.back();
        uint64_t offset = pPage ? d3d12::AlignUp(pPage->m_Offset, alignment) : 0;
        if (!pPage || offset + bytes > pPage->m_Size)
        {
            pPage = CreateDynamicPage(bytes + alignment);
            if (!pPage)
            {
                return false;
            }
            offset = 0;
        }
        pPage->m_Offset = offset + bytes;
        out.m_pResource = pPage->m_Resource.Get();
        out.m_pCpu = pPage->m_pCpu + offset;
        out.m_Gpu = pPage->m_Gpu + offset;
        out.m_Offset = offset;
        if (!m_FrameActive)
        {
            m_OutOfFrameUploadBytes += bytes;
        }
        return true;
    }

    void CD3D12CommandContext::SubmitDynamicCopies()
    {
        SFrameResources& frame = m_aFrames[m_FrameIndex];
        bool pending = false;
        for (const SDynamicPage& page : frame.m_vDynamicPages)
        {
            pending = pending || page.m_Offset > page.m_CopiedOffset;
        }
        if (!pending || FAILED(m_CopyList->Reset(frame.m_CopyAllocator.Get(), nullptr)))
        {
            return;
        }
        for (SDynamicPage& page : frame.m_vDynamicPages)
        {
            if (page.m_Offset > page.m_CopiedOffset)
            {
                m_CopyList->CopyBufferRegion(page.m_Resource.Get(), page.m_CopiedOffset, page.m_Upload.Get(),
                                             page.m_CopiedOffset, page.m_Offset - page.m_CopiedOffset);
                page.m_CopiedOffset = page.m_Offset;
            }
        }
        if (SUCCEEDED(m_CopyList->Close()))
        {
            ID3D12CommandList* apLists[] = { m_CopyList.Get() };
            m_pDevice->Queue()->ExecuteCommandLists(1, apLists);
        }
    }

    bool CD3D12CommandContext::AllocateUpload(uint64_t bytes, uint64_t alignment, SD3D12UploadSlice& out)
    {
        if (!m_pDevice || bytes == 0)
        {
            return false;
        }
        std::vector<SUploadPage>& vPages = m_aFrames[m_FrameIndex].m_vUploadPages;
        SUploadPage* pPage = vPages.empty() ? nullptr : &vPages.back();
        uint64_t offset = pPage ? d3d12::AlignUp(pPage->m_Offset, alignment) : 0;
        if (!pPage || offset + bytes > pPage->m_Size)
        {
            pPage = CreateUploadPage(bytes + alignment);
            if (!pPage)
            {
                return false;
            }
            offset = 0;
        }
        pPage->m_Offset = offset + bytes;
        out.m_pResource = pPage->m_Resource.Get();
        out.m_pCpu = pPage->m_pCpu + offset;
        out.m_Gpu = pPage->m_Gpu + offset;
        out.m_Offset = offset;
        if (!m_FrameActive)
        {
            m_OutOfFrameUploadBytes += bytes;
        }
        return true;
    }

    void CD3D12CommandContext::ResetUploads(SFrameResources& frame)
    {
        if (frame.m_vUploadPages.size() > 1)
        {
            frame.m_vUploadPages.resize(1);
        }
        for (SUploadPage& page : frame.m_vUploadPages)
        {
            page.m_Offset = 0;
        }
        if (frame.m_vDynamicPages.size() > 1)
        {
            frame.m_vDynamicPages.resize(1);
        }
        for (SDynamicPage& page : frame.m_vDynamicPages)
        {
            page.m_Offset = 0;
            page.m_CopiedOffset = 0;
        }
        m_UploadedLightsVersion = 0;
        m_UploadedSoftClipVersion = 0;
        m_OverrideConstantsGpu = 0;
        m_OutOfFrameUploadBytes = 0;
    }

    bool CD3D12CommandContext::OpenList(bool resetUploads)
    {
        SFrameResources& frame = m_aFrames[m_FrameIndex];
        m_pDevice->WaitForValue(frame.m_FenceValue);
        ProcessRetired();
        if (FAILED(frame.m_Allocator->Reset()) || FAILED(frame.m_CopyAllocator->Reset()) ||
            FAILED(m_List->Reset(frame.m_Allocator.Get(), nullptr)))
        {
            TraceLog(LogLevel::Error, "D3D12", "Failed to reset the command list.");
            return false;
        }
        if (resetUploads)
        {
            ResetUploads(frame);
        }
        m_RingCursor = 0;
        m_LastTableValid = false;
        m_Recording = true;
        ResetBindings();
        BindHeaps();
        if (m_HasActiveRtv)
        {
            BindTargets();
        }
        return true;
    }

    bool CD3D12CommandContext::EnsureRecording()
    {
        if (m_Recording)
        {
            return true;
        }
        return m_pDevice && OpenList(true);
    }

    bool CD3D12CommandContext::Submit()
    {
        if (!m_Recording)
        {
            return true;
        }
        m_Recording = false;
        if (FAILED(m_List->Close()))
        {
            TraceLog(LogLevel::Error, "D3D12", "Failed to close the command list.");
            return false;
        }
        SubmitDynamicCopies();
        ID3D12CommandList* apLists[] = { m_List.Get() };
        m_pDevice->Queue()->ExecuteCommandLists(1, apLists);
        return true;
    }

    bool CD3D12CommandContext::ExecuteAndWait(bool resetUploads)
    {
        if (!m_pDevice)
        {
            return false;
        }
        if (!m_Recording)
        {
            return true;
        }
        const bool submitted = Submit();
        const uint64_t value = m_pDevice->Signal();
        m_pDevice->WaitForValue(value);
        m_aFrames[m_FrameIndex].m_FenceValue = value;
        ProcessRetired();
        return OpenList(resetUploads) && submitted;
    }

    bool CD3D12CommandContext::ExecuteAndWait()
    {
        return ExecuteAndWait(false);
    }

    ID3D12GraphicsCommandList* CD3D12CommandContext::BeginUpload()
    {
        return EnsureRecording() ? m_List.Get() : nullptr;
    }

    void CD3D12CommandContext::EndUpload()
    {
        if (!m_FrameActive && m_OutOfFrameUploadBytes > OUT_OF_FRAME_UPLOAD_LIMIT)
        {
            ExecuteAndWait(true);
        }
    }

    void CD3D12CommandContext::TransitionResource(SD3D12TrackedResource& resource, D3D12_RESOURCE_STATES state)
    {
        if (!resource.m_Resource || resource.m_State == state || !EnsureRecording())
        {
            return;
        }
        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = resource.m_Resource.Get();
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore = resource.m_State;
        barrier.Transition.StateAfter = state;
        m_List->ResourceBarrier(1, &barrier);
        resource.m_State = state;
    }

    void CD3D12CommandContext::ResetBindings()
    {
        m_Bindings = {};
    }

    void CD3D12CommandContext::BindHeaps()
    {
        ID3D12DescriptorHeap* apHeaps[] = { m_pResources->ShaderVisibleHeap(), m_pPipeline->SamplerHeap() };
        m_List->SetDescriptorHeaps(2, apHeaps);
        m_List->SetGraphicsRootSignature(m_pPipeline->RootSignature());
    }

    void CD3D12CommandContext::BindTargets()
    {
        if (!m_Recording)
        {
            return;
        }
        if (m_HasActiveRtv)
        {
            m_List->OMSetRenderTargets(1, &m_ActiveRtv, FALSE, m_HasActiveDsv ? &m_ActiveDsv : nullptr);
        }
        const D3D12_VIEWPORT viewport{
            0.0f, 0.0f, static_cast<float>(m_ViewportWidth), static_cast<float>(m_ViewportHeight), 0.0f, 1.0f
        };
        m_List->RSSetViewports(1, &viewport);
        m_Bindings.m_ScissorValid = false;
    }

    void CD3D12CommandContext::BindDefaultTarget()
    {
        if (!m_pSwapChain)
        {
            return;
        }
        m_pActiveRenderTexture = nullptr;
        m_ActiveRtv = m_Resolved ? m_pSwapChain->BackBufferView() : m_pSwapChain->RenderTargetView();
        m_HasActiveRtv = true;
        m_HasActiveDsv = !m_Resolved;
        if (m_HasActiveDsv)
        {
            m_ActiveDsv = m_pSwapChain->DepthStencilView();
        }
        m_ActiveSamples = m_Resolved ? 1u : static_cast<uint8_t>(std::max(1u, m_pSwapChain->MSAASamples()));
        BindTargets();
    }

    void CD3D12CommandContext::RefreshViewport(int width, int height)
    {
        m_ViewportWidth = width;
        m_ViewportHeight = height;
        if (m_Recording)
        {
            const D3D12_VIEWPORT viewport{
                0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f, 1.0f
            };
            m_List->RSSetViewports(1, &viewport);
        }
    }

    void CD3D12CommandContext::SetDefaultViewportSize(int width, int height)
    {
        m_DefaultWidth = width;
        m_DefaultHeight = height;
    }

    void CD3D12CommandContext::BeginDrawing()
    {
        if (!m_pSwapChain || !EnsureRecording())
        {
            return;
        }

        if (m_pActiveRenderTexture)
        {
            TransitionResource(m_pActiveRenderTexture->m_Color, SHADER_RESOURCE_STATE);
            m_pActiveRenderTexture = nullptr;
        }
        if (!m_BackBufferAcquired)
        {
            TransitionResource(m_pSwapChain->BackBuffer(), D3D12_RESOURCE_STATE_RENDER_TARGET);
            m_BackBufferAcquired = true;
            m_Resolved = false;
        }
        m_FrameActive = true;
        m_ActiveWidth = m_DefaultWidth > 0 ? m_DefaultWidth : m_ActiveWidth;
        m_ActiveHeight = m_DefaultHeight > 0 ? m_DefaultHeight : m_ActiveHeight;
        m_ViewportWidth = m_ActiveWidth;
        m_ViewportHeight = m_ActiveHeight;
        BindDefaultTarget();
    }

    void CD3D12CommandContext::Resolve()
    {
        if (m_Resolved || !m_BackBufferAcquired || !EnsureRecording())
        {
            return;
        }
        if (m_pSwapChain->HasMsaaTarget())
        {
            SD3D12TrackedResource& msaa = m_pSwapChain->MsaaColor();
            SD3D12TrackedResource& backBuffer = m_pSwapChain->BackBuffer();
            TransitionResource(msaa, D3D12_RESOURCE_STATE_RESOLVE_SOURCE);
            TransitionResource(backBuffer, D3D12_RESOURCE_STATE_RESOLVE_DEST);
            m_List->ResolveSubresource(backBuffer.m_Resource.Get(), 0, msaa.m_Resource.Get(), 0, D3D12_COLOR_FORMAT);
            TransitionResource(msaa, D3D12_RESOURCE_STATE_RENDER_TARGET);
            TransitionResource(backBuffer, D3D12_RESOURCE_STATE_RENDER_TARGET);
        }
        m_Resolved = true;
    }

    ID3D12GraphicsCommandList* CD3D12CommandContext::BeginExternalRendering()
    {
        if (!m_pSwapChain || !m_BackBufferAcquired)
        {
            return nullptr;
        }
        FlushBatch();
        if (m_pActiveRenderTexture)
        {
            TransitionResource(m_pActiveRenderTexture->m_Color, SHADER_RESOURCE_STATE);
            m_pActiveRenderTexture = nullptr;
        }
        Resolve();
        if (!EnsureRecording())
        {
            return nullptr;
        }
        m_ViewportWidth = m_DefaultWidth;
        m_ViewportHeight = m_DefaultHeight;
        BindDefaultTarget();
        return m_List.Get();
    }

    void CD3D12CommandContext::EndExternalRendering()
    {
        if (!m_Recording)
        {
            return;
        }
        ResetBindings();
        BindHeaps();
        BindTargets();
    }

    void CD3D12CommandContext::Present(bool vsync)
    {
        if (!m_pDevice || !m_pSwapChain || !m_BackBufferAcquired)
        {
            FlushBatch();
            m_vOverlayVertices.clear();
            m_vOverlayIndices.clear();
            m_vOverlayDrawItems.clear();
            return;
        }

        FlushBatch();
        if (m_pActiveRenderTexture)
        {
            TransitionResource(m_pActiveRenderTexture->m_Color, SHADER_RESOURCE_STATE);
            m_pActiveRenderTexture = nullptr;
        }
        Resolve();
        BindDefaultTarget();
        FlushDebugOverlay();
        TransitionResource(m_pSwapChain->BackBuffer(), D3D12_RESOURCE_STATE_PRESENT);

        Submit();
        m_aFrames[m_FrameIndex].m_FenceValue = m_pDevice->Signal();
        m_pSwapChain->Present(vsync);

        m_FrameActive = false;
        m_BackBufferAcquired = false;
        m_Resolved = false;
        m_HasActiveRtv = false;
        m_HasActiveDsv = false;
        m_FrameIndex = (m_FrameIndex + 1) % D3D12_FRAMES_IN_FLIGHT;
        ProcessRetired();
    }

    void CD3D12CommandContext::Clear(Color color)
    {
        if (!m_HasActiveRtv)
        {
            return;
        }

        FlushBatch();
        if (!EnsureRecording())
        {
            return;
        }

        const float aClearColor[] = { color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f };
        m_List->ClearRenderTargetView(m_ActiveRtv, aClearColor, 0, nullptr);
        ClearDepthStencil();
    }

    void CD3D12CommandContext::ClearDepthStencil()
    {
        Flush3DBatch();
        if (m_HasActiveDsv && EnsureRecording())
        {
            m_List->ClearDepthStencilView(m_ActiveDsv, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 1.0f, 0, 0,
                                          nullptr);
        }
    }

    void CD3D12CommandContext::ReleaseRenderTargets()
    {
        FlushBatch();
        if (m_pActiveRenderTexture)
        {
            TransitionResource(m_pActiveRenderTexture->m_Color, SHADER_RESOURCE_STATE);
            m_pActiveRenderTexture = nullptr;
        }
        m_HasActiveRtv = false;
        m_HasActiveDsv = false;
    }

    D3D12_GPU_VIRTUAL_ADDRESS CD3D12CommandContext::UploadConstants(const void* pData, size_t bytes)
    {
        if (!pData || bytes == 0)
        {
            return m_NullConstantsGpu;
        }
        const size_t clamped = std::min(bytes, MAX_CONSTANT_BUFFER_BYTES);
        SD3D12UploadSlice slice{};
        if (!AllocateDynamic(d3d12::AlignUp(clamped, CONSTANT_BUFFER_ALIGNMENT), CONSTANT_BUFFER_ALIGNMENT, slice))
        {
            return m_NullConstantsGpu;
        }
        std::memcpy(slice.m_pCpu, pData, clamped);
        return slice.m_Gpu;
    }

    D3D12_GPU_VIRTUAL_ADDRESS CD3D12CommandContext::LightsAddress()
    {
        if (m_UploadedLightsVersion != m_pPipeline->LightsVersion() || m_LightsGpu == 0)
        {
            m_LightsGpu = UploadConstants(&m_pPipeline->Lights(), sizeof(SD3D12LightConstantData));
            m_UploadedLightsVersion = m_pPipeline->LightsVersion();
        }
        return m_LightsGpu;
    }

    D3D12_GPU_VIRTUAL_ADDRESS CD3D12CommandContext::SoftClipAddress()
    {
        if (m_UploadedSoftClipVersion != m_pPipeline->SoftClipVersion() || m_SoftClipGpu == 0)
        {
            m_SoftClipGpu = UploadConstants(m_pPipeline->SoftClipData(), sizeof(float) * 8);
            m_UploadedSoftClipVersion = m_pPipeline->SoftClipVersion();
        }
        return m_SoftClipGpu;
    }

    uint32_t CD3D12CommandContext::SourceIndex(const SD3D12Texture* pTexture) const
    {
        return pTexture && pTexture->m_SrvIndex != D3D12_INVALID_DESCRIPTOR ? pTexture->m_SrvIndex
                                                                            : CD3D12Resources::NULL_TEXTURE_SRV;
    }

    D3D12_GPU_DESCRIPTOR_HANDLE CD3D12CommandContext::BuildSrvTable(const uint32_t aSources[D3D12_SRV_TABLE_SIZE])
    {
        if (m_LastTableValid && std::memcmp(aSources, m_aLastTableSources, sizeof(m_aLastTableSources)) == 0)
        {
            return m_LastTable;
        }
        if (m_RingCursor + D3D12_SRV_TABLE_SIZE > RING_DESCRIPTORS_PER_FRAME)
        {
            ExecuteAndWait(false);
        }

        const uint32_t base =
            CD3D12Resources::PERSISTENT_SRV_CAPACITY + m_FrameIndex * RING_DESCRIPTORS_PER_FRAME + m_RingCursor;
        m_RingCursor += D3D12_SRV_TABLE_SIZE;
        ID3D12Device* pDevice = m_pDevice->Get();
        for (uint32_t slot = 0; slot < D3D12_SRV_TABLE_SIZE; ++slot)
        {
            pDevice->CopyDescriptorsSimple(1, m_pResources->SrvShaderVisibleCpu(base + slot),
                                           m_pResources->SrvCpu(aSources[slot]),
                                           D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        }
        std::memcpy(m_aLastTableSources, aSources, sizeof(m_aLastTableSources));
        m_LastTable = m_pResources->SrvGpu(base);
        m_LastTableValid = true;
        return m_LastTable;
    }

    bool CD3D12CommandContext::BindPipeline(const SD3D12ShaderProgram& program, D3D_PRIMITIVE_TOPOLOGY topology,
                                            bool cull, EDepthMode depthMode, bool colorWrite)
    {
        SD3D12PipelineKey key{};
        key.m_ProgramId = program.m_Id;
        key.m_Topology = TopologyType(topology);
        key.m_Blend = m_BlendKind;
        key.m_ColorWrite = colorWrite;
        key.m_Cull = cull;
        key.m_Depth = depthMode;
        if (depthMode == EDepthMode::STENCIL)
        {
            key.m_StencilRead = static_cast<uint8_t>(m_pPipeline->StencilCompareMask());
            key.m_StencilWrite = static_cast<uint8_t>(m_pPipeline->StencilWriteMask());
        }
        key.m_HasDepthTarget = m_HasActiveDsv;
        key.m_Samples = m_ActiveSamples;

        ID3D12PipelineState* pPipelineState = m_pPipeline->GetPipelineState(program, key);
        if (!pPipelineState)
        {
            return false;
        }
        if (m_Bindings.m_pPipelineState != pPipelineState)
        {
            m_List->SetPipelineState(pPipelineState);
            m_Bindings.m_pPipelineState = pPipelineState;
        }
        if (m_Bindings.m_Topology != topology)
        {
            m_List->IASetPrimitiveTopology(topology);
            m_Bindings.m_Topology = topology;
        }
        return true;
    }

    void CD3D12CommandContext::BindVertexBuffer(const D3D12_VERTEX_BUFFER_VIEW& view)
    {
        if (!SameVertexBuffer(m_Bindings.m_VertexBuffer, view))
        {
            m_List->IASetVertexBuffers(0, 1, &view);
            m_Bindings.m_VertexBuffer = view;
        }
    }

    void CD3D12CommandContext::BindIndexBuffer(const D3D12_INDEX_BUFFER_VIEW& view)
    {
        if (!SameIndexBuffer(m_Bindings.m_IndexBuffer, view))
        {
            m_List->IASetIndexBuffer(&view);
            m_Bindings.m_IndexBuffer = view;
        }
    }

    void CD3D12CommandContext::BindConstantBuffer(UINT slot, D3D12_GPU_VIRTUAL_ADDRESS address)
    {
        if (m_Bindings.m_aConstantBuffers[slot] != address)
        {
            m_List->SetGraphicsRootConstantBufferView(slot, address);
            m_Bindings.m_aConstantBuffers[slot] = address;
        }
    }

    void CD3D12CommandContext::BindSrvTable(D3D12_GPU_DESCRIPTOR_HANDLE table)
    {
        if (m_Bindings.m_SrvTable != table.ptr)
        {
            m_List->SetGraphicsRootDescriptorTable(3, table);
            m_Bindings.m_SrvTable = table.ptr;
        }
    }

    void CD3D12CommandContext::BindSamplerTable(const SD3D12Texture* pTexture)
    {
        const D3D12_GPU_DESCRIPTOR_HANDLE table = m_pPipeline->SamplerTable(pTexture);
        if (m_Bindings.m_SamplerTable != table.ptr)
        {
            m_List->SetGraphicsRootDescriptorTable(4, table);
            m_Bindings.m_SamplerTable = table.ptr;
        }
    }

    void CD3D12CommandContext::BindScissor(bool batchScissor)
    {
        D3D12_RECT rect{ 0, 0, MAX_SCISSOR, MAX_SCISSOR };
        if (batchScissor && m_pPipeline->ScissorEnabled())
        {
            rect = m_pPipeline->ScissorRect();
        }
        if (!m_Bindings.m_ScissorValid || std::memcmp(&rect, &m_Bindings.m_Scissor, sizeof(rect)) != 0)
        {
            m_List->RSSetScissorRects(1, &rect);
            m_Bindings.m_Scissor = rect;
            m_Bindings.m_ScissorValid = true;
        }
    }

    void CD3D12CommandContext::BindStencilReference()
    {
        const UINT reference = static_cast<UINT>(m_pPipeline->StencilReference());
        if (!m_Bindings.m_StencilValid || m_Bindings.m_StencilReference != reference)
        {
            m_List->OMSetStencilRef(reference);
            m_Bindings.m_StencilReference = reference;
            m_Bindings.m_StencilValid = true;
        }
    }

    bool CD3D12CommandContext::Bind2DState(const SD3D12ShaderProgram& program, D3D12_GPU_VIRTUAL_ADDRESS constants)
    {
        const bool stencil = m_pPipeline->StencilEnabled();
        const bool colorWrite = stencil ? m_pPipeline->StencilColorWrite() : true;
        if (!BindPipeline(program, D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST, false,
                          stencil ? EDepthMode::STENCIL : EDepthMode::DISABLED, colorWrite))
        {
            return false;
        }
        BindConstantBuffer(0, constants);
        BindConstantBuffer(1, LightsAddress());
        BindConstantBuffer(2, SoftClipAddress());
        BindScissor(true);
        if (stencil)
        {
            BindStencilReference();
        }
        return true;
    }

    size_t CD3D12CommandContext::Allocate3DVertexSlice(UINT vertexCount, UINT strideFloats)
    {
        const size_t offset = m_vQueued3DVertices.size();
        m_vQueued3DVertices.resize(offset + static_cast<size_t>(vertexCount) * strideFloats);
        return offset;
    }

    void CD3D12CommandContext::SubmitQueued3D(size_t vertexOffsetFloats, UINT vertexCount,
                                              D3D_PRIMITIVE_TOPOLOGY topology)
    {
        if (!m_pPipeline || vertexCount == 0 || !m_HasActiveDsv)
        {
            return;
        }

        if (!m_vBatchDrawItems.empty())
        {
            Flush2DBatch();
        }

        const bool culling = m_pPipeline->BackfaceCulling();
        if (!m_vQueued3DDraws.empty())
        {
            SQueued3DDraw& prev = m_vQueued3DDraws.back();
            if (prev.m_Mode == EQueued3DMode::UNTEXTURED && prev.m_Topology == topology &&
                prev.m_BackfaceCulling == culling &&
                prev.m_VertexOffsetFloats + static_cast<size_t>(prev.m_VertexCount) * UNTEXTURED_STRIDE_FLOATS ==
                    vertexOffsetFloats)
            {
                prev.m_VertexCount += vertexCount;
                return;
            }
        }

        SQueued3DDraw draw{};
        draw.m_Mode = EQueued3DMode::UNTEXTURED;
        draw.m_VertexOffsetFloats = vertexOffsetFloats;
        draw.m_VertexCount = vertexCount;
        draw.m_Topology = topology;
        draw.m_BackfaceCulling = culling;
        m_vQueued3DDraws.push_back(draw);
    }

    void CD3D12CommandContext::SubmitQueued3DTextured(size_t vertexOffsetFloats, UINT vertexCount,
                                                      SD3D12Texture* pShaderResource, SD3D12Texture* pNormalResource,
                                                      bool transparent)
    {
        if (!m_pPipeline || vertexCount == 0)
        {
            return;
        }

        if (!m_vBatchDrawItems.empty())
        {
            Flush2DBatch();
        }

        const bool culling = !transparent && m_pPipeline->BackfaceCulling();
        if (!m_vQueued3DDraws.empty())
        {
            SQueued3DDraw& prev = m_vQueued3DDraws.back();
            if (prev.m_Mode == EQueued3DMode::TEXTURED && prev.m_pShaderResource == pShaderResource &&
                prev.m_pNormalResource == pNormalResource && prev.m_BackfaceCulling == culling &&
                prev.m_DepthReadOnly == transparent &&
                prev.m_VertexOffsetFloats + static_cast<size_t>(prev.m_VertexCount) * TEXTURED_STRIDE_FLOATS ==
                    vertexOffsetFloats)
            {
                prev.m_VertexCount += vertexCount;
                return;
            }
        }

        SQueued3DDraw draw{};
        draw.m_Mode = EQueued3DMode::TEXTURED;
        draw.m_VertexOffsetFloats = vertexOffsetFloats;
        draw.m_VertexCount = vertexCount;
        draw.m_Topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
        draw.m_pShaderResource = pShaderResource;
        draw.m_pNormalResource = pNormalResource;
        draw.m_BackfaceCulling = culling;
        draw.m_DepthReadOnly = transparent;
        m_vQueued3DDraws.push_back(draw);
    }

    void CD3D12CommandContext::AppendQueuedConstants(SQueued3DDraw& draw, const uint8_t* pData, uint32_t bytes,
                                                     UINT count, uint32_t sourceStride)
    {
        const uint32_t clamped = std::min<uint32_t>(bytes, static_cast<uint32_t>(MAX_CONSTANT_BUFFER_BYTES));
        const size_t alignedOffset = d3d12::AlignUp(m_vQueued3DConstants.size(), CONSTANT_BUFFER_ALIGNMENT);
        const size_t alignedSize = d3d12::AlignUp(clamped, CONSTANT_BUFFER_ALIGNMENT);
        m_vQueued3DConstants.resize(alignedOffset + alignedSize * count, 0);
        for (UINT index = 0; index < count; ++index)
        {
            std::memcpy(m_vQueued3DConstants.data() + alignedOffset + static_cast<size_t>(index) * alignedSize,
                        pData + static_cast<size_t>(index) * sourceStride, clamped);
        }
        draw.m_ConstantOffsetBytes = alignedOffset;
        draw.m_ConstantSizeBytes = clamped;
    }

    void CD3D12CommandContext::SubmitQueued3DShader(size_t vertexOffsetFloats, UINT vertexCount,
                                                    const SShaderOverride& shaderOverride)
    {
        if (!m_pPipeline || !shaderOverride.Active() || vertexCount == 0 || !m_HasActiveDsv)
        {
            return;
        }

        if (!m_vBatchDrawItems.empty())
        {
            Flush2DBatch();
        }

        SQueued3DDraw draw{};
        draw.m_Mode = EQueued3DMode::CUSTOM_SHADER;
        draw.m_VertexOffsetFloats = vertexOffsetFloats;
        draw.m_VertexCount = vertexCount;
        draw.m_Topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
        draw.m_ShaderOverride = shaderOverride;
        draw.m_ShaderOverride.m_pConstantData = nullptr;
        draw.m_ShaderOverride.m_ConstantDataSize = 0;
        draw.m_BackfaceCulling = m_pPipeline->BackfaceCulling();
        if (shaderOverride.m_pConstantData && shaderOverride.m_ConstantDataSize > 0)
        {
            AppendQueuedConstants(draw, shaderOverride.m_pConstantData, shaderOverride.m_ConstantDataSize, 1, 0);
        }
        m_vQueued3DDraws.push_back(draw);
    }

    UINT CD3D12CommandContext::Append3DInstances(const SInstanceTransform* pInstances, UINT count)
    {
        if (!pInstances || count == 0 || m_vQueued3DInstances.size() + static_cast<size_t>(count) > MAX_3D_INSTANCES)
        {
            return 0xFFFFFFFFu;
        }
        const UINT startIndex = static_cast<UINT>(m_vQueued3DInstances.size());
        m_vQueued3DInstances.insert(m_vQueued3DInstances.end(), pInstances, pInstances + count);
        return startIndex;
    }

    UINT CD3D12CommandContext::Free3DInstanceSlots() const
    {
        if (m_vQueued3DInstances.size() >= MAX_3D_INSTANCES)
        {
            return 0;
        }
        return static_cast<UINT>(MAX_3D_INSTANCES - m_vQueued3DInstances.size());
    }

    void CD3D12CommandContext::SubmitQueued3DStaticMesh(const SD3D12Buffer* pStaticVertexBuffer,
                                                        const SD3D12Buffer* pStaticIndexBuffer, UINT vertexCount,
                                                        UINT indexCount, bool indexed,
                                                        const SShaderOverride& shaderOverride, UINT instanceCount,
                                                        const uint8_t* pBatchedConstantData,
                                                        uint32_t singleConstantBytes, bool useGpuInstancing)
    {
        if (!m_pPipeline || !shaderOverride.Active() || !pStaticVertexBuffer || vertexCount == 0 ||
            instanceCount == 0 || !m_HasActiveDsv)
        {
            return;
        }

        if (!m_vBatchDrawItems.empty())
        {
            Flush2DBatch();
        }

        SQueued3DDraw draw{};
        draw.m_Mode = EQueued3DMode::CUSTOM_SHADER;
        draw.m_VertexCount = vertexCount;
        draw.m_IndexCount = indexCount;
        draw.m_Indexed = indexed && pStaticIndexBuffer != nullptr && indexCount > 0;
        draw.m_HasStaticVertexBuffer = true;
        draw.m_StaticVertexBuffer.BufferLocation = pStaticVertexBuffer->m_Gpu;
        draw.m_StaticVertexBuffer.SizeInBytes = pStaticVertexBuffer->m_Bytes;
        draw.m_StaticVertexBuffer.StrideInBytes = shaderOverride.m_StrideBytes;
        if (draw.m_Indexed)
        {
            draw.m_StaticIndexBuffer.BufferLocation = pStaticIndexBuffer->m_Gpu;
            draw.m_StaticIndexBuffer.SizeInBytes = pStaticIndexBuffer->m_Bytes;
            draw.m_StaticIndexBuffer.Format = DXGI_FORMAT_R32_UINT;
        }
        draw.m_InstanceCount = instanceCount;
        draw.m_UseGpuInstancing = useGpuInstancing;
        draw.m_Topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
        draw.m_ShaderOverride = shaderOverride;
        draw.m_ShaderOverride.m_pConstantData = nullptr;
        draw.m_ShaderOverride.m_ConstantDataSize = 0;
        draw.m_BackfaceCulling = m_pPipeline->BackfaceCulling();

        if (!useGpuInstancing && pBatchedConstantData && singleConstantBytes > 0)
        {
            AppendQueuedConstants(draw, pBatchedConstantData, singleConstantBytes, instanceCount, singleConstantBytes);
        }
        else if (shaderOverride.m_pConstantData && shaderOverride.m_ConstantDataSize > 0)
        {
            AppendQueuedConstants(draw, shaderOverride.m_pConstantData, shaderOverride.m_ConstantDataSize, 1, 0);
        }

        m_vQueued3DDraws.push_back(draw);
    }

    void CD3D12CommandContext::Draw3D(const float* pVertices, UINT vertexCount, D3D_PRIMITIVE_TOPOLOGY topology)
    {
        if (!m_pPipeline || !pVertices || vertexCount == 0 || !m_HasActiveDsv)
        {
            return;
        }

        const size_t offsetFloats = Allocate3DVertexSlice(vertexCount, UNTEXTURED_STRIDE_FLOATS);
        std::memcpy(Get3DVertexPtr(offsetFloats), pVertices,
                    static_cast<size_t>(vertexCount) * UNTEXTURED_STRIDE_FLOATS * sizeof(float));
        SubmitQueued3D(offsetFloats, vertexCount, topology);
    }

    void CD3D12CommandContext::Draw3DTextured(const float* pVertices, UINT vertexCount, SD3D12Texture* pShaderResource,
                                              SD3D12Texture* pNormalResource)
    {
        if (!m_pPipeline || !pVertices || vertexCount == 0)
        {
            return;
        }

        const size_t offsetFloats = Allocate3DVertexSlice(vertexCount, TEXTURED_STRIDE_FLOATS);
        std::memcpy(Get3DVertexPtr(offsetFloats), pVertices,
                    static_cast<size_t>(vertexCount) * TEXTURED_STRIDE_FLOATS * sizeof(float));
        SubmitQueued3DTextured(offsetFloats, vertexCount, pShaderResource, pNormalResource);
    }

    void CD3D12CommandContext::Draw3DShader(const float* pVertices, UINT vertexCount,
                                            const SShaderOverride& shaderOverride)
    {
        if (!m_pPipeline || !shaderOverride.Active() || !pVertices || vertexCount == 0 || !m_HasActiveDsv)
        {
            return;
        }

        const UINT strideFloats = shaderOverride.m_StrideBytes / sizeof(float);
        if (strideFloats == 0)
        {
            return;
        }
        const size_t offsetFloats = Allocate3DVertexSlice(vertexCount, strideFloats);
        std::memcpy(Get3DVertexPtr(offsetFloats), pVertices,
                    static_cast<size_t>(vertexCount) * shaderOverride.m_StrideBytes);
        SubmitQueued3DShader(offsetFloats, vertexCount, shaderOverride);
    }

    void CD3D12CommandContext::ExecuteQueued3DDraw(const SQueued3DDraw& draw, D3D12_GPU_VIRTUAL_ADDRESS vertexBase,
                                                   D3D12_GPU_VIRTUAL_ADDRESS constantBase, uint32_t instanceSource)
    {
        if (draw.m_VertexCount == 0)
        {
            return;
        }

        const SD3D12ShaderProgram* pProgram = nullptr;
        UINT strideBytes = 0;
        bool useTable = true;
        uint32_t aSources[D3D12_SRV_TABLE_SIZE];
        std::fill(std::begin(aSources), std::end(aSources), CD3D12Resources::NULL_TEXTURE_SRV);
        aSources[INSTANCE_SLOT] = instanceSource;

        switch (draw.m_Mode)
        {
            case EQueued3DMode::UNTEXTURED:
                pProgram = &m_pPipeline->Untextured3DProgram();
                strideBytes = UNTEXTURED_STRIDE_FLOATS * sizeof(float);
                useTable = false;
                break;
            case EQueued3DMode::TEXTURED:
                pProgram = &m_pPipeline->Textured3DProgram();
                strideBytes = TEXTURED_STRIDE_FLOATS * sizeof(float);
                aSources[0] = SourceIndex(draw.m_pShaderResource);
                aSources[NORMAL_MAP_SLOT] = SourceIndex(draw.m_pNormalResource);
                break;
            case EQueued3DMode::CUSTOM_SHADER:
            default:
                pProgram = draw.m_ShaderOverride.m_pProgram;
                strideBytes = draw.m_ShaderOverride.m_StrideBytes;
                for (UINT slot = 0; slot < 10; ++slot)
                {
                    aSources[slot] = SourceIndex(draw.m_ShaderOverride.m_apShaderResources[slot]);
                }
                break;
        }
        if (!pProgram || strideBytes == 0)
        {
            return;
        }

        const D3D12_GPU_DESCRIPTOR_HANDLE table = useTable ? BuildSrvTable(aSources) : D3D12_GPU_DESCRIPTOR_HANDLE{};
        const EDepthMode depthMode = draw.m_DepthReadOnly ? EDepthMode::TEST_ONLY : EDepthMode::TEST_WRITE;
        if (!BindPipeline(*pProgram, draw.m_Topology, draw.m_BackfaceCulling,
                          m_HasActiveDsv ? depthMode : EDepthMode::DISABLED, true))
        {
            return;
        }
        if (useTable)
        {
            BindSrvTable(table);
        }
        BindSamplerTable(draw.m_Mode == EQueued3DMode::TEXTURED ? draw.m_pShaderResource
                                                                : draw.m_ShaderOverride.m_apShaderResources[0]);
        BindConstantBuffer(1, LightsAddress());
        BindConstantBuffer(2, SoftClipAddress());
        BindScissor(false);

        const bool hasConstants = draw.m_ConstantSizeBytes > 0 && constantBase != 0;
        const D3D12_GPU_VIRTUAL_ADDRESS constants =
            hasConstants ? constantBase + draw.m_ConstantOffsetBytes : m_NullConstantsGpu;
        BindConstantBuffer(0, constants);

        if (draw.m_HasStaticVertexBuffer)
        {
            BindVertexBuffer(draw.m_StaticVertexBuffer);
            if (draw.m_Indexed)
            {
                BindIndexBuffer(draw.m_StaticIndexBuffer);
            }
            const UINT elementCount = draw.m_Indexed ? draw.m_IndexCount : draw.m_VertexCount;
            if (draw.m_UseGpuInstancing || !hasConstants || draw.m_InstanceCount <= 1)
            {
                const UINT instances = draw.m_UseGpuInstancing ? draw.m_InstanceCount : 1u;
                const UINT repeats = draw.m_UseGpuInstancing || hasConstants ? 1u : draw.m_InstanceCount;
                for (UINT repeat = 0; repeat < repeats; ++repeat)
                {
                    if (draw.m_Indexed)
                    {
                        m_List->DrawIndexedInstanced(elementCount, instances, 0, 0, 0);
                    }
                    else
                    {
                        m_List->DrawInstanced(elementCount, instances, 0, 0);
                    }
                    RecordDebugRenderDraw(static_cast<uint64_t>(elementCount) * instances);
                }
                return;
            }

            const size_t alignedSingle = d3d12::AlignUp(draw.m_ConstantSizeBytes, CONSTANT_BUFFER_ALIGNMENT);
            for (UINT instance = 0; instance < draw.m_InstanceCount; ++instance)
            {
                BindConstantBuffer(0, constants + static_cast<uint64_t>(instance) * alignedSingle);
                if (draw.m_Indexed)
                {
                    m_List->DrawIndexedInstanced(elementCount, 1, 0, 0, 0);
                }
                else
                {
                    m_List->DrawInstanced(elementCount, 1, 0, 0);
                }
                RecordDebugRenderDraw(elementCount);
            }
            return;
        }

        D3D12_VERTEX_BUFFER_VIEW view{};
        view.BufferLocation = vertexBase + draw.m_VertexOffsetFloats * sizeof(float);
        view.SizeInBytes = draw.m_VertexCount * strideBytes;
        view.StrideInBytes = strideBytes;
        BindVertexBuffer(view);
        m_List->DrawInstanced(draw.m_VertexCount, 1, 0, 0);
        RecordDebugRenderDraw(draw.m_VertexCount);
    }

    void CD3D12CommandContext::Flush3DBatch()
    {
        if (m_vQueued3DDraws.empty())
        {
            return;
        }

        if (!m_pPipeline || !EnsureRecording() || !m_HasActiveRtv)
        {
            m_vQueued3DDraws.clear();
            m_vQueued3DVertices.clear();
            m_vQueued3DConstants.clear();
            m_vQueued3DInstances.clear();
            return;
        }

        D3D12_GPU_VIRTUAL_ADDRESS vertexBase = 0;
        if (!m_vQueued3DVertices.empty())
        {
            SD3D12UploadSlice slice{};
            const size_t bytes = m_vQueued3DVertices.size() * sizeof(float);
            if (AllocateDynamic(bytes, 256, slice))
            {
                std::memcpy(slice.m_pCpu, m_vQueued3DVertices.data(), bytes);
                vertexBase = slice.m_Gpu;
            }
        }

        D3D12_GPU_VIRTUAL_ADDRESS constantBase = 0;
        if (!m_vQueued3DConstants.empty())
        {
            SD3D12UploadSlice slice{};
            const size_t bytes = m_vQueued3DConstants.size() + MAX_CONSTANT_BUFFER_BYTES;
            if (AllocateDynamic(bytes, CONSTANT_BUFFER_ALIGNMENT, slice))
            {
                std::memcpy(slice.m_pCpu, m_vQueued3DConstants.data(), m_vQueued3DConstants.size());
                std::memset(slice.m_pCpu + m_vQueued3DConstants.size(), 0, MAX_CONSTANT_BUFFER_BYTES);
                constantBase = slice.m_Gpu;
            }
        }

        uint32_t instanceSource = CD3D12Resources::NULL_BUFFER_SRV;
        if (!m_vQueued3DInstances.empty())
        {
            constexpr UINT INSTANCE_STRIDE = static_cast<UINT>(sizeof(SInstanceTransform));
            const size_t count = std::min<size_t>(m_vQueued3DInstances.size(), MAX_3D_INSTANCES);
            SD3D12UploadSlice slice{};
            if (AllocateDynamic(count * INSTANCE_STRIDE, INSTANCE_STRIDE, slice))
            {
                std::memcpy(slice.m_pCpu, m_vQueued3DInstances.data(), count * INSTANCE_STRIDE);
                D3D12_SHADER_RESOURCE_VIEW_DESC viewDesc{};
                viewDesc.Format = DXGI_FORMAT_UNKNOWN;
                viewDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
                viewDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
                viewDesc.Buffer.FirstElement = slice.m_Offset / INSTANCE_STRIDE;
                viewDesc.Buffer.NumElements = static_cast<UINT>(count);
                viewDesc.Buffer.StructureByteStride = INSTANCE_STRIDE;
                instanceSource = CD3D12Resources::FIRST_INSTANCE_SRV + m_FrameIndex;
                m_pDevice->Get()->CreateShaderResourceView(slice.m_pResource, &viewDesc,
                                                           m_pResources->SrvCpu(instanceSource));
                m_LastTableValid = false;
            }
        }

        if (vertexBase != 0 || m_vQueued3DVertices.empty())
        {
            for (const SQueued3DDraw& draw : m_vQueued3DDraws)
            {
                ExecuteQueued3DDraw(draw, vertexBase, constantBase, instanceSource);
            }
        }

        m_vQueued3DDraws.clear();
        m_vQueued3DVertices.clear();
        m_vQueued3DConstants.clear();
        m_vQueued3DInstances.clear();
    }

    void CD3D12CommandContext::DrawTriangle(Vec2 v1, Vec2 v2, Vec2 v3, Color color, int, int)
    {
        if (!m_pPipeline || m_ActiveWidth <= 0 || m_ActiveHeight <= 0)
        {
            return;
        }

        if (!m_vQueued3DDraws.empty())
        {
            Flush3DBatch();
        }

        Vec2 aPoints[3] = { v1, v2, v3 };
        for (Vec2& point : aPoints)
        {
            if (m_Transform2DActive)
            {
                point = ApplyTransform2D(m_Transform2D, point);
            }
            if (m_Camera2DActive)
            {
                point = GetWorldToScreen2D(point, m_Camera2D);
            }
        }

        const float aColorValues[] = { color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f };
        if (m_ShaderOverride.Active())
        {
            Flush2DBatch();

            const UINT floatsPerVertex = m_ShaderOverride.m_StrideBytes / sizeof(float);
            std::vector<float> vVertices(static_cast<size_t>(floatsPerVertex) * 3, 0.0f);
            for (int index = 0; index < 3; ++index)
            {
                float* pVertex = vVertices.data() + static_cast<size_t>(index) * floatsPerVertex;
                pVertex[m_ShaderOverride.m_PositionOffset / sizeof(float)] =
                    aPoints[index].x / m_ActiveWidth * 2.0f - 1.0f;
                pVertex[m_ShaderOverride.m_PositionOffset / sizeof(float) + 1] =
                    1.0f - aPoints[index].y / m_ActiveHeight * 2.0f;
                if (m_ShaderOverride.m_ColorOffset != NO_ATTRIBUTE)
                {
                    std::memcpy(pVertex + m_ShaderOverride.m_ColorOffset / sizeof(float), aColorValues,
                                sizeof(aColorValues));
                }
                if (m_ShaderOverride.m_TexCoordOffset != NO_ATTRIBUTE)
                {
                    pVertex[m_ShaderOverride.m_TexCoordOffset / sizeof(float)] = aPoints[index].x / m_ActiveWidth;
                    pVertex[m_ShaderOverride.m_TexCoordOffset / sizeof(float) + 1] = aPoints[index].y / m_ActiveHeight;
                }
            }
            DrawOverride(vVertices, 3, nullptr);
            return;
        }

        if (m_vBatchVertices.size() + 3 > BATCH_MAX_VERTICES)
        {
            Flush2DBatch();
        }

        SBatchVertex aBatch[3]{};
        for (int index = 0; index < 3; ++index)
        {
            aBatch[index].m_X = aPoints[index].x;
            aBatch[index].m_Y = aPoints[index].y;
            std::memcpy(&aBatch[index].m_R, aColorValues, sizeof(aColorValues));
        }
        BatchTriangle(aBatch);
    }

    void CD3D12CommandContext::DrawTextureQuad(const ITexture& texture, Rectangle source, Rectangle destination,
                                               Vec2 origin, float rotation, Color tint, int, int)
    {
        if (!m_pPipeline || !m_pResources || !texture.IsValid() || texture.m_Width <= 0 || texture.m_Height <= 0 ||
            m_ActiveWidth <= 0 || m_ActiveHeight <= 0)
        {
            return;
        }

        const float radians = rotation * 3.14159265359f / 180.0f;
        const float cosine = std::cos(radians);
        const float sine = std::sin(radians);
        if (m_pResources->IsRenderTexture(texture.m_Id) && source.height < 0.0f)
        {
            source.y += source.height;
            source.height = -source.height;
        }

        const float u0 = source.x / texture.m_Width;
        const float v0 = source.y / texture.m_Height;
        const float u1 = (source.x + source.width) / texture.m_Width;
        const float v1 = (source.y + source.height) / texture.m_Height;
        const Vec2 aLocal[] = { { -origin.x, -origin.y },
                                { destination.width - origin.x, -origin.y },
                                { destination.width - origin.x, destination.height - origin.y },
                                { -origin.x, destination.height - origin.y } };
        const Vec2 aUv[] = { { u0, v0 }, { u1, v0 }, { u1, v1 }, { u0, v1 } };
        Vec2 aPositions[4];
        for (int index = 0; index < 4; ++index)
        {
            aPositions[index] = { destination.x + aLocal[index].x * cosine - aLocal[index].y * sine,
                                  destination.y + aLocal[index].x * sine + aLocal[index].y * cosine };
        }
        const Color aColors[] = { tint, tint, tint, tint };
        DrawTextureVertices(texture, aPositions, aUv, aColors);
    }

    void CD3D12CommandContext::DrawTextureVertices(const ITexture& texture, const Vec2* pPositions,
                                                   const Vec2* pTexCoords, const Color* pColors)
    {
        if (!m_pPipeline || !m_pResources || !texture.IsValid() || !pPositions || !pTexCoords || !pColors ||
            m_ActiveWidth <= 0 || m_ActiveHeight <= 0)
        {
            return;
        }

        SD3D12Texture* pShaderResource = m_pResources->ShaderResource(texture.m_Id);
        if (!pShaderResource)
        {
            return;
        }

        if (!m_vQueued3DDraws.empty())
        {
            Flush3DBatch();
        }

        float aaVertexColors[4][4]{};
        for (int index = 0; index < 4; ++index)
        {
            aaVertexColors[index][0] = pColors[index].r / 255.0f;
            aaVertexColors[index][1] = pColors[index].g / 255.0f;
            aaVertexColors[index][2] = pColors[index].b / 255.0f;
            aaVertexColors[index][3] = pColors[index].a / 255.0f;
        }

        if (m_ShaderOverride.Active())
        {
            Flush2DBatch();

            const UINT floatsPerVertex = m_ShaderOverride.m_StrideBytes / sizeof(float);
            std::vector<float> vVertices(static_cast<size_t>(floatsPerVertex) * 6, 0.0f);
            const int aIndices[] = { 0, 1, 2, 0, 2, 3 };
            for (int index = 0; index < 6; ++index)
            {
                const int vertexIndex = aIndices[index];
                Vec2 position = pPositions[vertexIndex];
                if (m_Transform2DActive)
                {
                    position = ApplyTransform2D(m_Transform2D, position);
                }
                if (m_Camera2DActive)
                {
                    position = GetWorldToScreen2D(position, m_Camera2D);
                }

                float* pVertex = vVertices.data() + static_cast<size_t>(index) * floatsPerVertex;
                pVertex[m_ShaderOverride.m_PositionOffset / sizeof(float)] = position.x / m_ActiveWidth * 2.0f - 1.0f;
                pVertex[m_ShaderOverride.m_PositionOffset / sizeof(float) + 1] =
                    1.0f - position.y / m_ActiveHeight * 2.0f;
                if (m_ShaderOverride.m_TexCoordOffset != NO_ATTRIBUTE)
                {
                    pVertex[m_ShaderOverride.m_TexCoordOffset / sizeof(float)] = pTexCoords[vertexIndex].x;
                    pVertex[m_ShaderOverride.m_TexCoordOffset / sizeof(float) + 1] = pTexCoords[vertexIndex].y;
                }
                if (m_ShaderOverride.m_ColorOffset != NO_ATTRIBUTE)
                {
                    std::memcpy(pVertex + m_ShaderOverride.m_ColorOffset / sizeof(float), aaVertexColors[vertexIndex],
                                sizeof(aaVertexColors[vertexIndex]));
                }
            }
            DrawOverride(vVertices, 6, pShaderResource);
            return;
        }

        if (!m_DrawingDebugOverlay && m_vBatchVertices.size() + 4 > BATCH_MAX_VERTICES)
        {
            Flush2DBatch();
        }

        SBatchVertex aBatch[4]{};
        for (int index = 0; index < 4; ++index)
        {
            Vec2 position = pPositions[index];
            if (m_Transform2DActive && !m_DrawingDebugOverlay)
            {
                position = ApplyTransform2D(m_Transform2D, position);
            }
            if (m_Camera2DActive && !m_DrawingDebugOverlay)
            {
                position = GetWorldToScreen2D(position, m_Camera2D);
            }

            aBatch[index].m_X = position.x;
            aBatch[index].m_Y = position.y;
            aBatch[index].m_U = pTexCoords[index].x;
            aBatch[index].m_V = pTexCoords[index].y;
            std::memcpy(&aBatch[index].m_R, aaVertexColors[index], sizeof(aaVertexColors[index]));
        }
        BatchQuad(aBatch, pShaderResource);
    }

    void CD3D12CommandContext::BatchTriangle(const SBatchVertex aVertices[3])
    {
        std::vector<SBatchVertex>& vVertices = m_DrawingDebugOverlay ? m_vOverlayVertices : m_vBatchVertices;
        std::vector<uint32_t>& vIndices = m_DrawingDebugOverlay ? m_vOverlayIndices : m_vBatchIndices;
        std::vector<SDrawItem>& vItems = m_DrawingDebugOverlay ? m_vOverlayDrawItems : m_vBatchDrawItems;

        const uint32_t baseVertex = static_cast<uint32_t>(vVertices.size());
        const UINT indexStart = static_cast<UINT>(vIndices.size());
        vVertices.insert(vVertices.end(), aVertices, aVertices + 3);
        vIndices.push_back(baseVertex);
        vIndices.push_back(baseVertex + 1);
        vIndices.push_back(baseVertex + 2);
        if (!vItems.empty() && vItems.back().m_pShaderResource == nullptr)
        {
            vItems.back().m_IndexCount += 3;
        }
        else
        {
            vItems.push_back(SDrawItem{ indexStart, 3, nullptr });
        }
    }

    void CD3D12CommandContext::BatchQuad(const SBatchVertex aVertices[4], SD3D12Texture* pShaderResource)
    {
        std::vector<SBatchVertex>& vVertices = m_DrawingDebugOverlay ? m_vOverlayVertices : m_vBatchVertices;
        std::vector<uint32_t>& vIndices = m_DrawingDebugOverlay ? m_vOverlayIndices : m_vBatchIndices;
        std::vector<SDrawItem>& vItems = m_DrawingDebugOverlay ? m_vOverlayDrawItems : m_vBatchDrawItems;

        const uint32_t baseVertex = static_cast<uint32_t>(vVertices.size());
        const UINT indexStart = static_cast<UINT>(vIndices.size());
        vVertices.insert(vVertices.end(), aVertices, aVertices + 4);
        vIndices.push_back(baseVertex);
        vIndices.push_back(baseVertex + 1);
        vIndices.push_back(baseVertex + 2);
        vIndices.push_back(baseVertex);
        vIndices.push_back(baseVertex + 2);
        vIndices.push_back(baseVertex + 3);
        if (!vItems.empty() && vItems.back().m_pShaderResource == pShaderResource)
        {
            vItems.back().m_IndexCount += 6;
        }
        else
        {
            vItems.push_back(SDrawItem{ indexStart, 6, pShaderResource });
        }
    }

    void CD3D12CommandContext::DrawBatch(std::vector<SBatchVertex>& vVertices, std::vector<uint32_t>& vIndices,
                                         std::vector<SDrawItem>& vItems, int targetWidth, int targetHeight,
                                         bool overlay)
    {
        const auto clearBatch = [&]()
        {
            vVertices.clear();
            vIndices.clear();
            vItems.clear();
        };

        if (vVertices.empty() || !m_pPipeline || targetWidth <= 0 || targetHeight <= 0 || !m_HasActiveRtv ||
            !EnsureRecording())
        {
            clearBatch();
            return;
        }

        for (SBatchVertex& vertex : vVertices)
        {
            vertex.m_X = vertex.m_X / targetWidth * 2.0f - 1.0f;
            vertex.m_Y = 1.0f - vertex.m_Y / targetHeight * 2.0f;
        }

        const size_t vertexBytes = vVertices.size() * sizeof(SBatchVertex);
        const size_t indexBytes = vIndices.size() * sizeof(uint32_t);
        SD3D12UploadSlice vertexSlice{};
        SD3D12UploadSlice indexSlice{};
        if (!AllocateDynamic(vertexBytes, 16, vertexSlice) || !AllocateDynamic(indexBytes, 16, indexSlice))
        {
            clearBatch();
            return;
        }
        std::memcpy(vertexSlice.m_pCpu, vVertices.data(), vertexBytes);
        std::memcpy(indexSlice.m_pCpu, vIndices.data(), indexBytes);

        const EBlendKind previousBlend = m_BlendKind;
        if (overlay)
        {
            m_BlendKind = EBlendKind::ALPHA;
        }
        const bool stencil = !overlay && m_pPipeline->StencilEnabled();
        const bool colorWrite = stencil ? m_pPipeline->StencilColorWrite() : true;
        const bool bound = BindPipeline(m_pPipeline->Batch2DProgram(), D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST, false,
                                        stencil ? EDepthMode::STENCIL : EDepthMode::DISABLED, colorWrite);
        m_BlendKind = previousBlend;
        if (!bound)
        {
            clearBatch();
            return;
        }

        D3D12_VERTEX_BUFFER_VIEW vertexView{};
        vertexView.BufferLocation = vertexSlice.m_Gpu;
        vertexView.SizeInBytes = static_cast<UINT>(vertexBytes);
        vertexView.StrideInBytes = sizeof(SBatchVertex);
        D3D12_INDEX_BUFFER_VIEW indexView{};
        indexView.BufferLocation = indexSlice.m_Gpu;
        indexView.SizeInBytes = static_cast<UINT>(indexBytes);
        indexView.Format = DXGI_FORMAT_R32_UINT;
        BindVertexBuffer(vertexView);
        BindIndexBuffer(indexView);
        BindConstantBuffer(0, m_NullConstantsGpu);
        BindConstantBuffer(1, LightsAddress());
        BindConstantBuffer(2, SoftClipAddress());
        BindScissor(!overlay);
        if (stencil)
        {
            BindStencilReference();
        }

        for (const SDrawItem& item : vItems)
        {
            const SD3D12Texture* pTexture = item.m_pShaderResource ? item.m_pShaderResource : m_pWhiteTexture;
            const uint32_t source = SourceIndex(pTexture);
            BindSrvTable(m_pResources->SrvGpu(source));
            BindSamplerTable(pTexture);
            m_List->DrawIndexedInstanced(item.m_IndexCount, 1, item.m_IndexStart, 0, 0);
            RecordDebugRenderDraw(item.m_IndexCount);
        }

        clearBatch();
    }

    void CD3D12CommandContext::Flush2DBatch()
    {
        if (m_vBatchVertices.empty())
        {
            return;
        }
        DrawBatch(m_vBatchVertices, m_vBatchIndices, m_vBatchDrawItems, m_ActiveWidth, m_ActiveHeight, false);
    }

    void CD3D12CommandContext::FlushBatch()
    {
        Flush3DBatch();
        Flush2DBatch();
    }

    void CD3D12CommandContext::FlushDebugOverlay()
    {
        if (m_vOverlayVertices.empty())
        {
            return;
        }

        const int targetWidth = m_DefaultWidth > 0 ? m_DefaultWidth : m_ActiveWidth;
        const int targetHeight = m_DefaultHeight > 0 ? m_DefaultHeight : m_ActiveHeight;
        if (!m_BackBufferAcquired || targetWidth <= 0 || targetHeight <= 0)
        {
            m_vOverlayVertices.clear();
            m_vOverlayIndices.clear();
            m_vOverlayDrawItems.clear();
            return;
        }

        Resolve();
        m_ViewportWidth = targetWidth;
        m_ViewportHeight = targetHeight;
        BindDefaultTarget();
        DrawBatch(m_vOverlayVertices, m_vOverlayIndices, m_vOverlayDrawItems, targetWidth, targetHeight, true);
    }

    void CD3D12CommandContext::DrawOverride(const std::vector<float>& vVertices, UINT vertexCount,
                                            SD3D12Texture* pDrawnResource)
    {
        if (!m_ShaderOverride.Active() || vertexCount == 0 || !m_HasActiveRtv || !EnsureRecording())
        {
            return;
        }

        uint32_t aSources[D3D12_SRV_TABLE_SIZE];
        for (UINT slot = 0; slot < 10; ++slot)
        {
            aSources[slot] = SourceIndex(m_ShaderOverride.m_apShaderResources[slot]);
        }
        aSources[INSTANCE_SLOT] = CD3D12Resources::NULL_BUFFER_SRV;
        if (pDrawnResource)
        {
            aSources[0] = SourceIndex(pDrawnResource);
        }
        const D3D12_GPU_DESCRIPTOR_HANDLE table = BuildSrvTable(aSources);

        const size_t bytes = vVertices.size() * sizeof(float);
        SD3D12UploadSlice slice{};
        if (!AllocateDynamic(bytes, 16, slice))
        {
            return;
        }
        std::memcpy(slice.m_pCpu, vVertices.data(), bytes);

        if (m_OverrideConstantsGpu == 0)
        {
            m_OverrideConstantsGpu =
                UploadConstants(m_ShaderOverride.m_pConstantData, m_ShaderOverride.m_ConstantDataSize);
        }
        if (!Bind2DState(*m_ShaderOverride.m_pProgram, m_OverrideConstantsGpu))
        {
            return;
        }
        BindSrvTable(table);
        BindSamplerTable(pDrawnResource ? pDrawnResource : m_ShaderOverride.m_apShaderResources[0]);

        D3D12_VERTEX_BUFFER_VIEW view{};
        view.BufferLocation = slice.m_Gpu;
        view.SizeInBytes = static_cast<UINT>(bytes);
        view.StrideInBytes = m_ShaderOverride.m_StrideBytes;
        BindVertexBuffer(view);
        m_List->DrawInstanced(vertexCount, 1, 0, 0);
        RecordDebugRenderDraw(vertexCount);
    }

    void CD3D12CommandContext::SetShaderOverride(const SShaderOverride& shaderOverride)
    {
        m_ShaderOverride = shaderOverride;
        m_OverrideConstantsGpu = 0;
        if (shaderOverride.m_pConstantData && shaderOverride.m_ConstantDataSize > 0)
        {
            m_vOverrideConstants.assign(shaderOverride.m_pConstantData,
                                        shaderOverride.m_pConstantData + shaderOverride.m_ConstantDataSize);
            m_ShaderOverride.m_pConstantData = m_vOverrideConstants.data();
        }
        else
        {
            m_ShaderOverride.m_pConstantData = nullptr;
            m_ShaderOverride.m_ConstantDataSize = 0;
        }
    }

    void CD3D12CommandContext::BeginTextureMode(const IRenderTexture& target)
    {
        if (!m_pResources || target.m_Id == 0)
        {
            return;
        }

        SD3D12Texture* pTarget = m_pResources->RenderTarget(target.m_Id);
        if (!pTarget || pTarget->m_RtvIndex == D3D12_INVALID_DESCRIPTOR)
        {
            return;
        }

        FlushBatch();
        if (!EnsureRecording())
        {
            return;
        }
        if (m_pActiveRenderTexture && m_pActiveRenderTexture != pTarget)
        {
            TransitionResource(m_pActiveRenderTexture->m_Color, SHADER_RESOURCE_STATE);
        }
        TransitionResource(pTarget->m_Color, D3D12_RESOURCE_STATE_RENDER_TARGET);

        m_pActiveRenderTexture = pTarget;
        m_ActiveRtv = m_pResources->Rtv(pTarget->m_RtvIndex);
        m_HasActiveRtv = true;
        m_HasActiveDsv = pTarget->m_DsvIndex != D3D12_INVALID_DESCRIPTOR;
        if (m_HasActiveDsv)
        {
            m_ActiveDsv = m_pResources->Dsv(pTarget->m_DsvIndex);
        }
        m_ActiveSamples = 1;
        m_ActiveWidth = target.m_Texture.m_Width;
        m_ActiveHeight = target.m_Texture.m_Height;
        m_ViewportWidth = m_ActiveWidth;
        m_ViewportHeight = m_ActiveHeight;
        BindTargets();

        if (m_HasActiveDsv)
        {
            m_List->ClearDepthStencilView(m_ActiveDsv, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 1.0f, 0, 0,
                                          nullptr);
        }
    }

    void CD3D12CommandContext::EndTextureMode(int width, int height)
    {
        FlushBatch();
        BeginDrawing();
        const int restoreWidth = width > 0 ? width : m_DefaultWidth;
        const int restoreHeight = height > 0 ? height : m_DefaultHeight;
        m_ActiveWidth = restoreWidth;
        m_ActiveHeight = restoreHeight;
        RefreshViewport(restoreWidth, restoreHeight);
    }

    void CD3D12CommandContext::BeginMode2D(const Camera2D& camera)
    {
        m_Camera2D = camera;
        m_Camera2DActive = true;
    }

    void CD3D12CommandContext::EndMode2D()
    {
        m_Camera2DActive = false;
    }

    bool CD3D12CommandContext::ReadBackBufferPixels(void* pOutPixels)
    {
        if (!m_pSwapChain || !pOutPixels || !EnsureRecording())
        {
            return false;
        }

        const uint32_t width = m_pSwapChain->Width();
        const uint32_t height = m_pSwapChain->Height();
        if (width == 0 || height == 0)
        {
            return false;
        }

        ID3D12Device* pDevice = m_pDevice->Get();
        SD3D12TrackedResource& backBuffer = m_pSwapChain->BackBuffer();
        SD3D12TrackedResource resolved;
        SD3D12TrackedResource* pSource = &backBuffer;
        if (m_pSwapChain->HasMsaaTarget() && !m_Resolved)
        {
            const D3D12_HEAP_PROPERTIES heap = d3d12::HeapProperties(D3D12_HEAP_TYPE_DEFAULT);
            const D3D12_RESOURCE_DESC desc =
                d3d12::Texture2DDesc(D3D12_COLOR_FORMAT, width, height, 1, 1, 1, D3D12_RESOURCE_FLAG_NONE);
            if (FAILED(pDevice->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
                                                        D3D12_RESOURCE_STATE_RESOLVE_DEST, nullptr,
                                                        IID_PPV_ARGS(&resolved.m_Resource))))
            {
                return false;
            }
            resolved.m_State = D3D12_RESOURCE_STATE_RESOLVE_DEST;
            SD3D12TrackedResource& msaa = m_pSwapChain->MsaaColor();
            const D3D12_RESOURCE_STATES msaaState = msaa.m_State;
            TransitionResource(msaa, D3D12_RESOURCE_STATE_RESOLVE_SOURCE);
            m_List->ResolveSubresource(resolved.m_Resource.Get(), 0, msaa.m_Resource.Get(), 0, D3D12_COLOR_FORMAT);
            TransitionResource(msaa, msaaState);
            pSource = &resolved;
        }

        const uint32_t rowPitch = static_cast<uint32_t>(
            d3d12::AlignUp(static_cast<uint64_t>(width) * 4u, D3D12_TEXTURE_DATA_PITCH_ALIGNMENT));
        const uint64_t bytes = static_cast<uint64_t>(rowPitch) * height;
        Microsoft::WRL::ComPtr<ID3D12Resource> readback;
        const D3D12_HEAP_PROPERTIES readbackHeap = d3d12::HeapProperties(D3D12_HEAP_TYPE_READBACK);
        const D3D12_RESOURCE_DESC readbackDesc = d3d12::BufferDesc(bytes);
        if (FAILED(pDevice->CreateCommittedResource(&readbackHeap, D3D12_HEAP_FLAG_NONE, &readbackDesc,
                                                    D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&readback))))
        {
            return false;
        }

        const D3D12_RESOURCE_STATES sourceState = pSource->m_State;
        TransitionResource(*pSource, D3D12_RESOURCE_STATE_COPY_SOURCE);
        D3D12_TEXTURE_COPY_LOCATION destination{};
        destination.pResource = readback.Get();
        destination.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        destination.PlacedFootprint.Footprint.Format = D3D12_COLOR_FORMAT;
        destination.PlacedFootprint.Footprint.Width = width;
        destination.PlacedFootprint.Footprint.Height = height;
        destination.PlacedFootprint.Footprint.Depth = 1;
        destination.PlacedFootprint.Footprint.RowPitch = rowPitch;
        D3D12_TEXTURE_COPY_LOCATION source{};
        source.pResource = pSource->m_Resource.Get();
        source.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        m_List->CopyTextureRegion(&destination, 0, 0, 0, &source, nullptr);
        TransitionResource(*pSource, sourceState);

        if (!ExecuteAndWait(false))
        {
            return false;
        }

        void* pMapped = nullptr;
        const D3D12_RANGE readRange{ 0, static_cast<SIZE_T>(bytes) };
        if (FAILED(readback->Map(0, &readRange, &pMapped)))
        {
            return false;
        }
        uint8_t* pDst = static_cast<uint8_t*>(pOutPixels);
        for (uint32_t y = 0; y < height; ++y)
        {
            std::memcpy(pDst + static_cast<size_t>(y) * width * 4u,
                        static_cast<const uint8_t*>(pMapped) + static_cast<size_t>(y) * rowPitch,
                        static_cast<size_t>(width) * 4u);
        }
        const D3D12_RANGE writeRange{ 0, 0 };
        readback->Unmap(0, &writeRange);
        return true;
    }
} // qci
#endif
