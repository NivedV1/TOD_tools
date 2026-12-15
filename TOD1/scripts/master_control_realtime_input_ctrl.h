// master_control_realtime_input_ctrl script class.
//
// Native ctor 0x75DB40 in TOD-GOG.exe (objdump: the
// "master_control_realtime_input_ctrl" string at 0x9C6E2C is pushed
// at 0x75DB6B and Scriptbaked ctor 0x48A530 is called at 0x75DB72
// with ("master_control_realtime_input_ctrl" @0x9C6E2C, "Node"
// @0x9BDE64, 0, 1)); field_60 is stored at 0x75DB88:
// movl $0x7552C0,0x60(%esi)). Then 52 AddMember calls (0x48AF10;
// order/defaults unchanged below), 35 AddMethod calls (0x48A690;
// push order per triple is state, thread, id) and 44 AddLocal calls
// (0x48A700; push order is type, proc). Local types are the
// DataType* globals the ctor loads: [0xA3CEB8]=tINTEGER,
// [0xA3CEC0]=tNUMBER, [0xA3CEC4]=tTRUTH, [0xA3CEE0]=tEntity,
// [0xA3CE98]=tQUATERNION; an immediate 0 is passed null.
//
// Registration shape: 35 methods (0x13B, 0x13C, 0x13D, 0x36B,
// 0x3A1 x2, 0x3A4 x2, 0x3D1, 0x3E0, 0x3ED, 0x3EE, 0x3EF x11,
// 0x3F0, 0x3F1 x2, 0x3F2 x3, 0x3F3, 0x3F4, 0x3F5 x2, 0x3F6, 0x3F7).
// Unique thread handlers (12): 0x7552C0 (field_60; methods
// 0x13B/0x13C/0x36B/0x3ED/0x3EE), 0x7563F0 (the mode-switch thread;
// 0x3A1/0x3A4/0x3D1/0x3E0/0x3EF/0x3F0/0x3F1/0x3F2/0x3F3/0x3F4/
// 0x3F5/0x3F6/0x3F7), 0x759DC0 (0x13D/0x3EF), 0x758D60
// (0x3A1/0x3A4/0x3EF), 0x75B6D0 (0x3EF), 0x755550 (0x3EF),
// 0x756FF0 (0x3EF), 0x758350 (0x3EF/0x3F2), 0x756640 (0x3EF),
// 0x758890 (0x3EF/0x3F2), 0x75BD00 (0x3EF/0x3F1/0x3F5), 0x7553F0
// (0x3EF); local-only proc (3 locals, installed by State_75D7E0
// via StoreMethodInformation): 0x75D760. The 7563F0-mode states
// (0x3A1..0x3F5) are mode switches: each zeroes Cache254
// params[0xA8] and StoreMethodInformation(-1)-installs a
// sub-handler thread (758350/758890/756640/756FF0/758D60/75B6D0/
// 75BD00/759DC0/755550/7553F0) on this script (GlobalScriptsArray
// [376] @[0xA3BD84]), whose 0x3EF state then polls its input
// device and restores 7563F0.
//
// Ported below (2026-12-15): Proc_7552C0 (field_60) with
// State_755330 (0x13C), State_755390 (0x3EE, GetVibration),
// State_7553C0 (0x36B, SetVibration), State_7563D0 (0x3ED) via
// Helper_7559B0 (the control-name->id table fill) and
// State_75D7E0 (0x13B) via Helper_755F10 + Proc_75D760;
// Proc_7563F0 (the mode-switch thread) with State_7564E0
// (0x3EF local0 clear), State_756500 (0x3F0), State_756550
// (0x3F2), State_7565A0 (0x3F6) and State_7565F0 (0x3F7);
// Proc_755550 with State_75D5F0 (0x3EF) and Proc_7553F0 with
// State_759D00 (0x3EF). Still unported (see the TODO in Create):
// the eight sub-handler threads 756640/756FF0/758350/758890/
// 758D60/759DC0/75B6D0/75BD00, their 0x3EF/0x13D/0x3F1/0x3F2
// states, and the 7563F0-mode switch states that install them.
// Native code dereferences the current node and params
// unchecked; null guards in this file are port-side.
#include <cstddef>
#include <cstring>

