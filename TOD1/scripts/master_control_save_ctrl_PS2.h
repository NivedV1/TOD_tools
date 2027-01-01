// master_control_save_ctrl_PS2 script class.
//
// Native ctor 0x77D3A0 in TOD-GOG.exe (the
// "master_control_save_ctrl_PS2" string at 0x9C70B4 is pushed at
// 0x77D3CB and Scriptbaked ctor 0x48A530 is called at 0x77D3D2 with
// ("master_control_save_ctrl_PS2" @0x9C70B4, "Node" @0x9BDE64, 0, 1));
// field_60 is stored at 0x77D3E8: movl $0x77C190,0x60(%esi). Then 25
// AddMember calls (0x48AF10; order/defaults unchanged below), 28
// AddMethod calls (0x48A690; push order per triple is state, thread,
// id) and 34 AddLocal calls (0x48A700; push order is type, proc).
// Local types are the DataType* globals the ctor loads:
// [0xA3CEB8]=tINTEGER, [0xA3CEC4]=tTRUTH; an immediate 0 is passed
// null.
//
// Registration shape: 28 methods (ids 0x13A, 0x13B, 0x271, 0x39F x4,
// 0x3AE x7, 0x3B1, 0x3B2, 0x3B3, 0x3B4, 0x3B5 x7, 0x3B6, 0x3B7, 0x3B9).
// Thread procs: 0x77C190 (field_60; locals x0 null; methods
// 0x13A/0x13B/0x3B1/0x3B2), 0x77C240/0x77C2A0/0x77C2B0/0x77C2C0
// (all locals null; immediate PopFromCallstack threads), 0x77C590
// (locals x1 tINTEGER), 0x77C6C0 (x1 tINTEGER), 0x77C860 (x1
// tTRUTH), 0x77C8D0 (x1 tINTEGER), 0x77C930 (x2 tINTEGER), 0x77C9A0
// (x4: tTRUTH x2, tINTEGER x2), 0x77CA10 (x1 tINTEGER) and 0x77CC90
// (x1 tINTEGER) -- the last group are AdjustStackSize(state0) /
// decrement-stack-size / PopFromCallstack threads. Local-only procs
// (null unless noted): 0x77C3B0 (chain proc installed by
// State_77C560), 0x77C280, 0x77C290, 0x77C970 (x1 tINTEGER),
// 0x77CAC0 (x2: tINTEGER, tTRUTH), 0x77CB20 (x3 tINTEGER),
// 0x77CCF0 (x1 tTRUTH), 0x77CD20 (x4: tTRUTH, tINTEGER x3), 0x77C320,
// 0x77C330, 0x77C340 (all PopFromCallstack threads).
//
// StoreMethodInformation wrappers verified in GOG: 0x48CE10 forwards
// with a2=0 and 0x48CDF0 with a2=-1 into 0x48CD70; both are modelled
// with the repo StoreMethodInformation decreasing-only convention
// used by master_control_save_ctrl. The baked Scriptbaked argument
// in every store below is GlobalScriptsArray[164] ([0xA3BA34]).
//
// Nothing outstanding in this file (28/28 methods, 34/34
// locals, field_60 0x77C190 ported above). Four unregistered stub
// rets sit between Proc_77C340 and State_77C390 (0x77C350 stores 0
// through its arg, 0x77C360/0x77C370/0x77C380 are bare rets); they
// have no AddMethod/AddLocal xref in this ctor, so they are unreachable
// in the shipped scripts and are omitted here.
#include <cstddef>
#include <cstdint>
#include <cstring>

