// Trigger_direct script class. Native ctor @0x7FBB20: Scriptbaked
// ctor 0x48A530 ("Trigger_direct", "Node", 0, 1),
// field_60 = 0x7FB2D0, 23 AddMember calls (native order),
// 8 AddMethod calls (push order state, thread, id) and
// 6 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7FB2D0, state 0x7FB350
//   method 0x13c: thread 0x7FB2D0, state 0x7FB6A0
//   method 0x204: thread 0x7FB1E0, state 0x7FB9A0
//   method 0x20a: thread 0x7FB1E0, state 0x7FBA60
//   method 0x20b: thread 0x7FB1E0, state 0x7FBAC0
//   method 0x218: thread 0x7FB1E0, state 0x7FB2A0
//   method 0x21a: thread 0x7FB1E0, state 0x7FBA00
//   method 0x21e: thread 0x7FB950, state 0x7FB980
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x7FB1E0.
class Trigger_direct : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x7FB2D0 when park-shaped,
	//  plus any byte-identical siblings): state 0 falls through,
	//  states 1/2 pop-wait via @48E8F0(2) (-1 pops the callstack,
	//  1 returns), any other state pops the callstack; park
	//  epilogue state=1, sleep flags, scene-time read, sleep-until
	//  -1 (HUD_menues Handler_6D8360 shape, same as
	//  Trigger_Root_Menu::ParkHandler).
	static void ParkHandler(ScriptThread* thread)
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

	//  Purpose: park-variant thread handler @0x7FB2D0 (field_60;
	//  thread handler for methods 0x13A/0x13C, objdump): states
	//  1/2 pop-wait via @0x48E8F0(2) when a saved callstack ref
	//  exists (-1 or any other state subtracts 2 from the state
	//  message count word and pops the callstack, 1 returns);
	//  state 0 adjusts the stack by 2 (@0x48E6A0) into the park
	//  epilogue (state=1, sleep flags, scene-time read,
	//  sleep-until -1). Message-count writes are the port's
	//  DecreaseStateMessageCount twice (native word += 0xFFFE).
	static void Handler_7FB2D0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(2);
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
			thread->DecreaseStateMessageCount();
			thread->DecreaseStateMessageCount();
			thread->PopFromCallstack();
			return;

		default:
			thread->DecreaseStateMessageCount();
			thread->DecreaseStateMessageCount();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: park thread handler and local proc @0x7FB1E0 (methods 0x204, 0x20a, 0x20b, 0x218, 0x21a). Native body is the shared park shape; body in ParkHandler.
	static void Handler_7FB1E0(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: thread handler @0x7FB950 for method 0x21E
	//  (objdump): state 0 adjusts the stack by 1
	//  (AdjustStackSize @0x48E6A0), then decrements the stack
	//  size word ([thread+0x34]) and pops the callstack
	//  (@0x48E470) on every
	//  path.
	static void Handler_7FB950(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		if (thread->GetCurrentStackElement()->m_Current == 0)
			thread->AdjustStackSize(1);
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: local proc @0x7FB7C0 (AddLocal; transition target
	//  of the mode states): 4-state machine on the current stack
	//  element's m_Current (jump table @0x7FB93C), operating on
	//  the thread local slot at the element's parameter offset.
	//  State 0 adjusts the stack by 1 (@0x48E6A0), then polls
	//  HasPropertyId (@0x86A130) on the params+0x58 object with
	//  property id = CacheScriptNode params+0xAC word: a nonzero
	//  result polls script-entity property 0x372 (@0x86A6A0) on
	//  that object, triggers global script 0x21E (@0x86A340)
	//  on the polled object with args {params+0x0C, params+0x54,
	//  this node}, then gates pop(1). State 1 enters at the
	//  pop(1) gate. The shared body: params+0x48 > 0 stores the
	//  CacheScriptNode params+0x268 word into the local slot and,
	//  when nonzero, triggers global script 0x127 on that node
	//  with args {params+0x48}, then gates pop(2); params+0x2C
	//  nonzero pops (decrement + PopFromCallstack @0x48E470);
	//  otherwise stores method information pairing this handler
	//  -> Handler_7FB250 on this node with
	//  GlobalScriptsArray[378] (@0xA3BD8C) via @0x48CDF0
	//  (field_4 = -1) and falls into the state-3 pop(3) gate.
	//  State 2 enters at the pop(2) gate. Gates call
	//  PopFromStackAndSetCurrent(k) (@0x48E8F0) when a saved
	//  callstack ref exists (-1 decrements and pops, 1 returns).
	//  Null guards are port-side.
	static void Handler_7FB7C0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;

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
		{
			thread->AdjustStackSize(1);
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xAC)};
			Entity* const propObj = params
				? (Entity*)(uintptr_t)params[0x58 / sizeof(uint32_t)]
				: nullptr;
			if (propObj)
				propObj->HasPropertyId(hasBuf);
			if (hasBuf[0] != 0 && propObj)
			{
				uint32_t out372 = 0;
				((Node*)propObj)->GetScriptEntityPropertyValue(0x372, (uint8_t*)&out372);
				int trigBuf[3] = {
					params ? (int)params[0x0C / sizeof(uint32_t)] : 0,
					params ? (int)params[0x54 / sizeof(uint32_t)] : 0,
					(int)(uintptr_t)node
				};
				Trig86A340((Node*)(uintptr_t)out372, 0x21E, trigBuf);
				const int r = gate(1);
				if (r == -1)
				{
					popExit();
					return;
				}
				if (r == 1)
					return;
			}
			goto PHASE_B;
		}

		case 1:
		{
			const int r = gate(1);
			if (r == -1)
			{
				popExit();
				return;
			}
			if (r == 1)
				return;
			goto PHASE_B;
		}

		case 2:
		{
			const int r = gate(2);
			if (r == -1)
			{
				popExit();
				return;
			}
			if (r == 1)
				return;
			goto PHASE_C;
		}

		case 3:
			goto POP3_GATE;

		default:
			popExit();
			return;
		}

	PHASE_B:
		if (params && (int32_t)params[0x48 / sizeof(uint32_t)] > 0)
		{
			const uint32_t cache268 = ParamWord(CacheScriptNode, 0x268);
			thread->StackSlotAt(thread->GetCurrentStackElement()->m_ParameterOffset) =
				(int)cache268;
			if (cache268 != 0)
			{
				int trigBuf = (int)params[0x48 / sizeof(uint32_t)];
				Trig86A340((Node*)(uintptr_t)cache268, 0x127, &trigBuf);
				const int r = gate(2);
				if (r == -1)
				{
					popExit();
					return;
				}
				if (r == 1)
					return;
			}
		}

	PHASE_C:
		if (params && params[0x2C / sizeof(uint32_t)] != 0)
		{
			popExit();
			return;
		}
		thread->StoreMethodInformation(&Handler_7FB7C0, -1, &Handler_7FB250,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[378]);

	POP3_GATE:
	{
		const int r = gate(3);
		if (r == -1)
		{
			popExit();
			return;
		}
		if (r == 1)
			return;
	}
		popExit();
	}

	//  Purpose: float-sleep park-variant thread handler @0x7FB250
	//  (AddLocal proc; StoreMethodInformation target of
	//  State_7FB2A0, objdump): states 1/2 pop-wait via
	//  @0x48E8F0(2) when a saved callstack ref exists (-1 pops
	//  the callstack, 1 returns, other falls through to pop);
	//  state 0 sets state=1 and sleeps SetSleepTime(-1.0f,
	//  false) (@0x48F2E0); any other state pops.
	static void Handler_7FB250(ScriptThread* thread)
	{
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
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			break;

		default:
			break;
		}

		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13A (@0x7FB350,
	//  objdump): journals _86B4B0(0) on this node, runs
	//  list(entity) op3 (GlobalScriptsArray[65]) over pair
	//  {CurrentLocalOffset, params+0x08} (result discarded),
	//  journals 0x11, zeroes params+0x4C (journal 0x12), zeroes
	//  params+0x50 (journal 0x13) and params+0x54. When
	//  params+0x0C is zero: journals 5, sets params+0x1C = 1
	//  (journal 7), zeroes params+0x24, stores this node into
	//  thread local slot CurrentLocalOffset, polls HasProperty
	//  (@0x86A0E0) on the node+0x40 object with args
	//  {0, "CollisionFlags"} and, on a nonzero result, polls
	//  script-entity property 0x47 (@0x86A6A0) on it (slot
	//  pre-seeded with the +0x40 word) and calls
	//  CallPropertySetter(0x47, {CommonScriptNode
	//  params+0xC8 | property} as data[0]) on the thread
	//  contents-base object (native buffer slots alias the
	//  argument slot; see the structural note in the comment
	//  at the call). When params+0x30 == 3, three name-resolve
	//  blocks run for params+0x34 (journal 0xB), params+0x38
	//  (journal 0xC) and params+0x3C (journal 0xD): tSTRING op2
	//  over {"", word}; a zero result skips to the next block.
	//  Otherwise GetScene (@0x88C570), journal again,
	//  FindNode_Impl (@0x88EB60) on the contents-base object
	//  with args {0, word}, store the found word into thread
	//  local slot CurrentLocalOffset+1; a saved callstack ref
	//  bails to the tail decrease; a nonzero found word
	//  journals 0 and runs list(entity) op9 over
	//  {found word, params+0x08}. Tail: journal 2, copies
	//  params+0x1C into params+0x10, stores method information
	//  pairing Handler_7FB2D0 -> Handler_7FB1E0 on this node
	//  with GlobalScriptsArray[378] via @0x48CE10 (field_4 =
	//  0); tail decrease (@0x48CD50) on every path. Null guards
	//  and zero-initialized op buffers are port-side
	//  (Trigger_Activate_Camera structural precedent).
	static void State_7FB350(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const contentsObj = (Node*)(uintptr_t)&thread->StackSlotAt(0);

		node->_86B4B0(0);
		{
			int pair[2] = { ScriptThread::CurrentLocalOffset,
			                (int)params[0x08 / sizeof(uint32_t)] };
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
				listType->PerformOperation(3, pair);
		}
		node->_86B4B0(0x11);
		params[0x4C / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x12);
		params[0x50 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x13);
		params[0x54 / sizeof(uint32_t)] = 0;

		if (params[0x0C / sizeof(uint32_t)] == 0)
		{
			node->_86B4B0(5);
			params[0x1C / sizeof(uint32_t)] = 1;
			node->_86B4B0(7);
			params[0x24 / sizeof(uint32_t)] = 0;
			thread->CurrentLocalSlot(0) = (int)(uintptr_t)node;

			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			int hasBuf[2] = {0, (int)(uintptr_t)"CollisionFlags"};
			if (node40)
				((Entity*)node40)->HasProperty(hasBuf);
			if (hasBuf[0] != 0 && node40)
			{
				uint32_t prop47 = *(const uint32_t*)((const char*)node + 0x40);
				node40->GetScriptEntityPropertyValue(0x47, (uint8_t*)&prop47);
				const uint32_t combined = ParamWord(CommonScriptNode, 0xC8) | prop47;
				int setterBuf[2] = { (int)combined, 0 };
				contentsObj->CallPropertySetter(0x47, setterBuf);
			}
		}

		if (params[0x30 / sizeof(uint32_t)] == 3)
		{
			auto resolveBlock = [&](int offset, uint32_t journal) -> bool
			{
				node->_86B4B0(journal);
				int strBuf[3] = {0, (int)(uintptr_t)"", (int)params[offset / sizeof(uint32_t)]};
				if (tSTRING)
					tSTRING->PerformOperation(2, strBuf);
				if (strBuf[0] == 0)
					return false;
				Entity* const scene = node->GetScene();
				node->_86B4B0(journal);
				int findArgs[2] = {0, (int)params[offset / sizeof(uint32_t)]};
				if (scene)
					((Node*)scene)->FindNode_Impl(findArgs);
				thread->CurrentLocalSlot(1) = findArgs[0];
				if (thread->HasCallStackRef())
					return true;
				if (findArgs[0] != 0)
				{
					node->_86B4B0(0);
					int op9Buf[2] = { thread->CurrentLocalSlot(1),
					                  (int)params[0x08 / sizeof(uint32_t)] };
					DataType* const listType = (DataType*)GlobalScriptsArray[65];
					if (listType)
						listType->PerformOperation(9, op9Buf);
				}
				return false;
			};
			if (resolveBlock(0x34, 0xB) || resolveBlock(0x38, 0xC) ||
			    resolveBlock(0x3C, 0xD))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		node->_86B4B0(2);
		params[0x10 / sizeof(uint32_t)] = params[0x1C / sizeof(uint32_t)];
		thread->StoreMethodInformation(&Handler_7FB2D0, 0, &Handler_7FB1E0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[378]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7FB6A0,
	//  objdump): journals _86B4B0(0) on this node, runs
	//  FilterListPairEraseTaggedForUnload (@0x62F310) under
	//  CommonScriptNode over pair {0, params+0x08}, journals
	//  _86B4B0(0) again, deletes the params+0x08 list element
	//  (ListType::Delete @0x8718D0 on GlobalScriptsArray[65]
	//  list(entity) with &params+0x08) and stores pair[0] back
	//  into params+0x08. A saved callstack ref bails to the tail
	//  decrease. Otherwise clears params+0x58 (journal 0x14),
	//  params+0x5C (journal 0x15) and params+0x50 (journal
	//  0x12) through ClearNodePairIfTaggedForUnload
	//  (@0x629490) under CommonScriptNode, writing each pair[0]
	//  back, with a saved-callstack-ref bail to the tail
	//  decrease between slots; tail decrease (@0x48CD50).
	static void State_7FB6A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(0);
		uint32_t pair[2] = {0, params[0x08 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
		node->_86B4B0(0);
		if (DataType* const listType = (DataType*)GlobalScriptsArray[65])
			listType->Delete((char*)&params[0x08 / sizeof(uint32_t)]);
		params[0x08 / sizeof(uint32_t)] = pair[0];
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		auto clearSlot = [&](int offset, uint32_t journal) -> uint32_t
		{
			uint32_t slotPair[2] = {0, params[offset / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, slotPair);
			node->_86B4B0(journal);
			params[offset / sizeof(uint32_t)] = slotPair[0];
			return slotPair[0];
		};

		clearSlot(0x58, 0x14);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x5C, 0x15);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x50, 0x12);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x204 (@@0x7FB9A0, objdump):
	//  journals _86B4B0(0x14) on this node, stores ArgWord(args)
	//  into params+0x58; when the previous params+0x20 / sizeof(uint32_t) word
	//  is nonzero, journals _86B4B0(0x13), stores 1 into
	//  params+0x54 and stores method information pairing
	//  Handler_7FB1E0 -> Handler_7FB7C0 on this node with
	//  GlobalScriptsArray[378] (@0xA3BD8C) via the @0x48CE10
	//  wrapper (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7FB9A0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0x14);
			const uint32_t gateWord = params[0x20 / sizeof(uint32_t)];
			params[0x58 / sizeof(uint32_t)] = ArgWord(args);
			if (gateWord != 0)
			{
				node->_86B4B0(0x13);
				params[0x54 / sizeof(uint32_t)] = 1;
				thread->StoreMethodInformation(&Handler_7FB1E0, 0, &Handler_7FB7C0,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[378]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x20A (@@0x7FBA60, objdump):
	//  journals _86B4B0(0x14) on this node, stores ArgWord(args)
	//  into params+0x58; when the previous params+0x28 / sizeof(uint32_t) word
	//  is nonzero, journals _86B4B0(0x13), stores 0 into
	//  params+0x54 and stores method information pairing
	//  Handler_7FB1E0 -> Handler_7FB7C0 on this node with
	//  GlobalScriptsArray[378] (@0xA3BD8C) via the @0x48CE10
	//  wrapper (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7FBA60(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0x14);
			const uint32_t gateWord = params[0x28 / sizeof(uint32_t)];
			params[0x58 / sizeof(uint32_t)] = ArgWord(args);
			if (gateWord != 0)
			{
				node->_86B4B0(0x13);
				params[0x54 / sizeof(uint32_t)] = 0;
				thread->StoreMethodInformation(&Handler_7FB1E0, 0, &Handler_7FB7C0,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[378]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x20B (@@0x7FBAC0, objdump):
	//  journals _86B4B0(0x14) on this node, stores ArgWord(args)
	//  into params+0x58; when the previous params+0x1C / sizeof(uint32_t) word
	//  is nonzero, journals _86B4B0(0x13), stores 2 into
	//  params+0x54 and stores method information pairing
	//  Handler_7FB1E0 -> Handler_7FB7C0 on this node with
	//  GlobalScriptsArray[378] (@0xA3BD8C) via the @0x48CE10
	//  wrapper (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7FBAC0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0x14);
			const uint32_t gateWord = params[0x1C / sizeof(uint32_t)];
			params[0x58 / sizeof(uint32_t)] = ArgWord(args);
			if (gateWord != 0)
			{
				node->_86B4B0(0x13);
				params[0x54 / sizeof(uint32_t)] = 2;
				thread->StoreMethodInformation(&Handler_7FB1E0, 0, &Handler_7FB7C0,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[378]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x218 (@0x7FB2A0,
	//  objdump): stores method information pairing
	//  Handler_7FB1E0 -> Handler_7FB250 on this node with
	//  GlobalScriptsArray[378] (@0xA3BD8C) via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_7FB2A0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7FB1E0, -1, &Handler_7FB250,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[378]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x21A (@@0x7FBA00, objdump):
	//  journals _86B4B0(0x14) on this node, stores ArgWord(args)
	//  into params+0x58; when the previous params+0x24 / sizeof(uint32_t) word
	//  is nonzero, journals _86B4B0(0x13), stores 4 into
	//  params+0x54 and stores method information pairing
	//  Handler_7FB1E0 -> Handler_7FB7C0 on this node with
	//  GlobalScriptsArray[378] (@0xA3BD8C) via the @0x48CE10
	//  wrapper (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7FBA00(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0x14);
			const uint32_t gateWord = params[0x24 / sizeof(uint32_t)];
			params[0x58 / sizeof(uint32_t)] = ArgWord(args);
			if (gateWord != 0)
			{
				node->_86B4B0(0x13);
				params[0x54 / sizeof(uint32_t)] = 4;
				thread->StoreMethodInformation(&Handler_7FB1E0, 0, &Handler_7FB7C0,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[378]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x21E (@0x7FB980,
	//  objdump): stores 2 into thread local slot 0 directly
	//  ([[thread+8]+4][CurrentLocalOffset] = 2 via [0xA3B760]);
	//  tail decrease (@0x48CD50).
	static void State_7FB980(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		thread->CurrentLocalSlot(0) = 2;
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

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies (see Node.cpp).
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_direct", "Node", false, true);

		//  *(inst+0x60) = 0x7FB2D0 (native ctor).
		inst->SetField60(&Handler_7FB2D0);

		inst->AddMember(0x83e, nullptr, 0);
		inst->AddMember(0x83f, (char*)"6", 0);
		inst->AddMember(0x6a8, nullptr, 0);
		inst->AddMember(0x6a9, (char*)"false", 0);
		inst->AddMember(0x840, (char*)"1.000000", 0);
		inst->AddMember(0x841, (char*)"false", 0);
		inst->AddMember(0x842, (char*)"false", 0);
		inst->AddMember(0x843, (char*)"true", 0);
		inst->AddMember(0x844, (char*)"false", 0);
		inst->AddMember(0x5b9, (char*)"true", 0);
		inst->AddMember(0x845, nullptr, 0);
		inst->AddMember(0x846, (char*)"", 0);
		inst->AddMember(0x847, (char*)"", 0);
		inst->AddMember(0x848, (char*)"", 0);
		inst->AddMember(0x849, (char*)"", 0);
		inst->AddMember(0x84a, (char*)"", 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x84b, (char*)"false", 0);
		inst->AddMember(0x84c, nullptr, 0);
		inst->AddMember(0x84d, nullptr, 0);
		inst->AddMember(0x677, nullptr, 0);
		inst->AddMember(0x84e, nullptr, 0);
		inst->AddMember(0x802, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_7FB2D0, &State_7FB350);
		inst->AddMethod(0x13c, &Handler_7FB2D0, &State_7FB6A0);
		inst->AddMethod(0x204, &Handler_7FB1E0, &State_7FB9A0);
		inst->AddMethod(0x20a, &Handler_7FB1E0, &State_7FBA60);
		inst->AddMethod(0x20b, &Handler_7FB1E0, &State_7FBAC0);
		inst->AddMethod(0x218, &Handler_7FB1E0, &State_7FB2A0);
		inst->AddMethod(0x21a, &Handler_7FB1E0, &State_7FBA00);
		inst->AddMethod(0x21e, &Handler_7FB950, &State_7FB980);

		inst->AddLocal(&Handler_7FB2D0, nullptr);
		inst->AddLocal(&Handler_7FB2D0, nullptr);
		inst->AddLocal(&Handler_7FB1E0, nullptr);
		inst->AddLocal(&Handler_7FB7C0, nullptr);
		inst->AddLocal(&Handler_7FB250, nullptr);
		inst->AddLocal(&Handler_7FB950, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_direct::Create();
