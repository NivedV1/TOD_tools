class database_mission_award : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the database_mission_award
	//  data script (mission award record). Handler @0x647880
	//  (field_60; thread handler for method 0x1E7; objdump):
	//  AdjustStackSize(7) on state 0, states 1/2 pop via @48E8F0(2),
	//  stack size decremented by 7 on the pop paths, park epilogue.
	static void Handler_647880(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(7);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					for (int i = 0; i < 7; ++i)
						thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			for (int i = 0; i < 7; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x1E7 (@0x647900, objdump):
	//  tail DecreaseStateMessageCount only.
	//  Verified faithful: native @0x647900 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_647900(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_mission_award", "Node", false, false);
		
		inst->AddMember(0xb55, (char*)"true", 0);
		inst->AddMember(0xb43, nullptr, 0);
		inst->AddMember(0xea6, nullptr, 0);
		inst->AddMember(0x1044, nullptr, 0);
		inst->AddMember(0xb56, nullptr, 0);
		inst->AddMember(0x1046, nullptr, 0);
		inst->AddMember(0x1053, (char*)"0", 0);
		inst->AddMember(0xb5b, nullptr, 0);
		inst->AddMember(0xb58, (char*)"1", 0);
		inst->AddMember(0xb5f, nullptr, 0);
		inst->AddMember(0xb63, nullptr, 0);
		inst->AddMember(0xb64, nullptr, 0);
		inst->AddMember(0xb57, nullptr, 0);
		inst->AddMember(0x1042, nullptr, 0);
		inst->AddMember(0x1041, (char*)"1", 0);
		inst->AddMember(0xb45, (char*)"0", 0);
		inst->AddMember(0x105d, (char*)"0", 0);
		inst->AddMember(0x1040, nullptr, 0);
		inst->AddMember(0x103f, (char*)"1", 0);
		inst->AddMember(0xb46, (char*)"0", 0);
		inst->AddMember(0x103e, nullptr, 0);
		inst->AddMember(0x103d, (char*)"1", 0);
		inst->AddMember(0xb47, (char*)"0", 0);
		inst->AddMember(0xb5d, (char*)"false", 0);
		inst->AddMember(0xb69, nullptr, 0);
		inst->AddMember(0xb65, nullptr, 0);
		inst->AddMember(0xb59, (char*)"-1", 0);
		inst->AddMember(0xa3e, (char*)"false", 0);
		inst->AddMember(0x1468, (char*)"true", 0);
		inst->AddMember(0xb44, (char*)"1", 0);
		inst->AddMember(0xd12, nullptr, 0);
		inst->AddMember(0xd13, nullptr, 0);
		inst->AddMember(0xd14, nullptr, 0);
		inst->AddMember(0xd0f, nullptr, 0);
		inst->AddMember(0xd0e, nullptr, 0);
		inst->AddMember(0xd11, nullptr, 0);
		inst->AddMember(0xd10, nullptr, 0);
		//  *(inst+0x60) = FUN_00647880 (objdump @0x647910, observed).
		inst->SetField60(&Handler_647880);

		//  Method registration in @0x647910 (observed): 0x1E7 (thread
		//  @647880, state @647900).
		inst->AddMethod(0x1e7, &Handler_647880, &State_647900);

		//  Local registrations in @0x647910 (observed): (@647880,
		//  tEntity) x7 (DAT_00A3CEE0 = tEntity).
		inst->AddLocal(&Handler_647880, tEntity);
		inst->AddLocal(&Handler_647880, tEntity);
		inst->AddLocal(&Handler_647880, tEntity);
		inst->AddLocal(&Handler_647880, tEntity);
		inst->AddLocal(&Handler_647880, tEntity);
		inst->AddLocal(&Handler_647880, tEntity);
		inst->AddLocal(&Handler_647880, tEntity);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_mission_award::Create();