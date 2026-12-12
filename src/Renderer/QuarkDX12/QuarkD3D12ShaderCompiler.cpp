#include "QuarkD3D12ShaderCompiler.hpp"

#if defined(_WIN32)
#include <cstring>

namespace qci
{
    Microsoft::WRL::ComPtr<ID3DBlob> CD3D12ShaderCompiler::Compile(const char* pSource, const char* pEntryPoint,
                                                                   const char* pProfile) const
    {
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

        TraceLog(LogLevel::Info, "SHADER",
                 TextFormat("[D3D12] HLSL shader compiled successfully (Profile: %s, Bytecode: %zu bytes)", pProfile,
                            bytecode->GetBufferSize()));
        return bytecode;
    }
} // qci
#endif
