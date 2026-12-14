#pragma once
#include "MemoryManager.h"
#include "Types.h"
#include <vector>

class Entity;
class Node;
class NodeMatrix;
class CollisionProbe;

class CollisionInfo
{
public:
    Entity         *m_Owner;
    Vector3f        m_Position;
    Orientation     m_Orientation;
    Vector3f        m_SafePosition;
    Vector3f        m_Position_3;
    Orientation     m_SafeOrientation;
    Vector4f        m_Unknown_1;
    std::vector<int>   m_List_1;
    std::vector<CollisionProbe*> m_CollisionProbesList;
    short           field_78;
    short           m_GlobalIndex;

public:
    CollisionInfo(Entity* owner); // @8A2D00
    ~CollisionInfo();   //  @8A2E60

    void            SetListGlobalIndex(const int index);    //  @89FBE0
    void            CommitCollision();  //  @89FC20
    void            RemoveNode(Entity* node); //  @891DB0
    void            AddNode(Entity* node);  //  @8A6410
    void            _8A63E0(); //  @8A63E0 (lazy expanded-index build)
    float*          _8A14C0(float* outMatrix, Node* node, float t); //  @8A14C0 (world matrix builder)
float*              _8A65D0(float* outMatrix, Node* node); //  @8A65D0 (node world matrix / identity)
};

ASSERT_CLASS_SIZE(CollisionInfo, 124);

float* _8A65D0(float* outMatrix, Node* node); //  @8A65D0 (node world matrix / identity)
float* _892970(float* out, NodeMatrix* position); //  @892970 (node-local matrix builder)
