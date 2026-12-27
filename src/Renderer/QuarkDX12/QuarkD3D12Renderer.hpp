/*
    ========================================================

        Quark Direct3D 12 Renderer
        By Quark Engine Development Team

    --------------------------------------------------------

    Direct3D 12-based 2D/3D rendering backend for Quark Engine.

    This file contains:
        * D3D12 device, command queue and swap chain management
        * Command list recording and fence-based frame synchronization
        * Descriptor heap, texture and render texture management
        * 2D batch rendering and 3D model/mesh rendering pipeline
        * Shader compilation (D3DCompile) and pipeline state management
        * Font atlas and text rendering
        * Frame presentation, VSync control and frame pacing

    Backend:
        * Direct3D 12 (via d3d12.h)
        * DXGI 1.6 (via dxgi1_6.h)
        * SDL3 (window/surface creation)
        * WRL ComPtr (Microsoft::WRL::ComPtr for COM resource management)

    --------------------------------------------------------

    THIRD-PARTY NOTICE:

        Direct3D and the Direct3D logo are registered
        trademarks of Microsoft Corporation.

        Windows SDK is provided by Microsoft Corporation.
        See: https://developer.microsoft.com/en-us/windows/downloads/windows-sdk/

        Direct3D 12 is a proprietary graphics API developed
        and maintained by Microsoft as part of DirectX.
        See: https://learn.microsoft.com/en-us/windows/win32/direct3d12/

    ========================================================
*/

#ifndef __QUARK_D3D12_RENDERER__
#define __QUARK_D3D12_RENDERER__

#include "../QuarkIRenderer.hpp"

#if defined(_WIN32)
#define NODRAWTEXT
#include "QuarkD3D12CommandContext.hpp"
#include "QuarkD3D12Device.hpp"
#include "QuarkD3D12Pipeline.hpp"
#include "QuarkD3D12Resources.hpp"
#include "QuarkD3D12ShaderCompiler.hpp"
#include "QuarkD3D12SwapChain.hpp"
#include "../QuarkFramePacer.hpp"
#include "../QuarkRenderThreadPool.hpp"
#include <memory>
#include <array>
#include <chrono>
#include <vector>
#include <unordered_map>
#include <string>
#include <fstream>

namespace qci
{
    class CD3D12Renderer final : public IRenderer
    {
    public:
        CD3D12Renderer() = default;
        ~CD3D12Renderer() override;

        void Init(SDL_Window* pWindow, int width, int height) override;
        void Shutdown() override;
        void BeginDrawing() override;
        void EndDrawing() override;
        void ClearBackground(Color color) override;
        void RefreshViewport() override;

        void DrawRectangle(float x, float y, float width, float height, Color color) override;
        void DrawRectangle(const Rectangle& rectangle, Color color) override;
        void DrawRectangleV(Vec2 position, Vec2 size, Color color) override;
        void DrawRectangleLines(Rectangle rectangle, float lineWidth, Color color) override;
        void DrawRectangleRounded(Rectangle rectangle, float roundness, int segments, Color color) override;
        void DrawCircle(float centerX, float centerY, float radius, Color color) override;
        void DrawCircleLines(float centerX, float centerY, float radius, Color color) override;
        void DrawEllipse(float centerX, float centerY, float radiusH, float radiusV, Color color) override;

        void DrawLine(float x1, float y1, float x2, float y2, Color color) override;
        void DrawLineV(Vec2 start, Vec2 end, Color color) override;
        void DrawTriangle(Vec2, Vec2, Vec2, Color) override;
        void DrawPoly(Vec2 center, int sides, float radius, float rotation, Color color) override;

