class barrel_respawn_manager : public Scriptbaked
{
public:
	//  Park thread handler @0x495DF0 (field_60; thread handler for method
	//  0x13B; REA observed FUN_00495df0): AdjustStackSize(1) on state 0,
	//  states 1/2 pop via @48E8F0(2), stack size decremented by 1 on the
	//  pop paths, park epilogue (state=1, Sleeping set, scene-time sync,
	//  sleep-until -1).
	static void Handler_495DF0(ScriptThread* thread)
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

	//  Deferred local proc @0x495E70 (tINTEGER local; transition target
	//  stored by State_496960): ~0xAF0-byte handler (676 instructions from
	//  objdump) with no Ghidra procedure in the REA inventory, so it
	//  cannot be decompiled faithfully yet. Stubbed empty and NOT
	//  registered; method 0x13B is likewise unregistered until this local
	//  is ported from disassembly.
	static void Handler_495E70(ScriptThread*)
	{
	}

	//  Paired state handler for method 0x13B (@0x496960, objdump):
	//  clears three lists via PerformOperation(3) on
	//  GlobalScriptsArray[65]/[380]/[25] keyed by params+0x04/+0x08/+0x0C
	//  (each preceded by _86B4B0(0/1/2)), then walks the node's
	//  m_FirstChild/m_NextSibling chain in local slot 0: children passing
	//  HasPropertyId(Cache params[0xD4] != 0) and HasPropertyId(3) are
	//  pushed via PerformOperation(9) -- {child, params+0x04} to list 65,
	//  {worldpos xyz, params+0x08} (@88CA80 GetWorldPos) to list 380,
	//  {world orient quat, params+0x0C} (@88CAE0 GetWorldOrient) to
	//  list 25 -- gated on thread+0x3C after the 2nd/3rd pushes. Ends
	//  with StoreMethodInformation(@48CE10: field_4=0) pairing @495DF0 ->
	//  @495E70, then DecreaseStateMessageCount. NOTE: not registered
	//  (see Handler_495E70 deferral above).
	static void State_496960(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		DataType* list65 = (DataType*)GlobalScriptsArray[65];
		DataType* list380 = (DataType*)GlobalScriptsArray[380];
		DataType* list25 = (DataType*)GlobalScriptsArray[25];

		node->_86B4B0(0);
		{
			int v = (int)parameters[0x04 / sizeof(uint32_t)];
			list65->PerformOperation(3, &v);
		}
		node->_86B4B0(1);
		{
			int v = (int)parameters[0x08 / sizeof(uint32_t)];
			list380->PerformOperation(3, &v);
		}
		node->_86B4B0(2);
		{
			int v = (int)parameters[0x0C / sizeof(uint32_t)];
			list25->PerformOperation(3, &v);
		}

		Node* child = node->m_FirstChild;
		thread->CurrentLocalSlot(0) = (int)(uintptr_t)child;
		while (child)
		{
			int ga[2] = {0, (int)CacheScriptNode->m_Parameters[0xD4 / sizeof(uint32_t)]};
			child->HasPropertyId(ga);
			if (ga[0] != 0)
			{
				int ga2[2] = {0, 3};
				child->HasPropertyId(ga2);
				if (ga2[0] != 0)
				{
					node->_86B4B0(0);
					int buf65[2] = {(int)(uintptr_t)child, (int)parameters[0x04 / sizeof(uint32_t)]};
					list65->PerformOperation(9, buf65);

					node->_86B4B0(1);
					Vector4f wp;
					child->GetWorldPos(wp);
					const float* wf = (const float*)&wp;
					int buf380[4] = {*(int*)&wf[0], *(int*)&wf[1], *(int*)&wf[2],
					                 (int)parameters[0x08 / sizeof(uint32_t)]};
					list380->PerformOperation(9, buf380);

					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}

					node->_86B4B0(2);
					int orient[4] = {0, 0, 0, 0};
					child->GetWorldOrient(orient);
					int buf25[5] = {orient[0], orient[1], orient[2], orient[3],
					                (int)parameters[0x0C / sizeof(uint32_t)]};
					list25->PerformOperation(9, buf25);

					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
			}

			child = child->m_NextSibling;
			thread->CurrentLocalSlot(0) = (int)(uintptr_t)child;
		}

		thread->StoreMethodInformation(&Handler_495DF0, 0, &Handler_495E70,
		                               node,
		                               Scriptbaked::GetGlobalScriptByName("barrel_respawn_manager"));
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("barrel_respawn_manager", "Node", false, true);

		//  *(inst+0x60) = FUN_00495DF0 (REA @0x496B90, observed).
		inst->SetField60(&Handler_495DF0);

		inst->AddMember(0x132d, nullptr, 0);
		inst->AddMember(0x132e, nullptr, 0);
		inst->AddMember(0x132f, nullptr, 0);
		inst->AddMember(0x1330, (char*)"0", 0);

		//  Method registration in @0x496B90 (observed): 0x13B (thread
		//  @495DF0, state @496960). NOT registered yet: the state's tail
		//  transitions to the unported @495E70 local (see above).
		//  Local registrations in @0x496B90 (observed): (@495DF0, tEntity)
		//  registered here; (@495E70, tINTEGER) deferred with method 0x13B.
		inst->AddLocal(&Handler_495DF0, tEntity);

		inst->CalculateSize();

		return inst;
	};
};

barrel_respawn_manager::Create();
