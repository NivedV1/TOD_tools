class Trigger_Activate_Racing_Countdown : public Scriptbaked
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
	//  Trigger_Activate_Door PollWord_86A6A0 precedent). Null
	//  guard is port-side (native dereferences unchecked).
	static uint32_t PollWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: SecuROM VM-thunk probe @0x7ED1B0 (jmp
	//  *[0x12B0248]; body in the .securom section): invoked by
	//  State_7ED590 / State_7ED6C0 with (thread, &out); callers
	//  test/store out. Stub writes 0 to *out (documented no-op
	//  stub, Trigger_Activate_Combo VmCall_7DF450 precedent), so
	//  the 0x13B reset proceeds and 0x1D7 stores 0 pending a
	//  runtime capture.
	static void VmCall_7ED1B0(ScriptThread*, int* out)
	{
		if (out)
			*out = 0;
	}

	//  Purpose: SecuROM VM-thunk wake call @0x7ED3C0 (jmp
	//  *[0x12AF0F8]; body in the .securom section): invoked by
	//  Helper_7ED440 (delay not positive) and State_7ED810 with
	//  (thread, 0). Not statically recoverable; documented no-op
	//  stub (Lever_Root VmCall precedent).
	static void VmCall_7ED3C0(ScriptThread*, int)
	{
	}

	//  Purpose: SecuROM VM-thunk pair probe @0x631F90 (jmp
	//  *[0x12B0240]; body in the .securom section): invoked by
	//  Helper_7ED440 with (thread, &pair{0, node}) under
	//  CommonTriggerScriptNode. Behavior is not statically
	//  recoverable; derived no-op stub, pair output dead at the
	//  call site (Trigger_Activate_Door VmPair_631F90 precedent).
	static void VmPair_631F90(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: countdown-fire helper @0x7ED440 (cdecl (thread,
	//  0); called by State_7ED560 when params+0x38 is zero and
	//  params+0x3C is set): probes this node through
	//  VmPair_631F90 (stub above, pair preset {0, node}) under
	//  CommonTriggerScriptNode and bails on a saved callstack
	//  ref (thread+0x3C). When this node's params+0x24 float is
	//  positive, sends -6 with buffer {node, 0x13, params+0x24
	//  float} (@0x869E60) to the Cache params+0x254 node's
	//  params+0x50 node and leaves CurrentScriptNode set to
	//  CommonTrigger (native); otherwise restores this node and
	//  runs the VmCall_7ED3C0 wake stub. Plain ret on every path
	//  (no DecreaseStateMessageCount here; caller owns the tail).
	//  Null guards are port-side (native dereferences unchecked).
	static void Helper_7ED440(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631F90(thread, pair);
		if (thread->HasCallStackRef())
			return;

		const float value24 = *(const float*)&params[0x24 / sizeof(uint32_t)];
		if (value24 > 0.0f)
		{
			uint32_t buf[3] = {
				(uint32_t)(uintptr_t)node,
				0x13,
				*(const uint32_t*)&value24,
			};
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			SendScript(target, -6, buf);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			VmCall_7ED3C0(thread, 0);
		}
	}

	//  Purpose: raw list(entity) reads for the params+0x40 list
	//  swept by State_7ED700 (Trigger_Activate_Countdown
	//  EntityList precedent): count = [storage+8] / elemSizeDwords
	//  (Global65 type +0x24), buffer = [[storage+4]+4]. Null/empty
	//  storage reads as count 0.
	static int EntityListCount(uint32_t storageWord)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[65];
		const int elemSize = type ? *(const int*)((const char*)type + 0x24) : 0;
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0)
			return 0;
		const auto* list = (const std::vector<char>*)(uintptr_t)storageWord;
		return (int)(list->size() / ((size_t)elemSize * 4));
	}

	static uint32_t EntityListElemWord(uint32_t storageWord, int index)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[65];
		const int elemSize = type ? *(const int*)((const char*)type + 0x24) : 0;
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0 || index < 0)
			return 0;
		auto* list = (std::vector<char>*)(uintptr_t)storageWord;
		const size_t stride = (size_t)elemSize * 4;
		if (((size_t)index + 1) * stride > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * stride);
	}

	//  Purpose: park thread handler @0x7ED4E0 (field_60; thread
	//  handler for all six methods): AdjustStackSize(1) on state
	//  0, states 1/2 gate pop(2) with a one-slot decrement on the
	//  pop paths, then the park epilogue (state 1, Sleeping set /
	//  SleepRealTime clear, GetSceneTime, deadline -1); default
	//  decrements and pops (objdump shape identical to Combo
	//  Handler_7DF670).
	static void Handler_7ED4E0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1FB (@0x7ED560,
	//  objdump): when params+0x38 is zero and params+0x3C is set,
	//  runs Helper_7ED440 (countdown fire). Ends with a tail
	//  DecreaseStateMessageCount (@0x48CD50). Null guards are
	//  port-side.
	static void State_7ED560(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x38 / sizeof(uint32_t)] == 0 &&
			    params[0x3C / sizeof(uint32_t)] != 0)
				Helper_7ED440(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7ED590,
	//  objdump): probes through VmCall_7ED1B0 (stubbed above); a
	//  nonzero probe ends the state straight at the tail.
	//  Otherwise journals _86B4B0(9) clearing params+0x2C, then
	//  journals _86B4B0(0xD) clearing params+0x3C. Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7ED590(ScriptThread* thread, void*)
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
		VmCall_7ED1B0(thread, &probeOut);
		if (probeOut != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(9);
		params[0x2C / sizeof(uint32_t)] = 0;
		node->_86B4B0(0xD);
		params[0x3C / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7ED5E0,
	//  objdump): runs params+0x2C/+0x30/+0x34 nodes through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(9/0xA/0xB) on this node before each store-back and
	//  bailing to the DecreaseStateMessageCount tail on a saved
	//  callstack ref after the first two stores; a zero first
	//  result also journals _86B4B0(0xD) and clears params+0x3C.
	//  Null guards are port-side.
	static void State_7ED5E0(ScriptThread* thread, void*)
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

		uint32_t result = clearPair(0x2C);
		node->_86B4B0(9);
		params[0x2C / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0xD);
			params[0x3C / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x30);
		node->_86B4B0(0xA);
		params[0x30 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x34);
		node->_86B4B0(0xB);
		params[0x34 / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7ED6C0,
	//  objdump): when params+0x3C is zero, probes through
	//  VmCall_7ED1B0 (stubbed above), journals _86B4B0(0xD) and
	//  stores the probe word into params+0x3C. Ends with a tail
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7ED6C0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x3C / sizeof(uint32_t)] == 0)
			{
				int probeOut = 0;
				VmCall_7ED1B0(thread, &probeOut);
				node->_86B4B0(0xD);
				params[0x3C / sizeof(uint32_t)] = (uint32_t)probeOut;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x248 (@0x7ED700,
	//  objdump): polls properties 0x5BF then 0x7FD (@0x86A6A0) on
	//  this node's parent, journaling _86B4B0(0x10/0x11) before
	//  storing each poll into params+0x48/+0x4C, then journals
	//  _86B4B0(0xE) and zeroes thread local slot 0 (the sweep
	//  index, [[thread+8]+4][CurrentLocalOffset] in the native;
	//  read/written in place below). Sweeps the params+0x40
	//  list(entity) firing TriggerGlobalScript 0x1FB (args null,
	//  journal _86B4B0(0xE) per step, thread+0x3C gate exits to
	//  the tail) while the index stays within the recomputed
	//  count. Ends with DecreaseStateMessageCount. Null guards
	//  are port-side (native dereferences unchecked).
	static void State_7ED700(ScriptThread* thread, void*)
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
		Node* nodeParent = node->m_Parent;

		const uint32_t prop5BF = PollWord_86A6A0(nodeParent, 0x5BF);
		node->_86B4B0(0x10);
		params[0x48 / sizeof(uint32_t)] = prop5BF;
		const uint32_t prop7FD = PollWord_86A6A0(nodeParent, 0x7FD);
		node->_86B4B0(0x11);
		params[0x4C / sizeof(uint32_t)] = prop7FD;

		node->_86B4B0(0xE);
		int& indexSlot = thread->CurrentLocalSlot(0);
		indexSlot = 0;
		if (indexSlot > EntityListCount(params[0x40 / sizeof(uint32_t)]) - 1)
			goto DECREASE;

		for (;;)
		{
			node->_86B4B0(0xE);
			Node* element = (Node*)(uintptr_t)EntityListElemWord(
				params[0x40 / sizeof(uint32_t)], indexSlot);
			if (element)
				element->TriggerGlobalScript(0x1FB, nullptr);
			if (thread->HasCallStackRef())
				goto DECREASE;
			++indexSlot;
			node->_86B4B0(0xE);
			if (indexSlot > EntityListCount(params[0x40 / sizeof(uint32_t)]) - 1)
				break;
		}

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7ED810,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node; when
	//  args[0] == 0x13 and not disabled, restores this node as
	//  CurrentScriptNode and runs the VmCall_7ED3C0 wake stub.
	//  Ends with DecreaseStateMessageCount. Null guards are
	//  port-side (native dereferences unchecked).
	static void State_7ED810(ScriptThread* thread, void* args)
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
			VmCall_7ED3C0(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Racing_Countdown", "Node", false, false);

		//  *(inst+0x60) = @0x7ED4E0 (objdump @0x7ED8AB).
		inst->SetField60(&Handler_7ED4E0);

		//  Member registrations in Create @0x7ED860 (objdump,
		//  verified against the binary; 21 members).
		inst->AddMember(0x5b7, (char*)"23", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"0", 0);
		inst->AddMember(0x5b6, (char*)"", 0);
		inst->AddMember(0x8a8, (char*)"100", 0);
		inst->AddMember(0x8a9, (char*)"1.000000", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"1", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b8, nullptr, 0);
		inst->AddMember(0x5b9, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x7fd, nullptr, 0);
		inst->AddMember(0x8aa, nullptr, 0);
		inst->AddMember(0x8ab, nullptr, 0);
		inst->AddMember(0x8ac, nullptr, 0);

		//  Method registrations in Create @0x7ED860 (objdump):
		//  0x13B (@7ED4E0/@7ED590), 0x13C (@7ED4E0/@7ED5E0),
		//  0x1A0 (@7ED4E0/@7ED810), 0x1D7 (@7ED4E0/@7ED6C0),
		//  0x1FB (@7ED4E0/@7ED560), 0x248 (@7ED4E0/@7ED700).
		//  All 6 method registrations are ported here; there is
		//  no 0x1E7 method in this file.
		inst->AddMethod(0x13b, &Handler_7ED4E0, &State_7ED590);
		inst->AddMethod(0x13c, &Handler_7ED4E0, &State_7ED5E0);
		inst->AddMethod(0x1a0, &Handler_7ED4E0, &State_7ED810);
		inst->AddMethod(0x1d7, &Handler_7ED4E0, &State_7ED6C0);
		inst->AddMethod(0x1fb, &Handler_7ED4E0, &State_7ED560);
		inst->AddMethod(0x248, &Handler_7ED4E0, &State_7ED700);

		//  Local registration in Create (objdump @0x7EDA93):
		//  (@7ED4E0, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7ED4E0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Racing_Countdown::Create();
