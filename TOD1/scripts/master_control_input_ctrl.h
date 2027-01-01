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
// 0x73DBD0/null, 0x740560 x21 (tTRUTH, tTRUTH, tNUMBER, tNUMBER,
// tNUMBER, tTRUTH, tTRUTH, tTRUTH, tTRUTH, tEntity, tNUMBER,
// tTRUTH, tTRUTH, tNUMBER, tEntity, tEntity, tTRUTH, tTRUTH,
// tNUMBER, tTRUTH, tTRUTH), 0x741E10 x8 (tNUMBER x7, tEntity),
// 0x743230 x10 (tTRUTH x4, tNUMBER x4, tTRUTH, tINTEGER),
// 0x744D50/null. (The 0x740560 count is 21, not 19: the ctor
// pushes 21 types for it and its case-0 calls
// AdjustStackSize(0x15); total locals are 42 = 2+21+8+10+1.)
// Types are the ctor globals: [0xA3CEC4]=tTRUTH,
// [0xA3CEC0]=tNUMBER, [0xA3CEE0]=tEntity, [0xA3CEB8]=tINTEGER.
//
// All of the above is ported and registered below: thread
// handlers Handler_73DA60 (field_60), Handler_73DBD0,
// Handler_740560, Handler_741E10, Handler_743230 and the
// local-only Handler_744D50; all 16 paired states (0x11E,
// 0x13B, 0x13C, 0x18A, 0x1D7, 0x255 x2, 0x3ED, 0x426, 0x427 x2,
// 0x428 x2, 0x429 x2, 0x42A) and all 42 locals, registered in
// native ctor order in Create(). Helpers Helper_73EE50,
// Helper_73F5C0, Helper_73ED40, Helper_73DC70 and Helper_73F7E0
// are ported. The twin body at @0x73DC20 (identical to
// State_73F780 minus its DecreaseStateMessageCount tail) is
// verified dead in TOD-GOG.exe -- no call or data push
// references 0x73DC20 anywhere (only 0x73F780 is pushed, in
// the ctor) -- so it is deliberately skipped (see
// Helper_73DC70).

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
	//  Script->PollPropertyWord_869E80(node, id, &out). Out is
	//  zeroed first (repo PollWord precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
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
	void IsControlReleased_73D9E0(int* args)
		asm("_ZNK12ControlSetup17IsControlReleasedEPi");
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
	// Convert a cached integer binding ID for the numeric ControlSetup queries.
	static float ControlIdAsNumber(Node* node, int byteOffset)
	{
		return static_cast<float>(static_cast<int32_t>(ParamWord(node, byteOffset)));
	}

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

	//  Purpose: write a vec3 of float words at a node's parameters
	//  byteOffset (x/y/z consecutive words; null-guarded via
	//  SetParamFloat).
	static void SetParamFloat3(Node* node, int byteOffset, float x, float y, float z)
	{
		SetParamFloat(node, byteOffset, x);
		SetParamFloat(node, byteOffset + 4, y);
		SetParamFloat(node, byteOffset + 8, z);
	}

	//  Purpose: clamp a float to [lo, hi] (native comiss pair).
	static float ClampFloat(float value, float lo, float hi)
	{
		if (value < lo)
			return lo;
		if (hi < value)
			return hi;
		return value;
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

	//  Purpose: paired state for method 0x18A (@0x741C90, objdump): clear locals[16]; when the args[1] node's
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
					target->m_ScriptEntity->Script->PollPropertyWord_869E80(target, 0xF5, (int*)&propWord);
				if (Node* const propNode = (Node*)(uintptr_t)propWord)
					propNode->TriggerGlobalScript(0x409, nullptr);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				propWord = 0;
				if (target && target->m_ScriptEntity && target->m_ScriptEntity->Script)
					target->m_ScriptEntity->Script->PollPropertyWord_869E80(target, 0xF5, (int*)&propWord);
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
	//  objdump; thread handler 0x740560; twin of State_744C70
	//  with send -42):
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
	//  thread handler 0x743230): byte-identical body to
	//  State_741C10 except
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
	//  thread handler 0x743230): journals 0x4E, copies args[0] to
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

	//  Purpose: native @0x62E180 flag helper (traffic_vehicle_
	//  placeholder copy): when pair[0] is non-null, node
	//  SetFlags((flags & 0xFFF) | pair[1]) via @0x500BE0.
	static void Helper_62E180(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: native @0x62E1B0 flag helper (cdecl (thread, pair)
	//  with pair = {nodeWord, maskWord}): when pair[0] non-null,
	//  node SetFlags((flags & ~mask) & 0xFFF) via @0x500BE0.
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & ~pair[1]) & 0xFFF));
	}

	//  Purpose: pressure-mode aim updater (native helper @0x73DC70,
	//  called from Handler_740560 with (thread, 0); second arg
	//  unread) on the current node's params: poll run
	//  pressed/down/pressure and look-axis pressures on the
	//  params+0x18 setup node (_925370/_925880/_925410), decay or
	//  charge the run timer at params+0x4C with the 0x50/0x54/0x58
	//  state words (markers 0xD..0x10), override the aim speed
	//  (local speed word, -4.0f) when IsControlDown (@610000) on
	//  run_backwards (params+0x70) succeeds, write the aim vectors
	//  into the params+0x2C node's params+0x44/+0x54 slots (marker
	//  0xB/0xD) from the four look-axis real pressures (@925460 on
	//  aim_up/down/left/right ids at params+0x5C..0x68), convert
	//  look pressures cubed to yaw/pitch (node2c params+0x50 and
	//  node34 params+0x24 scaled by Common84+0xA4; node28
	//  params+0x74 vec, markers 0xC/0/0x14; Cache+0x398 polls 5/6
	//  flip signs), then advance and clamp the params+0x128 aim
	//  vec (marker 0x44) by the RealTimePassed-scaled rates
	//  (x2 in editor mode params+0x6C of node2c == 0x11, else
	//  pitch x1 / yaw x5), decay it toward zero when node34's
	//  params+0x108 vec is nonzero with no look pressure or when
	//  node34 params+0x294 == 3, and copy it to node28
	//  params+0x5C (marker 0x12). Bails to ret whenever the thread
	//  gains a saved callstack ref after a ControlSetup poll.
	//  The @73DC20 twin (same body minus the Decrease tail) has no
	//  callers in TOD-GOG.exe (verified: no call/push of 0x73DC20
	//  anywhere; only the ctor push references 0x73F780), so it is
	//  left skipped -- dead code in the binary.
	static void Helper_73DC70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		Node* const setup = ParamNode(node, 0x18);
		Node* const node2c = ParamNode(node, 0x2C);
		Node* const node28 = ParamNode(node, 0x28);
		Node* const node34 = ParamNode(node, 0x34);
		Node* const cache398 = ParamNode(CacheScriptNode, 0x398);
		auto pressedRun = setup ? SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0x6C)) : false;
		if (thread->HasCallStackRef())
			return;
		const bool downRun = setup ? SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x6C)) : false;
		if (thread->HasCallStackRef())
			return;
		const float pressureRun = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x6C)) : 0.0f;
		if (thread->HasCallStackRef())
			return;
		const float pressureLookUp = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x74)) : 0.0f;
		if (thread->HasCallStackRef())
			return;
		const float pressureLookDown = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x78)) : 0.0f;
		if (thread->HasCallStackRef())
			return;
		const float pressureLookLeft = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x7C)) : 0.0f;
		if (thread->HasCallStackRef())
			return;
		const float pressureLookRight = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x80)) : 0.0f;
		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(0xD);
		float timer = ParamFloat(node, 0x4C) - Scene::RealTimePassed * 4.0f;
		SetParamFloat(node, 0x4C, timer);
		if (timer < 0.0f)
		{
			node->_86B4B0(0xD);
			SetParamFloat(node, 0x4C, 0.0f);
			node->_86B4B0(0xE);
			SetParamWord(node, 0x50, 0);
			node->_86B4B0(0xF);
			SetParamWord(node, 0x54, 0);
		}
		float speed = 0.0f;
		if (ParamWord(node, 0x58) != 0)
		{
			node->_86B4B0(0x10);
			SetParamWord(node, 0x58, 0);
			speed = 9.0f;
		}
		if (pressedRun ||
		    (ParamWord(node, 0x54) != 0 && downRun && pressureRun < 0.8f))
		{
			node->_86B4B0(0xD);
			timer = ParamFloat(node, 0x4C) + 1.0f;
			SetParamFloat(node, 0x4C, timer);
			if (timer <= 1.0f)
			{
				speed = 6.0f;
				node->_86B4B0(0x10);
				SetParamWord(node, 0x58, 0);
			}
			else
			{
				node->_86B4B0(0xD);
				SetParamFloat(node, 0x4C, 1.0f);
				node->_86B4B0(0xE);
				SetParamWord(node, 0x50, 1);
				speed = 9.0f;
				node->_86B4B0(0x10);
				SetParamWord(node, 0x58, 1);
			}
		}
		else if (downRun)
		{
			if (ParamWord(node, 0x50) == 0)
			{
				if (pressureRun > 0.99f)
				{
					node->_86B4B0(0xF);
					SetParamWord(node, 0x54, 1);
				}
				node->_86B4B0(0x10);
				speed = 6.0f;
				SetParamWord(node, 0x58, 0);
			}
			else
			{
				node->_86B4B0(0xD);
				SetParamFloat(node, 0x4C, Scene::TimePassed * 5.0f + ParamFloat(node, 0x4C));
				node->_86B4B0(0x10);
				speed = 9.0f;
				SetParamWord(node, 0x58, 1);
			}
		}
		{
			uint32_t buf[2] = { 0, ParamWord(node, 0x70) };
			if (setup)
				SetupReceiver(setup)->IsControlDown_610000((int*)buf);
			if ((int)buf[0] != 0)
				speed = -4.0f;
		}
		if (node2c)
			node2c->_86B4B0(0xB);
		SetParamFloat3(node2c, 0x44, 0.0f, ParamFloat(node2c, 0x48), ParamFloat(node2c, 0x4C));
		if (node2c)
			node2c->_86B4B0(0xB);
		SetParamFloat3(node2c, 0x44, ParamFloat(node2c, 0x44), ParamFloat(node2c, 0x48), speed);

		Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
		if (tBuiltin)
			tBuiltin->GetZeroVector(zeroVec);
		float aimX = zeroVec.x;
		float aimY = zeroVec.y;
		float aimZ = zeroVec.z;
		const float realAimUp = setup ? SetupReceiver(setup)->GetControlRealPressure_Impl_925460(ControlIdAsNumber(node, 0x5C)) : 0.0f;
		if (thread->HasCallStackRef())
			return;
		aimZ = realAimUp + aimZ;
		const float realAimDown = setup ? SetupReceiver(setup)->GetControlRealPressure_Impl_925460(ControlIdAsNumber(node, 0x60)) : 0.0f;
		aimZ = -realAimDown + aimZ;
		if (thread->HasCallStackRef())
			return;
		const float aimXBase = aimX;
		const float realAimLeft = setup ? SetupReceiver(setup)->GetControlRealPressure_Impl_925460(ControlIdAsNumber(node, 0x64)) : 0.0f;
		if (thread->HasCallStackRef())
			return;
		aimX = -realAimLeft + aimXBase;
		const float realAimRight = setup ? SetupReceiver(setup)->GetControlRealPressure_Impl_925460(ControlIdAsNumber(node, 0x68)) : 0.0f;
		aimX = realAimRight + aimX;
		if (thread->HasCallStackRef())
			return;
		if (node2c)
			node2c->_86B4B0(0xD);
		SetParamFloat3(node2c, 0x54, aimX, aimY, aimZ);
		if (aimX > 0.3f || aimX < -0.3f)
		{
			const float oldY = ParamFloat(node2c, 0x48);
			const float oldZ = ParamFloat(node2c, 0x4C);
			if (node2c)
				node2c->_86B4B0(0xB);
			SetParamFloat3(node2c, 0x44, aimX * 3.0f, oldY, oldZ);
		}
		const float cubeLookLeft = pressureLookLeft * pressureLookLeft * pressureLookLeft;
		const float cubeLookRight = pressureLookRight * pressureLookRight * pressureLookRight;
		float yaw = cubeLookRight * 180.0f + cubeLookLeft * -180.0f;
		{
			uint32_t pollWord = 0;
			PollWord_869E80(cache398, 5, pollWord);
			if (pollWord != 0)
				yaw = 0.0f - yaw;
		}
		if (node2c)
			node2c->_86B4B0(0xC);
		SetParamFloat(node2c, 0x50, yaw);
		const float commonScale = ParamFloat(ParamNode(CommonScriptNode, 0x84), 0xA4);
		if (node34)
			node34->_86B4B0(0);
		SetParamFloat(node34, 0x24, yaw * commonScale);
		const float cubeLookUp = pressureLookUp * pressureLookUp * pressureLookUp;
		const float cubeLookDown = pressureLookDown * pressureLookDown * pressureLookDown;
		float pitch = cubeLookDown * 180.0f + cubeLookUp * -180.0f;
		float pitchStored = pitch;
		{
			uint32_t pollWord = 0;
			PollWord_869E80(cache398, 6, pollWord);
			if (pollWord != 0)
				pitchStored = 0.0f - pitch;
		}
		if (node28)
			node28->_86B4B0(0x14);
		SetParamFloat3(node28, 0x74, 0.0f, pitchStored, 0.0f);
		const bool editorMode = ParamWord(node2c, 0x6C) == 0x11;
		const float pitchRateRaw = cubeLookDown * Scene::RealTimePassed * (editorMode ? 2.0f : 1.0f) +
		                           (0.0f - Scene::RealTimePassed * (editorMode ? 2.0f : 1.0f)) * cubeLookUp;
		float pitchRate = pitchRateRaw;
		{
			uint32_t pollWord = 0;
			PollWord_869E80(cache398, 6, pollWord);
			if (pollWord != 0)
				pitchRate = 0.0f - pitchRate;
		}
		const float yawFactor = editorMode ? 2.0f : 5.0f;
		float yawRate = cubeLookRight * Scene::RealTimePassed * yawFactor +
		                (0.0f - Scene::RealTimePassed * yawFactor) * cubeLookLeft;
		{
			uint32_t pollWord = 0;
			PollWord_869E80(cache398, 5, pollWord);
			if (pollWord != 0)
				yawRate = 0.0f - yawRate;
		}
		float vecX = ParamFloat(node, 0x128);
		float vecY = ParamFloat(node, 0x12C);
		float vecZ = ParamFloat(node, 0x130);
		vecY = vecY + yawRate;
		node->_86B4B0(0x44);
		SetParamFloat3(node, 0x128, vecX, vecY, vecZ);
		vecY = ClampFloat(vecY, editorMode ? -0.9424779f : -1.8849558f,
		                          editorMode ? 0.9424779f : 1.8849558f);
		node->_86B4B0(0x44);
		SetParamFloat3(node, 0x128, vecX, vecY, vecZ);
		vecX = vecX + pitchRate;
		node->_86B4B0(0x44);
		SetParamFloat3(node, 0x128, vecX, vecY, vecZ);
		vecX = ClampFloat(vecX, -0.7853982f, 0.7853982f);
		node->_86B4B0(0x44);
		SetParamFloat3(node, 0x128, vecX, vecY, vecZ);
		if (!editorMode)
		{
			const float gx = ParamFloat(node34, 0x108);
			const float gy = ParamFloat(node34, 0x10C);
			const float gz = ParamFloat(node34, 0x110);
			if (gx * gx + gy * gy + gz * gz > 0.0f &&
			    pressureLookUp == 0.0f && pressureLookDown == 0.0f)
			{
				const float decay = 1.0f - Scene::TimePassed;
				node->_86B4B0(0x44);
				vecX = ParamFloat(node, 0x128) * decay;
				vecY = ParamFloat(node, 0x12C) * decay;
				vecZ = ParamFloat(node, 0x130) * decay;
				SetParamFloat3(node, 0x128, vecX, vecY, vecZ);
				if (vecX * vecX + vecY * vecY + vecZ * vecZ < 0.01f)
				{
					node->_86B4B0(0x44);
					Vector4f zero2(0.0f, 0.0f, 0.0f, 0.0f);
					if (tBuiltin)
						tBuiltin->GetZeroVector(zero2);
					vecX = zero2.x;
					vecY = zero2.y;
					vecZ = zero2.z;
					SetParamFloat3(node, 0x128, vecX, vecY, vecZ);
				}
			}
		}
		if (node28)
			node28->_86B4B0(0x12);
		SetParamFloat3(node28, 0x5C, ParamFloat(node, 0x128), ParamFloat(node, 0x12C), ParamFloat(node, 0x130));
		if (ParamWord(node34, 0x294) == 3)
		{
			const float decay = 1.0f - Scene::TimePassed;
			node->_86B4B0(0x44);
			vecX = ParamFloat(node, 0x128) * decay;
			vecY = ParamFloat(node, 0x12C) * decay;
			vecZ = ParamFloat(node, 0x130) * decay;
			SetParamFloat3(node, 0x128, vecX, vecY, vecZ);
			if (vecX * vecX + vecY * vecY + vecZ * vecZ < 0.001f)
			{
				node->_86B4B0(0x44);
				Vector4f zero2(0.0f, 0.0f, 0.0f, 0.0f);
				if (tBuiltin)
					tBuiltin->GetZeroVector(zero2);
				SetParamFloat3(node, 0x128, zero2.x, zero2.y, zero2.z);
			}
		}
	}

	//  Purpose: mouse-mode aim updater (native helper @0x73F7E0,
	//  called from Handler_740560 with (thread, 0); second arg
	//  unread) on the current node's params: decay the run timer
	//  at params+0x4C (markers 0xD..0x10) from
	//  IsControlDown/Pressed (@925880/_925370 on run id
	//  params+0x6C, bail on a saved callstack ref after the first
	//  poll), override speed to -4.0f when run_backwards
	//  (params+0x70) is down with run not down, build the aim
	//  vec from aim_up/down (+-1 z) and aim_left/right (+-1 x,
	//  clearing the timer words) down polls (@925880 on
	//  params+0x5C..0x68), store it at the params+0x2C node's
	//  params+0x54 (marker 0xD) and its x into that node's
	//  params+0x44 (marker 0xB; speed into z), run
	//  Helper_73ED40 (mouse deltas into params+0x44/+0x48), then
	//  convert the mouse deltas x180 to yaw/pitch (node2c
	//  params+0x50 marker 0xC; node34 params+0x24 scaled by
	//  Common84+0xA4 marker 0; node28 params+0x74 vec marker
	//  0x14; Cache+0x398 polls 5/6 flip signs), advance and
	//  clamp the params+0x128 aim vec (y +-1.8849558, x
	//  +-0.9424779, markers 0x44) by the RealTimePassed-scaled
	//  deltas, copy it to node28 params+0x5C (marker 0x12), and
	//  finally fire weapon-select send -25 {n} to the
	//  params+0x24 node for the first pressed select control
	//  (params+0xCC..0xE8 via _925370 then IsControlPressed
	//  @7231F0; n = 1,2,3,4,5,6,8,7 in native check order).
	static void Helper_73F7E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		Node* const setup = ParamNode(node, 0x18);
		Node* const node2c = ParamNode(node, 0x2C);
		Node* const node28 = ParamNode(node, 0x28);
		Node* const node34 = ParamNode(node, 0x34);
		Node* const cache398 = ParamNode(CacheScriptNode, 0x398);
		node->_86B4B0(0xD);
		float timer = ParamFloat(node, 0x4C) - Scene::RealTimePassed * 4.0f;
		SetParamFloat(node, 0x4C, timer);
		if (timer < 0.0f)
		{
			node->_86B4B0(0xD);
			SetParamFloat(node, 0x4C, 0.0f);
			node->_86B4B0(0xE);
			SetParamWord(node, 0x50, 0);
			node->_86B4B0(0xF);
			SetParamWord(node, 0x54, 0);
		}
		float speed = 0.0f;
		if (ParamWord(node, 0x58) != 0)
		{
			node->_86B4B0(0x10);
			SetParamWord(node, 0x58, 0);
			speed = 9.0f;
		}
		const bool downRun = setup ? SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x6C)) : false;
		if (thread->HasCallStackRef())
			return;
		const bool pressedRun = setup ? SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0x6C)) : false;
		if (!pressedRun && downRun)
		{
			if (ParamWord(node, 0x50) == 0)
			{
				node->_86B4B0(0x10);
				speed = 6.0f;
				SetParamWord(node, 0x58, 0);
			}
			else
			{
				node->_86B4B0(0xD);
				SetParamFloat(node, 0x4C, Scene::TimePassed * 5.0f + ParamFloat(node, 0x4C));
				node->_86B4B0(0x10);
				SetParamWord(node, 0x58, 1);
				speed = 9.0f;
			}
		}
		else if (pressedRun)
		{
			node->_86B4B0(0xD);
			timer = ParamFloat(node, 0x4C) + 1.0f;
			SetParamFloat(node, 0x4C, timer);
			if (timer <= 1.0f)
			{
				speed = 6.0f;
				node->_86B4B0(0x10);
				SetParamWord(node, 0x58, 0);
			}
			else
			{
				node->_86B4B0(0xD);
				SetParamFloat(node, 0x4C, 1.0f);
				node->_86B4B0(0xE);
				SetParamWord(node, 0x50, 1);
				speed = 9.0f;
				node->_86B4B0(0x10);
				SetParamWord(node, 0x58, 1);
			}
		}
		const bool downBackwards = setup ? SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x70)) : false;
		if (downBackwards && !downRun)
			speed = -4.0f;
		if (node2c)
			node2c->_86B4B0(0xB);
		SetParamFloat3(node2c, 0x44, 0.0f, ParamFloat(node2c, 0x48), ParamFloat(node2c, 0x4C));
		if (node2c)
			node2c->_86B4B0(0xB);
		SetParamFloat3(node2c, 0x44, ParamFloat(node2c, 0x44), ParamFloat(node2c, 0x48), speed);

		float aimX = 0.0f;
		float aimY = 0.0f;
		float aimZ = 0.0f;
		const bool downAimUp = setup ? SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x5C)) : false;
		if (downAimUp)
			aimZ = aimZ + 1.0f;
		else
		{
			const bool downAimDown = setup ? SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x60)) : false;
			if (downAimDown)
				aimZ = aimZ - 1.0f;
		}
		const bool downAimLeft = setup ? SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x64)) : false;
		if (downAimLeft)
		{
			aimX = aimX - 1.0f;
			node->_86B4B0(0xD);
			SetParamFloat(node, 0x4C, 0.0f);
			node->_86B4B0(0xE);
			SetParamWord(node, 0x50, 0);
			node->_86B4B0(0xF);
			SetParamWord(node, 0x54, 0);
		}
		const bool downAimRight = setup ? SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x68)) : false;
		if (downAimRight)
		{
			aimX = aimX + 1.0f;
			node->_86B4B0(0xD);
			SetParamFloat(node, 0x4C, 0.0f);
			node->_86B4B0(0xE);
			SetParamWord(node, 0x50, 0);
			node->_86B4B0(0xF);
			SetParamWord(node, 0x54, 0);
		}
		if (node2c)
			node2c->_86B4B0(0xD);
		SetParamFloat3(node2c, 0x54, aimX, aimY, aimZ);
		if (node2c)
			node2c->_86B4B0(0xB);
		SetParamFloat3(node2c, 0x44, aimX, ParamFloat(node2c, 0x48), ParamFloat(node2c, 0x4C));
		int flagWord = 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_73ED40(thread, &flagWord);
		if (thread->HasCallStackRef())
			return;
		float yaw = ParamFloat(node, 0x44) * 180.0f;
		{
			uint32_t pollWord = 0;
			PollWord_869E80(cache398, 5, pollWord);
			if (pollWord != 0)
				yaw = 0.0f - yaw;
		}
		if (node2c)
			node2c->_86B4B0(0xC);
		SetParamFloat(node2c, 0x50, yaw);
		const float commonScale = ParamFloat(ParamNode(CommonScriptNode, 0x84), 0xA4);
		if (node34)
			node34->_86B4B0(0);
		SetParamFloat(node34, 0x24, commonScale * yaw);
		float pitch = ParamFloat(node, 0x48) * 180.0f;
		float pitchStored = pitch;
		{
			uint32_t pollWord = 0;
			PollWord_869E80(cache398, 6, pollWord);
			if (pollWord != 0)
				pitchStored = 0.0f - pitch;
		}
		if (node28)
			node28->_86B4B0(0x14);
		SetParamFloat3(node28, 0x74, 0.0f, pitchStored, 0.0f);
		float pitchRate = ParamFloat(node, 0x48) * Scene::RealTimePassed;
		{
			uint32_t pollWord = 0;
			PollWord_869E80(cache398, 6, pollWord);
			if (pollWord != 0)
				pitchRate = 0.0f - pitchRate;
		}
		float yawRate = ParamFloat(node, 0x44) * Scene::RealTimePassed;
		{
			uint32_t pollWord = 0;
			PollWord_869E80(cache398, 5, pollWord);
			if (pollWord != 0)
				yawRate = 0.0f - yawRate;
		}
		float vecX = ParamFloat(node, 0x128);
		float vecY = ParamFloat(node, 0x12C);
		float vecZ = ParamFloat(node, 0x130);
		vecY = vecY + yawRate;
		node->_86B4B0(0x44);
		SetParamFloat3(node, 0x128, vecX, vecY, vecZ);
		vecY = ClampFloat(vecY, -1.8849558f, 1.8849558f);
		node->_86B4B0(0x44);
		SetParamFloat3(node, 0x128, vecX, vecY, vecZ);
		vecX = vecX + pitchRate;
		node->_86B4B0(0x44);
		SetParamFloat3(node, 0x128, vecX, vecY, vecZ);
		vecX = ClampFloat(vecX, -0.9424779f, 0.9424779f);
		node->_86B4B0(0x44);
		SetParamFloat3(node, 0x128, vecX, vecY, vecZ);
		if (node28)
			node28->_86B4B0(0x12);
		SetParamFloat3(node28, 0x5C, ParamFloat(node, 0x128), ParamFloat(node, 0x12C), ParamFloat(node, 0x130));

		Node* const node24 = ParamNode(node, 0x24);
		static const int selectOffsetsPressed[] = { 0xCC, 0xD0, 0xD4 };
		static const uint32_t selectValuesPressed[] = { 1, 2, 3 };
		for (int i = 0; i < 3; ++i)
		{
			const bool pressed = setup ? SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, selectOffsetsPressed[i])) : false;
			if (pressed)
			{
				uint32_t buf[1] = { selectValuesPressed[i] };
				SendScript_869E60(node24, -25, buf);
				return;
			}
		}
		static const int selectOffsetsDown[] = { 0xD8, 0xDC, 0xE0, 0xE4, 0xE8 };
		static const uint32_t selectValuesDown[] = { 4, 5, 6, 8, 7 };
		for (int i = 0; i < 5; ++i)
		{
			uint32_t buf[2] = { 0, ParamWord(node, selectOffsetsDown[i]) };
			if (setup)
				SetupReceiver(setup)->IsControlPressed_7231F0((int*)buf);
			if ((int)buf[0] != 0)
			{
				uint32_t selBuf[1] = { selectValuesDown[i] };
				SendScript_869E60(node24, -25, selBuf);
				return;
			}
		}
	}

	//  Purpose: main input thread handler @0x740560 (thread
	//  handler for methods 0x18A/0x427/0x428/0x429; AddLocal x21:
	//  tTRUTH, tTRUTH, tNUMBER, tNUMBER, tNUMBER, tTRUTH, tTRUTH,
	//  tTRUTH, tTRUTH, tEntity, tNUMBER, tTRUTH, tTRUTH, tNUMBER,
	//  tEntity, tEntity, tTRUTH, tTRUTH, tNUMBER, tTRUTH, tTRUTH;
	//  objdump + Ghidra pseudocode cross-checked): case 0 zeroes
	//  locals 0..8 (local4 = 0.05f), clears params+0x144, triggers
	//  0x295 on the Cache264+0x10 node, gates 1/2 poll its
	//  properties 4/0 and trigger 0x399/0x22D on the results,
	//  gate 3 sends -25 to the params+0x3C node's params+0x54
	//  node when present, gate 4 clears the aim/target params
	//  (markers 9/0xA/0x4E/0x4F/0x53/0x44/0x48), sets
	//  params+0x140 from IsControlDown (@610000, shoot id
	//  params+0x94), caches the Common+0x84 node and its
	//  property 0xF5 into locals 14/15, then frame-parks at
	//  state 5. The per-frame chain (entered via the gate-6
	//  break, gate 0x37, or the gate-0x2D params+0x170==0 break)
	//  runs Helper_73DC70 in pressure mode (Cache+0xA8 != 2 or
	//  editor active) or Helper_73F7E0 in mouse mode, derives
	//  local20 from the aim pressures, then the
	//  scatter/use/jump/reload/power-up/weapon control sends
	//  to the params+0x24/+0x28/+0x2C/+0x30/+0x38 nodes with a
	//  gate between sends, parks at state 0x2C, and the tail
	//  gates 0x2D..0x37 send the teardown sequence (-45/-36/
	//  -17/-38) parking at states 0x32/0x34/0x36. Gate -1 pops
	//  (stack size -= 21), gate 1 is a plain return. All temp
	//  buffers are predeclared before the state switch so the
	//  gate labels can sit inside their native conditional
	//  blocks (goto into a block crosses no initialization).
	static void Handler_740560(ScriptThread* thread)
	{
		Node* const node = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!thread)
			return;
		Node* const setup = ParamNode(node, 0x18);
		Node* const node24 = ParamNode(node, 0x24);
		Node* const node28 = ParamNode(node, 0x28);
		Node* const node2c = ParamNode(node, 0x2C);
		Node* const node30 = ParamNode(node, 0x30);
		Node* const node38 = ParamNode(node, 0x38);
		Node* const cache264_10 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
		Node* const cache254_38 = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x38);
		Node* const cache254_2c = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2C);
		Node* const common84 = ParamNode(CommonScriptNode, 0x84);
		Node* common84_4c = nullptr;
		Node* cache254_2cNode = nullptr;
		auto localFloat = [&](int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto popTail = [&]() {
			for (int i = 0; i < 21; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!thread->HasCallStackRef())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		uint32_t buf[2] = { 0, 0 };
		uint32_t buf3[3] = { 0, 0, 0 };
		uint32_t pollWord = 0;
		uint32_t propWord = 0;
		float pressureTmp = 0.0f;
		float pressureTmp2 = 0.0f;
		bool downTmp = false;
		bool pressedA4Tmp = false;
		float pressureTmp3 = 0.0f;
		float pressureTmp4 = 0.0f;
		float vecTmpX = 0.0f;
		float vecTmpY = 0.0f;
		float vecTmpZ = 0.0f;
		uint32_t cacheA8Tmp = 0;
		bool usePressureModeTmp = false;
		Vector4f zeroVecTmp(0.0f, 0.0f, 0.0f, 0.0f);
		const int state = thread->CurrentStackState();
		if (state < 0 || state > 0x37)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto block0;
		case 1: goto gate_01;
		case 2: goto gate_02;
		case 3: goto gate_03;
		case 4: goto gate_04;
		case 5:
		case 6: goto gate_06;
		case 7: goto gate_07;
		case 8: goto gate_08;
		case 9: goto gate_09;
		case 10: goto gate_0a;
		case 11: goto gate_0b;
		case 12: goto gate_0c;
		case 13: goto gate_0d;
		case 14: goto gate_0e;
		case 15: goto gate_0f;
		case 16: goto gate_10;
		case 17: goto gate_11;
		case 18: goto gate_12;
		case 19: goto gate_13;
		case 20: goto gate_14;
		case 21: goto gate_15;
		case 22: goto gate_16;
		case 23: goto gate_17;
		case 24: goto gate_18;
		case 25: goto gate_19;
		case 26: goto gate_1a;
		case 27: goto gate_1b;
		case 28: goto gate_1c;
		case 29: goto gate_1d;
		case 30: goto gate_1e;
		case 31: goto gate_1f;
		case 32: goto gate_20;
		case 33: goto gate_21;
		case 34: goto gate_22;
		case 35: goto gate_23;
		case 36: goto gate_24;
		case 37: goto gate_25;
		case 38: goto gate_26;
		case 39: goto gate_27;
		case 40: goto gate_28;
		case 41: goto gate_29;
		case 42: goto gate_2a;
		case 43: goto gate_2b;
		case 44:
		case 45: goto gate_2d;
		case 46: goto gate_2e;
		case 47: goto gate_2f;
		case 48: goto gate_30;
		case 49: goto gate_31;
		case 50:
		case 51: goto gate_33;
		case 52:
		case 53: goto gate_35;
		case 54:
		case 55: goto gate_37;
		}
	block0:
		thread->AdjustStackSize(21);
		if (node)
			node->_86B4B0(0x49);
		SetParamWord(node, 0x144, 0);
		thread->CurrentLocalSlot(2) = 0;
		thread->CurrentLocalSlot(3) = 0;
		thread->CurrentLocalSlot(0) = 0;
		thread->CurrentLocalSlot(1) = 0;
		localFloat(4) = 0.05f;
		thread->CurrentLocalSlot(5) = 0;
		thread->CurrentLocalSlot(6) = 0;
		thread->CurrentLocalSlot(7) = 0;
		thread->CurrentLocalSlot(8) = 0;
		pollWord = (uint32_t)(uintptr_t)cache264_10;
		if (cache264_10)
			cache264_10->TriggerGlobalScript(0x295, nullptr);
	gate_01:
		if (!gate(1))
			return;
		PollWord_869E80(cache264_10, 4, pollWord);
		if (Node* const pollNode = (Node*)(uintptr_t)pollWord)
			pollNode->TriggerGlobalScript(0x399, nullptr);
	gate_02:
		if (!gate(2))
			return;
		PollWord_869E80(cache264_10, 0, pollWord);
		if (Node* const pollNode = (Node*)(uintptr_t)pollWord)
			pollNode->TriggerGlobalScript(0x22D, nullptr);
	gate_03:
		if (!gate(3))
			return;
		if (ParamWord(node, 0x3C) != 0 && ParamWord(ParamNode(node, 0x3C), 0x54) != 0)
		{
			SendScript_869E60(ParamNode(ParamNode(node, 0x3C), 0x54), -25, nullptr);
		gate_04:
			if (!gate(4))
				return;
		}
		if (node)
			node->_86B4B0(9);
		SetParamWord(node, 0x3C, 0);
		if (node)
			node->_86B4B0(10);
		SetParamWord(node, 0x40, 0);
		if (node)
			node->_86B4B0(0x4E);
		SetParamWord(node, 0x158, 0);
		if (node)
			node->_86B4B0(0x4F);
		SetParamWord(node, 0x15C, 0);
		if (node)
			node->_86B4B0(0x53);
		SetParamWord(node, 0x16C, 0);
		if (node)
			node->_86B4B0(0x44);
		{
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			SetParamFloat3(node, 0x128, zeroVec.x, zeroVec.y, zeroVec.z);
		}
		thread->CurrentLocalSlot(10) = 0;
		if (node)
			node->_86B4B0(0x48);
		SetParamWord(node, 0x140, 1);
		buf[0] = 0; buf[1] = ParamWord(node, 0x94);
		if (setup)
			SetupReceiver(setup)->IsControlDown_610000((int*)buf);
		if ((int)buf[0] != 0)
		{
			if (node)
				node->_86B4B0(0x48);
			SetParamWord(node, 0x140, 0);
		}
		thread->CurrentLocalSlot(14) = (int)(uintptr_t)common84;
		propWord = (uint32_t)(uintptr_t)common84;
		if (common84)
			common84->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propWord);
		thread->CurrentLocalSlot(15) = (int)propWord;
		thread->SetCurrentStackState(5);
		goto labFramePark740560;
	gate_06:
		if (!gate(6))
			return;
		if (node)
			node->_86B4B0(0xD);
		SetParamFloat(node, 0x4C, 0.0f);
		if (node)
			node->_86B4B0(0xE);
		SetParamWord(node, 0x50, 1);
		if (node)
			node->_86B4B0(0xF);
		SetParamWord(node, 0x54, 0);
		if (node)
			node->_86B4B0(0x10);
		SetParamWord(node, 0x58, 0);
		thread->CurrentLocalSlot(17) = 0;
		localFloat(18) = 0.0f;
		thread->CurrentLocalSlot(19) = 0;
		goto commonChain;
	gate_37:
		if (!gate(0x37))
			return;
		goto commonChain;
	commonChain:
		{
			cacheA8Tmp = ParamWord(CacheScriptNode, 0xA8);
			usePressureModeTmp = cacheA8Tmp != 2;
			if (!usePressureModeTmp)
			{
				bool editorActive = false;
				if (tBuiltin)
					tBuiltin->GetEditorActive(&editorActive);
				usePressureModeTmp = editorActive;
			}
			if (usePressureModeTmp)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_73DC70(thread, nullptr);
			gate_07:
				if (!gate(7))
					return;
				pressureTmp = setup ? SetupReceiver(setup)->GetControlRealPressure_Impl_925460(ControlIdAsNumber(node, 0x64)) : 0.0f;
				if (pressureTmp > 0.65f)
				{
					thread->CurrentLocalSlot(20) = 1;
				}
				else
				{
					pressureTmp = setup ? SetupReceiver(setup)->GetControlRealPressure_Impl_925460(ControlIdAsNumber(node, 0x68)) : 0.0f;
					thread->CurrentLocalSlot(20) = pressureTmp > 0.65f ? 1 : 0;
				}
			gate_08:
				if (!gate(8))
					return;
			}
			else
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_73F7E0(thread, nullptr);
			gate_09:
				if (!gate(9))
					return;
				buf[0] = 0; buf[1] = ParamWord(node, 0x64);
				if (setup)
					SetupReceiver(setup)->IsControlDown_610000((int*)buf);
				if ((int)buf[0] == 0)
				{
					buf[0] = 0; buf[1] = ParamWord(node, 0x68);
					if (setup)
						SetupReceiver(setup)->IsControlDown_610000((int*)buf);
					thread->CurrentLocalSlot(20) = (int)buf[0] != 0 ? 1 : 0;
				}
				else
				{
					thread->CurrentLocalSlot(20) = 1;
				}
			gate_0a:
				if (!gate(10))
					return;
			}
		}
		buf[0] = 0; buf[1] = ParamWord(node, 0x88);
		if (setup)
			SetupReceiver(setup)->IsControlDown_610000((int*)buf);
		if ((int)buf[0] != 0 && thread->CurrentLocalSlot(19) == 0)
		{
			buf[0] = 0; buf[1] = ParamWord(node, 0x6C);
			if (setup)
				SetupReceiver(setup)->IsControlDown_610000((int*)buf);
			if ((int)buf[0] == 0 || thread->CurrentLocalSlot(20) != 0)
			{
				buf[0] = 0; buf[1] = ParamWord(node, 0x70);
				if (setup)
					SetupReceiver(setup)->IsControlDown_610000((int*)buf);
				if ((int)buf[0] == 0 || thread->CurrentLocalSlot(20) != 0)
				{
					buf[0] = 0; buf[1] = ParamWord(node, 0x64);
					if (setup)
						SetupReceiver(setup)->IsControlDown_610000((int*)buf);
					if ((int)buf[0] == 0)
					{
						buf[0] = 0; buf[1] = ParamWord(node, 0x68);
						if (setup)
							SetupReceiver(setup)->IsControlDown_610000((int*)buf);
						if ((int)buf[0] != 0)
						{
							thread->CurrentLocalSlot(19) = 1;
							SendScript_869E60(node2c, -42, nullptr);
						gate_0e:
							if (!gate(14))
								return;
						}
					}
					else
					{
						thread->CurrentLocalSlot(19) = 1;
						SendScript_869E60(node2c, -41, nullptr);
					gate_0d:
						if (!gate(13))
							return;
					}
				}
				else
				{
					thread->CurrentLocalSlot(19) = 1;
					SendScript_869E60(node2c, -40, nullptr);
				gate_0c:
					if (!gate(12))
						return;
				}
			}
			else
			{
				thread->CurrentLocalSlot(19) = 1;
				SendScript_869E60(node2c, -39, nullptr);
			gate_0b:
				if (!gate(11))
					return;
			}
		}
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0x88)))
		{
			SendScript_869E60(node2c, -43, nullptr);
		gate_0f:
			if (!gate(15))
				return;
		}
		if (setup && SetupReceiver(setup)->IsControlReleased_Impl_9253C0(ControlIdAsNumber(node, 0x88)))
			thread->CurrentLocalSlot(19) = 0;
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0x98)))
		{
			if (ParamWord(node, 0x134) == 0)
			{
				if (ParamWord(node, 0x138) == 0 || ParamWord(node38, 0x20) == 3)
				{
					SendScript_869E60(node28, -15, nullptr);
				gate_12:
					if (!gate(18))
						return;
				}
				else
				{
					if (node)
						node->_86B4B0(0x46);
					SetParamWord(node, 0x138, 0);
					common84_4c = ParamNode(common84, 0x4C);
					SendScript_869E60(common84_4c, -22, nullptr);
				gate_10:
					if (!gate(16))
						return;
					buf[0] = 19; buf[1] = 0;
					SendScript_869E60(node24, -26, buf);
				gate_11:
					if (!gate(17))
						return;
					thread->CurrentLocalSlot(12) = 1;
				}
			}
			else
			{
				buf[0] = 0; buf[1] = ParamWord(node, 0x90);
				if (setup)
					SetupReceiver(setup)->IsControlDown_610000((int*)buf);
				if ((int)buf[0] == 0)
				{
					if (node)
						node->_86B4B0(0x45);
					SetParamWord(node, 0x134, 0);
					thread->CurrentLocalSlot(11) = 1;
					buf3[0] = 1; buf3[1] = 0; buf3[2] = 0;
					SendScript_869E60(node24, -28, buf3);
				gate_13:
					if (!gate(19))
						return;
				}
			}
		}
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0x84)))
		{
			if (ParamWord(node, 0x134) == 0 && thread->CurrentLocalSlot(11) == 0 &&
			    thread->CurrentLocalSlot(12) == 0 && ParamWord(node, 0x138) == 0 &&
			    ParamWord(node, 0x148) == 0 && ParamWord(node2c, 0x6C) != 0x33)
			{
				SendScript_869E60(node2c, -44, nullptr);
			gate_14:
				if (!gate(20))
					return;
			}
			thread->CurrentLocalSlot(11) = 0;
			thread->CurrentLocalSlot(12) = 0;
		}
		if (node30)
			node30->_86B4B0(0xF);
		SetParamFloat(node30, 0x54, 0.0f);
		downTmp = setup ? SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x94)) : false;
		if (downTmp && ParamWord(node, 0x140) != 0)
		{
			cache254_2cNode = cache254_2c;
			if (cache254_2cNode)
				cache254_2cNode->_86B4B0(0xD);
			SetParamWord(cache254_2cNode, 0x4C, 0);
			SendScript_869E60(node28, -32, nullptr);
		gate_15:
			if (!gate(21))
				return;
			if (node30)
				node30->_86B4B0(0xF);
			SetParamFloat(node30, 0x54, 1.0f);
		}
		if (setup && SetupReceiver(setup)->IsControlReleased_Impl_9253C0(ControlIdAsNumber(node, 0x94)))
		{
			if (node)
				node->_86B4B0(0x48);
			SetParamWord(node, 0x140, 1);
			SendScript_869E60(node28, -38, nullptr);
		gate_16:
			if (!gate(22))
				return;
		}
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xAC)) &&
		    ParamWord(node, 0x134) == 0)
		{
			SendScript_869E60(node24, -29, nullptr);
		gate_17:
			if (!gate(23))
				return;
			if (ParamWord(node30, 8) == 0)
			{
				SendScript_869E60(node28, -20, nullptr);
			gate_18:
				if (!gate(24))
					return;
			}
		}
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xC0)))
		{
			if (ParamWord(node, 0x134) == 0)
			{
				if (ParamWord(node, 0x138) == 0 || ParamWord(node38, 0x20) == 3)
				{
					SendScript_869E60(node28, -18, nullptr);
				gate_1b:
					if (!gate(27))
						return;
				}
				else
				{
					if (node)
						node->_86B4B0(0x46);
					SetParamWord(node, 0x138, 0);
					common84_4c = ParamNode(common84, 0x4C);
					SendScript_869E60(common84_4c, -22, nullptr);
				gate_19:
					if (!gate(25))
						return;
					buf[0] = 18; buf[1] = 0;
					SendScript_869E60(node24, -26, buf);
				gate_1a:
					if (!gate(26))
						return;
				}
			}
			else
			{
				buf[0] = 0; buf[1] = ParamWord(node, 0x90);
				if (setup)
					SetupReceiver(setup)->IsControlDown_610000((int*)buf);
				if ((int)buf[0] == 0)
				{
					if (node)
						node->_86B4B0(0x45);
					SetParamWord(node, 0x134, 0);
					buf3[0] = 2; buf3[1] = 0; buf3[2] = 1;
					SendScript_869E60(node24, -28, buf3);
				gate_1c:
					if (!gate(28))
						return;
				}
			}
		}
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xA8)) &&
		    localFloat(13) == 0.0f)
		{
			SendScript_869E60(node24, -31, nullptr);
		gate_1d:
			if (!gate(29))
				return;
			localFloat(13) = 0.1f;
		}
		{
			pressedA4Tmp = setup ? SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xA4)) : false;
			if (!pressedA4Tmp || localFloat(13) != 0.0f)
			{
				if (localFloat(13) > 0.0f)
				{
					float decayed = localFloat(13) - Scene::RealTimePassed;
					if (decayed < 0.0f)
						decayed = 0.0f;
					if (decayed > 0.1f)
						decayed = 0.1f;
					localFloat(13) = decayed;
				}
			}
			else
			{
				SendScript_869E60(node24, -33, nullptr);
			gate_1e:
				if (!gate(30))
					return;
				localFloat(13) = 0.1f;
			}
		}
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xB0)))
		{
			pressureTmp = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0xB0)) : 0.0f;
			pressureTmp2 = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0xB8)) : 0.0f;
			if (pressureTmp2 < pressureTmp)
			{
				SendScript_869E60(node38, -22, nullptr);
			gate_1f:
				if (!gate(31))
					return;
			}
		}
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xB4)))
		{
			pressureTmp = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0xB4)) : 0.0f;
			pressureTmp2 = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0xB8)) : 0.0f;
			if (pressureTmp2 < pressureTmp)
			{
				SendScript_869E60(node38, -21, nullptr);
			gate_20:
				if (!gate(32))
					return;
			}
		}
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xB8)) &&
		    ParamWord(cache254_38, 4) == 0)
		{
			pressureTmp = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0xB8)) : 0.0f;
			pressureTmp2 = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0xB4)) : 0.0f;
			pressureTmp3 = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0xB8)) : 0.0f;
			pressureTmp4 = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0xB0)) : 0.0f;
			if (pressureTmp2 < pressureTmp && pressureTmp4 < pressureTmp3)
			{
				SendScript_869E60(node38, -18, nullptr);
			gate_21:
				if (!gate(33))
					return;
			}
		}
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0x90)))
		{
			if (ParamWord(node, 0x134) == 0)
			{
				if (node)
					node->_86B4B0(0x46);
				SetParamWord(node, 0x138, 1);
				if (node)
					node->_86B4B0(0x47);
				SetParamFloat(node, 0x13C, 0.3f);
				SendScript_869E60(node24, -35, nullptr);
			gate_22:
				if (!gate(34))
					return;
			}
			else
			{
				buf[0] = 0; buf[1] = ParamWord(node, 0x8C);
				if (setup)
					SetupReceiver(setup)->IsControlDown_610000((int*)buf);
				if ((int)buf[0] == 0)
				{
					if (node)
						node->_86B4B0(0x45);
					SetParamWord(node, 0x134, 0);
					buf3[0] = 3; buf3[1] = 0; buf3[2] = 0;
					SendScript_869E60(node24, -28, buf3);
				gate_23:
					if (!gate(35))
						return;
				}
			}
		}
		if (setup && SetupReceiver(setup)->IsControlReleased_Impl_9253C0(ControlIdAsNumber(node, 0x90)))
		{
			SendScript_869E60(node24, -36, nullptr);
		gate_24:
			if (!gate(36))
				return;
		}
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0x8C)))
		{
			if (ParamWord(node, 0x134) == 0)
			{
				if (ParamWord(node, 0x138) == 0 || ParamWord(node38, 0x20) == 3)
				{
					if (node)
						node->_86B4B0(0x45);
					SetParamWord(node, 0x134, 1);
					if (node)
						node->_86B4B0(0x47);
					SetParamFloat(node, 0x13C, 0.3f);
					SendScript_869E60(node30, -12, nullptr);
				gate_27:
					if (!gate(39))
						return;
				}
				else
				{
					if (node)
						node->_86B4B0(0x46);
					SetParamWord(node, 0x138, 0);
					common84_4c = ParamNode(common84, 0x4C);
					SendScript_869E60(common84_4c, -22, nullptr);
				gate_25:
					if (!gate(37))
						return;
					buf[0] = 14; buf[1] = 0;
					SendScript_869E60(node24, -26, buf);
				gate_26:
					if (!gate(38))
						return;
				}
			}
			else
			{
				if (node)
					node->_86B4B0(0x45);
				SetParamWord(node, 0x134, 0);
				buf3[0] = 0; buf3[1] = 0; buf3[2] = 0;
				SendScript_869E60(node24, -28, buf3);
			gate_28:
				if (!gate(40))
					return;
			}
		}
		if (setup && SetupReceiver(setup)->IsControlReleased_Impl_9253C0(ControlIdAsNumber(node, 0x8C)))
		{
			SendScript_869E60(node30, -17, nullptr);
		gate_29:
			if (!gate(41))
				return;
		}
		if (thread->CurrentLocalSlot(17) != 0)
		{
			const float decayed = localFloat(18) - Scene::TimePassed;
			localFloat(18) = decayed;
			if (decayed <= 0.0f)
				thread->CurrentLocalSlot(17) = 0;
		}
		if (node2c)
			node2c->_86B4B0(0x23);
		SetParamWord(node2c, 0xDC, 0);
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0x88)))
		{
			if (thread->CurrentLocalSlot(17) == 0)
			{
				localFloat(18) = 0.3f;
				thread->CurrentLocalSlot(17) = 1;
			}
			else
			{
				if (node2c)
					node2c->_86B4B0(0x23);
				SetParamWord(node2c, 0xDC, 1);
				localFloat(18) = 0.0f;
				thread->CurrentLocalSlot(17) = 0;
				if (Node* const node2c_30 = ParamNode(node2c, 0x30))
					node2c_30->TriggerGlobalScript(0x41D, nullptr);
			gate_2a:
				if (!gate(42))
					return;
			}
		}
		if (ParamFloat(node, 0x13C) > 0.0f)
		{
			if (node)
				node->_86B4B0(0x47);
			const float timer = ParamFloat(node, 0x13C) - Scene::RealTimePassed;
			SetParamFloat(node, 0x13C, timer);
			if (timer <= 0.0f)
			{
				if (node)
					node->_86B4B0(0x47);
				SetParamFloat(node, 0x13C, 0.0f);
				if (node)
					node->_86B4B0(0x45);
				SetParamWord(node, 0x134, 0);
				if (node)
					node->_86B4B0(0x46);
				SetParamWord(node, 0x138, 0);
			}
		}
		{
			vecTmpX = ParamFloat(node2c, 0x44);
			vecTmpY = ParamFloat(node2c, 0x48);
			vecTmpZ = ParamFloat(node2c, 0x4C);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVecTmp);
			if (vecTmpX != zeroVecTmp.x || vecTmpY != zeroVecTmp.y || vecTmpZ != zeroVecTmp.z)
			{
				// @741AC5 wakes the active movement state when its velocity is nonzero.
				if (Node* const movementState = ParamNode(node2c, 0x30))
					movementState->TriggerGlobalScript(0x2ED, nullptr);
			gate_2b:
				if (!gate(43))
					return;
			}
		}
		thread->SetCurrentStackState(0x2C);
		goto labFramePark740560;
	gate_2d:
		if (!gate(45))
			return;
		if (ParamWord(node, 0x170) != 0)
		{
			if (node)
				node->_86B4B0(0x54);
			SetParamWord(node, 0x170, 0);
			SendScript_869E60(node2c, -45, nullptr);
			goto gate_2e;
		}
		goto commonChain;
	gate_2e:
		if (!gate(46))
			return;
		SendScript_869E60(node24, -36, nullptr);
	gate_2f:
		if (!gate(47))
			return;
		SendScript_869E60(node30, -17, nullptr);
	gate_30:
		if (!gate(48))
			return;
		SendScript_869E60(node28, -38, nullptr);
	gate_31:
		if (!gate(49))
			return;
		thread->SetCurrentStackState(0x32);
		goto labFramePark740560;
	gate_33:
		if (!gate(51))
			return;
		thread->SetCurrentStackState(0x34);
		goto labFramePark740560;
	gate_35:
		if (!gate(53))
			return;
		thread->SetCurrentStackState(0x36);
	labFramePark740560:
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Purpose: vehicle/camera input thread handler @0x741E10
	//  (thread handler for methods 0x255/0x428/0x429; AddLocal
	//  x8: tNUMBER x7, tEntity; objdump + Ghidra pseudocode
	//  cross-checked): case 0 clears params+0x144, triggers
	//  0x297 on the Cache264+0x10 node, gate 1 polls its
	//  property 4 and triggers 0x3E3 on the result, gate 2
	//  polls properties 0x18/0x19/0x1A (marker 0xD0 on Cache)
	//  on element 0 of the Cache params+0x3C0 list(entity)
	//  (PerformOperation(10) index model) into locals 5/4/6,
	//  seeds locals 0..3 from local5 and local7 from
	//  params+0x2C, triggers 0x21B {params+0x168 word, node} on
	//  the params+0x2C node, gate 3 polls local7 property 0x28
	//  and stores Handler_740560 when zero (gate 4), then the
	//  params+0x168==0 sends (-13 to params+0x2C, -8 to
	//  params+0x28, store Handler_740560; gates 5..7). Gate 8
	//  follows the params+0x98 pressed send -15. In pressure
	//  mode (Cache+0xA8 != 2 or editor active) the eight axis
	//  branches (aim/look down via @925880 or
	//  IsControlDown @610000 fallbacks) trigger 0x90 (x axes)
	//  or 0x41F (y axes) on the params+0x168 node with
	//  pressure * RealTimePassed * local axis value (sign by
	//  the Cache+0x398 poll 5/6), clamping locals 0..3 between
	//  local5/local4 with local6 decay (gates 9..0x18); in
	//  mouse mode Helper_73ED40 runs (flag word 1) and the
	//  params+0x44/+0x48 mouse deltas drive the same triggers
	//  (gates 0x19..0x1D). Tail (lab42f8f): params+0x94
	//  pressed/released trigger 0x298/0x267 on the
	//  params+0x168 node with sends -32/-33 to the
	//  params+0x2C node (gates 0x1E..0x21), trigger 0x420,
	//  gate 0x22, park at state 0x23. Tail gates 0x24..0x2B
	//  handle params+0x170 teardown and the -13/-8 sends
	//  before rejoining at gate 5. Gate -1 pops (stack size
	//  -= 8). Temp buffers are predeclared before the switch
	//  so gate labels can sit inside their native blocks.
	static void Handler_741E10(ScriptThread* thread)
	{
		Node* const node = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!thread)
			return;
		Node* const setup = ParamNode(node, 0x18);
		Node* const node28 = ParamNode(node, 0x28);
		Node* const node2c = ParamNode(node, 0x2C);
		Node* const node168 = ParamNode(node, 0x168);
		Node* const cache264_10 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
		Node* const cache398 = ParamNode(CacheScriptNode, 0x398);
		auto localFloat = [&](int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto popTail = [&]() {
			for (int i = 0; i < 8; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!thread->HasCallStackRef())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		auto cache3c0Element0 = [&]() -> Node* {
			Node* element = nullptr;
			uint32_t listHandle = ParamWord(CacheScriptNode, 0x3C0);
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType && listHandle)
			{
				uint32_t elementWord = 0;
				int index = 0;
				int* pp[3] = { (int*)&elementWord, &index, (int*)&listHandle };
				listType->PerformOperation(10, pp);
				element = (Node*)(uintptr_t)elementWord;
			}
			return element;
		};
		uint32_t buf[2] = { 0, 0 };
		uint32_t pollWord = 0;
		uint32_t pollSlot = 0;
		float pressureTmp = 0.0f;
		float trigBufFloat = 0.0f;
		int flagWordMouse = 0;
		bool downAxisTmp = false;
		uint32_t cacheA8Tmp = 0;
		bool usePressureModeTmp = false;
		const int state = thread->CurrentStackState();
		if (state < 0 || state > 0x2B)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto block0;
		case 1: goto gate_01;
		case 2: goto gate_02;
		case 3: goto gate_03;
		case 4: goto gate_04;
		case 5: goto gate_05;
		case 6: goto gate_06;
		case 7: goto gate_07;
		case 8: goto gate_08;
		case 9: goto gate_09;
		case 10: goto gate_0a;
		case 11: goto gate_0b;
		case 12: goto gate_0c;
		case 13: goto gate_0d;
		case 14: goto gate_0e;
		case 15: goto gate_0f;
		case 16: goto gate_10;
		case 17: goto gate_11;
		case 18: goto gate_12;
		case 19: goto gate_13;
		case 20: goto gate_14;
		case 21: goto gate_15;
		case 22: goto gate_16;
		case 23: goto gate_17;
		case 24: goto gate_18;
		case 25: goto gate_19;
		case 26: goto gate_1a;
		case 27: goto gate_1b;
		case 28: goto gate_1c;
		case 29: goto gate_1d;
		case 30: goto gate_1e;
		case 31: goto gate_1f;
		case 32: goto gate_20;
		case 33: goto gate_21;
		case 34: goto gate_22;
		case 35:
		case 36: goto gate_24;
		case 37: goto gate_25;
		case 38: goto gate_26;
		case 39:
		case 40: goto gate_28;
		case 41: goto gate_29;
		case 42: goto gate_2a;
		case 43: goto gate_2b;
		}
	block0:
		thread->AdjustStackSize(8);
		if (node)
			node->_86B4B0(0x49);
		SetParamWord(node, 0x144, 0);
		pollSlot = (uint32_t)(uintptr_t)cache264_10;
		if (cache264_10)
			cache264_10->TriggerGlobalScript(0x297, nullptr);
	gate_01:
		if (!gate(1))
			return;
		PollWord_869E80(cache264_10, 4, pollSlot);
		if (Node* const pollNode = (Node*)(uintptr_t)pollSlot)
			pollNode->TriggerGlobalScript(0x3E3, nullptr);
	gate_02:
		if (!gate(2))
			return;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xD0);
		PollWord_869E80(cache3c0Element0(), 0x18, pollWord);
		localFloat(5) = *(const float*)&pollWord;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xD0);
		PollWord_869E80(cache3c0Element0(), 0x19, pollWord);
		localFloat(4) = *(const float*)&pollWord;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xD0);
		PollWord_869E80(cache3c0Element0(), 0x1A, pollWord);
		localFloat(0) = localFloat(5);
		localFloat(3) = localFloat(5);
		localFloat(6) = *(const float*)&pollWord;
		localFloat(1) = localFloat(5);
		localFloat(2) = localFloat(5);
		thread->CurrentLocalSlot(7) = (int)ParamWord(node, 0x2C);
		buf[0] = ParamWord(node, 0x168);
		buf[1] = (uint32_t)(uintptr_t)node;
		if (node2c)
			node2c->TriggerGlobalScript(0x21B, buf);
	gate_03:
		if (!gate(3))
			return;
		PollWord_869E80((Node*)(uintptr_t)thread->CurrentLocalSlot(7), 0x28, pollWord);
		if (pollWord == 0)
		{
			thread->StoreMethodInformation(&Handler_741E10, -1, &Handler_740560,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[29]);
		gate_04:
			if (!gate(4))
				return;
		}
		goto lab4224a;
	gate_24:
		if (!gate(0x24))
			return;
		if (ParamWord(node, 0x170) == 0)
			goto lab4219d;
		if (node)
			node->_86B4B0(0x54);
		SetParamWord(node, 0x170, 0);
		buf[0] = 0; buf[1] = ParamWord(node, 0x94);
		if (setup)
			SetupReceiver(setup)->IsControlDown_610000((int*)buf);
		if (ParamWord(node, 0x168) == 0 || (int)buf[0] != 0)
			goto lab42144;
		if (node168)
			node168->TriggerGlobalScript(0x267, nullptr);
	gate_25:
		if (!gate(0x25))
			return;
		SendScript_869E60(node2c, -33, nullptr);
	gate_26:
		if (!gate(0x26))
			return;
	lab42144:
		thread->SetCurrentStackState(0x27);
		goto labFramePark741E10;
	gate_28:
		if (!gate(0x28))
			return;
	lab4219d:
		if (ParamWord(node2c, 0x6C) != 0x2B)
		{
			SendScript_869E60(node2c, -13, nullptr);
			goto gate_29;
		}
		goto lab4224a;
	gate_29:
		if (!gate(0x29))
			return;
		SendScript_869E60(node28, -8, nullptr);
	gate_2a:
		if (!gate(0x2A))
			return;
		thread->StoreMethodInformation(&Handler_741E10, -1, &Handler_740560,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[29]);
	gate_2b:
		if (!gate(0x2B))
			return;
	lab4224a:
		if (ParamWord(node, 0x168) == 0)
		{
			SendScript_869E60(node2c, -13, nullptr);
		gate_05:
			if (!gate(5))
				return;
			SendScript_869E60(node28, -8, nullptr);
		gate_06:
			if (!gate(6))
				return;
			thread->StoreMethodInformation(&Handler_741E10, -1, &Handler_740560,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[29]);
		gate_07:
			if (!gate(7))
				return;
		}
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0x98)))
		{
			SendScript_869E60(node28, -15, nullptr);
		gate_08:
			if (!gate(8))
				return;
		}
		cacheA8Tmp = ParamWord(CacheScriptNode, 0xA8);
		usePressureModeTmp = cacheA8Tmp != 2;
		if (!usePressureModeTmp)
		{
			bool editorActive = false;
			if (tBuiltin)
				tBuiltin->GetEditorActive(&editorActive);
			usePressureModeTmp = editorActive;
		}
		if (usePressureModeTmp)
		{
			buf[0] = 0; buf[1] = ParamWord(node, 0x7C);
			if (setup)
				SetupReceiver(setup)->IsControlDown_610000((int*)buf);
			if ((int)buf[0] == 0)
			{
				buf[0] = 0; buf[1] = ParamWord(node, 0x64);
				if (setup)
					SetupReceiver(setup)->IsControlDown_610000((int*)buf);
				if ((int)buf[0] != 0)
				{
					PollWord_869E80(cache398, 5, pollWord);
					pressureTmp = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x64)) : 0.0f;
					trigBufFloat = pollWord == 0 ? -(pressureTmp * Scene::RealTimePassed * localFloat(0))
					                             : (pressureTmp * Scene::RealTimePassed * localFloat(0));
					if (node168)
						node168->TriggerGlobalScript(0x90, &trigBufFloat);
					if (pollWord == 0)
					{
					gate_0b:
						if (!gate(11))
							return;
					}
					else
					{
					gate_0c:
						if (!gate(12))
							return;
					}
					localFloat(0) = ClampFloat(localFloat(6) * Scene::RealTimePassed + localFloat(0), localFloat(5), localFloat(4));
				}
				else
				{
					localFloat(0) = localFloat(5);
				}
			}
			else
			{
				PollWord_869E80(cache398, 5, pollWord);
				pressureTmp = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x7C)) : 0.0f;
				trigBufFloat = pollWord == 0 ? -(Scene::RealTimePassed * pressureTmp * localFloat(0))
				                             : (Scene::RealTimePassed * pressureTmp * localFloat(0));
				if (node168)
					node168->TriggerGlobalScript(0x90, &trigBufFloat);
				if (pollWord == 0)
				{
				gate_09:
					if (!gate(9))
						return;
				}
				else
				{
				gate_0a:
					if (!gate(10))
						return;
				}
				localFloat(0) = ClampFloat(localFloat(6) * Scene::RealTimePassed + localFloat(0), localFloat(5), localFloat(4));
			}
			{
				downAxisTmp = setup ? SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x80)) : false;
				if (!downAxisTmp)
				{
					buf[0] = 0; buf[1] = ParamWord(node, 0x68);
					if (setup)
						SetupReceiver(setup)->IsControlDown_610000((int*)buf);
					if ((int)buf[0] != 0)
					{
						PollWord_869E80(cache398, 5, pollWord);
						pressureTmp = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x68)) : 0.0f;
						trigBufFloat = pollWord == 0 ? (pressureTmp * Scene::RealTimePassed * localFloat(1))
						                             : -(pressureTmp * Scene::RealTimePassed * localFloat(1));
						if (node168)
							node168->TriggerGlobalScript(0x90, &trigBufFloat);
						if (pollWord == 0)
						{
						gate_0f:
							if (!gate(15))
								return;
						}
						else
						{
						gate_10:
							if (!gate(16))
								return;
						}
						localFloat(1) = ClampFloat(localFloat(6) * Scene::RealTimePassed + localFloat(1), localFloat(5), localFloat(4));
					}
					else
					{
						localFloat(1) = localFloat(5);
					}
				}
				else
				{
					PollWord_869E80(cache398, 5, pollWord);
					pressureTmp = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x80)) : 0.0f;
					trigBufFloat = pollWord == 0 ? (pressureTmp * Scene::RealTimePassed * localFloat(1))
					                             : -(pressureTmp * Scene::RealTimePassed * localFloat(1));
					if (node168)
						node168->TriggerGlobalScript(0x90, &trigBufFloat);
					if (pollWord == 0)
					{
					gate_0d:
						if (!gate(13))
							return;
					}
					else
					{
					gate_0e:
						if (!gate(14))
							return;
					}
					localFloat(1) = ClampFloat(localFloat(6) * Scene::RealTimePassed + localFloat(1), localFloat(5), localFloat(4));
				}
			}
			{
				downAxisTmp = setup ? SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x78)) : false;
				if (!downAxisTmp)
				{
					buf[0] = 0; buf[1] = ParamWord(node, 0x70);
					if (setup)
						SetupReceiver(setup)->IsControlDown_610000((int*)buf);
					if ((int)buf[0] != 0)
					{
						PollWord_869E80(cache398, 6, pollWord);
						pressureTmp = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x70)) : 0.0f;
						trigBufFloat = pollWord == 0 ? (pressureTmp * Scene::RealTimePassed * localFloat(3))
						                             : -(pressureTmp * Scene::RealTimePassed * localFloat(3));
						if (node168)
							node168->TriggerGlobalScript(0x41F, &trigBufFloat);
						if (pollWord == 0)
						{
						gate_13:
							if (!gate(19))
								return;
						}
						else
						{
						gate_14:
							if (!gate(20))
								return;
						}
						localFloat(3) = ClampFloat(localFloat(6) * Scene::RealTimePassed + localFloat(3), localFloat(5), localFloat(4));
					}
					else
					{
						localFloat(3) = localFloat(5);
					}
				}
				else
				{
					PollWord_869E80(cache398, 6, pollWord);
					pressureTmp = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x78)) : 0.0f;
					trigBufFloat = pollWord == 0 ? (pressureTmp * Scene::RealTimePassed * localFloat(3))
					                             : -(pressureTmp * Scene::RealTimePassed * localFloat(3));
					if (node168)
						node168->TriggerGlobalScript(0x41F, &trigBufFloat);
					if (pollWord == 0)
					{
					gate_11:
						if (!gate(17))
							return;
					}
					else
					{
					gate_12:
						if (!gate(18))
							return;
					}
					localFloat(3) = ClampFloat(localFloat(6) * Scene::RealTimePassed + localFloat(3), localFloat(5), localFloat(4));
				}
			}
			{
				downAxisTmp = setup ? SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x74)) : false;
				if (!downAxisTmp)
				{
					buf[0] = 0; buf[1] = ParamWord(node, 0x6C);
					if (setup)
						SetupReceiver(setup)->IsControlDown_610000((int*)buf);
					if ((int)buf[0] == 0)
					{
						localFloat(2) = localFloat(5);
						goto lab42f8f;
					}
					PollWord_869E80(cache398, 6, pollWord);
					pressureTmp = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x6C)) : 0.0f;
					trigBufFloat = pollWord == 0 ? -(pressureTmp * Scene::RealTimePassed * localFloat(2))
					                             : (pressureTmp * Scene::RealTimePassed * localFloat(2));
					if (node168)
						node168->TriggerGlobalScript(0x41F, &trigBufFloat);
					if (pollWord == 0)
					{
					gate_17:
						if (!gate(23))
							return;
					}
					else
					{
					gate_18:
						if (!gate(24))
							return;
					}
				}
				else
				{
					PollWord_869E80(cache398, 6, pollWord);
					pressureTmp = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x74)) : 0.0f;
					trigBufFloat = pollWord == 0 ? -(pressureTmp * Scene::RealTimePassed * localFloat(2))
					                             : (pressureTmp * Scene::RealTimePassed * localFloat(2));
					if (node168)
						node168->TriggerGlobalScript(0x41F, &trigBufFloat);
					if (pollWord == 0)
					{
					gate_15:
						if (!gate(21))
							return;
					}
					else
					{
					gate_16:
						if (!gate(22))
							return;
					}
				}
				localFloat(2) = ClampFloat(localFloat(6) * Scene::RealTimePassed + localFloat(2), localFloat(5), localFloat(4));
			}
		}
		else
		{
			flagWordMouse = 1;
			ScriptThread::CurrentScriptNode = node;
			Helper_73ED40(thread, &flagWordMouse);
		gate_19:
			if (!gate(25))
				return;
			PollWord_869E80(cache398, 5, pollWord);
			if (pollWord == 0)
			{
				trigBufFloat = ParamFloat(node, 0x44);
				if (node168)
					node168->TriggerGlobalScript(0x90, &trigBufFloat);
			gate_1a:
				if (!gate(26))
					return;
			}
			else
			{
				trigBufFloat = 0.0f - ParamFloat(node, 0x44);
				if (node168)
					node168->TriggerGlobalScript(0x90, &trigBufFloat);
			gate_1b:
				if (!gate(27))
					return;
			}
			if (ParamFloat(node, 0x44) > 0.0f)
			{
				localFloat(0) = localFloat(5);
				localFloat(1) = ParamFloat(node, 0x44);
			}
			else
			{
				localFloat(0) = ParamFloat(node, 0x44);
				localFloat(1) = localFloat(5);
			}
			PollWord_869E80(cache398, 6, pollWord);
			if (pollWord == 0)
			{
				trigBufFloat = ParamFloat(node, 0x48);
				if (node168)
					node168->TriggerGlobalScript(0x41F, &trigBufFloat);
			gate_1c:
				if (!gate(28))
					return;
			}
			else
			{
				trigBufFloat = 0.0f - ParamFloat(node, 0x48);
				if (node168)
					node168->TriggerGlobalScript(0x41F, &trigBufFloat);
			gate_1d:
				if (!gate(29))
					return;
			}
			if (ParamFloat(node, 0x48) > 0.0f)
			{
				localFloat(3) = localFloat(5);
				localFloat(2) = ParamFloat(node, 0x48);
			}
			else
			{
				localFloat(3) = ParamFloat(node, 0x48);
				localFloat(2) = localFloat(5);
			}
		}
	lab42f8f:
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0x94)))
		{
			if (node168)
				node168->TriggerGlobalScript(0x298, nullptr);
		gate_1e:
			if (!gate(30))
				return;
			SendScript_869E60(node2c, -32, nullptr);
		gate_1f:
			if (!gate(31))
				return;
		}
		if (setup && SetupReceiver(setup)->IsControlReleased_Impl_9253C0(ControlIdAsNumber(node, 0x94)))
		{
			if (node168)
				node168->TriggerGlobalScript(0x267, nullptr);
		gate_20:
			if (!gate(32))
				return;
			SendScript_869E60(node2c, -33, nullptr);
		gate_21:
			if (!gate(33))
				return;
		}
		if (node168)
			node168->TriggerGlobalScript(0x420, nullptr);
	gate_22:
		if (!gate(34))
			return;
		thread->SetCurrentStackState(0x23);
	labFramePark741E10:
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Purpose: thread handler @0x743230 (thread handler for
	//  methods 0x255/0x427/0x42A; AddLocal x10: tTRUTH x4,
	//  tNUMBER x4, tTRUTH, tINTEGER; objdump + Ghidra
	//  pseudocode cross-checked against the disasm): the
	//  vehicle/camera drive poll -- case 0 arms params+0x16C,
	//  triggers 0x297 on the Cache264+0x10 node, gate 1/2 polls
	//  its properties 4/0 and triggers 0x3E3/0x22D on the results,
	//  gate 3 sets params+0x1C=3, L0 from the Cache264+0x258
	//  node's params+0x24 node's property 0x10 (1/25/2), zeroes
	//  L1 and the params+0x128 aim vec, then frame-parks at
	//  state 4. Gates 5..0x24 run the per-frame chain (look
	//  pressures cubed into the params+0x128 vec with
	//  Cache+0x398 sign flips, control sends to the
	//  params+0x24/+0x28 nodes, vehicle axis words on the
	//  params+0x40 node, the params+0x13C timer) and frame-park
	//  at state 0x25; gates 0x26..0x28 are the params+0x170
	//  teardown sends (-44 to params+0x28, -38) parking at
	//  state 0x29. Gate -1 pops (stack size -= 10), gate 1 is a
	//  plain return.
	static void Handler_743230(ScriptThread* thread)
	{
		Node* const node = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!thread)
			return;
		Node* const setup = ParamNode(node, 0x18);
		Node* const node24 = ParamNode(node, 0x24);
		Node* const node28 = ParamNode(node, 0x28);
		Node* const node30 = ParamNode(node, 0x30);
		Node* const node40 = ParamNode(node, 0x40);
		Node* const cache264_10 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
		Node* const cache264_258 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x258);
		Node* const cache398 = ParamNode(CacheScriptNode, 0x398);
		auto localFloat = [&](int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto popTail = [&]() {
			for (int i = 0; i < 10; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!thread->HasCallStackRef())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		uint32_t buf[2] = { 0, 0 };
		uint32_t buf2[2] = { 0, 0 };
		uint32_t pair[2] = { 0, 0 };
		uint32_t propWordAC = 0;
		bool havePropAC = true;
		bool down94 = false;
		bool pressedAC = false;
		float pressureTmp = 0.0f;
		float buf0Float = 0.0f;
		Node* cache258 = nullptr;
		auto prop10of28_24 = [&]() -> uint32_t {
			return ParamWord(ParamNode(node28, 0x24), 0x10);
		};
		const int state = thread->CurrentStackState();
		if (state < 0 || state > 0x28)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto block0;
		case 1: goto gate1;
		case 2: goto gate2;
		case 3: goto gate3;
		case 4:
		case 5: goto gate5;
		case 6: goto gate6;
		case 7: goto gate7;
		case 8: goto gate8;
		case 9: goto gate9;
		case 10: goto gate10;
		case 11: goto gate11;
		case 12: goto gate12;
		case 13: goto gate13;
		case 14: goto gate14;
		case 15: goto gate15;
		case 16: goto gate16;
		case 17: goto gate17;
		case 18: goto gate18;
		case 19: goto gate19;
		case 20: goto gate20;
		case 21: goto gate21;
		case 22: goto gate22;
		case 23: goto gate23;
		case 24: goto gate24;
		case 25: goto gate25;
		case 26: goto gate26;
		case 27: goto gate27;
		case 28: goto gate28;
		case 29: goto gate29;
		case 30: goto gate30;
		case 31: goto gate31;
		case 32: goto gate32;
		case 33: goto gate33;
		case 34: goto gate34;
		case 35: goto gate35;
		case 36: goto gate36;
		case 37:
		case 38: goto gate38;
		case 39: goto gate39;
		case 40: goto gate40;
		}
	block0:
		thread->AdjustStackSize(10);
		if (node)
			node->_86B4B0(0x53);
		SetParamWord(node, 0x16C, 1);
		if (cache264_10)
			cache264_10->TriggerGlobalScript(0x297, nullptr);
	gate1:
		if (!gate(1))
			return;
		{
			uint32_t pollSlot = (uint32_t)(uintptr_t)cache264_10;
			PollWord_869E80(cache264_10, 4, pollSlot);
			if (Node* const pollNode = (Node*)(uintptr_t)pollSlot)
				pollNode->TriggerGlobalScript(0x3E3, nullptr);
		}
	gate2:
		if (!gate(2))
			return;
		{
			uint32_t pollSlot = (uint32_t)(uintptr_t)cache264_10;
			PollWord_869E80(cache264_10, 0, pollSlot);
			if (Node* const pollNode = (Node*)(uintptr_t)pollSlot)
				pollNode->TriggerGlobalScript(0x22D, nullptr);
		}
	gate3:
		if (!gate(3))
			return;
		if (node)
			node->_86B4B0(1);
		SetParamWord(node, 0x1C, 3);
		if (ParamWord(cache264_258, 0x24) != 0)
		{
			auto prop10 = [&]() -> uint32_t {
				return ParamWord((Node*)(uintptr_t)ParamWord(cache264_258, 0x24), 0x10);
			};
			if (prop10() != 1 && prop10() != 25 && prop10() != 2)
			{
				thread->CurrentLocalSlot(0) = 0;
				goto lab4341f;
			}
			thread->CurrentLocalSlot(0) = 1;
		}
	lab4341f:
		thread->CurrentLocalSlot(1) = 0;
		if (node)
			node->_86B4B0(0x44);
		{
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			SetParamFloat3(node, 0x128, zeroVec.x, zeroVec.y, zeroVec.z);
		}
		thread->SetCurrentStackState(4);
		goto labFramePark;
	gate5:
		if (!gate(5))
			return;
		goto commonTail;
	commonTail:
		if (ParamWord(node, 0x40) == 0)
			thread->StoreMethodInformation(&Handler_743230, -1, &Handler_740560,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[29]);
	gate6:
		if (!gate(6))
			return;
		if (node)
			node->_86B4B0(0x44);
		{
			const float decay = 1.0f - Scene::RealTimePassed * 2.0f;
			SetParamFloat3(node, 0x128,
			               ParamFloat(node, 0x128) * decay,
			               ParamFloat(node, 0x12C) * decay,
			               ParamFloat(node, 0x130) * decay);
		}
		localFloat(4) = 0.0f;
		localFloat(5) = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x74)) : 0.0f;
	gate7:
		if (!gate(7))
			return;
		localFloat(4) = localFloat(5) * localFloat(5) * localFloat(5) * (0.0f - Scene::RealTimePassed * 3.0f) + localFloat(4);
		localFloat(5) = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x78)) : 0.0f;
	gate8:
		if (!gate(8))
			return;
		localFloat(4) = localFloat(5) * localFloat(5) * localFloat(5) * Scene::RealTimePassed * 3.0f + localFloat(4);
		{
			uint32_t pollWord = 0;
			PollWord_869E80(cache398, 6, pollWord);
			if (pollWord != 0)
				localFloat(4) = 0.0f - localFloat(4);
		}
		localFloat(6) = localFloat(4);
		if (node)
			node->_86B4B0(0x44);
		SetParamFloat3(node, 0x128, ParamFloat(node, 0x128) + localFloat(4), ParamFloat(node, 0x12C), ParamFloat(node, 0x130));
		localFloat(4) = 0.0f;
		localFloat(5) = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x7C)) : 0.0f;
	gate9:
		if (!gate(9))
			return;
		localFloat(4) = localFloat(5) * localFloat(5) * localFloat(5) * (0.0f - Scene::RealTimePassed * 5.0f) + localFloat(4);
		localFloat(5) = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0x80)) : 0.0f;
	gate10:
		if (!gate(10))
			return;
		localFloat(4) = localFloat(5) * localFloat(5) * localFloat(5) * Scene::RealTimePassed * 5.0f + localFloat(4);
		{
			uint32_t pollWord = 0;
			PollWord_869E80(cache398, 5, pollWord);
			if (pollWord != 0)
				localFloat(4) = 0.0f - localFloat(4);
		}
		localFloat(7) = localFloat(4);
		if (node)
			node->_86B4B0(0x44);
		SetParamFloat3(node, 0x128, ParamFloat(node, 0x128), ParamFloat(node, 0x12C) + localFloat(4), ParamFloat(node, 0x130));
		if (node)
			node->_86B4B0(0x44);
		SetParamFloat3(node, 0x128, ClampFloat(ParamFloat(node, 0x128), -0.31415927f, 0.31415927f), ParamFloat(node, 0x12C), ParamFloat(node, 0x130));
		if (node)
			node->_86B4B0(0x44);
		SetParamFloat3(node, 0x128, ParamFloat(node, 0x128), ClampFloat(ParamFloat(node, 0x12C), -1.5707964f, 1.5707964f), ParamFloat(node, 0x130));
		if (ParamFloat(node, 0x128) * ParamFloat(node, 0x128) +
		    ParamFloat(node, 0x12C) * ParamFloat(node, 0x12C) +
		    ParamFloat(node, 0x130) * ParamFloat(node, 0x130) < 0.001f)
		{
			if (node)
				node->_86B4B0(0x44);
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			SetParamFloat3(node, 0x128, zeroVec.x, zeroVec.y, zeroVec.z);
		}
		if (node28)
			node28->_86B4B0(0x12);
		SetParamFloat3(node28, 0x5C, ParamFloat(node, 0x128), ParamFloat(node, 0x12C), ParamFloat(node, 0x130));
		{
			buf[0] = 0; buf[1] = ParamWord(node, 0x9C);
			if (setup)
				SetupReceiver(setup)->IsControlPressed_7231F0((int*)buf);
			if ((int)buf[0] != 0)
			{
				SendScript_869E60(node28, -43, nullptr);
			gate11:
				if (!gate(11))
					return;
			}
		}
		{
			buf[0] = 0; buf[1] = ParamWord(node, 0x9C);
			if (setup)
				SetupReceiver(setup)->IsControlReleased_73D9E0((int*)buf);
			if ((int)buf[0] != 0)
			{
				SendScript_869E60(node28, -44, nullptr);
			gate12:
				if (!gate(12))
					return;
			}
		}
		{
			buf[0] = 0; buf[1] = ParamWord(node, 0xA0);
			if (setup)
				SetupReceiver(setup)->IsControlPressed_7231F0((int*)buf);
			if ((int)buf[0] != 0)
			{
				buf2[0] = 0; buf2[1] = ParamWord(node, 0xA0);
				if (setup)
					SetupReceiver(setup)->IsControlDown_610000((int*)buf2);
				if ((int)buf2[0] != 0)
				{
					SendScript_869E60(node28, -45, nullptr);
				gate13:
					if (!gate(13))
						return;
				}
			}
		}
		if (ParamWord(node, 0x144) != 0)
		{
			buf[0] = 0; buf[1] = ParamWord(node, 0x9C);
			if (setup)
				SetupReceiver(setup)->IsControlDown_610000((int*)buf);
			if ((int)buf[0] == 0)
			{
				SendScript_869E60(node28, -44, nullptr);
			gate14:
				if (!gate(14))
					return;
			}
			if (node)
				node->_86B4B0(0x49);
			SetParamWord(node, 0x144, 0);
		}
		if (node30)
			node30->_86B4B0(0xF);
		SetParamFloat(node30, 0x54, 0.0f);
		{
			down94 = setup ? SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x94)) : false;
			if (down94 && ParamWord(cache264_258, 0x24) != 0)
			{
				thread->CurrentLocalSlot(3) = 0;
				if (ParamWord(node24, 0x28) != 0)
				{
					if (prop10of28_24() == 2 || prop10of28_24() == 25)
					{
						thread->CurrentLocalSlot(3) = 1;
						if (ParamWord(ParamNode(node24, 0x20), 0x58) == 0)
						{
							SendScript_869E60(node24, -37, nullptr);
						gate15:
							if (!gate(15))
								return;
						}
					}
					else if (prop10of28_24() == 1)
					{
						thread->CurrentLocalSlot(3) = 1;
						if (ParamWord(ParamNode(node24, 0x20), 0x60) == 0)
						{
							SendScript_869E60(node24, -37, nullptr);
						gate16:
							if (!gate(16))
								return;
						}
					}
				}
				if (thread->CurrentLocalSlot(3) != 0)
				{
					if (thread->CurrentLocalSlot(1) == 0)
					{
						pair[0] = ParamWord(node24, 0x20); pair[1] = 4;
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E1B0(thread, pair);
					gate17:
						if (!gate(17))
							return;
						thread->CurrentLocalSlot(1) = 1;
						SendScript_869E60(node24, -18, nullptr);
					gate18:
						if (!gate(18))
							return;
					}
					if (thread->CurrentLocalSlot(0) == 0)
					{
						cache258 = ParamNode(CacheScriptNode, 0x258);
						buf[0] = (uint32_t)(uintptr_t)cache258; buf[1] = 0;
						SendScript_869E60(cache258, -46, buf);
						thread->CurrentLocalSlot(0) = (int)buf[0];
					gate19:
						if (!gate(19))
							return;
					}
					SendScript_869E60(node28, -32, nullptr);
				gate20:
					if (!gate(20))
						return;
					if (node30)
						node30->_86B4B0(0xF);
					SetParamFloat(node30, 0x54, 1.0f);
				}
			}
		}
		if (setup && SetupReceiver(setup)->IsControlReleased_Impl_9253C0(ControlIdAsNumber(node, 0x94)))
		{
			SendScript_869E60(node28, -38, nullptr);
		gate21:
			if (!gate(21))
				return;
		}
		{
			pressedAC = setup ? SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xAC)) : false;
			if (pressedAC)
			{
				if (thread->CurrentLocalSlot(1) == 0)
				{
					thread->CurrentLocalSlot(2) = 0;
					if (ParamWord(node24, 0x28) != 0 && ParamWord(cache264_258, 0x24) != 0)
					{
						propWordAC = 0;
						havePropAC = true;
						if (prop10of28_24() == 2 || prop10of28_24() == 25)
						{
							propWordAC = ParamWord(ParamNode(node24, 0x20), 0x58);
						}
						else if (prop10of28_24() == 1)
						{
							propWordAC = ParamWord(ParamNode(node24, 0x20), 0x60);
						}
						else
						{
							havePropAC = false;
						}
						if (havePropAC && propWordAC != 0)
							thread->CurrentLocalSlot(2) = 1;
					}
					if (thread->CurrentLocalSlot(2) != 0)
					{
						pair[0] = ParamWord(node24, 0x20); pair[1] = 4;
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E1B0(thread, pair);
					gate22:
						if (!gate(22))
							return;
						thread->CurrentLocalSlot(1) = 1;
						SendScript_869E60(node24, -18, nullptr);
					gate23:
						if (!gate(23))
							return;
					}
				}
				SendScript_869E60(node24, -29, nullptr);
			gate24:
				if (!gate(24))
					return;
				if (ParamWord(node30, 8) == 0)
				{
					SendScript_869E60(node28, -20, nullptr);
				gate25:
					if (!gate(25))
						return;
				}
			}
		}
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xC0)))
		{
			SendScript_869E60(node28, -18, nullptr);
		gate26:
			if (!gate(26))
				return;
		}
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xA8)))
		{
			SendScript_869E60(node24, -31, nullptr);
		gate27:
			if (!gate(27))
				return;
			if (thread->CurrentLocalSlot(1) == 0)
			{
				pair[0] = ParamWord(node24, 0x20); pair[1] = 4;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E180(thread, pair);
			gate28:
				if (!gate(28))
					return;
			}
		}
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0xA4)))
		{
			SendScript_869E60(node24, -33, nullptr);
		gate29:
			if (!gate(29))
				return;
			if (thread->CurrentLocalSlot(1) == 0)
			{
				pair[0] = ParamWord(node24, 0x20); pair[1] = 4;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E180(thread, pair);
			gate30:
				if (!gate(30))
					return;
			}
		}
		thread->CurrentLocalSlot(8) = (setup && SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0xF0))) ? 1 : 0;
	gate31:
		if (!gate(31))
			return;
		if (thread->CurrentLocalSlot(8) == 0)
		{
			if (node40)
				node40->_86B4B0(0x9F);
			SetParamFloat(node40, 0x384, 0.0f);
		}
		else
		{
			if (node40)
				node40->_86B4B0(0x9F);
			SetParamFloat(node40, 0x384, 1.0f);
			pressureTmp = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0xF0)) : 0.0f;
			if (node40)
				node40->_86B4B0(0xA0);
			SetParamFloat(node40, 0x388, pressureTmp);
		gate32:
			if (!gate(32))
				return;
			if (thread->CurrentLocalSlot(8) == 0)
			{
				if (node40)
					node40->_86B4B0(0x9F);
				SetParamFloat(node40, 0x384, 0.0f);
			}
		}
		if (setup && SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0xF4)))
		{
			if (node40)
				node40->_86B4B0(0xA1);
			SetParamFloat(node40, 0x38C, 1.0f);
			pressureTmp = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0xF4)) : 0.0f;
			if (node40)
				node40->_86B4B0(0xA2);
			SetParamFloat(node40, 0x390, pressureTmp);
		gate33:
			if (!gate(33))
				return;
			if (thread->CurrentLocalSlot(8) != 0)
			{
				if (node40)
					node40->_86B4B0(0x9F);
				SetParamFloat(node40, 0x384, 0.0f);
			}
		}
		if (!(setup && SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0xF4))))
		{
			if (node40)
				node40->_86B4B0(0xA1);
			SetParamFloat(node40, 0x38C, 0.0f);
		}
		if (setup && SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0xF8)))
		{
			if (node40)
				node40->_86B4B0(0xA3);
			SetParamFloat(node40, 0x394, 1.0f);
			pressureTmp = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0xF8)) : 0.0f;
			if (node40)
				node40->_86B4B0(0xA4);
			SetParamFloat(node40, 0x398, pressureTmp);
		gate34:
			if (!gate(34))
				return;
		}
		if (!(setup && SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0xF8))))
		{
			if (node40)
				node40->_86B4B0(0xA3);
			SetParamFloat(node40, 0x394, 0.0f);
		}
		if (setup && SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0xFC)))
		{
			if (node40)
				node40->_86B4B0(0xA5);
			SetParamFloat(node40, 0x39C, 1.0f);
			pressureTmp = setup ? SetupReceiver(setup)->GetControlPressure_Impl_925410(ControlIdAsNumber(node, 0xFC)) : 0.0f;
			if (node40)
				node40->_86B4B0(0xA6);
			SetParamFloat(node40, 0x3A0, pressureTmp);
		gate35:
			if (!gate(35))
				return;
		}
		if (!(setup && SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0xFC))))
		{
			if (node40)
				node40->_86B4B0(0xA5);
			SetParamFloat(node40, 0x39C, 0.0f);
		}
		if (setup && SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x100)))
			thread->CurrentLocalSlot(9) = 0;
		if (!(setup && SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x100))))
		{
			if (node40)
				node40->_86B4B0(0xA7);
			SetParamFloat(node40, 0x3A4, 0.0f);
		}
		if (setup && SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x104)))
		{
			if (node40)
				node40->_86B4B0(0xA8);
			SetParamFloat(node40, 0x3A8, 1.0f);
		}
		if (!(setup && SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x104))))
		{
			if (node40)
				node40->_86B4B0(0xA8);
			SetParamFloat(node40, 0x3A8, 0.0f);
		}
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0x108)))
		{
			if (node40)
				node40->_86B4B0(0xCD);
			SetParamFloat(node40, 0x488, 1.0f);
		}
		if (setup && SetupReceiver(setup)->IsControlPressed_Impl_925370(ControlIdAsNumber(node, 0x114)))
		{
			buf0Float = 0.0f;
			SendScript_869E60(node40, -5, &buf0Float);
		gate36:
			if (!gate(36))
				return;
		}
		if (setup && SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x10C)))
		{
			if (node40)
				node40->_86B4B0(0xCD);
			SetParamFloat(node40, 0x488, -1.0f);
		}
		{
			const bool down110 = setup && SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x110));
			if (node40)
				node40->_86B4B0(0x19);
			SetParamFloat(node40, 0xA0, down110 ? -1.0f : 0.0f);
		}
		if (!(setup && SetupReceiver(setup)->IsControlDown_Impl_925880(ControlIdAsNumber(node, 0x10C))))
		{
			uint32_t buf[2] = { 0, ParamWord(node, 0x108) };
			if (setup)
				SetupReceiver(setup)->IsControlDown_610000((int*)buf);
			if ((int)buf[0] == 0)
			{
				if (node40)
					node40->_86B4B0(0xCD);
				SetParamFloat(node40, 0x488, 0.0f);
			}
		}
		if (ParamFloat(node, 0x13C) > 0.0f)
		{
			if (node)
				node->_86B4B0(0x47);
			const float timer = ParamFloat(node, 0x13C) - Scene::RealTimePassed;
			SetParamFloat(node, 0x13C, timer);
			if (timer <= 0.0f)
			{
				if (node)
					node->_86B4B0(0x47);
				SetParamFloat(node, 0x13C, 0.0f);
				if (node)
					node->_86B4B0(0x45);
				SetParamWord(node, 0x134, 0);
			}
		}
		thread->SetCurrentStackState(0x25);
		goto labFramePark;
	gate38:
		if (!gate(0x26))
			return;
		if (ParamWord(node, 0x170) != 0)
		{
			if (node)
				node->_86B4B0(0x54);
			SetParamWord(node, 0x170, 0);
			SendScript_869E60(node28, -44, nullptr);
			goto gate39;
		}
		goto commonTail;
	gate39:
		if (!gate(0x27))
			return;
		SendScript_869E60(node28, -38, nullptr);
	gate40:
		if (!gate(0x28))
			return;
		thread->SetCurrentStackState(0x29);
	labFramePark:
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Purpose: one-shot proc @0x744D50 (local-only proc pushed
	//  by State_744DB0; AddLocal x1 null, objdump): state 0 sets
	//  state=1 and PushToCallStack(Handler_740560, 0, node,
	//  GlobalScriptsArray[29]) (@48E700), handing the frame to
	//  the main input thread. States 1/2 pop the callstack via
	//  @48E470 unless the saved-callstack gate @48E8F0(2)
	//  returns 1 (plain return). Any other state pops.
	static void Handler_744D50(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->PushToCallStack(&Handler_740560, 0,
			                        thread->CurrentCallStackNode(),
			                        (void*)GlobalScriptsArray[29]);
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

	//  Purpose: paired state for method 0x11E (@0x744DB0,
	//  objdump): installs Handler_744D50 over Handler_73DBD0 via
	//  StoreMethodInformation (@48CDF0, a2=-1, dummy
	//  GlobalScriptsArray[29] @0xA3B818), then
	//  DecreaseStateMessageCount. The installed proc pushes
	//  Handler_740560 next frame.
	static void State_744DB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_73DBD0, -1, &Handler_744D50,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[29]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x255 (@0x7431D0,
	//  objdump; thread handler 0x741E10): sends -13 (null args)
	//  to the params+0x2C node; when the thread has no saved
	//  callstack ref, sends -8 (null args) to the params+0x28
	//  node; when still no saved ref, installs Handler_740560
	//  over Handler_741E10 via StoreMethodInformation
	//  (@48CDF0, a2=-1, dummy GlobalScriptsArray[29]).
	//  Always ends with DecreaseStateMessageCount.
	static void State_7431D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript_869E60(ParamNode(node, 0x2C), -13, nullptr);
		if (!thread->HasCallStackRef())
		{
			SendScript_869E60(ParamNode(node, 0x28), -8, nullptr);
			if (!thread->HasCallStackRef())
				thread->StoreMethodInformation(&Handler_741E10, -1, &Handler_740560,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[29]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x429 (@0x7431A0,
	//  objdump; thread handler 0x741E10): installs
	//  Handler_741E10 over itself via StoreMethodInformation
	//  (@48CDF0, a2=-1, dummy GlobalScriptsArray[29]), then
	//  DecreaseStateMessageCount.
	static void State_7431A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_741E10, -1, &Handler_741E10,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[29]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x255 (@0x744C20,
	//  objdump; thread handler 0x743230): journals 0x53 on the
	//  current node, clears params+0x16C, installs
	//  Handler_740560 over Handler_743230 via
	//  StoreMethodInformation (@48CDF0, a2=-1, dummy
	//  GlobalScriptsArray[29]), then
	//  DecreaseStateMessageCount.
	static void State_744C20(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x53);
		SetParamWord(node, 0x16C, 0);
		thread->StoreMethodInformation(&Handler_743230, -1, &Handler_740560,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[29]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x428 (@0x744E40,
	//  objdump; thread handler 0x741E10): installs
	//  Handler_743230 over Handler_741E10 via
	//  StoreMethodInformation (@48CDF0, a2=-1, dummy
	//  GlobalScriptsArray[29]), then
	//  DecreaseStateMessageCount.
	static void State_744E40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_741E10, -1, &Handler_743230,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[29]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x428 (@0x744DE0,
	//  objdump; thread handler 0x740560): installs
	//  Handler_743230 over Handler_740560 via
	//  StoreMethodInformation (@48CDF0, a2=-1, dummy
	//  GlobalScriptsArray[29]), then
	//  DecreaseStateMessageCount.
	static void State_744DE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_740560, -1, &Handler_743230,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[29]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x429 (@0x744E10,
	//  objdump; thread handler 0x740560): installs
	//  Handler_741E10 over Handler_740560 via
	//  StoreMethodInformation (@48CDF0, a2=-1, dummy
	//  GlobalScriptsArray[29]), then
	//  DecreaseStateMessageCount.
	static void State_744E10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_740560, -1, &Handler_741E10,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[29]);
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
		//	Registrations in native ctor order (@0x744E70,
		//	AddMethod @48A690 x16 push order state/thread/id,
		//	AddLocal @48A700 x42 push order type/proc); see the
		//	file header census. field_60 = 0x73DA60.
		inst->SetField60(&Handler_73DA60);
		inst->AddMethod(0x11e, &Handler_73DBD0, &State_744DB0);
		inst->AddMethod(0x13b, &Handler_73DA60, &State_73F720);
		inst->AddMethod(0x13c, &Handler_73DA60, &State_73DAD0);
		inst->AddMethod(0x18a, &Handler_740560, &State_741C90);
		inst->AddMethod(0x1d7, &Handler_73DA60, &State_73DBA0);
		inst->AddMethod(0x255, &Handler_741E10, &State_7431D0);
		inst->AddMethod(0x255, &Handler_743230, &State_744C20);
		inst->AddMethod(0x3ed, &Handler_73DA60, &State_73F760);
		inst->AddMethod(0x426, &Handler_73DA60, &State_73F780);
		inst->AddMethod(0x427, &Handler_740560, &State_741C10);
		inst->AddMethod(0x427, &Handler_743230, &State_744C70);
		inst->AddMethod(0x428, &Handler_741E10, &State_744E40);
		inst->AddMethod(0x428, &Handler_740560, &State_744DE0);
		inst->AddMethod(0x429, &Handler_741E10, &State_7431A0);
		inst->AddMethod(0x429, &Handler_740560, &State_744E10);
		inst->AddMethod(0x42a, &Handler_743230, &State_744CF0);
		inst->AddLocal(&Handler_73DA60, nullptr);
		inst->AddLocal(&Handler_73DBD0, nullptr);
		inst->AddLocal(&Handler_740560, tTRUTH);
		inst->AddLocal(&Handler_740560, tTRUTH);
		inst->AddLocal(&Handler_740560, tNUMBER);
		inst->AddLocal(&Handler_740560, tNUMBER);
		inst->AddLocal(&Handler_740560, tNUMBER);
		inst->AddLocal(&Handler_740560, tTRUTH);
		inst->AddLocal(&Handler_740560, tTRUTH);
		inst->AddLocal(&Handler_740560, tTRUTH);
		inst->AddLocal(&Handler_740560, tTRUTH);
		inst->AddLocal(&Handler_740560, tEntity);
		inst->AddLocal(&Handler_740560, tNUMBER);
		inst->AddLocal(&Handler_740560, tTRUTH);
		inst->AddLocal(&Handler_740560, tTRUTH);
		inst->AddLocal(&Handler_740560, tNUMBER);
		inst->AddLocal(&Handler_740560, tEntity);
		inst->AddLocal(&Handler_740560, tEntity);
		inst->AddLocal(&Handler_740560, tTRUTH);
		inst->AddLocal(&Handler_740560, tTRUTH);
		inst->AddLocal(&Handler_740560, tNUMBER);
		inst->AddLocal(&Handler_740560, tTRUTH);
		inst->AddLocal(&Handler_740560, tTRUTH);
		inst->AddLocal(&Handler_741E10, tNUMBER);
		inst->AddLocal(&Handler_741E10, tNUMBER);
		inst->AddLocal(&Handler_741E10, tNUMBER);
		inst->AddLocal(&Handler_741E10, tNUMBER);
		inst->AddLocal(&Handler_741E10, tNUMBER);
		inst->AddLocal(&Handler_741E10, tNUMBER);
		inst->AddLocal(&Handler_741E10, tNUMBER);
		inst->AddLocal(&Handler_741E10, tEntity);
		inst->AddLocal(&Handler_743230, tTRUTH);
		inst->AddLocal(&Handler_743230, tTRUTH);
		inst->AddLocal(&Handler_743230, tTRUTH);
		inst->AddLocal(&Handler_743230, tTRUTH);
		inst->AddLocal(&Handler_743230, tNUMBER);
		inst->AddLocal(&Handler_743230, tNUMBER);
		inst->AddLocal(&Handler_743230, tNUMBER);
		inst->AddLocal(&Handler_743230, tNUMBER);
		inst->AddLocal(&Handler_743230, tTRUTH);
		inst->AddLocal(&Handler_743230, tINTEGER);
		inst->AddLocal(&Handler_744D50, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_input_ctrl::Create();
