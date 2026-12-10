class Fake_Elevator_Root : public Scriptbaked
{
public:
	//  Purpose: pair-flag helper (@0x62E180): sets flags bits from
	//  pair[1] on pair[0]'s node: SetFlags((flags & 0xFFF) | pair[1])
	//  via the @500BE0 vtable thunk semantics; null target is a no-op.
	//  Called by State_681280 with pair {node, 2} under
	//  CommonScriptNode (left set as native).
	static void Helper_62E180(uint32_t pair[2])
	{
		Node* target = (Node*)(uintptr_t)pair[0];
		if (target)
			target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: string equality for the tSTRING PerformOperation(1)
	//  compare in State_681280 (repo StringType inherits the no-op
	//  DataType::PerformOperation, so the compare is modelled
	//  locally; DoorRoot precedent). Null never equals.
	static bool StringEqual(const char* a, const char* b)
	{
		if (!a || !b)
			return false;
		while (*a && *a == *b)
		{
			++a;
			++b;
		}
		return *a == *b;
	}

	//  Purpose: park thread handler for the Fake_Elevator_Root script
	//  (fake elevator root; states resolve its linked nodes). Handler
	//  @0x680EF0 (field_60; thread handler for methods 0x13A/0x13C;
	//  objdump): no AdjustStackSize on state 0, states 1/2 pop via
	//  @48E8F0(2), no decrement on pops, park epilogue.
	static void Handler_680EF0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13C (@0x680F60, objdump):
	//  pair {params+0x0C word} -> ClearNodePairIfTaggedForUnload
	//  (@629490) under CommonScriptNode (left set as native);
	//  _86B4B0(2); params+0x0C = pair[0]; DecreaseStateMessageCount
	//  (regular call).
	static void State_680F60(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t pair[2] = {node->m_Parameters[0x0C / sizeof(uint32_t)], 0};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(2);
		node->m_Parameters[0x0C / sizeof(uint32_t)] = pair[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x681280, objdump):
	//  elevator link init. Helper_62E180({node,2}) under Common
	//  (left set as native); gate on thread+0x3C; _86B4B0(1);
	//  name = node->GetName() (@48C3E0); tSTRING PerformOperation(1)
	//  compare name vs params+0x08 char* (modelled by StringEqual):
	//  unequal -> _86B4B0(2), params+0x0C = node, then directly to
	//  the StoreMethodInformation tail (no gate); equal ->
	//  _86B4B0(1), FindNode by params+0x08 name, _86B4B0(2),
	//  params+0x0C = found, gate on thread+0x3C. Tail (both paths,
	//  gated only on the equal path): StoreMethodInformation
	//  (@48CE10) pairing @680EF0 -> local @680FC0 on this node;
	//  DecreaseStateMessageCount (regular call).
	static void State_681280(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 2};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E180(pair);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(1);
		const char* name = node->GetName();
		const char* other = (const char*)(uintptr_t)parameters[0x08 / sizeof(uint32_t)];
		if (StringEqual(name, other))
		{
			node->_86B4B0(2);
			parameters[0x0C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)node;
		}
		else
		{
			node->_86B4B0(1);
			int args[2] = {0, (int)other};
			node->FindNode_Impl(args);
			node->_86B4B0(2);
			parameters[0x0C / sizeof(uint32_t)] = (uint32_t)args[0];
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		thread->StoreMethodInformation(&Handler_680EF0, 0, &Handler_680FC0,
		                               node,
		                               Scriptbaked::GetGlobalScriptByName("Fake_Elevator_Root"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: elevator transition local @0x680FC0 (tVECTOR local;
	//  target stored by State_681280): snapshots this node's world
	//  position into the destination vec3 at params+0x14, sleeps a
	//  random duration, then on later wakes compares the node's
	//  then-current world position (local slots 0..2) against that
	//  destination, records params+0x10 = 1 when the position moved
	//  (0 when it is unchanged), copies the new position into the
	//  destination vec3, and sleeps 1 second in state 5. Runs on
	//  the current stack element's node (ebp = m_NodePtr) whenever
	//  the VM dispatches this local. Jump table @0x681264 (objdump
	//  + exe dwords): 0 -> @680FF7, 1 -> @681035, 2/3 -> @681087,
	//  4 -> @681101, 5/6 -> @6810AD, >6 -> pop exit @68124C.
	//  Every gate first tests [thread+0x3C] (HasCallStackRef) and
	//  only then calls PopFromStackAndSetCurrent(n): -1 -> pop exit
	//  (StackSize -= 3, PopFromCallstack), 1 -> plain return,
	//  anything else falls through to the gated body. State 0
	//  AdjustStackSize(3), SetScriptPriority(2) (@4A0C40),
	//  GetWorldPos into a stack vec (stored to params+0x14..0x1C
	//  after _86B4B0(4)), then shares state 1's gate pop(1) into
	//  state=2 + SetSleepTime(Rand_number, false) -- native writes
	//  the Rand_number result into the reused stack arg slot that
	//  held the saved params pointer (@680FE3/@681071); modelled
	//  here with a plain local, only the sleep value is observable.
	//  States 2/3 gate pop(3) and states 5/6 gate pop(6) into the
	//  shared body @6810CF: GetWorldPos re-snapshotted into slots
	//  0..2 (slot pointer recomputed after the call), then gate
	//  pop(4); state 4 enters directly at that pop(4) gate @681101,
	//  skipping the snapshot. The compare @681123 is the
	//  ucomiss/lahf/test-0x44 idiom (ordered exact equality per
	//  component; NaN counts as unequal), modelled with ==.
	static void Handler_680FC0(ScriptThread* thread)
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
			thread->AdjustStackSize(3);
			node->SetScriptPriority(2);
			Vector4f wp;
			node->GetWorldPos(wp);
			node->_86B4B0(4);
			const float* wf = (const float*)&wp;
			paramF(0x14) = wf[0];
			paramF(0x18) = wf[1];
			paramF(0x1C) = wf[2];
			goto GATE1;
		}

		case 1:
			goto GATE1;

		case 2:
		case 3:
			goto GATE3;

		case 4:
			goto GATE4;

		case 5:
		case 6:
			goto GATE6;

		default:
			goto POP_EXIT;
		}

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
			thread->GetCurrentStackElement()->m_Current = 2;
			float randValue = 0.0f;
			tBuiltin->Rand_number(&randValue);
			thread->SetSleepTime(randValue, false);
		}
		return;

	GATE3:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto BODY_SNAPSHOT;

	GATE6:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(6);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	BODY_SNAPSHOT:
		{
			Vector4f wp;
			node->GetWorldPos(wp);
			const float* wf = (const float*)&wp;
			slotF(0) = wf[0];
			slotF(1) = wf[1];
			slotF(2) = wf[2];
		}

	GATE4:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

		//  Compare/finalize body @681123 (fallthrough from pop(4) gate).
		{
			const float dest0 = paramF(0x14), dest1 = paramF(0x18), dest2 = paramF(0x1C);
			const float slot0 = slotF(0), slot1 = slotF(1), slot2 = slotF(2);
			const bool equal = (dest0 == slot0 && dest1 == slot1 && dest2 == slot2);
			node->_86B4B0(3);
			parameters[0x10 / sizeof(uint32_t)] = equal ? 0 : 1;
			node->_86B4B0(4);
			paramF(0x14) = slotF(0);
			paramF(0x18) = slotF(1);
			paramF(0x1C) = slotF(2);
			thread->GetCurrentStackElement()->m_Current = 5;
			thread->SetSleepTime(1.0f, false);
		}
		return;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Fake_Elevator_Root", "Node", false, true);
		
		inst->AddMember(0x373, (char*)"21", 0);
		inst->AddMember(0x9c4, nullptr, 0);
		inst->AddMember(0x9c5, nullptr, 0);
		inst->AddMember(0x75c, (char*)"false", 0);
		inst->AddMember(0x9c6, nullptr, 0);
		//  *(inst+0x60) = FUN_00680EF0 (objdump @0x681380, observed).
		inst->SetField60(&Handler_680EF0);

		//  Method registrations in @0x681380 (observed): 0x13A (thread
		//  @680EF0, state @681280), 0x13C (thread @680EF0, state @680F60).
		inst->AddMethod(0x13a, &Handler_680EF0, &State_681280);
		inst->AddMethod(0x13c, &Handler_680EF0, &State_680F60);

		//  Local registrations in @0x681380 (observed): (@680EF0, null),
		//  (@680FC0, tVECTOR) (DAT_00A3CEB4).
		inst->AddLocal(&Handler_680EF0, nullptr);
		inst->AddLocal(&Handler_680FC0, tVECTOR);
		
		inst->CalculateSize();
		
		return inst;
	};
};

Fake_Elevator_Root::Create();