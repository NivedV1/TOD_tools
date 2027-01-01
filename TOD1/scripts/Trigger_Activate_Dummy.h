class Trigger_Activate_Dummy : public Scriptbaked
{
public:
	//  Purpose: node word at a byte offset in a node's parameter
	//  block as a Node* (params walks). Null guards are port-side
	//  (native dereferences unchecked); Area_Damage precedent.
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (camera_system SendScript).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one entity property word (@0x86A6A0
	//  GetScriptEntityPropertyValue) and return it (zeroed first;
	//  Trigger_Activate_Prop PollWord_86A6A0 precedent).
	static uint32_t PollWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: model the native tSTRING PerformOperation(1)
	//  (AreEqual) used by @0x631940: true when the string word is
	//  empty. Op 1 dispatches vtable+0x38, DataType::AreEqual
	//  (@0x7A1F00); StringType has no PerformOperation override in
	//  the repo (Trigger_Activate_Prop precedent). A null word
	//  counts as empty (port-side guard; native dereferences it).
	static bool StringIsEmpty_631940(const uint32_t word)
	{
		const char* text = (const char*)(uintptr_t)word;
		return !text || text[0] == '\0';
	}

	//  Purpose: run one operation of GlobalScriptsArray[65]
	//  (list(entity), @0xA3B8A8) through the DataType virtual so
	//  the port's ListType implementation owns the params layout.
	static void ListOp_Entity(const int operationId, uint32_t* params)
	{
		if (GlobalScriptsArray[65])
			((DataType*)GlobalScriptsArray[65])->PerformOperation(operationId, params);
	}

	//  Purpose: trigger-probe pair helper @0x631F90 (cdecl
	//  (thread, pair); pair[0] = node; invoked by Helper_7E32E0
	//  under CommonTriggerScriptNode). GOG has the real body in
	//  place at the VA (the old dump's SecuROM slot jump is
	//  gone): sets 0x5BE = 1 on the node, then, when its 0x5B5
	//  word is 1, copies the parent's 0x5BF word into 0x5B4. pair
	//  is not written. Null guards are port-side (native
	//  dereferences the parent unchecked; a missing parent leaves
	//  the copied value 0; Trigger_Activate_Prop VmPair_631F90
	//  precedent).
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

	//  Purpose: activate pair helper @0x631E90 (cdecl (thread,
	//  pair); pair[0] = node; called by VmCall_7E3240 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA. When the node's 0x5BA word is nonzero it sends
	//  script -5 with that word to the Cache params+0x254 node's
	//  params+0x3C node (gating on a callstack ref). Then, when the
	//  node has "APBonus" (@0x9C04E0) and its 0x5BC word is
	//  positive, it fires TriggerGlobalScript 0x127 with that word
	//  on the Cache params+0x268 node's params+0x20 node. pair is
	//  not written. Null guards are port-side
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

	//  Purpose: dummy-target pair resolve @0x631940 (cdecl (thread,
	//  pair); pair[1] = node; called by VmCall_7E3180 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA, so this is a full port:
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5, re-polled before every
	//     comparison as native: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the
	//     name resolve below; any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string
	//     (tSTRING op1 AreEqual, vtable+0x38); an empty name also
	//     needs 0x5B7 == 0xB. Then re-polls/re-journals 0x5B6 and
	//     finds that name below the base node (the parent for
	//     case 5, the CurrentScriptNode's scene for case 3),
	//     stores the result into 0x5B4 and gates on a saved
	//     callstack ref. 0x5B4 nonzero, or 0x5B7 in {0xB, 0xE},
	//     continues to the tail; otherwise pair[0] = 0;
	//   - tail: when the node has "ActionList" (@0x9C04D4),
	//     clears the 0x5B8 list (ListType op 3), walks the children
	//     that have the Cache params+0xD4 property and pushes those
	//     whose property word (index ebx) is 0 or 2 into the 0x5B8
	//     list (ListType op 9); then, when the parent has
	//     "Reactivate" (@0x9C04C8), copies the parent's 0x5B9
	//     word into the node's 0x5B9.
	//  pair[0] is written as ebx or 0 and left untouched on the
	//  callstack-ref returns. ebx is 1 on every reachable write
	//  (@0x631CED restores it), the 0xB flag only distinguishing
	//  the case-3/5 name gate. Null guards are port-side
	//  (Trigger_Activate_Radar VmPair_631940 precedent, which
	//  matches the re-poll/re-journal before the find).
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

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (native passes a reused stack slot; missing
	//  properties leave zero here, Trigger_Activate_Prop
	//  PollWord_869E80 precedent). Null guards are port-side.
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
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
	//  directly (Trigger_Activate_Prop Helper_632060 precedent).
	//  Null guards are port-side (native dereferences unchecked).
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

	//  Purpose: target resolve @0x7E3180 (cdecl (thread, &out);
	//  invoked by State_7E3440 and State_7E35E0). GOG has the
	//  real body in place at the VA (the old dump's SecuROM slot
	//  jump is gone), so this is a full port: under
	//  CommonTriggerScriptNode it probes the current node through
	//  VmPair_631940 with pair {0, node}; a zero pair[0] writes
	//  *out = 0. The plaintext pair helper Helper_632060 then runs
	//  under CommonTriggerScriptNode on {0, node} again, and *out
	//  is 1 when its pair[0] is nonzero, else 0. The native leaves
	//  pair[0] uninitialized on its stack and reads it after each
	//  call; it is zero-initialized here (Helper_7EC610
	//  precedent) because only a callstack-ref early return
	//  inside VmPair_631940 can observe the uninitialized word.
	//  Null guards are port-side.
	static void VmCall_7E3180(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !out)
			return;

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631940(thread, pair);
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}

		pair[1] = (uint32_t)(uintptr_t)node;
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Helper_632060(thread, pair);
		*out = (pair[0] != 0) ? 1 : 0;
	}

	//  Purpose: wake helper @0x7E3240 (cdecl (thread, unused);
	//  invoked by Helper_7E32E0 on the non-positive-float path and
	//  by State_7E3620 when args[0] == 0x13 and the node is not
	//  disabled). GOG has the real body in place at the VA: when
	//  params+0x1C is a node, polls its entity property 0x372 and
	//  fires TriggerGlobalScript 0x13E (null args) on the polled
	//  node. Then (gating on a saved callstack ref) probes this
	//  node through VmPair_631E90 (pair preset {node, 0}) under
	//  CommonTriggerScriptNode, gates again on a saved ref, and
	//  finally, when the parent's 0x5B9 word is nonzero, journals
	//  _86B4B0(9) on this node and clears params+0x28. Null
	//  guards are port-side (native dereferences unchecked).
	static void VmCall_7E3240(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;

		Node* propNode = (Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)];
		if (propNode)
		{
			Node* polled = (Node*)(uintptr_t)PollWord_86A6A0(propNode, 0x372);
			if (polled)
				polled->TriggerGlobalScript(0x13E, nullptr);
		}

		if (thread->HasCallStackRef())
			return;

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631E90(thread, pair);

		if (thread->HasCallStackRef())
			return;

		if (PollWord_86A6A0(node->m_Parent, 0x5B9) != 0)
		{
			node->_86B4B0(9);
			params[0x28 / sizeof(uint32_t)] = 0;
		}
	}

	//  Purpose: dummy-fire helper @0x7E32E0 (cdecl (thread, 0);
	//  called by State_7E3400): sets CurrentScriptNode to
	//  CommonTriggerScriptNode ([0xA3B598]), probes it through
	//  VmPair_631F90 (pair preset {node, 0}),
	//  and bails on a saved callstack ref. When this node's
	//  params+0x14 float is positive, sends -6 with buffer
	//  {node, 0x13, params+0x14 float} (@0x869E60) to the
	//  Cache params+0x254 node's params+0x50 node and leaves
	//  CurrentScriptNode set to CommonTrigger (native);
	//  otherwise restores this node and runs VmCall_7E3240.
	//  Null guards are port-side (native dereferences unchecked).
	static void Helper_7E32E0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631F90(thread, pair);
		if (thread->HasCallStackRef())
			return;

		const float value14 = *(const float*)&params[0x14 / sizeof(uint32_t)];
		if (value14 > 0.0f)
		{
			uint32_t buf[3] = {
				(uint32_t)(uintptr_t)node,
				0x13,
				*(const uint32_t*)&value14,
			};
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			SendScript(target, -6, buf);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			VmCall_7E3240(thread, 0);
		}
	}

	//  Purpose: park thread handler @0x7E3380 (field_60; thread
	//  handler for all six methods): AdjustStackSize(1) on
	//  state 0, states 1/2 gate pop(2) with a one-slot decrement
	//  on the pop paths, then the park epilogue (state 1,
	//  Sleeping set / SleepRealTime clear, GetSceneTime,
	//  deadline -1); default pops (objdump shape identical to
	//  Combo Handler_7DF670).
	static void Handler_7E3380(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1FB (@0x7E3400,
	//  objdump): when params+0x28 is zero and params+0x2C is
	//  set, runs Helper_7E32E0 (dummy fire). Ends with
	//  DecreaseStateMessageCount (tail jmp @0x48CD50).
	static void State_7E3400(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x28 / sizeof(uint32_t)] == 0 &&
			    params[0x2C / sizeof(uint32_t)] != 0)
				Helper_7E32E0(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7E3430,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7E3430(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7E3440,
	//  objdump): probes through VmCall_7E3180;
	//  a nonzero probe ends the state. Otherwise journals
	//  _86B4B0(6) clearing params+0x1C, then zeroes local slot
	//  0 unless the Cache params+0x254 node's params+0x90 word
	//  is zero AND this node IsDisabled (@0x88C8D0) reports
	//  true (the native store-0 paths), and journals
	//  _86B4B0(0xA) clearing params+0x2C. Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7E3440(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		int probeOut = 0;
		VmCall_7E3180(thread, &probeOut);
		if (probeOut != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(6);
		params[0x1C / sizeof(uint32_t)] = 0;

		Node* cache254 = ParamNode(CacheScriptNode, 0x254);
		const uint32_t chain90 = (cache254 && cache254->m_Parameters)
			? cache254->m_Parameters[0x90 / sizeof(uint32_t)]
			: 0;
		bool zeroSlot = true;
		if (chain90 == 0)
		{
			bool disabled = false;
			node->IsDisabled(&disabled);
			zeroSlot = !disabled;
		}
		if (zeroSlot)
			thread->CurrentLocalSlot(0) = 0;

		node->_86B4B0(0xA);
		params[0x2C / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7E3500,
	//  objdump): runs params+0x1C/+0x20/+0x24 nodes through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode, journaling _86B4B0(6/7/8) on this node
	//  before each store-back and bailing to the
	//  DecreaseStateMessageCount tail on a saved callstack ref
	//  after the first two stores; a zero first result also
	//  journals _86B4B0(0xA) and clears params+0x2C. Leaves
	//  CurrentScriptNode at CommonScriptNode (native).
	//  Null guards are port-side.
	static void State_7E3500(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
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

		uint32_t result = clearPair(0x1C);
		node->_86B4B0(6);
		params[0x1C / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0xA);
			params[0x2C / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x20);
		node->_86B4B0(7);
		params[0x20 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x24);
		node->_86B4B0(8);
		params[0x24 / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E35E0,
	//  objdump): when params+0x2C is zero, probes through
	//  VmCall_7E3180, journals _86B4B0(0xA)
	//  and stores the probe word into params+0x2C. Ends with a
	//  tail DecreaseStateMessageCount. Null guards port-side.
	static void State_7E35E0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x2C / sizeof(uint32_t)] == 0)
			{
				int probeOut = 0;
				VmCall_7E3180(thread, &probeOut);
				node->_86B4B0(0xA);
				params[0x2C / sizeof(uint32_t)] = (uint32_t)probeOut;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E3620,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node;
	//  when args[0] == 0x13 and not disabled, restores this
	//  node as CurrentScriptNode and runs VmCall_7E3240.
	//  Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences unchecked).
	static void State_7E3620(ScriptThread* thread, void* args)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		const int* data = (const int*)args;
		if (node && data && data[0] == 0x13 && !disabled)
		{
			ScriptThread::CurrentScriptNode = node;
			VmCall_7E3240(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Dummy", "Node", false, false);
		
		//  *(inst+0x60) = @0x7E3380 (objdump @0x7E36BB).
		inst->SetField60(&Handler_7E3380);

		//  Member registrations in Create @0x7E3670 (objdump,
		//  verified against the binary; 12 members).
		inst->AddMember(0x5b7, (char*)"111", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b6, (char*)"", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b5, (char*)"3", 0);

		//  Method registrations in Create @0x7E3670 (objdump):
		//  0x13B (@7E3380/@7E3440), 0x13C (@7E3380/@7E3500),
		//  0x1A0 (@7E3380/@7E3620), 0x1D7 (@7E3380/@7E35E0),
		//  0x1E7 (@7E3380/@7E3430), 0x1FB (@7E3380/@7E3400).
		//  All 6 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_7E3380, &State_7E3440);
		inst->AddMethod(0x13c, &Handler_7E3380, &State_7E3500);
		inst->AddMethod(0x1a0, &Handler_7E3380, &State_7E3620);
		inst->AddMethod(0x1d7, &Handler_7E3380, &State_7E35E0);
		inst->AddMethod(0x1e7, &Handler_7E3380, &State_7E3430);
		inst->AddMethod(0x1fb, &Handler_7E3380, &State_7E3400);

		//  Local registration in Create (objdump @0x7E381B):
		//  (@7E3380, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7E3380, tINTEGER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Dummy::Create();