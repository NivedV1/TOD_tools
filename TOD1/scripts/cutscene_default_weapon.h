//  cutscene_default_weapon script class.
//
//  Native ctor @0x637150 (field_60 = Handler_636F00, parent
//  "Model", a3/a4 = 0/1): 19 members, 4 methods, 3 locals,
//  6 distinct bodies.
//  Purpose: default weapon model shown during cutscenes. Method
//  0x56C (State_636FE0) fires global script 0x4EB on the node's
//  params+0x14 companion, then three times journals 0xDC on the
//  Cache node, polls properties 3/3/1 on that companion and
//  TriggerScript(0x48,0xFA) on a node derived from the Cache
//  params+0x3F0 list chain, before installing the one-shot pop
//  handler Handler_636FB0. The other three states are no-op
//  Decrease tails; Handler_636F00 is the park handler.
//
//  Ported members (decoded from TOD-GOG.exe objdump):
//    Handler_636F00 @0x636F00, Handler_636FB0 @0x636FB0,
//    State_636F70 @0x636F70, State_636F80 @0x636F80,
//    State_636F90 @0x636F90, State_636FE0 @0x636FE0.
class cutscene_default_weapon : public Scriptbaked
{
public:
	//  Purpose: read one raw parameter word by byte offset
	//  (0 when the node or its parameters are absent; native
	//  dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: node-pointer parameter word by byte offset.
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (Node*)(uintptr_t)ParamWord(node, byteOffset);
	}

	//  Purpose: poll one entity property word (@869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out). Out is
	//  zeroed first (HUD_mission PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: raw list-chain node for State_636FE0's
	//  TriggerScript targets (@0x637038/@0x63709C/@0x6370FB
	//  addressing, objdump): the Cache params+0x3F0 word is
	//  walked as [[word+4]+4], then the GlobalScriptsArray[65]
	//  (@0xA3B8A8) element-size word at +0x24 is multiplied by
	//  0x94/0x98/0x9C (three successive list slots) and added to
	//  that walk, and the word there is the target node. Null /
	//  implausible-pointer guards are port-side (native
	//  dereferences directly).
	static Node* ListChainNode(const uint32_t chainWord, const uint32_t multiplier)
	{
		if (chainWord < 0x1000000)
			return nullptr;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		const uint32_t elemSize = list65 ? *(const uint32_t*)((const char*)list65 + 0x24) : 0;
		const uint32_t step1 = *(const uint32_t*)(uintptr_t)(chainWord + 4);
		if (step1 < 0x1000000)
			return nullptr;
		const uint32_t step2 = *(const uint32_t*)(uintptr_t)(step1 + 4);
		const uintptr_t addr = (uintptr_t)elemSize * multiplier + step2;
		if (addr < 0x1000000)
			return nullptr;
		return (Node*)(uintptr_t)*(const uint32_t*)addr;
	}

	//  Purpose: field_60 thread handler @0x636F00 (thread handler
	//  for methods 0x13A/0x13B/0x56B and the first local; objdump):
	//  state 0 falls straight into the park epilogue, states 1/2
	//  pop via PopFromStackAndSetCurrent(2) @48E8F0 when a saved
	//  callstack ref exists (-1 -> PopFromCallstack @48E470,
	//  1 -> plain return), any other state pops the callstack.
	//  No AdjustStackSize and no stack-size decrement
	//  (HUD_mission Handler_6D8660 shape). Park: state = 1,
	//  Sleeping set / SleepRealTime cleared, scene time read,
	//  sleep deadline -1.
	static void Handler_636F00(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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

	//  Purpose: one-shot pop handler @0x636FB0 (thread handler
	//  for method 0x56C and its two tNUMBER locals; objdump):
	//  state 0 grows the stack by 2 (AdjustStackSize(2) @48E6A0),
	//  then unconditionally drops 2 from the stack-size word
	//  ([thread+0x34] += -2) and tail-jmps to PopFromCallstack
	//  @48E470.
	static void Handler_636FB0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		if (thread->GetCurrentStackElement()->m_Current == 0)
			thread->AdjustStackSize(2);
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13A (@0x636F70, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x636f70 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_636F70(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x636F80, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x636f80 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_636F80(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x56B (@0x636F90, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x636f90 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_636F90(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x56C (@0x636FE0, objdump):
	//  fires TriggerGlobalScript(0x4EB) @86A340 on the current
	//  node's params+0x14 companion (saved-ref bail to the
	//  Decrease tail), then three times: journals _86B4B0(0xDC)
	//  on CacheScriptNode, polls property 3, 3 and 1 respectively
	//  on the params+0x14 companion (@869E80), and calls
	//  TriggerScript(0x48,0xFA) @86A2B0 with the polled word on
	//  the Cache params+0x3F0 list-chain node at multipliers
	//  0x94/0x98/0x9C (each gated on the saved callstack ref).
	//  Finally installs Handler_636FB0 via
	//  StoreMethodInformation @48CDF0 (phase -1, current node, no
	//  script) when there is no saved ref, and tail-calls
	//  DecreaseStateMessageCount. CurrentScriptNode is never
	//  reassigned here (native keeps it in ebp throughout).
	static void State_636FE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const companion = ParamNode(node, 0x14);
		if (companion)
			companion->TriggerGlobalScript(0x4EB, nullptr);
		if (!thread || thread->HasCallStackRef())
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}

		const uint32_t chainWord = ParamWord(CacheScriptNode, 0x3F0);
		const uint32_t propertyIds[3] = {3, 3, 1};
		const uint32_t multipliers[3] = {0x94, 0x98, 0x9C};

		for (int i = 0; i < 3; ++i)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			uint32_t polled = 0;
			PollWord_869E80(companion, propertyIds[i], polled);
			if (Node* const target = ListChainNode(chainWord, multipliers[i]))
				target->TriggerScript(0x48, 0xFA, (const uint8_t*)&polled);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		thread->StoreMethodInformation(&Handler_636FB0, 0, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("cutscene_default_weapon", "Model", false, true);
		inst->AddMember(0x10f2, nullptr, 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x1234, nullptr, 0);
		inst->AddMember(0x6c0, nullptr, 0);
		inst->AddMember(0x1159, (char*)"false", 0);
		inst->AddMember(0x6bb, nullptr, 0);
		inst->AddMember(0xa77, (char*)"1", 0);
		inst->AddMember(0x123e, nullptr, 0);
		inst->AddMember(0x1156, nullptr, 0);
		inst->AddMember(0x115a, nullptr, 0);
		inst->AddMember(0x123f, nullptr, 0);
		inst->AddMember(0x11bc, nullptr, 0);
		inst->AddMember(0xa67, nullptr, 0);
		inst->AddMember(0xf5d, nullptr, 0);
		inst->AddMember(0xc7c, nullptr, 0);
		inst->AddMember(0xa2c, nullptr, 0);
		inst->AddMember(0x1152, nullptr, 0);
		inst->AddMember(0x111f, nullptr, 0);
		inst->AddMember(0x1153, nullptr, 0);
		inst->SetField60(&Handler_636F00);
		inst->AddMethod(0x13a, &Handler_636F00, &State_636F70);
		inst->AddMethod(0x13b, &Handler_636F00, &State_636F80);
		inst->AddMethod(0x56b, &Handler_636F00, &State_636F90);
		inst->AddMethod(0x56c, &Handler_636FB0, &State_636FE0);
		inst->AddLocal(&Handler_636F00, nullptr);
		inst->AddLocal(&Handler_636FB0, tNUMBER);
		inst->AddLocal(&Handler_636FB0, tNUMBER);
		inst->CalculateSize();
		return inst;
	};
};

cutscene_default_weapon::Create();
