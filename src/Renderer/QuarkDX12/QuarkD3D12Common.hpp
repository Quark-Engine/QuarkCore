#ifndef __QUARK_D3D12_COMMON__
#define __QUARK_D3D12_COMMON__

#if defined(_WIN32)
#include "QuarkCore/QuarkCore.hpp"
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace qci
{
    struct SD3D12TrackedResource
    {
        Microsoft::WRL::ComPtr<ID3D12Resource> m_Resource;
        D3D12_RESOURCE_STATES m_State = D3D12_RESOURCE_STATE_COMMON;
    };

    struct SD3D12UploadSlice
    {
        ID3D12Resource* m_pResource = nullptr;
        uint8_t* m_pCpu = nullptr;
        D3D12_GPU_VIRTUAL_ADDRESS m_Gpu = 0;
        uint64_t m_Offset = 0;
    };

    static constexpr uint32_t D3D12_INVALID_DESCRIPTOR = 0xFFFFFFFFu;
    static constexpr uint32_t D3D12_FRAMES_IN_FLIGHT = 3;
    static constexpr uint32_t D3D12_SRV_TABLE_SIZE = 11;
    static constexpr uint32_t D3D12_SAMPLER_TABLE_SIZE = 8;
    static constexpr DXGI_FORMAT D3D12_COLOR_FORMAT = DXGI_FORMAT_R8G8B8A8_UNORM;
    static constexpr DXGI_FORMAT D3D12_DEPTH_FORMAT = DXGI_FORMAT_D24_UNORM_S8_UINT;
} // qci

namespace qci::d3d12
{
    inline void ThrowIfFailed(HRESULT result, const char* pOperation)
    {
        if (FAILED(result))
        {
            std::ostringstream message;
            message << pOperation << " failed (HRESULT 0x" << std::uppercase << std::hex
                    << static_cast<unsigned long>(result) << ")";
            TraceLog(LogLevel::Error, "D3D12", message.str().c_str());
            throw std::runtime_error(message.str());
        }
    }

    inline D3D12_RESOURCE_DESC BufferDesc(uint64_t bytes)
    {
        D3D12_RESOURCE_DESC desc{};
        desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        desc.Width = bytes;
        desc.Height = 1;
        desc.DepthOrArraySize = 1;
        desc.MipLevels = 1;
        desc.Format = DXGI_FORMAT_UNKNOWN;
        desc.SampleDesc.Count = 1;
        desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        return desc;
    }

    inline D3D12_RESOURCE_DESC Texture2DDesc(DXGI_FORMAT format, uint32_t width, uint32_t height, uint16_t arraySize,
                                             uint16_t mipLevels, uint32_t samples, D3D12_RESOURCE_FLAGS flags)
    {
        D3D12_RESOURCE_DESC desc{};
        desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        desc.Width = width;
        desc.Height = height;
        desc.DepthOrArraySize = arraySize;
        desc.MipLevels = mipLevels;
        desc.Format = format;
        desc.SampleDesc.Count = samples;
        desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
        desc.Flags = flags;
        return desc;
    }

    inline D3D12_HEAP_PROPERTIES HeapProperties(D3D12_HEAP_TYPE type)
    {
        D3D12_HEAP_PROPERTIES properties{};
        properties.Type = type;
        properties.CreationNodeMask = 1;
        properties.VisibleNodeMask = 1;
        return properties;
    }

    inline D3D12_CPU_DESCRIPTOR_HANDLE Offset(D3D12_CPU_DESCRIPTOR_HANDLE handle, uint32_t index, uint32_t increment)
    {
        handle.ptr += static_cast<SIZE_T>(index) * increment;
        return handle;
    }

    inline D3D12_GPU_DESCRIPTOR_HANDLE Offset(D3D12_GPU_DESCRIPTOR_HANDLE handle, uint32_t index, uint32_t increment)
    {
        handle.ptr += static_cast<UINT64>(index) * increment;
        return handle;
    }

    inline uint64_t AlignUp(uint64_t value, uint64_t alignment)
    {
        return (value + alignment - 1u) / alignment * alignment;
    }
} // qci::d3d12
#endif
#endif // __QUARK_D3D12_COMMON__