        void Set3DView(const Mat4& view, const Mat4& projection) override;
        void DrawLine3D(Vec3 startPos, Vec3 endPos, Color color) override;
        void DrawPlane(Vec3 center, Vec2 size, Color color) override;
        void DrawCube(Vec3 position, float width, float height, float length, Color color) override;
        void DrawCubeV(Vec3 position, Vec3 size, Color color) override;
        void DrawCubeWires(Vec3 position, float width, float height, float length, Color color) override;
        void DrawCubeWiresV(Vec3 position, Vec3 size, Color color) override;
        void DrawSphere(Vec3 centerPos, float radius, Color color) override;
        void DrawSphereEx(Vec3 centerPos, float radius, int rings, int slices, Color color) override;
        void DrawSphereWires(Vec3 centerPos, float radius, int rings, int slices, Color color) override;
        void DrawCylinder(Vec3 position, float radiusTop, float radiusBottom, float height, int slices,
                          Color color) override;
        void DrawCylinderEx(Vec3 startPos, Vec3 endPos, float startRadius, float endRadius, int sides,
                            Color color) override;
        void DrawCylinderWires(Vec3 position, float radiusTop, float radiusBottom, float height, int slices,
                               Color color) override;
        void DrawCylinderWiresEx(Vec3 startPos, Vec3 endPos, float startRadius, float endRadius, int slices,
                                 Color color) override;
        void DrawGrid(int slices, float spacing, Color color) override;

        void DrawTexture(const ITexture&, float, float, Color) override;
        void DrawTextureV(const ITexture&, Vec2, Color) override;
        void DrawTextureEx(const ITexture&, Vec2, float, float, Color) override;
        void DrawTextureRec(const ITexture&, Rectangle, Vec2, Color) override;
        void DrawTexturePro(ITexture, Rectangle, Rectangle, Vec2, float, Color) override;
        void DrawTextureTiled(ITexture, float, Vec2, Color) override;
        void DrawTextureNPatch(ITexture, NPatchInfo, Rectangle, Vec2, float, Color) override;
        void DrawTextureQuad(ITexture texture, const Vec2* pPositions, const Vec2* pTexCoords, Color tint) override;
        void DrawTextureQuadColored(ITexture texture, const Vec2* pPositions, const Vec2* pTexCoords,
                                    const Color* pColors) override;
        ITexture LoadTexture(const char*) override;
        ITexture LoadTextureFromImage(const Image& image) override;
        ITexture LoadTextureCubemap(const unsigned char* pRgbaFaces, int faceSize) override;
        ITexture GetRenderTextureTexture(IRenderTexture) override;
        void UnloadTexture(ITexture&) override;
        bool UpdateTexture(const ITexture& texture, const void* pPixels) override;
        bool UpdateTextureRegion(const ITexture& texture, Rectangle region, const void* pPixels) override;
        IRenderTexture LoadRenderTexture(int, int) override;
        void UnloadRenderTexture(IRenderTexture) override;
        ITexture GenCheckerTexture(int, int, int, Color, Color) override;
        bool isTextureValid(ITexture&) override;
        bool isRenderTextureValid(IRenderTexture&) override;
        Image ReadTextureImage(const ITexture& texture) override;
        Image ReadScreenImage() override;

        void DrawDebugText(const char* pText, int x, int y, int fontSize, Color color) override;
        void DrawText(const char* pText, int x, int y, int fontSize, Color color) override;
        void DrawTextEx(IFont font, const char* pText, Vec2 position, float fontSize, float spacing,
                        Color tint) override;
        Vec2 MeasureTextEx(IFont font, const char* pText, float fontSize, float spacing) override;
        int MeasureText(const char* pText, int fontSize) override;
        void FillFont(IFont font, Font& out) override;

        IFont LoadFont(const char* pFilePath, int fontSize, const int* pCodepoints, int codepointCount) override;
        IFont LoadFontFromMemory(const char* pFileType, const unsigned char* pFileData, int dataSize, int fontSize,
                                 const int* pCodepoints, int codepointCount) override;
        void UnloadFont(IFont& font) override;

