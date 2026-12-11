class TraficLight_Blocker : public Scriptbaked
{
public:
	//  Purpose: no-Adjust park thread handler @0x7D7540 (objdump;
	//  field_60, and the thread handler for method 0x161): state 0
	//  parks directly with no AdjustStackSize; states 1/2 gate
	//  pop(2), where -1 pops the callstack with no stack-size
	//  decrement and 1 returns quietly; any other state pops.
	//  Park epilogue writes state 1, Sleeping set / SleepRealTime
	//  clear, GetSceneTime, and sleep deadline -1. Null guards are
	//  port-side (global_prop_list Handler_688F40 precedent).
	static void Handler_7D7540(ScriptThread* thread)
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

	//  Purpose: script-local transition handler @0x7D75B0 (objdump;
	//  two tNUMBER locals, slots 0/1): a slow sweep that repeatedly
	//  triggers script 0x31 on this node while slot 1 has not been
	//  reached by slot 0 (advanced 0.2 per iteration). State 0
	//  AdjustStackSize(2)s and seeds slot 0 = -0.5 * property 0xF1
	//  (polled via @86A6A0 from the params+0x8 node, constants
	//  [0x9B37C8]=0.5 / [0x9B3364]=-1.0) and slot 1 = 0.5 * property
	//  0xF1; states 2/3 gate pop(3) into the sweep, state 1 enters
	//  at the pop(1) gate after the trigger, and any other state
	//  exits via the two-slot decrement + pop. Each sweep step
	//  re-reads the world position twice (@88CA80), shifts x by
	//  slot 0 on both copies and y by -10.0 ([0x9B3BA8]) on the
	//  first and +20.0 ([0x9B3BA0]) on the second, then runs
	//  TriggerScript(0x31, 0x31, buf) (@86A2B0) on this node with
	//  buf = {a.x, a.y, a.z, b.x, b.y, b.z, 1, 1} (integer words).
	//  The compare is the native comiss/jbe (slot 1 <= slot 0, or
	//  unordered, finishes), written here as !(slot1 > slot0).
	//  Finishing re-seeds slot 0 from property 0xF1, writes state
	//  2, and frame-waits the epilogue; a gate result of -1 takes
	//  the decrement-and-pop exit and 1 returns quietly. Null
	//  guards are port-side.
	static void Local_7D75B0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto pollF1 = [&]() -> float
		{
			float value = 0.0f;
			Node* const propNode = (Node*)(uintptr_t)parameters[0x8 / sizeof(uint32_t)];
			if (propNode)
				propNode->GetScriptEntityPropertyValue(0xf1, (uint8_t*)&value);
			return value;
		};
		int result = 0;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(2);
			slotF(0) = pollF1() * 0.5f * -1.0f;
			slotF(1) = pollF1() * 0.5f;
			break;

		case 1:
			goto GATE1;

		case 2:
		case 3:
			if (thread->HasCallStackRef())
			{
				result = thread->PopFromStackAndSetCurrent(3);
				if (result == -1)
					goto POP_EXIT;
				if (result == 1)
					return;
			}
			break;

		default:
			goto POP_EXIT;
		}

	MAIN_CHECK:
		if (!(slotF(1) > slotF(0)))
			goto DONE;
		{
			Vector4f posA;
			node->GetWorldPos(posA);
			const float ax = posA.x + slotF(0);
			const float ay = posA.y - 10.0f;
			const float az = posA.z;
			Vector4f posB;
			node->GetWorldPos(posB);
			const float bx = posB.x + slotF(0);
			const float by = posB.y + 20.0f;
			const float bz = posB.z;
			uint32_t buf[8] = {*(uint32_t*)&ax, *(uint32_t*)&ay, *(uint32_t*)&az,
			                   *(uint32_t*)&bx, *(uint32_t*)&by, *(uint32_t*)&bz, 1, 1};
			node->TriggerScript(0x31, 0x31, (const uint8_t*)buf);
		}

	GATE1:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		slotF(0) = slotF(0) + 0.2f;
		goto MAIN_CHECK;

	DONE:
		slotF(0) = pollF1() * 0.5f * -1.0f;
		thread->GetCurrentStackElement()->m_Current = 2;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}
	//  Purpose: paired state for method 0x161 (@0x7D7A00, objdump):
	//  journals _86B4B0(1) on this node, stores this node into
	//  params+0x8 (the node Local_7D75B0 polls property 0xF1 from),
	//  and installs the Handler_7D7540 -> Local_7D75B0 transition
	//  pair (@48CE10, field_4=0) on this node with dummy
	//  GlobalScriptsArray[102] ([0xA3B93C]). Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7D7A00(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(1);
			node->m_Parameters[0x8 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)node;
			thread->StoreMethodInformation(&Handler_7D7540, 0, &Local_7D75B0,
			                               node, (Scriptbaked*)GlobalScriptsArray[102]);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("TraficLight_Blocker", "Node", false, true);

		//  *(inst+0x60) = @0x7D7540 (objdump @0x7D7A88 in Create
		//  @0x7D7A40). Member registrations in Create order:
		//  2 AddMember calls @48AF10 (@0x7D7A8F/@0x7D7A9F), both
		//  with a null default.
		inst->SetField60(&Handler_7D7540);
		inst->AddMember(0x115e, nullptr, 0);
		inst->AddMember(0x115f, nullptr, 0);

		//  Method registration in Create @0x7D7AA4: 0x161 (thread
		//  handler @0x7D7540, state @0x7D7A00).
		inst->AddMethod(0x161, &Handler_7D7540, &State_7D7A00);

		//  Local registrations in Create: (@0x7D7540, null),
		//  (@0x7D75B0, tNUMBER [0xA3CEC0]) twice
		//  (@0x7D7ABA/@0x7D7AC8/@0x7D7ADB).
		inst->AddLocal(&Handler_7D7540, nullptr);
		inst->AddLocal(&Local_7D75B0, tNUMBER);
		inst->AddLocal(&Local_7D75B0, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

TraficLight_Blocker::Create();
