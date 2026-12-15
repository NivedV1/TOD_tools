class database_pedestrian_group : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the database_pedestrian_group
	//  data script (pedestrian group record; its 0x32A state picks a
	//  weighted member). Handler @0x64A580 (field_60; thread handler
	//  for methods 0x13A/0x32A; objdump): AdjustStackSize(3) on state
	//  0, states 1/2 pop via @48E8F0(2), stack decremented by 3 on
	//  pops, park epilogue.
	static void Handler_64A580(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(3);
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

	//  Purpose: paired state for method 0x13A (@0x64A600, objdump):
	//  tail DecreaseStateMessageCount only.
	//  Verified faithful: native @0x64a600 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_64A600(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x32A (@0x64A610, objdump):
	//  weighted member pick. slot0 = 52; slot1 = sum of float params
	//  +0x10/+0x18/+0x20/+0x28/+0x30/+0x38; when the sum is > 0, draws
	//  tBuiltin->Rand_number (@484FA0) into slot2 scaled by
	//  min(sum, 100.0f) ([0x9B39C0] compare: sum*rand when sum>=100,
	//  rand*100 otherwise); then cascades cumulative thresholds
	//  (params+0x10, +0x18, +0x20, +0x30, +0x38 -- note +0x28 is in the
	//  total but not a threshold) selecting params words
	//  +0x0C/+0x14/+0x1C/+0x2C/+0x34 into slot0 (threshold >= slot2,
	//  comiss jb semantics). Ends DecreaseStateMessageCount.
	static void State_64A610(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};

		thread->CurrentLocalSlot(0) = 0x34;
		float sum = paramF(0x10);
		sum += paramF(0x18);
		sum += paramF(0x20);
		sum += paramF(0x28);
		sum += paramF(0x30);
		sum += paramF(0x38);
		slotF(1) = sum;
		if (sum > 0.0f)
		{
			float rand = 0.0f;
			tBuiltin->Rand_number(&rand);
			slotF(2) = (sum >= 100.0f) ? (sum * rand) : (rand * 100.0f);
			const float thresholds[5] = {paramF(0x10),
			                             paramF(0x10) + paramF(0x18),
			                             paramF(0x10) + paramF(0x18) + paramF(0x20),
			                             paramF(0x10) + paramF(0x18) + paramF(0x20) + paramF(0x30),
			                             paramF(0x10) + paramF(0x18) + paramF(0x20) + paramF(0x30) + paramF(0x38)};
			const int words[5] = {0x0C, 0x14, 0x1C, 0x2C, 0x34};
			for (int i = 0; i < 5; ++i)
			{
				if (!(thresholds[i] < slotF(2)))
				{
					thread->CurrentLocalSlot(0) = (int)parameters[words[i] / sizeof(uint32_t)];
					break;
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_pedestrian_group", "Node", false, false);
		
		inst->AddMember(0xa9f, nullptr, 0);
		inst->AddMember(0x2ab, (char*)"3", 0);
		inst->AddMember(0x1437, (char*)"52", 0);
		inst->AddMember(0x1419, (char*)"0.000000", 0);
		inst->AddMember(0x1438, (char*)"52", 0);
		inst->AddMember(0x141b, (char*)"0.000000", 0);
		inst->AddMember(0x1439, (char*)"52", 0);
		inst->AddMember(0x141d, (char*)"0.000000", 0);
		inst->AddMember(0x143a, (char*)"52", 0);
		inst->AddMember(0x141f, (char*)"0.000000", 0);
		inst->AddMember(0x143b, (char*)"52", 0);
		inst->AddMember(0x143c, (char*)"0.000000", 0);
		inst->AddMember(0x143d, (char*)"52", 0);
		inst->AddMember(0x143e, (char*)"0.000000", 0);
		//  *(inst+0x60) = FUN_0064A580 (objdump @0x64A7A2, observed).
		inst->SetField60(&Handler_64A580);

		//  Method registrations in @0x64A7A2 (observed): 0x13A (thread
		//  @64A580, state @64A600), 0x32A (thread @64A580, state @64A610).
		inst->AddMethod(0x13a, &Handler_64A580, &State_64A600);
		inst->AddMethod(0x32a, &Handler_64A580, &State_64A610);

		//  Local registrations in @0x64A7A2 (observed): (@64A580,
		//  tINTEGER) (DAT_00A3CEB8), (@64A580, tNUMBER) x2
		//  (DAT_00A3CEC0).
		inst->AddLocal(&Handler_64A580, tINTEGER);
		inst->AddLocal(&Handler_64A580, tNUMBER);
		inst->AddLocal(&Handler_64A580, tNUMBER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_pedestrian_group::Create();