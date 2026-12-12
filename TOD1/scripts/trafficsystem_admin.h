class trafficsystem_admin : public Scriptbaked
{
public:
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
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (native passes a stack slot it then tests).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (PlausibleNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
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

	//  Purpose: documented no-op stub for the SecuROM VM-thunked
	//  helper @0x7CA3B0 (entry `jmp *0x12AE720` at its start;
	//  plaintext continuation at @0x7CA3C9 reads the last
	//  element of the buf[1] node's params+0x1C list, journals
	//  0x21 and stores its property-0x626 node into params+0x90
	//  under a float compare, writing a 3/temp code to buf[0]).
	//  Behavior past the thunk is not statically recoverable as
	//  a called contract here; derived no-op stub (Lever_Root.h
	//  @13126A0 precedent). Called by Helper_7CA770/@7D0FE0.
	static void Helper_7CA3B0(ScriptThread*, int*)
	{
	}

	//  Purpose: documented no-op stub for the SecuROM VM-thunked
	//  helper @0x7CF4C0 (entry `jmp *0x12AE930`; continuation
	//  @0x7CF4C9 builds a Global[189] struct buffer, reads
	//  property 0x626, journals 8 and polls/AddProps properties
	//  5/8/3 with Helper_7C8120 float chases). Derived no-op
	//  stub (Lever_Root.h precedent). Called by Helper_7D0FE0
	//  and Handler_7D4600 case 9.
	static void Helper_7CF4C0(ScriptThread*, int*)
	{
	}

	//  Purpose: documented no-op stub for the SecuROM VM-thunked
	//  helper @0x7D0C10 (entry `jmp *0x12AEA38`; continuation
	//  @0x7D0C19 builds a Global[189] struct buffer, reads
	//  property 0x626 (journal 8), then property-8/5 vehicle
	//  chains with AddProp 8). Derived no-op stub (Lever_Root.h
	//  precedent). Called by State_7D2BA0/@7D2DD0 and helpers
	//  @7D3010/@7D3A00/@7D3B70 and Handler_7D4600 case 7.
	static void Helper_7D0C10(ScriptThread*, int*)
	{
	}

	//  Purpose: documented no-op stub for the SecuROM VM-thunked
	//  helper @0x7D1650 (entry `jmp *0x12AEA9C`; the plaintext
	//  continuation runs to @0x7D2BA0 with property-0x626 reads,
	//  journals 8, polls 8/9/0/2, TriggerGlobalScript 0x1DD on
	//  the property-0xF5 node, Helper_7C82C0 calls and
	//  Helper_7CA3B0/@7CA460 result-code reads). Derived no-op
	//  stub (Lever_Root.h precedent). Called by helpers
	//  @7D3010/@7D3B70 and Handler_7D4600 case 8.
	static void Helper_7D1650(ScriptThread*, int*)
	{
	}

	//  Purpose: DOCUMENTED STRUCTURAL SKELETON of script-local
	//  helper @0x7C94B0 (~0xB10 bytes; cdecl (thread, buf),
	//  called by Helper_7D3010). Decoded hook sequence
	//  (objdump): journals 0x21/0x1D/0x1C/0x1D..., reads
	//  property 0x626, journals 8, HasPropertyId (Cache prop),
	//  polls properties 0/2/8, AddProp 9, and a Helper_62E140
	//  disable under Common. The nested vehicle-list element
	//  walk in the middle is not reproduced; this body is a
	//  no-op skeleton (see the per-file report).
	static void Helper_7C94B0(ScriptThread*, int*)
	{
	}

	//  Purpose: DOCUMENTED STRUCTURAL SKELETON of helper
	//  @0x7C9FC0 (~0x230 bytes; called by Helper_7CC980):
	//  property-0x626 read, journals 0x20/0x21 and repeated
	//  journal 8. No-op skeleton body.
	static void Helper_7C9FC0(ScriptThread*, int*)
	{
	}

	//  Purpose: DOCUMENTED STRUCTURAL SKELETON of helper
	//  @0x7CA1F0 (~0x1C0 bytes; called by Helper_7CC980):
	//  property-0x626 read, journals 0x20/0x21 and repeated
	//  journal 8. No-op skeleton body.
	static void Helper_7CA1F0(ScriptThread*, int*)
	{
	}

	//  Purpose: DOCUMENTED STRUCTURAL SKELETON of helper
	//  @0x7CA460 (~0xB0 bytes; plain, called by Helper_7CA770/
	//  @7CC980/@7D1650): reads the first element of the buf[1]
	//  node's params+0x1C list, property 0x626 (journal 0x21)
	//  into params+0x90, a float compare against buf[1]
	//  params+0x0C * [0x9BBEC8] + node params+0x20, and writes
	//  a 3/temp code to buf[0]. No-op skeleton body.
	static void Helper_7CA460(ScriptThread*, int*)
	{
	}

	//  Purpose: DOCUMENTED STRUCTURAL SKELETON of helper
	//  @0x7CA510 (~0x260 bytes; called by State_7D0400 with
	//  buf = {args[0], args[1]}): property-0x626 read (journal
	//  0x21), journal 8, poll 8 then poll 0xB on the
	//  property-0x626 node with AddProp 8. No-op skeleton body.
	static void Helper_7CA510(ScriptThread*, int*)
	{
	}

	//  Purpose: DOCUMENTED STRUCTURAL SKELETON of helper
	//  @0x7CA770 (~0x2210 bytes; called by Helper_7D0FE0):
	//  property-0x626 reads (journal 8), GetWorldPos/
	//  GetWorldOrient pairs, poll 0xA, journals 0x25, and
	//  Helper_7CA3B0/@7CA460 result-code reads. No-op skeleton.
	static void Helper_7CA770(ScriptThread*, int*)
	{
	}

	//  Purpose: DOCUMENTED STRUCTURAL SKELETON of helper
	//  @0x7CC980 (~0x2B40 bytes; called by Handler_7D4600
	//  cases 10/21): property-0x626 reads (journal 8),
	//  GetWorldPos/GetWorldOrient pairs, poll 0xA/0,
	//  property-0xF5 read with TriggerGlobalScript 0x1DD, and
	//  Helper_7C9FC0/@7CA1F0 calls. No-op skeleton body.
	static void Helper_7CC980(ScriptThread*, int*)
	{
	}

	//  Purpose: DOCUMENTED STRUCTURAL SKELETON of helper
	//  @0x7CF980 (~0x630 bytes; called by Helper_7D0440/
	//  @7D0FE0): property-0x626 read (journal 8) and polls
	//  9/8/7/0xA/2 in sequence. No-op skeleton body.
	static void Helper_7CF980(ScriptThread*, int*)
	{
	}

	//  Purpose: DOCUMENTED STRUCTURAL SKELETON of helper
	//  @0x7CFFB0 (~0x430 bytes; called by State_7D03E0 with
	//  (thread, 0)): repeated poll 5, Helper_62E140 disables,
	//  TriggerGlobalScript 0x2AB, SendScript -10 (@869E60),
	//  AddProp 0xB. No-op skeleton body.
	static void Helper_7CFFB0(ScriptThread*, int*)
	{
	}

	//  Purpose: DOCUMENTED STRUCTURAL SKELETON of helper
	//  @0x7D0440 (~0x7D0 bytes; called by Helper_7D3B70):
	//  property-0x626 reads, polls 8/0/2, HasPropertyId,
	//  Helper_7CF980 call and journal 8 tail. No-op skeleton.
	static void Helper_7D0440(ScriptThread*, int*)
	{
	}

	//  Purpose: DOCUMENTED STRUCTURAL SKELETON of helper
	//  @0x7D0FE0 (~0x1BC0 bytes; called by helpers @7D3010/
	//  @7D3A00/@7D3B70): property-0x626 reads, journals
	//  8/0x1E/9/0xA, Helper_7CF4C0 and Helper_7CA770 calls,
	//  VmCall_7D1650 result reads. No-op skeleton body.
	static void Helper_7D0FE0(ScriptThread*, int*)
	{
	}

	//  Purpose: DOCUMENTED STRUCTURAL SKELETON of helper
	//  @0x7D3010 (~0x9F0 bytes; cdecl (thread, buf) with
	//  buf[0] a 0/1 flag; called by State_7D4050 phase 4 with
	//  {0} and by Handler_7D4600 with {1}): journals 1,
	//  Helper_7C94B0 call, AddProp 9/3 on property-0x626 nodes,
	//  SetPos, GetWorldPos pair, Helper_62E140/62E110 pair
	//  calls, polls 8/1, TriggerGlobalScript 0x2A9/0x2AA and
	//  VmCall_7D1650. No-op skeleton body.
	static void Helper_7D3010(ScriptThread*, int*)
	{
	}

	//  Purpose: DOCUMENTED STRUCTURAL SKELETON of helper
	//  @0x7D3A00 (~0x170 bytes; no direct caller in the
	//  unpacked text): property-0x626 read (journal 8 x2),
	//  then VmCall_7D0C10 and Helper_7D0FE0 calls. Kept decoded
	//  for completeness; no-op skeleton body.
	static void Helper_7D3A00(ScriptThread*, int*)
	{
	}

	//  Purpose: DOCUMENTED STRUCTURAL SKELETON of helper
	//  @0x7D3B70 (~0x4E0 bytes; cdecl (thread, buf) with
	//  buf[1] an input node and buf[0] written on return;
	//  called by State_7D6A40 and Handler_7D4600 case 19):
	//  property-0x626 reads, Helper_7D0440/VmCall_7D0C10/
	//  Helper_7D0FE0 calls, AddProp 5/9, setter 0x658,
	//  TriggerGlobalScript 0x1DD on property-0xF5 node, and
	//  repeated poll 5 with Helper_62E140 disables. No-op
	//  skeleton body (callers read buf[0], left untouched).
	static void Helper_7D3B70(ScriptThread*, int*)
	{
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
