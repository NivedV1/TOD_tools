class trafficsystem_admin : public Scriptbaked
{
public:
	//  Purpose: RigidBody accessor shim used by the traffic helpers
	//  (RigidBody.h is not visible in the script TU; mangled name
	//  verified against RigidBody.cpp.o, car_move_ctrl precedent).
	const Vector4f GetLinearVelocity_4CEEF0() const asm("_ZNK9RigidBody17GetLinearVelocityEv");

	//  Purpose: heap-plausibility for a param-slot Node* word
	//  (port-side; real nodes are heap objects far above 16MB,
	//  4-aligned -- unresolved VM-populated slots hold ids/small
	//  ints like 0x65 that crash on any member dereference).
	static bool PlausibleNode(Node* node)
	{
		return node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0;
	}

	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	//  The returned word is filtered to live registered nodes
	//  (unresolved slots hold serialized ids in the port).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!PlausibleNode(node) || !node->m_Parameters)
			return nullptr;
		Node* word = (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)];
		return Node::IsLiveRegisteredNode(word) ? word : nullptr;
	}

	//  Purpose: read one parameters word at a byte offset
	//  (null-guarded; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (PlausibleNode(node) && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (native passes a stack slot it then tests).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (PlausibleNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll one script-entity property word
	//  (@0x86A6A0 GetScriptEntityPropertyValue) into a zeroed
	//  word (camera_system PollPropNode_86A6A0 precedent).
	static uint32_t GetPropWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (PlausibleNode(node))
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: test HasPropertyId (@0x86A130) for a property id
	//  word on a node, returning ga[0] (0 for a null node,
	//  port-side guard; target_system_database precedent).
	static int HasPropId_86A130(Node* node, uint32_t propertyId)
	{
		int ga[2] = {0, (int)propertyId};
		if (PlausibleNode(node))
			node->HasPropertyId(ga);
		return ga[0];
	}

	//  Purpose: call a property setter (@0x86A6C0
	//  CallPropertySetter) on a node with one word of payload;
	//  null node is a port-side guard (native dereferences).
	static void CallSetter_86A6C0(Node* node, uint32_t propertyIndex, uint32_t value)
	{
		if (PlausibleNode(node))
			node->CallPropertySetter((unsigned short)propertyIndex, &value);
	}

	//  Purpose: add one script property (@0x869EA0
	//  AddScriptProperty) on a node (target_system_database
	//  AddProp_869EA0 precedent); null guards are port-side.
	static void AddProp_869EA0(Node* node, uint32_t propertyIndex, uint32_t value)
	{
		if (PlausibleNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, &value);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args)
	//  (bird_root SendScript precedent); null guards port-side.
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: element size in dwords of a list type
	//  ([type+0x24]); 0 for a null type (port-side guard).
	static int ListElemSizeDwords(DataType* type)
	{
		return type ? *(const int*)((const char*)type + 0x24) : 0;
	}

	//  Purpose: raw list(entity) count for a native-layout list
	//  storage word: [storage+8] / elemSizeDwords
	//  (target_system_database RawListCount precedent).
	static int RawListCount(uint32_t storageWord, DataType* type)
	{
		const int elemSize = ListElemSizeDwords(type);
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0)
			return 0;
		//  Port ListType storage is a std::vector<char>* (ReturnNew);
		//  the native [storage+8] word count does not exist here, so
		//  count = size / (elemSize*4) with a heap-plausibility guard.
		const auto* list = (const std::vector<char>*)(uintptr_t)storageWord;
		return (int)(list->size() / ((size_t)elemSize * 4));
	}

	//  Purpose: pointer to the raw element slot at an index in
	//  a native-layout list storage word (buffer =
	//  [[storage+4]+4], slot = buffer + elemSize*index*4);
	//  null when any link is missing (port-side).
	static uint32_t* RawListElemPtr(uint32_t storageWord, int index, DataType* type)
	{
		const int elemSize = ListElemSizeDwords(type);
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0 || index < 0)
			return nullptr;
		//  Port ListType storage is a std::vector<char>* element
		//  buffer (see RawListCount); bounds-checked slot.
		auto* list = (std::vector<char>*)(uintptr_t)storageWord;
		const size_t stride = (size_t)elemSize * 4;
		if (((size_t)index + 1) * stride > list->size())
			return nullptr;
		return (uint32_t*)(list->data() + (size_t)index * stride);
	}

	//  Purpose: raw element word at an index (see
	//  RawListElemPtr); 0 when the slot is unavailable.
	static uint32_t RawListElemWord(uint32_t storageWord, int index, DataType* type)
	{
		uint32_t* const slot = RawListElemPtr(storageWord, index, type);
		return slot ? *slot : 0;
	}

	//  Purpose: list(index) lookup of a value word in a
	//  list(entity) word via operation 7 on
	//  GlobalScriptsArray[65], repo pointer-array convention
	//  (global_prop_list State_6890B0 precedent); -1 when the
	//  type/list is missing (port-side guard).
	static int List65IndexOf(uint32_t value, uint32_t listWord)
	{
		int index = -1;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType && listWord)
		{
			int v = (int)value;
			int lw = (int)listWord;
			int* pp[3] = {&index, &v, &lw};
			listType->PerformOperation(7, pp);
		}
		return index;
	}

	//  Purpose: push_back a value word onto a list word via
	//  operation 9 on the given list type, repo pointer-array
	//  convention, storing the (possibly relocated) list word
	//  back (global_prop_list State_689060 precedent).
	static void ListPushBack(DataType* type, uint32_t value, uint32_t& listWord)
	{
		if (type)
		{
			int lw = (int)listWord;
			int* pp[2] = {(int*)(intptr_t)value, &lw};
			type->PerformOperation(9, pp);
			listWord = (uint32_t)lw;
		}
	}

	//  Purpose: erase the element at an index from a
	//  list(entity) word via operation 4 on
	//  GlobalScriptsArray[65], repo pointer-array convention
	//  (ScriptThread FilterListPair adaptation precedent).
	static void List65Erase(int index, uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType && listWord)
		{
			int lw = (int)listWord;
			int* pp[2] = {&index, &lw};
			listType->PerformOperation(4, pp);
		}
	}

	//  Purpose: clear a list word in place via operation 3 on
	//  the given list type, repo pointer-array convention
	//  (target_ctrl ParamEntityListClear precedent).
	static void ListClear(DataType* type, uint32_t& listWord)
	{
		if (type && listWord)
		{
			int* pp[1] = {(int*)&listWord};
			type->PerformOperation(3, pp);
		}
	}

	//  Purpose: matrix-to-quaternion conversion @0x46BB10 (per-file
	//  copy; native __thiscall(out, matrix), helper takes (m, out)):
	//  reads the 3x3 rotation part of a row-major 4x4 float matrix and
	//  writes (x,y,z,w) to out4 (vehicle_placeholder Helper_46BB10
	//  precedent).
	static void Helper_46BB10(const float* m, float* out4)
	{
		const float trace = m[0] + m[5] + m[10];
		if (trace > 0.0f)
		{
			const float s = sqrtf(trace + 1.0f) * 2.0f;
			out4[3] = 0.25f * s;
			out4[0] = (m[9] - m[6]) / s;
			out4[1] = (m[2] - m[8]) / s;
			out4[2] = (m[7] - m[1]) / s;
		}
		else if (m[0] > m[5] && m[0] > m[10])
		{
			const float s = sqrtf(1.0f + m[0] - m[5] - m[10]) * 2.0f;
			out4[3] = (m[9] - m[6]) / s;
			out4[0] = 0.25f * s;
			out4[1] = (m[1] + m[4]) / s;
			out4[2] = (m[2] + m[8]) / s;
		}
		else if (m[5] > m[10])
		{
			const float s = sqrtf(1.0f + m[5] - m[0] - m[10]) * 2.0f;
			out4[3] = (m[2] - m[8]) / s;
			out4[0] = (m[1] + m[4]) / s;
			out4[1] = 0.25f * s;
			out4[2] = (m[6] + m[9]) / s;
		}
		else
		{
			const float s = sqrtf(1.0f + m[10] - m[0] - m[5]) * 2.0f;
			out4[3] = (m[7] - m[1]) / s;
			out4[0] = (m[2] + m[8]) / s;
			out4[1] = (m[6] + m[9]) / s;
			out4[2] = 0.25f * s;
		}
	}

	//  Purpose: 16-byte (4-word) copy @0x48F2C0 (ecx = dst, pushed
	//  src; callee pops the source). Used to snapshot an
	//  Orientation into a frame region.
	static void CopyVec16_48F2C0(float* dst, const float* src)
	{
		dst[0] = src[0];
		dst[1] = src[1];
		dst[2] = src[2];
		dst[3] = src[3];
	}

	//  Purpose: vec3 copy @0x484ED0 (ecx = dst, pushed src):
	//  dst[0..2] = src[0..2] (camera_system Helper_484ED0 copy).
	static void CopyVec3_484ED0(float* dst, const float* src)
	{
		dst[0] = src[0];
		dst[1] = src[1];
		dst[2] = src[2];
	}

	//  Purpose: signed angle between two vectors @0x62B3A0
	//  (cdecl (thread, p); p = {out, v1.xyz, v2.xyz}): clamps the
	//  dot product to [-1,1], takes acos, flips the sign when the
	//  z component of v1 x v2 is negative, writes p[0].
	static void Helper_62B3A0(ScriptThread*, float* p = nullptr)
	{
		if (!p)
			return;
		const float v1x = p[1];
		const float v1y = p[2];
		const float v1z = p[3];
		const float v2x = p[4];
		const float v2y = p[5];
		const float v2z = p[6];
		float dot = v1x * v2x + v1y * v2y + v1z * v2z;
		if (dot < -1.0f)
			dot = -1.0f;
		else if (dot > 1.0f)
			dot = 1.0f;
		float angle = acosf(dot);
		if (v1z * v2x - v2z * v1x < 0.0f)
			angle = -angle;
		p[0] = angle;
	}

	//  Purpose: native 0x62E140 disable helper (bird_root
	//  Helper_62E140 precedent): node = CurrentScriptNode; bail
	//  when target == node params[0x84], node params[0x88] != 0,
	//  or target == 0; else target SetFlags((flags & 0xFFE) | 1),
	//  setting the Disable bit 0.
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xffe) | 1));
	}

	//  Purpose: native 0x62E110 enable helper (barrel_respawn_
	//  manager Helper_62E110 precedent, the @0x44F946 thunk
	//  body): clear the target node's Disable bit via
	//  SetFlags(flags & 0xFFE) unless Common params+0x88 is set.
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		if (CommonScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: one native gate check (thread+0x3C saved-
	//  callstack ref present -> PopFromStackAndSetCurrent(n)
	//  @48E8F0): returns -1 for the pop-exit path, 1 for a plain
	//  return, 0 to continue (trackMoveCtrl GatePop precedent,
	//  used by the large jump-table handler @0x7D4600 below).
	static int GatePop(ScriptThread* thread, int n)
	{
		if (!thread || !thread->HasCallStackRef())
			return 0;
		const int result = thread->PopFromStackAndSetCurrent(n);
		if (result == -1)
			return -1;
		if (result == 1)
			return 1;
		return 0;
	}

	//  Purpose: script-local timer helper @0x7C8040 (cdecl
	//  (thread, 0); called by Handler_7D4600 stage @0x7D4758,
	//  objdump): journals 0x12 on this node, accumulates
	//  Scene::TimePassed (@A3DCC4) into params+0x54 (float); in
	//  mode params+0x50 == 0 past params+0x44 it journals 0x12,
	//  zeroes params+0x54 and sets mode 1; in mode 1 past
	//  params+0x48 it journals 0x12, zeroes params+0x54 and
	//  mode, then toggles params+0x4C (journalling 0x10 first,
	//  setting it when clear, clearing it when exactly 1).
	static void Helper_7C8040(ScriptThread*, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto paramF = [&](int off) -> float& {
			return *reinterpret_cast<float*>(&params[off / sizeof(uint32_t)]);
		};
		node->_86B4B0(0x12);
		paramF(0x54) += Scene::TimePassed;
		const float elapsed = paramF(0x54);
		const int mode = (int)params[0x50 / sizeof(uint32_t)];
		if (mode == 0)
		{
			if (!(elapsed > paramF(0x44)))
				return;
			node->_86B4B0(0x12);
			paramF(0x54) = 0.0f;
			params[0x50 / sizeof(uint32_t)] = 1;
			return;
		}
		if (mode != 1)
			return;
		if (!(elapsed > paramF(0x48)))
			return;
		node->_86B4B0(0x12);
		paramF(0x54) = 0.0f;
		const int sub = (int)params[0x4C / sizeof(uint32_t)];
		params[0x50 / sizeof(uint32_t)] = 0;
		if (sub == 0)
		{
			node->_86B4B0(0x10);
			params[0x4C / sizeof(uint32_t)] = 1;
		}
		else if (sub == 1)
		{
			node->_86B4B0(0x10);
			params[0x4C / sizeof(uint32_t)] = 0;
		}
	}

	//  Purpose: float chase helper @0x7C8120 (single pointer
	//  argument, objdump): buf = {out, x, target, scale}. When
	//  -0.5f > x the target is stored straight out. Otherwise
	//  the step scale is multiplied by 6 / 4 / 2 while
	//  |x-target| exceeds 12 / 8 / 4, then x moves toward the
	//  target by TimePassed*scale (up) or
	//  TimePassed*scale*1.5f (down), clamped at the target and
	//  stored to buf[0]. Called by Helper_7CF4C0.
	static void Helper_7C8120(float* buf)
	{
		if (!buf)
			return;
		const float target = buf[2];
		float x = buf[1];
		if (-0.5f > x)
		{
			buf[0] = target;
			return;
		}
		float scale = buf[3];
		const float dist = fabsf(x - target);
		if (dist > 12.0f)
			scale *= 6.0f;
		else if (dist > 8.0f)
			scale *= 4.0f;
		else if (dist > 4.0f)
			scale *= 2.0f;
		if (x <= target)
		{
			x += Scene::TimePassed * scale;
			if (x > target)
				x = target;
		}
		else
		{
			x -= Scene::TimePassed * scale * 1.5f;
			if (x < target)
				x = target;
		}
		buf[0] = x;
	}

	//  Purpose: tiny zeroing helper @0x7C82B0 (no direct caller
	//  in the unpacked text; objdump): *(int*)arg = 0.
	static void Helper_7C82B0(int* buf)
	{
		if (buf)
			buf[0] = 0;
	}

	//  Purpose: script-local helper @0x7C82C0 (cdecl
	//  (thread, buf), buf[0] = node; entry is a thunk jmp to
	//  @0x47B786 whose plaintext continuation is at @0x7C82C8,
	//  objdump): when buf[0] does not HasPropertyId
	//  (Cache params+0x1B4), disables it via Helper_62E140
	//  under Common, journals 1 on this node and push_backs it
	//  onto params+0x10. Otherwise polls property 5 on it
	//  (zero -> return); when the property-5 node's
	//  HasPropertyId(Cache+0x1B4) is clear it disables
	//  poll5(node) under Common; when set it polls property 5
	//  twice more and, unless the second is zero, disables
	//  poll5(first poll) under Common.
	static void Helper_7C82C0(ScriptThread* thread, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const target = (Node*)(uintptr_t)(uint32_t)buf[0];
		const uint32_t cacheProp = ParamWord(CacheScriptNode, 0x1B4);
		auto poll5 = [&](Node* n) -> uint32_t {
			uint32_t out = 0;
			PollWord_869E80(n, 5, out);
			return out;
		};
		auto disableUnderCommon = [&](uint32_t word) {
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			int slot = (int)word;
			Helper_62E140(thread, &slot);
		};

		if (HasPropId_86A130(target, cacheProp) == 0)
		{
			disableUnderCommon((uint32_t)(uintptr_t)target);
			if (thread && thread->HasCallStackRef())
				return;
			node->_86B4B0(1);
			ListPushBack((DataType*)GlobalScriptsArray[65],
			             (uint32_t)(uintptr_t)target,
			             params[0x10 / sizeof(uint32_t)]);
			return;
		}
		if (poll5(target) == 0)
			return;
		Node* const second = (Node*)(uintptr_t)poll5(target);
		if (HasPropId_86A130(second, cacheProp) == 0)
		{
			disableUnderCommon(poll5(target));
			return;
		}
		const uint32_t first = poll5(target);
		if (poll5(target) == 0)
			return;
		(void)poll5(target);
		disableUnderCommon(poll5((Node*)(uintptr_t)first));
	}

	//  Purpose: script-local init helper @0x7C8490 (cdecl
	//  (thread, buf); called by State_7C8E30, objdump):
	//  journals 0, clears params+0x0C, journals 0x10 and 0x11
	//  (zeroing params+0x4C/+0x50), FindNode_Impl("SpatialDummy")
	//  on this node into params+0x78 (journal 0x1B), then for
	//  each of 21 names (Police, Ambulance, CesarMoralez,
	//  horn30/15/31/10/12/33/19/21/22, horn26/18/28/34, horn22
	//  again, horn04/05/02/24): journals 0x146 on the Cache
	//  node, clears Cache params+0x598, FindNode_Impl(name) on
	//  Cache params+0x344 and push_backs the result onto the
	//  Cache+0x598 list, bailing on a set saved callstack ref
	//  after each step. On completion writes 1 into *buf.
	static void Helper_7C8490(ScriptThread* thread, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];

		node->_86B4B0(0);
		{
			uint32_t listWord = params[0x0C / sizeof(uint32_t)];
			ListClear(listType, listWord);
		}
		node->_86B4B0(0x10);
		node->_86B4B0(0x11);
		params[0x4C / sizeof(uint32_t)] = 0;
		params[0x50 / sizeof(uint32_t)] = 0;

		int found[2] = {0, (int)(uintptr_t)"SpatialDummy"};
		node->FindNode_Impl(found);
		node->_86B4B0(0x1B);
		params[0x78 / sizeof(uint32_t)] = (uint32_t)found[0];
		if (thread && thread->HasCallStackRef())
			return;

		static const char* const names[] = {
			"Police", "Ambulance", "CesarMoralez",
			"horn30", "horn15", "horn31", "horn10", "horn12",
			"horn33", "horn19", "horn21", "horn22", "horn26",
			"horn18", "horn28", "horn34", "horn22",
			"horn04", "horn05", "horn02", "horn24"
		};
		for (const char* name : names)
		{
			Node* const cache = CacheScriptNode;
			if (cache)
				cache->_86B4B0(0x146);
			uint32_t list598 = ParamWord(cache, 0x598);
			ListClear(listType, list598);
			Node* const node344 = ParamNode(cache, 0x344);
			int ga[2] = {0, (int)(uintptr_t)name};
			if (node344)
				node344->FindNode_Impl(ga);
			ListPushBack(listType, (uint32_t)ga[0], list598);
			if (thread && thread->HasCallStackRef())
				return;
		}
		if (buf)
			buf[0] = 1;
	}

	//  Purpose: park thread handler @0x7C8D70 (field_60; thread
	//  handler for methods 0x12B/0x13A/0x13C/0x161/0x1D7/0x2AD/
	//  0x2AF/0x2B0/0x2B1, objdump): state 0 does
	//  AdjustStackSize(18) and ReturnNew (@4C8A50) on the slot-5
	//  list(entity) local (GlobalScriptsArray[65]); states 1/2
	//  gate pop(2) -- a result of -1 deletes that local
	//  (@8718D0), decrements the stack size by 18 and pops the
	//  callstack, a result of 1 returns quietly, anything else
	//  parks; any other state deletes, decrements by 18 and
	//  pops. Park epilogue writes state 1, Sleeping set /
	//  SleepRealTime clear, GetSceneTime and deadline -1.
	//  Null guards are port-side.
	static void Handler_7C8D70(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(18);
			if (listType)
				listType->ReturnNew((void*)&thread->CurrentLocalSlot(5));
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					if (listType)
						listType->Delete((char*)&thread->CurrentLocalSlot(5));
					for (int i = 0; i < 18; ++i)
						thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			if (listType)
				listType->Delete((char*)&thread->CurrentLocalSlot(5));
			for (int i = 0; i < 18; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: dispatcher thread handler @0x7D6980 (thread
	//  handler for methods 0x173/0x27E/0x27F/0x2B2-0x2B7,
	//  objdump; jump table @0x7D6A2C verified: states
	//  0->@7D699E, 1->@7D69CA, 2->@7D69CA, 3->@7D69E7,
	//  4->@7D69E7, >4 -> pop exit @7D6A1C): state 0 does
	//  AdjustStackSize(4), writes state 1 and
	//  PushToCallStack (@48E700) Handler_7D4600 with argument
	//  count 0 on the current node and dummy
	//  GlobalScriptsArray[382] ([0xA3BD9C]); states 1/2 gate
	//  pop(2) and states 3/4 gate pop(4) -- a result of -1
	//  decrements the stack size by 4 and pops the callstack,
	//  a result of 1 returns quietly, anything else (or no
	//  saved ref) falls into the epilogue: state 3 and
	//  SetSleepTime(-1.0f, false) @48F2E0.
	static void Handler_7D6980(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(4);
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->PushToCallStack(&Handler_7D4600, 0,
			                        thread->GetCurrentStackElement()->m_NodePtr,
			                        (void*)GlobalScriptsArray[382]);
			return;

		case 1:
		case 2:
		case 3:
		case 4:
		{
			const int gateIndex = (thread->GetCurrentStackElement()->m_Current <= 2) ? 2 : 4;
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(gateIndex);
				if (result == -1)
				{
					for (int i = 0; i < 4; ++i)
						thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;
		}

		default:
			for (int i = 0; i < 4; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: section-queue helper @0x7CA3B0 (cdecl
	//  (thread, buf); buf[1] is an s_traffic_section buffer,
	//  buf[0] the result code; verified with REA + objdump):
	//  with a non-empty section Queue (list(Entity) at +0x1C)
	//  it takes the last queued entity, reads its property
	//  0x626, journals 0x21 on this node and stores it into
	//  params+0x90. Then, when
	//  OneOverLength (+0x0C) * 5.0 + polledNode params+0x20
	//  exceeds polledNode params+0x0C it writes 3, else 1;
	//  an empty queue writes 0.
	static void Helper_7CA3B0(ScriptThread*, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!buf || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		uint32_t* const section = (uint32_t*)(uintptr_t)(uint32_t)buf[1];
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		const uint32_t queueWord = section ? section[0x1C / sizeof(uint32_t)] : 0;
		const int count = RawListCount(queueWord, listType);
		if (count < 1)
		{
			buf[0] = 0;
			return;
		}
		Node* const elem = (Node*)(uintptr_t)RawListElemWord(
			queueWord, count - 1, listType);
		uint32_t prop626 = 0;
		if (PlausibleNode(elem))
			elem->GetScriptEntityPropertyValue(0x626, (uint8_t*)&prop626);
		node->_86B4B0(0x21);
		params[0x90 / sizeof(uint32_t)] = prop626;
		Node* const propNode = (Node*)(uintptr_t)prop626;
		const uint32_t word20 = ParamWord(propNode, 0x20);
		const uint32_t word0C = ParamWord(propNode, 0x0C);
		const float limit = *(float*)&word20 +
			(section ? *(float*)&section[0x0C / sizeof(uint32_t)] : 0.0f) * 5.0f;
		buf[0] = (limit > *(float*)&word0C) ? 3 : 1;
	}

	//  Purpose: section chase helper @0x7CF4C0 (cdecl
	//  (thread, buf); buf[0] is the entity to inspect; verified
	//  with REA + objdump): reads property 0x626 (journal 8) into
	//  params+0x2C. When that node's params[6] is 5 it walks the
	//  property-8 chain (at most 0x10 hops, following property
	//  0x626 nodes while poll 5 stays 5), then clones the addressed
	//  s_traffic_section from params+9, relinks its Queue entities
	//  with AddProp 8, and (when buf[0] is not in the queue)
 	//  clears params+9 and sets params[6] = 2. Finally it computes
	//  params+0x34/0x38/0x3C from HasPropertyId(Cache+0x188) (or
	//  poll 1) and runs the Helper_7C8120 float chase over
	//  {out, params+0x2C->params+4, mode-dependent target,
	//  params+0x10}, storing the result as property 3 on
	//  buf[0]'s property-0x626 node.
	static void Helper_7CF4C0(ScriptThread*, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!buf || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const sectionType = (DataType*)GlobalScriptsArray[152];
		DataType* const entityListType = (DataType*)GlobalScriptsArray[65];
		DataType* const sectionListType = (DataType*)GlobalScriptsArray[159];
		auto listOp = [](DataType* type, int op, int* a, int* b, int* c) {
			if (!type)
				return;
			int* pp[3] = {a, b, c};
			type->PerformOperation(op, pp);
		};
		Node* const savedCurrent = node;

		int section = 0;
		if (sectionType)
			sectionType->ReturnNew(&section);

		uint32_t prop626 = GetPropWord_86A6A0(
			(Node*)(uintptr_t)(uint32_t)buf[0], 0x626);
		node->_86B4B0(8);
		params[0x2C / sizeof(uint32_t)] = prop626;
		const int mode = (int)ParamWord((Node*)(uintptr_t)prop626, 0x18);

		float local20 = 0.0f;
		uint32_t chainNode = 0;
		bool cloneSection = false;
		bool pollChainTail = false;
		if (mode == 5)
		{
			pollChainTail = true;
			chainNode = (uint32_t)buf[0];
			int counter = 0;
			uint32_t prop = GetPropWord_86A6A0((Node*)(uintptr_t)chainNode, 0x626);
			uint32_t poll5 = 0;
			PollWord_869E80((Node*)(uintptr_t)prop, 5, poll5);
			for (;;)
			{
				if (poll5 != 5)
					break;
				const uint32_t prop8 = GetPropWord_86A6A0(
					(Node*)(uintptr_t)chainNode, 0x626);
				uint32_t poll8 = 0;
				PollWord_869E80((Node*)(uintptr_t)prop8, 8, poll8);
				chainNode = poll8;
				if (poll8 == 0)
				{
					local20 = *(float*)&params[0x38 / sizeof(uint32_t)];
					pollChainTail = false;
					break;
				}
				counter += 1;
				if (counter > 0xF)
				{
					cloneSection = true;
					break;
				}
				prop = GetPropWord_86A6A0((Node*)(uintptr_t)chainNode, 0x626);
				poll5 = 0;
				PollWord_869E80((Node*)(uintptr_t)prop, 5, poll5);
			}
		}

		if (pollChainTail)
		{
			if (cloneSection)
			{
				uint32_t sectionNode = ParamWord(
					(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x28);
				uint32_t listWord = ParamWord((Node*)(uintptr_t)sectionNode, 0x24);
				if (PlausibleNode((Node*)(uintptr_t)sectionNode))
					((Node*)(uintptr_t)sectionNode)->_86B4B0(8);
				const int sectionIndex = (int)ParamWord(
					(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 4);
				uint32_t* const elem = RawListElemPtr(listWord, sectionIndex, sectionListType);
				int sectionClone = elem ? (int)*elem : 0;
				if (sectionType)
				{
					sectionType->Clone(&sectionClone, &sectionClone);
					sectionType->Delete((char*)&section);
				}
				section = sectionClone;

				int previousElem = 0;
				const uint32_t queueWord = ParamWord((Node*)(uintptr_t)section, 0x1C);
				for (int i = 0; i < RawListCount(queueWord, entityListType); ++i)
				{
					const uint32_t elemWord = RawListElemWord(queueWord, i, entityListType);
					const uint32_t polled = GetPropWord_86A6A0(
						(Node*)(uintptr_t)elemWord, 0x626);
					Node* const polledNode = (Node*)(uintptr_t)polled;
					if (PlausibleNode(polledNode))
						polledNode->AddScriptProperty(8, (uint32_t*)&previousElem);
					previousElem = (int)elemWord;
				}

				int queue = (int)ParamWord((Node*)(uintptr_t)section, 0x1C);
				int sought = buf[0];
				int indexOut = 0;
				listOp(entityListType, 7, &indexOut, &sought, &queue);
				if (indexOut == -1)
				{
					Node* const sectionNode2 = (Node*)(uintptr_t)
						params[0x2C / sizeof(uint32_t)];
					int zero = 0;
					if (PlausibleNode(sectionNode2))
					{
						sectionNode2->_86B4B0(8);
						if (sectionNode2->m_Parameters)
							sectionNode2->m_Parameters[9] = zero;
						sectionNode2->_86B4B0(5);
						if (sectionNode2->m_Parameters)
							sectionNode2->m_Parameters[6] = 2;
					}
				}
			}

			if (chainNode != 0)
			{
				const uint32_t polled3 = GetPropWord_86A6A0(
					(Node*)(uintptr_t)chainNode, 0x626);
				uint32_t poll3 = 0;
				PollWord_869E80((Node*)(uintptr_t)polled3, 3, poll3);
				local20 = *(float*)&poll3;
			}
		}

		const uint32_t chain2C = ParamWord(
			(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x2C);
		const uint32_t chain40 = ParamWord((Node*)(uintptr_t)chain2C, 0x40);
		const uint32_t cache188 = ParamWord(CacheScriptNode, 0x188);
		int hasArgs[2] = {(int)(uintptr_t)savedCurrent, (int)cache188};
		if (PlausibleNode((Node*)(uintptr_t)chain40))
			((Node*)(uintptr_t)chain40)->HasPropertyId(hasArgs);

		float chaseScale;
		if (hasArgs[0] == 0)
		{
			node->_86B4B0(0xA);
			params[0x34 / sizeof(uint32_t)] = 0x41800000; // 16.0f
			node->_86B4B0(0xB);
			params[0x38 / sizeof(uint32_t)] = 0x41000000; // 8.0f
			node->_86B4B0(0xC);
			chaseScale = 4.0f;
		}
		else
		{
			const uint32_t chain2Cb = ParamWord(
				(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x2C);
			const uint32_t chain40b = ParamWord((Node*)(uintptr_t)chain2Cb, 0x40);
			uint32_t poll1 = 0;
			PollWord_869E80((Node*)(uintptr_t)chain40b, 1, poll1);
			node->_86B4B0(0xA);
			*(float*)&params[0x34 / sizeof(uint32_t)] = *(float*)&poll1;
			node->_86B4B0(0xB);
			*(float*)&params[0x38 / sizeof(uint32_t)] =
				*(float*)&params[0x34 / sizeof(uint32_t)] * 0.5f;
			node->_86B4B0(0xC);
			chaseScale = *(float*)&params[0x38 / sizeof(uint32_t)] * 0.5f;
		}
		*(float*)&params[0x3C / sizeof(uint32_t)] = chaseScale;

		float target = 0.0f;
		switch (mode)
		{
		case 0: target = *(float*)&params[0x38 / sizeof(uint32_t)]; break;
		case 1: target = *(float*)&params[0x34 / sizeof(uint32_t)]; break;
		case 3: target = *(float*)&params[0x3C / sizeof(uint32_t)]; break;
		case 5: target = local20; break;
		case 2: target = 0.0f; break;
		case 4: target = 0.0f - *(float*)&params[0x3C / sizeof(uint32_t)]; break;
		default: break;
		}

		(void)GetPropWord_86A6A0((Node*)(uintptr_t)(uint32_t)buf[0], 0x626);
		float chaseBuf[4];
		chaseBuf[0] = 0.0f;
		const uint32_t chaseX = ParamWord(
			(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x10);
		chaseBuf[1] = *(float*)&chaseX;
		chaseBuf[2] = target;
		chaseBuf[3] = *(float*)&params[0x10 / sizeof(uint32_t)];
		ScriptThread::CurrentScriptNode = savedCurrent;
		Helper_7C8120(chaseBuf);

		Node* const target626 = (Node*)(uintptr_t)GetPropWord_86A6A0(
			(Node*)(uintptr_t)(uint32_t)buf[0], 0x626);
		if (PlausibleNode(target626))
		{
			const uint32_t result = *(uint32_t*)&chaseBuf[0];
			target626->AddScriptProperty(3, &result);
		}

		if (sectionType)
			sectionType->Delete((char*)&section);
	}

	//  Purpose: section-queue update helper @0x7D0C10 (cdecl
	//  (thread, buf); buf[0] is the entity; verified with
	//  REA + objdump): reads property 0x626 of buf[0] (journal 8)
	//  into params+0x2C and, when its params+0x28/0x2C chain
	//  exists, clones the addressed s_traffic_section from
	//  params+9 (journal 8). It then finds buf[0] in the section
	//  Queue (Global65 op 7), erases that entry (op 4), relinks the
	//  remaining queue elements with AddProp 8, and decrements the
	//  params+0x40 node's property 2 (clamped at 0) when
	//  HasPropertyId(Cache+0x18C) holds. Finally it stores
	//  Helper_7CA3B0/7CA460 results into the section's Status/
	//  EndStatus and replaces the list entry (Global159 op 0xB),
	//  gated at each step by the saved callstack ref.
	static void Helper_7D0C10(ScriptThread* thread, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !buf || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const sectionType = (DataType*)GlobalScriptsArray[152];
		DataType* const entityListType = (DataType*)GlobalScriptsArray[65];
		DataType* const sectionListType = (DataType*)GlobalScriptsArray[159];
		Node* const savedCurrent = node;
		auto listOp = [](DataType* type, int op, int* a, int* b) {
			if (!type)
				return;
			int* pp[2] = {a, b};
			type->PerformOperation(op, pp);
		};

		int section = 0;
		if (sectionType)
			sectionType->ReturnNew(&section);

		if (buf[0] != 0)
		{
			uint32_t prop626 = GetPropWord_86A6A0(
				(Node*)(uintptr_t)(uint32_t)buf[0], 0x626);
			node->_86B4B0(8);
			params[0x2C / sizeof(uint32_t)] = prop626;
			uint32_t sectionNode = ParamWord((Node*)(uintptr_t)prop626, 0x28);
			if (sectionNode != 0)
			{
				sectionNode = ParamWord(
					(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x2C);
				if (sectionNode != 0)
				{
					sectionNode = ParamWord(
						(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x28);
					uint32_t listWord = ParamWord((Node*)(uintptr_t)sectionNode, 0x24);
					if (PlausibleNode((Node*)(uintptr_t)sectionNode))
						((Node*)(uintptr_t)sectionNode)->_86B4B0(8);
					if (RawListCount(listWord, sectionListType) != 0)
					{
						sectionNode = ParamWord(
							(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x28);
						listWord = ParamWord((Node*)(uintptr_t)sectionNode, 0x24);
						if (PlausibleNode((Node*)(uintptr_t)sectionNode))
							((Node*)(uintptr_t)sectionNode)->_86B4B0(8);

						const int sectionIndex = (int)ParamWord(
							(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 4);
						uint32_t* const elem = RawListElemPtr(listWord, sectionIndex, sectionListType);
						int sectionClone = elem ? (int)*elem : 0;
						if (sectionType && sectionClone)
						{
							sectionType->Clone(&sectionClone, &sectionClone);
							sectionType->Delete((char*)&section);
							section = sectionClone;
						}

						int queueWord = (int)ParamWord((Node*)(uintptr_t)section, 0x1C);
						int sought = buf[0];
						int indexOut = 0;
						{
							int* pp[3] = {&indexOut, &sought, &queueWord};
							if (entityListType)
								entityListType->PerformOperation(7, pp);
						}
						if (indexOut > -1)
						{
							int eraseIndex = indexOut;
							int eraseList = (int)ParamWord((Node*)(uintptr_t)section, 0x1C);
							listOp(entityListType, 4, &eraseIndex, &eraseList);

							int previousElem = 0;
							const uint32_t relinkQueue = ParamWord((Node*)(uintptr_t)section, 0x1C);
							for (int i = 0; i < RawListCount(relinkQueue, entityListType); ++i)
							{
								const uint32_t elemWord = RawListElemWord(relinkQueue, i, entityListType);
								const uint32_t polled = GetPropWord_86A6A0(
									(Node*)(uintptr_t)elemWord, 0x626);
								Node* const polledNode = (Node*)(uintptr_t)polled;
								if (PlausibleNode(polledNode))
									polledNode->AddScriptProperty(8, (uint32_t*)&previousElem);
								previousElem = (int)elemWord;
							}

							const uint32_t chainNode = ParamWord(
								(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x2C);
							const uint32_t target = ParamWord((Node*)(uintptr_t)chainNode, 0x40);
							const uint32_t cache18C = ParamWord(CacheScriptNode, 0x18C);
							int hasArgs[2] = {0, (int)cache18C};
							if (PlausibleNode((Node*)(uintptr_t)target))
								((Node*)(uintptr_t)target)->HasPropertyId(hasArgs);
							if (hasArgs[0] != 0)
							{
								const uint32_t target2 = ParamWord(
									(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x2C);
								const uint32_t targetNode = ParamWord(
									(Node*)(uintptr_t)target2, 0x40);
								uint32_t poll2 = 0;
								PollWord_869E80((Node*)(uintptr_t)targetNode, 2, poll2);
								int newValue = (int)poll2 - 1;
								AddProp_869EA0((Node*)(uintptr_t)targetNode, 2, (uint32_t)newValue);
								const uint32_t target3 = ParamWord(
									(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x2C);
								const uint32_t targetNode2 = ParamWord(
									(Node*)(uintptr_t)target3, 0x40);
								uint32_t poll2b = 0;
								PollWord_869E80((Node*)(uintptr_t)targetNode2, 2, poll2b);
								if ((int)poll2b < 0)
									AddProp_869EA0((Node*)(uintptr_t)targetNode2, 2, 0);
							}
						}

						{
							int sectionBuf[2] = {0, section};
							ScriptThread::CurrentScriptNode = savedCurrent;
							Helper_7CA3B0(thread, sectionBuf);
							*(uint32_t*)(uintptr_t)(section + 0x10) = (uint32_t)sectionBuf[0];
							if (!thread->HasCallStackRef())
							{
								int sectionBuf2[2] = {0, section};
								ScriptThread::CurrentScriptNode = savedCurrent;
								Helper_7CA460(thread, sectionBuf2);
								*(uint32_t*)(uintptr_t)(section + 0x14) = (uint32_t)sectionBuf2[0];
								if (!thread->HasCallStackRef())
								{
									const uint32_t tailList = ParamWord(
										(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x24);
									savedCurrent->_86B4B0(8);
									int tailIndex = (int)ParamWord(
										(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 4);
									int tailSection = section;
									int tailListWord = (int)tailList;
									int* pp[3] = {&tailIndex, &tailSection, &tailListWord};
									if (sectionListType)
										sectionListType->PerformOperation(0xB, pp);
								}
							}
						}
					}
				}
			}
		}
		if (sectionType)
			sectionType->Delete((char*)&section);
	}

	//  Purpose: script-local entity gate helper @0x7C81F0 (cdecl
	//  (thread, buf); buf[1] is the entity, buf[0] is written;
	//  called by Helper_7D1650; verified with REA + objdump):
	//  reads property 0x626 of buf[1] (journal 0x21) into
	//  params+0x90. When that node's params[6] == 1 and Cache
	//  params+0x274->params[1] minus poll 9 of buf[1] is under 500
	//  it writes 1; otherwise it polls 2 on the params+0x28 node of
	//  the property-0x626 node's params+0x2C and writes 1 when that
	//  poll is <= 0, else 0.
	static void Helper_7C81F0(ScriptThread*, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const params = node->m_Parameters;
		uint32_t prop626 = GetPropWord_86A6A0(
			(Node*)(uintptr_t)(uint32_t)buf[1], 0x626);
		node->_86B4B0(0x21);
		params[0x90 / sizeof(uint32_t)] = prop626;
		const int mode = (int)ParamWord((Node*)(uintptr_t)prop626, 0x18);
		const uint32_t cacheNode = ParamWord(CacheScriptNode, 0x274);
		const int cacheWord4 = (int)ParamWord((Node*)(uintptr_t)cacheNode, 4);
		uint32_t poll9 = 0;
		PollWord_869E80((Node*)(uintptr_t)(uint32_t)buf[1], 9, poll9);
		if (mode == 1 && cacheWord4 - (int)poll9 < 500)
		{
			buf[0] = 1;
			return;
		}
		const uint32_t sectionNode = ParamWord((Node*)(uintptr_t)prop626, 0x2C);
		const uint32_t queueNode = ParamWord((Node*)(uintptr_t)sectionNode, 0x28);
		uint32_t poll2 = 0;
		PollWord_869E80((Node*)(uintptr_t)queueNode, 2, poll2);
		buf[0] = ((int)poll2 <= 0) ? 1 : 0;
	}

	//  Purpose: section/route state helper @0x7D1650 (cdecl
	//  (thread, buf); called by Helper_7D3010/@7D3B70 and
	//  Handler_7D4600 case 8): reads property 0x626 of buf[0] into
	//  this node's params+0x2C, then walks the traffic-section state
	//  machine (status at section params+0x18, progress params+0xC,
	//  length params+0x20), polls 8/9/0/2/10/1/3, and drives
	//  Helper_7C82C0/@7C81F0/@7CF980. Per-call receivers verified
	//  against the GOG body with objdump; the frame slots are reused
	//  with different types, so each use keeps the type its
	//  instruction gives it (mov word vs movss float).
	//  Purpose: section/route state helper @0x7D1650 (cdecl
	//  (thread, buf); called by Helper_7D3010/@7D3B70 and
	//  Handler_7D4600 case 8): reads property 0x626 of buf[0] into
	//  this node's params+0x2C, then walks the traffic-section state
	//  machine (status at section params+0x18, progress params+0xC,
	//  length params+0x20), polls 8/9/0/2/10/1/3, and drives
	//  Helper_7C82C0/@7C81F0/@7CF980. Per-call receivers verified
	//  against the GOG body with objdump; the frame slots are reused
	//  with different types, so each use keeps the type its
	//  instruction gives it (mov word vs movss float).
	static void Helper_7D1650(ScriptThread* thread, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !buf || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const sectionType = (DataType*)GlobalScriptsArray[152];
		DataType* const sectionListType = (DataType*)GlobalScriptsArray[159];
		DataType* const entityListType = (DataType*)GlobalScriptsArray[65];
		Node* const savedCurrent = node;
		Node* const bufNode = (Node*)(uintptr_t)(uint32_t)buf[0];

		int secA = 0;
		int secB = 0;
		int secC = 0;
		int secD = 0;
		if (sectionType)
		{
			sectionType->ReturnNew(&secA);
			sectionType->ReturnNew(&secB);
			sectionType->ReturnNew(&secC);
			sectionType->ReturnNew(&secD);
		}
		auto cleanup = [&]() {
			if (sectionType)
			{
				sectionType->Delete((char*)&secA);
				sectionType->Delete((char*)&secB);
				sectionType->Delete((char*)&secC);
				sectionType->Delete((char*)&secD);
			}
		};

		auto f32 = [](uint32_t u) {
			union { uint32_t u; float f; } v;
			v.u = u;
			return v.f;
		};
		auto setSectionStatus = [&](uint32_t* p, uint32_t status) {
			Node* const pn = (Node*)(uintptr_t)p[0x2C / sizeof(uint32_t)];
			if (!PlausibleNode(pn))
				return;
			pn->_86B4B0(5);
			if (pn->m_Parameters)
				pn->m_Parameters[0x18 / sizeof(uint32_t)] = status;
		};

		auto body = [&]() {
			union Word { uint32_t u; int i; float f; };
			Word l130 = {};            //  status word to store at section params+0x18
			uint32_t n12c = 0;         //  node / property-0x626 result
			uint32_t n128 = 0;         //  poll-8 list storage
			Word w10c = {};           //  poll-0 result (read as word or float)
			float f124 = 0.0f;
			float f120 = 0.0f, f11c = 0.0f, f118 = 0.0f;
			uint32_t w114 = 0;
			uint32_t n110 = 0;
			float f108 = 0.0f, f104 = 0.0f, f100 = 0.0f;
			uint32_t wfc = 0;
			float ff8 = 0.0f, ff4 = 0.0f, ff0 = 0.0f;
			uint32_t wec = 0;
			float fe0 = 0.0f, fdc = 0.0f, fd8 = 0.0f;
			uint32_t wd4 = 0;
			float fd0 = 0.0f, fcc = 0.0f, fc8 = 0.0f, fc4 = 0.0f;
			float fc0 = 0.0f, fbc = 0.0f, fb8 = 0.0f, fb4 = 0.0f;
			float fb0 = 0.0f;
			int ac = 0, a8 = 0;
			int a4[2] = {0, 0};
			float fc = 0.0f;
			float f9c = 0.0f, f98 = 0.0f, f94 = 0.0f, f90 = 0.0f;
			float f8c = 0.0f, f88 = 0.0f, f84 = 0.0f, f80 = 0.0f, f7c = 0.0f;
			int i70 = 0;
			float f6c = 0.0f;
			int i68 = 0;
			float f64 = 0.0f;
			int i60 = 0;
			float f5c = 0.0f, f58 = 0.0f, f54 = 0.0f, f50 = 0.0f;
			int i4c = 0, i48 = 0;
			float f44 = 0.0f, f40 = 0.0f;
			int i38 = 0, i34 = 0, i30 = 0, i2c = 0, i28 = 0;
			int i1c = 0, i18 = 0, i10 = 0;
			int e0 = 0;
			uint32_t i8 = 0;
			int i4 = 0;
			uint32_t trgArgs[2] = {0, 0};

			//  @7D16D7: GetPropWord(0x626) on buf[0]; journal 8 on this
			//  node; params+0x2C = result.
			n12c = GetPropWord_86A6A0(bufNode, 0x626);
			node->_86B4B0(8);
			params[0x2C / sizeof(uint32_t)] = n12c;
			Node* const propNode = (Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)];

			a4[0] = (int)ParamWord(propNode, 0x28);
			a4[1] = (int)ParamWord(propNode, 0x2C);
			const uint32_t sectionStatus = ParamWord(propNode, 0x18);

			if (sectionStatus == 1)
			{
				n12c = ParamWord(CacheScriptNode, 0x274);
				a8 = (int)ParamWord((Node*)(uintptr_t)n12c, 4);
				PollWord_869E80(bufNode, 9, (uint32_t&)ac);
				if (a8 - ac < 500)
				{
					PollWord_869E80(bufNode, 0, w10c.u);
					if (w10c.u == 1)
					{
						n12c = GetPropWord_86A6A0(bufNode, 0xF5);
						trgArgs[0] = 0;
						trgArgs[1] = 0;
						if (PlausibleNode((Node*)(uintptr_t)n12c))
							((Node*)(uintptr_t)n12c)->TriggerGlobalScript(0x1DD, trgArgs);
						return;
					}

					//  @7D17CC: build a probe point from the converted
					//  direction and the node world position.
					f120 = 0.0f; f11c = 0.0f; fc4 = 0.0f; f118 = 1.0f; w114 = 0;
					fc0 = 0.0f; fbc = 1.0f;
					//  Native passes the pool vector {0,0,1,0} at frame
					//  0x7c..0x84 as the input words and reads the result
					//  back from 0x70..0x78, so this needs a real 6-word
					//  buffer instead of the fd0 local.
					int convArgs[6] = {0, 0, 0, 0, 0, (int)0x3F800000u};
					bufNode->ConvertDirectionToWorldSpace(convArgs);
					f9c = *(const float*)&convArgs[0];
					f98 = *(const float*)&convArgs[1];
					f94 = *(const float*)&convArgs[2];
					if (thread->HasCallStackRef())
						return;
					bufNode->GetWorldPos(*(Vector4f*)&f108);
					fe0 = f9c * 3.5f;
					fdc = f98 * 3.5f;
					fd8 = f94 * 3.5f;
					wfc = 0;
					f120 = fe0 + f108;
					f11c = fdc + f104;
					f118 = fd8 + f100;
					f90 = f120 + 0.0f;
					f8c = f11c + 0.3f;
					wd4 = 0;
					f88 = f118 + 0.0f;
					w114 = 0;
					wec = 0;
					fc4 = 0.0f;
					f108 = fe0;
					f104 = fdc;
					f100 = fd8;
					ff8 = f90;
					ff4 = f8c;
					ff0 = f88;
					fd0 = f90;
					fcc = f8c;
					fc8 = f88;
					if (thread->HasCallStackRef())
						return;
					ff8 = f9c * 3.0f;
					ff4 = f98 * 3.0f;
					ff0 = f94 * 3.0f;
					f120 = f90 + ff8;
					f11c = f8c + ff4;
					f118 = f88 + ff0;
					wec = 0;
					w114 = 0;
					fc4 = 0.0f;
					fd0 = f120;
					fcc = f11c;
					fc8 = f118;
					f84 = f120;
					f80 = f11c;
					f7c = f118;
					PollWord_869E80(bufNode, 8, n12c);
					if (PlausibleNode((Node*)(uintptr_t)n12c))
						*(uint32_t*)((char*)(uintptr_t)n12c + 0xF0) = 0x3F19999A;
					if (thread->HasCallStackRef())
						return;
					PollWord_869E80(bufNode, 8, n12c);
					fc8 = f90;
					fbc = f84;
					fc4 = f8c;
					fc0 = f88;
					fb8 = f80;
					fcc = -NAN;
					fb4 = f7c;
					bufNode->TriggerScript(0x46, 0xB0, (uint8_t*)&fd0);
					l130.f = fd0;
					if (fd0 != 0.0f)
					{
						const uint32_t cache274 = ParamWord(CacheScriptNode, 0x274);
						l130.f = (float)ParamWord((Node*)(uintptr_t)cache274, 4);
						AddProp_869EA0(bufNode, 9, l130.u);
						PollWord_869E80(bufNode, 8, n12c);
						if (PlausibleNode((Node*)(uintptr_t)n12c))
							*(uint32_t*)((char*)(uintptr_t)n12c + 0xF0) = 0;
						if (!thread->HasCallStackRef())
						{
							PollWord_869E80(bufNode, 0, w10c.u);
							if (w10c.u == 1)
							{
								n12c = GetPropWord_86A6A0(bufNode, 0xF5);
								trgArgs[0] = 0;
								trgArgs[1] = 0;
								if (PlausibleNode((Node*)(uintptr_t)n12c))
									((Node*)(uintptr_t)n12c)->TriggerGlobalScript(0x1DD, trgArgs);
								if (thread->HasCallStackRef())
									return;
							}
							PollWord_869E80(bufNode, 8, n12c);
							l130.f = (float)ParamWord(CommonScriptNode, 0xD4);
							if (PlausibleNode((Node*)(uintptr_t)n12c))
								*(float*)((char*)(uintptr_t)n12c + 0xE8) = l130.f;
							if (!thread->HasCallStackRef())
							{
								l130.f = (float)ParamWord(CommonScriptNode, 0xD4);
								trgArgs[0] = l130.u;
								PollWord_869E80(bufNode, 8, i8);
								trgArgs[1] = (uint32_t)i8;
								bufNode->ResolveObjectUsingProbe((int*)trgArgs);
								if (!thread->HasCallStackRef())
								{
									bufNode->Contacts((int*)trgArgs);
									if ((int)trgArgs[0] > 0)
									{
										int arg = (int)(uint32_t)buf[0];
										ScriptThread::CurrentScriptNode = savedCurrent;
										Helper_7C82C0(thread, &arg);
									}
								}
							}
						}
						return;
					}
					PollWord_869E80(bufNode, 8, n12c);
					if (PlausibleNode((Node*)(uintptr_t)n12c))
						*(uint32_t*)((char*)(uintptr_t)n12c + 0xF0) = 0;
					if (thread->HasCallStackRef())
						return;
				}
			}

			//  @7D1EBA: choose the nearest section on the route.
			ac = (int)ParamWord(propNode, 0x18);
			n12c = ParamWord(CacheScriptNode, 0x274);
			const int iVar2 = (int)ParamWord((Node*)(uintptr_t)n12c, 4);
			PollWord_869E80(bufNode, 9, (uint32_t&)i4);
			if (ac == 1 && iVar2 - i4 < 500 && a4[1] != 0)
				return;

			PollWord_869E80(bufNode, 8, n128);
			bufNode->_86B4B0(8);
			const uint32_t sectionIndex = ParamWord(propNode, 4);
			n110 = RawListElemWord(n128, (int)sectionIndex, sectionListType);
			if (sectionType)
				sectionType->Clone((const int*)&n110, &n110);
			if (sectionType)
				sectionType->Delete((char*)&secA);
			secA = n110;
			PollWord_869E80(bufNode, 8, n128);
			bufNode->_86B4B0(8);
			if (RawListCount(n128, sectionListType) > 0)
			{
				PollWord_869E80(bufNode, 8, n128);
				bufNode->_86B4B0(8);
				n110 = RawListElemWord(n128, 0, sectionListType);
				if (sectionType)
					sectionType->Clone((const int*)&n110, &n110);
				if (sectionType)
					sectionType->Delete((char*)&secB);
				secB = n110;
			}

			n12c = ParamWord(propNode, 0x24);
			f6c = f32(ParamWord(propNode, 0xC));
			i68 = 0;
			f124 = f32(ParamWord(propNode, 0x20));
			i70 = (int)n12c;
			f64 = f124;
			if (n12c != 0)
			{
LAB_007d23d8:
				n12c = GetPropWord_86A6A0((Node*)(uintptr_t)i70, 0x626);
				PollWord_869E80((Node*)(uintptr_t)n12c, 2, (uint32_t&)fb0);
				fc = fb0 - f6c;
				if (fc < f64 * 3.0f)
				{
					n12c = GetPropWord_86A6A0((Node*)(uintptr_t)i70, 0x626);
					PollWord_869E80((Node*)(uintptr_t)n12c, 3, (uint32_t&)f124);
					if (ParamWord(propNode, 0x3C) < f124)
					{
						l130.f = 7.00649e-45f;
						setSectionStatus(params, l130.u);
						return;
					}
LAB_007d2835:
					l130.f = 2.8026e-45f;
					setSectionStatus(params, l130.u);
					return;
				}
				l130.f = 0.0f;
				if (fc < f64 * 5.0f)
				{
					n12c = GetPropWord_86A6A0((Node*)(uintptr_t)i70, 0x626);
					PollWord_869E80((Node*)(uintptr_t)n12c, 3, (uint32_t&)f124);
					if (ParamWord(propNode, 0x3C) < f124)
					{
						l130.f = 7.00649e-45f;
						goto LAB_007d268e;
					}
LAB_007d2b83:
					l130.f = 4.2039e-45f;
				}
LAB_007d268e:
				setSectionStatus(params, l130.u);
				return;
			}

			f124 = f32(ParamWord(propNode, 0x20));
			fb0 = f32(ParamWord(propNode, 0xC));
			f64 = f124;
			if (1.0f < fb0 + f124)
			{
				PollWord_869E80(bufNode, 8, n128);
				bufNode->_86B4B0(8);
				i60 = RawListCount(n128, sectionListType);
				if (0 < i60)
				{
					f5c = 1.0f - f32(ParamWord(propNode, 0xC));
					f58 = *(float*)(uintptr_t)(secA + 0xC);
					f54 = 1.0f / f58;
					f50 = f54 * f5c;
					PollWord_869E80(bufNode, 8, n128);
					bufNode->_86B4B0(8);
					i60 = RawListCount(n128, sectionListType);
					i48 = 0;
					f44 = 1000.0f;
					f40 = 1.0f;
					i4c = 0;
					if (-1 < i60 - 1)
					{
						do
						{
							PollWord_869E80(bufNode, 8, n128);
							bufNode->_86B4B0(8);
							n110 = RawListElemWord(n128, i4c, sectionListType);
							if (sectionType)
								sectionType->Clone((const int*)&n110, &n110);
							if (sectionType)
								sectionType->Delete((char*)&secC);
							secC = n110;
							i34 = 0;
							const int elemSize = ListElemSizeDwords(entityListType);
							if (0 < (int)RawListCount(ParamWord((Node*)(uintptr_t)secC, 0x1C), entityListType))
							{
								do
								{
									i38 = (int)RawListElemWord(
										ParamWord((Node*)(uintptr_t)secC, 0x1C), i34, entityListType);
									n12c = GetPropWord_86A6A0((Node*)(uintptr_t)i38, 0x626);
									PollWord_869E80((Node*)(uintptr_t)n12c, 2, (uint32_t&)f124);
									if (f124 < f44)
									{
										i68 = i4c;
										i48 = i38;
										n12c = GetPropWord_86A6A0((Node*)(uintptr_t)i38, 0x626);
										PollWord_869E80((Node*)(uintptr_t)n12c, 2, (uint32_t&)f124);
										f44 = f124;
										f40 = *(float*)(uintptr_t)(secC + 0xC);
									}
									++i34;
								} while (i34 < (int)RawListCount(
									ParamWord((Node*)(uintptr_t)secC, 0x1C), entityListType));
							}
							(void)elemSize;
							++i4c;
						} while (i4c <= i60 - 1);
					}
					f6c = f40 * f50;
					f64 = f40 * f64 * f54;
					i70 = i48;
					f5c = f6c;
				}
				if (i70 != 0)
					goto LAB_007d23d8;
			}

			l130.f = 1.4013e-45f;
			i30 = 0;
			PollWord_869E80(bufNode, 1, w10c.u);
			if (w10c.u == 1)
			{
				i30 = 1;
LAB_007d24ce:
				i2c = 3;
				PollWord_869E80(bufNode, 8, n128);
				bufNode->_86B4B0(8);
				if (RawListCount(n128, sectionListType) > 0)
					i2c = *(int*)(uintptr_t)(secB + 0x10);
				if (i2c == 0 || i2c == 1)
				{
					l130.f = 1.4013e-45f;
					i28 = *(int*)(uintptr_t)(secA + 0x18);
					if (i28 != 2)
					{
						if (i28 == 0)
						{
							i1c = 1;
							f124 = f32(ParamWord(propNode, 0xC));
							fb0 = f32(ParamWord(propNode, 0x20));
							if (f124 < fb0)
								ScriptThread::CurrentScriptNode = savedCurrent;
						}
						else
						{
							if (i28 != 1)
								return;
							i18 = 1;
							fb0 = f32(ParamWord(propNode, 0x20));
							if (f32(ParamWord(propNode, 0xC)) < fb0)
								ScriptThread::CurrentScriptNode = savedCurrent;
							f124 = f32(ParamWord(propNode, 0xC));
							if (f124 < 0.5f)
								goto LAB_007d2b83;
							l130.f = 0.0f;
						}
						goto LAB_007d268e;
					}
					int selArgs[3] = {0, (int)(uint32_t)buf[0], 1};
					ScriptThread::CurrentScriptNode = savedCurrent;
					Helper_7CF980(thread, selArgs);
					if (selArgs[0] != 0)
					{
						f124 = f32(ParamWord(propNode, 0xC));
						if (0.5f <= f124)
						{
							l130.f = 0.0f;
							setSectionStatus(params, l130.u);
							return;
						}
						goto LAB_007d2857;
					}
				}
				else
				{
					i28 = *(int*)(uintptr_t)(secA + 0x18);
					if (i28 != 2)
					{
						f124 = f32(ParamWord(propNode, 0xC));
						if (f124 <= 1.0f - f32(ParamWord(propNode, 0x20)))
							l130.f = 4.2039e-45f;
						else
							l130.f = 2.8026e-45f;
						setSectionStatus(params, l130.u);
						return;
					}
				}
				l130.f = 2.8026e-45f;
				setSectionStatus(params, l130.u);
				return;
			}
			if (i30 != 0)
				goto LAB_007d24ce;
			i30 = 0;
			PollWord_869E80(bufNode, 1, w10c.u);
			if (w10c.u == 1)
			{
				i30 = 1;
LAB_007d27b6:
				i1c = 0;
				ScriptThread::CurrentScriptNode = savedCurrent;
				Helper_7C81F0(thread, &e0);
				if (e0 != 0)
					i1c = 1;
				if (params[0x50 / 4] != 1 || i1c != 0)
				{
					if (params[0x50 / 4] != 0 && i1c != 1)
					{
						l130.f = 0.0f;
						setSectionStatus(params, l130.u);
						return;
					}
					l130.f = 1.4013e-45f;
					PollWord_869E80(bufNode, 10, (uint32_t&)a8);
					if (a8 == (int)params[0x4C / 4] || i1c == 1)
					{
						l130.f = 1.4013e-45f;
						i18 = 1;
						i10 = -1;
						if (sectionType)
							sectionType->Delete((char*)&secD);
						if (sectionType)
							sectionType->ReturnNew(&secD);
						PollWord_869E80(bufNode, 8, n128);
						bufNode->_86B4B0(8);
						++i10;
						if (i10 < RawListCount(n128, sectionListType))
						{
							do
							{
								if (sectionType)
									sectionType->Delete((char*)&secD);
								uint32_t* const elem = RawListElemPtr(n128, i10, sectionListType);
								if (sectionType && elem)
									sectionType->Clone((const int*)elem, &secD);
								if (*(int*)(uintptr_t)(secD + 0x10) != 0 &&
								    *(int*)(uintptr_t)(secD + 0x10) != 1)
								{
									i18 = 0;
									goto LAB_007d2a2f;
								}
								PollWord_869E80(bufNode, 8, n128);
								bufNode->_86B4B0(8);
								++i10;
							} while (i10 < RawListCount(n128, sectionListType));
						}
						if (i18 == 0)
						{
LAB_007d2a2f:
							f124 = f32(ParamWord(propNode, 0xC));
							if (f124 <= 1.0f - f32(ParamWord(propNode, 0x20)))
								goto LAB_007d2b83;
							l130.f = 2.8026e-45f;
							goto LAB_007d268e;
						}
						ScriptThread::CurrentScriptNode = savedCurrent;
						l130.f = 0.0f;
						setSectionStatus(params, l130.u);
						return;
					}
				}
				f124 = f32(ParamWord(propNode, 0xC));
				if (1.0f - f32(ParamWord(propNode, 0x20)) < f124)
					goto LAB_007d2835;
LAB_007d2857:
				l130.f = 4.2039e-45f;
				setSectionStatus(params, l130.u);
				return;
			}
			if (i30 != 0)
				goto LAB_007d27b6;
			PollWord_869E80(bufNode, 1, w10c.u);
			if (w10c.u != 4.2039e-45f)
			{
				PollWord_869E80(bufNode, 8, n128);
				bufNode->_86B4B0(8);
				if (RawListCount(n128, sectionListType) == 0)
				{
LAB_007d2b1b:
					l130.f = 2.8026e-45f;
				}
				else if (*(int*)(uintptr_t)(secB + 0x10) != 0)
				{
					f124 = f32(ParamWord(propNode, 0xC));
					if (f124 <= 1.0f - f32(ParamWord(propNode, 0x20)) * 3.0f)
						l130.f = 0.0f;
					else
					{
						if (*(int*)(uintptr_t)(secB + 0x10) != 0 &&
						    *(int*)(uintptr_t)(secB + 0x10) != 1)
							goto LAB_007d2b1b;
						l130.f = 4.2039e-45f;
					}
				}
				goto LAB_007d268e;
			}
			l130.f = 1.4013e-45f;
			setSectionStatus(params, l130.u);
		};
		body();
		cleanup();
	}

	//  Purpose: direction-to-world helper @0x88C900 (thiscall
	//  Node, one stack arg; verified with objdump): transforms the
	//  direction at arg[3..5] into world space via ConvertToWorldSpace
	//  and writes the resulting xyz to arg[0..2].
	static void Helper_88C900(Node* node, float* v)
	{
		if (!PlausibleNode(node) || !v)
			return;
		Vector4f in(v[3], v[4], v[5], 0.0f);
		Vector4f out(0.0f, 0.0f, 0.0f, 0.0f);
		node->ConvertToWorldSpace(out, in);
		const float* const of = (const float*)&out;
		v[0] = of[0];
		v[1] = of[1];
		v[2] = of[2];
	}

	//  Purpose: script-local vehicle/section selection helper
	//  @0x7C94B0 (cdecl (thread, buf); called by Helper_7D3010;
	//  verified with REA + objdump): journals 0x21 and clears
	//  params+0x90, then - based on the distance between Cache
	//  params+0x274->params[1] and params+0x80 - runs a
	//  direction-to-world query (Helper_88C900 + tBuiltin
	//  AuxQuadTreeQuery) whose radius depends on the distance band,
	//  deletes the params+0x7C entity list and replaces it with the
	//  query result. It then walks that list: for the first two
	//  entities whose params[2] is not 1/3 it inspects the first
	//  section of their params+9 list, and if a property-0x626 node
	//  passes HasPropertyId(Cache+0x188) with poll 0 <= poll 2 it
	//  advances. The accepted entity's sections are then scored by
	//  queue poll 2 distances against the section length, choosing a
	//  target section; on success it writes the chosen distance to the
	//  property-0x626 node's params+8/0xC and returns buf[0] = 1.
	//  Otherwise it disables buf[1] under Common (Helper_62E140).
	static void Helper_7C94B0(ScriptThread* thread, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !buf || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const sectionListType = (DataType*)GlobalScriptsArray[159];
		DataType* const entityListType = (DataType*)GlobalScriptsArray[65];

		uint32_t elem = 0;
		int index38 = 0;
		bool flag40 = false;

		node->_86B4B0(0x21);
		params[0x90 / sizeof(uint32_t)] = 0;

		const uint32_t cacheNode0 = ParamWord(CacheScriptNode, 0x274);
		const int delta = (int)ParamWord((Node*)(uintptr_t)cacheNode0, 4) -
			(int)params[0x80 / sizeof(uint32_t)];

		const uint32_t cache260 = ParamWord(CacheScriptNode, 0x260);
		const uint32_t cache260_14 = ParamWord((Node*)(uintptr_t)cache260, 0x14);
		const uint32_t chainA = ParamWord((Node*)(uintptr_t)cache260_14, 0x0C);
		const uint32_t chainB = ParamWord((Node*)(uintptr_t)cache260_14, 0x18);
		Node* const dirNode = (Node*)(uintptr_t)((chainA == chainB)
			? ParamWord(CacheScriptNode, 0x260)
			: ParamWord(CommonScriptNode, 0x84));

		float vec[6] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
		if (delta > 0)
		{
			int radius = 0;
			bool query = true;
			if (delta < 0x14)
			{
				vec[3] = 0.0f;
				vec[4] = 0.0f;
				vec[5] = -10.0f;
				Helper_88C900(dirNode, vec);
				if (thread->HasCallStackRef())
					return;
				const int cacheW4 = (int)ParamWord(
					(Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x274), 4);
				node->_86B4B0(0x1D);
				params[0x80 / sizeof(uint32_t)] = (uint32_t)(cacheW4 - 0x50);
				radius = 0x42480000; // 50.0f
			}
			else if ((delta >= 0x65 && delta <= 0x77) ||
			         (delta >= 0x12D && delta <= 0x13F))
			{
				vec[3] = 0.0f;
				vec[4] = 0.0f;
				vec[5] = 110.0f;
				Helper_88C900(dirNode, vec);
				if (thread->HasCallStackRef())
					return;
				node->_86B4B0(0x1D);
				params[0x80 / sizeof(uint32_t)] -= 0x28;
				radius = 0x42480000; // 50.0f
			}
			else if (delta >= 0xC9 && delta <= 0xDB)
			{
				vec[3] = 40.0f;
				vec[4] = 0.0f;
				vec[5] = 20.0f;
				Helper_88C900(dirNode, vec);
				if (thread->HasCallStackRef())
					return;
				node->_86B4B0(0x1D);
				params[0x80 / sizeof(uint32_t)] -= 0x50;
				radius = 0x42480000; // 50.0f
			}
			else if (delta >= 0x191)
			{
				vec[3] = -40.0f;
				vec[4] = 0.0f;
				vec[5] = 20.0f;
				Helper_88C900(dirNode, vec);
				if (thread->HasCallStackRef())
					return;
				node->_86B4B0(0x1D);
				params[0x80 / sizeof(uint32_t)] = (uint32_t)(
					(int)ParamWord((Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x274), 4) + 0x14);
				radius = 0x42200000; // 40.0f
			}
			else
			{
				query = false;
			}
			if (query)
			{
				int auxBuf[7] = {0,
				                 *(int*)&vec[0], *(int*)&vec[1], *(int*)&vec[2],
				                 radius, 0x400000, 1};
				if (tBuiltin)
					tBuiltin->AuxQuadTreeQuery(auxBuf);
				node->_86B4B0(0x1C);
				if (entityListType)
					entityListType->Delete((char*)&params[0x7C / sizeof(uint32_t)]);
				params[0x7C / sizeof(uint32_t)] = (uint32_t)auxBuf[0];
			}
		}

		node->_86B4B0(0x1C);
		if (RawListCount(params[0x7C / sizeof(uint32_t)], entityListType) <= 0)
			goto tail;

		{
			uint32_t prop626 = GetPropWord_86A6A0(
				(Node*)(uintptr_t)(uint32_t)buf[1], 0x626);
			node->_86B4B0(8);
			params[0x2C / sizeof(uint32_t)] = prop626;

			node->_86B4B0(0x1C);
			int randInt = 0;
			if (tBuiltin)
				tBuiltin->Rand_integer(&randInt);
			node->_86B4B0(0x1C);
			elem = RawListElemWord(
				params[0x7C / sizeof(uint32_t)], randInt, entityListType);
			index38 = 0;
			do
			{
				const int saved38 = index38;
				if (flag40)
					break;
				const int mode8 = (int)ParamWord((Node*)(uintptr_t)elem, 8);
				flag40 = true;
				bool advance = false;
				if (mode8 == 1 || mode8 == 3)
				{
					advance = true;
				}
				else
				{
					uint32_t list = ParamWord((Node*)(uintptr_t)elem, 0x24);
					if (PlausibleNode((Node*)(uintptr_t)elem))
						((Node*)(uintptr_t)elem)->_86B4B0(8);
					if (RawListCount(list, sectionListType) == 0)
					{
						advance = true;
					}
					else
					{
						list = ParamWord((Node*)(uintptr_t)elem, 0x24);
						if (PlausibleNode((Node*)(uintptr_t)elem))
							((Node*)(uintptr_t)elem)->_86B4B0(8);
						const uint32_t section = RawListElemWord(list, 0, sectionListType);
						const uint32_t prop40 = ParamWord(
							(Node*)(uintptr_t)section, 0x40);
						const uint32_t cache188 = ParamWord(CacheScriptNode, 0x188);
						int args[2] = {0, (int)cache188};
						if (PlausibleNode((Node*)(uintptr_t)prop40))
							((Node*)(uintptr_t)prop40)->HasPropertyId(args);
						if (args[0] != 0)
						{
							const uint32_t p40a = ParamWord(
								(Node*)(uintptr_t)section, 0x40);
							uint32_t poll0 = 0;
							PollWord_869E80((Node*)(uintptr_t)p40a, 0, poll0);
							const uint32_t p40b = ParamWord(
								(Node*)(uintptr_t)section, 0x40);
							const int first = (int)poll0;
							uint32_t poll2 = 0;
							PollWord_869E80((Node*)(uintptr_t)p40b, 2, poll2);
							if (first <= (int)poll2)
							{
								index38 += 1;
								flag40 = false;
							}
						}
					}
				}
				if (advance)
				{
					index38 = saved38 + 1;
					flag40 = false;
				}
			} while (index38 < 2);
			if (!flag40)
				goto tail;
		}

		{
			const int idx = index38;
			uint32_t list = ParamWord((Node*)(uintptr_t)elem, 0x24);
			float weightMin = 0.05f;
			if (PlausibleNode((Node*)(uintptr_t)elem))
				((Node*)(uintptr_t)elem)->_86B4B0(8);
			if (RawListCount(list, sectionListType) <= 0)
				goto tail;

			list = ParamWord((Node*)(uintptr_t)elem, 0x24);
			if (PlausibleNode((Node*)(uintptr_t)elem))
				((Node*)(uintptr_t)elem)->_86B4B0(8);
			const uint32_t sectionAtIdx = RawListElemWord(list, idx, sectionListType);
			const int status20 = (int)ParamWord((Node*)(uintptr_t)sectionAtIdx, 0x14);
			const uint32_t propNode = params[0x2C / sizeof(uint32_t)];
			uint32_t scaleWord = ParamWord((Node*)(uintptr_t)propNode, 0x1C);
			float scale = *(float*)&scaleWord;
			list = ParamWord((Node*)(uintptr_t)elem, 0x24);
			if (PlausibleNode((Node*)(uintptr_t)elem))
				((Node*)(uintptr_t)elem)->_86B4B0(8);
			const uint32_t sectionFirst = RawListElemWord(list, 0, sectionListType);
			scaleWord = ParamWord((Node*)(uintptr_t)sectionFirst, 0x0C);
			scale = *(float*)&scaleWord * scale * 1.1f;
			if (PlausibleNode((Node*)(uintptr_t)propNode))
				((Node*)(uintptr_t)propNode)->_86B4B0(7);
			Node* const prop = (Node*)(uintptr_t)propNode;
			if (prop && prop->m_Parameters)
				*(float*)&prop->m_Parameters[0x20 / sizeof(uint32_t)] = scale;
			const float local28 = 0.95f -
				(prop && prop->m_Parameters
					? *(float*)&prop->m_Parameters[0x20 / sizeof(uint32_t)] : 0.0f);

			if (flag40)
			{
				int idx7 = 0;
				for (;;)
				{
					const uint32_t list20 = ParamWord((Node*)(uintptr_t)elem, 0x20);
					if (PlausibleNode((Node*)(uintptr_t)elem))
						((Node*)(uintptr_t)elem)->_86B4B0(7);
					if (idx7 > RawListCount(list20, entityListType) - 1)
						break;
					const uint32_t firstElem = RawListElemWord(
						list20, idx7, entityListType);
					uint32_t list8 = 0;
					PollWord_869E80((Node*)(uintptr_t)firstElem, 8, list8);
					if (PlausibleNode((Node*)(uintptr_t)firstElem))
						((Node*)(uintptr_t)firstElem)->_86B4B0(8);
					int k = 0;
					while (k <= RawListCount(list8, sectionListType) - 1)
					{
						PollWord_869E80((Node*)(uintptr_t)firstElem, 8, list8);
						if (PlausibleNode((Node*)(uintptr_t)firstElem))
							((Node*)(uintptr_t)firstElem)->_86B4B0(8);
						const uint32_t s = RawListElemWord(list8, k, sectionListType);
						if ((int)ParamWord((Node*)(uintptr_t)s, 8) == (int)elem &&
						    status20 == 3)
							weightMin = (prop && prop->m_Parameters
								? *(float*)&prop->m_Parameters[0x20 / sizeof(uint32_t)] : 0.0f) * 1.5f;
						k += 1;
						PollWord_869E80((Node*)(uintptr_t)firstElem, 8, list8);
						if (PlausibleNode((Node*)(uintptr_t)firstElem))
							((Node*)(uintptr_t)firstElem)->_86B4B0(8);
					}
					idx7 += 1;
				}
			}

			if (weightMin < local28)
			{
				list = ParamWord((Node*)(uintptr_t)elem, 0x24);
				int flag14 = 0;
				if (PlausibleNode((Node*)(uintptr_t)elem))
					((Node*)(uintptr_t)elem)->_86B4B0(8);
				float lod1 = 0.0f;
				{
					const uint32_t sec = RawListElemWord(list, 0, sectionListType);
					Node* const n1 = (Node*)(uintptr_t)ParamWord(
						(Node*)(uintptr_t)sec, 4);
					if (PlausibleNode(n1))
						lod1 = n1->GetLodDistance();
				}
				list = ParamWord((Node*)(uintptr_t)elem, 0x24);
				if (PlausibleNode((Node*)(uintptr_t)elem))
					((Node*)(uintptr_t)elem)->_86B4B0(8);
				float lod2 = 0.0f;
				{
					const uint32_t sec = RawListElemWord(list, 0, sectionListType);
					Node* const n2 = (Node*)(uintptr_t)ParamWord(
						(Node*)(uintptr_t)sec, 8);
					if (PlausibleNode(n2))
						lod2 = n2->GetLodDistance();
				}
				if (lod2 < lod1)
					flag14 = 1;
				float local10 = local28;
				if (flag14 != 0)
					local10 = weightMin;

				bool localC = true;
				int local4 = 0;
				uint32_t queue = ParamWord((Node*)(uintptr_t)sectionFirst, 0x1C);
				while (local4 < RawListCount(queue, entityListType))
				{
					const uint32_t qelem = RawListElemWord(queue, local4, entityListType);
					const uint32_t qprop = GetPropWord_86A6A0(
						(Node*)(uintptr_t)qelem, 0x626);
					node->_86B4B0(0x21);
					params[0x90 / sizeof(uint32_t)] = qprop;
					bool after = false;
					for (;;)
					{
						if (local28 < local10 || local10 < weightMin)
						{
							after = true;
							break;
						}
						const uint32_t qparams = ParamWord((Node*)(uintptr_t)qprop, 0x18);
						const uint32_t fp20Word = ParamWord(
							(Node*)(uintptr_t)qparams, 0x20);
						const uint32_t fp0cWord = ParamWord(
							(Node*)(uintptr_t)qparams, 0x0C);
						const float fp20 = *(float*)&fp20Word;
						const float fp0c = *(float*)&fp0cWord;
						const float r = fp20 * 4.0f;
						if (local10 < fp0c + r && fp0c - r < local10)
							break;
						if (flag14 == 0)
							local10 -= fp20 * 2.0f;
						else
							local10 += fp20 * 2.0f;
					}
					if (!after)
						localC = false;
					if (PlausibleNode((Node*)(uintptr_t)elem))
						((Node*)(uintptr_t)elem)->_86B4B0(8);
					local4 += 1;
					queue = ParamWord((Node*)(uintptr_t)sectionFirst, 0x1C);
				}

				if (PlausibleNode((Node*)(uintptr_t)elem))
					((Node*)(uintptr_t)elem)->_86B4B0(8);
				if (RawListCount(queue, entityListType) < 1)
				{
					float randFloat = 0.0f;
					if (tBuiltin)
						tBuiltin->Rand_number(&randFloat);
					local10 = (local28 - weightMin) * randFloat + weightMin;
				}

				if (localC)
				{
					if (PlausibleNode(prop))
						prop->_86B4B0(0xA);
					if (prop && prop->m_Parameters)
						prop->m_Parameters[0x2C / sizeof(uint32_t)] = elem;
					const float zero = 0.0f;
					if (PlausibleNode(prop))
						prop->_86B4B0(1);
					if (prop && prop->m_Parameters)
						*(float*)&prop->m_Parameters[8 / sizeof(uint32_t)] = zero;
					if (PlausibleNode(prop))
						prop->_86B4B0(2);
					if (prop && prop->m_Parameters)
						*(float*)&prop->m_Parameters[0xC / sizeof(uint32_t)] = local10;
					buf[0] = 1;
					return;
				}
			}
		}

tail:
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		{
			int target = buf[1];
			Helper_62E140(thread, &target);
		}
		if (!thread->HasCallStackRef())
			buf[0] = 0;
	}

	//  Purpose: section-status helper @0x7C9FC0 (cdecl
	//  (thread, buf); buf[0] is the node to inspect; verified
	//  with REA + objdump): reads property 0x626 of buf[0]
	//  (journal 8) into params+0x2C, takes its params+0x28 node
	//  (journal 0x20) into params+0x8C and the section index from
	//  its params[1]. The addressed s_traffic_section element of
	//  that node's params+9 list gets Status (+0x10) = 0; when its
	//  Queue is non-empty Status becomes 1 and, after another
	//  property-0x626 read (journal 0x21 into params+0x90), 3
	//  when polledNode params+0xC < OneOverLength*5.0 +
	//  polledNode params+0x20.
	static void Helper_7C9FC0(ScriptThread*, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!buf || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const sectionListType = (DataType*)GlobalScriptsArray[159];
		Node* const input = (Node*)(uintptr_t)(uint32_t)buf[0];
		uint32_t prop626 = 0;
		if (PlausibleNode(input))
			input->GetScriptEntityPropertyValue(0x626, (uint8_t*)&prop626);
		node->_86B4B0(8);
		params[0x2C / sizeof(uint32_t)] = prop626;
		Node* const propNode = (Node*)(uintptr_t)prop626;
		const int sectionIndex = (int)ParamWord(propNode, 4);
		const uint32_t sectionNode = ParamWord(propNode, 0x28);
		node->_86B4B0(0x20);
		params[0x8C / sizeof(uint32_t)] = sectionNode;
		uint32_t listWord = ParamWord((Node*)(uintptr_t)sectionNode, 0x24);
		node->_86B4B0(8);
		uint32_t* elem = RawListElemPtr(listWord, sectionIndex, sectionListType);
		if (elem)
			elem[0x10 / sizeof(uint32_t)] = 0;
		listWord = ParamWord((Node*)(uintptr_t)params[0x8C / sizeof(uint32_t)], 0x24);
		node->_86B4B0(8);
		if (RawListCount(listWord, sectionListType) > 0)
		{
			elem = RawListElemPtr(listWord, sectionIndex, sectionListType);
			if (elem)
				elem[0x10 / sizeof(uint32_t)] = 1;
			node->_86B4B0(8);
			node->_86B4B0(8);
			uint32_t queueNode = 0;
			if (PlausibleNode(input))
				input->GetScriptEntityPropertyValue(0x626, (uint8_t*)&queueNode);
			node->_86B4B0(0x21);
			params[0x90 / sizeof(uint32_t)] = queueNode;
			Node* const polled = (Node*)(uintptr_t)queueNode;
			const uint32_t word0C = ParamWord(polled, 0x0C);
			const uint32_t word20 = ParamWord(polled, 0x20);
			const float field0C = *(float*)&word0C;
			const float field20 = *(float*)&word20;
			elem = RawListElemPtr(listWord, sectionIndex, sectionListType);
			node->_86B4B0(8);
			if (elem && field0C < *(float*)&elem[0x0C / sizeof(uint32_t)] * 5.0f + field20)
				elem[0x10 / sizeof(uint32_t)] = 3;
		}
	}

	//  Purpose: section-end-status helper @0x7CA1F0 (cdecl
	//  (thread, buf); buf[0] is the node to inspect; verified
	//  with REA + objdump): same shape as Helper_7C9FC0 but for
	//  EndStatus (+0x14): property-0x626 read (journal 8) into
	//  params+0x2C, params+0x28 node (journal 0x20) into
	//  params+0x8C, section index from its params[1]; the
	//  addressed element's EndStatus is cleared, and when its
	//  Queue is non-empty it becomes 1 and then 3 when
	//  OneOverLength*5.0 + polledNode params+0x20 <
	//  polledNode params+0xC (after the journal-0x21 read into
	//  params+0x90).
	static void Helper_7CA1F0(ScriptThread*, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!buf || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const sectionListType = (DataType*)GlobalScriptsArray[159];
		Node* const input = (Node*)(uintptr_t)(uint32_t)buf[0];
		uint32_t prop626 = 0;
		if (PlausibleNode(input))
			input->GetScriptEntityPropertyValue(0x626, (uint8_t*)&prop626);
		node->_86B4B0(8);
		params[0x2C / sizeof(uint32_t)] = prop626;
		Node* const propNode = (Node*)(uintptr_t)prop626;
		const int sectionIndex = (int)ParamWord(propNode, 4);
		const uint32_t sectionNode = ParamWord(propNode, 0x28);
		node->_86B4B0(0x20);
		params[0x8C / sizeof(uint32_t)] = sectionNode;
		uint32_t listWord = ParamWord((Node*)(uintptr_t)sectionNode, 0x24);
		node->_86B4B0(8);
		uint32_t* elem = RawListElemPtr(listWord, sectionIndex, sectionListType);
		if (elem)
			elem[0x14 / sizeof(uint32_t)] = 0;
		listWord = ParamWord((Node*)(uintptr_t)params[0x8C / sizeof(uint32_t)], 0x24);
		node->_86B4B0(8);
		if (RawListCount(listWord, sectionListType) > 0)
		{
			node->_86B4B0(8);
			uint32_t queueNode = 0;
			if (PlausibleNode(input))
				input->GetScriptEntityPropertyValue(0x626, (uint8_t*)&queueNode);
			node->_86B4B0(0x21);
			params[0x90 / sizeof(uint32_t)] = queueNode;
			Node* const polled = (Node*)(uintptr_t)queueNode;
			const uint32_t word0C = ParamWord(polled, 0x0C);
			const uint32_t word20 = ParamWord(polled, 0x20);
			const float field0C = *(float*)&word0C;
			const float field20 = *(float*)&word20;
			elem = RawListElemPtr(listWord, sectionIndex, sectionListType);
			node->_86B4B0(8);
			if (elem && *(float*)&elem[0x0C / sizeof(uint32_t)] * 5.0f + field20 < field0C)
				elem[0x14 / sizeof(uint32_t)] = 3;
		}
	}

	//  Purpose: section-queue helper @0x7CA460 (cdecl
	//  (thread, buf); buf[1] is an s_traffic_section buffer;
	//  verified with REA + objdump): with an empty Queue
	//  (list(Entity) at +0x1C) it writes 0 to buf[0]; otherwise
	//  it takes the first queued entity, reads its property
	//  0x626, journals 0x21 on this node and stores it into
	//  params+0x90. buf[0] becomes 3 when polledNode params+0x0C
	//  is greater than OneOverLength*5.0 + polledNode
	//  params+0x20, else 0.
	static void Helper_7CA460(ScriptThread*, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!buf || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		uint32_t* const section = (uint32_t*)(uintptr_t)(uint32_t)buf[1];
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		const uint32_t queueWord = section ? section[0x1C / sizeof(uint32_t)] : 0;
		buf[0] = 0;
		if (RawListCount(queueWord, listType) < 1)
			return;
		Node* const elem = (Node*)(uintptr_t)RawListElemWord(queueWord, 0, listType);
		uint32_t prop626 = 0;
		if (PlausibleNode(elem))
			elem->GetScriptEntityPropertyValue(0x626, (uint8_t*)&prop626);
		node->_86B4B0(0x21);
		params[0x90 / sizeof(uint32_t)] = prop626;
		Node* const polled = (Node*)(uintptr_t)prop626;
		const uint32_t word20 = ParamWord(polled, 0x20);
		const uint32_t word0C = ParamWord(polled, 0x0C);
		const float limit = (section ? *(float*)&section[0x0C / sizeof(uint32_t)] : 0.0f) * 5.0f +
			*(float*)&word20;
		buf[0] = (*(float*)&word0C > limit) ? 3 : 0;
	}

	//  Purpose: section-queue relink helper @0x7CA510 (cdecl
	//  (thread, buf); buf = {node, replacement}; verified with
	//  REA + objdump): reads property 0x626 of buf[0] (journal
	//  0x21 into params+0x90), then -- when both it and its
	//  params+0x28 are set -- addresses the s_traffic_section at
	//  index params[1] of that node's params+9 list. The section
	//  is cloned, its Queue is searched (Global65 op 7) for
	//  buf[0] and, on a hit, the entry is replaced by buf[1]
	//  (op 0xB). Every non-null queue element then gets
	//  AddProp(8, previous element), relinking the chain, and the
	//  cloned section replaces the original list entry (Global159
	//  op 0xB) before being freed.
	static void Helper_7CA510(ScriptThread*, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!buf || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const sectionType = (DataType*)GlobalScriptsArray[152];
		DataType* const entityListType = (DataType*)GlobalScriptsArray[65];
		DataType* const sectionListType = (DataType*)GlobalScriptsArray[159];
		auto listOp = [](DataType* type, int op, int* a, int* b, int* c) {
			if (!type)
				return;
			int* pp[3] = {a, b, c};
			type->PerformOperation(op, pp);
		};

		int section = 0;
		if (sectionType)
			sectionType->ReturnNew(&section);

		Node* const argNode = (Node*)(uintptr_t)(uint32_t)buf[0];
		uint32_t prop626 = 0;
		if (PlausibleNode(argNode))
			argNode->GetScriptEntityPropertyValue(0x626, (uint8_t*)&prop626);
		node->_86B4B0(0x21);
		params[0x90 / sizeof(uint32_t)] = prop626;

		if (buf[0] != 0)
		{
			Node* const propNode = (Node*)(uintptr_t)prop626;
			int sectionNode = (int)ParamWord(propNode, 0x28);
			if (sectionNode != 0)
			{
				sectionNode = (int)ParamWord((Node*)(uintptr_t)params[0x90 / sizeof(uint32_t)], 0x28);
				uint32_t listWord = ParamWord((Node*)(uintptr_t)sectionNode, 0x24);
				if (PlausibleNode((Node*)(uintptr_t)sectionNode))
					((Node*)(uintptr_t)sectionNode)->_86B4B0(8);
				if (RawListCount(listWord, sectionListType) != 0)
				{
					sectionNode = (int)ParamWord((Node*)(uintptr_t)params[0x90 / sizeof(uint32_t)], 0x28);
					listWord = ParamWord((Node*)(uintptr_t)sectionNode, 0x24);
					if (PlausibleNode((Node*)(uintptr_t)sectionNode))
						((Node*)(uintptr_t)sectionNode)->_86B4B0(8);

					const int sectionIndex = (int)ParamWord(
						(Node*)(uintptr_t)params[0x90 / sizeof(uint32_t)], 4);
					uint32_t* const elem = RawListElemPtr(listWord, sectionIndex, sectionListType);
					int sectionClone = elem ? (int)*elem : 0;
					if (sectionType)
					{
						sectionType->Clone(&sectionClone, &sectionClone);
						sectionType->Delete((char*)&section);
					}
					section = sectionClone;

					int queueWord = (int)ParamWord((Node*)(uintptr_t)section, 0x1C);
					int opValue = (int)buf[0];
					int indexOut = 0;
					listOp(entityListType, 7, &indexOut, &opValue, &queueWord);
					if (indexOut <= -1)
					{
						//  not found: result flag stays 0
					}
					else
					{
						opValue = buf[1];
						queueWord = (int)ParamWord((Node*)(uintptr_t)section, 0x1C);
						listOp(entityListType, 0xB, &indexOut, &opValue, &queueWord);
					}

					int previousElem = 0;
					for (int counter = 0;
					     counter < RawListCount((uint32_t)queueWord, entityListType);
					     ++counter)
					{
						const int elemWord = (int)RawListElemWord(
							(uint32_t)queueWord, counter, entityListType);
						if (elemWord != 0)
						{
							Node* const queueNode = (Node*)(uintptr_t)(uint32_t)elemWord;
							uint32_t polled626 = 0;
							if (PlausibleNode(queueNode))
								queueNode->GetScriptEntityPropertyValue(0x626, (uint8_t*)&polled626);
							int value = previousElem;
							Node* const polledNode = (Node*)(uintptr_t)polled626;
							if (PlausibleNode(polledNode))
								polledNode->AddScriptProperty(8, (uint32_t*)&value);
							previousElem = elemWord;
						}
					}

					sectionNode = (int)ParamWord(
						(Node*)(uintptr_t)params[0x90 / sizeof(uint32_t)], 0x28);
					listWord = ParamWord((Node*)(uintptr_t)sectionNode, 0x24);
					if (PlausibleNode((Node*)(uintptr_t)sectionNode))
						((Node*)(uintptr_t)sectionNode)->_86B4B0(8);
					int entryIndex = (int)ParamWord(
						(Node*)(uintptr_t)params[0x90 / sizeof(uint32_t)], 4);
					int newSection = section;
					int targetList = (int)listWord;
					listOp(sectionListType, 0xB, &entryIndex, &newSection, &targetList);
				}
			}
		}
		if (sectionType)
			sectionType->Delete((char*)&section);
	}

	//  Purpose: route/section update helper @0x7CA770 (cdecl
	//  (thread, buf); called by Helper_7D0FE0): reads property
	//  0x626 of buf[1] into this node's params+0x2C, clones the
	//  matching s_traffic_section and rebuilds its world transform
	//  from the section params+0x4/+0x8 nodes, interpolates the
	//  section position, derives a normalized heading/up basis, and
	//  applies it with FastSetPos/FastSetOrient before the
	//  Helper_7CA3B0/@7CA460 tail. Frame slots are
	//  reused between word and float bit patterns, so every slot below
	//  keeps the type its instruction gives it; each call receiver was
	//  resolved from the assembly.
	static void Helper_7CA770(ScriptThread* thread, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !buf || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const sectionType = (DataType*)GlobalScriptsArray[152];
		DataType* const sectionListType = (DataType*)GlobalScriptsArray[159];
		DataType* const entityListType = (DataType*)GlobalScriptsArray[65];
		Node* const savedCurrent = node;
		Node* const bufNode = (Node*)(uintptr_t)(uint32_t)buf[1];

		int secE0 = 0;
		if (sectionType)
			sectionType->ReturnNew(&secE0);
		auto cleanup = [&]() {
			if (sectionType)
				sectionType->Delete((char*)&secE0);
		};
		auto f32 = [](uint32_t u) {
			union { uint32_t u; float f; } v;
			v.u = u;
			return v.f;
		};
		auto u32 = [](float f) {
			union { uint32_t u; float f; } v;
			v.f = f;
			return v.u;
		};
		auto gate = [&]() { return thread->HasCallStackRef(); };

		auto body = [&]() {
			float v130 = 0.0f;
			uint32_t w12c = 0, w128 = 0;
			float v124 = 0.0f;
			float v120 = 0.0f, v11c = 0.0f, v118 = 0.0f;
			uint32_t w114 = 0;
			uint32_t w110 = 0;
			float v10c = 0.0f, v108 = 0.0f, v104 = 0.0f, v100 = 0.0f;
			uint32_t wfc = 0;
			float vf8 = 0.0f, vf4 = 0.0f, vf0 = 0.0f;
			uint32_t wec = 0;
			uint32_t we8 = 0;              //  property-0x626 node
			uint32_t we4 = 0;
			float vdc = 0.0f, vd8 = 0.0f, vd4 = 0.0f;
			uint32_t wd4 = 0;
			float vd0 = 0.0f, vcc = 0.0f, vc8 = 0.0f, vc4 = 0.0f;
			float vc0 = 0.0f, vbc = 0.0f, vb8 = 0.0f, vb4 = 0.0f, vb0 = 0.0f;
			uint32_t wac = 0, wa8 = 0, wa4[2] = {0, 0};
			float v9c = 0.0f, v98 = 0.0f, v94 = 0.0f, v90 = 0.0f;
			float v8c = 0.0f, v88 = 0.0f, v84 = 0.0f, v80 = 0.0f, v7c = 0.0f;
			uint32_t w78 = 0, w74 = 0, w70 = 0;
			float v6c = 1.0f;
			uint32_t w68 = 0;
			float v64 = 0.0f;
			uint32_t w60 = 0;
			uint32_t w5c = 0;
			float v58 = 0.0f, v54 = 0.0f, v50 = 0.0f;
			uint32_t w4c = 0, w48 = 0;
			float v44 = 0.0f, v40 = 0.0f;
			float v3c = 0.0f;
			uint32_t w38 = 0, w34 = 0, w30 = 0, w2c = 0, w28 = 0;
			uint32_t w24 = 0, w20 = 0;
			uint32_t w1c = 0, w18 = 0, w14 = 0, w10 = 0;
			float vc = 0.0f;
			uint32_t w8 = 0, w4 = 0;
			uint32_t poll = 0;
			float f160 = 0.0f, f15c = 0.0f, f158 = 0.0f, f154 = 0.0f;
			float f150 = 0.0f, f14c = 0.0f, f148 = 0.0f, f144 = 0.0f;
			float f140 = 0.0f, f13c = 0.0f, f138 = 0.0f, f134 = 0.0f;
			float f130 = 0.0f, f12c = 0.0f, f128 = 0.0f, f124 = 0.0f;
			float f120 = 0.0f, f11c = 0.0f, f118 = 0.0f, f114 = 0.0f;
			float f110 = 0.0f, f10c = 0.0f, f108 = 0.0f, f104 = 0.0f;
			float f100 = 0.0f, ffc = 0.0f, ff8 = 0.0f, ff4 = 0.0f, ff0 = 0.0f;
			float fec = 0.0f;
			float fe0 = 0.0f;
			float fc0 = 0.0f, fbc = 0.0f, fb8 = 0.0f;
			float fb4 = 0.0f, fb0 = 0.0f, fac = 0.0f;
			float f68 = 0.0f, f64 = 0.0f, f60 = 0.0f;
			float f9c = 0.0f, f98 = 0.0f, f94 = 0.0f, f90 = 0.0f;
			float f8c = 0.0f, f88 = 0.0f, f84 = 0.0f, f80 = 0.0f;
			float f78 = 0.0f, f74 = 0.0f, f70 = 0.0f;

			Node* propNode = nullptr;
			auto propStatus = [&]() -> uint32_t {
				return ParamWord(propNode, 0x18);
			};
			auto propProgress = [&]() -> float {
				return f32(ParamWord(propNode, 0xC));
			};
			auto propLength = [&]() -> float {
				return f32(ParamWord(propNode, 0x20));
			};
			auto writeStatus = [&](uint32_t st) {
				if (!PlausibleNode(propNode))
					return;
				propNode->_86B4B0(5);
				if (propNode->m_Parameters)
					propNode->m_Parameters[0x18 / sizeof(uint32_t)] = st;
			};

			//  @7CA90B: property 0x626 of buf[1] into params+0x2C.
			we8 = (uint32_t)(uintptr_t)GetPropWord_86A6A0(bufNode, 0x626);
			node->_86B4B0(8);
			params[0x2C / sizeof(uint32_t)] = we8;
			propNode = (Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)];
			we8 = ParamWord(propNode, 0x28);
			const uint32_t list24 = ParamWord(propNode, 0x24);
			node->_86B4B0(8);
			{
				uint32_t* const elem = RawListElemPtr(
					list24, (int)ParamWord(propNode, 4), sectionListType);
				w5c = elem ? *elem : 0;
			}
			if (sectionType)
				sectionType->Clone((const int*)&w5c, (int*)&w5c);
			if (sectionType)
				sectionType->Delete((char*)&secE0);
			secE0 = (int)w5c;
			vdc = propProgress();
			{
				Node* const n4 = (Node*)(uintptr_t)ParamWord((Node*)(uintptr_t)secE0, 4);
				if (PlausibleNode(n4))
					n4->GetWorldPos(*(Vector4f*)&f110);
			}
			vd8 = f110;
			wd4 = u32(f10c);
			vd4 = f10c;
			vd0 = f108;
			if (gate())
				return;
			{
				Node* const n8 = (Node*)(uintptr_t)ParamWord((Node*)(uintptr_t)secE0, 8);
				if (PlausibleNode(n8))
					n8->GetWorldPos(*(Vector4f*)&ff4);
			}
			f110 = ff4;
			vcc = ff4;
			f10c = ff0;
			f108 = fec;
			vc8 = ff0;
			vc4 = fec;
			if (gate())
				return;
			{
				Node* const n4 = (Node*)(uintptr_t)ParamWord((Node*)(uintptr_t)secE0, 4);
				if (PlausibleNode(n4))
					n4->GetWorldOrient((int*)&f160);
			}
			f150 = f160;
			f14c = f15c;
			f148 = f158;
			f144 = f154;
			f120 = f160;
			f114 = f154;
			f118 = f158;
			f11c = f15c;
			{
				float fv9 = 1.0f / sqrtf(f160 * f160 + f15c * f15c +
					f158 * f158 + f154 * f154);
				const float fv10 = fv9 * f154;
				const float fv7 = 0.0f - f160 * fv9;
				const float fv8 = 0.0f - f15c * fv9;
				fv9 = 0.0f - f158 * fv9;
				f130 = fv10 * 0.0f + fv7 * 0.0f + (fv8 * 1.0f - fv9 * 0.0f);
				f124 = fv10 * 0.0f - (fv9 * 1.0f + fv8 * 0.0f + fv7 * 0.0f);
				f12c = fv10 * 0.0f + (fv9 * 0.0f - fv7 * 1.0f) + fv8 * 0.0f;
				f128 = fv10 * 1.0f + (fv7 * 0.0f - fv8 * 0.0f) + fv9 * 0.0f;
				ff4 = f128 * f158 + f12c * f15c + f130 * f160;
				f104 = f160 * f124;
				f100 = f124 * f15c;
				ffc = f124 * f158;
				ff8 = f154;
				f134 = f124 * f154 - ff4;
				fv9 = fe0;
				f140 = (f104 + f130 * f154 + (f12c * f158 - f128 * f15c)) * fv9;
				f138 = fv9 * (ffc + (f130 * f15c - f160 * f12c) + f128 * f154);
				f13c = fv9 * (f100 + (f160 * f128 - f130 * f158) + f12c * f154);
				f160 = f140 + vd8;
				f15c = f13c + vd4;
				f158 = f138 + vd0;
				f154 = 0.0f;
				fc0 = f160;
				fbc = f15c;
				fb8 = f158;
			}
			if (gate())
				return;
			{
				Node* const n8 = (Node*)(uintptr_t)ParamWord((Node*)(uintptr_t)secE0, 8);
				if (PlausibleNode(n8))
					n8->GetWorldOrient((int*)&f160);
			}
			f120 = f160;
			f114 = f154;
			f118 = f158;
			f11c = f15c;
			f140 = vcc;
			f13c = vc8;
			f138 = vc4;
			f134 = 0.0f;
			{
				float fv9 = 1.0f / sqrtf(f160 * f160 + f15c * f15c +
					f158 * f158 + f154 * f154);
				const float fv10 = fv9 * f154;
				const float fv7 = 0.0f - f160 * fv9;
				const float fv8 = 0.0f - f15c * fv9;
				fv9 = 0.0f - f158 * fv9;
				f130 = fv10 * 0.0f + fv7 * 0.0f + (fv8 * 1.0f - fv9 * 0.0f);
				f12c = fv10 * 0.0f + (fv9 * 0.0f - fv7 * 1.0f) + fv8 * 0.0f;
				f128 = fv10 * 1.0f + (fv7 * 0.0f - fv8 * 0.0f) + fv9 * 0.0f;
				f124 = fv10 * 0.0f - (fv9 * 1.0f + fv8 * 0.0f + fv7 * 0.0f);
				ff4 = f128 * f158 + f12c * f15c + f130 * f160;
				const float fv7b = f130 * f154;
				const float fv8b = f12c * f154;
				const float fv11 = f128 * f154;
				f104 = f160 * f124;
				f100 = f124 * f15c;
				ffc = f124 * f158;
				ff8 = f154;
				const float fv10b = f160 * f128;
				f154 = f124 * f154 - ff4;
				const float fv12 = f130 * f158;
				const float fv13 = f160 * f12c;
				fv9 = fe0;
				f160 = (f104 + fv7b + (f12c * f158 - f128 * f15c)) * fv9;
				f158 = fv9 * (ffc + (f130 * f15c - fv13) + fv11);
				f15c = fv9 * (f100 + (fv10b - fv12) + fv8b);
			}
			f150 = vcc - f160;
			f14c = vc8 - f15c;
			f148 = vc4 - f158;
			f144 = 0.0f;
			fb4 = f150;
			fb0 = f14c;
			fac = f148;
			if (gate())
				return;
			if (1.0f < vdc)
			{
				we4 = 1;
				vdc = 1.0f;
			}
			{
				const float fa8 = 1.0f - vdc;
				const float fa4 = vdc * vdc;
				f9c = fa8 * fa8;
				f98 = f9c * fa8;
				f140 = vd8 * f98;
				f13c = f32(wd4) * f98;
				const float fa0 = fa4 * vdc;
				f138 = vd0 * f98;
				f100 = vdc * 3.0f * f9c;
				f104 = f100 * fc0;
				ffc = f100 * fb8;
				f100 = f100 * fbc;
				float fv9 = fa4 * 3.0f * fa8;
				f134 = 0.0f;
				ff8 = 0.0f;
				f160 = f140 + f104 + fv9 * f150 + vcc * fa0;
				f15c = f13c + f100 + fv9 * f14c + vc8 * fa0;
				f158 = f138 + ffc + fv9 * f148 + vc4 * fa0;
				f154 = 0.0f;
				f94 = f160;
				f90 = f15c;
				f8c = f158;
				PollWord_869E80(bufNode, 10, poll);
				v58 = f32(poll);
				f160 = v58 + f94;
				f15c = v54 + f90;
				f158 = v50 + f8c;
				const float f7c = fa8 * vdc;
				f154 = 0.0f;
				f88 = f160;
				f84 = f15c;
				f80 = f158;
				node->_86B4B0(0x25);
				f138 = fa4 * 3.0f;
				f130 = f138 * vcc;
				f128 = f138 * vc4;
				f12c = f138 * vc8;
				f124 = 0.0f;
				f140 = f138 * fb4;
				f13c = f138 * fb0;
				fv9 = f7c * 6.0f;
				f138 = f138 * fac;
				f104 = fv9 * fc0;
				f100 = fv9 * fbc;
				const float fv10 = f9c * 3.0f;
				f134 = 0.0f;
				ffc = fv9 * fb8;
				ff8 = 0.0f;
				float* const pfVar1 = (float*)((char*)node->m_Parameters + 0xB4);
				pfVar1[0] = f130 +
					((fv9 * fb4 + ((fv10 * fc0 + (0.0f - fv10 * vd8)) - f104)) - f140);
				*(float*)((char*)node->m_Parameters + 0xB8) =
					f12c +
					((fv9 * fb0 + ((fv10 * fbc + (0.0f - fv10 * (float)wd4)) - f100)) - f13c);
				*(float*)((char*)node->m_Parameters + 0xBC) =
					f128 +
					((fv9 * fac + ((fv10 * fb8 + (0.0f - fv10 * vd0)) - ffc)) - f138);
				f150 = pfVar1[0];
				f14c = *(float*)((char*)node->m_Parameters + 0xB8);
				f148 = *(float*)((char*)node->m_Parameters + 0xBC);
				if (pfVar1[0] * pfVar1[0] +
				    *(float*)((char*)node->m_Parameters + 0xBC) *
				    *(float*)((char*)node->m_Parameters + 0xBC) +
				    *(float*)((char*)node->m_Parameters + 0xB8) *
				    *(float*)((char*)node->m_Parameters + 0xB8) == 0.0f)
				{
					f160 = f150;
					f15c = f14c;
					f158 = f148;
					f150 = fv9 * fb4;
					f14c = fv9 * fb0;
					f148 = fv9 * fac;
				}
				else
				{
					f158 = 1.0f / sqrtf(f150 * f150 + f14c * f14c + f148 * f148);
					f160 = f150 * f158;
					f15c = f14c * f158;
					f158 = f158 * f148;
				}
				f144 = 0.0f;
				f154 = 0.0f;
				f110 = f160;
				f10c = f15c;
				f108 = f158;
				node->_86B4B0(0x25);
				pfVar1[0] = f110;
				*(float*)((char*)node->m_Parameters + 0xB8) = f10c;
				*(float*)((char*)node->m_Parameters + 0xBC) = f108;
				f160 = pfVar1[0];
				f15c = *(float*)((char*)node->m_Parameters + 0xB8);
				f158 = *(float*)((char*)node->m_Parameters + 0xBC);
				f154 = 0.0f;
				float fv6[4] = {0, 0, 0, 0};
				if (tBuiltin)
					tBuiltin->GetUpVector(*(Vector4f*)fv6);
				fv9 = f158 * fv6[1] - f15c * fv6[2];
				f158 = fv6[0] * f15c - f160 * fv6[1];
				if (f158 * f158 + 0.0f + fv9 * fv9 == 0.0f)
				{
					f15c = 0.0f;
					f160 = fv9;
				}
				else
				{
					const float fv10b = 1.0f / sqrtf(fv9 * fv9 + f158 * f158 + 0.0f);
					f160 = fv9 * fv10b;
					f15c = fv10b * 0.0f;
					f158 = f158 * fv10b;
				}
				f110 = f160;
				f10c = f15c;
				f108 = f158;
				f68 = f160;
				f64 = f15c;
				f60 = f158;
				f140 = pfVar1[0];
				f13c = *(float*)((char*)node->m_Parameters + 0xB8);
				f138 = *(float*)((char*)node->m_Parameters + 0xBC);
				f134 = 0.0f;
				f154 = 0.0f;
				f150 = f158 * *(float*)((char*)node->m_Parameters + 0xB8) -
					f15c * *(float*)((char*)node->m_Parameters + 0xBC);
				f148 = f15c * pfVar1[0] -
					*(float*)((char*)node->m_Parameters + 0xB8) * f160;
				f14c = *(float*)((char*)node->m_Parameters + 0xBC) * f160 -
					f158 * pfVar1[0];
				f144 = 0.0f;
				float mat[16] = {0};
				mat[0] = f160; mat[1] = f15c; mat[2] = f158;
				mat[4] = f150; mat[5] = f14c; mat[6] = f148;
				mat[8] = f140; mat[9] = f13c; mat[10] = f138;
				mat[15] = 1.0f;
				float quat[4] = {0, 0, 0, 0};
				Helper_46BB10(mat, quat);
				f150 = quat[0];
				f14c = quat[1];
				f148 = quat[2];
				f144 = quat[3];
				v6c = 1.0f / sqrtf(f14c * f14c + f148 * f148 +
					f144 * f144 + f150 * f150);
				f78 = f150 * v6c;
				f74 = f14c * v6c;
				f70 = f148 * v6c;
				v6c = f144 * v6c;
				int posArgs[4] = {(int)f88, (int)f84, (int)f80, 0};
				bufNode->FastSetPos(posArgs);
				if (gate())
					return;
				{
					//  Native memory order is {w,x,y,z}
					//  (Quaternion layout), filled from
					//  local_160/15C/158/154.
					Orientation orient;
					orient.w = f78;
					orient.x = f74;
					orient.y = f70;
					orient.z = v6c;
					bufNode->FastSetOrient(orient);
				}
				if (gate())
					return;
				bufNode->TriggerScript(0x41, 0x41, nullptr);
				if (gate())
					return;
				{
					const float half = f32(ParamWord(propNode, 0x1C)) * 0.5f;
					Vector4f moveArgs(0.0f, 0.0f, 0.0f, half);
					bufNode->MoveLocal(moveArgs);
				}
				if (gate())
					return;
				bufNode->SetFadeThreshold(0.11f);
				bufNode->SetFadeThreshold(0.11f);
				{
					int h3b0 = 0;
					int h460 = 0;
					ScriptThread::CurrentScriptNode = savedCurrent;
					Helper_7CA3B0(thread, &h3b0);
					if (PlausibleNode((Node*)(uintptr_t)secE0))
						*(uint32_t*)((char*)(uintptr_t)secE0 + 0x10) = (uint32_t)h3b0;
					if (gate())
						return;
					ScriptThread::CurrentScriptNode = savedCurrent;
					Helper_7CA460(thread, &h460);
					if (PlausibleNode((Node*)(uintptr_t)secE0))
						*(uint32_t*)((char*)(uintptr_t)secE0 + 0x14) = (uint32_t)h460;
				}
				if (gate())
					return;
				{
					const uint32_t sectIndex = ParamWord(propNode, 0x28);
					const uint32_t listWord = ParamWord((Node*)(uintptr_t)sectIndex, 0x24);
					node->_86B4B0(8);
					int opArgs[3] = {(int)(uintptr_t)secE0, (int)ParamWord(propNode, 4), (int)listWord};
					int* pp[1] = {opArgs};
					if (sectionListType)
						sectionListType->PerformOperation(0xB, pp);
					*buf = (int)we4;
				}
			}
		};
		body();
		cleanup();
	}

	//  Purpose: traffic-section arrival/drive helper @0x7CC980
	//  (cdecl (thread, buf); called by Handler_7D4600 cases 10/21):
	//  reads property 0x626 of buf[1] into params+0x2C, advances the
	//  selected section along the route (progress from params+3/4/8
	//  and Scene::TimePassed), rebuilds the section transform and
	//  applies it (FastSetPos/FastSetOrient), then polls 0/10,
	//  triggers 0x1DD and runs Helper_7C9FC0/@7CA1F0. The GOG frame
	//  reuses slots between word and float bit patterns; each use
	//  keeps the type its instruction gives it and call receivers
	//  were resolved from the assembly.
	static void Helper_7CC980(ScriptThread* thread, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !buf || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const sectionType = (DataType*)GlobalScriptsArray[152];
		DataType* const sectionListType = (DataType*)GlobalScriptsArray[159];
		Node* const savedCurrent = node;
		Node* const bufNode = (Node*)(uintptr_t)(uint32_t)buf[1];

		int secMain = 0;      //  local_124
		int secTmp = 0;       //  local_12C
		if (sectionType)
			sectionType->ReturnNew(&secMain);
		auto cleanup = [&]() {
			if (sectionType)
				sectionType->Delete((char*)&secMain);
		};
		auto f32 = [](uint32_t u) {
			union { uint32_t u; float f; } v;
			v.u = u;
			return v.f;
		};
		auto gate = [&]() { return thread->HasCallStackRef(); };

		auto body = [&]() {
			uint32_t prop626 = 0;      //  local_144
			int flag128 = 0;          //  local_128
			float v120 = 0.0f, v11c = 0.0f;
			float v118 = 0.0f, v114 = 0.0f, v110 = 0.0f;
			float v100 = 0.0f, vfc = 0.0f, vf8 = 0.0f;
			float vf4 = 0.0f, vf0 = 0.0f, vec = 0.0f;
			float v10c = 0.0f, v108 = 0.0f, v104 = 0.0f;
			float ve8 = 0.0f, vdc = 0.0f, vd8 = 0.0f;
			float vd4 = 0.0f, vd0 = 0.0f, vcc = 0.0f;
			float vbc = 0.0f, vc8 = 0.0f, vc4 = 0.0f, vc0 = 0.0f;
			float ve4 = 0.0f, ve0 = 0.0f;
			float v54 = 0.0f, v50 = 0.0f, v4c = 0.0f;
			int i74 = 0;
			float v70 = 0.0f;
			float v68 = 0.0f, v6c = 0.0f, v64 = 0.0f;
			float v5c = 0.0f, v58 = 0.0f, v60 = 0.0f;
			float vb8 = 0.0f, vb4 = 0.0f, vb0 = 0.0f;
			float vac = 0.0f, va8 = 0.0f, va4 = 0.0f, va0 = 0.0f;
			float v48 = 0.0f, v44 = 0.0f, v40 = 0.0f;
			float v38 = 0.0f, v34 = 0.0f, v30 = 0.0f;
			float v28 = 0.0f, v24 = 0.0f, v20 = 0.0f;
			float v1c = 0.0f, v18 = 0.0f, v14 = 0.0f, v10 = 0.0f;
			float vc = 0.0f;
			float f1bc = 0.0f, f1b8 = 0.0f, f1b4 = 0.0f, f1b0 = 0.0f;
			float f1ac = 0.0f, f1a8 = 0.0f, f1a4 = 0.0f, f1a0 = 0.0f;
			float f19c = 0.0f, f198 = 0.0f, f194 = 0.0f, f190 = 0.0f;
			float f18c = 0.0f, f188 = 0.0f, f184 = 0.0f, f180 = 0.0f;
			float f17c = 0.0f, f178 = 0.0f, f174 = 0.0f, f170 = 0.0f;
			float f16c = 0.0f, f168 = 0.0f, f164 = 0.0f, f160 = 0.0f;
			float f15c = 0.0f, f158 = 0.0f, f154 = 0.0f, f150 = 0.0f;
			float f14c = 0.0f, f148 = 0.0f;
			float f140 = 0.0f, f13c = 0.0f, f138 = 0.0f, f134 = 0.0f;
			float f90 = 0.0f, f8c = 0.0f, f88 = 0.0f;
			float f84 = 0.0f, f80 = 0.0f, f7c = 0.0f;
			float f9c = 0.0f, f98 = 0.0f, f94 = 0.0f;

			//  @7CCA43: property 0x626 of buf[1] into params+0x2C.
			prop626 = (uint32_t)(uintptr_t)GetPropWord_86A6A0(bufNode, 0x626);
			node->_86B4B0(8);
			params[0x2C / sizeof(uint32_t)] = prop626;
			Node* const propNode = (Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)];
			if (f32(ParamWord(propNode, 0x10)) == 0.0f)
			{
				*buf = 0;
			}
			else
			{
				uint32_t listWord = (uint32_t)(uintptr_t)ParamNode(propNode, 0x28);
				const uint32_t sectionList = ParamWord((Node*)(uintptr_t)listWord, 0x24);
				node->_86B4B0(8);
				{
					uint32_t* const elem = RawListElemPtr(
						sectionList, (int)ParamWord(propNode, 4), sectionListType);
					secTmp = elem ? (int)*elem : 0;
				}
				if (sectionType)
					sectionType->Clone((const int*)&secTmp, (int*)&secTmp);
				if (sectionType)
					sectionType->Delete((char*)&secMain);
				secMain = secTmp;
				Node* const secNode = (Node*)(uintptr_t)secMain;
				v120 = f32(ParamWord(propNode, 0x10)) * Scene::TimePassed * f32(ParamWord(secNode, 3)) +
					f32(ParamWord(propNode, 0xC));
				v11c = f32(ParamWord(propNode, 0x10)) * 0.2f;
				{
					Node* const n4 = (Node*)(uintptr_t)ParamWord(secNode, 4);
					if (PlausibleNode(n4))
						n4->GetWorldPos(*(Vector4f*)&f15c);
				}
				v114 = f158;
				v118 = f15c;
				v110 = f154;
				if (gate())
					goto done;
				{
					Node* const n8 = (Node*)(uintptr_t)ParamWord(secNode, 8);
					if (PlausibleNode(n8))
						n8->GetWorldPos(*(Vector4f*)&f150);
				}
				f15c = f150;
				v10c = f150;
				f158 = f14c;
				f154 = f148;
				v108 = f14c;
				v104 = f148;
				if (gate())
					goto done;
				{
					Node* const n4 = (Node*)(uintptr_t)ParamWord(secNode, 4);
					if (PlausibleNode(n4))
						n4->GetWorldOrient((int*)&f1bc);
				}
				f140 = f1bc;
				f13c = f1b8;
				f138 = f1b4;
				f134 = f1b0;
				f17c = f1bc;
				f170 = f1b0;
				f174 = f1b4;
				f178 = f1b8;
				f1ac = v118;
				f1a8 = v114;
				f1a4 = v110;
				f1a0 = 0.0f;
				{
					float fv16 = 1.0f / sqrtf(f1bc * f1bc + f1b8 * f1b8 +
						f1b4 * f1b4 + f1b0 * f1b0);
					float fv2 = f1b0 * fv16;
					float fv14 = 0.0f - f1bc * fv16;
					float fv15 = 0.0f - f1b8 * fv16;
					fv16 = 0.0f - f1b4 * fv16;
					f16c = fv2 * 0.0f + fv14 * 0.0f + (fv15 * 1.0f - fv16 * 0.0f);
					f168 = fv2 * 0.0f + fv15 * 0.0f + (fv16 * 0.0f - fv14 * 1.0f);
					f164 = fv2 * 1.0f + fv16 * 0.0f + (fv14 * 0.0f - fv15 * 0.0f);
					f160 = fv2 * 0.0f - (fv16 * 1.0f + fv15 * 0.0f + fv14 * 0.0f);
					f150 = f1b8 * f16c;
					f190 = f160 * f1b0 -
						(f164 * f1b4 + f168 * f1b8 + f16c * f1bc);
					f194 = f32((uint32_t)(uintptr_t)secTmp);
					f19c = (f160 * f1bc +
						f1b0 * f16c + (f168 * f1b4 - f164 * f1b8)) * f194;
					f198 = (f160 * f1b8 +
						f168 * f1b0 + (f164 * f1bc - f1b4 * f16c)) * f194;
					f194 = (f160 * f1b4 +
						f164 * f1b0 + (f150 - f168 * f1bc)) * f194;
					f1bc = f19c + v118;
					f1b8 = f198 + v114;
					f1b4 = f194 + v110;
					f180 = 0.0f;
					f1b0 = 0.0f;
					f18c = f1bc;
					f188 = f1b8;
					f184 = f1b4;
					v100 = f1bc;
					vfc = f1b8;
					vf8 = f1b4;
				}
				if (gate())
					goto done;
				{
					Node* const n8 = (Node*)(uintptr_t)ParamWord(secNode, 8);
					if (PlausibleNode(n8))
						n8->GetWorldOrient((int*)&f1bc);
				}
				{
					const float fv6 = v104;
					const float fv5 = v108;
					const float fv4 = v10c;
					f140 = f1bc;
					f13c = f1b8;
					f138 = f1b4;
					f134 = f1b0;
					f1ac = v10c;
					f17c = f1bc;
					f1a8 = v108;
					f174 = f1b4;
					f178 = f1b8;
					f170 = f1b0;
					f1a4 = v104;
					f1a0 = 0.0f;
					float fv7[4] = {0, 0, 0, 0};
					if (tBuiltin)
						tBuiltin->GetInVector(*(Vector4f*)fv7);
					const float fv16a = fv7[0];
					const float fv2 = fv7[1];
					const float fv14 = fv7[2];
					float fv16 = 1.0f / sqrtf(f17c * f17c + f178 * f178 +
						f174 * f174 + f170 * f170);
					const float fv3 = f170 * fv16;
					const float fv12 = 0.0f - f17c * fv16;
					const float fv13 = 0.0f - f178 * fv16;
					fv16 = 0.0f - f174 * fv16;
					f150 = fv16a * fv12 + fv14 * fv16 + fv2 * fv13;
					f16c = fv16a * fv3 + fv12 * 0.0f + (fv14 * fv13 - fv16 * fv2);
					f160 = fv3 * 0.0f - f150;
					f168 = fv2 * fv3 + (fv16a * fv16 - fv12 * fv14) + fv13 * 0.0f;
					f164 = fv14 * fv3 + (fv12 * fv2 - fv16a * fv13) + fv16 * 0.0f;
					f19c = f160 * f17c + f16c * f170 + (f168 * f174 - f164 * f178);
					f190 = f160 * f170 - (f16c * f17c + f164 * f174 + f168 * f178);
					f198 = f160 * f178 + (f164 * f17c - f16c * f174) + f168 * f170;
					f194 = f160 * f174 + (f16c * f178 - f168 * f17c) + f164 * f170;
					f184 = f32((uint32_t)(uintptr_t)secTmp);
					f18c = f19c * f184;
					f188 = f198 * f184;
					f184 = f194 * f184;
					f1bc = fv4 - f18c;
					f1b8 = fv5 - f188;
					f1b4 = fv6 - f184;
					f1a0 = 0.0f;
					f1b0 = 0.0f;
					f1ac = f1bc;
					f1a8 = f1b8;
					f1a4 = f1b4;
					f180 = f190;
					vf4 = f1bc;
					vf0 = f1b8;
					vec = f1b4;
				}
				if (gate())
					goto done;
				if (1.0f < v120)
					flag128 = 1;
				f150 = v120;
				node->_86B4B0(2);
				if (propNode->m_Parameters)
					*(float*)&propNode->m_Parameters[3] = f150;
				ve8 = 1.0f - v120;
				vdc = ve8 * ve8;
				vd8 = vdc * ve8;
				f19c = v118 * vd8;
				f198 = v114 * vd8;
				f194 = v110 * vd8;
				f188 = v120 * 3.0f * vdc;
				f18c = f188 * v100;
				f184 = f188 * vf8;
				f188 = f188 * vfc;
				ve4 = v120 * v120;
				vc0 = ve4 * 3.0f;
				{
					const float fv16 = ve8 * vc0;
					f190 = 0.0f;
					f180 = 0.0f;
					ve0 = ve4 * v120;
					f1ac = f18c + fv16 * vf4 + v10c * ve0;
					f1a8 = f188 + fv16 * vf0 + v108 * ve0;
					f1a4 = f184 + fv16 * vec + v104 * ve0;
					f1bc = f19c + f1ac;
					f1b8 = f198 + f1a8;
					f1b4 = f194 + f1a4;
					f1a0 = 0.0f;
					f1b0 = 0.0f;
					vbc = vdc * 3.0f;
					vc8 = ve8 * v120;
					vc4 = vc8 * 6.0f;
					vd4 = f1bc;
					vd0 = f1b8;
					vcc = f1b4;
					node->_86B4B0(0x25);
					f17c = v10c * vc0;
					f16c = vf4 * vc0;
					f178 = v108 * vc0;
					f168 = vf0 * vc0;
					f174 = v104 * vc0;
					f164 = vec * vc0;
					f170 = 0.0f;
					f18c = v100 * vc4;
					f188 = vfc * vc4;
					f160 = 0.0f;
					f184 = vf8 * vc4;
					f180 = 0.0f;
					f1ac = (vf4 * vc4 +
						((v100 * vbc + (0.0f - v118 * vbc)) - f18c)) - f16c;
					f1a8 = (vf0 * vc4 +
						((vfc * vbc + (0.0f - v114 * vbc)) - f188)) - f168;
					f1a4 = (vec * vc4 +
						((vf8 * vbc + (0.0f - v110 * vbc)) - f184)) - f164;
					f1a0 = 0.0f;
				}
				float* const pfVar7 = (float*)((char*)node->m_Parameters + 0xB4);
				pfVar7[0] = f17c + f1ac;
				*(float*)((char*)node->m_Parameters + 0xB8) = f178 + f1a8;
				*(float*)((char*)node->m_Parameters + 0xBC) = f174 + f1a4;
				f19c = pfVar7[0];
				f198 = *(float*)((char*)node->m_Parameters + 0xB8);
				f194 = *(float*)((char*)node->m_Parameters + 0xBC);
				if (*(float*)((char*)node->m_Parameters + 0xBC) *
				    *(float*)((char*)node->m_Parameters + 0xBC) +
				    *(float*)((char*)node->m_Parameters + 0xB8) *
				    *(float*)((char*)node->m_Parameters + 0xB8) + pfVar7[0] * pfVar7[0] == 0.0f)
				{
					f1bc = f19c;
					f1b8 = f198;
					f1b4 = f194;
					f19c = vf4 * vc4;
					f198 = vf0 * vc4;
					f194 = vec * vc4;
				}
				else
				{
					f1b4 = 1.0f / sqrtf(f19c * f19c + f198 * f198 + f194 * f194);
					f1bc = f19c * f1b4;
					f1b8 = f198 * f1b4;
					f1b4 = f194 * f1b4;
				}
				f190 = 0.0f;
				f1b0 = 0.0f;
				f15c = f1bc;
				f158 = f1b8;
				f154 = f1b4;
				node->_86B4B0(0x25);
				pfVar7[0] = f15c;
				*(float*)((char*)node->m_Parameters + 0xB8) = f158;
				*(float*)((char*)node->m_Parameters + 0xBC) = f154;
				{
					uint32_t pollVec[4] = {0, 0, 0, 0};
					PollWord_869E80(bufNode, 10, pollVec[0]);
					v54 = f32(pollVec[0]);
					v50 = f32(pollVec[1]);
					v4c = f32(pollVec[2]);
				}
				f1ac = vd4;
				vb8 = v54 + vd4;
				f1a8 = vd0;
				vb4 = v50 + vd0;
				f1a4 = vcc;
				vb0 = v4c + vcc;
				f1a0 = 0.0f;
				f1bc = pfVar7[0];
				f1b8 = *(float*)((char*)node->m_Parameters + 0xB8);
				f1b4 = *(float*)((char*)node->m_Parameters + 0xBC);
				f1b0 = 0.0f;
				{
					float fv8[4] = {0, 0, 0, 0};
					if (tBuiltin)
						tBuiltin->GetUpVector(*(Vector4f*)fv8);
					float fv16 = f1b4 * fv8[1] - f1b8 * fv8[2];
					f1b4 = f1b8 * fv8[0] - fv8[1] * f1bc;
					if (fv16 * fv16 + f1b4 * f1b4 + 0.0f == 0.0f)
					{
						f1b8 = 0.0f;
						f1bc = fv16;
					}
					else
					{
						const float fv2 = 1.0f / sqrtf(f1b4 * f1b4 + fv16 * fv16 + 0.0f);
						f1bc = fv16 * fv2;
						f1b8 = fv2 * 0.0f;
						f1b4 = f1b4 * fv2;
					}
				}
				f15c = f1bc;
				f158 = f1b8;
				f154 = f1b4;
				f9c = f1bc;
				f98 = f1b8;
				f94 = f1b4;
				f19c = pfVar7[0];
				f1ac = pfVar7[0];
				f198 = *(float*)((char*)node->m_Parameters + 0xB8);
				f194 = *(float*)((char*)node->m_Parameters + 0xBC);
				f1a8 = *(float*)((char*)node->m_Parameters + 0xB8);
				f1a4 = *(float*)((char*)node->m_Parameters + 0xBC);
				f190 = 0.0f;
				f1b0 = 0.0f;
				f18c = f1b4 * f1a8 - f1b8 * f1a4;
				f1a0 = 0.0f;
				f184 = f1b8 * f1ac - f1a8 * f1bc;
				f188 = f1a4 * f1bc - f1b4 * f1ac;
				f180 = 0.0f;
				//  @7CE78B: 4x4 matrix at local_48..local_c:
				//  row0 {local_1cc,1c8,1c4,1c0}, row1
				//  {local_18c,188,184,180}, row2
				//  {local_19c,198,194,190}, row3 {0,0,0,1}.
				float m48[16] = {0};
				m48[0] = f1bc; m48[1] = f1b8; m48[2] = f1b4;
				m48[4] = f18c; m48[5] = f188; m48[6] = f184; m48[7] = f180;
				m48[8] = f19c; m48[9] = f198; m48[10] = f194; m48[11] = f190;
				m48[15] = 1.0f;
				//  @7CE842: out quaternion is &local_1bc (ecx), matrix is
				//  the pushed &local_48.
				float qout[4] = {0, 0, 0, 0};
				Helper_46BB10(m48, qout);
				//  @7CE847..@7CE89a: the out words are copied into
				//  local_ac/a8/a4/a0 while the position
				//  local_b8/b4/b0 is staged at local_15c/158/154.
				vac = qout[0];
				va8 = qout[1];
				va4 = qout[2];
				va0 = qout[3];
				f15c = vb8;
				f158 = vb4;
				f154 = vb0;
				{
					//  @7CE89a: FastSetPos(&local_15c); native reads the
					//  words as float bit patterns (0x4CEEB0 uses movss).
					float posF[3] = {f15c, f158, f154};
					int posArgs[4] = {*(int*)&posF[0], *(int*)&posF[1],
						*(int*)&posF[2], 0};
					bufNode->FastSetPos(posArgs);
				}
				if (gate())
					goto done;
				//  @7CE8C5: FastSetOrient(&local_1bc) with
				//  local_1bc/1b8/1b4/1b0 = ac/a8/a4/a0.
				{
					Orientation orient;
					orient.w = vac;
					orient.x = va8;
					orient.y = va4;
					orient.z = va0;
					bufNode->FastSetOrient(orient);
				}
				if (gate())
					goto done;
				bufNode->TriggerScript(0x41, 0x41, nullptr);
				if (gate())
					goto done;
				{
					//  @7CE922: {0,0,half} at local_15c/158/154; MoveLocal
					//  only reads xyz (local_150/w is left untouched).
					const float half = f32(ParamWord(propNode, 0x1C)) * 0.5f;
					Vector4f moveArgs(0.0f, 0.0f, half, 0.0f);
					bufNode->MoveLocal(moveArgs);
				}
				if (gate())
					goto done;
				PollWord_869E80(bufNode, 0, (uint32_t&)i74);
				if (i74 == 1)
				{
					f17c = *(float*)((char*)node->m_Parameters + 0xA4);
					f178 = *(float*)((char*)node->m_Parameters + 0xA8);
					f174 = *(float*)((char*)node->m_Parameters + 0xAC);
					f170 = *(float*)((char*)node->m_Parameters + 0xB0);
					{
						float fv7[4] = {0, 0, 0, 0};
						if (tBuiltin)
							tBuiltin->GetInVector(*(Vector4f*)fv7);
						f18c = fv7[0];
						f188 = fv7[1];
						f184 = fv7[2];
						f180 = fv7[3];
					}
					{
						const float fv16 = 1.0f / sqrtf(f178 * f178 + f174 * f174 +
							f170 * f170 + f17c * f17c);
						const float fv14 = 0.0f - f17c * fv16;
						const float fv15 = 0.0f - f178 * fv16;
						const float fv2 = f170 * fv16;
						const float fv16b = 0.0f - f174 * fv16;
						f16c = fv2 * f18c + fv14 * 0.0f + (f184 * fv15 - fv16b * f188);
						f168 = f188 * fv2 + fv15 * 0.0f + (fv16b * f18c - f184 * fv14);
						f164 = f184 * fv2 + fv16b * 0.0f + (f188 * fv14 - fv15 * f18c);
						f160 = fv2 * 0.0f - (f18c * fv14 + f184 * fv16b + f188 * fv15);
						f1ac = f160 * f17c;
						f1a8 = f160 * f178;
						f1a4 = f160 * f174;
						f150 = f178 * f16c;
						f1a0 = f170;
						f1bc = f1ac + f170 * f16c + (f168 * f174 - f164 * f178);
						f1b8 = f1a8 + f168 * f170 + (f164 * f17c - f174 * f16c);
						f1b0 = f160 * f170 - (f16c * f17c + f164 * f174 + f168 * f178);
						f1b4 = f1a4 + f164 * f170 + (f150 - f168 * f17c);
						f19c = f1bc;
						f198 = f1b8;
						f194 = f1b4;
						f190 = f1b0;
						f90 = f1bc;
						f8c = f1b8;
						f88 = f1b4;
					}
					{
						//  @7CEE60 GetOrient(&local_70) (returns eax =
						//  &local_70), then @7CEE6D 0x48F2C0 copies
						//  local_70..6c into local_140..134
						//  (ecx = dst, pushed src).
						Orientation orient;
						if (PlausibleNode(bufNode))
							bufNode->GetOrient(orient);
						float src[4] = {orient.w, orient.x, orient.y, orient.z};
						float dst[4] = {0.0f, 0.0f, 0.0f, 0.0f};
						CopyVec16_48F2C0(dst, src);
						f140 = dst[0];
						f13c = dst[1];
						f138 = dst[2];
						f134 = dst[3];
					}
					f178 = f13c;
					f17c = f140;
					f174 = f138;
					f170 = f134;
					{
						float fv7[4] = {0, 0, 0, 0};
						if (tBuiltin)
							tBuiltin->GetInVector(*(Vector4f*)fv7);
						f18c = fv7[0];
						f188 = fv7[1];
						f184 = fv7[2];
						f180 = fv7[3];
					}
					{
						const float fv16 = 1.0f / sqrtf(f17c * f17c + f178 * f178 +
							f174 * f174 + f170 * f170);
						const float fv2 = f170 * fv16;
						const float fv14 = 0.0f - f17c * fv16;
						const float fv15 = 0.0f - f178 * fv16;
						const float fv16b = 0.0f - f174 * fv16;
						f16c = fv2 * f18c + fv14 * 0.0f + (f184 * fv15 - fv16b * f188);
						f168 = f188 * fv2 + fv15 * 0.0f + (fv16b * f18c - f184 * fv14);
						f164 = f184 * fv2 + fv16b * 0.0f + (f188 * fv14 - fv15 * f18c);
						f160 = fv2 * 0.0f - (f184 * fv16b + f188 * fv15 + f18c * fv14);
						f1ac = f160 * f17c;
						f1a8 = f160 * f178;
						f1a4 = f160 * f174;
						f150 = f178 * f16c;
						f1bc = f1ac + f170 * f16c + (f168 * f174 - f164 * f178);
						f1b8 = f1a8 + f168 * f170 + (f164 * f17c - f174 * f16c);
						f1b0 = f160 * f170 - (f164 * f174 + f168 * f178 + f16c * f17c);
						f1b4 = f1a4 + f164 * f170 + (f150 - f168 * f17c);
						f1a0 = f170;
						f19c = f1bc;
						f198 = f1b8;
						f194 = f1b4;
						f190 = f1b0;
					}
					//  @7CF31F: 0x484ED0(dst = &local_84, src = &local_1bc)
					//  copies the new orientation xyz into local_84/80/7c.
					{
						const float src3[3] = {f1bc, f1b8, f1b4};
						float dst3[3] = {0.0f, 0.0f, 0.0f};
						CopyVec3_484ED0(dst3, src3);
						f84 = dst3[0];
						f80 = dst3[1];
						f7c = dst3[2];
					}
					prop626 = (uint32_t)(uintptr_t)GetPropWord_86A6A0(bufNode, 0xF5);
					f150 = f32(ParamWord(propNode, 0x10));
					v68 = f8c;
					v6c = f90;
					v5c = f80;
					v64 = f88;
					v60 = f84;
					v58 = f7c;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					{
						//  @7CF3B4 Helper_62B3A0(thread, &local_70):
						//  local_70 = {out, v1.xyz = {6c,68,64},
						//  v2.xyz = {60,5c,58}}.
						float b3a0[7] = {0.0f, v6c, v68, v64, v60, v5c, v58};
						Helper_62B3A0(thread, b3a0);
						f14c = b3a0[0];
					}
					if (PlausibleNode((Node*)(uintptr_t)prop626))
						((Node*)(uintptr_t)prop626)->TriggerGlobalScript(0x1DD, &f150);
					if (gate())
						goto done;
				}
				if (params[0x60 / sizeof(uint32_t)] != 0)
				{
					f150 = (float)(uint32_t)buf[1];
					ScriptThread::CurrentScriptNode = savedCurrent;
					Helper_7C9FC0(thread, (int*)&f150);
					if (gate())
						goto done;
					f150 = (float)(uint32_t)buf[1];
					ScriptThread::CurrentScriptNode = savedCurrent;
					Helper_7CA1F0(thread, (int*)&f150);
					if (gate())
						goto done;
				}
				if (flag128 != 0)
				{
					f150 = f32(ParamWord(propNode, 0x0C));
					propNode->_86B4B0(2);
					if (propNode->m_Parameters)
						*(float*)&propNode->m_Parameters[3] = f150 - 1.0f;
				}
				*buf = flag128;
			}
		done:
			;
		};
		body();
		cleanup();
	}

	//  Purpose: section selection helper @0x7CF980 (cdecl
	//  (thread, buf); buf[1] is the entity, buf[2] gates the first
	//  scan, buf[0] is written; called by Helper_7D0440/@7D0FE0;
	//  verified with REA + objdump): reads property 0x626 of buf[1]
	//  (journal 8) into params+0x2C. When that node's params[6] == 1
	//  and Cache params+0x274->params[1] minus poll 9 of buf[1] is
	//  under 500 it writes 1. Otherwise it takes the section index
	//  node from params+0x28/0x2C; unless buf[2] is set it scans the
	//  property-8 section list for a section whose params[6] == 2
	//  (bailing with 1 when none matches), then scans the property-7
	//  entity list for an entity (other than the index node) whose
	//  poll 10 equals the index node's poll 10. With no such entity
	//  it writes 1; otherwise it rescans the matched entity's
	//  property-8 sections, tracking one whose params[6] == 2 or one
	//  whose queue entities all have poll 2 <= 0.3 (leaving early
	//  when OneOverLength < 0.3). Finally, when OneOverLength < 0.3,
	//  the tracked section exists with a cleared flag and params+0x50
	//  is 0, it rejects the result if the matched entity's first
	//  property-8 section has Status set. buf[0] = result.
	static void Helper_7CF980(ScriptThread*, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!buf || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const sectionType = (DataType*)GlobalScriptsArray[152];
		DataType* const entityListType = (DataType*)GlobalScriptsArray[65];
		DataType* const sectionListType = (DataType*)GlobalScriptsArray[159];

		int clone = 0;
		int candidate = 0;
		int chosen = 0;
		if (sectionType)
		{
			sectionType->ReturnNew(&clone);
			sectionType->ReturnNew(&candidate);
			sectionType->ReturnNew(&chosen);
		}

		uint32_t prop626 = GetPropWord_86A6A0(
			(Node*)(uintptr_t)(uint32_t)buf[1], 0x626);
		node->_86B4B0(8);
		params[0x2C / sizeof(uint32_t)] = prop626;

		const int mode18 = (int)ParamWord((Node*)(uintptr_t)prop626, 0x18);
		const uint32_t cacheNode = ParamWord(CacheScriptNode, 0x274);
		const int cacheWord4 = (int)ParamWord((Node*)(uintptr_t)cacheNode, 4);
		uint32_t poll9 = 0;
		PollWord_869E80((Node*)(uintptr_t)(uint32_t)buf[1], 9, poll9);
		if (mode18 == 1 && cacheWord4 - (int)poll9 < 500)
		{
			buf[0] = 1;
		}
		else
		{
			uint32_t indexNode = ParamWord((Node*)(uintptr_t)prop626, 0x28);
			const uint32_t node2C = ParamWord((Node*)(uintptr_t)prop626, 0x2C);
			int target = (int)node2C;
			if (buf[2] == 0)
			{
				bool found = false;
				indexNode = node2C;
				if (sectionType)
				{
					sectionType->Delete((char*)&clone);
					sectionType->ReturnNew(&clone);
				}
				uint32_t list8 = 0;
				PollWord_869E80((Node*)(uintptr_t)indexNode, 8, list8);
				node->_86B4B0(8);
				for (int i = 0; i < RawListCount(list8, sectionListType); ++i)
				{
					if (sectionType)
						sectionType->Delete((char*)&clone);
					uint32_t* const elem = RawListElemPtr(list8, i, sectionListType);
					if (sectionType && elem)
						sectionType->Clone((const int*)elem, &clone);
					if (clone && *(int*)(uintptr_t)(clone + 0x18) == 2)
					{
						target = *(int*)(uintptr_t)(clone + 8);
						found = true;
						break;
					}
					list8 = 0;
					PollWord_869E80((Node*)(uintptr_t)indexNode, 8, list8);
					node->_86B4B0(8);
				}
				if (!found)
				{
					buf[0] = 1;
					goto cleanup;
				}
			}

			{
				uint32_t matched = 0;
				uint32_t list7 = 0;
				PollWord_869E80((Node*)(uintptr_t)indexNode, 7, list7);
				node->_86B4B0(7);
				for (int i = 0; i < RawListCount(list7, entityListType); ++i)
				{
					const uint32_t elem = RawListElemWord(list7, i, entityListType);
					if (elem != indexNode)
					{
						uint32_t pollA = 0;
						uint32_t pollB = 0;
						PollWord_869E80((Node*)(uintptr_t)elem, 10, pollA);
						PollWord_869E80((Node*)(uintptr_t)indexNode, 10, pollB);
						if (pollA == pollB)
							matched = elem;
					}
					list7 = 0;
					PollWord_869E80((Node*)(uintptr_t)indexNode, 7, list7);
					node->_86B4B0(7);
				}
				(void)target;
				if (matched == 0)
				{
					buf[0] = 1;
				}
				else
				{
					int result = 1;
					bool hasChosen = false;
					if (sectionType)
					{
						sectionType->Delete((char*)&candidate);
						sectionType->ReturnNew(&candidate);
					}
					uint32_t list8b = 0;
					PollWord_869E80((Node*)(uintptr_t)matched, 8, list8b);
					node->_86B4B0(8);
					for (int i = 0; i < RawListCount(list8b, sectionListType); ++i)
					{
						if (sectionType)
							sectionType->Delete((char*)&candidate);
						uint32_t* const elem = RawListElemPtr(list8b, i, sectionListType);
						if (sectionType && elem)
							sectionType->Clone((const int*)elem, &candidate);
						if (candidate && *(int*)(uintptr_t)(candidate + 0x18) == 2)
						{
							int local50 = candidate;
							if (sectionType)
								sectionType->Clone(&local50, &local50);
							if (sectionType)
								sectionType->Delete((char*)&chosen);
							chosen = local50;
							hasChosen = true;
						}
						else if (*(int*)(uintptr_t)(candidate + 0x10) != 0)
						{
							const uint32_t oneOverLengthWord =
								ParamWord((Node*)(uintptr_t)prop626, 0x0C);
							const float oneOverLength = *(float*)&oneOverLengthWord;
							if (oneOverLength < 0.3f)
							{
								result = 0;
								break;
							}
							uint32_t queue = *(uint32_t*)(uintptr_t)(candidate + 0x1C);
							for (int k = 0; k < RawListCount(queue, entityListType); ++k)
							{
								const uint32_t qelem = RawListElemWord(
									queue, k, entityListType);
								const uint32_t qprop = GetPropWord_86A6A0(
									(Node*)(uintptr_t)qelem, 0x626);
								uint32_t poll2 = 0;
								PollWord_869E80((Node*)(uintptr_t)qprop, 2, poll2);
								if (0.3f < *(float*)&poll2)
								{
									result = 0;
									break;
								}
								queue = *(uint32_t*)(uintptr_t)(candidate + 0x1C);
							}
						}
						list8b = 0;
						PollWord_869E80((Node*)(uintptr_t)matched, 8, list8b);
						node->_86B4B0(8);
					}

					const uint32_t oneOverLengthWord2 =
						ParamWord((Node*)(uintptr_t)prop626, 0x0C);
					const float oneOverLength = *(float*)&oneOverLengthWord2;
					if (oneOverLength < 0.3f && result != 0 &&
					    params[0x50 / sizeof(uint32_t)] == 0)
					{
						if (!hasChosen || *(int*)(uintptr_t)(chosen + 0x10) == 0)
						{
							uint32_t list7b = 0;
							PollWord_869E80((Node*)(uintptr_t)matched, 7, list7b);
							node->_86B4B0(7);
							if (RawListCount(list7b, entityListType) > 0)
							{
								uint32_t list7c = 0;
								PollWord_869E80((Node*)(uintptr_t)matched, 7, list7c);
								node->_86B4B0(7);
								const uint32_t firstEntity =
									RawListElemWord(list7c, 0, entityListType);
								uint32_t list8c = 0;
								PollWord_869E80((Node*)(uintptr_t)firstEntity, 8, list8c);
								node->_86B4B0(8);
								uint32_t* const firstSection =
									RawListElemPtr(list8c, 0, sectionListType);
								if (firstSection &&
								    firstSection[0x10 / sizeof(uint32_t)] != 0)
									result = 0;
							}
						}
					}
					buf[0] = result;
				}
			}
		}
cleanup:
		if (sectionType)
		{
			sectionType->Delete((char*)&clone);
			sectionType->Delete((char*)&candidate);
			sectionType->Delete((char*)&chosen);
		}
	}

	//  Purpose: section-list rebuild helper @0x7CFFB0 (cdecl
	//  (thread, unused); called by State_7D03E0; verified with
	//  REA + objdump): walks this node's params+0x0C entity list,
	//  classifying each element by poll 0/1/5 and either disabling
	//  it under Common (Helper_62E140) or push_backing it onto a
	//  temp Global65 list (with a nested property-5 chain). The
	//  temp list is then walked again: each element triggers global
	//  script 0x2AB, sends -10 to Cache+0x254->params+0x40 after a
	//  poll 3, is disabled under Common, has AddProp(0xB, 0) applied
	//  to its property-0x626 node and is push_backed onto
	//  params+0x10. Finally params+0x0C is cleared and the saved
	//  node is disabled under Common. Every saved-callstack-ref gate
	//  bails to the cleanup that deletes the temp list.
	static void Helper_7CFFB0(ScriptThread* thread, int*)
	{
		Node* const savedNode = ScriptThread::CurrentScriptNode;
		if (!thread || !savedNode || !savedNode->m_Parameters)
			return;
		uint32_t* const params = savedNode->m_Parameters;
		DataType* const entityListType = (DataType*)GlobalScriptsArray[65];

		int workList[4] = {0, 0, 0, 0};
		if (entityListType)
			entityListType->ReturnNew(&workList[0]);
		savedNode->_86B4B0(0);
		workList[2] = -1;
		for (;;)
		{
			workList[2] += 1;
			if (workList[2] >= RawListCount(params[0x0C / sizeof(uint32_t)], entityListType))
				break;
			const uint32_t elem = RawListElemWord(params[0x0C / sizeof(uint32_t)],
			                                      workList[2], entityListType);
			uint32_t poll0 = 0;
			PollWord_869E80((Node*)(uintptr_t)elem, 0, poll0);
			if (poll0 == 1)
			{
				uint32_t poll5 = 0;
				PollWord_869E80((Node*)(uintptr_t)elem, 5, poll5);
				if (poll5 == 0)
				{
					int target = (int)elem;
					workList[1] = 0;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &target);
					if (thread->HasCallStackRef())
						goto CLEANUP;
				}
				else
				{
					uint32_t p5a = 0;
					PollWord_869E80((Node*)(uintptr_t)elem, 5, p5a);
					uint32_t p5b = 0;
					PollWord_869E80((Node*)(uintptr_t)p5a, 5, p5b);
					if (p5b != 0)
					{
						uint32_t p5c = 0;
						PollWord_869E80((Node*)(uintptr_t)p5a, 5, p5c);
						uint32_t p5d = 0;
						PollWord_869E80((Node*)(uintptr_t)p5c, 5, p5d);
						int pairValue = (int)p5d;
						int pairList = workList[0];
						int* pair[2] = {&pairValue, &pairList};
						entityListType->PerformOperation(9, pair);
					}
					else
					{
						uint32_t polled = 0;
						workList[1] = 0;
						PollWord_869E80((Node*)(uintptr_t)elem, 5, polled);
						int target = (int)polled;
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E140(thread, &target);
						if (thread->HasCallStackRef())
							goto CLEANUP;
					}
				}
			}
			else
			{
				uint32_t poll1 = 0;
				PollWord_869E80((Node*)(uintptr_t)elem, 1, poll1);
				if (poll1 == 2)
				{
					uint32_t poll5 = 0;
					PollWord_869E80((Node*)(uintptr_t)elem, 5, poll5);
					if (poll5 == 0)
					{
						int target = (int)elem;
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E140(thread, &target);
						if (thread->HasCallStackRef())
							goto CLEANUP;
						workList[1] = 0;
					}
					else
					{
						uint32_t p5 = 0;
						PollWord_869E80((Node*)(uintptr_t)elem, 5, p5);
						int pairValue = (int)p5;
						int pairList = workList[0];
						int* pair[2] = {&pairValue, &pairList};
						entityListType->PerformOperation(9, pair);
					}
				}
				else
				{
					uint32_t poll1b = 0;
					PollWord_869E80((Node*)(uintptr_t)elem, 1, poll1b);
					if (poll1b != 8)
					{
						int target = (int)elem;
						workList[1] = 0;
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E140(thread, &target);
						if (thread->HasCallStackRef())
							goto CLEANUP;
					}
					else
					{
						int pairValue = (int)elem;
						int pairList = workList[0];
						int* pair[2] = {&pairValue, &pairList};
						entityListType->PerformOperation(9, pair);
					}
				}
			}
			savedNode->_86B4B0(0);
		}

		workList[3] = 0;
		while (workList[3] < RawListCount((uint32_t)workList[0], entityListType))
		{
			const uint32_t elem = RawListElemWord((uint32_t)workList[0],
			                                      workList[3], entityListType);
			Node* const elemNode = (Node*)(uintptr_t)elem;
			if (PlausibleNode(elemNode))
				elemNode->TriggerGlobalScript(0x2ab, nullptr);
			if (thread->HasCallStackRef())
				goto CLEANUP;

			const uint32_t chainNode = ParamWord(CacheScriptNode, 0x254);
			const uint32_t targetNode = ParamWord((Node*)(uintptr_t)chainNode, 0x40);
			uint32_t poll3 = 0;
			PollWord_869E80((Node*)(uintptr_t)targetNode, 3, poll3);
			int sendBuf[2] = {(int)poll3, 0};
			SendScript_869E60((Node*)(uintptr_t)targetNode, -10, sendBuf);
			if (thread->HasCallStackRef())
				goto CLEANUP;

			int target = (int)elem;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (thread->HasCallStackRef())
				goto CLEANUP;

			const uint32_t prop626 = GetPropWord_86A6A0(elemNode, 0x626);
			Node* const propNode = (Node*)(uintptr_t)prop626;
			if (PlausibleNode(propNode))
			{
				int zero = 0;
				propNode->AddScriptProperty(0xB, (uint32_t*)&zero);
			}
			savedNode->_86B4B0(1);
			int pairValue = (int)elem;
			int pairList = (int)ParamWord(savedNode, 0x10);
			int* pair[2] = {&pairValue, &pairList};
			entityListType->PerformOperation(9, pair);
			workList[3] += 1;
		}

		savedNode->_86B4B0(0);
		{
			int listWord = (int)ParamWord(savedNode, 0x0C);
			int* pp[1] = {&listWord};
			entityListType->PerformOperation(3, pp);
		}
		{
			int target = (int)(uintptr_t)savedNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
		}

	CLEANUP:
		if (entityListType)
			entityListType->Delete((char*)&workList[0]);
	}

	//  Purpose: section candidate selector @0x7D0440 (cdecl
	//  (thread, buf); buf[1] is the entity; verified with
	//  REA + objdump): walks the section list of buf[1]'s
	//  property-0x626 node and buckets each index into five
	//  list(integer) locals by Status of the cloned section and
	//  of its first queue element (plus the poll-0/poll-2
	//  difference): 0/0, 0/1, 1, 3 and "not type 2". One bucket is
	//  chosen (A..D priority) and a random element picked; when
	//  that section is type 2 and the last bucket is non-empty,
	//  Helper_7CF980 decides whether to re-pick from it. The chosen
	//  index is written to buf[0] and, when valid, journal 8/2
	//  update params+0x2C->params[3] with OneOverLength * the
	//  initial distance product.
	static void Helper_7D0440(ScriptThread* thread, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !buf || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const sectionType = (DataType*)GlobalScriptsArray[152];
		DataType* const entityListType = (DataType*)GlobalScriptsArray[65];
		DataType* const sectionListType = (DataType*)GlobalScriptsArray[159];
		DataType* const intListType = (DataType*)GlobalScriptsArray[216];
		Node* const savedCurrent = node;
		int lists[5] = {0, 0, 0, 0, 0};
		auto pushIndex = [&](int listIndex, int value) {
			if (!intListType)
				return;
			int v = value;
			int l = lists[listIndex];
			int* pp[2] = {&v, &l};
			intListType->PerformOperation(9, pp);
			lists[listIndex] = l;
		};
		int sectionA = 0;
		int sectionB = 0;
		for (int i = 0; i < 5; ++i)
			if (intListType)
				intListType->ReturnNew(&lists[i]);
		if (sectionType)
		{
			sectionType->ReturnNew(&sectionA);
			sectionType->ReturnNew(&sectionB);
		}

		uint32_t prop626 = GetPropWord_86A6A0(
			(Node*)(uintptr_t)(uint32_t)buf[1], 0x626);
		node->_86B4B0(8);
		params[0x2C / sizeof(uint32_t)] = prop626;
		const uint32_t sectionNode = ParamWord((Node*)(uintptr_t)prop626, 0x28);
		const uint32_t sectionList = ParamWord((Node*)(uintptr_t)sectionNode, 0x24);
		if (PlausibleNode((Node*)(uintptr_t)sectionNode))
			((Node*)(uintptr_t)sectionNode)->_86B4B0(8);
		const uint32_t firstIndex = ParamWord(
			(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 4);
		uint32_t* const firstSection = RawListElemPtr(sectionList, (int)firstIndex,
		                                              sectionListType);
		const uint32_t propField = ParamWord(
			(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 3);
		const float initialDistance = firstSection
			? *(float*)firstSection * *(float*)&propField : 0.0f;

		int loopIndex = 0;
		for (;;)
		{
			const uint32_t loopNode = ParamWord(
				(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x2C);
			const uint32_t loopList = ParamWord((Node*)(uintptr_t)loopNode, 0x24);
			if (PlausibleNode((Node*)(uintptr_t)loopNode))
				((Node*)(uintptr_t)loopNode)->_86B4B0(8);
			if (loopIndex > RawListCount(loopList, sectionListType) - 1)
				break;

			uint32_t* const elem = RawListElemPtr(loopList, loopIndex, sectionListType);
			int sectionClone = elem ? (int)*elem : 0;
			if (sectionType && sectionClone)
			{
				sectionType->Clone(&sectionClone, &sectionClone);
				sectionType->Delete((char*)&sectionA);
				sectionA = sectionClone;
			}
			Node* const sectionATo = (Node*)(uintptr_t)ParamWord(
				(Node*)(uintptr_t)sectionA, 8);
			uint32_t poll1 = 0;
			PollWord_869E80(sectionATo, 1, poll1);
			if (poll1 != 3)
			{
				uint32_t poll8 = 0;
				PollWord_869E80(sectionATo, 8, poll8);
				if (sectionATo)
					sectionATo->_86B4B0(8);
				if (RawListCount(poll8, entityListType) > 0)
				{
					uint32_t poll8b = 0;
					PollWord_869E80(sectionATo, 8, poll8b);
					if (sectionATo)
						sectionATo->_86B4B0(8);
					const uint32_t firstWord = RawListElemWord(poll8b, 0, entityListType);
					int firstClone = (int)firstWord;
					if (sectionType && firstClone)
					{
						sectionType->Clone(&firstClone, &firstClone);
						sectionType->Delete((char*)&sectionB);
						sectionB = firstClone;
					}
					int diff = 1;
					Node* const sectionBTo = (Node*)(uintptr_t)ParamWord(
						(Node*)(uintptr_t)sectionB, 8);
					Node* const targetNode = sectionBTo ? sectionBTo->m_Parent : nullptr;
					const uint32_t cache188 = ParamWord(CacheScriptNode, 0x188);
					int hasArgs[2] = {0, (int)cache188};
					if (PlausibleNode(targetNode))
						targetNode->HasPropertyId(hasArgs);
					if (hasArgs[0] != 0)
					{
						uint32_t poll0 = 0, poll2 = 0;
						PollWord_869E80(targetNode, 0, poll0);
						PollWord_869E80(targetNode, 2, poll2);
						diff = (int)poll0 - (int)poll2;
					}
					const uint32_t statusA = (uint32_t)ParamWord((Node*)(uintptr_t)sectionA, 0x10);
					const uint32_t statusB = (uint32_t)ParamWord((Node*)(uintptr_t)sectionB, 0x10);
					if (statusA == 0 && statusB == 0 && diff > 0)
						pushIndex(0, loopIndex);
					if (statusA == 0 && statusB == 1 && diff > 0)
						pushIndex(1, loopIndex);
					if (statusA == 1 && diff > 0)
						pushIndex(2, loopIndex);
					if (statusA == 3 && diff > 0)
						pushIndex(3, loopIndex);
					if (ParamWord((Node*)(uintptr_t)sectionA, 0x18) != 2)
						pushIndex(4, loopIndex);
				}
			}
			loopIndex += 1;
		}

		int chosen = -1;
		{
			const uint32_t listNode = ParamWord(
				(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x2C);
			const uint32_t listWord = ParamWord((Node*)(uintptr_t)listNode, 0x24);
			if (RawListCount(listWord, sectionListType) >= 1)
			{
				int randBuf[2] = {0, 0};
				randBuf[1] = RawListCount(listWord, sectionListType);
				if (tBuiltin)
					tBuiltin->Rand_integer(randBuf);
				chosen = randBuf[0];
				int selectedList = -1;
				for (int i = 0; i < 4; ++i)
				{
					if (RawListCount((uint32_t)lists[i], intListType) > 0)
					{
						selectedList = i;
						break;
					}
				}
				if (selectedList >= 0)
				{
					randBuf[1] = RawListCount((uint32_t)lists[selectedList], intListType);
					if (tBuiltin)
						tBuiltin->Rand_integer(randBuf);
					chosen = (int)RawListElemWord((uint32_t)lists[selectedList],
					                              randBuf[0], intListType);
				}
				//  type-2 section: let Helper_7CF980 re-pick from list E
				const uint32_t checkNode = ParamWord(
					(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x2C);
				const uint32_t checkList = ParamWord((Node*)(uintptr_t)checkNode, 0x24);
				const uint32_t checked = RawListElemWord(checkList, chosen, sectionListType);
				if (ParamWord((Node*)(uintptr_t)checked, 0x18) == 2 &&
				    RawListCount((uint32_t)lists[4], intListType) > 0)
				{
					int selBuf[2] = {0, buf[1]};
					ScriptThread::CurrentScriptNode = savedCurrent;
					Helper_7CF980(thread, selBuf);
					if (selBuf[0] == 0)
					{
						randBuf[1] = RawListCount((uint32_t)lists[4], intListType);
						if (tBuiltin)
							tBuiltin->Rand_integer(randBuf);
						chosen = (int)RawListElemWord((uint32_t)lists[4],
						                              randBuf[0], intListType);
					}
				}
			}
		}

		if (chosen >= 0)
		{
			const uint32_t propNode = params[0x2C / sizeof(uint32_t)];
			const uint32_t listNode = ParamWord((Node*)(uintptr_t)propNode, 0x2C);
			if (PlausibleNode((Node*)(uintptr_t)listNode))
				((Node*)(uintptr_t)listNode)->_86B4B0(8);
			const uint32_t listWord = ParamWord((Node*)(uintptr_t)listNode, 0x24);
			const uint32_t sectionElem = RawListElemWord(listWord, chosen, sectionListType);
			const uint32_t oneOverLength = ParamWord((Node*)(uintptr_t)sectionElem, 0x0C);
			const float value = *(float*)&oneOverLength * initialDistance;
			if (PlausibleNode((Node*)(uintptr_t)propNode))
				((Node*)(uintptr_t)propNode)->_86B4B0(2);
			Node* const propNode2 = (Node*)(uintptr_t)propNode;
			if (propNode2 && propNode2->m_Parameters)
				*(float*)&propNode2->m_Parameters[3] = value;
		}
		buf[0] = chosen;

		for (int i = 0; i < 5; ++i)
			if (intListType)
				intListType->Delete((char*)&lists[i]);
		if (sectionType)
		{
			sectionType->Delete((char*)&sectionA);
			sectionType->Delete((char*)&sectionB);
		}
	}

	//  Purpose: section rebuild helper @0x7D0FE0 (cdecl
	//  (thread, buf); buf[0] entity, buf[1] index, buf[2] flag;
	//  verified with REA + objdump): reads property 0x626 of
	//  buf[0] (journal 8) into params+0x2C and stores buf[1] into
	//  its params[1]. It clones the addressed s_traffic_section,
	//  records its +4/+8 words into params+0x84 and the section
	//  node (journals 0x1E/9/0xA), runs Helper_7CF4C0 when the
	//  +4 word's params[2] is 1 or buf[2] is set (and
	//  Helper_7CA770), then rebuilds the Queue: elements whose
	//  poll-2 values are below the current threshold are re-added,
	//  the queue is replaced by the new Global65 list and relinked
	//  with AddProp 8. Status/EndStatus come from
	//  Helper_7CA3B0/7CA460, the section list entry is replaced
	//  (Global159 op 0xB) and a property-2 counter is bumped when
	//  HasPropertyId(Cache+0x18C) holds.
	static void Helper_7D0FE0(ScriptThread* thread, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !buf || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const sectionType = (DataType*)GlobalScriptsArray[152];
		DataType* const entityListType = (DataType*)GlobalScriptsArray[65];
		DataType* const sectionListType = (DataType*)GlobalScriptsArray[159];
		Node* const savedCurrent = node;

		int section = 0;
		int localList = 0;
		if (sectionType)
			sectionType->ReturnNew(&section);
		if (entityListType)
			entityListType->ReturnNew(&localList);
		auto cleanup = [&]() {
			if (sectionType)
				sectionType->Delete((char*)&section);
			if (entityListType)
				entityListType->Delete((char*)&localList);
		};

		uint32_t prop626 = GetPropWord_86A6A0(
			(Node*)(uintptr_t)(uint32_t)buf[0], 0x626);
		node->_86B4B0(8);
		params[0x2C / sizeof(uint32_t)] = prop626;
		const uint32_t bufIndex = (uint32_t)buf[1];
		if (PlausibleNode((Node*)(uintptr_t)prop626))
			((Node*)(uintptr_t)prop626)->_86B4B0(0);
		{
			Node* const propNode = (Node*)(uintptr_t)prop626;
			if (propNode && propNode->m_Parameters)
				propNode->m_Parameters[1] = bufIndex;
		}
		const uint32_t sectionNode = ParamWord(
			(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x2C);
		const uint32_t listWord = ParamWord((Node*)(uintptr_t)sectionNode, 0x24);
		if (PlausibleNode((Node*)(uintptr_t)sectionNode))
			((Node*)(uintptr_t)sectionNode)->_86B4B0(8);
		const int sectionIndex = (int)ParamWord(
			(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 4);
		uint32_t* const elem = RawListElemPtr(listWord, sectionIndex, sectionListType);
		int sectionClone = elem ? (int)*elem : 0;
		if (sectionType && sectionClone)
		{
			sectionType->Clone(&sectionClone, &sectionClone);
			sectionType->Delete((char*)&section);
			section = sectionClone;
		}

		node->_86B4B0(0x1E);
		const uint32_t sectionWord4 = (uint32_t)ParamWord((Node*)(uintptr_t)section, 4);
		params[0x84 / sizeof(uint32_t)] = sectionWord4;
		if (PlausibleNode((Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)]))
			((Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)])->_86B4B0(9);
		{
			Node* const propNode = (Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)];
			if (propNode && propNode->m_Parameters)
				propNode->m_Parameters[0x28 / sizeof(uint32_t)] = sectionWord4;
		}
		const uint32_t sectionWord8 = (uint32_t)ParamWord((Node*)(uintptr_t)section, 8);
		if (PlausibleNode((Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)]))
			((Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)])->_86B4B0(0xA);
		{
			Node* const propNode = (Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)];
			if (propNode && propNode->m_Parameters)
				propNode->m_Parameters[0x2C / sizeof(uint32_t)] = sectionWord8;
		}

		const uint32_t word84Node = (uint32_t)ParamWord((Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)], 0);
		const uint32_t mode = (uint32_t)ParamWord((Node*)(uintptr_t)word84Node, 8);
		if (mode == 1)
		{
			const uint32_t zero = 0;
			if (PlausibleNode((Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)]))
				((Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)])->_86B4B0(2);
			{
				Node* const propNode = (Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)];
				if (propNode && propNode->m_Parameters)
					propNode->m_Parameters[3] = zero;
			}
			int callBuf[1] = {(int)buf[0]};
			ScriptThread::CurrentScriptNode = savedCurrent;
			Helper_7CF4C0(thread, callBuf);
			if (thread->HasCallStackRef())
			{
				cleanup();
				return;
			}
		}
		if (buf[2] != 0)
		{
			int callBuf[1] = {(int)buf[0]};
			ScriptThread::CurrentScriptNode = savedCurrent;
			Helper_7CF4C0(thread, callBuf);
			if (thread->HasCallStackRef())
			{
				cleanup();
				return;
			}
			int local24 = buf[0];
			int local28 = 0;
			int helperBuf[2] = {local24, local28};
			ScriptThread::CurrentScriptNode = savedCurrent;
			Helper_7CA770(thread, helperBuf);
			if (thread->HasCallStackRef())
			{
				cleanup();
				return;
			}
		}

		{
			const uint32_t oneOverLength = (uint32_t)ParamWord((Node*)(uintptr_t)section, 0x0C);
			const uint32_t field = (uint32_t)ParamWord(
				(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x1C);
			const float value = *(float*)&field * *(float*)&oneOverLength * 1.1f;
			if (PlausibleNode((Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)]))
				((Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)])->_86B4B0(7);
			{
				Node* const propNode = (Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)];
				if (propNode && propNode->m_Parameters)
					*(float*)&propNode->m_Parameters[0x20 / sizeof(uint32_t)] = value;
			}
		}
		{
			const uint32_t zero = 0;
			if (PlausibleNode((Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)]))
				((Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)])->_86B4B0(8);
			Node* const propNode = (Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)];
			if (propNode && propNode->m_Parameters)
				propNode->m_Parameters[0x24 / sizeof(uint32_t)] = zero;
		}

		const int queueCount = RawListCount(ParamWord((Node*)(uintptr_t)section, 0x1C),
		                                    entityListType);
		if (queueCount < 1)
		{
			int pairA = buf[0];
			int pairB = (int)ParamWord((Node*)(uintptr_t)section, 0x1C);
			int* pp[2] = {&pairA, &pairB};
			if (entityListType)
				entityListType->PerformOperation(9, pp);
		}
		else
		{
			float previousPoll = 2.0f;
			for (int i = 0; i <= queueCount - 1; ++i)
			{
				const uint32_t propField = ParamWord(
					(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 3);
				const uint32_t elemWord = RawListElemWord(
					ParamWord((Node*)(uintptr_t)section, 0x1C), i, entityListType);
				uint32_t elemProp = GetPropWord_86A6A0((Node*)(uintptr_t)elemWord, 0x626);
				uint32_t polled2 = 0;
				PollWord_869E80((Node*)(uintptr_t)elemProp, 2, polled2);
				if (*(float*)&propField < previousPoll &&
				    *(float*)&polled2 < *(float*)&propField)
				{
					int pairA = buf[0];
					int pairB = localList;
					int* pp[2] = {&pairA, &pairB};
					if (entityListType)
						entityListType->PerformOperation(9, pp);
				}
				{
					int pairA = (int)elemWord;
					int pairB = localList;
					int* pp[2] = {&pairA, &pairB};
					if (entityListType)
						entityListType->PerformOperation(9, pp);
				}
				elemProp = GetPropWord_86A6A0((Node*)(uintptr_t)elemWord, 0x626);
				uint32_t polled2b = 0;
				PollWord_869E80((Node*)(uintptr_t)elemProp, 2, polled2b);
				previousPoll = *(float*)&polled2b;
			}
			if (queueCount == RawListCount((uint32_t)localList, entityListType))
			{
				int pairA = buf[0];
				int pairB = localList;
				int* pp[2] = {&pairA, &pairB};
				if (entityListType)
					entityListType->PerformOperation(9, pp);
			}
			if (entityListType)
			{
				entityListType->Delete((char*)(uintptr_t)(section + 0x1C));
				*(uint32_t*)(uintptr_t)(section + 0x1C) = (uint32_t)localList;
				entityListType->Clone((const int*)(uintptr_t)(section + 0x1C),
				                      (int*)(uintptr_t)(section + 0x1C));
			}
			for (int i = 0; i <= RawListCount(ParamWord((Node*)(uintptr_t)section, 0x1C),
			                                 entityListType) - 1; ++i)
			{
				if (i == 0)
				{
					const uint32_t first = RawListElemWord(
						ParamWord((Node*)(uintptr_t)section, 0x1C), 0, entityListType);
					const uint32_t polled = GetPropWord_86A6A0(
						(Node*)(uintptr_t)first, 0x626);
					int zero = 0;
					AddProp_869EA0((Node*)(uintptr_t)polled, 8, (uint32_t)zero);
				}
				else
				{
					const uint32_t cur = RawListElemWord(
						ParamWord((Node*)(uintptr_t)section, 0x1C), i, entityListType);
					const uint32_t polled = GetPropWord_86A6A0(
						(Node*)(uintptr_t)cur, 0x626);
					const uint32_t prev = RawListElemWord(
						ParamWord((Node*)(uintptr_t)section, 0x1C), i - 1, entityListType);
					AddProp_869EA0((Node*)(uintptr_t)polled, 8, prev);
				}
			}
		}

		{
			int sectionBuf[2] = {0, section};
			ScriptThread::CurrentScriptNode = savedCurrent;
			Helper_7CA3B0(thread, sectionBuf);
			*(uint32_t*)(uintptr_t)(section + 0x10) = (uint32_t)sectionBuf[0];
			if (!thread->HasCallStackRef())
			{
				int sectionBuf2[2] = {0, section};
				ScriptThread::CurrentScriptNode = savedCurrent;
				Helper_7CA460(thread, sectionBuf2);
				*(uint32_t*)(uintptr_t)(section + 0x14) = (uint32_t)sectionBuf2[0];
				if (!thread->HasCallStackRef())
				{
					const uint32_t tailList = ParamWord(
						(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x24);
					Node* const tailNode = (Node*)(uintptr_t)ParamWord(
						(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x28);
					if (PlausibleNode(tailNode))
						tailNode->_86B4B0(8);
					int tailIndex = (int)ParamWord(
						(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 4);
					int tailSection = section;
					int tailListWord = (int)tailList;
					int* pp[3] = {&tailIndex, &tailSection, &tailListWord};
					if (sectionListType)
						sectionListType->PerformOperation(0xB, pp);

					const uint32_t counterNode = ParamWord(
						(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x2C);
					const uint32_t target = ParamWord((Node*)(uintptr_t)counterNode, 0x40);
					const uint32_t cache18C = ParamWord(CacheScriptNode, 0x18C);
					int hasArgs[2] = {0, (int)cache18C};
					if (PlausibleNode((Node*)(uintptr_t)target))
						((Node*)(uintptr_t)target)->HasPropertyId(hasArgs);
					if (hasArgs[0] != 0)
					{
						const uint32_t counterNode2 = ParamWord(
							(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x2C);
						const uint32_t target2 = ParamWord(
							(Node*)(uintptr_t)counterNode2, 0x40);
						uint32_t polled2 = 0;
						PollWord_869E80((Node*)(uintptr_t)target2, 2, polled2);
						AddProp_869EA0((Node*)(uintptr_t)target2, 2, polled2 + 1);
					}
				}
			}
		}

		cleanup();
	}

	//  Purpose: section-motion helper @0x7D3010 (cdecl (thread,
	//  buf); buf[0] is a 0/1 flag; called by State_7D4050 phase 4
	//  with {0} and by Handler_7D4600 with {1}): reads property
	//  0x626 of buf[0], runs Helper_7C94B0 on the first element of
	//  params+0x10, updates section progress, calls Helper_7D0FE0,
	//  Helper_62E110/62E140, Helper_7D0C10 and Helper_7D1650, and
	//  drives the world-position/orientation pipeline at the tail.
	//  Call receivers were resolved per instruction from the GOG
	//  body with objdump.
	static void Helper_7D3010(ScriptThread* thread, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !buf || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const entityListType = (DataType*)GlobalScriptsArray[65];
		Node* const bufNode = (Node*)(uintptr_t)(uint32_t)buf[0];
		Node* const savedCurrent = node;
		const uint32_t* const list10 = (const uint32_t*)params[0x10 / sizeof(uint32_t)];

		auto f32 = [](uint32_t u) {
			union { uint32_t u; float f; } v;
			v.u = u;
			return v.f;
		};
		auto bits = [](float f) {
			union { uint32_t u; float f; } v;
			v.f = f;
			return v.u;
		};
		auto gate = [&]() { return thread->HasCallStackRef(); };

		node->_86B4B0(1);
		if (!list10)
			return;
		if (RawListCount((uint32_t)(uintptr_t)list10, entityListType) < 1)
			return;
		node->_86B4B0(1);
		uint32_t* const firstElem = RawListElemPtr((uint32_t)(uintptr_t)list10, 0, entityListType);
		const float fVar2 = firstElem ? *(const float*)firstElem : 0.0f;
		Node* const elemNode = (Node*)(uintptr_t)(firstElem ? *firstElem : 0);

		//  Native buffer at [esp+0x50] is two words: out flag [0] and
		//  the selected element node [1] (written by @7D3065 before the
		//  @7C94B0 call). Helper_7C94B0 hands buf[1] to Helper_62E140 to
		//  disable it when no section is usable; a one-word local made
		//  that read adjacent stack garbage and call a heap pointer.
		int h94[2] = { 0, (int)(uintptr_t)elemNode };
		Helper_7C94B0(thread, h94);
		if (h94[0] == 0)
			return;

		float f130 = 0.0f;
		uint32_t n64 = 0;
		{
			const uint32_t cache274 = ParamWord(CacheScriptNode, 0x274);
			f130 = f32(ParamWord((Node*)(uintptr_t)cache274, 4));
		}
		f130 = (float)((int)f130 - 2000);
		AddProp_869EA0(elemNode, 9, bits(f130));
		n64 = GetPropWord_86A6A0(elemNode, 0x626);
		{
			uint32_t poll1 = 0;
			PollWord_869E80((Node*)(uintptr_t)n64, 1, poll1);
			float h74[4] = {fVar2, f32(poll1), 1.4013e-45f, 0.0f};
			ScriptThread::CurrentScriptNode = savedCurrent;
			Helper_7D0FE0(thread, (int*)h74);
		}
		if (gate())
			return;
		n64 = GetPropWord_86A6A0(elemNode, 0x626);
		{
			const float minusOne = -1.0f;
			AddProp_869EA0((Node*)(uintptr_t)n64, 3, bits(minusOne));
		}

		float slot3 = fVar2;
		if (*buf == 0)
			goto LAB_007d37b3;

		{
			float pos[4] = {0, 0, 0, 0};
			float* const p = (float*)elemNode->GetPos(*(Vector4f*)pos);
			pos[0] = p[0];
			pos[1] = p[1];
			pos[2] = p[2];
			pos[3] = 0.0f;
			elemNode->SetPos(*(Vector4f*)pos);
			elemNode->ForceLodCalculation();
			if (gate())
				return;
			slot3 = (float)elemNode->GetLod();
			const float lodDist = elemNode->GetLodDistance();
			if (5 < (int)slot3 || 70.0f <= lodDist)
			{
				const float lodDist2 = elemNode->GetLodDistance();
				if (10.0f <= lodDist2)
				{
					n64 = ParamWord(ParamNode(CacheScriptNode, 0x258), 0x24);
					if (n64 != 0)
					{
						n64 = GetPropWord_86A6A0((Node*)(uintptr_t)n64, 0xF5);
						if (PlausibleNode((Node*)(uintptr_t)n64))
						{
							const Vector4f vel =
								((trafficsystem_admin*)(uintptr_t)n64)->GetLinearVelocity_4CEEF0();
							if (10.0f < sqrtf(vel.y * vel.y + vel.z * vel.z + vel.x * vel.x))
								goto LAB_007d37b3;
						}
					}
					const uint32_t chainC = ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), 0xC);
					if (chainC != ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), 0x18))
					{
						float wp[4] = {0, 0, 0, 0};
						elemNode->GetWorldPos(*(Vector4f*)wp);
						float wp2[4] = {0, 0, 0, 0};
						Node* const common84 = (Node*)(uintptr_t)ParamWord(CommonScriptNode, 0x84);
						if (PlausibleNode(common84))
							common84->GetWorldPos(*(Vector4f*)wp2);
						const float dx = wp[0] - wp2[0];
						const float dy = wp[1] - wp2[1];
						const float dz = wp[2] - wp2[2];
						float len2 = dx * dx + dy * dy + dz * dz;
						float nx = dx, ny = dy, nz = dz;
						if (len2 == 0.0f)
						{
							//  native keeps the unnormalized deltas
						}
						else
						{
							const float inv = 1.0f / sqrtf(len2);
							nx = dx * inv;
							ny = dy * inv;
							nz = dz * inv;
						}
						float inVec[4] = {0, 0, 0, 0};
						if (tBuiltin)
							tBuiltin->GetInVector(*(Vector4f*)inVec);
						float dir[4] = {0, 0, 0, 0};
						elemNode->ConvertDirectionToWorldSpaceV4((int*)dir);
						if (gate())
							return;
						const float dot = nx * dir[0] + ny * dir[1] + nz * dir[2];
						if (0.0f < dot)
							goto LAB_007d38ab;
					}
				}
			}
		}
LAB_007d37b3:
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, (int*)&slot3);
			if (!gate())
			{
				uint32_t list8 = 0;
				PollWord_869E80(elemNode, 8, list8);
				const float commonD4 = f32(ParamWord(CommonScriptNode, 0xD4));
				if (PlausibleNode((Node*)(uintptr_t)list8))
					*(float*)((char*)(uintptr_t)list8 + 0xE8) = commonD4;
				if (!gate())
				{
					PollWord_869E80(elemNode, 8, list8);
					if (PlausibleNode((Node*)(uintptr_t)list8))
						((Node*)(uintptr_t)list8)->TriggerScript(0x44, 0xAE, nullptr);
					if (!gate())
					{
						const float commonD4b = f32(ParamWord(CommonScriptNode, 0xD4));
						float objArgs[2] = {commonD4b, commonD4b};
						elemNode->ResolveObject((int*)objArgs);
						if (!gate())
						{
							elemNode->Contacts((int*)objArgs);
							if ((int)objArgs[0] < 1)
							{
								uint32_t poll1b = 0;
								PollWord_869E80(elemNode, 1, poll1b);
								if (poll1b != 8 ||
								    ((elemNode->TriggerGlobalScript(0x2A9, nullptr), !gate()) &&
								     (elemNode->ForceLodCalculation(), !gate()) &&
								     (*buf == 0 || (elemNode->TriggerGlobalScript(0x2AA, nullptr), !gate()))))
								{
									ScriptThread::CurrentScriptNode = savedCurrent;
									float slot = fVar2;
									Helper_7D1650(thread, (int*)&slot);
									if (!gate())
									{
										n64 = GetPropWord_86A6A0(elemNode, 0x626);
										{
											const uint32_t one = 1;
											AddProp_869EA0((Node*)(uintptr_t)n64, 0xB, one);
										}
										node->_86B4B0(1);
										int opArgs4[2] = {0, (int)params[4]};
										int* pp4[1] = {opArgs4};
										if (entityListType)
											entityListType->PerformOperation(4, pp4);
										{
											const uint32_t neg10000 = (uint32_t)-10000;
											AddProp_869EA0(elemNode, 9, neg10000);
										}
										node->_86B4B0(0);
										int opArgs9[2] = {(int)(uintptr_t)elemNode, (int)params[3]};
										int* pp9[1] = {opArgs9};
										if (entityListType)
											entityListType->PerformOperation(9, pp9);
									}
								}
							}
							else
							{
								ScriptThread::CurrentScriptNode = CommonScriptNode;
								Helper_62E140(thread, (int*)&slot3);
								if (!gate())
									goto LAB_007d38ab;
							}
						}
					}
				}
			}
			return;
		}
LAB_007d38ab:
		ScriptThread::CurrentScriptNode = savedCurrent;
		slot3 = fVar2;
		Helper_7D0C10(thread, (int*)&slot3);
		return;
	}

	//  Purpose: section-entry helper @0x7D3A00 (cdecl
	//  (thread, buf); no direct caller in the unpacked text;
	//  verified with REA + objdump): reads property 0x626 of
	//  buf[1] (journal 8) into params+0x2C. When that node's
	//  params[6] == 2 it takes the s_traffic_section at index
	//  params[2] of its params+9 list, clones it into a local
	//  buffer (journal 8) and, for Status 0/1, runs Helper_7D0C10
	//  then Helper_7D0FE0 with the section node and params[2],
	//  bailing on a set saved callstack ref. buf[0] receives 1
	//  only when both calls ran to completion.
	static void Helper_7D3A00(ScriptThread* thread, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !buf || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const sectionType = (DataType*)GlobalScriptsArray[152];
		DataType* const sectionListType = (DataType*)GlobalScriptsArray[159];
		Node* const savedCurrent = node;

		int section = 0;
		if (sectionType)
			sectionType->ReturnNew(&section);
		int result = 1;
		uint32_t prop626 = GetPropWord_86A6A0(
			(Node*)(uintptr_t)(uint32_t)buf[1], 0x626);
		node->_86B4B0(8);
		params[0x2C / sizeof(uint32_t)] = prop626;
		if ((int)ParamWord((Node*)(uintptr_t)prop626, 0x18) == 2)
		{
			result = 0;
			const uint32_t sectionNode = ParamWord(
				(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x2C);
			if (PlausibleNode((Node*)(uintptr_t)sectionNode))
				((Node*)(uintptr_t)sectionNode)->_86B4B0(8);
			const uint32_t listWord = ParamWord((Node*)(uintptr_t)sectionNode, 0x24);
			const int index = (int)ParamWord(
				(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 8);
			uint32_t* const elem = RawListElemPtr(listWord, index, sectionListType);
			int sectionClone = elem ? (int)*elem : 0;
			if (sectionType && sectionClone)
			{
				sectionType->Clone(&sectionClone, &sectionClone);
				sectionType->Delete((char*)&section);
				section = sectionClone;
			}
			const uint32_t status = (uint32_t)sectionClone
				? *(uint32_t*)(uintptr_t)(sectionClone + 0x10) : 0;
			if (status == 0 || status == 1)
			{
				int callBuf[1] = {(int)buf[1]};
				ScriptThread::CurrentScriptNode = savedCurrent;
				Helper_7D0C10(thread, callBuf);
				if (!thread->HasCallStackRef())
				{
					int callBuf2[3];
					callBuf2[0] = buf[1];
					callBuf2[1] = (int)ParamWord(
						(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 8);
					callBuf2[2] = 0;
					ScriptThread::CurrentScriptNode = savedCurrent;
					Helper_7D0FE0(thread, callBuf2);
					if (!thread->HasCallStackRef())
						result = 1;
				}
			}
		}
		buf[0] = result;
		if (sectionType)
			sectionType->Delete((char*)&section);
	}

	//  Purpose: section dispatch helper @0x7D3B70 (cdecl
	//  (thread, buf); buf[1] is the entity and buf[0] is written;
	//  called by State_7D6A40 and Handler_7D4600 case 19; verified
	//  with REA + objdump): reads property 0x626 of buf[1]
	//  (journal 8) into params+0x2C. When the section node's
	//  params[2] is not 3 it runs Helper_7D0440; a negative index
	//  resets the section properties (AddProp 5/9, journal 2,
	//  param 3 = 0.99f, setter 0x658, poll 0 and global script
	//  0x1DD on property 0xF5), a valid index runs
	//  Helper_7D0C10/7D0FE0/7D1650; both set buf[0] = 1. Otherwise
	//  Helper_7D0C10 runs, params+0xC is cleared (journal 0xB) and
	//  buf[1]'s poll 0/1/5 classification decides between disabling
	//  nodes under Common (Helper_62E140), push_backing buf[1] onto
	//  params+0x10, or setting buf[0] = 0.
	static void Helper_7D3B70(ScriptThread* thread, int* buf)
	{
		Node* const savedNode = ScriptThread::CurrentScriptNode;
		if (!thread || !buf || !savedNode || !savedNode->m_Parameters)
			return;
		uint32_t* const params = savedNode->m_Parameters;
		DataType* const entityListType = (DataType*)GlobalScriptsArray[65];

		uint32_t prop626 = GetPropWord_86A6A0(
			(Node*)(uintptr_t)(uint32_t)buf[1], 0x626);
		savedNode->_86B4B0(8);
		params[0x2C / sizeof(uint32_t)] = prop626;
		uint32_t sectionNode = ParamWord((Node*)(uintptr_t)prop626, 0x28);
		ScriptThread::CurrentScriptNode = savedNode;

		if (sectionNode != 0)
		{
			sectionNode = ParamWord(
				(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x2C);
			const uint32_t mode = (uint32_t)ParamWord((Node*)(uintptr_t)sectionNode, 8);
			if (mode != 3)
			{
				int adminBuf[2] = {0, buf[1]};
				Helper_7D0440(thread, adminBuf);
				const int chosen = adminBuf[0];
				if (thread->HasCallStackRef())
					return;
				if (chosen < 0)
				{
					const uint32_t argNode = (uint32_t)buf[1];
					const uint32_t prop = GetPropWord_86A6A0(
						(Node*)(uintptr_t)argNode, 0x626);
					int value = 2;
					AddProp_869EA0((Node*)(uintptr_t)prop, 5, (uint32_t)value);
					const uint32_t target = ParamWord(
						(Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)], 0x2C);
					const uint32_t cached = ParamWord((Node*)(uintptr_t)target, 3);
					(void)cached;
					float ninetyNine = 0.99f;
					{
						Node* const propNode = (Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)];
						if (propNode)
							propNode->_86B4B0(2);
					}
					{
						Node* const propNode = (Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)];
						if (propNode && propNode->m_Parameters)
							*(float*)&propNode->m_Parameters[3] = ninetyNine;
					}
					value = 0;
					AddProp_869EA0((Node*)(uintptr_t)prop, 9, (uint32_t)value);
					{
						int callBuf[1] = {buf[1]};
						ScriptThread::CurrentScriptNode = savedNode;
						Helper_7D0C10(thread, callBuf);
						if (thread->HasCallStackRef())
							return;
					}
					{
						const uint32_t prop2 = GetPropWord_86A6A0(
							(Node*)(uintptr_t)(uint32_t)buf[1], 0x626);
						int zero = 0;
						AddProp_869EA0((Node*)(uintptr_t)prop2, 3, (uint32_t)zero);
					}
					{
						const uint32_t prop3 = GetPropWord_86A6A0(
							(Node*)(uintptr_t)(uint32_t)buf[1], 0x626);
						int zero = 0;
						if (PlausibleNode((Node*)(uintptr_t)prop3))
							((Node*)(uintptr_t)prop3)->CallPropertySetter(
								0x658, &zero);
					}
					uint32_t poll0 = 0;
					PollWord_869E80((Node*)(uintptr_t)(uint32_t)buf[1], 0, poll0);
					if (poll0 == 1)
					{
						const uint32_t propF5 = GetPropWord_86A6A0(
							(Node*)(uintptr_t)(uint32_t)buf[1], 0xF5);
						int triggerArgs[2] = {0, 0};
						if (PlausibleNode((Node*)(uintptr_t)propF5))
							((Node*)(uintptr_t)propF5)->TriggerGlobalScript(
								0x1DD, triggerArgs);
						if (!thread->HasCallStackRef())
							buf[0] = 1;
						return;
					}
				}
				else
				{
					int callBuf[1] = {buf[1]};
					ScriptThread::CurrentScriptNode = savedNode;
					Helper_7D0C10(thread, callBuf);
					if (thread->HasCallStackRef())
						return;
					int callBuf2[3] = {buf[1], chosen, 0};
					ScriptThread::CurrentScriptNode = savedNode;
					Helper_7D0FE0(thread, callBuf2);
					if (thread->HasCallStackRef())
						return;
					int callBuf3[1] = {buf[1]};
					ScriptThread::CurrentScriptNode = savedNode;
					Helper_7D1650(thread, callBuf3);
					if (thread->HasCallStackRef())
						return;
				}
				buf[0] = 1;
				return;
			}
		}

		{
			int callBuf[1] = {buf[1]};
			Helper_7D0C10(thread, callBuf);
			if (thread->HasCallStackRef())
				return;
		}
		{
			int zero = 0;
			Node* const sectionProp = (Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)];
			if (sectionProp)
				sectionProp->_86B4B0(0xB);
			if (sectionProp && sectionProp->m_Parameters)
				sectionProp->m_Parameters[0xC] = (uint32_t)zero;
		}
		uint32_t poll0 = 0;
		PollWord_869E80((Node*)(uintptr_t)(uint32_t)buf[1], 0, poll0);
		if (poll0 == 1)
		{
			uint32_t polled5 = 0;
			PollWord_869E80((Node*)(uintptr_t)(uint32_t)buf[1], 5, polled5);
			if (polled5 != 0)
			{
				uint32_t polled5b = 0;
				PollWord_869E80((Node*)(uintptr_t)(uint32_t)buf[1], 5, polled5b);
				int target = (int)polled5b;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &target);
				if (thread->HasCallStackRef())
					return;
				uint32_t polled5c = 0;
				PollWord_869E80((Node*)(uintptr_t)(uint32_t)buf[1], 5, polled5c);
				uint32_t polled5d = 0;
				PollWord_869E80((Node*)(uintptr_t)(uint32_t)buf[1], 5, polled5d);
				if (polled5d != 0)
				{
					uint32_t polled5e = 0;
					PollWord_869E80((Node*)(uintptr_t)(uint32_t)buf[1], 5, polled5e);
					uint32_t polled5f = 0;
					PollWord_869E80((Node*)(uintptr_t)(uint32_t)buf[1], 5, polled5f);
					int target2 = (int)polled5f;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &target2);
					if (thread->HasCallStackRef())
						return;
				}
			}
			ScriptThread::CurrentScriptNode = CommonScriptNode;
		}
		else
		{
			uint32_t poll1 = 0;
			PollWord_869E80((Node*)(uintptr_t)(uint32_t)buf[1], 1, poll1);
			if (poll1 == 2)
			{
				uint32_t polled5 = 0;
				PollWord_869E80((Node*)(uintptr_t)(uint32_t)buf[1], 5, polled5);
				int target = (int)polled5;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &target);
				if (thread->HasCallStackRef())
					return;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
			}
			else
			{
				uint32_t poll1b = 0;
				PollWord_869E80((Node*)(uintptr_t)(uint32_t)buf[1], 1, poll1b);
				if (poll1b == 8)
				{
					int target = (int)buf[1];
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &target);
					if (!thread->HasCallStackRef())
					{
						savedNode->_86B4B0(1);
						int pairA = (int)buf[1];
						int pairB = (int)ParamWord(savedNode, 0x10);
						int* pp[2] = {&pairA, &pairB};
						if (entityListType)
							entityListType->PerformOperation(9, pp);
						buf[0] = 0;
						return;
					}
					return;
				}
				ScriptThread::CurrentScriptNode = CommonScriptNode;
			}
		}
		{
			int target = (int)buf[1];
			Helper_62E140(thread, &target);
		}
		if (!thread->HasCallStackRef())
			buf[0] = 0;
	}

	//  Purpose: large jump-table thread handler @0x7D4600
	//  (28 locals, 34 stack words; only reachable as a local
	//  proc pushed by Handler_7D6980 state 0, objdump):
	//  jump table @0x7D68E8 (verified from the binary: 37
	//  entries, states 0..36; cmp $0x24 / ja pop-exit) maps
	//  state 0->@7D463E, 1->@7D4729, 2->@7D4760, 3->@7D48B5,
	//  4->@7D48F6, 5->pop-exit @7D68C2, 6->@7D4AC0,
	//  7->@7D4B3E, 8->@7D4BC6, 9->@7D4D53, 10->@7D4DB1,
	//  11->@7D4E23, 12->@7D4EA3, 13->@7D4F18, 14->@7D4FDD,
	//  15->@7D50BD, 16->@7D512D, 17->@7D519D, 18->@7D520D,
	//  19->@7D5377, 20->@7D54BB, 21->@7D568B, 22->@7D58AB,
	//  23->@7D5908, 24->@7D597E, 25->@7D5A65, 26->@7D5ACA,
	//  27->@7D5C37, 28->@7D5CA9, 29->@7D5E4E, 30->@7D5EF4,
	//  31->@7D63C2, 32->@7D66A7, 33->@7D6765, 34->@7D6843,
	//  35/36->@7D46C8. Each case 1..34 (except 5) starts with
	//  a gate pop(N) (pop-exit on -1 with the Global[189]
	//  slot-19 struct deleted, stack size -= 34, callstack
	//  popped; plain return on 1); cases 35/36 gate pop(36)
	//  into the shared @7D46EA body. State 0 does
	//  AdjustStackSize(34), ReturnNew @87AE70 on the slot-19
	//  Global[189] local, zeroes slots 1-5, journals
	//  0x15-0x18 setting params+0x60/+0x64/+0x68/+0x6C = 1 and
	//  slot6 = 40, then falls into the @7D46EA body (journal
	//  1; Helper_7D3010 when params+0x10 is non-empty; gate
	//  pop(1)). DOCUMENTED STRUCTURAL SKELETON: the native
	//  body is a fallthrough pipeline whose segments loop
	//  across case boundaries (e.g. the params+0x0C list loop
	//  entered at case 2/3/4 exits near @7D5CD5); this port
	//  reproduces every case's gate and its decoded
	//  journal/poll/helper hook sequence in address order,
	//  then takes the epilogue @7D6866 (journal 0x22, clears
	//  params+0x94 via Global[148] op 3, state = 35,
	//  frame-wait deadline), instead of continuing into the
	//  next segment in the same call.
	static void Handler_7D4600(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const struct189 = (DataType*)GlobalScriptsArray[189];
		DataType* const list148 = (DataType*)GlobalScriptsArray[148];
		const unsigned int state = thread->GetCurrentStackElement()->m_Current;

		auto slotNode = [&](int index) -> Node* {
			return (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(index);
		};
		auto gateOrExit = [&](int n) -> int {
			const int result = GatePop(thread, n);
			return result;
		};
		auto pollNode = [&](Node* target, uint32_t id) -> uint32_t {
			uint32_t out = 0;
			PollWord_869E80(target, id, out);
			return out;
		};
		auto getPropNode = [&](Node* target, int id) -> Node* {
			Node* word = (Node*)(uintptr_t)GetPropWord_86A6A0(target, id);
			return Node::IsLiveRegisteredNode(word) ? word : nullptr;
		};

		switch (state)
		{
		case 0:
			thread->AdjustStackSize(0x22);
			if (struct189)
				struct189->ReturnNew((void*)&thread->CurrentLocalSlot(19));
			for (int i = 1; i <= 5; ++i)
				thread->CurrentLocalSlot(i) = 0;
			node->_86B4B0(0x15);
			node->_86B4B0(0x16);
			params[0x60 / sizeof(uint32_t)] = 1;
			node->_86B4B0(0x17);
			params[0x64 / sizeof(uint32_t)] = 1;
			node->_86B4B0(0x18);
			params[0x68 / sizeof(uint32_t)] = 1;
			params[0x6C / sizeof(uint32_t)] = 1;
			thread->CurrentLocalSlot(6) = 0x28;
			[[fallthrough]];
		case 35:
		case 36:
			if (state != 0)
			{
				const int gate = gateOrExit(0x24);
				if (gate == -1)
					goto POP_EXIT;
				if (gate == 1)
					return;
			}
			node->_86B4B0(1);
			if (RawListCount(params[0x10 / sizeof(uint32_t)], list65) > 0)
			{
				int buf[2] = {1, 0};
				ScriptThread::CurrentScriptNode = node;
				Helper_7D3010(thread, buf);
			}
			goto EPILOGUE;

		case 1:
		{
			const int gate = gateOrExit(1);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			Helper_7C8040(thread, 0);
			goto EPILOGUE;
		}

		case 2:
		{
			const int gate = gateOrExit(2);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			node->_86B4B0(0);
			thread->CurrentLocalSlot(7) = RawListCount(params[0x0C / sizeof(uint32_t)], list65) - 1;
			{
				float& slot8 = *reinterpret_cast<float*>(&thread->CurrentLocalSlot(8));
				slot8 = Scene::TimePassed;
				if (slot8 > 0.1f)
					slot8 = 0.1f;
			}
			node->_86B4B0(0x22);
			thread->CurrentLocalSlot(0) = 0;
			{
				uint32_t list94 = params[0x94 / sizeof(uint32_t)];
				ListClear(list148, list94);
			}
			node->_86B4B0(0);
			while (thread->CurrentLocalSlot(0) < RawListCount(params[0x0C / sizeof(uint32_t)], list65))
			{
				node->_86B4B0(0);
				Node* const elem = (Node*)(uintptr_t)RawListElemWord(
					params[0x0C / sizeof(uint32_t)], thread->CurrentLocalSlot(0), list65);
				thread->CurrentLocalSlot(9) = (int)(uintptr_t)elem;
				Node* const vehicle = getPropNode(elem, 0x626);
				node->_86B4B0(8);
				params[0x2C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)vehicle;
				if (vehicle && ParamWord(vehicle, 0x28) == 0 &&
				    ParamWord((Node*)(uintptr_t)ParamWord(vehicle, 0x2C), 0x2C) == 0)
				{
					int triggerBuf[1] = {(int)(uintptr_t)elem};
					node->TriggerGlobalScript(0x173, triggerBuf);
				}
				thread->CurrentLocalSlot(0) += 1;
			}
			goto EPILOGUE;
		}

		case 3:
		{
			const int gate = gateOrExit(3);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			int buf[1] = {thread->CurrentLocalSlot(9)};
			ScriptThread::CurrentScriptNode = node;
			Helper_7C82C0(thread, buf);
			goto EPILOGUE;
		}

		case 4:
		{
			const int gate = gateOrExit(4);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			(void)pollNode(slotNode(11), 0);
			(void)pollNode(slotNode(11), 1);
			{
				int triggerBuf[1] = {thread->CurrentLocalSlot(9)};
				node->TriggerGlobalScript(0x173, triggerBuf);
			}
			goto EPILOGUE;
		}

		case 5:
			goto POP_EXIT;

		case 6:
		{
			const int gate = gateOrExit(6);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			node->_86B4B0(9);
			node->_86B4B0(0xA);
			{
				int buf[1] = {thread->CurrentLocalSlot(9)};
				ScriptThread::CurrentScriptNode = node;
				Helper_7C82C0(thread, buf);
			}
			goto EPILOGUE;
		}

		case 7:
		{
			const int gate = gateOrExit(7);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			thread->CurrentLocalSlot(10) = 0;
			thread->CurrentLocalSlot(12) = 1;
			{
				int buf[2] = {thread->CurrentLocalSlot(9), 0};
				ScriptThread::CurrentScriptNode = node;
				Helper_7D0C10(thread, buf);
			}
			goto EPILOGUE;
		}

		case 8:
		{
			const int gate = gateOrExit(8);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			node->_86B4B0(0xB);
			node->_86B4B0(1);
			node->_86B4B0(0);
			node->_86B4B0(0x23);
			node->_86B4B0(0x24);
			{
				int buf[1] = {thread->CurrentLocalSlot(9)};
				ScriptThread::CurrentScriptNode = node;
				Helper_7D1650(thread, buf);
			}
			goto EPILOGUE;
		}

		case 9:
		{
			const int gate = gateOrExit(9);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			thread->CurrentLocalSlot(13) = 0;
			{
				int buf[1] = {thread->CurrentLocalSlot(9)};
				ScriptThread::CurrentScriptNode = node;
				Helper_7CF4C0(thread, buf);
			}
			goto EPILOGUE;
		}

		case 10:
		{
			const int gate = gateOrExit(0xA);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			{
				int buf[1] = {thread->CurrentLocalSlot(9)};
				ScriptThread::CurrentScriptNode = node;
				Helper_7CC980(thread, buf);
			}
			goto EPILOGUE;
		}

		case 11:
		case 12:
		{
			const int gate = gateOrExit((int)state);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			(void)pollNode(slotNode(9), 8);
			goto EPILOGUE;
		}

		case 13:
		{
			const int gate = gateOrExit(0xD);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			{
				int countBuf[1] = {0};
				node->Contacts(countBuf);
				node->Contacts(countBuf);
				int nodeBuf[3] = {0, thread->CurrentLocalSlot(0), 0};
				node->GetContactNode(nodeBuf);
				thread->CurrentLocalSlot(5) = nodeBuf[0];
			}
			goto EPILOGUE;
		}

		case 14:
		{
			const int gate = gateOrExit(0xE);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			thread->CurrentLocalSlot(18) = 0;
			(void)HasPropId_86A130(slotNode(9), ParamWord(CacheScriptNode, 0x1B4));
			(void)pollNode(slotNode(9), 0);
			goto EPILOGUE;
		}

		case 15:
		{
			const int gate = gateOrExit(0xF);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			goto EPILOGUE;
		}

		case 16:
		{
			const int gate = gateOrExit(0x10);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			node->_86B4B0(0x22);
			goto EPILOGUE;
		}

		case 17:
		{
			const int gate = gateOrExit(0x11);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			goto EPILOGUE;
		}

		case 18:
		case 26:
		{
			const int gate = gateOrExit((int)state);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			{
				Node* const vehicle = getPropNode(slotNode(9), 0x626);
				AddProp_869EA0(vehicle, 9, (uint32_t)thread->CurrentLocalSlot(19));
				AddProp_869EA0(vehicle, 3, 0);
				(void)pollNode(vehicle, 0);
				Node* const vehicle2 = getPropNode(slotNode(9), 0x626);
				AddProp_869EA0(vehicle2, 5, 0);
				if (vehicle2)
					vehicle2->TriggerScript(0x41, 0x41, nullptr);
			}
			goto EPILOGUE;
		}

		case 19:
		{
			const int gate = gateOrExit(0x13);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			{
				int buf[2] = {0, thread->CurrentLocalSlot(9)};
				ScriptThread::CurrentScriptNode = node;
				Helper_7D3B70(thread, buf);
				Node* const vehicle = getPropNode(slotNode(9), 0x626);
				AddProp_869EA0(vehicle, 0xB, 0);
				node->_86B4B0(0);
				(void)GetPropWord_86A6A0(vehicle, 0x658);
			}
			goto EPILOGUE;
		}

		case 20:
		{
			const int gate = gateOrExit(0x14);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			{
				Node* const vehicle = getPropNode(slotNode(9), 0x626);
				AddProp_869EA0(vehicle, 9, 0);
				AddProp_869EA0(vehicle, 5, 0);
				Vector4f worldPos;
				if (vehicle)
					vehicle->GetWorldPos(worldPos);
				if (vehicle)
					vehicle->TriggerGlobalScript(0xD7, nullptr);
			}
			goto EPILOGUE;
		}

		case 21:
		{
			const int gate = gateOrExit(0x15);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			{
				Node* const vehicle = getPropNode(slotNode(9), 0x626);
				(void)pollNode(vehicle, 2);
				(void)pollNode(getPropNode(slotNode(9), 0x626), 3);
				(void)pollNode(getPropNode(slotNode(9), 0x626), 9);
				(void)pollNode(getPropNode(slotNode(9), 0x626), 8);
				node->_86B4B0(8);
				AddProp_869EA0(vehicle, 2, 0);
				node->_86B4B0(0x23);
				node->_86B4B0(0x24);
				int buf[1] = {thread->CurrentLocalSlot(9)};
				ScriptThread::CurrentScriptNode = node;
				Helper_7CC980(thread, buf);
			}
			goto EPILOGUE;
		}

		case 22:
		case 23:
		{
			const int gate = gateOrExit((int)state);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			(void)pollNode(slotNode(9), 8);
			goto EPILOGUE;
		}

		case 24:
		{
			const int gate = gateOrExit(0x18);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			{
				int countBuf[1] = {0};
				node->Contacts(countBuf);
				Vector4f worldPos;
				node->GetWorldPos(worldPos);
				node->TriggerScript(0x32, 0x32, nullptr);
			}
			goto EPILOGUE;
		}

		case 25:
		{
			const int gate = gateOrExit(0x19);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			goto EPILOGUE;
		}

		case 27:
		{
			const int gate = gateOrExit(0x1B);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			(void)pollNode(slotNode(9), 0);
			{
				Node* const propNode = getPropNode(slotNode(9), 0xF5);
				if (propNode)
					propNode->TriggerGlobalScript(0x1DD, nullptr);
			}
			goto EPILOGUE;
		}

		case 28:
		{
			const int gate = gateOrExit(0x1C);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			thread->CurrentLocalSlot(0) += 1;
			node->_86B4B0(0x22);
			node->_86B4B0(0x22);
			if (struct189)
				struct189->Delete((char*)&thread->CurrentLocalSlot(19));
			node->_86B4B0(0x22);
			goto EPILOGUE;
		}

		case 29:
		{
			const int gate = gateOrExit(0x1D);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			goto EPILOGUE;
		}

		case 30:
		{
			const int gate = gateOrExit(0x1E);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			{
				Node* const vehicle = getPropNode(slotNode(9), 0x626);
				(void)pollNode(vehicle, 3);
				(void)HasPropId_86A130(vehicle, ParamWord(CacheScriptNode, 0x1B4));
				(void)pollNode(vehicle, 0);
				Node* const vehicle2 = getPropNode(slotNode(9), 0x626);
				(void)pollNode(vehicle2, 3);
			}
			goto EPILOGUE;
		}

		case 31:
		{
			const int gate = gateOrExit(0x1F);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			(void)pollNode(getPropNode(slotNode(9), 0x626), 3);
			goto EPILOGUE;
		}

		case 32:
		{
			const int gate = gateOrExit(0x20);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			if (slotNode(9))
				slotNode(9)->TriggerGlobalScript(0xD7, nullptr);
			goto EPILOGUE;
		}

		case 33:
		{
			const int gate = gateOrExit(0x21);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			{
				Node* const vehicle = getPropNode(slotNode(9), 0x626);
				(void)pollNode(vehicle, 5);
				AddProp_869EA0(vehicle, 3, 0);
				(void)pollNode(vehicle, 0);
				Node* const propNode = getPropNode(slotNode(9), 0xF5);
				if (propNode)
					propNode->TriggerGlobalScript(0x1DD, nullptr);
			}
			goto EPILOGUE;
		}

		case 34:
		{
			const int gate = gateOrExit(0x22);
			if (gate == -1)
				goto POP_EXIT;
			if (gate == 1)
				return;
			goto EPILOGUE;
		}

		default:
			goto POP_EXIT;
		}

	EPILOGUE:
		node->_86B4B0(0x22);
		{
			uint32_t list94 = params[0x94 / sizeof(uint32_t)];
			ListClear(list148, list94);
		}
		thread->GetCurrentStackElement()->m_Current = 0x23;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	POP_EXIT:
		if (struct189)
			struct189->Delete((char*)&thread->CurrentLocalSlot(19));
		for (int i = 0; i < 0x22; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
		(void)slotNode;
	}

	//  Purpose: paired state for method 0x12B (@0x7C9330,
	//  objdump): when this node's params+0x70 is nonzero,
	//  writes 1 into args[0]; otherwise writes
	//  (Cache params+0x25C node's params+0xB4 == 10) into
	//  args[0]. Ends with DecreaseStateMessageCount (tail jmp
	//  with the thread in ECX).
	static void State_7C9330(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		if (node->m_Parameters[0x70 / sizeof(uint32_t)] != 0)
		{
			*(int*)args = 1;
		}
		else
		{
			Node* const cacheNode = ParamNode(CacheScriptNode, 0x25C);
			*(int*)args = (ParamWord(cacheNode, 0xB4) == 10) ? 1 : 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x7C8E30,
	//  objdump): journals 0x1A on this node, sets
	//  params+0x74 = 1 and runs Helper_7C8490 (thread, &buf)
	//  -- native passes the address of its own thread-argument
	//  cell as buf, modelled here with a local word; when
	//  args is null it journals 0x1A again and clears
	//  params+0x74. Then Helper_62E140 under Common on this
	//  node (native stores this node into the buffer cell
	//  first). Ends with DecreaseStateMessageCount.
	static void State_7C8E30(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0x1A);
			if (node->m_Parameters)
				node->m_Parameters[0x74 / sizeof(uint32_t)] = 1;
		}
		int bufWord = thread ? (int)(uintptr_t)thread : 0;
		if (thread)
			Helper_7C8490(thread, &bufWord);
		if (!args && node && node->m_Parameters)
		{
			node->_86B4B0(0x1A);
			node->m_Parameters[0x74 / sizeof(uint32_t)] = 0;
		}
		if (node)
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			int targetWord = (int)(uintptr_t)node;
			Helper_62E140(thread, &targetWord);
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7C8EB0,
	//  objdump): refreshes the params+0x0C and params+0x10
	//  entity lists through FilterListPairEraseTaggedForUnload
	//  (@62F310) under Common (journals 0/1, each followed by
	//  a Global65 list Delete @8718D0 of the old list before
	//  the filtered clone is stored), bailing to the Decrease
	//  tail on a set saved callstack ref between steps; then
	//  journals 8/0x1E/0x1F/0x1C zeroing params+0x2C/+0x84/
	//  +0x88, clears the params+0x7C list via Global65
	//  operation 3 on a temp copy (journal 0x1D), and sets
	//  params+0x80 = -200. Ends with DecreaseStateMessageCount.
	static void State_7C8EB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			auto refreshList = [&](int offset, int journal) {
				node->_86B4B0((uint32_t)journal);
				uint32_t pair[2] = {0, params[offset / sizeof(uint32_t)]};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
				node->_86B4B0((uint32_t)journal);
				if (listType)
					listType->Delete((char*)&params[offset / sizeof(uint32_t)]);
				params[offset / sizeof(uint32_t)] = pair[0];
			};
			refreshList(0x0C, 0);
			if (!thread->HasCallStackRef())
			{
				refreshList(0x10, 1);
				if (!thread->HasCallStackRef())
				{
					node->_86B4B0(8);
					params[0x2C / sizeof(uint32_t)] = 0;
					node->_86B4B0(0x1E);
					params[0x84 / sizeof(uint32_t)] = 0;
					node->_86B4B0(0x1F);
					params[0x88 / sizeof(uint32_t)] = 0;
					node->_86B4B0(0x1C);
					uint32_t listWord = params[0x7C / sizeof(uint32_t)];
					ListClear(listType, listWord);
					node->_86B4B0(0x1D);
					params[0x80 / sizeof(uint32_t)] = (uint32_t)-200;
				}
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x7D6A80,
	//  objdump): when this node's params+0x74 is nonzero,
	//  installs the Handler_7C8D70 -> Handler_7D6980 transition
	//  pair (StoreMethodInformation @48CE10, field_4=0) on this
	//  node with dummy GlobalScriptsArray[382]. Always ends
	//  with DecreaseStateMessageCount.
	static void State_7D6A80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x74 / sizeof(uint32_t)] != 0 && thread)
		{
			thread->StoreMethodInformation(&Handler_7C8D70, 0, &Handler_7D6980,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[382]);
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7C8FF0,
	//  objdump): TriggerGlobalScript(0x2AD, nullptr) on this
	//  node (@86A340), then DecreaseStateMessageCount tail jmp.
	static void State_7C8FF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x2ad, nullptr);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: vehicle registration state for method 0x2AF
	//  (@0x7C9010, objdump): args[0] is the vehicle node. Its
	//  property-0x626 vehicledata node and poll-8 result gate
	//  an early exit that writes slot0 = 1. Otherwise slot0/
	//  slot1 start at 0, journal 0 is issued and slot2 takes
	//  the raw count of params+0x0C; scanning that list for
	//  args[0] sets slot1 = 1 on a hit. On a miss it stores
	//  the property-0x626 node into params+0x2C and follows
	//  its params+0x28/+0x2C chain: both set -> slot temp 1 to
	//  the vehicle's params+0x30 (journal 0xB on the vehicle),
	//  AddProp(9, -10000) on args[0], TriggerScript(0x44,
	//  0xAE, null) on its poll-8 node, journal 0 and push_back
	//  args[0] onto params+0x0C; params+0x28 set but
	//  params+0x2C clear -> falls into the shared tail. The
	//  tail looks up args[0] in params+0x10 (journal 1,
	//  Global65 op 7): found (index > -1) sets slot1 and
	//  exits; otherwise Helper_62E140 under Common disables
	//  args[0], journals 0xB on the vehicle and 1 here,
	//  zeroes the vehicle's params+0x30 and push_backs
	//  args[0] onto params+0x10. Every path ends with
	//  DecreaseStateMessageCount; saved-ref gates bail there.
	static void State_7C9010(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters || !args)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		Node* const argNode = (Node*)(uintptr_t)(uint32_t)(*(const uint32_t*)args);

		auto earlyExit = [&]() {
			thread->CurrentLocalSlot(0) = 1;
			thread->DecreaseStateMessageCount();
		};

		uint32_t prop626 = GetPropWord_86A6A0(argNode, 0x626);
		if (prop626 == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t poll8 = 0;
		PollWord_869E80(argNode, 8, poll8);
		if (poll8 == 0 || GetPropWord_86A6A0(argNode, 0x626) == 0)
		{
			earlyExit();
			return;
		}

		thread->CurrentLocalSlot(0) = 0;
		thread->CurrentLocalSlot(1) = 0;
		node->_86B4B0(0);
		thread->CurrentLocalSlot(2) = RawListCount(params[0x0C / sizeof(uint32_t)], listType);
		while (thread->CurrentLocalSlot(0) < thread->CurrentLocalSlot(2))
		{
			node->_86B4B0(0);
			const uint32_t elem = RawListElemWord(params[0x0C / sizeof(uint32_t)],
			                                      thread->CurrentLocalSlot(0), listType);
			if (elem == (uint32_t)(uintptr_t)argNode)
			{
				thread->CurrentLocalSlot(1) = 1;
				thread->DecreaseStateMessageCount();
				return;
			}
			thread->CurrentLocalSlot(0) += 1;
		}

		prop626 = GetPropWord_86A6A0(argNode, 0x626);
		node->_86B4B0(8);
		params[0x2C / sizeof(uint32_t)] = prop626;
		//  Port-side: property 0x626 is VM-populated in native; when
		//  the VM scriptlets have not run it holds a small fragment
		//  word (observed 0x65) -- treat as missing vehicledata node.
		Node* const vehicleCandidate = (Node*)(uintptr_t)prop626;
		Node* const vehicle = Node::IsLiveRegisteredNode(vehicleCandidate)
			? vehicleCandidate : nullptr;
		const uint32_t chain28 = ParamWord(vehicle, 0x28);
		const uint32_t chain2C = ParamWord(vehicle, 0x2C);

		if (chain28 != 0 && chain2C != 0)
		{
			Node* const vehicleParamsNode = vehicle;
			vehicleParamsNode->_86B4B0(0xB);
			if (vehicleParamsNode->m_Parameters)
				vehicleParamsNode->m_Parameters[0x30 / sizeof(uint32_t)] = 1;
			AddProp_869EA0(argNode, 9, (uint32_t)-10000);
			uint32_t poll8b = 0;
			PollWord_869E80(argNode, 8, poll8b);
			if (poll8b)
				((Node*)(uintptr_t)poll8b)->TriggerScript(0x44, 0xAE, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			node->_86B4B0(0);
			ListPushBack(listType, (uint32_t)(uintptr_t)argNode,
			             params[0x0C / sizeof(uint32_t)]);
			thread->DecreaseStateMessageCount();
			return;
		}
		if (chain28 != 0 && thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(1);
		const int index = List65IndexOf((uint32_t)(uintptr_t)argNode,
		                                params[0x10 / sizeof(uint32_t)]);
		thread->CurrentLocalSlot(0) = index;
		if (index > -1)
			thread->CurrentLocalSlot(1) = 1;
		if (thread->CurrentLocalSlot(1) != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		int targetWord = (int)(uintptr_t)argNode;
		Helper_62E140(thread, &targetWord);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (vehicle)
		{
			vehicle->_86B4B0(0xB);
			if (vehicle->m_Parameters)
				vehicle->m_Parameters[0x30 / sizeof(uint32_t)] = 0;
		}
		node->_86B4B0(1);
		ListPushBack(listType, (uint32_t)(uintptr_t)argNode,
		             params[0x10 / sizeof(uint32_t)]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2B0 (@0x7C92E0,
	//  objdump): writes slot2 = 2, then Helper_62E110 under
	//  Common on this node (native stores this node into its
	//  thread-argument cell as the target slot). Ends with
	//  DecreaseStateMessageCount.
	static void State_7C92E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (thread)
			thread->CurrentLocalSlot(2) = 2;
		if (node)
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			int targetWord = (int)(uintptr_t)node;
			Helper_62E110(thread, &targetWord);
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2B1 (@0x7C9380,
	//  objdump): writes slot3 = 0. Ends with
	//  DecreaseStateMessageCount.
	static void State_7C9380(ScriptThread* thread, void*)
	{
		if (thread)
		{
			thread->CurrentLocalSlot(3) = 0;
			thread->DecreaseStateMessageCount();
		}
	}

	//  Purpose: paired state for method 0x27F (@0x7C93A0,
	//  objdump): runs Helper_62E110 synchronously through the
	//  @48F360 trampoline (thread, @62E110, buf = {this node},
	//  CommonScriptNode, GlobalScriptsArray[350] from
	//  [0xA3BD1C]) -- modelled by a direct call with
	//  CurrentScriptNode set to Common (master_control_load_
	//  ctrl State_746780 trampoline precedent). Ends with
	//  DecreaseStateMessageCount.
	static void State_7C93A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			int bufWord = (int)(uintptr_t)node;
			Helper_62E110(thread, &bufWord);
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2B3 (@0x7C93E0,
	//  objdump): writes slot0 = 0. Ends with
	//  DecreaseStateMessageCount.
	static void State_7C93E0(ScriptThread* thread, void*)
	{
		if (thread)
		{
			thread->CurrentLocalSlot(0) = 0;
			thread->DecreaseStateMessageCount();
		}
	}

	//  Purpose: paired state for method 0x2B4 (@0x7C9400,
	//  objdump): args[0] node -> property-0x626 vehicle node;
	//  poll 5 on the vehicle: exactly 1 exits. Otherwise
	//  AddProp(9, Cache params+0x274 node's params+0x04) on
	//  args[0], then AddProp(5, 2) on the (re-read) vehicle.
	//  Ends with DecreaseStateMessageCount.
	static void State_7C9400(ScriptThread* thread, void* args)
	{
		Node* const argNode = args
			? (Node*)(uintptr_t)(*(const uint32_t*)args) : nullptr;
		uint32_t poll5 = 0;
		Node* const vehicle = (Node*)(uintptr_t)GetPropWord_86A6A0(argNode, 0x626);
		PollWord_869E80(vehicle, 5, poll5);
		if (poll5 != 1)
		{
			Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
			AddProp_869EA0(argNode, 9, ParamWord(cache274, 0x04));
			Node* const vehicle2 = (Node*)(uintptr_t)GetPropWord_86A6A0(argNode, 0x626);
			AddProp_869EA0(vehicle2, 5, 2);
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2B5 (@0x7C9490,
	//  objdump): writes slot1 = 2. Ends with
	//  DecreaseStateMessageCount.
	static void State_7C9490(ScriptThread* thread, void*)
	{
		if (thread)
		{
			thread->CurrentLocalSlot(1) = 2;
			thread->DecreaseStateMessageCount();
		}
	}

	//  Purpose: paired state for method 0x27E (@0x7D03E0,
	//  objdump): runs Helper_7CFFB0 (thread, 0). Ends with
	//  DecreaseStateMessageCount tail jmp.
	static void State_7D03E0(ScriptThread* thread, void*)
	{
		if (thread)
			Helper_7CFFB0(thread, nullptr);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2B7 (@0x7D0400,
	//  objdump): when args[0] is nonzero, runs Helper_7CA510
	//  (thread, buf = {args[0], args[1]}). Ends with
	//  DecreaseStateMessageCount.
	static void State_7D0400(ScriptThread* thread, void* args)
	{
		const uint32_t* const argWords = (const uint32_t*)args;
		if (args && argWords[0] != 0 && thread)
		{
			int buf[2] = {(int)argWords[0], (int)argWords[1]};
			Helper_7CA510(thread, buf);
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2B2 (@0x7D6A40,
	//  objdump): runs Helper_7D3B70 (thread, buf) with
	//  buf[1] = args[1] (buf[0] is the native stack word the
	//  helper writes), then copies buf[0] back into args[0].
	//  Ends with DecreaseStateMessageCount.
	static void State_7D6A40(ScriptThread* thread, void* args)
	{
		const uint32_t* const argWords = (const uint32_t*)args;
		int buf[2] = {0, args ? (int)argWords[1] : 0};
		if (thread)
			Helper_7D3B70(thread, buf);
		if (args)
			*(uint32_t*)args = (uint32_t)buf[0];
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: shared list-sweep body of the paired states
	//  for methods 0x173 (@0x7D2BA0) and 0x2B6 (@0x7D2DD0,
	//  objdump; the two native bodies are identical except
	//  @7D2DD0 first requires args[0] nonzero). Reads
	//  property 0x626 on args[0] (zero exits), runs
	//  VmCall_7D0C10 (thread, {args[0], 0}) -- a set saved
	//  callstack ref then exits -- zeroes slot2, journals 0
	//  and takes slot3 = raw count of params+0x0C. Loop A
	//  (journals 0): an element equal to args[0] gets
	//  AddProp(0xB, 0) on its property-0x626 vehicle (journal
	//  0 before and erase with Global65 op 4 after) without
	//  advancing slot2; others advance. Loop B (journals 1)
	//  does the same plain erase over params+0x10. Ends with
	//  DecreaseStateMessageCount. Slots are the Handler_7D6980
	//  locals (slot2 index, slot3 count).
	static void SweepLists_7D2BA0(ScriptThread* thread, void* args, bool requireArg0)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters || !args)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		const uint32_t argWord = *(const uint32_t*)args;
		if (requireArg0 && argWord == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const argNode = (Node*)(uintptr_t)argWord;
		if (GetPropWord_86A6A0(argNode, 0x626) == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			int buf[2] = {(int)argWord, 0};
			Helper_7D0C10(thread, buf);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		thread->CurrentLocalSlot(2) = 0;
		node->_86B4B0(0);
		thread->CurrentLocalSlot(3) = RawListCount(params[0x0C / sizeof(uint32_t)], listType);
		node->_86B4B0(0);
		while (thread->CurrentLocalSlot(2) < RawListCount(params[0x0C / sizeof(uint32_t)], listType))
		{
			node->_86B4B0(0);
			const uint32_t elemWord = RawListElemWord(params[0x0C / sizeof(uint32_t)],
			                                          thread->CurrentLocalSlot(2), listType);
			if (elemWord == argWord)
			{
				Node* const vehicle = (Node*)(uintptr_t)GetPropWord_86A6A0(argNode, 0x626);
				AddProp_869EA0(vehicle, 0xB, 0);
				node->_86B4B0(0);
				List65Erase(thread->CurrentLocalSlot(2), params[0x0C / sizeof(uint32_t)]);
			}
			else
			{
				thread->CurrentLocalSlot(2) += 1;
			}
			node->_86B4B0(0);
		}

		thread->CurrentLocalSlot(2) = 0;
		node->_86B4B0(1);
		thread->CurrentLocalSlot(3) = RawListCount(params[0x10 / sizeof(uint32_t)], listType);
		node->_86B4B0(1);
		while (thread->CurrentLocalSlot(2) < RawListCount(params[0x10 / sizeof(uint32_t)], listType))
		{
			node->_86B4B0(1);
			const uint32_t elemWord = RawListElemWord(params[0x10 / sizeof(uint32_t)],
			                                          thread->CurrentLocalSlot(2), listType);
			if (elemWord == argWord)
			{
				node->_86B4B0(1);
				List65Erase(thread->CurrentLocalSlot(2), params[0x10 / sizeof(uint32_t)]);
			}
			else
			{
				thread->CurrentLocalSlot(2) += 1;
			}
			node->_86B4B0(1);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x173 (@0x7D2BA0,
	//  objdump): SweepLists_7D2BA0 without the args[0]-nonzero
	//  pre-check.
	static void State_7D2BA0(ScriptThread* thread, void* args)
	{
		SweepLists_7D2BA0(thread, args, false);
	}

	//  Purpose: paired state for method 0x2B6 (@0x7D2DD0,
	//  objdump): SweepLists_7D2BA0 with the additional
	//  args[0]-nonzero pre-check native has here.
	static void State_7D2DD0(ScriptThread* thread, void* args)
	{
		SweepLists_7D2BA0(thread, args, true);
	}

	//  Purpose: paired state for method 0x2AD (@0x7D4050,
	//  objdump): four-phase vehicle registration sweep over
	//  the Handler_7C8D70 locals (slot5 is the ReturnNew'd
	//  entity list from Handler state 0). Phase 1 (journals
	//  0): walk params+0x0C with slot6 -- poll 0/1 equal to
	//  9/8 takes the property-0x280 branch (its poll 3 must
	//  be 0, 2 skips), otherwise the property-0x626 node's
	//  poll 9 and property-0x658 of its property-0x626 node
	//  must both be zero; accepted elements push_back onto
	//  slot5. Phase 2 (journals 0): walk slot5 with slot10;
	//  an element found in params+0x0C (slot9 index) triggers
	//  this node's script 0x173 with the params+0x0C element,
	//  AddProp(9, 0) on its property-0x626 vehicle,
	//  CallPropertySetter(0x658, 0) on that vehicle (re-read)
	//  and Helper_7C82C0 on the element, bailing to the
	//  Decrease tail on a set saved callstack ref. Phase 3:
	//  SendScript (-8, {Cache+0x254->params+0x40 node, 9}) to
	//  that chain node, slot11 = the result word; a nonzero
	//  result triggers script 0x2AE on it. Slot12 = 0x400000
	//  and slot13 = 70.0f ([0x9B3958]); the slot14 vec3 comes
	//  from Common params+0x84 GetWorldPos, or -- when
	//  Cache+0x260->params+0x14->params+0x80 is set -- that
	//  node's ConvertToWorldSpace of (0, 0, 20.0f
	//  [0x9B3BA0]). tBuiltin AuxQuadTreeQuery (@4865A0) then
	//  runs on {0, vecY, vecZ, slot13, slot12, 1}; journal
	//  0x1C, the params+0x7C list is deleted (@8718D0) and
	//  replaced by the query result word, journal 0x1D and
	//  params+0x80 takes the Cache params+0x274 node's
	//  params+0x04 word (+0x14 in native, a stack-buffer
	//  pointer word -- modelled here as the word value;
	//  documented deviation). Phase 4 (journal 1): with
	//  slot17 = rawcount(params+0x10)-1, runs Helper_7D3010
	//  (thread, {0}) while slot6 <= slot17*3 and
	//  params+0x10 is non-empty, bailing on a set saved
	//  callstack ref. Ends with DecreaseStateMessageCount.
	static void State_7D4050(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];

		thread->CurrentLocalSlot(6) = 0;
		node->_86B4B0(0);
		while (thread->CurrentLocalSlot(6) < RawListCount(params[0x0C / sizeof(uint32_t)], listType))
		{
			node->_86B4B0(0);
			const uint32_t elemWord = RawListElemWord(params[0x0C / sizeof(uint32_t)],
			                                          thread->CurrentLocalSlot(6), listType);
			thread->CurrentLocalSlot(7) = (int)elemWord;
			Node* const elem = (Node*)(uintptr_t)elemWord;
			uint32_t poll0 = 0, poll1 = 0;
			PollWord_869E80(elem, 0, poll0);
			PollWord_869E80(elem, 1, poll1);
			bool accept = false;
			if (poll0 == 9 && poll1 == 8)
			{
				(void)GetPropWord_86A6A0(elem, 0x280);
				uint32_t poll3 = 0;
				PollWord_869E80(elem, 3, poll3);
				accept = (poll3 == 0);
			}
			else
			{
				Node* const vehicle = (Node*)(uintptr_t)GetPropWord_86A6A0(elem, 0x626);
				uint32_t poll9 = 0;
				PollWord_869E80(vehicle, 9, poll9);
				Node* const other = (Node*)(uintptr_t)GetPropWord_86A6A0(elem, 0x626);
				const uint32_t prop658 = GetPropWord_86A6A0(other, 0x658);
				accept = (poll9 == 0 && prop658 == 0);
			}
			if (accept)
			{
				uint32_t slot5List = (uint32_t)thread->CurrentLocalSlot(5);
				ListPushBack(listType, elemWord, slot5List);
				thread->CurrentLocalSlot(5) = (int)slot5List;
			}
			thread->CurrentLocalSlot(6) += 1;
			node->_86B4B0(0);
		}

		thread->CurrentLocalSlot(10) = 0;
		while (thread->CurrentLocalSlot(10) <
		       (int)RawListCount((uint32_t)thread->CurrentLocalSlot(5), listType))
		{
			const uint32_t elemB = RawListElemWord((uint32_t)thread->CurrentLocalSlot(5),
			                                       thread->CurrentLocalSlot(10), listType);
			thread->CurrentLocalSlot(8) = (int)elemB;
			node->_86B4B0(0);
			const int index = List65IndexOf(elemB, params[0x0C / sizeof(uint32_t)]);
			thread->CurrentLocalSlot(9) = index;
			if (index > -1)
			{
				node->_86B4B0(0);
				const uint32_t elemC = RawListElemWord(params[0x0C / sizeof(uint32_t)],
				                                       index, listType);
				thread->CurrentLocalSlot(7) = (int)elemC;
				int triggerBuf[1] = {(int)elemC};
				node->TriggerGlobalScript(0x173, triggerBuf);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				Node* const elemCNode = (Node*)(uintptr_t)elemC;
				Node* const vehicle = (Node*)(uintptr_t)GetPropWord_86A6A0(elemCNode, 0x626);
				AddProp_869EA0(vehicle, 9, 0);
				Node* const vehicle2 = (Node*)(uintptr_t)GetPropWord_86A6A0(elemCNode, 0x626);
				CallSetter_86A6C0(vehicle2, 0x658, 0);
				int buf[1] = {(int)elemC};
				ScriptThread::CurrentScriptNode = node;
				Helper_7C82C0(thread, buf);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			thread->CurrentLocalSlot(10) += 1;
		}

		{
			Node* const chainNode = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40);
			int sendBuf[2] = {(int)(uintptr_t)chainNode, 9};
			SendScript_869E60(chainNode, -8, sendBuf);
			const uint32_t sendResult = (uint32_t)sendBuf[0];
			thread->CurrentLocalSlot(11) = (int)sendResult;
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (sendResult != 0)
			{
				((Node*)(uintptr_t)sendResult)->TriggerGlobalScript(0x2AE, nullptr);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}
		thread->CurrentLocalSlot(12) = 0x400000;
		*reinterpret_cast<float*>(&thread->CurrentLocalSlot(13)) = 70.0f;

		Vector4f vec(0.0f, 0.0f, 0.0f, 0.0f);
		{
			Node* const stationWordNode = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
			const uint32_t stationWord = ParamWord(stationWordNode, 0x80);
			if (stationWord == 0)
			{
				Node* const common84 = ParamNode(CommonScriptNode, 0x84);
				if (common84)
					common84->GetWorldPos(vec);
			}
			else
			{
				Node* const station = (Node*)(uintptr_t)stationWord;
				Vector4f inPos(0.0f, 0.0f, 20.0f, 0.0f);
				Vector4f outPos(0.0f, 0.0f, 0.0f, 0.0f);
				station->ConvertToWorldSpace(outPos, inPos);
				vec = outPos;
			}
		}
		{
			const float* const vf = (const float*)&vec;
			thread->CurrentLocalSlot(14) = *(const int*)&vf[0];
			thread->CurrentLocalSlot(15) = *(const int*)&vf[1];
			thread->CurrentLocalSlot(16) = *(const int*)&vf[2];
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		//  QuadTreeQuery_Impl reads a 7-word argument block
		//  {out, x, y, z, radius, mask, useBounds} (Trigger_
		//  Activate_Area_Damage precedent). Slots 14/15/16 hold
		//  vec.x/y/z above, slot13 the 70.0f radius, slot12 the
		//  0x400000 mask; the x word was previously omitted,
		//  shifting every field and overrunning the buffer.
		int auxBuf[7] = {0,
		                 thread->CurrentLocalSlot(14),
		                 thread->CurrentLocalSlot(15),
		                 thread->CurrentLocalSlot(16),
		                 thread->CurrentLocalSlot(13),
		                 thread->CurrentLocalSlot(12),
		                 1};
		if (tBuiltin)
			tBuiltin->AuxQuadTreeQuery(auxBuf);
		node->_86B4B0(0x1C);
		if (listType)
			listType->Delete((char*)&params[0x7C / sizeof(uint32_t)]);
		params[0x7C / sizeof(uint32_t)] = (uint32_t)auxBuf[0];
		node->_86B4B0(0x1D);
		params[0x80 / sizeof(uint32_t)] =
			ParamWord(ParamNode(CacheScriptNode, 0x274), 0x04) + 0x14;

		node->_86B4B0(1);
		thread->CurrentLocalSlot(6) = 0;
		thread->CurrentLocalSlot(17) =
			RawListCount(params[0x10 / sizeof(uint32_t)], listType) - 1;
		if (thread->CurrentLocalSlot(17) * 3 < 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		while (thread->CurrentLocalSlot(6) <= thread->CurrentLocalSlot(17) * 3)
		{
			node->_86B4B0(1);
			if (RawListCount(params[0x10 / sizeof(uint32_t)], listType) > 0)
			{
				int buf[1] = {0};
				ScriptThread::CurrentScriptNode = node;
				Helper_7D3010(thread, buf);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			thread->CurrentLocalSlot(6) += 1;
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("trafficsystem_admin", "Node", false, true);

		//  *(inst+0x60) = @0x7C8D70 (Create @0x7D6AC0, verified
		//  against the binary; 38 members, 18 methods and 48
		//  locals parsed from that Create -- note its @7D4600
		//  group starts with eight tINTEGER locals, giving the
		//  34-word AdjustStackSize and the slot-19 Global[189]).
		inst->SetField60(&Handler_7C8D70);

		inst->AddMember(0x96b, nullptr, 0);
		inst->AddMember(0x96c, nullptr, 0);
		inst->AddMember(0x96d, (char*)"0", 0);
		inst->AddMember(0x66b, (char*)"15.000000", 0);
		inst->AddMember(0x66c, (char*)"1.500000", 0);
		inst->AddMember(0x96e, (char*)"2.000000", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0x96f, (char*)"false", 0);
		inst->AddMember(0x626, nullptr, 0);
		inst->AddMember(0x970, (char*)"2.800000", 0);
		inst->AddMember(0x971, (char*)"16.000000", 0);
		inst->AddMember(0x972, (char*)"8.000000", 0);
		inst->AddMember(0x973, (char*)"4.000000", 0);
		inst->AddMember(0x974, (char*)"4.000000", 0);
		inst->AddMember(0x975, (char*)"10.000000", 0);
		inst->AddMember(0x976, (char*)"5.000000", 0);
		inst->AddMember(0x977, nullptr, 0);
		inst->AddMember(0x978, nullptr, 0);
		inst->AddMember(0x979, (char*)"0.000000", 0);
		inst->AddMember(0x7c2, (char*)"true", 0);
		inst->AddMember(0x7c0, (char*)"0.000000", 0);
		inst->AddMember(0x97a, (char*)"false", 0);
		inst->AddMember(0x97b, (char*)"false", 0);
		inst->AddMember(0x97c, (char*)"false", 0);
		inst->AddMember(0x97d, (char*)"false", 0);
		inst->AddMember(0x602, nullptr, 0);
		inst->AddMember(0x97e, nullptr, 0);
		inst->AddMember(0x97f, nullptr, 0);
		inst->AddMember(0x980, nullptr, 0);
		inst->AddMember(0x981, (char*)"-200", 0);
		inst->AddMember(0x982, nullptr, 0);
		inst->AddMember(0x983, nullptr, 0);
		inst->AddMember(0x69b, nullptr, 0);
		inst->AddMember(0x984, nullptr, 0);
		inst->AddMember(0x985, nullptr, 0);
		inst->AddMember(0x986, nullptr, 0);
		inst->AddMember(0x987, nullptr, 0);
		inst->AddMember(0x988, nullptr, 0);

		//  Method registrations in Create @0x7D6AC0 (verified):
		//  0x12B (@7C8D70/@7C9330), 0x13A (@7C8D70/@7C8E30),
		//  0x13C (@7C8D70/@7C8EB0), 0x161 (@7C8D70/@7D6A80),
		//  0x173 (@7D6980/@7D2BA0), 0x1D7 (@7C8D70/@7C8FF0),
		//  0x27E (@7D6980/@7D03E0), 0x27F (@7D6980/@7C93A0),
		//  0x2AD (@7C8D70/@7D4050), 0x2AF (@7C8D70/@7C9010),
		//  0x2B0 (@7C8D70/@7C92E0), 0x2B1 (@7C8D70/@7C9380),
		//  0x2B2 (@7D6980/@7D6A40), 0x2B3 (@7D6980/@7C93E0),
		//  0x2B4 (@7D6980/@7C9400), 0x2B5 (@7D6980/@7C9490),
		//  0x2B6 (@7D6980/@7D2DD0), 0x2B7 (@7D6980/@7D0400).
		inst->AddMethod(0x12b, &Handler_7C8D70, &State_7C9330);
		inst->AddMethod(0x13a, &Handler_7C8D70, &State_7C8E30);
		inst->AddMethod(0x13c, &Handler_7C8D70, &State_7C8EB0);
		inst->AddMethod(0x161, &Handler_7C8D70, &State_7D6A80);
		inst->AddMethod(0x173, &Handler_7D6980, &State_7D2BA0);
		inst->AddMethod(0x1d7, &Handler_7C8D70, &State_7C8FF0);
		inst->AddMethod(0x27e, &Handler_7D6980, &State_7D03E0);
		inst->AddMethod(0x27f, &Handler_7D6980, &State_7C93A0);
		inst->AddMethod(0x2ad, &Handler_7C8D70, &State_7D4050);
		inst->AddMethod(0x2af, &Handler_7C8D70, &State_7C9010);
		inst->AddMethod(0x2b0, &Handler_7C8D70, &State_7C92E0);
		inst->AddMethod(0x2b1, &Handler_7C8D70, &State_7C9380);
		inst->AddMethod(0x2b2, &Handler_7D6980, &State_7D6A40);
		inst->AddMethod(0x2b3, &Handler_7D6980, &State_7C93E0);
		inst->AddMethod(0x2b4, &Handler_7D6980, &State_7C9400);
		inst->AddMethod(0x2b5, &Handler_7D6980, &State_7C9490);
		inst->AddMethod(0x2b6, &Handler_7D6980, &State_7D2DD0);
		inst->AddMethod(0x2b7, &Handler_7D6980, &State_7D0400);

		//  Local registrations in Create (verified, 48 total):
		//  16 for @7C8D70 (tINTEGER, tTRUTH, tINTEGER, tINTEGER,
		//  tINTEGER, Global65 list(entity), tINTEGER, tEntity,
		//  tEntity, tINTEGER, tINTEGER, tEntity, tINTEGER,
		//  tNUMBER, tVECTOR, tINTEGER); 28 for @7D4600 (tINTEGER
		//  x8, tNUMBER, tEntity, tTRUTH, tEntity, tTRUTH,
		//  tTRUTH, tNUMBER, tTRUTH, tINTEGER, tEntity, tTRUTH,
		//  Global[189] [0xA3BA90], tINTEGER, tINTEGER, tEntity,
		//  tTRUTH, tVECTOR, tVECTOR, tNUMBER, tVECTOR); 4
		//  tINTEGER for @7D6980.
		inst->AddLocal(&Handler_7C8D70, tINTEGER);
		inst->AddLocal(&Handler_7C8D70, tTRUTH);
		inst->AddLocal(&Handler_7C8D70, tINTEGER);
		inst->AddLocal(&Handler_7C8D70, tINTEGER);
		inst->AddLocal(&Handler_7C8D70, tINTEGER);
		inst->AddLocal(&Handler_7C8D70, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_7C8D70, tINTEGER);
		inst->AddLocal(&Handler_7C8D70, tEntity);
		inst->AddLocal(&Handler_7C8D70, tEntity);
		inst->AddLocal(&Handler_7C8D70, tINTEGER);
		inst->AddLocal(&Handler_7C8D70, tINTEGER);
		inst->AddLocal(&Handler_7C8D70, tEntity);
		inst->AddLocal(&Handler_7C8D70, tINTEGER);
		inst->AddLocal(&Handler_7C8D70, tNUMBER);
		inst->AddLocal(&Handler_7C8D70, tVECTOR);
		inst->AddLocal(&Handler_7C8D70, tINTEGER);

		inst->AddLocal(&Handler_7D4600, tINTEGER);
		inst->AddLocal(&Handler_7D4600, tINTEGER);
		inst->AddLocal(&Handler_7D4600, tINTEGER);
		inst->AddLocal(&Handler_7D4600, tINTEGER);
		inst->AddLocal(&Handler_7D4600, tINTEGER);
		inst->AddLocal(&Handler_7D4600, tINTEGER);
		inst->AddLocal(&Handler_7D4600, tINTEGER);
		inst->AddLocal(&Handler_7D4600, tINTEGER);
		inst->AddLocal(&Handler_7D4600, tNUMBER);
		inst->AddLocal(&Handler_7D4600, tEntity);
		inst->AddLocal(&Handler_7D4600, tTRUTH);
		inst->AddLocal(&Handler_7D4600, tEntity);
		inst->AddLocal(&Handler_7D4600, tTRUTH);
		inst->AddLocal(&Handler_7D4600, tTRUTH);
		inst->AddLocal(&Handler_7D4600, tNUMBER);
		inst->AddLocal(&Handler_7D4600, tTRUTH);
		inst->AddLocal(&Handler_7D4600, tINTEGER);
		inst->AddLocal(&Handler_7D4600, tEntity);
		inst->AddLocal(&Handler_7D4600, tTRUTH);
		inst->AddLocal(&Handler_7D4600, (DataType*)GlobalScriptsArray[189]);
		inst->AddLocal(&Handler_7D4600, tINTEGER);
		inst->AddLocal(&Handler_7D4600, tINTEGER);
		inst->AddLocal(&Handler_7D4600, tEntity);
		inst->AddLocal(&Handler_7D4600, tTRUTH);
		inst->AddLocal(&Handler_7D4600, tVECTOR);
		inst->AddLocal(&Handler_7D4600, tVECTOR);
		inst->AddLocal(&Handler_7D4600, tNUMBER);
		inst->AddLocal(&Handler_7D4600, tVECTOR);

		inst->AddLocal(&Handler_7D6980, tINTEGER);
		inst->AddLocal(&Handler_7D6980, tINTEGER);
		inst->AddLocal(&Handler_7D6980, tINTEGER);
		inst->AddLocal(&Handler_7D6980, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

trafficsystem_admin::Create();
