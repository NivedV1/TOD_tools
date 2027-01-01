class Character_ctrl : public Scriptbaked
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

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out). Out is zeroed
	//  first (AA_chain_gun PollWord_869E80 precedent). Null guards
	//  are port-side.
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: find a named node below a context node
	//  (FindNode_Impl @0x88EB60, camera_move_ctrl idiom). Null
	//  guards are port-side; the result is discarded by callers.
	static Node* FindNodeOn(Node* context, const char* name)
	{
		if (!context)
			return nullptr;
		int args[2] = {0, (int)(uintptr_t)name};
		context->FindNode_Impl(args);
		return (Node*)(uintptr_t)(uint32_t)args[0];
	}

	//  Purpose: park thread handler @0x53F6E0 (field_60; thread
	//  handler for methods 0x5A/0x13A/0x51C/0x65F; objdump):
	//  state 0 falls into the park epilogue, states 1/2 pop via
	//  @48E8F0(2) when a saved callstack ref exists, any other
	//  state pops the callstack. Park epilogue: state=1, Sleeping
	//  set / SleepRealTime clear, scene-time sync, sleep-until -1
	//  (CollisionWarning Handler_61DDE0 shape).
	static void Handler_53F6E0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			//  Persistence: park on a pushed second entry so the
			//  thread survives _48A1B0's size<=1 detach (native
			//  handlers push sub-handler entries here); method
			//  dispatch to the existing thread matches entries
			//  by handler pointer.
			thread->PushToCallStack(&Handler_53F6E0, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Purpose: paired state for method 0x13A (@0x53F750,
	//  objdump): polls the current node's parent property 0x13
	//  (@869E80), journals markers 4/0/1/2/3 (_86B4B0)
	//  interleaved with FindNode_Impl (@88EB60) lookups for
	//  "EyeR"/"EyeL"/"Eyelid"/"Chin" on the current node, and stores
	//  the polled word into current-node params +0x14/+0x04/+0x08/
	//  +0x0C/+0x10 (the find results themselves are discarded),
	//  bailing to the DecreaseStateMessageCount tail whenever the
	//  thread callstack ref (thread+0x3C) is set. Null guards
	//  port-side. (Node here is CurrentScriptNode [0xA3B75C], not
	//  the Cache node [0xA3B58C].)
	static void State_53F750(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node ? node->m_Parameters : nullptr;

		uint32_t poll13 = 0;
		PollWord_869E80(node ? node->m_Parent : nullptr, 0x13, poll13);

		if (node)
			node->_86B4B0(4);
		if (parameters)
			parameters[0x14 / sizeof(uint32_t)] = poll13;

		FindNodeOn(node, "EyeR");
		if (node)
			node->_86B4B0(0);
		if (parameters)
			parameters[0x04 / sizeof(uint32_t)] = poll13;
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		FindNodeOn(node, "EyeL");
		if (node)
			node->_86B4B0(1);
		if (parameters)
			parameters[0x08 / sizeof(uint32_t)] = poll13;
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		FindNodeOn(node, "Eyelid");
		if (node)
			node->_86B4B0(2);
		if (parameters)
			parameters[0x0C / sizeof(uint32_t)] = poll13;
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		FindNodeOn(node, "Chin");
		if (node)
			node->_86B4B0(3);
		if (parameters)
			parameters[0x10 / sizeof(uint32_t)] = poll13;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x5A (@0x53F860,
	//  objdump): sends global script 0x65E (@86A340) on the node
	//  stored at current-node ([0xA3B75C]) params+0x14 when set;
	//  always ends with DecreaseStateMessageCount.
	static void State_53F860(ScriptThread* thread, void*)
	{
		Node* target = ParamNode(ScriptThread::CurrentScriptNode, 0x14);
		if (target)
			target->TriggerGlobalScript(0x65E, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x65F (@0x53F890,
	//  objdump): polls the current node's parent's property 0x372
	//  (@86A6A0 GetScriptEntityPropertyValue) as a node pointer,
	//  sends global script 0x63B (@86A340) on it with an argument
	//  word holding *state (the handler's second argument word),
	//  then DecreaseStateMessageCount. Null guards port-side.
	static void State_53F890(ScriptThread* thread, void* state)
	{
		uint32_t value = 0;
		Node* parent = ScriptThread::CurrentScriptNode ? ScriptThread::CurrentScriptNode->m_Parent : nullptr;
		if (parent)
			parent->GetScriptEntityPropertyValue(0x372, (uint8_t*)&value);

		uint32_t argWord = state ? *(uint32_t*)state : 0;
		Node* target = (Node*)(uintptr_t)value;
		if (target)
			target->TriggerGlobalScript(0x63B, &argWord);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x51C (@0x53F8D0,
	//  objdump): polls the current node's parent's property 0x372
	//  (@86A6A0) as a node pointer, sends global script 0x51C
	//  (@86A340) on it, then DecreaseStateMessageCount. Null
	//  guards port-side.
	static void State_53F8D0(ScriptThread* thread, void*)
	{
		uint32_t value = 0;
		Node* parent = ScriptThread::CurrentScriptNode ? ScriptThread::CurrentScriptNode->m_Parent : nullptr;
		if (parent)
			parent->GetScriptEntityPropertyValue(0x372, (uint8_t*)&value);

		Node* target = (Node*)(uintptr_t)value;
		if (target)
			target->TriggerGlobalScript(0x51C, nullptr);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Character_ctrl", "Character", false, false);
		
		inst->AddMember(0xad0, nullptr, 0);
		inst->AddMember(0xad1, nullptr, 0);
		inst->AddMember(0xad2, nullptr, 0);
		inst->AddMember(0xad3, nullptr, 0);
		inst->AddMember(0x164c, nullptr, 0);

		//  Native ctor @0x53F910 (objdump): field_60 = 0x53F6E0
		//  ([esi+0x60] store at 0x53F958); AddMethod @48A690 push
		//  order state,thread,id -- 0x5A (state 0x53F860), 0x13A
		//  (state 0x53F750), 0x51C (state 0x53F8D0), 0x65F (state
		//  0x53F890), thread 0x53F6E0 for all; AddLocal @48A700
		//  (type 0, proc 0x53F6E0).
		inst->SetField60(&Handler_53F6E0);
		inst->AddMethod(0x5a, &Handler_53F6E0, &State_53F860);
		inst->AddMethod(0x13a, &Handler_53F6E0, &State_53F750);
		inst->AddMethod(0x51c, &Handler_53F6E0, &State_53F8D0);
		inst->AddMethod(0x65f, &Handler_53F6E0, &State_53F890);
		inst->AddLocal(&Handler_53F6E0, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

Character_ctrl::Create();
