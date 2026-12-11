class target_dummy_body_part : public Scriptbaked
{
public:
	//  Purpose: poll a script-entity property word
	//  (@0x86A6A0 GetScriptEntityPropertyValue) into a zeroed
	//  word (camera_system PollPropNode_86A6A0 precedent).
	static uint32_t PollPropWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: grandparent node (parent's parent, [node+0x40]
	//  twice: the native poll/call target chain in
	//  Handler_7B3FE0 polls property 0x7D7 on it). Null guards
	//  are port-side.
	static Node* GrandparentNode(Node* node)
	{
		return (node && node->m_Parent) ? node->m_Parent->m_Parent : nullptr;
	}

	//  Purpose: word at a list-storage byte offset in a
	//  GlobalScriptsArray[65] list buffer (native idiom
	//  *(buffer + elemSize65 * K): generic_particle_emitter
	//  precedent, byte offset replicated literally).
	static uint32_t ListWord65AtByteOffset(uint32_t listWord, int byteOffsetK)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[65];
		if (!type || !listWord || listWord < 0x1000000 || byteOffsetK < 0)
			return 0;
		const int elemSize = *(const int*)((const char*)type + 0x24);
		if (elemSize == 0)
			return 0;
		//  Port ListType storage is a std::vector<char>*; keep the
		//  native byte formula elemSize*K against vector data.
		auto* list = (std::vector<char>*)(uintptr_t)listWord;
		const size_t off = (size_t)elemSize * (size_t)byteOffsetK;
		if (off + 4 > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + off);
	}

	//  Purpose: clamp a float to [lo, hi] with the native
	//  Handler_7B3FE0 branch pattern (below lo -> lo, above
	//  hi -> hi), used for the property-0x1E2/0x1E6 setters.
	static float ClampRange(float v, float lo, float hi)
	{
		if (v < lo)
			return lo;
		if (hi < v)
			return hi;
		return v;
	}

	//  Purpose: no-Adjust park thread handler @0x7B3E50
	//  (field_60; thread handler for method 0x13A): state 0
	//  parks directly; states 1/2 gate pop(2); -1/default pops
	//  the callstack with no stack-size decrement; gate result
	//  1 returns; otherwise parks (global_prop_list
	//  Handler_688F40 shape, objdump @0x7B3E50).
	static void Handler_7B3E50(ScriptThread* thread)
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

	//  Purpose: sleep thread handler @0x7B3EC0 (thread handler
	//  for the first method 0x1FD registration): state 0 sets
	//  state 1 and sleeps -1.0 s (SetSleepTime @48F2E0);
	//  states 1/2 gate pop(2) and otherwise pop the callstack
	//  (no stack-size decrement); default pops. Only a gate
	//  result of 1 returns quietly.
	static void Handler_7B3EC0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				if (thread->PopFromStackAndSetCurrent(2) == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: body-part decay handler @0x7B3FE0 (thread
	//  handler for the second method 0x1FD registration;
	//  locals tNUMBER slot 0, tEntity slot 1; jump table
	//  @0x7B4374, states 0-6, >6 pops with a two-slot
	//  decrement). State 0 adjusts 2 slots. Decays
	//  params+0x04 by params+0x0C * TimePassed in the
	//  epilogue, rotating the node by the per-frame amount
	//  (RotateX @88E560): at or below zero it zeroes
	//  params+0x04, rotates 0, re-parks into Handler_7B3EC0
	//  (journal 3, params+0x10 = 0, StoreMethodInformation
	//  @48CDF0 pair) and pops after the pop(6) gate;
	//  above zero it accumulates params+0x10, stores
	//  params+0x04/params+0x08 to slot 0, and -- when the
	//  grandparent's property 0x7D7 node is set -- calls
	//  its property 0x1E2 setter with clamp(slot0 * 0.7,
	//  0, 1); past pi of accumulated params+0x10 it wraps
	//  by pi, journals 0xD6 on the Cache node, stores the
	//  Cache params+0x3D8 list element at byte offset
	//  elemSize65*0x38 to slot 1, calls property 0x1E6 with
	//  clamp(slot0 * 1.5, 0.1, 1.5), and fires
	//  TriggerScript 0x49/0xE7 ({-1, slot1}) on the
	//  property-0x7D7 node. Gates pop(1)/pop(4)/pop(5)/
	//  pop(2) guard the sequential steps; the epilogue sets
	//  state 3 and frame-waits like the camera handlers.
	static void Handler_7B3FE0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&params[byteOffset / sizeof(uint32_t)]);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		int result = 0;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(2);
			goto MAIN_BODY;
		case 1:
			goto GATE1;
		case 2:
			goto GATE2;
		case 3:
		case 4:
			goto GATE4;
		case 5:
			goto GATE5;
		case 6:
			goto GATE6;
		default:
			goto POP_EXIT;
		}

	GATE4:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	MAIN_BODY:
		if (!(paramF(0x4) > 0.0f))
		{
			node->_86B4B0(0);
			paramF(0x4) = 0.0f;
			{
				float zeroArg = 0.0f;
				node->RotateX(&zeroArg);
			}
			goto GATE5;
		}

		{
			float rotateArg = paramF(0x4) * Scene::TimePassed;
			node->RotateX(&rotateArg);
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

		node->_86B4B0(3);
		paramF(0x10) = paramF(0x4) * Scene::TimePassed + paramF(0x10);
		slotF(0) = paramF(0x4) / paramF(0x8);

		if (PollPropWord_86A6A0(GrandparentNode(node), 0x7d7) != 0)
		{
			Node* const propNode = (Node*)(uintptr_t)PollPropWord_86A6A0(GrandparentNode(node), 0x7d7);
			float setterValue = ClampRange(slotF(0) * 0.7f, 0.0f, 1.0f);
			if (propNode)
				propNode->CallPropertySetter(0x1e2, &setterValue);
		}

		if (!(paramF(0x10) > 3.1415927f))
			goto EPILOGUE;

		node->_86B4B0(3);
		paramF(0x10) = paramF(0x10) - 3.1415927f;

		if (PollPropWord_86A6A0(GrandparentNode(node), 0x7d7) == 0)
			goto EPILOGUE;

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xd6);
		thread->CurrentLocalSlot(1) = (int)(CacheScriptNode && CacheScriptNode->m_Parameters
			? ListWord65AtByteOffset(CacheScriptNode->m_Parameters[0x3d8 / sizeof(uint32_t)], 0x38)
			: 0);
		slotF(0) = paramF(0x4) / paramF(0x8);

		{
			Node* const propNode2 = (Node*)(uintptr_t)PollPropWord_86A6A0(GrandparentNode(node), 0x7d7);
			float setterValue2 = ClampRange(slotF(0) * 1.5f, 0.1f, 1.5f);
			if (propNode2)
				propNode2->CallPropertySetter(0x1e6, &setterValue2);
		}

		{
			Node* const propNode3 = (Node*)(uintptr_t)PollPropWord_86A6A0(GrandparentNode(node), 0x7d7);
			int buf[2] = {-1, thread->CurrentLocalSlot(1)};
			if (propNode3)
				propNode3->TriggerScript(0x49, 0xe7, (const uint8_t*)buf);
		}

	GATE2:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	EPILOGUE:
		node->_86B4B0(0);
		paramF(0x4) = paramF(0x4) - paramF(0xc) * Scene::TimePassed;
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	GATE5:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

		node->_86B4B0(3);
		paramF(0x10) = 0.0f;
		thread->StoreMethodInformation(&Handler_7B3FE0, -1, &Handler_7B3EC0,
		                               node, (Scriptbaked*)GlobalScriptsArray[305]);

	GATE6:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(6);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	POP_EXIT:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13A (@0x7B3F60,
	//  objdump): journals 0/1/2 storing 0.0f to params+0x04,
	//  25.1327419f ([0x9C90C0]) to params+0x08 and pi
	//  ([0x9C90AC]) to params+0x0C; when no saved callstack
	//  ref is set, installs the Handler_7B3E50 ->
	//  Handler_7B3EC0 transition pair (@0x48CE10, field_4=0)
	//  with dummy GlobalScriptsArray[305] ([0xA3BC68]).
	//  Ends with DecreaseStateMessageCount.
	static void State_7B3F60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0);
			*(float*)&params[0x4 / sizeof(uint32_t)] = 0.0f;
			node->_86B4B0(1);
			*(float*)&params[0x8 / sizeof(uint32_t)] = 25.132741928100586f;
			node->_86B4B0(2);
			*(float*)&params[0xc / sizeof(uint32_t)] = 3.1415927410125732f;

			if (!thread->HasCallStackRef())
			{
				thread->StoreMethodInformation(&Handler_7B3E50, 0, &Handler_7B3EC0,
				                               node, (Scriptbaked*)GlobalScriptsArray[305]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: shared clamp body of the method 0x1FD states
	//  (@0x7B4390 and @0x7B43F0, objdump): clamps
	//  params+0x04 + args[0] (float) to [0, params+0x08],
	//  journals 0 and stores the result to params+0x04.
	static void ClampAddState(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			float& value = *(float*)&params[0x4 / sizeof(uint32_t)];
			const float hi = *(const float*)&params[0x8 / sizeof(uint32_t)];
			float clamped = value + (args ? *(const float*)args : 0.0f);
			clamped = ClampRange(clamped, 0.0f, hi);
			node->_86B4B0(0);
			value = clamped;
		}
	}

	//  Purpose: paired state for the second method 0x1FD
	//  registration (@0x7B4390, objdump): the shared
	//  ClampAddState body, ending with the
	//  DecreaseStateMessageCount tail.
	static void State_7B4390(ScriptThread* thread, void* args)
	{
		ClampAddState(thread, args);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for the first method 0x1FD
	//  registration (@0x7B43F0, objdump): the shared
	//  ClampAddState body, then installs the Handler_7B3EC0
	//  -> Handler_7B3FE0 transition pair (@0x48CDF0,
	//  field_4=-1) with dummy GlobalScriptsArray[305].
	//  Ends with DecreaseStateMessageCount.
	static void State_7B43F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		ClampAddState(thread, args);
		if (node && thread)
		{
			thread->StoreMethodInformation(&Handler_7B3EC0, -1, &Handler_7B3FE0,
			                               node, (Scriptbaked*)GlobalScriptsArray[305]);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("target_dummy_body_part", "Node", false, true);

		//  Members in Create order (objdump @0x7B44AD):
		//  0x7ED-0x7EF null, 0x7F0 "0.000000".
		inst->AddMember(0x7ed, nullptr, 0);
		inst->AddMember(0x7ee, nullptr, 0);
		inst->AddMember(0x7ef, nullptr, 0);
		inst->AddMember(0x7f0, (char*)"0.000000", 0);

		//  *(inst+0x60) = @0x7B3E50 (objdump @0x7B44B8).
		inst->SetField60(&Handler_7B3E50);

		//  Method registrations in Create (objdump):
		//  0x13A (thread @7B3E50, state @7B3F60), 0x1FD
		//  (@7B3EC0/@7B43F0), 0x1FD (@7B3FE0/@7B4390).
		inst->AddMethod(0x13a, &Handler_7B3E50, &State_7B3F60);
		inst->AddMethod(0x1fd, &Handler_7B3EC0, &State_7B43F0);
		inst->AddMethod(0x1fd, &Handler_7B3FE0, &State_7B4390);

		//  Local registrations in Create (objdump):
		//  (@7B3E50, null), (@7B3EC0, null),
		//  (@7B3FE0, tNUMBER [0xA3CEC0]),
		//  (@7B3FE0, tEntity [0xA3CEE0]).
		inst->AddLocal(&Handler_7B3E50, nullptr);
		inst->AddLocal(&Handler_7B3EC0, nullptr);
		inst->AddLocal(&Handler_7B3FE0, tNUMBER);
		inst->AddLocal(&Handler_7B3FE0, tEntity);

		inst->CalculateSize();

		return inst;
	};
};

target_dummy_body_part::Create();
