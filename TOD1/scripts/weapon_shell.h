// weapon_shell script class. Native ctor @0x848DA0: Scriptbaked
// ctor 0x48A530 ("weapon_shell", "Model", 0, 1),
// field_60 = 0x843D10, 31 AddMember calls (native order),
// 15 AddMethod calls (push order state, thread, id) and
// 11 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0xd7: thread 0x844310, state 0x845840
//   method 0xd7: thread 0x845960, state 0x845FD0
//   method 0x13a: thread 0x843D10, state 0x8442C0
//   method 0x13b: thread 0x843D10, state 0x843E40
//   method 0x13c: thread 0x843D10, state 0x843D80
//   method 0x161: thread 0x843D10, state 0x843FB0
//   method 0x1d7: thread 0x844310, state 0x845240
//   method 0x4db: thread 0x844310, state 0x848AA0
//   method 0x4db: thread 0x845960, state 0x848C40
//   method 0x4e4: thread 0x843EB0, state 0x8486D0
//   method 0x4e5: thread 0x843EB0, state 0x848730
//   method 0x4e6: thread 0x843EB0, state 0x8489F0
//   method 0x4e7: thread 0x844310, state 0x845300
//   method 0x4e8: thread 0x844310, state 0x8454A0
//   method 0x4e9: thread 0x844310, state 0x8454C0
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x843D10.
class weapon_shell : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x843D10 when park-shaped,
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

	//  Purpose: park field_60 and thread handler and local proc @0x843D10 (methods 0x13a, 0x13b, 0x13c, 0x161). Native body is the shared park shape; body in ParkHandler.
	static void Handler_843D10(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: park-variant thread handler @844310
	//  (thread handler for method(s) 0xD7/0x1D7/0x4DB/0x4E7-0x4E9, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 pops the callstack with no stack-size decrement, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 falls straight into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_844310(ScriptThread* thread)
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

	//  Purpose: park-variant thread handler @845960
	//  (thread handler for method(s) 0xD7/0x4DB, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 decrements the stack size word by 7 and pops, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 falls straight into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_845960(ScriptThread* thread)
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
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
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

	//  Purpose: park-variant thread handler @843EB0
	//  (thread handler for method(s) 0x4E4-0x4E6, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 pops the callstack with no stack-size decrement, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 falls straight into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_843EB0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0xD7 (@845840,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_845840(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xD7 (@845FD0,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_845FD0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@8442C0,
	//  objdump): documented skeleton state (helper+journal state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_8442C0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@843E40,
	//  objdump): triggers global script 0x4E1 (@0x86A340, null args) on this node, direct-sends (@0x869E60), Get/SetUserType bit ops (@0x48F390/@0x48F3A0); tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_843E40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			Trig86A340(node, 0x4E1, nullptr);
			SendScript869E60(node, 0, nullptr);
			node->SetUserType(node->GetUserType());
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@843D80,
	//  objdump): clears params words through ClearNodePairIfTaggedForUnload (@0x629490) under CommonScriptNode with journals (0x1C, 0x1D and predecessors) then triggers global script 0x4E1 (@0x86A340), direct-sends (@0x869E60), Get/SetUserType bit ops (@0x48F390/@0x48F3A0); tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_843D80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			auto clearStep = [&](int off, int journal)
			{
				uint32_t pair[2] = {0, params[off / sizeof(uint32_t)]};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
				node->_86B4B0((uint32_t)journal);
				params[off / sizeof(uint32_t)] = pair[0];
			};
			clearStep(0x28, 0x1B);
			clearStep(0x2C, 0x1C);
			clearStep(0x30, 0x1D);
			Trig86A340(node, 0x4E1, nullptr);
			SendScript869E60(node, 0, nullptr);
			node->SetUserType(node->GetUserType());
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x843FB0,
	//  objdump): direct-sends (@0x869E60, null args) to
	//  the node+0x40 -> params+0x48 node (script from the
	//  native call), stores method information pairing
	//  Handler_843D10 -> Handler_843EB0 with
	//  GlobalScriptsArray[285] via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_843FB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node40 = node
			? (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40)
			: nullptr;
		SendScript869E60(
			node40 ? (Node*)(uintptr_t)ParamWord(node40, 0x48) : nullptr,
			0, nullptr);
		thread->StoreMethodInformation(&Handler_843D10, 0, &Handler_843EB0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@845240,
	//  objdump): documented skeleton state (poll/trig state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_845240(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4DB (@848AA0,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_848AA0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4DB (@848C40,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_848C40(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4E4 (@8486D0,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_8486D0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4E5 (@848730,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_848730(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4E6 (@8489F0,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_8489F0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4E7 (@845300,
	//  objdump): documented skeleton state (usertype/pos state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_845300(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4E8 (@8454A0,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_8454A0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4E9 (@8454C0,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_8454C0(ScriptThread* thread, void*)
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
		Scriptbaked* inst = new Scriptbaked("weapon_shell", "Model", false, true);

		//  *(inst+0x60) = 0x843D10 (native ctor).
		inst->SetField60(&Handler_843D10);

		inst->AddMember(0x373, (char*)"14", 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x2a8, (char*)"2", 0);
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0xf5, nullptr, 0);
		inst->AddMember(0x110f, nullptr, 0);
		inst->AddMember(0x625, nullptr, 0);
		inst->AddMember(0x6bb, nullptr, 0);
		inst->AddMember(0x1110, nullptr, 0);
		inst->AddMember(0x110b, nullptr, 0);
		inst->AddMember(0x1111, nullptr, 0);
		inst->AddMember(0x110c, nullptr, 0);
		inst->AddMember(0x1112, nullptr, 0);
		inst->AddMember(0x1108, nullptr, 0);
		inst->AddMember(0x1113, nullptr, 0);
		inst->AddMember(0x110d, nullptr, 0);
		inst->AddMember(0x1114, nullptr, 0);
		inst->AddMember(0x1115, nullptr, 0);
		inst->AddMember(0x1116, nullptr, 0);
		inst->AddMember(0x1117, nullptr, 0);
		inst->AddMember(0x1118, nullptr, 0);
		inst->AddMember(0x1119, nullptr, 0);
		inst->AddMember(0x1109, nullptr, 0);
		inst->AddMember(0x110a, nullptr, 0);
		inst->AddMember(0x111a, nullptr, 0);
		inst->AddMember(0x111b, nullptr, 0);
		inst->AddMember(0x5cb, nullptr, 0);
		inst->AddMember(0x110e, nullptr, 0);
		inst->AddMember(0x111c, nullptr, 0);
		inst->AddMember(0x111d, nullptr, 0);
		inst->AddMember(0x111e, nullptr, 0);

		inst->AddMethod(0xd7, &Handler_844310, &State_845840);
		inst->AddMethod(0xd7, &Handler_845960, &State_845FD0);
		inst->AddMethod(0x13a, &Handler_843D10, &State_8442C0);
		inst->AddMethod(0x13b, &Handler_843D10, &State_843E40);
		inst->AddMethod(0x13c, &Handler_843D10, &State_843D80);
		inst->AddMethod(0x161, &Handler_843D10, &State_843FB0);
		inst->AddMethod(0x1d7, &Handler_844310, &State_845240);
		inst->AddMethod(0x4db, &Handler_844310, &State_848AA0);
		inst->AddMethod(0x4db, &Handler_845960, &State_848C40);
		inst->AddMethod(0x4e4, &Handler_843EB0, &State_8486D0);
		inst->AddMethod(0x4e5, &Handler_843EB0, &State_848730);
		inst->AddMethod(0x4e6, &Handler_843EB0, &State_8489F0);
		inst->AddMethod(0x4e7, &Handler_844310, &State_845300);
		inst->AddMethod(0x4e8, &Handler_844310, &State_8454A0);
		inst->AddMethod(0x4e9, &Handler_844310, &State_8454C0);

		inst->AddLocal(&Handler_843D10, nullptr);
		inst->AddLocal(&Handler_843EB0, nullptr);
		inst->AddLocal(&Handler_844310, tTRUTH);
		inst->AddLocal(&Handler_844310, tNUMBER);
		inst->AddLocal(&Handler_844310, tNUMBER);
		inst->AddLocal(&Handler_844310, tTRUTH);
		inst->AddLocal(&Handler_844310, tVECTOR);
		inst->AddLocal(&Handler_844310, tVECTOR);
		inst->AddLocal(&Handler_845960, tVECTOR);
		inst->AddLocal(&Handler_845960, tVECTOR);
		inst->AddLocal(&Handler_845960, tTRUTH);

		inst->CalculateSize();
		
		return inst;
	};
};

weapon_shell::Create();
