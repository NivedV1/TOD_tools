// master_control_resource_sub_ctrl script class.
//
// Native ctor 0x766C20 in TOD-GOG.exe (objdump: the
// "master_control_resource_sub_ctrl" string at 0x9C6EBC is pushed at
// 0x766C4B and Scriptbaked ctor 0x48A530 is called at 0x766C52 with
// ("master_control_resource_sub_ctrl" @0x9C6EBC, "Node" @0x9BDE64, 0, 1),
// i.e. ("master_control_resource_sub_ctrl", "Node", false, true) as
// below; field_60 is stored at 0x766C6B: movl $0x7618C0,0x60(%esi)).
// Then 27 AddMember calls (0x48AF10; order/defaults verified against
// the ctor push triples and unchanged), 11 AddMethod calls (0x48A690;
// push order per triple is state, thread, id -- port
// AddMethod(id, thread, state)) and 14 AddLocal calls (0x48A700; push
// order is type, proc). Local types are the DataType* globals the
// ctor loads: [0xA3CEB8]=tINTEGER, [0xA3CEE0]=tEntity,
// [0xA3CEC0]=tNUMBER, [0xA3CEC4]=tTRUTH. Thread procs: 0x7618C0
// (field_60, locals x2 tINTEGER; methods 0x13A/0x13C/0x161/0x1D7) and
// 0x7660E0 (locals x12: tEntity, tINTEGER x2, tNUMBER, tTRUTH,
// tEntity, tTRUTH, tEntity, tTRUTH, tINTEGER x2, tNUMBER; methods
// 0x27C/0x28E/0x2AE/0x2BD/0x2FF/0x3C8/0x3C9). The GlobalScriptsArray
// index for the native [0xA3BACC] word used by the two Store states
// below is 202 (base 0xA3B7A4 from [65] @0xA3B8A8 and [175]
// @0xA3BA60, both inside the array: (0xA3BACC-0xA3B7A4)/4 = 202).
// StoreMethodInformation wrappers verified in GOG: 0x48CE10 forwards
// with a2=0 and 0x48CDF0 with a2=-1 into 0x48CD70. ListType
// PerformOperation args are pointers to words in this port (see the
// List*Word helpers below; op7 takes {&out, &key, &list} per the
// port ListType op7 case and master_control_load_ctrl's
// BlockListIndexOf).
//
// Ported below (11 of 11 method states): Proc_7618C0 (field_60),
// Proc_7660E0 (main thread machine, states 0..30 from the jump
// table @0x766B10), State_761940 (0x13C), State_761BD0 (0x28E),
// State_761CC0 (0x3C9), State_763BF0 (0x13A) with Helper_763700 and
// Helper_763440, State_763C50 (0x1D7) via Helper_763440,
// State_763C70 (0x27C) via Helper_762070, State_763C90 (0x2FF),
// State_765920 (0x2AE) via Helper_763FF0,
// State_766B90 (0x3C8) via Helper_765FA0, State_766BB0 (0x2BD,
// 0x48CDF0 a2=-1 store) and State_766BE0 (0x161, 0x48CE10 a2=0
// store). Helpers ported below: 0x7607F0, 0x760850, 0x760940,
// 0x761D80, 0x762070, 0x762160, 0x763110, 0x7631F0, 0x763440,
// 0x763700, 0x763890, 0x763D90, 0x763FF0, 0x629AD0 (shared
// quaternion), 0x764EA0, 0x765940, 0x7659F0, 0x765AA0, 0x765D20
// and 0x765FA0. Native code dereferences the current node and
// params unchecked; null guards here are port-side.
//
// TODO: nothing outstanding in this file (11/11 method states,
// both thread procs, 14/14 locals, and every helper in the closure
// ported above). field_60 (0x7618C0) is ported above.