        void BeginShaderMode(const Shader& shader) override;
        void EndShaderMode() override;
        Shader LoadShader(const char* pVsFileName, const char* pFsFileName) override;
        Shader LoadShaderFromMemory(const char* pVsSource, const char* pFsSource) override;
        void UnloadShader(Shader& shader) override;
        bool isShaderValid(Shader& shader) override;
        int GetShaderLocation(const Shader& shader, const char* pUniformName) override;
        int GetShaderLocation(const Shader& shader, ShaderLocationIndex locIndex) override;
        int GetShaderAttributeLocation(const Shader& shader, const char* pAttribName) override;
        void SetShaderValue(const Shader& shader, int locIndex, float value) override;
        void SetShaderValue(const Shader& shader, int locIndex, int value) override;
        void SetShaderValue(const Shader& shader, int locIndex, const Color& value) override;
        void SetShaderValue(const Shader& shader, int locIndex, const Vec2& value) override;
        void SetShaderValue(const Shader& shader, int locIndex, const Vec3& value) override;
        void SetShaderValue(const Shader& shader, int locIndex, const Vec4& value) override;
        void SetShaderValueMatrix(const Shader& shader, int locIndex, const float* pMat) override;
        void SetShaderValueSampler(const Shader& shader, int locIndex, int textureUnit) override;
        void SetShaderValue(const Shader& shader, int locIndex, const void* pValue, int uniformType) override;
        void SetShaderValueV(const Shader& shader, int locIndex, const void* pValue, int uniformType,
                             int count) override;
        void SetShaderValueMatrix(const Shader& shader, int locIndex, const Matrix& mat) override;
        void SetShaderValueTexture(const Shader& shader, int locIndex, const ITexture& texture) override;
        void SetShaderValueTextureUnit(const Shader& shader, int locIndex, const ITexture& texture,
                                       int textureUnit) override;

        void BeginMode2D(const Camera2D& camera) override;
        void EndMode2D() override;
        void BeginTransform2D(const Mat4& transform) override;
        void EndTransform2D() override;
        Camera2D GetCamera2D() const override
        {
            return m_Commands.GetCamera2D();
        }
        void BeginMode3D(const Camera3D& camera) override;
        void EndMode3D() override;
        void PushMatrix() override;
        void PopMatrix() override;
        void Translate(const Vec3& translation) override;
        void Rotate(float angle, const Vec3& axis) override;
        void Scale(const Vec3& scale) override;
        void MultMatrix(const Mat4& matrix) override;
        const float* GetMatrixModelview() override;
        const float* GetMatrixProjection() override;
        void EnableBackfaceCulling() override;
        void DisableBackfaceCulling() override;

        Model LoadModel(const char* pFilePath) override;
        void UnloadModel(Model& model) override;
        void DrawModel(const Model& model, const Vec3& position, float scale, float rotationX, float rotationY,
                       float rotationZ) override;
        void DrawModelEx(const Model& model, const Mat4& transform) override;
        void DrawModelEx(const Model& model, const Mat4& transform, Color tint) override;
        void UploadMesh(Mesh& mesh, bool dynamic) override;
        void UpdateMeshBuffer(Mesh& mesh, int index, const void* pData, int dataSize, int offset) override;
        void UnloadMesh(Mesh& mesh) override;
        void DrawMesh(const Mesh& mesh, const Material& material, const Mat4& transform) override;
        void DrawTexturedTriangles3D(const ITexture& texture, const ColoredVertex3D* pVertices, int vertexCount,
                                     const SFog3D& fog, const SLightMap3D& lightMap) override;
        void DrawMeshInstanced(const Mesh& mesh, const Material& material, const Mat4* pTransforms,
                               int instances) override;

