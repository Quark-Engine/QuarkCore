#include "QuarkD3D12Pipeline.hpp"

#if defined(_WIN32)
#include <cstring>
#include <utility>

namespace qci
{
    namespace
    {
        constexpr uint32_t SAMPLER_FILTER_COUNT = 2;
        constexpr uint32_t SAMPLER_WRAP_COUNT = 4;

        constexpr char TEXTURED_VERTEX_SOURCE[] = R"(
            struct VSInput {
                float2 position : POSITION;
                float2 texCoord : TEXCOORD0;
                float4 color : COLOR;
            };

            struct VSOutput {
                float4 position : SV_POSITION;
                float2 texCoord : TEXCOORD0;
                float4 color : COLOR;
            };

            VSOutput main(VSInput input) {
                VSOutput output;
                output.position = float4(input.position, 0.0, 1.0);
                output.texCoord = input.texCoord;
                output.color = input.color;
                return output;
            }
        )";

        constexpr char TEXTURED_PIXEL_SOURCE[] = R"(
            Texture2D textureMap : register(t0);
            SamplerState textureSampler : register(s0);

            cbuffer SoftClip : register(b2) {
                float4 softClipRect;
                float4 softClipParams;
            };

            struct PSInput {
                float4 position : SV_POSITION;
                float2 texCoord : TEXCOORD0;
                float4 color : COLOR;
            };

