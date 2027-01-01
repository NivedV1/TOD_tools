class AA_chain_gun_AICtrl : public Scriptbaked
{
public:
	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out). Used by
	//  State_493AB0 to read the parent node's properties 3 and 4.
	//  Out is zeroed first (native passes an uninitialized stack
	//  slot; a missing property leaves zero here, camera_system
	//  PollWord_869E80 precedent). Null guards are port-side.
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: park thread handler for the AA chain gun AI control
	//  script (@0x493910, field_60 and thread handler for method
	//  0x11E; objdump): state 0 falls straight into the park
	//  epilogue, states 1/2 pop via @48E8F0(2) when a saved
	//  callstack ref exists, any other state pops the callstack.
	//  No AdjustStackSize and no stack-size decrement (unlike
	//  AI_track @0x493C40). Park epilogue: state=1, Sleeping set
	//  (SleepRealTime cleared), scene-time sync, sleep-until -1.
	static void Handler_493910(ScriptThread* thread)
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

	//  Purpose: park thread handler installed by the 0x11E init
	//  state (@0x493980, thread handler for method 0x522;
	//  objdump): byte-identical body to Handler_493910 above
	//  (state 0 parks, states 1/2 pop via @48E8F0(2), default
	//  pops the callstack, same park epilogue). Kept as its own
	//  function because the binary registers and stores it as a
	//  distinct thread-handler pointer.
	static void Handler_493980(ScriptThread* thread)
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

	//  Purpose: wait-forever thread proc (@0x4939F0, local-only
	//  registration; installed by State_493A40's phase -1 store
	//  after the 0x522 timer fires; objdump): state 0 sets
	//  state=1 and sleeps forever via SetSleepTime(-1.0f, false)
	//  @48F2E0; states 1/2 try pop via @48E8F0(2) and only a
	//  result of 1 returns (stays parked), every other path
	//  (no saved ref, result -1/other, default state) pops the
	//  callstack. Unlike the park handlers there is no park
	//  epilogue fallthrough.
	static void Proc_4939F0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: paired state handler for method 0x522 (@0x493A40,
	//  objdump): the chain-gun timer tick. Journals marker 1 on
	//  the current node (_86B4B0), adds *(float*)args to the
	//  params+0x08 accumulator, and while the accumulator is
	//  still below the params+0x04 threshold (native comiss jb)
	//  just runs the DecreaseStateMessageCount tail. On reaching
	//  the threshold it fires TriggerGlobalScript(0x218, nullptr)
	//  @86A340 on the parent node ([node+0x40], m_Parent); if the
	//  trigger left no saved callstack ref it then installs
	//  Handler_493980 -> Proc_4939F0 via StoreMethodInformation
	//  phase -1 (@48CDF0, script GlobalScriptsArray[127] @A3B9A0).
	//  The DecreaseStateMessageCount tail runs on every path.
	//  Null guards on node/params/args/parent are port-side
	//  (native dereferences all of them unchecked).
	static void State_493A40(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(1);

		float accumulated = 0.0f;
		float threshold = 0.0f;
		if (node && node->m_Parameters)
		{
			accumulated = *(float*)&node->m_Parameters[0x08 / sizeof(uint32_t)];
			if (args)
				accumulated += *(const float*)args;
			threshold = *(float*)&node->m_Parameters[0x04 / sizeof(uint32_t)];
			*(float*)&node->m_Parameters[0x08 / sizeof(uint32_t)] = accumulated;
		}

		if (accumulated >= threshold)
		{
			if (Node* parent = node ? node->m_Parent : nullptr)
				parent->TriggerGlobalScript(0x218, nullptr);
			if (!thread->HasCallStackRef())
			{
				thread->StoreMethodInformation(&Handler_493980, -1, &Proc_4939F0,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[127]);
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x11E (@0x493AB0,
	//  objdump): one-shot init that chooses the 0x522 timer
	//  threshold (params+0x04). Polls parent property 3
	//  (@869E80); when non-zero the threshold is parent property
	//  4. Otherwise it journals Cache marker 0xD0 (_86B4B0),
	//  reads element 1 of the Cache params+0x3C0 list(entity)
	//  (GlobalScriptsArray[65] @A3B8A8; native indexes the raw
	//  list with the type's element-size field at +0x24, which
	//  is 1 for list(entity) -- the LargeAntiAirChainGun entry
	//  init_cache fills at index 1) via PerformOperation(10)
	//  (op10 pointer-array convention, gated on a non-zero list
	//  handle port-side), and polls that node's property 0x619
	//  (@86A6A0 GetScriptEntityPropertyValue). Both branches
	//  journal marker 0 (_86B4B0) on the current node, store the
	//  polled word as the float threshold, then install
	//  Handler_493910 -> Handler_493980 via StoreMethodInformation
	//  phase 0 (@48CE10, script GlobalScriptsArray[127]) and run
	//  the DecreaseStateMessageCount tail. The native argument
	//  word is never read. Null guards are port-side.
	static void State_493AB0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* parent = node ? node->m_Parent : nullptr;

		uint32_t slot = 0;
		uint32_t poll3 = 0;
		PollWord_869E80(parent, 3, poll3);

		if (poll3 != 0)
		{
			PollWord_869E80(parent, 4, slot);
			if (node)
				node->_86B4B0(0);
		}
		else
		{
			uint32_t listHandle = 0;
			if (CacheScriptNode)
			{
				CacheScriptNode->_86B4B0(0xD0);
				if (CacheScriptNode->m_Parameters)
					listHandle = CacheScriptNode->m_Parameters[0x3C0 / sizeof(uint32_t)];
			}

			Node* element = nullptr;
			DataType* list65 = (DataType*)GlobalScriptsArray[65];
			if (list65 && listHandle)
			{
				uint32_t elementWord = 0;
				int index = 1;
				int* pp[3] = {(int*)&elementWord, &index, (int*)&listHandle};
				list65->PerformOperation(10, pp); //  [](integer)
				element = (Node*)(uintptr_t)elementWord;
			}

			if (element)
				element->GetScriptEntityPropertyValue(0x619, (uint8_t*)&slot);
			if (node)
				node->_86B4B0(0);
		}

		if (node && node->m_Parameters)
			*(float*)&node->m_Parameters[0x04 / sizeof(uint32_t)] = *(float*)&slot;

		thread->StoreMethodInformation(&Handler_493910, 0, &Handler_493980,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[127]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("AA_chain_gun_AICtrl", "Node", false, true);
		
		inst->AddMember(0x619, nullptr, 0);
		inst->AddMember(0x618, nullptr, 0);
		//  *(inst+0x60) = FUN_00493910 (objdump @0x493B70, observed).
		inst->SetField60(&Handler_493910);

		//  Method registrations in @0x493B70 (observed; AddMethod
		//  @48A690 push order is state, thread, id): 0x11E (thread
		//  @493910, state @493AB0), 0x522 (thread @493980, state
		//  @493A40).
		inst->AddMethod(0x11e, &Handler_493910, &State_493AB0);
		inst->AddMethod(0x522, &Handler_493980, &State_493A40);

		//  Local registrations in @0x493B70 (observed; AddLocal
		//  @48A700(proc, 0) x3, all null types).
		inst->AddLocal(&Handler_493910, nullptr);
		inst->AddLocal(&Handler_493980, nullptr);
		inst->AddLocal(&Proc_4939F0, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

AA_chain_gun_AICtrl::Create();