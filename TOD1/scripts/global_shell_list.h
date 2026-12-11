class global_shell_list : public Scriptbaked
{
public:
	//  Purpose: park thread handler for the global_shell_list script
	//  (shared shell-casing list record; field_60 and thread handler
	//  for method 0x13A). Handler @0x689260 (objdump): no
	//  AdjustStackSize on state 0, states 1/2 pop via @48E8F0(2), no
	//  decrement on pops, park epilogue.
	static void Handler_689260(ScriptThread* thread)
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

	//  Purpose: shell-list reset handler @0x6892D0 (thread handler for
	//  method 0x4E1; objdump): state 0 clears the Cache params[0x550]
	//  list via list65 PerformOperation(3) (Cache->_86B4B0(0x134)
	//  first; pointer-array convention {&handle}, gated port-side on
	//  the handle word), sets state=1 and sleeps -1.0s
	//  (SetSleepTime(-1.0f,false) @48F2E0); states 1/2 gate pop(2):
	//  -1 -> PopFromCallstack, 1 -> return; default pops.
	static void Handler_6892D0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			CacheScriptNode->_86B4B0(0x134);
			uint32_t handle = CacheScriptNode->m_Parameters[0x550 / sizeof(uint32_t)];
			DataType* list65 = (DataType*)GlobalScriptsArray[65];
			if (list65 && handle)
			{
				int* pp[1] = {(int*)&handle};
				list65->PerformOperation(3, pp);
			}
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;
		}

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
	}

	//  Purpose: paired state for method 0x4E1 (@0x689360, objdump):
	//  Cache->_86B4B0(0x134); pushes {args[0] word, Cache params[0x550]
	//  handle} via list65 PerformOperation(9) (pointer-array
	//  convention {(intptr_t)value, &handle}, gated port-side on the handle);
	//  ends DecreaseStateMessageCount (regular call).
	static void State_689360(ScriptThread* thread, void* args)
	{
		CacheScriptNode->_86B4B0(0x134);
		uint32_t handle = CacheScriptNode->m_Parameters[0x550 / sizeof(uint32_t)];
		DataType* list65 = (DataType*)GlobalScriptsArray[65];
		if (list65 && handle)
		{
			int value = *(const int*)args;
			int* pp[2] = {(int*)(intptr_t)value, (int*)&handle};
			list65->PerformOperation(9, pp);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x6893B0, objdump):
	//  StoreMethodInformation (@48CE10: field_4=0) pairing thread
	//  handler @689260 -> local handler @6892D0 on this node (script
	//  global [0xA3BA6C] resolved via GetGlobalScriptByName, bird_root
	//  precedent), then tail DecreaseStateMessageCount.
	static void State_6893B0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_689260, 0, &Handler_6892D0,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("global_shell_list"));
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("global_shell_list", "Node", false, true);
		
		//  *(inst+0x60) = FUN_00689260 (objdump @0x6893E0, observed).
		inst->SetField60(&Handler_689260);

		//  Method registrations in @0x6893E0 (observed): 0x13A (thread
		//  @689260, state @6893B0), 0x4E1 (thread @6892D0, state @689360).
		inst->AddMethod(0x13a, &Handler_689260, &State_6893B0);
		inst->AddMethod(0x4e1, &Handler_6892D0, &State_689360);

		//  Local registrations in @0x6893E0 (observed): (@689260, null),
		//  (@6892D0, null).
		inst->AddLocal(&Handler_689260, nullptr);
		inst->AddLocal(&Handler_6892D0, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

global_shell_list::Create();