        void BeginTextureMode(IRenderTexture target) override;
        void EndTextureMode() override;
        void SetTextureFilterMode(TextureFilter mode) override;
        void SetTextureFilter(TextureFilter filter) override;
        void SetTextureFilter(uint32_t textureId, TextureFilter filter) override;
        void SetTextureWrap(int wrap) override;
        void BeginScissorMode(int x, int y, int width, int height) override;
        void EndScissorMode() override;
        void BeginStencilMode(int reference, int compareMask, int writeMask, bool colorWrite) override;
        void EndStencilMode() override;
        void BeginSoftClipMode(Rectangle rect, float softnessX, float softnessY) override;
        void EndSoftClipMode() override;
        void SetBlendMode(int mode) override;
        RendererType GetType() const override
        {
            return RendererType::D3D12;
        }
        bool ShouldClose() const override
        {
            return m_ShouldClose;
        }
        void SetShouldClose(bool v)
        {
            m_ShouldClose = v;
        }
        void SetTargetFPS(int fps) override
        {
            m_TargetFps = fps;
            if (!m_VsyncExplicitlySet)
            {
                m_Vsync = (fps != 0);
            }
        }
        void SetMSAASamples(int samples);
        void SetGpuPreference(int preference)
        {
            m_GpuPreference = preference;
        }
        const std::string& GetGpuName() const
        {
            return m_Device.AdapterName();
        }
        void Set3DLightEnabled(int index, bool enabled) override;
        bool SetVSync(bool enabled) override
        {
            m_Vsync = enabled;
            m_VsyncExplicitlySet = true;
            return true;
        }
        float GetFrameTime() const override
        {
            return m_FrameTime;
        }
        int GetScreenWidth() const override
        {
            return m_Width;
        }
        int GetScreenHeight() const override
        {
            return m_Height;
        }
        ID3D12Device* GetD3D12Device() const
        {
            return m_Device.Get();
        }
        ID3D12CommandQueue* GetD3D12CommandQueue() const
        {
            return m_Device.Queue();
        }
        ID3D12DescriptorHeap* GetD3D12ShaderResourceHeap() const
        {
            return m_Resources.ShaderVisibleHeap();
        }
        bool AllocateD3D12ShaderResourceDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE* pCpu, D3D12_GPU_DESCRIPTOR_HANDLE* pGpu)
        {
            return m_Resources.AllocateExternalSrv(pCpu, pGpu);
        }
        void FreeD3D12ShaderResourceDescriptor(D3D12_CPU_DESCRIPTOR_HANDLE cpu)
        {
            m_Resources.FreeExternalSrv(cpu);
        }
        uint64_t GetD3D12TextureGpuDescriptor(uint32_t textureId) const;

    private:
        struct SGlyphData
        {
            int m_Value = 0;
            Rectangle m_Uv{};
            Rectangle m_Rec{};
            Image m_Image{};
            float m_AdvanceX = 0.0f;
            float m_OffsetX = 0.0f;
            float m_OffsetY = 0.0f;
            int m_Width = 0;
            int m_Height = 0;
        };

        struct SLight3D
        {
            Vec3 m_Position{};
            Vec3 m_Target{};
            Vec3 m_Color{ 1.0f, 1.0f, 1.0f };
            float m_Attenuation = 0.08f;
            int m_Type = 1;
            bool m_Enabled = true;
        };

        struct SFontData
        {
            ITexture m_AtlasTexture{};
            int m_BaseSize = 0;
            int m_Ascent = 0;
            int m_Descent = 0;
            int m_LineHeight = 0;
            int m_GlyphCount = 0;
            std::vector<SGlyphData> m_vGlyphs;
        };

        struct SShaderUniformInfo
        {
            std::string m_Name;
            uint32_t m_Offset = 0;
            uint32_t m_Size = 0;
            bool m_IsVirtual = false;
        };

