// Trigger_Condition_Counter script class. Native ctor @0x7F7CD0: Scriptbaked
// ctor 0x48A530 ("Trigger_Condition_Counter", "Node", 0, 1),
// field_60 = 0x7F74A0, 14 AddMember calls (native order),
// 11 AddMethod calls (push order state, thread, id) and
// 8 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7F74A0, state 0x7F7520
//   method 0x13c: thread 0x7F74A0, state 0x7F75B0
//   method 0x13e: thread 0x7F74A0, state 0x7F7C90
//   method 0x144: thread 0x7F74A0, state 0x7F76B0
//   method 0x161: thread 0x7F74A0, state 0x7F7C60
//   method 0x1d7: thread 0x7F74A0, state 0x7F7BC0
//   method 0x1e7: thread 0x7F74A0, state 0x7F77E0
//   method 0x216: thread 0x7F74A0, state 0x7F77F0
//   method 0x218: thread 0x7F6FB0, state 0x7F7470
//   method 0x21f: thread 0x7F7B10, state 0x7F7B80
//   method 0x220: thread 0x7F7B10, state 0x7F7BA0
class Trigger_Condition_Counter : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x7F74A0
	//  (field_60; AddLocal (tINTEGER) x2 and (tTRUTH) proc;
	//  thread handler for methods
	//  0x13A/0x13C/0x13E/0x144/0x161/0x1D7/0x1E7/0x216,
	//  objdump): states 1/2 pop-wait via @0x48E8F0(2) when a
	//  saved callstack ref exists (-1 and the default state
	//  subtract 3 from the stack size word and pop the
	//  callstack, 1 returns); state 0 adjusts the stack by 3
	//  (@0x48E6A0) into the park epilogue (state=1, sleep
	//  flags, scene-time read, sleep-until -1).
	static void Handler_7F74A0(ScriptThread* thread)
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
				if (result == 1)
					return;
				if (result != -1)
					break;
			}
			else
			{
				break;
			}
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;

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

	//  Purpose: counter thread handler @0x7F6FB0 (thread
	//  handler for method 0x218): 6-state machine on the
	//  current stack element's m_Current (jump table
	//  @0x7F70F0). State 0 journals 0xC, sets params+0x34 = 1
	//  and runs the @0x631E90 pair thunk under
	//  CommonTriggerScriptNode (Thunk_631E90 full port, pair
	//  {node, 0} in the port), then the state-1 gate. State 1
	//  gates pop(1) (PopFromStackAndSetCurrent @0x48E8F0 when
	//  a saved callstack ref exists; -1 pops the callstack, 1
	//  returns); params+0x14 == 3 with params+0x20 nonzero
	//  triggers global script 0x200 on the CacheScriptNode
	//  params+0x264 node's params+0x2C object with
	//  {params+0x20 word}; otherwise triggers 0x219 on the
	//  node+0x40 object with {params+0x2C word, params+0x30
	//  word}. State 2 gates pop(2) into the same trig tail.
	//  State 3 gates pop(3) into state 4 + SetSleepTime(-1.0f,
	//  false) (@0x48F2E0). States 4/5 gate pop(5) into the pop
	//  exit (PopFromCallstack).
	static void Handler_7F6FB0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (!params)
		{
			thread->PopFromCallstack();
			return;
		}

		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			node->_86B4B0(0xC);
			params[0x34 / sizeof(uint32_t)] = 1;
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			Thunk_631E90(thread, pair);
			goto GATE1;
		}

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4:
		case 5: goto GATE5;
		default:
			thread->PopFromCallstack();
			return;
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		if (params[0x14 / sizeof(uint32_t)] == 3 &&
		    params[0x20 / sizeof(uint32_t)] != 0)
		{
			int buf[1] = { (int)params[0x20 / sizeof(uint32_t)] };
			Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x2C),
			           0x200, buf);
		}
		goto TRIG219;

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}

	TRIG219:
		{
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			int buf[2] = { (int)params[0x2C / sizeof(uint32_t)],
			               (int)params[0x30 / sizeof(uint32_t)] };
			Trig86A340(node40, 0x219, buf);
		}
		goto GATE3;

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		thread->GetCurrentStackElement()->m_Current = 4;
		thread->SetSleepTime(-1.0f, false);
		return;

	GATE5:
		{
			const int r = gate(5);
			if (r == 1)
				return;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: float-sleep park-variant handler @0x7F7B10
	//  (thread handler for methods 0x21F/0x220, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (-1, a no-ref gate and the default
	//  state subtract 2 from the stack size word and pop the
	//  callstack, 1 returns); state 0 adjusts the stack by 2
	//  (@0x48E6A0), sets state=1 and sleeps
	//  SetSleepTime(-1.0f, false) (@0x48F2E0).
	static void Handler_7F7B10(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(2);
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			break;

		default:
			break;
		}

		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: counter sweep local proc @0x7F7870 (AddLocal
	//  proc; transition target of State_7F7BC0): 6-state
	//  machine on the current stack element's m_Current (jump
	//  table @0x7F7AEC) over thread local slots (slot0 outer
	//  index, slot1 temp word). State 0 adjusts by 1, sets
	//  state 1 and frame-waits (Scene counters by
	//  SceneTimeSynced). States 1/2 gate pop(2); the shared
	//  check requires params+0x14 == 3 with params+0x20
	//  nonzero, HasPropertyId(Cache params+0xCC) on it (zero
	//  pops), poll property 0 == 9 (mismatch goes to the
	//  shared body), property 0x853 read + _86BB80 write,
	//  list65 op9 push {this node, 0x853 result}, then pops
	//  (decrement stack size + PopFromCallstack). Shared body
	//  (states 4/5 via pop(5) gate, poll mismatch): property
	//  0x372 on the params+0x20 object into slot1; zero result
	//  sleeps state 4 + SetSleepTime(0.5f, false); otherwise
	//  HasPropertyId(Cache params+0xC4) on it (zero sleeps),
	//  properties 0x619/0x618 float diff > 0 sleeps; else
	//  journals 0xA (params+0x2C = params+0x20 object),
	//  journals 0xB (params+0x30 = 3), stores the
	//  Handler_7F6FB0 transition (@0x48CDF0,
	//  GlobalScriptsArray[220]) and gates pop(3) into the
	//  sleep. State 3 enters at the pop(3) gate. Gates call
	//  PopFromStackAndSetCurrent(k) (@0x48E8F0) when a saved
	//  callstack ref exists (-1 decrements the stack size and
	//  pops, 1 returns).
	static void Handler_7F7870(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (!params)
		{
			thread->PopFromCallstack();
			return;
		}
		const int slotOffset = thread->GetCurrentStackElement()->m_ParameterOffset;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto popExit = [&]()
		{
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetFrameWait(thread->IsSceneTimeSynced()
				? Scene::TotalFrames + 1
				: Scene::NewFrameNumber + 1);
			return;

		case 1:
		case 2:
			goto GATE2;

		case 3: goto GATE3;
		case 4:
		case 5: goto GATE5;
		default:
			popExit();
			return;
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x14 / sizeof(uint32_t)] != 3 ||
		    params[0x20 / sizeof(uint32_t)] == 0)
		{
			popExit();
			return;
		}
		{
			Node* const obj20 = (Node*)(uintptr_t)params[0x20 / sizeof(uint32_t)];
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			if (obj20)
				((Entity*)obj20)->HasPropertyId(hasBuf);
			if (hasBuf[0] == 0)
			{
				popExit();
				return;
			}
			uint32_t poll0 = 0;
			PollWord_869E80(obj20, 0, poll0);
			if (poll0 != 9)
				goto SHARED_BODY;
			uint32_t out853 = 0;
			obj20->GetScriptEntityPropertyValue(0x853, (uint8_t*)&out853);
			obj20->_86BB80(0x853, &out853);
			int buf9[2] = { (int)(uintptr_t)node, (int)out853 };
			if (list65)
				list65->PerformOperation(9, buf9);
			popExit();
			return;
		}

	SHARED_BODY:
		{
			Node* const obj20 = (Node*)(uintptr_t)params[0x20 / sizeof(uint32_t)];
			uint32_t out372 = 0;
			if (obj20)
				obj20->GetScriptEntityPropertyValue(0x372, (uint8_t*)&out372);
			thread->StackSlotAt(slotOffset + 1) = (int)out372;
			if (out372 == 0)
				goto SLEEP4;
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xC4)};
			Node* const obj372 = (Node*)(uintptr_t)out372;
			if (obj372)
				((Entity*)obj372)->HasPropertyId(hasBuf);
			if (hasBuf[0] == 0)
				goto SLEEP4;
			float out619 = 0.0f, out618 = 0.0f;
			Node* const slot1Obj = (Node*)(uintptr_t)thread->StackSlotAt(slotOffset + 1);
			if (slot1Obj)
				slot1Obj->GetScriptEntityPropertyValue(0x619, (uint8_t*)&out619);
			if (slot1Obj)
				slot1Obj->GetScriptEntityPropertyValue(0x618, (uint8_t*)&out618);
			if (out619 - out618 > 0.0f)
				goto SLEEP4;
			node->_86B4B0(0xA);
			params[0x2C / sizeof(uint32_t)] = params[0x20 / sizeof(uint32_t)];
			node->_86B4B0(0xB);
			params[0x30 / sizeof(uint32_t)] = 3;
			thread->StoreMethodInformation(&Handler_7F7870, -1, &Handler_7F6FB0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[220]);
			goto GATE3;
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SHARED_BODY;

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SLEEP4:
		thread->GetCurrentStackElement()->m_Current = 4;
		thread->SetSleepTime(0.5f, false);
	}

	//  Purpose: self-store local proc @0x7F7110 (AddLocal proc;
	//  transition target of State_7F7470): 2-state machine.
	//  State 0 stores method information pairing this handler
	//  -> null on the stack node with a null baked dummy
	//  (field_4 = -1, @0x48CDF0) and falls into the state-1
	//  gate; state 1 gates pop(1) (PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists; -1 and any
	//  other result pop the callstack, 1 returns cleanly).
	static void Handler_7F7110(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->StoreMethodInformation(&Handler_7F7110, -1, nullptr,
			                               node, nullptr);
			break;

		case 1:
			break;

		default:
			thread->PopFromCallstack();
			return;
		}
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(1);
			if (result == 1)
				return;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13A (@0x7F7520,
	//  objdump): runs Helper_7F7370 into a temp; a nonzero
	//  result goes straight to the tail decrease. Otherwise,
	//  when the CacheScriptNode params+0x254 node's
	//  params+0x90 word is nonzero (or the node is disabled,
	//  @0x88C8D0), zeroes thread local slot 0; tail decrease
	//  (@0x48CD50).
	static void State_7F7520(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7F7370(thread, &tmp);
		if (tmp == 0 && node)
		{
			bool zeroSlot = true;
			if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) == 0)
			{
				bool disabled = false;
				node->IsDisabled(&disabled);
				zeroSlot = !disabled;
			}
			if (zeroSlot)
				thread->CurrentLocalSlot(0) = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7F75B0,
	//  objdump): clears params slots through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode — +0x20 (journal 7), +0x24 (8), +0x28
	//  (9), +0x2C (0xA) — writing each pair[0] back, with a
	//  saved-callstack-ref bail to the tail decrease between
	//  slots; tail decrease (@0x48CD50).
	static void State_7F75B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		auto clearSlot = [&](int offset, uint32_t journal)
		{
			uint32_t pair[2] = {0, params[offset / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(journal);
			params[offset / sizeof(uint32_t)] = pair[0];
		};

		clearSlot(0x20, 7);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x24, 8);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x28, 9);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x2C, 0xA);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x7F7C90,
	//  objdump): journals 0xC on this node, zeroes
	//  params+0x34, stores method information pairing
	//  Handler_7F74A0 -> Handler_7F7870 on this node with
	//  GlobalScriptsArray[220] (@0xA3BB14) via the @0x48CE10
	//  wrapper (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7F7C90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0xC);
			node->m_Parameters[0x34 / sizeof(uint32_t)] = 0;
		}
		thread->StoreMethodInformation(&Handler_7F74A0, 0, &Handler_7F7870,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[220]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x7F76B0,
	//  objdump): when params+0x14 == 3 and params+0x20 is
	//  nonzero, HasPropertyId(Cache params+0xCC) on the
	//  params+0x20 object (zero goes to the tail decrease);
	//  poll property 0 == 9 (mismatch goes there too);
	//  property 0x853 read + _86BB80 write on it, list65 op7
	//  index-of {0, this node, 0x853 result} stored into
	//  thread local slot 2; a result > -1 re-reads 0x853
	//  (read + _86BB80) and list65 op4-pushes {slot2 result,
	//  second 0x853 result}; tail decrease (@0x48CD50).
	//  Null guards are port-side.
	static void State_7F76B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (params[0x14 / sizeof(uint32_t)] == 3 &&
			    params[0x20 / sizeof(uint32_t)] != 0)
			{
				Node* const obj20 = (Node*)(uintptr_t)params[0x20 / sizeof(uint32_t)];
				int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
				if (obj20)
					((Entity*)obj20)->HasPropertyId(hasBuf);
				if (hasBuf[0] != 0)
				{
					uint32_t poll0 = 0;
					PollWord_869E80(obj20, 0, poll0);
					if (poll0 == 9)
					{
						uint32_t out853 = 0;
						obj20->GetScriptEntityPropertyValue(0x853, (uint8_t*)&out853);
						obj20->_86BB80(0x853, &out853);
						int buf7[3] = {0, (int)(uintptr_t)node, (int)out853};
						if (list65)
							list65->PerformOperation(7, buf7);
						thread->CurrentLocalSlot(2) = buf7[0];
						if (buf7[0] > -1)
						{
							uint32_t out853b = 0;
							obj20->GetScriptEntityPropertyValue(0x853, (uint8_t*)&out853b);
							obj20->_86BB80(0x853, &out853b);
							int buf4[2] = { thread->CurrentLocalSlot(2), (int)out853b };
							if (list65)
								list65->PerformOperation(4, buf4);
						}
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x7F7C60,
	//  objdump): stores method information pairing
	//  Handler_7F74A0 -> Handler_7F7870 on this node with
	//  GlobalScriptsArray[220] (@0xA3BB14) via the @0x48CE10
	//  wrapper (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7F7C60(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7F74A0, 0, &Handler_7F7870,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[220]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7F7BC0,
	//  objdump): when params+0x20 is zero, stores
	//  params+0x34 into thread local slot 1, runs
	//  Helper_7F7370 into a temp; a zero temp journals 0xC
	//  and stores slot 1 back into params+0x34 (tail
	//  decrease); a nonzero temp journals 0xC, stores slot 1
	//  into params+0x34 and, when slot 1 is zero, stores
	//  method information pairing Handler_7F74A0 ->
	//  Handler_7F7870 on this node with
	//  GlobalScriptsArray[220] (@0x48CE10, field_4 = 0);
	//  tail decrease (@0x48CD50) on every path.
	static void State_7F7BC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters ||
		    node->m_Parameters[0x20 / sizeof(uint32_t)] != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		thread->CurrentLocalSlot(1) = (int)params[0x34 / sizeof(uint32_t)];
		int tmp = 0;
		Helper_7F7370(thread, &tmp);
		node->_86B4B0(0xC);
		params[0x34 / sizeof(uint32_t)] = (uint32_t)thread->CurrentLocalSlot(1);
		if (tmp != 0 && thread->CurrentLocalSlot(1) == 0)
		{
			thread->StoreMethodInformation(&Handler_7F74A0, 0, &Handler_7F7870,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[220]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7F77E0,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	//  Verified faithful: native @0x7f77e0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7F77E0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x216 (@0x7F77F0,
	//  objdump): journals 0xA, stores ArgWord(args) into
	//  params+0x2C, runs Helper_7F7170 into a temp; nonzero
	//  result journals 0xD, increments params+0x38 (stored
	//  unconditionally) and, when the new value reaches
	//  params+0x18 word, stores method information pairing
	//  Handler_7F74A0 -> Handler_7F6FB0 on this node with
	//  GlobalScriptsArray[220] (@0x48CE10, field_4 = 0);
	//  tail decrease (@0x48CD50).
	static void State_7F77F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0xA);
			params[0x2C / sizeof(uint32_t)] = ArgWord(args);
			int tmp = 0;
			Helper_7F7170(thread, &tmp);
			if (tmp != 0)
			{
				node->_86B4B0(0xD);
				const uint32_t incremented = params[0x38 / sizeof(uint32_t)] + 1;
				params[0x38 / sizeof(uint32_t)] = incremented;
				if ((int32_t)incremented >= (int32_t)params[0x18 / sizeof(uint32_t)])
				{
					thread->StoreMethodInformation(&Handler_7F74A0, 0, &Handler_7F6FB0,
					                               node,
					                               (Scriptbaked*)GlobalScriptsArray[220]);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x218 (@0x7F7470,
	//  objdump): stores method information pairing
	//  Handler_7F6FB0 -> Handler_7F7110 on this node with
	//  GlobalScriptsArray[220] (@0xA3BB14) via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_7F7470(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7F6FB0, -1, &Handler_7F7110,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[220]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x21F (@0x7F7B80,
	//  objdump): stores 0 into thread local slot 0 directly
	//  ([[thread+8]+4][CurrentLocalOffset] = 0 via [0xA3B760]);
	//  tail decrease (@0x48CD50).
	static void State_7F7B80(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		thread->CurrentLocalSlot(0) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x220 (@0x7F7BA0,
	//  objdump): stores 2 into thread local slot 1 directly
	//  ([[thread+8]+4][CurrentLocalOffset+1] = 2, native
	//  movl $2, 4([contents + offset*4])); tail decrease
	//  (@0x48CD50).
	static void State_7F7BA0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		thread->CurrentLocalSlot(1) = 2;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: read one parameters word (byte offset) of a node;
	//  zero when the node or its parameters are missing (port
	//  guard; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset; nullptr when the slot holds no plausible node
	//  pointer (template slots can still hold serialized ids;
	//  Node::TriggerGlobalScript guard precedent).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		Node* result = (Node*)(uintptr_t)ParamWord(node, byteOffset);
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: first args word of a method call (zero for null
	//  args; native dereferences directly).
	static uint32_t ArgWord(void* args) { return args ? *(const uint32_t*)args : 0; }

	//  Purpose: poll one node property word (@0x86A6A0):
	//  node->GetScriptEntityPropertyValue(id, &out); out zeroed
	//  first (Trigger_Activate_Prop PollWord_86A6A0 precedent).
	static uint32_t PollWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (camera_basic_ai PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies (see Node.cpp).
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: indexed element of a params list chain (native
	//  idiom shared by the Root helpers): base = *(*(listWord+4)+4),
	//  element = *(base + (*(int32*)(listType+0x24) * index) * 4).
	//  Null chain links return nullptr (port guard; native
	//  dereferences directly).
	static Node* ElemAt(uint32_t listWord, int index, DataType* listType)
	{
		if (!listWord || !listType)
			return nullptr;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid)
			return nullptr;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base)
			return nullptr;
		const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
		return (Node*)(uintptr_t)(*(const uint32_t*)(uintptr_t)(
			base + (uint32_t)(scale * index) * 4));
	}

	//  Purpose: element-size word of a list type ([type+0x24],
	//  signed); zero when the type is missing (port guard).
	static int32_t ListElemSize(DataType* listType)
	{
		return listType ? *(const int32_t*)((const char*)listType + 0x24) : 0;
	}

	//  Purpose: native @0x488290 pool strdup (master_control_load_ctrl
	//  PoolStrdup_488290 precedent): give a string word its own
	//  owned copy (new char[len+1] + strcpy here, paired with
	//  ReleaseStringWord_4778D0 below).
	static uint32_t PoolStrdup_488290(const char* src)
	{
		if (!src)
			return 0;
		char* const copy = new char[std::strlen(src) + 1];
		std::strcpy(copy, src);
		return (uint32_t)(uintptr_t)copy;
	}

	//  Purpose: native @0x4778D0 ReleaseMemory (master_control_load_ctrl
	//  ReleaseStringWord_4778D0 precedent): free an owned string
	//  word before it is replaced; the slot is zeroed here
	//  (native leaves the slot unchanged, freeing only).
	static void ReleaseStringWord_4778D0(uint32_t& word)
	{
		if (word)
		{
			delete[] (char*)(uintptr_t)word;
			word = 0;
		}
	}

	//  Purpose: name-resolve pair helper @0x632060 (cdecl
	//  (thread, pair); pair[1] = node): reads the raw node+0x44
	//  word of pair[1], pools its name (@488290), runs tSTRING
	//  PerformOperation 8/7 on the name word and, when the index
	//  result exceeds 10, operations 10/1 (the latter against
	//  the "actionsound" literal); when the operation-10 word is
	//  nonzero it calls CallPropertySetter(0x5BA, {0, node+0x44
	//  word}) on pair[1]. Always writes pair[0] = 1 and frees the
	//  pooled name (@4778D0) on exit. Structural port:
	//  tSTRING PerformOperation is the DataType base no-op in the
	//  port, so the buffers stay zero-initialized and the 0x5BA
	//  setter is not reached here (documented deviation;
	//  Trigger_Activate_Camera Helper_632060 precedent).
	static void Helper_632060(ScriptThread*, uint32_t pair[2])
	{
		Node* pairNode = pair ? (Node*)(uintptr_t)pair[1] : nullptr;
		uint32_t nameWord = 0;
		if (pairNode)
		{
			const uint32_t node44 = *(const uint32_t*)((const char*)pairNode + 0x44);
			Node* node44Ptr = (Node*)(uintptr_t)node44;
			if (node44Ptr)
			{
				const char* name = node44Ptr->GetName();
				nameWord = name ? PoolStrdup_488290(name) : 0;

				DataType* const stringType = tSTRING;
				if (stringType)
				{
					int buf8[2] = {0, (int)nameWord};
					stringType->PerformOperation(8, buf8);
					int buf7[2] = {0, (int)nameWord};
					stringType->PerformOperation(7, buf7);
					if (buf7[0] > 10)
					{
						int buf10[3] = {0, 0xB, (int)nameWord};
						stringType->PerformOperation(10, buf10);
						int buf1[2] = {0, (int)(uintptr_t)"actionsound"};
						stringType->PerformOperation(1, buf1);
						uint32_t released = (uint32_t)buf1[0];
						ReleaseStringWord_4778D0(released);
						if (buf10[0] != 0)
						{
							uint32_t setterPair[2] = {0, node44};
							pairNode->CallPropertySetter(0x5BA, setterPair);
						}
					}
				}
			}
		}
		ReleaseStringWord_4778D0(nameWord);
		if (pair)
			pair[0] = 1;
	}

	//  Purpose: prop-activate pair helper @0x631E90 (cdecl
	//  (thread, pair); pair[0] = node; called by Handler_7F6FB0
	//  state 0 under CommonTriggerScriptNode). GOG has the real
	//  body in place at the VA. When the node's 0x5BA word is
	//  nonzero it sends script -5 with that word to the Cache
	//  params+0x254 node's params+0x3C node (gating on a callstack
	//  ref). Then, when the node has "APBonus" (@0x9C04E0) and its
	//  0x5BC word is positive, it fires TriggerGlobalScript 0x127
	//  with that word on the Cache params+0x268 node's params+0x20
	//  node. pair is not written. Null guards are port-side.
	//  (Trigger_Activate_Prop VmPair_631E90 precedent, re-verified
	//  @0x631E90.)
	static void Thunk_631E90(ScriptThread* thread, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* const node = (Node*)(uintptr_t)pair[0];
		if (!node)
			return;

		if (PollWord_86A6A0(node, 0x5BA) != 0)
		{
			Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C);
			uint32_t args[1] = {PollWord_86A6A0(node, 0x5BA)};
			SendScript869E60(target, -5, args);
			if (thread && thread->HasCallStackRef())
				return;
		}

		int hasArgs[2] = {0, (int)(uintptr_t)"APBonus"};
		node->HasProperty(hasArgs);
		if (hasArgs[0] == 0)
			return;

		if ((int)PollWord_86A6A0(node, 0x5BC) <= 0)
			return;

		Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
		uint32_t value = PollWord_86A6A0(node, 0x5BC);
		if (target)
			target->TriggerGlobalScript(0x127, &value);
	}

	//  Purpose: counter resolve helper @0x7F7370 (cdecl
	//  (thread, &out); called by states 0x7F7520/0x7F7BC0):
	//  journals 0xC, zeroes params+0x34, runs Helper_632060
	//  under CommonTriggerScriptNode (native pair[1] = this
	//  node; always pair[0] = 1 in the port's structural copy);
	//  a zero there writes *out = 0. Journals 3, tSTRING op2
	//  over {"", params+0x10}: zero result writes *out = 1.
	//  Otherwise GetScene (@0x88C570), journal 3, FindNode_Impl
	//  (@0x88EB60) on the scene with {0, params+0x10}, journal
	//  7, stores the found word into params+0x20; a saved
	//  callstack ref returns without writing *out; a zero
	//  found word writes *out = 0, nonzero writes *out = 1.
	static void Helper_7F7370(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(0xC);
		params[0x34 / sizeof(uint32_t)] = 0;
		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Helper_632060(thread, pair);
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}

		node->_86B4B0(3);
		int strBuf[3] = {0, (int)(uintptr_t)"", (int)params[0x10 / sizeof(uint32_t)]};
		if (tSTRING)
			tSTRING->PerformOperation(2, strBuf);
		if (strBuf[0] == 0)
		{
			*out = 1;
			return;
		}
		Entity* const scene = node->GetScene();
		node->_86B4B0(3);
		int findArgs[2] = {0, (int)params[0x10 / sizeof(uint32_t)]};
		if (scene)
			((Node*)scene)->FindNode_Impl(findArgs);
		node->_86B4B0(7);
		params[0x20 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread->HasCallStackRef())
			return;
		*out = findArgs[0] != 0 ? 1 : 0;
	}

	//  Purpose: counter mode resolver @0x7F7170 (cdecl
	//  (thread, &out); called by State_7F77F0): params+0x14
	//  == 6 writes *out = 1. Otherwise switches on
	//  params+0x0C (other values write *out = 0): mode 0
	//  HasPropertyId(Cache params+0xCC) gate on the
	//  params+0x2C object, poll property 1 == 7; mode 1 same
	//  gate, property-1 poll chain (first < 0: re-poll < 8
	//  writes 0, third > 9 writes 0, else 1; first >= 0:
	//  re-poll <= 6 writes 1, else re-poll < 8 writes 0,
	//  > 9 writes 0, else 1); mode 2 same gate, poll
	//  property 0 == 0; mode 3 writes (node+0x44 word ==
	//  params+0x2C), zero word writes 0; mode 4 writes
	//  (params+0x2C == params+0x20) with params+0x20 zero
	//  writing 1. Null guards are port-side.
	static void Helper_7F7170(ScriptThread* thread, int* out)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		uint32_t* const params = node->m_Parameters;
		if (params[0x14 / sizeof(uint32_t)] == 6)
		{
			*out = 1;
			return;
		}
		Node* const obj2C = (Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)];
		auto hasCC = [&]() -> bool
		{
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			if (obj2C)
				((Entity*)obj2C)->HasPropertyId(hasBuf);
			return hasBuf[0] != 0;
		};

		switch (params[0x0C / sizeof(uint32_t)])
		{
		case 0:
		{
			if (!hasCC()) { *out = 0; return; }
			uint32_t p = 0;
			PollWord_869E80(obj2C, 1, p);
			*out = (p == 7) ? 1 : 0;
			return;
		}

		case 1:
		{
			if (!hasCC()) { *out = 0; return; }
			uint32_t p = 0;
			PollWord_869E80(obj2C, 1, p);
			if ((int32_t)p < 0)
			{
				PollWord_869E80(obj2C, 1, p);
				if ((int32_t)p < 8) { *out = 0; return; }
				PollWord_869E80(obj2C, 1, p);
				*out = ((int32_t)p > 9) ? 0 : 1;
				return;
			}
			PollWord_869E80(obj2C, 1, p);
			if ((int32_t)p <= 6) { *out = 1; return; }
			PollWord_869E80(obj2C, 1, p);
			if ((int32_t)p < 8) { *out = 0; return; }
			PollWord_869E80(obj2C, 1, p);
			*out = ((int32_t)p > 9) ? 0 : 1;
			return;
		}

		case 2:
		{
			if (!hasCC()) { *out = 0; return; }
			uint32_t p = 0;
			PollWord_869E80(obj2C, 0, p);
			*out = (p == 0) ? 1 : 0;
			return;
		}

		case 3:
		{
			const uint32_t node44 = *(const uint32_t*)((const char*)node + 0x44);
			*out = (node44 != 0 && node44 == params[0x2C / sizeof(uint32_t)]) ? 1 : 0;
			return;
		}

		case 4:
			if (params[0x20 / sizeof(uint32_t)] == 0)
			{
				*out = 1;
				return;
			}
			*out = (params[0x2C / sizeof(uint32_t)] == params[0x20 / sizeof(uint32_t)]) ? 1 : 0;
			return;

		default:
			*out = 0;
			return;
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Condition_Counter", "Node", false, true);

		//  *(inst+0x60) = 0x7F74A0 (native ctor).
		inst->SetField60(&Handler_7F74A0);

		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0x836, nullptr, 0);
		inst->AddMember(0x84f, (char*)"", 0);
		inst->AddMember(0x835, (char*)"2", 0);
		inst->AddMember(0x85e, (char*)"1", 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x851, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x834, nullptr, 0);
		inst->AddMember(0x833, nullptr, 0);
		inst->AddMember(0x7cf, (char*)"0", 0);

		inst->AddMethod(0x13a, &Handler_7F74A0, &State_7F7520);
		inst->AddMethod(0x13c, &Handler_7F74A0, &State_7F75B0);
		inst->AddMethod(0x13e, &Handler_7F74A0, &State_7F7C90);
		inst->AddMethod(0x144, &Handler_7F74A0, &State_7F76B0);
		inst->AddMethod(0x161, &Handler_7F74A0, &State_7F7C60);
		inst->AddMethod(0x1d7, &Handler_7F74A0, &State_7F7BC0);
		inst->AddMethod(0x1e7, &Handler_7F74A0, &State_7F77E0);
		inst->AddMethod(0x216, &Handler_7F74A0, &State_7F77F0);
		inst->AddMethod(0x218, &Handler_7F6FB0, &State_7F7470);
		inst->AddMethod(0x21f, &Handler_7F7B10, &State_7F7B80);
		inst->AddMethod(0x220, &Handler_7F7B10, &State_7F7BA0);

		inst->AddLocal(&Handler_7F74A0, tINTEGER);
		inst->AddLocal(&Handler_7F74A0, tTRUTH);
		inst->AddLocal(&Handler_7F74A0, tINTEGER);
		inst->AddLocal(&Handler_7F7870, nullptr);
		inst->AddLocal(&Handler_7F6FB0, nullptr);
		inst->AddLocal(&Handler_7F7B10, tINTEGER);
		inst->AddLocal(&Handler_7F7B10, tINTEGER);
		inst->AddLocal(&Handler_7F7110, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Condition_Counter::Create();
