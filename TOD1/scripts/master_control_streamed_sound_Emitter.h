// master_control_streamed_sound_Emitter script class.
//
// Native ctor 0x783160 in TOD-GOG.exe (objdump: the
// "master_control_streamed_sound_Emitter" string at 0x9C7198 is
// pushed at 0x78318B and Scriptbaked ctor 0x48A530 is called at
// 0x783192 with ("master_control_streamed_sound_Emitter" @0x9C7198,
// "SoundEmitter" @0x9BDDBC, 0, 1)); field_60 is stored at 0x7831A8:
// movl $0x782830,0x60(%esi)). Then 5 AddMember calls (0x48AF10;
// order/defaults unchanged below), 17 AddMethod calls (0x48A690;
// push order per triple is state, thread, id) and 3 AddLocal calls
// (0x48A700; push order is type, proc). Local types are the
// DataType* globals the ctor loads: [0xA3CEE0]=tEntity x2 (proc
// 0x782830), [0xA3CEB8]=tINTEGER x1 (proc 0x7830E0).
//
// Registration shape: 17 methods (0xe4, 0xe5, 0x13a, 0x13c, 0x37f,
// 0x380, 0x381, 0x383, 0x384, 0x388, 0x389, 0x38a..0x38f), all on
// the single thread handler 0x782830 (also field_60), plus the
// local-only one-shot proc 0x7830E0 installed by the 0x13a state
// (0x783120) via StoreMethodInformation phase 0 (@0x48CE10,
// script GlobalScriptsArray[389] @[0xA3BDD8], this script).
//
// Ported below (2026-12-15): Proc_782830 (field_60) with all 17
// states and Proc_7830E0; all 17 methods and 3 locals are
// registered in Create() in native ctor order. Purpose of the
// script: the streamed-sound emitter hook on a SoundEmitter node
// -- it forwards mode commands (0x37f..0x38f, sends -15/-16/-38..
// -43 to the Cache params[0x254] node's params[0x3c] node and
// TriggerScript(0x4a,0xe8) on this node), clears/handles the
// params[0x4]/[0x8]/[0xC]/[0x10] entity slots on 0xe4/0xe5/0x13c,
// and on 0x13a sets a huge traverse distance and installs the
// one-shot 7830E0 proc. Native code dereferences the current
// node and params unchecked; null guards here are port-side.
#include <cstddef>
#include <cstdint>
#include <cstring>

