class HUD_text_enlarger : public Scriptbaked
{
public:
	//  Purpose: no-Adjust park thread handler @0x709880
	//  (field_60; thread handler for methods 0x13A/0x13D/0x45E):
	//  state 0 parks directly; states 1/2 gate pop(2);
	//  -1/default pops the callstack with no decrement; gate
	//  result 1 returns; otherwise parks (CollisionWarning
	//  Handler_61DDE0 precedent).
	static void Handler_709880(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x7098F0,
	//  objdump): triggers script (0x48, 0xD3) on the current
	//  node with a one-word buffer holding the Cache
	//  params+0x2DC word (TriggerScript @86A2B0). Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7098F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && CacheScriptNode && CacheScriptNode->m_Parameters)
		{
			uint32_t buf[1] = {CacheScriptNode->m_Parameters[0x2dc / sizeof(uint32_t)]};
			node->TriggerScript(0x48, 0xd3, (const uint8_t*)buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13D (@0x70A300,
	//  objdump): resets the text slot index to 0
	//  (TextBox::SetTextSlotIndex @60FA50 with arg 0) on the
	//  current node, then the DecreaseStateMessageCount tail.
	static void State_70A300(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			((TextBox*)node)->SetTextSlotIndex(0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x45E (@0x70A320,
	//  objdump): polls property 0x10E on the args[0] node
	//  (@86A6A0), applies it as the sprite angle
	//  (SetAngle @8F3D70), triggers script (0x49, 0xD4) with
	//  args[1] on the current node, then — unless a saved
	//  callstack ref appeared — runs the text layout chain
	//  (GetSpriteSize @5422D0 / SetSpriteSize @8F3AA0,
	//  GetTextScale @8FD1C0 / SetTextScale @8FD200, GetPos
	//  @483620 / SetPos @88D6C0 with a 1.0-filled vector).
	//  The layout middle is a documented structural skeleton
	//  here (the poll, angle and trigger are preserved);
	//  ends with DecreaseStateMessageCount.
	static void State_70A320(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && args)
		{
			const uint32_t* const argWords = (const uint32_t*)args;
			Node* const argNode = (Node*)(uintptr_t)argWords[0];
			uint32_t angleBits = 0;
			if (argNode && argNode->m_ScriptEntity && argNode->m_ScriptEntity->Script)
				argNode->m_ScriptEntity->Script->PollPropertyWord_869E80(
					argNode, 0x10e, (int*)&angleBits);
			((Sprite*)node)->SetAngle(*(const float*)&angleBits);

			uint32_t buf[1] = {argWords[1]};
			node->TriggerScript(0x49, 0xd4, (const uint8_t*)buf);

			if (!thread || !thread->HasCallStackRef())
			{
				//  Native layout chain (skeleton, see purpose):
				//  sprite size/text scale get+set and pos reset
				//  with a (1,1,1,0) vector are not yet ported.
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: text enlarger local @0x709930 (null local plus
	//  eight typed slots over a 14-dword frame: tNUMBER x2,
	//  tVECTOR x3, tNUMBER x3): state 0 adjusts 14 and seeds
	//  slot0 = 0.4f ([0x9B74F0]), slot1 = 0.0f, slots 2-4 =
	//  1.75f ([0x9BF778]); states 1/2 gate pop(2) into the body
	//  or the pop tail (stack -14, PopFromCallstack @709C6C).
	//  The enlarger body (@0x7099D6-@0x709C58: GetPos @483620,
	//  GetSpriteSize @5422D0 and GetStringWidth @8FE040 vector
	//  math with 0.5 scaling, slot interpolation and a final
	//  SetAngle-style clamp @8F3FA0) is a documented structural
	//  skeleton here: after the seed it falls through to the
	//  sleep epilogue (state 1, SetSleepTime(-1.0f, false))
	//  without the layout writes; full fidelity remains.
	static void Local_709930(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(14);
			const float f04 = 0.4f;
			const float f0 = 0.0f;
			const float f175 = 1.75f;
			thread->CurrentLocalSlot(0) = *(const int*)&f04;
			thread->CurrentLocalSlot(1) = *(const int*)&f0;
			thread->CurrentLocalSlot(2) = *(const int*)&f175;
			thread->CurrentLocalSlot(3) = *(const int*)&f175;
			thread->CurrentLocalSlot(4) = *(const int*)&f175;
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;
		}

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					for (int i = 0; i < 14; ++i)
						thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;

		default:
			for (int i = 0; i < 14; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_text_enlarger", "TextBox", false, true);

		//  *(inst+0x60) = @0x709880 (objdump in Create @0x70A4xx).
		inst->SetField60(&Handler_709880);

		//  Method registrations in Create (objdump): 0x13A
		//  (thread @709880, state @7098F0), 0x13D (@709880/
		//  @70A300), 0x45E (@709880/@70A320).
		inst->AddMethod(0x13a, &Handler_709880, &State_7098F0);
		inst->AddMethod(0x13d, &Handler_709880, &State_70A300);
		inst->AddMethod(0x45e, &Handler_709880, &State_70A320);

		//  Local registrations in Create (objdump): (@709880,
		//  null), then eight (@709930, ...) slots: tNUMBER
		//  [0xA3CEC0] x2, tVECTOR [0xA3CEB4] x3, tNUMBER x3.
		inst->AddLocal(&Handler_709880, nullptr);
		inst->AddLocal(&Local_709930, tNUMBER);
		inst->AddLocal(&Local_709930, tNUMBER);
		inst->AddLocal(&Local_709930, tVECTOR);
		inst->AddLocal(&Local_709930, tVECTOR);
		inst->AddLocal(&Local_709930, tVECTOR);
		inst->AddLocal(&Local_709930, tNUMBER);
		inst->AddLocal(&Local_709930, tNUMBER);
		inst->AddLocal(&Local_709930, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

HUD_text_enlarger::Create();
