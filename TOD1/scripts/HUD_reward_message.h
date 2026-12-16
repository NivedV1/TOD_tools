//  HUD_reward_message: reward text banner. Native ctor @0x6F8640
//  (parent Node, a3/a4 = 0/1); 10 members, 10 methods, 23 locals,
//  15 distinct registered bodies plus unregistered callees
//  Local_6F5970 @0x6F5970, Local_6F59E0 @0x6F59E0, Local_6F5A40
//  @0x6F5A40 and the TextSlot helpers @0x6F89B0/@0x6F8B10.
//  field_60 = Handler_6F5800 (park). Methods: 0x11E (sleep handler
//  6F58D0 / state 6F5C80), 0x13A (park / 6F5C20 setup), 0x23A
//  (6F5920 / 6F8320 show-configure), 0x345/0x3BB/0x3BC drive the
//  two animation locals Handler_6F5CC0 (15 locals: rotating
//  scale-in/out banner) and Handler_6F73A0 (5 locals: fade
//  banner), paired states 6F72E0/6F8260 (re-install), 6F7320/
//  6F7360 (set/clear slot+0x34 via 6F59E0/6F5970), 6F82A0/6F82E0
//  (set/clear slot+0x0C), 0x461 (park / 6F5870 position store).
//  Globals: GlobalScriptsArray[40] @0xA3B844 (re-install script
//  slot 0xA3B7A4+4*40), CacheScriptNode @0xA3B58C.
class HUD_reward_message : public Scriptbaked
{
public:
	//  Purpose: TextSlot::SetCurrentIndex @0x6F89B0 asm-shim
	//  (thiscall on the args TextSlot node; TextSlot.h cannot be
	//  included inside LoadScripts() -- master_control_save_ctrl_PC
	//  precedent).
	void SetCurrentIndex_Impl(unsigned int index)
		asm("_ZN8TextSlot15SetCurrentIndexEj");

	//  Purpose: TextSlot::GetCurrentTextContent @0x6F8B10 asm-shim
	//  (thiscall on the args TextSlot node; same precedent).
	char* GetCurrentTextContent_Impl()
		asm("_ZN8TextSlot21GetCurrentTextContentEv");

	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: read a float word at a node's parameters
	//  byteOffset (0 when absent; native dereferences directly).
	static float ParamFloat(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? *(const float*)&node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0.0f;
	}

	//  Purpose: CacheScriptNode float at byteOffset (native reads
	//  [0xA3B58C]->m_Parameters directly).
	static float CacheFloat(int byteOffset)
	{
		return ParamFloat(CacheScriptNode, byteOffset);
	}

	//  Purpose: native @0x62E140 flag helper (per-file copy,
	//  HUD_countdown precedent): bail when target equals the
	//  current node's params+0x84, params+0x88 != 0, or target
	//  null; else SetFlags((flags & 0xFFE) | 1) on the target.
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

	//  Purpose: native @0x62E110 flag helper (per-file copy,
	//  HUD_countdown precedent): bail when Common params[0x88]
	//  is set or target null; else SetFlags(flags & 0xFFE).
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

	//  Purpose: native @0x48CE10 phase 0 install (combo_reaction
	//  InstallStatePair_48CE10 copy): StoreMethodInformation with
	//  field_4 = 0.
	static void InstallStatePair_48CE10(ScriptThread* const thread,
	                                    void (*threadFn)(ScriptThread*),
	                                    void (*stateFn)(ScriptThread*, void*),
	                                    Node* node, Scriptbaked* global)
	{
		thread->StoreMethodInformation(threadFn, 0, stateFn, node, global);
	}

	//  Purpose: native @0x48CDF0 phase -1 install (combo_reaction
	//  InstallStatePair_48CDF0 copy): StoreMethodInformation with
	//  field_4 = -1.
	static void InstallStatePair_48CDF0(ScriptThread* const thread,
	                                    void (*threadFn)(ScriptThread*),
	                                    void (*stateFn)(ScriptThread*, void*),
	                                    Node* node, Scriptbaked* global)
	{
		thread->StoreMethodInformation(threadFn, -1, stateFn, node, global);
	}

