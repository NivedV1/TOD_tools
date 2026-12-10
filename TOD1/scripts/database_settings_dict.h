class database_settings_dict : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the database_settings_dict
	//  data script (settings dictionary record; its paired state seeds
	//  dictionary parameters from the session region). Handler
	//  @0x650970 (field_60; thread handler for method 0x13A; objdump):
	//  no AdjustStackSize on state 0, states 1/2 pop via @48E8F0(2),
	//  no decrement on pops, park epilogue.
	static void Handler_650970(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x6509E0, objdump):
	//  polls tBuiltin->GetSessionVariableTruth("session_no_autosave")
	//  (@485350, args {out, name}); when the result is 1, journals
	//  _86B4B0(4) and zeroes params+0x24; then DecreaseStateMessageCount
	//  (regular call).
	static void State_6509E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int args[2] = {0, (int)"session_no_autosave"};
		tBuiltin->GetSessionVariableTruth((char*)args);
		if (args[0] == 1)
		{
			node->_86B4B0(4);
			node->m_Parameters[0x24 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_settings_dict", "Node", false, false);
		
		inst->AddMember(0x5a8, (char*)"2", 0);
		inst->AddMember(0x5a9, (char*)"1", 0);
		inst->AddMember(0x5aa, (char*)"true", 0);
		inst->AddMember(0x5ab, (char*)"true", 0);
		inst->AddMember(0x5ac, (char*)"true", 0);
		inst->AddMember(0x5ad, (char*)"false", 0);
		inst->AddMember(0x5ae, (char*)"false", 0);
		inst->AddMember(0x5af, (char*)"false", 0);
		inst->AddMember(0x5b0, (char*)"1", 0);
		inst->AddMember(0x5b1, (char*)"1.000000", 0);
		inst->AddMember(0x5b2, (char*)"5.000000", 0);
		inst->AddMember(0x5a6, (char*)"1.000000", 0);
		inst->AddMember(0x5a7, (char*)"1.000000", 0);
		inst->AddMember(0x5a4, (char*)"1.000000", 0);
		inst->AddMember(0x5a5, (char*)"1.000000", 0);
		inst->AddMember(0x81f, (char*)"0", 0);
		inst->AddMember(0x375, (char*)"120", 0);
		inst->AddMember(0x376, (char*)"120", 0);
		inst->AddMember(0x377, (char*)"120", 0);
		inst->AddMember(0x378, (char*)"120", 0);
		inst->AddMember(0x379, (char*)"120", 0);
		inst->AddMember(0x37a, (char*)"120", 0);
		inst->AddMember(0x37b, (char*)"120", 0);
		inst->AddMember(0x37c, (char*)"120", 0);
		inst->AddMember(0x37d, (char*)"120", 0);
		inst->AddMember(0x37e, (char*)"120", 0);
		inst->AddMember(0x37f, (char*)"120", 0);
		inst->AddMember(0x380, (char*)"120", 0);
		inst->AddMember(0x381, (char*)"120", 0);
		inst->AddMember(0x382, (char*)"120", 0);
		inst->AddMember(0x383, (char*)"120", 0);
		inst->AddMember(0x384, (char*)"120", 0);
		inst->AddMember(0x385, (char*)"120", 0);
		inst->AddMember(0x386, (char*)"120", 0);
		inst->AddMember(0x387, (char*)"120", 0);
		inst->AddMember(0x388, (char*)"120", 0);
		inst->AddMember(0x389, (char*)"120", 0);
		inst->AddMember(0x38a, (char*)"120", 0);
		inst->AddMember(0x38b, (char*)"120", 0);
		inst->AddMember(0x38c, (char*)"120", 0);
		inst->AddMember(0x38d, (char*)"120", 0);
		inst->AddMember(0x38e, (char*)"120", 0);
		inst->AddMember(0x38f, (char*)"120", 0);
		inst->AddMember(0x390, (char*)"120", 0);
		inst->AddMember(0x391, (char*)"120", 0);
		inst->AddMember(0x392, (char*)"120", 0);
		inst->AddMember(0x393, (char*)"120", 0);
		inst->AddMember(0x394, (char*)"120", 0);
		inst->AddMember(0x395, (char*)"120", 0);
		inst->AddMember(0x396, (char*)"120", 0);
		inst->AddMember(0x397, (char*)"120", 0);
		inst->AddMember(0x398, (char*)"120", 0);
		inst->AddMember(0x399, (char*)"120", 0);
		inst->AddMember(0x39a, (char*)"120", 0);
		inst->AddMember(0x39b, (char*)"120", 0);
		inst->AddMember(0x39c, (char*)"120", 0);
		inst->AddMember(0x39d, (char*)"120", 0);
		inst->AddMember(0x39e, (char*)"120", 0);
		inst->AddMember(0x39f, (char*)"120", 0);
		inst->AddMember(0x3a0, (char*)"120", 0);
		inst->AddMember(0x3a1, (char*)"120", 0);
		inst->AddMember(0x3a2, (char*)"120", 0);
		inst->AddMember(0x3a3, (char*)"120", 0);
		inst->AddMember(0x3a4, (char*)"120", 0);
		inst->AddMember(0x3a5, (char*)"120", 0);
		inst->AddMember(0x3a6, (char*)"120", 0);
		inst->AddMember(0x3a7, (char*)"120", 0);
		//  *(inst+0x60) = FUN_00650970 (objdump @0x650A30, observed).
		inst->SetField60(&Handler_650970);

		//  Method registration in @0x650A30 (observed): 0x13A (thread
		//  @650970, state @6509E0).
		inst->AddMethod(0x13a, &Handler_650970, &State_6509E0);

		//  Local registration in @0x650A30 (observed): (@650970, null).
		inst->AddLocal(&Handler_650970, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_settings_dict::Create();