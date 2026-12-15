// Trigger_Condition script class. Native ctor @0x7F5F30: Scriptbaked
// ctor 0x48A530 ("Trigger_Condition", "Node", 0, 1),
// field_60 = 0x7F4770, 21 AddMember calls (native order),
// 15 AddMethod calls (push order state, thread, id) and
// 9 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7F4770, state 0x7F4800
//   method 0x13b: thread 0x7F4770, state 0x7F4890
//   method 0x13c: thread 0x7F4770, state 0x7F5C70
//   method 0x13e: thread 0x7F4770, state 0x7F5EF0
//   method 0x144: thread 0x7F4770, state 0x7F5460
//   method 0x161: thread 0x7F4770, state 0x7F5BD0
//   method 0x1d7: thread 0x7F4770, state 0x7F5DA0
//   method 0x1e7: thread 0x7F4770, state 0x7F47F0
//   method 0x216: thread 0x7F4770, state 0x7F55E0
//   method 0x218: thread 0x7F4A00, state 0x7F5380
//   method 0x21f: thread 0x7F53B0, state 0x7F5420
//   method 0x220: thread 0x7F53B0, state 0x7F5440
//   method 0x226: thread 0x7F4770, state 0x7F55B0
//   method 0x227: thread 0x7F4770, state 0x7F4910
//   method 0x227: thread 0x7F5640, state 0x7F4980
class Trigger_Condition : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x7F4770
	//  (field_60; AddLocal (tINTEGER) x2 and (tTRUTH) proc;
	//  thread handler for methods
	//  0x13A/0x13B/0x13C/0x13E/0x144/0x161/0x1D7/0x1E7/0x216/
	//  0x226/0x227, objdump): states 1/2 pop-wait via
	//  @0x48E8F0(2) when a saved callstack ref exists (-1 and
	//  the default state subtract 3 from the stack size word
	//  and pop the callstack, 1 returns); state 0 adjusts the
	//  stack by 3 (@0x48E6A0) into the park epilogue (state=1,
	//  sleep flags, scene-time read, sleep-until -1).
	static void Handler_7F4770(ScriptThread* thread)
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

	//  Purpose: condition thread handler @0x7F4A00 (thread
	//  handler for method 0x218; AddLocal (tINTEGER) proc):
	//  19-state machine on the current stack element's
	//  m_Current (jump table @0x7F532C) over thread local
	//  slot0. State 0 adjusts by 1; params+0x18 == 6 gates:
	//  params+0x1C == -1 or Cache25C params+0x3C == params+0x1C
	//  zeroes slot0 into the state-2/3 shared sweeps, otherwise
	//  stores the Handler_7F5640 self-transition (@0x48CDF0,
	//  GlobalScriptsArray[0]) into the pop(1) gate. Gates call
	//  PopFromStackAndSetCurrent(k) (@0x48E8F0) when a saved
	//  callstack ref exists (-1 decrements the stack size and
	//  pops, 1 returns). Shared sweep A (states 2/3 via their
	//  gates, slot0++ per pass): journal 0x10; slot0 past the
	//  params+0x48 list count wraps slot0 = 0 into sweep B;
	//  otherwise property 0x5B7 == 6 on the chain element sets
	//  0x5B3 = 1 (CallPropertySetter @0x86A6C0) and triggers
	//  0x1FB on it (journals 0x10 around), then back to the
	//  gate. Sweep B (states 3/6/7 bodies): node+0x40 property
	//  0x5B8 read + _86BB80 write pairs, count from its +8
	//  word; slot0 past count goes to state 4/8 + frame wait;
	//  property 0x5B7 == 6 on the params+0x28 chain element
	//  sets 0x5B3 = 1 and triggers 0x1FB. Gate fall-throughs
	//  (states 1/4/5/8/9 no-ref or other-result) reach the
	//  shared tail: journal 0xF, params+0x44 = 1; params+0x20
	//  zero skips to the poll-0x12 phase; nonzero triggers
	//  0x225 on the Cache264 params+0x34 object with {obj34,
	//  0, params+0x34 word, 0.0f} (native buffer slots alias;
	//  zero-initialized reconstruction) then the pop(10) gate.
	//  Poll-0x12 phase: poll 0x12 on the node+0x40 object
	//  (pre-seeded with the +0x40 word); nonzero skips to the
	//  mode-3 check; zero runs the @0x631E90 pair thunk under
	//  CommonTriggerScriptNode (documented no-op stub, pair
	//  {0, node}) and the pop(11) gate. Mode-3 check
	//  (params+0x18 == 3): triggers 0x200 on the Cache264
	//  params+0x2C object with {Cache264params2C, 0,
	//  params+0x34}, then pop(12) gate. Shared trig tail:
	//  triggers 0x219 on the node+0x40 object with {node+0x40
	//  word, params+0x50, 0, params+0x40 word}, pop(13) gate,
	//  polls 0x5BF (journal 0x12, store params+0x50) and 0x7FD
	//  (journal 0x13, store params+0x54) on it, sets state 14
	//  with a frame wait (Scene counters). States 14/15 gate
	//  pop(15) then zero slot0 into the state-16 sweep; state
	//  16 gates pop(16), increments slot0; the sweep journals
	//  0x10, past the params+0x48 count sets state 0x11 +
	//  SetSleepTime(-1.0f), otherwise triggers 0x1FB on the
	//  chain element. States 17/18 gate pop(18) into the pop
	//  exit (decrement stack size, PopFromCallstack). Null
	//  guards are port-side.
	static void Handler_7F4A00(ScriptThread* thread)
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

		auto slot0 = [&]() -> int&
		{
			return thread->StackSlotAt(slotOffset);
		};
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
		auto frameWait = [&]()
		{
			thread->SetFrameWait(thread->IsSceneTimeSynced()
				? Scene::TotalFrames + 1
				: Scene::NewFrameNumber + 1);
		};
		auto listCount = [&](uint32_t listObj) -> int32_t
		{
			if (!listObj)
				return 0;
			const int32_t elemSize = ListElemSize(list65);
			if (elemSize == 0)
				return 0;
			return (int32_t)*(const uint32_t*)(uintptr_t)(listObj + 8) / elemSize;
		};
		auto node40Prop5B8 = [&]() -> uint32_t
		{
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			uint32_t out = node40 ? *(const uint32_t*)((const char*)node + 0x40) : 0;
			if (node40)
				node40->GetScriptEntityPropertyValue(0x5B8, (uint8_t*)&out);
			if (node40)
				((Node*)(uintptr_t)out)->_86BB80(0x5B8, &out);
			return out;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(1);
			if (params[0x18 / sizeof(uint32_t)] != 6)
				goto BLOCK_5047;
			if (params[0x1C / sizeof(uint32_t)] == 0xFFFFFFFFu)
			{
				slot0() = 0;
				goto BODY_4D9B;
			}
			if (ParamWord(ParamNode(CacheScriptNode, 0x25C), 0x3C) ==
			    params[0x1C / sizeof(uint32_t)])
			{
				slot0() = 0;
				goto BODY_4AE3;
			}
			thread->StoreMethodInformation(&Handler_7F4A00, -1, &Handler_7F5640,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[0]);
			goto GATE1;
		}

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4:
		case 5: goto GATE5;
		case 6: goto GATE6;
		case 7: goto GATE7;
		case 8:
		case 9: goto GATE9;
		case 10: goto GATE10;
		case 11: goto GATE11;
		case 12: goto GATE12;
		case 13: goto GATE13;
		case 14:
		case 15: goto GATE15;
		case 16: goto GATE16;
		case 17:
		case 18: goto GATE18;
		default:
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto BLOCK_5047;

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto INC2;

	INC2:
		++slot0();
	BODY_4AE3:
		node->_86B4B0(0x10);
		if (slot0() > listCount(params[0x48 / sizeof(uint32_t)]) - 1)
		{
			slot0() = 0;
			goto BODY_4BE6;
		}
		node->_86B4B0(0x10);
		{
			Node* const obj = ElemAt(params[0x48 / sizeof(uint32_t)], slot0(), list65);
			uint32_t out5B7 = 0;
			if (obj)
				obj->GetScriptEntityPropertyValue(0x5B7, (uint8_t*)&out5B7);
			if (out5B7 != 6)
			{
				++slot0();
				goto BODY_4AE3;
			}
			node->_86B4B0(0x10);
			{
				int setterWord = 1;
				if (obj)
					obj->CallPropertySetter(0x5B3, &setterWord);
			}
			node->_86B4B0(0x10);
			Trig86A340(obj, 0x1FB, nullptr);
		}
		goto GATE2;

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		++slot0();
	BODY_4BE6:
		{
			const uint32_t out5B8 = node40Prop5B8();
			const int32_t count = out5B8
				? (int32_t)*(const uint32_t*)(uintptr_t)(out5B8 + 8) / ListElemSize(list65)
				: 0;
			if (slot0() > count - 1)
			{
				thread->GetCurrentStackElement()->m_Current = 4;
				frameWait();
				return;
			}
			node40Prop5B8();
			Node* const obj = ElemAt(params[0x28 / sizeof(uint32_t)], slot0(), list65);
			uint32_t out5B7 = 0;
			if (obj)
				obj->GetScriptEntityPropertyValue(0x5B7, (uint8_t*)&out5B7);
			if (out5B7 != 6)
			{
				++slot0();
				goto GATE3;
			}
			node40Prop5B8();
			{
				int setterWord = 1;
				if (obj)
					obj->CallPropertySetter(0x5B3, &setterWord);
			}
			node40Prop5B8();
			Trig86A340(obj, 0x1FB, nullptr);
		}
		goto GATE3;

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto BLOCK_5047;

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		++slot0();
	BODY_4D9B:
		node->_86B4B0(0x10);
		if (slot0() > listCount(params[0x48 / sizeof(uint32_t)]) - 1)
		{
			slot0() = 0;
			goto BODY_4E9E;
		}
		node->_86B4B0(0x10);
		{
			Node* const obj = ElemAt(params[0x48 / sizeof(uint32_t)], slot0(), list65);
			uint32_t out5B7 = 0;
			if (obj)
				obj->GetScriptEntityPropertyValue(0x5B7, (uint8_t*)&out5B7);
			if (out5B7 != 6)
			{
				++slot0();
				goto GATE6;
			}
			node->_86B4B0(0x10);
			{
				int setterWord = 1;
				if (obj)
					obj->CallPropertySetter(0x5B3, &setterWord);
			}
			node->_86B4B0(0x10);
			Trig86A340(obj, 0x1FB, nullptr);
		}
		goto GATE6;

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		++slot0();
	BODY_4E9E:
		{
			const uint32_t out5B8 = node40Prop5B8();
			const int32_t count = out5B8
				? (int32_t)*(const uint32_t*)(uintptr_t)(out5B8 + 8) / ListElemSize(list65)
				: 0;
			if (slot0() > count - 1)
			{
				thread->GetCurrentStackElement()->m_Current = 8;
				frameWait();
				return;
			}
			node40Prop5B8();
			Node* const obj = ElemAt(params[0x28 / sizeof(uint32_t)], slot0(), list65);
			uint32_t out5B7 = 0;
			if (obj)
				obj->GetScriptEntityPropertyValue(0x5B7, (uint8_t*)&out5B7);
			if (out5B7 != 6)
			{
				++slot0();
				goto GATE7;
			}
			node40Prop5B8();
			{
				int setterWord = 1;
				if (obj)
					obj->CallPropertySetter(0x5B3, &setterWord);
			}
			node40Prop5B8();
			Trig86A340(obj, 0x1FB, nullptr);
		}
		goto GATE7;

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	BLOCK_5047:
		node->_86B4B0(0xF);
		params[0x44 / sizeof(uint32_t)] = 1;
		if (params[0x20 / sizeof(uint32_t)] != 0)
		{
			Node* const obj34 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x34);
			int buf[4] = { (int)(uintptr_t)obj34, 0,
			               (int)params[0x34 / sizeof(uint32_t)], 0 };
			Trig86A340(obj34, 0x225, buf);
			goto GATE10;
		}
		goto POLL12;

	GATE10:
		{
			const int r = gate(10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	POLL12:
		{
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			uint32_t out12 = node40 ? *(const uint32_t*)((const char*)node + 0x40) : 0;
			if (node40)
				node40->GetScriptEntityPropertyValue(0x12, (uint8_t*)&out12);
			if (out12 == 0)
			{
				uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
				ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
				Thunk_631E90(thread, pair);
				goto GATE11;
			}
		}
		goto MODE3CHK;

	GATE11:
		{
			const int r = gate(11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	MODE3CHK:
		if (params[0x18 / sizeof(uint32_t)] == 3)
		{
			Node* const obj2C = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x2C);
			int buf[3] = { (int)ParamWord(ParamNode(CacheScriptNode, 0x264), 0x2C),
			               0, (int)params[0x34 / sizeof(uint32_t)] };
			Trig86A340(obj2C, 0x200, buf);
			goto GATE12;
		}
		goto BLOCK_5169;

	GATE12:
		{
			const int r = gate(12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	BLOCK_5169:
		{
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			int buf[4] = { (int)(uintptr_t)node40,
			               (int)params[0x50 / sizeof(uint32_t)], 0,
			               (int)params[0x40 / sizeof(uint32_t)] };
			Trig86A340(node40, 0x219, buf);
		}
		goto GATE13;

	GATE13:
		{
			const int r = gate(13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	TAIL_51AF:
		{
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			uint32_t out5BF = 0;
			if (node40)
				node40->GetScriptEntityPropertyValue(0x5BF, (uint8_t*)&out5BF);
			node->_86B4B0(0x12);
			params[0x50 / sizeof(uint32_t)] = out5BF;
			uint32_t out7FD = node40 ? *(const uint32_t*)((const char*)node + 0x40) : 0;
			if (node40)
				node40->GetScriptEntityPropertyValue(0x7FD, (uint8_t*)&out7FD);
			node->_86B4B0(0x13);
			params[0x54 / sizeof(uint32_t)] = out7FD;
		}
		thread->GetCurrentStackElement()->m_Current = 14;
		frameWait();
		return;

	GATE15:
		{
			const int r = gate(15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slot0() = 0;
		goto BODY_527B;

	GATE16:
		{
			const int r = gate(16);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		++slot0();

	BODY_527B:
		node->_86B4B0(0x10);
		if (slot0() > listCount(params[0x48 / sizeof(uint32_t)]) - 1)
		{
			thread->GetCurrentStackElement()->m_Current = 0x11;
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		node->_86B4B0(0x10);
		Trig86A340(ElemAt(params[0x48 / sizeof(uint32_t)], slot0(), list65),
		           0x1FB, nullptr);
		goto GATE16;

	GATE18:
		{
			const int r = gate(18);
			if (r == 1)
				return;
		}
		popExit();
	}

	//  Purpose: float-sleep park-variant handler @0x7F53B0
	//  (thread handler for methods 0x21F/0x220, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (-1, a no-ref gate and the default
	//  state subtract 2 from the stack size word and pop the
	//  callstack, 1 returns); state 0 adjusts the stack by 2
	//  (@0x48E6A0), sets state=1 and sleeps
	//  SetSleepTime(-1.0f, false) (@0x48F2E0).
	static void Handler_7F53B0(ScriptThread* thread)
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

	//  Purpose: condition thread handler @0x7F5640 (thread
	//  handler for method 0x227; AddLocal (tNUMBER) and
	//  (nullptr) proc): 15-state machine on the current stack
	//  element's m_Current (jump table @0x7F5B90) over thread
	//  local float slot0 and slot1. State 0 adjusts by 2
	//  (@0x48E6A0), zeroes slot0 (float store), sets state 1
	//  and frame-waits (Scene counters by SceneTimeSynced).
	//  States 1/2 gate pop(2); the shared check requires
	//  params+0x18 == 3 with params+0x34 nonzero, poll 0 == 9
	//  (mismatch goes to the shared 58C8 body), then property
	//  0x853 read/write (_86BB80) and list65 op9 push {this
	//  node, 0x853 result} into the sleep-4 block. Mode-0xE
	//  check: params+0x18 == 0xE with float params+0x28 > 0
	//  sets state 0xB and SetSleepTime(params+0x28, false);
	//  timer <= 0 stores the Handler_7F4A00 transition
	//  (@0x48CDF0, GlobalScriptsArray[0]) and gates pop(14)
	//  into the pop exit (stack size -2, PopFromCallstack).
	//  States 4/5 gate pop(5) into the sleep-4 block:
	//  params+0x2C == 1 polls IsDisabled on the node+0x40
	//  object (pre-seeded slot); not disabled stores the same
	//  transition; pop(3) gate; then state 4 +
	//  SetSleepTime(0.5f, false). State 3 enters at the pop(3)
	//  gate. States 9/10 gate pop(10) into the shared 58C8
	//  body: property 0x372 on the params+0x34 object into
	//  slot1 (zero goes to the params+0x2C check below),
	//  HasPropertyId(Cache params+0xCC) on it (zero goes
	//  there too), property 0x618 float vs slot0 float: equal
	//  skips the refresh write; otherwise re-reads 0x618 into
	//  slot0, runs Helper_7F4020 (float result over
	//  {0, params+0x34, Cache264 params+0x34}), triggers 0x225
	//  on the Cache264 params+0x34 object with {0, result};
	//  pop(6) gate. Diff check: property 0x619 minus 0x618 on
	//  slot1obj > 0 goes to the params+0x2C check; otherwise
	//  journals 0x12, stores params+0x34 into params+0x50,
	//  journals 0xE, sets params+0x40 = 3, IsDisabled on the
	//  node+0x40 object (not disabled stores the transition),
	//  pop(7) gate. Params+0x2C check: not 1 sleeps state 9 +
	//  SetSleepTime(0.5f); 1 polls IsDisabled (disabled skips),
	//  stores the transition, pop(8) gate into the same sleep.
	//  States 11/12 gate pop(12), store the transition, gate
	//  pop(13) into the pop exit. State 13 enters at pop(13).
	//  Gates call PopFromStackAndSetCurrent(k) (@0x48E8F0)
	//  when a saved callstack ref exists (-1 pops with stack
	//  size -2, 1 returns).
	static void Handler_7F5640(ScriptThread* thread)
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
		auto slotAt = [&](int index) -> int&
		{
			return thread->StackSlotAt(index);
		};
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
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto storeTransition = [&]()
		{
			thread->StoreMethodInformation(&Handler_7F5640, -1, &Handler_7F4A00,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[0]);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(2);
			*reinterpret_cast<float*>(&slotAt(slotOffset)) = 0.0f;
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
		case 6: goto GATE6;
		case 7: goto GATE7;
		case 8: goto GATE8;
		case 9:
		case 10: goto GATE10;
		case 11:
		case 12: goto GATE12;
		case 13: goto GATE13;
		case 14: goto GATE14;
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
		if (params[0x18 / sizeof(uint32_t)] == 3 &&
		    params[0x34 / sizeof(uint32_t)] != 0)
		{
			Node* const obj34 = (Node*)(uintptr_t)params[0x34 / sizeof(uint32_t)];
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			if (obj34)
				((Entity*)obj34)->HasPropertyId(hasBuf);
			if (hasBuf[0] != 0)
			{
				uint32_t poll0 = 0;
				PollWord_869E80(obj34, 0, poll0);
				if (poll0 == 9)
				{
					uint32_t out853 = 0;
					obj34->GetScriptEntityPropertyValue(0x853, (uint8_t*)&out853);
					obj34->_86BB80(0x853, &out853);
					int buf9[2] = { (int)(uintptr_t)node, (int)out853 };
					if (list65)
						list65->PerformOperation(9, buf9);
					goto SLEEP4_BLOCK;
				}
				goto SHARED_58C8;
			}
		}
		goto MODE14_CHECK;

	MODE14_CHECK:
		if (params[0x18 / sizeof(uint32_t)] != 0xE)
		{
			popExit();
			return;
		}
		{
			const float timer = *reinterpret_cast<const float*>(&params[0x28 / sizeof(uint32_t)]);
			if (timer > 0.0f)
			{
				thread->GetCurrentStackElement()->m_Current = 0xB;
				thread->SetSleepTime(timer, false);
				return;
			}
		}
		storeTransition();
		goto GATE14;

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SLEEP4_BLOCK:
		if (params[0x2C / sizeof(uint32_t)] == 1)
		{
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			bool disabled = true;
			if (node40)
			{
				disabled = false;
				node40->IsDisabled(&disabled);
			}
			if (disabled)
				goto SLEEP4_TAIL;
			storeTransition();
			goto GATE3;
		}
		goto SLEEP4_TAIL;

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SLEEP4_TAIL:
		thread->GetCurrentStackElement()->m_Current = 4;
		thread->SetSleepTime(0.5f, false);
		return;

	GATE10:
		{
			const int r = gate(10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SHARED_58C8:
		{
			Node* const obj34 = (Node*)(uintptr_t)params[0x34 / sizeof(uint32_t)];
			uint32_t out372 = 0;
			if (obj34)
				obj34->GetScriptEntityPropertyValue(0x372, (uint8_t*)&out372);
			slotAt(slotOffset + 1) = (int)out372;
			if (out372 != 0)
			{
				int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
				Node* const obj372 = (Node*)(uintptr_t)out372;
				if (obj372)
					((Entity*)obj372)->HasPropertyId(hasBuf);
				if (hasBuf[0] != 0)
				{
					float poll618 = 0.0f;
					Node* const slot1Obj = (Node*)(uintptr_t)slotAt(slotOffset + 1);
					if (slot1Obj)
						slot1Obj->GetScriptEntityPropertyValue(0x618, (uint8_t*)&poll618);
					const float slot0Float = *reinterpret_cast<float*>(&slotAt(slotOffset));
					if (poll618 != slot0Float)
					{
						if (slot1Obj)
							slot1Obj->GetScriptEntityPropertyValue(0x618, (uint8_t*)&poll618);
						*reinterpret_cast<float*>(&slotAt(slotOffset)) = poll618;
						float ratio = 0.0f;
						int buf4020[3] = {0, (int)params[0x34 / sizeof(uint32_t)],
						                  (int)(uintptr_t)ParamNode(ParamNode(CacheScriptNode, 0x264), 0x34)};
						Helper_7F4020(thread, reinterpret_cast<float*>(buf4020));
						ratio = *reinterpret_cast<float*>(&buf4020[0]);
						int tbuf[2] = {0, 0};
						*(float*)&tbuf[1] = ratio;
						Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x34),
						           0x225, tbuf);
						goto GATE6;
					}
				}
			}
			goto PARAM2C_BLOCK;
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	DIFF_BLOCK:
		{
			Node* const slot1Obj = (Node*)(uintptr_t)slotAt(slotOffset + 1);
			float out619 = 0.0f, out618 = 0.0f;
			if (slot1Obj)
				slot1Obj->GetScriptEntityPropertyValue(0x619, (uint8_t*)&out619);
			if (slot1Obj)
				slot1Obj->GetScriptEntityPropertyValue(0x618, (uint8_t*)&out618);
			if (!(0.0f < out619 - out618))
			{
				node->_86B4B0(0x12);
				params[0x50 / sizeof(uint32_t)] = params[0x34 / sizeof(uint32_t)];
				node->_86B4B0(0xE);
				params[0x40 / sizeof(uint32_t)] = 3;
				Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
				bool disabled = true;
				if (node40)
				{
					disabled = false;
					node40->IsDisabled(&disabled);
				}
				if (!disabled)
					storeTransition();
				goto GATE7;
			}
		}
		goto PARAM2C_BLOCK;

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	PARAM2C_BLOCK:
		if (params[0x2C / sizeof(uint32_t)] == 1)
		{
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			bool disabled = true;
			if (node40)
			{
				disabled = false;
				node40->IsDisabled(&disabled);
			}
			if (!disabled)
				storeTransition();
			goto GATE8;
		}
		goto SLEEP9;

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SLEEP9:
		thread->GetCurrentStackElement()->m_Current = 9;
		thread->SetSleepTime(0.5f, false);
		return;

	GATE12:
		{
			const int r = gate(12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		storeTransition();
		goto GATE13;

	GATE13:
		{
			const int r = gate(13);
			if (r == 1)
				return;
		}
		popExit();
		return;

	GATE14:
		{
			const int r = gate(14);
			if (r == 1)
				return;
		}
		popExit();
	}

	//  Purpose: self-store local proc @0x7F3FC0 (AddLocal proc;
	//  transition target of State_7F5380): 2-state machine.
	//  State 0 stores method information pairing this handler
	//  -> null on the stack node with a null baked dummy
	//  (field_4 = -1, @0x48CDF0) and falls into the state-1
	//  gate; state 1 gates pop(1) (PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists; 1 returns
	//  cleanly). Every other path pops the callstack
	//  (@0x48E470).
	static void Handler_7F3FC0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->StoreMethodInformation(&Handler_7F3FC0, -1, nullptr,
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

	//  Purpose: paired state for method 0x13A (@0x7F4800,
	//  objdump): runs Helper_7F4550 into a temp; a nonzero
	//  result goes straight to the tail decrease. Otherwise,
	//  when the CacheScriptNode params+0x254 node's
	//  params+0x90 word is nonzero (or the node is disabled,
	//  @0x88C8D0), zeroes thread local slot 0; tail decrease
	//  (@0x48CD50).
	static void State_7F4800(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7F4550(thread, &tmp);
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

	//  Purpose: paired state for method 0x13B (@0x7F4890,
	//  objdump): journals 0x10; when the params+0x48 list
	//  count ([obj+8] / elemSize65) is positive, adds script
	//  property 0x18 = 1 on the node+0x40 object
	//  (AddScriptProperty @0x869EA0); when params+0x18 == 6,
	//  sends script -9 (@0x869E60) to the CacheScriptNode
	//  params+0x25C node with {0, this node}; tail decrease
	//  (@0x48CD50).
	static void State_7F4890(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			node->_86B4B0(0x10);
			int32_t count = 0;
			{
				const uint32_t listObj = params[0x48 / sizeof(uint32_t)];
				const int32_t elemSize = ListElemSize(list65);
				if (listObj && elemSize != 0)
					count = (int32_t)*(const uint32_t*)(uintptr_t)(listObj + 8) / elemSize;
			}
			if (count > 0)
			{
				Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
				AddProp869EA0(node40, 0x18, 1);
			}
			if (params[0x18 / sizeof(uint32_t)] == 6)
			{
				int buf[2] = {0, (int)(uintptr_t)node};
				SendScript869E60(ParamNode(CacheScriptNode, 0x25C), -9, buf);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7F5C70,
	//  objdump): clears params slots through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode — +0x34 (journal 0xB), +0x38 (0xC),
	//  +0x3C (0xD), +0x50 (0x12) — writing each pair[0] back,
	//  with a saved-callstack-ref bail to the tail decrease
	//  between slots; when no saved ref exists and
	//  params+0x34 is zero, stores method information pairing
	//  Handler_7F4770 -> Handler_7F5640 on this node with
	//  GlobalScriptsArray[0] (@0x48CE10, field_4 = 0); tail
	//  decrease (@0x48CD50).
	static void State_7F5C70(ScriptThread* thread, void*)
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

		clearSlot(0x34, 0xB);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x38, 0xC);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x3C, 0xD);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x50, 0x12);
		if (!thread->HasCallStackRef() &&
		    params[0x34 / sizeof(uint32_t)] == 0)
		{
			thread->StoreMethodInformation(&Handler_7F4770, 0, &Handler_7F5640,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[0]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x7F5EF0,
	//  objdump): journals 0xF on this node, zeroes
	//  params+0x44, stores method information pairing
	//  Handler_7F4770 -> Handler_7F5640 on this node with
	//  GlobalScriptsArray[0] (@0xA3B7A4) via the @0x48CE10
	//  wrapper (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7F5EF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0xF);
			node->m_Parameters[0x44 / sizeof(uint32_t)] = 0;
		}
		thread->StoreMethodInformation(&Handler_7F4770, 0, &Handler_7F5640,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[0]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x7F5460,
	//  objdump): when params+0x18 == 3 and params+0x34 is
	//  nonzero, HasPropertyId(Cache params+0xCC) on the
	//  params+0x34 object (zero goes to the tail check);
	//  poll property 0 == 9 (mismatch goes there too);
	//  property 0x853 read + _86BB80 write on it, list65 op7
	//  index-of push {this node, 0x853 result} stored into
	//  thread local slot 2; a result > -1 re-reads 0x853
	//  (read + _86BB80) and list65 op4-pushes {slot2 result,
	//  second 0x853 result}. Tail check: params+0x18 == 0x10
	//  stores the Handler_7F4A00 transition
	//  (GlobalScriptsArray[0], @0x48CE10 field_4 = 0); tail
	//  decrease (@0x48CD50). Null guards are port-side.
	static void State_7F5460(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (params[0x18 / sizeof(uint32_t)] == 3 &&
			    params[0x34 / sizeof(uint32_t)] != 0)
			{
				Node* const obj34 = (Node*)(uintptr_t)params[0x34 / sizeof(uint32_t)];
				int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
				if (obj34)
					((Entity*)obj34)->HasPropertyId(hasBuf);
				if (hasBuf[0] != 0)
				{
					uint32_t poll0 = 0;
					PollWord_869E80(obj34, 0, poll0);
					if (poll0 == 9)
					{
						uint32_t out853 = 0;
						if (obj34)
							obj34->GetScriptEntityPropertyValue(0x853, (uint8_t*)&out853);
						if (obj34)
							obj34->_86BB80(0x853, &out853);
						int buf7[3] = {0, (int)(uintptr_t)node, (int)out853};
						if (list65)
							list65->PerformOperation(7, buf7);
						thread->CurrentLocalSlot(2) = buf7[0];
						if (buf7[0] > -1)
						{
							uint32_t out853b = 0;
							if (obj34)
								obj34->GetScriptEntityPropertyValue(0x853, (uint8_t*)&out853b);
							if (obj34)
								obj34->_86BB80(0x853, &out853b);
							int buf4[2] = { thread->CurrentLocalSlot(2), (int)out853b };
							if (list65)
								list65->PerformOperation(4, buf4);
						}
					}
				}
			}
			if (params[0x18 / sizeof(uint32_t)] == 0x10)
			{
				thread->StoreMethodInformation(&Handler_7F4770, 0, &Handler_7F4A00,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[0]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x7F5BD0,
	//  objdump): when params+0x18 == 3 and params+0x20 is
	//  nonzero, runs Helper_7F4020 over {0, params+0x34} into
	//  a float temp and triggers global script 0x224
	//  (@0x86A340) on the CacheScriptNode params+0x264 node's
	//  params+0x34 object with {0, temp, params+0x24 word};
	//  when no saved callstack ref exists, stores method
	//  information pairing Handler_7F4770 -> Handler_7F5640 on
	//  this node with GlobalScriptsArray[0] (@0x48CE10,
	//  field_4 = 0); tail decrease (@0x48CD50).
	static void State_7F5BD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			if (params[0x18 / sizeof(uint32_t)] == 3 &&
			    params[0x20 / sizeof(uint32_t)] != 0)
			{
				Node* const obj34 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x34);
				float result = 0.0f;
				Helper_7F4020(thread, &result);
				int buf[3] = {0, 0, (int)params[0x24 / sizeof(uint32_t)]};
				*(float*)&buf[1] = result;
				Trig86A340(obj34, 0x224, buf);
			}
			if (!thread->HasCallStackRef())
			{
				thread->StoreMethodInformation(&Handler_7F4770, 0, &Handler_7F5640,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[0]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7F5DA0,
	//  objdump): stores params+0x2C into thread local slot 0,
	//  journals 3, tSTRING op2 over {"", params+0x14}; a zero
	//  result or nonzero params+0x34 goes to the tail decrease.
	//  Otherwise stores params+0x44 into slot 1, runs
	//  Helper_7F4550(thread, &out) under this node, journals
	//  0xF and stores slot 1 back into params+0x44; a zero
	//  out word decreases and returns. When the stored word
	//  is zero and params+0x18 == 3 with params+0x20 nonzero,
	//  runs Helper_7F4020 over {0, params+0x34} and triggers
	//  0x224 on the CacheScriptNode params+0x264 node's
	//  params+0x34 object with {0, temp, params+0x24} (native
	//  buffer slots alias; zero-initialized reconstruction,
	//  matching State_7F5BD0's layout); a saved callstack ref
	//  goes to the tail decrease; otherwise stores the
	//  Handler_7F5640 transition (GlobalScriptsArray[0],
	//  @0x48CE10); tail decrease (@0x48CD50).
	static void State_7F5DA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		thread->CurrentLocalSlot(0) = (int)params[0x2C / sizeof(uint32_t)];
		node->_86B4B0(3);
		int strBuf[3] = {0, (int)(uintptr_t)"", (int)params[0x14 / sizeof(uint32_t)]};
		if (tSTRING)
			tSTRING->PerformOperation(2, strBuf);
		if (strBuf[0] == 0 || params[0x34 / sizeof(uint32_t)] != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->CurrentLocalSlot(1) = (int)params[0x44 / sizeof(uint32_t)];
		int tmp = 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_7F4550(thread, &tmp);
		node->_86B4B0(0xF);
		params[0x44 / sizeof(uint32_t)] = (uint32_t)thread->CurrentLocalSlot(1);
		if (tmp != 0)
		{
			if (thread->CurrentLocalSlot(1) != 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (params[0x18 / sizeof(uint32_t)] == 3 &&
			    params[0x20 / sizeof(uint32_t)] != 0)
			{
				Node* const obj34 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x34);
				float result = 0.0f;
				Helper_7F4020(thread, &result);
				int buf[3] = {0, 0, (int)params[0x24 / sizeof(uint32_t)]};
				*(float*)&buf[1] = result;
				Trig86A340(obj34, 0x224, buf);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				thread->StoreMethodInformation(&Handler_7F4770, 0, &Handler_7F5640,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[0]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7F47F0,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	//  Verified faithful: native @0x7f47f0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7F47F0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x216 (@0x7F55E0,
	//  objdump): journals 0x12, stores ArgWord(args) into
	//  params+0x50, runs Helper_7F42D0 into a temp; a nonzero
	//  result stores method information pairing
	//  Handler_7F4770 -> Handler_7F4A00 on this node with
	//  GlobalScriptsArray[0] via @0x48CE10 (field_4 = 0);
	//  tail decrease (@0x48CD50).
	static void State_7F55E0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0x12);
			params[0x50 / sizeof(uint32_t)] = ArgWord(args);
			int tmp = 0;
			Helper_7F42D0(thread, &tmp);
			if (tmp != 0)
			{
				thread->StoreMethodInformation(&Handler_7F4770, 0, &Handler_7F4A00,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[0]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x218 (@0x7F5380,
	//  objdump): stores method information pairing
	//  Handler_7F4A00 -> Handler_7F3FC0 on this node with
	//  GlobalScriptsArray[0] (@0xA3B7A4) via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_7F5380(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7F4A00, -1, &Handler_7F3FC0,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[0]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x21F (@0x7F5420,
	//  objdump): stores 0 into thread local slot 0 directly
	//  ([[thread+8]+4][CurrentLocalOffset] = 0 via [0xA3B760]);
	//  tail decrease (@0x48CD50).
	static void State_7F5420(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		thread->CurrentLocalSlot(0) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x220 (@0x7F5440,
	//  objdump): stores 2 into thread local slot 1 directly
	//  ([[thread+8]+4][CurrentLocalOffset+1] = 2, native
	//  movl $2, 4([contents + offset*4])); tail decrease
	//  (@0x48CD50).
	static void State_7F5440(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		thread->CurrentLocalSlot(1) = 2;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x226 (@0x7F55B0,
	//  objdump): stores method information pairing
	//  Handler_7F4770 -> Handler_7F4A00 on this node with
	//  GlobalScriptsArray[0] (@0xA3B7A4) via the @0x48CE10
	//  wrapper (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7F55B0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7F4770, 0, &Handler_7F4A00,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[0]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x227 (@0x7F4910,
	//  objdump): runs Helper_7F4020 over {0, params+0x34} into
	//  a float temp, triggers global script 0x225 (@0x86A340)
	//  on the CacheScriptNode params+0x264 node's params+0x34
	//  object with {0, temp}; tail decrease (@0x48CD50).
	static void State_7F4910(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const obj34 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x34);
		float result = 0.0f;
		Helper_7F4020(thread, &result);
		int buf[2] = {0, 0};
		*(float*)&buf[1] = result;
		Trig86A340(obj34, 0x225, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x227 (@0x7F4980,
	//  objdump): runs Helper_7F4020 over {0, params+0x34} into
	//  a float temp, triggers global script 0x225 (@0x86A340)
	//  on the CacheScriptNode params+0x264 node's params+0x34
	//  object with {0, temp}; when no saved callstack ref
	//  exists, clears the Sleeping bit and sets the frame-wait
	//  deadline to -1; tail decrease (@0x48CD50).
	static void State_7F4980(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const obj34 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x34);
		float result = 0.0f;
		Helper_7F4020(thread, &result);
		int buf[2] = {0, 0};
		*(float*)&buf[1] = result;
		Trig86A340(obj34, 0x225, buf);
		if (!thread->HasCallStackRef())
			thread->ClearSleepingAndFrameWait();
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

	//  Purpose: AddScriptProperty (@0x869EA0) with null guards;
	//  stores one dword property on the target node.
	static void AddProp869EA0(Node* node, uint32_t propertyIndex, int value)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, (const uint32_t*)&value);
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

	//  Purpose: SecuROM-wrapped pair resolve helper @0x631940
	//  (entry jumps through slot [0x12AE8F8]; continuation at
	//  @631954 sets properties 0x5B3=1 / 0x5B4=0 on pair[1] then
	//  continues behind the slot): documented no-op stub
	//  (Lever_Root / Trigger_Activate_Camera Thunk_631940
	//  precedent). pair[1] is left untouched and pair[0] keeps
	//  its caller-set value (0 in Helper_7FBFE0), so the caller
	//  takes its zero-out early path here; the native main path
	//  behind the stub is not recoverable.
	static void Thunk_631940(ScriptThread*, uint32_t*)
	{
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

	//  Purpose: SecuROM slot thunk @0x631E90 (jmp *[0x12AF5A0]):
	//  pair resolve helper called by Handler_7FC340 after the
	//  pop(4) gate under CommonTriggerScriptNode with pair
	//  {thread-word, node} (native pair[0] aliases the thread
	//  argument slot; the port passes pair {0, node}; the
	//  Trigger_Activate_Camera precedent declares the second
	//  parameter Node* for its own call shape); documented no-op
	//  stub (Lever_Root precedent).
	static void Thunk_631E90(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: SecuROM slot thunk @0x631F90 (jmp *[0x12B0240]):
	//  paired-word resolve helper called by Handler_7FC340 state 0
	//  under CommonTriggerScriptNode with pair {thread-word, node}
	//  (native pair[0] aliases the thread argument slot; the port
	//  passes pair {0, node}); documented no-op stub
	//  (Trigger_Activate_Camera Thunk_631F90 precedent).
	static void Thunk_631F90(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: condition ratio helper @0x7F4020 (cdecl (thread,
	//  &outFloat); called by states 0x7F4910/0x7F4980/0x7F5BD0
	//  and Handler_7F5640): obj34 = params+0x34 object. Zero
	//  object or zero HasPropertyId(Cache params+0xCC) result
	//  writes 0.0f. Poll property 0 == 9: poll 3 zero writes
	//  1.0f; poll-1 chain (0, repeat==2, or ==3 with property
	//  0x280 == 2) reads properties 0x618/0x619 (0x618 on the
	//  0x372 object in the 4170 path) and writes
	//  max(0, 1 - out618/out619); poll-1 == 3 with 0x280 != 2
	//  reads 0x287/0x288 and writes max(0, 1 - out287/out288);
	//  other poll-1 values write 1.0f. Poll 0 != 9: property
	//  0x372 on obj34, HasPropertyId(Cache params+0xC4) on its
	//  result (zero writes 0.0f), then 0x372/0x618/0x372/0x619
	//  reads and the same max(0, 1 - out618/out619). Null
	//  guards are port-side.
	static void Helper_7F4020(ScriptThread* thread, float* out)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		uint32_t* const params = node->m_Parameters;
		float result = 0.0f;
		Node* const obj34 = (Node*)(uintptr_t)params[0x34 / sizeof(uint32_t)];

		auto finish = [&]()
		{
			*out = result < 0.0f ? 0.0f : result;
		};

		if (!obj34)
		{
			*out = 0.0f;
			return;
		}
		{
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			((Entity*)obj34)->HasPropertyId(hasBuf);
			if (hasBuf[0] == 0)
			{
				*out = 0.0f;
				return;
			}
		}
		uint32_t poll0 = 0;
		PollWord_869E80(obj34, 0, poll0);
		if (poll0 == 9)
		{
			uint32_t poll3 = 0;
			PollWord_869E80(obj34, 3, poll3);
			if (poll3 == 0)
			{
				*out = 1.0f;
				return;
			}
			uint32_t poll1 = 0;
			PollWord_869E80(obj34, 1, poll1);
			bool to4170 = false;
			if (poll1 == 0)
			{
				to4170 = true;
			}
			else
			{
				uint32_t poll1b = 0;
				PollWord_869E80(obj34, 1, poll1b);
				if (poll1b == 2)
				{
					to4170 = true;
				}
				else
				{
					uint32_t poll1c = 0;
					PollWord_869E80(obj34, 1, poll1c);
					if (poll1c == 3)
					{
						uint32_t out280 = 0;
						obj34->GetScriptEntityPropertyValue(0x280, (uint8_t*)&out280);
						if (out280 == 2)
						{
							uint32_t poll3b = 0;
							PollWord_869E80(obj34, 3, poll3b);
							float out618 = 0.0f;
							obj34->GetScriptEntityPropertyValue(0x618, (uint8_t*)&out618);
							PollWord_869E80(obj34, 3, poll3b);
							float out619 = 0.0f;
							((Node*)(uintptr_t)*(const uint32_t*)&out618)
								->GetScriptEntityPropertyValue(0x619, (uint8_t*)&out619);
							result = 1.0f - out618 / out619;
							finish();
							return;
						}
						float out287 = 0.0f;
						obj34->GetScriptEntityPropertyValue(0x287, (uint8_t*)&out287);
						float out288 = 0.0f;
						obj34->GetScriptEntityPropertyValue(0x288, (uint8_t*)&out288);
						result = 1.0f - out287 / out288;
						finish();
						return;
					}
					*out = 1.0f;
					return;
				}
			}
			if (to4170)
			{
				uint32_t out280 = 0;
				obj34->GetScriptEntityPropertyValue(0x280, (uint8_t*)&out280);
				if (out280 == 2)
				{
					uint32_t poll3 = 0;
					PollWord_869E80(obj34, 3, poll3);
					uint32_t out372 = 0;
					obj34->GetScriptEntityPropertyValue(0x372, (uint8_t*)&out372);
					float out618 = 0.0f;
					((Node*)(uintptr_t)out372)
						->GetScriptEntityPropertyValue(0x618, (uint8_t*)&out618);
					PollWord_869E80(obj34, 3, poll3);
					obj34->GetScriptEntityPropertyValue(0x372, (uint8_t*)&out372);
					float out619 = 0.0f;
					((Node*)(uintptr_t)*(const uint32_t*)&out618)
						->GetScriptEntityPropertyValue(0x619, (uint8_t*)&out619);
					result = 1.0f - out618 / out619;
					finish();
					return;
				}
				float out287 = 0.0f;
				obj34->GetScriptEntityPropertyValue(0x287, (uint8_t*)&out287);
				float out288 = 0.0f;
				obj34->GetScriptEntityPropertyValue(0x288, (uint8_t*)&out288);
				result = 1.0f - out287 / out288;
				finish();
				return;
			}
		}

		uint32_t out372 = 0;
		obj34->GetScriptEntityPropertyValue(0x372, (uint8_t*)&out372);
		{
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xC4)};
			Node* const obj372 = (Node*)(uintptr_t)out372;
			if (obj372)
				((Entity*)obj372)->HasPropertyId(hasBuf);
			if (hasBuf[0] == 0)
			{
				*out = 0.0f;
				return;
			}
		}
		obj34->GetScriptEntityPropertyValue(0x372, (uint8_t*)&out372);
		float out618b = 0.0f;
		((Node*)(uintptr_t)out372)
			->GetScriptEntityPropertyValue(0x618, (uint8_t*)&out618b);
		obj34->GetScriptEntityPropertyValue(0x372, (uint8_t*)&out372);
		float out619b = 0.0f;
		((Node*)(uintptr_t)*(const uint32_t*)&out618b)
			->GetScriptEntityPropertyValue(0x619, (uint8_t*)&out619b);
		result = 1.0f - out618b / out619b;
		finish();
	}

	//  Purpose: condition resolve helper @0x7F4550 (cdecl
	//  (thread, &out); called by State_7F4800): journals 0xF,
	//  zeroes params+0x44, runs Helper_632060 under
	//  CommonTriggerScriptNode (native pair[1] = this node;
	//  always pair[0] = 1 in the port's structural copy); a
	//  zero there writes *out = 0. Journals 3, tSTRING op2
	//  over {"", params+0x14}: zero result goes to the tail.
	//  Otherwise GetScene (@0x88C570), journal 3,
	//  FindNode_Impl (@0x88EB60) on the scene with
	//  {0, params+0x14}, journal 0xB, stores the found word
	//  into params+0x34; a saved callstack ref returns without
	//  writing *out; a nonzero found word goes to the tail;
	//  otherwise writes *out = found word (0) and returns.
	//  Tail: journal 0x10, list(entity) op3 over
	//  {params+0x48} (discarded); walks the node+0x44 link
	//  chain ([next+0x34]): HasPropertyId(Cache params+0xD4)
	//  gates polls of property 1 (zero, or a repeat == 2,
	//  journals 0x10 and list-op9-pushes {link,
	//  params+0x48}); other values skip. Then polls property
	//  0x5B9 (@0x86A6A0) on the node+0x40 object (slot
	//  pre-seeded with the +0x40 word), journals 0x11, stores
	//  the result into params+0x4C; params+0x18 == 2 also adds
	//  script property 2 = 1 on the +0x40 object
	//  (@0x869EA0). Writes *out = 1. Null guards are port-side.
	static void Helper_7F4550(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		node->_86B4B0(0xF);
		params[0x44 / sizeof(uint32_t)] = 0;
		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Helper_632060(thread, pair);
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}

		node->_86B4B0(3);
		{
			int strBuf[3] = {0, (int)(uintptr_t)"", (int)params[0x14 / sizeof(uint32_t)]};
			if (tSTRING)
				tSTRING->PerformOperation(2, strBuf);
			if (strBuf[0] != 0)
			{
				Entity* const scene = node->GetScene();
				node->_86B4B0(3);
				int findArgs[2] = {0, (int)params[0x14 / sizeof(uint32_t)]};
				if (scene)
					((Node*)scene)->FindNode_Impl(findArgs);
				const uint32_t found = (uint32_t)findArgs[0];
				node->_86B4B0(0xB);
				params[0x34 / sizeof(uint32_t)] = found;
				if (thread->HasCallStackRef())
					return;
				if (found == 0)
				{
					*out = 0;
					return;
				}
			}
		}

		node->_86B4B0(0x10);
		{
			int* pp[1] = {(int*)&params[0x48 / sizeof(uint32_t)]};
			if (list65)
				list65->PerformOperation(3, pp);
		}
		uint32_t link = *(const uint32_t*)((const char*)node + 0x44);
		while (link != 0)
		{
			Node* const linkNode = (Node*)(uintptr_t)link;
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xD4)};
			if (linkNode)
				((Entity*)linkNode)->HasPropertyId(hasBuf);
			if (hasBuf[0] != 0)
			{
				uint32_t poll1 = 0;
				PollWord_869E80(linkNode, 1, poll1);
				bool push = (poll1 == 0);
				if (!push)
				{
					PollWord_869E80(linkNode, 1, poll1);
					push = (poll1 == 2);
				}
				if (push)
				{
					node->_86B4B0(0x10);
					int buf9[2] = { (int)link,
					                (int)(uintptr_t)&params[0x48 / sizeof(uint32_t)] };
					if (list65)
						list65->PerformOperation(9, buf9);
				}
			}
			link = *(const uint32_t*)(uintptr_t)(link + 0x34);
		}

		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		uint32_t out5B9 = node40 ? *(const uint32_t*)((const char*)node + 0x40) : 0;
		if (node40)
			node40->GetScriptEntityPropertyValue(0x5B9, (uint8_t*)&out5B9);
		node->_86B4B0(0x11);
		params[0x4C / sizeof(uint32_t)] = out5B9;
		if (params[0x18 / sizeof(uint32_t)] == 2)
			AddProp869EA0(node40, 2, 1);
		*out = 1;
	}

	//  Purpose: condition mode resolver @0x7F42D0 (cdecl
	//  (thread, &out); called by State_7F55E0): params+0x18
	//  == 6 writes *out = 1. Otherwise switches on
	//  params+0x10 (other values write *out = 0): mode 0 polls
	//  property 1 on the params+0x50 object (HasPropertyId
	//  Cache params+0xCC gate) and writes (poll == 7); mode 5
	//  same gate, poll == 7 and params+0x40 not 0xB/0xC;
	//  mode 1 polls property 1 repeatedly: first poll < 0
	//  re-polls (second < 8 writes 0, third > 22 writes 0,
	//  else 1); first poll >= 0 re-polls (<= 6 writes 1),
	//  else re-polls (< 8 writes 0, > 22 writes 0, else 1);
	//  mode 2 polls property 0 and writes (poll == 0);
	//  mode 4 writes (params+0x50 == params+0x34); mode 3
	//  writes (node+0x44 word == params+0x50), zero word
	//  writes 0. Null guards are port-side.
	static void Helper_7F42D0(ScriptThread* thread, int* out)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		uint32_t* const params = node->m_Parameters;
		if (params[0x18 / sizeof(uint32_t)] == 6)
		{
			*out = 1;
			return;
		}
		Node* const obj50 = (Node*)(uintptr_t)params[0x50 / sizeof(uint32_t)];
		auto hasCC = [&]() -> bool
		{
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			if (obj50)
				((Entity*)obj50)->HasPropertyId(hasBuf);
			return hasBuf[0] != 0;
		};

		switch (params[0x10 / sizeof(uint32_t)])
		{
		case 0:
		{
			if (!hasCC()) { *out = 0; return; }
			uint32_t p = 0;
			PollWord_869E80(obj50, 1, p);
			*out = (p == 7) ? 1 : 0;
			return;
		}

		case 5:
		{
			if (!hasCC()) { *out = 0; return; }
			uint32_t p = 0;
			PollWord_869E80(obj50, 1, p);
			if (p != 7) { *out = 0; return; }
			const uint32_t w40 = params[0x40 / sizeof(uint32_t)];
			*out = (w40 != 0xB && w40 != 0xC) ? 1 : 0;
			return;
		}

		case 1:
		{
			if (!hasCC()) { *out = 0; return; }
			uint32_t p = 0;
			PollWord_869E80(obj50, 1, p);
			if ((int32_t)p < 0)
			{
				PollWord_869E80(obj50, 1, p);
				if ((int32_t)p < 8) { *out = 0; return; }
				PollWord_869E80(obj50, 1, p);
				*out = ((int32_t)p > 22) ? 0 : 1;
				return;
			}
			PollWord_869E80(obj50, 1, p);
			if ((int32_t)p <= 6) { *out = 1; return; }
			PollWord_869E80(obj50, 1, p);
			if ((int32_t)p < 8) { *out = 0; return; }
			PollWord_869E80(obj50, 1, p);
			*out = ((int32_t)p > 22) ? 0 : 1;
			return;
		}

		case 2:
		{
			if (!hasCC()) { *out = 0; return; }
			uint32_t p = 0;
			PollWord_869E80(obj50, 0, p);
			*out = (p == 0) ? 1 : 0;
			return;
		}

		case 4:
			*out = (params[0x50 / sizeof(uint32_t)] == params[0x34 / sizeof(uint32_t)]) ? 1 : 0;
			return;

		case 3:
		{
			const uint32_t node44 = *(const uint32_t*)((const char*)node + 0x44);
			*out = (node44 != 0 && node44 == params[0x50 / sizeof(uint32_t)]) ? 1 : 0;
			return;
		}

		default:
			*out = 0;
			return;
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Condition", "Node", false, true);

		//  *(inst+0x60) = 0x7F4770 (native ctor).
		inst->SetField60(&Handler_7F4770);

		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0x836, nullptr, 0);
		inst->AddMember(0x84f, (char*)"", 0);
		inst->AddMember(0x835, (char*)"2", 0);
		inst->AddMember(0x868, (char*)"-1", 0);
		inst->AddMember(0x869, (char*)"false", 0);
		inst->AddMember(0x86a, nullptr, 0);
		inst->AddMember(0x86b, (char*)"0.000000", 0);
		inst->AddMember(0x86c, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x851, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x834, nullptr, 0);
		inst->AddMember(0x833, nullptr, 0);
		inst->AddMember(0x5b8, nullptr, 0);
		inst->AddMember(0x5b9, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x7fd, nullptr, 0);
		inst->AddMember(0x674, (char*)"false", 0);

		inst->AddMethod(0x13a, &Handler_7F4770, &State_7F4800);
		inst->AddMethod(0x13b, &Handler_7F4770, &State_7F4890);
		inst->AddMethod(0x13c, &Handler_7F4770, &State_7F5C70);
		inst->AddMethod(0x13e, &Handler_7F4770, &State_7F5EF0);
		inst->AddMethod(0x144, &Handler_7F4770, &State_7F5460);
		inst->AddMethod(0x161, &Handler_7F4770, &State_7F5BD0);
		inst->AddMethod(0x1d7, &Handler_7F4770, &State_7F5DA0);
		inst->AddMethod(0x1e7, &Handler_7F4770, &State_7F47F0);
		inst->AddMethod(0x216, &Handler_7F4770, &State_7F55E0);
		inst->AddMethod(0x218, &Handler_7F4A00, &State_7F5380);
		inst->AddMethod(0x21f, &Handler_7F53B0, &State_7F5420);
		inst->AddMethod(0x220, &Handler_7F53B0, &State_7F5440);
		inst->AddMethod(0x226, &Handler_7F4770, &State_7F55B0);
		inst->AddMethod(0x227, &Handler_7F4770, &State_7F4910);
		inst->AddMethod(0x227, &Handler_7F5640, &State_7F4980);

		inst->AddLocal(&Handler_7F4770, tINTEGER);
		inst->AddLocal(&Handler_7F4770, tTRUTH);
		inst->AddLocal(&Handler_7F4770, tINTEGER);
		inst->AddLocal(&Handler_7F5640, tNUMBER);
		inst->AddLocal(&Handler_7F5640, nullptr);
		inst->AddLocal(&Handler_7F4A00, tINTEGER);
		inst->AddLocal(&Handler_7F53B0, tINTEGER);
		inst->AddLocal(&Handler_7F53B0, tINTEGER);
		inst->AddLocal(&Handler_7F3FC0, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Condition::Create();
