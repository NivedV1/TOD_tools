class Trigger_Activate_Enable_Disable : public Scriptbaked
{
public:
	//  Purpose: node word at a byte offset in a node's parameter
	//  block as a Node* (params walks). Null guards are port-side
	//  (native dereferences unchecked; Trigger_Activate_Combo
	//  ParamNode precedent).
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
	//  (@0x87A4A1) calls AreEqual(params[1], params[2]) and the
	//  empty-string constant is @0x9B3356; the repo StringType has no
	//  PerformOperation override, so this is modelled directly
	//  (Trigger_Activate_Prop StringIsEmpty_631940 precedent). A null
	//  word counts as empty (port-side guard; native dereferences it).
	static bool StringIsEmpty_631940(const uint32_t word)
	{
		const char* text = (const char*)(uintptr_t)word;
		return !text || text[0] == '\0';
	}

	//  Purpose: run one operation of GlobalScriptsArray[65]
	//  (list(entity), @0xA3B8A8) through the DataType virtual so the
	//  port's ListType implementation owns the params layout
	//  (Trigger_Activate_Prop ListOp_Entity precedent).
	static void ListOp_Entity(const int operationId, uint32_t* params)
	{
		if (GlobalScriptsArray[65])
			((DataType*)GlobalScriptsArray[65])->PerformOperation(operationId, params);
	}

	//  Purpose: disable-flag helper @0x62E140: with CurrentScriptNode
	//  as the context node, bails when the target word equals the
	//  context node's params+0x84, when params+0x88 is nonzero, or
	//  when the target is null; otherwise sets the target's Disable
	//  flag bit ((flags & 0xFFE) | 1). Called by Helper_7E39B0 under
	//  CommonScriptNode with the params+0x28 node in the target slot
	//  (Trigger_Activate_Prop Helper_62E140 precedent).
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

	//  Purpose: disable-clear helper @0x62E110: bails when the context
	//  node's params+0x88 is nonzero or the target word is null;
	//  otherwise clears the target's Disable flag bit
	//  (flags & 0xFFE). Same shape as Helper_62E140 without the
	//  params+0x84 comparison and without setting bit 0
	//  (Trigger_Activate_Prop Helper_62E110 precedent).
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xffe));
	}

	//  Purpose: native @0x62E180 pair-flag helper (per-file copy of
	//  the HUD_combo_meter helper): when pair[0] is non-null,
	//  SetFlags((flags & 0xFFF) | pair[1]). Used by Helper_7E39B0
	//  mode 0x6E with pair {params+0x28 node, CommonScriptNode
	//  params+0xAC}.
	static void Helper_62E180(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: native @0x62E1B0 pair-flag helper (per-file copy):
	//  when pair[0] is non-null, SetFlags((flags & ~pair[1]) & 0xFFF).
	//  Used by Helper_7E39B0 mode 0x6D with pair {params+0x28 node,
	//  CommonScriptNode params+0xAC}.
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & ~pair[1]) & 0xFFF));
	}

	//  Purpose: enable/disable-target pair resolve @0x631940 (cdecl
	//  (thread, pair); pair[1] = node; called by Helper_7E3830 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA (the old dump's SecuROM slot jump is gone), so this is
	//  a full port:
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5, re-polled before every
	//     comparison as native: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the
	//     name resolve below; any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string; an
	//     EMPTY name also needs 0x5B7 == 0xB (@0x631A84 `je find`
	//     on the op-1 AreEqual result), otherwise pair[0] = 0.
	//     Then finds that name below the base node (the parent for
	//     case 5, the CurrentScriptNode's scene for case 3), stores
	//     the result into 0x5B4 and gates on a saved callstack ref.
	//     0x5B4 nonzero, or 0x5B7 in {0xB, 0xE}, continues to the
	//     tail; otherwise pair[0] = 0;
	//   - tail: when the node has "ActionList" (@0x9C04D4), clears
	//     the 0x5B8 list (ListType op 3), walks the children that
	//     have the Cache params+0xD4 property and pushes those whose
	//     property word (index ebx) is 0 or 2 into the 0x5B8 list
	//     (ListType op 9); then, when the parent has "Reactivate"
	//     (@0x9C04C8), copies the parent's 0x5B9 word into the node's
	//     0x5B9.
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
	//  directly (Cutscene Helper_632060 precedent). Null guards
	//  are port-side (native dereferences unchecked).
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

	//  Purpose: enable/disable pair helper @0x631F90 (cdecl
	//  (thread, pair); pair[0] = node; called by Helper_7E3F90 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA: sets 0x5BE = 1 on the node, then, when its 0x5B5 word
	//  is 1, copies the parent's 0x5BF word into 0x5B4. pair is not
	//  written. Null guards are port-side (native dereferences the
	//  parent unchecked; a missing parent leaves the copied value 0).
	//  Trigger_Activate_Prop VmPair_631F90 precedent, re-verified
	//  @0x631F90.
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
	//  pair); pair[0] = node; called by VmCall_7E3C60 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA. When the node's 0x5BA word is nonzero it sends script
	//  -5 with that word (@0x869E60) to the Cache params+0x254 node's
	//  params+0x3C node (gating on a callstack ref). Then, when the
	//  node has "APBonus" (@0x9C04E0, @0x86A0E0) and its 0x5BC word
	//  is positive, it fires TriggerGlobalScript 0x127 with that word
	//  (@0x86A340) on the Cache params+0x268 node's params+0x20 node.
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

	//  Purpose: child sweep helper @0x7E3950 (cdecl (thread, pair);
	//  pair[0] = node; recursive; called by Helper_7E39B0 modes 5/7):
	//  for each child of pair[0] (first child +0x44, next sibling
	//  +0x34) it fires TriggerGlobalScript 0x1F4 with null args
	//  (@0x86A340), bails on a saved callstack ref, restores the
	//  caller's CurrentScriptNode and recurses with pair {child, 0},
	//  bails again on a saved ref, then moves to the next sibling.
	//  Null guards are port-side.
	static void Helper_7E3950(ScriptThread* thread, uint32_t* pair)
	{
		if (!thread || !pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[0];
		if (!node)
			return;
		Node* savedCurrent = ScriptThread::CurrentScriptNode;
		for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
		{
			child->TriggerGlobalScript(0x1F4, nullptr);
			if (thread->HasCallStackRef())
				return;
			uint32_t childPair[2] = {(uint32_t)(uintptr_t)child, 0};
			ScriptThread::CurrentScriptNode = savedCurrent;
			Helper_7E3950(thread, childPair);
			if (thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: script-event dispatch @0x7E39B0 (cdecl (thread, 0);
	//  called first by VmCall_7E3C60). Reads CurrentScriptNode's
	//  params+0x28 node (target) and dispatches on params+0x04:
	//    5: when target's Disable flag is set, clears it
	//       (Helper_62E110) under CommonScriptNode, fires
	//       TriggerGlobalScript 0x1F4 on target, sweeps target's
	//       children (Helper_7E3950) after restoring the saved
	//       CurrentScriptNode, and moves params+0x2C's world
	//       position onto target (SetWorldPos);
	//    6: when target is not disabled, sets the flag
	//       (Helper_62E140) under CommonScriptNode and fires 0x1F5;
	//    7: the union of 5 and 6 selected by the Disable flag;
	//    0x46/0x47: sends -8/-9 with null args (@0x869E60) to Cache
	//       params+0x290;
	//    0x6D/0x6E: Helper_62E1B0/Helper_62E180 under CommonScriptNode
	//       with pair {target, CommonScriptNode params+0xAC};
	//  each TriggerGlobal/helper step is followed by a saved
	//  callstack-ref bail. Null guards are port-side.
	static void Helper_7E39B0(ScriptThread* thread, int)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;

		Node* target = (Node*)(uintptr_t)parameters[0x28 / sizeof(uint32_t)];
		if (!target)
			return;

		//  Flag-helper pair: {target, CommonScriptNode params+0xAC}.
		auto flagPair = [&](uint32_t* pair)
		{
			pair[0] = (uint32_t)(uintptr_t)target;
			pair[1] = 0;
			Node* common = CommonScriptNode;
			if (common && common->m_Parameters)
				pair[1] = common->m_Parameters[0xAC / sizeof(uint32_t)];
		};

		//  Enable path shared by modes 5 and 7 (target disabled).
		auto enableTarget = [&]()
		{
			int targetSlot = (int)(uintptr_t)target;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &targetSlot);
			if (thread->HasCallStackRef())
				return;
			target->TriggerGlobalScript(0x1F4, nullptr);
			if (thread->HasCallStackRef())
				return;
			uint32_t pair[2] = {(uint32_t)(uintptr_t)target, 0};
			ScriptThread::CurrentScriptNode = node;
			Helper_7E3950(thread, pair);
			if (thread->HasCallStackRef())
				return;
			Node* posSource = (Node*)(uintptr_t)parameters[0x2C / sizeof(uint32_t)];
			if (!posSource)
				return;
			Vector4f pos;
			posSource->GetWorldPos(pos);
			int posArgs[3] = {
				*(const int*)&pos.x, *(const int*)&pos.y, *(const int*)&pos.z};
			target->SetWorldPos(posArgs);
		};

		//  Disable path shared by modes 6 and 7 (target enabled).
		auto disableTarget = [&]()
		{
			int targetSlot = (int)(uintptr_t)target;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &targetSlot);
			if (thread->HasCallStackRef())
				return;
			target->TriggerGlobalScript(0x1F5, nullptr);
		};

		uint32_t pair[2] = {0, 0};
		switch (parameters[4 / sizeof(uint32_t)])
		{
		case 5:
			if (target->m_Flags.Disable)
				enableTarget();
			return;
		case 6:
			if (!target->m_Flags.Disable)
				disableTarget();
			return;
		case 7:
			if (target->m_Flags.Disable)
				enableTarget();
			else
				disableTarget();
			return;
		case 0x46:
			SendScript(ParamNode(CacheScriptNode, 0x290), -8, nullptr);
			return;
		case 0x47:
			SendScript(ParamNode(CacheScriptNode, 0x290), -9, nullptr);
			return;
		case 0x6D:
			flagPair(pair);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair);
			return;
		case 0x6E:
			flagPair(pair);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(thread, pair);
			return;
		default:
			return;
		}
	}

	//  Purpose: VM wake call @0x7E3C60 (cdecl (thread, 0); called by
	//  Helper_7E3F90 and State_7E3F40 after restoring this node as
	//  CurrentScriptNode). GOG has the real body in place at the VA:
	//  runs the script-event dispatch Helper_7E39B0 on this node,
	//  bails on a saved callstack ref, probes this node through
	//  VmPair_631E90 under CommonTriggerScriptNode (pair[0] = node),
	//  bails again on a saved ref, then polls the parent's 0x5B9
	//  word (@0x86A6A0): nonzero journals _86B4B0(0xD) and clears
	//  params+0x38. Null guards are port-side.
	static void VmCall_7E3C60(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;

		Helper_7E39B0(thread, 0);
		if (thread->HasCallStackRef())
			return;

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631E90(thread, pair);
		if (thread->HasCallStackRef())
			return;

		if (PollWord_86A6A0(node->m_Parent, 0x5B9) == 0)
			return;
		node->_86B4B0(0xD);
		parameters[0x38 / sizeof(uint32_t)] = 0;
	}

	//  Purpose: enable/disable-target resolve helper @0x7E3830
	//  (cdecl (thread, &out); called by State_7E3D70/State_7E40A0):
	//  when params+0x04 is mode 0x46/0x47, journals _86B4B0(2) and
	//  sets params+0x0C = 1. Probes this node under
	//  CommonTriggerScriptNode through VmPair_631940 (above,
	//  pair preset {0, node}); a zero pair[0] writes *out = 0. The
	//  plaintext pair helper Helper_632060 then runs under
	//  CommonTriggerScriptNode; a zero pair[0] also writes *out=0.
	//  Otherwise journals _86B4B0(4) and tests the params+0x14
	//  name against "" (tSTRING op2 {out, "", name} at
	//  [0x9B3356], modelled directly as Tracking_Ctrl precedent):
	//  empty writes *out = 1. A non-empty name journals
	//  _86B4B0(4) again, resolves it from the scene (GetScene
	//  @0x88C570 + FindNode_Impl @0x88EB60), journals _86B4B0(0xA)
	//  into params+0x2C, bails leaving *out untouched on a saved
	//  callstack ref (callers zero-initialise it), else writes
	//  *out = 1. VmPair_631940 above is now a full port, so the
	//  whole path below is live. Null guards are port-side.
	static void Helper_7E3830(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* parameters = node->m_Parameters;

		const uint32_t mode = parameters[0x04 / sizeof(uint32_t)];
		if (mode == 0x46 || mode == 0x47)
		{
			node->_86B4B0(2);
			parameters[0x0C / sizeof(uint32_t)] = 1;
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
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}

		node->_86B4B0(4);
		const char* name =
			(const char*)(uintptr_t)parameters[0x14 / sizeof(uint32_t)];
		if (!name || name[0] == '\0')
		{
			*out = 1;
			return;
		}

		if (Entity* scene = node->GetScene())
		{
			node->_86B4B0(4);
			int findArgs[2] = {
				0, (int)parameters[0x14 / sizeof(uint32_t)]};
			((Node*)scene)->FindNode_Impl(findArgs);
			node->_86B4B0(0xA);
			parameters[0x2C / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		}
		else
		{
			node->_86B4B0(4);
			node->_86B4B0(0xA);
			parameters[0x2C / sizeof(uint32_t)] = 0;
		}

		if (thread->HasCallStackRef())
			return;
		*out = 1;
	}

	//  Purpose: trigger-fire helper @0x7E3F90 (cdecl (thread, 0);
	//  called by State_7E4050/State_7E40A0 under this node): bails
	//  when this node IsDisabled (@0x88C8D0). Otherwise journals
	//  _86B4B0(5), zeroes params+0x18, probes it through
	//  VmPair_631F90 (above, pair[0] = this node) under
	//  CommonTriggerScriptNode, and bails on a saved callstack ref.
	//  When params+0x20 float is positive, sends -6 with buffer
	//  {node, 0x13, params+0x20 float} (@0x869E60) to the Cache
	//  params+0x254 node's params+0x50 node and leaves
	//  CurrentScriptNode at CommonTrigger (native); otherwise
	//  restores this node and runs the VmCall_7E3C60 wake call.
	//  Plain ret on every path (no DecreaseStateMessageCount here;
	//  callers own the tail). Null guards are port-side (native
	//  dereferences unchecked).
	static void Helper_7E3F90(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* parameters = node->m_Parameters;

		bool disabled = false;
		node->IsDisabled(&disabled);
		if (disabled)
			return;

		node->_86B4B0(5);
		parameters[0x18 / sizeof(uint32_t)] = 0;

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631F90(thread, pair);
		if (thread->HasCallStackRef())
			return;

		const float value20 =
			*(const float*)&parameters[0x20 / sizeof(uint32_t)];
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
			VmCall_7E3C60(thread, 0);
		}
	}

	//  Purpose: park thread handler @0x7E3CE0 (field_60; thread
	//  handler for all six methods): AdjustStackSize(1) on state
	//  0, states 1/2 gate pop(2) with a one-slot decrement on the
	//  pop paths, then the park epilogue (state 1, Sleeping set /
	//  SleepRealTime clear, GetSceneTime, deadline -1); default
	//  decrements and pops (objdump shape identical to Combo
	//  Handler_7DF670).
	static void Handler_7E3CE0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x7E3D60,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7E3D60(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7E3D70,
	//  objdump): resolves this node's target through
	//  Helper_7E3830; a nonzero result ends the state. Otherwise
	//  journals _86B4B0(9) clearing params+0x28, then zeroes local
	//  slot 0 unless the Cache params+0x254 node's params+0x90
	//  word is zero AND this node IsDisabled (@0x88C8D0) reports
	//  true (the native store-0 paths), and journals _86B4B0(0xE)
	//  clearing params+0x3C. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7E3D70(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		int resolved = 0;
		Helper_7E3830(thread, &resolved);
		if (resolved != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(9);
		parameters[0x28 / sizeof(uint32_t)] = 0;

		Node* cache254 = ParamNode(CacheScriptNode, 0x254);
		const uint32_t gate90 = (cache254 && cache254->m_Parameters)
			? cache254->m_Parameters[0x90 / sizeof(uint32_t)]
			: 0;
		bool zeroSlot = true;
		if (gate90 == 0)
		{
			bool disabled = false;
			node->IsDisabled(&disabled);
			zeroSlot = !disabled;
		}
		if (zeroSlot)
			thread->CurrentLocalSlot(0) = 0;

		node->_86B4B0(0xE);
		parameters[0x3C / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7E3E30,
	//  objdump): runs params+0x28/+0x30/+0x34/+0x2C nodes through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(9/0xB/0xC/0xA) on this node before each store-back
	//  and bailing to the DecreaseStateMessageCount tail on a
	//  saved callstack ref after the first three stores; a zero
	//  first result also journals _86B4B0(0xE) and clears
	//  params+0x3C. Null guards are port-side.
	static void State_7E3E30(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		auto clearPair = [&](int byteOffset) -> uint32_t
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair[2] = {0, parameters[byteOffset / sizeof(uint32_t)]};
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			return pair[0];
		};

		uint32_t result = clearPair(0x28);
		node->_86B4B0(9);
		parameters[0x28 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0xE);
			parameters[0x3C / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x30);
		node->_86B4B0(0xB);
		parameters[0x30 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x34);
		node->_86B4B0(0xC);
		parameters[0x34 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x2C);
		node->_86B4B0(0xA);
		parameters[0x2C / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E3F40,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node; when
	//  args[0] == 0x13 and not disabled, restores this node as
	//  CurrentScriptNode and runs the VmCall_7E3C60 wake call.
	//  Ends with DecreaseStateMessageCount. Null guards are
	//  port-side (native dereferences unchecked).
	static void State_7E3F40(ScriptThread* thread, void* args)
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
			VmCall_7E3C60(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7E4050,
	//  objdump): a set params+0x38 ends the state. Otherwise a
	//  set params+0x3C runs the fire helper Helper_7E3F90; a zero
	//  params+0x3C journals _86B4B0(5) and sets params+0x18 = 1.
	//  Ends with DecreaseStateMessageCount. Null guards are
	//  port-side.
	static void State_7E4050(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x38 / sizeof(uint32_t)] == 0)
			{
				if (parameters[0x3C / sizeof(uint32_t)] != 0)
				{
					Helper_7E3F90(thread, 0);
				}
				else
				{
					node->_86B4B0(5);
					parameters[0x18 / sizeof(uint32_t)] = 1;
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E40A0,
	//  objdump): when params+0x3C is still zero, resolves this
	//  node's target through Helper_7E3830, journals _86B4B0(0xE)
	//  and stores the result into params+0x3C; a saved callstack
	//  ref or a zero result bails to the tail. Otherwise a set
	//  params+0x38 journals _86B4B0(7) and zeroes the params+0x20
	//  float before running the fire helper Helper_7E3F90 under
	//  this node; a zero params+0x38 requires params+0x18 != 0 to
	//  run it. Ends with DecreaseStateMessageCount. Null guards
	//  are port-side.
	static void State_7E40A0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x3C / sizeof(uint32_t)] != 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			int resolved = 0;
			Helper_7E3830(thread, &resolved);
			node->_86B4B0(0xE);
			parameters[0x3C / sizeof(uint32_t)] = (uint32_t)resolved;
			if (thread->HasCallStackRef() || resolved == 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			if (parameters[0x38 / sizeof(uint32_t)] != 0)
			{
				node->_86B4B0(7);
				parameters[0x20 / sizeof(uint32_t)] = 0;
			}
			else if (parameters[0x18 / sizeof(uint32_t)] == 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			ScriptThread::CurrentScriptNode = node;
			Helper_7E3F90(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Enable_Disable", "Node", false, false);

		//  *(inst+0x60) = @0x7E3CE0 (objdump @0x7E416B).
		inst->SetField60(&Handler_7E3CE0);

		//  Member registrations in Create @0x7E4120 (objdump,
		//  verified against the binary; 15 members).
		inst->AddMember(0x5b7, (char*)"6", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"3", 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0x8d5, nullptr, 0);
		inst->AddMember(0x88c, (char*)"false", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x8b6, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);

		//  Method registrations in Create @0x7E4120 (objdump):
		//  0x13B (@7E3CE0/@7E3D70), 0x13C (@7E3CE0/@7E3E30),
		//  0x1A0 (@7E3CE0/@7E3F40), 0x1D7 (@7E3CE0/@7E40A0),
		//  0x1E7 (@7E3CE0/@7E3D60), 0x1FB (@7E3CE0/@7E4050).
		//  All 6 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_7E3CE0, &State_7E3D70);
		inst->AddMethod(0x13c, &Handler_7E3CE0, &State_7E3E30);
		inst->AddMethod(0x1a0, &Handler_7E3CE0, &State_7E3F40);
		inst->AddMethod(0x1d7, &Handler_7E3CE0, &State_7E40A0);
		inst->AddMethod(0x1e7, &Handler_7E3CE0, &State_7E3D60);
		inst->AddMethod(0x1fb, &Handler_7E3CE0, &State_7E4050);

		//  Local registration in Create (objdump @0x7E42ED):
		//  (@7E3CE0, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7E3CE0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Enable_Disable::Create();