        struct SShaderProgramData
        {
            std::shared_ptr<SD3D12ShaderProgram> m_Program;
            std::vector<SShaderUniformInfo> m_vUniformInfos;
            std::unordered_map<std::string, int> m_Uniforms;
            std::unordered_map<std::string, int> m_Attributes;
            std::unordered_map<int, std::vector<uint8_t>> m_UniformValues;
            std::unordered_map<int, int> m_UniformTypes;
            std::unordered_map<int, uint32_t> m_TextureIds;
            std::unordered_map<int, UINT> m_TextureSlots;
            UINT m_NextTextureSlot = 1;
            UINT m_StrideBytes = 0;
            UINT m_PositionOffset = 0;
            UINT m_TexCoordOffset = 0xFFFFFFFFu;
            UINT m_ColorOffset = 0xFFFFFFFFu;
            UINT m_NormalOffset = 0xFFFFFFFFu;
            UINT m_WorldPositionOffset = 0xFFFFFFFFu;
            UINT m_TangentOffset = 0xFFFFFFFFu;
            UINT m_PositionComponents = 0;
            UINT m_TexCoordComponents = 0;
            UINT m_ColorComponents = 0;
            UINT m_NormalComponents = 0;
            UINT m_WorldPositionComponents = 0;
            UINT m_TangentComponents = 0;
            bool m_HasPosition = false;
            std::vector<uint8_t> m_vConstantStaging;
            UINT m_ConstantBufferSize = 0;
            bool m_Dirty = false;
            int m_LocModel = -1;
            int m_LocView = -1;
            int m_LocProjection = -1;
            int m_LocMvp = -1;
            int m_LocNormal = -1;
            int m_LocColor = -1;
            int m_LocUseInstancing = -1;
            int m_LocInstanceBase = -1;
            int m_LocUvParams = -1;
            int m_LocRenderTargetHeight = -1;
        };

        struct SCachedTexture
        {
            ITexture m_Texture{};
            int m_References = 0;
        };

        CD3D12CommandContext::SShaderOverride
        BuildShaderOverride(uint32_t shaderId, SD3D12Texture* pSlot0Fallback = nullptr, bool uploadConstants = true);
        void BuildShaderProgram(SShaderProgramData& program, const char* pVsSource, const char* pFsSource);
        void RegisterShaderTexture(SShaderProgramData& program, int locIndex, uint32_t textureId);
        void UploadConstantBuffer(SShaderProgramData& program);
        void EnsureConstantCapacity(SShaderProgramData& program, size_t byteCount);
        void StoreRenderTargetHeight(SShaderProgramData& program);
        void StoreUniformValue(SShaderProgramData& program, int locIndex, int uniformType, const void* pValue,
                               size_t elementBytes, int count);
        SShaderProgramData* GetShaderProgram(uint32_t shaderId);
        SShaderProgramData* Resolve3DShaderProgram(const Material& material);
        void DrawMeshWithShader(const Mesh& mesh, const Material& material, const Mat4& transform,
                                SShaderProgramData& program);
        struct SStaticGpuMesh
        {
            std::shared_ptr<SD3D12Buffer> m_VertexBuffer;
            std::shared_ptr<SD3D12Buffer> m_IndexBuffer;
            UINT m_VertexCount = 0;
            UINT m_IndexCount = 0;
            UINT m_StrideBytes = 0;
            bool m_Indexed = false;
        };

        SStaticGpuMesh* GetOrCreateStaticGpuMesh(const Mesh& mesh, const SShaderProgramData& program);
        void InvalidateStaticGpuMesh(const float* pVertices);
        void DrawMeshInstancedWithShader(const Mesh& mesh, const Material& material, const Mat4* pTransforms,
                                         int instances, SShaderProgramData& program);
        void ResizeSwapChain();

        bool LoadFontData(const char* pFilePath, const unsigned char* pFileData, int dataSize, int fontSize,
                          const int* pCodepoints, int codepointCount, SFontData& fontData);
        static int FindGlyph(const SFontData& fontData, int codepoint);
        const SFontData* GetFontData(IFont font) const;
        void DrawTextWithFontData(const SFontData& fontData, const char* pText, Vec2 position, float fontSize,
                                  float spacing, Color tint);
        Vec2 MeasureTextWithFontData(const SFontData& fontData, const char* pText, float fontSize, float spacing) const;
        uint32_t EnsureDefaultFont();
        void DrawTris3D(const Vec3* pPositions, const Vec3* pNormals, size_t vertexCount, const Mat4& mvp, Color color);
        void DrawLines3D(const Vec3* pPositions, size_t vertexCount, const Mat4& mvp, Color color);
        Mat4 CurrentMVP() const;

