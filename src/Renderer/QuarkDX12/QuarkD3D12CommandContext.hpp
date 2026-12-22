#ifndef __QUARK_D3D12_COMMAND_CONTEXT__
#define __QUARK_D3D12_COMMAND_CONTEXT__

#if defined(_WIN32)
#include "QuarkD3D12Device.hpp"
#include "QuarkD3D12Pipeline.hpp"
#include "QuarkD3D12Resources.hpp"
#include "QuarkD3D12SwapChain.hpp"
#include <array>
#include <cstdint>
#include <deque>
#include <memory>
#include <utility>
#include <vector>

namespace qci
{
    class CD3D12CommandContext
    {
    public:
        struct SShaderOverride
        {
            const SD3D12ShaderProgram* m_pProgram = nullptr;
            const uint8_t* m_pConstantData = nullptr;
            uint32_t m_ConstantDataSize = 0;
            SD3D12Texture* m_apShaderResources[10] = {};
            UINT m_StrideBytes = 0;
            UINT m_PositionOffset = 0;
            UINT m_TexCoordOffset = 0xFFFFFFFFu;
            UINT m_ColorOffset = 0xFFFFFFFFu;

            bool Active() const
            {
                return m_pProgram != nullptr && m_StrideBytes > 0;
            }
        };

        struct SInstanceTransform
        {
            float m_aModel[16];
            float m_aMvp[16];
            float m_aNormalMatrix[16];
        };

        void Initialize(CD3D12Device& device, CD3D12SwapChain& swapChain, CD3D12Pipeline& pipeline,
                        CD3D12Resources& resources, int width, int height);
        void Shutdown();
        void RefreshViewport(int width, int height);
        void SetDefaultViewportSize(int width, int height);
        void BeginDrawing();
        void Flush3DBatch();
        void FlushBatch();
        void FlushDebugOverlay();
        void SetDrawingDebugOverlay(bool enabled)
        {
            m_DrawingDebugOverlay = enabled;
        }
        bool IsDrawingDebugOverlay() const
        {
            return m_DrawingDebugOverlay;
        }
        ID3D12GraphicsCommandList* BeginExternalRendering();
        void EndExternalRendering();
        void Present(bool vsync);
        void Clear(Color color);
        void DrawTriangle(Vec2 v1, Vec2 v2, Vec2 v3, Color color, int width, int height);
        void DrawTextureQuad(const ITexture& texture, Rectangle source, Rectangle destination, Vec2 origin,
                             float rotation, Color tint, int width, int height);
        void DrawTextureVertices(const ITexture& texture, const Vec2* pPositions, const Vec2* pTexCoords,
                                 const Color* pColors);
        size_t Allocate3DVertexSlice(UINT vertexCount, UINT strideFloats);
        float* Get3DVertexPtr(size_t offsetFloats)
        {
            return m_vQueued3DVertices.data() + offsetFloats;
        }
        void SubmitQueued3D(size_t vertexOffsetFloats, UINT vertexCount, D3D_PRIMITIVE_TOPOLOGY topology);
        void SubmitQueued3DTextured(size_t vertexOffsetFloats, UINT vertexCount, SD3D12Texture* pShaderResource,
                                    SD3D12Texture* pNormalResource, bool transparent = false);
        void SubmitQueued3DShader(size_t vertexOffsetFloats, UINT vertexCount, const SShaderOverride& shaderOverride);
        UINT Append3DInstances(const SInstanceTransform* pInstances, UINT count);
        UINT Free3DInstanceSlots() const;
        static constexpr UINT Max3DInstances()
        {
            return MAX_3D_INSTANCES;
        }
        void SubmitQueued3DStaticMesh(const SD3D12Buffer* pStaticVertexBuffer, const SD3D12Buffer* pStaticIndexBuffer,
                                      UINT vertexCount, UINT indexCount, bool indexed,
                                      const SShaderOverride& shaderOverride, UINT instanceCount = 1,
                                      const uint8_t* pBatchedConstantData = nullptr, uint32_t singleConstantBytes = 0,
                                      bool useGpuInstancing = false);
        void Draw3D(const float* pVertices, UINT vertexCount, D3D_PRIMITIVE_TOPOLOGY topology);
        void Draw3DTextured(const float* pVertices, UINT vertexCount, SD3D12Texture* pShaderResource,
                            SD3D12Texture* pNormalResource);
        void Draw3DShader(const float* pVertices, UINT vertexCount, const SShaderOverride& shaderOverride);
        void ClearDepthStencil();
        void ReleaseRenderTargets();
        void BeginTextureMode(const IRenderTexture& target);
        void EndTextureMode(int width, int height);
        int ActiveWidth() const
        {
            return m_ActiveWidth;
        }
        int ActiveHeight() const
        {
            return m_ActiveHeight;
        }
        void BeginMode2D(const Camera2D& camera);
        void EndMode2D();
        void SetTransform2D(const Mat4& transform, bool active)
        {
            m_Transform2D = transform;
            m_Transform2DActive = active;
        }
        Camera2D GetCamera2D() const
        {
            return m_Camera2D;
        }
        void SetShaderOverride(const SShaderOverride& shaderOverride);
        void SetBlendKind(EBlendKind kind)
        {
            m_BlendKind = kind;
        }
        const SShaderOverride& GetShaderOverride() const
        {
            return m_ShaderOverride;
        }

