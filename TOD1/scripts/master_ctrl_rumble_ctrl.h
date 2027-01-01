// master_ctrl_rumble_ctrl script class.
//
// Native ctor 0x787B10 in TOD-GOG.exe (objdump: the
// "master_ctrl_rumble_ctrl" string at 0x9C72D4 is pushed at
// 0x787B3B and Scriptbaked ctor 0x48A530 is called at 0x787B42
// with ("master_ctrl_rumble_ctrl" @0x9C72D4, "NodeLogical"
// @0x9C72EC, 0, 1)); field_60 is stored at 0x787B58:
// movl $0x787180,0x60(%esi)). Then 6 AddMember calls
// (0x48AF10; 0xBBB..0xBC0, the last two with the "9" default at
// 0x9B50E8), 3 AddMethod calls (0x48A690; push order per triple
// is state, thread, id) and 2 AddLocal calls (0x48A700; push
// order is type, proc). Local types are the DataType* globals
// the ctor loads: [0xA3CEB8]=tINTEGER (both).
//
// Registration shape: 3 methods (0x12D/0x137 on thread
// 0x787670, 0x13A on field_60 thread 0x787180). The three
// params[0x08]/[0x0C]/[0x10] list(number) words
// (GlobalScriptsArray[18] @0xA3B7EC) hold, per channel, the
// current/peak/decayed vibration amounts; Common
// params[0x298] is the channel count. Purpose: the rumble
// channel scheduler -- 0x13A sizes the channel lists and
// installs the 787670 thread (0x48CE10 wrapper, a2=0), 0x12D
// stamps one channel's peak/decay amounts, 0x137 resets all
// channels and silences the output, and the 787670 thread
// decays/ages the amounts each cycle, picks the loudest
// channel (Helper_787450) and drives the Cache254
// params[0x30] vibration node with script -5 pattern sends
// (Helper_786DA0). All registered handlers, the thread body
// and both helpers are ported below; no stubs remain. Native
// code dereferences the current node and params unchecked;
// null guards in this file are port-side.
#include <cstddef>
#include <cstdint>
#include <cstring>

