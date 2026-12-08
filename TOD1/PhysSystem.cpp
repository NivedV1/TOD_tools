#include "PhysSystem.h"
#include "Wind.h"
#include <cmath>

namespace
{
    //  Wind::m_Pos is protected and Wind.h is outside this task's scope. It is the
    //  first member of Wind, directly after the Node base subobject, so it can be
    //  addressed through the object layout.
    const Vector4f& GetWindPosition(const int index)
    {
        static_assert(sizeof(Vector4f) == 16, "Vector4f must stay tightly packed");

        const char* wind = reinterpret_cast<const char*>(Wind::Instance);
        return *reinterpret_cast<const Vector4f*>(wind + sizeof(Node) + index * sizeof(Vector4f));
    }
}

PhysSystem::PhysSystem(const unsigned int listsize, Cloth* clothptr, const unsigned char iterations)
{
    MESSAGE_CLASS_CREATED(PhysSystem);

    m_List_1.resize(listsize);
    m_VerticesList.resize(listsize);
    m_RestLength.resize(listsize);
    m_List_4.resize(listsize);

    m_Cloth = clothptr;
    m_GravityVec = { 0, -9.8199997, 0, 0 };

    Wind::CreationTime = 345987156;
    Wind::LastUpdateTime = 345987156;   //  NOTE: no idea what these are.

    m_NumIterations = 1;
    m_Damping = 0.0099999998;
    m_Weight = 1;
    m_WindInfluence = 10;
    field_60 = 0.039999999;

    m_NumIterations = iterations;
    m_UseNormals = (iterations & 1) != 0;
}

PhysSystem::~PhysSystem()
{
    MESSAGE_CLASS_DESTROYED(PhysSystem);
}

void PhysSystem::SetVertexPos(const unsigned int vertexindex, const Vector4f& pos)
{
    m_List_1[vertexindex] = pos;
    m_VerticesList[vertexindex].m_Position = pos;
    m_VerticesList[vertexindex].m_Normal = {};
    m_VerticesList[vertexindex].m_Orientation = { 1, 0, 0, 0 };

    m_VerticesList[vertexindex].field_30 = -1;
    m_VerticesList[vertexindex].field_32 = -1;
}

void PhysSystem::SetNormalPos(const unsigned int vertexindex, const Vector4f& norm)
{
    m_VerticesList[vertexindex].m_Normal = norm;
}

bool PhysSystem::Update(const float timePassed)
{
    if (field_60 < 0.0299f)
    {
        field_60 += timePassed;
        return false;
    }
    else
    {
        AccountWindAndGravity();
        AccountForDamping(field_60);

        _930D30();
        _930FA0();

        field_60 = timePassed;

        return true;
    }
}

//  @9304F0
void PhysSystem::AccountWindAndGravity()
{
    //  Pick a wind direction from the 20-entry table using a position based
    //  triangle-wave hash. The hash is sampled at the first pinned vertex.
    int windIndex = 0;
    if (!m_List_4.empty())
    {
        const Vector4f& position = m_List_1[m_List_4[0].field_0];

        const float scaledX = fabsf(position.x * 0.05f);
        const float scaledZ = fabsf(position.z * 0.05f);

        const float waveZ = fabsf((float)(int)(scaledZ + 0.5f) - scaledZ) * 4.0f - 1.0f;
        const float waveX = fabsf((float)(int)(scaledX + 0.5f) - scaledX) * 4.0f - 1.0f;

        windIndex = (int)((waveZ * waveX + 0.99f) * 10.0f);
    }

    Vector4f wind = {};
    if (Wind::Instance)
    {
        const float invWeight = 1.0f / m_Weight;
        const Vector4f& windPosition = GetWindPosition(windIndex);

        wind.x = windPosition.x * invWeight * m_WindInfluence;
        wind.y = windPosition.y * invWeight * m_WindInfluence;
        wind.z = windPosition.z * invWeight * m_WindInfluence;
    }

    if (m_UseNormals)
    {
        for (unsigned int i = 0; i < m_VerticesList.size(); ++i)
        {
            Vertex& vertex = m_VerticesList[i];

            //  Project the wind onto the vertex normal so only the part of the
            //  wind hitting the surface moves the vertex.
            const float dot = vertex.m_Normal.x * wind.x
                            + vertex.m_Normal.y * wind.y
                            + vertex.m_Normal.z * wind.z;

            vertex.m_Orientation.x += vertex.m_Normal.x * dot + m_GravityVec.x * m_Weight;
            vertex.m_Orientation.y += vertex.m_Normal.y * dot + m_GravityVec.y * m_Weight;
            vertex.m_Orientation.z += vertex.m_Normal.z * dot + m_GravityVec.z * m_Weight;
        }
    }
    else
    {
        for (unsigned int i = 0; i < m_VerticesList.size(); ++i)
        {
            Vertex& vertex = m_VerticesList[i];

            vertex.m_Orientation.x += wind.x + m_GravityVec.x * m_Weight;
            vertex.m_Orientation.y += wind.y + m_GravityVec.y * m_Weight;
            vertex.m_Orientation.z += wind.z + m_GravityVec.z * m_Weight;
        }
    }
}

