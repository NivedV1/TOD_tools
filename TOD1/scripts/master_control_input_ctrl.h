// master_control_input_ctrl script class.
//
// Native ctor @0x744E70 in TOD-GOG.exe (objdump): field_60 =
// 0x73DA60 stored at [esi+0x60] @0x744EB8; AddMember @48AF10 x85;
// AddMethod @48A690 x16 (push order state, thread, id):
//   0x11E (thread 0x73DBD0, state 0x744DB0),
//   0x13B (thread 0x73DA60, state 0x73F720),
//   0x13C (thread 0x73DA60, state 0x73DAD0),
//   0x18A (thread 0x740560, state 0x741C90),
//   0x1D7 (thread 0x73DA60, state 0x73DBA0),
//   0x255 (thread 0x741E10, state 0x7431D0),
//   0x255 (thread 0x743230, state 0x744C20),
//   0x3ED (thread 0x73DA60, state 0x73F760),
//   0x426 (thread 0x73DA60, state 0x73F780),
//   0x427 (thread 0x740560, state 0x741C10),
//   0x427 (thread 0x743230, state 0x744C70),
//   0x428 (thread 0x741E10, state 0x744E40),
//   0x428 (thread 0x740560, state 0x744DE0),
//   0x429 (thread 0x741E10, state 0x7431A0),
//   0x429 (thread 0x740560, state 0x744E10),
//   0x42A (thread 0x743230, state 0x744CF0);
// AddLocal @48A700 x42 (push order type, proc): 0x73DA60/null,
// 0x73DBD0/null, 0x740560 x19 (tTRUTH, tTRUTH, tNUMBER, tNUMBER,
// tNUMBER, tTRUTH, tTRUTH, tNUMBER, tEntity, tNUMBER, tTRUTH,
// tTRUTH, tNUMBER, tTRUTH, tTRUTH, tNUMBER, tTRUTH, tTRUTH,
// tNUMBER), 0x741E10 x8 (tNUMBER x7, tEntity), 0x743230 x10
// (tTRUTH x4, tNUMBER x4, tTRUTH, tINTEGER), 0x744D50/null.
// Types are the ctor globals: [0xA3CEC4]=tTRUTH,
// [0xA3CEC0]=tNUMBER, [0xA3CEE0]=tEntity, [0xA3CEB8]=tINTEGER.
//
// Ported and registered below: Handler_73DA60 (field_60),
// State_73DAD0 (0x13C), State_73DBA0 (0x1D7), State_73F720 (0x13B),
// State_73F760 (0x3ED), State_73F780 (0x426), locals x2
// (0x73DA60, 0x73DBD0) and the helpers Helper_73EE50 /
// Helper_73F5C0 they call. Defined but not yet registered (their
// thread handlers are unported): Helper_73ED40, State_741C90
// (0x18A), State_741C10 (0x427/0x740560), State_744C70
// (0x427/0x743230), State_744CF0 (0x42A); Handler_73DBD0 is also
// defined but its method 0x11E registration waits on 0x744D50.
// TODO: unported thread handlers 0x740560 (methods 0x18A, 0x427,
// 0x428, 0x429; locals x19), 0x741E10 (methods 0x255, 0x428, 0x429;
// locals x8), 0x743230 (methods 0x255, 0x427, 0x42A; locals x10),
// 0x744D50 (local-only proc pushed by 0x744DB0; locals x1), the
// paired states 0x744DB0 (0x11E), 0x7431D0 (0x255/0x741E10),
// 0x744C20 (0x255/0x743230), 0x744E40 (0x428/0x741E10),
// 0x744DE0 (0x428/0x740560), 0x7431A0 (0x429/0x741E10),
// 0x744E10 (0x429/0x740560), the script-local helpers 0x73DC70 /
// 0x73F7E0 those handlers call, and their 38 AddLocal
// registrations (19+8+10+1) plus the 11 method registrations
// above; field_60 is ported.

