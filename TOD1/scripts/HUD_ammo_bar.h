//  HUD_ammo_bar — ported from TOD-GOG.exe (script class ctor @0x695DF0).
//
//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x695DF0 — 38 AddMember entries, SetField60(&Handler_68C480),
//    17 AddMethod entries and 12 AddLocal entries.
//    Handler_68C480 @0x68C480 — field_60 default handler shared by
//    methods 0x13A/0x13B/0x13D/0x2BE/0x344/0x461/0x4B7: staged park /
//    gated pop(2) / release idiom.
//    Handler_68C4F0 @0x68C4F0 — handler for method 0x11E (idle tick):
//    state 0 marks the stage consumed and sleeps one real-time frame;
//    states 1/2 gate pop(2); other states release.
//    Handler_68D100 @0x68D100 — handler for methods 0x11F/0x22D/0x48D/
//    0x4D4/0x4D5/0x4D6/0x4D7: state 0 grows the stack (AdjustStackSize(1))
//    then parks; states 1/2 gate pop(2) and decrement the flag-word
//    stack counter on release; other states release.
//    States (one per method id):
//      State_6919B0 (0x11E), State_695490 (0x11F), State_6954E0
//      (0x22D/0x2BE), State_68CC60 (0x13B), State_695590 (0x13D),
//      State_6919E0 (0x392), State_68D1C0 (0x48D), State_695CC0
//      (0x4D4), State_695D40 (0x4D5), State_695DC0 (0x4D6),
//      State_68D1E0 (0x4D7).
//    Handler_68D220 @0x68D220, Handler_68EE90 @0x68EE90 and
//    Handler_6955B0 @0x6955B0 are ported below (REA pseudocode
//    cross-checked with objdump).
//    NOTE-stubbed (too large / depends on unported helpers):
//      the local helpers Local_692B90 / Local_691A10 / Local_695640.
//      State_68D450 @0x68D450 and Local_690020 @0x690020 are ported below.
//    Native @0x695500 (byte-identical to State_695590) is referenced
//    by no method or local in the ctor table and is not registered.
//
//  Globals referenced by the native code:
//    ScriptThread::CurrentScriptNode   @0xA3B75C
//    GlobalScriptsArray[44]            @0xA3B854 — the HUD_ammo_bar
//    Scriptbaked* slot inside GlobalScriptsArray (base 0xA3B7A4).
class HUD_ammo_bar : public Scriptbaked
{
public:
	//  Purpose: staged tail (per-file copy of the HUD_countdown /
	//  HUD_combo_meter helper). Park the thread without touching the
	//  callstack — read the scene time, SetCurrentStackState(1), flip
	//  the thread flag word to sleeping (clear bit 25, set bit 24)
	//  and set the sleep deadline to -1. The native inlines exactly
	//  this in the park branches of Handler_68C480 / Handler_68D100.
	static void ParkThreadStage(ScriptThread* thread)
	{
		thread->GetSceneTime();
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: gated PopFromStackAndSetCurrent (per-file copy of the
	//  HUD_combo_meter helper). Without a saved callstack ref the gate
	//  passes; otherwise pop(stackIndex): -1 decrements the flag-word
	//  stack counter and releases the callstack, 1 resumes the caller,
	//  anything else keeps the thread parked on the gate.
	static bool GatePop(ScriptThread* thread, const int stackIndex)
	{
		if (!thread->HasCallStackRef())
			return true;

		const int result = thread->PopFromStackAndSetCurrent(stackIndex);

		if (result == -1)
		{
			thread->PopFromCallstack();
			return false;
		}

		if (result == 1)
			return false;

		return true;
	}

	//  Purpose: native @0x62E140 flag helper (HUD_countdown copy):
	//  bail when target equals the current node's params+0x84,
	//  params+0x88 is set, or target is null; else SetFlags with
	//  (flags & 0xFFE) | 1.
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

	//  Purpose: native @0x62E110 flag helper (HUD_countdown copy):
	//  bail when Common params[0x88] is set or target is null; else
	//  SetFlags(flags & 0xFFE) on the target.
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

	//  Purpose: read a parameter word/float by byte offset.
	static uint32_t& ParamWord(Node* node, const int byteOffset)
	{
		return node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	static float& ParamFloat(Node* node, const int byteOffset)
	{
		return *(float*)&node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	static Node* ParamNode(Node* node, const int byteOffset)
	{
		return node && node->m_Parameters
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: property setter/getter shims over the engine's
	//  @0x86A6C0 / @0x86A6A0 thiscalls (Node methods).
	static void SetPropFloat(Node* node, const uint16_t propertyId, const float value)
	{
		if (node)
			node->CallPropertySetter(propertyId, &value);
	}

	static void GetPropWord(Node* node, const int propertyId, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}

	static void GetPropFloat(Node* node, const int propertyId, float& out)
	{
		out = 0.0f;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}

	//  Purpose: @0x869E80 property poll (HUD_countdown idiom): read
	//  property `propertyIndex` of the node's script entity into out.
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: one-frame wait tail (@0x48F...): wait on
	//  Scene::TotalFrames + 1 when the thread is scene-time synced,
	//  otherwise on Scene::NewFrameNumber + 1.
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Native 0x68C480 (objdump). Purpose: field_60 default handler,
	//  shared by methods 0x13A/0x13B/0x13D/0x2BE/0x344/0x461/0x4B7.
	//  State 0 parks the stage (ParkThreadStage); states 1/2 gate
	//  pop(2) — 1 resumes the caller, -1 or an empty gate falls
	//  through to the park, otherwise the gate parks the tail; any
	//  other state releases the callstack.
	static void Handler_68C480(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			ParkThreadStage(thread);
			return;
		}

		if (state == 1 || state == 2)
		{
			if (!thread->HasCallStackRef())
			{
				ParkThreadStage(thread);
				return;
			}

			const int result = thread->PopFromStackAndSetCurrent(2);

			if (result == -1)
			{
				thread->PopFromCallstack();
				return;
			}

			if (result == 1)
				return;
		}
		else
		{
			//  State > 2 (native 0x68C4E1): release.
			thread->PopFromCallstack();
			return;
		}

		ParkThreadStage(thread);
	}

	//  Native 0x68C4F0 (objdump). Purpose: handler for method 0x11E —
	//  the ammo bar's idle tick. State 0 marks the stage consumed
	//  (SetCurrentStackState(1)) then puts the thread to sleep for one
	//  real-time frame (SetSleepTime(-1.0f), the 0xBF800000 push).
	//  States 1/2 gate pop(2): -1 releases, 1 resumes the caller,
	//  otherwise the gate falls through to the release; other states
	//  release.
	static void Handler_68C4F0(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;
		}

		if (state == 1 || state == 2)
		{
			if (!GatePop(thread, 2))
				return;
		}

		//  Native 0x68C520: release.
		thread->PopFromCallstack();
	}

	//  Native 0x68D100 (objdump). Purpose: shared staged handler for
	//  methods 0x11F/0x22D/0x48D/0x4D4/0x4D5/0x4D6/0x4D7. State 0
	//  grows the stack by one (AdjustStackSize(1)) then parks the
	//  stage; states 1/2 gate pop(2) — -1 decrements the flag-word
	//  stack counter (WORD [thread+0x34]) and releases, 1 resumes the
	//  caller, otherwise the gate parks the tail; other states
	//  decrement the stack counter and release.
	static void Handler_68D100(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			thread->AdjustStackSize(1);
			ParkThreadStage(thread);
			return;
		}

		if (state == 1 || state == 2)
		{
			if (!thread->HasCallStackRef())
			{
				ParkThreadStage(thread);
				return;
			}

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
		else
		{
			//  State > 2 (native 0x68D132): drop one stack level
			//  (the flag-word low half is the stack size) and release.
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		ParkThreadStage(thread);
	}

	//  Purpose: native @0x692B90 local (NOTE: not fully decoded —
	//  class-specific walker invoked by State_695490; writes one
	//  uint32_t through its out-parameter and consumes the thread's
	//  callstack-ref gate).
	static void Local_692B90(ScriptThread* thread, uint32_t* outValue)
	{
		(void)thread;
		(void)outValue;
	}

	//  Purpose: native @0x691A10 local (NOTE: not fully decoded —
	//  class-specific refresh walker invoked with a null second
	//  argument by State_6954E0 / State_695590 / State_695520).
	static void Local_691A10(ScriptThread* thread, void*)
	{
		(void)thread;
	}

	//  Native 0x68C670 (objdump + REA). Purpose: refresh walker invoked
	//  with a null second argument by State_68D1C0 / State_695520.
	//  Clears the flag bit 0 of the six cached nodes at params
	//  0x3C/0x40/0x44/0x48/0x50/0x54 through Helper_62E140 (with
	//  CurrentScriptNode swapped to CommonScriptNode, not restored),
	//  bailing after any step that leaves a saved callstack ref;
	//  then sets property 0x28 to 0.0f on params 0x3C/0x40/0x44/
	//  0x50/0x54 (0x48 is skipped by the native).
	static void Local_68C670(ScriptThread* thread, void*)
	{
		Node* const holder = ScriptThread::CurrentScriptNode;
		if (!holder || !holder->m_Parameters)
			return;

		static const int flagOffsets[6] = { 0x3C, 0x40, 0x44, 0x48, 0x50, 0x54 };
		for (int i = 0; i < 6; ++i)
		{
			int target = (int)(uintptr_t)ParamNode(holder, flagOffsets[i]);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (thread->HasCallStackRef())
				return;
		}

		static const int setterOffsets[5] = { 0x3C, 0x40, 0x44, 0x50, 0x54 };
		for (int i = 0; i < 5; ++i)
			SetPropFloat(ParamNode(holder, setterOffsets[i]), 0x28, 0.0f);
	}

	//  Native 0x690020 (objdump + REA). Purpose: ammo-bar widget
	//  relayout. Sizes/positions the ammo, weapon and text widgets
	//  (params 0x1C..0x54) relative to each other and to the cached HUD
	//  screen params, then walks the bullet-row entity lists at params
	//  0x34/0x38 (GlobalScriptsArray[65] element stride) placing each row
	//  entry, and finally re-anchors the weapon-description widgets.
	//  Every call receiver resolved from the assembly.
	static void Local_690020(ScriptThread* thread, void*)
	{
		(void)thread;
		Node* const cur = ScriptThread::CurrentScriptNode;
		if (!cur || !cur->m_Parameters)
			return;
		uint32_t* const P = cur->m_Parameters;
		uint32_t* const C = CacheScriptNode ? CacheScriptNode->m_Parameters : nullptr;
		const uint32_t stride65 = GlobalScriptsArray[65]
			? *(const uint32_t*)((char*)GlobalScriptsArray[65] + 0x24) : 0;

		auto N = [P](const int off) { return (Node*)(uintptr_t)P[off / 4]; };
		auto PF = [P](const int off) -> float& { return *(float*)&P[off / 4]; };
		auto CF = [C](const int off) { return C ? *(float*)&C[off / 4] : 0.0f; };
		auto ListSize = [](const uint32_t list) { return list ? *(const int*)(uintptr_t)(list + 8) : 0; };
		auto ListElem = [](const uint32_t list, const uint32_t stride, const int idx) -> uint32_t
		{
			if (!list || !stride) return 0;
			const uint32_t p = *(const uint32_t*)(uintptr_t)(list + 4);
			if (!p) return 0;
			const uint32_t d = *(const uint32_t*)(uintptr_t)(p + 4);
			return d ? *(const uint32_t*)(uintptr_t)(d + stride * idx * 4) : 0;
		};
		auto LN = [&](const int listOff, const int idx) { return (Node*)(uintptr_t)ListElem(P[listOff / 4], stride65, idx); };
		auto getPos = [](Node* n, Vector4f& v) { v = Vector4f(); if (n) n->GetPos(v); };
		auto setPos = [](Node* n, const Vector4f& v) { if (n) n->SetPos(v); };
		auto getSize = [](Node* n, Vector4f& v) { v = Vector4f(); if (n) ((Sprite*)n)->GetSpriteSize(v); };
		auto getPosG = [](Node* n, float& x, float& y, float& z, float& w) { Vector4f v; if (n) n->GetPos(v); x = v.x; y = v.y; z = v.z; w = v.a; };
		auto getSizeG = [](Node* n, float& x, float& y, float& z, float& w) { Vector4f v; if (n) ((Sprite*)n)->GetSpriteSize(v); x = v.x; y = v.y; z = v.z; w = v.a; };

		float local_1cc = 0, local_1c8 = 0, local_1c4 = 0, local_1c0 = 0;
		float local_1bc = 0, local_1b8 = 0, local_1b4 = 0, local_1b0 = 0;
		float local_1ac = 0, local_1a8 = 0, local_1a4 = 0, local_1a0 = 0;
		float local_19c = 0, local_198 = 0, local_194 = 0, local_190 = 0;
		float local_18c = 0, local_188 = 0, local_184 = 0, local_180 = 0;
		float local_17c = 0, local_178 = 0, local_174 = 0, local_170 = 0;
		float local_16c = 0, local_168 = 0, local_164 = 0, local_160 = 0;
		float local_15c = 0, local_158 = 0, local_154 = 0, local_150 = 0;
		float local_14c = 0, local_148 = 0, local_144 = 0, local_140 = 0;
		float local_13c = 0, local_138 = 0, local_134 = 0, local_130 = 0;
		float local_12c = 0, local_128 = 0, local_124 = 0, local_120 = 0;
		float local_11c = 0, local_118 = 0, local_114 = 0, local_110 = 0;
		float local_10c = 0, local_108 = 0, local_104 = 0, local_100 = 0;
		float local_fc = 0, local_f8 = 0, local_f4 = 0, local_f0 = 0;
		float local_ec = 0, local_e8 = 0, local_e4 = 0, local_e0 = 0;
		float local_dc = 0, local_d8 = 0, local_d4 = 0, local_d0 = 0;
		float local_cc = 0, local_c8 = 0, local_c4 = 0, local_c0 = 0;
		float local_bc = 0, local_b8 = 0, local_b4 = 0, local_b0 = 0;
		float local_ac = 0, local_a8 = 0, local_a4 = 0, local_a0 = 0;
		float local_9c = 0, local_98 = 0, local_94 = 0, local_90 = 0;
		float local_8c = 0, local_88 = 0, local_84 = 0, local_80 = 0;
		float local_7c = 0, local_78 = 0, local_74 = 0;
		Vector4f local_70, local_60, local_50, local_40, local_30, local_20, local_10;

		local_13c = CF(0x80);
		local_138 = CF(0x94);
		getSizeG(N(0x1C), local_190, local_18c, local_188, local_184);
		local_180 = local_190;
		local_17c = local_18c;
		local_178 = local_188;
		local_1cc = (local_13c - local_138) - local_180;
		local_174 = 0;
		local_1c8 = CF(0x98);
		local_1c4 = 0.0f;
		local_1c0 = 0;
		setPos(N(0x1C), Vector4f(local_1cc, local_1c8, local_1c4, local_1c0));

		getPosG(N(0x1C), local_190, local_18c, local_188, local_184);
		local_19c = local_190;
		local_198 = local_18c;
		local_194 = local_188;
		getSizeG(N(0x20), local_190, local_18c, local_188, local_184);
		local_160 = local_190;
		local_15c = local_18c;
		local_158 = local_188;
		getSizeG(N(0x1C), local_190, local_18c, local_188, local_184);
		local_148 = local_190;
		local_144 = local_18c;
		local_140 = local_188;
		getPosG(N(0x1C), local_190, local_18c, local_188, local_184);
		local_154 = local_190;
		local_150 = local_18c;
		local_14c = local_188;
		getSizeG(N(0x20), local_190, local_18c, local_188, local_184);
		local_180 = local_190;
		local_17c = local_18c;
		local_178 = local_188;
		getSizeG(N(0x1C), local_190, local_18c, local_188, local_184);
		local_124 = local_190;
		local_120 = local_18c;
		local_11c = local_188;
		local_114 = local_154;
		local_110 = local_150;
		local_10c = local_14c;
		local_108 = 0;
		local_134 = local_180;
		local_130 = local_17c;
		local_12c = local_178;
		local_128 = 0;
		local_118 = 0;
		local_170 = local_19c;
		local_16c = local_198;
		local_168 = local_194;
		local_164 = 0;
		local_1bc = local_148;
		local_1b8 = local_144;
		local_1b4 = local_140;
		local_1ac = local_148;
		local_1cc = local_19c - (local_160 * 0.5f - local_148 * 0.5f);
		local_1a8 = local_144;
		local_1b0 = 0;
		local_1a4 = local_140;
		local_1c8 = local_150 - (local_17c * 0.5f - local_120 * 0.5f);
		local_1a0 = 0;
		local_1c4 = 0.0f;
		local_1c0 = 0;
		setPos(N(0x20), Vector4f(local_1cc, local_1c8, local_1c4, local_1c0));

		local_13c = CF(0x80);
		local_138 = CF(0x94);
		getSizeG(N(0x3C), local_190, local_18c, local_188, local_184);
		local_19c = local_190;
		local_198 = local_18c;
		local_194 = local_188;
		local_f4 = CF(0x98);
		getSizeG(N(0x1C), local_190, local_18c, local_188, local_184);
		local_1ac = local_190;
		local_1a8 = local_18c;
		local_1a4 = local_188;
		local_1bc = local_19c;
		local_1b8 = local_198;
		local_1b4 = local_194;
		local_1cc = (local_13c - local_138) - local_19c;
		local_1c8 = local_1a8 + local_f4 + 45.0f;
		local_1b0 = 0;
		local_1a0 = 0;
		local_1c4 = 0.0f;
		local_1c0 = 0;
		setPos(N(0x3C), Vector4f(local_1cc, local_1c8, local_1c4, local_1c0));

		getPosG(N(0x3C), local_190, local_18c, local_188, local_184);
		local_1bc = local_190;
		local_1b8 = local_18c;
		local_1b4 = local_188;
		cur->_86B4B0(0x13);
		PF(0x58) = local_1bc;
		PF(0x5C) = local_1b8;
		PF(0x60) = local_1b4;

		local_13c = CF(0x80);
		local_138 = CF(0x94);
		getSizeG(N(0x40), local_190, local_18c, local_188, local_184);
		local_19c = local_190;
		local_198 = local_18c;
		local_194 = local_188;
		getPosG(N(0x3C), local_190, local_18c, local_188, local_184);
		local_160 = local_190;
		local_15c = local_18c;
		local_158 = local_188;
		getSizeG(N(0x3C), local_190, local_18c, local_188, local_184);
		local_1ac = local_190;
		local_1a8 = local_18c;
		local_1a4 = local_188;
		local_170 = local_160;
		local_16c = local_15c;
		local_168 = local_158;
		local_164 = 0;
		local_1cc = (local_13c - local_138) - local_19c;
		local_1c8 = (local_1a8 + local_15c) - 24.0f;
		local_1a0 = 0;
		local_1c4 = 0.0f;
		local_1c0 = 0;
		setPos(N(0x40), Vector4f(local_1cc, local_1c8, local_1c4, local_1c0));

		getPosG(N(0x40), local_190, local_18c, local_188, local_184);
		local_1bc = local_190;
		local_1b8 = local_18c;
		local_1b4 = local_188;
		cur->_86B4B0(0x14);
		PF(0x64) = local_1bc;
		PF(0x68) = local_1b8;
		PF(0x6C) = local_1b4;

		local_13c = CF(0x80);
		local_138 = CF(0x94);
		getSizeG(N(0x44), local_190, local_18c, local_188, local_184);
		local_19c = local_190;
		local_198 = local_18c;
		local_194 = local_188;
		getPosG(N(0x40), local_190, local_18c, local_188, local_184);
		local_160 = local_190;
		local_15c = local_18c;
		local_158 = local_188;
		getSizeG(N(0x40), local_190, local_18c, local_188, local_184);
		local_1ac = local_190;
		local_1a8 = local_18c;
		local_1a4 = local_188;
		local_170 = local_160;
		local_16c = local_15c;
		local_168 = local_158;
		local_164 = 0;
		local_1a0 = 0;
		local_1cc = (local_13c - local_138) - local_19c;
		local_1c8 = (local_1a8 + local_15c) - 24.0f;
		local_1c4 = 0.0f;
		local_1c0 = 0;
		setPos(N(0x44), Vector4f(local_1cc, local_1c8, local_1c4, local_1c0));

		getPosG(N(0x44), local_190, local_18c, local_188, local_184);
		local_1bc = local_190;
		local_1b8 = local_18c;
		local_1b4 = local_188;
		cur->_86B4B0(0x15);
		PF(0x70) = local_1bc;
		PF(0x74) = local_1b8;
		PF(0x78) = local_1b4;

		getPosG(N(0x44), local_190, local_18c, local_188, local_184);
		local_19c = local_190;
		local_198 = local_18c;
		local_194 = local_188;
		getSizeG(N(0x48), local_190, local_18c, local_188, local_184);
		local_148 = local_190;
		local_144 = local_18c;
		local_140 = local_188;
		getSizeG(N(0x44), local_190, local_18c, local_188, local_184);
		local_154 = local_190;
		local_150 = local_18c;
		local_14c = local_188;
		getSizeG(N(0x48), local_190, local_18c, local_188, local_184);
		local_180 = local_190;
		local_17c = local_18c;
		local_178 = local_188;
		getSizeG(N(0x44), local_190, local_18c, local_188, local_184);
		local_134 = local_190;
		local_130 = local_18c;
		local_12c = local_188;
		local_16c = local_17c;
		local_170 = local_180;
		local_168 = local_178;
		local_164 = 0;
		local_128 = 0;
		local_180 = local_19c;
		local_17c = local_198;
		local_178 = local_194;
		local_174 = 0;
		local_1cc = local_19c - (local_148 - local_154) * 0.5f;
		local_1c8 = local_198 - (local_17c - local_130) * 0.5f;
		local_1c4 = local_194 - 1.0f;
		local_1a0 = 0;
		local_1c0 = 0;
		local_1ac = local_1cc;
		local_1a8 = local_1c8;
		local_1a4 = local_1c4;
		setPos(N(0x48), Vector4f(local_1cc, local_1c8, local_1c4, local_1c0));

		getPosG(N(0x48), local_190, local_18c, local_188, local_184);
		local_19c = local_190;
		local_198 = local_18c;
		local_194 = local_188;
		getSizeG(N(0x50), local_190, local_18c, local_188, local_184);
		local_160 = local_190;
		local_15c = local_18c;
		local_158 = local_188;
		getPosG(N(0x50), local_190, local_18c, local_188, local_184);
		local_148 = local_190;
		local_144 = local_18c;
		local_140 = local_188;
		getSizeG(N(0x50), local_190, local_18c, local_188, local_184);
		local_154 = local_190;
		local_150 = local_18c;
		local_14c = local_188;
		getSizeG(N(0x48), local_190, local_18c, local_188, local_184);
		local_124 = local_190;
		local_120 = local_18c;
		local_11c = local_188;
		local_134 = local_148;
		local_130 = local_144;
		local_12c = local_140;
		local_128 = 0;
		local_170 = local_154;
		local_16c = local_150;
		local_168 = local_14c;
		local_164 = 0;
		local_118 = 0;
		local_1ac = local_160;
		local_1cc = local_19c - local_160;
		local_1a8 = local_15c;
		local_1a4 = local_158;
		local_1a0 = 0;
		local_1c8 = (local_150 * 0.5f + local_144) - local_120 * 0.5f;
		local_1c4 = 0.0f;
		local_1c0 = 0;
		setPos(N(0x50), Vector4f(local_1cc, local_1c8, local_1c4, local_1c0));

		getPosG(N(0x50), local_190, local_18c, local_188, local_184);
		local_180 = local_190;
		local_17c = local_18c;
		local_1c4 = local_188;
		local_1cc = local_180 + 1.0f;
		local_1c8 = local_17c + 1.0f;
		local_174 = 0;
		local_1a0 = 0;
		local_1c0 = 0;
		local_1ac = local_1cc;
		local_1a8 = local_1c8;
		local_1a4 = local_1c4;
		local_178 = local_1c4;
		setPos(N(0x54), Vector4f(local_1cc, local_1c8, local_1c4, local_1c0));

		int iVar5 = 0;
		cur->_86B4B0(10);
		int listEnd = stride65 ? ListSize(P[0x34]) / (int)stride65 - 1 : -1;
		if (listEnd >= 0)
		{
			local_174 = 0;
			local_e4 = 0;
			local_f8 = 0;
			local_108 = 0;
			local_118 = 0;
			local_128 = 0;
			do
			{
				cur->_86B4B0(10);
				getPos(N(0x1C), local_60);
				local_19c = local_60.x;
				local_198 = local_60.y;
				local_194 = local_60.z;
				cur->_86B4B0(10);
				getSize(LN(0x34, iVar5), local_10);
				local_160 = local_10.x;
				local_15c = local_10.y;
				local_158 = local_10.z;
				getPos(N(0x1C), local_40);
				local_148 = local_40.x;
				local_144 = local_40.y;
				local_140 = local_40.z;
				getSize(N(0x1C), local_20);
				local_154 = local_20.x;
				local_150 = local_20.y;
				local_14c = local_20.z;
				cur->_86B4B0(10);
				getSize(LN(0x34, iVar5), local_50);
				local_f0 = local_50.x;
				local_ec = local_50.y;
				local_e8 = local_50.z;
				local_c0 = local_148;
				local_bc = local_144;
				local_b8 = local_140;
				local_104 = local_19c;
				local_100 = local_198;
				local_180 = local_154;
				local_b0 = local_154;
				local_fc = local_194;
				local_a4 = local_174;
				local_114 = local_160;
				local_b4 = 0;
				local_110 = local_15c;
				local_17c = local_150;
				local_10c = local_158;
				local_178 = local_14c;
				local_a8 = local_14c;
				local_7c = local_198;
				local_ac = local_150;
				local_e0 = local_160;
				local_80 = local_19c;
				local_cc = (local_150 + local_144) - local_ec;
				local_d0 = (local_19c - (local_160 - 2.0f) * (float)(iVar5 + 1)) - 5.0f;
				local_84 = local_e4;
				local_74 = local_f8;
				local_78 = local_194;
				local_d8 = local_158;
				local_c8 = 0;
				local_c4 = 0;
				local_d4 = local_108;
				local_dc = local_15c;
				local_90 = local_f0;
				local_8c = local_ec;
				local_88 = local_e8;
				setPos(LN(0x34, iVar5), Vector4f(local_d0, local_cc, local_c8, local_c4));
				cur->_86B4B0(0xB);
				cur->_86B4B0(10);
				getPos(LN(0x34, iVar5), local_30);
				local_19c = local_30.x;
				local_198 = local_30.y;
				local_194 = local_30.z;
				cur->_86B4B0(0xB);
				getSize(LN(0x34, iVar5), local_70);
				local_124 = local_70.x;
				local_120 = local_70.y;
				local_11c = local_70.z;
				local_134 = local_19c;
				local_130 = local_198;
				local_12c = local_194;
				local_170 = local_19c;
				local_94 = local_118;
				local_16c = local_198;
				local_1ac = local_19c;
				local_1c8 = local_198 - (local_120 + 1.0f);
				local_168 = local_194;
				local_164 = local_128;
				local_1a4 = local_194;
				local_1a0 = local_128;
				local_1cc = local_19c;
				local_1c4 = local_194;
				local_1c0 = local_128;
				local_190 = local_19c;
				local_188 = local_194;
				local_184 = 0;
				local_1a8 = local_1c8;
				local_18c = local_1c8;
				local_a0 = local_124;
				local_9c = local_120;
				local_98 = local_11c;
				setPos(LN(0x38, iVar5), Vector4f(local_190, local_18c, local_188, local_184));
				cur->_86B4B0(10);
				++iVar5;
			} while (iVar5 <= listEnd);
		}

		getPos(N(0x24), local_70);
		local_19c = local_70.x;
		local_194 = local_70.z;
		cur->_86B4B0(10);
		getPos(N(0x3C), local_70);
		local_1a8 = local_70.y;
		local_1ac = local_70.x;
		local_1a4 = local_70.z;
		local_1b8 = local_1a8 + 1.0f;
		local_1a0 = 0;
		local_1bc = local_19c;
		local_190 = local_19c;
		local_1b4 = local_194;
		local_188 = local_194;
		local_184 = 0;
		local_198 = local_1b8;
		local_18c = local_1b8;
		setPos(N(0x24), Vector4f(local_190, local_18c, local_188, local_184));

		getPos(N(0x24), local_70);
		local_170 = local_70.x;
		local_16c = local_70.y;
		local_1c4 = local_70.z;
		local_1cc = local_170 + 1.0f;
		local_1c8 = local_16c + 1.0f;
		local_164 = 0;
		local_1a0 = 0;
		local_1c0 = 0;
		local_184 = 0;
		local_1ac = local_1cc;
		local_1a8 = local_1c8;
		local_1a4 = local_1c4;
		local_190 = local_1cc;
		local_18c = local_1c8;
		local_188 = local_1c4;
		local_168 = local_1c4;
		setPos(N(0x28), Vector4f(local_190, local_18c, local_188, local_184));
	}

	//  Purpose: float-vector base of the current script frame's local
	//  slots (native [thread+8]->data + CurrentLocalOffset*4).
	static float* LocalVector(ScriptThread* thread)
	{
		return (float*)&thread->CurrentLocalSlot(0);
	}

	//  Purpose: direct script send (@869E60 thunk, per-file copy of the
	//  database_mission_specific helper): forwards to the target node's
	//  script _48A7E0(node, scriptId, args).
	static void SendScript_869E60(Node* node, const int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one script-entity property word (@86A6A0):
	//  Node::GetScriptEntityPropertyValue(id, &out). Out is zeroed
	//  first (database_mission_specific PollWord_86A6A0 precedent).
	static void PollWord_86A6A0(Node* node, const int propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyIndex, (uint8_t*)&out);
	}

	//  Purpose: per-file copy of the @62E110 counterpart of
	//  Local_68C670 (native @0x68C540). Clears the flag through
	//  Helper_62E110 on params 0x3C/0x40/0x44/0x48 and, when the Cache
	//  0x254 chain's [0x38]->[0x18]->+4 word is set, on 0x50/0x54,
	//  stopping as soon as a step leaves a saved callstack ref.
	static void Local_68C540(ScriptThread* thread, void*)
	{
		Node* const holder = ScriptThread::CurrentScriptNode;
		if (!holder || !holder->m_Parameters)
			return;

		static const int flagOffsets[6] = { 0x3C, 0x40, 0x44, 0x48, 0x50, 0x54 };
		for (int i = 0; i < 6; ++i)
		{
			if (i == 4)
			{
				Node* const chain = CacheScriptNode
					? (Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x254) : nullptr;
				Node* const inner = chain ? (Node*)(uintptr_t)ParamWord(chain, 0x18) : nullptr;
				Node* const target = inner ? (Node*)(uintptr_t)ParamWord(inner, 0x38) : nullptr;
				if (!target || ParamWord(target, 0x18 + 4) == 0)
					return;
			}

			int target = (int)ParamWord(holder, flagOffsets[i]);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &target);
			if (thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: native @0x695640 local (NOTE: not fully decoded —
	//  class-specific refresh walker invoked with a null second
	//  argument by State_695CC0 / State_695D40).
	static void Local_695640(ScriptThread* thread, void*)
	{
		(void)thread;
	}

	//  Native 0x6919B0 (objdump). Purpose: method 0x11E state —
	//  register the staged pair (Handler_68C4F0 / Handler_68D100)
	//  against the current script node via StoreMethodInformation
	//  (@0x48CDF0) with the Scriptbaked* slot GlobalScriptsArray[44].
	//  Tail: DecreaseStateMessageCount.
	static void State_6919B0(ScriptThread* thread)
	{
		thread->StoreMethodInformation(&Handler_68C4F0, 0, &Handler_68D100,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[44]);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x695490 (objdump). Purpose: method 0x11F state — kick
	//  Local_692B90 with the address of a local that receives one
	//  uint32_t; when the out value is zero, make space for field 0
	//  (@0x86B4B0) and zero the script-entity holder's [0x0C] word.
	//  Tail: DecreaseStateMessageCount.
	static void State_695490(ScriptThread* thread, void*)
	{
		// Native [esi+0x18] is the current node's parameter block.
		Node* const owner = ScriptThread::CurrentScriptNode;
		uint32_t local = 0;
		Local_692B90(thread, &local);
		if (local == 0 && owner && owner->m_Parameters)
		{
			owner->_86B4B0(0);
			owner->m_Parameters[0x0C / sizeof(uint32_t)] = 0;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x6954E0 (objdump). Purpose: methods 0x22D / 0x2BE
	//  state — kick Local_691A10 (refresh walker) with no argument.
	//  Tail: DecreaseStateMessageCount.
	static void State_6954E0(ScriptThread* thread, void*)
	{
		Local_691A10(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x68CC60 (objdump). Purpose: method 0x13B state — when
	//  the current script node's script-entity holder has a non-zero
	//  [0x0C] word, register the staged pair (Handler_68C480 /
	//  Handler_68C4F0) against the current script node via
	//  StoreMethodInformation (@0x48CE10) with the Scriptbaked* slot
	//  GlobalScriptsArray[44]. Tail: DecreaseStateMessageCount.
	static void State_68CC60(ScriptThread* thread)
	{
		Node* const holder = (Node*)(uintptr_t)ScriptThread::CurrentScriptNode->m_Parameters[0x18 / sizeof(uint32_t)];

		if (holder && holder->m_Parameters[0x0C / sizeof(uint32_t)])
		{
			thread->StoreMethodInformation(&Handler_68C480, 0, &Handler_68C4F0,
			                               ScriptThread::CurrentScriptNode,
			                               (Scriptbaked*)GlobalScriptsArray[44]);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x695590 (objdump). Purpose: method 0x13D state — kick
	//  Local_691A10 (refresh walker) with no argument. Tail:
	//  DecreaseStateMessageCount. (Native @0x695500 is byte-identical
	//  and referenced by no method; it is not registered.)
	static void State_695590(ScriptThread* thread, void*)
	{
		Local_691A10(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x6919E0 (objdump). Purpose: method 0x392 state —
	//  register the staged pair (Handler_68D100 / Handler_68D220)
	//  against the current script node via StoreMethodInformation
	//  (@0x48CDF0) with the Scriptbaked* slot GlobalScriptsArray[44].
	//  Tail: DecreaseStateMessageCount.
	static void State_6919E0(ScriptThread* thread)
	{
		thread->StoreMethodInformation(&Handler_68D100, 0, &Handler_68D220,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[44]);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x68D1C0 (objdump). Purpose: method 0x48D state — kick
	//  Local_68C670 (colour/alpha refresh) with no argument. Tail:
	//  DecreaseStateMessageCount.
	static void State_68D1C0(ScriptThread* thread, void*)
	{
		Local_68C670(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x695CC0 (objdump). Purpose: method 0x4D4 state — make
	//  space for field 0x20, read the first stack word into the
	//  script-entity holder's [0xBC] slot, make space for field 0x21,
	//  set the holder's [0xC0] word to 1, kick Local_695640 (restoring
	//  CurrentScriptNode from the saved value first) and, when the
	//  thread has no saved callstack ref, register the staged pair
	//  (Handler_68D100 / Handler_68D220) via StoreMethodInformation
	//  (@0x48CE10). Tail: DecreaseStateMessageCount.
	static void State_695CC0(ScriptThread* thread, void* scriptParams)
	{
		Node* const edi = (Node*)(uintptr_t)ScriptThread::CurrentScriptNode->m_Parameters[0x18 / sizeof(uint32_t)];
		ScriptThread* const saved = thread;

		ScriptThread::CurrentScriptNode->_86B4B0(0x20);
		edi->m_Parameters[0xBC / sizeof(uint32_t)] = scriptParams
			? *(uint32_t*)scriptParams
			: 0;
		ScriptThread::CurrentScriptNode->_86B4B0(0x21);
		edi->m_Parameters[0xC0 / sizeof(uint32_t)] = 1;

		Local_695640(saved, nullptr);

		if (!saved->HasCallStackRef())
			saved->StoreMethodInformation(&Handler_68D100, 0, &Handler_68D220,
			                              ScriptThread::CurrentScriptNode,
			                              (Scriptbaked*)GlobalScriptsArray[44]);

		saved->DecreaseStateMessageCount();
	}

	//  Native 0x695D40 (objdump). Purpose: method 0x4D5 state —
	//  identical to State_695CC0 except the holder's [0xC0] word is
	//  set to 0. Tail: DecreaseStateMessageCount.
	static void State_695D40(ScriptThread* thread, void* scriptParams)
	{
		Node* const edi = (Node*)(uintptr_t)ScriptThread::CurrentScriptNode->m_Parameters[0x18 / sizeof(uint32_t)];
		ScriptThread* const saved = thread;

		ScriptThread::CurrentScriptNode->_86B4B0(0x20);
		edi->m_Parameters[0xBC / sizeof(uint32_t)] = scriptParams
			? *(uint32_t*)scriptParams
			: 0;
		ScriptThread::CurrentScriptNode->_86B4B0(0x21);
		edi->m_Parameters[0xC0 / sizeof(uint32_t)] = 0;

		Local_695640(saved, nullptr);

		if (!saved->HasCallStackRef())
			saved->StoreMethodInformation(&Handler_68D100, 0, &Handler_68D220,
			                              ScriptThread::CurrentScriptNode,
			                              (Scriptbaked*)GlobalScriptsArray[44]);

		saved->DecreaseStateMessageCount();
	}

	//  Native 0x695DC0 (objdump). Purpose: method 0x4D6 state —
	//  register the staged pair (Handler_68D100 / Handler_6955B0)
	//  against the current script node via StoreMethodInformation
	//  (@0x48CDF0) with the Scriptbaked* slot GlobalScriptsArray[44].
	//  Tail: DecreaseStateMessageCount.
	static void State_695DC0(ScriptThread* thread)
	{
		thread->StoreMethodInformation(&Handler_68D100, 0, &Handler_6955B0,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[44]);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x68D1E0 (objdump). Purpose: method 0x4D7 state — make
	//  space for field 0x25, set the script-entity holder's [0xD0]
	//  word to 1 and fire TriggerGlobalScript(0x22D) on the current
	//  script node (@0x86A340). Tail: DecreaseStateMessageCount.
	static void State_68D1E0(ScriptThread* thread, void*)
	{
		Node* const edi = (Node*)(uintptr_t)ScriptThread::CurrentScriptNode->m_Parameters[0x18 / sizeof(uint32_t)];

		ScriptThread::CurrentScriptNode->_86B4B0(0x25);
		edi->m_Parameters[0xD0 / sizeof(uint32_t)] = 1;
		ScriptThread::CurrentScriptNode->TriggerGlobalScript(0x22D, nullptr);

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x695520 (objdump). Purpose: method 0x461 state —
	//  staged chain of refresh kicks: Local_68C670, then Local_690020,
	//  then Local_691A10 (each restoring CurrentScriptNode from the
	//  saved value between steps and stopping when the thread gains a
	//  saved callstack ref), then TriggerGlobalScript(0x392) on the
	//  saved node. Tail: DecreaseStateMessageCount.
	static void State_695520(ScriptThread* thread, void*)
	{
		Node* const savedNode = ScriptThread::CurrentScriptNode;

		Local_68C670(thread, nullptr);

		if (!thread->HasCallStackRef())
		{
			ScriptThread::CurrentScriptNode = savedNode;
			Local_690020(thread, nullptr);

			if (!thread->HasCallStackRef())
			{
				ScriptThread::CurrentScriptNode = savedNode;
				Local_691A10(thread, nullptr);

				if (!thread->HasCallStackRef())
					savedNode->TriggerGlobalScript(0x392, nullptr);
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: native @0x62E180 pair-flag helper (per-file copy of
	//  the HUD_countdown / HUD_combo_meter helper): when pair[0] (a
	//  node handle) is non-null, SetFlags((flags & 0xFFF) | pair[1]).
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
	//  when pair[0] is non-null, SetFlags((flags & ~pair[1]) & 0xFFF).
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & ~pair[1]) & 0xFFF));
	}

	//  Purpose: build the {value, 4} flag pair, point CurrentScriptNode
	//  at CommonScriptNode (the native does not restore it), run the
	//  pair helper and report whether the thread gained a saved
	//  callstack ref (the native's early-out gate at [thread+0x3C]).
	typedef void (*FlagPairHelper)(ScriptThread*, uint32_t[2]);

	static bool CallFlagPair(ScriptThread* thread, FlagPairHelper helper, const uint32_t value)
	{
		uint32_t pair[2] = { value, 0x4 };

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		helper(thread, pair);

		return thread->HasCallStackRef() != 0;
	}

	//  Purpose: resolve element `chain->[0x18]` of the counted row at
	//  `chain->[arrayOffset]` — stride comes from the global list
	//  object's [0x24] word (GlobalScriptsArray[65] @0xA3B8A8), the
	//  row is reached through two [x+4] indirections, then the
	//  counter-scaled index (native 0x68D039/0x68D087 pattern).
	static uint32_t StrideValue(Node* chain, const uint32_t arrayOffset)
	{
		if (!chain || !GlobalScriptsArray[65])
			return 0;

		const uint32_t* const listObject = (const uint32_t*)GlobalScriptsArray[65];
		const uint32_t index = listObject[0x24 / sizeof(uint32_t)]
			* chain->m_Parameters[0x18 / sizeof(uint32_t)];

		const uint32_t* const p1 = (const uint32_t*)(uintptr_t)chain->m_Parameters[arrayOffset / sizeof(uint32_t)];
		const uint32_t* const p2 = p1 ? (const uint32_t*)(uintptr_t)p1[0x4 / sizeof(uint32_t)] : nullptr;
		const uint32_t* const p3 = p2 ? (const uint32_t*)(uintptr_t)p2[0x4 / sizeof(uint32_t)] : nullptr;

		return p3 ? p3[index] : 0;
	}

	//  Purpose: shared body of the two 29-entry flag walkers
	//  (@0x68CCA0 helper 0x62E180 / @0x68CED0 helper 0x62E1B0). Six
	//  fixed chain words (0x1C..0x30) are pushed as pairs first, then
	//  the counted rows at chain->[0x34] and chain->[0x38] are walked
	//  0..0x1D (the counter lives in chain->[0x18]), each step making
	//  space via Node::_86B4B0 before pushing. Any step that leaves a
	//  saved callstack ref stops the walk immediately; the tail is
	//  DecreaseStateMessageCount (@0x48CD50).
	static void FlagWalk(ScriptThread* thread, FlagPairHelper helper)
	{
		Node* const holder = ScriptThread::CurrentScriptNode;
		if (!holder)
			return;

		Node* const chain = (Node*)(uintptr_t)holder->m_Parameters[0x18 / sizeof(uint32_t)];
		if (!chain)
			return;

		static const uint32_t fixedOffsets[6] = { 0x1C, 0x20, 0x24, 0x28, 0x2C, 0x30 };

		for (int i = 0; i < 6; ++i)
		{
			if (CallFlagPair(thread, helper, chain->m_Parameters[fixedOffsets[i] / sizeof(uint32_t)]))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		holder->_86B4B0(0x3);
		chain->m_Parameters[0x18 / sizeof(uint32_t)] = 0;

		for (;;)
		{
			holder->_86B4B0(0xA);
			if (CallFlagPair(thread, helper, StrideValue(chain, 0x34)))
				break;

			holder->_86B4B0(0xB);
			if (CallFlagPair(thread, helper, StrideValue(chain, 0x38)))
				break;

			holder->_86B4B0(0x3);

			const uint32_t counter = chain->m_Parameters[0x18 / sizeof(uint32_t)] + 1;
			chain->m_Parameters[0x18 / sizeof(uint32_t)] = counter;

			if (counter > 0x1D)
				break;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x68CCA0 (objdump). Purpose: method 0x4B7 state — run
	//  the 29-entry flag walker with the ON helper (@0x62E180).
	static void State_68CCA0(ScriptThread* thread)
	{
		FlagWalk(thread, &Helper_62E180);
	}

	//  Native 0x68CED0 (objdump). Purpose: method 0x344 state — the
	//  0x62E1B0 counterpart of State_68CCA0.
	static void State_68CED0(ScriptThread* thread)
	{
		FlagWalk(thread, &Helper_62E1B0);
	}

	//  Native 0x68D220 (objdump + REA). Purpose: staged handler
	//  registered for methods 0x392/0x396/0x4D4/0x4D5/0x4D6.
	//  State 0 sizes the local frame (AdjustStackSize(0xC)), journals
	//  0x24/0x23, resets the fill timers at params+0xCC/+0xC8 and
	//  local stack +8/+4, polls property 4 of the Cache 0x264 widget
	//  and fires script 0x48E on it. State 1 gates pop(1) then either
	//  sleeps (when the Cache 0x254 chain's [0x38] node has a live
	//  params+4) or fires 0x396 and falls into state 2. State 2 gates
	//  pop(2), advances local +8 by real time, fires 0x392 when it
	//  passes params+0xB0, then state 3 gates pop(3); all paths end
	//  with state 4 and a one-frame wait. States 4/5 gate pop(5) and
	//  re-enter the 0x396 path; 6/7 gate pop(7); the default drops
	//  0xC stack words and releases the callstack.
	static void Handler_68D220(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

		auto* const element = thread->GetCurrentStackElement();
		Node* const node = element->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;

		const int state = (int)element->m_Current;
		float* timer = nullptr;

		switch (state)
		{
		case 0:
			break;
		case 1:
			goto Case1;
		case 2:
			goto Case2;
		case 3:
			goto Case3;
		case 4:
		case 5:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(5);
				if (result == -1)
					goto Release;
				if (result == 1)
					return;
			}
			goto Trigger396;
		case 6:
		case 7:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(7);
				if (result == -1)
					goto Release;
				if (result == 1)
					return;
			}
			// fall through
		default:
			goto Release;
		}

		thread->AdjustStackSize(0xC);
		node->_86B4B0(0x24);
		ParamWord(node, 0xCC) = 1;
		*(uint32_t*)&thread->CurrentLocalSlot(2) = 0;
		*(uint32_t*)&thread->CurrentLocalSlot(1) = 0;
		node->_86B4B0(0x23);
		ParamWord(node, 0xC8) = 0;
		{
			Node* const widget = CacheScriptNode
				? (Node*)(uintptr_t)ParamNode(CacheScriptNode, 0x264)
				: nullptr;
			Node* const target = widget ? (Node*)(uintptr_t)ParamNode(widget, 0x18) : nullptr;
			Node* const propertyNode = target ? (Node*)(uintptr_t)ParamWord(target, 0x10) : nullptr;
			uint32_t word = 0;
			PollWord_869E80(propertyNode, 4, word);
			if (propertyNode)
				propertyNode->TriggerGlobalScript(0x48E, nullptr);
		}

	Case1:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto Release;
			if (result == 1)
				return;
		}
		{
			Node* const chain = CacheScriptNode
				? (Node*)(uintptr_t)ParamNode(CacheScriptNode, 0x254) : nullptr;
			Node* const inner = chain ? (Node*)(uintptr_t)ParamNode(chain, 0x18) : nullptr;
			Node* const target = inner ? (Node*)(uintptr_t)ParamNode(inner, 0x38) : nullptr;
			if (target && ParamWord(target, 4) != 0)
			{
				element->m_Current = 6;
				thread->SetSleepTime(-1.0f, false);
				return;
			}
		}

	Trigger396:
		node->TriggerGlobalScript(0x396, nullptr);

	Case2:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto Release;
			if (result == 1)
				return;
		}
		timer = (float*)&thread->CurrentLocalSlot(2);
		*timer += Scene::RealTimePassed;
		if (ParamFloat(node, 0xB0) <= *timer)
		{
			node->TriggerGlobalScript(0x392, nullptr);

	Case3:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(3);
				if (result == -1)
					goto Release;
				if (result == 1)
					return;
			}
		}

		element->m_Current = 4;
		FrameWaitTail(thread);
		return;

	Release:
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
	}

	//  Native 0x68EE90 (objdump + REA). Purpose: local handler
	//  registered by the ctor twice. State 0 sizes two local words
	//  (AdjustStackSize(2)) and clears local 0; states 1/2 gate
	//  pop(2); state 3 jumps to the flag-refresh tail; anything else
	//  releases. When the local timer is below params+0xB8 it lerps
	//  the cached widget alphas (params 0xA0/0xA4/0xA8) and fades
	//  params 0x3C/0x40/0x44/0x48/0x50/0x54, advances the timer by
	//  real time, sets state 1 and waits a frame; otherwise it runs
	//  Local_68C670 and journals 0x22 (params+0xC4 = 1) before
	//  dropping two stack words and releasing.
	static void Handler_68EE90(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

		auto* const element = thread->GetCurrentStackElement();
		Node* const node = element->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;

		uint32_t* const params = node->m_Parameters;
		const int state = (int)element->m_Current;

		switch (state)
		{
		case 0:
			thread->AdjustStackSize(2);
			*(float*)&thread->CurrentLocalSlot(0) = 0.0f;
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
					goto Release;
				if (result == 1)
					return;
			}
			break;
		case 3:
			goto State3;
		default:
			goto Release;
		}

		{
			float& timer = *(float*)&thread->CurrentLocalSlot(0);
			const float threshold = ParamFloat(node, 0xB8);
			if (timer <= threshold && threshold != timer)
			{
				float ratio = timer / threshold;
				*(float*)&thread->CurrentLocalSlot(1) = ratio;
				if (ratio > 1.0f)
					ratio = 1.0f;
				*(float*)&thread->CurrentLocalSlot(1) = ratio;

				SetPropFloat(ParamNode(node, 0x3C), 0x28,
				             ParamFloat(node, 0xA0) - ParamFloat(node, 0xA0) * ratio);
				SetPropFloat(ParamNode(node, 0x40), 0x28,
				             ParamFloat(node, 0xA4) - ratio * ParamFloat(node, 0xA4));
				SetPropFloat(ParamNode(node, 0x44), 0x28,
				             ParamFloat(node, 0xA8) - ratio * ParamFloat(node, 0xA8));

				float half = 0.0f;
				GetPropFloat(ParamNode(node, 0x40), 0x28, half);
				SetPropFloat(ParamNode(node, 0x48), 0x28, half * 0.5f);
				SetPropFloat(ParamNode(node, 0x50), 0x28, 1.0f - ratio);
				SetPropFloat(ParamNode(node, 0x54), 0x28, 1.0f - ratio);

				timer += Scene::RealTimePassed;
				element->m_Current = 1;
				FrameWaitTail(thread);
				return;
			}
		}

		ScriptThread::CurrentScriptNode = node;
		Local_68C670(thread, nullptr);

	State3:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto Release;
			if (result == 1)
				return;
		}
		node->_86B4B0(0x22);
		ParamWord(node, 0xC4) = 1;

	Release:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Native 0x6955B0 (objdump + REA). Purpose: staged handler
	//  registered for method 0x4D6. State 0 points CurrentScriptNode at
	//  the element node, runs Local_691A10 (refresh walker) and falls
	//  into state 1. State 1 gates pop(1), then marks state 2 and
	//  sleeps one real-time frame (-1.0f). States 2/3 gate pop(3);
	//  any other state releases the callstack.
	static void Handler_6955B0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

		auto* const element = thread->GetCurrentStackElement();
		const int state = (int)element->m_Current;

		switch (state)
		{
		case 0:
			ScriptThread::CurrentScriptNode = element->m_NodePtr;
			Local_691A10(thread, nullptr);
			// fall through
		case 1:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);
				if (result == -1)
					goto Release;
				if (result == 1)
					return;
			}
			element->m_Current = 2;
			thread->SetSleepTime(-1.0f, false);
			return;
		case 2:
		case 3:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(3);
				if (result == -1)
					goto Release;
				if (result == 1)
					return;
			}
			// fall through
		default:
			goto Release;
		}

	Release:
		thread->PopFromCallstack();
	}

	//  Native 0x68D450 (objdump + REA). Purpose: method 0x396 state --
	//  per-frame ammo-bar update. When params+0xCC is set it re-resolves
	//  the cached widget handles through the Cache 0x254 chain, builds
	//  the current/target size deltas in local-slot words 3..0xB, clears
	//  the flags via Local_68C540 and resets the done word. Then, once
	//  the local fill level passes params+0xB8, it hard-sets the widget
	//  sizes/positions/alphas and stores half the polled alpha;
	//  otherwise it interpolates every widget's size/position by the
	//  fill ratio, rescales the alphas, and advances the local level by
	//  Scene::RealTimePassed. Every call receiver was resolved from the
	//  assembly (scripts/ecx_stack_tracker.py).
	static void State_68D450(ScriptThread* thread, void*)
	{
		Node* const cur = ScriptThread::CurrentScriptNode;
		if (!cur || !cur->m_Parameters)
			return;
		uint32_t* const P = cur->m_Parameters;
		float* const pf = LocalVector(thread);

		float fStack_88 = 0.0f, fStack_84 = 0.0f, fStack_80 = 0.0f, uStack_7c = 0.0f;
		float fStack_78 = 0.0f, fStack_74 = 0.0f, fStack_70 = 0.0f, uStack_6c = 0.0f;
		float fStack_68 = 0.0f, fStack_64 = 0.0f, fStack_60 = 0.0f, fStack_5c = 0.0f;
		float uStack_58 = 0.0f, fStack_54 = 0.0f, uStack_50 = 0.0f, uStack_4c = 0.0f;
		float fStack_48 = 0.0f, fStack_44 = 0.0f, uStack_40 = 0.0f, uStack_3c = 0.0f;
		float fStack_34 = 0.0f, fStack_30 = 0.0f, fStack_2c = 0.0f, uStack_28 = 0.0f;
		float fStack_20 = 0.0f, fStack_1c = 0.0f, uStack_18 = 0.0f, uStack_14 = 0.0f;
		float fStack_10 = 0.0f, fStack_c = 0.0f, uStack_8 = 0.0f, uStack_4 = 0.0f;
		float uStack_24 = 0.0f;
		uint32_t iStack_38 = 0;

		auto N = [P](const int off) { return (Node*)(uintptr_t)P[off / 4]; };
		auto PF = [P](const int off) { return *(float*)&P[off / 4]; };
		auto PW = [P](const int off) { return P[off / 4]; };
		auto B = [](const float f) { uint32_t w; std::memcpy(&w, &f, 4); return w; };

		if (PW(0xCC) != 0)
		{
			Node* const cache254 = CacheScriptNode
				? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / 4] : nullptr;
			Node* const sendTarget = cache254
				? (Node*)(uintptr_t)cache254->m_Parameters[0x3C / 4] : nullptr;

			fStack_54 = 1.38729e-43f;   //  0x63
			uStack_50 = 1.0f;
			uint32_t args[2] = { B(fStack_54), B(uStack_50) };
			SendScript_869E60(sendTarget, -0x13, args);

			if (thread->HasCallStackRef())
				goto Tail;

			if (PW(0xC0) == 0)
			{
				pf[3] = PF(0x64) - PF(0x58);
				pf[4] = PF(0x68) - PF(0x5C);
				pf[5] = PF(0x6C) - PF(0x60);
				pf[6] = PF(0x70) - PF(0x64);
				pf[7] = PF(0x74) - PF(0x68);
				pf[8] = PF(0x78) - PF(0x6C);
				fStack_88 = PF(0x70);
				fStack_84 = PF(0x74);
				fStack_70 = PF(0x78);
				fStack_78 = PF(0x58);
				fStack_74 = PF(0x5C);
				fStack_5c = PF(0x60);
			}
			else
			{
				pf[3] = PF(0x70) - PF(0x58);
				pf[4] = PF(0x74) - PF(0x5C);
				pf[5] = PF(0x78) - PF(0x60);
				pf[6] = PF(0x58) - PF(0x64);
				pf[7] = PF(0x5C) - PF(0x68);
				pf[8] = PF(0x60) - PF(0x6C);
				fStack_88 = PF(0x70);
				fStack_84 = PF(0x74);
				fStack_70 = PF(0x78);
				fStack_78 = PF(0x64);
				fStack_74 = PF(0x68);
				fStack_5c = PF(0x6C);
			}

			fStack_64 = fStack_78;
			fStack_88 = fStack_78 - fStack_88;
			fStack_60 = fStack_74;
			fStack_84 = fStack_74 - fStack_84;
			fStack_80 = fStack_5c - fStack_70;
			uStack_58 = 0.0f;
			uStack_6c = 0.0f;
			pf[9] = fStack_88;
			pf[10] = fStack_84;
			pf[0xB] = fStack_80;
			uStack_7c = 0.0f;

			ScriptThread::CurrentScriptNode = cur;
			fStack_78 = fStack_88;
			fStack_74 = fStack_84;
			fStack_70 = fStack_80;
			Local_68C540(thread, nullptr);
			if (thread->HasCallStackRef())
				goto Tail;

			pf[1] = 0.0f;
			cur->_86B4B0(0x24);
			P[0xCC / 4] = 0;
		}

		if (PF(0xB8) <= pf[1])
		{
			if (PW(0xC8) != 0)
				goto Tail;

			cur->_86B4B0(0x22);
			P[0xC4 / 4] = 0;
			cur->_86B4B0(0x23);
			P[0xC8 / 4] = 1;

			fStack_68 = 1.0f;
			SetPropFloat(N(0x50), 0x28, fStack_68);
			fStack_68 = 1.0f;
			SetPropFloat(N(0x54), 0x28, fStack_68);

			if (PW(0xC0) == 0)
			{
				iStack_38 = PW(0x3C);
				if (N(0x4C)) N(0x4C)->TriggerGlobalScript(0xD0, &iStack_38);
				if (thread->HasCallStackRef()) goto Tail;
				iStack_38 = PW(0x44);
				if (N(0x3C)) N(0x3C)->TriggerGlobalScript(0xD0, &iStack_38);
				if (thread->HasCallStackRef()) goto Tail;

				fStack_54 = PF(0x7C);
				uStack_50 = PF(0x80);
				uStack_4c = PF(0x84);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x3C)) ((Sprite*)N(0x3C))->SetSpriteSize(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_54 = PF(0x58);
				uStack_50 = PF(0x5C);
				uStack_4c = PF(0x60);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x3C)) N(0x3C)->SetPos(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_68 = PF(0xA0);
				SetPropFloat(N(0x3C), 0x28, fStack_68);

				iStack_38 = PW(0x40);
				if (N(0x44)) N(0x44)->TriggerGlobalScript(0xD0, &iStack_38);
				if (thread->HasCallStackRef()) goto Tail;

				fStack_54 = PF(0x94);
				uStack_50 = PF(0x98);
				uStack_4c = PF(0x9C);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x44)) ((Sprite*)N(0x44))->SetSpriteSize(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_54 = PF(0x70);
				uStack_50 = PF(0x74);
				uStack_4c = PF(0x78);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x44)) N(0x44)->SetPos(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_68 = PF(0xA8);
				SetPropFloat(N(0x44), 0x28, fStack_68);

				iStack_38 = PW(0x4C);
				if (N(0x40)) N(0x40)->TriggerGlobalScript(0xD0, &iStack_38);
				if (thread->HasCallStackRef()) goto Tail;

				fStack_54 = PF(0x88);
				uStack_50 = PF(0x8C);
				uStack_4c = PF(0x90);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x40)) ((Sprite*)N(0x40))->SetSpriteSize(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_54 = PF(0x64);
				uStack_50 = PF(0x68);
				uStack_4c = PF(0x6C);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x40)) N(0x40)->SetPos(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_68 = PF(0xA4);
				SetPropFloat(N(0x40), 0x28, fStack_68);
				GetPropFloat(N(0x40), 0x28, fStack_34);
			}
			else
			{
				iStack_38 = PW(0x44);
				if (N(0x44)) N(0x44)->TriggerGlobalScript(0xD0, &iStack_38);
				if (thread->HasCallStackRef()) goto Tail;
				iStack_38 = PW(0x3C);
				if (N(0x3C)) N(0x3C)->TriggerGlobalScript(0xD0, &iStack_38);
				if (thread->HasCallStackRef()) goto Tail;

				fStack_54 = PF(0x94);
				uStack_50 = PF(0x98);
				uStack_4c = PF(0x9C);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x44)) ((Sprite*)N(0x44))->SetSpriteSize(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_54 = PF(0x70);
				uStack_50 = PF(0x74);
				uStack_4c = PF(0x78);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x44)) N(0x44)->SetPos(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_68 = PF(0xA8);
				SetPropFloat(N(0x44), 0x28, fStack_68);

				iStack_38 = PW(0x40);
				if (N(0x40)) N(0x40)->TriggerGlobalScript(0xD0, &iStack_38);
				if (thread->HasCallStackRef()) goto Tail;

				fStack_54 = PF(0x7C);
				uStack_50 = PF(0x80);
				uStack_4c = PF(0x84);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x3C)) ((Sprite*)N(0x3C))->SetSpriteSize(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_54 = PF(0x58);
				uStack_50 = PF(0x5C);
				uStack_4c = PF(0x60);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x3C)) N(0x3C)->SetPos(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_68 = PF(0xA0);
				SetPropFloat(N(0x3C), 0x28, fStack_68);

				iStack_38 = PW(0x4C);
				if (N(0x44)) N(0x44)->TriggerGlobalScript(0xD0, &iStack_38);
				if (thread->HasCallStackRef()) goto Tail;

				fStack_54 = PF(0x88);
				uStack_50 = PF(0x8C);
				uStack_4c = PF(0x90);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x40)) ((Sprite*)N(0x40))->SetSpriteSize(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_54 = PF(0x64);
				uStack_50 = PF(0x68);
				uStack_4c = PF(0x6C);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x40)) N(0x40)->SetPos(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_68 = PF(0xA4);
				SetPropFloat(N(0x40), 0x28, fStack_68);
				GetPropFloat(N(0x40), 0x28, fStack_34);
			}

			fStack_68 = fStack_34 * 0.5f;
			SetPropFloat(N(0x48), 0x28, fStack_68);
			goto Tail;
		}

		{
			float fVar7 = pf[1] / PF(0xB8);
			pf[0] = fVar7;
			if (fVar7 > 1.0f)
				pf[0] = 1.0f;

			fStack_60 = pf[0];
			fStack_64 = pf[3] * fStack_60;
			fStack_5c = fStack_60 * pf[5];
			fStack_60 = fStack_60 * pf[4];
			fStack_88 = fStack_64 + PF(0x58);
			fStack_84 = fStack_60 + PF(0x5C);
			fStack_80 = fStack_5c + PF(0x60);
			uStack_58 = 0.0f;
			uStack_7c = 0.0f;
			uStack_6c = 0.0f;
			fStack_78 = fStack_88;
			fStack_74 = fStack_84;
			fStack_70 = fStack_80;
			if (N(0x54)) N(0x54)->SetPos(Vector4f(fStack_78, fStack_74, fStack_70, uStack_6c));

			fStack_64 = PF(0x64);
			fStack_60 = PF(0x68);
			fStack_5c = PF(0x6C);
			fVar7 = pf[0];
			fStack_88 = pf[6] * fVar7 + fStack_64;
			fStack_84 = fVar7 * pf[7] + fStack_60;
			uStack_58 = 0.0f;
			fStack_80 = fVar7 * pf[8] + fStack_5c;
			uStack_6c = 0.0f;
			uStack_7c = 0.0f;
			fStack_78 = fStack_88;
			fStack_74 = fStack_84;
			fStack_70 = fStack_80;
			if (N(0x58)) N(0x58)->SetPos(Vector4f(fStack_78, fStack_74, fStack_70, uStack_6c));

			fStack_64 = PF(0x70);
			fStack_60 = PF(0x74);
			fStack_5c = PF(0x78);
			fVar7 = pf[0];
			fStack_88 = pf[9] * fVar7 + fStack_64;
			uStack_58 = 0.0f;
			fStack_84 = fVar7 * pf[10] + fStack_60;
			fStack_80 = fVar7 * pf[0xB] + fStack_5c;
			uStack_6c = 0.0f;
			uStack_7c = 0.0f;
			fStack_78 = fStack_88;
			fStack_74 = fStack_84;
			fStack_70 = fStack_80;
			if (N(0x5C)) N(0x5C)->SetPos(Vector4f(fStack_78, fStack_74, fStack_70, uStack_6c));

			fStack_20 = PF(0x88);
			fStack_1c = PF(0x8C);
			uStack_18 = PF(0x90);
			fStack_30 = PF(0x7C);
			fStack_2c = PF(0x80);
			uStack_28 = PF(0x84);
			fStack_10 = PF(0x88);
			fStack_c = PF(0x8C);
			uStack_8 = PF(0x90);
			uStack_14 = 0.0f;
			fStack_78 = PF(0x88);
			fStack_74 = PF(0x8C);
			fStack_70 = PF(0x90);
			uStack_24 = 0.0f;
			fStack_88 = PF(0x7C);
			fStack_84 = PF(0x80);
			uStack_4 = 0.0f;
			fStack_80 = PF(0x84);
			uStack_6c = 0.0f;
			uStack_7c = 0.0f;
			fStack_48 = fStack_10 - (fStack_78 - fStack_88) * pf[0];
			uStack_58 = 0.0f;
			fStack_44 = PF(0x8C) - (fStack_1c - fStack_2c) * pf[0];
			uStack_40 = 0.0f;
			uStack_3c = 0.0f;
			fStack_64 = fStack_88;
			fStack_60 = fStack_84;
			fStack_5c = fStack_80;
			if (N(0x58)) ((Sprite*)N(0x58))->SetSpriteSize(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

			float fVar7b = 0.0f;
			if (PW(0xC0) == 0)
			{
				fStack_64 = PF(0x7C);
				fStack_60 = PF(0x80);
				fStack_5c = PF(0x84);
				fStack_10 = PF(0x88);
				fStack_c = PF(0x8C);
				uStack_8 = PF(0x90);
				fStack_78 = PF(0x7C);
				fStack_74 = PF(0x80);
				fStack_70 = PF(0x84);
				uStack_58 = 0.0f;
				fStack_20 = PF(0x7C);
				fStack_1c = PF(0x80);
				uStack_18 = PF(0x84);
				uStack_4 = 0.0f;
				uStack_6c = 0.0f;
				fStack_88 = PF(0x7C);
				fStack_84 = PF(0x80);
				uStack_14 = 0.0f;
				fStack_80 = PF(0x84);
				uStack_7c = 0.0f;
				fStack_44 = (fStack_c - fStack_74) * pf[0] + fStack_60;
				fStack_48 = (PF(0x88) - fStack_88) * pf[0] + fStack_20;
				uStack_24 = 0.0f;
				uStack_40 = 0.0f;
				uStack_3c = 0.0f;
				fStack_30 = fStack_88;
				fStack_2c = fStack_84;
				uStack_28 = fStack_80;
				if (N(0x54)) ((Sprite*)N(0x54))->SetSpriteSize(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));
				if (PW(0xC4) == 0)
				{
					fStack_68 = (PF(0xA4) - PF(0xA0)) * pf[0] + PF(0xA0);
					SetPropFloat(N(0x54), 0x28, fStack_68);
					fVar7b = PF(0xA4) - PF(0xA0);
					goto Lab68E6ED;
				}
			}
			else
			{
				fStack_64 = PF(0x94);
				fStack_60 = PF(0x98);
				fStack_5c = PF(0x9C);
				fStack_10 = PF(0x88);
				fStack_c = PF(0x8C);
				uStack_8 = PF(0x90);
				fStack_78 = PF(0x94);
				fStack_74 = PF(0x98);
				fStack_70 = PF(0x9C);
				uStack_58 = 0.0f;
				fStack_20 = PF(0x94);
				fStack_1c = PF(0x98);
				uStack_18 = PF(0x9C);
				uStack_4 = 0.0f;
				uStack_6c = 0.0f;
				fStack_88 = PF(0x94);
				fStack_84 = PF(0x98);
				uStack_14 = 0.0f;
				fStack_80 = PF(0x9C);
				uStack_7c = 0.0f;
				fStack_44 = (fStack_c - fStack_74) * pf[0] + fStack_60;
				fStack_48 = (PF(0x88) - fStack_88) * pf[0] + fStack_20;
				uStack_24 = 0.0f;
				uStack_40 = 0.0f;
				uStack_3c = 0.0f;
				fStack_30 = fStack_88;
				fStack_2c = fStack_84;
				uStack_28 = fStack_80;
				if (N(0x44)) ((Sprite*)N(0x44))->SetSpriteSize(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));
				if (PW(0xC4) == 0)
				{
					fStack_68 = (PF(0xA4) - PF(0xA8)) * pf[0] + PF(0xA8);
					SetPropFloat(N(0x44), 0x28, fStack_68);
					fVar7b = PF(0xA4) - PF(0xA8);
					goto Lab68E6ED;
				}
			}

			goto Common;

		Lab68E6ED:
			fStack_68 = PF(0xA4) - fVar7b * pf[0];
			SetPropFloat(N(0x58), 0x28, fStack_68);
			if (PW(0xC4) == 0)
				goto Done;

		Common:
			fStack_68 = PF(0xA0) * pf[0];
			SetPropFloat(N(0x54), 0x28, fStack_68);
			fStack_68 = PF(0xA4) * pf[0];
			SetPropFloat(N(0x58), 0x28, fStack_68);
			fStack_68 = PF(0xA8) * pf[0];
			SetPropFloat(N(0x5C), 0x28, fStack_68);
			GetPropFloat(N(0x58), 0x28, fStack_34);
			fStack_68 = fStack_34 * 0.5f;
			SetPropFloat(N(0x60), 0x28, fStack_68);
			fStack_68 = pf[0];
			SetPropFloat(N(0x68), 0x28, fStack_68);
			fStack_68 = pf[0];
			SetPropFloat(N(0x6C), 0x28, fStack_68);
		}

	Done:
		pf[1] = Scene::RealTimePassed + pf[1];
	Tail:
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_ammo_bar", "Node", false, true);

		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x10d4, nullptr, 0);
		inst->AddMember(0x10d5, nullptr, 0);
		inst->AddMember(0x10d6, nullptr, 0);
		inst->AddMember(0x10d7, nullptr, 0);
		inst->AddMember(0x10d8, nullptr, 0);
		inst->AddMember(0x10d9, nullptr, 0);
		inst->AddMember(0x10da, nullptr, 0);
		inst->AddMember(0x10db, nullptr, 0);
		inst->AddMember(0x10dc, nullptr, 0);
		inst->AddMember(0x10dd, nullptr, 0);
		inst->AddMember(0x10de, nullptr, 0);
		inst->AddMember(0x10df, nullptr, 0);
		inst->AddMember(0xf1f, nullptr, 0);
		inst->AddMember(0x10e0, nullptr, 0);
		inst->AddMember(0x10e1, nullptr, 0);
		inst->AddMember(0x10e2, nullptr, 0);
		inst->AddMember(0xf03, nullptr, 0);
		inst->AddMember(0xf04, nullptr, 0);
		inst->AddMember(0x10e3, nullptr, 0);
		inst->AddMember(0x10e4, nullptr, 0);
		inst->AddMember(0xf1e, nullptr, 0);
		inst->AddMember(0x10e5, nullptr, 0);
		inst->AddMember(0x10e6, nullptr, 0);
		inst->AddMember(0x10e7, nullptr, 0);
		inst->AddMember(0x10e8, nullptr, 0);
		inst->AddMember(0x10e9, nullptr, 0);
		inst->AddMember(0x10ea, nullptr, 0);
		inst->AddMember(0x10eb, nullptr, 0);
		inst->AddMember(0xef9, nullptr, 0);
		inst->AddMember(0x1077, nullptr, 0);
		inst->AddMember(0xefb, nullptr, 0);
		inst->AddMember(0x10ec, nullptr, 0);
		inst->AddMember(0x10ed, nullptr, 0);
		inst->AddMember(0x10ee, nullptr, 0);
		inst->AddMember(0x10ef, nullptr, 0);
		inst->AddMember(0x10f0, nullptr, 0);
		inst->AddMember(0x10f1, nullptr, 0);

