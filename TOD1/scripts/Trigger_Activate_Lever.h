class Trigger_Activate_Lever : public Scriptbaked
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
	//  camera_system PollPropNode precedent).
	static uint32_t PollWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: pair helper @0x631F90 (cdecl (thread, pair);
	//  pair[0] = node; called by Local_7E6180 state 0 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA (the old dump only had a SecuROM slot thunk): sets
	//  0x5BE = 1 on the node (@0x86A6C0), then, when its 0x5B5 word
	//  is 1, copies the parent's (node+0x40) 0x5BF word into 0x5B4.
	//  pair is not written. Null guards are port-side (native
	//  dereferences the parent unchecked; a missing parent leaves
	//  the copied value 0). Trigger_Activate_Prop VmPair_631F90
	//  precedent, re-verified @0x631F90.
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

	//  Purpose: pair-activate helper @0x631E90 (cdecl (thread,
	//  pair); pair[0] = node; called by Local_7E6180 states 3/4
	//  under CommonTriggerScriptNode). GOG has the real body in
	//  place at the VA. When the node's 0x5BA word is nonzero it
	//  sends script -5 with that word (@0x869E60) to the Cache
	//  params+0x254 node's params+0x3C node (gating on a callstack
	//  ref). Then, when the node has "APBonus" (@0x9C04E0,
	//  @0x86A0E0) and its 0x5BC word is positive, it fires
	//  TriggerGlobalScript 0x127 with that word (@0x86A340) on the
	//  Cache params+0x268 node's params+0x20 node. pair is not
	//  written. Null guards are port-side. Trigger_Activate_Prop
	//  VmPair_631E90 precedent, re-verified @0x631E90.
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

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (Trigger_Activate_Prop PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: model the native tSTRING PerformOperation(1) used by
	//  @0x631940: true when the string word is empty. Op 1
	//  (@0x87A4A1) calls AreEqual(params[1], params[2]) through
	//  vtable+0x38 and stores the bool result (1 = equal); the
	//  empty-string constant is @0x9B3356. The repo StringType has
	//  no PerformOperation override, so this is modelled directly
	//  (Trigger_Activate_Prop StringIsEmpty_631940 precedent). A
	//  null word counts as empty (port-side guard; native
	//  dereferences it).
	static bool StringIsEmpty_631940(const uint32_t word)
	{
		const char* text = (const char*)(uintptr_t)word;
		return !text || text[0] == '\0';
	}

	//  Purpose: run one operation of GlobalScriptsArray[65]
	//  (list(entity), @0xA3B8A8) through the DataType virtual so
	//  the port's ListType implementation owns the params layout
	//  (Trigger_Activate_Prop ListOp_Entity precedent).
	static void ListOp_Entity(const int operationId, uint32_t* params)
	{
		if (GlobalScriptsArray[65])
			((DataType*)GlobalScriptsArray[65])->PerformOperation(operationId, params);
	}

	//  Purpose: pair resolve @0x631940 (cdecl (thread, pair);
	//  pair[1] = node; called by VmCall_7E60B0 below under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA, so this is a full port:
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5, re-polled before every
	//     comparison as native: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the
	//     name resolve below; any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string (@0x9B3356,
	//     op1 = AreEqual). An EMPTY name also needs 0x5B7 == 0xB,
	//     otherwise pair[0] = 0 (native: `je find` on the op1 result,
	//     i.e. find when the name is non-empty; the earlier Prop-family
	//     ports have this test inverted, see @0x631A84). Then finds
	//     that name below the base node (the parent for case 5, the
	//     CurrentScriptNode's scene for case 3), stores the result
	//     into 0x5B4 and gates on a saved callstack ref. 0x5B4
	//     nonzero, or 0x5B7 in {0xB, 0xE}, continues to the tail;
	//     otherwise pair[0] = 0;
	//   - tail: when the node has "ActionList" (@0x9C04D4,
	//     @0x86A0E0), clears the 0x5B8 list (ListType op 3), walks
	//     the children that have the Cache params+0xD4 property
	//     (@0x86A130) and pushes those whose property word is 0 or 2
	//     into the 0x5B8 list (ListType op 9); then, when the parent
	//     has "Reactivate" (@0x9C04C8), copies the parent's 0x5B9
	//     word into the node's 0x5B9.
	//  pair[0] is written as ebx or 0 and left untouched on the
	//  callstack-ref returns. ebx is 1 on every reachable write
	//  (@0x631CED restores it), the 0xB flag only distinguishing
	//  the case-3/5 name gate. Null guards are port-side.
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

	//  Purpose: name-resolve pair helper @0x632060 (cdecl
	//  (thread, pair); pair[1] = node): takes the node+0x44
	//  first-child word of pair[1], pools its name (@0x488290) and
	//  runs the native tSTRING sequence directly (the repo
	//  StringType has no PerformOperation override,
	//  Trigger_Activate_Mounted_Gun Helper_632060 precedent):
	//  operations 8/7 compute the name length (gate > 10), operation
	//  10 builds substr(name, 0, 11) and operation 1 compares it
	//  with the "actionsound" literal (@0x9C04E8, op1 = AreEqual).
	//  On a match it fires CallPropertySetter(0x5BA, {first-child
	//  word, 0}) on pair[1] (@0x86A6C0). Always writes pair[0] = 1
	//  at the common exit (@0x632154) and frees the pooled name
	//  (@0x4778D0) there. Null guards are port-side (native
	//  dereferences unchecked).
	static void Helper_632060(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[1];
		if (node)
		{
			Node* firstChild = node->m_FirstChild;   //  node+0x44
			if (firstChild)
			{
				const char* name = firstChild->GetName();
				if (name && std::strlen(name) > 10 &&
				    std::strncmp(name, "actionsound", 11) == 0)
				{
					uint32_t setterPair[2] = {(uint32_t)(uintptr_t)firstChild, 0};
					node->CallPropertySetter(0x5BA, setterPair);
				}
			}
		}
		pair[0] = 1;
	}

	//  Purpose: lever-target resolve @0x7E60B0 (cdecl (thread,
	//  &out); called by State_7E6460 and State_7E65C0 with
	//  CurrentScriptNode = this node; GOG has the real body in
	//  place at the VA, the old dump only had a SecuROM slot thunk):
	//  probes this node under CommonTriggerScriptNode through
	//  VmPair_631940 (pair {0, node}); a zero pair[0] writes
	//  *out = 0. Then Helper_632060 runs under
	//  CommonTriggerScriptNode (pair {pair[0], node}) and a zero
	//  pair[0] also writes *out = 0. Otherwise, when params+0x28 is
	//  set, it finds "Default_Lever" (@0x9C98A0,
	//  FindNode_Impl @0x88EB60) below that node, journals
	//  _86B4B0(9) and stores the result back into params+0x28; a
	//  saved callstack ref returns with *out untouched. Finally
	//  *out = (params+0x28 != 0). CurrentScriptNode is left set to
	//  CommonTriggerScriptNode (native does not restore it). Null
	//  guards are port-side (native dereferences unchecked).
	static void VmCall_7E60B0(ScriptThread* thread, int* out)
	{
		if (!thread || !out)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;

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
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}

		if (params[0x28 / sizeof(uint32_t)] != 0)
		{
			Node* base = (Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)];
			int findArgs[2] = {0, (int)"Default_Lever"};
			base->FindNode_Impl(findArgs);
			node->_86B4B0(9);
			params[0x28 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
				return;
		}

		*out = params[0x28 / sizeof(uint32_t)] != 0 ? 1 : 0;
	}

	//  Purpose: park thread handler @0x7E6370 (field_60; thread
	//  handler for methods 0x13B/0x13C/0x1A0/0x1D7/0x1E7/0x1FB):
	//  AdjustStackSize(1) on state 0, states 1/2 gate pop(2) with a
	//  one-slot decrement on the pop paths, park epilogue (state 1,
	//  Sleeping set / SleepRealTime clear, GetSceneTime, deadline
	//  -1); default decrements and pops (objdump shape identical
	//  to Dummy Handler_7E3380).
	static void Handler_7E6370(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x7E6450, objdump):
	//  the native body is a bare tail-jump to
	//  DecreaseStateMessageCount (@0x48CD50); no other work.
	static void State_7E6450(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7E6460, objdump):
	//  probes through VmCall_7E60B0 (above); a nonzero
	//  probe ends the state. Otherwise journals _86B4B0(9) and
	//  zeroes params+0x28, then zeroes local slot 0 unless the
	//  Cache params+0x254 node's params+0x90 word is zero AND
	//  this node IsDisabled (@0x88C8D0) reports true (the native
	//  store-0 paths); journals _86B4B0(0xB) and zeroes
	//  params+0x30. Ends with DecreaseStateMessageCount.
	//  Null guards on the cache chain are port-side.
	static void State_7E6460(ScriptThread* thread, void*)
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
		VmCall_7E60B0(thread, &probeOut);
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

		node->_86B4B0(0xB);
		params[0x30 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7E6520, objdump):
	//  drops tagged-for-unload nodes from params+0x28/+0x24 through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(9/8) on this node after each step and storing
	//  pair[0] back; a zeroed params+0x28 also zeroes params+0x30
	//  (journal _86B4B0(0xB)); a thread+0x3C gate after the first
	//  step bails to the tail DecreaseStateMessageCount
	//  (@0x48CD50).
	static void State_7E6520(ScriptThread* thread, void*)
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

		auto clearStep = [&](int byteOffset, int journalAfter) -> uint32_t
		{
			uint32_t pair[2] = {0, params[byteOffset / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(journalAfter);
			params[byteOffset / sizeof(uint32_t)] = pair[0];
			return pair[0];
		};

		const uint32_t cleared28 = clearStep(0x28, 9);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (cleared28 == 0)
		{
			node->_86B4B0(0xB);
			params[0x30 / sizeof(uint32_t)] = 0;
		}

		clearStep(0x24, 8);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E65C0, objdump):
	//  when params+0x30 is still zero, probes through
	//  VmCall_7E60B0 (above), journals _86B4B0(0xB) and
	//  stores the probe word into params+0x30; thread+0x3C and
	//  zero-result gates bail to the tail. Otherwise, when
	//  params+0x2C is nonzero it journals _86B4B0(7) and zeroes
	//  the params+0x20 float before installing the
	//  Handler_7E6370 -> Local_7E6180 transition (@0x48CE10,
	//  field_4=0) with global script GlobalScriptsArray[115]
	//  (native [0xA3B970]); when params+0x2C is zero the install
	//  requires params+0x18 != 0. Ends with
	//  DecreaseStateMessageCount.
	static void State_7E65C0(ScriptThread* thread, void*)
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

		if (params[0x30 / sizeof(uint32_t)] == 0)
		{
			int probeOut = 0;
			VmCall_7E60B0(thread, &probeOut);
			node->_86B4B0(0xB);
			params[0x30 / sizeof(uint32_t)] = (uint32_t)probeOut;
			if (thread->HasCallStackRef() || probeOut == 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		if (params[0x2C / sizeof(uint32_t)] != 0)
		{
			node->_86B4B0(7);
			params[0x20 / sizeof(uint32_t)] = 0;
		}
		else if (params[0x18 / sizeof(uint32_t)] == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		thread->StoreMethodInformation(&Handler_7E6370, 0, &Local_7E6180,
		                               node, (Scriptbaked*)GlobalScriptsArray[115]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E6650, objdump):
	//  when args[0] == 0x13 and this node is not disabled
	//  (IsDisabled @0x88C8D0), wakes the thread (Sleeping cleared,
	//  frame-wait deadline -1, thread+0x30/0x34 words); ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7E6650(ScriptThread* thread, void* args)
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

	//  Purpose: lever-animation local @0x7E5F70 (null local;
	//  transition target pushed by Local_7E6180): state 0
	//  dispatches on params+0x04 (lever mode): 0xF fires global
	//  script 0x275 (@0x86A340, null args) on the params+0x28
	//  node then gates pop(1) into the pop exit (only a yield
	//  result 1 returns); 0x10 fires 0x276 then gates pop(2)
	//  into the pop exit; 0x11 fires 0x275 then gates pop(3)
	//  (only a yield result 1 returns; no-ref and other results
	//  take the sleep epilogue) -- other modes pop. States 1
	//  (gate pop(1)/pop; jump-table entry @0x7E608C lands at
	//  0x7E602D, after the 0x275 fire, so it does not fire),
	//  2 (gate pop(2)/pop), 3
	//  (gate pop(3) into the sleep epilogue), 4/5 (gate pop(5),
	//  fire 0x276, gate pop(6)/pop) and 6 (gate pop(6)/pop)
	//  enter at the corresponding gates. The sleep epilogue
	//  parks at state 4 with SetSleepTime(params+0x14 float,
	//  false) (@0x48F2E0). Null guards are port-side.
	static void Local_7E5F70(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		auto fire = [&](int scriptId)
		{
			Node* target = (Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)];
			if (target)
				target->TriggerGlobalScript(scriptId, nullptr);
		};
		auto gatePop = [&](int gateState)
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
		auto gateSleep3 = [&]() -> bool
		{
			if (!thread->HasCallStackRef())
				return false;
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
			{
				thread->PopFromCallstack();
				return true;
			}
			return result == 1;
		};
		auto sleepEpilogue = [&]()
		{
			thread->GetCurrentStackElement()->m_Current = 4;
			thread->SetSleepTime(
				*(const float*)&params[0x14 / sizeof(uint32_t)], false);
		};

		switch (state)
		{
		case 0:
		{
			const int mode = (int)params[0x04 / sizeof(uint32_t)];
			if (mode == 0x11)
			{
				fire(0x275);
				if (gateSleep3())
					return;
				sleepEpilogue();
				return;
			}
			if (mode == 0x10)
			{
				fire(0x276);
				gatePop(2);
				return;
			}
			if (mode == 0xF)
			{
				fire(0x275);
				gatePop(1);
				return;
			}
			thread->PopFromCallstack();
			return;
		}

		case 1:
			//  Jump-table entry @0x7E608C -> 0x7E602D: the gate after
			//  the mode-0xF 0x275 fire, so state 1 does not fire.
			gatePop(1);
			return;

		case 2:
			gatePop(2);
			return;

		case 3:
			if (gateSleep3())
				return;
			sleepEpilogue();
			return;

		case 4:
		case 5:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(5);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			fire(0x276);
			gatePop(6);
			return;

		case 6:
			gatePop(6);
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: lever-activation local @0x7E6180 (null local;
	//  transition target installed by State_7E65C0 and
	//  State_7E63F0): state 0 journals _86B4B0(5) on this node,
	//  zeroes params+0x18, runs the VM pair helper under
	//  CommonTriggerScriptNode (VmPair_631F90, pair output
	//  dead) and gates pop(1); while params+0x20 (float) > 0 it
	//  sends -6 {node, 0x13, params+0x20} (@0x869E60) to the
	//  Cache254 params+0x50 node and gates pop(2), then parks at
	//  state 3 with SetSleepTime(-1.0f, false) (@0x48F2E0). States
	//  3/4 gate pop(4) into the VM pair helper @0x631E90
	//  (VmPair_631E90) under CommonTriggerScriptNode, gate
	//  pop(5), park at state 6 and PushToCallStack (@0x48E700)
	//  Local_7E5F70 with this node and dummy
	//  GlobalScriptsArray[115] (native [0xA3B970]). State 5
	//  enters at the pop(5) gate. States 6/7 gate pop(7); a
	//  nonzero property 0x5B9 poll (@0x86A6A0) on this node's
	//  parent journals _86B4B0(0xA) and zeroes params+0x2C
	//  before popping; other states pop.
	static void Local_7E6180(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		auto doGate = [&](int gateState) -> bool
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
		auto sendMinus6 = [&]()
		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			const float value = *(const float*)&params[0x20 / sizeof(uint32_t)];
			uint32_t args[3] = {(uint32_t)(uintptr_t)node, 0x13,
			                    *(const uint32_t*)&value};
			SendScript(target, -6, args);
		};
		auto park3 = [&]()
		{
			thread->GetCurrentStackElement()->m_Current = 3;
			thread->SetSleepTime(-1.0f, false);
		};

		switch (state)
		{
		case 0:
		{
			node->_86B4B0(5);
			params[0x18 / sizeof(uint32_t)] = 0;
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			VmPair_631F90(thread, pair);
			if (doGate(1))
				return;
			if (*(const float*)&params[0x20 / sizeof(uint32_t)] > 0.0f)
			{
				sendMinus6();
				if (doGate(2))
					return;
			}
			park3();
			return;
		}

		case 1:
			if (doGate(1))
				return;
			if (*(const float*)&params[0x20 / sizeof(uint32_t)] > 0.0f)
			{
				sendMinus6();
				if (doGate(2))
					return;
			}
			park3();
			return;

		case 2:
			if (doGate(2))
				return;
			park3();
			return;

		case 3:
		case 4:
		{
			if (doGate(4))
				return;
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			VmPair_631E90(thread, pair);
			if (doGate(5))
				return;
			thread->GetCurrentStackElement()->m_Current = 6;
			thread->PushToCallStack(&Local_7E5F70, 0, node,
			                        (void*)GlobalScriptsArray[115]);
			return;
		}

		case 5:
			if (doGate(5))
				return;
			thread->GetCurrentStackElement()->m_Current = 6;
			thread->PushToCallStack(&Local_7E5F70, 0, node,
			                        (void*)GlobalScriptsArray[115]);
			return;

		case 6:
		case 7:
			if (doGate(7))
				return;
			if (PollWord_86A6A0(node->m_Parent, 0x5B9) != 0)
			{
				node->_86B4B0(0xA);
				params[0x2C / sizeof(uint32_t)] = 0;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: paired state for method 0x1FB (@0x7E63F0, objdump):
	//  when params+0x2C == 0: a nonzero params+0x30 installs the
	//  Handler_7E6370 -> Local_7E6180 transition (@0x48CE10,
	//  field_4=0) on this node with global script
	//  GlobalScriptsArray[115] (native [0xA3B970]); a zero
	//  params+0x30 journals _86B4B0(5) and sets params+0x18 = 1.
	//  Ends with DecreaseStateMessageCount.
	static void State_7E63F0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x2C / sizeof(uint32_t)] == 0)
			{
				if (params[0x30 / sizeof(uint32_t)] != 0)
				{
					thread->StoreMethodInformation(&Handler_7E6370, 0, &Local_7E6180,
					                               node, (Scriptbaked*)GlobalScriptsArray[115]);
				}
				else
				{
					node->_86B4B0(5);
					params[0x18 / sizeof(uint32_t)] = 1;
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Lever", "Node", false, true);
		
		//  *(inst+0x60) = @0x7E6370 (objdump @0x7E66DB).
		inst->SetField60(&Handler_7E6370);

		//  Member registrations in Create @0x7E6690 (objdump,
		//  verified against the binary; 13 members).
		inst->AddMember(0x5b7, (char*)"15", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"3", 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0x8db, nullptr, 0);
		inst->AddMember(0x88c, (char*)"false", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x83a, nullptr, 0);

		//  Method registrations in Create @0x7E6690 (objdump):
		//  0x13B (thread @7E6370, state @7E6460), 0x13C
		//  (@7E6370/@7E6520), 0x1A0 (@7E6370/@7E6650), 0x1D7
		//  (@7E6370/@7E65C0), 0x1E7 (@7E6370/@7E6450), 0x1FB
		//  (@7E6370/@7E63F0). All 6 method registrations are
		//  ported here.
		inst->AddMethod(0x13b, &Handler_7E6370, &State_7E6460);
		inst->AddMethod(0x13c, &Handler_7E6370, &State_7E6520);
		inst->AddMethod(0x1a0, &Handler_7E6370, &State_7E6650);
		inst->AddMethod(0x1d7, &Handler_7E6370, &State_7E65C0);
		inst->AddMethod(0x1e7, &Handler_7E6370, &State_7E6450);
		inst->AddMethod(0x1fb, &Handler_7E6370, &State_7E63F0);

		//  Local registrations in Create @0x7E6690 (objdump):
		//  (@7E6370, tINTEGER), (@7E6180, null), (@7E5F70, null).
		inst->AddLocal(&Handler_7E6370, tINTEGER);
		inst->AddLocal(&Local_7E6180, nullptr);
		inst->AddLocal(&Local_7E5F70, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Lever::Create();