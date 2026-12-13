// vaporize_object_placeholder script class. Native ctor @0x802820: Scriptbaked
// ctor 0x48A530 ("vaporize_object_placeholder", "PlaceHolder", 0, 1),
// field_60 = 0x802070, 14 AddMember calls (native order),
// 7 AddMethod calls (push order state, thread, id) and
// 3 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x802070, state 0x8025C0
//   method 0x13c: thread 0x802070, state 0x8020E0
//   method 0x144: thread 0x802070, state 0x802600
//   method 0x184: thread 0x802620, state 0x802740
//   method 0x2ab: thread 0x802620, state 0x802700
//   method 0x300: thread 0x802180, state 0x8027E0
//   method 0x302: thread 0x802620, state 0x802780
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x802070.
class vaporize_object_placeholder : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x802070 when park-shaped,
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

	//  Purpose: park field_60 and thread handler and local proc @0x802070 (methods 0x13a, 0x13c, 0x144). Native body is the shared park shape; body in ParkHandler.
	static void Handler_802070(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: park-variant thread handler @802620
	//  (thread handler for method(s) 0x184/0x2AB/0x302, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 decrements the stack size word by 1 and pops, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 falls straight into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_802620(ScriptThread* thread)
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
				{
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
			}
			break;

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

	//  Purpose: park-variant thread handler @802180
	//  (thread handler for method(s) 0x300, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 pops the callstack with no stack-size decrement, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 falls straight into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_802180(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x8025C0,
	//  objdump): runs HelperStub802420 (documented stub);
	//  a nonzero result stores method information pairing
	//  Handler_802070 -> Handler_802180 with
	//  GlobalScriptsArray[285] via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_8025C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t out = 0;
		HelperStub802420(thread, &out);
		if (out != 0)
		{
			thread->StoreMethodInformation(&Handler_802070, 0, &Handler_802180,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[285]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@8020E0,
	//  objdump): documented skeleton state (tagged-check/clear state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_8020E0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x802600,
	//  objdump): runs HelperStub802530 (documented stub);
	//  tail decrease (@0x48CD50).
	static void State_802600(ScriptThread* thread, void*)
	{
		HelperStub802530(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x184 (@802740,
	//  objdump): triggers global script 0x216 (@0x86A340, null args) on this node; tail decrease (@0x48CD50).
	static void State_802740(ScriptThread* thread, void*)
	{
		Trig86A340(ScriptThread::CurrentScriptNode, 0x216, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2AB (@0x802700,
	//  objdump): runs HelperStub802360 (documented stub);
	//  stores method information pairing Handler_802620
	//  -> Handler_802180 with GlobalScriptsArray[285]
	//  via @0x48CDF0 (field_4 = -1); tail decrease
	//  (@0x48CD50).
	static void State_802700(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		HelperStub802360(thread);
		thread->StoreMethodInformation(&Handler_802620, -1, &Handler_802180,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x300 (@0x8027E0,
	//  objdump): runs HelperStub802250 (documented stub);
	//  stores method information pairing Handler_802180
	//  -> Handler_802620 with GlobalScriptsArray[285]
	//  via @0x48CDF0 (field_4 = -1); tail decrease
	//  (@0x48CD50).
	static void State_8027E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		HelperStub802250(thread);
		thread->StoreMethodInformation(&Handler_802180, -1, &Handler_802620,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x302 (@802780,
	//  objdump): documented skeleton state (helper+store state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_802780(ScriptThread* thread, void*)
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
	static void HelperStub802420(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: documented no-op stub for script-local helper (native body not decoded in-session).
	static void HelperStub802530(ScriptThread*)
	{
	}

	//  Purpose: documented no-op stub for script-local helper (native body not decoded in-session).
	static void HelperStub802360(ScriptThread*)
	{
	}

	//  Purpose: documented no-op stub for script-local helper (native body not decoded in-session).
	static void HelperStub802250(ScriptThread*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("vaporize_object_placeholder", "PlaceHolder", false, true);

		//  *(inst+0x60) = 0x802070 (native ctor).
		inst->SetField60(&Handler_802070);

		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"3", 0);
		inst->AddMember(0x27f, (char*)"7", 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x281, (char*)"0", 0);
		inst->AddMember(0x283, (char*)"false", 0);
		inst->AddMember(0x284, (char*)"0.000000", 0);
		inst->AddMember(0x1f0, nullptr, 0);
		inst->AddMember(0xaa1, nullptr, 0);
		inst->AddMember(0x280, (char*)"0", 0);
		inst->AddMember(0xa7d, nullptr, 0);
		inst->AddMember(0xa89, (char*)"false", 0);
		inst->AddMember(0xa8a, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_802070, &State_8025C0);
		inst->AddMethod(0x13c, &Handler_802070, &State_8020E0);
		inst->AddMethod(0x144, &Handler_802070, &State_802600);
		inst->AddMethod(0x184, &Handler_802620, &State_802740);
		inst->AddMethod(0x2ab, &Handler_802620, &State_802700);
		inst->AddMethod(0x300, &Handler_802180, &State_8027E0);
		inst->AddMethod(0x302, &Handler_802620, &State_802780);

		inst->AddLocal(&Handler_802070, nullptr);
		inst->AddLocal(&Handler_802180, nullptr);
		inst->AddLocal(&Handler_802620, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

vaporize_object_placeholder::Create();
