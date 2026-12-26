#pragma once

#include <directxmath/include/DirectXCollision.h>
#include <algorithm>
#include <cmath>
#include <vector>

// World-space geometry from the last follow-camera pass. Only coordinates
// survive to the next movement update, never pointers into scene blocks.
struct FollowCollision
{
    using Point = DirectX::XMFLOAT3;
    struct Triangle
    {
        Point p[3], low, high;
        bool walkable;
    };
    std::vector<Triangle> surfaces;
    static constexpr float Radius = .36f;
    static constexpr float Step = .30f;
    static constexpr float StandingHeight = 1.88f;

    // Keep nearby triangles in world units, including scaled model pivots.
    void Add(DirectX::FXMVECTOR a, DirectX::FXMVECTOR b, DirectX::FXMVECTOR c,
             DirectX::GXMVECTOR focus, float reach)
    {
        using namespace DirectX;
        const auto low = XMVectorMin(a, XMVectorMin(b, c));
        const auto high = XMVectorMax(a, XMVectorMax(b, c));
        const auto nearest = XMVectorClamp(focus, low, high);
        if (XMVectorGetX(XMVector3LengthSq(nearest - focus)) > reach * reach)
            return;
        const auto normal = XMVector3Cross(b - a, c - a);
        const float areaSq = XMVectorGetX(XMVector3LengthSq(normal));
        if (!(areaSq > 1.e-12f))
            return;
        Triangle t;
        XMStoreFloat3(t.p, a);
        XMStoreFloat3(t.p + 1, b);
        XMStoreFloat3(t.p + 2, c);
        XMStoreFloat3(&t.low, low);
        XMStoreFloat3(&t.high, high);
        const float ny = XMVectorGetY(normal);
        t.walkable = ny * ny >= .5f * areaSq;
        surfaces.push_back(t);
    }

    // Clip the wall to the player's vertical span before projecting its
    // edges onto the ground. This leaves space below bridges and over steps.
    static int ClipHeight(const Point* in, int count, Point* out, float height, bool above)
    {
        int size = 0;
        for (int i = 0; i < count; ++i)
        {
            const Point& a = in[i];
            const Point& b = in[(i + 1) % count];
            const bool inside = above ? a.y >= height : a.y <= height;
            if (inside)
                out[size++] = a;
            if (inside != (above ? b.y >= height : b.y <= height))
            {
                const float f = (height - a.y) / (b.y - a.y);
                out[size++] = {a.x + f * (b.x - a.x), height, a.z + f * (b.z - a.z)};
            }
        }
        return size;
    }

    // Remove only the inward part of a step, preserving motion along walls.
    static void Slide(Point& pos, const Point& before, const Triangle& t,
                      float bottom, float top)
    {
        Point lower[4], polygon[5];
        const int n = ClipHeight(t.p, 3, lower, bottom, true);
        const int count = ClipHeight(lower, n, polygon, top, false);
        float best = Radius * Radius, nx = 0, nz = 0;
        for (int i = 0; i < count; ++i)
        {
            const Point& a = polygon[i];
            const Point& b = polygon[(i + 1) % count];
            const float dx = b.x - a.x, dz = b.z - a.z;
            const float lengthSq = dx * dx + dz * dz;
            const float fraction = lengthSq > 0.f ? std::clamp(
                ((pos.x - a.x) * dx + (pos.z - a.z) * dz) / lengthSq, 0.f, 1.f) : 0.f;
            const float x = pos.x - a.x - fraction * dx;
            const float z = pos.z - a.z - fraction * dz;
            const float distSq = x * x + z * z;
            if (distSq < best)
            {
                best = distSq;
                nx = x;
                nz = z;
            }
        }
        const float distance = std::sqrt(best);
        if (distance > 1.e-6f && distance < Radius &&
            (pos.x - before.x) * nx + (pos.z - before.z) * nz < 0.f)
        {
            const float push = Radius / distance - 1.f;
            pos.x += nx * push;
            pos.z += nz * push;
        }
    }

    // Return the first floor or ceiling in a vertical sweep. A miss
    // leaves the supplied limit unchanged.
    float VerticalDistance(Point pos, float direction, float limit) const
    {
        using namespace DirectX;
        const auto origin = XMVectorSet(pos.x, pos.y, pos.z, 1);
        const auto ray = XMVectorSet(0, direction, 0, 0);
        float nearest = limit;
        for (const auto& t : surfaces)
        {
            if (!t.walkable || pos.x < t.low.x || pos.x > t.high.x ||
                pos.z < t.low.z || pos.z > t.high.z)
                continue;
            float hit;
            if (TriangleTests::Intersects(origin, ray, XMLoadFloat3(t.p), XMLoadFloat3(t.p + 1),
                                          XMLoadFloat3(t.p + 2), hit) && hit < nearest)
                nearest = hit;
        }
        return nearest;
    }

    // Snap to nearby ground only when walking, never during a jump.
    void Ground(Point& pos) const
    {
        const float nearest = VerticalDistance({pos.x, pos.y + Step, pos.z}, -1, Step * 2.f);
        if (nearest < Step * 2.f)
            pos.y += Step - nearest;
    }

    // Subdivide long frames so a single movement cannot cross a thin wall.
    Point Move(Point pos, float dx, float dz, float height = StandingHeight, bool snap = true) const
    {
        const float length = std::hypot(dx, dz);
        const int steps = std::max(1, int(std::ceil(length / (Radius * .33f))));
        for (int i = 0; i < steps; ++i)
        {
            const Point before = pos;
            pos.x += dx / steps;
            pos.z += dz / steps;
            // Only grounded movement can step over an obstacle below Step.
            const float bottom = pos.y + (snap ? Step : 0.f);
            const float top = pos.y + height;
            for (const auto& t : surfaces)
            {
                if (t.walkable || t.high.y <= bottom || t.low.y >= top ||
                    pos.x < t.low.x - Radius || pos.x > t.high.x + Radius ||
                    pos.z < t.low.z - Radius || pos.z > t.high.z + Radius)
                    continue;
                Slide(pos, before, t, bottom, top);
            }
            if (snap)
                Ground(pos);
        }
        return pos;
    }
};
