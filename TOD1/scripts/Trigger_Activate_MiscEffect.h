class Trigger_Activate_MiscEffect : public Scriptbaked
{
public:
	//  Purpose: node word at a byte offset in a node's parameter
	//  block as a Node* (params walks). Null guards are port-side
	//  (native dereferences unchecked; Area_Damage precedent).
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

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (missing properties leave zero; Trigger_Activate_Prop
	//  PollWord_869E80 precedent). Null guards are port-side.
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: model the native tSTRING PerformOperation(1)
	//  used by @0x631940: true when the string word is empty.
	//  The native compares against the empty-string constant
	//  @0x9B3356; the repo's StringType has no PerformOperation
	//  override (DataType base no-op), so the comparison is done
	//  directly (Trigger_Activate_Prop StringIsEmpty_631940
	//  precedent). A null word counts as empty (port-side guard).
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

	//  Purpose: misc-effect pair resolve @0x631940 (cdecl
	//  (thread, pair); pair[1] = node; called by Probe_7E78D0
	//  under CommonTriggerScriptNode). GOG has the real body in
	//  place at the VA, so this is a full port:
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5, re-polled before every
	//     comparison as native: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the
	//     name resolve below; any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string; a
	//     non-empty name also needs 0x5B7 == 0xB. Then finds that
	//     name below the base node (the parent for case 5, the
	//     CurrentScriptNode's scene for case 3), stores the result
	//     into 0x5B4 and gates on a saved callstack ref. 0x5B4
	//     nonzero, or 0x5B7 in {0xB, 0xE}, continues to the tail;
	//     otherwise pair[0] = 0;
	//   - tail: when the node has "ActionList" (@0x9C04D4),
	//     clears the 0x5B8 list (ListType op 3), walks the children
	//     that have the Cache params+0xD4 property and pushes those
	//     whose property word is 0 or 2 into the 0x5B8 list
	//     (ListType op 9); then, when the parent has
	//     "Reactivate" (@0x9C04C8), copies the parent's 0x5B9
	//     word into the node's 0x5B9.
	//  pair[0] is written as ebx or 0 and left untouched on the
	//  callstack-ref returns. Null guards are port-side
	//  (Trigger_Activate_Prop VmPair_631940 precedent).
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
			if (!StringIsEmpty_631940(word) &&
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
	//  gates on length (> 10) and the first 11 chars compared
	//  against "actionsound" (@0x9C04E8); an equal prefix fires
	//  CallPropertySetter(0x5BA, &firstChild) on the node
	//  (@0x86A6C0). The native runs the tSTRING operations
	//  8/7/10/1 on the pooled name; the repo's StringType has no
	//  PerformOperation override, so the equivalent prefix test is
	//  done directly (Trigger_Activate_Prop Helper_632060
	//  precedent). Null guards are port-side.
	static void Helper_632060(ScriptThread*, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[1];
		Node* firstChild = node ? node->m_FirstChild : nullptr;
		if (firstChild)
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

	//  Purpose: misc-effect probe @0x7E78D0 (cdecl (thread,
	//  &out); called by State_7E7C50/State_7E7D80): resolves this
	//  node under CommonTriggerScriptNode through VmPair_631940;
	//  a zero pair[0] writes *out = 0. Otherwise Helper_632060
	//  runs on the same pair (pair[1] re-set to the node) under
	//  CommonTriggerScriptNode and *out = pair[0] != 0. GOG has
	//  the real body in place at the VA. Null guards are
	//  port-side.
	static void Probe_7E78D0(ScriptThread* thread, int* out)
	{
		if (!thread || !out)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
		{
			*out = 0;
			return;
		}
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
		*out = pair[0] != 0 ? 1 : 0;
	}

	//  Purpose: misc-effect pair helper @0x631E90 (cdecl
	//  (thread, pair); pair[0] = node; called by VmCall_7E7A70
	//  under CommonTriggerScriptNode). GOG has the real body in
	//  place at the VA: when the node's 0x5BA word is nonzero it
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

	//  Purpose: misc-effect dispatch @0x7E7950 (cdecl (thread,
	//  0); called by VmCall_7E7A70): reads CurrentScriptNode's
	//  params[1] action code and drives the Cache params+0x568
	//  counter. 0x6B: journal _86B4B0(0x13A) on Cache, increment
	//  the counter and send script -7 to the Cache params+0x260
	//  node's params+0x0C node with {params[3], params[4],
	//  params[5]}. 0x6C: journal, decrement; while the counter
	//  stays positive it returns, otherwise journals again, zeroes
	//  it and sends script -8 (null args) to the same target.
	//  Other action codes return. Null guards are port-side.
	static void Effect_7E7950()
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const cache = CacheScriptNode;
		if (!node || !node->m_Parameters || !cache || !cache->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		uint32_t* const cacheParams = cache->m_Parameters;

		if (params[1] == 0x6B)
		{
			cache->_86B4B0(0x13A);
			cacheParams[0x568 / sizeof(uint32_t)] += 1;
			Node* const target = ParamNode(ParamNode(cache, 0x260), 0xC);
			uint32_t buf[3] = {
				params[0x0C / sizeof(uint32_t)],
				params[0x10 / sizeof(uint32_t)],
				params[0x14 / sizeof(uint32_t)],
			};
			SendScript(target, -7, buf);
		}
		else if (params[1] == 0x6C)
		{
			cache->_86B4B0(0x13A);
			int& counter = (int&)cacheParams[0x568 / sizeof(uint32_t)];
			counter -= 1;
			if (counter > 0)
				return;
			cache->_86B4B0(0x13A);
			counter = 0;
			Node* const target = ParamNode(ParamNode(cache, 0x260), 0xC);
			SendScript(target, -8, nullptr);
		}
	}

	//  Purpose: misc-effect wake call @0x7E7A70 (cdecl (thread,
	//  0); called by Helper_7E7AF0 and State_7E7DC0 with this
	//  node as CurrentScriptNode). GOG has the real body in place
	//  at the VA: runs Effect_7E7950, bails on a saved callstack
	//  ref, runs VmPair_631E90 under CommonTriggerScriptNode with
	//  pair {node}, bails again on a saved ref, then polls the
	//  parent's 0x5B9 word (@0x86A6A0): nonzero journals
	//  _86B4B0(0xC) on this node and zeroes params+0x34. Null
	//  guards are port-side.
	static void VmCall_7E7A70(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		Effect_7E7950();
		if (thread->HasCallStackRef())
			return;

		uint32_t pair[1] = {(uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631E90(thread, pair);
		if (thread->HasCallStackRef())
			return;

		Node* const parent = node->m_Parent;
		uint32_t prop5B9 = 0;
		if (parent)
			parent->GetScriptEntityPropertyValue(0x5B9, (uint8_t*)&prop5B9);
		if (prop5B9 != 0)
		{
			node->_86B4B0(0xC);
			params[0x34 / sizeof(uint32_t)] = 0;
		}
	}

	//  Purpose: misc-effect pair helper @0x631F90 (cdecl (thread,
	//  pair); pair[0] = node; called by Helper_7E7AF0 under
	//  CommonTriggerScriptNode). GOG has the real body in place
	//  at the VA: sets 0x5BE = 1 on the node, then, when its 0x5B5
	//  word is 1, copies the parent's 0x5BF word into 0x5B4. pair
	//  is not written. Null guards are port-side (native
	//  dereferences unchecked; a missing parent leaves the copied
	//  value 0; Trigger_Activate_Prop VmPair_631F90 precedent).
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

	//  Purpose: misc-effect fire helper @0x7E7AF0 (cdecl
	//  (thread, 0); called by State_7E7C10): probes this node
	//  through VmPair_631F90 (word preset to this
	//  node) under CommonTriggerScriptNode and bails plain on a
	//  saved callstack ref. When this node's params+0x20 float
	//  is positive, sends -6 with buffer {node, 0x13,
	//  params+0x20 float} (@0x869E60) to the Cache
	//  params+0x254 node's params+0x50 node and leaves
	//  CurrentScriptNode at CommonTrigger (native); otherwise
	//  restores this node and runs VmCall_7E7A70.
	//  Plain ret on every path (no DecreaseStateMessageCount
	//  here; the caller owns the tail). Null guards are
	//  port-side (native dereferences unchecked).
	static void Helper_7E7AF0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;

		uint32_t slotWord = (uint32_t)(uintptr_t)node;
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631F90(thread, &slotWord);
		if (thread->HasCallStackRef())
			return;

		const float value20 = *(const float*)&params[0x20 / sizeof(uint32_t)];
		if (value20 > 0.0f)
		{
			uint32_t buf[3] = {
				(uint32_t)(uintptr_t)node,
				0x13,
				*(const uint32_t*)&value20,
			};
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			SendScript(target, -6, buf);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			VmCall_7E7A70(thread, 0);
		}
	}

	//  Purpose: park thread handler @0x7E7B90 (field_60; thread
	//  handler for all six methods): AdjustStackSize(1) on
	//  state 0, states 1/2 gate pop(2) with a one-slot decrement
	//  on the pop paths, then the park epilogue (state 1,
	//  Sleeping set / SleepRealTime clear, GetSceneTime,
	//  deadline -1); default pops (objdump shape identical to
	//  Combo Handler_7DF670).
	static void Handler_7E7B90(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x7E7C40,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7E7C40(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7E7C50,
	//  objdump): probes through Probe_7E78D0;
	//  a nonzero probe ends the state. Otherwise journals
	//  _86B4B0(9) clearing params+0x28, then zeroes local slot
	//  0 unless the Cache params+0x254 node's params+0x90 word
	//  is zero AND this node IsDisabled (@0x88C8D0) reports
	//  true (the native store-0 paths), and journals
	//  _86B4B0(0xD) clearing params+0x38. Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7E7C50(ScriptThread* thread, void*)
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
		Probe_7E78D0(thread, &probeOut);
		if (probeOut != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(9);
		params[0x28 / sizeof(uint32_t)] = 0;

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

		node->_86B4B0(0xD);
		params[0x38 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7E7D10,
	//  objdump): runs the params+0x28 node through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode, journaling _86B4B0(9) on this node
	//  before the store-back; on a saved callstack ref it bails
	//  to the DecreaseStateMessageCount tail, and a zero result
	//  also journals _86B4B0(0xD) and clears params+0x38.
	//  Leaves CurrentScriptNode at CommonScriptNode (native).
	//  Null guards are port-side.
	static void State_7E7D10(ScriptThread* thread, void*)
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

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		uint32_t pair[2] = {0, params[0x28 / sizeof(uint32_t)]};
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		const uint32_t result = pair[0];

		node->_86B4B0(9);
		params[0x28 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (result == 0)
		{
			node->_86B4B0(0xD);
			params[0x38 / sizeof(uint32_t)] = 0;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E7D80,
	//  objdump): when params+0x38 is zero, probes through
	//  Probe_7E78D0, journals _86B4B0(0xD) and
	//  stores the probe word into params+0x38. Ends with a
	//  tail DecreaseStateMessageCount. Null guards are
	//  port-side.
	static void State_7E7D80(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x38 / sizeof(uint32_t)] == 0)
			{
				int probeOut = 0;
				Probe_7E78D0(thread, &probeOut);
				node->_86B4B0(0xD);
				params[0x38 / sizeof(uint32_t)] = (uint32_t)probeOut;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E7DC0,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node;
	//  when args[0] == 0x13 and not disabled, restores this
	//  node as CurrentScriptNode and runs VmCall_7E7A70 (the
	//  wake call above). Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences
	//  unchecked).
	static void State_7E7DC0(ScriptThread* thread, void* args)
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
			VmCall_7E7A70(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7E7C10,
	//  objdump): when params+0x34 is zero and params+0x38 is
	//  set, runs Helper_7E7AF0 (misc-effect fire). Ends with
	//  DecreaseStateMessageCount (tail jmp @0x48CD50).
	static void State_7E7C10(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x34 / sizeof(uint32_t)] == 0 &&
			    params[0x38 / sizeof(uint32_t)] != 0)
				Helper_7E7AF0(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_MiscEffect", "Node", false, false);

		//  *(inst+0x60) = @0x7E7B90 (objdump @0x7E7E5B).
		inst->SetField60(&Handler_7E7B90);

		//  Member registrations in Create @0x7E7E10 (objdump,
		//  verified against the binary; 15 members).
		inst->AddMember(0x837, (char*)"107", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x8cd, (char*)"1.000000", 0);
		inst->AddMember(0x8ce, (char*)"1.000000", 0);
		inst->AddMember(0x8cf, (char*)"0", 0);
		inst->AddMember(0x5b7, (char*)"107", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b5, nullptr, 0);

		//  Method registrations in Create @0x7E7E10 (objdump):
		//  0x13B (@7E7B90/@7E7C50), 0x13C (@7E7B90/@7E7D10),
		//  0x1A0 (@7E7B90/@7E7DC0), 0x1D7 (@7E7B90/@7E7D80),
		//  0x1E7 (@7E7B90/@7E7C40), 0x1FB (@7E7B90/@7E7C10).
		//  All 6 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_7E7B90, &State_7E7C50);
		inst->AddMethod(0x13c, &Handler_7E7B90, &State_7E7D10);
		inst->AddMethod(0x1a0, &Handler_7E7B90, &State_7E7DC0);
		inst->AddMethod(0x1d7, &Handler_7E7B90, &State_7E7D80);
		inst->AddMethod(0x1e7, &Handler_7E7B90, &State_7E7C40);
		inst->AddMethod(0x1fb, &Handler_7E7B90, &State_7E7C10);

		//  Local registration in Create (objdump @0x7E7FE3):
		//  (@7E7B90, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7E7B90, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_MiscEffect::Create();
