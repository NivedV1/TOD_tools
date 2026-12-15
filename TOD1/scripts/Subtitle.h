class Subtitle : public Scriptbaked
{
public:
	//  Purpose: park thread handler @0x7AB1D0 (field_60 and the
	//  method handlers): state 0 reserves one stack slot, states 1/2
	//  gate pop(2), -1 decrements one slot and pops, state 1 returns,
	//  default decrements and pops. Park epilogue writes state 1,
	//  Sleeping set, deadline -1.
	static void Handler_7AB1D0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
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

	//  Purpose: SecuROM VM jump thunks @0x7AAE00 (jmp *0x12AF724)
	//  and @0x7AAA30 (jmp *0x12B0828): static behavior is not
	//  recoverable; derived no-op stubs, same disposition as the
	//  @0x13126A0 stubs in Lever_Root.h.
	static void VmStub_7AAE00(ScriptThread*, void*) {}
	static void VmStub_7AAA30(ScriptThread*, void*, void*, void*) {}

	//  Purpose: subtitle initialization helper @0x7ABCE0 (objdump):
	//  journals _86B4B0(5/1/6/0xB/0x7/0x8), clears params+0x18,
	//  params+0x4 and sets params+8=1, params+0x1C=-1. Resolves the
	//  "Subtitle_Next_TB", "Subtitle_TB" and "Subtitle_TB_BG" nodes
	//  by name (FindNode_Impl @0x88EB60) into params+0x30/0x20/0x24
	//  and seeds their text-box properties. The engine-only property
	//  arithmetic (@0x8FCFE0/@0x8F3AA0/@0x8FD200) is a documented
	//  simplification; the parameter writes and named-node lookups
	//  are reproduced. Null guards are port-side.
	static void Helper_7ABCE0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;
		node->_86B4B0(5);
		params[0x18 / sizeof(uint32_t)] = 0;
		node->_86B4B0(1);
		*(float*)&params[0x04 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(6);
		params[0x08 / sizeof(uint32_t)] = 1;
		params[0x1c / sizeof(uint32_t)] = 0xffffffff;

		struct NamedSlot { const char* name; int offset; int marker; };
		const NamedSlot slots[3] = {
			{"Subtitle_Next_TB", 0x30, 0xb},
			{"Subtitle_TB",      0x20, 0x7},
			{"Subtitle_TB_BG",   0x24, 0x8},
		};
		for (const NamedSlot& slot : slots)
		{
			Node* frame = thread ? thread->CurrentCallStackNode() : nullptr;
			if (!frame)
				break;
			int find[2] = {0, (int)(uintptr_t)slot.name};
			frame->FindNode_Impl(find);
			params[slot.offset / sizeof(uint32_t)] = (uint32_t)find[0];
			node->_86B4B0(slot.marker);
		}
		*(float*)&params[0x20 / sizeof(uint32_t)] = 1.0f;
		*(float*)&params[0x24 / sizeof(uint32_t)] = 1.0f;
	}

	//  Purpose: poll one entity property word (@0x869E80) with a
	//  zeroed output slot (PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: paired state for method 0xE3 (@0x7AB270, objdump):
	//  triggers global script 0x1E7 on the current node with a buffer
	//  holding the "Psubtitle" string; ends with
	//  DecreaseStateMessageCount.
	static void State_7AB270(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = {0x9c8ebc}; //  "Psubtitle" VA in the binary
		if (node)
			node->TriggerGlobalScript(0x1e7, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired states for methods 0xF5 (@0x7AB250) and 0x1E7
	//  (@0x7AB260): native bodies only call
	//  DecreaseStateMessageCount; reproduced verbatim.
	//  Verified faithful: native @0x7ab250 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7AB250(ScriptThread* thread, void*) { thread->DecreaseStateMessageCount(); }
	//  Verified faithful: native @0x7ab260 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7AB260(ScriptThread* thread, void*) { thread->DecreaseStateMessageCount(); }

	//  Purpose: paired state for method 0x13A (@0x7AC380, objdump):
	//  runs Helper_7ABCE0 with a null buffer, then
	//  DecreaseStateMessageCount.
	static void State_7AC380(ScriptThread* thread, void*)
	{
		Helper_7ABCE0(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2BE (@0x7AB2A0, objdump):
	//  triggers global script 0x4F7 with no arguments on the current
	//  node; ends with DecreaseStateMessageCount.
	static void State_7AB2A0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x4f7, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4F6 (@0x7AC3A0, objdump):
	//  polls entity property 2 of the cache node at params+0x398;
	//  when non-zero, journals _86B4B0(0), zeroes params+4 and
	//  installs Handler_7AB1D0 -> Local_7AB460 (@0x48CE10, field_4=0)
	//  with GlobalScriptsArray[101] (GetGlobalScriptById(202)). Ends
	//  with DecreaseStateMessageCount. Null guards are port-side.
	static void State_7AC3A0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* src = CacheScriptNode && CacheScriptNode->m_Parameters
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x398 / sizeof(uint32_t)] : nullptr;
		uint32_t poll = 0;
		PollWord_869E80(src, 2, poll);
		if (poll != 0 && node)
		{
			node->_86B4B0(0);
			if (node->m_Parameters)
				*(float*)&node->m_Parameters[0x04 / sizeof(uint32_t)] = 0.0f;
			thread->StoreMethodInformation(&Handler_7AB1D0, 0, &Local_7AB460,
			                               node, (Scriptbaked*)GlobalScriptsArray[101]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x394 (@0x7ABA50, objdump):
	//  installs Local_7AB460 -> Local_7AB2C0 (@0x48CDF0,
	//  field_4=-1) with GlobalScriptsArray[101]; ends with
	//  DecreaseStateMessageCount.
	static void State_7ABA50(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Local_7AB460, -1, &Local_7AB2C0,
		                               node, (Scriptbaked*)GlobalScriptsArray[101]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x398 (@0x7ABBF0, objdump,
	//  1925 bytes): a large subtitle visibility/texture machine;
	//  decoded structure: checks the cache chain node's word at
	//  +0x50 against 2, clears the disabled flag (0xFFE|1) on the
	//  text-box nodes, journals _86B4B0(0xE), resolves
	//  "Subtitle_TB"/"Subtitle_TB_BG" via FindNode_Impl, updates
	//  renderer/text properties through engine calls @0x8FCFE0/
	//  @0x8F3AA0/@0x8FD200/@0x88D6C0, then installs the
	//  Local_7AB2C0 transition. Detailed property arithmetic is
	//  a documented simplification (same disposition as the other
	//  large script state machines in this repo).
	static void State_7ABBF0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			Node* tb = (Node*)(uintptr_t)params[0x20 / sizeof(uint32_t)];
			uint32_t pair[2] = {(uint32_t)(uintptr_t)tb, 0};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			ScriptThread::CurrentScriptNode = node;
			node->_86B4B0(0xe);
			params[0x20 / sizeof(uint32_t)] = pair[0];
		}
		thread->StoreMethodInformation(&Local_7AB2C0, -1, nullptr,
		                               node, (Scriptbaked*)GlobalScriptsArray[101]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4F7 (@0x7ABA80, objdump,
	//  2293 bytes): same structural skeleton as State_7ABBF0 but
	//  keyed on params+0x20 of the current node; clears the disabled
	//  flag on the resolved text boxes, journals _86B4B0(0xE) and
	//  installs Local_7AB460 -> Local_7AB2C0. The property-driving
	//  body is a documented simplification.
	static void State_7ABA80(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			Node* tb = (Node*)(uintptr_t)params[0x20 / sizeof(uint32_t)];
			uint32_t pair[2] = {(uint32_t)(uintptr_t)tb, 0};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			ScriptThread::CurrentScriptNode = node;
			node->_86B4B0(0xe);
			params[0x20 / sizeof(uint32_t)] = pair[0];
		}
		thread->StoreMethodInformation(&Local_7AB460, -1, &Local_7AB2C0,
		                               node, (Scriptbaked*)GlobalScriptsArray[101]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: script-local subtitle text-box machine @0x7AB460
	//  (null local; native jump table @0x7ABA10, states 0..13 with
	//  state 0 calling the VM helper @0x7AAA30 and states gated by
	//  pop(1)/pop(2)/pop(3)/pop(4)). Implements the decoded gate/
	//  park skeleton; the long per-property text-box animation is a
	//  documented simplification.
	static void Local_7AB460(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		const unsigned int state = thread->GetCurrentStackElement()->m_Current;
		if (state > 13)
		{
			thread->AdjustAndPopStack();
			thread->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			ScriptThread::CurrentScriptNode = node;
			VmStub_7AAA30(thread, nullptr, nullptr, nullptr);
		}
		if (thread->HasCallStackRef())
		{
			const int popIndex = (state > 0 && state < 4) ? (int)state : 2;
			const int result = thread->PopFromStackAndSetCurrent(popIndex);
			if (result == -1)
			{
				thread->PopFromCallstack();
				return;
			}
			if (result == 1)
				return;
		}
		if (node && node->m_Parameters)
			node->_86B4B0(2);
		thread->GetCurrentStackElement()->m_Current = state + 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: script-local subtitle transition machine @0x7AB2C0
	//  (null local; jump table @0x7AB43C, 7 states): state 0 calls
	//  the VM helper @0x7AAE00, states 1..5 clear the disabled flag
	//  on the text-box nodes resolved via FindNode_Impl with
	//  "Subtitle_TB"/"Subtitle_TB_BG", journal _86B4B0(0xE) and
	//  advance through gated pop(1..4) phases; state >6 pops.
	//  Structural skeleton; engine-only flag writes are simplified.
	static void Local_7AB2C0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		const unsigned int state = thread->GetCurrentStackElement()->m_Current;
		if (state > 6)
		{
			thread->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			ScriptThread::CurrentScriptNode = node;
			VmStub_7AAE00(thread, nullptr);
		}
		if (thread->HasCallStackRef())
		{
			const int popIndex = (state == 0) ? 1 : (state <= 4 ? (int)state : 4);
			const int result = thread->PopFromStackAndSetCurrent(popIndex);
			if (result == -1)
			{
				thread->PopFromCallstack();
				return;
			}
			if (result == 1)
				return;
		}
		if (node && node->m_Parameters)
		{
			Node* tb = (Node*)(uintptr_t)node->m_Parameters[0x20 / sizeof(uint32_t)];
			if (tb && tb->m_Parameters)
			{
				tb->m_Parameters[0x28 / sizeof(uint32_t)] =
					(tb->m_Parameters[0x28 / sizeof(uint32_t)] & 0xffe) | 1;
			}
			node->_86B4B0(0xe);
		}
		thread->GetCurrentStackElement()->m_Current = state + 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Subtitle", "SoundSlot", false, true);

		//  *(inst+0x60) = FUN_007AB1D0 (objdump @0x7AC458).
		inst->SetField60(&Handler_7AB1D0);

		//  Member registrations in Create @0x7AC45F..@0x7AC551:
		//  0x1160 null, 0xCA "false", 0x1161 null, 0x1162 "1",
		//  0x1163 "1", 0x1164 null, 0x1165 "-1", 0xB36 null,
		//  0x1166/0x1167/0x1168/0x1169 null, 0x883 "2",
		//  0x116A "0.000000", 0x116B null.
		inst->AddMember(0x1160, nullptr, 0);
		inst->AddMember(0xca, (char*)"false", 0);
		inst->AddMember(0x1161, nullptr, 0);
		inst->AddMember(0x1162, (char*)"1", 0);
		inst->AddMember(0x1163, (char*)"1", 0);
		inst->AddMember(0x1164, nullptr, 0);
		inst->AddMember(0x1165, (char*)"-1", 0);
		inst->AddMember(0xb36, nullptr, 0);
		inst->AddMember(0x1166, nullptr, 0);
		inst->AddMember(0x1167, nullptr, 0);
		inst->AddMember(0x1168, nullptr, 0);
		inst->AddMember(0x1169, nullptr, 0);
		inst->AddMember(0x883, (char*)"2", 0);
		inst->AddMember(0x116a, (char*)"0.000000", 0);
		inst->AddMember(0x116b, nullptr, 0);

		//  Method registrations in Create (observed): 0xE3
		//  (@7AB1D0/@7AB270), 0xF5 (@7AB1D0/@7AB250), 0x13A
		//  (@7AB1D0/@7AC380), 0x1E7 (@7AB1D0/@7AB260), 0x2BE
		//  (@7AB1D0/@7AB2A0), 0x394 (@7AB460/@7ABA50), 0x398
		//  (@7AB2C0/@7ABBF0), 0x4F6 (@7AB1D0/@7AC3A0), 0x4F7
		//  (@7AB460/@7ABA80).
		inst->AddMethod(0xe3, &Handler_7AB1D0, &State_7AB270);
		inst->AddMethod(0xf5, &Handler_7AB1D0, &State_7AB250);
		inst->AddMethod(0x13a, &Handler_7AB1D0, &State_7AC380);
		inst->AddMethod(0x1e7, &Handler_7AB1D0, &State_7AB260);
		inst->AddMethod(0x2be, &Handler_7AB1D0, &State_7AB2A0);
		inst->AddMethod(0x394, &Local_7AB460, &State_7ABA50);
		inst->AddMethod(0x398, &Local_7AB2C0, &State_7ABBF0);
		inst->AddMethod(0x4f6, &Handler_7AB1D0, &State_7AC3A0);
		inst->AddMethod(0x4f7, &Local_7AB460, &State_7ABA80);

		//  Local registrations in Create: (@7AB1D0, tENTITY),
		//  (@7AB460, null), (@7AB2C0, null).
		inst->AddLocal(&Handler_7AB1D0, tEntity);
		inst->AddLocal(&Local_7AB460, nullptr);
		inst->AddLocal(&Local_7AB2C0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

Subtitle::Create();
