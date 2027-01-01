//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6A2A70, Handler_6A2600 @0x6A2600, State_6A2670 @0x6A2670,
//    State_6A26B0 @0x6A26B0, State_6A2780 @0x6A2780, State_6A27F0 @0x6A27F0,
//    Local_6A2860 @0x6A2860, State_6A29B0 @0x6A29B0, State_6A2A40 @0x6A2A40.
//
//  HUD countdown text box: displays an optionally-ticking "00:00" label
//  and fades it in through its opacity property. The class registers one
//  member (0x108D) and five methods (0x13B start/show, 0x1D7, 0x286 pair
//  the local ticker with the handler, 0x344, 0x4B6 clear, 0x4B7 show)
//  plus one tNUMBER local (the opacity ticker) that drives the fade.
class HUD_countdown : public Scriptbaked
{
public:
	//  Purpose: gated pop of `words` stack words through
	//  PopFromStackAndSetCurrent (native idiom shared by
	//  Handler_6A2600 and Local_6A2860): -1 -> release
	//  (DecrementStackSize + PopFromCallstack @0x48E470), 1 ->
	//  plain parked return, no saved callstack ref (or 0) ->
	//  fall through and continue the state body.
	static bool GatePop(ScriptThread* thread, const int words)
	{
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(words);

			if (result == -1)
			{
				thread->DecrementStackSize();
				thread->PopFromCallstack();
				return false;
			}

			if (result == 1)
				return false;
		}

