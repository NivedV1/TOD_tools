#include "CollisionList.h"
#include <algorithm>
#include "Entity.h"
#include "Scene.h"
#include "BuiltinType.h"
#include "CollisionProbe.h"
#include "Node.h"
#include <cstring>

CollisionInfo::CollisionInfo(Entity* owner)
{
    MESSAGE_CLASS_CREATED(CollisionInfo);

    m_Owner = owner;
    field_78 = 10'000;
    m_GlobalIndex = -1;
    
    Scene::SceneInstance->AddCollisionList(this);

    m_SafePosition = { BuiltinType::ZeroVector.x, BuiltinType::ZeroVector.y, BuiltinType::ZeroVector.z };
    m_Position_3 = { BuiltinType::ZeroVector.x, BuiltinType::ZeroVector.y, BuiltinType::ZeroVector.z };
    m_SafeOrientation = BuiltinType::Orient;
    m_Unknown_1 = (Vector4f)BuiltinType::Orient;
}

CollisionInfo::~CollisionInfo()
{
    MESSAGE_CLASS_DESTROYED(CollisionInfo);

    Scene::SceneInstance->RemoveCollisionList(this);
}

void CollisionInfo::SetListGlobalIndex(const int index)
{
    m_GlobalIndex = index;
}

void CollisionInfo::CommitCollision()
{
    DirectX::XMMATRIX mat;
    ((Node*)m_Owner)->GetWorldMatrix(mat);

    m_SafePosition = *(Vector3f*)&mat.r[3];
    DirectX::XMVECTOR rotvec = DirectX::XMQuaternionRotationMatrix(mat);
    m_SafeOrientation = *(Orientation*)&rotvec;

    Scene::SceneInstance->_894810((field_78 * 2) >> 17, 0);
}

void CollisionInfo::RemoveNode(Entity* node)
{
    std::vector<CollisionProbe*>::iterator it = std::find(m_CollisionProbesList.begin(), m_CollisionProbesList.end(), node);
#ifdef INCLUDE_FIXES
    if (it == m_CollisionProbesList.end())
    {
        debug("RemoveNode failed! Node %x not found!\n", node);
        return;
    }
#endif
    m_CollisionProbesList.erase(it);
}

void CollisionInfo::AddNode(Entity* node)
{
    if (!node)
        return;

    m_CollisionProbesList.push_back((CollisionProbe*)node);
}//  Purpose: lazily (re)builds a CollisionInfo's expanded node index: clears
//  the list count, refills it from the owner node's quad-tree subtree via
//  _8A6360, then clears the packed rebuild-dirty sign bit so later queries
//  skip the rebuild. Called by the query builder @8C67A0 when the dword at
//  CollisionInfo+0x78 is negative. Operates on m_List_1 (native container
//  @+0x58) and the dirty flag in the dword @+0x78.
//  Home: CollisionList.cpp. Decl (CollisionList.h): void _8A63E0(); // @8A63E0
void CollisionInfo::_8A63E0()
{
	m_List_1.clear(); //  native: count word @+0x5C = 0

	//  Native dereferences m_Owner (+0x00) unchecked and reads its quad
	//  tree at Node+0x30; the null guard is port-side.
	Node* const owner = (Node*)m_Owner;
	if (owner && owner->m_QuadTree)
		owner->m_QuadTree->_8A6360(m_List_1);

	//  Native: dword @+0x78 &= 0x7fffffff. That dword packs {field_78 low
	//  short, list-global-index high short}; bit31 is bit15 of the high
	//  short, so this clears exactly the dirty sign bit.
	m_GlobalIndex = (short)(m_GlobalIndex & 0x7fff);
}