//  @930990
void PhysSystem::AccountForDamping(const float timePassed)
{
    const float damping = 1.0f - m_Damping;

    for (unsigned int i = 0; i < m_VerticesList.size(); ++i)
    {
        Vertex& vertex = m_VerticesList[i];

        const Vector4f position = m_List_1[i];

        //  Orientation is a Quaternion stored as w, x, y, z. The native code reads
        //  the raw four floats and uses the first three as a vector.
        const float orientation0 = vertex.m_Orientation.w;
        const float orientation1 = vertex.m_Orientation.x;
        const float orientation2 = vertex.m_Orientation.y;

        m_List_1[i].x = position.x + (orientation0 * timePassed * timePassed + (position.x - orientation0) * damping);
        m_List_1[i].y = position.y + (orientation1 * timePassed * timePassed + (position.y - orientation1) * damping);
        m_List_1[i].z = position.z + (orientation2 * timePassed * timePassed + (position.z - orientation2) * damping);

        vertex.m_Position = position;
        vertex.m_Orientation = {};
    }
}

//  @930D30
void PhysSystem::_930D30()
{
    DirectX::XMMATRIX worldMatrix;
    m_Cloth->GetWorldMatrix(worldMatrix);

    for (int iteration = 0; iteration < m_NumIterations; ++iteration)
    {
        //  Relax every rest-length constraint.
        for (unsigned int i = 0; i < m_RestLength.size(); ++i)
        {
            const RestLengthList& restLength = m_RestLength[i];

            const unsigned int indexA = restLength.field_0 & 0xFFFF;
            const unsigned int indexB = restLength.field_0 >> 16;

            Vector4f& vertexA = m_List_1[indexA];
            Vector4f& vertexB = m_List_1[indexB];

            const float deltaX = vertexB.x - vertexA.x;
            const float deltaY = vertexB.y - vertexA.y;
            const float deltaZ = vertexB.z - vertexA.z;

            const float distanceSquared = deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ;
            const float factor = restLength.m_RestLengthSquared / (distanceSquared + restLength.m_RestLengthSquared) - 0.5f;

            const float correctionX = deltaX * factor;
            const float correctionY = deltaY * factor;
            const float correctionZ = deltaZ * factor;

            vertexA.x -= correctionX;
            vertexA.y -= correctionY;
            vertexA.z -= correctionZ;

            vertexB.x += correctionX;
            vertexB.y += correctionY;
            vertexB.z += correctionZ;
        }

        //  Pinned vertices are driven by the cloth's world transform.
        for (unsigned int i = 0; i < m_List_4.size(); ++i)
        {
            const List4& pinned = m_List_4[i];

            const DirectX::XMVECTOR localPosition = DirectX::XMVectorSet(
                reinterpret_cast<const float&>(pinned.field_4),
                reinterpret_cast<const float&>(pinned.field_8),
                reinterpret_cast<const float&>(pinned.field_C),
                1.0f);

            const DirectX::XMVECTOR worldPosition = DirectX::XMVector4Transform(localPosition, worldMatrix);

            Vector4f position;
            position.x = XMVectorComp(worldPosition, 0);
            position.y = XMVectorComp(worldPosition, 1);
            position.z = XMVectorComp(worldPosition, 2);
            position.a = reinterpret_cast<const float&>(pinned.field_10);

            m_List_1[pinned.field_0] = position;
        }
    }
}

//  @930FA0
void PhysSystem::_930FA0()
{
    for (unsigned int i = 0; i < m_VerticesList.size(); ++i)
    {
        Vertex& vertex = m_VerticesList[i];

        if (vertex.field_30 == -1 || vertex.field_32 == -1)
        {
            vertex.m_Normal = {};
        }
        else
        {
            const Vector4f& position = m_List_1[i];
            const Vector4f& position1 = m_List_1[vertex.field_32];
            const Vector4f& position2 = m_List_1[vertex.field_30];

            const float edge1X = position1.x - position.x;
            const float edge1Y = position1.y - position.y;
            const float edge1Z = position1.z - position.z;

            const float edge2X = position2.x - position.x;
            const float edge2Y = position2.y - position.y;
            const float edge2Z = position2.z - position.z;

            vertex.m_Normal.x = edge2Y * edge1Z - edge2Z * edge1Y;
            vertex.m_Normal.y = edge2Z * edge1X - edge2X * edge1Z;
            vertex.m_Normal.z = edge2X * edge1Y - edge2Y * edge1X;
        }

        const float lengthSquared = vertex.m_Normal.x * vertex.m_Normal.x
                                  + vertex.m_Normal.y * vertex.m_Normal.y
                                  + vertex.m_Normal.z * vertex.m_Normal.z;

        if (lengthSquared == 0.0f)
        {
            //  Degenerate normal: inherit the previous vertex's normal.
            if (i > 0)
                vertex.m_Normal = m_VerticesList[i - 1].m_Normal;
        }
        else
        {
            const float invLength = 1.0f / sqrtf(lengthSquared);

            vertex.m_Normal.x *= invLength;
            vertex.m_Normal.y *= invLength;
            vertex.m_Normal.z *= invLength;
        }
    }
}
