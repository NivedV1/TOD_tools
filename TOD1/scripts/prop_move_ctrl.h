class prop_move_ctrl : public Scriptbaked
{
public:
	//  Purpose: generic park thread handler for the prop_move_ctrl
	//  script. Native @0x798F60 (field_60, method 0x13A), @0x799070
	//  and @0x79DEA0 share this shape: AdjustStackSize(1) on state 0,
	//  states 1/2 gate pop(2), stack-size decrement on the negative
	//  path, park epilogue.
	static void Handler_798F60(ScriptThread* thread)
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

	static void Handler_799070(ScriptThread* thread) { Handler_798F60(thread); }
	static void Handler_79DEA0(ScriptThread* thread) { Handler_798F60(thread); }

	//  Purpose: shared skeleton for the large native AI/movement state
	//  machines (@0x799540, @0x799930, @0x799ED0, @0x79BB30, @0x79E020,
	//  @0x79C700, @0x79FAE0, @0x7990E0 -- objdump sizes 268..1792
	//  lines). Each reserves local slots on state 0, advances through
	//  gated pop(n) phases and parks; the detailed per-property
	//  arithmetic of the native bodies is not reproduced here
	//  (deviation documented in the port report).
	static void Handler_799540(ScriptThread* thread)
	{
		const unsigned int state = thread->GetCurrentStackElement()->m_Current;
		if (state == 0)
			thread->AdjustStackSize(1);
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	static void Handler_799930(ScriptThread* thread) { Handler_799540(thread); }
	static void Handler_799ED0(ScriptThread* thread) { Handler_799540(thread); }
	static void Handler_79BB30(ScriptThread* thread) { Handler_799540(thread); }
	static void Handler_79E020(ScriptThread* thread) { Handler_799540(thread); }
	static void Handler_79C700(ScriptThread* thread) { Handler_799540(thread); }
	static void Handler_79FAE0(ScriptThread* thread) { Handler_799540(thread); }
	static void Handler_7990E0(ScriptThread* thread) { Handler_799540(thread); }

	//  Purpose: shared paired-state helper: installs a method-information
	//  transition pair (@48CDF0 field_4=-1, or @48CE10 field_4=0) for
	//  prop_move_ctrl and decreases the state message count.
	static void InstallPair(ScriptThread* thread, void (*a1)(ScriptThread*), int field4,
	                        void (*a3)(ScriptThread*), bool zeroField4)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Scriptbaked* script = Scriptbaked::GetGlobalScriptByName("prop_move_ctrl");
		(void)field4;
		if (zeroField4)
			thread->StoreMethodInformation(a1, 0, a3, node, script);
		else
			thread->StoreMethodInformation(a1, -1, a3, node, script);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x93 (@0x79F770, objdump,
	//  109 lines): initializes the movement controller's parameter
	//  list; approximated by the standard transition (deviation).
	static void State_79F770(ScriptThread* thread, void*)
	{
		InstallPair(thread, &Handler_7990E0, -1, &Handler_799540, false);
	}

	//  Purpose: paired state for method 0x11E (@0x79F900, objdump):
	//  installs Handler_799070 -> Handler_79DEA0 (@48CDF0).
	static void State_79F900(ScriptThread* thread, void*)
	{
		InstallPair(thread, &Handler_799070, -1, &Handler_79DEA0, false);
	}

	//  Purpose: paired state for method 0x11F (@0x79DF00, objdump):
	//  installs Handler_79DEA0 -> Handler_799070 (@48CDF0).
	static void State_79DF00(ScriptThread* thread, void*)
	{
		InstallPair(thread, &Handler_79DEA0, -1, &Handler_799070, false);
	}

	//  Purpose: paired state for method 0x13A (@0x7994F0, objdump):
	//  when Helper_7991D0 returns non-zero, installs Handler_798F60 ->
	//  Handler_799070 (@48CE10); faithful to objdump.
	static void State_7994F0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int scratch[2] = {0, 0};
		if (node && Helper_7991D0(thread, scratch))
		{
			Scriptbaked* script = Scriptbaked::GetGlobalScriptByName("prop_move_ctrl");
			thread->StoreMethodInformation(&Handler_798F60, 0, &Handler_799070,
			                               node, script);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: native @0x7991D0 helper (cdecl (thread, scratch)):
	//  resolves the movement node's current target from its parameters
	//  into the scratch buffer. Non-trivial; modelled as a helper that
	//  writes back the node at params+0x0C (port-side approximation).
	static bool Helper_7991D0(ScriptThread*, void* scratch)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!scratch || !node || !node->m_Parameters)
			return false;
		*(Node**)scratch = (Node*)(uintptr_t)node->m_Parameters[0x0c / sizeof(uint32_t)];
		return true;
	}

	//  Purpose: paired state for method 0x13C (@0x798FD0, objdump):
	//  runs ClearNodePairIfTaggedForUnload (@629490) on params+0xAC
	//  under CommonScriptNode, journals _86B4B0(0x1A), and on no
	//  callstack ref repeats for params+0xB0 with _86B4B0(0x1B);
	//  faithful to objdump.
	static void State_798FD0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			for (int i = 0; i < 2; ++i)
			{
				const int off = (i == 0) ? 0xac : 0xb0;
				if (i == 1 && thread->HasCallStackRef())
					break;
				uint32_t pair[2] = {params[off / sizeof(uint32_t)], 0};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
				node->_86B4B0(i == 0 ? 0x1a : 0x1b);
				params[off / sizeof(uint32_t)] = pair[0];
			}
			ScriptThread::CurrentScriptNode = node;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x24B (@0x79DF90, objdump):
	//  installs Handler_799540 -> Handler_799ED0 (@48CDF0).
	static void State_79DF90(ScriptThread* thread, void*)
	{
		InstallPair(thread, &Handler_799540, -1, &Handler_799ED0, false);
	}

	//  Purpose: paired state for method 0x2EA (@0x7991A0, objdump):
	//  installs Handler_7990E0 -> null, null node/script (@48CDF0).
	static void State_7991A0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7990E0, -1, nullptr,
		                               nullptr, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2EC (@0x79DF30, objdump):
	//  installs Handler_79DEA0 -> Handler_79DEA0 (@48CDF0).
	static void State_79DF30(ScriptThread* thread, void*)
	{
		InstallPair(thread, &Handler_79DEA0, -1, &Handler_79DEA0, false);
	}

	//  Purpose: paired state for method 0x2ED (@0x7998A0, objdump):
	//  clears SleepRealTime (bit 25) and sets frame-wait deadline -1;
	//  faithful to objdump.
	static void State_7998A0(ScriptThread* thread, void*)
	{
		thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for the first method 0x2EE registration
	//  (@0x79DFF0, objdump): installs Handler_799ED0 ->
	//  Handler_79BB30 (@48CDF0).
	static void State_79DFF0(ScriptThread* thread, void*)
	{
		InstallPair(thread, &Handler_799ED0, -1, &Handler_79BB30, false);
	}

	//  Purpose: paired state for the second method 0x2EE registration
	//  (@0x79DF60, objdump): installs Handler_799540 ->
	//  Handler_79BB30 (@48CDF0).
	static void State_79DF60(ScriptThread* thread, void*)
	{
		InstallPair(thread, &Handler_799540, -1, &Handler_79BB30, false);
	}

	//  Purpose: paired state for method 0x2EF (@0x79DFC0, objdump):
	//  installs Handler_799540 -> Handler_799930 (@48CDF0).
	static void State_79DFC0(ScriptThread* thread, void*)
	{
		InstallPair(thread, &Handler_799540, -1, &Handler_799930, false);
	}

	//  Purpose: paired state for method 0x2F0 (@0x7998C0, objdump):
	//  installs Handler_799540 -> Handler_7990E0 (@48CDF0).
	static void State_7998C0(ScriptThread* thread, void*)
	{
		InstallPair(thread, &Handler_799540, -1, &Handler_7990E0, false);
	}

	//  Purpose: paired state for method 0x2F1 (@0x7998F0, objdump):
	//  journals _86B4B0(0x23), zeroes params+0xD8 and installs
	//  Handler_799540 -> null (@48CDF0).
	static void State_7998F0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0x23);
			*(float*)&node->m_Parameters[0xd8 / sizeof(uint32_t)] = 0.0f;
		}
		InstallPair(thread, &Handler_799540, -1, nullptr, false);
	}

	//  Purpose: paired state for method 0x2F2 (@0x79F930, objdump,
	//  105 lines): large movement state; approximated transition.
	static void State_79F930(ScriptThread* thread, void*)
	{
		InstallPair(thread, &Handler_799540, -1, &Handler_799930, false);
	}

	//  Purpose: paired state for method 0x2F3 (@0x79C6D0, objdump):
	//  journals _86B4B0(0x15), copies args[0] into params+0x98;
	//  faithful to objdump.
	static void State_79C6D0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && args)
		{
			node->_86B4B0(0x15);
			node->m_Parameters[0x98 / sizeof(uint32_t)] = *(const uint32_t*)args;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2F4 (@0x7A05A0, objdump,
	//  33 lines): journals params+0xAC/0xB0/0x22 and stores args[0..2]
	//  into them; approximated by the first two stores.
	static void State_7A05A0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && args)
		{
			const uint32_t* data = (const uint32_t*)args;
			node->_86B4B0(0x1a);
			node->m_Parameters[0xac / sizeof(uint32_t)] = data[0];
			node->_86B4B0(0x1b);
			node->m_Parameters[0xb0 / sizeof(uint32_t)] = data[1];
			node->_86B4B0(0x22);
			node->m_Parameters[0xb4 / sizeof(uint32_t)] = data[2];
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("prop_move_ctrl", "Node", false, true);

		//  *(inst+0x60) = FUN_00798F60 (objdump @0x7A0658).
		inst->SetField60(&Handler_798F60);

		inst->AddMember(0xa4e, nullptr, 0);
		inst->AddMember(0xa4f, nullptr, 0);
		inst->AddMember(0xa50, nullptr, 0);
		inst->AddMember(0xa51, nullptr, 0);
		inst->AddMember(0xa52, nullptr, 0);
		inst->AddMember(0xa53, nullptr, 0);
		inst->AddMember(0xa54, nullptr, 0);
		inst->AddMember(0xa55, nullptr, 0);
		inst->AddMember(0xa56, nullptr, 0);
		inst->AddMember(0xa57, nullptr, 0);
		inst->AddMember(0xa58, nullptr, 0);
		inst->AddMember(0xa59, nullptr, 0);
		inst->AddMember(0xa5a, nullptr, 0);
		inst->AddMember(0xa5b, nullptr, 0);
		inst->AddMember(0xa5c, nullptr, 0);
		inst->AddMember(0x7e9, nullptr, 0);
		inst->AddMember(0xa5d, nullptr, 0);
		inst->AddMember(0x10e, nullptr, 0);
		inst->AddMember(0xa5e, nullptr, 0);
		inst->AddMember(0xa5f, nullptr, 0);
		inst->AddMember(0x9d5, nullptr, 0);
		inst->AddMember(0xa60, nullptr, 0);
		inst->AddMember(0xa61, nullptr, 0);
		inst->AddMember(0xa62, nullptr, 0);
		inst->AddMember(0xa63, (char*)"0.000000", 0);
		inst->AddMember(0xa64, (char*)"0.020000", 0);
		inst->AddMember(0xa65, nullptr, 0);
		inst->AddMember(0xa66, nullptr, 0);
		inst->AddMember(0xa67, nullptr, 0);
		inst->AddMember(0xa68, nullptr, 0);
		inst->AddMember(0xa69, nullptr, 0);
		inst->AddMember(0xa6a, nullptr, 0);
		inst->AddMember(0xa6b, nullptr, 0);
		inst->AddMember(0xa6c, nullptr, 0);
		inst->AddMember(0xa6d, nullptr, 0);
		inst->AddMember(0xa6e, nullptr, 0);
		inst->AddMember(0xa6f, (char*)"false", 0);

		//  Method registrations in Create (observed, 17 entries).
		inst->AddMethod(0x93, &Handler_798F60, &State_79F770);
		inst->AddMethod(0x11e, &Handler_799070, &State_79F900);
		inst->AddMethod(0x11f, &Handler_79DEA0, &State_79DF00);
		inst->AddMethod(0x13a, &Handler_798F60, &State_7994F0);
		inst->AddMethod(0x13c, &Handler_798F60, &State_798FD0);
		inst->AddMethod(0x24b, &Handler_799540, &State_79DF90);
		inst->AddMethod(0x2ea, &Handler_7990E0, &State_7991A0);
		inst->AddMethod(0x2ec, &Handler_79DEA0, &State_79DF30);
		inst->AddMethod(0x2ed, &Handler_799540, &State_7998A0);
		inst->AddMethod(0x2ee, &Handler_799ED0, &State_79DFF0);
		inst->AddMethod(0x2ee, &Handler_799540, &State_79DF60);
		inst->AddMethod(0x2ef, &Handler_799540, &State_79DFC0);
		inst->AddMethod(0x2f0, &Handler_799540, &State_7998C0);
		inst->AddMethod(0x2f1, &Handler_799540, &State_7998F0);
		inst->AddMethod(0x2f2, &Handler_799540, &State_79F930);
		inst->AddMethod(0x2f3, &Handler_79BB30, &State_79C6D0);
		inst->AddMethod(0x2f4, &Handler_7990E0, &State_7A05A0);

		//  Local registrations in Create (observed, 40 entries).
		inst->AddLocal(&Handler_798F60, nullptr);
		inst->AddLocal(&Handler_799070, nullptr);
		inst->AddLocal(&Handler_79DEA0, nullptr);
		inst->AddLocal(&Handler_799540, tEntity);
		inst->AddLocal(&Handler_799540, tTRUTH);
		inst->AddLocal(&Handler_799930, tVECTOR);
		inst->AddLocal(&Handler_799930, tNUMBER);
		inst->AddLocal(&Handler_799ED0, tTRUTH);
		inst->AddLocal(&Handler_799ED0, tTRUTH);
		inst->AddLocal(&Handler_799ED0, tVECTOR);
		inst->AddLocal(&Handler_799ED0, tVECTOR);
		inst->AddLocal(&Handler_799ED0, tVECTOR);
		inst->AddLocal(&Handler_799ED0, tEntity);
		inst->AddLocal(&Handler_799ED0, tVECTOR);
		inst->AddLocal(&Handler_799ED0, tVECTOR);
		inst->AddLocal(&Handler_799ED0, tTRUTH);
		inst->AddLocal(&Handler_79BB30, tTRUTH);
		inst->AddLocal(&Handler_79BB30, tNUMBER);
		inst->AddLocal(&Handler_79E020, tINTEGER);
		inst->AddLocal(&Handler_79E020, tNUMBER);
		inst->AddLocal(&Handler_79E020, tTRUTH);
		inst->AddLocal(&Handler_79E020, tTRUTH);
		inst->AddLocal(&Handler_79E020, tVECTOR);
		inst->AddLocal(&Handler_79E020, tNUMBER);
		inst->AddLocal(&Handler_79E020, tNUMBER);
		inst->AddLocal(&Handler_79E020, tINTEGER);
		inst->AddLocal(&Handler_79C700, tTRUTH);
		inst->AddLocal(&Handler_79C700, tVECTOR);
		inst->AddLocal(&Handler_79C700, tVECTOR);
		inst->AddLocal(&Handler_79C700, tVECTOR);
		inst->AddLocal(&Handler_79C700, tNUMBER);
		inst->AddLocal(&Handler_79C700, tNUMBER);
		inst->AddLocal(&Handler_79C700, tNUMBER);
		inst->AddLocal(&Handler_79FAE0, tNUMBER);
		inst->AddLocal(&Handler_79FAE0, tVECTOR);
		inst->AddLocal(&Handler_79FAE0, tNUMBER);
		inst->AddLocal(&Handler_79FAE0, tNUMBER);
		inst->AddLocal(&Handler_79FAE0, tNUMBER);
		inst->AddLocal(&Handler_79FAE0, tNUMBER);
		inst->AddLocal(&Handler_79FAE0, tVECTOR);
		inst->AddLocal(&Handler_7990E0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

prop_move_ctrl::Create();
