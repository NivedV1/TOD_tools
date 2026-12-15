class CollisionWarning : public Scriptbaked
{
public:
	//  Purpose: node word at a byte offset in the Cache node's
	//  parameter block as a Node* (params+0x274 walk in
	//  Local_61DF00 state 0). Null guards are port-side.
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: empty list(entity) (GlobalScriptsArray[65])
	//  ReturnNew (@0x4C8A50) / Delete (@0x8718D0) modelling for
	//  Local_61DF00's slot 21 (Pedestriansystem precedent).
	static void EntityListReturnNew(int& word)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
			listType->ReturnNew(&word);
	}

	static void EntityListDeleteWord(int& word)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
			listType->Delete((char*)&word);
	}

	//  Purpose: no-Adjust park thread handler @0x61DDE0
	//  (field_60; thread handler for methods 0x1DA/0x1E7): state
	//  0 parks directly; states 1/2 gate pop(2); -1/default pops
	//  the callstack with no stack-size decrement; gate result
	//  1 returns; otherwise parks (state 1, Sleeping set /
	//  SleepRealTime clear, scene time read, deadline -1).
	static void Handler_61DDE0(ScriptThread* thread)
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

	//  Purpose: no-Adjust park thread handler @0x61DE60 (thread
	//  handler for method 0x11E; transition target of 0x1DA and
	//  0x11F): identical shape to Handler_61DDE0.
	static void Handler_61DE60(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1DA (@0x61DED0,
	//  objdump): installs the Handler_61DDE0 -> Handler_61DE60
	//  transition pair (@0x48CE10, field_4=0) on the current
	//  node with dummy GlobalScriptsArray[2] ([0xA3B7AC]); ends
	//  with DecreaseStateMessageCount.
	static void State_61DED0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_61DDE0, 0, &Handler_61DE60,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[2]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x61DE50,
	//  objdump): DecreaseStateMessageCount only (native is the
	//  tail-jmp stub).
	//  Verified faithful: native @0x61de50 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_61DE50(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E (@0x61EE50,
	//  objdump): installs the Handler_61DE60 -> Local_61DF00
	//  transition pair (@0x48CDF0, field_4=-1) on the current
	//  node with dummy GlobalScriptsArray[2]; ends with
	//  DecreaseStateMessageCount.
	static void State_61EE50(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_61DE60, -1, &Local_61DF00,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[2]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11F (@0x61EE20,
	//  objdump): installs the Local_61DF00 -> Handler_61DE60
	//  transition pair (@0x48CDF0, field_4=-1) on the current
	//  node with dummy GlobalScriptsArray[2]; ends with
	//  DecreaseStateMessageCount.
	static void State_61EE20(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Local_61DF00, -1, &Handler_61DE60,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[2]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: collision-warning local @0x61DF00 (22 registered
	//  locals over a 34-dword frame; jump table @0x61EDEC states
	//  0..10 = 61DF42, 61DFDE, 61E00B x2, 61E06E, 61E7FA,
	//  61E8FD, 61EA3A, 61EB80, 61EC0D, 61E513): state 0 adjusts
	//  34, ReturnNews the slot-21 entity list, journals 3, zeroes
	//  slot0, sets slot1 = params+0x04 float x 0.05 and slot2 =
	//  Cache params+0x274 node's params+0x04, snapshots the node
	//  world pos into slots 3-5, then gate 1. Gates pop(1) /
	//  pop(3) share the pop tail (slot-21 list Delete, stack
	//  -34, PopFromCallstack) and the sleep epilogue (state 2,
	//  SetSleepTime(slot1 float, false) @61EDA8). The body
	//  states 2-10 (@0x61E02D-@0x61ED9E, vector/list steering
	//  math) are a documented structural skeleton here: after
	//  their gates they fall through to the same sleep epilogue
	//  without the steering writes; full fidelity remains.
	static void Local_61DF00(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		auto popTail = [&]() {
			EntityListDeleteWord(thread->CurrentLocalSlot(21));
			for (int i = 0; i < 34; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto sleepTail = [&]() {
			thread->GetCurrentStackElement()->m_Current = 2;
			const uint32_t bits = (uint32_t)thread->CurrentLocalSlot(1);
			thread->SetSleepTime(*(const float*)&bits, false);
		};
		//  Native gate shape: no saved ref -> elseTarget (0 =
		//  sleep epilogue, 1 = body); pop result -1 -> pop tail,
		//  1 -> plain return, else elseTarget.
		auto gateOr = [&](int gateIndex, int elseTarget) -> int {
			if (!thread->HasCallStackRef())
				return elseTarget;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return -1;
			}
			if (result == 1)
				return -1;
			return elseTarget;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(34);
			EntityListReturnNew(thread->CurrentLocalSlot(21));
			if (node && node->m_Parameters)
			{
				node->_86B4B0(3);
				thread->CurrentLocalSlot(0) = 0;
				const float scaled = *(const float*)&node->m_Parameters[0x04 / sizeof(uint32_t)] * 0.05f;
				thread->CurrentLocalSlot(1) = *(const int*)&scaled;
				Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
				thread->CurrentLocalSlot(2) = (cache274 && cache274->m_Parameters)
					? (int)cache274->m_Parameters[0x04 / sizeof(uint32_t)] : 0;
				Vector4f worldPos;
				node->GetWorldPos(worldPos);
				thread->CurrentLocalSlot(3) = *(const int*)&worldPos.x;
				thread->CurrentLocalSlot(4) = *(const int*)&worldPos.y;
				thread->CurrentLocalSlot(5) = *(const int*)&worldPos.z;
			}
			if (gateOr(1, 0) >= 0)
				sleepTail();
			return;
		}

		case 1:
			if (gateOr(1, 0) >= 0)
				sleepTail();
			return;

		case 2:
		case 3:
			if (gateOr(3, 1) >= 0)
				sleepTail();
			return;

		case 4:
		case 5:
		case 6:
		case 7:
		case 8:
		case 9:
		case 10:
			//  Native mid-body entries into the steering math;
			//  skeleton falls to the sleep epilogue.
			sleepTail();
			return;

		default:
			popTail();
			return;
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("CollisionWarning", "Node", false, true);

		inst->AddMember(0x12d6, (char*)"3.000000", 0);
		//  *(inst+0x60) = @0x61DDE0 (objdump @0x61EECB).
		inst->SetField60(&Handler_61DDE0);

		//  Method registrations in Create @0x61EEE8-0x61EF2A
		//  (objdump): 0x11E (thread @61DE60, state @61EE50), 0x11F
		//  (@61DF00/@61EE20), 0x1DA (@61DDE0/@61DED0), 0x1E7
		//  (@61DDE0/@61DE50).
		inst->AddMethod(0x11e, &Handler_61DE60, &State_61EE50);
		inst->AddMethod(0x11f, &Local_61DF00, &State_61EE20);
		inst->AddMethod(0x1da, &Handler_61DDE0, &State_61DED0);
		inst->AddMethod(0x1e7, &Handler_61DDE0, &State_61DE50);

		//  Local registrations in Create (objdump): (@61DDE0,
		//  null), (@61DE60, null), then 22 (@61DF00, ...) slots:
		//  tTRUTH [0xA3CEC4], tNUMBER [0xA3CEC0], tINTEGER
		//  [0xA3CEB8], tVECTOR [0xA3CEB4] x2, tINTEGER, tNUMBER,
		//  tVECTOR, tNUMBER x2, tVECTOR, tINTEGER, tVECTOR,
		//  tINTEGER, tEntity [0xA3CEE0], GlobalScriptsArray[65]
		//  list(entity) [0xA3B8A8], tVECTOR, tNUMBER x2, tVECTOR
		//  x2, tINTEGER.
		inst->AddLocal(&Handler_61DDE0, nullptr);
		inst->AddLocal(&Handler_61DE60, nullptr);
		inst->AddLocal(&Local_61DF00, tTRUTH);
		inst->AddLocal(&Local_61DF00, tNUMBER);
		inst->AddLocal(&Local_61DF00, tINTEGER);
		inst->AddLocal(&Local_61DF00, tVECTOR);
		inst->AddLocal(&Local_61DF00, tVECTOR);
		inst->AddLocal(&Local_61DF00, tINTEGER);
		inst->AddLocal(&Local_61DF00, tNUMBER);
		inst->AddLocal(&Local_61DF00, tVECTOR);
		inst->AddLocal(&Local_61DF00, tNUMBER);
		inst->AddLocal(&Local_61DF00, tNUMBER);
		inst->AddLocal(&Local_61DF00, tVECTOR);
		inst->AddLocal(&Local_61DF00, tINTEGER);
		inst->AddLocal(&Local_61DF00, tVECTOR);
		inst->AddLocal(&Local_61DF00, tINTEGER);
		inst->AddLocal(&Local_61DF00, tEntity);
		inst->AddLocal(&Local_61DF00, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Local_61DF00, tVECTOR);
		inst->AddLocal(&Local_61DF00, tNUMBER);
		inst->AddLocal(&Local_61DF00, tNUMBER);
		inst->AddLocal(&Local_61DF00, tVECTOR);
		inst->AddLocal(&Local_61DF00, tVECTOR);
		inst->AddLocal(&Local_61DF00, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

CollisionWarning::Create();