//  Purpose: build the row-major 4x4 world matrix of a contact node
//  relative to its collision owner (@8A14C0, CollisionInfo method).
//  Starts from this CollisionInfo's safe position/orientation
//  (m_SafePosition/m_SafeOrientation at +0x20/+0x38); when t != -1 the
//  position is lerped toward m_Position_3 (+0x2C) and the orientation
//  slerped toward m_Unknown_1-as-quaternion (+0x48) via @46C070.
//  Then every ancestor Node from `node` up to -- excluding -- this
//  CollisionInfo's owner (the loop sentinel at +0x00, compared against
//  the m_Parent chain at +0x40) whose m_Position (+0x3C) is owned by
//  that node contributes its local matrix (@8A65D0), accumulated as
//  acc = acc * nodeMatrix; finally out = acc * M, where M is the
//  safe quat's rotation with indices 12..14 = position, M[15] = 1.
//  Called by the contact fixup @8C5660 for both contact-record nodes
//  (t = -1 there) to express each surface's space for the basis
//  transpose @4684E0 that follows.  Returns outMatrix (native EAX).
//  Native dereferences the parent chain unchecked; preserved as-is.
float* CollisionInfo::_8A14C0(float* outMatrix, Node* node, const float t)
{
	float position[3] = { m_SafePosition.x, m_SafePosition.y, m_SafePosition.z };
	float orientation[4];	//  memory order x,y,z,w (see Orientation note in Node.cpp)
	memcpy(orientation, &m_SafeOrientation, sizeof(orientation));

	if (t != -1.0f)
	{
		const float targetPosition[3] = { m_Position_3.x, m_Position_3.y, m_Position_3.z };
		for (int i = 0; i < 3; ++i)
			position[i] = (targetPosition[i] - position[i]) * t + position[i];

		float targetOrientation[4];
		memcpy(targetOrientation, &m_Unknown_1, sizeof(targetOrientation));
		const DirectX::XMVECTOR slerped = DirectX::XMQuaternionSlerp(
			*(const DirectX::XMVECTOR*)orientation,
			*(const DirectX::XMVECTOR*)targetOrientation, t);	//  @46C070
		memcpy(orientation, &slerped, sizeof(orientation));
	}

	float accumulated[16] = { 1.0f, 0.0f, 0.0f, 0.0f,
	                          0.0f, 1.0f, 0.0f, 0.0f,
	                          0.0f, 0.0f, 1.0f, 0.0f,
	                          0.0f, 0.0f, 0.0f, 1.0f };
	for (Node* current = node; current != (Node*)m_Owner; current = current->m_Parent)
	{
		if (current->m_Position && current->m_Position->m_Owner == current)
		{
			float nodeMatrix[16];
			::_8A65D0(nodeMatrix, current);	//  @8A65D0 (ECX = current natively)

			float combined[16];
			for (int row = 0; row < 4; ++row)
				for (int col = 0; col < 4; ++col)
				{
					float sum = 0.0f;
					for (int k = 0; k < 4; ++k)
						sum += accumulated[row * 4 + k] * nodeMatrix[k * 4 + col];
					combined[row * 4 + col] = sum;
				}
			memcpy(accumulated, combined, sizeof(accumulated));
		}
	}

	const float x = orientation[0];
	const float y = orientation[1];
	const float z = orientation[2];
	const float w = orientation[3];
	const float matrix[16] = {
		1.0f - 2.0f * (y * y + z * z), 2.0f * (x * y - w * z), 2.0f * (x * z + w * y), 0.0f,
		2.0f * (x * y + w * z),       1.0f - 2.0f * (x * x + z * z), 2.0f * (y * z - w * x), 0.0f,
		2.0f * (x * z - w * y),       2.0f * (y * z + w * x),       1.0f - 2.0f * (x * x + y * y), 0.0f,
		position[0],                  position[1],                  position[2],             1.0f };

	for (int row = 0; row < 4; ++row)
		for (int col = 0; col < 4; ++col)
		{
			float sum = 0.0f;
			for (int k = 0; k < 4; ++k)
				sum += accumulated[row * 4 + k] * matrix[k * 4 + col];
			outMatrix[row * 4 + col] = sum;
		}

	return outMatrix;
}

//  Purpose: write a node's local 4x4 matrix to out -- the per-ancestor step
//  of CollisionInfo::_8A14C0 (batch13), which accumulates this matrix for
//  every ancestor between the contact node and the collision owner. When
//  the node has no NodeMatrix, or the matrix is owned by a different node
//  (shared/polled position), the 4x4 identity (@A0AD38, verified floats
//  {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}) is copied out instead; otherwise
//  the owned NodeMatrix builds the matrix from its orientation quaternion
//  and position via @892970 (native ECX = node->m_Position, verified in
//  asm: [node+0x3C] loaded into ecx and held across the call, owner check
//  against [position+0x60]). Returns out on both paths.
//  Home: CollisionList.cpp (free function, ECX = Node natively). Decl
//  (CollisionList.h): float* _8A65D0(float* out, Node* node); // @8A65D0
float* _8A65D0(float* out, Node* node)
{
	if (!node->m_Position || node->m_Position->m_Owner != node)
	{
		const float identity[16] = { 1.0f, 0.0f, 0.0f, 0.0f,
		                             0.0f, 1.0f, 0.0f, 0.0f,
		                             0.0f, 0.0f, 1.0f, 0.0f,
		                             0.0f, 0.0f, 0.0f, 1.0f }; // @A0AD38
		memcpy(out, identity, sizeof(identity));
		return out;
	}
	return _892970(out, node->m_Position); // @892970 (ECX = m_Position natively)
}

	//  Purpose: node-local matrix builder @0x892970 (ECX = NodeMatrix*
	//  position object): converts the position's orientation quaternion
	//  (floats [0..3]) to a transposed 3x3 rotation into out[0..11]
	//  (zero column 3, literal scalar transcription of the native
	//  sequence) and copies m_Position xyz to out[12..14] with out[15]=1.
	//  Called by _8A65D0 when the node's position is owner-consistent.
	//  Home: CollisionList.cpp (next to _8A65D0). Decl (CollisionList.h):
	//  float* _892970(float* out, NodeMatrix* position); // @892970
	float* _892970(float* out, NodeMatrix* position)
	{
		const float* const in = reinterpret_cast<const float*>(position);
		const float c0 = in[0], c1 = in[1], c2 = in[2], c3 = in[3];
		const float x2 = c0 * 2.0f, y2 = c1 * 2.0f, z2 = c2 * 2.0f;
		out[0] = 1.0f - (c2 * z2 + c1 * y2);
		out[1] = c0 * y2 - c3 * z2;
		out[2] = c0 * z2 + c3 * y2;
		out[3] = 0.0f;
		out[4] = c0 * y2 + c3 * z2;
		out[5] = 1.0f - (c2 * z2 + c0 * x2);
		out[6] = c1 * z2 - c3 * x2;
		out[7] = 0.0f;
		out[8] = c0 * z2 - c3 * y2;
		out[9] = c1 * z2 + c3 * x2;
		out[10] = 1.0f - (c1 * y2 + c0 * x2);
		out[11] = 0.0f;
		out[12] = in[4];
		out[13] = in[5];
		out[14] = in[6];
		out[15] = 1.0f;
		return out;
	}