class master_control_streamed_sound_Emitter : public Scriptbaked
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
	// Purpose: native 0x869E60 thunk -- direct script send
	// node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args)
	// (master_control idiom); the Cache254 params[0x3C] node is
	// the usual target of this script's sends.
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	// Purpose: the Cache params[0x254] node's params[0x3C] node
	// (the control node every send in this file targets).
	static Node* Cache254Node3C()
	{
		return ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c);
	}
	// Purpose: TriggerScript(0x4a,0xe8,nullptr) (@0x86A2B0) on
	// this node -- the common head of the 0x37f..0x38d states.
	static void TriggerMode(Node* node)
	{
		if (node)
			node->TriggerScript(0x4a, 0xe8, nullptr);
	}

	// Native 0x782830 (field_60; thread handler for all 17
	// methods, AddLocal x2 tEntity), 0x782830-0x7828A9 ret, int3
	// pad to 0x7828B0; no jump table (cmp/dec chain on
	// [thread+0x40]+8 state). Purpose: the idle park for the
	// streamed-sound emitter thread between mode commands.
	// state 0: AdjustStackSize(2) (0x48E6A0), then park. states
	// 1/2: saved-callstack gate index 2 (0x48E8F0); -1 -> pop
	// tail (StackSize -= 2, PopFromCallstack 0x48E470), 1 ->
	// plain ret, else park. state >2: pop tail. Park @0x782879:
	// state=1, clear SleepRealTime/set Sleeping, deadline -1
	// at [thread+0x2C] (the native GetSceneTime 0x48CD00 call
	// on the dead bit-25 branch is discarded;
	// MarkSleepingNoFrameWait precedent).
	static void Proc_782830(ScriptThread* t)
	{
		Trace("[master_control_streamed_sound_Emitter] thread 0x782830\n");
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			t->DecrementStackSize();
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

	// Native 0x7830E0 (local-only proc, installed by
	// State_783120's Store; AddLocal x1 tINTEGER),
	// 0x7830E0-0x783113 ret (tail jmp 0x48E470), int3 pad to
	// 0x783120. Purpose: one-shot proc that seeds its single
	// integer local with 2 on first entry, then always pops
	// (StackSize -= 1, PopFromCallstack) -- the native decrement
	// runs on every entry, state 0 or not.
	static void Proc_7830E0(ScriptThread* t)
	{
		Trace("[master_control_streamed_sound_Emitter] thread 0x7830E0\n");
		if (t->CurrentStackState() == 0)
		{
			t->AdjustStackSize(1);
			t->CurrentLocalSlot(0) = 2;
		}
		t->DecrementStackSize();
		t->PopFromCallstack();
	}

	// Native 0x7828B0 (method 0x13c state, thread Proc_782830),
	// 0x7828B0-0x7829D1 ret, int3 pad to 0x7829E0. Purpose:
	// unload cleanup for this node's four entity slots
	// params[0x4]/[0x8]/[0xC]/[0x10]: when this node's parent is
	// tagged for unload (GetIsTaggedForUnload @0x88D490 on
	// node+0x40), reparent this node to the Cache254
	// params[0x3C] node (SetParent @0x88E9A0); then clear each
	// slot whose node is tagged for unload
	// (ClearNodePairIfTaggedForUnload @0x629490 under
	// CommonScriptNode, left set as native), journalling
	// 0/1/2/3 on this node between slots and bailing to the
	// Decrease tail (@0x48CD50) whenever the thread gains a
	// saved callstack. The state argument word is never read.
	static void State_7828B0(ScriptThread* t, void*)
	{
		Trace("[master_control_streamed_sound_Emitter] state 0x7828B0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		{
			bool tagged = false;
			if (node->m_Parent)
				tagged = node->m_Parent->GetIsTaggedForUnload();
			if (tagged)
			{
				if (Node* const target = Cache254Node3C())
					node->SetParent(target);
			}
		}
		const int offsets[4] = { 0x4, 0x8, 0xc, 0x10 };
		for (int i = 0; i < 4; ++i)
		{
			uint32_t pair[2] = { 0, ParamWord(node, offsets[i]) };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(t, pair);
			node->_86B4B0((uint32_t)i);
			SetParamWord(node, offsets[i], pair[0]);
			if (t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x782C20 (method 0xe4 state, thread Proc_782830),
	// 0x782C20-0x782CB0 ret (tail jmp 0x48CD50), int3 pad to
	// 0x782CC0. Purpose: finish/notify the params[0x4] entity:
	// when set, TriggerGlobalScript(0xe4,nullptr) (@0x86A340)
	// on it; then, when params[0xC] is set, send -16
	// {params[0xC]} to the Cache254 params[0x3C] node
	// (0x869E60); finally clear params[0x4]/[0xC]/[0x8]/[0x10]
	// (journals 0,2,1,3 on this node in that native order),
	// bailing to the Decrease tail after a gained saved
	// callstack.
	static void State_782C20(ScriptThread* t, void*)
	{
		Trace("[master_control_streamed_sound_Emitter] state 0x782C20\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		if (ParamWord(node, 0x4) != 0)
		{
			if (Node* const target = ParamNode(node, 0x4))
				target->TriggerGlobalScript(0xe4, nullptr);
			if (t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
		}
		node->_86B4B0(0);
		const uint32_t wordC = ParamWord(node, 0xc);
		SetParamWord(node, 0x4, 0);
		if (wordC != 0)
		{
			uint32_t buf[1] = { wordC };
			SendScript(Cache254Node3C(), -16, buf);
			if (t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
		}
		node->_86B4B0(2);
		SetParamWord(node, 0xc, 0);
		node->_86B4B0(1);
		SetParamWord(node, 0x8, 0);
		node->_86B4B0(3);
		SetParamWord(node, 0x10, 0);
		t->DecreaseStateMessageCount();
	}

	// Native 0x782CC0 (method 0xe5 state, thread Proc_782830;
	// locals are the thread's two tEntity slots), 0x782CC0-
	// 0x782E4D ret, int3 pad to 0x782E50. Purpose: hand the
	// parked params[0x10]/[0xC]/[0x8] entities to the Cache254
	// params[0x3C] control node: local0 = params[0x10] (then
	// params[0x10]=0, journal 3); params[0xC]!=0 -> send -16
	// {params[0xC]}, bail on saved callstack. params[0xC]=0,
	// journal 2; params[0x8]!=0 -> local0 defaults to Common
	// params[0x84] when still zero, local1 = params[0x8]
	// (params[0x8]=0, journal 1), send -15 {local1,local0},
	// bail on saved. Tail: when Cache params[0x5B4]==0xFA0
	// and the Cache254 params[0x3C] node's params[0x48] is
	// this node, or when Cache params[0x5B4]==0x3E8 and its
	// params[0x50] is this node, send -38 (nullptr) to that
	// node (saved-callstack bail after the first send only,
	// as native falls through to the second test).
	static void State_782CC0(ScriptThread* t, void*)
	{
		Trace("[master_control_streamed_sound_Emitter] state 0x782CC0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		t->CurrentLocalSlot(0) = (int)ParamWord(node, 0x10);
		node->_86B4B0(3);
		const uint32_t wordC = ParamWord(node, 0xc);
		SetParamWord(node, 0x10, 0);
		if (wordC != 0)
		{
			uint32_t buf[1] = { wordC };
			SendScript(Cache254Node3C(), -16, buf);
			if (t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
		}
		node->_86B4B0(2);
		const uint32_t word8 = ParamWord(node, 0x8);
		SetParamWord(node, 0xc, 0);
		if (word8 != 0)
		{
			if (t->CurrentLocalSlot(0) == 0)
				t->CurrentLocalSlot(0) = (int)ParamWord(CommonScriptNode, 0x84);
			node->_86B4B0(1);
			t->CurrentLocalSlot(1) = (int)word8;
			SetParamWord(node, 0x8, 0);
			uint32_t buf[2] = { word8, (uint32_t)t->CurrentLocalSlot(0) };
			SendScript(Cache254Node3C(), -15, buf);
			if (t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
		}
		if (ParamWord(CacheScriptNode, 0x5b4) == 0xfa0)
		{
			Node* const control = Cache254Node3C();
			if (control && ParamWord(control, 0x48) == (uint32_t)(uintptr_t)node)
			{
				SendScript(control, -38, nullptr);
				if (t->HasSavedCallStack())
				{
					t->DecreaseStateMessageCount();
					return;
				}
			}
		}
		if (ParamWord(CacheScriptNode, 0x5b4) == 0x3e8)
		{
			Node* const control = Cache254Node3C();
			if (control && ParamWord(control, 0x50) == (uint32_t)(uintptr_t)node)
				SendScript(control, -38, nullptr);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x783120 (method 0x13a state, thread Proc_782830),
	// 0x783120-0x783152 ret (tail jmp 0x48CD50), int3 pad to
	// the ctor at 0x783160. Purpose: arm the one-shot proc for
	// this emitter: SetTraverseDistance(1000000.0f)
	// (@0x500BF0, bits 0x49742400) on this node, then
	// StoreMethodInformation phase 0 (@0x48CE10:
	// Proc_782830, 0, Proc_7830E0, this node,
	// GlobalScriptsArray[389]) and Decrease.
	static void State_783120(ScriptThread* t, void*)
	{
		Trace("[master_control_streamed_sound_Emitter] state 0x783120\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node)
			return;
		node->SetTraverseDistance(1000000.0f);
		t->StoreMethodInformation(&Proc_782830, 0, &Proc_7830E0, node,
		                          (Scriptbaked*)GlobalScriptsArray[389]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x7829E0 (method 0x37f state), 0x7829E0-0x782A1C
	// ret (tail jmp 0x48CD50). Purpose: mode head only --
	// TriggerScript(0x4a,0xe8,nullptr) (@0x86A2B0) on this
	// node; when the thread gained no saved callstack,
	// journal 0 and clear params[0x4]; Decrease.
	static void State_7829E0(ScriptThread* t, void*)
	{
		Trace("[master_control_streamed_sound_Emitter] state 0x7829E0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		TriggerMode(node);
		if (!t->HasSavedCallStack())
		{
			node->_86B4B0(0);
			SetParamWord(node, 0x4, 0);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x782B40 (method 0x380 state), 0x782B40-0x782BA0
	// ret (tail jmp 0x48CD50). Purpose: mode 0x380 -- the
	// TriggerScript(0x4a,0xe8) head, then send -36 (nullptr)
	// to the Cache254 params[0x3C] node; journal 0 and clear
	// params[0x4] when no saved callstack was gained between
	// the steps.
	static void State_782B40(ScriptThread* t, void*)
	{
		Trace("[master_control_streamed_sound_Emitter] state 0x782B40\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		TriggerMode(node);
		if (!t->HasSavedCallStack())
		{
			SendScript(Cache254Node3C(), -36, nullptr);
			if (!t->HasSavedCallStack())
			{
				node->_86B4B0(0);
				SetParamWord(node, 0x4, 0);
			}
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x782BB0 (method 0x381 state), 0x782BB0-0x782C10
	// ret (tail jmp 0x48CD50). Purpose: mode 0x381 -- the
	// TriggerScript(0x4a,0xe8) head, then send -37 (nullptr)
	// to the Cache254 params[0x3C] node; journal 0 and clear
	// params[0x4] when no saved callstack was gained between
	// the steps.
	static void State_782BB0(ScriptThread* t, void*)
	{
		Trace("[master_control_streamed_sound_Emitter] state 0x782BB0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		TriggerMode(node);
		if (!t->HasSavedCallStack())
		{
			SendScript(Cache254Node3C(), -37, nullptr);
			if (!t->HasSavedCallStack())
			{
				node->_86B4B0(0);
				SetParamWord(node, 0x4, 0);
			}
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x782E50 (method 0x383 state), 0x782E50-0x782EB0
	// ret (tail jmp 0x48CD50). Purpose: mode 0x383 -- the
	// TriggerScript(0x4a,0xe8) head, then send -39 (nullptr)
	// to the Cache254 params[0x3C] node; journal 0 and clear
	// params[0x4] when no saved callstack was gained between
	// the steps.
	static void State_782E50(ScriptThread* t, void*)
	{
		Trace("[master_control_streamed_sound_Emitter] state 0x782E50\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		TriggerMode(node);
		if (!t->HasSavedCallStack())
		{
			SendScript(Cache254Node3C(), -39, nullptr);
			if (!t->HasSavedCallStack())
			{
				node->_86B4B0(0);
				SetParamWord(node, 0x4, 0);
			}
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x782EC0 (method 0x384 state), 0x782EC0-0x782F19
	// ret (tail jmp 0x48CD50). Purpose: mode 0x384 -- the
	// TriggerScript(0x4a,0xe8) head; journal 0 and clear
	// params[0x4]; then send -40 (nullptr) to the Cache254
	// params[0x3C] node (journal/send order reversed vs the
	// 0x380 family, as native).
	static void State_782EC0(ScriptThread* t, void*)
	{
		Trace("[master_control_streamed_sound_Emitter] state 0x782EC0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		TriggerMode(node);
		if (!t->HasSavedCallStack())
		{
			node->_86B4B0(0);
			SetParamWord(node, 0x4, 0);
			SendScript(Cache254Node3C(), -40, nullptr);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x782A30 (method 0x388 state), 0x782A30-0x782A90
	// ret (tail jmp 0x48CD50). Purpose: mode 0x388 -- the
	// TriggerScript(0x4a,0xe8) head, then send -35 (nullptr)
	// to the Cache254 params[0x3C] node; journal 0 and clear
	// params[0x4] when no saved callstack was gained between
	// the steps.
	static void State_782A30(ScriptThread* t, void*)
	{
		Trace("[master_control_streamed_sound_Emitter] state 0x782A30\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		TriggerMode(node);
		if (!t->HasSavedCallStack())
		{
			SendScript(Cache254Node3C(), -35, nullptr);
			if (!t->HasSavedCallStack())
			{
				node->_86B4B0(0);
				SetParamWord(node, 0x4, 0);
			}
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x782AA0 (method 0x389 state), 0x782AA0-0x782B37
	// ret (tail jmp 0x48CD50). Purpose: mode 0x389 -- the
	// TriggerScript(0x4a,0xe8) head, send -35 (nullptr) to the
	// Cache254 params[0x3C] node, journal 0 and clear
	// params[0x4]; then when Cache params[0x5B0] is set, send
	// -6 {Cache params[0x5B0]} to the same control node.
	static void State_782AA0(ScriptThread* t, void*)
	{
		Trace("[master_control_streamed_sound_Emitter] state 0x782AA0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		TriggerMode(node);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(Cache254Node3C(), -35, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0);
		SetParamWord(node, 0x4, 0);
		const uint32_t word5B0 = ParamWord(CacheScriptNode, 0x5b0);
		if (word5B0 != 0)
		{
			uint32_t buf[1] = { word5B0 };
			SendScript(Cache254Node3C(), -6, buf);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x782F20 (method 0x38a state), 0x782F20-0x782F75
	// ret (tail jmp 0x48CD50). Purpose: mode 0x38a -- the
	// TriggerScript(0x4a,0xe8) head; unless Cache
	// params[0x5B4] is 0 or 0xFA0, send -41 (nullptr) to the
	// Cache254 params[0x3C] node.
	static void State_782F20(ScriptThread* t, void*)
	{
		Trace("[master_control_streamed_sound_Emitter] state 0x782F20\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node)
			return;
		TriggerMode(node);
		if (!t->HasSavedCallStack())
		{
			const uint32_t word5B4 = ParamWord(CacheScriptNode, 0x5b4);
			if (word5B4 != 0xfa0 && word5B4 != 0)
				SendScript(Cache254Node3C(), -41, nullptr);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x782F80 (method 0x38b state), 0x782F80-0x782FC0
	// ret (tail jmp 0x48CD50). Purpose: mode 0x38b -- the
	// TriggerScript(0x4a,0xe8) head, then send -39 (nullptr)
	// to the Cache254 params[0x3C] node when no saved
	// callstack was gained (no journal/clear, unlike 0x383).
	static void State_782F80(ScriptThread* t, void*)
	{
		Trace("[master_control_streamed_sound_Emitter] state 0x782F80\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node)
			return;
		TriggerMode(node);
		if (!t->HasSavedCallStack())
			SendScript(Cache254Node3C(), -39, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x782FD0 (method 0x38c state), 0x782FD0-0x782FE8
	// ret (tail jmp 0x48CD50). Purpose: mode 0x38c -- nothing
	// but the TriggerScript(0x4a,0xe8,nullptr) head on this
	// node, then Decrease.
	static void State_782FD0(ScriptThread* t, void*)
	{
		Trace("[master_control_streamed_sound_Emitter] state 0x782FD0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node)
			return;
		TriggerMode(node);
		t->DecreaseStateMessageCount();
	}

	// Native 0x782FF0 (method 0x38d state), 0x782FF0-0x783045
	// ret (tail jmp 0x48CD50). Purpose: mode 0x38d -- the
	// TriggerScript(0x4a,0xe8) head; unless Cache
	// params[0x5B4] is 0 or 0x3E8, send -42 (nullptr) to the
	// Cache254 params[0x3C] node.
	static void State_782FF0(ScriptThread* t, void*)
	{
		Trace("[master_control_streamed_sound_Emitter] state 0x782FF0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node)
			return;
		TriggerMode(node);
		if (!t->HasSavedCallStack())
		{
			const uint32_t word5B4 = ParamWord(CacheScriptNode, 0x5b4);
			if (word5B4 != 0x3e8 && word5B4 != 0)
				SendScript(Cache254Node3C(), -42, nullptr);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x783050 (method 0x38e state), 0x783050-0x7830A0
	// ret (tail jmp 0x48CD50). Purpose: mode 0x38e -- journal
	// 0 and clear params[0x4]; then, when the Cache254
	// params[0x3C] node's params[0x34] and params[0x38] words
	// differ, fire the TriggerScript(0x4a,0xe8,nullptr) head.
	static void State_783050(ScriptThread* t, void*)
	{
		Trace("[master_control_streamed_sound_Emitter] state 0x783050\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		node->_86B4B0(0);
		SetParamWord(node, 0x4, 0);
		Node* const control = Cache254Node3C();
		if (control && ParamWord(control, 0x34) != ParamWord(control, 0x38))
			TriggerMode(node);
		t->DecreaseStateMessageCount();
	}

	// Native 0x7830B0 (method 0x38f state), 0x7830B0-0x7830D1
	// ret (tail jmp 0x48CD50). Purpose: mode 0x38f -- send
	// -43 (nullptr) to the Cache254 params[0x3C] node, with
	// no TriggerScript head, then Decrease.
	static void State_7830B0(ScriptThread* t, void*)
	{
		Trace("[master_control_streamed_sound_Emitter] state 0x7830B0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node)
			return;
		SendScript(Cache254Node3C(), -43, nullptr);
		t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_streamed_sound_Emitter", "SoundEmitter", false, true);

		//  *(inst+0x60) = 0x782830 at 0x7831A8 in native ctor 0x783160.
		inst->SetField60(&Proc_782830);

		inst->AddMember(0xbd6, nullptr, 0);
		inst->AddMember(0xbd7, nullptr, 0);
		inst->AddMember(0xbd8, nullptr, 0);
		inst->AddMember(0xbd9, nullptr, 0);
		inst->AddMember(0xbda, (char*)"true", 0);
		//	Registrations extracted from native ctor 0x783160
		//	(field_60 0x782830 above): all 17 methods and all
		//	3 locals, in native order.
		inst->AddMethod(0xe4, &Proc_782830, &State_782C20);
		inst->AddMethod(0xe5, &Proc_782830, &State_782CC0);
		inst->AddMethod(0x13a, &Proc_782830, &State_783120);
		inst->AddMethod(0x13c, &Proc_782830, &State_7828B0);
		inst->AddMethod(0x37f, &Proc_782830, &State_7829E0);
		inst->AddMethod(0x380, &Proc_782830, &State_782B40);
		inst->AddMethod(0x381, &Proc_782830, &State_782BB0);
		inst->AddMethod(0x383, &Proc_782830, &State_782E50);
		inst->AddMethod(0x384, &Proc_782830, &State_782EC0);
		inst->AddMethod(0x388, &Proc_782830, &State_782A30);
		inst->AddMethod(0x389, &Proc_782830, &State_782AA0);
		inst->AddMethod(0x38a, &Proc_782830, &State_782F20);
		inst->AddMethod(0x38b, &Proc_782830, &State_782F80);
		inst->AddMethod(0x38c, &Proc_782830, &State_782FD0);
		inst->AddMethod(0x38d, &Proc_782830, &State_782FF0);
		inst->AddMethod(0x38e, &Proc_782830, &State_783050);
		inst->AddMethod(0x38f, &Proc_782830, &State_7830B0);
		inst->AddLocal(&Proc_782830, tEntity);
		inst->AddLocal(&Proc_782830, tEntity);
		inst->AddLocal(&Proc_7830E0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

master_control_streamed_sound_Emitter::Create();
