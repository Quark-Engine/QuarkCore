#ifndef __QUARK_VK_PIPELINE__
#define __QUARK_VK_PIPELINE__

#include "QuarkVkCommon.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace qci
{
    struct VkBatchVertex
    {
        float m_X, m_Y;
        float m_U, m_V;
        float m_R, m_G, m_B, m_A;
    };

    struct Vk3DVertex
    {
        float m_X, m_Y, m_Z, m_W;
        float m_U, m_V;
        float m_R, m_G, m_B, m_A;
        float m_Nx, m_Ny, m_Nz, m_Nw;
        float m_Wx, m_Wy, m_Wz, m_Ww;
        float m_Tx, m_Ty, m_Tz, m_Tw;
    };

    struct VkGpuMeshVertex
    {
        float m_X, m_Y, m_Z, m_W;
        float m_U, m_V;
        float m_R, m_G, m_B, m_A;
        float m_Nx, m_Ny, m_Nz, m_Nw;
        float m_Wx, m_Wy, m_Wz, m_Ww;
        float m_Tx, m_Ty, m_Tz, m_Tw;
    };
    static_assert(sizeof(VkGpuMeshVertex) == sizeof(Vk3DVertex),
                  "GPU-resident and frame 3D vertices must share the same pipeline layout.");

    struct SVkFogPushConstants
    {
        float m_aPlane[4]{};
        float m_aParams[3]{};
        uint32_t m_Color = 0;
    };

    struct Vk3DPushConstants
    {
        float m_aLightPositions[4][4];
        float m_aLightColors[4][4];
        float m_aTimeData[4];
        float m_aLightEnabled[4];
        float m_aReserved[4];
        float m_aMaterialReserved[8]{};
        SVkFogPushConstants m_Fog;
    };

    struct VkGpuMeshPushConstants
    {
        float m_aModelViewProjection[16];
        float m_aModel[16];
        float m_aMaterialColor[4];
        uint32_t m_ObjectSpaceTransform = 1;
        uint32_t m_UseInstanceBuffer = 0;
        int32_t m_ToneMapping = 1;
        uint32_t m_Padding = 0;
        float m_aUvParams[4]{};
        float m_aEmissionParams[4]{};
        float m_aPbrParams[4]{};
        SVkFogPushConstants m_Fog;
    };
    static_assert(sizeof(VkGpuMeshPushConstants) == sizeof(Vk3DPushConstants),
                  "GPU mesh push constants must fit the 3D pipeline layout range.");

    constexpr uint32_t VK_FOG_PUSH_OFFSET = 208;
    static_assert(offsetof(Vk3DPushConstants, m_Fog) == VK_FOG_PUSH_OFFSET &&
                      offsetof(VkGpuMeshPushConstants, m_Fog) == VK_FOG_PUSH_OFFSET,
                  "Fog must be at the offset that the 3D shaders read.");

    struct VkPushConstants2D
    {
        float m_ScreenWidth;
        float m_ScreenHeight;
    };

    constexpr uint32_t VK_SOFT_CLIP_PUSH_OFFSET = 16;

    struct VkSoftClipPushConstants
    {
        float m_aRect[4] = {};
        float m_aParams[4] = {};
    };

    constexpr uint32_t VK_SHADER_PARAMS_PUSH_OFFSET = VK_SOFT_CLIP_PUSH_OFFSET + sizeof(VkSoftClipPushConstants);

    struct VkShaderPushConstants
    {
        float m_aValues[16] = {};
    };
    static_assert(VK_SHADER_PARAMS_PUSH_OFFSET + sizeof(VkShaderPushConstants) <= 128,
                  "2D push constants must fit the size every Vulkan device guarantees.");

    class QuarkVkPipeline
    {
    public:
        void Initialize(VkDevice device,
                        VkDescriptorSetLayout textureSetLayout,
                        VkDescriptorSetLayout materialSetLayout);
        void CreatePipelines(VkRenderPass renderPass,
                             VkRenderPass offscreenRenderPass,
                             VkSampleCountFlagBits msaaSamples);
        void DestroyPipelines();
        void Shutdown();

        void SetBackfaceCulling(bool enabled);

        bool BackfaceCulling() const
        {
            return m_BackfaceCullingEnabled;
        }

        void SetBlendMode(int mode);

        int GetBlendMode() const
        {
            return m_BlendMode;
        }

        VkPipelineLayout GetLayout2D() const
        {
            return m_Layout2D;
        }

        VkPipelineLayout GetLayout3D() const
        {
            return m_Layout3D;
        }

        VkPipeline Get2D(int blendMode = BLEND_ALPHA) const
        {
            if ((blendMode == BLEND_ADDITIVE || blendMode == BLEND_ADD_COLORS) &&
                m_Pipeline2DAdditive != VK_NULL_HANDLE)
            {
                return m_Pipeline2DAdditive;
            }
            return m_Pipeline2D;
        }

        VkPipeline Get2DNoColor() const
        {
            return m_Pipeline2DNoColor;
        }

        VkPipeline GetOffscreen2DNoColor() const
        {
            return m_OffscreenPipeline2DNoColor;
        }

        VkPipeline GetOffscreen2D(int blendMode = BLEND_ALPHA) const
        {
            if ((blendMode == BLEND_ADDITIVE || blendMode == BLEND_ADD_COLORS) &&
                m_OffscreenPipeline2DAdditive != VK_NULL_HANDLE)
            {
                return m_OffscreenPipeline2DAdditive;
            }
            return m_OffscreenPipeline2D;
        }

        VkPipeline Get3DTri() const
        {
            return Get3DTri(m_BackfaceCullingEnabled);
        }

        VkPipeline Get3DTri(bool culled) const
        {
            return culled ? m_Pipeline3DTriCulled : m_Pipeline3DTri;
        }

        VkPipeline Get3DLines() const
        {
            return m_Pipeline3DLines;
        }

        VkPipeline GetOffscreen3DTri() const
        {
            return GetOffscreen3DTri(m_BackfaceCullingEnabled);
        }

        VkPipeline GetOffscreen3DTri(bool culled) const
        {
            return culled ? m_OffscreenPipeline3DTriCulled : m_OffscreenPipeline3DTri;
        }

        VkPipeline GetOffscreen3DLines() const
        {
            return m_OffscreenPipeline3DLines;
        }

        VkPipeline GetTransparent3D(int blendMode, bool offscreen) const
        {
            const size_t index = TransparentBlendIndex(blendMode);
            return offscreen ? m_aOffscreenTransparent3D[index] : m_aTransparent3D[index];
        }

        VkPipeline Create2DPipeline(VkRenderPass renderPass,
                                    VkShaderModule vertexModule = VK_NULL_HANDLE,
                                    VkShaderModule fragmentModule = VK_NULL_HANDLE,
                                    int blendMode = BLEND_ALPHA,
                                    bool colorWrite = true);
        VkPipeline Create3DPipeline(VkRenderPass renderPass,
                                    VkPrimitiveTopology topology,
                                    VkShaderModule vertexModule = VK_NULL_HANDLE,
                                    VkShaderModule fragmentModule = VK_NULL_HANDLE,
                                    bool gpuMeshTransform = false,
                                    bool backfaceCulling = false,
                                    int blendMode = BLEND_ALPHA,
                                    bool depthWrite = true);

    private:
        static constexpr std::array<int, 4> TRANSPARENT_BLEND_MODES{BLEND_ALPHA, BLEND_ADDITIVE, BLEND_MULTIPLIED,
                                                                   BLEND_SUBTRACT_COLORS};

        static size_t TransparentBlendIndex(int blendMode);
        void EnsureLayouts();

        VkDevice m_Device = VK_NULL_HANDLE;
        VkDescriptorSetLayout m_TextureSetLayout = VK_NULL_HANDLE;
        VkDescriptorSetLayout m_MaterialSetLayout = VK_NULL_HANDLE;
        VkRenderPass m_RenderPass = VK_NULL_HANDLE;
        VkRenderPass m_OffscreenRenderPass = VK_NULL_HANDLE;
        VkSampleCountFlagBits m_MsaaSamples = VK_SAMPLE_COUNT_1_BIT;
        bool m_BackfaceCullingEnabled = false;
        int m_BlendMode = BLEND_ALPHA;

        VkPipelineLayout m_Layout2D = VK_NULL_HANDLE;
        VkPipelineLayout m_Layout3D = VK_NULL_HANDLE;

        VkPipeline m_Pipeline2D = VK_NULL_HANDLE;
        VkPipeline m_Pipeline2DAdditive = VK_NULL_HANDLE;
        VkPipeline m_OffscreenPipeline2D = VK_NULL_HANDLE;
        VkPipeline m_OffscreenPipeline2DAdditive = VK_NULL_HANDLE;
        VkPipeline m_Pipeline2DNoColor = VK_NULL_HANDLE;
        VkPipeline m_OffscreenPipeline2DNoColor = VK_NULL_HANDLE;
        VkPipeline m_Pipeline3DTri = VK_NULL_HANDLE;
        VkPipeline m_Pipeline3DTriCulled = VK_NULL_HANDLE;
        VkPipeline m_Pipeline3DLines = VK_NULL_HANDLE;
        VkPipeline m_OffscreenPipeline3DTri = VK_NULL_HANDLE;
        VkPipeline m_OffscreenPipeline3DTriCulled = VK_NULL_HANDLE;
        VkPipeline m_OffscreenPipeline3DLines = VK_NULL_HANDLE;
        std::array<VkPipeline, TRANSPARENT_BLEND_MODES.size()> m_aTransparent3D{};
        std::array<VkPipeline, TRANSPARENT_BLEND_MODES.size()> m_aOffscreenTransparent3D{};
    };
} // qci
#endif // __QUARK_VK_PIPELINE__
