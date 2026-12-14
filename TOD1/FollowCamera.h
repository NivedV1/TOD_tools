#pragma once

#include "MeshBuffer.h"
#include <directxmath/include/DirectXCollision.h>
#include <algorithm>

// One Linux render pass tests the camera arm against the same opaque
// triangles submitted for drawing. No scene or buffer pointers survive it.
struct FollowCamera
{
    static constexpr float Distance = 4.f;
    DirectX::XMVECTOR focus;
    DirectX::XMVECTOR backward;
    float distance = Distance;
    static inline thread_local FollowCamera* current = nullptr;

    // Cull models outside the reach of the camera using their local bounds.
    bool InRange(const DirectX::XMMATRIX& world, const Vector4f& sphere) const
    {
        using namespace DirectX;
        const XMVECTOR center = XMVector3TransformCoord(XMVectorSet(sphere.x, sphere.y, sphere.z, 1), world);
        const float reach = distance + sphere.a;
        return sphere.a <= 0 || XMVectorGetX(XMVector3LengthSq(center - focus)) <= reach * reach;
    }

    // Leave a margin between the eye and the nearest wall on the camera arm.
    void ClipTriangle(DirectX::FXMVECTOR origin, DirectX::FXMVECTOR direction,
                      DirectX::FXMVECTOR a, DirectX::GXMVECTOR b, DirectX::HXMVECTOR c)
    {
        float hit;
        if (DirectX::TriangleTests::Intersects(origin, direction, a, b, c, hit) && hit > 0.f)
            distance = std::min(distance, std::max(.35f, hit - .18f));
    }

    // Test indexed lists and strips in model space, transforming the ray once per mesh.
    void Clip(const MeshBuffer& mesh, const DirectX::XMMATRIX& transform)
    {
        using namespace DirectX;
        const auto* vb = mesh.GetVertexBuffer();
        const auto* ib = mesh.GetIndexBuffer();
        if (!vb || !ib || !vb->m_BufferPtr || !ib->m_BufferPtr ||
            vb->m_Stride < 12 || (ib->m_PrimitiveTypeIndex != 0 && ib->m_PrimitiveTypeIndex != 1))
            return;

        XMVECTOR determinant;
        const auto inverse = XMMatrixInverse(&determinant, transform);
        if (!(std::fabs(XMVectorGetX(determinant)) > 1.e-6f))
            return;
        const auto origin = XMVector3TransformCoord(focus, inverse);
        const auto direction = XMVector3Normalize(XMVector3TransformNormal(backward, inverse));
        const auto* indices = reinterpret_cast<const uint16_t*>(ib->m_BufferPtr);
        auto vertex = [vb](unsigned i) {
            return XMLoadFloat3(reinterpret_cast<const XMFLOAT3*>(vb->m_BufferPtr + i * vb->m_Stride));
        };
        const unsigned step = ib->m_PrimitiveTypeIndex == 0 ? 1 : 3;
        for (unsigned i = 2; i < ib->m_TotalIndicies; i += step)
        {
            const unsigned a = indices[i - 2], b = indices[i - 1], c = indices[i];
            if (a == b || a == c || b == c || std::max({ a, b, c }) >= vb->m_InitialVerticiesCapacity)
                continue;
            ClipTriangle(origin, direction, vertex(a), vertex(b), vertex(c));
        }
    }
};
