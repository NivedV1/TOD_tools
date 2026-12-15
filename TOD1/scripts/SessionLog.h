class SessionLog : public Scriptbaked
{
public:
	//  Purpose: model native ReleaseMemory (@0x4778D0, cdecl
	//  (ptr, 0, 0)) freeing an owned tSTRING slot copy when the
	//  thread handler pops its frame (master_mission_ctrl
	//  ReleaseStringWord_4778D0 precedent; the slot is zeroed
	//  port-side, native leaves the dead frame word untouched).
	static void ReleaseStringWord(uint32_t& word)
	{
		if (word)
		{
			delete[] (char*)(uintptr_t)word;
			word = 0;
		}
	}

	//  Purpose: Adjust(13) park thread handler @0x7A7DE0
	//  (field_60; thread handler for all 19 methods; 13 locals:
	//  tINTEGER, tSTRING, tINTEGER, tNUMBER, tINTEGER,
	//  tINTEGER, tSTRING, tINTEGER, tINTEGER, tSTRING,
	//  tSTRING, tSTRING, tSTRING): state 0 adjusts 13, zeroes
	//  the six tSTRING slots (1, 6, 9, 10, 11, 12) and parks;
	//  states 1/2 gate pop(2); the pop tail releases the six
	//  owned string slots, gives back 13 and pops the
	//  callstack. Park epilogue as in Handler_7AC850
	//  (target_ctrl.h precedent).
	static void Handler_7A7DE0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		auto popTail = [&]() {
			static const int stringSlots[6] = {1, 6, 9, 10, 11, 12};
			for (int i = 0; i < 6; ++i)
				ReleaseStringWord((uint32_t&)thread->CurrentLocalSlot(stringSlots[i]));
			for (int i = 0; i < 13; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(13);
			for (int i = 0; i < 6; ++i)
			{
				static const int stringSlots[6] = {1, 6, 9, 10, 11, 12};
				thread->CurrentLocalSlot(stringSlots[i]) = 0;
			}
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

	//  Purpose: paired state for method 0x80 (@0x7a7f00, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a7f00 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A7F00(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x34c (@0x7a7f20, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a7f20 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A7F20(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x34d (@0x7a7fe0, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a7fe0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A7FE0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x34f (@0x7a7f10, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a7f10 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A7F10(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3dc (@0x7a7f50, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a7f50 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A7F50(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4f8 (@0x7a7ef0, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a7ef0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A7EF0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4f9 (@0x7a7ee0, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a7ee0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A7EE0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4fa (@0x7a7f30, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a7f30 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A7F30(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4fb (@0x7a7f40, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a7f40 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A7F40(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4fc (@0x7a7f60, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a7f60 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A7F60(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4fd (@0x7a7f70, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a7f70 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A7F70(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4fe (@0x7a7f80, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a7f80 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A7F80(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4ff (@0x7a7f90, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a7f90 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A7F90(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x500 (@0x7a7fa0, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a7fa0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A7FA0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x501 (@0x7a7fb0, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a7fb0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A7FB0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x502 (@0x7a7fc0, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a7fc0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A7FC0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x503 (@0x7a7fd0, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a7fd0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A7FD0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x504 (@0x7a7ff0, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a7ff0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A7FF0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x505 (@0x7a8000, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x7a8000 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7A8000(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("SessionLog", "Node", false, false);

		inst->AddMember(0x1171, (char*)"Session1", 0);
		inst->AddMember(0x1172, (char*)"1000", 0);
		inst->AddMember(0x1173, nullptr, 0);
		inst->AddMember(0x1174, nullptr, 0);
		inst->AddMember(0x1175, (char*)"0", 0);
		inst->AddMember(0x1176, (char*)"false", 0);
		inst->AddMember(0x1177, nullptr, 0);
		inst->AddMember(0x1178, nullptr, 0);
		inst->AddMember(0x1179, (char*)"false", 0);
		inst->AddMember(0x117a, nullptr, 0);
		inst->AddMember(0x117b, (char*)"false", 0);
		inst->AddMember(0x117c, (char*)"0", 0);
		inst->AddMember(0x117d, (char*)"0", 0);
		inst->AddMember(0x117e, (char*)"0", 0);
		inst->AddMember(0x117f, (char*)"0", 0);
		inst->AddMember(0x1180, (char*)"0", 0);
		inst->AddMember(0x1181, (char*)"0", 0);
		inst->AddMember(0x1182, (char*)"0", 0);
		inst->AddMember(0x1183, (char*)"0", 0);
		inst->AddMember(0x1184, nullptr, 0);
		inst->AddMember(0x1185, nullptr, 0);
		inst->AddMember(0x1186, nullptr, 0);
		inst->AddMember(0x1187, nullptr, 0);
		inst->AddMember(0x1188, nullptr, 0);
		inst->AddMember(0x1189, nullptr, 0);
		inst->AddMember(0x118a, nullptr, 0);
		inst->AddMember(0x118b, nullptr, 0);
		inst->AddMember(0x118c, (char*)"-1", 0);
		inst->AddMember(0x118d, nullptr, 0);
		inst->AddMember(0x118e, nullptr, 0);
		inst->AddMember(0x118f, nullptr, 0);
		inst->AddMember(0x1190, nullptr, 0);
		inst->AddMember(0x1191, nullptr, 0);
		inst->AddMember(0x1192, nullptr, 0);
		inst->AddMember(0x1193, nullptr, 0);
		inst->AddMember(0x1194, nullptr, 0);
		inst->AddMember(0x1195, nullptr, 0);
		inst->AddMember(0x1196, nullptr, 0);
		inst->AddMember(0x1197, nullptr, 0);
		inst->AddMember(0x1198, nullptr, 0);
		inst->AddMember(0x1199, nullptr, 0);
		inst->AddMember(0x119a, nullptr, 0);
		inst->AddMember(0x119b, nullptr, 0);
		inst->AddMember(0x119c, nullptr, 0);
		inst->AddMember(0x119d, nullptr, 0);
		inst->AddMember(0x119e, nullptr, 0);
		inst->AddMember(0x119f, nullptr, 0);
		inst->AddMember(0x11a0, nullptr, 0);
		//  *(inst+0x60) = @0x7A7DE0 (objdump in Create @0x7A80xx).
		inst->SetField60(&Handler_7A7DE0);

		//  Method registrations in Create (objdump): all on
		//  thread @7A7DE0 — 0x80 (@0x7a7f00), 0x34c (@0x7a7f20), 0x34d (@0x7a7fe0), 0x34f (@0x7a7f10), 0x3dc (@0x7a7f50), 0x4f8 (@0x7a7ef0), 0x4f9 (@0x7a7ee0), 0x4fa (@0x7a7f30), 0x4fb (@0x7a7f40), 0x4fc (@0x7a7f60), 0x4fd (@0x7a7f70), 0x4fe (@0x7a7f80), 0x4ff (@0x7a7f90), 0x500 (@0x7a7fa0), 0x501 (@0x7a7fb0), 0x502 (@0x7a7fc0), 0x503 (@0x7a7fd0), 0x504 (@0x7a7ff0), 0x505 (@0x7a8000).
		inst->AddMethod(0x80, &Handler_7A7DE0, &State_7A7F00);
		inst->AddMethod(0x34c, &Handler_7A7DE0, &State_7A7F20);
		inst->AddMethod(0x34d, &Handler_7A7DE0, &State_7A7FE0);
		inst->AddMethod(0x34f, &Handler_7A7DE0, &State_7A7F10);
		inst->AddMethod(0x3dc, &Handler_7A7DE0, &State_7A7F50);
		inst->AddMethod(0x4f8, &Handler_7A7DE0, &State_7A7EF0);
		inst->AddMethod(0x4f9, &Handler_7A7DE0, &State_7A7EE0);
		inst->AddMethod(0x4fa, &Handler_7A7DE0, &State_7A7F30);
		inst->AddMethod(0x4fb, &Handler_7A7DE0, &State_7A7F40);
		inst->AddMethod(0x4fc, &Handler_7A7DE0, &State_7A7F60);
		inst->AddMethod(0x4fd, &Handler_7A7DE0, &State_7A7F70);
		inst->AddMethod(0x4fe, &Handler_7A7DE0, &State_7A7F80);
		inst->AddMethod(0x4ff, &Handler_7A7DE0, &State_7A7F90);
		inst->AddMethod(0x500, &Handler_7A7DE0, &State_7A7FA0);
		inst->AddMethod(0x501, &Handler_7A7DE0, &State_7A7FB0);
		inst->AddMethod(0x502, &Handler_7A7DE0, &State_7A7FC0);
		inst->AddMethod(0x503, &Handler_7A7DE0, &State_7A7FD0);
		inst->AddMethod(0x504, &Handler_7A7DE0, &State_7A7FF0);
		inst->AddMethod(0x505, &Handler_7A7DE0, &State_7A8000);

		//  Local registrations in Create (objdump): thirteen
		//  (@7A7DE0, ...) slots: tINTEGER [0xA3CEB8], tSTRING
		//  [0xA3CEB0], tINTEGER, tNUMBER [0xA3CEC0], tINTEGER,
		//  tINTEGER, tSTRING, tINTEGER, tINTEGER, tSTRING x4.
		inst->AddLocal(&Handler_7A7DE0, tINTEGER);
		inst->AddLocal(&Handler_7A7DE0, tSTRING);
		inst->AddLocal(&Handler_7A7DE0, tINTEGER);
		inst->AddLocal(&Handler_7A7DE0, tNUMBER);
		inst->AddLocal(&Handler_7A7DE0, tINTEGER);
		inst->AddLocal(&Handler_7A7DE0, tINTEGER);
		inst->AddLocal(&Handler_7A7DE0, tSTRING);
		inst->AddLocal(&Handler_7A7DE0, tINTEGER);
		inst->AddLocal(&Handler_7A7DE0, tINTEGER);
		inst->AddLocal(&Handler_7A7DE0, tSTRING);
		inst->AddLocal(&Handler_7A7DE0, tSTRING);
		inst->AddLocal(&Handler_7A7DE0, tSTRING);
		inst->AddLocal(&Handler_7A7DE0, tSTRING);

		inst->CalculateSize();

		return inst;
	};
};

SessionLog::Create();
