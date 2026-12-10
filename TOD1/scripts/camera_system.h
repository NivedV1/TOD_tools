class camera_system : public Scriptbaked
{
public:
	//  Script-local helper @0x4C99A0 (cdecl (thread, vec4); called by
	//  State_4CE000): _86B4B0(3), params+0x30..0x3C = vec[0..3]; local copy
	//  -> SetOrient (@88DB20); GetWorldOrient (@88CAE0) overwrites the
	//  local; _86B4B0(0x1F) (disasm-verified: all four params+0x10C..0x118
	//  words come from the GetWorldOrient output).
	static void Helper_4C99A0(ScriptThread*, const int* vec4)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(3);
		for (int i = 0; i < 4; ++i)
			parameters[(0x30 + i * 4) / sizeof(uint32_t)] = (uint32_t)vec4[i];

		int local[4] = {vec4[0], vec4[1], vec4[2], vec4[3]};
		node->SetOrient(*reinterpret_cast<Orientation*>(local));

		int quat[4] = {0, 0, 0, 0};
		node->GetWorldOrient(quat);

		node->_86B4B0(0x1F);
		for (int i = 0; i < 4; ++i)
			parameters[(0x10C + i * 4) / sizeof(uint32_t)] = (uint32_t)quat[i];
	}

	//  Script-local helper @0x4C9A70 (cdecl (thread, vec4); called by
	//  State_4CE040, objdump): local copy -> SetWorldOrient (@88E660
	//  wrapper copies vec to a stack temp, calls @87F240); bails when
	//  thread+0x3C set. Then GetOrient (@483680), normalize the quat
	//  (x87 length order w|z|y|x, 1.0f/len), SetOrient (@88DB20),
	//  _86B4B0(0x1F) + params+0x10C..0x118 = input vec[0..3], second
	//  GetOrient, _86B4B0(3) + params+0x30..0x3C = that orientation.
	static void Helper_4C9A70(ScriptThread* thread, const int* vec4)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		int buf[4] = {vec4[0], vec4[1], vec4[2], vec4[3]};
		node->SetWorldOrient(*reinterpret_cast<Orientation*>(buf));

		if (thread->HasCallStackRef())
			return;

		Orientation orient;
		node->GetOrient(orient);
		const float* of = (const float*)&orient;
		const float o0 = of[0], o1 = of[1], o2 = of[2], o3 = of[3];
		const float length = sqrtf(o3 * o3 + o2 * o2 + o1 * o1 + o0 * o0);
		const float inv = 1.0f / length;
		const float n0 = o0 * inv, n1 = o1 * inv, n2 = o2 * inv, n3 = o3 * inv;
		buf[0] = *(int*)&n0;
		buf[1] = *(int*)&n1;
		buf[2] = *(int*)&n2;
		buf[3] = *(int*)&n3;

		node->SetOrient(*reinterpret_cast<Orientation*>(buf));

		node->_86B4B0(0x1F);
		for (int i = 0; i < 4; ++i)
			parameters[(0x10C + i * 4) / sizeof(uint32_t)] = (uint32_t)vec4[i];

		Orientation orient2;
		node->GetOrient(orient2);
		node->_86B4B0(3);
		const float* of2 = (const float*)&orient2;
		for (int i = 0; i < 4; ++i)
			parameters[(0x30 + i * 4) / sizeof(uint32_t)] = *(uint32_t*)&of2[i];
	}

	//  Script-local helper @0x4C9C50 (cdecl (thread, buf); buf[0] = target
	//  node; called by State_4CE080, objdump): copies target GetPos
	//  (@483620) into the camera node at params+0xFC via SetPos
	//  (@88D6C0, w zeroed) and target GetOrient (@483680) via SetOrient
	//  (@88DB20); then three times re-reads target GetPos and stores it
	//  journaled into vec3 slots params+0x70 (_86B4B0(8)), params+0x94
	//  (_86B4B0(0xB)), params+0x7C (_86B4B0(9)).
	static void Helper_4C9C50(ScriptThread*, const int* buf)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* target = (Node*)(uintptr_t)(uint32_t)buf[0];
		Node* camera = (Node*)(uintptr_t)parameters[0xFC / sizeof(uint32_t)];

		Vector4f outPos;
		target->GetPos(outPos);
		Vector4f pos = outPos;
		((float*)&pos)[3] = 0.0f;
		camera->SetPos(pos);

		Orientation orient;
		target->GetOrient(orient);
		camera->SetOrient(orient);

		const int journals[3] = {8, 0xB, 9};
		const int offsets[3] = {0x70, 0x94, 0x7C};
		for (int k = 0; k < 3; ++k)
		{
			Vector4f p;
			target->GetPos(p);
			node->_86B4B0(journals[k]);
			const float* pf = (const float*)&p;
			for (int i = 0; i < 3; ++i)
				parameters[(offsets[k] + i * 4) / sizeof(uint32_t)] = *(uint32_t*)&pf[i];
		}
	}

	//  Script-local helper @0x4CE0B0 (cdecl (thread, buf); buf[0] =
	//  index; called by State_4CE2F0, objdump): list node =
	//  CacheScriptNode params[0x3E4]; CacheScriptNode->_86B4B0(0xD9);
	//  count = *(int*)(list+8) / *(int*)(GlobalScriptsArray[65]+0x24)
	//  (signed idiv); index >= count -> return. Element node =
	//  *(*(int**)(*(char**)(list+4)+4) + elemSize*index*4 bytes) after a
	//  second _86B4B0(0xD9); null -> return. Then reads float properties
	//  0x7B3..0x7B8 (@86A6A0 GetScriptEntityPropertyValue) off the element
	//  into params+0x140..0x154, each journaled _86B4B0(0x24..0x29) before
	//  its store; params+0x14C additionally gets _86B4B0(0x27) twice and
	//  is overwritten with 0.3f ([0x9B74EC]) after the 0x7B6 value.
	static void Helper_4CE0B0(ScriptThread*, const int* buf)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const int index = buf[0];

		char* type65 = (char*)GlobalScriptsArray[65];
		const int elemSize = *(int*)(type65 + 0x24);

		Node* listNode = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x3E4 / sizeof(uint32_t)];
		CacheScriptNode->_86B4B0(0xD9);
		const int count = *(int*)((char*)listNode + 8) / elemSize;
		if (index >= count)
			return;

		CacheScriptNode->_86B4B0(0xD9);
		char* buffer = *(char**)(*(char**)((char*)listNode + 4) + 4);
		Node* element = *(Node**)(buffer + elemSize * index * 4);
		if (!element)
			return;

		float value = 0.0f;
		element->GetScriptEntityPropertyValue(0x7B3, (uint8_t*)&value);

		node->_86B4B0(0x24);
		*(float*)&parameters[0x140 / sizeof(uint32_t)] = value;
		element->GetScriptEntityPropertyValue(0x7B4, (uint8_t*)&value);

		node->_86B4B0(0x25);
		*(float*)&parameters[0x144 / sizeof(uint32_t)] = value;
		element->GetScriptEntityPropertyValue(0x7B5, (uint8_t*)&value);

		node->_86B4B0(0x26);
		*(float*)&parameters[0x148 / sizeof(uint32_t)] = value;
		element->GetScriptEntityPropertyValue(0x7B6, (uint8_t*)&value);

		node->_86B4B0(0x27);
		*(float*)&parameters[0x14C / sizeof(uint32_t)] = value;
		node->_86B4B0(0x27);
		*(float*)&parameters[0x14C / sizeof(uint32_t)] = 0.3f;
		element->GetScriptEntityPropertyValue(0x7B7, (uint8_t*)&value);

		node->_86B4B0(0x28);
		*(float*)&parameters[0x150 / sizeof(uint32_t)] = value;
		element->GetScriptEntityPropertyValue(0x7B8, (uint8_t*)&value);

		node->_86B4B0(0x29);
		*(float*)&parameters[0x154 / sizeof(uint32_t)] = value;
	}

	//  Purpose: reset the camera node to the pose stored in parameters
	//  (orientation params+0x10, position params+0x40) and re-snapshot
	//  world state back into parameters. Script-local helper @0x4C9770
	//  (cdecl (thread, 0); called by State_4CDFB0, objdump): SetOrient
	//  (@88DB20) from params+0x10 vec4; SetPos (@88D6C0, w=0) from
	//  params+0x40 vec3; GetWorldOrient (@88CAE0) -> params+0x10C
	//  (_86B4B0(0x1F)); gate thread+0x3C -> return; GetWorldPos
	//  (@88CA80) -> params+0x12C (_86B4B0(0x21)); gate -> return;
	//  _86B4B0(3) params+0x30 = params+0x10 vec4; _86B4B0(2)
	//  params+0x20 = params+0x10 vec4; _86B4B0(9) params+0x7C =
	//  params+0x70 vec3; _86B4B0(0xA) params+0x88 = params+0x40 vec3;
	//  _86B4B0(0x16) params+0xD8..0xE0 = (0,0,0) ([0x9B7084..8C]; the
	//  fourth zero at [0x9B7090] is loaded but never stored natively).
	static void Helper_4C9770(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		int orient[4] = {(int)parameters[0x10 / sizeof(uint32_t)],
		                 (int)parameters[0x14 / sizeof(uint32_t)],
		                 (int)parameters[0x18 / sizeof(uint32_t)],
		                 (int)parameters[0x1C / sizeof(uint32_t)]};
		node->SetOrient(*reinterpret_cast<Orientation*>(orient));

		uint32_t posWords[4] = {parameters[0x40 / sizeof(uint32_t)],
		                        parameters[0x44 / sizeof(uint32_t)],
		                        parameters[0x48 / sizeof(uint32_t)], 0};
		node->SetPos(*reinterpret_cast<Vector4f*>(posWords));

		int quat[4] = {0, 0, 0, 0};
		node->GetWorldOrient(quat);
		node->_86B4B0(0x1F);
		for (int i = 0; i < 4; ++i)
			parameters[(0x10C + i * 4) / sizeof(uint32_t)] = (uint32_t)quat[i];

		if (thread->HasCallStackRef())
			return;

		Vector4f wp;
		node->GetWorldPos(wp);
		node->_86B4B0(0x21);
		const float* wf = (const float*)&wp;
		for (int i = 0; i < 3; ++i)
			parameters[(0x12C + i * 4) / sizeof(uint32_t)] = *(uint32_t*)&wf[i];

		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(3);
		for (int i = 0; i < 4; ++i)
			parameters[(0x30 + i * 4) / sizeof(uint32_t)] = parameters[(0x10 + i * 4) / sizeof(uint32_t)];

		node->_86B4B0(2);
		for (int i = 0; i < 4; ++i)
			parameters[(0x20 + i * 4) / sizeof(uint32_t)] = parameters[(0x10 + i * 4) / sizeof(uint32_t)];

		node->_86B4B0(9);
		for (int i = 0; i < 3; ++i)
			parameters[(0x7C + i * 4) / sizeof(uint32_t)] = parameters[(0x70 + i * 4) / sizeof(uint32_t)];

		node->_86B4B0(0xA);
		for (int i = 0; i < 3; ++i)
			parameters[(0x88 + i * 4) / sizeof(uint32_t)] = parameters[(0x40 + i * 4) / sizeof(uint32_t)];

		node->_86B4B0(0x16);
		parameters[0xD8 / sizeof(uint32_t)] = 0;
		parameters[0xDC / sizeof(uint32_t)] = 0;
		parameters[0xE0 / sizeof(uint32_t)] = 0;
	}

	//  Park thread handler @0x4CD2E0 (field_60; thread handler for method
	//  0x13A; REA observed FUN_004cd2e0): AdjustStackSize(3) on state 0,
	//  states 1/2 pop via @48E8F0(2), stack size decremented by 3 on the
	//  pop paths, park epilogue.
	static void Handler_4CD2E0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(3);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->DecrementStackSize();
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
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Main thread handler @0x4CD360 (20 methods; REA + objdump):
	//  state 0 AdjustStackSize(5), snapshots world orientation into
	//  params+0x10C..0x118 (_86B4B0(0x1F), GetWorldOrient @88CAE0) and
	//  world position into params+0x12C..0x134 (_86B4B0(0x21),
	//  GetWorldPos @88CA80), gated pop(1)/pop(2) into the state=3
	//  frame-wait epilogue. States 3/4 (gate pop(4)): chases position
	//  params+0x58..0x60 toward target params+0x64..0x6C at
	//  Scene::TimePassed (@A3DCC4) * 5.0 ([0x9BBEC8])/frame -- normalized
	//  step while step <= distance (slots 1..3 delta, slot 4 length),
	//  snap otherwise; slot 0 zeroed, _86B4B0(6) journaled. Default:
	//  stack size -= 5 + pop.
	static void Handler_4CD360(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(5);
			int quat[4] = {0, 0, 0, 0};
			node->GetWorldOrient(quat);
			node->_86B4B0(0x1F);
			for (int i = 0; i < 4; ++i)
				parameters[(0x10C + i * 4) / sizeof(uint32_t)] = (uint32_t)quat[i];
			goto GATE1;
		}

		case 1:
			goto GATE1;

		case 2:
			goto GATE2;

		case 3:
		case 4:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(4);
				if (result == -1)
					goto POP_EXIT;
				if (result == 1)
					return;
			}
			break;

		default:
			goto POP_EXIT;
		}

		{
			slotF(0) = 0.0f;
			const float cur0 = paramF(0x58), cur1 = paramF(0x5C), cur2 = paramF(0x60);
			const float tgt0 = paramF(0x64), tgt1 = paramF(0x68), tgt2 = paramF(0x6C);
			if (cur0 != tgt0 || cur1 != tgt1 || cur2 != tgt2)
			{
				slotF(1) = tgt0 - cur0;
				slotF(2) = tgt1 - cur1;
				slotF(3) = tgt2 - cur2;
				const float length = sqrtf(slotF(1) * slotF(1) + slotF(2) * slotF(2) + slotF(3) * slotF(3));
				slotF(4) = length;
				const float step = Scene::TimePassed * 5.0f;
				if (step <= length)
				{
					const float inv = 1.0f / length;
					slotF(1) *= inv;
					slotF(2) *= inv;
					slotF(3) *= inv;
					node->_86B4B0(6);
					paramF(0x58) = cur0 + slotF(1) * step;
					paramF(0x5C) = cur1 + slotF(2) * step;
					paramF(0x60) = cur2 + slotF(3) * step;
				}
				else
				{
					node->_86B4B0(6);
					paramF(0x58) = tgt0;
					paramF(0x5C) = tgt1;
					paramF(0x60) = tgt2;
				}
			}
		}
		goto EPILOGUE;

	GATE1:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			Vector4f wp;
			node->GetWorldPos(wp);
			node->_86B4B0(0x21);
			const float* wf = (const float*)&wp;
			parameters[0x12C / sizeof(uint32_t)] = *(uint32_t*)&wf[0];
			parameters[0x130 / sizeof(uint32_t)] = *(uint32_t*)&wf[1];
			parameters[0x134 / sizeof(uint32_t)] = *(uint32_t*)&wf[2];
		}

	GATE2:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	EPILOGUE:
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Dispatcher local @0x4CE240 (null local; REA + objdump): state 0
	//  sets state=1 and PushToCallStack(@48E700) @4CD360 with dummy
	//  [0xA3BC80] (GlobalScriptsArray[311]); states 1/2 gate pop(2),
	//  3/4 gate pop(4), default pops; epilogue state=3 +
	//  SetSleepTime(-1.0f, false) @48F2E0 (imm 0xBF800000).
	static void Local_4CE240(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->PushToCallStack(&Handler_4CD360, 0,
			                        thread->GetCurrentStackElement()->m_NodePtr,
			                        (void*)GlobalScriptsArray[311]);
			return;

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

		case 3:
		case 4:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(4);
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

		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Shared A-template (objdump): args = {value, timestamp} vs
	//  params+0xCC (signed): greater -> _86B4B0(0x13) + params+0xCC =
	//  timestamp, then the equal-path body; equal -> body only; less ->
	//  nothing. Body: optional scalar store params[scalarByteOffset] =
	//  args[0] (else params[vecByteOffset] = args[0]), then an identity
	//  vec3 read-back at vecByteOffset journaled by _86B4B0(vecJournalId)
	//  between read and store (rewind journaling, values unchanged).
	//  Ends with DecreaseStateMessageCount.
	static void ApplyTimestampVecA(ScriptThread* thread, const int* args,
	                               int vecByteOffset, int scalarByteOffset, int vecJournalId)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const int timestamp = (int)parameters[0xCC / sizeof(uint32_t)];

		if (args[1] > timestamp)
		{
			node->_86B4B0(0x13);
			parameters[0xCC / sizeof(uint32_t)] = (uint32_t)args[1];
		}
		if (args[1] >= timestamp)
		{
			if (scalarByteOffset >= 0)
				parameters[scalarByteOffset / sizeof(uint32_t)] = (uint32_t)args[0];
			else
				parameters[vecByteOffset / sizeof(uint32_t)] = (uint32_t)args[0];

			uint32_t v[3] = {parameters[vecByteOffset / sizeof(uint32_t)],
			                 parameters[(vecByteOffset + 4) / sizeof(uint32_t)],
			                 parameters[(vecByteOffset + 8) / sizeof(uint32_t)]};
			node->_86B4B0(vecJournalId);
			parameters[vecByteOffset / sizeof(uint32_t)] = v[0];
			parameters[(vecByteOffset + 4) / sizeof(uint32_t)] = v[1];
			parameters[(vecByteOffset + 8) / sizeof(uint32_t)] = v[2];
		}
		thread->DecreaseStateMessageCount();
	}

	//  Shared B-template (objdump): args = {vec[0..words-1], timestamp}
	//  vs params[tsByteOffset] (signed): greater -> _86B4B0(tsJournalId)
	//  + store timestamp, then vec store; equal -> vec store only; less
	//  -> nothing. Vec store is journaled by _86B4B0(vecJournalId) first.
	//  Ends with DecreaseStateMessageCount.
	static void ApplyTimestampVecB(ScriptThread* thread, const int* args,
	                               int vecByteOffset, int vecWords, int vecJournalId,
	                               int tsByteOffset, int tsJournalId)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const int timestamp = (int)parameters[tsByteOffset / sizeof(uint32_t)];

		if (args[vecWords] < timestamp)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (args[vecWords] > timestamp)
		{
			node->_86B4B0(tsJournalId);
			parameters[tsByteOffset / sizeof(uint32_t)] = (uint32_t)args[vecWords];
		}
		node->_86B4B0(vecJournalId);
		for (int i = 0; i < vecWords; ++i)
			parameters[(vecByteOffset + i * 4) / sizeof(uint32_t)] = (uint32_t)args[i];
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x5B8 (@0x4CD970, objdump): A-template,
	//  vec at params+0x7C (word0 = args[0]), journal _86B4B0(9).
	static void State_4CD970(ScriptThread* thread, void* args)
	{
		ApplyTimestampVecA(thread, (const int*)args, 0x7C, -1, 9);
	}

	//  Paired state for method 0x627 (@0x4CDA20, objdump): A-template,
	//  scalar params+0x80 = args[0], identity vec at params+0x7C.
	static void State_4CDA20(ScriptThread* thread, void* args)
	{
		ApplyTimestampVecA(thread, (const int*)args, 0x7C, 0x80, 9);
	}

	//  Paired state for method 0x1BD (@0x4CDAE0, objdump): A-template,
	//  scalar params+0x84 = args[0], identity vec at params+0x7C.
	static void State_4CDAE0(ScriptThread* thread, void* args)
	{
		ApplyTimestampVecA(thread, (const int*)args, 0x7C, 0x84, 9);
	}

	//  Paired state for method 0x1BE (@0x4CDC40, objdump): A-template,
	//  scalar params+0x54 = args[0], identity vec at params+0x4C,
	//  journal _86B4B0(5).
	static void State_4CDC40(ScriptThread* thread, void* args)
	{
		ApplyTimestampVecA(thread, (const int*)args, 0x4C, 0x54, 5);
	}

	//  Paired state for method 0x1BF (@0x4CDBA0, objdump): _86B4B0(5),
	//  then vec3 at params+0x4C = vec3 at params+0x40.
	static void State_4CDBA0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		node->_86B4B0(5);
		for (int i = 0; i < 3; ++i)
			parameters[(0x4C + i * 4) / sizeof(uint32_t)] =
				parameters[(0x40 + i * 4) / sizeof(uint32_t)];
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x1BA (@0x4CDBE0, objdump): B-template,
	//  vec3 at params+0x64, journal _86B4B0(7).
	static void State_4CDBE0(ScriptThread* thread, void* args)
	{
		ApplyTimestampVecB(thread, (const int*)args, 0x64, 3, 7, 0xCC, 0x13);
	}

	//  Paired state for method 0x617 (@0x4CDCF0, objdump): B-template,
	//  vec3 at params+0x7C, journal _86B4B0(9).
	static void State_4CDCF0(ScriptThread* thread, void* args)
	{
		ApplyTimestampVecB(thread, (const int*)args, 0x7C, 3, 9, 0xCC, 0x13);
	}

	//  Paired state for method 0x643 (@0x4CDD50, objdump): B-template,
	//  vec3 at params+0xA4, journal _86B4B0(13).
	static void State_4CDD50(ScriptThread* thread, void* args)
	{
		ApplyTimestampVecB(thread, (const int*)args, 0xA4, 3, 13, 0xCC, 0x13);
	}

	//  Paired state for method 0x1BC (@0x4CDE40, objdump): B-template,
	//  vec3 at params+0xB4, journal _86B4B0(15).
	static void State_4CDE40(ScriptThread* thread, void* args)
	{
		ApplyTimestampVecB(thread, (const int*)args, 0xB4, 3, 15, 0xCC, 0x13);
	}

	//  Paired state for method 0x1C1 (@0x4CDDB0, objdump): B-template
	//  with vec4 at params+0x20, timestamp params+0xC8 (args[4]),
	//  journals _86B4B0(2) (vec) / _86B4B0(0x12) (timestamp).
	static void State_4CDDB0(ScriptThread* thread, void* args)
	{
		ApplyTimestampVecB(thread, (const int*)args, 0x20, 4, 2, 0xC8, 0x12);
	}

	//  Paired state for method 0x1C0 (@0x4CDEA0, objdump): scalar
	//  B-template: args = {value, timestamp} vs params+0xC8 (signed):
	//  greater -> _86B4B0(0x12) + params+0xC8 = timestamp; then (greater
	//  or equal) _86B4B0(0x0E) + params+0xB0 = args[0].
	static void State_4CDEA0(ScriptThread* thread, void* args)
	{
		const int* data = (const int*)args;
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const int timestamp = (int)parameters[0xC8 / sizeof(uint32_t)];

		if (data[1] > timestamp)
		{
			node->_86B4B0(0x12);
			parameters[0xC8 / sizeof(uint32_t)] = (uint32_t)data[1];
		}
		if (data[1] >= timestamp)
		{
			node->_86B4B0(0x0E);
			parameters[0xB0 / sizeof(uint32_t)] = (uint32_t)data[0];
		}
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x68A (@0x4CDF10, objdump): _86B4B0(0x13),
	//  params+0xCC = 0xFFFFFFFF (timestamp invalidation).
	static void State_4CDF10(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(0x13);
		node->m_Parameters[0xCC / sizeof(uint32_t)] = 0xFFFFFFFF;
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x5B4 (@0x4CDF40, objdump): _86B4B0(0x12),
	//  params+0xC8 = 0xFFFFFFFF.
	static void State_4CDF40(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(0x12);
		node->m_Parameters[0xC8 / sizeof(uint32_t)] = 0xFFFFFFFF;
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x1BB (@0x4CDF70, objdump): _86B4B0(0x13) +
	//  params+0xCC = -1, _86B4B0(0x12) + params+0xC8 = -1 (both
	//  timestamps invalidated).
	static void State_4CDF70(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		node->_86B4B0(0x13);
		parameters[0xCC / sizeof(uint32_t)] = 0xFFFFFFFF;
		node->_86B4B0(0x12);
		parameters[0xC8 / sizeof(uint32_t)] = 0xFFFFFFFF;
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x39A (@0x4CE000, objdump): copies args
	//  vec4 to a stack buffer, calls Helper_4C99A0(thread, &buf), then
	//  DecreaseStateMessageCount.
	static void State_4CE000(ScriptThread* thread, void* args)
	{
		const int* data = (const int*)args;
		int buf[4] = {data[0], data[1], data[2], data[3]};
		Helper_4C99A0(thread, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x61F (@0x4CE040, objdump): copies args
	//  vec4 to a stack buffer, calls Helper_4C9A70(thread, &buf), then
	//  DecreaseStateMessageCount.
	static void State_4CE040(ScriptThread* thread, void* args)
	{
		const int* data = (const int*)args;
		int buf[4] = {data[0], data[1], data[2], data[3]};
		Helper_4C9A70(thread, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x1CB (@0x4CE080, objdump): buf =
	//  {args[0]}; calls Helper_4C9C50(thread, &buf), then tail
	//  DecreaseStateMessageCount.
	static void State_4CE080(ScriptThread* thread, void* args)
	{
		int buf[1] = {*(const int*)args};
		Helper_4C9C50(thread, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x626 (@0x4CE2F0, objdump): buf =
	//  {args[0]}; calls Helper_4CE0B0(thread, &buf), then tail
	//  DecreaseStateMessageCount.
	static void State_4CE2F0(ScriptThread* thread, void* args)
	{
		int buf[1] = {*(const int*)args};
		Helper_4CE0B0(thread, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x164 (@0x4CDFB0, objdump):
	//  calls Helper_4C9770(thread, 0) (camera reset, see above), then
	//  tail DecreaseStateMessageCount.
	static void State_4CDFB0(ScriptThread* thread, void*)
	{
		Helper_4C9770(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x4CE320, objdump) --
	//  camera_system initialization: resolves the CameraPos /
	//  AdjustedPivot / CollisionAdjustedPivot / VertigoPivot child
	//  nodes, snapshots this node's orientation/position (and
	//  CameraPos's position) into parameters, seeds tuning constants,
	//  finds the owning player/vehicle ancestor (params+0xE4) plus its
	//  property 0 / 0x698 values, snapshots world orientation, and
	//  transitions into the dispatcher local @4CE240 via
	//  StoreMethodInformation (@48CE10). Runs once on script start.
	static void State_4CE320(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		auto findNode = [](Node* context, const char* name) -> Node*
		{
			if (!context)
				return nullptr;
			int args[2] = {0, (int)name};
			context->FindNode_Impl(args);
			return (Node*)(uintptr_t)(uint32_t)args[0];
		};
		auto paramWords = [&](int byteOffset, const float* values, int count)
		{
			for (int i = 0; i < count; ++i)
				parameters[(byteOffset + i * 4) / sizeof(uint32_t)] = *(uint32_t*)&values[i];
		};

		Node* cameraPos = findNode(node, "CameraPos");
		node->_86B4B0(0x1B);
		parameters[0xFC / sizeof(uint32_t)] = (uint32_t)(uintptr_t)cameraPos;

		if (!thread->HasCallStackRef())
		{
			Node* adjustedPivot = findNode(node, "AdjustedPivot");
			node->_86B4B0(0x1C);
			parameters[0x100 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)adjustedPivot;

			if (!thread->HasCallStackRef())
			{
				if (adjustedPivot)
				{
					Node* collisionPivot = findNode(adjustedPivot, "CollisionAdjustedPivot");
					node->_86B4B0(0x1D);
					parameters[0x104 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)collisionPivot;

					if (thread->HasCallStackRef())
						goto END;
				}

				Node* vertigoPivot = findNode(node, "VertigoPivot");
				node->_86B4B0(0x1E);
				parameters[0x108 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)vertigoPivot;

				if (!thread->HasCallStackRef())
				{
					node->_86B4B0(0x14);
					parameters[0xD0 / sizeof(uint32_t)] = parameters[0xFC / sizeof(uint32_t)];

					Orientation orient;
					node->GetOrient(orient);
					const float* of = (const float*)&orient;
					node->_86B4B0(1);
					paramWords(0x10, of, 4);
					node->_86B4B0(3);
					paramWords(0x30, of, 4);
					node->_86B4B0(2);
					paramWords(0x20, of, 4);

					Vector4f pos;
					node->GetPos(pos);
					node->_86B4B0(4);
					paramWords(0x40, (const float*)&pos, 3);

					Vector4f camPos;
					((Node*)(uintptr_t)parameters[0xD0 / sizeof(uint32_t)])->GetPos(camPos);
					node->_86B4B0(8);
					paramWords(0x70, (const float*)&camPos, 3);

					node->_86B4B0(0xB);
					for (int i = 0; i < 3; ++i)
						parameters[(0x94 + i * 4) / sizeof(uint32_t)] =
							parameters[(0x70 + i * 4) / sizeof(uint32_t)];

					node->_86B4B0(9);
					for (int i = 0; i < 3; ++i)
						parameters[(0x7C + i * 4) / sizeof(uint32_t)] =
							parameters[(0x70 + i * 4) / sizeof(uint32_t)];

					node->_86B4B0(0xA);
					for (int i = 0; i < 3; ++i)
						parameters[(0x88 + i * 4) / sizeof(uint32_t)] =
							parameters[(0x40 + i * 4) / sizeof(uint32_t)];

					node->_86B4B0(5);
					for (int i = 0; i < 3; ++i)
						parameters[(0x4C + i * 4) / sizeof(uint32_t)] =
							parameters[(0x40 + i * 4) / sizeof(uint32_t)];

					node->_86B4B0(0xE);
					*(float*)&parameters[0xB0 / sizeof(uint32_t)] = 5.0f;
					node->_86B4B0(0xF);
					*(float*)&parameters[0xB4 / sizeof(uint32_t)] = 2.0f;
					*(float*)&parameters[0xB8 / sizeof(uint32_t)] = 10.0f;
					*(float*)&parameters[0xBC / sizeof(uint32_t)] = 1.0f;

					node->_86B4B0(0x23);
					parameters[0x13C / sizeof(uint32_t)] = 0;

					//  Native also materializes the (0,1,0,0) constant
					//  vec4 ([0x9B70B4..C0]) into a dead stack buffer
					//  through a pointer here; only the parameter
					//  stores below are observable.
					node->_86B4B0(0x2B);
					*(float*)&parameters[0x15C / sizeof(uint32_t)] = 0.0f;
					*(float*)&parameters[0x160 / sizeof(uint32_t)] = 1.0f;
					*(float*)&parameters[0x164 / sizeof(uint32_t)] = 0.0f;

					//  Ancestor search: first parent (up to 3 levels)
					//  passing HasPropertyId(Cache params[0xCC]), else
					//  this node; journaled _86B4B0(0x17) into +0xE4.
					Node* ancestor = node;
					Node* cursor = node->m_Parent;
					for (int depth = 0; depth < 3 && cursor; ++depth)
					{
						int ga[2] = {0, (int)CacheScriptNode->m_Parameters[0xCC / sizeof(uint32_t)]};
						cursor->HasPropertyId(ga);
						if (ga[0] != 0)
						{
							ancestor = cursor;
							break;
						}
						cursor = cursor->m_Parent;
					}
					node->_86B4B0(0x17);
					parameters[0xE4 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)ancestor;

					int prop0 = 0;
					if (ancestor->m_ScriptEntity && ancestor->m_ScriptEntity->Script)
						ancestor->m_ScriptEntity->Script->GetEntityPropertyValue(ancestor, 0, &prop0);
					node->_86B4B0(0x19);
					parameters[0xEC / sizeof(uint32_t)] = (uint32_t)prop0;

					if (prop0 == 0)
					{
						int prop698 = 0;
						ancestor->GetScriptEntityPropertyValue(0x698, (uint8_t*)&prop698);
						node->_86B4B0(0x18);
						parameters[0xE8 / sizeof(uint32_t)] = (uint32_t)prop698;
					}

					int quat[4] = {0, 0, 0, 0};
					node->GetWorldOrient(quat);
					node->_86B4B0(0x2C);
					for (int i = 0; i < 4; ++i)
						parameters[(0x168 + i * 4) / sizeof(uint32_t)] = (uint32_t)quat[i];

					if (!thread->HasCallStackRef())
					{
						thread->StoreMethodInformation(&Handler_4CD2E0, 0, &Local_4CE240,
						                               node,
						                               Scriptbaked::GetGlobalScriptByName("camera_system"));
					}
				}
			}
		}

	END:
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("camera_system", "Node", false, true);

		//  *(inst+0x60) = FUN_004CD2E0 (REA @0x4CE8C0, observed).
		inst->SetField60(&Handler_4CD2E0);

		inst->AddMember(0x373, (char*)"15", 0);
		inst->AddMember(0xbee, nullptr, 0);
		inst->AddMember(0xbeb, nullptr, 0);
		inst->AddMember(0x16c3, nullptr, 0);
		inst->AddMember(0x7aa, nullptr, 0);
		inst->AddMember(0x16c4, nullptr, 0);
		inst->AddMember(0x16c5, nullptr, 0);
		inst->AddMember(0x16c6, nullptr, 0);
		inst->AddMember(0x7ac, nullptr, 0);
		inst->AddMember(0x15fc, nullptr, 0);
		inst->AddMember(0x16c7, nullptr, 0);
		inst->AddMember(0x16c8, nullptr, 0);
		inst->AddMember(0x641, (char*)"1.000000", 0);
		inst->AddMember(0x16c9, nullptr, 0);
		inst->AddMember(0x1567, nullptr, 0);
		inst->AddMember(0x1685, nullptr, 0);
		inst->AddMember(0x785, (char*)"false", 0);
		inst->AddMember(0x16ca, (char*)"false", 0);
		inst->AddMember(0x7ab, (char*)"0", 0);
		inst->AddMember(0x15fd, (char*)"0", 0);
		inst->AddMember(0x15f9, nullptr, 0);
		inst->AddMember(0x786, nullptr, 0);
		inst->AddMember(0x16cb, nullptr, 0);
		inst->AddMember(0x16cc, nullptr, 0);
		inst->AddMember(0x16cd, nullptr, 0);
		inst->AddMember(0x16ce, nullptr, 0);
		inst->AddMember(0x16cf, nullptr, 0);
		inst->AddMember(0xbea, nullptr, 0);
		inst->AddMember(0x16d0, nullptr, 0);
		inst->AddMember(0x16d1, nullptr, 0);
		inst->AddMember(0x94a, nullptr, 0);
		inst->AddMember(0x16d2, nullptr, 0);
		inst->AddMember(0x16d3, nullptr, 0);
		inst->AddMember(0x16d4, nullptr, 0);
		inst->AddMember(0x7a9, (char*)"true", 0);
		inst->AddMember(0x15f8, (char*)"false", 0);
		inst->AddMember(0x7b3, (char*)"0.100000", 0);
		inst->AddMember(0x7b4, (char*)"7.500000", 0);
		inst->AddMember(0x7b5, (char*)"0.150000", 0);
		inst->AddMember(0x7b6, (char*)"4.000000", 0);
		inst->AddMember(0x7b7, (char*)"4.000000", 0);
		inst->AddMember(0x7b8, (char*)"0.200000", 0);
		inst->AddMember(0x16d5, (char*)"true", 0);
		inst->AddMember(0x16d6, nullptr, 0);
		inst->AddMember(0x16d7, nullptr, 0);
		inst->AddMember(0x16d8, (char*)"false", 0);

		//  Method registrations in @0x4CE8C0 (observed; AddMethod @48A690):
		//  0x13A (@4CD2E0/@4CE320), 0x164 (@4CD360/@4CDFB0),
		//  0x1BA (@4CD360/@4CDBE0), 0x1BB (@4CD360/@4CDF70),
		//  0x1BC (@4CD360/@4CDE40), 0x1BD (@4CD360/@4CDAE0),
		//  0x1BE (@4CD360/@4CDC40), 0x1BF (@4CD360/@4CDBA0),
		//  0x1C0 (@4CD360/@4CDEA0), 0x1C1 (@4CD360/@4CDDB0),
		//  0x1CB (@4CD360/@4CE080), 0x395 (@4CD360/@4CDFD0),
		//  0x39A (@4CD360/@4CE000), 0x5B4 (@4CD360/@4CDF40),
		//  0x5B8 (@4CD360/@4CD970), 0x617 (@4CD360/@4CDCF0),
		//  0x61F (@4CD360/@4CE040), 0x626 (@4CD360/@4CE2F0),
		//  0x627 (@4CD360/@4CDA20), 0x643 (@4CD360/@4CDD50),
		//  0x68A (@4CD360/@4CDF10).
		//  Registered here (20): 0x13A, 0x164, 0x1BA, 0x1BB, 0x1BC, 0x1BD, 0x1BE, 0x1BF,
		//  0x1C0, 0x1C1, 0x1CB, 0x39A, 0x5B4, 0x5B8, 0x617, 0x61F, 0x626, 0x627, 0x643, 0x68A.
		//  Deferred with exact blockers:
		//  - 0x395 state @4CDFD0: calls helper @4C9DE0 (~25k-char REA
		//    camera-math body) - needs disasm port.
		inst->AddMethod(0x13a, &Handler_4CD2E0, &State_4CE320);
		inst->AddMethod(0x164, &Handler_4CD360, &State_4CDFB0);
		inst->AddMethod(0x1ba, &Handler_4CD360, &State_4CDBE0);
		inst->AddMethod(0x1bb, &Handler_4CD360, &State_4CDF70);
		inst->AddMethod(0x1bc, &Handler_4CD360, &State_4CDE40);
		inst->AddMethod(0x1bd, &Handler_4CD360, &State_4CDAE0);
		inst->AddMethod(0x1be, &Handler_4CD360, &State_4CDC40);
		inst->AddMethod(0x1bf, &Handler_4CD360, &State_4CDBA0);
		inst->AddMethod(0x1c0, &Handler_4CD360, &State_4CDEA0);
		inst->AddMethod(0x1c1, &Handler_4CD360, &State_4CDDB0);
		inst->AddMethod(0x1cb, &Handler_4CD360, &State_4CE080);
		inst->AddMethod(0x39a, &Handler_4CD360, &State_4CE000);
		inst->AddMethod(0x5b4, &Handler_4CD360, &State_4CDF40);
		inst->AddMethod(0x5b8, &Handler_4CD360, &State_4CD970);
		inst->AddMethod(0x617, &Handler_4CD360, &State_4CDCF0);
		inst->AddMethod(0x61f, &Handler_4CD360, &State_4CE040);
		inst->AddMethod(0x626, &Handler_4CD360, &State_4CE2F0);
		inst->AddMethod(0x627, &Handler_4CD360, &State_4CDA20);
		inst->AddMethod(0x643, &Handler_4CD360, &State_4CDD50);
		inst->AddMethod(0x68a, &Handler_4CD360, &State_4CDF10);

		//  Local registrations in @0x4CE8C0 (observed): (@4CD2E0, tVECTOR)
		//  (DAT_00A3CEB4), (@4CE240, null), (@4CD360, tTRUTH)
		//  (DAT_00A3CEC4), (@4CD360, tVECTOR), (@4CD360, tNUMBER)
		//  (DAT_00A3CEC0).
		inst->AddLocal(&Handler_4CD2E0, tVECTOR);
		inst->AddLocal(&Local_4CE240, nullptr);
		inst->AddLocal(&Handler_4CD360, tTRUTH);
		inst->AddLocal(&Handler_4CD360, tVECTOR);
		inst->AddLocal(&Handler_4CD360, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

camera_system::Create();
