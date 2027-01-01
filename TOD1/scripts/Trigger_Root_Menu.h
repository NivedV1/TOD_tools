// Trigger_Root_Menu script class (main-menu root triggers in
// Overdose.scene). Native ctor @0x7FF830: Scriptbaked ctor
// 0x48A530 ("Trigger_Root_Menu", "Node", 0, 1), field_60 =
// 0x7FE2B0, 31 AddMember calls (ids/defaults below, native
// order), 5 AddMethod calls (push order state, thread, id:
// 0x13A/0x13C/0x212/0x213 on thread 0x7FE2B0, 0x214 on thread
// 0x7FE3B0) and 3 AddLocal calls (0x7FE2B0/null, 0x7FE3B0/null,
//  0x7FE900/tINTEGER), then CalculateSize via 0x48AA60.
// The two thread handlers are byte-identical park bodies
// (shared ParkHandler). These nodes are the menu's value
// mirrors: Helper_7FE420 polls Cache params+0x398 properties by
// mode into params+0x4C, Helper_7FECB0 resolves a command word
// (params+0x60) through Cache params+0x608..0x6D0 or poll
// properties into params+0x64 and then indexes the Cache
// +0x3B4/+0x3B8 lists, and thread Handler_7FE900 dispatches
// menu commands 0x20E-0x211 to the params+0x08 node.
class Trigger_Root_Menu : public Scriptbaked
{
public:
	//  Purpose: read one parameters word (byte offset) of a node;
	//  zero when the node or its parameters are missing (port
	//  guard; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset; nullptr when the slot holds no plausible node
	//  pointer (template slots can still hold serialized ids;
	//  Node::TriggerGlobalScript guard precedent).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		Node* result = (Node*)(uintptr_t)ParamWord(node, byteOffset);
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (camera_basic_ai PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: AddScriptProperty (@0x869EA0) with null guards;
	//  stores one dword property on the target node.
	static void AddProp869EA0(Node* node, uint32_t propertyIndex, int value)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptPropertyWord(propertyIndex, (const uint32_t)value);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies (see Node.cpp).
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: element count of a list(integer) handle through
	//  the given list type global (PerformOperation 5; the
	//  master_mission_ctrl MissionListCount convention).
	static int ListCount(DataType* listType, uint32_t listWord)
	{
		if (!listType || !listWord)
			return 0;
		int count = 0;
		uint32_t word = listWord;
		int* pp[2] = { &count, (int*)&word };
		listType->PerformOperation(5, pp);
		return count;
	}

	//  Purpose: element word at index of a list handle through
	//  the given list type global (PerformOperation 10).
	static uint32_t ListIndexWord(DataType* listType, uint32_t listWord, int index)
	{
		uint32_t out = 0;
		if (!listType || !listWord)
			return out;
		int idx = index;
		uint32_t word = listWord;
		int* pp[3] = { (int*)&out, &idx, (int*)&word };
		listType->PerformOperation(10, pp);
		return out;
	}

	//  Purpose: shared park body of thread handlers @0x7FE2B0
	//  (field_60) and @0x7FE3B0 (byte-identical, objdump):
	//  state 0 falls through, states 1/2 pop-wait via @48E8F0(2)
	//  (-1 pops the callstack, 1 returns), any other state pops;
	//  park epilogue state=1, sleep flags, scene-time read,
	//  sleep-until -1 (HUD_menues Handler_6D8360 shape).
	static void ParkHandler(ScriptThread* thread)
	{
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

	//  Purpose: thread handler @0x7FE2B0 (field_60; thread
	//  handler for methods 0x13A/0x13C/0x212/0x213). Body in
	//  ParkHandler above.
	static void Handler_7FE2B0(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: thread handler @0x7FE3B0 (thread handler for
	//  method 0x214 and the State_0x13A install target; native
	//  body byte-identical to @0x7FE2B0). Body in ParkHandler.
	static void Handler_7FE3B0(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: mirror helper @0x7FE420 (called by State_0x213
	//  and Helper_7FF5F0): read the mode word at params+0x20 and
	//  mirror one Cache params+0x398 property into params+0x4C
	//  (_86B4B0(0x11) journalled). Modes 1/0x14 copy the poll
	//  word (props 1/8), modes 2/3/4/5/6 copy booleanised polls
	//  (props 2/3/4/5/6), mode 0 copies prop 0, mode 0x17 stores
	//  prop 7 inverted, mode 0x18 stores the sound-renderer
	//  value (@485040) into Cache-node prop 0xF then mirrors it,
	//  float modes 0xE/0xF/0x10/0x11/0x12/0x15 convert props
	//  0xA/0xB/0xC/0xD/0xE/9 via (int)(f*10+0.5) (mode 0x15 also
	//  -10); modes -1/0x16 and unlisted modes do nothing.
	//  Constants @0x9B3BA8 = 10.0f, @0x9B37C8 = 0.5f (verified
	//  from the image).
	static void Helper_7FE420(ScriptThread*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const int32_t mode = (int32_t)parameters[0x20 / sizeof(uint32_t)];
		Node* const cache398 = ParamNode(CacheScriptNode, 0x398);
		uint32_t out = 0;

		auto direct = [&](const uint32_t prop) {
			PollWord_869E80(cache398, prop, out);
			node->_86B4B0(0x11);
			parameters[0x4c / sizeof(uint32_t)] = out;
		};
		auto boolean = [&](const uint32_t prop) {
			PollWord_869E80(cache398, prop, out);
			node->_86B4B0(0x11);
			parameters[0x4c / sizeof(uint32_t)] = (out == 0) ? 1 : 0;
		};
		auto scaled = [&](const uint32_t prop, const bool minusTen) {
			PollWord_869E80(cache398, prop, out);
			float f = *(const float*)&out;
			f = f * 10.0f + 0.5f;
			if (minusTen)
				f -= 10.0f;
			node->_86B4B0(0x11);
			parameters[0x4c / sizeof(uint32_t)] = (uint32_t)(int)f;
		};

		switch (mode)
		{
		case -1:
		case 0x16:
			return;
		case 0:
			direct(0);
			return;
		case 1:
			direct(1);
			return;
		case 2:
			boolean(2);
			return;
		case 3:
			direct(1);
			return;
		case 6:
			boolean(2);
			return;
		case 8:
			boolean(3);
			return;
		case 0xa:
			boolean(5);
			return;
		case 0xc:
			boolean(6);
			return;
		case 0xe:
			PollWord_869E80(cache398, 0xa, out);
			node->_86B4B0(0x11);
			parameters[0x4c / sizeof(uint32_t)] = (uint32_t)(int)(*(const float*)&out);
			return;
		case 0xf:
			scaled(0xb, false);
			return;
		case 0x10:
			scaled(0xc, false);
			return;
		case 0x11:
			scaled(0xd, false);
			return;
		case 0x12:
			scaled(0xe, false);
			return;
		case 0x13:
			boolean(4);
			return;
		case 0x14:
			direct(8);
			return;
		case 0x15:
			scaled(9, true);
			return;
		case 0x17:
			PollWord_869E80(cache398, 7, out);
			node->_86B4B0(0x11);
			parameters[0x4c / sizeof(uint32_t)] = (out != 0) ? 0 : 1;
			return;
		case 0x18:
			{
				const int renderer = tBuiltin->GetSoundRenderer(); //  @485040
				AddProp869EA0(cache398, 0xf, renderer);
				direct(0xf);
			}
			return;
		default:
			return;
		}
	}

	//  Purpose: command resolver @0x7FECB0 (called by State_0x212
	//  with buf holding the caller's arg word, and by
	//  Helper_7FF5F0 with a zeroed buf): the command word at
	//  params+0x60 selects a Cache-slot/property pair (table
	//  below from the native switch); when *buf != 0 the value
	//  comes from the Cache slot, else it is polled from the
	//  Cache params+0x398 node property. The value is stored at
	//  params+0x64 (_86B4B0(0x17)). Tail: journal 0xCE on Cache,
	//  and when params+0x64 is within the Cache params+0x3B8
	//  list (type Global[50] @0xA3B86C), journal 0xCD, read the
	//  element, journal 0xCE, then find that element's index in
	//  the Cache params+0x3B4 list (type Global[218] @0xA3BB0C,
	//  PerformOperation 7 index(x) semantics modelled directly)
	//  and store it at params+0x6C (_86B4B0(0x19)). Unlisted
	//  commands (0x20-0x27, 0x2D, 0x33, ...) skip the value
	//  store and go straight to the tail.
	static void Helper_7FECB0(ScriptThread*, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !CacheScriptNode || !CacheScriptNode->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		uint32_t* const cacheParams = CacheScriptNode->m_Parameters;
		const int32_t command = (int32_t)parameters[0x60 / sizeof(uint32_t)];

		struct CaseRow { int32_t command; uint32_t cacheOffset; uint32_t prop; };
		static const CaseRow rows[] = {
			{0x00, 0x608, 0x10}, {0x01, 0x60c, 0x11}, {0x02, 0x610, 0x12},
			{0x03, 0x614, 0x13}, {0x04, 0x618, 0x14}, {0x05, 0x61c, 0x15},
			{0x06, 0x620, 0x16}, {0x07, 0x624, 0x17}, {0x08, 0x628, 0x18},
			{0x09, 0x62c, 0x19}, {0x0a, 0x630, 0x1a}, {0x0b, 0x634, 0x1b},
			{0x0c, 0x638, 0x1c}, {0x0d, 0x63c, 0x1d}, {0x0e, 0x640, 0x1e},
			{0x0f, 0x644, 0x1f}, {0x10, 0x648, 0x20}, {0x11, 0x64c, 0x21},
			{0x12, 0x650, 0x22}, {0x13, 0x654, 0x23}, {0x14, 0x658, 0x24},
			{0x15, 0x65c, 0x25}, {0x34, 0x660, 0x26}, {0x16, 0x664, 0x27},
			{0x17, 0x668, 0x28}, {0x18, 0x66c, 0x29}, {0x19, 0x670, 0x2a},
			{0x1a, 0x674, 0x2b}, {0x1b, 0x678, 0x2c}, {0x1c, 0x67c, 0x2d},
			{0x1d, 0x680, 0x2e}, {0x1e, 0x684, 0x2f}, {0x1f, 0x688, 0x30},
			{0x28, 0x6ac, 0x39}, {0x29, 0x6b0, 0x3a}, {0x30, 0x6b4, 0x3b},
			{0x2a, 0x6b8, 0x3c}, {0x2b, 0x6bc, 0x3d}, {0x2c, 0x6c4, 0x3e},
			{0x31, 0x6c8, 0x3f}, {0x2e, 0x6cc, 0x40}, {0x2f, 0x6d0, 0x41},
			{0x32, 0x6c0, 0x42},
		};
		for (const CaseRow& row : rows)
		{
			if (row.command != command)
				continue;
			uint32_t value;
			if (buf && buf[0] != 0)
			{
				value = cacheParams[row.cacheOffset / sizeof(uint32_t)];
			}
			else
			{
				Node* const cache398 = ParamNode(CacheScriptNode, 0x398);
				PollWord_869E80(cache398, row.prop, value);
			}
			node->_86B4B0(0x17);
			parameters[0x64 / sizeof(uint32_t)] = value;
			break;
		}

		//  Tail: index the Cache +0x3B8 list element into the
		//  Cache +0x3B4 list (native raw list indexing through
		//  the Global[50]/Global[218] types; modelled with the
		//  PerformOperation 5/10/7 conventions).
		DataType* const list50 = (DataType*)GlobalScriptsArray[50];
		DataType* const list218 = (DataType*)GlobalScriptsArray[218];
		const uint32_t list3b8 = cacheParams[0x3b8 / sizeof(uint32_t)];
		CacheScriptNode->_86B4B0(0xce);
		const int count = ListCount(list50, list3b8);
		if ((int32_t)parameters[0x64 / sizeof(uint32_t)] >= count)
			return;
		CacheScriptNode->_86B4B0(0xcd);
		const uint32_t elem = ListIndexWord(list50, list3b8, (int)parameters[0x64 / sizeof(uint32_t)]);
		CacheScriptNode->_86B4B0(0xce);
		const uint32_t list3b4 = cacheParams[0x3b4 / sizeof(uint32_t)];
		//  Native 0x7ff5a0-0x7ff5e5: the [218] type is dict(integer), and the
		//  element from [50] (list(string)) is the KEY. Op 7 is
		//  [](string) - a dict lookup, not a list index: {&out, &key, &map}.
		//  The old code ran op 5 (insert) on it as a "size" call and crashed.
		uint32_t dictValue = 0;
		if (list218 && list3b4)
		{
			uint32_t key = elem;
			int* pp[3] = { (int*)&dictValue, (int*)&key, (int*)&list3b4 };
			list218->PerformOperation(7, pp);
		}
		node->_86B4B0(0x19);
		parameters[0x6c / sizeof(uint32_t)] = dictValue;
	}

	//  Purpose: cursor clamp @0x7FE7E0 (called by thread
	//  Handler_7FE900 state 0 case 5 with buf={poll of prop
	//  0x54}): mode 0 decrements params+0x4C (floor 0), mode 1
	//  increments it (ceiling params+0x44 when params+0x48 set,
	//  else list(Global[216] at params+0x58) count-1), mode 2
	//  and others do nothing. Non-clamped moves also send -19
	//  ({90, 0.5f}) to the Cache params+0x254 -> +0x3C node.
	//  _86B4B0(0x11) journals the cursor stores, 0x14 the count.
	static void Helper_7FE7E0(ScriptThread*, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const int mode = buf[0];
		if (mode == 2)
			return;

		auto sendCursor = [&]() {
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			Node* const target = ParamNode(cache254, 0x3c);
			uint32_t sendBuf[2] = { 0x5a, 0 };
			*(float*)&sendBuf[1] = 0.5f; //  @0x9B37C8
			SendScript869E60(target, -19, sendBuf);
		};

		if (mode == 0)
		{
			node->_86B4B0(0x11);
			parameters[0x4c / sizeof(uint32_t)] -= 1;
			if ((int32_t)parameters[0x4c / sizeof(uint32_t)] >= 0)
			{
				sendCursor();
				return;
			}
			node->_86B4B0(0x11);
			parameters[0x4c / sizeof(uint32_t)] = 0;
			return;
		}
		if (mode != 1)
			return;

		node->_86B4B0(0x11);
		parameters[0x4c / sizeof(uint32_t)] += 1;
		const uint32_t cursor = parameters[0x4c / sizeof(uint32_t)];
		if (parameters[0x48 / sizeof(uint32_t)] == 0)
		{
			node->_86B4B0(0x14);
			DataType* const list216 = (DataType*)GlobalScriptsArray[216];
			const int limit = ListCount(list216, parameters[0x58 / sizeof(uint32_t)]) - 1;
			if ((int32_t)cursor <= limit)
			{
				sendCursor();
				return;
			}
			node->_86B4B0(0x14);
			node->_86B4B0(0x11);
			parameters[0x4c / sizeof(uint32_t)] = (uint32_t)limit;
			return;
		}
		if ((int32_t)cursor <= (int32_t)parameters[0x44 / sizeof(uint32_t)])
		{
			sendCursor();
			return;
		}
		node->_86B4B0(0x11);
		parameters[0x4c / sizeof(uint32_t)] = parameters[0x44 / sizeof(uint32_t)];
	}

	//  Purpose: start helper @0x7FF5F0 (called by State_0x13A):
	//  store the frame sender into params+0x08 (_86B4B0(0);
	//  native chain [[node+0x40]+0x40]+0x40, modelled as the
	//  previous callstack element's node, falling back to the
	//  current element's node), rebuild the params+0x58
	//  list(Global[216]) from the positive params+0x1C/+0x24/
	//  +0x2C/+0x34/+0x3C words (_86B4B0(0x14) journalled, op3
	//  clear then op9 pushes), then branch on params+0x5C:
	//  ==1 resolves Helper_7FECB0 with a zeroed buffer, else
	//  refreshes the mirror via Helper_7FE420 and copies
	//  params+0x4C to params+0x50 (_86B4B0(0x12), *out = 1).
	//  Bails to the caller when the thread gains a callstack ref.
	static void Helper_7FF5F0(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const parameters = node->m_Parameters;

		Node* sender = thread->GetCurrentStackElement()->m_NodePtr;
		if (thread->CallStackDepth() >= 2)
			sender = thread->CallStackNodeAt(thread->CallStackDepth() - 2);
		node->_86B4B0(0);
		parameters[0x08 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)sender;

		DataType* const list216 = (DataType*)GlobalScriptsArray[216];
		uint32_t listWord = parameters[0x58 / sizeof(uint32_t)];
		node->_86B4B0(0x14);
		if (list216 && listWord)
		{
			int* pp[1] = { (int*)&listWord };
			list216->PerformOperation(3, pp);
		}
		const int entryOffsets[5] = { 0x1c, 0x24, 0x2c, 0x34, 0x3c };
		for (int i = 0; i < 5; ++i)
		{
			if ((int32_t)parameters[entryOffsets[i] / sizeof(uint32_t)] <= 0)
				continue;
			node->_86B4B0(0x14);
			if (list216 && listWord)
			{
				const uint32_t entry = parameters[entryOffsets[i] / sizeof(uint32_t)];
				int* pp[2] = { (int*)(intptr_t)entry, (int*)&listWord };
				list216->PerformOperation(9, pp);
			}
		}

		ScriptThread::CurrentScriptNode = node;
		if (parameters[0x5c / sizeof(uint32_t)] == 1)
		{
			int buf[1] = { 0 };
			Helper_7FECB0(thread, buf);
			if (thread->HasCallStackRef())
				return;
		}
		else
		{
			Helper_7FE420(thread);
			if (thread->HasCallStackRef())
				return;
			node->_86B4B0(0x12);
			parameters[0x50 / sizeof(uint32_t)] = parameters[0x4c / sizeof(uint32_t)];
			if (out)
				*out = 1;
		}
	}

	//  Purpose: menu thread handler @0x7FE900 (installed by
	//  State_0x214; tINTEGER local). State 0 adjusts the stack
	//  by 1, writes 2 into local slot 0 for params+0x10 modes
	//  0/2 (then installs), and dispatches on params+0x10:
	//  1 sends -19 {95, 1.0f} to Cache+0x254->+0x3C then
	//  TriggerGlobalScript(0x20E, params+0x74) to params+0x08;
	//  3 sends 0x20F; 5 polls prop 0x54 into Helper_7FE7E0 then
	//  sends 0x210 (cursor or list216 element) unless
	//  params+0x18 is clear; 6 sends 0x211; 4/other installs.
	//  States 1-8 are the gate continuations of those sends
	//  (gates 1-8 via @48E8F0: -1 pop-exit, 1 return, else
	//  install). Install re-stores Handler_7FE900 ->
	//  Handler_7FE3B0 with GlobalScriptsArray[139] (@0xA3B9D0)
	//  via @48CDF0, then gate 8 decides pop-exit vs return.
	static void Handler_7FE900(ScriptThread* thread)
	{
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const parameters = node->m_Parameters;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		enum GateResult { GATE_POP, GATE_RET, GATE_INSTALL };
		auto gate = [&](const int gateIndex) -> GateResult {
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
				return GATE_POP;
			if (result == 1)
				return GATE_RET;
			return GATE_INSTALL;
		};
		auto popExit = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto install = [&]() -> bool /*true=handled (returned)*/ {
			thread->StoreMethodInformation(&Handler_7FE900, -1, &Handler_7FE3B0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[139]);
			if (!thread->HasCallStackRef())
			{
				popExit();
				return true;
			}
			const int result = thread->PopFromStackAndSetCurrent(8);
			if (result == 1)
				return true;
			popExit();
			return true;
		};
		auto sharedGate = [&](const int gateIndex) -> bool {
			if (!thread->HasCallStackRef())
				return install();
			switch (gate(gateIndex))
			{
			case GATE_POP:
				popExit();
				return true;
			case GATE_RET:
				return true;
			default:
				return install();
			}
		};

		auto caseA_Send19 = [&]() {
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			Node* const target = ParamNode(cache254, 0x3c);
			uint32_t sendBuf[2] = { 0x5f, 0 };
			*(float*)&sendBuf[1] = 1.0f; //  @0x9B33EC
			SendScript869E60(target, -19, sendBuf);
		};
		auto caseA_Tail = [&]() -> bool {
			uint32_t argWord = parameters[0x74 / sizeof(uint32_t)];
			Trig86A340(ParamNode(node, 0x08), 0x20e, &argWord);
			return sharedGate(2);
		};
		auto caseC_Tail = [&]() -> bool {
			//  Native @0x7FEA2C: params+0x48 clear selects the
			//  list216 element send, else the cursor word send.
			if (parameters[0x48 / sizeof(uint32_t)] == 0)
			{
				node->_86B4B0(0x14);
				DataType* const list216 = (DataType*)GlobalScriptsArray[216];
				uint32_t argWord = ListIndexWord(list216, parameters[0x58 / sizeof(uint32_t)],
				                                 (int)parameters[0x4c / sizeof(uint32_t)]);
				Trig86A340(ParamNode(node, 0x08), 0x210, &argWord);
			}
			else
			{
				uint32_t argWord = parameters[0x4c / sizeof(uint32_t)];
				Trig86A340(ParamNode(node, 0x08), 0x210, &argWord);
			}
			return sharedGate(5);
		};

		switch (state)
		{
		case 0:
			thread->AdjustStackSize(1);
			if (parameters[0x18 / sizeof(uint32_t)] == 0)
				return install(), void();
			switch ((int32_t)parameters[0x10 / sizeof(uint32_t)])
			{
			case 0:
			case 2:
				thread->CurrentLocalSlot(0) = 2;
				return install(), void();
			case 1:
				caseA_Send19();
				if (thread->HasCallStackRef())
				{
					switch (gate(1))
					{
					case GATE_POP:
						popExit();
						return;
					case GATE_RET:
						return;
					default:
						break;
					}
				}
				return caseA_Tail(), void();
			case 3:
				Trig86A340(ParamNode(node, 0x08), 0x20f, nullptr);
				return sharedGate(3), void();
			case 5:
				{
					uint32_t pollOut = 0;
					PollWord_869E80(ParamNode(node, 0x08), 0x54, pollOut);
					int buf[1] = { (int)pollOut };
					ScriptThread::CurrentScriptNode = node;
					Helper_7FE7E0(thread, buf);
					if (thread->HasCallStackRef())
					{
						switch (gate(4))
						{
						case GATE_POP:
							popExit();
							return;
						case GATE_RET:
							return;
						default:
							break;
						}
					}
				}
				return caseC_Tail(), void();
			case 6:
				Trig86A340(ParamNode(node, 0x08), 0x211, nullptr);
				if (!thread->HasCallStackRef())
					return install(), void();
				switch (gate(7))
				{
				case GATE_POP:
					popExit();
					return;
				case GATE_RET:
					return;
				default:
					return install(), void();
				}
			default:
				return install(), void();
			}
		case 1:
			if (thread->HasCallStackRef())
			{
				switch (gate(1))
				{
				case GATE_POP:
					popExit();
					return;
				case GATE_RET:
					return;
				default:
					break;
				}
			}
			return caseA_Tail(), void();
		case 2:
			return sharedGate(2), void();
		case 3:
			return sharedGate(3), void();
		case 4:
			if (thread->HasCallStackRef())
			{
				switch (gate(4))
				{
				case GATE_POP:
					popExit();
					return;
				case GATE_RET:
					return;
				default:
					break;
				}
			}
			return caseC_Tail(), void();
		case 5:
			return sharedGate(5), void();
		case 6:
			return sharedGate(6), void();
		case 7:
			if (!thread->HasCallStackRef())
				return install(), void();
			switch (gate(7))
			{
			case GATE_POP:
				popExit();
				return;
			case GATE_RET:
				return;
			default:
				return install(), void();
			}
		case 8:
			if (!thread->HasCallStackRef())
			{
				popExit();
				return;
			}
			{
				const int result = thread->PopFromStackAndSetCurrent(8);
				if (result == 1)
					return;
				popExit();
				return;
			}
		default:
			popExit();
			return;
		}
	}

	//  Purpose: paired state for method 0x13A (@0x7FF7C0,
	//  objdump): runs Helper_7FF5F0 (start resolution above),
	//  then StoreMethodInformation (@48CE10: field_4=0) pairing
	//  Handler_7FE2B0 -> Handler_7FE3B0 on CurrentScriptNode
	//  with GlobalScriptsArray[139]; tail decrease.
	static void State_7FF7C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7FF5F0(thread, &tmp);
		thread->StoreMethodInformation(&Handler_7FE2B0, 0, &Handler_7FE3B0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[139]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7FE320,
	//  objdump): ClearNodePairIfTaggedForUnload (@0x629490)
	//  under CommonScriptNode on params+0x70 (journal 0x1A),
	//  then on params+0x08 (journal 0) when no callstack ref;
	//  tail decrease.
	static void State_7FE320(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const parameters = node->m_Parameters;

		uint32_t pair70[2] = { 0, parameters[0x70 / sizeof(uint32_t)] };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair70);
		node->_86B4B0(0x1a);
		parameters[0x70 / sizeof(uint32_t)] = pair70[0];
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		uint32_t pair08[2] = { 0, parameters[0x08 / sizeof(uint32_t)] };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair08);
		node->_86B4B0(0);
		parameters[0x08 / sizeof(uint32_t)] = pair08[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x212 (@0x7FF790,
	//  objdump): runs Helper_7FECB0 with buf {arg0}; tail
	//  decrease.
	static void State_7FF790(ScriptThread* thread, void* args)
	{
		int buf[1] = { (int)ArgWord(args) };
		Helper_7FECB0(thread, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x213 (@0x7FE7C0,
	//  objdump): runs Helper_7FE420 (mirror refresh); tail
	//  decrease.
	static void State_7FE7C0(ScriptThread* thread, void*)
	{
		Helper_7FE420(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x214 (@0x7FF800,
	//  objdump): StoreMethodInformation (@48CDF0: field_4=-1)
	//  pairing Handler_7FE3B0 -> Handler_7FE900 on
	//  CurrentScriptNode with GlobalScriptsArray[139]; tail
	//  decrease.
	static void State_7FF800(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7FE3B0, -1, &Handler_7FE900,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[139]);
		thread->DecreaseStateMessageCount();
	}

	static uint32_t ArgWord(void* args) { return args ? *(const uint32_t*)args : 0; }

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Root_Menu", "Node", false, true);

		//  *(inst+0x60) = 0x7FE2B0 (native ctor @0x7FF878).
		inst->SetField60(&Handler_7FE2B0);

		inst->AddMember(0x804, nullptr, 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0x5b7, (char*)"0", 0);
		inst->AddMember(0x805, (char*)"0", 0);
		inst->AddMember(0x806, (char*)"true", 0);
		inst->AddMember(0x807, (char*)"0", 0);
		inst->AddMember(0x808, (char*)"-1", 0);
		inst->AddMember(0x809, (char*)"0", 0);
		inst->AddMember(0x80a, (char*)"-1", 0);
		inst->AddMember(0x80b, (char*)"0", 0);
		inst->AddMember(0x80c, (char*)"-1", 0);
		inst->AddMember(0x80d, (char*)"0", 0);
		inst->AddMember(0x80e, (char*)"-1", 0);
		inst->AddMember(0x80f, (char*)"0", 0);
		inst->AddMember(0x810, (char*)"-1", 0);
		inst->AddMember(0x811, (char*)"10", 0);
		inst->AddMember(0x812, (char*)"false", 0);
		inst->AddMember(0x813, (char*)"0", 0);
		inst->AddMember(0x814, (char*)"0", 0);
		inst->AddMember(0x815, (char*)"", 0);
		inst->AddMember(0x816, nullptr, 0);
		inst->AddMember(0x817, (char*)"false", 0);
		inst->AddMember(0x818, nullptr, 0);
		inst->AddMember(0x819, (char*)"0", 0);
		inst->AddMember(0x81a, (char*)"0", 0);
		inst->AddMember(0x81b, (char*)"0", 0);
		inst->AddMember(0x81c, nullptr, 0);
		inst->AddMember(0x7fe, nullptr, 0);
		inst->AddMember(0x7c9, (char*)"false", 0);
		inst->AddMember(0x81d, (char*)"false", 0);
		inst->AddMember(0x81e, (char*)"false", 0);

		inst->AddMethod(0x13a, &Handler_7FE2B0, &State_7FF7C0);
		inst->AddMethod(0x13c, &Handler_7FE2B0, &State_7FE320);
		inst->AddMethod(0x212, &Handler_7FE2B0, &State_7FF790);
		inst->AddMethod(0x213, &Handler_7FE2B0, &State_7FE7C0);
		inst->AddMethod(0x214, &Handler_7FE3B0, &State_7FF800);

		inst->AddLocal(&Handler_7FE2B0, nullptr);
		inst->AddLocal(&Handler_7FE3B0, nullptr);
		inst->AddLocal(&Handler_7FE900, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Root_Menu::Create();
