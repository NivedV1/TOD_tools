//  HUD_reward_power_up: reward power-up icon. Native ctor
//  @0x6F9F40 (parent Node, a3/a4 = 0/1); 4 members, 8 methods,
//  19 locals, 12 distinct registered bodies plus unregistered
//  callees Local_6F8C00 @0x6F8C00 and Local_6F8D60 @0x6F8D60.
//  field_60 = Handler_6F8C30 (park). Methods: 0x11E (sleep
//  handler 6F8CA0 / state 6F8E40), 0x13A (park / 6F8DE0 setup),
//  0x171/0x29E/0x3BA drive the animation local Handler_6F8E80
//  (16 locals incl. a tVECTOR, AdjustStackSize 18) with states
//  6F9C20 (set slot+8 = 1, enable via 0x62E140), 6F9C70 (clear
//  slot+8, disable via 0x62E110), 6F9B20 (stop icon, uninstall),
//  0x485/0x486/0x487 configure states 6F9CC0/6F9D90/6F9E60
//  (Cache icon nodes at params+0x580/+0x57C/+0x56C sized
//  {64,64} / {128,64}, counter decrement, reinstall 6F8E80).
//  Globals: GlobalScriptsArray[11] @0xA3B7D0 (reinstall slot
//  0xA3B7A4+4*11), GlobalScriptsArray[65] @0xA3B8A8 (list object
//  whose +0x24 word scales list indices), CacheScriptNode
//  @0xA3B58C (icon chain at params+0x3F0).
class HUD_reward_power_up : public Scriptbaked
{
public:
	//  Purpose: ParticleSystemInfo::CalculateEmitterLength
	//  @0x4250C0 asm-shim (thiscall on the embedded info at
	//  node+0x60; ParticleSystem.h cannot be included inside
	//  LoadScripts() -- TextSlot shim precedent).
	void CalculateEmitterLength_Impl()
		asm("_ZN18ParticleSystemInfo22CalculateEmitterLengthEv");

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

	//  Purpose: gated pop shared by Handler_6F8E80 (native idiom):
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

