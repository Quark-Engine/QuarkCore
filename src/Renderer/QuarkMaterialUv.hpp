#ifndef __QUARK_MATERIAL_UV__
#define __QUARK_MATERIAL_UV__

#include "QuarkCore/QuarkCore.hpp"

#include <cmath>

namespace qci
{
    inline void ApplyMaterialUvParams(const float* pParams, const Mat4& model, const float* pPosition,
                                      const float* pNormal, float& u, float& v)
    {
        if (!pParams || pParams[2] < 0.5f)
        {
            return;
        }

        const float scaleX = std::sqrt(model.m[0] * model.m[0] + model.m[1] * model.m[1] + model.m[2] * model.m[2]);
        const float scaleY = std::sqrt(model.m[4] * model.m[4] + model.m[5] * model.m[5] + model.m[6] * model.m[6]);
        const float scaleZ = std::sqrt(model.m[8] * model.m[8] + model.m[9] * model.m[9] + model.m[10] * model.m[10]);
        if (pParams[2] < 1.5f)
        {
            u *= pParams[0] * scaleX;
            v *= pParams[1] * scaleY;
            return;
        }
        if (!pPosition || !pNormal)
        {
            return;
        }

        const float axisX = std::fabs(pNormal[0]);
        const float axisY = std::fabs(pNormal[1]);
        const float axisZ = std::fabs(pNormal[2]);
        if (axisY > axisX && axisY > axisZ)
        {
            u = pPosition[0] * scaleX;
            v = pPosition[2] * scaleZ;
        }
        else if (axisX > axisZ)
        {
            u = pPosition[2] * scaleZ;
            v = pPosition[1] * scaleY;
        }
        else
        {
            u = pPosition[0] * scaleX;
            v = pPosition[1] * scaleY;
        }
        u *= pParams[0];
        v *= pParams[1];
    }
} // qci

#endif // __QUARK_MATERIAL_UV__
