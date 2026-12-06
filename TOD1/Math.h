#pragma once

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

namespace Math
{
    namespace detail
    {
        inline float BitsToFloat(const uint32_t bits)
        {
            float value;
            std::memcpy(&value, &bits, sizeof(value));
            return value;
        }
    }

    struct MeshBounds
    {
        float center[3];
        float radius;
        float extent[3];  //  (min - max) * 0.5
    };

    //  REA evidence: ev_afde03014c45d5139c0a7234adb541ffa7808ca5200d17213aaa3452626b56e9
    //  (@461090, observed) - the trailing block of MeshBuffer::FillFromMesh writes the
    //  center, bounding-sphere radius and half-extents derived from the vertex min/max.
    inline MeshBounds FinalizeMeshBounds(const float minv[3], const float maxv[3])
    {
        MeshBounds bounds;
        for (int i = 0; i < 3; ++i)
        {
            bounds.center[i] = (maxv[i] + minv[i]) * 0.5f;
            bounds.extent[i] = (minv[i] - maxv[i]) * 0.5f;
        }

        const float dx = maxv[0] - minv[0];
        const float dy = maxv[1] - minv[1];
        const float dz = maxv[2] - minv[2];
        bounds.radius = std::sqrt(dx * dx + dy * dy + dz * dz) * 0.5f;
        return bounds;
    }

    //  Convert a linear amplitude into the integer pan value used by the game.
    //  REA evidence: ev_bb829087b8c47f3baeb092a92e78d1a47b0d8184b43700e1f1c460285ddd5d12
    //  (@4435C0, observed) - the native body executes FYL2X(pan, LG10(2)) * 20.0 and
    //  converts the result with the x87 round-to-integer helper @951640.
    inline int32_t PanFromLinearAmplitude(const float pan)
    {
        if (pan <= 0.f)
            return std::numeric_limits<int32_t>::min();  //  x87 FIST of -infinity.

        return (int32_t)std::lround(std::log10(pan) * 20.f);
    }

    //  Fast natural-logarithm approximation (log2 decomposition + rational atanh series).
    //  Used by QuadTree to turn node counts into logarithmic level indices.
    //  REA evidence: ev_c388e9c6e643b72d95c2e39b5667f81c04dcefce951bb19e0a52eb21bf74a21d (@465DA0, observed).
    static double RoundWeird(const float num)   //  @465DA0
    {
        uint32_t bits;
        std::memcpy(&bits, &num, sizeof(bits));

        if (num <= 0.f)
            return detail::BitsToFloat(0xFFD00000u);  //  -NaN, as in the native body.

        int exponent = 0;
        float rounded = 0.f;
        if (num != 0.f)
        {
            exponent = (int)((bits >> 23) & 0xFFu) - 126;
            rounded = detail::BitsToFloat((bits & 0x7FFFFFu) | 0x3F000000u);
        }

        float a = rounded - 0.5f;
        if (rounded <= 0.70710677f)
        {
            --exponent;
            rounded = a;
        }
        else
        {
            a -= 0.5f;
        }

        const float b = a / ((rounded + 1.f) * 0.5f);
        const double c = b - ((((b * b) * b) * 0.5527075f) / ((((b * b) + 1.f) * (b * b)) - 6.632718f));

        if (exponent)
            return ((double)exponent * 1.4286068e-06) + c + ((double)exponent * 0.69314575);

        return c;
    }
}
