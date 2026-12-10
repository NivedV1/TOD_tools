class camera_root : public Scriptbaked
{
public:
	//  Entry/park thread handler @0x4B89A0 (field_60; also thread handler
	//  for methods 0x13A/0x161/0x2A1; REA observed FUN_004b89a0): identical
	//  shape to HUD_menues @6D8360 - states 1/2 pop via @48E8F0(2), default
	//  pops the callstack, epilogue parks (state=1, Sleeping set,
	//  scene-time sync, sleep-until -1). No AdjustStackSize on state 0.
	static void Handler_4B89A0(ScriptThread* thread)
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

	//  Paired state handler for method 0x161 (@0x4B8B30, objdump):
	//  if CurrentScriptNode params[0x18] (as Node*) is non-null, trigger
	//  global script 0x11E on it (@86A340, args=null); tail-jump
	//  DecreaseStateMessageCount @48CD50.
	static void State_4B8B30(ScriptThread* thread, void*)
	{
		Node* target = (Node*)ScriptThread::CurrentScriptNode->m_Parameters[0x18 / sizeof(uint32_t)];
		if (target)
			target->TriggerGlobalScript(0x11E, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Delta-timer local proc @0x4B8B60 (REA observed FUN_004b8b60;
	//  registered as local (tNUMBER)x4 and as the transition handler
	//  stored by State_4B8CF0). Animates Camera::m_Fov (node+0xB4) toward
	//  params[0x1C] target over params[0x20] duration, accumulating
	//  Scene::RealTimePassed (@A3DCC0) into local slot 2, sleeping one
	//  frame per step via thread+0x30 (NewFrameNumber/TotalFrames+1 by
	//  SceneTimeSynced flag). Slots come from AdjustStackSize(4) on
	//  state 0, mirroring the @735F0 wait-frame pattern.
	static void Handler_4B8B60(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		auto slots = [&]() -> float*
		{
			return (float*)thread->GetStackSlotContents(
				(unsigned int)thread->GetCurrentStackElement()->m_LocalOffset);
		};
		const float duration = *(float*)&parameters[0x20 / sizeof(uint32_t)];

		if (thread->GetCurrentStackElement()->m_Current == 0)
		{
			thread->AdjustStackSize(4);
			float* s = slots();
			s[0] = ((Camera*)node)->m_Fov;
			if (duration <= 0.0f)
			{
				s[1] = 0.0f;
				s[2] = 0.0f;
			}
			else
			{
				s[1] = 1.0f / duration;
				s[2] = 0.0f;
			}
		}
		else
		{
			const int current = thread->GetCurrentStackElement()->m_Current;
			if (current != 1 && current != 2)
				goto LAB_4B8BEC;
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
					goto LAB_4B8BEC;
				if (result == 1)
					return;
			}
		}

		{
			float* s = slots();
			const float target = *(float*)&parameters[0x1C / sizeof(uint32_t)];
			if (s[2] <= duration && duration != s[2])
			{
				s[3] = s[1] * s[2];
				node->StoreProperty(0xB, &((Camera*)node)->m_Fov, tNUMBER);
				((Camera*)node)->m_Fov = s[3];
				s[2] = Scene::RealTimePassed + s[2];
				thread->GetCurrentStackElement()->m_Current = 1;
				thread->SetFrameWait(thread->IsSceneTimeSynced()
					? Scene::TotalFrames + 1
					: Scene::NewFrameNumber + 1);
				return;
			}

			node->StoreProperty(0xB, &((Camera*)node)->m_Fov, tNUMBER);
			((Camera*)node)->m_Fov = target;
		}

	LAB_4B8BEC:
		for (int i = 0; i < 4; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Paired state handler for method 0x2A1 (@0x4B8CF0, REA observed):
	//  if args[0] != node m_Fov (node+0xB4), _86B4B0(6)/(7) then store
	//  args into params+0x1C/+0x20 and StoreMethodInformation via the
	//  @48CE10 wrapper (field_4=0) pairing thread @4B89A0 -> @4B8B60;
	//  always ends with DecreaseStateMessageCount.
	static void State_4B8CF0(ScriptThread* thread, void* args)
	{
		const float* values = (const float*)args;
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		if (values[0] != ((Camera*)node)->m_Fov)
		{
			node->_86B4B0(6);
			*(float*)&parameters[0x1C / sizeof(uint32_t)] = values[0];
			node->_86B4B0(7);
			*(float*)&parameters[0x20 / sizeof(uint32_t)] = values[1];
			thread->StoreMethodInformation(&Handler_4B89A0, 0, &Handler_4B8B60,
			                               node,
			                               Scriptbaked::GetGlobalScriptByName("camera_root"));
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("camera_root", "Camera", false, true);

		//  *(inst+0x60) = FUN_004B89A0 (REA @0x4B8D60, observed).
		inst->SetField60(&Handler_4B89A0);

		inst->AddMember(0x373, nullptr, 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0xf5, nullptr, 0);
		inst->AddMember(0x1710, nullptr, 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0x7d7, nullptr, 0);
		inst->AddMember(0x1711, nullptr, 0);
		inst->AddMember(0x1712, nullptr, 0);
		inst->AddMember(0x1713, (char*)"1.000000", 0);
		inst->AddMember(0x1714, (char*)"-0.300000", 0);
		inst->AddMember(0x1715, (char*)"0.800000", 0);
		inst->AddMember(0x1716, (char*)"1.000000", 0);
		inst->AddMember(0x1717, (char*)"0.500000", 0);
		inst->AddMember(0x1718, (char*)"0.960000", 0);

		//  Method registrations in @0x4B8D60 (observed): 0x13A (thread
		//  @4B89A0, state @4B8A10), 0x161 (thread @4B89A0, state @4B8B30),
		//  0x2A1 (thread @4B89A0, state @4B8CF0). 0x161 and 0x2A1 are
		//  registered (both halves ported):
		inst->AddMethod(0x161, &Handler_4B89A0, &State_4B8B30);
		inst->AddMethod(0x2a1, &Handler_4B89A0, &State_4B8CF0);
		//  Deferred, with exact blockers:
		//  - 0x13A state @4B8A10 (REA observed): member-space writes via
		//    Node::_86B4B0 + FindNode_Impl @88EB60 results stored into
		//    CurrentScriptNode params +4/+0xC/+0x10/+0x14/+0x18, gated on
		//    thread+0x3C, plus VM-thunk float helpers (thunk_01318470,
		//    thunk_0047A1B6, thunk_00631632) - needs FindNode args-layout
		//    recovery from disassembly before faithful port.

		//  Local registrations in @0x4B8D60 (observed): (@4B89A0, null) and
		//  (@4B8B60, tNUMBER) x4.
		inst->AddLocal(&Handler_4B89A0, nullptr);
		inst->AddLocal(&Handler_4B8B60, tNUMBER);
		inst->AddLocal(&Handler_4B8B60, tNUMBER);
		inst->AddLocal(&Handler_4B8B60, tNUMBER);
		inst->AddLocal(&Handler_4B8B60, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

camera_root::Create();
