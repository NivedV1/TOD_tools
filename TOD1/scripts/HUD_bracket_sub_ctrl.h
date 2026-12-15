//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x698B90, Handler_6986F0 @0x6986F0, Helper_698790 @0x698790,
//    State_698760 @0x698760, State_698840 @0x698840, Local_698860 @0x698860,
//    State_698B20 @0x698B20.
//
//  HUD bracket sub-controller: smooth in/out interpolation of the +0x84
//  scalar on two bracket child nodes (tween-in, hold, tween-out). The
//  three registered methods are 0x13A (fetch both bracket nodes + their
//  current scalars), 0x491 (write an interpolated scalar to both
//  brackets — also triggered globally by the local below) and 0x4D0
//  (start the tween: store the in/out durations and spawn the local).
class HUD_bracket_sub_ctrl : public Scriptbaked
{
public:
	//  Native 0x6986F0 (objdump). Purpose: field_60 thread handler and
	//  shared method handler for methods 0x13A and 0x491: switch on the
	//  current stack state ([thread+0x40]->+8). State 0 -> park.
	//  States 1/2 -> when the thread has a saved callstack ref
	//  ([thread+0x3C]) PopFromStackAndSetCurrent(2): -1 ->
	//  PopFromCallstack (no stack-size change on this tail, native
	//  0x698751 tail-calls @0x48E470 directly), 1 -> plain return,
	//  0 -> falls into the park block. State >2 -> release
	//  (PopFromCallstack). Park block (native 0x698720): state 1,
	//  flags &= ~SleepRealTime(25) | Sleeping(24), one GetSceneTime
	//  (@48CD00) when bit 25 was clear before the write, sleep
	//  deadline -1. Ported as the shared ParkTail idiom.
	static void Handler_6986F0(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			ParkTail(thread);
			return;
		}

		if (state == 1 || state == 2)
		{
			if (!thread->HasCallStackRef())
			{
				ParkTail(thread);
				return;
			}

			const int result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
			{
				ReleaseTail(thread);
				return;
			}
			if (result == 1)
				return;

			ParkTail(thread);
			return;
		}