            float4 main(PSInput input) : SV_TARGET {
                float4 color = textureMap.Sample(textureSampler, input.texCoord) * input.color;
                if (softClipParams.z > 0.5) {
                    float2 inside = min(input.position.xy - softClipRect.xy, softClipRect.zw - input.position.xy);
                    float fadeX = softClipParams.x > 0.0 ? saturate(inside.x / softClipParams.x) : step(0.0, inside.x);
                    float fadeY = softClipParams.y > 0.0 ? saturate(inside.y / softClipParams.y) : step(0.0, inside.y);
                    color.a *= fadeX * fadeY;
                }
                clip(color.a - 0.001);
                return color;
            }
        )";

        constexpr char TEXTURED_VERTEX_SOURCE_3D[] = R"(
            struct VSInput {
                float4 position : POSITION;
                float2 texCoord : TEXCOORD0;
                float4 color : COLOR;
                float4 worldPosition : WORLD_POSITION;
                float4 normal : NORMAL;
                float4 tangent : TANGENT;
            };

            struct VSOutput {
                float4 position : SV_POSITION;
                float2 texCoord : TEXCOORD0;
                float4 color : COLOR;
                float4 worldPosition : WORLD_POSITION;
                float4 normal : NORMAL;
                float4 tangent : TANGENT;
            };

            VSOutput main(VSInput input) {
                VSOutput output;
                output.position = input.position;
                output.texCoord = input.texCoord;
                output.color = input.color;
                output.worldPosition = input.worldPosition;
                output.normal = input.normal;
                output.tangent = input.tangent;
                return output;
            }
        )";

        constexpr char TEXTURED_PIXEL_SOURCE_3D[] = R"(
            Texture2D textureMap : register(t0);
            SamplerState textureSampler : register(s0);
            Texture2D normalMap : register(t6);
            SamplerState normalSampler : register(s6);

            cbuffer LightData : register(b1) {
                float4 uAmbientColor;
                float4 uViewPosition;
                float4 uLightPositions[4];
                float4 uLightColors[4];
                float4 uLightParams[4];
            };

            struct PSInput {
                float4 position : SV_POSITION;
                float2 texCoord : TEXCOORD0;
                float4 color : COLOR;
                float4 worldPosition : WORLD_POSITION;
                float4 normal : NORMAL;
                float4 tangent : TANGENT;
            };

            float3 PerturbNormal(float3 geometricNormal, float4 tangent, float2 texCoord) {
                float3 mapNormal = (normalMap.Sample(normalSampler, texCoord).xyz * 2.0) - 1.0;
                float3 t = normalize(tangent.xyz);
                float3 n = normalize(geometricNormal);
                float3 b = normalize(cross(n, t));
                float3 worldNormal = normalize(t * mapNormal.x + b * mapNormal.y + n * mapNormal.z);
                if (dot(worldNormal, n) < 0.0) return n;
                return worldNormal;
            }

            float3 ApplyLights(float3 worldPos, float3 normal, float3 baseColor) {
                float3 result = baseColor * uAmbientColor.rgb;
                float3 n = normalize(normal);
                int enabled = 0;
                for (int i = 0; i < 4; ++i) {
                    if (uLightParams[i].y < 0.5) { continue; }
                    enabled = 1;
                    float dist = length(uLightPositions[i].xyz - worldPos);
                    if (dist < 0.0001) { dist = 0.0001; }
                    float3 toLight = (uLightPositions[i].xyz - worldPos) / dist;
                    if (uLightParams[i].z < 0.5) {
                        toLight = -normalize(uLightPositions[i].xyz);
                    }
                    float diff = saturate(dot(n, toLight));
                    float attenuation = 1.0 / (1.0 + uLightParams[i].x * dist * dist);
                    result += baseColor * uLightColors[i].rgb * diff * attenuation;
                }
                if (enabled == 0) { return baseColor; }
                return saturate(result);
            }

            float4 main(PSInput input) : SV_TARGET {
                float4 texel = textureMap.Sample(textureSampler, input.texCoord);
                float3 baseColor = texel.rgb * input.color.rgb;
                float3 shadingNormal = input.normal.xyz;
                if (input.normal.w > 0.5 && input.tangent.w > 0.5) {
                    shadingNormal = PerturbNormal(input.normal.xyz, input.tangent, input.texCoord);
                }
                float3 lit = baseColor;
                if (input.normal.w > 0.5) {
                    lit = ApplyLights(input.worldPosition.xyz, shadingNormal, baseColor);
                }
                if (input.tangent.w < 0.0) {
                    float2 lightCoord = input.normal.xy / input.normal.z * float2(0.5, -0.5) + 0.5;
                    lit *= normalMap.Sample(normalSampler, lightCoord).rgb * -input.tangent.w;
                }
                if (input.normal.w < -0.5) {
                    float amount = max(input.worldPosition.x, 0.0) * input.worldPosition.y;
                    float mode = input.worldPosition.w;
                    float visibility = mode < 1.5
                        ? saturate(input.worldPosition.z - amount)
                        : exp(mode < 2.5 ? -amount : -amount * amount);
                    lit = lerp(input.tangent.rgb, lit, visibility);
                }
                return float4(lit, texel.a * input.color.a);
            }
        )";

        constexpr char VERTEX_SOURCE_3D[] = R"(
            struct VSInput {
                float4 position : POSITION;
                float4 color : COLOR;
                float4 worldPosition : WORLD_POSITION;
                float4 normal : NORMAL;
            };

            struct VSOutput {
                float4 position : SV_POSITION;
                float4 color : COLOR;
                float4 worldPosition : WORLD_POSITION;
                float4 normal : NORMAL;
            };

            VSOutput main(VSInput input) {
                VSOutput output;
                output.position = input.position;
                output.color = input.color;
                output.worldPosition = input.worldPosition;
                output.normal = input.normal;
                return output;
            }
        )";

        constexpr char PIXEL_SOURCE_3D[] = R"(
            cbuffer LightData : register(b1) {
                float4 uAmbientColor;
                float4 uViewPosition;
                float4 uLightPositions[4];
                float4 uLightColors[4];
                float4 uLightParams[4];
            };

            struct PSInput {
                float4 position : SV_POSITION;
                float4 color : COLOR;
                float4 worldPosition : WORLD_POSITION;
                float4 normal : NORMAL;
            };

            float3 ApplyLights(float3 worldPos, float3 normal, float3 baseColor) {
                float3 result = baseColor * uAmbientColor.rgb;
                float3 n = normalize(normal);
                int enabled = 0;
                for (int i = 0; i < 4; ++i) {
                    if (uLightParams[i].y < 0.5) { continue; }
                    enabled = 1;
                    float dist = length(uLightPositions[i].xyz - worldPos);
                    if (dist < 0.0001) { dist = 0.0001; }
                    float3 toLight = (uLightPositions[i].xyz - worldPos) / dist;
                    if (uLightParams[i].z < 0.5) {
                        toLight = -normalize(uLightPositions[i].xyz);
                    }
                    float diff = saturate(dot(n, toLight));
                    float attenuation = 1.0 / (1.0 + uLightParams[i].x * dist * dist);
                    result += baseColor * uLightColors[i].rgb * diff * attenuation;
                }
                if (enabled == 0) { return baseColor; }
                return saturate(result);
            }

            float4 main(PSInput input) : SV_TARGET {
                float3 baseColor = input.color.rgb;
                float3 lit = baseColor;
                if (input.normal.w > 0.5) {
                    lit = ApplyLights(input.worldPosition.xyz, input.normal.xyz, baseColor);
                }
                return float4(lit, input.color.a);
            }
        )";

        uint32_t WrapIndex(int wrap)
        {
            switch (wrap)
            {
                case TEXTURE_WRAP_CLAMP:
                    return 1;
                case TEXTURE_WRAP_MIRROR_REPEAT:
                    return 2;
                case TEXTURE_WRAP_MIRROR_CLAMP:
                    return 3;
                default:
                    return 0;
            }
        }

        D3D12_TEXTURE_ADDRESS_MODE AddressMode(uint32_t wrapIndex)
        {
            switch (wrapIndex)
            {
                case 1:
                    return D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
                case 2:
                    return D3D12_TEXTURE_ADDRESS_MODE_MIRROR;
                case 3:
                    return D3D12_TEXTURE_ADDRESS_MODE_MIRROR_ONCE;
                default:
                    return D3D12_TEXTURE_ADDRESS_MODE_WRAP;
            }
        }

        D3D12_RENDER_TARGET_BLEND_DESC BlendTarget(EBlendKind kind, bool colorWrite)
        {
            D3D12_RENDER_TARGET_BLEND_DESC desc{};
            desc.BlendEnable = TRUE;
            desc.LogicOp = D3D12_LOGIC_OP_NOOP;
            desc.RenderTargetWriteMask = colorWrite ? D3D12_COLOR_WRITE_ENABLE_ALL : 0;
            switch (kind)
            {
                case EBlendKind::ADDITIVE:
                    desc.SrcBlend = D3D12_BLEND_SRC_ALPHA;
                    desc.DestBlend = D3D12_BLEND_ONE;
                    desc.BlendOp = D3D12_BLEND_OP_ADD;
                    desc.SrcBlendAlpha = D3D12_BLEND_ONE;
                    desc.DestBlendAlpha = D3D12_BLEND_ONE;
                    desc.BlendOpAlpha = D3D12_BLEND_OP_ADD;
                    break;
                case EBlendKind::MULTIPLIED:
                    desc.SrcBlend = D3D12_BLEND_DEST_COLOR;
                    desc.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
                    desc.BlendOp = D3D12_BLEND_OP_ADD;
                    desc.SrcBlendAlpha = D3D12_BLEND_ONE;
                    desc.DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
                    desc.BlendOpAlpha = D3D12_BLEND_OP_ADD;
                    break;
                case EBlendKind::SUBTRACT:
                    desc.SrcBlend = D3D12_BLEND_SRC_ALPHA;
                    desc.DestBlend = D3D12_BLEND_ONE;
                    desc.BlendOp = D3D12_BLEND_OP_REV_SUBTRACT;
                    desc.SrcBlendAlpha = D3D12_BLEND_ONE;
                    desc.DestBlendAlpha = D3D12_BLEND_ONE;
                    desc.BlendOpAlpha = D3D12_BLEND_OP_REV_SUBTRACT;
                    break;
                case EBlendKind::ALPHA:
                default:
                    desc.SrcBlend = D3D12_BLEND_SRC_ALPHA;
                    desc.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
                    desc.BlendOp = D3D12_BLEND_OP_ADD;
                    desc.SrcBlendAlpha = D3D12_BLEND_ONE;
                    desc.DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
                    desc.BlendOpAlpha = D3D12_BLEND_OP_ADD;
                    break;
            }
            return desc;
        }
    } // anonymous

    uint64_t SD3D12PipelineKey::Pack() const
    {
        uint64_t key = m_ProgramId;
        key = (key << 2) | static_cast<uint64_t>(m_Topology == D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE ? 1u : 0u);
        key = (key << 3) | static_cast<uint64_t>(m_Blend);
        key = (key << 1) | (m_ColorWrite ? 1u : 0u);
        key = (key << 1) | (m_Cull ? 1u : 0u);
        key = (key << 2) | static_cast<uint64_t>(m_Depth);
        key = (key << 8) | m_StencilRead;
        key = (key << 8) | m_StencilWrite;
        key = (key << 1) | (m_HasDepthTarget ? 1u : 0u);
        key = (key << 4) | (m_Samples & 0x0Fu);
        return key;
    }

    void CD3D12Pipeline::Initialize(CD3D12Device& device, const CD3D12ShaderCompiler& compiler)
    {
        TraceLog(LogLevel::Info, "D3D12", "Creating built-in D3D12 pipeline...");

        m_pDevice = &device;
        CreateRootSignature();
        CreateSamplers();

        m_Batch2DProgram = CompileBuiltin(compiler, TEXTURED_VERTEX_SOURCE, TEXTURED_PIXEL_SOURCE,
                                          { { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0 },
                                            { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 8 },
                                            { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 16 } });
        m_Textured3DProgram = CompileBuiltin(compiler, TEXTURED_VERTEX_SOURCE_3D, TEXTURED_PIXEL_SOURCE_3D,
                                             { { "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0 },
                                               { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 16 },
                                               { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 24 },
                                               { "WORLD_POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 40 },
                                               { "NORMAL", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 56 },
                                               { "TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 72 } });
        m_Untextured3DProgram = CompileBuiltin(compiler, VERTEX_SOURCE_3D, PIXEL_SOURCE_3D,
                                               { { "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0 },
                                                 { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 16 },
                                                 { "WORLD_POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 32 },
                                                 { "NORMAL", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 48 } });

        TraceLog(LogLevel::Info, "D3D12", "Built-in pipeline created (Root Signature, Samplers, VS, PS).");
    }

    void CD3D12Pipeline::CreateRootSignature()
    {
        D3D12_DESCRIPTOR_RANGE srvRange{};
        srvRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
        srvRange.NumDescriptors = D3D12_SRV_TABLE_SIZE;
        srvRange.BaseShaderRegister = 0;
        srvRange.OffsetInDescriptorsFromTableStart = 0;

        D3D12_DESCRIPTOR_RANGE samplerRange{};
        samplerRange.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
        samplerRange.NumDescriptors = D3D12_SAMPLER_TABLE_SIZE;
        samplerRange.BaseShaderRegister = 0;
        samplerRange.OffsetInDescriptorsFromTableStart = 0;

        D3D12_ROOT_PARAMETER aParameters[5]{};
        for (UINT i = 0; i < 3; ++i)
        {
            aParameters[i].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
            aParameters[i].Descriptor.ShaderRegister = i;
            aParameters[i].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        }
        aParameters[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        aParameters[3].DescriptorTable.NumDescriptorRanges = 1;
        aParameters[3].DescriptorTable.pDescriptorRanges = &srvRange;
        aParameters[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        aParameters[4].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        aParameters[4].DescriptorTable.NumDescriptorRanges = 1;
        aParameters[4].DescriptorTable.pDescriptorRanges = &samplerRange;
        aParameters[4].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

        D3D12_ROOT_SIGNATURE_DESC desc{};
        desc.NumParameters = 5;
        desc.pParameters = aParameters;
        desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

        Microsoft::WRL::ComPtr<ID3DBlob> blob;
        Microsoft::WRL::ComPtr<ID3DBlob> error;
        const HRESULT result = m_pDevice->SerializeRootSignature(desc, &blob, &error);
        if (FAILED(result) && error)
        {
            TraceLog(LogLevel::Error, "D3D12", static_cast<const char*>(error->GetBufferPointer()));
        }
        d3d12::ThrowIfFailed(result, "D3D12SerializeRootSignature");
        d3d12::ThrowIfFailed(m_pDevice->Get()->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(),
                                                                   IID_PPV_ARGS(&m_RootSignature)),
                             "ID3D12Device::CreateRootSignature");
    }

    void CD3D12Pipeline::CreateSamplers()
    {
        ID3D12Device* pDevice = m_pDevice->Get();
        D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
        heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
        heapDesc.NumDescriptors = SAMPLER_FILTER_COUNT * SAMPLER_WRAP_COUNT * D3D12_SAMPLER_TABLE_SIZE;
        heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        d3d12::ThrowIfFailed(pDevice->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_SamplerHeap)),
                             "ID3D12Device::CreateDescriptorHeap samplers");
        m_SamplerIncrement = pDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);

        const D3D12_CPU_DESCRIPTOR_HANDLE base = m_SamplerHeap->GetCPUDescriptorHandleForHeapStart();
        for (uint32_t filter = 0; filter < SAMPLER_FILTER_COUNT; ++filter)
        {
            for (uint32_t wrap = 0; wrap < SAMPLER_WRAP_COUNT; ++wrap)
            {
                D3D12_SAMPLER_DESC desc{};
                desc.Filter = filter == 1 ? D3D12_FILTER_MIN_MAG_MIP_POINT : D3D12_FILTER_MIN_MAG_MIP_LINEAR;
                desc.AddressU = AddressMode(wrap);
                desc.AddressV = AddressMode(wrap);
                desc.AddressW = AddressMode(wrap);
                desc.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
                desc.MinLOD = 0.0f;
                desc.MaxLOD = D3D12_FLOAT32_MAX;
                desc.MaxAnisotropy = 1;
                const uint32_t tableIndex = (filter * SAMPLER_WRAP_COUNT + wrap) * D3D12_SAMPLER_TABLE_SIZE;
                for (uint32_t slot = 0; slot < D3D12_SAMPLER_TABLE_SIZE; ++slot)
                {
                    pDevice->CreateSampler(&desc, d3d12::Offset(base, tableIndex + slot, m_SamplerIncrement));
                }
            }
        }
    }

    D3D12_GPU_DESCRIPTOR_HANDLE CD3D12Pipeline::SamplerTable(const SD3D12Texture* pTexture) const
    {
        const int mode = pTexture && pTexture->m_FilterOverride >= 0 ? pTexture->m_FilterOverride
                                                                     : static_cast<int>(m_TextureFilterMode);
        const uint32_t filter = mode == TEXTURE_FILTER_POINT ? 1u : 0u;
        const uint32_t tableIndex =
            (filter * SAMPLER_WRAP_COUNT + WrapIndex(m_TextureWrapMode)) * D3D12_SAMPLER_TABLE_SIZE;
        return d3d12::Offset(m_SamplerHeap->GetGPUDescriptorHandleForHeapStart(), tableIndex, m_SamplerIncrement);
    }

    std::shared_ptr<SD3D12ShaderProgram> CD3D12Pipeline::CompileBuiltin(const CD3D12ShaderCompiler& compiler,
                                                                        const char* pVertexSource,
                                                                        const char* pPixelSource,
                                                                        std::vector<SD3D12InputElement> vElements)
    {
        return CreateProgram(compiler.Compile(pVertexSource, "main", "vs_5_0"),
                             compiler.Compile(pPixelSource, "main", "ps_5_0"), std::move(vElements));
    }

    std::shared_ptr<SD3D12ShaderProgram> CD3D12Pipeline::CreateProgram(Microsoft::WRL::ComPtr<ID3DBlob> vertexShader,
                                                                       Microsoft::WRL::ComPtr<ID3DBlob> pixelShader,
                                                                       std::vector<SD3D12InputElement> vElements)
    {
        auto program = std::make_shared<SD3D12ShaderProgram>();
        program->m_Id = m_NextProgramId++;
        program->m_VertexShader = std::move(vertexShader);
        program->m_PixelShader = std::move(pixelShader);
        program->m_vInputElements = std::move(vElements);
        program->m_vInputLayout.reserve(program->m_vInputElements.size());
        for (const SD3D12InputElement& element : program->m_vInputElements)
        {
            D3D12_INPUT_ELEMENT_DESC desc{};
            desc.SemanticName = element.m_SemanticName.c_str();
            desc.SemanticIndex = element.m_SemanticIndex;
            desc.Format = element.m_Format;
            desc.InputSlot = 0;
            desc.AlignedByteOffset = element.m_Offset;
            desc.InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
            program->m_vInputLayout.push_back(desc);
        }
        return program;
    }

    ID3D12PipelineState* CD3D12Pipeline::GetPipelineState(const SD3D12ShaderProgram& program,
                                                          const SD3D12PipelineKey& key)
    {
        SD3D12PipelineKey resolvedKey = key;
        resolvedKey.m_ProgramId = program.m_Id;
        if (!resolvedKey.m_HasDepthTarget)
        {
            resolvedKey.m_Depth = EDepthMode::DISABLED;
        }
        if (resolvedKey.m_Depth != EDepthMode::STENCIL)
        {
            resolvedKey.m_StencilRead = 0;
            resolvedKey.m_StencilWrite = 0;
        }

        const uint64_t packed = resolvedKey.Pack();
        const auto existing = m_PipelineStates.find(packed);
        if (existing != m_PipelineStates.end())
        {
            return existing->second.Get();
        }

        D3D12_GRAPHICS_PIPELINE_STATE_DESC desc{};
        desc.pRootSignature = m_RootSignature.Get();
        desc.VS = { program.m_VertexShader->GetBufferPointer(), program.m_VertexShader->GetBufferSize() };
        desc.PS = { program.m_PixelShader->GetBufferPointer(), program.m_PixelShader->GetBufferSize() };
        desc.BlendState.RenderTarget[0] = BlendTarget(resolvedKey.m_Blend, resolvedKey.m_ColorWrite);
        desc.SampleMask = UINT_MAX;
        desc.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
        desc.RasterizerState.CullMode = resolvedKey.m_Cull ? D3D12_CULL_MODE_BACK : D3D12_CULL_MODE_NONE;
        desc.RasterizerState.FrontCounterClockwise = resolvedKey.m_Cull ? TRUE : FALSE;
        desc.RasterizerState.DepthClipEnable = TRUE;
        desc.RasterizerState.ConservativeRaster = D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF;

        D3D12_DEPTH_STENCIL_DESC& depth = desc.DepthStencilState;
        switch (resolvedKey.m_Depth)
        {
            case EDepthMode::TEST_WRITE:
                depth.DepthEnable = TRUE;
                depth.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
                depth.DepthFunc = D3D12_COMPARISON_FUNC_LESS;
                break;
            case EDepthMode::TEST_ONLY:
                depth.DepthEnable = TRUE;
                depth.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
                depth.DepthFunc = D3D12_COMPARISON_FUNC_LESS;
                break;
            case EDepthMode::STENCIL:
                depth.DepthEnable = FALSE;
                depth.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
                depth.DepthFunc = D3D12_COMPARISON_FUNC_ALWAYS;
                depth.StencilEnable = TRUE;
                depth.StencilReadMask = resolvedKey.m_StencilRead;
                depth.StencilWriteMask = resolvedKey.m_StencilWrite;
                depth.FrontFace.StencilFailOp = D3D12_STENCIL_OP_KEEP;
                depth.FrontFace.StencilDepthFailOp = D3D12_STENCIL_OP_KEEP;
                depth.FrontFace.StencilPassOp = D3D12_STENCIL_OP_REPLACE;
                depth.FrontFace.StencilFunc = D3D12_COMPARISON_FUNC_EQUAL;
                depth.BackFace = depth.FrontFace;
                break;
            case EDepthMode::DISABLED:
            default:
                depth.DepthEnable = FALSE;
                depth.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
                depth.DepthFunc = D3D12_COMPARISON_FUNC_ALWAYS;
                break;
        }

        desc.InputLayout = { program.m_vInputLayout.data(), static_cast<UINT>(program.m_vInputLayout.size()) };
        desc.PrimitiveTopologyType = resolvedKey.m_Topology;
        desc.NumRenderTargets = 1;
        desc.RTVFormats[0] = D3D12_COLOR_FORMAT;
        desc.DSVFormat = resolvedKey.m_HasDepthTarget ? D3D12_DEPTH_FORMAT : DXGI_FORMAT_UNKNOWN;
        desc.SampleDesc.Count = resolvedKey.m_Samples > 0 ? resolvedKey.m_Samples : 1u;

        Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState;
        const HRESULT result = m_pDevice->Get()->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&pipelineState));
        if (FAILED(result))
        {
            TraceLog(LogLevel::Error, "D3D12",
                     TextFormat("CreateGraphicsPipelineState failed (HRESULT 0x%08X, Program: %u)",
                                static_cast<unsigned>(result), program.m_Id));
            return nullptr;
        }
        ID3D12PipelineState* pResult = pipelineState.Get();
        m_PipelineStates.emplace(packed, std::move(pipelineState));
        return pResult;
    }

    void CD3D12Pipeline::ReleaseProgramPipelines(uint32_t programId,
                                                 std::vector<Microsoft::WRL::ComPtr<ID3D12PipelineState>>& vRetired)
    {
        for (auto it = m_PipelineStates.begin(); it != m_PipelineStates.end();)
        {
            if ((it->first >> 30) == programId)
            {
                vRetired.push_back(std::move(it->second));
                it = m_PipelineStates.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }

    void CD3D12Pipeline::SetStencilState(int reference, int compareMask, int writeMask, bool colorWrite)
    {
        m_StencilEnabled = true;
        m_StencilReference = reference;
        m_StencilCompareMask = compareMask;
        m_StencilWriteMask = writeMask;
        m_StencilColorWrite = colorWrite;
    }

    void CD3D12Pipeline::ClearStencilState()
    {
        m_StencilEnabled = false;
        m_StencilReference = 0;
        m_StencilCompareMask = 0;
        m_StencilWriteMask = 0;
        m_StencilColorWrite = true;
    }

    void CD3D12Pipeline::SetSoftClip(const Rectangle& rect, float softnessX, float softnessY, bool enabled)
    {
        const float aData[8] = { rect.x,    rect.y,    rect.x + rect.width,   rect.y + rect.height,
                                 softnessX, softnessY, enabled ? 1.0f : 0.0f, 0.0f };
        std::memcpy(m_aSoftClip, aData, sizeof(aData));
        ++m_SoftClipVersion;
    }

    void CD3D12Pipeline::UpdateLights(const SD3D12LightConstantData& lights)
    {
        m_Lights = lights;
        ++m_LightsVersion;
    }

    void CD3D12Pipeline::SetTextureFilterMode(TextureFilter mode)
    {
        if (mode == m_TextureFilterMode)
        {
            return;
        }
        m_TextureFilterMode = mode;
        TraceLog(LogLevel::Info, "D3D12",
                 TextFormat("Texture filter mode set to %s.",
                            mode == TEXTURE_FILTER_POINT ? "Nearest (point)" : "Bilinear"));
    }

    void CD3D12Pipeline::SetTextureWrapMode(int wrap)
    {
        m_TextureWrapMode = wrap;
    }

    void CD3D12Pipeline::Shutdown()
    {
        TraceLog(LogLevel::Trace, "D3D12", "Releasing built-in pipeline state...");

        m_PipelineStates.clear();
        m_Batch2DProgram.reset();
        m_Untextured3DProgram.reset();
        m_Textured3DProgram.reset();
        m_SamplerHeap.Reset();
        m_RootSignature.Reset();
        ClearStencilState();
        m_BackfaceCullingEnabled = false;
        m_ScissorEnabled = false;
        m_TextureFilterMode = TEXTURE_FILTER_BILINEAR;
        m_TextureWrapMode = TEXTURE_WRAP_REPEAT;
        m_pDevice = nullptr;

        TraceLog(LogLevel::Trace, "D3D12", "Built-in pipeline state released.");
    }
} // qci
#endif
