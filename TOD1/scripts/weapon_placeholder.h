// weapon_placeholder script class. Native ctor @0x843A60: Scriptbaked
// ctor 0x48A530 ("weapon_placeholder", "WeaponPlaceHolder", 0, 1),
// field_60 = 0x8430F0, 11 AddMember calls (native order),
// 12 AddMethod calls (push order state, thread, id) and
// 8 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x105: thread 0x8430F0, state 0x843380
//   method 0x13a: thread 0x8430F0, state 0x843210
//   method 0x13c: thread 0x8430F0, state 0x843270
//   method 0x144: thread 0x8430F0, state 0x843910
//   method 0x161: thread 0x8430F0, state 0x843250
//   method 0x1e7: thread 0x8430F0, state 0x843170
//   method 0x249: thread 0x8430F0, state 0x8433A0
//   method 0x24a: thread 0x843480, state 0x843700
//   method 0x2ab: thread 0x843480, state 0x843970
//   method 0x300: thread 0x8430F0, state 0x843930
//   method 0x301: thread 0x8430F0, state 0x843420
//   method 0x302: thread 0x843480, state 0x8439D0
class weapon_placeholder : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @8430F0
	//  (thread handler for method(s) 0x105/0x13A/0x13C/0x144/0x161/0x1E7/0x249/0x300/0x301, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 decrements the stack size word by 3 and pops, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 falls straight into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_8430F0(ScriptThread* thread)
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

	//  Purpose: weapon placeholder thread handler @0x843480: state machine with documented structural skeleton bodies (native pop gates; stack-size -3 pop exit @0x8436C5).
	static void Handler_843480(ScriptThread* thread)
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

	//  Purpose: park-variant thread handler @842CA0
	//  (thread handler for method(s) transition target of 0x13A-family states, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 pops the callstack with no stack-size decrement, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 falls straight into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_842CA0(ScriptThread* thread)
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

	//  Purpose: weapon placeholder thread handler
	//  @0x842D20 (thread handler for methods
	//  0x24A/0x2AB/0x302, objdump): 5-state machine
	//  (jump table @0x842E18-area). State 0 sets state 1,
	//  sleeps SetSleepTime(params+0x118 float, false)
	//  (@0x48F2E0). State 1 gates pop(2); its body sets
	//  user-type bit 8 (GetUserType | 0x100 ->
	//  SetUserType @0x48F390/@0x48F3A0) and SetWorldPos
	//  (@0x88E600) with the params+0xC vec3. State 2
	//  gates pop(3), stores method information pairing
	//  Handler_842D20 -> Handler_842CA0 with
	//  GlobalScriptsArray[238] (@0xA3BA30) via @0x48CDF0
	//  (field_4 = -1). State 3 gates pop(4) to the pop
	//  exit (no decrement; -1 and default pop, 1 returns).
	static void Handler_842D20(ScriptThread* thread)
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
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(
				*reinterpret_cast<const float*>(&params[0x118 / sizeof(uint32_t)]), false);
			return;
		case 1: goto GATE2;
		case 2: goto GATE3;
		case 3: goto GATE4;
		case 4: goto GATE4;
		default:
			thread->PopFromCallstack();
			return;
		}
	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		node->SetUserType(node->GetUserType() | 0x100);
		{
			int vecBuf[3] = { (int)params[0x0C / sizeof(uint32_t)],
			                  (int)params[0x10 / sizeof(uint32_t)],
			                  (int)params[0x14 / sizeof(uint32_t)] };
			node->SetWorldPos(vecBuf);
		}
	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		thread->StoreMethodInformation(&Handler_842D20, -1, &Handler_842CA0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[238]);
	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x105 (@0x843380,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	static void State_843380(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x843210,
	//  objdump): runs HelperStub842FB0 (documented stub);
	//  a nonzero result stores method information pairing
	//  Handler_8430F0 -> Handler_842CA0 with
	//  GlobalScriptsArray[285] via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_843210(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t out = 0;
		HelperStub842FB0(thread, &out);
		if (out != 0)
		{
			thread->StoreMethodInformation(&Handler_8430F0, 0, &Handler_842CA0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[285]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@843270,
	//  objdump): documented skeleton state (clear/filter chain state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_843270(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@843910,
	//  objdump): documented skeleton state (helper state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_843910(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@843250,
	//  objdump): SetTraverseDistance (100.0f bits @0x42C80000, @0x500BF0) on this node; tail decrease (@0x48CD50).
	static void State_843250(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->SetTraverseDistance(100.0f);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@843170,
	//  objdump): GetWorldPos (@0x88CA80) on this node, TriggerScript (0x32, 0x32, {pos vec3, float}) (@0x86A2B0) on this node (call-order reconstruction); tail decrease (@0x48CD50).
	static void State_843170(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			Vector4f vec;
			node->GetWorldPos(vec);
			const float f0 = 0.0f;
			int trigBuf[4] = { (int)*(const uint32_t*)&vec.x,
			                   (int)*(const uint32_t*)&vec.y,
			                   (int)*(const uint32_t*)&vec.z,
			                   (int)*(const uint32_t*)&f0 };
			node->TriggerScript(0x32, 0x32, (const uint8_t*)trigBuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x249 (@8433A0,
	//  objdump): journals twice (@0x86B4B0) on this node (call-order reconstruction); tail decrease (@0x48CD50).
	static void State_8433A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0);
			node->_86B4B0(0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x24A (@843700,
	//  objdump): journals twice (@0x86B4B0) on this node (call-order reconstruction); tail decrease (@0x48CD50).
	static void State_843700(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0);
			node->_86B4B0(0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2AB (@843970,
	//  objdump): documented skeleton state (helper+store state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_843970(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x300 (@0x843930,
	//  objdump): runs HelperStub842E30 (documented stub);
	//  a nonzero result stores method information pairing
	//  Handler_8430F0 -> Handler_843480 with
	//  GlobalScriptsArray[285] via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_843930(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t out = 0;
		HelperStub842E30(thread, &out);
		if (out != 0)
		{
			thread->StoreMethodInformation(&Handler_8430F0, 0, &Handler_843480,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[285]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x301 (@843420,
	//  objdump): journals twice (@0x86B4B0) on this node (call-order reconstruction); tail decrease (@0x48CD50).
	static void State_843420(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0);
			node->_86B4B0(0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x302 (@8439D0,
	//  objdump): documented skeleton state (helper+store state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_8439D0(ScriptThread* thread, void*)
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
	static void HelperStub842FB0(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: documented no-op stub for script-local helper (native body not decoded in-session).
	static void HelperStub842E30(ScriptThread*, uint32_t*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("weapon_placeholder", "WeaponPlaceHolder", false, true);

		//  *(inst+0x60) = 0x8430F0 (native ctor).
		inst->SetField60(&Handler_8430F0);

		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0xa84, nullptr, 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0xa7f, nullptr, 0);
		inst->AddMember(0xa80, nullptr, 0);
		inst->AddMember(0xa71, (char*)"false", 0);
		inst->AddMember(0xa72, nullptr, 0);
		inst->AddMember(0xa85, (char*)"-1", 0);
		inst->AddMember(0xa86, (char*)"-1", 0);
		inst->AddMember(0xa87, nullptr, 0);

		inst->AddMethod(0x105, &Handler_8430F0, &State_843380);
		inst->AddMethod(0x13a, &Handler_8430F0, &State_843210);
		inst->AddMethod(0x13c, &Handler_8430F0, &State_843270);
		inst->AddMethod(0x144, &Handler_8430F0, &State_843910);
		inst->AddMethod(0x161, &Handler_8430F0, &State_843250);
		inst->AddMethod(0x1e7, &Handler_8430F0, &State_843170);
		inst->AddMethod(0x249, &Handler_8430F0, &State_8433A0);
		inst->AddMethod(0x24a, &Handler_843480, &State_843700);
		inst->AddMethod(0x2ab, &Handler_843480, &State_843970);
		inst->AddMethod(0x300, &Handler_8430F0, &State_843930);
		inst->AddMethod(0x301, &Handler_8430F0, &State_843420);
		inst->AddMethod(0x302, &Handler_843480, &State_8439D0);

		inst->AddLocal(&Handler_8430F0, nullptr);
		inst->AddLocal(&Handler_8430F0, nullptr);
		inst->AddLocal(&Handler_8430F0, nullptr);
		inst->AddLocal(&Handler_842CA0, nullptr);
		inst->AddLocal(&Handler_843480, tINTEGER);
		inst->AddLocal(&Handler_843480, nullptr);
		inst->AddLocal(&Handler_843480, tINTEGER);
		inst->AddLocal(&Handler_842D20, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

weapon_placeholder::Create();
