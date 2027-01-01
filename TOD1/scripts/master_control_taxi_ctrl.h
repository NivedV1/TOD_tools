// master_control_taxi_ctrl script class.
//
// Native ctor 0x783B80 in TOD-GOG.exe (the
// "master_control_taxi_ctrl" string at 0x9C71D4 is pushed at
// 0x783BAB and Scriptbaked ctor 0x48A530 is called at 0x783BB2 with
// ("master_control_taxi_ctrl" @0x9C71D4, "Node" @0x9BDE64, 0, 1));
// field_60 is stored at 0x783BC8: movl $0x7833B0,0x60(%esi)). Then
// 1 AddMember call (0x48AF10; 0xBD3, null, 0), 8 AddMethod calls
// (0x48A690; push order per triple is state, thread, id) and 6
// AddLocal calls (0x48A700; push order is type, proc). Local types
// are the DataType* globals the ctor loads: [0xA3CEB8]=tINTEGER,
// [0xA3CEC4]=tTRUTH, [0xA3CEE0]=tEntity.
//
// Registration shape: 8 methods (0x13A, 0x13C, 0x161, 0x37A, 0x37B,
// 0x37C, 0x37D, 0x37E). Unique thread handlers (2): 0x7833B0
// (field_60; the first seven methods) and 0x7837D0 (0x37E).
// StoreMethodInformation wrappers verified in GOG: 0x48CE10
// forwards with a2=0 and 0x48CDF0 with a2=-1. The [0xA3BA88]
// Store argument in State_783B50 is GlobalScriptsArray[185]
// (GetGlobalScriptById(126)).
//
// This file is the taxi passenger-list controller: the frame
// node's params+0x4 list(entity) is the taxi roster. State_783470
// (0x13C) filters unload-tagged nodes out of it (helper 0x62F310),
// State_7834F0 (0x37A) appends the args entity when absent,
// State_7835C0 (0x37B) erases every occurrence of it and
// State_7836A0 (0x37C) sets property 0xA to 1/0 on every element
// (and onto the args node when no element matched). Proc_7837D0 /
// State_7838E0 (0x37E) copy the 0x2AF/0x2D/0x2A property set from
// the frame's local0 vehicle node onto the Common84->58 chain's
// end node, then self-install. Native code dereferences the
// current node and params unchecked; null guards here are
// port-side. All 8 method handlers, both thread handlers
// (including field_60 Proc_7833B0) and all 6 locals are ported
// below in native order.
class master_control_taxi_ctrl : public Scriptbaked
{
public:
	static void Trace(const char* label)
	{
		static int logged = 0;
		static const bool enabled = std::getenv("TOD_SCRIPT_TRACE") != nullptr;
		if (enabled && logged < 400)
		{
			++logged;
			LogDump::LogA((char*)label);
		}
	}

	// Purpose: registered-node test for raw param words (native
	// dereferences them unchecked; port-side guard copied from
	// master_control_load_ctrl).
	static bool IsRegisteredNode(Node* node)
	{
		if (!node)
			return false;
		for (int b = 0; b < 6; ++b)
			for (Entity* e : g_AssetManager->m_NodesList[b])
				if ((Node*)e == node)
					return true;
		return false;
	}