		inst->SetField60(&Handler_68C480);

		inst->AddMethod(0x11E, &Handler_68C4F0, &State_6919B0);
		inst->AddMethod(0x11F, &Handler_68D100, &State_695490);
		inst->AddMethod(0x13A, &Handler_68C480, &State_695490);
		inst->AddMethod(0x13B, &Handler_68C480, &State_68CC60);
		inst->AddMethod(0x13D, &Handler_68C480, &State_695590);
		inst->AddMethod(0x22D, &Handler_68D100, &State_6954E0);
		inst->AddMethod(0x2BE, &Handler_68C480, &State_6954E0);
		inst->AddMethod(0x344, &Handler_68C480, &State_68CED0);
		inst->AddMethod(0x392, &Handler_68D220, &State_6919E0);
		inst->AddMethod(0x396, &Handler_68D220, &State_68D450);
		inst->AddMethod(0x461, &Handler_68C480, &State_695520);
		inst->AddMethod(0x48D, &Handler_68D100, &State_68D1C0);
		inst->AddMethod(0x4B7, &Handler_68C480, &State_68CCA0);
		inst->AddMethod(0x4D4, &Handler_68D100, &State_695CC0);
		inst->AddMethod(0x4D5, &Handler_68D100, &State_695D40);
		inst->AddMethod(0x4D6, &Handler_68D100, &State_695DC0);
		inst->AddMethod(0x4D7, &Handler_68D100, &State_68D1E0);

		inst->AddLocal(&Handler_68C480, nullptr);
		inst->AddLocal(&Handler_68C4F0, nullptr);
		inst->AddLocal(&Handler_68D100, nullptr);
		inst->AddLocal(&Handler_68D220, nullptr);
		inst->AddLocal(&Handler_68D220, nullptr);
		inst->AddLocal(&Handler_68D220, nullptr);
		inst->AddLocal(&Handler_68D220, nullptr);
		inst->AddLocal(&Handler_68D220, nullptr);
		inst->AddLocal(&Handler_68D220, nullptr);
		inst->AddLocal(&Handler_68EE90, nullptr);
		inst->AddLocal(&Handler_68EE90, nullptr);
		inst->AddLocal(&Handler_6955B0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

HUD_ammo_bar::Create();
