// master_control_time_ctrl script class.
//
// Native ctor 0x785820 in TOD-GOG.exe (the
// "master_control_time_ctrl" string at 0x9C7208 is pushed at
// 0x78584B and Scriptbaked ctor 0x48A530 is called at 0x785852 with
// ("master_control_time_ctrl" @0x9C7208, "Node" @0x9BDE64, 0, 1));
// field_60 is stored at 0x78586B: movl $0x783D00,0x60(%esi)). Then
// 3 AddMember calls (0x48AF10; order/defaults unchanged below),
// 14 AddMethod calls (0x48A690; push order per triple is state,
// thread, id) and 13 AddLocal calls (0x48A700; push order is type,
// proc). Local types are the DataType* globals the ctor loads:
// [0xA3CEE0]=tEntity, [0xA3CEB8]=tINTEGER, [0xA3CEC4]=tTRUTH; an
// immediate 0 is passed null.
//
// Registration shape: 14 methods (0x11E, 0x11F, 0x13A, 0x1B8 x2,
// 0x2A3, 0x2A4, 0x2A5, 0x374, 0x375, 0x376, 0x377 x2, 0x378).
// Unique thread handlers (5): 0x783D00 (field_60; method 0x13A),
// 0x783D70 (0x11E), 0x783E90 (0x11F/0x13A-park/0x1B8/0x2A3/0x2A4/
// 0x2A5/0x374/0x375/0x376), 0x785540 (0x1B8/0x377) and 0x783DE0
// (0x377/0x378); local-only procs (installed via
// StoreMethodInformation 0x48CE10/0x48CDF0 or PushToCallStack
// 0x48E700): 0x7842A0 (tEntity, tINTEGER, tINTEGER), 0x784820
// (tTRUTH), 0x785170 (tTRUTH x2) and 0x784FB0 (null).
// StoreMethodInformation wrappers verified in GOG: 0x48CE10
// forwards with a2=0 and 0x48CDF0 with a2=-1 (both modelled with
// the repo StoreMethodInformation decreasing-only convention).
// ListType (Global[65] list(entity)) args are pointers to words
// in this port (see List*65 helpers below).
//
// This file is the game-time / slow-motion controller: the
// CacheScriptNode params+0x850..0x86C words are the time-scale
// state (target 850, current 854, remaining 85C, rate 858,
// override 860, enable 864, latch 868, pending 86C), journalled
// with markers 0x1F4..0x1FB and 0xCF on the Cache node. Proc_7842A0
// eases the scene time multiplier toward the target; Proc_784820
// and Proc_785170 are the Common-chain mode gates that hand off
// to it (or to each other) via StoreMethodInformation.
//
// Ported below: all 14 method handlers, all 5 thread handlers
// (including field_60 Proc_783D00) and all 4 local-only procs
// (13/13 locals registered in native order). Native code
// dereferences the current node and params unchecked; null
// guards in this file are port-side.
#include <cstddef>
#include <cstring>

