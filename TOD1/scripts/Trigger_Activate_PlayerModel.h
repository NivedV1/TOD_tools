class Trigger_Activate_PlayerModel : public Scriptbaked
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

	//  Purpose: shared trigger pair helper @0x631F90 (in the old
	//  RELOADED dump a SecuROM slot thunk, jmp *[0x12B0240];
	//  TOD-GOG.exe has the real body in place at 0x631F90, so it is
	//  ported here). cdecl (thread, int* slot), thread unused:
	//  slot holds a node. Sets the node's property 0x5BE to 1
	//  (@0x86A6C0), polls property 0x5B5 (@0x86A6A0) and, when the
	//  polled word is 1, reads property 0x5BF of the node+0x40
	//  (parent) object and stores it into the node's property 0x5B4.
	//  Null guards are port-side (native dereferences unchecked).
	static void VmCall_631F90(ScriptThread*, int* slot)
	{
		if (!slot)
			return;
		Node* const node = (Node*)(uintptr_t)(uint32_t)*slot;
		if (!node || !node->m_ScriptEntity)
			return;

		int one = 1;
		node->CallPropertySetter(0x5be, &one);

		int poll5b5 = 0;
		node->GetScriptEntityPropertyValue(0x5b5, (uint8_t*)&poll5b5);
		if (poll5b5 != 1)
			return;

		Node* const parent = (Node*)(uintptr_t)
			*(const uint32_t*)((const char*)node + 0x40);
		uint32_t poll5bf = 0;
		if (parent && parent->m_ScriptEntity)
			parent->GetScriptEntityPropertyValue(0x5bf, (uint8_t*)&poll5bf);
		node->CallPropertySetter(0x5b4, &poll5bf);
	}

	// Resolve the player-model action and its optional action sound during
	// scene initialization (@7EBE70 in TOD-GOG.exe). The shared trigger
	// helpers write the target and return whether the action can activate.
	static void VmCall_7EBE70(ScriptThread* thread, int* out)
	{
		if (!out)
			return;
		*out = 0;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Trigger_Activate_Prop::VmPair_631940(thread, pair);
		if (!pair[0])
			return;
		pair[1] = (uint32_t)(uintptr_t)node;
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Trigger_Activate_Prop::Helper_632060(thread, pair);
		*out = pair[0] != 0;
	}

	// Apply the cached character model and texture set to the player's
	// animation child (@7EC170), then finish the trigger's sound/AP/reactivate
	// bookkeeping (@7EC260). Runs immediately or after the action delay.
	static void VmCall_7EC260(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xE8);
		const uint32_t listWord = CacheScriptNode && CacheScriptNode->m_Parameters
			? CacheScriptNode->m_Parameters[0x420 / 4] : 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		Node* const model = listType && listType->TypeId == DataType::TYPE_LIST
			? (Node*)(uintptr_t)static_cast<ListType*>(listType)->ReadElementWord(
				listWord, (int)node->m_Parameters[0x10 / 4]) : nullptr;
		Node* const player = ParamNode(CommonScriptNode, 0x84);
		Node* const animation = ParamNode(player, 0x50);
		if (Node::IsLiveRegisteredNode(model) && Node::IsLiveRegisteredNode(animation) &&
			EntityType::IsParentOf(tCharacter, animation))
		{
			int modelArg = (int)(uintptr_t)model;
			Character* const character = static_cast<Character*>(animation);
			character->SetModelResFromModel(&modelArg);
			if (thread->HasCallStackRef())
				return;
			const int textureSet = (int)node->m_Parameters[0x14 / 4];
			if (textureSet >= 0 && (size_t)textureSet < character->GetTextureSetSize())
				character->SetActiveTextureSet(textureSet);
		}
		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Trigger_Activate_Prop::VmPair_631E90(thread, pair);
		if (thread->HasCallStackRef())
			return;
		uint32_t reactivate = 0;
		if (node->m_Parent)
			node->m_Parent->GetScriptEntityPropertyValue(0x5B9, (uint8_t*)&reactivate);
		if (reactivate)
		{
			node->_86B4B0(0xB);
			node->m_Parameters[0x30 / 4] = 0;
		}
	}

	//  Purpose: player-model fire helper @0x7EC330 (cdecl
	//  (thread, 0); called by State_7EC3D0): probes this node
	//  through VmCall_631F90 (ported above, slot preset to this
	//  node) under CommonTriggerScriptNode and bails on a saved
	//  callstack ref. When this node's params+0x1C float is
	//  positive, sends -6 with buffer {node, 0x13, params+0x1C
	//  float} (@0x869E60) to the Cache params+0x254 node's
	//  params+0x50 node and leaves CurrentScriptNode set to
	//  CommonTrigger (native); otherwise restores this node
	//  and runs the VmCall_7EC260 wake helper. Plain ret on every
	//  path (no DecreaseStateMessageCount here; the caller owns
	//  the tail). Null guards are port-side.
	static void Helper_7EC330(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;

		int slotWord = (int)(uintptr_t)node;
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmCall_631F90(thread, &slotWord);
		if (thread->HasCallStackRef())
			return;

		const float value1C = *(const float*)&params[0x1C / sizeof(uint32_t)];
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
			VmCall_7EC260(thread, 0);
		}
	}

	//  Purpose: park thread handler @0x7EBF00 (field_60; thread
	//  handler for all six methods): AdjustStackSize(1) on
	//  state 0, states 1/2 gate pop(2) with a one-slot decrement
	//  on the pop paths, then the park epilogue (state 1,
	//  Sleeping set / SleepRealTime clear, GetSceneTime,
	//  deadline -1); default pops (objdump shape identical to
	//  Trigger_Activate_Combo Handler_7DF670).
	static void Handler_7EBF00(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x7EBF80,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7EBF80(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7EBF90,
	//  objdump): probes through VmCall_7EBE70 (resolved above);
	//  a nonzero probe ends the state. Otherwise journals
	//  _86B4B0(8) clearing params+0x24, then zeroes local slot
	//  0 unless the Cache params+0x254 node's params+0x90 word
	//  is zero AND this node IsDisabled (@0x88C8D0) reports true
	//  (the native store-0 paths), and journals _86B4B0(0xC)
	//  clearing params+0x34. Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7EBF90(ScriptThread* thread, void*)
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
		VmCall_7EBE70(thread, &probeOut);
		if (probeOut != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(8);
		params[0x24 / sizeof(uint32_t)] = 0;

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

		node->_86B4B0(0xC);
		params[0x34 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7EC050,
	//  objdump): runs params+0x24/+0x28/+0x2C nodes through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode, journaling _86B4B0(8/9/0xA) on this
	//  node before each store-back and bailing to the
	//  tail on a saved callstack ref after the first two
	//  stores; a zero first result also journals _86B4B0(0xC)
	//  and clears params+0x34. Leaves CurrentScriptNode at
	//  CommonScriptNode (native). Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7EC050(ScriptThread* thread, void*)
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

		uint32_t result = clearPair(0x24);
		node->_86B4B0(8);
		params[0x24 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0xC);
			params[0x34 / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x28);
		node->_86B4B0(9);
		params[0x28 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x2C);
		node->_86B4B0(0xA);
		params[0x2C / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7EC130,
	//  objdump): when params+0x34 is zero, probes through
	//  VmCall_7EBE70 (resolved above), journals _86B4B0(0xC) and
	//  stores the probe word into params+0x34. Ends with a
	//  tail DecreaseStateMessageCount. Null guards are
	//  port-side.
	static void State_7EC130(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x34 / sizeof(uint32_t)] == 0)
			{
				int probeOut = 0;
				VmCall_7EBE70(thread, &probeOut);
				node->_86B4B0(0xC);
				params[0x34 / sizeof(uint32_t)] = (uint32_t)probeOut;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7EC2E0,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node;
	//  when args[0] == 0x13 and not disabled, restores this
	//  node as CurrentScriptNode and runs VmCall_7EC260
	//  (resolved above). Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences
	//  unchecked).
	static void State_7EC2E0(ScriptThread* thread, void* args)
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
			VmCall_7EC260(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7EC3D0,
	//  objdump): when params+0x30 is zero and params+0x34 is
	//  set, runs Helper_7EC330 (player-model fire). Ends with
	//  DecreaseStateMessageCount.
	static void State_7EC3D0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x30 / sizeof(uint32_t)] == 0 &&
			    params[0x34 / sizeof(uint32_t)] != 0)
				Helper_7EC330(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_PlayerModel", "Node", false, false);

		//  *(inst+0x60) = @0x7EBF00 (objdump @0x7EC44B).
		inst->SetField60(&Handler_7EBF00);

		//  Member registrations in Create @0x7EC400 (objdump,
		//  verified against the binary; 13 members).
		inst->AddMember(0x5b7, (char*)"55", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"0", 0);
		inst->AddMember(0x285, (char*)"0", 0);
		inst->AddMember(0x8b7, (char*)"0", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);

		//  Method registrations in Create @0x7EC400 (objdump):
		//  0x13B (@7EBF00/@7EBF90), 0x13C (@7EBF00/@7EC050),
		//  0x1A0 (@7EBF00/@7EC2E0), 0x1D7 (@7EBF00/@7EC130),
		//  0x1E7 (@7EBF00/@7EBF80), 0x1FB (@7EBF00/@7EC3D0).
		//  All 6 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_7EBF00, &State_7EBF90);
		inst->AddMethod(0x13c, &Handler_7EBF00, &State_7EC050);
		inst->AddMethod(0x1a0, &Handler_7EBF00, &State_7EC2E0);
		inst->AddMethod(0x1d7, &Handler_7EBF00, &State_7EC130);
		inst->AddMethod(0x1e7, &Handler_7EBF00, &State_7EBF80);
		inst->AddMethod(0x1fb, &Handler_7EBF00, &State_7EC3D0);

		//  Local registration in Create @0x7EC400 (objdump):
		//  (@7EBF00, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7EBF00, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_PlayerModel::Create();
