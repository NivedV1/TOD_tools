// master_mission_ctrl script class.
//
// Native ctor 0x790A70 in the unpacked EXE (objdump: the
// "master_mission_ctrl" string at 0x9C73FC is pushed at 0x790A9B
// and Scriptbaked ctor 0x48A530 is called at 0x790AA2 with
// ("master_mission_ctrl" @0x9C73FC, "Node" @0x9BDE64, 0, 1));
// field_60 is stored at 0x790AB8: movl $0x789900,0x60(%esi)). Then
// 43 AddMember calls (0x48AF10; order/defaults verified against
// the ctor push triples and unchanged), 26 AddMethod calls
// (0x48A690; push order per triple is state, thread, id) and 33
// AddLocal calls (0x48A700; push order is type, proc). Local types
// are the DataType* globals the ctor loads:
// [0xA3CEB8]=tINTEGER, [0xA3CEC0]=tNUMBER, [0xA3CEC4]=tTRUTH,
// [0xA3CEB0]=tSTRING, [0xA3CEE0]=tEntity,
// [0xA3BBF8]=GlobalScriptsArray[277] ("s_mission_data"); an
// immediate 0 is passed null (sentry precedent).
//
// Registration shape: 26 methods (ids 0x13B, 0x1A0, 0x206, 0x208
// x4, 0x223, 0x26A, 0x285, 0x2BE, 0x2ED x2, 0x35E, 0x360..0x36A
// with 0x368 x2). Negative sends dispatch by index:
// _48A7E0 maps scriptId -13 to registration index 11
// (-2 - (-13)), i.e. method id 0x2ED / State_790120 under thread
// Proc_78D0E0 -- the send master_control's Proc_72C650 makes to
// the Cache params[0x25C] node. Unique method handlers (11):
// 0x789900 (field_60), 0x789E20, 0x78ED80, 0x788520, 0x790180,
// 0x7886A0, 0x78D0E0, 0x78A7C0, 0x788590, 0x78D3F0, 0x78A540;
// local-only procs (2 more): 0x78A3C0, 0x78B410. AddLocal counts
// per proc (native order below) are preserved exactly.
//
// Ported below: Proc_789900 (field_60), Proc_788520, Proc_788590,
// State_790120 (the -13 target, registration index 11),
// State_7899C0 (0x360, pure Decrease tail), State_789B20 (0x223),
// State_789B70 (0x1A0), State_78ED50 (0x363), State_788670
// (0x364), State_790730 (0x365), State_790770 (0x366),
// State_7907D0 (0x367), State_78FFE0 (0x368a), State_78E900
// (0x36A) -- the last group being StoreMethodInformation
// (0x48CDF0 phase -1) install states, most passing
// GlobalScriptsArray[194] ([0xA3BAAC]) as the script argument
// (GetGlobalScriptById(116), preserved not nulled). Native code
// dereferences the current node and params unchecked; null
// guards here are port-side. Every other handler/body is an
// env-gated (TOD_SCRIPT_TRACE) stub preserving registration
// order and dispatch shape, with a census of the skipped native
// body in its comment.
#include <cstddef>
#include <cstring>

