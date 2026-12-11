class trafficsystem_vehicledata : public Scriptbaked
{
public:
	//  Purpose: no-Adjust park thread handler @0x7D72C0 (objdump;
	//  field_60, and the thread handler for method 0x13C): state 0
	//  parks directly with no AdjustStackSize; states 1/2 gate
	//  pop(2), where -1 pops the callstack with no stack-size
	//  decrement and 1 returns quietly; any other state pops.
	//  Park epilogue writes state 1, Sleeping set / SleepRealTime
	//  clear, GetSceneTime, and sleep deadline -1. Null guards are
	//  port-side (global_prop_list Handler_688F40 precedent).
	static void Handler_7D72C0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13C (@0x7D7330, objdump):
	//  refreshes the params+0x24, params+0x28 and params+0x2C node
	//  words through ClearNodePairIfTaggedForUnload (@629490) under
	//  CommonScriptNode ([0xA3B590], left set as native), journals
	//  _86B4B0(8/9/0xA) on this node after each helper call and
	//  stores pair[0] back into the parameter word, bailing to the
	//  DecreaseStateMessageCount tail when a saved callstack ref
	//  appears between steps (character_sentry_ai State_5C9160
	//  clearWord precedent). Null guards are port-side.
	static void State_7D7330(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			auto refreshPair = [&](int offset, int journal) {
				uint32_t pair[2] = {0, params[offset / sizeof(uint32_t)]};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
				node->_86B4B0(journal);
				params[offset / sizeof(uint32_t)] = pair[0];
			};

			refreshPair(0x24, 8);
			if (!thread->HasCallStackRef())
			{
				refreshPair(0x28, 9);
				if (!thread->HasCallStackRef())
					refreshPair(0x2c, 0xa);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("trafficsystem_vehicledata", "NodeLogical", false, false);

		//  *(inst+0x60) = @0x7D72C0 (objdump @0x7D743B in Create
		//  @0x7D73F0). Member registrations in Create order:
		//  12 AddMember calls @48AF10 (@0x7D7442-@0x7D750A).
		inst->SetField60(&Handler_7D72C0);
		inst->AddMember(0x6ae, (char*)"0", 0);
		inst->AddMember(0x966, (char*)"0", 0);
		inst->AddMember(0x967, (char*)"0.000000", 0);
		inst->AddMember(0x6b0, (char*)"0.000000", 0);
		inst->AddMember(0x968, (char*)"1.000000", 0);
		inst->AddMember(0x648, (char*)"2", 0);
		inst->AddMember(0x7bc, (char*)"6.000000", 0);
		inst->AddMember(0x969, (char*)"0.000000", 0);
		inst->AddMember(0x96a, nullptr, 0);
		inst->AddMember(0x695, nullptr, 0);
		inst->AddMember(0x658, nullptr, 0);
		inst->AddMember(0x6b9, (char*)"false", 0);

		//  Method registration in Create @0x7D7519: 0x13C (thread
		//  handler @0x7D72C0, state @0x7D7330).
		inst->AddMethod(0x13c, &Handler_7D72C0, &State_7D7330);

		//  Local registration in Create @0x7D7525: (@0x7D72C0, null).
		inst->AddLocal(&Handler_7D72C0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

trafficsystem_vehicledata::Create();
