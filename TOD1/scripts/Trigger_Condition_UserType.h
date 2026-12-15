// Trigger_Condition_UserType script class. Native ctor @0x7F9F20: Scriptbaked
// ctor 0x48A530 ("Trigger_Condition_UserType", "Node", 0, 1),
// field_60 = 0x7F98D0, 13 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 5 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7F98D0, state 0x7F9960
//   method 0x13e: thread 0x7F9A50, state 0x7F9E60
//   method 0x13e: thread 0x7F98D0, state 0x7F9EE0
//   method 0x161: thread 0x7F98D0, state 0x7F9EA0
//   method 0x1d7: thread 0x7F98D0, state 0x7F99F0
//   method 0x1e7: thread 0x7F98D0, state 0x7F9950
class Trigger_Condition_UserType : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x7F98D0
	//  (field_60; thread handler for methods
	//  0x13A/0x13E/0x161/0x1D7/0x1E7, objdump): states 1/2
	//  pop-wait via @0x48E8F0(2) when a saved callstack ref
	//  exists (-1 and the default state decrement the stack
	//  size word and pop the callstack, 1 returns); state 0
	//  adjusts the stack by 1 (@0x48E6A0) into the park
	//  epilogue (state=1, sleep flags, scene-time read,
	//  sleep-until -1).
	static void Handler_7F98D0(ScriptThread* thread)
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

	//  Purpose: usertype thread handler @0x7F9A50 (thread
	//  handler for method 0x13E): 4-state machine on the
	//  current stack element's m_Current (jump table
	//  @0x7F9B2C). State 0 adjusts by 1 (@0x48E6A0), zeroes
	//  slot0, journals 8, sets params+0x24 = 1, triggers
	//  global script 0x219 (@0x86A340) on the node+0x40 object
	//  with {this node, 0}, then the state-1 gate. State 1
	//  gates pop(1) (PopFromStackAndSetCurrent @0x48E8F0 when
	//  a saved callstack ref exists; -1 decrements the stack
	//  size and pops, 1 returns). States 2/3 enter at the
	//  pop(3) gate. Shared tail sets state 2 and
	//  SetSleepTime(-1.0f, false) (@0x48F2E0).
	static void Handler_7F9A50(ScriptThread* thread)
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

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(1);
			thread->StackSlotAt(slotOffset) = 0;
			node->_86B4B0(8);
			params[0x24 / sizeof(uint32_t)] = 1;
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			int buf[2] = { (int)(uintptr_t)node, 0 };
			Trig86A340(node40, 0x219, buf);
			goto GATE1;
		}

		case 1: goto GATE1;
		case 2:
		case 3: goto GATE3;
		default:
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { thread->DecrementStackSize(); thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		goto SLEEP2;

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { thread->DecrementStackSize(); thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}

	SLEEP2:
		thread->GetCurrentStackElement()->m_Current = 2;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: usertype sweep local proc @0x7F9B40 (AddLocal
	//  (nullptr)/(tVECTOR)/(tNUMBER) proc; transition target
	//  of states 0x7F9E60/0x7F9EA0/0x7F9EE0): 5-state machine
	//  on the current stack element's m_Current (jump table
	//  @0x7F9E44) over thread local slots (slot0 index, slot1
	//  temp word, slot2 diff x, slot3 diff y, slot4 distance).
	//  State 0 adjusts by 5 (@0x48E6A0) and ReturnNews slot0
	//  (GlobalScriptsArray[65] @0x4C8A50). States 3/4 enter at
	//  the pop(4) gate into the shared body; states 1/2 enter
	//  at the pop(2) gate. Shared body: params+0x20 zero
	//  sleeps state 3 + SetSleepTime(0.2f, false); otherwise
	//  GetWorldPos (@0x88CA80) on this node and on the
	//  params+0x20 object, slot1..3 = component diffs
	//  (this minus object). State 1 gates pop(1); the shared
	//  check computes slot4 = |diffs| (sqrt); when slot4 <
	//  float params+0x18 it sleeps state 3 + 0.2f; otherwise
	//  stores the Handler_7F9A50 transition (@0x48CDF0,
	//  GlobalScriptsArray[110]) and gates pop(2) into the
	//  same sleep. Gates call PopFromStackAndSetCurrent(k)
	//  (@0x48E8F0) when a saved callstack ref exists (-1
	//  deletes slot0, decrements stack size ×5 and pops, 1
	//  returns). Null guards are port-side.
	static void Handler_7F9B40(ScriptThread* thread)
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

		auto slotAt = [&](int index) -> int&
		{
			return thread->StackSlotAt(index);
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto popExit = [&]()
		{
			if (list65)
				list65->Delete((char*)&slotAt(slotOffset));
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(5);
			if (list65)
				list65->ReturnNew(&slotAt(slotOffset));
			goto BODY;

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3:
		case 4: goto GATE4;
		default:
			popExit();
			return;
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	BODY:
		if (params[0x20 / sizeof(uint32_t)] == 0)
			goto SLEEP3;
		{
			Vector4f vecA, vecB;
			node->GetWorldPos(vecA);
			Node* const obj20 = (Node*)(uintptr_t)params[0x20 / sizeof(uint32_t)];
			if (obj20)
				obj20->GetWorldPos(vecB);
			*reinterpret_cast<float*>(&slotAt(slotOffset + 1)) = vecA.x - vecB.x;
			*reinterpret_cast<float*>(&slotAt(slotOffset + 2)) = vecA.y - vecB.y;
			*reinterpret_cast<float*>(&slotAt(slotOffset + 3)) = vecA.z - vecB.z;
		}
		goto GATE1;

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP3;

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			const float dx = *reinterpret_cast<const float*>(&slotAt(slotOffset + 1));
			const float dy = *reinterpret_cast<const float*>(&slotAt(slotOffset + 2));
			const float dz = *reinterpret_cast<const float*>(&slotAt(slotOffset + 3));
			const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
			*reinterpret_cast<float*>(&slotAt(slotOffset + 4)) = dist;
			const float limit = *reinterpret_cast<const float*>(&params[0x18 / sizeof(uint32_t)]);
			if (limit < dist)
			{
				thread->StoreMethodInformation(&Handler_7F9B40, -1, &Handler_7F9A50,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[110]);
				goto GATE2;
			}
		}
		goto SLEEP3;

	SLEEP3:
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(0.2f, false);
	}

	//  Purpose: paired state for method 0x13A (@0x7F9960,
	//  objdump): runs Helper_7F9850 into a temp; a nonzero
	//  result goes straight to the tail decrease. Otherwise,
	//  when the CacheScriptNode params+0x254 node's
	//  params+0x90 word is nonzero (or the node is disabled,
	//  @0x88C8D0), zeroes thread local slot 0; tail decrease
	//  (@0x48CD50).
	static void State_7F9960(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7F9850(thread, &tmp);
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

	//  Purpose: paired state for method 0x13E (@0x7F9E60,
	//  objdump): journals 8, zeroes params+0x24, stores
	//  method information pairing Handler_7F9A50 ->
	//  Handler_7F9B40 on this node with
	//  GlobalScriptsArray[110] (@0xA3B95C) via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_7F9E60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(8);
			node->m_Parameters[0x24 / sizeof(uint32_t)] = 0;
		}
		thread->StoreMethodInformation(&Handler_7F9A50, -1, &Handler_7F9B40,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[110]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x7F9EE0,
	//  objdump): journals 8, zeroes params+0x24, stores
	//  method information pairing Handler_7F98D0 ->
	//  Handler_7F9B40 on this node with
	//  GlobalScriptsArray[110] (@0xA3B95C) via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7F9EE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(8);
			node->m_Parameters[0x24 / sizeof(uint32_t)] = 0;
		}
		thread->StoreMethodInformation(&Handler_7F98D0, 0, &Handler_7F9B40,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[110]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x7F9EA0,
	//  objdump): when params+0x20 is nonzero, stores method
	//  information pairing Handler_7F98D0 -> Handler_7F9B40
	//  on this node with GlobalScriptsArray[110] (@0xA3B95C)
	//  via @0x48CE10 (field_4 = 0); tail decrease
	//  (@0x48CD50).
	static void State_7F9EA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x20 / sizeof(uint32_t)] != 0)
		{
			thread->StoreMethodInformation(&Handler_7F98D0, 0, &Handler_7F9B40,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[110]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7F99F0,
	//  objdump): GetScene (@0x88C570) on this node, journal
	//  6, FindNode_Impl (@0x88EB60) on the scene with {0,
	//  params+0x1C}, journal 7, stores the found word into
	//  params+0x20; tail decrease (@0x48CD50).
	static void State_7F99F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		Entity* const scene = node->GetScene();
		node->_86B4B0(6);
		int findArgs[2] = {0, (int)params[0x1C / sizeof(uint32_t)]};
		if (scene)
			((Node*)scene)->FindNode_Impl(findArgs);
		node->_86B4B0(7);
		params[0x20 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7F9950,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	//  Verified faithful: native @0x7f9950 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7F9950(ScriptThread* thread, void*)
	{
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

	//  Purpose: usertype resolve helper @0x7F9850 (cdecl
	//  (thread, &out); called by State_7F9960): GetScene
	//  (@0x88C570) on this node, journal 6, FindNode_Impl
	//  (@0x88EB60) on the scene with {0, params+0x1C},
	//  journal 7, stores the found word into params+0x20; a
	//  saved callstack ref returns without writing *out;
	//  otherwise writes *out = (found word != 0).
	static void Helper_7F9850(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		uint32_t* const params = node->m_Parameters;
		Entity* const scene = node->GetScene();
		node->_86B4B0(6);
		int findArgs[2] = {0, (int)params[0x1C / sizeof(uint32_t)]};
		if (scene)
			((Node*)scene)->FindNode_Impl(findArgs);
		node->_86B4B0(7);
		params[0x20 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread && thread->HasCallStackRef())
			return;
		*out = findArgs[0] != 0 ? 1 : 0;
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Condition_UserType", "Node", false, true);

		//  *(inst+0x60) = 0x7F98D0 (native ctor).
		inst->SetField60(&Handler_7F98D0);

		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0x835, nullptr, 0);
		inst->AddMember(0x854, (char*)"524288", 0);
		inst->AddMember(0x855, (char*)"1", 0);
		inst->AddMember(0xf3, (char*)"5.000000", 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x833, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x834, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_7F98D0, &State_7F9960);
		inst->AddMethod(0x13e, &Handler_7F9A50, &State_7F9E60);
		inst->AddMethod(0x13e, &Handler_7F98D0, &State_7F9EE0);
		inst->AddMethod(0x161, &Handler_7F98D0, &State_7F9EA0);
		inst->AddMethod(0x1d7, &Handler_7F98D0, &State_7F99F0);
		inst->AddMethod(0x1e7, &Handler_7F98D0, &State_7F9950);

		inst->AddLocal(&Handler_7F98D0, tINTEGER);
		inst->AddLocal(&Handler_7F9B40, nullptr);
		inst->AddLocal(&Handler_7F9B40, tVECTOR);
		inst->AddLocal(&Handler_7F9B40, tNUMBER);
		inst->AddLocal(&Handler_7F9A50, tTRUTH);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Condition_UserType::Create();
