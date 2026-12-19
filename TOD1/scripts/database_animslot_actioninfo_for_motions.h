class database_animslot_actioninfo_for_motions : public Scriptbaked
{
public:
	//  Purpose: native @0x630590 name resolver (pair = {out, name1,
	//  node, name2, suffix}): when node is set, find name1 under it,
	//  then name2 under that result, and when suffix is non-empty find
	//  it under the second result. Stores the resolved node in pair[0].
	//  Each Find bails when the thread gains a saved callstack.
	static void NameResolve_630590(ScriptThread* thread, int* pair)
	{
		if (!pair)
			return;
		int result = 0;
		if (pair[2] != 0)
		{
			int args[2] = { 0, pair[1] };
			((Node*)(uintptr_t)(uint32_t)pair[2])->FindNode_Impl(args);
			if (thread->HasCallStackRef())
				return;
			result = args[0];
			if (result != 0)
			{
				int args2[2] = { 0, pair[3] };
				((Node*)(uintptr_t)(uint32_t)result)->FindNode_Impl(args2);
				if (thread->HasCallStackRef())
					return;
				result = args2[0];
				if (result != 0)
				{
					const char* const suffix = (const char*)(uintptr_t)(uint32_t)pair[4];
					if (suffix && suffix[0] != '\0')
					{
						int args3[2] = { 0, pair[4] };
						((Node*)(uintptr_t)(uint32_t)result)->FindNode_Impl(args3);
						if (thread->HasCallStackRef())
							return;
						result = args3[0];
					}
				}
			}
		}
		pair[0] = result;
	}

	//  Purpose: shared animslot parameter mirror (@0x6306D0; real
	//  body in TOD-GOG.exe, 0x6306D0..0x631539, not the old SecuROM
	//  thunk): called by State_640A40 with (thread, &pair{node,...})
	//  under CommonAnimSlotScriptNode. It journals CurrentScriptNode
	//  (@86B4B0), stores pair[0] into CurrentScriptNode params+0x4,
	//  re-runs the CommonScriptNode entry scripts on that node
	//  (@86A2B0, ids 0x47/0x62), then mirrors the node's m_Flags into
	//  its ActionAnimInfoList and ActionAnimList entries through the
	//  @631560.. setters and the @630590 name resolver.
	//  LEFT OPEN: a complete port needs MotionAnimSlot's
	//  ActionAnimList accessors @631770/@6317A0/@631850/@631880/
	//  @6318B0/@6318E0/@631910 (not declared; m_ActionAnimList is
	//  protected) plus a ported @630590. Kept as the documented
	//  no-op stub, consistent with database_animslot /
	//  database_animslot_crossblend; pair unchanged.
	static void VmCall_6306D0(ScriptThread*, int*)
	{
	}

	//  Purpose: park thread handler for the animslot action-info data
	//  script (motion action info record). Handler @0x6409D0
	//  (field_60; thread handler for method 0x13A; objdump): no
	//  AdjustStackSize on state 0, states 1/2 pop via @48E8F0(2), no
	//  decrement on pops, park epilogue.
	static void Handler_6409D0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x640A40, objdump):
	//  builds pair {CurrentScriptNode}, sets CurrentScriptNode to
	//  CommonAnimSlotScriptNode (@A3B594, left set as native), calls
	//  VmCall_6306D0(thread, &pair) (stub above), then
	//  DecreaseStateMessageCount (regular call).
	static void State_640A40(ScriptThread* thread, void*)
	{
		int pair[2] = {(int)(uintptr_t)ScriptThread::CurrentScriptNode, 0};
		ScriptThread::CurrentScriptNode = CommonAnimSlotScriptNode;
		VmCall_6306D0(thread, pair);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_animslot_actioninfo_for_motions", "MotionAnimSlot", false, false);

		//  *(inst+0x60) = FUN_006409D0 (objdump @0x640A80, observed).
		inst->SetField60(&Handler_6409D0);

		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x36e, (char*)"0", 0);

		//  Method registration in @0x640A80 (observed): 0x13A (thread
		//  @6409D0, state @640A40).
		inst->AddMethod(0x13a, &Handler_6409D0, &State_640A40);

		//  Local registration in @0x640A80 (observed): (@6409D0, null).
		inst->AddLocal(&Handler_6409D0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

database_animslot_actioninfo_for_motions::Create();
