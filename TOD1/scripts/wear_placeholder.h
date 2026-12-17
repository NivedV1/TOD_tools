// wear_placeholder script class. Native ctor @0x8506E0: Scriptbaked
// ctor 0x48A530 ("wear_placeholder", "PlaceHolder", 0, 1),
// field_60 = 0x84FDD0, 18 AddMember calls (native order),
// 11 AddMethod calls (push order state, thread, id) and
// 7 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x105: thread 0x84FDD0, state 0x84FFE0
//   method 0x13a: thread 0x84FDD0, state 0x84FE50
//   method 0x13c: thread 0x84FDD0, state 0x84FE90
//   method 0x144: thread 0x84FDD0, state 0x8505E0
//   method 0x184: thread 0x8500E0, state 0x850360
//   method 0x249: thread 0x84FDD0, state 0x850000
//   method 0x24a: thread 0x8500E0, state 0x8503A0
//   method 0x2ab: thread 0x8500E0, state 0x850640
//   method 0x300: thread 0x84FDD0, state 0x850600
//   method 0x301: thread 0x84FDD0, state 0x850080
//   method 0x302: thread 0x8500E0, state 0x850680
class wear_placeholder : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @84FDD0
	//  (thread handler for method(s) 0x105/0x13A/0x13C/0x144/0x249/0x300/0x301, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 decrements the stack size word by 3 and pops, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 adjusts the stack by 3 (@0x48E6A0) into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_84FDD0(ScriptThread* thread)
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


	//  Purpose: pair-flag helper (@0x62E180): sets flags
	//  bits from pair[1] on pair[0]'s node:
	//  SetFlags((flags & 0xFFF) | pair[1]); null target
	//  is a no-op (Fake_Elevator_Root precedent).
	static void Helper_62E180(uint32_t pair[2])
	{
		Node* target = (Node*)(uintptr_t)pair[0];
		if (target)
			target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: native @0x62E1B0 pair-flag helper: when pair[0] is
	//  non-null, SetFlags((flags & ~pair[1]) & 0xFFF).
	static void Helper_62E1B0(uint32_t pair[2])
	{
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & ~pair[1]) & 0xFFF));
	}

	//  Purpose: native @0x62E110 flag helper: bail when
	//  CurrentScriptNode params+0x88 is nonzero or the target word is
	//  null; else SetFlags(flags & 0xFFE) (clears flag bit 0).
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: native @0x62E140 flag helper: bail when the target
	//  word equals CurrentScriptNode params+0x84, params+0x88 is
	//  nonzero, or the target is null; else SetFlags((flags & 0xFFE) | 1).
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	//  Purpose: wear thread handler @0x8500E0
	//  (thread handler for methods 0x184/0x24A/0x2AB/
	//  0x302, objdump): 6-state list walk over thread
	//  local slots (slot1 current element word, slot2
	//  cursor). State 0 adjusts by 3 (@0x48E6A0) and runs
	//  the pair-flag helper @0x62E180 with pair {this
	//  node, 4} under CommonScriptNode (left set as
	//  native). Gate pop(1) (PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists; -1
	//  pop-exits dec3 @0x85032C, 1 returns). Body:
	//  journal 0xF (@0x86B4B0), clear list GSA[65] keyed
	//  by params+0x44 word via PerformOperation(3)
	//  (barrel_respawn_manager precedent: pp[0] =
	//  &params word), journal 4, params+0x18 = 0,
	//  slot2 = -1, into gate pop(2) (state 2) and the
	//  walk: journal 0xE, slot2 += 1; slot2 >=
	//  params+0x40 node's +8 count word /
	//  [GSA65+0x24] elemsize (signed idiv; zero divisor
	//  guarded port-side) exits the walk. Otherwise
	//  slot1 = ElemAt(params+0x40 word, slot2, GSA[65]),
	//  trig 0x24C (@0x86A340) on it with buf {this node},
	//  and gate pop(2) repeats. Walk exit: journal 0xE,
	//  clear list GSA[65] keyed by params+0x40 word
	//  (PerformOperation(3)), gate pop(5) (states 4/5).
	//  Copy: nonzero params+0x14 node GetWorldPos
	//  (@0x88CA80) copied via SetWorldPos (@0x88E600) to
	//  this node, gate pop(3) (state 3). Park: state = 4,
	//  sleep flags set with real-time cleared (thread
	//  flags bit ops @0x8502E9: bit24 set, bit25 cleared;
	//  the following bit25 test is always false in
	//  native, so the GetSceneTime path always runs),
	//  sleep deadline = GetSceneTime (@0x48CD00) + 500.
	static void Handler_8500E0(ScriptThread* thread)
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

		auto popExit = [&]()
		{
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto clearList = [&](int byteOffset)
		{
			int* pp[1] = { (int*)&params[byteOffset / sizeof(uint32_t)] };
			if (list65)
				list65->PerformOperation(3, pp);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0: goto STATE0;
		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4:
		case 5: goto GATE5;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(3);
		{
			uint32_t pair[2] = { (uint32_t)(uintptr_t)node, 4 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(pair);
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0xF);
		clearList(0x44);
		node->_86B4B0(4);
		params[0x18 / sizeof(uint32_t)] = 0;
		thread->StackSlotAt(slotOffset + 2) = -1;
		goto LOOP_HEAD;

	LOOP_HEAD:
		node->_86B4B0(0xE);
		thread->StackSlotAt(slotOffset + 2) += 1;
		{
			Node* const listNode = (Node*)(uintptr_t)params[0x40 / sizeof(uint32_t)];
			const int32_t divisor = ListElemSize(list65);
			const int32_t count = divisor != 0
				? (int32_t)ParamWord(listNode, 0x08) / divisor
				: 0;
			if (thread->StackSlotAt(slotOffset + 2) >= count)
				goto WALK_EXIT;
			Node* const elem = ElemAt(params[0x40 / sizeof(uint32_t)],
				thread->StackSlotAt(slotOffset + 2), list65);
			thread->StackSlotAt(slotOffset + 1) = (int)(uintptr_t)elem;
			int trigBuf[1] = { (int)(uintptr_t)node };
			Trig86A340(elem, 0x24C, trigBuf);
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto LOOP_HEAD;

	WALK_EXIT:
		node->_86B4B0(0xE);
		clearList(0x40);

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node14 = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
			if (node14)
			{
				Vector4f pos;
				node14->GetWorldPos(pos);
				int posWords[4] = {
					(int)*(const uint32_t*)&pos.x,
					(int)*(const uint32_t*)&pos.y,
					(int)*(const uint32_t*)&pos.z, 0
				};
				node->SetWorldPos(posWords);
			}
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->GetCurrentStackElement()->m_Current = 4;
		thread->SetSleepFlags(true, false);
		thread->SetSleepUntil(thread->GetSceneTime() + 500);
	}


	//  Purpose: transition-target thread handler @84FA40 (the
	//  continuation stored by StoreMethodInformation, objdump):
	//  state 0 pair-flags {this node, 4} via @0x62E1B0 under Common
	//  and falls into state 1. States 0/1 gate pop(1) (@0x48E8F0)
	//  when a saved callstack ref exists (1 returns, -1 pops, other
	//  results fall through), journal 4, zero params+0x18, bail to
	//  the pop when params+0x3C is nonzero, then run the @0x62E140
	//  flag helper on this node under Common. State 2 (entered after
	//  that body, or directly) gates pop(2) the same way; the tail
	//  pops the callstack (@0x48E470).
	static void Handler_84FA40(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		if (state == 0)
		{
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 4};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(pair);
		}
		else if (state != 1 && state != 2)
		{
			thread->PopFromCallstack();
			return;
		}

		if (state != 2)
		{
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			if (node)
				node->_86B4B0(4);
			if (params)
				params[0x18 / sizeof(uint32_t)] = 0;
			if (params && params[0x3C / sizeof(uint32_t)] != 0)
			{
				thread->PopFromCallstack();
				return;
			}
			int target = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
		}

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
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x105 (@84FFE0,
	//  objdump): copies the current local stack word
	//  ([[thread+8]+4][CurrentLocalOffset]) into *args; tail
	//  decrease (@0x48CD50).
	static void State_84FFE0(ScriptThread* thread, void* args)
	{
		if (args)
			*(uint32_t*)args = (uint32_t)thread->CurrentLocalSlot(0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x84FE50,
	//  objdump): runs Helper_84FD00; when no saved callstack ref
	//  exists, stores method information pairing
	//  Handler_84FDD0 -> Handler_84FA40 with
	//  GlobalScriptsArray[285] via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_84FE50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_84FD00(thread);
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_84FDD0, 0, &Handler_84FA40,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[285]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@84FE90,
	//  objdump): cleanup state. When the params+0x14 node is tagged
	//  for unload (@0x88D490): journal 3, zero params+0x14, @0x62E140
	//  flag-helper on this node under Common; saved-ref gated. Then
	//  @0x629490 pair-helper on params+0x38 under Common, journal
	//  0xC, store back; @0x62F310 list filter on params+0x40,
	//  journal 0xE, ListType::Delete (@0x8718D0) of the slot, store
	//  back; the same filter/delete sequence for params+0x44 with
	//  journal 0xF. Tail decrease (@0x48CD50).
	static void State_84FE90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		Node* const node14 = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
		if (node14 && node14->GetIsTaggedForUnload())
		{
			node->_86B4B0(3);
			params[0x14 / sizeof(uint32_t)] = 0;
			int target = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		{
			uint32_t pair[2] = {0, params[0x38 / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(0xC);
			params[0x38 / sizeof(uint32_t)] = pair[0];
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t pair[2] = {0, params[0x40 / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			node->_86B4B0(0xE);
			if (list65)
				list65->Delete((char*)&params[0x40 / sizeof(uint32_t)]); //  @8718D0
			params[0x40 / sizeof(uint32_t)] = pair[0];
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t pair[2] = {0, params[0x44 / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			node->_86B4B0(0xF);
			if (list65)
				list65->Delete((char*)&params[0x44 / sizeof(uint32_t)]); //  @8718D0
			params[0x44 / sizeof(uint32_t)] = pair[0];
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x8505E0,
	//  objdump): runs Helper_850550; tail decrease (@0x48CD50).
	static void State_8505E0(ScriptThread* thread, void*)
	{
		Helper_850550(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x184 (@850360,
	//  objdump): when params+0x38 is nonzero, triggers global script
	//  0x216 (@0x86A340) on this node with args {node, 3}; tail
	//  decrease (@0x48CD50).
	static void State_850360(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && ParamWord(node, 0x38) != 0)
		{
			int args[2] = {(int)(uintptr_t)node, 3};
			Trig86A340(node, 0x216, args);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x249 (@850000,
	//  objdump): journal 0xE, then list65 index-of *args in the
	//  params+0x40 list (PerformOperation(7)); when the index is -1,
	//  journal 0xE again and push_back *args onto that list
	//  (PerformOperation(9)); tail decrease (@0x48CD50).
	static void State_850000(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		node->_86B4B0(0xE);
		uint32_t value = *(uint32_t*)args;
		uint32_t listWord = params[0x40 / sizeof(uint32_t)];
		int index = 0;
		{
			int* pp[3] = {&index, (int*)&value, (int*)&listWord};
			if (list65)
				list65->PerformOperation(7, pp);
		}
		if (index == -1)
		{
			node->_86B4B0(0xE);
			int* pp[2] = {(int*)(uintptr_t)value, (int*)&listWord};
			if (list65)
				list65->PerformOperation(9, pp);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x24A (@8503A0,
	//  objdump): journal 0xF, then list65 index-of *args in the
	//  params+0x44 list (PerformOperation(7)); when the index is -1,
	//  journal 0xF again and push_back *args onto that list
	//  (PerformOperation(9)); tail decrease (@0x48CD50).
	static void State_8503A0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		node->_86B4B0(0xF);
		uint32_t value = *(uint32_t*)args;
		uint32_t listWord = params[0x44 / sizeof(uint32_t)];
		int index = 0;
		{
			int* pp[3] = {&index, (int*)&value, (int*)&listWord};
			if (list65)
				list65->PerformOperation(7, pp);
		}
		if (index == -1)
		{
			node->_86B4B0(0xF);
			int* pp[2] = {(int*)(uintptr_t)value, (int*)&listWord};
			if (list65)
				list65->PerformOperation(9, pp);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2AB (@0x850640,
	//  objdump): runs Helper_850420; when no saved callstack ref
	//  exists, stores method information pairing Handler_8500E0
	//  -> Handler_84FA40 with GlobalScriptsArray[285]
	//  via @0x48CDF0 (field_4 = -1); tail decrease
	//  (@0x48CD50).
	static void State_850640(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_850420(thread);
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_8500E0, -1, &Handler_84FA40,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[285]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x300 (@0x850600,
	//  objdump): runs Helper_84FB10; when no saved callstack ref
	//  exists, stores method information pairing
	//  Handler_84FDD0 -> Handler_8500E0 with
	//  GlobalScriptsArray[285] via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_850600(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_84FB10(thread);
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_84FDD0, 0, &Handler_8500E0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[285]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x301 (@850080,
	//  objdump): journal 0xE and clear the params+0x40 list
	//  (list65 PerformOperation(3)); journal 0xF and clear the
	//  params+0x44 list; tail decrease (@0x48CD50).
	static void State_850080(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		node->_86B4B0(0xE);
		{
			int* pp[1] = {(int*)&params[0x40 / sizeof(uint32_t)]};
			if (list65)
				list65->PerformOperation(3, pp);
		}
		node->_86B4B0(0xF);
		{
			int* pp[1] = {(int*)&params[0x44 / sizeof(uint32_t)]};
			if (list65)
				list65->PerformOperation(3, pp);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x302 (@850680,
	//  objdump): runs Helper_850420; when no saved callstack ref
	//  exists, @0x62E140 flag-helper on this node under Common, then
	//  (still no saved ref) stores method information pairing
	//  Handler_8500E0 -> null via @0x48CDF0 (field_4 = 0); tail
	//  decrease (@0x48CD50).
	static void State_850680(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_850420(thread);
		if (!thread->HasCallStackRef())
		{
			int target = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (!thread->HasCallStackRef())
			{
				thread->StoreMethodInformation(&Handler_8500E0, 0, nullptr,
				                               node, nullptr);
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

	//  Purpose: leftover boilerplate stub shared by many script headers;
	//  no VA is documented for it and it has no call site in this file,
	//  so there is no native body to port. Left as-is.
	static void HelperStubMisc(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: method-0x300 setup helper @0x84FB10 (called by
	//  State_850600): journals 4 and sets params+0x18 = 1 on this
	//  node, clears user-type bit 0x2000, pulls the wear node from the
	//  CacheScriptNode params chain (0x254 -> +0x40 -> +0x10) into
	//  params+0x14, mirrors params+0x2C/+0x30 into its +0x50/+0x54
	//  (journals 1/0x12/0x13), pushes property 1 and setters
	//  0xA73/0x6BB onto its params+0x24 node, sends script -4, then
	//  (saved-ref gated) clears its flag bit 0 via @0x62E110 under
	//  Common, copies this node's world position onto it and forces
	//  its LOD calculation.
	static void Helper_84FB10(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(4);
		params[0x18 / sizeof(uint32_t)] = 1;
		node->SetUserType(node->GetUserType() & ~0x2000);

		//  CacheScriptNode params chain: +0x254 node, its +0x40 list
		//  word, then that word as a node's +0x10 word.
		const uint32_t listWord = ParamWord(CacheScriptNode, 0x254);
		const uint32_t elemWord = ParamWord((Node*)(uintptr_t)listWord, 0x40);
		const uint32_t wearWord = ParamWord((Node*)(uintptr_t)elemWord, 0x10);

		node->_86B4B0(3);
		params[0x14 / sizeof(uint32_t)] = wearWord;
		Node* const wear = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
		if (wear)
		{
			wear->_86B4B0(1);
			if (wear->m_Parameters)
				wear->m_Parameters[0xC / sizeof(uint32_t)] = 1;

			const uint32_t word2C = params[0x2C / sizeof(uint32_t)];
			wear->_86B4B0(0x12);
			if (wear->m_Parameters)
				wear->m_Parameters[0x50 / sizeof(uint32_t)] = word2C;

			const uint32_t word30 = params[0x30 / sizeof(uint32_t)];
			wear->_86B4B0(0x13);
			if (wear->m_Parameters)
				wear->m_Parameters[0x54 / sizeof(uint32_t)] = word30;
		}

		Node* const target = ParamNode(wear, 0x24);
		if (target)
		{
			AddProp869EA0(target, 1, (int)params[0x2C / sizeof(uint32_t)]);
			uint32_t setterValue = params[0x30 / sizeof(uint32_t)];
			target->CallPropertySetter(0xA73, &setterValue);
			uint32_t zero = 0;
			target->CallPropertySetter(0x6BB, &zero);
		}

		SendScript869E60(wear, -4, nullptr);
		if (thread->HasCallStackRef())
			return;
		{
			int flagTarget = (int)(uintptr_t)wear;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &flagTarget);
		}
		if (thread->HasCallStackRef())
			return;
		{
			Vector4f pos;
			node->GetWorldPos(pos);
			int posWords[4] = {
				(int)*(const uint32_t*)&pos.x,
				(int)*(const uint32_t*)&pos.y,
				(int)*(const uint32_t*)&pos.z, 0
			};
			if (wear)
				wear->SetWorldPos(posWords);
		}
		if (!thread->HasCallStackRef() && wear)
			wear->ForceLodCalculation();
	}

	//  Purpose: method-0x13A helper @0x84FD00 (called by
	//  State_84FE50): sets user-type bits 0x1000/0x2000 on this node,
	//  pair-flags it {node, 2} via @0x62E180 under Common; when no
	//  saved callstack ref exists, journals 0xC and zeroes
	//  params+0x38, journals 3 and zeroes params+0x14, then journals
	//  8 three times around params+0x28 = (params+0x20 ? 3 : 2).
	static void Helper_84FD00(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		node->SetUserType(node->GetUserType() | 0x1000);
		node->SetUserType(node->GetUserType() | 0x2000);
		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 2};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E180(pair);
		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(0xC);
		params[0x38 / sizeof(uint32_t)] = 0;
		node->_86B4B0(3);
		params[0x14 / sizeof(uint32_t)] = 0;

		ScriptThread::CurrentScriptNode = node;
		node->_86B4B0(8);
		params[0x28 / sizeof(uint32_t)] = 2;
		if (params[0x20 / sizeof(uint32_t)] != 0)
		{
			node->_86B4B0(8);
			params[0x28 / sizeof(uint32_t)] = 3;
		}
		const uint32_t value = params[0x28 / sizeof(uint32_t)];
		node->_86B4B0(8);
		params[0x28 / sizeof(uint32_t)] = value;
	}

	//  Purpose: method-0x144 helper @0x850550 (called by
	//  State_8505E0): when params+0x34 is 2 or 3, runs
	//  Helper_850420, then (saved-ref gated) sends script -10 with
	//  {params+0x14} to the CacheScriptNode 0x254/+0x40 node; always
	//  sends script -12 with {this node} to that node.
	static void Helper_850550(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const int state = (int)params[0x34 / sizeof(uint32_t)];

		if (state == 2 || state == 3)
		{
			Helper_850420(thread);
			if (thread->HasCallStackRef())
				return;
			uint32_t firstArg = params[0x14 / sizeof(uint32_t)];
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40),
			                 -10, &firstArg);
			if (thread->HasCallStackRef())
				return;
		}

		uint32_t secondArg = (uint32_t)(uintptr_t)node;
		SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40),
		                 -12, &secondArg);
	}

	//  Purpose: method-0x2AB/0x302 helper @0x850420 (called by
	//  State_850640/State_850680/Helper_850550): journals 4 and sets
	//  params+0x18 = 1; with no params+0x14 node, journals 0xB and
	//  zeroes params+0x34; otherwise sets user-type bit 0x2000,
	//  triggers global script 0x2E3 on its params+0x2C and +0x24
	//  nodes (saved-ref gated), then journals 0xF, walks the
	//  params+0x44 list (ElemAt / GSA65 element size) triggering
	//  0x24D with {this node} on every element, and finally deletes
	//  the list via ListType::PerformOperation(3).
	static void Helper_850420(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		node->_86B4B0(4);
		params[0x18 / sizeof(uint32_t)] = 1;
		Node* const wear = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
		if (!wear)
		{
			node->_86B4B0(0xB);
			params[0x34 / sizeof(uint32_t)] = 0;
			return;
		}

		node->SetUserType(node->GetUserType() | 0x2000);
		Trig86A340(ParamNode(wear, 0x2C), 0x2E3, nullptr);
		if (thread->HasCallStackRef())
			return;
		Trig86A340(ParamNode(wear, 0x24), 0x2E3, nullptr);
		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(0xF);
		for (int i = 0;; ++i)
		{
			const int32_t divisor = ListElemSize(list65);
			const int32_t count = divisor != 0
				? (int32_t)ParamWord((Node*)(uintptr_t)params[0x44 / sizeof(uint32_t)], 0x08) / divisor
				: 0;
			if (i >= count)
				break;
			int trigBuf[1] = {(int)(uintptr_t)node};
			Trig86A340(ElemAt(params[0x44 / sizeof(uint32_t)], i, list65), 0x24D, trigBuf);
			if (thread->HasCallStackRef())
				return;
			node->_86B4B0(0xF);
		}

		node->_86B4B0(0xF);
		{
			uint32_t listWord = params[0x44 / sizeof(uint32_t)];
			int* pp[1] = {(int*)&listWord};
			if (list65)
				list65->PerformOperation(3, pp);
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("wear_placeholder", "PlaceHolder", false, true);

		//  *(inst+0x60) = 0x84FDD0 (native ctor).
		inst->SetField60(&Handler_84FDD0);

		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"5", 0);
		inst->AddMember(0x27f, (char*)"4", 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x281, (char*)"0", 0);
		inst->AddMember(0x283, (char*)"false", 0);
		inst->AddMember(0x284, (char*)"0.000000", 0);
		inst->AddMember(0x1f0, nullptr, 0);
		inst->AddMember(0xa7c, nullptr, 0);
		inst->AddMember(0xa73, nullptr, 0);
		inst->AddMember(0x280, (char*)"0", 0);
		inst->AddMember(0xa7d, nullptr, 0);
		inst->AddMember(0xa7e, (char*)"true", 0);
		inst->AddMember(0xa7f, nullptr, 0);
		inst->AddMember(0xa80, nullptr, 0);
		inst->AddMember(0xa81, (char*)"-1", 0);
		inst->AddMember(0xa82, nullptr, 0);

		inst->AddMethod(0x105, &Handler_84FDD0, &State_84FFE0);
		inst->AddMethod(0x13a, &Handler_84FDD0, &State_84FE50);
		inst->AddMethod(0x13c, &Handler_84FDD0, &State_84FE90);
		inst->AddMethod(0x144, &Handler_84FDD0, &State_8505E0);
		inst->AddMethod(0x184, &Handler_8500E0, &State_850360);
		inst->AddMethod(0x249, &Handler_84FDD0, &State_850000);
		inst->AddMethod(0x24a, &Handler_8500E0, &State_8503A0);
		inst->AddMethod(0x2ab, &Handler_8500E0, &State_850640);
		inst->AddMethod(0x300, &Handler_84FDD0, &State_850600);
		inst->AddMethod(0x301, &Handler_84FDD0, &State_850080);
		inst->AddMethod(0x302, &Handler_8500E0, &State_850680);

		inst->AddLocal(&Handler_84FDD0, nullptr);
		inst->AddLocal(&Handler_84FDD0, nullptr);
		inst->AddLocal(&Handler_84FDD0, nullptr);
		inst->AddLocal(&Handler_84FA40, nullptr);
		inst->AddLocal(&Handler_8500E0, tINTEGER);
		inst->AddLocal(&Handler_8500E0, nullptr);
		inst->AddLocal(&Handler_8500E0, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

wear_placeholder::Create();
