// Trigger_Root script class. Native ctor @0x7FDED0: Scriptbaked
// ctor 0x48A530 ("Trigger_Root", "Node", 0, 1),
// field_60 = 0x7FC9E0, 27 AddMember calls (native order),
// 14 AddMethod calls (push order state, thread, id) and
// 7 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7FC9E0, state 0x7FCAB0
//   method 0x13c: thread 0x7FC9E0, state 0x7FCAD0
//   method 0x161: thread 0x7FC9E0, state 0x7FD400
//   method 0x19f: thread 0x7FC9E0, state 0x7FDD00
//   method 0x1e7: thread 0x7FC9E0, state 0x7FCAA0
//   method 0x1eb: thread 0x7FC9E0, state 0x7FD490
//   method 0x204: thread 0x7FC9E0, state 0x7FDB70
//   method 0x205: thread 0x7FC9E0, state 0x7FDDA0
//   method 0x20a: thread 0x7FC9E0, state 0x7FDC00
//   method 0x20b: thread 0x7FC9E0, state 0x7FDC80
//   method 0x20c: thread 0x7FC9E0, state 0x7FDE40
//   method 0x217: thread 0x7FC9E0, state 0x7FD560
//   method 0x219: thread 0x7FC9E0, state 0x7FD4B0
//   method 0x21a: thread 0x7FC9E0, state 0x7FDAF0
class Trigger_Root : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x7FC9E0 (field_60;
	//  thread handler for all Root methods, objdump): states
	//  1/2 pop-wait via @0x48E8F0(2) when a saved callstack ref
	//  exists (-1 and the default state delete thread local
	//  slot+1 through GlobalScriptsArray[65] list(entity)
	//  Delete (@0x8718D0), subtract 3 from the stack size word
	//  and pop the callstack; 1 returns). State 0 adjusts the
	//  stack by 3 (@0x48E6A0), ReturnNews a fresh list word into
	//  slot+1 (GlobalScriptsArray[65] @0x4C8A50) and falls into
	//  the park epilogue (state=1, sleep flags, scene-time read,
	//  sleep-until -1).
	static void Handler_7FC9E0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		auto slotAt = [&](int index) -> int&
		{
			return thread->StackSlotAt(index);
		};
		const int slotOffset = thread->GetCurrentStackElement()->m_ParameterOffset;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(3);
			if (listType)
				listType->ReturnNew(&slotAt(slotOffset + 1));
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
			goto POP_PATH;

		default:
			goto POP_PATH;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
		return;

	POP_PATH:
		if (listType)
			listType->Delete((char*)&slotAt(slotOffset + 1));
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: root sweep thread handler @0x7FCB60 (AddLocal
	//  proc; transition target of State_7FD560/7FD400/7FD4B0):
	//  11-state machine on the current stack element's
	//  m_Current (jump table @0x7FD160) over thread local slots
	//  (slot0 index, slot1 list word, slot2 random index).
	//  State 0 adjusts the stack by 3, ReturnNews slot1
	//  (GlobalScriptsArray[216] list(integer) @0x4C8A50),
	//  journals 0x12/0x11 (params+0x50 = 1), sets params+0x4C =
	//  1; params+0x38 zero starts the state-1 shared loop with
	//  slot0 = 0, params+0x3C > params+0x24 starts the state-2
	//  shared loop, otherwise list216 op3 over {slot1} runs and
	//  falls into the state-3 find loop. States 1/2 gate
	//  pop(1)/pop(2) (@0x48E8F0 when a saved callstack ref
	//  exists; -1 deletes slot1, decrements the stack size ×3
	//  and pops, 1 returns), increment slot0 and, while
	//  slot0 < params+0x24, journal 5 and trigger global script
	//  0x1FB (@0x86A340) on the params+0x1C chain element.
	//  State 3 gates pop(3), increments slot0 and runs the find
	//  loop: slot0 < params+0x3C and slot1obj+8/elemSize216 <
	//  params+0x24; slot2 = tBuiltin Rand_integer
	//  (@0x484F80, range params+0x24); list216 op7 index-of
	//  {slot2, slot1}: found loops; not found list216 op9
	//  pushes slot2, journals 5, polls property 0x5BE on the
	//  params+0x1C element (nonzero loops), journals 5 again
	//  and triggers 0x1FB on it, then back to the state-3 gate.
	//  Loop exhaustion (all states) reaches the sleep check:
	//  params+0x40 word nonzero with params+0x44 float > 0
	//  journals 0x19, sets params+0x6C = 1, state 4 and
	//  SetSleepTime(params+0x44, false) (@0x48F2E0). States 4/5
	//  gate pop(5), journal 0x19 and clear params+0x6C. The
	//  shared sleep block journals 0x11, clears params+0x4C;
	//  params+0x40 zero resets slot0 into the state-9 body,
	//  params+0x68 zero resets slot0 into the state-8 body,
	//  otherwise state 6 with a frame wait (Scene
	//  TotalFrames/NewFrameNumber +1 by SceneTimeSynced).
	//  States 6/7 gate pop(7) then reset slot0 into the state-8
	//  body. State 8 gates pop(8), increments slot0; past
	//  params+0x20 it journals 0x12, clears params+0x50 and
	//  pops (delete slot1, stack size ×3); else journal 4,
	//  property 0x835 == 1 plus HasPropertyId(Cache params+0x160
	//  word) nonzero advances, otherwise triggers 0x13E.
	//  State 9 gates pop(9), increments slot0; while slot0 <
	//  params+0x20 it journals 4 and triggers 0x218 on the
	//  params+0x18 chain element. Exit journals 0x19, sets
	//  params+0x6C = 1, journals 0x11, clears params+0x4C,
	//  stores Handler_7FCB60 -> Handler_7FC6F0 on this node
	//  with GlobalScriptsArray[284] (@0x48CDF0, field_4 = -1)
	//  and gates pop(10) into the pop exit. Null/index-chain
	//  and elemSize guards are port-side.
	static void Handler_7FCB60(ScriptThread* thread)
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
		DataType* const list216 = (DataType*)GlobalScriptsArray[216];

		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto popExit = [&]()
		{
			if (list216)
				list216->Delete((char*)&slotAt(slotOffset + 1));
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0: goto CASE0;
		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4:
		case 5: goto GATE5;
		case 6:
		case 7: goto GATE7;
		case 8: goto GATE8;
		case 9: goto GATE9;
		case 10: goto GATE10;
		default: popExit(); return;
		}

	CASE0:
		thread->AdjustStackSize(3);
		if (list216)
			list216->ReturnNew(&slotAt(slotOffset + 1));
		node->_86B4B0(0x12);
		params[0x50 / sizeof(uint32_t)] = 1;
		node->_86B4B0(0x11);
		{
			const bool has38 = params[0x38 / sizeof(uint32_t)] != 0;
			params[0x4C / sizeof(uint32_t)] = 1;
			if (!has38)
			{
				slotAt(slotOffset) = 0;
				goto SHARED51;
			}
			if ((int32_t)params[0x3C / sizeof(uint32_t)] >
			    (int32_t)params[0x24 / sizeof(uint32_t)])
			{
				slotAt(slotOffset) = 0;
				goto SHARED_C4;
			}
			int* pp[1] = {(int)&slotAt(slotOffset + 1)};
			if (list216)
				list216->PerformOperation(3, pp);
			slotAt(slotOffset) = 0;
			goto FIND_LOOP;
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		++slotAt(slotOffset);
	SHARED51:
		if (slotAt(slotOffset) > (int32_t)params[0x24 / sizeof(uint32_t)] - 1)
			goto EXIT_E4F;
		node->_86B4B0(5);
		Trig86A340(ElemAt(params[0x1C / sizeof(uint32_t)], slotAt(slotOffset), list65),
		           0x1FB, nullptr);
		goto GATE1;

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		++slotAt(slotOffset);
	SHARED_C4:
		if (slotAt(slotOffset) > (int32_t)params[0x24 / sizeof(uint32_t)] - 1)
			goto EXIT_E4F;
		node->_86B4B0(5);
		Trig86A340(ElemAt(params[0x1C / sizeof(uint32_t)], slotAt(slotOffset), list65),
		           0x1FB, nullptr);
		goto GATE2;

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		++slotAt(slotOffset);
	FIND_LOOP:
		if (slotAt(slotOffset) >= (int32_t)params[0x3C / sizeof(uint32_t)])
			goto EXIT_E4F;
		{
			const uint32_t slot1Word = (uint32_t)slotAt(slotOffset + 1);
			const int32_t elemSize216 = ListElemSize(list216);
			const uint32_t word8 = slot1Word
				? *(const uint32_t*)(uintptr_t)(slot1Word + 8) : 0;
			const int32_t quotient = elemSize216 != 0
				? (int32_t)word8 / elemSize216 : 0x7FFFFFFF;
			if (quotient >= (int32_t)params[0x24 / sizeof(uint32_t)])
				goto EXIT_E4F;
			int randBuf[2] = {0, (int)params[0x24 / sizeof(uint32_t)]};
			if (tBuiltin)
				tBuiltin->Rand_integer(randBuf);
			slotAt(slotOffset + 2) = randBuf[0];
			int op7Buf[3] = {0, slotAt(slotOffset + 2), (int)(uintptr_t)&slotAt(slotOffset + 1)};
			op7Buf[0] = (int)(uintptr_t)&op7Buf[0]; // repo op7 writes result through p[0]
			if (list216)
				list216->PerformOperation(7, op7Buf);
			if (op7Buf[0] != -1)
				goto FIND_LOOP;
			int op9Buf[2] = { slotAt(slotOffset + 2), (int)(uintptr_t)&slotAt(slotOffset + 1) };
			if (list216)
				list216->PerformOperation(9, op9Buf);
			node->_86B4B0(5);
			int32_t prop5BE = 0;
			{
				Node* const obj = ElemAt(params[0x1C / sizeof(uint32_t)],
				                         slotAt(slotOffset + 2), list65);
				if (obj)
					obj->GetScriptEntityPropertyValue(0x5BE, (uint8_t*)&prop5BE);
			}
			if (prop5BE != 0)
				goto FIND_LOOP;
			node->_86B4B0(5);
			Trig86A340(ElemAt(params[0x1C / sizeof(uint32_t)],
			                  slotAt(slotOffset + 2), list65), 0x1FB, nullptr);
			goto GATE3;
		}

	EXIT_E4F:
		if (params[0x40 / sizeof(uint32_t)] != 0 &&
		    *reinterpret_cast<const float*>(&params[0x44 / sizeof(uint32_t)]) > 0.0f)
		{
			node->_86B4B0(0x19);
			params[0x6C / sizeof(uint32_t)] = 1;
			thread->GetCurrentStackElement()->m_Current = 4;
			thread->SetSleepTime(
				*reinterpret_cast<const float*>(&params[0x44 / sizeof(uint32_t)]), false);
			return;
		}
		goto SLEEP_BLOCK;

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x19);
		params[0x6C / sizeof(uint32_t)] = 0;

	SLEEP_BLOCK:
		node->_86B4B0(0x11);
		{
			const bool has40 = params[0x40 / sizeof(uint32_t)] != 0;
			params[0x4C / sizeof(uint32_t)] = 0;
			if (!has40)
			{
				slotAt(slotOffset) = 0;
				goto CASE9_BODY;
			}
		}
		if (params[0x68 / sizeof(uint32_t)] == 0)
			goto CASE67_BODY;
		thread->GetCurrentStackElement()->m_Current = 6;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	CASE67_BODY:
		slotAt(slotOffset) = 0;
		goto CASE8_BODY;

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		++slotAt(slotOffset);
	CASE8_BODY:
		if (slotAt(slotOffset) > (int32_t)params[0x20 / sizeof(uint32_t)] - 1)
		{
			node->_86B4B0(0x12);
			params[0x50 / sizeof(uint32_t)] = 0;
			popExit();
			return;
		}
		node->_86B4B0(4);
		{
			Node* const obj = ElemAt(params[0x18 / sizeof(uint32_t)],
			                         slotAt(slotOffset), list65);
			uint32_t prop835 = 0;
			if (obj)
				obj->GetScriptEntityPropertyValue(0x835, (uint8_t*)&prop835);
			if (prop835 == 1)
			{
				node->_86B4B0(4);
				int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0x160)};
				if (obj)
					((Entity*)obj)->HasPropertyId(hasBuf);
				if (hasBuf[0] == 0)
				{
					++slotAt(slotOffset);
					goto CASE8_BODY;
				}
			}
		}
		node->_86B4B0(4);
		Trig86A340(ElemAt(params[0x18 / sizeof(uint32_t)], slotAt(slotOffset), list65),
		           0x13E, nullptr);
		goto GATE8;

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		++slotAt(slotOffset);
	CASE9_BODY:
		if (slotAt(slotOffset) > (int32_t)params[0x20 / sizeof(uint32_t)] - 1)
			goto CASE9_EXIT;
		node->_86B4B0(4);
		Trig86A340(ElemAt(params[0x18 / sizeof(uint32_t)], slotAt(slotOffset), list65),
		           0x218, nullptr);
		goto GATE9;

	CASE9_EXIT:
		node->_86B4B0(0x19);
		params[0x6C / sizeof(uint32_t)] = 1;
		node->_86B4B0(0x11);
		params[0x4C / sizeof(uint32_t)] = 0;
		thread->StoreMethodInformation(&Handler_7FCB60, -1, &Handler_7FC6F0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[284]);

	GATE10:
		{
			const int r = gate(10);
			if (r == 1)
				return;
		}
		popExit();
	}

	//  Purpose: self-store local proc @0x7FC6F0 (AddLocal;
	//  transition target of Handler_7FCB60's exit block):
	//  2-state machine. State 0 stores method information
	//  pairing this handler -> null on the stack node with a
	//  null baked dummy (@0x48CDF0, field_4 = -1) and falls
	//  into the state-1 gate; state 1 gates pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; 1 returns cleanly). Every other
	//  path pops the callstack (@0x48E470).
	static void Handler_7FC6F0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->StoreMethodInformation(&Handler_7FC6F0, -1, nullptr,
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

	//  Purpose: paired state for method 0x13A (@0x7FCAB0,
	//  objdump): runs Helper_7FC750(thread, &tmp) (the native
	//  out slot aliases the thread argument slot; the port
	//  uses a local), then tail decrease (@0x48CD50).
	static void State_7FCAB0(ScriptThread* thread, void*)
	{
		int tmp = 0;
		Helper_7FC750(thread, &tmp);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7FCAD0,
	//  objdump): clears params+0x28 (journal 8) then
	//  params+0x08 (journal 0) through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode, writing each pair[0] back; a saved
	//  callstack ref after the first clear bails to the tail
	//  decrease (@0x48CD50).
	static void State_7FCAD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		uint32_t pair[2] = {0, params[0x28 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(8);
		params[0x28 / sizeof(uint32_t)] = pair[0];
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		uint32_t pair2[2] = {0, params[0x08 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair2);
		node->_86B4B0(0);
		params[0x08 / sizeof(uint32_t)] = pair2[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x7FD400,
	//  objdump): runs Helper_7FD190 into a temp and polls
	//  IsDisabled (@0x88C8D0); when the temp is nonzero,
	//  params+0x50 is zero, not disabled and params+0x4C is
	//  zero, stores method information pairing Handler_7FC9E0
	//  -> Handler_7FCB60 on this node with
	//  GlobalScriptsArray[284] (@0xA3BC14) via @0x48CE10
	//  (field_4 = 0) and decreases; when params+0x4C is nonzero
	//  (same other gates), journals 0x14 and sets params+0x58 =
	//  1; tail decrease (@0x48CD50).
	static void State_7FD400(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7FD190(thread, &tmp);
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		if (tmp != 0 && node && node->m_Parameters &&
		    node->m_Parameters[0x50 / sizeof(uint32_t)] == 0 && !disabled)
		{
			uint32_t* const params = node->m_Parameters;
			if (params[0x4C / sizeof(uint32_t)] == 0)
			{
				thread->StoreMethodInformation(&Handler_7FC9E0, 0, &Handler_7FCB60,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[284]);
			}
			else
			{
				node->_86B4B0(0x14);
				params[0x58 / sizeof(uint32_t)] = 1;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19F (@0x7FDD00,
	//  objdump): journals 0 on this node, stores ArgWord(args)
	//  into params+0x08 (journal 1), stores 5 into params+0x0C
	//  (journal 0x1A), sets params+0x70 = 1; when args word 1
	//  equals 0xD, journals 1 and stores 0xD into params+0x0C.
	//  Polls IsDisabled (@0x88C8D0); when not disabled, runs
	//  Helper_7FD590 over params+0x4C; tail decrease
	//  (@0x48CD50).
	static void State_7FDD00(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0);
			params[0x08 / sizeof(uint32_t)] = ArgWord(args);
			node->_86B4B0(1);
			params[0x0C / sizeof(uint32_t)] = 5;
			node->_86B4B0(0x1A);
			params[0x70 / sizeof(uint32_t)] = 1;
			if (args && ((const uint32_t*)args)[1] == 0xD)
			{
				node->_86B4B0(1);
				params[0x0C / sizeof(uint32_t)] = 0xD;
			}
			bool disabled = false;
			node->IsDisabled(&disabled);
			if (!disabled)
			{
				int tmp = (int)params[0x4C / sizeof(uint32_t)];
				Helper_7FD590(thread, &tmp);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7FCAA0,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	//  Verified faithful: native @0x7fcaa0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7FCAA0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1EB (@0x7FD490,
	//  objdump): runs Helper_7FD300(thread, 0), then tail
	//  decrease (@0x48CD50).
	static void State_7FD490(ScriptThread* thread, void*)
	{
		Helper_7FD300(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x204 (@0x7FDB70,
	//  objdump): journals 0x16 on this node, zeroes params+0x60
	//  (journal 0), stores ArgWord(args) into params+0x08,
	//  journals 1, stores 1 into params+0x0C (journal 0x1A),
	//  sets params+0x70 = 1, polls IsDisabled (@0x88C8D0); when
	//  not disabled, runs Helper_7FD590 over params+0x4C; tail
	//  decrease (@0x48CD50).
	static void State_7FDB70(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0x16);
			params[0x60 / sizeof(uint32_t)] = 0;
			node->_86B4B0(0);
			params[0x08 / sizeof(uint32_t)] = ArgWord(args);
			node->_86B4B0(1);
			params[0x0C / sizeof(uint32_t)] = 1;
			node->_86B4B0(0x1A);
			params[0x70 / sizeof(uint32_t)] = 1;
			bool disabled = false;
			node->IsDisabled(&disabled);
			if (!disabled)
			{
				int tmp = (int)params[0x4C / sizeof(uint32_t)];
				Helper_7FD590(thread, &tmp);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x205 (@0x7FDDA0,
	//  objdump): when params+0x10 is nonzero, tail decrease
	//  only. Otherwise journals 0 on this node, stores
	//  ArgWord(args) into params+0x08 (journal 8), stores args
	//  word 1 into params+0x28, journals 1, stores 0xB into
	//  params+0x0C (journal 0x1A), sets params+0x70 = 1, polls
	//  IsDisabled (@0x88C8D0); when not disabled, runs
	//  Helper_7FD590 over params+0x4C; tail decrease
	//  (@0x48CD50).
	static void State_7FDDA0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x10 / sizeof(uint32_t)] == 0)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0);
			params[0x08 / sizeof(uint32_t)] = ArgWord(args);
			node->_86B4B0(8);
			params[0x28 / sizeof(uint32_t)] = args ? ((const uint32_t*)args)[1] : 0;
			node->_86B4B0(1);
			params[0x0C / sizeof(uint32_t)] = 0xB;
			node->_86B4B0(0x1A);
			params[0x70 / sizeof(uint32_t)] = 1;
			bool disabled = false;
			node->IsDisabled(&disabled);
			if (!disabled)
			{
				int tmp = (int)params[0x4C / sizeof(uint32_t)];
				Helper_7FD590(thread, &tmp);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x20A (@@0x7FDC00, objdump):
	//  journals _86B4B0(0) on this node, stores ArgWord(args)
	//  into params+0x08, journals _86B4B0(1), stores 0 into
	//  params+0x0C (journal 0x1A), sets params+0x70 = 1, polls
	//  IsDisabled (@0x88C8D0) on this node; when not disabled,
	//  runs Helper_7FD590 over params+0x4C; tail decrease
	//  (@0x48CD50).
	static void State_7FDC00(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0);
			params[0x08 / sizeof(uint32_t)] = ArgWord(args);
			node->_86B4B0(1);
			params[0x0C / sizeof(uint32_t)] = 0;
			node->_86B4B0(0x1A);
			params[0x70 / sizeof(uint32_t)] = 1;
			bool disabled = false;
			node->IsDisabled(&disabled);
			if (!disabled)
			{
				int tmp = (int)params[0x4C / sizeof(uint32_t)];
				Helper_7FD590(thread, &tmp);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x20B (@@0x7FDC80, objdump):
	//  journals _86B4B0(0) on this node, stores ArgWord(args)
	//  into params+0x08, journals _86B4B0(1), stores 2 into
	//  params+0x0C (journal 0x1A), sets params+0x70 = 1, polls
	//  IsDisabled (@0x88C8D0) on this node; when not disabled,
	//  runs Helper_7FD590 over params+0x4C; tail decrease
	//  (@0x48CD50).
	static void State_7FDC80(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0);
			params[0x08 / sizeof(uint32_t)] = ArgWord(args);
			node->_86B4B0(1);
			params[0x0C / sizeof(uint32_t)] = 2;
			node->_86B4B0(0x1A);
			params[0x70 / sizeof(uint32_t)] = 1;
			bool disabled = false;
			node->IsDisabled(&disabled);
			if (!disabled)
			{
				int tmp = (int)params[0x4C / sizeof(uint32_t)];
				Helper_7FD590(thread, &tmp);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x20C (@0x7FDE40,
	//  objdump): journals 0 on this node, stores ArgWord(args)
	//  into params+0x08 (journal 8), stores args word 1 into
	//  params+0x28, journals 1, stores 0xC into params+0x0C
	//  (journal 0x1A), sets params+0x70 = 1, polls IsDisabled
	//  (@0x88C8D0); when not disabled, runs Helper_7FD590 over
	//  params+0x4C; tail decrease (@0x48CD50).
	static void State_7FDE40(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0);
			params[0x08 / sizeof(uint32_t)] = ArgWord(args);
			node->_86B4B0(8);
			params[0x28 / sizeof(uint32_t)] = args ? ((const uint32_t*)args)[1] : 0;
			node->_86B4B0(1);
			params[0x0C / sizeof(uint32_t)] = 0xC;
			node->_86B4B0(0x1A);
			params[0x70 / sizeof(uint32_t)] = 1;
			bool disabled = false;
			node->IsDisabled(&disabled);
			if (!disabled)
			{
				int tmp = (int)params[0x4C / sizeof(uint32_t)];
				Helper_7FD590(thread, &tmp);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x217 (@0x7FD560,
	//  objdump): stores method information pairing
	//  Handler_7FC9E0 -> Handler_7FCB60 on this node with
	//  GlobalScriptsArray[284] (@0xA3BC14) via the @0x48CE10
	//  wrapper (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7FD560(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7FC9E0, 0, &Handler_7FCB60,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[284]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x219 (@0x7FD4B0,
	//  objdump): journals 0 on this node, stores ArgWord(args)
	//  into params+0x08 (journal 1), stores args word 1 into
	//  params+0x0C, runs Helper_7FD190 under this node and
	//  polls IsDisabled; when the result is nonzero,
	//  params+0x50 is zero, not disabled and params+0x4C is
	//  zero, stores method information pairing Handler_7FC9E0
	//  -> Handler_7FCB60 on this node with
	//  GlobalScriptsArray[284] (@0x48CE10, field_4 = 0);
	//  when params+0x4C is nonzero (same other gates),
	//  journals 0x14 and sets params+0x58 = 1; tail decrease
	//  (@0x48CD50) on every path.
	static void State_7FD4B0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		bool disabled = false;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0);
			params[0x08 / sizeof(uint32_t)] = ArgWord(args);
			node->_86B4B0(1);
			params[0x0C / sizeof(uint32_t)] = args ? ((const uint32_t*)args)[1] : 0;
			Helper_7FD190(thread, &tmp);
			node->IsDisabled(&disabled);
			if (tmp != 0 && params[0x50 / sizeof(uint32_t)] == 0 && !disabled)
			{
				if (params[0x4C / sizeof(uint32_t)] == 0)
				{
					thread->StoreMethodInformation(&Handler_7FC9E0, 0, &Handler_7FCB60,
					                               node,
					                               (Scriptbaked*)GlobalScriptsArray[284]);
				}
				else
				{
					node->_86B4B0(0x14);
					params[0x58 / sizeof(uint32_t)] = 1;
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x21A (@@0x7FDAF0, objdump):
	//  journals _86B4B0(0) on this node, stores ArgWord(args)
	//  into params+0x08, journals _86B4B0(1), stores 4 into
	//  params+0x0C (journal 0x1A), sets params+0x70 = 1, polls
	//  IsDisabled (@0x88C8D0) on this node; when not disabled,
	//  runs Helper_7FD590 over params+0x4C; tail decrease
	//  (@0x48CD50).
	static void State_7FDAF0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0);
			params[0x08 / sizeof(uint32_t)] = ArgWord(args);
			node->_86B4B0(1);
			params[0x0C / sizeof(uint32_t)] = 4;
			node->_86B4B0(0x1A);
			params[0x70 / sizeof(uint32_t)] = 1;
			bool disabled = false;
			node->IsDisabled(&disabled);
			if (!disabled)
			{
				int tmp = (int)params[0x4C / sizeof(uint32_t)];
				Helper_7FD590(thread, &tmp);
			}
		}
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
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (camera_basic_ai PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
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
		// Repo ListStorage is a std::vector<char>: the native raw chain
		// *(*(listWord+4)+4) reads vector internals as pointers and
		// segfaults (crash in Helper_7FD190 during Loop5's 0x161 walk).
		// Use the ListElemPtrOf idiom (master_control_trigger_ctrl).
		if (!listWord || !listType || index < 0 || listWord < 0x1000000)
			return nullptr;
		const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
		if (scale <= 0)
			return nullptr;
		const size_t strideBytes = (size_t)scale * sizeof(uint32_t);
		auto* list = reinterpret_cast<std::vector<char>*>((uintptr_t)listWord);
		if (((size_t)index + 1) * strideBytes > list->size())
			return nullptr;
		return reinterpret_cast<Node*>(*(const uint32_t*)(uintptr_t)(
			list->data() + (size_t)index * strideBytes));
	}

	//  Purpose: element-size word of a list type ([type+0x24],
	//  signed); zero when the type is missing (port guard).
	static int32_t ListElemSize(DataType* listType)
	{
		return listType ? *(const int32_t*)((const char*)listType + 0x24) : 0;
	}

	//  Purpose: root-resolve helper @0x7FC750 (cdecl (thread,
	//  &out); called by State_7FCAB0): journals 0x18/4 on this
	//  node (zeroing params+0x68 first), runs list(entity) op3
	//  (GlobalScriptsArray[65]) over {0, params+0x18} and
	//  {0, params+0x1C} (results discarded), journals 5 between.
	//  A zero node+0x44 word writes *out = 0 and returns.
	//  Otherwise walks the node+0x44 chain ([next+0x34] links):
	//  HasPropertyId (@0x86A130) with CacheScriptNode
	//  params+0xD4 gates the per-link polls of property 1
	//  (@0x869E80) on the link node: 1 (or a repeat 3) joins the
	//  "advance" path (journal 4, list op9 push {link,
	//  params+0x18}, HasPropertyId with Cache params+0x148,
	//  property 2 poll zero and property 0x835 == 2 then journal
	//  0x15 and params+0x5C = 1); a third-poll 4 joins the same
	//  advance path; a fourth poll of 0 or 2 journals 5 and
	//  list-op9-pushes {link, params+0x1C}; anything else skips
	//  to the next link. Tail: journals 4/6, stores
	//  [params+0x18 object +8] / elemSize65 into params+0x20
	//  (journal 5), [params+0x1C object +8] / elemSize65 into
	//  params+0x24 (journal 7); when params+0x30 == 2 and
	//  (int)params+0x34(float) > params+0x20, writes *out = 0;
	//  else journals 9, stores CacheScriptNode params+0x268
	//  into params+0x2C and writes *out = (word != 0).
	//  Null/elemSize guards are port-side.
	static void Helper_7FC750(ScriptThread* thread, int* out)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		node->_86B4B0(0x18);
		params[0x68 / sizeof(uint32_t)] = 0;
		node->_86B4B0(4);
		{
			// Repo op3 convention: pp[0] = &listWord (native passes
			// {0, listWord} inline; dereferencing p[0]=0 crashed).
			int* pp[1] = {(int*)&params[0x18 / sizeof(uint32_t)]};
			if (list65)
				list65->PerformOperation(3, pp);
		}
		node->_86B4B0(5);
		{
			int* pp[1] = {(int*)&params[0x1C / sizeof(uint32_t)]};
			if (list65)
				list65->PerformOperation(3, pp);
		}

		uint32_t link = *(const uint32_t*)((const char*)node + 0x44);
		if (link == 0)
		{
			*out = 0;
			return;
		}

		for (;;)
		{
			Node* const linkNode = (Node*)(uintptr_t)link;
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xD4)};
			if (linkNode)
				((Entity*)linkNode)->HasPropertyId(hasBuf);
			if (hasBuf[0] != 0)
			{
				uint32_t poll = 0;
				PollWord_869E80(linkNode, 1, poll);
				bool advanced = false;
				if (poll == 1)
				{
					advanced = true;
				}
				else
				{
					PollWord_869E80(linkNode, 1, poll);
					if (poll == 3)
					{
						advanced = true;
					}
					else
					{
						uint32_t poll2 = 0;
						PollWord_869E80(linkNode, 1, poll2);
						if (poll2 == 4)
						{
							advanced = true;
						}
						else
						{
							PollWord_869E80(linkNode, 1, poll2);
							if (poll2 == 0 || poll2 == 2)
							{
								node->_86B4B0(5);
								// Repo op9: p[1] = &listWord (see op3 note).
								int buf9[2] = { (int)(uintptr_t)linkNode,
								                (int)(uintptr_t)&params[0x1C / sizeof(uint32_t)] };
								if (list65)
									list65->PerformOperation(9, buf9);
							}
						}
					}
				}
				if (advanced)
				{
					node->_86B4B0(4);
					int buf9[2] = { (int)(uintptr_t)linkNode,
					                (int)(uintptr_t)&params[0x18 / sizeof(uint32_t)] };
					if (list65)
						list65->PerformOperation(9, buf9);
					int hasBuf2[2] = {0, (int)ParamWord(CacheScriptNode, 0x148)};
					if (linkNode)
						((Entity*)linkNode)->HasPropertyId(hasBuf2);
					if (hasBuf2[0] != 0)
					{
						uint32_t pollB = 0;
						PollWord_869E80(linkNode, 2, pollB);
						if (pollB == 0)
						{
							uint32_t prop835 = 0;
							if (linkNode)
								linkNode->GetScriptEntityPropertyValue(0x835, (uint8_t*)&prop835);
							if (prop835 == 2)
							{
								node->_86B4B0(0x15);
								params[0x5C / sizeof(uint32_t)] = 1;
							}
						}
					}
				}
			}
			link = *(const uint32_t*)(uintptr_t)(link + 0x34);
			if (link == 0)
				break;
		}

		node->_86B4B0(4);
		node->_86B4B0(6);
		const int32_t elemSize = ListElemSize(list65);
		auto listCount = [&](uint32_t listObj) -> int32_t
		{
			// Native [listObj+8] is the word count; repo ListStorage is
			// a vector<char> (word at +8 is _M_end_of_storage, a pointer).
			if (!listObj || elemSize == 0 || listObj < 0x1000000)
				return 0;
			auto* list = reinterpret_cast<std::vector<char>*>((uintptr_t)listObj);
			return (int32_t)(list->size() / ((size_t)elemSize * sizeof(uint32_t)));
		};
		params[0x20 / sizeof(uint32_t)] = (uint32_t)listCount(params[0x18 / sizeof(uint32_t)]);
		node->_86B4B0(5);
		node->_86B4B0(7);
		params[0x24 / sizeof(uint32_t)] = (uint32_t)listCount(params[0x1C / sizeof(uint32_t)]);
		const float timer = *reinterpret_cast<const float*>(&params[0x34 / sizeof(uint32_t)]);
		if (params[0x30 / sizeof(uint32_t)] == 2 &&
		    (int32_t)timer > (int32_t)params[0x20 / sizeof(uint32_t)])
		{
			*out = 0;
			return;
		}
		node->_86B4B0(9);
		const uint32_t cache268 = ParamWord(CacheScriptNode, 0x268);
		params[0x2C / sizeof(uint32_t)] = cache268;
		*out = cache268 != 0 ? 1 : 0;
	}

	//  Purpose: root-mode resolve helper @0x7FD190 (cdecl
	//  (thread, &out); called by states 0x7FD400/0x7FD4B0 and
	//  Helper_7FD590's second phase): journals 0x13, zeroes
	//  params+0x54, then counts chain elements (params+0x20
	//  entries of the params+0x18 list chain) whose script
	//  property 0x833 (@0x86A6A0) is nonzero (journal 4 per
	//  element, journal 0x13 per hit) into params+0x54. Mode
	//  params+0x30: 2 writes *out = (count >= (int)params+0x34
	//  float); 0 writes *out = 1 when every element's 0x833 is
	//  nonzero (journal 4 per element), else 0; 1 writes
	//  *out = 1 at the first nonzero 0x833, else 0; any other
	//  mode writes *out = 0. Null guards are port-side.
	static void Helper_7FD190(ScriptThread* thread, int* out)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		node->_86B4B0(0x13);
		params[0x54 / sizeof(uint32_t)] = 0;

		auto prop833 = [&](int index) -> uint32_t
		{
			Node* const obj = ElemAt(params[0x18 / sizeof(uint32_t)], index, list65);
			uint32_t value = 0;
			if (obj)
				obj->GetScriptEntityPropertyValue(0x833, (uint8_t*)&value);
			return value;
		};

		const int32_t count = (int32_t)params[0x20 / sizeof(uint32_t)];
		for (int i = 0; i < count; ++i)
		{
			node->_86B4B0(4);
			if (prop833(i) != 0)
			{
				node->_86B4B0(0x13);
				++params[0x54 / sizeof(uint32_t)];
			}
		}

		const uint32_t mode = params[0x30 / sizeof(uint32_t)];
		if (mode == 2)
		{
			const float limit = *reinterpret_cast<const float*>(&params[0x34 / sizeof(uint32_t)]);
			*out = (int32_t)params[0x54 / sizeof(uint32_t)] >= (int32_t)limit ? 1 : 0;
			return;
		}
		if (mode == 0)
		{
			for (int i = 0; i < count; ++i)
			{
				node->_86B4B0(4);
				if (prop833(i) == 0)
				{
					*out = 0;
					return;
				}
			}
			*out = 1;
			return;
		}
		if (mode == 1)
		{
			for (int i = 0; i < count; ++i)
			{
				node->_86B4B0(4);
				if (prop833(i) != 0)
				{
					*out = 1;
					return;
				}
			}
		}
		*out = 0;
	}

	//  Purpose: root sweep helper @0x7FD300 (cdecl (thread, 0);
	//  called by State_7FD490): walks the params+0x20 entries of
	//  the params+0x18 list chain (journal 4 per element). An
	//  element whose property 0x835 (@0x86A6A0) is 1 and whose
	//  HasPropertyId (@0x86A130) for CacheScriptNode
	//  params+0x160 is nonzero is skipped; every other element
	//  gets global script 0x13E (@0x86A340, null args) and a
	//  saved callstack ref bails out immediately (tail journals
	//  skipped). Tail: journal 0x12, params+0x50 = 0. Null
	//  guards are port-side.
	static void Helper_7FD300(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		const int32_t count = (int32_t)params[0x20 / sizeof(uint32_t)];
		for (int i = 0; i < count; ++i)
		{
			node->_86B4B0(4);
			Node* const obj = ElemAt(params[0x18 / sizeof(uint32_t)], i, list65);
			uint32_t prop835 = 0;
			if (obj)
				obj->GetScriptEntityPropertyValue(0x835, (uint8_t*)&prop835);
			if (prop835 == 1)
			{
				node->_86B4B0(4);
				int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0x160)};
				if (obj)
					((Entity*)obj)->HasPropertyId(hasBuf);
				if (hasBuf[0] != 0)
					continue;
			}
			node->_86B4B0(4);
			Trig86A340(obj, 0x13E, nullptr);
			if (thread && thread->HasCallStackRef())
				return;
		}
		node->_86B4B0(0x12);
		params[0x50 / sizeof(uint32_t)] = 0;
	}

	//  Purpose: root dispatch helper @0x7FD590 (cdecl (thread,
	//  &word); called by the mode states with word =
	//  params+0x4C): journals 0x14, zeroes params+0x58; a zero
	//  word journals 0x11 and sets params+0x4C = 1. Per chain
	//  element (params+0x20 entries of the params+0x18 chain,
	//  journal 4 each): poll property 1 (@0x869E80) must equal
	//  params+0x70. Property 0x833 == 1 goes to the mode gate
	//  (params+0x0C zero or 0xC, then 0x835 == 1 triggers global
	//  script 0x13E). Otherwise sets property 0x834 =
	//  params+0x0C and 0x5BF = params+0x08 (CallPropertySetter
	//  @0x86A6C0, journal 4 before each), then by mode
	//  params+0x0C: 0xB (0x835 == 0xB sets 0x824 = params+0x28
	//  and triggers 0x215 with {params+0x08, params+0x28,
	//  params+0x0C}, then the shared 0x835 == 1 gate triggers
	//  0x216 with {params+0x08, params+0x0C}); 0xC (0x835 ==
	//  0xC sets 0x824 and triggers 0x215 the same way, then the
	//  shared zero gate triggers 0x216); other (0x835 equal to
	//  the mode triggers 0x216). The shared zero gate is
	//  0x835 == 0 triggering 0x216. Every trigger checks the
	//  saved callstack ref and returns on bail. Tail: runs
	//  Helper_7FD190; a zero result sweeps elements with
	//  0x835 == 2 triggering 0x13E (bail on saved ref); a zero
	//  input word then journals 0x11, zeroes params+0x4C and,
	//  when params+0x58 was set, triggers global script 0x217
	//  on this node. Null guards are port-side.
	static void Helper_7FD590(ScriptThread* thread, int* valueSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !valueSlot)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		auto elemAt = [&](int index) -> Node*
		{
			return ElemAt(params[0x18 / sizeof(uint32_t)], index, list65);
		};
		auto prop835 = [&](Node* obj) -> uint32_t
		{
			uint32_t value = 0;
			if (obj)
				obj->GetScriptEntityPropertyValue(0x835, (uint8_t*)&value);
			return value;
		};

		node->_86B4B0(0x14);
		params[0x58 / sizeof(uint32_t)] = 0;
		if (*valueSlot == 0)
		{
			node->_86B4B0(0x11);
			params[0x4C / sizeof(uint32_t)] = 1;
		}

		const int32_t count = (int32_t)params[0x20 / sizeof(uint32_t)];
		for (int i = 0; i < count; ++i)
		{
			node->_86B4B0(4);
			Node* const obj = elemAt(i);
			uint32_t poll1 = 0;
			PollWord_869E80(obj, 1, poll1);
			if (poll1 != params[0x70 / sizeof(uint32_t)])
				continue;
			node->_86B4B0(4);
			uint32_t prop833 = 0;
			if (obj)
				obj->GetScriptEntityPropertyValue(0x833, (uint8_t*)&prop833);
			if (prop833 == 1)
			{
				//  Phase D (native @0x7FD991).
				if (params[0x0C / sizeof(uint32_t)] != 0 &&
				    params[0x0C / sizeof(uint32_t)] != 0xC)
					continue;
				node->_86B4B0(4);
				if (prop835(obj) != 1)
					continue;
				node->_86B4B0(4);
				Trig86A340(obj, 0x13E, nullptr);
				if (thread->HasCallStackRef())
					return;
				continue;
			}
			node->_86B4B0(4);
			{
				uint32_t value = params[0x0C / sizeof(uint32_t)];
				if (obj)
					obj->CallPropertySetter(0x834, &value);
			}
			node->_86B4B0(4);
			{
				uint32_t value = params[0x08 / sizeof(uint32_t)];
				if (obj)
					obj->CallPropertySetter(0x5BF, &value);
			}
			if (params[0x0C / sizeof(uint32_t)] == 0xB)
			{
				//  Phase B11/B2 (native @0x7FD85F/@0x7FD91D).
				node->_86B4B0(4);
				if (prop835(obj) == 0xB)
				{
					node->_86B4B0(4);
					uint32_t value28 = params[0x28 / sizeof(uint32_t)];
					if (obj)
						obj->CallPropertySetter(0x824, &value28);
					node->_86B4B0(4);
					int buf[3] = { (int)params[0x08 / sizeof(uint32_t)],
					               (int)params[0x28 / sizeof(uint32_t)],
					               (int)params[0x0C / sizeof(uint32_t)] };
					Trig86A340(obj, 0x215, buf);
					if (thread->HasCallStackRef())
						return;
				}
				node->_86B4B0(4);
				if (prop835(obj) != 1)
					continue;
				node->_86B4B0(4);
				{
					int buf[2] = { (int)params[0x08 / sizeof(uint32_t)],
					               (int)params[0x0C / sizeof(uint32_t)] };
					Trig86A340(obj, 0x216, buf);
				}
				if (thread->HasCallStackRef())
					return;
				continue;
			}
			if (params[0x0C / sizeof(uint32_t)] == 0xC)
			{
				//  Phase C12 (native @0x7FD741).
				node->_86B4B0(4);
				if (prop835(obj) == 0xC)
				{
					node->_86B4B0(4);
					uint32_t value28 = params[0x28 / sizeof(uint32_t)];
					if (obj)
						obj->CallPropertySetter(0x824, &value28);
					node->_86B4B0(4);
					int buf[3] = { (int)params[0x08 / sizeof(uint32_t)],
					               (int)params[0x28 / sizeof(uint32_t)],
					               (int)params[0x0C / sizeof(uint32_t)] };
					Trig86A340(obj, 0x215, buf);
					if (thread->HasCallStackRef())
						return;
				}
				goto PHASE_E;
			}
			node->_86B4B0(4);
			if (params[0x0C / sizeof(uint32_t)] == prop835(obj))
			{
				node->_86B4B0(4);
				int buf[2] = { (int)params[0x08 / sizeof(uint32_t)],
				               (int)params[0x0C / sizeof(uint32_t)] };
				Trig86A340(obj, 0x216, buf);
				if (thread->HasCallStackRef())
					return;
			}
			continue;

		PHASE_E:
			//  Shared zero gate (native @0x7FD7FD).
			node->_86B4B0(4);
			if (prop835(obj) != 0)
				continue;
			node->_86B4B0(4);
			{
				int buf[2] = { (int)params[0x08 / sizeof(uint32_t)],
				               (int)params[0x0C / sizeof(uint32_t)] };
				Trig86A340(obj, 0x216, buf);
			}
			if (thread->HasCallStackRef())
				return;
		}

		int resolve = 0;
		Helper_7FD190(thread, &resolve);
		if (resolve == 0)
		{
			const int32_t count2 = (int32_t)params[0x20 / sizeof(uint32_t)];
			for (int i = 0; i < count2; ++i)
			{
				node->_86B4B0(4);
				Node* const obj = elemAt(i);
				if (prop835(obj) != 2)
					continue;
				node->_86B4B0(4);
				Trig86A340(obj, 0x13E, nullptr);
				if (thread->HasCallStackRef())
					return;
			}
		}
		if (*valueSlot == 0)
		{
			node->_86B4B0(0x11);
			const bool had58 = params[0x58 / sizeof(uint32_t)] != 0;
			params[0x4C / sizeof(uint32_t)] = 0;
			if (had58)
				Trig86A340(node, 0x217, nullptr);
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Root", "Node", false, true);

		//  *(inst+0x60) = 0x7FC9E0 (native ctor).
		inst->SetField60(&Handler_7FC9E0);

		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x7fd, nullptr, 0);
		inst->AddMember(0x6a8, (char*)"false", 0);
		inst->AddMember(0x6a9, (char*)"false", 0);
		inst->AddMember(0x821, nullptr, 0);
		inst->AddMember(0x5b8, nullptr, 0);
		inst->AddMember(0x822, nullptr, 0);
		inst->AddMember(0x823, nullptr, 0);
		inst->AddMember(0x824, nullptr, 0);
		inst->AddMember(0x5bd, nullptr, 0);
		inst->AddMember(0x825, nullptr, 0);
		inst->AddMember(0x826, nullptr, 0);
		inst->AddMember(0x827, (char*)"false", 0);
		inst->AddMember(0x828, (char*)"1", 0);
		inst->AddMember(0x5b9, (char*)"false", 0);
		inst->AddMember(0x829, (char*)"0.000000", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0x82a, (char*)"false", 0);
		inst->AddMember(0x82b, (char*)"false", 0);
		inst->AddMember(0x82c, nullptr, 0);
		inst->AddMember(0x82d, (char*)"false", 0);
		inst->AddMember(0x82e, (char*)"false", 0);
		inst->AddMember(0x82f, (char*)"true", 0);
		inst->AddMember(0x830, (char*)"false", 0);
		inst->AddMember(0x831, nullptr, 0);
		inst->AddMember(0x802, nullptr, 0);
		inst->AddMember(0x832, (char*)"1", 0);

		inst->AddMethod(0x13a, &Handler_7FC9E0, &State_7FCAB0);
		inst->AddMethod(0x13c, &Handler_7FC9E0, &State_7FCAD0);
		inst->AddMethod(0x161, &Handler_7FC9E0, &State_7FD400);
		inst->AddMethod(0x19f, &Handler_7FC9E0, &State_7FDD00);
		inst->AddMethod(0x1e7, &Handler_7FC9E0, &State_7FCAA0);
		inst->AddMethod(0x1eb, &Handler_7FC9E0, &State_7FD490);
		inst->AddMethod(0x204, &Handler_7FC9E0, &State_7FDB70);
		inst->AddMethod(0x205, &Handler_7FC9E0, &State_7FDDA0);
		inst->AddMethod(0x20a, &Handler_7FC9E0, &State_7FDC00);
		inst->AddMethod(0x20b, &Handler_7FC9E0, &State_7FDC80);
		inst->AddMethod(0x20c, &Handler_7FC9E0, &State_7FDE40);
		inst->AddMethod(0x217, &Handler_7FC9E0, &State_7FD560);
		inst->AddMethod(0x219, &Handler_7FC9E0, &State_7FD4B0);
		inst->AddMethod(0x21a, &Handler_7FC9E0, &State_7FDAF0);

		inst->AddLocal(&Handler_7FC9E0, nullptr);
		inst->AddLocal(&Handler_7FC9E0, nullptr);
		inst->AddLocal(&Handler_7FC9E0, nullptr);
		inst->AddLocal(&Handler_7FCB60, tINTEGER);
		inst->AddLocal(&Handler_7FCB60, nullptr);
		inst->AddLocal(&Handler_7FCB60, tINTEGER);
		inst->AddLocal(&Handler_7FC6F0, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Root::Create();
