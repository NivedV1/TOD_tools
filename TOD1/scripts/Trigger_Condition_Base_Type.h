// Trigger_Condition_Base_Type script class. Native ctor @0x7F6D80: Scriptbaked
// ctor 0x48A530 ("Trigger_Condition_Base_Type", "Node", 0, 1),
// field_60 = 0x7F6330, 12 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 7 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7F6330, state 0x7F63C0
//   method 0x13e: thread 0x7F6400, state 0x7F6C80
//   method 0x161: thread 0x7F6330, state 0x7F6CC0
//   method 0x1d7: thread 0x7F6330, state 0x7F6CF0
//   method 0x1e7: thread 0x7F6330, state 0x7F63B0
//   method 0x218: thread 0x7F6400, state 0x7F6530
class Trigger_Condition_Base_Type : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x7F6330
	//  (field_60 and AddLocal proc (tTRUTH); thread handler for
	//  methods 0x13A/0x161/0x1D7/0x1E7, objdump): states 1/2
	//  pop-wait via @0x48E8F0(2) when a saved callstack ref
	//  exists (-1 and the default state decrement the stack
	//  size word and pop the callstack, 1 returns); state 0
	//  adjusts the stack by 1 (@0x48E6A0) into the park
	//  epilogue (state=1, sleep flags, scene-time read,
	//  sleep-until -1).
	static void Handler_7F6330(ScriptThread* thread)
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

	//  Purpose: condition thread handler @0x7F6400 (thread
	//  handler for methods 0x13E/0x218; AddLocal (tTRUTH)):
	//  5-state machine on the current stack element's
	//  m_Current (jump table @0x7F651C). State 0 adjusts the
	//  stack by 1 (@0x48E6A0), zeroes thread local slot 0,
	//  journals 0xA, sets params+0x2C = 1 and runs the
	//  @0x631E90 pair thunk under CommonTriggerScriptNode
	//  (pair[0] = node, as native), then the state-1 gate. State 1 gates pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1 decrements the stack size and
	//  pops, 1 returns), triggers global script 0x219
	//  (@0x86A340) on the node+0x40 object with {this node, 0}
	//  and falls into the state-2 gate. State 2 gates pop(2)
	//  the same way into the shared sleep tail. States 3/4
	//  enter at the pop(4) gate. Sleep tail sets state 3 and
	//  SetSleepTime(-1.0f, false) (@0x48F2E0).
	static void Handler_7F6400(ScriptThread* thread)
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
			thread->AdjustStackSize(1);
			thread->StackSlotAt(thread->GetCurrentStackElement()->m_ParameterOffset) = 0;
			node->_86B4B0(0xA);
			params[0x2C / sizeof(uint32_t)] = 1;
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			Thunk_631E90(thread, pair);
			goto GATE1;
		}

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3:
		case 4: goto GATE4;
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
		{
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			int buf[2] = { (int)(uintptr_t)node, 0 };
			Trig86A340(node40, 0x219, buf);
		}
		goto GATE2;

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { thread->DecrementStackSize(); thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { thread->DecrementStackSize(); thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}

	SLEEP_TAIL:
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: condition sweep local proc @0x7F6560 (AddLocal
	//  ×5; transition target of states 0x7F6530/0x7F6C80/
	//  0x7F6CC0/0x7F6CF0): 6-state machine on the current stack
	//  element's m_Current (jump table @0x7F6C68) over thread
	//  local slots (slot0 outer index, slot1 inner index,
	//  slot2 match flag, slot3 second-loop flag, slot4 list
	//  word). State 0 adjusts by 5 (@0x48E6A0) and ReturnNews
	//  slot4 (GlobalScriptsArray[65] @0x4C8A50). States 4/5
	//  enter at the pop(5) gate into the shared body: list65
	//  op3 over {slot4} (discarded), GetWorldPos (@0x88CA80) on
	//  this node, tBuiltin QuadTreeQuery (@0x486950) over
	//  {result, worldPos.x, 0, worldPos.y, 0, float
	//  params+0x28, 64, 1} (native buffer slots alias; the
	//  second worldPos store wins), Delete slot4, slot0 =
	//  query result. State 1 enters at the pop(1) gate; after
	//  it, slot0 = 0 and the outer loop runs: journal 0xB;
	//  slot0 >= slot4count exits to the state-3-style second
	//  sweep; slot2 = 1, slot1 = 0, journal 0xB; inner loop
	//  compares slot4-chain[slot0] vs params+0x30-chain[slot1]
	//  (journal 0xB per check, slot1++ per miss): a match
	//  clears slot2. Slot2 set: journal 0xB, list65 op9 push
	//  {slot4 element, params+0x30}, HasPropertyId
	//  (Cache params+0xCC) on the element (zero advances
	//  slot0), poll property 0 == params+0x24 (mismatch
	//  advances); params+0x24 == 0xE computes the worldpos
	//  distance to the element (GetWorldPos on both, x87
	//  sqrt of squared diffs): beyond params+0x28 float + 0.06
	//  journals 0xB twice, list65 op4 over {count30-1,
	//  params+0x30} and advances; within range stores the
	//  Handler_7F6400 transition (@0x48CDF0, GSA[144]) and
	//  gates pop(2). Params+0x24 != 0xE stores the same
	//  transition and gates pop(3). Slot2 clear advances
	//  slot0. Second sweep (slot0 reset, journal 0xB): slot0
	//  >= params+0x30 count goes to state 4 + frame wait;
	//  slot3 = 1, slot1 = 0; inner compare loop (match clears
	//  slot3 and advances slot0; exhaust with slot3 set does
	//  list65 op4 {slot0, params+0x30} and advances slot0;
	//  exhaust with slot3 clear advances slot0); loop while
	//  slot0 < params+0x30 count. Gates call
	//  PopFromStackAndSetCurrent(k) (@0x48E8F0) when a saved
	//  callstack ref exists (1 returns cleanly); the pop exit
	//  Deletes slot4, decrements the stack size ×5 and pops.
	//  Null/index-chain guards are port-side. elemSize word
	//  reads use the signed [type+0x24] divisor (zero yields
	//  count 0).
	static void Handler_7F6560(ScriptThread* thread)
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
			if (list65)
				list65->Delete((char*)&slotAt(slotOffset + 4));
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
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

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(5);
			if (list65)
				list65->ReturnNew(&slotAt(slotOffset + 4));
			goto BODY;

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4:
		case 5: goto GATE5;
		default:
			popExit();
			return;
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	BODY:
		{
			int* pp[1] = {(int)&slotAt(slotOffset + 4)};
			if (list65)
				list65->PerformOperation(3, pp);
		}
		{
			Vector4f vec;
			node->GetWorldPos(vec);
			const int32_t queryBuf[8] = {
				0,
				(int)*(const uint32_t*)&vec.x,
				0,
				(int)*(const uint32_t*)&vec.y,
				0,
				(int)params[0x28 / sizeof(uint32_t)],
				64, 1
			};
			int query[8];
			for (int qi = 0; qi < 8; ++qi)
				query[qi] = queryBuf[qi];
			if (tBuiltin)
				tBuiltin->QuadTreeQuery(query);
			if (list65)
				list65->Delete((char*)&slotAt(slotOffset + 4));
			slotAt(slotOffset) = query[0];
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotAt(slotOffset) = 0;

	OUTER:
		{
			const int32_t count4 = listCount((uint32_t)slotAt(slotOffset + 4));
			if (slotAt(slotOffset) >= count4)
				goto SECOND_SWEEP;
			slotAt(slotOffset + 2) = 1;
			slotAt(slotOffset + 1) = 0;
			node->_86B4B0(0xB);
			while (slotAt(slotOffset + 1) <= listCount(params[0x30 / sizeof(uint32_t)]) - 1)
			{
				node->_86B4B0(0xB);
				Node* const elemA = ElemAt((uint32_t)slotAt(slotOffset + 4),
				                           slotAt(slotOffset), list65);
				Node* const elemB = ElemAt(params[0x30 / sizeof(uint32_t)],
				                           slotAt(slotOffset + 1), list65);
				if (elemA == elemB)
				{
					slotAt(slotOffset + 2) = 0;
					break;
				}
				++slotAt(slotOffset + 1);
				node->_86B4B0(0xB);
			}
			if (slotAt(slotOffset + 2) == 0)
			{
				++slotAt(slotOffset);
				goto OUTER;
			}
			node->_86B4B0(0xB);
			{
				int buf[2] = { (int)(uintptr_t)ElemAt((uint32_t)slotAt(slotOffset + 4),
				                                     slotAt(slotOffset), list65),
				               (int)(uintptr_t)&params[0x30 / sizeof(uint32_t)] };
				if (list65)
					list65->PerformOperation(9, buf);
			}
			{
				int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
				Node* const elem = ElemAt((uint32_t)slotAt(slotOffset + 4),
				                          slotAt(slotOffset), list65);
				if (elem)
					((Entity*)elem)->HasPropertyId(hasBuf);
				if (hasBuf[0] == 0)
				{
					++slotAt(slotOffset);
					goto OUTER;
				}
			}
			{
				Node* const elem = ElemAt((uint32_t)slotAt(slotOffset + 4),
				                          slotAt(slotOffset), list65);
				uint32_t poll0 = 0;
				PollWord_869E80(elem, 0, poll0);
				if (poll0 != params[0x24 / sizeof(uint32_t)])
				{
					++slotAt(slotOffset);
					goto OUTER;
				}
			}
			if (params[0x24 / sizeof(uint32_t)] == 0xE)
			{
				Vector4f vecA, vecB;
				node->GetWorldPos(vecA);
				Node* const elem = ElemAt((uint32_t)slotAt(slotOffset + 4),
				                          slotAt(slotOffset), list65);
				if (elem)
					elem->GetWorldPos(vecB);
				const float dx = vecA.x - vecB.x;
				const float dy = vecA.y - vecB.y;
				const float dz = vecA.z - vecB.z;
				const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
				const float limit = *reinterpret_cast<const float*>(&params[0x28 / sizeof(uint32_t)]) + 0.06f;
				if (dist > limit)
				{
					node->_86B4B0(0xB);
					node->_86B4B0(0xB);
					const int32_t count30b = listCount(params[0x30 / sizeof(uint32_t)]);
					int buf[2] = { (int)(count30b - 1),
					               (int)(uintptr_t)&params[0x30 / sizeof(uint32_t)] };
					if (list65)
						list65->PerformOperation(4, buf);
					++slotAt(slotOffset);
					goto OUTER;
				}
				thread->StoreMethodInformation(&Handler_7F6560, -1, &Handler_7F6400,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[144]);
				goto GATE2;
			}
			thread->StoreMethodInformation(&Handler_7F6560, -1, &Handler_7F6400,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[144]);
			goto GATE3;
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
			++slotAt(slotOffset);
			goto OUTER;
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
			++slotAt(slotOffset);
			goto OUTER;
		}

	SECOND_SWEEP:
		slotAt(slotOffset) = 0;
		node->_86B4B0(0xB);
		while (slotAt(slotOffset) < listCount(params[0x30 / sizeof(uint32_t)]))
		{
			slotAt(slotOffset + 3) = 1;
			slotAt(slotOffset + 1) = 0;
			while (slotAt(slotOffset + 1) <= listCount(params[0x30 / sizeof(uint32_t)]) - 1)
			{
				node->_86B4B0(0xB);
				Node* const elemA = ElemAt((uint32_t)slotAt(slotOffset + 4),
				                           slotAt(slotOffset), list65);
				Node* const elemB = ElemAt(params[0x30 / sizeof(uint32_t)],
				                           slotAt(slotOffset + 1), list65);
				if (elemA == elemB)
				{
					slotAt(slotOffset + 3) = 0;
					break;
				}
				++slotAt(slotOffset + 1);
			}
			if (slotAt(slotOffset + 3) != 0)
			{
				node->_86B4B0(0xB);
				int buf[2] = { slotAt(slotOffset),
				               (int)(uintptr_t)&params[0x30 / sizeof(uint32_t)] };
				if (list65)
					list65->PerformOperation(4, buf);
			}
			++slotAt(slotOffset);
			node->_86B4B0(0xB);
		}
		thread->GetCurrentStackElement()->m_Current = 4;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
	}

	//  Purpose: paired state for method 0x13A (@0x7F63C0,
	//  objdump): journals 0xB on this node, runs list(entity)
	//  op3 (GlobalScriptsArray[65]) over {params+0x30}
	//  (result discarded); tail decrease (@0x48CD50).
	static void State_7F63C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0xB);
			int* pp[1] = {(int*)&node->m_Parameters[0x30 / sizeof(uint32_t)]};
			if (DataType* const list65 = (DataType*)GlobalScriptsArray[65])
				list65->PerformOperation(3, pp);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x7F6C80,
	//  objdump): journals 0xA on this node, zeroes
	//  params+0x2C, stores method information pairing
	//  Handler_7F6400 -> Handler_7F6560 on this node with
	//  GlobalScriptsArray[144] (@0xA3B9E4) via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_7F6C80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0xA);
			node->m_Parameters[0x2C / sizeof(uint32_t)] = 0;
		}
		thread->StoreMethodInformation(&Handler_7F6400, -1, &Handler_7F6560,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[144]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x7F6CC0,
	//  objdump): stores method information pairing
	//  Handler_7F6330 -> Handler_7F6560 on this node with
	//  GlobalScriptsArray[144] (@0xA3B9E4) via the @0x48CE10
	//  wrapper (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7F6CC0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7F6330, 0, &Handler_7F6560,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[144]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7F6CF0,
	//  objdump): stores params+0x2C into thread local slot 0,
	//  journals 0xB, runs list(entity) op3 over
	//  {params+0x30}, journals 0xA, stores slot 0 back into
	//  params+0x2C; when the result is zero, stores method
	//  information pairing Handler_7F6330 -> Handler_7F6560 on
	//  this node with GlobalScriptsArray[144] via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7F6CF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			thread->CurrentLocalSlot(0) = (int)params[0x2C / sizeof(uint32_t)];
			node->_86B4B0(0xB);
			int* pp[1] = {(int*)&params[0x30 / sizeof(uint32_t)]};
			if (DataType* const list65 = (DataType*)GlobalScriptsArray[65])
				list65->PerformOperation(3, pp);
			node->_86B4B0(0xA);
			params[0x2C / sizeof(uint32_t)] = (uint32_t)thread->CurrentLocalSlot(0);
			if (thread->CurrentLocalSlot(0) == 0)
			{
				thread->StoreMethodInformation(&Handler_7F6330, 0, &Handler_7F6560,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[144]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7F63B0,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	//  Verified faithful: native @0x7f63b0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7F63B0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x218 (@0x7F6530,
	//  objdump): stores method information pairing
	//  Handler_7F6400 -> null on this node with a null baked
	//  dummy (field_4 = -1, @0x48CDF0); tail decrease
	//  (@0x48CD50).
	static void State_7F6530(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7F6400, -1, nullptr,
		                               ScriptThread::CurrentScriptNode, nullptr);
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
	//  first (character_sound_ctrl PollWord_86A6A0 precedent).
	static uint32_t PollWord_86A6A0(Node* node, const uint32_t propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue((int)propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: native tSTRING PerformOperation(1) comparison with the
	//  empty-string constant (@0x9B3356): true when the string word is
	//  empty (the repo StringType has no PerformOperation override,
	//  Trigger_Activate_Mounted_Gun StringIsEmpty_631940 precedent).
	//  A null word counts as empty (port-side guard).
	static bool StringIsEmpty_631940(const uint32_t word)
	{
		const char* const text = (const char*)(uintptr_t)word;
		return !text || text[0] == '\0';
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

	//  Purpose: pair resolve helper @0x631940 (cdecl
	//  (thread, pair); pair[1] = node; called under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA (the old dump only had a SecuROM slot thunk), so this
	//  is a full port:
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the name
	//     resolve below; any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string; an empty
	//     name also needs 0x5B7 == 0xB. Then finds that name below
	//     the base node (the parent for case 5, CurrentScriptNode's
	//     scene for case 3), stores the result into 0x5B4 and gates
	//     on a saved callstack ref. 0x5B4 nonzero, or 0x5B7 in
	//     {0xB, 0xE}, continues to the tail; otherwise pair[0] = 0;
	//   - tail: when the node has "ActionList" (@0x9C04D4), clears
	//     the 0x5B8 list (ListType op 3), walks the children that
	//     have the Cache params+0xD4 property and pushes those whose
	//     property word (index 1) is 0 or 2 into the 0x5B8 list
	//     (ListType op 9); then, when the parent has "Reactivate"
	//     (@0x9C04C8), copies the parent's 0x5B9 word into the
	//     node's 0x5B9.
	//  pair[0] = 1 on the tail path (native ebx is 1 whenever the
	//  tail is entered) and is left untouched on the callstack-ref
	//  returns. Null guards are port-side.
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
		auto doPropCase = [&](const bool fromScene) -> int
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

			int findArgs[2] = { 0, (int)word };
			if (base)
				base->FindNode_Impl(findArgs);
			const uint32_t found = (uint32_t)findArgs[0];
			node->CallPropertySetter(0x5B4, &found);

			if (thread && thread->HasCallStackRef())
				return 0;
			if (PollWord_86A6A0(node, 0x5B4) != 0)
				return 2;
			//  Native polls 0x5B7 twice (compared with 0xB, then
			//  0xE); the poll has no side effects, so one read
			//  decides both.
			const uint32_t v7 = PollWord_86A6A0(node, 0x5B7);
			return (v7 == 0xB || v7 == 0xE) ? 2 : 1;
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
			code = doPropCase(true);
			break;
		case 5:
			code = doPropCase(false);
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
		int actionArgs[2] = { 0, (int)(uintptr_t)"ActionList" };
		node->HasProperty(actionArgs);
		if (actionArgs[0] != 0)
		{
			uint32_t list = PollWord_86A6A0(node, 0x5B8);
			node->_86BB80(0x5B8, &list);
			int clearParams[2] = { (int)list, 0 };
			if (GlobalScriptsArray[65])
				((DataType*)GlobalScriptsArray[65])->PerformOperation(3, clearParams);

			for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
			{
				Node* const cache = CacheScriptNode;
				const uint32_t cacheProp = (cache && cache->m_Parameters)
					? cache->m_Parameters[0xD4 / sizeof(uint32_t)] : 0;
				int propArgs[2] = { 0, (int)cacheProp };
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
				int pushParams[2] = { (int)(uintptr_t)child, (int)itemList };
				if (GlobalScriptsArray[65])
					((DataType*)GlobalScriptsArray[65])->PerformOperation(9, pushParams);
			}

			Node* const parent = node->m_Parent;
			int reactArgs[2] = { 0, (int)(uintptr_t)"Reactivate" };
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

	//  Purpose: pair-activate helper @0x631E90 (cdecl
	//  (thread, pair); pair[0] = node; called by Handler_7F6400
	//  state 0 under CommonTriggerScriptNode). GOG has the real
	//  body in place at the VA. When the node's 0x5BA word is
	//  nonzero it sends script -5 with that word to the
	//  CacheScriptNode params+0x254 node's params+0x3C node
	//  (gating on a callstack ref). Then, when the node has
	//  "APBonus" (@0x9C04E0) and its 0x5BC word is positive, it
	//  fires TriggerGlobalScript 0x127 with that word on the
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
			uint32_t args[1] = { PollWord_86A6A0(node, 0x5BA) };
			SendScript869E60(target, -5, args);
			if (thread && thread->HasCallStackRef())
				return;
		}

		int args[2] = { 0, (int)(uintptr_t)"APBonus" };
		node->HasProperty(args);
		if (args[0] == 0)
			return;

		if ((int32_t)PollWord_86A6A0(node, 0x5BC) <= 0)
			return;

		Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
		uint32_t value = PollWord_86A6A0(node, 0x5BC);
		Trig86A340(target, 0x127, &value);
	}

	//  Purpose: pair helper @0x631F90 (cdecl (thread, pair);
	//  pair[0] = node; called under CommonTriggerScriptNode). GOG
	//  has the real body in place at the VA: sets 0x5BE = 1 on the
	//  node, then, when its 0x5B5 word is 1, copies the parent's
	//  (node->m_Parent) 0x5BF word into 0x5B4. pair is not written.
	//  Null guards are port-side (native dereferences the parent
	//  unchecked; a missing parent leaves the copied value 0).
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

	//  Purpose: condition resolve helper @0x7F1F40-analog pair
	//  resolve is inlined per-state in this file; see states.

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Condition_Base_Type", "Node", false, true);

		//  *(inst+0x60) = 0x7F6330 (native ctor).
		inst->SetField60(&Handler_7F6330);

		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0x863, nullptr, 0);
		inst->AddMember(0x864, (char*)"-1", 0);
		inst->AddMember(0x865, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x835, (char*)"4", 0);
		inst->AddMember(0x866, (char*)"14", 0);
		inst->AddMember(0xf3, (char*)"5.000000", 0);
		inst->AddMember(0x833, nullptr, 0);
		inst->AddMember(0x867, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_7F6330, &State_7F63C0);
		inst->AddMethod(0x13e, &Handler_7F6400, &State_7F6C80);
		inst->AddMethod(0x161, &Handler_7F6330, &State_7F6CC0);
		inst->AddMethod(0x1d7, &Handler_7F6330, &State_7F6CF0);
		inst->AddMethod(0x1e7, &Handler_7F6330, &State_7F63B0);
		inst->AddMethod(0x218, &Handler_7F6400, &State_7F6530);

		inst->AddLocal(&Handler_7F6330, tTRUTH);
		inst->AddLocal(&Handler_7F6560, tINTEGER);
		inst->AddLocal(&Handler_7F6560, tINTEGER);
		inst->AddLocal(&Handler_7F6560, tTRUTH);
		inst->AddLocal(&Handler_7F6560, tTRUTH);
		inst->AddLocal(&Handler_7F6560, nullptr);
		inst->AddLocal(&Handler_7F6400, tTRUTH);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Condition_Base_Type::Create();