	//  Purpose: release tail of Handler_6F8E80 (native 0x6F9A9A
	//  block): drop 18 stack words, then PopFromCallstack.
	static void ReleaseTail(ScriptThread* thread)
	{
		for (int i = 0; i < 18; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: frame-wait tail of Handler_6F8E80 (native
	//  0x6F9ABC block): wait on Scene::TotalFrames + 1
	//  (@0xA3DCE4) when scene-time synced (thread flag bit 28),
	//  else on Scene::NewFrameNumber + 1 (@0xA3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: list65 array base through two [x+4] indirections
	//  (native [[src+4]+4] pattern, HUD_ammo_bar StrideValue
	//  precedent): src is a Cache params node (e.g. +0x3F0 icon
	//  holder or the +0x580/+0x57C/+0x56C configure nodes).
	static const uint32_t* List65Base(Node* src)
	{
		if (!src)
			return nullptr;
		const uint32_t* const p1 = (const uint32_t*)(uintptr_t)*(const uint32_t*)((const char*)src + 4);
		if (!p1)
			return nullptr;
		return (const uint32_t*)(uintptr_t)p1[0x4 / sizeof(uint32_t)];
	}

	//  Purpose: 144-stride list65 entry first word (native
	//  [base + 144 * Global[65]+0x24] pattern in Handler_6F8E80 /
	//  State_6F9B20): the icon ParticleSystem node for the
	//  current list index. Null-guarded.
	static Node* List65Element144(Node* src)
	{
		if (!GlobalScriptsArray[65])
			return nullptr;
		const uint32_t* const listObject = (const uint32_t*)GlobalScriptsArray[65];
		const uint32_t index = listObject[0x24 / sizeof(uint32_t)];
		const uint32_t* const base = List65Base(src);
		if (!base)
			return nullptr;
		return (Node*)(uintptr_t)*(const uint32_t*)((const char*)base + (size_t)index * 144);
	}

	//  Purpose: pointer-list list65 element (native
	//  [base + 4 * (Global[65]+0x24 * argsWord)] pattern in
	//  states 6F9CC0/6F9D90/6F9E60): element node selected by
	//  listObject[0x24] * argWord. Null-guarded.
	static Node* List65PtrElement(Node* src, const int argWord)
	{
		if (!GlobalScriptsArray[65])
			return nullptr;
		const uint32_t* const listObject = (const uint32_t*)GlobalScriptsArray[65];
		const uint32_t index = listObject[0x24 / sizeof(uint32_t)] * (uint32_t)argWord;
		const uint32_t* const base = List65Base(src);
		if (!base)
			return nullptr;
		return (Node*)(uintptr_t)base[index];
	}

	//  Purpose: unregistered callee @0x6F8C00 (objdump; called on
	//  the list65 icon node from Handler_6F8E80 with 1/0 and
	//  State_6F9B20 with 0): sets bit 0x200 (Has2DEmitter) of the
	//  word at node+0x94 (ParticleSystemInfo flags at embedded
	//  +0x60) from the argument byte, xor/and 0x200 idiom, then
	//  CalculateEmitterLength (@0x4250C0) on node+0x60.
	static void Local_6F8C00(Node* self, const int flag)
	{
		if (!self)
			return;
		uint32_t& word = *(uint32_t*)((char*)self + 0x94);
		word = (word & ~0x200u) | ((uint32_t)(flag & 1) << 9);
		((HUD_reward_power_up*)(void*)((char*)self + 0x60))->CalculateEmitterLength_Impl();
	}

	//  Purpose: park thread handler @0x6F8C30 (field_60; also
	//  thread handler for method 0x13A; objdump): states 1/2 pop
	//  via PopFromStackAndSetCurrent(2) (@0x48E8F0) when a saved
	//  ref exists (-1 -> PopFromCallstack @0x48E470, 1 -> plain
	//  return), any other state releases; state 0 parks: state
	//  1, Sleeping set / SleepRealTime cleared, GetSceneTime
	//  (@0x48CD00, unconditional), sleep deadline -1
	//  (HUD_mission Handler_6D8660 shape).
	static void Handler_6F8C30(ScriptThread* thread)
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

	//  Purpose: sleep thread handler @0x6F8CA0 (method 0x11E;
	//  objdump): state 0 sets state 1 and SetSleepTime(-1.0f,
	//  false) (@0x48F2E0, float bits 0xBF800000); states 1/2 pop
	//  via @0x48E8F0(2) gated as Handler_6F8C30; any other state
	//  releases via PopFromCallstack.
	static void Handler_6F8CA0(ScriptThread* thread)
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

	//  Purpose: park thread handler @0x6F8CF0 (installed state
	//  handler of the re-installed pairs; objdump): identical
	//  park shape to Handler_6F8C30 with its own addresses.
	static void Handler_6F8CF0(ScriptThread* thread)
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

	//  Purpose: unregistered setup callee @0x6F8D60 (called by
	//  State_6F8DE0 as (thread, outFlag); objdump): resolves
	//  "RewardIcon" via FindNode_Impl (@0x88EB60) under the
	//  current node (journal 0 -> params+0x04), disables it via
	//  Helper_62E140 (@0x62E140) under CommonScriptNode (gated
	//  on HasCallStackRef), and sets *outFlag = 1.
	static void Local_6F8D60(ScriptThread* thread, int* outFlag)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const parameters = node->m_Parameters;

		int findArgs[2] = { 0, (int)(uintptr_t)"RewardIcon" };
		node->FindNode_Impl(findArgs);
		node->_86B4B0(0);
		parameters[0x04 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread->HasCallStackRef())
			return;

		int slot = (int)parameters[0x04 / sizeof(uint32_t)];
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, &slot);
		if (thread->HasCallStackRef())
			return;

		if (outFlag)
			*outFlag = 1;
	}

	//  Purpose: icon animation local @0x6F8E80 (thread handler
	//  for methods 0x171/0x29E/0x3BA; 16 locals incl. tVECTOR
	//  slot15, AdjustStackSize 18; objdump): node = current
	//  stack element node, params+0x04 = icon sprite,
	//  params+0x0C = icon count limit. State 0: slot3 = 0.2,
	//  slot4 = 0, slot5 = 1.0, slot6 = 7.0, slot2 = 0, slot0 = 0;
	//  into the loop head. Loop head: when slot0 > params[3]
	//  set slot1 = 1.5 and run the exit check; else read sprite
	//  size three times into slot10/slot11/slot13,
	//  SetSpriteSize({slot13,0,0,0}) (@0x8F3AA0),
	//  SetPos({Cache+0x84*0.25, Cache+0x88}) (@0x88D6C0),
	//  Helper_62E110 (@0x62E110) on the sprite under
	//  CommonScriptNode, gate pop(1) into state 1. State 1
	//  (gate pop(1)): slot8 = 0, slot9 = 1.0, slot7 = 0,
	//  slot12 = 0, slot14 = 0, slot15 = sprite GetPos
	//  (@0x483620); into state 2. States 2/3 (gate pop(3)) and
	//  5/6 (gate pop(6)): slot14 = clamp01-ish advance
	//  slot13*dt*slot5 + slot14 clamped to [0, slot13] (also
	//  slot11); slot12 advances by dt*slot10*slot6 (sign by
	//  slot7, toggled when the advance reaches slot14), clamped
	//  to [0, slot14]; unless slot12 hit 0, flip slot8/slot9
	//  (SetV1U/SetV2U @0x8F3DA0/@0x8F3E20 = new slot8,
	//  SetV3U/SetV4U @0x8F3EA0/@0x8F3F20 = old slot8);
	//  SetSpriteSize({slot12, size.y, size.z}), SetPos at
	//  slot15.x - slot12*0.5. When size.y (new read) != slot14:
	//  resize {size.x, slot14, size.z}, reposition at
	//  slot15.x - slot14*0.5, state 5 + frame wait. Else:
	//  resize {slot10, size.y, size.z}, anchor at
	//  Cache+0x88 - slot10*0.5, slot8 = 0 / slot9 = 1.0 UVs,
	//  journal 0xDC on Cache, Local_6F8C00(icon, 1), journal,
	//  icon SetPos({Cache+0x84*0.25, Cache+0x88, 5}), journal,
	//  TriggerGlobalScript(0xF9, null) (@0x86A340) on the icon,
	//  gate pop(4), journal, Local_6F8C00(icon, 0), slot0++,
	//  loop head. States 7/8 (gate pop(8)): slot1 -= dt;
	//  exit check: slot1 > 0 -> state 7 + frame wait; else
	//  SetV3U/SetV4U(sprite, 0), Helper_62E140 (@0x62E140) on
	//  the sprite under CommonScriptNode, gate pop(9),
	//  install (Handler_6F8E80, Handler_6F8CF0) phase -1
	//  against GlobalScriptsArray[11] (@0x48CDF0), gate
	//  pop(10), release (drop 18). Slot2 set parks state 2.
	//  The slot12/slot7 tie-break (ucomiss + lahf parity) is
	//  approximated as: toggle slot7 when the clamped advance
	//  equals slot14, and skip the UV flip when slot12 == 0.
	static void Handler_6F8E80(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->CurrentCallStackNode();
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		Node* const sprite = ParamNode(node, 0x04);
		int* const locals = &thread->CurrentLocalSlot(0);
		auto slotF = [&](const int index) -> float& {
			return *(float*)&locals[index];
		};
		const int state = thread->CurrentStackState();

		if (state < 0 || state > 10)
		{
			ReleaseTail(thread);
			return;
		}

		switch (state)
		{
		case 1:
			if (!GatePop(thread, 1, 18))
				return;
			goto State12Body;
		case 2:
		case 3:
			if (!GatePop(thread, 3, 18))
				return;
			goto State2Body;
		case 4:
			if (!GatePop(thread, 4, 18))
				return;
			goto State4Body;
		case 5:
		case 6:
			if (!GatePop(thread, 6, 18))
				return;
			goto State2Body;
		case 7:
		case 8:
			if (!GatePop(thread, 8, 18))
				return;
			slotF(1) -= Scene::RealTimePassed;
			goto ExitCheck;
		case 9:
			if (!GatePop(thread, 9, 18))
				return;
			goto State9Body;
		case 10:
			if (!GatePop(thread, 10, 18))
				return;
			ReleaseTail(thread);
			return;
		default:
			break;
		}

		//  State 0 init.
		thread->AdjustStackSize(18);
		slotF(3) = 0.2f;
		slotF(4) = 0.0f;
		slotF(5) = 1.0f;
		slotF(6) = 7.0f;
		locals[2] = 0;
		locals[0] = 0;
		goto LoopHead;

	State12Body:
		slotF(8) = 0.0f;
		slotF(9) = 1.0f;
		locals[7] = 0;
		slotF(12) = 0.0f;
		slotF(14) = 0.0f;
		if (sprite)
		{
			Vector4f pos;
			sprite->GetPos(pos);
			locals[15] = (int)*(const uint32_t*)&pos.x;
			locals[16] = (int)*(const uint32_t*)&pos.y;
			locals[17] = (int)*(const uint32_t*)&pos.z;
		}
		goto State2Body;

	State2Body:
		if (locals[2] != 0)
		{
			thread->SetCurrentStackState(2);
			FrameWaitTail(thread);
			return;
		}
		{
			float v = slotF(13) * Scene::RealTimePassed * slotF(5) + slotF(14);
			if (v < 0.0f)
				v = 0.0f;
			if (v > slotF(13))
				v = slotF(13);
			slotF(14) = v;
			slotF(11) = v;
		}
		{
			const float delta = Scene::RealTimePassed * slotF(10) * slotF(6);
			float nv = (locals[7] != 0) ? slotF(12) - delta : slotF(12) + delta;
			if (nv < 0.0f)
				nv = 0.0f;
			if (nv > slotF(14))
				nv = slotF(14);
			const bool tied = (nv == slotF(14));
			if (tied)
				locals[7] = (locals[7] == 0) ? 1 : 0;
			slotF(12) = nv;
			if (!tied || nv != 0.0f)
			{
				if (sprite)
				{
					const float old8 = slotF(8);
					const float new8 = 1.0f - old8;
					slotF(8) = new8;
					slotF(9) = old8;
					static_cast<Sprite*>(sprite)->SetV1U(new8);
					static_cast<Sprite*>(sprite)->SetV2U(new8);
					static_cast<Sprite*>(sprite)->SetV3U(old8);
					static_cast<Sprite*>(sprite)->SetV4U(old8);
				}
				else
				{
					const float old8 = slotF(8);
					slotF(8) = 1.0f - old8;
					slotF(9) = old8;
				}
			}
		}
		if (sprite)
		{
			Vector4f size;
			static_cast<Sprite*>(sprite)->GetSpriteSize(size);
			static_cast<Sprite*>(sprite)->SetSpriteSize(
				Vector4f(slotF(12), size.y, size.z, 0.0f));
			Vector4f pos;
			sprite->GetPos(pos);
			sprite->SetPos(Vector4f(slotF(15) - slotF(12) * 0.5f, pos.y, pos.z, 0.0f));
			static_cast<Sprite*>(sprite)->GetSpriteSize(size);
			if (size.y != slotF(14))
				goto ChangedBranch;
		}
		if (sprite)
		{
			Vector4f size;
			static_cast<Sprite*>(sprite)->GetSpriteSize(size);
			static_cast<Sprite*>(sprite)->SetSpriteSize(
				Vector4f(slotF(10), size.y, size.z, 0.0f));
			Vector4f pos;
			sprite->GetPos(pos);
			sprite->SetPos(Vector4f(CacheFloat(0x88) - slotF(10) * 0.5f, pos.y, pos.z, 0.0f));
			slotF(8) = 0.0f;
			slotF(9) = 1.0f;
			static_cast<Sprite*>(sprite)->SetV1U(0.0f);
			static_cast<Sprite*>(sprite)->SetV2U(slotF(8));
			static_cast<Sprite*>(sprite)->SetV3U(slotF(9));
			static_cast<Sprite*>(sprite)->SetV4U(slotF(9));

			Node* const iconHolder = ParamNode(CacheScriptNode, 0x3F0);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xdc);
			Local_6F8C00(List65Element144(iconHolder), 1);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xdc);
			if (Node* const icon = List65Element144(iconHolder))
			{
				icon->SetPos(Vector4f(CacheFloat(0x84) * 0.25f, CacheFloat(0x88), 5.0f, 0.0f));
			}
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xdc);
			if (Node* const icon = List65Element144(iconHolder))
				icon->TriggerGlobalScript(0xf9, nullptr);
			if (!GatePop(thread, 4, 18))
				return;
		}

	State4Body:
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xdc);
		Local_6F8C00(List65Element144(ParamNode(CacheScriptNode, 0x3F0)), 0);
		locals[0] += 1;
		goto LoopHead;

	ChangedBranch:
		if (sprite)
		{
			Vector4f size;
			static_cast<Sprite*>(sprite)->GetSpriteSize(size);
			static_cast<Sprite*>(sprite)->SetSpriteSize(
				Vector4f(size.x, slotF(14), size.z, 0.0f));
			Vector4f pos;
			sprite->GetPos(pos);
			sprite->SetPos(Vector4f(slotF(15) - slotF(14) * 0.5f, pos.y, pos.z, 0.0f));
		}
		thread->SetCurrentStackState(5);
		FrameWaitTail(thread);
		return;

	LoopHead:
		if (locals[0] > (int)parameters[0x0C / sizeof(uint32_t)])
		{
			slotF(1) = 1.5f;
			goto ExitCheck;
		}
		if (sprite)
		{
			Vector4f size;
			static_cast<Sprite*>(sprite)->GetSpriteSize(size);
			slotF(10) = size.x;
			static_cast<Sprite*>(sprite)->GetSpriteSize(size);
			slotF(11) = size.x;
			static_cast<Sprite*>(sprite)->GetSpriteSize(size);
			slotF(13) = size.x;
			static_cast<Sprite*>(sprite)->SetSpriteSize(Vector4f(slotF(13), 0.0f, 0.0f, 0.0f));
			sprite->SetPos(Vector4f(CacheFloat(0x84) * 0.25f, CacheFloat(0x88), 0.0f, 0.0f));
			int slot = (int)parameters[0x04 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
		}
		if (!GatePop(thread, 1, 18))
			return;
		goto State12Body;

	ExitCheck:
		if (slotF(1) > 0.0f)
		{
			thread->SetCurrentStackState(7);
			FrameWaitTail(thread);
			return;
		}
		if (sprite)
		{
			static_cast<Sprite*>(sprite)->SetV3U(0.0f);
			static_cast<Sprite*>(sprite)->SetV4U(0.0f);
			int slot = (int)parameters[0x04 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
		if (!GatePop(thread, 9, 18))
			return;

	State9Body:
		InstallStatePair_48CDF0(thread, &Handler_6F8E80, &Handler_6F8CF0,
		                        node, (Scriptbaked*)GlobalScriptsArray[11]);
		if (!GatePop(thread, 10, 18))
			return;
		ReleaseTail(thread);
	}

	//  Purpose: paired state for method 0x13A @0x6F8DE0 (objdump):
	//  runs Local_6F8D60 setup with a success out slot; on
	//  failure journals _86B4B0(3) and zeroes params+0x10;
	//  installs (Handler_6F8C30, Handler_6F8CA0) phase 0 against
	//  GlobalScriptsArray[11] (@0x48CE10) with the current node,
	//  then DecreaseStateMessageCount.
	static void State_6F8DE0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int success = 0;
		Local_6F8D60(thread, &success);
		if (success == 0 && node && node->m_Parameters)
		{
			node->_86B4B0(3);
			node->m_Parameters[0x10 / sizeof(uint32_t)] = 0;
		}
		InstallStatePair_48CE10(thread, &Handler_6F8C30, &Handler_6F8CA0,
		                        node, (Scriptbaked*)GlobalScriptsArray[11]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E @0x6F8E40 (objdump):
	//  when params+0x10 is non-zero installs (Handler_6F8CA0,
	//  Handler_6F8CF0) phase -1 against GlobalScriptsArray[11]
	//  (@0x48CDF0) with the current node; tail is
	//  DecreaseStateMessageCount.
	static void State_6F8E40(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters
			&& node->m_Parameters[0x10 / sizeof(uint32_t)] != 0)
		{
			InstallStatePair_48CDF0(thread, &Handler_6F8CA0, &Handler_6F8CF0,
			                        node, (Scriptbaked*)GlobalScriptsArray[11]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x29E @0x6F9B20 (objdump):
	//  journals 0xDC on CacheScriptNode, Local_6F8C00(icon, 0)
	//  on the list65 icon at Cache params+0x3F0, journals again,
	//  TriggerScript(0x48, 0xFA, zeroWord) (@0x86A2B0) on the
	//  icon; when no saved callstack ref remains: SetV3U/
	//  SetV4U(params+0x04 sprite, 0) (@0x8F3EA0/@0x8F3F20),
	//  Helper_62E140 (@0x62E140) on it under CommonScriptNode,
	//  and when still no ref installs (Handler_6F8CF0,
	//  Handler_6F8E80) phase -1 against GlobalScriptsArray[11]
	//  (@0x48CDF0); tail is DecreaseStateMessageCount.
	static void State_6F9B20(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xdc);
		Node* const icon = List65Element144(ParamNode(CacheScriptNode, 0x3F0));
		Local_6F8C00(icon, 0);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xdc);
		uint32_t zeroWord = 0;
		if (icon)
			icon->TriggerScript(0x48, 0xfa, (const uint8_t*)&zeroWord);

		if (!thread->HasCallStackRef())
		{
			if (Node* sprite = ParamNode(node, 0x04))
			{
				static_cast<Sprite*>(sprite)->SetV3U(0.0f);
				static_cast<Sprite*>(sprite)->SetV4U(0.0f);
			}
			if (node && node->m_Parameters)
			{
				int slot = (int)node->m_Parameters[0x04 / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
			}
			if (!thread->HasCallStackRef())
			{
				InstallStatePair_48CDF0(thread, &Handler_6F8CF0, &Handler_6F8E80,
				                        node, (Scriptbaked*)GlobalScriptsArray[11]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x171 @0x6F9C20 (objdump):
	//  sets the thread local slot at byte +0x08 (slot 2 of the
	//  6F8E80 locals) to 1, runs Helper_62E140 (@0x62E140) on
	//  params+0x04 under CommonScriptNode; tail is
	//  DecreaseStateMessageCount (@0x48CD50).
	static void State_6F9C20(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		*(uint32_t*)&thread->CurrentLocalSlot(0x08 / sizeof(int)) = 1;
		if (node && node->m_Parameters)
		{
			int slot = (int)node->m_Parameters[0x04 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3BA @0x6F9C70 (objdump):
	//  clears the thread local slot at byte +0x08 (slot 2) to 0,
	//  runs Helper_62E110 (@0x62E110) on params+0x04 under
	//  CommonScriptNode; tail is DecreaseStateMessageCount.
	static void State_6F9C70(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		*(uint32_t*)&thread->CurrentLocalSlot(0x08 / sizeof(int)) = 0;
		if (node && node->m_Parameters)
		{
			int slot = (int)node->m_Parameters[0x04 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: configure state helper @0x6F9CC0/@0x6F9D90/
	//  @0x6F9E60 shared tail (objdump): journals the given id on
	//  CacheScriptNode, TriggerGlobalScript(0xD0, element)
	//  (@0x86A340) on params+0x04 where element is the list65
	//  pointer element of the Cache params node at cacheOffset
	//  selected by Global[65]+0x24 * args[0]; when no saved
	//  callstack ref remains: SetSpriteSize(params+0x04,
	//  {sizeX, 64}) (@0x8F3AA0), journal 2 on the current node,
	//  params+0x0C = args+4 - 1, install (Handler_6F8CF0,
	//  Handler_6F8E80) phase -1 against GlobalScriptsArray[11]
	//  (@0x48CDF0); tail is DecreaseStateMessageCount.
	static void ConfigureIcon(ScriptThread* thread, void* args, const int cacheOffset,
	                          const int journalId, const float sizeX)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		uint32_t* const argWords = (uint32_t*)args;

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(journalId);
		Node* const element = List65PtrElement(ParamNode(CacheScriptNode, cacheOffset),
		                                       (int)argWords[0]);
		uint32_t elementWord = (uint32_t)(uintptr_t)element;
		if (Node* sprite = ParamNode(node, 0x04))
			sprite->TriggerGlobalScript(0xd0, &elementWord);

		if (!thread->HasCallStackRef())
		{
			if (Node* sprite = ParamNode(node, 0x04))
				static_cast<Sprite*>(sprite)->SetSpriteSize(Vector4f(sizeX, 64.0f, 0.0f, 0.0f));
			node->_86B4B0(2);
			parameters[0x0C / sizeof(uint32_t)] = argWords[0x04 / sizeof(uint32_t)] - 1;
			InstallStatePair_48CDF0(thread, &Handler_6F8CF0, &Handler_6F8E80,
			                        node, (Scriptbaked*)GlobalScriptsArray[11]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x485 @0x6F9CC0 (objdump):
	//  ConfigureIcon with Cache params+0x580 node, journal
	//  0x140, sprite size {64,64}.
	static void State_6F9CC0(ScriptThread* thread, void* args)
	{
		ConfigureIcon(thread, args, 0x580, 0x140, 64.0f);
	}

	//  Purpose: paired state for method 0x486 @0x6F9D90 (objdump):
	//  ConfigureIcon with Cache params+0x57C node, journal
	//  0x13F, sprite size {64,64}.
	static void State_6F9D90(ScriptThread* thread, void* args)
	{
		ConfigureIcon(thread, args, 0x57C, 0x13F, 64.0f);
	}

	//  Purpose: paired state for method 0x487 @0x6F9E60 (objdump):
	//  ConfigureIcon with Cache params+0x56C node, journal
	//  0x13B, sprite size {128,64}.
	static void State_6F9E60(ScriptThread* thread, void* args)
	{
		ConfigureIcon(thread, args, 0x56C, 0x13B, 128.0f);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_reward_power_up", "Node", false, true);
		inst->AddMember(0xec3, nullptr, 0);
		inst->AddMember(0x882, nullptr, 0);
		inst->AddMember(0xec4, nullptr, 0);
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->SetField60(&Handler_6F8C30);
		inst->AddMethod(0x11e, &Handler_6F8CA0, &State_6F8E40);
		inst->AddMethod(0x13a, &Handler_6F8C30, &State_6F8DE0);
		inst->AddMethod(0x171, &Handler_6F8E80, &State_6F9C20);
		inst->AddMethod(0x29e, &Handler_6F8E80, &State_6F9B20);
		inst->AddMethod(0x3ba, &Handler_6F8E80, &State_6F9C70);
		inst->AddMethod(0x485, &Handler_6F8CF0, &State_6F9CC0);
		inst->AddMethod(0x486, &Handler_6F8CF0, &State_6F9D90);
		inst->AddMethod(0x487, &Handler_6F8CF0, &State_6F9E60);
		inst->AddLocal(&Handler_6F8C30, nullptr);
		inst->AddLocal(&Handler_6F8CA0, nullptr);
		inst->AddLocal(&Handler_6F8CF0, nullptr);
		inst->AddLocal(&Handler_6F8E80, tINTEGER);
		inst->AddLocal(&Handler_6F8E80, tNUMBER);
		inst->AddLocal(&Handler_6F8E80, tTRUTH);
		inst->AddLocal(&Handler_6F8E80, tNUMBER);
		inst->AddLocal(&Handler_6F8E80, tNUMBER);
		inst->AddLocal(&Handler_6F8E80, tNUMBER);
		inst->AddLocal(&Handler_6F8E80, tNUMBER);
		inst->AddLocal(&Handler_6F8E80, tTRUTH);
		inst->AddLocal(&Handler_6F8E80, tNUMBER);
		inst->AddLocal(&Handler_6F8E80, tNUMBER);
		inst->AddLocal(&Handler_6F8E80, tNUMBER);
		inst->AddLocal(&Handler_6F8E80, tNUMBER);
		inst->AddLocal(&Handler_6F8E80, tNUMBER);
		inst->AddLocal(&Handler_6F8E80, tNUMBER);
		inst->AddLocal(&Handler_6F8E80, tNUMBER);
		inst->AddLocal(&Handler_6F8E80, tVECTOR);
		inst->CalculateSize();
		return inst;
	};
};

HUD_reward_power_up::Create();
