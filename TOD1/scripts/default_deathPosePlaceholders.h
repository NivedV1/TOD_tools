//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x659C90, Handler_6596A0 @0x6596A0, State_659720 @0x659720,
//    State_659740 @0x659740, State_659760 @0x659760, State_6598A0 @0x6598A0,
//    State_659C60 @0x659C60, Local_6595C0 @0x6595C0 (unregistered helper,
//    objdump), Local_659AE0 @0x659AE0 (unregistered helper, objdump).
//
//  Death-pose placeholder folder: six members and five methods
//  (0x13A/0x13C/0x310/0x35A/0x520) around two entity lists held in
//  params+0x04 (kept) and params+0x08 (working). Method 0x310 moves
//  entries matching an argument word from the working list to the
//  kept list, reparenting them to this node; method 0x35A drains
//  the whole working list into the kept list (reparenting each
//  entry and disabling it), then walks the kept list reparenting
//  and disabling every entry. Method 0x13A runs the node+0x44
//  chain-walk helper Local_6595C0, which pushes each chain member
//  onto the params+0x04 list and disables it. Method 0x520 picks
//  the first entry of the kept list (or of the working list when
//  the kept list is empty), zeroes its position, tags property 3
//  with 0 and disables it (Local_659AE0).
class default_deathPosePlaceholders : public Scriptbaked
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

	//  Purpose: element-size word of the list(entity) type
	//  ([GlobalScriptsArray[65] @A3B8A8 + 0x24]); 1 when the type
	//  is missing (port guard; native dereferences directly).
	static int32_t List65ElemSize()
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		return listType ? *(const int32_t*)((const char*)listType + 0x24) : 1;
	}

	//  Purpose: count of a list(entity) word. Native reads the list header
	//  inline (*(listWord+8) / elemSize65), but the port stores lists in a
	//  std::vector<char> whose +8 word is the capacity pointer, so that read
	//  produced a huge count and the caller looped forever. Use the checked
	//  list operation instead.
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

	//  Purpose: element word of a list(entity) at index, through the checked
	//  list accessor (see EntityListCount65 for why the raw header walk is
	//  not valid in the port).
	static uint32_t EntityListElem65(const uint32_t listWord, const int32_t index)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || listType->TypeId != DataType::TYPE_LIST)
			return 0;
		return static_cast<ListType*>(listType)->ReadElementWord(listWord, index);
	}

	//  Purpose: run a list(entity) PerformOperation (vtable+0x44)
	//  on GlobalScriptsArray[65] with the repo pointer-array
	//  convention (element word first, then &listWord cell),
	//  matching the native two-word buffer {elem, listWord}
	//  (barrel_respawn_manager op9 precedent). wordCell is a
	//  caller-owned copy of the list word.
	static void EntityListOp65(const int op, const uint32_t elemWord, uint32_t& wordCell)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType)
			return;
		int* buf[2] = {(int*)(intptr_t)elemWord, (int*)&wordCell};
		listType->PerformOperation(op, buf);
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out
	//  zeroed first (HUD_mission PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards
	//  to the target node's script _48A7E0(node, scriptId,
	//  args); null guards are port-side (camera_system
	//  SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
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
		//  Registry check (pointer comparisons only): the slot can hold a
		//  stale or non-node word and SetFlags dereferences the target.
		if (!Node::IsLiveRegisteredNode(target))
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	//  Purpose: modelled advance step of native @0x629A10 pair
	//  helper (character_animation_ctrl Helper_629A10 copy;
	//  SecuROM-thunked entry in the GOG image): pair[0] =
	//  pair[1], or its next sibling when pair[1] is named
	//  "NodeCursor"; null input yields 0.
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

	//  Purpose: park thread handler @0x6596A0 (field_60; thread
	//  handler for all five methods and both registered locals,
	//  objdump): state 0 does AdjustStackSize(2) (@48E6A0) then
	//  parks; states 1/2 pop via PopFromStackAndSetCurrent(2)
	//  (@48E8F0) when a saved callstack ref exists (-1 ->
	//  release: stack size -= 2 then PopFromCallstack @48E470,
	//  1 -> plain return, anything else -> park); with no saved
	//  ref states 1/2 park directly; any other state releases
	//  the same way. Park epilogue: state 1, Sleeping set /
	//  SleepRealTime clear, GetSceneTime (@48CD00, unconditional:
	//  the guard bit was just cleared) and sleep deadline -1.
	static void Handler_6596A0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13C (@0x659720,
	//  objdump): writes 2 into thread local slot 0 (native:
	//  [[thread+8]+4][CurrentLocalOffset] = 2), then
	//  DecreaseStateMessageCount (tail jmp @48CD50).
	static void State_659720(ScriptThread* thread, void*)
	{
		if (thread)
			thread->CurrentLocalSlot(0) = 2;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: chain-walk helper @0x6595C0 (cdecl
	//  (thread, 0); called by State_659740, objdump): pair[1] =
	//  node+0x44 word, CurrentScriptNode = CommonScriptNode,
	//  Helper_629A10 advance; a saved callstack ref returns.
	//  Zero result returns. Loop: journal 0 on the entry node,
	//  push the result onto the params+0x04 list (list65 op9,
	//  pair {result, params[1]}), disable it via Helper_62E140
	//  under CommonScriptNode (callstack bail), then advance
	//  with pair[1] = result+0x34 word under CommonScriptNode;
	//  callstack bail exits; a zero result exits; otherwise the
	//  loop repeats. CurrentScriptNode is left as native
	//  (CommonScriptNode after the first advance).
	static void Local_6595C0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* parameters = node->m_Parameters;

		uint32_t pair[2] = {0, *(const uint32_t*)((const char*)node + 0x44)};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_629A10(thread, pair);
		uint32_t link = pair[0];
		if (thread->HasCallStackRef() || link == 0)
			return;

		while (link != 0)
		{
			node->_86B4B0(0);
			{
				uint32_t listWord = parameters[0x04 / sizeof(uint32_t)];
				EntityListOp65(9, link, listWord);
			}
			{
				int slot = (int)link;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
			}
			if (thread->HasCallStackRef())
				return;
			uint32_t pair2[2] = {0, *(const uint32_t*)(uintptr_t)(link + 0x34)};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629A10(thread, pair2);
			if (thread->HasCallStackRef())
				return;
			link = pair2[0];
		}
	}

	//  Purpose: paired state for method 0x13A (@0x659740,
	//  objdump): runs the chain-walk helper Local_6595C0 with
	//  (thread, 0), then DecreaseStateMessageCount (tail jmp
	//  @48CD50 with this = thread).
	static void State_659740(ScriptThread* thread, void*)
	{
		Local_6595C0(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x310 (@0x659760,
	//  objdump): moves working-list (params+0x08) entries equal
	//  to *args (arg word 0) into the kept list (params+0x04),
	//  reparenting each match to this node (@88E9A0 SetParent)
	//  and disabling it via Helper_62E140 under
	//  CommonScriptNode. Journals: 4 then 1 on entry (index
	//  params+0x14 zeroed between), 1 per iteration plus 6 on
	//  the skip arm / 1 per match (op4 erase + op9 push + a
	//  final 1 before the recount). A saved callstack ref after
	//  the disable exits to the Decrease tail. Args word is
	//  read fresh at each match test, as native ([ebx] reload).
	static void State_659760(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		const uint32_t* argWord = (const uint32_t*)args;

		node->_86B4B0(4);
		node->_86B4B0(1);
		parameters[0x14 / sizeof(uint32_t)] = 0;

		while ((int32_t)parameters[0x14 / sizeof(uint32_t)] <
		       EntityListCount65(parameters[0x08 / sizeof(uint32_t)]))
		{
			node->_86B4B0(1);
			const int32_t index = (int32_t)parameters[0x14 / sizeof(uint32_t)];
			const uint32_t elem = EntityListElem65(parameters[0x08 / sizeof(uint32_t)], index);
			const uint32_t wanted = argWord ? *argWord : 0;

			if (elem != wanted)
			{
				node->_86B4B0(4);
				parameters[0x14 / sizeof(uint32_t)]++;
				node->_86B4B0(1);
				continue;
			}

			if (Node* elemNode = (Node*)(uintptr_t)elem)
				elemNode->SetParent(node);
			node->_86B4B0(1);
			{
				uint32_t listWord = parameters[0x08 / sizeof(uint32_t)];
				EntityListOp65(4, (uint32_t)index, listWord);
			}
			node->_86B4B0(0);
			{
				uint32_t listWord = parameters[0x04 / sizeof(uint32_t)];
				EntityListOp65(9, elem, listWord);
			}
			{
				int slot = (int)elem;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
			}
			if (thread->HasCallStackRef())
				break;
			node->_86B4B0(1);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x35A (@0x6598A0,
	//  objdump): two-phase list drain. Phase 1 walks the
	//  working list (params+0x08) while non-empty, taking
	//  element 0 each round: reparent to this node (@88E9A0),
	//  erase it from the working list (op4), push onto the
	//  kept list (params+0x04, op9); when its property 3
	//  (@869E80) is non-zero, direct-send script -5
	//  (@869E60) with {elem, CacheChainWord} to the node at
	//  Cache params+0x254 -> +0x18 -> +0x40 (saved-callstack
	//  bail exits), then disable it via Helper_62E140 under
	//  CommonScriptNode (callstack bail exits); journals
	//  4/1 entry, 1 per round arm, 0 around the erase/push,
	//  1 before the recount. Phase 2 walks the kept list by
	//  index: reparent each entry to this node and disable it
	//  via Helper_62E140 under CommonScriptNode (callstack
	//  bail exits), journals 4/0 entry, 0 per round, 4 after
	//  a successful disable with the index increment between
	//  the 4 and the next 0. Approximation: the native -5 send
	//  buffer is {elemWord, cacheChainWord}; only buf[0] is
	//  written unambiguously in objdump (the second store
	//  lands in a reused stack slot), so buf[1] follows the
	//  visible second store. Native stores the working element
	//  in thread local slot 1 ([[thread+8]+4][CurrentLocalOffset+1]);
	//  modelled as a plain local here.
	static void State_6598A0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(4);
		node->_86B4B0(1);
		parameters[0x14 / sizeof(uint32_t)] = 0;

		//  Phase 1: drain working list (params+0x08) into kept.
		while ((int32_t)parameters[0x14 / sizeof(uint32_t)] <
		       EntityListCount65(parameters[0x08 / sizeof(uint32_t)]))
		{
			node->_86B4B0(1);
			const int32_t index = (int32_t)parameters[0x14 / sizeof(uint32_t)];
			uint32_t elem = EntityListElem65(parameters[0x08 / sizeof(uint32_t)], index);
			if (Node* elemNode = (Node*)(uintptr_t)elem)
				elemNode->SetParent(node);
			node->_86B4B0(1);
			{
				uint32_t listWord = parameters[0x08 / sizeof(uint32_t)];
				EntityListOp65(4, (uint32_t)index, listWord);
			}
			node->_86B4B0(0);
			{
				uint32_t listWord = parameters[0x04 / sizeof(uint32_t)];
				EntityListOp65(9, elem, listWord);
			}

			uint32_t polled = 0;
			PollWord_869E80((Node*)(uintptr_t)elem, 3, polled);
			if (polled != 0)
			{
				Node* chain = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x18);
				uint32_t chainWord = chain
					? *(const uint32_t*)((const char*)chain + 0x40)
					: 0;
				uint32_t sendBuf[2] = {elem, chainWord};
				SendScript((Node*)(uintptr_t)chainWord, -5, sendBuf);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}

			{
				int slot = (int)elem;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
			}
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			node->_86B4B0(1);
		}

		//  Phase 2: reparent + disable every kept-list entry.
		node->_86B4B0(4);
		node->_86B4B0(0);
		parameters[0x14 / sizeof(uint32_t)] = 0;

		while ((int32_t)parameters[0x14 / sizeof(uint32_t)] <
		       EntityListCount65(parameters[0x04 / sizeof(uint32_t)]))
		{
			node->_86B4B0(0);
			const int32_t index = (int32_t)parameters[0x14 / sizeof(uint32_t)];
			const uint32_t elem = EntityListElem65(parameters[0x04 / sizeof(uint32_t)], index);
			//  Registry check (pointer comparisons only): the list can hold
			//  stale or non-node words, and SetParent dereferences the target.
			//  Skip the node itself: reparenting a node to itself is a no-op
			//  natively and drove the render-order propagation into a cycle.
			Node* const elemNode = (Node*)(uintptr_t)elem;
			if (elemNode != node && Node::IsLiveRegisteredNode(elemNode))
				elemNode->SetParent(node);
			{
				int slot = (int)elem;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
			}
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			node->_86B4B0(4);
			parameters[0x14 / sizeof(uint32_t)]++;
			node->_86B4B0(0);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: entry-pick helper @0x659AE0 (cdecl
	//  (thread, &out); called by State_659C60, objdump):
	//  journals 0; when the kept list (params+0x04) is
	//  non-empty takes its element 0 (erase index 0, op4),
	//  otherwise journals 1 and takes element 0 of the working
	//  list (params+0x08, erase index 0, op4). Then zeroes the
	//  entry's position (@88D6C0 SetPos with the zero vector
	//  from @9B7084), adds property 3 = 0 (@869EA0
	//  AddScriptProperty), disables the entry via Helper_62E140
	//  under CommonScriptNode; a saved callstack ref returns
	//  without writing *out. Otherwise journals 1, pushes the
	//  entry onto the params+0x08 list (op9) and writes
	//  *out = entry. CurrentScriptNode is left as native
	//  (CommonScriptNode after the disable call).
	static void Local_659AE0(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(0);
		uint32_t entry = 0;
		if (EntityListCount65(parameters[0x04 / sizeof(uint32_t)]) > 0)
		{
			node->_86B4B0(0);
			entry = EntityListElem65(parameters[0x04 / sizeof(uint32_t)], 0);
			node->_86B4B0(0);
			uint32_t listWord = parameters[0x04 / sizeof(uint32_t)];
			EntityListOp65(4, 0, listWord);
		}
		else
		{
			node->_86B4B0(1);
			entry = EntityListElem65(parameters[0x08 / sizeof(uint32_t)], 0);
			node->_86B4B0(1);
			uint32_t listWord = parameters[0x08 / sizeof(uint32_t)];
			EntityListOp65(4, 0, listWord);
		}

		if (Node* entryNode = (Node*)(uintptr_t)entry)
		{
			entryNode->SetPos(Vector4f(0.0f, 0.0f, 0.0f, 0.0f));
			if (entryNode->m_ScriptEntity && entryNode->m_ScriptEntity->Script)
			{
				const uint32_t zero = 0;
				entryNode->AddScriptProperty(3, &zero);
			}
		}
		{
			int slot = (int)entry;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(1);
		{
			uint32_t listWord = parameters[0x08 / sizeof(uint32_t)];
			EntityListOp65(9, entry, listWord);
		}
		if (out)
			*out = (int)entry;
	}

	//  Purpose: paired state for method 0x520 (@0x659C60,
	//  objdump): runs Local_659AE0(thread, &outLocal), copies
	//  outLocal into *args, then DecreaseStateMessageCount
	//  (tail jmp @48CD50 with this = thread).
	static void State_659C60(ScriptThread* thread, void* args)
	{
		int outLocal = 0;
		Local_659AE0(thread, &outLocal);
		if (args)
			*(int*)args = outLocal;
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("default_deathPosePlaceholders", "Folder", false, false);
		inst->AddMember(0x1286, nullptr, 0);
		inst->AddMember(0x1287, nullptr, 0);
		inst->AddMember(0x5cb, nullptr, 0);
		inst->AddMember(0x127b, nullptr, 0);
		inst->AddMember(0x84d, nullptr, 0);
		inst->AddMember(0xb29, nullptr, 0);
		inst->SetField60(&Handler_6596A0);
		inst->AddMethod(0x13a, &Handler_6596A0, &State_659740);
		inst->AddMethod(0x13c, &Handler_6596A0, &State_659720);
		inst->AddMethod(0x310, &Handler_6596A0, &State_659760);
		inst->AddMethod(0x35a, &Handler_6596A0, &State_6598A0);
		inst->AddMethod(0x520, &Handler_6596A0, &State_659C60);
		inst->AddLocal(&Handler_6596A0, tINTEGER);
		inst->AddLocal(&Handler_6596A0, tEntity);
		inst->CalculateSize();
		return inst;
	};
};

default_deathPosePlaceholders::Create();
