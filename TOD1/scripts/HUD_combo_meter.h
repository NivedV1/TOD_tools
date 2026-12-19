//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x69B7E0, Handler_698D00 @0x698D00 (field_60, methods
//    0x161/0x344/0x461/0x4B7), Handler_698E10 @0x698E10 (method 0x11E),
//    Handler_698E60 @0x698E60 (method 0x22D), Handler_69B3F0 @0x69B3F0
//    (methods 0x11F/0x22D/0x343/0x48D/0x495/0x4B8/0x4BC/0x4BD/0x4BE/
//    0x4BF/0x4CF), State_698D70 @0x698D70 (method 0x4B7),
//    State_698DC0 @0x698DC0 (method 0x344), State_69B3D0 @0x69B3D0
//    (method 0x461), State_69B470 @0x69B470 (method 0x343),
//    State_69B560 @0x69B560 (method 0x11F), State_69B5A0 @0x69B5A0
//    (method 0x4B8), State_69B5C0 @0x69B5C0 (method 0x495),
//    State_69B5E0 @0x69B5E0 (method 0x48D), State_69B600 @0x69B600
//    (method 0x4BD), State_69B630 @0x69B630 (method 0x4BC),
//    State_69B660 @0x69B660 (method 0x4BE), State_69B6A0 @0x69B6A0
//    (method 0x4BF), State_69B6C0 @0x69B6C0 (method 0x4CF),
//    State_69B6E0 @0x69B6E0 (method 0x22D), State_69B710 @0x69B710
//    (method 0x161), State_69B780 @0x69B780 (method 0x11E).
//
//  HUD combo meter: the on-screen combo-chain meter widget the combo
//  system drives while a chain is running. Its methods are the widget's
//  staged plumbing — show/hide and per-stage alpha/colour/position
//  refresh driven through the engine's staged-call machinery, plus the
//  flag-set/flag-clear widget primitives and the meter teardown path.
//
//  Stage messages: gated blocks follow the repo idiom — test
//  thread->HasCallStackRef() ([thread+0x3C]), PopFromStackAndSetCurrent(n)
//  and treat -1 as "run the tail", 1 as "return to the caller". The
//  common staged tail is DecreaseStateMessageCount (@0x48CD50).

