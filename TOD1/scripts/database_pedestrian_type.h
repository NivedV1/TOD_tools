class database_pedestrian_type : public Scriptbaked
{
public:
	//  Purpose: database_pedestrian_type native script class
	//  (ctor @0x64BDB0; parent Node; field_60 @0x64B870).
	//  A pedestrian-type data record: 39 members, 6 methods
	//  (0x13A, 0x32B, 0x32C, 0x32D, 0x541, 0x542), 3 locals
	//  (slot0 INTEGER result, slot1/slot2 NUMBER scratch),
	//  7 distinct bodies. Its pick states choose one entry
	//  word from the record's interleaved integer-id / float-
	//  weight member pairs by a weighted random draw.
	//
	//  Purpose: park thread handler for database_pedestrian_type
	//  (@0x64B870, field_60 / thread handler for all methods;
	//  objdump): state 0 AdjustStackSize(3) @48E6A0 for the three
	//  locals then parks; states 1/2 pop via @48E8F0(2) when a
	//  saved callstack ref exists (-1 release via
	//  DecrementStackSize x3 + PopFromCallstack @48E470, 1 resume
	//  return, otherwise park); any other state releases the
	//  same way. Park epilogue: state=1, Sleeping set /
	//  SleepRealTime cleared, scene time read @48CD00, sleep
	//  until -1 (database_pedestrian_group Handler_64A580 shape,
	//  sized 3).
	static void Handler_64B870(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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
					for (int i = 0; i < 3; ++i)
						thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			for (int i = 0; i < 3; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x13A (@0x64B8F0,
	//  objdump): tail DecreaseStateMessageCount only (native is
	//  a plain jmp to @48CD50 with the thread in ecx).
	//  Verified faithful: native @0x64b8f0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_64B8F0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: shared weighted-pick core of the four template
	//  pick states (@0x64B970/@0x64BA90/@0x64BBB0/@0x64BCA0;
	//  database_pedestrian_group State_64A610 shape): slot0 =
	//  defaultWord; slot1 = sum of the float weight params at
	//  weightOffsets; when the sum is > 0 ([0x9B3490]=0.0f
	//  comiss/jbe), draws tBuiltin->Rand_number (@484FA0,
	//  tBuiltin @A3B578) into a temp and scales it into slot2
	//  by min(sum,100) semantics (sum>=100 ([0x9B39C0]=100.0f):
	//  rand*sum, else rand*100); then cascades cumulative weight
	//  thresholds (w0, w0+w1, ...) selecting the paired integer
	//  word at wordOffsets[i] into slot0 when the threshold is
	//  not < slot2 (comiss/jb). Writes slot0 to *(int*)args when
	//  args is present (native stores [edi] through the args
	//  pointer on every exit) and Decreases. Node is
	//  CurrentScriptNode; params are the record's members.
	static void WeightedPick(ScriptThread* thread, void* args, const int defaultWord,
		const int* weightOffsets, const int* wordOffsets, const int count)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};

		thread->CurrentLocalSlot(0) = defaultWord;
		float sum = paramF(weightOffsets[0]);
		for (int i = 1; i < count; ++i)
			sum += paramF(weightOffsets[i]);
		slotF(1) = sum;
		if (sum > 0.0f)
		{
			float rand = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&rand);
			slotF(2) = (sum >= 100.0f) ? (sum * rand) : (rand * 100.0f);
			float threshold = 0.0f;
			for (int i = 0; i < count; ++i)
			{
				threshold += paramF(weightOffsets[i]);
				if (!(threshold < slotF(2)))
				{
					thread->CurrentLocalSlot(0) =
						(int)parameters[wordOffsets[i] / sizeof(uint32_t)];
					break;
				}
			}
		}
		if (args)
			*(int*)args = thread->CurrentLocalSlot(0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x32B (@0x64BCA0,
	//  objdump): weighted pick, default 0, weights params
	//  +0x88/+0x90/+0x98 selecting words +0x84/+0x8C/+0x94.
	static void State_64BCA0(ScriptThread* thread, void* args)
	{
		const int weights[3] = {0x88, 0x90, 0x98};
		const int words[3] = {0x84, 0x8c, 0x94};
		WeightedPick(thread, args, 0, weights, words, 3);
	}

	//  Purpose: paired state for method 0x32C (@0x64B900,
	//  objdump): two-way pick. slot0 = params+0x20 word; draws
	//  tBuiltin->Rand_number (@484FA0) scaled by 100.0f
	//  ([0x9B39C0]); when float params+0x28 is > that draw
	//  (comiss/jbe), slot0 = params+0x24 word. Writes slot0 to
	//  *(int*)args and Decreases.
	static void State_64B900(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		thread->CurrentLocalSlot(0) = (int)parameters[0x20 / sizeof(uint32_t)];
		float rand = 0.0f;
		if (tBuiltin)
			tBuiltin->Rand_number(&rand);
		const float draw = rand * 100.0f;
		const float param28 = *(float*)&parameters[0x28 / sizeof(uint32_t)];
		if (param28 > draw)
			thread->CurrentLocalSlot(0) = (int)parameters[0x24 / sizeof(uint32_t)];
		if (args)
			*(int*)args = thread->CurrentLocalSlot(0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x32D (@0x64B970,
	//  objdump): weighted pick, default 1, weights params
	//  +0x30/+0x38/+0x40/+0x48 selecting words
	//  +0x2C/+0x34/+0x3C/+0x44.
	static void State_64B970(ScriptThread* thread, void* args)
	{
		const int weights[4] = {0x30, 0x38, 0x40, 0x48};
		const int words[4] = {0x2c, 0x34, 0x3c, 0x44};
		WeightedPick(thread, args, 1, weights, words, 4);
	}

	//  Purpose: paired state for method 0x541 (@0x64BA90,
	//  objdump): weighted pick, default 7, weights params
	//  +0x50/+0x58/+0x60/+0x68 selecting words
	//  +0x4C/+0x54/+0x5C/+0x64.
	static void State_64BA90(ScriptThread* thread, void* args)
	{
		const int weights[4] = {0x50, 0x58, 0x60, 0x68};
		const int words[4] = {0x4c, 0x54, 0x5c, 0x64};
		WeightedPick(thread, args, 7, weights, words, 4);
	}

	//  Purpose: paired state for method 0x542 (@0x64BBB0,
	//  objdump): weighted pick, default 0, weights params
	//  +0x70/+0x78/+0x80 selecting words +0x6C/+0x74/+0x7C.
	static void State_64BBB0(ScriptThread* thread, void* args)
	{
		const int weights[3] = {0x70, 0x78, 0x80};
		const int words[3] = {0x6c, 0x74, 0x7c};
		WeightedPick(thread, args, 0, weights, words, 3);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_pedestrian_type", "Node", false, false);
		inst->AddMember(0xa9f, nullptr, 0);
		inst->AddMember(0xacc, nullptr, 0);
		inst->AddMember(0xacd, nullptr, 0);
		inst->AddMember(0xace, (char*)"17", 0);
		inst->AddMember(0xacf, (char*)"17", 0);
		inst->AddMember(0x1415, nullptr, 0);
		inst->AddMember(0x1416, nullptr, 0);
		inst->AddMember(0x1417, nullptr, 0);
		inst->AddMember(0x1418, nullptr, 0);
		inst->AddMember(0x1419, nullptr, 0);
		inst->AddMember(0x141a, nullptr, 0);
		inst->AddMember(0x141b, nullptr, 0);
		inst->AddMember(0x141c, nullptr, 0);
		inst->AddMember(0x141d, nullptr, 0);
		inst->AddMember(0x141e, nullptr, 0);
		inst->AddMember(0x141f, nullptr, 0);
		inst->AddMember(0x1420, (char*)"8", 0);
		inst->AddMember(0x1421, (char*)"100.000000", 0);
		inst->AddMember(0x1422, (char*)"7", 0);
		inst->AddMember(0x1423, (char*)"0.000000", 0);
		inst->AddMember(0x1424, (char*)"7", 0);
		inst->AddMember(0x1425, (char*)"0.000000", 0);
		inst->AddMember(0x1426, (char*)"7", 0);
		inst->AddMember(0x1427, (char*)"0.000000", 0);
		inst->AddMember(0x1428, (char*)"4", 0);
		inst->AddMember(0x1429, (char*)"100.000000", 0);
		inst->AddMember(0x142a, (char*)"0", 0);
		inst->AddMember(0x142b, (char*)"0.000000", 0);
		inst->AddMember(0x142c, (char*)"0", 0);
		inst->AddMember(0x142d, (char*)"0.000000", 0);
		inst->AddMember(0x142e, (char*)"4", 0);
		inst->AddMember(0x142f, (char*)"100.000000", 0);
		inst->AddMember(0x1430, (char*)"0", 0);
		inst->AddMember(0x1431, (char*)"0.000000", 0);
		inst->AddMember(0x1432, (char*)"0", 0);
		inst->AddMember(0x1433, (char*)"0.000000", 0);
		inst->AddMember(0x1434, (char*)"75.000000", 0);
		inst->AddMember(0x1435, (char*)"25.000000", 0);
		inst->AddMember(0x1436, (char*)"25.000000", 0);
		inst->SetField60(&Handler_64B870);
		inst->AddMethod(0x13a, &Handler_64B870, &State_64B8F0);
		inst->AddMethod(0x32b, &Handler_64B870, &State_64BCA0);
		inst->AddMethod(0x32c, &Handler_64B870, &State_64B900);
		inst->AddMethod(0x32d, &Handler_64B870, &State_64B970);
		inst->AddMethod(0x541, &Handler_64B870, &State_64BA90);
		inst->AddMethod(0x542, &Handler_64B870, &State_64BBB0);
		inst->AddLocal(&Handler_64B870, tINTEGER);
		inst->AddLocal(&Handler_64B870, tNUMBER);
		inst->AddLocal(&Handler_64B870, tNUMBER);
		inst->CalculateSize();
		return inst;
	};
};

database_pedestrian_type::Create();