	// Purpose: node-pointer param word by byte offset, or null
	// when the word is not a registered node.
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / 4];
		return IsRegisteredNode(result) ? result : nullptr;
	}
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}
	// Purpose: native 0x869E60 thunk sender (node script _48A7E0
	// direct send, master_control idiom).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }
	// Purpose: Common params+0x84 node (root of the Common chain
	// in State_7838E0's property-copy polls).
	static Node* Common84()
	{
		return ParamNode(CommonScriptNode, 0x84);
	}
	// Purpose: journal marker on a node when present (native
	// _86B4B0 dereferences the node unchecked).
	static void Marker(Node* node, const uint32_t marker)
	{
		if (node)
			node->_86B4B0(marker);
	}

	// Purpose: Global[65] list(entity) ops in repo PerformOperation
	// conventions (5 size, 10 index, 7 index-of, 4 erase-at,
	// 9 push_back), copied from master_control_load_ctrl's
	// EntityList* helpers. Native reads the roster count via
	// [list+8]/elemSize and elements via raw [[list+4]+4 +
	// index*elemSize] addressing; these ops are the port form.
	static int EntityListCount(const uint32_t listWord)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return 0;
		int count = 0;
		int* pp[2] = { &count, (int*)&word };
		listType->PerformOperation(5, pp);
		return count;
	}
	static uint32_t EntityListIndexWord(const uint32_t listWord, const int index)
	{
		uint32_t word = listWord;
		uint32_t out = 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return 0;
		int idx = index;
		int* pp[3] = { (int*)&out, &idx, (int*)&word };
		listType->PerformOperation(10, pp);
		return out;
	}
	static int EntityListIndexOf(const uint32_t listWord, const uint32_t valueWord)
	{
		uint32_t word = listWord;
		uint32_t val = valueWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return -1;
		int idx = -1;
		int* pp[3] = { &idx, (int*)&val, (int*)&word };
		listType->PerformOperation(7, pp);
		return idx;
	}
	static void EntityListEraseAt(const uint32_t listWord, const int index)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return;
		int idx = index;
		int* pp[2] = { &idx, (int*)&word };
		listType->PerformOperation(4, pp);
	}
	static void EntityListPushWord(const uint32_t listWord, const uint32_t valueWord)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return;
		int* pp[2] = { (int*)(uintptr_t)valueWord, (int*)&word };
		listType->PerformOperation(9, pp);
	}
	// Purpose: native 0x869E80 property poll (script-entity
	// GetEntityPropertyValue thunk), copied from
	// master_control_load_ctrl PollEntityProp.
	static void PollEntityProp(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}
	// Purpose: one-word property poll via @0x86A6A0
	// (GetScriptEntityPropertyValue on the node itself; the
	// 0x2AF/0x2D reads in State_7838E0).
	static void PollWord_86A6A0(Node* node, const int propertyId, uint32_t& out)
	{
		out = 0;
		if (node && IsRegisteredNode(node))
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}
	// Purpose: AddScriptProperty (@0x869EA0) with port-side
	// guards (master_control_realtime_input_ctrl AddProp_869EA0
	// precedent).
	static void AddProp_869EA0(Node* node, const int propertyIndex, const uint32_t* value)
	{
		if (node && IsRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, value);
	}
	// Purpose: CallPropertySetter (@0x86A6C0) with port-side
	// guards (native dereferences m_ScriptEntity unchecked);
	// the two setter sites in State_7838E0 routed via 0x86A6C0.
	static void CallSetter_86A6C0(Node* node, const int propertyId, const uint32_t* data)
	{
		if (node && IsRegisteredNode(node) && node->m_ScriptEntity)
			node->CallPropertySetter((unsigned short)propertyId, data);
	}

	// Native 0x7833B0 (field_60; thread handler for methods
	// 0x13A/0x13C/0x161/0x37A/0x37B/0x37C/0x37D, AddLocal x5:
	// tINTEGER, tINTEGER, tTRUTH, tINTEGER, tINTEGER), 0x7833B0-
	// 0x783429 ret (tail jmp PopFromCallstack), int3 pad to
	// 0x783430; no jump table (cmp/dec chain).
	// Purpose: the idle park for the taxi controller: state 0
	// adjusts the stack by 5 (its five locals) then parks;
	// states 1/2 gate pop(2) (-1 pops with the stack decremented
	// by 5, 1 returns, else parks; no saved callstack also
	// parks); other states pop the same way. Park: state=1,
	// Sleeping set / frame-wait clear, deadline -1
	// (MarkSleepingNoFrameWait, master_control_time_ctrl
	// Proc_783D00 precedent).
	static void Proc_7833B0(ScriptThread* t)
	{
		Trace("[master_control_taxi_ctrl] thread 0x7833b0\n");
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 5; ++i)
				t->DecrementStackSize();
			t->PopFromCallstack();
		};
		if (state == 1 || state == 2)
		{
			if (t->HasSavedCallStack())
			{
				const int result = t->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else if (state != 0)
		{
			popTail();
			return;
		}
		if (state == 0)
			t->AdjustStackSize(5);
		t->SetCurrentStackState(1);
		t->MarkSleepingNoFrameWait();
	}

	// Native 0x7837D0 (thread handler for method 0x37E, AddLocal
	// x1 tEntity local0), 0x7837D0-0x7838C1 ret (tail jmp
	// PopFromCallstack), jump table @0x7838C8 states 0..5 ->
	// 7837EB, 78380E x2, 783868, 78389C x2 (read from the table
	// dwords); int3 pad to 0x7838E0.
	// Purpose: the handover sleep thread State_7838E0 installs
	// and re-installs: state 0 adjusts by 1, sets state=1 and
	// sleeps 1.7s (@0x3FD9999A). States 1/2 gate(2), then journal
	// 0x12 on the Cache264 node, set its params+0x50=6 and send
	// -13 (nullptr) to the Cache254 node; states 3/4 (entry
	// @783868) park at state=4 sleeping -1.0s after gate(3);
	// states 4/5 gate(5) and pop (result 1 plain-returns). Pop
	// tail decrements the stack by 1. Gates -1 pop, 1 return.
	static void Proc_7837D0(ScriptThread* t)
	{
		Trace("[master_control_taxi_ctrl] thread 0x7837d0\n");
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!t->HasSavedCallStack())
				return true;
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		if (state < 0 || state > 5)
		{
			popTail();
			return;
		}
		if (state == 0)
		{
			t->AdjustStackSize(1);
			t->SetCurrentStackState(1);
			t->SetSleepTime(1.7f, false);
			return;
		}
		if (state == 4 || state == 5)
		{
			if (!gate(5))
				return;
			popTail();
			return;
		}
		if (state == 1 || state == 2)
		{
			if (!gate(2))
				return;
			if (Node* const cache264 = ParamNode(CacheScriptNode, 0x264))
			{
				cache264->_86B4B0(0x12);
				SetParamWord(cache264, 0x50, 6);
			}
			SendScript(ParamNode(CacheScriptNode, 0x254), -13, nullptr);
		}
		// States 3/4 entry @783868 and the gate(2) fallthrough.
		if (!gate(3))
			return;
		t->SetCurrentStackState(4);
		t->SetSleepTime(-1.0f, false);
	}

	// Native 0x783430 (method id 0x13A, thread Proc_7833B0).
	// Purpose: set local0 = 2 (the thread's first slot, via
	// [[thread+8]+4][CurrentLocalOffset]); Decrease tail jmp.
	static void State_783430(ScriptThread* t, void*)
	{
		Trace("[master_control_taxi_ctrl] state 0x783430\n");
		if (t)
			t->CurrentLocalSlot(0) = 2;
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x783450 (method id 0x161, thread Proc_7833B0).
	// Purpose: identical to State_783430 (local0 = 2); Decrease
	// tail jmp. Kept separate: distinct native address/handler.
	static void State_783450(ScriptThread* t, void*)
	{
		Trace("[master_control_taxi_ctrl] state 0x783450\n");
		if (t)
			t->CurrentLocalSlot(0) = 2;
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x783470 (method id 0x13C, thread Proc_7833B0).
	// Purpose: prune the frame node's params+0x4 list(entity)
	// roster: journal 0 on the node, run the filtered-clone
	// helper ScriptThread::FilterListPairEraseTaggedForUnload
	// (@0x62F310: pair {0, params+0x4 word}, CurrentScriptNode =
	// Common), journal 0 again, ListType::Delete (@0x8718D0) the
	// old params+0x4 list slot, store the filtered clone back
	// into params+0x4; Decrease tail (call form).
	static void State_783470(ScriptThread* t, void*)
	{
		Trace("[master_control_taxi_ctrl] state 0x783470\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Marker(node, 0);
		uint32_t pair[2] = { 0, ParamWord(node, 0x4) };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::FilterListPairEraseTaggedForUnload(t, pair);
		Marker(node, 0);
		if (DataType* const listType = (DataType*)GlobalScriptsArray[65])
		{
			if (node && node->m_Parameters)
				listType->Delete((char*)&node->m_Parameters[0x4 / 4]);
		}
		SetParamWord(node, 0x4, pair[0]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7834F0 (method id 0x37A, thread Proc_7833B0).
	// Purpose: append-once roster add: clear local1 (scan index)
	// and local2 (found flag), journal 0 on the node, compute
	// the params+0x4 list count into local3, and scan (journal 0
	// per pass) for the args word0 entity; on a match set
	// local2=1. When not found, journal 0 and op9-push the args
	// word into the roster; Decrease tail.
	static void State_7834F0(ScriptThread* t, void* args)
	{
		Trace("[master_control_taxi_ctrl] state 0x7834f0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (t)
		{
			t->CurrentLocalSlot(1) = 0;
			t->CurrentLocalSlot(2) = 0;
		}
		Marker(node, 0);
		const int count = EntityListCount(ParamWord(node, 0x4));
		if (t)
			t->CurrentLocalSlot(3) = count;
		if (t && t->CurrentLocalSlot(1) < count)
		{
			for (;;)
			{
				Marker(node, 0);
				const uint32_t elem = EntityListIndexWord(ParamWord(node, 0x4), t->CurrentLocalSlot(1));
				if (elem == ArgWord(args))
				{
					t->CurrentLocalSlot(2) = 1;
					break;
				}
				++t->CurrentLocalSlot(1);
				if (t->CurrentLocalSlot(1) >= count)
					break;
			}
		}
		if (t && t->CurrentLocalSlot(2) == 0)
		{
			Marker(node, 0);
			EntityListPushWord(ParamWord(node, 0x4), ArgWord(args));
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7835C0 (method id 0x37B, thread Proc_7833B0).
	// Purpose: erase-all roster remove: journal 0, op7
	// index-of the args word0 in the params+0x4 list into
	// local4; while the index is > -1: journal 0, op4 erase-at,
	// journal 0, re-index into local4. Decrease tail.
	static void State_7835C0(ScriptThread* t, void* args)
	{
		Trace("[master_control_taxi_ctrl] state 0x7835c0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Marker(node, 0);
		int index = EntityListIndexOf(ParamWord(node, 0x4), ArgWord(args));
		if (t)
			t->CurrentLocalSlot(4) = index;
		while (index > -1)
		{
			Marker(node, 0);
			EntityListEraseAt(ParamWord(node, 0x4), index);
			Marker(node, 0);
			index = EntityListIndexOf(ParamWord(node, 0x4), ArgWord(args));
			if (t)
				t->CurrentLocalSlot(4) = index;
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7836A0 (method id 0x37C, thread Proc_7833B0).
	// Purpose: roster property sweep: clear local1 (index) and
	// local2 (matched flag), journal 0, count into local3; per
	// element (journal 0 each): AddScriptProperty(0xA, {1}) when
	// the element equals the args word0 (setting local2=1),
	// else AddScriptProperty(0xA, {0}), each after its own
	// journal 0. After the sweep, when local2 is clear and the
	// args word is nonzero, AddScriptProperty(0xA, {1}) on the
	// args node itself; Decrease tail.
	static void State_7836A0(ScriptThread* t, void* args)
	{
		Trace("[master_control_taxi_ctrl] state 0x7836a0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t argsWord = ArgWord(args);
		if (t)
			t->CurrentLocalSlot(1) = 0;
		Marker(node, 0);
		const int count = EntityListCount(ParamWord(node, 0x4));
		if (t)
		{
			t->CurrentLocalSlot(2) = 0;
			t->CurrentLocalSlot(3) = count;
			if (t->CurrentLocalSlot(1) < count)
			{
				for (;;)
				{
					Marker(node, 0);
					const uint32_t elem = EntityListIndexWord(ParamWord(node, 0x4), t->CurrentLocalSlot(1));
					const uint32_t one = 1;
					const uint32_t zero = 0;
					if (elem == argsWord)
					{
						Marker(node, 0);
						AddProp_869EA0((Node*)(uintptr_t)elem, 0xa, &one);
						t->CurrentLocalSlot(2) = 1;
					}
					else
					{
						Marker(node, 0);
						AddProp_869EA0((Node*)(uintptr_t)elem, 0xa, &zero);
					}
					++t->CurrentLocalSlot(1);
					if (t->CurrentLocalSlot(1) >= count)
						break;
				}
			}
			if (t->CurrentLocalSlot(2) == 0 && argsWord != 0)
			{
				const uint32_t one = 1;
				AddProp_869EA0((Node*)(uintptr_t)argsWord, 0xa, &one);
			}
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7838E0 (method id 0x37E, thread Proc_7837D0).
	// Purpose: vehicle property copy and self-install. When the
	// args word0 is zero: send -15 (nullptr) to Common84. Else
	// clear local0, poll property 4 (@0x869E80) on Common84->58;
	// when nonzero, re-poll it as a node and poll property 5 on
	// that node into local0. When local0 is set, poll property
	// 5 on the args node (bail to the 0x379 trigger when zero),
	// then per step re-poll property 5 on the args node and
	// copy local0's property into the node that property 0x2AF
	// resolves to: AddScriptProperty(0x20) from GetProp 0x2AF,
	// CallPropertySetter(0x2AF) from GetProp 0x2AF,
	// AddScriptProperty(0x21) from GetProp 0x2AF,
	// AddScriptProperty(0x29) from GetProp 0x2D,
	// CallPropertySetter(0x2D) from GetProp 0x2D, and
	// AddScriptProperty(0x2A) from Poll(0x2A). Finally poll
	// property 5 on the args node again and
	// TriggerGlobalScript(0x30F, {0}) on the polled node
	// (bail to Decrease on a saved callstack, skipping 0x379).
	// The 0x379 path fires TriggerGlobalScript(0x379, {1}) on
	// the args node (buffer words past [0] are native stack
	// leftovers, modelled zero). Common tail: bail to Decrease
	// on a saved callstack, else self-install Proc_7837D0 via
	// StoreMethodInformation @0x48CDF0 (a3=nullptr,
	// CurrentScriptNode captured at entry, nullptr); Decrease.
	static void State_7838E0(ScriptThread* t, void* args)
	{
		Trace("[master_control_taxi_ctrl] state 0x7838e0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t argsWord = ArgWord(args);
		uint32_t out = 0;
		if (argsWord == 0)
		{
			SendScript(Common84(), -15, nullptr);
		}
		else
		{
			if (t)
				t->CurrentLocalSlot(0) = 0;
			Node* const common58 = ParamNode(Common84(), 0x58);
			PollEntityProp(common58, 4, out);
			if (out != 0)
			{
				PollEntityProp(common58, 4, out);
				uint32_t out2 = 0;
				PollEntityProp((Node*)(uintptr_t)out, 5, out2);
				if (t)
					t->CurrentLocalSlot(0) = (int)out2;
			}
			bool fire379 = true;
			if (t && t->CurrentLocalSlot(0) != 0)
			{
				uint32_t poll = 0;
				PollEntityProp((Node*)(uintptr_t)argsWord, 5, poll);
				if (poll != 0)
				{
					fire379 = false;
					auto vehicleNode = [&]() -> Node* {
						return (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(0);
					};
					uint32_t copyWord = 0;
					PollEntityProp((Node*)(uintptr_t)argsWord, 5, poll);
					PollWord_86A6A0(vehicleNode(), 0x2af, copyWord);
					AddProp_869EA0((Node*)(uintptr_t)copyWord, 0x20, &copyWord);
					PollEntityProp((Node*)(uintptr_t)argsWord, 5, poll);
					PollWord_86A6A0(vehicleNode(), 0x2af, copyWord);
					CallSetter_86A6C0((Node*)(uintptr_t)copyWord, 0x2af, &copyWord);
					PollEntityProp((Node*)(uintptr_t)argsWord, 5, poll);
					PollWord_86A6A0(vehicleNode(), 0x2af, copyWord);
					AddProp_869EA0((Node*)(uintptr_t)copyWord, 0x21, &copyWord);
					PollEntityProp((Node*)(uintptr_t)argsWord, 5, poll);
					PollWord_86A6A0(vehicleNode(), 0x2d, copyWord);
					AddProp_869EA0((Node*)(uintptr_t)copyWord, 0x29, &copyWord);
					PollEntityProp((Node*)(uintptr_t)argsWord, 5, poll);
					PollWord_86A6A0(vehicleNode(), 0x2d, copyWord);
					CallSetter_86A6C0((Node*)(uintptr_t)copyWord, 0x2d, &copyWord);
					PollEntityProp((Node*)(uintptr_t)argsWord, 5, poll);
					PollEntityProp(vehicleNode(), 0x2a, copyWord);
					AddProp_869EA0((Node*)(uintptr_t)copyWord, 0x2a, &copyWord);
					PollEntityProp((Node*)(uintptr_t)argsWord, 5, poll);
					if (Node* const target = (Node*)(uintptr_t)poll)
					{
						if (IsRegisteredNode(target))
						{
							uint32_t buf[1] = { 0 };
							target->TriggerGlobalScript(0x30f, buf);
						}
					}
					if (t->HasSavedCallStack())
					{
						t->DecreaseStateMessageCount();
						return;
					}
				}
			}
			if (fire379)
			{
				if (Node* const target = (Node*)(uintptr_t)argsWord)
				{
					if (IsRegisteredNode(target))
					{
						uint32_t buf[1] = { 1 };
						target->TriggerGlobalScript(0x379, buf);
					}
				}
			}
		}
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (t)
			t->StoreMethodInformation(&Proc_7837D0, -1, nullptr, node, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x783B50 (method id 0x37D, thread Proc_7833B0).
	// Purpose: install Proc_7837D0 over Proc_7833B0 via
	// StoreMethodInformation @0x48CE10 (a2=0; CurrentScriptNode,
	// Global[185] [0xA3BA88]); Decrease tail jmp.
	static void State_783B50(ScriptThread* t, void*)
	{
		Trace("[master_control_taxi_ctrl] state 0x783b50\n");
		if (t)
			t->StoreMethodInformation(&Proc_7833B0, 0, &Proc_7837D0, ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[185]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_taxi_ctrl", "Node", false, true);

		//	*(inst+0x60) = 0x7833B0 at 0x783BC8 in native ctor 0x783B80.
		inst->SetField60(&Proc_7833B0);

		inst->AddMember(0xbd3, nullptr, 0);

		inst->AddMethod(0x13a, &Proc_7833B0, &State_783430);
		inst->AddMethod(0x13c, &Proc_7833B0, &State_783470);
		inst->AddMethod(0x161, &Proc_7833B0, &State_783450);
		inst->AddMethod(0x37a, &Proc_7833B0, &State_7834F0);
		inst->AddMethod(0x37b, &Proc_7833B0, &State_7835C0);
		inst->AddMethod(0x37c, &Proc_7833B0, &State_7836A0);
		inst->AddMethod(0x37d, &Proc_7833B0, &State_783B50);
		inst->AddMethod(0x37e, &Proc_7837D0, &State_7838E0);

		inst->AddLocal(&Proc_7833B0, tINTEGER);
		inst->AddLocal(&Proc_7833B0, tINTEGER);
		inst->AddLocal(&Proc_7833B0, tTRUTH);
		inst->AddLocal(&Proc_7833B0, tINTEGER);
		inst->AddLocal(&Proc_7833B0, tINTEGER);
		inst->AddLocal(&Proc_7837D0, tEntity);

		inst->CalculateSize();

		return inst;
	};
};

master_control_taxi_ctrl::Create();
