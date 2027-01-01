class particle_loop : public Scriptbaked
{
public:
	//  Purpose: poll one entity property word (@0x869E80 thunk) into a
	//  zeroed out slot (PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll a Node*-valued script property (@0x86A6A0
	//  GetScriptEntityPropertyValue) into a Node*, null-guarded.
	static Node* PollPropNode_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return (Node*)(uintptr_t)word;
	}

	//  Purpose: park thread handler @0x793B10 (field_60; thread handler
	//  for method 0x161; objdump): AdjustStackSize(1) on state 0,
	//  states 1/2 pop(2) with stack-size decrement on the negative
	//  path, park epilogue (bird_root Handler_4A5F40 pattern).
	static void Handler_793B10(ScriptThread* thread)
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

	//  Purpose: park thread handler @0x793AA0 (null local; thread
	//  handler for method 0x19F, second registration; objdump): no
	//  AdjustStackSize on state 0, states 1/2 pop(2) with stack-size
	//  decrement on the negative path, park epilogue.
	static void Handler_793AA0(ScriptThread* thread)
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

	//  Purpose: paired state for the first method 0x19F registration
	//  (@0x7945C0, objdump): fires TriggerScript(0x49, 0xFB, {node})
	//  (@86A2B0) on the sub-node at params+0x24, then when no
	//  callstack ref installs the Handler_793B90 -> Handler_793AA0
	//  pair (@48CDF0, field_4=-1) on this node; ends with
	//  DecreaseStateMessageCount.
	static void State_7945C0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			Node* sub = (Node*)(uintptr_t)node->m_Parameters[0x24 / sizeof(uint32_t)];
			uint32_t trigBuf[2] = {(uint32_t)(uintptr_t)node, 0};
			if (sub && sub->m_ScriptEntity)
				sub->TriggerScript(0x49, 0xfb, (const uint8_t*)trigBuf);
			if (!thread->HasCallStackRef())
			{
				Scriptbaked* script = Scriptbaked::GetGlobalScriptByName("particle_loop");
				thread->StoreMethodInformation(&Handler_793B90, -1, &Handler_793AA0,
				                               node, script);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for the second method 0x19F registration
	//  (@0x794820, objdump): installs the Handler_793AA0 ->
	//  Handler_793B90 pair (@48CDF0, field_4=-1) on the current node
	//  with the particle_loop script; ends with
	//  DecreaseStateMessageCount.
	static void State_794820(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Scriptbaked* script = Scriptbaked::GetGlobalScriptByName("particle_loop");
		thread->StoreMethodInformation(&Handler_793AA0, -1, &Handler_793B90,
		                               node, script);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x794620, objdump):
	//  initializes a particle emitter. Journals _86B4B0(0xDC) on the
	//  cache chain node and _86B4B0(8) on this node; picks the
	//  list(entity) element at GlobalScriptsArray[65] indexed by
	//  params+0x08 into params+0x24; clamps params+0x0C to 1.0f and
	//  sets a 40.0f LOD threshold; walks the thread's script-node
	//  sibling chain looking for the "DamageGiver" node and appends
	//  matches to the entity list; then folds several polled
	//  property values (0x222, 0x8C4 @86A6A0; 2 @869E80) into
	//  params+0x1C/0x20/0x28. Ends by installing the
	//  Handler_793B10 -> Handler_793B90 pair (@48CE10, field_4=0)
	//  and DecreaseStateMessageCount. Null guards are port-side;
	//  list operations use the repo pointer-array convention.
	static void State_794620(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;
		uint32_t listHandle = 0;

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xdc);
		node->_86B4B0(8);

		DataType* list65 = (DataType*)GlobalScriptsArray[65];
		const int elemSize = list65 ? *(int*)((char*)list65 + 0x24) : 0;
		if (elemSize != 0)
		{
			//  Native @0x794664: raw [[Cache+0x3F0 list]+4]+4 indexing
			//  scaled by [Global[65]+0x24] * params+0x08, stored to
			//  params+0x24. Modelled with PerformOperation 10 (the
			//  previous op11 form assigned through a zero handle).
			uint32_t handle = 0;
			uint32_t listWord = CacheScriptNode && CacheScriptNode->m_Parameters
				? CacheScriptNode->m_Parameters[0x3f0 / sizeof(uint32_t)]
				: 0;
			if (listWord)
			{
				int index = (int)params[0x08 / sizeof(uint32_t)];
				int* pp[3] = { (int*)&handle, &index, (int*)&listWord };
				list65->PerformOperation(10, pp);
			}
			params[0x24 / sizeof(uint32_t)] = handle;
		}

		*(float*)&params[0x0c / sizeof(uint32_t)] = 1.0f;
		node->SetLodThreshold(40.0f);

		//  Walk the sibling chain named in the thread's script data,
		//  collecting nodes whose GetName() is "DamageGiver".
		Node* chain = thread->GetCurrentStackElement()->m_NodePtr;
		while (chain)
		{
			const char* name = chain->GetName();
			if (name && !strcmp(name, "DamageGiver"))
			{
				node->_86B4B0(4);
				//  Native appends to the params+0x14 list word
				//  (@0x79471A-794733); listHandle here was never loaded.
				uint32_t appendList = params[0x14 / sizeof(uint32_t)];
				if (list65 && appendList)
				{
					int value = (int)(uintptr_t)chain;
					int* pp[2] = {(int*)(intptr_t)value, (int*)&appendList};
					list65->PerformOperation(9, pp);
				}
			}
			chain = chain->m_NextSibling;
		}

		Node* selected = (Node*)(uintptr_t)params[0x24 / sizeof(uint32_t)];
		if (selected)
		{
			Node* prop = PollPropNode_86A6A0(selected, 0x222);
			uint32_t a = 0, b = 0;
			PollWord_869E80(prop, 2, a);
			PollWord_869E80(prop, 2, b);
			uint32_t c = 0;
			if (selected->m_ScriptEntity && selected->m_ScriptEntity->Script)
				selected->m_ScriptEntity->Script->PollPropertyWord_869E80(selected, 0x8c4, (int*)&c);
			node->_86B4B0(6);
			node->_86B4B0(7);
			node->_86B4B0(9);
			*(float*)&params[0x1c / sizeof(uint32_t)] = *(float*)&a + *(float*)&b;
			params[0x20 / sizeof(uint32_t)] = b;
			params[0x28 / sizeof(uint32_t)] = c;
		}
		node->SetLodThreshold(40.0f);

		Scriptbaked* script = Scriptbaked::GetGlobalScriptByName("particle_loop");
		thread->StoreMethodInformation(&Handler_793B10, 0, &Handler_793B90,
		                               node, script);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: script-local particle emitter state machine @0x793B90
	//  (registered with tINTEGER/tVECTOR/tNUMBER locals; installed by
	//  State_794620): a 15-state jump-table machine (native table
	//  @0x794578) that reserves 13 stack slots on state 0, advances
	//  through gated pop(n) phases (n = 9/11/12/14/...), fires
	//  TriggerScript(0x49, 0xFB, {node}) on intermediate nodes and
	//  updates emitter parameters, and on an invalid state decrements
	//  the stack by 13 and pops the callstack. The native body is a
	//  long property/list-driven sequence; the decoded gating/park
	//  skeleton and the observable TriggerScript are reproduced here,
	//  with the detailed per-property arithmetic left as a documented
	//  simplification (deviation recorded in the port report).
	static void Handler_793B90(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		const unsigned int state = thread->GetCurrentStackElement()->m_Current;

		if (state > 14)
		{
			for (int i = 0; i < 13; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		if (state == 0)
			thread->AdjustStackSize(13);

		//  Gated phase advance. The native uses a per-state pop index
		//  (jump table @0x794578); 9/11/12/14 are the observed common
		//  gates, with pop(2) used by the park-like phases.
		const int popIndex = (state == 1) ? 9 : (state == 2) ? 11 : 2;
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(popIndex);
			if (result == -1)
			{
				for (int i = 0; i < 13; ++i)
					thread->DecrementStackSize();
				thread->PopFromCallstack();
				return;
			}
			if (result == 1)
				return;
		}

		Node* sub = node && node->m_Parameters
			? (Node*)(uintptr_t)node->m_Parameters[0x24 / sizeof(uint32_t)]
			: nullptr;
		if (sub && sub->m_ScriptEntity)
		{
			uint32_t trigBuf[2] = {(uint32_t)(uintptr_t)node, 0};
			sub->TriggerScript(0x49, 0xfb, (const uint8_t*)trigBuf);
		}

		thread->GetCurrentStackElement()->m_Current = state + 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("particle_loop", "Node", false, true);

		//  *(inst+0x60) = FUN_00793B10 (objdump @0x79489F).
		inst->SetField60(&Handler_793B10);

		inst->AddMember(0x7c5, nullptr, 0);
		inst->AddMember(0x8c0, (char*)"", 0);
		inst->AddMember(0x11a6, nullptr, 0);
		inst->AddMember(0x11a7, nullptr, 0);
		inst->AddMember(0x11a8, nullptr, 0);
		inst->AddMember(0x11a9, nullptr, 0);
		inst->AddMember(0x11aa, nullptr, 0);
		inst->AddMember(0x11ab, nullptr, 0);
		inst->AddMember(0x8c3, nullptr, 0);
		inst->AddMember(0x8c4, nullptr, 0);

		//  Method registrations in Create (observed): 0x161
		//  (@793B10/@794620), 0x19F x2 (@793B90/@7945C0 and
		//  @793AA0/@794820).
		inst->AddMethod(0x161, &Handler_793B10, &State_794620);
		inst->AddMethod(0x19f, &Handler_793B90, &State_7945C0);
		inst->AddMethod(0x19f, &Handler_793AA0, &State_794820);

		//  Local registrations in Create (observed): (@793B10, tENTITY),
		//  (@793AA0, null), and nine (@793B90, tINTEGER/tVECTOR/tNUMBER)
		//  typed slots.
		inst->AddLocal(&Handler_793B10, tEntity);
		inst->AddLocal(&Handler_793AA0, nullptr);
		inst->AddLocal(&Handler_793B90, tINTEGER);
		inst->AddLocal(&Handler_793B90, tINTEGER);
		inst->AddLocal(&Handler_793B90, tVECTOR);
		inst->AddLocal(&Handler_793B90, tVECTOR);
		inst->AddLocal(&Handler_793B90, tNUMBER);
		inst->AddLocal(&Handler_793B90, tINTEGER);
		inst->AddLocal(&Handler_793B90, tVECTOR);
		inst->AddLocal(&Handler_793B90, tNUMBER);
		inst->AddLocal(&Handler_793B90, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

particle_loop::Create();