		//  State > 2 (native 0x698751): release.
		ReleaseTail(thread);
	}

	//  Native 0x698790 (objdump). Purpose: method 0x13A body — fetch
	//  the two bracket child nodes of the current script node and their
	//  current +0x84 scalars. Reads node->m_FirstChild (node+0x44) into
	//  params[1], its m_NextSibling (+0x34) into params[2]; bails with
	//  *out = 0 when either is missing. Otherwise journal the scalars:
	//  params[6] = bit-copied float from first+0x84 (marker 5) and
	//  params[7] = bit-copied float from second+0x84 (marker 6), and
	//  *out = 1. Uses ScriptThread::CurrentScriptNode as 'this'.
	static void Helper_698790(ScriptThread*, uint32_t* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* params = node->m_Parameters;

		Node* first = node->m_FirstChild;
		node->_86B4B0(0);
		params[0x04 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)first;
		if (!first)
		{
			*out = 0;
			return;
		}

		Node* second = first->m_NextSibling;
		node->_86B4B0(1);
		params[0x08 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)second;
		if (!second)
		{
			*out = 0;
			return;
		}

		node->_86B4B0(5);
		params[6] = *(uint32_t*)((char*)first + 0x84);

		node->_86B4B0(6);
		params[7] = *(uint32_t*)((char*)second + 0x84);

		*out = 1;
	}

	//  Native 0x698760 (objdump). Purpose: method 0x491 handler —
	//  write the scalar word carried in the args block
	//  (*(uint32_t*)args) to +0x84 of both bracket nodes cached at
	//  params[1]/params[2] of the current script node, then the
	//  DecreaseStateMessageCount (@48CD50) tail.
	static void State_698760(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* params = node->m_Parameters;

		const uint32_t value = args ? *(const uint32_t*)args : 0;

		Node* first = (Node*)(uintptr_t)params[0x04 / sizeof(uint32_t)];
		Node* second = (Node*)(uintptr_t)params[0x08 / sizeof(uint32_t)];
		*(uint32_t*)((char*)first + 0x84) = value;
		*(uint32_t*)((char*)second + 0x84) = value;

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x698840 (objdump). Purpose: method 0x13A handler —
	//  run Helper_698790 into a stack out-slot, then the
	//  DecreaseStateMessageCount tail.
	static void State_698840(ScriptThread* thread, void*)
	{
		uint32_t out = 0;
		Helper_698790(thread, &out);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x698860 (objdump; jump table @0x698AF4, 8 entries:
	//  0 -> 0x698890 setup, 1 -> 0x69899D advance-in, 2/3 -> 0x6988B8
	//  gated resume, 4 -> 0x698911 switch to out phase, 5 ->
	//  0x698A91 advance-out, 6/7 -> 0x6989DC gated out-phase resume,
	//  >7 -> release). Purpose: the AddLocal proc behind the tween —
	//  three local slots: slot0 = starting scalar (bit-copied from
	//  params[6] at setup), slot1 = interpolated output scalar,
	//  slot2 = elapsed seconds. Node params layout used:
	//  [1]/[2] bracket nodes, [3] target scalar, [4] in-duration,
	//  [5] out-duration, [6] start scalar bits, [7] final scalar bits.
	//  In phase: v = slot0 + (target - slot0) * (slot2/inDuration),
	//  clamped into [target, slot0]; out phase:
	//  v = target + (slot0 - target) * (slot2/outDuration), same
	//  clamp. Each interpolation frame publishes v via
	//  Node::TriggerGlobalScript(0x491, &v) (@86A340), then advances
	//  slot2 by Scene::RealTimePassed (@A3DCC0), stores the next
	//  state and frame-waits one frame (TotalFrames+1 when
	//  scene-time synced, else NewFrameNumber+1, @A3DCE4/@A3DCE0).
	//  When the phase duration elapses: out phase end writes the
	//  final scalars (params[6] -> first+0x84, params[7] ->
	//  second+0x84) and releases; out-phase setup resets slot2 = 0.
	//  Release tail (native 0x698A1D): stack size -= 3 (three
	//  DecrementStackSize) then PopFromCallstack.
	static void Local_698860(ScriptThread* thread)
	{
		Node* node = thread->CurrentCallStackNode();
		uint32_t* params = node->m_Parameters;

		float* slot0 = (float*)&thread->CurrentLocalSlot(0);
		float* slot1 = (float*)&thread->CurrentLocalSlot(1);
		float* slot2 = (float*)&thread->CurrentLocalSlot(2);

		const float target = *(const float*)&params[0x0C / sizeof(uint32_t)];
		const float inDuration = *(const float*)&params[0x10 / sizeof(uint32_t)];
		const float outDuration = *(const float*)&params[0x14 / sizeof(uint32_t)];

		const int state = thread->CurrentStackState();
		switch (state)
		{
		case 0:
			thread->AdjustStackSize(3);
			*slot0 = *(const float*)&params[0x18 / sizeof(uint32_t)];
			*slot2 = 0.0f;
			break;

		case 2:
		case 3:
			if (!GatePop(thread, 3))
				return;
			break;

		case 1:
		{
			if (!GatePop(thread, 1))
				return;
			*slot2 += Scene::RealTimePassed;
			thread->SetCurrentStackState(2);
			FrameWaitTail(thread);
			return;
		}

		case 4:
		{
			if (!GatePop(thread, 4))
				return;
			*slot2 = 0.0f;
			break;
		}

		case 5:
		{
			if (!GatePop(thread, 5))
				return;
			*slot2 += Scene::RealTimePassed;
			thread->SetCurrentStackState(6);
			FrameWaitTail(thread);
			return;
		}

		case 6:
		case 7:
			if (!GatePop(thread, 7))
				return;
			break;

		default:
			ReleaseTail(thread);
			return;
		}

		if (state == 0 || state == 2 || state == 3)
		{
			//  In phase (native 0x6988DA common check / 0x698940 lerp).
			if (inDuration > *slot2)
			{
				float v = target;
				v -= *slot0;
				v *= (*slot2 / inDuration);
				v += *slot0;
				if (*slot0 > v)
					v = *slot0;
				else if (v > target)
					v = target;

				*slot1 = v;
				node->TriggerGlobalScript(0x491, &v);

				//  Fall into the case-1 advance (native 0x69898D
				//  recomputes the local slot block and falls through).
				if (!GatePop(thread, 1))
					return;
				*slot2 += Scene::RealTimePassed;
				thread->SetCurrentStackState(2);
				FrameWaitTail(thread);
				return;
			}

			float v = target;
			node->TriggerGlobalScript(0x491, &v);

			//  Fall into the case-4 switch (native falls through into
			//  0x698911): reset elapsed and start the out phase.
			if (!GatePop(thread, 4))
				return;
			*slot2 = 0.0f;
		}

		//  Final check (native 0x6989FA) for the out phase.
		if (outDuration > *slot2)
		{
			float v = *slot0;
			v -= target;
			v *= (*slot2 / outDuration);
			v += target;
			if (*slot0 > v)
				v = *slot0;
			else if (v > target)
				v = target;

			*slot1 = v;
			node->TriggerGlobalScript(0x491, &v);

			//  Fall into the case-5 advance (native 0x698A81).
			if (!GatePop(thread, 5))
				return;
			*slot2 += Scene::RealTimePassed;
			thread->SetCurrentStackState(6);
			FrameWaitTail(thread);
			return;
		}

		//  Out phase finished (native 0x698A05): final scalars onto
		//  both bracket nodes, then release.
		Node* first = (Node*)(uintptr_t)params[0x04 / sizeof(uint32_t)];
		Node* second = (Node*)(uintptr_t)params[0x08 / sizeof(uint32_t)];
		*(uint32_t*)((char*)first + 0x84) = params[0x18 / sizeof(uint32_t)];
		*(uint32_t*)((char*)second + 0x84) = params[0x1C / sizeof(uint32_t)];
		ReleaseTail(thread);
	}

	//  Native 0x698B20 (objdump). Purpose: method 0x4D0 handler —
	//  start the tween: store the three stack args into node params
	//  [3]/[4]/[5] (with _86B4B0 journaling markers 2/3/4), then
	//  StoreMethodInformation (@48CE10 -> @48CD70) binding
	//  Handler_6986F0 as the thread handler, Local_698860 as the
	//  local proc, the current script node, and the class'
	//  Scriptbaked* from GlobalScriptsArray[312] (@A3BC84); tail
	//  DecreaseStateMessageCount.
	static void State_698B20(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* params = node->m_Parameters;

		const uint32_t* in = (const uint32_t*)args;

		node->_86B4B0(2);
		params[3] = in[0];

		node->_86B4B0(3);
		params[4] = in[1];

		node->_86B4B0(4);
		params[5] = in[2];

		thread->StoreMethodInformation(&Handler_6986F0, 0, &Local_698860, node, (Scriptbaked*)GlobalScriptsArray[312]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_bracket_sub_ctrl", "Model", false, true);

		inst->SetField60(&Handler_6986F0);

		//  AddMethod push order (native): state, thread, id.
		inst->AddMethod(0x13A, &Handler_6986F0, &State_698840);
		inst->AddMethod(0x491, &Handler_6986F0, &State_698760);
		inst->AddMethod(0x4D0, &Handler_6986F0, &State_698B20);

		//  AddLocal x4: proc 0x698860; the three locals share the
		//  number type object @0xA3CEC0; slot 0 registers a null type
		//  (native pushes 0).
		inst->AddLocal(&Handler_6986F0, nullptr);
		inst->AddLocal(&Local_698860, tNUMBER);
		inst->AddLocal(&Local_698860, tNUMBER);
		inst->AddLocal(&Local_698860, tNUMBER);

		inst->CalculateSize();
		return inst;
	}

private:
	//  Purpose: gated pop used by Local_698860 (native idiom, e.g.
	//  @0x6988BF/@0x698918/@0x6989E3): when the thread has a saved
	//  callstack ref ([thread+0x3C]) call
	//  PopFromStackAndSetCurrent(stackIndex); -1 -> release tail
	//  (native 0x698A1D: stack size -= 3 then PopFromCallstack),
	//  1 -> plain return (parked). Returns false when the caller
	//  must stop. Unlike HUD_SimpleCountdown's GatePop the release
	//  here drops three stack words, so it is inlined in this
	//  helper rather than the callers.
	static bool GatePop(ScriptThread* thread, const int stackIndex)
	{
		if (!thread->HasCallStackRef())
			return true;

		const int result = thread->PopFromStackAndSetCurrent(stackIndex);
		if (result == -1)
		{
			ReleaseTail(thread);
			return false;
		}
		if (result == 1)
			return false;
		return true;
	}

	//  Purpose: shared park tail of Handler_6986F0 (native 0x698720):
	//  state 1, clear SleepRealTime (bit 25), set Sleeping (bit 24),
	//  sleep deadline -1, and one GetSceneTime (@48CD00) scene-clock
	//  read when bit 25 was clear before the write (first park).
	static void ParkTail(ScriptThread* thread)
	{
		if (!thread->HasCallStackRef())
			thread->GetSceneTime();
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: frame-wait tail of the local's advance states
	//  (native 0x698ACB): when thread bit 0x10000000 is set wait on
	//  Scene::TotalFrames + 1 (@A3DCE4), otherwise on
	//  Scene::NewFrameNumber + 1 (@A3DCE0); both stored at
	//  [thread+0x30] via SetFrameWait.
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: release tail of Local_698860 (native 0x698A1D):
	//  drop the three local stack words (addw $-3 to the stack-size
	//  half at [thread+0x34]) and pop the callstack (@48E470).
	static void ReleaseTail(ScriptThread* thread)
	{
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}
};
