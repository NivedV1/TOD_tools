class Trigger_Activate_Color : public Scriptbaked
{
public:
	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (bird_root SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: SecuROM slot thunk @0x7DEC10 (jmp *[0x12AF0D0] in
	//  the binary): paired-word resolve helper called by the
	//  0x13B/0x1D7 states with (thread, &pair). Body is not
	//  statically recoverable; documented no-op stub (Lever_Root
	//  VmCall precedent), so the pair word keeps its caller-set
	//  value here where native would have written it.
	static void Thunk_7DEC10(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: SecuROM slot thunk @0x7DEEB0 (jmp *[0x12AF798]):
	//  called by Helper_7DEF30 on the <= 0.0 branch and by the
	//  0x1A0 state; documented no-op stub (Lever_Root precedent).
	static void Thunk_7DEEB0(ScriptThread*, int)
	{
	}

	//  Purpose: SecuROM slot thunk @0x631F90 (jmp *[0x12B0240]):
	//  paired-word resolve helper called by Helper_7DEF30 under
	//  CommonTriggerScriptNode; documented no-op stub
	//  (Lever_Root precedent), pair word unchanged.
	static void Thunk_631F90(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: script-local resolve/send helper @0x7DEF30
	//  (cdecl (thread, 0); called by State_7DF050): swaps
	//  CurrentScriptNode to CommonTriggerScriptNode, runs the
	//  @631F90 thunk stub on a {node} pair (pair[1] = current
	//  node), bails to the return when the thread has a saved
	//  callstack ref (leaving CurrentScriptNode swapped, as
	//  native), else compares params+0x30 (float) with 0.0
	//  ([0x9B3490]): greater sends script -10 to the
	//  CacheScriptNode params+0x254 node's params+0x50 node
	//  with buf {current node, 0x13, params+0x30 float};
	//  not greater calls the @7DEEB0 thunk stub. Both paths
	//  restore CurrentScriptNode.
	static void Helper_7DEF30(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Thunk_631F90(thread, pair);

		if (thread->HasCallStackRef())
			return;

		const float value30 = *(const float*)&params[0x30 / sizeof(uint32_t)];
		if (value30 > 0.0f)
		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			uint32_t buf[3] = {(uint32_t)(uintptr_t)node, 0x13, *(const uint32_t*)&value30};
			ScriptThread::CurrentScriptNode = node;
			SendScript(target, -10, buf);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			Thunk_7DEEB0(thread, 0);
		}
	}

	//  Purpose: park thread handler @0x7DEFD0 (field_60; thread
	//  handler for methods 0x13B/0x13C/0x1A0/0x1D7/0x1E7/0x1FB):
	//  AdjustStackSize(1) on state 0, states 1/2 gate pop(2)
	//  with a one-slot decrement on the pop paths, then the
	//  park epilogue (state 1, Sleeping set / SleepRealTime
	//  clear, GetSceneTime, deadline -1); default pops.
	static void Handler_7DEFD0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13B (@0x7DF090,
	//  objdump): runs the @7DEC10 thunk stub on a pair seeded
	//  from local slot 0 (thread slot words untouched by the
	//  stub); when pair[0] is nonzero it only decreases the
	//  state message count. Otherwise journals _86B4B0(9) on
	//  the current node and zeroes params+0x38; when the
	//  CacheScriptNode params+0x254 node's params+0x90 word is
	//  zero, polls IsDisabled (@88C8D0) on the current node
	//  into the pair word and zeroes local slot 0 when that
	//  poll reads zero; always then journals _86B4B0(0xD) and
	//  zeroes params+0x48. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7DF090(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		uint32_t pair[2] = {(uint32_t)thread->CurrentLocalSlot(0), 0};
		Thunk_7DEC10(thread, pair);
		if (pair[0] != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(9);
		params[0x38 / sizeof(uint32_t)] = 0;

		if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) == 0)
		{
			int disabled = 0;
			node->IsDisabled((bool*)&disabled);
			if (disabled == 0)
				thread->CurrentLocalSlot(0) = 0;
		}

		node->_86B4B0(13);
		params[0x48 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7DF150,
	//  objdump): resolves params+0x38 through the
	//  ClearNodePairIfTaggedForUnload helper (@629490) under
	//  CommonScriptNode (left set as native), journals
	//  _86B4B0(9), stores the resolved word back, and when the
	//  thread has no saved callstack ref and the resolved word
	//  is zero, journals _86B4B0(0xD) and zeroes params+0x48.
	//  Ends with DecreaseStateMessageCount.
	static void State_7DF150(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		uint32_t pair[2] = {0, params[0x38 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);

		node->_86B4B0(9);
		const uint32_t resolved = pair[0];
		params[0x38 / sizeof(uint32_t)] = resolved;

		if (!thread->HasCallStackRef() && resolved == 0)
		{
			node->_86B4B0(13);
			params[0x48 / sizeof(uint32_t)] = 0;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7DF200,
	//  objdump): polls IsDisabled (@88C8D0) on the current node
	//  into a local word; when the first args word equals
	//  0x13 and the poll reads zero, clears the Sleeping flag
	//  (thread flags bit 24) and sets the frame-wait deadline
	//  (thread+0x30) to -1. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences unchecked).
	static void State_7DF200(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread)
			return;
		if (node && args && *(const int*)args == 0x13)
		{
			int disabled = 0;
			node->IsDisabled((bool*)&disabled);
			if (disabled == 0)
				thread->ClearSleepingAndFrameWait();
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7DF1C0,
	//  objdump): when params+0x48 is zero, runs the @7DEC10
	//  thunk stub into a local word, journals _86B4B0(0xD) on
	//  the current node and stores the word into params+0x48.
	//  Ends with DecreaseStateMessageCount (tail jump).
	static void State_7DF1C0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		if (params[0x48 / sizeof(uint32_t)] == 0)
		{
			uint32_t local = 0;
			Thunk_7DEC10(thread, &local);
			node->_86B4B0(13);
			params[0x48 / sizeof(uint32_t)] = local;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7DF080,
	//  objdump): bare tail jump to DecreaseStateMessageCount.
	static void State_7DF080(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7DF050,
	//  objdump): when params+0x44 is zero and params+0x48 is
	//  nonzero, runs Helper_7DEF30 (the send helper above).
	//  Ends with DecreaseStateMessageCount (tail jump).
	static void State_7DF050(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread)
			return;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x44 / sizeof(uint32_t)] == 0 &&
		    node->m_Parameters[0x48 / sizeof(uint32_t)] != 0)
		{
			Helper_7DEF30(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Color", "Node", false, false);

		//  *(inst+0x60) = @0x7DEFD0 (objdump @0x7DF29B).
		inst->SetField60(&Handler_7DEFD0);

		inst->AddMember(0x837, (char*)"102", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x922, (char*)"-1.000000 -1.000000 -1.000000", 0);
		inst->AddMember(0x923, (char*)"-1.000000 -1.000000 -1.000000", 0);
		inst->AddMember(0x8e0, (char*)"-1.000000", 0);
		inst->AddMember(0x5b7, (char*)"102", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b5, nullptr, 0);

		//  Method registrations in Create @0x7DF250 (objdump):
		//  0x13B (thread @7DEFD0, state @7DF090), 0x13C
		//  (@7DEFD0/@7DF150), 0x1A0 (@7DEFD0/@7DF200), 0x1D7
		//  (@7DEFD0/@7DF1C0), 0x1E7 (@7DEFD0/@7DF080), 0x1FB
		//  (@7DEFD0/@7DF050). All 6 method registrations are
		//  ported here.
		inst->AddMethod(0x13b, &Handler_7DEFD0, &State_7DF090);
		inst->AddMethod(0x13c, &Handler_7DEFD0, &State_7DF150);
		inst->AddMethod(0x1a0, &Handler_7DEFD0, &State_7DF200);
		inst->AddMethod(0x1d7, &Handler_7DEFD0, &State_7DF1C0);
		inst->AddMethod(0x1e7, &Handler_7DEFD0, &State_7DF080);
		inst->AddMethod(0x1fb, &Handler_7DEFD0, &State_7DF050);

		//  Local registrations in Create (objdump @0x7DF423):
		//  (@7DEFD0, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7DEFD0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Color::Create();
