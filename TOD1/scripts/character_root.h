class character_root : public Scriptbaked
{
public:
	//  Purpose: main character thread handler @0x5C3060 (field_60;
	//  thread handler for methods 0x13A/0x13C/0x161/0x1D7/0x1DA/
	//  0x1E7/0x2C7/0x34A/0x42F). Objump @0x5C3060: state 0 adjusts
	//  the stack by 3 (@48E6A0) and falls into the common park
	//  tail (state=1, sleep flags, scene-time read, sleep-until
	//  -1); states 1/2 gate pop(2) (@48E8F0): -1 pops the
	//  callstack with stack-size -= 3, 1 returns; any other state
	//  pops the same way. The full native body past the park tail
	//  (character update logic) is not yet ported; this park
	//  shape preserves thread lifetime/dispatch so the player
	//  character carries a live script thread (previously no
	//  methods were registered and m_ScriptData stayed null).
	static void Handler_5C3060(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(3);
			//  Persistence: _48A1B0 detaches a fresh thread whose
			//  callstack holds only the field_60 entry
			//  (RunRestAndReset on size<=1); native handlers push
			//  sub-handler entries here. Park on a pushed second
			//  entry for this handler so the thread stays live
			//  for later method dispatch (existing-thread path
			//  matches entries by handler pointer).
			thread->PushToCallStack(&Handler_5C3060, 0, ScriptThread::CurrentScriptNode, nullptr);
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
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: secondary character thread handler @0x5C3DB0
	//  (thread handler for methods 0xD7/0x164/0x167/0x168/0x1CE/
	//  0x278/0x2E7/0x2ED/0x30D/0x31F/0x324/0x32F/0x339/0x36C).
	//  Objump @0x5C3DB0: 29-state dispatcher; state 0 adjusts the
	//  stack by 0x19 (@48E6A0). Full body not yet ported; park
	//  shape with the same frame size so dispatch/thread
	//  lifetime match native registration.
	static void Handler_5C3DB0(ScriptThread* thread)
	{
		auto popTail = [&]() {
			for (int i = 0; i < 0x19; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(0x19);
			//  Persistence: see Handler_5C3060 state 0.
			thread->PushToCallStack(&Handler_5C3DB0, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			popTail();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: shared paired-state stub for character_root
	//  methods. Native per-method states @0x5C3670/@0x5C30E0/
	//  @0x5C84F0/@0x5C32A0/@0x5C87B0/@0x5C3210/@0x5C3610/
	//  @0x5C32E0/@0x5C3640 (handler 5C3060) and @0x5C4F40/
	//  @0x5C88F0/@0x5C8870/@0x5C4EA0/@0x5C53B0/@0x5C4F20/
	//  @0x5C7C00/@0x5C7E00/@0x5C4F00/@0x5C7C70/@0x5C7B90/
	//  @0x5C4EE0/@0x5C7D30/@0x5C76F0 (handler 5C3DB0) are not yet
	//  ported; the stub preserves the Decrease tail so dispatch
	//  creates the thread and installs the park handlers above.
	//
	//  TODO: 39 native state bodies remain unported (7 for handler
	//  0x5C3060, 14 for 0x5C3DB0, plus their shared helpers). This
	//  marker was re-added 2026-12-13: the original "unported 23
	//  method handler(s)" entry was deleted by commit 75bd8e2 when the
	//  *registration* landed (23 methods / 18 locals / field_60 from
	//  the native ctor @5C8D6D-@5C90B2), which made the remaining
	//  bodies invisible to marker scans. Registration != implementation.
	//  All entries above are plaintext-portable; the 2026-12-12 census
	//  found 0 SecuROM thunks across all 6,026 handler references.
	//  Porting these is what lets PlayerCharacter get a live script
	//  thread after the 0x1D7 broadcast (see PROGRESS.md 2026-12-13).
	static void State_Stub(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_root", "NodeSpatial", false, true);
		
		inst->AddMember(0x373, nullptr, 0);
		inst->AddMember(0x36e, (char*)"6", 0);
		inst->AddMember(0x2a8, nullptr, 0);
		inst->AddMember(0x15c4, (char*)"false", 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x616, nullptr, 0);
		inst->AddMember(0x625, nullptr, 0);
		inst->AddMember(0xad9, nullptr, 0);
		inst->AddMember(0x638, (char*)"0", 0);
		inst->AddMember(0x15c5, (char*)"true", 0);
		inst->AddMember(0x154f, nullptr, 0);
		inst->AddMember(0x62a, (char*)"1", 0);
		inst->AddMember(0x62b, (char*)"0", 0);
		inst->AddMember(0x15c6, (char*)"0.000000", 0);
		inst->AddMember(0xf5, nullptr, 0);
		inst->AddMember(0x6c1, nullptr, 0);
		inst->AddMember(0x69f, nullptr, 0);
		inst->AddMember(0x62c, nullptr, 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0xa27, nullptr, 0);
		inst->AddMember(0x623, nullptr, 0);
		inst->AddMember(0xad5, nullptr, 0);
		inst->AddMember(0x698, nullptr, 0);
		inst->AddMember(0x6be, nullptr, 0);
		inst->AddMember(0x62d, nullptr, 0);
		inst->AddMember(0x7ad, nullptr, 0);
		inst->AddMember(0x9e2, nullptr, 0);
		inst->AddMember(0xadb, nullptr, 0);
		inst->AddMember(0x1306, nullptr, 0);
		inst->AddMember(0x5bd, nullptr, 0);
		inst->AddMember(0x6ac, nullptr, 0);
		inst->AddMember(0x8d2, nullptr, 0);
		inst->AddMember(0xad4, nullptr, 0);
		inst->AddMember(0x15c7, nullptr, 0);
		inst->AddMember(0x15c8, nullptr, 0);
		inst->AddMember(0x6b7, nullptr, 0);
		inst->AddMember(0x75c, nullptr, 0);
		inst->AddMember(0xd50, nullptr, 0);
		inst->AddMember(0x15c9, nullptr, 0);
		inst->AddMember(0x2c2, nullptr, 0);
		inst->AddMember(0x15ca, (char*)"100.000000", 0);
		inst->AddMember(0x779, nullptr, 0);
		inst->AddMember(0xae7, nullptr, 0);
		inst->AddMember(0x15cb, nullptr, 0);
		inst->AddMember(0xa3d, (char*)"-1", 0);
		inst->AddMember(0x639, nullptr, 0);
		inst->AddMember(0x15cc, (char*)"false", 0);
		inst->AddMember(0x15cd, nullptr, 0);
		inst->AddMember(0xa3c, nullptr, 0);
		inst->AddMember(0xa70, nullptr, 0);
		inst->AddMember(0x15ce, (char*)"0", 0);
		inst->AddMember(0x15cf, nullptr, 0);
		inst->AddMember(0x15d0, nullptr, 0);
		inst->AddMember(0x15d1, nullptr, 0);
		inst->AddMember(0x15d2, (char*)"true", 0);
		inst->AddMember(0x15d3, nullptr, 0);
		inst->AddMember(0xada, (char*)"0.000000", 0);
		inst->AddMember(0x154a, (char*)"0.000000", 0);
		inst->AddMember(0xf6, (char*)"true", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0x15d4, (char*)"false", 0);
		inst->AddMember(0x15d5, (char*)"0", 0);
		//  field_60 = Handler_5C3060 (@5C8958 store observed).
		inst->SetField60(&Handler_5C3060);

		//  Method registration (@0x5C8D6D-@0x5C8F62, objdump
		//  census 2026-12-13): (id, handler, native state).
		inst->AddMethod(0xD7, &Handler_5C3DB0, &State_Stub);
		inst->AddMethod(0x13A, &Handler_5C3060, &State_Stub);
		inst->AddMethod(0x13C, &Handler_5C3060, &State_Stub);
		inst->AddMethod(0x161, &Handler_5C3060, &State_Stub);
		inst->AddMethod(0x164, &Handler_5C3DB0, &State_Stub);
		inst->AddMethod(0x167, &Handler_5C3DB0, &State_Stub);
		inst->AddMethod(0x168, &Handler_5C3DB0, &State_Stub);
		inst->AddMethod(0x1CE, &Handler_5C3DB0, &State_Stub);
		inst->AddMethod(0x1D7, &Handler_5C3060, &State_Stub);
		inst->AddMethod(0x1DA, &Handler_5C3060, &State_Stub);
		inst->AddMethod(0x1E7, &Handler_5C3060, &State_Stub);
		inst->AddMethod(0x278, &Handler_5C3DB0, &State_Stub);
		inst->AddMethod(0x2C7, &Handler_5C3060, &State_Stub);
		inst->AddMethod(0x2E7, &Handler_5C3DB0, &State_Stub);
		inst->AddMethod(0x2ED, &Handler_5C3DB0, &State_Stub);
		inst->AddMethod(0x30D, &Handler_5C3DB0, &State_Stub);
		inst->AddMethod(0x31F, &Handler_5C3DB0, &State_Stub);
		inst->AddMethod(0x324, &Handler_5C3DB0, &State_Stub);
		inst->AddMethod(0x32F, &Handler_5C3DB0, &State_Stub);
		inst->AddMethod(0x339, &Handler_5C3DB0, &State_Stub);
		inst->AddMethod(0x34A, &Handler_5C3060, &State_Stub);
		inst->AddMethod(0x36C, &Handler_5C3DB0, &State_Stub);
		inst->AddMethod(0x42F, &Handler_5C3060, &State_Stub);

		//  Local registration (@0x5C8F67-@0x5C90B2, objdump
		//  census 2026-12-13; globals: A3CEE0=tEntity,
		//  A3CEB8=tINTEGER, A3CEC0=tNUMBER, A3CEC4=tTRUTH,
		//  A3CEB4=tVECTOR, A3CE98=tQUATERNION).
		inst->AddLocal(&Handler_5C3060, tEntity);
		inst->AddLocal(&Handler_5C3060, tINTEGER);
		inst->AddLocal(&Handler_5C3060, tEntity);
		inst->AddLocal(&Handler_5C3DB0, tINTEGER);
		inst->AddLocal(&Handler_5C3DB0, tINTEGER);
		inst->AddLocal(&Handler_5C3DB0, tTRUTH);
		inst->AddLocal(&Handler_5C3DB0, tEntity);
		inst->AddLocal(&Handler_5C3DB0, tVECTOR);
		inst->AddLocal(&Handler_5C3DB0, tQUATERNION);
		inst->AddLocal(&Handler_5C3DB0, tEntity);
		inst->AddLocal(&Handler_5C3DB0, tQUATERNION);
		inst->AddLocal(&Handler_5C3DB0, tVECTOR);
		inst->AddLocal(&Handler_5C3DB0, tINTEGER);
		inst->AddLocal(&Handler_5C3DB0, tNUMBER);
		inst->AddLocal(&Handler_5C3DB0, tINTEGER);
		inst->AddLocal(&Handler_5C3DB0, tTRUTH);
		inst->AddLocal(&Handler_5C3DB0, tNUMBER);
		inst->AddLocal(&Handler_5C3DB0, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

character_root::Create();