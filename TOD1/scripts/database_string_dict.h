class database_string_dict : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the database_string_dict data
	//  script (string dictionary record; its paired state seeds the
	//  dictionary parameters). Handler @0x651510 (field_60; thread
	//  handler for method 0x13A; REA observed FUN_00651510): no
	//  AdjustStackSize on state 0, states 1/2 pop via @48E8F0(2),
	//  no decrement on pops, park epilogue.
	static void Handler_651510(ScriptThread* thread)
	{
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

	//  Purpose: paired state for method 0x13A (@0x651580, objdump):
	//  seeds dictionary parameters -- _86B4B0(0xB), _86B4B0(0x33) +
	//  params+0x40 = 68, _86B4B0(0x34) + params+0xE0 = 13,
	//  params+0xE4 = 14; then tBuiltin->GetRegion (@485620 via
	//  [0xA3B578]) result selects params+0x2C = 6 (result 0) or 85
	//  (nonzero) under _86B4B0(6), then DecreaseStateMessageCount.
	static void State_651580(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(0xB);
		node->_86B4B0(0x33);
		parameters[0x40 / sizeof(uint32_t)] = 0x44;
		node->_86B4B0(0x34);
		parameters[0xE0 / sizeof(uint32_t)] = 0xD;
		parameters[0xE4 / sizeof(uint32_t)] = 0xE;

		int region = 0;
		tBuiltin->GetRegion(&region);
		node->_86B4B0(6);
		parameters[0x2C / sizeof(uint32_t)] = (region == 0) ? 6 : 0x55;
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_string_dict", "Node", false, false);

		//  *(inst+0x60) = FUN_00651510 (REA @0x651610, observed).
		inst->SetField60(&Handler_651510);

		inst->AddMember(0x1399, (char*)"0", 0);
		inst->AddMember(0x139a, (char*)"0", 0);
		inst->AddMember(0x7ae, (char*)"0", 0);
		inst->AddMember(0x139b, (char*)"0", 0);
		inst->AddMember(0x139c, (char*)"0", 0);
		inst->AddMember(0x139d, (char*)"0", 0);
		inst->AddMember(0x11ba, (char*)"0", 0);
		inst->AddMember(0xdc7, (char*)"0", 0);
		inst->AddMember(0xe54, (char*)"0", 0);
		inst->AddMember(0xe53, (char*)"0", 0);
		inst->AddMember(0x139e, (char*)"0", 0);
		inst->AddMember(0xe47, (char*)"68", 0);
		inst->AddMember(0x103b, (char*)"0", 0);
		inst->AddMember(0x103c, (char*)"0", 0);
		inst->AddMember(0x105a, (char*)"0", 0);
		inst->AddMember(0x105c, (char*)"0", 0);
		inst->AddMember(0x139f, (char*)"33", 0);
		inst->AddMember(0x13a0, (char*)"0", 0);
		inst->AddMember(0xeb4, (char*)"0", 0);
		inst->AddMember(0xea3, (char*)"0", 0);
		inst->AddMember(0xea7, (char*)"0", 0);
		inst->AddMember(0xea9, (char*)"0", 0);
		inst->AddMember(0x13a1, (char*)"0", 0);
		inst->AddMember(0x13a2, (char*)"0", 0);
		inst->AddMember(0x105f, (char*)"0", 0);
		inst->AddMember(0x13a3, (char*)"0", 0);
		inst->AddMember(0x104c, (char*)"0", 0);
		inst->AddMember(0x13a4, (char*)"0", 0);
		inst->AddMember(0xebf, (char*)"0", 0);
		inst->AddMember(0x1045, (char*)"0", 0);
		inst->AddMember(0x13a5, (char*)"0", 0);
		inst->AddMember(0x1060, (char*)"0", 0);
		inst->AddMember(0x13a6, (char*)"0", 0);
		inst->AddMember(0xbf8, (char*)"0", 0);
		inst->AddMember(0xcb6, (char*)"0", 0);
		inst->AddMember(0x13a7, (char*)"0", 0);
		inst->AddMember(0x13a8, (char*)"0", 0);
		inst->AddMember(0xeb0, (char*)"0", 0);
		inst->AddMember(0xeb5, (char*)"0", 0);
		inst->AddMember(0x13a9, (char*)"0", 0);
		inst->AddMember(0x13aa, (char*)"0", 0);
		inst->AddMember(0x104f, (char*)"0", 0);
		inst->AddMember(0x1050, (char*)"0", 0);
		inst->AddMember(0x1051, (char*)"0", 0);
		inst->AddMember(0x1052, (char*)"0", 0);
		inst->AddMember(0xeac, (char*)"0", 0);
		inst->AddMember(0x13ab, (char*)"0", 0);
		inst->AddMember(0x13ac, (char*)"0", 0);
		inst->AddMember(0xc51, (char*)"0", 0);
		inst->AddMember(0xc52, (char*)"0", 0);
		inst->AddMember(0xec0, (char*)"0", 0);
		inst->AddMember(0xcc3, (char*)"0", 0);
		inst->AddMember(0xcc4, (char*)"0", 0);
		inst->AddMember(0x1043, (char*)"0", 0);
		inst->AddMember(0xeb2, (char*)"0", 0);
		inst->AddMember(0x13ad, (char*)"0", 0);
		inst->AddMember(0x13ae, (char*)"0", 0);
		inst->AddMember(0x13af, (char*)"0", 0);
		inst->AddMember(0x13b0, (char*)"0", 0);
		inst->AddMember(0x105e, (char*)"0", 0);
		inst->AddMember(0x1047, (char*)"0", 0);
		inst->AddMember(0x13b1, (char*)"0", 0);
		inst->AddMember(0x104d, (char*)"0", 0);
		inst->AddMember(0x104e, (char*)"0", 0);
		inst->AddMember(0x13b2, (char*)"0", 0);
		inst->AddMember(0x13b3, (char*)"0", 0);
		inst->AddMember(0xf3d, (char*)"0", 0);
		inst->AddMember(0xf3e, (char*)"0", 0);
		inst->AddMember(0x13b4, (char*)"0", 0);
		inst->AddMember(0x13b5, (char*)"0", 0);

		//  Method registration in @0x651610 (observed): 0x13A (thread
		//  @651510, state @651580).
		inst->AddMethod(0x13a, &Handler_651510, &State_651580);

		//  Local registration in @0x651610 (observed): (@651510, null).
		inst->AddLocal(&Handler_651510, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

database_string_dict::Create();
