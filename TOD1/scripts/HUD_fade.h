//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6A65E0, Handler_6A5CF0 @0x6A5CF0, Handler_6A5D40 @0x6A5D40,
//    State_6A5DB0 @0x6A5DB0, State_6A5E60 @0x6A5E60, Helper_6A5DE0 @0x6A5DE0,
//    Handler_6A5E90 @0x6A5E90, State_6A5F10 @0x6A5F10, State_6A5F60 @0x6A5F60,
//    State_6A5F80 @0x6A5F80, Local_6A5FB0 @0x6A5FB0, State_6A6420 @0x6A6420,
//    State_6A64B0 @0x6A64B0, State_6A6540 @0x6A6540.
//
//  HUD full-screen fade-to-colour overlay: resolves the node named
//  "FadeToColorBG", paints its four corner colours, then ramps its
//  opacity property (id 0x28) up over m_FadeIn, holds it for m_Hold and
//  ramps it back down over m_FadeOut. The class registers five members
//  (0x107C, 0x107D, 0x107E, 0x936, 0x107F) and eight methods; the
//  actual ramp runs in Local_6A5FB0, a ten-state ticker.
class HUD_fade : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_fade", "Node", false, true);

		inst->SetField60(&Handler_6A5E90);

		//  AddMethod push order (native): state, thread, id.
		inst->AddMethod(0x11E, &Handler_6A5CF0, &State_6A5E60);
		inst->AddMethod(0x11F, &Handler_6A5D40, &State_6A5DB0);
		inst->AddMethod(0x13A, &Handler_6A5E90, &State_6A5F10);
		inst->AddMethod(0x1B5, &Handler_6A5D40, &State_6A6420);
		inst->AddMethod(0x29A, &Handler_6A5D40, &State_6A64B0);
		inst->AddMethod(0x29B, &Handler_6A5D40, &State_6A6540);
		inst->AddMethod(0x461, &Handler_6A5E90, &State_6A5F60);
		inst->AddMethod(0x4B0, &Handler_6A5E90, &State_6A5F80);

		//  AddLocal x4 (native ctor): proc, type (0 = null type).
		inst->AddLocal(&Handler_6A5E90, nullptr);
		inst->AddLocal(&Handler_6A5CF0, 0);
		inst->AddLocal(&Handler_6A5D40, 0);
		inst->AddLocal(&Local_6A5FB0, nullptr);

		inst->AddMember(0x107C, nullptr, 0);
		inst->AddMember(0x107D, nullptr, 0);
		inst->AddMember(0x107E, nullptr, 0);
		inst->AddMember(0x936, nullptr, 0);
		inst->AddMember(0x107F, nullptr, 0);

		inst->CalculateSize();

		return inst;
	};

