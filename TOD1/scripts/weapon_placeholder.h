// weapon_placeholder script class. Native ctor @0x843A60: Scriptbaked
// ctor 0x48A530 ("weapon_placeholder", "WeaponPlaceHolder", 0, 1),
// field_60 = 0x8430F0, 11 AddMember calls (native order),
// 12 AddMethod calls (push order state, thread, id) and
// 8 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x105: thread 0x8430F0, state 0x843380
//   method 0x13a: thread 0x8430F0, state 0x843210
//   method 0x13c: thread 0x8430F0, state 0x843270
//   method 0x144: thread 0x8430F0, state 0x843910
//   method 0x161: thread 0x8430F0, state 0x843250
//   method 0x1e7: thread 0x8430F0, state 0x843170
//   method 0x249: thread 0x8430F0, state 0x8433A0
//   method 0x24a: thread 0x843480, state 0x843700
//   method 0x2ab: thread 0x843480, state 0x843970
//   method 0x300: thread 0x8430F0, state 0x843930
//   method 0x301: thread 0x8430F0, state 0x843420
//   method 0x302: thread 0x843480, state 0x8439D0
class weapon_placeholder : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @8430F0
	//  (thread handler for method(s) 0x105/0x13A/0x13C/0x144/0x161/0x1E7/0x249/0x300/0x301, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 decrements the stack size word by 3 and pops, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 falls straight into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_8430F0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			//  Native @0x843130: AdjustStackSize(3) (@0x48E6A0), then
			//  falls into the park epilogue.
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

	//  Purpose: native @0x62E140 disable-flag helper (per-file copy,
	//  destructable_object_placeholder precedent): skips the target
	//  stored in the current node's params+0x84, is a no-op while
	//  params+0x88 is set or the target is null, and otherwise sets
	//  SetFlags((target flags & 0xFFE) | 1).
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

	//  Purpose: native @0x62E1B0 pair-flag helper (per-file copy):
	//  when pair[0] is non-null, SetFlags((flags & ~pair[1]) & 0xFFF).
	static void Helper_62E1B0(uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & ~pair[1]) & 0xFFF));
	}

	//  Purpose: weapon placeholder thread handler @0x843480
	//  (thread handler for methods 0x24A/0x2AB/0x302,
	//  objdump): 6-state list walk over thread local
	//  slots (slot1 current element word, slot2 cursor).
	//  State 0 adjusts by 3 (@0x48E6A0) and runs the
	//  pair-flag helper @0x62E180 with pair {this node, 4}
	//  under CommonScriptNode (left set as native; repo
	//  Helper_62E180 precedent). Gate pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1 pop-exits dec3 @0x8436C5,
	//  1 returns). Body: journal 5 (@0x86B4B0), clear
	//  list GSA[65] keyed by params+0x20 word via
	//  PerformOperation(3) (barrel_respawn_manager
	//  precedent: pp[0] = &params word), SetIsLocked
	//  (@0x68B150) false on this node, slot2 = -1, into
	//  gate pop(2) (state 2) and the walk: journal 4,
	//  slot2 += 1; slot2 >= params+0x1C node's +8 count
	//  word / [GSA65+0x24] elemsize (signed idiv; zero
	//  divisor guarded port-side) exits the walk.
	//  Otherwise slot1 = ElemAt(params+0x1C word, slot2,
	//  GSA[65]), trig 0x24C (@0x86A340) on it with buf
	//  {this node}, and gate pop(2) repeats. Walk exit:
	//  journal 4, clear list GSA[65] keyed by
	//  params+0x1C word (PerformOperation(3)), gate
	//  pop(5) (states 4/5). Copy: nonzero params+0x18
	//  node GetWorldPos (@0x88CA80) copied via
	//  SetWorldPos (@0x88E600) to this node, gate pop(3)
	//  (state 3). Park: state = 4, sleep flags set with
	//  real-time cleared (thread flags bit ops @0x843682:
	//  bit24 set, bit25 cleared; the following bit25
	//  test is always false in native, so the
	//  GetSceneTime path always runs), sleep deadline =
	//  GetSceneTime (@0x48CD00) + 500.
	static void Handler_843480(ScriptThread* thread)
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
		node->_86B4B0(5);
		clearList(0x20);
		{
			//  SetIsLocked(false) @0x68B150 via the registered
			//  property-17 (Locked, tTRUTH) setter.
			uint32_t falseWord = 0;
			node->CallPropertySetter(17, &falseWord);
		}
		thread->StackSlotAt(slotOffset + 2) = -1;
		goto GATE2;

	LOOP_HEAD:
		node->_86B4B0(4);
		thread->StackSlotAt(slotOffset + 2) += 1;
		{
			Node* const listNode = (Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)];
			const int32_t divisor = ListElemSize(list65);
			const int32_t count = divisor != 0
				? (int32_t)ParamWord(listNode, 0x08) / divisor
				: 0;
			if (thread->StackSlotAt(slotOffset + 2) >= count)
				goto WALK_EXIT;
			Node* const elem = ElemAt(params[0x1C / sizeof(uint32_t)],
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
		node->_86B4B0(4);
		clearList(0x1C);

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node18 = (Node*)(uintptr_t)params[0x18 / sizeof(uint32_t)];
			if (node18)
			{
				Vector4f pos;
				node18->GetWorldPos(pos);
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


	//  Purpose: continuation thread handler @842CA0 (installed as the
	//  state function of the method pairs via StoreMethodInformation,
	//  objdump): state 0 unlocks this node (property 17 false) and runs
	//  the pair-flag helper @0x62E1B0 with {this node, 4} under
	//  CommonScriptNode, then falls into the state-1 gate. State 1
	//  waits via @0x48E8F0(1) when a saved callstack ref exists (result
	//  1 returns, -1 pops the callstack, other results pop as well);
	//  states 2+ pop directly. There is no park epilogue in native.
	static void Handler_842CA0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		const unsigned int state = thread->GetCurrentStackElement()->m_Current;
		if (state == 0)
		{
			Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
			if (node)
			{
				uint32_t falseWord = 0;
				node->CallPropertySetter(17, &falseWord);
			}
			uint32_t pair[2] = { (uint32_t)(uintptr_t)node, 4 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(pair);
		}
		else if (state != 1)
		{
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

	//  Purpose: weapon placeholder thread handler
	//  @0x842D20 (thread handler for methods
	//  0x24A/0x2AB/0x302, objdump): 5-state machine
	//  (jump table @0x842E18-area). State 0 sets state 1,
	//  sleeps SetSleepTime([node+0x118] respawn-time float,
	//  false) (@0x48F2E0). State 1 gates pop(2); its body sets
	//  user-type bit 8 (GetUserType | 0x100 ->
	//  SetUserType @0x48F390/@0x48F3A0) and SetWorldPos
	//  (@0x88E600) with the params+0xC vec3. State 2
	//  gates pop(3), stores method information pairing
	//  Handler_842D20 -> Handler_842CA0 with
	//  GlobalScriptsArray[163] (@0xA3BA30) via @0x48CDF0
	//  (field_4 = -1). State 3 gates pop(4) to the pop
	//  exit (no decrement; -1 and default pop, 1 returns).
	static void Handler_842D20(ScriptThread* thread)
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
			thread->GetCurrentStackElement()->m_Current = 1;
			//  Native @0x842D4C reads the node's respawn time word
			//  ([node+0x118] = WeaponPlaceHolder::m_RespawnTime), not a
			//  parameters slot.
			thread->SetSleepTime(
				*reinterpret_cast<const float*>(&NodeWord(node, 0x118)), false);
			return;
		case 1: goto GATE2;
		case 2: goto GATE3;
		case 3: goto GATE4;
		case 4: goto GATE4;
		default:
			thread->PopFromCallstack();
			return;
		}
	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		node->SetUserType(node->GetUserType() | 0x100);
		{
			int vecBuf[3] = { (int)params[0x0C / sizeof(uint32_t)],
			                  (int)params[0x10 / sizeof(uint32_t)],
			                  (int)params[0x14 / sizeof(uint32_t)] };
			node->SetWorldPos(vecBuf);
		}
	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		thread->StoreMethodInformation(&Handler_842D20, -1, &Handler_842CA0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[163]);
	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x105 (@0x843380,
	//  objdump): copies local slot 0
	//  ([[thread+8]+4] + CurrentLocalOffset*4) to *args, then
	//  the DecreaseStateMessageCount tail (@0x48CD50).
	static void State_843380(ScriptThread* thread, void* args)
	{
		if (thread && args)
			*reinterpret_cast<int*>(args) = thread->CurrentLocalSlot(0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x843210,
	//  objdump): runs Helper_842FB0 (@0x842FB0); when the thread has no
	//  saved callstack ref it stores method information pairing
	//  Handler_8430F0 -> Handler_842CA0 with GlobalScriptsArray[163]
	//  (@0xA3BA30) via @0x48CE10 (field_4 = 0); tail decrease
	//  (@0x48CD50).
	static void State_843210(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_842FB0(thread);
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_8430F0, 0, &Handler_842CA0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[163]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x843270, objdump):
	//  when params+0x18 is tagged for unload, journals 3, zeroes that
	//  slot and (under CommonScriptNode) disables the node via
	//  @0x62E140; then journals 4 and re-filters the params+0x1C list
	//  through @0x62F310, deleting the old list (@0x8718D0) and storing
	//  the filtered clone back; the same for params+0x20 under journal
	//  5. Saved-callstack gated between the steps; tail decrease
	//  (@0x48CD50).
	static void State_843270(ScriptThread* thread, void*)
	{
		Node* const self = ScriptThread::CurrentScriptNode;
		if (!self)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = self->m_Parameters;
		Node* const node18 = params
			? (Node*)(uintptr_t)params[0x18 / sizeof(uint32_t)] : nullptr;
		if (node18 && node18->GetIsTaggedForUnload())
		{
			self->_86B4B0(3);
			if (params)
				params[0x18 / sizeof(uint32_t)] = 0;
			int slot = (int)(uintptr_t)self;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		self->_86B4B0(4);
		{
			uint32_t pair[2] = { 0, params ? params[0x1C / sizeof(uint32_t)] : 0 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			self->_86B4B0(4);
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (params)
			{
				if (list65)
					list65->Delete((char*)&params[0x1C / sizeof(uint32_t)]);
				params[0x1C / sizeof(uint32_t)] = pair[0];
			}
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		self->_86B4B0(5);
		{
			uint32_t pair[2] = { 0, params ? params[0x20 / sizeof(uint32_t)] : 0 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			self->_86B4B0(5);
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (params)
			{
				if (list65)
					list65->Delete((char*)&params[0x20 / sizeof(uint32_t)]);
				params[0x20 / sizeof(uint32_t)] = pair[0];
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x843910,
	//  objdump): runs Helper_843870 (@0x843870); tail decrease
	//  (@0x48CD50).
	static void State_843910(ScriptThread* thread, void*)
	{
		Helper_843870(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@843250,
	//  objdump): SetTraverseDistance (100.0f bits @0x42C80000, @0x500BF0) on this node; tail decrease (@0x48CD50).
	static void State_843250(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->SetTraverseDistance(100.0f);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@843170,
	//  objdump): GetWorldPos (@0x88CA80) on this node, TriggerScript (0x32, 0x32, {pos vec3, float}) (@0x86A2B0) on this node (call-order reconstruction); tail decrease (@0x48CD50).
	static void State_843170(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			Vector4f vec;
			node->GetWorldPos(vec);
			const float f0 = 0.0f;
			int trigBuf[4] = { (int)*(const uint32_t*)&vec.x,
			                   (int)*(const uint32_t*)&vec.y,
			                   (int)*(const uint32_t*)&vec.z,
			                   (int)*(const uint32_t*)&f0 };
			node->TriggerScript(0x32, 0x32, (const uint8_t*)trigBuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x249 (@8433A0,
	//  objdump): journals twice (@0x86B4B0) on this node (call-order reconstruction); tail decrease (@0x48CD50).
	static void State_8433A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0);
			node->_86B4B0(0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x24A (@843700,
	//  objdump): journals twice (@0x86B4B0) on this node (call-order reconstruction); tail decrease (@0x48CD50).
	static void State_843700(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0);
			node->_86B4B0(0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2AB (@0x843970,
	//  objdump): runs Helper_843780 (@0x843780); when the thread has no
	//  saved callstack ref it stores method information pairing
	//  Handler_843480 -> Handler_842D20 (respawnable bit 14 of
	//  word+0x114) or Handler_842CA0, with GlobalScriptsArray[163]
	//  (@0xA3BA30) via @0x48CDF0 (field_4 = -1); tail decrease
	//  (@0x48CD50).
	static void State_843970(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_843780(thread);
		if (!thread->HasCallStackRef())
		{
			const bool respawnable = ((NodeWordVal(node, 0x114) >> 14) & 1) != 0;
			thread->StoreMethodInformation(&Handler_843480, -1,
				respawnable ? &Handler_842D20 : &Handler_842CA0,
				node, (Scriptbaked*)GlobalScriptsArray[163]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x300 (@0x843930,
	//  objdump): runs Helper_842E30 (@0x842E30); when the thread has
	//  no saved callstack ref it stores method information pairing
	//  Handler_8430F0 -> Handler_843480 with GlobalScriptsArray[163]
	//  (@0xA3BA30) via @0x48CE10 (field_4 = 0); tail decrease
	//  (@0x48CD50).
	static void State_843930(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_842E30(thread);
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_8430F0, 0, &Handler_843480,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[163]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x301 (@843420,
	//  objdump): journals twice (@0x86B4B0) on this node (call-order reconstruction); tail decrease (@0x48CD50).
	static void State_843420(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0);
			node->_86B4B0(0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x302 (@0x8439D0,
	//  objdump): runs Helper_843780 (@0x843780); when the thread has no
	//  saved callstack ref, bit 14 of word+0x114 (respawnable) selects
	//  Handler_842D20 directly, otherwise the node is disabled via
	//  @0x62E140 (under CommonScriptNode) and Handler_842CA0 is paired;
	//  GlobalScriptsArray[163] (@0xA3BA30) via @0x48CDF0 (field_4 =
	//  -1); tail decrease (@0x48CD50).
	static void State_8439D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_843780(thread);
		if (!thread->HasCallStackRef())
		{
			if (((NodeWordVal(node, 0x114) >> 14) & 1) != 0)
			{
				thread->StoreMethodInformation(&Handler_843480, -1, &Handler_842D20,
					node, (Scriptbaked*)GlobalScriptsArray[163]);
			}
			else
			{
				int slot = (int)(uintptr_t)node;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
				if (!thread->HasCallStackRef())
					thread->StoreMethodInformation(&Handler_843480, -1, &Handler_842CA0,
						node, (Scriptbaked*)GlobalScriptsArray[163]);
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

	//  Purpose: raw word access at a node's native byte offset, used
	//  for the WeaponPlaceHolder flag fields whose accessors are not
	//  visible in the script TU (the class is 284 bytes,
	//  ASSERT_CLASS_SIZE, with m_Flags_15 at +0x10C and m_Flags_16 at
	//  +0x114; character_placeholder NodeWord precedent). Null node
	//  returns a shared dummy word (port guard; native dereferences).
	static uint32_t& NodeWord(Node* node, int byteOffset)
	{
		static uint32_t dummy = 0;
		if (!node)
			return dummy;
		return *reinterpret_cast<uint32_t*>((char*)node + byteOffset);
	}
	static uint32_t NodeWordVal(Node* node, int byteOffset)
	{
		return node ? NodeWord(node, byteOffset) : 0;
	}

	//  Purpose: native @0x88E660 (SetWorldOrient from a 4-word buffer):
	//  builds an Orientation from the words and forwards to
	//  Node::SetWorldOrient (@0x87F240). The repo has no direct port of
	//  the @0x88E660 wrapper, so the equivalent Orient call is used.
	static void SetWorldOrientWords(Node* node, const int* words)
	{
		if (!node || !words)
			return;
		const float w = *(const float*)&words[0];
		const float x = *(const float*)&words[1];
		const float y = *(const float*)&words[2];
		const float z = *(const float*)&words[3];
		node->SetWorldOrient(Orientation(w, x, y, z));
	}

	//  Purpose: node reached through CacheScriptNode's parameter
	//  chain ([CacheScriptNode+0x18]->first then ->second), the native
	//  0xA3B58C idiom; nullptr when any link is missing (port guard;
	//  native dereferences directly).
	static Node* CacheParamsNode(int firstOffset, int secondOffset)
	{
		Node* const cache = CacheScriptNode;
		if (!cache || !cache->m_Parameters)
			return nullptr;
		Node* const mid = (Node*)(uintptr_t)cache->m_Parameters[firstOffset / sizeof(uint32_t)];
		if (!mid || !mid->m_Parameters)
			return nullptr;
		return (Node*)(uintptr_t)mid->m_Parameters[secondOffset / sizeof(uint32_t)];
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

	//  Purpose: documented no-op stub for a misc script-local helper
	//  not decoded in-session. Left as-is: it has no native address in
	//  the class's method/local table and no call site in this file.
	static void HelperStubMisc(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: native @0x842FB0 script helper (thread arg): sets
	//  user-type bits 12 and 8 on this node, pair-flags {this node, 2}
	//  under CommonScriptNode, then (saved-callstack gated) journals
	//  3/4/5, zeroes params+0x18, clears the params+0x1C/+0x20 lists,
	//  re-seats this node's priority (2, 3 when VIP, else the 3-bit
	//  priority field), journals 2 and copies this node's world
	//  position into params+0x0C, then sets Status to 0.
	static void Helper_842FB0(ScriptThread* thread)
	{
		Node* const self = ScriptThread::CurrentScriptNode;
		if (!self)
			return;
		uint32_t* const params = self->m_Parameters;
		self->SetUserType(self->GetUserType() | 0x1000);
		self->SetUserType(self->GetUserType() | 0x100);
		{
			uint32_t pair[2] = { (uint32_t)(uintptr_t)self, 2 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(pair);
		}
		if ((thread && thread->HasCallStackRef()) || !params)
			return;

		self->_86B4B0(3);
		params[0x18 / sizeof(uint32_t)] = 0;
		self->_86B4B0(4);
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		auto clearList = [&](int byteOffset)
		{
			int* pp[1] = { (int*)&params[byteOffset / sizeof(uint32_t)] };
			if (list65)
				list65->PerformOperation(3, pp);
		};
		clearList(0x1C);
		self->_86B4B0(5);
		clearList(0x20);

		//  Priority: SetPriority @0x842C30 = property 19 setter.
		ScriptThread::CurrentScriptNode = self;
		{
			uint32_t priority = 2;
			self->CallPropertySetter(19, &priority);
			if ((NodeWordVal(self, 0x10C) >> 9) & 1) //  IsVIP
			{
				priority = 3;
				self->CallPropertySetter(19, &priority);
			}
			priority = NodeWordVal(self, 0x114) & 0x7u; //  Priority bits
			self->CallPropertySetter(19, &priority);
		}

		if (thread && thread->HasCallStackRef())
			return;
		{
			Vector4f pos;
			self->GetWorldPos(pos);
			self->_86B4B0(2);
			params[0x0C / sizeof(uint32_t)] = *(const uint32_t*)&pos.x;
			params[0x10 / sizeof(uint32_t)] = *(const uint32_t*)&pos.y;
			params[0x14 / sizeof(uint32_t)] = *(const uint32_t*)&pos.z;
		}
		if (thread && thread->HasCallStackRef())
			return;
		{
			uint32_t zero = 0;
			self->CallPropertySetter(16, &zero); //  SetStatus(0)
		}
	}

	//  Purpose: native @0x842E30 script helper: locks this node
	//  (property 17 true), clears user-type bit 8, journals 0xF/0x10 on
	//  the params+0x18 node while publishing this node's weapon subtype
	//  bits (word+0x114 bits 3-7 and 8-10) into that node's parameters
	//  +0x44/+0x48, clears property 0x6BB on the node at its
	//  params+0x24, sends script -4, then (saved-callstack gated)
	//  copies this node's world position/orientation onto it and forces
	//  its LOD calculation.
	static void Helper_842E30(ScriptThread* thread)
	{
		Node* const self = ScriptThread::CurrentScriptNode;
		if (!self)
			return;
		uint32_t* const params = self->m_Parameters;
		{
			uint32_t one = 1;
			self->CallPropertySetter(17, &one);
		}
		self->SetUserType(self->GetUserType() & ~0x100);
		Node* const node18 = params
			? (Node*)(uintptr_t)params[0x18 / sizeof(uint32_t)] : nullptr;
		if (!node18)
			return;

		const uint32_t weaponFlags = NodeWordVal(self, 0x114);
		node18->_86B4B0(0x0F);
		if (node18->m_Parameters)
			node18->m_Parameters[0x44 / sizeof(uint32_t)] = (weaponFlags >> 3) & 0x1Fu;
		node18->_86B4B0(0x10);
		if (node18->m_Parameters)
			node18->m_Parameters[0x48 / sizeof(uint32_t)] = (weaponFlags >> 8) & 0x7u;

		Node* const node24 = node18->m_Parameters
			? (Node*)(uintptr_t)node18->m_Parameters[0x24 / sizeof(uint32_t)] : nullptr;
		if (node24)
		{
			uint32_t zero = 0;
			node24->CallPropertySetter(0x6BB, &zero);
		}

		SendScript869E60(node18, -4, nullptr);
		if (thread && thread->HasCallStackRef())
			return;

		{
			bool disabled = false;
			node18->IsDisabled(&disabled);
		}
		{
			Vector4f pos;
			self->GetWorldPos(pos);
			int posWords[4] = { (int)*(const uint32_t*)&pos.x,
			                    (int)*(const uint32_t*)&pos.y,
			                    (int)*(const uint32_t*)&pos.z, 0 };
			node18->SetWorldPos(posWords);
		}
		if (thread && thread->HasCallStackRef())
			return;
		{
			int orient[4] = { 0, 0, 0, 0 };
			self->GetWorldOrient(orient);
			SetWorldOrientWords(node18, orient);
		}
		if (thread && thread->HasCallStackRef())
			return;
		node18->ForceLodCalculation();
	}

	//  Purpose: native @0x843780 script helper (thread arg): locks
	//  this node (property 17 true); when params+0x18 is set it adds
	//  user-type bit 8, journals 5 and fires script 0x24C {this node}
	//  on every element of the params+0x1C list (saved-callstack gated
	//  per element), then journals 4 and clears that list. Without
	//  params+0x18 it only sets Status to 0.
	//  Deviation: native keeps the loop index in the node's +8 scratch
	//  word and the current element in +4 (Entity fields whose native
	//  meaning the port layout does not reproduce), so both live in
	//  locals here.
	static void Helper_843780(ScriptThread* thread)
	{
		Node* const self = ScriptThread::CurrentScriptNode;
		if (!self)
			return;
		uint32_t* const params = self->m_Parameters;
		{
			uint32_t one = 1;
			self->CallPropertySetter(17, &one);
		}
		if (!params)
			return;
		Node* const node18 = (Node*)(uintptr_t)params[0x18 / sizeof(uint32_t)];
		if (!node18)
		{
			uint32_t zero = 0;
			self->CallPropertySetter(16, &zero); //  SetStatus(0)
			return;
		}
		self->SetUserType(self->GetUserType() | 0x100);
		self->_86B4B0(5);
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		const int32_t elemSize = ListElemSize(list65);
		for (int index = 0;;)
		{
			self->_86B4B0(4);
			++index;
			const uint32_t listWord = params[0x1C / sizeof(uint32_t)];
			const int32_t count = (elemSize != 0 && listWord)
				? *(const int32_t*)(uintptr_t)(listWord + 8) / elemSize : 0;
			if (index >= count)
				break;
			Node* const elem = ElemAt(listWord, index, list65);
			int slot = (int)(uintptr_t)self;
			Trig86A340(elem, 0x24C, &slot);
			if (thread && thread->HasCallStackRef())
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
		}
		self->_86B4B0(4);
		{
			int* pp[1] = { (int*)&params[0x1C / sizeof(uint32_t)] };
			if (list65)
				list65->PerformOperation(3, pp);
		}
	}

	//  Purpose: native @0x843870 script helper (thread arg): when this
	//  node's Status bits ((word+0x10C >> 4) & 3) are 2 or 3, runs
	//  Helper_843780 and sends script -10 with {params+0x18} to
	//  CacheScriptNode params+0x254's params+0x40 node; then always
	//  sends script -12 with {this node} to the same target.
	//  Saved-callstack gated between the steps.
	static void Helper_843870(ScriptThread* thread)
	{
		Node* const self = ScriptThread::CurrentScriptNode;
		if (!self)
			return;
		uint32_t* const params = self->m_Parameters;
		const int status = (int)((NodeWordVal(self, 0x10C) >> 4) & 3u);
		if (status == 2 || status == 3)
		{
			Helper_843780(thread);
			if (thread && thread->HasCallStackRef())
				return;
			int slot = params ? (int)params[0x18 / sizeof(uint32_t)] : 0;
			SendScript869E60(CacheParamsNode(0x254, 0x40), -10, &slot);
			if (thread && thread->HasCallStackRef())
				return;
		}
		int slot = (int)(uintptr_t)self;
		SendScript869E60(CacheParamsNode(0x254, 0x40), -12, &slot);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("weapon_placeholder", "WeaponPlaceHolder", false, true);

		//  *(inst+0x60) = 0x8430F0 (native ctor).
		inst->SetField60(&Handler_8430F0);

		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0xa84, nullptr, 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0xa7f, nullptr, 0);
		inst->AddMember(0xa80, nullptr, 0);
		inst->AddMember(0xa71, (char*)"false", 0);
		inst->AddMember(0xa72, nullptr, 0);
		inst->AddMember(0xa85, (char*)"-1", 0);
		inst->AddMember(0xa86, (char*)"-1", 0);
		inst->AddMember(0xa87, nullptr, 0);

		inst->AddMethod(0x105, &Handler_8430F0, &State_843380);
		inst->AddMethod(0x13a, &Handler_8430F0, &State_843210);
		inst->AddMethod(0x13c, &Handler_8430F0, &State_843270);
		inst->AddMethod(0x144, &Handler_8430F0, &State_843910);
		inst->AddMethod(0x161, &Handler_8430F0, &State_843250);
		inst->AddMethod(0x1e7, &Handler_8430F0, &State_843170);
		inst->AddMethod(0x249, &Handler_8430F0, &State_8433A0);
		inst->AddMethod(0x24a, &Handler_843480, &State_843700);
		inst->AddMethod(0x2ab, &Handler_843480, &State_843970);
		inst->AddMethod(0x300, &Handler_8430F0, &State_843930);
		inst->AddMethod(0x301, &Handler_8430F0, &State_843420);
		inst->AddMethod(0x302, &Handler_843480, &State_8439D0);

		inst->AddLocal(&Handler_8430F0, nullptr);
		inst->AddLocal(&Handler_8430F0, nullptr);
		inst->AddLocal(&Handler_8430F0, nullptr);
		inst->AddLocal(&Handler_842CA0, nullptr);
		inst->AddLocal(&Handler_843480, tINTEGER);
		inst->AddLocal(&Handler_843480, nullptr);
		inst->AddLocal(&Handler_843480, tINTEGER);
		inst->AddLocal(&Handler_842D20, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

weapon_placeholder::Create();
