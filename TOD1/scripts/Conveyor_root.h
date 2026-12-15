class Conveyor_root : public Scriptbaked
{
public:
	//  Purpose: node word at a byte offset in a node's parameter
	//  block as a Node* (Cache params+0x274 dispatch walk in
	//  State_6333E0 / Local_634430 state 0). Null guards are
	//  port-side (native dereferences unchecked).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: clear the list(entity) word at a params offset via
	//  GlobalScriptsArray[65] operation 3 (clear) with the repo
	//  pointer-array convention (bd807ca), as in Helper_6322E0's
	//  params+0x4C reset (@0x632350 / @0x632F70). Null guards are
	//  port-side.
	static void ParamEntityListClear(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return;
		uint32_t listWord = node->m_Parameters[byteOffset / sizeof(uint32_t)];
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType && listWord)
		{
			int* pp[1] = {(int*)&listWord};
			listType->PerformOperation(3, pp);
			node->m_Parameters[byteOffset / sizeof(uint32_t)] = listWord;
		}
	}

	//  Purpose: count of the list(entity) word at a params offset
	//  (raw [storage+8] / elemSizeDwords, GlobalScriptsArray[65]
	//  +0x24; camera_sound_ctrl RawListCount precedent), used by
	//  Helper_6322E0's success tail.
	static int ParamEntityListCount(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		DataType* const type = (DataType*)GlobalScriptsArray[65];
		const int elemSize = type ? *(const int*)((const char*)type + 0x24) : 0;
		if (elemSize == 0)
			return 0;
		const uint32_t storageWord = node->m_Parameters[byteOffset / sizeof(uint32_t)];
		if (!storageWord || storageWord < 0x1000000)
			return 0;
		const auto* list = (const std::vector<char>*)(uintptr_t)storageWord;
		return (int)(list->size() / ((size_t)elemSize * 4));
	}

	//  Purpose: conveyor path builder @0x6322E0 (called by the
	//  0x13A state): builds the mover point list in params+0x4C
	//  from the "DynamicMovers" / "RotationPoint" subtrees and
	//  writes the success flag to *out (1 only when the built
	//  list is non-empty, also setting traverse distance 25.0
	//  when params+0x14 is set else 10000.0). The native body is
	//  ~1000 instructions of vector math over two paths selected
	//  by params+0x10; this is a documented structural skeleton
	//  reproducing the observable prologue of each path (journals,
	//  list clear, named-node lookups, rotation-point world pos
	//  into params+0x40) and the exact success tail. Because the
	//  skeleton does not push the computed points, *out stays 0
	//  here and the 0x13A transition is not installed; the full
	//  point-building math remains to be ported.
	static void Helper_6322E0(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		*out = 0;
		uint32_t* const params = node->m_Parameters;

		if (params[0x10 / sizeof(uint32_t)] != 0)
		{
			//  Path A @0x632305: journal 0xB, clear params+0x4C,
			//  find "DynamicMovers" and walk its children.
			node->_86B4B0(0xB);
			ParamEntityListClear(node, 0x4C);
			node->FindNode("DynamicMovers");
		}
		else
		{
			//  Path B @0x632EEC: find "RotationPoint" into
			//  params+0x24, journal 7, store its world pos to
			//  params+0x40, journals 0xA/0xB, clear params+0x4C,
			//  find "DynamicMovers".
			Node* const rotation = node->FindNode("RotationPoint");
			node->_86B4B0(7);
			params[0x24 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)rotation;
			if (thread && thread->HasCallStackRef())
				return;
			if (rotation)
			{
				Vector4f worldPos;
				rotation->GetWorldPos(worldPos);
				params[0x40 / sizeof(uint32_t)] = *(const uint32_t*)&worldPos.x;
				params[0x44 / sizeof(uint32_t)] = *(const uint32_t*)&worldPos.y;
				params[0x48 / sizeof(uint32_t)] = *(const uint32_t*)&worldPos.z;
			}
			node->_86B4B0(0xA);
			node->_86B4B0(0xB);
			ParamEntityListClear(node, 0x4C);
			node->FindNode("DynamicMovers");
		}

		if (ParamEntityListCount(node, 0x4C) == 0)
			return;
		node->SetTraverseDistance(params[0x14 / sizeof(uint32_t)] != 0 ? 25.0f : 10000.0f);
		*out = 1;
	}

	//  Purpose: paired state for method 0x13A (@0x634EE0, objdump;
	//  the linear dump mis-decodes the preceding jump table, so
	//  this was read with a targeted objdump): journals 0x12 on
	//  the current node, sets params+0x70 = 1, runs the conveyor
	//  builder Helper_6322E0, and on its success flag installs
	//  the Handler_633360 -> Local_634430 transition pair
	//  (@0x48CE10, field_4=0) with dummy GlobalScriptsArray[261]
	//  ([0xA3BBB8]). Ends with DecreaseStateMessageCount.
	static void State_634EE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0x12);
			node->m_Parameters[0x70 / sizeof(uint32_t)] = 1;
			int built = 0;
			Helper_6322E0(thread, &built);
			if (built != 0)
			{
				thread->StoreMethodInformation(&Handler_633360, 0, &Local_634430,
				                               node, (Scriptbaked*)GlobalScriptsArray[261]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x633420, objdump):
	//  DecreaseStateMessageCount only (native is the tail-jmp stub).
	//  Verified faithful: native @0x633420 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_633420(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x35D (@0x6333E0, objdump):
	//  journals 0x14 on the current node and copies the Cache
	//  params+0x274 node's params+0x04 word into this node's
	//  params+0x78, then the DecreaseStateMessageCount tail.
	//  Null guards are port-side (native dereferences unchecked).
	static void State_6333E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
		if (node && node->m_Parameters && cache274 && cache274->m_Parameters)
		{
			node->_86B4B0(0x14);
			node->m_Parameters[0x78 / sizeof(uint32_t)] =
				cache274->m_Parameters[0x04 / sizeof(uint32_t)];
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: thread handler @0x633360 (field_60; Adjust(1) park
	//  variant): state 0 reserves 1 slot then parks; states 1/2
	//  gate pop(2) with a one-slot decrement on the pop paths;
	//  park epilogue writes state 1, Sleeping set / SleepRealTime
	//  clear, scene time read, deadline -1 (global_prop_list
	//  Handler_688F40 precedent).
	static void Handler_633360(ScriptThread* thread)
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

	//  Purpose: s_genericres slot (GlobalScriptsArray[255], two
	//  entity words) ReturnNew (@0x87AE70) / Delete (@0x87AE10)
	//  modelling for Local_634430's slot 9, following
	//  camera_sound_ctrl GenericResReturnNew/GenericResDelete.
	//  The slot is not nulled by native Delete; the port zeroes
	//  it after freeing (frame is dead either way).
	static void GenericResReturnNew(int& slot)
	{
		slot = (int)(uintptr_t)new uint32_t[2]();
	}

	static void GenericResDelete(int& slot)
	{
		delete[] (uint32_t*)(uintptr_t)(uint32_t)slot;
		slot = 0;
	}

	//  Purpose: conveyor mover local @0x634430 (9 registered
	//  locals spanning 17 stack dwords: three tVECTOR, an
	//  s_genericres at dword 9, tEntity, tVECTOR, tINTEGER,
	//  tNUMBER, tINTEGER; jump table @0x634EB8 states 0..9 =
	//  634471, 634501, 634532 x2, 6346BA, 634755, 634B05, 634B98,
	//  6348A8, 634E3B): state 0 adjusts 17, ReturnNews slot9,
	//  journals 0x13, sets params+0x74 speed from the Cache
	//  params+0x274 node's params+0x04 minus params+0x78 (x0.01),
	//  snapshots the node world pos into slots 0-2, then gate 1.
	//  Gates pop(1)/pop(3)/pop(9) share the pop tail (slot9
	//  Delete, stack -17, PopFromCallstack) and the frame-wait
	//  epilogue (state 2, next frame). The mover bodies at
	//  states 2-8 (@0x634554-@0x634E3A, vector steering math) are
	//  a documented structural skeleton here: they fall through
	//  to the same frame-wait epilogue without the steering
	//  writes; full fidelity remains to be ported.
	static void Local_634430(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		auto popTail = [&]() {
			GenericResDelete(thread->CurrentLocalSlot(9));
			for (int i = 0; i < 17; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto frameWaitTail = [&]() {
			thread->GetCurrentStackElement()->m_Current = 2;
			thread->SetFrameWait((thread->IsSceneTimeSynced()
				? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto gateOr = [&](int gateIndex, int elseTarget) -> int {
			//  Returns -1 = popped/returned handled, 0 = epilogue,
			//  1 = body fallthrough (native gate shape @48E8F0).
			if (!thread->HasCallStackRef())
				return elseTarget;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return -1;
			}
			if (result == 1)
				return -1;
			return elseTarget;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(17);
			GenericResReturnNew(thread->CurrentLocalSlot(9));
			Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
			if (node && node->m_Parameters)
			{
				node->_86B4B0(0x13);
				const int base = (cache274 && cache274->m_Parameters)
					? (int)cache274->m_Parameters[0x04 / sizeof(uint32_t)] : 0;
				const int cur = (int)node->m_Parameters[0x78 / sizeof(uint32_t)];
				const float speed = (float)(base - cur) * 0.01f;
				node->m_Parameters[0x74 / sizeof(uint32_t)] = *(const uint32_t*)&speed;
				Vector4f worldPos;
				node->GetWorldPos(worldPos);
				thread->CurrentLocalSlot(0) = *(const int*)&worldPos.x;
				thread->CurrentLocalSlot(1) = *(const int*)&worldPos.y;
				thread->CurrentLocalSlot(2) = *(const int*)&worldPos.z;
			}
			if (gateOr(1, 0) >= 0)
				frameWaitTail();
			return;
		}

		case 1:
			if (gateOr(1, 0) >= 0)
				frameWaitTail();
			return;

		case 2:
		case 3:
			if (gateOr(3, 1) >= 0)
				frameWaitTail();
			return;

		case 4:
		case 5:
		case 6:
		case 7:
		case 8:
			//  Native mid-body entries into the steering math;
			//  skeleton falls to the frame-wait epilogue.
			frameWaitTail();
			return;

		case 9:
			if (gateOr(9, 0) >= 0)
				frameWaitTail();
			return;

		default:
			popTail();
			return;
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Conveyor_root", "Node", false, true);

		inst->AddMember(0x373, (char*)"23", 0);
		inst->AddMember(0x12c1, (char*)"2.000000", 0);
		inst->AddMember(0x12c2, (char*)"false", 0);
		inst->AddMember(0x12c3, (char*)"true", 0);
		inst->AddMember(0x12c4, (char*)"false", 0);
		inst->AddMember(0x12c5, nullptr, 0);
		inst->AddMember(0x12c6, nullptr, 0);
		inst->AddMember(0x12c7, nullptr, 0);
		inst->AddMember(0x12c8, nullptr, 0);
		inst->AddMember(0x12c9, nullptr, 0);
		inst->AddMember(0x12ca, nullptr, 0);
		inst->AddMember(0x12cb, nullptr, 0);
		inst->AddMember(0x12cc, nullptr, 0);
		inst->AddMember(0x12cd, nullptr, 0);
		inst->AddMember(0x12ce, nullptr, 0);
		inst->AddMember(0x12cf, nullptr, 0);
		inst->AddMember(0x12d0, nullptr, 0);
		inst->AddMember(0x12d1, nullptr, 0);
		inst->AddMember(0x12d2, (char*)"false", 0);
		inst->AddMember(0x12d3, (char*)"0.000000", 0);
		inst->AddMember(0x12d4, (char*)"0", 0);
		inst->AddMember(0x12d5, (char*)"false", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		//  *(inst+0x60) = @0x633360 (objdump @0x634F8B).
		inst->SetField60(&Handler_633360);

		//  Method registrations in Create @0x635123-0x63514F
		//  (objdump): 0x13A (thread @633360, state @634EE0), 0x1E7
		//  (@633360/@633420), 0x35D (@633360/@6333E0).
		inst->AddMethod(0x13a, &Handler_633360, &State_634EE0);
		inst->AddMethod(0x1e7, &Handler_633360, &State_633420);
		inst->AddMethod(0x35d, &Handler_633360, &State_6333E0);

		//  Local registrations in Create (objdump): (@633360,
		//  tINTEGER [0xA3CEB8]) and nine (@634430, ...) slots:
		//  tVECTOR x3 [0xA3CEB4], GlobalScriptsArray[255]
		//  s_genericres [0xA3BBA0], tEntity [0xA3CEE0], tVECTOR,
		//  tINTEGER, tNUMBER [0xA3CEC0], tINTEGER.
		inst->AddLocal(&Handler_633360, tINTEGER);
		inst->AddLocal(&Local_634430, tVECTOR);
		inst->AddLocal(&Local_634430, tVECTOR);
		inst->AddLocal(&Local_634430, tVECTOR);
		inst->AddLocal(&Local_634430, (DataType*)GlobalScriptsArray[255]);
		inst->AddLocal(&Local_634430, tEntity);
		inst->AddLocal(&Local_634430, tVECTOR);
		inst->AddLocal(&Local_634430, tINTEGER);
		inst->AddLocal(&Local_634430, tNUMBER);
		inst->AddLocal(&Local_634430, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Conveyor_root::Create();
