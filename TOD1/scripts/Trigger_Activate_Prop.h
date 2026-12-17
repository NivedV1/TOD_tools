class Trigger_Activate_Prop : public Scriptbaked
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
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (native passes a reused stack slot; missing
	//  properties leave zero here, Gate_AICtrl PollWord_869E80
	//  precedent). Null guards are port-side.
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: model the native tSTRING PerformOperation(1)
	//  used by @0x631940: true when the string word is empty.
	//  The native compares against the empty-string constant
	//  @0x9B3356; op 1 in StringType::PerformOperation @0x87A380
	//  (block @0x87A4A1) just calls AreEqual(params[1], params[2]),
	//  and StringType has no PerformOperation override in the repo
	//  (Trigger_Activate_Cutscene Helper_632060 precedent). A null
	//  word counts as empty (port-side guard; native dereferences
	//  it).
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

	//  Purpose: prop-target pair resolve @0x631940 (cdecl (thread,
	//  pair); pair[1] = node; called by Helper_7EC610 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA (the old dump's SecuROM slot jump is gone), so this
	//  is a full port:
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
	//     whose property word (index ebx) is 0 or 2 into the 0x5B8
	//     list (ListType op 9); then, when the parent has
	//     "Reactivate" (@0x9C04C8), copies the parent's 0x5B9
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
	//  gates on length (> 10, the tSTRING op8/op7 result slot),
	//  the first 11 chars (tSTRING op10 substr) are compared
	//  against "actionsound" (@0x9C04E8, tSTRING op1), and an
	//  equal prefix fires CallPropertySetter(0x5BA, &firstChild)
	//  on the node (@0x86A6C0). The repo StringType has no
	//  PerformOperation override, so the ops are modelled
	//  directly (Trigger_Activate_Cutscene Helper_632060
	//  precedent). Null guards are port-side (native
	//  dereferences unchecked).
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

	//  Purpose: disable-flag helper @0x62E140 (shared with
	//  Lever_Root Helper_62E140): with CurrentScriptNode as the
	//  context node, bails when the target word equals the
	//  context node's params+0x84, when params+0x88 is nonzero,
	//  or when the target is null; otherwise sets the target's
	//  Disable flag bit ((flags & 0xFFE) | 1). Called by
	//  Helper_7EC610 under CommonScriptNode with the resolved
	//  Prop_Placeholder node in the target slot.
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

	//  Purpose: disable-clear helper @0x62E110 (called by
	//  VmCall_7EC7B0 after it sets CurrentScriptNode =
	//  CommonScriptNode): bails when the context node's params+0x88
	//  is nonzero or the target word is null; otherwise clears the
	//  target's Disable flag bit (flags & 0xFFE). Same shape as
	//  Helper_62E140 without the params+0x84 comparison and without
	//  setting bit 0 (AA_chain_gun Helper_62E110 precedent).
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

	//  Purpose: prop pair helper @0x631F90 (cdecl (thread, pair);
	//  pair[0] = node; called by Handler_7EC880 state 0 under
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

	//  Purpose: prop-activate pair helper @0x631E90 (cdecl
	//  (thread, pair); pair[0] = node; called by Handler_7EC880
	//  state 11 under CommonTriggerScriptNode). GOG has the real
	//  body in place at the VA. When the node's 0x5BA word is
	//  nonzero it sends script -5 with that word to the Cache
	//  params+0x254 node's params+0x3C node (gating on a callstack
	//  ref). Then, when the node has "APBonus" (@0x9C04E0) and its
	//  0x5BC word is positive, it fires TriggerGlobalScript 0x127
	//  with that word on the Cache params+0x268 node's params+0x20
	//  node. pair is not written. Null guards are port-side.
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

	//  Purpose: prop-restore call @0x7EC7B0 (cdecl (thread, unused
	//  int); called by Handler_7EC880 state 0 fallthrough and
	//  states 3/4 with CurrentScriptNode = this node). GOG has the
	//  real body in place at the VA: fires TriggerGlobalScript
	//  0x249 with {node} on the params+0x10 node, then (gating on a
	//  saved callstack ref after each step) applies params+0x14 xyz
	//  through SetWorldPos (@0x88E600) and params+0x20 quaternion
	//  through the SetWorldOrient wrapper (@0x88E660) to it, and
	//  runs Helper_62E110 under CommonScriptNode with that node in
	//  the target slot. Null guards are port-side.
	static void VmCall_7EC7B0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		Node* target = (Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)];

		uint32_t arg = (uint32_t)(uintptr_t)node;
		if (target)
			target->TriggerGlobalScript(0x249, &arg);

		if (thread && thread->HasCallStackRef())
			return;
		if (!target)
			return;

		int posArgs[3] = {
			(int)parameters[0x14 / sizeof(uint32_t)],
			(int)parameters[0x18 / sizeof(uint32_t)],
			(int)parameters[0x1C / sizeof(uint32_t)]};
		target->SetWorldPos(posArgs);

		if (thread && thread->HasCallStackRef())
			return;

		int orientArgs[4] = {
			(int)parameters[0x20 / sizeof(uint32_t)],
			(int)parameters[0x24 / sizeof(uint32_t)],
			(int)parameters[0x28 / sizeof(uint32_t)],
			(int)parameters[0x2C / sizeof(uint32_t)]};
		target->SetWorldOrient(*reinterpret_cast<Orientation*>(orientArgs));

		if (thread && thread->HasCallStackRef())
			return;

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		uint32_t targetWord = (uint32_t)(uintptr_t)target;
		Helper_62E110(thread, (int*)&targetWord);
	}

	//  Purpose: prop-target resolve helper @0x7EC610 (cdecl
	//  (thread, &out); called by State_7ECCF0/State_7ECEC0):
	//  probes this node under CommonTriggerScriptNode through
	//  VmPair_631940 (pair preset {0, node}); a zero pair[0]
	//  writes *out = 0. The plaintext pair helper Helper_632060
	//  then runs under CommonTriggerScriptNode; a zero pair[0]
	//  also writes *out = 0. Otherwise finds
	//  "Prop_Placeholder" (@0x9C9B34) from this node
	//  (FindNode_Impl @0x88EB60), journals _86B4B0(3) into
	//  params+0x10, and bails leaving *out untouched on a saved
	//  callstack ref (callers zero-initialise it); a zero find
	//  result writes *out = 0. On success it snapshots the
	//  found node's world position (GetWorldPos @0x88CA80,
	//  xyz) into params+0x14 (journal 4) and world orientation
	//  (GetWorldOrient @0x88CAE0) into params+0x20 (journal 5),
	//  gating on a saved callstack ref after each snapshot,
	//  then fires CallPropertySetter(0x283, &1) and
	//  CallPropertySetter(0x284, &0.0f) on the found node
	//  (@0x86A6C0) and runs Helper_62E140 under
	//  CommonScriptNode; another saved-ref gate leaves *out
	//  untouched, otherwise *out = 1. Both pair helpers are now
	//  ported (GOG bodies), so the whole path is live. Null
	//  guards are port-side.
	static void Helper_7EC610(ScriptThread* thread, int* out)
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

		int findArgs[2] = {0, (int)"Prop_Placeholder"};
		node->FindNode_Impl(findArgs);
		node->_86B4B0(3);
		parameters[0x10 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		Node* found = (Node*)(uintptr_t)(uint32_t)findArgs[0];

		if (thread->HasCallStackRef())
			return;
		if (!found)
		{
			*out = 0;
			return;
		}

		Vector4f worldPos;
		found->GetWorldPos(worldPos);
		node->_86B4B0(4);
		parameters[0x14 / sizeof(uint32_t)] = *(const uint32_t*)&worldPos.x;
		parameters[0x18 / sizeof(uint32_t)] = *(const uint32_t*)&worldPos.y;
		parameters[0x1C / sizeof(uint32_t)] = *(const uint32_t*)&worldPos.z;

		if (thread->HasCallStackRef())
			return;

		int worldOrient[4] = {0, 0, 0, 0};
		found->GetWorldOrient(worldOrient);
		node->_86B4B0(5);
		for (int i = 0; i < 4; ++i)
			parameters[(0x20 + i * 4) / sizeof(uint32_t)] = (uint32_t)worldOrient[i];

		if (thread->HasCallStackRef())
			return;

		int one = 1;
		found->CallPropertySetter(0x283, &one);
		float zero = 0.0f;
		found->CallPropertySetter(0x284, &zero);

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		int targetWord = (int)(uintptr_t)found;
		Helper_62E140(thread, &targetWord);

		if (thread->HasCallStackRef())
			return;
		*out = 1;
	}

	//  Purpose: park thread handler @0x7ECC20 (field_60; thread
	//  handler for methods 0x13B/0x13C/0x1A0/0x1D7/0x1E7/0x1FB):
	//  AdjustStackSize(1) on state 0, states 1/2 gate pop(2)
	//  with a one-slot decrement on the pop paths, then the
	//  park epilogue (state 1, Sleeping set / SleepRealTime
	//  clear, GetSceneTime, deadline -1); default pops
	//  (objdump shape identical to Trigger_Activate_Combo
	//  Handler_7DF670).
	static void Handler_7ECC20(ScriptThread* thread)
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

	//  Purpose: prop-activation machine @0x7EC880 (thread
	//  handler for methods 0x24C/0x24D and the null local
	//  installed by State_7ECCA0/State_7ECEC0; 14-state jump
	//  table @0x7ECBE4, no AdjustStackSize): state 0 probes
	//  this node through VmPair_631F90 under
	//  CommonTriggerScriptNode and gates pop(1); while
	//  params+0x38 (float) > 0 it sends -6 {node, 0x13,
	//  params+0x38} (@0x869E60) to the Cache params+0x254
	//  node's params+0x50 node and gates pop(2), then parks at
	//  state 3 with SetSleepTime(-1.0f, false) (@0x48F2E0).
	//  States 3/4 gate pop(4) into VmCall_7EC7B0
	//  (thread, 0) under this node, gate pop(5), and park at
	//  state 6. States 6/7 gate pop(7), then fire
	//  TriggerGlobalScript 0x24A (@0x86A340) on the
	//  params+0x10 node with args {node, 0} and gate pop(8).
	//  The poll chunk polls entity property 3 (@0x869E80) on
	//  the params+0x10 node: a zero result polls property
	//  0x5B9 (@0x86A6A0) on this node's parent, popping when
	//  it reads zero and otherwise journaling _86B4B0(0xE)
	//  with params+0x50 cleared before the pop; a nonzero
	//  result with params+0x30 set re-polls property 3, polls
	//  property 0xF5 on the result node and fires
	//  TriggerGlobalScript 0x93 (null args) on that poll's
	//  node, gates pop(9), then polls property 3 again, polls
	//  property 0x372 on the result and fires
	//  TriggerGlobalScript 0x24B (null args) on that poll's
	//  node, gates pop(10). A zero params+0x30 skips both
	//  inner chunks. The tail probes through VmPair_631E90
	//  under CommonTriggerScriptNode, gates
	//  pop(11), and a nonzero parent property-0x5B9 poll
	//  parks at state 12; states 12/13 gate pop(13) into the
	//  journal/pop tail. Every gate is the standard native
	//  pop(N) shape (-1 pops, 1 returns, no saved ref falls
	//  through) and the pop exit is a bare PopFromCallstack.
	//  Null guards are port-side.
	static void Handler_7EC880(ScriptThread* thread)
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
		auto parkSleep = [&](int nextState)
		{
			thread->GetCurrentStackElement()->m_Current = (unsigned int)nextState;
			thread->SetSleepTime(-1.0f, false);
		};

		switch (state)
		{
		case 0: goto Body0;
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3:
		case 4: goto Gate4;
		case 5: goto Gate5;
		case 6:
		case 7: goto Gate7;
		case 8: goto Gate8;
		case 9: goto Gate9;
		case 10: goto Gate10;
		case 11: goto Gate11;
		case 12:
		case 13: goto Gate13;
		default: thread->PopFromCallstack(); return;
		}

	Body0:
		{
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			VmPair_631F90(thread, pair);
		}
	Gate1:
		if (doGate(1))
			return;
		if (*(const float*)&parameters[0x38 / sizeof(uint32_t)] > 0.0f)
		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			const float value38 = *(const float*)&parameters[0x38 / sizeof(uint32_t)];
			uint32_t args[3] = {(uint32_t)(uintptr_t)node, 0x13,
			                    *(const uint32_t*)&value38};
			SendScript(target, -6, args);
		}
		else
		{
			goto VmChunk;
		}
	Gate2:
		if (doGate(2))
			return;
		parkSleep(3);
		return;

	Gate4:
		if (doGate(4))
			return;
	VmChunk:
		ScriptThread::CurrentScriptNode = node;
		VmCall_7EC7B0(thread, 0);
	Gate5:
		if (doGate(5))
			return;
		parkSleep(6);
		return;

	Gate7:
		if (doGate(7))
			return;
		{
			Node* target = (Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)];
			uint32_t args[2] = {(uint32_t)(uintptr_t)node, 0};
			if (target)
				target->TriggerGlobalScript(0x24A, args);
		}
	Gate8:
		if (doGate(8))
			return;
		{
			Node* propNode = (Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)];
			uint32_t poll3 = 0;
			PollWord_869E80(propNode, 3, poll3);
			if (poll3 == 0)
			{
				if (PollWord_86A6A0(node->m_Parent, 0x5B9) == 0)
				{
					thread->PopFromCallstack();
					return;
				}
				goto JournalChunk;
			}
			if (parameters[0x30 / sizeof(uint32_t)] == 0)
				goto VmPairChunk;
			uint32_t poll3A = 0;
			PollWord_869E80(propNode, 3, poll3A);
			Node* pollF5Node = (Node*)(uintptr_t)PollWord_86A6A0(
				(Node*)(uintptr_t)poll3A, 0xF5);
			if (pollF5Node)
				pollF5Node->TriggerGlobalScript(0x93, nullptr);
		}
	Gate9:
		if (doGate(9))
			return;
		{
			Node* propNode = (Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)];
			uint32_t poll3B = 0;
			PollWord_869E80(propNode, 3, poll3B);
			Node* poll372Node = (Node*)(uintptr_t)PollWord_86A6A0(
				(Node*)(uintptr_t)poll3B, 0x372);
			if (poll372Node)
				poll372Node->TriggerGlobalScript(0x24B, nullptr);
		}
	Gate10:
		if (doGate(10))
			return;
	VmPairChunk:
		{
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			VmPair_631E90(thread, pair);
		}
	Gate11:
		if (doGate(11))
			return;
		if (PollWord_86A6A0(node->m_Parent, 0x5B9) == 0)
		{
			thread->PopFromCallstack();
			return;
		}
		parkSleep(12);
		return;

	Gate13:
		if (doGate(13))
			return;
	JournalChunk:
		node->_86B4B0(0xE);
		parameters[0x50 / sizeof(uint32_t)] = 0;
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7ECCE0,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7ECCE0(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7ECCF0,
	//  objdump): resolves this node's prop target through
	//  Helper_7EC610; a nonzero result ends the state.
	//  Otherwise journals _86B4B0(0xA) clearing params+0x40,
	//  then zeroes local slot 0 unless the Cache params+0x254
	//  node's params+0x90 word is zero AND this node
	//  IsDisabled (@0x88C8D0) reports true (the native store-0
	//  paths), and journals _86B4B0(0xF) clearing params+0x54.
	//  Ends with DecreaseStateMessageCount. Null guards are
	//  port-side.
	static void State_7ECCF0(ScriptThread* thread, void*)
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
		Helper_7EC610(thread, &resolved);
		if (resolved != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0xA);
		parameters[0x40 / sizeof(uint32_t)] = 0;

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

		node->_86B4B0(0xF);
		parameters[0x54 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7ECDB0,
	//  objdump): runs params+0x40/+0x48/+0x4C/+0x44 nodes
	//  through ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(0xA/0xC/0xD/0xB) on this node before each
	//  store-back and bailing to the DecreaseStateMessageCount
	//  tail on a saved callstack ref after the first three
	//  stores; a zero first result also journals _86B4B0(0xF)
	//  and clears params+0x54. Null guards are port-side.
	static void State_7ECDB0(ScriptThread* thread, void*)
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

		uint32_t result = clearPair(0x40);
		node->_86B4B0(0xA);
		parameters[0x40 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0xF);
			parameters[0x54 / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x48);
		node->_86B4B0(0xC);
		parameters[0x48 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x4C);
		node->_86B4B0(0xD);
		parameters[0x4C / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x44);
		node->_86B4B0(0xB);
		parameters[0x44 / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7ECEC0,
	//  objdump): a set params+0x54 ends the state. Otherwise
	//  resolves this node's prop target through Helper_7EC610,
	//  journals _86B4B0(0xF) and stores the result into
	//  params+0x54; a saved callstack ref or a zero result
	//  bails to the tail. With params+0x50 set it installs the
	//  Handler_7ECC20 -> Handler_7EC880 transition (@0x48CE10,
	//  field_4=0) on this node with global script
	//  GlobalScriptsArray[392] (native [0xA3BDC8]). Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7ECEC0(ScriptThread* thread, void*)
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

		if (parameters[0x54 / sizeof(uint32_t)] != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		int resolved = 0;
		Helper_7EC610(thread, &resolved);
		node->_86B4B0(0xF);
		parameters[0x54 / sizeof(uint32_t)] = (uint32_t)resolved;
		if (thread->HasCallStackRef() || resolved == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (parameters[0x50 / sizeof(uint32_t)] == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		thread->StoreMethodInformation(&Handler_7ECC20, 0, &Handler_7EC880,
		                               node, (Scriptbaked*)GlobalScriptsArray[392]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7ECF30,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node;
	//  when args[0] == 0x13 and not disabled, wakes the thread
	//  inline ([thread+0x34] Sleeping bit clear, frame-wait
	//  deadline -1 at [thread+0x30]; ClearSleepingAndFrameWait).
	//  Ends with DecreaseStateMessageCount. Null guards are
	//  port-side (native dereferences unchecked).
	static void State_7ECF30(ScriptThread* thread, void* args)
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

	//  Purpose: paired state for method 0x1FB (@0x7ECCA0,
	//  objdump): when params+0x50 == 0 and params+0x54 != 0,
	//  installs the Handler_7ECC20 -> Handler_7EC880 transition
	//  (@0x48CE10, field_4=0) on this node with global script
	//  GlobalScriptsArray[392] (native [0xA3BDC8]); ends with
	//  DecreaseStateMessageCount.
	static void State_7ECCA0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x50 / sizeof(uint32_t)] == 0 &&
			    parameters[0x54 / sizeof(uint32_t)] != 0)
			{
				thread->StoreMethodInformation(&Handler_7ECC20, 0, &Handler_7EC880,
				                               node, (Scriptbaked*)GlobalScriptsArray[392]);
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x24C (@0x7EC5D0,
	//  objdump): wakes the thread inline ([thread+0x34]
	//  Sleeping bit clear, frame-wait deadline -1 at
	//  [thread+0x30]; ClearSleepingAndFrameWait), then tails
	//  into DecreaseStateMessageCount (@0x48CD50).
	static void State_7EC5D0(ScriptThread* thread, void*)
	{
		if (thread)
		{
			thread->ClearSleepingAndFrameWait();
			thread->DecreaseStateMessageCount();
		}
	}

	//  Purpose: paired state for method 0x24D (@0x7EC5F0,
	//  objdump): byte-identical wake to State_7EC5D0 (method
	//  0x24C) -- ClearSleepingAndFrameWait, then the
	//  DecreaseStateMessageCount tail (@0x48CD50).
	static void State_7EC5F0(ScriptThread* thread, void*)
	{
		if (thread)
		{
			thread->ClearSleepingAndFrameWait();
			thread->DecreaseStateMessageCount();
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Prop", "Node", false, true);

		//  *(inst+0x60) = @0x7ECC20 (objdump @0x7ECFBB).
		inst->SetField60(&Handler_7ECC20);

		//  Member registrations in Create @0x7ECF70 (objdump,
		//  verified against the binary; 16 members).
		inst->AddMember(0x5b7, (char*)"89", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"0", 0);
		inst->AddMember(0x8b2, nullptr, 0);
		inst->AddMember(0x8b3, nullptr, 0);
		inst->AddMember(0x8b4, nullptr, 0);
		inst->AddMember(0x8b5, (char*)"true", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x8b6, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);

		//  Method registrations in Create @0x7ECF70 (objdump):
		//  0x13B (@7ECC20/@7ECCF0), 0x13C (@7ECC20/@7ECDB0),
		//  0x1A0 (@7ECC20/@7ECF30), 0x1D7 (@7ECC20/@7ECEC0),
		//  0x1E7 (@7ECC20/@7ECCE0), 0x1FB (@7ECC20/@7ECCA0),
		//  0x24C (thread @7EC880, state @7EC5D0), 0x24D
		//  (@7EC880/@7EC5F0). All 8 method registrations are
		//  ported here.
		inst->AddMethod(0x13b, &Handler_7ECC20, &State_7ECCF0);
		inst->AddMethod(0x13c, &Handler_7ECC20, &State_7ECDB0);
		inst->AddMethod(0x1a0, &Handler_7ECC20, &State_7ECF30);
		inst->AddMethod(0x1d7, &Handler_7ECC20, &State_7ECEC0);
		inst->AddMethod(0x1e7, &Handler_7ECC20, &State_7ECCE0);
		inst->AddMethod(0x1fb, &Handler_7ECC20, &State_7ECCA0);
		inst->AddMethod(0x24c, &Handler_7EC880, &State_7EC5D0);
		inst->AddMethod(0x24d, &Handler_7EC880, &State_7EC5F0);

		//  Local registrations in Create @0x7ECF70 (objdump):
		//  (@7ECC20, tINTEGER [0xA3CEB8]), (@7EC880, null).
		inst->AddLocal(&Handler_7ECC20, tINTEGER);
		inst->AddLocal(&Handler_7EC880, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Prop::Create();
