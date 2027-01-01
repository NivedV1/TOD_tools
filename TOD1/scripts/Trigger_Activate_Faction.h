class Trigger_Activate_Faction : public Scriptbaked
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

	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (bird_root SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one entity property word (@0x86A6A0
	//  GetScriptEntityPropertyValue) and return it (zeroed first;
	//  Trigger_Activate_Door PollWord precedent).
	static uint32_t PollWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: AddScriptProperty (@0x869EA0) storing one word on
	//  a node (camera_basic_ai AddProp869EA0 precedent; port-side
	//  null guards).
	static void AddProp_869EA0(Node* node, int propertyIndex, uint32_t value)
	{
		if (node && node->m_ScriptEntity)
			node->AddScriptProperty(propertyIndex, &value);
	}

	//  Purpose: assign one list element via PerformOperation
	//  op 11 on GlobalScriptsArray[216] list(integer)
	//  ([0xA3BB04]), repo pointer-array convention
	//  {&index, &value, &listWord} (target_system_factiontable
	//  ListAssignOp11 precedent); no-op when the list word is
	//  missing (port-side guard).
	static void ListAssignOp11_216(int index, uint32_t value, uint32_t listWord)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[216];
		if (!type || !listWord)
			return;
		int idx = index;
		int val = (int)value;
		uint32_t lw = listWord;
		int* pp[3] = {&idx, &val, (int*)&lw};
		type->PerformOperation(11, pp);
	}

	//  Purpose: model the native tSTRING PerformOperation(1)
	//  (AreEqual) used by VmPair_631940: true when the string word
	//  is empty. Op 1 dispatches vtable+0x38, DataType::AreEqual
	//  (@0x7A1F00); StringType has no PerformOperation override in
	//  the repo (Trigger_Activate_Prop precedent). A null word
	//  counts as empty (port-side guard; native dereferences it).
	static bool StringIsEmpty_631940(const uint32_t word)
	{
		const char* text = (const char*)(uintptr_t)word;
		return !text || text[0] == '\0';
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (Trigger_Activate_Prop precedent). Null guards are
	//  port-side.
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: run one operation of GlobalScriptsArray[65]
	//  (list(entity), @0xA3B8A8) through the DataType virtual so
	//  the port's ListType implementation owns the params layout.
	static void ListOp_Entity(const int operationId, uint32_t* params)
	{
		if (GlobalScriptsArray[65])
			((DataType*)GlobalScriptsArray[65])->PerformOperation(operationId, params);
	}

	//  Purpose: faction-target pair resolve @0x631940 (cdecl
	//  (thread, pair); pair[1] = node, pair[0] = result; called by
	//  VmCall_7E4310 under CommonTriggerScriptNode). GOG has the
	//  real body in place at the VA, so this is a full port
	//  (Trigger_Activate_Radar/Prop precedent):
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5, re-polled before every
	//     comparison as native: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the
	//     name resolve below; any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string; an
	//     empty name also needs 0x5B7 == 0xB. Then re-polls/
	//     re-journals 0x5B6 and finds that name below the base node
	//     (the parent for case 5, the CurrentScriptNode's scene for
	//     case 3), stores the result into 0x5B4 and gates on a
	//     saved callstack ref. 0x5B4 nonzero, or 0x5B7 in
	//     {0xB, 0xE}, continues to the tail; otherwise pair[0] = 0;
	//   - tail: when the node has "ActionList" (@0x9C04D4),
	//     clears the 0x5B8 list (ListType op 3), walks the children
	//     that have the Cache params+0xD4 property and pushes those
	//     whose property word (index ebx) is 0 or 2 into the 0x5B8
	//     list (ListType op 9); then, when the parent has
	//     "Reactivate" (@0x9C04C8), copies the parent's 0x5B9
	//     word into the node's 0x5B9.
	//  pair[0] is written as ebx or 0 and left untouched on the
	//  callstack-ref returns. Null guards are port-side.
	static void VmPair_631940(ScriptThread* thread, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[1];
		if (!node || !node->m_Parameters)
			return;

		uint32_t one = 1;
		node->CallPropertySetter(0x5B3, &one);
		uint32_t zero = 0;
		node->CallPropertySetter(0x5B4, &zero);

		uint32_t ebx = 1;
		bool tail = false;

		//  0x631AA2 / 0x631BAE: name resolve shared by cases 3/5.
		//  Returns 0 = return without writing pair[0], 1 = pair[0]
		//  = 0, 2 = continue at the tail with ebx = 1.
		auto doPropCase = [&](const bool fromScene) -> int
		{
			uint32_t word = PollWord_86A6A0(node, 0x5B6);
			node->_86BB80(0x5B6, &word);
			ebx = 0xB;
			if (StringIsEmpty_631940(word) &&
			    PollWord_86A6A0(node, 0x5B7) != ebx)
				return 1;

			Node* base = nullptr;
			if (fromScene)
			{
				Node* current = ScriptThread::CurrentScriptNode;
				base = current ? (Node*)current->GetScene() : nullptr;
			}
			else
			{
				base = node->m_Parent;
			}

			//  Native re-polls and re-journals 0x5B6 before the find.
			word = PollWord_86A6A0(node, 0x5B6);
			node->_86BB80(0x5B6, &word);
			int findArgs[2] = {0, (int)word};
			if (base)
				base->FindNode_Impl(findArgs);
			const uint32_t found = (uint32_t)findArgs[0];
			node->CallPropertySetter(0x5B4, &found);

			if (thread && thread->HasCallStackRef())
				return 0;
			if (PollWord_86A6A0(node, 0x5B4) != 0)
				return 2;
			const uint32_t v7a = PollWord_86A6A0(node, 0x5B7);
			const uint32_t v7b = PollWord_86A6A0(node, 0x5B7);
			return (v7a == 0xB || v7b == 0xE) ? 2 : 1;
		};

		int code = -1;
		if (PollWord_86A6A0(node, 0x5B5) == 0)
		{
			Node* common = CommonScriptNode;
			uint32_t word = (common && common->m_Parameters)
				? common->m_Parameters[0x84 / sizeof(uint32_t)] : 0;
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 1)
		{
			zero = 0;
			node->CallPropertySetter(0x5B4, &zero);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 2)
		{
			Node* parent = node->m_Parent;
			uint32_t word = (uint32_t)(uintptr_t)(parent ? parent->m_Parent : nullptr);
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 4)
		{
			Node* parent = node->m_Parent;
			parent = parent ? parent->m_Parent : nullptr;
			uint32_t word = (uint32_t)(uintptr_t)(parent ? parent->m_Parent : nullptr);
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 3)
			code = doPropCase(true);
		else if (PollWord_86A6A0(node, 0x5B5) == 5)
			code = doPropCase(false);
		else
			tail = true;

		if (code == 0)
			return;
		if (code == 1)
		{
			pair[0] = 0;
			return;
		}
		if (code == 2)
		{
			ebx = 1;
			tail = true;
		}
		if (!tail)
			return;

		//  0x631CF2: tail.
		int args[2] = {0, (int)"ActionList"};
		node->HasProperty(args);
		if (args[0] != 0)
		{
			uint32_t list = PollWord_86A6A0(node, 0x5B8);
			node->_86BB80(0x5B8, &list);
			uint32_t clearParams[2] = {list, 0};
			ListOp_Entity(3, clearParams);

			for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
			{
				Node* cache = CacheScriptNode;
				const uint32_t cacheProp = (cache && cache->m_Parameters)
					? cache->m_Parameters[0xD4 / sizeof(uint32_t)] : 0;
				int propArgs[2] = {0, (int)cacheProp};
				child->HasPropertyId(propArgs);
				if (propArgs[0] == 0)
					continue;

				uint32_t value = 0;
				PollWord_869E80(child, ebx, value);
				if (value != 0)
				{
					PollWord_869E80(child, ebx, value);
					if (value != 2)
						continue;
				}

				uint32_t itemList = PollWord_86A6A0(node, 0x5B8);
				node->_86BB80(0x5B8, &itemList);
				uint32_t pushParams[2] = {(uint32_t)(uintptr_t)child, itemList};
				ListOp_Entity(9, pushParams);
			}

			Node* parent = node->m_Parent;
			int reactArgs[2] = {0, (int)"Reactivate"};
			if (parent)
				parent->HasProperty(reactArgs);
			if (reactArgs[0] != 0)
			{
				const uint32_t value = PollWord_86A6A0(parent, 0x5B9);
				node->CallPropertySetter(0x5B9, &value);
			}
		}

		pair[0] = ebx;
	}

	//  Purpose: plaintext pair helper @0x632060 (cdecl (thread,
	//  pair); pair[1] = node): always writes pair[0] = 1 at the
	//  common exit. When the node's first child exists, its name
	//  gates on length (> 10, the tSTRING op8/op7 result slot),
	//  the first 11 chars (tSTRING op10 substr) are compared
	//  against "actionsound" (@0x9C04E8, tSTRING op1), and an
	//  equal prefix fires CallPropertySetter(0x5BA, &firstChild)
	//  on the node (@0x86A6C0). The repo StringType has no
	//  PerformOperation override, so the ops are modelled
	//  directly (Trigger_Activate_Radar/Prop precedent). Null
	//  guards are port-side.
	static void Helper_632060(ScriptThread*, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[1];
		Node* firstChild = node ? node->m_FirstChild : nullptr;
		if (firstChild && node)
		{
			const char* name = firstChild->GetName();
			if (name && std::strlen(name) > 10 &&
			    std::strncmp(name, "actionsound", 11) == 0)
			{
				uint32_t word = (uint32_t)(uintptr_t)firstChild;
				node->CallPropertySetter(0x5BA, &word);
			}
		}
		pair[0] = 1;
	}

	//  Purpose: faction probe call @0x7E4310 (cdecl (thread, &out);
	//  called by State_7E4440/State_7E45F0). GOG has the real body
	//  in place at the VA (the old dump's SecuROM slot jump is
	//  gone): journals _86B4B0(2) on CurrentScriptNode and clears
	//  its params+0x14, then runs VmPair_631940 (pair {0, node})
	//  under CommonTriggerScriptNode; when pair[0] is nonzero it
	//  re-seeds pair[1] = node and runs Helper_632060 under
	//  CommonTriggerScriptNode. Writes *out = (pair[0] != 0) as 0/1.
	//  Null guards are port-side.
	static void VmCall_7E4310(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(2);
			if (node->m_Parameters)
				node->m_Parameters[0x14 / sizeof(uint32_t)] = 0;
		}

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631940(thread, pair);
		if (pair[0] != 0)
		{
			pair[1] = (uint32_t)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			Helper_632060(thread, pair);
		}
		if (out)
			*out = (pair[0] != 0) ? 1 : 0;
	}

	//  Purpose: faction pair probe @0x631F90 (cdecl (thread, pair);
	//  pair[0] = node; called by Local_7E4E90 case 0 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA: sets 0x5BE = 1 on the node, then, when its 0x5B5
	//  word is 1, copies the parent's 0x5BF word into 0x5B4. pair
	//  is not written. Null guards are port-side
	//  (Trigger_Activate_Prop VmPair_631F90 precedent).
	static void VmPair_631F90(ScriptThread*, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[0];
		if (!node)
			return;

		uint32_t one = 1;
		node->CallPropertySetter(0x5BE, &one);
		if (PollWord_86A6A0(node, 0x5B5) != 1)
			return;

		uint32_t word = 0;
		Node* parent = node->m_Parent;
		if (parent)
			word = PollWord_86A6A0(parent, 0x5BF);
		node->CallPropertySetter(0x5B4, &word);
	}

	//  Purpose: faction pair activate @0x631E90 (cdecl (thread,
	//  pair); pair[0] = node; called by Local_7E4E90 cases 5/6
	//  under CommonTriggerScriptNode). GOG has the real body in
	//  place at the VA. When the node's 0x5BA word is nonzero it
	//  sends script -5 with that word to the Cache params+0x254
	//  node's params+0x3C node (gating on a callstack ref). Then,
	//  when the node has "APBonus" (@0x9C04E0) and its 0x5BC word
	//  is positive, it fires TriggerGlobalScript 0x127 with that
	//  word on the Cache params+0x268 node's params+0x20 node.
	//  pair is not written. Null guards are port-side
	//  (Trigger_Activate_Prop VmPair_631E90 precedent).
	static void VmPair_631E90(ScriptThread* thread, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[0];
		if (!node)
			return;

		if (PollWord_86A6A0(node, 0x5BA) != 0)
		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C);
			uint32_t args[1] = {PollWord_86A6A0(node, 0x5BA)};
			SendScript(target, -5, args);
			if (thread && thread->HasCallStackRef())
				return;
		}

		int args[2] = {0, (int)"APBonus"};
		node->HasProperty(args);
		if (args[0] == 0)
			return;

		if ((int)PollWord_86A6A0(node, 0x5BC) <= 0)
			return;

		Node* target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
		uint32_t value = PollWord_86A6A0(node, 0x5BC);
		if (target)
			target->TriggerGlobalScript(0x127, &value);
	}

	//  Purpose: park thread handler @0x7E43B0 (field_60; thread
	//  handler for methods 0x13B/0x13C/0x1A0/0x1D7/0x1E7/0x1FB):
	//  AdjustStackSize(1) on state 0, states 1/2 gate pop(2)
	//  with a one-slot decrement on the pop paths, then the
	//  park epilogue (state 1, Sleeping set / SleepRealTime
	//  clear, GetSceneTime, deadline -1); default pops
	//  (objdump shape identical to Trigger_Activate_Color).
	static void Handler_7E43B0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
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
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x1E7 (@0x7E4430,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7E4430(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7E4440,
	//  objdump): probes through VmCall_7E4310 (ported above,
	//  out word = thread LocalSlot(0) in native stack layout);
	//  a nonzero probe bails straight to the tail. Otherwise
	//  journals _86B4B0(0x1C) clearing params+0x7C, then zeroes
	//  local slot 0 when the Cache params+0x254 node's
	//  params+0x90 word is nonzero, or this node is not
	//  disabled (IsDisabled @0x88C8D0 polls false); journals
	//  _86B4B0(0x20) clearing params+0x8C. Ends with
	//  DecreaseStateMessageCount. Null guards port-side.
	static void State_7E4440(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		int probeOut = 0;
		VmCall_7E4310(thread, &probeOut);
		if (probeOut != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0x1C);
		params[0x7C / sizeof(uint32_t)] = 0;

		if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) != 0)
		{
			thread->CurrentLocalSlot(0) = 0;
		}
		else
		{
			bool disabled = false;
			node->IsDisabled(&disabled);
			if (!disabled)
				thread->CurrentLocalSlot(0) = 0;
		}

		node->_86B4B0(0x20);
		params[0x8C / sizeof(uint32_t)] = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7E4500,
	//  objdump): runs params+0x7C/+0x80/+0x84 nodes through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(0x1C/0x1D/0x1E) on this node before each
	//  store-back and bailing to the DecreaseStateMessageCount
	//  tail on a saved callstack ref after the first two
	//  stores; a zero first result also journals _86B4B0(0x20)
	//  and clears params+0x8C. Null guards are port-side.
	static void State_7E4500(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		auto clearPair = [&](int byteOffset) -> uint32_t
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair[2] = {0, params[byteOffset / sizeof(uint32_t)]};
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			return pair[0];
		};

		uint32_t result = clearPair(0x7C);
		node->_86B4B0(0x1C);
		params[0x7C / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0x20);
			params[0x8C / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x80);
		node->_86B4B0(0x1D);
		params[0x80 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x84);
		node->_86B4B0(0x1E);
		params[0x84 / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E45F0,
	//  objdump): when params+0x8C is zero, probes through
	//  VmCall_7E4310 (ported above), journals _86B4B0(0x20)
	//  and stores the probe word into params+0x8C. Ends with a
	//  tail DecreaseStateMessageCount. Null guards port-side.
	static void State_7E45F0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread)
			return;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x8C / sizeof(uint32_t)] == 0)
			{
				int probeOut = 0;
				VmCall_7E4310(thread, &probeOut);
				node->_86B4B0(0x20);
				params[0x8C / sizeof(uint32_t)] = (uint32_t)probeOut;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E4640,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node;
	//  when args[0] == 0x13 and not disabled, clears Sleeping
	//  (thread flags bit 24) and sets the frame-wait deadline
	//  (thread+0x30) to -1. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences unchecked).
	static void State_7E4640(ScriptThread* thread, void* args)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		const int* data = (const int*)args;
		if (node && data && data[0] == 0x13 && !disabled)
			thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: faction-activation local @0x7E4680 (null local;
	//  pushed by Local_7E4E90's state-5 epilogue): jump table
	//  @0x7E4E78 states 0..5 -- case 0 seeds the Cache
	//  params+0x254 -> params+0x4C node with properties
	//  0x1F (64.0f), 0x20 (polled 0x151 on the Cache
	//  params+0x2CC node), 0x21/0x22/0x23 (raw float fields
	//  +0x5C/+0x54/+0x58 of that 2CC node) and 0x1E (1) via
	//  AddScriptProperty (@0x869EA0), then dispatches on
	//  params+0x0C: 0x5C -> mode 5C (below), 0x5F -> mode 5F,
	//  0x60 -> mode 60, other -> pop. Case 1 re-enters mode 5F
	//  at its gate-1 block (@0x7E4A83), case 2 at the mode-5F
	//  gate-2 yield-pop (@0x7E4D62), cases 3/4/5 at the
	//  mode-60 gate-3/4/5 blocks (@0x7E483B/@0x7E4896/
	//  @0x7E48D8). Standard gates pop(1)/pop(3)/pop(4) return
	//  on yield (-1 pops, 1 yields, 0/no-ref continues);
	//  gates 2/5 are yield-only pops.
	//  Mode 60 (@0x7E47F7): journals _86B4B0(2) on the Cache
	//  params+0x270 node and stores the seeded 1 word into its
	//  params+0x0C, fires TriggerGlobalScript 0x27B (@0x86A340)
	//  on the Common params+0x84 -> params+0x58 node, gates
	//  pop(3), sends -8 (@0x869E60) to the Cache254
	//  params+0x40 node with buf {0} and fires 0x27C on the
	//  (possibly callee-written) buf[0] node, gates pop(4),
	//  sends -9 to the Cache270 node with buf {node parent
	//  x3 chain}, gate-5 yield-pop.
	//  Mode 5C (@0x7E4D90): journals _86B4B0(0) on the Cache270
	//  node, fetches list(list(integer)) elements from its
	//  params+0x04 storage indexed by Global58 type size *
	//  params+0x18 (then * params+0x1C when params+0x24 != 0),
	//  assigns list216[index = params+0x1C / params+0x18,
	//  value = params+0x20] = element via op 11, journals
	//  _86B4B0(4) on the Cache params+0x26C node storing the
	//  native zeroed slot word (0, written at @0x7E4E4F) into
	//  its params+0x14, then pops.
	//  Mode 5F (@0x7E4901, documented structural skeleton for
	//  the repetitive list-push middle): journals 2/3/4/7/8/
	//  9/0xA/0xB on the Cache270 node storing 1 and
	//  params+0x28/+0x2C/+0x30/+0x34/+0x38/+0x3C/+0x40 into
	//  its params+0x0C/+0x10/+0x14/+0x20/+0x24/+0x28/+0x2C/
	//  +0x30, sends -8 to Cache254 params+0x40 with buf {0}
	//  and AddScriptProperty(4, 6) on the buf[0] node, gates
	//  pop(1); continuation journals 5 storing
	//  params+0x44 into Cache270 params+0x18, then (skeleton)
	//  journals 6 + PerformOperation op 3 (clear) and op 9
	//  pushes of params+0x48..+0x6C onto the Cache270
	//  params+0x1C list (Global216, repo pointer-array
	//  convention, guarded on a live list word), sends -10
	//  to the Cache270 node with buf {parent x3 chain}, and
	//  gate-2 yield-pops. Null guards are port-side.
	static void Local_7E4680(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		auto gate = [&](int gateState) -> bool
		{
			if (!thread->HasCallStackRef())
				return false;
			const int result = thread->PopFromStackAndSetCurrent(gateState);
			if (result == -1)
			{
				thread->PopFromCallstack();
				return true;
			}
			return result == 1;
		};
		auto gateYieldPop = [&](int gateState)
		{
			if (!thread->HasCallStackRef())
			{
				thread->PopFromCallstack();
				return;
			}
			const int result = thread->PopFromStackAndSetCurrent(gateState);
			if (result == 1)
				return;
			thread->PopFromCallstack();
		};
		auto cache270 = [&]() -> Node* { return ParamNode(CacheScriptNode, 0x270); };
		auto cache254Node = [&]() -> Node* { return ParamNode(CacheScriptNode, 0x254); };
		auto parentChain3 = [&]() -> Node*
		{
			Node* n = node;
			for (int i = 0; i < 3 && n; ++i)
				n = n->m_Parent;
			return n;
		};

		auto mode60AfterGate4 = [&]()
		{
			if (gate(4))
				return;
			uint32_t buf[1] = {(uint32_t)(uintptr_t)parentChain3()};
			SendScript(cache270(), -9, buf);
			gateYieldPop(5);
		};
		auto mode60AfterGate3 = [&]()
		{
			if (gate(3))
				return;
			uint32_t sendBuf = 0;
			SendScript(ParamNode(cache254Node(), 0x40), -8, &sendBuf);
			Node* trig = (Node*)(uintptr_t)sendBuf;
			if (trig)
				trig->TriggerGlobalScript(0x27C, nullptr);
			mode60AfterGate4();
		};
		auto mode60 = [&]()
		{
			Node* n270 = cache270();
			if (n270)
			{
				n270->_86B4B0(2);
				if (n270->m_Parameters)
					n270->m_Parameters[0x0C / sizeof(uint32_t)] = 1;
			}
			Node* trig = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x58);
			if (trig)
				trig->TriggerGlobalScript(0x27B, nullptr);
			mode60AfterGate3();
		};

		auto mode5fAfterGate1 = [&]()
		{
			if (gate(1))
				return;
			Node* n270 = cache270();
			if (n270)
			{
				n270->_86B4B0(5);
				if (n270->m_Parameters)
					n270->m_Parameters[0x18 / sizeof(uint32_t)] = params[0x44 / sizeof(uint32_t)];
			}
			DataType* const list216 = (DataType*)GlobalScriptsArray[216];
			auto listWordRef = [&]() -> uint32_t*
			{
				return (n270 && n270->m_Parameters)
					? &n270->m_Parameters[0x1C / sizeof(uint32_t)]
					: nullptr;
			};
			if (n270)
				n270->_86B4B0(6);
			if (list216)
			{
				if (uint32_t* lw = listWordRef())
				{
					if (*lw)
					{
						int* pp[1] = {(int*)lw};
						list216->PerformOperation(3, pp);
					}
				}
			}
			const int pushOffsets[10] = {0x48, 0x4C, 0x50, 0x54, 0x58, 0x5C, 0x60, 0x64, 0x68, 0x6C};
			for (int i = 0; i < 10; ++i)
			{
				if (n270)
					n270->_86B4B0(6);
				if (list216)
				{
					if (uint32_t* lw = listWordRef())
					{
						if (*lw)
						{
							int* pp[2] = {
								(int*)(intptr_t)params[pushOffsets[i] / sizeof(uint32_t)],
								(int*)lw,
							};
							list216->PerformOperation(9, pp);
						}
					}
				}
			}
			uint32_t buf[1] = {(uint32_t)(uintptr_t)parentChain3()};
			SendScript(n270, -10, buf);
			gateYieldPop(2);
		};
		auto mode5f = [&]()
		{
			auto store270 = [&](int journal, uint32_t value, int dstOff)
			{
				Node* n270 = cache270();
				if (!n270)
					return;
				n270->_86B4B0(journal);
				if (n270->m_Parameters)
					n270->m_Parameters[dstOff / sizeof(uint32_t)] = value;
			};
			store270(2, 1, 0x0C);
			store270(3, params[0x28 / sizeof(uint32_t)], 0x10);
			store270(4, params[0x2C / sizeof(uint32_t)], 0x14);
			store270(7, params[0x30 / sizeof(uint32_t)], 0x20);
			store270(8, params[0x34 / sizeof(uint32_t)], 0x24);
			store270(9, params[0x38 / sizeof(uint32_t)], 0x28);
			store270(0xA, params[0x3C / sizeof(uint32_t)], 0x2C);
			store270(0xB, params[0x40 / sizeof(uint32_t)], 0x30);

			uint32_t sendBuf = 0;
			SendScript(ParamNode(cache254Node(), 0x40), -8, &sendBuf);
			AddProp_869EA0((Node*)(uintptr_t)sendBuf, 4, 6);
			mode5fAfterGate1();
		};

		auto fetchElem5C = [&](int indexParamOff) -> uint32_t
		{
			Node* n270 = cache270();
			const uint32_t storage = (n270 && n270->m_Parameters)
				? n270->m_Parameters[0x04 / sizeof(uint32_t)]
				: 0;
			DataType* const type58 = (DataType*)GlobalScriptsArray[58];
			const int elemSize = type58 ? *(const int*)((const char*)type58 + 0x24) : 0;
			if (!storage || elemSize == 0)
				return 0;
			if (storage < 0x1000000)
				return 0;
			//  Port ListType storage is a std::vector<char>*; keep the
			//  native elemSize*paramWord index formula against data().
			auto* list = (std::vector<char>*)(uintptr_t)storage;
			const int index = elemSize * (int)params[indexParamOff / sizeof(uint32_t)];
			if (index < 0 || ((size_t)index + 1) * 4 > list->size())
				return 0;
			return *(const uint32_t*)(list->data() + (size_t)index * 4);
		};
		auto mode5C = [&]()
		{
			Node* n270 = cache270();
			if (n270)
				n270->_86B4B0(0);
			ListAssignOp11_216((int)params[0x1C / sizeof(uint32_t)],
			                    params[0x20 / sizeof(uint32_t)], fetchElem5C(0x18));
			if (params[0x24 / sizeof(uint32_t)] != 0)
			{
				Node* n270b = cache270();
				if (n270b)
					n270b->_86B4B0(0);
				ListAssignOp11_216((int)params[0x18 / sizeof(uint32_t)],
				                    params[0x20 / sizeof(uint32_t)], fetchElem5C(0x1C));
			}
			Node* n26c = ParamNode(CacheScriptNode, 0x26C);
			if (n26c)
			{
				n26c->_86B4B0(4);
				if (n26c->m_Parameters)
					n26c->m_Parameters[0x14 / sizeof(uint32_t)] = 0;
			}
			thread->PopFromCallstack();
		};

		switch (state)
		{
		case 0:
		{
			Node* c2cc = ParamNode(CacheScriptNode, 0x2CC);
			if (c2cc)
			{
				Node* target = ParamNode(cache254Node(), 0x4C);
				const float f64 = 64.0f;
				AddProp_869EA0(target, 0x1F, *(const uint32_t*)&f64);
				AddProp_869EA0(target, 0x20, PollWord_86A6A0(c2cc, 0x151));
				auto rawWord = [&](int nodeOff) -> uint32_t
				{
					return *(const uint32_t*)((const char*)c2cc + nodeOff);
				};
				AddProp_869EA0(target, 0x21, rawWord(0x5C));
				AddProp_869EA0(target, 0x22, rawWord(0x54));
				AddProp_869EA0(target, 0x23, rawWord(0x58));
				AddProp_869EA0(target, 0x1E, 1);
			}
			const uint32_t mode = params[0x0C / sizeof(uint32_t)];
			if (mode == 0x5C)
				mode5C();
			else if (mode == 0x5F)
				mode5f();
			else if (mode == 0x60)
				mode60();
			else
				thread->PopFromCallstack();
			return;
		}

		case 1:
			mode5fAfterGate1();
			return;

		case 2:
			gateYieldPop(2);
			return;

		case 3:
			mode60AfterGate3();
			return;

		case 4:
			mode60AfterGate4();
			return;

		case 5:
			gateYieldPop(5);
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: faction-activation local @0x7E4E90 (null local;
	//  transition target installed by State_7E5070): jump table
	//  @0x7E5050 states 0..7 -- cases 0/1 probe through
	//  VmPair_631F90 (ported above, pair {node, 0}) under
	//  CommonTriggerScriptNode (left set as native on the
	//  saved-ref bail), gate pop(1), then when params+0x74
	//  (float) > 0.0 sends -10 (@0x869E60) to the Cache254
	//  params+0x50 node with buf {node, 0x13, params+0x74},
	//  gates pop(2) and parks at state 3 with
	//  SetSleepTime(-1.0f, false) (@0x48F2E0); otherwise (and
	//  from cases 3/4 after gate pop(4)) parks at state 5 and
	//  PushToCallStack (@0x48E700) Local_7E4680 with this node
	//  and dummy GlobalScriptsArray[157] (native [0xA3BA18]).
	//  Case 2 gates pop(2) into the state-3 sleep park.
	//  Cases 5/6 gate pop(6), probe through VmPair_631E90
	//  (ported above) under CommonTriggerScriptNode, gate
	//  pop(7), and when property 0x5B9 polled (@0x86A6A0) on
	//  this node's parent is nonzero, journal _86B4B0(0x1F)
	//  and zero params+0x88, then pop. Case 7 gates pop(7)
	//  into the pop. Other states pop.
	static void Local_7E4E90(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		auto gate = [&](int gateState) -> bool
		{
			if (!thread->HasCallStackRef())
				return false;
			const int result = thread->PopFromStackAndSetCurrent(gateState);
			if (result == -1)
			{
				thread->PopFromCallstack();
				return true;
			}
			return result == 1;
		};
		auto pushLocal4680 = [&]()
		{
			thread->GetCurrentStackElement()->m_Current = 5;
			thread->PushToCallStack(&Local_7E4680, 0, node,
			                        (void*)GlobalScriptsArray[157]);
		};
		auto sleepPark3 = [&]()
		{
			thread->GetCurrentStackElement()->m_Current = 3;
			thread->SetSleepTime(-1.0f, false);
		};

		auto floatCheck = [&]()
		{
			const float value74 = *(const float*)&params[0x74 / sizeof(uint32_t)];
			if (value74 > 0.0f)
			{
				Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
				uint32_t buf[3] = {
					(uint32_t)(uintptr_t)node,
					0x13,
					*(const uint32_t*)&value74,
				};
				SendScript(target, -10, buf);
				if (gate(2))
					return;
				sleepPark3();
				return;
			}
			pushLocal4680();
		};

		switch (state)
		{
		case 0:
		{
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			VmPair_631F90(thread, pair);
			if (gate(1))
				return;
			floatCheck();
			return;
		}

		case 1:
			if (gate(1))
				return;
			floatCheck();
			return;

		case 2:
			if (gate(2))
				return;
			sleepPark3();
			return;

		case 3:
		case 4:
			if (gate(4))
				return;
			pushLocal4680();
			return;

		case 5:
		case 6:
		{
			if (gate(6))
				return;
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			VmPair_631E90(thread, pair);
			if (gate(7))
				return;
			if (PollWord_86A6A0(node->m_Parent, 0x5B9) != 0)
			{
				node->_86B4B0(0x1F);
				params[0x88 / sizeof(uint32_t)] = 0;
			}
			thread->PopFromCallstack();
			return;
		}

		case 7:
			if (gate(7))
				return;
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: paired state for method 0x1FB (@0x7E5070,
	//  objdump): when params+0x88 is zero and params+0x8C is
	//  set, installs the Handler_7E43B0 -> Local_7E4E90
	//  transition (@0x48CE10, field_4=0) on this node with
	//  global script GlobalScriptsArray[157] (native
	//  [0xA3BA18]). Ends with a tail
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7E5070(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread)
			return;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x88 / sizeof(uint32_t)] == 0 &&
		    node->m_Parameters[0x8C / sizeof(uint32_t)] != 0)
		{
			thread->StoreMethodInformation(&Handler_7E43B0, 0, &Local_7E4E90,
			                               node, (Scriptbaked*)GlobalScriptsArray[157]);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Faction", "Node", false, true);

		//  *(inst+0x60) = @0x7E43B0 (objdump @0x7E510B).
		inst->SetField60(&Handler_7E43B0);

		//  Member registrations in Create @0x7E50C0 (objdump,
		//  verified against the binary: 40 members, not 41 --
		//  the task list enumerates 40 entries, matching the
		//  binary's 40 AddMember calls).
		inst->AddMember(0x5b7, (char*)"92", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"3", 0);
		inst->AddMember(0x8e7, nullptr, 0);
		inst->AddMember(0x8e8, nullptr, 0);
		inst->AddMember(0x8e9, nullptr, 0);
		inst->AddMember(0x8ea, (char*)"true", 0);
		inst->AddMember(0x8eb, (char*)"true", 0);
		inst->AddMember(0x8ec, (char*)"13", 0);
		inst->AddMember(0x2a0, (char*)"1", 0);
		inst->AddMember(0x2a1, (char*)"1", 0);
		inst->AddMember(0x28f, (char*)"1", 0);
		inst->AddMember(0x8ed, (char*)"18", 0);
		inst->AddMember(0x8ee, (char*)"false", 0);
		inst->AddMember(0x8ef, (char*)"false", 0);
		inst->AddMember(0x8f0, (char*)"14", 0);
		inst->AddMember(0x8f1, (char*)"14", 0);
		inst->AddMember(0x8f2, (char*)"14", 0);
		inst->AddMember(0x8f3, (char*)"14", 0);
		inst->AddMember(0x8f4, (char*)"14", 0);
		inst->AddMember(0x8f5, (char*)"14", 0);
		inst->AddMember(0x8f6, (char*)"14", 0);
		inst->AddMember(0x8f7, (char*)"14", 0);
		inst->AddMember(0x8f8, (char*)"14", 0);
		inst->AddMember(0x8f9, (char*)"14", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x8fa, nullptr, 0);
		inst->AddMember(0x5b8, nullptr, 0);
		inst->AddMember(0x8fb, nullptr, 0);
		inst->AddMember(0x8fc, nullptr, 0);
		inst->AddMember(0x5b9, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x7fd, nullptr, 0);

		//  Method registrations in Create @0x7E50C0 (objdump):
		//  0x13B (thread @7E43B0, state @7E4440), 0x13C
		//  (@7E43B0/@7E4500), 0x1A0 (@7E43B0/@7E4640), 0x1D7
		//  (@7E43B0/@7E45F0), 0x1E7 (@7E43B0/@7E4430), 0x1FB
		//  (@7E43B0/@7E5070). All 6 method registrations are
		//  ported here.
		inst->AddMethod(0x13b, &Handler_7E43B0, &State_7E4440);
		inst->AddMethod(0x13c, &Handler_7E43B0, &State_7E4500);
		inst->AddMethod(0x1a0, &Handler_7E43B0, &State_7E4640);
		inst->AddMethod(0x1d7, &Handler_7E43B0, &State_7E45F0);
		inst->AddMethod(0x1e7, &Handler_7E43B0, &State_7E4430);
		inst->AddMethod(0x1fb, &Handler_7E43B0, &State_7E5070);

		//  Local registrations in Create @0x7E50C0 (objdump):
		//  (@7E43B0, tINTEGER [0xA3CEB8]), (@7E4E90, null),
		//  (@7E4680, null).
		inst->AddLocal(&Handler_7E43B0, tINTEGER);
		inst->AddLocal(&Local_7E4E90, nullptr);
		inst->AddLocal(&Local_7E4680, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Faction::Create();