class HUD_combo_meter : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_combo_meter", "Node", false, true);

		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x1095, nullptr, 0);
		inst->AddMember(0x1096, nullptr, 0);
		inst->AddMember(0x10be, nullptr, 0);
		inst->AddMember(0xcba, nullptr, 0);
		inst->AddMember(0xb3d, nullptr, 0);
		inst->AddMember(0x10bf, nullptr, 0);
		inst->AddMember(0x1098, nullptr, 0);
		inst->AddMember(0x1097, nullptr, 0);
		inst->AddMember(0x862, nullptr, 0);
		inst->AddMember(0x10a5, nullptr, 0);
		inst->AddMember(0x10a3, nullptr, 0);
		inst->AddMember(0x10a4, nullptr, 0);
		inst->AddMember(0x10c0, nullptr, 0);
		inst->AddMember(0x10c1, nullptr, 0);
		inst->AddMember(0x10c2, nullptr, 0);
		inst->AddMember(0x10c3, nullptr, 0);
		inst->AddMember(0x10c4, nullptr, 0);
		inst->AddMember(0x10c5, nullptr, 0);

		inst->SetField60(&Handler_698D00);

		inst->AddMethod(0x11e, &Handler_698E10, &State_69B780);
		inst->AddMethod(0x11f, &Handler_69B3F0, &State_69B560);
		inst->AddMethod(0x161, &Handler_698D00, &State_69B710);
		inst->AddMethod(0x22d, &Handler_69B3F0, &State_69B6E0);
		inst->AddMethod(0x343, &Handler_69B3F0, &State_69B470);
		inst->AddMethod(0x344, &Handler_698D00, &State_698DC0);
		inst->AddMethod(0x461, &Handler_698D00, &State_69B3D0);
		inst->AddMethod(0x48d, &Handler_69B3F0, &State_69B5E0);
		inst->AddMethod(0x495, &Handler_69B3F0, &State_69B5C0);
		inst->AddMethod(0x4b7, &Handler_698D00, &State_698D70);
		inst->AddMethod(0x4b8, &Handler_69B3F0, &State_69B5A0);
		inst->AddMethod(0x4bc, &Handler_69B3F0, &State_69B630);
		inst->AddMethod(0x4bd, &Handler_69B3F0, &State_69B600);
		inst->AddMethod(0x4be, &Handler_69B3F0, &State_69B660);
		inst->AddMethod(0x4bf, &Handler_69B3F0, &State_69B6A0);
		inst->AddMethod(0x4cf, &Handler_69B3F0, &State_69B6C0);

		inst->AddLocal(&Handler_698D00, nullptr);
		inst->AddLocal(&Handler_698E10, nullptr);
		inst->AddLocal(&Handler_69B3F0, tINTEGER);
		inst->AddLocal(&Handler_698E60, nullptr);

		inst->CalculateSize();

		return inst;
	}

	//  Purpose: staged-pop gate (per-file copy of the HUD_countdown
	//  helper). When the thread has a saved callstack ref, pop `words`
	//  from the script stack: -1 releases the tail (DecrementStackSize
	//  + PopFromCallstack), 1 resumes the caller. Returns true only
	//  when the gated body should run now.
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

	//  Purpose: staged tail (per-file copy of the HUD_countdown
	//  helper). Park the thread without touching the callstack —
	//  GetSceneTime, SetCurrentStackState(1), flip the thread flag
	//  word to sleeping (clear bit 25, set bit 24), read the scene
	//  time when bit 25 was clear and set the sleep deadline to -1.
	//  The native inlines exactly this in the state-0 branch of
	//  Handler_698D00 / Handler_698E10.
	static void ParkThreadStage(ScriptThread* thread)
	{
		thread->GetSceneTime();
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Native 0x698D00 (objdump). Purpose: field_60 default handler,
	//  shared by methods 0x161/0x344/0x461/0x4B7. State 0 parks the
	//  stage (ParkThreadStage); states 1/2 gate pop(2) — -1 releases,
	//  1 resumes the caller, otherwise the gate parks the tail; any
	//  other state releases the callstack.
	static void Handler_698D00(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			ParkThreadStage(thread);
			return;
		}

		if (state == 1 || state == 2)
		{
			if (!GatePop(thread, 2))
				return;

			ParkThreadStage(thread);
			return;
		}

		//  State > 2 (native 0x698D64): release.
		thread->PopFromCallstack();
	}

	//  Native 0x698E10 (objdump). Purpose: handler for method 0x11E —
	//  the meter's idle tick. State 0 marks the stage consumed
	//  (SetCurrentStackState(1)) then puts the thread to sleep for one
	//  real-time frame (SetSleepTime(-1.0f), the 0xBF800000 push).
	//  States 1/2 gate pop(2); other states release.
	static void Handler_698E10(ScriptThread* thread)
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

			ParkThreadStage(thread);
			return;
		}

		//  State > 2 (native 0x698E43): release.
		thread->PopFromCallstack();
	}

	//  Native 0x698E60 (objdump). Purpose: handler for method 0x22D —
	//  the meter's staged alpha refresh on the current script node's
	//  widget chain. State 0 runs the @0x86A2B0 TriggerScript (script
	//  0x4C, param 0xFF) on the node at CurrentScriptNode->[0x1C];
	//  state 1 gates pop(1), then runs the @0x86A340 TriggerGlobalScript
	//  (script 0xF9) on the node at [0x20]; state 2 gates pop(2). Any
	//  failure releases the callstack.
	static void Handler_698E60(ScriptThread* thread)
	{
		//  Native: edi = [node + 0x18] (the script-entity holder read
		//  off the current stack element's node, [esi+0x40] -> field_0
		//  -> +0x18); state 0 = TriggerScript(edi->[0x1C], 0x4C, 0xFF)
		//  via 0x86A2B0; state 1 gated pop(1) then TriggerGlobalScript
		//  (edi->[0x20], 0xF9) via 0x86A340; state 2 gated pop(2).
		Node* const edi = (Node*)(uintptr_t)ScriptThread::CurrentScriptNode->m_Parameters[0x18 / sizeof(uint32_t)];
		if (!edi)
			return;

		const int state = thread->CurrentStackState();

		if (state == 0)
			((Node*)(uintptr_t)edi->m_Parameters[0x1C / sizeof(uint32_t)])
				->TriggerScript(0x4C, 0xFF, nullptr);

		if (state == 0 || state == 1)
		{
			if (!GatePop(thread, 1))
				return;

			((Node*)(uintptr_t)edi->m_Parameters[0x20 / sizeof(uint32_t)])
				->TriggerGlobalScript(0xF9, nullptr);
		}

		if (!GatePop(thread, 2))
			return;

		//  Native 0x698ED9: release.
		thread->PopFromCallstack();
	}

	//  Purpose: native @0x62E180 pair-flag helper (per-file copy of
	//  the HUD_countdown helper): when pair[0] (a node handle) is
	//  non-null, SetFlags((flags & 0xFFF) | pair[1]).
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

	//  Native 0x69B3F0 (objdump). Purpose: per-class shared handler
	//  for methods 0x11F/0x22D/0x343/0x48D/0x495/0x4B8/0x4BC/0x4BD/
	//  0x4BE/0x4BF/0x4CF. State 0 claims one extra stack word for the
	//  staged call (AdjustStackSize(1)); states 1/2 gate pop(2);
	//  other states release.
	static void Handler_69B3F0(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			thread->AdjustStackSize(1);
			return;
		}

		if (state == 1 || state == 2)
		{
			if (!GatePop(thread, 2))
				return;

			ParkThreadStage(thread);
			return;
		}

		//  State > 2 (native 0x69B46x release branch): release.
		thread->PopFromCallstack();
	}

	//  Native 0x698D70 (objdump). Purpose: method 0x4B7 state — build
	//  the flag pair {word at node->[0x18]->[0xC], 4} from the current
	//  script node's chain entry and switch it ON via the native
	//  0x62E180 helper, with CurrentScriptNode swapped to
	//  CommonScriptNode for the call (the native does not restore it);
	//  tail is DecreaseStateMessageCount (@0x48CD50).
	static void State_698D70(ScriptThread* thread)
	{
		Node* const holder = ScriptThread::CurrentScriptNode;
		if (!holder)
			return;

		Node* const entry = (Node*)(uintptr_t)holder->m_Parameters[0x18 / sizeof(uint32_t)];
		if (!entry)
			return;

		uint32_t pair[2] = { entry->m_Parameters[0x0C / sizeof(uint32_t)], 0x4 };

		ScriptThread::CurrentScriptNode = CommonScriptNode;

		Helper_62E180(thread, pair);

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x698DC0 (objdump). Purpose: method 0x344 state — the
	//  native 0x62E1B0 counterpart of State_698D70: build the same
	//  flag pair {word at node->[0x18]->[0xC], 4} and switch it OFF,
	//  again with CurrentScriptNode swapped to CommonScriptNode for
	//  the call (not restored); tail is DecreaseStateMessageCount.
	static void State_698DC0(ScriptThread* thread)
	{
		Node* const holder = ScriptThread::CurrentScriptNode;
		if (!holder)
			return;

		Node* const entry = (Node*)(uintptr_t)holder->m_Parameters[0x18 / sizeof(uint32_t)];
		if (!entry)
			return;

		uint32_t pair[2] = { entry->m_Parameters[0x0C / sizeof(uint32_t)], 0x4 };

		ScriptThread::CurrentScriptNode = CommonScriptNode;

		Helper_62E1B0(thread, pair);

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69B3D0 (objdump). Purpose: method 0x461 state — kick
	//  the one-shot meter reset walker (Local_69AC50) with no argument,
	//  then DecreaseStateMessageCount.
	static void State_69B3D0(ScriptThread* thread)
	{
		Local_69AC50(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69B470 (objdump). Purpose: method 0x343 state — the
	//  meter's per-frame position/alpha refresh on the widget chain
	//  rooted at CurrentScriptNode->[0x18]. Sequence, each gated on
	//  thread->HasCallStackRef() being clear ([esi+0x3C] == 0):
	//  1. Local_699D60(thread, &vec) with a zeroed local vec3.
	//  2. TriggerScript(0x4D, 0x100, nullptr) on the node at
	//     CurrentScriptNode->[0x1C].
	//  3. Walk the cached chain CacheScriptNode->[0x18]->[0x268]->
	//     [0x18]->[0x10]; bail to the tail when null.
	//  4. CallPropertySetter(0x28, &one) on the [0x1C] node with the
	//     constant float 1.0 read from 0x9B33EC.
	//  5. TriggerScript(0x4C, 0xFF, nullptr) on the [0x1C] node.
	//  6. TriggerScript(0x4F, 0x102, &out) with the float pointer the
	//     Local_699D60 walker wrote into the local vec.
	//  7. TriggerScript(0x4E, 0x101, &one) with the same 1.0 constant.
	//  Tail: DecreaseStateMessageCount.
	static void State_69B470(ScriptThread* thread)
	{
		Node* const chain = ScriptThread::CurrentScriptNode
			? (Node*)(uintptr_t)ScriptThread::CurrentScriptNode->m_Parameters[0x18 / sizeof(uint32_t)]
			: nullptr;
		if (!chain)
			return;

		float vec[3] = { 0.0f, 0.0f, 0.0f };
		float* out = nullptr;

		Local_699D60(thread, vec);

		if (!thread->HasCallStackRef())
		{
			Node* const widget = (Node*)(uintptr_t)chain->m_Parameters[0x1C / sizeof(uint32_t)];

			widget->TriggerScript(0x4D, 0x100, nullptr);

			if (thread->HasCallStackRef())
				return;

			Node* const cached = CacheScriptNode
				? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x18 / sizeof(uint32_t)]
				: nullptr;
			Node* const inner = cached && cached->m_Parameters[0x268 / sizeof(uint32_t)]
				? (Node*)(uintptr_t)cached->m_Parameters[0x268 / sizeof(uint32_t)]
				: nullptr;
			Node* const target = inner && inner->m_Parameters[0x18 / sizeof(uint32_t)]
				? (Node*)(uintptr_t)inner->m_Parameters[0x18 / sizeof(uint32_t)]
				: nullptr;
			if (!target || !target->m_Parameters[0x10 / sizeof(uint32_t)])
				return;

			const float one = 1.0f;
			widget->CallPropertySetter(0x28, &one);
			widget->TriggerScript(0x4C, 0xFF, nullptr);

			if (thread->HasCallStackRef())
				return;

			const float value = out ? *out : 0.0f;
			widget->TriggerScript(0x4F, 0x102, (const uint8_t*)&value);
			widget->TriggerScript(0x4E, 0x101, (const uint8_t*)&one);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69B560 (objdump). Purpose: method 0x11F state — kick
	//  Local_6999B0 (colour/alpha refresh) with no argument and, when
	//  the thread has no saved callstack ref, register the staged
	//  pair (Handler_69B3F0 / Handler_698E10) against the current
	//  script node via StoreMethodInformation (@0x48CDF0) with the
	//  Scriptbaked* slot at 0xA3BA5C. Tail: DecreaseStateMessageCount.
	static void State_69B560(ScriptThread* thread)
	{
		Node* const saved = ScriptThread::CurrentScriptNode;

		Local_6999B0(thread, nullptr);

		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_69B3F0, 0, &Handler_698E10,
			                               saved, (Scriptbaked*)GlobalScriptsArray[174]);

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69B5A0 (objdump). Purpose: method 0x4B8 state — kick
	//  Local_699CD0 (visibility toggle) with no argument; tail is
	//  DecreaseStateMessageCount.
	static void State_69B5A0(ScriptThread* thread)
	{
		Local_699CD0(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69B5C0 (objdump). Purpose: method 0x495 state — kick
	//  Local_699B20 (fade walker) with no argument; tail is
	//  DecreaseStateMessageCount.
	static void State_69B5C0(ScriptThread* thread)
	{
		Local_699B20(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69B5E0 (objdump). Purpose: method 0x48D state — kick
	//  Local_6999B0 (colour/alpha refresh) with no argument; tail is
	//  DecreaseStateMessageCount.
	static void State_69B5E0(ScriptThread* thread)
	{
		Local_6999B0(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69B600 (objdump). Purpose: method 0x4BD state — kick
	//  Local_698EF0 (step walker) with a zero-initialized local argument
	//  slot; tail is DecreaseStateMessageCount.
	static void State_69B600(ScriptThread* thread)
	{
		uint32_t arg = 0;
		Local_698EF0(thread, &arg);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69B630 (objdump). Purpose: method 0x4BC state — same
	//  as State_69B600 but with the local argument slot pre-set to 1.
	static void State_69B630(ScriptThread* thread)
	{
		uint32_t arg = 1;
		Local_698EF0(thread, &arg);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69B660 (objdump). Purpose: method 0x4BE state — kick
	//  Local_698F70 (chain walker) with no argument, restore
	//  CurrentScriptNode from the saved value, and when the thread has
	//  no saved callstack ref kick Local_699870 (property-list walker)
	//  as the follow-up step. Tail: DecreaseStateMessageCount.
	static void State_69B660(ScriptThread* thread)
	{
		Node* const saved = ScriptThread::CurrentScriptNode;

		Local_698F70(thread, nullptr);

		if (!thread->HasCallStackRef())
		{
			ScriptThread::CurrentScriptNode = saved;
			Local_699870(thread, nullptr);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69B6A0 (objdump). Purpose: method 0x4BF state — kick
	//  Local_699930 (alpha poll) with no argument; tail is
	//  DecreaseStateMessageCount.
	static void State_69B6A0(ScriptThread* thread)
	{
		Local_699930(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69B6C0 (objdump). Purpose: method 0x4CF state — zero
	//  one integer local: base pointer from the thread's current stack
	//  element (+8 -> +4), index from the CurrentLocalOffset global
	//  (@0xA3B760). Tail: DecreaseStateMessageCount.
	static void State_69B6C0(ScriptThread* thread)
	{
		//  Native addresses the flat stack as [[thread+8]+4]
		//  [CurrentLocalOffset + index]; with the local base in the
		//  index this is exactly local slot 0 (CurrentLocalSlot()).
		thread->CurrentLocalSlot() = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69B6E0 (objdump). Purpose: method 0x22D state —
	//  register the staged alpha-refresh pair (Handler_69B3F0 /
	//  Handler_698E60) against the current script node via
	//  StoreMethodInformation (@0x48CE10) with the Scriptbaked* slot
	//  at 0xA3BA5C. Tail: DecreaseStateMessageCount.
	static void State_69B6E0(ScriptThread* thread)
	{
		thread->StoreMethodInformation(&Handler_69B3F0, 0, &Handler_698E60,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[174]);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69B710 (objdump). Purpose: method 0x161 state — kick
	//  Local_699FE0 (layout walker) with a local node slot, and when
	//  it produced a node, hand that slot to Local_699D60 (restoring
	//  CurrentScriptNode from the saved value first, step flag 1) and,
	//  when the thread has no saved callstack ref, register the staged
	//  pair (Handler_698D00 / Handler_69B3F0) against the current
	//  script node via StoreMethodInformation (@0x48CE10). Tail:
	//  DecreaseStateMessageCount.
	static void State_69B710(ScriptThread* thread)
	{
		Node* const saved = ScriptThread::CurrentScriptNode;

		Node* local = nullptr;
		Local_699FE0(thread, &local);

		if (local)
		{
			ScriptThread::CurrentScriptNode = saved;
			Local_699D60(thread, &local, 1);

			if (!thread->HasCallStackRef())
				thread->StoreMethodInformation(&Handler_698D00, 0, &Handler_69B3F0,
				                               saved, (Scriptbaked*)GlobalScriptsArray[174]);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x69B780 (objdump). Purpose: method 0x11E state — walk
	//  the cached chain CacheScriptNode->[0x18]->[0x268]->[0x18]->
	//  [0x10]; when the widget handle is live, kick Local_699B20 (fade
	//  walker) with no argument and, when the thread has no saved
	//  callstack ref, register the staged pair (Handler_69B3F0 /
	//  Handler_698E10) against the current script node via
	//  StoreMethodInformation (@0x48CDF0). Tail:
	//  DecreaseStateMessageCount.
	static void State_69B780(ScriptThread* thread)
	{
		Node* const saved = ScriptThread::CurrentScriptNode;

		Node* const cached = CacheScriptNode
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x18 / sizeof(uint32_t)]
			: nullptr;
		Node* const inner = cached && cached->m_Parameters[0x268 / sizeof(uint32_t)]
			? (Node*)(uintptr_t)cached->m_Parameters[0x268 / sizeof(uint32_t)]
			: nullptr;
		Node* const target = inner && inner->m_Parameters[0x18 / sizeof(uint32_t)]
			? (Node*)(uintptr_t)inner->m_Parameters[0x18 / sizeof(uint32_t)]
			: nullptr;
		Node* const widget = target && target->m_Parameters[0x10 / sizeof(uint32_t)]
			? (Node*)(uintptr_t)target->m_Parameters[0x10 / sizeof(uint32_t)]
			: nullptr;

		if (widget)
		{
			Local_699B20(thread, nullptr);

			if (thread->HasCallStackRef())
				return;
		}

		thread->StoreMethodInformation(&Handler_69B3F0, 0, &Handler_698E10,
		                               saved, (Scriptbaked*)GlobalScriptsArray[174]);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: native @0x69AC50 (engine meter reset/relayout walker).
	//  Sizes the 0xC meter from the Cache 0x264 chain's 0x2C sprite, then
	//  re-lays out the 0x10 and 0x14 widgets for the small (count < 100)
	//  and large layouts, mirrors the computed position onto the 0xC node
	//  and finally refreshes it through Local_699D60(1). Receivers taken
	//  from the assembly; values follow the decompiler's locals.
	static void Local_69AC50(ScriptThread* thread, void* arg)
	{
		(void)arg;
		Node* const owner = ScriptThread::CurrentScriptNode;
		if (!owner || !owner->m_Parameters)
			return;
		uint32_t* const params = owner->m_Parameters;
		Node* const n0c = (Node*)(uintptr_t)params[0xc / sizeof(uint32_t)];
		Node* const n10 = (Node*)(uintptr_t)params[0x10 / sizeof(uint32_t)];
		Node* const n14 = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];

		float l60 = 0, l5c = 0, l58 = 0, l54 = 0, l50 = 0, l4c = 0, l48 = 0;
		float l44 = 0, l40 = 0, l3c = 0, l38 = 0, l34 = 0, l30 = 0, l2c = 0, l28 = 0;
		float l24 = 0, l20 = 0, l1c = 0, l18 = 0, l14 = 0, l10 = 0, lc = 0, l8 = 0, l4 = 0;

		uint32_t node8 = 0;
		Node* const n2C = (CacheScriptNode && CacheScriptNode->m_Parameters)
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x2c / sizeof(uint32_t)] : nullptr;
		if (n2C)
			n2C->GetScriptEntityPropertyValue(8, (uint8_t*)&node8);
		if (const Sprite* const sp = (Sprite*)(uintptr_t)node8)
		{
			Vector4f size;
			sp->GetSpriteSize(size);
			l40 = size.x;
			l3c = size.y;
			l38 = size.z;
		}
		l30 = l40 * 0.5f - 12.0f;
		l34 = 0;
		l2c = 16.0f;
		l28 = 0.0f;
		l24 = 0;
		{
			const Vector4f size = { l30, l2c, l28, l24 };
			if (Sprite* const sp = (Sprite*)n10)
				sp->SetSpriteSize(size);
		}

		if ((int)params[0x24 / sizeof(uint32_t)] < 100)
		{
			l10 = 0.66f;
			lc = 0.66f;
			l8 = 0.0f;
			l4 = 0;
			{
				const Vector4f scale = { l10, lc, l8, l4 }; //  @0x9BF294
				if (TextBox* const t = (TextBox*)n10)
					t->SetTextScale((const float*)&scale);
			}
			l58 = *(const float*)&params[0x4c / sizeof(uint32_t)];
			l54 = *(const float*)&params[0x50 / sizeof(uint32_t)];
			l50 = *(const float*)&params[0x54 / sizeof(uint32_t)];
			l4 = 0;
			l10 = l58;
			lc = l54;
			l8 = l50;
			{
				const Vector4f target = { l10, lc, l8, l4 };
				if (n10)
					n10->SetPos(target);
			}
			{
				Vector4f q;
				if (n14)
					n14->GetPos(q);
				l4c = q.x;
				l48 = q.y;
				l44 = q.z;
			}
			{
				Vector4f q;
				if (n10)
					n10->GetPos(q);
				l54 = q.x;
				l50 = q.y;
				l4c = q.z;
			}
			if (const Sprite* const sp = (Sprite*)n10)
			{
				Vector4f sz;
				sp->GetSpriteSize(sz);
				l40 = l54 + sz.x + 3.0f;
				l3c = l50 + 4.0f;
			}
			l28 = l4c;
			l24 = 0;
			l38 = l4c;
			l34 = 0;
			l8 = l4c;
			l4 = 0;
			l30 = l40;
			l2c = l3c;
			l10 = l40;
			lc = l3c;
			{
				const Vector4f v = { l10, lc, l8, l4 };
				if (n14)
					n14->SetPos(v);
			}
			{
				Vector4f q;
				if (n0c)
					n0c->GetPos(q);
				l4c = q.x;
				l48 = q.y;
				l44 = q.z;
			}
			{
				Vector4f q;
				if (n14)
					n14->GetPos(q);
				l54 = q.x;
				l50 = q.y;
				l4c = q.z;
			}
			if (const Sprite* const sp = (Sprite*)n14)
			{
				Vector4f sz;
				sp->GetSpriteSize(sz);
				l40 = l54 + sz.x + 3.0f;
				l3c = l50 - 1.0f;
			}
			l28 = l4c;
			l38 = l4c;
			l34 = 0;
			l30 = l40;
			l2c = l3c;
			l10 = l40;
			lc = l3c;
		}
		else
		{
			l30 = 0.5f;
			l2c = 0.5f;
			l28 = 0.0f;
			l24 = 0;
			{
				const Vector4f scale = { l30, l2c, l28, l24 }; //  @0x9B37C8
				if (TextBox* const t = (TextBox*)n10)
					t->SetTextScale((const float*)&scale);
			}
			l58 = *(const float*)&params[0x58 / sizeof(uint32_t)];
			l54 = *(const float*)&params[0x5c / sizeof(uint32_t)];
			l50 = *(const float*)&params[0x60 / sizeof(uint32_t)];
			l24 = 0;
			l30 = l58;
			l2c = l54;
			l28 = l50;
			{
				const Vector4f target = { l30, l2c, l28, l24 };
				if (n10)
					n10->SetPos(target);
			}
			{
				Vector4f q;
				if (n10)
					n10->GetPos(q);
				l48 = q.y;
				l44 = q.z;
			}
			{
				Vector4f q;
				if (n10)
					n10->GetPos(q);
				l40 = q.x;
				l3c = q.y;
				l38 = q.z;
			}
			{
				Vector4f sz;
				if (const Sprite* const sp = (Sprite*)n10)
					sp->GetSpriteSize(sz);
				l30 = sz.x;
				l2c = sz.y;
				l28 = sz.z;
			}
			l24 = 0;
			l14 = 0;
			l58 = l30 + l40 + 3.0f;
			l54 = l48;
			l50 = l44;
			lc = l48;
			l8 = l44;
			l4 = 0;
			l4c = l58;
			l20 = l30;
			l1c = l2c;
			l18 = l28;
			l10 = l58;
			{
				const Vector4f v = { l10, lc, l8, l4 };
				if (n14)
					n14->SetPos(v);
			}
			{
				Vector4f q;
				if (n14)
					n14->GetPos(q);
				l48 = q.y;
				l44 = q.z;
			}
			{
				Vector4f q;
				if (n14)
					n14->GetPos(q);
				l40 = q.x;
				l3c = q.y;
				l38 = q.z;
			}
			{
				Vector4f sz;
				if (const Sprite* const sp = (Sprite*)n14)
					sp->GetSpriteSize(sz);
				l30 = sz.x;
				l2c = sz.y;
				l28 = sz.z;
			}
			l20 = l40;
			l1c = l3c;
			l18 = l28;
			l58 = l30 + l40 + 3.0f;
			l54 = l48;
			l50 = l44;
			lc = l48;
			l4c = l58;
			l10 = l58;
		}

		l4 = 0;
		l24 = 0;
		l8 = l44;
		{
			const Vector4f v = { l10, lc, l8, l4 };
			if (n0c)
				n0c->SetPos(v);
		}

		uint32_t refresh = 1;
		Local_699D60(thread, &refresh);
	}

	//  Purpose: native @0x62E110 flag helper (per-file copy of the
	//  HUD_countdown helper): bail when Common params[0x88] is set or
	//  the target is null, else SetFlags((flags & 0xFFE)) on it.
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

	//  Purpose: native @0x62E140 flag helper (per-file copy of the
	//  HUD_countdown helper): bail when the target equals
	//  CurrentScriptNode params+0x84, params+0x88 is set or the target
	//  is null, else SetFlags((flags & 0xFFE) | 1) on it. Callers set
	//  CurrentScriptNode = CommonScriptNode first, as native.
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

	//  Purpose: Common-node colour at a byte offset (r/g/b floats,
	//  alpha 0), shared by the meter walkers (@8FCFE0 consumers).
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

	//  Purpose: native @0x699D60 (engine position refresh). Reads the
	//  meter widget's sprite position through @483620, offsets it by the
	//  Cache 0x264 chain's 0x2C words and writes it back through
	//  SetPos (@88D6C0); then mirrors the Cache 0x268 chain's +0x24 word
	//  into the widget's +0x104 and its 0x44 node's +0x80.
	static void Local_699D60(ScriptThread* thread, void* arg, int step = 0)
	{
		(void)thread;
		(void)step;
		Node* const owner = ScriptThread::CurrentScriptNode;
		if (!owner || !owner->m_Parameters)
			return;
		uint32_t* const params = owner->m_Parameters;

		if (arg && *(const uint32_t*)arg != 0)
		{
			Node* const chain = (CacheScriptNode && CacheScriptNode->m_Parameters)
				? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x264 / sizeof(uint32_t)] : nullptr;
			Node* const target = (chain && chain->m_Parameters)
				? (Node*)(uintptr_t)chain->m_Parameters[0x2c / sizeof(uint32_t)] : nullptr;

			uint32_t node8 = 0;
			if (target)
				target->GetScriptEntityPropertyValue(8, (uint8_t*)&node8);
			Vector4f firstPos;
			if (node8)
				((Node*)(uintptr_t)node8)->GetPos(firstPos);

			uint32_t word3 = 0;
			if (target)
				target->GetScriptEntityPropertyValue(3, (uint8_t*)&word3);
			uint32_t node8b = 0;
			if (target)
				target->GetScriptEntityPropertyValue(8, (uint8_t*)&node8b);
			Vector4f secondPos;
			if (node8b)
				((Node*)(uintptr_t)node8b)->GetPos(secondPos);
			uint32_t word4 = 0;
			if (target)
				target->GetScriptEntityPropertyValue(4, (uint8_t*)&word4);

			Vector4f targetPos;
			targetPos.x = (firstPos.x + *(const float*)&word3) - 1.0f;
			targetPos.y = (secondPos.y + *(const float*)&word4) - 1.0f;
			targetPos.z = 5.0f; //  @0x9BBEC8
			targetPos.a = 0.0f;
			if (Node* const own1c = (Node*)(uintptr_t)params[0x1c / sizeof(uint32_t)])
				own1c->SetPos(targetPos);

			Vector4f refreshed;
			if (Node* const own1c = (Node*)(uintptr_t)params[0x1c / sizeof(uint32_t)])
				own1c->GetPos(refreshed);
			if (Node* const own20 = (Node*)(uintptr_t)params[0x20 / sizeof(uint32_t)])
				own20->SetPos(refreshed);
		}

		//  Mirror the Cache 0x268 chain's +0x24 word into the 0x1C node's
		//  +0x104 word and into +0x80 of the node its +0x44 field points
		//  to (raw offsets, as native).
		MirrorCache268Word((Node*)(uintptr_t)params[0x1c / sizeof(uint32_t)]);
	}

	//  NOTE: not fully decoded (native @0x6999B0). Engine walker that
	//  refreshes the meter widget's colour/alpha from the Common
	//  script node's parameter chain.
	static void Local_6999B0(ScriptThread* thread, void* arg)
	{
		(void)arg;
		Node* const owner = ScriptThread::CurrentScriptNode;
		if (!owner || !owner->m_Parameters)
			return;
		uint32_t* const params = owner->m_Parameters;

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, (int*)&params[0xc / sizeof(uint32_t)]);
		if (thread->HasCallStackRef())
			return;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, (int*)&params[0x10 / sizeof(uint32_t)]);
		if (thread->HasCallStackRef())
			return;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, (int*)&params[0x14 / sizeof(uint32_t)]);
		if (thread->HasCallStackRef())
			return;

		if (Node* const n = (Node*)(uintptr_t)params[0xc / sizeof(uint32_t)])
			((TextBox*)n)->SetTextColor(CommonColorVec(0x1ec));
		if (Node* const n = (Node*)(uintptr_t)params[0x10 / sizeof(uint32_t)])
			((TextBox*)n)->SetTextColor(ColorRGB(1.0f, 1.0f, 1.0f, 0.0f));
		if (Node* const n = (Node*)(uintptr_t)params[0x10 / sizeof(uint32_t)])
		{
			ColorRGB color;
			((TextBox*)n)->GetTextColor(color);
			if (Node* const target = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)])
				((TextBox*)target)->SetTextColor(color);
		}
	}

	//  NOTE: not fully decoded (native @0x699CD0). Engine walker that
	//  toggles the meter's on-screen visibility from the cached node's
	//  fade factor (+0x44).
	static void Local_699CD0(ScriptThread* thread, void* arg)
	{
		(void)arg;
		Node* const owner = ScriptThread::CurrentScriptNode;
		if (!owner || !owner->m_Parameters)
			return;
		uint32_t* const params = owner->m_Parameters;
		Node* const n0c = (Node*)(uintptr_t)params[0xc / sizeof(uint32_t)];

		const float fade = *(const float*)&params[0x44 / sizeof(uint32_t)];
		const float scale[4] = { fade, 0.0f, 0.0f, 0.0f };
		if (TextBox* const t = (TextBox*)n0c)
		{
			t->SetTextScale(scale);
			float one = 1.0f; //  @0x9B33EC
			t->CallPropertySetter(0x28, &one);
		}

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, (int*)&params[0xc / sizeof(uint32_t)]);
	}

	//  NOTE: not fully decoded (native @0x699B20). Engine fade walker:
	//  reads the constant at 0x9B33EC (1.0f) and drives the widget
	//  alpha toward it through the property-set thunks.
	static void Local_699B20(ScriptThread* thread, void* arg)
	{
		(void)arg;
		Node* const owner = ScriptThread::CurrentScriptNode;
		if (!owner || !owner->m_Parameters)
			return;
		uint32_t* const params = owner->m_Parameters;
		Node* const n0c = (Node*)(uintptr_t)params[0xc / sizeof(uint32_t)];
		Node* const n10 = (Node*)(uintptr_t)params[0x10 / sizeof(uint32_t)];
		Node* const n14 = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];

		float one = 1.0f; //  @0x9B33EC
		if (n0c)
			n0c->CallPropertySetter(0x28, &one);
		if (n10)
		{
			n10->CallPropertySetter(0x28, &one);
			float polled = 0.0f;
			n10->GetScriptEntityPropertyValue(0x28, (uint8_t*)&polled);
			if (n14)
				n14->CallPropertySetter(0x28, &polled);
		}

		if (TextBox* const t = (TextBox*)n0c)
			t->SetTextColor(CommonColorVec(0x1ec));
		if (TextBox* const t = (TextBox*)n10)
			t->SetTextColor(ColorRGB(1.0f, 1.0f, 1.0f, 0.0f));
		if (TextBox* const t = (TextBox*)n10)
		{
			ColorRGB color;
			t->GetTextColor(color);
			if (TextBox* const target = (TextBox*)n14)
				target->SetTextColor(color);
		}

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, (int*)&params[0xc / sizeof(uint32_t)]);
		if (thread->HasCallStackRef())
			return;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, (int*)&params[0x10 / sizeof(uint32_t)]);
		if (thread->HasCallStackRef())
			return;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, (int*)&params[0x14 / sizeof(uint32_t)]);
	}

	//  Purpose: native @0x698EF0 (engine step walker), used by methods
	//  0x4BD/0x4BC to advance the meter's staged refresh by one chain
	//  link (argument slot holds the step flag).
	//  Purpose: mirror the Cache 0x268 chain's +0x24 word into the given
	//  node's +0x104 word and into +0x80 of the node its +0x44 field
	//  points to (raw offsets, as in the native meter walkers).
	static void MirrorCache268Word(Node* x)
	{
		if (!x)
			return;
		const uint32_t y = *(const uint32_t*)((char*)x + 0x44);
		const uint32_t z = y ? *(const uint32_t*)(uintptr_t)(y + 0x34) : 0;
		Node* const cache268 = (CacheScriptNode && CacheScriptNode->m_Parameters)
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x268 / sizeof(uint32_t)] : nullptr;
		const uint32_t value = (cache268 && cache268->m_Parameters)
			? cache268->m_Parameters[0x24 / sizeof(uint32_t)] : 0;
		*(uint32_t*)((char*)x + 0x104) = value;
		if (z)
			*(uint32_t*)(uintptr_t)(z + 0x80) = value;
	}

	//  Purpose: native @0x698EF0 (engine step walker). Writes the boolean
	//  step flag into property 0x2D of the widget's 0x1C node, then
	//  mirrors the Cache 0x268 word through MirrorCache268Word.
	static void Local_698EF0(ScriptThread* thread, void* arg)
	{
		(void)thread;
		Node* const owner = ScriptThread::CurrentScriptNode;
		if (!owner || !owner->m_Parameters)
			return;
		uint32_t* const params = owner->m_Parameters;
		uint32_t value = (arg && *(const uint32_t*)arg != 0) ? 1u : 0u;
		Node* const n1c = (Node*)(uintptr_t)params[0x1c / sizeof(uint32_t)];
		if (n1c)
			n1c->CallPropertySetter(0x2d, &value);
		MirrorCache268Word(n1c);
	}

	//  NOTE: not fully decoded (native @0x698F70). Engine chain walker:
	//  reads an IntegerType-typed value off the cached node's property
	//  table (+0x24) and walks the widget chain.
	//  Purpose: native @0x698F70 (engine meter layout refresh). Writes the
	//  widget's +0x24 count as text into the 0x10 text box, sizes the 0xC
	//  box from the 0x2C chain's sprite, then lays out the 0x10 and 0x14
	//  widgets (position, sprite size, text scale) for the small
	//  (count < 100) and large layouts, finishes with SetPos on the 0xC
	//  node and sends 0x460 when the +0x34 word is set. Receivers resolved
	//  from the assembly (polls/positions on params+0xC/0x10/0x14).
	static void Local_698F70(ScriptThread* thread, void* arg)
	{
		(void)thread;
		(void)arg;
		Node* const owner = ScriptThread::CurrentScriptNode;
		if (!owner || !owner->m_Parameters)
			return;
		uint32_t* const params = owner->m_Parameters;
		Node* const n0c = (Node*)(uintptr_t)params[0xc / sizeof(uint32_t)];
		Node* const n10 = (Node*)(uintptr_t)params[0x10 / sizeof(uint32_t)];
		Node* const n14 = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
		const float p50 = *(const float*)&params[0x50 / sizeof(uint32_t)];
		const float p54 = *(const float*)&params[0x54 / sizeof(uint32_t)];

		float l60 = 0, l5c = 0, l58 = 0, l54 = 0, l50 = 0, l4c = 0, l48 = 0;
		float l44 = 0, l40 = 0, l3c = 0, l38 = 0, l34 = 0, l30 = 0, l2c = 0, l28 = 0;
		float l24 = 0, l20 = 0, l1c = 0, l18 = 0, l14 = 0, l10 = 0, lc = 0, l8 = 0, l4 = 0;

		{
			const uint32_t formatted = FormatInt_485E20((int)params[0x24 / sizeof(uint32_t)]);
			if (TextBox* const t = (TextBox*)n10)
				t->SetText((const char*)(uintptr_t)formatted);
			ReleaseFormatted_4014B0(formatted);
		}

		uint32_t node8 = 0;
		Node* const n2C = (CacheScriptNode && CacheScriptNode->m_Parameters)
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x2c / sizeof(uint32_t)] : nullptr;
		if (n2C)
			n2C->GetScriptEntityPropertyValue(8, (uint8_t*)&node8);
		if (const Sprite* const sp = (Sprite*)(uintptr_t)node8)
		{
			Vector4f size;
			sp->GetSpriteSize(size);
			l44 = size.x;
			l40 = size.y;
			l3c = size.z;
		}
		if (Sprite* const sp = (Sprite*)n10)
		{
			const Vector4f size = { l44 * 0.5f - 12.0f, 16.0f, 0.0f, 0.0f };
			sp->SetSpriteSize(size);
		}

		if ((int)params[0x24 / sizeof(uint32_t)] < 100)
		{
			Vector4f pos;
			if (n10)
				n10->GetPos(pos);
			l44 = pos.x;
			l54 = *(const float*)&params[0x4c / sizeof(uint32_t)];
			l40 = pos.y;
			l3c = pos.z;
			l50 = p50;
			l4c = p54;
			l48 = 0;
			l28 = 0;
			l38 = 0;
			l34 = l44;
			l30 = l40;
			l2c = l3c;
			if (l44 == l54 && l40 == l50 && l3c == l4c)
				goto L_6997CB;

			{
				const Vector4f scale = { 0.66f, 0.66f, 0.0f, 0.0f }; //  @0x9BF294
				if (TextBox* const t = (TextBox*)n10)
					t->SetTextScale((const float*)&scale);
			}
			{
				const Vector4f target = { *(const float*)&params[0x4c / sizeof(uint32_t)], p50, p54, 0.0f };
				if (n10)
					n10->SetPos(target);
			}
			{
				Vector4f q;
				if (n10)
					n10->GetPos(q);
				l54 = q.x;
				l50 = q.y;
				l4c = q.z;
			}
			if (const Sprite* const sp = (Sprite*)n10)
			{
				Vector4f sz;
				sp->GetSpriteSize(sz);
				l44 = l54 + sz.x + 3.0f;
				l40 = l50 + 4.0f;
			}
			l2c = l4c;
			l28 = 0;
			l3c = l4c;
			l38 = 0;
			lc = l4c;
			l8 = 0;
			l34 = l44;
			l30 = l40;
			l14 = l44;
			l10 = l40;
			{
				const Vector4f v = { l14, l10, lc, l8 };
				if (n14)
					n14->SetPos(v);
			}
			{
				Vector4f q;
				if (n14)
					n14->GetPos(q);
				l54 = q.x;
				l50 = q.y;
				l4c = q.z;
			}
			if (const Sprite* const sp = (Sprite*)n14)
			{
				Vector4f sz;
				sp->GetSpriteSize(sz);
				l44 = l54 + sz.x + 3.0f;
				l40 = l50 - 1.0f;
			}
			l2c = l4c;
			l3c = l4c;
			l38 = 0;
			l34 = l44;
			l30 = l40;
			l14 = l44;
			l10 = l40;
		}
		else
		{
			{
				const Vector4f scale = { 0.5f, 0.5f, 0.0f, 0.0f }; //  @0x9B37C8
				if (TextBox* const t = (TextBox*)n10)
					t->SetTextScale((const float*)&scale);
			}
			{
				l60 = *(const float*)&params[0x58 / sizeof(uint32_t)];
				l5c = *(const float*)&params[0x5c / sizeof(uint32_t)];
				l58 = *(const float*)&params[0x60 / sizeof(uint32_t)];
				l28 = 0;
				l34 = l60;
				l30 = l5c;
				l2c = l58;
				const Vector4f target = { l34, l30, l2c, l28 };
				if (n10)
					n10->SetPos(target);
			}
			{
				Vector4f q;
				if (n14)
					n14->GetPos(q);
				l50 = q.y;
				l4c = q.z;
			}
			if (const Sprite* const sp = (Sprite*)n10)
			{
				Vector4f sz;
				sp->GetSpriteSize(sz);
				l44 = sz.x;
				l40 = sz.y;
				l3c = sz.z;
			}
			{
				Vector4f q;
				if (n10)
					n10->GetPos(q);
				l34 = q.x;
				l30 = q.y;
				l2c = q.z;
			}
			l28 = 0;
			l18 = 0;
			l60 = l34 + l44 + 3.0f;
			l5c = l50;
			l58 = l4c;
			l10 = l50;
			lc = l4c;
			l8 = 0;
			l54 = l60;
			l24 = l34;
			l20 = l30;
			l1c = l2c;
			l14 = l60;
			{
				const Vector4f v = { l14, l10, lc, l8 };
				if (n14)
					n14->SetPos(v);
			}
			{
				Vector4f q;
				if (n0c)
					n0c->GetPos(q);
				l50 = q.y;
				l4c = q.z;
			}
			{
				Vector4f q;
				if (n14)
					n14->GetPos(q);
				l44 = q.x;
				l40 = q.y;
				l3c = q.z;
			}
			if (const Sprite* const sp = (Sprite*)n14)
			{
				Vector4f sz;
				sp->GetSpriteSize(sz);
				l34 = sz.x;
				l30 = sz.y;
				l2c = sz.z;
			}
			l20 = l40;
			l24 = l44;
			l60 = l34 + l44 + 3.0f;
			l1c = l3c;
			l18 = 0;
			l5c = l50;
			l58 = l4c;
			l10 = l50;
			l54 = l60;
			l14 = l60;
		}

		l8 = 0;
		l28 = 0;
		lc = l4c;
		{
			const Vector4f v = { l14, l10, lc, l8 };
			if (n0c)
				n0c->SetPos(v);
		}

	L_6997CB:
		if (params[0x34 / sizeof(uint32_t)] != 0)
		{
			uint32_t trig[5] =
			{
				params[0x10 / sizeof(uint32_t)],
				0,
				0x3d4ccccd, //  0.05f @0x9B3BE8
				0,
				0
			};
			if ((int)params[0x24 / sizeof(uint32_t)] < 100)
			{
				trig[3] = params[0x3c / sizeof(uint32_t)];
				trig[4] = params[0x40 / sizeof(uint32_t)];
			}
			else
			{
				trig[3] = params[0x44 / sizeof(uint32_t)];
				trig[4] = params[0x48 / sizeof(uint32_t)];
			}
			Node* const chain = (CacheScriptNode && CacheScriptNode->m_Parameters)
				? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x264 / sizeof(uint32_t)] : nullptr;
			Node* const target = (chain && chain->m_Parameters)
				? (Node*)(uintptr_t)chain->m_Parameters[0x40 / sizeof(uint32_t)] : nullptr;
			if (target)
				target->TriggerGlobalScript(0x460, trig);
		}
	}

	//  Purpose: format an integer with the native "%i" formatter
	//  (@485E20, HUD_combo_root copy). Returns an owned char[] copy.
	static uint32_t FormatInt_485E20(int value)
	{
		char tmp[32] = {};
		std::snprintf(tmp, sizeof(tmp), "%i", value);
		char* const copy = new char[std::strlen(tmp) + 1];
		std::strcpy(copy, tmp);
		return (uint32_t)(uintptr_t)copy;
	}

	//  Purpose: release a FormatInt_485E20 owned string (native
	//  @4014B0 / @4778D0 delete model, HUD_combo_root copy).
	static void ReleaseFormatted_4014B0(uint32_t word)
	{
		if (word)
			delete[] (char*)(uintptr_t)word;
	}

	//  Purpose: native @0x699870 (engine meter text refresh). Writes the
	//  widget's +0x28 count as text into its 0xC text box (@8FD8F0,
	//  formatted through @485E20, or the empty string at 0x9B3356 when
	//  the count is not positive); when the widget's +0x38 word is set it
	//  sends script 0x460 with {0xC word, 0, 0.05f, +0x44, +0x48} to the
	//  Cache 0x264 chain's 0x40 node.
	static void Local_699870(ScriptThread* thread, void* arg)
	{
		(void)thread;
		(void)arg;
		Node* const owner = ScriptThread::CurrentScriptNode;
		if (!owner || !owner->m_Parameters)
			return;
		uint32_t* const params = owner->m_Parameters;
		Node* const n0c = (Node*)(uintptr_t)params[0xc / sizeof(uint32_t)];

		if (TextBox* const t = (TextBox*)n0c)
		{
			if ((int)params[0x28 / sizeof(uint32_t)] > 0)
			{
				const uint32_t formatted = FormatInt_485E20((int)params[0x28 / sizeof(uint32_t)]);
				t->SetText((const char*)(uintptr_t)formatted);
				ReleaseFormatted_4014B0(formatted);
			}
			else
				t->SetText("");
		}

		if (params[0x38 / sizeof(uint32_t)] != 0)
		{
			uint32_t args[5] =
			{
				params[0xc / sizeof(uint32_t)],
				0,
				0x3d4ccccd, //  0.05f @0x9B3BE8
				params[0x44 / sizeof(uint32_t)],
				params[0x48 / sizeof(uint32_t)]
			};
			Node* const rcvr = (CacheScriptNode && CacheScriptNode->m_Parameters)
				? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x264 / sizeof(uint32_t)]
				: nullptr;
			Node* const target = (rcvr && rcvr->m_Parameters)
				? (Node*)(uintptr_t)rcvr->m_Parameters[0x40 / sizeof(uint32_t)]
				: nullptr;
			if (target)
				target->TriggerGlobalScript(0x460, args);
		}
	}

	//  NOTE: not fully decoded (native @0x699930). Engine walker that
	//  reads the widget's current alpha (property 0x28) through the
	//  GetScriptEntityPropertyValue getter and stores it back into the
	//  local slot.
	static void Local_699930(ScriptThread* thread, void* arg)
	{
		(void)thread;
		(void)arg;
		Node* const owner = ScriptThread::CurrentScriptNode;
		if (!owner || !owner->m_Parameters)
			return;
		uint32_t* const params = owner->m_Parameters;
		Node* const n0c = (Node*)(uintptr_t)params[0xc / sizeof(uint32_t)];

		float polled = 0.0f;
		if (n0c)
			n0c->GetScriptEntityPropertyValue(0x28, (uint8_t*)&polled);
		const float stored = *(const float*)&params[0x30 / sizeof(uint32_t)];
		if (stored <= polled && polled != stored && n0c)
			n0c->CallPropertySetter(0x28, &params[0x30 / sizeof(uint32_t)]);
		if (Node* const n = (Node*)(uintptr_t)params[0x10 / sizeof(uint32_t)])
			n->CallPropertySetter(0x28, &params[0x30 / sizeof(uint32_t)]);
		if (Node* const n = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)])
			n->CallPropertySetter(0x28, &params[0x30 / sizeof(uint32_t)]);
	}

	//  Purpose: native @0x699FE0 (HUD combo-meter widget setup). Resolves
	//  the meter's text boxes and sub-widgets from the current node's
	//  parameter tree and the Cache 0x264 chain, sizes and places them
	//  (sprite size, text scale/colour/alignment) and stores the resolved
	//  handles back into the parameters; finally runs Local_6999B0 and
	//  reports 1. Every nested call receiver is taken from the assembly.
	static void Local_699FE0(ScriptThread* thread, void* arg)
	{
		Node* const saved = ScriptThread::CurrentScriptNode;
		if (!thread || !saved || !saved->m_Parameters || !arg)
			return;
		uint32_t* const params = saved->m_Parameters;
		uint32_t* const out = (uint32_t*)arg;
		Node* const n0c = (Node*)(uintptr_t)params[0xc / sizeof(uint32_t)];
		Node* const n10 = (Node*)(uintptr_t)params[0x10 / sizeof(uint32_t)];
		Node* const n14 = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
		Node* const n2C = (CacheScriptNode && CacheScriptNode->m_Parameters)
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x2c / sizeof(uint32_t)] : nullptr;

		//  The native reuses stack slots for floats and node pointers, so
		//  shared slots stay uint32_t words and are reinterpreted on read.
		auto F = [](const uint32_t w) { float f; std::memcpy(&f, &w, 4); return f; };
		auto B = [](const float f) { uint32_t w; std::memcpy(&w, &f, 4); return w; };
		auto N = [](const uint32_t w) { return (Node*)(uintptr_t)w; };
		auto W = [](const Node* p) { return (uint32_t)(uintptr_t)p; };
		auto poll = [](Node* n, const int id, uint32_t& word)
		{
			word = 0;
			if (n)
				n->GetScriptEntityPropertyValue(id, (uint8_t*)&word);
		};
		auto findChild = [](Node* n, const char* name) -> Node*
		{
			return n ? n->FindNode(name) : nullptr;
		};

		uint32_t l58[4] = { 0, 0, 0, 0 };
		uint32_t l4c = 0, l48 = 0, l44 = 0, l3c = 0;
		float l40 = 0, l38 = 0, l34 = 0, l30 = 0, l2c = 0, l28 = 0, l24 = 0;
		float l20 = 0, l1c = 0, l18 = 0, l14 = 0, l10 = 0, lc = 0, l8 = 0, l4 = 0;

		saved->_86B4B0(0xd);
		*(uint32_t*)((char*)params + 0x3c) = 0x3f28f5c3u; //  0.66f
		saved->_86B4B0(0xe);
		*(uint32_t*)((char*)params + 0x40) = 0x3f400000u; //  0.75f
		saved->_86B4B0(0xf);
		*(uint32_t*)((char*)params + 0x44) = 0x3f000000u; //  0.5f
		saved->_86B4B0(0x10);
		*(uint32_t*)((char*)params + 0x48) = 0x3f400000u; //  0.75f

		l58[2] = W(saved->FindNode("CurrentScore_TB"));
		saved->_86B4B0(1);
		*(uint32_t*)((char*)params + 0xc) = l58[2];
		if (thread->HasCallStackRef())
			return;
		if (l58[2] == 0) { *out = 0; return; }

		l58[2] = W(saved->FindNode("CurrentMultiplier_TB"));
		saved->_86B4B0(2);
		*(uint32_t*)((char*)params + 0x10) = l58[2];
		if (thread->HasCallStackRef())
			return;
		if (l58[2] == 0) { *out = 0; return; }

		l58[2] = W(saved->FindNode("CurrentMultiplier_X_TB"));
		saved->_86B4B0(3);
		*(uint32_t*)((char*)params + 0x14) = l58[2];
		if (thread->HasCallStackRef())
			return;
		if (l58[2] == 0) { *out = 0; return; }

		poll(n2C, 8, l58[0]);
		if (const Sprite* const sp = (Sprite*)N(l58[0]))
		{
			Vector4f size;
			sp->GetSpriteSize(size);
			l40 = size.x;
			l3c = B(size.y);
			l38 = size.z;
		}
		l20 = l40 * 0.5f - 12.0f;
		l34 = 0;
		l1c = 16.0f;
		l18 = 0.0f;
		l14 = 0;
		{
			const Vector4f size = { l20, l1c, l18, l14 };
			if (Sprite* const sp = (Sprite*)n10)
				sp->SetSpriteSize(size);
		}

		poll(n2C, 8, l58[0]);
		if (Node* const n8 = N(l58[0]))
		{
			Vector4f p;
			n8->GetPos(p);
			l40 = p.x;
			l3c = B(p.y);
			l38 = p.z;
		}
		if (const Sprite* const sp = (Sprite*)n10)
		{
			Vector4f sz;
			sp->GetSpriteSize(sz);
			l58[2] = B(l40 + 10.0f);
			l4c = B(F(l3c) - (sz.y + 10.0f));
		}
		l48 = B(l38);
		l44 = 0;
		l18 = l38;
		l14 = 0;
		l28 = l38;
		l24 = 0;
		l30 = F(l58[2]);
		l2c = F(l4c);
		l20 = F(l58[2]);
		l1c = F(l4c);
		{
			const Vector4f v = { l30, l2c, l28, l24 };
			if (n10)
				n10->SetPos(v);
		}
		if (n10)
		{
			Vector4f p;
			n10->GetPos(p);
			l58[2] = B(p.x);
			l4c = B(p.y);
			l48 = B(p.z);
		}
		saved->_86B4B0(0x11);
		*(uint32_t*)((char*)params + 0x4c) = l58[2];
		*(uint32_t*)((char*)params + 0x50) = l4c;
		*(uint32_t*)((char*)params + 0x54) = l48;
		saved->_86B4B0(0x12);
		l2c = F(*(const uint32_t*)((char*)params + 0x50));
		l28 = F(*(const uint32_t*)((char*)params + 0x54));
		l30 = F(*(const uint32_t*)((char*)params + 0x4c)) + 10.0f;
		l24 = 0;
		*(uint32_t*)((char*)params + 0x58) = B(l30);
		*(uint32_t*)((char*)params + 0x5c) = B(l2c);
		*(uint32_t*)((char*)params + 0x60) = B(l28);
		l14 = 0;
		l20 = l30;
		l1c = l2c;
		l18 = l28;
		if (TextBox* const t = (TextBox*)n10)
			t->SetHorizontalAlignment((eHorizontalAlign)1);
		l20 = 1.0f;
		l1c = 1.0f;
		l18 = 1.0f;
		l14 = 0;
		if (TextBox* const t = (TextBox*)n10)
			t->SetTextColor(ColorRGB(l20, l1c, l18, l14));
		l20 = F(*(const uint32_t*)((char*)params + 0x3c));
		l18 = 0.0f;
		l14 = 0;
		l1c = l20;
		if (TextBox* const t = (TextBox*)n10)
		{
			const float scale[4] = { l20, l1c, l18, l14 };
			t->SetTextScale(scale);
		}
		l58[1] = B(1.0f);
		if (n10)
			n10->CallPropertySetter(0x28, &l58[1]);
		l20 = 16.0f;
		l1c = 16.0f;
		l18 = 0.0f;
		l14 = 0;
		if (Sprite* const sp = (Sprite*)n14)
		{
			const Vector4f size = { l20, l1c, l18, l14 };
			sp->SetSpriteSize(size);
		}
		if (n10)
		{
			Vector4f p;
			n10->GetPos(p);
			l40 = p.x;
			l3c = B(p.y);
			l38 = p.z;
		}
		if (const Sprite* const sp = (Sprite*)n10)
		{
			Vector4f sz;
			sp->GetSpriteSize(sz);
			l30 = l40 + sz.x + 3.0f;
			l2c = F(l3c) + 4.0f;
		}
		l18 = l38;
		l14 = 0;
		l28 = l38;
		l24 = 0;
		l8 = l38;
		l4 = 0;
		l20 = l30;
		l1c = l2c;
		l10 = l30;
		lc = l2c;
		{
			const Vector4f v = { l10, lc, l8, l4 };
			if (n14)
				n14->SetPos(v);
		}
		if (n14)
		{
			Vector4f p;
			n14->GetPos(p);
			l20 = p.x;
			l1c = p.y;
			l18 = p.z;
			l14 = 0;
		}
		*(uint32_t*)((char*)params + 0x5c) = B(l1c);
		l58[2] = *(const uint32_t*)((char*)params + 0x58);
		l4 = 0;
		l4c = *(const uint32_t*)((char*)params + 0x5c);
		l48 = *(const uint32_t*)((char*)params + 0x60);
		l10 = l20;
		lc = l1c;
		l8 = l18;
		saved->_86B4B0(0x12);
		*(uint32_t*)((char*)params + 0x58) = l58[2];
		*(uint32_t*)((char*)params + 0x5c) = l4c;
		*(uint32_t*)((char*)params + 0x60) = l48;
		if (TextBox* const t = (TextBox*)n14)
			t->SetHorizontalAlignment((eHorizontalAlign)2);
		if (TextBox* const t = (TextBox*)n14)
			t->SetText("x"); //  @0x9B3370
		{
			ColorRGB color;
			if (TextBox* const t = (TextBox*)n10)
				t->GetTextColor(color);
			l10 = color.r;
			lc = color.g;
			l8 = color.b;
			l4 = 0;
		}
		if (TextBox* const t = (TextBox*)n14)
			t->SetTextColor(ColorRGB(l10, lc, l8, l4));
		l10 = F(*(const uint32_t*)((char*)params + 0x44));
		l8 = 0.0f;
		l4 = 0;
		lc = l10;
		if (TextBox* const t = (TextBox*)n14)
		{
			const float scale[4] = { l10, lc, l8, l4 };
			t->SetTextScale(scale);
		}
		l58[1] = B(1.0f);
		if (n14)
			n14->CallPropertySetter(0x28, &l58[1]);
		if (const Sprite* const sp = (Sprite*)n14)
		{
			Vector4f sz;
			sp->GetSpriteSize(sz);
			l2c = sz.y;
			l28 = sz.z;
			l30 = sz.x + 112.0f;
		}
		l14 = 0;
		l24 = 0;
		l4 = 0;
		l20 = l30;
		l1c = l2c;
		l18 = l28;
		l10 = l30;
		lc = l2c;
		l8 = l28;
		if (Sprite* const sp = (Sprite*)n0c)
		{
			const Vector4f size = { l10, lc, l8, l4 };
			sp->SetSpriteSize(size);
		}
		if (n14)
		{
			Vector4f p;
			n14->GetPos(p);
			l40 = p.x;
			l3c = B(p.y);
			l38 = p.z;
		}
		if (const Sprite* const sp = (Sprite*)n14)
		{
			Vector4f sz;
			sp->GetSpriteSize(sz);
			l30 = l40 + sz.x + 3.0f;
			l2c = F(l3c) - 1.0f;
		}
		l18 = l38;
		l14 = 0;
		l28 = l38;
		l24 = 0;
		l8 = l38;
		l4 = 0;
		l20 = l30;
		l1c = l2c;
		l10 = l30;
		lc = l2c;
		{
			const Vector4f v = { l10, lc, l8, l4 };
			if (n0c)
				n0c->SetPos(v);
		}
		if (TextBox* const t = (TextBox*)n0c)
			t->SetHorizontalAlignment((eHorizontalAlign)0);
		{
			Node* const common = CommonScriptNode;
			uint32_t* const cp = (common && common->m_Parameters) ? common->m_Parameters : nullptr;
			l58[2] = cp ? cp[0x1ec / sizeof(uint32_t)] : 0;
			l4c = cp ? cp[0x1f0 / sizeof(uint32_t)] : 0;
			l48 = cp ? cp[0x1f4 / sizeof(uint32_t)] : 0;
		}
		l4 = 0;
		l10 = F(l58[2]);
		lc = F(l4c);
		l8 = F(l48);
		if (TextBox* const t = (TextBox*)n0c)
			t->SetTextColor(ColorRGB(l10, lc, l8, l4));
		l10 = F(*(const uint32_t*)((char*)params + 0x44));
		l8 = 0.0f;
		l4 = 0;
		lc = l10;
		if (TextBox* const t = (TextBox*)n0c)
		{
			const float scale[4] = { l10, lc, l8, l4 };
			t->SetTextScale(scale);
		}
		l58[1] = B(1.0f);
		if (n0c)
			n0c->CallPropertySetter(0x28, &l58[1]);

		saved->_86B4B0(7);
		*(uint32_t*)((char*)params + 0x24) = 0;
		saved->_86B4B0(8);
		*(uint32_t*)((char*)params + 0x28) = 0;

		auto findCommon = [](const char* name) -> Node*
		{
			Node* const root = (CommonScriptNode && CommonScriptNode->m_Parameters)
				? (Node*)(uintptr_t)CommonScriptNode->m_Parameters[0x354 / sizeof(uint32_t)] : nullptr;
			return root ? root->FindNode(name) : nullptr;
		};

		l58[2] = W(findChild(findCommon("HUD Elements"), "HUD_Elements_Disable_Node"));
		saved->_86B4B0(4);
		*(uint32_t*)((char*)params + 0x18) = l58[2];
		if (thread->HasCallStackRef())
			return;

		l58[2] = W(findCommon("HUD Elements"));
		l40 = F(W(findChild(N(l58[2]), "HUD_Elements_Disable_Node")));
		l58[0] = B(l40);
		l40 = F(W(findChild(N(l58[0]), "hud_element_combotimer")));
		saved->_86B4B0(5);
		*(uint32_t*)((char*)params + 0x1c) = B(l40);
		if (thread->HasCallStackRef())
			return;

		l40 = F(W(findCommon("HUD Elements")));
		l58[2] = W(findChild(N(B(l40)), "HUD_Elements_Disable_Node"));
		l58[0] = l58[2];
		l40 = F(W(findChild(N(l58[0]), "Combo_Restart_Flash")));
		saved->_86B4B0(6);
		*(uint32_t*)((char*)params + 0x20) = B(l40);
		if (thread->HasCallStackRef())
			return;

		ScriptThread::CurrentScriptNode = saved;
		Local_6999B0(thread, nullptr);
		if (!thread->HasCallStackRef())
			*out = 1;
	}
};

//  Cached globals the ported states read (all decoded from TOD-GOG.exe):
//    ScriptThread::CurrentScriptNode   @0xA3B75C — the 'this' node for
//    TNT scripts, saved/restored around the walker calls.
//    ScriptThread::CurrentLocalOffset  @0xA3B760 — index of the integer
//    local slot zeroed by State_69B6C0.
//    CacheScriptNode                   @0xA3B58C — root of the widget
//    chain walked by State_69B780 / State_69B470.
//    CommonScriptNode                  @0xA3B590 — CurrentScriptNode
//    swap target for the flag helpers (State_698D70 / State_698DC0).
//    GlobalScriptsArraySlot            @0xA3BA5C — Scriptbaked* slot
//    handed to StoreMethodInformation by the staged registrations.