private:
	//  Purpose: baked parameter block at [CommonScriptNode+0x18] that
	//  every handler below reads. +0x04 is the resolved FadeToColorBG
	//  node, +0x08 the RGB triple, +0x14/+0x18/+0x1C the fade-in, hold
	//  and fade-out times in seconds.
	struct FadeParams
	{
		unsigned int	m_Unused0;
		Node			*m_Target;
		float			m_Colour[3];
		float			m_FadeIn;
		float			m_Hold;
		float			m_FadeOut;
	};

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

	//  Purpose: native @0x62E140 flag helper (per-file copy): read the
	//  target out of `targetSlot`; bail when there is no target, when
	//  the Common params[0x88] holder is set, or when the target is
	//  already that holder; else keep (flags & 0xFFE) and set bit 1.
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

	//  Purpose: park tail of the three handlers (native 0x6A5ED7 /
	//  0x6A5D70 blocks): state 1, clear SleepRealTime, set Sleeping,
	//  sleep deadline -1. The GetSceneTime read is unconditional — the
	//  guard on the masked flag word tests a bit that the preceding
	//  or'ing always cleared (dead branch), so the scene clock is
	//  always read (@0x48CD00).
	static void ParkTail(ScriptThread* thread)
	{
		thread->GetSceneTime();
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: frame-wait tail of Local_6A5FB0's two ramp paths (native
	//  0x6A6268 / 0x6A63B6 blocks): wait one frame on
	//  Scene::TotalFrames + 1 when the thread is scene-time synced,
	//  otherwise on Scene::NewFrameNumber + 1.
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: handler of methods 0x11E (native 0x6A5CF0): state 0 goes
	//  straight to state 1 and sleeps for -1 (a one-frame stall, no
	//  stack reservation); states 1 and 2 pop two stack words when a
	//  callstack reference is saved and always release the thread with
	//  PopFromCallstack, except when the pop reports 1 (already popped).
	static void Handler_6A5CF0(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;
		}

		if ((state == 1 || state == 2) && thread->HasCallStackRef())
		{
			if (thread->PopFromStackAndSetCurrent(2) == 1)
				return;
		}

		thread->PopFromCallstack();
	}

	//  Purpose: handler of methods 0x11F, 0x1B5, 0x29A and 0x29B (native
	//  0x6A5D40): state 0 parks the thread; states 1 and 2 pop two
	//  stack words when a callstack reference is saved (-1 releases
	//  without parking, 1 returns, 0 parks); any other state releases.
	static void Handler_6A5D40(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			ParkTail(thread);
			return;
		}

		if (state == 1 || state == 2)
		{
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

			ParkTail(thread);
			return;
		}

		thread->PopFromCallstack();
	}

	//  Purpose: handler of methods 0x13A, 0x461 and 0x4B0 (native
	//  0x6A5E90) and the class's field-60 handler: state 0 reserves one
	//  stack word and parks; states 1 and 2 pop two words when a
	//  callstack reference is saved (-1 drops the reserved word then
	//  releases, 1 returns, 0 parks); any other state drops the word
	//  and releases.
	static void Handler_6A5E90(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			thread->AdjustStackSize(1);
			ParkTail(thread);
			return;
		}

		if (state == 1 || state == 2)
		{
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

			ParkTail(thread);
			return;
		}

		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: state setter of methods 0x11E and 0x13A (native
	//  0x6A5E60): bind the Handler_6A5CF0 handler with the
	//  Handler_6A5D40 local entry on the current script node and take
	//  one state message off the thread.
	static void State_6A5E60(ScriptThread* thread)
	{
		thread->StoreMethodInformation(&Handler_6A5CF0, 0, &Handler_6A5D40, ScriptThread::CurrentScriptNode, (Scriptbaked*)GlobalScriptsArray[298]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state setter of method 0x11F (native 0x6A5DB0): bind the
	//  Handler_6A5D40 handler with the Handler_6A5CF0 local entry on the
	//  current script node and take one state message off the thread.
	static void State_6A5DB0(ScriptThread* thread)
	{
		thread->StoreMethodInformation(&Handler_6A5D40, 0, &Handler_6A5CF0, ScriptThread::CurrentScriptNode, (Scriptbaked*)GlobalScriptsArray[298]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: helper @0x6A5DE0: resolve the "FadeToColorBG" node under
	//  the current script node, park it (property 0), store it in the
	//  baked parameter block and re-run the CommonScriptNode node as
	//  the active script node. `done` is set to true only when no
	//  callstack reference existed before and after that switch, so a
	//  nested call aborts the method instead of starting the fade.
	static void Helper_6A5DE0(ScriptThread* thread, bool* done)
	{
		Node* const node = ScriptThread::CurrentScriptNode;

		*done = false;

		if (node == nullptr || node->m_Parameters == nullptr)
			return;

		FadeParams* const params = (FadeParams*)((char*)node->m_Parameters + 0x18);
		Node* const target = node->FindNode("FadeToColorBG");

		node->_86B4B0(0);
		params->m_Target = target;

		if (thread->HasCallStackRef())
			return;

		int word = (int)(uintptr_t)target;

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, &word);

		if (thread->HasCallStackRef())
			return;

		*done = true;
	}

	//  Purpose: state handler of method 0x13A (native 0x6A5F10): resolve
	//  the fade node; when that succeeded bind Handler_6A5E90 with the
	//  Handler_6A5CF0 local entry on the current script node; then take
	//  one state message off the thread.
	static void State_6A5F10(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		bool done = false;

		Helper_6A5DE0(thread, &done);

		if (done)
			thread->StoreMethodInformation(&Handler_6A5E90, 0, &Handler_6A5CF0, node, (Scriptbaked*)GlobalScriptsArray[298]);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x461 (native 0x6A5F60): cancel
	//  the running fade by zeroing the thread's current local word (the
	//  ramp slot Local_6A5FB0 writes) and take one state message off.
	static void State_6A5F60(ScriptThread* thread)
	{
		thread->StackSlotAt((unsigned int)ScriptThread::CurrentLocalOffset) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x4B0 (native 0x6A5F80): run the
	//  fade (Handler_6A5E90 with the Handler_6A5D40 local) on the
	//  current script node and take one state message off.
	static void State_6A5F80(ScriptThread* thread)
	{
		thread->StoreMethodInformation(&Handler_6A5E90, 0, &Handler_6A5D40, ScriptThread::CurrentScriptNode, (Scriptbaked*)GlobalScriptsArray[298]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state setter of methods 0x1B5 (native 0x6A6420): park the
	//  node (property 1), copy the six floats (corner RGB, fade-in,
	//  hold, fade-out) from the caller's argument block into the baked
	//  parameters (parking properties 2..4 first), bind the fade local
	//  and take one state message off.
	static void State_6A6420(ScriptThread* thread, const float* const args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;

		if (node == nullptr || node->m_Parameters == nullptr || args == nullptr)
			return;

		FadeParams* const params = (FadeParams*)((char*)node->m_Parameters + 0x18);

		node->_86B4B0(1);
		params->m_Colour[0] = args[0];
		params->m_Colour[1] = args[1];
		params->m_Colour[2] = args[2];

		node->_86B4B0(2);
		params->m_FadeIn = args[3];

		node->_86B4B0(3);
		params->m_Hold = args[4];

		node->_86B4B0(4);
		params->m_FadeOut = args[5];

		thread->StoreMethodInformation(&Handler_6A5D40, 0, &Local_6A5FB0, node, (Scriptbaked*)GlobalScriptsArray[298]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state setter of method 0x29A (native 0x6A64B0): play the
	//  standard black fade (RGB 0, fade-in 0.2 s, hold 0.3 s, fade-out
	//  0.2 s), bind the fade local and take one state message off.
	static void State_6A64B0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;

		if (node == nullptr || node->m_Parameters == nullptr)
			return;

		FadeParams* const params = (FadeParams*)((char*)node->m_Parameters + 0x18);

		node->_86B4B0(1);
		params->m_Colour[0] = 0.0f;
		params->m_Colour[1] = 0.0f;
		params->m_Colour[2] = 0.0f;

		node->_86B4B0(2);
		params->m_FadeIn = 0.2f;

		node->_86B4B0(3);
		params->m_Hold = 0.3f;

		node->_86B4B0(4);
		params->m_FadeOut = 0.2f;

		thread->StoreMethodInformation(&Handler_6A5D40, 0, &Local_6A5FB0, node, (Scriptbaked*)GlobalScriptsArray[298]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state setter of method 0x29B (native 0x6A6540): same as
	//  the black fade but paints the overlay white (RGB 1, 1, 1).
	static void State_6A6540(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;

		if (node == nullptr || node->m_Parameters == nullptr)
			return;

		FadeParams* const params = (FadeParams*)((char*)node->m_Parameters + 0x18);

		node->_86B4B0(1);
		params->m_Colour[0] = 1.0f;
		params->m_Colour[1] = 1.0f;
		params->m_Colour[2] = 1.0f;

		node->_86B4B0(2);
		params->m_FadeIn = 0.2f;

		node->_86B4B0(3);
		params->m_Hold = 0.3f;

		node->_86B4B0(4);
		params->m_FadeOut = 0.2f;

		thread->StoreMethodInformation(&Handler_6A5D40, 0, &Local_6A5FB0, node, (Scriptbaked*)GlobalScriptsArray[298]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: release tail of Local_6A5FB0 (native 0x6A6367): drop one
	//  stack word and pop the saved callstack entry.
	static void LocalRelease(ScriptThread* thread)
	{
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: ramp-in step of Local_6A5FB0 (native 0x6A6216): write the
	//  running opacity, advance the slot by elapsed scene time divided
	//  by m_FadeIn, go to state 2 and wait one frame.
	static void LocalAdvanceIn(ScriptThread* thread, Node* const target, float* const slot, const float fadeIn)
	{
		target->CallPropertySetter(0x28, slot);
		*slot += Scene::RealTimePassed / fadeIn;
		thread->SetCurrentStackState(2);
		FrameWaitTail(thread);
	}

	//  Purpose: ramp-out step of Local_6A5FB0 (native 0x6A637A): write the
	//  running opacity, advance the slot by elapsed scene time divided
	//  by m_FadeOut, go to state 6 and wait one frame.
	static void LocalAdvanceOut(ScriptThread* thread, Node* const target, float* const slot, const float fadeOut)
	{
		target->CallPropertySetter(0x28, slot);
		*slot -= Scene::RealTimePassed / fadeOut;
		thread->SetCurrentStackState(6);
		FrameWaitTail(thread);
	}

	//  Purpose: finish tail of Local_6A5FB0 (native 0x6A62E7 block):
	//  opacity back to 0, hand the fade node back to the common script
	//  node (0x62E140 flag clear) and continue through states 8 and 9 —
	//  bind the fade local once more, then release the thread.
	static void LocalFinish(ScriptThread* thread, Node* const node, float* const slot)
	{
		const float zero = 0.0f;
		FadeParams* const params = (FadeParams*)((char*)node->m_Parameters + 0x18);

		params->m_Target->CallPropertySetter(0x28, &zero);

		int word = (int)(uintptr_t)params->m_Target;

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, &word);

		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(8);

			if (result == -1)
			{
				LocalRelease(thread);
				return;
			}

			if (result == 1)
				return;
		}

		thread->StoreMethodInformation(&Local_6A5FB0, 0, &Handler_6A5D40, node, (Scriptbaked*)GlobalScriptsArray[298]);

		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(9);

			if (result == -1)
			{
				LocalRelease(thread);
				return;
			}

			if (result == 1)
				return;
		}

		LocalRelease(thread);
	}

	//  Purpose: ten-state fade ticker (native 0x6A5FB0) started by the
	//  setters above. State 0 reserves a stack word, resolves and paints
	//  the fade node (four corner colours through the Sprite colour
	//  setters, opacity 0); 1 and 2 poll the caller's callstack and ramp
	//  the opacity 0 -> 1 over m_FadeIn; 3 repeats the poll; 4 and 5 hold
	//  the full overlay; 6 and 7 ramp it back 1 -> 0 over m_FadeOut; 8
	//  re-binds the ticker; 9 releases the thread.
	static void Local_6A5FB0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();

		if (node == nullptr || node->m_Parameters == nullptr)
			return;

		FadeParams* const params = (FadeParams*)((char*)node->m_Parameters + 0x18);
		float* const slot = (float*)&thread->CurrentLocalSlot(0);
		const int state = thread->CurrentStackState();

		switch (state)
		{
		case 0:
			{
				thread->AdjustStackSize(1);

				ScriptThread::CurrentScriptNode = CommonScriptNode;
				node->_86B4B0(1);

				int word = (int)(uintptr_t)params->m_Target;

				Helper_62E110(thread, &word);

				if (thread->HasCallStackRef())
				{
					const int result = thread->PopFromStackAndSetCurrent(1);

					if (result == -1)
					{
						LocalRelease(thread);
						return;
					}

					if (result == 1)
						return;
				}
			}
			break;

		case 1:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);

				if (result == -1)
				{
					LocalRelease(thread);
					return;
				}

				if (result == 1)
					return;
			}
			break;

		case 2:
		case 3:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(3);

				if (result == -1)
				{
					LocalRelease(thread);
					return;
				}

				if (result == 1)
					return;
			}
			break;

		case 4:
		case 5:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(5);

				if (result == -1)
				{
					LocalRelease(thread);
					return;
				}

				if (result == 1)
					return;
			}

			*slot = 1.0f;
			break;

		case 6:
		case 7:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(7);

				if (result == -1)
				{
					LocalRelease(thread);
					return;
				}

				if (result == 1)
					return;
			}
			break;

		case 8:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(8);

				if (result == -1)
				{
					LocalRelease(thread);
					return;
				}

				if (result == 1)
					return;
			}

			thread->StoreMethodInformation(&Local_6A5FB0, 0, &Handler_6A5D40, node, (Scriptbaked*)GlobalScriptsArray[298]);
			break;

		case 9:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(9);

				if (result == -1)
				{
					LocalRelease(thread);
					return;
				}

				if (result == 1)
					return;
			}

			LocalRelease(thread);
			return;

		default:
			LocalRelease(thread);
			return;
		}

		if (state == 0 || state == 1)
		{
			//  Paint the overlay: four corner colours from the baked
			//  triple, then opacity 0, then decide whether to ramp.
			Sprite* const sprite = (Sprite*)params->m_Target;
			const ColorRGB colour(params->m_Colour[0], params->m_Colour[1], params->m_Colour[2]);

			if (sprite != nullptr)
			{
				sprite->SetColorRGB1(colour);
				sprite->SetColorRGB2(colour);
				sprite->SetColorRGB3(colour);
				sprite->SetColorRGB4(colour);
			}

			((Node*)params->m_Target)->CallPropertySetter(0x28, slot);
			*slot = 0.0f;

			const float one = 1.0f;

			if (!(params->m_FadeIn > 0.0f))
			{
				//  No fade-in requested: full overlay, go straight to
				//  the hold.
				((Node*)params->m_Target)->CallPropertySetter(0x28, &one);
				thread->SetCurrentStackState(4);
				thread->SetSleepTime(params->m_Hold, true);
				return;
			}

			LocalAdvanceIn(thread, (Node*)params->m_Target, slot, params->m_FadeIn);
			return;
		}

		if (state == 2 || state == 3)
		{
			const float one = 1.0f;

			if (!(1.0f > *slot))
			{
				((Node*)params->m_Target)->CallPropertySetter(0x28, &one);
				thread->SetCurrentStackState(4);
				thread->SetSleepTime(params->m_Hold, true);
				return;
			}

			LocalAdvanceIn(thread, (Node*)params->m_Target, slot, params->m_FadeIn);
			return;
		}

		if (state == 4 || state == 5)
		{
			if (params->m_FadeOut > 0.0f)
			{
				LocalAdvanceOut(thread, (Node*)params->m_Target, slot, params->m_FadeOut);
				return;
			}

			LocalFinish(thread, node, slot);
			return;
		}

		if (state == 6 || state == 7)
		{
			if (*slot > 0.0f)
			{
				LocalAdvanceOut(thread, (Node*)params->m_Target, slot, params->m_FadeOut);
				return;
			}

			LocalFinish(thread, node, slot);
			return;
		}

		//  State 8 already re-bound the ticker; its tail is the state-9
		//  body: poll the caller's callstack once more, then release.
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(9);

			if (result == -1)
			{
				LocalRelease(thread);
				return;
			}

			if (result == 1)
				return;
		}

		LocalRelease(thread);
	}
};

HUD_fade::Create();
