class Pedestriansystem : public Scriptbaked
{
public:
	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args)
	//  (bird_root SendScript precedent). Null guards are port-side.
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: node word at a byte offset in a node's parameter
	//  block (params+0x28C of the Cache node here), as a Node*.
	//  Null guards are port-side (native dereferences unchecked).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: Cache node's params+0x28C dispatch target used by
	//  the 0x144 sweep and the 0x13B walker below ([Cache+0x18]+0x28C
	//  in the native bodies).
	static Node* Cache28CNode()
	{
		return ParamNode(CacheScriptNode, 0x28C);
	}

	//  Purpose: model native ReleaseMemory (@0x4778D0, cdecl
	//  (ptr, 0, 0)) freeing the owned tSTRING slot copy when the
	//  thread handler pops its frame (master_mission_ctrl
	//  ReleaseStringWord_4778D0 precedent; the slot is zeroed
	//  port-side, native leaves the dead frame word untouched).
	static void ReleaseStringWord(uint32_t& word)
	{
		if (word)
		{
			delete[] (char*)(uintptr_t)word;
			word = 0;
		}
	}

	//  Purpose: raw list(entity) storage reads for the params+0x04
	//  list consumed by State_795B40 (camera_sound_ctrl RawList*
	//  precedent): buffer = [[storage+4]+4], count =
	//  [storage+8] / elemSizeDwords (GlobalScriptsArray[65] +0x24),
	//  element word at buffer + elemSizeDwords*idx*4.
	static int EntityListElemSizeDwords()
	{
		DataType* const type = (DataType*)GlobalScriptsArray[65];
		return type ? *(const int*)((const char*)type + 0x24) : 0;
	}

	static int EntityListCount(uint32_t storageWord)
	{
		const int elemSize = EntityListElemSizeDwords();
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0)
			return 0;
		const auto* list = (const std::vector<char>*)(uintptr_t)storageWord;
		return (int)(list->size() / ((size_t)elemSize * 4));
	}

	static uint32_t EntityListElemWord(uint32_t storageWord, int index)
	{
		const int elemSize = EntityListElemSizeDwords();
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0 || index < 0)
			return 0;
		auto* list = (std::vector<char>*)(uintptr_t)storageWord;
		const size_t stride = (size_t)elemSize * 4;
		if (((size_t)index + 1) * stride > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * stride);
	}

	//  Purpose: empty list(entity) (GlobalScriptsArray[65])
	//  ReturnNew (@0x4C8A50) / Delete (@0x8718D0) modelling for
	//  Helper_795CD0's stack list (camera_sound_ctrl
	//  EntityListReturnNew/DeleteWord precedent).
	static void EntityListReturnNew(uint32_t& word)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
			listType->ReturnNew(&word);
	}

	static void EntityListDeleteWord(uint32_t& word)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
			listType->Delete((char*)&word);
	}

	//  Purpose: thread handler @0x795A80 (field_60; 4 locals:
	//  tINTEGER, tEntity, tSTRING, tINTEGER): state 0 reserves the
	//  4 slots and zeroes slot0, then parks; states 1/2 gate
	//  pop(2); the pop tail releases the owned slot2 string, gives
	//  back the 4 slots and pops the callstack. Park epilogue
	//  writes state 1, Sleeping set / SleepRealTime clear, scene
	//  time read, deadline -1 (global_prop_list Handler_688F40
	//  precedent).
	static void Handler_795A80(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(4);
			thread->CurrentLocalSlot(0) = 0;
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					ReleaseStringWord((uint32_t&)thread->CurrentLocalSlot(2));
					for (int i = 0; i < 4; ++i)
						thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			ReleaseStringWord((uint32_t&)thread->CurrentLocalSlot(2));
			for (int i = 0; i < 4; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: advance a {result, node} pair over a child list
	//  (@0x629A10, tutorial_ctrl AdvancePair_629A10 precedent):
	//  result = node, or node->m_NextSibling when the node's name
	//  equals "NodeCursor"; a null node yields 0.
	static void AdvancePair_629A10(uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const input = (Node*)(uintptr_t)pair[1];
		if (!input)
		{
			pair[0] = 0;
			return;
		}
		const char* const name = input->GetName();
		if (name && std::strcmp(name, "NodeCursor") == 0)
			pair[0] = (uint32_t)(uintptr_t)input->m_NextSibling;
		else
			pair[0] = pair[1];
	}

	//  Purpose: script-local walker @0x795CD0 (called by the 0x13B
	//  state with a null second argument): builds a temporary
	//  list(entity), then walks the hierarchy under
	//  CurrentScriptNode: the outer chain starts at its
	//  m_FirstChild and the inner chain at each outer node's
	//  m_FirstChild. For each entered grandchild it sets user-type
	//  bit 1 when clear (GetUserType @48F390 / SetUserType
	//  @48F3A0), enables the aux quad-tree (SetShouldUseAuxQuadTree
	//  @88C890), journals 0 on the root, pushes the node into the
	//  root params+0x04 list (list op 9, {element, &handle}) and
	//  sends -8 with the node name word to the Cache params+0x28C
	//  node; when both chains are exhausted it sends -9 there
	//  instead. Both advances go through @0x629A10 under a
	//  CurrentScriptNode = CommonScriptNode swap; a set saved
	//  callstack ref aborts without the -9. Null guards are
	//  port-side.
	static void Helper_795CD0(ScriptThread* thread, int)
	{
		Node* const cacheNode = Cache28CNode();
		uint32_t listWord = 0;
		EntityListReturnNew(listWord);

		Node* const root = ScriptThread::CurrentScriptNode;
		Node* parent = root ? root->m_FirstChild : nullptr;
		if (!cacheNode || !parent)
		{
			SendScript(cacheNode, -9, nullptr);
			EntityListDeleteWord(listWord);
			return;
		}

		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		Node* child = parent->m_FirstChild;
		bool aborted = false;
		while (!aborted)
		{
			if (!child)
			{
				uint32_t pair[2] = {0, (uint32_t)(uintptr_t)parent->m_NextSibling};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				AdvancePair_629A10(pair);
				parent = (Node*)(uintptr_t)pair[0];
				if (thread && thread->HasCallStackRef())
				{
					aborted = true;
					break;
				}
				if (!parent)
				{
					SendScript(cacheNode, -9, nullptr);
					break;
				}
				child = parent->m_FirstChild;
				continue;
			}

			const int userType = child->GetUserType();
			if ((userType & 2) == 0)
				child->SetUserType(userType + 2);
			child->SetShouldUseAuxQuadTree(true);
			if (root)
				root->_86B4B0(0);

			if (listType && root && root->m_Parameters)
			{
				int* pp[2] = {(int*)(uintptr_t)child,
				              (int*)&root->m_Parameters[0x04 / sizeof(uint32_t)]};
				listType->PerformOperation(9, pp);
			}

			uint32_t nameWord = (uint32_t)(uintptr_t)child->GetName();
			SendScript(cacheNode, -8, &nameWord);

			if (thread && thread->HasCallStackRef())
			{
				aborted = true;
				break;
			}

			uint32_t pair[2] = {0, (uint32_t)(uintptr_t)child->m_NextSibling};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			AdvancePair_629A10(pair);
			child = (Node*)(uintptr_t)pair[0];
			if (thread && thread->HasCallStackRef())
				aborted = true;
		}

		EntityListDeleteWord(listWord);
	}

	//  Purpose: paired state for method 0x13B (@0x795E90, objdump):
	//  runs the pedestrian subtree walker Helper_795CD0, then the
	//  DecreaseStateMessageCount tail.
	static void State_795E90(ScriptThread* thread, void*)
	{
		Helper_795CD0(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x795B30, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x795b30 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_795B30(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x795B40, objdump):
	//  sweeps the params+0x04 entity list: slot3 walks from -1,
	//  each element is copied to slot1 and sent -10 to the Cache
	//  params+0x28C node, journalling 0 per element; a set saved
	//  callstack ref bails to the Decrease tail. On completion the
	//  params list is cleared via list operation 3 with the repo
	//  pointer-array convention (bd807ca). Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_795B40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			thread->CurrentLocalSlot(3) = -1;
			node->_86B4B0(0);
			++thread->CurrentLocalSlot(3);

			while (thread->CurrentLocalSlot(3) < EntityListCount(params[0x04 / sizeof(uint32_t)]))
			{
				const uint32_t elem = EntityListElemWord(params[0x04 / sizeof(uint32_t)], thread->CurrentLocalSlot(3));
				thread->CurrentLocalSlot(1) = (int)elem;
				uint32_t elemWord = elem;
				SendScript(Cache28CNode(), -10, &elemWord);

				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}

				node->_86B4B0(0);
				++thread->CurrentLocalSlot(3);
			}

			node->_86B4B0(0);
			uint32_t listWord = params[0x04 / sizeof(uint32_t)];
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType && listWord)
			{
				int* pp[1] = {(int*)&listWord};
				listType->PerformOperation(3, pp);
				params[0x04 / sizeof(uint32_t)] = listWord;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: script-local handler @0x795C50 (tINTEGER local,
	//  installed by the 0x161 state): state 0 reserves 1 slot and
	//  parks; states 1/2 gate pop(2); the pop tail gives back the
	//  slot and pops the callstack.
	static void Local_795C50(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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

	//  Purpose: paired state for method 0x161 (@0x795EB0, objdump):
	//  when the Cache params+0x28C node exists, installs the
	//  Handler_795A80 -> Local_795C50 transition pair (@0x48CE10,
	//  field_4=0) on the current node with dummy
	//  GlobalScriptsArray[386] ([0xA3BDAC]); ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_795EB0(ScriptThread* thread, void*)
	{
		if (Cache28CNode())
		{
			thread->StoreMethodInformation(&Handler_795A80, 0, &Local_795C50,
			                               ScriptThread::CurrentScriptNode,
			                               (Scriptbaked*)GlobalScriptsArray[386]);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Pedestriansystem", "Folder", false, true);

		inst->AddMember(0xb00, nullptr, 0);
		//  *(inst+0x60) = @0x795A80 (objdump @0x795F38).
		inst->SetField60(&Handler_795A80);

		//  Method registrations in Create @0x795F3F-0x795F97
		//  (objdump): 0x13B (thread @795A80, state @795E90), 0x13C
		//  (@795A80/@795B30), 0x144 (@795A80/@795B40), 0x161
		//  (@795A80/@795EB0).
		inst->AddMethod(0x13b, &Handler_795A80, &State_795E90);
		inst->AddMethod(0x13c, &Handler_795A80, &State_795B30);
		inst->AddMethod(0x144, &Handler_795A80, &State_795B40);
		inst->AddMethod(0x161, &Handler_795A80, &State_795EB0);

		//  Local registrations in Create (objdump): (@795A80,
		//  tINTEGER [0xA3CEB8]), (@795A80, tEntity [0xA3CEE0]),
		//  (@795A80, tSTRING [0xA3CEB0]), (@795A80, tINTEGER),
		//  (@795C50, tINTEGER).
		inst->AddLocal(&Handler_795A80, tINTEGER);
		inst->AddLocal(&Handler_795A80, tEntity);
		inst->AddLocal(&Handler_795A80, tSTRING);
		inst->AddLocal(&Handler_795A80, tINTEGER);
		inst->AddLocal(&Local_795C50, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Pedestriansystem::Create();
