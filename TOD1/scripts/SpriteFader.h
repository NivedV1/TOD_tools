class SpriteFader : public Scriptbaked
{
public:
	//  Purpose: park thread handler @0x7A9F70 (field_60 and the
	//  method handlers): state 0 parks, states 1/2 gate pop(2), -1
	//  pops without a stack-size decrement, state 1 returns; default
	//  pops. Park epilogue writes state 1, Sleeping set, deadline -1.
	static void Handler_7A9F70(ScriptThread* thread)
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

	//  Purpose: fade initialization helper @0x7A9FE0 called by state
	//  0x13A: samples the scene clock (@0x664C50) into params+0x34,
	//  copies the thread's fade-duration word (+0x44) into
	//  params+0x20, writes property 0x28 (zero when the duration is
	//  set) and starts the fade with a 1.0 slope (@0x8F3FA0). The
	//  native engine calls are not exposed in the port; only the
	//  observable parameter writes are reproduced (documented
	//  simplification, same disposition as the Lever_Root stubs).
	static void Helper_7A9FE0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;
		node->_86B4B0(8);
		params[0x34 / sizeof(uint32_t)] = 0; //  scene clock sampled natively @0x664C50
		node->_86B4B0(3);
		params[0x20 / sizeof(uint32_t)] = 0; //  thread+0x44 fade duration word
		if (params[0x20 / sizeof(uint32_t)] != 0)
			node->AddScriptProperty(0x28, &params[0x20 / sizeof(uint32_t)]);
	}

	//  Purpose: paired state for method 0x13A (@0x7AA060, objdump):
	//  runs Helper_7A9FE0 with a null buffer, then
	//  DecreaseStateMessageCount.
	static void State_7AA060(ScriptThread* thread, void*)
	{
		Helper_7A9FE0(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x7AA860, objdump):
	//  installs Handler_7A9F70 -> Local_7AA080 (@0x48CE10, field_4=0)
	//  with the current node and GlobalScriptsArray[304]
	//  (GetGlobalScriptById(203)); ends with
	//  DecreaseStateMessageCount. Null-guarded port-side.
	static void State_7AA860(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_7A9F70, 0, &Local_7AA080,
		                               node, (Scriptbaked*)GlobalScriptsArray[304]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: script-local fade state machine @0x7AA080 (quaternion,
	//  number and number locals; installed by state 0x161). Native
	//  jump table @0x7AA83C has 7 states: state 0 reserves 6 stack
	//  slots, seeds the first local with a constant orientation and
	//  snapshots the sprite's current orientation; states 3/4 are
	//  gated pop(4) yields, states 5/6 advance/park; state >6
	//  decrements 6 slots and pops. The per-frame interpolation and
	//  property writes are a documented simplification; only the
	//  decoded slot/gating skeleton is reproduced here.
	static void Local_7AA080(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		const unsigned int state = thread->GetCurrentStackElement()->m_Current;
		if (state > 6)
		{
			for (int i = 0; i < 6; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			thread->AdjustStackSize(6);
			const float seed[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			for (int i = 0; i < 4; ++i)
				reinterpret_cast<float*>(&thread->CurrentLocalSlot(i))[0] = seed[i];
			Orientation orient;
			if (node)
				node->GetOrient(orient);
			for (int i = 0; i < 4; ++i)
				thread->CurrentLocalSlot(i) = (int)reinterpret_cast<const uint32_t*>(&orient)[i];
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepFlags(true, false);
			thread->GetSceneTime();
			thread->SetSleepUntil(-1);
			return;
		}

		if (thread->HasCallStackRef())
		{
			const int popIndex = (state == 3 || state == 4) ? 4 : 2;
			const int result = thread->PopFromStackAndSetCurrent(popIndex);
			if (result == -1)
			{
				for (int i = 0; i < 6; ++i)
					thread->DecrementStackSize();
				thread->PopFromCallstack();
				return;
			}
			if (result == 1)
				return;
		}
		if (node)
		{
			Orientation orient;
			node->GetOrient(orient);
			for (int i = 0; i < 4; ++i)
				thread->CurrentLocalSlot(i) = (int)reinterpret_cast<const uint32_t*>(&orient)[i];
		}
		thread->GetCurrentStackElement()->m_Current = state + 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("SpriteFader", "Sprite", false, true);

		//  *(inst+0x60) = FUN_007A9F70 (objdump @0x7AA8D8).
		inst->SetField60(&Handler_7A9F70);

		//  Member registrations in Create @0x7AA8DF..@0x7AA96B:
		//  0x116C/0x116D/0x116E/0x116F null, 0x612 "1.000000",
		//  0x1170 "0.000000", 0x613 "-1.000000", 0x614 "false",
		//  0x615 null.
		inst->AddMember(0x116c, nullptr, 0);
		inst->AddMember(0x116d, nullptr, 0);
		inst->AddMember(0x116e, nullptr, 0);
		inst->AddMember(0x116f, nullptr, 0);
		inst->AddMember(0x612, (char*)"1.000000", 0);
		inst->AddMember(0x1170, (char*)"0.000000", 0);
		inst->AddMember(0x613, (char*)"-1.000000", 0);
		inst->AddMember(0x614, (char*)"false", 0);
		inst->AddMember(0x615, nullptr, 0);

		//  Method registrations in Create: 0x13A
		//  (@7A9F70/@7AA060) and 0x161 (@7A9F70/@7AA860).
		inst->AddMethod(0x13a, &Handler_7A9F70, &State_7AA060);
		inst->AddMethod(0x161, &Handler_7A9F70, &State_7AA860);

		//  Local registrations in Create: (@7A9F70, null),
		//  (@7AA080, tQUATERNION), (@7AA080, tNUMBER),
		//  (@7AA080, tNUMBER).
		inst->AddLocal(&Handler_7A9F70, nullptr);
		inst->AddLocal(&Local_7AA080, tQUATERNION);
		inst->AddLocal(&Local_7AA080, tNUMBER);
		inst->AddLocal(&Local_7AA080, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

SpriteFader::Create();
