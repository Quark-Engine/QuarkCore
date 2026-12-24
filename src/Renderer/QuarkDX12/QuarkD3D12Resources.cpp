#include "QuarkD3D12Resources.hpp"
#include "QuarkD3D12CommandContext.hpp"
#include "../QuarkMipChain.hpp"

#if defined(_WIN32)
#include <algorithm>
#include <cstring>
#include <limits>
#include <utility>

namespace qci
{
    namespace
    {
        constexpr D3D12_RESOURCE_STATES SHADER_RESOURCE_STATE =
            D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
    } // anonymous

    SD3D12Texture::~SD3D12Texture()
    {
        if (m_pOwner)
        {
            m_pOwner->ReleaseDescriptors(*this);
        }
    }

    void CD3D12Resources::Initialize(ID3D12Device* pDevice, CD3D12CommandContext* pContext)
    {
        TraceLog(LogLevel::Trace, "D3D12", "Creating descriptor heaps...");

        m_pDevice = pDevice;
        m_pContext = pContext;

        D3D12_DESCRIPTOR_HEAP_DESC desc{};
        desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        desc.NumDescriptors = PERSISTENT_SRV_CAPACITY;
        d3d12::ThrowIfFailed(pDevice->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&m_SrvCpuHeap)),
                             "ID3D12Device::CreateDescriptorHeap SRV staging");
        desc.NumDescriptors = PERSISTENT_SRV_CAPACITY + RING_SRV_CAPACITY;
        desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        d3d12::ThrowIfFailed(pDevice->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&m_SrvGpuHeap)),
                             "ID3D12Device::CreateDescriptorHeap SRV shader visible");

        D3D12_DESCRIPTOR_HEAP_DESC rtvDesc{};
        rtvDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        rtvDesc.NumDescriptors = RTV_CAPACITY;
        d3d12::ThrowIfFailed(pDevice->CreateDescriptorHeap(&rtvDesc, IID_PPV_ARGS(&m_RtvHeap)),
                             "ID3D12Device::CreateDescriptorHeap RTV");
        D3D12_DESCRIPTOR_HEAP_DESC dsvDesc{};
        dsvDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
        dsvDesc.NumDescriptors = DSV_CAPACITY;
        d3d12::ThrowIfFailed(pDevice->CreateDescriptorHeap(&dsvDesc, IID_PPV_ARGS(&m_DsvHeap)),
                             "ID3D12Device::CreateDescriptorHeap DSV");

        m_SrvIncrement = pDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        m_RtvIncrement = pDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
        m_DsvIncrement = pDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
        m_SrvCpuStart = m_SrvCpuHeap->GetCPUDescriptorHandleForHeapStart();
        m_SrvGpuHeapCpuStart = m_SrvGpuHeap->GetCPUDescriptorHandleForHeapStart();
        m_SrvGpuStart = m_SrvGpuHeap->GetGPUDescriptorHandleForHeapStart();
        m_RtvStart = m_RtvHeap->GetCPUDescriptorHandleForHeapStart();
        m_DsvStart = m_DsvHeap->GetCPUDescriptorHandleForHeapStart();
        m_NextSrv = FIRST_FREE_SRV;
        m_NextRtv = 0;
        m_NextDsv = 0;

        D3D12_SHADER_RESOURCE_VIEW_DESC nullTexture{};
        nullTexture.Format = D3D12_COLOR_FORMAT;
        nullTexture.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        nullTexture.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        nullTexture.Texture2D.MipLevels = 1;
        pDevice->CreateShaderResourceView(nullptr, &nullTexture, SrvCpu(NULL_TEXTURE_SRV));
        pDevice->CreateShaderResourceView(nullptr, &nullTexture, SrvShaderVisibleCpu(NULL_TEXTURE_SRV));

        D3D12_SHADER_RESOURCE_VIEW_DESC nullBuffer{};
        nullBuffer.Format = DXGI_FORMAT_UNKNOWN;
        nullBuffer.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
        nullBuffer.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        nullBuffer.Buffer.NumElements = 1;
        nullBuffer.Buffer.StructureByteStride = 16;
        pDevice->CreateShaderResourceView(nullptr, &nullBuffer, SrvCpu(NULL_BUFFER_SRV));
        pDevice->CreateShaderResourceView(nullptr, &nullBuffer, SrvShaderVisibleCpu(NULL_BUFFER_SRV));
        for (uint32_t frame = 0; frame < D3D12_FRAMES_IN_FLIGHT; ++frame)
        {
            pDevice->CreateShaderResourceView(nullptr, &nullBuffer, SrvCpu(FIRST_INSTANCE_SRV + frame));
        }

        TraceLog(LogLevel::Info, "D3D12",
                 TextFormat("Descriptor heaps created (SRV: %u persistent + %u ring, RTV: %u, DSV: %u).",
                            PERSISTENT_SRV_CAPACITY, RING_SRV_CAPACITY, RTV_CAPACITY, DSV_CAPACITY));
    }

    void CD3D12Resources::Shutdown()
    {
        TraceLog(LogLevel::Trace, "D3D12", "Releasing D3D12 resources...");
        m_Textures.clear();
        m_RenderTextures.clear();
        m_vRecycledBuffers.clear();
        m_RecycledBufferBytes = 0;
        m_vFreeSrv.clear();
        m_vFreeRtv.clear();
        m_vFreeDsv.clear();
        m_SrvCpuHeap.Reset();
        m_SrvGpuHeap.Reset();
        m_RtvHeap.Reset();
        m_DsvHeap.Reset();
        m_pDevice = nullptr;
        m_pContext = nullptr;
        TraceLog(LogLevel::Trace, "D3D12", "D3D12 resources released.");
    }

    uint32_t CD3D12Resources::AllocateFromList(std::vector<uint32_t>& vFree, uint32_t& next, uint32_t capacity)
    {
        if (!vFree.empty())
        {
            const uint32_t index = vFree.back();
            vFree.pop_back();
            return index;
        }
        if (next >= capacity)
        {
            return D3D12_INVALID_DESCRIPTOR;
        }
        return next++;
    }

    uint32_t CD3D12Resources::AllocateSrv()
    {
        const uint32_t index = AllocateFromList(m_vFreeSrv, m_NextSrv, PERSISTENT_SRV_CAPACITY);
        if (index == D3D12_INVALID_DESCRIPTOR)
        {
            TraceLog(LogLevel::Error, "D3D12", "Persistent SRV descriptor heap is exhausted.");
        }
        return index;
    }

    void CD3D12Resources::FreeSrv(uint32_t index)
    {
        if (index != D3D12_INVALID_DESCRIPTOR && index >= FIRST_FREE_SRV)
        {
            m_vFreeSrv.push_back(index);
        }
    }

    void CD3D12Resources::ReleaseDescriptors(SD3D12Texture& texture)
    {
        if (!m_pDevice)
        {
            return;
        }
        FreeSrv(texture.m_SrvIndex);
        if (texture.m_RtvIndex != D3D12_INVALID_DESCRIPTOR)
        {
            m_vFreeRtv.push_back(texture.m_RtvIndex);
        }
        if (texture.m_DsvIndex != D3D12_INVALID_DESCRIPTOR)
        {
            m_vFreeDsv.push_back(texture.m_DsvIndex);
        }
        texture.m_SrvIndex = D3D12_INVALID_DESCRIPTOR;
        texture.m_RtvIndex = D3D12_INVALID_DESCRIPTOR;
        texture.m_DsvIndex = D3D12_INVALID_DESCRIPTOR;
    }

    bool CD3D12Resources::AllocateExternalSrv(D3D12_CPU_DESCRIPTOR_HANDLE* pCpu, D3D12_GPU_DESCRIPTOR_HANDLE* pGpu)
    {
        const uint32_t index = AllocateSrv();
        if (index == D3D12_INVALID_DESCRIPTOR || !pCpu || !pGpu)
        {
            FreeSrv(index);
            return false;
        }
        *pCpu = SrvShaderVisibleCpu(index);
        *pGpu = SrvGpu(index);
        return true;
    }

    void CD3D12Resources::FreeExternalSrv(D3D12_CPU_DESCRIPTOR_HANDLE cpu)
    {
        if (m_SrvIncrement == 0 || cpu.ptr < m_SrvGpuHeapCpuStart.ptr)
        {
            return;
        }
        FreeSrv(static_cast<uint32_t>((cpu.ptr - m_SrvGpuHeapCpuStart.ptr) / m_SrvIncrement));
    }

    bool CD3D12Resources::UploadSubresources(SD3D12Texture& texture, const D3D12_RESOURCE_DESC& desc,
                                             const std::vector<const uint8_t*>& vSubresources)
    {
        const UINT count = static_cast<UINT>(vSubresources.size());
        std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> vLayouts(count);
        std::vector<UINT> vRows(count);
        std::vector<UINT64> vRowBytes(count);
        UINT64 totalBytes = 0;
        m_pDevice->GetCopyableFootprints(&desc, 0, count, 0, vLayouts.data(), vRows.data(), vRowBytes.data(),
                                         &totalBytes);

        ID3D12GraphicsCommandList* pList = m_pContext->BeginUpload();
        SD3D12UploadSlice slice{};
        if (!pList || !m_pContext->AllocateUpload(totalBytes, D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT, slice))
        {
            return false;
        }

        m_pContext->TransitionResource(texture.m_Color, D3D12_RESOURCE_STATE_COPY_DEST);
        for (UINT i = 0; i < count; ++i)
        {
            const D3D12_PLACED_SUBRESOURCE_FOOTPRINT& layout = vLayouts[i];
            const size_t sourcePitch = static_cast<size_t>(layout.Footprint.Width) * 4u;
            for (UINT row = 0; row < vRows[i]; ++row)
            {
                std::memcpy(slice.m_pCpu + layout.Offset + static_cast<size_t>(row) * layout.Footprint.RowPitch,
                            vSubresources[i] + static_cast<size_t>(row) * sourcePitch, sourcePitch);
            }

            D3D12_TEXTURE_COPY_LOCATION destination{};
            destination.pResource = texture.m_Color.m_Resource.Get();
            destination.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
            destination.SubresourceIndex = i;
            D3D12_TEXTURE_COPY_LOCATION source{};
            source.pResource = slice.m_pResource;
            source.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
            source.PlacedFootprint = layout;
            source.PlacedFootprint.Offset += slice.m_Offset;
            pList->CopyTextureRegion(&destination, 0, 0, 0, &source, nullptr);
        }
        m_pContext->TransitionResource(texture.m_Color, SHADER_RESOURCE_STATE);
        m_pContext->EndUpload();
        return true;
    }

    ITexture CD3D12Resources::CreateShaderTexture(const D3D12_RESOURCE_DESC& desc,
                                                  const std::vector<const uint8_t*>& vSubresources,
                                                  const D3D12_SHADER_RESOURCE_VIEW_DESC& viewDesc, int width,
                                                  int height)
    {
        auto texture = std::make_shared<SD3D12Texture>();
        const D3D12_HEAP_PROPERTIES heap = d3d12::HeapProperties(D3D12_HEAP_TYPE_DEFAULT);
        if (FAILED(m_pDevice->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
                                                      D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                                      IID_PPV_ARGS(&texture->m_Color.m_Resource))))
        {
            TraceLog(LogLevel::Error, "TEXTURE",
                     TextFormat("[D3D12] Failed to create texture resource (%dx%d)", width, height));
            return ITexture{};
        }
        texture->m_Color.m_State = D3D12_RESOURCE_STATE_COPY_DEST;
        texture->m_Width = width;
        texture->m_Height = height;

        if (!UploadSubresources(*texture, desc, vSubresources))
        {
            m_pContext->Retire(texture);
            return ITexture{};
        }

        texture->m_SrvIndex = AllocateSrv();
        texture->m_pOwner = this;
        if (texture->m_SrvIndex == D3D12_INVALID_DESCRIPTOR)
        {
            m_pContext->Retire(texture);
            return ITexture{};
        }
        m_pDevice->CreateShaderResourceView(texture->m_Color.m_Resource.Get(), &viewDesc, SrvCpu(texture->m_SrvIndex));
        m_pDevice->CreateShaderResourceView(texture->m_Color.m_Resource.Get(), &viewDesc,
                                            SrvShaderVisibleCpu(texture->m_SrvIndex));

        const ITexture result{
            m_NextTextureId++, width, height, static_cast<int>(desc.MipLevels), PIXELFORMAT_UNCOMPRESSED_R8G8B8A8, true
        };
        m_Textures.emplace(result.m_Id, std::move(texture));
        return result;
    }

    ITexture CD3D12Resources::CreateTexture(const uint8_t* pPixels, int width, int height)
    {
        if (!m_pDevice || !pPixels || width <= 0 || height <= 0)
        {
            return ITexture{};
        }

        const D3D12_RESOURCE_DESC desc =
            d3d12::Texture2DDesc(D3D12_COLOR_FORMAT, static_cast<uint32_t>(width), static_cast<uint32_t>(height), 1, 1,
                                 1, D3D12_RESOURCE_FLAG_NONE);
        D3D12_SHADER_RESOURCE_VIEW_DESC viewDesc{};
        viewDesc.Format = D3D12_COLOR_FORMAT;
        viewDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        viewDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        viewDesc.Texture2D.MipLevels = 1;
        return CreateShaderTexture(desc, { pPixels }, viewDesc, width, height);
    }

    ITexture CD3D12Resources::CreateMipmappedTexture(const uint8_t* pPixels, int width, int height)
    {
        if (!m_pDevice || !pPixels || width <= 0 || height <= 0)
        {
            return ITexture{};
        }

        const std::vector<SMipLevel> vMipChain = BuildMipChain(pPixels, width, height);
        const uint16_t mipLevels = static_cast<uint16_t>(vMipChain.size() + 1u);
        std::vector<const uint8_t*> vSubresources;
        vSubresources.reserve(mipLevels);
        vSubresources.push_back(pPixels);
        for (const SMipLevel& level : vMipChain)
        {
            vSubresources.push_back(level.m_vPixels.data());
        }

        const D3D12_RESOURCE_DESC desc =
            d3d12::Texture2DDesc(D3D12_COLOR_FORMAT, static_cast<uint32_t>(width), static_cast<uint32_t>(height), 1,
                                 mipLevels, 1, D3D12_RESOURCE_FLAG_NONE);
        D3D12_SHADER_RESOURCE_VIEW_DESC viewDesc{};
        viewDesc.Format = D3D12_COLOR_FORMAT;
        viewDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        viewDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        viewDesc.Texture2D.MipLevels = mipLevels;
        return CreateShaderTexture(desc, vSubresources, viewDesc, width, height);
    }

    ITexture CD3D12Resources::CreateCubemap(const uint8_t* pRgbaFaces, int faceSize)
    {
        if (!m_pDevice || !pRgbaFaces || faceSize <= 0 ||
            static_cast<uint64_t>(faceSize) * 4 > std::numeric_limits<UINT>::max())
        {
            return ITexture{};
        }

        const size_t faceBytes = static_cast<size_t>(faceSize) * faceSize * 4;
        std::vector<const uint8_t*> vSubresources;
        for (size_t face = 0; face < 6; ++face)
        {
            vSubresources.push_back(pRgbaFaces + face * faceBytes);
        }

        const D3D12_RESOURCE_DESC desc =
            d3d12::Texture2DDesc(D3D12_COLOR_FORMAT, static_cast<uint32_t>(faceSize), static_cast<uint32_t>(faceSize),
                                 6, 1, 1, D3D12_RESOURCE_FLAG_NONE);
        D3D12_SHADER_RESOURCE_VIEW_DESC viewDesc{};
        viewDesc.Format = D3D12_COLOR_FORMAT;
        viewDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
        viewDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        viewDesc.TextureCube.MipLevels = 1;
        return CreateShaderTexture(desc, vSubresources, viewDesc, faceSize, faceSize);
    }

    IRenderTexture CD3D12Resources::CreateRenderTexture(int width, int height)
    {
        IRenderTexture result{};
        if (!m_pDevice || width <= 0 || height <= 0)
        {
            return result;
        }

        auto texture = std::make_shared<SD3D12Texture>();
        texture->m_Width = width;
        texture->m_Height = height;
        const D3D12_HEAP_PROPERTIES heap = d3d12::HeapProperties(D3D12_HEAP_TYPE_DEFAULT);

        const D3D12_RESOURCE_DESC colorDesc =
            d3d12::Texture2DDesc(D3D12_COLOR_FORMAT, static_cast<uint32_t>(width), static_cast<uint32_t>(height), 1, 1,
                                 1, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET);
        D3D12_CLEAR_VALUE colorClear{};
        colorClear.Format = D3D12_COLOR_FORMAT;
        if (FAILED(m_pDevice->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &colorDesc, SHADER_RESOURCE_STATE,
                                                      &colorClear, IID_PPV_ARGS(&texture->m_Color.m_Resource))))
        {
            TraceLog(LogLevel::Error, "RENDER_TARGET", "[D3D12] Failed to create render target color resource.");
            return result;
        }
        texture->m_Color.m_State = SHADER_RESOURCE_STATE;

        const D3D12_RESOURCE_DESC depthDesc =
            d3d12::Texture2DDesc(D3D12_DEPTH_FORMAT, static_cast<uint32_t>(width), static_cast<uint32_t>(height), 1, 1,
                                 1, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL | D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE);
        D3D12_CLEAR_VALUE depthClear{};
        depthClear.Format = D3D12_DEPTH_FORMAT;
        depthClear.DepthStencil.Depth = 1.0f;
        if (FAILED(m_pDevice->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &depthDesc,
                                                      D3D12_RESOURCE_STATE_DEPTH_WRITE, &depthClear,
                                                      IID_PPV_ARGS(&texture->m_Depth.m_Resource))))
        {
            TraceLog(LogLevel::Error, "RENDER_TARGET", "[D3D12] Failed to create render target depth resource.");
            return result;
        }
        texture->m_Depth.m_State = D3D12_RESOURCE_STATE_DEPTH_WRITE;

        texture->m_SrvIndex = AllocateSrv();
        texture->m_RtvIndex = AllocateFromList(m_vFreeRtv, m_NextRtv, RTV_CAPACITY);
        texture->m_DsvIndex = AllocateFromList(m_vFreeDsv, m_NextDsv, DSV_CAPACITY);
        texture->m_pOwner = this;
        if (texture->m_SrvIndex == D3D12_INVALID_DESCRIPTOR || texture->m_RtvIndex == D3D12_INVALID_DESCRIPTOR ||
            texture->m_DsvIndex == D3D12_INVALID_DESCRIPTOR)
        {
            TraceLog(LogLevel::Error, "RENDER_TARGET", "[D3D12] Render target descriptor heaps are exhausted.");
            return result;
        }

        D3D12_SHADER_RESOURCE_VIEW_DESC viewDesc{};
        viewDesc.Format = D3D12_COLOR_FORMAT;
        viewDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        viewDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        viewDesc.Texture2D.MipLevels = 1;
        m_pDevice->CreateShaderResourceView(texture->m_Color.m_Resource.Get(), &viewDesc, SrvCpu(texture->m_SrvIndex));
        m_pDevice->CreateShaderResourceView(texture->m_Color.m_Resource.Get(), &viewDesc,
                                            SrvShaderVisibleCpu(texture->m_SrvIndex));
        m_pDevice->CreateRenderTargetView(texture->m_Color.m_Resource.Get(), nullptr, Rtv(texture->m_RtvIndex));
        m_pDevice->CreateDepthStencilView(texture->m_Depth.m_Resource.Get(), nullptr, Dsv(texture->m_DsvIndex));

        result.m_Id = m_NextTextureId++;
        result.m_Texture = { result.m_Id, width, height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8, true };
        m_RenderTextures.emplace(result.m_Id, std::move(texture));
        return result;
    }

    void CD3D12Resources::RecycleBuffer(std::shared_ptr<SD3D12Buffer> buffer)
    {
        if (!buffer || !m_pContext)
        {
            return;
        }
        m_pContext->Retire(buffer);
        m_RecycledBufferBytes += buffer->m_Bytes;
        m_vRecycledBuffers.push_back(std::move(buffer));

        size_t evictedCount = 0;
        while (m_RecycledBufferBytes > MAX_RECYCLED_BUFFER_BYTES)
        {
            m_RecycledBufferBytes -= m_vRecycledBuffers[evictedCount]->m_Bytes;
            ++evictedCount;
        }
        m_vRecycledBuffers.erase(m_vRecycledBuffers.begin(),
                                 m_vRecycledBuffers.begin() + static_cast<std::ptrdiff_t>(evictedCount));
    }

    std::shared_ptr<SD3D12Buffer> CD3D12Resources::TakeRecycledBuffer(uint32_t bytes)
    {
        const auto found = std::find_if(m_vRecycledBuffers.begin(), m_vRecycledBuffers.end(),
                                        [bytes](const std::shared_ptr<SD3D12Buffer>& candidate)
                                        {
                                            return candidate->m_Bytes == bytes && candidate.use_count() == 1;
                                        });
        if (found == m_vRecycledBuffers.end())
        {
            return nullptr;
        }
        std::shared_ptr<SD3D12Buffer> buffer = std::move(*found);
        m_vRecycledBuffers.erase(found);
        m_RecycledBufferBytes -= bytes;
        return buffer;
    }

    std::shared_ptr<SD3D12Buffer> CD3D12Resources::CreateBuffer(const void* pData, uint32_t bytes)
    {
        if (!m_pDevice || !pData || bytes == 0)
        {
            return nullptr;
        }

        std::shared_ptr<SD3D12Buffer> buffer = TakeRecycledBuffer(bytes);
        if (!buffer)
        {
            buffer = std::make_shared<SD3D12Buffer>();
            const D3D12_HEAP_PROPERTIES heap = d3d12::HeapProperties(D3D12_HEAP_TYPE_DEFAULT);
            const D3D12_RESOURCE_DESC desc = d3d12::BufferDesc(bytes);
            if (FAILED(m_pDevice->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
                                                          D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                                          IID_PPV_ARGS(&buffer->m_Resource))))
            {
                return nullptr;
            }
        }

        ID3D12GraphicsCommandList* pList = m_pContext->BeginUpload();
        SD3D12UploadSlice slice{};
        if (!pList || !m_pContext->AllocateUpload(bytes, 16, slice))
        {
            m_pContext->Retire(buffer);
            return nullptr;
        }
        std::memcpy(slice.m_pCpu, pData, bytes);
        pList->CopyBufferRegion(buffer->m_Resource.Get(), 0, slice.m_pResource, slice.m_Offset, bytes);

        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = buffer->m_Resource.Get();
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
        barrier.Transition.StateAfter =
            D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER | D3D12_RESOURCE_STATE_INDEX_BUFFER;
        pList->ResourceBarrier(1, &barrier);
        m_pContext->EndUpload();

        buffer->m_Gpu = buffer->m_Resource->GetGPUVirtualAddress();
        buffer->m_Bytes = bytes;
        return buffer;
    }

    SD3D12Texture* CD3D12Resources::ShaderResource(uint32_t id) const
    {
        const auto texture = m_Textures.find(id);
        if (texture != m_Textures.end())
        {
            return texture->second.get();
        }
        const auto renderTexture = m_RenderTextures.find(id);
        return renderTexture == m_RenderTextures.end() ? nullptr : renderTexture->second.get();
    }

    SD3D12Texture* CD3D12Resources::RenderTarget(uint32_t id) const
    {
        const auto renderTexture = m_RenderTextures.find(id);
        return renderTexture == m_RenderTextures.end() ? nullptr : renderTexture->second.get();
    }

    bool CD3D12Resources::IsRenderTexture(uint32_t id) const
    {
        return m_RenderTextures.find(id) != m_RenderTextures.end();
    }

    void CD3D12Resources::DestroyTexture(uint32_t id)
    {
        const auto texture = m_Textures.find(id);
        if (texture == m_Textures.end())
        {
            return;
        }
        if (m_pContext)
        {
            m_pContext->Retire(std::move(texture->second));
        }
        m_Textures.erase(texture);
    }

    void CD3D12Resources::DestroyRenderTexture(uint32_t id)
    {
        const auto renderTexture = m_RenderTextures.find(id);
        if (renderTexture == m_RenderTextures.end())
        {
            return;
        }
        if (m_pContext)
        {
            m_pContext->Retire(std::move(renderTexture->second));
        }
        m_RenderTextures.erase(renderTexture);
    }

    bool CD3D12Resources::ReadPixels(uint32_t id, void* pOutPixels, int width, int height)
    {
        SD3D12Texture* pTexture = ShaderResource(id);
        if (!pTexture || !pOutPixels || width <= 0 || height <= 0 || !m_pContext)
        {
            return false;
        }

        const uint32_t copyWidth = static_cast<uint32_t>(std::min(width, pTexture->m_Width));
        const uint32_t copyHeight = static_cast<uint32_t>(std::min(height, pTexture->m_Height));
        const uint32_t rowPitch = static_cast<uint32_t>(
            d3d12::AlignUp(static_cast<uint64_t>(copyWidth) * 4u, D3D12_TEXTURE_DATA_PITCH_ALIGNMENT));
        const uint64_t bytes = static_cast<uint64_t>(rowPitch) * copyHeight;

        Microsoft::WRL::ComPtr<ID3D12Resource> readback;
        const D3D12_HEAP_PROPERTIES heap = d3d12::HeapProperties(D3D12_HEAP_TYPE_READBACK);
        const D3D12_RESOURCE_DESC desc = d3d12::BufferDesc(bytes);
        if (FAILED(m_pDevice->CreateCommittedResource(
                &heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&readback))))
        {
            return false;
        }

        ID3D12GraphicsCommandList* pList = m_pContext->BeginUpload();
        if (!pList)
        {
            return false;
        }
        const D3D12_RESOURCE_STATES previousState = pTexture->m_Color.m_State;
        m_pContext->TransitionResource(pTexture->m_Color, D3D12_RESOURCE_STATE_COPY_SOURCE);

        D3D12_TEXTURE_COPY_LOCATION destination{};
        destination.pResource = readback.Get();
        destination.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        destination.PlacedFootprint.Footprint.Format = D3D12_COLOR_FORMAT;
        destination.PlacedFootprint.Footprint.Width = copyWidth;
        destination.PlacedFootprint.Footprint.Height = copyHeight;
        destination.PlacedFootprint.Footprint.Depth = 1;
        destination.PlacedFootprint.Footprint.RowPitch = rowPitch;
        D3D12_TEXTURE_COPY_LOCATION source{};
        source.pResource = pTexture->m_Color.m_Resource.Get();
        source.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        source.SubresourceIndex = 0;
        D3D12_BOX box{ 0, 0, 0, copyWidth, copyHeight, 1 };
        pList->CopyTextureRegion(&destination, 0, 0, 0, &source, &box);
        m_pContext->TransitionResource(pTexture->m_Color, previousState);

        if (!m_pContext->ExecuteAndWait())
        {
            return false;
        }

        void* pMapped = nullptr;
        const D3D12_RANGE readRange{ 0, static_cast<SIZE_T>(bytes) };
        if (FAILED(readback->Map(0, &readRange, &pMapped)))
        {
            return false;
        }
        const size_t outPitch = static_cast<size_t>(width) * 4u;
        uint8_t* pDst = static_cast<uint8_t*>(pOutPixels);
        std::memset(pDst, 0, outPitch * static_cast<size_t>(height));
        for (uint32_t y = 0; y < copyHeight; ++y)
        {
            std::memcpy(pDst + y * outPitch, static_cast<const uint8_t*>(pMapped) + static_cast<size_t>(y) * rowPitch,
                        static_cast<size_t>(copyWidth) * 4u);
        }
        const D3D12_RANGE writeRange{ 0, 0 };
        readback->Unmap(0, &writeRange);
        return true;
    }

    bool CD3D12Resources::UpdateTexture(uint32_t id, const uint8_t* pPixels, int width, int height)
    {
        if (!pPixels || width <= 0 || height <= 0)
        {
            return false;
        }

        const auto texture = m_Textures.find(id);
        if (texture == m_Textures.end())
        {
            TraceLog(LogLevel::Warn, "TEXTURE", TextFormat("[D3D12] Texture not found for update (ID: %u)", id));
            return false;
        }
        if (texture->second->m_Width != width || texture->second->m_Height != height)
        {
            TraceLog(LogLevel::Warn, "TEXTURE",
                     TextFormat("[D3D12] Texture size mismatch: expected %dx%d, got %dx%d", texture->second->m_Width,
                                texture->second->m_Height, width, height));
            return false;
        }

        const bool updated = UpdateTextureRegion(id, pPixels, 0, 0, width, height);
        if (updated)
        {
            TraceLog(LogLevel::Trace, "TEXTURE",
                     TextFormat("[D3D12] Texture updated (ID: %u, %dx%d)", id, width, height));
        }
        return updated;
    }

    bool CD3D12Resources::UpdateTextureRegion(uint32_t id, const uint8_t* pPixels, int offsetX, int offsetY, int width,
                                              int height)
    {
        if (!pPixels || width <= 0 || height <= 0 || offsetX < 0 || offsetY < 0 || !m_pContext)
        {
            return false;
        }

        const auto texture = m_Textures.find(id);
        if (texture == m_Textures.end())
        {
            TraceLog(LogLevel::Warn, "TEXTURE", TextFormat("[D3D12] Texture not found for region update (ID: %u)", id));
            return false;
        }
        SD3D12Texture& target = *texture->second;
        if (offsetX + width > target.m_Width || offsetY + height > target.m_Height)
        {
            TraceLog(LogLevel::Warn, "TEXTURE",
                     TextFormat("[D3D12] Region out of bounds: texture %dx%d, region (%d,%d) %dx%d", target.m_Width,
                                target.m_Height, offsetX, offsetY, width, height));
            return false;
        }

        const uint32_t rowPitch = static_cast<uint32_t>(
            d3d12::AlignUp(static_cast<uint64_t>(width) * 4u, D3D12_TEXTURE_DATA_PITCH_ALIGNMENT));
        ID3D12GraphicsCommandList* pList = m_pContext->BeginUpload();
        SD3D12UploadSlice slice{};
        if (!pList ||
            !m_pContext->AllocateUpload(static_cast<uint64_t>(rowPitch) * static_cast<uint64_t>(height),
                                        D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT, slice))
        {
            return false;
        }

        const size_t sourcePitch = static_cast<size_t>(width) * 4u;
        for (int row = 0; row < height; ++row)
        {
            std::memcpy(slice.m_pCpu + static_cast<size_t>(row) * rowPitch,
                        pPixels + static_cast<size_t>(row) * sourcePitch, sourcePitch);
        }

        m_pContext->TransitionResource(target.m_Color, D3D12_RESOURCE_STATE_COPY_DEST);
        D3D12_TEXTURE_COPY_LOCATION destination{};
        destination.pResource = target.m_Color.m_Resource.Get();
        destination.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        destination.SubresourceIndex = 0;
        D3D12_TEXTURE_COPY_LOCATION source{};
        source.pResource = slice.m_pResource;
        source.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        source.PlacedFootprint.Offset = slice.m_Offset;
        source.PlacedFootprint.Footprint.Format = D3D12_COLOR_FORMAT;
        source.PlacedFootprint.Footprint.Width = static_cast<UINT>(width);
        source.PlacedFootprint.Footprint.Height = static_cast<UINT>(height);
        source.PlacedFootprint.Footprint.Depth = 1;
        source.PlacedFootprint.Footprint.RowPitch = rowPitch;
        pList->CopyTextureRegion(&destination, static_cast<UINT>(offsetX), static_cast<UINT>(offsetY), 0, &source,
                                 nullptr);
        m_pContext->TransitionResource(target.m_Color, SHADER_RESOURCE_STATE);
        m_pContext->EndUpload();
        return true;
    }
} // qci
#endif
