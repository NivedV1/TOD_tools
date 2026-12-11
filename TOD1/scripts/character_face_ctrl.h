class character_face_ctrl : public Scriptbaked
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
	//  null guards are port-side (bird_root SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: fetch one element of the CacheScriptNode
	//  params[0x53C] list (list(entity) buffer) at index: journals
	//  CacheScriptNode->_86B4B0(0x12F) after reading the list word,
	//  then reads buffer[elemSize65 * index * 4] where buffer =
	//  *(*(list+4)+4) and elemSize65 = *(int*)(GlobalScriptsArray[65]
	//  +0x24) ([0xA3B8A8]). Null guards are port-side (native
	//  dereferences the chain directly) and yield element 0.
	static uint32_t FetchCache53CElement(int index)
	{
		if (!CacheScriptNode || !CacheScriptNode->m_Parameters)
			return 0;
		char* listNode = (char*)(uintptr_t)CacheScriptNode->m_Parameters[0x53C / sizeof(uint32_t)];
		CacheScriptNode->_86B4B0(0x12F);
		DataType* list65 = (DataType*)GlobalScriptsArray[65];
		if (!list65 || !listNode)
			return 0;
		const int elemSize = *(int*)((char*)list65 + 0x24);
		if (elemSize == 0 || index < 0 || (uintptr_t)listNode < 0x1000000)
			return 0;
		auto* list = (std::vector<char>*)listNode;
		const size_t stride = (size_t)elemSize * 4;
		if (((size_t)index + 1) * stride > list->size())
			return 0;
		return *(uint32_t*)(list->data() + (size_t)index * stride);
	}

	//  Purpose: AnimLayer::SetBlendFinishedEvent (@0x5011A0,
	//  SecuROM thunk jmp *[0x12AF2C8] at entry in the unpacked
	//  EXE) modelled on the port AnimLayer body for this node:
	//  StoreProperty(23, word, tINTEGER), then store the event.
	//  AnimLayer.h is not included in this translation unit, so
	//  the field is addressed by its AnimLayer offset +0xA8
	//  (character_physic_ctrl SetSpeedMultiplier_5010A0 precedent;
	//  offset anchored by SpeedMultiplier at +0x8C).
	static void SetBlendFinishedEvent_5011A0(Node* node, uint32_t event)
	{
		if (!node)
			return;
		uint32_t* field = reinterpret_cast<uint32_t*>((char*)node + 0xA8);
		node->StoreProperty(23, field, tINTEGER);
		*field = event;
	}

	//  Purpose: AnimLayer::SetEvent (@0x501180, SecuROM thunk
	//  jmp *[0x12B0528] at entry): StoreProperty(22, word,
	//  tINTEGER), then store the event. Field at AnimLayer
	//  offset +0xA4, modelled as in SetBlendFinishedEvent_5011A0.
	static void SetEvent_501180(Node* node, uint32_t event)
	{
		if (!node)
			return;
		uint32_t* field = reinterpret_cast<uint32_t*>((char*)node + 0xA4);
		node->StoreProperty(22, field, tINTEGER);
		*field = event;
	}

	//  Purpose: park thread handler @0x541A50 (field_60; thread
	//  handler for method 0x13A, objdump): AdjustStackSize(1) on
	//  state 0, states 1/2 pop via @48E8F0(2), stack size
	//  decremented by 1 (decw @0x541A82) on the pop paths, then
	//  the park epilogue (state=1, Sleeping set / SleepRealTime
	//  cleared, GetSceneTime, sleep deadline -1).
	static void Handler_541A50(ScriptThread* thread)
	{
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

	//  Purpose: main thread handler @0x541AD0 (thread handler for
	//  methods 0x17C/0x65D, objdump; jump table @0x541BC4 =
	//  {0x541AF5, 0x541B79, 0x541B00, 0x541B00} for states 0..3):
	//  state 0 AdjustStackSize(1) into the body, states 2/3 gate
	//  pop(3) into the body. Body: node->_86B4B0(2),
	//  params+0x0C = 1, CacheScriptNode->_86B4B0(0x12F) (in the
	//  fetch), element fetch from the Cache params[0x53C] list at
	//  index params+0x0C, TriggerScript(0x47, 0x65, {element, -1})
	//  (@86A2B0) on this node. State 1 enters at the post-body
	//  gate pop(1) (@0x541B79); gate result -1 pops the callstack
	//  with one stack-size decrement (@0x541BB2), result 1 simply
	//  returns (@0x541BBD). Epilogue: state=2 +
	//  SetSleepTime(-1.0f, false).
	static void Handler_541AD0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		int result = 0;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			goto BODY;

		case 1:
			goto GATE1;

		case 2:
		case 3:
			goto GATE3;

		default:
			goto POP_EXIT;
		}

	GATE3:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	BODY:
		node->_86B4B0(2);
		parameters[0x0C / sizeof(uint32_t)] = 1;
		{
			const int index = (int)parameters[0x0C / sizeof(uint32_t)];
			int buf[2] = {(int)FetchCache53CElement(index), -1};
			node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
		}

	GATE1:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

		thread->GetCurrentStackElement()->m_Current = 2;
		thread->SetSleepTime(-1.0f, false);
		return;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: dispatcher local @0x541C10 (registered null
	//  local, installed by State_542090; objdump; jump table
	//  @0x541D8C = {0x541C36, 0x541C88, 0x541CF1, 0x541D3A,
	//  0x541D3A, 0x541D62} for states 0..5): state 0 is two-phase
	//  by params+0x10 -- zero fires TriggerScript(0x47, 0x65,
	//  {element, -1}) into the state-1 gate pop(1), nonzero fires
	//  TriggerScript(0x46, 0x64, {element, -1}) into the state-2
	//  gate pop(2); element is fetched from the Cache
	//  params[0x53C] list at index params+0x0C (Cache journal
	//  _86B4B0(0x12F) in the fetch). Past gate 2: _86B4B0(3),
	//  params+0x10 = 0, epilogue state=3 +
	//  SetSleepTime(params+0x04 as float, false). States 3/4 gate
	//  pop(4) into TriggerGlobalScript(0x65D) (@86A340) on this
	//  node, then state 5 gates pop(5) and falls through to the
	//  pop exit (@0x541D7C: PopFromCallstack, regular call, then
	//  return @0x541D83); gate result 1 returns directly.
	static void Local_541C10(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		int result = 0;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			goto CASE0;

		case 1:
			goto GATE1;

		case 2:
			goto GATE2;

		case 3:
		case 4:
			goto GATE34;

		case 5:
			goto GATE5;

		default:
			goto POP_EXIT;
		}

	CASE0:
		if ((int)parameters[0x10 / sizeof(uint32_t)] == 0)
		{
			const int index = (int)parameters[0x0C / sizeof(uint32_t)];
			int buf[2] = {(int)FetchCache53CElement(index), -1};
			node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
		}
		else
		{
			const int index = (int)parameters[0x0C / sizeof(uint32_t)];
			int buf[2] = {(int)FetchCache53CElement(index), -1};
			node->TriggerScript(0x46, 0x64, (const uint8_t*)buf);
			goto GATE2;
		}

	GATE1:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto EPILOGUE;

	GATE2:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(3);
		parameters[0x10 / sizeof(uint32_t)] = 0;

	EPILOGUE:
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(
			*(const float*)&parameters[0x04 / sizeof(uint32_t)], false);
		return;

	GATE34:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->TriggerGlobalScript(0x65D, nullptr);

	GATE5:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	POP_EXIT:
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13A (@0x541DB0,
	//  objdump) -- face-control initialization: slot0
	//  (CurrentLocalSlot(0), the native *slotPtr at
	//  CurrentLocalOffset) zeroed, node->_86B4B0(2) with
	//  params+0x0C = 1, then pushes the value 1 onto the
	//  list216 (GlobalScriptsArray[216], [0xA3BB04]) list whose
	//  handle word is params+0x08, CommonScriptNode
	//  params[0x294] times (pre-check count-1 >= 0; loop pushes,
	//  increments slot0, repeats while slot0 <= count-1), each
	//  push journaled _86B4B0(1). Then AnimLayer blend/event
	//  setters cleared to -1 (SetBlendFinishedEvent @0x5011A0,
	//  then SetEvent @0x501180; see the raw-offset helpers).
	//  Finally eleven PerformOperation(0xB) element sets on the
	//  same list, each journaled _86B4B0(1), with
	//  {index, value} = {0,2} {1,1} {2,8} {3,3} {4,5} {5,6}
	//  {6,7} {7,4} {8,1} {9,1} {10,1}; ListType::PerformOperation
	//  takes pointer arrays (repo convention, bd807ca): op9
	//  {&value, &handle}, op0xB {&index, &value, &handle}, the
	//  handle word being params+0x08 (ops gated port-side on a
	//  non-zero handle, native passes it inline). Ends with
	//  StoreMethodInformation(@48CE10: field_4=0) pairing
	//  @541A50 -> @541AD0 on this node with the script global
	//  [0xA3B9A8] (resolved via GetGlobalScriptByName), then
	//  tail DecreaseStateMessageCount.
	static void State_541DB0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		DataType* list216 = (DataType*)GlobalScriptsArray[216];
		uint32_t& handleWord = parameters[0x08 / sizeof(uint32_t)];

		node->_86B4B0(2);
		parameters[0x0C / sizeof(uint32_t)] = 1;
		thread->CurrentLocalSlot(0) = 0;

		const int count = (CommonScriptNode && CommonScriptNode->m_Parameters)
			? (int)CommonScriptNode->m_Parameters[0x294 / sizeof(uint32_t)]
			: 0;
		if (count - 1 >= 0)
		{
			do
			{
				node->_86B4B0(1);
				if (list216 && handleWord)
				{
					int value = 1;
					int* pp[2] = {(int*)(intptr_t)value, (int*)&handleWord};
					list216->PerformOperation(9, pp);
				}
				++thread->CurrentLocalSlot(0);
			} while (thread->CurrentLocalSlot(0) <= count - 1);
		}

		SetBlendFinishedEvent_5011A0(node, 0xFFFFFFFF);
		SetEvent_501180(node, 0xFFFFFFFF);

		const int indices[11] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
		const int values[11] = {2, 1, 8, 3, 5, 6, 7, 4, 1, 1, 1};
		for (int i = 0; i < 11; ++i)
		{
			node->_86B4B0(1);
			if (list216 && handleWord)
			{
				int index = indices[i];
				int value = values[i];
				int* pp[3] = {&index, &value, (int*)&handleWord};
				list216->PerformOperation(0xB, pp);
			}
		}

		thread->StoreMethodInformation(&Handler_541A50, 0, &Handler_541AD0,
		                               node,
		                               Scriptbaked::GetGlobalScriptByName("character_face_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x17C (@0x542090,
	//  objdump): args = {index, a1, a2}. When args[0] != 1:
	//  journals _86B4B0(1) twice, then compares the list216
	//  element at args[0] with the element at params+0x0C
	//  (byte offsets elemSize216 * index * 4 into the buffer at
	//  *(*(params[0x08] handle+4)+4)); signed less-than jumps
	//  straight to the DecreaseStateMessageCount tail. Otherwise
	//  (or when args[0] == 1) slot0 = 1; for args[0] in
	//  {8, 9, 10} it sends -31 (@869E60) to the node at Cache
	//  params[0x254] -> params[0x3C] with a one-word buffer
	//  holding this node's grandparent (m_Parent->m_Parent,
	//  native *(this+0x40)+0x40), and a zeroed buffer clears
	//  slot0. slot0 == 0 -> Decrease tail. Else:
	//  _86B4B0(2), params+0x0C = args[0], _86B4B0(0),
	//  params+0x04 = args[1], _86B4B0(3), params+0x10 = args[2]
	//  (stores land between the journal calls in the native
	//  instruction order), finally StoreMethodInformation
	//  (@48CE10: field_4=0) pairing @541AD0 -> @541C10 on this
	//  node with the script global [0xA3B9A8] (resolved via
	//  GetGlobalScriptByName). List compare guards are
	//  port-side (native dereferences the list buffer).
	static void State_542090(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const int* data = (const int*)args;

		if (data[0] != 1)
		{
			node->_86B4B0(1);
			node->_86B4B0(1);

			DataType* list216 = (DataType*)GlobalScriptsArray[216];
			const uint32_t handleWord = parameters[0x08 / sizeof(uint32_t)];
			bool less = false;
			if (list216 && handleWord)
			{
				if (handleWord >= 0x1000000)
				{
					//  Port ListType storage is a std::vector<char>*.
					auto* list = (std::vector<char>*)(uintptr_t)handleWord;
					const int elemSize = *(int*)((char*)list216 + 0x24);
					const int idxParams = (int)parameters[0x0C / sizeof(uint32_t)];
					const size_t stride = (size_t)elemSize * 4;
					if (elemSize != 0 && idxParams >= 0 && data[0] >= 0 &&
					    ((size_t)idxParams + 1) * stride <= list->size() &&
					    ((size_t)data[0] + 1) * stride <= list->size())
					{
						const char* buffer = list->data();
						const int elemParams = *(const int*)(buffer
							+ elemSize * idxParams * 4);
						const int elemArgs = *(const int*)(buffer + elemSize * data[0] * 4);
						less = elemArgs < elemParams;
					}
				}
			}
			if (less)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		thread->CurrentLocalSlot(0) = 1;

		if (data[0] == 8 || data[0] == 9 || data[0] == 10)
		{
			Node* grandparent = node->m_Parent ? node->m_Parent->m_Parent : nullptr;
			int buf[1] = {(int)(uintptr_t)grandparent};
			Node* cacheNode = ParamNode(CacheScriptNode, 0x254);
			SendScript(ParamNode(cacheNode, 0x3C), -31, buf);
			if (buf[0] == 0)
				thread->CurrentLocalSlot(0) = 0;
		}

		if (thread->CurrentLocalSlot(0) == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(2);
		parameters[0x0C / sizeof(uint32_t)] = (uint32_t)data[0];
		node->_86B4B0(0);
		parameters[0x04 / sizeof(uint32_t)] = (uint32_t)data[1];
		node->_86B4B0(3);
		parameters[0x10 / sizeof(uint32_t)] = (uint32_t)data[2];

		thread->StoreMethodInformation(&Handler_541AD0, 0, &Local_541C10,
		                               node,
		                               Scriptbaked::GetGlobalScriptByName("character_face_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x65D (@0x541BE0,
	//  objdump): StoreMethodInformation(@48CDF0: field_4=-1)
	//  pairing @541AD0 -> @541AD0 on CurrentScriptNode with the
	//  script global [0xA3B9A8] (resolved via
	//  GetGlobalScriptByName), then tail DecreaseStateMessageCount
	//  (@48CD50 reached by jmp).
	static void State_541BE0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_541AD0, -1, &Handler_541AD0,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("character_face_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_face_ctrl", "AnimLayer", false, true);
		
		inst->AddMember(0xbbb, nullptr, 0);
		inst->AddMember(0x166b, nullptr, 0);
		inst->AddMember(0x166c, nullptr, 0);
		inst->AddMember(0x166d, (char*)"false", 0);
		//  *(inst+0x60) = FUN_00541A50 (objdump @0x542208, observed).
		inst->SetField60(&Handler_541A50);

		//  Method registrations in @0x542247 (observed; AddMethod
		//  @48A690): 0x13A (thread @541A50, state @541DB0), 0x17C
		//  (thread @541AD0, state @542090), 0x65D (thread @541AD0,
		//  state @541BE0).
		inst->AddMethod(0x13a, &Handler_541A50, &State_541DB0);
		inst->AddMethod(0x17c, &Handler_541AD0, &State_542090);
		inst->AddMethod(0x65d, &Handler_541AD0, &State_541BE0);

		//  Local registrations in @0x542289 (observed): (@541A50,
		//  tINTEGER [0xA3CEB8]), (@541AD0, tTRUTH [0xA3CEC4]),
		//  (@541C10, null).
		inst->AddLocal(&Handler_541A50, tINTEGER);
		inst->AddLocal(&Handler_541AD0, tTRUTH);
		inst->AddLocal(&Local_541C10, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_face_ctrl::Create();