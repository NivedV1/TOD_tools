class Take_a_hit_forwarder : public Scriptbaked
{
public:
	//  Purpose: park thread handler @0x7AC660 (field_60; thread handler
	//  for methods 0xD7/0x13A): keeps a Take_a_hit_forwarder thread
	//  parked until a message arrives. Verified from objdump: no
	//  AdjustStackSize on state 0, states 1/2 gate pop(2) via
	//  @48E8F0, result -1 tail-jumps to PopFromCallstack @48E470
	//  with no stack-size decrement, result 1 returns, default
	//  pops the same way. Park epilogue writes state 1, Sleeping
	//  set / SleepRealTime clear, GetSceneTime, deadline -1.
	//  Null guard is port-side (native dereferences unchecked).
	static void Handler_7AC660(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x7AC6D0, objdump):
	//  resolves the "AICtrl" node (@88EB60 FindNode_Impl) on the
	//  current script node, journals _86B4B0(0) on it, and caches
	//  the found node at params+0x04 for the 0xD7 forwarding state.
	//  Ends with DecreaseStateMessageCount. Null guards are
	//  port-side (native dereferences CurrentScriptNode and its
	//  parameters unchecked).
	static void State_7AC6D0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			int args[2] = {0, (int)"AICtrl"};
			node->FindNode_Impl(args);
			node->_86B4B0(0);
			node->m_Parameters[0x04 / sizeof(uint32_t)] = (uint32_t)args[0];
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xD7 (@0x7AC720, objdump;
	//  ret @0x7AC7A7, int3 pad to Create @0x7AC7B0): forwards a
	//  hit to the AICtrl node cached at params+0x04 by the 0x13A
	//  state. When that node is non-null it copies the 11-word
	//  (0x2C-byte) hit payload from args (word 0 moved as a float
	//  via movss, words 1..10 integer moves from +0x04..+0x28)
	//  into a local buffer and sends it with
	//  TriggerGlobalScript(0xD7, buf) (@86A340) on the cached
	//  node; when the cached node is null it sends nothing.
	//  Always ends with DecreaseStateMessageCount. Null guards
	//  are port-side (native dereferences args unchecked once
	//  the cached node is present).
	static void State_7AC720(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			Node* target = (Node*)(uintptr_t)node->m_Parameters[0x04 / sizeof(uint32_t)];
			if (target && args)
			{
				uint32_t buf[11];
				const uint32_t* src = (const uint32_t*)args;
				for (int i = 0; i < 11; ++i)
					buf[i] = src[i];
				target->TriggerGlobalScript(0xd7, buf);
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Take_a_hit_forwarder", "Node", false, false);

		//  *(inst+0x60) = handler @0x7AC660 (objdump @0x7AC7F8).
		inst->SetField60(&Handler_7AC660);

		inst->AddMember(0x372, nullptr, 0);

		//  Method registrations in Create @0x7AC7B0 (objdump):
		//  0xD7 (thread @7AC660, state @7AC720) and 0x13A (thread
		//  @7AC660, state @7AC6D0).
		inst->AddMethod(0xd7, &Handler_7AC660, &State_7AC720);
		inst->AddMethod(0x13a, &Handler_7AC660, &State_7AC6D0);

		//  Local registration in Create @0x7AC7B0 (objdump):
		//  (@7AC660, null).
		inst->AddLocal(&Handler_7AC660, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

Take_a_hit_forwarder::Create();