        ID3D12GraphicsCommandList* BeginUpload();
        bool AllocateUpload(uint64_t bytes, uint64_t alignment, SD3D12UploadSlice& out);
        bool AllocateDynamic(uint64_t bytes, uint64_t alignment, SD3D12UploadSlice& out);
        void EndUpload();
        void TransitionResource(SD3D12TrackedResource& resource, D3D12_RESOURCE_STATES state);
        void Retire(std::shared_ptr<void> object);
        void RetirePipelines(std::vector<Microsoft::WRL::ComPtr<ID3D12PipelineState>>& vPipelines);
        bool ExecuteAndWait();
        bool ReadBackBufferPixels(void* pOutPixels);
        bool IsRecording() const
        {
            return m_Recording;
        }

    private:
        static constexpr UINT BATCH_MAX_VERTICES = 8192 * 4;
        static constexpr UINT MAX_3D_INSTANCES = 4096;
        static constexpr size_t MAX_CONSTANT_BUFFER_BYTES = 65536;
        static constexpr size_t CONSTANT_BUFFER_ALIGNMENT = 256;
        static constexpr uint64_t UPLOAD_PAGE_BYTES = 32ull * 1024ull * 1024ull;
        static constexpr uint64_t DYNAMIC_PAGE_BYTES = 8ull * 1024ull * 1024ull;
        static constexpr uint64_t DEDICATED_UPLOAD_BYTES = 16ull * 1024ull * 1024ull;
        static constexpr uint32_t RING_DESCRIPTORS_PER_FRAME =
            CD3D12Resources::RING_SRV_CAPACITY / D3D12_FRAMES_IN_FLIGHT;

        struct SBatchVertex
        {
            float m_X, m_Y;
            float m_U, m_V;
            float m_R, m_G, m_B, m_A;
        };

        struct SDrawItem
        {
            UINT m_IndexStart = 0;
            UINT m_IndexCount = 0;
            SD3D12Texture* m_pShaderResource = nullptr;
        };

        enum class EQueued3DMode : uint8_t
        {
            UNTEXTURED,
            TEXTURED,
            CUSTOM_SHADER,
        };

        struct SQueued3DDraw
        {
            EQueued3DMode m_Mode = EQueued3DMode::UNTEXTURED;
            size_t m_VertexOffsetFloats = 0;
            UINT m_VertexCount = 0;
            D3D_PRIMITIVE_TOPOLOGY m_Topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
            SD3D12Texture* m_pShaderResource = nullptr;
            SD3D12Texture* m_pNormalResource = nullptr;
            SShaderOverride m_ShaderOverride{};
            size_t m_ConstantOffsetBytes = 0;
            uint32_t m_ConstantSizeBytes = 0;
            D3D12_VERTEX_BUFFER_VIEW m_StaticVertexBuffer{};
            D3D12_INDEX_BUFFER_VIEW m_StaticIndexBuffer{};
            bool m_HasStaticVertexBuffer = false;
            UINT m_IndexCount = 0;
            UINT m_InstanceCount = 1;
            bool m_Indexed = false;
            bool m_UseGpuInstancing = false;
            bool m_BackfaceCulling = false;
            bool m_DepthReadOnly = false;
        };

