//  Demo_Node — ported from TOD-GOG.exe (native ctor @0x668790,
//  parent "Node", 35 members, 7 methods, 6 locals, 9 distinct bodies).
//
//  Demo trigger node: Handler_668630 (field_60) parks the thread
//  with four locals (tINTEGER, two tEntity, and a
//  GlobalScriptsArray[216] list(integer)) — state 0 ReturnNews the
//  list slot (@0x4C8A50) — and Deletes it (@0x8718D0) on the release
//  paths. Handler_668750 is the two-truth local that adjusts by two
//  and releases. All seven paired states are plain
//  DecreaseStateMessageCount thunks.
class Demo_Node : public Scriptbaked
{
public:
	//  Purpose: field_60 / shared park handler @0x668630 (objdump):
	//  state 0 adjusts by four locals and ReturnNews local slot 3
	//  (GlobalScriptsArray[216] @0xA3BB04, ListType::ReturnNew
	//  @0x4C8A50) then parks; states 1/2 pop(2) when a saved
	//  callstack ref exists (-1 Deletes slot 3 (@0x8718D0), drops
	//  four stack words and releases; 1 returns; else parks); any
	//  other state Deletes slot 3, drops four words and releases.
	//  Park: current = 1, Sleeping set / SleepRealTime cleared,
	//  scene time read (dead bit-25 guard), sleep deadline -1.
	static void Handler_668630(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

		auto releaseSlot3 = [&]()
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[216];
			if (listType)
				listType->Delete((char*)&thread->CurrentLocalSlot(3));
			for (int i = 0; i < 4; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(4);
			{
				DataType* const listType = (DataType*)GlobalScriptsArray[216];
				if (listType)
					listType->ReturnNew(&thread->CurrentLocalSlot(3));
			}
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					releaseSlot3();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			releaseSlot3();
			return;
		}

		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: two-truth local handler @0x668750 (method 0x285
	//  thread handler; objdump): state 0 adjusts by two locals
	//  (tTRUTH x2); every path then drops two stack words and pops
	//  the callstack (PopFromCallstack @0x48E470).
	static void Handler_668750(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		if (thread->GetCurrentStackElement()->m_Current == 0)
			thread->AdjustStackSize(2);
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x1E7 (@0x6686F0, objdump):
	//  plain DecreaseStateMessageCount (@0x48CD50 tail jmp) on the
	//  thread.
	//  Verified faithful: native @0x6686f0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_6686F0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x459 (@0x668710, objdump):
	//  plain DecreaseStateMessageCount (@0x48CD50 tail jmp) on the
	//  thread.
	//  Verified faithful: native @0x668710 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_668710(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x536 (@0x668740, objdump):
	//  plain DecreaseStateMessageCount (@0x48CD50 tail jmp) on the
	//  thread.
	//  Verified faithful: native @0x668740 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_668740(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x537 (@0x668700, objdump):
	//  plain DecreaseStateMessageCount (@0x48CD50 tail jmp) on the
	//  thread.
	//  Verified faithful: native @0x668700 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_668700(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x538 (@0x668720, objdump):
	//  plain DecreaseStateMessageCount (@0x48CD50 tail jmp) on the
	//  thread.
	//  Verified faithful: native @0x668720 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_668720(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x539 (@0x668730, objdump):
	//  plain DecreaseStateMessageCount (@0x48CD50 tail jmp) on the
	//  thread.
	//  Verified faithful: native @0x668730 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_668730(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x285 (@0x668780, objdump):
	//  plain DecreaseStateMessageCount (@0x48CD50 tail jmp) on the
	//  thread.
	//  Verified faithful: native @0x668780 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_668780(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Demo_Node", "Node", false, true);
		inst->AddMember(0x1331, nullptr, 0);
		inst->AddMember(0x1332, nullptr, 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x1333, nullptr, 0);
		inst->AddMember(0x1334, nullptr, 0);
		inst->AddMember(0x9b, nullptr, 0);
		inst->AddMember(0x1335, (char*)"0", 0);
		inst->AddMember(0x1336, (char*)"false", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x1337, (char*)"0", 0);
		inst->AddMember(0xe3f, nullptr, 0);
		inst->AddMember(0x1338, nullptr, 0);
		inst->AddMember(0xa3, nullptr, 0);
		inst->AddMember(0xe44, nullptr, 0);
		inst->AddMember(0xe43, nullptr, 0);
		inst->AddMember(0x1339, nullptr, 0);
		inst->AddMember(0x133a, nullptr, 0);
		inst->AddMember(0x133b, nullptr, 0);
		inst->AddMember(0x133c, nullptr, 0);
		inst->AddMember(0x5b9, nullptr, 0);
		inst->AddMember(0x3a8, nullptr, 0);
		inst->AddMember(0x3a9, nullptr, 0);
		inst->AddMember(0x3ad, nullptr, 0);
		inst->AddMember(0x3ae, nullptr, 0);
		inst->AddMember(0x133d, (char*)"0.100000", 0);
		inst->AddMember(0x133e, (char*)"0.100000", 0);
		inst->AddMember(0x10e, (char*)"0.100000", 0);
		inst->AddMember(0x133f, nullptr, 0);
		inst->AddMember(0x1340, nullptr, 0);
		inst->AddMember(0x1341, nullptr, 0);
		inst->AddMember(0x1342, (char*)"0", 0);
		inst->AddMember(0x1343, nullptr, 0);
		inst->AddMember(0x1344, nullptr, 0);
		inst->AddMember(0xb31, nullptr, 0);
		inst->AddMember(0x1345, nullptr, 0);
		inst->SetField60(&Handler_668630);
		inst->AddMethod(0x1e7, &Handler_668630, &State_6686F0);
		inst->AddMethod(0x285, &Handler_668750, &State_668780);
		inst->AddMethod(0x459, &Handler_668630, &State_668710);
		inst->AddMethod(0x536, &Handler_668630, &State_668740);
		inst->AddMethod(0x537, &Handler_668630, &State_668700);
		inst->AddMethod(0x538, &Handler_668630, &State_668720);
		inst->AddMethod(0x539, &Handler_668630, &State_668730);
		inst->AddLocal(&Handler_668630, tINTEGER);
		inst->AddLocal(&Handler_668630, tEntity);
		inst->AddLocal(&Handler_668630, tEntity);
		inst->AddLocal(&Handler_668630, (DataType*)GlobalScriptsArray[216]);
		inst->AddLocal(&Handler_668750, tTRUTH);
		inst->AddLocal(&Handler_668750, tTRUTH);
		inst->CalculateSize();
		return inst;
	};
};

Demo_Node::Create();
