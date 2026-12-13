// weapon_shell_move_ctrl script class. Native ctor @0x84F5E0: Scriptbaked
// ctor 0x48A530 ("weapon_shell_move_ctrl", "Node", 0, 1),
// field_60 = 0x849200, 19 AddMember calls (native order),
// 7 AddMethod calls (push order state, thread, id) and
// 31 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x849200, state 0x84B3D0
//   method 0x161: thread 0x849200, state 0x849B60
//   method 0x4cd: thread 0x849200, state 0x849270
//   method 0x4dc: thread 0x849200, state 0x84B420
//   method 0x4dd: thread 0x8492A0, state 0x84F420
//   method 0x4de: thread 0x84B800, state 0x84DD20
//   method 0x4de: thread 0x84DE70, state 0x84F2F0
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x849200.
class weapon_shell_move_ctrl : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x849200 when park-shaped,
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

	//  Purpose: park field_60 and thread handler and local proc @0x849200 (methods 0x13b, 0x161, 0x4cd, 0x4dc). Native body is the shared park shape; body in ParkHandler.
	static void Handler_849200(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: float-sleep thread handler @8492A0
	//  (thread handler for method(s) 0x4DD, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns; -1, other
	//  results, no-ref and the default state pop the
	//  callstack with no stack-size decrement); state 0
	//  sets state 1 and SetSleepTime(-1.0f, false)
	//  (@0x48F2E0) with no stack adjust.
	static void Handler_8492A0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef() &&
			    thread->PopFromStackAndSetCurrent(2) == 1)
				return;
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: weapon shell move thread handler @0x84B800 (thread handler for method 0x4DE): large state machine with documented structural skeleton bodies (native pop gates; stack-size -26 pop exit @0x84C45F).
	static void Handler_84B800(ScriptThread* thread)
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
		case 6: goto GATE7;
		case 7: goto GATE8;
		case 8: goto GATE9;
		case 9: goto GATE10;
		case 10: goto GATE11;
		case 11: goto GATE12;
		case 12: goto GATE13;
		case 13: goto GATE14;
		case 14: goto GATE15;
		case 15: goto GATE16;
		case 16: goto GATE17;
		case 17: goto GATE18;
		case 18: goto GATE19;
		case 19: goto GATE20;
		case 20: goto GATE21;
		case 21: goto GATE22;
		case 22: goto GATE23;
		case 23: goto GATE24;
		case 24: goto GATE25;
		case 25: goto GATE26;
		case 26: goto GATE27;
		case 27: goto GATE28;
		case 28: goto GATE29;
		case 29: goto GATE30;
		case 30: goto GATE31;
		case 31: goto GATE32;
		case 32: goto GATE33;
		case 33: goto GATE34;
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
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE10:
		{
			const int r = gate(10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE11:
		{
			const int r = gate(11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE12:
		{
			const int r = gate(12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE13:
		{
			const int r = gate(13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE14:
		{
			const int r = gate(14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE15:
		{
			const int r = gate(15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE16:
		{
			const int r = gate(16);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE17:
		{
			const int r = gate(17);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE18:
		{
			const int r = gate(18);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE19:
		{
			const int r = gate(19);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE20:
		{
			const int r = gate(20);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE21:
		{
			const int r = gate(21);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE22:
		{
			const int r = gate(22);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE23:
		{
			const int r = gate(23);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE24:
		{
			const int r = gate(24);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE25:
		{
			const int r = gate(25);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE26:
		{
			const int r = gate(26);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE27:
		{
			const int r = gate(27);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE28:
		{
			const int r = gate(28);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE29:
		{
			const int r = gate(29);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE30:
		{
			const int r = gate(30);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE31:
		{
			const int r = gate(31);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE32:
		{
			const int r = gate(32);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE33:
		{
			const int r = gate(33);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE34:
		popExit();
	}

	//  Purpose: weapon shell move thread handler @0x84DE70 (thread handler for method 0x4DE): state machine with documented structural skeleton bodies (native pop gates; stack-size -25 pop exit @0x84F286).
	static void Handler_84DE70(ScriptThread* thread)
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
		case 6: goto GATE7;
		case 7: goto GATE8;
		case 8: goto GATE9;
		case 9: goto GATE10;
		case 10: goto GATE11;
		case 11: goto GATE12;
		case 12: goto GATE13;
		case 13: goto GATE14;
		case 14: goto GATE15;
		case 15: goto GATE16;
		case 16: goto GATE17;
		case 17: goto GATE18;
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
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE10:
		{
			const int r = gate(10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE11:
		{
			const int r = gate(11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE12:
		{
			const int r = gate(12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE13:
		{
			const int r = gate(13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE14:
		{
			const int r = gate(14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE15:
		{
			const int r = gate(15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE16:
		{
			const int r = gate(16);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE17:
		{
			const int r = gate(17);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE18:
		popExit();
	}

	//  Purpose: paired state for method 0x13B (@84B3D0,
	//  objdump): documented skeleton state (helper+journal state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_84B3D0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x849B60,
	//  objdump): stores method information pairing
	//  Handler_849200 -> Handler_8492A0 with
	//  GlobalScriptsArray[285] via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_849B60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_849200, 0, &Handler_8492A0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4CD (@849270,
	//  objdump): journals 0x12 on this node; tail decrease (@0x48CD50).
	static void State_849270(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x12);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4DC (@84B420,
	//  objdump): documented skeleton state (helper state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_84B420(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4DD (@84F420,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_84F420(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4DE (@84DD20,
	//  objdump): documented skeleton state (journal/send/store state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_84DD20(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4DE (@84F2F0,
	//  objdump): documented skeleton state (journal/send/store state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_84F2F0(ScriptThread* thread, void*)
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
		Scriptbaked* inst = new Scriptbaked("weapon_shell_move_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x849200 (native ctor).
		inst->SetField60(&Handler_849200);

		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x7d7, nullptr, 0);
		inst->AddMember(0x10fb, nullptr, 0);
		inst->AddMember(0x10fc, nullptr, 0);
		inst->AddMember(0x10fd, nullptr, 0);
		inst->AddMember(0x10fe, nullptr, 0);
		inst->AddMember(0x10ff, nullptr, 0);
		inst->AddMember(0xa69, nullptr, 0);
		inst->AddMember(0xa67, nullptr, 0);
		inst->AddMember(0xa68, nullptr, 0);
		inst->AddMember(0x1100, nullptr, 0);
		inst->AddMember(0x1101, nullptr, 0);
		inst->AddMember(0xa6c, nullptr, 0);
		inst->AddMember(0xa6a, nullptr, 0);
		inst->AddMember(0xa6b, nullptr, 0);
		inst->AddMember(0x1102, nullptr, 0);
		inst->AddMember(0x1103, nullptr, 0);
		inst->AddMember(0x1104, nullptr, 0);
		inst->AddMember(0x1105, nullptr, 0);

		inst->AddMethod(0x13b, &Handler_849200, &State_84B3D0);
		inst->AddMethod(0x161, &Handler_849200, &State_849B60);
		inst->AddMethod(0x4cd, &Handler_849200, &State_849270);
		inst->AddMethod(0x4dc, &Handler_849200, &State_84B420);
		inst->AddMethod(0x4dd, &Handler_8492A0, &State_84F420);
		inst->AddMethod(0x4de, &Handler_84B800, &State_84DD20);
		inst->AddMethod(0x4de, &Handler_84DE70, &State_84F2F0);

		inst->AddLocal(&Handler_849200, nullptr);
		inst->AddLocal(&Handler_8492A0, nullptr);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84B800, tINTEGER);
		inst->AddLocal(&Handler_84B800, tTRUTH);
		inst->AddLocal(&Handler_84B800, tTRUTH);
		inst->AddLocal(&Handler_84B800, tVECTOR);
		inst->AddLocal(&Handler_84B800, tVECTOR);
		inst->AddLocal(&Handler_84B800, tVECTOR);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84B800, tVECTOR);
		inst->AddLocal(&Handler_84B800, tTRUTH);
		inst->AddLocal(&Handler_84B800, tVECTOR);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tVECTOR);
		inst->AddLocal(&Handler_84DE70, tVECTOR);
		inst->AddLocal(&Handler_84DE70, tVECTOR);
		inst->AddLocal(&Handler_84DE70, tVECTOR);
		inst->AddLocal(&Handler_84DE70, tVECTOR);
		inst->AddLocal(&Handler_84DE70, tVECTOR);
		inst->AddLocal(&Handler_84DE70, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tTRUTH);

		inst->CalculateSize();
		
		return inst;
	};
};

weapon_shell_move_ctrl::Create();
