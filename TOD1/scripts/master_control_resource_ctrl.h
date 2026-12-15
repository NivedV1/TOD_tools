// master_control_resource_ctrl script class.
//
// Native ctor 0x760450 in the unpacked EXE (objdump: the
// "master_control_resource_ctrl" string at 0x9C6E64 is pushed at
// 0x76047B and Scriptbaked ctor 0x48A530 is called at 0x760482 with
// ("master_control_resource_ctrl" @0x9C6E64, "Node" @0x9BDE64, 0, 1),
// i.e. ("master_control_resource_ctrl", "Node", false, true) as
// below; field_60 is stored at 0x76049B: movl $0x75ED50,0x60(%esi)).
// Then 8 AddMember calls (0x48AF10; order/defaults verified against
// the ctor push triples and unchanged: 0xC7E/0x940 default "false"
// (@0x9B36E4), 0xA13/0xA83/0x8E2/0xC7F/0xC80 null, 0xC75 default
// "true" (@0x9B36D4)), 18 AddMethod calls (0x48A690; push order per
// triple is state, thread, id -- port AddMethod(id, thread, state))
// and 13 AddLocal calls (0x48A700; push order is type, proc). Local
// types are the DataType* globals the ctor loads: [0xA3CEB8]=tINTEGER,
// [0xA3CEC4]=tTRUTH, [0xA3CEE0]=tEntity, [0xA3BBA0]=
// GlobalScriptsArray[255] ("s_genericres", ScriptDatabase.cpp).
//
// Dispatched from init_cache Handler_713440 case 6 via
// DispatchNeg869E60(MasterControl params[0x40], -15): negative ids
// map to method-list index -2-id (ScriptDatabase.cpp _48A7E0), so
// index 13 (id 0x3CA, thread Proc_75F2C0, state State_75F680) is the
// priority state and is ported below.
//
// Ported below: Proc_75ED50 (field_60 park handler), the thread
// handler Proc_75F2C0 with its helpers Helper_75E9E0/Helper_75E6B0
// (Helper_75E6B0's real body sits at its former SecuROM-thunk VA in
// TOD-GOG.exe), and the clean states State_75EDD0, State_75F650,
// State_75F680 (priority) and State_75F750. Every other
// handler/body is an env-gated
// (TOD_SCRIPT_TRACE) stub preserving native registration order and
// dispatch shape -- thread handlers pop their own frame, state
// bodies run the native DecreaseStateMessageCount (0x48CD50) tail --
// so a dispatched thread deterministically unwinds instead of
// executing unported gameplay logic. Each stub comment carries its
// native bounds and callee census. Stubbed native addresses are kept
// in the function names for follow-up ports. Native code
// dereferences the current node and params unchecked; null guards
// here are port-side.

