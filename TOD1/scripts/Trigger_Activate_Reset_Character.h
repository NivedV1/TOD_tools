// Trigger_Activate_Reset_Character script class. Native ctor @0x7EEDA0: Scriptbaked
// ctor 0x48A530 ("Trigger_Activate_Reset_Character", "Node", 0, 1),
// field_60 = 0x7EE910, 38 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 2 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x7EE910, state 0x7EE9F0
//   method 0x13c: thread 0x7EE910, state 0x7EEAB0
//   method 0x1a0: thread 0x7EE910, state 0x7EED60
//   method 0x1d7: thread 0x7EE910, state 0x7EED10
//   method 0x1e7: thread 0x7EE910, state 0x7EE9E0
//   method 0x1fb: thread 0x7EE910, state 0x7EE990
class Trigger_Activate_Reset_Character : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x7EE910
	//  (field_60; thread handler for all Reset_Character
	//  methods, objdump): states 1/2 pop-wait via @0x48E8F0(2)
	//  when a saved callstack ref exists (-1 and the default
	//  state decrement the stack size word and pop the
	//  callstack, 1 returns); state 0 adjusts the stack by 1
	//  (@0x48E6A0) into the park epilogue (state=1, sleep flags,
	//  scene-time read, sleep-until -1).
	static void Handler_7EE910(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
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
			thread->PopFromCallstack();
			return;

		default:
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: reset thread handler @0x7EE670 (AddLocal proc;
	//  transition target of State_7EE990): 11-state machine on
	//  the current stack element's m_Current (jump table
	//  @0x7EE8E0). State 0 runs the @0x631F90 pair thunk under
	//  CommonTriggerScriptNode (full port below, pair
	//  {node, 0} in the port) into the state-1 gate. Gates call
	//  PopFromStackAndSetCurrent(k) (@0x48E8F0) when a saved
	//  callstack ref exists (-1 pops the callstack, 1 returns).
	//  The params+0x88 float timer > 0 sends script -6
	//  (@0x869E60) to the CacheScriptNode params+0x254 node's
	//  params+0x50 object with {this node, 0x13, timer}, gates
	//  pop(2), then sets state 3 and SetSleepTime(-1.0f, false)
	//  (@0x48F2E0). Timer <= 0 sets CurrentScriptNode to this
	//  node and gates pop(5) (states 3/4 enter at the pop(4)
	//  gate into the same block; state 5 enters at pop(5)).
	//  Triggers global script 0x242 (@0x86A340) on the
	//  params+0x90 object with {this node}, gates pop(6), sets
	//  state 7 with a frame wait (Scene TotalFrames/
	//  NewFrameNumber +1 by SceneTimeSynced). States 7/8 gate
	//  pop(8), trigger 0x17A on the params+0x90 object with
	//  {node+0x40 word}; state 9 enters at pop(9); then the
	//  @0x631E90 pair thunk under CommonTriggerScriptNode
	//  (full port below, pair {node, 0}) and the pop(10) gate (state 10
	//  enters there). Tail polls script-entity property 0x5B9
	//  (@0x86A6A0) on the node+0x40 object: zero pops the
	//  callstack; nonzero journals 0x24, zeroes params+0x9C and
	//  pops.
	static void Handler_7EE670(ScriptThread* thread)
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
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			Thunk_631F90(thread, pair);
			goto GATE1;
		}

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3:
		case 4: goto GATE4;
		case 5: goto GATE5;
		case 6: goto GATE6;
		case 7:
		case 8: goto GATE8;
		case 9: goto GATE9;
		case 10: goto GATE10;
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
		{
			const float timer = *reinterpret_cast<const float*>(&params[0x88 / sizeof(uint32_t)]);
			if (timer > 0.0f)
			{
				int buf[3] = { (int)(uintptr_t)node, 0x13, 0 };
				*(float*)&buf[2] = timer;
				SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50),
				                 -6, buf);
				goto GATE2;
			}
		}
		goto TIMER_BLOCK;

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(-1.0f, false);
		return;

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}

	TIMER_BLOCK:
		ScriptThread::CurrentScriptNode = node;

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		{
			int buf[1] = { (int)(uintptr_t)node };
			Trig86A340((Node*)(uintptr_t)params[0x90 / sizeof(uint32_t)], 0x242, buf);
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		thread->GetCurrentStackElement()->m_Current = 7;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		{
			int buf[1] = { (int)(*(const uint32_t*)((const char*)node + 0x40)) };
			Trig86A340((Node*)(uintptr_t)params[0x90 / sizeof(uint32_t)], 0x17A, buf);
		}

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		{
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			Thunk_631E90(thread, pair);
		}

	GATE10:
		{
			const int r = gate(10);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		{
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			uint32_t out5B9 = 0;
			if (node40)
				node40->GetScriptEntityPropertyValue(0x5B9, (uint8_t*)&out5B9);
			if (out5B9 != 0)
			{
				node->_86B4B0(0x24);
				params[0x9C / sizeof(uint32_t)] = 0;
			}
		}
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13B (@0x7EE9F0,
	//  objdump): runs Helper_7EE340 into a temp; a nonzero
	//  result goes straight to the tail decrease. Otherwise
	//  journals 0x21, zeroes params+0x90; when the
	//  CacheScriptNode params+0x254 node's params+0x90 word is
	//  nonzero (or the node is disabled, @0x88C8D0), zeroes
	//  thread local slot 0; journals 0x25, zeroes params+0xA0;
	//  tail decrease (@0x48CD50).
	static void State_7EE9F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7EE340(thread, &tmp);
		if (tmp == 0 && node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0x21);
			params[0x90 / sizeof(uint32_t)] = 0;
			bool zeroSlot = true;
			if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) == 0)
			{
				bool disabled = false;
				node->IsDisabled(&disabled);
				zeroSlot = !disabled;
			}
			if (zeroSlot)
				thread->CurrentLocalSlot(0) = 0;
			node->_86B4B0(0x25);
			params[0xA0 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7EEAB0,
	//  objdump): clears params slots through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode — +0x90 (journal 0x21; a zeroed slot
	//  also journals 0x25 and zeroes params+0xA0), +0x94 (0x22),
	//  +0x98 (0x23), +0x6C (0x18) — then params+0x70 and
	//  params+0x80 through FilterListPairEraseTaggedForUnload
	//  (@0x62F310) with journals 0x19/0x19 and 0x1D/0x1D around
	//  each, deleting the +0x70/+0x80 list words
	//  (GlobalScriptsArray[65] Delete @0x8718D0) and storing
	//  pair[0] back; +0x74 (journal 0x1A) and +0x7C (0x1C) clear
	//  in between. A saved callstack ref bails to the tail
	//  decrease between slots; tail decrease (@0x48CD50).
	static void State_7EEAB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		auto clearSlot = [&](int offset, uint32_t journal) -> uint32_t
		{
			uint32_t pair[2] = {0, params[offset / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(journal);
			params[offset / sizeof(uint32_t)] = pair[0];
			return pair[0];
		};
		auto filterSlot = [&](int offset, uint32_t journal)
		{
			node->_86B4B0(journal);
			uint32_t pair[2] = {0, params[offset / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			node->_86B4B0(journal);
			if (list65)
				list65->Delete((char*)&params[offset / sizeof(uint32_t)]);
			params[offset / sizeof(uint32_t)] = pair[0];
		};

		const uint32_t cleared90 = clearSlot(0x90, 0x21);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (cleared90 == 0)
		{
			node->_86B4B0(0x25);
			params[0xA0 / sizeof(uint32_t)] = 0;
		}
		clearSlot(0x94, 0x22);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x98, 0x23);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x6C, 0x18);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		filterSlot(0x70, 0x19);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x74, 0x1A);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x7C, 0x1C);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		filterSlot(0x80, 0x1D);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7EED60,
	//  objdump): polls IsDisabled (@0x88C8D0); when
	//  ArgWord(args) == 0x13 and not disabled, clears the
	//  Sleeping bit and sets the frame-wait deadline to -1
	//  ([thread+0x34] &= ~0x1000000, [thread+0x30] = -1);
	//  tail decrease (@0x48CD50).
	static void State_7EED60(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		if (ArgWord(args) == 0x13 && !disabled)
			thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7EED10,
	//  objdump): when params+0xA0 is zero, runs Helper_7EE340
	//  into a temp, journals 0x25 and stores the result into
	//  params+0xA0; tail decrease (@0x48CD50).
	static void State_7EED10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0xA0 / sizeof(uint32_t)] == 0)
		{
			int tmp = 0;
			Helper_7EE340(thread, &tmp);
			node->_86B4B0(0x25);
			node->m_Parameters[0xA0 / sizeof(uint32_t)] = (uint32_t)tmp;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7EE9E0,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	//  Verified faithful: native @0x7ee9e0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7EE9E0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7EE990,
	//  objdump): when params+0x9C is zero and params+0xA0 is
	//  nonzero, stores method information pairing
	//  Handler_7EE910 -> Handler_7EE670 on this node with
	//  GlobalScriptsArray[99] (@0xA3B930) via the @0x48CE10
	//  wrapper (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7EE990(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (params && params[0x9C / sizeof(uint32_t)] == 0 &&
		    params[0xA0 / sizeof(uint32_t)] != 0)
		{
			thread->StoreMethodInformation(&Handler_7EE910, 0, &Handler_7EE670,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[99]);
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

	//  Purpose: poll one script-entity property word (@0x86A6A0
	//  GetScriptEntityPropertyValue); out zeroed first.
	static uint32_t PollWord_86A6A0(Node* node, const uint32_t propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue((int)propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first.
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: native tSTRING PerformOperation(1) comparison with
	//  the empty-string constant (@0x9B3356): true when the string
	//  word is empty. The repo StringType has no PerformOperation
	//  override, so this is modelled directly. A null word counts
	//  as empty (port-side guard; native dereferences it).
	static bool StringIsEmpty_631940(const uint32_t word)
	{
		const char* const text = (const char*)(uintptr_t)word;
		return !text || text[0] == '\0';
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

	//  Purpose: pair resolve @0x631940 (cdecl (thread, pair);
	//  pair[1] = node; pair[0] = result; called by Helper_7EE340
	//  under CommonTriggerScriptNode). GOG has the real body in
	//  place at the VA, so this is a full port:
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5, re-polled before every
	//     comparison as native: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the
	//     name resolve below; any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string; an
	//     empty name also needs 0x5B7 == 0xB, otherwise pair[0] = 0
	//     (native @0x631A84: `je find` on the op1 result, i.e. find
	//     when the name is non-empty). Then polls/journals 0x5B6
	//     again and finds that name below the base node (the parent
	//     for case 5, the CurrentScriptNode's scene for case 3),
	//     stores the result into 0x5B4 and gates on a saved
	//     callstack ref. 0x5B4 nonzero, or 0x5B7 in {0xB, 0xE},
	//     continues to the tail; otherwise pair[0] = 0;
	//   - tail: when the node has "ActionList" (@0x9C04D4),
	//     clears the 0x5B8 list (ListType op 3), walks the
	//     children that have the Cache params+0xD4 property and
	//     pushes those whose property word (index 1) is 0 or 2
	//     into the 0x5B8 list (ListType op 9); then, when the
	//     parent has "Reactivate" (@0x9C04C8), copies the
	//     parent's 0x5B9 word into the node's 0x5B9.
	//  pair[0] = 1 on the tail path and is left untouched on the
	//  callstack-ref returns. Null guards are port-side.
	static void Thunk_631940(ScriptThread* thread, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* const node = (Node*)(uintptr_t)pair[1];
		if (!node || !node->m_Parameters)
			return;

		uint32_t one = 1;
		node->CallPropertySetter(0x5B3, &one);
		uint32_t zero = 0;
		node->CallPropertySetter(0x5B4, &zero);

		//  0x631AA2 / 0x631BAE: name resolve shared by cases 3/5.
		//  Returns 0 = return without writing pair[0], 1 = pair[0]
		//  = 0, 2 = continue at the tail.
		auto doNameCase = [&](const bool fromScene) -> int
		{
			uint32_t word = PollWord_86A6A0(node, 0x5B6);
			node->_86BB80(0x5B6, &word);
			if (StringIsEmpty_631940(word) &&
			    PollWord_86A6A0(node, 0x5B7) != 0xB)
				return 1;

			Node* base = nullptr;
			if (fromScene)
			{
				Node* const current = ScriptThread::CurrentScriptNode;
				base = current ? (Node*)current->GetScene() : nullptr;
			}
			else
			{
				base = node->m_Parent;
			}

			const uint32_t word2 = PollWord_86A6A0(node, 0x5B6);
			node->_86BB80(0x5B6, &word2);
			int findArgs[2] = {0, (int)word2};
			if (base)
				base->FindNode_Impl(findArgs);
			const uint32_t found = (uint32_t)findArgs[0];
			node->CallPropertySetter(0x5B4, &found);

			if (thread && thread->HasCallStackRef())
				return 0;
			if (PollWord_86A6A0(node, 0x5B4) != 0)
				return 2;
			//  Native polls 0x5B7 twice (compared with 0xB, then
			//  0xE); the poll has no side effects, so two reads
			//  decide both.
			const uint32_t first5B7 = PollWord_86A6A0(node, 0x5B7);
			const uint32_t second5B7 = PollWord_86A6A0(node, 0x5B7);
			return (first5B7 == 0xB || second5B7 == 0xE) ? 2 : 1;
		};

		bool tail = false;
		int code = -1;
		switch (PollWord_86A6A0(node, 0x5B5))
		{
		case 0:
		{
			Node* const common = CommonScriptNode;
			const uint32_t word = (common && common->m_Parameters)
				? common->m_Parameters[0x84 / sizeof(uint32_t)] : 0;
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
			break;
		}
		case 1:
			zero = 0;
			node->CallPropertySetter(0x5B4, &zero);
			tail = true;
			break;
		case 2:
		{
			Node* const parent = node->m_Parent;
			const uint32_t word =
				(uint32_t)(uintptr_t)(parent ? parent->m_Parent : nullptr);
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
			break;
		}
		case 4:
		{
			Node* parent = node->m_Parent;
			parent = parent ? parent->m_Parent : nullptr;
			const uint32_t word =
				(uint32_t)(uintptr_t)(parent ? parent->m_Parent : nullptr);
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
			break;
		}
		case 3:
			code = doNameCase(true);
			break;
		case 5:
			code = doNameCase(false);
			break;
		default:
			tail = true;
			break;
		}

		if (code == 0)
			return;
		if (code == 1)
		{
			pair[0] = 0;
			return;
		}
		if (code == 2)
			tail = true;
		if (!tail)
			return;

		//  0x631CF2: tail.
		int actionArgs[2] = {0, (int)(uintptr_t)"ActionList"};
		node->HasProperty(actionArgs);
		if (actionArgs[0] != 0)
		{
			uint32_t list = PollWord_86A6A0(node, 0x5B8);
			node->_86BB80(0x5B8, &list);
			int* clearArgs[1] = {(int*)&list};
			if (GlobalScriptsArray[65])
				((DataType*)GlobalScriptsArray[65])->PerformOperation(3, clearArgs);

			for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
			{
				const uint32_t cacheProp = ParamWord(CacheScriptNode, 0xD4);
				int propArgs[2] = {0, (int)cacheProp};
				child->HasPropertyId(propArgs);
				if (propArgs[0] == 0)
					continue;

				uint32_t value = 0;
				PollWord_869E80(child, 1, value);
				if (value != 0)
				{
					PollWord_869E80(child, 1, value);
					if (value != 2)
						continue;
				}

				uint32_t itemList = PollWord_86A6A0(node, 0x5B8);
				node->_86BB80(0x5B8, &itemList);
				int pushArgs[2] = {(int)(uintptr_t)child, (int)(uintptr_t)&itemList};
				if (GlobalScriptsArray[65])
					((DataType*)GlobalScriptsArray[65])->PerformOperation(9, pushArgs);
			}

			Node* const parent = node->m_Parent;
			int reactArgs[2] = {0, (int)(uintptr_t)"Reactivate"};
			if (parent)
				parent->HasProperty(reactArgs);
			if (reactArgs[0] != 0)
			{
				const uint32_t value = PollWord_86A6A0(parent, 0x5B9);
				node->CallPropertySetter(0x5B9, &value);
			}
		}

		pair[0] = 1;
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

	//  Purpose: pair-activate helper @0x631E90 (cdecl (thread,
	//  pair); pair[0] = node; called by Handler_7EE670 state 9
	//  under CommonTriggerScriptNode). GOG has the real body in
	//  place at the VA. When the node's 0x5BA word is nonzero it
	//  re-reads it and sends script -5 with that word to the Cache
	//  params+0x254 node's params+0x3C node (gating on a callstack
	//  ref). Then, when the node has "APBonus" (@0x9C04E0) and its
	//  0x5BC word is positive, it fires TriggerGlobalScript 0x127
	//  with that word on the Cache params+0x268 node's params+0x20
	//  node. pair is not written. Null guards are port-side.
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

		int args[2] = {0, (int)(uintptr_t)"APBonus"};
		node->HasProperty(args);
		if (args[0] == 0)
			return;

		if ((int)PollWord_86A6A0(node, 0x5BC) <= 0)
			return;

		Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
		uint32_t value = PollWord_86A6A0(node, 0x5BC);
		if (target)
			target->TriggerGlobalScript(0x127, &value);
	}

	//  Purpose: pair helper @0x631F90 (cdecl (thread, pair);
	//  pair[0] = node; called by Handler_7EE670 state 0 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA: sets 0x5BE = 1 on the node, then, when its 0x5B5
	//  word is 1, copies the parent's (node->m_Parent) 0x5BF word
	//  into 0x5B4. pair is not written. Null guards are port-side
	//  (native dereferences the parent unchecked; a missing parent
	//  leaves the copied value 0).
	static void Thunk_631F90(ScriptThread*, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* const node = (Node*)(uintptr_t)pair[0];
		if (!node)
			return;

		uint32_t one = 1;
		node->CallPropertySetter(0x5BE, &one);
		if (PollWord_86A6A0(node, 0x5B5) != 1)
			return;

		uint32_t word = 0;
		Node* const parent = node->m_Parent;
		if (parent)
			word = PollWord_86A6A0(parent, 0x5BF);
		node->CallPropertySetter(0x5B4, &word);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: reset-resolve helper @0x7EE340 (cdecl (thread,
	//  &out); called by states 0x7EE9F0/0x7EED10): probes this
	//  node under CommonTriggerScriptNode through the SecuROM
	//  pair thunk @0x631940 (full port above); zero
	//  pair[0] writes *out = 0. Otherwise Helper_632060 runs
	//  (always pair[0] = 1 in the port's structural copy); a
	//  zero there also writes *out = 0. Then HasPropertyId
	//  (@0x86A130) on the params+0x90 object with CacheScriptNode
	//  params+0xAC: nonzero polls property 0x372 (@0x86A6A0) on
	//  it, journals 0x21 and stores the result back into
	//  params+0x90. Journals 0x17 and runs tSTRING op2 over
	//  {"", params+0x68}: zero result skips to the tail.
	//  Otherwise GetScene (@0x88C570), journal 0x17,
	//  FindNode_Impl (@0x88EB60) on the scene with
	//  {0, params+0x68}, journal 0x18, stores the found word
	//  into params+0x6C; a saved callstack ref returns without
	//  writing *out. Journals 0x19, runs list(entity) op3 over
	//  {0, params+0x70}, journals 0x1A, stores the
	//  params+0x6C-object +0x44 word into params+0x74, and
	//  walks that link chain ([next+0x34]): per link, tSTRING
	//  op2 over {"NodeCursor", GetName (@0x48C3E0)}; a nonzero
	//  result journals 0x19 and list-op9-pushes {link,
	//  params+0x70}. Tail: journal 0x1B, tSTRING op2 over
	//  {"", params+0x78}: zero result writes *out = 1.
	//  Otherwise GetScene, journal 0x1B, FindNode on the scene
	//  with {0, params+0x78}, journal 0x1C, stores the found
	//  word into params+0x7C; a saved callstack ref returns
	//  without writing *out. Journals 0x1D, list op3 over
	//  {0, params+0x80}, then walks the params+0x7C-object +0x44
	//  chain the same way (op9 pushes {link, params+0x80}).
	//  Writes *out = 1 on completion. Null guards are port-side
	//  (tSTRING op2 buffers zero-initialized per the
	//  Helper_632060 structural precedent).
	static void Helper_7EE340(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Thunk_631940(thread, pair);
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}
		uint32_t pair2[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Helper_632060(thread, pair2);
		if (pair2[0] == 0)
		{
			*out = 0;
			return;
		}

		{
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xAC)};
			Node* const obj90 = (Node*)(uintptr_t)params[0x90 / sizeof(uint32_t)];
			if (obj90)
				((Entity*)obj90)->HasPropertyId(hasBuf);
			if (hasBuf[0] != 0 && obj90)
			{
				uint32_t out372 = 0;
				obj90->GetScriptEntityPropertyValue(0x372, (uint8_t*)&out372);
				node->_86B4B0(0x21);
				params[0x90 / sizeof(uint32_t)] = out372;
			}
		}

		node->_86B4B0(0x17);
		{
			int strBuf[3] = {0, (int)(uintptr_t)"", (int)params[0x68 / sizeof(uint32_t)]};
			if (tSTRING)
				tSTRING->PerformOperation(2, strBuf);
			if (strBuf[0] != 0)
			{
				Entity* const scene = node->GetScene();
				node->_86B4B0(0x17);
				int findArgs[2] = {0, (int)params[0x68 / sizeof(uint32_t)]};
				if (scene)
					((Node*)scene)->FindNode_Impl(findArgs);
				const uint32_t found = (uint32_t)findArgs[0];
				node->_86B4B0(0x18);
				params[0x6C / sizeof(uint32_t)] = found;
				if (thread->HasCallStackRef())
					return;
				node->_86B4B0(0x19);
				{
					int* pp3[1] = {(int*)&params[0x70 / sizeof(uint32_t)]};
					if (list65)
						list65->PerformOperation(3, pp3);
				}
				uint32_t link = 0;
				{
					const uint32_t obj6C = params[0x6C / sizeof(uint32_t)];
					if (obj6C)
						link = *(const uint32_t*)(uintptr_t)(obj6C + 0x44);
				}
				node->_86B4B0(0x1A);
				params[0x74 / sizeof(uint32_t)] = link;
				while (link != 0)
				{
					Node* const linkNode = (Node*)(uintptr_t)link;
					const char* const linkName = linkNode->GetName();
					int strBuf2[3] = {0, (int)(uintptr_t)"NodeCursor",
					                  (int)(uintptr_t)linkName};
					if (tSTRING)
						tSTRING->PerformOperation(2, strBuf2);
					if (strBuf2[0] != 0)
					{
						node->_86B4B0(0x19);
						int buf9[2] = { (int)link,
						                (int)(uintptr_t)&params[0x70 / sizeof(uint32_t)] };
						if (list65)
							list65->PerformOperation(9, buf9);
					}
					link = *(const uint32_t*)(uintptr_t)(link + 0x34);
				}
			}
		}

		node->_86B4B0(0x1B);
		{
			int strBuf[3] = {0, (int)(uintptr_t)"", (int)params[0x78 / sizeof(uint32_t)]};
			if (tSTRING)
				tSTRING->PerformOperation(2, strBuf);
			if (strBuf[0] != 0)
			{
				Entity* const scene = node->GetScene();
				node->_86B4B0(0x1B);
				int findArgs[2] = {0, (int)params[0x78 / sizeof(uint32_t)]};
				if (scene)
					((Node*)scene)->FindNode_Impl(findArgs);
				const uint32_t found = (uint32_t)findArgs[0];
				node->_86B4B0(0x1C);
				params[0x7C / sizeof(uint32_t)] = found;
				if (thread->HasCallStackRef())
					return;
				node->_86B4B0(0x1D);
				{
					int* pp3[1] = {(int*)&params[0x80 / sizeof(uint32_t)]};
					if (list65)
						list65->PerformOperation(3, pp3);
				}
				uint32_t link = 0;
				{
					const uint32_t obj7C = params[0x7C / sizeof(uint32_t)];
					if (obj7C)
						link = *(const uint32_t*)(uintptr_t)(obj7C + 0x44);
				}
				while (link != 0)
				{
					Node* const linkNode = (Node*)(uintptr_t)link;
					const char* const linkName = linkNode->GetName();
					int strBuf2[3] = {0, (int)(uintptr_t)"NodeCursor",
					                  (int)(uintptr_t)linkName};
					if (tSTRING)
						tSTRING->PerformOperation(2, strBuf2);
					if (strBuf2[0] != 0)
					{
						node->_86B4B0(0x1D);
						int buf9[2] = { (int)link,
						                (int)(uintptr_t)&params[0x80 / sizeof(uint32_t)] };
						if (list65)
							list65->PerformOperation(9, buf9);
					}
					link = *(const uint32_t*)(uintptr_t)(link + 0x34);
				}
			}
		}
		*out = 1;
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Reset_Character", "Node", false, true);

		//  *(inst+0x60) = 0x7EE910 (native ctor).
		inst->SetField60(&Handler_7EE910);

		inst->AddMember(0x5b7, (char*)"31", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"3", 0);
		inst->AddMember(0x5b6, (char*)"", 0);
		inst->AddMember(0x285, nullptr, 0);
		inst->AddMember(0x28e, nullptr, 0);
		inst->AddMember(0x28f, (char*)"1", 0);
		inst->AddMember(0x2a0, (char*)"1", 0);
		inst->AddMember(0x2a1, (char*)"1", 0);
		inst->AddMember(0x2a2, (char*)"0", 0);
		inst->AddMember(0x2a6, (char*)"0", 0);
		inst->AddMember(0x2a7, (char*)"0", 0);
		inst->AddMember(0x29f, (char*)"100.000000", 0);
		inst->AddMember(0x2a8, (char*)"1", 0);
		inst->AddMember(0x290, (char*)"0.000000", 0);
		inst->AddMember(0x293, (char*)"false", 0);
		inst->AddMember(0x294, (char*)"0", 0);
		inst->AddMember(0x295, (char*)"false", 0);
		inst->AddMember(0x296, (char*)"false", 0);
		inst->AddMember(0x297, (char*)"false", 0);
		inst->AddMember(0x298, (char*)"0", 0);
		inst->AddMember(0x299, (char*)"0", 0);
		inst->AddMember(0x29a, (char*)"false", 0);
		inst->AddMember(0x89f, nullptr, 0);
		inst->AddMember(0x8a0, nullptr, 0);
		inst->AddMember(0x8a1, nullptr, 0);
		inst->AddMember(0x8a2, nullptr, 0);
		inst->AddMember(0x8a3, nullptr, 0);
		inst->AddMember(0x8a4, nullptr, 0);
		inst->AddMember(0x8a5, nullptr, 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);

		inst->AddMethod(0x13b, &Handler_7EE910, &State_7EE9F0);
		inst->AddMethod(0x13c, &Handler_7EE910, &State_7EEAB0);
		inst->AddMethod(0x1a0, &Handler_7EE910, &State_7EED60);
		inst->AddMethod(0x1d7, &Handler_7EE910, &State_7EED10);
		inst->AddMethod(0x1e7, &Handler_7EE910, &State_7EE9E0);
		inst->AddMethod(0x1fb, &Handler_7EE910, &State_7EE990);

		inst->AddLocal(&Handler_7EE910, tINTEGER);
		inst->AddLocal(&Handler_7EE670, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Reset_Character::Create();
