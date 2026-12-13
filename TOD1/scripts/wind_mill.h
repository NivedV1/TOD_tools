// wind_mill script class. Native ctor @0x8512C0: Scriptbaked
// ctor 0x48A530 ("wind_mill", "Node", 0, 1),
// field_60 = 0x8509E0, 2 AddMember calls (native order),
// 2 AddMethod calls (push order state, thread, id) and
// 6 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x8509E0, state 0x850A50
//   method 0x161: thread 0x8509E0, state 0x851290
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x8509E0.
class wind_mill : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x8509E0 when park-shaped,
	//  plus any byte-identical siblings): state 0 falls through,
	//  states 1/2 pop-wait via @48E8F0(2) (-1 pops the callstack,
	//  1 returns), any other state pops the callstack; park
	//  epilogue state=1, sleep flags, scene-time read, sleep-until
	//  -1 (HUD_menues Handler_6D8360 shape, same as
	//  Trigger_Root_Menu::ParkHandler).
	static void ParkHandler(ScriptThread* thread)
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
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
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

	//  Purpose: park field_60 and thread handler and local proc @0x8509E0 (methods 0x13a, 0x161). Native body is the shared park shape; body in ParkHandler.
	static void Handler_8509E0(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: wind mill thread handler @0x850AC0: state machine with documented structural skeleton bodies (native pop gates; stack-size -13 pop exit @0x851255).
	static void Handler_850AC0(ScriptThread* thread)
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
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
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
		case 5: goto GATE6;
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
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE6:
		popExit();
	}

	//  Purpose: paired state for method 0x13A (@850A50,
	//  objdump): documented skeleton state (long find/journal/float state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_850A50(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@851290,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_851290(ScriptThread* thread, void*)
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

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("wind_mill", "Node", false, true);

		//  *(inst+0x60) = 0x8509E0 (native ctor).
		inst->SetField60(&Handler_8509E0);

		inst->AddMember(0x12d7, nullptr, 0);
		inst->AddMember(0x9d1, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_8509E0, &State_850A50);
		inst->AddMethod(0x161, &Handler_8509E0, &State_851290);

		inst->AddLocal(&Handler_8509E0, nullptr);
		inst->AddLocal(&Handler_850AC0, tNUMBER);
		inst->AddLocal(&Handler_850AC0, tNUMBER);
		inst->AddLocal(&Handler_850AC0, tVECTOR);
		inst->AddLocal(&Handler_850AC0, tQUATERNION);
		inst->AddLocal(&Handler_850AC0, tQUATERNION);

		inst->CalculateSize();
		
		return inst;
	};
};

wind_mill::Create();
