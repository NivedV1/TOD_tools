class Material_interaction : public Scriptbaked
{
public:
	//  Purpose: read one parameter word by byte offset from a
	//  node's m_Parameters (native dereferences unchecked; the
	//  null guards here are port-side).
	static uint32_t ParamWord(Node* node, unsigned byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: Global[65] list(entity) op5 (size) on a list
	//  word held in a parameter (database_mission_specific
	//  ListCountOf precedent; native reads the raw
	//  [listWord+8] byte size divided by the type scale at
	//  [type+0x24]).
	static int ListCountOf(DataType* type, const uint32_t listWord)
	{
		int count = 0;
		if (type && listWord)
		{
			uint32_t list = listWord;
			int* pp[2] = {&count, (int*)&list};
			type->PerformOperation(5, pp);
		}
		return count;
	}

	//  Purpose: Global[65] list(entity) op10 ([] integer)
	//  element word of a list at an index (native reads
	//  [[listWord+4]+4] element buffer raw).
	static uint32_t ListElemOf(DataType* type, const uint32_t listWord, const int index)
	{
		uint32_t out = 0;
		int idx = index;
		if (type && listWord)
		{
			uint32_t list = listWord;
			int* pp[3] = {(int*)&out, &idx, (int*)&list};
			type->PerformOperation(10, pp);
		}
		return out;
	}

	//  Purpose: Global[65] list(entity) op7 (index-of x) on a
	//  value word in a parameter list copy (native
	//  PerformOperation(7) via vtable+0x44 with the inline
	//  buffer {outIndex, value, list}; master_mission_ctrl
	//  MissionEntityListIndexOf precedent).
	static int ListIndexOf(DataType* type, const uint32_t listWord, const uint32_t value)
	{
		int index = -1;
		if (type && listWord)
		{
			uint32_t list = listWord;
			uint32_t val = value;
			int* pp[3] = {&index, (int*)&val, (int*)&list};
			type->PerformOperation(7, pp);
		}
		return index;
	}

	//  Purpose: Global[65] list(entity) op9 (push_back x) with
	//  the repo pointer-slot convention {x, &list}
	//  (database_mission_specific ListPushBackOf precedent).
	static void ListPushBackOf(DataType* type, const uint32_t listWord, const uint32_t value)
	{
		if (!type || !listWord)
			return;
		uint32_t list = listWord;
		int* pp[2] = {(int*)(uintptr_t)value, (int*)&list};
		type->PerformOperation(9, pp);
	}

	//  Purpose: squared distance between the args vector
	//  (floats at args+4/+8/+0xC) and a world position
	//  (native repeats this diff/dot sequence for the first
	//  element and for every loop element in State_7913B0).
	static float DistSqToArgs(const float argsVec[3], const Vector4f& pos)
	{
		const float dx = argsVec[0] - pos.x;
		const float dy = argsVec[1] - pos.y;
		const float dz = argsVec[2] - pos.z;
		return dx * dx + dy * dy + dz * dz;
	}

	//  Purpose: park thread handler for the
	//  Material_interaction script (material surface record:
	//  an entity list at params+0x04 is filtered/de-duplicated
	//  and one state picks the list element nearest an args
	//  position). Handler @0x791230 (field_60; thread handler
	//  for methods 0x13C/0x4DA/0x506; objdump): state 0
	//  AdjustStackSize(4) @48E6A0 (locals slot0 tEntity,
	//  slot1 tNUMBER, slot2 tINTEGER, slot3 tNUMBER); states
	//  1/2 gate PopFromStackAndSetCurrent(2) @48E8F0 when a
	//  saved callstack ref exists (-1 or any other state ->
	//  release: stack size word -= 4 then PopFromCallstack
	//  @48E470; 1 -> plain return). Park epilogue: state=1,
	//  Sleeping set / SleepRealTime cleared, scene time read
	//  @48CD00, sleep until -1.
	static void Handler_791230(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(4);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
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

	//  Purpose: paired state for method 0x13C (@0x7912B0,
	//  objdump): journals _86B4B0(0) on the current node,
	//  runs the list-filter helper @62F310 under
	//  CommonScriptNode (CurrentScriptNode left set to Common,
	//  as native) on pair = {0, params+0x04 word} -- the
	//  filtered clone of the params+0x04 Global[65] list with
	//  tagged-for-unload elements erased lands in pair[0] --
	//  journals 0 again on the current node, Deletes the
	//  original params+0x04 list (@8718D0 on &params+0x04 via
	//  Global[65]), then stores pair[0] into params+0x04.
	//  Tail: DecreaseStateMessageCount @48CD50 (called on the
	//  thread register native saved across the calls).
	static void State_7912B0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(0);
		uint32_t pair[2] = {0, parameters[0x04 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
		node->_86B4B0(0);
		if (list65)
			list65->Delete((char*)&parameters[0x04 / sizeof(uint32_t)]);
		parameters[0x04 / sizeof(uint32_t)] = pair[0];

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x506 (@0x791330,
	//  objdump): journals _86B4B0(0) on the current node,
	//  runs Global[65] op7 (index-of) for the args word
	//  (*args, first word of the state argument buffer) in
	//  the params+0x04 list copy; when the index is negative
	//  (not present), journals 0 again and push_backs
	//  (op9) the args word onto a copy of the params+0x04
	//  list. Tail: DecreaseStateMessageCount.
	static void State_791330(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		const uint32_t value = args ? *(const uint32_t*)args : 0;

		node->_86B4B0(0);
		const int index = ListIndexOf(list65, parameters[0x04 / sizeof(uint32_t)], value);
		if (index < 0)
		{
			node->_86B4B0(0);
			ListPushBackOf(list65, parameters[0x04 / sizeof(uint32_t)], value);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4DA (@0x7913B0,
	//  objdump): nearest-element pick over the params+0x04
	//  Global[65] list against the args position (floats at
	//  args+4/+8/+0xC; args word 0 receives the winner).
	//  Locals: slot0 = best element word, slot1 = best
	//  squared distance (float), slot2 = index, slot3 =
	//  current element squared distance (float). Slot0/slot1
	//  are zeroed, journals _86B4B0(0); an empty list stores
	//  slot0 (0) into *args and Decreases. Otherwise slot0 =
	//  list[0], its GetWorldPos @88CA80 distance to the args
	//  position becomes slot1 (saved-callstack bail to the
	//  plain Decrease tail), slot2 = 1; each further element
	//  (journal 0 per element) recomputes its distance into
	//  slot3 and, when slot3 < slot1, journals 0 and replaces
	//  slot1/slot0, then slot2++ (journal 0, bound recheck).
	//  Normal completion stores slot0 into *args[0]; tail:
	//  DecreaseStateMessageCount. Null-element guards are
	//  port-side (native dereferences list elements).
	static void State_7913B0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		uint32_t* argsWords = (uint32_t*)args;
		const float* argsFloats = (const float*)((const char*)args + 4);

		int& slot0 = thread->CurrentLocalSlot(0);
		float& slot1 = *(float*)&thread->CurrentLocalSlot(1);
		int& slot2 = thread->CurrentLocalSlot(2);
		float& slot3 = *(float*)&thread->CurrentLocalSlot(3);
		slot0 = 0;
		slot1 = 0.0f;
		node->_86B4B0(0);

		const int count = ListCountOf(list65, parameters[0x04 / sizeof(uint32_t)]);
		if (count <= 0)
		{
			argsWords[0] = (uint32_t)slot0;
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0);
		slot0 = (int)ListElemOf(list65, parameters[0x04 / sizeof(uint32_t)], 0);
		{
			Vector4f pos;
			if (Node* elem = (Node*)(uintptr_t)(uint32_t)slot0)
				elem->GetWorldPos(pos);
			slot1 = DistSqToArgs(argsFloats, pos);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0);
		slot2 = 1;
		if (slot2 > count - 1)
		{
			argsWords[0] = (uint32_t)slot0;
			thread->DecreaseStateMessageCount();
			return;
		}

		while (true)
		{
			node->_86B4B0(0);
			const uint32_t elemWord = ListElemOf(list65, parameters[0x04 / sizeof(uint32_t)], slot2);
			{
				Vector4f pos;
				if (Node* elem = (Node*)(uintptr_t)elemWord)
					elem->GetWorldPos(pos);
				slot3 = DistSqToArgs(argsFloats, pos);
			}
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (slot1 > slot3)
			{
				node->_86B4B0(0);
				slot1 = slot3;
				slot0 = (int)elemWord;
			}
			++slot2;
			node->_86B4B0(0);
			if (!(slot2 <= count - 1))
				break;
		}

		argsWords[0] = (uint32_t)slot0;
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Material_interaction", "Node", false, false);
		inst->AddMember(0x11ad, nullptr, 0);
		inst->SetField60(&Handler_791230);
		inst->AddMethod(0x13c, &Handler_791230, &State_7912B0);
		inst->AddMethod(0x4da, &Handler_791230, &State_7913B0);
		inst->AddMethod(0x506, &Handler_791230, &State_791330);
		inst->AddLocal(&Handler_791230, tEntity);
		inst->AddLocal(&Handler_791230, tNUMBER);
		inst->AddLocal(&Handler_791230, tINTEGER);
		inst->AddLocal(&Handler_791230, tNUMBER);
		inst->CalculateSize();
		return inst;
	};
};

Material_interaction::Create();