        struct SUploadPage
        {
            Microsoft::WRL::ComPtr<ID3D12Resource> m_Resource;
            uint8_t* m_pCpu = nullptr;
            D3D12_GPU_VIRTUAL_ADDRESS m_Gpu = 0;
            uint64_t m_Size = 0;
            uint64_t m_Offset = 0;
        };

        struct SDynamicPage
        {
            Microsoft::WRL::ComPtr<ID3D12Resource> m_Upload;
            Microsoft::WRL::ComPtr<ID3D12Resource> m_Resource;
            uint8_t* m_pCpu = nullptr;
            D3D12_GPU_VIRTUAL_ADDRESS m_Gpu = 0;
            uint64_t m_Size = 0;
            uint64_t m_Offset = 0;
            uint64_t m_CopiedOffset = 0;
        };

        struct SFrameResources
        {
            Microsoft::WRL::ComPtr<ID3D12CommandAllocator> m_Allocator;
            Microsoft::WRL::ComPtr<ID3D12CommandAllocator> m_CopyAllocator;
            std::vector<SUploadPage> m_vUploadPages;
            std::vector<SDynamicPage> m_vDynamicPages;
            uint64_t m_FenceValue = 0;
        };

        struct SBindingCache
        {
            ID3D12PipelineState* m_pPipelineState = nullptr;
            D3D_PRIMITIVE_TOPOLOGY m_Topology = D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;
            D3D12_GPU_VIRTUAL_ADDRESS m_aConstantBuffers[3] = {};
            UINT64 m_SrvTable = 0;
            UINT64 m_SamplerTable = 0;
            D3D12_VERTEX_BUFFER_VIEW m_VertexBuffer{};
            D3D12_INDEX_BUFFER_VIEW m_IndexBuffer{};
            D3D12_RECT m_Scissor{};
            bool m_ScissorValid = false;
            UINT m_StencilReference = 0;
            bool m_StencilValid = false;
        };

        struct SRetiredObject
        {
            uint64_t m_FenceValue = 0;
            std::shared_ptr<void> m_Object;
        };

        bool EnsureRecording();
        bool OpenList(bool resetUploads);
        bool Submit();
        bool ExecuteAndWait(bool resetUploads);
        void ResetUploads(SFrameResources& frame);
        void ResetBindings();
        void BindHeaps();
        void BindTargets();
        void BindDefaultTarget();
        void Resolve();
        void ProcessRetired();
        SUploadPage* CreateUploadPage(uint64_t bytes);
        SDynamicPage* CreateDynamicPage(uint64_t bytes);
        void SubmitDynamicCopies();
        D3D12_GPU_VIRTUAL_ADDRESS UploadConstants(const void* pData, size_t bytes);
        D3D12_GPU_VIRTUAL_ADDRESS LightsAddress();
        D3D12_GPU_VIRTUAL_ADDRESS SoftClipAddress();
        D3D12_GPU_DESCRIPTOR_HANDLE BuildSrvTable(const uint32_t aSources[D3D12_SRV_TABLE_SIZE]);
        uint32_t SourceIndex(const SD3D12Texture* pTexture) const;
        bool BindPipeline(const SD3D12ShaderProgram& program, D3D_PRIMITIVE_TOPOLOGY topology, bool cull,
                          EDepthMode depthMode, bool colorWrite);
        void BindVertexBuffer(const D3D12_VERTEX_BUFFER_VIEW& view);
        void BindIndexBuffer(const D3D12_INDEX_BUFFER_VIEW& view);
        void BindConstantBuffer(UINT slot, D3D12_GPU_VIRTUAL_ADDRESS address);
        void BindSrvTable(D3D12_GPU_DESCRIPTOR_HANDLE table);
        void BindSamplerTable(const SD3D12Texture* pTexture);
        void BindScissor(bool batchScissor);
        void BindStencilReference();
        bool Bind2DState(const SD3D12ShaderProgram& program, D3D12_GPU_VIRTUAL_ADDRESS constants);
        void AppendQueuedConstants(SQueued3DDraw& draw, const uint8_t* pData, uint32_t bytes, UINT count,
                                   uint32_t sourceStride);
        void Flush2DBatch();
        void DrawBatch(std::vector<SBatchVertex>& vVertices, std::vector<uint32_t>& vIndices,
                       std::vector<SDrawItem>& vItems, int targetWidth, int targetHeight, bool overlay);
        void ExecuteQueued3DDraw(const SQueued3DDraw& draw, D3D12_GPU_VIRTUAL_ADDRESS vertexBase,
                                 D3D12_GPU_VIRTUAL_ADDRESS constantBase, uint32_t instanceSource);
        void DrawOverride(const std::vector<float>& vVertices, UINT vertexCount, SD3D12Texture* pDrawnResource);
        void BatchTriangle(const SBatchVertex aVertices[3]);
        void BatchQuad(const SBatchVertex aVertices[4], SD3D12Texture* pShaderResource);