        SDL_Window* m_pWindow = nullptr;
        CD3D12Device m_Device;
        CD3D12SwapChain m_SwapChain;
        CD3D12Resources m_Resources;
        CD3D12ShaderCompiler m_ShaderCompiler;
        CD3D12Pipeline m_Pipeline;
        CD3D12CommandContext m_Commands;
        QuarkRenderThreadPool m_ThreadPool;
        int m_Width = 0;
        int m_Height = 0;
        int m_TargetFps = 60;
        int m_RequestedMsaaSamples = 1;
        bool m_MsaaChangePending = false;
        int m_GpuPreference = 0;
        TextureFilter m_TextureFilterMode = TEXTURE_FILTER_BILINEAR;
        bool m_Vsync = true;
        bool m_VsyncExplicitlySet = false;
        std::uint64_t m_LastFrameCounter = 0;
        CFramePacer m_FramePacer;
        bool m_ShouldClose = false;
        bool m_WindowResized = false;
        float m_FrameTime = 0.0f;
        bool m_Drawing = false;
        std::chrono::steady_clock::time_point m_LastFrame{};
        std::unordered_map<uint32_t, SFontData> m_Fonts;
        std::unordered_map<int, IFont> m_DebugFonts;
        uint32_t m_NextFontId = 1;
        uint32_t m_DefaultFontId = 0;
        std::unordered_map<uint32_t, SShaderProgramData> m_ShaderPrograms;
        uint32_t m_NextShaderId = 1;
        uint32_t m_CurrentShaderId = 0;
        ITexture m_WhiteShaderTexture{};
        ITexture m_BlackShaderTexture{};
        ITexture m_FlatNormalShaderTexture{};
        std::unordered_map<std::string, SCachedTexture> m_TextureCache;
        std::unordered_map<uint32_t, std::string> m_TextureCacheKeys;
        std::unordered_map<uint64_t, SStaticGpuMesh> m_StaticGpuMeshes;
        std::unordered_map<const float*, std::vector<uint64_t>> m_vStaticMeshKeysByVertices;
        std::vector<uint8_t> m_vInstancedConstantsScratch;
        std::vector<CD3D12CommandContext::SInstanceTransform> m_vGpuInstancesScratch;
        Mat4 m_ViewMatrix{};
        Mat4 m_ProjectionMatrix{};
        Mat4 m_CurrentMatrix{};
        Mat4 m_ModelviewCapture{};
        std::vector<Mat4> m_vMatrixStack;
        Vec3 m_ViewPos{};
        std::array<SLight3D, 4> m_aLights{
            { SLight3D{ Vec3{ -3.0f, 4.0f, 3.0f }, Vec3{ 0, 0, 0 }, Vec3{ 1.0f, 1.0f, 0.0f }, 0.08f, 1, false },
              SLight3D{ Vec3{ 3.0f, 3.0f, 3.0f }, Vec3{ 0, 0, 0 }, Vec3{ 1.0f, 0.0f, 0.0f }, 0.08f, 1, false },
              SLight3D{ Vec3{ -3.0f, 3.0f, -3.0f }, Vec3{ 0, 0, 0 }, Vec3{ 0.0f, 1.0f, 0.0f }, 0.08f, 1, false },
              SLight3D{ Vec3{ 3.0f, 3.0f, -3.0f }, Vec3{ 0, 0, 0 }, Vec3{ 0.0f, 0.0f, 1.0f }, 0.08f, 1, false } }
        };
    };
} // qci
#endif
#endif // __QUARK_D3D12_RENDERER__
