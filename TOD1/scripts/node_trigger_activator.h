class node_trigger_activator : public Scriptbaked
{
public:
	//  Purpose: clear the list(entity) word at a params offset
	//  via GlobalScriptsArray[65] operation 3 (clear) with the
	//  repo pointer-array convention (bd807ca); used by
	//  Helper_792B30's prologue on params+0x24.
	static void ParamEntityListClear(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return;
		uint32_t listWord = node->m_Parameters[byteOffset / sizeof(uint32_t)];
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType && listWord)
		{
			int* pp[1] = {(int*)&listWord};
			listType->PerformOperation(3, pp);
			node->m_Parameters[byteOffset / sizeof(uint32_t)] = listWord;
		}
	}

	//  Purpose: documented no-op stub for the SecuROM VM thunk
	//  @0x7929F0 (`jmp *0x12AF82C`, called by State_792AD0 with
	//  (thread, &outWord)): the thunk body is statically
	//  non-recoverable, so it leaves the out word zeroed and
	//  State_792AD0 always takes its zero branch (Lever_Root
	//  @13126A0 stub precedent).
	static void VmCall_7929F0(ScriptThread*, int* out)
	{
		if (out)
			*out = 0;
	}

	//  Purpose: no-Adjust park thread handler @0x7928B0
	//  (field_60; thread handler for methods 0x13A/0x13B/0x13C):
	//  state 0 parks directly; states 1/2 gate pop(2); -1/default
	//  pops the callstack with no stack-size decrement; gate
	//  result 1 returns; otherwise parks (CollisionWarning
	//  Handler_61DDE0 precedent).
	static void Handler_7928B0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x13C (@0x792920,
	//  objdump): refreshes the params+0x20 and params+0x24
	//  entity lists through FilterListPairEraseTaggedForUnload
	//  (@62F310) under the Common node, journalling 7 then 8
	//  and deleting each old list (GlobalScriptsArray[65]
	//  Delete @8718D0) before storing the filtered clone; a
	//  set saved callstack ref after the first list bails to
	//  the Decrease tail. Ends with DecreaseStateMessageCount.
	static void State_792920(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			DataType* const listType = (DataType*)GlobalScriptsArray[65];

			node->_86B4B0(7);
			uint32_t pair[2] = {0, params[0x20 / sizeof(uint32_t)]};
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			node->_86B4B0(7);
			if (listType)
				listType->Delete((char*)&params[0x20 / sizeof(uint32_t)]);
			params[0x20 / sizeof(uint32_t)] = pair[0];

			if (!thread->HasCallStackRef())
			{
				node->_86B4B0(8);
				pair[0] = 0;
				pair[1] = params[0x24 / sizeof(uint32_t)];
				ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
				node->_86B4B0(8);
				if (listType)
					listType->Delete((char*)&params[0x24 / sizeof(uint32_t)]);
				params[0x24 / sizeof(uint32_t)] = pair[0];
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: trigger fire helper @0x792B30 (called by
	//  Handler_792FD0's fire paths with the handler node as
	//  current script node): journals 8 and clears the
	//  params+0x24 entity list, then collects activated nodes
	//  from the Common node's params+0xCC/+0xD8 mask words
	//  (@88D080/@88CD10/@88CD30/@88CF00 loop with saved-ref
	//  bailouts) and triggers them (TriggerGlobalScript
	//  @86A340 x5 in the tail). The collection/trigger middle
	//  is a documented structural skeleton here: the journal
	//  and the list clear are preserved, the per-node walks are
	//  not yet ported.
	static void Helper_792B30(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		node->_86B4B0(8);
		ParamEntityListClear(node, 0x24);
		(void)thread;
	}

	//  Purpose: paired state for method 0x13A (@0x792AD0,
	//  objdump): journals 0xA, sets params+0x2C = 1, runs the
	//  VM-thunked helper VmCall_7929F0 stub, and on a zero out
	//  word journals 0xA again and clears params+0x2C. Ends
	//  with DecreaseStateMessageCount.
	static void State_792AD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			node->_86B4B0(0xa);
			node->m_Parameters[0x2c / sizeof(uint32_t)] = 1;
			int out = 0;
			VmCall_7929F0(thread, &out);
			if (out == 0)
			{
				node->_86B4B0(0xa);
				node->m_Parameters[0x2c / sizeof(uint32_t)] = 0;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11F (@0x7932F0,
	//  objdump): installs the Handler_792FD0 -> Handler_7931E0
	//  transition pair (@0x48CDF0, field_4=-1) on the current
	//  node with dummy GlobalScriptsArray[246] ([0xA3BB7C]).
	//  Ends with DecreaseStateMessageCount.
	static void State_7932F0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_792FD0, -1, &Handler_7931E0,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[246]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x793320,
	//  objdump): when params+0x2C is set, installs the
	//  Handler_7928B0 -> Handler_7931E0 transition pair
	//  (@0x48CE10, field_4=0) on the current node with dummy
	//  GlobalScriptsArray[246]. Ends with
	//  DecreaseStateMessageCount.
	static void State_793320(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
			node->m_Parameters[0x2c / sizeof(uint32_t)] != 0)
		{
			thread->StoreMethodInformation(&Handler_7928B0, 0, &Handler_7931E0,
			                               node, (Scriptbaked*)GlobalScriptsArray[246]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19F on thread
	//  Handler_7931E0 (@0x7932B0, objdump): when params+0x0C is
	//  set, installs the Handler_7931E0 -> Handler_792FD0
	//  transition pair (@0x48CDF0, field_4=-1) on the current
	//  node with dummy GlobalScriptsArray[246]. Ends with
	//  DecreaseStateMessageCount.
	static void State_7932B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
			node->m_Parameters[0x0c / sizeof(uint32_t)] != 0)
		{
			thread->StoreMethodInformation(&Handler_7931E0, -1, &Handler_792FD0,
			                               node, (Scriptbaked*)GlobalScriptsArray[246]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19F on thread
	//  Handler_792FD0 (@0x7931A0, objdump): when params+0x0C is
	//  set, installs the Handler_792FD0 -> Handler_792FD0
	//  self-transition pair (@0x48CDF0, field_4=-1) on the
	//  current node with dummy GlobalScriptsArray[246]. Ends
	//  with DecreaseStateMessageCount.
	static void State_7931A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
			node->m_Parameters[0x0c / sizeof(uint32_t)] != 0)
		{
			thread->StoreMethodInformation(&Handler_792FD0, -1, &Handler_792FD0,
			                               node, (Scriptbaked*)GlobalScriptsArray[246]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: trigger timer thread handler @0x792FD0 (thread
	//  for method 0x11F and the second 0x19F; one tINTEGER
	//  local; jump table @0x793174 states 0..7 = 793000,
	//  7930E6, 79301B x2, 7930B2, 79312D, 79303E x2): state 0
	//  adjusts 1 and arms slot0 = sceneTime - (int)(params+0x18
	//  float x -1000) (or fires at once when params+0x18 <= 0);
	//  once the scene time passes slot0 it fires Helper_792B30
	//  and sleeps state 2 (gate 1, params+0x1C float) or, for
	//  the non-positive arm, gate 5 state 6. Gates pop(3)/pop(4)/
	//  pop(7) re-enter the arm/check/store loop; -1 pops the
	//  frame (stack -1). The store step installs the
	//  Handler_792FD0 -> Handler_7931E0 pair (field_4=-1,
	//  GlobalScriptsArray[246]).
	static void Handler_792FD0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int gateIndex) -> bool {
			//  True = fall through to the gate's else target.
			if (!thread->HasCallStackRef())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		auto sleepEpilogue = [&](int state) {
			thread->GetCurrentStackElement()->m_Current = state;
			const uint32_t bits = params ? params[0x1c / sizeof(uint32_t)] : 0;
			thread->SetSleepTime(*(const float*)&bits, false);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			goto BODY;

		case 1:
			if (gate(1))
				sleepEpilogue(2);
			return;

		case 2:
		case 3:
			if (gate(3))
				goto CHECK;
			return;

		case 4:
			goto STORE;

		case 5:
			if (gate(5))
				sleepEpilogue(6);
			return;

		case 6:
		case 7:
			if (gate(7))
				goto BODY;
			return;

		default:
			popTail();
			return;
		}

	BODY:
		if (!params)
			return;
		{
			const float delay = *(const float*)&params[0x18 / sizeof(uint32_t)];
			if (!(delay > 0.0f))
				goto FIRE_B;
			const int span = (int)(delay * -1000.0f);
			thread->CurrentLocalSlot(0) = thread->GetSceneTime() - span;
		}
	CHECK:
		if ((unsigned)thread->GetSceneTime() > (unsigned)thread->CurrentLocalSlot(0))
			goto FIRE_A;
	STORE:
		thread->StoreMethodInformation(&Handler_792FD0, -1, &Handler_7931E0,
		                               node, (Scriptbaked*)GlobalScriptsArray[246]);
		if (gate(4))
			goto BODY;
		return;

	FIRE_A:
		Helper_792B30(thread);
		if (gate(1))
			sleepEpilogue(2);
		return;

	FIRE_B:
		Helper_792B30(thread);
		if (gate(5))
			sleepEpilogue(6);
		return;
	}

	//  Purpose: arming thread handler @0x7931E0 (thread for the
	//  first 0x19F; jump table @0x79329C states 0..3 = 793202,
	//  793241, 793277 x2): state 0 journals 9, clears
	//  params+0x28, and when params+0x08 is set journals 1,
	//  clears params+0x08 and installs the Handler_7931E0 ->
	//  Handler_792FD0 pair (field_4=-1, GlobalScriptsArray[246]);
	//  then gate pop(1) to the sleep epilogue (state 2,
	//  SetSleepTime(-1.0f, false)). States 2/3 gate pop(3) back
	//  to the pop tail; -1/default pops without decrement.
	static void Handler_7931E0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		auto popTail = [&]() { thread->PopFromCallstack(); };
		auto sleepEpilogue = [&]() {
			thread->GetCurrentStackElement()->m_Current = 2;
			thread->SetSleepTime(-1.0f, false);
		};
		auto gate = [&](int gateIndex) -> bool {
			if (!thread->HasCallStackRef())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			if (node && params)
			{
				node->_86B4B0(9);
				params[0x28 / sizeof(uint32_t)] = 0;
				if (params[0x08 / sizeof(uint32_t)] != 0)
				{
					node->_86B4B0(1);
					params[0x08 / sizeof(uint32_t)] = 0;
					thread->StoreMethodInformation(&Handler_7931E0, -1, &Handler_792FD0,
					                               node, (Scriptbaked*)GlobalScriptsArray[246]);
				}
			}
			if (gate(1))
				sleepEpilogue();
			return;

		case 1:
			if (gate(1))
				sleepEpilogue();
			return;

		case 2:
		case 3:
			if (gate(3))
				popTail();
			return;

		default:
			popTail();
			return;
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("node_trigger_activator", "Node", false, true);

		inst->AddMember(0x12b2, (char*)"true", 0);
		inst->AddMember(0x12b3, (char*)"false", 0);
		inst->AddMember(0x12b4, (char*)"false", 0);
		inst->AddMember(0x12b5, (char*)"false", 0);
		inst->AddMember(0x12b6, (char*)"false", 0);
		inst->AddMember(0x12b7, (char*)"5.000000", 0);
		inst->AddMember(0x12b8, (char*)"0.200000", 0);
		inst->AddMember(0x12b9, nullptr, 0);
		inst->AddMember(0x12ba, nullptr, 0);
		inst->AddMember(0x12bb, (char*)"false", 0);
		inst->AddMember(0xc75, (char*)"false", 0);
		inst->AddMember(0x11a4, nullptr, 0);
		inst->AddMember(0x674, (char*)"false", 0);
		//  *(inst+0x60) = @0x7928B0 (objdump @0x7933AB).
		inst->SetField60(&Handler_7928B0);

		//  Method registrations in Create (objdump): 0x11F
		//  (thread @792FD0, state @7932F0), 0x13A (@7928B0/
		//  @792AD0), 0x13B (@7928B0/@793320), 0x13C (@7928B0/
		//  @792920), 0x19F (@7931E0/@7932B0), 0x19F (@792FD0/
		//  @7931A0).
		inst->AddMethod(0x11f, &Handler_792FD0, &State_7932F0);
		inst->AddMethod(0x13a, &Handler_7928B0, &State_792AD0);
		inst->AddMethod(0x13b, &Handler_7928B0, &State_793320);
		inst->AddMethod(0x13c, &Handler_7928B0, &State_792920);
		inst->AddMethod(0x19f, &Handler_7931E0, &State_7932B0);
		inst->AddMethod(0x19f, &Handler_792FD0, &State_7931A0);

		//  Local registrations in Create (objdump): (@7928B0,
		//  null), (@7931E0, null), (@792FD0, tINTEGER
		//  [0xA3CEB8]).
		inst->AddLocal(&Handler_7928B0, nullptr);
		inst->AddLocal(&Handler_7931E0, nullptr);
		inst->AddLocal(&Handler_792FD0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

node_trigger_activator::Create();
