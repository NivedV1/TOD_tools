//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6A0300 — field_60 = Handler_69DEB0, parent "Node",
//    a3/a4 = 0/1; 15 members, 19 methods, 16 locals, 23 distinct
//    registered bodies, plus 3 unregistered callee sub-bodies in the
//    class VA range (Local_69CD50 @0x69CD50 and Local_69CF30 @0x69CF30
//    parked next to Handler_69CD00's slice, Local_69D2E0 @0x69D2E0 the
//    big combo-HUD initializer called by State_69DF30).
//    Handler_69DEB0 @0x69DEB0 (field_60; thread handler for methods
//    0x13A/0x341/0x461 and the tTRUTH local): state 0 AdjustStackSize(1)
//    then park; states 1/2 gated pop(2); default/-1 DecrementStackSize
//    + PopFromCallstack release.
//    Handler_69CD00 @0x69CD00 (method 0x11E thread handler and the
//    null local): state 0 state=1 + SetSleepTime(-1.0f, false); states
//    1/2 gated pop(2) with plain PopFromCallstack release (no stack
//    decrement, no AdjustStackSize); default releases.
//    Handler_69F3C0 @0x69F3C0 (thread handler for methods
//    0x302/0x342/0x348/0x4C2..0x4CB and the tINTEGER local):
//    byte-identical twin of Handler_69DEB0 (own body below).
//    Handler_69E0E0 @0x69E0E0 (thread handler for methods 0x4BB/0x4C1
//    and the 13 typed locals): jump-table handler over states 0..21
//    (@0x69F2A4): state 0 AdjustStackSize(13), seeds the fade locals
//    from params+0x10, runs the scene-gated Helper_62E110/62E140
//    sequences (resume states 1..16), then the per-frame fade/colour
//    tail (states 17/18 gate pop(18) into it), and on fade completion
//    Local_69CD50 + a phase -1 self re-install (states 19/20/21).
//    >21 (and every gate -1) drops 13 stack words and pops.
//    State_69DF30 @0x69DF30 (0x13A): Local_69D2E0 init, then phase-0
//    install of Handler_69DEB0/Handler_69CD00 on success.
//    State_69E0C0 @0x69E0C0 (0x341): Local_69CD50 hide/colour reset.
//    State_69DF80 @0x69DF80 (0x461): Local_69CF30 layout, then the
//    IsSuspended (@88E430) + suspend-flag clear + TriggerGlobalScript
//    (0x461) + VM wake (@501050) pair over params+0x04/+0x08 nodes.
//    State_69F350 @0x69F350 (0x4BB): seed fade locals 1..4 or 6..9
//    from params+0x10/params+0x30 by mode 3/5.
//    State_69F300 @0x69F300 (0x4C1): Local_69CD50, journal 4,
//    params+0x14 = 0, phase -1 self re-install of Handler_69E0E0.
//    State_69F440 @0x69F440 (0x4C2): TriggerGlobalScript(0x11F) on
//    params+0x04/+0x08/+0x0C, then phase -1 install of
//    Handler_69F3C0/Handler_69CD00.
//    State_69F4C0 @0x69F4C0 (0x4C3): combo text update — by mode
//    (args+8) 0/1/2, 3 or 5, format args+4 with "%i" (@485E20),
//    TriggerScript (0x46,0xD1)/(0x49,0xD4), set opacity (0x28) /
//    text colour (@8FCFE0) / text scale (@8FD200) / width-based
//    scale, then chain triggers 0x460/0x45F on the Cache
//    params+0x264 node's params+0x40 node; tail phase-0 installs
//    Handler_69F3C0/Handler_69E0E0 or triggers 0x4BB on the node.
//    State_69FEA0 @0x69FEA0 (0x4C4): CallPropertySetter(0x862,
//    args[0]) + TriggerGlobalScript(0x4BC) on params+0x04.
//    State_69FEE0 @0x69FEE0 (0x4C5): TriggerGlobalScript(0x4BD) on
//    params+0x04.
//    State_69FF00 @0x69FF00 (0x348): poll properties 7/8 on
//    params+0x04 (@869E80), AddScriptProperty (@869EA0) 0xB/7/0xC/8
//    from args, then TriggerGlobalScript(0x4BA) on params+0x08 and
//    (0x4BE) on params+0x04 when no saved ref.
//    State_6A0000 @0x6A0000 (0x342): AddScriptProperty(0xA, args[0]
//    float) + TriggerGlobalScript(0x4BF) on params+0x04.
//    State_6A0040 @0x6A0040 (0x4C6): zero properties 7/8 on
//    params+0x04, poll 1/2 for nodes, SetTextColor on them from
//    Common params+0x1EC / white, TriggerGlobalScript(0x4BE).
//    State_6A0150 @0x6A0150 (0x4C7): TriggerGlobalScript(0x495) on
//    params+0x04. State_6A0170 @0x6A0170 (0x4C8): (0x48D) on
//    params+0x04. State_6A0190 @0x6A0190 (0x4C9): (0x22D) on
//    params+0x04. State_6A01B0 @0x6A01B0 (0x4CA): (0x22D) on
//    params+0x08 (interior entries share the tail shape; each keeps
//    its own body below).
//    State_6A01D0 @0x6A01D0 (0x4CB): TriggerGlobalScript(0x346) on
//    params+0x0C; then via Cache params+0x268 node's params+0x14:
//    zero+ (0x4B9) on params+0x08 when clear, else journal 1, clear
//    that word and (0x22D) on params+0x08.
//    State_6A0260 @0x6A0260 (0x302): TriggerGlobalScript(0x4C0) on
//    params+0x0C.
//    State_6A0280 @0x6A0280 (0x11E): TriggerGlobalScript(0x11E) on
//    params+0x04/+0x08/+0x0C, then phase -1 install of
//    Handler_69CD00/Handler_69F3C0.
//
//  HUD combo root: owns the combo HUD widget chain — the meter
//  (Combo_Meter), total-score bar and reaction sign plus the
//  unique/standard move text boxes — and drives their show/hide,
//  fade and text updates from the combo system. Globals read by the
//  native bodies: CurrentScriptNode (@A3B75C), CacheScriptNode
//  (@A3B58C), CommonScriptNode (@A3B590), the self Scriptbaked slot
//  GlobalScriptsArray[103] (@A3B940 = 0xA3B7A4 + 4*103) handed to
//  StoreMethodInformation, and the Local_69D2E0 scratch type at
//  GlobalScriptsArray[108] (@A3B954).
class HUD_combo_root : public Scriptbaked
{
public:
	//  Purpose: native @0x48CDF0 phase -1 install (HUD_combo_reaction_
	//  sign copy): StoreMethodInformation(threadFn, -1, stateFn, node,
	//  global), then the caller tail-Decreases.
	static void InstallStatePair_48CDF0(ScriptThread* const thread,
	                                    void (*threadFn)(ScriptThread*),
	                                    void (*stateFn)(ScriptThread*, void*),
	                                    Node* node, Scriptbaked* global)
	{
		thread->StoreMethodInformation(threadFn, -1, stateFn, node, global);
	}

	//  Purpose: native @0x48CE10 phase 0 install (same copy):
	//  StoreMethodInformation(threadFn, 0, stateFn, node, global).
	static void InstallStatePair_48CE10(ScriptThread* const thread,
	                                    void (*threadFn)(ScriptThread*),
	                                    void (*stateFn)(ScriptThread*, void*),
	                                    Node* node, Scriptbaked* global)
	{
		thread->StoreMethodInformation(threadFn, 0, stateFn, node, global);
	}

