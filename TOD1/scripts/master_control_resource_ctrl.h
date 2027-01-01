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
// State_75F680 (priority) and State_75F750. The remaining paired
// states are ported too (State_760330 with Helper_760170,
// State_75F700 with Helper_75E870, State_75EE30, State_75F5E0,
// State_75F540, State_75F6B0, State_75F9F0, State_75F8C0,
// State_760420 with Helper_75FA60, State_75F930 with Helper_75E540
// (+Helper_62E110), State_7603B0 with Helper_75FC80, State_75F770 and
// State_75F970). Only State_7603F0 (0x3CB, helper 0x75FF60) remains
// an env-gated (TOD_SCRIPT_TRACE) stub running the native
// DecreaseStateMessageCount (0x48CD50) tail: its helper's list
// Clone call resolves source and destination to the same stack temp
// in the GOG binary, so the intended element source cannot be
// established without the s_genericres struct layout. Native code
// dereferences the current node and params unchecked; null guards
// here are port-side. Native Node field +0x44 is m_FirstChild and
// +0x34 is m_NextSibling in the port layout; the chain-walk states
// below use those members.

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
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first. Used throughout Helper_75E9E0/Helper_75E6B0.
	//  Port guard: resource-list elements can hold stale/freed node words
	//  (Helper_75E9E0 takes the first word of a [336] element). Membership is
	//  checked without dereferencing the candidate.
	static Node* LiveNode(Node* node)
	{
		return (node && Node::IsLiveRegisteredNode(node)) ? node : nullptr;
	}

	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		node = LiveNode(node);
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: read one script-entity property word (@0x86A6A0
	//  GetScriptEntityPropertyValue) on a node; out zeroed first.
	static void GetProp_86A6A0(Node* node, const int propertyId, uint32_t& out)
	{
		out = 0;
		node = LiveNode(node);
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
		node = LiveNode(node);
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
	//  finally clear suspension bits 26/27 of the thread flags reached
	//  via node->m_ScriptData->m_ScriptThread on the original node.
	// Resume live nodes in a cached resource subtree. Resource replacement can
	// leave stale links; check membership before reading any node fields.
	static void Helper_62F020(ScriptThread* thread, int* slot)
	{
		if (!thread || !slot)
			return;
		Node* const savedNode = ScriptThread::CurrentScriptNode;
		Node* const node = (Node*)(uintptr_t)(uint32_t)*slot;
		if (!Node::IsLiveRegisteredNode(node))
			return;
		Node* child = node->m_FirstChild;
		while (Node::IsLiveRegisteredNode(child))
		{
			Node* const next = child->m_NextSibling;
			ScriptThread::CurrentScriptNode = savedNode;
			int childSlot = (int)(uintptr_t)child;
			Helper_62F020(thread, &childSlot);
			if (thread->HasSavedCallStack())
				return;
			child = next;
		}
		if (Node::IsLiveRegisteredNode(node) && node->m_ScriptData && node->m_ScriptData->m_ScriptThread)
			node->m_ScriptData->m_ScriptThread->ClearSuspension();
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

	// Linux stores live lists in vector<char>. The Windows header offsets
	// instead read the vector's finish and capacity pointers as list data
	// and length. Use the same checked operations as the other list users.
	static uint32_t ListElemWord(uint32_t handle, DataType* type, int index)
	{
		if (!type || type->TypeId != DataType::TYPE_LIST)
			return 0;
		return static_cast<ListType*>(type)->ReadElementWord(handle, index);
	}

	static int ListCount(uint32_t handle, DataType* type)
	{
		if (!type || type->TypeId != DataType::TYPE_LIST)
			return 0;
		int count = 0;
		int word = static_cast<int>(handle);
		int* args[] = { &count, &word };
		type->PerformOperation(5, args); // size()
		return count;
	}

	static uint32_t List403ElemWord(uint32_t handle, int index)
	{
		return ListElemWord(handle, (DataType*)GlobalScriptsArray[403], index);
	}

	static int List403Count(uint32_t handle)
	{
		return ListCount(handle, (DataType*)GlobalScriptsArray[403]);
	}

	static int List336Count(uint32_t handle)
	{
		return ListCount(handle, (DataType*)GlobalScriptsArray[336]);
	}

	// Inline s_genericres records begin with the resource node word.
	static uint32_t List336FirstWord(uint32_t handle, int outer, int inner)
	{
		const uint32_t list = List403ElemWord(handle, outer);
		return ListElemWord(list, (DataType*)GlobalScriptsArray[336], inner);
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
		// Cache records may outlive their resource node; never dispatch to reused storage.
		if (!Node::IsLiveRegisteredNode(node))
			return;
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
		// Cache records may outlive their resource node; never dispatch to reused storage.
		if (!Node::IsLiveRegisteredNode(node))
			return;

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

	//  Purpose: resource-list rebuild @0x760170 (called by
	//  State_760330): node = CurrentScriptNode; allocates a
	//  [336] list(s_genericres) temp. Journals 5/6 and clears the
	//  [216] list(integer) handles at params+0x18/+0x1C (op 3).
	//  Common params+0x154 times: journals 5/6 and pushes 0 onto
	//  those same [216] lists (op 9). Journals 4 and clears the
	//  [403] list at params+0x14 (op 3); clears the [336] temp
	//  (op 3); Common params+0x154 times: journals 4 and pushes
	//  {[336] temp, params+0x14} onto [403] (op 9). *out = 1, then
	//  deletes the [336] temp.
	static void Helper_760170(ScriptThread* t, uint32_t* out)
	{
		if (out)
			*out = 0;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		DataType* const type336 = (DataType*)GlobalScriptsArray[336];
		DataType* const type403 = (DataType*)GlobalScriptsArray[403];

		uint32_t local336 = 0;
		if (type336)
			type336->ReturnNew(&local336);

		node->_86B4B0(5);
		if (type216)
		{
			uint32_t word = params[0x18 / sizeof(uint32_t)];
			int* pp[1] = { (int*)&word };
			type216->PerformOperation(3, pp);
		}
		node->_86B4B0(6);
		if (type216)
		{
			uint32_t word = params[0x1C / sizeof(uint32_t)];
			int* pp[1] = { (int*)&word };
			type216->PerformOperation(3, pp);
		}

		for (int i = 0; i < (int)ParamWord(CommonScriptNode, 0x154); ++i)
		{
			node->_86B4B0(5);
			if (type216)
			{
				uint32_t zero = 0;
				uint32_t word = params[0x18 / sizeof(uint32_t)];
				int* pp[2] = { (int*)&zero, (int*)&word };
				static_cast<ListType*>(type216)->AppendElementWords(word, pp[0]);
			}
			node->_86B4B0(6);
			if (type216)
			{
				uint32_t zero = 0;
				uint32_t word = params[0x1C / sizeof(uint32_t)];
				int* pp[2] = { (int*)&zero, (int*)&word };
				static_cast<ListType*>(type216)->AppendElementWords(word, pp[0]);
			}
		}

		node->_86B4B0(4);
		if (type403)
		{
			uint32_t word = params[0x14 / sizeof(uint32_t)];
			int* pp[1] = { (int*)&word };
			type403->PerformOperation(3, pp);
		}
		if (type336)
		{
			int* pp[1] = { (int*)&local336 };
			type336->PerformOperation(3, pp);
		}
		for (int i = 0; i < (int)ParamWord(CommonScriptNode, 0x154); ++i)
		{
			node->_86B4B0(4);
			if (type403)
			{
				uint32_t buf[2] = { local336, params[0x14 / sizeof(uint32_t)] };
				int* pp[2] = { (int*)&buf[0], (int*)&buf[1] };
				static_cast<ListType*>(type403)->AppendElementWords(buf[1], pp[0]);
			}
		}

		if (out)
			*out = 1;
		if (type336)
			type336->Delete((char*)&local336);
	}

	// Native 0x760330 (method id 0x13A, thread Proc_75ED50),
	// 0x760330-0x7603A7 (tail jmp 0x48CD50), int3 pad to 0x7603B0.
	// Calls Helper_760170 (thread, &out). out != 0 ->
	// StoreMethodInformation via the 0x48CE10 phase-0 wrapper
	// (Proc_75ED50, 0, Proc_75F2C0, CurrentScriptNode,
	// GlobalScriptsArray[391] @0xA3BDC0); else local slot 0 = 0,
	// node _86B4B0(7), params+0x20 = 0. Then the Decrease tail.
	static void State_760330(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x760330\n");
		if (!t)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t out = 0;
		Helper_760170(t, &out);
		if (out != 0)
		{
			t->StoreMethodInformation(&Proc_75ED50, 0, &Proc_75F2C0, node, (Scriptbaked*)GlobalScriptsArray[391]);
		}
		else
		{
			t->CurrentLocalSlot(0) = 0;
			if (node)
				node->_86B4B0(7);
			SetParamWord(node, 0x20, 0);
		}
		t->DecreaseStateMessageCount();
	}

	//  Purpose: genericres list maintenance @0x75FC80 (called by
	//  State_7603B0). It first tests whether args[0] has the Cache
	//  params+0xF8 property id; if not it just frees its temp. Else it
	//  scans the [336] inner list of the [403] element indexed by
	//  args[0]'s property 0xB, cloning each element into a [255]
	//  buffer and remembering whether args[0] itself appears. If it
	//  appears it frees the temp and returns. Otherwise it clears
	//  args[0]'s 0xC/0x282, disables args[0] under CommonScriptNode
	//  (callstack bail), sends -7 to Cache params+0x26C (callstack
	//  bail), pushes the temp onto the [336] list (op 9) and, when the
	//  Common params+0x84 node has the Cache params+0xC8 property id,
	//  sends -4 with {args[0]} to Cache params+0x27C.
	//  Approximation: the native op9 source is a two-word stack buffer
	//  {temp, outerElement} and the list handle is read from p[1]; the
	//  repo op9 convention keeps the handle at p[1], so the element is
	//  modelled through an intermediate word pair buf = {temp,
	//  outerElement} passed as pp = {&buf[0], &buf[1]} (the source
	//  words Clone sees are therefore buf's addresses, not its
	//  contents, matching the repo's existing op9 approximation).
	static void Helper_75FC80(ScriptThread* t, uint32_t* args)
	{
		if (!t || !args)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const type255 = (DataType*)GlobalScriptsArray[255];
		DataType* const type336 = (DataType*)GlobalScriptsArray[336];
		DataType* const type403 = (DataType*)GlobalScriptsArray[403];
		Node* const argNode = (Node*)(uintptr_t)args[0];

		std::vector<uint32_t> record(type255 ? type255->Size : 1, 0);
		uint32_t* res = record.data();
		if (type255)
			type255->ReturnNew(res);

		int hasBuf[2] = { 0, (int)ParamWord(CacheScriptNode, 0xF8) };
		if (argNode)
			argNode->HasPropertyId(hasBuf);
		if (hasBuf[0] == 0)
		{
			if (type255)
				type255->Delete((char*)res);
			return;
		}

		if (type255)
			type255->Delete((char*)res);
		uint32_t found = 0;
		int inner = -1;
		if (type255)
			type255->ReturnNew(res);

		node->_86B4B0(4);
		uint32_t outerIndex = 0;
		PollWord_869E80(argNode, 0xB, outerIndex);
		for (;;)
		{
			++inner;
			const uint32_t outerElem = ListElemWord(params[0x14 / sizeof(uint32_t)], type403, (int)outerIndex);
			if (inner >= List336Count(outerElem))
				break;
			if (type255)
				type255->Delete((char*)res);
			const void* elemWord = static_cast<ListType*>(type336)->ReadElementAddress(outerElem, inner);
			if (type255 && elemWord)
				type255->Clone((const int*)elemWord, (int*)res);
			const uint32_t firstWord = res ? *(const uint32_t*)(uintptr_t)res : 0;
			if (firstWord == args[0])
				found = 1;
			node->_86B4B0(4);
			PollWord_869E80(argNode, 0xB, outerIndex);
		}

		if (found != 0)
		{
			if (type255)
				type255->Delete((char*)res);
			return;
		}

		uint32_t zero = 0;
		if (argNode && argNode->m_ScriptEntity && argNode->m_ScriptEntity->Script)
			argNode->AddScriptProperty(0xC, &zero);
		zero = 0;
		if (argNode)
			argNode->CallPropertySetter(0x282, &zero);
		if (res)
			*(uint32_t*)(uintptr_t)res = args[0];

		int pair[2] = { (int)args[0], (int)args[1] };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(t, pair);
		if (t->HasCallStackRef())
		{
			if (type255)
				type255->Delete((char*)res);
			return;
		}
		SendScript869E60(ParamNode(CacheScriptNode, 0x26C), -7, nullptr);
		if (t->HasCallStackRef())
		{
			if (type255)
				type255->Delete((char*)res);
			return;
		}

		node->_86B4B0(4);
		uint32_t index2 = 0;
		PollWord_869E80(argNode, 0xB, index2);
		const uint32_t outerElem2 = ListElemWord(params[0x14 / sizeof(uint32_t)], type403, (int)index2);
		if (type336)
		{
			static_cast<ListType*>(type336)->AppendElementWords(outerElem2, (const int*)res);
		}

		int has2[2] = { 0, (int)ParamWord(CacheScriptNode, 0xC8) };
		if (Node* const common84 = ParamNode(CommonScriptNode, 0x84))
			common84->HasPropertyId(has2);
		if (has2[0] != 0)
		{
			uint32_t arg0 = args[0];
			SendScript869E60(ParamNode(CacheScriptNode, 0x27C), -4, &arg0);
		}

		if (type255)
			type255->Delete((char*)res);
	}

	// Native 0x7603B0 (method id 0x15D, thread Proc_75F2C0),
	// 0x7603B0-0x7603DF (tail jmp 0x48CD50), int3 pad to 0x7603F0.
	// If CurrentScriptNode params[0x04] word != 0, straight to the
	// tail; else calls Helper_75FC80 (thread, {args[0], ..}).
	static void State_7603B0(ScriptThread* t, void* args)
	{
		Trace("[master_control_resource_ctrl] state 0x7603B0\n");
		if (!t)
			return;
		if (ParamWord(ScriptThread::CurrentScriptNode, 0x4) == 0)
		{
			//  Native pushes a ONE-word local holding args[0] at @0x7603CA and
			//  Helper_75FC80 still reads args[1], i.e. the adjacent stack
			//  slack. Model that deterministically with a zeroed second word
			//  instead of letting ASan catch a stack over-read.
			uint32_t slotWord[2] = { args ? *(const uint32_t*)args : 0, 0 };
			Helper_75FC80(t, slotWord);
		}
		t->DecreaseStateMessageCount();
	}

	//  Purpose: resource-element gate @0x75E870 (called by
	//  State_75F700; real body at its own VA in TOD-GOG.exe where
	//  the old RELOADED dump had a SecuROM thunk). On the node word
	//  in *slotPtr: poll 0xC; when it is non-zero re-poll property 5
	//  and, while that node exists, read its 0x282, fire global script
	//  0x184 on it, then (callstack bail) re-poll 5, fire 0x302 on it
	//  (callstack bail), and finally hand the node to Helper_75E6B0
	//  under the entry CurrentScriptNode. When 0xC is zero: bail if
	//  its 0x282 is non-zero; otherwise disable it via Helper_62E140
	//  under CommonScriptNode and send -7 to Cache params+0x26C
	//  (callstack bails).
	static void Helper_75E870(ScriptThread* t, uint32_t* slotPtr)
	{
		if (!slotPtr)
			return;
		Node* const entryNode = ScriptThread::CurrentScriptNode;
		Node* const node = (Node*)(uintptr_t)*slotPtr;
		// Cache records may outlive their resource node; never dispatch to reused storage.
		if (!Node::IsLiveRegisteredNode(node))
			return;
		if (!node)
			return;

		uint32_t pollC = 0;
		PollWord_869E80(node, 0xC, pollC);
		if (pollC != 0)
		{
			uint32_t poll5 = 0;
			PollWord_869E80(node, 5, poll5);
			if (poll5 != 0)
			{
				Node* const linked = (Node*)(uintptr_t)poll5;
				uint32_t prop282 = 0;
				GetProp_86A6A0(linked, 0x282, prop282);
				PollWord_869E80(node, 5, poll5);
				if (poll5 != 0)
				{
					Node* const target = (Node*)(uintptr_t)poll5;
					target->TriggerGlobalScript(0x184, nullptr);
					if (t && t->HasCallStackRef())
						return;
				}
				PollWord_869E80(node, 5, poll5);
				if (poll5 != 0)
				{
					Node* const target = (Node*)(uintptr_t)poll5;
					target->TriggerGlobalScript(0x302, nullptr);
					if (t && t->HasCallStackRef())
						return;
				}
			}
			uint32_t tmpWord = *slotPtr;
			ScriptThread::CurrentScriptNode = entryNode;
			Helper_75E6B0(t, &tmpWord);
			return;
		}

		uint32_t prop282 = 0;
		GetProp_86A6A0(node, 0x282, prop282);
		if (prop282 != 0)
			return;
		int tmpWord = (int)*slotPtr;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(t, &tmpWord);
		if (t && t->HasCallStackRef())
			return;
		SendScript869E60(ParamNode(CacheScriptNode, 0x26C), -7, nullptr);
	}

	// Native 0x75F700 (method id 0x186, thread Proc_75F2C0),
	// 0x75F700-0x75F73F (tail jmp 0x48CD50), int3 pad to 0x75F750.
	// Calls Helper_75E870 (thread, {args[0], ..}); then, when the
	// thread has no saved callstack ([thread+0x3C] == 0), local
	// slot 1 = 0; tail.
	static void State_75F700(ScriptThread* t, void* args)
	{
		Trace("[master_control_resource_ctrl] state 0x75F700\n");
		if (!t)
			return;
		uint32_t slotWord = args ? *(const uint32_t*)args : 0;
		Helper_75E870(t, &slotWord);
		if (!t->HasCallStackRef())
			t->CurrentLocalSlot(1) = 0;
		t->DecreaseStateMessageCount();
	}

	// Native 0x75EE30 (method id 0x1D7, thread Proc_75ED50),
	// 0x75EE30-0x75F2BB ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x75F2C0. Contact-scan state over
	// Cache params+0x510 list(entity): local 1 is the outer index
	// (0 on entry), local 2 the contact index, local 3 the
	// "had contacts" flag, local 4 the "matched" flag and local 5 the
	// current contact node. Per element: journal 0x124 on Cache,
	// ResolveObject(Common params+0xD4); then for every contact
	// (Contacts/GetContactNode) compare the contact node with
	// Common params+0x84, and when not equal test whether it has the
	// Cache params+0xCC property id and (poll 0 == 1) whether it is
	// the current Cache list element or has the same property 4 as the
	// Common params+0x84 node; a hit sets local 4. After the contact
	// loop: a matching element property 3 sets local 4; if contacts
	// existed but nothing matched, disable the element via
	// Helper_62E140 under CommonScriptNode (callstack bails). Then
	// local 1++ and repeat while it is within the Cache list count.
	static void State_75EE30(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75EE30\n");
		if (!t)
			return;
		DataType* const type65 = (DataType*)GlobalScriptsArray[65];
		auto cacheList = [&]() { return ParamWord(CacheScriptNode, 0x510); };

		t->CurrentLocalSlot(1) = 0;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x124);
		while (t->CurrentLocalSlot(1) <= ListCount(cacheList(), type65) - 1)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x124);
			uint32_t resolveMask = ParamWord(CommonScriptNode, 0xD4);
			Node* const elem = (Node*)(uintptr_t)ListElemWord(cacheList(), type65, t->CurrentLocalSlot(1));
			if (elem)
				elem->ResolveObject((int*)&resolveMask);
			if (t->HasCallStackRef())
				break;

			t->CurrentLocalSlot(3) = 0;
			t->CurrentLocalSlot(4) = 0;
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x124);
			int contactCount = 0;
			if (elem)
				elem->Contacts(&contactCount);
			if (contactCount > 0)
			{
				t->CurrentLocalSlot(3) = 1;
				t->CurrentLocalSlot(2) = 0;
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0x124);
				int contactCount2 = 0;
				if (elem)
					elem->Contacts(&contactCount2);
				while (t->CurrentLocalSlot(2) <= contactCount2 - 1)
				{
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0x124);
					int contactBuf[2] = { 0, t->CurrentLocalSlot(2) };
					if (elem)
						elem->GetContactNode(contactBuf);
					t->CurrentLocalSlot(5) = contactBuf[0];
					if (t->HasCallStackRef())
						break;

					const uint32_t common84 = ParamWord(CommonScriptNode, 0x84);
					Node* const contactNode = (Node*)(uintptr_t)t->CurrentLocalSlot(5);
					if ((uint32_t)t->CurrentLocalSlot(5) == common84)
					{
						t->CurrentLocalSlot(4) = 1;
						break;
					}

					int hasBuf[2] = { 0, (int)ParamWord(CacheScriptNode, 0xCC) };
					if (contactNode)
						contactNode->HasPropertyId(hasBuf);
					if (hasBuf[0] != 0)
					{
						uint32_t poll0 = 0;
						PollWord_869E80(contactNode, 0, poll0);
						if (poll0 == 1)
						{
							Node* const common84Node = ParamNode(CommonScriptNode, 0x84);
							uint32_t commonProp4 = 0;
							PollWord_869E80(common84Node, 4, commonProp4);
							if ((uint32_t)t->CurrentLocalSlot(5) != commonProp4)
							{
								uint32_t poll5 = 0;
								PollWord_869E80(contactNode, 5, poll5);
								if (CacheScriptNode)
									CacheScriptNode->_86B4B0(0x124);
								Node* const cacheElem = (Node*)(uintptr_t)ListElemWord(cacheList(), type65, t->CurrentLocalSlot(1));
								if (poll5 == (uint32_t)(uintptr_t)cacheElem)
								{
									t->CurrentLocalSlot(4) = 1;
									break;
								}
							}
							else
							{
								t->CurrentLocalSlot(4) = 1;
								break;
							}
						}
					}

					t->CurrentLocalSlot(2)++;
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0x124);
					int recount = 0;
					if (elem)
						elem->Contacts(&recount);
					if (t->CurrentLocalSlot(2) > recount - 1)
						break;
				}
				if (t->HasCallStackRef())
					break;
			}

			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x124);
			Node* const elem2 = (Node*)(uintptr_t)ListElemWord(cacheList(), type65, t->CurrentLocalSlot(1));
			uint32_t prop3 = 0;
			PollWord_869E80(elem2, 3, prop3);
			if (prop3 != 0)
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0x124);
				uint32_t prop3b = 0;
				PollWord_869E80(elem2, 3, prop3b);
				uint32_t commonProp4 = 0;
				PollWord_869E80(ParamNode(CommonScriptNode, 0x84), 4, commonProp4);
				if (prop3b == commonProp4)
					t->CurrentLocalSlot(4) = 1;
			}
			if (t->CurrentLocalSlot(3) != 0 && t->CurrentLocalSlot(4) == 0)
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0x124);
				int slot = (int)(uintptr_t)elem2;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(t, &slot);
				if (t->HasCallStackRef())
					break;
			}

			t->CurrentLocalSlot(1)++;
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x124);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x75F5E0 (method id 0x279, thread Proc_75F2C0),
	// 0x75F5E0-0x75F645 (tail jmp 0x48CD50), int3 pad to 0x75F650.
	// slot 0 = CurrentScriptNode->m_FirstChild (native [node+0x44]);
	// zero -> args[0] = 0 tail; else poll property 5 (0x869E80
	// GetEntityPropertyValue) == args[1] -> args[0] = slot node,
	// else step slot = slot->m_NextSibling (native [slot+0x34]) and
	// repeat.
	static void State_75F5E0(ScriptThread* t, void* args)
	{
		Trace("[master_control_resource_ctrl] state 0x75F5E0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node)
			return;
		uint32_t* const argWords = (uint32_t*)args;
		Node* link = node->m_FirstChild;
		t->CurrentLocalSlot(0) = (int)(uintptr_t)link;
		while (link)
		{
			uint32_t poll = 0;
			PollWord_869E80(link, 5, poll);
			if (argWords && poll == argWords[1])
			{
				argWords[0] = (uint32_t)(uintptr_t)link;
				break;
			}
			link = link->m_NextSibling;
			t->CurrentLocalSlot(0) = (int)(uintptr_t)link;
		}
		if (!link && argWords)
			argWords[0] = 0;
		t->DecreaseStateMessageCount();
	}

	// Native 0x75F540 (method id 0x28E, thread Proc_75F2C0),
	// 0x75F540-0x75F5D3 ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x75F5E0. CurrentScriptNode _86B4B0(1); its
	// params[0x08] = args[0]; slot 0 = node->m_FirstChild (native
	// [node+0x44]); while slot != 0: slot TriggerGlobalScript(0x28E,
	// {args[0]} freshly re-read), bail to tail if the thread gained
	// a saved callstack, else slot = slot->m_NextSibling (native
	// [slot+0x34]).
	static void State_75F540(ScriptThread* t, void* args)
	{
		Trace("[master_control_resource_ctrl] state 0x75F540\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node)
			return;
		const uint32_t* const argWords = (const uint32_t*)args;
		node->_86B4B0(1);
		SetParamWord(node, 0x8, argWords ? argWords[0] : 0);
		Node* link = node->m_FirstChild;
		t->CurrentLocalSlot(0) = (int)(uintptr_t)link;
		while (link)
		{
			uint32_t buf[1] = { argWords ? argWords[0] : 0 };
			link->TriggerGlobalScript(0x28e, buf);
			if (t->HasCallStackRef())
				break;
			link = link->m_NextSibling;
			t->CurrentLocalSlot(0) = (int)(uintptr_t)link;
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x75F6B0 (method id 0x2AC, thread Proc_75F2C0),
	// 0x75F6B0-0x75F6EE (tail jmp 0x48CD50), int3 pad to 0x75F700.
	// slot 1 = 0; CurrentScriptNode preserved; calls 0x75E6B0
	// (thread, {args[0], ..}) -- the real body now at its own VA in
	// TOD-GOG.exe, ported above as Helper_75E6B0; then tail.
	static void State_75F6B0(ScriptThread* t, void* args)
	{
		Trace("[master_control_resource_ctrl] state 0x75F6B0\n");
		if (!t)
			return;
		t->CurrentLocalSlot(1) = 0;
		uint32_t slotWord = args ? *(const uint32_t*)args : 0;
		Helper_75E6B0(t, &slotWord);
		t->DecreaseStateMessageCount();
	}

	// Native 0x75F9F0 (method id 0x2BD, thread Proc_75F2C0),
	// 0x75F9F0-0x75FA4E (tail jmp 0x48CD50), int3 pad to 0x75FA60.
	// slot 0 = CurrentScriptNode->m_FirstChild (native [node+0x44]);
	// while slot != 0: slot TriggerGlobalScript(0x2BD, nullptr),
	// bail on saved callstack, else slot = slot->m_NextSibling
	// (native [slot+0x34]).
	static void State_75F9F0(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_ctrl] state 0x75F9F0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node)
			return;
		Node* link = node->m_FirstChild;
		t->CurrentLocalSlot(0) = (int)(uintptr_t)link;
		while (link)
		{
			link->TriggerGlobalScript(0x2bd, nullptr);
			if (t->HasCallStackRef())
				break;
			link = link->m_NextSibling;
			t->CurrentLocalSlot(0) = (int)(uintptr_t)link;
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x75F8C0 (method id 0x2FF, thread Proc_75F2C0),
	// 0x75F8C0-0x75F928 (tail jmp 0x48CD50), int3 pad to 0x75F930.
	// slot 0 = CurrentScriptNode->m_FirstChild (native [node+0x44]);
	// while slot != 0: slot TriggerGlobalScript(0x2FF, {args[0]}
	// freshly re-read), bail on saved callstack, else slot =
	// slot->m_NextSibling (native [slot+0x34]).
	static void State_75F8C0(ScriptThread* t, void* args)
	{
		Trace("[master_control_resource_ctrl] state 0x75F8C0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node)
			return;
		const uint32_t* const argWords = (const uint32_t*)args;
		Node* link = node->m_FirstChild;
		t->CurrentLocalSlot(0) = (int)(uintptr_t)link;
		while (link)
		{
			uint32_t buf[1] = { argWords ? argWords[0] : 0 };
			link->TriggerGlobalScript(0x2ff, buf);
			if (t->HasCallStackRef())
				break;
			link = link->m_NextSibling;
			t->CurrentLocalSlot(0) = (int)(uintptr_t)link;
		}
		t->DecreaseStateMessageCount();
	}

	//  Purpose: inner-list picker @0x75FA60 (called by State_760420;
	//  real body at its own VA in TOD-GOG.exe where the old dump had
	//  a SecuROM thunk). Journals 2/3/4 on the entry node, zeroes its
	//  params+0x0C and params+0x10, then scans the [336]
	//  list(s_genericres) at outer index args[0] of node params+0x14.
	//  For each inner element (journals 4 per round) it applies a
	//  mode selected by args[0]: mode 0 accepts when property 0xC is 0
	//  and 0x282 is 0; mode 1 accepts when params+0x40 and +0x20 are
	//  both 0; mode 2 accepts when params+0x44 and +0x24 are both 0.
	//  On the first accept: journals 4/3, stores the node in
	//  params+0x10, journals 2 and sets params+0x0C = 1.
	static void Helper_75FA60(ScriptThread* t, uint32_t* args)
	{
		if (!t || !args)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const type403 = (DataType*)GlobalScriptsArray[403];
		DataType* const type336 = (DataType*)GlobalScriptsArray[336];

		node->_86B4B0(2);
		params[0xC / 4] = 0;
		node->_86B4B0(3);
		params[0x10 / 4] = 0;
		const int outerIndex = (int)args[0];
		node->_86B4B0(4);

		const uint32_t outerElem = List403ElemWord(params[0x14 / 4], outerIndex);
		int innerCount = List336Count(outerElem) - 1;
		if (innerCount < 0)
			return;

		for (int inner = 0; inner <= innerCount; ++inner)
		{
			node->_86B4B0(4);
			const uint32_t elemWord = ListElemWord(outerElem, type336, inner);
			const uint32_t nodeWord = RawWordAt(elemWord, 0);
			Node* const elemNode = (Node*)(uintptr_t)nodeWord;
			bool matched = false;
			switch (args[0])
			{
			case 1:
				matched = ParamWord(elemNode, 0x40) == 0 && ParamWord(elemNode, 0x20) == 0;
				break;
			case 2:
				matched = ParamWord(elemNode, 0x44) == 0 && ParamWord(elemNode, 0x24) == 0;
				break;
			default:
			{
				uint32_t pollC = 0;
				uint32_t prop282 = 0;
				PollWord_869E80(elemNode, 0xC, pollC);
				GetProp_86A6A0(elemNode, 0x282, prop282);
				matched = pollC == 0 && prop282 == 0;
				break;
			}
			}
			if (!matched)
				continue;
			node->_86B4B0(4);
			node->_86B4B0(3);
			params[0x10 / 4] = nodeWord;
			node->_86B4B0(2);
			params[0xC / 4] = 1;
			return;
		}
	}

	// Native 0x760420 (method id 0x307, thread Proc_75F2C0),
	// 0x760420-0x760440 (tail jmp 0x48CD50), int3 pad to ctor
	// 0x760450. Calls Helper_75FA60 (thread, {args[0], ..}) then
	// tail.
	static void State_760420(ScriptThread* t, void* args)
	{
		Trace("[master_control_resource_ctrl] state 0x760420\n");
		if (!t)
			return;
		uint32_t argWord = args ? *(const uint32_t*)args : 0;
		Helper_75FA60(t, &argWord);
		t->DecreaseStateMessageCount();
	}

	//  Purpose: flags-clear helper @0x62E110 (per-file copy;
	//  vehicle_placeholder precedent): node = CurrentScriptNode;
	//  bail when target params+0x88 is set, pair[0] is null; else
	//  SetFlags(target->m_Flags & 0xFFE) (@0x500BE0).
	static void Helper_62E110(ScriptThread*, int* pair)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* const target = pair ? (Node*)(uintptr_t)(uint32_t)*pair : nullptr;
		if (!target)
			return;
		//  Port guard: the pair word comes from a param slot, which the port
		//  keeps as a raw pointer; the node may since have been destroyed and
		//  its chunk recycled (native resolves the slot fresh). SetFlags is
		//  virtual, so a stale vtable faults before the method's own guard.
		if (!Node::IsIntactNode(target))
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xffe));
	}

	//  Purpose: pair gate @0x75E540 (called by State_75F930; real
	//  body at its own VA in TOD-GOG.exe where the old dump had a
	//  SecuROM thunk). Journals 2 and zeroes node params+0x0C; bails
	//  unless args[0]/args[1] are set, args[0]'s 0x282 is 0 (twice),
	//  args[1]'s 0xC is not 1, and args[0]'s 0x280 is 1. Then sets
	//  args[1]'s 0xC = 1 and 5 = args[0], disables args[1] under
	//  CommonScriptNode via Helper_62E110, sends -7 to Cache
	//  params+0x26C (callstack bails), sets args[0]'s 0x280 = 2 and
	//  property 3 = args[1], journals 2 and sets params+0x0C = 1.
	static void Helper_75E540(ScriptThread* t, uint32_t* args)
	{
		if (!t || !args)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const first = (Node*)(uintptr_t)args[0];
		Node* const second = (Node*)(uintptr_t)args[1];
		node->_86B4B0(2);
		params[0xC / sizeof(uint32_t)] = 0;
		if (!first || !second)
			return;
		uint32_t word = 0;
		GetProp_86A6A0(first, 0x282, word);
		if (word != 0)
			return;
		GetProp_86A6A0(first, 0x282, word);
		if (word != 0)
			return;
		PollWord_869E80(second, 0xC, word);
		if (word == 1)
			return;
		GetProp_86A6A0(first, 0x280, word);
		if (word != 1)
			return;

		uint32_t one = 1;
		if (second->m_ScriptEntity && second->m_ScriptEntity->Script)
			second->AddScriptProperty(0xC, &one);
		uint32_t firstWord = args[0];
		if (second->m_ScriptEntity && second->m_ScriptEntity->Script)
			second->AddScriptProperty(5, &firstWord);

		int pair[1] = { (int)args[1] };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(t, pair);
		if (t->HasCallStackRef())
			return;
		SendScript869E60(ParamNode(CacheScriptNode, 0x26C), -7, nullptr);
		if (t->HasCallStackRef())
			return;

		uint32_t two = 2;
		first->CallPropertySetter(0x280, &two);
		uint32_t secondWord = args[1];
		if (first->m_ScriptEntity && first->m_ScriptEntity->Script)
			first->AddScriptProperty(3, &secondWord);
		node->_86B4B0(2);
		params[0xC / sizeof(uint32_t)] = 1;
	}

	// Native 0x75F930 (method id 0x308, thread Proc_75F2C0),
	// 0x75F930-0x75F962 ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x75F970. Calls Helper_75E540 (thread, {args[0],
	// args[1]}) then the tail call.
	static void State_75F930(ScriptThread* t, void* args)
	{
		Trace("[master_control_resource_ctrl] state 0x75F930\n");
		if (!t)
			return;
		uint32_t buf[2] = { 0, 0 };
		if (args)
		{
			buf[0] = ((const uint32_t*)args)[0];
			buf[1] = ((const uint32_t*)args)[1];
		}
		Helper_75E540(t, buf);
		t->DecreaseStateMessageCount();
	}

	//  Purpose: script-local helper @0x75FF60 (cdecl (thread, arg)),
	//  called by State_7603F0. Allocates a [336] list temp, checks that
	//  arg[0] has the Cache 0xF8 property id, takes arg[0]'s 0xB property
	//  element, clones it in place (ListType::Clone accepts equal source
	//  and destination: it reads the storage word before overwriting it),
	//  then scans the cloned [336] list: when an element's first word
	//  equals arg[0], a 0xC poll returning 1 with property 5 set triggers
	//  0x2AB (journal 0x282 first), erases the matched index from the
	//  temp (op 4), disables arg[0] through Helper_62E110 and sends -7 to
	//  the Cache 0x26C node.
	static void Helper_75FF60(ScriptThread* thread, int* arg)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !arg)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const type336 = (DataType*)GlobalScriptsArray[336];

		uint32_t local8[2] = { 0, 0 };
		if (type336)
			type336->ReturnNew(local8);

		Node* const target = (Node*)(uintptr_t)params[0xf8 / sizeof(uint32_t)];
		int ga[2] = { 0, (int)(uintptr_t)target };
		if (target)
			target->HasPropertyId(ga);
		if (ga[0] != 0)
		{
			if (target)
				target->_86B4B0(4);

			uint32_t local24 = (uint32_t)ga[0];
			if (target)
				target->GetScriptEntityPropertyValue(0xb, (uint8_t*)&local24);

			uint32_t element = List403ElemWord(params[0x14 / sizeof(uint32_t)], (int)local24);
			if (type336)
			{
				type336->Clone((const int*)&element, (int*)&element);
				type336->Delete((char*)local8);
			}
			local8[0] = element;

			int index = 0;
			const int count = List336Count(local8[0]);
			while (index <= count - 1)
			{
				if (ListElemWord(local8[0], type336, index) == (uint32_t)*arg)
				{
					uint32_t local20 = 0;
					if (target)
						target->GetScriptEntityPropertyValue(0xc, (uint8_t*)&local20);
					if (local20 == 1)
					{
						uint32_t local2c = 0;
						if (target)
							target->GetScriptEntityPropertyValue(5, (uint8_t*)&local2c);
						if (local2c == 0)
							local8[1] = 0;
						else
						{
							local2c = 0;
							if (target)
								target->GetScriptEntityPropertyValue(5, (uint8_t*)&local2c);
							if (target)
								target->_86B4B0(0x282);
							local2c = 0;
							if (target)
								target->GetScriptEntityPropertyValue(5, (uint8_t*)&local2c);
							if (target)
								target->TriggerGlobalScript(0x2ab, nullptr);
							if (thread->HasCallStackRef())
								break;
						}
					}

					uint32_t opArgs[2] = { (uint32_t)index, local8[0] };
					if (type336)
						type336->PerformOperation(4, opArgs);

					int* sendArg = (int*)(uintptr_t)*arg;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E110(thread, (int*)&sendArg);
					if (!thread->HasCallStackRef())
					{
						Node* const cache26c = (CacheScriptNode && CacheScriptNode->m_Parameters)
							? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x26c / sizeof(uint32_t)] : nullptr;
						SendScript869E60(cache26c, -7, nullptr);
					}
					break;
				}
				index++;
			}
		}

		if (type336)
			type336->Delete((char*)local8);
	}

	// Native 0x7603F0 (method id 0x3CB, thread Proc_75F2C0),
	// 0x7603F0-0x760410 (tail jmp 0x48CD50), int3 pad to 0x760420:
	// runs script-local helper 0x75FF60 (thread, {args[0]}) then the
	// Decrease tail.
	static void State_7603F0(ScriptThread* t, void* args)
	{
		Trace("[master_control_resource_ctrl] state 0x7603F0\n");
		if (!t || !args)
			return;
		int word = (int)((const uint32_t*)args)[0];
		Helper_75FF60(t, &word);
		t->DecreaseStateMessageCount();
	}

	// Native 0x75F770 (method id 0x3CD, thread Proc_75F2C0),
	// 0x75F770-0x75F8B7 ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x75F8C0. s_genericres list sweep: local slot 2
	// (counter) = 0, slot 4 (inner index) = -1; struct Delete/
	// ReturnNew on slot 3; _86B4B0(4); then slot 4++ and compare with
	// the [336] element count of the [403] outer element at args[1].
	// Per element: Delete/Clone (0x87AD80) into slot 3 from the
	// [336] inner list; poll its first word's property 0xC and
	// increment slot 2 when it is 1; _86B4B0(4). At the end
	// args[0] = slot 2.
	static void State_75F770(ScriptThread* t, void* args)
	{
		Trace("[master_control_resource_ctrl] state 0x75F770\n");
		if (!t || !args)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		uint32_t* const argWords = (uint32_t*)args;
		DataType* const type255 = (DataType*)GlobalScriptsArray[255];
		DataType* const type336 = (DataType*)GlobalScriptsArray[336];

		uint32_t counter = 0;   //  native local slot 2
		int index = -1;        //  native local slot 4
		int& slot3 = t->CurrentLocalSlot(3);

		GenericRes255Delete(slot3);
		GenericRes255New(slot3);
		node->_86B4B0(4);

		for (;;)
		{
			++index;
			const uint32_t outerElem = List403ElemWord(params[0x14 / sizeof(uint32_t)], (int)argWords[1]);
			if (index >= List336Count(outerElem))
				break;
			const uint32_t nodeWord = ListElemWord(outerElem, type336, index);
			uint32_t poll = 0;
			PollWord_869E80((Node*)(uintptr_t)nodeWord, 0xC, poll);
			if (poll == 1)
				++counter;
			node->_86B4B0(4);
		}
		argWords[0] = counter;
		t->DecreaseStateMessageCount();
	}

	// Native 0x75F970 (method id 0x3CE, thread Proc_75F2C0),
	// 0x75F970-0x75F9E4 (tail jmp 0x48CD50), int3 pad to 0x75F9F0.
	// slot 0 = CurrentScriptNode->m_FirstChild (native [node+0x44]);
	// while slot != 0: poll property 5 (0x869E80) == args[0] ->
	// TriggerGlobalScript(0x3C8, nullptr) on the slot node, bail on
	// saved callstack; slot = slot->m_NextSibling (native
	// [slot+0x34]).
	static void State_75F970(ScriptThread* t, void* args)
	{
		Trace("[master_control_resource_ctrl] state 0x75F970\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node)
			return;
		const uint32_t* const argWords = (const uint32_t*)args;
		Node* link = node->m_FirstChild;
		t->CurrentLocalSlot(0) = (int)(uintptr_t)link;
		while (link)
		{
			uint32_t poll = 0;
			PollWord_869E80(link, 5, poll);
			if (argWords && poll == argWords[0])
			{
				link->TriggerGlobalScript(0x3c8, nullptr);
				if (t->HasCallStackRef())
					break;
			}
			link = link->m_NextSibling;
			t->CurrentLocalSlot(0) = (int)(uintptr_t)link;
		}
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
		//	above together with their paired states; only 0x3CB
		//	(State_7603F0, helper 0x75FF60) remains a stub (see its
		//	comment). Index 13 (0x3CA/75F680) is the -15 dispatch
		//	target from init_cache and is ported above.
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
