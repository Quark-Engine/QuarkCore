#ifndef __QUARK_MIP_CHAIN__
#define __QUARK_MIP_CHAIN__

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace qci
{
    struct SMipLevel
    {
        int m_Width = 0;
        int m_Height = 0;
        std::vector<uint8_t> m_vPixels;
    };

    inline std::vector<SMipLevel> BuildMipChain(const uint8_t* pPixels, int width, int height)
    {
        std::vector<SMipLevel> vLevels;
        if (!pPixels || width <= 0 || height <= 0)
        {
            return vLevels;
        }

        const uint8_t* pSource = pPixels;
        int sourceWidth = width;
        int sourceHeight = height;
        while (sourceWidth > 1 || sourceHeight > 1)
        {
            SMipLevel level;
            level.m_Width = std::max(1, sourceWidth / 2);
            level.m_Height = std::max(1, sourceHeight / 2);
            level.m_vPixels.resize(static_cast<size_t>(level.m_Width) * level.m_Height * 4u);
            for (int y = 0; y < level.m_Height; ++y)
            {
                const int y0 = std::min(y * 2, sourceHeight - 1);
                const int y1 = std::min(y * 2 + 1, sourceHeight - 1);
                for (int x = 0; x < level.m_Width; ++x)
                {
                    const int x0 = std::min(x * 2, sourceWidth - 1);
                    const int x1 = std::min(x * 2 + 1, sourceWidth - 1);
                    const uint8_t* p00 = pSource + (static_cast<size_t>(y0) * sourceWidth + x0) * 4u;
                    const uint8_t* p01 = pSource + (static_cast<size_t>(y0) * sourceWidth + x1) * 4u;
                    const uint8_t* p10 = pSource + (static_cast<size_t>(y1) * sourceWidth + x0) * 4u;
                    const uint8_t* p11 = pSource + (static_cast<size_t>(y1) * sourceWidth + x1) * 4u;
                    uint8_t* pDst = level.m_vPixels.data() + (static_cast<size_t>(y) * level.m_Width + x) * 4u;
                    for (int channel = 0; channel < 4; ++channel)
                    {
                        const int sum = p00[channel] + p01[channel] + p10[channel] + p11[channel];
                        pDst[channel] = static_cast<uint8_t>((sum + 2) / 4);
                    }
                }
            }
            vLevels.push_back(std::move(level));
            pSource = vLevels.back().m_vPixels.data();
            sourceWidth = vLevels.back().m_Width;
            sourceHeight = vLevels.back().m_Height;
        }
        return vLevels;
    }
} // qci

#endif // __QUARK_MIP_CHAIN__
