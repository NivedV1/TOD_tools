// Trigger_Condition_Mission_More script class. Native ctor @0x7F9630: Scriptbaked
// ctor 0x48A530 ("Trigger_Condition_Mission_More", "Node", 0, 1),
// field_60 = 0x7F93A0, 13 AddMember calls (native order),
// 7 AddMethod calls (push order state, thread, id) and
// 5 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7F93A0, state 0x7F9420
//   method 0x13c: thread 0x7F93A0, state 0x7F9460
//   method 0x13e: thread 0x7F9120, state 0x7F91F0
//   method 0x13e: thread 0x7F93A0, state 0x7F94C0
//   method 0x144: thread 0x7F93A0, state 0x7F9440
//   method 0x1e7: thread 0x7F93A0, state 0x7F94F0
//   method 0x216: thread 0x7F93A0, state 0x7F9500
class Trigger_Condition_Mission_More : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x7F93A0
	//  (field_60; AddLocal (tINTEGER) x4 proc; thread handler
	//  for methods 0x13A/0x13C/0x13E/0x144/0x1E7/0x216,
	//  objdump): states 1/2 pop-wait via @0x48E8F0(2) when a
	//  saved callstack ref exists (-1 and the default state
	//  subtract 4 from the stack size word and pop the
	//  callstack, 1 returns); state 0 adjusts the stack by 4
	//  (@0x48E6A0) into the park epilogue (state=1, sleep
	//  flags, scene-time read, sleep-until -1).
	static void Handler_7F93A0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(4);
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
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;

		default:
			thread->DecrementStackSize();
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

	//  Purpose: mission-more thread handler @0x7F9120 (thread
	//  handler for method 0x13E): 4-state machine on the
	//  current stack element's m_Current (jump table
	//  @0x7F91DC). State 0 journals 0xA, sets params+0x2C = 1
	//  and triggers global script 0x219 (@0x86A340) on the
	//  node+0x40 object with {this node, 0}, then the state-1
	//  gate. State 1 gates pop(1) (PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists; -1 pops
	//  the callstack with no decrement, 1 returns). States
	//  2/3 enter at the pop(3) gate. Shared tail sets state
	//  2 and SetSleepTime(-1.0f, false) (@0x48F2E0).
	static void Handler_7F9120(ScriptThread* thread)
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
			node->_86B4B0(0xA);
			params[0x2C / sizeof(uint32_t)] = 1;
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			int buf[2] = { (int)(uintptr_t)node, 0 };
			Trig86A340(node40, 0x219, buf);
			goto GATE1;
		}

		case 1: goto GATE1;
		case 2:
		case 3: goto GATE3;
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
		goto SLEEP2;

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}

	SLEEP2:
		thread->GetCurrentStackElement()->m_Current = 2;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: paired state for method 0x13A (@0x7F9420,
	//  objdump): runs Helper_7F9230(thread, 0); tail decrease
	//  (@0x48CD50).
	static void State_7F9420(ScriptThread* thread, void*)
	{
		Helper_7F9230(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7F9460,
	//  objdump): clears params+0x34 through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (journal 0xC), writing pair[0] back;
	//  tail decrease (@0x48CD50).
	static void State_7F9460(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		uint32_t pair[2] = {0, params[0x34 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(0xC);
		params[0x34 / sizeof(uint32_t)] = pair[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x7F91F0,
	//  objdump): journals 0xA, zeroes params+0x2C, stores
	//  method information pairing Handler_7F9120 -> null on
	//  this node with a null baked dummy (field_4 = -1,
	//  @0x48CDF0); tail decrease (@0x48CD50).
	static void State_7F91F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0xA);
			node->m_Parameters[0x2C / sizeof(uint32_t)] = 0;
		}
		thread->StoreMethodInformation(&Handler_7F9120, -1, nullptr,
		                               node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x7F94C0,
	//  objdump): journals 0xA, zeroes params+0x2C; tail
	//  decrease (@0x48CD50). (Native loads the thread from the
	//  argument slot for the tail call.)
	static void State_7F94C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0xA);
			node->m_Parameters[0x2C / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x7F9440,
	//  objdump): stores 0 into thread local slot 0 directly
	//  ([[thread+8]+4][CurrentLocalOffset] = 0 via [0xA3B760]);
	//  tail decrease (@0x48CD50).
	static void State_7F9440(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		thread->CurrentLocalSlot(0) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7F94F0,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	//  Verified faithful: native @0x7f94f0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7F94F0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x216 (@0x7F9500,
	//  objdump): when params+0x2C is zero and ArgWord(args) ==
	//  CacheScriptNode params+0x25C word and args word 1 ==
	//  params+0x28 word: journals 8, zeroes slot2, sets slot3
	//  = -1, then loops slot3 < params+0x24list count
	//  ([obj+8] / elemSize216): slot1 = params+0x24 chain
	//  element at slot3; journals 4 on this node; the
	//  Cache25C params+0x1C chain element at slot1 (GSA[290]
	//  scale) with +0x14 word == 1 increments slot2; journals
	//  8 and advances slot3. When slot2 == 1, stores method
	//  information pairing Handler_7F93A0 -> Handler_7F9120
	//  on this node with GlobalScriptsArray[180] (@0xA3BB74)
	//  via @0x48CE10 (field_4 = 0); tail decrease
	//  (@0x48CD50) on every path.
	static void State_7F9500(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args ||
		    node->m_Parameters[0x2C / sizeof(uint32_t)] != 0 ||
		    ArgWord(args) != ParamWord(CacheScriptNode, 0x25C) ||
		    ((const uint32_t*)args)[1] != node->m_Parameters[0x28 / sizeof(uint32_t)])
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list216 = (DataType*)GlobalScriptsArray[216];
		DataType* const list290 = (DataType*)GlobalScriptsArray[290];

		node->_86B4B0(8);
		thread->CurrentLocalSlot(2) = 0;
		thread->CurrentLocalSlot(3) = -1;
		for (;;)
		{
			//  Native increments slot3 at the loop top (0x7F956D),
			//  so the first element examined is index 0.
			++thread->CurrentLocalSlot(3);
			const int32_t elemSize = ListElemSize(list216);
			int32_t count24 = 0;
			{
				const uint32_t listObj = params[0x24 / sizeof(uint32_t)];
				if (listObj && elemSize != 0)
					count24 = (int32_t)*(const uint32_t*)(uintptr_t)(listObj + 8) / elemSize;
			}
			if (thread->CurrentLocalSlot(3) >= count24)
				break;
			{
				Node* const elem = ElemAt(params[0x24 / sizeof(uint32_t)],
				                          thread->CurrentLocalSlot(3), list216);
				thread->CurrentLocalSlot(1) = (int)(uintptr_t)elem;
			}
			node->_86B4B0(4);
			{
				Node* const cache25C = ParamNode(CacheScriptNode, 0x25C);
				const uint32_t word1C = cache25C ? ParamWord(cache25C, 0x1C) : 0;
				Node* const elem290 = (Node*)(uintptr_t)ElemAt(
					word1C, thread->CurrentLocalSlot(1), list290);
				if (elem290 && ParamWord(elem290, 0x14) == 1)
					++thread->CurrentLocalSlot(2);
			}
			node->_86B4B0(8);
		}
		if (thread->CurrentLocalSlot(2) == 1)
		{
			thread->StoreMethodInformation(&Handler_7F93A0, 0, &Handler_7F9120,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[180]);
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

	//  Purpose: poll one script-entity property word (@0x86A6A0):
	//  Node::GetScriptEntityPropertyValue(node, id, &out); out zeroed
	//  first (Trigger_Activate_Weapons PollWord_86A6A0 precedent).
	static uint32_t PollWord_86A6A0(Node* node, const uint32_t propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue((int)propertyId, (uint8_t*)&word);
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

	//  Purpose: pair-activate helper @0x631E90 (cdecl (thread,
	//  pair); pair[0] = node; called by Handler_7FC340 after the
	//  pop(4) gate under CommonTriggerScriptNode; this class has no
	//  caller of its own, kept for parity with the sibling headers).
	//  GOG has the real body in place at the VA (the old dump only
	//  had a SecuROM slot thunk): when the node's 0x5BA word is
	//  nonzero it sends script -5 with that word to the
	//  CacheScriptNode params+0x254 node's params+0x3C node (gating
	//  on a callstack ref). Then, when the node has "APBonus"
	//  (@0x9C04E0) and its 0x5BC word is positive, it fires
	//  TriggerGlobalScript 0x127 with that word on the
	//  CacheScriptNode params+0x268 node's params+0x20 node. pair
	//  is not written. Null guards are port-side.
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

		int hasAPBonus[2] = {0, (int)(uintptr_t)"APBonus"};
		node->HasProperty(hasAPBonus);
		if (hasAPBonus[0] == 0)
			return;

		if ((int32_t)PollWord_86A6A0(node, 0x5BC) <= 0)
			return;

		Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
		uint32_t value = PollWord_86A6A0(node, 0x5BC);
		Trig86A340(target, 0x127, &value);
	}

	//  Purpose: mission-more list helper @0x7F9230 (cdecl
	//  (thread, 0); called by State_7F9420): journals 8, runs
	//  list(integer) op3 (GlobalScriptsArray[216]) over
	//  {params+0x24} (discarded), journals 0xA, journals 0xB
	//  (params+0x2C = 0 first), copies params+0x28 into
	//  params+0x30, journals 0xC, journals 8 (params+0x34 =
	//  CacheScriptNode params+0x25C word first), list216 op9
	//  pushes {params+0x10, params+0x24}; then while
	//  params+0x0C > 1..4 (each journaling 8 first) op9-pushes
	//  {params+0x14, params+0x24}, {params+0x18, params+0x24},
	//  {params+0x1C, params+0x24}, {params+0x20, params+0x24}.
	static void Helper_7F9230(ScriptThread* thread)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list216 = (DataType*)GlobalScriptsArray[216];

		node->_86B4B0(8);
		{
			int* pp[1] = {(int*)&params[0x24 / sizeof(uint32_t)]};
			if (list216)
				list216->PerformOperation(3, pp);
		}
		node->_86B4B0(0xA);
		params[0x2C / sizeof(uint32_t)] = 0;
		node->_86B4B0(0xB);
		params[0x30 / sizeof(uint32_t)] = params[0x28 / sizeof(uint32_t)];
		node->_86B4B0(0xC);
		params[0x34 / sizeof(uint32_t)] = ParamWord(CacheScriptNode, 0x25C);
		node->_86B4B0(8);
		auto push9 = [&](int offset)
		{
			int buf[2] = { (int)params[offset / sizeof(uint32_t)],
			               (int)(uintptr_t)&params[0x24 / sizeof(uint32_t)] };
			if (list216)
				list216->PerformOperation(9, buf);
		};
		push9(0x10);
		if ((int32_t)params[0x0C / sizeof(uint32_t)] > 1)
		{
			node->_86B4B0(8);
			push9(0x14);
		}
		if ((int32_t)params[0x0C / sizeof(uint32_t)] > 2)
		{
			node->_86B4B0(8);
			push9(0x18);
		}
		if ((int32_t)params[0x0C / sizeof(uint32_t)] > 3)
		{
			node->_86B4B0(8);
			push9(0x1C);
		}
		if ((int32_t)params[0x0C / sizeof(uint32_t)] > 4)
		{
			node->_86B4B0(8);
			push9(0x20);
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Condition_Mission_More", "Node", false, true);

		//  *(inst+0x60) = 0x7F93A0 (native ctor).
		inst->SetField60(&Handler_7F93A0);

		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0x856, (char*)"1", 0);
		inst->AddMember(0x857, nullptr, 0);
		inst->AddMember(0x858, nullptr, 0);
		inst->AddMember(0x859, nullptr, 0);
		inst->AddMember(0x85a, nullptr, 0);
		inst->AddMember(0x85b, nullptr, 0);
		inst->AddMember(0x85c, nullptr, 0);
		inst->AddMember(0x835, (char*)"7", 0);
		inst->AddMember(0x833, nullptr, 0);
		inst->AddMember(0x834, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_7F93A0, &State_7F9420);
		inst->AddMethod(0x13c, &Handler_7F93A0, &State_7F9460);
		inst->AddMethod(0x13e, &Handler_7F9120, &State_7F91F0);
		inst->AddMethod(0x13e, &Handler_7F93A0, &State_7F94C0);
		inst->AddMethod(0x144, &Handler_7F93A0, &State_7F9440);
		inst->AddMethod(0x1e7, &Handler_7F93A0, &State_7F94F0);
		inst->AddMethod(0x216, &Handler_7F93A0, &State_7F9500);

		inst->AddLocal(&Handler_7F93A0, tINTEGER);
		inst->AddLocal(&Handler_7F93A0, tINTEGER);
		inst->AddLocal(&Handler_7F93A0, tINTEGER);
		inst->AddLocal(&Handler_7F93A0, tINTEGER);
		inst->AddLocal(&Handler_7F9120, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Condition_Mission_More::Create();
