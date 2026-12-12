#ifndef __QUARK_D3D12_SHADER_COMPILER__
#define __QUARK_D3D12_SHADER_COMPILER__

#if defined(_WIN32)
#include "QuarkD3D12Common.hpp"
#include <d3dcompiler.h>

namespace qci
{
    class CD3D12ShaderCompiler
    {
    public:
        Microsoft::WRL::ComPtr<ID3DBlob> Compile(const char* pSource, const char* pEntryPoint,
                                                 const char* pProfile) const;
    };
} // qci
#endif
#endif // __QUARK_D3D12_SHADER_COMPILER__
