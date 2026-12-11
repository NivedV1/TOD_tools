class reverse_sprite_fader : public Scriptbaked
{
public:
	//  Purpose: park thread handler @0x7A17D0 (field_60 and the
	//  method handlers): no AdjustStackSize on state 0, states 1/2
	//  gate pop(2), -1 pops with no stack-size decrement, state 1
	//  returns; default pops. Park epilogue writes state 1, Sleeping
	//  set, deadline -1.
	static void Handler_7A17D0(ScriptThread* thread)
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

	//  Purpose: reverse-fade setup helper @0x7A1910 called by state
	//  0x13A: resolves the sprite's owner through the node-pair
	//  helper @0x62E180 (mode 2) and the node resolver @0x500BF0,
	//  stores the thread in params+0x18 and writes a zero output flag
	//  when params+8 < params+4 (fade already complete). The engine
	//  resolvers are not exposed in the port; the observable
	//  parameter writes are reproduced here (documented skeleton).
	static void Helper_7A1910(ScriptThread* thread, void* args, int& out)
	{
		out = 0;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;
		Node* owner = thread->CurrentCallStackNode();
		if (owner && owner->m_Parameters)
		{
			uint32_t pair[2] = {params[0x04 / sizeof(uint32_t)], (uint32_t)(uintptr_t)owner};
			//  Native @0x62E180 with mode 2 resolves the faded sprite
			//  pair; the port keeps the second word as the resolved node.
			params[0x04 / sizeof(uint32_t)] = pair[1];
		}
		params[0x18 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)thread;
		const float current = *(float*)&params[0x04 / sizeof(uint32_t)];
		const float target = *(float*)&params[0x08 / sizeof(uint32_t)];
		if (current < target)
			return;
		out = args ? (int)*(const uint32_t*)args : 1;
		if (out == 0)
			out = 1;
	}

	//  Purpose: paired state for method 0x13A (@0x7A19C0, objdump):
	//  calls Helper_7A1910 and, when the output flag is zero, journals
	//  _86B4B0(3) and clears params+0x10; ends with
	//  DecreaseStateMessageCount.
	static void State_7A19C0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int out = 0;
		Helper_7A1910(thread, args, out);
		if (out == 0 && node)
		{
			node->_86B4B0(3);
			if (node->m_Parameters)
				node->m_Parameters[0x10 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x7A1AD0, objdump):
	//  when params+0x10 is set, journals _86B4B0(4), computes the
	//  fade speed as 1.0f / (params+4 - params+8) into params+0x14
	//  and installs Handler_7A17D0 -> Local_7A1A10 (@0x48CE10,
	//  field_4=0) with GlobalScriptsArray[35]
	//  (GetGlobalScriptById(206)); ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7A1AD0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && node->m_Parameters[0x10 / sizeof(uint32_t)] != 0)
		{
			uint32_t* params = node->m_Parameters;
			node->_86B4B0(4);
			const float span = *(float*)&params[0x04 / sizeof(uint32_t)]
			                 - *(float*)&params[0x08 / sizeof(uint32_t)];
			*(float*)&params[0x14 / sizeof(uint32_t)] = (span != 0.0f) ? 1.0f / span : 0.0f;
			thread->StoreMethodInformation(&Handler_7A17D0, 0, &Local_7A1A10,
			                               node, (Scriptbaked*)GlobalScriptsArray[35]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: tick helper @0x7A1840 used by the fade local: when
	//  the fade time (params+0x0C) is set, compares the elapsed time
	//  with params+8 and writes property 0x28 = 0 on completion
	//  (native @0x86A6C0 setter). Approximated with the equivalent
	//  script property write; documented engine-call simplification.
	static void Helper_7A1840(ScriptThread* thread)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;
		if (params[0x0c / sizeof(uint32_t)] == 0)
			return;
		if (*(float*)&params[0x08 / sizeof(uint32_t)] >= *(float*)&params[0x04 / sizeof(uint32_t)])
		{
			const uint32_t zero = 0;
			node->AddScriptProperty(0x28, &zero);
		}
	}

	//  Purpose: script-local reverse-fade machine @0x7A1A10 (null
	//  local; jump table @0x7A1AB4 has states 0..3): state 0 sets
	//  state 2 and reserves/normalizes the sprite orientation
	//  (@0x4A0C40); states 1/3 gate pop(3) and reset the fade on
	//  -1; state 2 runs Helper_7A1840 under the frame node, leaves
	//  state 2 and sleeps until the next frame. Decoded structural
	//  skeleton; native engine calls are documented, not replicated.
	static void Local_7A1A10(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* frame = thread->GetCurrentStackElement()->m_NodePtr;
		const unsigned int state = thread->GetCurrentStackElement()->m_Current;
		if (state > 3)
		{
			thread->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			thread->GetCurrentStackElement()->m_Current = 2;
			return;
		}
		if (state != 2)
		{
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(3);
				if (result == -1)
				{
					Node* node = ScriptThread::CurrentScriptNode;
					if (node && node->m_Parameters)
						node->m_Parameters[0x10 / sizeof(uint32_t)] = 0;
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			return;
		}
		ScriptThread::CurrentScriptNode = frame;
		Helper_7A1840(thread);
		ScriptThread::CurrentScriptNode = frame;
		thread->GetCurrentStackElement()->m_Current = 2;
		if (!thread->IsSleepRealTime())
			thread->SetFrameWait(0);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("reverse_sprite_fader", "Node", false, true);

		//  *(inst+0x60) = FUN_007A17D0 (objdump @0x7A1B7B).
		inst->SetField60(&Handler_7A17D0);

		//  Member registrations in Create @0x7A1B82..@0x7A1BDB:
		//  0x7B5 "25.000000", 0x119 "2.000000", 0x107 "true",
		//  0x97E "true", 0x11A3 null, 0x11A4 null.
		inst->AddMember(0x7b5, (char*)"25.000000", 0);
		inst->AddMember(0x119, (char*)"2.000000", 0);
		inst->AddMember(0x107, (char*)"true", 0);
		inst->AddMember(0x97e, (char*)"true", 0);
		inst->AddMember(0x11a3, nullptr, 0);
		inst->AddMember(0x11a4, nullptr, 0);

		//  Method registrations in Create: 0x13A
		//  (@7A17D0/@7A19C0) and 0x161 (@7A17D0/@7A1AD0).
		inst->AddMethod(0x13a, &Handler_7A17D0, &State_7A19C0);
		inst->AddMethod(0x161, &Handler_7A17D0, &State_7A1AD0);

		//  Local registrations in Create: (@7A17D0, null) and
		//  (@7A1A10, null).
		inst->AddLocal(&Handler_7A17D0, nullptr);
		inst->AddLocal(&Local_7A1A10, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

reverse_sprite_fader::Create();