class master_control_resource_ctrl : public Scriptbaked
{
public:
	static void Trace(const char* label)
	{
		static int logged = 0;
		static const bool enabled = std::getenv("TOD_SCRIPT_TRACE") != nullptr;
		if (enabled && logged < 400)
		{
			++logged;
			LogDump::LogA((char*)label);
		}
	}

	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}

	// Native 0x75ED50 (field_60; thread handler for methods
	// 0x13A/0x13C/0x1D7, AddLocal x6), 0x75ED50-0x75EDC9 ret, int3
	// pad to 0x75EDD0; no jump table (cmp/dec chain on
	// [thread+0x40]+8 state).
	// state 0: AdjustStackSize(6) (0x48E6A0), then park.
	// states 1/2: saved-callstack gate index 2 (0x48E8F0);
	//   -1 -> pop tail, 1 -> return, else park.
	// any other state: pop tail. Pop tail @0x75ED82: StackSize -= 6
	//   ([thread+0x34] addw $-6, matching the state-0 Adjust(6)),
	//   then PopFromCallstack (0x48E470 tail jmp). Park @0x75ED99:
	//   state=1, clear SleepRealTime/set Sleeping, deadline -1 at
	//   [thread+0x2c] (native also calls GetSceneTime 0x48CD00 when
	//   bit 25 was clear and discards the result; omitted here, as
	//   in master_control Proc_72BCE0).
	static void Proc_75ED50(ScriptThread* t)
	{
		Trace("[master_control_resource_ctrl] thread 0x75ED50\n");
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 6; ++i)
				t->DecrementStackSize();
			t->PopFromCallstack();
		};
		if (state == 0)
		{
			t->AdjustStackSize(6);
		}
		else if (state == 1 || state == 2)
		{
			if (t->HasSavedCallStack())
			{
				const int result = t->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			popTail();
			return;
		}
		t->SetCurrentStackState(1);
		t->MarkSleepingNoFrameWait();
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first. Used throughout Helper_75E9E0/Helper_75E6B0.
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: read one script-entity property word (@0x86A6A0
	//  GetScriptEntityPropertyValue) on a node; out zeroed first.
	static void GetProp_86A6A0(Node* node, const int propertyId, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}

	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset (Cache/Common walks in the helpers below).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: disable-flag helper @0x62E140 (per-file copy;
	//  HUD_mission precedent): node = CurrentScriptNode (callers
	//  set it to CommonScriptNode first); bail when target ==
	//  node params+0x84, params+0x88 != 0, or target == 0; else
	//  set the Disable bit on target->m_Flags.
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

	//  Purpose: recursive layer-flag helper @0x62F020 (per-file
	//  copy; character_player_ai precedent): walk the node's
	//  child list (m_FirstChild/m_NextSibling), resetting
	//  CurrentScriptNode to the entry node before each recursive
	//  call and bailing when the thread gains a saved callstack;
	//  finally clear bits 24/25 of the thread-flags word reached
	//  via node->m_ScriptData->m_ScriptThread on the original node.
	static void Helper_62F020(ScriptThread* thread, int* slot)
	{
		if (!thread || !slot)
			return;
		Node* const savedNode = ScriptThread::CurrentScriptNode;
		Node* const node = (Node*)(uintptr_t)(uint32_t)*slot;
		Node* child = node ? node->m_FirstChild : nullptr;
		while (child)
		{
			ScriptThread::CurrentScriptNode = savedNode;
			int childSlot = (int)(uintptr_t)child;
			Helper_62F020(thread, &childSlot);
			if (thread->HasSavedCallStack())
				return;
			child = child->m_NextSibling;
		}
		if (node && node->m_ScriptData && node->m_ScriptData->m_ScriptThread)
		{
			uint32_t* const flagWord = (uint32_t*)((char*)node->m_ScriptData->m_ScriptThread + 0x34);
			*flagWord &= 0xf3ffffff;
		}
	}

	//  Purpose: allocate a zeroed s_genericres struct buffer
	//  (GlobalScriptsArray[255]; StructType::ReturnNew @0x87AE70
	//  modelling, damage_ctrl Struct273New precedent): heap
	//  uint32_t[Size] zeroed, its pointer stored in the slot.
	static void GenericRes255New(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[255];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		slot = (int)(uintptr_t)buf;
	}

	//  Purpose: paired delete for GenericRes255New (native
	//  StructType::Delete @0x87AE10 on the slot buffer).
	static void GenericRes255Delete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (buf)
			delete[] buf;
		slot = 0;
	}

	//  Purpose: raw list-word read used by Proc_75F2C0's nested
	//  list walks (native transliteration, database_mission_
	//  specific List403Elems precedent): read the word at
	//  (address + byteOffset) when the address looks like a live
	//  heap pointer; 0 otherwise (port-side guard).
	static uint32_t RawWordAt(const uint32_t address, const int byteOffset)
	{
		if (address < 0x1000000)
			return 0;
		return *(const uint32_t*)(uintptr_t)(address + (uint32_t)byteOffset);
	}

	//  Purpose: element scale (word count) of a list type at
	//  +0x24, as native reads it for the [403]/[336] walks.
	static int32_t ListScale24(DataType* type)
	{
		return type ? *(const int32_t*)((const char*)type + 0x24) : 0;
	}

	//  Purpose: outer element handle of the GlobalScriptsArray
	//  [403] list(list(s_genericres)) word (node params+0x14) at
	//  index: [[listWord+4]+4 + scale403*index*4]. 0 on a broken
	//  chain (port-side guard).
	static uint32_t List403ElemWord(const uint32_t listWord, const int index)
	{
		const int32_t scale = ListScale24((DataType*)GlobalScriptsArray[403]);
		const uint32_t mid = RawWordAt(listWord, 4);
		const uint32_t base = RawWordAt(mid, 4);
		if (base < 0x1000000)
			return 0;
		return *(const uint32_t*)(uintptr_t)(base + 4 * (uint32_t)scale * (uint32_t)index);
	}

	//  Purpose: element count of a [403] list word:
	//  (*(listWord+8)) / scale403 (native idiv at 0x75F447).
	static int List403Count(const uint32_t listWord)
	{
		const int32_t scale = ListScale24((DataType*)GlobalScriptsArray[403]);
		if (!scale || listWord < 0x1000000)
			return 0;
		return (int)(RawWordAt(listWord, 8) / (uint32_t)scale);
	}

	//  Purpose: element count of one inner [336]
	//  list(s_genericres) handle: (*(elem+8)) / scale336
	//  (native idiv at 0x75F487).
	static int List336Count(const uint32_t elemWord)
	{
		const int32_t scale = ListScale24((DataType*)GlobalScriptsArray[336]);
		if (!scale || elemWord < 0x1000000)
			return 0;
		return (int)(RawWordAt(elemWord, 8) / (uint32_t)scale);
	}

	//  Purpose: first word of the s_genericres element at
	//  (outer index, inner index) of the [403] list word:
	//  inner base = [[elem403+4]+4 + scale336*inner*4], then
	//  [innerBase] (native at 0x75F373-0x75F38B). 0 on a broken
	//  chain (port-side guard).
	static uint32_t List336FirstWord(const uint32_t listWord, const int outerIndex, const int innerIndex)
	{
		const uint32_t elem403 = List403ElemWord(listWord, outerIndex);
		const int32_t scale = ListScale24((DataType*)GlobalScriptsArray[336]);
		const uint32_t mid = RawWordAt(elem403, 4);
		const uint32_t base = RawWordAt(mid, 4);
		if (base < 0x1000000)
			return 0;
		const uint32_t elemPtr = *(const uint32_t*)(uintptr_t)(base + 4 * (uint32_t)scale * (uint32_t)innerIndex);
		return RawWordAt(elemPtr, 0);
	}

	//  Purpose: post-load registration pass for one resource
	//  element node (@0x75E6B0-0x75E862 ret, int3 pad to 0x75E870;
	//  in TOD-GOG.exe the real body sits at this VA where the old
	//  RELOADED dump carried a SecuROM jmp *[0x12B0914] thunk).
	//  Called by Helper_75E9E0 (twice: the prop5==0/propC==1 fast
	//  path and the LOD-distance path) after its poll cascade, and
	//  by State_75F6B0. Operates on the node word in *slotPtr:
	//  journals marker 2 on the entry CurrentScriptNode, clears
	//  then (when the chain of saved-callstack gates stays clear)
	//  sets its params+0x0C (0 on entry, 1 at the end); when the
	//  node's poll5 word is non-zero, zeroes its properties
	//  0x280 (setter) and 3/5/0xC (AddScriptProperty @0x869EA0)
	//  and 0x282 (setter), fires global script 0x164 on it, runs
	//  Helper_62E140 on it under CommonScriptNode, sends -7 to
	//  the Cache params+0x26C node, and re-journals marker 2.
	static void Helper_75E6B0(ScriptThread* t, uint32_t* slotPtr)
	{
		if (!slotPtr)
			return;
		Node* const entryNode = ScriptThread::CurrentScriptNode;
		Node* const node = (Node*)(uintptr_t)*slotPtr;
		if (!node)
			return;

		if (entryNode)
			entryNode->_86B4B0(2);
		SetParamWord(entryNode, 0xC, 0);

		uint32_t pollWord = 0;
		uint32_t propWord = 0;
		GetProp_86A6A0(node, 0x282, propWord);
		PollWord_869E80(node, 5, pollWord);
		if (pollWord != 0)
		{
			uint32_t zero = 0;
			PollWord_869E80(node, 5, pollWord);
			GetProp_86A6A0(node, 0x282, propWord);
			PollWord_869E80(node, 5, pollWord);
			GetProp_86A6A0(node, 0x280, propWord);
			PollWord_869E80(node, 5, pollWord);
			if (node)
				node->CallPropertySetter(0x280, &zero);
			PollWord_869E80(node, 5, pollWord);
			zero = 0;
			if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
				node->AddScriptProperty(3, &zero);
			zero = 0;
			if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
				node->AddScriptProperty(5, &zero);
		}

		uint32_t pollC = 0;
		PollWord_869E80(node, 0xC, pollC);
		uint32_t zero = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(0xC, &zero);
		zero = 0;
		if (node)
			node->CallPropertySetter(0x282, &zero);
		zero = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(5, &zero);
		if (node)
			node->TriggerGlobalScript(0x164, nullptr);

		if (t && !t->HasCallStackRef())
		{
			int tmpWord = (int)*slotPtr;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &tmpWord);
			if (!t->HasCallStackRef())
			{
				SendScript869E60(ParamNode(CacheScriptNode, 0x26C), -7, nullptr);
				if (!t->HasCallStackRef())
				{
					if (entryNode)
						entryNode->_86B4B0(2);
					SetParamWord(entryNode, 0xC, 1);
				}
			}
		}
	}

	//  Purpose: per-element resource dispatch (@0x75E9E0-0x75ED49
	//  ret, int3 pad to 0x75ED50). Called from Proc_75F2C0's inner
	//  loop with CurrentScriptNode = the outer node and *slotPtr =
	//  the inner s_genericres element's first word (a node word).
	//  Polls properties 5/0xC/0x282 on that node: the fast path
	//  (poll5==0, prop0xC==1, prop0x282==0) zeroes 0x282 (setter),
	//  fires global script 0x164, and hands off to Helper_75E6B0
	//  under the entry CurrentScriptNode. Otherwise: bail when
	//  poll0xB==6 and the node word equals the Cache params+0x258
	//  node's params+0x24 word; run Helper_62F020 on it under
	//  CommonScriptNode when IsSuspended (@0x88E430), bail on a
	//  gained callstack ref; ForceLodCalculation (@0x88D0F0); match
	//  short-circuit when the node word equals that Cache+0x24
	//  word, its poll5 chain agrees, or the Cache+0x258 node's
	//  property 0x6BB (@0x86A6A0) equals Common params+0x84 (with
	//  poll0==10/poll1==1); then, when GetTraverseDistance
	//  (@0x75E510) < GetLodDistance (@0x493F70) and unmatched:
	//  prop0xC==1 fires global script 0x2AB (when poll5 != 0),
	//  zeroes 0x282, and hands off to Helper_75E6B0; else zeroes
	//  0x282, runs Helper_62E140 under CommonScriptNode, and
	//  sends -7 to the Cache params+0x26C node. Every segment
	//  bails on a gained saved-callstack ref ([thread+0x3C]).
	static void Helper_75E9E0(ScriptThread* t, uint32_t* slotPtr)
	{
		if (!t || !slotPtr)
			return;
		Node* const entryNode = ScriptThread::CurrentScriptNode;
		Node* const node = (Node*)(uintptr_t)*slotPtr;

		uint32_t poll5 = 0;
		uint32_t pollC = 0;
		uint32_t prop282 = 0;
		PollWord_869E80(node, 5, poll5);
		PollWord_869E80(node, 0xC, pollC);
		GetProp_86A6A0(node, 0x282, prop282);

		if (poll5 == 0 && pollC == 1 && prop282 == 0)
		{
			uint32_t zero = 0;
			if (node)
				node->CallPropertySetter(0x282, &zero);
			if (node)
				node->TriggerGlobalScript(0x164, nullptr);
			if (!t->HasCallStackRef())
			{
				uint32_t tmpWord = *slotPtr;
				ScriptThread::CurrentScriptNode = entryNode;
				Helper_75E6B0(t, &tmpWord);
			}
			return;
		}

		uint32_t pollB = 0;
		PollWord_869E80(node, 0xB, pollB);
		Node* const cache258Node = ParamNode(CacheScriptNode, 0x258);
		const uint32_t cache24Word = cache258Node ? ParamWord(cache258Node, 0x24) : 0;
		if (pollB == 6 && *slotPtr == cache24Word)
			return;

		bool suspended = false;
		if (node)
			node->IsSuspended(&suspended);
		if (suspended)
		{
			int tmpWord = (int)*slotPtr;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62F020(t, &tmpWord);
			if (t->HasCallStackRef())
				return;
		}

		if (node)
			node->ForceLodCalculation();
		if (t->HasCallStackRef())
			return;

		bool matched = (*slotPtr == cache24Word);
		Node* const cache24Node = (Node*)(uintptr_t)cache24Word;
		if (cache24Word != 0)
		{
			uint32_t tmpA = 0;
			uint32_t tmpB = 0;
			PollWord_869E80(cache24Node, 5, tmpA);
			PollWord_869E80(cache24Node, 5, tmpB);
			if (tmpB != 0)
			{
				uint32_t tmpC = 0;
				uint32_t tmpD = 0;
				PollWord_869E80(cache24Node, 5, tmpC);
				PollWord_869E80(cache24Node, 5, tmpD);
				if (*slotPtr == tmpD)
					matched = true;
			}
		}

		uint32_t poll0 = 0;
		PollWord_869E80(node, 0, poll0);
		if (poll0 == 10)
		{
			uint32_t poll1 = 0;
			PollWord_869E80(node, 1, poll1);
			if (poll1 == 1)
			{
				uint32_t poll7 = 0;
				PollWord_869E80(node, 7, poll7);
				uint32_t prop6BB = 0;
				GetProp_86A6A0(cache258Node, 0x6BB, prop6BB);
				if (prop6BB == ParamWord(CommonScriptNode, 0x84))
					matched = true;
			}
		}

		if (!node)
			return;
		if (node->GetTraverseDistance() < node->GetLodDistance() && !matched)
		{
			uint32_t pollC2 = 0;
			uint32_t prop282b = 0;
			PollWord_869E80(node, 0xC, pollC2);
			GetProp_86A6A0(node, 0x282, prop282b);
			if (pollC2 != 0 || prop282b != 0)
			{
				uint32_t pollC3 = 0;
				PollWord_869E80(node, 0xC, pollC3);
				if (pollC3 == 1)
				{
					uint32_t poll5b = 0;
					PollWord_869E80(node, 5, poll5b);
					if (poll5b != 0)
					{
						PollWord_869E80(node, 5, poll5b);
						node->TriggerGlobalScript(0x2AB, nullptr);
						if (t->HasCallStackRef())
							return;
					}
					uint32_t zero = 0;
					node->CallPropertySetter(0x282, &zero);
					uint32_t tmpWord = *slotPtr;
					ScriptThread::CurrentScriptNode = entryNode;
					Helper_75E6B0(t, &tmpWord);
					return;
				}

				uint32_t zero = 0;
				node->CallPropertySetter(0x282, &zero);
				int tmpWord = (int)*slotPtr;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(t, &tmpWord);
				if (!t->HasCallStackRef())
					SendScript869E60(ParamNode(CacheScriptNode, 0x26C), -7, nullptr);
			}
		}
	}

	//  Purpose: resource-list sweep thread handler (@0x75F2C0-
	//  0x75F511, pop tail jmp 0x48E470; jump table @0x75F518 states
	//  0..7 -> 75F2F4,75F321,75F321,75F3A5,75F3E9,75F3E9,75F40C,
	//  75F40C; int3 pad to 0x75F540). Field-60-style handler for
	//  the 15 methods sharing it: state 0 AdjustStackSize(7)
	//  (0x48E6A0) + StructType ReturnNew (0x87AE70) for the slot-3
	//  s_genericres local (GlobalScriptsArray[255]), then falls
	//  into the outer loop head. States 1/2 gate pop(2) (0x48E8F0)
	//  then the inner body (GetScene @0x88C570 mode word +0x5C==2
	//  -> state=1 frame-wait tail; else _86B4B0(4) journal, decode
	//  the [403]/[336] element at slots 5/6, Helper_75E9E0 with
	//  CurrentScriptNode = the outer node), falling through to
	//  the state-3 gate. State 3 gate pop(3) -> state=4 +
	//  frame-wait tail. States 4/5 gate pop(5), slot6++, inner
	//  count check. States 6/7 gate pop(7), outer loop head.
	//  Outer/inner counts are raw [type+0x24] divides on the
	//  node's params+0x14 list word; each loop head journals
	//  _86B4B0(4) before its count compare. Frame-wait tails set
	//  m_WaitForFrame ([thread+0x30]) to Scene::TotalFrames+1
	//  (@0xA3DCE4) or Scene::NewFrameNumber+1 (@0xA3DCE0) by the
	//  SceneTimeSynced bit (0x10000000). Pop tail @0x75F4F6:
	//  struct Delete (0x87AE10) on slot 3, StackSize -= 7, then
	//  PopFromCallstack.
	static void Proc_75F2C0(ScriptThread* t)
	{
		Trace("[master_control_resource_ctrl] thread 0x75F2C0\n");
		if (!t || !t->GetCurrentStackElement())
			return;

		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();

		auto popTail = [&]() {
			GenericRes255Delete(t->CurrentLocalSlot(3));
			for (int i = 0; i < 7; ++i)
				t->DecrementStackSize();
			t->PopFromCallstack();
		};
		//  Returns -1 when the native gate pops the frame (-1 ->
		//  pop tail), 1 when it returns plain (caller returns),
		//  0 to fall through.
		auto gatePop = [&](const int stackIndex) -> int {
			if (!t->HasSavedCallStack())
				return 0;
			const int result = t->PopFromStackAndSetCurrent(stackIndex);
			if (result == -1)
			{
				popTail();
				return -1;
			}
			if (result == 1)
				return 1;
			return 0;
		};
		auto frameWaitPark = [&](const int newState) {
			t->SetCurrentStackState(newState);
			t->SetFrameWait(t->IsSceneTimeSynced() ? Scene::TotalFrames + 1 : Scene::NewFrameNumber + 1);
		};
		auto sceneMode2 = [&]() -> bool {
			Entity* const scene = node ? node->GetScene() : nullptr;
			return scene && *(const uint32_t*)((const char*)scene + 0x5C) == 2;
		};

		switch (state)
		{
		case 0:
			t->AdjustStackSize(7);
			GenericRes255New(t->CurrentLocalSlot(3));
			goto OuterInit;
		case 1:
		case 2:
			if (gatePop(2) != 0)
				return;
			goto InnerBody;
		case 3:
			goto State3Gate;
		case 4:
		case 5:
			if (gatePop(5) != 0)
				return;
			t->CurrentLocalSlot(6)++;
			goto InnerCheck;
		case 6:
		case 7:
			if (gatePop(7) != 0)
				return;
			goto OuterInit;
		default:
			popTail();
			return;
		}

	InnerBody:
		if (sceneMode2())
		{
			frameWaitPark(1);
			return;
		}
		if (node)
			node->_86B4B0(4);
		{
			const uint32_t listWord = ParamWord(node, 0x14);
			uint32_t elemWord = List336FirstWord(listWord, t->CurrentLocalSlot(5), t->CurrentLocalSlot(6));
			ScriptThread::CurrentScriptNode = node;
			Helper_75E9E0(t, &elemWord);
		}

	State3Gate:
		if (gatePop(3) != 0)
			return;
		frameWaitPark(4);
		return;

	OuterInit:
		t->CurrentLocalSlot(5) = 0;
	OuterLoop:
		if (node)
			node->_86B4B0(4);
		if (t->CurrentLocalSlot(5) > List403Count(ParamWord(node, 0x14)) - 1)
		{
			frameWaitPark(6);
			return;
		}
		t->CurrentLocalSlot(6) = 0;
	InnerCheck:
		if (node)
			node->_86B4B0(4);
		if (t->CurrentLocalSlot(6) <= List336Count(List403ElemWord(ParamWord(node, 0x14), t->CurrentLocalSlot(5))) - 1)
			goto InnerBody;
		t->CurrentLocalSlot(5)++;
		goto OuterLoop;
	}

	// Native 0x75EDD0 (method id 0x13C, thread Proc_75ED50),
	// 0x75EDD0-0x75EE21 ret, int3 pad to 0x75EE30. Callees:
	// ClearNodePairIfTaggedForUnload (0x629490), _86B4B0 (0x86B4B0),
	// DecreaseStateMessageCount (0x48CD50 call). Logic: pair[1] =
	// CurrentScriptNode params[0x10] word; CurrentScriptNode set to
	// CommonScriptNode ([0xA3B590]) for the helper call and left
	// there on return (native side effect, mirrored); the helper
	// writes pair[0] = pair[1] node or null when tagged for unload;
	// then the original node _86B4B0(3), params[0x10] = pair[0]
	// word, Decrease tail.
	static void State_75EDD0(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75EDD0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t pair[2] = { 0, ParamWord(node, 0x10) };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(t, pair);
		if (node)
			node->_86B4B0(3);
		SetParamWord(node, 0x10, pair[0]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F650 (method id 0x1A0, thread Proc_75F2C0),
	// 0x75F650-0x75F67A (tail jmp 0x48CD50), int3 pad to 0x75F680.
	// Callees: TriggerGlobalScript (0x86A340), Decrease tail. If
	// *(int*)args == 0x11: CurrentScriptNode
	// TriggerGlobalScript(0x28E, {0}); then the tail.
	static void State_75F650(ScriptThread* t, void* args)
	{
		Trace("[master_control_resource_ctrl] state 0x75F650\n");
		if (args && *reinterpret_cast<const int32_t*>(args) == 0x11)
		{
			uint32_t buf[1] = { 0 };
			if (Node* const node = ScriptThread::CurrentScriptNode)
				node->TriggerGlobalScript(0x28e, buf);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F680 (method id 0x3CA, thread Proc_75F2C0; index 13,
	// the -15 dispatch target from init_cache), 0x75F680-0x75F69D
	// (tail jmp 0x48CD50), int3 pad to 0x75F6B0. Callees: _86B4B0
	// (0x86B4B0), Decrease tail. Logic: CurrentScriptNode
	// _86B4B0(0); its params word at byte 0x04 = 1
	// (movl $1,0x4(%esi), esi = node params); then the tail.
	static void State_75F680(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F680\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0x4, 1);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F750 (method id 0x3CC, thread Proc_75F2C0),
	// 0x75F750-0x75F767 (tail jmp 0x48CD50), int3 pad to 0x75F770.
	// No callees besides the tail: local slot 1
	// ([[thread+8]+4] + CurrentLocalOffset*4 + 4) = 0, then tail.
	static void State_75F750(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F750\n");
		if (t)
		{
			t->CurrentLocalSlot(1) = 0;
			t->DecreaseStateMessageCount();
		}
	}

	// Native 0x760330 (method id 0x13A, thread Proc_75ED50),
	// 0x760330-0x7603A7 (tail jmp 0x48CD50), int3 pad to 0x7603B0:
	// SKIPPED. Calls script-local helper 0x760170 (thread, &out)
	// (0x760170-0x760326 ret, pad 0x760330; callees: 0x4C8A50 x1,
	// _86B4B0 x6, vtable+0x44 PerformOperation x7, 0x8718D0 x1).
	// out != 0 -> StoreMethodInformation via 0x48CE10 phase-0
	// wrapper (Proc_75ED50, 0, Proc_75F2C0, CurrentScriptNode,
	// [0xA3BDC0]); else slot 0 = 0, node _86B4B0(7), params[0x20] = 0.
	// Stub runs the native DecreaseStateMessageCount tail.
	static void State_760330(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x760330 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7603B0 (method id 0x15D, thread Proc_75F2C0),
	// 0x7603B0-0x7603DF (tail jmp 0x48CD50), int3 pad to 0x7603F0:
	// SKIPPED. If CurrentScriptNode params[0x04] word != 0, straight
	// to the tail; else calls script-local helper 0x75FC80
	// (thread, {args[0], ..}) (0x75FC80-0x75FF59 ret, pad 0x75FF60;
	// callees: StructType ReturnNew/Delete/Clone 0x87AE70/0x87AE10/
	// 0x87AD80 on GlobalScriptsArray[255] s_genericres x6,
	// HasPropertyId 0x86A130 x2, polls 0x869E80 x3, setter 0x86A6C0,
	// _86B4B0 x3, sends 0x869E60 x2). Stub runs the native tail.
	static void State_7603B0(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x7603B0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F700 (method id 0x186, thread Proc_75F2C0),
	// 0x75F700-0x75F73F (tail jmp 0x48CD50), int3 pad to 0x75F750:
	// SKIPPED. Calls helper 0x75E870 (thread, {args[0], ..}) whose
	// entry is jmp *[0x12AF728] -- a .securom VM thunk; then, when
	// the thread has no saved callstack ([thread+0x3C] == 0), local
	// slot 1 = 0; tail. Stub runs the native tail.
	static void State_75F700(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F700 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75EE30 (method id 0x1D7, thread Proc_75ED50),
	// 0x75EE30-0x75F2BB ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x75F2C0: SKIPPED. Large (~316 insn) contact-scan
	// state. Callees (all known repo idioms, body not ported here):
	// _86B4B0 x11, Node::Contacts (0x88CD30) x3, GetContactNode
	// (0x88CED0), ResolveObject (0x88D080), HasPropertyId (0x86A130),
	// GetEntityPropertyValue (0x869E80) x6, Helper_62E140 (disable
	// bit). Stub runs the native DecreaseStateMessageCount tail.
	static void State_75EE30(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75EE30 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F5E0 (method id 0x279, thread Proc_75F2C0),
	// 0x75F5E0-0x75F645 (tail jmp 0x48CD50), int3 pad to 0x75F650:
	// SKIPPED. slot 0 = CurrentScriptNode raw [node+0x44] word;
	// zero -> args[0] = 0 tail; else poll property 5 (0x869E80
	// GetEntityPropertyValue) == args[1] -> args[0] = slot node,
	// else step slot = [slot node+0x34] raw and repeat. The
	// +0x44/+0x34 native Node fields are not mapped in the port
	// layout, so the chain walk is not reproduced. Stub runs the
	// native tail.
	static void State_75F5E0(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F5E0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F540 (method id 0x28E, thread Proc_75F2C0),
	// 0x75F540-0x75F5D3 ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x75F5E0: SKIPPED. CurrentScriptNode _86B4B0(1);
	// its params[0x08] = args[0]; slot 0 = raw [node+0x44] word;
	// while slot != 0: slot TriggerGlobalScript(0x28E, {args[0]}),
	// bail to tail if the thread gained a saved callstack, else
	// slot = [slot node+0x34] raw. Raw chain offsets unmapped (see
	// State_75F5E0). Stub runs the native tail.
	static void State_75F540(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F540 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F6B0 (method id 0x2AC, thread Proc_75F2C0),
	// 0x75F6B0-0x75F6EE (tail jmp 0x48CD50), int3 pad to 0x75F700:
	// SKIPPED. slot 1 = 0; CurrentScriptNode preserved; calls
	// helper 0x75E6B0 (thread, {args[0], ..}) whose entry is
	// jmp *[0x12B0914] -- a .securom VM thunk; then tail. Stub runs
	// the native tail.
	static void State_75F6B0(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F6B0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F9F0 (method id 0x2BD, thread Proc_75F2C0),
	// 0x75F9F0-0x75FA4E (tail jmp 0x48CD50), int3 pad to 0x75FA60:
	// SKIPPED. slot 0 = raw [CurrentScriptNode+0x44] word; while
	// slot != 0: slot TriggerGlobalScript(0x2BD, nullptr), bail on
	// saved callstack, else slot = [slot node+0x34] raw. Raw chain
	// offsets unmapped. Stub runs the native tail.
	static void State_75F9F0(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F9F0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F8C0 (method id 0x2FF, thread Proc_75F2C0),
	// 0x75F8C0-0x75F928 (tail jmp 0x48CD50), int3 pad to 0x75F930:
	// SKIPPED. slot 0 = raw [CurrentScriptNode+0x44] word; while
	// slot != 0: slot TriggerGlobalScript(0x2FF, {args[0]}), bail on
	// saved callstack, else slot = [slot node+0x34] raw. Raw chain
	// offsets unmapped. Stub runs the native tail.
	static void State_75F8C0(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F8C0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x760420 (method id 0x307, thread Proc_75F2C0),
	// 0x760420-0x760440 (tail jmp 0x48CD50), int3 pad to ctor
	// 0x760450: SKIPPED. Calls helper 0x75FA60 (thread, {args[0], ..})
	// whose entry is jmp *[0x12B0100] -- a .securom VM thunk; then
	// tail. Stub runs the native tail.
	static void State_760420(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x760420 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F930 (method id 0x308, thread Proc_75F2C0),
	// 0x75F930-0x75F962 ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x75F970: SKIPPED. Calls helper 0x75E540
	// (thread, {args[0], args[1]}) whose entry is jmp *[0x12B0238]
	// -- a .securom VM thunk; then the tail call. Stub runs the
	// native tail.
	static void State_75F930(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F930 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7603F0 (method id 0x3CB, thread Proc_75F2C0),
	// 0x7603F0-0x760410 (tail jmp 0x48CD50), int3 pad to 0x760420:
	// SKIPPED. Calls script-local helper 0x75FF60 (thread, {args[0],
	// ..}) (0x75FF60-0x76016C ret, pad 0x760170; callees: 0x4C8A50,
	// HasPropertyId 0x86A130, _86B4B0, polls 0x869E80 x5, ListType
	// Clone 0x8717D0/0x8718D0, setter 0x86A6A0,
	// TriggerGlobalScript 0x86A340, helper 0x62E110, send 0x869E60);
	// then tail. Stub runs the native tail.
	static void State_7603F0(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x7603F0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F770 (method id 0x3CD, thread Proc_75F2C0),
	// 0x75F770-0x75F8B7 ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x75F8C0: SKIPPED. s_genericres list sweep:
	// slot 0 = 0, slot 1 = -1; struct Delete/ReturnNew on slot 3;
	// _86B4B0(4); slot 1++ vs outer count from
	// GlobalScriptsArray[403] list(list(s_genericres)) via raw
	// [type+0x24] divides; inner element Clone (0x87AD80) from
	// [336] list(s_genericres); property 0xC poll == 1 increments
	// slot 0; params[0] = slot 0 word at the end. Needs the
	// list-index/struct-clone modelling pass. Stub runs the tail.
	static void State_75F770(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F770 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x75F970 (method id 0x3CE, thread Proc_75F2C0),
	// 0x75F970-0x75F9E4 (tail jmp 0x48CD50), int3 pad to 0x75F9F0:
	// SKIPPED. slot 0 = raw [CurrentScriptNode+0x44] word; while
	// slot != 0: poll property 5 (0x869E80) == args[0] ->
	// TriggerGlobalScript(0x3C8, nullptr) on the slot node, bail on
	// saved callstack; slot = [slot node+0x34] raw. Raw chain
	// offsets unmapped. Stub runs the native tail.
	static void State_75F970(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F970 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_resource_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x75ED50 at 0x76049B in native ctor 0x760450.
		inst->SetField60(&Proc_75ED50);

		inst->AddMember(0xc7e, (char*)"false", 0);
		inst->AddMember(0x940, (char*)"false", 0);
		inst->AddMember(0xa13, nullptr, 0);
		inst->AddMember(0xa83, nullptr, 0);
		inst->AddMember(0x8e2, nullptr, 0);
		inst->AddMember(0xc7f, nullptr, 0);
		inst->AddMember(0xc80, nullptr, 0);
		inst->AddMember(0xc75, (char*)"true", 0);
		//	Registrations extracted from native ctor 0x760450
		//	(field_60 0x75ED50 above; 18 methods and 13 locals below
		//	in native order). Proc_75ED50 and Proc_75F2C0 are ported
		//	above with their clean paired states (75EDD0/75F650/
		//	75F680/75F750); its remaining paired states are stubs
		//	(see their census comments) preserving registration
		//	indices and dispatch shape. Index 13 (0x3CA/75F680) is
		//	the -15 dispatch target from init_cache and is ported
		//	above.
		inst->AddMethod(0x13a, &Proc_75ED50, &State_760330);
		inst->AddMethod(0x13c, &Proc_75ED50, &State_75EDD0);
		inst->AddMethod(0x15d, &Proc_75F2C0, &State_7603B0);
		inst->AddMethod(0x186, &Proc_75F2C0, &State_75F700);
		inst->AddMethod(0x1a0, &Proc_75F2C0, &State_75F650);
		inst->AddMethod(0x1d7, &Proc_75ED50, &State_75EE30);
		inst->AddMethod(0x279, &Proc_75F2C0, &State_75F5E0);
		inst->AddMethod(0x28e, &Proc_75F2C0, &State_75F540);
		inst->AddMethod(0x2ac, &Proc_75F2C0, &State_75F6B0);
		inst->AddMethod(0x2bd, &Proc_75F2C0, &State_75F9F0);
		inst->AddMethod(0x2ff, &Proc_75F2C0, &State_75F8C0);
		inst->AddMethod(0x307, &Proc_75F2C0, &State_760420);
		inst->AddMethod(0x308, &Proc_75F2C0, &State_75F930);
		inst->AddMethod(0x3ca, &Proc_75F2C0, &State_75F680);
		inst->AddMethod(0x3cb, &Proc_75F2C0, &State_7603F0);
		inst->AddMethod(0x3cc, &Proc_75F2C0, &State_75F750);
		inst->AddMethod(0x3cd, &Proc_75F2C0, &State_75F770);
		inst->AddMethod(0x3ce, &Proc_75F2C0, &State_75F970);

		inst->AddLocal(&Proc_75ED50, tINTEGER);
		inst->AddLocal(&Proc_75ED50, tINTEGER);
		inst->AddLocal(&Proc_75ED50, tINTEGER);
		inst->AddLocal(&Proc_75ED50, tTRUTH);
		inst->AddLocal(&Proc_75ED50, tTRUTH);
		inst->AddLocal(&Proc_75ED50, tEntity);
		inst->AddLocal(&Proc_75F2C0, tEntity);
		inst->AddLocal(&Proc_75F2C0, tINTEGER);
		inst->AddLocal(&Proc_75F2C0, tINTEGER);
		inst->AddLocal(&Proc_75F2C0, (DataType*)GlobalScriptsArray[255]);
		inst->AddLocal(&Proc_75F2C0, tINTEGER);
		inst->AddLocal(&Proc_75F2C0, tINTEGER);
		inst->AddLocal(&Proc_75F2C0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

master_control_resource_ctrl::Create();
