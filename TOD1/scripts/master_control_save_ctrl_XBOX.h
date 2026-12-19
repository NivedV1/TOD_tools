// master_control_save_ctrl_XBOX script class.
//
// Native ctor 0x77E720 in TOD-GOG.exe (the
// "master_control_save_ctrl_XBOX" string at 0x9C70E8 is pushed at
// 0x77E74B and Scriptbaked ctor 0x48A530 is called at 0x77E752
// with ("master_control_save_ctrl_XBOX" @0x9C70E8, "Node"
// @0x9BDE64, 0, 1)); field_60 is stored at 0x77E76B:
// movl $0x77DA60,0x60(%esi). Then 24 AddMember calls (0x48AF10;
// order/defaults unchanged below), 25 AddMethod calls (0x48A690;
// push order per triple is state, thread, id) and 21 AddLocal
// calls (0x48A700; push order is type, proc). Local types are the
// DataType* globals the ctor loads: [0xA3CEB8]=tINTEGER,
// [0xA3CEC0]=tNUMBER, [0xA3CEC4]=tTRUTH; an immediate 0 is passed
// null.
//
// Registration shape: 25 methods (0x13A, 0x13B, 0x271, 0x39F x4
// with different thread/state pairs, 0x3AE x6, 0x3B1, 0x3B2,
// 0x3B3, 0x3B4, 0x3B5 x6, 0x3B6, 0x3B7). Thread procs: 0x77DA60
// (field_60, locals x1 null; 0x13A/0x13B/0x3B1/0x3B2), 0x77DDB0
// (locals x1 tNUMBER; 0x271/0x39F/0x3B3/0x3B4), 0x77DF70 (locals
// x1 tINTEGER; 0x39F), 0x77DE40 (locals x1 tINTEGER; 0x39F),
// 0x77DB10 (locals x1 null; 0x39F), 0x77DCA0 (locals x1 null;
// 0x3AE/0x3B5), 0x77DBD0 (locals x1 null; 0x3AE/0x3B5/0x3B7),
// 0x77DB70 (locals x1 null; 0x3AE/0x3B5), 0x77DB20 (locals x1
// null; 0x3AE/0x3B5), 0x77E200 (locals x2: tTRUTH, tINTEGER;
// 0x3AE/0x3B5/0x3B6) and 0x77DBC0 (locals x1 null; 0x3AE/0x3B5).
// Local-only procs (installed via StoreMethodInformation):
// 0x77DAE0 (null, via 0x48CE10), 0x77DAF0 (null; no install site
// found in the exe, registered only), 0x77DB00 (null, via both
// wrappers), 0x77DBB0 (null, via 0x48CDF0), 0x77E1D0 (tINTEGER,
// via 0x48CDF0), 0x77E2E0 (tINTEGER x2, via 0x48CDF0) and
// 0x77E4E0 (tTRUTH, tINTEGER; no install site found, registered
// only). The empty stubs 0x77DCB0/0x77DCC0/0x77DCE0 (bare ret)
// and 0x77DCD0 (*arg = 0) carry no imm32 reference in TOD-GOG.exe
// and are not registered, so they are unreachable and omitted as handlers.
//
// Ported below: field_60 Proc_77DA60, all thread/local procs
// above and all 25 method states. StoreMethodInformation
// wrappers verified in GOG: 0x48CE10 forwards with a2=0 and
// 0x48CDF0 with a2=-1 into 0x48CD70; both are modelled with the
// repo StoreMethodInformation convention used by
// master_control_save_ctrl (scriptbaked = Global[254] @0xA3BB9C).
// Decreasing-only tails: the pop-only procs are Decrease-free
// PopFromCallstack (@0x48E470) thunks as in native, and every
// state ends in the DecreaseStateMessageCount (@0x48CD50) tail.
//
// Nothing outstanding in this file (25/25 methods, 21/21
// locals, field_60 ported). Double-check items are listed in the
// final report (unreferenced stubs, TriggerScript buffer words
// modelled zero where native leaves them uninitialised).
#include <cstddef>
#include <cstring>