	//  Purpose: read the Node* stored at a node's parameters byte
	//  offset (HUD_mission ParamNode copy; null-guarded).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: read one scalar parameter word at a byte offset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out), out zeroed
	//  first (HUD_mission PollWord_869E80 copy).
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: AddScriptProperty (@0x869EA0) storing one dword
	//  property on the target node (HUD_intermission copy).
	static void AddProp_869EA0(Node* node, uint32_t propertyIndex, uint32_t value)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, &value);
	}

	//  Purpose: poll one script-entity property on the node itself
	//  (@0x86A6A0): GetScriptEntityPropertyValue(id, &out), out
	//  zeroed first (HUD_intermission PollSelf86A6A0 copy).
	static void PollSelf_86A6A0(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity)
			node->GetScriptEntityPropertyValue((int)propertyIndex, (uint8_t*)&out);
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node with null
	//  guard.
	static void Trig_86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: CallPropertySetter (@0x86A6C0) for the opacity
	//  property 0x28 with one float, the shape the fade tails use
	//  throughout.
	static void Setter28_86A6C0(Node* node, float value)
	{
		if (node && node->m_ScriptEntity)
			node->CallPropertySetter(0x28, &value);
	}

	//  Purpose: poll the opacity property 0x28 (@0x86A6A0) as a
	//  float (the fade tails' temp read-back).
	static float PollOpacity28(Node* node)
	{
		uint32_t bits = 0;
		PollSelf_86A6A0(node, 0x28, bits);
		return *(float*)&bits;
	}

	//  Purpose: native @0x62E110 enable-flag helper (HUD_countdown
	//  copy): bail when Common params+0x88 is set or target null;
	//  else SetFlags((flags & 0xFFE)) on the target (clear Disable).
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

	//  Purpose: native @0x62E140 disable-flag helper (HUD_countdown
	//  copy): node = CurrentScriptNode (native sets it to Common
	//  before the call); bail when target == node params+0x84,
	//  node params+0x88 != 0, or target null; else
	//  SetFlags((flags & 0xFFE) | 1) (set Disable bit 0).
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

	//  Purpose: raw scene word at +0x5C of the node's scene
	//  (GetScene @0x88C570 result): 1 selects the Handler_69E0E0
	//  scene==1 branches (other HUD precedents' SceneWord5C).
	static uint32_t SceneWord5C(Node* node)
	{
		Entity* const scene = node ? node->GetScene() : nullptr;
		return scene ? *(const uint32_t*)((const char*)scene + 0x5C) : 0;
	}

	//  Purpose: clamp a fade value into [0, hi] (the native
	//  comiss/jbe SSE clamp idiom of Handler_69E0E0's tails).
	static float ClampRange(float value, float hi)
	{
		if (value < 0.0f)
			return 0.0f;
		if (value > hi)
			return hi;
		return value;
	}

	//  Purpose: clamp a fade value into [0, 1].
	static float Clamp01(float value)
	{
		return ClampRange(value, 1.0f);
	}

	//  Purpose: load the vec3 colour stored at CommonScriptNode
	//  params+byteOffset (native +0x1C8/+0x1D4/+0x1EC block loads)
	//  as a ColorRGB with alpha 0.
	static ColorRGB CommonColorVec(int byteOffset)
	{
		ColorRGB color(0.0f, 0.0f, 0.0f, 0.0f);
		if (CommonScriptNode && CommonScriptNode->m_Parameters)
		{
			const uint32_t* const p = CommonScriptNode->m_Parameters;
			const int idx = byteOffset / sizeof(uint32_t);
			color.r = *(const float*)&p[idx];
			color.g = *(const float*)&p[idx + 1];
			color.b = *(const float*)&p[idx + 2];
		}
		return color;
	}

	//  Purpose: load a vec3 stored at params+byteOffset of a params
	//  array as a Vector4f with w = 0 (the native params-vec loads
	//  feeding SetTextScale).
	static Vector4f ParamsVec4(const uint32_t* params, int byteOffset)
	{
		Vector4f vec(0.0f, 0.0f, 0.0f, 0.0f);
		if (params)
		{
			const int idx = byteOffset / sizeof(uint32_t);
			vec.x = *(const float*)&params[idx];
			vec.y = *(const float*)&params[idx + 1];
			vec.z = *(const float*)&params[idx + 2];
		}
		return vec;
	}

	//  Purpose: one channel of the <=0.5 colour branch of
	//  Handler_69E0E0 (@0x69E8E1 block): re-read the node's text
	//  colour (@8FCF40), add alpha to that channel clamped to
	//  [0,1], and set it back (@8FCFE0, alpha word 0) — the native
	//  unrolls this per channel.
	static void AddAlphaChannel(Node* node, float alpha, int channel)
	{
		if (!node)
			return;
		ColorRGB color;
		((TextBox*)node)->GetTextColor(color);
		float* const ch = (channel == 0) ? &color.r : (channel == 1) ? &color.g : &color.b;
		*ch = Clamp01(*ch + alpha);
		color.a = 0.0f;
		((TextBox*)node)->SetTextColor(color);
	}

	//  Purpose: one channel of the >0.5 colour branch
	//  (@0x69EC07 block): re-read the node's text colour, set the
	//  channel to clamp(max(base channel, channel - alpha), 1)
	//  where base is the Common params+0x1C8 colour, and set it
	//  back with alpha word 0.
	static void BaseFloorChannel(Node* node, float alpha, int channel, const ColorRGB& base)
	{
		if (!node)
			return;
		ColorRGB color;
		((TextBox*)node)->GetTextColor(color);
		float* const ch = (channel == 0) ? &color.r : (channel == 1) ? &color.g : &color.b;
		const float baseCh = (channel == 0) ? base.r : (channel == 1) ? base.g : base.b;
		float result = *ch - alpha;
		if (baseCh > result)
			result = baseCh;
		if (result > 1.0f)
			result = 1.0f;
		*ch = result;
		color.a = 0.0f;
		((TextBox*)node)->SetTextColor(color);
	}

	//  Purpose: format an integer with the native "%i" formatter
	//  (@485E20, called as (fmt "%i" @0x9C10AC, tINTEGER @A3CEB8,
	//  value); database_mission_objective FormatInt_485E20 copy).
	//  Returns an owned new char[] copy, paired with
	//  ReleaseFormatted_4014B0.
	static uint32_t FormatInt_485E20(int value)
	{
		char tmp[32] = {};
		std::snprintf(tmp, sizeof(tmp), "%i", value);
		char* const copy = new char[std::strlen(tmp) + 1];
		std::strcpy(copy, tmp);
		return (uint32_t)(uintptr_t)copy;
	}

	//  Purpose: release a FormatInt_485E20 owned string (native
	//  @4014B0 ReleaseMemory wrapper over @4778D0; the State_69F4C0
	//  branch A also frees via @4778D0 directly — same delete model).
	static void ReleaseFormatted_4014B0(uint32_t word)
	{
		if (word)
			delete[] (char*)(uintptr_t)word;
	}

	//  Purpose: native @0x501050 suspend-mark (GOG body at the
	//  former SecuROM thunk site): ecx = script thread; calls
	//  IsThreadExists @48CC50; sets bit 27 (0x8000000,
	//  MarkedForSuspend) in the thread flag word at +0x34 when the
	//  thread exists, else bit 26 (0x4000000, Suspended).
	static void VmCall_501050(ScriptThread* thr)
	{
		if (!thr)
			return;
		uint32_t* const flagWord = reinterpret_cast<uint32_t*>(reinterpret_cast<char*>(thr) + 0x34);
		*flagWord |= ScriptThread::IsThreadExists(thr) ? 0x8000000u : 0x4000000u;
	}

	//  Purpose: unsuspend flag clear shared by State_69DF80's two
	//  node walks: [thread+0x34] &= 0xF3FFFFFF (clear Suspended /
	//  MarkedForSuspend bits 26/27) on the node's script thread.
	static void ClearNodeThreadSuspendFlags(Node* node)
	{
		if (node && node->m_ScriptData && node->m_ScriptData->m_ScriptThread)
		{
			ScriptThread* const thr = node->m_ScriptData->m_ScriptThread;
			*reinterpret_cast<uint32_t*>(reinterpret_cast<char*>(thr) + 0x34) &= 0xF3FFFFFFu;
		}
	}

	//  Purpose: park tail of Handler_69DEB0/Handler_69F3C0 (native
	//  0x69DEF7 block): state 1, clear SleepRealTime (bit 25), set
	//  Sleeping (bit 24), read the scene time (the native bit-25
	//  test is dead after the clear, so @48CD00 always runs), sleep
	//  deadline -1.
	static void ParkThreadStage(ScriptThread* thread)
	{
		thread->GetSceneTime();
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Native 0x69CD00 (objdump). Purpose: thread handler for
	//  method 0x11E and the null local — the short park handler.
	//  State 0 sets the stack state to 1 then SetSleepTime(-1.0f,
	//  false) (@48F2E0, pushes 0 / 0xBF800000). States 1/2 gate
	//  pop(2) when a saved callstack ref exists: -1 releases via
	//  PopFromCallstack (@48E470 tail jmp, no stack decrement), 1
	//  returns plain. Any other state (or no saved ref) releases.
	static void Handler_69CD00(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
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
		}

		thread->PopFromCallstack();
	}

	//  Native 0x69DEB0 (objdump). Purpose: field_60 handler and
	//  thread handler for methods 0x13A/0x341/0x461 — the staged
	//  park handler. State 0 AdjustStackSize(1) (@48E6A0) then
	//  parks (ParkThreadStage). States 1/2 gate pop(2): -1 drops
	//  one stack word (decw [thread+0x34]) and releases, 1 returns
	//  plain, otherwise parks. Default drops one word and releases.
	static void Handler_69DEB0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			thread->AdjustStackSize(1);
			ParkThreadStage(thread);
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

				ParkThreadStage(thread);
				return;
			}

			ParkThreadStage(thread);
			return;
		}

		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Native 0x69F3C0 (objdump). Purpose: thread handler for
	//  methods 0x302/0x342/0x348/0x4C2..0x4CB — byte-identical twin
	//  of Handler_69DEB0 (AdjustStackSize(1) on state 0, gated
	//  pop(2) on 1/2, DecrementStackSize + release otherwise),
	//  kept as its own body so the method table reads like the
	//  native.
	static void Handler_69F3C0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			thread->AdjustStackSize(1);
			ParkThreadStage(thread);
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

				ParkThreadStage(thread);
				return;
			}

			ParkThreadStage(thread);
			return;
		}

		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Native 0x69CD50 (objdump). Purpose: unregistered hide helper
	//  (parked next to Handler_69CD00; cdecl (thread, ignored)):
	//  disables the four text nodes at params+0x1C/+0x20/+0x24/+0x28
	//  via Helper_62E140 under CommonScriptNode (bailing to the ret
	//  whenever the thread gains a saved callstack ref), zeroes
	//  their opacity property 0x28 (@86A6C0), then sets the
	//  params+0x24 node's text colour from Common params+0x1C8 and
	//  the params+0x1C node's from Common params+0x1EC (@8FCFE0).
	static void Local_69CD50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;

		static const int offsets[4] = {0x1c, 0x20, 0x24, 0x28};
		for (int i = 0; i < 4; ++i)
		{
			int slot = (int)params[offsets[i] / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			if (thread->HasCallStackRef())
				return;
		}

		const float zero = 0.0f;
		for (int i = 0; i < 4; ++i)
		{
			if (Node* const target = ParamNode(node, offsets[i]))
				target->CallPropertySetter(0x28, &zero);
		}

		if (Node* const target24 = ParamNode(node, 0x24))
			((TextBox*)target24)->SetTextColor(CommonColorVec(0x1c8));
		if (Node* const target1c = ParamNode(node, 0x1c))
			((TextBox*)target1c)->SetTextColor(CommonColorVec(0x1ec));
	}

	//  Native 0x69CF30 (objdump). Purpose: unregistered layout
	//  helper (cdecl (thread, ignored), called by State_69DF80):
	//  centres the params+0x24 sprite at {Cache params+0x80*0.5 -
	//  size.x*0.5, Cache params+0x84 - Cache params+0x98 - 90.0}
	//  (GetSpriteSize @5422D0 / SetPos @88D6C0), puts params+0x28 at
	//  its pos + {1,1}, params+0x1C at its pos + {0,-50} and
	//  params+0x20 at the params+0x1C pos + {1,2}.
	static void Local_69CF30(ScriptThread* thread, void*)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		const float cache80 = (CacheScriptNode && CacheScriptNode->m_Parameters)
			? *(const float*)&CacheScriptNode->m_Parameters[0x80 / sizeof(uint32_t)] : 0.0f;
		const float cache84 = (CacheScriptNode && CacheScriptNode->m_Parameters)
			? *(const float*)&CacheScriptNode->m_Parameters[0x84 / sizeof(uint32_t)] : 0.0f;
		const float cache98 = (CacheScriptNode && CacheScriptNode->m_Parameters)
			? *(const float*)&CacheScriptNode->m_Parameters[0x98 / sizeof(uint32_t)] : 0.0f;

		Node* const node24 = ParamNode(node, 0x24);
		if (node24)
		{
			Vector4f size;
			((Sprite*)node24)->GetSpriteSize(size);
			const float x = cache80 * 0.5f - size.x * 0.5f;
			const float y = cache84 - cache98 - 90.0f;
			node24->SetPos(Vector4f(x, y, 0.0f, 0.0f));
		}

		Vector4f pos24;
		if (node24)
			node24->GetPos(pos24);
		if (Node* const node28 = ParamNode(node, 0x28))
			node28->SetPos(Vector4f(pos24.x + 1.0f, pos24.y + 1.0f, pos24.z, 0.0f));

		if (Node* const node1c = ParamNode(node, 0x1c))
		{
			node1c->SetPos(Vector4f(pos24.x, pos24.y - 50.0f, pos24.z, 0.0f));

			Vector4f pos1c;
			node1c->GetPos(pos1c);
			if (Node* const node20 = ParamNode(node, 0x20))
				node20->SetPos(Vector4f(pos1c.x + 1.0f, pos1c.y + 2.0f, pos1c.z, 0.0f));
		}
	}

	//  Purpose: GenericRes scratch pair for Local_69D2E0's
	//  ReturnNew/Delete on the GlobalScriptsArray[108] type
	//  (@87AE70/@87AE10 — HUD_combo_reaction_sign GenericRes copy;
	//  the scratch word itself is never read back in the native
	//  body beyond the alloc/free pairing).
	static void GenericResReturnNew(uint32_t& slot)
	{
		slot = (uint32_t)(uintptr_t)new uint32_t[2]();
	}

	static void GenericResDelete(uint32_t& slot)
	{
		delete[] (uint32_t*)(uintptr_t)slot;
	}

	//  Native 0x69D2E0 (objdump). Purpose: unregistered combo-HUD
	//  initializer (cdecl (thread, outFlag), called by
	//  State_69DF30): ReturnNew a scratch on the GSA[108] type,
	//  seed params (0x18 = 30, +0x34/+0x38 = 0.66, +0x3C = 0,
	//  +0x40/+0x44/+0x48 = 0.5, +0x4C/+0x50 = 0.4, +0x54 = 0, with
	//  journals 5/12/13/14 in native order), FindNode the seven
	//  widget children (Combo_Meter / Total_Score_Bar /
	//  Combo_Reaction_Sign / UniqueMoves_TB(+BG) /
	//  StandardMoves_TB(+BG); journals 0/1/2/6/7/8/9 into params
	//  +0x04/+0x08/+0x0C/+0x1C/+0x20/+0x24/+0x28), then lay out the
	//  standard-moves pair (sprite size {360,50,50}, centred pos
	//  {Cache80*0.5-size.x*0.5+25, Cache84-Cache98-110}, scale
	//  {0.65,0.75,1}, spacing 0.2, property 0x10E = -13, opacity
	//  0x28 = 0, colour Common+0x1C8, align centre, disable under
	//  Common, TriggerScript (0x48,0xD3,{Cache+0x2DC}) on the BG
	//  and copy pos+{1,1}/scale/spacing/0x10E/opacity/colour/
	//  size/align onto it), then the unique-moves pair the same
	//  way from the params+0x24 pos (Unique TB at {x, y-50}, scale
	//  from params+0x34, colour Common+0x1EC, size {348,32};
	//  its BG at +{1,2}), finishing with journals 11/10, params
	//  +0x30 = 0.25, params+0x2C = 3.0 and *outFlag = 1. Every
	//  HasCallStackRef gate bails to the Delete (@87AE10) tail.
	static void Local_69D2E0(ScriptThread* thread, int* outFlag)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;

		uint32_t scratch = 0;
		GenericResReturnNew(scratch);

		auto bail = [&]() -> bool {
			if (thread->HasCallStackRef())
			{
				GenericResDelete(scratch);
				return true;
			}
			return false;
		};
		auto findChild = [&](const char* name, uint32_t journal, int paramOff) -> bool {
			int findArgs[2] = {0, (int)(uintptr_t)name};
			node->FindNode_Impl(findArgs);
			node->_86B4B0(journal);
			params[paramOff / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			return bail();
		};
		auto disableUnderCommon = [&](Node* target) -> bool {
			int slot = (int)(uintptr_t)target;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			return bail();
		};
		auto cacheTrigBuf = [&]() -> uint32_t {
			return ParamWord(CacheScriptNode, 0x2dc);
		};

		node->_86B4B0(5);
		params[0x18 / sizeof(uint32_t)] = 30;
		node->_86B4B0(12);
		*(float*)&params[0x34 / sizeof(uint32_t)] = 0.66f;
		*(float*)&params[0x38 / sizeof(uint32_t)] = 0.66f;
		*(float*)&params[0x3c / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(13);
		*(float*)&params[0x40 / sizeof(uint32_t)] = 0.5f;
		*(float*)&params[0x44 / sizeof(uint32_t)] = 0.5f;
		*(float*)&params[0x48 / sizeof(uint32_t)] = 0.5f;
		node->_86B4B0(14);
		*(float*)&params[0x4c / sizeof(uint32_t)] = 0.4f;
		*(float*)&params[0x50 / sizeof(uint32_t)] = 0.4f;
		*(float*)&params[0x54 / sizeof(uint32_t)] = 0.0f;

		if (findChild("Combo_Meter", 0, 0x04))
			return;
		if (findChild("Total_Score_Bar", 1, 0x08))
			return;
		if (findChild("Combo_Reaction_Sign", 2, 0x0c))
			return;
		if (findChild("UniqueMoves_TB", 6, 0x1c))
			return;
		if (findChild("UniqueMoves_TB_BG", 7, 0x20))
			return;
		if (findChild("StandardMoves_TB", 8, 0x24))
			return;
		if (findChild("StandardMoves_TB_BG", 9, 0x28))
			return;

		Node* const node24 = ParamNode(node, 0x24);
		Node* const node28 = ParamNode(node, 0x28);
		Node* const node1c = ParamNode(node, 0x1c);
		Node* const node20 = ParamNode(node, 0x20);

		if (node24)
		{
			uint32_t buf[1] = {cacheTrigBuf()};
			node24->TriggerScript(0x48, 0xd3, (const uint8_t*)buf);
		}
		if (bail())
			return;

		if (node24)
		{
			((Sprite*)node24)->SetSpriteSize(Vector4f(360.0f, 50.0f, 50.0f, 0.0f));

			const float cache80 = (CacheScriptNode && CacheScriptNode->m_Parameters)
				? *(const float*)&CacheScriptNode->m_Parameters[0x80 / sizeof(uint32_t)] : 0.0f;
			const float cache84 = (CacheScriptNode && CacheScriptNode->m_Parameters)
				? *(const float*)&CacheScriptNode->m_Parameters[0x84 / sizeof(uint32_t)] : 0.0f;
			const float cache98 = (CacheScriptNode && CacheScriptNode->m_Parameters)
				? *(const float*)&CacheScriptNode->m_Parameters[0x98 / sizeof(uint32_t)] : 0.0f;
			Vector4f size;
			((Sprite*)node24)->GetSpriteSize(size);
			const float x = cache80 * 0.5f - size.x * 0.5f + 25.0f;
			const float y = cache84 - cache98 - 110.0f;
			node24->SetPos(Vector4f(x, y, 0.0f, 0.0f));

			const float scaleVec[4] = {0.65f, 0.75f, 1.0f, 0.0f};
			((TextBox*)node24)->SetTextScale(scaleVec);
			((TextBox*)node24)->SetHorizontalSpacing(0.2f);
			const float neg13 = -13.0f;
			node24->CallPropertySetter(0x10e, &neg13);
			const float zero = 0.0f;
			node24->CallPropertySetter(0x28, &zero);
			((TextBox*)node24)->SetTextColor(CommonColorVec(0x1c8));
			((TextBox*)node24)->SetHorizontalAlignment(CENTER);
		}
		if (disableUnderCommon(node24))
			return;

		if (node28)
		{
			uint32_t buf[1] = {cacheTrigBuf()};
			node28->TriggerScript(0x48, 0xd3, (const uint8_t*)buf);
		}
		if (bail())
			return;

		if (node24 && node28)
		{
			Vector4f pos;
			node24->GetPos(pos);
			node28->SetPos(Vector4f(pos.x + 1.0f, pos.y + 1.0f, pos.z, 0.0f));

			Vector4f scale;
			((TextBox*)node24)->GetTextScale(scale);
			scale.a = 0.0f;
			((TextBox*)node28)->SetTextScale((const float*)&scale);

			((TextBox*)node28)->SetHorizontalSpacing(((TextBox*)node24)->GetHorizontalSpacing());

			uint32_t word = 0;
			PollSelf_86A6A0(node24, 0x10e, word);
			if (node28->m_ScriptEntity)
				node28->CallPropertySetter(0x10e, &word);
			PollSelf_86A6A0(node24, 0x28, word);
			if (node28->m_ScriptEntity)
				node28->CallPropertySetter(0x28, &word);

			((TextBox*)node28)->SetTextColor(ColorRGB(0.0f, 0.0f, 0.0f, 0.0f));

			Vector4f size;
			((Sprite*)node24)->GetSpriteSize(size);
			size.a = 0.0f;
			((Sprite*)node28)->SetSpriteSize(size);

			((TextBox*)node28)->SetHorizontalAlignment(((TextBox*)node24)->GetHorizontalAlignment());
		}
		if (disableUnderCommon(node28))
			return;

		if (node1c)
		{
			uint32_t buf[1] = {cacheTrigBuf()};
			node1c->TriggerScript(0x48, 0xd3, (const uint8_t*)buf);
		}
		if (bail())
			return;

		if (node24 && node1c)
		{
			Vector4f pos;
			node24->GetPos(pos);
			node1c->SetPos(Vector4f(pos.x, pos.y - 50.0f, pos.z, 0.0f));

			const Vector4f scaleVec = ParamsVec4(params, 0x34);
			((TextBox*)node1c)->SetTextScale((const float*)&scaleVec);

			const float neg13 = -13.0f;
			node1c->CallPropertySetter(0x10e, &neg13);
			const float zero = 0.0f;
			node1c->CallPropertySetter(0x28, &zero);
			((TextBox*)node1c)->SetTextColor(CommonColorVec(0x1ec));
			((Sprite*)node1c)->SetSpriteSize(Vector4f(348.0f, 32.0f, 0.0f, 0.0f));
			((TextBox*)node1c)->SetHorizontalAlignment(CENTER);
		}
		if (disableUnderCommon(node1c))
			return;

		if (node20)
		{
			uint32_t buf[1] = {cacheTrigBuf()};
			node20->TriggerScript(0x48, 0xd3, (const uint8_t*)buf);
		}
		if (bail())
			return;

		if (node1c && node20)
		{
			Vector4f pos;
			node1c->GetPos(pos);
			node20->SetPos(Vector4f(pos.x + 1.0f, pos.y + 2.0f, pos.z, 0.0f));

			Vector4f scale;
			((TextBox*)node1c)->GetTextScale(scale);
			scale.a = 0.0f;
			((TextBox*)node20)->SetTextScale((const float*)&scale);

			uint32_t word = 0;
			PollSelf_86A6A0(node1c, 0x10e, word);
			if (node20->m_ScriptEntity)
				node20->CallPropertySetter(0x10e, &word);
			PollSelf_86A6A0(node1c, 0x28, word);
			if (node20->m_ScriptEntity)
				node20->CallPropertySetter(0x28, &word);

			((TextBox*)node20)->SetTextColor(ColorRGB(0.0f, 0.0f, 0.0f, 0.0f));

			Vector4f size;
			((Sprite*)node1c)->GetSpriteSize(size);
			size.a = 0.0f;
			((Sprite*)node20)->SetSpriteSize(size);

			((TextBox*)node20)->SetHorizontalAlignment(((TextBox*)node1c)->GetHorizontalAlignment());
		}
		if (disableUnderCommon(node20))
			return;

		node->_86B4B0(11);
		*(float*)&params[0x30 / sizeof(uint32_t)] = 0.25f;
		node->_86B4B0(10);
		*(float*)&params[0x2c / sizeof(uint32_t)] = 3.0f;
		if (outFlag)
			*outFlag = 1;

		GenericResDelete(scratch);
	}

	//  Native 0x69DF30 (objdump). Purpose: paired state for method
	//  0x13A — run Local_69D2E0 (success flag in a local slot,
	//  CurrentScriptNode saved beforehand in edi); on success
	//  install the Handler_69DEB0/Handler_69CD00 pair in phase 0
	//  (@48CE10) against the saved node with GlobalScriptsArray[103]
	//  (@A3B940); tail DecreaseStateMessageCount (@48CD50).
	static void State_69DF30(ScriptThread* thread, void*)
	{
		Node* const savedNode = ScriptThread::CurrentScriptNode;
		int outFlag = 0;
		Local_69D2E0(thread, &outFlag);
		if (outFlag != 0)
			InstallStatePair_48CE10(thread, &Handler_69DEB0, &Handler_69CD00,
			                        savedNode, (Scriptbaked*)GlobalScriptsArray[103]);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69E0C0 (objdump). Purpose: paired state for method
	//  0x341 — Local_69CD50(thread, 0) hide/colour reset, then the
	//  DecreaseStateMessageCount tail (@48CD50 jmp).
	static void State_69E0C0(ScriptThread* thread, void*)
	{
		Local_69CD50(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69DF80 (objdump). Purpose: paired state for method
	//  0x461 — Local_69CF30 layout, then for each of the
	//  params+0x04/+0x08 nodes in order: bail to the tail on a
	//  saved callstack ref, IsSuspended poll (@88E430) stored into
	//  thread local slot 0 (CurrentLocalOffset @A3B760), bail,
	//  clear the node's script-thread suspend bits
	//  ([thr+0x34] &= 0xF3FFFFFF when its m_ScriptData thread
	//  exists), TriggerGlobalScript(0x461) on the node, bail, and
	//  when the stored suspended word is non-zero wake the node's
	//  script thread via @501050.
	static void State_69DF80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;

		Local_69CF30(thread, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		static const int offsets[2] = {0x04, 0x08};
		for (int i = 0; i < 2; ++i)
		{
			Node* const target = ParamNode(node, offsets[i]);
			if (!target)
				continue;

			bool suspended = false;
			target->IsSuspended(&suspended);
			thread->CurrentLocalSlot(0) = suspended ? 1 : 0;

			if (thread->HasCallStackRef())
				break;

			ClearNodeThreadSuspendFlags(target);
			Trig_86A340(target, 0x461, nullptr);

			if (thread->HasCallStackRef())
				break;

			if (thread->CurrentLocalSlot(0) != 0 &&
			    target->m_ScriptData && target->m_ScriptData->m_ScriptThread)
				VmCall_501050(target->m_ScriptData->m_ScriptThread);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69F350 (objdump). Purpose: paired state for method
	//  0x4BB — seed the Handler_69E0E0 fade locals (base =
	//  [[thread+8]+4] + CurrentLocalOffset*4) from params+0x10:
	//  mode 3/5 sets locals[6] = locals[7] = 1, locals[8] = 0,
	//  locals[9] = params+0x30; any other mode sets locals[1] =
	//  locals[2] = 1, locals[3] = 0, locals[4] = params+0x30.
	//  Tail DecreaseStateMessageCount.
	static void State_69F350(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		const uint32_t mode = params[0x10 / sizeof(uint32_t)];
		if (mode == 3 || mode == 5)
		{
			thread->CurrentLocalSlot(6) = 1;
			thread->CurrentLocalSlot(7) = 1;
			thread->CurrentLocalSlot(8) = 0;
			thread->CurrentLocalSlot(9) = (int)params[0x30 / sizeof(uint32_t)];
		}
		else
		{
			thread->CurrentLocalSlot(1) = 1;
			thread->CurrentLocalSlot(2) = 1;
			thread->CurrentLocalSlot(3) = 0;
			thread->CurrentLocalSlot(4) = (int)params[0x30 / sizeof(uint32_t)];
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69F300 (objdump). Purpose: paired state for method
	//  0x4C1 — Local_69CD50(thread, 0); when the thread has no
	//  saved callstack ref, journal 4 on the current node, zero
	//  params+0x14 and install Handler_69E0E0 (phase -1, no state
	//  fn, current node, no global); tail Decrease.
	static void State_69F300(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const params = (node && node->m_Parameters) ? node->m_Parameters : nullptr;

		Local_69CD50(thread, nullptr);

		if (!thread->HasCallStackRef())
		{
			if (node)
				node->_86B4B0(4);
			if (params)
				params[0x14 / sizeof(uint32_t)] = 0;
			InstallStatePair_48CDF0(thread, &Handler_69E0E0, nullptr,
			                        node, nullptr);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69F440 (objdump). Purpose: paired state for method
	//  0x4C2 — TriggerGlobalScript(0x11F) on params+0x04, +0x08 and
	//  +0x0C in order (each gated on no saved callstack ref), then
	//  phase -1 install of Handler_69F3C0/Handler_69CD00 against
	//  the current node with GlobalScriptsArray[103]; tail
	//  Decrease.
	static void State_69F440(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;

		Trig_86A340(ParamNode(node, 0x04), 0x11f, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Trig_86A340(ParamNode(node, 0x08), 0x11f, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Trig_86A340(ParamNode(node, 0x0c), 0x11f, nullptr);
		if (!thread->HasCallStackRef())
			InstallStatePair_48CDF0(thread, &Handler_69F3C0, &Handler_69CD00,
			                        node, (Scriptbaked*)GlobalScriptsArray[103]);

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69FEA0 (objdump). Purpose: paired state for method
	//  0x4C4 — CallPropertySetter(0x862, &args[0]) on params+0x04
	//  (@86A6C0), then TriggerGlobalScript(0x4BC) on the same node;
	//  tail Decrease.
	static void State_69FEA0(ScriptThread* thread, void* args)
	{
		Node* const node = ParamNode(ScriptThread::CurrentScriptNode, 0x04);
		if (node && node->m_ScriptEntity && args)
			node->CallPropertySetter(0x862, args);
		Trig_86A340(node, 0x4bc, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69FEE0 (objdump). Purpose: paired state for method
	//  0x4C5 — TriggerGlobalScript(0x4BD) on params+0x04; tail
	//  Decrease.
	static void State_69FEE0(ScriptThread* thread, void*)
	{
		Trig_86A340(ParamNode(ScriptThread::CurrentScriptNode, 0x04), 0x4bd, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69FF00 (objdump). Purpose: paired state for method
	//  0x348 — poll property 7 on params+0x04 (@869E80) and
	//  AddScriptProperty (@869EA0) 0xB = (args[0] != 0 && args[0]
	//  != poll7), AddScriptProperty 7 = args[0]; poll property 8
	//  and AddScriptProperty 0xC = (args[1] != 0 && args[1] !=
	//  poll8), AddScriptProperty 8 = args[1]
	//  (args = {word0, word1}); then TriggerGlobalScript(0x4BA) on
	//  params+0x08 and, when no saved callstack ref,
	//  TriggerGlobalScript(0x4BE) on params+0x04; tail Decrease.
	static void State_69FF00(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !args)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const target04 = ParamNode(node, 0x04);
		const uint32_t* const argWords = (const uint32_t*)args;

		uint32_t poll7 = 0;
		PollWord_869E80(target04, 7, poll7);
		const uint32_t flagB = (argWords[0] != poll7 && argWords[0] != 0) ? 1 : 0;
		AddProp_869EA0(target04, 0xb, flagB);
		AddProp_869EA0(target04, 7, argWords[0]);

		uint32_t poll8 = 0;
		PollWord_869E80(target04, 8, poll8);
		const uint32_t flagC = (argWords[1] != poll8 && argWords[1] != 0) ? 1 : 0;
		AddProp_869EA0(target04, 0xc, flagC);
		AddProp_869EA0(target04, 8, argWords[1]);

		Trig_86A340(ParamNode(node, 0x08), 0x4ba, nullptr);
		if (!thread->HasCallStackRef())
			Trig_86A340(target04, 0x4be, nullptr);

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x6A0000 (objdump). Purpose: paired state for method
	//  0x342 — AddScriptProperty(0xA, args[0] float bits) on
	//  params+0x04, then TriggerGlobalScript(0x4BF) on the same
	//  node; tail Decrease.
	static void State_6A0000(ScriptThread* thread, void* args)
	{
		Node* const target = ParamNode(ScriptThread::CurrentScriptNode, 0x04);
		if (target && args)
			AddProp_869EA0(target, 0xa, *(const uint32_t*)args);
		Trig_86A340(target, 0x4bf, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x6A0040 (objdump). Purpose: paired state for method
	//  0x4C6 — AddScriptProperty 7 = 0 and 8 = 0 on params+0x04,
	//  poll property 1 on it (@869E80) for a node and SetTextColor
	//  it from Common params+0x1EC (@8FCFE0), poll property 2 for a
	//  node and SetTextColor it white {1,1,1,0}, then
	//  TriggerGlobalScript(0x4BE) on params+0x04; tail Decrease.
	static void State_6A0040(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const target = ParamNode(node, 0x04);
		if (!target)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		AddProp_869EA0(target, 7, 0);
		AddProp_869EA0(target, 8, 0);

		uint32_t pollWord = 0;
		PollWord_869E80(target, 1, pollWord);
		if (Node* const pollNode = (Node*)(uintptr_t)pollWord)
			((TextBox*)pollNode)->SetTextColor(CommonColorVec(0x1ec));

		PollWord_869E80(target, 2, pollWord);
		if (Node* const pollNode = (Node*)(uintptr_t)pollWord)
			((TextBox*)pollNode)->SetTextColor(ColorRGB(1.0f, 1.0f, 1.0f, 0.0f));

		Trig_86A340(target, 0x4be, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x6A0150 (objdump). Purpose: paired state for method
	//  0x4C7 — TriggerGlobalScript(0x495) on params+0x04; tail
	//  Decrease. (Interior entry: its own five-instruction body at
	//  the head of the 0x6A0150..0x6A0260 run.)
	static void State_6A0150(ScriptThread* thread, void*)
	{
		Trig_86A340(ParamNode(ScriptThread::CurrentScriptNode, 0x04), 0x495, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x6A0170 (objdump). Purpose: paired state for method
	//  0x4C8 — TriggerGlobalScript(0x48D) on params+0x04; tail
	//  Decrease.
	static void State_6A0170(ScriptThread* thread, void*)
	{
		Trig_86A340(ParamNode(ScriptThread::CurrentScriptNode, 0x04), 0x48d, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x6A0190 (objdump). Purpose: paired state for method
	//  0x4C9 — TriggerGlobalScript(0x22D) on params+0x04; tail
	//  Decrease.
	static void State_6A0190(ScriptThread* thread, void*)
	{
		Trig_86A340(ParamNode(ScriptThread::CurrentScriptNode, 0x04), 0x22d, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x6A01B0 (objdump). Purpose: paired state for method
	//  0x4CA — TriggerGlobalScript(0x22D) on params+0x08 (the
	//  second word, [esi+8]); tail Decrease.
	static void State_6A01B0(ScriptThread* thread, void*)
	{
		Trig_86A340(ParamNode(ScriptThread::CurrentScriptNode, 0x08), 0x22d, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x6A01D0 (objdump). Purpose: paired state for method
	//  0x4CB — TriggerGlobalScript(0x346) on params+0x0C; when the
	//  thread has no saved callstack ref, walk CacheScriptNode
	//  params+0x268's params+0x14 word: zero -> (0x4B9) on
	//  params+0x08; non-zero -> journal 1 on that node, zero its
	//  params+0x14, then (0x22D) on params+0x08; tail Decrease.
	static void State_6A01D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;

		Trig_86A340(ParamNode(node, 0x0c), 0x346, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* const cacheChild = ParamNode(CacheScriptNode, 0x268);
		const uint32_t word = ParamWord(cacheChild, 0x14);
		if (word == 0)
		{
			Trig_86A340(ParamNode(node, 0x08), 0x4b9, nullptr);
		}
		else
		{
			cacheChild->_86B4B0(1);
			if (cacheChild->m_Parameters)
				cacheChild->m_Parameters[0x14 / sizeof(uint32_t)] = 0;
			Trig_86A340(ParamNode(node, 0x08), 0x22d, nullptr);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x6A0260 (objdump). Purpose: paired state for method
	//  0x302 — TriggerGlobalScript(0x4C0) on params+0x0C; tail
	//  Decrease.
	static void State_6A0260(ScriptThread* thread, void*)
	{
		Trig_86A340(ParamNode(ScriptThread::CurrentScriptNode, 0x0c), 0x4c0, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x6A0280 (objdump). Purpose: paired state for method
	//  0x11E — TriggerGlobalScript(0x11E) on params+0x04, +0x08 and
	//  +0x0C in order (each gated on no saved callstack ref), then
	//  phase -1 install of Handler_69CD00/Handler_69F3C0 against
	//  the current node with GlobalScriptsArray[103]; tail
	//  Decrease.
	static void State_6A0280(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;

		Trig_86A340(ParamNode(node, 0x04), 0x11e, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Trig_86A340(ParamNode(node, 0x08), 0x11e, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Trig_86A340(ParamNode(node, 0x0c), 0x11e, nullptr);
		if (!thread->HasCallStackRef())
			InstallStatePair_48CDF0(thread, &Handler_69CD00, &Handler_69F3C0,
			                        node, (Scriptbaked*)GlobalScriptsArray[103]);

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69F4C0 (objdump). Purpose: paired state for method
	//  0x4C3 — combo text update. args = {word0, count, mode,
	//  flag} (at args+0/+4/+8/+0xC); early-outs to the plain
	//  Decrease tail when count < params+0x18 with mode not 3/5 and
	//  flag == 0. Journals 3, stores mode into params+0x10, then:
	//  modes 0/1/2 — opacity 0 on params+0x24, TriggerScript
	//  (0x46,0xD1,{0,"%i"(count)}) and (0x49,0xD4,{word0}) on it,
	//  colour Common+0x1C8, scale by GetStringWidth (>400:
	//  {0.55,0.65,1}, else {0.65,0.75,1}), copy opacity 0x28 to
	//  params+0x28 with the same triggers and the text scale;
	//  mode 5 — the same on params+0x1C then params+0x20 (scale
	//  from params+0x34, colour Common+0x1D4) plus the chain
	//  triggers below; mode 3 — the same pair (colour
	//  Common+0x1EC, scale by width <=290 params+0x34 / <=350
	//  params+0x40 / else params+0x4C) plus chain triggers.
	//  Chain triggers: TriggerGlobalScript(0x460, {scale.x+0.1,
	//  scale.y, scale.z, 0}) and (0x45F, {params+0x1C node,
	//  word0}) on the Cache params+0x264 node's params+0x40 node.
	//  Tail (@0x69FE4E): params+0x14 == 0 -> phase-0 install of
	//  Handler_69F3C0/Handler_69E0E0 (GSA[103]) + Decrease;
	//  non-zero -> TriggerGlobalScript(0x4BB) on the saved node +
	//  Decrease. HasCallStackRef bails to the plain Decrease tail
	//  after each trigger segment, exactly as native.
	static void State_69F4C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !args)
			return;
		uint32_t* const params = node->m_Parameters;
		const uint32_t* const argWords = (const uint32_t*)args;
		const uint32_t arg0 = argWords[0];
		const int count = (int)argWords[1];
		const uint32_t mode = argWords[2];
		const uint32_t flag = argWords[3];

		if ((int)params[0x18 / sizeof(uint32_t)] > count &&
		    mode != 3 && mode != 5 && flag == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(3);
		params[0x10 / sizeof(uint32_t)] = mode;

		auto triggerD1 = [&](Node* target) {
			if (!target)
				return;
			const uint32_t formatted = FormatInt_485E20(count);
			uint32_t buf[2] = {0, formatted};
			target->TriggerScript(0x46, 0xd1, (const uint8_t*)buf);
			ReleaseFormatted_4014B0(formatted);
		};
		auto triggerD4 = [&](Node* target) {
			if (!target)
				return;
			uint32_t buf[1] = {arg0};
			target->TriggerScript(0x49, 0xd4, (const uint8_t*)buf);
		};
		auto tailDecrease = [&]() {
			thread->DecreaseStateMessageCount();
		};
		auto reinstallTail = [&]() {
			if (params[0x14 / sizeof(uint32_t)] == 0)
			{
				InstallStatePair_48CE10(thread, &Handler_69F3C0, &Handler_69E0E0,
				                        node, (Scriptbaked*)GlobalScriptsArray[103]);
				thread->DecreaseStateMessageCount();
			}
			else
			{
				Trig_86A340(node, 0x4bb, nullptr);
				thread->DecreaseStateMessageCount();
			}
		};
		auto chainTriggers = [&]() -> bool {
			Node* const chainNode = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x40);
			Node* const node1c = ParamNode(node, 0x1c);
			if (!node1c)
				return true;
			Vector4f scale;
			((TextBox*)node1c)->GetTextScale(scale);
			const float vec[4] = {scale.x + 0.1f, scale.y, scale.z, 0.0f};
			Trig_86A340(chainNode, 0x460, (void*)vec);
			if (thread->HasCallStackRef())
				return false;
			uint32_t buf[2] = {(uint32_t)(uintptr_t)node1c, arg0};
			Trig_86A340(chainNode, 0x45f, buf);
			if (thread->HasCallStackRef())
				return false;
			return true;
		};

		if (mode == 0 || mode == 1 || mode == 2)
		{
			Node* const node24 = ParamNode(node, 0x24);
			Node* const node28 = ParamNode(node, 0x28);

			const float zero = 0.0f;
			if (node24 && node24->m_ScriptEntity)
				node24->CallPropertySetter(0x28, &zero);

			triggerD1(node24);
			if (thread->HasCallStackRef())
			{
				tailDecrease();
				return;
			}
			triggerD4(node24);
			if (thread->HasCallStackRef())
			{
				tailDecrease();
				return;
			}

			if (node24)
			{
				((TextBox*)node24)->SetTextColor(CommonColorVec(0x1c8));
				const int width = ((TextBox*)node24)->GetStringWidth();
				static const float scaleWide[4] = {0.55f, 0.65f, 1.0f, 0.0f};
				static const float scaleNarrow[4] = {0.65f, 0.75f, 1.0f, 0.0f};
				((TextBox*)node24)->SetTextScale(width > 400 ? scaleWide : scaleNarrow);
			}

			const float opacity = PollOpacity28(node24);
			Setter28_86A6C0(node28, opacity);

			triggerD1(node28);
			if (thread->HasCallStackRef())
			{
				tailDecrease();
				return;
			}
			triggerD4(node28);
			if (thread->HasCallStackRef())
			{
				tailDecrease();
				return;
			}

			if (node24 && node28)
			{
				Vector4f scale;
				((TextBox*)node24)->GetTextScale(scale);
				scale.a = 0.0f;
				((TextBox*)node28)->SetTextScale((const float*)&scale);
			}

			reinstallTail();
			return;
		}

		if (mode == 5 || mode == 3)
		{
			Node* const node1c = ParamNode(node, 0x1c);
			Node* const node20 = ParamNode(node, 0x20);

			const float zero = 0.0f;
			if (node1c && node1c->m_ScriptEntity)
				node1c->CallPropertySetter(0x28, &zero);

			triggerD1(node1c);
			if (thread->HasCallStackRef())
			{
				tailDecrease();
				return;
			}
			triggerD4(node1c);
			if (thread->HasCallStackRef())
			{
				tailDecrease();
				return;
			}

			if (mode == 5)
			{
				if (node1c)
				{
					const Vector4f scaleVec = ParamsVec4(params, 0x34);
					((TextBox*)node1c)->SetTextScale((const float*)&scaleVec);
					((TextBox*)node1c)->SetTextColor(CommonColorVec(0x1d4));
				}
			}
			else
			{
				if (node1c)
				{
					((TextBox*)node1c)->SetTextColor(CommonColorVec(0x1ec));
					const int width = ((TextBox*)node1c)->GetStringWidth();
					const int srcOff = (width <= 0x122) ? 0x34 : (width <= 0x15e) ? 0x40 : 0x4c;
					const Vector4f scaleVec = ParamsVec4(params, srcOff);
					((TextBox*)node1c)->SetTextScale((const float*)&scaleVec);
				}
			}

			const float opacity = PollOpacity28(node1c);
			Setter28_86A6C0(node20, opacity);

			triggerD1(node20);
			if (thread->HasCallStackRef())
			{
				tailDecrease();
				return;
			}
			triggerD4(node20);
			if (thread->HasCallStackRef())
			{
				tailDecrease();
				return;
			}

			if (node1c && node20)
			{
				Vector4f scale;
				((TextBox*)node1c)->GetTextScale(scale);
				scale.a = 0.0f;
				((TextBox*)node20)->SetTextScale((const float*)&scale);
			}

			if (!chainTriggers())
			{
				tailDecrease();
				return;
			}

			reinstallTail();
			return;
		}

		reinstallTail();
	}

	//  Native 0x69E0E0 (objdump). Purpose: the 13-local fade
	//  handler for methods 0x4BB/0x4C1. Entry: node = current
	//  stack element node, params = node->m_Parameters, locals =
	//  flat stack base + CurrentLocalOffset (recomputed after the
	//  state-0 AdjustStackSize(13)). Jump table @0x69F2A4 over
	//  states 0..21: state 0 adjusts 13, journals 4 + params+0x14
	//  = 1 when the scene word +0x5C != 1, seeds locals from
	//  params+0x10 (3/5: locals 6/7 = 1, local 8 = 0, local 9 =
	//  params+0x30; else locals 1/2 = 1, local 3 = 0, local 4 =
	//  params+0x30), then the scene branch: != 1 runs
	//  Helper_62E110 on params+0x1C/+0x20/+0x24/+0x28 (gates
	//  1/2/3/4); == 1 mode 3/5 runs 62E110 on +0x1C/+0x20 then
	//  62E140 on +0x24/+0x28 (gates 5/6/7/8); == 1 mode 2 runs
	//  62E110 on +0x24/+0x28 then 62E140 on +0x1C/+0x20 (gates
	//  9/10/11/12); == 1 mode 0 runs 62E110 on +0x24/+0x28 then
	//  62E140 on +0x1C/+0x20 (gates 13/14/15/16) — resume states
	//  land on the gate check after their helper. Common tail:
	//  scene == 1 sets opacity 1.0 on all four nodes, installs the
	//  phase -1 self pair and gates pop(21) (-1/other -> stack -13
	//  pop-exit, 1 -> plain return); otherwise the fade tail:
	//  local 7 stage fades params+0x1C by 1 - local9/params+0x30
	//  and copies its polled 0x28 to params+0x20, decrementing
	//  local 9 clamped to params+0x30 until the poll reads 1.0
	//  (then local 7 = 0, local 10 = params+0x2C); local 8 stage
	//  fades by local 9 directly, clamped [0,1], until the poll
	//  reads 0.0 (local 6 = 0); idle stage counts local 10 down
	//  by RealTimePassed to <= 0 (local 11 = params+0x30,
	//  local 8 = 1). Local 2 stage mirrors this on
	//  params+0x24/+0x28 with local 4: opacity blend plus the
	//  unrolled text-colour alpha blend (local 12 = clamp01 of
	//  poll*2 when poll <= 0.5, else clamp01((poll-0.5)*2) with
	//  the Common+0x1C8 floor), ending at poll == 1.0 with the
	//  base colour restored (local 2 = 0, local 5 =
	//  params+0x2C); local 3 stage fades local 4 clamped [0,1]
	//  until poll == 0.0 (local 1 = 0), else local 5 counts down
	//  (local 4 = params+0x30, local 3 = 1). Final stage: locals
	//  6 and 1 both zero -> journal 4, params+0x14 = 0,
	//  Local_69CD50, gate pop(19), phase -1 self install, gate
	//  pop(20) (== 1 plain return, else stack -13 pop-exit);
	//  otherwise state 17 + frame wait (states 17/18 gate
	//  pop(18) back into the fade tail). Gate -1 at any point and
	//  state > 21 drop all 13 stack words and pop the callstack.
	static void Handler_69E0E0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->CurrentCallStackNode()
			? thread->CurrentCallStackNode() : ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const int state = thread->CurrentStackState();

		auto doGate = [&](int index) -> int {
			if (!thread->HasCallStackRef())
				return 0;
			const int result = thread->PopFromStackAndSetCurrent(index);
			if (result == -1)
				return 2;
			if (result == 1)
				return 1;
			return 0;
		};
		auto helper110 = [&](int off) {
			int slot = (int)params[off / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
		};
		auto helper140 = [&](int off) {
			int slot = (int)params[off / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		};
		auto localFloat = [&](int index) -> float& {
			return *(float*)&thread->CurrentLocalSlot(index);
		};

		int gateResult = 0;
		const float gateOne = 1.0f;
		static const int allOffs[4] = {0x1c, 0x20, 0x24, 0x28};

		switch (state)
		{
		case 0:
			thread->AdjustStackSize(13);
			if (SceneWord5C(node) != 1)
			{
				node->_86B4B0(4);
				params[0x14 / sizeof(uint32_t)] = 1;
			}
			if (params[0x10 / sizeof(uint32_t)] == 3 || params[0x10 / sizeof(uint32_t)] == 5)
			{
				thread->CurrentLocalSlot(6) = 1;
				thread->CurrentLocalSlot(7) = 1;
				thread->CurrentLocalSlot(8) = 0;
				thread->CurrentLocalSlot(9) = (int)params[0x30 / sizeof(uint32_t)];
			}
			else
			{
				thread->CurrentLocalSlot(4) = (int)params[0x30 / sizeof(uint32_t)];
				thread->CurrentLocalSlot(1) = 1;
				thread->CurrentLocalSlot(2) = 1;
				thread->CurrentLocalSlot(3) = 0;
			}
			break;

		case 1: goto GATE_A1;
		case 2: goto GATE_A2;
		case 3: goto GATE_A3;
		case 4: goto GATE_A4;
		case 5: goto GATE_B5;
		case 6: goto GATE_B6;
		case 7: goto GATE_B7;
		case 8: goto GATE_B8;
		case 9: goto GATE_D9;
		case 10: goto GATE_D10;
		case 11: goto GATE_D11;
		case 12: goto GATE_D12;
		case 13: goto GATE_C13;
		case 14: goto GATE_C14;
		case 15: goto GATE_C15;
		case 16: goto GATE_C16;
		case 17:
		case 18: goto GATE18;
		case 19: goto GATE19;
		case 20: goto GATE20;
		case 21: goto GATE21;
		default: goto POP_EXIT;
		}

		//  Scene branch selection (state 0 falls here).
		if (SceneWord5C(node) != 1)
			goto BRANCH_A;
		if (params[0x10 / sizeof(uint32_t)] == 3 || params[0x10 / sizeof(uint32_t)] == 5)
			goto BRANCH_B;
		if (params[0x10 / sizeof(uint32_t)] == 2)
			goto BRANCH_D;
		if (params[0x10 / sizeof(uint32_t)] == 0)
			goto BRANCH_C;
		goto COMMON_TAIL;

	BRANCH_A:
		helper110(0x1c);
	GATE_A1:
		gateResult = doGate(1);
		if (gateResult == 2) goto POP_EXIT;
		if (gateResult == 1) goto RET_CLEAN;
		helper110(0x20);
	GATE_A2:
		gateResult = doGate(2);
		if (gateResult == 2) goto POP_EXIT;
		if (gateResult == 1) goto RET_CLEAN;
		helper110(0x24);
	GATE_A3:
		gateResult = doGate(3);
		if (gateResult == 2) goto POP_EXIT;
		if (gateResult == 1) goto RET_CLEAN;
		helper110(0x28);
	GATE_A4:
		if (!thread->HasCallStackRef())
			goto COMMON_TAIL;
		gateResult = doGate(4);
		if (gateResult == 2) goto POP_EXIT;
		if (gateResult == 1) goto RET_CLEAN;
		goto COMMON_TAIL;

	BRANCH_B:
		helper110(0x1c);
	GATE_B5:
		gateResult = doGate(5);
		if (gateResult == 2) goto POP_EXIT;
		if (gateResult == 1) goto RET_CLEAN;
		helper110(0x20);
	GATE_B6:
		gateResult = doGate(6);
		if (gateResult == 2) goto POP_EXIT;
		if (gateResult == 1) goto RET_CLEAN;
		helper140(0x24);
	GATE_B7:
		gateResult = doGate(7);
		if (gateResult == 2) goto POP_EXIT;
		if (gateResult == 1) goto RET_CLEAN;
		helper140(0x28);
	GATE_B8:
		if (!thread->HasCallStackRef())
			goto COMMON_TAIL;
		gateResult = doGate(8);
		if (gateResult == 2) goto POP_EXIT;
		if (gateResult == 1) goto RET_CLEAN;
		goto COMMON_TAIL;

	BRANCH_D:
		helper110(0x24);
	GATE_D9:
		gateResult = doGate(9);
		if (gateResult == 2) goto POP_EXIT;
		if (gateResult == 1) goto RET_CLEAN;
		helper110(0x28);
	GATE_D10:
		gateResult = doGate(10);
		if (gateResult == 2) goto POP_EXIT;
		if (gateResult == 1) goto RET_CLEAN;
		helper140(0x1c);
	GATE_D11:
		gateResult = doGate(11);
		if (gateResult == 2) goto POP_EXIT;
		if (gateResult == 1) goto RET_CLEAN;
		helper140(0x20);
	GATE_D12:
		if (!thread->HasCallStackRef())
			goto COMMON_TAIL;
		gateResult = doGate(12);
		if (gateResult == 2) goto POP_EXIT;
		if (gateResult == 1) goto RET_CLEAN;
		goto COMMON_TAIL;

	BRANCH_C:
		helper110(0x24);
	GATE_C13:
		gateResult = doGate(13);
		if (gateResult == 2) goto POP_EXIT;
		if (gateResult == 1) goto RET_CLEAN;
		helper110(0x28);
	GATE_C14:
		gateResult = doGate(14);
		if (gateResult == 2) goto POP_EXIT;
		if (gateResult == 1) goto RET_CLEAN;
		helper140(0x1c);
	GATE_C15:
		gateResult = doGate(15);
		if (gateResult == 2) goto POP_EXIT;
		if (gateResult == 1) goto RET_CLEAN;
		helper140(0x20);
	GATE_C16:
		if (!thread->HasCallStackRef())
			goto COMMON_TAIL;
		gateResult = doGate(16);
		if (gateResult == 2) goto POP_EXIT;
		if (gateResult == 1) goto RET_CLEAN;
		goto COMMON_TAIL;

	COMMON_TAIL:
		if (SceneWord5C(node) == 1)
		{
			for (int i = 0; i < 4; ++i)
			{
				if (Node* const target = ParamNode(node, allOffs[i]))
					if (target->m_ScriptEntity)
						target->CallPropertySetter(0x28, &gateOne);
			}
			InstallStatePair_48CDF0(thread, &Handler_69E0E0, nullptr, node, nullptr);
		GATE21:
			if (!thread->HasCallStackRef())
				goto POP_EXIT;
			gateResult = doGate(21);
			if (gateResult == 1) goto RET_CLEAN;
			goto POP_EXIT;
		}

	GATE18:
		if (state == 17 || state == 18)
		{
			if (!thread->HasCallStackRef())
				goto TAIL2;
			gateResult = doGate(18);
			if (gateResult == 2) goto POP_EXIT;
			if (gateResult == 1) goto RET_CLEAN;
		}

	TAIL2:
		{
			Node* const node1c = ParamNode(node, 0x1c);
			Node* const node20 = ParamNode(node, 0x20);
			Node* const node24 = ParamNode(node, 0x24);
			Node* const node28 = ParamNode(node, 0x28);
			const float divisor = *(const float*)&params[0x30 / sizeof(uint32_t)];

			if (thread->CurrentLocalSlot(7) != 0)
			{
				const float blend = 1.0f - (localFloat(9) / divisor);
				Setter28_86A6C0(node1c, blend);
				float polled = PollOpacity28(node1c);
				Setter28_86A6C0(node20, polled);

				localFloat(9) = ClampRange(localFloat(9) - Scene::RealTimePassed, divisor);
				polled = PollOpacity28(node1c);
				if (polled == 1.0f)
				{
					thread->CurrentLocalSlot(7) = 0;
					thread->CurrentLocalSlot(10) = (int)params[0x2c / sizeof(uint32_t)];
				}
			}
			else if (thread->CurrentLocalSlot(8) != 0)
			{
				Setter28_86A6C0(node1c, localFloat(9));
				float polled = PollOpacity28(node1c);
				Setter28_86A6C0(node20, polled);

				localFloat(9) = Clamp01(localFloat(9) - Scene::RealTimePassed);
				polled = PollOpacity28(node1c);
				if (polled == 0.0f)
					thread->CurrentLocalSlot(6) = 0;
			}
			else
			{
				localFloat(10) = localFloat(10) - Scene::RealTimePassed;
				if (!(localFloat(10) > 0.0f))
				{
					thread->CurrentLocalSlot(11) = (int)params[0x30 / sizeof(uint32_t)];
					thread->CurrentLocalSlot(8) = 1;
				}
			}

			if (thread->CurrentLocalSlot(2) != 0)
			{
				const float blend = 1.0f - (localFloat(4) / divisor);
				Setter28_86A6C0(node24, blend);
				float polled = PollOpacity28(node24);
				Setter28_86A6C0(node28, polled);

				localFloat(4) = ClampRange(localFloat(4) - Scene::RealTimePassed, divisor);
				polled = PollOpacity28(node24);

				float alpha;
				if (polled > 0.5f)
				{
					const float polledAgain = PollOpacity28(node24);
					alpha = Clamp01((polledAgain - 0.5f) * 2.0f);
					localFloat(12) = alpha;
					const ColorRGB base = CommonColorVec(0x1c8);
					for (int ch = 0; ch < 3; ++ch)
						BaseFloorChannel(node24, localFloat(12), ch, base);
				}
				else
				{
					const float polledAgain = PollOpacity28(node24);
					alpha = Clamp01(polledAgain * 2.0f);
					localFloat(12) = alpha;
					for (int ch = 0; ch < 3; ++ch)
						AddAlphaChannel(node24, localFloat(12), ch);
				}

				polled = PollOpacity28(node24);
				if (polled == 1.0f)
				{
					if (node24)
						((TextBox*)node24)->SetTextColor(CommonColorVec(0x1c8));
					thread->CurrentLocalSlot(2) = 0;
					thread->CurrentLocalSlot(5) = (int)params[0x2c / sizeof(uint32_t)];
				}
			}
			else if (thread->CurrentLocalSlot(3) != 0)
			{
				Setter28_86A6C0(node24, localFloat(4));
				float polled = PollOpacity28(node24);
				Setter28_86A6C0(node28, polled);

				localFloat(4) = Clamp01(localFloat(4) - Scene::RealTimePassed);
				polled = PollOpacity28(node24);
				if (polled == 0.0f)
					thread->CurrentLocalSlot(1) = 0;
			}
			else
			{
				localFloat(5) = localFloat(5) - Scene::RealTimePassed;
				if (!(localFloat(5) > 0.0f))
				{
					thread->CurrentLocalSlot(4) = (int)params[0x30 / sizeof(uint32_t)];
					thread->CurrentLocalSlot(3) = 1;
				}
			}
		}

	FINAL_STAGE:
		if (thread->CurrentLocalSlot(6) == 0 && thread->CurrentLocalSlot(1) == 0)
		{
			node->_86B4B0(4);
			params[0x14 / sizeof(uint32_t)] = 0;
			ScriptThread::CurrentScriptNode = node;
			Local_69CD50(thread, nullptr);

		GATE19:
			gateResult = doGate(19);
			if (gateResult == 2) goto POP_EXIT;
			if (gateResult == 1) goto RET_CLEAN;
			InstallStatePair_48CDF0(thread, &Handler_69E0E0, nullptr, node, nullptr);

		GATE20:
			if (!thread->HasCallStackRef())
				goto POP_EXIT;
			gateResult = doGate(20);
			if (gateResult == 1) goto RET_CLEAN;
			goto POP_EXIT;
		}

		thread->SetCurrentStackState(0x11);
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	POP_EXIT:
		for (int i = 0; i < 13; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
		return;

	RET_CLEAN:
		return;
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_combo_root", "Node", false, true);
		inst->AddMember(0xb3d, nullptr, 0);
		inst->AddMember(0x8ae, nullptr, 0);
		inst->AddMember(0xb41, nullptr, 0);
		inst->AddMember(0x1099, nullptr, 0);
		inst->AddMember(0x109a, nullptr, 0);
		inst->AddMember(0x109b, nullptr, 0);
		inst->AddMember(0x109c, nullptr, 0);
		inst->AddMember(0x109d, nullptr, 0);
		inst->AddMember(0x109e, nullptr, 0);
		inst->AddMember(0x109f, nullptr, 0);
		inst->AddMember(0x882, nullptr, 0);
		inst->AddMember(0x1077, nullptr, 0);
		inst->AddMember(0x10a0, nullptr, 0);
		inst->AddMember(0x10a1, nullptr, 0);
		inst->AddMember(0x10a2, nullptr, 0);
		inst->SetField60(&Handler_69DEB0);
		inst->AddMethod(0x11e, &Handler_69CD00, &State_6A0280);
		inst->AddMethod(0x13a, &Handler_69DEB0, &State_69DF30);
		inst->AddMethod(0x302, &Handler_69F3C0, &State_6A0260);
		inst->AddMethod(0x341, &Handler_69DEB0, &State_69E0C0);
		inst->AddMethod(0x342, &Handler_69F3C0, &State_6A0000);
		inst->AddMethod(0x348, &Handler_69F3C0, &State_69FF00);
		inst->AddMethod(0x461, &Handler_69DEB0, &State_69DF80);
		inst->AddMethod(0x4bb, &Handler_69E0E0, &State_69F350);
		inst->AddMethod(0x4c1, &Handler_69E0E0, &State_69F300);
		inst->AddMethod(0x4c2, &Handler_69F3C0, &State_69F440);
		inst->AddMethod(0x4c3, &Handler_69F3C0, &State_69F4C0);
		inst->AddMethod(0x4c4, &Handler_69F3C0, &State_69FEA0);
		inst->AddMethod(0x4c5, &Handler_69F3C0, &State_69FEE0);
		inst->AddMethod(0x4c6, &Handler_69F3C0, &State_6A0040);
		inst->AddMethod(0x4c7, &Handler_69F3C0, &State_6A0150);
		inst->AddMethod(0x4c8, &Handler_69F3C0, &State_6A0170);
		inst->AddMethod(0x4c9, &Handler_69F3C0, &State_6A0190);
		inst->AddMethod(0x4ca, &Handler_69F3C0, &State_6A01B0);
		inst->AddMethod(0x4cb, &Handler_69F3C0, &State_6A01D0);
		inst->AddLocal(&Handler_69DEB0, tTRUTH);
		inst->AddLocal(&Handler_69CD00, nullptr);
		inst->AddLocal(&Handler_69E0E0, tINTEGER);
		inst->AddLocal(&Handler_69E0E0, tTRUTH);
		inst->AddLocal(&Handler_69E0E0, tTRUTH);
		inst->AddLocal(&Handler_69E0E0, tTRUTH);
		inst->AddLocal(&Handler_69E0E0, tNUMBER);
		inst->AddLocal(&Handler_69E0E0, tNUMBER);
		inst->AddLocal(&Handler_69E0E0, tTRUTH);
		inst->AddLocal(&Handler_69E0E0, tTRUTH);
		inst->AddLocal(&Handler_69E0E0, tTRUTH);
		inst->AddLocal(&Handler_69E0E0, tNUMBER);
		inst->AddLocal(&Handler_69E0E0, tNUMBER);
		inst->AddLocal(&Handler_69E0E0, tNUMBER);
		inst->AddLocal(&Handler_69E0E0, tNUMBER);
		inst->AddLocal(&Handler_69F3C0, tINTEGER);
		inst->CalculateSize();
		return inst;
	};
};

HUD_combo_root::Create();
