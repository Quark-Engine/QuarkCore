#include "QuarkVkRenderer.hpp"

#include <SDL3/SDL_vulkan.h>
#include <algorithm>
#include <array>
#include <cstring>
#include <cmath>
#include <fstream>
#include <set>
#include <stdexcept>
#include <vector>

namespace qci
{
    static constexpr float VK_PI = 3.14159265358979323846f;

    static float NormalizeColorComponent(std::uint8_t value)
    {
        return static_cast<float>(value) / 255.0f;
    }

    Vec2 QuarkVkRenderer::ApplyCameraTransform(Vec2 position) const
    {
        if (m_Transform2DActive)
        {
            position = ApplyTransform2D(m_Transform2D, position);
        }
        if (!m_Camera2DActive)
        {
            return position;
        }
        return GetWorldToScreen2D(position, m_Camera2D);
    }

    void QuarkVkRenderer::BeginMode2D(const Camera2D& camera)
    {
        m_Camera2D = camera;
        m_Camera2DActive = true;
    }

    void QuarkVkRenderer::EndMode2D()
    {
        m_Camera2DActive = false;
    }

    void QuarkVkRenderer::BeginTransform2D(const Mat4& transform)
    {
        m_Transform2D = transform;
        m_Transform2DActive = true;
    }

    void QuarkVkRenderer::EndTransform2D()
    {
        m_Transform2D = Mat4::identity();
        m_Transform2DActive = false;
    }

    void QuarkVkRenderer::DrawRectangle(float x, float y, float width, float height, Color color)
    {
        PushQuad(x, y, width, height, color);
    }

    void QuarkVkRenderer::DrawRectangle(const Rectangle& rectangle, Color color)
    {
        DrawRectangle(rectangle.x, rectangle.y, rectangle.width, rectangle.height, color);
    }

    void QuarkVkRenderer::DrawRectangleV(Vec2 position, Vec2 size, Color color)
    {
        DrawRectangle(position.x, position.y, size.x, size.y, color);
    }

    void QuarkVkRenderer::DrawRectangleLines(Rectangle rectangle, float lineWidth, Color color)
    {
        (void)lineWidth;

        DrawLine(rectangle.x, rectangle.y, rectangle.x + rectangle.width, rectangle.y, color);
        DrawLine(rectangle.x + rectangle.width, rectangle.y, rectangle.x + rectangle.width, rectangle.y + rectangle.height, color);
        DrawLine(rectangle.x + rectangle.width, rectangle.y + rectangle.height, rectangle.x, rectangle.y + rectangle.height, color);
        DrawLine(rectangle.x, rectangle.y + rectangle.height, rectangle.x, rectangle.y, color);
    }

    void QuarkVkRenderer::DrawRectangleRounded(Rectangle rectangle, float roundness, int segments, Color color)
    {
        const float radius = roundness * std::min(rectangle.width, rectangle.height) / 2.0f;
        const float clampedRadius = std::min(radius, std::min(rectangle.width / 2.0f, rectangle.height / 2.0f));

        if (clampedRadius <= 0.0f)
        {
            DrawRectangle(rectangle, color);
            return;
        }

        const float x = rectangle.x;
        const float y = rectangle.y;
        const float w = rectangle.width;
        const float h = rectangle.height;

        DrawCircle(x + clampedRadius, y + clampedRadius, clampedRadius, color);
        DrawCircle(x + w - clampedRadius, y + clampedRadius, clampedRadius, color);
        DrawCircle(x + w - clampedRadius, y + h - clampedRadius, clampedRadius, color);
        DrawCircle(x + clampedRadius, y + h - clampedRadius, clampedRadius, color);

        DrawRectangle(x + clampedRadius, y, w - 2.0f * clampedRadius, h, color);
        DrawRectangle(x, y + clampedRadius, w, h - 2.0f * clampedRadius, color);

        (void)segments;
    }

    void QuarkVkRenderer::DrawCircle(float cx, float cy, float r, Color color)
    {
        if (r <= 0.0f)
        {
            return;
        }

        constexpr int segments = 48;
        const float angleStep = 2.0f * VK_PI / static_cast<float>(segments);

        Vec2 previous{cx + r, cy};
        for (int i = 1; i <= segments; ++i)
        {
            const float angle = static_cast<float>(i) * angleStep;
            const Vec2 current{cx + std::cos(angle) * r, cy + std::sin(angle) * r};
            DrawTriangle({cx, cy}, previous, current, color);
            previous = current;
        }
    }

    void QuarkVkRenderer::DrawCircleLines(float cx, float cy, float r, Color color)
    {
        if (r <= 0.0f)
        {
            return;
        }

        constexpr int segments = 36;
        Vec2 previous{cx + r, cy};

        for (int i = 1; i <= segments; ++i)
        {
            const float angle = (2.0f * VK_PI * static_cast<float>(i)) / static_cast<float>(segments);
            const Vec2 current{cx + std::cos(angle) * r, cy + std::sin(angle) * r};
            DrawLine(previous.x, previous.y, current.x, current.y, color);
            previous = current;
        }
    }

    void QuarkVkRenderer::DrawEllipse(float cx, float cy, float rH, float rV, Color color)
    {
        if (rH <= 0.0f || rV <= 0.0f)
        {
            return;
        }

        constexpr int segments = 36;
        const float angleStep = 2.0f * VK_PI / static_cast<float>(segments);

        Vec2 previous{cx + rH, cy};
        for (int i = 1; i <= segments; ++i)
        {
            const float angle = static_cast<float>(i) * angleStep;
            const Vec2 current{cx + std::cos(angle) * rH, cy + std::sin(angle) * rV};
            DrawTriangle({cx, cy}, previous, current, color);
            previous = current;
        }
    }

