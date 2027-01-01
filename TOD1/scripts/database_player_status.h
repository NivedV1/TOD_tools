class database_player_status : public Scriptbaked
{
public:
	//  Purpose: database_player_status native script class
	//  (ctor @0x64FA20; parent Node; field_60 @0x64C940).
	//  The player-status data record: 122 members, 16 methods
	//  (0x13A, 0x1A0, 0x1E7, 0x221, 0x25F, 0x2BE, 0x2F5, 0x315,
	//  0x316, 0x351, 0x353, 0x434, 0x43D, 0x43E, 0x43F, 0x540),
	//  7 locals (slot0..2 INTEGER counters, slot3 entity,
	//  slot4 s_scorenotification struct GlobalScriptsArray[314],
	//  slot5..6 INTEGER), 17 distinct registered bodies.
	//  Its states maintain the record (score-notification
	//  truth lists at params+0x34/+0x38, score list at
	//  params+0x54, award index/count block at params+0x58..
	//  +0x80/+0x190..+0x200) and dispatch status-effect ids
	//  (method 0x434) to the award helpers below.
	//
	//  Purpose: parameter word by byte offset (native
	//  dereferences CurrentScriptNode->m_Parameters unchecked;
	//  null guards are port-side).
	static uint32_t ParamWord(Node* node, unsigned byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: node-pointer parameter word by byte offset, or
	//  null when the word is not a plausible live node pointer
	//  (database_mission_specific ParamNode precedent).
	static Node* ParamNode(Node* node, unsigned byteOffset)
	{
		const uint32_t word = ParamWord(node, byteOffset);
		if (word < 0x1000000 || (word & 3) != 0)
			return nullptr;
		Node* const candidate = (Node*)(uintptr_t)word;
		return Node::IsLiveRegisteredNode(candidate) ? candidate : nullptr;
	}

	//  Purpose: node at CacheScriptNode params+0x264 -> +off
	//  (native chain [0xA3B58C]+0x264 then +off).
	static Node* Cache264To(unsigned byteOffset)
	{
		return ParamNode(ParamNode(CacheScriptNode, 0x264), byteOffset);
	}

	//  Purpose: node at CommonScriptNode params+0x84 -> +off
	//  (native chain [0xA3B590]+0x84 then +off).
	static Node* Common84To(unsigned byteOffset)
	{
		return ParamNode(ParamNode(CommonScriptNode, 0x84), byteOffset);
	}

	//  Purpose: poll one entity property word (@869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out). Out is
	//  zeroed first (HUD_mission PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll one script-entity property word (@86A6A0):
	//  Node::GetScriptEntityPropertyValue(id, &out). Out is
	//  zeroed first (database_mission_specific precedent).
	static void PollWord_86A6A0(Node* node, const int propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyIndex, (uint8_t*)&out);
	}

	//  Purpose: direct script send (@869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args)
	//  (database_mission_specific SendScript_869E60 precedent).
	static void SendScript_869E60(Node* node, const int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: TriggerGlobalScript (@86A340) on a raw poll word
	//  cast to a node, guarded to plausible heap pointers
	//  (database_mission_specific precedent; the method itself
	//  re-checks liveness).
	static void TriggerOnWord(const uint32_t word, const int scriptId, void* args)
	{
		if (word >= 0x1000000)
			((Node*)(uintptr_t)word)->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: repo ListType op5 (size) count of a list word
	//  (native reads [list+8]/[type+0x24]; see
	//  database_mission_specific ListCountOf precedent).
	static int ListCountOf(DataType* type, const uint32_t listWord)
	{
		int count = 0;
		if (type && listWord)
		{
			uint32_t list = listWord;
			int* pp[2] = {&count, (int*)&list};
			type->PerformOperation(5, pp);
		}
		return count;
	}

	//  Purpose: first word of a list element. Struct elements keep their
	//  field words inline (StructType::StructType explains the port's inline
	//  representation), so the element address is the record itself.
	static uint32_t ListElemWordOf(DataType* type, const uint32_t listWord, const int index)
	{
		return ListElemWordAt(type, listWord, index, 0);
	}

	//  Purpose: element word at wordIndex within a list element, without
	//  cloning the element. Used to pull individual struct field words
	//  (e.g. the award record's four words) out of a script list.
	static uint32_t ListElemWordAt(DataType* type, const uint32_t listWord, const int index, const int wordIndex)
	{
		if (!type || !listWord || index < 0 || wordIndex < 0)
			return 0;

		if (type->TypeId == DataType::TYPE_LIST)
		{
			ListType* const listType = static_cast<ListType*>(type);
			const uint32_t* const words = static_cast<const uint32_t*>(
				listType->ReadElementAddress(listWord, index));
			if (!words || wordIndex >= (int)listType->ElementWords())
				return 0;
			return words[wordIndex];
		}

		uint32_t out[16] = {};
		uint32_t list = listWord;
		int idx = index;
		int* pp[3] = {(int*)out, &idx, (int*)&list};
		type->PerformOperation(10, pp);
		return out[0];
	}

	//  Purpose: repo ListType op9 (push_back) with the repo
	//  pointer-slot convention {value, &list}
	//  (database_mission_specific ListPushBackOf precedent).
	static void ListPushBackOf(DataType* type, const uint32_t listWord, const uint32_t value)
	{
		if (!type || !listWord)
			return;
		uint32_t list = listWord;
		int* pp[2] = {(int*)(uintptr_t)value, (int*)&list};
		type->PerformOperation(9, pp);
	}

	//  Purpose: repo ListType op4 (erase at index)
	//  (database_enemy_speaks precedent).
	static void ListEraseOf(DataType* type, const uint32_t listWord, const int index)
	{
		if (!type || !listWord)
			return;
		uint32_t list = listWord;
		int idx = index;
		int* pp[2] = {&idx, (int*)&list};
		type->PerformOperation(4, pp);
	}

	//  Purpose: repo ListType op3 (clear) on a list word.
	static void ListClearOf(DataType* type, const uint32_t listWord)
	{
		if (!type || !listWord)
			return;
		uint32_t list = listWord;
		int* pp[1] = {(int*)&list};
		type->PerformOperation(3, pp);
	}

	//  Purpose: repo ListType op11 ([] integer, x) assignment.
	static void ListAssignOf(DataType* type, const uint32_t listWord, const int index, const uint32_t value)
	{
		if (!type || !listWord)
			return;
		uint32_t list = listWord;
		uint32_t val = value;
		int idx = index;
		int* pp[3] = {&idx, (int*)&val, (int*)&list};
		type->PerformOperation(11, pp);
	}

	//  Purpose: s_scorenotification slot (GlobalScriptsArray[314]
	//  @A3BC8C, local slot 4) construction/destruction:
	//  ReturnNew (@87AE70) allocates a zeroed 2-word buffer,
	//  Delete (@87AE10) frees it (database_mission_specific
	//  GenericRes precedent; the port zeroes the slot after
	//  Delete, native does not).
	static void GenericResReturnNew(int& slot)
	{
		slot = (int)(uintptr_t)new uint32_t[2]();
	}

	static void GenericResDelete(int& slot)
	{
		delete[] (uint32_t*)(uintptr_t)(uint32_t)slot;
		slot = 0;
	}

	//  Purpose: modelled advance step of native @0x629A10 pair
	//  helper (Trigger_Condition_Logical Pair_629A10 /
	//  character_animation_ctrl Helper_629A10 copy): pair[0] =
	//  pair[1], or its next sibling when pair[1] is named
	//  "NodeCursor"; null input yields 0. Called by
	//  Local_64EFE0/Local_64F160 under CommonScriptNode.
	static void Helper_629A10(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const input = (Node*)(uintptr_t)pair[1];
		if (!input)
		{
			pair[0] = 0;
			return;
		}
		const char* const name = input->GetName();
		if (name && std::strcmp(name, "NodeCursor") == 0)
			pair[0] = (uint32_t)(uintptr_t)input->m_NextSibling;
		else
			pair[0] = pair[1];
	}

	//  Purpose: park thread handler for database_player_status
	//  (@0x64C940, field_60; thread handler for all 16 methods
	//  and all 7 locals; objdump): state 0 AdjustStackSize(7)
	//  @48E6A0 then ReturnNew (@87AE70 on GlobalScriptsArray[314]
	//  @A3BC8C) the s_scorenotification local at slot 4 and
	//  parks; states 1/2 gate pop(2) @48E8F0 when a saved
	//  callstack ref exists (-1 -> cleanup, 1 -> plain return,
	//  otherwise park); any other state goes straight to
	//  cleanup. Cleanup @0x64C981 Deletes slot 4 (@87AE10),
	//  subtracts 7 from the stack size word, and tail-calls
	//  PopFromCallstack @48E470. Park epilogue: state=1,
	//  Sleeping set / SleepRealTime cleared, scene time read
	//  @48CD00, sleep until -1 (database_mission_specific
	//  Handler_6487A0 shape, sized 7 with the struct slot).
	static void Handler_64C940(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(7);
			GenericResReturnNew(thread->CurrentLocalSlot(4));
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
					goto CLEANUP;
				if (result == 1)
					return;
			}
			break;

		default:
			goto CLEANUP;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
		return;

	CLEANUP:
		GenericResDelete(thread->CurrentLocalSlot(4));
		for (int i = 0; i < 7; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x1A0 (@0x64CE00,
	//  objdump): award-entry advance. When *args == 0x16 and
	//  params+0x30 (award cursor) is below the count of the
	//  params+0x28 list(s_overall_award) (GlobalScriptsArray[368]
	//  @A3BD64, native [list+8]/[type+0x24] divide): journals 2
	//  on the current node, reads the target node at Cache
	//  params+0x264 -> +0x48, journals 2 again, fetches element
	//  params+0x30's word at +0xC, adds the Cache params+0x5A8
	//  word, and TriggerGlobalScript(0x231, {sum, 1, -1.0f
	//  ([0x9B3364]), 0}) (@86A340) on the target; when the
	//  thread has no saved callstack ref, journals 4 and
	//  increments params+0x30. Ends DecreaseStateMessageCount
	//  @48CD50. Null chains are port-side guards.
	static void State_64CE00(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		DataType* const list368 = (DataType*)GlobalScriptsArray[368];
		if (args && *(const int*)args == 0x16)
		{
			node->_86B4B0(2);
			const int cursor = (int)parameters[0x30 / sizeof(uint32_t)];
			if (cursor < ListCountOf(list368, parameters[0x28 / sizeof(uint32_t)]))
			{
				Node* const target = Cache264To(0x48);
				node->_86B4B0(2);
				uint32_t buf[4];
				buf[0] = ListElemWordAt(list368, parameters[0x28 / sizeof(uint32_t)], cursor, 3)
					+ ParamWord(CacheScriptNode, 0x5a8);
				buf[1] = 1;
				const float minusOne = -1.0f;
				buf[2] = *(const uint32_t*)&minusOne;
				buf[3] = 0;
				if (target)
					target->TriggerGlobalScript(0x231, buf);
				if (!thread->HasCallStackRef())
				{
					node->_86B4B0(4);
					parameters[0x30 / sizeof(uint32_t)]++;
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x64CA00,
	//  objdump): tail DecreaseStateMessageCount only (native is
	//  a plain jmp to @48CD50 with the thread in ecx).
	//  Verified faithful: native @0x64ca00 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_64CA00(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: unregistered helper @0x64C480 (cdecl (thread,
	//  pair); sole caller State_64CCB0): pair[1] selects a
	//  counter/flag word from the current node's params:
	//  0 -> +0x190, 1 -> +0x194, 3 -> +0x1A0, 5 -> +0x19C,
	//  6 -> +0x198, anything else 0. The selected word is
	//  written to pair[0]. The thread argument is never read.
	static void Local_64C480(ScriptThread*, int* pair)
	{
		if (!pair)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t result = 0;
		if (node && node->m_Parameters)
		{
			switch (pair[1])
			{
			case 0: result = ParamWord(node, 0x190); break;
			case 1: result = ParamWord(node, 0x194); break;
			case 3: result = ParamWord(node, 0x1a0); break;
			case 5: result = ParamWord(node, 0x19c); break;
			case 6: result = ParamWord(node, 0x198); break;
			default: result = 0; break;
			}
		}
		pair[0] = (int)result;
	}

	//  Purpose: paired state for method 0x2F5 (@0x64CCB0,
	//  objdump): runs Local_64C480 with pair {0, args[1]} and
	//  writes pair[0] back to *args, then Decreases.
	static void State_64CCB0(ScriptThread* thread, void* args)
	{
		int pair[2] = {0, args ? ((const int*)args)[1] : 0};
		Local_64C480(thread, pair);
		if (args)
			*(int*)args = pair[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: unregistered helper @0x64C250 (cdecl (thread,
	//  pair); called by State_64F780 for ids 2/3/4 and by
	//  Local_64C4E0 with pair {4}; objdump): id = pair[0];
	//  4 -> 10.0f ([0x9B3BA8]), 3 -> 5.0f ([0x9BBEC8]),
	//  2 -> 3.0f ([0x9B3798]); polls property 1 (@869E80) on the
	//  Cache params+0x264 -> +0x10 node and
	//  TriggerGlobalScript(0x4AF, {const}) (@86A340) on the poll
	//  result. Any other id returns without effect.
	static void Local_64C250(ScriptThread*, int* pair)
	{
		if (!pair)
			return;
		float value;
		switch (pair[0])
		{
		case 4: value = 10.0f; break;
		case 3: value = 5.0f; break;
		case 2: value = 3.0f; break;
		default: return;
		}
		uint32_t poll = 0;
		PollWord_869E80(Cache264To(0x10), 1, poll);
		uint32_t buf[1] = {*(const uint32_t*)&value};
		TriggerOnWord(poll, 0x4af, buf);
	}

	//  Purpose: unregistered helper @0x64C340 (cdecl (thread,
	//  pair); sole caller Local_64C690 with pair {0x25};
	//  objdump): id = pair[0]; 0x25 -> 10.0f ([0x9B3BA8]),
	//  0x24 -> 5.0f ([0x9BBEC8]), 0x23 -> 3.0f ([0x9B3798]);
	//  polls property 2 (@869E80) on the Cache params+0x264 ->
	//  +0x10 node and TriggerGlobalScript(0x4AF, {const})
	//  (@86A340) on the poll result. Any other id returns.
	static void Local_64C340(ScriptThread*, int* pair)
	{
		if (!pair)
			return;
		float value;
		switch (pair[0])
		{
		case 0x25: value = 10.0f; break;
		case 0x24: value = 5.0f; break;
		case 0x23: value = 3.0f; break;
		default: return;
		}
		uint32_t poll = 0;
		PollWord_869E80(Cache264To(0x10), 2, poll);
		uint32_t buf[1] = {*(const uint32_t*)&value};
		TriggerOnWord(poll, 0x4af, buf);
	}

	//  Purpose: unregistered helper @0x64C4E0 (cdecl (thread,
	//  0); called by method 0x43E's state and by State_64F780
	//  case 1; objdump): threshold gate on the current node's
	//  params counters. When params+0x1B4 < params+0x1C4 it
	//  returns. When params+0x1D0 >= params+0x1C0: triggers
	//  0x231 {Cache+0x5A8 + params+0x1FC, 1, -1.0f ([0x9B3364]),
	//  0} on the Cache264 -> +0x48 node (@86A340); bails on a
	//  saved callstack ref; polls property 3 (@869E80) on the
	//  Cache264 -> +0x10 node and triggers 0x462 {0, 1, ""}
	//  ("" @9B3356) on the poll result; bails on saved ref;
	//  journals 0x6C, params+0x1D0 -= params+0x1C0, runs
	//  Local_64C250 with pair {4} under the current node; bails
	//  on saved ref; journals 0x77 and increments params+0x1FC.
	//  Otherwise (params+0x1D0 < params+0x1C0): polls property 3
	//  and triggers 0x462 {1, 0, ""} on the poll result.
	static void Local_64C4E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		if ((int)parameters[0x1b4 / sizeof(uint32_t)] < (int)parameters[0x1c4 / sizeof(uint32_t)])
			return;
		if ((int)parameters[0x1d0 / sizeof(uint32_t)] >= (int)parameters[0x1c0 / sizeof(uint32_t)])
		{
			uint32_t buf[4];
			buf[0] = ParamWord(CacheScriptNode, 0x5a8) + parameters[0x1fc / sizeof(uint32_t)];
			buf[1] = 1;
			const float minusOne = -1.0f;
			buf[2] = *(const uint32_t*)&minusOne;
			buf[3] = 0;
			if (Node* target = Cache264To(0x48))
				target->TriggerGlobalScript(0x231, buf);
			if (thread && thread->HasCallStackRef())
				return;
			uint32_t poll = 0;
			PollWord_869E80(Cache264To(0x10), 3, poll);
			uint32_t buf2[3] = {0, 1, (uint32_t)(uintptr_t)""};
			TriggerOnWord(poll, 0x462, buf2);
			if (thread && thread->HasCallStackRef())
				return;
			node->_86B4B0(0x6c);
			parameters[0x1d0 / sizeof(uint32_t)] -= parameters[0x1c0 / sizeof(uint32_t)];
			int pair[1] = {4};
			ScriptThread::CurrentScriptNode = node;
			Local_64C250(thread, pair);
			if (thread && thread->HasCallStackRef())
				return;
			node->_86B4B0(0x77);
			parameters[0x1fc / sizeof(uint32_t)]++;
			return;
		}
		uint32_t poll = 0;
		PollWord_869E80(Cache264To(0x10), 3, poll);
		uint32_t buf2[3] = {1, 0, (uint32_t)(uintptr_t)""};
		TriggerOnWord(poll, 0x462, buf2);
	}

	//  Purpose: unregistered helper @0x64C690 (cdecl (thread,
	//  0); called by method 0x43D's state and by State_64F780
	//  case 0x22; objdump): Local_64C4E0's twin on the
	//  params+0x1B8/+0x1D4/+0x200 counters. When
	//  params+0x1B8 < params+0x1C8 it returns. When
	//  params+0x1D4 >= params+0x1C0: triggers 0x231
	//  {Cache+0x5A8 + params+0x200, 1, -1.0f, 0} on the
	//  Cache264 -> +0x48 node; bails on saved ref; polls
	//  property 3 and triggers 0x462 {1, 1, ""} on the result;
	//  bails on saved ref; journals 0x6D, params+0x1D4 -=
	//  params+0x1C0, runs Local_64C340 with pair {0x25}; bails
	//  on saved ref; journals 0x78 and increments
	//  params+0x200. Otherwise polls property 3 and triggers
	//  0x462 {1, 0, ""}.
	static void Local_64C690(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		if ((int)parameters[0x1b8 / sizeof(uint32_t)] < (int)parameters[0x1c8 / sizeof(uint32_t)])
			return;
		if ((int)parameters[0x1d4 / sizeof(uint32_t)] >= (int)parameters[0x1c0 / sizeof(uint32_t)])
		{
			uint32_t buf[4];
			buf[0] = ParamWord(CacheScriptNode, 0x5a8) + parameters[0x200 / sizeof(uint32_t)];
			buf[1] = 1;
			const float minusOne = -1.0f;
			buf[2] = *(const uint32_t*)&minusOne;
			buf[3] = 0;
			if (Node* target = Cache264To(0x48))
				target->TriggerGlobalScript(0x231, buf);
			if (thread && thread->HasCallStackRef())
				return;
			uint32_t poll = 0;
			PollWord_869E80(Cache264To(0x10), 3, poll);
			uint32_t buf2[3] = {1, 1, (uint32_t)(uintptr_t)""};
			TriggerOnWord(poll, 0x462, buf2);
			if (thread && thread->HasCallStackRef())
				return;
			node->_86B4B0(0x6d);
			parameters[0x1d4 / sizeof(uint32_t)] -= parameters[0x1c0 / sizeof(uint32_t)];
			int pair[1] = {0x25};
			ScriptThread::CurrentScriptNode = node;
			Local_64C340(thread, pair);
			if (thread && thread->HasCallStackRef())
				return;
			node->_86B4B0(0x78);
			parameters[0x200 / sizeof(uint32_t)]++;
			return;
		}
		uint32_t poll = 0;
		PollWord_869E80(Cache264To(0x10), 3, poll);
		uint32_t buf2[3] = {1, 0, (uint32_t)(uintptr_t)""};
		TriggerOnWord(poll, 0x462, buf2);
	}

	//  Purpose: unregistered award-cascade helper @0x64E270
	//  (cdecl (thread, 0); sole caller Local_64ED10; objdump,
	//  entry segment only): journals 0xF on the current node,
	//  increments params+0x5C (award cursor), journals 0xE,
	//  bails when the cursor is at/over the count of the
	//  params+0x58 list(list(integer)) (GlobalScriptsArray[58]
	//  @A3B88C, native [list+8]/[type+0x24] divide), journals
	//  0xE again and reads the cursor element's nested word.
	//  APPROXIMATION: the remaining per-element cascade
	//  (@0x64E270+0x90..0x64E558, ~150 instructions of nested
	//  list reads, polls and triggers) was not decoded in this
	//  pass; the decoded entry segment (journals and the
	//  params+0x5C increment) is preserved and the caller's
	//  chain then continues as native.
	static void Local_64E270(ScriptThread*, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		node->_86B4B0(0xf);
		parameters[0x5c / sizeof(uint32_t)]++;
		node->_86B4B0(0xe);
		DataType* const type58 = (DataType*)GlobalScriptsArray[58];
		if ((int)parameters[0x5c / sizeof(uint32_t)] >=
			ListCountOf(type58, parameters[0x58 / sizeof(uint32_t)]))
			return;
		node->_86B4B0(0xe);
		//  Remaining cascade not decoded; see comment above.
	}

	//  Purpose: unregistered helper @0x64ED10 (cdecl (thread,
	//  0); called by method 0x43F's state, by State_64F780
	//  case 0x26, and via Local_64ED10 chains; objdump):
	//  returns when params+0x1BC < params+0x1CC; polls property
	//  3 (@869E80) on the Cache264 -> +0x10 node and triggers
	//  0x462 {2, 0, ""} on the poll result; bails on a saved
	//  callstack ref; returns when params+0x1D8 < params+0x1C0;
	//  journals 0x6E, params+0x1D8 -= params+0x1C0, and runs
	//  Local_64E270(thread, 0) under the current node.
	static void Local_64ED10(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		if ((int)parameters[0x1bc / sizeof(uint32_t)] < (int)parameters[0x1cc / sizeof(uint32_t)])
			return;
		uint32_t poll = 0;
		PollWord_869E80(Cache264To(0x10), 3, poll);
		uint32_t buf[3] = {2, 0, (uint32_t)(uintptr_t)""};
		TriggerOnWord(poll, 0x462, buf);
		if (thread && thread->HasCallStackRef())
			return;
		if ((int)parameters[0x1d8 / sizeof(uint32_t)] < (int)parameters[0x1c0 / sizeof(uint32_t)])
			return;
		node->_86B4B0(0x6e);
		parameters[0x1d8 / sizeof(uint32_t)] -= parameters[0x1c0 / sizeof(uint32_t)];
		ScriptThread::CurrentScriptNode = node;
		Local_64E270(thread, nullptr);
	}

	//  Purpose: paired state for method 0x43F (@0x64F590,
	//  objdump): runs Local_64ED10(thread, 0), then Decreases.
	static void State_64F590(ScriptThread* thread, void*)
	{
		Local_64ED10(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x43D (@0x64CDC0,
	//  objdump): runs Local_64C690(thread, 0), then Decreases.
	static void State_64CDC0(ScriptThread* thread, void*)
	{
		Local_64C690(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x43E (@0x64CDE0,
	//  objdump): runs Local_64C4E0(thread, 0), then Decreases.
	static void State_64CDE0(ScriptThread* thread, void*)
	{
		Local_64C4E0(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: unregistered helper @0x64C840 (cdecl (thread,
	//  0); called by State_64F4D0 and State_64F510; objdump):
	//  resets the score-notification truth lists. Journals 6,
	//  clears (op3) the params+0x38 list(truth)
	//  (GlobalScriptsArray[334]); journals 5, clears the
	//  params+0x34 list; pushes 0 (op9) onto params+0x38 0x85
	//  (133) times (journal 6 each) and onto params+0x34 0x240
	//  (576) times (journal 5 each); journals 0x65, sets
	//  params+0x1B4 = 100 (journal 0x66), params+0x1B8 = 100
	//  (journal 0x67), params+0x1BC = 100.
	static void Local_64C840(ScriptThread*, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];

		node->_86B4B0(6);
		ListClearOf(type334, parameters[0x38 / sizeof(uint32_t)]);
		node->_86B4B0(5);
		ListClearOf(type334, parameters[0x34 / sizeof(uint32_t)]);
		for (int i = 0; i < 0x85; ++i)
		{
			node->_86B4B0(6);
			ListPushBackOf(type334, parameters[0x38 / sizeof(uint32_t)], 0);
		}
		for (int i = 0; i < 0x240; ++i)
		{
			node->_86B4B0(5);
			ListPushBackOf(type334, parameters[0x34 / sizeof(uint32_t)], 0);
		}
		node->_86B4B0(0x65);
		parameters[0x1b4 / sizeof(uint32_t)] = 100;
		node->_86B4B0(0x66);
		parameters[0x1b8 / sizeof(uint32_t)] = 100;
		node->_86B4B0(0x67);
		parameters[0x1bc / sizeof(uint32_t)] = 100;
	}

	//  Purpose: unregistered helper @0x64EDD0 (cdecl (thread,
	//  0); sole caller State_64F510; objdump): resets the
	//  record counters after polling the Cache258 node's live
	//  value. Journals 0xFC on CacheScriptNode; polls property
	//  0x619 (@86A6A0) on element 20 of the Cache params+0x470
	//  list(entity) (native raw offset 80*[type65+0x24] into
	//  [[list+4]+4]; repo op10 index 20 approximation);
	//  journals 2 on the Cache258 node and stores the poll
	//  float into its params+0x1C; journals 9 on Cache258;
	//  journals 0x10 on the current node and stores the poll
	//  float into Cache258 params+0x38. Then, on the current
	//  node's params (store before its journal, native order):
	//  +0x60/+0x64/+0x68/+0x6C = 0 (journals 0x11/0x12/0x13/
	//  0x0F), +0x5C = -1 (0x5C), +0x190/+0x194/+0x198/+0x19C/
	//  +0x1A0 = 0 (0x5D..0x61), +0x1A4 = 1 (0x69),
	//  +0x1C4/+0x1C8/+0x1CC/+0x1D0/+0x1D4/+0x1D8 = 0
	//  (0x6A..0x6F), +0x1DC/+0x1E0/+0x1E4/+0x1E8/+0x1EC/
	//  +0x1F0/+0x1F4 = 1 (0x70..0x75, with +0x1F4 stored after
	//  the last journal). Operates on the player-status
	//  record's counter block.
	static void Local_64EDD0(ScriptThread*, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		Node* const cache258 = ParamNode(CacheScriptNode, 0x258);

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xfc);
		uint32_t poll = 0;
		if (Node* elem20 = (Node*)(uintptr_t)ListElemWordOf(list65, ParamWord(CacheScriptNode, 0x470), 20))
			PollWord_86A6A0(elem20, 0x619, poll);
		if (cache258)
		{
			cache258->_86B4B0(2);
			if (cache258->m_Parameters)
				*(float*)&cache258->m_Parameters[0x1c / sizeof(uint32_t)] = *(float*)&poll;
			cache258->_86B4B0(9);
		}
		node->_86B4B0(0x10);
		if (cache258 && cache258->m_Parameters)
			*(float*)&cache258->m_Parameters[0x38 / sizeof(uint32_t)] = *(float*)&poll;

		struct ResetWord { int off; uint32_t value; int journal; };
		const ResetWord resets[] = {
			{0x60, 0, 0x11}, {0x64, 0, 0x12}, {0x68, 0, 0x13}, {0x6c, 0, 0x0f},
			{0x5c, 0xffffffffu, 0x5c},
			{0x190, 0, 0x5d}, {0x194, 0, 0x5e}, {0x198, 0, 0x5f}, {0x19c, 0, 0x60},
			{0x1a0, 0, 0x61}, {0x1a4, 1, 0x69},
			{0x1c4, 0, 0x6a}, {0x1c8, 0, 0x6b}, {0x1cc, 0, 0x6c}, {0x1d0, 0, 0x6d},
			{0x1d4, 0, 0x6e}, {0x1d8, 0, 0x6f},
			{0x1dc, 1, 0x70}, {0x1e0, 1, 0x71}, {0x1e4, 1, 0x72},
			{0x1e8, 1, 0x73}, {0x1ec, 1, 0x74}, {0x1f0, 1, 0x75},
		};
		for (const ResetWord& r : resets)
		{
			parameters[r.off / sizeof(uint32_t)] = r.value;
			node->_86B4B0(r.journal);
		}
		parameters[0x1f4 / sizeof(uint32_t)] = 1;
	}

	//  Purpose: unregistered helper @0x64EFE0 (cdecl (thread,
	//  pair); sole caller Local_64F160; objdump, structural):
	//  walks a node chain collecting two properties per node
	//  into a temp list(integer) (GlobalScriptsArray[216]),
	//  then pushes that temp list onto the current node's
	//  params+0x58 list(list(integer)) (GlobalScriptsArray[58],
	//  op9). Entry: ReturnNew an empty list216 temp, advance
	//  pair under CommonScriptNode (@629A10); bail on a saved
	//  callstack ref or a zero result. Loop: clear the temp
	//  (op3), poll property 0 (@869E80) on the result node and
	//  push it (op9), poll property 0x13B6 (@86A6A0) and push
	//  it, journal 0xE on the entry current node, push_back the
	//  temp list word onto params+0x58, advance pair[1] = the
	//  result node's next sibling (@629A10 under Common);
	//  bail on saved ref or zero. Deletes the temp list at the
	//  exit. APPROXIMATION: native stack-temporary aliasing
	//  (the temp list word is reused in the pair slots across
	//  the two @629A10 advances) is modelled here as a plain
	//  cursor walk; the poll/push/journal sequence above is
	//  the decoded native order.
	static void Local_64EFE0(ScriptThread* thread, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const entryNode = ScriptThread::CurrentScriptNode;
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		DataType* const type58 = (DataType*)GlobalScriptsArray[58];
		uint32_t tmpList = 0;
		if (type216)
			type216->ReturnNew(&tmpList);

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_629A10(thread, pair);
		uint32_t result = pair[0];
		if (thread && thread->HasCallStackRef())
		{
			if (type216 && tmpList)
				type216->Delete((char*)&tmpList);
			return;
		}
		while (result != 0)
		{
			Node* resultNode = (Node*)(uintptr_t)result;
			ListClearOf(type216, tmpList);
			uint32_t poll = 0;
			PollWord_869E80(resultNode, 0, poll);
			ListPushBackOf(type216, tmpList, poll);
			PollWord_86A6A0(resultNode, 0x13b6, poll);
			ListPushBackOf(type216, tmpList, poll);
			if (entryNode)
				entryNode->_86B4B0(0xe);
			ListPushBackOf(type58, ParamWord(entryNode, 0x58), tmpList);
			pair[1] = resultNode ? (uint32_t)(uintptr_t)resultNode->m_NextSibling : 0;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629A10(thread, pair);
			if (thread && thread->HasCallStackRef())
				break;
			result = pair[0];
		}
		if (type216 && tmpList)
			type216->Delete((char*)&tmpList);
	}

	//  Purpose: unregistered helper @0x64F160 (cdecl (thread,
	//  0); called by State_64F4D0 and State_64F510; objdump,
	//  structural): rebuilds the award dictionary list.
	//  Allocates a 4-word s_overall_award struct (type
	//  GlobalScriptsArray[72] @A3B8C4, ReturnNew @87AE70 at
	//  slot temp34). Journals 4, stores params+0x30 = 0
	//  (journal 0xF), params+0x5C = -1 (journal 0xE); clears
	//  (op3) the params+0x58 list58, journals 0xC and clears
	//  the params+0x50 list334, journals 0xD and clears the
	//  params+0x54 list91. Loop: while the local counter is
	//  <= Common params+0x16C - 1 (signed): journal 0xC, push
	//  0 (op9) onto params+0x50, counter++. Journals 1,
	//  params+0x24 = 0. FindNode_Impl (@88EB60)
	//  "OverallAwardDict" (@9C1454) on the Cache
	//  params+0x374 node into a temp; bail on saved ref to the
	//  Delete tail. When found: journal 2, clear (op3) the
	//  params+0x28 list368, advance its first child under
	//  Common (@629A10), bail on saved ref, run Local_64EFE0
	//  on the pair, then walk the sibling chain advancing via
	//  @629A10 under Common: poll 0x85F (@86A6A0) and polls
	//  1/2/3 (@869E80) on each cursor node into award words
	//  0..3, journal 2, push_back the award struct (op9) onto
	//  params+0x28. Tail (also on not-found): journal 2,
	//  count = count(params+0x28 list368); journal 3 and
	//  params+0x2C = (count > 0 ? 0 : -1); journal 0x77,
	//  params+0x1FC = 0x65 (101); journal 0x78, params+0x200 =
	//  0x6F (111). Deletes the award struct (@87AE10) on every
	//  exit. APPROXIMATION: the per-node struct-fill loop's
	//  exact cursor advance/@629A10 pair aliasing (@64F380..
	//  @64F44E) is modelled as a plain sibling walk with the
	//  decoded poll/journal counts; the entry segment, clears,
	//  push-0 loop, find, and tail are decoded as above.
	static void Local_64F160(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		DataType* const type58 = (DataType*)GlobalScriptsArray[58];
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		DataType* const type91 = (DataType*)GlobalScriptsArray[91];
		DataType* const type368 = (DataType*)GlobalScriptsArray[368];
		DataType* const type72 = (DataType*)GlobalScriptsArray[72];

		//  The award record is a 4-field s_overall_award struct
		//  (TargetScore, OverallAwardType, AwardString, TutAwardString)
		//  and the port stores struct records inline, so the storage has to
		//  be a full-width record rather than a single word: passing one
		//  uint32_t here is what made ReturnNew memset/construct past the
		//  stack slot (ASan stack-buffer-overflow, 16-byte write).
		uint32_t awardBlock[8] = {};
		uint32_t* award = awardBlock;
		if (type72)
		{
			const unsigned int words = (type72->TypeId == DataType::TYPE_STRUCT)
				? static_cast<StructType*>(type72)->GetRecordWords()
				: (unsigned int)type72->Size;
			if (words > (sizeof(awardBlock) / sizeof(awardBlock[0])))
			{
				//  Unexpectedly wide struct definition: fall back to heap
				//  storage so the field construction stays in bounds.
				award = new uint32_t[words]();
				type72->ReturnNew(award);
			}
			else
			{
				type72->ReturnNew(awardBlock);
			}
		}

		node->_86B4B0(4);
		parameters[0x30 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0xf);
		parameters[0x5c / sizeof(uint32_t)] = 0xffffffffu;
		node->_86B4B0(0xe);
		ListClearOf(type58, parameters[0x58 / sizeof(uint32_t)]);
		node->_86B4B0(0xc);
		ListClearOf(type334, parameters[0x50 / sizeof(uint32_t)]);
		node->_86B4B0(0xd);
		ListClearOf(type91, parameters[0x54 / sizeof(uint32_t)]);

		for (int counter = 0;;)
		{
			const int limit = (int)ParamWord(CommonScriptNode, 0x16c) - 1;
			if (counter > limit)
				break;
			node->_86B4B0(0xc);
			ListPushBackOf(type334, parameters[0x50 / sizeof(uint32_t)], 0);
			++counter;
			if (counter > (int)ParamWord(CommonScriptNode, 0x16c) - 1)
				break;
		}

		node->_86B4B0(1);
		parameters[0x24 / sizeof(uint32_t)] = 0;

		int findArgs[2] = {0, (int)(uintptr_t)"OverallAwardDict"};
		if (Node* cache374 = ParamNode(CacheScriptNode, 0x374))
			cache374->FindNode_Impl(findArgs);
		const uint32_t found = (uint32_t)findArgs[0];

		bool bail = false;
		if (thread && thread->HasCallStackRef())
			bail = true;
		else if (found != 0)
		{
			node->_86B4B0(2);
			ListClearOf(type368, parameters[0x28 / sizeof(uint32_t)]);
			Node* foundNode = (Node*)(uintptr_t)found;
			uint32_t pair[2] = {0, foundNode ? (uint32_t)(uintptr_t)foundNode->m_FirstChild : 0};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629A10(thread, pair);
			if (thread && thread->HasCallStackRef())
				bail = true;
			else
			{
				uint32_t cursor = pair[0];
				if (cursor != 0)
				{
					ScriptThread::CurrentScriptNode = node;
					Local_64EFE0(thread, pair);
					if (thread && thread->HasCallStackRef())
						bail = true;
				}
				while (!bail && cursor != 0)
				{
					Node* cursorNode = (Node*)(uintptr_t)cursor;
					pair[1] = cursorNode ? (uint32_t)(uintptr_t)cursorNode->m_NextSibling : 0;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_629A10(thread, pair);
					if (thread && thread->HasCallStackRef())
					{
						bail = true;
						break;
					}
					cursor = pair[0];
					if (cursor == 0)
						break;
					cursorNode = (Node*)(uintptr_t)cursor;
					uint32_t poll = 0;
					PollWord_86A6A0(cursorNode, 0x85f, poll);
					award[0] = poll;
					PollWord_869E80(cursorNode, 1, poll);
					award[1] = poll;
					PollWord_869E80(cursorNode, 2, poll);
					award[2] = poll;
					PollWord_869E80(cursorNode, 3, poll);
					award[3] = poll;
					node->_86B4B0(2);
					ListPushBackOf(type368, parameters[0x28 / sizeof(uint32_t)],
						(uint32_t)(uintptr_t)award);
					if (thread && thread->HasCallStackRef())
					{
						bail = true;
						break;
					}
				}
			}
		}

		if (!bail)
		{
			if (found != 0)
				node->_86B4B0(2);
			const int count = ListCountOf(type368, parameters[0x28 / sizeof(uint32_t)]);
			node->_86B4B0(3);
			parameters[0x2c / sizeof(uint32_t)] = (count > 0) ? 0 : 0xffffffffu;
			node->_86B4B0(0x77);
			parameters[0x1fc / sizeof(uint32_t)] = 0x65;
			node->_86B4B0(0x78);
			parameters[0x200 / sizeof(uint32_t)] = 0x6f;
		}

		if (type72)
			type72->Delete((char*)award);
		if (award != awardBlock)
			delete[] award;
	}

	//  Purpose: paired state for method 0x13A (@0x64F4D0,
	//  objdump): runs Local_64C840(thread, 0); when the thread
	//  has no saved callstack ref, restores CurrentScriptNode
	//  to the entry node and runs Local_64F160(thread, 0);
	//  then Decreases.
	static void State_64F4D0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Local_64C840(thread, nullptr);
		if (thread && !thread->HasCallStackRef())
		{
			ScriptThread::CurrentScriptNode = node;
			Local_64F160(thread, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: unregistered helper @0x64EDD0 caller state for
	//  method 0x2BE (@0x64F510, objdump): runs Local_64EDD0,
	//  then Local_64C840, then Local_64F160, each gated on the
	//  thread having no saved callstack ref (CurrentScriptNode
	//  restored to the entry node before the last two), then
	//  Decreases.
	static void State_64F510(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Local_64EDD0(thread, nullptr);
		if (thread && !thread->HasCallStackRef())
		{
			ScriptThread::CurrentScriptNode = node;
			Local_64C840(thread, nullptr);
			if (!thread->HasCallStackRef())
			{
				ScriptThread::CurrentScriptNode = node;
				Local_64F160(thread, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: unregistered mega-helper @0x64CEF0 (cdecl
	//  (thread, pair); sole caller State_64F560; objdump,
	//  entry segment only): journals 1 on the current node,
	//  params+0x24 += pair[0] (the delta), journals 2, bails
	//  when params+0x2C (award cursor) is -1 or at/over the
	//  count of the params+0x28 list368, journals 2 again, and
	//  bails when element[cursor] word0 < params+0x24.
	//  APPROXIMATION: the award-claim cascade that follows
	//  (@0x64CEF0+0x150..0x64DFB0, several hundred instructions
	//  switching over element fields with polls/triggers/
	//  list ops) was not decoded in this pass; the decoded
	//  entry segment (journals, the params+0x24 add, and the
	//  cursor/threshold gates) is preserved above.
	static void Local_64CEF0(ScriptThread*, int* pair)
	{
		if (!pair)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		DataType* const list368 = (DataType*)GlobalScriptsArray[368];
		node->_86B4B0(1);
		parameters[0x24 / sizeof(uint32_t)] += (uint32_t)pair[0];
		node->_86B4B0(2);
		const int cursor = (int)parameters[0x2c / sizeof(uint32_t)];
		if (cursor == -1)
			return;
		const uint32_t listWord = parameters[0x28 / sizeof(uint32_t)];
		if (cursor >= ListCountOf(list368, listWord))
			return;
		node->_86B4B0(2);
		const uint32_t elem0 = ListElemWordOf(list368, listWord, cursor);
		if ((int)elem0 < (int)parameters[0x24 / sizeof(uint32_t)])
			return;
		//  Award-claim cascade not decoded; see comment above.
	}

	//  Purpose: paired state for method 0x25F (@0x64F560,
	//  objdump): runs Local_64CEF0(thread, pair) with
	//  pair[0] = *args (the delta word, stored into the args
	//  slot by native), then Decreases.
	static void State_64F560(ScriptThread* thread, void* args)
	{
		int pair[2] = {args ? *(const int*)args : 0, args ? ((const int*)args)[1] : 0};
		Local_64CEF0(thread, pair);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: unregistered helper @0x64DC40 (cdecl (thread,
	//  pair); called by Local_64DFC0 and Local_64F5B0;
	//  objdump, entry segment): journals 2 twice on the
	//  Common84 -> +0x6C node, journals 0xCF on CacheScriptNode,
	//  polls property 0xA76 (@86A6A0) on element pair[0] of the
	//  Cache params+0x3BC list(entity), computes
	//  list216 element[pair[0]] - poll on the Common6C node's
	//  params+0x14 list(integer) (native raw [[word+0xC]+4]+4
	//  addressing; repo op10 on the handle word here), assigns
	//  it back at pair[0] (op11), and journals 2 on the
	//  Common6C node again. APPROXIMATION: the segment after
	//  @0x64DD2A (further polls/list ops in the same template
	//  as Local_64F5B0's tail) was not decoded in this pass.
	static void Local_64DC40(ScriptThread*, int* pair)
	{
		if (!pair)
			return;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		Node* const node6c = Common84To(0x6c);
		if (node6c)
			node6c->_86B4B0(2);
		if (node6c)
			node6c->_86B4B0(2);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xcf);
		const int index = pair[0];
		uint32_t poll = 0;
		if (Node* elem = (Node*)(uintptr_t)ListElemWordOf(list65, ParamWord(CacheScriptNode, 0x3bc), index))
			PollWord_86A6A0(elem, 0xa76, poll);
		const uint32_t listWord = ParamWord(node6c, 0x14);
		const uint32_t value = ListElemWordOf(type216, listWord, index) - poll;
		ListAssignOf(type216, listWord, index, value);
		if (node6c)
			node6c->_86B4B0(2);
	}

	//  Purpose: unregistered helper @0x64DFC0 (cdecl (thread,
	//  pair); called by State_64F780 for ids 0x13/0x14/0x15/
	//  0x17/0x21; objdump): reads flag = (Common84 -> +0x48
	//  node's params+0x6C == 0x11). Dispatch on pair[0]:
	//  0x13 journal 0x5C, index 0, params+0x190 = 1;
	//  0x14 journal 0x5D, index 1, params+0x194 = 1;
	//  0x15 journal 0x5E, index 6, params+0x198 = 1;
	//  0x21 journal 0x5F, index 5, params+0x19C = 1;
	//  0x17 journal 0x60, index 3, params+0x1A0 = 1; other ids
	//  return. Then runs Local_64DC40 with {index} under the
	//  current node; bails on a saved callstack ref. When
	//  flag == 0: sends -15 {index, 1, 0} (@869E60) to the
	//  Common6C node, bails on saved ref, sends -18 (null) to
	//  it, returns. When flag != 0: journals 2 on Common6C,
	//  journals 0xCF on Cache, polls 0x1F0 (@86A6A0) on
	//  Cache3BC element[index], assigns truth 1 (op11,
	//  GlobalScriptsArray[334]) at pollOut in the Common6C
	//  params+0x14 list, journals 6 on the Common48 node,
	//  polls property 0x14 (@869E80) on element 5 of its
	//  params+0x28 list65 into poll14, journals 0x14 on that
	//  element node, journals 0xCF on Cache, polls 0x1F0 again,
	//  and push_backs (op9, GlobalScriptsArray[216]) the
	//  second poll onto the poll14 list word.
	static void Local_64DFC0(ScriptThread* thread, int* pair)
	{
		if (!pair)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		const bool flag = ParamWord(Common84To(0x48), 0x6c) == 0x11;
		int index = 0;
		switch (pair[0])
		{
		case 0x13:
			node->_86B4B0(0x5c); index = 0;
			parameters[0x190 / sizeof(uint32_t)] = 1; break;
		case 0x14:
			node->_86B4B0(0x5d); index = 1;
			parameters[0x194 / sizeof(uint32_t)] = 1; break;
		case 0x15:
			node->_86B4B0(0x5e); index = 6;
			parameters[0x198 / sizeof(uint32_t)] = 1; break;
		case 0x21:
			node->_86B4B0(0x5f); index = 5;
			parameters[0x19c / sizeof(uint32_t)] = 1; break;
		case 0x17:
			node->_86B4B0(0x60); index = 3;
			parameters[0x1a0 / sizeof(uint32_t)] = 1; break;
		default:
			return;
		}
		int indexPair[1] = {index};
		ScriptThread::CurrentScriptNode = node;
		Local_64DC40(thread, indexPair);
		if (thread && thread->HasCallStackRef())
			return;
		Node* const node6c = Common84To(0x6c);
		if (!flag)
		{
			uint32_t buf[3] = {(uint32_t)index, 1, 0};
			SendScript_869E60(node6c, -15, buf);
			if (thread && thread->HasCallStackRef())
				return;
			SendScript_869E60(node6c, -18, nullptr);
			return;
		}
		if (node6c)
			node6c->_86B4B0(2);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xcf);
		uint32_t pollOut = 0;
		if (Node* elem = (Node*)(uintptr_t)ListElemWordOf(list65, ParamWord(CacheScriptNode, 0x3bc), index))
			PollWord_86A6A0(elem, 0x1f0, pollOut);
		ListAssignOf(type334, ParamWord(node6c, 0x14), (int)pollOut, 1);
		Node* const node48 = Common84To(0x48);
		if (node48)
			node48->_86B4B0(6);
		Node* elem5 = (Node*)(uintptr_t)ListElemWordOf(list65, ParamWord(node48, 0x28), 5);
		uint32_t poll14 = 0;
		PollWord_869E80(elem5, 0x14, poll14);
		if (elem5)
			elem5->_86B4B0(0x14);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xcf);
		uint32_t pollOut2 = 0;
		if (Node* elem = (Node*)(uintptr_t)ListElemWordOf(list65, ParamWord(CacheScriptNode, 0x3bc), index))
			PollWord_86A6A0(elem, 0x1f0, pollOut2);
		ListPushBackOf(type216, poll14, pollOut2);
	}

	//  Purpose: unregistered helper @0x64F5B0 (cdecl (thread,
	//  pair); called by State_64F780 for ids 5..0x12/0x2D/0x2E;
	//  objdump): maps pair[0] to an index (5->0, 6->1, 7->2,
	//  8->3, 9->4, 0xA->5, 0xB->6, 0xC->7, 0xD->8, 0xE->9,
	//  0xF->10, 0x10->11, 0x11->12, 0x12->13, 0x2D->18,
	//  0x2E->19; other ids return). Journals 2 twice on the
	//  Common6C node, journals 0xCF on Cache, polls 0xA76
	//  (@86A6A0) on Cache3BC element[index], adds it to
	//  element[index] of the Common6C params+0x14
	//  list(integer) (native raw [[word+0xC]+4]+4 addressing;
	//  repo op10 on the handle here), assigns the sum back at
	//  index (op11, GlobalScriptsArray[216]), restores
	//  CurrentScriptNode to the entry node, and runs
	//  Local_64DC40 with {index}.
	static void Local_64F5B0(ScriptThread* thread, int* pair)
	{
		if (!pair)
			return;
		Node* entryNode = ScriptThread::CurrentScriptNode;
		int index = -1;
		switch (pair[0])
		{
		case 5: index = 0; break;
		case 6: index = 1; break;
		case 7: index = 2; break;
		case 8: index = 3; break;
		case 9: index = 4; break;
		case 0xa: index = 5; break;
		case 0xb: index = 6; break;
		case 0xc: index = 7; break;
		case 0xd: index = 8; break;
		case 0xe: index = 9; break;
		case 0xf: index = 10; break;
		case 0x10: index = 11; break;
		case 0x11: index = 12; break;
		case 0x12: index = 13; break;
		case 0x2d: index = 18; break;
		case 0x2e: index = 19; break;
		default: return;
		}
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		Node* const node6c = Common84To(0x6c);
		if (node6c)
			node6c->_86B4B0(2);
		if (node6c)
			node6c->_86B4B0(2);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xcf);
		uint32_t poll = 0;
		if (Node* elem = (Node*)(uintptr_t)ListElemWordOf(list65, ParamWord(CacheScriptNode, 0x3bc), index))
			PollWord_86A6A0(elem, 0xa76, poll);
		const uint32_t listWord = ParamWord(node6c, 0x14);
		const uint32_t value = ListElemWordOf(type216, listWord, index) + poll;
		ListAssignOf(type216, listWord, index, value);
		int indexPair[1] = {index};
		ScriptThread::CurrentScriptNode = entryNode;
		Local_64DC40(thread, indexPair);
	}

	//  Purpose: unregistered helper @0x64E560 (cdecl (thread,
	//  pair); called by State_64F780 for ids 0x19/0x1A/0x1B/
	//  0x1C/0x1E/0x1F/0x20/0x2A/0x2B/0x2C; objdump, structural):
	//  increments a list(integer) entry on the Common84 ->
	//  +0x8C node. Per case (index table at the tail stores
	//  0x19->1, 0x1A->3, 0x1B->4, 0x1C->5, 0x1E->6, 0x1F->2,
	//  0x20->9, 0x2A->8, 0x2B->10, 0x2C->1): polls property 4
	//  (@869E80) on the 8C node into tempA (journal 4), polls 4
	//  into tempB (journal 4); most cases then compare a
	//  tempB-list element against a tempA-list element and
	//  bail to the exit when tempB >= tempA (decoded for 0x2C:
	//  element0 compare, jge exit @64E634); poll 4 into tempA
	//  again (journal 4), poll 4 into tempB again (journal 4);
	//  then the common tail (@64EC80/@64ECEE): value =
	//  list216 element[index] of tempB + 1, assigned (op11,
	//  GlobalScriptsArray[216]) into tempA's list at index.
	//  Case 0x19 has no compare segment and goes straight
	//  from the first two polls to the tail. APPROXIMATION:
	//  the per-case compare segment (@64E609-style raw
	//  [[list+4]+4] element reads) is implemented only for
	//  0x2C where it was decoded; the poll/journal/tail
	//  sequence and index table above are the decoded native
	//  shape for every case.
	static void Local_64E560(ScriptThread*, int* pair)
	{
		if (!pair)
			return;
		int index = -1;
		bool hasCompare = false;
		switch (pair[0])
		{
		case 0x19: index = 1; break;
		case 0x1a: index = 3; hasCompare = true; break;
		case 0x1b: index = 4; hasCompare = true; break;
		case 0x1c: index = 5; hasCompare = true; break;
		case 0x1e: index = 6; hasCompare = true; break;
		case 0x1f: index = 2; hasCompare = true; break;
		case 0x20: index = 9; hasCompare = true; break;
		case 0x2a: index = 8; hasCompare = true; break;
		case 0x2b: index = 10; hasCompare = true; break;
		case 0x2c: index = 1; hasCompare = true; break;
		default: return;
		}
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		Node* const node8c = Common84To(0x8c);
		uint32_t tempA = 0, tempB = 0;
		PollWord_869E80(node8c, 4, tempA);
		if (node8c)
			node8c->_86B4B0(4);
		PollWord_869E80(node8c, 4, tempB);
		if (node8c)
			node8c->_86B4B0(4);
		if (hasCompare && pair[0] == 0x2c)
		{
			const int elemB = (int)ListElemWordOf(type216, tempB, 0);
			const int elemA = (int)ListElemWordOf(type216, tempA, 0);
			if (elemB >= elemA)
				return;
		}
		if (pair[0] != 0x19)
		{
			PollWord_869E80(node8c, 4, tempA);
			if (node8c)
				node8c->_86B4B0(4);
			PollWord_869E80(node8c, 4, tempB);
			if (node8c)
				node8c->_86B4B0(4);
		}
		const uint32_t value = ListElemWordOf(type216, tempB, index) + 1;
		ListAssignOf(type216, tempA, index, value);
	}

	//  Purpose: paired state for method 0x315 (@0x64CA10,
	//  objdump): journals 5 on the current node, push_backs 0
	//  (op9, GlobalScriptsArray[334] list(truth)) onto the
	//  params+0x34 list, then branches on args[1]: == 0x14
	//  journals 7 and increments params+0x3C, otherwise
	//  journals 8 and increments params+0x40. Journals 5
	//  again, writes count(params+0x34 list) - 1 (native
	//  [list+8]/[type+0x24] divide, repo op5) to *args, and
	//  Decreases.
	static void State_64CA10(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		node->_86B4B0(5);
		ListPushBackOf(type334, parameters[0x34 / sizeof(uint32_t)], 0);
		if (args && ((const int*)args)[1] == 0x14)
		{
			node->_86B4B0(7);
			parameters[0x3c / sizeof(uint32_t)]++;
		}
		else
		{
			node->_86B4B0(8);
			parameters[0x40 / sizeof(uint32_t)]++;
		}
		node->_86B4B0(5);
		if (args)
			*(int*)args = ListCountOf(type334, parameters[0x34 / sizeof(uint32_t)]) - 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x316 (@0x64CAA0,
	//  objdump): journals 6, push_backs 0 (op9, type334) onto
	//  the params+0x38 list, then branches on args[1]:
	//  == 2 journals 9 and increments params+0x44; == 0x12
	//  journals 0xA and increments params+0x48; == 0x13
	//  journals 0xB and increments params+0x4C; otherwise
	//  nothing. Journals 6 again, writes
	//  count(params+0x38 list) - 1 to *args, Decreases.
	static void State_64CAA0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		node->_86B4B0(6);
		ListPushBackOf(type334, parameters[0x38 / sizeof(uint32_t)], 0);
		const int arg1 = args ? ((const int*)args)[1] : 0;
		if (arg1 == 2)
		{
			node->_86B4B0(9);
			parameters[0x44 / sizeof(uint32_t)]++;
		}
		else if (arg1 == 0x12)
		{
			node->_86B4B0(0xa);
			parameters[0x48 / sizeof(uint32_t)]++;
		}
		else if (arg1 == 0x13)
		{
			node->_86B4B0(0xb);
			parameters[0x4c / sizeof(uint32_t)]++;
		}
		node->_86B4B0(6);
		if (args)
			*(int*)args = ListCountOf(type334, parameters[0x38 / sizeof(uint32_t)]) - 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x221 (@0x64CB50,
	//  objdump): copies args {word0, word1} into the slot4
	//  s_scorenotification buffer, journals 0xD on the current
	//  node, push_backs (op9, GlobalScriptsArray[91]
	//  list(s_scorenotification)) the slot4 buffer onto the
	//  params+0x54 list, and Decreases.
	static void State_64CB50(ScriptThread* thread, void* args)
	{
		if (!thread)
			return;
		uint32_t* buf = (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(4);
		if (buf && args)
		{
			buf[0] = ((const uint32_t*)args)[0];
			buf[1] = ((const uint32_t*)args)[1];
		}
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0xd);
			DataType* const type91 = (DataType*)GlobalScriptsArray[91];
			ListPushBackOf(type91, node->m_Parameters[0x54 / sizeof(uint32_t)],
				(uint32_t)(uintptr_t)buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x540 (@0x64CBC0,
	//  objdump): scans the params+0x54 list91
	//  (GlobalScriptsArray[91]) for elements whose first word
	//  equals *args, erasing each match (op4). Slot5 is the
	//  cursor (starts 0). Journals 0xD before the bounds check,
	//  per iteration, on a match, and at each loop end. The
	//  cursor increments after a match as well (native quirk:
	//  the element shifting into the erased slot is skipped),
	//  and after a non-match. Ends DecreaseStateMessageCount.
	static void State_64CBC0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		DataType* const type91 = (DataType*)GlobalScriptsArray[91];
		const uint32_t listWord = parameters[0x54 / sizeof(uint32_t)];
		int& cursor = thread->CurrentLocalSlot(5);
		cursor = 0;
		node->_86B4B0(0xd);
		if (cursor > ListCountOf(type91, listWord) - 1)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		for (;;)
		{
			node->_86B4B0(0xd);
			const uint32_t elem0 = ListElemWordOf(type91, listWord, cursor);
			if (args && elem0 == ((const uint32_t*)args)[0])
			{
				node->_86B4B0(0xd);
				ListEraseOf(type91, listWord, cursor);
			}
			else
			{
				++cursor;
			}
			++cursor;
			node->_86B4B0(0xd);
			if (!(cursor <= ListCountOf(type91, listWord) - 1))
				break;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x351 (@0x64CCF0,
	//  objdump): sends -16 {1} (@869E60) to the Common84 ->
	//  +0x6C node; when the thread has no saved callstack ref,
	//  sends -24 (null) to the Common84 -> +0x8C node. Ends
	//  DecreaseStateMessageCount.
	static void State_64CCF0(ScriptThread* thread, void*)
	{
		int buf[1] = {1};
		SendScript_869E60(Common84To(0x6c), -16, buf);
		if (thread && !thread->HasCallStackRef())
			SendScript_869E60(Common84To(0x8c), -24, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x353 (@0x64CD60,
	//  objdump): sends -17 (null) (@869E60) to the Common84 ->
	//  +0x6C node; when the thread has no saved callstack ref,
	//  sends -5 (null) to the Common84 -> +0x8C node. Ends
	//  DecreaseStateMessageCount (tail jmp @48CD50).
	static void State_64CD60(ScriptThread* thread, void*)
	{
		SendScript_869E60(Common84To(0x6c), -17, nullptr);
		if (thread && !thread->HasCallStackRef())
			SendScript_869E60(Common84To(0x8c), -5, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x434 (@0x64F780,
	//  objdump): status-effect dispatch on *args. 0 sets
	//  slot6 = 2. 1: journals 0x6C, params+0x1D0++, journal
	//  0x69, params+0x1C4++, runs Local_64C4E0. 0x22: journals
	//  0x6D, params+0x1D4++, journal 0x6A, params+0x1C8++,
	//  runs Local_64C690. 0x26: journals 0x6E, params+0x1D8++,
	//  journal 0x6B, params+0x1CC++, runs Local_64ED10.
	//  2/3/4 run Local_64C250({id}); 5..0x12 and 0x2D/0x2E run
	//  Local_64F5B0({id}); 0x13/0x14/0x15/0x21/0x17 run
	//  Local_64DFC0({id}); 0x19/0x1A/0x1B/0x1C/0x1E/0x1F/0x20/
	//  0x2A/0x2B/0x2C run Local_64E560({id}). 0x18: journals 3
	//  on the Cache params+0x258 node, zeroes its float
	//  params+0x20, and TriggerGlobalScript(0x3C4, null)
	//  (@86A340) on the Cache264 -> +0x10 node. Every path
	//  (including unmatched ids) ends DecreaseStateMessageCount.
	static void State_64F780(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		const int id = args ? *(const int*)args : 0;
		int pair[1] = {id};

		if (id == 0)
		{
			thread->CurrentLocalSlot(6) = 2;
		}
		else if (id == 1)
		{
			node->_86B4B0(0x6c);
			parameters[0x1d0 / sizeof(uint32_t)]++;
			node->_86B4B0(0x69);
			parameters[0x1c4 / sizeof(uint32_t)]++;
			ScriptThread::CurrentScriptNode = node;
			Local_64C4E0(thread, nullptr);
		}
		else if (id == 0x22)
		{
			node->_86B4B0(0x6d);
			parameters[0x1d4 / sizeof(uint32_t)]++;
			node->_86B4B0(0x6a);
			parameters[0x1c8 / sizeof(uint32_t)]++;
			ScriptThread::CurrentScriptNode = node;
			Local_64C690(thread, nullptr);
		}
		else if (id == 0x26)
		{
			node->_86B4B0(0x6e);
			parameters[0x1d8 / sizeof(uint32_t)]++;
			node->_86B4B0(0x6b);
			parameters[0x1cc / sizeof(uint32_t)]++;
			ScriptThread::CurrentScriptNode = node;
			Local_64ED10(thread, nullptr);
		}
		else if (id == 2 || id == 3 || id == 4)
		{
			Local_64C250(thread, pair);
		}
		else if ((id >= 5 && id <= 0x12) || id == 0x2d || id == 0x2e)
		{
			Local_64F5B0(thread, pair);
		}
		else if (id == 0x13 || id == 0x14 || id == 0x15 || id == 0x21 || id == 0x17)
		{
			Local_64DFC0(thread, pair);
		}
		else if (id == 0x18)
		{
			Node* cache258 = ParamNode(CacheScriptNode, 0x258);
			if (cache258)
			{
				cache258->_86B4B0(3);
				if (cache258->m_Parameters)
					*(float*)&cache258->m_Parameters[0x20 / sizeof(uint32_t)] = 0.0f;
			}
			if (Node* target = Cache264To(0x10))
				target->TriggerGlobalScript(0x3c4, nullptr);
		}
		else if (id == 0x19 || id == 0x1a || id == 0x1b || id == 0x1c || id == 0x1e ||
			id == 0x1f || id == 0x20 || id == 0x2a || id == 0x2b || id == 0x2c)
		{
			Local_64E560(thread, pair);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_player_status", "Node", false, false);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0xc0f, nullptr, 0);
		inst->AddMember(0xdc5, nullptr, 0);
		inst->AddMember(0xdc6, nullptr, 0);
		inst->AddMember(0x13b6, nullptr, 0);
		inst->AddMember(0xab0, nullptr, 0);
		inst->AddMember(0xab1, nullptr, 0);
		inst->AddMember(0x13b7, (char*)"0", 0);
		inst->AddMember(0x13b8, (char*)"0", 0);
		inst->AddMember(0x13b9, (char*)"0", 0);
		inst->AddMember(0x13ba, (char*)"0", 0);
		inst->AddMember(0x13bb, (char*)"0", 0);
		inst->AddMember(0x876, nullptr, 0);
		inst->AddMember(0x13bc, nullptr, 0);
		inst->AddMember(0x13bd, nullptr, 0);
		inst->AddMember(0x13be, nullptr, 0);
		inst->AddMember(0x1048, (char*)"0", 0);
		inst->AddMember(0x1049, (char*)"0", 0);
		inst->AddMember(0x104a, (char*)"0", 0);
		inst->AddMember(0x104b, (char*)"0", 0);
		inst->AddMember(0x13bf, (char*)"5.000000", 0);
		inst->AddMember(0x13c0, (char*)"5.000000", 0);
		inst->AddMember(0x13c1, (char*)"15.000000", 0);
		inst->AddMember(0x13c2, (char*)"75.000000", 0);
		inst->AddMember(0x13c3, (char*)"20.000000", 0);
		inst->AddMember(0x13c4, (char*)"20.000000", 0);
		inst->AddMember(0x13c5, (char*)"65.000000", 0);
		inst->AddMember(0x13c6, (char*)"65.000000", 0);
		inst->AddMember(0x13c7, (char*)"0.500000", 0);
		inst->AddMember(0x13c8, (char*)"1.000000", 0);
		inst->AddMember(0x13c9, (char*)"2.000000", 0);
		inst->AddMember(0x13ca, (char*)"1.000000", 0);
		inst->AddMember(0xa74, (char*)"20.000000", 0);
		inst->AddMember(0xc60, (char*)"500.000000", 0);
		inst->AddMember(0xbd0, (char*)"110.000000", 0);
		inst->AddMember(0x13cb, (char*)"70.000000", 0);
		inst->AddMember(0x13cc, (char*)"25.000000", 0);
		inst->AddMember(0x13cd, (char*)"45.000000", 0);
		inst->AddMember(0x13ce, (char*)"3", 0);
		inst->AddMember(0x13cf, (char*)"5", 0);
		inst->AddMember(0x13d0, (char*)"2", 0);
		inst->AddMember(0x13d1, (char*)"2", 0);
		inst->AddMember(0x13d2, (char*)"5", 0);
		inst->AddMember(0x13d3, (char*)"10", 0);
		inst->AddMember(0x13d4, (char*)"6", 0);
		inst->AddMember(0x13d5, (char*)"6", 0);
		inst->AddMember(0x13d6, (char*)"4", 0);
		inst->AddMember(0x13d7, (char*)"5", 0);
		inst->AddMember(0x13d8, (char*)"10", 0);
		inst->AddMember(0x13d9, (char*)"1", 0);
		inst->AddMember(0x13da, (char*)"1", 0);
		inst->AddMember(0x13db, (char*)"1", 0);
		inst->AddMember(0x13dc, (char*)"10", 0);
		inst->AddMember(0x13dd, (char*)"5", 0);
		inst->AddMember(0x13de, (char*)"5", 0);
		inst->AddMember(0x13df, (char*)"3", 0);
		inst->AddMember(0x13e0, (char*)"3", 0);
		inst->AddMember(0x13e1, (char*)"3", 0);
		inst->AddMember(0x13e2, (char*)"3", 0);
		inst->AddMember(0x13e3, (char*)"3", 0);
		inst->AddMember(0x13e4, (char*)"3", 0);
		inst->AddMember(0x13e5, (char*)"3", 0);
		inst->AddMember(0x13e6, (char*)"3", 0);
		inst->AddMember(0x13e7, (char*)"3", 0);
		inst->AddMember(0x13e8, (char*)"3", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x13e9, (char*)"2", 0);
		inst->AddMember(0x13ea, (char*)"0", 0);
		inst->AddMember(0x13eb, (char*)"0", 0);
		inst->AddMember(0x13ec, (char*)"0", 0);
		inst->AddMember(0x13ed, (char*)"0", 0);
		inst->AddMember(0x13ee, (char*)"0", 0);
		inst->AddMember(0x13ef, (char*)"0", 0);
		inst->AddMember(0x13f0, (char*)"0", 0);
		inst->AddMember(0x13f1, (char*)"0", 0);
		inst->AddMember(0x13f2, (char*)"0", 0);
		inst->AddMember(0x13f3, (char*)"0", 0);
		inst->AddMember(0x13f4, (char*)"0", 0);
		inst->AddMember(0x13f5, (char*)"0", 0);
		inst->AddMember(0x13f6, (char*)"0", 0);
		inst->AddMember(0x13f7, (char*)"0", 0);
		inst->AddMember(0x13f8, (char*)"3", 0);
		inst->AddMember(0x13f9, (char*)"0", 0);
		inst->AddMember(0x13fa, (char*)"0", 0);
		inst->AddMember(0x13fb, (char*)"0", 0);
		inst->AddMember(0x13fc, (char*)"0", 0);
		inst->AddMember(0x13fd, (char*)"0", 0);
		inst->AddMember(0x13fe, (char*)"0", 0);
		inst->AddMember(0x13ff, (char*)"0", 0);
		inst->AddMember(0x1400, (char*)"0", 0);
		inst->AddMember(0x1401, (char*)"0", 0);
		inst->AddMember(0x1402, (char*)"0", 0);
		inst->AddMember(0x10f5, (char*)"false", 0);
		inst->AddMember(0x10f6, (char*)"false", 0);
		inst->AddMember(0x10f9, (char*)"false", 0);
		inst->AddMember(0x10f8, (char*)"false", 0);
		inst->AddMember(0x10f7, (char*)"false", 0);
		inst->AddMember(0x1403, (char*)"true", 0);
		inst->AddMember(0xf5f, (char*)"0.000000", 0);
		inst->AddMember(0xf5e, (char*)"0.000000", 0);
		inst->AddMember(0x1404, (char*)"0.400000", 0);
		inst->AddMember(0xe4e, nullptr, 0);
		inst->AddMember(0xe4f, nullptr, 0);
		inst->AddMember(0xe50, nullptr, 0);
		inst->AddMember(0x1405, (char*)"10", 0);
		inst->AddMember(0xdf0, (char*)"0", 0);
		inst->AddMember(0xdee, (char*)"0", 0);
		inst->AddMember(0xdf2, (char*)"0", 0);
		inst->AddMember(0xdef, (char*)"0", 0);
		inst->AddMember(0xded, (char*)"0", 0);
		inst->AddMember(0xdf1, (char*)"0", 0);
		inst->AddMember(0x1406, (char*)"true", 0);
		inst->AddMember(0x1407, (char*)"true", 0);
		inst->AddMember(0x1408, (char*)"true", 0);
		inst->AddMember(0x1409, (char*)"true", 0);
		inst->AddMember(0x140a, (char*)"true", 0);
		inst->AddMember(0x140b, (char*)"true", 0);
		inst->AddMember(0xb6a, (char*)"true", 0);
		inst->AddMember(0xb5e, (char*)"true", 0);
		inst->AddMember(0x140c, nullptr, 0);
		inst->AddMember(0x140d, nullptr, 0);
		inst->AddMember(0x140e, (char*)"true", 0);
		inst->SetField60(&Handler_64C940);
		inst->AddMethod(0x13a, &Handler_64C940, &State_64F4D0);
		inst->AddMethod(0x1a0, &Handler_64C940, &State_64CE00);
		inst->AddMethod(0x1e7, &Handler_64C940, &State_64CA00);
		inst->AddMethod(0x221, &Handler_64C940, &State_64CB50);
		inst->AddMethod(0x25f, &Handler_64C940, &State_64F560);
		inst->AddMethod(0x2be, &Handler_64C940, &State_64F510);
		inst->AddMethod(0x2f5, &Handler_64C940, &State_64CCB0);
		inst->AddMethod(0x315, &Handler_64C940, &State_64CA10);
		inst->AddMethod(0x316, &Handler_64C940, &State_64CAA0);
		inst->AddMethod(0x351, &Handler_64C940, &State_64CCF0);
		inst->AddMethod(0x353, &Handler_64C940, &State_64CD60);
		inst->AddMethod(0x434, &Handler_64C940, &State_64F780);
		inst->AddMethod(0x43d, &Handler_64C940, &State_64CDC0);
		inst->AddMethod(0x43e, &Handler_64C940, &State_64CDE0);
		inst->AddMethod(0x43f, &Handler_64C940, &State_64F590);
		inst->AddMethod(0x540, &Handler_64C940, &State_64CBC0);
		inst->AddLocal(&Handler_64C940, tINTEGER);
		inst->AddLocal(&Handler_64C940, tINTEGER);
		inst->AddLocal(&Handler_64C940, tINTEGER);
		inst->AddLocal(&Handler_64C940, tEntity);
		inst->AddLocal(&Handler_64C940, (DataType*)GlobalScriptsArray[314]);
		inst->AddLocal(&Handler_64C940, tINTEGER);
		inst->AddLocal(&Handler_64C940, tINTEGER);
		inst->CalculateSize();
		return inst;
	};
};

database_player_status::Create();
