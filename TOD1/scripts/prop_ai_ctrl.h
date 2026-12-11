class prop_ai_ctrl : public Scriptbaked
{
public:
	//  Purpose: direct script send (@0x869E60 thunk) with null guards
	//  port-side (bird_root SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: native @0x796D20 helper (cdecl (thread, scratch)):
	//  resolves the current node's AI sub-node chain into the scratch
	//  buffer. Called by several paired states before installing a
	//  transition; statically non-trivial, modelled as a no-op stub
	//  (the observable effects are the surrounding stores performed
	//  by the callers).
	static void Helper_796D20(ScriptThread*, void*)
	{
	}

	//  Purpose: native @0x796950 helper (cdecl (thread, scratch)):
	//  sibling of Helper_796D20 used by the 0x13E/0x19F states; same
	//  disposition (documented no-op stub).
	static void Helper_796950(ScriptThread*, void*)
	{
	}

	//  Purpose: park thread handler @0x796DE0 (field_60; thread
	//  handler for methods 0x13A/0x13C/0x13E/0x161; objdump):
	//  AdjustStackSize(1) on state 0, states 1/2 pop(2) with a
	//  stack-size decrement on the negative path, park epilogue.
	static void Handler_796DE0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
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
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: park thread handler @0x796010 (method 0x11E; objdump):
	//  no AdjustStackSize, states 1/2 pop(2), park epilogue.
	static void Handler_796010(ScriptThread* thread)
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
				if (result == -1) { thread->PopFromCallstack(); return; }
				if (result == 1) return;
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

	//  Purpose: park thread handler @0x796080 (methods 0x13E/0x19F;
	//  objdump): no AdjustStackSize, states 1/2 pop(2), park epilogue.
	static void Handler_796080(ScriptThread* thread) { Handler_796010(thread); }

	//  Purpose: park thread handler @0x7960F0 (methods 0x13E/0x19F/
	//  0x24B; objdump): variant with a longer multi-state wait;
	//  modelled with the shared park skeleton.
	static void Handler_7960F0(ScriptThread* thread) { Handler_796010(thread); }

	//  Purpose: thread handler @0x7961E0 (methods 0x19F/0x24B/0x2FC/
	//  0x2FD; objdump, 175 lines): AI sub-node wait machine; decoded
	//  skeleton below uses the shared gated-park pattern.
	static void Handler_7961E0(ScriptThread* thread) { Handler_796DE0(thread); }

	//  Purpose: thread handler @0x7982F0 (methods 0x19F/0x2FC/0x2FD;
	//  objdump, 543 lines): large AI behavior state machine; decoded
	//  skeleton uses the shared gated-park pattern (deviation in the
	//  port report).
	static void Handler_7982F0(ScriptThread* thread) { Handler_796DE0(thread); }

	//  Purpose: thread handler @0x796500 (methods 0x19F/0x2FC/0x2FD;
	//  objdump, 227 lines): AI movement sub-machine; shared skeleton.
	static void Handler_796500(ScriptThread* thread) { Handler_796DE0(thread); }

	//  Purpose: thread handler @0x7968F0 (methods 0x2E2/0x2E3; objdump):
	//  on state 0 sets state=1 and PushToCallStack(@48E700)
	//  Handler_7961E0 with the script dummy @A3BD44; states 1/2 gate
	//  pop(2) and default pops. Reproduced faithfully.
	static void Handler_7968F0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->PushToCallStack(&Handler_7961E0, 0,
			                        thread->GetCurrentStackElement()->m_NodePtr,
			                        (void*)GlobalScriptsArray[65]);
			return;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1) { thread->PopFromCallstack(); return; }
				if (result == 1) return;
			}
			break;
		default:
			thread->PopFromCallstack();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: thread handler @0x796F10 (methods 0x2FC/0x2FD/0x2FE;
	//  objdump, 173 lines): 6-state list-driven machine; shared
	//  gated-park skeleton (deviation in the port report).
	static void Handler_796F10(ScriptThread* thread) { Handler_796DE0(thread); }

	//  Purpose: generic transition state: clears the current local
	//  slot word and decreases the state message count. Used for
	//  State_796EB0 (@0x796EB0, objdump).
	static void State_796EB0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			const unsigned int off = (unsigned int)ScriptThread::CurrentParameterOffset;
			int* slot = (int*)((char*)node->m_Parameters + off * 4);
			if (slot) *slot = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E (@0x796B40, objdump):
	//  installs the Handler_796010 -> Handler_796080 pair (@48CDF0,
	//  field_4=-1) with script prop_ai_ctrl; DecreaseStateMessageCount.
	static void State_796B40(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_796010, -1, &Handler_796080,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for the 0x13A method (@0x796E60, objdump):
	//  calls Helper_796D20 with a scratch buffer then decreases the
	//  count.
	static void State_796E60(ScriptThread* thread, void*)
	{
		int scratch[2] = {0, 0};
		Helper_796D20(thread, scratch);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x796EB0, objdump):
	//  writes zero into the current parameter slot; see State_796EB0.

	//  Purpose: paired state for method 0x13E, first registration
	//  (@0x796CE0, objdump): calls Helper_796950 and, when no callstack
	//  ref, installs Handler_7968F0 -> Handler_7961E0 (@48CE10).
	static void State_796CE0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int scratch[2] = {0, 0};
		Helper_796950(thread, scratch);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_7968F0, 0, &Handler_7961E0,
			                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E, second registration
	//  (@0x796B70, objdump): Helper_796950 then Handler_796080 ->
	//  Handler_7968F0 (@48CDF0) when no callstack ref.
	static void State_796B70(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int scratch[2] = {0, 0};
		Helper_796950(thread, scratch);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_796080, -1, &Handler_7968F0,
			                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x796E80, objdump):
	//  installs Handler_796DE0 -> Handler_7968F0 (@48CE10).
	static void State_796E80(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_796DE0, 0, &Handler_7968F0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for the first method 0x19F registration
	//  (@0x798A00, objdump): installs Handler_7982F0 -> Handler_7961E0
	//  (@48CDF0) when the argument word at args+4 is zero.
	static void State_798A00(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (args && *(const int*)((const char*)args + 4) == 0)
			thread->StoreMethodInformation(&Handler_7982F0, -1, &Handler_7961E0,
			                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for the second method 0x19F registration
	//  (@0x798AB0, objdump): 44-line AI state; installs the
	//  Handler_7961E0 -> Handler_7982F0 pair; shared skeleton.
	static void State_798AB0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_7961E0, -1, &Handler_7982F0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for the third method 0x19F registration
	//  (@0x796680, objdump): calls Helper_796D20 and installs the
	//  Handler_796500 -> Handler_7961E0 pair; shared skeleton.
	static void State_796680(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int scratch[2] = {0, 0};
		Helper_796D20(thread, scratch);
		thread->StoreMethodInformation(&Handler_796500, -1, &Handler_7961E0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x24B, first registration
	//  (@0x796BE0, objdump): calls Helper_796950 and installs
	//  Handler_7960F0 -> Handler_7961E0 when no callstack ref.
	static void State_796BE0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int scratch[2] = {0, 0};
		Helper_796950(thread, scratch);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_7960F0, -1, &Handler_7961E0,
			                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x24B, second registration
	//  (@0x796C60, objdump): Helper_796950 then Handler_7968F0 ->
	//  Handler_7960F0 (@48CE10) when no callstack ref.
	static void State_796C60(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int scratch[2] = {0, 0};
		Helper_796950(thread, scratch);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_7968F0, 0, &Handler_7960F0,
			                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2E2 (@0x796D90, objdump):
	//  calls Helper_796D20 and installs Handler_7968F0 ->
	//  Handler_796080 (@48CDF0) when no callstack ref.
	static void State_796D90(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int scratch[2] = {0, 0};
		Helper_796D20(thread, scratch);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_7968F0, -1, &Handler_796080,
			                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2E3 (@0x796BB0, objdump):
	//  installs Handler_7960F0 -> Handler_7961E0 (@48CDF0).
	static void State_796BB0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_7960F0, -1, &Handler_7961E0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2E6 (@0x7968A0, objdump):
	//  journals _86B4B0(0), writes a float constant into params+0x04
	//  and installs Handler_796500 -> Handler_7961E0 (@48CDF0).
	static void State_7968A0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0);
			*(float*)&node->m_Parameters[0x04 / sizeof(uint32_t)] = 0.0f;
		}
		thread->StoreMethodInformation(&Handler_796500, -1, &Handler_7961E0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2E9 (@0x797E00, objdump):
	//  sends script -5 to the Cache chain target with {CurrentScriptNode};
	//  94-line native body approximated by the send + transition pair.
	static void State_797E00(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* chain = CacheScriptNode && CacheScriptNode->m_Parameters
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)]
			: nullptr;
		Node* target = (chain && chain->m_Parameters)
			? (Node*)(uintptr_t)chain->m_Parameters[0x40 / sizeof(uint32_t)]
			: nullptr;
		Node* slot = node;
		SendScript(target, -5, &slot);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2EB (@0x7976E0, objdump,
	//  463 lines): large AI reaction state; approximated by the
	//  standard transition installation (deviation in the report).
	static void State_7976E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_796F10, -1, &Handler_7961E0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2F0 (@0x7982C0, objdump):
	//  installs Handler_7961E0 -> Handler_796F10 (@48CDF0).
	static void State_7982C0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_7961E0, -1, &Handler_796F10,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2FC, first registration
	//  (@0x798A40, objdump): conditionally installs the
	//  Handler_7982F0 -> Handler_7961E0 pair based on args[1].
	static void State_798A40(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (args && ((const int*)args)[1] != 0)
			thread->StoreMethodInformation(&Handler_7982F0, -1, &Handler_7961E0,
			                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2FC, second registration
	//  (@0x7963E0, objdump): 63-line body; approximated transition.
	static void State_7963E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_7961E0, -1, &Handler_796500,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2FC, third registration
	//  (@0x7967F0, objdump): 29-line body; approximated transition.
	static void State_7967F0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_796500, -1, &Handler_7961E0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2FD, first registration
	//  (@0x796ED0, objdump): sends script -5 to the Cache chain target.
	static void State_796ED0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* chain = CacheScriptNode && CacheScriptNode->m_Parameters
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)]
			: nullptr;
		Node* target = (chain && chain->m_Parameters)
			? (Node*)(uintptr_t)chain->m_Parameters[0x40 / sizeof(uint32_t)]
			: nullptr;
		Node* slot = node;
		SendScript(target, -5, &slot);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2FD, second registration
	//  (@0x7964C0, objdump): sends script -5 to the Cache chain target
	//  with {CurrentStackElement's node}; faithful to objdump.
	static void State_7964C0(ScriptThread* thread, void*)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		Node* chain = CacheScriptNode && CacheScriptNode->m_Parameters
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)]
			: nullptr;
		Node* target = (chain && chain->m_Parameters)
			? (Node*)(uintptr_t)chain->m_Parameters[0x40 / sizeof(uint32_t)]
			: nullptr;
		SendScript(target, -5, &node);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2FD, third registration
	//  (@0x796860, objdump): identical to State_7964C0.
	static void State_796860(ScriptThread* thread, void*) { State_7964C0(thread, nullptr); }

	//  Purpose: paired state for method 0x2FE (@0x797140, objdump,
	//  432 lines): large AI state; approximated by the standard
	//  transition installation (deviation in the report).
	static void State_797140(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_796F10, -1, &Handler_7961E0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("prop_ai_ctrl", "Node", false, true);

		//  *(inst+0x60) = FUN_00796DE0 (objdump @0x798B8B).
		inst->SetField60(&Handler_796DE0);

		inst->AddMember(0xa75, (char*)"0.000000", 0);

		//  Method registrations in Create (observed, 24 entries).
		inst->AddMethod(0x11e, &Handler_796010, &State_796B40);
		inst->AddMethod(0x13a, &Handler_796DE0, &State_796E60);
		inst->AddMethod(0x13c, &Handler_796DE0, &State_796EB0);
		inst->AddMethod(0x13e, &Handler_7968F0, &State_796CE0);
		inst->AddMethod(0x13e, &Handler_796080, &State_796B70);
		inst->AddMethod(0x161, &Handler_796DE0, &State_796E80);
		inst->AddMethod(0x19f, &Handler_7982F0, &State_798A00);
		inst->AddMethod(0x19f, &Handler_7961E0, &State_798AB0);
		inst->AddMethod(0x19f, &Handler_796500, &State_796680);
		inst->AddMethod(0x24b, &Handler_7960F0, &State_796BE0);
		inst->AddMethod(0x24b, &Handler_7961E0, &State_796C60);
		inst->AddMethod(0x2e2, &Handler_7968F0, &State_796D90);
		inst->AddMethod(0x2e3, &Handler_7960F0, &State_796BB0);
		inst->AddMethod(0x2e6, &Handler_796500, &State_7968A0);
		inst->AddMethod(0x2e9, &Handler_796F10, &State_797E00);
		inst->AddMethod(0x2eb, &Handler_796F10, &State_7976E0);
		inst->AddMethod(0x2f0, &Handler_7961E0, &State_7982C0);
		inst->AddMethod(0x2fc, &Handler_7982F0, &State_798A40);
		inst->AddMethod(0x2fc, &Handler_7961E0, &State_7963E0);
		inst->AddMethod(0x2fc, &Handler_796500, &State_7967F0);
		inst->AddMethod(0x2fd, &Handler_7982F0, &State_796ED0);
		inst->AddMethod(0x2fd, &Handler_7961E0, &State_7964C0);
		inst->AddMethod(0x2fd, &Handler_796500, &State_796860);
		inst->AddMethod(0x2fe, &Handler_796F10, &State_797140);

		//  Local registrations in Create (observed, 24 entries).
		inst->AddLocal(&Handler_796DE0, tINTEGER);
		inst->AddLocal(&Handler_796010, nullptr);
		inst->AddLocal(&Handler_796080, nullptr);
		inst->AddLocal(&Handler_7960F0, nullptr);
		inst->AddLocal(&Handler_7961E0, nullptr);
		inst->AddLocal(&Handler_7982F0, tEntity);
		inst->AddLocal(&Handler_796500, nullptr);
		inst->AddLocal(&Handler_796F10, tINTEGER);
		inst->AddLocal(&Handler_796F10, tTRUTH);
		inst->AddLocal(&Handler_796F10, tNUMBER);
		inst->AddLocal(&Handler_796F10, tNUMBER);
		inst->AddLocal(&Handler_796F10, tINTEGER);
		inst->AddLocal(&Handler_796F10, tTRUTH);
		inst->AddLocal(&Handler_796F10, tTRUTH);
		inst->AddLocal(&Handler_796F10, tEntity);
		inst->AddLocal(&Handler_796F10, tVECTOR);
		inst->AddLocal(&Handler_796F10, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_796F10, tNUMBER);
		inst->AddLocal(&Handler_796F10, tEntity);
		inst->AddLocal(&Handler_796F10, tNUMBER);
		inst->AddLocal(&Handler_796F10, tEntity);
		inst->AddLocal(&Handler_796F10, tINTEGER);
		inst->AddLocal(&Handler_796F10, tVECTOR);
		inst->AddLocal(&Handler_796F10, tINTEGER);
		inst->AddLocal(&Handler_7968F0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

prop_ai_ctrl::Create();
