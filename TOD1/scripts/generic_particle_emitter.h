class generic_particle_emitter : public Scriptbaked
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

	//  Purpose: park thread handler for the generic_particle_emitter
	//  script (emits particles at a list-indexed effect node; its
	//  paired state @686A60 triggers effect scripts on the indexed
	//  node). Handler @0x6869F0 (field_60; thread handler for method
	//  0x161; REA observed FUN_006869f0): no AdjustStackSize on state
	//  0, states 1/2 pop via @48E8F0(2), no decrement on pops, park
	//  epilogue.
	static void Handler_6869F0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x161 (@0x686A60, objdump):
	//  emitter trigger sequence. Reads the member index
	//  (params+0x04, member 0x11F0) into the CacheScriptNode
	//  params[0x3F0] list (GlobalScriptsArray[65] entities): null
	//  entry -> decrease/return. Fires TriggerGlobalScript(0xF7,
	//  {node}) (@86A340) on the entry; polls its property 0x8C4
	//  (@86A6A0): when > 0, sends -3 (@869E60) to the
	//  Cache params[0x254]->params[0x18] node with buffer
	//  {node, entry, node, 0, 0, 0, -1.0f} (zero words are the
	//  [0x9B7084..90] constants; -1.0f is [0x9B3364]). Always then
	//  sends -6 to Cache params[0x2AC] with {index, node}; finally,
	//  by index value, sends -3 to the same node with {word, node}
	//  where word is read at byte offset elemSize65*K (K = 512 <<9
	//  for index 0x8E, 236 for 0x2F/0x30, 280 for 0x97) inside the
	//  Cache params[0x3D8] list buffer (journaled _86B4B0(0xD6);
	//  byte offsets replicated literally, no *4 scale as native).
	//  Thread+0x3C gates after each send; ends DecreaseStateMessageCount.
	//  (Null guards on the cache chains are port-side; native
	//  dereferences directly.)
	static void State_686A60(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const int index = (int)parameters[0x04 / sizeof(uint32_t)];
		const int elemSize = *(int*)((char*)GlobalScriptsArray[65] + 0x24);

		auto listBufferOf = [](uint32_t listWord) -> char*
		{
			if (!listWord || listWord < 0x1000000)
				return nullptr;
			auto* list = (std::vector<char>*)(uintptr_t)listWord;
			return list->data();
		};

		CacheScriptNode->_86B4B0(0xDC);
		Node* entry = *(Node**)(listBufferOf(CacheScriptNode->m_Parameters[0x3F0 / sizeof(uint32_t)])
		                        + elemSize * index * 4);
		if (!entry)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		CacheScriptNode->_86B4B0(0xDC);
		int buf1[1] = {(int)(uintptr_t)node};
		entry->TriggerGlobalScript(0xF7, buf1);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		CacheScriptNode->_86B4B0(0xDC);
		float prop8C4 = 0.0f;
		entry->GetScriptEntityPropertyValue(0x8C4, (uint8_t*)&prop8C4);
		if (prop8C4 > 0.0f)
		{
			Node* cache254 = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)];
			Node* target = (Node*)(uintptr_t)cache254->m_Parameters[0x18 / sizeof(uint32_t)];
			CacheScriptNode->_86B4B0(0xDC);
			int buf3[7] = {(int)(uintptr_t)node, (int)(uintptr_t)entry,
			               (int)(uintptr_t)node, 0, 0, 0, (int)0xBF800000 /* -1.0f */};
			SendScript(target, -3, buf3);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		{
			Node* target2ac = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x2AC / sizeof(uint32_t)];
			int buf4[2] = {index, (int)(uintptr_t)node};
			SendScript(target2ac, -6, buf4);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		int multiplier = 0;
		if (index == 0x8E)
			multiplier = 512;
		else if (index == 0x2F || index == 0x30)
			multiplier = 0xEC;
		else if (index == 0x97)
			multiplier = 0x118;
		else
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			Node* target2ac = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x2AC / sizeof(uint32_t)];
			char* listNode = (char*)(uintptr_t)CacheScriptNode->m_Parameters[0x3D8 / sizeof(uint32_t)];
			CacheScriptNode->_86B4B0(0xD6);
			int word = 0;
			if (listNode && (uintptr_t)listNode >= 0x1000000 && multiplier >= 0)
			{
				auto* list = (std::vector<char>*)(uintptr_t)listNode;
				const size_t off = (size_t)elemSize * (size_t)multiplier;
				if (off + 4 <= list->size())
					word = *(const int*)(list->data() + off);
			}
			int buf5[2] = {word, (int)(uintptr_t)node};
			SendScript(target2ac, -3, buf5);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("generic_particle_emitter", "Node", false, false);

		//  *(inst+0x60) = FUN_006869F0 (REA @0x686D20, observed).
		inst->SetField60(&Handler_6869F0);

		inst->AddMember(0x11f0, nullptr, 0);

		//  Method registration in @0x686D20 (observed): 0x161 (thread
		//  @6869F0, state @686A60).
		inst->AddMethod(0x161, &Handler_6869F0, &State_686A60);

		//  Local registration in @0x686D20 (observed): (@6869F0, null).
		inst->AddLocal(&Handler_6869F0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

generic_particle_emitter::Create();
