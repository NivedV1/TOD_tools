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
//    NOTE-stubbed (too large / class-specific to decode this pass):
//      Handler_68D220 @0x68D220, Handler_68EE90 @0x68EE90,
//      Handler_6955B0 @0x6955B0, State_68D450 @0x68D450 and the
//      unported local helpers Local_692B90 / Local_691A10 /
//      Local_68C670 / Local_690020 / Local_695640.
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

	//  Purpose: native @0x68C670 local (NOTE: not fully decoded —
	//  class-specific refresh walker invoked with a null second
	//  argument by State_68D1C0 / State_695520).
	static void Local_68C670(ScriptThread* thread, void*)
	{
		(void)thread;
	}

	//  Purpose: native @0x690020 local (NOTE: not fully decoded —
	//  class-specific refresh walker invoked with a null second
	//  argument by State_695520).
	static void Local_690020(ScriptThread* thread, void*)
	{
		(void)thread;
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

	//  Native 0x68D220 (objdump). Purpose: staged handler registered
	//  for methods 0x392/0x4D4/0x4D5/0x4D6 — large jump-table driven
	//  resize walker over the bar's widget chain (NOTE: not fully
	//  decoded; 1511 lines touching @0x86A6C0 x18, @0x86B4B0 x11,
	//  @0x8F3AA0 x9, @0x88D6C0 x9, @0x86A340 x9, @0x62E180 x8,
	//  @0x86A6A0 x3, @0x48CD50 x3).
	static void Handler_68D220(ScriptThread* thread)
	{
		(void)thread;
	}

	//  Native 0x68EE90 (objdump). Purpose: local handler registered by
	//  the ctor twice (NOTE: not fully decoded; 965 lines calling
	//  @0x86A6A0/0x86B4B0/0x86A6C0/0x62E140/0x483620/0x62E110/
	//  0x869E80/0x88D6C0/0x8FD8F0/0x5422D0).
	static void Handler_68EE90(ScriptThread* thread)
	{
		(void)thread;
	}

	//  Native 0x6955B0 (objdump). Purpose: staged handler registered
	//  for method 0x4D6 (NOTE: not fully decoded; 503 lines calling
	//  @0x86B4B0 x15, @0x86A340 x9, @0x68FC60 x6, @0x60FA50 x4,
	//  @0x869E80, @0x692860, @0x692510, @0x48E8F0, @0x691A10,
	//  @0x48F2E0).
	static void Handler_6955B0(ScriptThread* thread)
	{
		(void)thread;
	}

	//  Native 0x68D450 (objdump). Purpose: state handler registered
	//  for method 0x396 (NOTE: not fully decoded; 1511 lines).
	static void State_68D450(ScriptThread* thread, void*)
	{
		(void)thread;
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