    void QuarkVkRenderer::DrawLine(float x1, float y1, float x2, float y2, Color color)
    {
        const VkDescriptorSet whiteDs = m_VkResources.DescriptorSet(m_WhiteTextureId);
        if (whiteDs == VK_NULL_HANDLE)
        {
            return;
        }

        const float dx = x2 - x1;
        const float dy = y2 - y1;
        const float length = std::sqrt(dx * dx + dy * dy);
        if (length <= 0.f)
        {
            return;
        }

        const float angle = std::atan2(dy, dx);
        const float halfThickness = 0.5f;
        const float c = std::cos(angle);
        const float s = std::sin(angle);

        const auto rotate = [&](float px, float py) -> Vec2
        {
            return Vec2{
                x1 + px * c - py * s,
                y1 + px * s + py * c};
        };

        const Vec2 a = rotate(0.f, -halfThickness);
        const Vec2 b = rotate(length, -halfThickness);
        const Vec2 c0 = rotate(length, halfThickness);
        const Vec2 d = rotate(0.f, halfThickness);

        const float r = NormalizeColorComponent(color.r);
        const float g = NormalizeColorComponent(color.g);
        const float bCol = NormalizeColorComponent(color.b);
        const float aCol = NormalizeColorComponent(color.a);

        AppendQuad(whiteDs,
                   a.x, a.y,
                   b.x, b.y,
                   c0.x, c0.y,
                   d.x, d.y,
                   r, g, bCol, aCol);
    }

    void QuarkVkRenderer::DrawLineV(Vec2 start, Vec2 end, Color color)
    {
        DrawLine(start.x, start.y, end.x, end.y, color);
    }

    void QuarkVkRenderer::DrawTriangle(Vec2 v1, Vec2 v2, Vec2 v3, Color color)
    {
        const VkDescriptorSet whiteDs = m_VkResources.DescriptorSet(m_WhiteTextureId);
        if (whiteDs == VK_NULL_HANDLE)
        {
            return;
        }

        const float r = NormalizeColorComponent(color.r);
        const float g = NormalizeColorComponent(color.g);
        const float b = NormalizeColorComponent(color.b);
        const float a = NormalizeColorComponent(color.a);

        std::vector<VkBatchVertex>* pVertices = &m_vBatchVertices;
        std::vector<uint32_t>* pIndices = &m_vBatchIndices;
        std::vector<VkDrawItem>* pDrawItems = &m_vBatchDrawItems;
        if (m_ActiveRenderTargetId != 0)
        {
            auto rt = m_RenderTargets.find(m_ActiveRenderTargetId);
            if (rt != m_RenderTargets.end())
            {
                pVertices = &rt->second.m_vVertices;
                pIndices = &rt->second.m_vIndices;
                pDrawItems = &rt->second.m_vDrawItems;
            }
        }

        const Vec2 p1 = ApplyCameraTransform(v1);
        const Vec2 p2 = ApplyCameraTransform(v2);
        const Vec2 p3 = ApplyCameraTransform(v3);

        const uint32_t base = static_cast<uint32_t>(pVertices->size());
        pVertices->push_back({p1.x, p1.y, 0.f, 0.f, r, g, b, a});
        pVertices->push_back({p2.x, p2.y, 0.f, 0.f, r, g, b, a});
        pVertices->push_back({p3.x, p3.y, 0.f, 0.f, r, g, b, a});

        const uint32_t firstIndex = static_cast<uint32_t>(pIndices->size());
        pIndices->push_back(base + 0);
        pIndices->push_back(base + 1);
        pIndices->push_back(base + 2);

        const VkShaderPushConstants shaderPushConstants = CurrentShaderPushConstants();
        if (!pDrawItems->empty() &&
            pDrawItems->back().m_DescriptorSet == whiteDs &&
            pDrawItems->back().m_ShaderProgramId == m_VkShaderCompiler.CurrentProgramId() &&
            pDrawItems->back().m_BlendMode == m_VkPipeline.GetBlendMode() &&
            std::memcmp(&pDrawItems->back().m_ShaderPushConstants, &shaderPushConstants, sizeof(shaderPushConstants)) ==
                0 &&
            pDrawItems->back().m_FirstIndex + pDrawItems->back().m_IndexCount == firstIndex)
        {
            pDrawItems->back().m_IndexCount += 3;
        }
        else
        {
            pDrawItems->push_back({0, m_VkShaderCompiler.CurrentProgramId(), whiteDs, firstIndex, 3,
                                   false, m_VkPipeline.GetBlendMode()});
            pDrawItems->back().m_ShaderPushConstants = shaderPushConstants;
        }
    }

    void QuarkVkRenderer::DrawPoly(Vec2 center, int sides, float radius, float rotation, Color color)
    {
        if (sides < 3 || radius <= 0.0f)
        {
            return;
        }

        const float rotationRad = rotation * VK_PI / 180.0f;
        for (int i = 0; i < sides; ++i)
        {
            const float a0 = (static_cast<float>(i) / static_cast<float>(sides)) * 2.0f * VK_PI + rotationRad;
            const float a1 = (static_cast<float>(i + 1) / static_cast<float>(sides)) * 2.0f * VK_PI + rotationRad;

            const Vec2 p0{center.x + std::cos(a0) * radius, center.y + std::sin(a0) * radius};
            const Vec2 p1{center.x + std::cos(a1) * radius, center.y + std::sin(a1) * radius};
            DrawTriangle(center, p0, p1, color);
        }
    }
} // qci
