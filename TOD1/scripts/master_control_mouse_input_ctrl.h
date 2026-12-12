class master_control_mouse_input_ctrl : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (camera_move_ctrl precedent).
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: park thread handler @0x74D0D0 (field_60; thread
	//  handler for method 0x161; objdump): state 0 falls straight
	//  into the park epilogue, states 1/2 pop via @48E8F0(2) when
	//  a saved callstack ref exists, any other state pops the
	//  callstack. No AdjustStackSize and no stack-size decrement
	//  (CollisionWarning Handler_61DDE0 shape).
	static void Handler_74D0D0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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

	//  Purpose: park thread handler @0x74D140 (thread handler for
	//  methods 0x3FF/0x400/0x401; objdump): byte-identical body to
	//  Handler_74D0D0 above. Kept as its own function because the
	//  binary registers and stores it as a distinct pointer.
	static void Handler_74D140(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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

	//  Purpose: paired state for method 0x3FF (@0x74D1B0,
	//  objdump): builds pair = {current node, params+0x04 word};
	//  when the Cache params+0x264 node's params+0x50 word is null,
	//  direct-sends script -26 (@869E60) with the pair to the node
	//  at Cache params+0x254 -> params+0x5C; otherwise triggers
	//  global 0x3C3 (@86A340) with the pair on that node's
	//  params+0x30 node. Always ends with
	//  DecreaseStateMessageCount.
	static void State_74D1B0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node ? node->m_Parameters : nullptr;
		Node* chainNode = ParamNode(CacheScriptNode, 0x264);
		uint32_t* chainParams = chainNode ? chainNode->m_Parameters : nullptr;
		const uint32_t chainWord50 = chainParams ? chainParams[0x50 / sizeof(uint32_t)] : 0;

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node,
		                    parameters ? parameters[0x04 / sizeof(uint32_t)] : 0};
		if (chainWord50 == 0)
		{
			Node* fallback = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x5C);
			SendScript_869E60(fallback, -26, pair);
		}
		else if (Node* target = chainParams ? (Node*)(uintptr_t)chainParams[0x30 / sizeof(uint32_t)] : nullptr)
		{
			target->TriggerGlobalScript(0x3C3, pair);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x400 (@0x74D230,
	//  objdump): builds pair = {current node, params+0x08 word};
	//  when the Cache params+0x264 node's params+0x50 word is
	//  null, direct-sends script -26 (@869E60) with the pair to
	//  the Cache params+0x254 -> params+0x5C node; otherwise
	//  triggers global 0x3C3 (@86A340) with the pair on that
	//  node's params+0x30 node, then (when the thread has no
	//  saved callstack ref) triggers global 0x3FE with pair[0]
	//  zeroed on the same target. Always ends with
	//  DecreaseStateMessageCount.
	static void State_74D230(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node ? node->m_Parameters : nullptr;
		Node* chainNode = ParamNode(CacheScriptNode, 0x264);
		uint32_t* chainParams = chainNode ? chainNode->m_Parameters : nullptr;
		const uint32_t chainWord50 = chainParams ? chainParams[0x50 / sizeof(uint32_t)] : 0;

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node,
		                    parameters ? parameters[0x08 / sizeof(uint32_t)] : 0};
		if (chainWord50 == 0)
		{
			Node* fallback = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x5C);
			SendScript_869E60(fallback, -26, pair);
		}
		else if (Node* target = chainParams ? (Node*)(uintptr_t)chainParams[0x30 / sizeof(uint32_t)] : nullptr)
		{
			target->TriggerGlobalScript(0x3C3, pair);
			if (!thread->HasCallStackRef())
			{
				pair[0] = 0;
				target->TriggerGlobalScript(0x3FE, pair);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x401 (@0x74D2F0,
	//  objdump): triggers global 0x3FE (@86A340) with a stack word
	//  holding the current node on the Cache params+0x264 node's
	//  params+0x30 node, then DecreaseStateMessageCount.
	static void State_74D2F0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* chainNode = ParamNode(CacheScriptNode, 0x264);
		Node* target = chainNode ? ParamNode(chainNode, 0x30) : nullptr;
		uint32_t argWord = (uint32_t)(uintptr_t)node;
		if (target)
			target->TriggerGlobalScript(0x3FE, &argWord);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired init state for method 0x161 (@0x74D3F0,
	//  objdump): calls the script-local helper @0x74D330 (a
	//  SecuROM slot thunk, jmp [0x12B07C0] -- body unrecoverable
	//  statically, so the call is omitted and documented here),
	//  then installs Handler_74D0D0 -> Handler_74D140 via
	//  StoreMethodInformation (@48CE10, dummy
	//  GlobalScriptsArray[128] @0xA3B9A4) when the thread has no
	//  saved callstack ref, and always ends with
	//  DecreaseStateMessageCount.
	static void State_74D3F0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_74D0D0, 0, &Handler_74D140,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[128]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_mouse_input_ctrl", "Node", false, true);
		
		inst->AddMember(0xcdf, (char*)"0", 0);
		inst->AddMember(0xce0, (char*)"0", 0);
		inst->AddMember(0xce1, (char*)"0", 0);
		inst->AddMember(0xc50, (char*)"0", 0);
		inst->AddMember(0xc5a, (char*)"0.800000 0.140000 0.000000", 0);
		inst->AddMember(0xc5c, (char*)"1.000000 1.000000 1.000000", 0);
		inst->AddMember(0xc5b, nullptr, 0);
		inst->AddMember(0xce2, (char*)"0", 0);

		//  Native ctor @0x74D430 (objdump): field_60 = 0x74D0D0;
		//  AddMethod @48A690 (state, thread, id): 0x161 (thread
		//  0x74D0D0, state 0x74D3F0), 0x3FF/0x400/0x401 (thread
		//  0x74D140, states 0x74D1B0/0x74D230/0x74D2F0); AddLocal
		//  @48A700 x2 (type 0: proc 0x74D0D0, proc 0x74D140).
		inst->SetField60(&Handler_74D0D0);
		inst->AddMethod(0x161, &Handler_74D0D0, &State_74D3F0);
		inst->AddMethod(0x3ff, &Handler_74D140, &State_74D1B0);
		inst->AddMethod(0x400, &Handler_74D140, &State_74D230);
		inst->AddMethod(0x401, &Handler_74D140, &State_74D2F0);
		inst->AddLocal(&Handler_74D0D0, nullptr);
		inst->AddLocal(&Handler_74D140, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_mouse_input_ctrl::Create();