        CD3D12Device* m_pDevice = nullptr;
        CD3D12SwapChain* m_pSwapChain = nullptr;
        CD3D12Pipeline* m_pPipeline = nullptr;
        CD3D12Resources* m_pResources = nullptr;
        Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> m_List;
        Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> m_CopyList;
        std::array<SFrameResources, D3D12_FRAMES_IN_FLIGHT> m_aFrames{};
        uint32_t m_FrameIndex = 0;
        uint32_t m_RingCursor = 0;
        uint32_t m_aLastTableSources[D3D12_SRV_TABLE_SIZE] = {};
        D3D12_GPU_DESCRIPTOR_HANDLE m_LastTable{};
        bool m_LastTableValid = false;
        uint64_t m_OutOfFrameUploadBytes = 0;
        D3D12_GPU_VIRTUAL_ADDRESS m_OverrideConstantsGpu = 0;
        std::deque<SRetiredObject> m_vRetired;
        Microsoft::WRL::ComPtr<ID3D12Resource> m_NullConstants;
        D3D12_GPU_VIRTUAL_ADDRESS m_NullConstantsGpu = 0;
        SBindingCache m_Bindings{};
        bool m_Recording = false;
        bool m_FrameActive = false;
        bool m_BackBufferAcquired = false;
        bool m_Resolved = false;
        D3D12_CPU_DESCRIPTOR_HANDLE m_ActiveRtv{};
        D3D12_CPU_DESCRIPTOR_HANDLE m_ActiveDsv{};
        bool m_HasActiveRtv = false;
        bool m_HasActiveDsv = false;
        uint8_t m_ActiveSamples = 1;
        SD3D12Texture* m_pActiveRenderTexture = nullptr;
        uint64_t m_UploadedLightsVersion = 0;
        D3D12_GPU_VIRTUAL_ADDRESS m_LightsGpu = 0;
        uint64_t m_UploadedSoftClipVersion = 0;
        D3D12_GPU_VIRTUAL_ADDRESS m_SoftClipGpu = 0;
        EBlendKind m_BlendKind = EBlendKind::ALPHA;
        int m_DefaultWidth = 0;
        int m_DefaultHeight = 0;
        int m_ActiveWidth = 0;
        int m_ActiveHeight = 0;
        int m_ViewportWidth = 0;
        int m_ViewportHeight = 0;
        Camera2D m_Camera2D{};
        bool m_Transform2DActive = false;
        Mat4 m_Transform2D = Mat4::identity();
        bool m_Camera2DActive = false;
        SShaderOverride m_ShaderOverride{};
        std::vector<uint8_t> m_vOverrideConstants;

        SD3D12Texture* m_pWhiteTexture = nullptr;
        ITexture m_WhiteTexture{};
        std::vector<SBatchVertex> m_vBatchVertices;
        std::vector<uint32_t> m_vBatchIndices;
        std::vector<SDrawItem> m_vBatchDrawItems;
        bool m_DrawingDebugOverlay = false;
        std::vector<SBatchVertex> m_vOverlayVertices;
        std::vector<uint32_t> m_vOverlayIndices;
        std::vector<SDrawItem> m_vOverlayDrawItems;

        std::vector<SInstanceTransform> m_vQueued3DInstances;
        std::vector<float> m_vQueued3DVertices;
        std::vector<uint8_t> m_vQueued3DConstants;
        std::vector<SQueued3DDraw> m_vQueued3DDraws;
    };
} // qci
#endif
#endif // __QUARK_D3D12_COMMAND_CONTEXT__
