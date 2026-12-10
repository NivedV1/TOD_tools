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
		//  0x2A1 (thread @4B89A0, state @4B8CF0). Only 0x161 is registered
		//  so far (both halves ported):
		inst->AddMethod(0x161, &Handler_4B89A0, &State_4B8B30);
		//  Deferred, with exact blockers:
		//  - 0x13A state @4B8A10 (REA observed): member-space writes via
		//    Node::_86B4B0 + FindNode_Impl @88EB60 results stored into
		//    CurrentScriptNode params +4/+0xC/+0x10/+0x14/+0x18, gated on
		//    thread+0x3C, plus VM-thunk float helpers (thunk_01318470,
		//    thunk_0047A1B6, thunk_00631632) - needs FindNode args-layout
		//    recovery from disassembly before faithful port.
		//  - 0x2A1 state @4B8CF0 (REA observed): writes args floats into
		//    params +0x1C/+0x20 via _86B4B0(6)/(7), then
		//    StoreMethodInformation(@48CE10: field_4=0) pairing thread
		//    @4B89A0 -> local proc @4B8B60. Blocked on porting @4B8B60
		//    (delta-timer local using frame globals @A3DCC0/@A3DCE0/@A3DCE4
		//    and thread+0x30 wait-frame field).

		//  Local registrations in @0x4B8D60 (observed): (@4B89A0, null) and
		//  (@4B8B60, tNUMBER) x4. Only the park local is registered; the
		//  @4B8B60 timer locals are deferred with method 0x2A1 above.
		inst->AddLocal(&Handler_4B89A0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

camera_root::Create();
