#ifndef __QUARK_D3D12_PIPELINE__
#define __QUARK_D3D12_PIPELINE__

#if defined(_WIN32)
#include "QuarkD3D12Common.hpp"
#include "QuarkD3D12Device.hpp"
#include "QuarkD3D12Resources.hpp"
#include "QuarkD3D12ShaderCompiler.hpp"
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace qci
{
    struct SD3D12InputElement
    {
        std::string m_SemanticName;
        UINT m_SemanticIndex = 0;
        DXGI_FORMAT m_Format = DXGI_FORMAT_UNKNOWN;
        UINT m_Offset = 0;
    };

    struct SD3D12ShaderProgram
    {
        uint32_t m_Id = 0;
        Microsoft::WRL::ComPtr<ID3DBlob> m_VertexShader;
        Microsoft::WRL::ComPtr<ID3DBlob> m_PixelShader;
        std::vector<SD3D12InputElement> m_vInputElements;
        std::vector<D3D12_INPUT_ELEMENT_DESC> m_vInputLayout;
    };

    struct SD3D12LightConstantData
    {
        float m_aAmbientColor[4];
        float m_aViewPosition[4];
        float m_aLightPositions[4][4];
        float m_aLightColors[4][4];
        float m_aLightParams[4][4];

        void SetAmbient(const float aValues[3])
        {
            m_aAmbientColor[0] = aValues[0];
            m_aAmbientColor[1] = aValues[1];
            m_aAmbientColor[2] = aValues[2];
            m_aAmbientColor[3] = 1.0f;
        }
    };

    enum class EBlendKind : uint8_t
    {
        ALPHA,
        ADDITIVE,
        MULTIPLIED,
        SUBTRACT,
    };

    enum class EDepthMode : uint8_t
    {
        TEST_WRITE,
        DISABLED,
        STENCIL,
        TEST_ONLY,
    };

    struct SD3D12PipelineKey
    {
        uint32_t m_ProgramId = 0;
        D3D12_PRIMITIVE_TOPOLOGY_TYPE m_Topology = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        EBlendKind m_Blend = EBlendKind::ALPHA;
        bool m_ColorWrite = true;
        bool m_Cull = false;
        EDepthMode m_Depth = EDepthMode::DISABLED;
        uint8_t m_StencilRead = 0;
        uint8_t m_StencilWrite = 0;
        bool m_HasDepthTarget = false;
        uint8_t m_Samples = 1;

        uint64_t Pack() const;
    };

    class CD3D12Pipeline
    {
    public:
        void Initialize(CD3D12Device& device, const CD3D12ShaderCompiler& compiler);
        void Shutdown();

        std::shared_ptr<SD3D12ShaderProgram> CreateProgram(Microsoft::WRL::ComPtr<ID3DBlob> vertexShader,
                                                           Microsoft::WRL::ComPtr<ID3DBlob> pixelShader,
                                                           std::vector<SD3D12InputElement> vElements);
        ID3D12PipelineState* GetPipelineState(const SD3D12ShaderProgram& program, const SD3D12PipelineKey& key);
        void ReleaseProgramPipelines(uint32_t programId,
                                     std::vector<Microsoft::WRL::ComPtr<ID3D12PipelineState>>& vRetired);

        ID3D12RootSignature* RootSignature() const
        {
            return m_RootSignature.Get();
        }
        ID3D12DescriptorHeap* SamplerHeap() const
        {
            return m_SamplerHeap.Get();
        }
        D3D12_GPU_DESCRIPTOR_HANDLE SamplerTable(const SD3D12Texture* pTexture) const;
        const SD3D12ShaderProgram& Batch2DProgram() const
        {
            return *m_Batch2DProgram;
        }
        const SD3D12ShaderProgram& Untextured3DProgram() const
        {
            return *m_Untextured3DProgram;
        }
        const SD3D12ShaderProgram& Textured3DProgram() const
        {
            return *m_Textured3DProgram;
        }

        void SetBackfaceCulling(bool enabled)
        {
            m_BackfaceCullingEnabled = enabled;
        }
        bool BackfaceCulling() const
        {
            return m_BackfaceCullingEnabled;
        }
        void SetScissor(bool enabled, const D3D12_RECT& rect)
        {
            m_ScissorEnabled = enabled;
            m_ScissorRect = rect;
        }
        bool ScissorEnabled() const
        {
            return m_ScissorEnabled;
        }
        const D3D12_RECT& ScissorRect() const
        {
            return m_ScissorRect;
        }
        void SetStencilState(int reference, int compareMask, int writeMask, bool colorWrite);
        void ClearStencilState();
        bool StencilEnabled() const
        {
            return m_StencilEnabled;
        }
        int StencilReference() const
        {
            return m_StencilReference;
        }
        int StencilCompareMask() const
        {
            return m_StencilCompareMask;
        }
        int StencilWriteMask() const
        {
            return m_StencilWriteMask;
        }
        bool StencilColorWrite() const
        {
            return m_StencilColorWrite;
        }
        void SetSoftClip(const Rectangle& rect, float softnessX, float softnessY, bool enabled);
        const float* SoftClipData() const
        {
            return m_aSoftClip;
        }
        uint64_t SoftClipVersion() const
        {
            return m_SoftClipVersion;
        }
        void UpdateLights(const SD3D12LightConstantData& lights);
        const SD3D12LightConstantData& Lights() const
        {
            return m_Lights;
        }
        uint64_t LightsVersion() const
        {
            return m_LightsVersion;
        }
        void SetTextureFilterMode(TextureFilter mode);
        void SetTextureWrapMode(int wrap);
        TextureFilter GetTextureFilterMode() const
        {
            return m_TextureFilterMode;
        }
        int GetTextureWrapMode() const
        {
            return m_TextureWrapMode;
        }

    private:
        void CreateRootSignature();
        void CreateSamplers();
        std::shared_ptr<SD3D12ShaderProgram> CompileBuiltin(const CD3D12ShaderCompiler& compiler,
                                                            const char* pVertexSource, const char* pPixelSource,
                                                            std::vector<SD3D12InputElement> vElements);

        CD3D12Device* m_pDevice = nullptr;
        Microsoft::WRL::ComPtr<ID3D12RootSignature> m_RootSignature;
        Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_SamplerHeap;
        uint32_t m_SamplerIncrement = 0;
        std::shared_ptr<SD3D12ShaderProgram> m_Batch2DProgram;
        std::shared_ptr<SD3D12ShaderProgram> m_Untextured3DProgram;
        std::shared_ptr<SD3D12ShaderProgram> m_Textured3DProgram;
        std::unordered_map<uint64_t, Microsoft::WRL::ComPtr<ID3D12PipelineState>> m_PipelineStates;
        uint32_t m_NextProgramId = 1;
        bool m_BackfaceCullingEnabled = false;
        bool m_ScissorEnabled = false;
        D3D12_RECT m_ScissorRect{};
        bool m_StencilEnabled = false;
        int m_StencilReference = 0;
        int m_StencilCompareMask = 0;
        int m_StencilWriteMask = 0;
        bool m_StencilColorWrite = true;
        float m_aSoftClip[8] = {};
        uint64_t m_SoftClipVersion = 1;
        SD3D12LightConstantData m_Lights{};
        uint64_t m_LightsVersion = 1;
        TextureFilter m_TextureFilterMode = TEXTURE_FILTER_BILINEAR;
        int m_TextureWrapMode = TEXTURE_WRAP_REPEAT;
    };
} // qci
#endif
#endif // __QUARK_D3D12_PIPELINE__
