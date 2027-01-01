//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6715F0, Handler_6691A0 @0x6691A0 (field_60; thread
//    handler for most methods; owns the two list(entity) locals),
//    Handler_66C0E0 @0x66C0E0 (thread handler for methods 0xD7/
//    0x531), Handler_66C1C0 @0x66C1C0 (56-state gated thread driver
//    for methods 0x35F/0x527), states State_669280 (0x13C),
//    State_669550 (0x1DA), State_6695F0 (0x317), State_6698F0
//    (0x31A), State_66A470 (0x1E7), State_66A500 (0x167),
//    State_66A580 (0x168), State_66A5A0 (0xC0), State_66A5C0 (0xC1),
//    State_66A600 (0x530), State_66BE40 (0x1D1), State_66EE70
//    (0x35F), State_66EEA0 (0x527), State_670B10 (0x13A),
//    State_670B30 (0x161), State_670C20 (0x144), State_670C40
//    (0x35F), State_670C70 (0xD7), State_671410 (0x531), plus the
//    unregistered in-range callees Local_66F700 @0x66F700,
//    Local_66F9B0 @0x66F9B0, Local_670A00 @0x670A00 and the
//    out-of-range callee Local_668BA0 @0x668BA0.
//    Counts: 78 members, 19 methods, 19 locals, 22 registered
//    bodies (+4 unregistered local callees ported below).
//
//  Destroyable_Object is the debris/health-bar driver for a
//  breakable prop: it caches its sub-nodes (glare sprites, sensor,
//  health bar, mesh variants, explosion) under params words, tracks
//  a rigid-body shadow/probe setup, and on damage/settling sends
//  direction+orientation packets (script 0xF6) to the cached
//  element for the current damage type (params+0x18).
//  Known approximations (noted inline): a few dense SSE stack-
//  shuffle vector segments are ported at component level; the
//  State_66A600 rand-scale segment and the Handler_66C1C0
//  default-case sin/cos rotate are component-level reconstructions.
class Destroyable_Object : public Scriptbaked
{
public:
	//  Purpose: RigidBody setters via asm shims (RigidBody.h is
	//  not visible inside LoadScripts(); mangled names verified
	//  against RigidBody.cpp.o, master_control_collision_ctrl
	//  precedent). Receivers are RigidBody* words cast to this
	//  class. Shadow::SetAlignRotation @0x668B30 is private in
	//  Shadow.h, reached the same way.
	void SetCollMass_4CEF70(float) asm("_ZN9RigidBody11SetCollMassEf");
	void SetElasticity_4CF080(float) asm("_ZN9RigidBody13SetElasticityEf");
	void SetPositionT_4CF040(const Vector4f&) asm("_ZN9RigidBody12SetPositionTERK7Vector4IfE");
	void SetAlignRotation_668B30(bool) asm("_ZN6Shadow16SetAlignRotationEb");

	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (character_placeholder ParamNode copy).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / 4];
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: read a scalar parameter word at a node's
	//  parameters byteOffset (character_placeholder ParamWord copy).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / 4];
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk);
	//  out zeroed first (HUD_mission PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args)
	//  (Trigger_Condition SendScript869E60 copy).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: AddScriptProperty (@0x869EA0) with null guards;
	//  stores a buffer word(s) as one property on the target node
	//  (Trigger_Condition AddProp869EA0 copy, buffer form).
	static void AddProp869EA0(Node* node, uint32_t propertyIndex, const void* value)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, (const uint32_t*)value);
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node;
	//  the Node-side invalid-target guard applies.
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: native @0x62E110 flag helper (HUD_countdown copy):
	//  bail when Common params[0x88] is set or target null; else
	//  SetFlags((flags & 0xFFE)) on the target node.
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		if (CommonScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: native @0x62E140 flag helper (HUD_mission copy):
	//  bail when target equals CurrentScriptNode params+0x84,
	//  params+0x88 != 0, or target null; else
	//  SetFlags((flags & 0xFFE) | 1) on the target.
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	//  Purpose: native @0x62E180 pair-flag helper (HUD_countdown
	//  copy): when pair[0] is non-null,
	//  SetFlags((flags & 0xFFF) | pair[1]).
	static void Helper_62E180(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: native @0x62E1B0 pair-flag helper (HUD_countdown
	//  copy): when pair[0] non-null,
	//  SetFlags((flags & ~mask) & 0xFFF).
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & ~pair[1]) & 0xFFF));
	}

	//  Purpose: float sine polynomial (@0x465AA0, callee-free
	//  leaf; target_dummy_root Helper_465AA0 copy).
	static float Helper_465AA0(float x)
	{
		int sign = (x < 0.0f) ? -1 : 1;
		const float ax = (x < 0.0f) ? -x : x;
		if (ax > 210828720.0f)
			return 0.0f;
		const float scaled = ax * 0.31830987334251404f + 0.5f;
		const int q = (scaled == scaled) ? (int)scaled : (-2147483647 - 1);
		if (q & 1)
			sign = -sign;
		const float r = ax - (float)q * 3.1415927410125732f;
		if (r > -0.0001726334885461256f && r < 0.0001726334885461256f)
			return (float)sign * r;
		const float r2 = r * r;
		float p = r2 * 2.6019031338364584e-06f;
		p = p - 0.00019807417993433774f;
		p = p * r2;
		p = p + 0.008333025500178337f;
		p = p * r2;
		p = p - 0.16666656732559204f;
		p = p * r2;
		p = p + 1.0f;
		p = p * r;
		return (float)sign * p;
	}

	//  Purpose: float cosine (@0x4659A0): sinf(x + pi/2) via the
	//  sine leaf above (target_dummy_root Helper_4659A0 copy).
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Purpose: build the orientation quaternion for a direction
	//  vector in place in a 7-word message buffer (native helper
	//  @0x629AD0, character_deathpose copy): reads the direction
	//  at buf[4..6], builds an orthonormal basis, forms the
	//  rotation matrix with rows (n2, n1, dir) and converts it to
	//  a quaternion, writing buf[0..3] = (x,y,z,w).
	static void Helper_629AD0(ScriptThread*, float* buf)
	{
		const float vx = buf[4], vy = buf[5], vz = buf[6];
		float cx = 0.0f, cy = -vz, cz = vy;
		float len2 = cx * cx + cy * cy + cz * cz;
		if (len2 < 0.9f)
		{
			cx = vz;
			cy = 0.0f;
			cz = -vx;
			len2 = cx * cx + cy * cy + cz * cz;
		}
		if (len2 != 0.0f)
		{
			const float invLen = 1.0f / sqrtf(len2);
			cx *= invLen;
			cy *= invLen;
			cz *= invLen;
		}
		const float nx = cy * vz - cz * vy;
		const float ny = cz * vx - cx * vz;
		const float nz = cx * vy - cy * vx;
		const float m00 = nx, m01 = ny, m02 = nz;
		const float m10 = cx, m11 = cy, m12 = cz;
		const float m20 = vx, m21 = vy, m22 = vz;
		float qx, qy, qz, qw;
		const float trace = m00 + m11 + m22;
		if (trace > 0.0f)
		{
			const float s = sqrtf(trace + 1.0f);
			const float invS = 0.5f / s;
			qx = (m21 - m12) * invS;
			qy = (m02 - m20) * invS;
			qz = (m10 - m01) * invS;
			qw = 0.5f * s;
		}
		else if (m00 > m11 && m00 > m22)
		{
			const float s = sqrtf(1.0f + m00 - m11 - m22);
			const float invS = 0.5f / s;
			qw = (m21 - m12) * invS;
			qx = 0.5f * s;
			qy = (m01 + m10) * invS;
			qz = (m02 + m20) * invS;
		}
		else if (m11 > m22)
		{
			const float s = sqrtf(1.0f + m11 - m00 - m22);
			const float invS = 0.5f / s;
			qw = (m02 - m20) * invS;
			qx = (m01 + m10) * invS;
			qy = 0.5f * s;
			qz = (m12 + m21) * invS;
		}
		else
		{
			const float s = sqrtf(1.0f + m22 - m00 - m11);
			const float invS = 0.5f / s;
			qw = (m10 - m01) * invS;
			qx = (m02 + m20) * invS;
			qy = (m12 + m21) * invS;
			qz = 0.5f * s;
		}
		buf[0] = qx;
		buf[1] = qy;
		buf[2] = qz;
		buf[3] = qw;
	}

	//  Purpose: element node of a GlobalScriptsArray[65]-typed
	//  list (bird_aictrl ListElement65 copy): elemSize =
	//  *(GlobalScriptsArray[65]+0x24); element =
	//  *(buffer + elemSize*index*4). Null-guarded port-side.
	static Node* ListElement65(Node* listNode, int index)
	{
		if (!listNode || (uintptr_t)listNode < 0x1000000 || index < 0 || !GlobalScriptsArray[65])
			return nullptr;
		const int elemSize = *(int*)((char*)GlobalScriptsArray[65] + 0x24);
		if (elemSize == 0)
			return nullptr;
		auto* list = (std::vector<char>*)(uintptr_t)listNode;
		const size_t stride = (size_t)elemSize * 4;
		if (((size_t)index + 1) * stride > list->size())
			return nullptr;
		return *(Node**)(list->data() + (size_t)index * stride);
	}

	//  Purpose: resolve element `index` of the CacheScriptNode
	//  params+0x3F0 list(entity) (native idiom shared by
	//  Handler_66C1C0/State_66EEA0/Local_66F700): journals 0xDC
	//  on CacheScriptNode then 0x3C on `node`, then reads
	//  *(buffer + elemSize*index*4). Native byte offsets were
	//  index*4 (elemSize 1 for list(entity)).
	static Node* Cache3F0Elem(Node* node, int index)
	{
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xDC);
		if (node)
			node->_86B4B0(0x3C);
		return ListElement65(ParamNode(CacheScriptNode, 0x3F0), index);
	}

	//  Purpose: resolve element `index` of the CacheScriptNode
	//  params+0x3E8 list(entity) (State_6698F0/Local_66F9B0
	//  idiom): journals 0xDA on CacheScriptNode, then reads the
	//  element at elemSize*index*4.
	static Node* Cache3E8Elem(int index)
	{
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xDA);
		return ListElement65(ParamNode(CacheScriptNode, 0x3E8), index);
	}

	//  Purpose: gated pop shared by the Handler_66C1C0 /
	//  Handler_66C0E0 state machines (HUD_countdown GatePop
	//  shape): when a saved callstack ref exists, pop `words`
	//  stack words via PopFromStackAndSetCurrent; -1 ->
	//  release tail (drop `dropWords` stack words, then
	//  PopFromCallstack @0x48E470), 1 -> plain parked return;
	//  otherwise (or no ref) fall through and continue.
	//  Returns false when the caller must return.
	static bool GatePop(ScriptThread* thread, const int words, const int dropWords)
	{
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(words);
			if (result == -1)
			{
				for (int i = 0; i < dropWords; ++i)
					thread->DecrementStackSize();
				thread->PopFromCallstack();
				return false;
			}
			if (result == 1)
				return false;
		}
		return true;
	}

	//  Purpose: find-node + journal + params store segment of
	//  Local_66F9B0 (native repeated idiom): FindNode_Impl(name)
	//  on `node`, journal `journalId` on node, store the found
	//  word to params+byteOffset. Returns false when the thread
	//  gained a saved callstack ref (native bail to exit).
	static bool FindStore(ScriptThread* thread, Node* node, const char* name,
	                      uint32_t journalId, int byteOffset)
	{
		uint32_t* const parameters = node->m_Parameters;
		int findArgs[2] = {0, (int)(uintptr_t)name};
		node->FindNode_Impl(findArgs);
		node->_86B4B0(journalId);
		parameters[byteOffset / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		return !(thread && thread->HasCallStackRef());
	}

	//  Purpose: unregistered callee @0x66F700 (cdecl
	//  (thread, buf7); called by State_670C70 between the
	//  type-7 hit packet build): when params+0x18 != 7 returns.
	//  Resolves Cache params+0x3F0 element 84 into
	//  params+0x10C (journals 0xDC/0x3C); normalizes buf[3..5]
	//  (raw when its squared length is zero), builds the
	//  629AD0 quat packet {buf[0..2],0,dir} under
	//  CommonScriptNode (left set, as native), and triggers
	//  global script 0xF6 on the element with the packet.
	static void Local_66F700(ScriptThread* thread, float* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const parameters = node->m_Parameters;
		if (parameters[0x18 / sizeof(uint32_t)] != 7)
			return;

		Node* const elem = Cache3F0Elem(node, 84);
		parameters[0x10C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)elem;
		if (!elem)
			return;

		float dirX = buf[3], dirY = buf[4], dirZ = buf[5];
		const float len2 = dirX * dirX + dirY * dirY + dirZ * dirZ;
		if (len2 != 0.0f)
		{
			const float invLen = 1.0f / sqrtf(len2);
			dirX *= invLen;
			dirY *= invLen;
			dirZ *= invLen;
		}

		float packet[7] = {buf[0], buf[1], buf[2], 0.0f, dirX, dirY, dirZ};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_629AD0(thread, packet);
		elem->TriggerGlobalScript(0xF6, packet);
	}

	//  Purpose: unregistered callee @0x66F9B0 (cdecl
	//  (thread, outFlag); called by State_670B10): resolves the
	//  destroyable's sub-nodes by name into params (glare
	//  vertical/horizontal, Special_Pivot_01 with
	//  SetTraverseDistance(100), AICtrl/MoveCtrl/Sensor/
	//  Health Bar Sprite, scene GameCamera/SoundCtrl/
	//  TargetCtrl/FireLight, scene Combo_Input_Ctrl,
	//  InterestPoint), flags the InterestPoint node with
	//  Helper_62E180(2) under CommonScriptNode, zeroes
	//  params+0xBC and copies params+0x120.. to +0xD4.., then
	//  copies the Cache params+0x3E8 element's properties
	//  (indexed by params+0x18) into params with the native
	//  journal pairs (float-adds for the 0x191..0x1320 block,
	//  verbatim words for 0x12DC..0x1304), branches on the
	//  node's script name ("ExpBarrel" under "Resources" ->
	//  Damaged_mesh/Debris/Default_mesh/Explosion mesh swaps
	//  with SetPos/SetParent/SetFlags, else CM +
	//  Replace_Model flag-off), and finishes by setting the
	//  params+0x34 rigid body's elasticity 0.5, journaling
	//  5/7/0xA onto its params+0x34/+0x3C/+0x48 from
	//  params+0xFC/+0x104/+0x108, SetCollMass from
	//  params+0x100, and *outFlag = 1. A saved callstack ref
	//  bails after each segment; a null required node
	//  (AICtrl/MoveCtrl/GameCamera/SoundCtrl/cache element)
	//  writes *outFlag = 0 and returns. Native exit calls
	//  ReleaseMemory(0,0) @0x4778D0 (null free, omitted).
	static void Local_66F9B0(ScriptThread* thread, int* outFlag)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !outFlag)
			return;
		uint32_t* const parameters = node->m_Parameters;

		if (!FindStore(thread, node, "glarespritevertical", 0x11, 0x58))
			return;
		if (!FindStore(thread, node, "glarespritehorizontal", 0x12, 0x5C))
			return;
		node->SetTraverseDistance(100.0f);
		if (thread->HasCallStackRef())
			return;
		if (!FindStore(thread, node, "Special_Pivot_01", 0x13, 0x60))
			return;
		if (!FindStore(thread, node, "AICtrl", 0x07, 0x30))
			return;
		if (parameters[0x30 / sizeof(uint32_t)] == 0)
		{
			*outFlag = 0;
			return;
		}
		if (!FindStore(thread, node, "MoveCtrl", 0x08, 0x34))
			return;
		if (parameters[0x34 / sizeof(uint32_t)] == 0)
		{
			*outFlag = 0;
			return;
		}
		if (!FindStore(thread, node, "Sensor", 0x09, 0x38))
			return;
		if (!FindStore(thread, node, "Health Bar Sprite", 0x0A, 0x3C))
			return;

		{
			Node* const scene = node->GetScene();
			int findArgs[2] = {0, (int)(uintptr_t)"GameCamera"};
			if (scene)
				scene->FindNode_Impl(findArgs);
			node->_86B4B0(0x0D);
			parameters[0x48 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
				return;
		}
		if (parameters[0x48 / sizeof(uint32_t)] == 0)
		{
			*outFlag = 0;
			return;
		}
		if (!FindStore(thread, node, "SoundCtrl", 0x0E, 0x4C))
			return;
		if (parameters[0x4C / sizeof(uint32_t)] == 0)
		{
			*outFlag = 0;
			return;
		}
		if (!FindStore(thread, node, "TargetCtrl", 0x06, 0x2C))
			return;
		if (!FindStore(thread, node, "FireLight", 0x10, 0x54))
			return;

		{
			Node* const scene = node->GetScene();
			int findArgs[2] = {0, (int)(uintptr_t)"Combo_Input_Ctrl"};
			if (scene)
				scene->FindNode_Impl(findArgs);
			node->_86B4B0(0x15);
			parameters[0x68 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
				return;
		}
		if (!FindStore(thread, node, "InterestPoint", 0x4B, 0x148))
			return;

		{
			uint32_t pair[2] = {parameters[0x148 / sizeof(uint32_t)], 2};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(thread, pair);
			if (thread->HasCallStackRef())
				return;
		}

		node->_86B4B0(0x2A);
		node->_86B4B0(0x30);
		*(float*)&parameters[0xBC / sizeof(uint32_t)] = 0.0f;
		for (int i = 0; i < 3; ++i)
			parameters[(0xD4 + i * 4) / sizeof(uint32_t)] =
				parameters[(0x120 + i * 4) / sizeof(uint32_t)];

		Node* const elem = Cache3E8Elem((int)parameters[0x18 / sizeof(uint32_t)]);
		if (!elem)
		{
			*outFlag = 0;
			return;
		}

		//  Property copy loop (native journal/get/store pairs).
		{
			struct FloatAdd { uint32_t prop; uint32_t journal; int dst; int src; };
			static const FloatAdd floatAdds[] = {
				{0x191, 0x3D, 0x110, 0xB4}, {0x619, 0x3E, 0x114, 0xB8},
				{0x94B, 0x3F, 0x118, 0xC0}, {0x94C, 0x40, 0x11C, 0xC4},
				{0x131E, 0x41, 0x120, 0xC8}, {0x131F, 0x42, 0x124, 0xCC},
				{0x1320, 0x43, 0x128, 0xD0},
			};
			for (const FloatAdd& entry : floatAdds)
			{
				float value = 0.0f;
				elem->GetScriptEntityPropertyValue(entry.prop, (uint8_t*)&value);
				node->_86B4B0(entry.journal);
				*(float*)&parameters[entry.dst / sizeof(uint32_t)] =
					*(const float*)&parameters[entry.src / sizeof(uint32_t)] + value;
			}
		}
		{
			struct WordCopy { uint32_t prop; uint32_t journal; int dst; };
			static const WordCopy wordCopies[] = {
				{0x12DC, 0x19, 0x78}, {0xAB9, 0x1A, 0x7C}, {0xABA, 0x1B, 0x80},
				{0x130E, 0x1C, 0x84},
			};
			for (const WordCopy& entry : wordCopies)
			{
				uint32_t word = 0;
				elem->GetScriptEntityPropertyValue(entry.prop, (uint8_t*)&word);
				node->_86B4B0(entry.journal);
				parameters[entry.dst / sizeof(uint32_t)] = word;
			}
		}
		{
			struct FloatAdd { uint32_t prop; uint32_t journal; int dst; int src; };
			static const FloatAdd floatAdds[] = {
				{0x12E4, 0x38, 0xFC, 0xEC}, {0x131C, 0x39, 0x100, 0xF0},
				{0x12E5, 0x3A, 0x104, 0xF4}, {0x12E7, 0x3B, 0x108, 0xF8},
			};
			for (const FloatAdd& entry : floatAdds)
			{
				float value = 0.0f;
				elem->GetScriptEntityPropertyValue(entry.prop, (uint8_t*)&value);
				node->_86B4B0(entry.journal);
				*(float*)&parameters[entry.dst / sizeof(uint32_t)] =
					*(const float*)&parameters[entry.src / sizeof(uint32_t)] + value;
			}
		}
		{
			struct WordCopy { uint32_t prop; uint32_t journal; int dst; };
			static const WordCopy wordCopies[] = {
				{0x12EF, 0x1D, 0x88}, {0x1300, 0x1E, 0x8C}, {0x130F, 0x1F, 0x90},
				{0x12EB, 0x20, 0x94}, {0x1303, 0x21, 0x98}, {0x1305, 0x22, 0x9C},
				{0x12FC, 0x23, 0xA0}, {0x12FD, 0x24, 0xA4}, {0x12FE, 0x25, 0xA8},
			};
			uint32_t lastWord = 0;
			for (const WordCopy& entry : wordCopies)
			{
				uint32_t word = 0;
				elem->GetScriptEntityPropertyValue(entry.prop, (uint8_t*)&word);
				node->_86B4B0(entry.journal);
				parameters[entry.dst / sizeof(uint32_t)] = word;
				lastWord = word;
			}
			float scale = 0.0f;
			elem->GetScriptEntityPropertyValue(0x12ED, (uint8_t*)&scale);
			node->_86B4B0(0x27);
			*(float*)&parameters[0xB0 / sizeof(uint32_t)] = scale;
			node->_86B4B0(0x26);
			parameters[0xAC / sizeof(uint32_t)] = lastWord;
		}

		//  Script-name branch: ExpBarrel under Resources takes
		//  the mesh-swap path; everything else takes CM path.
		{
			Node* const scriptEnt = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			const char* const scriptName = scriptEnt ? scriptEnt->GetName() : nullptr;
			bool barrelPath = false;
			if (scriptName && std::strcmp(scriptName, "ExpBarrel") == 0)
			{
				Node* const crName = scriptEnt ? (Node*)(uintptr_t)*(const uint32_t*)((const char*)scriptEnt + 0x40) : nullptr;
				const char* const crText = crName ? crName->GetName() : nullptr;
				barrelPath = crText && std::strcmp(crText, "Resources") == 0;
			}

			if (!barrelPath)
			{
				node->_86B4B0(0x33);
				parameters[0xE8 / sizeof(uint32_t)] = 1;
				if (!FindStore(thread, node, "CM", 0x48, 0x13C))
					return;
				node->_86B4B0(0x44);
				parameters[0x12C / sizeof(uint32_t)] = 0;
				node->_86B4B0(0x46);
				parameters[0x134 / sizeof(uint32_t)] =
					parameters[0x13C / sizeof(uint32_t)];
				if (parameters[0x13C / sizeof(uint32_t)] != 0)
				{
					node->_86B4B0(0x47);
					parameters[0x138 / sizeof(uint32_t)] =
						parameters[0x134 / sizeof(uint32_t)];
				}
				if (!FindStore(thread, node, "Replace_Model", 0x49, 0x140))
					return;
				if (parameters[0x140 / sizeof(uint32_t)] != 0)
				{
					int slot = (int)parameters[0x140 / sizeof(uint32_t)];
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot);
					if (thread->HasCallStackRef())
						return;
				}
			}
			else
			{
				if (!FindStore(thread, node, "Damaged_mesh", 0x44, 0x12C))
					return;
				Node* const damaged = ParamNode(node, 0x12C);
				if (damaged)
				{
					node->_86B4B0(0x44);
					Node* const child =
						(Node*)(uintptr_t)*(const uint32_t*)((const char*)damaged + 0x44);
					parameters[0x12C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)child;
					Node* const cmNode = ParamNode(node, 0x13C);
					if (child && cmNode)
					{
						Vector4f childPos, cmPos;
						child->GetPos(childPos);
						cmNode->GetPos(cmPos);
						child->SetPos(Vector4f(childPos.x - cmPos.x,
						                      childPos.y - cmPos.y,
						                      childPos.z - cmPos.z, 0.0f));
					}
					if (child)
						child->SetFlags((int)((child->m_Flags.m_Flags & 0xFFF) + 1));
				}
				if (!FindStore(thread, node, "Debris", 0x45, 0x130))
					return;
				Node* const debris = ParamNode(node, 0x130);
				if (debris)
				{
					node->_86B4B0(0x45);
					Node* const child =
						(Node*)(uintptr_t)*(const uint32_t*)((const char*)debris + 0x44);
					parameters[0x130 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)child;
					if (child)
					{
						Node* const cmNode = ParamNode(node, 0x13C);
						if (cmNode)
						{
							Vector4f childPos, cmPos;
							child->GetPos(childPos);
							cmNode->GetPos(cmPos);
							child->SetPos(Vector4f(childPos.x - cmPos.x,
							                      childPos.y - cmPos.y,
							                      childPos.z - cmPos.z, 0.0f));
							if (*(const uint32_t*)((const char*)child + 0x40) != 0)
								child->SetParent(cmNode);
						}
						child->SetFlags((int)((child->m_Flags.m_Flags & 0xFFF) + 1));
					}
				}
				if (!FindStore(thread, node, "Default_mesh", 0x46, 0x134))
					return;
				Node* const defaultMesh = ParamNode(node, 0x134);
				if (defaultMesh)
				{
					node->_86B4B0(0x47);
					Node* const child =
						(Node*)(uintptr_t)*(const uint32_t*)((const char*)defaultMesh + 0x44);
					parameters[0x134 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)child;
					parameters[0x138 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)child;
					Node* const cmNode = ParamNode(node, 0x13C);
					if (child && cmNode)
					{
						Vector4f childPos, cmPos;
						child->GetPos(childPos);
						cmNode->GetPos(cmPos);
						child->SetPos(Vector4f(childPos.x - cmPos.x,
						                      childPos.y - cmPos.y,
						                      childPos.z - cmPos.z, 0.0f));
						cmNode->SetPos(Vector4f(0.0f, 0.0f, 0.0f, 0.0f));
						child->SetParent(cmNode);
					}
					if (ParamNode(node, 0x12C) && cmNode)
						ParamNode(node, 0x12C)->SetParent(cmNode);
				}
				if (parameters[0x7C / sizeof(uint32_t)] == 0)
				{
					int findArgs[2] = {0, (int)(uintptr_t)"Explosion"};
					node->FindNode_Impl(findArgs);
					if (thread->HasCallStackRef())
						return;
					Node* const explosion = (Node*)(uintptr_t)(uint32_t)findArgs[0];
					if (explosion && (uintptr_t)explosion >= 0x1000000)
						explosion->SetFlags((int)((explosion->m_Flags.m_Flags & 0xFFF) + 1));
				}
			}
		}

		if (Node* const rigid = ParamNode(node, 0x34))
		{
			((Destroyable_Object*)(void*)rigid)->SetElasticity_4CF080(0.5f);
			rigid->_86B4B0(5);
			if (rigid->m_Parameters)
			{
				rigid->m_Parameters[0x34 / sizeof(uint32_t)] =
					parameters[0xFC / sizeof(uint32_t)];
			}
			((Destroyable_Object*)(void*)rigid)->SetCollMass_4CEF70(
				*(const float*)&parameters[0x100 / sizeof(uint32_t)]);
			rigid->_86B4B0(7);
			if (rigid->m_Parameters)
			{
				rigid->m_Parameters[0x3C / sizeof(uint32_t)] =
					parameters[0x104 / sizeof(uint32_t)];
			}
			rigid->_86B4B0(0xA);
			if (rigid->m_Parameters)
			{
				rigid->m_Parameters[0x48 / sizeof(uint32_t)] =
					parameters[0x108 / sizeof(uint32_t)];
			}
		}
		*outFlag = 1;
	}

	//  Purpose: unregistered callee @0x670A00 (cdecl
	//  (thread, 0); called by State_670C20): when
	//  params+0x18 == 0, direct-sends -16 to the Cache
	//  params+0x254 node's params+0x40 node with a scratch out
	//  word; otherwise direct-sends -5 to the Cache
	//  params+0x27C node with a scratch out word, then (when
	//  the thread has no saved callstack ref) direct-sends -8
	//  to the Cache params+0x26C node carrying this node.
	//  When the thread ref is still clear and params+0x18 == 0,
	//  resolves Cache params+0x3F0 element 29 into
	//  params+0x10C (journals 0xDC/0x3C) and, when non-null,
	//  TriggerScript(0x48, 0xFA, {node}) on it. Finally, when
	//  params+0x50 is set, TriggerGlobalScript(0x508) on it.
	static void Local_670A00(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;

		int scratch = (int)(uintptr_t)node;
		if (parameters[0x18 / sizeof(uint32_t)] == 0)
		{
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			Node* const target = cache254 ? ParamNode(cache254, 0x40) : nullptr;
			SendScript869E60(target, -16, &scratch);
		}
		else
		{
			SendScript869E60(ParamNode(CacheScriptNode, 0x27C), -5, &scratch);
			if (thread->HasCallStackRef())
				return;
			scratch = (int)(uintptr_t)node;
			SendScript869E60(ParamNode(CacheScriptNode, 0x26C), -8, &scratch);
		}
		if (thread->HasCallStackRef())
			return;

		if (parameters[0x18 / sizeof(uint32_t)] == 0)
		{
			Node* const elem = Cache3F0Elem(node, 29);
			parameters[0x10C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)elem;
			if (elem)
			{
				int buf[1] = {(int)(uintptr_t)node};
				elem->TriggerScript(0x48, 0xFA, (const uint8_t*)buf);
				if (thread->HasCallStackRef())
					return;
			}
		}

		if (Node* const node50 = ParamNode(node, 0x50))
			node50->TriggerGlobalScript(0x508, nullptr);
	}

	//  Purpose: unregistered callee @0x668BA0 (cdecl
	//  (thread, 0); called by State_671410): probe placement
	//  helper. When params+0x18 != 0 returns. Takes the node's
	//  world position, computes dir = worldPos - (0,1,0),
	//  fetches the shared CollisionProbe (@88C790), triggers
	//  0xB8 on it, SetPos's it to the dir/worldPos midpoint *
	//  0.5, zeroes its +0xF0 float, sets its 0xF3 property to
	//  0.5, copies Common params+0xBC into its +0xE8 word,
	//  sends TriggerScript (0x3A,0x3A,{node}), (0x44,0xAE,null)
	//  and (0x47,0xB1,{0,worldPos,-1}) on it. When the
	//  probe's params+0x80 node's flag bit 1 is clear, reads
	//  the probe's closest normal (@496C60); when normal.y >
	//  0.5 reads its contact pos (@91CD80) and direct-sends
	//  -6 to the Cache params+0x254 node's params+0x58 node
	//  with {contactPos, normal, zeroVec, 0.35f, 3, 0}. A
	//  saved callstack ref bails after each step.
	//  Approximation: the (0x47,0xB1) trigger write-back word
	//  check is dropped (port TriggerScript does not write
	//  back through the buffer).
	static void Local_668BA0(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		if (parameters[0x18 / sizeof(uint32_t)] != 0)
			return;

		Vector4f worldPos;
		node->GetWorldPos(worldPos);
		if (thread->HasCallStackRef())
			return;

		const Vector4f dir(worldPos.x, worldPos.y - 1.0f, worldPos.z, 0.0f);

		CollisionProbe* probe = nullptr;
		node->GetSharedProbe(&probe);
		if (thread->HasCallStackRef())
			return;
		if (!probe)
			return;

		probe->TriggerGlobalScript(0xB8, nullptr);
		if (thread->HasCallStackRef())
			return;

		probe->SetPos(Vector4f((dir.x + worldPos.x) * 0.5f,
		                       (dir.y + worldPos.y) * 0.5f,
		                       (dir.z + worldPos.z) * 0.5f, 0.0f));
		*(float*)((char*)probe + 0xF0) = 0.0f;
		if (thread->HasCallStackRef())
			return;

		{
			const float half = 0.5f;
			probe->CallPropertySetter(0xF3, &half);
		}
		if (CommonScriptNode && CommonScriptNode->m_Parameters)
			*(uint32_t*)((char*)probe + 0xE8) =
				CommonScriptNode->m_Parameters[0xBC / sizeof(uint32_t)];
		if (thread->HasCallStackRef())
			return;

		{
			int buf[1] = {(int)(uintptr_t)node};
			probe->TriggerScript(0x3A, 0x3A, (const uint8_t*)buf);
		}
		if (thread->HasCallStackRef())
			return;
		probe->TriggerScript(0x44, 0xAE, nullptr);
		if (thread->HasCallStackRef())
			return;

		{
			int buf[8] = {0, *(const int*)&worldPos.x, *(const int*)&worldPos.y,
			              *(const int*)&worldPos.z, -1, 0, 0, 0};
			probe->TriggerScript(0x47, 0xB1, (const uint8_t*)buf);
		}

		Node* const flagNode = (Node*)(uintptr_t)*(const uint32_t*)((const char*)probe + 0x80);
		uint32_t flagWord = 0;
		if (flagNode)
			flagWord = *(const uint32_t*)((const char*)flagNode + 0x28);
		if (((flagWord & 0xFFF) >> 1) & 1)
			return;

		Vector4f normal;
		probe->GetClosestNormal(normal);
		if (!(normal.y > 0.5f))
			return;

		Vector4f contactPos;
		probe->GetContactPos(contactPos);
		Vector4f zeroVec;
		if (tBuiltin)
			tBuiltin->GetZeroVector(zeroVec);

		Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
		Node* const target = cache254 ? ParamNode(cache254, 0x58) : nullptr;
		float sendBuf[12] = {
			contactPos.x, contactPos.y, contactPos.z, 0.0f,
			normal.x, normal.y, normal.z, 0.0f,
			zeroVec.x, zeroVec.y, zeroVec.z, 0.35f};
		//  Native tail words after the zero vector are
		//  {0.35f, 3, 0}; sendBuf carries 0.35f at [11] from the
		//  stack-aliased store; append the count/zero words via
		//  a widened local buffer instead:
		float wideBuf[14] = {0};
		for (int i = 0; i < 12; ++i)
			wideBuf[i] = sendBuf[i];
		*(int*)&wideBuf[12] = 3;
		SendScript869E60(target, -6, wideBuf);
	}

	//  Purpose: field_60 thread handler @0x6691A0 (thread
	//  handler for every method except 0xD7/0x35F(66C1C0)/
	//  0x527/0x531): state 0 adjusts the 20-word frame
	//  (@0x48E6A0), ReturnNews both list(entity) locals
	//  (locals+0x10/+0x48) on GlobalScriptsArray[65]
	//  (@0x4C8A50), then parks (state 1, Sleeping set /
	//  SleepRealTime clear, GetSceneTime read, sleep
	//  deadline -1). States 1/2: with a saved callstack ref,
	//  PopFromStackAndSetCurrent(2) (-1 -> release: Delete
	//  both list locals (@0x8718D0), drop the 20-word frame,
	//  PopFromCallstack tail; 1 -> plain return; else park);
	//  without a ref, park directly. Any other state
	//  releases the same way.
	static void Handler_6691A0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

		auto releaseTail = [&]() {
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (list65)
			{
				char* const base = (char*)&thread->CurrentLocalSlot(0);
				list65->Delete(base + 0x10);
				list65->Delete(base + 0x48);
			}
			for (int i = 0; i < 0x14; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto parkTail = [&]() {
			thread->SetCurrentStackState(1);
			thread->SetSleepFlags(true, false);
			thread->GetSceneTime();
			thread->SetSleepUntil(-1);
		};

		const int state = thread->CurrentStackState();
		if (state == 0)
		{
			thread->AdjustStackSize(0x14);
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (list65)
			{
				char* const base = (char*)&thread->CurrentLocalSlot(0);
				list65->ReturnNew(base + 0x10);
				list65->ReturnNew(base + 0x48);
			}
			parkTail();
			return;
		}

		if (state == 1 || state == 2)
		{
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					releaseTail();
					return;
				}
				if (result == 1)
					return;
			}
			parkTail();
			return;
		}

		releaseTail();
	}

	//  Purpose: paired state for method 0x13C (@0x669280):
	//  pair-clears params slots 0x68/0x1C/0x20/0x28/0xE0/0x10C/
	//  0x12C/0x130/0x134/0x138/0x13C through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (CurrentScriptNode left set to Common,
	//  as native), journaling 0x15/0x02/0x03/0x05/0x31/0x3C/
	//  0x44/0x45/0x46/0x47/0x48 on the node after each clear,
	//  storing pair[0] back, and bailing to the
	//  DecreaseStateMessageCount tail whenever the thread
	//  gained a saved callstack ref.
	static void State_669280(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;

		struct SlotClear { int offset; uint32_t journal; };
		static const SlotClear clears[] = {
			{0x68, 0x15}, {0x1C, 0x02}, {0x20, 0x03}, {0x28, 0x05},
			{0xE0, 0x31}, {0x10C, 0x3C}, {0x12C, 0x44}, {0x130, 0x45},
			{0x134, 0x46}, {0x138, 0x47}, {0x13C, 0x48},
		};
		for (const SlotClear& entry : clears)
		{
			uint32_t pair[2] = {0, parameters[entry.offset / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(entry.journal);
			parameters[entry.offset / sizeof(uint32_t)] = pair[0];
			if (thread->HasCallStackRef())
				break;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1DA (@0x669550):
	//  reads the script-entity name chain off the current node
	//  ([[node+0x40]+0x40] GetName @0x48C3E0) and tSTRING-equals
	//  it against "Resources" (@0x9BFAB4, simplified to strcmp
	//  per master_control_collision_ctrl precedent). When
	//  params+0x18 == 0 and the name does not match, direct-
	//  sends -4 to the Cache params+0x254 node's
	//  params+0x40 node; otherwise direct-sends -4 to the
	//  Cache params+0x27C node. Tail: Decrease (@0x48CD50).
	static void State_669550(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;

		Node* const ent40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		Node* const nameNode = ent40
			? (Node*)(uintptr_t)*(const uint32_t*)((const char*)ent40 + 0x40) : nullptr;
		const char* const name = nameNode ? nameNode->GetName() : nullptr;
		const bool equal = name && std::strcmp(name, "Resources") == 0;

		Node* target = nullptr;
		if (parameters[0x18 / sizeof(uint32_t)] == 0 && !equal)
		{
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			target = cache254 ? ParamNode(cache254, 0x40) : nullptr;
		}
		else
		{
			target = ParamNode(CacheScriptNode, 0x27C);
		}

		int outWord = 0;
		SendScript869E60(target, -4, &outWord);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x317 (@0x6695F0):
	//  stores the first args word into params+0x18, journals
	//  1, resolves the Cache params+0x3E8 element at that
	//  index into the args slot (journal 0xDA on Cache).
	//  When params+0x54 is set: polls its property 0x22
	//  (@0x869E80) and CallPropertySetter(0x28) back, reads
	//  the element's 0x169/0x16A properties and writes them
	//  to the params+0x54 node, reads back its own
	//  0x169/0x16A, and calls Shadow SetAlignRotation
	//  (@0x668B30 via asm shim) with (own169 != elem169).
	//  When params+0x28 is set: GetPos the params+0x54 node,
	//  polls property 8 (@0x869E80) on params+0x28, SetPos's
	//  the params+0x54 node to the polled vector, re-reads
	//  its pos and SetPos's it lifted by 0.1 on one axis
	//  ([0x9B38F4]). Tail: Decrease.
	//  Approximation: the two SetPos buffer shuffles are
	//  ported at component level ({pollVec} then {pos+0.1}).
	static void State_6695F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;

		node->_86B4B0(1);
		const uint32_t indexWord = args ? *(const uint32_t*)args : 0;
		parameters[0x18 / sizeof(uint32_t)] = indexWord;

		Node* const elem = Cache3E8Elem((int)indexWord);

		Node* const node54 = ParamNode(node, 0x54);
		if (!node54)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			uint32_t polled = 0;
			PollWord_869E80(node54, 0x22, polled);
			node54->CallPropertySetter(0x28, &polled);
		}
		float elem169 = 0.0f, elem16A = 0.0f;
		if (elem)
		{
			elem->GetScriptEntityPropertyValue(0x169, (uint8_t*)&elem169);
			node54->CallPropertySetter(0x169, &elem169);
			elem->GetScriptEntityPropertyValue(0x16A, (uint8_t*)&elem16A);
			node54->CallPropertySetter(0x16A, &elem16A);
		}
		float own169 = 0.0f, own16A = 0.0f;
		node54->GetScriptEntityPropertyValue(0x169, (uint8_t*)&own169);
		node54->GetScriptEntityPropertyValue(0x16A, (uint8_t*)&own16A);
		((Destroyable_Object*)(void*)node54)->SetAlignRotation_668B30(own169 != elem169);

		Node* const node28 = ParamNode(node, 0x28);
		if (!node28)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Vector4f pos54;
		node54->GetPos(pos54);
		Vector4f pollVec;
		node28->GetScriptEntityPropertyValue(8, (uint8_t*)&pollVec);
		node54->SetPos(Vector4f(pollVec.x, pollVec.y, pollVec.z, 0.0f));

		Vector4f pos54b;
		node54->GetPos(pos54b);
		node54->SetPos(Vector4f(pos54b.x, pos54b.y + 0.1f, pos54b.z, 0.0f));

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x31A (@0x6698F0): the
	//  main spawn/setup state. Stores args[0] into
	//  params+0x18, resolves the Cache params+0x3E8 element at
	//  that index (journal 0xDA), journals 0x4D and zeroes
	//  params+0x150. When the element is present, copies its
	//  properties into params with journals (float-adds
	//  0x191..0x1320 into +0x110.., verbatim words
	//  0x12DC..0x1304 into +0x78.., float-adds 0x12E4.. into
	//  +0xFC.., verbatim words 0x12EF..0x1305 into +0x88.. —
	//  same tables as Local_66F9B0), sets SetCollMass on the
	//  params+0x34 rigid body from params+0x100 (or 1000000.0
	//  when params+0x80 is clear) and params+0x144 when
	//  params+0xBC > params+0x114 (journal 0x4A), then
	//  TriggerScript(0x48, 0xBE, {poll 0x1D,0x1E,0x1F}) on
	//  the node. When params+0x2C is set: poll chain with
	//  AddScriptProperty(2, mode from params+0x7C/params+0x18)
	//  and SetPos on the params+0x2C node (poll 0x24 lift;
	//  0.25 x-replace when params+0x18 == 0x38). Polls the
	//  element's 0x26: nonzero runs Helper_62E110 on the
	//  params+0x148 node under CommonScriptNode then copies
	//  element properties 0x6A6/0xB1B onto it, SetPos's it to
	//  its polled 0x29 vector, ConvertToWorldSpace's its
	//  polled 0x2A vector on this node and
	//  AddScriptProperty(2) back; zero runs Helper_62E140
	//  only. Tail (also the null-element entry): trigger
	//  0x52A on params+0x4C, CallPropertySetter(0x618,
	//  params+0xBC) and AddScriptProperty(6, 0) on
	//  params+0x30, GetWorldOrient of Common params+0x84
	//  and StoreProperty(0xF, tQUATERNION) onto the
	//  params+0x34 node (+0xFC copy), SetPositionT with this
	//  node's world pos (+0xEC buffer) on params+0x34,
	//  journal 4 zeroes its params+0x30, journal 0x14
	//  zeroes params+0x64, SetElasticity(0.5) on
	//  params+0x34, then the params+0x28 byte-0x11F pair
	//  dance (Helper_62E110/62E140 on params+0x140/
	//  params+0x13C in flag order) under CommonScriptNode.
	//  Every segment bails to Decrease on a saved callstack
	//  ref. Approximations: the params+0x2C poll-chain
	//  SetPos buffers are component-level reconstructions.
	static void State_6698F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;

		const uint32_t indexWord = args ? *(const uint32_t*)args : 0;
		parameters[0x18 / sizeof(uint32_t)] = indexWord;
		Node* const elem = Cache3E8Elem((int)indexWord);

		node->_86B4B0(0x4D);
		parameters[0x150 / sizeof(uint32_t)] = 0;

		if (elem)
		{
			{
				struct FloatAdd { uint32_t prop; uint32_t journal; int dst; int src; };
				static const FloatAdd floatAdds[] = {
					{0x191, 0x3D, 0x110, 0xB4}, {0x619, 0x3E, 0x114, 0xB8},
					{0x94B, 0x3F, 0x118, 0xC0}, {0x94C, 0x40, 0x11C, 0xC4},
					{0x131E, 0x41, 0x120, 0xC8}, {0x131F, 0x42, 0x124, 0xCC},
					{0x1320, 0x43, 0x128, 0xD0},
				};
				for (const FloatAdd& entry : floatAdds)
				{
					float value = 0.0f;
					elem->GetScriptEntityPropertyValue(entry.prop, (uint8_t*)&value);
					node->_86B4B0(entry.journal);
					*(float*)&parameters[entry.dst / sizeof(uint32_t)] =
						*(const float*)&parameters[entry.src / sizeof(uint32_t)] + value;
				}
			}
			{
				struct WordCopy { uint32_t prop; uint32_t journal; int dst; };
				static const WordCopy wordCopies[] = {
					{0x12DC, 0x19, 0x78}, {0xAB9, 0x1A, 0x7C}, {0xABA, 0x1B, 0x80},
					{0x130E, 0x1C, 0x84},
				};
				for (const WordCopy& entry : wordCopies)
				{
					uint32_t word = 0;
					elem->GetScriptEntityPropertyValue(entry.prop, (uint8_t*)&word);
					node->_86B4B0(entry.journal);
					parameters[entry.dst / sizeof(uint32_t)] = word;
				}
			}
			{
				struct FloatAdd { uint32_t prop; uint32_t journal; int dst; int src; };
				static const FloatAdd floatAdds[] = {
					{0x12E4, 0x38, 0xFC, 0xEC}, {0x131C, 0x39, 0x100, 0xF0},
					{0x12E5, 0x3A, 0x104, 0xF4}, {0x12E7, 0x3B, 0x108, 0xF8},
				};
				for (const FloatAdd& entry : floatAdds)
				{
					float value = 0.0f;
					elem->GetScriptEntityPropertyValue(entry.prop, (uint8_t*)&value);
					node->_86B4B0(entry.journal);
					*(float*)&parameters[entry.dst / sizeof(uint32_t)] =
						*(const float*)&parameters[entry.src / sizeof(uint32_t)] + value;
				}
			}
			{
				struct WordCopy { uint32_t prop; uint32_t journal; int dst; };
				static const WordCopy wordCopies[] = {
					{0x12EF, 0x1D, 0x88}, {0x1300, 0x1E, 0x8C}, {0x130F, 0x1F, 0x90},
					{0x12EB, 0x20, 0x94}, {0x1303, 0x21, 0x98}, {0x1305, 0x22, 0x9C},
					{0x12FC, 0x23, 0xA0}, {0x12FD, 0x24, 0xA4}, {0x12FE, 0x25, 0xA8},
				};
				uint32_t lastWord = 0;
				for (const WordCopy& entry : wordCopies)
				{
					uint32_t word = 0;
					elem->GetScriptEntityPropertyValue(entry.prop, (uint8_t*)&word);
					node->_86B4B0(entry.journal);
					parameters[entry.dst / sizeof(uint32_t)] = word;
					lastWord = word;
				}
				float scale = 0.0f;
				elem->GetScriptEntityPropertyValue(0x12ED, (uint8_t*)&scale);
				node->_86B4B0(0x27);
				*(float*)&parameters[0xB0 / sizeof(uint32_t)] = scale;
				node->_86B4B0(0x26);
				parameters[0xAC / sizeof(uint32_t)] = lastWord;
			}

			if (Node* const rigid = ParamNode(node, 0x34))
			{
				if (parameters[0x80 / sizeof(uint32_t)] != 0)
					((Destroyable_Object*)(void*)rigid)->SetCollMass_4CEF70(
						*(const float*)&parameters[0x100 / sizeof(uint32_t)]);
				else
					((Destroyable_Object*)(void*)rigid)->SetCollMass_4CEF70(1000000.0f);
			}
			if (*(const float*)&parameters[0xBC / sizeof(uint32_t)] >
			    *(const float*)&parameters[0x114 / sizeof(uint32_t)])
			{
				node->_86B4B0(0x4A);
				parameters[0x144 / sizeof(uint32_t)] = 1;
			}

			{
				uint32_t poll1D = 0, poll1E = 0, poll1F = 0;
				PollWord_869E80(elem, 0x1D, poll1D);
				PollWord_869E80(elem, 0x1E, poll1E);
				PollWord_869E80(elem, 0x1F, poll1F);
				int trigBuf[4] = {(int)poll1F, (int)poll1D, (int)poll1E, 0};
				node->TriggerScript(0x48, 0xBE, (const uint8_t*)trigBuf);
			}
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			if (Node* const node2C = ParamNode(node, 0x2C))
			{
				uint32_t pollWordA = 0, pollWordB = 0;
				PollWord_869E80(node2C, 4, pollWordA);
				PollWord_869E80(elem, 0x23, pollWordB);
				if (Node* const wordBNode = (Node*)(uintptr_t)pollWordB)
				{
					int wordB = (int)pollWordB;
					wordBNode->CallPropertySetter(0x16F, &wordB);
				}
				uint32_t poll25 = 0;
				PollWord_869E80(elem, 0x25, poll25);
				Node* const srcNode = ParamNode(node, 0x13C);
				uint32_t pollSrc = 0;
				PollWord_869E80(srcNode ? srcNode : elem, 4, pollSrc);
				uint32_t srcWord = (uint32_t)(uintptr_t)(srcNode ? srcNode : elem);
				if (Node* const srcCast = (Node*)(uintptr_t)srcWord)
					AddProp869EA0(srcCast, 3, &srcWord);
				uint32_t pollC = 0;
				PollWord_869E80(node2C, 4, pollC);
				uint32_t pollD = 0;
				PollWord_869E80(node2C, 4, pollD);
				Vector4f diagPos;
				node2C->GetPos(diagPos);
				uint32_t poll24 = 0;
				PollWord_869E80(elem, 0x24, poll24);
				node2C->SetPos(Vector4f(diagPos.x, *(const float*)&poll24,
				                        diagPos.z, 0.0f));
				{
					int mode = 0;
					if (parameters[0x7C / sizeof(uint32_t)] != 0)
						mode = parameters[0x18 / sizeof(uint32_t)] != 0 ? 1 : 2;
					AddProp869EA0(node2C, 2, &mode);
				}
				if (poll25 != 0 &&
				    parameters[0x18 / sizeof(uint32_t)] == 0x38)
				{
					Vector4f pos2;
					node2C->GetPos(pos2);
					node2C->SetPos(Vector4f(0.25f, pos2.y, pos2.z, 0.0f));
				}
			}

			{
				uint32_t poll26 = 0;
				PollWord_869E80(elem, 0x26, poll26);
				Node* const node148 = ParamNode(node, 0x148);
				int slot = (int)(uintptr_t)node148;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				if (poll26 != 0)
					Helper_62E110(thread, &slot);
				else
					Helper_62E140(thread, &slot);
				if (poll26 != 0)
				{
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
					if (node148)
					{
						float f6A6 = 0.0f;
						elem->GetScriptEntityPropertyValue(0x6A6, (uint8_t*)&f6A6);
						node148->CallPropertySetter(0x6A6, &f6A6);
						float fB1B = 0.0f;
						elem->GetScriptEntityPropertyValue(0xB1B, (uint8_t*)&fB1B);
						node148->CallPropertySetter(0xB1B, &fB1B);
					}
					Vector4f vec29;
					elem->GetScriptEntityPropertyValue(0x29, (uint8_t*)&vec29);
					if (node148)
						node148->SetPos(Vector4f(vec29.x, vec29.y, vec29.z, 0.0f));
					Vector4f vec2A;
					elem->GetScriptEntityPropertyValue(0x2A, (uint8_t*)&vec2A);
					Vector4f converted;
					node->ConvertToWorldSpace(converted, vec2A);
					if (node148)
						AddProp869EA0(node148, 2, &converted);
				}
			}
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		if (Node* const node4C = ParamNode(node, 0x4C))
			node4C->TriggerGlobalScript(0x52A, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (Node* const node30 = ParamNode(node, 0x30))
		{
			node30->CallPropertySetter(0x618,
				&parameters[0xBC / sizeof(uint32_t)]);
			int zero = 0;
			AddProp869EA0(node30, 6, &zero);
		}

		if (Node* const rigid = ParamNode(node, 0x34))
		{
			Vector4f worldOrient;
			Node* const common84 = ParamNode(CommonScriptNode, 0x84);
			if (common84)
				common84->GetWorldOrient((int*)&worldOrient);
			rigid->StoreProperty(0xF, &worldOrient, tQUATERNION);
			*(Vector4f*)((char*)rigid + 0xFC) = worldOrient;
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (Node* const rigid = ParamNode(node, 0x34))
		{
			Vector4f nodeWorldPos;
			node->GetWorldPos(nodeWorldPos);
			((Destroyable_Object*)(void*)rigid)->SetPositionT_4CF040(
				Vector4f(nodeWorldPos.x, nodeWorldPos.y, nodeWorldPos.z, 0.0f));
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (Node* const rigid = ParamNode(node, 0x34))
		{
			rigid->_86B4B0(4);
			if (rigid->m_Parameters)
				rigid->m_Parameters[0x30 / sizeof(uint32_t)] = 0;
		}
		node->_86B4B0(0x14);
		parameters[0x64 / sizeof(uint32_t)] = 0;
		if (Node* const rigid = ParamNode(node, 0x34))
			((Destroyable_Object*)(void*)rigid)->SetElasticity_4CF080(0.5f);

		if (Node* const node28 = ParamNode(node, 0x28))
		{
			const int flag = *(const uint8_t*)((const char*)node28 + 0x11F) & 1;
			int slot140 = (int)parameters[0x140 / sizeof(uint32_t)];
			int slot13C = (int)parameters[0x13C / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			if (flag != 0)
			{
				Helper_62E110(thread, &slot140);
				Helper_62E140(thread, &slot13C);
			}
			else
			{
				Helper_62E140(thread, &slot140);
				Helper_62E110(thread, &slot13C);
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x66A470):
	//  tSTRING-equals the first args node's name against "ai"
	//  (@0x9BFAB0, simplified to strcmp); equal bails to the
	//  Decrease tail. Otherwise FindNode_Impl("AICtrl") on the
	//  current node, stores the found word into thread local
	//  slot 1 ([[thread+8]+4] + CurrentLocalOffset*4 + 4), and
	//  when set and no saved callstack ref exists triggers
	//  global script 0x532 (null args) on it. Tail: Decrease.
	static void State_66A470(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* const nameNode = (Node*)(uintptr_t)*(const uint32_t*)args;
		const char* const name = nameNode ? nameNode->GetName() : nullptr;
		const bool equal = name && std::strcmp(name, "ai") == 0;
		if (equal)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		int findArgs[2] = {0, (int)(uintptr_t)"AICtrl"};
		node->FindNode_Impl(findArgs);
		thread->CurrentLocalSlot(1) = findArgs[0];

		if (!thread->HasCallStackRef())
		{
			Node* const found = (Node*)(uintptr_t)(uint32_t)findArgs[0];
			if (found && (uintptr_t)found >= 0x1000000)
				found->TriggerGlobalScript(0x532, nullptr);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x167 (@0x66A500):
	//  journals 4 on the node, stores the first args word
	//  (polled through the locals) into params+0x24. Bails to
	//  the Decrease tail when that word is nonzero, when
	//  params+0x44 is set, or when params+0x18 == 0x60.
	//  Otherwise sets CurrentScriptNode to the node, journals
	//  5, zeroes params+0x28, and (no saved callstack ref)
	//  runs Helper_62E140 on the node under
	//  CommonScriptNode. Tail: Decrease (jmp @0x48CD50).
	static void State_66A500(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;

		node->_86B4B0(4);
		uint32_t word = args ? *(const uint32_t*)args : 0;
		parameters[0x24 / sizeof(uint32_t)] = word;

		bool bail = word != 0 ||
		            parameters[0x44 / sizeof(uint32_t)] != 0 ||
		            parameters[0x18 / sizeof(uint32_t)] == 0x60;
		if (!bail)
		{
			ScriptThread::CurrentScriptNode = node;
			node->_86B4B0(5);
			parameters[0x28 / sizeof(uint32_t)] = 0;
			if (!thread->HasCallStackRef())
			{
				int slot = (int)(uintptr_t)node;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x168 (@0x66A580):
	//  writes 1 into the first args word, then
	//  DecreaseStateMessageCount (tail jmp @0x48CD50).
	static void State_66A580(ScriptThread* thread, void* args)
	{
		if (args)
			*(int*)args = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xC0 (@0x66A5A0):
	//  direct-sends -2 (@0x869E60) to the params+0x34 node
	//  with null args. Tail: Decrease (jmp @0x48CD50).
	static void State_66A5A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
			SendScript869E60(ParamNode(node, 0x34), -2, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xC1 (@0x66A5C0):
	//  seeds a scratch word from args[1], direct-sends -3
	//  (@0x869E60) to the params+0x34 node with &scratch,
	//  writes the scratch result back to args[0]. Tail:
	//  Decrease (@0x48CD50).
	static void State_66A5C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && args)
		{
			int scratch = ((const int*)args)[1];
			SendScript869E60(ParamNode(node, 0x34), -3, &scratch);
			((int*)args)[0] = scratch;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x530 (@0x66A600,
	//  ~1110 insns): the debris sweep. Queries the quad tree
	//  (@486950 on tBuiltin) around this node's world pos
	//  (flags word from thread local slot, params+0x118 or
	//  1.0 radius when params+0x7C is clear), Deletes the
	//  list local, stores the result word to args[0], then
	//  loops its elements: resolves each element's
	//  Cache params+0xE8-node HasPropertyId (@0x86A130);
	//  computes element-minus-anchor diffs into thread
	//  locals, measures length against params+0x118 with a
	//  Rand_number (@484FA0) jitter, normalizes the offset
	//  scaled by element property 0x191 of the Cache
	//  params+0x458 element 1, and per element poll kind
	//  (6 / 0 or 0x13 / other) triggers global script 0xD7
	//  on the element with direction packets. A second
	//  quad-tree sweep (when params+0x7C set) triggers 0x4E0
	//  on each result element. Bails to Decrease on any
	//  saved callstack ref. Approximation: the dense SSE
	//  vector shuffles of the diff/rand/contact segments
	//  are ported at component level (diffs, midpoint
	//  jitter, normalized scaled offsets); packet layouts
	//  follow the native trigger sites.
	static void State_66A600(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		uint32_t* const outSlot = args ? (uint32_t*)args : nullptr;

		auto decreaseReturn = [&]() {
			thread->DecreaseStateMessageCount();
		};

		uint32_t resultWord = 0;
		{
			Vector4f worldPos;
			node->GetWorldPos(worldPos);
			int queryBuf[8] = {0, 0, 0, 0, 0, 0, 0, 0};
			queryBuf[1] = *(const int*)&worldPos.x;
			queryBuf[2] = *(const int*)&worldPos.y;
			queryBuf[3] = *(const int*)&worldPos.z;
			if (parameters[0x7C / sizeof(uint32_t)] != 0)
			{
				if (Node* const node4C = ParamNode(node, 0x4C))
					node4C->TriggerGlobalScript(0x52B, nullptr);
				if (thread->HasCallStackRef())
				{
					decreaseReturn();
					return;
				}
				queryBuf[4] = (int)parameters[0x118 / sizeof(uint32_t)];
				queryBuf[5] = thread->CurrentLocalSlot(3);
				queryBuf[6] = 1;
			}
			else
			{
				const float one = 1.0f;
				queryBuf[4] = *(const int*)&one;
				queryBuf[5] = thread->CurrentLocalSlot(3);
				queryBuf[6] = 1;
			}
			if (tBuiltin)
				tBuiltin->QuadTreeQuery(queryBuf);
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (list65)
				list65->Delete((char*)&thread->CurrentLocalSlot(0) + 0x10);
			resultWord = (uint32_t)queryBuf[0];
			if (outSlot)
				outSlot[0] = resultWord;
		}
		if (thread->HasCallStackRef())
		{
			decreaseReturn();
			return;
		}

		{
			Node* const resultNode = (Node*)(uintptr_t)resultWord;
			int& slot40 = thread->CurrentLocalSlot(0x40 / sizeof(int));
			const int elemSize = GlobalScriptsArray[65]
				? *(const int*)((const char*)GlobalScriptsArray[65] + 0x24) : 0;
			int count = 0;
			if (resultNode && resultWord >= 0x1000000 && elemSize != 0)
				count = (int)*(const uint32_t*)(resultWord + 8) / elemSize;

			for (slot40 = 0; slot40 < count; ++slot40)
			{
				Node* const elem = ListElement65(resultNode, slot40);
				thread->CurrentLocalSlot(2) = (int)(uintptr_t)elem;
				if (!elem)
					continue;

				int ga[2] = {0, (int)ParamWord(CacheScriptNode, 0xE8)};
				elem->HasPropertyId(ga);

				Vector4f elemPos;
				elem->GetWorldPos(elemPos);
				Vector4f anchorPos;
				if (ga[0] != 0)
				{
					const float fifteen = 15.0f;
					thread->CurrentLocalSlot(5) = *(const int*)&fifteen;
					Node* const cacheE8 = ParamNode(CacheScriptNode, 0xE8);
					if (cacheE8)
						cacheE8->GetWorldPos(anchorPos);
				}
				else
				{
					node->GetWorldPos(anchorPos);
				}
				const float diffX = elemPos.x - anchorPos.x;
				const float diffY = elemPos.y - anchorPos.y;
				const float diffZ = elemPos.z - anchorPos.z;
				float* const slotVec18 = (float*)&thread->CurrentLocalSlot(6);
				float* const slotVec28 = (float*)&thread->CurrentLocalSlot(10);
				slotVec18[0] = diffX;
				slotVec18[1] = diffY;
				slotVec18[2] = diffZ;
				slotVec28[0] = diffX;
				slotVec28[1] = diffY;
				slotVec28[2] = diffZ;

				if (thread->HasCallStackRef())
				{
					decreaseReturn();
					return;
				}

				const float len = sqrtf(diffX * diffX + diffY * diffY + diffZ * diffZ);
				*(float*)&thread->CurrentLocalSlot(9) = len;
				const float radius = *(const float*)&parameters[0x118 / sizeof(uint32_t)];
				if (!(radius > len))
					continue;

				float randA = 0.0f, randB = 0.0f;
				if (tBuiltin)
				{
					tBuiltin->Rand_number(&randA);
					tBuiltin->Rand_number(&randB);
				}
				slotVec18[0] = diffX + (randA - 0.5f) * 2.0f + diffX;
				slotVec18[1] = diffY + 3.5f;
				slotVec18[2] = diffZ + (randB - 0.5f) * 2.0f + diffZ;
				{
					float& slot14 = *(float*)&thread->CurrentLocalSlot(5);
					if (radius != 0.0f)
						slot14 = (radius - len) / radius * slot14;
				}

				Node* const cache458 = ParamNode(CacheScriptNode, 0x458);
				if (cache458)
					cache458->_86B4B0(0xF6);
				Node* const scaleElem = ListElement65(
					ParamNode(CacheScriptNode, 0x458), 1);
				float scale191 = 0.0f;
				if (scaleElem)
					scaleElem->GetScriptEntityPropertyValue(0x191, (uint8_t*)&scale191);

				float unitX = slotVec18[0], unitY = slotVec18[1], unitZ = slotVec18[2];
				if (len > 0.0f)
				{
					const float invLen = 1.0f / len;
					unitX *= invLen;
					unitY *= invLen;
					unitZ *= invLen;
				}
				const float factor = *(const float*)&thread->CurrentLocalSlot(5) * scale191;
				slotVec28[0] = unitX * factor;
				slotVec28[1] = unitY * factor;
				slotVec28[2] = unitZ * factor;

				int ga2[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
				elem->HasPropertyId(ga2);
				if (ga2[0] == 0)
					continue;

				uint32_t pollKind = 0;
				PollWord_869E80(elem, 0, pollKind);
				float trigBuf[8] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
				if (pollKind == 6)
				{
					trigBuf[0] = *(const float*)&parameters[0x20 / sizeof(uint32_t)];
					trigBuf[1] = radius;
					trigBuf[2] = slotVec18[0];
					trigBuf[3] = slotVec18[1];
					trigBuf[4] = slotVec18[2];
					trigBuf[5] = 1.0f;
				}
				else if (pollKind == 0 || pollKind == 0x13)
				{
					float f698 = 0.0f, f69D = 0.0f;
					elem->GetScriptEntityPropertyValue(0x698, (uint8_t*)&f698);
					Node* const nodeFor69D = elem;
					nodeFor69D->GetScriptEntityPropertyValue(0x69D, (uint8_t*)&f69D);
					trigBuf[0] = f698;
					trigBuf[1] = f69D;
					trigBuf[2] = slotVec28[0];
					trigBuf[3] = slotVec28[1];
					trigBuf[4] = slotVec28[2];
					trigBuf[5] = 1.0f;
				}
				else
				{
					trigBuf[0] = *(const float*)&parameters[0x20 / sizeof(uint32_t)];
					trigBuf[1] = radius;
					trigBuf[2] = slotVec18[0];
					trigBuf[3] = slotVec18[1];
					trigBuf[4] = slotVec18[2];
					trigBuf[5] = 1.0f;
				}
				elem->TriggerGlobalScript(0xD7, trigBuf);
				if (thread->HasCallStackRef())
				{
					decreaseReturn();
					return;
				}
			}
		}

		if (parameters[0x7C / sizeof(uint32_t)] != 0)
		{
			Vector4f worldPos2;
			node->GetWorldPos(worldPos2);
			int queryBuf2[8] = {0, 0, 0, 0, 0, 0, 0, 0};
			queryBuf2[1] = *(const int*)&worldPos2.x;
			queryBuf2[2] = *(const int*)&worldPos2.y;
			queryBuf2[3] = *(const int*)&worldPos2.z;
			{
				const float one = 1.0f;
				queryBuf2[4] = *(const int*)&one;
			}
			queryBuf2[5] = thread->CurrentLocalSlot(3);
			queryBuf2[6] = 1;
			if (tBuiltin)
				tBuiltin->QuadTreeQuery(queryBuf2);
			DataType* const list65b = (DataType*)GlobalScriptsArray[65];
			if (list65b)
				list65b->Delete((char*)&thread->CurrentLocalSlot(0) + 0x48);
			const uint32_t resultWord2 = (uint32_t)queryBuf2[0];
			Node* const resultNode2 = (Node*)(uintptr_t)resultWord2;
			const int elemSize2 = GlobalScriptsArray[65]
				? *(const int*)((const char*)GlobalScriptsArray[65] + 0x24) : 0;
			int count2 = 0;
			if (resultNode2 && resultWord2 >= 0x1000000 && elemSize2 != 0)
				count2 = (int)*(const uint32_t*)(resultWord2 + 8) / elemSize2;
			int& slot4C = thread->CurrentLocalSlot(0x4C / sizeof(int));
			for (slot4C = 0; slot4C < count2; ++slot4C)
			{
				if (Node* const elem2 = ListElement65(resultNode2, slot4C))
					elem2->TriggerGlobalScript(0x4E0, nullptr);
				if (thread->HasCallStackRef())
					break;
			}
		}

		decreaseReturn();
	}

	//  Purpose: paired state for method 0x1D1 (@0x66BE40):
	//  journals 0x14, sets params+0x64 = 1. Unless
	//  params+0x18 is 3 or 4: SetFlags((flags & 0xFFE)) on
	//  this node (@0x500BE0), and when params+0xE8 is clear
	//  CallPropertySetter(0x28, 1.0f) on params+0x138.
	//  Journals 0x2A, zeroes params+0xBC (float),
	//  CallPropertySetter(0xA0C, 2) on params+0x2C. Resets
	//  orientation to identity {0,0,0,1} (@0x88DB20) on
	//  params+0x134, params+0x130 (when set) and
	//  params+0x13C. When params+0x12C is set: also resets
	//  it, journals 0x47, copies params+0x134 to
	//  params+0x138, and (params+0xE8 clear) disables
	//  params+0x12C ((flags & 0xFFE) | 1) and re-enables
	//  params+0x134 ((flags & 0xFFE)). Triggers 0x533 on
	//  params+0x30. Tail segment: direct-send -6 to
	//  params+0x34 with a zero float, journal 0xB zeroes
	//  its params+0x4C, journal 0xD zeroes its params+0x54,
	//  journal 4 zeroes its params+0x30, journal 0x4A
	//  zeroes params+0x144, trigger 0x35F on this node.
	//  Saved-ref bails go to Decrease.
	static void State_66BE40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;

		node->_86B4B0(0x14);
		parameters[0x64 / sizeof(uint32_t)] = 1;

		const uint32_t typeWord = parameters[0x18 / sizeof(uint32_t)];
		if (typeWord != 3 && typeWord != 4)
		{
			node->SetFlags((int)(node->m_Flags.m_Flags & 0xFFE));
			if (parameters[0xE8 / sizeof(uint32_t)] == 0)
			{
				if (Node* const node138 = ParamNode(node, 0x138))
				{
					const float one = 1.0f;
					node138->CallPropertySetter(0x28, &one);
				}
			}
		}

		node->_86B4B0(0x2A);
		*(float*)&parameters[0xBC / sizeof(uint32_t)] = 0.0f;
		if (Node* const node2C = ParamNode(node, 0x2C))
		{
			int two = 2;
			node2C->CallPropertySetter(0xA0C, &two);
		}

		auto resetOrient = [](Node* target) {
			if (!target)
				return;
			const float identity[4] = {0.0f, 0.0f, 0.0f, 1.0f};
			Orientation orient{};
			std::memcpy(&orient, identity, sizeof(identity));
			target->SetOrient(orient);
		};
		resetOrient(ParamNode(node, 0x134));
		if (ParamNode(node, 0x130))
			resetOrient(ParamNode(node, 0x130));
		resetOrient(ParamNode(node, 0x13C));

		if (Node* const node12C = ParamNode(node, 0x12C))
		{
			resetOrient(node12C);
			if (parameters[0xE8 / sizeof(uint32_t)] == 0)
			{
				node12C->SetFlags((int)((node12C->m_Flags.m_Flags & 0xFFE) | 1));
				if (Node* const node134 = ParamNode(node, 0x134))
					node134->SetFlags((int)(node134->m_Flags.m_Flags & 0xFFE));
			}
			node->_86B4B0(0x47);
			parameters[0x138 / sizeof(uint32_t)] =
				parameters[0x134 / sizeof(uint32_t)];
		}

		if (Node* const node30 = ParamNode(node, 0x30))
			node30->TriggerGlobalScript(0x533, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* const rigid = ParamNode(node, 0x34);
		if (rigid)
		{
			float zeroFloat = 0.0f;
			SendScript869E60(rigid, -6, &zeroFloat);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			rigid->_86B4B0(0xB);
			if (rigid->m_Parameters)
				rigid->m_Parameters[0x4C / sizeof(uint32_t)] = 0;
			rigid->_86B4B0(0xD);
			if (rigid->m_Parameters)
				rigid->m_Parameters[0x54 / sizeof(uint32_t)] = 0;
			rigid->_86B4B0(4);
			if (rigid->m_Parameters)
				rigid->m_Parameters[0x30 / sizeof(uint32_t)] = 0;
		}

		node->_86B4B0(0x4A);
		parameters[0x144 / sizeof(uint32_t)] = 0;
		node->TriggerGlobalScript(0x35F, nullptr);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: thread handler @0x66C0E0 (thread handler for
	//  methods 0xD7/0x531; jump table @0x66C1A8, states 0..3):
	//  state 0 adjusts the 3-word frame (@0x48E6A0); when
	//  params+0xE4 is clear it triggers global script 0x167
	//  with a zero word on this node, then gates Pop(1)
	//  when a saved callstack ref exists (-1 -> release:
	//  drop the 3-word frame, PopFromCallstack; 1 -> plain
	//  return). State 1 enters at that gate. States 2/3
	//  enter at the Pop(3) gate (no ref, -1 or other ->
	//  release; 1 -> return). Common tail: when
	//  params+0x70 is clear, journal 0x17 and set it to 2;
	//  set state 2 and SetSleepTime(-1.0f, false)
	//  (@0x48F2E0). States >3 release.
	static void Handler_66C0E0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->CurrentCallStackNode();
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;

		auto releaseTail = [&]() {
			for (int i = 0; i < 3; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto commonTail = [&]() {
			if (parameters[0x70 / sizeof(uint32_t)] == 0)
			{
				node->_86B4B0(0x17);
				parameters[0x70 / sizeof(uint32_t)] = 2;
			}
			thread->SetCurrentStackState(2);
			thread->SetSleepTime(-1.0f, false);
		};

		const int state = thread->CurrentStackState();
		if (state == 0)
		{
			thread->AdjustStackSize(3);
			if (parameters[0xE4 / sizeof(uint32_t)] == 0)
			{
				int zero = 0;
				node->TriggerGlobalScript(0x167, &zero);
				if (thread->HasCallStackRef())
				{
					const int result = thread->PopFromStackAndSetCurrent(1);
					if (result == -1)
					{
						releaseTail();
						return;
					}
					if (result == 1)
						return;
				}
			}
			commonTail();
			return;
		}

		if (state == 1)
		{
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);
				if (result == -1)
				{
					releaseTail();
					return;
				}
				if (result == 1)
					return;
			}
			commonTail();
			return;
		}

		if (state == 2 || state == 3)
		{
			if (!thread->HasCallStackRef())
			{
				releaseTail();
				return;
			}
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == 1)
				return;
			releaseTail();
			return;
		}

		releaseTail();
	}

	//  Purpose: thread handler @0x66C1C0 (thread handler for
	//  methods 0x35F/0x527; jump table @0x66ED84, states
	//  0..0x37): the 56-stage gated driver. State 0 adjusts
	//  the 9-word frame, seeds the quat local to identity,
	//  clears property 0xA0C on params+0x2C (when set) and
	//  direct-sends -8 to the Cache params+0x26C node, then
	//  (gate 1) direct-sends -8 to params+0x34 when
	//  params+0x98 is clear, (gate 2) takes the early
	//  finish tail when params+0x7C/+0x94/+0x98 are all
	//  clear, else Helper_62E1B0({params+0x12C,1}) under
	//  Common, (gate 3) journals 0x47, copies
	//  params+0x12C to params+0x138, GetOrient
	//  params+0x134 -> SetOrient params+0x138 and
	//  Helper_62E180({params+0x134,1}), (gate 4) sets both
	//  truth locals, copies params+0x13C (else this node's)
	//  world pos into the vec local (gates 5/6), (gate 7
	//  after) copies Common params+0x84 world orient into
	//  the quat local. The main switch on params+0x18
	//  (damage type) then resolves a Cache params+0x3F0
	//  element into params+0x10C per type (journals
	//  0xDC/0x3C) and either stores this node's world
	//  orient, an up-vector 629AD0 quat (converted or raw),
	//  or a 0xF6 trigger packet into locals, ending at the
	//  per-case gate (8..50) and the shared tail: send 0xF6
	//  {vec,quat} to params+0x10C when local1 set (gate 49),
	//  trigger 0x52B on params+0x4C when local0 set (gate
	//  50), state 0x33 + SetSleepTime(0.15f). Re-entry at
	//  states 51/52 runs gate 52 then the finish tail
	//  (trigger 0x530, gate 53, state 0x36 +
	//  SetSleepTime(-1)); state 53 enters at gate 53;
	//  states 54/55 enter at gate 55 (release drop-9 or
	//  return). Gate releases drop 9 stack words.
	//  Approximation: per-case segments are guarded by
	//  stage so re-entry lands on the native gate sites;
	//  the default-case sin/cos rotate and the 0xE/0xF
	//  scaled-diff are component-level reconstructions.
	static void Handler_66C1C0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->CurrentCallStackNode();
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const int state = thread->CurrentStackState();

		int& local0 = thread->CurrentLocalSlot(0);
		int& local1 = thread->CurrentLocalSlot(1);
		float* const localVec = (float*)&thread->CurrentLocalSlot(2);
		float* const localQuat = (float*)&thread->CurrentLocalSlot(5);

		auto releaseTail = [&]() {
			for (int i = 0; i < 9; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int words) -> bool {
			return GatePop(thread, words, 9);
		};

		if (state >= 54)
		{
			if (!thread->HasCallStackRef())
			{
				releaseTail();
				return;
			}
			const int result = thread->PopFromStackAndSetCurrent(55);
			if (result == 1)
				return;
			releaseTail();
			return;
		}

		if (state >= 51)
		{
			if (state <= 52 && !gate(52))
				return;
			if (state <= 52)
				node->TriggerGlobalScript(0x530, nullptr);
			if (!gate(53))
				return;
			thread->SetCurrentStackState(0x36);
			thread->SetSleepTime(-1.0f, false);
			return;
		}

		bool earlyFinish = false;

		if (state == 0)
		{
			thread->AdjustStackSize(9);
			localQuat[0] = 0.0f;
			localQuat[1] = 0.0f;
			localQuat[2] = 0.0f;
			localQuat[3] = 1.0f;
			if (parameters[0x2C / sizeof(uint32_t)] != 0)
			{
				Node* const node2C = ParamNode(node, 0x2C);
				if (node2C)
				{
					int zero = 0;
					node2C->CallPropertySetter(0xA0C, &zero);
				}
				int scratch = (int)(uintptr_t)node;
				SendScript869E60(ParamNode(CacheScriptNode, 0x26C), -8, &scratch);
			}
		}
		if (state <= 1)
		{
			if (!gate(1))
				return;
			if (parameters[0x98 / sizeof(uint32_t)] == 0)
			{
				int one = 1;
				SendScript869E60(ParamNode(node, 0x34), -8, &one);
			}
		}
		if (state <= 2)
		{
			if (!gate(2))
				return;
			if (parameters[0x7C / sizeof(uint32_t)] == 0 &&
			    parameters[0x94 / sizeof(uint32_t)] == 0 &&
			    parameters[0x98 / sizeof(uint32_t)] == 0)
			{
				local0 = 0;
				earlyFinish = true;
			}
			else
			{
				local0 = 1;
				if (parameters[0x12C / sizeof(uint32_t)] != 0)
				{
					uint32_t pair[2] = {parameters[0x12C / sizeof(uint32_t)], 1};
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E1B0(thread, pair);
				}
			}
		}
		if (!earlyFinish && state <= 3)
		{
			if (!gate(3))
				return;
			node->_86B4B0(0x47);
			parameters[0x138 / sizeof(uint32_t)] =
				parameters[0x12C / sizeof(uint32_t)];
			Node* const node134 = ParamNode(node, 0x134);
			if (node134)
			{
				Orientation orient{};
				node134->GetOrient(orient);
				if (Node* const node138 = ParamNode(node, 0x138))
					node138->SetOrient(orient);
			}
			{
				uint32_t pair[2] = {parameters[0x134 / sizeof(uint32_t)], 1};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E180(thread, pair);
			}
		}
		if (!earlyFinish && state <= 4)
		{
			if (!gate(4))
				return;
			local0 = 1;
			local1 = 1;
			Node* const node13C = ParamNode(node, 0x13C);
			Vector4f posVec;
			if (node13C)
			{
				node13C->GetWorldPos(posVec);
			}
			else
			{
				node->GetWorldPos(posVec);
			}
			localVec[0] = posVec.x;
			localVec[1] = posVec.y;
			localVec[2] = posVec.z;
			if (!gate(node13C ? 5 : 6))
				return;
		}
		if (!earlyFinish && state <= 7)
		{
			if (state <= 6 && !gate(6))
				return;
			Node* const common84 = ParamNode(CommonScriptNode, 0x84);
			int worldOrient[4] = {0, 0, 0, 0};
			if (common84)
				common84->GetWorldOrient(worldOrient);
			for (int i = 0; i < 4; ++i)
				localQuat[i] = *(const float*)&worldOrient[i];
			if (!gate(7))
				return;
		}

		if (earlyFinish)
		{
			node->TriggerGlobalScript(0x530, nullptr);
			if (!gate(53))
				return;
			thread->SetCurrentStackState(0x36);
			thread->SetSleepTime(-1.0f, false);
			return;
		}

		const uint32_t typeWord = parameters[0x18 / sizeof(uint32_t)];
		parameters[0x10C / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x3C);

		auto storeWorldOrient = [&]() {
			int wo[4] = {0, 0, 0, 0};
			node->GetWorldOrient(wo);
			for (int i = 0; i < 4; ++i)
				localQuat[i] = *(const float*)&wo[i];
		};
		auto storeUpQuat = [&](bool convert) {
			Vector4f up;
			if (tBuiltin)
				tBuiltin->GetUpVector(up);
			float dirX = up.x, dirY = up.y, dirZ = up.z;
			if (convert)
			{
				int conv[6] = {0, 0, 0, *(const int*)&up.x,
				               *(const int*)&up.y, *(const int*)&up.z};
				node->ConvertDirectionToWorldSpace(conv);
				dirX = *(const float*)&conv[0];
				dirY = *(const float*)&conv[1];
				dirZ = *(const float*)&conv[2];
			}
			float buf[7] = {0.0f, 0.0f, 0.0f, 0.0f, dirX, dirY, dirZ};
			Helper_629AD0(thread, buf);
			for (int i = 0; i < 4; ++i)
				localQuat[i] = buf[i];
		};
		auto sendLocalF6 = [&](Node* target) {
			if (!target)
				return;
			float packet[7] = {localVec[0], localVec[1], localVec[2],
			                   localQuat[0], localQuat[1], localQuat[2], localQuat[3]};
			target->TriggerGlobalScript(0xF6, packet);
		};
		auto resolveElem = [&](int index) -> Node* {
			Node* const elem = Cache3F0Elem(node, index);
			parameters[0x10C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)elem;
			return elem;
		};
		auto pollModeGateTail = [&](int gateWords) -> bool {
			bool passed = true;
			if (state <= gateWords)
			{
				if (!gate(gateWords))
					return false;
			}
			return passed;
		};

		bool toTailA = false;

		if (typeWord == 0 || typeWord == 1 || typeWord == 0x38)
		{
			Node* elem17 = nullptr;
			if (state <= 11)
			{
				elem17 = resolveElem(17);
				if (elem17)
				{
					Vector4f wp;
					node->GetWorldPos(wp);
					int wo[4] = {0, 0, 0, 0};
					node->GetWorldOrient(wo);
					float packet[7] = {wp.x, wp.y, wp.z,
					                   *(const float*)&wo[0], *(const float*)&wo[1],
					                   *(const float*)&wo[2], *(const float*)&wo[3]};
					elem17->TriggerGlobalScript(0xF6, packet);
				}
			}
			if (state <= 12)
			{
				if (!gate(12))
					return;
			}
			if (state <= 12)
			{
				Node* const elem29 = resolveElem(29);
				Vector4f wp;
				node->GetWorldPos(wp);
				if (elem29)
					node->TriggerGlobalScript(0xF7, &wp);
			}
			if (state <= 13)
			{
				if (!gate(13))
					return;
			}
			toTailA = true;
		}
		else if (typeWord == 0x27)
		{
			if (state <= 13)
				resolveElem(202);
			if (state <= 14 && !pollModeGateTail(14))
				return;
			if (state <= 13)
				storeWorldOrient();
			toTailA = true;
		}
		else if (typeWord == 0x5D)
		{
			local1 = 0;
			if (state <= 14)
			{
				Node* const elem27 = resolveElem(27);
				sendLocalF6(elem27);
			}
			if (state <= 15 && !gate(15))
				return;
			if (state <= 15)
			{
				Node* const elem143 = resolveElem(143);
				sendLocalF6(elem143);
			}
			if (state <= 16 && !gate(16))
				return;
			if (state <= 17)
			{
				if (Node* const node50 = ParamNode(node, 0x50))
				{
					Vector4f pollVec;
					if (Node* const node30 = ParamNode(node, 0x30))
						node30->GetScriptEntityPropertyValue(4, (uint8_t*)&pollVec);
					node50->SetWorldPos((int*)&pollVec);
				}
			}
			if (state <= 17 && !gate(17))
				return;
			if (state <= 17)
			{
				if (Node* const node50 = ParamNode(node, 0x50))
					node50->TriggerGlobalScript(0x507, nullptr);
			}
			if (state <= 18 && !gate(18))
				return;
			toTailA = true;
		}
		else if (typeWord == 3 || typeWord == 0x11 || typeWord == 0x12 ||
		         typeWord == 0x13 || typeWord == 0x39 || typeWord == 0x14)
		{
			local1 = 0;
			if (state <= 18)
			{
				Node* const elem27 = resolveElem(27);
				sendLocalF6(elem27);
			}
			if (state <= 19 && !gate(19))
				return;
			if (state <= 19)
			{
				Node* const elem11 = resolveElem(11);
				sendLocalF6(elem11);
			}
			if (state <= 20 && !gate(20))
				return;
			if (state <= 21)
			{
				if (Node* const node50 = ParamNode(node, 0x50))
				{
					Vector4f pollVec;
					if (Node* const node30 = ParamNode(node, 0x30))
						node30->GetScriptEntityPropertyValue(4, (uint8_t*)&pollVec);
					node50->SetWorldPos((int*)&pollVec);
				}
			}
			if (state <= 21 && !gate(21))
				return;
			if (state <= 21)
			{
				if (Node* const node50 = ParamNode(node, 0x50))
					node50->TriggerGlobalScript(0x507, nullptr);
			}
			if (state <= 22 && !gate(22))
				return;
			toTailA = true;
		}
		else if (typeWord == 4 || typeWord == 0x60)
		{
			local1 = 0;
			if (state <= 22)
			{
				Node* const elem27 = resolveElem(27);
				sendLocalF6(elem27);
			}
			if (state <= 23 && !gate(23))
				return;
			toTailA = true;
		}
		else if (typeWord == 0xB || typeWord == 0xC)
		{
			local1 = 0;
			Node* elem = nullptr;
			if (state <= 23)
				elem = resolveElem(typeWord == 0xB ? 83 : 82);
			if (elem)
			{
				Node* const srcNode = ParamNode(node, 0x13C) ? ParamNode(node, 0x13C) : node;
				Vector4f srcPos;
				srcNode->GetWorldPos(srcPos);
				Vector4f up;
				if (tBuiltin)
					tBuiltin->GetUpVector(up);
				int conv[6] = {0, 0, 0, *(const int*)&up.x,
				               *(const int*)&up.y, *(const int*)&up.z};
				srcNode->ConvertDirectionToWorldSpace(conv);
				float buf[7] = {0.0f, 0.0f, 0.0f, 0.0f,
				                *(const float*)&conv[0], *(const float*)&conv[1],
				                *(const float*)&conv[2]};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_629AD0(thread, buf);
				float packet[7] = {buf[0], buf[1], buf[2], buf[3],
				                   srcPos.x, srcPos.y, srcPos.z};
				elem->TriggerGlobalScript(0xF6, packet);
			}
			if (state <= 24 && !gate(24))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x1B || typeWord == 0x1C)
		{
			if (state <= 25)
				resolveElem(109);
			if (state <= 25)
				storeUpQuat(false);
			if (state <= 26 && !gate(26))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x61)
		{
			if (state <= 26)
				resolveElem(222);
			if (state <= 26)
				storeWorldOrient();
			if (state <= 27 && !gate(27))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x5F)
		{
			if (state <= 27)
				resolveElem(132);
			if (state <= 27)
				storeUpQuat(false);
			if (state <= 28 && !gate(28))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x5E)
		{
			if (state <= 28)
				resolveElem(208);
			if (state <= 28)
				storeWorldOrient();
			if (state <= 29 && !gate(29))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x25)
		{
			if (state <= 29)
				resolveElem(119);
			if (state <= 29)
				storeUpQuat(true);
			if (state <= 30 && !gate(30))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x59)
		{
			if (state <= 30)
				resolveElem(127);
			if (state <= 30)
				storeUpQuat(true);
			if (state <= 31 && !gate(31))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x53)
		{
			if (state <= 31)
				resolveElem(126);
			if (state <= 31)
				storeWorldOrient();
			if (state <= 32 && !gate(32))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x54)
		{
			if (state <= 32)
				resolveElem(205);
			toTailA = true;
		}
		else if (typeWord == 0x32)
		{
			if (state <= 32)
				resolveElem(204);
			toTailA = true;
		}
		else if (typeWord == 0x3C)
		{
			if (state <= 32)
				resolveElem(203);
			toTailA = true;
		}
		else if (typeWord == 0x17)
		{
			if (state <= 32)
				resolveElem(45);
			if (state <= 32)
				storeUpQuat(true);
			if (state <= 33 && !gate(33))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x18)
		{
			if (state <= 33)
				resolveElem(46);
			if (state <= 33)
				storeUpQuat(true);
			if (state <= 34 && !gate(34))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x47)
		{
			if (state <= 34)
				resolveElem(206);
			if (state <= 34)
				storeWorldOrient();
			if (state <= 35 && !gate(35))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x48)
		{
			if (state <= 35)
				resolveElem(207);
			if (state <= 35)
				storeWorldOrient();
			if (state <= 36 && !gate(36))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x28 || typeWord == 0x29)
		{
			if (state <= 36)
				resolveElem(195);
			toTailA = true;
		}
		else if (typeWord == 0x19)
		{
			if (state <= 36)
				resolveElem(44);
			if (state <= 36)
				storeUpQuat(true);
			if (state <= 37 && !gate(37))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x37 || typeWord == 0x5A ||
		         typeWord == 0x5B || typeWord == 0x5C)
		{
			if (state <= 37)
				resolveElem(197);
			if (state <= 37)
				storeUpQuat(true);
			if (state <= 38 && !gate(38))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x10)
		{
			if (state <= 38)
				resolveElem(88);
			if (state <= 38)
				storeUpQuat(true);
			if (state <= 39 && !gate(39))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x42 || typeWord == 0x43 || typeWord == 0x44)
		{
			if (state <= 39)
				resolveElem(138);
			if (state <= 39)
				storeWorldOrient();
			if (state <= 40 && !gate(40))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x40)
		{
			if (state <= 40)
				resolveElem(139);
			if (state <= 40)
				storeWorldOrient();
			if (state <= 41 && !gate(41))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x62)
		{
			if (state <= 41)
				resolveElem(127);
			if (state <= 41)
				storeWorldOrient();
			if (state <= 42 && !gate(42))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x41)
		{
			if (state <= 42)
				resolveElem(215);
			if (state <= 42)
				storeWorldOrient();
			if (state <= 43 && !gate(43))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x3F)
		{
			if (state <= 43)
				resolveElem(216);
			if (state <= 43)
				storeWorldOrient();
			if (state <= 44 && !gate(44))
				return;
			toTailA = true;
		}
		else if (typeWord == 0xE || typeWord == 0xF)
		{
			if (state <= 44)
				resolveElem(141);
			if (state <= 44)
				storeWorldOrient();
			if (state <= 45 && !gate(45))
				return;
			if (state <= 45)
			{
				Vector4f inVec;
				if (tBuiltin)
					tBuiltin->GetInVector(inVec);
				int conv[6] = {0, 0, 0, *(const int*)&inVec.x,
				               *(const int*)&inVec.y, *(const int*)&inVec.z};
				node->ConvertDirectionToWorldSpace(conv);
				const float six = 6.0f;
				localVec[0] = *(const float*)&conv[0] * six - localQuat[0];
				localVec[1] = *(const float*)&conv[1] * six - localQuat[1];
				localVec[2] = *(const float*)&conv[2] * six - localQuat[2];
			}
			if (state <= 46 && !gate(46))
				return;
			toTailA = true;
		}
		else if (typeWord == 0x4C)
		{
			if (state <= 46)
				resolveElem(139);
			if (state <= 46)
			{
				Vector4f inVec;
				if (tBuiltin)
					tBuiltin->GetInVector(inVec);
				int conv[6] = {0, 0, 0, *(const int*)&inVec.x,
				               *(const int*)&inVec.y, *(const int*)&inVec.z};
				float dirX = -inVec.x, dirY = -inVec.y, dirZ = -inVec.z;
				conv[3] = *(const int*)&dirX;
				conv[4] = *(const int*)&dirY;
				conv[5] = *(const int*)&dirZ;
				node->ConvertDirectionToWorldSpace(conv);
				float buf[7] = {0.0f, 0.0f, 0.0f, 0.0f,
				                *(const float*)&conv[0], *(const float*)&conv[1],
				                *(const float*)&conv[2]};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_629AD0(thread, buf);
				for (int i = 0; i < 4; ++i)
					localQuat[i] = buf[i];
			}
			if (state <= 47 && !gate(47))
				return;
			toTailA = true;
		}
		else
		{
			local1 = 0;
			Node* elem21 = nullptr;
			if (state <= 47)
				elem21 = resolveElem(21);
			if (elem21 && state <= 47)
			{
				Vector4f pollVec;
				if (Node* const node30 = ParamNode(node, 0x30))
					node30->GetScriptEntityPropertyValue(4, (uint8_t*)&pollVec);
				int worldOrient[4] = {0, 0, 0, 0};
				if (Node* const common84 = ParamNode(CommonScriptNode, 0x84))
					common84->GetWorldOrient(worldOrient);
				Orientation orient{};
				Node* const ent40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
				if (ent40)
					ent40->GetOrient(orient);
				float orientBuf[4];
				std::memcpy(orientBuf, &orient, sizeof(orientBuf));
				const float cosVal = Helper_4659A0(-1.5707963705062866f);
				const float sinVal = Helper_465AA0(-1.5707963705062866f);
				float trig[4] = {
					orientBuf[0] * cosVal + orientBuf[2] * sinVal,
					orientBuf[1],
					-orientBuf[0] * sinVal + orientBuf[2] * cosVal,
					*(const float*)&worldOrient[3]};
				elem21->TriggerGlobalScript(0xF6, trig);
			}
			if (state <= 48 && !gate(48))
				return;
			local0 = 0;
			toTailA = true;
		}

		if (!toTailA)
			return;

		if (state <= 48)
		{
			if (local1 != 0 &&
			    parameters[0x10C / sizeof(uint32_t)] != 0)
			{
				Node* const target =
					(Node*)(uintptr_t)parameters[0x10C / sizeof(uint32_t)];
				sendLocalF6(target);
			}
		}
		if (state <= 49 && !gate(49))
			return;
		if (state <= 50)
		{
			if (local0 != 0)
			{
				if (Node* const node4C = ParamNode(node, 0x4C))
					node4C->TriggerGlobalScript(0x52B, nullptr);
				if (!gate(50))
					return;
			}
		}
		thread->SetCurrentStackState(0x33);
		thread->SetSleepTime(0.15f, false);
	}

	//  Purpose: paired state for method 0x35F (Handler_66C1C0
	//  thread) @0x66EE70: installs the pair
	//  (Handler_66C1C0 thread handler, Handler_66C0E0 state)
	//  for the current node with the phase -1 method-info
	//  record (@0x48CDF0) of GlobalScriptsArray[71]
	//  (@0xA3B8C0), then Decrease (tail jmp @0x48CD50).
	static void State_66EE70(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_66C1C0, -1, &Handler_66C0E0,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[71]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x527 (@0x66EEA0):
	//  seeds both truth locals to 1, copies this node's world
	//  pos into the vec local, builds the up-direction quat
	//  local via ConvertDirectionToWorldSpace + Helper_629AD0
	//  under CommonScriptNode. Journals 0x3C, zeroes
	//  params+0x10C, then switches on params+0x18: types 9
	//  (element 87), 0x35 (158), 0x49 (157), 0x4A (155), 0xA
	//  (86), 0x3E (217) resolve one Cache params+0x3F0
	//  element into params+0x10C (type 9 also sends 0xF6
	//  with a fresh up-quat packet); types 0x15/0x16 clear
	//  local1 and send 0xF6 up-quat packets to elements
	//  92/93/94 in turn; default clears local0. Tail: when
	//  local1 set and params+0x10C set, send 0xF6 {vec,quat}
	//  to it; when local0 set, trigger 0x52B on
	//  params+0x4C. Tail: Decrease (@0x48CD50).
	//  Approximation: the per-element up-quat packets reuse
	//  one component-level build (world pos + up conversion
	//  + 629AD0) for each element.
	static void State_66EEA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;

		int& local0 = thread->CurrentLocalSlot(0);
		int& local1 = thread->CurrentLocalSlot(1);
		float* const localVec = (float*)&thread->CurrentLocalSlot(2);
		float* const localQuat = (float*)&thread->CurrentLocalSlot(5);
		local0 = 1;
		local1 = 1;

		Vector4f worldPos;
		node->GetWorldPos(worldPos);
		localVec[0] = worldPos.x;
		localVec[1] = worldPos.y;
		localVec[2] = worldPos.z;
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			const float upVec[4] = {0.0f, 1.0f, 0.0f, 0.0f};
			int conv[6] = {0, 0, 0, *(const int*)&upVec[0],
			               *(const int*)&upVec[1], *(const int*)&upVec[2]};
			node->ConvertDirectionToWorldSpace(conv);
			float buf[7] = {0.0f, 0.0f, 0.0f, 0.0f,
			                *(const float*)&conv[0], *(const float*)&conv[1],
			                *(const float*)&conv[2]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629AD0(thread, buf);
			for (int i = 0; i < 4; ++i)
				localQuat[i] = buf[i];
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0x3C);
		parameters[0x10C / sizeof(uint32_t)] = 0;

		auto sendUpPacket = [&](Node* target) {
			if (!target)
				return;
			Vector4f wp;
			node->GetWorldPos(wp);
			Vector4f up;
			if (tBuiltin)
				tBuiltin->GetUpVector(up);
			int conv[6] = {0, 0, 0, *(const int*)&up.x,
			               *(const int*)&up.y, *(const int*)&up.z};
			node->ConvertDirectionToWorldSpace(conv);
			float buf[7] = {0.0f, 0.0f, 0.0f, 0.0f,
			                *(const float*)&conv[0], *(const float*)&conv[1],
			                *(const float*)&conv[2]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629AD0(thread, buf);
			float packet[7] = {wp.x, wp.y, wp.z, buf[0], buf[1], buf[2], buf[3]};
			target->TriggerGlobalScript(0xF6, packet);
		};
		auto resolveElem = [&](int index) -> Node* {
			Node* const elem = Cache3F0Elem(node, index);
			parameters[0x10C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)elem;
			return elem;
		};

		const uint32_t typeWord = parameters[0x18 / sizeof(uint32_t)];
		if (typeWord == 0x15 || typeWord == 0x16)
		{
			local1 = 0;
			sendUpPacket(resolveElem(92));
			sendUpPacket(resolveElem(93));
			sendUpPacket(resolveElem(94));
		}
		else if (typeWord == 9)
		{
			Node* const elem = resolveElem(87);
			sendUpPacket(elem);
		}
		else if (typeWord == 0x35)
		{
			resolveElem(158);
		}
		else if (typeWord == 0x49)
		{
			resolveElem(157);
		}
		else if (typeWord == 0x4A)
		{
			resolveElem(155);
		}
		else if (typeWord == 0xA)
		{
			resolveElem(86);
		}
		else if (typeWord == 0x3E)
		{
			resolveElem(217);
		}
		else
		{
			local0 = 0;
		}

		if (local1 != 0 &&
		    parameters[0x10C / sizeof(uint32_t)] != 0)
		{
			Node* const target =
				(Node*)(uintptr_t)parameters[0x10C / sizeof(uint32_t)];
			float packet[7] = {localVec[0], localVec[1], localVec[2],
			                   localQuat[0], localQuat[1], localQuat[2], localQuat[3]};
			target->TriggerGlobalScript(0xF6, packet);
		}
		if (local0 != 0)
		{
			if (Node* const node4C = ParamNode(node, 0x4C))
				node4C->TriggerGlobalScript(0x52B, nullptr);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x670B10):
	//  runs the sub-node resolver Local_66F9B0(thread,
	//  &outLocal) (the success-flag word is written by the
	//  helper but discarded here, as native), then
	//  DecreaseStateMessageCount (tail jmp @0x48CD50).
	static void State_670B10(ScriptThread* thread, void*)
	{
		int outFlag = 0;
		Local_66F9B0(thread, &outFlag);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x670B30):
	//  direct-sends -4 (@0x869E60) to params+0x34 with null
	//  args; then triggers global script 0x11E (null args)
	//  on params+0x30, params+0x4C, and (when set)
	//  params+0x38, params+0x3C, params+0x2C in order,
	//  bailing to Decrease on any saved callstack ref;
	//  when params+0x2C is set also
	//  CallPropertySetter(0xA0C, params+0x74 word) on it.
	//  Finally installs the pair (Handler_6691A0,
	//  Handler_66C0E0) phase 0 (@0x48CE10) for the current
	//  node with GlobalScriptsArray[71], then Decrease.
	static void State_670B30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;

		SendScript869E60(ParamNode(node, 0x34), -4, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		auto trigger11E = [&](Node* target) -> bool {
			if (target)
				target->TriggerGlobalScript(0x11E, nullptr);
			return !thread->HasCallStackRef();
		};

		if (!trigger11E(ParamNode(node, 0x30)) ||
		    !trigger11E(ParamNode(node, 0x4C)))
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (parameters[0x38 / sizeof(uint32_t)] != 0 &&
		    !trigger11E(ParamNode(node, 0x38)))
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (parameters[0x3C / sizeof(uint32_t)] != 0 &&
		    !trigger11E(ParamNode(node, 0x3C)))
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (parameters[0x2C / sizeof(uint32_t)] != 0)
		{
			if (!trigger11E(ParamNode(node, 0x2C)))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (Node* const node2C = ParamNode(node, 0x2C))
				node2C->CallPropertySetter(0xA0C,
					&parameters[0x74 / sizeof(uint32_t)]);
		}

		thread->StoreMethodInformation(&Handler_6691A0, 0, &Handler_66C0E0,
		                               node, (Scriptbaked*)GlobalScriptsArray[71]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x670C20):
	//  runs Local_670A00(thread, 0), then
	//  DecreaseStateMessageCount (tail jmp @0x48CD50).
	static void State_670C20(ScriptThread* thread, void*)
	{
		Local_670A00(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x35F (Handler_6691A0
	//  thread) @0x670C40: installs the pair (Handler_6691A0,
	//  Handler_66C0E0) phase 0 (@0x48CE10) for the current
	//  node with GlobalScriptsArray[71] (@0xA3B8C0), then
	//  Decrease (tail jmp @0x48CD50).
	static void State_670C40(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_6691A0, 0, &Handler_66C0E0,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[71]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xD7 (@0x670C70):
	//  copies args vectors (args+0x10 and args+0x1C) into the
	//  thread local slot, runs Local_66F700(thread, packet)
	//  with CurrentScriptNode saved/restored through the
	//  call. When params+0x30 is set: HasPropertyId
	//  (@0x86A130, Cache params+0xCC) on the args node
	//  ([args+8]); on hit, polls its property 0
	//  (@0x869E80): 0xD -> scale = args[0] * poll2 of the
	//  Cache params+0x46C element 1 (journal 0xFB); 1 ->
	//  when the slot vec equals the zero vector, computes
	//  (argsNode world pos - this node world pos + up) *
	//  (args[0]*0.03 + 0.4) into the slot (fabs on y) else
	//  falls to the journal-0xFB path; other values take
	//  the journal-0xFB path: element at poll0 of the
	//  Cache params+0x46C list (span check params+0x18 !=
	//  0x60), poll2 scale. On miss: scale = args[0].
	//  CallPropertySetter(0x64A, scale), (0x64B, args[1]),
	//  (0x64C, args[2]) on params+0x30; journal 0xF6 on
	//  Cache params+0x458, read element 5's property 0x191
	//  (@0x86A6A0) and CallPropertySetter(0x64E, slot /
	//  that) on params+0x30; AddScriptProperty(4,
	//  args+0x1C vec) and (5, args+0x28) on params+0x30;
	//  trigger 0x534 on params+0x30. Tail: Decrease.
	//  Approximation: the type-1 vec==zero / diff-scale
	//  SSE segment is component-level.
	static void State_670C70(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		const float* const argsF = (const float*)args;

		float* const slotVec = (float*)&thread->CurrentLocalSlot(0);
		{
			const float* const vec10 = (const float*)((const char*)args + 0x10);
			slotVec[0] = vec10[0];
			slotVec[1] = vec10[1];
			slotVec[2] = vec10[2];
		}
		{
			float packet[7] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
			const float* const vec1C = (const float*)((const char*)args + 0x1C);
			const float* const vec10 = (const float*)((const char*)args + 0x10);
			packet[0] = vec1C[0];
			packet[1] = vec1C[1];
			packet[2] = vec10[1];
			packet[3] = vec1C[2];
			packet[4] = vec10[0];
			packet[5] = vec10[2];
			packet[6] = vec10[3];
			ScriptThread::CurrentScriptNode = node;
			Local_66F700(thread, packet);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (parameters[0x30 / sizeof(uint32_t)] == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* const target30 = ParamNode(node, 0x30);
		Node* const hitNode = (Node*)(uintptr_t)*(const uint32_t*)((const char*)args + 8);
		int ga[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
		if (hitNode && (uintptr_t)hitNode >= 0x1000000)
			hitNode->HasPropertyId(ga);

		float scale = argsF[0];
		bool resolved = false;
		if (ga[0] != 0 && hitNode)
		{
			uint32_t poll0 = 0;
			PollWord_869E80(hitNode, 0, poll0);
			if (poll0 == 0xD)
			{
				Node* const cache46C = ParamNode(CacheScriptNode, 0x46C);
				if (cache46C)
					cache46C->_86B4B0(0xFB);
				Node* const elem1 = ListElement65(
					ParamNode(CacheScriptNode, 0x46C), 1);
				uint32_t poll2 = 0;
				if (elem1)
					PollWord_869E80(elem1, 2, poll2);
				scale = argsF[0] * *(const float*)&poll2;
				resolved = true;
			}
			else if (poll0 == 1)
			{
				Vector4f zeroVec;
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				if (slotVec[0] == zeroVec.x && slotVec[1] == zeroVec.y &&
				    slotVec[2] == zeroVec.z)
				{
					Vector4f nodePos, hitPos;
					node->GetWorldPos(nodePos);
					hitNode->GetWorldPos(hitPos);
					Vector4f upVec;
					if (tBuiltin)
						tBuiltin->GetUpVector(upVec);
					const float factor = argsF[0] * 0.03f + 0.4f;
					slotVec[0] = (hitPos.x - nodePos.x + upVec.x) * factor;
					slotVec[1] = (hitPos.y - nodePos.y + upVec.y) * factor;
					slotVec[2] = (hitPos.z - nodePos.z + upVec.z) * factor;
					slotVec[1] = slotVec[1] < 0.0f ? -slotVec[1] : slotVec[1];
				}
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}
		if (!resolved)
		{
			Node* const cache46C = ParamNode(CacheScriptNode, 0x46C);
			if (cache46C)
				cache46C->_86B4B0(0xFB);
			uint32_t poll0b = 0;
			if (hitNode)
				PollWord_869E80(hitNode, 0, poll0b);
			Node* const elemIdx = ListElement65(
				ParamNode(CacheScriptNode, 0x46C), (int)poll0b);
			if (elemIdx && parameters[0x18 / sizeof(uint32_t)] != 0x60)
			{
				if (cache46C)
					cache46C->_86B4B0(0xFB);
				uint32_t poll0c = 0;
				if (hitNode)
					PollWord_869E80(hitNode, 0, poll0c);
				Node* const elemIdx2 = ListElement65(
					ParamNode(CacheScriptNode, 0x46C), (int)poll0c);
				uint32_t poll2 = 0;
				if (elemIdx2)
					PollWord_869E80(elemIdx2, 2, poll2);
				scale = argsF[0] * *(const float*)&poll2;
			}
		}

		if (target30)
		{
			target30->CallPropertySetter(0x64A, &scale);
			target30->CallPropertySetter(0x64B, &argsF[1]);
			target30->CallPropertySetter(0x64C, &argsF[2]);

			if (Node* const cache458 = ParamNode(CacheScriptNode, 0x458))
				cache458->_86B4B0(0xF6);
			Node* const elem5 = ListElement65(ParamNode(CacheScriptNode, 0x458), 5);
			float prop191 = 0.0f;
			if (elem5)
				elem5->GetScriptEntityPropertyValue(0x191, (uint8_t*)&prop191);
			float scaledVec[3] = {slotVec[0], slotVec[1], slotVec[2]};
			if (prop191 != 0.0f)
			{
				const float inv = 1.0f / prop191;
				scaledVec[0] *= inv;
				scaledVec[1] *= inv;
				scaledVec[2] *= inv;
			}
			target30->CallPropertySetter(0x64E, scaledVec);
			AddProp869EA0(target30, 4, (const char*)args + 0x1C);
			AddProp869EA0(target30, 5, (const char*)args + 0x28);
			target30->TriggerGlobalScript(0x534, nullptr);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x531 (@0x671410):
	//  triggers 0x167 with a 1 word on this node. When
	//  params+0x7C is set: runs Local_668BA0(thread, 0)
	//  (saved-ref bail), then when 50.0 > this node's
	//  GetLodDistance (@0x493F70): direct-sends -6 to the
	//  Cache params+0x260 node's params+0x14 node with
	//  {0.6f, 1.0f, node}; when params+0x20 is set and its
	//  HasPropertyId (@0x86A130, Cache params+0xD4) hits
	//  with poll1 == 7 and Rand_number (@484FA0) < 0.05,
	//  direct-sends -13 to the Cache params+0x280 node
	//  with {0.5f}. When params+0x68 is set: triggers
	//  0x535 on it with {params+0x18,+0x1C,+0x20, worldPos}.
	//  Finally installs the pair (Handler_66C0E0,
	//  Handler_66C1C0) phase -1 (@0x48CDF0) with
	//  GlobalScriptsArray[71]. Tail: Decrease.
	static void State_671410(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;

		{
			int one = 1;
			node->TriggerGlobalScript(0x167, &one);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (parameters[0x7C / sizeof(uint32_t)] != 0)
		{
			ScriptThread::CurrentScriptNode = node;
			Local_668BA0(thread, 0);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			if (50.0f > node->GetLodDistance())
			{
				Node* const cache260 = ParamNode(CacheScriptNode, 0x260);
				Node* const target =
					cache260 ? ParamNode(cache260, 0x14) : nullptr;
				float sendBuf[3] = {0.6f, 1.0f, 0.0f};
				*(uint32_t*)&sendBuf[2] = (uint32_t)(uintptr_t)node;
				SendScript869E60(target, -6, sendBuf);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}

				if (parameters[0x20 / sizeof(uint32_t)] != 0)
				{
					Node* const node20 = ParamNode(node, 0x20);
					int ga[2] = {0, (int)ParamWord(CacheScriptNode, 0xD4)};
					if (node20)
						node20->HasPropertyId(ga);
					if (ga[0] != 0 && node20)
					{
						uint32_t poll1 = 0;
						PollWord_869E80(node20, 1, poll1);
						if (poll1 == 7)
						{
							float randValue = 0.0f;
							if (tBuiltin)
								tBuiltin->Rand_number(&randValue);
							if (!(0.05f <= randValue))
							{
								float halfBuf = 0.5f;
								SendScript869E60(ParamNode(CacheScriptNode, 0x280),
								                 -13, &halfBuf);
								if (thread->HasCallStackRef())
								{
									thread->DecreaseStateMessageCount();
									return;
								}
							}
						}
					}
				}
			}
		}

		if (parameters[0x68 / sizeof(uint32_t)] != 0)
		{
			Vector4f worldPos;
			node->GetWorldPos(worldPos);
			int trigBuf[6] = {
				(int)parameters[0x18 / sizeof(uint32_t)],
				(int)parameters[0x1C / sizeof(uint32_t)],
				(int)parameters[0x20 / sizeof(uint32_t)],
				*(const int*)&worldPos.x, *(const int*)&worldPos.y,
				*(const int*)&worldPos.z};
			if (Node* const node68 = ParamNode(node, 0x68))
				node68->TriggerGlobalScript(0x535, trigBuf);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		thread->StoreMethodInformation(&Handler_66C0E0, -1, &Handler_66C1C0,
		                               node, (Scriptbaked*)GlobalScriptsArray[71]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Destroyable_Object", "Node", false, true);
		inst->AddMember(0x373, (char*)"6", 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x1301, nullptr, 0);
		inst->AddMember(0x1302, nullptr, 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x616, nullptr, 0);
		inst->AddMember(0x625, nullptr, 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0xf5, nullptr, 0);
		inst->AddMember(0x1306, nullptr, 0);
		inst->AddMember(0x1307, nullptr, 0);
		inst->AddMember(0x62a, (char*)"2", 0);
		inst->AddMember(0x62b, (char*)"0", 0);
		inst->AddMember(0x1308, nullptr, 0);
		inst->AddMember(0x62d, nullptr, 0);
		inst->AddMember(0x1309, nullptr, 0);
		inst->AddMember(0x130a, nullptr, 0);
		inst->AddMember(0x130b, nullptr, 0);
		inst->AddMember(0x130c, nullptr, 0);
		inst->AddMember(0x130d, nullptr, 0);
		inst->AddMember(0x12ff, (char*)"false", 0);
		inst->AddMember(0x5bd, nullptr, 0);
		inst->AddMember(0x639, (char*)"true", 0);
		inst->AddMember(0x2a8, nullptr, 0);
		inst->AddMember(0xa0c, (char*)"2", 0);
		inst->AddMember(0x12dc, nullptr, 0);
		inst->AddMember(0xab9, nullptr, 0);
		inst->AddMember(0xaba, nullptr, 0);
		inst->AddMember(0x130e, nullptr, 0);
		inst->AddMember(0x12ef, nullptr, 0);
		inst->AddMember(0x1300, nullptr, 0);
		inst->AddMember(0x130f, nullptr, 0);
		inst->AddMember(0x12eb, nullptr, 0);
		inst->AddMember(0x1303, nullptr, 0);
		inst->AddMember(0x1305, nullptr, 0);
		inst->AddMember(0x12fc, nullptr, 0);
		inst->AddMember(0x12fd, nullptr, 0);
		inst->AddMember(0x12fe, nullptr, 0);
		inst->AddMember(0x1304, nullptr, 0);
		inst->AddMember(0x12ed, (char*)"1.000000", 0);
		inst->AddMember(0x1310, (char*)"0.000000", 0);
		inst->AddMember(0x1311, (char*)"0.000000", 0);
		inst->AddMember(0x618, nullptr, 0);
		inst->AddMember(0x1312, (char*)"0.000000", 0);
		inst->AddMember(0x1313, (char*)"0.000000", 0);
		inst->AddMember(0x1314, (char*)"0.000000", 0);
		inst->AddMember(0x1315, (char*)"0.000000", 0);
		inst->AddMember(0x1316, (char*)"0.000000", 0);
		inst->AddMember(0x1317, nullptr, 0);
		inst->AddMember(0xab3, nullptr, 0);
		inst->AddMember(0x637, (char*)"false", 0);
		inst->AddMember(0x12f0, (char*)"false", 0);
		inst->AddMember(0x1318, nullptr, 0);
		inst->AddMember(0x1319, nullptr, 0);
		inst->AddMember(0x131a, nullptr, 0);
		inst->AddMember(0x131b, nullptr, 0);
		inst->AddMember(0x12e4, nullptr, 0);
		inst->AddMember(0x131c, nullptr, 0);
		inst->AddMember(0x12e5, nullptr, 0);
		inst->AddMember(0x12e7, nullptr, 0);
		inst->AddMember(0x131d, nullptr, 0);
		inst->AddMember(0x191, nullptr, 0);
		inst->AddMember(0x619, nullptr, 0);
		inst->AddMember(0x94b, nullptr, 0);
		inst->AddMember(0x94c, nullptr, 0);
		inst->AddMember(0x131e, nullptr, 0);
		inst->AddMember(0x131f, nullptr, 0);
		inst->AddMember(0x1320, nullptr, 0);
		inst->AddMember(0x1321, nullptr, 0);
		inst->AddMember(0x12dd, nullptr, 0);
		inst->AddMember(0x12ee, nullptr, 0);
		inst->AddMember(0x1322, nullptr, 0);
		inst->AddMember(0xab8, nullptr, 0);
		inst->AddMember(0xab7, nullptr, 0);
		inst->AddMember(0x12de, (char*)"false", 0);
		inst->AddMember(0x62e, nullptr, 0);
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0x6ed, (char*)"false", 0);
		inst->SetField60(&Handler_6691A0);
		inst->AddMethod(0xc0, &Handler_6691A0, &State_66A5A0);
		inst->AddMethod(0xc1, &Handler_6691A0, &State_66A5C0);
		inst->AddMethod(0xd7, &Handler_66C0E0, &State_670C70);
		inst->AddMethod(0x13a, &Handler_6691A0, &State_670B10);
		inst->AddMethod(0x13c, &Handler_6691A0, &State_669280);
		inst->AddMethod(0x144, &Handler_6691A0, &State_670C20);
		inst->AddMethod(0x161, &Handler_6691A0, &State_670B30);
		inst->AddMethod(0x167, &Handler_6691A0, &State_66A500);
		inst->AddMethod(0x168, &Handler_6691A0, &State_66A580);
		inst->AddMethod(0x1d1, &Handler_6691A0, &State_66BE40);
		inst->AddMethod(0x1da, &Handler_6691A0, &State_669550);
		inst->AddMethod(0x1e7, &Handler_6691A0, &State_66A470);
		inst->AddMethod(0x317, &Handler_6691A0, &State_6695F0);
		inst->AddMethod(0x31a, &Handler_6691A0, &State_6698F0);
		inst->AddMethod(0x35f, &Handler_6691A0, &State_670C40);
		inst->AddMethod(0x35f, &Handler_66C1C0, &State_66EE70);
		inst->AddMethod(0x527, &Handler_66C1C0, &State_66EEA0);
		inst->AddMethod(0x530, &Handler_6691A0, &State_66A600);
		inst->AddMethod(0x531, &Handler_66C0E0, &State_671410);
		inst->AddLocal(&Handler_6691A0, tEntity);
		inst->AddLocal(&Handler_6691A0, tEntity);
		inst->AddLocal(&Handler_6691A0, tEntity);
		inst->AddLocal(&Handler_6691A0, tINTEGER);
		inst->AddLocal(&Handler_6691A0, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_6691A0, tNUMBER);
		inst->AddLocal(&Handler_6691A0, tVECTOR);
		inst->AddLocal(&Handler_6691A0, tNUMBER);
		inst->AddLocal(&Handler_6691A0, tVECTOR);
		inst->AddLocal(&Handler_6691A0, tVECTOR);
		inst->AddLocal(&Handler_6691A0, tINTEGER);
		inst->AddLocal(&Handler_6691A0, tINTEGER);
		inst->AddLocal(&Handler_6691A0, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_6691A0, tINTEGER);
		inst->AddLocal(&Handler_66C0E0, tVECTOR);
		inst->AddLocal(&Handler_66C1C0, tTRUTH);
		inst->AddLocal(&Handler_66C1C0, tTRUTH);
		inst->AddLocal(&Handler_66C1C0, tVECTOR);
		inst->AddLocal(&Handler_66C1C0, tQUATERNION);
		inst->CalculateSize();
		return inst;
	};
};

Destroyable_Object::Create();