	//  Purpose: gated pop shared by the big locals (native idiom):
	//  when a saved callstack ref exists ([thread+0x3C]), call
	//  PopFromStackAndSetCurrent(words) (@0x48E8F0); result -1
	//  drops `drop` stack words (native addw $-drop, [thread+0x34])
	//  and pops the callstack (@0x48E470), result 1 plain-returns;
	//  false means the caller must stop. No ref -> fall through.
	static bool GatePop(ScriptThread* thread, const int words, const int drop)
	{
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(words);
			if (result == -1)
			{
				for (int i = 0; i < drop; ++i)
					thread->DecrementStackSize();
				thread->PopFromCallstack();
				return false;
			}
			if (result == 1)
				return false;
		}
		return true;
	}

	//  Purpose: release tail of the big locals (native 0x6F6C34 /
	//  0x6F815A blocks): drop the adjust count from the stack-size
	//  word, then PopFromCallstack (@0x48E470).
	static void ReleaseTail(ScriptThread* thread, const int drop)
	{
		for (int i = 0; i < drop; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: frame-wait tail of the big locals (native
	//  0x6F728D/0x6F81FC blocks): wait on Scene::TotalFrames + 1
	//  (@0xA3DCE4) when scene-time synced (thread flag bit 28),
	//  else on Scene::NewFrameNumber + 1 (@0xA3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: text width sizing pass repeated through both big
	//  locals (native @0x5422D0 GetSpriteSize / @0x8FE040
	//  GetStringWidth / @0x8F3AA0 SetSpriteSize / @0x8FDCD0
	//  GetActualBoxSize sequence): SetSpriteSize to
	//  {GetStringWidth(+1 optional), oldSize.y, oldSize.z, 0},
	//  then SetSpriteSize to {spriteSize.x, box.y, box.z, 0}.
	//  The native stack-shuffle order is approximated as this
	//  two-pass resize (component sources as decoded; exact
	//  intermediate slot copies are not observable).
	static void SizeToStringWidth(Node* textBox, const bool plusOne)
	{
		if (!textBox)
			return;
		Vector4f size;
		static_cast<Sprite*>(textBox)->GetSpriteSize(size);
		const float width = (float)static_cast<TextBox*>(textBox)->GetStringWidth()
			+ (plusOne ? 1.0f : 0.0f);
		static_cast<Sprite*>(textBox)->SetSpriteSize(Vector4f(width, size.y, size.z, 0.0f));
		static_cast<Sprite*>(textBox)->GetSpriteSize(size);
		Vector4f box;
		static_cast<TextBox*>(textBox)->GetActualBoxSize(box);
		static_cast<Sprite*>(textBox)->SetSpriteSize(Vector4f(size.x, box.y, box.z, 0.0f));
	}

	//  Purpose: park thread handler @0x6F5800 (field_60; also
	//  thread handler for methods 0x13A/0x461; objdump): states
	//  1/2 pop via PopFromStackAndSetCurrent(2) (@0x48E8F0) when
	//  a saved ref exists (-1 -> PopFromCallstack @0x48E470,
	//  1 -> plain return), any other state releases; state 0 and
	//  the fall-through park here: state 1, Sleeping set /
	//  SleepRealTime cleared, GetSceneTime (@0x48CD00,
	//  unconditional: the guard bit was just cleared), sleep
	//  deadline -1 (HUD_mission Handler_6D8660 shape).
	static void Handler_6F5800(ScriptThread* thread)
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

	//  Purpose: sleep thread handler @0x6F58D0 (method 0x11E;
	//  objdump): state 0 sets state 1 and SetSleepTime(-1.0f,
	//  false) (@0x48F2E0, float bits 0xBF800000); states 1/2 pop
	//  via @0x48E8F0(2) gated as Handler_6F5800; any other state
	//  releases via PopFromCallstack.
	static void Handler_6F58D0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;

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
			break;
		}

		thread->PopFromCallstack();
	}

	//  Purpose: sleep thread handler @0x6F5920 (state handler of
	//  the re-installed pairs; objdump): identical shape to
	//  Handler_6F58D0 with its own state-table addresses.
	static void Handler_6F5920(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;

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
			break;
		}

		thread->PopFromCallstack();
	}

	//  Purpose: unregistered callee @0x6F5970 (objdump): called as
	//  (thread, 0) from states 6F7360/6F82E0 and both big locals
	//  with CurrentScriptNode set to the banner node. When the
	//  node's params+0x28 word is 0 or 1, runs Helper_62E110
	//  (@0x62E110) under CommonScriptNode on params+0x04 then
	//  params+0x08 (second gated on HasCallStackRef).
	static void Local_6F5970(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const int flag = (int)parameters[0x28 / sizeof(uint32_t)];
		if (flag != 0 && flag != 1)
			return;

		int slot = (int)parameters[0x04 / sizeof(uint32_t)];
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, &slot);
		if (thread->HasCallStackRef())
			return;

		slot = (int)parameters[0x08 / sizeof(uint32_t)];
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, &slot);
	}

	//  Purpose: unregistered callee @0x6F59E0 (objdump): called as
	//  (thread, 0) from states 6F72E0/6F7320/6F8260/6F82A0 and
	//  both big locals. Runs Helper_62E140 (@0x62E140) under
	//  CommonScriptNode on params+0x04 then params+0x08 (second
	//  gated on HasCallStackRef), unconditionally.
	static void Local_6F59E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const parameters = node->m_Parameters;

		int slot = (int)parameters[0x04 / sizeof(uint32_t)];
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, &slot);
		if (thread->HasCallStackRef())
			return;

		slot = (int)parameters[0x08 / sizeof(uint32_t)];
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, &slot);
	}

	//  Purpose: unregistered setup callee @0x6F5A40 (called by
	//  State_6F5C20 as (thread, outFlag); objdump): resolves
	//  "MenuScreen TB" (journal 3 -> params+0x10), "MidScreen TB"
	//  (journal 4 -> params+0x14), "Reward TB" (journal 0 ->
	//  params+0x04), "Reward TB BG" (journal 1 -> params+0x08)
	//  via FindNode_Impl (@0x88EB60), each gated on
	//  HasCallStackRef; clears the node's text color
	//  (SetTextColor @0x8FCFE0, zero vector), stores
	//  {0, CacheParams+0x84*0.25, 0, 0} into params+0x18
	//  (journal 5), disables the four resolved nodes via
	//  Helper_62E140 under CommonScriptNode (each gated), and
	//  sets *outFlag = 1 on completion.
	static void Local_6F5A40(ScriptThread* thread, int* outFlag)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const parameters = node->m_Parameters;

		struct FindStep { const char* name; int journal; int offset; };
		static const FindStep steps[4] = {
			{ "MenuScreen TB",  3, 0x10 },
			{ "MidScreen TB",   4, 0x14 },
			{ "Reward TB",      0, 0x04 },
			{ "Reward TB BG",   1, 0x08 },
		};
		for (const FindStep& step : steps)
		{
			int findArgs[2] = { 0, (int)(uintptr_t)step.name };
			node->FindNode_Impl(findArgs);
			node->_86B4B0(step.journal);
			parameters[step.offset / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
				return;
		}

		static_cast<TextBox*>(node)->SetTextColor(ColorRGB(0.0f, 0.0f, 0.0f, 0.0f));

		const float cacheVal = CacheFloat(0x84) * 0.25f;
		parameters[0x18 / sizeof(uint32_t)] = 0;
		parameters[0x1C / sizeof(uint32_t)] =
			(uint32_t)*(const uint32_t*)&cacheVal;
		parameters[0x20 / sizeof(uint32_t)] = 0;
		node->_86B4B0(5);

		static const int disableOffsets[4] = { 0x04, 0x08, 0x10, 0x14 };
		for (const int offset : disableOffsets)
		{
			int slot = (int)parameters[offset / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			if (thread->HasCallStackRef())
				return;
		}

		if (outFlag)
			*outFlag = 1;
	}

	//  Purpose: animated banner local @0x6F5CC0 (thread handler
	//  for methods 0x345/0x3BB/0x3BC; 15 locals, AdjustStackSize
	//  15; objdump): node = current stack element node, params
	//  +0x04/+0x08 = Reward TB / Reward TB BG text boxes.
	//  State 0: init slots (slot1 flag 0, slot10 1.0, slot11
	//  0.85, slot12 0.85 when params[3] > 25 else 1.0, slot2
	//  0.5, slot3 0.25, slot7 = Cache+0x88*4), zero text scale
	//  (@0x8FD200), width-size textA (SizeToStringWidth),
	//  SetPos(textA, params+0x18 vec) (@0x88D6C0), anchor textA
	//  at {Cache+0x88 - size.x*0.5, posY, posZ}, property 0x10E
	//  = 0 and 0x28 = 1.0 (@0x86A6C0) on textA, copy text scale
	//  (@0x8FD1C0/@0x8FD200) and sprite size to textB, offset
	//  textB by +2/+2, copy property 0x10E (@0x86A6A0/@0x86A6C0)
	//  and 0x28 = 1.0 to textB; Local_6F5970(0); gate pop(1).
	//  States 2/3 (gate pop(3)): spin -- slot5 = slot4/slot2*360
	//  wrapped by 180, slot6 = slot4/slot2*slot12, text scale
	//  {slot6,slot6}, resize, anchor, property 0x10E = slot5 on
	//  textA, scale/size/pos (+2) to textB, slot4 += dt
	//  (@0xA3DCC0), state 4 + frame wait. States 4/5 (gate
	//  pop(5)): when slot2 < slot4 finish (property 0x10E = 0,
	//  scale {slot12}, resize, copy 0x10E to textB, slot0 =
	//  params+0x24) into 6/7; states 6/7 (gate pop(7)): slot0
	//  -= dt. States 8/9 (gate pop(9)): fade -- slot8 =
	//  clamp01(1 - slot4/slot3) to property 0x28 on both boxes,
	//  slot14 = size.x*0.5, slot9 = clamp(slot12 -
	//  slot4/slot3*slot12, 0, slot12) as text scale, resize,
	//  slot14 = |size.x*0.5 - slot14|, offset both boxes by
	//  +slot14 in x then +-dt*slot7 in y, slot4 += dt,
	//  state 10. States 10/11 (gate pop(11)): when slot3 <
	//  slot4: Local_6F59E0(0), gate pop(12), install pair
	//  (Handler_6F5CC0, Handler_6F5920) phase -1 against
	//  GlobalScriptsArray[40] (@0x48CDF0), gate pop(13),
	//  release (drop 15 + PopFromCallstack). Slot0 <= 0 in 6/7
	//  routes through 10's check with slot4 reset to 0.
	static void Handler_6F5CC0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->CurrentCallStackNode();
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		Node* const textA = ParamNode(node, 0x04);
		Node* const textB = ParamNode(node, 0x08);
		int* const locals = &thread->CurrentLocalSlot(0);
		auto slotF = [&](const int index) -> float& {
			return *(float*)&locals[index];
		};
		const int state = thread->CurrentStackState();

		if (state < 0 || state > 13)
		{
			ReleaseTail(thread, 15);
			return;
		}

		switch (state)
		{
		case 1:
			if (!GatePop(thread, 1, 15))
				return;
			slotF(4) = 0.0f;
			goto State45Check;
		case 2:
		case 3:
			if (!GatePop(thread, 3, 15))
				return;
			goto State23Body;
		case 4:
		case 5:
			if (!GatePop(thread, 5, 15))
				return;
			goto State45Check;
		case 6:
		case 7:
			if (!GatePop(thread, 7, 15))
				return;
			slotF(0) -= Scene::RealTimePassed;
			goto State67Tail;
		case 8:
		case 9:
			if (!GatePop(thread, 9, 15))
				return;
			goto State89Body;
		case 10:
		case 11:
			if (!GatePop(thread, 11, 15))
				return;
			goto State1011Body;
		case 12:
			if (!GatePop(thread, 12, 15))
				return;
			goto State12Body;
		case 13:
			if (!GatePop(thread, 13, 15))
				return;
			ReleaseTail(thread, 15);
			return;
		default:
			break;
		}

		//  State 0 init.
		thread->AdjustStackSize(15);
		locals[1] = 0;
		slotF(10) = 1.0f;
		slotF(11) = 0.85f;
		slotF(12) = ((int)parameters[0x0C / sizeof(uint32_t)] > 25) ? 0.85f : 1.0f;
		slotF(2) = 0.5f;
		slotF(3) = 0.25f;
		slotF(7) = CacheFloat(0x88) * 4.0f;

		if (textA)
		{
			const float zeroScale[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			static_cast<TextBox*>(textA)->SetTextScale(zeroScale);
		}
		SizeToStringWidth(textA, true);
		if (textA)
			textA->SetPos(Vector4f(ParamFloat(node, 0x18), ParamFloat(node, 0x1C),
			                       ParamFloat(node, 0x20), 0.0f));
		if (textA)
		{
			Vector4f pos;
			textA->GetPos(pos);
			Vector4f size;
			static_cast<Sprite*>(textA)->GetSpriteSize(size);
			textA->SetPos(Vector4f(CacheFloat(0x88) - size.x * 0.5f, pos.y, pos.z, 0.0f));
			const float zero = 0.0f;
			textA->CallPropertySetter(0x10e, &zero);
			const float one = 1.0f;
			textA->CallPropertySetter(0x28, &one);
			Vector4f scale;
			static_cast<TextBox*>(textA)->GetTextScale(scale);
			if (textB)
				static_cast<TextBox*>(textB)->SetTextScale((const float*)&scale);
			static_cast<Sprite*>(textA)->GetSpriteSize(size);
			if (textB)
				static_cast<Sprite*>(textB)->SetSpriteSize(Vector4f(size.x, size.y, size.z, 0.0f));
			Vector4f posB;
			textA->GetPos(posB);
			textA->GetPos(posB);
			if (textB)
				textB->SetPos(Vector4f(posB.x + 2.0f, posB.y + 2.0f, posB.z, 0.0f));
			float prop10e = 0.0f;
			textA->GetScriptEntityPropertyValue(0x10e, (uint8_t*)&prop10e);
			if (textB)
				textB->CallPropertySetter(0x10e, &prop10e);
			if (textB)
				textB->CallPropertySetter(0x28, &one);
		}

		ScriptThread::CurrentScriptNode = node;
		Local_6F5970(thread, nullptr);

		if (!GatePop(thread, 1, 15))
			return;
		slotF(4) = 0.0f;

	State45Check:
		if (slotF(2) >= slotF(4))
			goto State23Body;
		if (textA)
		{
			const float zero = 0.0f;
			textA->CallPropertySetter(0x10e, &zero);
		}
		if (textA)
		{
			const float scaleVec[4] = { slotF(12), slotF(12), 0.0f, 0.0f };
			static_cast<TextBox*>(textA)->SetTextScale(scaleVec);
		}
		SizeToStringWidth(textA, true);
		if (textA)
		{
			float prop10e = 0.0f;
			textA->GetScriptEntityPropertyValue(0x10e, (uint8_t*)&prop10e);
			if (textB)
				textB->CallPropertySetter(0x10e, &prop10e);
		}
		locals[0] = (int)parameters[0x24 / sizeof(uint32_t)];
		goto State67Tail;

	State23Body:
		if (locals[1] != 0)
		{
			thread->SetCurrentStackState(2);
			FrameWaitTail(thread);
			return;
		}
		{
			const float inv = 1.0f / slotF(2);
			float angle = slotF(4) * inv * 360.0f;
			if (angle > 180.0f)
				angle -= 360.0f;
			slotF(5) = angle;
			slotF(6) = slotF(4) * inv * slotF(12);
		}
		if (textA)
		{
			const float scaleVec[4] = { slotF(6), slotF(6), 0.0f, 0.0f };
			static_cast<TextBox*>(textA)->SetTextScale(scaleVec);
		}
		SizeToStringWidth(textA, true);
		if (textA)
		{
			Vector4f pos;
			textA->GetPos(pos);
			Vector4f size;
			static_cast<Sprite*>(textA)->GetSpriteSize(size);
			textA->SetPos(Vector4f(CacheFloat(0x88) - size.x * 0.5f, pos.y, pos.z, 0.0f));
			textA->CallPropertySetter(0x10e, &slotF(5));
			Vector4f scale;
			static_cast<TextBox*>(textA)->GetTextScale(scale);
			if (textB)
				static_cast<TextBox*>(textB)->SetTextScale((const float*)&scale);
			static_cast<Sprite*>(textA)->GetSpriteSize(size);
			if (textB)
				static_cast<Sprite*>(textB)->SetSpriteSize(Vector4f(size.x, size.y, size.z, 0.0f));
			Vector4f posB;
			textA->GetPos(posB);
			textA->GetPos(posB);
			if (textB)
				textB->SetPos(Vector4f(posB.x + 2.0f, posB.y + 2.0f, posB.z, 0.0f));
			float prop10e = 0.0f;
			textA->GetScriptEntityPropertyValue(0x10e, (uint8_t*)&prop10e);
			if (textB)
				textB->CallPropertySetter(0x10e, &prop10e);
		}
		slotF(4) += Scene::RealTimePassed;
		thread->SetCurrentStackState(4);
		FrameWaitTail(thread);
		return;

	State67Tail:
		if (slotF(0) <= 0.0f)
		{
			slotF(4) = 0.0f;
			goto State1011Body;
		}
		thread->SetCurrentStackState(6);
		FrameWaitTail(thread);
		return;

	State89Body:
		if (locals[1] != 0)
		{
			thread->SetCurrentStackState(8);
			FrameWaitTail(thread);
			return;
		}
		{
			float fade = 1.0f - slotF(4) / slotF(3);
			if (fade < 0.0f)
				fade = 0.0f;
			slotF(8) = fade;
		}
		if (textA)
			textA->CallPropertySetter(0x28, &slotF(8));
		if (textB)
			textB->CallPropertySetter(0x28, &slotF(8));
		if (textA)
		{
			Vector4f size;
			static_cast<Sprite*>(textA)->GetSpriteSize(size);
			slotF(14) = size.x * 0.5f;
		}
		{
			float v = slotF(12) - (slotF(4) / slotF(3)) * slotF(12);
			if (v < 0.0f)
				v = 0.0f;
			if (v > slotF(12))
				v = slotF(12);
			slotF(9) = v;
		}
		if (textA)
		{
			const float scaleVec[4] = { slotF(9), slotF(9), 0.0f, 0.0f };
			static_cast<TextBox*>(textA)->SetTextScale(scaleVec);
		}
		SizeToStringWidth(textA, true);
		if (textA)
		{
			Vector4f size;
			static_cast<Sprite*>(textA)->GetSpriteSize(size);
			float half = size.x * 0.5f;
			slotF(14) = half > slotF(14) ? half - slotF(14) : slotF(14) - half;
			Vector4f pos;
			textA->GetPos(pos);
			textA->GetPos(pos);
			textA->SetPos(Vector4f(pos.x + slotF(14), pos.y, pos.z, 0.0f));
			if (textB)
			{
				Vector4f posB;
				textB->GetPos(posB);
				textB->GetPos(posB);
				textB->SetPos(Vector4f(posB.x + slotF(14), posB.y, posB.z, 0.0f));
			}
			textA->GetPos(pos);
			textA->GetPos(pos);
			textA->SetPos(Vector4f(pos.x, pos.y + Scene::RealTimePassed * slotF(7), pos.z, 0.0f));
			if (textB)
			{
				Vector4f posB;
				textB->GetPos(posB);
				textB->GetPos(posB);
				textB->SetPos(Vector4f(posB.x, posB.y - Scene::RealTimePassed * slotF(7), posB.z, 0.0f));
			}
		}
		slotF(4) += Scene::RealTimePassed;
		thread->SetCurrentStackState(10);
		FrameWaitTail(thread);
		return;

	State1011Body:
		if (slotF(3) >= slotF(4))
			goto State89Body;
		ScriptThread::CurrentScriptNode = node;
		Local_6F59E0(thread, nullptr);
		if (!GatePop(thread, 12, 15))
			return;

	State12Body:
		InstallStatePair_48CDF0(thread, &Handler_6F5CC0, &Handler_6F5920,
		                        node, (Scriptbaked*)GlobalScriptsArray[40]);
		if (!GatePop(thread, 13, 15))
			return;
		ReleaseTail(thread, 15);
	}

	//  Purpose: fade banner local @0x6F73A0 (thread handler for
	//  methods 0x345/0x3BB/0x3BC; 5 locals, AdjustStackSize 5;
	//  objdump): node = current stack element node, params
	//  +0x04/+0x08 = Reward TB / Reward TB BG. State 0: slot0
	//  flag 0, slot1 0.5; initial text scale {1.2,0.8} when
	//  params+0x2C == 0 else {0.6,0.4}; horizontal alignment 2
	//  (@0x8FD340) on textA, property 0x28 = 0, width-size
	//  (no +1); align textA (params vec in the 0-branch,
	//  Cache+0x8C*1.5 in the other), anchor at Cache+0x88 -
	//  size.x*0.5, property 0x10E = 0; copy alignment, 0x28
	//  (getter/setter), sprite size and pos+1/+1 to textB;
	//  Local_6F5970(0); gate pop(1). States 2/3 (gate pop(3)):
	//  slot4 = clamp01(slot2/slot1) to property 0x28 on both
	//  (via textA getter copy), slot2 += dt, state 4. States
	//  4/5 (gate pop(5)): when slot1 < slot2 finish (0x28 =
	//  1.0 to textB, slot2 = 0) into 8/9 check. States 6/7
	//  (gate pop(7)): slot2 += dt, state 8. States 8/9 (gate
	//  pop(9)): when params+0x24 float < slot2 reset slot2
	//  into 10. States 10/11 (gate pop(11)): slot4 =
	//  clamp01(slot2/slot1), property 0x28 = 1-slot4 to both,
	//  slot2 += dt, state 12. States 12/13 (gate pop(13)):
	//  when slot1 < slot2: Local_6F59E0(0), gate pop(14),
	//  install (Handler_6F73A0, Handler_6F5920) phase -1
	//  against GlobalScriptsArray[40], gate pop(15),
	//  release (drop 5 + PopFromCallstack). Slot0 set parks
	//  each even state via the frame-wait tail.
	static void Handler_6F73A0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->CurrentCallStackNode();
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		Node* const textA = ParamNode(node, 0x04);
		Node* const textB = ParamNode(node, 0x08);
		int* const locals = &thread->CurrentLocalSlot(0);
		auto slotF = [&](const int index) -> float& {
			return *(float*)&locals[index];
		};
		const int state = thread->CurrentStackState();

		if (state < 0 || state > 15)
		{
			ReleaseTail(thread, 5);
			return;
		}

		switch (state)
		{
		case 1:
			if (!GatePop(thread, 1, 5))
				return;
			slotF(2) = 0.0f;
			goto State45Check;
		case 2:
		case 3:
			if (!GatePop(thread, 3, 5))
				return;
			goto State23Body;
		case 4:
		case 5:
			if (!GatePop(thread, 5, 5))
				return;
			goto State45Check;
		case 6:
		case 7:
			if (!GatePop(thread, 7, 5))
				return;
			goto State67Body;
		case 8:
		case 9:
			if (!GatePop(thread, 9, 5))
				return;
			goto State89Check;
		case 10:
		case 11:
			if (!GatePop(thread, 11, 5))
				return;
			goto State1011Body;
		case 12:
		case 13:
			if (!GatePop(thread, 13, 5))
				return;
			goto State1213Check;
		case 14:
			if (!GatePop(thread, 14, 5))
				return;
			goto State14Body;
		case 15:
			if (!GatePop(thread, 15, 5))
				return;
			ReleaseTail(thread, 5);
			return;
		default:
			break;
		}

		//  State 0 init.
		thread->AdjustStackSize(5);
		locals[0] = 0;
		slotF(1) = 0.5f;
		if (textA)
		{
			const bool smallScale = parameters[0x2C / sizeof(uint32_t)] != 0;
			const float scaleVec[4] = { smallScale ? 0.6f : 1.2f, smallScale ? 0.4f : 0.8f, 0.0f, 0.0f };
			static_cast<TextBox*>(textA)->SetTextScale(scaleVec);
			static_cast<TextBox*>(textA)->SetHorizontalAlignment((eHorizontalAlign)2);
			const float zero = 0.0f;
			textA->CallPropertySetter(0x28, &zero);
		}
		SizeToStringWidth(textA, false);
		if (textA)
		{
			if (parameters[0x2C / sizeof(uint32_t)] == 0)
			{
				textA->SetPos(Vector4f(ParamFloat(node, 0x18), ParamFloat(node, 0x1C),
				                       ParamFloat(node, 0x20), 0.0f));
			}
			Vector4f pos;
			textA->GetPos(pos);
			Vector4f size;
			static_cast<Sprite*>(textA)->GetSpriteSize(size);
			if (parameters[0x2C / sizeof(uint32_t)] != 0)
			{
				const float cache8c = CacheFloat(0x8C);
				textA->SetPos(Vector4f(pos.x, cache8c * 0.5f + cache8c, pos.z, 0.0f));
				textA->GetPos(pos);
			}
			textA->SetPos(Vector4f(CacheFloat(0x88) - size.x * 0.5f, pos.y, pos.z, 0.0f));
			const float zero = 0.0f;
			textA->CallPropertySetter(0x10e, &zero);
			Vector4f scale;
			static_cast<TextBox*>(textA)->GetTextScale(scale);
			if (textB)
			{
				static_cast<TextBox*>(textB)->SetHorizontalAlignment(
					static_cast<TextBox*>(textA)->GetHorizontalAlignment());
			}
			float prop28 = 0.0f;
			textA->GetScriptEntityPropertyValue(0x28, (uint8_t*)&prop28);
			if (textB)
				textB->CallPropertySetter(0x28, &prop28);
			static_cast<Sprite*>(textA)->GetSpriteSize(size);
			if (textB)
				static_cast<Sprite*>(textB)->SetSpriteSize(Vector4f(size.x, size.y, size.z, 0.0f));
			Vector4f posB;
			textA->GetPos(posB);
			if (textB)
				textB->SetPos(Vector4f(posB.x + 1.0f, posB.y + 1.0f, posB.z, 0.0f));
		}

		ScriptThread::CurrentScriptNode = node;
		Local_6F5970(thread, nullptr);

		if (!GatePop(thread, 1, 5))
			return;
		slotF(2) = 0.0f;

	State45Check:
		if (slotF(1) >= slotF(2))
			goto State23Body;
		if (textA)
		{
			const float one = 1.0f;
			textA->CallPropertySetter(0x28, &one);
			float prop28 = 0.0f;
			textA->GetScriptEntityPropertyValue(0x28, (uint8_t*)&prop28);
			if (textB)
				textB->CallPropertySetter(0x28, &prop28);
		}
		slotF(2) = 0.0f;
		goto State89Check;

	State23Body:
		if (locals[0] != 0)
		{
			thread->SetCurrentStackState(2);
			FrameWaitTail(thread);
			return;
		}
		{
			float v = slotF(2) / slotF(1);
			if (v < 0.0f)
				v = 0.0f;
			if (v > 1.0f)
				v = 1.0f;
			slotF(4) = v;
		}
		if (textA)
		{
			textA->CallPropertySetter(0x28, &slotF(4));
			float prop28 = 0.0f;
			textA->GetScriptEntityPropertyValue(0x28, (uint8_t*)&prop28);
			if (textB)
				textB->CallPropertySetter(0x28, &prop28);
		}
		slotF(2) += Scene::RealTimePassed;
		thread->SetCurrentStackState(4);
		FrameWaitTail(thread);
		return;

	State67Body:
		if (locals[0] != 0)
		{
			thread->SetCurrentStackState(6);
			FrameWaitTail(thread);
			return;
		}
		slotF(2) += Scene::RealTimePassed;
		thread->SetCurrentStackState(8);
		FrameWaitTail(thread);
		return;

	State89Check:
		if (ParamFloat(node, 0x24) >= slotF(2))
			goto State67Body;
		slotF(2) = 0.0f;
		goto State1011Body;

	State1011Body:
		if (locals[0] != 0)
		{
			thread->SetCurrentStackState(10);
			FrameWaitTail(thread);
			return;
		}
		{
			float v = slotF(2) / slotF(1);
			if (v < 0.0f)
				v = 0.0f;
			if (v > 1.0f)
				v = 1.0f;
			slotF(4) = v;
		}
		if (textA)
		{
			const float inv = 1.0f - slotF(4);
			textA->CallPropertySetter(0x28, &inv);
			float prop28 = 0.0f;
			textA->GetScriptEntityPropertyValue(0x28, (uint8_t*)&prop28);
			if (textB)
				textB->CallPropertySetter(0x28, &prop28);
		}
		slotF(2) += Scene::RealTimePassed;
		thread->SetCurrentStackState(12);
		FrameWaitTail(thread);
		return;

	State1213Check:
		if (slotF(1) >= slotF(2))
			goto State1011Body;
		ScriptThread::CurrentScriptNode = node;
		Local_6F59E0(thread, nullptr);
		if (!GatePop(thread, 14, 5))
			return;

	State14Body:
		InstallStatePair_48CDF0(thread, &Handler_6F73A0, &Handler_6F5920,
		                        node, (Scriptbaked*)GlobalScriptsArray[40]);
		if (!GatePop(thread, 15, 5))
			return;
		ReleaseTail(thread, 5);
	}

	//  Purpose: paired state for method 0x461 @0x6F5870 (objdump):
	//  stores {0, CacheParams+0x84 * 0.25, 0} into params+0x18
	//  (journals _86B4B0(5) on the current node first), then
	//  DecreaseStateMessageCount (@0x48CD50).
	static void State_6F5870(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const float v = CacheFloat(0x84) * 0.25f;
		node->_86B4B0(5);
		node->m_Parameters[0x18 / sizeof(uint32_t)] = 0;
		node->m_Parameters[0x1C / sizeof(uint32_t)] = (uint32_t)*(const uint32_t*)&v;
		node->m_Parameters[0x20 / sizeof(uint32_t)] = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A @0x6F5C20 (objdump):
	//  runs Local_6F5A40 setup with a success out slot; on
	//  failure journals _86B4B0(9) and zeroes params+0x30;
	//  installs (Handler_6F5800, Handler_6F58D0) phase 0 against
	//  GlobalScriptsArray[40] (@0x48CE10) with the current node,
	//  then DecreaseStateMessageCount.
	static void State_6F5C20(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int success = 0;
		Local_6F5A40(thread, &success);
		if (success == 0 && node && node->m_Parameters)
		{
			node->_86B4B0(9);
			node->m_Parameters[0x30 / sizeof(uint32_t)] = 0;
		}
		InstallStatePair_48CE10(thread, &Handler_6F5800, &Handler_6F58D0,
		                        node, (Scriptbaked*)GlobalScriptsArray[40]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E @0x6F5C80 (objdump):
	//  when params+0x30 is non-zero installs (Handler_6F58D0,
	//  Handler_6F5920) phase -1 against GlobalScriptsArray[40]
	//  (@0x48CDF0) with the current node; tail is
	//  DecreaseStateMessageCount.
	static void State_6F5C80(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters
			&& node->m_Parameters[0x30 / sizeof(uint32_t)] != 0)
		{
			InstallStatePair_48CDF0(thread, &Handler_6F58D0, &Handler_6F5920,
			                        node, (Scriptbaked*)GlobalScriptsArray[40]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x345 @0x6F72E0 (objdump):
	//  runs Local_6F59E0(0); when no saved callstack ref remains,
	//  installs (Handler_6F5CC0, Handler_6F5920) phase -1 against
	//  GlobalScriptsArray[40] with the current node; tail is
	//  DecreaseStateMessageCount.
	static void State_6F72E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Local_6F59E0(thread, nullptr);
		if (!thread->HasCallStackRef())
		{
			InstallStatePair_48CDF0(thread, &Handler_6F5CC0, &Handler_6F5920,
			                        node, (Scriptbaked*)GlobalScriptsArray[40]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3BC @0x6F7320 (objdump):
	//  runs Local_6F59E0(0); when no saved callstack ref remains,
	//  sets local slot at byte +0x34 (slot 13 of the 6F5CC0
	//  locals, via [[thread+8]+4][CurrentLocalOffset]) to 1;
	//  tail is DecreaseStateMessageCount.
	static void State_6F7320(ScriptThread* thread, void*)
	{
		Local_6F59E0(thread, nullptr);
		if (!thread->HasCallStackRef())
			*(uint32_t*)&thread->CurrentLocalSlot(0x34 / sizeof(int)) = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3BB @0x6F7360 (objdump):
	//  runs Local_6F5970(0); when no saved callstack ref
	//  remains, clears local slot at byte +0x34 (slot 13) to 0;
	//  tail is DecreaseStateMessageCount.
	static void State_6F7360(ScriptThread* thread, void*)
	{
		Local_6F5970(thread, nullptr);
		if (!thread->HasCallStackRef())
			*(uint32_t*)&thread->CurrentLocalSlot(0x34 / sizeof(int)) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x345 @0x6F8260 (objdump):
	//  runs Local_6F59E0(0); when no saved callstack ref
	//  remains, installs (Handler_6F73A0, Handler_6F5920) phase
	//  -1 against GlobalScriptsArray[40] with the current
	//  node; tail is DecreaseStateMessageCount.
	static void State_6F8260(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Local_6F59E0(thread, nullptr);
		if (!thread->HasCallStackRef())
		{
			InstallStatePair_48CDF0(thread, &Handler_6F73A0, &Handler_6F5920,
			                        node, (Scriptbaked*)GlobalScriptsArray[40]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3BC @0x6F82A0 (objdump):
	//  runs Local_6F59E0(0); when no saved callstack ref
	//  remains, sets local slot at byte +0x0C (slot 3 of the
	//  6F73A0 locals) to 1; tail is
	//  DecreaseStateMessageCount.
	static void State_6F82A0(ScriptThread* thread, void*)
	{
		Local_6F59E0(thread, nullptr);
		if (!thread->HasCallStackRef())
			*(uint32_t*)&thread->CurrentLocalSlot(0x0C / sizeof(int)) = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3BB @0x6F82E0 (objdump):
	//  runs Local_6F5970(0); when no saved callstack ref
	//  remains, clears local slot at byte +0x0C (slot 3) to 0;
	//  tail is DecreaseStateMessageCount.
	static void State_6F82E0(ScriptThread* thread, void*)
	{
		Local_6F5970(thread, nullptr);
		if (!thread->HasCallStackRef())
			*(uint32_t*)&thread->CurrentLocalSlot(0x0C / sizeof(int)) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x23A @0x6F8320 (objdump,
	//  args = configure block): TextSlot at args+0x20 gets
	//  SetCurrentIndex(args[0]) (@0x6F89B0) and its current text
	//  content (@0x6F8B10) is run through tSTRING operation 7
	//  (vtable +0x44, @0x862F50 family) into params+0x0C
	//  (journal 2 first); TriggerScript(0x48, 0xD3, args+0x20
	//  word) (@0x86A2B0) sent to params+0x04 then params+0x08
	//  (each gated on HasCallStackRef); SetTextSlotIndex
	//  (@0x60FA50) from args[0] on both boxes; params+0x24 =
	//  args+0x14 (journal 6), params+0x28 = args+0x18
	//  (journal 7); font/alignment/spacing/color copy from
	//  args+0x10/params+0x14 or args vec per args+0x18 mode
	//  (0: params+0x10 font, args+0x10 spacing, {1,1} scale;
	//  1: params+0x14 font, args+0x10 spacing, args+4 color;
	//  other: skip) onto params+0x04 then mirrored to
	//  params+0x08 (@0x8FD700/@0x8FF2F0 font, @0x8FD270/@0x8FD260
	//  spacing, @0x8FCFE0 color, @0x8FD1C0/@0x8FD200 scale);
	//  journal 8, params+0x2C = args+0x24; installs
	//  (Handler_6F5920, Handler_6F73A0) when args+0x1C == 0 or
	//  (Handler_6F5920, Handler_6F5CC0) when == 1 (phase -1,
	//  GlobalScriptsArray[40]); tail DecreaseStateMessageCount.
	//  The tSTRING operation-7 buffer shaping is approximated
	//  with the content word itself (native stack buffer).
	static void State_6F8320(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		uint32_t* const argWords = (uint32_t*)args;
		auto argWord = [&](int byteOffset) -> uint32_t {
			return argWords[byteOffset / sizeof(uint32_t)];
		};
		Node* const textSlot = (Node*)(uintptr_t)argWord(0x20);
		Node* const textA = ParamNode(node, 0x04);
		Node* const textB = ParamNode(node, 0x08);

		char* content = nullptr;
		if (textSlot)
		{
			((HUD_reward_message*)(void*)textSlot)->SetCurrentIndex_Impl((unsigned int)argWord(0x00));
			content = ((HUD_reward_message*)(void*)textSlot)->GetCurrentTextContent_Impl();
		}
		uint32_t contentWord = (uint32_t)(uintptr_t)content;
		if (tSTRING)
			((DataType*)tSTRING)->PerformOperation(7, &contentWord);
		node->_86B4B0(2);
		parameters[0x0C / sizeof(uint32_t)] = contentWord;

		uint32_t triggerWord = argWord(0x20);
		if (textA)
			textA->TriggerScript(0x48, 0xd3, (const uint8_t*)&triggerWord);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (textB)
			textB->TriggerScript(0x48, 0xd3, (const uint8_t*)&triggerWord);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (textA)
			static_cast<TextBox*>(textA)->SetTextSlotIndex((int)argWord(0x00));
		if (textB)
			static_cast<TextBox*>(textB)->SetTextSlotIndex((int)argWord(0x00));

		node->_86B4B0(6);
		parameters[0x24 / sizeof(uint32_t)] = argWord(0x14);
		node->_86B4B0(7);
		parameters[0x28 / sizeof(uint32_t)] = argWord(0x18);

		const int mode = (int)argWord(0x18);
		if (mode == 1)
		{
			if (Node* fontSrc = ParamNode(node, 0x14))
			{
				const char* font = static_cast<TextBox*>(fontSrc)->GetFont();
				if (textA)
					static_cast<TextBox*>(textA)->SetFont(font);
			}
			if (textA)
				static_cast<TextBox*>(textA)->SetHorizontalSpacing(*(const float*)&argWords[0x10 / sizeof(uint32_t)]);
			if (textA)
			{
				ColorRGB color;
				color.r = *(const float*)&argWords[0x04 / sizeof(uint32_t)];
				color.g = *(const float*)&argWords[0x08 / sizeof(uint32_t)];
				color.b = *(const float*)&argWords[0x0C / sizeof(uint32_t)];
				color.a = 0.0f;
				static_cast<TextBox*>(textA)->SetTextColor(color);
			}
			if (textA)
			{
				const char* font = static_cast<TextBox*>(textA)->GetFont();
				if (textB)
					static_cast<TextBox*>(textB)->SetFont(font);
			}
			if (textA)
			{
				Vector4f scale;
				static_cast<TextBox*>(textA)->GetTextScale(scale);
				if (textB)
					static_cast<TextBox*>(textB)->SetTextScale((const float*)&scale);
				const float spacing = static_cast<TextBox*>(textA)->GetHorizontalSpacing();
				if (textB)
					static_cast<TextBox*>(textB)->SetHorizontalSpacing(spacing);
			}
		}
		else if (mode == 0)
		{
			if (Node* fontSrc = ParamNode(node, 0x10))
			{
				const char* font = static_cast<TextBox*>(fontSrc)->GetFont();
				if (textA)
					static_cast<TextBox*>(textA)->SetFont(font);
			}
			if (textA)
				static_cast<TextBox*>(textA)->SetHorizontalSpacing(*(const float*)&argWords[0x10 / sizeof(uint32_t)]);
			if (textA)
			{
				const float scaleVec[4] = { 1.0f, 1.0f, 0.0f, 0.0f };
				static_cast<TextBox*>(textA)->SetTextScale(scaleVec);
			}
			if (textA)
			{
				ColorRGB color;
				color.r = *(const float*)&argWords[0x04 / sizeof(uint32_t)];
				color.g = *(const float*)&argWords[0x08 / sizeof(uint32_t)];
				color.b = *(const float*)&argWords[0x0C / sizeof(uint32_t)];
				color.a = 0.0f;
				static_cast<TextBox*>(textA)->SetTextColor(color);
			}
			if (textA)
			{
				const char* font = static_cast<TextBox*>(textA)->GetFont();
				if (textB)
					static_cast<TextBox*>(textB)->SetFont(font);
			}
			if (textA)
			{
				Vector4f scale;
				static_cast<TextBox*>(textA)->GetTextScale(scale);
				if (textB)
					static_cast<TextBox*>(textB)->SetTextScale((const float*)&scale);
				const float spacing = static_cast<TextBox*>(textA)->GetHorizontalSpacing();
				if (textB)
					static_cast<TextBox*>(textB)->SetHorizontalSpacing(spacing);
			}
		}

		node->_86B4B0(8);
		parameters[0x2C / sizeof(uint32_t)] = argWord(0x24);

		if ((int)argWord(0x1C) == 1)
		{
			InstallStatePair_48CDF0(thread, &Handler_6F5920, &Handler_6F5CC0,
			                        node, (Scriptbaked*)GlobalScriptsArray[40]);
		}
		else if ((int)argWord(0x1C) == 0)
		{
			InstallStatePair_48CDF0(thread, &Handler_6F5920, &Handler_6F73A0,
			                        node, (Scriptbaked*)GlobalScriptsArray[40]);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_reward_message", "Node", false, true);
		inst->AddMember(0xec5, nullptr, 0);
		inst->AddMember(0xec6, nullptr, 0);
		inst->AddMember(0xec7, nullptr, 0);
		inst->AddMember(0xec8, nullptr, 0);
		inst->AddMember(0xec9, nullptr, 0);
		inst->AddMember(0xeca, nullptr, 0);
		inst->AddMember(0x882, nullptr, 0);
		inst->AddMember(0xecb, nullptr, 0);
		inst->AddMember(0xecc, nullptr, 0);
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->SetField60(&Handler_6F5800);
		inst->AddMethod(0x11e, &Handler_6F58D0, &State_6F5C80);
		inst->AddMethod(0x13a, &Handler_6F5800, &State_6F5C20);
		inst->AddMethod(0x23a, &Handler_6F5920, &State_6F8320);
		inst->AddMethod(0x345, &Handler_6F73A0, &State_6F8260);
		inst->AddMethod(0x345, &Handler_6F5CC0, &State_6F72E0);
		inst->AddMethod(0x3bb, &Handler_6F73A0, &State_6F82E0);
		inst->AddMethod(0x3bb, &Handler_6F5CC0, &State_6F7360);
		inst->AddMethod(0x3bc, &Handler_6F73A0, &State_6F82A0);
		inst->AddMethod(0x3bc, &Handler_6F5CC0, &State_6F7320);
		inst->AddMethod(0x461, &Handler_6F5800, &State_6F5870);
		inst->AddLocal(&Handler_6F5800, nullptr);
		inst->AddLocal(&Handler_6F58D0, nullptr);
		inst->AddLocal(&Handler_6F5920, nullptr);
		inst->AddLocal(&Handler_6F5CC0, tNUMBER);
		inst->AddLocal(&Handler_6F5CC0, tTRUTH);
		inst->AddLocal(&Handler_6F5CC0, tNUMBER);
		inst->AddLocal(&Handler_6F5CC0, tNUMBER);
		inst->AddLocal(&Handler_6F5CC0, tNUMBER);
		inst->AddLocal(&Handler_6F5CC0, tNUMBER);
		inst->AddLocal(&Handler_6F5CC0, tNUMBER);
		inst->AddLocal(&Handler_6F5CC0, tNUMBER);
		inst->AddLocal(&Handler_6F5CC0, tNUMBER);
		inst->AddLocal(&Handler_6F5CC0, tNUMBER);
		inst->AddLocal(&Handler_6F5CC0, tNUMBER);
		inst->AddLocal(&Handler_6F5CC0, tNUMBER);
		inst->AddLocal(&Handler_6F5CC0, tNUMBER);
		inst->AddLocal(&Handler_6F5CC0, tTRUTH);
		inst->AddLocal(&Handler_6F5CC0, tNUMBER);
		inst->AddLocal(&Handler_6F73A0, tTRUTH);
		inst->AddLocal(&Handler_6F73A0, tNUMBER);
		inst->AddLocal(&Handler_6F73A0, tNUMBER);
		inst->AddLocal(&Handler_6F73A0, tTRUTH);
		inst->AddLocal(&Handler_6F73A0, tNUMBER);
		inst->CalculateSize();
		return inst;
	};
};

HUD_reward_message::Create();
