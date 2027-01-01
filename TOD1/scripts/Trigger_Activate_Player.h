class Trigger_Activate_Player : public Scriptbaked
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
	//  first (bird_aictrl PollWord_869E80 precedent). Null guards
	//  are port-side (native dereferences unchecked).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: add one script property (@0x869EA0
	//  AddScriptProperty) on a node; the inline native helper
	//  dereferences m_ScriptEntity->Script unchecked, so the
	//  null guards here are port-side (target_system_database
	//  AddProp_869EA0 precedent).
	static void AddProp_869EA0(Node* node, uint32_t propertyIndex, uint32_t value)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, &value);
	}

	//  Purpose: store a vehicle point-velocity vec4 at a raw
	//  byte offset on a polled vehicle node (front velocity at
	//  +0x288, rear velocity at +0x298). The native setters
	//  @0x4CF3C0/@0x4CF430 are SecuROM VM thunks (jmp
	//  *[0x12AF...]); the plaintext getter @0x4CF400 copies
	//  the rear vec4 from +0x298 (front precedes it by member
	//  order, camera_system Helper_4C8AC0 raw-offset
	//  precedent), so the setters are modelled as the plain
	//  vec4 stores. Null guards are port-side.
	static void SetVehiclePointVelocity(Node* vehicle, int byteOffset,
	                                    const Vector4f& velocity)
	{
		if (!vehicle)
			return;
		float* dst = reinterpret_cast<float*>((char*)vehicle + byteOffset);
		dst[0] = velocity.x;
		dst[1] = velocity.y;
		dst[2] = velocity.z;
		dst[3] = velocity.a;
	}

	//  Purpose: pair helper @0x631F90 (cdecl (thread, pair);
	//  pair[0] = node; called by Local_7EBA90 with (thread,
	//  &pair{node}) under CommonTriggerScriptNode). GOG has the
	//  real body in place at the VA: sets 0x5BE = 1 on the node
	//  (@0x86A6C0), then, when its 0x5B5 word is 1, copies the
	//  parent's 0x5BF word (@0x86A6A0 on node->[0x40]) into
	//  0x5B4. pair is not written. Null guards are port-side
	//  (native dereferences the parent unchecked; a missing
	//  parent leaves the copied value 0).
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
	//  pair); pair[0] = node; called by Local_7EB840 under
	//  CommonTriggerScriptNode). GOG has the real body in place
	//  at the VA. When the node's 0x5BA word is nonzero it sends
	//  script -5 with that word (@0x869E60) to the Cache
	//  params+0x254 node's params+0x3C node (gating on a
	//  callstack ref). Then, when the node has "APBonus"
	//  (@0x9C04E0) and its 0x5BC word is positive, it fires
	//  TriggerGlobalScript 0x127 with that word on the Cache
	//  params+0x268 node's params+0x20 node. pair is not
	//  written. Null guards are port-side.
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

		int propArgs[2] = {0, (int)"APBonus"};
		node->HasProperty(propArgs);
		if (propArgs[0] == 0)
			return;

		if ((int)PollWord_86A6A0(node, 0x5BC) <= 0)
			return;

		Node* target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
		uint32_t value = PollWord_86A6A0(node, 0x5BC);
		if (target)
			target->TriggerGlobalScript(0x127, &value);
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

	//  Purpose: target-resolve pair helper @0x631940 (cdecl
	//  (thread, pair); pair[1] = node; called by Helper_7EA930
	//  under CommonTriggerScriptNode). GOG has the real body in
	//  place at the VA, so this is a full port
	//  (Trigger_Activate_Prop VmPair_631940 precedent, re-verified
	//  @0x631940):
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5, re-polled before every
	//     comparison as native: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the
	//     name resolve below; any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string; an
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
	//  directly (Trigger_Activate_Prop Helper_632060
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

	//  Purpose: resolve a player action during fragment
	//  initialization and retry unresolved names after all scene
	//  blocks have loaded (@0x7EA930, cdecl (thread, &out); called
	//  by State_7EAAF0/State_7EAD00). GOG has the real body:
	//  journals _86B4B0(5), zeroes params+0x18 and classes the
	//  action word params+0x04: the seven action codes return
	//  *out = 1 directly. Otherwise it runs the @0x631940 pair
	//  resolve on {unset, this node} under CommonTriggerScriptNode
	//  (a zero pair[0] leaves *out = 0) and then @0x632060 on the
	//  same pair. For action 0x3D it journals _86B4B0(4), resolves
	//  params+0x14 by name under this node's scene (@0x88EB60),
	//  journals _86B4B0(5) and stores the result into params+0x18;
	//  it then bails on a saved callstack ref or a zero result.
	//  Otherwise *out = 1. *out is zeroed up front and a null
	//  thread guard is port-side (native leaves *out untouched on
	//  the callstack-ref path and dereferences unchecked).
	static void Helper_7EA930(ScriptThread* thread, int* out)
	{
		if (!out)
			return;
		*out = 0;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		auto* p = node->m_Parameters;
		node->_86B4B0(5);
		p[0x18 / 4] = 0;
		const uint32_t action = p[1];
		switch (action)
		{
		case 0x72: case 0x73: case 0x3f: case 0x44:
		case 0x43: case 0x45: case 0x68:
			*out = 1;
			return;
		}

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631940(thread, pair);
		if (pair[0] == 0)
			return;

		pair[1] = (uint32_t)(uintptr_t)node;
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Helper_632060(thread, pair);
		if (pair[0] == 0)
			return;

		if (action == 0x3d)
		{
			Node* const scene = (Node*)node->GetScene();
			node->_86B4B0(4);
			int findArgs[2] = {0, (int)p[0x14 / 4]};
			if (scene)
				scene->FindNode_Impl(findArgs);
			node->_86B4B0(5);
			p[0x18 / 4] = (uint32_t)findArgs[0];
			if (thread && thread->HasCallStackRef())
				return;
			if (findArgs[0] == 0)
				return;
		}
		*out = 1;
	}

	//  Purpose: park thread handler @0x7EAA60 (field_60; thread
	//  handler for all six methods): AdjustStackSize(2) on
	//  state 0, states 1/2 gate pop(2) with a two-slot
	//  decrement on the pop paths (add word [thread+0x34],
	//  0xFFFE), then the park epilogue (state 1, Sleeping set
	//  / SleepRealTime clear, GetSceneTime, deadline -1);
	//  default decrements twice and pops (bird_aictrl
	//  Handler_497280 precedent).
	static void Handler_7EAA60(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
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

	//  Purpose: paired state for method 0x1E7 (@0x7EAAE0,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7EAAE0(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7EAAF0,
	//  objdump): resolves this node's player target through
	//  Helper_7EA930; a nonzero result ends
	//  the state. Otherwise journals _86B4B0(0xB) clearing
	//  params+0x30, then zeroes local slot 0 unless the Cache
	//  params+0x254 node's params+0x90 word is zero AND this
	//  node IsDisabled (@0x88C8D0) reports true (the native
	//  store-0 paths), and journals _86B4B0(0xF) clearing
	//  params+0x40. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7EAAF0(ScriptThread* thread, void*)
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
		Helper_7EA930(thread, &resolved);
		if (resolved != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0xB);
		parameters[0x30 / sizeof(uint32_t)] = 0;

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
		parameters[0x40 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7EABB0,
	//  objdump): runs params+0x30/+0x18/+0x34/+0x38 nodes
	//  through ClearNodePairIfTaggedForUnload (@0x629490)
	//  under CommonScriptNode (left set as native),
	//  journaling _86B4B0(0xB/5/0xC/0xD) on this node before
	//  each store-back and bailing to the
	//  DecreaseStateMessageCount tail on a saved callstack
	//  ref after each of the first three stores. The first
	//  two steps save the original params word (native local
	//  slot scratch [ebp+4], modelled with a plain local)
	//  and clear params+0x40 (journal _86B4B0(0xF)) only
	//  when the stored-back result changed; the second step
	//  additionally requires mode params+0x04 == 0x3D. Null
	//  guards are port-side.
	static void State_7EABB0(ScriptThread* thread, void*)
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

		uint32_t saved = parameters[0x30 / sizeof(uint32_t)];
		uint32_t result = clearPair(0x30);
		node->_86B4B0(0xB);
		parameters[0x30 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result != saved)
		{
			node->_86B4B0(0xF);
			parameters[0x40 / sizeof(uint32_t)] = 0;
		}

		saved = parameters[0x18 / sizeof(uint32_t)];
		result = clearPair(0x18);
		node->_86B4B0(5);
		parameters[0x18 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result != saved &&
		    parameters[0x04 / sizeof(uint32_t)] == 0x3D)
		{
			node->_86B4B0(0xF);
			parameters[0x40 / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x34);
		node->_86B4B0(0xC);
		parameters[0x34 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x38);
		node->_86B4B0(0xD);
		parameters[0x38 / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7EAD00,
	//  objdump): when params+0x40 is still zero, resolves
	//  this node's player target through Helper_7EA930, journals _86B4B0(0xF) and stores the
	//  result into params+0x40; always ends with the
	//  DecreaseStateMessageCount tail (@0x48CD50). Null
	//  guards are port-side.
	static void State_7EAD00(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x40 / sizeof(uint32_t)] == 0)
			{
				int resolved = 0;
				Helper_7EA930(thread, &resolved);
				node->_86B4B0(0xF);
				parameters[0x40 / sizeof(uint32_t)] = (uint32_t)resolved;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: player-activation local @0x7EAD40 (locals
	//  slot0 tEntity vehicle node, slot1 tINTEGER; transition
	//  target pushed by Local_7EB840): 26-state jump-table
	//  machine (@0x7EB7CC) keyed on mode params+0x04. State 0
	//  AdjustStackSize(2) and dispatches: mode 0x68 goes to
	//  the Cache254+0x30 params+0xD4 sleep/send chunk (state
	//  1 sleep SetSleepTime(0.04f, false) @0x48F2E0 when the
	//  word is set, else send -10 to the Common
	//  params+0x84 node's params+0x68 node, gate 3 exit);
	//  modes 0x2C/0x74 run the journal-_86B4B0(0x2B) /
	//  params+0xFC chunk sending -43 {params+0x30} to the
	//  Cache258 params+0x24 node's params+0x48 node when
	//  that node exists (gate 4), then -9 {1} to the
	//  Common84 node (gate 5 exit), falling through the
	//  Cache258/Cache254+0x2C/+0x168 TriggerGlobalScript
	//  0x250 chunk (gate 6) into the Common84+0x48 final send
	//  (-20 for mode 0x2C gate 7, -24 otherwise gate 8).
	//  Other modes send one script (@0x869E60) to a Common84
	//  child node and take an exit-style gate (@0x7EB039):
	//  0x73 -5/+0x88 gate 25, 0x72 -4/+0x88 gate 24, 0x75
	//  -13/+0x6C gate 22 then -31 {params+0x30}/+0x48 gate
	//  23, 0x70 journal/FC = params+0x1C then -30
	//  {params+0x30, params+0x20 float}/+0x48 gate 21,
	//  0x45 -29 gate 20, 0x44 -28 gate 19 (both null args),
	//  0x43 -27 gate 18, 0x40 -26 gate 17 (both
	//  {params+0x30}), 0x3D TriggerGlobalScript 0x252 on the
	//  params+0x18 node gate 9 (requires params+0x30 and
	//  params+0x18 set), 0x5A zeroes slot1 and pops. Mode
	//  0x3F is the vehicle chunk: slot0 = Cache258
	//  params+0x24 node (requires the Cache254 params+0x2C
	//  node's params+0x1C == 3 and a set slot0), polls
	//  property 0xF5 (@0x86A6A0) three times adding
	//  properties 0x9F=0 / 0xA7=1 (@0x869EA0) and zeroing the
	//  front/rear point velocities (@0x4CF3C0/@0x4CF430 raw
	//  stores above), sends -18 (null) to Cache258 (gate 10)
	//  and -25 (null) to Common84+0x48 (gate 11), fires
	//  TriggerGlobalScript 0x145 on the 0x62D poll node when
	//  set (gate 12), sets property 0x677=0
	//  (CallPropertySetter @0x86A6C0) and property 0xE=0 on
	//  the 0x372 poll node, sends -7 (null) to
	//  Cache254+0x2C (gate 13), journals _86B4B0(0x4C) on it
	//  storing the Common84 node into its params+0x150,
	//  sends -8 {Common84, 0, 1.0f, 0.0f, 1.0f} to the Cache
	//  params+0x260 node's params+0x14 node (gate 14), sends
	//  -11 (null) to Cache258 (gate 15), then requires
	//  params+0x1C and a nonzero property-5 poll
	//  (@0x869E80) on slot0 before firing
	//  TriggerGlobalScript 0x236 on the repolled node
	//  (gate 16 exit). Pop exit decrements the stack size
	//  twice (add word [thread+0x34],0xFFFE) and pops;
	//  standard gates return only on pop/yield, exit gates
	//  (@0x7EB039) pop on every non-yield. Null guards on
	//  the cache/common chains are port-side.
	static void Local_7EAD40(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		auto popExit = [&]()
		{
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto doGate = [&](int gateState) -> bool
		{
			if (!thread->HasCallStackRef())
				return false;
			const int result = thread->PopFromStackAndSetCurrent(gateState);
			if (result == -1)
			{
				popExit();
				return true;
			}
			return result == 1;
		};
		auto doExitGate = [&](int gateState) -> bool
		{
			if (!thread->HasCallStackRef())
			{
				popExit();
				return true;
			}
			const int result = thread->PopFromStackAndSetCurrent(gateState);
			if (result == 1)
				return true;
			popExit();
			return true;
		};
		auto slot0Node = [&]() -> Node*
		{
			return (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(0);
		};
		auto common84 = [&]() -> Node*
		{
			return ParamNode(CommonScriptNode, 0x84);
		};
		auto common84Child = [&](int byteOffset) -> Node*
		{
			return ParamNode(common84(), byteOffset);
		};
		auto cacheChild = [&](int cacheOffset, int byteOffset) -> Node*
		{
			return ParamNode(ParamNode(CacheScriptNode, cacheOffset), byteOffset);
		};

		switch (state)
		{
		case 0: goto Body0;
		case 1:
		case 2: goto Gate2;
		case 3: goto Gate3;
		case 4: goto Gate4;
		case 5: goto Gate5;
		case 6: goto Gate6;
		case 7: goto Gate7;
		case 8: goto Gate8;
		case 9: goto Gate9;
		case 10: goto Gate10;
		case 11: goto Gate11;
		case 12: goto Gate12;
		case 13: goto Gate13;
		case 14: goto Gate14;
		case 15: goto Gate15;
		case 16: goto Gate16;
		case 17: goto Gate17;
		case 18: goto Gate18;
		case 19: goto Gate19;
		case 20: goto Gate20;
		case 21: goto Gate21;
		case 22: goto Gate22;
		case 23: goto Gate23;
		case 24: goto Gate24;
		case 25: goto Gate25;
		default: popExit(); return;
		}

	Body0:
		thread->AdjustStackSize(2);
		{
			const uint32_t mode = parameters[0x04 / sizeof(uint32_t)];
			if (mode == 0x68)
				goto Mode68;
			if (mode == 0x2C || mode == 0x74)
				goto ChunkA;
			if (mode == 0x3D)
				goto Mode3D;
			if (mode == 0x3F)
				goto Mode3F;
			if (mode == 0x40)
				goto Mode40;
			if (mode == 0x43)
				goto Mode43;
			if (mode == 0x44)
				goto Mode44;
			if (mode == 0x45)
				goto Mode45;
			if (mode == 0x5A)
				goto Mode5A;
			if (mode == 0x70)
				goto Mode70;
			if (mode == 0x75)
				goto Mode75;
			if (mode == 0x72)
				goto Mode72;
			if (mode != 0x73)
			{
				popExit();
				return;
			}
			goto Mode73;
		}

	Mode73:
		SendScript(common84Child(0x88), -5, nullptr);
		goto Gate25;

	Mode72:
		SendScript(common84Child(0x88), -4, nullptr);
		goto Gate24;

	Mode75:
		SendScript(common84Child(0x6C), -13, nullptr);
		goto Gate22;

	Gate22:
		if (doGate(22))
			return;
		goto Mode75Second;

	Mode75Second:
		{
			uint32_t arg = parameters[0x30 / sizeof(uint32_t)];
			SendScript(common84Child(0x48), -31, &arg);
		}
		goto Gate23;

	Mode70:
	{
		Node* target48 = common84Child(0x48);
		if (target48)
			target48->_86B4B0(0x2B);
		if (target48 && target48->m_Parameters)
			target48->m_Parameters[0xFC / sizeof(uint32_t)] =
				parameters[0x1C / sizeof(uint32_t)];
		const float value20 =
			*(const float*)&parameters[0x20 / sizeof(uint32_t)];
		uint32_t buf[2] = {
			parameters[0x30 / sizeof(uint32_t)],
			*(const uint32_t*)&value20,
		};
		SendScript(target48, -30, buf);
	}
		goto Gate21;

	Mode5A:
		thread->CurrentLocalSlot(1) = 0;
		popExit();
		return;

	Mode45:
		SendScript(common84Child(0x48), -29, nullptr);
		goto Gate20;

	Mode44:
		SendScript(common84Child(0x48), -28, nullptr);
		goto Gate19;

	Mode43:
	{
		uint32_t arg = parameters[0x30 / sizeof(uint32_t)];
		SendScript(common84Child(0x48), -27, &arg);
	}
		goto Gate18;

	Mode40:
	{
		uint32_t arg = parameters[0x30 / sizeof(uint32_t)];
		SendScript(common84Child(0x48), -26, &arg);
	}
		goto Gate17;

	Mode3D:
	{
		if (parameters[0x30 / sizeof(uint32_t)] == 0 ||
		    parameters[0x18 / sizeof(uint32_t)] == 0)
		{
			popExit();
			return;
		}
		uint32_t arg = parameters[0x18 / sizeof(uint32_t)];
		Node* target = (Node*)(uintptr_t)arg;
		if (target)
			target->TriggerGlobalScript(0x252, &arg);
	}
		goto Gate9;

	Mode68:
	{
		Node* cache254_30 = cacheChild(0x254, 0x30);
		const uint32_t wordD4 = (cache254_30 && cache254_30->m_Parameters)
			? cache254_30->m_Parameters[0xD4 / sizeof(uint32_t)]
			: 0;
		if (wordD4 != 0)
		{
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(0.04f, false);
			return;
		}
		SendScript(common84Child(0x68), -10, nullptr);
	}
		goto Gate3;

	ChunkA:
	{
		Node* target48 = common84Child(0x48);
		if (target48)
			target48->_86B4B0(0x2B);
		if (target48 && target48->m_Parameters)
			target48->m_Parameters[0xFC / sizeof(uint32_t)] = 0;
		if (parameters[0x30 / sizeof(uint32_t)] == 0)
		{
			popExit();
			return;
		}
		Node* cache258_24 = cacheChild(0x258, 0x24);
		if (!cache258_24)
			goto ChunkB;
		uint32_t arg = parameters[0x30 / sizeof(uint32_t)];
		SendScript(ParamNode(cache258_24, 0x48), -43, &arg);
	}
		goto Gate4;

	Gate4:
		if (doGate(4))
			return;
		goto ChunkASecond;

	ChunkASecond:
	{
		uint32_t one = 1;
		SendScript(common84(), -9, &one);
	}
		goto Gate5;

	ChunkB:
	{
		Node* cache254_2C = cacheChild(0x254, 0x2C);
		const uint32_t word168 = (cache254_2C && cache254_2C->m_Parameters)
			? cache254_2C->m_Parameters[0x168 / sizeof(uint32_t)]
			: 0;
		if (word168 == 0)
			goto ChunkC;
		Node* target58 = common84Child(0x58);
		if (target58)
			target58->TriggerGlobalScript(0x250, nullptr);
	}
		goto Gate6;

	Gate6:
		if (doGate(6))
			return;

	ChunkC:
	{
		uint32_t arg = parameters[0x30 / sizeof(uint32_t)];
		if (parameters[0x04 / sizeof(uint32_t)] == 0x2C)
		{
			SendScript(common84Child(0x48), -20, &arg);
			goto Gate7;
		}
		SendScript(common84Child(0x48), -24, &arg);
	}
		goto Gate8;

	Mode3F:
	{
		Node* cache258 = ParamNode(CacheScriptNode, 0x258);
		Node* vehicle = ParamNode(cache258, 0x24);
		thread->CurrentLocalSlot(0) = (int)(uintptr_t)vehicle;
		Node* cache254_2C = cacheChild(0x254, 0x2C);
		const int gate1C = (cache254_2C && cache254_2C->m_Parameters)
			? (int)cache254_2C->m_Parameters[0x1C / sizeof(uint32_t)]
			: 0;
		if (gate1C != 3 || !slot0Node())
		{
			popExit();
			return;
		}

		uint32_t zeroWord = 0;
		Node* frontNode = (Node*)(uintptr_t)PollWord_86A6A0(slot0Node(), 0xF5);
		AddProp_869EA0(frontNode, 0x9F, zeroWord);
		frontNode = (Node*)(uintptr_t)PollWord_86A6A0(slot0Node(), 0xF5);
		AddProp_869EA0(frontNode, 0xA7, 1);

		frontNode = (Node*)(uintptr_t)PollWord_86A6A0(slot0Node(), 0xF5);
		{
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			SetVehiclePointVelocity(frontNode, 0x298, zeroVec);
		}
		frontNode = (Node*)(uintptr_t)PollWord_86A6A0(slot0Node(), 0xF5);
		{
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			SetVehiclePointVelocity(frontNode, 0x288, zeroVec);
		}

		SendScript(cache258, -18, nullptr);
	}
		goto Gate10;

	Gate10:
		if (doGate(10))
			return;
		goto Mode3FSend25;

	Mode3FSend25:
		SendScript(common84Child(0x48), -25, nullptr);
		goto Gate11;

	Gate11:
		if (doGate(11))
			return;
		goto Mode3FPoll62D;

	Mode3FPoll62D:
	{
		const uint32_t poll62D = PollWord_86A6A0(slot0Node(), 0x62D);
		if (poll62D == 0)
			goto Mode3FPoll372;
		Node* target = (Node*)(uintptr_t)PollWord_86A6A0(slot0Node(), 0x62D);
		if (target)
			target->TriggerGlobalScript(0x145, nullptr);
	}
		goto Gate12;

	Gate12:
		if (doGate(12))
			return;

	Mode3FPoll372:
	{
		Node* node372 = (Node*)(uintptr_t)PollWord_86A6A0(slot0Node(), 0x372);
		uint32_t zeroWord = 0;
		if (node372)
			node372->CallPropertySetter(0x677, &zeroWord);
		node372 = (Node*)(uintptr_t)PollWord_86A6A0(slot0Node(), 0x372);
		AddProp_869EA0(node372, 0xE, zeroWord);
		SendScript(cacheChild(0x254, 0x2C), -7, nullptr);
	}
		goto Gate13;

	Gate13:
		if (doGate(13))
			return;
		goto Mode3FJournal;

	Mode3FJournal:
	{
		Node* target2C = cacheChild(0x254, 0x2C);
		if (target2C)
			target2C->_86B4B0(0x4C);
		Node* common84Node = common84();
		if (target2C && target2C->m_Parameters)
			target2C->m_Parameters[0x150 / sizeof(uint32_t)] =
				(uint32_t)(uintptr_t)common84Node;
		const float oneF = 1.0f;
		const float zeroF = 0.0f;
		uint32_t args5[5] = {
			(uint32_t)(uintptr_t)common84Node,
			0,
			*(const uint32_t*)&oneF,
			*(const uint32_t*)&zeroF,
			*(const uint32_t*)&oneF,
		};
		SendScript(cacheChild(0x260, 0x14), -8, args5);
	}
		goto Gate14;

	Gate14:
		if (doGate(14))
			return;
		goto Mode3FSend11;

	Mode3FSend11:
		SendScript(ParamNode(CacheScriptNode, 0x258), -11, nullptr);
		goto Gate15;

	Gate15:
		if (doGate(15))
			return;
		goto Mode3FTail;

	Mode3FTail:
	{
		if (parameters[0x1C / sizeof(uint32_t)] == 0)
		{
			popExit();
			return;
		}
		uint32_t poll5 = 0;
		PollWord_869E80(slot0Node(), 5, poll5);
		if (poll5 == 0)
		{
			popExit();
			return;
		}
		poll5 = 0;
		PollWord_869E80(slot0Node(), 5, poll5);
		Node* target = (Node*)(uintptr_t)poll5;
		if (target)
			target->TriggerGlobalScript(0x236, nullptr);
	}
		goto Gate16;

	Gate2:
		if (doGate(2))
			return;
		goto Mode68;

	Gate3:
		doExitGate(3);
		return;

	Gate5:
		doExitGate(5);
		return;

	Gate7:
		doExitGate(7);
		return;

	Gate8:
		doExitGate(8);
		return;

	Gate9:
		doExitGate(9);
		return;

	Gate16:
		doExitGate(16);
		return;

	Gate17:
		doExitGate(17);
		return;

	Gate18:
		doExitGate(18);
		return;

	Gate19:
		doExitGate(19);
		return;

	Gate20:
		doExitGate(20);
		return;

	Gate21:
		doExitGate(21);
		return;

	Gate23:
		doExitGate(23);
		return;

	Gate24:
		doExitGate(24);
		return;

	Gate25:
		doExitGate(25);
		return;
	}

	//  Purpose: player-follow local @0x7EB840 (null local;
	//  transition target of State_7EB9C0, pushed by
	//  Local_7EBA90): state 0 parks at state 1 and pushes
	//  Local_7EAD40 with this node and dummy
	//  GlobalScriptsArray[392] (native [0xA3BDC4]). States
	//  1/2 gate pop(2), probe this node through
	//  VmPair_631E90 (above, pair[0] = this node) under
	//  CommonTriggerScriptNode, and gate pop(3). Mode
	//  params+0x04 == 0x3F then sends -6 {node, 0x18, 0.2f}
	//  (@0x9B3B90) to the Cache params+0x254 node's
	//  params+0x50 node (gate 4 exit); any other mode polls
	//  property 0x5B9 (@0x86A6A0) on this node's parent under
	//  this node -- a nonzero poll journals _86B4B0(0xE) and
	//  zeroes params+0x3C -- then takes the gate-5 exit
	//  (state 5 entry). Pop exit is a plain PopFromCallstack
	//  (@0x48E470). Null guards are port-side.
	static void Local_7EB840(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		auto popExit = [&]()
		{
			thread->PopFromCallstack();
		};
		auto doGate = [&](int gateState) -> bool
		{
			if (!thread->HasCallStackRef())
				return false;
			const int result = thread->PopFromStackAndSetCurrent(gateState);
			if (result == -1)
			{
				popExit();
				return true;
			}
			return result == 1;
		};
		auto doExitGate = [&](int gateState) -> bool
		{
			if (!thread->HasCallStackRef())
			{
				popExit();
				return true;
			}
			const int result = thread->PopFromStackAndSetCurrent(gateState);
			if (result == 1)
				return true;
			popExit();
			return true;
		};

		switch (state)
		{
		case 0: goto Body0;
		case 1:
		case 2: goto Gate2;
		case 3: goto Gate3;
		case 4: goto Gate4;
		case 5: goto Gate5;
		default: popExit(); return;
		}

	Body0:
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->PushToCallStack(&Local_7EAD40, 0, node,
		                        (void*)GlobalScriptsArray[392]);
		return;

	Gate2:
		if (doGate(2))
			return;
		{
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			VmPair_631E90(thread, pair);
		}

	Gate3:
		if (doGate(3))
			return;
		if (parameters[0x04 / sizeof(uint32_t)] == 0x3F)
		{
			const float point2 = 0.2f;
			uint32_t buf[3] = {
				(uint32_t)(uintptr_t)node,
				0x18,
				*(const uint32_t*)&point2,
			};
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			SendScript(target, -6, buf);
			goto Gate4;
		}
		ScriptThread::CurrentScriptNode = node;
		if (PollWord_86A6A0(node->m_Parent, 0x5B9) != 0)
		{
			node->_86B4B0(0xE);
			parameters[0x3C / sizeof(uint32_t)] = 0;
		}
		goto Gate5;

	Gate4:
		doExitGate(4);
		return;

	Gate5:
		doExitGate(5);
		return;
	}

	//  Purpose: player-activation local @0x7EBA90 (null local;
	//  transition target installed by State_7EBBC0): state 0
	//  probes this node through VmPair_631F90 (above, pair[0] =
	//  this node) under CommonTriggerScriptNode and gates pop(1);
	//  while params+0x28 (float) > 0 it sends -6 {node, 0x13,
	//  params+0x28} (@0x869E60) to the Cache254 params+0x50
	//  node and takes the gate-2 exit, otherwise it parks at
	//  state 3 and pushes Local_7EB840 with this node and
	//  dummy GlobalScriptsArray[392] (native [0xA3BDC4]).
	//  States 3/4 take the gate-4 exit. Pop exit is a plain
	//  PopFromCallstack (@0x48E470). Null guards are
	//  port-side.
	static void Local_7EBA90(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		auto popExit = [&]()
		{
			thread->PopFromCallstack();
		};
		auto doGate = [&](int gateState) -> bool
		{
			if (!thread->HasCallStackRef())
				return false;
			const int result = thread->PopFromStackAndSetCurrent(gateState);
			if (result == -1)
			{
				popExit();
				return true;
			}
			return result == 1;
		};
		auto doExitGate = [&](int gateState) -> bool
		{
			if (!thread->HasCallStackRef())
			{
				popExit();
				return true;
			}
			const int result = thread->PopFromStackAndSetCurrent(gateState);
			if (result == 1)
				return true;
			popExit();
			return true;
		};

		switch (state)
		{
		case 0: goto Body0;
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3:
		case 4: goto Gate4;
		default: popExit(); return;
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
		{
			const float value28 =
				*(const float*)&parameters[0x28 / sizeof(uint32_t)];
			if (value28 > 0.0f)
			{
				uint32_t buf[3] = {
					(uint32_t)(uintptr_t)node,
					0x13,
					*(const uint32_t*)&value28,
				};
				Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
				SendScript(target, -6, buf);
				goto Gate2;
			}
		}
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->PushToCallStack(&Local_7EB840, 0, node,
		                        (void*)GlobalScriptsArray[392]);
		return;

	Gate2:
		doExitGate(2);
		return;

	Gate4:
		doExitGate(4);
		return;
	}

	//  Purpose: paired state for method 0x1A0 (@0x7EB9C0,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node;
	//  when args[0] == 0x13 and not disabled, installs the
	//  Handler_7EAA60 -> Local_7EB840 transition
	//  (@0x48CE10, field_4=0) on this node with the global
	//  script at GlobalScriptsArray[392] (native
	//  [0xA3BDC4]) and decreases the state message count.
	//  Otherwise polls IsDisabled again; when args[0] ==
	//  0x18 and not disabled, sends -15 (null args,
	//  @0x869E60) to the Cache params+0x254 node, then (no
	//  saved callstack ref) polls property 0x5B9 (@0x86A6A0)
	//  on this node's parent under this node -- a nonzero
	//  poll journals _86B4B0(0xE) and zeroes params+0x3C.
	//  Always ends with DecreaseStateMessageCount. Null
	//  guards are port-side.
	static void State_7EB9C0(ScriptThread* thread, void* args)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		const int* data = (const int*)args;

		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		if (node && data && data[0] == 0x13 && !disabled)
		{
			thread->StoreMethodInformation(&Handler_7EAA60, 0, &Local_7EB840,
			                               node, (Scriptbaked*)GlobalScriptsArray[392]);
			thread->DecreaseStateMessageCount();
			return;
		}

		bool disabled2 = false;
		if (node)
			node->IsDisabled(&disabled2);
		if (node && node->m_Parameters && data && data[0] == 0x18 && !disabled2)
		{
			SendScript(ParamNode(CacheScriptNode, 0x254), -15, nullptr);
			if (!thread->HasCallStackRef())
			{
				ScriptThread::CurrentScriptNode = node;
				if (PollWord_86A6A0(node->m_Parent, 0x5B9) != 0)
				{
					node->_86B4B0(0xE);
					node->m_Parameters[0x3C / sizeof(uint32_t)] = 0;
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7EBBC0,
	//  objdump): when there is no saved callstack ref,
	//  params+0x3C is zero and params+0x40 is set, installs
	//  the Handler_7EAA60 -> Local_7EBA90 transition
	//  (@0x48CE10, field_4=0) on this node with the global
	//  script at GlobalScriptsArray[392] (native
	//  [0xA3BDC4]); ends with DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7EBBC0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread &&
		    !thread->HasCallStackRef() &&
		    node->m_Parameters[0x3C / sizeof(uint32_t)] == 0 &&
		    node->m_Parameters[0x40 / sizeof(uint32_t)] != 0)
		{
			thread->StoreMethodInformation(&Handler_7EAA60, 0, &Local_7EBA90,
			                               node, (Scriptbaked*)GlobalScriptsArray[392]);
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Player", "Node", false, true);

		//  *(inst+0x60) = @0x7EAA60 (objdump @0x7EBC5B).
		inst->SetField60(&Handler_7EAA60);

		//  Member registrations in Create @0x7EBC10 (objdump,
		//  verified against the binary; 16 members).
		inst->AddMember(0x5b7, (char*)"44", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"3", 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0x8b8, nullptr, 0);
		inst->AddMember(0x8b9, nullptr, 0);
		inst->AddMember(0x8ba, (char*)"false", 0);
		inst->AddMember(0x8bb, (char*)"1.000000", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);

		//  Method registrations in Create @0x7EBC10 (objdump):
		//  0x13B (@7EAA60/@7EAAF0), 0x13C (@7EAA60/@7EABB0),
		//  0x1A0 (@7EAA60/@7EB9C0), 0x1D7 (@7EAA60/@7EAD00),
		//  0x1E7 (@7EAA60/@7EAAE0), 0x1FB (@7EAA60/@7EBBC0).
		//  All 6 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_7EAA60, &State_7EAAF0);
		inst->AddMethod(0x13c, &Handler_7EAA60, &State_7EABB0);
		inst->AddMethod(0x1a0, &Handler_7EAA60, &State_7EB9C0);
		inst->AddMethod(0x1d7, &Handler_7EAA60, &State_7EAD00);
		inst->AddMethod(0x1e7, &Handler_7EAA60, &State_7EAAE0);
		inst->AddMethod(0x1fb, &Handler_7EAA60, &State_7EBBC0);

		//  Local registrations in Create @0x7EBC10 (objdump):
		//  (@7EAA60, tINTEGER), (@7EAA60, tEntity [0xA3CEE0]),
		//  (@7EBA90, null), (@7EB840, null),
		//  (@7EAD40, tEntity), (@7EAD40, tINTEGER).
		inst->AddLocal(&Handler_7EAA60, tINTEGER);
		inst->AddLocal(&Handler_7EAA60, tEntity);
		inst->AddLocal(&Local_7EBA90, nullptr);
		inst->AddLocal(&Local_7EB840, nullptr);
		inst->AddLocal(&Local_7EAD40, tEntity);
		inst->AddLocal(&Local_7EAD40, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Player::Create();
