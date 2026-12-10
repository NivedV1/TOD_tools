class LightFlashPlaceholder : public Scriptbaked
{
public:
	//  Purpose: direct script send (@0x869E60 thunk): forwards to the
	//  target node's script _48A7E0(node, scriptId, args); null
	//  guards are port-side (bird_root SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: native 0x62E140 helper (same as bird_root
	//  Helper_62E140): bail when target == CurrentScriptNode
	//  params[0x84], params[0x88] != 0, or target == 0; else target
	//  SetFlags((flags & 0xFFE) | 1) (sets the Disable bit 0).
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xffe) | 1));
	}

	//  Purpose: park thread handler for the LightFlashPlaceholder
	//  script (light flash placeholder; states wire its loop-sound
	//  emitter). Handler @0x7293D0 (field_60; thread handler for
	//  methods 0x13A/0x13C; objdump): no AdjustStackSize on state 0,
	//  states 1/2 pop via @48E8F0(2), no decrement on pops, park
	//  epilogue.
	static void Handler_7293D0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13C (@0x729440, objdump):
	//  when the parent node (m_Parent, [node+0x40]) is tagged for
	//  unload (@88D490 GetIsTaggedForUnload): sends -7 (@869E60) with
	//  {node} to CacheScriptNode params[0x2AC]; gate; sends -2
	//  (null args) to params+0x10 node; gate; SetParent
	//  (@88E9A0) to the Cache params[0x2AC] node. Ends
	//  DecreaseStateMessageCount (regular call).
	static void State_729440(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		if (node->m_Parent->GetIsTaggedForUnload())
		{
			Node* cache2AC = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x2AC / sizeof(uint32_t)];
			int buf[1] = {(int)(uintptr_t)node};
			SendScript(cache2AC, -7, buf);
			if (!thread->HasCallStackRef())
			{
				Node* target = (Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)];
				SendScript(target, -2, nullptr);
				if (!thread->HasCallStackRef())
					node->SetParent(cache2AC);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x7294C0, objdump):
	//  Helper_62E140(thread, &pair{node}) under CommonScriptNode
	//  (left set as native); gate on thread+0x3C; FindNode
	//  ("LoopSoundEmitter" @9C6308) on this node; _86B4B0(3);
	//  params+0x10 = found node. Ends DecreaseStateMessageCount
	//  (regular call).
	static void State_7294C0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int pair[2] = {(int)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, pair);
		if (!thread->HasCallStackRef())
		{
			int args[2] = {0, (int)"LoopSoundEmitter"};
			node->FindNode_Impl(args);
			node->_86B4B0(3);
			node->m_Parameters[0x10 / sizeof(uint32_t)] = (uint32_t)args[0];
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("LightFlashPlaceholder", "Node", false, false);
		
		inst->AddMember(0xaaa, nullptr, 0);
		inst->AddMember(0xaab, nullptr, 0);
		inst->AddMember(0x91b, nullptr, 0);
		inst->AddMember(0xaac, nullptr, 0);
		//  *(inst+0x60) = FUN_007293D0 (objdump @0x729550, observed).
		inst->SetField60(&Handler_7293D0);

		//  Method registrations in @0x729550 (observed): 0x13A (thread
		//  @7293D0, state @7294C0), 0x13C (thread @7293D0, state @729440).
		inst->AddMethod(0x13a, &Handler_7293D0, &State_7294C0);
		inst->AddMethod(0x13c, &Handler_7293D0, &State_729440);

		//  Local registration in @0x729550 (observed): (@7293D0, null).
		inst->AddLocal(&Handler_7293D0, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

LightFlashPlaceholder::Create();