		return true;
	}

	//  Purpose: park tail of Handler_6A2600 (native 0x6A2720 block):
	//  state 1, clear SleepRealTime (bit 25), set Sleeping (bit 24),
	//  sleep deadline -1. Unlike HUD_bracket's native, the
	//  GetSceneTime read here is unconditional — the je-guard on the
	//  masked flags value tests a bit that the preceding or'ing always
	//  cleared (dead branch), so the scene clock is always read
	//  (@0x48CD00) and the deadline word at [thread+0x2C] is set to -1.
	static void ParkTail(ScriptThread* thread)
	{
		thread->GetSceneTime();
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: release tail of the >2-state exit in Handler_6A2600 and
	//  of Local_6A2860's post-trigger exit (native tail jmp 0x48E470):
	//  pop the saved callstack entry. Handler_6A2600's gated -1 branch
	//  additionally drops one stack word first (see GatePop).
	static void ReleaseTail(ScriptThread* thread)
	{
		thread->PopFromCallstack();
	}

	//  Purpose: frame-wait tail of the local's advance path (native
	//  0x6A27E0 block): wait one frame on Scene::TotalFrames + 1
	//  (@A3DCE4) when the thread is scene-time synced, otherwise on
	//  Scene::NewFrameNumber + 1 (@A3DCE0); both via SetFrameWait.
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: property poll wrapper (native 0x869E80, this =
	//  node->[0x40] script entity): reads property `propertyIndex` of
	//  the node's script entity into `out`. Shared helper, copied per
	//  file (character_action_ctrl idiom).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: native @0x62E110 flag helper (per-file copy): bail
	//  when Common params[0x88] is set or target null; else SetFlags
	//  on the target node with (flags & 0xFFE).
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		if (CommonScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: native @0x62E140 flag helper (per-file copy): bail
	//  when target equals Common params+0x84, params+0x88 != 0, or
	//  target null; else SetFlags((flags & 0xFFE) | 1) on the target.
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	//  Purpose: native @0x62E180 pair-flag helper (per-file copy):
	//  when pair[0] is non-null, SetFlags((flags & 0xFFF) | pair[1]).
	static void Helper_62E180(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: native @0x62E1B0 pair-flag helper (per-file copy):
	//  when pair[0] non-null, SetFlags((flags & ~mask) & 0xFFF).
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & ~pair[1]) & 0xFFF));
	}

	//  Native 0x6A2600 (objdump). Purpose: field_60 thread handler and
	//  shared method handler for all five registered methods (0x13B,
	//  0x1D7, 0x286, 0x344, 0x4B6, 0x4B7): switch on the current stack
	//  state. State 0 -> park. States 1/2 -> gated pop(2): -1 ->
	//  release (DecrementStackSize + PopFromCallstack tail
	//  @0x48E470), 1 -> plain return, 0/park -> park block. States >2
	//  -> release. Park block (native 0x6A2720): state 1, flags |=
	//  Sleeping (bit 24) and clear SleepRealTime (bit 25), the
	//  GetSceneTime read is unconditional (the guard bit is dead), and
	//  the sleep deadline at [thread+0x2C] is -1. Ported as ParkTail.
	static void Handler_6A2600(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			ParkTail(thread);
			return;
		}

		if (state == 1 || state == 2)
		{
			if (!GatePop(thread, 2))
				return;

			ParkTail(thread);
			return;
		}

		//  State > 2 (native 0x6A2751): release.
		ReleaseTail(thread);
	}

	//  Native 0x6A2670 (objdump). Purpose: state-0 initializer for
	//  method 0x13B: poll property word 1 of the current node's script
	//  entity (@0x869E80, this = node->[0x40]), run the node's
	//  one-shot refresh @_86B4B0(0), store the polled word into
	//  params[1], then DecreaseStateMessageCount (@0x48CD50).
	static void State_6A2670(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;

		uint32_t polled = 0;
		PollWord_869E80(node, 1, polled);

		node->_86B4B0(0);

		node->m_Parameters[0x04 / sizeof(uint32_t)] = polled;

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x6A26B0 (objdump). Purpose: handler for method 0x4B7
	//  (show): trigger the clear script (0x4B6) globally on the
	//  current node (@0x86A340); then, when the thread has no saved
	//  callstack ref ([thread+0x3C] == 0), poll property word 2 and,
	//  when non-zero, fade the text box in — SetOpacity(1.0f) on the
	//  node (@0x8F3FA0) and CallPropertySetter(0x28, 1.0f) on the
	//  params[1] node (@0x86A6C0) — finish with the CurrentScriptNode
	//  = CommonScriptNode dance (@0xA3B75C <- @0xA3B590) and the
	//  pair of Helper_62E110 flag clears on the node and then the
	//  params[1] word, the second gated on HasCallStackRef; tail is
	//  DecreaseStateMessageCount.
	static void State_6A26B0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;

		node->TriggerGlobalScript(0x4B6, nullptr);

		if (!thread->HasCallStackRef())
		{
			uint32_t polled = 0;
			PollWord_869E80(node, 2, polled);

			if (polled != 0)
			{
				((TextBox*)node)->SetOpacity(1.0f);

				const float one = 1.0f;
				if (Node* target = (Node*)(uintptr_t)node->m_Parameters[0x04 / sizeof(uint32_t)])
					target->CallPropertySetter(0x28, &one);
			}

			int word = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &word);

			if (!thread->HasCallStackRef())
			{
				word = (int)node->m_Parameters[0x04 / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, &word);
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x6A2780 (objdump). Purpose: unregistered pair-flag
	//  thunk: dance (CurrentScriptNode = CommonScriptNode) and run
	//  Helper_62E180 on the current node with the pair {node, 4},
	//  then — when the thread has no saved callstack ref — again with
	//  the pair {params[1], 4}; tail is DecreaseStateMessageCount.
	//  Not registered in the ctor (orphaned native helper kept for
	//  completeness).
	static void State_6A2780(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;

		uint32_t pair[2] = { (uint32_t)(uintptr_t)node, 4 };

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E180(thread, pair);

		if (!thread->HasCallStackRef())
		{
			pair[0] = node->m_Parameters[0x04 / sizeof(uint32_t)];
			pair[1] = 4;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(thread, pair);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x6A27F0 (objdump). Purpose: unregistered pair-flag
	//  thunk, nested-params variant of State_6A2780 (Helper_62E1B0
	//  instead of Helper_62E180); same dance, pair {node, 4} then
	//  {params[1], 4}, same callstack gate and tail.
	//  Not registered in the ctor.
	static void State_6A27F0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;

		uint32_t pair[2] = { (uint32_t)(uintptr_t)node, 4 };

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E1B0(thread, pair);

		if (!thread->HasCallStackRef())
		{
			pair[0] = node->m_Parameters[0x04 / sizeof(uint32_t)];
			pair[1] = 4;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x6A2860 (objdump). Purpose: the registered tNUMBER local
	//  (opacity ticker), called with the current stack element word in
	//  ebx and its params at [ebx+0x18]; runs against the thread's
	//  local slot 0 (a float). Switch on the current stack state:
	//  state 0 -> AdjustStackSize(1), reset the slot, print the static
	//  "00:00" text into the stack element's text box and copy it to
	//  the params[1] text box, then set the slot to 1.0f and fall into
	//  the common tail. States 1/2 -> gated pop(2), state 3 -> gated
	//  pop(3), states >3 -> release (drop one word + pop callstack).
	//  Common tail (native 0x6A2930 block): when slot0 > 0.0f fade in
	//  — SetOpacity(slot0) on the element and
	//  CallPropertySetter(0x28, slot0) on the params[1] node — then
	//  slot0 -= Scene::RealTimePassed (@A3DCC0), state 1, and the
	//  frame-wait tail. When slot0 <= 0.0f trigger the clear script
	//  (0x4B6) globally, gated pop(3), release.
	static void Local_6A2860(ScriptThread* thread)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;

		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			thread->AdjustStackSize(1);

			TextBox* element = (TextBox*)node;

			element->SetText("00:00");

			if (Node* target = (Node*)(uintptr_t)node->m_Parameters[0x04 / sizeof(uint32_t)])
				((TextBox*)target)->SetText(element->GetText());

			float& slot0 = *(float*)&thread->CurrentLocalSlot(0);
			slot0 = 1.0f;
		}
		else if (state == 1 || state == 2)
		{
			if (!GatePop(thread, 2))
				return;
		}
		else if (state == 3)
		{
			if (!GatePop(thread, 3))
				return;
		}
		else
		{
			//  State > 3 (native 0x6A28A0): drop one word, pop callstack.
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		//  Common tail (native 0x6A2930).
		float& slotRef = *(float*)&thread->CurrentLocalSlot(0);
		float slot0 = slotRef;

		if (slot0 > 0.0f)
		{
			((TextBox*)node)->SetOpacity(slot0);

			if (Node* target = (Node*)(uintptr_t)node->m_Parameters[0x04 / sizeof(uint32_t)])
				target->CallPropertySetter(0x28, &slot0);

			slot0 -= Scene::RealTimePassed;

			slotRef = slot0;

			thread->SetCurrentStackState(1);
			FrameWaitTail(thread);
			return;
		}

		node->TriggerGlobalScript(0x4B6, nullptr);

		if (!GatePop(thread, 3))
			return;

		ReleaseTail(thread);
	}

	//  Native 0x6A29B0 (objdump). Purpose: handler for method 0x4B6
	//  (clear): SetText("") on the current node's text box and on the
	//  params[1] text box (@0x8FD8F0, text "" @0x9B3356), then the
	//  dance and Helper_62E140 on the node and then the params[1]
	//  word (each pair gated on HasCallStackRef for the continuation);
	//  when the thread has no saved callstack ref, pair the local
	//  ticker with this state via StoreMethodInformation (@0x48CDF0,
	//  field_4 = 0, no thread handler, no script); tail is
	//  DecreaseStateMessageCount.
	static void State_6A29B0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;

		((TextBox*)node)->SetText("");

		if (Node* target = (Node*)(uintptr_t)node->m_Parameters[0x04 / sizeof(uint32_t)])
			((TextBox*)target)->SetText("");

		int word = (int)(uintptr_t)node;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, &word);

		if (!thread->HasCallStackRef())
		{
			word = (int)node->m_Parameters[0x04 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &word);

			if (!thread->HasCallStackRef())
				thread->StoreMethodInformation(&Local_6A2860, 0, nullptr,
				                               ScriptThread::CurrentScriptNode, nullptr);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x6A2A40 (objdump). Purpose: handler for method 0x286:
	//  pair the shared Handler_6A2600 thread handler with the local
	//  ticker Local_6A2860 via StoreMethodInformation (@0x48CE10,
	//  field_4 = 0, current node, global script "HUD_countdown"
	//  @0xA3B89C), then DecreaseStateMessageCount (tail jmp
	//  @0x48CD50).
	static void State_6A2A40(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_6A2600, 0, &Local_6A2860,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("HUD_countdown"));

		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		//  Native 0x6A2A70 (objdump): singleton guard on the built flag
		//  @0xA3AFBC; pool alloc from @0xA3AFC0 vtable+8 (0x64, "" 
		//  @0x9B3356, 0); Scriptbaked ctor @0x48A530 with
		//  ("HUD_countdown" @0x9C2C40, "TextBox" @0x9C2C50, 0, 1).
		Scriptbaked* inst = new Scriptbaked("HUD_countdown", "TextBox", false, true);

		inst->SetField60(&Handler_6A2600);
		inst->AddMember(0x108D, nullptr, 0);
		inst->AddMethod(0x13B, &Handler_6A2600, &State_6A2670);
		inst->AddMethod(0x1D7, &Handler_6A2600, nullptr);
		inst->AddMethod(0x286, &Handler_6A2600, &State_6A2A40);
		inst->AddMethod(0x344, &Handler_6A2600, nullptr);
		inst->AddMethod(0x4B6, &Handler_6A2600, &State_6A29B0);
		inst->AddMethod(0x4B7, &Handler_6A2600, &State_6A26B0);
		inst->AddLocal(&Handler_6A2600, nullptr);
		inst->AddLocal(&Local_6A2860, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

HUD_countdown::Create();