class master_control_save_ctrl_XBOX : public Scriptbaked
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
	// master_control_save_ctrl).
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
	// direct send, master_control_save_ctrl idiom).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }

	// Purpose: parent node ([node+0x40]) when registered, else
	// null (native dereferences it unchecked for the 0x3A0/0x3A7
	// TriggerGlobalScript and the DBE0 AddScriptProperty).
	static Node* ParentNode(Node* node)
	{
		if (!node)
			return nullptr;
		return IsRegisteredNode(node->m_Parent) ? node->m_Parent : nullptr;
	}

	// Purpose: AddScriptProperty (@869EA0) on a node word with
	// the m_ScriptEntity guard (master_control_save_ctrl
	// AddPropGuarded precedent).
	static void AddPropGuarded(Node* node, const uint32_t prop, const uint32_t value)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(prop, &value);
	}

	// Native 0x77DA60 (field_60; thread handler for methods
	// 0x13A/0x13B/0x3B1/0x3B2, AddLocal x1 null), 0x77DA60-0x77DAC0
	// ret. Purpose: park thread handler for the XBOX save
	// controller: state 0 parks (no stack-size adjustment);
	// states 1/2 gate pop(2) (-1 pops the callstack with no
	// stack-size decrement, 1 returns, else parks); other states
	// pop. Park: state 1, Sleeping set / SleepRealTime clear,
	// scene-time read, deadline -1.
	static void Proc_77DA60(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_XBOX] thread 0x77da60\n");
		const int state = t->CurrentStackState();
		if (state == 1 || state == 2)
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
		t->SetSleepFlags(true, false);
		t->GetSceneTime();
		t->SetSleepUntil(-1);
	}

	// Native pop-only thread/local procs (each is a two-instruction
	// thunk: ecx = thread, jmp PopFromCallstack @0x48E470).
	// Purpose: immediately pop the callstack frame when run;
	// several are installed over another proc by the
	// StoreMethodInformation states below.
	//  Verified faithful: native @0x77dae0 is only the PopFromCallstack tail (mov arg,%ecx; jmp @0x48E470).
	static void Proc_77DAE0(ScriptThread* t) { Trace("[master_control_save_ctrl_XBOX] thread 0x77dae0\n"); t->PopFromCallstack(); }
	//  Verified faithful: native @0x77daf0 is only the PopFromCallstack tail (mov arg,%ecx; jmp @0x48E470).
	static void Proc_77DAF0(ScriptThread* t) { Trace("[master_control_save_ctrl_XBOX] thread 0x77daf0\n"); t->PopFromCallstack(); }
	//  Verified faithful: native @0x77db00 is only the PopFromCallstack tail (mov arg,%ecx; jmp @0x48E470).
	static void Proc_77DB00(ScriptThread* t) { Trace("[master_control_save_ctrl_XBOX] thread 0x77db00\n"); t->PopFromCallstack(); }
	//  Verified faithful: native @0x77db10 is only the PopFromCallstack tail (mov arg,%ecx; jmp @0x48E470).
	static void Proc_77DB10(ScriptThread* t) { Trace("[master_control_save_ctrl_XBOX] thread 0x77db10\n"); t->PopFromCallstack(); }
	//  Verified faithful: native @0x77db20 is only the PopFromCallstack tail (mov arg,%ecx; jmp @0x48E470).
	static void Proc_77DB20(ScriptThread* t) { Trace("[master_control_save_ctrl_XBOX] thread 0x77db20\n"); t->PopFromCallstack(); }
	//  Verified faithful: native @0x77db70 is only the PopFromCallstack tail (mov arg,%ecx; jmp @0x48E470).
	static void Proc_77DB70(ScriptThread* t) { Trace("[master_control_save_ctrl_XBOX] thread 0x77db70\n"); t->PopFromCallstack(); }
	//  Verified faithful: native @0x77dbb0 is only the PopFromCallstack tail (mov arg,%ecx; jmp @0x48E470).
	static void Proc_77DBB0(ScriptThread* t) { Trace("[master_control_save_ctrl_XBOX] thread 0x77dbb0\n"); t->PopFromCallstack(); }
	//  Verified faithful: native @0x77dbc0 is only the PopFromCallstack tail (mov arg,%ecx; jmp @0x48E470).
	static void Proc_77DBC0(ScriptThread* t) { Trace("[master_control_save_ctrl_XBOX] thread 0x77dbc0\n"); t->PopFromCallstack(); }
	//  Verified faithful: native @0x77dbd0 is only the PopFromCallstack tail (mov arg,%ecx; jmp @0x48E470).
	static void Proc_77DBD0(ScriptThread* t) { Trace("[master_control_save_ctrl_XBOX] thread 0x77dbd0\n"); t->PopFromCallstack(); }
	//  Verified faithful: native @0x77dca0 is only the PopFromCallstack tail (mov arg,%ecx; jmp @0x48E470).
	static void Proc_77DCA0(ScriptThread* t) { Trace("[master_control_save_ctrl_XBOX] thread 0x77dca0\n"); t->PopFromCallstack(); }

	// Native 0x77DDB0 / 0x77DE40 / 0x77DF70 / 0x77E1D0 (thread or
	// local procs, AddLocal x1 each). Purpose: one-word frame
	// teardown: state 0 AdjustStackSize(1) (@0x48E6A0), then
	// StackSize -= 1 and PopFromCallstack (@0x48E470 tail jmp)
	// in every state.
	static void Proc_77DDB0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_XBOX] thread 0x77ddb0\n");
		if (t->CurrentStackState() == 0)
			t->AdjustStackSize(1);
		t->DecrementStackSize();
		t->PopFromCallstack();
	}
	static void Proc_77DE40(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_XBOX] thread 0x77de40\n");
		if (t->CurrentStackState() == 0)
			t->AdjustStackSize(1);
		t->DecrementStackSize();
		t->PopFromCallstack();
	}
	static void Proc_77DF70(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_XBOX] thread 0x77df70\n");
		if (t->CurrentStackState() == 0)
			t->AdjustStackSize(1);
		t->DecrementStackSize();
		t->PopFromCallstack();
	}
	static void Proc_77E1D0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_XBOX] thread 0x77e1d0\n");
		if (t->CurrentStackState() == 0)
			t->AdjustStackSize(1);
		t->DecrementStackSize();
		t->PopFromCallstack();
	}

	// Native 0x77E200 / 0x77E2E0 / 0x77E4E0 (thread or local
	// procs, AddLocal x2 each). Purpose: two-word frame
	// teardown: state 0 AdjustStackSize(2) (@0x48E6A0), then
	// StackSize -= 2 (addw $-2 on [thread+0x34]) and
	// PopFromCallstack (@0x48E470 tail jmp) in every state.
	static void Proc_77E200(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_XBOX] thread 0x77e200\n");
		if (t->CurrentStackState() == 0)
			t->AdjustStackSize(2);
		t->DecrementStackSize();
		t->DecrementStackSize();
		t->PopFromCallstack();
	}
	static void Proc_77E2E0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_XBOX] thread 0x77e2e0\n");
		if (t->CurrentStackState() == 0)
			t->AdjustStackSize(2);
		t->DecrementStackSize();
		t->DecrementStackSize();
		t->PopFromCallstack();
	}
	static void Proc_77E4E0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_XBOX] thread 0x77e4e0\n");
		if (t->CurrentStackState() == 0)
			t->AdjustStackSize(2);
		t->DecrementStackSize();
		t->DecrementStackSize();
		t->PopFromCallstack();
	}

	// Native 0x77DCF0 (method id 0x13A, thread Proc_77DA60).
	// Purpose: empty state; DecreaseStateMessageCount tail only
	// (native is a bare jmp @0x48CD50).
	static void State_77DCF0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77dcf0\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77DD00 (method id 0x13B, thread Proc_77DA60).
	// Purpose: install Proc_77DAE0 over Proc_77DA60 via
	// StoreMethodInformation @0x48CE10 (a2=0; CurrentScriptNode,
	// Global[254]); Decrease tail jmp.
	static void State_77DD00(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77dd00\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (t)
			t->StoreMethodInformation(&Proc_77DA60, 0, &Proc_77DAE0, node,
			                          (Scriptbaked*)GlobalScriptsArray[254]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77E510 (method id 0x271, thread Proc_77DDB0).
	// Purpose: install Proc_77DE40 over Proc_77DDB0 via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[254]); Decrease tail jmp.
	static void State_77E510(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77e510\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (t)
			t->StoreMethodInformation(&Proc_77DDB0, -1, &Proc_77DE40, node,
			                          (Scriptbaked*)GlobalScriptsArray[254]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77DFA0 (method id 0x39F, thread Proc_77DF70).
	// Purpose: XBOX save-entry sequence on the Cache nodes:
	// send -45 (null) to Cache254 params+0x3C, AddScriptProperty
	// 0x12={0} on Cache254 params+0x4C, TriggerGlobalScript
	// (0x3A0) on the current node's parent, send -7 ({1}) to
	// Cache params+0x264; when params+0x30 is one of
	// 0x1D/5/3/2/6/0x20, install Proc_77DDB0 over Proc_77DF70 via
	// StoreMethodInformation @0x48CDF0 (a2=-1, Global[254]) and
	// (still unsaved) continue with send -13 (null) to Cache
	// params+0x25C, send -46 (null) to Cache254 params+0x3C and
	// the same install again. Every step bails to the Decrease
	// call tail when the thread gains a saved callstack.
	static void State_77DFA0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77dfa0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		auto bail = [&]() { return t && t->HasSavedCallStack(); };
		auto decrease = [&]() { if (t) t->DecreaseStateMessageCount(); };
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -45, nullptr);
		if (bail())
		{
			decrease();
			return;
		}
		AddPropGuarded(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4c), 0x12, 0);
		if (Node* const parent = ParentNode(node))
			parent->TriggerGlobalScript(0x3a0, nullptr);
		if (bail())
		{
			decrease();
			return;
		}
		{
			uint32_t buf[1] = { 1 };
			SendScript(ParamNode(CacheScriptNode, 0x264), -7, buf);
		}
		if (bail())
		{
			decrease();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		if (bail())
		{
			decrease();
			return;
		}
		const uint32_t kind = ParamWord(node, 0x30);
		if (kind == 0x1d || kind == 5 || kind == 3 || kind == 2 || kind == 6 || kind == 0x20)
		{
			if (t)
				t->StoreMethodInformation(&Proc_77DF70, -1, &Proc_77DDB0, node,
				                          (Scriptbaked*)GlobalScriptsArray[254]);
			if (bail())
			{
				decrease();
				return;
			}
		}
		SendScript(ParamNode(CacheScriptNode, 0x25c), -13, nullptr);
		if (bail())
		{
			decrease();
			return;
		}
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -46, nullptr);
		if (bail())
		{
			decrease();
			return;
		}
		if (t)
			t->StoreMethodInformation(&Proc_77DF70, -1, &Proc_77DDB0, node,
			                          (Scriptbaked*)GlobalScriptsArray[254]);
		decrease();
	}

	// Native 0x77DE70 (method id 0x39F, thread Proc_77DE40).
	// Purpose: same XBOX save-entry sequence as State_77DFA0 in
	// native order: send -45 (null) to Cache254 params+0x3C,
	// TriggerGlobalScript(0x3A0) on the current node's parent,
	// AddScriptProperty 0x12={0} on Cache254 params+0x4C, send
	// -7 ({1}) to Cache params+0x264, send -13 (null) to Cache
	// params+0x25C, then install Proc_77DDB0 over Proc_77DE40
	// via StoreMethodInformation @0x48CDF0 (a2=-1, Global[254]).
	// Every step bails to the Decrease call tail when the thread
	// gains a saved callstack.
	static void State_77DE70(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77de70\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		auto bail = [&]() { return t && t->HasSavedCallStack(); };
		auto decrease = [&]() { if (t) t->DecreaseStateMessageCount(); };
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -45, nullptr);
		if (bail())
		{
			decrease();
			return;
		}
		if (Node* const parent = ParentNode(node))
			parent->TriggerGlobalScript(0x3a0, nullptr);
		if (bail())
		{
			decrease();
			return;
		}
		AddPropGuarded(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4c), 0x12, 0);
		{
			uint32_t buf[1] = { 1 };
			SendScript(ParamNode(CacheScriptNode, 0x264), -7, buf);
		}
		if (bail())
		{
			decrease();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		if (bail())
		{
			decrease();
			return;
		}
		SendScript(ParamNode(CacheScriptNode, 0x25c), -13, nullptr);
		if (bail())
		{
			decrease();
			return;
		}
		if (t)
			t->StoreMethodInformation(&Proc_77DE40, -1, &Proc_77DDB0, node,
			                          (Scriptbaked*)GlobalScriptsArray[254]);
		decrease();
	}

	// Native 0x77DDE0 (method id 0x39F, thread Proc_77DDB0).
	// Purpose: reinstall Proc_77DDB0 over itself via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[254]); Decrease tail jmp.
	static void State_77DDE0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77dde0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (t)
			t->StoreMethodInformation(&Proc_77DDB0, -1, &Proc_77DDB0, node,
			                          (Scriptbaked*)GlobalScriptsArray[254]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77E110 (method id 0x39F, thread Proc_77DB10).
	// Purpose: partial XBOX save-entry sequence: AddScriptProperty
	// 0x12={0} on Cache254 params+0x4C, TriggerGlobalScript
	// (0x3A0) on the current node's parent, send -7 ({1}) to
	// Cache params+0x264; journal 0xA on the current node, set
	// params+0x30=0x1D and install Proc_77DDB0 over Proc_77DB10
	// via StoreMethodInformation @0x48CDF0 (a2=-1, Global[254]).
	// Bails to the Decrease call tail when the thread gains a
	// saved callstack after the TriggerGlobalScript, the send
	// or the CurrentScriptNode restore.
	static void State_77E110(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77e110\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		auto bail = [&]() { return t && t->HasSavedCallStack(); };
		auto decrease = [&]() { if (t) t->DecreaseStateMessageCount(); };
		AddPropGuarded(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4c), 0x12, 0);
		if (Node* const parent = ParentNode(node))
			parent->TriggerGlobalScript(0x3a0, nullptr);
		if (bail())
		{
			decrease();
			return;
		}
		{
			uint32_t buf[1] = { 1 };
			SendScript(ParamNode(CacheScriptNode, 0x264), -7, buf);
		}
		if (bail())
		{
			decrease();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		if (bail())
		{
			decrease();
			return;
		}
		if (node)
			node->_86B4B0(0xa);
		SetParamWord(node, 0x30, 0x1d);
		if (t)
			t->StoreMethodInformation(&Proc_77DB10, -1, &Proc_77DDB0, node,
			                          (Scriptbaked*)GlobalScriptsArray[254]);
		decrease();
	}

	// Native 0x77E420 (method id 0x3AE, thread Proc_77DCA0).
	// Purpose: install Proc_77E200 over Proc_77DCA0 via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[254]); Decrease tail jmp.
	static void State_77E420(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77e420\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (t)
			t->StoreMethodInformation(&Proc_77DCA0, -1, &Proc_77E200, node,
			                          (Scriptbaked*)GlobalScriptsArray[254]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77DC30 (method id 0x3AE, thread Proc_77DBD0).
	// Purpose: when params+0x30 == 6, install Proc_77DB20 over
	// Proc_77DBD0 via StoreMethodInformation @0x48CDF0 (a2=-1);
	// otherwise (including params+0x30 == 0x24) install
	// Proc_77DB00 via @0x48CE10 (a2=0). CurrentScriptNode,
	// Global[254]; Decrease tail jmp in both branches.
	static void State_77DC30(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77dc30\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x30) == 6)
		{
			if (t)
				t->StoreMethodInformation(&Proc_77DBD0, -1, &Proc_77DB20, node,
				                          (Scriptbaked*)GlobalScriptsArray[254]);
		}
		else if (t)
		{
			t->StoreMethodInformation(&Proc_77DBD0, 0, &Proc_77DB00, node,
			                          (Scriptbaked*)GlobalScriptsArray[254]);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77DB80 (method id 0x3AE, thread Proc_77DB70).
	// Purpose: install Proc_77DB20 over Proc_77DB70 via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[254]); Decrease tail jmp.
	static void State_77DB80(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77db80\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (t)
			t->StoreMethodInformation(&Proc_77DB70, -1, &Proc_77DB20, node,
			                          (Scriptbaked*)GlobalScriptsArray[254]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77DB30 (method id 0x3AE, thread Proc_77DB20).
	// Purpose: journal 0xA on the current node, set
	// params+0x30=0x1D and install Proc_77DB00 over Proc_77DB20
	// via StoreMethodInformation @0x48CE10 (a2=0; Global[254]);
	// Decrease tail jmp.
	static void State_77DB30(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77db30\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xa);
		SetParamWord(node, 0x30, 0x1d);
		if (t)
			t->StoreMethodInformation(&Proc_77DB20, 0, &Proc_77DB00, node,
			                          (Scriptbaked*)GlobalScriptsArray[254]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77E230 (method id 0x3AE, thread Proc_77E200).
	// Purpose: install Proc_77DB00 over Proc_77E200 via
	// StoreMethodInformation @0x48CE10 (a2=0; CurrentScriptNode,
	// Global[254]); Decrease tail jmp.
	static void State_77E230(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77e230\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (t)
			t->StoreMethodInformation(&Proc_77E200, 0, &Proc_77DB00, node,
			                          (Scriptbaked*)GlobalScriptsArray[254]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77E2B0 (method id 0x3AE, thread Proc_77DBC0).
	// Purpose: install Proc_77E200 over Proc_77DBC0 via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[254]); Decrease tail jmp.
	static void State_77E2B0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77e2b0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (t)
			t->StoreMethodInformation(&Proc_77DBC0, -1, &Proc_77E200, node,
			                          (Scriptbaked*)GlobalScriptsArray[254]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77DAD0 (method id 0x3B1, thread Proc_77DA60).
	// Purpose: empty state; DecreaseStateMessageCount tail only
	// (native is a bare jmp @0x48CD50).
	static void State_77DAD0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77dad0\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77DD30 (method id 0x3B2, thread Proc_77DA60).
	// Purpose: empty state; DecreaseStateMessageCount tail only
	// (native is a bare jmp @0x48CD50).
	static void State_77DD30(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77dd30\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77E540 (method id 0x3B3, thread Proc_77DDB0).
	// Purpose: install Proc_77DF70 over Proc_77DDB0 via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[254]); Decrease tail jmp.
	static void State_77E540(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77e540\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (t)
			t->StoreMethodInformation(&Proc_77DDB0, -1, &Proc_77DF70, node,
			                          (Scriptbaked*)GlobalScriptsArray[254]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77DE10 (method id 0x3B4, thread Proc_77DDB0).
	// Purpose: install Proc_77DB10 over Proc_77DDB0 via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[254]); Decrease tail jmp.
	static void State_77DE10(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77de10\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (t)
			t->StoreMethodInformation(&Proc_77DDB0, -1, &Proc_77DB10, node,
			                          (Scriptbaked*)GlobalScriptsArray[254]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77E450 (method id 0x3B5, thread Proc_77DCA0).
	// Purpose: when *args == 1, probe the params+0xC node with
	// TriggerScript(0x48,0x10A,{0,params+0x14,params+0x10})
	// (native buf[0] is uninitialised stack, modelled 0 here and
	// unread afterwards), bail to the Decrease call tail on a
	// gained saved callstack, then TriggerGlobalScript(0x3A7)
	// on the current node's parent (bail again); finally install
	// Proc_77E200 over Proc_77DCA0 via StoreMethodInformation
	// @0x48CDF0 (a2=-1, Global[254]) in all remaining paths.
	static void State_77E450(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77e450\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ArgWord(args) == 1)
		{
			uint32_t buf[3] = { 0, ParamWord(node, 0x14), ParamWord(node, 0x10) };
			if (Node* const target = ParamNode(node, 0xc))
				target->TriggerScript(0x48, 0x10a, (const uint8_t*)buf);
			if (t && t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
			if (Node* const parent = ParentNode(node))
				parent->TriggerGlobalScript(0x3a7, nullptr);
			if (t && t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
		}
		if (t)
			t->StoreMethodInformation(&Proc_77DCA0, -1, &Proc_77E200, node,
			                          (Scriptbaked*)GlobalScriptsArray[254]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77E310 (method id 0x3B5, thread Proc_77DBD0).
	// Purpose: dispatch on params+0x30 and *args over
	// Proc_77DBD0: kinds 3/2/0x20 install Proc_77DB20 via
	// @0x48CDF0 (a2=-1) when *args==1 else Proc_77DB00 via
	// @0x48CE10 (a2=0); kind 6 always installs Proc_77DB20 via
	// @0x48CDF0 (native branches straight to the CDF0 sequence,
	// skipping the *args test); kinds 0x17/0x1A/0x1B/9 install
	// Proc_77DBB0 via @0x48CDF0 when *args==1 else Proc_77DB00
	// via @0x48CE10; kinds 0x12/0xC install Proc_77E200 via
	// @0x48CDF0 when *args==1 else Proc_77DB00 via @0x48CE10;
	// kinds 0x15/0x19/0xF/0x24 install Proc_77DB00 via @0x48CE10;
	// any other kind only Decreases. CurrentScriptNode,
	// Global[254]; Decrease tail jmp in every branch.
	static void State_77E310(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77e310\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t kind = ParamWord(node, 0x30);
		const bool argIsOne = ArgWord(args) == 1;
		auto installCdf0 = [&](void (*nw)(ScriptThread*)) {
			if (t)
				t->StoreMethodInformation(&Proc_77DBD0, -1, nw, node,
				                          (Scriptbaked*)GlobalScriptsArray[254]);
		};
		auto installCe10_00 = [&]() {
			if (t)
				t->StoreMethodInformation(&Proc_77DBD0, 0, &Proc_77DB00, node,
				                          (Scriptbaked*)GlobalScriptsArray[254]);
		};
		if (kind == 3 || kind == 2 || kind == 0x20)
		{
			if (argIsOne)
				installCdf0(&Proc_77DB20);
			else
				installCe10_00();
		}
		else if (kind == 6)
		{
			// Native @0x77E3E2 jumps directly to the CDF0 push
			// sequence @0x77E33D, bypassing the *args == 1 test.
			installCdf0(&Proc_77DB20);
		}
		else if (kind == 0x17 || kind == 0x1a || kind == 0x1b || kind == 9)
		{
			if (argIsOne)
				installCdf0(&Proc_77DBB0);
			else
				installCe10_00();
		}
		else if (kind == 0x12 || kind == 0xc)
		{
			if (argIsOne)
				installCdf0(&Proc_77E200);
			else
				installCe10_00();
		}
		else if (kind == 0x15 || kind == 0x19 || kind == 0xf || kind == 0x24)
		{
			installCe10_00();
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77E570 (method id 0x3B5, thread Proc_77DB70).
	// Purpose: when *args == 1 install Proc_77E1D0 over
	// Proc_77DB70 via StoreMethodInformation @0x48CDF0 (a2=-1),
	// else install Proc_77DB20; CurrentScriptNode, Global[254];
	// Decrease tail jmp.
	static void State_77E570(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77e570\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (t)
		{
			if (ArgWord(args) == 1)
				t->StoreMethodInformation(&Proc_77DB70, -1, &Proc_77E1D0, node,
				                          (Scriptbaked*)GlobalScriptsArray[254]);
			else
				t->StoreMethodInformation(&Proc_77DB70, -1, &Proc_77DB20, node,
				                          (Scriptbaked*)GlobalScriptsArray[254]);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77DD40 (method id 0x3B5, thread Proc_77DB20).
	// Purpose: when params+0x64 == 0, journal 0x2, set
	// params+0x10 = *args-1 and install Proc_77DB70 over
	// Proc_77DB20 via @0x48CDF0 (a2=-1); otherwise journal 0xA,
	// set params+0x30=6 and install Proc_77DBD0 the same way.
	// CurrentScriptNode, Global[254]; Decrease tail jmp.
	static void State_77DD40(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77dd40\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x64) == 0)
		{
			if (node)
				node->_86B4B0(2);
			SetParamWord(node, 0x10, ArgWord(args) - 1);
			if (t)
				t->StoreMethodInformation(&Proc_77DB20, -1, &Proc_77DB70, node,
				                          (Scriptbaked*)GlobalScriptsArray[254]);
		}
		else
		{
			if (node)
				node->_86B4B0(0xa);
			SetParamWord(node, 0x30, 6);
			if (t)
				t->StoreMethodInformation(&Proc_77DB20, -1, &Proc_77DBD0, node,
				                          (Scriptbaked*)GlobalScriptsArray[254]);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77E5D0 (method id 0x3B5, thread Proc_77E200).
	// Purpose: journal 0x2, set params+0x10 = *args-1 and probe
	// the params+0xC node with
	// TriggerScript(0x4A,0x10C,{0,params+0x14,*args-1})
	// (word 0 is uninitialised stack in native, modelled 0).
	// On a nonzero result word, install Proc_77DBC0 over
	// Proc_77E200 via @0x48CDF0 (a2=-1). Otherwise probe again
	// with TriggerScript(0x51,0x113,{0,params+0x14,*args-1})
	// on the same node: when the result word is below
	// params+0x18<<10 (signed), journal 0xA, set
	// params+0x30=0xF and install Proc_77DBD0; when it is not
	// and params+0x4C == 0, install Proc_77E2E0; when it is not
	// and params+0x4C != 0, journal 0xA, set params+0x30=0xF and
	// install Proc_77DBD0. CurrentScriptNode, Global[254];
	// Decrease call tail.
	static void State_77E5D0(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77e5d0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t decArg = ArgWord(args) - 1;
		if (node)
			node->_86B4B0(2);
		SetParamWord(node, 0x10, decArg);
		// Native writes params+0x14 to the buffer word +4 and
		// *args-1 to word +8 (@0x77E5FB / @0x77E607), then
		// re-stores params+0x14 for the second probe (@0x77E633).
		uint32_t buf[3] = { 0, ParamWord(node, 0x14), decArg };
		if (Node* const target = ParamNode(node, 0xc))
			target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
		if (buf[0] != 0)
		{
			if (t)
				t->StoreMethodInformation(&Proc_77E200, -1, &Proc_77DBC0, node,
				                          (Scriptbaked*)GlobalScriptsArray[254]);
		}
		else
		{
			buf[0] = 0;
			buf[1] = ParamWord(node, 0x14);
			if (Node* const target = ParamNode(node, 0xc))
				target->TriggerScript(0x51, 0x113, (const uint8_t*)buf);
			const int32_t result = (int32_t)buf[0];
			const int32_t limit = (int32_t)(ParamWord(node, 0x18) << 10);
			if (result < limit)
			{
				if (node)
					node->_86B4B0(0xa);
				SetParamWord(node, 0x30, 0xf);
				if (t)
					t->StoreMethodInformation(&Proc_77E200, -1, &Proc_77DBD0, node,
					                          (Scriptbaked*)GlobalScriptsArray[254]);
			}
			else if (ParamWord(node, 0x4c) == 0)
			{
				if (t)
					t->StoreMethodInformation(&Proc_77E200, -1, &Proc_77E2E0, node,
					                          (Scriptbaked*)GlobalScriptsArray[254]);
			}
			else
			{
				if (node)
					node->_86B4B0(0xa);
				SetParamWord(node, 0x30, 0xf);
				if (t)
					t->StoreMethodInformation(&Proc_77E200, -1, &Proc_77DBD0, node,
					                          (Scriptbaked*)GlobalScriptsArray[254]);
			}
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77E6C0 (method id 0x3B5, thread Proc_77DBC0).
	// Purpose: when *args == 1 install Proc_77E2E0 over
	// Proc_77DBC0 via StoreMethodInformation @0x48CDF0 (a2=-1),
	// else install Proc_77E200; CurrentScriptNode, Global[254];
	// Decrease tail jmp.
	static void State_77E6C0(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77e6c0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (t)
		{
			if (ArgWord(args) == 1)
				t->StoreMethodInformation(&Proc_77DBC0, -1, &Proc_77E2E0, node,
				                          (Scriptbaked*)GlobalScriptsArray[254]);
			else
				t->StoreMethodInformation(&Proc_77DBC0, -1, &Proc_77E200, node,
				                          (Scriptbaked*)GlobalScriptsArray[254]);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77E260 (method id 0x3B6, thread Proc_77E200).
	// Purpose: journal 0x2, set params+0x10 = *args-1 and install
	// Proc_77DCA0 over Proc_77E200 via StoreMethodInformation
	// @0x48CDF0 (a2=-1; CurrentScriptNode, Global[254]);
	// Decrease tail jmp.
	static void State_77E260(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77e260\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(2);
		SetParamWord(node, 0x10, ArgWord(args) - 1);
		if (t)
			t->StoreMethodInformation(&Proc_77E200, -1, &Proc_77DCA0, node,
			                          (Scriptbaked*)GlobalScriptsArray[254]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77DBE0 (method id 0x3B7, thread Proc_77DBD0).
	// Purpose: AddScriptProperty(1, {0.0f}) on the current
	// node's parent (@869EA0, float-zero buffer), then install
	// Proc_77DB00 over Proc_77DBD0 via StoreMethodInformation
	// @0x48CE10 (a2=0; CurrentScriptNode, Global[254]);
	// Decrease call tail.
	static void State_77DBE0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_XBOX] state 0x77dbe0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		AddPropGuarded(ParentNode(node), 1, 0);
		if (t)
			t->StoreMethodInformation(&Proc_77DBD0, 0, &Proc_77DB00, node,
			                          (Scriptbaked*)GlobalScriptsArray[254]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_save_ctrl_XBOX", "Node", false, true);

		//  *(inst+0x60) = 0x77DA60 at 0x77E76B in native ctor 0x77E720.
		inst->SetField60(&Proc_77DA60);

		inst->AddMember(0xbf0, (char*)"false", 0);
		inst->AddMember(0xb62, nullptr, 0);
		inst->AddMember(0xbf1, (char*)"0", 0);
		inst->AddMember(0xb61, (char*)"8", 0);
		inst->AddMember(0xbf2, (char*)"500", 0);
		inst->AddMember(0xbf3, (char*)"320", 0);
		inst->AddMember(0x81c, nullptr, 0);
		inst->AddMember(0x7fe, nullptr, 0);
		inst->AddMember(0x8d5, nullptr, 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0xbf4, nullptr, 0);
		inst->AddMember(0xbf5, (char*)"1", 0);
		inst->AddMember(0xbf6, (char*)"88", 0);
		inst->AddMember(0xbf7, (char*)"82", 0);
		inst->AddMember(0xbf8, (char*)"186", 0);
		inst->AddMember(0xbf9, (char*)"121", 0);
		inst->AddMember(0xbfa, nullptr, 0);
		inst->AddMember(0xbfb, (char*)"false", 0);
		inst->AddMember(0xbfc, (char*)"-1", 0);
		inst->AddMember(0xbfd, nullptr, 0);
		inst->AddMember(0xbfe, nullptr, 0);
		inst->AddMember(0xbff, nullptr, 0);
		inst->AddMember(0x8d9, nullptr, 0);
		inst->AddMember(0xc00, nullptr, 0);
		//	Registrations from native ctor 0x77E720 (25 methods,
		//	21 locals in native order; field_60 0x77DA60 above).
		inst->AddMethod(0x13a, &Proc_77DA60, &State_77DCF0);
		inst->AddMethod(0x13b, &Proc_77DA60, &State_77DD00);
		inst->AddMethod(0x271, &Proc_77DDB0, &State_77E510);
		inst->AddMethod(0x39f, &Proc_77DF70, &State_77DFA0);
		inst->AddMethod(0x39f, &Proc_77DE40, &State_77DE70);
		inst->AddMethod(0x39f, &Proc_77DDB0, &State_77DDE0);
		inst->AddMethod(0x39f, &Proc_77DB10, &State_77E110);
		inst->AddMethod(0x3ae, &Proc_77DCA0, &State_77E420);
		inst->AddMethod(0x3ae, &Proc_77DBD0, &State_77DC30);
		inst->AddMethod(0x3ae, &Proc_77DB70, &State_77DB80);
		inst->AddMethod(0x3ae, &Proc_77DB20, &State_77DB30);
		inst->AddMethod(0x3ae, &Proc_77E200, &State_77E230);
		inst->AddMethod(0x3ae, &Proc_77DBC0, &State_77E2B0);
		inst->AddMethod(0x3b1, &Proc_77DA60, &State_77DAD0);
		inst->AddMethod(0x3b2, &Proc_77DA60, &State_77DD30);
		inst->AddMethod(0x3b3, &Proc_77DDB0, &State_77E540);
		inst->AddMethod(0x3b4, &Proc_77DDB0, &State_77DE10);
		inst->AddMethod(0x3b5, &Proc_77DCA0, &State_77E450);
		inst->AddMethod(0x3b5, &Proc_77DBD0, &State_77E310);
		inst->AddMethod(0x3b5, &Proc_77DB70, &State_77E570);
		inst->AddMethod(0x3b5, &Proc_77DB20, &State_77DD40);
		inst->AddMethod(0x3b5, &Proc_77E200, &State_77E5D0);
		inst->AddMethod(0x3b5, &Proc_77DBC0, &State_77E6C0);
		inst->AddMethod(0x3b6, &Proc_77E200, &State_77E260);
		inst->AddMethod(0x3b7, &Proc_77DBD0, &State_77DBE0);

		inst->AddLocal(&Proc_77DA60, nullptr);
		inst->AddLocal(&Proc_77DAE0, nullptr);
		inst->AddLocal(&Proc_77DDB0, tNUMBER);
		inst->AddLocal(&Proc_77DAF0, nullptr);
		inst->AddLocal(&Proc_77DB00, nullptr);
		inst->AddLocal(&Proc_77DE40, tINTEGER);
		inst->AddLocal(&Proc_77DF70, tINTEGER);
		inst->AddLocal(&Proc_77DB10, nullptr);
		inst->AddLocal(&Proc_77DB20, nullptr);
		inst->AddLocal(&Proc_77DB70, nullptr);
		inst->AddLocal(&Proc_77E1D0, tINTEGER);
		inst->AddLocal(&Proc_77DBB0, nullptr);
		inst->AddLocal(&Proc_77E200, tTRUTH);
		inst->AddLocal(&Proc_77E200, tINTEGER);
		inst->AddLocal(&Proc_77DBC0, nullptr);
		inst->AddLocal(&Proc_77E2E0, tINTEGER);
		inst->AddLocal(&Proc_77E2E0, tINTEGER);
		inst->AddLocal(&Proc_77DBD0, nullptr);
		inst->AddLocal(&Proc_77DCA0, nullptr);
		inst->AddLocal(&Proc_77E4E0, tTRUTH);
		inst->AddLocal(&Proc_77E4E0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

master_control_save_ctrl_XBOX::Create();
