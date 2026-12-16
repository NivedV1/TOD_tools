//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6465B0, Handler_646490 @0x646490 (field_60),
//    State_646510 @0x646510, State_646530 @0x646530,
//    State_646580 @0x646580, State_6465A0 @0x6465A0,
//    Local_646440 @0x646440 (unregistered helper called from
//    State_646510, objdump).
//
//  Junction point data script (parent Node): eight members
//  (0x98A "2", 0x98D "15", 0x98B "0", 0xAA3 true, 0x1480/0x1481
//  false, 0x1482 2.5, 0x1483 null), four methods (0x13A, 0x144,
//  0x1E7, 0x53B) sharing the park Handler_646490 and four locals
//  (tINTEGER, tNUMBER, two tEntity). Method 0x13A stamps the
//  current node into every child's property 0x7C4; 0x53B pushes
//  the args word plus params+0x20 into list 65 via op 9; 0x144
//  clears local 0; 0x1E7 is a bare decrease. Null guards are
//  port-side (native dereferences directly).
class database_junction_point : public Scriptbaked
{
public:
	//  Purpose: walk the CurrentScriptNode's child list
	//  (m_FirstChild @+0x44, m_NextSibling @+0x34) and set
	//  property 0x7C4 to the current node on each child
	//  (CallPropertySetter @0x86A6C0), then write 1 to the
	//  caller's out word. Native passes the node pointer in the
	//  scratch slot the setter reads; the out word is always 1.
	static void Local_646440(ScriptThread*, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t data = (uint32_t)(uintptr_t)node;
		for (Node* child = node ? node->m_FirstChild : nullptr; child; child = child->m_NextSibling)
			child->CallPropertySetter(0x7C4, &data);
		if (out)
			*out = 1;
	}

	//  Purpose: park thread handler @0x646490 (field_60; thread
	//  handler for methods 0x13A/0x144/0x1E7/0x53B; objdump):
	//  state 0 adjusts by 4 locals (AdjustStackSize); states 1/2
	//  gate PopFromStackAndSetCurrent(2) when a saved callstack
	//  ref exists (-1 -> release, 1 -> plain return); any other
	//  state releases. Release drops four stack words
	//  (addw $0xFFFC at +0x34 = m_StackSize) then pops the
	//  callstack (@48E470). Park epilogue: state = 1, Sleeping
	//  set / SleepRealTime cleared, scene time read (@48CD00;
	//  the native test after the flag update is always false,
	//  so it runs unconditionally), sleep until -1.
	static void Handler_646490(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

		auto release = [&]()
		{
			for (int i = 0; i < 4; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(4);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					release();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			release();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x13A (@0x646510,
	//  objdump): runs Local_646440 (child property 0x7C4 stamp,
	//  out word 1) and decreases. Native writes the out word
	//  over its thread argument slot; port-side it is a local.
	static void State_646510(ScriptThread* thread, void*)
	{
		uint32_t out = 0;
		Local_646440(thread, &out);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x53B (@0x646530,
	//  objdump): journals _86B4B0(7) on the current node, then
	//  performs op 9 on GlobalScriptsArray[65] with the buffer
	//  {args[0], params+0x20} (element word then list handle);
	//  Decrease tail.
	static void State_646530(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(7);

		int buf65[2] = {0, 0};
		if (args)
			buf65[0] = *(int*)args;
		if (node && node->m_Parameters)
			buf65[1] = (int)node->m_Parameters[0x20 / sizeof(uint32_t)];

		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		if (list65)
			list65->PerformOperation(9, buf65);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x646580,
	//  objdump): clears local slot 0 (@0xA3B760 CurrentLocalOffset
	//  base) and decreases.
	static void State_646580(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x6465A0,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x6465a0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_6465A0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_junction_point", "Node", false, false);
		inst->AddMember(0x98a, (char*)"2", 0);
		inst->AddMember(0x98d, (char*)"15.000000", 0);
		inst->AddMember(0x98b, (char*)"0", 0);
		inst->AddMember(0xaa3, (char*)"true", 0);
		inst->AddMember(0x1480, (char*)"false", 0);
		inst->AddMember(0x1481, (char*)"false", 0);
		inst->AddMember(0x1482, (char*)"2.500000", 0);
		inst->AddMember(0x1483, nullptr, 0);
		inst->SetField60(&Handler_646490);
		inst->AddMethod(0x13a, &Handler_646490, &State_646510);
		inst->AddMethod(0x144, &Handler_646490, &State_646580);
		inst->AddMethod(0x1e7, &Handler_646490, &State_6465A0);
		inst->AddMethod(0x53b, &Handler_646490, &State_646530);
		inst->AddLocal(&Handler_646490, tINTEGER);
		inst->AddLocal(&Handler_646490, tNUMBER);
		inst->AddLocal(&Handler_646490, tEntity);
		inst->AddLocal(&Handler_646490, tEntity);
		inst->CalculateSize();
		return inst;
	};
};

database_junction_point::Create();
