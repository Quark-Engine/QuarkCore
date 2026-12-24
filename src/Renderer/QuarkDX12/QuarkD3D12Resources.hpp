#ifndef __QUARK_D3D12_RESOURCES__
#define __QUARK_D3D12_RESOURCES__

#if defined(_WIN32)
#include "QuarkD3D12Common.hpp"
#include "../QuarkTexture.hpp"
#include <memory>
#include <unordered_map>
#include <vector>

namespace qci
{
    class CD3D12CommandContext;
    class CD3D12Resources;

    struct SD3D12Texture
    {
        CD3D12Resources* m_pOwner = nullptr;
        SD3D12TrackedResource m_Color;
        SD3D12TrackedResource m_Depth;
        uint32_t m_SrvIndex = D3D12_INVALID_DESCRIPTOR;
        uint32_t m_RtvIndex = D3D12_INVALID_DESCRIPTOR;
        uint32_t m_DsvIndex = D3D12_INVALID_DESCRIPTOR;
        int m_Width = 0;
        int m_Height = 0;
        int m_FilterOverride = -1;

        SD3D12Texture() = default;
        SD3D12Texture(const SD3D12Texture&) = delete;
        SD3D12Texture& operator=(const SD3D12Texture&) = delete;
        ~SD3D12Texture();
    };

    struct SD3D12Buffer
    {
        Microsoft::WRL::ComPtr<ID3D12Resource> m_Resource;
        D3D12_GPU_VIRTUAL_ADDRESS m_Gpu = 0;
        uint32_t m_Bytes = 0;
    };

    class CD3D12Resources
    {
    public:
        static constexpr uint32_t PERSISTENT_SRV_CAPACITY = 32768;
        static constexpr uint32_t RING_SRV_CAPACITY = 229376;
        static constexpr uint32_t RTV_CAPACITY = 1024;
        static constexpr uint32_t DSV_CAPACITY = 1024;
        static constexpr uint32_t NULL_TEXTURE_SRV = 0;
        static constexpr uint32_t NULL_BUFFER_SRV = 1;
        static constexpr uint32_t FIRST_INSTANCE_SRV = 2;
        static constexpr uint32_t FIRST_FREE_SRV = FIRST_INSTANCE_SRV + D3D12_FRAMES_IN_FLIGHT;
        static constexpr uint64_t MAX_RECYCLED_BUFFER_BYTES = 64ull * 1024ull * 1024ull;

        void Initialize(ID3D12Device* pDevice, CD3D12CommandContext* pContext);
        void Shutdown();

        ITexture CreateTexture(const uint8_t* pPixels, int width, int height);
        ITexture CreateMipmappedTexture(const uint8_t* pPixels, int width, int height);
        ITexture CreateCubemap(const uint8_t* pRgbaFaces, int faceSize);
        IRenderTexture CreateRenderTexture(int width, int height);
        std::shared_ptr<SD3D12Buffer> CreateBuffer(const void* pData, uint32_t bytes);
        void RecycleBuffer(std::shared_ptr<SD3D12Buffer> buffer);
        bool UpdateTexture(uint32_t id, const uint8_t* pPixels, int width, int height);
        bool UpdateTextureRegion(uint32_t id, const uint8_t* pPixels, int offsetX, int offsetY, int width, int height);
        SD3D12Texture* ShaderResource(uint32_t id) const;
        SD3D12Texture* RenderTarget(uint32_t id) const;
        bool IsRenderTexture(uint32_t id) const;
        void DestroyTexture(uint32_t id);
        void DestroyRenderTexture(uint32_t id);
        bool ReadPixels(uint32_t id, void* pOutPixels, int width, int height);

        uint32_t AllocateSrv();
        void FreeSrv(uint32_t index);
        void ReleaseDescriptors(SD3D12Texture& texture);
        bool AllocateExternalSrv(D3D12_CPU_DESCRIPTOR_HANDLE* pCpu, D3D12_GPU_DESCRIPTOR_HANDLE* pGpu);
        void FreeExternalSrv(D3D12_CPU_DESCRIPTOR_HANDLE cpu);

        D3D12_CPU_DESCRIPTOR_HANDLE SrvCpu(uint32_t index) const
        {
            return d3d12::Offset(m_SrvCpuStart, index, m_SrvIncrement);
        }
        D3D12_CPU_DESCRIPTOR_HANDLE SrvShaderVisibleCpu(uint32_t index) const
        {
            return d3d12::Offset(m_SrvGpuHeapCpuStart, index, m_SrvIncrement);
        }
        D3D12_GPU_DESCRIPTOR_HANDLE SrvGpu(uint32_t index) const
        {
            return d3d12::Offset(m_SrvGpuStart, index, m_SrvIncrement);
        }
        D3D12_CPU_DESCRIPTOR_HANDLE Rtv(uint32_t index) const
        {
            return d3d12::Offset(m_RtvStart, index, m_RtvIncrement);
        }
        D3D12_CPU_DESCRIPTOR_HANDLE Dsv(uint32_t index) const
        {
            return d3d12::Offset(m_DsvStart, index, m_DsvIncrement);
        }
        ID3D12DescriptorHeap* ShaderVisibleHeap() const
        {
            return m_SrvGpuHeap.Get();
        }
        uint32_t SrvIncrement() const
        {
            return m_SrvIncrement;
        }

    private:
        ITexture CreateShaderTexture(const D3D12_RESOURCE_DESC& desc, const std::vector<const uint8_t*>& vSubresources,
                                     const D3D12_SHADER_RESOURCE_VIEW_DESC& viewDesc, int width, int height);
        bool UploadSubresources(SD3D12Texture& texture, const D3D12_RESOURCE_DESC& desc,
                                const std::vector<const uint8_t*>& vSubresources);
        std::shared_ptr<SD3D12Buffer> TakeRecycledBuffer(uint32_t bytes);
        uint32_t AllocateFromList(std::vector<uint32_t>& vFree, uint32_t& next, uint32_t capacity);

        ID3D12Device* m_pDevice = nullptr;
        CD3D12CommandContext* m_pContext = nullptr;
        Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_SrvCpuHeap;
        Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_SrvGpuHeap;
        Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_RtvHeap;
        Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_DsvHeap;
        D3D12_CPU_DESCRIPTOR_HANDLE m_SrvCpuStart{};
        D3D12_CPU_DESCRIPTOR_HANDLE m_SrvGpuHeapCpuStart{};
        D3D12_GPU_DESCRIPTOR_HANDLE m_SrvGpuStart{};
        D3D12_CPU_DESCRIPTOR_HANDLE m_RtvStart{};
        D3D12_CPU_DESCRIPTOR_HANDLE m_DsvStart{};
        uint32_t m_SrvIncrement = 0;
        uint32_t m_RtvIncrement = 0;
        uint32_t m_DsvIncrement = 0;
        std::vector<uint32_t> m_vFreeSrv;
        std::vector<uint32_t> m_vFreeRtv;
        std::vector<uint32_t> m_vFreeDsv;
        uint32_t m_NextSrv = FIRST_FREE_SRV;
        uint32_t m_NextRtv = 0;
        uint32_t m_NextDsv = 0;
        std::unordered_map<uint32_t, std::shared_ptr<SD3D12Texture>> m_Textures;
        std::unordered_map<uint32_t, std::shared_ptr<SD3D12Texture>> m_RenderTextures;
        std::vector<std::shared_ptr<SD3D12Buffer>> m_vRecycledBuffers;
        uint64_t m_RecycledBufferBytes = 0;
        uint32_t m_NextTextureId = 1;
    };
} // qci
#endif
#endif // __QUARK_D3D12_RESOURCES__
