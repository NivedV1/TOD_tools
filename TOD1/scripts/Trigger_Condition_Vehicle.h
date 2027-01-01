// Trigger_Condition_Vehicle script class. Native ctor @0x7FAEE0: Scriptbaked
// ctor 0x48A530 ("Trigger_Condition_Vehicle", "Node", 0, 1),
// field_60 = 0x7FA680, 16 AddMember calls (native order),
// 12 AddMethod calls (push order state, thread, id) and
// 8 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7FA680, state 0x7FA700
//   method 0x13c: thread 0x7FA680, state 0x7FA790
//   method 0x13e: thread 0x7FA680, state 0x7FAEA0
//   method 0x13e: thread 0x7FA140, state 0x7FACE0
//   method 0x144: thread 0x7FA680, state 0x7FA890
//   method 0x161: thread 0x7FA680, state 0x7FAE70
//   method 0x1d7: thread 0x7FA680, state 0x7FADD0
//   method 0x1e7: thread 0x7FA680, state 0x7FA9C0
//   method 0x215: thread 0x7FA680, state 0x7FA9D0
//   method 0x218: thread 0x7FA140, state 0x7FA650
//   method 0x21f: thread 0x7FAD20, state 0x7FAD90
//   method 0x220: thread 0x7FAD20, state 0x7FADB0
class Trigger_Condition_Vehicle : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x7FA680
	//  (field_60; thread handler for methods
	//  0x13A/0x13C/0x13E/0x144/0x161/0x1D7/0x1E7/0x215;
	//  AddLocal (tINTEGER)/(tTRUTH)/(tINTEGER) proc,
	//  objdump): states 1/2 pop-wait via @0x48E8F0(2) when a
	//  saved callstack ref exists (result 1 returns, -1
	//  decrements the stack size word by 3 and pops, other
	//  results and no-ref fall into the park epilogue;
	//  default state takes the decrement-by-3 pop path);
	//  state 0 adjusts the stack by 3 (@0x48E6A0) into the
	//  park epilogue (state=1, sleep flags, scene-time
	//  read, sleep-until -1).
	static void Handler_7FA680(ScriptThread* thread)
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
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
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

	//  Purpose: vehicle thread handler @0x7FA140 (thread
	//  handler for methods 0x13E/0x218; transition target
	//  of states 0x7FA9D0/0x7FAA40): 6-state machine on the
	//  current stack element's m_Current (jump table
	//  @0x7FA280). State 0 journals 0xF, sets params+0x40
	//  = 1, runs the @0x631E90 pair helper under
	//  CommonTriggerScriptNode with pair {node, 0} (native
	//  pair[0] is the node; the second word is scratch).
	//  State 1 gates pop(1) (PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists). The
	//  shared block then, when params+0x18 == 3, triggers
	//  global script 0x200 (@0x86A340) on the
	//  CacheScriptNode params+0x264 node's params+0x2C
	//  object with {params+0x20} and gates pop(2) (state
	//  2 enters there). Next it triggers global script
	//  0x219 on the node+0x40 object with {params+0x34,
	//  params+0x3C} and gates pop(3) (state 3 enters
	//  there). The shared sleep tail sets state 4 and
	//  SetSleepTime(-1.0f, false) (@0x48F2E0). States 4/5
	//  enter at the pop(5) gate. Every -1 result, states
	//  4/5 non-1 results and the default state pop the
	//  callstack with no stack-size decrement (@0x48E470);
	//  every result 1 returns cleanly.
	static void Handler_7FA140(ScriptThread* thread)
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
			node->_86B4B0(0xF);
			params[0x40 / sizeof(uint32_t)] = 1;
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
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
		if (params[0x18 / sizeof(uint32_t)] == 3)
		{
			Node* const cache264 = ParamNode(CacheScriptNode, 0x264);
			Node* const target200 = cache264
				? (Node*)(uintptr_t)ParamWord(cache264, 0x2C)
				: nullptr;
			int buf200[1] = { (int)params[0x20 / sizeof(uint32_t)] };
			Trig86A340(target200, 0x200, buf200);
		}
	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		{
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			int buf219[2] = { (int)params[0x34 / sizeof(uint32_t)],
			                  (int)params[0x3C / sizeof(uint32_t)] };
			Trig86A340(node40, 0x219, buf219);
		}
	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		goto SLEEP4;

	GATE5:
		{
			const int r = gate(5);
			if (r == 1) return;
		}
		thread->PopFromCallstack();
		return;

	SLEEP4:
		thread->GetCurrentStackElement()->m_Current = 4;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: vehicle thread handler @0x7FAD20 (thread
	//  handler for methods 0x21F/0x220; AddLocal
	//  (tINTEGER)x2 proc, objdump): states 1/2 pop-wait
	//  via @0x48E8F0(2) when a saved callstack ref exists
	//  (result 1 returns; -1, other results, no-ref and
	//  the default state decrement the stack size word by
	//  2 and pop the callstack); state 0 adjusts the stack
	//  by 2 (@0x48E6A0), sets state 1 and
	//  SetSleepTime(-1.0f, false) (@0x48F2E0).
	static void Handler_7FAD20(ScriptThread* thread)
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
			if (thread->HasCallStackRef() &&
			    thread->PopFromStackAndSetCurrent(2) == 1)
				return;
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;

		default:
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: vehicle sweep local proc @0x7FAA40
	//  (AddLocal (nullptr) proc; transition target of
	//  states 0x7FACE0/0x7FAE70/0x7FAEA0/0x7FADD0):
	//  6-state machine on the current stack element's
	//  m_Current (jump table @0x7FACBC) over thread local
	//  slot0. State 0 adjusts by 1 (@0x48E6A0), sets
	//  state 1 and frame-waits to TotalFrames+1
	//  (@0xA3DCE4) or NewFrameNumber+1 (@0xA3DCE0) by the
	//  scene-time-synced flag (SetFrameWait). States 1/2
	//  enter at the pop(2) gate into the mode check:
	//  params+0x18 == 3 and params+0x20 nonzero required
	//  (else pop-exit), HasPropertyId (Cache
	//  params+0xCC) on the params+0x20 object (zero
	//  pop-exits), poll property 0 == 9 required (else
	//  the shared body); on 9 it reads property 0x853
	//  (@0x86A6A0), writes it back (@0x86BB80), list65
	//  op9-pushes {this node, 0x853 result} and
	//  pop-exits. States 4/5 enter at the pop(5) gate;
	//  state 3 enters at the pop(3) gate. Shared body:
	//  slot0 = property 0x372 on the params+0x20 object
	//  (zero sleeps); HasPropertyId (Cache params+0xC4)
	//  on the slot0 object (zero sleeps); float
	//  properties 0x619 - 0x618 > 0 sleeps; otherwise
	//  journals 0xC, copies params+0x20 into params+0x34,
	//  journals 0xE, sets params+0x3C = 3, stores method
	//  information pairing Handler_7FAA40 ->
	//  Handler_7FA140 on this node with
	//  GlobalScriptsArray[250] (@0xA3BB8C) via @0x48CDF0
	//  (field_4 = -1), then the state-3 gate. Sleep sets
	//  state 4 and SetSleepTime(0.5f, false) (@0x48F2E0).
	//  Gates call PopFromStackAndSetCurrent(k)
	//  (@0x48E8F0) when a saved callstack ref exists (-1
	//  decrements the stack size once and pops, 1
	//  returns). Null guards are port-side.
	static void Handler_7FAA40(ScriptThread* thread)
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
		case 2: goto GATE2;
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
		if (params[0x18 / sizeof(uint32_t)] != 3 ||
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
			if (obj20)
				obj20->GetScriptEntityPropertyValue(0x853, (uint8_t*)&out853);
			if (obj20)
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
			thread->StackSlotAt(slotOffset) = (int)out372;
			if (out372 == 0)
				goto SLEEP4;
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xC4)};
			Node* const obj372 = (Node*)(uintptr_t)out372;
			if (obj372)
				((Entity*)obj372)->HasPropertyId(hasBuf);
			if (hasBuf[0] == 0)
				goto SLEEP4;
			float out619 = 0.0f, out618 = 0.0f;
			if (obj372)
				obj372->GetScriptEntityPropertyValue(0x619, (uint8_t*)&out619);
			if (obj372)
				obj372->GetScriptEntityPropertyValue(0x618, (uint8_t*)&out618);
			if (out619 - out618 > 0.0f)
				goto SLEEP4;
			node->_86B4B0(0xC);
			params[0x34 / sizeof(uint32_t)] = params[0x20 / sizeof(uint32_t)];
			node->_86B4B0(0xE);
			params[0x3C / sizeof(uint32_t)] = 3;
			thread->StoreMethodInformation(&Handler_7FAA40, -1, &Handler_7FA140,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[250]);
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

	//  Purpose: vehicle self-store local proc @0x7FA2A0
	//  (AddLocal (nullptr) proc; transition target of
	//  State_7FA650): 2-state machine. State 0 stores
	//  method information pairing this handler -> null
	//  on the stack node with a null baked dummy
	//  (field_4 = -1, @0x48CDF0) and falls into the
	//  state-1 gate; state 1 gates pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1, any other result, no-ref
	//  and the default state pop the callstack, 1 returns
	//  cleanly).
	static void Handler_7FA2A0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->StoreMethodInformation(&Handler_7FA2A0, -1, nullptr,
			                               node, nullptr);
			break;

		case 1:
			break;

		default:
			thread->PopFromCallstack();
			return;
		}
		if (thread->HasCallStackRef() &&
		    thread->PopFromStackAndSetCurrent(1) == 1)
			return;
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13A (@0x7FA700,
	//  objdump; native shape of Trigger_Condition_UserType
	//  State_7F9960): runs Helper_7FA4D0 into a temp; a
	//  nonzero result goes straight to the tail decrease.
	//  Otherwise zeroes thread local slot 0 when the
	//  CacheScriptNode params+0x254 node's params+0x90
	//  word is nonzero, or when this node is not disabled
	//  (@0x88C8D0); tail decrease (@0x48CD50).
	static void State_7FA700(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7FA4D0(thread, &tmp);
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

	//  Purpose: paired state for method 0x13C (@0x7FA790,
	//  objdump): clears params+0x20, +0x28, +0x2C and
	//  +0x34 in turn through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (journals 7, 9, 0xA, 0xC, writing
	//  pair[0] back each time); each step after the first
	//  is skipped when a saved callstack ref exists on the
	//  thread; tail decrease (@0x48CD50).
	static void State_7FA790(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		auto clearStep = [&](int byteOffset)
		{
			uint32_t pair[2] = {0, params[byteOffset / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			params[byteOffset / sizeof(uint32_t)] = pair[0];
		};

		clearStep(0x20);
		node->_86B4B0(7);
		if (!thread->HasCallStackRef())
		{
			clearStep(0x28);
			node->_86B4B0(9);
			if (!thread->HasCallStackRef())
			{
				clearStep(0x2C);
				node->_86B4B0(0xA);
				if (!thread->HasCallStackRef())
				{
					clearStep(0x34);
					node->_86B4B0(0xC);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x7FAEA0,
	//  objdump): journals 0xF, zeroes params+0x40,
	//  stores method information pairing Handler_7FA680
	//  -> Handler_7FAA40 on this node with
	//  GlobalScriptsArray[250] (@0xA3BB8C) via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7FAEA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0xF);
			node->m_Parameters[0x40 / sizeof(uint32_t)] = 0;
		}
		thread->StoreMethodInformation(&Handler_7FA680, 0, &Handler_7FAA40,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[250]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x7FACE0,
	//  objdump): journals 0xF, zeroes params+0x40,
	//  stores method information pairing Handler_7FA140
	//  -> Handler_7FAA40 on this node with
	//  GlobalScriptsArray[250] (@0xA3BB8C) via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_7FACE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0xF);
			node->m_Parameters[0x40 / sizeof(uint32_t)] = 0;
		}
		thread->StoreMethodInformation(&Handler_7FA140, -1, &Handler_7FAA40,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[250]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x7FA890,
	//  objdump; Trigger_Condition_Counter State_7F76B0
	//  shape): when params+0x18 == 3 and params+0x20 is
	//  nonzero, HasPropertyId (Cache params+0xCC) on the
	//  params+0x20 object (zero goes to the tail
	//  decrease); poll property 0 == 9 (mismatch goes
	//  there too); property 0x853 read + _86BB80 write
	//  on it, list65 op7 index-of {0, this node, 0x853
	//  result} stored into thread local slot 2; a result
	//  > -1 re-reads 0x853 (read + _86BB80) and list65
	//  op4-pushes {slot2 result, second 0x853 result};
	//  tail decrease (@0x48CD50). Null guards are
	//  port-side.
	static void State_7FA890(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (params[0x18 / sizeof(uint32_t)] == 3 &&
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
						if (obj20)
							obj20->GetScriptEntityPropertyValue(0x853, (uint8_t*)&out853);
						if (obj20)
							obj20->_86BB80(0x853, &out853);
						int buf7[3] = {0, (int)(uintptr_t)node, (int)out853};
						if (list65)
							list65->PerformOperation(7, buf7);
						thread->CurrentLocalSlot(2) = buf7[0];
						if (buf7[0] > -1)
						{
							uint32_t out853b = 0;
							if (obj20)
								obj20->GetScriptEntityPropertyValue(0x853, (uint8_t*)&out853b);
							if (obj20)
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

	//  Purpose: paired state for method 0x161 (@0x7FAE70,
	//  objdump): stores method information pairing
	//  Handler_7FA680 -> Handler_7FAA40 on this node
	//  with GlobalScriptsArray[250] (@0xA3BB8C) via
	//  @0x48CE10 (field_4 = 0); tail decrease
	//  (@0x48CD50).
	static void State_7FAE70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_7FA680, 0, &Handler_7FAA40,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[250]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7FADD0,
	//  objdump): when params+0x20 is zero, seeds thread
	//  local slot 1 with params+0x40, runs
	//  Helper_7FA4D0 (under this node), journals 0xF and
	//  writes slot 1 back into params+0x40; a nonzero
	//  helper result with a still-zero slot 1 stores
	//  method information pairing Handler_7FA680 ->
	//  Handler_7FAA40 on this node with
	//  GlobalScriptsArray[250] (@0xA3BB8C) via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50) on every
	//  path.
	static void State_7FADD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		if (params[0x20 / sizeof(uint32_t)] == 0)
		{
			thread->CurrentLocalSlot(1) = (int)params[0x40 / sizeof(uint32_t)];
			int tmp = 0;
			Helper_7FA4D0(thread, &tmp);
			node->_86B4B0(0xF);
			params[0x40 / sizeof(uint32_t)] =
				(uint32_t)thread->CurrentLocalSlot(1);
			if (tmp != 0 && thread->CurrentLocalSlot(1) == 0)
			{
				thread->StoreMethodInformation(&Handler_7FA680, 0, &Handler_7FAA40,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[250]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7FA9C0,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	//  Verified faithful: native @0x7fa9c0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7FA9C0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x215 (@0x7FA9D0,
	//  objdump): journals 0xC, stores args word 0 into
	//  params+0x34, journals 0xD, stores args word 1
	//  into params+0x38, runs Helper_7FA300 into a temp;
	//  a nonzero result stores method information
	//  pairing Handler_7FA680 -> Handler_7FA140 on this
	//  node with GlobalScriptsArray[250] (@0xA3BB8C) via
	//  @0x48CE10 (field_4 = 0); tail decrease
	//  (@0x48CD50).
	static void State_7FA9D0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0xC);
			if (args)
				params[0x34 / sizeof(uint32_t)] = ((const uint32_t*)args)[0];
			node->_86B4B0(0xD);
			if (args)
				params[0x38 / sizeof(uint32_t)] = ((const uint32_t*)args)[1];
		}
		int tmp = 0;
		Helper_7FA300(thread, &tmp);
		if (tmp != 0)
		{
			thread->StoreMethodInformation(&Handler_7FA680, 0, &Handler_7FA140,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[250]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x218 (@0x7FA650,
	//  objdump): stores method information pairing
	//  Handler_7FA140 -> Handler_7FA2A0 on this node
	//  with GlobalScriptsArray[250] (@0xA3BB8C) via
	//  @0x48CDF0 (field_4 = -1); tail decrease
	//  (@0x48CD50).
	static void State_7FA650(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_7FA140, -1, &Handler_7FA2A0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[250]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x21F (@0x7FAD90,
	//  objdump): stores 0 into thread local slot 0
	//  directly ([[thread+8]+4][CurrentLocalOffset] = 0
	//  via [0xA3B760]); tail decrease (@0x48CD50).
	static void State_7FAD90(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		thread->CurrentLocalSlot(0) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x220 (@0x7FADB0,
	//  objdump): stores 2 into thread local slot 1
	//  directly ([[thread+8]+4][CurrentLocalOffset+1] = 2
	//  via [0xA3B760]); tail decrease (@0x48CD50).
	static void State_7FADB0(ScriptThread* thread, void*)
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

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (camera_basic_ai PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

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

	//  Purpose: pair-activate helper @0x631E90 (cdecl
	//  (thread, pair); pair[0] = node; called by Handler_7FA140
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

	//  Purpose: vehicle mode helper @0x7FA300 (cdecl
	//  (thread, &out); called by State_7FA9D0): params+0x18
	//  == 6 writes *out = 1. Otherwise switches on
	//  params+0x0C (other values write *out = 0): mode 0
	//  compares params+0x34 against CommonScriptNode
	//  params+0x84; mode 1 gates HasPropertyId (Cache
	//  params+0xCC) on the params+0x34 object, then re-polls
	//  property 1 (signed): >= 0 and <= 6, or in [8, 0x16],
	//  reaches the shared tail; mode 2 gates the same
	//  HasPropertyId and property 0 == 0; mode 4 compares
	//  params+0x34 with params+0x20. Shared tail: a zero
	//  params+0x24 writes *out = 1, else *out =
	//  (params+0x38 == params+0x24).
	static void Helper_7FA300(ScriptThread* thread, int* out)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const obj34 = (Node*)(uintptr_t)params[0x34 / sizeof(uint32_t)];

		if (params[0x18 / sizeof(uint32_t)] == 6)
		{
			*out = 1;
			return;
		}

		auto hasCacheCC = [&]() -> bool
		{
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			if (obj34)
				((Entity*)obj34)->HasPropertyId(hasBuf);
			return hasBuf[0] != 0;
		};
		auto poll1 = [&]() -> int32_t
		{
			uint32_t p = 0;
			PollWord_869E80(obj34, 1, p);
			return (int32_t)p;
		};

		switch (params[0x0C / sizeof(uint32_t)])
		{
		case 0:
			if (params[0x34 / sizeof(uint32_t)] !=
			    ParamWord(CommonScriptNode, 0x84))
			{
				*out = 0;
				return;
			}
			break;

		case 1:
		{
			if (!hasCacheCC())
			{
				*out = 0;
				return;
			}
			int32_t p = poll1();
			if (p >= 0)
			{
				p = poll1();
				if (p <= 6)
					break;
			}
			p = poll1();
			if (p < 8)
			{
				*out = 0;
				return;
			}
			p = poll1();
			if (p > 0x16)
			{
				*out = 0;
				return;
			}
			break;
		}

		case 2:
		{
			if (!hasCacheCC())
			{
				*out = 0;
				return;
			}
			uint32_t poll0 = 0;
			PollWord_869E80(obj34, 0, poll0);
			if (poll0 != 0)
			{
				*out = 0;
				return;
			}
			break;
		}

		case 4:
			if (params[0x34 / sizeof(uint32_t)] !=
			    params[0x20 / sizeof(uint32_t)])
			{
				*out = 0;
				return;
			}
			break;

		default:
			*out = 0;
			return;
		}

		if (params[0x24 / sizeof(uint32_t)] == 0)
			*out = 1;
		else
			*out = params[0x38 / sizeof(uint32_t)] ==
			       params[0x24 / sizeof(uint32_t)] ? 1 : 0;
	}

	//  Purpose: vehicle resolve helper @0x7FA4D0 (cdecl
	//  (thread, &out); called by states 0x7FA700/0x7FADD0):
	//  journals 0xF, zeroes params+0x40, runs Helper_632060
	//  under CommonTriggerScriptNode with pair {0, node}
	//  (port structural helper always sets pair[0] = 1, so
	//  the native pair[0] == 0 early-out to *out = 0 is not
	//  taken here; see Helper_632060). Journals 3, then
	//  tSTRING op2 {0, "", params+0x10}: a nonzero result
	//  resolves the name in the scene (journal 3, FindNode,
	//  journal 7 into params+0x20); a saved callstack ref
	//  returns without writing *out, a zero find writes
	//  *out = 0. Otherwise journals 4 and repeats with
	//  params+0x14 (journal 4, FindNode, journal 8 into
	//  params+0x24); the tail writes *out = 1 unless a
	//  saved callstack ref intervenes.
	static void Helper_7FA4D0(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(0xF);
		params[0x40 / sizeof(uint32_t)] = 0;
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		Helper_632060(thread, pair);
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}

		node->_86B4B0(3);
		{
			int strBuf[3] = {0, (int)(uintptr_t)"", (int)params[0x10 / sizeof(uint32_t)]};
			if (tSTRING)
				tSTRING->PerformOperation(2, strBuf);
			if (strBuf[0] != 0)
			{
				Entity* const scene = node->GetScene();
				node->_86B4B0(3);
				int findArgs[2] = {0, (int)params[0x10 / sizeof(uint32_t)]};
				if (scene)
					((Node*)scene)->FindNode_Impl(findArgs);
				node->_86B4B0(7);
				params[0x20 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
				if (thread && thread->HasCallStackRef())
					return;
				if (findArgs[0] == 0)
				{
					*out = 0;
					return;
				}
			}
		}

		node->_86B4B0(4);
		{
			int strBuf[3] = {0, (int)(uintptr_t)"", (int)params[0x14 / sizeof(uint32_t)]};
			if (tSTRING)
				tSTRING->PerformOperation(2, strBuf);
			if (strBuf[0] != 0)
			{
				Entity* const scene = node->GetScene();
				node->_86B4B0(4);
				int findArgs[2] = {0, (int)params[0x14 / sizeof(uint32_t)]};
				if (scene)
					((Node*)scene)->FindNode_Impl(findArgs);
				node->_86B4B0(8);
				params[0x24 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
				if (thread && thread->HasCallStackRef())
					return;
			}
		}
		*out = 1;
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Condition_Vehicle", "Node", false, true);

		//  *(inst+0x60) = 0x7FA680 (native ctor).
		inst->SetField60(&Handler_7FA680);

		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0x836, nullptr, 0);
		inst->AddMember(0x84f, (char*)"", 0);
		inst->AddMember(0x850, (char*)"", 0);
		inst->AddMember(0x835, (char*)"11", 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x851, nullptr, 0);
		inst->AddMember(0x852, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5bd, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x824, nullptr, 0);
		inst->AddMember(0x834, nullptr, 0);
		inst->AddMember(0x833, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_7FA680, &State_7FA700);
		inst->AddMethod(0x13c, &Handler_7FA680, &State_7FA790);
		inst->AddMethod(0x13e, &Handler_7FA680, &State_7FAEA0);
		inst->AddMethod(0x13e, &Handler_7FA140, &State_7FACE0);
		inst->AddMethod(0x144, &Handler_7FA680, &State_7FA890);
		inst->AddMethod(0x161, &Handler_7FA680, &State_7FAE70);
		inst->AddMethod(0x1d7, &Handler_7FA680, &State_7FADD0);
		inst->AddMethod(0x1e7, &Handler_7FA680, &State_7FA9C0);
		inst->AddMethod(0x215, &Handler_7FA680, &State_7FA9D0);
		inst->AddMethod(0x218, &Handler_7FA140, &State_7FA650);
		inst->AddMethod(0x21f, &Handler_7FAD20, &State_7FAD90);
		inst->AddMethod(0x220, &Handler_7FAD20, &State_7FADB0);

		inst->AddLocal(&Handler_7FA680, tINTEGER);
		inst->AddLocal(&Handler_7FA680, tTRUTH);
		inst->AddLocal(&Handler_7FA680, tINTEGER);
		inst->AddLocal(&Handler_7FAA40, nullptr);
		inst->AddLocal(&Handler_7FA140, nullptr);
		inst->AddLocal(&Handler_7FAD20, tINTEGER);
		inst->AddLocal(&Handler_7FAD20, tINTEGER);
		inst->AddLocal(&Handler_7FA2A0, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Condition_Vehicle::Create();
