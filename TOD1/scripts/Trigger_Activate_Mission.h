class Trigger_Activate_Mission : public Scriptbaked
{
public:
	//  Purpose: node word at a byte offset in a node's parameter
	//  block as a Node* (params walks). Null guards are port-side
	//  (native dereferences unchecked; Trigger_Activate_Combo
	//  ParamNode precedent).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (camera_system SendScript).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: owned copy of a C string for the s_mission_data
	//  string field (native @0x488290 pool strdup modelled as
	//  new+strcpy; master_mission_ctrl PoolStrdup_488290
	//  precedent, paired with MissionDataDelete below).
	static uint32_t PoolStrdup_488290(const char* src)
	{
		if (!src)
			return 0;
		char* const copy = new char[std::strlen(src) + 1];
		std::strcpy(copy, src);
		return (uint32_t)(uintptr_t)copy;
	}

	//  Purpose: Script-local modelling of the native
	//  s_mission_data ops on the Local_7E8180 frame slot1
	//  (GlobalScriptsArray[277] "s_mission_data"; native address
	//  [0xA3BBF8] in Create @0x7E85A0 resolves to index 277 from
	//  the GlobalScriptsArray base 0xA3B7A4 and to
	//  LoadScript("s_mission_data") at ScriptDatabase.cpp:1604 --
	//  NOT index 269, which is GetGlobalScriptById(140) at
	//  [0xA3BBD8]). ReturnNew (@0x87AE70) allocates a zeroed
	//  buffer and per-field ReturnNew's for the two list fields
	//  (words 15/16); Delete (@0x87AE10) frees them and the
	//  buffer (the slot itself is not nulled, as native). Fields
	//  (17 dwords, master_mission_ctrl census): word12 is the
	//  owned string, words15/16 the nested lists. StructType now
	//  owns the per-field walks (StructType.cpp ReturnNew/Delete/
	//  Clone), so the record is allocated by
	//  StructType::NewRecordHandle, which also ReturnNews the two
	//  list fields (empty lists) and leaves the string null.
	static uint32_t* MissionDataNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[277];
		if (type && type->TypeId == DataType::TYPE_STRUCT)
			return ((StructType*)type)->NewRecordHandle(slot);
		slot = (int)(uintptr_t)new uint32_t[17]();
		return (uint32_t*)(uintptr_t)(uint32_t)slot;
	}
	static void MissionDataDelete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (!buf)
			return;
		DataType* const type = (DataType*)GlobalScriptsArray[277];
		const unsigned int size = type ? type->Size : 0;
		//  The word12 string is an owned new char[] copy that
		//  StructType::Delete deliberately skips (borrowed-string
		//  convention), so release it here, then let the type tear
		//  down the nested list fields and the record itself.
		if (size > 12 && buf[12])
		{
			delete[] (char*)(uintptr_t)buf[12];
			buf[12] = 0;
		}
		if (type && type->TypeId == DataType::TYPE_STRUCT)
		{
			((StructType*)type)->DeleteRecordHandle(slot);
			return;
		}
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType && size > 16)
		{
			listType->Delete((char*)&buf[15]);
			listType->Delete((char*)&buf[16]);
		}
		delete[] buf;
		slot = 0;
	}

	//  Purpose: deep clone of one s_mission_data word buffer,
	//  modelling the native self-Clone at Local_7E8180's body
	//  (@0x87AD80 StructType::Clone on &temp with temp preset to
	//  the list element word): StructType::CloneRecordHandle
	//  per-field-clones the record (word15/16 list(entity) fields
	//  included), then word12's string is replaced by an owned
	//  PoolStrdup_488290 copy, because StructType copies string
	//  fields as borrowed pointers.
	static uint32_t* MissionDataCloneWords(const uint32_t* src)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[277];
		if (type && type->TypeId == DataType::TYPE_STRUCT)
		{
			int slot = 0;
			uint32_t* const buf = ((StructType*)type)->CloneRecordHandle(slot, src);
			if (buf && src && type->Size > 12 && src[12])
			{
				if (buf[12])
					delete[] (char*)(uintptr_t)buf[12];
				buf[12] = PoolStrdup_488290((const char*)(uintptr_t)src[12]);
			}
			return buf;
		}
		//  Non-struct type id fallback: copy the words verbatim.
		const unsigned int size = type ? type->Size : 17;
		uint32_t* const buf = new uint32_t[size]();
		if (src && size)
			std::memcpy(buf, src, size * sizeof(uint32_t));
		return buf;
	}

	//  Purpose: element read of the list(s_mission_data) word
	//  (GlobalScriptsArray[290]) at Local_7E8180's body, where
	//  the native indexes [[list+4]+4][index * Size290] (@0x7E8316
	//  imul by [Global290+0x24]) directly. Modelled with the
	//  repo op10 copy-out into a 17-word buffer
	//  (master_mission_ctrl MissionListIndexWords precedent).
	//  Null guards are port-side.
	static void MissionListIndexWords(const uint32_t listWord, const int index, uint32_t* out)
	{
		if (!listWord || !out)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[290];
		if (!listType)
			return;
		int idx = index;
		int* pp[3] = { (int*)out, &idx, (int*)&listWord };
		listType->PerformOperation(10, pp);
	}

	//  Purpose: park thread handler @0x7E8030 (field_60; thread
	//  handler for all six methods): AdjustStackSize(1) on state
	//  0, states 1/2 gate pop(2) with a one-slot decrement on the
	//  pop paths, then the park epilogue (state 1, Sleeping set /
	//  SleepRealTime clear, GetSceneTime, deadline -1); default
	//  decrements and pops (objdump shape identical to Combo
	//  Handler_7DF670).
	static void Handler_7E8030(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x7E80B0,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7E80B0(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7E80C0,
	//  objdump): journals _86B4B0(6) on this node and sets
	//  params+0x1C = 1. Ends with a tail
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7E80C0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(6);
			node->m_Parameters[0x1C / sizeof(uint32_t)] = 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7E80F0,
	//  objdump): zeroes thread local slot 0 directly
	//  ([[thread+8]+4][CurrentLocalOffset] = 0 via [0xA3B760]);
	//  no pair clearing here, unlike the other family states.
	//  Ends with a tail DecreaseStateMessageCount.
	static void State_7E80F0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		thread->CurrentLocalSlot(0) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E8110,
	//  objdump): when params+0x1C is still zero, journals
	//  _86B4B0(6) and sets params+0x1C = 1. Ends with a tail
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7E8110(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x1C / sizeof(uint32_t)] == 0)
			{
				node->_86B4B0(6);
				params[0x1C / sizeof(uint32_t)] = 1;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E8140,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node;
	//  when args[0] == 0x13 and not disabled, clears Sleeping
	//  and sets the frame-wait deadline -1
	//  (ClearSleepingAndFrameWait: [thread+0x34] bit24 clear,
	//  [thread+0x30] = -1 as native). Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7E8140(ScriptThread* thread, void* args)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		const int* data = (const int*)args;
		if (node && data && data[0] == 0x13 && !disabled)
			thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: mission-activation local @0x7E8180 (registered
	//  twice: tINTEGER slot0 and s_mission_data slot1; pushed
	//  by Local_7E83E0): jump-table states 0..6 (table
	//  @0x7E83BC = 81B0, 81E3, 81E3, 825A, 82B9, 82B9, 8380).
	//  State 0: AdjustStackSize(2), ReturnNew slot1
	//  (Global[277], @0x87AE70 on &slot1), cleanup unless
	//  params+0x10 == 0x14, else the main path. States 1/2 gate
	//  pop(2) into the main path. Main: when the Cache
	//  params+0x254 node's params+0x30 node's params+0xD4 word
	//  is nonzero, parks at state 1 with the frame-wait
	//  epilogue (SceneTimeSynced ? TotalFrames+1 : 
	//  NewFrameNumber+1 into [thread+0x30]); otherwise fires
	//  global script 0x269 (@0x86A340) with arg {1} on the Cache
	//  params+0x268 node's params+0x20 node and falls into gate
	//  pop(3) (state 3 entry), which parks at state 4 with the
	//  same frame-wait epilogue. States 4/5 gate pop(5) into
	//  the body: slot0 = params+0x14, journals _86B4B0(4) on
	//  the Cache params+0x25C node, clones the list290 element
	//  at its params+0x1C indexed by its params+0x38 (native
	//  raw [[list+4]+4] index + self-Clone @0x87AD80, modelled
	//  above), Deletes slot1 (@0x87AE10) and stores the clone,
	//  sends -10 (@0x869E60) to the 0x25C node with a copy of
	//  slot0, then gate pop(6) (state 6 entry) into cleanup.
	//  Cleanup (also default >6 and every gate -1): Delete
	//  slot1, stack size -= 2, PopFromCallstack. Gate result 1
	//  is a plain ret (yield, no cleanup). Null guards
	//  on the cache chains are port-side.
	static void Local_7E8180(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		auto gate = [&](int gateState) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int result = thread->PopFromStackAndSetCurrent(gateState);
			if (result == -1)
				return 1;
			if (result == 1)
				return 2;
			return 0;
		};
		auto frameWait = [&](int newState)
		{
			thread->GetCurrentStackElement()->m_Current = newState;
			thread->SetFrameWait(thread->IsSceneTimeSynced()
				? Scene::TotalFrames + 1
				: Scene::NewFrameNumber + 1);
		};

		switch (state)
		{
		case 0:
			thread->AdjustStackSize(2);
			MissionDataNew(thread->CurrentLocalSlot(1));
			if (params[0x10 / sizeof(uint32_t)] != 0x14)
				goto CLEANUP;
			goto MAIN;

		case 1:
		case 2:
		{
			const int g = gate(2);
			if (g == 1)
				goto CLEANUP;
			if (g == 2)
				return;
			goto MAIN;
		}

		case 3:
			goto GATE3;

		case 4:
		case 5:
		{
			const int g = gate(5);
			if (g == 1)
				goto CLEANUP;
			if (g == 2)
				return;
			goto BODY;
		}

		case 6:
			goto GATE6;

		default:
			goto CLEANUP;
		}

	MAIN:
	{
		Node* chain30 = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x30);
		const uint32_t gateD4 = (chain30 && chain30->m_Parameters)
			? chain30->m_Parameters[0xD4 / sizeof(uint32_t)] : 0;
		if (gateD4 != 0)
		{
			frameWait(1);
			return;
		}
		Node* target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
		int temp = 1;
		if (target)
			target->TriggerGlobalScript(0x269, &temp);
		goto GATE3;
	}

	GATE3:
	{
		const int g = gate(3);
		if (g == 1)
			goto CLEANUP;
		if (g == 2)
			return;
		frameWait(4);
		return;
	}

	BODY:
	{
		thread->CurrentLocalSlot(0) = (int)params[0x14 / sizeof(uint32_t)];
		Node* node25C = ParamNode(CacheScriptNode, 0x25C);
		uint32_t listWord = 0;
		int index = 0;
		if (node25C)
		{
			node25C->_86B4B0(4);
			if (node25C->m_Parameters)
			{
				listWord = node25C->m_Parameters[0x1C / sizeof(uint32_t)];
				index = (int)node25C->m_Parameters[0x38 / sizeof(uint32_t)];
			}
		}
		uint32_t elementWords[17] = {};
		MissionListIndexWords(listWord, index, elementWords);
		uint32_t* clone = MissionDataCloneWords(elementWords);
		MissionDataDelete(thread->CurrentLocalSlot(1));
		thread->CurrentLocalSlot(1) = (int)(uintptr_t)clone;
		int sendWord = thread->CurrentLocalSlot(0);
		SendScript(node25C, -10, &sendWord);
		goto GATE6;
	}

	GATE6:
	{
		const int g = gate(6);
		if (g == 2)
			return;
		goto CLEANUP;
	}

	CLEANUP:
		MissionDataDelete(thread->CurrentLocalSlot(1));
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
		return;
	}

	//  Purpose: mission-send local @0x7E83E0 (null local;
	//  transition target installed by State_7E8560):
	//  jump-table states 0..6 (table @0x7E853C = 8405, 844A,
	//  8491, 84D2, 84D2, 8513, 8513). State 0: when the
	//  params+0x18 float is positive (comiss/jbe 0.0 otherwise),
	//  sends -6 {node, 0x13, float} (@0x869E60) to the Cache
	//  params+0x254 node's params+0x50 node, gates pop(1)
	//  (state 1 entry), sends -16 with the float as arg to the
	//  Cache params+0x254 node itself, gates pop(2) (state 2
	//  entry), parks at state 3 with SetSleepTime(-1.0f, false)
	//  (@0x48F2E0). States 3/4 gate pop(4); states 5/6 gate
	//  pop(6) into PopFromCallstack. The float<=0 path and the
	//  gate-4 fallthrough park at state 5 and PushToCallStack
	//  (@0x48E700) Local_7E8180 with this node and dummy
	//  GlobalScriptsArray[267] (native [0xA3BBD0] =
	//  GetGlobalScriptById(60)). Every gate -1 and the default
	//  (>6) take the PopFromCallstack exit; gate result 1 is a
	//  plain ret.
	static void Local_7E83E0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		auto gate = [&](int gateState) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int result = thread->PopFromStackAndSetCurrent(gateState);
			if (result == -1)
				return 1;
			if (result == 1)
				return 2;
			return 0;
		};

		switch (state)
		{
		case 0:
			goto STATE0;
		case 1:
			goto GATE1;
		case 2:
			goto GATE2;
		case 3:
		case 4:
			goto GATE4;
		case 5:
		case 6:
			goto GATE6;
		default:
			goto POP;
		}

	STATE0:
		if (*(const float*)&params[0x18 / sizeof(uint32_t)] > 0.0f)
		{
			const float value18 = *(const float*)&params[0x18 / sizeof(uint32_t)];
			uint32_t buf[3] = {
				(uint32_t)(uintptr_t)node,
				0x13,
				*(const uint32_t*)&value18,
			};
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			SendScript(target, -6, buf);
			goto GATE1;
		}
		goto PUSH;

	GATE1:
	{
		const int g = gate(1);
		if (g == 1)
			goto POP;
		if (g == 2)
			return;
		goto SEND16;
	}

	SEND16:
	{
		float value18 = *(const float*)&params[0x18 / sizeof(uint32_t)];
		SendScript(ParamNode(CacheScriptNode, 0x254), -16, &value18);
		goto GATE2;
	}

	GATE2:
	{
		const int g = gate(2);
		if (g == 1)
			goto POP;
		if (g == 2)
			return;
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(-1.0f, false);
		return;
	}

	GATE4:
	{
		const int g = gate(4);
		if (g == 1)
			goto POP;
		if (g == 2)
			return;
		goto PUSH;
	}

	PUSH:
		thread->GetCurrentStackElement()->m_Current = 5;
		thread->PushToCallStack(&Local_7E8180, 0, node,
		                        (void*)GlobalScriptsArray[267]);
		return;

	GATE6:
	{
		const int g = gate(6);
		if (g == 2)
			return;
		goto POP;
	}

	POP:
		thread->PopFromCallstack();
		return;
	}

	//  Purpose: paired state for method 0x1FB (@0x7E8560,
	//  objdump): when params+0x1C is nonzero, installs the
	//  Handler_7E8030 -> Local_7E83E0 transition (@0x48CE10,
	//  field_4=0) on this node with global script
	//  GlobalScriptsArray[267] (native [0xA3BBD0] =
	//  GetGlobalScriptById(60)). Ends with a tail
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7E8560(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x1C / sizeof(uint32_t)] != 0)
		{
			thread->StoreMethodInformation(&Handler_7E8030, 0, &Local_7E83E0,
			                               node, (Scriptbaked*)GlobalScriptsArray[267]);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Mission", "Node", false, true);

		//  *(inst+0x60) = @0x7E8030 (objdump @0x7E85EB).
		inst->SetField60(&Handler_7E8030);

		//  Member registrations in Create @0x7E85A0 (objdump,
		//  verified against the binary; 7 members).
		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"2", 0);
		inst->AddMember(0x7c5, nullptr, 0);
		inst->AddMember(0x5b7, (char*)"20", 0);
		inst->AddMember(0x8cc, (char*)"1", 0);
		inst->AddMember(0x801, (char*)"0.000000", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);

		//  Method registrations in Create @0x7E85A0 (objdump):
		//  0x13B (@7E8030/@7E80C0), 0x13C (@7E8030/@7E80F0),
		//  0x1A0 (@7E8030/@7E8140), 0x1D7 (@7E8030/@7E8110),
		//  0x1E7 (@7E8030/@7E80B0), 0x1FB (@7E8030/@7E8560).
		//  All 6 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_7E8030, &State_7E80C0);
		inst->AddMethod(0x13c, &Handler_7E8030, &State_7E80F0);
		inst->AddMethod(0x1a0, &Handler_7E8030, &State_7E8140);
		inst->AddMethod(0x1d7, &Handler_7E8030, &State_7E8110);
		inst->AddMethod(0x1e7, &Handler_7E8030, &State_7E80B0);
		inst->AddMethod(0x1fb, &Handler_7E8030, &State_7E8560);

		//  Local registrations in Create @0x7E85A0 (objdump):
		//  (@7E8030, tINTEGER [0xA3CEB8]), (@7E83E0, null),
		//  (@7E8180, tINTEGER), (@7E8180, GlobalScriptsArray[277]
		//  [0xA3BBF8] s_mission_data -- see MissionDataNew above
		//  for the index resolution).
		inst->AddLocal(&Handler_7E8030, tINTEGER);
		inst->AddLocal(&Local_7E83E0, nullptr);
		inst->AddLocal(&Local_7E8180, tINTEGER);
		inst->AddLocal(&Local_7E8180, (DataType*)GlobalScriptsArray[277]);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Mission::Create();