class master_control_realtime_input_ctrl : public Scriptbaked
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
	// Native 0x869E60 thunk: node->m_ScriptEntity->Script->_48A7E0(
	// node, scriptId, args) -- direct send (master_control idiom).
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

	// Native 0x869E80 thunk: m_ScriptEntity->Script
	// GetEntityPropertyValue(entity, propertyindex, out) (0x489E50).
	static void PollEntityProp(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	// ControlSetup queries (thiscall asm shims, master_control /
	// IntroInputCtrl precedent): the receiver is the node word the
	// native body loads into ecx (the params[0x10] node, or the
	// Cache params[0x304] node cached into params[0x10]), cast to
	// this class. Purpose: resolve control names to ids, test
	// whether a control is pressed, and read/write controller
	// vibration -- the input primitives the realtime-input thread
	// handlers poll every frame.
	int GetControlId_Impl_9250E0(const char* controlname)
		asm("_ZNK12ControlSetup17GetControlId_ImplEPKc");
	bool IsControlPressed_Impl_925370(float control)
		asm("_ZNK12ControlSetup21IsControlPressed_ImplEf");
	float GetVibration_Impl_924F80(int controller)
		asm("_ZNK12ControlSetup17GetVibration_ImplEi");
	void SetVibration_Impl_924F40(int controller, float force)
		asm("_ZNK12ControlSetup17SetVibration_ImplEif");

	// Native 0x7559B0-0x755F09 ret, int3 pad to 0x755F10
	// (script-local helper called from State_7563D0 with
	// (thread, 0) and from Helper_755F10; second arg unread).
	// Purpose: the realtime-input control-binding table fill --
	// cache the Cache params[0x304] ControlSetup node into this
	// node's params[0x10], then resolve each named control
	// (aim/look axes, menu actions, r3/l3, rewind, pause, ...)
	// to its ControlSetup id via GetControlId_Impl (0x9250E0),
	// journal _86B4B0(0xC..0x2B in table order) and store the id
	// into params[0x40..0xC4] at the slot below; bail to ret
	// whenever the thread gains a saved callstack ([thread+0x3C]).
	// Slot/marker order read from the native stores (note the
	// 0x90 slot is interleaved between 0x7C and 0x80, and the
	// 0xC0/0xC4 r3/l3 pair between 0xA4 and 0xA8).
	static void Helper_7559B0(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] helper 0x7559B0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		node->_86B4B0(0);
		SetParamWord(node, 0x10, ParamWord(CacheScriptNode, 0x304));
		struct Binding { int slot; uint32_t marker; const char* name; };
		static const Binding bindings[] = {
			{ 0x40, 0x0c, "aim_up" }, { 0x44, 0x0d, "aim_down" },
			{ 0x48, 0x0e, "aim_left" }, { 0x4c, 0x0f, "aim_right" },
			{ 0x50, 0x10, "look_up" }, { 0x54, 0x11, "look_down" },
			{ 0x58, 0x12, "look_left" }, { 0x5c, 0x13, "look_right" },
			{ 0x60, 0x14, "change_up" }, { 0x64, 0x15, "change_down" },
			{ 0x68, 0x16, "use" }, { 0x6c, 0x17, "shoot" },
			{ 0x70, 0x18, "menu_up" }, { 0x74, 0x19, "menu_down" },
			{ 0x78, 0x1a, "menu_left" }, { 0x7c, 0x1b, "menu_right" },
			{ 0x90, 0x20, "menu_back" }, { 0x80, 0x1c, "menu_analog_up" },
			{ 0x84, 0x1d, "menu_analog_down" }, { 0x88, 0x1e, "menu_analog_left" },
			{ 0x8c, 0x1f, "menu_analog_right" }, { 0x94, 0x21, "menu_select" },
			{ 0x98, 0x22, "menu_mouse_select" }, { 0x9c, 0x23, "menu_cancel" },
			{ 0xa0, 0x24, "menu_show" }, { 0xa4, 0x25, "menu_delete" },
			{ 0xc0, 0x2c, "r3" }, { 0xc4, 0x2d, "l3" },
			{ 0xa8, 0x26, "rewind" }, { 0xac, 0x27, "cutscene_fast_fwd" },
			{ 0xb0, 0x28, "skip_camera_flight" }, { 0xb4, 0x29, "tutorial_skip" },
			{ 0xb8, 0x2a, "pause" }, { 0xbc, 0x2b, "alt_skip" },
		};
		for (const Binding& b : bindings)
		{
			int id = 0;
			if (Node* const ctrl = ParamNode(node, 0x10))
				id = ((master_control_realtime_input_ctrl*)(void*)ctrl)->GetControlId_Impl_9250E0(b.name);
			node->_86B4B0(b.marker);
			SetParamWord(node, b.slot, (uint32_t)id);
			if (t && t->HasSavedCallStack())
				return;
		}
	}

	// Native 0x755F10-0x756080 ret, int3 pad to 0x756090
	// (script-local helper called only from State_75D7E0 with
	// (thread, &out)). Purpose: seed this node's input params
	// from the shared input nodes before the 7559B0 binding
	// fill -- params[0x18] = own property 0x8D2, params[0x20] =
	// Cache params[0x258], params[0x24]/[0x28]/[0x1C]/[0x2C]/
	// [0x30]/[0x34] = Common params[0x84] node's
	// [0x48]/[0x64]/[0x6C]/[0x68]/[0x8C]/[0x88] (markers
	// 2,4,5,6,3,7,8,9 in that native order) -- then run
	// Helper_7559B0 and, when no saved callstack was gained,
	// set *out = 1. Called when the realtime-input node is
	// (re)initialised via method 0x13B.
	static void Helper_755F10(ScriptThread* t, uint32_t* out)
	{
		Trace("[master_control_realtime_input_ctrl] helper 0x755F10\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		auto common84Word = [&](const int off) -> uint32_t {
			return ParamWord(ParamNode(CommonScriptNode, 0x84), off);
		};
		uint32_t word = 0;
		if (node->m_ScriptEntity)
			node->GetScriptEntityPropertyValue(0x8d2, (uint8_t*)&word);
		node->_86B4B0(2);
		SetParamWord(node, 0x18, word);
		word = ParamWord(CacheScriptNode, 0x258);
		node->_86B4B0(4);
		SetParamWord(node, 0x20, word);
		word = common84Word(0x48);
		node->_86B4B0(5);
		SetParamWord(node, 0x24, word);
		word = common84Word(0x64);
		node->_86B4B0(6);
		SetParamWord(node, 0x28, word);
		word = common84Word(0x6c);
		node->_86B4B0(3);
		SetParamWord(node, 0x1c, word);
		word = common84Word(0x68);
		node->_86B4B0(7);
		SetParamWord(node, 0x2c, word);
		word = common84Word(0x8c);
		node->_86B4B0(8);
		SetParamWord(node, 0x30, word);
		word = common84Word(0x88);
		node->_86B4B0(9);
		SetParamWord(node, 0x34, word);
		Helper_7559B0(t);
		if (t && !t->HasSavedCallStack() && out)
			*out = 1;
	}

	// Native 0x7552C0 (field_60; thread handler for methods
	// 0x13B/0x13C/0x36B/0x3ED/0x3EE, AddLocal x1 null),
	// 0x7552C0-0x755320 ret, int3 pad to 0x755330; no jump table
	// (cmp/dec chain on [thread+0x40]+8 state).
	// state 0: park (below). states 1/2: saved-callstack gate
	// index 2 (0x48E8F0); -1 -> pop tail (PopFromCallstack
	// 0x48E470, no stack-size decrement for the null local),
	// 1 -> plain ret, else park. state >2: pop tail.
	// Park @0x7552F0: state=1, clear SleepRealTime/set Sleeping
	// (the native GetSceneTime 0x48CD00 call on this path is on
	// the dead bit-25-tested branch and its result discarded;
	// MarkSleepingNoFrameWait precedent), deadline -1.
	// Purpose: the idle park for the realtime-input node
	// between input-binding fills (0x13B/0x13C/0x3ED) and
	// vibration queries (0x36B/0x3EE).
	static void Proc_7552C0(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] thread 0x7552C0\n");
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

	// Native 0x75D760 (local-only proc, installed by
	// State_75D7E0's StoreMethodInformation; AddLocal x3:
	// tNUMBER, tINTEGER, tTRUTH), 0x75D760-0x75D7D0 ret, int3
	// pad to 0x75D7E0; no jump table (cmp/dec chain).
	// state 0: AdjustStackSize(3) (0x48E6A0), then park.
	// states 1/2: gate 2; -1 -> pop tail (StackSize -= 3,
	// PopFromCallstack), 1 -> plain ret, else park.
	// state >2: pop tail. Park @0x75D7AE: state=1,
	// PushToCallStack(Proc_7563F0, 0, frame node,
	// GlobalScriptsArray[376]) (0x48E700) and ret -- i.e. this
	// one-shot proc hands the frame straight to the 7563F0
	// mode-switch thread after the 0x13B binding fill.
	static void Proc_75D760(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] thread 0x75D760\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		if (state == 0)
		{
			t->AdjustStackSize(3);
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
		t->PushToCallStack(&Proc_7563F0, 0, node, (void*)GlobalScriptsArray[376]);
	}

	// Native 0x7563F0 (thread handler for 13 methods,
	// AddLocal x1 tINTEGER), 0x7563F0-0x7564B4 ret, jump table
	// @0x7564C4 states 0..4 -> 75640B, 75643E x2, 756481 x2
	// (read from the table dwords); int3 pad to 0x7564E0.
	// state 0: AdjustStackSize(1), state=1, frame-wait park
	// ([thread+0x30] = (SceneTimeSynced ? TotalFrames :
	// NewFrameNumber) + 1). states 1/2: gate 2; else
	// Cache254 params[0x254] node _86B4B0(0x25), its
	// params[0xA8]=1, fall to the sleep tail. states 3/4:
	// gate 4; else sleep tail. Sleep tail @0x75649B: state=3,
	// SetSleepTime(-1.0f, false) (0x48F2E0). Pop tail
	// @0x7564B5 (state>4 or gate -1): StackSize -= 1,
	// PopFromCallstack. Purpose: the realtime-input mode
	// switch park -- while it sleeps, Cache254's params[0xA8]
	// flag (set here, cleared by the mode states) marks input
	// handling active for the installed sub-handler.
	static void Proc_7563F0(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] thread 0x7563F0\n");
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
		auto framePark = [&]() {
			t->SetCurrentStackState(1);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto sleepTail = [&]() {
			t->SetCurrentStackState(3);
			t->SetSleepTime(-1.0f, false);
		};
		if (state < 0 || state > 4)
		{
			popTail();
			return;
		}
		if (state == 0)
		{
			t->AdjustStackSize(1);
			framePark();
			return;
		}
		if (state == 1 || state == 2)
		{
			if (!gate(2))
				return;
			if (Node* const cache254 = ParamNode(CacheScriptNode, 0x254))
			{
				cache254->_86B4B0(0x25);
				SetParamWord(cache254, 0xa8, 1);
			}
			sleepTail();
			return;
		}
		// states 3/4
		if (!gate(4))
			return;
		sleepTail();
	}

	// Native 0x7553F0 (thread handler for method 0x3EF,
	// AddLocal x1 null), 0x7553F0-0x755520 ret, jump table
	// @0x75552C states 0..5 -> 755411, 75543A x2, 7554D7,
	// 75545B x2 (read from the table dwords); int3 pad to
	// 0x755550. edi = frame node params throughout.
	// Purpose: one input sub-handler (installed by State_756550,
	// the 0x3F2 mode switch): when the frame node's params[0xC8]
	// is set and either control params[0xAC] or params[0xBC] is
	// pressed on the params[0x10] ControlSetup node
	// (IsControlPressed_Impl 0x925370), and Cache254's
	// params[0x120] is clear, fire TriggerGlobalScript(0x3D9)
	// on the params[0xCC] node, then frame-park at state 4.
	// state 0: state=1, frame-wait (+1). states 1/2: gate 2.
	// state 3: gate 3 (entered at the post-trigger check
	// @0x7554D7). states 4/5: gate 5. Gate -1 -> pop tail
	// (PopFromCallstack, no decrement for the null local),
	// gate 1 -> plain ret. Common tail @0x7554F5: state=4,
	// frame-wait (+1) and ret.
	static void Proc_7553F0(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] thread 0x7553F0\n");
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
		auto frameWait = [&](const int parkState) {
			t->SetCurrentStackState(parkState);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state < 0 || state > 5)
		{
			t->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			frameWait(1);
			return;
		}
		auto gate3Tail = [&]() {
			if (gate(3))
				frameWait(4);
		};
		if (state == 1 || state == 2)
		{
			if (!gate(2))
				return;
		}
		else if (state == 4 || state == 5)
		{
			if (!gate(5))
				return;
		}
		else
		{
			// state 3 enters at the post-trigger gate-3 check
			// @0x7554D7.
			gate3Tail();
			return;
		}
		// Common block @0x755479 (states 1/2 and 4/5 fallthrough).
		if (ParamWord(node, 0xc8) != 0)
		{
			bool pressed = false;
			if (Node* const ctrl = ParamNode(node, 0x10))
			{
				const float ac = ParamFloat(node, 0xac);
				pressed = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_Impl_925370(ac);
				if (!pressed)
					pressed = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_Impl_925370(ParamFloat(node, 0xbc));
			}
			if (pressed && ParamWord(ParamNode(CacheScriptNode, 0x254), 0x120) == 0)
			{
				if (Node* const target = ParamNode(node, 0xcc))
					target->TriggerGlobalScript(0x3d9, nullptr);
				gate3Tail();
				return;
			}
		}
		frameWait(4);
	}

	// Native 0x755550 (thread handler for method 0x3EF,
	// AddLocal x1 null), 0x755550-0x75596D ret, jump table
	// @0x755970 states 0..15 -> 755575, 7555A3, 7555F9 x2,
	// 7556A5, 7556E2, 755735, 755769, 7557E9, 755831, 75588C,
	// 7558D8, 75561E x2, 755927 x2 (read from the table
	// dwords); int3 pad to 0x755980. ebx = frame node,
	// edi = its params, esi = thread. No AdjustStackSize
	// (null local); pop tail @0x755960 is PopFromCallstack
	// only, plain ret @0x755967.
	// Purpose: one input sub-handler (installed by State_756500,
	// the 0x3F0 mode switch): state 0 marks params[0xD4]=1 and
	// sends -31 to Cache params[0x258], then frame-parks at
	// state 2. When resumed and either control
	// params[0xB0]/params[0xBC] is pressed (IsControlPressed_Impl
	// on the params[0x10] node) with params[0xC8] set, it drives
	// the input chain (send -7 {1.0f} to Cache280; send -9 null
	// to Cache280; send -9 {0,0} to Cache254 params[0x40];
	// TriggerGlobalScript 0x2A6 on params[0xD0]; poll property
	// 0x6C2 on the frame node's parent then property 0x4C on
	// the result and send -9 {poll,0} to Cache260
	// params[0x14]; send -10 null there; poll property 5 on
	// Cache264 params[0x10] and TriggerGlobalScript 0x28D on
	// the result; send -17 {frameNode,0} to Cache254), with a
	// saved-callstack gate (gate index = the state) between
	// every step. Neither control pressed (or params[0xC8]==0)
	// skips to the state-12 frame park @0x7558F2; states 12/13
	// re-enter at gate 13 into the poll block, states 14/15 at
	// gate 15 into the sleep tail @0x755941 (state=14,
	// SetSleepTime(-1.0f,false)). Buffers the native leaves
	// partially unwritten are modelled zero-filled, per the
	// master_control_load_ctrl send-buffer precedent.
	static void Proc_755550(ScriptThread* t)
	{
		Trace("[master_control_realtime_input_ctrl] thread 0x755550\n");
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
		auto framePark12 = [&]() {
			t->SetCurrentStackState(12);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state < 0 || state > 15)
		{
			t->PopFromCallstack();
			return;
		}
		switch (state)
		{
		case 0: goto block755575;
		case 1: goto blockGate1;
		case 2:
		case 3: goto blockGate3;
		case 4: goto blockGate4;
		case 5: goto blockGate5;
		case 6: goto blockGate6;
		case 7: goto blockGate7;
		case 8: goto blockGate8;
		case 9: goto blockGate9;
		case 10: goto blockGate10;
		case 11: goto blockGate11;
		case 12:
		case 13: goto blockGate13;
		case 14:
		case 15: goto blockGate15;
		}
	block755575:
		if (node)
			node->_86B4B0(0x31);
		SetParamWord(node, 0xd4, 1);
		SendScript(ParamNode(CacheScriptNode, 0x258), -31, nullptr);
	blockGate1:
		if (!gate(1))
			return;
		t->SetCurrentStackState(2);
		t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	blockGate3:
		if (!gate(3))
			return;
	blockPoll:
		{
			bool pressed = false;
			if (Node* const ctrl = ParamNode(node, 0x10))
			{
				pressed = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_Impl_925370(ParamFloat(node, 0xb0));
				if (!pressed)
					pressed = ((master_control_realtime_input_ctrl*)(void*)ctrl)->IsControlPressed_Impl_925370(ParamFloat(node, 0xbc));
			}
			if (!pressed || ParamWord(node, 0xc8) == 0)
			{
				framePark12();
				return;
			}
		}
		{
			uint32_t buf[1] = { 0x3f800000u };
			SendScript(ParamNode(CacheScriptNode, 0x280), -7, buf);
		}
	blockGate4:
		if (!gate(4))
			return;
		SendScript(ParamNode(CacheScriptNode, 0x280), -9, nullptr);
	blockGate5:
		if (!gate(5))
			return;
		{
			uint32_t buf[2] = { 0, 0 };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -9, buf);
		}
	blockGate6:
		if (!gate(6))
			return;
		if (Node* const target = ParamNode(node, 0xd0))
			target->TriggerGlobalScript(0x2a6, nullptr);
	blockGate7:
		if (!gate(7))
			return;
		{
			uint32_t outWord = 0;
			Node* const parent = (node && IsRegisteredNode(node->m_Parent)) ? node->m_Parent : nullptr;
			if (parent && parent->m_ScriptEntity)
				parent->GetScriptEntityPropertyValue(0x6c2, (uint8_t*)&outWord);
			Node* const pollNode = IsRegisteredNode((Node*)(uintptr_t)outWord) ? (Node*)(uintptr_t)outWord : nullptr;
			uint32_t word = 0;
			PollEntityProp(pollNode, 0x4c, word);
			uint32_t buf[2] = { word, 0 };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -9, buf);
		}
	blockGate8:
		if (!gate(8))
			return;
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -10, nullptr);
	blockGate9:
		if (!gate(9))
			return;
		{
			uint32_t word = 0;
			PollEntityProp(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 5, word);
			Node* const target = IsRegisteredNode((Node*)(uintptr_t)word) ? (Node*)(uintptr_t)word : nullptr;
			if (target)
				target->TriggerGlobalScript(0x28d, nullptr);
		}
	blockGate10:
		if (!gate(10))
			return;
		{
			uint32_t buf[2] = { (uint32_t)(uintptr_t)node, 0 };
			SendScript(ParamNode(CacheScriptNode, 0x254), -17, buf);
		}
	blockGate11:
		if (!gate(11))
			return;
		framePark12();
		return;
	blockGate13:
		if (!gate(13))
			return;
		goto blockPoll;
	blockGate15:
		if (!gate(15))
			return;
		t->SetCurrentStackState(14);
		t->SetSleepTime(-1.0f, false);
	}

	// Native 0x755330 (method id 0x13C, thread Proc_7552C0),
	// 0x755330-0x755387 ret, int3 pad to 0x755390: pair =
	// {uninit, params[0xCC]}; CurrentScriptNode =
	// CommonScriptNode ([0xA3B590]); ClearNodePairIfTaggedForUnload
	// (0x629490) on the pair (pair[0] = the params[0xCC] node, or
	// null when it is tagged for unload); node _86B4B0(0x2F);
	// params[0xCC] = pair[0]; DecreaseStateMessageCount tail on
	// the thread. Purpose: prune a stale (tagged-for-unload)
	// input target node from this node's params[0xCC] slot when
	// the binding state is refreshed.
	static void State_755330(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x755330\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t pair[2] = { 0, ParamWord(node, 0xcc) };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(t, pair);
		if (node)
			node->_86B4B0(0x2f);
		SetParamWord(node, 0xcc, pair[0]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x755390 (method id 0x3EE, thread Proc_7552C0),
	// 0x755390-0x7553B1 (tail jmp), int3 pad to 0x7553C0:
	// args[0] (float out) = GetVibration_Impl (0x924F80) on the
	// CurrentScriptNode params[0x10] node with controller =
	// args[1]; DecreaseStateMessageCount tail jmp. Purpose:
	// report the current vibration force of one controller to
	// the caller through the args buffer.
	static void State_755390(ScriptThread* t, void* args)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x755390\n");
		if (args)
		{
			uint32_t* const buf = (uint32_t*)args;
			if (Node* const ctrl = ParamNode(ScriptThread::CurrentScriptNode, 0x10))
			{
				const float v = ((master_control_realtime_input_ctrl*)(void*)ctrl)->GetVibration_Impl_924F80((int)buf[1]);
				buf[0] = *reinterpret_cast<const uint32_t*>(&v);
			}
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x7553C0 (method id 0x36B, thread Proc_7552C0),
	// 0x7553C0-0x7553EB (tail jmp), int3 pad to 0x7553F0:
	// SetVibration_Impl (0x924F40) on the CurrentScriptNode
	// params[0x10] node with controller = args[0], force =
	// float bits args[1]; DecreaseStateMessageCount tail jmp.
	// Purpose: set one controller's vibration force from the
	// caller-supplied args.
	static void State_7553C0(ScriptThread* t, void* args)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x7553C0\n");
		if (args)
		{
			const uint32_t* const buf = (const uint32_t*)args;
			if (Node* const ctrl = ParamNode(ScriptThread::CurrentScriptNode, 0x10))
				((master_control_realtime_input_ctrl*)(void*)ctrl)->SetVibration_Impl_924F40(
					(int)buf[0], *reinterpret_cast<const float*>(&buf[1]));
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x75D7E0 (method id 0x13B, thread Proc_7552C0),
	// 0x75D7E0-0x75D81E ret, int3 pad to 0x75D820: calls
	// Helper_755F10(thread, &slot) (the input-param seed +
	// binding fill; slot is scratch and never tested), then
	// StoreMethodInformation via the 0x48CE10 phase-0 wrapper
	// (Proc_7552C0, 0, Proc_75D760, CurrentScriptNode,
	// GlobalScriptsArray[376]) and DecreaseStateMessageCount.
	// Purpose: (re)initialise the realtime-input bindings and
	// install the one-shot 75D760 proc, which hands the frame
	// to the 7563F0 mode-switch thread.
	static void State_75D7E0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x75D7E0\n");
		uint32_t out = 0;
		Helper_755F10(t, &out);
		t->StoreMethodInformation(&Proc_7552C0, 0, &Proc_75D760,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x7563D0 (method id 0x3ED, thread Proc_7552C0),
	// 0x7563D0-0x7563E3 (tail jmp), int3 pad to 0x7563F0:
	// Helper_7559B0(thread, 0) (the control-name->id binding
	// fill on the current node), then DecreaseStateMessageCount
	// tail jmp. Purpose: refresh the control bindings without
	// reseeding the shared input params (cf. State_75D7E0).
	static void State_7563D0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x7563D0\n");
		Helper_7559B0(t);
		t->DecreaseStateMessageCount();
	}

	// Native 0x7564E0 (method id 0x3EF, thread Proc_7563F0),
	// 0x7564E0-0x7564F6 (tail jmp), int3 pad to 0x756500:
	// local0 = 0 (written through the flat stack at
	// [thread+8]+CurrentLocalOffset), DecreaseStateMessageCount
	// tail jmp. Purpose: clear the mode-switch thread's
	// integer local when the 0x3EF mode poll is re-entered.
	static void State_7564E0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x7564E0\n");
		t->CurrentLocalSlot(0) = 0;
		t->DecreaseStateMessageCount();
	}

	// Native 0x756500 (method id 0x3F0, thread Proc_7563F0),
	// 0x756500-0x756541 (tail jmp), int3 pad to 0x756550:
	// node _86B4B0(0x30); params[0xD0] = args[0]; then
	// StoreMethodInformation via the 0x48CDF0 phase-(-1)
	// wrapper (Proc_7563F0, -1, Proc_755550, node,
	// GlobalScriptsArray[376]); DecreaseStateMessageCount
	// tail jmp. Purpose: select the 755550 input sub-handler,
	// handing it the caller's target node word in
	// params[0xD0] (its TriggerGlobalScript 0x2A6 target).
	static void State_756500(ScriptThread* t, void* args)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x756500\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x30);
		SetParamWord(node, 0xd0, ArgWord(args));
		t->StoreMethodInformation(&Proc_7563F0, -1, &Proc_755550,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x756550 (method id 0x3F2, thread Proc_7563F0),
	// 0x756550-0x756591 (tail jmp), int3 pad to 0x7565A0:
	// node _86B4B0(0x2F); params[0xCC] = args[0]; then
	// StoreMethodInformation via the 0x48CDF0 phase-(-1)
	// wrapper (Proc_7563F0, -1, Proc_7553F0, node,
	// GlobalScriptsArray[376]); DecreaseStateMessageCount
	// tail jmp. Purpose: select the 7553F0 input sub-handler,
	// handing it the caller's target node word in
	// params[0xCC] (its TriggerGlobalScript 0x3D9 target).
	static void State_756550(ScriptThread* t, void* args)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x756550\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x2f);
		SetParamWord(node, 0xcc, ArgWord(args));
		t->StoreMethodInformation(&Proc_7563F0, -1, &Proc_7553F0,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x7565A0 (method id 0x3F6, thread Proc_7563F0),
	// 0x7565A0-0x7565E1 (tail jmp), int3 pad to 0x7565F0:
	// Cache254 params[0x254] node _86B4B0(0x25), its
	// params[0xA8] = 0; send -23 (0x869E60) to the Cache254
	// node with null args; DecreaseStateMessageCount tail jmp.
	// Purpose: clear the input-active flag the 7563F0 park sets
	// and notify the Cache254 handler that realtime input
	// mode has been exited.
	static void State_7565A0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x7565A0\n");
		Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
		if (cache254)
		{
			cache254->_86B4B0(0x25);
			SetParamWord(cache254, 0xa8, 0);
		}
		SendScript(cache254, -23, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x7565F0 (method id 0x3F7, thread Proc_7563F0),
	// 0x7565F0-0x75662E (tail jmp), int3 pad to 0x756640:
	// Cache264 params[0x264] node _86B4B0(0x12), its
	// params[0x50] = 7; send -13 (0x869E60) to the Cache254
	// node with null args; DecreaseStateMessageCount tail jmp.
	// Purpose: set the Cache264 input-mode slot to 7 and notify
	// the Cache254 handler (-13) of the mode change.
	static void State_7565F0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x7565F0\n");
		if (Node* const cache264 = ParamNode(CacheScriptNode, 0x264))
		{
			cache264->_86B4B0(0x12);
			SetParamWord(cache264, 0x50, 7);
		}
		SendScript(ParamNode(CacheScriptNode, 0x254), -13, nullptr);
		t->DecreaseStateMessageCount();
	}

	// Native 0x75D5F0 (method id 0x3EF, thread Proc_755550),
	// 0x75D5F0-0x75D757 ret, int3 pad to 0x75D760. Purpose:
	// teardown of the 755550 input sub-handler: clear
	// params[0xCC], send -7 {1} to Cache264, fire
	// TriggerGlobalScript 0x293 on Cache params[0x2F8] and
	// [0x2FC], clear params[0xD4], send -30 null to
	// Cache258, scene TriggerScript(0x47,0x4C,null) and
	// (0x45,0x4A,{0}), send -16 {4.0f} to Cache254 -- bailing
	// to the Decrease tail whenever the thread gains a saved
	// callstack -- then StoreMethodInformation via 0x48CDF0
	// (Proc_755550, -1, Proc_7563F0, node,
	// GlobalScriptsArray[376]) restoring the mode-switch
	// thread, and DecreaseStateMessageCount.
	static void State_75D5F0(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x75D5F0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		auto saved = [&]() -> bool { return t->HasSavedCallStack(); };
		auto bail = [&]() -> bool {
			if (!saved())
				return false;
			t->DecreaseStateMessageCount();
			return true;
		};
		if (node)
			node->_86B4B0(0x2f);
		SetParamWord(node, 0xcc, 0);
		{
			uint32_t buf[1] = { 1 };
			SendScript(ParamNode(CacheScriptNode, 0x264), -7, buf);
		}
		if (bail())
			return;
		if (Node* const target = ParamNode(CacheScriptNode, 0x2f8))
			target->TriggerGlobalScript(0x293, nullptr);
		if (bail())
			return;
		if (Node* const target = ParamNode(CacheScriptNode, 0x2fc))
			target->TriggerGlobalScript(0x293, nullptr);
		if (bail())
			return;
		if (node)
			node->_86B4B0(0x31);
		SetParamWord(node, 0xd4, 0);
		SendScript(ParamNode(CacheScriptNode, 0x258), -30, nullptr);
		if (bail())
			return;
		if (Node* const scene = SceneNode(node))
			scene->TriggerScript(0x47, 0x4c, nullptr);
		if (bail())
			return;
		{
			uint32_t buf[1] = { 0 };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x45, 0x4a, (const uint8_t*)buf);
		}
		if (bail())
			return;
		{
			uint32_t buf[1] = { 0x40800000u };
			SendScript(ParamNode(CacheScriptNode, 0x254), -16, buf);
		}
		if (bail())
			return;
		t->StoreMethodInformation(&Proc_755550, -1, &Proc_7563F0,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x759D00 (method id 0x3EF, thread Proc_7553F0),
	// 0x759D00-0x759DB4 (tail jmp), int3 pad to 0x759DC0.
	// Purpose: teardown of the 7553F0 input sub-handler:
	// marker 0x2F, params[0xCC]=0, scene
	// TriggerScript(0x47,0x4C,null), scene
	// TriggerScript(0x45,0x4A,{0}), send -16 {4.0f} to
	// Cache254 (bailing to the Decrease tail on a gained saved
	// callstack after each), then StoreMethodInformation via
	// 0x48CDF0 (Proc_7553F0, -1, Proc_7563F0, node,
	// GlobalScriptsArray[376]) restoring the mode-switch
	// thread; DecreaseStateMessageCount tail jmp. Both native
	// TriggerScript sends re-fetch the scene via GetScene
	// (0x88C570); modelled by the two SceneNode calls.
	static void State_759D00(ScriptThread* t, void*)
	{
		Trace("[master_control_realtime_input_ctrl] state 0x759D00\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x2f);
		SetParamWord(node, 0xcc, 0);
		if (Node* const scene = SceneNode(node))
			scene->TriggerScript(0x47, 0x4c, nullptr);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { 0 };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x45, 0x4a, (const uint8_t*)buf);
		}
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { 0x40800000u };
			SendScript(ParamNode(CacheScriptNode, 0x254), -16, buf);
		}
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		t->StoreMethodInformation(&Proc_7553F0, -1, &Proc_7563F0,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[376]);
		t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_realtime_input_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x7552C0 at 0x75DB88 in native ctor 0x75DB40.
		inst->SetField60(&Proc_7552C0);

		inst->AddMember(0x945, nullptr, 0);
		inst->AddMember(0x8be, nullptr, 0);
		inst->AddMember(0x8d2, nullptr, 0);
		inst->AddMember(0xc81, nullptr, 0);
		inst->AddMember(0xc82, nullptr, 0);
		inst->AddMember(0xc83, nullptr, 0);
		inst->AddMember(0xc84, nullptr, 0);
		inst->AddMember(0xc85, nullptr, 0);
		inst->AddMember(0xc86, nullptr, 0);
		inst->AddMember(0xc87, nullptr, 0);
		inst->AddMember(0xc88, nullptr, 0);
		inst->AddMember(0xc89, nullptr, 0);
		inst->AddMember(0xc8a, nullptr, 0);
		inst->AddMember(0xc8b, nullptr, 0);
		inst->AddMember(0xc8c, nullptr, 0);
		inst->AddMember(0xc8d, nullptr, 0);
		inst->AddMember(0xc8e, nullptr, 0);
		inst->AddMember(0xc8f, nullptr, 0);
		inst->AddMember(0xc90, nullptr, 0);
		inst->AddMember(0xc91, nullptr, 0);
		inst->AddMember(0xc92, nullptr, 0);
		inst->AddMember(0xc93, nullptr, 0);
		inst->AddMember(0xc94, nullptr, 0);
		inst->AddMember(0x947, nullptr, 0);
		inst->AddMember(0xc55, nullptr, 0);
		inst->AddMember(0xc56, nullptr, 0);
		inst->AddMember(0xc95, nullptr, 0);
		inst->AddMember(0xc96, nullptr, 0);
		inst->AddMember(0xc97, nullptr, 0);
		inst->AddMember(0xc98, nullptr, 0);
		inst->AddMember(0xc99, nullptr, 0);
		inst->AddMember(0xc9a, nullptr, 0);
		inst->AddMember(0xc59, nullptr, 0);
		inst->AddMember(0xc57, nullptr, 0);
		inst->AddMember(0xc58, nullptr, 0);
		inst->AddMember(0xc9b, nullptr, 0);
		inst->AddMember(0xc9c, nullptr, 0);
		inst->AddMember(0xc5d, nullptr, 0);
		inst->AddMember(0xc9d, nullptr, 0);
		inst->AddMember(0xc9e, nullptr, 0);
		inst->AddMember(0xc9f, nullptr, 0);
		inst->AddMember(0xca0, nullptr, 0);
		inst->AddMember(0xca1, nullptr, 0);
		inst->AddMember(0xca2, nullptr, 0);
		inst->AddMember(0xca3, nullptr, 0);
		inst->AddMember(0xca4, nullptr, 0);
		inst->AddMember(0x915, (char*)"true", 0);
		inst->AddMember(0xca5, nullptr, 0);
		inst->AddMember(0xca6, nullptr, 0);
		inst->AddMember(0x6c7, (char*)"false", 0);
		inst->AddMember(0xca7, (char*)"false", 0);
		inst->AddMember(0x944, (char*)"false", 0);
		//	Registrations extracted from native ctor 0x75DB40
		//	(field_60 0x7552C0 above). Ported: 12 of 35 methods
		//	and 7 of 44 locals (native order preserved among
		//	the ported subset; per-proc local order unchanged).
		//	TODO: unported 23 method handler(s) and 37 local(s)
		//	(both remaining lists are (id, thread, state) /
		//	proc triples from ctor 0x75DB40):
		//	  methods: (0x13D, 0x759DC0, 0x75B630),
		//	    (0x3A1, 0x7563F0, 0x75D820),
		//	    (0x3A1, 0x758D60, 0x759CA0),
		//	    (0x3A4, 0x7563F0, 0x75D880),
		//	    (0x3A4, 0x758D60, 0x759BF0),
		//	    (0x3D1, 0x7563F0, 0x75DA00),
		//	    (0x3E0, 0x7563F0, 0x75DA60),
		//	    (0x3EF, 0x75B6D0, 0x75BBA0),
		//	    (0x3EF, 0x756FF0, 0x758120),
		//	    (0x3EF, 0x758350, 0x7587D0),
		//	    (0x3EF, 0x756640, 0x756BA0),
		//	    (0x3EF, 0x758890, 0x758C50),
		//	    (0x3EF, 0x75BD00, 0x75D510),
		//	    (0x3EF, 0x758D60, 0x759C50),
		//	    (0x3EF, 0x759DC0, 0x75B190),
		//	    (0x3F1, 0x75BD00, 0x75D430),
		//	    (0x3F1, 0x7563F0, 0x75D8E0),
		//	    (0x3F2, 0x758350, 0x758780),
		//	    (0x3F2, 0x758890, 0x758D10),
		//	    (0x3F3, 0x7563F0, 0x75D940),
		//	    (0x3F4, 0x7563F0, 0x75D9A0),
		//	    (0x3F5, 0x75BD00, 0x75D490),
		//	    (0x3F5, 0x7563F0, 0x75DAC0).
		//	  locals (proc: count/types in native order):
		//	    0x756640 x2 (tNUMBER, tTRUTH),
		//	    0x756FF0 x11 (tNUMBER, tEntity, tEntity,
		//	      tQUATERNION, tQUATERNION, tNUMBER, tNUMBER,
		//	      tTRUTH, tNUMBER, tNUMBER, tTRUTH),
		//	    0x758350 x1 (tEntity),
		//	    0x758890 x1 (tEntity),
		//	    0x758D60 x3 (tTRUTH, tNUMBER, tTRUTH),
		//	    0x759DC0 x14 (tNUMBER x8, tTRUTH, tTRUTH,
		//	      tNUMBER, tNUMBER, tINTEGER, tNUMBER),
		//	    0x75B6D0 x1 (tTRUTH),
		//	    0x75BD00 x4 (tTRUTH, tTRUTH, tNUMBER,
		//	      tINTEGER).
		inst->AddMethod(0x13b, &Proc_7552C0, &State_75D7E0);
		inst->AddMethod(0x13c, &Proc_7552C0, &State_755330);
		inst->AddMethod(0x36b, &Proc_7552C0, &State_7553C0);
		inst->AddMethod(0x3ed, &Proc_7552C0, &State_7563D0);
		inst->AddMethod(0x3ee, &Proc_7552C0, &State_755390);
		inst->AddMethod(0x3ef, &Proc_755550, &State_75D5F0);
		inst->AddMethod(0x3ef, &Proc_7563F0, &State_7564E0);
		inst->AddMethod(0x3ef, &Proc_7553F0, &State_759D00);
		inst->AddMethod(0x3f0, &Proc_7563F0, &State_756500);
		inst->AddMethod(0x3f2, &Proc_7563F0, &State_756550);
		inst->AddMethod(0x3f6, &Proc_7563F0, &State_7565A0);
		inst->AddMethod(0x3f7, &Proc_7563F0, &State_7565F0);

		inst->AddLocal(&Proc_7552C0, nullptr);
		inst->AddLocal(&Proc_7563F0, tINTEGER);
		inst->AddLocal(&Proc_7553F0, nullptr);
		inst->AddLocal(&Proc_755550, nullptr);
		inst->AddLocal(&Proc_75D760, tNUMBER);
		inst->AddLocal(&Proc_75D760, tINTEGER);
		inst->AddLocal(&Proc_75D760, tTRUTH);

		inst->CalculateSize();

		return inst;
	};
};

master_control_realtime_input_ctrl::Create();
