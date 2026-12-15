// master_control_rewind_ctrl script class.
//
// Native ctor 0x767750 in TOD-GOG.exe (the
// "master_control_rewind_ctrl" string at 0x9C6EF4 is pushed at
// 0x76777B and Scriptbaked ctor 0x48A530 is called at 0x767782 with
// ("master_control_rewind_ctrl" @0x9C6EF4, "Node" @0x9BDE64, 0, 1));
// field_60 is stored at 0x76779B: movl $0x767060,0x60(%esi)). Then
// 1 AddMember call (0x48AF10; 0xC5E, "false" @0x9B36E4, 0), 6
// AddMethod calls (0x48A690; push order per triple is state,
// thread, id) and 5 AddLocal calls (0x48A700; push order is type,
// proc). Local types are the DataType* globals the ctor loads:
// [0xA3CEE0]=tEntity; an immediate 0 is passed null.
//
// Registration shape: 6 methods (0x11E, 0x11F, 0x13A, 0x2BE, 0x3C6,
// 0x3C7). Unique thread handlers (5): 0x767060 (field_60; methods
// 0x13A/0x2BE), 0x7670D0 (0x11E), 0x7671A0 (0x11F), 0x767120 (0x3C6)
// and 0x767290 (0x3C7). StoreMethodInformation wrappers verified
// in GOG: 0x48CE10 forwards with a2=0 and 0x48CDF0 with a2=-1 (both
// modelled with the repo StoreMethodInformation convention). The
// [0xA3BC78] Store argument is GlobalScriptsArray[309]
// (GetGlobalScriptById(134)).
//
// This file is the rewind on/off controller: Proc_767060 is the
// idle park, Proc_7670D0 and Proc_767120 are the identical plain
// sleep threads it hands between, Proc_7671A0 pushes Proc_767120,
// and Proc_767290 is the flush/reset driver (sends -49, zeroes the
// Cache260 node's position, fires scene triggers 0x44/0x45 and
// 0xE6 script triggers carrying Cache params+0x3D8 list elements
// 37/52, sleeping 0.3s/1.5s between phases); State_7675C0 (0x3C7)
// rewinds the Cache258 params+0x20 timer toward the Common2B0
// params+0xA4 bound. Native code dereferences the current node
// and params unchecked; null guards in this file are port-side.
// All 6 method handlers, all 5 thread handlers (including
// field_60 Proc_767060) and all 5 locals are ported below in
// native order.
class master_control_rewind_ctrl : public Scriptbaked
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
	// Purpose: float param word store by byte offset (Cache258
	// timer word in State_7675C0).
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
	// Purpose: scene node of a frame node (GetScene @0x88C570),
	// or null when unavailable.
	static Node* SceneNode(Node* node)
	{
		if (!node)
			return nullptr;
		Entity* const sceneEnt = node->GetScene();
		return sceneEnt ? static_cast<Node*>(sceneEnt) : nullptr;
	}
	// Purpose: journal marker on a node when present (native
	// _86B4B0 dereferences the node unchecked).
	static void Marker(Node* node, const uint32_t marker)
	{
		if (node)
			node->_86B4B0(marker);
	}
	// Purpose: Global[65] list(entity) element word via the repo
	// PerformOperation(10) convention (master_control_load_ctrl
	// EntityListIndexWord), for the Cache params+0x3D8 elements
	// Proc_767290 reads by raw [[list+4]+4 + index*elemSize]
	// addressing. Native immediates 0x94/0xD0 are the folded
	// index*4 byte offsets (indices 37 and 52, cf. deathpose's
	// Cache3D8 element 125 read).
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
	// Purpose: CallPropertySetter (@0x86A6C0) with port-side
	// guards (native dereferences m_ScriptEntity unchecked);
	// used by State_7675C0 to hand the current node's params+0x4
	// word to the frame's local0 node (property 0x1E8).
	static void CallSetter_86A6C0(Node* node, const int propertyId, const uint32_t* data)
	{
		if (node && IsRegisteredNode(node) && node->m_ScriptEntity)
			node->CallPropertySetter((unsigned short)propertyId, data);
	}

	// Native 0x767060 (field_60; thread handler for methods
	// 0x13A/0x2BE, AddLocal x1 null), 0x767060-0x7670C4 ret (tail
	// jmp PopFromCallstack), int3 pad to 0x7670D0; no jump table
	// (cmp/dec chain on [thread+0x40]+8 state).
	// Purpose: the idle park for the rewind controller between
	// installs: state 0 parks; states 1/2 gate pop(2) (-1 pops,
	// 1 returns, else parks); other states pop. Park: state=1,
	// Sleeping set / frame-wait clear, deadline -1
	// (MarkSleepingNoFrameWait precedent from
	// master_control_time_ctrl Proc_783D00, identical body).
	static void Proc_767060(ScriptThread* t)
	{
		Trace("[master_control_rewind_ctrl] thread 0x767060\n");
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

	// Native 0x7670D0 (thread handler for method 0x11E, AddLocal
	// x1 null), 0x7670D0-0x767103 ret (tail jmp PopFromCallstack),
	// int3 pad to 0x767120.
	// Purpose: the plain -1.0s sleep park: state 0 sets state=1
	// and sleeps -1.0s (SetSleepTime(-1,false) @0x48F2E0); states
	// 1/2 gate(2) (-1 pops, 1 returns, else pops); other states
	// pop. Identical twin of Proc_767120; kept separate because
	// the native addresses are the StoreMethodInformation keys.
	static void Proc_7670D0(ScriptThread* t)
	{
		Trace("[master_control_rewind_ctrl] thread 0x7670d0\n");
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

	// Native 0x767120 (thread handler for method 0x3C6, AddLocal
	// x1 null), 0x767120-0x767153 ret (tail jmp PopFromCallstack),
	// int3 pad to 0x767170.
	// Purpose: identical plain -1.0s sleep park as Proc_7670D0
	// (see there); the 0x3C6 state and Proc_7671A0 install this
	// address, so it stays a distinct function.
	static void Proc_767120(ScriptThread* t)
	{
		Trace("[master_control_rewind_ctrl] thread 0x767120\n");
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

	// Native 0x7671A0 (thread handler for method 0x11F, AddLocal
	// x1 null), 0x7671A0-0x7671FA ret (tail jmp PopFromCallstack),
	// int3 pad to 0x767200; edi = frame node.
	// Purpose: one-shot handover: state 0 (and states 1/2 after
	// gate(2) falls through) sets state=1 and
	// PushToCallStack(Proc_767120, 0, frame node, Global[309]);
	// gate(2) result 1 returns, -1 pops; other states pop.
	static void Proc_7671A0(ScriptThread* t)
	{
		Trace("[master_control_rewind_ctrl] thread 0x7671a0\n");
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
		}
		else if (state != 0)
		{
			t->PopFromCallstack();
			return;
		}
		t->SetCurrentStackState(1);
		t->PushToCallStack(&Proc_767120, 0, node, (void*)GlobalScriptsArray[309]);
	}

	// Native 0x767290 (thread handler for method 0x3C7, AddLocal
	// x1 tEntity local0), 0x767290-0x767590 ret, jump table
	// @0x767594 states 0..9 -> 7672B3, 76731C, 7673D5, 767416,
	// 767457, 767499 x2, 767544, 7674BF x2 (read from the table
	// dwords); int3 pad to 0x7675C0. ebp = frame node, esi =
	// thread, edi = &local0 slot in state 0.
	// Purpose: the rewind flush/reset driver: state 0 adjusts by
	// 1, journals 0xD6 on Cache, stores Cache params+0x3D8 list
	// element 37 into local0 and sends -49 (nullptr args) to the
	// Cache254->3C node; gate(1) then zeroes the Cache260 chain
	// node's position (SetPos @0x88D6C0 zero vec4), journals 0xD6
	// again and TriggerGlobalScript(0xE6, {0,0,elem37,-1}) on the
	// Cache260->18 node; gate(2)/gate(3) fire the scene
	// TriggerScript(0x45,0x4A,{1}) / (0x44,0x49,{1}); gate(4)
	// parks at state 5 sleeping 0.3s (@0x3E99999A). States 5/6
	// gate(6), states 8/9 gate(9), both falling into the common
	// block: journal 0xD6, reload element 52, send it the same
	// way (buf words 0/1 are native stack leftovers on the
	// resume entries, modelled zero) to the
	// Cache254->3C->70 node; gate(7) then parks at state 8
	// sleeping 1.5s. Pop tail decrements the stack by 1 (the
	// single local). Gates -1 pop, 1 plain-return.
	static void Proc_767290(ScriptThread* t)
	{
		Trace("[master_control_rewind_ctrl] thread 0x767290\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		uint32_t elemWord = 0;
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
		auto sceneTrigger = [&](const uint16_t id, const uint16_t idA, uint32_t* buf) {
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(id, idA, (const uint8_t*)buf);
		};
		if (state < 0 || state > 9)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto blockInit;
		case 1: goto blockGate1;
		case 2: goto blockGate2;
		case 3: goto blockGate3;
		case 4: goto blockGate4;
		case 5:
		case 6: goto blockGate6;
		case 7: goto blockGate7;
		case 8:
		case 9: goto blockGate9;
		}
	blockInit:
		t->AdjustStackSize(1);
		Marker(CacheScriptNode, 0xd6);
		elemWord = EntityListIndexWord(ParamWord(CacheScriptNode, 0x3d8), 37);
		t->CurrentLocalSlot(0) = (int)elemWord;
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -49, nullptr);
	blockGate1:
		if (!gate(1))
			return;
		if (Node* const target = ParamNode(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x18), 0x18))
			target->SetPos(Vector4f(0.0f, 0.0f, 0.0f, 0.0f));
		Marker(CacheScriptNode, 0xd6);
		elemWord = EntityListIndexWord(ParamWord(CacheScriptNode, 0x3d8), 37);
		{
			uint32_t buf[4] = { 0, 0, elemWord, 0xffffffffu };
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x18))
				target->TriggerGlobalScript(0xe6, buf);
		}
	blockGate2:
		if (!gate(2))
			return;
		{
			uint32_t buf[2] = { 0, 1 };
			sceneTrigger(0x45, 0x4a, buf);
		}
	blockGate3:
		if (!gate(3))
			return;
		{
			uint32_t buf[2] = { 0, 1 };
			sceneTrigger(0x44, 0x49, buf);
		}
	blockGate4:
		if (!gate(4))
			return;
		t->SetCurrentStackState(5);
		t->SetSleepTime(0.3f, false);
		return;
	blockGate6:
		if (!gate(6))
			return;
		goto blockCommon;
	blockGate9:
		if (!gate(9))
			return;
	blockCommon:
		Marker(CacheScriptNode, 0xd6);
		elemWord = EntityListIndexWord(ParamWord(CacheScriptNode, 0x3d8), 52);
		{
			uint32_t buf[4] = { 0, 0, elemWord, 0xffffffffu };
			if (Node* const target = ParamNode(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), 0x70))
				target->TriggerGlobalScript(0xe6, buf);
		}
	blockGate7:
		if (!gate(7))
			return;
		t->SetCurrentStackState(8);
		t->SetSleepTime(1.5f, false);
	}

	// Native 0x767170 (method id 0x13A, thread Proc_767060).
	// Purpose: install Proc_7670D0 over Proc_767060 via
	// StoreMethodInformation @0x48CE10 (a2=0; CurrentScriptNode,
	// Global[309]); Decrease tail jmp.
	static void State_767170(ScriptThread* t, void*)
	{
		Trace("[master_control_rewind_ctrl] state 0x767170\n");
		if (t)
			t->StoreMethodInformation(&Proc_767060, 0, &Proc_7670D0, ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[309]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x767230 (method id 0x2BE, thread Proc_767060).
	// Purpose: install Proc_7671A0 over Proc_767060 via
	// StoreMethodInformation @0x48CE10 (a2=0; CurrentScriptNode,
	// Global[309]); Decrease tail jmp.
	static void State_767230(ScriptThread* t, void*)
	{
		Trace("[master_control_rewind_ctrl] state 0x767230\n");
		if (t)
			t->StoreMethodInformation(&Proc_767060, 0, &Proc_7671A0, ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[309]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x767200 (method id 0x11F, thread Proc_7671A0).
	// Purpose: install Proc_7670D0 over Proc_7671A0 via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[309]); Decrease tail jmp.
	static void State_767200(ScriptThread* t, void*)
	{
		Trace("[master_control_rewind_ctrl] state 0x767200\n");
		if (t)
			t->StoreMethodInformation(&Proc_7671A0, -1, &Proc_7670D0, ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[309]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x767260 (method id 0x11E, thread Proc_7670D0).
	// Purpose: install Proc_7671A0 over Proc_7670D0 via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[309]); Decrease tail jmp.
	static void State_767260(ScriptThread* t, void*)
	{
		Trace("[master_control_rewind_ctrl] state 0x767260\n");
		if (t)
			t->StoreMethodInformation(&Proc_7670D0, -1, &Proc_7671A0, ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[309]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7676F0 (method id 0x3C6, thread Proc_767120).
	// Purpose: journal 0x40 on the Cache params+0x254 node, set
	// its params+0x114 word to 0x01000000 (raw dword store),
	// install Proc_767290 over Proc_767120 via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[309]); Decrease tail jmp.
	static void State_7676F0(ScriptThread* t, void*)
	{
		Trace("[master_control_rewind_ctrl] state 0x7676f0\n");
		if (Node* const cache254 = ParamNode(CacheScriptNode, 0x254))
		{
			cache254->_86B4B0(0x40);
			SetParamWord(cache254, 0x114, 0x01000000u);
		}
		if (t)
			t->StoreMethodInformation(&Proc_767120, -1, &Proc_767290, ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[309]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7675C0 (method id 0x3C7, thread Proc_767290).
	// Purpose: when local0 (the Proc_767290 entity slot) is set,
	// CallPropertySetter(0x1E8, {stack word, CurrentScriptNode
	// params+0x4}) on the local0 node (the first buffer word is
	// a native stack leftover, modelled zero); fire the scene
	// TriggerScript(0x44,0x49,{0,0}); bail to the Decrease tail
	// on a gained saved callstack. Then compare the Common2B0
	// params+0xA4 float against (Cache258 params+0x1C -
	// params+0x20): when A4 <= diff, re-install Proc_767290 over
	// itself via StoreMethodInformation @0x48CDF0 (a3=nullptr,
	// CurrentScriptNode, nullptr). Otherwise journal 3 on the
	// Cache258 node and store the native stepwise float
	// 0x20 - (A4 - (0x1C - 0x20)) into its params+0x20, fire
	// TriggerGlobalScript(0x3C4, nullptr) on the Cache264->10
	// node, bail to Decrease on a saved callstack, else take the
	// same self-install; Decrease tail either way.
	static void State_7675C0(ScriptThread* t, void*)
	{
		Trace("[master_control_rewind_ctrl] state 0x7675c0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t elemWord = 0;
		if (t && t->CurrentLocalSlot(0) != 0)
		{
			elemWord = (uint32_t)t->CurrentLocalSlot(0);
			uint32_t buf[2] = { 0, ParamWord(node, 0x4) };
			CallSetter_86A6C0((Node*)(uintptr_t)elemWord, 0x1e8, buf);
		}
		if (Node* const scene = SceneNode(node))
		{
			uint32_t buf[2] = { 0, 0 };
			scene->TriggerScript(0x44, 0x49, (const uint8_t*)buf);
		}
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		Node* const cache258 = ParamNode(CacheScriptNode, 0x258);
		const float diff = ParamFloat(cache258, 0x1c) - ParamFloat(cache258, 0x20);
		const float bound = ParamFloat(ParamNode(CacheScriptNode, 0x2b0), 0xa4);
		if (!(bound > diff))
		{
			if (t)
				t->StoreMethodInformation(&Proc_767290, -1, nullptr, ScriptThread::CurrentScriptNode, nullptr);
		}
		else
		{
			const float step1 = ParamFloat(cache258, 0x1c) - ParamFloat(cache258, 0x20);
			const float step2 = bound - step1;
			const float result = ParamFloat(cache258, 0x20) - step2;
			Marker(cache258, 3);
			SetParamFloat(cache258, 0x20, result);
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
				target->TriggerGlobalScript(0x3c4, nullptr);
			if (t && t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
			if (t)
				t->StoreMethodInformation(&Proc_767290, -1, nullptr, ScriptThread::CurrentScriptNode, nullptr);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_rewind_ctrl", "Node", false, true);

		//	*(inst+0x60) = 0x767060 at 0x76779B in native ctor 0x767750.
		inst->SetField60(&Proc_767060);

		inst->AddMember(0xc5e, (char*)"false", 0);

		inst->AddMethod(0x11e, &Proc_7670D0, &State_767260);
		inst->AddMethod(0x11f, &Proc_7671A0, &State_767200);
		inst->AddMethod(0x13a, &Proc_767060, &State_767170);
		inst->AddMethod(0x2be, &Proc_767060, &State_767230);
		inst->AddMethod(0x3c6, &Proc_767120, &State_7676F0);
		inst->AddMethod(0x3c7, &Proc_767290, &State_7675C0);

		inst->AddLocal(&Proc_767060, nullptr);
		inst->AddLocal(&Proc_7670D0, nullptr);
		inst->AddLocal(&Proc_7671A0, nullptr);
		inst->AddLocal(&Proc_767120, nullptr);
		inst->AddLocal(&Proc_767290, tEntity);

		inst->CalculateSize();

		return inst;
	};
};

master_control_rewind_ctrl::Create();
