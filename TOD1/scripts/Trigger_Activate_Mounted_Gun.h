class Trigger_Activate_Mounted_Gun : public Scriptbaked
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
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (Trigger_Activate_Prop PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: model the native tSTRING PerformOperation(1) used
	//  by @0x631940: true when the string word is empty (compared
	//  against the empty-string constant @0x9B3356; the repo
	//  StringType has no PerformOperation override,
	//  Trigger_Activate_Prop StringIsEmpty_631940 precedent). A
	//  null word counts as empty (port-side guard).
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
	//  pair[1] = node; called by Helper_7E8740 under
	//  CommonTriggerScriptNode). GOG has the real body in place
	//  at the VA, so this is a full port:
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
	//     (ListType op 9); then, when the parent has "Reactivate"
	//     (@0x9C04C8), copies the parent's 0x5B9 word into the
	//     node's 0x5B9.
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
	//  pair); pair[1] = node): resolves the node+0x44 word as a
	//  node and reads its name (GetName @0x48C3E0); when the name
	//  is longer than 10 chars and starts with "actionsound"
	//  (@0x9C04E8, the native tSTRING op8/op7/op10/op1 sequence
	//  modelled directly -- the repo StringType has no
	//  PerformOperation override, Cutscene Helper_632060
	//  precedent), fires CallPropertySetter(0x5BA, {node+0x44
	//  word, 0}) on the node (@0x86A6C0; native buffer[0] is the
	//  node+0x44 word). Always writes pair[0] = 1 at the common
	//  exit. Null guards are port-side (native dereferences
	//  unchecked).
	static void Helper_632060(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[1];
		if (node)
		{
			const uint32_t node44 = *(const uint32_t*)((const char*)node + 0x44);
			Node* node44Ptr = (Node*)(uintptr_t)node44;
			if (node44Ptr)
			{
				const char* name = node44Ptr->GetName();
				if (name && std::strlen(name) > 10 &&
				    std::strncmp(name, "actionsound", 11) == 0)
				{
					uint32_t setterPair[2] = {node44, 0};
					node->CallPropertySetter(0x5BA, setterPair);
				}
			}
		}
		pair[0] = 1;
	}

	//  Purpose: pair-activate helper @0x631E90 (cdecl (thread,
	//  pair); pair[0] = node; called by VmCall_7E8870 under
	//  CommonTriggerScriptNode). GOG has the real body in place
	//  at the VA. When the node's 0x5BA word is nonzero it sends
	//  script -5 with that word to the Cache params+0x254 node's
	//  params+0x3C node (gating on a callstack ref). Then, when
	//  the node has "APBonus" (@0x9C04E0) and its 0x5BC word is
	//  positive, it fires TriggerGlobalScript 0x127 with that word
	//  on the Cache params+0x268 node's params+0x20 node. pair is
	//  not written. Null guards are port-side.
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

	//  Purpose: pair helper @0x631F90 (cdecl (thread, pair);
	//  pair[0] = node; called by Helper_7E8910 under
	//  CommonTriggerScriptNode). GOG has the real body in place
	//  at the VA: sets 0x5BE = 1 on the node, then, when its 0x5B5
	//  word is 1, copies the parent's (node+0x40) 0x5BF word into
	//  0x5B4. pair is not written. Null guards are port-side
	//  (native dereferences the parent unchecked; a missing parent
	//  leaves the copied value 0).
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

	//  Purpose: wake/mode helper @0x7E8870 (cdecl (thread, 0);
	//  called by Helper_7E8910 and State_7E8C50 after restoring
	//  this node as CurrentScriptNode; objdump): first, using this
	//  node's params, mode 0x41 fires TriggerGlobalScript 0x266
	//  (@0x86A340) with the params+0x28 word as arg on the
	//  params+0x14 node, mode 0x42 fires 0x267 with a null arg on
	//  it. A saved callstack ref returns. Probes this node under
	//  CommonTriggerScriptNode through VmPair_631E90 (above,
	//  pair {node, 0}); another saved callstack ref returns. Polls script-entity property 0x5B9 (@0x86A6A0) on
	//  the node+0x40 object: zero returns; nonzero journals
	//  _86B4B0(0xC) and zeroes params+0x34. Null guards are
	//  port-side (native dereferences unchecked).
	static void VmCall_7E8870(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;

		const uint32_t mode = params[0x18 / sizeof(uint32_t)];
		Node* target = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
		if (mode == 0x41)
		{
			uint32_t argWord = params[0x28 / sizeof(uint32_t)];
			if (target)
				target->TriggerGlobalScript(0x266, &argWord);
		}
		else if (mode == 0x42)
		{
			if (target)
				target->TriggerGlobalScript(0x267, nullptr);
		}

		if (thread->HasCallStackRef())
			return;

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631E90(thread, pair);
		if (thread->HasCallStackRef())
			return;

		Node* node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		uint32_t out5B9 = 0;
		if (node40)
			node40->GetScriptEntityPropertyValue(0x5B9, (uint8_t*)&out5B9);
		if (out5B9 == 0)
			return;

		node->_86B4B0(0xC);
		params[0x34 / sizeof(uint32_t)] = 0;
	}

	//  Purpose: gun-target resolve helper @0x7E8740 (cdecl
	//  (thread, &out); called by State_7E8A70 / State_7E8C10;
	//  objdump): journals _86B4B0(0), resolves this node's
	//  params+0x04 name from the scene (GetScene @0x88C570 +
	//  FindNode_Impl @0x88EB60) into params+0x14, then journals
	//  _86B4B0(4). A saved callstack ref returns with *out
	//  untouched. A zero resolved word writes *out = 0. Otherwise
	//  probes this node under CommonTriggerScriptNode through the
	//  pair thunk VmPair_631940 (above): a zero pair[0] also
	//  writes *out = 0. The plaintext pair helper Helper_632060
	//  then runs under CommonTriggerScriptNode and *out becomes 1
	//  when its pair[0] is nonzero. VmPair_631940 writes pair[0]
	//  = 1 on its reachable tail path, so the port normally takes
	//  the Helper_632060 path; a zero pair[0] (early name-gate
	//  return) leaves *out = 0. Null
	//  guards are port-side (native dereferences unchecked).
	static void Helper_7E8740(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;

		Entity* scene = node->GetScene();
		node->_86B4B0(0);
		int findArgs[2] = {0, (int)params[0x04 / sizeof(uint32_t)]};
		if (scene)
			((Node*)scene)->FindNode_Impl(findArgs);
		node->_86B4B0(4);
		params[0x14 / sizeof(uint32_t)] = (uint32_t)findArgs[0];

		if (thread->HasCallStackRef())
			return;
		if (findArgs[0] == 0)
		{
			if (out)
				*out = 0;
			return;
		}

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631940(thread, pair);
		if (pair[0] == 0)
		{
			if (out)
				*out = 0;
			return;
		}

		uint32_t pair2[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Helper_632060(thread, pair2);
		if (out)
			*out = pair2[0] != 0 ? 1 : 0;
	}

	//  Purpose: gun-fire helper @0x7E8910 (cdecl (thread, 0);
	//  called by State_7E8A30 under this node): sets
	//  CurrentScriptNode to CommonTriggerScriptNode
	//  ([0xA3B598]), probes it through VmPair_631F90 (above,
	//  pair {node, 0}), and bails on a saved
	//  callstack ref. When this node's params+0x20 float is
	//  positive, sends -6 with buffer {node, 0x13, params+0x20
	//  float} (@0x869E60) to the Cache params+0x254 node's
	//  params+0x50 node and leaves CurrentScriptNode set to
	//  CommonTrigger (native); otherwise restores this node
	//  and runs the VmCall_7E8870 wake helper. Plain ret on
	//  every path (no DecreaseStateMessageCount here; the
	//  caller owns the tail). Null guards are port-side.
	static void Helper_7E8910(ScriptThread* thread, int)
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
			VmCall_7E8870(thread, 0);
		}
	}

	//  Purpose: park thread handler @0x7E89B0 (field_60; thread
	//  handler for all six methods): AdjustStackSize(1) on
	//  state 0, states 1/2 gate pop(2) with a one-slot decrement
	//  on the pop paths, then the park epilogue (state 1,
	//  Sleeping set / SleepRealTime clear, GetSceneTime,
	//  deadline -1); default decrements and pops (objdump shape
	//  identical to Combo Handler_7DF670).
	static void Handler_7E89B0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1FB (@0x7E8A30,
	//  objdump): ends immediately when params+0x34 is set;
	//  otherwise, when params+0x38 is set, runs the fire
	//  helper Helper_7E8910. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7E8A30(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x34 / sizeof(uint32_t)] == 0 &&
			    params[0x38 / sizeof(uint32_t)] != 0)
				Helper_7E8910(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7E8A60,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7E8A60(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7E8A70,
	//  objdump): resolves this node's target through
	//  Helper_7E8740 (ported above); a
	//  nonzero result ends the state. Otherwise journals
	//  _86B4B0(9) clearing
	//  params+0x28, then zeroes local slot 0 unless the Cache
	//  params+0x254 node's params+0x90 word is zero AND this
	//  node IsDisabled (@0x88C8D0) reports true (the native
	//  store-0 paths), and journals _86B4B0(0xD) clearing
	//  params+0x38. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7E8A70(ScriptThread* thread, void*)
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

		int resolved = 0;
		Helper_7E8740(thread, &resolved);
		if (resolved != 0)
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

	//  Purpose: paired state for method 0x13C (@0x7E8B30,
	//  objdump): runs params+0x28/+0x2C/+0x30 nodes through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(9/0xA/0xB) on this node before each store-back
	//  and bailing to the DecreaseStateMessageCount tail on a
	//  saved callstack ref after the first two stores; a zero
	//  first result also journals _86B4B0(0xD) and clears
	//  params+0x38. Null guards are port-side.
	static void State_7E8B30(ScriptThread* thread, void*)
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

		uint32_t result = clearPair(0x28);
		node->_86B4B0(9);
		params[0x28 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0xD);
			params[0x38 / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x2C);
		node->_86B4B0(0xA);
		params[0x2C / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x30);
		node->_86B4B0(0xB);
		params[0x30 / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E8C10,
	//  objdump): when params+0x38 is still zero, resolves
	//  this node's target through Helper_7E8740 (ported
	//  above), journals _86B4B0(0xD) and stores the result
	//  into params+0x38. Ends with a tail
	//  DecreaseStateMessageCount (no callstack-ref bail here,
	//  unlike the Door/Enable_Disable 0x1D7 states). Null
	//  guards are port-side.
	static void State_7E8C10(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x38 / sizeof(uint32_t)] == 0)
			{
				int resolved = 0;
				Helper_7E8740(thread, &resolved);
				node->_86B4B0(0xD);
				params[0x38 / sizeof(uint32_t)] = (uint32_t)resolved;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E8C50,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node;
	//  when args[0] == 0x13 and not disabled, restores this
	//  node as CurrentScriptNode and runs the VmCall_7E8870
	//  wake helper. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences unchecked).
	static void State_7E8C50(ScriptThread* thread, void* args)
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
			VmCall_7E8870(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Mounted_Gun", "Node", false, false);

		//  *(inst+0x60) = @0x7E89B0 (objdump @0x7E8CE8).
		inst->SetField60(&Handler_7E89B0);

		//  Member registrations in Create @0x7E8CA0 (objdump,
		//  verified against the binary; 14 members).
		inst->AddMember(0x8ca, nullptr, 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, nullptr, 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0x8cb, nullptr, 0);
		inst->AddMember(0x5b7, (char*)"65", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);

		//  Method registrations in Create @0x7E8CA0 (objdump):
		//  0x13B (@7E89B0/@7E8A70), 0x13C (@7E89B0/@7E8B30),
		//  0x1A0 (@7E89B0/@7E8C50), 0x1D7 (@7E89B0/@7E8C10),
		//  0x1E7 (@7E89B0/@7E8A60), 0x1FB (@7E89B0/@7E8A30).
		//  All 6 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_7E89B0, &State_7E8A70);
		inst->AddMethod(0x13c, &Handler_7E89B0, &State_7E8B30);
		inst->AddMethod(0x1a0, &Handler_7E89B0, &State_7E8C50);
		inst->AddMethod(0x1d7, &Handler_7E89B0, &State_7E8C10);
		inst->AddMethod(0x1e7, &Handler_7E89B0, &State_7E8A60);
		inst->AddMethod(0x1fb, &Handler_7E89B0, &State_7E8A30);

		//  Local registration in Create @0x7E8CA0 (objdump):
		//  (@7E89B0, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7E89B0, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Mounted_Gun::Create();