class master_control_save_ctrl_PS2 : public Scriptbaked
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
	static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }

	// Purpose: native 0x869E60 thunk sender (node script _48A7E0
	// direct send, master_control idiom).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	// Purpose: native 0x869EA0 AddScriptProperty thunk storing one
	// dword property on a node, with null guards (realtime_input
	// AddProp_869EA0 precedent).
	static void AddProp869EA0(Node* node, const uint32_t propertyIndex, const uint32_t value)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptPropertyWord(propertyIndex, (const uint32_t)value);
	}

	// Purpose: parent node of a node (native [node+0x40] word,
	// m_Parent), or null when unusable; receiver of the
	// TriggerGlobalScript(0x3A0)/AddScriptProperty calls below.
	static Node* ParentNode(Node* node)
	{
		if (!node || !IsRegisteredNode(node))
			return nullptr;
		Node* const parent = node->m_Parent;
		return IsRegisteredNode(parent) ? parent : nullptr;
	}

	// Purpose: tBuiltin SetSessionVariableTruth (@0x4853B0) setting
	// "session_no_autosave" (@0x9C150C) to false (all PS2 call sites
	// pass the zero word).
	static void SetSessionNoAutosaveFalse()
	{
		int args[2] = { (int)(uintptr_t)"session_no_autosave", 0 };
		if (tBuiltin)
			tBuiltin->SetSessionVariableTruth(args);
	}

	// Purpose: shared body of the AdjustStackSize/pop thread procs
	// (0x77C590 family): on state 0 AdjustStackSize(adjust) (@0x48E6A0),
	// then decrement the stack size dec times (native dec/add on the
	// [thread+0x34] word), then PopFromCallstack (@0x48E470). Each
	// registered proc keeps its own wrapper below so method/thread
	// identity for StoreMethodInformation matching is preserved.
	static void AdjustPopThread(ScriptThread* t, const int adjust, const int dec)
	{
		if (!t)
			return;
		if (t->CurrentStackState() == 0)
			t->AdjustStackSize((unsigned int)adjust);
		for (int i = 0; i < dec; ++i)
			t->DecrementStackSize();
		t->PopFromCallstack();
	}

	// Purpose: shared body of the trivial pop thread procs (native
	// jmp PopFromCallstack @0x48E470 with no state check). Each
	// registered proc keeps its own wrapper below.
	static void PopOnlyThread(ScriptThread* t)
	{
		if (t)
			t->PopFromCallstack();
	}

	// Native 0x77C190 (field_60; thread handler for methods
	// 0x13A/0x13B/0x3B1/0x3B2, no AddLocal words), 0x77C190-0x77C1F4.
	// Purpose: park thread handler for the PS2 save controller:
	// state 0 parks (state 1, Sleeping set / SleepRealTime clear,
	// scene-time read, deadline -1); states 1/2 gate pop(2) (-1 pops
	// with the callstack pop, 1 returns, else parks); other states
	// pop. Unlike the generic Proc_769970 there is no
	// AdjustStackSize on state 0.
	static void Proc_77C190(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77c190\n");
		if (!t)
			return;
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

	// Native 0x77C240 (thread handler for 0x271/0x39F/0x3B3/0x3B4,
	// AddLocal x1 null), 0x77C240-0x77C244. Purpose: immediate
	// PopFromCallstack thread (native jmp @0x48E470, no state check).
	static void Proc_77C240(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77c240\n");
		PopOnlyThread(t);
	}

	// Native 0x77C2A0 (thread handler for 0x39F, AddLocal x1 null),
	// 0x77C2A0-0x77C2A4. Purpose: immediate PopFromCallstack thread.
	static void Proc_77C2A0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77c2a0\n");
		PopOnlyThread(t);
	}

	// Native 0x77C2B0 (thread handler for 0x3AE/0x3B5, AddLocal x1
	// null), 0x77C2B0-0x77C2B4. Purpose: immediate PopFromCallstack
	// thread.
	static void Proc_77C2B0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77c2b0\n");
		PopOnlyThread(t);
	}

	// Native 0x77C2C0 (thread handler for 0x3AE/0x3B5/0x3B7, AddLocal
	// x1 null), 0x77C2C0-0x77C2C4. Purpose: immediate
	// PopFromCallstack thread.
	static void Proc_77C2C0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77c2c0\n");
		PopOnlyThread(t);
	}

	// Native 0x77C590 (thread handler for 0x39F, AddLocal x1
	// tINTEGER), 0x77C590-0x77C5AF. Purpose: adjust/pop thread:
	// AdjustStackSize(1) on state 0, decrement stack size once,
	// PopFromCallstack.
	static void Proc_77C590(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77c590\n");
		AdjustPopThread(t, 1, 1);
	}

	// Native 0x77C6C0 (thread handler for 0x39F, AddLocal x1
	// tINTEGER), 0x77C6C0-0x77C6DF. Purpose: adjust/pop thread
	// (adjust 1, decrement 1, pop); body identical to Proc_77C590.
	static void Proc_77C6C0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77c6c0\n");
		AdjustPopThread(t, 1, 1);
	}

	// Native 0x77C860 (thread handler for 0x3AE/0x3B5, AddLocal x1
	// tTRUTH), 0x77C860-0x77C87F. Purpose: adjust/pop thread
	// (adjust 1, decrement 1, pop).
	static void Proc_77C860(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77c860\n");
		AdjustPopThread(t, 1, 1);
	}

	// Native 0x77C8D0 (thread handler for 0x3AE/0x3B5, AddLocal x1
	// tINTEGER), 0x77C8D0-0x77C8EF. Purpose: adjust/pop thread
	// (adjust 1, decrement 1, pop).
	static void Proc_77C8D0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77c8d0\n");
		AdjustPopThread(t, 1, 1);
	}

	// Native 0x77C930 (thread handler for 0x3B9, AddLocal x2
	// tINTEGER), 0x77C930-0x77C951. Purpose: adjust/pop thread
	// (adjust 2 on state 0, stack size -2, pop).
	static void Proc_77C930(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77c930\n");
		AdjustPopThread(t, 2, 2);
	}

	// Native 0x77C970 (local-only proc installed by State_77D080's
	// StoreMethodInformation over Proc_77C2C0, AddLocal x1
	// tINTEGER), 0x77C970-0x77C98F. Purpose: adjust/pop thread
	// (adjust 1, decrement 1, pop).
	static void Proc_77C970(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77c970\n");
		AdjustPopThread(t, 1, 1);
	}

	// Native 0x77C9A0 (thread handler for 0x3AE/0x3B5/0x3B6, AddLocal
	// x4: tTRUTH x2, tINTEGER x2), 0x77C9A0-0x77C9C1. Purpose:
	// adjust/pop thread (adjust 4 on state 0, stack size -4, pop).
	static void Proc_77C9A0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77c9a0\n");
		AdjustPopThread(t, 4, 4);
	}

	// Native 0x77CA10 (thread handler for 0x3AE/0x3B5, AddLocal x1
	// tINTEGER), 0x77CA10-0x77CA2F. Purpose: adjust/pop thread
	// (adjust 1, decrement 1, pop).
	static void Proc_77CA10(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77ca10\n");
		AdjustPopThread(t, 1, 1);
	}

	// Native 0x77CAC0 (local-only proc installed by State_77CF90's
	// StoreMethodInformation over Proc_77CA10, AddLocal x2:
	// tINTEGER, tTRUTH), 0x77CAC0-0x77CAE1. Purpose: adjust/pop
	// thread (adjust 2 on state 0, stack size -2, pop).
	static void Proc_77CAC0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77cac0\n");
		AdjustPopThread(t, 2, 2);
	}

	// Native 0x77CB20 (local-only proc installed by State_77CE60 /
	// State_77D020 stores, AddLocal x3 tINTEGER), 0x77CB20-0x77CB41.
	// Purpose: adjust/pop thread (adjust 3 on state 0, stack size
	// -3, pop).
	static void Proc_77CB20(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77cb20\n");
		AdjustPopThread(t, 3, 3);
	}

	// Native 0x77CC90 (thread handler for 0x3AE, AddLocal x1
	// tINTEGER), 0x77CC90-0x77CCAF. Purpose: adjust/pop thread
	// (adjust 1, decrement 1, pop).
	static void Proc_77CC90(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77cc90\n");
		AdjustPopThread(t, 1, 1);
	}

	// Native 0x77CCF0 (local-only proc installed by State_77D340's
	// StoreMethodInformation over Proc_77CC90, AddLocal x1 tTRUTH),
	// 0x77CCF0-0x77CD0F. Purpose: adjust/pop thread (adjust 1,
	// decrement 1, pop).
	static void Proc_77CCF0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77ccf0\n");
		AdjustPopThread(t, 1, 1);
	}

	// Native 0x77CD20 (local-only proc installed by State_77D080's
	// StoreMethodInformation over Proc_77C2C0, AddLocal x4:
	// tTRUTH, tINTEGER x3), 0x77CD20-0x77CD41. Purpose: adjust/pop
	// thread (adjust 4 on state 0, stack size -4, pop).
	static void Proc_77CD20(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77cd20\n");
		AdjustPopThread(t, 4, 4);
	}

	// Native 0x77C280 (local-only proc installed by the 0x3AE stores
	// over Proc_77C590-family threads, AddLocal x1 null),
	// 0x77C280-0x77C284. Purpose: immediate PopFromCallstack thread.
	static void Proc_77C280(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77c280\n");
		PopOnlyThread(t);
	}

	// Native 0x77C290 (local-only proc installed by many stores
	// over Proc_77C2C0/77C860/77C9A0, AddLocal x1 null),
	// 0x77C290-0x77C294. Purpose: immediate PopFromCallstack thread.
	static void Proc_77C290(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77c290\n");
		PopOnlyThread(t);
	}

	// Native 0x77C320 (local-only proc, AddLocal x1 null),
	// 0x77C320-0x77C324. Purpose: immediate PopFromCallstack thread.
	static void Proc_77C320(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77c320\n");
		PopOnlyThread(t);
	}

	// Native 0x77C330 (local-only proc, AddLocal x1 null),
	// 0x77C330-0x77C334. Purpose: immediate PopFromCallstack thread.
	static void Proc_77C330(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77c330\n");
		PopOnlyThread(t);
	}

	// Native 0x77C340 (local-only proc installed by State_77CE60's
	// StoreMethodInformation over Proc_77C9A0, AddLocal x1 null),
	// 0x77C340-0x77C344. Purpose: immediate PopFromCallstack thread.
	static void Proc_77C340(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77c340\n");
		PopOnlyThread(t);
	}

	// Native 0x77C3B0 (local-only proc installed by State_77C560's
	// StoreMethodInformation over Proc_77C190, AddLocal x1 null),
	// 0x77C3B0-0x77C456, jump table @0x77C45C states 0..4 ->
	// 77C42F, 77C3CE x2, 77C415 x2. Purpose: chain into
	// Proc_77C240: state 0 installs Proc_77C240 via PushToCallStack
	// (Global[164] @0x48E700) and returns; states 1/2 gate pop(2)
	// then frame-wait park (state 3); states 3/4 gate pop(4) then
	// the install block.
	static void Proc_77C3B0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PS2] thread 0x77c3b0\n");
		if (!t)
			return;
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
		if (state == 1 || state == 2)
		{
			if (!gate(2))
				return;
			t->SetCurrentStackState(3);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
		if (state < 0 || state > 4)
		{
			t->PopFromCallstack();
			return;
		}
		if (state == 3 || state == 4)
		{
			if (!gate(4))
				return;
		}
		t->SetCurrentStackState(1);
		t->PushToCallStack(&Proc_77C240, 0, node, (void*)GlobalScriptsArray[164]);
	}

	// Native 0x77C390 (method id 0x13A, thread Proc_77C190).
	// Purpose: empty state; Decrease tail jmp only (verified).
	static void State_77C390(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77c390\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77C560 (method id 0x13B, thread Proc_77C190).
	// Purpose: install Proc_77C3B0 over Proc_77C190 via
	// StoreMethodInformation @0x48CE10 (a2=0; CurrentScriptNode,
	// Global[164]); Decrease tail jmp.
	static void State_77C560(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77c560\n");
		if (t)
			t->StoreMethodInformation(&Proc_77C190, 0, &Proc_77C3B0,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77CD50 (method id 0x271, thread Proc_77C240).
	// Purpose: install Proc_77C590 over Proc_77C240 via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[164]); Decrease tail jmp.
	static void State_77CD50(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77cd50\n");
		if (t)
			t->StoreMethodInformation(&Proc_77C240, -1, &Proc_77C590,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77C4A0 (method id 0x39F, thread Proc_77C2A0).
	// Purpose: AddScriptProperty(0x12, 0) (@0x869EA0) on the Cache254
	// params+0x4C node, TriggerGlobalScript(0x3A0, nullptr) on the
	// current node's parent ([node+0x40]); then, while the thread
	// has no saved callstack, SendScript(-7, {1}) (@0x869E60) to the
	// Cache params+0x264 node, restore CurrentScriptNode, journal
	// 0xB, set params+0x3C=0x1D and install Proc_77C240 over
	// Proc_77C2A0 (a2=-1, Global[164]); Decrease tail.
	static void State_77C4A0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77c4a0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		AddProp869EA0(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4c), 0x12, 0);
		if (Node* const parent = ParentNode(node))
			parent->TriggerGlobalScript(0x3a0, nullptr);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		uint32_t buf[1] = { 1 };
		SendScript(ParamNode(CacheScriptNode, 0x264), -7, buf);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0xb);
			SetParamWord(node, 0x3c, 0x1d);
		}
		if (t)
		{
			t->StoreMethodInformation(&Proc_77C2A0, -1, &Proc_77C240, node,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
			t->DecreaseStateMessageCount();
		}
	}

	// Native 0x77C6F0 (method id 0x39F, thread Proc_77C6C0).
	// Purpose: SendScript(-45, nullptr) to the Cache254
	// params+0x3C node; AddScriptProperty(0x12, 0) on the Cache254
	// params+0x4C node; TriggerGlobalScript(0x3A0) on the parent;
	// SendScript(-7, {1}) to the Cache params+0x264 node; restore
	// CurrentScriptNode; when params+0x3C is 0x1D/5/3/2/6/0x20
	// install Proc_77C240 over Proc_77C6C0 early (bailing to
	// Decrease on a gained saved callstack); then
	// SendScript(-13, nullptr) to the Cache params+0x25C node and
	// SendScript(-46, nullptr) to the Cache254 params+0x3C node,
	// install Proc_77C240 over Proc_77C6C0 again; Decrease tail.
	// Every step bails to Decrease on a gained saved callstack.
	static void State_77C6F0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77c6f0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -45, nullptr);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		AddProp869EA0(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4c), 0x12, 0);
		if (Node* const parent = ParentNode(node))
			parent->TriggerGlobalScript(0x3a0, nullptr);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		uint32_t buf[1] = { 1 };
		SendScript(ParamNode(CacheScriptNode, 0x264), -7, buf);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		const uint32_t kind = ParamWord(node, 0x3c);
		if (kind == 0x1d || kind == 5 || kind == 3 || kind == 2 || kind == 6 || kind == 0x20)
		{
			if (t)
				t->StoreMethodInformation(&Proc_77C6C0, -1, &Proc_77C240, node,
				                          (Scriptbaked*)GlobalScriptsArray[164]);
			if (t && t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
		}
		SendScript(ParamNode(CacheScriptNode, 0x25c), -13, nullptr);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -46, nullptr);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (t)
		{
			t->StoreMethodInformation(&Proc_77C6C0, -1, &Proc_77C240, node,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
			t->DecreaseStateMessageCount();
		}
	}

	// Native 0x77C5C0 (method id 0x39F, thread Proc_77C590).
	// Purpose: SendScript(-45, nullptr) to the Cache254
	// params+0x3C node; TriggerGlobalScript(0x3A0) on the parent;
	// AddScriptProperty(0x12, 0) on the Cache254 params+0x4C node;
	// SendScript(-7, {1}) to the Cache params+0x264 node; restore
	// CurrentScriptNode; SendScript(-13, nullptr) to the Cache
	// params+0x25C node; install Proc_77C240 over Proc_77C590
	// (a2=-1, Global[164]); Decrease tail. Every step bails to
	// Decrease on a gained saved callstack.
	static void State_77C5C0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77c5c0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -45, nullptr);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (Node* const parent = ParentNode(node))
			parent->TriggerGlobalScript(0x3a0, nullptr);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		AddProp869EA0(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4c), 0x12, 0);
		uint32_t buf[1] = { 1 };
		SendScript(ParamNode(CacheScriptNode, 0x264), -7, buf);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(CacheScriptNode, 0x25c), -13, nullptr);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (t)
		{
			t->StoreMethodInformation(&Proc_77C590, -1, &Proc_77C240, node,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
			t->DecreaseStateMessageCount();
		}
	}

	// Native 0x77C250 (method id 0x39F, thread Proc_77C240).
	// Purpose: reinstall Proc_77C240 over itself via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[164]); Decrease tail jmp.
	static void State_77C250(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77c250\n");
		if (t)
			t->StoreMethodInformation(&Proc_77C240, -1, &Proc_77C240,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77CB50 (method id 0x3AE, thread Proc_77C2C0).
	// Purpose: dispatch on params+0x3C: kind 6 triggers
	// TriggerGlobalScript(0x3A7) on the parent and (when no saved
	// callstack) installs Proc_77C860 over Proc_77C2C0 (a2=-1);
	// kinds 0x15/0x19 set session_no_autosave=false; all other
	// kinds set it false too except the fallthrough, which also
	// AddScriptProperty(4, 0) on the Cache params+0x398 node; every
	// non-6 kind installs Proc_77C290 over Proc_77C2C0 (a2=0,
	// Global[164]); Decrease tail.
	static void State_77CB50(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77cb50\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t kind = ParamWord(node, 0x3c);
		if (kind == 6)
		{
			if (Node* const parent = ParentNode(node))
				parent->TriggerGlobalScript(0x3a7, nullptr);
			if (t && !t->HasSavedCallStack())
				t->StoreMethodInformation(&Proc_77C2C0, -1, &Proc_77C860, node,
				                          (Scriptbaked*)GlobalScriptsArray[164]);
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		if (kind == 3 || kind == 2 || kind == 7 || kind == 0x20 ||
		    kind == 0x22 || kind == 0x23 || kind == 0x24 || kind == 0x25 || kind == 0x27)
		{
			// group B/D: direct install, no session write
		}
		else if (kind == 0x15 || kind == 0x19)
		{
			SetSessionNoAutosaveFalse();
		}
		else
		{
			SetSessionNoAutosaveFalse();
			AddProp869EA0(ParamNode(CacheScriptNode, 0x398), 4, 0);
		}
		if (t)
		{
			t->StoreMethodInformation(&Proc_77C2C0, 0, &Proc_77C290, node,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
			t->DecreaseStateMessageCount();
		}
	}

	// Native 0x77C890 (method id 0x3AE, thread Proc_77C860).
	// Purpose: journal 0xB on the current node, set params+0x3C=
	// 0x1D, install Proc_77C290 over Proc_77C860 via
	// StoreMethodInformation @0x48CE10 (a2=0, Global[164]);
	// Decrease tail jmp.
	static void State_77C890(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77c890\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0xb);
			SetParamWord(node, 0x3c, 0x1d);
		}
		if (t)
		{
			t->StoreMethodInformation(&Proc_77C860, 0, &Proc_77C290, node,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
			t->DecreaseStateMessageCount();
		}
	}

	// Native 0x77C9D0 (method id 0x3AE, thread Proc_77C9A0).
	// Purpose: journal 0xB on the current node, set params+0x3C=
	// 0x11, install Proc_77C290 over Proc_77C9A0 (a2=0,
	// Global[164]); Decrease tail jmp.
	static void State_77C9D0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77c9d0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0xb);
			SetParamWord(node, 0x3c, 0x11);
		}
		if (t)
		{
			t->StoreMethodInformation(&Proc_77C9A0, 0, &Proc_77C290, node,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
			t->DecreaseStateMessageCount();
		}
	}

	// Native 0x77CAF0 (method id 0x3AE, thread Proc_77C2B0).
	// Purpose: install Proc_77C9A0 over Proc_77C2B0 via
	// StoreMethodInformation @0x48CDF0 (a2=-1, Global[164]);
	// Decrease tail jmp.
	static void State_77CAF0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77caf0\n");
		if (t)
			t->StoreMethodInformation(&Proc_77C2B0, -1, &Proc_77C9A0,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77CA40 (method id 0x3AE, thread Proc_77CA10).
	// Purpose: map params+0x68 to params+0x3C (2->9, 0->0xC, 3->
	// 0x27, each journaling 0xB first; other values leave
	// params+0x3C unchanged), then install Proc_77C2C0 over
	// Proc_77CA10 (a2=-1, Global[164]); Decrease tail jmp.
	static void State_77CA40(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77ca40\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t mode = ParamWord(node, 0x68);
		if (mode == 2)
		{
			if (node && node->m_Parameters)
			{
				node->_86B4B0(0xb);
				SetParamWord(node, 0x3c, 9);
			}
		}
		else if (mode == 0)
		{
			if (node && node->m_Parameters)
			{
				node->_86B4B0(0xb);
				SetParamWord(node, 0x3c, 0xc);
			}
		}
		else if (mode == 3)
		{
			if (node && node->m_Parameters)
			{
				node->_86B4B0(0xb);
				SetParamWord(node, 0x3c, 0x27);
			}
		}
		if (t)
		{
			t->StoreMethodInformation(&Proc_77CA10, -1, &Proc_77C2C0, node,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
			t->DecreaseStateMessageCount();
		}
	}

	// Native 0x77CCC0 (method id 0x3AE, thread Proc_77CC90).
	// Purpose: install Proc_77C9A0 over Proc_77CC90 (a2=-1,
	// Global[164]); Decrease tail jmp.
	static void State_77CCC0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77ccc0\n");
		if (t)
			t->StoreMethodInformation(&Proc_77CC90, -1, &Proc_77C9A0,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77C900 (method id 0x3AE, thread Proc_77C8D0).
	// Purpose: install Proc_77C860 over Proc_77C8D0 (a2=-1,
	// Global[164]); Decrease tail jmp.
	static void State_77C900(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77c900\n");
		if (t)
			t->StoreMethodInformation(&Proc_77C8D0, -1, &Proc_77C860,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77C200 (method id 0x3B1, thread Proc_77C190).
	// Purpose: toggle params+0x58 (nonzero -> journal 0x12 and
	// clear it, zero -> journal 0x12 and set it to 1); Decrease
	// tail jmp.
	static void State_77C200(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77c200\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x58) != 0)
		{
			if (node)
				node->_86B4B0(0x12);
			SetParamWord(node, 0x58, 0);
		}
		else
		{
			if (node)
				node->_86B4B0(0x12);
			SetParamWord(node, 0x58, 1);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77C3A0 (method id 0x3B2, thread Proc_77C190).
	// Purpose: empty state; Decrease tail jmp only (verified).
	static void State_77C3A0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77c3a0\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77CD80 (method id 0x3B3, thread Proc_77C240).
	// Purpose: install Proc_77C6C0 over Proc_77C240 (a2=-1,
	// Global[164]); Decrease tail jmp.
	static void State_77CD80(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77cd80\n");
		if (t)
			t->StoreMethodInformation(&Proc_77C240, -1, &Proc_77C6C0,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77C470 (method id 0x3B4, thread Proc_77C240).
	// Purpose: install Proc_77C2A0 over Proc_77C240 (a2=-1,
	// Global[164]); Decrease tail jmp.
	static void State_77C470(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77c470\n");
		if (t)
			t->StoreMethodInformation(&Proc_77C240, -1, &Proc_77C2A0,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77D080 (method id 0x3B5, thread Proc_77C2C0).
	// Purpose: dispatch on params+0x3C crossed with *args==1,
	// installing a successor thread over Proc_77C2C0 (Global[164])
	// and Decreasing: kinds 2/3/7/0x20 -> Proc_77C860 (a2=-1) when
	// *args==1 else Proc_77C290 (a2=0); kinds 0x13/0x17/0x1A/0x1B/
	// 9/0x1C -> session_no_autosave=false then Proc_77C970 (a2=-1)
	// when *args==1 else also AddScriptProperty(4, 0) on the Cache
	// params+0x398 node then Proc_77C290; kinds 0x0A/0x1F -> the
	// same but AddScriptProperty(4, 1) on the Cache398 node in the
	// *args==1 arm; kinds 0x0C/0x0D/0x0E/0x0F/0x12/0x1E ->
	// session=false then Proc_77C9A0 (a2=-1) when *args==1 else
	// session=false + AddScriptProperty(4, 0) then Proc_77C290;
	// kinds 0x15/0x19 -> session=false then Proc_77C290 (no *args
	// test); kind 6 -> Proc_77C860 (a2=-1) unconditionally; kinds
	// 0x22/0x23/0x24/0x25/0x27 -> Proc_77CD20 (a2=-1) when
	// *args==1 else Proc_77C290; any other kind decreases only.
	static void State_77D080(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77d080\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t kind = ParamWord(node, 0x3c);
		const uint32_t arg1 = ArgWord(args);
		auto storeCDF0 = [&](void (*newProc)(ScriptThread*)) {
			if (t)
				t->StoreMethodInformation(&Proc_77C2C0, -1, newProc, node,
				                          (Scriptbaked*)GlobalScriptsArray[164]);
		};
		auto storeCE10_290 = [&]() {
			if (t)
				t->StoreMethodInformation(&Proc_77C2C0, 0, &Proc_77C290, node,
				                          (Scriptbaked*)GlobalScriptsArray[164]);
		};
		auto decrease = [&]() {
			if (t)
				t->DecreaseStateMessageCount();
		};
		if (kind == 3 || kind == 2 || kind == 7 || kind == 0x20)
		{
			if (arg1 == 1)
				storeCDF0(&Proc_77C860);
			else
				storeCE10_290();
			decrease();
			return;
		}
		if (kind == 0x17 || kind == 0x1a || kind == 0x1b || kind == 9 || kind == 0x1c || kind == 0x13)
		{
			SetSessionNoAutosaveFalse();
			if (arg1 == 1)
			{
				storeCDF0(&Proc_77C970);
			}
			else
			{
				AddProp869EA0(ParamNode(CacheScriptNode, 0x398), 4, 0);
				storeCE10_290();
			}
			decrease();
			return;
		}
		if (kind == 0xa || kind == 0x1f)
		{
			SetSessionNoAutosaveFalse();
			if (arg1 == 1)
			{
				AddProp869EA0(ParamNode(CacheScriptNode, 0x398), 4, 1);
				storeCDF0(&Proc_77C970);
			}
			else
			{
				AddProp869EA0(ParamNode(CacheScriptNode, 0x398), 4, 0);
				storeCE10_290();
			}
			decrease();
			return;
		}
		if (kind == 0xe || kind == 0x12 || kind == 0xf || kind == 0xc || kind == 0x1e || kind == 0xd)
		{
			SetSessionNoAutosaveFalse();
			if (arg1 == 1)
			{
				storeCDF0(&Proc_77C9A0);
			}
			else
			{
				AddProp869EA0(ParamNode(CacheScriptNode, 0x398), 4, 0);
				storeCE10_290();
			}
			decrease();
			return;
		}
		if (kind == 0x15 || kind == 0x19)
		{
			SetSessionNoAutosaveFalse();
			storeCE10_290();
			decrease();
			return;
		}
		if (kind == 6)
		{
			storeCDF0(&Proc_77C860);
			decrease();
			return;
		}
		if (kind == 0x22 || kind == 0x23 || kind == 0x24 || kind == 0x25 || kind == 0x27)
		{
			if (arg1 == 1)
				storeCDF0(&Proc_77CD20);
			else
				storeCE10_290();
			decrease();
			return;
		}
		decrease();
	}

	// Native 0x77CDB0 (method id 0x3B5, thread Proc_77C860).
	// Purpose: journal 3 on the current node, set params+0x1C =
	// *args-1, install Proc_77C8D0 over Proc_77C860 (a2=-1,
	// Global[164]); Decrease tail jmp.
	static void State_77CDB0(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77cdb0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(3);
			SetParamWord(node, 0x1c, ArgWord(args) - 1);
		}
		if (t)
		{
			t->StoreMethodInformation(&Proc_77C860, -1, &Proc_77C8D0, node,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
			t->DecreaseStateMessageCount();
		}
	}

	// Native 0x77CE60 (method id 0x3B5, thread Proc_77C9A0).
	// Purpose: journal 3, set params+0x1C = *args-1, probe the
	// params+0x8 node with TriggerScript(0x4A,0x10C,
	// {0, params+0x20, *args-1}) (word 0 is uninitialised stack in
	// native, modelled 0; the result is read back from word 0); a
	// nonzero result word installs Proc_77C2B0 over Proc_77C9A0
	// (a2=-1). On zero, probe again with
	// TriggerScript(0x51,0x113,{0, params+0x20, *args-1}) and
	// compare the result word against params+0x24<<10: below
	// installs Proc_77C340; at/above installs Proc_77C340 when
	// params+0x58 is nonzero else Proc_77CB20 (all a2=-1 over
	// Proc_77C9A0, Global[164]); Decrease tail.
	static void State_77CE60(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77ce60\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		void (*newProc)(ScriptThread*) = &Proc_77C340;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(3);
			const uint32_t decremented = ArgWord(args) - 1;
			SetParamWord(node, 0x1c, decremented);
			// Native writes params+0x20 to buffer word +4 and
			// *args-1 to word +8, then re-stores params+0x20 for
			// the second probe; the result word is +0.
			uint32_t buf[3] = { 0, ParamWord(node, 0x20), decremented };
			if (Node* const target = ParamNode(node, 0x8))
				target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
			if (buf[0] != 0)
			{
				newProc = &Proc_77C2B0;
			}
			else
			{
				buf[0] = 0;
				buf[1] = ParamWord(node, 0x20);
				if (Node* const target = ParamNode(node, 0x8))
					target->TriggerScript(0x51, 0x113, (const uint8_t*)buf);
				if ((int)buf[0] < (int)(ParamWord(node, 0x24) << 10))
				{
					newProc = &Proc_77C340;
				}
				else if (ParamWord(node, 0x58) == 0)
				{
					newProc = &Proc_77CB20;
				}
				else
				{
					newProc = &Proc_77C340;
				}
			}
		}
		if (t)
		{
			t->StoreMethodInformation(&Proc_77C9A0, -1, newProc, node,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
			t->DecreaseStateMessageCount();
		}
	}

	// Native 0x77D020 (method id 0x3B5, thread Proc_77C2B0).
	// Purpose: install Proc_77CB20 over Proc_77C2B0 when *args==1
	// else Proc_77C9A0 (both a2=-1, Global[164]); Decrease tail jmp.
	static void State_77D020(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77d020\n");
		void (*newProc)(ScriptThread*) = &Proc_77C9A0;
		if (ArgWord(args) == 1)
			newProc = &Proc_77CB20;
		if (t)
		{
			t->StoreMethodInformation(&Proc_77C2B0, -1, newProc,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
			t->DecreaseStateMessageCount();
		}
	}

	// Native 0x77CF90 (method id 0x3B5, thread Proc_77CA10).
	// Purpose: when *args==1 install Proc_77CAC0 over Proc_77CA10
	// (a2=-1); otherwise map params+0x68 to params+0x3C (2->9,
	// 0->0xC, 3->0x27, each journaling 0xB) and install
	// Proc_77C2C0 over Proc_77CA10 (a2=-1, Global[164]); Decrease
	// tail jmp.
	static void State_77CF90(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77cf90\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		void (*newProc)(ScriptThread*) = &Proc_77C2C0;
		if (ArgWord(args) == 1)
		{
			newProc = &Proc_77CAC0;
		}
		else
		{
			const uint32_t mode = ParamWord(node, 0x68);
			if (mode == 2)
			{
				if (node && node->m_Parameters)
				{
					node->_86B4B0(0xb);
					SetParamWord(node, 0x3c, 9);
				}
			}
			else if (mode == 0)
			{
				if (node && node->m_Parameters)
				{
					node->_86B4B0(0xb);
					SetParamWord(node, 0x3c, 0xc);
				}
			}
			else if (mode == 3)
			{
				if (node && node->m_Parameters)
				{
					node->_86B4B0(0xb);
					SetParamWord(node, 0x3c, 0x27);
				}
			}
		}
		if (t)
		{
			t->StoreMethodInformation(&Proc_77CA10, -1, newProc, node,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
			t->DecreaseStateMessageCount();
		}
	}

	// Native 0x77D340 (method id 0x3B5, thread Proc_77CC90).
	// Purpose: when *args==1 zero thread local slot 0 (native
	// [[thread+8]+4][CurrentLocalOffset] store via [0xA3B760]) and,
	// unless the thread then has a saved callstack, install
	// Proc_77CCF0 over Proc_77CC90 (a2=-1); when *args!=1 install
	// Proc_77C9A0 instead; Decrease tail jmp (the *args==1 with
	// saved-callstack arm decreases only, slot already zeroed).
	static void State_77D340(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77d340\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ArgWord(args) == 1)
		{
			if (t)
				t->CurrentLocalSlot(0) = 0;
			if (t && !t->HasSavedCallStack())
				t->StoreMethodInformation(&Proc_77CC90, -1, &Proc_77CCF0, node,
				                          (Scriptbaked*)GlobalScriptsArray[164]);
		}
		else if (t)
		{
			t->StoreMethodInformation(&Proc_77CC90, -1, &Proc_77C9A0, node,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77CE00 (method id 0x3B5, thread Proc_77C8D0).
	// Purpose: install Proc_77C930 over Proc_77C8D0 when *args==1
	// else Proc_77C860 (both a2=-1, Global[164]); Decrease tail jmp.
	static void State_77CE00(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77ce00\n");
		void (*newProc)(ScriptThread*) = &Proc_77C860;
		if (ArgWord(args) == 1)
			newProc = &Proc_77C930;
		if (t)
		{
			t->StoreMethodInformation(&Proc_77C8D0, -1, newProc,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
			t->DecreaseStateMessageCount();
		}
	}

	// Native 0x77CF40 (method id 0x3B6, thread Proc_77C9A0).
	// Purpose: journal 3 on the current node, set params+0x1C =
	// *args-1, install Proc_77CC90 over Proc_77C9A0 (a2=-1,
	// Global[164]); Decrease tail jmp.
	static void State_77CF40(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77cf40\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(3);
			SetParamWord(node, 0x1c, ArgWord(args) - 1);
		}
		if (t)
		{
			t->StoreMethodInformation(&Proc_77C9A0, -1, &Proc_77CC90, node,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
			t->DecreaseStateMessageCount();
		}
	}

	// Native 0x77C2D0 (method id 0x3B7, thread Proc_77C2C0).
	// Purpose: AddScriptProperty(1, 0.0f) (@0x869EA0) on the
	// current node's parent ([node+0x40]), then install
	// Proc_77C290 over Proc_77C2C0 (a2=0, Global[164]); Decrease
	// call tail.
	static void State_77C2D0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77c2d0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		AddProp869EA0(ParentNode(node), 1, 0);
		if (t)
		{
			t->StoreMethodInformation(&Proc_77C2C0, 0, &Proc_77C290, node,
			                          (Scriptbaked*)GlobalScriptsArray[164]);
			t->DecreaseStateMessageCount();
		}
	}

	// Native 0x77C960 (method id 0x3B9, thread Proc_77C930).
	// Purpose: empty state; Decrease tail jmp only (verified).
	static void State_77C960(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PS2] state 0x77c960\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_save_ctrl_PS2", "Node", false, true);
		
		inst->AddMember(0xb62, nullptr, 0);
		inst->AddMember(0xc15, nullptr, 0);
		inst->AddMember(0xc16, (char*)"false", 0);
		inst->AddMember(0xbf1, (char*)"0", 0);
		inst->AddMember(0xb61, (char*)"0", 0);
		inst->AddMember(0xbf2, (char*)"400", 0);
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
		inst->AddMember(0xbff, nullptr, 0);
		inst->AddMember(0xc17, nullptr, 0);
		inst->AddMember(0x8d9, nullptr, 0);
		inst->AddMember(0xbfe, nullptr, 0);
		inst->AddMember(0xc00, nullptr, 0);
		//	Registrations from native ctor 0x77D3A0 (28 methods,
		//	34 locals in native order; field_60 0x77C190 above).
		inst->AddMethod(0x13a, &Proc_77C190, &State_77C390);
		inst->AddMethod(0x13b, &Proc_77C190, &State_77C560);
		inst->AddMethod(0x271, &Proc_77C240, &State_77CD50);
		inst->AddMethod(0x39f, &Proc_77C2A0, &State_77C4A0);
		inst->AddMethod(0x39f, &Proc_77C6C0, &State_77C6F0);
		inst->AddMethod(0x39f, &Proc_77C590, &State_77C5C0);
		inst->AddMethod(0x39f, &Proc_77C240, &State_77C250);
		inst->AddMethod(0x3ae, &Proc_77C2C0, &State_77CB50);
		inst->AddMethod(0x3ae, &Proc_77C860, &State_77C890);
		inst->AddMethod(0x3ae, &Proc_77C9A0, &State_77C9D0);
		inst->AddMethod(0x3ae, &Proc_77C2B0, &State_77CAF0);
		inst->AddMethod(0x3ae, &Proc_77CA10, &State_77CA40);
		inst->AddMethod(0x3ae, &Proc_77CC90, &State_77CCC0);
		inst->AddMethod(0x3ae, &Proc_77C8D0, &State_77C900);
		inst->AddMethod(0x3b1, &Proc_77C190, &State_77C200);
		inst->AddMethod(0x3b2, &Proc_77C190, &State_77C3A0);
		inst->AddMethod(0x3b3, &Proc_77C240, &State_77CD80);
		inst->AddMethod(0x3b4, &Proc_77C240, &State_77C470);
		inst->AddMethod(0x3b5, &Proc_77C2C0, &State_77D080);
		inst->AddMethod(0x3b5, &Proc_77C860, &State_77CDB0);
		inst->AddMethod(0x3b5, &Proc_77C9A0, &State_77CE60);
		inst->AddMethod(0x3b5, &Proc_77C2B0, &State_77D020);
		inst->AddMethod(0x3b5, &Proc_77CA10, &State_77CF90);
		inst->AddMethod(0x3b5, &Proc_77CC90, &State_77D340);
		inst->AddMethod(0x3b5, &Proc_77C8D0, &State_77CE00);
		inst->AddMethod(0x3b6, &Proc_77C9A0, &State_77CF40);
		inst->AddMethod(0x3b7, &Proc_77C2C0, &State_77C2D0);
		inst->AddMethod(0x3b9, &Proc_77C930, &State_77C960);

		inst->AddLocal(&Proc_77C190, nullptr);
		inst->AddLocal(&Proc_77C3B0, nullptr);
		inst->AddLocal(&Proc_77C240, nullptr);
		inst->AddLocal(&Proc_77C280, nullptr);
		inst->AddLocal(&Proc_77C290, nullptr);
		inst->AddLocal(&Proc_77C590, tINTEGER);
		inst->AddLocal(&Proc_77C6C0, tINTEGER);
		inst->AddLocal(&Proc_77C2A0, nullptr);
		inst->AddLocal(&Proc_77C860, tTRUTH);
		inst->AddLocal(&Proc_77C8D0, tINTEGER);
		inst->AddLocal(&Proc_77C930, tINTEGER);
		inst->AddLocal(&Proc_77C930, tINTEGER);
		inst->AddLocal(&Proc_77C970, tINTEGER);
		inst->AddLocal(&Proc_77C9A0, tTRUTH);
		inst->AddLocal(&Proc_77C9A0, tTRUTH);
		inst->AddLocal(&Proc_77C9A0, tINTEGER);
		inst->AddLocal(&Proc_77C9A0, tINTEGER);
		inst->AddLocal(&Proc_77CA10, tINTEGER);
		inst->AddLocal(&Proc_77CAC0, tINTEGER);
		inst->AddLocal(&Proc_77CAC0, tTRUTH);
		inst->AddLocal(&Proc_77C2B0, nullptr);
		inst->AddLocal(&Proc_77CB20, tINTEGER);
		inst->AddLocal(&Proc_77CB20, tINTEGER);
		inst->AddLocal(&Proc_77CB20, tINTEGER);
		inst->AddLocal(&Proc_77C2C0, nullptr);
		inst->AddLocal(&Proc_77CC90, tINTEGER);
		inst->AddLocal(&Proc_77CCF0, tTRUTH);
		inst->AddLocal(&Proc_77CD20, tTRUTH);
		inst->AddLocal(&Proc_77CD20, tINTEGER);
		inst->AddLocal(&Proc_77CD20, tINTEGER);
		inst->AddLocal(&Proc_77CD20, tINTEGER);
		inst->AddLocal(&Proc_77C320, nullptr);
		inst->AddLocal(&Proc_77C330, nullptr);
		inst->AddLocal(&Proc_77C340, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_save_ctrl_PS2::Create();