class master_control_resource_sub_ctrl : public Scriptbaked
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

	// Purpose: registered-node test for raw param/list words
	// (native dereferences them unchecked; port-side guard copied
	// from master_control_load_ctrl).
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

	// Purpose: node-pointer param word by byte offset, or null when
	// the word is not a registered node.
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
	// Purpose: store a float in a param word by byte offset
	// (Helper_763440's params+0x08/+0x14/+0x24/+0x2C float writes).
	static void SetParamFloat(Node* node, int byteOffset, const float value)
	{
		const float* const src = &value;
		SetParamWord(node, byteOffset, *reinterpret_cast<const uint32_t*>(src));
	}
	// Purpose: native 0x869E60 thunk sender (node script _48A7E0
	// direct send, master_control idiom).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }

	// Purpose: native 0x869E80 thunk poll (script-entity property
	// read into out; zeroed first, load_ctrl precedent).
	static void PollEntityProp(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	// Purpose: native 0x86A6A0 GetScriptEntityPropertyValue poll
	// on a node (out zeroed first, save_ctrl PollScriptProp
	// precedent).
	static void PollScriptProp(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && IsRegisteredNode(node))
			node->GetScriptEntityPropertyValue((int)propertyIndex, (uint8_t*)&out);
	}

	// Purpose: raw node word at a native byte offset (e.g. node
	// +0x50/+0x10C bitfield reads), or 0 for an unusable node
	// (character_placeholder NodeWordVal precedent).
	static uint32_t RawNodeWord(Node* node, const int byteOffset)
	{
		return (node && IsRegisteredNode(node))
			? *reinterpret_cast<const uint32_t*>((const char*)node + byteOffset) : 0;
	}
	static float SlotFloat(ScriptThread* t, const int index)
	{
		const int word = t ? t->CurrentLocalSlot(index) : 0;
		return *reinterpret_cast<const float*>(&word);
	}
	static void SetSlotFloat(ScriptThread* t, const int index, const float value)
	{
		if (t)
			t->CurrentLocalSlot(index) = (int)*reinterpret_cast<const uint32_t*>(&value);
	}
	// Purpose: node check for a raw word (0 or unregistered -> null).
	static Node* WordNode(const uint32_t word)
	{
		Node* const node = word ? (Node*)(uintptr_t)word : nullptr;
		return (node && IsRegisteredNode(node)) ? node : nullptr;
	}

	// Purpose: repo-convention ListType wrappers by global index
	// (65=list(entity) @0xA3B8A8, 334=list(truth) @0xA3BCDC): args
	// are pointers to words (op3 clear, op4 erase-at, op5 size,
	// op7 index-of with {&out,&key,&list}, op10 index).
	static void ListClearWord(const uint32_t listWord, const int globalIndex)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !word)
			return;
		int* pp[1] = { (int*)&word };
		listType->PerformOperation(3, pp);
	}
	static void ListEraseAtWord(const uint32_t listWord, const int globalIndex, const int index)
	{
		uint32_t word = listWord;
		int idx = index;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !word)
			return;
		int* pp[2] = { &idx, (int*)&word };
		listType->PerformOperation(4, pp);
	}
	static int ListCountWord(const uint32_t listWord, const int globalIndex)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !word)
			return 0;
		int count = 0;
		int* pp[2] = { &count, (int*)&word };
		listType->PerformOperation(5, pp);
		return count;
	}
	static int ListFindIndexWord(const uint32_t listWord, const int globalIndex, const uint32_t keyWord)
	{
		uint32_t key = keyWord;
		uint32_t word = listWord;
		int idx = -1;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !word)
			return -1;
		int* pp[3] = { &idx, (int*)&key, (int*)&word };
		listType->PerformOperation(7, pp);
		return idx;
	}
	static uint32_t ListIndexWord(const uint32_t listWord, const int globalIndex, const int index)
	{
		uint32_t word = listWord;
		uint32_t out = 0;
		int idx = index;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !word)
			return 0;
		int* pp[3] = { (int*)&out, &idx, (int*)&word };
		listType->PerformOperation(10, pp);
		return out;
	}
	// Purpose: ListType op9 push_back of a word (element value
	// inline in pp[0], list word by pointer in pp[1]; save_ctrl
	// ListPushWord precedent).
	static void ListPushWord(const uint32_t listWord, const int globalIndex, const uint32_t valueWord)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !word)
			return;
		int* pp[2] = { (int*)(uintptr_t)valueWord, (int*)&word };
		listType->PerformOperation(9, pp);
	}
	// Purpose: ListType op10 element-words read into a caller
	// buffer (struct elements; master_mission_ctrl
	// MissionListIndexWords precedent). Buffer must be sized to
	// the element type.
	// Purpose: ListType op11 assign-at of a word (index/value/list
	// by pointer, save_ctrl ListAssignWord precedent).
	static void ListAssignWord(const uint32_t listWord, const int globalIndex, const int index, const uint32_t valueWord)
	{
		uint32_t word = listWord;
		uint32_t val = valueWord;
		int idx = index;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !word)
			return;
		int* pp[3] = { &idx, (int*)&val, (int*)&word };
		listType->PerformOperation(11, pp);
	}
	static void ListIndexWords(const uint32_t listWord, const int globalIndex, const int index, uint32_t* out)
	{
		if (!listWord || !out)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType)
			return;
		int idx = index;
		uint32_t word = listWord;
		int* pp[3] = { (int*)out, &idx, (int*)&word };
		listType->PerformOperation(10, pp);
	}

	// Purpose: word 2 of the s_mission_data element at index in a
	// Global[290] list(s_mission_data) word (Helper_763440 case 0's
	// [[list+4]+4]+idx*stride+8 raw read; op10 into a 17-word
	// buffer per master_mission_ctrl's MissionListIndexWords).
	static uint32_t MissionElemWord2(const uint32_t listWord, const int index)
	{
		uint32_t buf[17] = {};
		DataType* const listType = (DataType*)GlobalScriptsArray[290];
		if (!listType || !listWord)
			return 0;
		uint32_t word = listWord;
		int idx = index;
		int* pp[3] = { (int*)buf, &idx, (int*)&word };
		listType->PerformOperation(10, pp);
		return buf[2];
	}

	// Native 0x7618C0 (field_60; thread handler for methods
	// 0x13A/0x13C/0x161/0x1D7, AddLocal x2 tINTEGER), 0x7618C0-0x761939
	// ret, int3 pad to 0x761940; no jump table (cmp/dec chain on
	// [thread+0x40]+8 state).
	// Purpose: park thread handler for the resource sub-controller:
	// state 0 AdjustStackSize(2) (0x48E6A0), then park. States 1/2:
	// saved-callstack gate index 2 (0x48E8F0); -1 -> pop tail, 1 ->
	// return, else park. Any other state: pop tail. Pop tail
	// @0x7618F2: StackSize -= 2 ([thread+0x34] addw $-2, matching the
	// state-0 Adjust(2)), then PopFromCallstack (0x48E470 tail jmp).
	// Park @0x761909: state=1, clear SleepRealTime/set Sleeping,
	// deadline -1 at [thread+0x2c] (native also calls GetSceneTime
	// 0x48CD00 when bit 25 was clear and discards the result; omitted
	// here, as in master_control_resource_ctrl Proc_75ED50).
	static void Proc_7618C0(ScriptThread* t)
	{
		Trace("[master_control_resource_sub_ctrl] thread 0x7618C0\n");
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 2; ++i)
				t->DecrementStackSize();
			t->PopFromCallstack();
		};
		if (state == 0)
		{
			t->AdjustStackSize(2);
		}
		else if (state == 1 || state == 2)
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
		else
		{
			popTail();
			return;
		}
		t->SetCurrentStackState(1);
		t->MarkSleepingNoFrameWait();
	}

	// Native 0x7660E0 (thread handler for 7 methods, AddLocal x12:
	// slot0 tEntity, slot1 tINTEGER, slot2 tINTEGER, slot3 tNUMBER,
	// slot4 tTRUTH, slot5 tEntity, slot6 tTRUTH, slot7 tEntity,
	// slot8 tTRUTH, slot9 tINTEGER, slot10 tINTEGER,
	// slot11 tNUMBER), 0x7660E0-0x766B0F ret, jump table @0x766B10
	// states 0..30 -> 76611B,766133,766133,76631F,76617B,76617B,
	// 7663A1,766438,766492,766651,7666A7,7667C9,766AFC,766AFC,
	// 7661A8,7661A8,76684C,766AFC,7661D5,7661D5,7661E7,7661E7,
	// 76622C,76625D,76625D,766296,766296,7662CF,7662CF,7662DA,
	// 7662DA (read from the table dwords); pop tail @0x766AFC:
	// StackSize -= 12, PopFromCallstack. Census (direct calls in
	// 0x7660E0-0x766B10): gates 0x48E8F0 x16, _86B4B0 x21, ListType
	// vtable+0x44 x9, sends 0x869E60 x3, IsDisabled 0x88C8D0 x3,
	// polls 0x86A6A0 x2, helpers 0x762160 / 0x763FF0 / 0x765FA0 /
	// 0x765D20 / 0x765AA0 / 0x760940 / 0x763890 / 0x763D90 x1 each,
	// SetScriptPriority 0x4A0C40, TriggerGlobalScript 0x86A340.
	// Purpose: 31-state gate machine driving the params+0x48..0x68
	// entity lists (slot3 float timer decremented by
	// Scene::RealTimePassed [0xA3DCC0] at the float-dec tails;
	// frame-wait park tails @0x766A6F/@0x7669C4/@0x766AD2 share the
	// SetFrameWait(+1) shape). State 0: AdjustStackSize(12),
	// state=1, frame-wait @0x766A6F. States 1/2: gate 2, marker
	// 0x18, params+0x68=1, SetScriptPriority(1), Helper_763FF0
	// block @0x76630E. State 3: gate 3 -> params+0x68==0 ? state=4
	// frame-wait : slot3 = params+0x20 float, @0x76635A loop.
	// States 4/5: gate 5 -> @0x766350 slot3 load. State 6: gate 6
	// -> @0x7663C3. State 7: gate 7 -> parent params+0xC ? (Helper_
	// 765D20 -> slot5, gate 8 block) : Helper_763D90 -> @0x766941.
	// State 8: gate 8 -> slot5==0 ? slot10=0/slot5=0 -> @0x766941 :
	// IsDisabled(slot5) ? (markers 0x10 x2, erase slot5 from
	// params+0x48, @0x76635A) : (slot6=1, marker 0x11, count checks,
	// re-IsDisabled -> erase params+0x48/@0x76635A or -13 send @
	// 0x766605). State 9: gate 9 -> parent params+0xC==0 ?
	// @0x76635A : Helper_765AA0 -> slot7, gate 10 block @0x7666C9
	// (slot7==0 ? slot6=0 : Helper_760940{slot5,slot7}==0 ? slot6=0
	// : Helper_763890(slot7), erase-not-found in params+0x4C).
	// State 11: gate 11 -> parent params+0xC==0 ? slot9=1/slot5=0 :
	// IsDisabled(slot5) ? state=14 frame-wait : TriggerGlobalScript
	// (0x300) on slot5, gate 16 block @0x76686E (markers 0x10 x2,
	// erase slot5 from params+0x48, marker 0x11, push slot5 into
	// params+0x4C, slot4=1, slot5=0) -> @0x766941. States 14/15:
	// gate 15 -> @0x76682D TriggerGlobalScript block. State 16:
	// gate 16 entry. States 12/13/17: pop tail. States 18/19:
	// gate 0x13 -> slot3 float-dec -> @0x76630E. States 20/21:
	// gate 0x15 -> float-dec, Helper_762160, gate 0x16 -> state
	// 0x17 frame-wait. State 22: gate 0x16 entry. States 23/24:
	// gate 0x18 -> float-dec -> @0x76635A. States 25/26: gate 0x1A
	// -> float-dec -> @0x76695D. States 27/28: gate 0x1C -> float-
	// dec -> @0x76630E. States 29/30: gate 0x1E -> float-dec ->
	// @0x76630E. @0x76635A: slot3>0 ? @0x76630E : marker 0x11,
	// slot4=0, Helper_765FA0 when params+0x4C count > params+0x18
	// (gate 6), marker 0x10 block @0x7663C3 (params+0x48 count<=0 ?
	// slot10=0 -> @0x766941 : marker 0x10, poll-0x27F on params+0x48
	// elem0, send -13 {poll} to parent, gate 7 -> @0x76645A).
	// @0x766941 common tail: params+0x68!=0 -> @0x766974 (marker
	// 0x11; params+0x4C count >= params+0x18 ? params+0x6C--/
	// params+0x68=0 (markers 0x19/0x18) state 0x1B : slot4==0 ?
	// same dec state 0x1D : @0x76635A); params+0x1C==0 -> marker
	// 0x15, params+0x5C count<=0 ? state 0x17 : state 0x14
	// frame-wait; else slot11 = params+0x24 float -> @0x76695D
	// (slot11>0 ? slot11 -= RealTimePassed, state 0x19 : @0x76635A).
	static void Proc_7660E0(ScriptThread* t)
	{
		Trace("[master_control_resource_sub_ctrl] thread 0x7660E0\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		uint32_t hbuf[3] = {};
		uint32_t elemWord = 0;
		int index = -1;
		uint32_t pollv = 0;
		bool disabled = false;
		Node* parent = nullptr;
		auto popTail = [&]() {
			for (int i = 0; i < 12; ++i)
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
		auto frameWaitTail = [&]() {
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto slot3Dec = [&]() {
			SetSlotFloat(t, 3, SlotFloat(t, 3) - Scene::RealTimePassed);
		};
		if (state < 0 || state > 30)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto block0;
		case 1: case 2: goto blockGate2;
		case 3: goto blockGate3;
		case 4: case 5: goto blockGate5;
		case 6: goto blockGate6;
		case 7: goto blockGate7;
		case 8: goto blockGate8;
		case 9: goto blockGate9;
		case 10: goto blockGate10;
		case 11: goto blockGate11;
		case 12: case 13: case 17: popTail(); return;
		case 14: case 15: goto blockGate15;
		case 16: goto blockGate16;
		case 18: case 19: goto blockGate19;
		case 20: case 21: goto blockGate21;
		case 22: goto blockGate22;
		case 23: case 24: goto blockGate24;
		case 25: case 26: goto blockGate26;
		case 27: case 28: goto blockGate28;
		case 29: case 30: goto blockGate30;
		}
	block0:
		t->AdjustStackSize(12);
		t->SetCurrentStackState(1);
		frameWaitTail();
		return;
	blockGate2:
		if (!gate(2))
			return;
		if (node)
			node->_86B4B0(0x18);
		SetParamWord(node, 0x68, 1);
		if (node)
			node->SetScriptPriority(1);
		goto block76630E;
	blockGate3:
		if (!gate(3))
			return;
		goto block766341;
	blockGate5:
		if (!gate(5))
			return;
		goto block766350;
	blockGate6:
		if (!gate(6))
			return;
		goto block7663C3;
	blockGate7:
		if (!gate(7))
			return;
		goto block76645A;
	blockGate8:
		if (!gate(8))
			return;
		goto block7664B4;
	blockGate9:
		if (!gate(9))
			return;
		goto block766673;
	blockGate10:
		if (!gate(10))
			return;
		goto block7666C9;
	blockGate11:
		if (!gate(11))
			return;
		goto block7667EB;
	blockGate15:
		if (!gate(15))
			return;
		goto block76682D;
	blockGate16:
		if (!gate(16))
			return;
		goto block76686E;
	blockGate19:
		if (!gate(0x13))
			return;
		goto blockFloatDec30E;
	blockGate21:
		if (!gate(0x15))
			return;
		slot3Dec();
		ScriptThread::CurrentScriptNode = node;
		Helper_762160(t, nullptr);
		if (!gate(0x16))
			return;
		t->SetCurrentStackState(0x17);
		frameWaitTail();
		return;
	blockGate22:
		if (!gate(0x16))
			return;
		t->SetCurrentStackState(0x17);
		frameWaitTail();
		return;
	blockGate24:
		if (!gate(0x18))
			return;
		slot3Dec();
		goto block76635A;
	blockGate26:
		if (!gate(0x1a))
			return;
		slot3Dec();
		goto block95D;
	blockGate28:
		if (!gate(0x1c))
			return;
		goto blockFloatDec30E;
	blockGate30:
		if (!gate(0x1e))
			return;
	blockFloatDec30E:
		slot3Dec();
		goto block76630E;
	block76630E:
		ScriptThread::CurrentScriptNode = node;
		Helper_763FF0(t, nullptr);
		if (!gate(3))
			return;
	block766341:
		if (ParamWord(node, 0x68) == 0)
		{
			t->SetCurrentStackState(4);
			frameWaitTail();
			return;
		}
	block766350:
		pollv = ParamWord(node, 0x20);
		SetSlotFloat(t, 3, *reinterpret_cast<const float*>(&pollv));
	block76635A:
		if (0.0f > SlotFloat(t, 3))
			goto block76630E;
		t->CurrentLocalSlot(4) = 0;
		if (node)
			node->_86B4B0(0x11);
		if (ListCountWord(ParamWord(node, 0x4c), 65) > (int)ParamWord(node, 0x18))
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_765FA0(t, nullptr);
			if (!gate(6))
				return;
		}
	block7663C3:
		if (node)
			node->_86B4B0(0x10);
		if (ListCountWord(ParamWord(node, 0x48), 65) <= 0)
		{
			t->CurrentLocalSlot(10) = 0;
			goto block766941;
		}
		parent = node ? node->m_Parent : nullptr;
		if (node)
			node->_86B4B0(0x10);
		PollScriptProp(WordNode(ListIndexWord(ParamWord(node, 0x48), 65, 0)), 0x27f, pollv);
		{
			uint32_t sbuf[1] = { pollv };
			SendScript(parent, -13, sbuf);
		}
		if (!gate(7))
			return;
	block76645A:
		parent = node ? node->m_Parent : nullptr;
		if (ParamWord(parent, 0xc) == 0)
			goto block76692A;
		hbuf[0] = 0;
		hbuf[1] = 1;
		ScriptThread::CurrentScriptNode = node;
		Helper_765D20(t, hbuf);
		t->CurrentLocalSlot(5) = (int)hbuf[0];
		if (!gate(8))
			return;
	block7664B4:
		elemWord = (uint32_t)t->CurrentLocalSlot(5);
		if (elemWord == 0)
		{
			t->CurrentLocalSlot(10) = 0;
			goto block766921;
		}
		disabled = false;
		if (Node* const slot5Node = WordNode(elemWord))
			slot5Node->IsDisabled(&disabled);
		if (disabled)
		{
			if (node)
			{
				node->_86B4B0(0x10);
				node->_86B4B0(0x10);
			}
			index = ListFindIndexWord(ParamWord(node, 0x48), 65, elemWord);
			ListEraseAtWord(ParamWord(node, 0x48), 65, index);
			goto block76635A;
		}
		t->CurrentLocalSlot(6) = 1;
		if (node)
			node->_86B4B0(0x11);
		if (ListCountWord(ParamWord(node, 0x4c), 65) < (int)ParamWord(node, 0x18))
			goto block76678E;
		disabled = false;
		if (Node* const slot5Node = WordNode(elemWord))
			slot5Node->IsDisabled(&disabled);
		if (disabled)
		{
			if (node)
			{
				node->_86B4B0(0x10);
				node->_86B4B0(0x10);
			}
			index = ListFindIndexWord(ParamWord(node, 0x48), 65, elemWord);
			ListEraseAtWord(ParamWord(node, 0x48), 65, index);
			goto block76635A;
		}
		parent = node ? node->m_Parent : nullptr;
		if (node)
			node->_86B4B0(0x10);
		PollScriptProp(WordNode(ListIndexWord(ParamWord(node, 0x48), 65, 0)), 0x27f, pollv);
		{
			uint32_t sbuf[1] = { pollv };
			SendScript(parent, -13, sbuf);
		}
		if (!gate(9))
			return;
	block766673:
		parent = node ? node->m_Parent : nullptr;
		if (ParamWord(parent, 0xc) == 0)
			goto block76635A;
		hbuf[0] = 0;
		hbuf[1] = 1;
		ScriptThread::CurrentScriptNode = node;
		Helper_765AA0(t, hbuf);
		t->CurrentLocalSlot(7) = (int)hbuf[0];
		if (!gate(10))
			return;
	block7666C9:
		elemWord = (uint32_t)t->CurrentLocalSlot(7);
		if (elemWord == 0)
		{
			t->CurrentLocalSlot(6) = 0;
			goto block76678E;
		}
		hbuf[0] = 0;
		hbuf[1] = (uint32_t)t->CurrentLocalSlot(5);
		hbuf[2] = elemWord;
		ScriptThread::CurrentScriptNode = node;
		Helper_760940(t, hbuf);
		if (hbuf[0] == 0)
		{
			t->CurrentLocalSlot(6) = 0;
			goto block76678E;
		}
		{
			uint32_t ebuf[2] = { 0, elemWord };
			ScriptThread::CurrentScriptNode = node;
			Helper_763890(t, ebuf);
			if (ebuf[0] == 0)
				goto block76678E;
		}
		if (node)
		{
			node->_86B4B0(0x11);
			node->_86B4B0(0x11);
		}
		index = ListFindIndexWord(ParamWord(node, 0x4c), 65, elemWord);
		if (index < 0)
			ListEraseAtWord(ParamWord(node, 0x4c), 65, index);
	block76678E:
		if (t->CurrentLocalSlot(6) == 0)
			goto block766921;
		parent = node ? node->m_Parent : nullptr;
		{
			uint32_t sbuf[2] = { (uint32_t)t->CurrentLocalSlot(5), ParamWord(parent, 0x10) };
			SendScript(parent, -14, sbuf);
		}
		if (!gate(11))
			return;
	block7667EB:
		parent = node ? node->m_Parent : nullptr;
		if (ParamWord(parent, 0xc) == 0)
		{
			t->CurrentLocalSlot(9) = 1;
			t->CurrentLocalSlot(5) = 0;
			goto block766941;
		}
		elemWord = (uint32_t)t->CurrentLocalSlot(5);
		disabled = false;
		if (Node* const slot5Node = WordNode(elemWord))
			slot5Node->IsDisabled(&disabled);
		if (disabled)
		{
			t->SetCurrentStackState(0xe);
			frameWaitTail();
			return;
		}
	block76682D:
		if (Node* const slot5Node = WordNode((uint32_t)t->CurrentLocalSlot(5)))
			slot5Node->TriggerGlobalScript(0x300, nullptr);
		if (!gate(16))
			return;
	block76686E:
		if (node)
		{
			node->_86B4B0(0x10);
			node->_86B4B0(0x10);
		}
		elemWord = (uint32_t)t->CurrentLocalSlot(5);
		index = ListFindIndexWord(ParamWord(node, 0x48), 65, elemWord);
		ListEraseAtWord(ParamWord(node, 0x48), 65, index);
		if (node)
			node->_86B4B0(0x11);
		ListPushWord(ParamWord(node, 0x4c), 65, elemWord);
		t->CurrentLocalSlot(4) = 1;
		t->CurrentLocalSlot(5) = 0;
		goto block766941;
	block766921:
		t->CurrentLocalSlot(5) = 0;
		goto block766941;
	block76692A:
		{
			uint32_t outWord = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_763D90(t, &outWord);
			(void)outWord;
		}
		goto block766941;
	block766941:
		if (ParamWord(node, 0x68) != 0)
			goto block766974;
		if (ParamWord(node, 0x1c) == 0)
			goto block7669EF;
		pollv = ParamWord(node, 0x24);
		SetSlotFloat(t, 11, *reinterpret_cast<const float*>(&pollv));
		goto block95D;
	block95D:
		if (SlotFloat(t, 11) > 0.0f)
		{
			SetSlotFloat(t, 11, SlotFloat(t, 11) - Scene::RealTimePassed);
			t->SetCurrentStackState(0x19);
			frameWaitTail();
			return;
		}
		goto block76635A;
	block7669EF:
		if (node)
			node->_86B4B0(0x15);
		if (ListCountWord(ParamWord(node, 0x5c), 65) <= 0)
		{
			t->SetCurrentStackState(0x17);
			frameWaitTail();
			return;
		}
		t->SetCurrentStackState(0x14);
		frameWaitTail();
		return;
	block766974:
		if (node)
			node->_86B4B0(0x11);
		if (ListCountWord(ParamWord(node, 0x4c), 65) >= (int)ParamWord(node, 0x18))
			goto blockDec1B;
		if (t->CurrentLocalSlot(4) == 0)
			goto blockDec1D;
		goto block76635A;
	blockDec1B:
		if ((int32_t)ParamWord(node, 0x6c) > 0)
		{
			if (node)
				node->_86B4B0(0x19);
			SetParamWord(node, 0x6c, ParamWord(node, 0x6c) - 1);
		}
		else
		{
			if (node)
				node->_86B4B0(0x18);
			SetParamWord(node, 0x68, 0);
		}
		t->SetCurrentStackState(0x1b);
		frameWaitTail();
		return;
	blockDec1D:
		if ((int32_t)ParamWord(node, 0x6c) > 0)
		{
			if (node)
				node->_86B4B0(0x19);
			SetParamWord(node, 0x6c, ParamWord(node, 0x6c) - 1);
		}
		else
		{
			if (node)
				node->_86B4B0(0x18);
			SetParamWord(node, 0x68, 0);
		}
		t->SetCurrentStackState(0x1d);
		frameWaitTail();
		return;
	}

	// Native 0x762070 (script-local helper called only from
	// State_763C70 with (thread, 0); the 0 argument is never read),
	// 0x762070-0x762152 ret, int3 pad to 0x762160. Callees:
	// _86B4B0 x4, TriggerGlobalScript (0x86A340), PollEntityProp
	// (0x869E80), SendScript (0x869E60), Global[65] ListType op4.
	// Purpose: sweep the current node's params+0x4C entity list
	// from the front: while the list is non-empty, trigger 0x2AB
	// (nullptr) on element 0, bail when the thread gains a saved
	// callstack, poll property 3 on it and send -10 {poll} to the
	// current node's parent ([node+0x40]), bail again, then erase
	// element 0. Markers 0x11 before the count test, per element,
	// before the erase and after it.
	static void Helper_762070(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		node->_86B4B0(0x11);
		while (ListCountWord(ParamWord(node, 0x4c), 65) > 0)
		{
			node->_86B4B0(0x11);
			const uint32_t elemWord = ListIndexWord(ParamWord(node, 0x4c), 65, 0);
			Node* const elem = (Node*)(uintptr_t)elemWord;
			if (elem && IsRegisteredNode(elem))
				elem->TriggerGlobalScript(0x2ab, nullptr);
			if (t->HasSavedCallStack())
				return;
			uint32_t poll = 0;
			PollEntityProp(elem, 3, poll);
			uint32_t buf[1] = { poll };
			SendScript(node->m_Parent, -10, buf);
			if (t->HasSavedCallStack())
				return;
			node->_86B4B0(0x11);
			ListEraseAtWord(ParamWord(node, 0x4c), 65, 0);
			node->_86B4B0(0x11);
		}
	}

	// Native 0x763440 (script-local helper called from
	// State_763C50 with (thread, 0) and from Helper_763700 with
	// (thread, 0); the thread/buf arguments are never read -- the
	// helper works on CurrentScriptNode only),
	// 0x763440-0x7636F2 ret, int3 pad to 0x763700. Callees:
	// _86B4B0 x25 only (no polls/sends).
	// Purpose: map the current node's params+0x1Cword to a
	// (params+0x18 mode, params+0x08 float, params+0x14 float)
	// triple with markers 4/0/3 (case 0 uses markers 4/0/3/9 and
	// also writes params+0x2C=25.0f): 1->(4,30,30), 2->(10,30,30),
	// 3->(4,7.5,30), 4->(15,35,25), 5->(4,20,25), 6->(6,20,25),
	// 7->(3,15,20), 8->(5,25,20), 9->(5,30,30); float constants
	// are the .rdata dwords at 0x9BDF00=25.0f, 0x9B3BA0=20.0f,
	// 0x9BEE9C=15.0f, 0x9B3980=35.0f, 0x9BF534=7.5f,
	// 0x9B744C=30.0f, 0x9BF644=45.0f. Other values return
	// unchanged. Case 0: when Cache params+0x25C node's
	// params+0x38 index is > -1, marker 4 on that node, read word2
	// of element index in its params+0x1C Global[290]
	// list(s_mission_data); word2==0 -> mode 6; else marker 4 on
	// that node again, re-read: ==1 -> mode 6, else mode 8;
	// index <= -1 -> mode 8. Then marker 4 on the current node
	// with the mode store, marker 0, params+0x08=45.0f, marker 3,
	// params+0x14=20.0f, marker 9, params+0x2C=25.0f.
	static void Helper_763440(ScriptThread*, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		auto applyCase = [&](const uint32_t mode, const float f8, const float f14) {
			node->_86B4B0(4);
			SetParamWord(node, 0x18, mode);
			node->_86B4B0(0);
			SetParamFloat(node, 0x8, f8);
			node->_86B4B0(3);
			SetParamFloat(node, 0x14, f14);
		};
		switch ((int32_t)ParamWord(node, 0x1c))
		{
		case 1: applyCase(4, 30.0f, 30.0f); return;
		case 2: applyCase(10, 30.0f, 30.0f); return;
		case 3: applyCase(4, 7.5f, 30.0f); return;
		case 4: applyCase(15, 35.0f, 25.0f); return;
		case 5: applyCase(4, 20.0f, 25.0f); return;
		case 6: applyCase(6, 20.0f, 25.0f); return;
		case 7: applyCase(3, 15.0f, 20.0f); return;
		case 8: applyCase(5, 25.0f, 20.0f); return;
		case 9: applyCase(5, 30.0f, 30.0f); return;
		case 0:
		{
			bool modeIs8 = true;
			if (Node* const cache25c = ParamNode(CacheScriptNode, 0x25c))
			{
				const int32_t index = (int32_t)ParamWord(cache25c, 0x38);
				if (index > -1)
				{
					cache25c->_86B4B0(4);
					if (MissionElemWord2(ParamWord(cache25c, 0x1c), index) == 0)
					{
						modeIs8 = false;
					}
					else
					{
						cache25c->_86B4B0(4);
						modeIs8 = MissionElemWord2(ParamWord(cache25c, 0x1c), index) != 1;
					}
				}
			}
			node->_86B4B0(4);
			SetParamWord(node, 0x18, modeIs8 ? 8 : 6);
			node->_86B4B0(0);
			SetParamFloat(node, 0x8, 45.0f);
			node->_86B4B0(3);
			SetParamFloat(node, 0x14, 20.0f);
			node->_86B4B0(9);
			SetParamFloat(node, 0x2c, 25.0f);
			return;
		}
		default:
			return;
		}
	}

	// Native 0x763700 (script-local helper called only from
	// State_763BF0 with (thread, &out)), 0x763700-0x763882 ret,
	// int3 pad to 0x763890. Callees: _86B4B0 x13, Global[65]
	// ListType op3 (clear), Helper_763440.
	// Purpose: clear the current node's params+0x4C entity list
	// (marker 0x11), map params+0x1C to a params+0x50 flag word
	// (marker 0x12 per case; case 0 also writes params+0x40=1 with
	// markers 0xE/0x7 and zeroes params+0x24 as a float):
	// 0->0x80, 1->0x200, 2->0x400, 3->0x4000, 4->0x100, 5->0x8000,
	// 6->0x2000, 7->0x20000, 8->0x40000, 9->4. Then run
	// Helper_763440 with CurrentScriptNode = the entry node, and
	// set *out = 1 when the thread has no saved callstack
	// afterwards (native leaves *out untouched otherwise; the
	// caller initialises it to 0 in the port).
	static void Helper_763700(ScriptThread* t, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		node->_86B4B0(0x11);
		ListClearWord(ParamWord(node, 0x4c), 65);
		switch ((int32_t)ParamWord(node, 0x1c))
		{
		case 0:
			node->_86B4B0(0x12);
			SetParamWord(node, 0x50, 0x80);
			node->_86B4B0(0xe);
			SetParamWord(node, 0x40, 1);
			node->_86B4B0(0x7);
			SetParamFloat(node, 0x24, 0.0f);
			break;
		case 1:
			node->_86B4B0(0x12);
			SetParamWord(node, 0x50, 0x200);
			break;
		case 2:
			node->_86B4B0(0x12);
			SetParamWord(node, 0x50, 0x400);
			break;
		case 3:
			node->_86B4B0(0x12);
			SetParamWord(node, 0x50, 0x4000);
			break;
		case 4:
			node->_86B4B0(0x12);
			SetParamWord(node, 0x50, 0x100);
			break;
		case 5:
			node->_86B4B0(0x12);
			SetParamWord(node, 0x50, 0x8000);
			break;
		case 6:
			node->_86B4B0(0x12);
			SetParamWord(node, 0x50, 0x2000);
			break;
		case 7:
			node->_86B4B0(0x12);
			SetParamWord(node, 0x50, 0x20000);
			break;
		case 8:
			node->_86B4B0(0x12);
			SetParamWord(node, 0x50, 0x40000);
			break;
		case 9:
			node->_86B4B0(0x12);
			SetParamWord(node, 0x50, 4);
			break;
		default:
			break;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_763440(t, nullptr);
		if (out && (!t || !t->HasSavedCallStack()))
			*out = 1;
	}

	// Native 0x763110 (script-local helper called from
	// Helper_764EA0 with (thread, buf); buf[2] is the key word,
	// buf[0] receives the result), 0x763110-0x7631EA ret, int3 pad
	// to 0x7631F0. Callees: _86B4B0 x4, Global[65] ListType op7
	// (index-of) x2 / op9 (push_back), Global[334] raw index read.
	// Purpose: marker 0x15; find buf[2] in params+0x5C (op7); when
	// missing, push it back (marker 0x15, op9). Then marker 0x16;
	// find buf[2] in params+0x60 (op7): missing -> buf[0] = 1;
	// found -> marker 0x17 and buf[0] = params+0x64 truth-list
	// element at that index.
	static void Helper_763110(ScriptThread* t, uint32_t* buf)
	{
		(void)t;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!buf || !node || !node->m_Parameters)
			return;
		node->_86B4B0(0x15);
		if (ListFindIndexWord(ParamWord(node, 0x5c), 65, buf[2]) < 0)
		{
			node->_86B4B0(0x15);
			ListPushWord(ParamWord(node, 0x5c), 65, buf[2]);
		}
		node->_86B4B0(0x16);
		const int index = ListFindIndexWord(ParamWord(node, 0x60), 65, buf[2]);
		if (index < 0)
		{
			buf[0] = 1;
			return;
		}
		node->_86B4B0(0x17);
		buf[0] = ListIndexWord(ParamWord(node, 0x64), 334, index);
	}

	// Native 0x7631F0 (script-local helper called from
	// Helper_764EA0 with (thread, buf); buf[1] is the reference
	// node word, buf[0] receives the best distance as float bits),
	// 0x7631F0-0x76343F ret, int3 pad to 0x763440. Callees:
	// GetWorldPos (0x88CA80) x2, _86B4B0 x2.
	// Purpose: nearest-distance scan: A = world pos of buf[1]
	// node (bail without storing when the thread already has a
	// saved callstack); marker 0x11; best = 10000.0f (0x9B4C64);
	// per params+0x4C element, squared distance to A, keep the
	// minimum, bail without storing when the thread gains a
	// saved callstack, marker 0x11 per element. Stores best
	// (float bits) in buf[0] at the end.
	static void Helper_7631F0(ScriptThread* t, uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!buf)
			return;
		Node* const refNode = WordNode(buf[1]);
		Vector4f aPos(0.0f, 0.0f, 0.0f, 0.0f);
		if (refNode)
			refNode->GetWorldPos(aPos);
		if (t && t->HasSavedCallStack())
			return;
		if (node)
			node->_86B4B0(0x11);
		float best = 10000.0f;
		int index = 0;
		while (node && index < ListCountWord(ParamWord(node, 0x4c), 65))
		{
			Node* const elem = WordNode(ListIndexWord(ParamWord(node, 0x4c), 65, index));
			Vector4f bPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (elem)
				elem->GetWorldPos(bPos);
			if (t && t->HasSavedCallStack())
				return;
			const float dx = bPos.x - aPos.x;
			const float dy = bPos.y - aPos.y;
			const float dz = bPos.z - aPos.z;
			const float dist2 = dx * dx + dy * dy + dz * dz;
			if (best > dist2)
				best = dist2;
			node->_86B4B0(0x11);
			if (++index >= ListCountWord(ParamWord(node, 0x4c), 65))
				break;
		}
		buf[0] = *reinterpret_cast<const uint32_t*>(&best);
	}

	// Native 0x761D80 (script-local helper called from
	// Helper_763FF0 with (thread, buf); buf[0] is the target node
	// word), 0x761D80-0x76206F ret, int3 pad to 0x762070.
	// Callees: _86B4B0 x5, PollEntityProp (0x869E80) property 3 x11
	// / property 1 x9, Global[65] ListType op4/op9,
	// Node::GetUserType (0x48F390) / SetUserType (0x48F3A0) x9.
	// Purpose: scan params+0x4C (marker 0x11 per element and per
	// advance) for an element whose property-3 poll equals the
	// target's, erasing it on a match (marker 0x11); then
	// marker 0x11 and push the target into params+0x4C (op9);
	// finally clear one user-type bit on the target selected by
	// repeated property-1 polls: 0->~0x80, 1->~0x100, 2->~0x200,
	// 3->~0x400, 4->~0x8000, 5->~0x2000, 6->~0x20000, 7->~0x40000,
	// 8->~0x4 (other values: no change).
	static void Helper_761D80(ScriptThread* t, uint32_t* buf)
	{
		(void)t;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!buf || !node || !node->m_Parameters)
			return;
		Node* const target = WordNode(buf[0]);
		node->_86B4B0(0x11);
		int index = 0;
		while (index < ListCountWord(ParamWord(node, 0x4c), 65))
		{
			node->_86B4B0(0x11);
			Node* const elem = WordNode(ListIndexWord(ParamWord(node, 0x4c), 65, index));
			uint32_t a = 0, b = 0;
			PollEntityProp(elem, 3, a);
			PollEntityProp(target, 3, b);
			if (a == b)
			{
				node->_86B4B0(0x11);
				ListEraseAtWord(ParamWord(node, 0x4c), 65, index);
				break;
			}
			node->_86B4B0(0x11);
			if (++index >= ListCountWord(ParamWord(node, 0x4c), 65))
				break;
		}
		node->_86B4B0(0x11);
		ListPushWord(ParamWord(node, 0x4c), 65, buf[0]);
		uint32_t mask = 0;
		bool haveMask = true;
		auto poll1 = [&]() {
			uint32_t v = 0;
			PollEntityProp(target, 1, v);
			return v;
		};
		if (poll1() == 0)
			mask = 0xfffff7fu;
		else if (poll1() == 1)
			mask = 0xfffffeffu;
		else if (poll1() == 2)
			mask = 0xfffffdffu;
		else if (poll1() == 3)
			mask = 0xfffffbffu;
		else if (poll1() == 4)
			mask = 0xffff7fffu;
		else if (poll1() == 5)
			mask = 0xffffdfffu;
		else if (poll1() == 6)
			mask = 0xfffdffffu;
		else if (poll1() == 7)
			mask = 0xfffbffffu;
		else if (poll1() == 8)
			mask = 0xfffffffbu;
		else
			haveMask = false;
		if (haveMask && target)
			target->SetUserType((int)((uint32_t)target->GetUserType() & mask));
	}

	// Native 0x763890 (script-local helper called from
	// State_763C90, Helper_763D90, Helper_763FF0 and Helper_765FA0
	// with (thread, buf); buf[1] is the target node word, buf[0]
	// receives 1 on the trigger path or 0 otherwise),
	// 0x763890-0x763BE8 ret, int3 pad to 0x763BF0. Callees:
	// PollEntityProp (0x869E80) x16, GetScriptEntityPropertyValue
	// (0x86A6A0) x2 (properties 0x6BB, 0x372), _86B4B0 x3
	// (marker 0x30 on the Common params+0x84 node),
	// TriggerGlobalScript (0x86A340), SendScript (0x869E60).
	// Purpose: gate flag for the target node: starts true; cleared
	// by (a) target poll-1 == 2 and poll-3 == Cache params+0x258
	// node's params+0x24 word; (b) Cache258 params+0x24 word
	// nonzero and target poll-3 == that node's params+0x20 word
	// (word-as-node chained reads); (c) poll-1 == 8, poll-3 != 0,
	// and poll-3 on the poll-3 result == Cache258 params+0x24;
	// (d) poll-1 == 5, poll-0x6BB on the poll-7-on-poll-3 node ==
	// Common params+0x84 word, and target poll-3 found in the
	// Common84 node's params+0xD8 list (marker 0x30 scans).
	// Cache params+0x25C params+0x38 == 3 with poll-1 == 0 and
	// poll-1 on the poll-0x372-on-poll-3 node == 4 finishes with
	// buf[0] = result (0). Otherwise, when the flag is still set:
	// TriggerGlobalScript(0x2AB, nullptr) on the target, bail
	// (no store) on a gained saved callstack, send -10 {poll-3}
	// to the entry CurrentScriptNode's parent, bail (no store)
	// again, buf[0] = 1. The entry CurrentScriptNode is saved
	// because native stack slots are reused for poll results.
	static void Helper_763890(ScriptThread* t, uint32_t* buf)
	{
		Node* const savedCurrent = ScriptThread::CurrentScriptNode;
		if (!buf)
			return;
		Node* const target = WordNode(buf[1]);
		uint32_t result = 0;
		int flag = 1;
		auto cache258Param = [&](const int off) {
			return ParamWord(ParamNode(CacheScriptNode, 0x258), off);
		};
		uint32_t v = 0;
		PollEntityProp(target, 3, v);
		if (v == 0)
			goto finish;
		flag = 1;
		PollEntityProp(target, 1, v);
		if (v == 2)
		{
			PollEntityProp(target, 3, v);
			if (v == cache258Param(0x24))
				flag = 0;
		}
		if (cache258Param(0x24) != 0)
		{
			PollEntityProp(target, 3, v);
			if (v == ParamWord(WordNode(cache258Param(0x24)), 0x20))
				flag = 0;
			PollEntityProp(target, 1, v);
			if (v == 8)
			{
				PollEntityProp(target, 3, v);
				if (v != 0)
				{
					uint32_t v3d = 0;
					PollEntityProp(target, 3, v3d);
					uint32_t v3e = 0;
					PollEntityProp(WordNode(v3d), 3, v3e);
					if (v3e == cache258Param(0x24))
						flag = 0;
				}
			}
		}
		PollEntityProp(target, 1, v);
		if (v == 5)
		{
			uint32_t v3f = 0;
			PollEntityProp(target, 3, v3f);
			uint32_t v7 = 0;
			PollEntityProp(WordNode(v3f), 7, v7);
			uint32_t v6bb = 0;
			PollScriptProp(WordNode(v7), 0x6bb, v6bb);
			if (v6bb == ParamWord(CommonScriptNode, 0x84))
			{
				Node* const common84 = ParamNode(CommonScriptNode, 0x84);
				if (common84)
					common84->_86B4B0(0x30);
				const uint32_t listWord = ParamWord(common84, 0xd8);
				if (ListCountWord(listWord, 65) > 0)
				{
					for (int i = 0;;)
					{
						if (common84)
							common84->_86B4B0(0x30);
						uint32_t pv = 0;
						PollEntityProp(target, 3, pv);
						if (ListIndexWord(listWord, 65, i) == pv)
						{
							flag = 0;
							break;
						}
						++i;
						if (common84)
							common84->_86B4B0(0x30);
						if (i > ListCountWord(listWord, 65) - 1)
							break;
					}
				}
			}
		}
		if (ParamWord(ParamNode(CacheScriptNode, 0x25c), 0x38) == 3)
		{
			PollEntityProp(target, 1, v);
			if (v == 0)
			{
				uint32_t v3g = 0;
				PollEntityProp(target, 3, v3g);
				uint32_t v372 = 0;
				PollScriptProp(WordNode(v3g), 0x372, v372);
				uint32_t v1e = 0;
				PollEntityProp(WordNode(v372), 1, v1e);
				if (v1e == 4)
					goto finish;
			}
		}
		if (flag == 0)
			goto finish;
		if (target)
			target->TriggerGlobalScript(0x2ab, nullptr);
		if (t && t->HasSavedCallStack())
			return;
		PollEntityProp(target, 3, v);
		{
			uint32_t sbuf[1] = { v };
			SendScript(savedCurrent ? savedCurrent->m_Parent : nullptr, -10, sbuf);
		}
		if (t && t->HasSavedCallStack())
			return;
		result = 1;
	finish:
		buf[0] = result;
	}

	// Native 0x763D90 (script-local helper called from
	// Proc_7660E0 with (thread, &out); buf[0] receives the result),
	// 0x763D90-0x763FED ret, int3 pad to 0x763FF0. Callees:
	// _86B4B0 x5 (markers 0x10/0x11/4), PollEntityProp (0x869E80)
	// properties 5/12, GetScriptEntityPropertyValue (0x86A6A0)
	// 0x27F/0x282, CallPropertySetter (0x86A6C0), Global[403]
	// list(list(s_genericres)) / Global[336] list(s_genericres)
	// raw index reads, Global[65] op7, Helper_763890, send
	// (0x869E60).
	// Purpose: outer index = poll-0x27F on params+0x48 element 0;
	// inner list = parent params+0x14 Global[403] element[outer];
	// scan its Global[336] elements (marker 4 on the parent per
	// pass): element poll-5 == 0 and poll-12 == 1 -> send -10
	// {element,...,1} to the parent, finish with the current
	// result (0) unless the thread gained a saved callstack
	// (then no store); poll-5 == 0 and poll-0x282 != 0 -> setter
	// 0x282 {0} on the element, result 1, finish; poll-5 != 0 ->
	// marker 0x11, when poll-5 is absent from params+0x4C run
	// Helper_763890 on the poll-5 node (result 1 finishes).
	// Finishing stores the result in buf[0].
	static void Helper_763D90(ScriptThread* t, uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!buf || !node || !node->m_Parameters)
			return;
		uint32_t result = 0;
		node->_86B4B0(0x10);
		uint32_t outerWord = 0;
		PollScriptProp(WordNode(ListIndexWord(ParamWord(node, 0x48), 65, 0)), 0x27f, outerWord);
		const int outer = (int)outerWord;
		Node* const parent = node->m_Parent;
		const uint32_t list14 = ParamWord(parent, 0x14);
		if (parent)
			parent->_86B4B0(4);
		if (ListCountWord(ListIndexWord(list14, 403, outer), 336) - 1 < 0)
		{
			buf[0] = result;
			return;
		}
		for (int i = 0;;)
		{
			if (parent)
				parent->_86B4B0(4);
			const uint32_t inner = ListIndexWord(list14, 403, outer);
			uint32_t elemWords[8] = {};
			ListIndexWords(inner, 336, i, elemWords);
			Node* const elem = WordNode(elemWords[0]);
			if (elem)
			{
				uint32_t v5 = 0;
				PollEntityProp(elem, 5, v5);
				if (v5 == 0)
				{
					uint32_t v12 = 0;
					PollEntityProp(elem, 12, v12);
					if (v12 == 1)
					{
						uint32_t sbuf[7] = {};
						sbuf[0] = elemWords[0];
						sbuf[6] = 1;
						SendScript(parent, -10, sbuf);
						if (t && t->HasSavedCallStack())
							return;
						buf[0] = result;
						return;
					}
					uint32_t v282 = 0;
					PollScriptProp(elem, 0x282, v282);
					if (v282 != 0)
					{
						const uint32_t zero = 0;
						elem->CallPropertySetter(0x282, &zero);
						result = 1;
						buf[0] = result;
						return;
					}
				}
				else
				{
					node->_86B4B0(0x11);
					uint32_t v5b = 0;
					PollEntityProp(elem, 5, v5b);
					if (ListFindIndexWord(ParamWord(node, 0x4c), 65, v5b) < 0)
					{
						uint32_t v5c = 0;
						PollEntityProp(elem, 5, v5c);
						uint32_t hbuf[2] = { 0, v5c };
						ScriptThread::CurrentScriptNode = node;
						Helper_763890(t, hbuf);
						if (hbuf[0] != 0)
						{
							result = 1;
							buf[0] = result;
							return;
						}
					}
				}
			}
			++i;
			if (parent)
				parent->_86B4B0(4);
			if (i > ListCountWord(ListIndexWord(list14, 403, outer), 336) - 1)
				break;
		}
		buf[0] = result;
	}

	// Native 0x7607F0 (script-local helper called from
	// Helper_764EA0 with (thread, buf); buf[1]/buf[2] are node
	// words, buf[0] receives the result), 0x7607F0-0x76084C ret,
	// int3 pad to 0x760850. Callees: TriggerGlobalScript
	// (0x86A340) x2.
	// Purpose: probe buf[1] with TriggerGlobalScript(0x335, &out);
	// out != 0 -> buf[0] = 1. Else probe buf[2] with
	// TriggerGlobalScript(0x168, &out); buf[0] = (out != 0).
	static void Helper_7607F0(ScriptThread* t, uint32_t* buf)
	{
		(void)t;
		if (!buf)
			return;
		uint32_t out1 = 0;
		if (Node* const a = WordNode(buf[1]))
			a->TriggerGlobalScript(0x335, &out1);
		if (out1 != 0)
		{
			buf[0] = 1;
			return;
		}
		uint32_t out2 = 0;
		if (Node* const b = WordNode(buf[2]))
			b->TriggerGlobalScript(0x168, &out2);
		buf[0] = out2 != 0 ? 1 : 0;
	}

	// Native 0x760850 (script-local helper called from
	// Helper_760940 with (thread, buf); buf[1] is the node word,
	// buf[0] receives the result), 0x760850-0x760937 ret, int3 pad
	// to 0x760940. Callees: PollEntityProp (0x869E80) properties
	// 0x17/5, GetScriptEntityPropertyValue (0x86A6A0) property
	// 0xC7C.
	// Purpose: buf[0] = 1 iff all gates pass, else 0: node set;
	// params+0x64 node's params+0x08 word == Common params+0x84
	// word; params+0x6C node's params+0x20 word nonzero; and
	// params+0x64 node's params+0x10 float <= poll-0xC7C(on
	// poll-5(on poll-0x17(node))) float * poll-0x17 float.
	static void Helper_760850(ScriptThread* t, uint32_t* buf)
	{
		(void)t;
		if (!buf)
			return;
		Node* const node = WordNode(buf[1]);
		if (!node)
		{
			buf[0] = 0;
			return;
		}
		Node* const node64 = ParamNode(node, 0x64);
		if (ParamWord(node64, 0x8) != ParamWord(CommonScriptNode, 0x84))
		{
			buf[0] = 0;
			return;
		}
		Node* const node6c = ParamNode(node, 0x6c);
		if (ParamWord(node6c, 0x20) == 0)
		{
			buf[0] = 0;
			return;
		}
		Node* const w20Node = ParamNode(node6c, 0x20);
		(void)RawNodeWord(w20Node, 0x88);
		uint32_t pv23 = 0;
		PollEntityProp(node, 0x17, pv23);
		uint32_t pv5 = 0;
		PollEntityProp(WordNode(pv23), 5, pv5);
		uint32_t vc7c = 0;
		PollScriptProp(WordNode(pv5), 0xc7c, vc7c);
		const float f23 = *reinterpret_cast<const float*>(&pv23);
		const float fc7c = *reinterpret_cast<const float*>(&vc7c);
		const uint32_t threshWord = ParamWord(node64, 0x10);
		const float thresh = *reinterpret_cast<const float*>(&threshWord);
		buf[0] = thresh > fc7c * f23 ? 0 : 1;
	}

	// Native 0x764EA0 (script-local helper called from
	// Helper_765940/7659F0 with (thread, buf); buf[1] is the node
	// word, buf[0] receives the result), 0x764EA0-0x76591D ret
	// (multiple exits), int3 pad to 0x765920. Callees:
	// Helper_763110 x2, Helper_7631F0, Helper_7607F0,
	// PollEntityProp (0x869E80) x7, AddScriptProperty (0x869EA0)
	// x3, GetScriptEntityPropertyValue (0x86A6A0) x8,
	// HasPropertyId (0x86A130), TriggerScript (0x86A2B0),
	// TriggerGlobalScript (0x86A340) x2, _86B4B0 x2 (markers
	// 0x10), GetWorldPos (0x88CA80) x4, ConvertFromWorldSpace
	// (0x88C960 wrapper) x1, GetLod (0x501080), GetLodDistance
	// (0x493F70) x2, Global[65] ListType op7/op4.
	// Purpose: mode extraction from buf[1] by poll-1 (0: node
	// +0x50 bits / params+0x14 chain; 3: node+0x10C bits /
	// params+0x18 chain; 2: params+0x60/0x50/0x2C/0x24 words /
	// params+0x20 chain; else polls 0x280/3/0x281/0x1F0/0x282),
	// bail buf[0]=0 on the flag bit or mode 2/3 chain gates.
	// Then the params+0x28/0x68 gate block: params+0x58==0 ->
	// distance(target, Cache260) vs params+0x2C (40.0 when mode2
	// ==2), ConvertFromWorldSpace(chain, diff).z > 0 gate,
	// Helper_763110 bail; else Lod/LodDistance vs params+0x2C
	// (x0.25 when lod >= 7) with Helper_763110/Helper_7631F0.
	// Then params+0x3C + mode 0/1 block: Helper_7607F0, poll-1/
	// poll-0x28E==8 flag, HasPropertyId(Cache params+0x194 name),
	// poll-0x10/AddScriptProperty(0x10) bookkeeping, Trigger-
	// GlobalScript(0xD7, {diff288-287,0,0,0,0,0,0,0,1}), saved
	// bail, markers 0x10, op7/op4 on params+0x48; params+0x34 ->
	// TriggerScript(0x32,0x32,{target pos,0.3f,10,3}) on the
	// current node, buf[0]=0 unless saved. Helper_7607F0 success
	// sets property 0x10 = -100. Falls through to buf[0] = 1.
	static void Helper_764EA0(ScriptThread* t, uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!buf || !node || !node->m_Parameters)
			return;
		Node* const target = WordNode(buf[1]);
		uint32_t mode5c = 0;
		uint32_t mode50 = 0;
		uint32_t mode2 = 0;
		uint32_t flagBit = 0;
		uint32_t chain48 = 0;
		uint32_t chainBits = 0;
		uint32_t v = 0;
		PollEntityProp(target, 1, v);
		if (v == 0)
		{
			mode5c = (RawNodeWord(target, 0x50) >> 4) & 3;
			chainBits = ParamWord(target, 0x14);
			mode2 = (RawNodeWord(target, 0x50) >> 6) & 3;
			mode50 = RawNodeWord(target, 0x58) & 7;
			flagBit = (RawNodeWord(target, 0x50) >> 8) & 1;
			if (chainBits != 0)
				chain48 = ParamWord(WordNode(chainBits), 0x20);
		}
		else
		{
			PollEntityProp(target, 1, v);
			if (v == 3)
			{
				mode5c = (RawNodeWord(target, 0x10c) >> 4) & 3;
				chainBits = ParamWord(target, 0x18);
				mode2 = (RawNodeWord(target, 0x10c) >> 7) & 3;
				mode50 = RawNodeWord(target, 0x114) & 7;
				flagBit = (RawNodeWord(target, 0x10c) >> 6) & 1;
				if (chainBits != 0)
					chain48 = ParamWord(WordNode(chainBits), 0x24);
			}
			else
			{
				PollEntityProp(target, 1, v);
				if (v == 2)
				{
					mode5c = ParamWord(target, 0x60);
					chainBits = ParamWord(target, 0x20);
					mode2 = ParamWord(target, 0x50);
					mode50 = ParamWord(target, 0x2c);
					flagBit = ParamWord(target, 0x24);
					if (chainBits != 0)
						chain48 = ParamWord(WordNode(chainBits), 0x1c);
				}
				else
				{
					PollScriptProp(target, 0x280, mode5c);
					PollEntityProp(target, 3, chainBits);
					PollScriptProp(target, 0x281, mode2);
					PollScriptProp(target, 0x1f0, mode50);
					PollScriptProp(target, 0x282, flagBit);
					if (chainBits != 0)
					{
						PollEntityProp(target, 3, v);
						PollScriptProp(target, 0x282, chain48);
					}
				}
			}
		}
		if (flagBit != 0)
		{
			buf[0] = 0;
			return;
		}
		if (mode5c == 2)
		{
			Node* const common84 = ParamNode(CommonScriptNode, 0x84);
			const uint32_t cmpWord = ParamWord(ParamNode(common84, 0x64), 0x8);
			if (chainBits == 0 || chain48 != 0 || chainBits == cmpWord)
			{
				buf[0] = 0;
				return;
			}
		}
		else if (mode5c == 3 && (chainBits == 0 || chain48 != 0))
		{
			buf[0] = 0;
			return;
		}
		if (((ParamWord(node, 0x28) != 0 && mode2 == 0) || mode2 == 2) &&
		    (mode50 != 3 && ParamWord(node, 0x68) == 0))
		{
			Node* const cache260 = ParamNode(CacheScriptNode, 0x260);
			if (ParamWord(node, 0x58) == 0)
			{
				Vector4f posT(0.0f, 0.0f, 0.0f, 0.0f);
				if (target)
					target->GetWorldPos(posT);
				Vector4f posC(0.0f, 0.0f, 0.0f, 0.0f);
				if (cache260)
					cache260->GetWorldPos(posC);
				const float dx = posT.x - posC.x;
				const float dy = posT.y - posC.y;
				const float dz = posT.z - posC.z;
				const float dist = sqrtf(dx * dx + dy * dy + dz * dz);
				if (t && t->HasSavedCallStack())
					return;
				Vector4f posT2(0.0f, 0.0f, 0.0f, 0.0f);
				if (target)
					target->GetWorldPos(posT2);
				Vector4f convOut(0.0f, 0.0f, 0.0f, 0.0f);
				const Vector4f diffVec(dx, dy, dz, 0.0f);
				if (Node* const chainNode = WordNode(chainBits))
					chainNode->ConvertFromWorldSpace(convOut, diffVec);
				if (t && t->HasSavedCallStack())
					return;
				const uint32_t threshWord = ParamWord(node, 0x2c);
				float thresh = *reinterpret_cast<const float*>(&threshWord);
				if (mode2 == 2)
					thresh = 40.0f;
				if (convOut.z > 0.0f && dist < thresh)
				{
					uint32_t hbuf[3] = { 0, (uint32_t)(uintptr_t)cache260, buf[1] };
					ScriptThread::CurrentScriptNode = node;
					Helper_763110(t, hbuf);
					if (hbuf[0] != 0)
					{
						buf[0] = 0;
						return;
					}
				}
			}
			else
			{
				const uint32_t threshWord2 = ParamWord(node, 0x2c);
				float thresh = *reinterpret_cast<const float*>(&threshWord2);
				float limit34 = 0.0f;
				if (mode2 == 2)
				{
					thresh = 30.0f;
					limit34 = 50.0f;
					if (mode50 > 1)
						limit34 = 2.0f;
					if (mode5c == 1)
					{
						uint32_t hbuf[2] = { 0, buf[1] };
						ScriptThread::CurrentScriptNode = node;
						Helper_7631F0(t, hbuf);
						const float bestF = *reinterpret_cast<const float*>(&hbuf[0]);
						if (bestF < limit34)
						{
							buf[0] = 0;
							return;
						}
					}
				}
				const char lod = target ? target->GetLod() : 0;
				const float lodDist = target ? target->GetLodDistance() : 0.0f;
				const float cmpDist = lod < 7 ? thresh : thresh * 0.25f;
				if (lodDist < cmpDist)
				{
					uint32_t hbuf[3] = { 0, (uint32_t)(uintptr_t)cache260, buf[1] };
					ScriptThread::CurrentScriptNode = node;
					Helper_763110(t, hbuf);
					if (hbuf[0] != 0)
					{
						buf[0] = 0;
						return;
					}
				}
			}
		}
		if (ParamWord(node, 0x3c) != 0 && (mode5c == 1 || mode5c == 0))
		{
			Node* const parent = node->m_Parent;
			uint32_t hbuf[3] = { 0, buf[1], ParamWord(parent, 0x10) };
			ScriptThread::CurrentScriptNode = node;
			Helper_7607F0(t, hbuf);
			if (hbuf[0] == 0)
			{
				bool flag = false;
				PollEntityProp(target, 1, v);
				if (v == 0)
				{
					PollScriptProp(target, 0x28e, v);
					if (v == 8)
						flag = true;
				}
				bool hasProp = false;
				if (target)
				{
					int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0x194) };
					target->HasPropertyId(ga);
					hasProp = ga[0] != 0;
				}
				if (!flag && hasProp)
				{
					PollEntityProp(target, 0x10, v);
					if ((int32_t)v < 0)
					{
						uint32_t val = ParamWord(ParamNode(CacheScriptNode, 0x274), 0x4);
						if (target)
							target->AddScriptProperty(0x10, &val);
					}
					else
					{
						Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
						if ((int32_t)(v + 1000) < (int32_t)ParamWord(cache274, 0x4))
						{
							uint32_t minus100 = 0xffffff9cu;
							if (target)
								target->AddScriptProperty(0x10, &minus100);
							uint32_t v288 = 0, v287 = 0;
							PollScriptProp(target, 0x288, v288);
							PollScriptProp(target, 0x287, v287);
							const float f288 = *reinterpret_cast<const float*>(&v288);
							const float f287 = *reinterpret_cast<const float*>(&v287);
							const float diff = f288 - f287;
							uint32_t tbuf[9] = {};
							tbuf[0] = *reinterpret_cast<const uint32_t*>(&diff);
							tbuf[8] = 1;
							if (target)
								target->TriggerGlobalScript(0xd7, tbuf);
							if (t && t->HasSavedCallStack())
								return;
							if (node)
								node->_86B4B0(0x10);
							const int idx = ListFindIndexWord(ParamWord(node, 0x48), 65, buf[1]);
							if (idx >= 0)
							{
								if (node)
									node->_86B4B0(0x10);
								ListEraseAtWord(ParamWord(node, 0x48), 65, idx);
							}
						}
					}
				}
				if (ParamWord(node, 0x34) != 0)
				{
					Vector4f posT(0.0f, 0.0f, 0.0f, 0.0f);
					if (target)
						target->GetWorldPos(posT);
					uint32_t tbuf[6] = {};
					tbuf[0] = *reinterpret_cast<const uint32_t*>(&posT.x);
					tbuf[1] = *reinterpret_cast<const uint32_t*>(&posT.y);
					tbuf[2] = *reinterpret_cast<const uint32_t*>(&posT.z);
					const float f03 = 0.3f;
					tbuf[3] = *reinterpret_cast<const uint32_t*>(&f03);
					tbuf[4] = 10;
					tbuf[5] = 3;
					if (node)
						node->TriggerScript(0x32, 0x32, (const uint8_t*)tbuf);
					if (t && t->HasSavedCallStack())
						return;
					buf[0] = 0;
					return;
				}
				buf[0] = 0;
				return;
			}
			uint32_t minus100 = 0xffffff9cu;
			if (target)
				target->AddScriptProperty(0x10, &minus100);
		}
		buf[0] = 1;
	}

	// Native 0x765940 (script-local helper called from
	// Helper_765AA0 phase 1/2 with (thread, buf); buf[1] is the
	// node word, buf[0] receives the result),
	// 0x765940-0x7659EE ret, int3 pad to 0x7659F0. Callees:
	// PollEntityProp (0x869E80) property 1 x2,
	// GetScriptEntityPropertyValue (0x86A6A0) property 0x280,
	// Helper_764EA0.
	// Purpose: mode = poll-1 on buf[1] node == 0 ? bits4-5 of
	// node+0x50 : (poll-1 == 3 ? bits4-5 of node+0x10C : poll-0x280);
	// mode 1 or 0 -> buf[0] = 0; else run Helper_764EA0 with
	// CurrentScriptNode restored to the entry node and buf[0] =
	// its result.
	static void Helper_765940(ScriptThread* t, uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const savedCurrent = ScriptThread::CurrentScriptNode;
		Node* const target = WordNode(buf[1]);
		uint32_t mode = 0;
		uint32_t v = 0;
		PollEntityProp(target, 1, v);
		if (v == 0)
		{
			mode = (RawNodeWord(target, 0x50) >> 4) & 3;
		}
		else
		{
			PollEntityProp(target, 1, v);
			if (v == 3)
				mode = (RawNodeWord(target, 0x10c) >> 4) & 3;
			else
				PollScriptProp(target, 0x280, mode);
		}
		if (mode == 1 || mode == 0)
		{
			buf[0] = 0;
			return;
		}
		ScriptThread::CurrentScriptNode = savedCurrent;
		uint32_t hbuf[2] = { 0, buf[1] };
		Helper_764EA0(t, hbuf);
		buf[0] = hbuf[0];
	}

	// Native 0x7659F0 (script-local helper called from
	// Helper_765D20 phase 1/2 with (thread, buf); buf[1] is the
	// node word, buf[0] receives the result),
	// 0x7659F0-0x765A9F ret, int3 pad to 0x765AA0. Callees: PollEntityProp
	// (0x869E80) property 1 x2, GetScriptEntityPropertyValue
	// (0x86A6A0) property 0x280, Helper_764EA0.
	// Purpose: twin of Helper_765940 with the opposite gate:
	// mode 3 or 2 -> buf[0] = 0; else run Helper_764EA0 with
	// CurrentScriptNode restored to the entry node and buf[0] =
	// its result.
	static void Helper_7659F0(ScriptThread* t, uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const savedCurrent = ScriptThread::CurrentScriptNode;
		Node* const target = WordNode(buf[1]);
		uint32_t mode = 0;
		uint32_t v = 0;
		PollEntityProp(target, 1, v);
		if (v == 0)
		{
			mode = (RawNodeWord(target, 0x50) >> 4) & 3;
		}
		else
		{
			PollEntityProp(target, 1, v);
			if (v == 3)
				mode = (RawNodeWord(target, 0x10c) >> 4) & 3;
			else
				PollScriptProp(target, 0x280, mode);
		}
		if (mode == 3 || mode == 2)
		{
			buf[0] = 0;
			return;
		}
		ScriptThread::CurrentScriptNode = savedCurrent;
		uint32_t hbuf[2] = { 0, buf[1] };
		Helper_764EA0(t, hbuf);
		buf[0] = hbuf[0];
	}

	// Native 0x760940 (script-local helper (thread, buf);
	// buf[1]/buf[2] are node words A/B, buf[0] receives 1 or 0),
	// 0x760940-0x7618B5 ret (multiple exits), int3 pad to
	// 0x7618C0. Callees: PollEntityProp (0x869E80) x10,
	// GetScriptEntityPropertyValue (0x86A6A0) x8, GetWorldPos
	// (0x88CA80) x12, ConvertFromWorldSpace (0x88C960 wrapper) x4,
	// GetLodDistance (0x493F70) x4, GetLod (0x501080) x8,
	// Helper_760850 x2.
	// Purpose: mode-pair distance comparison between A and B.
	// Modes come from poll-1 (0 -> node+0x58 &7, 3 -> node+0x114
	// &7, else poll-0x1F0). Early outs: poll-1(A)==0 with
	// poll-0x28E(A)==4 -> 1; poll-1(B)==0 with poll-0x28E(A)==4
	// -> 0; modeA<2<modeB -> 0, modeB<2<=modeA -> 1. Far flags are
	// |pos-Cache260pos|>35 per endpoint (world-pos branch when
	// params+0x58==0 or params+0x68!=0, else GetLodDistance>35);
	// both near and unequal modes decide by mode order. When
	// params+0x1C==0, Helper_760850 on poll-3(A)/poll-3(B) gates
	// (exactly one zero decides). Final distances d1(A), d2(B):
	// world-pos branch uses |pos-Cache260pos| plus params+0x2C
	// when ConvertFromWorldSpace(Cache260, pos).z < 0; lod branch
	// compares GetLod pairs, poll-0x280 pairs (2,1)->1/(1,2)->0
	// under params+0x28, then GetLodDistance adjusted by the
	// Convert |y|*0.5+|x| < 15 term (lod<7, params+0x40) or by
	// params+0x2C (x0.3 when poll-1==7). d2 <= d1+0.2 -> 0 else 1.
	// Saved-callstack bails return without storing.
	static void Helper_760940(ScriptThread* t, uint32_t* buf)
	{
		Node* const savedCurrent = ScriptThread::CurrentScriptNode;
		if (!buf)
			return;
		Node* const nodeA = WordNode(buf[1]);
		Node* const nodeB = WordNode(buf[2]);
		auto modeOf = [&](Node* n) -> int {
			uint32_t v = 0;
			PollEntityProp(n, 1, v);
			if (v == 0)
				return (int)(RawNodeWord(n, 0x58) & 7);
			PollEntityProp(n, 1, v);
			if (v == 3)
				return (int)(RawNodeWord(n, 0x114) & 7);
			PollScriptProp(n, 0x1f0, v);
			return (int)v;
		};
		const int modeA = modeOf(nodeA);
		const int modeB = modeOf(nodeB);
		uint32_t v = 0;
		PollEntityProp(nodeA, 1, v);
		if (v == 0)
		{
			PollScriptProp(nodeA, 0x28e, v);
			if (v == 4)
			{
				buf[0] = 1;
				return;
			}
		}
		PollEntityProp(nodeB, 1, v);
		if (v == 0)
		{
			PollScriptProp(nodeA, 0x28e, v);
			if (v == 4)
			{
				buf[0] = 0;
				return;
			}
		}
		if (modeA < 2)
		{
			if (modeB > 1)
			{
				buf[0] = 0;
				return;
			}
		}
		else if (modeB < 2)
		{
			buf[0] = 1;
			return;
		}
		Node* const cache260 = ParamNode(CacheScriptNode, 0x260);
		auto worldPos = [&](Node* n) {
			Vector4f p(0.0f, 0.0f, 0.0f, 0.0f);
			if (n)
				n->GetWorldPos(p);
			return p;
		};
		auto distToCache = [&](Node* n) {
			const Vector4f a = worldPos(n);
			const Vector4f c = worldPos(cache260);
			const float dx = a.x - c.x, dy = a.y - c.y, dz = a.z - c.z;
			return sqrtf(dx * dx + dy * dy + dz * dz);
		};
		auto saved = [&]() { return t && t->HasSavedCallStack(); };
		bool far1 = false, far2 = false;
		float d1 = 0.0f, d2 = 0.0f;
		if (ParamWord(savedCurrent, 0x58) == 0 || ParamWord(savedCurrent, 0x68) != 0)
		{
			far1 = distToCache(nodeA) > 35.0f;
			if (saved())
				return;
			far2 = distToCache(nodeB) > 35.0f;
			if (saved())
				return;
		}
		else
		{
			far1 = (nodeA ? nodeA->GetLodDistance() : 0.0f) > 35.0f;
			far2 = (nodeB ? nodeB->GetLodDistance() : 0.0f) > 35.0f;
		}
		if (!far1 && !far2)
		{
			if (modeB < modeA)
			{
				buf[0] = 1;
				return;
			}
			if (modeA < modeB)
			{
				buf[0] = 0;
				return;
			}
		}
		if (ParamWord(savedCurrent, 0x1c) == 0)
		{
			uint32_t pA = 0, pB = 0;
			PollEntityProp(nodeA, 3, pA);
			uint32_t hbuf[2] = { 0, pA };
			ScriptThread::CurrentScriptNode = savedCurrent;
			Helper_760850(t, hbuf);
			const uint32_t r1 = hbuf[0];
			if (saved())
				return;
			PollEntityProp(nodeB, 3, pB);
			hbuf[0] = 0;
			hbuf[1] = pB;
			ScriptThread::CurrentScriptNode = savedCurrent;
			Helper_760850(t, hbuf);
			const uint32_t r2 = hbuf[0];
			if (saved())
				return;
			if (r1 == 0)
			{
				if (r2 != 0)
				{
					buf[0] = 0;
					return;
				}
			}
			else if (r2 == 0)
			{
				buf[0] = 1;
				return;
			}
		}
		if (ParamWord(savedCurrent, 0x58) == 0 || ParamWord(savedCurrent, 0x68) != 0)
		{
			d1 = distToCache(nodeA);
			if (saved())
				return;
			{
				const Vector4f inV = worldPos(nodeA);
				Vector4f outV(0.0f, 0.0f, 0.0f, 0.0f);
				if (cache260)
					cache260->ConvertFromWorldSpace(outV, inV);
				if (outV.z < 0.0f)
				{
					const uint32_t w = ParamWord(savedCurrent, 0x2c);
					d1 += *reinterpret_cast<const float*>(&w);
				}
			}
			d2 = distToCache(nodeB);
			if (saved())
				return;
			{
				const Vector4f inV = worldPos(nodeB);
				Vector4f outV(0.0f, 0.0f, 0.0f, 0.0f);
				if (cache260)
					cache260->ConvertFromWorldSpace(outV, inV);
				if (outV.z < 0.0f)
				{
					const uint32_t w = ParamWord(savedCurrent, 0x2c);
					d2 += *reinterpret_cast<const float*>(&w);
				}
			}
		}
		else
		{
			const char lodA1 = nodeA ? nodeA->GetLod() : 0;
			const char lodB1 = nodeB ? nodeB->GetLod() : 0;
			if (lodA1 < lodB1)
			{
				buf[0] = 1;
				return;
			}
			const char lodA2 = nodeA ? nodeA->GetLod() : 0;
			const char lodB2 = nodeB ? nodeB->GetLod() : 0;
			if (lodB2 < lodA2)
			{
				buf[0] = 0;
				return;
			}
			if (ParamWord(savedCurrent, 0x28) != 0)
			{
				const char lodA3 = nodeA ? nodeA->GetLod() : 0;
				const char lodB3 = nodeB ? nodeB->GetLod() : 0;
				if (lodA3 < 7 && lodB3 < 7)
				{
					uint32_t x = 0, y = 0;
					PollScriptProp(nodeA, 0x280, x);
					PollScriptProp(nodeB, 0x280, y);
					if (x == 2 && y == 1)
					{
						buf[0] = 1;
						return;
					}
					PollScriptProp(nodeA, 0x280, x);
					PollScriptProp(nodeB, 0x280, y);
					if (x == 1 && y == 2)
					{
						buf[0] = 0;
						return;
					}
				}
			}
			d1 = nodeA ? nodeA->GetLodDistance() : 0.0f;
			{
				const char lod = nodeA ? nodeA->GetLod() : 0;
				if (lod < 7)
				{
					if (ParamWord(savedCurrent, 0x40) != 0)
					{
						const Vector4f inV = worldPos(nodeA);
						Vector4f outV(0.0f, 0.0f, 0.0f, 0.0f);
						if (cache260)
							cache260->ConvertFromWorldSpace(outV, inV);
						if (saved())
							return;
						const float f = fabsf(outV.y) * 0.5f + fabsf(outV.x);
						if (f < 15.0f)
							d1 -= (15.0f - f) * 2.0f;
					}
				}
				else
				{
					uint32_t pv = 0;
					PollEntityProp(nodeA, 1, pv);
					const uint32_t w = ParamWord(savedCurrent, 0x2c);
					float f = *reinterpret_cast<const float*>(&w);
					if (pv == 7)
						f *= 0.3f;
					d1 += f;
				}
			}
			d2 = nodeB ? nodeB->GetLodDistance() : 0.0f;
			{
				const char lod = nodeB ? nodeB->GetLod() : 0;
				if (lod < 7)
				{
					if (ParamWord(savedCurrent, 0x40) != 0)
					{
						const Vector4f inV = worldPos(nodeB);
						Vector4f outV(0.0f, 0.0f, 0.0f, 0.0f);
						if (cache260)
							cache260->ConvertFromWorldSpace(outV, inV);
						if (saved())
							return;
						const float f = fabsf(outV.y) * 0.5f + fabsf(outV.x);
						if (f < 15.0f)
							d2 -= (15.0f - f) * 2.0f;
					}
				}
				else
				{
					uint32_t pv = 0;
					PollEntityProp(nodeB, 1, pv);
					const uint32_t w = ParamWord(savedCurrent, 0x2c);
					const float f = *reinterpret_cast<const float*>(&w);
					d2 += pv == 7 ? f * 0.3f : f;
				}
			}
		}
		buf[0] = d2 <= d1 + 0.2f ? 0 : 1;
	}

	// Native 0x765AA0 (script-local helper called from
	// Helper_765FA0 and Proc_7660E0 with (thread, buf); buf[1] is
	// a gate word, buf[0] receives the chosen element word),
	// 0x765AA0-0x765D1E ret, int3 pad to 0x765D20. Callees:
	// _86B4B0 x11 (marker 0x11), Helper_765940 x2, Helper_760940 x2.
	// Purpose: two-phase params+0x4C scan. Empty list -> buf[0]=0.
	// Phase 1 walks from index 0: when buf[1]==0 or params+0x44
	// is nonzero, or Helper_765940(element) returns nonzero, the
	// current element becomes the candidate (0 -> buf[0]=0 done);
	// otherwise advance. Phase 2 walks the rest: gated elements
	// go Helper_765940 then Helper_760940(buf={0,element,
	// candidate}); ungated elements go Helper_760940 directly;
	// a nonzero Helper_760940 result replaces the candidate with
	// the current element. Ends with buf[0] = candidate.
	// CurrentScriptNode is restored to the entry node before
	// every helper call. Markers 0x11 mirror the native sites.
	static void Helper_765AA0(ScriptThread* t, uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!buf || !node || !node->m_Parameters)
			return;
		node->_86B4B0(0x11);
		if (ListCountWord(ParamWord(node, 0x4c), 65) == 0)
		{
			buf[0] = 0;
			return;
		}
		node->_86B4B0(0x11);
		int index = 0;
		uint32_t candidate = 0;
		bool haveCandidate = false;
		while (!haveCandidate)
		{
			if (buf[1] != 0 && ParamWord(node, 0x44) == 0)
			{
				node->_86B4B0(0x11);
				const uint32_t elem = ListIndexWord(ParamWord(node, 0x4c), 65, index);
				uint32_t hbuf[2] = { 0, elem };
				ScriptThread::CurrentScriptNode = node;
				Helper_765940(t, hbuf);
				if (hbuf[0] != 0)
				{
					candidate = elem;
					haveCandidate = true;
					break;
				}
				++index;
				node->_86B4B0(0x11);
				if (index > ListCountWord(ParamWord(node, 0x4c), 65) - 1)
				{
					buf[0] = 0;
					return;
				}
			}
			else
			{
				candidate = ListIndexWord(ParamWord(node, 0x4c), 65, index);
				haveCandidate = true;
			}
		}
		node->_86B4B0(0x11);
		candidate = ListIndexWord(ParamWord(node, 0x4c), 65, index);
		if (candidate == 0)
		{
			buf[0] = 0;
			return;
		}
		node->_86B4B0(0x11);
		++index;
		if (index > ListCountWord(ParamWord(node, 0x4c), 65) - 1)
		{
			buf[0] = candidate;
			return;
		}
		for (;;)
		{
			if (buf[1] != 0 && ParamWord(node, 0x44) == 0)
			{
				node->_86B4B0(0x11);
				const uint32_t elem = ListIndexWord(ParamWord(node, 0x4c), 65, index);
				uint32_t hbuf[2] = { 0, elem };
				ScriptThread::CurrentScriptNode = node;
				Helper_765940(t, hbuf);
				if (hbuf[0] != 0)
				{
					uint32_t b2[3] = { 0, elem, candidate };
					ScriptThread::CurrentScriptNode = node;
					Helper_760940(t, b2);
					if (b2[0] != 0)
						candidate = ListIndexWord(ParamWord(node, 0x4c), 65, index);
				}
			}
			else
			{
				node->_86B4B0(0x11);
				const uint32_t elem = ListIndexWord(ParamWord(node, 0x4c), 65, index);
				uint32_t b2[3] = { 0, elem, candidate };
				ScriptThread::CurrentScriptNode = node;
				Helper_760940(t, b2);
				if (b2[0] != 0)
					candidate = ListIndexWord(ParamWord(node, 0x4c), 65, index);
			}
			++index;
			node->_86B4B0(0x11);
			if (index > ListCountWord(ParamWord(node, 0x4c), 65) - 1)
				break;
		}
		buf[0] = candidate;
	}

	// Native 0x765D20 (script-local helper called from
	// Proc_7660E0 with (thread, buf); buf[1] is a gate word,
	// buf[0] receives the chosen element word), 0x765D20-0x765F9E
	// ret, int3 pad to 0x765FA0. Callees: _86B4B0 x11 (marker
	// 0x10), Helper_7659F0 x2, Helper_760940 x2.
	// Purpose: twin of Helper_765AA0 over params+0x48 with marker
	// 0x10 and Helper_7659F0 as the phase gate.
	static void Helper_765D20(ScriptThread* t, uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!buf || !node || !node->m_Parameters)
			return;
		node->_86B4B0(0x10);
		if (ListCountWord(ParamWord(node, 0x48), 65) == 0)
		{
			buf[0] = 0;
			return;
		}
		node->_86B4B0(0x10);
		int index = 0;
		uint32_t candidate = 0;
		bool haveCandidate = false;
		while (!haveCandidate)
		{
			if (buf[1] != 0 && ParamWord(node, 0x44) == 0)
			{
				node->_86B4B0(0x10);
				const uint32_t elem = ListIndexWord(ParamWord(node, 0x48), 65, index);
				uint32_t hbuf[2] = { 0, elem };
				ScriptThread::CurrentScriptNode = node;
				Helper_7659F0(t, hbuf);
				if (hbuf[0] != 0)
				{
					candidate = elem;
					haveCandidate = true;
					break;
				}
				++index;
				node->_86B4B0(0x10);
				if (index > ListCountWord(ParamWord(node, 0x48), 65) - 1)
				{
					buf[0] = 0;
					return;
				}
			}
			else
			{
				candidate = ListIndexWord(ParamWord(node, 0x48), 65, index);
				haveCandidate = true;
			}
		}
		node->_86B4B0(0x10);
		candidate = ListIndexWord(ParamWord(node, 0x48), 65, index);
		if (candidate == 0)
		{
			buf[0] = 0;
			return;
		}
		node->_86B4B0(0x10);
		++index;
		if (index > ListCountWord(ParamWord(node, 0x48), 65) - 1)
		{
			buf[0] = candidate;
			return;
		}
		for (;;)
		{
			if (buf[1] != 0 && ParamWord(node, 0x44) == 0)
			{
				node->_86B4B0(0x10);
				const uint32_t elem = ListIndexWord(ParamWord(node, 0x48), 65, index);
				uint32_t hbuf[2] = { 0, elem };
				ScriptThread::CurrentScriptNode = node;
				Helper_7659F0(t, hbuf);
				if (hbuf[0] != 0)
				{
					uint32_t b2[3] = { 0, elem, candidate };
					ScriptThread::CurrentScriptNode = node;
					Helper_760940(t, b2);
					if (b2[0] != 0)
						candidate = ListIndexWord(ParamWord(node, 0x48), 65, index);
				}
			}
			else
			{
				node->_86B4B0(0x10);
				const uint32_t elem = ListIndexWord(ParamWord(node, 0x48), 65, index);
				uint32_t b2[3] = { 0, elem, candidate };
				ScriptThread::CurrentScriptNode = node;
				Helper_760940(t, b2);
				if (b2[0] != 0)
					candidate = ListIndexWord(ParamWord(node, 0x48), 65, index);
			}
			++index;
			node->_86B4B0(0x10);
			if (index > ListCountWord(ParamWord(node, 0x48), 65) - 1)
				break;
		}
		buf[0] = candidate;
	}

	// Native 0x765FA0 (script-local helper called only from
	// State_766B90 with (thread, 0) and from Proc_7660E0),
	// 0x765FA0-0x7660D0 ret, int3 pad to 0x7660E0. Callees:
	// _86B4B0 x3 (markers 0x11), GetScriptEntityPropertyValue
	// (0x86A6A0) property 0x280 x3, Helper_765AA0, Helper_763890.
	// Purpose: scan params+0x4C for an element whose poll-0x280
	// is 3, or (re-polled) 0; when found, poll-0x280 on it again
	// and, when it is 2, run Helper_763890 on it. When the scan
	// finds nothing, run Helper_765AA0(thread, {0,1}); bail on a
	// gained saved callstack or a null result, then the same
	// poll-0x280 == 2 -> Helper_763890 tail. Empty params+0x4C
	// returns immediately after the first marker.
	static void Helper_765FA0(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		node->_86B4B0(0x11);
		if (ListCountWord(ParamWord(node, 0x4c), 65) == 0)
			return;
		Node* found = nullptr;
		node->_86B4B0(0x11);
		for (int i = 0; i < ListCountWord(ParamWord(node, 0x4c), 65);)
		{
			Node* const elem = WordNode(ListIndexWord(ParamWord(node, 0x4c), 65, i));
			uint32_t v = 0;
			PollScriptProp(elem, 0x280, v);
			if (v == 3)
			{
				found = elem;
				break;
			}
			PollScriptProp(elem, 0x280, v);
			if (v == 0)
			{
				found = elem;
				break;
			}
			node->_86B4B0(0x11);
			++i;
		}
		Node* target = found;
		if (!target)
		{
			uint32_t hbuf[2] = { 0, 1 };
			ScriptThread::CurrentScriptNode = node;
			Helper_765AA0(t, hbuf);
			if (t && t->HasSavedCallStack())
				return;
			target = WordNode(hbuf[0]);
			if (!target)
				return;
		}
		uint32_t v = 0;
		PollScriptProp(target, 0x280, v);
		if (v != 2)
			return;
		uint32_t ebuf[2] = { 0, (uint32_t)(uintptr_t)target };
		ScriptThread::CurrentScriptNode = node;
		Helper_763890(t, ebuf);
	}

	// Native 0x629AD0 (shared helper (thread, buf7)): build the
	// orientation quaternion for the direction at buf[4..6] into
	// buf[0..3] (character_deathpose Helper_629AD0 copy, native
	// @0x629AD0). Reads dir, picks a non-parallel helper axis,
	// orthonormalizes, forms rows (n2, n1, dir), converts the
	// rotation matrix to a quaternion.
	static void Helper_629AD0(ScriptThread*, float* buf)
	{
		if (!buf)
			return;
		const float vx = buf[4], vy = buf[5], vz = buf[6];
		float cx = 0.0f, cy = -vz, cz = vy;
		float len2 = cx * cx + cy * cy + cz * cz;
		if (len2 < 0.9f)
		{
			cx = vz;
			cy = 0.0f;
			cz = -vx;
			len2 = cx * cx + cy * cy + cz * cz;
		}
		if (len2 != 0.0f)
		{
			const float invLen = 1.0f / sqrtf(len2);
			cx *= invLen;
			cy *= invLen;
			cz *= invLen;
		}
		const float nx = cy * vz - cz * vy;
		const float ny = cz * vx - cx * vz;
		const float nz = cx * vy - cy * vx;
		const float m00 = nx, m01 = ny, m02 = nz;
		const float m10 = cx, m11 = cy, m12 = cz;
		const float m20 = vx, m21 = vy, m22 = vz;
		float qx, qy, qz, qw;
		const float trace = m00 + m11 + m22;
		if (trace > 0.0f)
		{
			const float sAl = sqrtf(trace + 1.0f);
			const float invS = 0.5f / sAl;
			qx = (m21 - m12) * invS;
			qy = (m02 - m20) * invS;
			qz = (m10 - m01) * invS;
			qw = 0.5f * sAl;
		}
		else if (m00 > m11 && m00 > m22)
		{
			const float sAl = sqrtf(1.0f + m00 - m11 - m22);
			const float invS = 0.5f / sAl;
			qw = (m21 - m12) * invS;
			qx = 0.5f * sAl;
			qy = (m01 + m10) * invS;
			qz = (m02 + m20) * invS;
		}
		else if (m11 > m22)
		{
			const float sAl = sqrtf(1.0f + m11 - m00 - m22);
			const float invS = 0.5f / sAl;
			qw = (m02 - m20) * invS;
			qx = (m01 + m10) * invS;
			qy = 0.5f * sAl;
			qz = (m12 + m21) * invS;
		}
		else
		{
			const float sAl = sqrtf(1.0f + m22 - m00 - m11);
			const float invS = 0.5f / sAl;
			qw = (m10 - m01) * invS;
			qx = (m02 + m20) * invS;
			qy = (m12 + m21) * invS;
			qz = 0.5f * sAl;
		}
		buf[0] = qx;
		buf[1] = qy;
		buf[2] = qz;
		buf[3] = qw;
	}

	// Native 0x762160 (script-local helper called only from
	// Proc_7660E0 state 20/21 with (thread, 0); the 0 argument is
	// never read; thread saved-callstack bails return without
	// storing), 0x762160-0x762C68 + 0x762C70-0x763105 ret
	// (non-contiguous in Ghidra; int3 gap), int3 pad to 0x763110.
	// Callees: GetWorldPos (0x88CA80) x2,
	// ConvertDirectionToWorldSpace (0x88C9C0) x2, GetSharedProbe
	// (0x88C790), TriggerGlobalScript (0x86A340) 0xB8,
	// TriggerScript (0x86A2B0) x7 (0x3A/0x3A, 0x45/0xAF,
	// 0x46/0xB0 x2), PollEntityProp (0x869E80) property 4 x2,
	// SetPos (0x88D6C0), CallPropertySetter (0x86A6C0) 0xF3,
	// Helper_629AD0 quaternion, SetOrient (0x88DB20),
	// _86B4B0 x11 (markers 0x15 x2, 0x30 loop, 6, 0x16, 0x17),
	// Global[65] ListType op4/op7/op9, Global[334] op9/op11.
	// Purpose: place the Cache params+0x260 node (esi) between
	// params+0x5C element 0 (erased, marker 0x15 x2 + op4) and
	// itself: posE = elem0 world pos + (0,0.6,0); dir1/dir2 =
	// Cache260 ConvertDirection({+/-0.5,0,0}); mid1/mid2 =
	// posE+dir. Bail when |posE-Cache260pos| > 120. Normalize
	// the delta, mid = average of the two positions,
	// probe = Current GetSharedProbe (probe+0xC8=2,
	// probe+0xE8 = Common params+0xC8 word), TriggerGlobalScript
	// (0xB8) and TriggerScript(0x3A,0x3A,{elem0}) /
	// ({Common params+0x84}) on Cache260, then TriggerScript per
	// nonzero Common84 params+0xD8 element (marker 0x30), and the
	// params+0x48-list elem0 poll-4 gate (marker 6) with another
	// TriggerScript(0x3A,0x3A,{poll4}) on Cache260. SetPos(mid),
	// CallPropertySetter 0xF3 {dist*0.55}, quaternion orient
	// from the normalized delta (under Common), probe+0xF0 =
	// 0.5f, TriggerScript(0x45,0xAF,nullptr), probe+0xF0 =
	// 0.01f, TriggerScript(0x46,0xB0,{0,-1,Cache260pos,mid1})
	// then (mid2) on a nonzero result. Flag = first result==0
	// or second result==0. Marker 0x16; find the current node
	// in params+0x60 (op7): missing -> marker 0x16, push it
	// (op9), marker 0x17, push flag into params+0x64 (op9);
	// found -> marker 0x17, assign flag at the index in
	// params+0x64 (op11).
	static void Helper_762160(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		Node* const cache260 = ParamNode(CacheScriptNode, 0x260);
		auto saved = [&]() { return t->HasSavedCallStack(); };
		auto worldPos = [&](Node* n) {
			Vector4f p(0.0f, 0.0f, 0.0f, 0.0f);
			if (n)
				n->GetWorldPos(p);
			return p;
		};
		node->_86B4B0(0x15);
		const uint32_t elem0Word = ListIndexWord(ParamWord(node, 0x5c), 65, 0);
		Node* const elem0 = WordNode(elem0Word);
		node->_86B4B0(0x15);
		ListEraseAtWord(ParamWord(node, 0x5c), 65, 0);
		const Vector4f posC = worldPos(cache260);
		if (saved())
			return;
		Vector4f posE = worldPos(elem0);
		posE.y += 0.6f;
		if (saved())
			return;
		auto convertDir = [&](const float fx) {
			// Port ConvertDirectionToWorldSpace reads args[3..5]
			// and writes the result to args[0..2] (character_action
			// conv[6] precedent).
			int conv[6] = { 0, 0, 0, *reinterpret_cast<const int*>(&fx), 0, 0 };
			if (cache260)
				cache260->ConvertDirectionToWorldSpace(conv);
			Vector4f d(0.0f, 0.0f, 0.0f, 0.0f);
			d.x = *reinterpret_cast<const float*>(&conv[0]);
			d.y = *reinterpret_cast<const float*>(&conv[1]);
			d.z = *reinterpret_cast<const float*>(&conv[2]);
			return d;
		};
		const Vector4f dir1 = convertDir(0.5f);
		const Vector4f mid1(posE.x + dir1.x, posE.y + dir1.y, posE.z + dir1.z, 0.0f);
		if (saved())
			return;
		const Vector4f dir2 = convertDir(-0.5f);
		const Vector4f mid2(posE.x + dir2.x, posE.y + dir2.y, posE.z + dir2.z, 0.0f);
		if (saved())
			return;
		float vx = posE.x - posC.x;
		float vy = posE.y - posC.y;
		float vz = posE.z - posC.z;
		const float dist = sqrtf(vx * vx + vy * vy + vz * vz);
		if (dist > 120.0f)
			return;
		{
			const float inv = 1.0f / dist;
			vx *= inv;
			vy *= inv;
			vz *= inv;
		}
		const Vector4f mid((posE.x + posC.x) * 0.5f, (posE.y + posC.y) * 0.5f,
		                   (posE.z + posC.z) * 0.5f, 0.0f);
		const float scale055 = dist * 0.55f;
		CollisionProbe* probe = nullptr;
		node->GetSharedProbe(&probe);
		if (saved())
			return;
		if (cache260)
			cache260->TriggerGlobalScript(0xb8, nullptr);
		if (saved())
			return;
		{
			uint32_t tb[1] = { elem0Word };
			if (cache260)
				cache260->TriggerScript(0x3a, 0x3a, (const uint8_t*)tb);
		}
		if (saved())
			return;
		{
			uint32_t tb[1] = { ParamWord(CommonScriptNode, 0x84) };
			if (cache260)
				cache260->TriggerScript(0x3a, 0x3a, (const uint8_t*)tb);
		}
		if (saved())
			return;
		if (probe)
		{
			*reinterpret_cast<uint32_t*>((char*)probe + 0xc8) = 2;
			*reinterpret_cast<uint32_t*>((char*)probe + 0xe8) = ParamWord(CommonScriptNode, 0xc8);
		}
		if (saved())
			return;
		Node* const common84 = ParamNode(CommonScriptNode, 0x84);
		const uint32_t listD8 = ParamWord(common84, 0xd8);
		if (common84)
			common84->_86B4B0(0x30);
		if (ListCountWord(listD8, 65) - 1 >= 0)
		{
			for (int i = 0;;)
			{
				if (common84)
					common84->_86B4B0(0x30);
				const uint32_t elem = ListIndexWord(listD8, 65, i);
				if (elem != 0)
				{
					if (common84)
						common84->_86B4B0(0x30);
					uint32_t tb[1] = { elem };
					if (cache260)
						cache260->TriggerScript(0x3a, 0x3a, (const uint8_t*)tb);
					if (saved())
						return;
				}
				++i;
				if (common84)
					common84->_86B4B0(0x30);
				if (i > ListCountWord(listD8, 65) - 1)
					break;
			}
		}
		{
			Node* const n48 = ParamNode(common84, 0x48);
			const uint32_t elem28 = ListIndexWord(ParamWord(n48, 0x28), 65, 0);
			node->_86B4B0(6);
			if (elem28 != 0)
			{
				uint32_t pv = 0;
				PollEntityProp(elem0, 4, pv);
				if (pv != 0)
				{
					PollEntityProp(elem0, 4, pv);
					uint32_t tb[1] = { pv };
					if (cache260)
						cache260->TriggerScript(0x3a, 0x3a, (const uint8_t*)tb);
					if (saved())
						return;
				}
			}
		}
		if (cache260)
			cache260->SetPos(mid);
		if (cache260)
			cache260->CallPropertySetter(0xf3, &scale055);
		{
			float qbuf[7] = { mid.x, mid.y, mid.z, 0.0f, vx, vy, vz };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629AD0(t, qbuf);
			Orientation orient;
			float* of = (float*)&orient;
			for (int i = 0; i < 4; ++i)
				of[i] = qbuf[i];
			if (cache260)
				cache260->SetOrient(orient);
		}
		if (saved())
			return;
		if (probe)
			*reinterpret_cast<float*>((char*)probe + 0xf0) = 0.5f;
		if (saved())
			return;
		if (cache260)
			cache260->TriggerScript(0x45, 0xaf, nullptr);
		if (saved())
			return;
		if (probe)
			*reinterpret_cast<float*>((char*)probe + 0xf0) = 0.01f;
		if (saved())
			return;
		uint32_t flag = 1;
		{
			uint32_t tbuf[8] = {};
			tbuf[1] = 0xffffffffu;
			tbuf[2] = *reinterpret_cast<const uint32_t*>(&posC.x);
			tbuf[3] = *reinterpret_cast<const uint32_t*>(&posC.y);
			tbuf[4] = *reinterpret_cast<const uint32_t*>(&posC.z);
			tbuf[5] = *reinterpret_cast<const uint32_t*>(&mid1.x);
			tbuf[6] = *reinterpret_cast<const uint32_t*>(&mid1.y);
			tbuf[7] = *reinterpret_cast<const uint32_t*>(&mid1.z);
			if (cache260)
				cache260->TriggerScript(0x46, 0xb0, (const uint8_t*)tbuf);
			if (tbuf[0] != 0)
			{
				tbuf[5] = *reinterpret_cast<const uint32_t*>(&mid2.x);
				tbuf[6] = *reinterpret_cast<const uint32_t*>(&mid2.y);
				tbuf[7] = *reinterpret_cast<const uint32_t*>(&mid2.z);
				if (cache260)
					cache260->TriggerScript(0x46, 0xb0, (const uint8_t*)tbuf);
				flag = tbuf[0] != 0 ? 0 : 1;
			}
		}
		node->_86B4B0(0x16);
		const uint32_t nodeWord = (uint32_t)(uintptr_t)node;
		const int idx = ListFindIndexWord(ParamWord(node, 0x60), 65, nodeWord);
		if (idx < 0)
		{
			node->_86B4B0(0x16);
			ListPushWord(ParamWord(node, 0x60), 65, nodeWord);
			node->_86B4B0(0x17);
			ListPushWord(ParamWord(node, 0x64), 334, flag);
		}
		else
		{
			node->_86B4B0(0x17);
			ListAssignWord(ParamWord(node, 0x64), 334, idx, flag);
		}
	}

	// Native 0x763FF0 (script-local helper called from
	// State_765920 with (thread, 0) and from Proc_7660E0),
	// 0x763FF0-0x764E95 ret, int3 pad to 0x764EA0. Callees:
	// ListType::ReturnNew (0x4C8A50) / Delete (0x8718D0) on
	// Global[65], QuadTreeQuery (0x486950 on tBuiltin),
	// ConvertDirectionToWorldSpace (0x88C9C0), GetWorldPos
	// (0x88CA80) x2, PollEntityProp (0x869E80) x5,
	// GetScriptEntityPropertyValue (0x86A6A0) x7,
	// CallPropertySetter (0x86A6C0) x2, _86B4B0 x20 (markers
	// 0x11/2/0x10/0x1A), Helper_763890 x3, Helper_761D80,
	// ForceLodCalculation (0x88D0F0) x2, GetTraverseDistance
	// (0x75E510) x2, GetLodDistance (0x493F70) x2, IsDisabled
	// (0x88C8D0), Global[65] ListType op7/op4/op3/op9.
	// Purpose: ReturnNew an empty Global[65] list. When
	// params+0x38 nonzero, ramp params+0x10 float by 10.0f
	// toward params+0x14 (marker 0x17, count gate) and back
	// toward 0 (marker 0x17, marker 2). Direction = Cache260
	// ConvertDirection({0,0,1}) with y forced to 0, normalized;
	// point = Cache260 world pos + dir * params+0x08 float.
	// QuadTreeQuery {0, point, params+0x10+params+0x08,
	// params+0x50, 1, 0} on tBuiltin; Delete the ReturnNew
	// list and adopt the query list. Loop 1 over params+0x4C
	// (markers 0x11): mode-extract per element (764EA0-style
	// poll-1 branches), ForceLodCalculation, saved bail to the
	// final Delete; chain==0 or mode==1 or Helper_763890 hit ->
	// erase the element (markers 0x11 x2, op7/op4); mode==0 ->
	// setter 0x280 {2}; otherwise IsDisabled / Traverse<
	// LodDistance Helper_763890 gates, then the flag/chain,
	// mode50!=3, marker 0x10 + params+0x48-count gate with the
	// |posE-point| vs params+0x10+params+0x08+15 Helper_763890
	// gate. Loop 2 over the query list: poll-0x282!=0 skip;
	// poll-0x280 2/3 -> Helper_761D80 (saved bail to Delete);
	// Traverse<LodDistance -> marker 0x1A, params+0x70=1; else
	// setter 0x280 {1}, ForceLodCalculation, saved bail,
	// marker 0x10, push into params+0x48 (op9). Marker 0x16 +
	// op3 clear of params+0x48 and marker 0x1A/params+0x70=0
	// precede loop 2. Always Delete the query list at the end.
	static void Helper_763FF0(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		uint32_t listWord = 0;
		if (list65)
			list65->ReturnNew((char*)&listWord);
		auto paramF = [&](const int off) {
			const uint32_t w = ParamWord(node, off);
			return *reinterpret_cast<const float*>(&w);
		};
		auto setParamF = [&](const int off, const float f) {
			SetParamWord(node, off, *reinterpret_cast<const uint32_t*>(&f));
		};
		if (ParamWord(node, 0x38) != 0)
		{
			node->_86B4B0(0x11);
			if (ParamWord(node, 0x70) == 0)
			{
				float f10 = paramF(0x10);
				const float f14 = paramF(0x14);
				if (f14 > f10 && ListCountWord(ParamWord(node, 0x4c), 65) < (int)ParamWord(node, 0x18) - 1)
				{
					node->_86B4B0(2);
					f10 = f10 + 10.0f;
					setParamF(0x10, f10);
					if (f10 > f14)
					{
						node->_86B4B0(2);
						SetParamWord(node, 0x10, ParamWord(node, 0x14));
					}
				}
			}
			node->_86B4B0(0x11);
			if (paramF(0x10) > 0.0f && (int)ParamWord(node, 0x18) <= ListCountWord(ParamWord(node, 0x4c), 65))
			{
				node->_86B4B0(2);
				float f10 = paramF(0x10) - 10.0f;
				setParamF(0x10, f10);
				if (f10 < 0.0f)
				{
					node->_86B4B0(2);
					SetParamWord(node, 0x10, 0);
				}
			}
		}
		Node* const cache260 = ParamNode(CacheScriptNode, 0x260);
		Vector4f dirVec(0.0f, 0.0f, 0.0f, 0.0f);
		{
			int conv[6] = { 0, 0, 0, 0, 0, 0x3f800000 };
			if (cache260)
				cache260->ConvertDirectionToWorldSpace(conv);
			dirVec.x = *reinterpret_cast<const float*>(&conv[0]);
			dirVec.y = 0.0f;
			dirVec.z = *reinterpret_cast<const float*>(&conv[2]);
		}
		if (t && t->HasSavedCallStack())
			goto deleteRet;
		{
			Vector4f posC(0.0f, 0.0f, 0.0f, 0.0f);
			if (cache260)
				cache260->GetWorldPos(posC);
			float nx = dirVec.x, ny = 0.0f, nz = dirVec.z;
			const float len2 = nx * nx + nz * nz;
			if (len2 != 0.0f)
			{
				const float inv = 1.0f / sqrtf(len2);
				nx *= inv;
				nz *= inv;
			}
			const float f8 = paramF(0x8);
			const Vector4f point(posC.x + nx * f8, posC.y + ny * f8, posC.z + nz * f8, 0.0f);
			if (t && t->HasSavedCallStack())
				goto deleteRet;
			{
				const float radius = paramF(0x10) + paramF(0x8);
				int query[8] = { 0, (int)*reinterpret_cast<const uint32_t*>(&point.x),
				                 (int)*reinterpret_cast<const uint32_t*>(&point.y),
				                 (int)*reinterpret_cast<const uint32_t*>(&point.z),
				                 (int)*reinterpret_cast<const uint32_t*>(&radius),
				                 (int)ParamWord(node, 0x50), 1, 0 };
				if (tBuiltin)
					tBuiltin->QuadTreeQuery(query);
				if (list65)
					list65->Delete((char*)&listWord);
				listWord = (uint32_t)query[0];
			}
			node->_86B4B0(0x11);
			{
				int index1 = 0;
				uint32_t modeA8 = 0, chainA4 = 0, modeA0 = 0, flag9c = 0, chain48 = 0;
				uint32_t elemWord = 0;
				while (index1 < ListCountWord(ParamWord(node, 0x4c), 65))
				{
					node->_86B4B0(0x11);
					elemWord = ListIndexWord(ParamWord(node, 0x4c), 65, index1);
					Node* const elem = WordNode(elemWord);
					modeA8 = 0;
					chainA4 = 0;
					modeA0 = 0;
					flag9c = 0;
					chain48 = 0;
					{
						uint32_t v = 0;
						PollEntityProp(elem, 1, v);
						if (v == 0)
						{
							modeA8 = (RawNodeWord(elem, 0x50) >> 4) & 3;
							chainA4 = ParamWord(elem, 0x14);
							modeA0 = RawNodeWord(elem, 0x58) & 7;
							flag9c = (RawNodeWord(elem, 0x50) >> 8) & 1;
							if (chainA4 != 0)
								chain48 = ParamWord(WordNode(chainA4), 0x20);
						}
						else
						{
							PollEntityProp(elem, 1, v);
							if (v == 3)
							{
								modeA8 = (RawNodeWord(elem, 0x10c) >> 4) & 3;
								chainA4 = ParamWord(elem, 0x18);
								modeA0 = RawNodeWord(elem, 0x114) & 7;
								flag9c = (RawNodeWord(elem, 0x10c) >> 6) & 1;
								if (chainA4 != 0)
									chain48 = ParamWord(WordNode(chainA4), 0x24);
							}
							else
							{
								PollEntityProp(elem, 1, v);
								if (v == 2)
								{
									modeA8 = ParamWord(elem, 0x60);
									chainA4 = ParamWord(elem, 0x20);
									modeA0 = ParamWord(elem, 0x2c);
									flag9c = ParamWord(elem, 0x24);
									if (chainA4 != 0)
										chain48 = ParamWord(WordNode(chainA4), 0x1c);
								}
								else
								{
									PollScriptProp(elem, 0x280, modeA8);
									PollEntityProp(elem, 3, chainA4);
									PollScriptProp(elem, 0x1f0, modeA0);
									PollScriptProp(elem, 0x282, flag9c);
									if (chainA4 != 0)
									{
										uint32_t dead = 0;
										PollEntityProp(elem, 3, dead);
										PollScriptProp(elem, 0x282, chain48);
									}
								}
							}
						}
					}
					if (elem)
						elem->ForceLodCalculation();
					if (t && t->HasSavedCallStack())
						goto deleteRet;
					if (chainA4 == 0)
						goto eraseBlock;
					if (modeA8 != 0)
					{
						if (modeA8 == 1)
							goto eraseBlock;
						{
							bool disabled = false;
							if (elem)
								elem->IsDisabled(&disabled);
							if (disabled)
							{
								uint32_t hbuf[2] = { 0, elemWord };
								ScriptThread::CurrentScriptNode = node;
								Helper_763890(t, hbuf);
								if (hbuf[0] == 0)
									goto lab962;
								goto eraseBlock;
							}
						}
					lab962:
						{
							const float lodD = elem ? elem->GetLodDistance() : 0.0f;
							const float trav = elem ? elem->GetTraverseDistance() : 0.0f;
							if (trav < lodD)
							{
								if (chainA4 == 0)
									goto eraseBlock;
								uint32_t hbuf[2] = { 0, elemWord };
								ScriptThread::CurrentScriptNode = node;
								Helper_763890(t, hbuf);
								if (hbuf[0] != 0)
									goto eraseBlock;
							}
							if (flag9c == 0 && chain48 == 0)
							{
								if (modeA0 != 3)
								{
									node->_86B4B0(0x10);
									if (ListCountWord(ParamWord(node, 0x48), 65) > 0)
									{
										Vector4f posE(0.0f, 0.0f, 0.0f, 0.0f);
										if (elem)
											elem->GetWorldPos(posE);
										const float dx = posE.x - point.x;
										const float dy = posE.y - point.y;
										const float dz = posE.z - point.z;
										const float dist = sqrtf(dx * dx + dy * dy + dz * dz);
										if (paramF(0x10) + paramF(0x8) + 15.0f < dist)
										{
											uint32_t hbuf[2] = { 0, elemWord };
											ScriptThread::CurrentScriptNode = node;
											Helper_763890(t, hbuf);
											if (hbuf[0] != 0)
												goto eraseBlock;
										}
									}
								}
							}
						}
						goto loopTail1;
					eraseBlock:
						node->_86B4B0(0x11);
						node->_86B4B0(0x11);
						{
							const int eidx = ListFindIndexWord(ParamWord(node, 0x4c), 65, elemWord);
							ListEraseAtWord(ParamWord(node, 0x4c), 65, eidx);
						}
					loopTail1:
						++index1;
						node->_86B4B0(0x11);
						continue;
					}
					{
						const uint32_t two = 2;
						if (elem)
							elem->CallPropertySetter(0x280, &two);
					}
					++index1;
					node->_86B4B0(0x11);
				}
			}
			node->_86B4B0(0x10);
			ListClearWord(ParamWord(node, 0x48), 65);
			node->_86B4B0(0x1a);
			SetParamWord(node, 0x70, 0);
			{
				int index2 = 0;
				while (index2 < ListCountWord(listWord, 65))
				{
					const uint32_t elemWord2 = ListIndexWord(listWord, 65, index2);
					Node* const elem2 = WordNode(elemWord2);
					uint32_t v282 = 0;
					PollScriptProp(elem2, 0x282, v282);
					if (v282 == 0)
					{
						uint32_t v280 = 0;
						PollScriptProp(elem2, 0x280, v280);
						if (v280 == 2)
							goto call761d80;
						PollScriptProp(elem2, 0x280, v280);
						if (v280 == 3)
						{
						call761d80:
							{
								uint32_t hbuf[1] = { elemWord2 };
								ScriptThread::CurrentScriptNode = node;
								Helper_761D80(t, hbuf);
							}
							if (t && t->HasSavedCallStack())
								goto deleteRet;
						}
						else
						{
							const float trav = elem2 ? elem2->GetTraverseDistance() : 0.0f;
							const float lodD = elem2 ? elem2->GetLodDistance() : 0.0f;
							if (trav < lodD)
							{
								node->_86B4B0(0x1a);
								SetParamWord(node, 0x70, 1);
							}
							else
							{
								const uint32_t one = 1;
								if (elem2)
									elem2->CallPropertySetter(0x280, &one);
								if (elem2)
									elem2->ForceLodCalculation();
								if (t && t->HasSavedCallStack())
									goto deleteRet;
								node->_86B4B0(0x10);
								ListPushWord(ParamWord(node, 0x48), 65, elemWord2);
							}
						}
					}
					++index2;
				}
			}
		}
	deleteRet:
		if (list65)
			list65->Delete((char*)&listWord);
	}

	// Native 0x761940 (method id 0x13C, thread Proc_7618C0),
	// 0x761940-0x761BC0 ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x761BD0. Callees: _86B4B0 x21,
	// GetIsTaggedForUnload (0x88D490) x2, Global[65] ListType op4
	// x2 / op5-count via raw divides, FilterListPair (0x62F310) x2,
	// Delete (0x8718D0) x2.
	// Purpose: prune tagged-for-unload entities from the current
	// node's lists: local slot 1 indexes params+0x4C (marker 0x11
	// per pass; nulls skipped, tagged elements erased in place
	// without advancing), then FilterListPairEraseTaggedForUnload
	// (0x62F310 under CommonScriptNode, markers 0x10) over
	// params+0x48 with Delete of the old list word and store of
	// the clone (bail to the Decrease tail when the thread gains
	// a saved callstack in between), then params+0x60 (marker
	// 0x16; tagged elements also erase the same index from the
	// params+0x64 Global[334] list(truth) under marker 0x17), and
	// finally FilterListPair over params+0x5C (markers 0x15) with
	// Delete/store. Decrease tail.
	static void State_761940(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_sub_ctrl] state 0x761940\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t pair[2] = { 0, 0 };
		if (t && node && node->m_Parameters)
		{
			int& slot1 = t->CurrentLocalSlot(1);
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			slot1 = 0;
			node->_86B4B0(0x11);
			while (slot1 < ListCountWord(ParamWord(node, 0x4c), 65))
			{
				node->_86B4B0(0x11);
				const uint32_t elemWord = ListIndexWord(ParamWord(node, 0x4c), 65, slot1);
				bool erased = false;
				if (elemWord != 0)
				{
					node->_86B4B0(0x11);
					Node* const elem = (Node*)(uintptr_t)elemWord;
					if (IsRegisteredNode(elem) && elem->GetIsTaggedForUnload())
					{
						node->_86B4B0(0x11);
						ListEraseAtWord(ParamWord(node, 0x4c), 65, slot1);
						erased = true;
					}
				}
				if (!erased)
					++slot1;
				node->_86B4B0(0x11);
			}
			node->_86B4B0(0x10);
			pair[0] = 0;
			pair[1] = ParamWord(node, 0x48);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(t, pair);
			node->_86B4B0(0x10);
			if (list65)
				list65->Delete((char*)&node->m_Parameters[0x48 / 4]);
			SetParamWord(node, 0x48, pair[0]);
			if (t->HasSavedCallStack())
				goto tailDecrease;
			node->_86B4B0(0x16);
			slot1 = 0;
			while (slot1 < ListCountWord(ParamWord(node, 0x60), 65))
			{
				node->_86B4B0(0x16);
				const uint32_t elemWord = ListIndexWord(ParamWord(node, 0x60), 65, slot1);
				Node* const elem = (Node*)(uintptr_t)elemWord;
				bool erased = false;
				if (elemWord != 0 && IsRegisteredNode(elem) && elem->GetIsTaggedForUnload())
				{
					node->_86B4B0(0x16);
					ListEraseAtWord(ParamWord(node, 0x60), 65, slot1);
					node->_86B4B0(0x17);
					ListEraseAtWord(ParamWord(node, 0x64), 334, slot1);
					erased = true;
				}
				if (!erased)
					++slot1;
				node->_86B4B0(0x16);
			}
			node->_86B4B0(0x15);
			pair[0] = 0;
			pair[1] = ParamWord(node, 0x5c);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(t, pair);
			node->_86B4B0(0x15);
			if (list65)
				list65->Delete((char*)&node->m_Parameters[0x5c / 4]);
			SetParamWord(node, 0x5c, pair[0]);
		}
	tailDecrease:
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x761BD0 (method id 0x28E, thread Proc_7660E0),
	// 0x761BD0-0x761CAC (tail jmp 0x48CD50), int3 pad to 0x761CC0.
	// Callees: _86B4B0 x4, ForceLodCalculation (0x88D0F0) once per
	// element.
	// Purpose: store args[0] in params+0x68, params+0x6C = 10
	// (markers 0x18/0x19), then sweep the params+0x4C entity list
	// with local slot 1 (slot 0 = element word): ForceLodCalculation
	// on each element, bailing to the Decrease tail when the
	// thread gains a saved callstack; marker 0x11 before the sweep
	// and after each element. The native increment-at-top /
	// increment-at-bottom loop is mirrored with skipInc.
	static void State_761BD0(ScriptThread* t, void* args)
	{
		Trace("[master_control_resource_sub_ctrl] state 0x761BD0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (t && node && node->m_Parameters)
		{
			node->_86B4B0(0x18);
			SetParamWord(node, 0x68, ArgWord(args));
			node->_86B4B0(0x19);
			SetParamWord(node, 0x6c, 10);
			int& slot1 = t->CurrentLocalSlot(1);
			int& slot0 = t->CurrentLocalSlot(0);
			slot1 = -1;
			node->_86B4B0(0x11);
			bool skipInc = false;
			for (;;)
			{
				if (!skipInc)
					++slot1;
				skipInc = false;
				if (slot1 >= ListCountWord(ParamWord(node, 0x4c), 65))
					break;
				const uint32_t elemWord = ListIndexWord(ParamWord(node, 0x4c), 65, slot1);
				slot0 = (int)elemWord;
				Node* const elem = (Node*)(uintptr_t)elemWord;
				if (elem && IsRegisteredNode(elem))
					elem->ForceLodCalculation();
				if (t->HasSavedCallStack())
					break;
				node->_86B4B0(0x11);
				++slot1;
				if (slot1 >= ListCountWord(ParamWord(node, 0x4c), 65))
					break;
				skipInc = true;
			}
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x761CC0 (method id 0x3C9, thread Proc_7660E0),
	// 0x761CC0-0x761D7E ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x761D80. Callees: _86B4B0 x3, Global[65]
	// ListType op7 (index-of) / op4 (erase), Global[334] op4.
	// Purpose: find args[0] in the current node's params+0x60
	// entity list (marker 0x16), store the index in local slot 2;
	// when found (>= 0), erase that index from params+0x60
	// (marker 0x16) and from the params+0x64 Global[334]
	// list(truth) (marker 0x17). Decrease tail.
	static void State_761CC0(ScriptThread* t, void* args)
	{
		Trace("[master_control_resource_sub_ctrl] state 0x761CC0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (t && node && node->m_Parameters)
		{
			node->_86B4B0(0x16);
			const int index = ListFindIndexWord(ParamWord(node, 0x60), 65, ArgWord(args));
			t->CurrentLocalSlot(2) = index;
			if (index >= 0)
			{
				node->_86B4B0(0x16);
				ListEraseAtWord(ParamWord(node, 0x60), 65, index);
				node->_86B4B0(0x17);
				ListEraseAtWord(ParamWord(node, 0x64), 334, index);
			}
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x763BF0 (method id 0x13A, thread Proc_7618C0),
	// 0x763BF0-0x763C43 (tail jmp 0x48CD50), int3 pad to 0x763C50.
	// Callees: Helper_763700, _86B4B0 (0x13).
	// Purpose: run Helper_763700(thread, &out); when out == 0, set
	// local slot 0 = 1 (before marker 0x13) and params+0x54 = 0.
	// Decrease tail jmp.
	static void State_763BF0(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_sub_ctrl] state 0x763bf0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		int out = 0;
		if (t)
			Helper_763700(t, &out);
		if (out == 0)
		{
			if (t)
				t->CurrentLocalSlot(0) = 1;
			if (node)
				node->_86B4B0(0x13);
			SetParamWord(node, 0x54, 0);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x763C50 (method id 0x1D7, thread Proc_7618C0),
	// 0x763C50-0x763C63 (tail jmp 0x48CD50), int3 pad to 0x763C70.
	// Purpose: run Helper_763440 (params+0x1C mode/float map);
	// Decrease tail jmp.
	static void State_763C50(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_sub_ctrl] state 0x763c50\n");
		Helper_763440(t, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x763C70 (method id 0x27C, thread Proc_7660E0),
	// 0x763C70-0x763C83 (tail jmp 0x48CD50), int3 pad to 0x763C90.
	// Purpose: run Helper_762070 (params+0x4C front sweep:
	// 0x2AB trigger, property-3 poll, -10 send to parent, erase);
	// Decrease tail jmp.
	static void State_763C70(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_sub_ctrl] state 0x763c70\n");
		Helper_762070(t, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x763C90 (method id 0x2FF, thread Proc_7660E0),
	// 0x763C90-0x763D84 ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x763D90. Callees: _86B4B0 x3, Global[65]
	// ListType op7 (index-of) / op4 (erase),
	// GetScriptEntityPropertyValue (0x86A6A0) x2 (property 0x280),
	// Helper_763890 (thread, {0, args[0]}).
	// Purpose: marker 0x11; slot 2 = op7 index of args[0] in
	// params+0x4C; index < 0 -> tail. Poll property 0x280 on the
	// args node twice -- 2 or 3 runs Helper_763890 on it (bail to
	// the tail when the thread gains a saved callstack, else fall
	// through); otherwise marker 0x11 + op4 erase params+0x4C at
	// slot 2. Decrease tail.
	static void State_763C90(ScriptThread* t, void* args)
	{
		Trace("[master_control_resource_sub_ctrl] state 0x763c90\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (t && node && node->m_Parameters)
		{
			node->_86B4B0(0x11);
			const int index = ListFindIndexWord(ParamWord(node, 0x4c), 65, ArgWord(args));
			t->CurrentLocalSlot(2) = index;
			if (index >= 0)
			{
				Node* const target = WordNode(ArgWord(args));
				uint32_t v = 0;
				PollScriptProp(target, 0x280, v);
				bool useHelper = (v == 2);
				if (!useHelper)
				{
					PollScriptProp(target, 0x280, v);
					useHelper = (v == 3);
				}
				if (useHelper)
				{
					uint32_t hbuf[2] = { 0, ArgWord(args) };
					ScriptThread::CurrentScriptNode = node;
					Helper_763890(t, hbuf);
					if (t->HasSavedCallStack())
						goto tailDecrease;
				}
				node->_86B4B0(0x11);
				ListEraseAtWord(ParamWord(node, 0x4c), 65, index);
			}
		}
	tailDecrease:
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x765920 (method id 0x2AE, thread Proc_7660E0),
	// 0x765920-0x765933 (tail jmp 0x48CD50), int3 pad to 0x765940.
	// Purpose: run Helper_763FF0 (thread, 0); Decrease tail jmp.
	static void State_765920(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_sub_ctrl] state 0x765920\n");
		Helper_763FF0(t, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x766B90 (method id 0x3C8, thread Proc_7660E0),
	// 0x766B90-0x766BA3 (tail jmp 0x48CD50), int3 pad to 0x766BB0.
	// Purpose: run Helper_765FA0 (poll-0x280 scan -> Helper_763890
	// tail); Decrease tail jmp.
	static void State_766B90(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_sub_ctrl] state 0x766b90\n");
		Helper_765FA0(t, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x766BB0 (method id 0x2BD, thread Proc_7660E0),
	// 0x766BB0-0x766BD6 (tail jmp 0x48CD50), int3 pad to 0x766BE0.
	// Purpose: reinstall Proc_7660E0 over itself via
	// StoreMethodInformation @0x48CDF0 (a2=-1; Proc_7660E0,
	// CurrentScriptNode, Global[202] @0xA3BACC); Decrease tail jmp.
	static void State_766BB0(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_sub_ctrl] state 0x766bb0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (t)
			t->StoreMethodInformation(&Proc_7660E0, -1, &Proc_7660E0, node,
			                          (Scriptbaked*)GlobalScriptsArray[202]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x766BE0 (method id 0x161, thread Proc_7618C0),
	// 0x766BE0-0x766C10 (tail jmp 0x48CD50), int3 pad to ctor
	// 0x766C20.
	// Purpose: when CurrentScriptNode params+0x54 is nonzero,
	// install Proc_7660E0 over Proc_7618C0 via
	// StoreMethodInformation @0x48CE10 (a2=0; Proc_7618C0,
	// CurrentScriptNode, Global[202] @0xA3BACC); Decrease tail jmp.
	static void State_766BE0(ScriptThread* t, void*)
	{
		Trace("[master_control_resource_sub_ctrl] state 0x766be0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x54) != 0 && t)
			t->StoreMethodInformation(&Proc_7618C0, 0, &Proc_7660E0, node,
			                          (Scriptbaked*)GlobalScriptsArray[202]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_resource_sub_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x7618C0 at 0x766C6B in native ctor 0x766C20.
		inst->SetField60(&Proc_7618C0);

		inst->AddMember(0xc63, (char*)"25.000000", 0);
		inst->AddMember(0xc64, (char*)"10.000000", 0);
		inst->AddMember(0xc65, (char*)"0.000000", 0);
		inst->AddMember(0xc66, (char*)"70.000000", 0);
		inst->AddMember(0x90b, (char*)"5", 0);
		inst->AddMember(0xc67, (char*)"1", 0);
		inst->AddMember(0xc68, (char*)"0.500000", 0);
		inst->AddMember(0xc69, (char*)"0.100000", 0);
		inst->AddMember(0xc6a, (char*)"false", 0);
		inst->AddMember(0xc6b, (char*)"25.000000", 0);
		inst->AddMember(0xc6c, (char*)"false", 0);
		inst->AddMember(0xc6d, (char*)"false", 0);
		inst->AddMember(0xc6e, (char*)"false", 0);
		inst->AddMember(0xc6f, (char*)"false", 0);
		inst->AddMember(0xc70, (char*)"false", 0);
		inst->AddMember(0xc71, (char*)"false", 0);
		inst->AddMember(0xc72, nullptr, 0);
		inst->AddMember(0xc73, nullptr, 0);
		inst->AddMember(0xc74, nullptr, 0);
		inst->AddMember(0xc75, (char*)"true", 0);
		inst->AddMember(0xc76, (char*)"true", 0);
		inst->AddMember(0xc77, nullptr, 0);
		inst->AddMember(0xc78, nullptr, 0);
		inst->AddMember(0xc79, nullptr, 0);
		inst->AddMember(0x940, (char*)"false", 0);
		inst->AddMember(0xc7a, (char*)"0", 0);
		inst->AddMember(0xc7b, (char*)"false", 0);
		//	Registrations extracted from native ctor 0x766C20
		//	(field_60 0x7618C0 above; 11 methods and 14 locals below
		//	in native order). Proc_7618C0 and its paired states are
		//	ported above; Proc_7660E0 and all its paired states are
		//	ported above with their helper closures.
		inst->AddMethod(0x13a, &Proc_7618C0, &State_763BF0);
		inst->AddMethod(0x13c, &Proc_7618C0, &State_761940);
		inst->AddMethod(0x161, &Proc_7618C0, &State_766BE0);
		inst->AddMethod(0x1d7, &Proc_7618C0, &State_763C50);
		inst->AddMethod(0x27c, &Proc_7660E0, &State_763C70);
		inst->AddMethod(0x28e, &Proc_7660E0, &State_761BD0);
		inst->AddMethod(0x2ae, &Proc_7660E0, &State_765920);
		inst->AddMethod(0x2bd, &Proc_7660E0, &State_766BB0);
		inst->AddMethod(0x2ff, &Proc_7660E0, &State_763C90);
		inst->AddMethod(0x3c8, &Proc_7660E0, &State_766B90);
		inst->AddMethod(0x3c9, &Proc_7660E0, &State_761CC0);

		inst->AddLocal(&Proc_7618C0, tINTEGER);
		inst->AddLocal(&Proc_7618C0, tINTEGER);
		inst->AddLocal(&Proc_7660E0, tEntity);
		inst->AddLocal(&Proc_7660E0, tINTEGER);
		inst->AddLocal(&Proc_7660E0, tINTEGER);
		inst->AddLocal(&Proc_7660E0, tNUMBER);
		inst->AddLocal(&Proc_7660E0, tTRUTH);
		inst->AddLocal(&Proc_7660E0, tEntity);
		inst->AddLocal(&Proc_7660E0, tTRUTH);
		inst->AddLocal(&Proc_7660E0, tEntity);
		inst->AddLocal(&Proc_7660E0, tTRUTH);
		inst->AddLocal(&Proc_7660E0, tINTEGER);
		inst->AddLocal(&Proc_7660E0, tINTEGER);
		inst->AddLocal(&Proc_7660E0, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

master_control_resource_sub_ctrl::Create();
