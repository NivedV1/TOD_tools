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
	//  CommonTriggerScriptNode (documented no-op stub, pair
	//  {0, node} in the port) into the state-1 gate. Gates call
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
	//  (documented no-op stub) and the pop(10) gate (state 10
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
			uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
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
			uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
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
	//  pair thunk @0x631940 (documented no-op stub above); zero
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
