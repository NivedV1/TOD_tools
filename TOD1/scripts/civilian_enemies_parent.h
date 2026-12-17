class civilian_enemies_parent : public Scriptbaked
{
public:
	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (master_control idiom).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: element word of a list handle at scaled index imm
	//  (native: type word at +0x24 times imm, then two [+4]
	//  indirections; destructable_object_placeholder
	//  ListElemFromWord precedent). Port-side guards reject
	//  unregistered handles.
	static uint32_t ListElemFromWord(const uint32_t listWord, DataType* type, const uint32_t imm)
	{
		if (!type || listWord < 0x1000000)
			return 0;
		const uint32_t index = ((const uint32_t*)type)[0x24 / sizeof(uint32_t)] * imm;
		const uint32_t* const p1 = (const uint32_t*)(uintptr_t)*(const uint32_t*)(uintptr_t)(listWord + 4);
		if ((uintptr_t)p1 < 0x1000000)
			return 0;
		const uint32_t* const p2 = (const uint32_t*)(uintptr_t)p1[0x4 / sizeof(uint32_t)];
		if ((uintptr_t)p2 < 0x1000000)
			return 0;
		return p2[index];
	}

	//  Purpose: VM helper @0x61DBF0 (GOG has the real body in place;
	//  the old dump only had a SecuROM slot jump). Called by
	//  State_61DCB0 as (thread, &local) on civilian-enemies parent
	//  activation. Sends script -9 to the node in Cache params+0x270
	//  passing &args[0] preloaded with CurrentScriptNode; then, while
	//  the thread has no saved callstack, resolves the "Fire_TriggerBox"
	//  child of CurrentScriptNode into its params+0x08 (journalling
	//  property 1), journals 0xDC/2, and stores the Cache 0x3F0
	//  list(entity) element at index 0x38C into params+0x0C.
	//  Finally *out = 1. Null guards are port-side.
	static void VmCall_61DBF0(ScriptThread* thread, int* out)
	{
		Node* const current = ScriptThread::CurrentScriptNode;
		if (!current || !current->m_Parameters)
			return;
		uint32_t* const currentParams = current->m_Parameters;

		int args[2] = { 0, 0 };
		args[0] = (int)(uintptr_t)current;
		SendScript(ParamNode(CacheScriptNode, 0x270), -9, args);
		if (thread && thread->HasCallStackRef())
			return;

		args[1] = (int)(uintptr_t)"Fire_TriggerBox";
		current->FindNode_Impl(args);
		current->_86B4B0(1);
		currentParams[0x08 / sizeof(uint32_t)] = (uint32_t)args[0];
		if (thread && thread->HasCallStackRef())
			return;

		current->_86B4B0(0xDC);
		current->_86B4B0(2);
		currentParams[0x0C / sizeof(uint32_t)] =
			ListElemFromWord(ParamWord(CacheScriptNode, 0x3F0),
			                 (DataType*)GlobalScriptsArray[65], 0x38C);
		if (out)
			*out = 1;
	}

	//  Purpose: park thread handler for the civilian_enemies_parent
	//  script (parent node grouping civilian enemies; members seed
	//  enable=true plus two link slots). Handler @0x61DB80
	//  (field_60; thread handler for method 0x13B; REA observed
	//  FUN_0061db80): no AdjustStackSize on state 0, states 1/2 pop
	//  via @48E8F0(2), no decrement on pops, park epilogue.
	static void Handler_61DB80(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13B (@0x61DCB0, objdump):
	//  calls VmCall_61DBF0(thread, &local) (VM helper above), then
	//  DecreaseStateMessageCount (regular call).
	static void State_61DCB0(ScriptThread* thread, void*)
	{
		int local = 0;
		VmCall_61DBF0(thread, &local);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("civilian_enemies_parent", "Node", false, false);

		//  *(inst+0x60) = FUN_0061DB80 (REA @0x61DCD0, observed).
		inst->SetField60(&Handler_61DB80);

		inst->AddMember(0x9fc, (char*)"true", 0);
		inst->AddMember(0x9fd, nullptr, 0);
		inst->AddMember(0x8c3, nullptr, 0);

		//  Method registration in @0x61DCD0 (observed): 0x13B (thread
		//  @61DB80, state @61DCB0).
		inst->AddMethod(0x13b, &Handler_61DB80, &State_61DCB0);

		//  Local registration in @0x61DCD0 (observed): (@61DB80, null).
		inst->AddLocal(&Handler_61DB80, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

civilian_enemies_parent::Create();
