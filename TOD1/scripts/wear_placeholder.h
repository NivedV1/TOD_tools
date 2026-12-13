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


	//  Purpose: park-variant thread handler @84FA40
	//  (thread handler for method(s) transition target, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 pops the callstack with no stack-size decrement, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 falls straight into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_84FA40(ScriptThread* thread)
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
				if (result == 1)
					return;
				if (result == -1)
				{					thread->PopFromCallstack();
					return;
				}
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

	//  Purpose: paired state for method 0x105 (@84FFE0,
	//  objdump): journals 0x1A on this node; tail decrease (@0x48CD50).
	static void State_84FFE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x1A);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x84FE50,
	//  objdump): runs HelperStub84FD00 (documented stub);
	//  a nonzero result stores method information pairing
	//  Handler_84FDD0 -> Handler_84FA40 with
	//  GlobalScriptsArray[285] via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_84FE50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t out = 0;
		HelperStub84FD00(thread, &out);
		if (out != 0)
		{
			thread->StoreMethodInformation(&Handler_84FDD0, 0, &Handler_84FA40,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[285]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@84FE90,
	//  objdump): documented skeleton state (tagged/clear/filter chain state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_84FE90(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x8505E0,
	//  objdump): runs HelperStub850550 (documented stub);
	//  tail decrease (@0x48CD50).
	static void State_8505E0(ScriptThread* thread, void*)
	{
		HelperStub850550(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x184 (@850360,
	//  objdump): triggers global script 0x216 (@0x86A340, null args) on this node; tail decrease (@0x48CD50).
	static void State_850360(ScriptThread* thread, void*)
	{
		Trig86A340(ScriptThread::CurrentScriptNode, 0x216, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x249 (@850000,
	//  objdump): journals 0xE twice (@0x86B4B0) on this node (call-order reconstruction); tail decrease (@0x48CD50).
	static void State_850000(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0xE);
			node->_86B4B0(0xE);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x24A (@8503A0,
	//  objdump): journals 0xF twice (@0x86B4B0) on this node (call-order reconstruction); tail decrease (@0x48CD50).
	static void State_8503A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0xF);
			node->_86B4B0(0xF);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2AB (@0x850640,
	//  objdump): runs HelperStub850420 (documented stub);
	//  stores method information pairing Handler_8500E0
	//  -> Handler_84FA40 with GlobalScriptsArray[285]
	//  via @0x48CDF0 (field_4 = -1); tail decrease
	//  (@0x48CD50).
	static void State_850640(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		HelperStub850420(thread);
		thread->StoreMethodInformation(&Handler_8500E0, -1, &Handler_84FA40,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x300 (@0x850600,
	//  objdump): runs HelperStub84FB10 (documented stub);
	//  a nonzero result stores method information pairing
	//  Handler_84FDD0 -> Handler_8500E0 with
	//  GlobalScriptsArray[285] via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_850600(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t out = 0;
		HelperStub84FB10(thread, &out);
		if (out != 0)
		{
			thread->StoreMethodInformation(&Handler_84FDD0, 0, &Handler_8500E0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[285]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x301 (@850080,
	//  objdump): journals 0xE and 0xF (@0x86B4B0) on this node (call-order reconstruction); tail decrease (@0x48CD50).
	static void State_850080(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0xE);
			node->_86B4B0(0xF);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x302 (@850680,
	//  objdump): documented skeleton state (helper+store state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_850680(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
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

	//  Purpose: documented no-op stubs for misc script-local
	//  helpers not decoded in-session (called at state tails
	//  with (thread)/(thread, &out) shapes; output buffers
	//  stay zero-initialised at call sites).
	static void HelperStubMisc(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: documented no-op stub for script-local helper (native body not decoded in-session).
	static void HelperStub84FD00(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: documented no-op stub for script-local helper (native body not decoded in-session).
	static void HelperStub850550(ScriptThread*)
	{
	}

	//  Purpose: documented no-op stub for script-local helper (native body not decoded in-session).
	static void HelperStub84FB10(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: documented no-op stub for script-local helper (native body not decoded in-session).
	static void HelperStub850420(ScriptThread*)
	{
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
