// tutorial_ctrl script class. Native ctor @0x801A20: Scriptbaked
// ctor 0x48A530 ("tutorial_ctrl", "Node", 0, 1),
// field_60 = 0x800F10, 4 AddMember calls (native order),
// 7 AddMethod calls (push order state, thread, id) and
// 8 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x800F10, state 0x801950
//   method 0x13c: thread 0x800F10, state 0x800F90
//   method 0x1e8: thread 0x801160, state 0x8011E0
//   method 0x1f0: thread 0x801160, state 0x8012E0
//   method 0x1f1: thread 0x801160, state 0x8019A0
//   method 0x1f2: thread 0x801160, state 0x801370
//   method 0x1f3: thread 0x801160, state 0x8019C0
class tutorial_ctrl : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @800F10
	//  (thread handler for method(s) 0x13A/0x13C, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 decrements the stack size word by 3 and pops, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 adjusts the stack by 3 (@0x48E6A0) into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_800F10(ScriptThread* thread)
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

	//  Purpose: park-variant thread handler @801160
	//  (thread handler for method(s) 0x1E8/0x1F0-0x1F3, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 decrements the stack size word by 3 and pops, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 adjusts the stack by 3 (@0x48E6A0) into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_801160(ScriptThread* thread)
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

	//  Purpose: tutorial thread handler @0x8013F0: state machine with documented structural skeleton bodies (native pop gates; stack-size -2 pop exit @0x8015CE).
	static void Handler_8013F0(ScriptThread* thread)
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
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0: goto GATE1;
		case 1: goto GATE2;
		case 2: goto GATE3;
		case 3: goto GATE4;
		case 4: goto GATE5;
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
	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE5:
		popExit();
	}

	//  Purpose: paired state for method 0x13A (@801950,
	//  objdump): documented skeleton state (helper+store state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_801950(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@800F90,
	//  objdump): documented skeleton state (journal/clear state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_800F90(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E8 (@8011E0,
	//  objdump): polls/journals sequence (@0x869E80/@0x86B4B0) and journal 0xB (call-order reconstruction); tail decrease (@0x48CD50).
	static void State_8011E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			node->_86B4B0(0);
			PollWord_869E80(node, 1, poll);
			PollWord_869E80(node, 2, poll);
			node->_86B4B0(0);
			node->_86B4B0(0xB);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1F0 (@8012E0,
	//  objdump): journals (@0x86B4B0), sets property 0x7C9 (CallPropertySetter @0x86A6C0) (call-order reconstruction); tail decrease (@0x48CD50).
	static void State_8012E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0);
			uint32_t zero = 0;
			node->CallPropertySetter(0x7C9, &zero);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1F1 (@0x8019A0,
	//  objdump): runs HelperStub801600 (documented stub);
	//  tail decrease (@0x48CD50).
	static void State_8019A0(ScriptThread* thread, void*)
	{
		HelperStub801600(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1F2 (@801370,
	//  objdump): AddScriptProperty (0x46) (@0x869EA0), journals 0x12 storing into params+0x50, direct-sends (@0x869E60) script -0xD (call-order reconstruction); tail decrease (@0x48CD50).
	static void State_801370(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t zero = 0;
			if (node->m_ScriptEntity && node->m_ScriptEntity->Script)
				node->AddScriptProperty(0x46, &zero);
			node->_86B4B0(0x12);
			node->m_Parameters[0x50 / sizeof(uint32_t)] = zero;
			SendScript869E60(node, -0xD, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1F3 (@0x8019C0,
	//  objdump): runs HelperStub801600 (documented stub),
	//  journals (@0x86B4B0) storing into params+0x10,
	//  stores method information pairing Handler_801160
	//  -> Handler_8013F0 with GlobalScriptsArray[285]
	//  via @0x48CE10 (field_4 = 0) (call-order
	//  reconstruction); tail decrease (@0x48CD50).
	static void State_8019C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		HelperStub801600(thread);
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0);
			node->m_Parameters[0x10 / sizeof(uint32_t)] = 0;
		}
		thread->StoreMethodInformation(&Handler_801160, 0, &Handler_8013F0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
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
	static void HelperStub801600(ScriptThread*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("tutorial_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x800F10 (native ctor).
		inst->SetField60(&Handler_800F10);

		inst->AddMember(0x7cb, nullptr, 0);
		inst->AddMember(0x7cc, nullptr, 0);
		inst->AddMember(0x7cd, nullptr, 0);
		inst->AddMember(0x7ce, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_800F10, &State_801950);
		inst->AddMethod(0x13c, &Handler_800F10, &State_800F90);
		inst->AddMethod(0x1e8, &Handler_801160, &State_8011E0);
		inst->AddMethod(0x1f0, &Handler_801160, &State_8012E0);
		inst->AddMethod(0x1f1, &Handler_801160, &State_8019A0);
		inst->AddMethod(0x1f2, &Handler_801160, &State_801370);
		inst->AddMethod(0x1f3, &Handler_801160, &State_8019C0);

		inst->AddLocal(&Handler_800F10, tINTEGER);
		inst->AddLocal(&Handler_800F10, tINTEGER);
		inst->AddLocal(&Handler_800F10, tTRUTH);
		inst->AddLocal(&Handler_801160, nullptr);
		inst->AddLocal(&Handler_801160, tINTEGER);
		inst->AddLocal(&Handler_801160, tINTEGER);
		inst->AddLocal(&Handler_8013F0, tINTEGER);
		inst->AddLocal(&Handler_8013F0, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

tutorial_ctrl::Create();