class master_mission_ctrl : public Scriptbaked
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
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }
	static Node* SceneNode(Node* node)
	{
		if (!node)
			return nullptr;
		Entity* const sceneEnt = node->GetScene();
		return sceneEnt ? static_cast<Node*>(sceneEnt) : nullptr;
	}

	// Script-local modelling of the native StructType ops on the
	// s_mission_data local (GlobalScriptsArray[277]; fields in
	// ScriptDatabase.cpp order: Mission_Valid(truth) word0,
	// Mission(int) 1, Mission_type(int) 2, Award_achived(int) 3,
	// Mission_Entity(Entity) 4, Mission_complete(truth) 5,
	// Mission_open(truth) 6, Mission_start_submap(int) 7,
	// Highest_Score(int) 8, Current_Score(int) 9, L_Combo(number)
	// 10, Best_Move_string(string) 11, FollowUpMission(int) 12,
	// MissionConditions(list(Entity)) 13, ObjectiveList(list) 14;
	// Size=15 dwords). ReturnNew (0x87AE70) allocates a zeroed
	// buffer and per-field ReturnNew's (null string; empty lists
	// for the two list fields); Delete (0x87AE10) per-field
	// Deletes then frees. The repo StructType has no such
	// overrides, so they are modelled here (master_control's
	// WaitingStruct* precedent; ListType::ReturnNew/Delete and
	// StringType::Delete exist in-repo).
	static uint32_t* MissionDataNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[277];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType && size > 14)
		{
			listType->ReturnNew(&buf[13]);
			listType->ReturnNew(&buf[14]);
		}
		slot = (int)(uintptr_t)buf;
		return buf;
	}
	static void MissionDataDelete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (!buf)
			return;
		DataType* const type = (DataType*)GlobalScriptsArray[277];
		const unsigned int size = type ? type->Size : 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType && size > 14)
		{
			listType->Delete((char*)&buf[13]);
			listType->Delete((char*)&buf[14]);
		}
		if (size > 11 && buf[11])
		{
			delete[] (char*)(uintptr_t)buf[11];
			buf[11] = 0;
		}
		delete[] buf;
	}

	// list(s_mission_data) (GlobalScriptsArray[290]) element read
	// (op10), master_control WaitingListIndex idiom.
	static void MissionListIndexWords(const uint32_t listWord, const int index, uint32_t* out)
	{
		if (!listWord || !out)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[290];
		if (!listType)
			return;
		int* pp[3] = { (int*)out, (int*)(intptr_t)index, (int*)&listWord };
		listType->PerformOperation(10, pp);
	}

	// Native 0x789900 (field_60; thread handler for methods
	// 0x13B/0x1A0/0x206/0x223/0x2BE/0x360/0x361, AddLocal x5:
	// local0 s_mission_data, locals1-4 tINTEGER),
	// 0x789900-0x7899B2 ret, int3 pad to 0x7899C0; cmp/dec chain
	// on [thread+0x40]+8 state. state 0: AdjustStackSize(5),
	// ReturnNew the local0 s_mission_data struct via Global[277]
	// (0x87AE70), park. states 1/2: gate index 2 (0x48E8F0); -1 ->
	// pop tail, 1 -> return, else park. Pop tail @0x789941:
	// StructType::Delete on &local0 (0x87AE10), StackSize -= 5,
	// PopFromCallstack tail jmp. Park @0x789981: state=1, flags
	// clear/set, deadline -1 (master_control Proc_72BCE0 shape).
	static void Proc_789900(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x789900\n");
		const int state = t->CurrentStackState();
		if (state == 0)
		{
			t->AdjustStackSize(5);
			MissionDataNew(t->CurrentLocalSlot(0));
		}
		else if (state == 1 || state == 2)
		{
			if (t->HasSavedCallStack())
			{
				const int result = t->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					MissionDataDelete(t->CurrentLocalSlot(0));
					for (int i = 0; i < 5; ++i)
						t->DecrementStackSize();
					t->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			MissionDataDelete(t->CurrentLocalSlot(0));
			for (int i = 0; i < 5; ++i)
				t->DecrementStackSize();
			t->PopFromCallstack();
			return;
		}
		t->SetCurrentStackState(1);
		t->MarkSleepingNoFrameWait();
	}

	// Native 0x788520 (thread handler for methods 0x208c/0x26A/
	// 0x2EDb/0x362, AddLocal x1 null type), 0x788520-0x788580 ret,
	// int3 pad to 0x788584 (pop tail jmp). cmp/dec chain: state 0
	// -> park directly; state 1 -> gate 2 (-1 pop, 1 return,
	// else park); any other state -> pop tail (PopFromCallstack
	// jmp 0x48E470). Park @0x788550: state=1, clear
	// SleepRealTime/set Sleeping, deadline -1 at [thread+0x2C].
	// No AdjustStackSize despite the null-typed local.
	static void Proc_788520(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x788520\n");
		const int state = t->CurrentStackState();
		if (state == 1)
		{
			if (t->HasSavedCallStack())
			{
				const int result = t->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					t->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else if (state != 0)
		{
			t->PopFromCallstack();
			return;
		}
		t->SetCurrentStackState(1);
		t->MarkSleepingNoFrameWait();
	}

	// Native 0x788590 (thread handler for methods 0x363/0x364,
	// AddLocal x1 null type), 0x788590-0x788648 ret, jump table
	// @0x788654 states 0..3 -> 7885B1, 7885F7, 788614 x2 (read
	// from the table dwords); int3 pad to 0x788670.
	// state 0 @7885B1: frame node _86B4B0(0x19), params[0x70]=1;
	// Cache params[0x264] node _86B4B0(0x12), its params[0x50]=5;
	// send -13 (0x869E60) to Cache params[0x254] node; fall
	// through to gate 1 @7885F7. states 1/2/3 enter at gate
	// 1/3/3. Sleep tail @78862E: state=2,
	// SetSleepTime(-1.0f,false). Pop tail @788649
	// (PopFromCallstack jmp). Plain ret @788611 (gate result 1).
	static void Proc_788590(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x788590\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto gate = [&](const int gateIndex) -> bool {
			if (!t->HasSavedCallStack())
				return true;
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				t->PopFromCallstack();
				return false;
			}
			return result != 1;
		};
		if (state < 0 || state > 3)
		{
			t->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			if (node)
			{
				node->_86B4B0(0x19);
				SetParamWord(node, 0x70, 1);
			}
			if (Node* const cache264 = ParamNode(CacheScriptNode, 0x264))
			{
				cache264->_86B4B0(0x12);
				SetParamWord(cache264, 0x50, 5);
			}
			SendScript(ParamNode(CacheScriptNode, 0x254), -13, nullptr);
		}
		if (state == 0 || state == 1)
		{
			if (!gate(1))
				return;
		}
		else
		{
			if (!gate(3))
				return;
		}
		t->SetCurrentStackState(2);
		t->SetSleepTime(-1.0f, false);
	}

	// Stubbed thread handlers (env-gated pop-frame stubs; see
	// their census comments). Proc_789E20 (methods 0x208a/0x368a;
	// AddLocal x2: tEntity, tTRUTH): SKIPPED large dispatcher
	// (~0x5A0 bytes; census in the next known function span:
	// _86B4B0 x21, gates x6, TriggerGlobalScript x3, sends x1,
	// property get/set x4, string ReleaseMemory/strdup
	// (0x4778D0/0x488290) x2, StoreMethodInformation phase -1 x1).
	static void Proc_789E20(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x789E20 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Proc_78ED80 (methods 0x208b/0x368b; AddLocal x5: tEntity,
	// tSTRING, tINTEGER, tTRUTH, tEntity): SKIPPED large
	// dispatcher (~0x10D0 bytes; _86B4B0 x81, gates x13,
	// TriggerGlobalScript x3, sends x2, property polls x8,
	// StoreMethodInformation phase -1 x5, helpers 0x78B770 /
	// 0x78BF60, string ops x5).
	static void Proc_78ED80(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x78ED80 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Proc_790180 (methods 0x208d/0x365/0x366/0x367; AddLocal x2:
	// tEntity, tTRUTH): SKIPPED (~0x5B0 bytes; gates x8, sends x2,
	// TriggerGlobalScript / property x6, GetScene x2, helper
	// 0x78C2F0 x1 -- the same large send-cascade helper the
	// -13 thread Proc_78D0E0 uses (see State_790120 note), 0x48CDF0
	// Store x3, IsDisabled (0x88C8D0) x1).
	static void Proc_790180(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x790180 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Proc_7886A0 (method 0x285; AddLocal x1 null type): SKIPPED
	// (~0x1260 bytes; property get x40 + TriggerGlobalScript x19
	// + IsSuspended (0x88E430) x12 + GetLod-family (0x501050) x12
	// -- a tree/entity poll cascade). Stub pops its own frame.
	static void Proc_7886A0(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x7886A0 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Proc_78D0E0 (method 0x2EDa -- the -13 thread; AddLocal x1:
	// tEntity): SKIPPED handler (State_790120 itself is ported
	// below). Census: 0x78D0E0-0x78D3A2 ret, byte-clamped jump
	// table (cmp state,0x1B; byte table @0x78D3CC states 0..27 ->
	// slots [0,9,9,9,1,2,3,9x15,4,5,5,6,7,8]) into dwords
	// @0x78D3A4 -> 78D118,78D14F,78D1A5,78D1F8,78D2B3,78D31B,
	// 78D353,78D37B,78D2F0,78D30A(pop). State 0: Adjust(1),
	// _86B4B0(0x22), params[0x94]=0, params[0xAC]==0 ->
	// Helper_78C2F0 (large send cascade over Common params[0x84]
	// node params[0x8C]/[0x1C] and Cache params[0x258]/[0x264]/
	// [0x268], gates bailing to its ret), gate 4, _86B4B0(0x28),
	// params[0xAC]=0; then TriggerGlobalScript(0x1EE) on Cache264
	// params[0x20] and params[0x24] nodes (gates 5/6), local0 =
	// Cache254 params[0x5C] node params[0x48]; property 4 poll
	// (0x869E80) on Cache params[0x398] node: ==1 -> property
	// 0x16 set (0x869EA0, word=2) and send -7 on that node, gate
	// 0x16, _86B4B0(0x26), params[0xA4]=1, sleep tail (state
	// 0x17); !=1 -> TriggerGlobalScript(0x2ED) on frame node,
	// strict gate-0x1B pop. Stub pops its own frame (as the
	// native pop tail does), so the -13 dispatch unwinds here.
	static void Proc_78D0E0(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x78D0E0 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Proc_78A7C0 (method 0x35E; AddLocal x8: tSTRING, tEntity x5,
	// tINTEGER, tEntity): SKIPPED (~0xC50 bytes; gates x23, sends
	// x14, GetScene x3, FindNode_Impl x5, Helper_62E140 x1).
	static void Proc_78A7C0(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x78A7C0 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Proc_78D3F0 (methods 0x369 and the Store target of
	// State_790120; AddLocal x4: tEntity x4): SKIPPED (~0x14C0
	// bytes; cmp state,0x21 jump table @0x78E824; _86B4B0 x47,
	// gates x30, sends x14, property get x26, TriggerGlobalScript
	// x14, helpers 0x78BF60 / 0x62E140). Stub pops its own frame.
	static void Proc_78D3F0(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x78D3F0 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Proc_78A540 (method 0x36A; AddLocal x1 null type): SKIPPED
	// (~0x280 bytes; gates x5, sends x2, TriggerGlobalScript x2).
	static void Proc_78A540(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x78A540 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Proc_78A3C0 (local-only, AddLocal x1: tNUMBER): SKIPPED
	// (~0x180 bytes; Adjust(1), IsDisabled (0x88C8D0),
	// CallPropertySetter (0x86A6C0), send (0x869E60), gates x2).
	static void Proc_78A3C0(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x78A3C0 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Proc_78B410 (local-only, AddLocal x1: tNUMBER): SKIPPED
	// (~0x1990 bytes incl. its jump-table region; _86B4B0 x58,
	// gates x9, sends x6, property get x13, TriggerGlobalScript
	// x4, helpers 0x788740 / 0x62E110, list ops, struct ReturnNew/
	// Delete on a Global[277] local).
	static void Proc_78B410(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x78B410 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Native 0x78CDA0 (method id 0x13B, thread Proc_789900):
	// SKIPPED. Census: 0x78CDA0-0x78CDF8 (tail jmp), int3 pad to
	// 0x78CE00. Body: CurrentScriptNode _86B4B0(0xC),
	// params[0x3C]=-1; Helper_78C720(thread, &out) -- a large
	// script-local helper (~0x5A0 bytes: Global[277] ReturnNew,
	// list(Global[65]) ReturnNew, list[290] clear/push loops,
	// _86B4B0 markers, Zeroed struct-word fills); if out!=0:
	// StoreMethodInformation via 0x48CE10 (Proc_789900, 0,
	// Proc_788520, CurrentScriptNode, GlobalScriptsArray[194]);
	// DecreaseStateMessageCount tail. Stub runs the Decrease tail.
	static void State_78CDA0(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78CDA0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x789B70 (method id 0x1A0, thread Proc_789900),
	// 0x789B70-0x789C0F ret, int3 pad to 0x789C10. Callees:
	// TriggerGlobalScript (0x86A340) x1, Decrease tail. Logic:
	// args word 0x16 -> buf = {Cache params[0x5A8] word + 0x4D,
	// 1, -1.0f ([0x9B3364]), 0}; args word 0x17 -> buf word0 =
	// Cache params[0x5A8] word + 0x49 (same buf shape);
	// TriggerGlobalScript(0x231, buf) on Cache params[0x264] node
	// params[0x48]; DecreaseStateMessageCount.
	static void State_789B70(ScriptThread* t, void* args)
	{
		Trace("[master_mission_ctrl] state 0x789B70\n");
		const uint32_t arg0 = ArgWord(args);
		if (arg0 == 0x16 || arg0 == 0x17)
		{
			const float negOne = -1.0f;
			uint32_t buf[4] = { ParamWord(CacheScriptNode, 0x5a8) + (arg0 == 0x16 ? 0x4d : 0x49),
				1, *reinterpret_cast<const uint32_t*>(&negOne), 0 };
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x48))
				target->TriggerGlobalScript(0x231, buf);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x78CE00 (method id 0x206, thread Proc_789900):
	// SKIPPED. Census: 0x78CE00-0x78D00D (rets at 0x78CF97 /
	// 0x78D00D), next function 0x78D010. Callees: GetScene x1,
	// property polls (0x86A6A0) x4, TriggerGlobalScript x2,
	// Helper_78BC50 x1, VM bodies 0x62E110/0x62E140, _86B4B0 x4.
	// Stub runs the DecreaseStateMessageCount tail.
	static void State_78CE00(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78CE00 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x790010 (method id 0x208, thread Proc_789E20):
	// SKIPPED. Census: 0x790010-0x79010F (tail jmp), int3 pad to
	// 0x790120. Body: params slot copies from list[290] elements
	// (raw [[params+0x1C]+4] indexing scaled by [Global[290]+0x24],
	// _86B4B0 journalled), ending in StoreMethodInformation via
	// 0x48CDF0 (Proc_789E20, -1, Proc_78D0E0, CurrentScriptNode,
	// GlobalScriptsArray[194]); DecreaseStateMessageCount tail.
	// Stub runs the Decrease tail.
	static void State_790010(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x790010 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x78FED0 (method id 0x208, thread Proc_78ED80):
	// SKIPPED. Census: 0x78FED0-0x78FFCF (tail jmp), int3 pad to
	// 0x78FFE0. Same list[290] param-copy shape as State_790010
	// with _86B4B0 x7 and a 0x48CDF0 Store tail. Stub runs the
	// Decrease tail.
	static void State_78FED0(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78FED0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x78EBD0 (method id 0x208, thread Proc_788520):
	// SKIPPED. Census: 0x78EBD0-0x78ED4B (tail jmp) plus a sister
	// block to 0x78ED76; int3 pad to 0x78ED80. Same list[290]
	// param-copy shape (_86B4B0 x9) with a 0x48CDF0 Store tail.
	// Stub runs the Decrease tail.
	static void State_78EBD0(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78EBD0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7908E0 (method id 0x208, thread Proc_790180):
	// SKIPPED. Census: 0x7908E0-0x790A0D (tail jmp), int3 pad to
	// 0x790A20. Same list[290] param-copy shape (_86B4B0 x8) with
	// a 0x48CDF0 Store tail. Stub runs the Decrease tail.
	static void State_7908E0(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x7908E0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x789B20 (method id 0x223, thread Proc_789900),
	// 0x789B20-0x789B6E ret, int3 pad to 0x789B70: if args word
	// *(args) != 0: CurrentScriptNode _86B4B0(0x1E), then push the
	// args word into params[0x84] (list(entity), Global[65]
	// PerformOperation(9)); DecreaseStateMessageCount.
	static void State_789B20(ScriptThread* t, void* args)
	{
		Trace("[master_mission_ctrl] state 0x789B20\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ArgWord(args) != 0)
		{
			if (node)
				node->_86B4B0(0x1e);
			uint32_t listWord = ParamWord(node, 0x84);
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType && listWord)
			{
				int* pp[2] = { (int*)(intptr_t)ArgWord(args), (int*)&listWord };
				listType->PerformOperation(9, pp);
			}
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x790A20 (method id 0x26A, thread Proc_788520):
	// SKIPPED. Census: 0x790A20-0x790A5E (tail jmp), int3 pad to
	// 0x790A70 (this script's ctor). Body: _86B4B0(0x1) journal
	// plus a 0x48CDF0 Store tail. Stub runs the Decrease tail.
	static void State_790A20(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x790A20 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x78EAB0 (method id 0x285, thread Proc_7886A0):
	// SKIPPED. Census: 0x78EAB0-0x78EBC8 (tail jmp), int3 pad to
	// 0x78EBD0. Callees: GetScene x2, TriggerScript
	// (0x86A2B0) x2, sends (0x869E60) x2, script-local helper
	// 0x789030 x1, 0x48CDF0 Store tail. Stub runs the Decrease tail.
	static void State_78EAB0(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78EAB0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x78D010 (method id 0x2BE, thread Proc_789900):
	// SKIPPED. Census: 0x78D010-0x78D0DE ret, int3 pad to
	// 0x78D0E0. Callees: IsSuspended (0x88E430) x1, send x1,
	// helpers 0x78C720 (large, see State_78CDA0) / 0x788740,
	// StoreMethodInformation via 0x48CE10, Decrease tail. Stub
	// runs the DecreaseStateMessageCount tail.
	static void State_78D010(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78D010 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x790120 (method id 0x2ED, thread Proc_78D0E0;
	// registration index 11 -- the -13 dispatch target from
	// master_control Proc_72C650), 0x790120-0x790170 (tail jmp),
	// int3 pad to 0x790180. Callees: TriggerGlobalScript
	// (0x86A340) x1, StoreMethodInformation via 0x48CDF0
	// (phase -1). Logic: TriggerGlobalScript(0x34E, nullptr) on
	// Cache params[0x264] node params[0x30]; if the thread has
	// no saved callstack, StoreMethodInformation(Proc_78D0E0,
	// -1, Proc_78D3F0, CurrentScriptNode,
	// GlobalScriptsArray[194]); DecreaseStateMessageCount tail.
	static void State_790120(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x790120\n");
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x30))
			target->TriggerGlobalScript(0x34e, nullptr);
		if (!t->HasSavedCallStack())
		{
			t->StoreMethodInformation(&Proc_78D0E0, -1, &Proc_78D3F0,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[194]);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x789D10 (method id 0x2ED, thread Proc_788520):
	// SKIPPED. Census: 0x789D10-0x789E1E ret, int3 pad to
	// 0x789E20. Callees: GetScene x2, TriggerScript x2, sends x2,
	// helper 0x789030 x1, Decrease tail. Stub runs the Decrease tail.
	static void State_789D10(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x789D10 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x78E930 (method id 0x35E, thread Proc_78A7C0):
	// SKIPPED. Census: 0x78E930-~0x78EAB0 (48CDF0 Store tail).
	// Callees: GetScene x3, TriggerScript x3, sends x3, helper
	// 0x789030 x1, _86B4B0 x2, Store tail. Stub runs Decrease tail.
	static void State_78E930(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78E930 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7899C0 (method id 0x360, thread Proc_789900),
	// 0x7899C0-0x7899C4: mov ecx,[esp+4]; jmp 0x48CD50 -- the
	// native body is exactly the DecreaseStateMessageCount tail
	// (int3 pad to 0x7899D0).
	static void State_7899C0(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x7899C0\n");
		t->DecreaseStateMessageCount();
	}

	// Native 0x7899D0 (method id 0x361, thread Proc_789900):
	// SKIPPED. Census: 0x7899D0-0x789B17 ret, int3 pad to
	// 0x789B20. Callees: HasPropertyId (0x86A130) x1, property
	// poll (0x86A6A0) x1, _86B4B0 x2, Decrease tail. Stub runs
	// the Decrease tail.
	static void State_7899D0(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x7899D0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x789C10 (method id 0x362, thread Proc_788520):
	// SKIPPED. Census: 0x789C10-0x789CFC (tail jmp), int3 pad to
	// 0x789D10. Body: list[290] element field writes
	// ([params+0x38] index decrement, elem fields +0x14=1,
	// +0x18=0, +0xC=2, _86B4B0 journalled x6) via raw
	// [[params+0x1C]+4] elem addressing. Stub runs Decrease tail.
	static void State_789C10(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x789C10 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x78ED50 (method id 0x363, thread Proc_788590),
	// 0x78ED50-0x78ED76 (tail jmp), int3 pad to 0x78ED80: single
	// StoreMethodInformation via 0x48CDF0: (Proc_788590, -1,
	// Proc_78D0E0, CurrentScriptNode, GlobalScriptsArray[194]);
	// DecreaseStateMessageCount tail.
	static void State_78ED50(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78ED50\n");
		t->StoreMethodInformation(&Proc_788590, -1, &Proc_78D0E0,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[194]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x788670 (method id 0x364, thread Proc_788590),
	// 0x788670-0x788696 (tail jmp), int3 pad to 0x7886A0: single
	// StoreMethodInformation via 0x48CDF0: (Proc_788590, -1,
	// Proc_788520, CurrentScriptNode, GlobalScriptsArray[194]);
	// DecreaseStateMessageCount tail.
	static void State_788670(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x788670\n");
		t->StoreMethodInformation(&Proc_788590, -1, &Proc_788520,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[194]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x790730 (method id 0x365, thread Proc_790180),
	// 0x790730-0x79075F (tail jmp), int3 pad to 0x790770: if
	// CurrentScriptNode params[0x48] == 1: StoreMethodInformation
	// via 0x48CDF0 (Proc_790180, -1, Proc_78ED80,
	// CurrentScriptNode, GlobalScriptsArray[194]);
	// DecreaseStateMessageCount tail jmp either way.
	static void State_790730(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x790730\n");
		if (ParamWord(ScriptThread::CurrentScriptNode, 0x48) == 1)
		{
			t->StoreMethodInformation(&Proc_790180, -1, &Proc_78ED80,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[194]);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x790770 (method id 0x366, thread Proc_790180),
	// 0x790770-0x7907CF ret, int3 pad to 0x7907D0. Callees:
	// TriggerGlobalScript (0x86A340) x1, StoreMethodInformation
	// via 0x48CDF0. Logic: buf = {CurrentScriptNode word};
	// TriggerGlobalScript(0x273, buf) on Cache params[0x254] node
	// params[0x4C]; if the thread has no saved callstack:
	// StoreMethodInformation(Proc_790180, -1, Proc_788520,
	// CurrentScriptNode, GlobalScriptsArray[194]);
	// DecreaseStateMessageCount.
	static void State_790770(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x790770\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { (uint32_t)(uintptr_t)node };
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4c))
			target->TriggerGlobalScript(0x273, buf);
		if (!t->HasSavedCallStack())
		{
			t->StoreMethodInformation(&Proc_790180, -1, &Proc_788520,
			                          node,
			                          (Scriptbaked*)GlobalScriptsArray[194]);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x7907D0 (method id 0x367, thread Proc_790180),
	// 0x7907D0-0x7908D3 ret, int3 pad to 0x7908E0. Callees:
	// _86B4B0 x3, property poll 7 (0x869E80) x1, FindNode_Impl
	// (0x88EB60) x1, StoreMethodInformation via 0x48CDF0 x2.
	// Logic: node _86B4B0(0x4); mission = list[290] elem at
	// params[0x38] (op10 words); if elem word5 (byte +0x14) != 0:
	// Store(Proc_790180, -1, Proc_78ED80, node, Global[194]).
	// Else: poll property 7 on elem word4 (Mission_Entity) node
	// -> name word; FindNode_Impl(name) on the scene; local0 =
	// found word; if no saved callstack: Store(Proc_790180, -1,
	// Proc_789E20, node, Global[194]); DecreaseStateMessageCount.
	static void State_7907D0(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x7907D0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x4);
		uint32_t elem[15] = {};
		MissionListIndexWords(ParamWord(node, 0x1c), (int)ParamWord(node, 0x38), elem);
		if (elem[5] != 0)
		{
			t->StoreMethodInformation(&Proc_790180, -1, &Proc_78ED80,
			                          node,
			                          (Scriptbaked*)GlobalScriptsArray[194]);
			t->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(0x4);
		uint32_t nameWord = elem[4];
		{
			Node* const entityNode = (Node*)(uintptr_t)elem[4];
			uint32_t outWord = 0;
			if (IsRegisteredNode(entityNode) && entityNode->m_ScriptEntity)
				entityNode->GetScriptEntityPropertyValue(0x7, (uint8_t*)&outWord);
			nameWord = outWord;
			if (IsRegisteredNode(entityNode))
				entityNode->_86B4B0(0x7);
		}
		int fa[2] = { 0, (int)nameWord };
		if (Node* const scene = SceneNode(node))
			scene->FindNode_Impl(fa);
		t->CurrentLocalSlot(0) = fa[0];
		if (!t->HasSavedCallStack())
		{
			t->StoreMethodInformation(&Proc_790180, -1, &Proc_789E20,
			                          node,
			                          (Scriptbaked*)GlobalScriptsArray[194]);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x78FFE0 (method id 0x368, thread Proc_789E20),
	// 0x78FFE0-0x790006 (tail jmp), int3 pad to 0x790010: single
	// StoreMethodInformation via 0x48CDF0: (Proc_789E20, -1,
	// Proc_78D0E0, CurrentScriptNode, GlobalScriptsArray[194]);
	// DecreaseStateMessageCount tail.
	static void State_78FFE0(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78FFE0\n");
		t->StoreMethodInformation(&Proc_789E20, -1, &Proc_78D0E0,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[194]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x78FE50 (method id 0x368, thread Proc_78ED80):
	// SKIPPED. Census: 0x78FE50-0x78FED0 (next function), _86B4B0
	// x3 + 0x48CDF0 Store tail. Stub runs the Decrease tail.
	static void State_78FE50(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78FE50 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x78E8B0 (method id 0x369, thread Proc_78D3F0):
	// SKIPPED. Census: 0x78E8B0-0x78E8EE (tail jmp), int3 pad to
	// 0x78E900. Body (from the 78D3F0-region dump): node
	// _86B4B0(0x21), params[0x90]=0; StoreMethodInformation via
	// 0x48CDF0 (Proc_78D3F0, -1, Proc_78A540, CurrentScriptNode,
	// GlobalScriptsArray[194]); DecreaseStateMessageCount tail.
	// Stub runs the Decrease tail.
	static void State_78E8B0(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78E8B0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x78E900 (method id 0x36A, thread Proc_78A540),
	// 0x78E900-0x78E926 (tail jmp), int3 pad to 0x78E930: single
	// StoreMethodInformation via 0x48CDF0: (Proc_78A540, -1,
	// Proc_78A7C0, CurrentScriptNode, GlobalScriptsArray[194]);
	// DecreaseStateMessageCount tail.
	static void State_78E900(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78E900\n");
		t->StoreMethodInformation(&Proc_78A540, -1, &Proc_78A7C0,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[194]);
		t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_mission_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x789900 at 0x790AB8 in native ctor 0x790A70.
		inst->SetField60(&Proc_789900);

		inst->AddMember(0x373, nullptr, 0);
		inst->AddMember(0xb1e, nullptr, 0);
		inst->AddMember(0xb1f, nullptr, 0);
		inst->AddMember(0xb20, nullptr, 0);
		inst->AddMember(0x7d1, nullptr, 0);
		inst->AddMember(0xb21, (char*)"0.000000", 0);
		inst->AddMember(0xb22, (char*)"0", 0);
		inst->AddMember(0xb23, (char*)"0", 0);
		inst->AddMember(0xb24, (char*)"0", 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0x8d5, nullptr, 0);
		inst->AddMember(0x803, (char*)"-1", 0);
		inst->AddMember(0x86e, (char*)"-1", 0);
		inst->AddMember(0xb25, (char*)"-1", 0);
		inst->AddMember(0xb26, nullptr, 0);
		inst->AddMember(0xb27, nullptr, 0);
		inst->AddMember(0xb28, nullptr, 0);
		inst->AddMember(0x84d, nullptr, 0);
		inst->AddMember(0xb29, nullptr, 0);
		inst->AddMember(0xb2a, (char*)"false", 0);
		inst->AddMember(0x7fe, nullptr, 0);
		inst->AddMember(0xb2b, (char*)"0", 0);
		inst->AddMember(0xb2c, (char*)"false", 0);
		inst->AddMember(0xb2d, nullptr, 0);
		inst->AddMember(0xb2e, nullptr, 0);
		inst->AddMember(0xb2f, nullptr, 0);
		inst->AddMember(0xb30, (char*)"false", 0);
		inst->AddMember(0x873, (char*)"false", 0);
		inst->AddMember(0xb31, nullptr, 0);
		inst->AddMember(0x912, nullptr, 0);
		inst->AddMember(0xb32, nullptr, 0);
		inst->AddMember(0x872, nullptr, 0);
		inst->AddMember(0xb33, (char*)"false", 0);
		inst->AddMember(0xb34, nullptr, 0);
		inst->AddMember(0xb35, nullptr, 0);
		inst->AddMember(0xb36, nullptr, 0);
		inst->AddMember(0xb37, nullptr, 0);
		inst->AddMember(0xb38, nullptr, 0);
		inst->AddMember(0xb39, nullptr, 0);
		inst->AddMember(0xb3a, nullptr, 0);
		inst->AddMember(0xb3b, (char*)"false", 0);
		inst->AddMember(0xb3c, nullptr, 0);
		inst->AddMember(0x6c4, nullptr, 0);
		//	Registrations extracted from native ctor 0x790A70
		//	(field_60 0x789900 above; 26 methods and 33 locals
		//	below in native order).
		inst->AddMethod(0x13B, &Proc_789900, &State_78CDA0);
		inst->AddMethod(0x1A0, &Proc_789900, &State_789B70);
		inst->AddMethod(0x206, &Proc_789900, &State_78CE00);
		inst->AddMethod(0x208, &Proc_789E20, &State_790010);
		inst->AddMethod(0x208, &Proc_78ED80, &State_78FED0);
		inst->AddMethod(0x208, &Proc_788520, &State_78EBD0);
		inst->AddMethod(0x208, &Proc_790180, &State_7908E0);
		inst->AddMethod(0x223, &Proc_789900, &State_789B20);
		inst->AddMethod(0x26A, &Proc_788520, &State_790A20);
		inst->AddMethod(0x285, &Proc_7886A0, &State_78EAB0);
		inst->AddMethod(0x2BE, &Proc_789900, &State_78D010);
		inst->AddMethod(0x2ED, &Proc_78D0E0, &State_790120);
		inst->AddMethod(0x2ED, &Proc_788520, &State_789D10);
		inst->AddMethod(0x35E, &Proc_78A7C0, &State_78E930);
		inst->AddMethod(0x360, &Proc_789900, &State_7899C0);
		inst->AddMethod(0x361, &Proc_789900, &State_7899D0);
		inst->AddMethod(0x362, &Proc_788520, &State_789C10);
		inst->AddMethod(0x363, &Proc_788590, &State_78ED50);
		inst->AddMethod(0x364, &Proc_788590, &State_788670);
		inst->AddMethod(0x365, &Proc_790180, &State_790730);
		inst->AddMethod(0x366, &Proc_790180, &State_790770);
		inst->AddMethod(0x367, &Proc_790180, &State_7907D0);
		inst->AddMethod(0x368, &Proc_789E20, &State_78FFE0);
		inst->AddMethod(0x368, &Proc_78ED80, &State_78FE50);
		inst->AddMethod(0x369, &Proc_78D3F0, &State_78E8B0);
		inst->AddMethod(0x36A, &Proc_78A540, &State_78E900);

		inst->AddLocal(&Proc_789900, (DataType*)GlobalScriptsArray[277]);
		inst->AddLocal(&Proc_789900, tINTEGER);
		inst->AddLocal(&Proc_789900, tINTEGER);
		inst->AddLocal(&Proc_789900, tINTEGER);
		inst->AddLocal(&Proc_789900, tINTEGER);
		inst->AddLocal(&Proc_788520, nullptr);
		inst->AddLocal(&Proc_788590, nullptr);
		inst->AddLocal(&Proc_790180, tEntity);
		inst->AddLocal(&Proc_790180, tTRUTH);
		inst->AddLocal(&Proc_78ED80, tEntity);
		inst->AddLocal(&Proc_78ED80, tSTRING);
		inst->AddLocal(&Proc_78ED80, tINTEGER);
		inst->AddLocal(&Proc_78ED80, tTRUTH);
		inst->AddLocal(&Proc_78ED80, tEntity);
		inst->AddLocal(&Proc_789E20, tEntity);
		inst->AddLocal(&Proc_789E20, tTRUTH);
		inst->AddLocal(&Proc_78A3C0, tNUMBER);
		inst->AddLocal(&Proc_78D0E0, tEntity);
		inst->AddLocal(&Proc_78D3F0, tEntity);
		inst->AddLocal(&Proc_78D3F0, tEntity);
		inst->AddLocal(&Proc_78D3F0, tEntity);
		inst->AddLocal(&Proc_78D3F0, tEntity);
		inst->AddLocal(&Proc_78A540, nullptr);
		inst->AddLocal(&Proc_78A7C0, tSTRING);
		inst->AddLocal(&Proc_78A7C0, tEntity);
		inst->AddLocal(&Proc_78A7C0, tEntity);
		inst->AddLocal(&Proc_78A7C0, tEntity);
		inst->AddLocal(&Proc_78A7C0, tEntity);
		inst->AddLocal(&Proc_78A7C0, tEntity);
		inst->AddLocal(&Proc_78A7C0, tINTEGER);
		inst->AddLocal(&Proc_78A7C0, tEntity);
		inst->AddLocal(&Proc_7886A0, nullptr);
		inst->AddLocal(&Proc_78B410, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

master_mission_ctrl::Create();
