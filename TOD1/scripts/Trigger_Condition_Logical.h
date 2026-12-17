// Trigger_Condition_Logical script class. Native ctor @0x7F8A90: Scriptbaked
// ctor 0x48A530 ("Trigger_Condition_Logical", "Node", 0, 1),
// field_60 = 0x7F8050, 18 AddMember calls (native order),
// 8 AddMethod calls (push order state, thread, id) and
// 3 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7F8050, state 0x7F88F0
//   method 0x13b: thread 0x7F8050, state 0x7F80D0
//   method 0x13c: thread 0x7F8050, state 0x7F8150
//   method 0x13e: thread 0x7F82C0, state 0x7F85A0
//   method 0x13e: thread 0x7F8050, state 0x7F8290
//   method 0x144: thread 0x7F8050, state 0x7F8250
//   method 0x1d7: thread 0x7F8050, state 0x7F8980
//   method 0x222: thread 0x7F8050, state 0x7F8A10
class Trigger_Condition_Logical : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x7F8050
	//  (field_60; AddLocal (tINTEGER)/(tTRUTH) proc; thread
	//  handler for methods 0x13A/0x13B/0x13C/0x13E/0x144/
	//  0x1D7/0x222, objdump): states 1/2 pop-wait via
	//  @0x48E8F0(2) when a saved callstack ref exists (-1 and
	//  the default state subtract 2 from the stack size word
	//  and pop the callstack, 1 returns); state 0 adjusts the
	//  stack by 2 (@0x48E6A0) into the park epilogue (state=1,
	//  sleep flags, scene-time read, sleep-until -1).
	static void Handler_7F8050(ScriptThread* thread)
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

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: logical thread handler @0x7F82C0 (thread
	//  handler for method 0x13E; AddLocal (tTRUTH) proc):
	//  8-state machine on the current stack element's
	//  m_Current (jump table @0x7F857C). State 0 adjusts by 1,
	//  zeroes slot0; params+0x14 == 7/8 with params+0x28 ==
	//  params+0x38 (both nonzero) pops (decrement + pop);
	//  otherwise journals 0xE, sets slot0 = 1, params+0x40 =
	//  (params+0x44 == 0), runs the @0x631E90 pair thunk under
	//  CommonTriggerScriptNode (full port below, pair {node, 0}),
	//  then the state-1 gate. State 1
	//  gates pop(1) (PopFromStackAndSetCurrent @0x48E8F0 when
	//  a saved callstack ref exists; -1 pops, 1 returns),
	//  triggers 0x219 on the node+0x40 object with
	//  {params+0x38 word, params+0x3C word} and falls into
	//  the state-2 gate. State 2 gates pop(2) into state 3 +
	//  frame wait (Scene counters by SceneTimeSynced).
	//  States 3/4 gate pop(4): params+0x14 toggles
	//  0xD<->0xC, 0xF<->0xE, 0x11<->0x12 (journal 3, new mode,
	//  journal 0xF, params+0x44 = (old params+0x44 == 0)) into
	//  state 6 + SetSleepTime(-1.0f, false); other modes send
	//  -5 to the CacheScriptNode params+0x254 node's
	//  params+0x1C object with {0, this node}, then the
	//  pop(5) gate (state 5) into the same sleep. States 6/7
	//  return cleanly. Gates use decrements on pop paths as
	//  noted; the pop exit decrements the stack size once.
	static void Handler_7F82C0(ScriptThread* thread)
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
			thread->StackSlotAt(slotOffset) = 0;
			const uint32_t mode14 = params[0x14 / sizeof(uint32_t)];
			if ((mode14 == 7 || mode14 == 8) &&
			    params[0x28 / sizeof(uint32_t)] != 0 &&
			    params[0x28 / sizeof(uint32_t)] != params[0x38 / sizeof(uint32_t)])
			{
				popExit();
				return;
			}
			node->_86B4B0(0xE);
			thread->StackSlotAt(slotOffset) = 1;
			params[0x40 / sizeof(uint32_t)] =
				params[0x44 / sizeof(uint32_t)] == 0 ? 1 : 0;
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			Thunk_631E90(thread, pair);
			goto GATE1;
		}

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3:
		case 4: goto GATE4;
		case 5: goto GATE5;
		case 6:
		case 7:
			return;

		default:
			popExit();
			return;
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			int buf[2] = { (int)params[0x38 / sizeof(uint32_t)],
			               (int)params[0x3C / sizeof(uint32_t)] };
			Trig86A340(node40, 0x219, buf);
		}
		goto GATE2;

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t mode14 = params[0x14 / sizeof(uint32_t)];
			auto toggle = [&](uint32_t from, uint32_t to)
			{
				node->_86B4B0(3);
				params[0x14 / sizeof(uint32_t)] = to;
				node->_86B4B0(0xF);
				params[0x44 / sizeof(uint32_t)] =
					params[0x44 / sizeof(uint32_t)] == 0 ? 1 : 0;
			};
			if (mode14 == 0xD) { toggle(0xD, 0xC); goto SLEEP6; }
			if (mode14 == 0xC) { toggle(0xC, 0xD); goto SLEEP6; }
			if (mode14 == 0xF) { toggle(0xF, 0xE); goto SLEEP6; }
			if (mode14 == 0xE) { toggle(0xE, 0xF); goto SLEEP6; }
			if (mode14 == 0x11) { toggle(0x11, 0x12); goto SLEEP6; }
			if (mode14 == 0x12) { toggle(0x12, 0x11); goto SLEEP6; }
			{
				int buf[2] = {0, (int)(uintptr_t)node};
				SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1C),
				                 -5, buf);
			}
			goto GATE5;
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SLEEP6:
		thread->GetCurrentStackElement()->m_Current = 6;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: paired state for method 0x13A (@0x7F88F0,
	//  objdump): runs Helper_7F8620 into a temp; a nonzero
	//  result goes straight to the tail decrease. Otherwise,
	//  when the CacheScriptNode params+0x254 node's
	//  params+0x90 word is nonzero (or the node is disabled,
	//  @0x88C8D0), zeroes thread local slot 0; tail decrease
	//  (@0x48CD50).
	static void State_7F88F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7F8620(thread, &tmp);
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

	//  Purpose: paired state for method 0x13B (@0x7F80D0,
	//  objdump): params+0x14 == 0x10 sends script -5
	//  (@0x869E60) to the CacheScriptNode params+0x2B0 object
	//  with {this node, params+0x1C word} (saved-ref bail to
	//  the tail decrease); then always sends -6 to the
	//  CacheScriptNode params+0x254 node's params+0x1C object
	//  with {0, this node}; tail decrease (@0x48CD50).
	static void State_7F80D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			if (params[0x14 / sizeof(uint32_t)] == 0x10)
			{
				int buf[2] = { (int)(uintptr_t)node,
				               (int)params[0x1C / sizeof(uint32_t)] };
				SendScript869E60(ParamNode(CacheScriptNode, 0x2B0), -5, buf);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			int buf2[2] = {0, (int)(uintptr_t)node};
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1C),
			                 -6, buf2);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7F8150,
	//  objdump): clears params slots through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode — +0x28 (journal 8), +0x2C (9), +0x30
	//  (0xA), +0x38 (0xC) — writing each pair[0] back, with a
	//  saved-callstack-ref bail to the tail decrease between
	//  slots; tail decrease (@0x48CD50).
	static void State_7F8150(ScriptThread* thread, void*)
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

		clearSlot(0x28, 8);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x2C, 9);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x30, 0xA);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x38, 0xC);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x7F85A0,
	//  objdump): sends script -6 (@0x869E60) to the
	//  CacheScriptNode params+0x254 node's params+0x1C object
	//  with {0, this node}; a saved callstack ref goes to the
	//  tail decrease. Otherwise journals 7, zeroes
	//  params+0x24 (journal 0xE), stores params+0x44 into
	//  params+0x40 and stores method information pairing
	//  Handler_7F82C0 -> null on this node with a null baked
	//  dummy (field_4 = -1, @0x48CDF0); tail decrease
	//  (@0x48CD50).
	static void State_7F85A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			int buf[2] = {0, (int)(uintptr_t)node};
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1C),
			                 -6, buf);
			if (!thread->HasCallStackRef())
			{
				node->_86B4B0(7);
				params[0x24 / sizeof(uint32_t)] = 0;
				node->_86B4B0(0xE);
				params[0x40 / sizeof(uint32_t)] = params[0x44 / sizeof(uint32_t)];
				thread->StoreMethodInformation(&Handler_7F82C0, -1, nullptr,
				                               node, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x7F8290,
	//  objdump): journals 0xE on this node, zeroes
	//  params+0x40; tail decrease (@0x48CD50).
	static void State_7F8290(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0xE);
			node->m_Parameters[0x40 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x7F8250,
	//  objdump): sends script -5 (@0x869E60) to the
	//  CacheScriptNode params+0x254 node's params+0x1C object
	//  with {this node} (single-word buffer at the pushed
	//  stack slot); tail decrease (@0x48CD50).
	static void State_7F8250(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int buf[1] = { (int)(uintptr_t)node };
		SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1C),
		                 -5, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7F8980,
	//  objdump): when params+0x28 is nonzero, tail decrease
	//  only. Otherwise stores params+0x40 into thread local
	//  slot 1, runs Helper_7F8620 into a temp, journals 0xE
	//  and stores slot 1 back into params+0x40; a zero temp
	//  decreases and returns; a zero restored word stores
	//  method information pairing Handler_7F8050 -> null on
	//  this node with a null baked dummy (field_4 = -1,
	//  @0x48CDF0) when slot 1 is zero; tail decrease
	//  (@0x48CD50).
	static void State_7F8980(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters ||
		    node->m_Parameters[0x28 / sizeof(uint32_t)] != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		thread->CurrentLocalSlot(1) = (int)params[0x40 / sizeof(uint32_t)];
		int tmp = 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_7F8620(thread, &tmp);
		node->_86B4B0(0xE);
		params[0x40 / sizeof(uint32_t)] = (uint32_t)thread->CurrentLocalSlot(1);
		if (tmp != 0 && thread->CurrentLocalSlot(1) == 0)
		{
			thread->StoreMethodInformation(&Handler_7F8050, -1, nullptr,
			                               node, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x222 (@0x7F8A10,
	//  objdump): polls IsDisabled (@0x88C8D0); disabled goes
	//  to the tail decrease. Otherwise journals 7,
	//  increments params+0x24 (stored unconditionally); when
	//  the new value reaches params+0x18 word, journals 0xC,
	//  stores ArgWord(args) into params+0x38 and stores
	//  method information pairing Handler_7F8050 ->
	//  Handler_7F82C0 on this node with
	//  GlobalScriptsArray[183] (@0xA3BA80) via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7F8A10(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		if (!disabled && node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(7);
			const uint32_t incremented = params[0x24 / sizeof(uint32_t)] + 1;
			params[0x24 / sizeof(uint32_t)] = incremented;
			if ((int32_t)incremented >= (int32_t)params[0x18 / sizeof(uint32_t)])
			{
				node->_86B4B0(0xC);
				params[0x38 / sizeof(uint32_t)] = ArgWord(args);
				thread->StoreMethodInformation(&Handler_7F8050, 0, &Handler_7F82C0,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[183]);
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
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (camera_basic_ai PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll one entity property word (@0x86A6A0
	//  GetScriptEntityPropertyValue) and return it (zeroed first;
	//  Trigger_Activate_Prop PollWord_86A6A0 precedent). Null guards
	//  are port-side (native dereferences unchecked).
	static uint32_t PollWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: model the native tSTRING PerformOperation(1) used by
	//  @0x631940: true when the string word is empty (the native
	//  compares against @0x9B3356; the repo StringType has no
	//  PerformOperation override, Trigger_Activate_Prop
	//  StringIsEmpty_631940 precedent). A null word counts as empty
	//  (port-side guard; native dereferences it).
	static bool StringIsEmpty_631940(const uint32_t word)
	{
		const char* text = (const char*)(uintptr_t)word;
		return !text || text[0] == '\0';
	}

	//  Purpose: run one operation of GlobalScriptsArray[65]
	//  (list(entity), @0xA3B8A8) through the DataType virtual so the
	//  port's ListType implementation owns the params layout
	//  (Trigger_Activate_Prop ListOp_Entity precedent).
	static void ListOp_Entity(const int operationId, uint32_t* params)
	{
		if (GlobalScriptsArray[65])
			((DataType*)GlobalScriptsArray[65])->PerformOperation(operationId, params);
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

	//  Purpose: prop-target pair resolve @0x631940 (cdecl (thread,
	//  pair); pair[1] = node). GOG has the real body in place at the
	//  VA (the old dump's SecuROM slot jump is gone), so this is a
	//  full port (Trigger_Activate_Prop VmPair_631940 precedent,
	//  re-verified @0x631940):
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5, re-polled before every
	//     comparison as native: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the name
	//     resolve below; any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string; an
	//     EMPTY name also needs 0x5B7 == 0xB, otherwise pair[0] = 0.
	//     Then finds that name below the base node (the parent for
	//     case 5, the CurrentScriptNode's scene for case 3), stores
	//     the result into 0x5B4 and gates on a saved callstack ref.
	//     0x5B4 nonzero, or 0x5B7 in {0xB, 0xE}, continues to the
	//     tail; otherwise pair[0] = 0;
	//   - tail: when the node has "ActionList" (@0x9C04D4,
	//     @0x86A0E0), clears the 0x5B8 list (ListType op 3), walks the
	//     children that have the Cache params+0xD4 property
	//     (@0x86A130) and pushes those whose property word (index ebx)
	//     is 0 or 2 into the 0x5B8 list (ListType op 9); then, when
	//     the parent has "Reactivate" (@0x9C04C8), copies the parent's
	//     0x5B9 word into the node's 0x5B9.
	//  pair[0] is written as ebx or 0 and left untouched on the
	//  callstack-ref returns. ebx is 1 on every reachable write
	//  (@0x631CED restores it), the 0xB flag only distinguishing the
	//  case-3/5 name gate. Null guards are port-side.
	static void Thunk_631940(ScriptThread* thread, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[1];
		if (!node || !node->m_Parameters)
			return;

		uint32_t one = 1;
		node->CallPropertySetter(0x5B3, &one);
		uint32_t zero = 0;
		node->CallPropertySetter(0x5B4, &zero);

		uint32_t ebx = 1;
		bool tail = false;

		//  0x631AA2 / 0x631BAE: name resolve shared by cases 3/5.
		//  Returns 0 = return without writing pair[0], 1 = pair[0]
		//  = 0, 2 = continue at the tail with ebx = 1.
		auto doPropCase = [&](const bool fromScene) -> int
		{
			uint32_t word = PollWord_86A6A0(node, 0x5B6);
			node->_86BB80(0x5B6, &word);
			ebx = 0xB;
			if (StringIsEmpty_631940(word) &&
			    PollWord_86A6A0(node, 0x5B7) != ebx)
				return 1;

			Node* base = nullptr;
			if (fromScene)
			{
				Node* current = ScriptThread::CurrentScriptNode;
				base = current ? (Node*)current->GetScene() : nullptr;
			}
			else
			{
				base = node->m_Parent;
			}

			int findArgs[2] = {0, (int)word};
			if (base)
				base->FindNode_Impl(findArgs);
			const uint32_t found = (uint32_t)findArgs[0];
			node->CallPropertySetter(0x5B4, &found);

			if (thread && thread->HasCallStackRef())
				return 0;
			if (PollWord_86A6A0(node, 0x5B4) != 0)
				return 2;
			const uint32_t v7a = PollWord_86A6A0(node, 0x5B7);
			const uint32_t v7b = PollWord_86A6A0(node, 0x5B7);
			return (v7a == 0xB || v7b == 0xE) ? 2 : 1;
		};

		int code = -1;
		if (PollWord_86A6A0(node, 0x5B5) == 0)
		{
			Node* common = CommonScriptNode;
			uint32_t word = (common && common->m_Parameters)
				? common->m_Parameters[0x84 / sizeof(uint32_t)] : 0;
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 1)
		{
			zero = 0;
			node->CallPropertySetter(0x5B4, &zero);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 2)
		{
			Node* parent = node->m_Parent;
			uint32_t word = (uint32_t)(uintptr_t)(parent ? parent->m_Parent : nullptr);
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 4)
		{
			Node* parent = node->m_Parent;
			parent = parent ? parent->m_Parent : nullptr;
			uint32_t word = (uint32_t)(uintptr_t)(parent ? parent->m_Parent : nullptr);
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 3)
			code = doPropCase(true);
		else if (PollWord_86A6A0(node, 0x5B5) == 5)
			code = doPropCase(false);
		else
			tail = true;

		if (code == 0)
			return;
		if (code == 1)
		{
			pair[0] = 0;
			return;
		}
		if (code == 2)
		{
			ebx = 1;
			tail = true;
		}
		if (!tail)
			return;

		//  0x631CF2: tail.
		int args[2] = {0, (int)(uintptr_t)"ActionList"};
		node->HasProperty(args);
		if (args[0] != 0)
		{
			uint32_t list = PollWord_86A6A0(node, 0x5B8);
			node->_86BB80(0x5B8, &list);
			uint32_t clearParams[2] = {list, 0};
			ListOp_Entity(3, clearParams);

			for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
			{
				Node* cache = CacheScriptNode;
				const uint32_t cacheProp = (cache && cache->m_Parameters)
					? cache->m_Parameters[0xD4 / sizeof(uint32_t)] : 0;
				int propArgs[2] = {0, (int)cacheProp};
				child->HasPropertyId(propArgs);
				if (propArgs[0] == 0)
					continue;

				uint32_t value = 0;
				PollWord_869E80(child, ebx, value);
				if (value != 0)
				{
					PollWord_869E80(child, ebx, value);
					if (value != 2)
						continue;
				}

				uint32_t itemList = PollWord_86A6A0(node, 0x5B8);
				node->_86BB80(0x5B8, &itemList);
				uint32_t pushParams[2] = {(uint32_t)(uintptr_t)child, itemList};
				ListOp_Entity(9, pushParams);
			}

			Node* parent = node->m_Parent;
			int reactArgs[2] = {0, (int)(uintptr_t)"Reactivate"};
			if (parent)
				parent->HasProperty(reactArgs);
			if (reactArgs[0] != 0)
			{
				const uint32_t value = PollWord_86A6A0(parent, 0x5B9);
				node->CallPropertySetter(0x5B9, &value);
			}
		}

		pair[0] = ebx;
	}

	//  Purpose: name-resolve pair helper @0x632060 (cdecl
	//  (thread, pair); pair[1] = node): reads the raw node+0x44
	//  word of pair[1], pools its name (@488290), runs tSTRING
	//  PerformOperation 8/7 on the name word and, when the index
	//  result exceeds 10, operations 10/1 (the latter against
	//  the "actionsound" literal); when the operation-10 word is
	//  nonzero it calls CallPropertySetter(0x5BA, {0, node+0x44
	//  word}) on pair[1]. Always writes pair[0] = 1 and frees the
	//  pooled name (@4778D0) on exit. The tSTRING ops are modelled
	//  directly (length > 10 and the first 11 chars equal
	//  "actionsound") because the repo StringType has no
	//  PerformOperation override (Trigger_Activate_Prop
	//  Helper_632060 precedent; native body re-checked @0x632060).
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

				//  tSTRING ops 8/7/10/1 modelled directly (the repo
				//  StringType has no PerformOperation override;
				//  Trigger_Activate_Prop Helper_632060 precedent):
				//  a name longer than 10 chars whose first 11 chars
				//  equal "actionsound" (@0x9C04E8) fires the 0x5BA
				//  setter with the raw node+0x44 word.
				if (nameWord &&
				    std::strlen((const char*)(uintptr_t)nameWord) > 10 &&
				    std::strncmp((const char*)(uintptr_t)nameWord,
				                 "actionsound", 11) == 0)
				{
					uint32_t setterValue = node44;
					pairNode->CallPropertySetter(0x5BA, &setterValue);
				}
			}
		}
		ReleaseStringWord_4778D0(nameWord);
		if (pair)
			pair[0] = 1;
	}

	//  Purpose: prop-activate pair helper @0x631E90 (cdecl
	//  (thread, pair); pair[0] = node; called by Handler_7F82C0 after
	//  the pop(4) gate under CommonTriggerScriptNode). GOG has the
	//  real body in place at the VA. When the node's 0x5BA word is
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
		Node* node = (Node*)(uintptr_t)pair[0];
		if (!node)
			return;

		if (PollWord_86A6A0(node, 0x5BA) != 0)
		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C);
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

		Node* target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
		uint32_t value = PollWord_86A6A0(node, 0x5BC);
		if (target)
			target->TriggerGlobalScript(0x127, &value);
	}

	//  Purpose: modelled advance step of the native @0x629A10
	//  pair helper (SecuROM-thunked entry; TargetVisibilityCtrl
	//  AdvanceNode_629A10 precedent): pair[0] = pair[1]
	//  unchanged, unless pair[1]'s name is "NodeCursor"
	//  (@0x9C0204), in which case its next sibling. Called by
	//  Helper_7F7FA0 under a temporary CommonScriptNode swap.
	static void Pair_629A10(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const input = (Node*)(uintptr_t)pair[1];
		if (!input)
		{
			pair[0] = 0;
			return;
		}
		const char* const name = input->GetName();
		if (name && std::strcmp(name, "NodeCursor") == 0)
			pair[0] = (uint32_t)(uintptr_t)input->m_NextSibling;
		else
			pair[0] = pair[1];
	}

	//  Purpose: logical chain helper @0x7F7FA0 (cdecl (thread,
	//  0); called by Helper_7F8620's mode-6 arm): pair[1] =
	//  node+0x44 word, CurrentScriptNode = CommonScriptNode,
	//  Pair_629A10 advance; a saved callstack ref returns.
	//  Zero result returns. Loop: poll property 0 on the
	//  result node, params+0x48 |= poll result (journal 0x10
	//  on the result node first), pair[1] = result+0x34 word,
	//  Pair_629A10 again under CommonScriptNode; saved-ref
	//  bail exits; zero result exits; otherwise repeats.
	static void Helper_7F7FA0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;

		uint32_t pair[2] = {0, *(const uint32_t*)((const char*)node + 0x44)};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Pair_629A10(thread, pair);
		uint32_t link = pair[0];
		if (thread->HasCallStackRef() || link == 0)
			return;
		while (link != 0)
		{
			Node* const linkNode = (Node*)(uintptr_t)link;
			uint32_t poll0 = 0;
			PollWord_869E80(linkNode, 0, poll0);
			linkNode->_86B4B0(0x10);
			params[0x48 / sizeof(uint32_t)] |= poll0;
			uint32_t pair2[2] = {0, *(const uint32_t*)(uintptr_t)(link + 0x34)};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Pair_629A10(thread, pair2);
			if (thread->HasCallStackRef())
				return;
			link = pair2[0];
		}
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

	//  Purpose: logical resolve helper @0x7F8620 (cdecl
	//  (thread, &out); called by states 0x7F88F0/0x7F8980):
	//  mode = params+0x14. Mode 3 journals 0xF, sets
	//  params+0x44 = 1, journals 3, sets params+0x14 = 2.
	//  Then (result slot starts 0): Cache25C params+0x38
	//  word signed > -1 indexes the params+0x1C chain
	//  (GSA[290] scale, journal 4 on CacheScriptNode twice):
	//  a zero +8 word or a matching params+0x1C-chain element
	//  +8 word vs result flag 1 stores result = 1. Mode
	//  toggles: params+0x14 == 0xC with result 0 journals
	//  0xF/3, params+0x44 = 1, params+0x14 = 0xD;
	//  params+0x14 == 0xD with result nonzero journals
	//  0xF/3, params+0x44 = 1, params+0x14 = 0xC;
	//  params+0x14 == 0xE with Cache268 params+0x10 zero
	//  journals 0xF/3, params+0x44 = 1, params+0x14 = 0xF;
	//  params+0x14 == 0xF with that word nonzero journals
	//  0xF/3, params+0x44 = 1, params+0x14 = 0xE;
	//  params+0x14 == 0x12 journals 0xF/3, params+0x44 = 1,
	//  params+0x14 = 0x11. Journals 0xE, params+0x40 =
	//  params+0x44; params+0x14 == 0x1B with Cache params+0xA4
	//  zero journals 0xE again and params+0x40 = 1. Then
	//  Helper_632060 under CommonTriggerScriptNode (native
	//  pair[1] = this node; always pair[0] = 1 in the port's
	//  structural copy): zero writes *out = 0. Journals 2,
	//  tSTRING op2 over {"", params+0x10}: zero result goes
	//  to the mode check. Otherwise GetScene (@0x88C570),
	//  journal 2, FindNode_Impl (@0x88EB60) on the scene with
	//  {0, params+0x10}, journal 8, stores the found word
	//  into params+0x28; a saved callstack ref returns
	//  without writing *out; zero found writes *out = 0;
	//  nonzero sets the result flag 1 into the mode check.
	//  Mode check: params+0x14 == 6 runs Helper_7F7FA0 under
	//  this node (saved-ref bail returns unwritten); writes
	//  *out = result flag. Null guards are port-side.
	static void Helper_7F8620(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list290 = (DataType*)GlobalScriptsArray[290];

		if (params[0x14 / sizeof(uint32_t)] == 3)
		{
			node->_86B4B0(0xF);
			params[0x44 / sizeof(uint32_t)] = 1;
			node->_86B4B0(3);
			params[0x14 / sizeof(uint32_t)] = 2;
		}

		int32_t result = 0;
		{
			Node* const cache25C = ParamNode(CacheScriptNode, 0x25C);
			const int32_t word38 = (int32_t)ParamWord(cache25C, 0x38);
			if (word38 > -1)
			{
				Node* const chain25C = (Node*)(uintptr_t)word38;
				(void)chain25C;
				const uint32_t word1C = ParamWord(cache25C, 0x1C);
				if (cache25C)
					cache25C->_86B4B0(4);
				uint32_t elemA = 0;
				{
					const int32_t scale = ListElemSize(list290);
					const uint32_t mid = word1C
						? *(const uint32_t*)(uintptr_t)(word1C + 4) : 0;
					const uint32_t base = mid
						? *(const uint32_t*)(uintptr_t)(mid + 4) : 0;
					if (base)
						elemA = *(const uint32_t*)(uintptr_t)(
							base + (uint32_t)(scale * word38) * 4);
				}
				if (elemA == 0 ||
				    *(const uint32_t*)(uintptr_t)(elemA + 8) == 0)
				{
					result = 1;
				}
				else
				{
					if (cache25C)
						cache25C->_86B4B0(4);
					uint32_t elemB = 0;
					{
						const int32_t scale = ListElemSize(list290);
						const uint32_t mid = word1C
							? *(const uint32_t*)(uintptr_t)(word1C + 4) : 0;
						const uint32_t base = mid
							? *(const uint32_t*)(uintptr_t)(mid + 4) : 0;
						if (base)
							elemB = *(const uint32_t*)(uintptr_t)(
								base + (uint32_t)(scale * word38) * 4);
					}
					if (elemB && *(const uint32_t*)(uintptr_t)(elemB + 8) == 1)
						result = 1;
				}
			}
		}

		if (params[0x14 / sizeof(uint32_t)] == 0xC && result == 0)
		{
			node->_86B4B0(0xF);
			params[0x44 / sizeof(uint32_t)] = 1;
			node->_86B4B0(3);
			params[0x14 / sizeof(uint32_t)] = 0xD;
		}
		if (params[0x14 / sizeof(uint32_t)] == 0xD && result != 0)
		{
			node->_86B4B0(0xF);
			params[0x44 / sizeof(uint32_t)] = 1;
			node->_86B4B0(3);
			params[0x14 / sizeof(uint32_t)] = 0xC;
		}
		{
			const uint32_t word268_10 = ParamWord(ParamNode(CacheScriptNode, 0x268), 0x10);
			if (params[0x14 / sizeof(uint32_t)] == 0xE && word268_10 == 0)
			{
				node->_86B4B0(0xF);
				params[0x44 / sizeof(uint32_t)] = 1;
				node->_86B4B0(3);
				params[0x14 / sizeof(uint32_t)] = 0xF;
			}
			if (params[0x14 / sizeof(uint32_t)] == 0xF && word268_10 != 0)
			{
				node->_86B4B0(0xF);
				params[0x44 / sizeof(uint32_t)] = 1;
				node->_86B4B0(3);
				params[0x14 / sizeof(uint32_t)] = 0xE;
			}
		}
		if (params[0x14 / sizeof(uint32_t)] == 0x12)
		{
			node->_86B4B0(0xF);
			params[0x44 / sizeof(uint32_t)] = 1;
			node->_86B4B0(3);
			params[0x14 / sizeof(uint32_t)] = 0x11;
		}
		node->_86B4B0(0xE);
		params[0x40 / sizeof(uint32_t)] = params[0x44 / sizeof(uint32_t)];
		if (params[0x14 / sizeof(uint32_t)] == 0x1B &&
		    ParamWord(CacheScriptNode, 0xA4) == 0)
		{
			node->_86B4B0(0xE);
			params[0x40 / sizeof(uint32_t)] = 1;
		}

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Helper_632060(thread, pair);
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}

		node->_86B4B0(2);
		{
			int strBuf[3] = {0, (int)(uintptr_t)"", (int)params[0x10 / sizeof(uint32_t)]};
			if (tSTRING)
				tSTRING->PerformOperation(2, strBuf);
			if (strBuf[0] != 0)
			{
				Entity* const scene = node->GetScene();
				node->_86B4B0(2);
				int findArgs[2] = {0, (int)params[0x10 / sizeof(uint32_t)]};
				if (scene)
					((Node*)scene)->FindNode_Impl(findArgs);
				node->_86B4B0(8);
				params[0x28 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
				if (thread->HasCallStackRef())
					return;
				if (findArgs[0] == 0)
				{
					*out = 0;
					return;
				}
				result = 1;
			}
		}

		if (params[0x14 / sizeof(uint32_t)] == 6)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_7F7FA0(thread);
			if (thread->HasCallStackRef())
				return;
		}
		*out = result;
		(void)list65;
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Condition_Logical", "Node", false, true);

		//  *(inst+0x60) = 0x7F8050 (native ctor).
		inst->SetField60(&Handler_7F8050);

		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"4", 0);
		inst->AddMember(0x84f, (char*)"", 0);
		inst->AddMember(0x835, (char*)"0", 0);
		inst->AddMember(0x85e, (char*)"1", 0);
		inst->AddMember(0x85f, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x7cf, (char*)"0", 0);
		inst->AddMember(0x851, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5bd, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x834, nullptr, 0);
		inst->AddMember(0x833, nullptr, 0);
		inst->AddMember(0x860, (char*)"false", 0);
		inst->AddMember(0x861, nullptr, 0);
		inst->AddMember(0x7e6, (char*)"true", 0);

		inst->AddMethod(0x13a, &Handler_7F8050, &State_7F88F0);
		inst->AddMethod(0x13b, &Handler_7F8050, &State_7F80D0);
		inst->AddMethod(0x13c, &Handler_7F8050, &State_7F8150);
		inst->AddMethod(0x13e, &Handler_7F82C0, &State_7F85A0);
		inst->AddMethod(0x13e, &Handler_7F8050, &State_7F8290);
		inst->AddMethod(0x144, &Handler_7F8050, &State_7F8250);
		inst->AddMethod(0x1d7, &Handler_7F8050, &State_7F8980);
		inst->AddMethod(0x222, &Handler_7F8050, &State_7F8A10);

		inst->AddLocal(&Handler_7F8050, tINTEGER);
		inst->AddLocal(&Handler_7F8050, tTRUTH);
		inst->AddLocal(&Handler_7F82C0, tTRUTH);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Condition_Logical::Create();
