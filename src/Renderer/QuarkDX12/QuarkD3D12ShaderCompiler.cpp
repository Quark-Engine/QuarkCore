#include "QuarkD3D12ShaderCompiler.hpp"

#if defined(_WIN32)
#include "../QuarkShaderDiskCache.hpp"

#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

namespace qci
{
    Microsoft::WRL::ComPtr<ID3DBlob> CD3D12ShaderCompiler::Compile(const char* pSource, const char* pEntryPoint,
                                                                   const char* pProfile) const
    {
        const std::string cacheKey = std::string("d3d12\nQC_D3D12=1\n") + std::to_string(D3D_COMPILER_VERSION) + "\n" +
            pProfile + "\n" + pEntryPoint + "\n" + pSource;
        if (const std::optional<std::vector<std::uint8_t>> cached = CShaderDiskCache::Load(cacheKey))
        {
            Microsoft::WRL::ComPtr<ID3DBlob> cachedBytecode;
            if (SUCCEEDED(D3DCreateBlob(cached->size(), &cachedBytecode)))
            {
                std::memcpy(cachedBytecode->GetBufferPointer(), cached->data(), cached->size());
                TraceLog(LogLevel::Trace, "SHADER",
                         TextFormat("[D3D12] Loaded HLSL shader from cache (Profile: %s, Bytecode: %zu bytes)",
                                    pProfile, cached->size()));
                return cachedBytecode;
            }
        }

        TraceLog(LogLevel::Trace, "SHADER",
                 TextFormat("[D3D12] Compiling HLSL shader (Entry: %s, Profile: %s, Source: %zu bytes)", pEntryPoint,
                            pProfile, std::strlen(pSource)));

        Microsoft::WRL::ComPtr<ID3DBlob> bytecode;
        Microsoft::WRL::ComPtr<ID3DBlob> errors;
        const D3D_SHADER_MACRO aDefines[] = { { "QC_D3D12", "1" }, { nullptr, nullptr } };
        const HRESULT result = D3DCompile(pSource, std::strlen(pSource), nullptr, aDefines, nullptr, pEntryPoint,
                                          pProfile, 0, 0, &bytecode, &errors);
        if (FAILED(result) && errors)
        {
            TraceLog(LogLevel::Error, "SHADER", static_cast<const char*>(errors->GetBufferPointer()));
        }
        d3d12::ThrowIfFailed(result, "D3DCompile");
        CShaderDiskCache::Store(cacheKey, bytecode->GetBufferPointer(), bytecode->GetBufferSize());

        TraceLog(LogLevel::Info, "SHADER",
                 TextFormat("[D3D12] HLSL shader compiled successfully (Profile: %s, Bytecode: %zu bytes)", pProfile,
                            bytecode->GetBufferSize()));
        return bytecode;
    }
} // qci
#endif
