class Trigger_Activate_Load_Unload_Save : public Scriptbaked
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

	//  Purpose: string equality for State_7E6C70's tSTRING
	//  PerformOperation(1) compare (repo StringType inherits the
	//  no-op DataType::PerformOperation, so the compare is
	//  modelled locally; Fake_Elevator_Root StringEqual
	//  precedent). Null never equals.
	static bool StringEqual(const char* a, const char* b)
	{
		if (!a || !b)
			return false;
		while (*a && *a == *b)
		{
			++a;
			++b;
		}
		return *a == *b;
	}

	//  Purpose: poll one script-entity property word (@0x86A6A0
	//  GetScriptEntityPropertyValue) and return it (zeroed first;
	//  Trigger_Activate_Prop PollWord_86A6A0 precedent).
	static uint32_t PollWord_86A6A0(Node* node, uint32_t propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, index, &out); out
	//  zeroed first (Trigger_Activate_Prop PollWord_869E80
	//  precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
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

	//  Purpose: prop-target pair resolve @0x631940 (cdecl
	//  (thread, pair); pair[1] = node; called by Helper_7E6880
	//  under CommonTriggerScriptNode). GOG has the real body in
	//  place at the VA, so this is a full port (same body as
	//  Trigger_Activate_Prop VmPair_631940, re-verified against
	//  the binary):
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5, re-polled before every
	//     comparison as native: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the
	//     name resolve below; any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string; a
	//     empty name also needs 0x5B7 == 0xB. Then finds that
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
			if ((word == 0 || StringEqual((const char*)(uintptr_t)word, "")) &&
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
	//  pair); pair[1] = node): when the node's first child exists
	//  and its name (GetName @0x48C3E0) is longer than 10 chars,
	//  the first 11 chars (tSTRING op10 substr) are compared
	//  against "actionsound" (@0x9C04E8, tSTRING op1); an equal
	//  prefix fires CallPropertySetter(0x5BA, &firstChild) on the
	//  node (@0x86A6C0). Always writes pair[0] = 1 at the common
	//  exit (@0x632154). The repo StringType has no
	//  PerformOperation override, so the length/substr/compare
	//  ops are modelled directly (Trigger_Activate_Prop
	//  Helper_632060 precedent). Null guards are port-side
	//  (native dereferences unchecked).
	static void Helper_632060(ScriptThread*, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[1];
		Node* firstChild = node ? node->m_FirstChild : nullptr;
		if (firstChild)
		{
			const char* name = firstChild->GetName();
			bool matches = name != nullptr;
			for (int i = 0; matches && i < 11; ++i)
				matches = name[i] == "actionsound"[i];
			if (matches)
			{
				uint32_t word = (uint32_t)(uintptr_t)firstChild;
				node->CallPropertySetter(0x5BA, &word);
			}
		}
		pair[0] = 1;
	}

	//  Purpose: prop-activate pair helper @0x631E90 (cdecl
	//  (thread, pair); pair[0] = node; called by VmCall_7E6AA0
	//  under CommonTriggerScriptNode). GOG has the real body.
	//  Polls 0x5BA on the node (the poll output lands in pair[0]);
	//  when nonzero it resolves the Cache params+0x254 node's
	//  params+0x3C target, overwrites pair[0] with it (native),
	//  polls 0x5BA again *on that target* and sends script -5 with
	//  the polled word to it (gating on a callstack ref). Then,
	//  on pair[0] (target when the branch ran, else the original
	//  node), when it has "APBonus" (@0x9C04E0) and its 0x5BC
	//  word is positive, fires TriggerGlobalScript 0x127 with that
	//  word on the Cache params+0x268 node's params+0x20 node.
	//  Null guards are port-side.
	static void VmPair_631E90(ScriptThread* thread, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[0];
		if (!node)
			return;

		pair[0] = PollWord_86A6A0(node, 0x5BA);
		if (pair[0] != 0)
		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C);
			pair[0] = (uint32_t)(uintptr_t)target;
			uint32_t args[1] = {PollWord_86A6A0(target, 0x5BA)};
			SendScript(target, -5, args);
			if (thread && thread->HasCallStackRef())
				return;
		}

		node = (Node*)(uintptr_t)pair[0];
		int hasArgs[2] = {0, (int)"APBonus"};
		if (node)
			node->HasProperty(hasArgs);
		if (hasArgs[0] == 0)
			return;

		if ((int)PollWord_86A6A0(node, 0x5BC) <= 0)
			return;

		Node* target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
		uint32_t value = PollWord_86A6A0(node, 0x5BC);
		if (target)
			target->TriggerGlobalScript(0x127, &value);
	}

	//  Purpose: prop pair helper @0x631F90 (cdecl (thread, pair);
	//  pair[0] = node; called by Helper_7E6B20 under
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

	//  Purpose: per-subtype side effects @0x7E6930 (cdecl
	//  (thread, 0); called by VmCall_7E6AA0). Reads this node's
	//  params+0x04 subtype word:
	//   - 0x15: when params+0x24 is set, sends -7 {out, 0xC} to the
	//     Cache params+0x254 node's params+0x50 node; a nonzero
	//     result out-word stops. Then tests params+0x24
	//     HasPropertyId(Cache params+0x140) (@0x86A130); when it
	//     has it, fires TriggerGlobalScript 0x273 {node} on the
	//     Cache params+0x254 node's params+0x4C node, gates on a
	//     saved callstack ref, and fires 0x274 (null) there.
	//   - 0xD: adds property 0x16 = (params+0x20 != 0 ? 2 : 0) to
	//     the Cache params+0x254 node's params+0x5C node's
	//     params+0x48 node (@0x869EA0 AddScriptProperty), then
	//     sends -7 (null) to the params+0x5C node.
	//  The native reads the -7 out slot uninitialised; the port
	//  zeroes it first. Null guards are port-side.
	static void Helper_7E6930(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;

		switch (parameters[0x4 / sizeof(uint32_t)])
		{
		case 0x15:
		{
			if (parameters[0x24 / sizeof(uint32_t)] == 0)
				return;

			Node* sendNode = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			uint32_t buf[2] = {0, 0xC};
			SendScript(sendNode, -7, buf);
			if (buf[0] != 0)
				return;

			Node* propertyNode = (Node*)(uintptr_t)parameters[0x24 / sizeof(uint32_t)];
			int hasArgs[2] = {0, (int)(uintptr_t)ParamNode(CacheScriptNode, 0x140)};
			if (propertyNode)
				propertyNode->HasPropertyId(hasArgs);
			if (hasArgs[0] == 0)
				return;

			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4C);
			int args[1] = {(int)(uintptr_t)node};
			if (target)
				target->TriggerGlobalScript(0x273, args);
			if ((thread && thread->HasCallStackRef()) || !target)
				return;
			target->TriggerGlobalScript(0x274, nullptr);
			return;
		}

		case 0xD:
		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x5C);
			Node* receiver = ParamNode(target, 0x48);
			uint32_t value =
				(parameters[0x20 / sizeof(uint32_t)] != 0) ? 2 : 0;
			if (receiver)
				receiver->AddScriptProperty(0x16, &value);
			SendScript(target, -7, nullptr);
			return;
		}

		default:
			return;
		}
	}

	//  Purpose: wake/probe call @0x7E6AA0 (cdecl (thread, unused);
	//  called by State_7E6EA0 and Helper_7E6B20 with this node as
	//  CurrentScriptNode). GOG has the real body: runs
	//  Helper_7E6930(thread, 0); gates on a saved callstack ref,
	//  then probes this node through VmPair_631E90 under
	//  CommonTriggerScriptNode (pair[0] = node), gates again, and
	//  when this node's parent property 0x5B9 is nonzero journals
	//  _86B4B0(0xB) and clears params+0x30. Null guards are
	//  port-side.
	static void VmCall_7E6AA0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;

		Helper_7E6930(thread, 0);
		if (thread->HasCallStackRef())
			return;

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631E90(thread, pair);
		if (thread->HasCallStackRef())
			return;

		if (PollWord_86A6A0(node->m_Parent, 0x5B9) != 0)
		{
			node->_86B4B0(0xB);
			parameters[0x30 / sizeof(uint32_t)] = 0;
		}
	}

	//  Purpose: load/unload/save-target resolve helper @0x7E6880
	//  (cdecl (thread, &out); called by State_7E6CC0/State_7E6E60).
	//  GOG has the real body: journals _86B4B0(2) on this node and
	//  sets params+0x0C to 3 when the subtype word params+0x04 is
	//  0x15, or to 0 when it is 0xD. Then probes this node through
	//  VmPair_631940 under CommonTriggerScriptNode (pair[1] =
	//  node); a nonzero pair word runs Helper_632060 the same way,
	//  and *out becomes 1 only when that second pair word is
	//  nonzero, else 0. The native leaves the first pair word
	//  uninitialised; the port zeroes it (deviation, callers
	//  zero-initialise *out). Null guards are port-side.
	static void Helper_7E6880(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters || !out)
			return;
		uint32_t* parameters = node->m_Parameters;

		if (parameters[0x4 / sizeof(uint32_t)] == 0x15)
		{
			node->_86B4B0(2);
			parameters[0xC / sizeof(uint32_t)] = 3;
		}
		else if (parameters[0x4 / sizeof(uint32_t)] == 0xD)
		{
			node->_86B4B0(2);
			parameters[0xC / sizeof(uint32_t)] = 0;
		}

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631940(thread, pair);
		if (pair[0] != 0)
		{
			pair[1] = (uint32_t)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			Helper_632060(thread, pair);
			if (pair[0] != 0)
			{
				*out = 1;
				return;
			}
		}
		*out = 0;
	}

	//  Purpose: trigger-fire helper @0x7E6B20 (cdecl (thread, 0);
	//  called by State_7E6C40 under this node): probes the node
	//  through VmPair_631F90 under CommonTriggerScriptNode
	//  (pair[0] = node) and bails on a saved callstack ref. When
	//  params+0x1C float is positive, sends -6 with buffer {node,
	//  0x13, params+0x1C float} (@0x869E60) to the Cache
	//  params+0x254 node's params+0x50 node and leaves
	//  CurrentScriptNode at CommonTrigger (native); otherwise
	//  restores this node and runs the VmCall_7E6AA0 wake call.
	//  Plain ret on every path (no DecreaseStateMessageCount
	//  here; the caller owns the tail). Null guards are port-side
	//  (native dereferences unchecked).
	static void Helper_7E6B20(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* parameters = node->m_Parameters;

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631F90(thread, pair);
		if (thread->HasCallStackRef())
			return;

		const float value1C =
			*(const float*)&parameters[0x1C / sizeof(uint32_t)];
		if (value1C > 0.0f)
		{
			uint32_t buf[3] = {
				(uint32_t)(uintptr_t)node,
				0x13,
				*(const uint32_t*)&value1C,
			};
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			SendScript(target, -6, buf);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			VmCall_7E6AA0(thread, 0);
		}
	}

	//  Purpose: park thread handler @0x7E6BC0 (field_60; thread
	//  handler for all six methods): AdjustStackSize(1) on state
	//  0, states 1/2 gate pop(2) with a one-slot decrement on the
	//  pop paths, then the park epilogue (state 1, Sleeping set /
	//  SleepRealTime clear, GetSceneTime, deadline -1); default
	//  decrements and pops (objdump shape identical to Combo
	//  Handler_7DF670).
	static void Handler_7E6BC0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1FB (@0x7E6C40,
	//  objdump): a zero params+0x30 with a set params+0x34 runs
	//  the fire helper Helper_7E6B20. Ends with a tail
	//  DecreaseStateMessageCount (@0x48CD50). Null guards are
	//  port-side.
	static void State_7E6C40(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x30 / sizeof(uint32_t)] == 0 &&
			    parameters[0x34 / sizeof(uint32_t)] != 0)
				Helper_7E6B20(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7E6C70,
	//  objdump): compares args[0] (a string word) against
	//  "trigger" (@0x9C98DC) through tSTRING PerformOperation(1)
	//  {out, "trigger", args[0]} (modelled by StringEqual above,
	//  as the repo StringType PerformOperation is a no-op); a
	//  nonzero (equal) result restores this node as
	//  CurrentScriptNode. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences unchecked).
	static void State_7E6C70(ScriptThread* thread, void* args)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		const int* data = (const int*)args;
		const char* name = data
			? (const char*)(uintptr_t)(uint32_t)data[0]
			: nullptr;
		if (node && StringEqual(name, "trigger"))
			ScriptThread::CurrentScriptNode = node;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7E6CC0,
	//  objdump): resolves this node's target through
	//  Helper_7E6880 (above); a nonzero result ends the
	//  state. Otherwise journals _86B4B0(8) clearing params+0x24,
	//  then zeroes local slot 0 unless the Cache params+0x254
	//  node's params+0x90 word is zero AND this node IsDisabled
	//  (@0x88C8D0) reports true (the native store-0 paths), and
	//  journals _86B4B0(0xC) clearing params+0x34. Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7E6CC0(ScriptThread* thread, void*)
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
		Helper_7E6880(thread, &resolved);
		if (resolved != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(8);
		parameters[0x24 / sizeof(uint32_t)] = 0;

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

		node->_86B4B0(0xC);
		parameters[0x34 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7E6D80,
	//  objdump): runs params+0x24/+0x28/+0x2C nodes through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(8/9/0xA) on this node before each store-back and
	//  bailing to the DecreaseStateMessageCount tail on a saved
	//  callstack ref after the first two stores; a zero first
	//  result also journals _86B4B0(0xC) and clears params+0x34.
	//  Null guards are port-side.
	static void State_7E6D80(ScriptThread* thread, void*)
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

		uint32_t result = clearPair(0x24);
		node->_86B4B0(8);
		parameters[0x24 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0xC);
			parameters[0x34 / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x28);
		node->_86B4B0(9);
		parameters[0x28 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x2C);
		node->_86B4B0(0xA);
		parameters[0x2C / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E6E60,
	//  objdump): when params+0x34 is still zero, resolves this
	//  node's target through Helper_7E6880 (above),
	//  journals _86B4B0(0xC) and stores the result into
	//  params+0x34. Ends with a tail DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7E6E60(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x34 / sizeof(uint32_t)] == 0)
			{
				int resolved = 0;
				Helper_7E6880(thread, &resolved);
				node->_86B4B0(0xC);
				parameters[0x34 / sizeof(uint32_t)] = (uint32_t)resolved;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E6EA0,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node; when
	//  args[0] == 0x13 and not disabled, restores this node as
	//  CurrentScriptNode and runs the VmCall_7E6AA0 wake call.
	//  Ends with DecreaseStateMessageCount. Null guards are
	//  port-side (native dereferences unchecked).
	static void State_7E6EA0(ScriptThread* thread, void* args)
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
			VmCall_7E6AA0(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Load_Unload_Save", "Node", false, false);

		//  *(inst+0x60) = @0x7E6BC0 (objdump @0x7E6F3B).
		inst->SetField60(&Handler_7E6BC0);

		//  Member registrations in Create @0x7E6EF0 (objdump,
		//  verified against the binary; 13 members).
		inst->AddMember(0x5b7, (char*)"21", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"3", 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0x8d5, nullptr, 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x8d6, (char*)"false", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);

		//  Method registrations in Create @0x7E6EF0 (objdump):
		//  0x13B (@7E6BC0/@7E6CC0), 0x13C (@7E6BC0/@7E6D80),
		//  0x1A0 (@7E6BC0/@7E6EA0), 0x1D7 (@7E6BC0/@7E6E60),
		//  0x1E7 (@7E6BC0/@7E6C70), 0x1FB (@7E6BC0/@7E6C40).
		//  All 6 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_7E6BC0, &State_7E6CC0);
		inst->AddMethod(0x13c, &Handler_7E6BC0, &State_7E6D80);
		inst->AddMethod(0x1a0, &Handler_7E6BC0, &State_7E6EA0);
		inst->AddMethod(0x1d7, &Handler_7E6BC0, &State_7E6E60);
		inst->AddMethod(0x1e7, &Handler_7E6BC0, &State_7E6C70);
		inst->AddMethod(0x1fb, &Handler_7E6BC0, &State_7E6C40);

		//  Local registration in Create (objdump @0x7E709A):
		//  (@7E6BC0, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7E6BC0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Load_Unload_Save::Create();