class master_control_time_ctrl : public Scriptbaked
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
	static float ParamFloat(Node* node, int byteOffset)
	{
		const uint32_t bits = ParamWord(node, byteOffset);
		return *reinterpret_cast<const float*>(&bits);
	}
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}
	// Purpose: float param word store by byte offset (time-scale
	// Cache params 0x850..0x86C and Common-chain words).
	static void SetParamFloat(Node* node, int byteOffset, const float value)
	{
		SetParamWord(node, byteOffset, *reinterpret_cast<const uint32_t*>(&value));
	}
	// Purpose: native 0x869E60 thunk sender (node script _48A7E0
	// direct send, master_control idiom).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }
	// Purpose: scene node of a frame node (GetScene @0x88C570),
	// or null when unavailable.
	static Node* SceneNode(Node* node)
	{
		if (!node)
			return nullptr;
		Entity* const sceneEnt = node->GetScene();
		return sceneEnt ? static_cast<Node*>(sceneEnt) : nullptr;
	}
	// Purpose: scene float arg word by byte offset of the raw
	// args buffer (args[0]/args[1]/args[2] float reads in the
	// 0x2A4/0x378 states).
	static float ArgFloat(void* args, const int wordIndex)
	{
		if (!args)
			return 0.0f;
		const uint32_t bits = reinterpret_cast<const uint32_t*>(args)[wordIndex];
		return *reinterpret_cast<const float*>(&bits);
	}
	// Purpose: one-word property poll via @0x86A6A0
	// (GetScriptEntityPropertyValue on the node itself; the
	// 0xBCD contact-chain poll in Proc_7842A0 / State_784020).
	static void PollWord_86A6A0(Node* node, const int propertyId, uint32_t& out)
	{
		out = 0;
		if (node && IsRegisteredNode(node))
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}
	// Purpose: Cache params+0x29C node (the time-effect send
	// target of the -6 sends in Proc_783E90 / Proc_7842A0 /
	// State_784020).
	static Node* Cache29C()
	{
		return ParamNode(CacheScriptNode, 0x29c);
	}
	// Purpose: Common params+0x84 node (root of every Common
	// chain in Proc_784820 / Proc_785170 / State_7855A0).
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

	// Purpose: repo-convention Global[65] list(entity) wrappers:
	// args are pointers to words (op5 size, op10 index-read),
	// for the Cache params+0x3BC contact-chain list walked by
	// Proc_7842A0 and State_784020.
	static int ListCount65(const uint32_t listWord)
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
	static uint32_t ListIndex65(const uint32_t listWord, const int index)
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

	// Native 0x783D00 (field_60; thread handler for method 0x13A,
	// AddLocal x1 null), 0x783D00-0x783D64 ret (tail jmp
	// PopFromCallstack), int3 pad to 0x783D70; no jump table
	// (cmp/dec chain on [thread+0x40]+8 state).
	// Purpose: the idle park for the time controller between
	// 0x13A installs: state 0 parks; states 1/2 gate pop(2)
	// (-1 pops with the plain PopFromCallstack tail, 1 returns,
	// else parks); other states pop. Park: state=1, Sleeping
	// set / frame-wait clear, deadline -1 (MarkSleepingNoFrameWait
	// precedent from master_control_realtime_input_ctrl).
	static void Proc_783D00(ScriptThread* t)
	{
		Trace("[master_control_time_ctrl] thread 0x783d00\n");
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
		t->MarkSleepingNoFrameWait();
	}

	// Native 0x783D70 (thread handler for method 0x11E, AddLocal
	// x1 null), 0x783D70-0x783DDD ret, int3 pad to 0x783DE0.
	// Purpose: one-shot sleep installed by State_783E30 (0x13A):
	// state 0 journals 2 on the frame node, sets its params+0xC
	// float to 225.0f (@0x9C7204), state=1 and sleeps -1.0s
	// (SetSleepTime(-1,false) @0x48F2E0). States 1/2 gate(2):
	// -1 pops, 1 returns, else pops; other states pop.
	static void Proc_783D70(ScriptThread* t)
	{
		Trace("[master_control_time_ctrl] thread 0x783d70\n");
		Node* const node = t->CurrentCallStackNode();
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
			t->PopFromCallstack();
			return;
		}
		if (state != 0)
		{
			t->PopFromCallstack();
			return;
		}
		Marker(node, 2);
		SetParamFloat(node, 0xc, 225.0f);
		t->SetCurrentStackState(1);
		t->SetSleepTime(-1.0f, false);
	}

	// Native 0x783DE0 (thread handler for methods 0x377/0x378,
	// AddLocal x1 null), 0x783DE0-0x783E2E ret, int3 pad to
	// 0x783E30; no jump table (cmp/dec chain).
	// Purpose: the plain -1.0s sleep park installed by
	// Proc_783E90 / State_785770: state 0 sets state=1 and sleeps
	// -1.0s; states 1/2 gate(2) (-1 pops, 1 returns, else pops);
	// other states pop.
	static void Proc_783DE0(ScriptThread* t)
	{
		Trace("[master_control_time_ctrl] thread 0x783de0\n");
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
			t->PopFromCallstack();
			return;
		}
		if (state != 0)
		{
			t->PopFromCallstack();
			return;
		}
		t->SetCurrentStackState(1);
		t->SetSleepTime(-1.0f, false);
	}

	// Native 0x783E90 (thread handler for methods 0x11F, the
	// 0x13A park peer, 0x1B8, 0x2A3, 0x2A4, 0x2A5, 0x374, 0x375,
	// 0x376; AddLocal x2: tEntity local0, tINTEGER local1),
	// 0x783E90-0x783F76 ret, jump table @0x783F78 states 0..3 ->
	// 783EB5, 783F01, 783F22 x2 (read from the table dwords);
	// int3 pad to 0x783F90.
	// Purpose: the time-effect thread: state 0 adjusts the stack
	// by 2 and sends -6 {0.0f, -1.0f, frame-params+4 float,
	// -1.0f} to the Cache params+0x29C node, then gate(1);
	// states 1/2 gate(1), states 2/3 gate(3); the common tail
	// sets state=2 and PushToCallStack(Proc_783DE0, 0, frame
	// node, GlobalScriptsArray[171] @[0xA3BA50]). Gate -1 pops
	// (StackSize -= 2, PopFromCallstack @0x48E470), gate 1 is a
	// plain ret.
	static void Proc_783E90(ScriptThread* t)
	{
		Trace("[master_control_time_ctrl] thread 0x783e90\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			t->DecrementStackSize();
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
		if (state < 0 || state > 3)
		{
			popTail();
			return;
		}
		if (state == 0)
		{
			t->AdjustStackSize(2);
			uint32_t buf[4] = { 0, 0xbf800000u, ParamWord(node, 0x4), 0xbf800000u };
			SendScript(Cache29C(), -6, buf);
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
		t->PushToCallStack(&Proc_783DE0, 0, node, (void*)GlobalScriptsArray[171]);
	}

	// Native 0x785540 (thread handler for methods 0x1B8/0x377,
	// AddLocal x1 null), 0x785540-0x785597 ret, int3 pad to
	// 0x7855A0; no jump table (cmp/dec chain).
	// Purpose: one-shot handover thread: state 0 sets state=1
	// and PushToCallStack(Proc_785170, 0, frame node,
	// GlobalScriptsArray[171]); states 1/2 gate(2) (-1 pops,
	// 1 returns, else pops); other states pop.
	static void Proc_785540(ScriptThread* t)
	{
		Trace("[master_control_time_ctrl] thread 0x785540\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		if (state == 0)
		{
			t->SetCurrentStackState(1);
			t->PushToCallStack(&Proc_785170, 0, node, (void*)GlobalScriptsArray[171]);
			return;
		}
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
		t->PopFromCallstack();
	}

	// Native 0x7842A0 (local-only proc, AddLocal x3: tEntity
	// local0, tINTEGER local1, tINTEGER local2), 0x7842A0-
	// 0x7847F1 ret, jump table @0x7847F4 states 0..7 ->
	// 7842DB, 784360, 784475, 7844BE, 7845C5, 78478D, 78465D x2
	// (read from the table dwords); int3 pad to 0x784820.
	// edi = frame node, esi = locals base (native esi reloads
	// between blocks are the CurrentLocalSlot base).
	// Purpose: the time-scale easing thread (installed by
	// Proc_784FB0/Proc_785170/Proc_784820 via PushToCallStack and
	// by the 0x2A4/0x2A5/0x378 states via StoreMethodInformation):
	// state 0 adjusts by 3, then branches on Cache params+0x854
	// vs 0.5f (@0x9B37C8) and the scene m_TimeMultiplier vs 0.5f:
	// 854<0.5 and scene>=0.5 runs LoopA (TriggerGlobalScript
	// 0x371 per Cache params+0x3BC list element whose 0xBCD poll
	// is nonzero, gate 1 between), scene<0.5 skips straight to
	// the tail gate; 854>=0.5 and scene>=0.5 runs LoopB (0x370,
	// gate 3), scene>=0.5 the other way sends -6 {0.1f,-1,frame
	// +4,-1} to Cache29C (gate 4). LoopA's epilogue (when Cache
	// params+0x868 is set) sends -6 {0.1f,-1,frame+8,-1}, gates
	// 2, journals 0x1FA and clears 868. The tail computes
	// Cache858 = (Cache854 - sceneTM) / Cache85C (journal 0x1F6),
	// gates 7, decrements Cache85C by Scene::RealTimePassed
	// (clamped at 0, journal 0x1F7 x2 on clamp), applies
	// sceneTM + Cache858*RealTimePassed*Cache850 via
	// SetTimeMultiplier (@0x70EE70); while Cache85C is nonzero
	// and not NaN it restores TM=Cache854, self-installs via
	// StoreMethodInformation @0x48CDF0 (a2=-1) and gates 5,
	// finally parking at state 6 frame-wait (+1). Pop tail
	// decrements the stack by 3.
	static void Proc_7842A0(ScriptThread* t)
	{
		Trace("[master_control_time_ctrl] thread 0x7842a0\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		bool restoreTime = false;
		auto popTail = [&]() {
			t->DecrementStackSize();
			t->DecrementStackSize();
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
		auto framePark6 = [&]() {
			t->SetCurrentStackState(6);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		//  Loop A (trigger 0x371, gate 1) and Loop B (trigger
		//  0x370, gate 3) share this shape: journal 0xCF on
		//  Cache, local index++ from -1, poll property 0xBCD on
		//  each Cache params+0x3BC list element into local0 and
		//  TriggerGlobalScript on the nonzero poll result.
		auto runLoop = [&](const int indexSlot, const int triggerId, const int gateIndex) -> bool {
			t->CurrentLocalSlot(indexSlot) = -1;
			for (;;)
			{
				Marker(CacheScriptNode, 0xcf);
				int& idx = t->CurrentLocalSlot(indexSlot);
				++idx;
				if (idx >= ListCount65(ParamWord(CacheScriptNode, 0x3bc)))
					break;
				const uint32_t elemWord = ListIndex65(ParamWord(CacheScriptNode, 0x3bc), idx);
				t->CurrentLocalSlot(0) = (int)elemWord;
				uint32_t outWord = 0;
				PollWord_86A6A0((Node*)(uintptr_t)elemWord, 0xbcd, outWord);
				if (outWord != 0)
				{
					uint32_t outWord2 = 0;
					PollWord_86A6A0((Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(0), 0xbcd, outWord2);
					if (Node* const target = (Node*)(uintptr_t)outWord2)
						if (IsRegisteredNode(target))
							target->TriggerGlobalScript(triggerId, nullptr);
					if (!gate(gateIndex))
						return false;
				}
			}
			return true;
		};
		if (state < 0 || state > 7)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto blockInit;
		case 1: goto blockGate1;
		case 2: goto blockGate2Entry;
		case 3: goto blockGate3;
		case 4: goto blockGate4;
		case 5: goto blockGate5;
		case 6:
		case 7: goto blockGate7;
		}
	blockInit:
		t->AdjustStackSize(3);
		if (0.5f > ParamFloat(CacheScriptNode, 0x854))
		{
			Node* const scene = SceneNode(node);
			const float sceneTm = scene ? static_cast<Scene*>(scene)->m_TimeMultiplier : 0.0f;
			if (sceneTm < 0.5f)
				goto blockTail;
			if (!runLoop(1, 0x371, 1))
				return;
			goto blockLoopAEpilogue;
		}
		{
			Node* const scene = SceneNode(node);
			const float sceneTm = scene ? static_cast<Scene*>(scene)->m_TimeMultiplier : 0.0f;
			if (0.5f < sceneTm)
				goto blockSend575;
			if (!runLoop(2, 0x370, 3))
				return;
			goto blockTail;
		}
	blockGate1:
		if (!gate(1))
			return;
		if (!runLoop(1, 0x371, 1))
			return;
	blockLoopAEpilogue:
		if (ParamWord(CacheScriptNode, 0x868) != 0)
		{
			uint32_t buf[4] = { 0x3dccccddu, 0xbf800000u, ParamWord(node, 0x8), 0xbf800000u };
			SendScript(Cache29C(), -6, buf);
			if (!gate(2))
				return;
			Marker(CacheScriptNode, 0x1fa);
			SetParamWord(CacheScriptNode, 0x868, 0);
		}
		goto blockTail;
	blockGate2Entry:
		if (!gate(2))
			return;
		Marker(CacheScriptNode, 0x1fa);
		SetParamWord(CacheScriptNode, 0x868, 0);
		goto blockTail;
	blockGate3:
		if (!gate(3))
			return;
		if (!runLoop(2, 0x370, 3))
			return;
		goto blockTail;
	blockSend575:
		{
			uint32_t buf[4] = { 0x3dccccddu, 0xbf800000u, ParamWord(node, 0x4), 0xbf800000u };
			SendScript(Cache29C(), -6, buf);
		}
	blockGate4:
		if (!gate(4))
			return;
	blockTail:
		{
			const float cache854 = ParamFloat(CacheScriptNode, 0x854);
			Node* const scene = SceneNode(node);
			const float sceneTm = scene ? static_cast<Scene*>(scene)->m_TimeMultiplier : 0.0f;
			Marker(CacheScriptNode, 0x1f6);
			SetParamFloat(CacheScriptNode, 0x858, (cache854 - sceneTm) / ParamFloat(CacheScriptNode, 0x85c));
		}
	blockGate7:
		if (!gate(7))
			return;
		{
			const float rest = ParamFloat(CacheScriptNode, 0x85c) - Scene::RealTimePassed;
			Marker(CacheScriptNode, 0x1f7);
			SetParamFloat(CacheScriptNode, 0x85c, rest);
			if (ParamFloat(CacheScriptNode, 0x85c) <= 0.0f)
			{
				Marker(CacheScriptNode, 0x1f7);
				SetParamFloat(CacheScriptNode, 0x85c, 0.0f);
			}
		}
		{
			Node* const scene = SceneNode(node);
			Node* const scene2 = SceneNode(node);
			const float sceneTm = scene2 ? static_cast<Scene*>(scene2)->m_TimeMultiplier : 0.0f;
			const float value = ParamFloat(CacheScriptNode, 0x858) * Scene::RealTimePassed
				* ParamFloat(CacheScriptNode, 0x850) + sceneTm;
			if (scene)
				static_cast<Scene*>(scene)->SetTimeMultiplier(value);
		}
		restoreTime = (ParamFloat(CacheScriptNode, 0x85c) == 0.0f);
		if (restoreTime)
		{
			Node* const scene = SceneNode(node);
			if (scene)
				static_cast<Scene*>(scene)->SetTimeMultiplier(ParamFloat(CacheScriptNode, 0x854));
			if (t)
				t->StoreMethodInformation(&Proc_7842A0, -1, &Proc_7842A0, node, nullptr);
		}
		else if (state != 5)
		{
			framePark6();
			return;
		}
	blockGate5:
		if (!gate(5))
			return;
		framePark6();
	}

	// Native 0x784820 (local-only proc, AddLocal x1 tTRUTH
	// local0), 0x784820-0x784D0D ret, jump table @0x784D10
	// states 0..10 -> 78484F, 78497B x2, 7849F9, 784AA8, 784AE6,
	// 784BD0, 784C4B, 784CAE, 7849A0 x2 (read from the table
	// dwords); int3 pad to 0x784D40. ebx = frame node,
	// edi = locals base.
	// Purpose: the mode-gate easing proc (installed by
	// Proc_785170 via StoreMethodInformation @0x48CDF0): state 0
	// adjusts by 1, picks the Cache854 scale from Cache850 by
	// the Common84->48 params+0x6C mode word (0x24: x0.07 when
	// Cache268 params+0xAC is set, x0.11 when clear; else
	// x0.1375; journal 0x1F5), sets Cache85C=0.2 (0x1F7),
	// Cache868=1 (0x1FA) and PushToCallStack(Proc_7842A0).
	// The common block (@0x7849C2) stores Proc_785170 over self
	// (gate 3) when Common84->4C params+0x10 == 6, sends -24
	// {1.0f} to Cache258 (buf0 nonzero: sends -26
	// {Common2B0 params+0xA8 * RealTimePassed} there, gate 4;
	// buf0 zero: stores Proc_785170, gate 5), then clears
	// local0 and branches on the Common84->48 mode word == 0x11
	// (Cache25C->38 clear sets Cache86C=1 with journal 0x1FB;
	// 86C set forces local0=0 and the final check, else sends
	// -10 {120,25} to Common84->28, gate 6, and sets local0=1
	// when the Common84->28->28 word is nonzero) or != 0x11
	// (Common84 params+0x64->8 nonzero forces local0=1, else
	// sends -12 {20.0f} to Common84->28, gate 7, same chain
	// test). Final check: local0==0 stores Proc_785170 (gate 8);
	// then frame-park at state 9. Pop tail decrements by 1.
	static void Proc_784820(ScriptThread* t)
	{
		Trace("[master_control_time_ctrl] thread 0x784820\n");
		Node* const node = t->CurrentCallStackNode();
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
		auto framePark9 = [&]() {
			t->SetCurrentStackState(9);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state < 0 || state > 10)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto blockInit;
		case 1:
		case 2: goto blockGate2;
		case 3: goto blockGate3;
		case 4:
		case 5: goto blockSendGate45;
		case 6: goto blockGate6;
		case 7: goto blockGate7;
		case 8: goto blockGate8;
		case 9:
		case 10: goto blockGate10;
		}
	blockInit:
		t->AdjustStackSize(1);
		{
			const uint32_t mode = ParamWord(ParamNode(Common84(), 0x48), 0x6c);
			if (mode == 0x24)
			{
				const uint32_t ac = ParamWord(ParamNode(CacheScriptNode, 0x268), 0xac);
				const float scaled = ParamFloat(CacheScriptNode, 0x850) * (ac != 0 ? 0.07f : 0.11f);
				Marker(CacheScriptNode, 0x1f5);
				SetParamFloat(CacheScriptNode, 0x854, scaled);
			}
			else
			{
				const float scaled = ParamFloat(CacheScriptNode, 0x850) * 0.1375f;
				Marker(CacheScriptNode, 0x1f5);
				SetParamFloat(CacheScriptNode, 0x854, scaled);
			}
		}
		Marker(CacheScriptNode, 0x1f7);
		SetParamFloat(CacheScriptNode, 0x85c, 0.2f);
		Marker(CacheScriptNode, 0x1fa);
		SetParamWord(CacheScriptNode, 0x868, 1);
		t->SetCurrentStackState(1);
		t->PushToCallStack(&Proc_7842A0, 0, node, (void*)GlobalScriptsArray[171]);
		return;
	blockGate2:
		if (!gate(2))
			return;
		goto blockCommon;
	blockGate10:
		if (!gate(10))
			return;
	blockCommon:
		if (ParamWord(ParamNode(Common84(), 0x4c), 0x10) == 6)
		{
			t->StoreMethodInformation(&Proc_784820, -1, &Proc_785170, node,
			                          (Scriptbaked*)GlobalScriptsArray[171]);
		blockGate3:
			if (!gate(3))
				return;
		}
	blockSendGate45:
		if (state == 4)
		{
			if (!gate(4))
				return;
		}
		else if (state == 5)
		{
			if (!gate(5))
				return;
		}
		else
		{
			uint32_t buf[1] = { 0x3f800000u };
			SendScript(ParamNode(CacheScriptNode, 0x258), -24, buf);
			if (buf[0] != 0)
			{
				const float value = ParamFloat(ParamNode(Common84(), 0x2b0), 0xa8) * Scene::RealTimePassed;
				uint32_t buf2[1] = { *reinterpret_cast<const uint32_t*>(&value) };
				SendScript(ParamNode(CacheScriptNode, 0x258), -26, buf2);
				if (!gate(4))
					return;
			}
			else
			{
				t->StoreMethodInformation(&Proc_784820, -1, &Proc_785170, node,
				                          (Scriptbaked*)GlobalScriptsArray[171]);
				if (!gate(5))
					return;
			}
		}
		t->CurrentLocalSlot(0) = 0;
		if (ParamWord(ParamNode(Common84(), 0x48), 0x6c) == 0x11)
		{
			if (ParamWord(ParamNode(CacheScriptNode, 0x25c), 0x38) == 0)
			{
				Marker(CacheScriptNode, 0x1fb);
				SetParamWord(CacheScriptNode, 0x86c, 1);
			}
			if (ParamWord(CacheScriptNode, 0x86c) != 0)
			{
				t->CurrentLocalSlot(0) = 0;
				goto blockFinalCheck;
			}
			{
				uint32_t buf[2] = { 0x42f00000u, 0x41c80000u };
				SendScript(ParamNode(Common84(), 0x28), -10, buf);
			}
		blockGate6:
			if (!gate(6))
				return;
			if (ParamWord(ParamNode(Common84(), 0x28), 0x28) != 0)
				t->CurrentLocalSlot(0) = 1;
			goto blockFinalCheck;
		}
		else
		{
			if (ParamWord(ParamNode(Common84(), 0x64), 0x8) != 0)
			{
				t->CurrentLocalSlot(0) = 1;
				goto blockFinalCheck;
			}
			{
				uint32_t buf[1] = { 0x41a00000u };
				SendScript(ParamNode(Common84(), 0x28), -12, buf);
			}
		blockGate7:
			if (!gate(7))
				return;
			if (ParamWord(ParamNode(Common84(), 0x28), 0x28) != 0)
				t->CurrentLocalSlot(0) = 1;
		}
	blockFinalCheck:
		if (t->CurrentLocalSlot(0) == 0)
		{
			t->StoreMethodInformation(&Proc_784820, -1, &Proc_785170, node,
			                          (Scriptbaked*)GlobalScriptsArray[171]);
		blockGate8:
			if (!gate(8))
				return;
		}
		framePark9();
		return;
	blockGate9Unused:
		framePark9();
	}

	// Native 0x785170 (local-only proc, AddLocal x2: tTRUTH
	// local0, tTRUTH local1), 0x785170-0x785511 ret, jump table
	// @0x785514 states 0..8 -> 78519F, 78522E x2, 7852B7, 7853AC,
	// 78541A, 7854B0, 785253 x2 (read from the table dwords);
	// int3 pad to 0x785540. ebx = frame node, edi = locals.
	// Purpose: the sibling mode gate (installed by Proc_785540
	// via PushToCallStack and by Proc_784820 via
	// StoreMethodInformation): state 0 adjusts by 2, copies
	// Cache850 into Cache854 (journal 0x1F5), Cache85C=0.1
	// (0x1F7), state=1 and PushToCallStack(Proc_7842A0). The
	// common block triggers 0x1B8 on the frame node (gate 3)
	// when the Common84->48 mode word is 0 or 0x37, then: mode
	// word == 6 on Common84->4C params+0x10 parks at state 7;
	// local0 cleared, mode 0x11 branch (Cache25C->38 clear sets
	// local1=1; Cache86C set forces local0=0 to the final check,
	// else sends -10 {120,25} to Common84->28, gate 4, chain
	// test sets local0) or other modes (send -12 {20.0f} to
	// Common84->28, gate 5, chain test). Final check: local0
	// nonzero sends -24 {50.0f} to Cache258; a nonzero buf0
	// stores Proc_784820 over self @0x48CDF0 (gate 6). Parks at
	// state 7 frame-wait. Pop tail decrements by 2.
	static void Proc_785170(ScriptThread* t)
	{
		Trace("[master_control_time_ctrl] thread 0x785170\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			t->DecrementStackSize();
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
		auto framePark7 = [&]() {
			t->SetCurrentStackState(7);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state < 0 || state > 8)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto blockInit;
		case 1:
		case 2: goto blockGate2;
		case 3: goto blockGate3;
		case 4: goto blockGate4;
		case 5: goto blockGate5;
		case 6: goto blockFinalCheck;
		case 7:
		case 8: goto blockGate8;
		}
	blockInit:
		t->AdjustStackSize(2);
		{
			const float v850 = ParamFloat(CacheScriptNode, 0x850);
			Marker(CacheScriptNode, 0x1f5);
			SetParamFloat(CacheScriptNode, 0x854, v850);
		}
		Marker(CacheScriptNode, 0x1f7);
		SetParamFloat(CacheScriptNode, 0x85c, 0.1f);
		t->SetCurrentStackState(1);
		t->PushToCallStack(&Proc_7842A0, 0, node, (void*)GlobalScriptsArray[171]);
		return;
	blockGate2:
		if (!gate(2))
			return;
		goto blockCommon;
	blockGate8:
		if (!gate(8))
			return;
	blockCommon:
		if (ParamWord(ParamNode(Common84(), 0x48), 0x6c) == 0
			|| ParamWord(ParamNode(Common84(), 0x48), 0x6c) == 0x37)
		{
			if (node)
				node->TriggerGlobalScript(0x1b8, nullptr);
		blockGate3:
			if (!gate(3))
				return;
		}
		if (ParamWord(ParamNode(Common84(), 0x4c), 0x10) == 6)
		{
			framePark7();
			return;
		}
		t->CurrentLocalSlot(0) = 0;
		if (ParamWord(ParamNode(Common84(), 0x48), 0x6c) == 0x11)
		{
			if (ParamWord(ParamNode(CacheScriptNode, 0x25c), 0x38) == 0)
				t->CurrentLocalSlot(1) = 1;
			if (ParamWord(CacheScriptNode, 0x86c) != 0)
			{
				t->CurrentLocalSlot(0) = 0;
				goto blockFinalCheck;
			}
			{
				uint32_t buf[2] = { 0x42f00000u, 0x41c80000u };
				SendScript(ParamNode(Common84(), 0x28), -10, buf);
			}
		blockGate4:
			if (!gate(4))
				return;
			if (ParamWord(ParamNode(Common84(), 0x28), 0x28) != 0)
				t->CurrentLocalSlot(0) = 1;
			goto blockFinalCheck;
		}
		{
			uint32_t buf[1] = { 0x41a00000u };
			SendScript(ParamNode(Common84(), 0x28), -12, buf);
		}
	blockGate5:
		if (!gate(5))
			return;
		if (ParamWord(ParamNode(Common84(), 0x28), 0x28) != 0)
			t->CurrentLocalSlot(0) = 1;
	blockFinalCheck:
		if (state == 6)
		{
			if (!gate(6))
				return;
		}
		else if (t->CurrentLocalSlot(0) != 0)
		{
			uint32_t buf[1] = { 0x42480000u };
			SendScript(ParamNode(CacheScriptNode, 0x258), -24, buf);
			if (buf[0] != 0)
			{
				if (t)
					t->StoreMethodInformation(&Proc_785170, -1, &Proc_784820, node,
					                          (Scriptbaked*)GlobalScriptsArray[171]);
				if (!gate(6))
					return;
			}
		}
		framePark7();
	}

	// Native 0x784FB0 (local-only proc, AddLocal x1 null),
	// 0x784FB0-0x78514D ret (tail jmp PopFromCallstack), jump
	// table @0x785154 states 0..6 -> 784FCE, 784FF7 x2, 78508A x2,
	// 78512B x2 (read from the table dwords); int3 pad to
	// 0x785170.
	// Purpose: the timed one-shot proc installed by the 0x377
	// states: state 0 frame-parks at state 1 (no stack adjust,
	// null local); states 1/2 gate(2) then set Cache854=0.01
	// (journal 0x1F5) and Cache85C=0.15 (0x1F7), state=3 and
	// PushToCallStack(Proc_7842A0); states 3/4 gate(4) then
	// Cache854=Cache850 (0x1F5), Cache85C=1.15 (0x1F7), state=5
	// and PushToCallStack(Proc_7842A0); states 5/6 gate(6) then
	// pop. Pop tail is PopFromCallstack only.
	static void Proc_784FB0(ScriptThread* t)
	{
		Trace("[master_control_time_ctrl] thread 0x784fb0\n");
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
		if (state < 0 || state > 6)
		{
			t->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			t->SetCurrentStackState(1);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
		if (state == 1 || state == 2)
		{
			if (!gate(2))
				return;
			Marker(CacheScriptNode, 0x1f5);
			SetParamFloat(CacheScriptNode, 0x854, 0.01f);
			Marker(CacheScriptNode, 0x1f7);
			SetParamFloat(CacheScriptNode, 0x85c, 0.15f);
			t->SetCurrentStackState(3);
			t->PushToCallStack(&Proc_7842A0, 0, node, (void*)GlobalScriptsArray[171]);
			return;
		}
		if (state == 3 || state == 4)
		{
			if (!gate(4))
				return;
			const float v850 = ParamFloat(CacheScriptNode, 0x850);
			Marker(CacheScriptNode, 0x1f5);
			SetParamFloat(CacheScriptNode, 0x854, v850);
			Marker(CacheScriptNode, 0x1f7);
			SetParamFloat(CacheScriptNode, 0x85c, 1.15f);
			t->SetCurrentStackState(5);
			t->PushToCallStack(&Proc_7842A0, 0, node, (void*)GlobalScriptsArray[171]);
			return;
		}
		// states 5/6
		if (!gate(6))
			return;
		t->PopFromCallstack();
	}

	// Native 0x783E30 (method id 0x13A, thread Proc_783D00).
	// Purpose: begin the time-scale setup: journal 0x1F4 on
	// Cache, Cache854 = 1.0f, install Proc_783D70 over
	// Proc_783D00 via StoreMethodInformation @0x48CE10 (a2=0;
	// CurrentScriptNode, Global[171]); Decrease tail jmp.
	static void State_783E30(ScriptThread* t, void*)
	{
		Trace("[master_control_time_ctrl] state 0x783e30\n");
		Marker(CacheScriptNode, 0x1f4);
		SetParamFloat(CacheScriptNode, 0x854, 1.0f);
		if (t)
			t->StoreMethodInformation(&Proc_783D00, 0, &Proc_783D70, ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[171]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x784D40 (method id 0x11E, thread Proc_783D70).
	// Purpose: install Proc_783E90 over Proc_783D70 via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[171]); Decrease tail jmp.
	static void State_784D40(ScriptThread* t, void*)
	{
		Trace("[master_control_time_ctrl] state 0x784d40\n");
		if (t)
			t->StoreMethodInformation(&Proc_783D70, -1, &Proc_783E90, ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[171]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x784270 (method id 0x11F, thread Proc_783E90).
	// Purpose: install Proc_783D70 over Proc_783E90 via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[171]); Decrease tail jmp.
	static void State_784270(ScriptThread* t, void*)
	{
		Trace("[master_control_time_ctrl] state 0x784270\n");
		if (t)
			t->StoreMethodInformation(&Proc_783E90, -1, &Proc_783D70, ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[171]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x783FF0 (method id 0x374, thread Proc_783E90).
	// Purpose: self-install Proc_783E90 via StoreMethodInformation
	// @0x48CDF0 (a2=-1; CurrentScriptNode, Global[171]);
	// Decrease tail jmp.
	static void State_783FF0(ScriptThread* t, void*)
	{
		Trace("[master_control_time_ctrl] state 0x783ff0\n");
		if (t)
			t->StoreMethodInformation(&Proc_783E90, -1, &Proc_783E90, ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[171]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x783F90 (method id 0x2A3, thread Proc_783E90).
	// Purpose: journal 0x1F4 on Cache, store *args float into
	// Cache854, TriggerGlobalScript(0x1B8, nullptr) on the
	// current node; Decrease tail jmp.
	static void State_783F90(ScriptThread* t, void* args)
	{
		Trace("[master_control_time_ctrl] state 0x783f90\n");
		const float value = ArgFloat(args, 0);
		Marker(CacheScriptNode, 0x1f4);
		SetParamFloat(CacheScriptNode, 0x854, value);
		if (Node* const node = ScriptThread::CurrentScriptNode)
			node->TriggerGlobalScript(0x1b8, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x784240 (method id 0x375, thread Proc_783E90).
	// Purpose: journal 0x1FB on Cache, store *args word into
	// Cache86C; Decrease tail jmp.
	static void State_784240(ScriptThread* t, void* args)
	{
		Trace("[master_control_time_ctrl] state 0x784240\n");
		Marker(CacheScriptNode, 0x1fb);
		SetParamWord(CacheScriptNode, 0x86c, ArgWord(args));
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x784D70 (method id 0x2A4, thread Proc_783E90).
	// Purpose: when args float[1] > 0: journal 0x1F5 and store
	// args[0] into Cache854, journal 0x1F7 and store args[1]
	// into Cache85C, journal 0x1FA and store (args[2]==0) into
	// Cache868, install Proc_7842A0 over Proc_783E90 via
	// StoreMethodInformation @0x48CE10; Decrease tail.
	static void State_784D70(ScriptThread* t, void* args)
	{
		Trace("[master_control_time_ctrl] state 0x784d70\n");
		if (ArgFloat(args, 1) > 0.0f)
		{
			Marker(CacheScriptNode, 0x1f5);
			SetParamFloat(CacheScriptNode, 0x854, ArgFloat(args, 0));
			Marker(CacheScriptNode, 0x1f7);
			SetParamFloat(CacheScriptNode, 0x85c, ArgFloat(args, 1));
			const uint32_t latch = ArgWord(args ? static_cast<uint32_t*>(args) + 2 : nullptr) == 0 ? 1 : 0;
			Marker(CacheScriptNode, 0x1fa);
			SetParamWord(CacheScriptNode, 0x868, latch);
			if (t)
				t->StoreMethodInformation(&Proc_783E90, 0, &Proc_7842A0, ScriptThread::CurrentScriptNode,
				                          (Scriptbaked*)GlobalScriptsArray[171]);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x784E50 (method id 0x2A5, thread Proc_783E90).
	// Purpose: when Cache864 is clear: journal 0x1F5, copy
	// Cache850 into Cache854, journal 0x1F7, Cache85C=0.1f,
	// install Proc_7842A0 over Proc_783E90 via
	// StoreMethodInformation @0x48CE10; Decrease tail.
	static void State_784E50(ScriptThread* t, void*)
	{
		Trace("[master_control_time_ctrl] state 0x784e50\n");
		if (ParamWord(CacheScriptNode, 0x864) == 0)
		{
			Marker(CacheScriptNode, 0x1f5);
			SetParamFloat(CacheScriptNode, 0x854, ParamFloat(CacheScriptNode, 0x850));
			Marker(CacheScriptNode, 0x1f7);
			SetParamFloat(CacheScriptNode, 0x85c, 0.1f);
			if (t)
				t->StoreMethodInformation(&Proc_783E90, 0, &Proc_7842A0, ScriptThread::CurrentScriptNode,
				                          (Scriptbaked*)GlobalScriptsArray[171]);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x784EF0 (method id 0x378, thread Proc_783DE0).
	// Purpose: when Cache864 is clear and args float[1] > 0:
	// journal 0x1F5, store args[0] into Cache854, journal
	// 0x1F7, store args[1] into Cache85C, install Proc_7842A0
	// over Proc_783DE0 via StoreMethodInformation @0x48CDF0;
	// Decrease tail.
	static void State_784EF0(ScriptThread* t, void* args)
	{
		Trace("[master_control_time_ctrl] state 0x784ef0\n");
		if (ParamWord(CacheScriptNode, 0x864) == 0 && ArgFloat(args, 1) > 0.0f)
		{
			Marker(CacheScriptNode, 0x1f5);
			SetParamFloat(CacheScriptNode, 0x854, ArgFloat(args, 0));
			Marker(CacheScriptNode, 0x1f7);
			SetParamFloat(CacheScriptNode, 0x85c, ArgFloat(args, 1));
			if (t)
				t->StoreMethodInformation(&Proc_783DE0, -1, &Proc_7842A0, ScriptThread::CurrentScriptNode,
				                          (Scriptbaked*)GlobalScriptsArray[171]);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x785730 (method id 0x376, thread Proc_783E90).
	// Purpose: when Cache864 is clear, install Proc_785540 over
	// Proc_783E90 via StoreMethodInformation @0x48CE10;
	// Decrease tail.
	static void State_785730(ScriptThread* t, void*)
	{
		Trace("[master_control_time_ctrl] state 0x785730\n");
		if (ParamWord(CacheScriptNode, 0x864) == 0 && t)
			t->StoreMethodInformation(&Proc_783E90, 0, &Proc_785540, ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[171]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x784020 (method id 0x1B8, thread Proc_783E90).
	// Purpose: when Cache864 is set, Decrease immediately.
	// Else send -6 {0.1f, -1.0f, frame-params+4, -1.0f} to
	// Cache29C; bail to Decrease on a gained saved callstack.
	// When the scene m_TimeMultiplier >= 0.5f (@0x9B37C8), sweep
	// the Cache params+0x3BC list (journal 0xCF per pass, local1
	// index): poll 0xBCD on each element (local0), nonzero
	// re-poll on local0 and TriggerGlobalScript(0x370) on the
	// result, bailing to Decrease on a saved callstack. Then
	// SetTimeMultiplier(Cache850) on the scene, journal 0x1F5,
	// copy Cache850 into Cache854, and install Proc_783DE0 over
	// Proc_783E90 via StoreMethodInformation @0x48CE10;
	// Decrease tail (also the early-bail target).
	static void State_784020(ScriptThread* t, void*)
	{
		Trace("[master_control_time_ctrl] state 0x784020\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(CacheScriptNode, 0x864) == 0)
		{
			uint32_t buf[4] = { 0x3dccccddu, 0xbf800000u, ParamWord(node, 0x4), 0xbf800000u };
			SendScript(Cache29C(), -6, buf);
			if (t && !t->HasSavedCallStack())
			{
				Node* const scene = SceneNode(node);
				const float sceneTm = scene ? static_cast<Scene*>(scene)->m_TimeMultiplier : 0.0f;
				if (!(0.5f < sceneTm))
				{
					if (t)
						t->CurrentLocalSlot(1) = -1;
					for (;;)
					{
						Marker(CacheScriptNode, 0xcf);
						int& idx = t->CurrentLocalSlot(1);
						++idx;
						if (idx >= ListCount65(ParamWord(CacheScriptNode, 0x3bc)))
							break;
						const uint32_t elemWord = ListIndex65(ParamWord(CacheScriptNode, 0x3bc), idx);
						if (t)
							t->CurrentLocalSlot(0) = (int)elemWord;
						uint32_t outWord = 0;
						PollWord_86A6A0((Node*)(uintptr_t)elemWord, 0xbcd, outWord);
						if (outWord != 0)
						{
							uint32_t outWord2 = 0;
							PollWord_86A6A0((Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(0), 0xbcd, outWord2);
							if (Node* const target = (Node*)(uintptr_t)outWord2)
								if (IsRegisteredNode(target))
									target->TriggerGlobalScript(0x370, nullptr);
							if (t && t->HasSavedCallStack())
							{
								if (t)
									t->DecreaseStateMessageCount();
								return;
							}
						}
					}
				}
				Node* const scene2 = SceneNode(node);
				if (scene2)
					static_cast<Scene*>(scene2)->SetTimeMultiplier(ParamFloat(CacheScriptNode, 0x850));
				Marker(CacheScriptNode, 0x1f5);
				SetParamFloat(CacheScriptNode, 0x854, ParamFloat(CacheScriptNode, 0x850));
				if (t)
					t->StoreMethodInformation(&Proc_783E90, 0, &Proc_783DE0, node,
					                          (Scriptbaked*)GlobalScriptsArray[171]);
			}
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7855A0 (method id 0x1B8, thread Proc_785540).
	// Purpose: when Cache864 is clear: journal 0x1F5, copy
	// Cache850 into Cache854, journal 0x1F7, Cache85C=0.1f,
	// journal 0x5C on the Common84->68 node and set its
	// params+0x290 = 2.0f (@0x9B363C), install Proc_7842A0 over
	// Proc_785540 via StoreMethodInformation @0x48CDF0;
	// Decrease tail.
	static void State_7855A0(ScriptThread* t, void*)
	{
		Trace("[master_control_time_ctrl] state 0x7855a0\n");
		if (ParamWord(CacheScriptNode, 0x864) == 0)
		{
			Marker(CacheScriptNode, 0x1f5);
			SetParamFloat(CacheScriptNode, 0x854, ParamFloat(CacheScriptNode, 0x850));
			Marker(CacheScriptNode, 0x1f7);
			SetParamFloat(CacheScriptNode, 0x85c, 0.1f);
			if (Node* const target = ParamNode(Common84(), 0x68))
			{
				target->_86B4B0(0x5c);
				SetParamFloat(target, 0x290, 2.0f);
			}
			if (t)
				t->StoreMethodInformation(&Proc_785540, -1, &Proc_7842A0, ScriptThread::CurrentScriptNode,
				                          (Scriptbaked*)GlobalScriptsArray[171]);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x785680 (method id 0x377, thread Proc_785540) and
	// 0x785770 (method id 0x377, thread Proc_783DE0) share one
	// guard shape. Purpose (785680): when Cache864 is clear,
	// the Cache254->30 params+0xD4 word is clear, args float[0]
	// is in (0, 1.0]: journal 0x1F8 on Cache, store args[0]
	// into Cache860, install Proc_784FB0 over Proc_785540 via
	// StoreMethodInformation @0x48CE10; Decrease tail.
	// Purpose (785770): identical, installing Proc_784FB0 over
	// Proc_783DE0 via @0x48CDF0 (a2=-1).
	static void State_785680(ScriptThread* t, void* args)
	{
		Trace("[master_control_time_ctrl] state 0x785680\n");
		if (ParamWord(CacheScriptNode, 0x864) == 0
			&& ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x30), 0xd4) == 0
			&& ArgFloat(args, 0) > 0.0f && !(1.0f < ArgFloat(args, 0)))
		{
			Marker(CacheScriptNode, 0x1f8);
			SetParamFloat(CacheScriptNode, 0x860, ArgFloat(args, 0));
			if (t)
				t->StoreMethodInformation(&Proc_785540, 0, &Proc_784FB0, ScriptThread::CurrentScriptNode,
				                          (Scriptbaked*)GlobalScriptsArray[171]);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x785770 (method id 0x377, thread Proc_783DE0).
	// Purpose: see State_785680; this variant installs
	// Proc_784FB0 over Proc_783DE0 via @0x48CDF0 (a2=-1).
	static void State_785770(ScriptThread* t, void* args)
	{
		Trace("[master_control_time_ctrl] state 0x785770\n");
		if (ParamWord(CacheScriptNode, 0x864) == 0
			&& ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x30), 0xd4) == 0
			&& ArgFloat(args, 0) > 0.0f && !(1.0f < ArgFloat(args, 0)))
		{
			Marker(CacheScriptNode, 0x1f8);
			SetParamFloat(CacheScriptNode, 0x860, ArgFloat(args, 0));
			if (t)
				t->StoreMethodInformation(&Proc_783DE0, -1, &Proc_784FB0, ScriptThread::CurrentScriptNode,
				                          (Scriptbaked*)GlobalScriptsArray[171]);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_time_ctrl", "Node", false, true);

		inst->AddMember(0xbca, (char*)"0.150000", 0);
		inst->AddMember(0xbcb, (char*)"1.000000", 0);
		inst->AddMember(0xbcc, nullptr, 0);

		inst->AddMethod(0x11e, &Proc_783D70, &State_784D40);
		inst->AddMethod(0x11f, &Proc_783E90, &State_784270);
		inst->AddMethod(0x13a, &Proc_783D00, &State_783E30);
		inst->AddMethod(0x1b8, &Proc_785540, &State_7855A0);
		inst->AddMethod(0x1b8, &Proc_783E90, &State_784020);
		inst->AddMethod(0x2a3, &Proc_783E90, &State_783F90);
		inst->AddMethod(0x2a4, &Proc_783E90, &State_784D70);
		inst->AddMethod(0x2a5, &Proc_783E90, &State_784E50);
		inst->AddMethod(0x374, &Proc_783E90, &State_783FF0);
		inst->AddMethod(0x375, &Proc_783E90, &State_784240);
		inst->AddMethod(0x376, &Proc_783E90, &State_785730);
		inst->AddMethod(0x377, &Proc_785540, &State_785680);
		inst->AddMethod(0x377, &Proc_783DE0, &State_785770);
		inst->AddMethod(0x378, &Proc_783DE0, &State_784EF0);

		inst->AddLocal(&Proc_783D00, nullptr);
		inst->AddLocal(&Proc_783D70, nullptr);
		inst->AddLocal(&Proc_783E90, tEntity);
		inst->AddLocal(&Proc_783E90, tINTEGER);
		inst->AddLocal(&Proc_783DE0, nullptr);
		inst->AddLocal(&Proc_784FB0, nullptr);
		inst->AddLocal(&Proc_7842A0, tEntity);
		inst->AddLocal(&Proc_7842A0, tINTEGER);
		inst->AddLocal(&Proc_7842A0, tINTEGER);
		inst->AddLocal(&Proc_785170, tTRUTH);
		inst->AddLocal(&Proc_785170, tTRUTH);
		inst->AddLocal(&Proc_784820, tTRUTH);
		inst->AddLocal(&Proc_785540, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

master_control_time_ctrl::Create();