class master_control_input_ctrl : public Scriptbaked
{
public:
	//  Purpose: read one parameter word by byte offset (null-guarded;
	//  native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: write one parameter word by byte offset (null-guarded).
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / sizeof(uint32_t)] = value;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (camera_move_ctrl precedent).
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one entity property word (@869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out). Out is
	//  zeroed first (repo PollWord precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	// ControlSetup queries on the params+0x18 setup node (thiscall
	// asm shims, master_control/IntroInputCtrl precedent): the repo
	// methods in ControlSetup.h are private, so the global symbols
	// are declared directly; a static/free declaration would not
	// set ECX. Receiver is the node word at current params+0x18.
	bool IsControlDown_610000(int* args)
		asm("_ZNK12ControlSetup13IsControlDownEPi");
	void IsControlPressed_7231F0(int* args)
		asm("_ZNK12ControlSetup16IsControlPressedEPi");
	int GetControlId_Impl_9250E0(const char* controlname)
		asm("_ZNK12ControlSetup17GetControlId_ImplEPKc");
	bool IsControlDown_Impl_925880(float controlid)
		asm("_ZNK12ControlSetup18IsControlDown_ImplEf");
	bool IsControlPressed_Impl_925370(float control)
		asm("_ZNK12ControlSetup21IsControlPressed_ImplEf");
	bool IsControlReleased_Impl_9253C0(float control)
		asm("_ZNK12ControlSetup22IsControlReleased_ImplEf");
	float GetControlPressure_Impl_925410(float control)
		asm("_ZNK12ControlSetup23GetControlPressure_ImplEf");
	float GetControlRealPressure_Impl_925460(float control)
		asm("_ZNK12ControlSetup27GetControlRealPressure_ImplEf");
	int GetControlDeltaPos_Impl_9251C0(int control)
		asm("_ZNK12ControlSetup23GetControlDeltaPos_ImplEi");

	//  Purpose: cast a node-word receiver (native loads it into ecx)
	//  to this class for the ControlSetup asm-shim calls above.
	static master_control_input_ctrl* SetupReceiver(Node* node)
	{
		return (master_control_input_ctrl*)(void*)node;
	}

	//  Purpose: park thread handler @0x73DA60 (field_60; thread
	//  handler for methods 0x13B/0x13C/0x1D7/0x3ED/0x426; objdump):
	//  state 0 falls straight into the park epilogue, states 1/2
	//  pop via @48E8F0(2) when a saved callstack ref exists, any
	//  other state pops the callstack. No AdjustStackSize and no
	//  stack-size decrement (mouse-input Handler_74D0D0 shape).
	static void Handler_73DA60(ScriptThread* thread)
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

	//  Purpose: sleep thread handler @0x73DBD0 (thread handler for
	//  method 0x11E; objdump @0x73DBD0-0x73DC1E): state 0 sets
	//  state=1 and sleep(-1.0f, false) via @48F2E0; states 1/2 pop
	//  via @48E8F0(2) when a saved callstack ref exists and the
	//  pop result is 1 (plain return), every other path (gate -1,
	//  gate other, no saved ref, any other state) pops the
	//  callstack via @48E470.
	static void Handler_73DBD0(ScriptThread* thread)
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
				if (result == 1)
					return;
			}
			break;

		default:
			break;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: resolve the 48 control ids by name on the current
	//  node's params+0x18 setup node (@9250E0 GetControlId_Impl),
	//  journaling _86B4B0 markers 0x11..0x3F on the current node
	//  and storing each id at its params slot (native helper
	//  @0x73EE50; called by Helper_73F5C0 and State_73F760 with a
	//  null second argument, which is never read). Stops as soon
	//  as the thread gains a saved callstack ref.
	static void Helper_73EE50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		struct ResolveEntry { const char* name; uint32_t marker; int offset; };
		static const ResolveEntry entries[] = {
			{ "aim_up", 0x11, 0x5C }, { "aim_down", 0x12, 0x60 },
			{ "aim_left", 0x13, 0x64 }, { "aim_right", 0x14, 0x68 },
			{ "run", 0x15, 0x6C }, { "run_backwards", 0x16, 0x70 },
			{ "look_up", 0x17, 0x74 }, { "look_down", 0x18, 0x78 },
			{ "look_left", 0x19, 0x7C }, { "look_right", 0x1A, 0x80 },
			{ "jump", 0x1B, 0x84 }, { "shootdodge", 0x1C, 0x88 },
			{ "target_object", 0x1D, 0x8C }, { "headshot", 0x1E, 0x90 },
			{ "shoot", 0x1F, 0x94 }, { "use", 0x20, 0x98 },
			{ "reload", 0x25, 0xAC }, { "prepare_exit_stunt", 0x21, 0x9C },
			{ "do_exit_stunt", 0x22, 0xA0 }, { "use_vehicle", 0x2A, 0xC0 },
			{ "change_up", 0x23, 0xA4 }, { "change_down", 0x24, 0xA8 },
			{ "change_power_up_left", 0x26, 0xB0 },
			{ "change_power_up_right", 0x27, 0xB4 },
			{ "mouse_pos_x", 0x2B, 0xC4 }, { "mouse_pos_y", 0x2C, 0xC8 },
			{ "use_powerup", 0x28, 0xB8 }, { "use_medkit", 0x29, 0xBC },
			{ "rewind", 0x35, 0xEC }, { "Accelerate", 0x36, 0xF0 },
			{ "Decelerate", 0x37, 0xF4 }, { "vehicle_turn_left", 0x38, 0xF8 },
			{ "vehicle_turn_right", 0x39, 0xFC }, { "brake", 0x3A, 0x100 },
			{ "slide", 0x3B, 0x104 }, { "operate_up", 0x3C, 0x108 },
			{ "operate_down", 0x3D, 0x10C }, { "wheelie", 0x3E, 0x110 },
			{ "toggleeffect", 0x3F, 0x114 }, { "select_handguns", 0x2D, 0xCC },
			{ "select_rifles", 0x2E, 0xD0 }, { "select_shotguns", 0x2F, 0xD4 },
			{ "select_smg", 0x30, 0xD8 }, { "select_automatics", 0x31, 0xDC },
			{ "select_launchers", 0x32, 0xE0 },
			{ "select_explosives", 0x33, 0xE4 }, { "select_melee", 0x34, 0xE8 },
		};
		for (const ResolveEntry& entry : entries)
		{
			Node* const setup = ParamNode(node, 0x18);
			const uint32_t controlId = setup
				? (uint32_t)SetupReceiver(setup)->GetControlId_Impl_9250E0(entry.name)
				: 0;
			node->_86B4B0(entry.marker);
			SetParamWord(node, entry.offset, controlId);
			if (thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: seed the current node's input params from Cache /
	//  Common (native helper @0x73F5C0, called only from
	//  State_73F720 with a stack out slot): zero params+0x44/0x48,
	//  copy Cache+0x304 -> +0x18, Cache254+0x38 -> +0x20,
	//  Cache+0x258 -> +0x28, Common84+0x48 -> +0x2C, +0x64 -> +0x30,
	//  +0x6C -> +0x24, +0x68 -> +0x34, +0x8C -> +0x38 (journals
	//  0xB/0xC/0/2/4/5/6/3/7/8 interleaved), then resolve all
	//  control ids via Helper_73EE50 and set *out = 1 when the
	//  thread has no saved callstack ref.
	static void Helper_73F5C0(ScriptThread* thread, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;

		node->_86B4B0(0xB);
		SetParamWord(node, 0x44, 0);
		node->_86B4B0(0xC);
		SetParamWord(node, 0x48, 0);
		{
			const uint32_t word = ParamWord(CacheScriptNode, 0x304);
			node->_86B4B0(0);
			SetParamWord(node, 0x18, word);
		}
		{
			const uint32_t word = ParamWord(ParamNode(CacheScriptNode, 0x254), 0x38);
			node->_86B4B0(2);
			SetParamWord(node, 0x20, word);
		}
		{
			const uint32_t word = ParamWord(CacheScriptNode, 0x258);
			node->_86B4B0(4);
			SetParamWord(node, 0x28, word);
		}
		Node* const common84 = ParamNode(CommonScriptNode, 0x84);
		{
			const uint32_t word = ParamWord(common84, 0x48);
			node->_86B4B0(5);
			SetParamWord(node, 0x2C, word);
		}
		{
			const uint32_t word = ParamWord(common84, 0x64);
			node->_86B4B0(6);
			SetParamWord(node, 0x30, word);
		}
		{
			const uint32_t word = ParamWord(common84, 0x6C);
			node->_86B4B0(3);
			SetParamWord(node, 0x24, word);
		}
		{
			const uint32_t word = ParamWord(common84, 0x68);
			node->_86B4B0(7);
			SetParamWord(node, 0x34, word);
		}
		{
			const uint32_t word = ParamWord(common84, 0x8C);
			node->_86B4B0(8);
			SetParamWord(node, 0x38, word);
		}
		Helper_73EE50(thread, nullptr);
		if (!thread->HasCallStackRef() && out)
			*out = 1;
	}

	//  Purpose: paired state for method 0x13B (@0x73F720, objdump):
	//  runs Helper_73F5C0 into a stack out slot, then installs
	//  Handler_73DA60 -> Handler_73DBD0 via StoreMethodInformation
	//  (@48CE10, a2=0, dummy GlobalScriptsArray[29] @0xA3B818) and
	//  runs the DecreaseStateMessageCount tail on the thread.
	static void State_73F720(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t out = 0;
		Helper_73F5C0(thread, &out);
		thread->StoreMethodInformation(&Handler_73DA60, 0, &Handler_73DBD0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[29]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x73DAD0, objdump):
	//  for each of the current node's params+0x3C/+0x40/+0x168
	//  words, runs the @629490 pair helper under CommonScriptNode
	//  (left set, as native), journals 9/0xA/0x52 on the current
	//  node, and stores pair[0] back, bailing to the
	//  DecreaseStateMessageCount tail whenever the thread gains a
	//  saved callstack ref. Ends with DecreaseStateMessageCount.
	static void State_73DAD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		struct SlotEntry { int offset; uint32_t marker; };
		static const SlotEntry slots[] = {
			{ 0x3C, 9 }, { 0x40, 0xA }, { 0x168, 0x52 },
		};
		for (const SlotEntry& slot : slots)
		{
			uint32_t pair[2] = { 0, ParamWord(node, slot.offset) };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(slot.marker);
			SetParamWord(node, slot.offset, pair[0]);
			if (thread->HasCallStackRef())
				break;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x73DBA0, objdump):
	//  journals 0x49 on the current node, sets current-node
	//  params+0x144 = 1, then DecreaseStateMessageCount.
	static void State_73DBA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x49);
		SetParamWord(node, 0x144, 1);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3ED (@0x73F760, objdump):
	//  resolves all control ids via Helper_73EE50 (null second
	//  argument), then DecreaseStateMessageCount.
	static void State_73F760(ScriptThread* thread, void*)
	{
		Helper_73EE50(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x426 (@0x73F780, objdump):
	//  when Cache params+0xA8 is 2, polls tBuiltin GetEditorActive
	//  (@4853D0); *args = 0 only in that sub-case with editor
	//  inactive, otherwise *args = 1. Always ends with
	//  DecreaseStateMessageCount.
	static void State_73F780(ScriptThread* thread, void* args)
	{
		uint32_t* const out = args ? reinterpret_cast<uint32_t*>(args) : nullptr;
		const uint32_t cacheA8 = ParamWord(CacheScriptNode, 0xA8);
		if (cacheA8 == 2)
		{
			bool editorActive = false;
			if (tBuiltin)
				tBuiltin->GetEditorActive(&editorActive);
			if (!editorActive)
			{
				if (out)
					*out = 0;
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (out)
			*out = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: read one parameter word as float by byte offset.
	static float ParamFloat(Node* node, int byteOffset)
	{
		const uint32_t word = ParamWord(node, byteOffset);
		return *(const float*)&word;
	}

	//  Purpose: write one parameter word as float by byte offset.
	static void SetParamFloat(Node* node, int byteOffset, const float value)
	{
		SetParamWord(node, byteOffset, *(const uint32_t*)&value);
	}

	//  Purpose: mouse-look axis scaler (native helper @0x73ED40,
	//  called from Handler_741E10's else branch and from
	//  Helper_73F7E0 with (thread, &flagWord)): poll the
	//  Cache+0x398 node's property 10, scale the params+0x18
	//  setup node's GetControlDeltaPos_Impl (@9251C0) for control
	//  ids at params+0xC4/+0xC8 by 0.015/0.03 into
	//  params+0x44/+0x48 (journals 0xB/0xC), and when there is no
	//  saved callstack ref and *flagWord != 0, scale both by
	//  0.015 again. Bail checks follow the native thread+0x3C
	//  tests (out poll is zeroed first, repo PollWord model).
	static void Helper_73ED40(ScriptThread* thread, int* flagWord)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		Node* const setup = ParamNode(node, 0x18);
		Node* const cache398 = ParamNode(CacheScriptNode, 0x398);
		uint32_t pollWord = 0;
		const int deltaX = setup
			? SetupReceiver(setup)->GetControlDeltaPos_Impl_9251C0((int)ParamWord(node, 0xC4)) : 0;
		PollWord_869E80(cache398, 10, pollWord);
		node->_86B4B0(0xB);
		SetParamFloat(node, 0x44, (float)deltaX * 0.015f * *(const float*)&pollWord);
		if (thread->HasCallStackRef())
			return;
		const int deltaY = setup
			? SetupReceiver(setup)->GetControlDeltaPos_Impl_9251C0((int)ParamWord(node, 0xC8)) : 0;
		PollWord_869E80(cache398, 10, pollWord);
		node->_86B4B0(0xC);
		SetParamFloat(node, 0x48, (float)deltaY * 0.03f * *(const float*)&pollWord);
		if (!thread->HasCallStackRef() && flagWord && *flagWord != 0)
		{
			node->_86B4B0(0xB);
			SetParamFloat(node, 0x44, ParamFloat(node, 0x44) * 0.015f);
			node->_86B4B0(0xC);
			SetParamFloat(node, 0x48, ParamFloat(node, 0x48) * 0.015f);
		}
	}

	//  Purpose: paired state for method 0x18A (@0x741C90, objdump;
	//  thread handler 0x740560 unported, so defined but not yet
	//  registered): clear locals[16]; when the args[1] node's
	//  Cache+0xCC property exists (HasPropertyId @86A130) and its
	//  property 0 is zero, poll property 0xF5 on it, trigger
	//  global 0x409 with null args on the polled node, re-poll
	//  0xF5, poll property 0x28 on the result into locals[16]
	//  (bailing to DecreaseStateMessageCount on a saved ref).
	//  When locals[16] != 0: journal 9, copy *args to
	//  params+0x3C and its params+0x48 to params+0x40, journal
	//  0x4E, params+0x158 = *args, journal 0x4F, params+0x15C =
	//  args[1], send -2 (null args) to params+0x24 node, then
	//  (no saved ref) send -25 (null args) to Cache+0x254 node.
	//  Always ends with DecreaseStateMessageCount.
	static void State_741C90(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		const uint32_t* const buf = args ? reinterpret_cast<const uint32_t*>(args) : nullptr;
		thread->CurrentLocalSlot(16) = 0;
		Node* const target = buf ? (Node*)(uintptr_t)buf[1] : nullptr;
		int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xCC) };
		if (target)
			target->HasPropertyId(ga);
		if (ga[0] != 0)
		{
			uint32_t pollWord = 0;
			PollWord_869E80(target, 0, pollWord);
			if (pollWord == 0)
			{
				uint32_t propWord = 0;
				if (target && target->m_ScriptEntity && target->m_ScriptEntity->Script)
					target->m_ScriptEntity->Script->GetEntityPropertyValue(target, 0xF5, (int*)&propWord);
				if (Node* const propNode = (Node*)(uintptr_t)propWord)
					propNode->TriggerGlobalScript(0x409, nullptr);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				propWord = 0;
				if (target && target->m_ScriptEntity && target->m_ScriptEntity->Script)
					target->m_ScriptEntity->Script->GetEntityPropertyValue(target, 0xF5, (int*)&propWord);
				uint32_t poll28 = 0;
				PollWord_869E80((Node*)(uintptr_t)propWord, 0x28, poll28);
				thread->CurrentLocalSlot(16) = (int)poll28;
			}
		}
		if (thread->CurrentLocalSlot(16) != 0)
		{
			const uint32_t arg0 = buf ? buf[0] : 0;
			node->_86B4B0(9);
			SetParamWord(node, 0x3C, arg0);
			SetParamWord(node, 0x40, ParamWord((Node*)(uintptr_t)arg0, 0x48));
			node->_86B4B0(0x4E);
			SetParamWord(node, 0x158, arg0);
			node->_86B4B0(0x4F);
			SetParamWord(node, 0x15C, buf ? buf[1] : 0);
			SendScript_869E60(ParamNode(node, 0x24), -2, nullptr);
			if (!thread->HasCallStackRef())
				SendScript_869E60(ParamNode(CacheScriptNode, 0x254), -25, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: camera-forward state for method 0x427 (@0x741C10,
	//  objdump; thread handler 0x740560 unported, so defined but
	//  not yet registered; twin of State_744C70 with send -42):
	//  gets the current camera (@88C770 on the current node),
	//  converts local {0,0,4} to world space through it
	//  (@88C900 wrapper -> ConvertToWorldSpace), sends the
	//  resulting 3 float words with script -19 to the current
	//  node's params+0x2C node, then DecreaseStateMessageCount.
	//  Null camera / setup guards are port-side (native
	//  dereferences directly; a null camera copies through).
	static void State_741C10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Camera* camera = nullptr;
		if (node)
			node->GetCurrentCamera(&camera);
		Vector4f outVec(0.0f, 0.0f, 4.0f, 0.0f);
		Vector4f inVec(0.0f, 0.0f, 4.0f, 0.0f);
		if (camera)
			camera->ConvertToWorldSpace(outVec, inVec);
		uint32_t buf[3] = { *(const uint32_t*)&outVec.x,
		                    *(const uint32_t*)&outVec.y,
		                    *(const uint32_t*)&outVec.z };
		SendScript_869E60(ParamNode(node, 0x2C), -19, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x427 (@0x744C70, objdump;
	//  thread handler 0x743230 unported, so defined but not yet
	//  registered): byte-identical body to State_741C10 except
	//  the send target is params+0x40 and the script id is -42.
	static void State_744C70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Camera* camera = nullptr;
		if (node)
			node->GetCurrentCamera(&camera);
		Vector4f outVec(0.0f, 0.0f, 4.0f, 0.0f);
		Vector4f inVec(0.0f, 0.0f, 4.0f, 0.0f);
		if (camera)
			camera->ConvertToWorldSpace(outVec, inVec);
		uint32_t buf[3] = { *(const uint32_t*)&outVec.x,
		                    *(const uint32_t*)&outVec.y,
		                    *(const uint32_t*)&outVec.z };
		SendScript_869E60(ParamNode(node, 0x40), -42, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x42A (@0x744CF0, objdump;
	//  thread handler 0x743230 unported, so defined but not yet
	//  registered): journals 0x4E, copies args[0] to
	//  params+0x158, journals 0x4F, copies args[1] to
	//  params+0x15C, sends -8 (null args) to Cache+0x254 node,
	//  then DecreaseStateMessageCount.
	static void State_744CF0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t* const buf = args ? reinterpret_cast<const uint32_t*>(args) : nullptr;
		if (node)
			node->_86B4B0(0x4E);
		SetParamWord(node, 0x158, buf ? buf[0] : 0);
		if (node)
			node->_86B4B0(0x4F);
		SetParamWord(node, 0x15C, buf ? buf[1] : 0);
		SendScript_869E60(ParamNode(CacheScriptNode, 0x254), -8, nullptr);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_input_ctrl", "Node", false, true);
		
		inst->AddMember(0x945, nullptr, 0);
		inst->AddMember(0x8be, nullptr, 0);
		inst->AddMember(0x8d2, nullptr, 0);
		inst->AddMember(0xc81, nullptr, 0);
		inst->AddMember(0xc82, nullptr, 0);
		inst->AddMember(0xc83, nullptr, 0);
		inst->AddMember(0xc84, nullptr, 0);
		inst->AddMember(0xc85, nullptr, 0);
		inst->AddMember(0xc86, nullptr, 0);
		inst->AddMember(0xc88, nullptr, 0);
		inst->AddMember(0xc89, nullptr, 0);
		inst->AddMember(0xd15, nullptr, 0);
		inst->AddMember(0xd16, nullptr, 0);
		inst->AddMember(0xd17, nullptr, 0);
		inst->AddMember(0xd18, nullptr, 0);
		inst->AddMember(0xd19, nullptr, 0);
		inst->AddMember(0xd1a, nullptr, 0);
		inst->AddMember(0xc8a, nullptr, 0);
		inst->AddMember(0xc8b, nullptr, 0);
		inst->AddMember(0xc8c, nullptr, 0);
		inst->AddMember(0xc8d, nullptr, 0);
		inst->AddMember(0xd1b, nullptr, 0);
		inst->AddMember(0xd1c, nullptr, 0);
		inst->AddMember(0xc8e, nullptr, 0);
		inst->AddMember(0xc8f, nullptr, 0);
		inst->AddMember(0xc90, nullptr, 0);
		inst->AddMember(0xc91, nullptr, 0);
		inst->AddMember(0xd1d, nullptr, 0);
		inst->AddMember(0xd1e, nullptr, 0);
		inst->AddMember(0xd1f, nullptr, 0);
		inst->AddMember(0xd20, nullptr, 0);
		inst->AddMember(0x947, nullptr, 0);
		inst->AddMember(0xc94, nullptr, 0);
		inst->AddMember(0xd21, nullptr, 0);
		inst->AddMember(0xd22, nullptr, 0);
		inst->AddMember(0xc92, nullptr, 0);
		inst->AddMember(0xc93, nullptr, 0);
		inst->AddMember(0xd23, nullptr, 0);
		inst->AddMember(0xd24, nullptr, 0);
		inst->AddMember(0xd25, nullptr, 0);
		inst->AddMember(0xd26, nullptr, 0);
		inst->AddMember(0xd27, nullptr, 0);
		inst->AddMember(0xd28, nullptr, 0);
		inst->AddMember(0xc4e, nullptr, 0);
		inst->AddMember(0xc4f, nullptr, 0);
		inst->AddMember(0xd29, nullptr, 0);
		inst->AddMember(0xd2a, nullptr, 0);
		inst->AddMember(0xd2b, nullptr, 0);
		inst->AddMember(0xd2c, nullptr, 0);
		inst->AddMember(0xd2d, nullptr, 0);
		inst->AddMember(0xd2e, nullptr, 0);
		inst->AddMember(0xd2f, nullptr, 0);
		inst->AddMember(0xd30, nullptr, 0);
		inst->AddMember(0xc9d, nullptr, 0);
		inst->AddMember(0xd31, nullptr, 0);
		inst->AddMember(0xd32, nullptr, 0);
		inst->AddMember(0xd33, nullptr, 0);
		inst->AddMember(0xd34, nullptr, 0);
		inst->AddMember(0xd35, nullptr, 0);
		inst->AddMember(0xd36, nullptr, 0);
		inst->AddMember(0xd37, nullptr, 0);
		inst->AddMember(0xd38, nullptr, 0);
		inst->AddMember(0xd39, nullptr, 0);
		inst->AddMember(0xd3a, nullptr, 0);
		inst->AddMember(0xd3b, (char*)"false", 0);
		inst->AddMember(0xd3c, (char*)"false", 0);
		inst->AddMember(0xd3d, nullptr, 0);
		inst->AddMember(0xd3e, nullptr, 0);
		inst->AddMember(0xd3f, nullptr, 0);
		inst->AddMember(0xd40, (char*)"false", 0);
		inst->AddMember(0xd41, (char*)"false", 0);
		inst->AddMember(0xd42, nullptr, 0);
		inst->AddMember(0x946, nullptr, 0);
		inst->AddMember(0xd43, (char*)"false", 0);
		inst->AddMember(0xd44, (char*)"false", 0);
		inst->AddMember(0xd45, (char*)"false", 0);
		inst->AddMember(0x8bf, nullptr, 0);
		inst->AddMember(0xd46, nullptr, 0);
		inst->AddMember(0xd47, nullptr, 0);
		inst->AddMember(0xd48, nullptr, 0);
		inst->AddMember(0xd49, nullptr, 0);
		inst->AddMember(0xd4a, nullptr, 0);
		inst->AddMember(0x8bd, nullptr, 0);
		inst->AddMember(0xd4b, (char*)"false", 0);
		inst->AddMember(0xd4c, nullptr, 0);
		inst->AddMember(0x674, (char*)"false", 0);
		//	TODO: thread handlers 0x740560/0x741E10/0x743230/0x744D50,
		//	methods 0x11E/0x18A/0x255/0x427/0x428/0x429/0x42A (x11
		//	registrations), locals x38 and helpers
		//	0x73DC70/0x73F7E0 remain (see file header census);
		//	field_60 = 0x73DA60 below.
		inst->SetField60(&Handler_73DA60);
		inst->AddMethod(0x13b, &Handler_73DA60, &State_73F720);
		inst->AddMethod(0x13c, &Handler_73DA60, &State_73DAD0);
		inst->AddMethod(0x1d7, &Handler_73DA60, &State_73DBA0);
		inst->AddMethod(0x3ed, &Handler_73DA60, &State_73F760);
		inst->AddMethod(0x426, &Handler_73DA60, &State_73F780);
		inst->AddLocal(&Handler_73DA60, nullptr);
		inst->AddLocal(&Handler_73DBD0, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_input_ctrl::Create();
