#pragma once

#include "MeshBuffer.h"
#include "FollowCollision.h"
#include <directxmath/include/DirectXCollision.h>
#include <algorithm>

// One Linux render pass tests the camera arm against the same opaque
// triangles submitted for drawing. No scene or buffer pointers survive it.
struct FollowCamera
{
    static constexpr float Distance = 4.f;
    DirectX::XMVECTOR focus;
    float distance = Distance;
    //  The opening wire ride uses a wider cinematic arm than normal play.
    float distanceLimit = Distance;
    //  Slide-wire ride: the arm passes through the wire and the hanging
    //  character, so the collision clamp would collapse the eye onto the
    //  player. Keep the authored third-person distance instead.
    bool ignoreCollision = false;
    FollowCollision geometry;
    static inline thread_local FollowCamera* current = nullptr;

    // Cull models outside the reach of the camera using their local bounds.
    bool InRange(const DirectX::XMMATRIX& world, const Vector4f& sphere) const
    {
        using namespace DirectX;
        const XMVECTOR center = XMVector3TransformCoord(XMVectorSet(sphere.x, sphere.y, sphere.z, 1), world);
        const float scale = std::sqrt(std::max({XMVectorGetX(XMVector3LengthSq(world.r[0])),
            XMVectorGetX(XMVector3LengthSq(world.r[1])), XMVectorGetX(XMVector3LengthSq(world.r[2]))}));
        const float reach = distanceLimit + .4f + sphere.a * scale;
        return sphere.a <= 0 || XMVectorGetX(XMVector3LengthSq(center - focus)) <= reach * reach;
    }

    // Leave a margin between the eye and the nearest wall on the camera arm.
    void ClipTriangle(DirectX::FXMVECTOR origin, DirectX::FXMVECTOR direction,
                      DirectX::FXMVECTOR a, DirectX::GXMVECTOR b, DirectX::HXMVECTOR c)
    {
        float hit;
        if (DirectX::TriangleTests::Intersects(origin, direction, a, b, c, hit) && hit > 0.f)
            distance = std::min(distance, std::max(.05f, hit - .18f));
    }

    // Check the eye and near-plane corners against both sides of the mesh.
    float Clearance(const DirectX::XMMATRIX& basis)
    {
        using namespace DirectX;
        distance = distanceLimit;
        if (ignoreCollision)
            return distance;
        const auto direction = -basis.r[2];
        const auto right = basis.r[0] * .12f, up = basis.r[1] * .08f;
        const XMVECTOR origins[] = {focus, focus + right + up, focus + right - up,
                                    focus - right + up, focus - right - up};
        for (const auto& t : geometry.surfaces)
        {
            const auto a = XMLoadFloat3(t.p), b = XMLoadFloat3(t.p + 1), c = XMLoadFloat3(t.p + 2);
            for (const auto& origin : origins)
                ClipTriangle(origin, direction, a, b, c);
        }
        return distance;
    }

    // Prefer the requested heading. In tight corners try looking along
    // the wall before resorting to a steep overhead view. Only adjust the
    // rendered view so the orbit recovers as soon as there is space.
    DirectX::XMMATRIX Resolve(DirectX::XMMATRIX basis)
    {
        using namespace DirectX;
        auto best = basis;
        float reach = Clearance(basis);
        if (reach < 1.65f)
        {
            const auto flat = XMVector3Normalize(XMVectorSetY(basis.r[2], 0));
            const auto tryAngle = [&](float yaw, float pitch) {
                const auto heading = flat * std::cos(yaw) + basis.r[0] * std::sin(yaw);
                const auto forward = heading * std::cos(pitch) + XMVectorSet(0, -std::sin(pitch), 0, 0);
                const auto candidate = XMMatrixTranspose(XMMatrixLookToLH(
                    XMVectorZero(), forward, XMVectorSet(0, 1, 0, 0)));
                const float available = Clearance(candidate);
                if (available > reach)
                {
                    best = candidate;
                    reach = available;
                }
            };
            tryAngle(0, .75f);
            for (float yaw : {XM_PIDIV4, XM_PIDIV2})
            {
                if (reach >= 2.25f)
                    break;
                tryAngle(yaw, .42f);
                tryAngle(-yaw, .42f);
            }
            if (reach < 1.65f)
            {
                tryAngle(0, 1.18f);
                tryAngle(0, 1.49f);
            }
        }
        distance = reach;
        best.r[3] = focus - best.r[2] * reach;
        return best;
    }

    // Collect indexed lists and strips for the camera and next movement pass.
    void Clip(const MeshBuffer& mesh, const DirectX::XMMATRIX& transform)
    {
        using namespace DirectX;
        const auto* vb = mesh.GetVertexBuffer();
        const auto* ib = mesh.GetIndexBuffer();
        if (!vb || !ib || !vb->m_BufferPtr || !ib->m_BufferPtr ||
            vb->m_Stride < 12 || (ib->m_PrimitiveTypeIndex != 0 && ib->m_PrimitiveTypeIndex != 1))
            return;

        const auto* indices = reinterpret_cast<const uint16_t*>(ib->m_BufferPtr);
        auto vertex = [vb, &transform](unsigned i) {
            const auto point = XMLoadFloat3(reinterpret_cast<const XMFLOAT3*>(vb->m_BufferPtr + i * vb->m_Stride));
            return XMVector3TransformCoord(point, transform);
        };
        const unsigned step = ib->m_PrimitiveTypeIndex == 0 ? 1 : 3;
        for (unsigned i = 2; i < ib->m_TotalIndicies; i += step)
        {
            const unsigned a = indices[i - 2], b = indices[i - 1], c = indices[i];
            if (a == b || a == c || b == c || std::max({ a, b, c }) >= vb->m_InitialVerticiesCapacity)
                continue;
            geometry.Add(vertex(a), vertex(b), vertex(c), focus, Distance + .4f);
        }
    }
};
