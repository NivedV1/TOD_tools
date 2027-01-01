class Trigger_Activate_Door : public Scriptbaked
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

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (native passes a reused stack slot; missing
	//  properties leave zero here, Gate_AICtrl PollWord_869E80
	//  precedent). Null guards are port-side.
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: model the native tSTRING PerformOperation(1)
	//  used by @0x631940: true when the string word is empty.
	//  The native compares against the empty-string constant
	//  @0x9B3356; op 1 in StringType::PerformOperation @0x87A380
	//  (block @0x87A4A1) just calls AreEqual(params[1], params[2]),
	//  and StringType has no PerformOperation override in the repo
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
	//  the port's ListType implementation owns the params layout.
	static void ListOp_Entity(const int operationId, uint32_t* params)
	{
		if (GlobalScriptsArray[65])
			((DataType*)GlobalScriptsArray[65])->PerformOperation(operationId, params);
	}

	//  Purpose: door-target pair resolve @0x631940 (cdecl
	//  (thread, pair); pair[1] = node; called by Helper_7E2930
	//  under CommonTriggerScriptNode). GOG has the real body in
	//  place at the VA, so this is a full port (per-file copy of
	//  the verified Trigger_Activate_Prop VmPair_631940, which
	//  carries the full behaviour documentation):
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5, re-polled before every
	//     comparison as native: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the
	//     name resolve below;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string; an
	//     empty name also needs 0x5B7 == 0xB. Then finds that name
	//     below the base node (the parent for case 5, the
	//     CurrentScriptNode's scene for case 3), stores the result
	//     into 0x5B4 and gates on a saved callstack ref. 0x5B4
	//     nonzero, or 0x5B7 in {0xB, 0xE}, continues to the tail;
	//     otherwise pair[0] = 0;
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
	//  directly (Trigger_Activate_Prop Helper_632060 precedent).
	//  Null guards are port-side (native dereferences unchecked).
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

	//  Purpose: name-match pair helper @0x632000 (cdecl
	//  (thread, pair); pair[1] = node): walks the node's
	//  m_FirstChild chain (m_NextSibling links), comparing each
	//  link's GetName (@0x48C3E0) against "AICtrl" (@0x9BDE40)
	//  through tSTRING PerformOperation 1 (AreEqual). The first
	//  match stores the link word into pair[0] and returns; chain
	//  exhaustion stores pair[0] = 0. StringType has no
	//  PerformOperation override in the port, so the comparison is
	//  modelled directly with strcmp (Helper_632060 precedent).
	//  Null guards are port-side.
	static void Helper_632000(ScriptThread*, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[1];
		if (node)
		{
			for (Node* link = node->m_FirstChild; link; link = link->m_NextSibling)
			{
				const char* name = link->GetName();
				if (name && std::strcmp(name, "AICtrl") == 0)
				{
					pair[0] = (uint32_t)(uintptr_t)link;
					return;
				}
			}
		}
		pair[0] = 0;
	}

	//  Purpose: pair helper @0x631F90 (cdecl (thread, pair);
	//  pair[0] = node; called by Local_7E2A80 state 0 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA: sets 0x5BE = 1 on the node, then, when its 0x5B5
	//  word is 1, copies the parent's 0x5BF word into 0x5B4. pair
	//  is not written. Null guards are port-side (native
	//  dereferences the parent unchecked; a missing parent leaves
	//  the copied value 0).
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
	//  pair); pair[0] = node; called by Local_7E2A80 states 3/4
	//  under CommonTriggerScriptNode). GOG has the real body in
	//  place at the VA. When the node's 0x5BA word is nonzero it
	//  sends script -5 with that word to the Cache params+0x254
	//  node's params+0x3C node (gating on a callstack ref). Then,
	//  when the node has "APBonus" (@0x9C04E0) and its 0x5BC word
	//  is positive, it fires TriggerGlobalScript 0x127 with that
	//  word on the Cache params+0x268 node's params+0x20 node.
	//  pair is not written. Null guards are port-side.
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

	//  Purpose: resolve this node's door node into *out
	//  (script-local helper @0x7E2930, cdecl (thread, &out);
	//  called by State_7E2D60/State_7E2EC0). GOG has the real body
	//  in place at the VA, so this is a full port:
	//   - runs VmPair_631940 with pair {out, saved
	//     CurrentScriptNode} under CommonTriggerScriptNode (the
	//     native leaves pair[0] uninitialised; zero-initialised
	//     here); a zero pair[0] writes *out = 0;
	//   - runs Helper_632060 the same way (its pair[0] is always
	//     1, so the zero check is the native dead branch);
	//   - reads this node's params+0x28 door node; a null door
	//     journals _86B4B0(9), zeroes params+0x28 and writes
	//     *out = 0;
	//   - tests HasPropertyId (@0x86A130) on the door node with the
	//     Cache params+0xAC property id; a miss does the same
	//     journal/clear/*out = 0;
	//   - runs Helper_632000 with pair {out, door node} under
	//     CommonTriggerScriptNode; a saved callstack ref returns
	//     leaving *out untouched, otherwise journals _86B4B0(9)
	//     and stores pair[0] back into params+0x28 with *out = 1,
	//     or zeroes params+0x28 with *out = 0 when no "AICtrl" link
	//     matched.
	//  Null guards are port-side.
	static void Helper_7E2930(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* parameters = node->m_Parameters;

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

		Node* doorNode = (Node*)(uintptr_t)parameters[0x28 / sizeof(uint32_t)];
		if (!doorNode)
		{
			node->_86B4B0(9);
			parameters[0x28 / sizeof(uint32_t)] = 0;
			*out = 0;
			return;
		}

		const uint32_t cacheProp = (CacheScriptNode && CacheScriptNode->m_Parameters)
			? CacheScriptNode->m_Parameters[0xAC / sizeof(uint32_t)] : 0;
		int hasProp[2] = {0, (int)cacheProp};
		doorNode->HasPropertyId(hasProp);
		if (hasProp[0] == 0)
		{
			node->_86B4B0(9);
			parameters[0x28 / sizeof(uint32_t)] = 0;
			*out = 0;
			return;
		}

		pair[0] = 0;
		pair[1] = (uint32_t)(uintptr_t)doorNode;
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Helper_632000(thread, pair);
		if (thread->HasCallStackRef())
			return;
		node->_86B4B0(9);
		if (pair[0] != 0)
		{
			parameters[0x28 / sizeof(uint32_t)] = pair[0];
			*out = 1;
			return;
		}
		parameters[0x28 / sizeof(uint32_t)] = 0;
		*out = 0;
	}

	//  Purpose: park thread handler @0x7E2C70 (field_60; thread
	//  handler for methods 0x13B/0x13C/0x1A0/0x1D7/0x1E7/0x1FB):
	//  AdjustStackSize(1) on state 0, states 1/2 gate pop(2) with a
	//  one-slot decrement on the pop paths, park epilogue (state 1,
	//  Sleeping set / SleepRealTime clear, GetSceneTime, deadline
	//  -1); default decrements and pops.
	static void Handler_7E2C70(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x7E2D50, objdump):
	//  the native body is a bare tail-jump to
	//  DecreaseStateMessageCount (@0x48CD50); no other work.
	static void State_7E2D50(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7E2D60, objdump):
	//  runs Helper_7E2930 (door resolution, full port above) under
	//  this node; a nonzero helper result bails straight to the
	//  DecreaseStateMessageCount tail. Otherwise journals
	//  _86B4B0(9) and zeroes params+0x28, then when the Cache
	//  params+0x254 node's params+0x90 word is nonzero, or this
	//  node is not disabled (IsDisabled @0x88C8D0), zeroes thread
	//  local slot 0; journals _86B4B0(0xB) and zeroes params+0x30.
	//  Null guards on the cache chain are port-side.
	static void State_7E2D60(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		int resolved = 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_7E2930(thread, &resolved);
		if (resolved != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(9);
		parameters[0x28 / sizeof(uint32_t)] = 0;

		Node* cache254 = ParamNode(CacheScriptNode, 0x254);
		const uint32_t gate90 = cache254 && cache254->m_Parameters
			? cache254->m_Parameters[0x90 / sizeof(uint32_t)] : 0;
		if (gate90 != 0)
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

		node->_86B4B0(0xB);
		parameters[0x30 / sizeof(uint32_t)] = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7E2E20, objdump):
	//  drops tagged-for-unload nodes from params+0x28/+0x24 through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(9/8) on this node after each step and storing
	//  pair[0] back; a zeroed params+0x28 also zeroes params+0x30
	//  (journal _86B4B0(0xB)); a thread+0x3C gate after the first
	//  step bails to the tail DecreaseStateMessageCount
	//  (@0x48CD50).
	static void State_7E2E20(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		auto clearStep = [&](int byteOffset, int journalAfter) -> uint32_t
		{
			uint32_t pair[2] = {0, parameters[byteOffset / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(journalAfter);
			parameters[byteOffset / sizeof(uint32_t)] = pair[0];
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
			parameters[0x30 / sizeof(uint32_t)] = 0;
		}

		clearStep(0x24, 8);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E2EC0, objdump):
	//  when params+0x30 is still zero, runs Helper_7E2930 (door
	//  resolution, full port above), journals _86B4B0(0xB) and stores
	//  the helper result into params+0x30; thread+0x3C and
	//  zero-result gates bail to the tail. Otherwise, when
	//  params+0x2C is nonzero it journals _86B4B0(7) and zeroes the
	//  params+0x20 float before installing the Handler_7E2C70 ->
	//  Local_7E2A80 transition (@0x48CE10, field_4=0) with global
	//  script GlobalScriptsArray[219] (native [0xA3BB10]); when
	//  params+0x2C is zero the install requires params+0x18 != 0.
	//  Ends with DecreaseStateMessageCount.
	static void State_7E2EC0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		if (parameters[0x30 / sizeof(uint32_t)] == 0)
		{
			int resolved = 0;
			Helper_7E2930(thread, &resolved);
			node->_86B4B0(0xB);
			parameters[0x30 / sizeof(uint32_t)] = (uint32_t)resolved;
			if (thread->HasCallStackRef() || resolved == 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		if (parameters[0x2C / sizeof(uint32_t)] != 0)
		{
			node->_86B4B0(7);
			parameters[0x20 / sizeof(uint32_t)] = 0;
		}
		else if (parameters[0x18 / sizeof(uint32_t)] == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		thread->StoreMethodInformation(&Handler_7E2C70, 0, &Local_7E2A80,
		                               node, (Scriptbaked*)GlobalScriptsArray[219]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E2F50, objdump):
	//  when args[0] == 0x13 and this node is not disabled
	//  (IsDisabled @0x88C8D0), wakes the thread (Sleeping cleared,
	//  frame-wait deadline -1, thread+0x30/0x34 words); ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7E2F50(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && args && *(const int*)args == 0x13)
		{
			bool disabled = false;
			node->IsDisabled(&disabled);
			if (!disabled && thread)
				thread->ClearSleepingAndFrameWait();
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: door-fire chunk shared by Local_7E2600's modes:
	//  polls properties 0x5BF then 0x7FD (@0x86A6A0) on this node's
	//  parent node ([node+0x40] in the native) and fires global
	//  script 0x19F (@0x86A340) on the params+0x28 node with args
	//  {poll5BF, poll7FD}. Null guards are port-side.
	static void FireDoor_7E2600(Node* node, uint32_t* parameters)
	{
		const uint32_t poll5BF = PollWord_86A6A0(node->m_Parent, 0x5BF);
		const uint32_t poll7FD = PollWord_86A6A0(node->m_Parent, 0x7FD);
		uint32_t args[2] = {poll5BF, poll7FD};
		Node* target = (Node*)(uintptr_t)parameters[0x28 / sizeof(uint32_t)];
		if (target)
			target->TriggerGlobalScript(0x19F, args);
	}

	//  Purpose: door-animation local @0x7E2600 (null local;
	//  transition target installed by Local_7E2A80): state 0
	//  dispatches on params+0x04 (door mode): 0x2E polls property
	//  0x90F on the params+0x28 node and pops unless it reads 1,
	//  then fires (FireDoor chunk); 0x2F pops unless that poll
	//  reads 0, then fires; 0x30 fires unconditionally; 0x31 polls
	//  0x90F and fires only when it reads 1 (else the state-5 sleep
	//  epilogue), after which the mode-0x31 path gates pop(4) into
	//  that epilogue. Fired paths gate pop(1)/pop(2)/pop(3) with
	//  the native inverted pop test (only a yield result 1
	//  returns; -1, 0 and no-ref all pop). States 1/2/3 enter at
	//  those gates, state 4 at pop(4) (standard gate), states 5/6
	//  gate pop(6) then re-poll 0x90F (nonzero pops) and fire into
	//  gate pop(7) (standard) and the pop exit; state 7 gates
	//  pop(7). The epilogue parks at state 5 with
	//  SetSleepTime(params+0x14 float, false) (@0x48F2E0).
	static void Local_7E2600(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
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
		auto doGateInverted = [&](int gateState) -> bool
		{
			if (!thread->HasCallStackRef())
			{
				thread->PopFromCallstack();
				return true;
			}
			const int result = thread->PopFromStackAndSetCurrent(gateState);
			if (result == 1)
				return true;
			thread->PopFromCallstack();
			return true;
		};
		auto sleepEpilogue = [&]()
		{
			thread->GetCurrentStackElement()->m_Current = 5;
			thread->SetSleepTime(
				*(const float*)&parameters[0x14 / sizeof(uint32_t)], false);
		};
		Node* modeNode = (Node*)(uintptr_t)parameters[0x28 / sizeof(uint32_t)];

		switch (state)
		{
		case 0:
		{
			const int mode = (int)parameters[0x04 / sizeof(uint32_t)];
			if (mode == 0x31)
			{
				if (PollWord_86A6A0(modeNode, 0x90F) == 1)
				{
					FireDoor_7E2600(node, parameters);
					if (doGate(4))
						return;
				}
				sleepEpilogue();
				return;
			}
			if (mode == 0x2E)
			{
				if (PollWord_86A6A0(modeNode, 0x90F) != 1)
				{
					thread->PopFromCallstack();
					return;
				}
				FireDoor_7E2600(node, parameters);
				doGateInverted(1);
				return;
			}
			if (mode == 0x2F)
			{
				if (PollWord_86A6A0(modeNode, 0x90F) != 0)
				{
					thread->PopFromCallstack();
					return;
				}
				FireDoor_7E2600(node, parameters);
				doGateInverted(2);
				return;
			}
			if (mode == 0x30)
			{
				FireDoor_7E2600(node, parameters);
				doGateInverted(3);
				return;
			}
			thread->PopFromCallstack();
			return;
		}

		case 1:
			doGateInverted(1);
			return;

		case 2:
			doGateInverted(2);
			return;

		case 3:
			doGateInverted(3);
			return;

		case 4:
			if (doGate(4))
				return;
			sleepEpilogue();
			return;

		case 5:
		case 6:
			if (doGate(6))
				return;
			if (PollWord_86A6A0(modeNode, 0x90F) != 0)
			{
				thread->PopFromCallstack();
				return;
			}
			FireDoor_7E2600(node, parameters);
			if (doGate(7))
				return;
			thread->PopFromCallstack();
			return;

		case 7:
			if (doGate(7))
				return;
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: door-activation local @0x7E2A80 (null local;
	//  transition target installed by State_7E2EC0 and State_7E2CF0):
	//  state 0 journals _86B4B0(5) on this node, zeroes
	//  params+0x18, runs the pair helper under
	//  CommonTriggerScriptNode (VmPair_631F90 full port; pair
	//  output unused here) and gates pop(1); while params+0x20
	//  (float) > 0 it sends -6 {node, 0x13, params+0x20}
	//  (@0x869E60) to the Cache254 params+0x50 node and gates
	//  pop(2), then parks at state 3 with SetSleepTime(-1.0f,
	//  false) (@0x48F2E0). States 3/4 gate pop(4) into the pair
	//  helper @0x631E90 (VmPair_631E90 full port) under
	//  CommonTriggerScriptNode, gate pop(5), park at state 6 and
	//  PushToCallStack (@0x48E700) Local_7E2600 with this node and
	//  dummy GlobalScriptsArray[219] (native [0xA3BB10]). State 5
	//  enters at the pop(5) gate. States 6/7 gate pop(7); a
	//  nonzero property 0x5BF poll (@0x86A6A0) on this node's
	//  parent journals _86B4B0(0xA) and zeroes params+0x2C before
	//  popping; other states pop.
	static void Local_7E2A80(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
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
			const float value = *(const float*)&parameters[0x20 / sizeof(uint32_t)];
			uint32_t args[3] = {(uint32_t)(uintptr_t)node, 0x13,
			                    *(const uint32_t*)&value};
			SendScript(target, -6, args);
		};

		switch (state)
		{
		case 0:
		{
			node->_86B4B0(5);
			parameters[0x18 / sizeof(uint32_t)] = 0;
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			VmPair_631F90(thread, pair);
			if (doGate(1))
				return;
			if (*(const float*)&parameters[0x20 / sizeof(uint32_t)] > 0.0f)
			{
				sendMinus6();
				if (doGate(2))
					return;
			}
			thread->GetCurrentStackElement()->m_Current = 3;
			thread->SetSleepTime(-1.0f, false);
			return;
		}

		case 1:
			if (doGate(1))
				return;
			if (*(const float*)&parameters[0x20 / sizeof(uint32_t)] > 0.0f)
			{
				sendMinus6();
				if (doGate(2))
					return;
			}
			thread->GetCurrentStackElement()->m_Current = 3;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 2:
			if (doGate(2))
				return;
			thread->GetCurrentStackElement()->m_Current = 3;
			thread->SetSleepTime(-1.0f, false);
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
			thread->PushToCallStack(&Local_7E2600, 0, node,
			                        (void*)GlobalScriptsArray[219]);
			return;
		}

		case 5:
			if (doGate(5))
				return;
			thread->GetCurrentStackElement()->m_Current = 6;
			thread->PushToCallStack(&Local_7E2600, 0, node,
			                        (void*)GlobalScriptsArray[219]);
			return;

		case 6:
		case 7:
			if (doGate(7))
				return;
			if (PollWord_86A6A0(node->m_Parent, 0x5BF) != 0)
			{
				node->_86B4B0(0xA);
				parameters[0x2C / sizeof(uint32_t)] = 0;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: paired state for method 0x1FB (@0x7E2CF0, objdump):
	//  when params+0x2C == 0: a nonzero params+0x30 installs the
	//  Handler_7E2C70 -> Local_7E2A80 transition (@0x48CE10,
	//  field_4=0) on this node with global script
	//  GlobalScriptsArray[219] (native [0xA3BB10]); a zero
	//  params+0x30 journals _86B4B0(5) and sets params+0x18 = 1.
	//  Ends with DecreaseStateMessageCount.
	static void State_7E2CF0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x2C / sizeof(uint32_t)] == 0)
			{
				if (parameters[0x30 / sizeof(uint32_t)] != 0)
				{
					thread->StoreMethodInformation(&Handler_7E2C70, 0, &Local_7E2A80,
					                               node, (Scriptbaked*)GlobalScriptsArray[219]);
				}
				else
				{
					node->_86B4B0(5);
					parameters[0x18 / sizeof(uint32_t)] = 1;
				}
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Door", "Node", false, true);

		//  *(inst+0x60) = @0x7E2C70 (objdump @0x7E2FDB).
		inst->SetField60(&Handler_7E2C70);

		//  Member registrations in Create @0x7E2F90 (objdump,
		//  verified against the binary; 13 members).
		inst->AddMember(0x5b7, (char*)"46", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"2", 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0x90e, nullptr, 0);
		inst->AddMember(0x88c, (char*)"false", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x83a, nullptr, 0);

		//  Method registrations in Create @0x7E2F90 (objdump):
		//  0x13B (thread @7E2C70, state @7E2D60), 0x13C
		//  (@7E2C70/@7E2E20), 0x1A0 (@7E2C70/@7E2F50), 0x1D7
		//  (@7E2C70/@7E2EC0), 0x1E7 (@7E2C70/@7E2D50), 0x1FB
		//  (@7E2C70/@7E2CF0). All 6 method registrations are
		//  ported here.
		inst->AddMethod(0x13b, &Handler_7E2C70, &State_7E2D60);
		inst->AddMethod(0x13c, &Handler_7E2C70, &State_7E2E20);
		inst->AddMethod(0x1a0, &Handler_7E2C70, &State_7E2F50);
		inst->AddMethod(0x1d7, &Handler_7E2C70, &State_7E2EC0);
		inst->AddMethod(0x1e7, &Handler_7E2C70, &State_7E2D50);
		inst->AddMethod(0x1fb, &Handler_7E2C70, &State_7E2CF0);

		//  Local registrations in Create @0x7E2F90 (objdump):
		//  (@7E2C70, tINTEGER), (@7E2A80, null), (@7E2600, null).
		inst->AddLocal(&Handler_7E2C70, tINTEGER);
		inst->AddLocal(&Local_7E2A80, nullptr);
		inst->AddLocal(&Local_7E2600, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Door::Create();
