//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x664AB0, Handler_6645A0 @0x6645A0, State_664610 @0x664610,
//    Local_664670 @0x664670, State_6646C0 @0x6646C0,
//    Handler_664700 @0x664700, State_664780 @0x664780,
//    Local_6648E0 @0x6648E0 (unregistered helper, objdump),
//    State_664980 @0x664980, State_6649F0 @0x6649F0,
//    State_664A50 @0x664A50, State_664A80 @0x664A80.
//
//  Default prop (Model) node: six members and seven methods split
//  across two thread handlers. Handler_6645A0 (field_60) serves
//  methods 0x13A/0x13B/0x13C/0x13E/0x161/0x2E3 plus the null local;
//  Handler_664700 serves method 0x2F9 and owns the two registered
//  locals (tINTEGER index + tTRUTH flag) that State_664780 scans.
//  Method 0x13A resolves the "Orient" child into params+0x18 and
//  fires the Cache params+0x440 list probe (Local_6648E0); method
//  0x13E runs that probe through the @48F360 trampoline (direct
//  call); methods 0x13B/0x161/0x2E3 pair Handler_6645A0 with
//  Handler_664700 / Local_664670 via StoreMethodInformation
//  (@48CE10) depending on params+0x14. The null local
//  (Local_664670) sleeps the thread for -1.0s on first entry.
class default_prop : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: read one parameters word at a byte offset
	//  (null-guarded; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out
	//  zeroed first (HUD_mission PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: native @0x62E140 disable helper (HUD_mission
	//  Helper_62E140 copy): node = CurrentScriptNode; bail when
	//  target == node params[0x84], node params[0x88] != 0, or
	//  target null; else SetFlags((flags & 0xFFE) | 1) on the
	//  target (sets the Disable bit 0).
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
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	//  Purpose: element-size word of the list(entity) type
	//  ([GlobalScriptsArray[65] @A3B8A8 + 0x24]); 1 when the
	//  type is missing (port guard; native dereferences).
	static int32_t List65ElemSize()
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		return listType ? *(const int32_t*)((const char*)listType + 0x24) : 1;
	}

	//  Purpose: count of a list(entity) word. Native reads the list header
	//  inline (*(listWord+8) / elemSize65), but the port stores lists in a
	//  std::vector<char> (ListType::ListStorage), so that raw walk reads the
	//  vector's capacity pointer. Use the checked ListType operation instead
	//  (same port fix as default_deathPosePlaceholders).
	static int32_t EntityListCount65(const uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listWord || !listType || listType->TypeId != DataType::TYPE_LIST)
			return 0;
		int count = 0;
		uint32_t handle = listWord;
		int* args[] = { &count, (int*)&handle };
		listType->PerformOperation(5, args);
		return count;
	}

	//  Purpose: element word of a list(entity) at index through the checked
	//  ListType accessor (see EntityListCount65 for why the raw header walk is
	//  not valid in the port).
	static uint32_t EntityListElem65(const uint32_t listWord, const int32_t index)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || listType->TypeId != DataType::TYPE_LIST)
			return 0;
		return static_cast<ListType*>(listType)->ReadElementWord(listWord, index);
	}

	//  Purpose: park thread handler @0x6645A0 (field_60; thread
	//  handler for methods 0x13A/0x13B/0x13C/0x13E/0x161/0x2E3
	//  and the null registered local, objdump): state 0 falls
	//  straight into the park epilogue, states 1/2 pop via
	//  @48E8F0(2) when a saved callstack ref exists (-1 ->
	//  release @48E470, 1 -> plain return, anything else ->
	//  park), any other state pops the callstack. No
	//  AdjustStackSize and no stack-size decrement
	//  (HUD_mission Handler_6D8660 shape).
	static void Handler_6645A0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: park thread handler @0x664700 (thread handler
	//  for method 0x2F9 and its tINTEGER/tTRUTH locals,
	//  objdump): state 0 does AdjustStackSize(2) (@48E6A0) then
	//  parks; states 1/2 pop via PopFromStackAndSetCurrent(2)
	//  (@48E8F0) when a saved callstack ref exists (-1 ->
	//  release: stack size -= 2 then PopFromCallstack
	//  @48E470, 1 -> plain return, anything else -> park);
	//  with no saved ref states 1/2 park directly; any other
	//  state releases the same way. Park epilogue as in
	//  Handler_6645A0.
	static void Handler_664700(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch ((int)thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(2);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x13C (@0x664610,
	//  objdump): pair = {0, params+0x10 word} cleared under
	//  CommonScriptNode (ClearNodePairIfTaggedForUnload
	//  @629490), journals _86B4B0(3) on the entry node, stores
	//  pair[0] back to params+0x10, then
	//  DecreaseStateMessageCount. CurrentScriptNode is left
	//  as native (CommonScriptNode).
	static void State_664610(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		uint32_t pair[2] = {0, parameters[0x10 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(3);
		parameters[0x10 / sizeof(uint32_t)] = pair[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: null registered local @0x664670 (thread
	//  handler shape, objdump): state 0 sets the current
	//  stack state to 1 and sleeps via SetSleepTime(-1.0f,
	//  false) (@48F2E0), then returns. States 1/2 gate
	//  PopFromStackAndSetCurrent(2) only when a saved
	//  callstack ref exists; every other outcome (no ref,
	//  pop -1, pop 0/other, >2 state) releases via
	//  PopFromCallstack @48E470. Only a pop result of 1
	//  returns quietly.
	static void Local_664670(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch ((int)thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: paired state for method 0x161 (@0x6646C0,
	//  objdump): when params+0x14 is zero, pairs Handler_6645A0
	//  with Local_664670 via StoreMethodInformation (@48CE10,
	//  field_4 = 0, node = current node, global script
	//  GlobalScriptsArray[4] @A3B7B4); then
	//  DecreaseStateMessageCount (tail jmp @48CD50).
	static void State_6646C0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    ParamWord(node, 0x14) == 0)
		{
			thread->StoreMethodInformation(
				&Handler_6645A0, 0, &Local_664670, node,
				(Scriptbaked*)GlobalScriptsArray[4]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2F9 (@0x664780,
	//  objdump): scans the list in property 0x30 of the
	//  params+0x10 node for the first entry whose property 1
	//  (@869E80) is non-zero, using thread local slot 0 as
	//  the index and slot 1 (preset 1) as the found flag; the
	//  flag is written to *args and the tail is
	//  DecreaseStateMessageCount. Entry: slot1 = 1, poll
	//  property 0x30 on params+0x10 (journal 0x30 on that
	//  node); when CommonScriptNode params+0x84 equals the
	//  params+0x10 word and the polled list is non-empty,
	//  writes *args = 0 and decreases immediately. Otherwise
	//  slot0 = 0, re-polls 0x30 (journal 0x30): when slot0
	//  exceeds count-1, falls to the final store. Loop:
	//  re-poll 0x30 (journal 0x30), poll property 1 on element
	//  slot0; non-zero increments slot0, re-polls 0x30
	//  (journal 0x30) and repeats while slot0 <= count-1;
	//  zero clears slot1 and falls to the final store.
	//  Final: *args = slot1, Decrease. Poll out-words are
	//  zeroed first (native stack slots), journals are on
	//  the params+0x10 node, and null guards on that node are
	//  port-side.
	static void State_664780(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		int* out = (int*)args;
		Node* listNode = ParamNode(node, 0x10);
		const uint32_t common84 = ParamWord(CommonScriptNode, 0x84);

		int& slot0 = thread->CurrentLocalSlot(0);
		int& slot1 = thread->CurrentLocalSlot(1);
		slot1 = 1;

		uint32_t polled = 0;
		PollWord_869E80(listNode, 0x30, polled);
		if (listNode)
			listNode->_86B4B0(0x30);

		if (parameters[0x10 / sizeof(uint32_t)] == common84 &&
		    EntityListCount65(polled) > 0)
		{
			if (out)
				*out = 0;
			thread->DecreaseStateMessageCount();
			return;
		}

		slot0 = 0;
		PollWord_869E80(listNode, 0x30, polled);
		if (listNode)
			listNode->_86B4B0(0x30);

		while (slot0 <= EntityListCount65(polled) - 1)
		{
			PollWord_869E80(listNode, 0x30, polled);
			if (listNode)
				listNode->_86B4B0(0x30);

			Node* elem = (Node*)(uintptr_t)EntityListElem65(
				polled, slot0);
			uint32_t prop1 = 0;
			PollWord_869E80(elem, 1, prop1);

			if (prop1 == 0)
			{
				slot1 = 0;
				break;
			}

			++slot0;
			PollWord_869E80(listNode, 0x30, polled);
			if (listNode)
				listNode->_86B4B0(0x30);
		}

		if (out)
			*out = slot1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Cache probe helper @0x6648E0 (cdecl
	//  (thread, &out); called by State_664980 directly and by
	//  State_664A50 through the @48F360 trampoline (direct
	//  call), objdump): when params+0x14 is zero, writes
	//  *out = 1 and returns. Otherwise journals 0xF0 on the
	//  CacheScriptNode, reads element params+0x0C of the
	//  Cache params+0x440 list; a null element writes
	//  *out = 1 and returns. Else fires TriggerGlobalScript
	//  (@0x86A340, id 0x46, args {elem}) on the entry
	//  CurrentScriptNode; when the elem node's thread
	//  callstack ref ([elem+0x3C] in native register terms:
	//  the elem word's +0x3C field) is set, returns without
	//  writing *out; otherwise writes *out = 1. The %ecx
	//  out-pointer is the second cdecl argument; native
	//  wrapper @0x664960 (thread-only) forwards with a stack
	//  out slot and discards it.
	static void Local_6648E0(ScriptThread*, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;

		if (parameters[0x14 / sizeof(uint32_t)] == 0)
		{
			if (out)
				*out = 1;
			return;
		}

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xf0);
		const uint32_t elem = EntityListElem65(
			ParamWord(CacheScriptNode, 0x440),
			(int32_t)parameters[0x0c / sizeof(uint32_t)]);
		if (elem == 0)
		{
			if (out)
				*out = 1;
			return;
		}

		int elemSlot = (int)elem;
		node->TriggerGlobalScript(0x46, &elemSlot);

		//  Native tests [elemWord+0x3C] (the fired node's
		//  saved-callstack word offset) after the trigger.
		const uint32_t savedRef = *(const uint32_t*)(uintptr_t)(elem + 0x3c);
		if (savedRef != 0)
			return;
		if (out)
			*out = 1;
	}

	//  Purpose: paired state for method 0x13A (@0x664980,
	//  objdump): journals 3 on this node, zeroes params+0x10,
	//  resolves child "Orient" (@9C2040) under this node via
	//  FindNode_Impl (@88EB60, pair {0, name}), journals 5,
	//  stores the found word into params+0x18; then, with no
	//  saved callstack ref, runs Local_6648E0(thread, &discard)
	//  directly (CurrentScriptNode left as this node, as
	//  native reassigns it). Tail DecreaseStateMessageCount.
	static void State_664980(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(3);
		parameters[0x10 / sizeof(uint32_t)] = 0;
		int ga[2] = {0, (int)(uintptr_t)"Orient"};
		node->FindNode_Impl(ga);
		node->_86B4B0(5);
		parameters[0x18 / sizeof(uint32_t)] = (uint32_t)ga[0];

		if (!thread->HasCallStackRef())
		{
			int discard = 0;
			ScriptThread::CurrentScriptNode = node;
			Local_6648E0(thread, &discard);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x6649F0,
	//  objdump): when params+0x14 is zero, disables this node
	//  via Helper_62E140 under CommonScriptNode (slot = this
	//  node word) and decreases immediately. Otherwise pairs
	//  Handler_6645A0 with Handler_664700 via
	//  StoreMethodInformation (@48CE10, field_4 = 0, node =
	//  current node, global script GlobalScriptsArray[4]
	//  @A3B7B4), then decreases.
	static void State_6649F0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    ParamWord(node, 0x14) == 0)
		{
			int slot = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
		else if (node)
		{
			thread->StoreMethodInformation(
				&Handler_6645A0, 0, &Handler_664700, node,
				(Scriptbaked*)GlobalScriptsArray[4]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x664A50,
	//  objdump): runs Local_6648E0(thread, &discard) through
	//  the @48F360 trampoline (direct call here; node arg =
	//  current node, script GlobalScriptsArray[4] @A3B7B4,
	//  native sets CurrentScriptNode from this node), then
	//  DecreaseStateMessageCount.
	static void State_664A50(ScriptThread* thread, void*)
	{
		int discard = 0;
		Local_6648E0(thread, &discard);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2E3 (@0x664A80,
	//  objdump): pairs Handler_6645A0 with Handler_664700 via
	//  StoreMethodInformation (@48CE10, field_4 = 0, node =
	//  current node, global script GlobalScriptsArray[4]
	//  @A3B7B4), then DecreaseStateMessageCount (tail jmp
	//  @48CD50).
	static void State_664A80(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(
			&Handler_6645A0, 0, &Handler_664700, node,
			(Scriptbaked*)GlobalScriptsArray[4]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("default_prop", "Model", false, true);
		inst->AddMember(0x373, (char*)"10", 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0xa73, nullptr, 0);
		inst->AddMember(0x6bb, nullptr, 0);
		inst->AddMember(0x11c0, (char*)"false", 0);
		inst->AddMember(0xa4d, nullptr, 0);
		inst->SetField60(&Handler_6645A0);
		inst->AddMethod(0x13a, &Handler_6645A0, &State_664980);
		inst->AddMethod(0x13b, &Handler_6645A0, &State_6649F0);
		inst->AddMethod(0x13c, &Handler_6645A0, &State_664610);
		inst->AddMethod(0x13e, &Handler_6645A0, &State_664A50);
		inst->AddMethod(0x161, &Handler_6645A0, &State_6646C0);
		inst->AddMethod(0x2e3, &Handler_6645A0, &State_664A80);
		inst->AddMethod(0x2f9, &Handler_664700, &State_664780);
		inst->AddLocal(&Handler_6645A0, nullptr);
		inst->AddLocal(&Handler_664700, tINTEGER);
		inst->AddLocal(&Handler_664700, tTRUTH);
		inst->AddLocal(&Local_664670, nullptr);
		inst->CalculateSize();
		return inst;
	};
};

default_prop::Create();