class master_ctrl_rumble_ctrl : public Scriptbaked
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

	// Purpose: node-pointer validity probe for parameter words
	// that hold node pointers (master_control_load_ctrl idiom).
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

	// Purpose: read a node-pointer parameter word by byte offset,
	// or null when it is not a plausible heap node pointer.
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / 4];
		return IsRegisteredNode(result) ? result : nullptr;
	}

	// Purpose: read one parameter word by byte offset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}

	// Purpose: write one parameter word by byte offset.
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}

	static uint32_t ArgWord(const void* args, const int index)
	{
		return args ? reinterpret_cast<const uint32_t*>(args)[index] : 0;
	}
	static float ArgFloat(const void* args, const int index)
	{
		const uint32_t bits = ArgWord(args, index);
		return *reinterpret_cast<const float*>(&bits);
	}

	// Purpose: direct script send via the native 0x869E60
	// thunk (node->m_ScriptEntity->Script->_48A7E0(node, id,
	// args)), the master_control idiom.
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	// Purpose: one-word property poll via the 0x869E80 thunk
	// (m_ScriptEntity->Script GetEntityPropertyValue); out is
	// zeroed first. Used for Cache398 property 3 by State_787200.
	static void PollEntityProp(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	// Purpose: list(number) (GlobalScriptsArray[18] @0xA3B7EC)
	// ops in repo PerformOperation conventions (op5 size,
	// op9 push_back of the float bits, op10 index-read, op11
	// assign-at), following master_control_load_ctrl /
	// camera_sound_ctrl. The native bodies store the float
	// bits inline in the params array passed to
	// vtable+0x44; the repo ops take the value storage by
	// pointer (op9 the bits as the value word, op11 &value).
	static int NumberListCount(const uint32_t listWord)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[18];
		if (!listType || !word)
			return 0;
		int count = 0;
		int* pp[2] = { &count, (int*)&word };
		listType->PerformOperation(5, pp);
		return count;
	}
	static float NumberListIndexFloat(const uint32_t listWord, const int index)
	{
		uint32_t word = listWord;
		float out = 0.0f;
		DataType* const listType = (DataType*)GlobalScriptsArray[18];
		if (!listType || !word)
			return 0.0f;
		int idx = index;
		int* pp[3] = { (int*)&out, &idx, (int*)&word };
		listType->PerformOperation(10, pp);
		return out;
	}
	static void NumberListAssignFloat(const uint32_t listWord, const int index, const float value)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[18];
		if (!listType || !word)
			return;
		int idx = index;
		float val = value;
		int* pp[3] = { &idx, (int*)&val, (int*)&word };
		listType->PerformOperation(11, pp);
	}
	static void NumberListPushFloat(const uint32_t listWord, const float value)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[18];
		if (!listType || !word)
			return;
		const uint32_t bits = *reinterpret_cast<const uint32_t*>(&value);
		int* pp[2] = { (int*)(uintptr_t)bits, (int*)&word };
		listType->PerformOperation(9, pp);
	}

	// Native 0x787180 (field_60; thread handler for method
	// 0x13A, AddLocal x1 tINTEGER), 0x787180-0x7871F7 ret,
	// int3 pad to 0x787200; no jump table (cmp/dec chain on
	// [thread+0x40]+8 state). Purpose: the idle park for the
	// rumble node before the 0x13A init installs the 787670
	// scheduler thread. State 0: AdjustStackSize(1)
	// (0x48E6A0), then park. States 1/2: saved-callstack gate
	// index 2 (0x48E8F0); -1 -> pop tail (stack-size word -= 1,
	// PopFromCallstack 0x48E470 tail jmp), 1 -> plain ret,
	// else park. State >2: pop tail. Park @0x7871C7:
	// state=1, clear SleepRealTime/set Sleeping, deadline -1
	// (bit 25 is cleared before its test, so the native
	// GetSceneTime 0x48CD00 call always runs but its result is
	// discarded); MarkSleepingNoFrameWait models the observable
	// flag/deadline writes.
	static void Proc_787180(ScriptThread* t)
	{
		Trace("[master_ctrl_rumble_ctrl] thread 0x787180\n");
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		if (state == 0)
		{
			t->AdjustStackSize(1);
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

	// Native 0x787450-0x787661 ret, int3 pad to 0x787670
	// (script-local helper called from Proc_787670 with
	// (thread, &out) and CurrentScriptNode preset to the frame
	// node). Purpose: pick the loudest rumble channel -- scan
	// the params[0x08] list(number) for the first element
	// > 0.0f ([0x9B3490]); none (or an empty list) writes 9 to
	// *out. For a found channel i whose params[0x10] element
	// is not above its params[0x0C] element, *out = i. When
	// params[0x10][i] > params[0x0C][i], the channel is
	// remapped (1<->2, 3<->4, 5->6, 6->9, others identity),
	// params[0x10][i] is zeroed, params[0x08][mapped] takes
	// params[0x08][i], params[0x10][mapped] is zeroed,
	// params[0x0C][mapped] takes params[0x0C][i], and
	// *out = mapped. Journals: node _86B4B0(1) before the
	// scan and per element (plus one per rejected element),
	// (3),(2) at the found channel, (3) again before its
	// params[0x10] zero, (1)x2 before the mapped
	// params[0x08] store, (3) before the mapped params[0x10]
	// zero, (2)x2 before the mapped params[0x0C] store.
	// Counts are re-read from the params[0x08] list each step.
	static void Helper_787450(ScriptThread* t, uint32_t* out)
	{
		Trace("[master_ctrl_rumble_ctrl] helper 0x787450\n");
		(void)t;
		Node* const node = ScriptThread::CurrentScriptNode;
		float elem8 = 0.0f;
		float elem10 = 0.0f;
		float elemC = 0.0f;
		int mapped = 0;
		if (out)
			*out = 9;
		if (!node || !node->m_Parameters)
			return;
		node->_86B4B0(1);
		int count = NumberListCount(ParamWord(node, 0x08));
		if (count - 1 < 0)
			return;
		int index = 0;
		for (;;)
		{
			node->_86B4B0(1);
			elem8 = NumberListIndexFloat(ParamWord(node, 0x08), index);
			if (elem8 > 0.0f)
				break;
			node->_86B4B0(1);
			++index;
			count = NumberListCount(ParamWord(node, 0x08));
			if (index > count - 1)
				return;
		}
		node->_86B4B0(3);
		node->_86B4B0(2);
		elem10 = NumberListIndexFloat(ParamWord(node, 0x10), index);
		elemC = NumberListIndexFloat(ParamWord(node, 0x0C), index);
		if (!(elem10 > elemC))
		{
			if (out)
				*out = (uint32_t)index;
			return;
		}
		node->_86B4B0(3);
		NumberListAssignFloat(ParamWord(node, 0x10), index, 0.0f);
		mapped = index;
		switch (index)
		{
		case 3: mapped = 4; break;
		case 4: mapped = 3; break;
		case 1: mapped = 2; break;
		case 2: mapped = 1; break;
		case 5: mapped = 6; break;
		case 6: mapped = 9; break;
		default: break;
		}
		node->_86B4B0(1);
		node->_86B4B0(1);
		elem8 = NumberListIndexFloat(ParamWord(node, 0x08), index);
		NumberListAssignFloat(ParamWord(node, 0x08), mapped, elem8);
		node->_86B4B0(3);
		NumberListAssignFloat(ParamWord(node, 0x10), mapped, 0.0f);
		node->_86B4B0(2);
		node->_86B4B0(2);
		elemC = NumberListIndexFloat(ParamWord(node, 0x0C), index);
		NumberListAssignFloat(ParamWord(node, 0x0C), mapped, elemC);
		if (out)
			*out = (uint32_t)mapped;
	}

	// Native 0x786DA0-0x787171 ret, int3 pad to 0x787180
	// (script-local helper called from Proc_787670 with
	// (thread, &slot), slot holding the channel in
	// params[0x14]; the slot is only read).
	// Purpose: drive the vibration output node (Cache
	// params[0x254] node's params[0x30] node) with script -5
	// {motor, force} sends (0x869E60) for the selected rumble
	// channel pattern, bailing to ret whenever the thread
	// gains a saved callstack ([thread+0x3C]) between sends:
	//   0: {0,1.0} {1,0.0}
	//   1/5: {0,0.0} {1,1.0}
	//   2/6: {0,1.0} {1,0.0}
	//   3: {0,1.0} {1,1.0}
	//   4: {0,0.0} {1,0.0}
	//   7: {0,0.0} {1,0.0} {0,0.4} {1,0.0}   ([0x9B74F0]=0.4f)
	//   8: {0,0.0} {1,0.0} {0,0.05} {1,0.0}  ([0x9B3BE8]=0.05f)
	//   9: {0,0.0} {1,0.0}
	//   other: no sends.
	// No direct Gamepad vibration call occurs in this range;
	// the Cache254 vibration node's -5 handler owns it.
	static void Helper_786DA0(ScriptThread* t, int* slot)
	{
		Trace("[master_ctrl_rumble_ctrl] helper 0x786DA0\n");
		if (!slot)
			return;
		const int channel = *slot;
		auto saved = [&]() -> bool { return t && t->HasSavedCallStack(); };
		auto sendPattern = [&](const uint32_t motor, const float force) {
			uint32_t buf[2] = { motor, *reinterpret_cast<const uint32_t*>(&force) };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x30), -5, buf);
		};
		switch (channel)
		{
		case 0:
			sendPattern(0, 1.0f);
			if (saved())
				return;
			sendPattern(1, 0.0f);
			return;
		case 7:
			sendPattern(0, 0.0f);
			if (saved())
				return;
			sendPattern(1, 0.0f);
			if (saved())
				return;
			sendPattern(0, 0.4f);
			if (saved())
				return;
			sendPattern(1, 0.0f);
			return;
		case 8:
			sendPattern(0, 0.0f);
			if (saved())
				return;
			sendPattern(1, 0.0f);
			if (saved())
				return;
			sendPattern(0, 0.05f);
			if (saved())
				return;
			sendPattern(1, 0.0f);
			return;
		case 3:
			sendPattern(0, 1.0f);
			if (saved())
				return;
			sendPattern(1, 1.0f);
			return;
		case 4:
			sendPattern(0, 0.0f);
			if (saved())
				return;
			sendPattern(1, 0.0f);
			return;
		case 2:
		case 6:
			sendPattern(0, 1.0f);
			if (saved())
				return;
			sendPattern(1, 0.0f);
			return;
		case 1:
		case 5:
			sendPattern(0, 0.0f);
			if (saved())
				return;
			sendPattern(1, 1.0f);
			return;
		case 9:
			sendPattern(0, 0.0f);
			if (saved())
				return;
			sendPattern(1, 0.0f);
			return;
		default:
			return;
		}
	}

	// Native 0x787670 (thread handler for methods 0x12D/0x137,
	// AddLocal x1 tINTEGER), 0x787670-0x7879D0 ret, jump
	// table @0x7879D4 states 0..8 -> 7876A3, 7876BA x2, 787700,
	// 78795E, 78772E x2, 7878AD, 7878EF (read from the table
	// dwords); pop tail @0x7879BE. Purpose: the rumble
	// scheduler cycle. State 0: AdjustStackSize(1),
	// frame node SetScriptPriority(2) (0x4A0C40), sleep tail
	// (state=1, SetSleepTime(-1.0f,false) 0x48F2E0).
	// States 1/2: gate 2, Helper_787450 -> params[0x14],
	// node _86B4B0(4), then gate 3 into the common tail.
	// State 3: gate 3 into the common tail. Common tail: if
	// params[0x14] == 9, Helper_786DA0(9), gate 8, marker(5),
	// params[0x18]=9, sleep tail; else if params[0x14] equals
	// params[0x18], frame-wait tail directly; else
	// Helper_786DA0(params[0x14]), gate 4, frame-wait tail
	// (state=5, [thread+0x30] = (SceneTimeSynced ?
	// TotalFrames : NewFrameNumber)+1, params[0x18] =
	// params[0x14], after marker(5)). States 5/6: gate 6, then
	// per channel local0 (0..Common params[0x298]-1, reloaded
	// each cycle): marker(1)x2, params[0x08][i] -=
	// Scene::TimePassed (@0xA3DCC4) via op11, marker(3)x2,
	// params[0x10][i] += TimePassed, marker(1), and when the
	// decayed params[0x08][i] < 0.0f: marker(1) and zero it.
	// Then Helper_787450 -> params[0x14], marker(4), gate 7
	// into the common tail. State 4: gate 4 into the
	// frame-wait tail. State 7: gate 7 into the common tail.
	// State 8: gate 8 into the params[0x18]=9 sleep tail.
	// Gates are PopFromStackAndSetCurrent (0x48E8F0): -1 ->
	// pop tail (stack-size -= 1, PopFromCallstack), 1 -> plain
	// ret.
	static void Proc_787670(ScriptThread* t)
	{
		Trace("[master_ctrl_rumble_ctrl] thread 0x787670\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		uint32_t outWord = 0;
		int channelSlot = 0;
		int commonCount = 0;
		float decayed = 0.0f;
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
		auto sleepTail = [&]() {
			t->SetCurrentStackState(1);
			t->SetSleepTime(-1.0f, false);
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
		case 5:
		case 6: goto blockGate6;
		case 7: goto blockGate7;
		case 8: goto blockGate8;
		}
	blockInit:
		t->AdjustStackSize(1);
		if (node)
			node->SetScriptPriority(2);
		goto blockSleep;
	blockGate2:
		if (!gate(2))
			return;
		ScriptThread::CurrentScriptNode = node;
		Helper_787450(t, &outWord);
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x14, outWord);
		goto blockGate3;
	blockGate3:
		if (!gate(3))
			return;
		goto blockCommon;
	blockGate4:
		if (!gate(4))
			return;
		goto blockFrameWait;
	blockGate6:
		if (!gate(6))
			return;
		goto blockDecayLoop;
	blockGate7:
		if (!gate(7))
			return;
		goto blockCommon;
	blockGate8:
		if (!gate(8))
			return;
		goto blockSleep9;
	blockDecayLoop:
		t->CurrentLocalSlot(0) = 0;
		commonCount = (int)ParamWord(CommonScriptNode, 0x298);
		if (commonCount - 1 >= 0)
		{
			do
			{
				if (node)
				{
					node->_86B4B0(1);
					node->_86B4B0(1);
				}
				NumberListAssignFloat(ParamWord(node, 0x08), t->CurrentLocalSlot(0),
					NumberListIndexFloat(ParamWord(node, 0x08), t->CurrentLocalSlot(0)) - Scene::TimePassed);
				if (node)
				{
					node->_86B4B0(3);
					node->_86B4B0(3);
				}
				NumberListAssignFloat(ParamWord(node, 0x10), t->CurrentLocalSlot(0),
					NumberListIndexFloat(ParamWord(node, 0x10), t->CurrentLocalSlot(0)) + Scene::TimePassed);
				if (node)
					node->_86B4B0(1);
				decayed = NumberListIndexFloat(ParamWord(node, 0x08), t->CurrentLocalSlot(0));
				if (decayed < 0.0f)
				{
					if (node)
						node->_86B4B0(1);
					NumberListAssignFloat(ParamWord(node, 0x08), t->CurrentLocalSlot(0), 0.0f);
				}
				++t->CurrentLocalSlot(0);
				commonCount = (int)ParamWord(CommonScriptNode, 0x298);
			} while (t->CurrentLocalSlot(0) <= commonCount - 1);
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_787450(t, &outWord);
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x14, outWord);
		goto blockGate7;
	blockCommon:
		if (ParamWord(node, 0x14) == 9)
		{
			channelSlot = (int)ParamWord(node, 0x14);
			ScriptThread::CurrentScriptNode = node;
			Helper_786DA0(t, &channelSlot);
			goto blockGate8;
		}
		if (ParamWord(node, 0x14) == ParamWord(node, 0x18))
			goto blockFrameWait;
		channelSlot = (int)ParamWord(node, 0x14);
		ScriptThread::CurrentScriptNode = node;
		Helper_786DA0(t, &channelSlot);
		goto blockGate4;
	blockSleep9:
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x18, 9);
	blockSleep:
		sleepTail();
		return;
	blockFrameWait:
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x18, ParamWord(node, 0x14));
		t->SetCurrentStackState(5);
		t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	// Native 0x787200 (method id 0x12D, thread Proc_787670),
	// 0x787200-0x7872F6 ret, int3 pad to 0x787300: poll
	// Cache params[0x398] property 3 (0x869E80); == 0 -> the
	// DecreaseStateMessageCount (0x48CD50) tail directly.
	// Else node _86B4B0(1), op11 list8[args[0]] = float
	// args[1]; _86B4B0(2), op11 listC[args[0]] = float
	// args[2]; _86B4B0(3), op11 list10[args[0]] = 0.0f (all
	// Global[18] vtable+0x44 op11); clear Sleeping / frame
	// wait ([thread+0x34] &= ~0x1000000, [thread+0x30] = -1);
	// Decrease tail. Purpose: stamp one rumble channel's
	// current and peak amounts (and clear its decayed
	// amount) and wake the scheduler thread. Blocked while
	// Cache398 property 3 is clear.
	static void State_787200(ScriptThread* t, void* args)
	{
		Trace("[master_ctrl_rumble_ctrl] state 0x787200\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t poll = 0;
		PollEntityProp(ParamNode(CacheScriptNode, 0x398), 3, poll);
		if (poll != 0)
		{
			const int index = (int)ArgWord(args, 0);
			if (node)
				node->_86B4B0(1);
			NumberListAssignFloat(ParamWord(node, 0x08), index, ArgFloat(args, 1));
			if (node)
				node->_86B4B0(2);
			NumberListAssignFloat(ParamWord(node, 0x0C), index, ArgFloat(args, 2));
			if (node)
				node->_86B4B0(3);
			NumberListAssignFloat(ParamWord(node, 0x10), index, 0.0f);
			t->ClearSleepingAndFrameWait();
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x787300 (method id 0x137, thread Proc_787670),
	// 0x787300-0x78744A ret, int3 pad to 0x787450: local0 = 0;
	// while local0 <= Common params[0x298]-1 (count reloaded
	// each cycle, skipped when count-1 < 0): node _86B4B0(1),
	// op11 list8[local0] = 0.0f; _86B4B0(2), op11
	// listC[local0] = 0.0f; ++local0. Then send -5 {0,0.0f}
	// (0x869E60) to the Cache254 params[0x30] vibration node;
	// saved callstack -> Decrease tail directly; else send
	// -5 {1,0.0f} there and, when still no saved callstack,
	// clear Sleeping / frame wait; Decrease tail. Purpose:
	// reset every rumble channel and silence the vibration
	// output (the channel-9 pattern of Helper_786DA0).
	static void State_787300(ScriptThread* t, void*)
	{
		Trace("[master_ctrl_rumble_ctrl] state 0x787300\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		int commonCount = 0;
		t->CurrentLocalSlot(0) = 0;
		commonCount = (int)ParamWord(CommonScriptNode, 0x298);
		if (commonCount - 1 >= 0)
		{
			do
			{
				if (node)
					node->_86B4B0(1);
				NumberListAssignFloat(ParamWord(node, 0x08), t->CurrentLocalSlot(0), 0.0f);
				if (node)
					node->_86B4B0(2);
				NumberListAssignFloat(ParamWord(node, 0x0C), t->CurrentLocalSlot(0), 0.0f);
				++t->CurrentLocalSlot(0);
				commonCount = (int)ParamWord(CommonScriptNode, 0x298);
			} while (t->CurrentLocalSlot(0) <= commonCount - 1);
		}
		{
			uint32_t buf[2] = { 0, 0 };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x30), -5, buf);
		}
		if (!t->HasSavedCallStack())
		{
			uint32_t buf[2] = { 1, 0 };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x30), -5, buf);
			if (!t->HasSavedCallStack())
				t->ClearSleepingAndFrameWait();
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x787A00 (method id 0x13A, thread Proc_787180),
	// 0x787A00-0x787B07 ret, int3 pad to 0x787B10: local0 = 0
	// (Proc_787180's slot); while local0 <= Common
	// params[0x298]-1 (count reloaded each cycle, skipped
	// when count-1 < 0): node _86B4B0(1), op9 push_back 0.0f
	// onto params[0x08]; _86B4B0(2), op9 push_back 0.0f onto
	// params[0x0C]; _86B4B0(3), op9 push_back 0.0f onto
	// params[0x10] (Global[18] vtable+0x44 op9); ++local0.
	// Then StoreMethodInformation via the 0x48CE10 phase-0
	// wrapper (Proc_787180, 0, Proc_787670, node,
	// GlobalScriptsArray[200] @[0xA3BAC4]); Decrease tail.
	// Purpose: size the three per-channel rumble lists to
	// the Common channel count and hand this node to the
	// 787670 scheduler thread.
	static void State_787A00(ScriptThread* t, void*)
	{
		Trace("[master_ctrl_rumble_ctrl] state 0x787A00\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		int commonCount = 0;
		t->CurrentLocalSlot(0) = 0;
		commonCount = (int)ParamWord(CommonScriptNode, 0x298);
		if (commonCount - 1 >= 0)
		{
			do
			{
				if (node)
					node->_86B4B0(1);
				NumberListPushFloat(ParamWord(node, 0x08), 0.0f);
				if (node)
					node->_86B4B0(2);
				NumberListPushFloat(ParamWord(node, 0x0C), 0.0f);
				if (node)
					node->_86B4B0(3);
				NumberListPushFloat(ParamWord(node, 0x10), 0.0f);
				++t->CurrentLocalSlot(0);
				commonCount = (int)ParamWord(CommonScriptNode, 0x298);
			} while (t->CurrentLocalSlot(0) <= commonCount - 1);
		}
		t->StoreMethodInformation(&Proc_787180, 0, &Proc_787670, node,
		                          (Scriptbaked*)GlobalScriptsArray[200]);
		t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_ctrl_rumble_ctrl", "NodeLogical", false, true);

		//  *(inst+0x60) = 0x787180 at 0x787B58 in native ctor 0x787B10.
		inst->SetField60(&Proc_787180);

		inst->AddMember(0xbbb, nullptr, 0);
		inst->AddMember(0xbbc, nullptr, 0);
		inst->AddMember(0xbbd, nullptr, 0);
		inst->AddMember(0xbbe, nullptr, 0);
		inst->AddMember(0xbbf, (char*)"9", 0);
		inst->AddMember(0xbc0, (char*)"9", 0);
		//	Registrations extracted from native ctor 0x787B10
		//	(field_60 0x787180 above; 3 methods and 2 locals
		//	below in native order). All handlers/bodies are
		//	ported above.
		inst->AddMethod(0x12d, &Proc_787670, &State_787200);
		inst->AddMethod(0x137, &Proc_787670, &State_787300);
		inst->AddMethod(0x13a, &Proc_787180, &State_787A00);

		inst->AddLocal(&Proc_787180, tINTEGER);
		inst->AddLocal(&Proc_787670, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

master_ctrl_rumble_ctrl::Create();
