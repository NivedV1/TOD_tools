// master_control_save_ctrl_PC script class.
//
// Native ctor 0x77BC20 in TOD-GOG.exe (the "master_control_save_ctrl_PC"
// string at 0x9C7080 is pushed at 0x77BC4B and Scriptbaked ctor
// 0x48A530 is called at 0x77BC52 with ("master_control_save_ctrl_PC"
// @0x9C7080, "Node" @0x9BDE64, 0, 1); field_60 is stored at
// 0x77BC6B: movl $0x776510,0x60(%esi)). Then 24 AddMember calls
// (0x48AF10; order/defaults unchanged below), 25 AddMethod calls
// (0x48A690; push order per triple is state, thread, id) and 21
// AddLocal calls (0x48A700; push order is type, proc). Local types
// are the DataType* globals the ctor loads: [0xA3CEB8]=tINTEGER,
// [0xA3CEC0]=tNUMBER, [0xA3CEC4]=tTRUTH; an immediate 0 is null.
//
// Registration shape: 25 methods (ids 0x13A, 0x13B, 0x271, 0x39F x4,
// 0x3AE x6, 0x3B1, 0x3B2, 0x3B3, 0x3B4, 0x3B5 x6, 0x3B6, 0x3B7).
// Thread procs: 0x776510 (field_60, locals x1 null; methods
// 0x13A/0x13B/0x3B1/0x3B2), 0x7782A0 (locals tNUMBER x1; 0x271 and
// one 0x39F), 0x77B020 (locals x1 null; one 0x39F), 0x7783F0
// (locals x1 tINTEGER; one 0x39F), 0x77B770 (locals x1 tINTEGER;
// one 0x39F), 0x776980 (locals x1 null; one 0x3AE, one 0x3B5),
// 0x777620 (locals x1 null; one 0x3AE, one 0x3B5), 0x7787E0
// (locals tTRUTH x1 + tINTEGER x1; one 0x3AE, one 0x3B5, 0x3B6),
// 0x778CD0 (locals x1 null; one 0x3AE, one 0x3B5), 0x776F00
// (locals x1 null; one 0x3AE, one 0x3B5, 0x3B7) and 0x776C90
// (locals x1 null; one 0x3AE, one 0x3B5). Local-only procs:
// 0x779280 (null), 0x7765C0 (null), 0x776730 (null), 0x779370
// (tINTEGER), 0x77B350 (null), 0x779D40 (tINTEGER x2),
// 0x77AAB0 (tTRUTH + tINTEGER).
//
// Ported below: park Proc_776510 (field_60), thread machines
// 0x7765C0, 0x776730, 0x776980, 0x776C90, 0x776F00, 0x777620,
// 0x7782A0, 0x7783F0, 0x7787E0, 0x778CD0, 0x779280, 0x77AAB0,
// 0x77B020, 0x77B350, 0x77B770, 0x779370 and 0x779D40, all 25
// method states and helpers
// 0x7774F0, 0x777550, 0x7779A0 and 0x779050.
// StoreMethodInformation wrappers verified in GOG:
// 0x48CE10 forwards with a2=0 and 0x48CDF0 with a2=-1 into
// 0x48CD70; both are modelled with the repo StoreMethodInformation
// decreasing-only convention used by master_control_save_ctrl.
// ListType PerformOperation args are pointers to words in this
// port (see List*Word helpers below). The PC Store/Push script
// word is GlobalScriptsArray[371] (@0xA3BD70), not the generic
// file's [175].
//
// TODO: nothing outstanding in this file (25/25 methods,
// 21/21 locals, 18/18 procs: 11 thread handlers incl.
// field_60 + 7 local-only, incl. the 36-state 0x779370 and
// 33-state 0x779D40 machines). field_60
// (0x776510) is ported above.
#include <cstddef>
#include <cstring>

class master_control_save_ctrl_PC : public Scriptbaked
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

	// Purpose: MemoryCards::SetSaveFileSize @0x9262C0 asm-shim
	// (thiscall on the found MemoryCards node; MemoryCards.h
	// cannot be included inside LoadScripts() -- the generic
	// master_control_save_ctrl GetControlPos_Impl precedent).
	void SetSaveFileSize_Impl(unsigned int size)
		asm("_ZN11MemoryCards15SetSaveFileSizeEj");

	// Purpose: TextSlot::SetCurrentIndex @0x6F89B0 asm-shim
	// (thiscall on the TextSlot node; TextSlot.h cannot be
	// included inside LoadScripts() -- same precedent as the
	// MemoryCards shim above).
	void SetCurrentIndex_Impl(unsigned int index)
		asm("_ZN8TextSlot15SetCurrentIndexEj");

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
	// direct send, master_control idiom).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }

	// Purpose: native 0x869E80 thunk poll (script-entity property
	// read into out; zeroed first, save_ctrl precedent).
	static void PollEntityProp(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}
	// Purpose: native 0x86A6A0 script-entity property poll (node
	// method; out zeroed first, save_ctrl PollScriptProp precedent).
	static void PollScriptProp(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && IsRegisteredNode(node))
			node->GetScriptEntityPropertyValue((int)propertyIndex, (uint8_t*)&out);
	}
	// Purpose: poll a parent/context node's property through the
	// 0x869E80 thunk and return the word (poll-chain shorthand
	// for Helper_7779A0).
	static Node* PollNode869(Node* node, const uint32_t propertyIndex)
	{
		uint32_t word = 0;
		PollEntityProp(node, propertyIndex, word);
		return (Node*)(uintptr_t)word;
	}
	// Purpose: native 0x62E140 disable-flag helper (sets target
	// Disable bit unless current node is its params+0x84 self or
	// params+0x88 gate is set; save_ctrl copy).
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == ParamWord(node, 0x84))
			return;
		if (ParamWord(node, 0x88) != 0)
			return;
		if (!target || !IsRegisteredNode(target))
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	// Purpose: native 0x62E110 enable-flag helper (clears target
	// Disable bit unless Common params+0x88 is set; save_ctrl copy).
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || ParamWord(CommonScriptNode, 0x88) != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target || !IsRegisteredNode(target))
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	// Purpose: repo-convention ListType wrappers by global index
	// (216=list(integer) @A3BB04): args are pointers to words
	// (op11 assign: pp = {&index, &value, &listWord}).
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
	static uint32_t ListIndexWord(const uint32_t listWord, const int globalIndex, const int index)
	{
		uint32_t word = listWord;
		uint32_t out = 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !word)
			return 0;
		int idx = index;
		int* pp[3] = { (int*)&out, &idx, (int*)&word };
		listType->PerformOperation(10, pp);
		return out;
	}
	// Purpose: element 0 of a polled entity list (native manual
	// walk [word+4]->[+4]->[0] in 0x77AAB0/0x779370; modelled with
	// Global[65] list(entity) op10, save_ctrl precedent).
	static Node* ListElem0(const uint32_t listWord)
	{
		const uint32_t word = ListIndexWord(listWord, 65, 0);
		Node* const node = (Node*)(uintptr_t)word;
		return IsRegisteredNode(node) ? node : nullptr;
	}
	// Purpose: native 0x60FA50 TextBox SetTextSlotIndex on a node
	// (guarded like 0x77AAB0's slot stamps).
	static void SetTextSlot(Node* node, const int slotIndex)
	{
		if (node && EntityType::IsParentOf(tTextBox, node))
			static_cast<TextBox*>(node)->SetTextSlotIndex(slotIndex);
	}
	// Purpose: native @0x6F89B0 TextSlot::SetCurrentIndex on a
	// node (clamps index to [0, count-1] and stores it as the
	// current index; registered-node guard port-side).
	static void SetCurrentIndexGuarded(Node* node, const unsigned int index)
	{
		if (node && IsRegisteredNode(node))
			((master_control_save_ctrl_PC*)(void*)node)->SetCurrentIndex_Impl(index);
	}
	// Purpose: poll prop 2 on the parent node, journal marker 2
	// on it, then assign list(polled)[index] = value through
	// Global[216] (the repeated 0x776980/0x776C90/0x776F00 tail).
	static void Poll2JournalAssign(Node* parent, const int index, const uint32_t valueWord)
	{
		uint32_t poll = 0;
		PollEntityProp(parent, 2, poll);
		if (parent)
			parent->_86B4B0(2);
		ListAssignWord(poll, 216, index, valueWord);
	}
	// Purpose: poll a property on a node and enable the polled
	// target through Helper_62E110 under CommonScriptNode
	// (left set as native, e.g. 0x7783F0 state 6 tail).
	static void EnablePolled(ScriptThread* t, Node* node, const uint32_t propertyIndex, const bool useScriptPoll)
	{
		uint32_t word = 0;
		if (useScriptPoll)
			PollScriptProp(node, propertyIndex, word);
		else
			PollEntityProp(node, propertyIndex, word);
		int slot = (int)word;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(t, &slot);
	}
	// Purpose: poll a property on a node and disable the polled
	// target through Helper_62E140 under CommonScriptNode
	// (left set as native, e.g. 0x779370 enable/disable tails
	// ported as helpers in the machines below).
	static void DisablePolled(ScriptThread* t, Node* node, const uint32_t propertyIndex, const bool useScriptPoll)
	{
		uint32_t word = 0;
		if (useScriptPoll)
			PollScriptProp(node, propertyIndex, word);
		else
			PollEntityProp(node, propertyIndex, word);
		int slot = (int)word;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(t, &slot);
	}
	// Purpose: VM-thunk wake call @0x501050 -> @13126A0 (SecuROM
	// thunk; ecx = script thread, return discarded at every
	// site; modelled as the documented no-op wake, precedent
	// master_mission_ctrl VmCall_501050). Thread arg unused.
	static void VmCall_501050(ScriptThread*)
	{
	}
	// Purpose: shared native walk behind every 0x501050 site in
	// Helper_7779A0: sd = [node+0x20] (m_ScriptData); when sd and
	// thr = [sd+4] (m_ScriptThread) are both non-null, call
	// 0x501050 with ecx = thr (setne-tested). Wake the node's
	// script thread via the VM thunk.
	static void WakeNodeThread501050(Node* node)
	{
		if (node && node->m_ScriptData && node->m_ScriptData->m_ScriptThread)
			VmCall_501050(node->m_ScriptData->m_ScriptThread);
	}
	// Purpose: shared native flag clear in Helper_7779A0:
	// [thr+0x34] &= 0xF3FFFFFF on the node's script thread
	// (clears Suspended/MarkedForSuspend bits 26/27). Unsuspend
	// the node's script thread in place.
	static void ClearNodeThreadSuspendFlags(Node* node)
	{
		if (node && node->m_ScriptData && node->m_ScriptData->m_ScriptThread)
		{
			ScriptThread* const thr = node->m_ScriptData->m_ScriptThread;
			*reinterpret_cast<uint32_t*>(reinterpret_cast<char*>(thr) + 0x34) &= 0xF3FFFFFFu;
		}
	}
	// Purpose: Sprite GetSpriteSize (@5422D0) guarded: fills out
	// with the sprite size or zeroes when node is not a sprite.
	static void GetSpriteSizeGuarded(Node* node, Vector4f& out)
	{
		out = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
		if (node && EntityType::IsParentOf(tSprite, node))
			static_cast<Sprite*>(node)->GetSpriteSize(out);
	}
	// Purpose: Sprite SetSpriteSize (@8F3AA0) guarded.
	static void SetSpriteSizeGuarded(Node* node, const Vector4f& size)
	{
		if (node && EntityType::IsParentOf(tSprite, node))
			static_cast<Sprite*>(node)->SetSpriteSize(size);
	}

	// Native 0x776510 (field_60; thread handler for methods
	// 0x13A/0x13B/0x3B1/0x3B2, AddLocal x1 null), 0x776510-0x776579.
	// Purpose: park thread handler for the PC save controller:
	// state 0 parks directly (state 1, Sleeping set / SleepRealTime
	// clear, scene-time read, deadline -1); states 1/2 gate pop(2)
	// (-1 pops with no stack-size decrement -- distinct from the
	// generic save_ctrl park -- 1 returns, else parks); other
	// states pop.
	static void Proc_776510(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PC] thread 0x776510\n");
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

	// Native 0x779280 (local-only proc installed by
	// State_77AFF0's StoreMethodInformation; AddLocal x1 null),
	// jump table @0x77932C states 0..4 -> 7792FF, 77929E x2,
	// 7792E5 x2. Purpose: chain into Proc_7782A0: state 0 pushes
	// Proc_7782A0 via PushToCallStack (Global[371] @0xA3BD70) and
	// returns; states 1/2 gate pop(2) then frame-wait park
	// (state 3); states 3/4 gate pop(4) then the push block.
	static void Proc_779280(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PC] thread 0x779280\n");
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
		t->PushToCallStack(&Proc_7782A0, 0, node, (void*)GlobalScriptsArray[371]);
	}

	// Native 0x7765C0 (local-only proc, AddLocal x1 null), jump
	// table @0x776718 states 0..5 -> 7765DE, 776667, 7766A6 x2,
	// 7766F1 x2. Purpose: fade-in driver for the Cache params+0x314
	// node: state 0 pops when that node IsDisabled, else sets its
	// property 0x28 to 1.0f and sends -5 {node, 0.3f} to the
	// Cache254 params+0x60 node, then gate(1) sleeps 0.3s realtime
	// (state 2); states 2/3 gate(3) then frame-wait park (state 4);
	// states 4/5 gate(5) then pop.
	static void Proc_7765C0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PC] thread 0x7765c0\n");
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
		if (state < 0 || state > 5)
		{
			t->PopFromCallstack();
			return;
		}
		if (state == 2 || state == 3)
		{
			if (!gate(3))
				return;
			t->SetCurrentStackState(4);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
		if (state == 4 || state == 5)
		{
			if (!gate(5))
				return;
			t->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			Node* const node314 = ParamNode(CacheScriptNode, 0x314);
			bool disabled = false;
			if (node314)
				node314->IsDisabled(&disabled);
			if (disabled)
			{
				t->PopFromCallstack();
				return;
			}
			const float one = 1.0f;
			if (node314)
				node314->CallPropertySetter(0x28, &one);
			const float fade = 0.3f;
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x314), 0 };
			buf[1] = *reinterpret_cast<const uint32_t*>(&fade);
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60), -5, buf);
		}
		if (!gate(1))
			return;
		t->SetCurrentStackState(2);
		t->SetSleepTime(0.3f, true);
	}
	// Native 0x776730 (local-only proc, AddLocal x1 null), jump
	// table @0x776954 states 0..9 -> 776751, 7767C1, 776847,
	// 776887 x2, 7768B5 x2, 776902 x2, 77692A. Purpose: boot/fade
	// machine: state 0 sets scene time multiplier 1.0f and, when
	// the Cache params+0x314 node is not disabled, enables it
	// (@62E110 under Common); when disabled it jumps to the
	// TriggerGlobalScript(0x39F) tail. States 1/2 set the node's
	// property 0x28 to 1.0f, send -4 {node, 0.3f} to the Cache254
	// params+0x60 node and sleep 0.3s realtime (state 3);
	// states 3/4 gate(4) frame-wait park (state 5); states 5/6
	// gate(6) frame-wait park (state 7); states 7/8 gate(8) then
	// TriggerGlobalScript(0x39F); state 9 gate(9) then pop.
	static void Proc_776730(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PC] thread 0x776730\n");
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
		switch (state)
		{
		case 0:
		{
			if (node)
			{
				Entity* const scene = node->GetScene();
				if (scene)
					static_cast<Scene*>(scene)->SetTimeMultiplier(1.0f);
			}
			Node* const node314 = ParamNode(CacheScriptNode, 0x314);
			bool disabled = false;
			if (node314)
				node314->IsDisabled(&disabled);
			if (!disabled)
			{
				if (node)
					node->TriggerGlobalScript(0x39f, nullptr);
				if (!gate(9))
					return;
				t->PopFromCallstack();
				return;
			}
			int slot = (int)ParamWord(CacheScriptNode, 0x314);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
		case 1:
			if (!gate(1))
				return;
		{
			Node* const node314 = ParamNode(CacheScriptNode, 0x314);
			const float one = 1.0f;
			if (node314)
				node314->CallPropertySetter(0x28, &one);
			const float fade = 0.3f;
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x314), 0 };
			buf[1] = *reinterpret_cast<const uint32_t*>(&fade);
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60), -4, buf);
		}
		case 2:
			if (!gate(2))
				return;
			t->SetCurrentStackState(3);
			t->SetSleepTime(0.3f, true);
			return;
		case 3:
		case 4:
			if (!gate(4))
				return;
			t->SetCurrentStackState(5);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		case 5:
		case 6:
			if (!gate(6))
				return;
			t->SetCurrentStackState(7);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		case 7:
		case 8:
			if (!gate(8))
				return;
			if (node)
				node->TriggerGlobalScript(0x39f, nullptr);
		case 9:
			if (!gate(9))
				return;
			t->PopFromCallstack();
			return;
		default:
			t->PopFromCallstack();
			return;
		}
	}

	// Native 0x776980 (thread handler for methods 0x3AE/0x3B5,
	// AddLocal x1 null), jump table @0x776C60 states 0..8 ->
	// 7769A1, 7769B0, 7769E1, 776A1D, 776A5D x2, 776BF8, 776C18 x2.
	// Purpose: enter sequence on the callstack node's parent:
	// TriggerGlobalScript(0x3A9), (0x3AA) and (0x3A6, {0}) in
	// gate(1)/gate(2)/gate(3) stages, sleep 0.31s (state 4);
	// states 4/5 gate(5) then stamp the parent prop-2 list
	// [0]=0x13F when Cache params+0x264 prop 0x4D polls 1 else
	// [0]=0x8C, [1]=0x18, [2]=0x19, set parent property 0xC05=1
	// and property 1 to 0.0f (AddScriptProperty) and
	// TriggerGlobalScript(0x3AB); state 6 gate(6) and states
	// 7/8 gate(8) fall to the sleep tail (state 7, -1.0s).
	static void Proc_776980(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PC] thread 0x776980\n");
		Node* const node = t->CurrentCallStackNode();
		Node* const parent = node ? node->m_Parent : nullptr;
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
		switch (state)
		{
		case 0:
			if (parent)
				parent->TriggerGlobalScript(0x3a9, nullptr);
		case 1:
			if (!gate(1))
				return;
			if (parent)
				parent->TriggerGlobalScript(0x3aa, nullptr);
		case 2:
			if (!gate(2))
				return;
		{
			uint32_t buf[1] = { 0 };
			if (parent)
				parent->TriggerGlobalScript(0x3a6, buf);
		}
		case 3:
			if (!gate(3))
				return;
			t->SetCurrentStackState(4);
			t->SetSleepTime(0.31f, false);
			return;
		case 4:
		case 5:
			if (!gate(5))
				return;
		{
			uint32_t poll4d = 0;
			PollEntityProp(ParamNode(CacheScriptNode, 0x264), 0x4d, poll4d);
			Poll2JournalAssign(parent, 0, poll4d == 1 ? 0x13f : 0x8c);
			Poll2JournalAssign(parent, 1, 0x18);
			Poll2JournalAssign(parent, 2, 0x19);
			if (parent)
			{
				uint32_t buf1[1] = { 1 };
				parent->CallPropertySetter(0xc05, buf1);
				const float zero = 0.0f;
				parent->AddScriptProperty(1, reinterpret_cast<const uint32_t*>(&zero));
				parent->TriggerGlobalScript(0x3ab, nullptr);
			}
		}
		case 6:
			if (!gate(6))
				return;
			t->SetCurrentStackState(7);
			t->SetSleepTime(-1.0f, false);
			return;
		case 7:
		case 8:
			if (!gate(8))
				return;
			t->SetCurrentStackState(7);
			t->SetSleepTime(-1.0f, false);
			return;
		default:
			t->PopFromCallstack();
			return;
		}
	}


	// Native 0x776C90 (thread handler for methods 0x3AE/0x3B5,
	// AddLocal x1 null), jump table @0x776ED4 states 0..7 ->
	// 776CB1, 776CC0, 776CFC, 776D3C x2, 776E6D, 776E8D x2.
	// Purpose: twin of Proc_776980 without the Cache264 prop-0x4D
	// branch: TriggerGlobalScript(0x3A9), then (0x3A6, {0}) in
	// gate(1)/gate(2) stages, sleep 0.31s (state 3); states 3/4
	// gate(4) then stamp parent prop-2 list [0]=0x8D, [1]=0x18,
	// [2]=0x19, set parent property 0xC05=2 and property 1 to
	// 0.0f and TriggerGlobalScript(0x3AB); state 5 gate(5) and
	// states 6/7 gate(7) fall to the sleep tail (state 6, -1.0s).
	static void Proc_776C90(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PC] thread 0x776c90\n");
		Node* const node = t->CurrentCallStackNode();
		Node* const parent = node ? node->m_Parent : nullptr;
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
		switch (state)
		{
		case 0:
			if (parent)
				parent->TriggerGlobalScript(0x3a9, nullptr);
		case 1:
			if (!gate(1))
				return;
		{
			uint32_t buf[1] = { 0 };
			if (parent)
				parent->TriggerGlobalScript(0x3a6, buf);
		}
		case 2:
			if (!gate(2))
				return;
			t->SetCurrentStackState(3);
			t->SetSleepTime(0.31f, false);
			return;
		case 3:
		case 4:
			if (!gate(4))
				return;
			Poll2JournalAssign(parent, 0, 0x8d);
			Poll2JournalAssign(parent, 1, 0x18);
			Poll2JournalAssign(parent, 2, 0x19);
			if (parent)
			{
				uint32_t buf2[1] = { 2 };
				parent->CallPropertySetter(0xc05, buf2);
				const float zero = 0.0f;
				parent->AddScriptProperty(1, reinterpret_cast<const uint32_t*>(&zero));
				parent->TriggerGlobalScript(0x3ab, nullptr);
			}
		case 5:
			if (!gate(5))
				return;
			t->SetCurrentStackState(6);
			t->SetSleepTime(-1.0f, false);
			return;
		case 6:
		case 7:
			if (!gate(7))
				return;
			t->SetCurrentStackState(6);
			t->SetSleepTime(-1.0f, false);
			return;
		default:
			t->PopFromCallstack();
			return;
		}
	}


	// Native 0x777620 (thread handler for methods 0x3AE/0x3B5,
	// AddLocal x1 null), jump table @0x777844 states 0..9 ->
	// 777645, 777654, 7776B6, 7776F2, 777733 x2, 777764, 7777D9,
	// 7777FA x2. Purpose: parent enter sequence:
	// TriggerGlobalScript(0x3A5); gate(1) then parent prop-0xE
	// poll -- on nonzero, journal 0xA on the node, params+0x30=
	// 0x20 and StoreMethodInformation over this proc installing
	// Proc_776F00 (a2=-1); gate(2) then TriggerGlobalScript
	// (0x3A6, {0}); sleep 0.31s (state 4); states 4/5 gate(5)
	// then TriggerGlobalScript(0x3A7); state 6 gate(6) then
	// stamp parent prop-2 list [0]=0 with the poll/journal pair
	// and TriggerGlobalScript(0x3A8); state 7 gate(7) and
	// states 8/9 gate(9) fall to the sleep tail (state 8, -1.0s).
	static void Proc_777620(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PC] thread 0x777620\n");
		Node* const node = t->CurrentCallStackNode();
		Node* const parent = node ? node->m_Parent : nullptr;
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
		switch (state)
		{
		case 0:
			if (parent)
				parent->TriggerGlobalScript(0x3a5, nullptr);
		case 1:
			if (!gate(1))
				return;
		{
			uint32_t pollE = 0;
			PollEntityProp(parent, 0xe, pollE);
			if (pollE != 0)
			{
				if (node)
					node->_86B4B0(0xa);
				SetParamWord(node, 0x30, 0x20);
				t->StoreMethodInformation(&Proc_777620, -1, &Proc_776F00, node,
				                          (Scriptbaked*)GlobalScriptsArray[371]);
			}
		}
		case 2:
			if (!gate(2))
				return;
		{
			uint32_t buf[1] = { 0 };
			if (parent)
				parent->TriggerGlobalScript(0x3a6, buf);
		}
		case 3:
			if (!gate(3))
				return;
			t->SetCurrentStackState(4);
			t->SetSleepTime(0.31f, false);
			return;
		case 4:
		case 5:
			if (!gate(5))
				return;
			if (parent)
				parent->TriggerGlobalScript(0x3a7, nullptr);
		case 6:
			if (!gate(6))
				return;
			Poll2JournalAssign(parent, 0, 0);
			if (parent)
				parent->TriggerGlobalScript(0x3a8, nullptr);
		case 7:
			if (!gate(7))
				return;
			t->SetCurrentStackState(8);
			t->SetSleepTime(-1.0f, false);
			return;
		case 8:
		case 9:
			if (!gate(9))
				return;
			t->SetCurrentStackState(8);
			t->SetSleepTime(-1.0f, false);
			return;
		default:
			t->PopFromCallstack();
			return;
		}
	}


	// Native 0x776F00 (thread handler for methods 0x3AE/0x3B5/
	// 0x3B7, AddLocal x1 null), jump table @0x777488 states
	// 0..5 -> 776F31, 776F3F, 776F73, 77741F, 77743E x2.
	// Purpose: parent mode-stamp machine: TriggerGlobalScript
	// (0x3A9, nullptr); gate(1) then TriggerGlobalScript(0x3A6,
	// {0}); gate(2) then AddScriptProperty(1, 0.0f) on the
	// parent and a params+0x30 mode tree stamping the parent
	// prop-2 list (each stamp re-polls prop 2 and journals 2 on
	// the parent): modes 0x15/0x06/0x19 stamp [0]=3,[1]=0x54
	// (with params+0x50=-1 + journal 0x12 when params+0x50 ==
	// params+0x10) and set property 0xC05=1; 0x12 stamps
	// [0]=0xB0,[2]=0x1B,[1]=0x1A + 0xC05=1; 0x1A stamps [0]=0xAD
	// with the same tail; 0x20 [0]=0xB3; 0x02 [0]=0xAF,[2]=0x80,
	// [1]=0x1A + 0xC05=1; 0x11 [0]=0x13; 0x18/0x26 [0]=0x86,
	// property 0x41=0, property 1=3.0f; 0x01 [0]=0x7F, property
	// 1=3.0f; 0x0F/0x24/0x1B [0]=0x145; other modes nothing.
	// All paths then TriggerGlobalScript(0x3AB) on the parent;
	// gate(3) and states 4/5 gate(5) fall to sleep (state 4,
	// -1.0s).
	static void Proc_776F00(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PC] thread 0x776f00\n");
		Node* const node = t->CurrentCallStackNode();
		Node* const parent = node ? node->m_Parent : nullptr;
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
		switch (state)
		{
		case 0:
			if (parent)
				parent->TriggerGlobalScript(0x3a9, nullptr);
		case 1:
			if (!gate(1))
				return;
		{
			uint32_t buf[1] = { 0 };
			if (parent)
				parent->TriggerGlobalScript(0x3a6, buf);
		}
		case 2:
			if (!gate(2))
				return;
		{
			if (parent)
			{
				const float zero = 0.0f;
				parent->AddScriptProperty(1, reinterpret_cast<const uint32_t*>(&zero));
			}
			const uint32_t mode = ParamWord(node, 0x30);
			auto setC05One = [&]() {
				if (parent)
				{
					uint32_t one[1] = { 1 };
					parent->CallPropertySetter(0xc05, one);
				}
			};
			auto addPropOne3 = [&]() {
				if (parent)
				{
					const float three = 3.0f;
					parent->AddScriptProperty(1, reinterpret_cast<const uint32_t*>(&three));
				}
			};
			if (mode == 0x15 || mode == 0x06 || mode == 0x19)
			{
				if (ParamWord(node, 0x50) == ParamWord(node, 0x10))
				{
					if (node)
						node->_86B4B0(0x12);
					SetParamWord(node, 0x50, 0xffffffff);
				}
				Poll2JournalAssign(parent, 0, 3);
				Poll2JournalAssign(parent, 1, 0x54);
				setC05One();
			}
			else if (mode == 0x12)
			{
				Poll2JournalAssign(parent, 0, 0xb0);
				Poll2JournalAssign(parent, 2, 0x1b);
				Poll2JournalAssign(parent, 1, 0x1a);
				setC05One();
			}
			else if (mode == 0x1a)
			{
				Poll2JournalAssign(parent, 0, 0xad);
				Poll2JournalAssign(parent, 2, 0x1b);
				Poll2JournalAssign(parent, 1, 0x1a);
				setC05One();
			}
			else if (mode == 0x20)
			{
				Poll2JournalAssign(parent, 0, 0xb3);
			}
			else if (mode == 0x02)
			{
				Poll2JournalAssign(parent, 0, 0xaf);
				Poll2JournalAssign(parent, 2, 0x80);
				Poll2JournalAssign(parent, 1, 0x1a);
				setC05One();
			}
			else if (mode == 0x11)
			{
				Poll2JournalAssign(parent, 0, 0x13);
			}
			else if (mode == 0x18 || mode == 0x26)
			{
				Poll2JournalAssign(parent, 0, 0x86);
				if (parent)
				{
					uint32_t zeroWord[1] = { 0 };
					parent->AddScriptProperty(0x41, zeroWord);
				}
				addPropOne3();
			}
			else if (mode == 0x01)
			{
				Poll2JournalAssign(parent, 0, 0x7f);
				addPropOne3();
			}
			else if (mode == 0x0f || mode == 0x24 || mode == 0x1b)
			{
				Poll2JournalAssign(parent, 0, 0x145);
			}
			if (parent)
				parent->TriggerGlobalScript(0x3ab, nullptr);
		}
		case 3:
			if (!gate(3))
				return;
			t->SetCurrentStackState(4);
			t->SetSleepTime(-1.0f, false);
			return;
		case 4:
		case 5:
			if (!gate(5))
				return;
			t->SetCurrentStackState(4);
			t->SetSleepTime(-1.0f, false);
			return;
		default:
			t->PopFromCallstack();
			return;
		}
	}

	// Native 0x7782A0 (thread handler for methods 0x271/0x39F,
	// AddLocal x1 tNUMBER), jump table @0x7783B0 states 0..3 ->
	// 7782C1, 77834E, 77836B x2. Purpose: boot machine: state 0
	// AdjustStackSize(1), zero local0, and when the node's
	// params+0x30 is 0x1D/5/3/2/6/0x20, poll Cache params+0x264
	// node's params+0x30 node prop 0x4D, journal 0x12 on the
	// Cache264 node, store the poll in its params+0x50 and send
	// -13 to the Cache254 node, then gate(1); unmatched modes
	// skip the gate. States 1/2 gate(1)/(3) fall to the sleep
	// tail (state 2, -1.0s); other states pop (no decrement).
	static void Proc_7782A0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PC] thread 0x7782a0\n");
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
		auto sleepTail = [&]() {
			t->SetCurrentStackState(2);
			t->SetSleepTime(-1.0f, false);
		};
		switch (state)
		{
		case 0:
		{
			t->AdjustStackSize(1);
			t->CurrentLocalSlot(0) = 0;
			const uint32_t mode = ParamWord(node, 0x30);
			if (mode == 0x1d || mode == 0x05 || mode == 0x03 || mode == 0x02 || mode == 0x06 || mode == 0x20)
			{
				Node* const cache264 = ParamNode(CacheScriptNode, 0x264);
				uint32_t poll = 0;
				PollEntityProp(ParamNode(cache264, 0x30), 0x4d, poll);
				if (cache264)
					cache264->_86B4B0(0x12);
				SetParamWord(cache264, 0x50, poll);
				SendScript(ParamNode(CacheScriptNode, 0x254), -13, nullptr);
				if (!gate(1))
					return;
			}
			sleepTail();
			return;
		}
		case 1:
			if (!gate(1))
				return;
			sleepTail();
			return;
		case 2:
		case 3:
			if (!gate(3))
				return;
			sleepTail();
			return;
		default:
			t->PopFromCallstack();
			return;
		}
	}
	// Native 0x7783F0 (thread handler for method 0x39F,
	// AddLocal x1 tINTEGER), jump table @0x77863C states 0..9 ->
	// 778411, 778435, 77847A, 7784E6, 77853A x2, 77857E, 7785D1,
	// 778611 x2. Purpose: boot machine: state 0 AdjustStackSize
	// (1) and send -22 (nullptr args) to the Cache254 node;
	// gate(1) then scene TriggerScript(0x46,0x4B,{1}); gate(2)
	// then AddScriptProperty(0x12, 1) on the Cache254 node and
	// TriggerGlobalScript(0x3A2, {0}) on the parent; gate(3)
	// frame-wait park (state 4); states 4/5 gate(5) then send
	// -14 to the Cache254 params+0x3C node; state 6 gate(6)
	// then enable the parent prop-0x1B poll target (@62E110
	// under Common); state 7 gate(7) pushes Proc_777620
	// (state 8, Global[371]); states 8/9 gate(9) pop tail
	// (StackSize decremented once, then PopFromCallstack).
	static void Proc_7783F0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PC] thread 0x7783f0\n");
		Node* const node = t->CurrentCallStackNode();
		Node* const parent = node ? node->m_Parent : nullptr;
		const int state = t->CurrentStackState();
		auto gate = [&](const int gateIndex) -> bool {
			if (!t->HasSavedCallStack())
				return true;
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				t->DecrementStackSize();
				t->PopFromCallstack();
				return false;
			}
			return result != 1;
		};
		switch (state)
		{
		case 0:
			t->AdjustStackSize(1);
			SendScript(ParamNode(CacheScriptNode, 0x254), -22, nullptr);
		case 1:
			if (!gate(1))
				return;
		{
			Entity* const scene = node ? node->GetScene() : nullptr;
			uint32_t buf[1] = { 1 };
			if (scene)
				((Node*)scene)->TriggerScript(0x46, 0x4b, (const uint8_t*)buf);
		}
		case 2:
			if (!gate(2))
				return;
		{
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			uint32_t one[1] = { 1 };
			if (cache254)
				cache254->AddScriptProperty(0x12, one);
			uint32_t buf[1] = { 0 };
			if (parent)
				parent->TriggerGlobalScript(0x3a2, buf);
		}
		case 3:
			if (!gate(3))
				return;
			t->SetCurrentStackState(4);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		case 4:
		case 5:
			if (!gate(5))
				return;
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -14, nullptr);
		case 6:
			if (!gate(6))
				return;
			EnablePolled(t, parent, 0x1b, false);
		case 7:
			if (!gate(7))
				return;
			t->SetCurrentStackState(8);
			t->PushToCallStack(&Proc_777620, 0, node, (void*)GlobalScriptsArray[371]);
			return;
		case 8:
		case 9:
			if (!gate(9))
				return;
			t->DecrementStackSize();
			t->PopFromCallstack();
			return;
		default:
			t->DecrementStackSize();
			t->PopFromCallstack();
			return;
		}
	}

	// Native 0x77B020 (thread handler for method 0x39F,
	// AddLocal x1 null), jump table @0x77B1FC states 0..8 ->
	// 77B043, 77B05E, 77B0A3, 77B0F3, 77B145 x2, 77B196, 77B1D4 x2.
	// Purpose: boot machine twin of Proc_7783F0 without the
	// stack adjustment: send -22 to the Cache254 node;
	// gate(1) scene TriggerScript(0x46,0x4B,{1}); gate(2)
	// journal 0x16 on the node, params+0x60=3 and
	// TriggerGlobalScript(0x3A2, {1}) on the parent; gate(3)
	// frame-wait park (state 4); states 4/5 gate(5) enable the
	// parent prop-0x1B poll target; state 6 gate(6) pushes
	// Proc_77AAB0 (state 7); states 7/8 gate(8) pop.
	static void Proc_77B020(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PC] thread 0x77b020\n");
		Node* const node = t->CurrentCallStackNode();
		Node* const parent = node ? node->m_Parent : nullptr;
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
		switch (state)
		{
		case 0:
			SendScript(ParamNode(CacheScriptNode, 0x254), -22, nullptr);
		case 1:
			if (!gate(1))
				return;
		{
			Entity* const scene = node ? node->GetScene() : nullptr;
			uint32_t buf[1] = { 1 };
			if (scene)
				((Node*)scene)->TriggerScript(0x46, 0x4b, (const uint8_t*)buf);
		}
		case 2:
			if (!gate(2))
				return;
			if (node)
				node->_86B4B0(0x16);
			SetParamWord(node, 0x60, 3);
		{
			uint32_t buf[1] = { 1 };
			if (parent)
				parent->TriggerGlobalScript(0x3a2, buf);
		}
		case 3:
			if (!gate(3))
				return;
			t->SetCurrentStackState(4);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		case 4:
		case 5:
			if (!gate(5))
				return;
			EnablePolled(t, parent, 0x1b, false);
		case 6:
			if (!gate(6))
				return;
			t->SetCurrentStackState(7);
			t->PushToCallStack(&Proc_77AAB0, 0, node, (void*)GlobalScriptsArray[371]);
			return;
		case 7:
		case 8:
			if (!gate(8))
				return;
			t->PopFromCallstack();
			return;
		default:
			t->PopFromCallstack();
			return;
		}
	}

	// Native 0x778CD0 (thread handler for methods 0x3AE/0x3B5,
	// AddLocal x1 null), jump table @0x778F64 states 0..8 ->
	// 778CF4, 778D35, 778D71, 778DF6 x2, 778F0F, 778DCA,
	// 778F1D x2. Purpose: slot probe machine: state 0 probes
	// the params+0x0C node with TriggerScript(0x4A,0x10C,
	// {params+0x10, params+0x14} on the params+0x0C node);
	// on a nonzero result it TriggerGlobalScripts(0x3A9) on the
	// parent then gate(1)/TriggerGlobalScript(0x3A6,{0})/
	// gate(2) sleep 0.31s (state 3); on zero it installs
	// Proc_7787E0 over this proc (a2=-1) then gate(6) sleep
	// tail. States 3/4 gate(4) then stamp parent prop-2 list
	// [0]=0x9D,[1]=0x18,[2]=0x19, set parent property 0xC05=2
	// and TriggerGlobalScript(0x3AB), then gate(5) sleep tail
	// (state 7, -1.0s); state 5 gate(5) and states 6/7/8
	// gate(6)/gate(8) also sleep.
	static void Proc_778CD0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PC] thread 0x778cd0\n");
		Node* const node = t->CurrentCallStackNode();
		Node* const parent = node ? node->m_Parent : nullptr;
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
		auto sleepTail = [&]() {
			t->SetCurrentStackState(7);
			t->SetSleepTime(-1.0f, false);
		};
		switch (state)
		{
		case 0:
		{
			uint32_t buf[3] = { 0, ParamWord(node, 0x14), ParamWord(node, 0x10) };
			if (Node* const target = ParamNode(node, 0xc))
				target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
			if (buf[0] == 0)
			{
				t->StoreMethodInformation(&Proc_778CD0, -1, &Proc_7787E0, node,
				                          (Scriptbaked*)GlobalScriptsArray[371]);
				if (!gate(6))
					return;
				sleepTail();
				return;
			}
			if (parent)
				parent->TriggerGlobalScript(0x3a9, nullptr);
		}
		case 1:
			if (!gate(1))
				return;
		{
			uint32_t buf[1] = { 0 };
			if (parent)
				parent->TriggerGlobalScript(0x3a6, buf);
		}
		case 2:
			if (!gate(2))
				return;
			t->SetCurrentStackState(3);
			t->SetSleepTime(0.31f, false);
			return;
		case 3:
		case 4:
			if (!gate(4))
				return;
			Poll2JournalAssign(parent, 0, 0x9d);
			Poll2JournalAssign(parent, 1, 0x18);
			Poll2JournalAssign(parent, 2, 0x19);
			if (parent)
			{
				uint32_t buf2[1] = { 2 };
				parent->CallPropertySetter(0xc05, buf2);
				parent->TriggerGlobalScript(0x3ab, nullptr);
			}
			if (!gate(5))
				return;
			sleepTail();
			return;
		case 5:
			if (!gate(5))
				return;
			sleepTail();
			return;
		case 6:
			if (!gate(6))
				return;
			sleepTail();
			return;
		case 7:
		case 8:
			if (!gate(8))
				return;
			sleepTail();
			return;
		default:
			t->PopFromCallstack();
			return;
		}
	}
	// Native 0x7787E0 (thread handler for methods 0x3AE/0x3B5/
	// 0x3B6, AddLocal tTRUTH x1 + tINTEGER x1), jump table
	// @0x778C44 states 0..9 -> 778806, 77890A, 77897B, 778A9A,
	// 778AD6, 778B07, 778B65, 778BD3, 778BF5 x2. Purpose: slot
	// scan machine: state 0 AdjustStackSize(2), zero locals and
	// probe slots 0..11 with TriggerScript(0x4A,0x10C,{out,
	// params+0x14,slot}) on the params+0x0C node (local0=1 on
	// the first hit), AddScriptProperty(0x36, 1) on the parent,
	// then: local0==0 -- TriggerScript(0x51,0x113) size probe;
	// when size < params+0x18<<10 or params+0x4C!=0, journal
	// 0xA/params+0x30=0xF/install Proc_776F00, gate(1), then
	// TriggerScript(0x4B,0x10D) (zero: journal 0xA/0x13/install,
	// gate(2)); else straight to the 0x4B probe. local0!=0 --
	// the 0x51 probe, then (same size/flag test) a rescan loop
	// slots 1..10 with the 0x4A probe (local0 reset first);
	// still clear: journal 0xA/0xF/install, gate(3). Converges
	// on TriggerGlobalScript(0x3A6,{0}) on the parent; then
	// TriggerGlobalScript(0x3A7), then parent prop-0x10 poll
	// (journal 0x10): empty prop-0x10 list TriggerGlobalScript
	// (0x3AE, nullptr) on the node itself, stamp parent prop-2
	// list [0]=0 and TriggerGlobalScript(0x3A8); gate(7) and
	// states 8/9 gate(9) sleep (state 8, -1.0s). Pop tail
	// subtracts 2 stack slots. Gate(1)/gate(2) are the state
	// 1/2 entries; gate(3) is state 3.
	static void Proc_7787E0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PC] thread 0x7787e0\n");
		Node* const node = t->CurrentCallStackNode();
		Node* const parent = node ? node->m_Parent : nullptr;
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
		auto probe4A = [&](const int slot) -> uint32_t {
			uint32_t buf[3] = { 0, ParamWord(node, 0x14), (uint32_t)slot };
			if (Node* const target = ParamNode(node, 0xc))
				target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
			return buf[0];
		};
		auto probe51 = [&]() -> uint32_t {
			uint32_t buf[2] = { 0, ParamWord(node, 0x14) };
			if (Node* const target = ParamNode(node, 0xc))
				target->TriggerScript(0x51, 0x113, (const uint8_t*)buf);
			return buf[0];
		};
		auto install776F00 = [&](const uint32_t modeWord) {
			if (node)
				node->_86B4B0(0xa);
			SetParamWord(node, 0x30, modeWord);
			t->StoreMethodInformation(&Proc_7787E0, -1, &Proc_776F00, node,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		};
		// Purpose: the shared 0x4B probe block (native
		// 0x77892C): probe, on zero journal/install mode 0x13
		// then gate(2); returns true to continue at the 0x3A6
		// convergence on every non-return path.
		auto probe4BBlock = [&]() -> bool {
			uint32_t buf[2] = { 0, ParamWord(node, 0x14) };
			if (Node* const target = ParamNode(node, 0xc))
				target->TriggerScript(0x4b, 0x10d, (const uint8_t*)buf);
			if (buf[0] != 0)
				return true;
			install776F00(0x13);
			return gate(2);
		};
		switch (state)
		{
		case 0:
		{
			t->AdjustStackSize(2);
			t->CurrentLocalSlot(0) = 0;
			t->CurrentLocalSlot(1) = 0;
			while (t->CurrentLocalSlot(1) <= 0xb)
			{
				if (probe4A(t->CurrentLocalSlot(1)) != 0)
				{
					t->CurrentLocalSlot(0) = 1;
					break;
				}
				++t->CurrentLocalSlot(1);
			}
			if (parent)
			{
				uint32_t one[1] = { 1 };
				parent->AddScriptProperty(0x36, one);
			}
			if (t->CurrentLocalSlot(0) == 0)
			{
				const uint32_t size51 = probe51();
				const bool sizeOk = (int32_t)size51 < (int32_t)(ParamWord(node, 0x18) << 10);
				if (sizeOk || ParamWord(node, 0x4c) != 0)
				{
					install776F00(0xf);
					if (!gate(1))
						return;
				}
				if (!probe4BBlock())
					return;
			}
			else
			{
				const uint32_t size51 = probe51();
				const bool sizeOk = (int32_t)size51 < (int32_t)(ParamWord(node, 0x18) << 10);
				if (sizeOk || ParamWord(node, 0x4c) != 0)
				{
					t->CurrentLocalSlot(0) = 0;
					for (int slot = 1; slot <= 0xa; ++slot)
					{
						t->CurrentLocalSlot(1) = slot;
						if (probe4A(slot) != 0)
						{
							t->CurrentLocalSlot(0) = 1;
							break;
						}
					}
					if (t->CurrentLocalSlot(0) == 0)
					{
						install776F00(0xf);
						if (!gate(3))
							return;
					}
				}
			}
		}
		goto state4Entry;
		case 1:
			if (!gate(1))
				return;
			if (!probe4BBlock())
				return;
			goto state4Entry;
		case 2:
			if (!gate(2))
				return;
			goto state4Entry;
		case 3:
			if (!gate(3))
				return;
		state4Entry:
		{
			uint32_t buf[1] = { 0 };
			if (parent)
				parent->TriggerGlobalScript(0x3a6, buf);
		}
		case 4:
			if (!gate(4))
				return;
			if (parent)
				parent->TriggerGlobalScript(0x3a7, nullptr);
		case 5:
			if (!gate(5))
				return;
		{
			uint32_t poll10 = 0;
			PollEntityProp(parent, 0x10, poll10);
			if (parent)
				parent->_86B4B0(0x10);
			if (ListCountWord(poll10, 216) == 0)
			{
				if (node)
					node->TriggerGlobalScript(0x3ae, nullptr);
				if (!gate(6))
					return;
			}
			Poll2JournalAssign(parent, 0, 0);
			if (parent)
				parent->TriggerGlobalScript(0x3a8, nullptr);
		}
		goto case7Entry;
		case 6:
			if (!gate(6))
				return;
			Poll2JournalAssign(parent, 0, 0);
			if (parent)
				parent->TriggerGlobalScript(0x3a8, nullptr);
		case7Entry:
		case 7:
			if (!gate(7))
				return;
			t->SetCurrentStackState(8);
			t->SetSleepTime(-1.0f, false);
			return;
		case 8:
		case 9:
			if (!gate(9))
				return;
			t->SetCurrentStackState(8);
			t->SetSleepTime(-1.0f, false);
			return;
		default:
			popTail();
			return;
		}
	}

	// Native 0x77B770 (thread handler for method 0x39F,
	// AddLocal x1 tINTEGER), jump table @0x77BAA4 states 0..15
	// -> 77B795, 77B7B5, 77B7F6, 77B8A0, 77B8E1 x2, 77B90F x2,
	// 77B966 x2, 77B9A5, 77B9E1, 77BA56 x2, 77BA77 x2. Purpose:
	// boot/fade machine: state 0 AdjustStackSize(1), send -21
	// to the Cache254 node; gate(1) scene
	// TriggerScript(0x46,0x4B,{1}); gate(2) Cache314
	// IsDisabled test -- not disabled: frame-wait park
	// (state 8); disabled: property 0x28=1.0f on it, send -4
	// {node,0.3f} to Cache254 params+0x60, gate(3) sleep 0.3s
	// realtime (state 4); states 4/5 gate(5) frame-wait
	// (state 6); states 6/7 gate(7) frame-wait (state 8);
	// states 8/9 gate(9) send -14 to Cache254 params+0x3C;
	// gate(10) TriggerGlobalScript(0x3A2,{1}) on the parent;
	// gate(11) pushes Proc_77B350 (state 14) when
	// params+0x60==2 else Proc_7787E0 (state 12); states 12/13
	// gate(13) and 14/15 gate(15) pop (StackSize-1) on every
	// non-1 result. Pop tail decrements once.
	static void Proc_77B770(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PC] thread 0x77b770\n");
		Node* const node = t->CurrentCallStackNode();
		Node* const parent = node ? node->m_Parent : nullptr;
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
		auto frameWait = [&](const int nextState) {
			t->SetCurrentStackState(nextState);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		switch (state)
		{
		case 0:
			t->AdjustStackSize(1);
			SendScript(ParamNode(CacheScriptNode, 0x254), -21, nullptr);
		case 1:
			if (!gate(1))
				return;
		{
			Entity* const scene = node ? node->GetScene() : nullptr;
			uint32_t buf[1] = { 1 };
			if (scene)
				((Node*)scene)->TriggerScript(0x46, 0x4b, (const uint8_t*)buf);
		}
		case 2:
			if (!gate(2))
				return;
		{
			Node* const node314 = ParamNode(CacheScriptNode, 0x314);
			bool disabled = false;
			if (node314)
				node314->IsDisabled(&disabled);
			if (!disabled)
			{
				frameWait(8);
				return;
			}
			const float one = 1.0f;
			if (node314)
				node314->CallPropertySetter(0x28, &one);
			const float fade = 0.3f;
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x314), 0 };
			buf[1] = *reinterpret_cast<const uint32_t*>(&fade);
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60), -4, buf);
		}
		case 3:
			if (!gate(3))
				return;
			t->SetCurrentStackState(4);
			t->SetSleepTime(0.3f, true);
			return;
		case 4:
		case 5:
			if (!gate(5))
				return;
			frameWait(6);
			return;
		case 6:
		case 7:
			if (!gate(7))
				return;
			frameWait(8);
			return;
		case 8:
		case 9:
			if (!gate(9))
				return;
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -14, nullptr);
		case 10:
			if (!gate(10))
				return;
		{
			uint32_t buf[1] = { 1 };
			if (parent)
				parent->TriggerGlobalScript(0x3a2, buf);
		}
		case 11:
			if (!gate(11))
				return;
			if (ParamWord(node, 0x60) == 2)
			{
				t->SetCurrentStackState(14);
				t->PushToCallStack(&Proc_77B350, 0, node, (void*)GlobalScriptsArray[371]);
			}
			else
			{
				t->SetCurrentStackState(12);
				t->PushToCallStack(&Proc_7787E0, 0, node, (void*)GlobalScriptsArray[371]);
			}
			return;
		case 12:
		case 13:
		{
			if (!t->HasSavedCallStack())
			{
				popTail();
				return;
			}
			const int result = t->PopFromStackAndSetCurrent(13);
			if (result == 1)
				return;
			popTail();
			return;
		}
		case 14:
		case 15:
		{
			if (!t->HasSavedCallStack())
			{
				popTail();
				return;
			}
			const int result = t->PopFromStackAndSetCurrent(15);
			if (result == 1)
				return;
			popTail();
			return;
		}
		default:
			popTail();
			return;
		}
	}
	// Native 0x77AAB0 (local-only proc, AddLocal tTRUTH +
	// tINTEGER), jump table @0x77AFC0 states 0..11 -> 77AADB,
	// 77ABE0, 77AC4D, 77ACBF, 77AD55, 77AE48 x2, 77AEA5,
	// 77AEE7 x2, 77AF4B, 77AF8E. Purpose: slot scan machine
	// twin of Proc_7787E0 (probe4A slots 0..11, then 0x4B/0x51
	// probes with mode stamps 0x24/0x25 installing
	// Proc_776F00), converging on the parent prop-0xB tail:
	// element 0 gets SetTextSlotIndex(0x144), is enabled
	// (@62E110 under Common), property 0x28=1.0f and
	// SetPos({87,180,0,0}), then frame-wait park (state 5).
	// States 5/6 gate(6) TriggerScript(3,3,{0xB,params+0x0C,
	// params+0x14,"Game Settings"}) on the Cache params+0x398
	// node; gate(7) sleeps 3.0s (state 8); states 8/9 gate(9)
	// disable the parent prop-0xB element 0 (@62E140 under
	// Common), gate(10) journals 0xA, stamps params+0x30=0x26
	// and installs Proc_776F00; state 11 gate(11) pops
	// (StackSize-2). Pop tail subtracts 2 stack slots.
	static void Proc_77AAB0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PC] thread 0x77aab0\n");
		Node* const node = t->CurrentCallStackNode();
		Node* const parent = node ? node->m_Parent : nullptr;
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
		auto probe4A = [&](const int slot) -> uint32_t {
			uint32_t buf[3] = { 0, ParamWord(node, 0x14), (uint32_t)slot };
			if (Node* const target = ParamNode(node, 0xc))
				target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
			return buf[0];
		};
		auto probe4B = [&]() -> uint32_t {
			uint32_t buf[2] = { 0, ParamWord(node, 0x14) };
			if (Node* const target = ParamNode(node, 0xc))
				target->TriggerScript(0x4b, 0x10d, (const uint8_t*)buf);
			return buf[0];
		};
		auto probe51 = [&]() -> uint32_t {
			uint32_t buf[2] = { 0, ParamWord(node, 0x14) };
			if (Node* const target = ParamNode(node, 0xc))
				target->TriggerScript(0x51, 0x113, (const uint8_t*)buf);
			return buf[0];
		};
		auto install776F00 = [&](const uint32_t modeWord) {
			if (node)
				node->_86B4B0(0xa);
			SetParamWord(node, 0x30, modeWord);
			t->StoreMethodInformation(&Proc_77AAB0, -1, &Proc_776F00, node,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		};
		// Purpose: the shared second 0x4B probe block (native
		// 0x77AC02): probe, on zero journal/install mode 0x25
		// then gate(2); returns false only when the thread must
		// return from the proc (gate pop/return paths).
		auto blockA2 = [&]() -> bool {
			if (probe4B() != 0)
				return true;
			install776F00(0x25);
			return gate(2);
		};
		// Purpose: the shared 0x51 block (native 0x77AC6F):
		// probe, when size/flag passes journal/install mode
		// 0x24 then gate(3); returns false only on proc return.
		auto blockC = [&]() -> bool {
			const uint32_t size51 = probe51();
			const bool sizeOk = (int32_t)size51 < 0x10000;
			if (sizeOk || ParamWord(node, 0x4c) != 0)
			{
				install776F00(0x24);
				return gate(3);
			}
			return true;
		};
		// Purpose: poll parent prop 0xB, journal 0xB on the
		// parent, return element 0 of the polled list.
		auto pollElem0 = [&]() -> Node* {
			uint32_t poll = 0;
			PollEntityProp(parent, 0xb, poll);
			if (parent)
				parent->_86B4B0(0xb);
			return ListElem0(poll);
		};
		// Purpose: the parent prop-0xB head block (native
		// 0x77ACE1): slot-stamp element 0 with 0x144, re-poll
		// and enable element 0 under Common.
		auto blockDHead = [&]() {
			SetTextSlot(pollElem0(), 0x144);
			Node* const elem = pollElem0();
			int slot = (int)(uintptr_t)elem;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		};
		// Purpose: the parent prop-0xB tail (native 0x77AD77):
		// property 0x28=1.0f on element 0, re-poll element 0 and
		// SetPos({87,180,0,0}) on it, then frame-wait (state 5).
		auto blockDTail = [&]() {
			Node* const elem1 = pollElem0();
			const float one = 1.0f;
			if (elem1)
				elem1->CallPropertySetter(0x28, &one);
			Node* const elem2 = pollElem0();
			if (elem2)
				elem2->SetPos(Vector4f(87.0f, 180.0f, 0.0f, 0.0f));
			t->SetCurrentStackState(5);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		switch (state)
		{
		case 0:
		{
			t->AdjustStackSize(2);
			t->CurrentLocalSlot(0) = 0;
			t->CurrentLocalSlot(1) = 0;
			while (t->CurrentLocalSlot(1) <= 0xb)
			{
				if (probe4A(t->CurrentLocalSlot(1)) != 0)
				{
					t->CurrentLocalSlot(0) = 1;
					break;
				}
				++t->CurrentLocalSlot(1);
			}
			if (t->CurrentLocalSlot(0) == 0)
			{
				if (probe4B() == 0)
				{
					const uint32_t size51 = probe51();
					const bool sizeOk = (int32_t)size51 < 0x10000;
					if (sizeOk || ParamWord(node, 0x4c) != 0)
					{
						install776F00(0x24);
						if (!gate(1))
							return;
						if (!blockA2())
							return;
					}
					else if (!blockA2())
					{
						return;
					}
				}
			}
			if (!blockC())
				return;
			blockDHead();
		}
		goto state4Entry;
		case 1:
			if (!gate(1))
				return;
			if (!blockA2())
				return;
			if (!blockC())
				return;
			blockDHead();
			goto state4Entry;
		case 2:
			if (!gate(2))
				return;
			if (!blockC())
				return;
			blockDHead();
			goto state4Entry;
		case 3:
			if (!gate(3))
				return;
			blockDHead();
			goto state4Entry;
		case 4:
		state4Entry:
			if (!gate(4))
				return;
			blockDTail();
			return;
		case 5:
		case 6:
			if (!gate(6))
				return;
		{
			uint32_t buf[5] = { 0xb, ParamWord(node, 0xc), ParamWord(node, 0x14), 0,
			                    (uint32_t)(uintptr_t)"Game Settings" };
			if (Node* const cache398 = ParamNode(CacheScriptNode, 0x398))
				cache398->TriggerScript(3, 3, (const uint8_t*)buf);
		}
		case 7:
			if (!gate(7))
				return;
			t->SetCurrentStackState(8);
			t->SetSleepTime(3.0f, false);
			return;
		case 8:
		case 9:
			if (!gate(9))
				return;
		{
			Node* const elem = pollElem0();
			int slot = (int)(uintptr_t)elem;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
		}
		case 10:
			if (!gate(10))
				return;
			install776F00(0x26);
		case 11:
		{
			if (!t->HasSavedCallStack())
			{
				popTail();
				return;
			}
			const int result = t->PopFromStackAndSetCurrent(11);
			if (result == 1)
				return;
			popTail();
			return;
		}
		default:
			popTail();
			return;
		}
	}

	// Native 0x7765C0-family slot machine 0x77B350 (thread
	// handler installed by State_77B630/Proc_77B770,
	// AddLocal x1 null), jump table @0x77B4C4 states 0..3 ->
	// 77B375, 77B3F9, 77B467, 77B499. Purpose: state 0 probes
	// slot 0 with TriggerScript(0x4A,0x10C,{out,params+0x14,0})
	// on the params+0x0C node; on zero it probes
	// TriggerScript(0x51,0x113) and, when the size still
	// passes (size < params+0x18<<10 or params+0x4C set),
	// journals 0xA, stamps params+0x30=0x1B and installs
	// Proc_776F00, then gate(1). Shared tail: probe
	// TriggerScript(0x4B,0x10D); on zero journal 0xA,
	// params+0x30=0x13, install Proc_776F00, gate(2); then
	// install Proc_779D40 (a2=-1) and gate(3) pop tail.
	static void Proc_77B350(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PC] thread 0x77b350\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popTail = [&]() { t->PopFromCallstack(); };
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
		auto install776F00 = [&](const uint32_t modeWord) {
			if (node)
				node->_86B4B0(0xa);
			SetParamWord(node, 0x30, modeWord);
			t->StoreMethodInformation(&Proc_77B350, -1, &Proc_776F00, node,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		};
		// Purpose: the shared 0x4B tail (native 0x77B41B):
		// probe, on zero journal/install mode 0x13 then
		// gate(2); returns false only on proc return.
		auto blockB = [&]() -> bool {
			uint32_t buf[2] = { 0, ParamWord(node, 0x14) };
			if (Node* const target = ParamNode(node, 0xc))
				target->TriggerScript(0x4b, 0x10d, (const uint8_t*)buf);
			if (buf[0] != 0)
				return true;
			install776F00(0x13);
			return gate(2);
		};
		switch (state)
		{
		case 0:
		{
			uint32_t buf[3] = { 0, ParamWord(node, 0x14), 0 };
			if (Node* const target = ParamNode(node, 0xc))
				target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
			if (buf[0] == 0)
			{
				uint32_t buf51[2] = { 0, ParamWord(node, 0x14) };
				if (Node* const target = ParamNode(node, 0xc))
					target->TriggerScript(0x51, 0x113, (const uint8_t*)buf51);
				const bool sizeOk = (int32_t)buf51[0] < (int32_t)(ParamWord(node, 0x18) << 10);
				if (sizeOk || ParamWord(node, 0x4c) != 0)
				{
					install776F00(0x1b);
					if (!gate(1))
						return;
				}
			}
		}
		case 1:
			if (state != 0)
			{
				if (!gate(1))
					return;
			}
			if (!blockB())
				return;
			goto state3Entry;
		case 2:
			if (!gate(2))
				return;
		state3Entry:
			t->StoreMethodInformation(&Proc_77B350, -1, &Proc_779D40, node,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		case 3:
		{
			if (!t->HasSavedCallStack())
			{
				popTail();
				return;
			}
			const int result = t->PopFromStackAndSetCurrent(3);
			if (result == 1)
				return;
			popTail();
			return;
		}
		default:
			popTail();
			return;
		}
	}

	// Native 0x7774F0 (script-local helper (thread, &rootWord),
	// recursive). Purpose: broadcast
	// TriggerGlobalScript(0x1D6, nullptr) to the first child of
	// the *rootWord node and, recursively, to every following
	// sibling subtree (bailing on a gained saved callstack,
	// CurrentScriptNode restored to the entry node before each
	// recursion). Native walk: child = [root+0x44]
	// (m_FirstChild), next = [child+0x34] (m_NextSibling).
	static void Helper_7774F0(ScriptThread* t, int* rootSlot)
	{
		Node* const saved = ScriptThread::CurrentScriptNode;
		Node* const root = rootSlot ? (Node*)(uintptr_t)(uint32_t)*rootSlot : nullptr;
		if (!root)
			return;
		for (Node* child = root ? root->m_FirstChild : nullptr; child; child = child->m_NextSibling)
		{
			child->TriggerGlobalScript(0x1d6, nullptr);
			if (t && t->HasSavedCallStack())
				return;
			ScriptThread::CurrentScriptNode = saved;
			int slot = (int)(uintptr_t)child;
			Helper_7774F0(t, &slot);
			if (t && t->HasSavedCallStack())
				return;
		}
	}

	// Native 0x777550 (script-local helper (thread, 0), called
	// from State_777600). Purpose: MemoryCards discovery for
	// the PC save screen: find "MemoryCards" under the Cache
	// params+0x38C node into params+0x0C (journal 1); when
	// found, MemoryCards::SetSaveFileSize(params+0x1C)
	// (@0x9262C0); find "MemorySummaryNode" in the node's
	// scene (GetScene + FindNode_Impl) into params+0x48
	// (journal 0x10); when the thread has no saved callstack,
	// journal 3 and set params+0x14=8.
	static void Helper_777550(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		int fa[2] = { 0, (int)(uintptr_t)"MemoryCards" };
		if (Node* const base = ParamNode(CacheScriptNode, 0x38c))
			base->FindNode_Impl(fa);
		if (node)
			node->_86B4B0(1);
		SetParamWord(node, 0xc, (uint32_t)fa[0]);
		if (t && t->HasSavedCallStack())
			return;
		if (fa[0] != 0)
		{
			Node* const memCards = (Node*)(uintptr_t)fa[0];
			if (IsRegisteredNode(memCards))
				((master_control_save_ctrl_PC*)(void*)memCards)->SetSaveFileSize_Impl(ParamWord(node, 0x1c));
		}
		Entity* const scene = node ? node->GetScene() : nullptr;
		int fa2[2] = { 0, (int)(uintptr_t)"MemorySummaryNode" };
		if (scene)
			((Node*)scene)->FindNode_Impl(fa2);
		if (node)
			node->_86B4B0(0x10);
		SetParamWord(node, 0x48, (uint32_t)fa2[0]);
		if (t && t->HasSavedCallStack())
			return;
		if (node)
			node->_86B4B0(3);
		SetParamWord(node, 0x14, 8);
	}

	// Native 0x779050 (script-local helper (thread, &out),
	// called from Proc_779D40). Purpose: map a save-slot kind
	// to its text-slot index in *out: kind source is
	// params+0x60 of the current node -- 0: Cache254
	// params+0xB4 word; 2: poll prop 0xB on the mission-data
	// element (Cache254 params+0x5C index into the Cache
	// params+0x25C node's params+0x1C Global[290] list,
	// element+0x10 node; journal 4 on that node first);
	// other: 0x12F. Mapping: 0->0x12F, 1->0x130, 2->0x131,
	// 3->0x132, 4->0x133, 5->0x134, 6->0x135, 7/0xC->0x136,
	// 8->0x137, 9->0x138, 0xA/0x13->0x139, 0xB->0x13A,
	// 0xD->0x13B, 0xE->0x13C, 0xF->0x13D, 0x10/0x11->0x13E,
	// 0x12->0x13F, 0x14->0x140, anything else 0.
	static void Helper_779050(ScriptThread*, int* out)
	{
		if (!out)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t mode = ParamWord(node, 0x60);
		uint32_t kind = 0;
		bool haveKind = true;
		if (mode == 0)
		{
			kind = ParamWord(ParamNode(CacheScriptNode, 0x254), 0xb4);
		}
		else if (mode == 2)
		{
			Node* const node25c = ParamNode(CacheScriptNode, 0x25c);
			if (node25c)
				node25c->_86B4B0(4);
			const uint32_t listWord = ParamWord(node25c, 0x1c);
			DataType* const listType = (DataType*)GlobalScriptsArray[290];
			const int scale = listType ? *(const int*)((const char*)listType + 0x24) : 0;
			const int index = (int)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x5c) * scale;
			Node* elemNode = nullptr;
			if (listWord && scale != 0)
			{
				const uint32_t* const wordPtr = (const uint32_t*)(uintptr_t)listWord;
				const uint32_t* const blockPtr = wordPtr ? (const uint32_t*)(uintptr_t)wordPtr[1] : nullptr;
				const uint32_t* const arrayPtr = blockPtr ? (const uint32_t*)(uintptr_t)blockPtr[1] : nullptr;
				if (arrayPtr)
				{
					const uint32_t elemWord = *reinterpret_cast<const uint32_t*>((const char*)arrayPtr + index);
					elemNode = (Node*)(uintptr_t)(elemWord ? *reinterpret_cast<const uint32_t*>((const char*)(uintptr_t)elemWord + 0x10) : 0);
				}
			}
			if (elemNode && IsRegisteredNode(elemNode))
				PollEntityProp(elemNode, 0xb, kind);
			else
				haveKind = false;
		}
		else
		{
			*out = 0x12f;
			return;
		}
		if (!haveKind)
		{
			*out = 0x12f;
			return;
		}
		switch (kind)
		{
		case 0: *out = 0x12f; break;
		case 1: *out = 0x130; break;
		case 2: *out = 0x131; break;
		case 3: *out = 0x132; break;
		case 4: *out = 0x133; break;
		case 5: *out = 0x134; break;
		case 6: *out = 0x135; break;
		case 7: *out = 0x136; break;
		case 8: *out = 0x137; break;
		case 9: *out = 0x138; break;
		case 0xa: *out = 0x139; break;
		case 0x13: *out = 0x139; break;
		case 0xb: *out = 0x13a; break;
		case 0xc: *out = 0x136; break;
		case 0xd: *out = 0x13b; break;
		case 0xe: *out = 0x13c; break;
		case 0xf: *out = 0x13d; break;
		case 0x10: *out = 0x13e; break;
		case 0x11: *out = 0x13e; break;
		case 0x12: *out = 0x13f; break;
		case 0x14: *out = 0x140; break;
		default: *out = 0; break;
		}
	}
	// Native 0x7779A0 (script-local helper (thread, 0), called
	// from State_778280, State_778670, State_77B220 and
	// State_77BAF0), 0x7779A0-0x778276 ret. Purpose: wake the
	// Cache264 node's script threads around the save-enter
	// triggers: enable the parent prop-0xB36 poll target
	// (@62E110 under Common); when the Cache264 params+0x0C
	// node's prop-1 poll target IsSuspended, clear its thread
	// suspend flags ([thr+0x34] &= 0xF3FFFFFF) and remember to
	// wake it (@501050) after TriggerGlobalScript(0x347) and
	// (0x344) on prop-1 poll targets; repeat the suspend-clear
	// for the params+0x0C node itself and for its prop-0xB3D
	// poll target (flagged in ebx); TriggerGlobalScript(0x348,
	// {(int)Cache268 params+0x34 float, Cache268 params+0x3C})
	// on the params+0x0C node, (0x343, {Cache268 params+0x2C
	// float}) on the prop-0xB3D poll target and (0x344) on it
	// again, waking flagged threads (@501050 on the
	// params+0x0C node / prop-0xB3D target); same suspend-clear
	// + TriggerGlobalScript(0x344) + wake for the params+0x10
	// node's prop-0 poll target. Tail: sprite resize -- when
	// Cache254 params+0x28 node's params+0x28 node exists,
	// SetSpriteSize({prop-0xE poll float, spriteY, spriteZ,0})
	// on the prop-1->prop-8 poll sprite; else when Common
	// params+0x84->0x88 node's params+0x10 float is positive,
	// x = that / params+0x0C float * prop-0xE poll, else x=0,
	// same resize. Every step bails when the thread gains a
	// saved callstack (native jne to the epilogue at 0x77826F).
	static void Helper_7779A0(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		auto saved = [&]() -> bool { return t && t->HasSavedCallStack(); };
		auto pollNode869 = [&](Node* base, const uint32_t prop) -> Node* {
			uint32_t word = 0;
			PollEntityProp(base, prop, word);
			return (Node*)(uintptr_t)word;
		};
		auto pollNode86A6 = [&](Node* base, const uint32_t prop) -> Node* {
			uint32_t word = 0;
			PollScriptProp(base, prop, word);
			return (Node*)(uintptr_t)word;
		};
		auto floatWord = [&](Node* base, const int off) -> float {
			const uint32_t bits = ParamWord(base, off);
			float value;
			std::memcpy(&value, &bits, sizeof(value));
			return value;
		};
		Node* const parent = node->m_Parent;
		{
			uint32_t poll = 0;
			PollScriptProp(parent, 0xb36, poll);
			int slot = (int)poll;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
		if (saved())
			return;
		Node* const cache264 = ParamNode(CacheScriptNode, 0x264);
		Node* const subC = ParamNode(cache264, 0xc);
		bool flag1 = false;
		{
			Node* const pollTarget = pollNode869(subC, 1);
			bool suspended = false;
			if (pollTarget && IsRegisteredNode(pollTarget))
				pollTarget->IsSuspended(&suspended);
			if (suspended)
			{
				ClearNodeThreadSuspendFlags(pollNode869(subC, 1));
				flag1 = true;
			}
		}
		if (Node* const tp = pollNode869(subC, 1))
			tp->TriggerGlobalScript(0x347, nullptr);
		if (saved())
			return;
		if (Node* const tp = pollNode869(subC, 1))
			tp->TriggerGlobalScript(0x344, nullptr);
		if (saved())
			return;
		if (flag1)
		{
			WakeNodeThread501050(pollNode869(subC, 1));
			flag1 = false;
		}
		{
			bool suspended = false;
			if (subC && IsRegisteredNode(subC))
				subC->IsSuspended(&suspended);
			if (suspended)
			{
				ClearNodeThreadSuspendFlags(pollNode869(subC, 1));
				flag1 = true;
			}
		}
		bool flagB = false;
		{
			bool suspended = false;
			if (subC && IsRegisteredNode(subC))
				subC->IsSuspended(&suspended);
			if (suspended)
			{
				ClearNodeThreadSuspendFlags(pollNode86A6(subC, 0xb3d));
				flagB = true;
			}
		}
		Node* const cache268 = ParamNode(CacheScriptNode, 0x268);
		{
			float f34 = floatWord(cache268, 0x34);
			uint32_t buf[2] = { (uint32_t)(int)f34, ParamWord(cache268, 0x3c) };
			if (subC)
				subC->TriggerGlobalScript(0x348, buf);
		}
		if (saved())
			return;
		{
			Node* const tp = pollNode86A6(subC, 0xb3d);
			uint32_t buf[1] = { 0 };
			const float f2c = floatWord(cache268, 0x2c);
			std::memcpy(buf, &f2c, sizeof(buf));
			if (tp)
				tp->TriggerGlobalScript(0x343, buf);
		}
		if (saved())
			return;
		if (Node* const tp = pollNode86A6(subC, 0xb3d))
			tp->TriggerGlobalScript(0x344, nullptr);
		if (saved())
			return;
		if (flag1)
		{
			WakeNodeThread501050(subC);
			flag1 = false;
		}
		if (flagB)
		{
			WakeNodeThread501050(pollNode86A6(subC, 0xb3d));
			flag1 = false;
		}
		Node* const sub10 = ParamNode(cache264, 0x10);
		{
			Node* const pollTarget = pollNode869(sub10, 0);
			bool suspended = false;
			if (pollTarget && IsRegisteredNode(pollTarget))
				pollTarget->IsSuspended(&suspended);
			if (suspended)
			{
				flag1 = true;
				ClearNodeThreadSuspendFlags(pollNode869(sub10, 0));
			}
		}
		if (Node* const tp = pollNode869(sub10, 0))
			tp->TriggerGlobalScript(0x344, nullptr);
		if (saved())
			return;
		if (flag1)
			WakeNodeThread501050(pollNode869(sub10, 0));
		// Sprite-resize tail (native 0x777F17-0x77826A).
		Node* const nodeA = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x28);
		Node* const nodeB = ParamNode(nodeA, 0x28);
		if (nodeB)
		{
			Node* const sprite = pollNode869(pollNode869(sub10, 1), 8);
			Vector4f vec;
			GetSpriteSizeGuarded(sprite, vec);
			uint32_t poll14bits = 0;
			PollEntityProp(pollNode869(sub10, 1), 0xe, poll14bits);
			float poll14;
			std::memcpy(&poll14, &poll14bits, sizeof(poll14));
			SetSpriteSizeGuarded(sprite, Vector4f(poll14, vec.y, vec.z, 0.0f));
		}
		else
		{
			Node* const common88 = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x88);
			const float e10 = floatWord(common88, 0x10);
			Node* const sprite = pollNode869(pollNode869(sub10, 1), 8);
			Vector4f vec;
			GetSpriteSizeGuarded(sprite, vec);
			float xval = 0.0f;
			if (e10 > 0.0f)
			{
				const float e0c = floatWord(common88, 0xc);
				uint32_t poll14bits = 0;
				PollEntityProp(pollNode869(sub10, 1), 0xe, poll14bits);
				float poll14;
				std::memcpy(&poll14, &poll14bits, sizeof(poll14));
				xval = e10 / e0c * poll14;
			}
			SetSpriteSizeGuarded(sprite, Vector4f(xval, vec.y, vec.z, 0.0f));
		}
	}

	// Native 0x779370 (local-only proc, AddLocal x1 tINTEGER),
	// 0x779370-0x779C28 ret, jump table @0x779C60 states 0..35
	// -> 7793A3, 7793CA, 77941D, 77945F x2, 779541, 7795DD,
	// 779637, 77968E, 779726, 779757 x2, 779785 x2, 7797B3 x2,
	// 77980B x2, 779856, 7798C0, 7798F1 x2, 77991F x2, 77994D x2,
	// 7799A6 x2, 7799F0, 779A4A, 779AA4, 779AFB, 779B52, 779C51,
	// 779BB1, 779BFC. Purpose: 36-state slot/error machine:
	// state 0 AdjustStackSize(1) + TriggerGlobalScript(0x3A6,
	// {0}) on the parent; gate(1) send -47 {0} to the Cache254
	// params+0x3C node; gate(2) sleep 0.31s (state 3); states
	// 3/4 gate(4) stamp parent prop-0xB element 0 with
	// SetTextSlotIndex(0x146), property 0x28=1.0f and enable
	// it (@62E110 under Common, journal 0xB on the parent per
	// poll); gate(5) prop-0xC08/0xC09 poll targets get
	// SetTextSlotIndex(0x50) and the 0xC08 target is enabled;
	// gate(6) prop-0xC09 target enabled; gate(7) prop-0x32
	// target enabled; gate(8) Cache254 params+0x4C prop-0xA
	// poll (journal 0xA on that node) + prop-0x1B poll, then
	// TriggerScript(0x47,0x121,{prop-0x1B list}) on element 0
	// of the prop-0xA list; gates 9/11/13/15 frame-wait park
	// stepping state 10->12->14->16; states 16/17 gate(17)
	// TriggerScript(0x46,0x108,{params+0x14,params+0x10,
	// params+0x48}) on the params+0x0C node; gate(18)
	// disables the parent prop-0xB element 0 (@62E140 under
	// Common); gates 19/21/23/25 frame-wait park stepping
	// state 20->22->24->26; states 26/27 gate(27)
	// TriggerScript(0x49,0x10B,{out}) on the params+0x0C node
	// into local0; gates 28/29/30 disable the parent
	// prop-0xC08/0xC09/0x32 poll targets (@62E140); gate(31)
	// send -48 (nullptr) to the Cache254 params+0x3C node;
	// gate(32) installs Proc_776F00 (a2=-1) with
	// params+0x30 = 1/6/2 by local0 (0 / 1|2 / other) after
	// journal 0xA on the node, then gates 33/34/35 exit
	// pop-on-continue (StackSize-1 pop tail).
	static void Proc_779370(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PC] thread 0x779370\n");
		Node* const node = t->CurrentCallStackNode();
		Node* const parent = node ? node->m_Parent : nullptr;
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
		auto frameWait = [&]() {
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		// Purpose: poll parent prop 0xB, journal 0xB on the
		// parent, return element 0 of the polled list.
		auto pollElem0B = [&]() -> Node* {
			uint32_t poll = 0;
			PollEntityProp(parent, 0xb, poll);
			if (parent)
				parent->_86B4B0(0xb);
			return ListElem0(poll);
		};
		// Purpose: exit gate for states 33/34/35 (native shared
		// blocks at 0x779BBA/0x779BB1/0x779BFC): pops on every
		// non-1 result (and with no saved callstack), returns
		// only on result 1. Always ends the proc.
		auto customPopGate = [&](const int gateIndex) {
			if (!t->HasSavedCallStack())
			{
				popTail();
				return;
			}
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == 1)
				return;
			popTail();
		};
		switch (state)
		{
		case 0:
			t->AdjustStackSize(1);
		{
			uint32_t buf[1] = { 0 };
			if (parent)
				parent->TriggerGlobalScript(0x3a6, buf);
		}
		case 1:
			if (!gate(1))
				return;
		{
			uint32_t buf[1] = { 0 };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -47, buf);
		}
		case 2:
			if (!gate(2))
				return;
			t->SetCurrentStackState(3);
			t->SetSleepTime(0.31f, false);
			return;
		case 3:
		case 4:
			if (!gate(4))
				return;
			SetTextSlot(pollElem0B(), 0x146);
		{
			Node* const elem = pollElem0B();
			const float one = 1.0f;
			if (elem)
				elem->CallPropertySetter(0x28, &one);
		}
		{
			Node* const elem = pollElem0B();
			int slot = (int)(uintptr_t)elem;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
		case 5:
			if (!gate(5))
				return;
		{
			uint32_t word = 0;
			PollScriptProp(parent, 0xc08, word);
			SetTextSlot((Node*)(uintptr_t)word, 0x50);
			PollScriptProp(parent, 0xc09, word);
			SetTextSlot((Node*)(uintptr_t)word, 0x50);
			EnablePolled(t, parent, 0xc08, true);
		}
		case 6:
			if (!gate(6))
				return;
			EnablePolled(t, parent, 0xc09, true);
		case 7:
			if (!gate(7))
				return;
			EnablePolled(t, parent, 0x32, false);
		case 8:
			if (!gate(8))
				return;
		{
			Node* const cache254_4c = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4c);
			uint32_t pollA = 0;
			PollEntityProp(cache254_4c, 0xa, pollA);
			if (cache254_4c)
				cache254_4c->_86B4B0(0xa);
			uint32_t poll1B = 0;
			PollEntityProp(cache254_4c, 0x1b, poll1B);
			uint32_t buf[1] = { poll1B };
			if (Node* const elem = ListElem0(pollA))
				elem->TriggerScript(0x47, 0x121, (const uint8_t*)buf);
		}
		case 9:
			if (!gate(9))
				return;
			t->SetCurrentStackState(10);
			frameWait();
			return;
		case 10:
		case 11:
			if (!gate(11))
				return;
			t->SetCurrentStackState(12);
			frameWait();
			return;
		case 12:
		case 13:
			if (!gate(13))
				return;
			t->SetCurrentStackState(14);
			frameWait();
			return;
		case 14:
		case 15:
			if (!gate(15))
				return;
			t->SetCurrentStackState(16);
			frameWait();
			return;
		case 16:
		case 17:
			if (!gate(17))
				return;
		{
			uint32_t buf[3] = { ParamWord(node, 0x14), ParamWord(node, 0x10), ParamWord(node, 0x48) };
			if (Node* const target = ParamNode(node, 0xc))
				target->TriggerScript(0x46, 0x108, (const uint8_t*)buf);
		}
		case 18:
			if (!gate(18))
				return;
		{
			Node* const elem = pollElem0B();
			int slot = (int)(uintptr_t)elem;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
		}
		case 19:
			if (!gate(19))
				return;
			t->SetCurrentStackState(20);
			frameWait();
			return;
		case 20:
		case 21:
			if (!gate(21))
				return;
			t->SetCurrentStackState(22);
			frameWait();
			return;
		case 22:
		case 23:
			if (!gate(23))
				return;
			t->SetCurrentStackState(24);
			frameWait();
			return;
		case 24:
		case 25:
			if (!gate(25))
				return;
			t->SetCurrentStackState(26);
			frameWait();
			return;
		case 26:
		case 27:
			if (!gate(27))
				return;
		{
			uint32_t buf[1] = { 0 };
			if (Node* const target = ParamNode(node, 0xc))
				target->TriggerScript(0x49, 0x10b, (const uint8_t*)buf);
			t->CurrentLocalSlot(0) = (int)buf[0];
		}
		case 28:
			if (!gate(28))
				return;
			DisablePolled(t, parent, 0xc08, true);
		case 29:
			if (!gate(29))
				return;
			DisablePolled(t, parent, 0xc09, true);
		case 30:
			if (!gate(30))
				return;
			DisablePolled(t, parent, 0x32, false);
		case 31:
			if (!gate(31))
				return;
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -48, nullptr);
		case 32:
			if (!gate(32))
				return;
		{
			const int local0 = t->CurrentLocalSlot(0);
			if (node)
				node->_86B4B0(0xa);
			if (local0 == 0)
			{
				SetParamWord(node, 0x30, 1);
				t->StoreMethodInformation(&Proc_779370, -1, &Proc_776F00, node,
				                          (Scriptbaked*)GlobalScriptsArray[371]);
				customPopGate(0x21);
				return;
			}
			if (local0 == 1 || local0 == 2)
			{
				SetParamWord(node, 0x30, 6);
				t->StoreMethodInformation(&Proc_779370, -1, &Proc_776F00, node,
				                          (Scriptbaked*)GlobalScriptsArray[371]);
				customPopGate(0x22);
				return;
			}
			SetParamWord(node, 0x30, 2);
			t->StoreMethodInformation(&Proc_779370, -1, &Proc_776F00, node,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
			customPopGate(0x23);
			return;
		}
		case 33:
			customPopGate(0x21);
			return;
		case 34:
			customPopGate(0x22);
			return;
		case 35:
			customPopGate(0x23);
			return;
		default:
			popTail();
			return;
		}
	}

	// Native 0x779D40 (local-only proc, AddLocal tINTEGER x2),
	// 0x779D40-0x77A9AD ret (pop tail 0x77A9A0), jump table
	// @0x77AA20 states 0..32 -> 779D73, 779D8F, 779DC4, 779E04,
	// 779F82, 779FDC, 77A033, 77A09D, 77A135, 77A273 x2, 77A31D x2,
	// 77A409, 77A48D, 77A529, 77A378, 77A590 x2, 77A623, 77A665 x2,
	// 77A6CF, 77A729, 77A783, 77A7DA, 77A81C x2, 77A861, 77A8B2,
	// 77AA11, 77A929, 77A986. Purpose: 33-state twin slot/error
	// machine: state 0 AdjustStackSize(2) +
	// TriggerGlobalScript(0x3A9, nullptr) on the parent;
	// gate(1) (0x3AA) and gate(2) (0x3A6, {0}) on the parent;
	// gate(3) stamp parent prop-0xB element 0 with
	// SetTextSlotIndex(0x144), property 0x28=1.0f,
	// SetPos({87,180,0,0}) (journal 0xB on the parent per
	// poll), then prop-0xC08/0xC09 poll targets get
	// SetTextSlotIndex(0x51) and the 0xC08 target is enabled
	// (@62E110 under Common); gate(4) prop-0xC09 target
	// enabled; gate(5) prop-0x32 target enabled; gate(6)
	// parent prop-0xB element 0 enabled; gate(7) Cache254
	// params+0x4C prop-0xA poll (journal 0xA on that node) +
	// prop-0x1B poll, TriggerScript(0x47,0x121,{prop-0x1B
	// list}) on element 0 of the prop-0xA list; gate(8) then
	// the first params+0x60 dispatch: mode 0 sleeps 0.2s
	// (state 9), mode 2 AddScriptProperty(1/0/2) on the
	// params+0x48 node (Cache+0x2B0 params+0x24, Cache+0x25C
	// params+0x5C, prop-0xB poll of its Global[290] element
	// after journal 4 on the Cache25C node) and pushes
	// Proc_7765C0 (state 11); other modes fall to the second
	// dispatch. States 9/10 gate(10) AddScriptProperty(1/0/2)
	// (Cache+0x2B0 params+0x24, Cache+0x25C params+0x38,
	// Cache+0x25C params+0xB4) then the second dispatch
	// (also reached from states 11/12 gate(12)): mode 2
	// TriggerGlobalScript(0x3B0, nullptr)
	// on the Cache254 params+0x4C node then gate(16)
	// frame-wait (state 17); mode 0 TriggerGlobalScript
	// (0x3AF, {Cache+0x25C params+0x38}) on the parent then
	// gate(13); other modes sleep tail (state 20, 2.5s).
	// Gate(13) polls parent prop 0x3F: 0x7B or a second poll
	// 0x91 runs Helper_779050 into local0 (gate(14) after),
	// otherwise parent prop 0x3E goes straight into local0;
	// shared tail polls prop 0x3E, clamps it into the Cache
	// params+0x2E4 TextSlot (@6F89B0 SetCurrentIndex) and
	// TriggerScript(0x45,0x107,{params+0x14,params+0x10,
	// Cache+0x2E4,local0,params+0x48}) on the params+0x0C
	// node; gate(15) exits to sleep tail / pop / return.
	// States 17/18 gate(18): local0=1, clamp 1 into the Cache
	// params+0x2D4 TextSlot and TriggerScript(0x45,0x107,
	// {params+0x14,0,Cache+0x2D4,local0,params+0x48}) on the
	// params+0x0C node; gate(19) sleep tail (state 20, 2.5s);
	// states 20/21 gate(21) disable parent prop-0xB element 0
	// (@62E140 under Common); gate(22) prop-0xC08 target
	// disabled; gate(23) prop-0xC09 target disabled; gate(24)
	// prop-0x32 target disabled; gate(25) sleep 0.31s (state
	// 26); states 26/27 gate(27) scene
	// TriggerScript(0x45,0x4A,{0}); gate(28)
	// TriggerScript(0x49,0x10B,{out}) on the params+0x0C node
	// into local1; gate(29) installs Proc_776F00 (a2=-1) by
	// local1/params+0x60 (journal 0xA node, params+0x30
	// 0x1A/0x12; local1==0 also stamps params+0x50 and
	// params+0x30 0x18/0x11 with journal 0x12) then gates
	// 30/31/32 exit pop-on-continue (StackSize-2 pop tail).
	static void Proc_779D40(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl_PC] thread 0x779d40\n");
		Node* const node = t->CurrentCallStackNode();
		Node* const parent = node ? node->m_Parent : nullptr;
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
		// Purpose: exit gate for states 30/31/32 (native shared
		// blocks at 0x77A932/0x77A929/0x77A986): pops on every
		// non-1 result (and with no saved callstack), returns
		// only on result 1. Always ends the proc.
		auto customPopGate = [&](const int gateIndex) {
			if (!t->HasSavedCallStack())
			{
				popTail();
				return;
			}
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == 1)
				return;
			popTail();
		};
		auto sleepTail20 = [&]() {
			t->SetCurrentStackState(20);
			t->SetSleepTime(2.5f, false);
		};
		// Purpose: poll parent prop 0xB, journal 0xB on the
		// parent, return element 0 of the polled list.
		auto pollElem0B = [&]() -> Node* {
			uint32_t poll = 0;
			PollEntityProp(parent, 0xb, poll);
			if (parent)
				parent->_86B4B0(0xb);
			return ListElem0(poll);
		};
		// Purpose: shared 0x774AF tail (native 0x77A4AF):
		// poll parent prop 0x3E, clamp it into the Cache
		// params+0x2E4 TextSlot (@0x6F89B0) and
		// TriggerScript(0x45,0x107,...) on the params+0x0C node.
		auto block14 = [&]() {
			uint32_t poll3e = 0;
			PollEntityProp(parent, 0x3e, poll3e);
			Node* const cache2e4 = ParamNode(CacheScriptNode, 0x2e4);
			SetCurrentIndexGuarded(cache2e4, poll3e);
			uint32_t buf[5] = { ParamWord(node, 0x14), ParamWord(node, 0x10),
			                    ParamWord(CacheScriptNode, 0x2e4),
			                    (uint32_t)t->CurrentLocalSlot(0), ParamWord(node, 0x48) };
			if (Node* const target = ParamNode(node, 0xc))
				target->TriggerScript(0x45, 0x107, (const uint8_t*)buf);
		};
		// Purpose: gate(15) exit (native 0x77A529): no saved
		// callstack sleeps, -1 pops, 1 returns, else sleeps.
		// Always ends the proc.
		auto gate15Tail = [&]() {
			if (!t->HasSavedCallStack())
			{
				sleepTail20();
				return;
			}
			const int result = t->PopFromStackAndSetCurrent(15);
			if (result == -1)
			{
				popTail();
				return;
			}
			if (result == 1)
				return;
			sleepTail20();
		};
		switch (state)
		{
		case 0:
			t->AdjustStackSize(2);
			if (parent)
				parent->TriggerGlobalScript(0x3a9, nullptr);
		case 1:
			if (!gate(1))
				return;
			if (parent)
				parent->TriggerGlobalScript(0x3aa, nullptr);
		case 2:
			if (!gate(2))
				return;
		{
			uint32_t buf[1] = { 0 };
			if (parent)
				parent->TriggerGlobalScript(0x3a6, buf);
		}
		case 3:
			if (!gate(3))
				return;
			SetTextSlot(pollElem0B(), 0x144);
		{
			Node* const elem = pollElem0B();
			const float one = 1.0f;
			if (elem)
				elem->CallPropertySetter(0x28, &one);
		}
		{
			Node* const elem = pollElem0B();
			if (elem)
				elem->SetPos(Vector4f(87.0f, 180.0f, 0.0f, 0.0f));
		}
		case 4:
			if (!gate(4))
				return;
		{
			uint32_t word = 0;
			PollScriptProp(parent, 0xc08, word);
			SetTextSlot((Node*)(uintptr_t)word, 0x51);
			PollScriptProp(parent, 0xc09, word);
			SetTextSlot((Node*)(uintptr_t)word, 0x51);
			EnablePolled(t, parent, 0xc08, true);
		}
		case 5:
			if (!gate(5))
				return;
			EnablePolled(t, parent, 0xc09, true);
		case 6:
			if (!gate(6))
				return;
			EnablePolled(t, parent, 0x32, false);
		case 7:
			if (!gate(7))
				return;
		{
			Node* const elem = pollElem0B();
			int slot = (int)(uintptr_t)elem;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
		case 8:
			if (!gate(8))
				return;
		{
			Node* const cache254_4c = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4c);
			uint32_t pollA = 0;
			PollEntityProp(cache254_4c, 0xa, pollA);
			if (cache254_4c)
				cache254_4c->_86B4B0(0xa);
			uint32_t poll1B = 0;
			PollEntityProp(cache254_4c, 0x1b, poll1B);
			uint32_t buf[1] = { poll1B };
			if (Node* const elem = ListElem0(pollA))
				elem->TriggerScript(0x47, 0x121, (const uint8_t*)buf);
		}
		case 9:
		case 10:
			if (!gate(10))
				return;
		{
			Node* const target48 = ParamNode(node, 0x48);
			uint32_t v1 = ParamWord(ParamNode(CacheScriptNode, 0x2b0), 0x24);
			if (target48)
				target48->AddScriptProperty(1, &v1);
			uint32_t v0 = ParamWord(ParamNode(CacheScriptNode, 0x25c), 0x38);
			if (target48)
				target48->AddScriptProperty(0, &v0);
			uint32_t v2 = ParamWord(ParamNode(CacheScriptNode, 0x25c), 0xb4);
			if (target48)
				target48->AddScriptProperty(2, &v2);
		}
		goto modeDispatch;
		case 11:
		case 12:
			if (!gate(12))
				return;
		modeDispatch:
		{
			const uint32_t mode60 = ParamWord(node, 0x60);
			if (mode60 == 0)
			{
				uint32_t buf[1] = { ParamWord(ParamNode(CacheScriptNode, 0x25c), 0x38) };
				if (parent)
					parent->TriggerGlobalScript(0x3af, buf);
			}
			else if (mode60 == 2)
			{
				if (Node* const cache254_4c = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4c))
					cache254_4c->TriggerGlobalScript(0x3b0, nullptr);
				if (!gate(16))
					return;
				t->SetCurrentStackState(17);
				t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
				return;
			}
			else
			{
				sleepTail20();
				return;
			}
		}
		case 13:
			if (!gate(13))
				return;
		{
			uint32_t poll3f = 0;
			PollEntityProp(parent, 0x3f, poll3f);
			bool useHelper = poll3f == 0x7b;
			if (!useHelper)
			{
				PollEntityProp(parent, 0x3f, poll3f);
				useHelper = poll3f == 0x91;
			}
			if (useHelper)
			{
				int outWord = 0;
				ScriptThread::CurrentScriptNode = node;
				Helper_779050(t, &outWord);
				t->CurrentLocalSlot(0) = outWord;
				if (!gate(14))
					return;
			}
			else
			{
				uint32_t poll3e = 0;
				PollEntityProp(parent, 0x3e, poll3e);
				t->CurrentLocalSlot(0) = (int)poll3e;
			}
			block14();
		}
		case 14:
			if (state == 14 && !gate(14))
				return;
			if (state == 14)
				block14();
		case 15:
			gate15Tail();
			return;
		case 16:
			if (!gate(16))
				return;
			t->SetCurrentStackState(17);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		case 17:
		case 18:
			if (!gate(18))
				return;
		{
			t->CurrentLocalSlot(0) = 1;
			SetCurrentIndexGuarded(ParamNode(CacheScriptNode, 0x2d4), 1);
			uint32_t buf[5] = { ParamWord(node, 0x14), 0,
			                    ParamWord(CacheScriptNode, 0x2d4),
			                    (uint32_t)t->CurrentLocalSlot(0), ParamWord(node, 0x48) };
			if (Node* const target = ParamNode(node, 0xc))
				target->TriggerScript(0x45, 0x107, (const uint8_t*)buf);
		}
		case 19:
			if (!gate(19))
				return;
			sleepTail20();
			return;
		case 20:
		case 21:
			if (!gate(21))
				return;
		{
			Node* const elem = pollElem0B();
			int slot = (int)(uintptr_t)elem;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
		}
		case 22:
			if (!gate(22))
				return;
			DisablePolled(t, parent, 0xc08, true);
		case 23:
			if (!gate(23))
				return;
			DisablePolled(t, parent, 0xc09, true);
		case 24:
			if (!gate(24))
				return;
			DisablePolled(t, parent, 0x32, false);
		case 25:
			if (!gate(25))
				return;
			t->SetCurrentStackState(26);
			t->SetSleepTime(0.31f, false);
			return;
		case 26:
		case 27:
			if (!gate(27))
				return;
		{
			Entity* const scene = node ? node->GetScene() : nullptr;
			uint32_t buf[1] = { 0 };
			if (scene)
				((Node*)scene)->TriggerScript(0x45, 0x4a, (const uint8_t*)buf);
		}
		case 28:
			if (!gate(28))
				return;
		{
			uint32_t buf[1] = { 0 };
			if (Node* const target = ParamNode(node, 0xc))
				target->TriggerScript(0x49, 0x10b, (const uint8_t*)buf);
			t->CurrentLocalSlot(1) = (int)buf[0];
		}
		case 29:
			if (!gate(29))
				return;
		{
			const int local1 = t->CurrentLocalSlot(1);
			const uint32_t mode60 = ParamWord(node, 0x60);
			if (local1 == 0)
			{
				if (node)
					node->_86B4B0(0x12);
				if (mode60 == 2)
				{
					SetParamWord(node, 0x50, 0);
					if (node)
						node->_86B4B0(0xa);
					SetParamWord(node, 0x30, 0x18);
				}
				else
				{
					SetParamWord(node, 0x50, ParamWord(node, 0x10));
					if (node)
						node->_86B4B0(0xa);
					SetParamWord(node, 0x30, 0x11);
				}
				t->StoreMethodInformation(&Proc_779D40, -1, &Proc_776F00, node,
				                          (Scriptbaked*)GlobalScriptsArray[371]);
				customPopGate(0x1e);
				return;
			}
			if (node)
				node->_86B4B0(0xa);
			SetParamWord(node, 0x30, mode60 == 2 ? 0x1a : 0x12);
			t->StoreMethodInformation(&Proc_779D40, -1, &Proc_776F00, node,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
			customPopGate(local1 == 1 || local1 == 2 ? 0x1f : 0x20);
			return;
		}
		case 30:
			customPopGate(0x1e);
			return;
		case 31:
			customPopGate(0x1f);
			return;
		case 32:
			customPopGate(0x20);
			return;
		default:
			popTail();
			return;
		}
	}


	// Native 0x777600 (method id 0x13A, thread Proc_776510).
	// Purpose: run Helper_777550 (MemoryCards discovery);
	// DecreaseStateMessageCount tail jmp.
	static void State_777600(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PC] state 0x777600\n");
		Helper_777550(t, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77AFF0 (method id 0x13B, thread Proc_776510).
	// Purpose: install Proc_779280 over Proc_776510 via
	// StoreMethodInformation @0x48CE10 (a2=0; CurrentScriptNode,
	// Global[371]); DecreaseStateMessageCount tail jmp.
	static void State_77AFF0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PC] state 0x77aff0\n");
		if (t)
			t->StoreMethodInformation(&Proc_776510, 0, &Proc_779280,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77BBF0 (method id 0x271, thread Proc_7782A0).
	// Purpose: install Proc_77B770 over Proc_7782A0 via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[371]); DecreaseStateMessageCount tail jmp.
	static void State_77BBF0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PC] state 0x77bbf0\n");
		if (t)
			t->StoreMethodInformation(&Proc_7782A0, -1, &Proc_77B770,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77B220 (method id 0x39F, thread Proc_77B020).
	// Purpose: AddScriptProperty(0x12, {0}) on the Cache254
	// params+0x4C node; TriggerGlobalScript(0x3A0, nullptr) on
	// the parent; SendScript(-7, {1}) to the Cache264 node;
	// run Helper_7779A0 under the current node; journal 0xA on
	// the node, params+0x30=0x1D and install Proc_7782A0 over
	// Proc_77B020 (a2=-1). Bails to the Decrease tail when the
	// thread gains a saved callstack after each send/helper.
	static void State_77B220(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PC] state 0x77b220\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (Node* const cache254_4c = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4c))
		{
			uint32_t buf[1] = { 0 };
			cache254_4c->AddScriptProperty(0x12, buf);
		}
		if (parent)
			parent->TriggerGlobalScript(0x3a0, nullptr);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { 1 };
			SendScript(ParamNode(CacheScriptNode, 0x264), -7, buf);
		}
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_7779A0(t, nullptr);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(0xa);
		SetParamWord(node, 0x30, 0x1d);
		if (t)
			t->StoreMethodInformation(&Proc_77B020, -1, &Proc_7782A0, node,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x778670 (method id 0x39F, thread Proc_7783F0).
	// Purpose: send -45 (nullptr) to the Cache254 params+0x3C
	// node; AddScriptProperty(0x12, {0}) on the Cache254
	// params+0x4C node; TriggerGlobalScript(0x3A0, nullptr) on
	// the parent; send -7 {1} to the Cache264 node; run
	// Helper_7779A0; when params+0x30 is 0x1D/5/3/2/6/0x20
	// install Proc_7782A0 over Proc_7783F0 (a2=-1); send -13
	// to the Cache254 params+0x25C node and -46 to the
	// Cache254 params+0x3C node; finally install Proc_7782A0
	// again. Bails to Decrease on a gained saved callstack.
	static void State_778670(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PC] state 0x778670\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -45, nullptr);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (Node* const cache254_4c = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4c))
		{
			uint32_t buf[1] = { 0 };
			cache254_4c->AddScriptProperty(0x12, buf);
		}
		if (parent)
			parent->TriggerGlobalScript(0x3a0, nullptr);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { 1 };
			SendScript(ParamNode(CacheScriptNode, 0x264), -7, buf);
		}
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_7779A0(t, nullptr);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		const uint32_t mode = ParamWord(node, 0x30);
		if (mode == 0x1d || mode == 0x05 || mode == 0x03 || mode == 0x02 || mode == 0x06 || mode == 0x20)
		{
			if (t)
				t->StoreMethodInformation(&Proc_7783F0, -1, &Proc_7782A0, node,
				                          (Scriptbaked*)GlobalScriptsArray[371]);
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
			t->StoreMethodInformation(&Proc_7783F0, -1, &Proc_7782A0, node,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77BAF0 (method id 0x39F, thread Proc_77B770).
	// Purpose: send -45 (nullptr) to the Cache254 params+0x3C
	// node; TriggerGlobalScript(0x3A0, nullptr) on the parent;
	// AddScriptProperty(0x12, {0}) on the Cache254 params+0x4C
	// node; send -7 {1} to the Cache264 node; run
	// Helper_7779A0; send -13 (nullptr) to the Cache254
	// params+0x25C node; install Proc_7782A0 over Proc_77B770
	// (a2=-1). Bails to Decrease on a gained saved callstack.
	static void State_77BAF0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PC] state 0x77baf0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -45, nullptr);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (parent)
			parent->TriggerGlobalScript(0x3a0, nullptr);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (Node* const cache254_4c = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4c))
		{
			uint32_t buf[1] = { 0 };
			cache254_4c->AddScriptProperty(0x12, buf);
		}
		{
			uint32_t buf[1] = { 1 };
			SendScript(ParamNode(CacheScriptNode, 0x264), -7, buf);
		}
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_7779A0(t, nullptr);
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
			t->StoreMethodInformation(&Proc_77B770, -1, &Proc_7782A0, node,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7783C0 (method id 0x39F, thread Proc_7782A0).
	// Purpose: reinstall Proc_7782A0 over itself via
	// StoreMethodInformation @0x48CDF0 (a2=-1; old and new are
	// both 0x7782A0, CurrentScriptNode, Global[371]);
	// DecreaseStateMessageCount tail jmp.
	static void State_7783C0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PC] state 0x7783c0\n");
		if (t)
			t->StoreMethodInformation(&Proc_7782A0, -1, &Proc_7782A0,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x777900 (method id 0x3AE, thread Proc_776980).
	// Purpose: install Proc_777620 over Proc_776980 via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[371]); DecreaseStateMessageCount tail jmp.
	static void State_777900(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PC] state 0x777900\n");
		if (t)
			t->StoreMethodInformation(&Proc_776980, -1, &Proc_777620,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7778C0 (method id 0x3AE, thread Proc_777620).
	// Purpose: journal 0xA on the current node, set
	// params+0x30=0x1D, install Proc_776730 over Proc_777620
	// via StoreMethodInformation @0x48CE10 (a2=0;
	// CurrentScriptNode, Global[371]); Decrease tail jmp.
	static void State_7778C0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PC] state 0x7778c0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xa);
		SetParamWord(node, 0x30, 0x1d);
		if (t)
			t->StoreMethodInformation(&Proc_777620, 0, &Proc_776730, node,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x778C70 (method id 0x3AE, thread Proc_7787E0).
	// Purpose: install Proc_776730 over Proc_7787E0 via
	// StoreMethodInformation @0x48CE10 (a2=0; CurrentScriptNode,
	// Global[371]); DecreaseStateMessageCount tail jmp.
	static void State_778C70(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PC] state 0x778c70\n");
		if (t)
			t->StoreMethodInformation(&Proc_7787E0, 0, &Proc_776730,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x778F90 (method id 0x3AE, thread Proc_778CD0).
	// Purpose: install Proc_7787E0 over Proc_778CD0 via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[371]); DecreaseStateMessageCount tail jmp.
	static void State_778F90(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PC] state 0x778f90\n");
		if (t)
			t->StoreMethodInformation(&Proc_778CD0, -1, &Proc_7787E0,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x777930 (method id 0x3AE, thread Proc_776F00).
	// Purpose: by params+0x30 mode: mode 6 installs
	// Proc_777620 over Proc_776F00 (a2=-1); any other mode
	// installs Proc_776730 (a2=0); both via
	// CurrentScriptNode/Global[371]; Decrease tail jmp.
	static void State_777930(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PC] state 0x777930\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (t)
		{
			if (ParamWord(node, 0x30) == 6)
				t->StoreMethodInformation(&Proc_776F00, -1, &Proc_777620, node,
				                          (Scriptbaked*)GlobalScriptsArray[371]);
			else
				t->StoreMethodInformation(&Proc_776F00, 0, &Proc_776730, node,
				                          (Scriptbaked*)GlobalScriptsArray[371]);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x778CA0 (method id 0x3AE, thread Proc_776C90).
	// Purpose: install Proc_7787E0 over Proc_776C90 via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[371]); DecreaseStateMessageCount tail jmp.
	static void State_778CA0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PC] state 0x778ca0\n");
		if (t)
			t->StoreMethodInformation(&Proc_776C90, -1, &Proc_7787E0,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x776580 (method id 0x3B1, thread Proc_776510).
	// Purpose: toggle params+0x4C: journal 0x11 on the current
	// node, then params+0x4C = (was 0 ? 1 : 0); Decrease tail jmp.
	static void State_776580(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PC] state 0x776580\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x11);
		SetParamWord(node, 0x4c, ParamWord(node, 0x4c) == 0 ? 1 : 0);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x778280 (method id 0x3B2, thread Proc_776510).
	// Purpose: run Helper_7779A0 (thread wake/clear sweep);
	// DecreaseStateMessageCount tail jmp.
	static void State_778280(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PC] state 0x778280\n");
		Helper_7779A0(t, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x779340 (method id 0x3B3, thread Proc_7782A0).
	// Purpose: install Proc_7783F0 over Proc_7782A0 via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[371]); DecreaseStateMessageCount tail jmp.
	static void State_779340(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PC] state 0x779340\n");
		if (t)
			t->StoreMethodInformation(&Proc_7782A0, -1, &Proc_7783F0,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77B740 (method id 0x3B4, thread Proc_7782A0).
	// Purpose: install Proc_77B020 over Proc_7782A0 via
	// StoreMethodInformation @0x48CDF0 (a2=-1; CurrentScriptNode,
	// Global[371]); DecreaseStateMessageCount tail jmp.
	static void State_77B740(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PC] state 0x77b740\n");
		if (t)
			t->StoreMethodInformation(&Proc_7782A0, -1, &Proc_77B020,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		if (t)
			t->DecreaseStateMessageCount();
	}
	// Native 0x77B2F0 (method id 0x3B5, thread Proc_776980).
	// Purpose: by args word: *args==1 installs Proc_779370
	// over Proc_776980, else installs Proc_777620 (both
	// a2=-1, CurrentScriptNode, Global[371]); Decrease tail.
	static void State_77B2F0(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_PC] state 0x77b2f0\n");
		if (t)
		{
			if (ArgWord(args) == 1)
				t->StoreMethodInformation(&Proc_776980, -1, &Proc_779370,
				                          ScriptThread::CurrentScriptNode,
				                          (Scriptbaked*)GlobalScriptsArray[371]);
			else
				t->StoreMethodInformation(&Proc_776980, -1, &Proc_777620,
				                          ScriptThread::CurrentScriptNode,
				                          (Scriptbaked*)GlobalScriptsArray[371]);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x777870 (method id 0x3B5, thread Proc_777620).
	// Purpose: journal 2 on the current node, store
	// args-1 into params+0x10, install Proc_776980 over
	// Proc_777620 via StoreMethodInformation @0x48CDF0
	// (a2=-1; CurrentScriptNode, Global[371]); Decrease tail.
	static void State_777870(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_PC] state 0x777870\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(2);
		SetParamWord(node, 0x10, ArgWord(args) - 1);
		if (t)
			t->StoreMethodInformation(&Proc_777620, -1, &Proc_776980, node,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77B4E0 (method id 0x3B5, thread Proc_7787E0).
	// Purpose: journal 2 on the current node, params+0x10 =
	// args-1, probe slot args-1 on the params+0x0C node with
	// TriggerScript(0x4A,0x10C,{out,params+0x14,slot}); on a
	// nonzero result install Proc_776C90 over Proc_7787E0
	// (a2=-1); else probe TriggerScript(0x51,0x113) size --
	// when size < params+0x18<<10 or params+0x4C!=0 journal
	// 0xA, params+0x30=0xF and install Proc_776F00, when
	// params+0x4C==0 install Proc_779D40;
	// Decrease call tail.
	static void State_77B4E0(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_PC] state 0x77b4e0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(2);
		const uint32_t slot = ArgWord(args) - 1;
		SetParamWord(node, 0x10, slot);
		uint32_t buf[3] = { 0, ParamWord(node, 0x14), slot };
		if (Node* const target = ParamNode(node, 0xc))
			target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
		if (buf[0] != 0)
		{
			if (t)
				t->StoreMethodInformation(&Proc_7787E0, -1, &Proc_776C90, node,
				                          (Scriptbaked*)GlobalScriptsArray[371]);
		}
		else
		{
			uint32_t buf51[2] = { 0, ParamWord(node, 0x14) };
			if (Node* const target = ParamNode(node, 0xc))
				target->TriggerScript(0x51, 0x113, (const uint8_t*)buf51);
			const bool sizeOk = (int32_t)buf51[0] < (int32_t)(ParamWord(node, 0x18) << 10);
			if (t)
			{
				if (sizeOk || ParamWord(node, 0x4c) != 0)
				{
					if (node)
						node->_86B4B0(0xa);
					SetParamWord(node, 0x30, 0xf);
					t->StoreMethodInformation(&Proc_7787E0, -1, &Proc_776F00, node,
					                          (Scriptbaked*)GlobalScriptsArray[371]);
				}
				else
				{
					t->StoreMethodInformation(&Proc_7787E0, -1, &Proc_779D40, node,
					                          (Scriptbaked*)GlobalScriptsArray[371]);
				}
			}
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x778FC0 (method id 0x3B5, thread Proc_778CD0).
	// Purpose: when *args==1, TriggerScript(0x48,0x10A,{out,
	// params+0x14,params+0x10}) on the params+0x0C node, then
	// (no saved callstack) TriggerGlobalScript(0x3A7, nullptr)
	// on the parent; otherwise install Proc_7787E0 over
	// Proc_778CD0 (a2=-1). Decrease call tail on every path.
	static void State_778FC0(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_PC] state 0x778fc0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ArgWord(args) == 1)
		{
			uint32_t buf[3] = { 0, ParamWord(node, 0x14), ParamWord(node, 0x10) };
			if (Node* const target = ParamNode(node, 0xc))
				target->TriggerScript(0x48, 0x10a, (const uint8_t*)buf);
			if (!(t && t->HasSavedCallStack()))
			{
				Node* const parent = node ? node->m_Parent : nullptr;
				if (parent)
					parent->TriggerGlobalScript(0x3a7, nullptr);
			}
		}
		else if (t)
		{
			t->StoreMethodInformation(&Proc_778CD0, -1, &Proc_7787E0, node,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77B630 (method id 0x3B5, thread Proc_776F00).
	// Purpose: by params+0x30 mode and *args: modes
	// 3/2/0x20/6 -- *args==1 installs Proc_777620 else
	// Proc_776730; modes 0x17/0x1A/0x1B/9 -- *args==1 installs
	// Proc_77B350 else Proc_776730; modes 0x12/0x0C --
	// *args==1 installs Proc_7787E0 else Proc_776730; modes
	// 0x15/0x19/0x0F/0x24 install Proc_776730 directly;
	// other modes nothing. Installs are a2=-1 via @0x48CDF0
	// except Proc_776730 which is a2=0 via @0x48CE10; all
	// with CurrentScriptNode/Global[371]; Decrease tail.
	static void State_77B630(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_PC] state 0x77b630\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t mode = ParamWord(node, 0x30);
		const bool argOne = ArgWord(args) == 1;
		auto install730 = [&]() {
			if (t)
				t->StoreMethodInformation(&Proc_776F00, 0, &Proc_776730, node,
				                          (Scriptbaked*)GlobalScriptsArray[371]);
		};
		if (mode == 3 || mode == 2 || mode == 0x20 || mode == 6)
		{
			if (argOne)
			{
				if (t)
					t->StoreMethodInformation(&Proc_776F00, -1, &Proc_777620, node,
					                          (Scriptbaked*)GlobalScriptsArray[371]);
			}
			else
				install730();
		}
		else if (mode == 0x17 || mode == 0x1a || mode == 0x1b || mode == 9)
		{
			if (argOne)
			{
				if (t)
					t->StoreMethodInformation(&Proc_776F00, -1, &Proc_77B350, node,
					                          (Scriptbaked*)GlobalScriptsArray[371]);
			}
			else
				install730();
		}
		else if (mode == 0x12 || mode == 0x0c)
		{
			if (argOne)
			{
				if (t)
					t->StoreMethodInformation(&Proc_776F00, -1, &Proc_7787E0, node,
					                          (Scriptbaked*)GlobalScriptsArray[371]);
			}
			else
				install730();
		}
		else if (mode == 0x15 || mode == 0x19 || mode == 0x0f || mode == 0x24)
		{
			install730();
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x77B5D0 (method id 0x3B5, thread Proc_776C90).
	// Purpose: by args word: *args==1 installs
	// Proc_779D40 over Proc_776C90, else installs
	// Proc_7787E0 (both a2=-1, CurrentScriptNode,
	// Global[371]); DecreaseStateMessageCount tail jmp.
	static void State_77B5D0(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_PC] state 0x77b5d0\n");
		if (t)
		{
			if (ArgWord(args) == 1)
				t->StoreMethodInformation(&Proc_776C90, -1, &Proc_779D40,
				                          ScriptThread::CurrentScriptNode,
				                          (Scriptbaked*)GlobalScriptsArray[371]);
			else
				t->StoreMethodInformation(&Proc_776C90, -1, &Proc_7787E0,
				                          ScriptThread::CurrentScriptNode,
				                          (Scriptbaked*)GlobalScriptsArray[371]);
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x779CF0 (method id 0x3B6, thread Proc_7787E0).
	// Purpose: journal 2 on the current node, params+0x10 =
	// args-1, install Proc_778CD0 over Proc_7787E0 via
	// StoreMethodInformation @0x48CDF0 (a2=-1;
	// CurrentScriptNode, Global[371]); Decrease tail jmp.
	static void State_779CF0(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl_PC] state 0x779cf0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(2);
		SetParamWord(node, 0x10, ArgWord(args) - 1);
		if (t)
			t->StoreMethodInformation(&Proc_7787E0, -1, &Proc_778CD0, node,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7774A0 (method id 0x3B7, thread Proc_776F00).
	// Purpose: AddScriptProperty(1, 0.0f) on the parent node,
	// then install Proc_776730 over Proc_776F00 via
	// StoreMethodInformation @0x48CE10 (a2=0;
	// CurrentScriptNode, Global[371]); Decrease call tail.
	static void State_7774A0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl_PC] state 0x7774a0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (parent)
		{
			const float zero = 0.0f;
			parent->AddScriptProperty(1, reinterpret_cast<const uint32_t*>(&zero));
		}
		if (t)
			t->StoreMethodInformation(&Proc_776F00, 0, &Proc_776730, node,
			                          (Scriptbaked*)GlobalScriptsArray[371]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_save_ctrl_PC", "Node", false, true);

		//  *(inst+0x60) = 0x776510 at 0x77BC6B in native ctor 0x77BC20.
		inst->SetField60(&Proc_776510);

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

		//	Registrations from native ctor 0x77BC20 (25 methods,
		//	21 locals in native order; field_60 0x776510 above).
		inst->AddMethod(0x13a, &Proc_776510, &State_777600);
		inst->AddMethod(0x13b, &Proc_776510, &State_77AFF0);
		inst->AddMethod(0x271, &Proc_7782A0, &State_77BBF0);
		inst->AddMethod(0x39f, &Proc_77B020, &State_77B220);
		inst->AddMethod(0x39f, &Proc_7783F0, &State_778670);
		inst->AddMethod(0x39f, &Proc_77B770, &State_77BAF0);
		inst->AddMethod(0x39f, &Proc_7782A0, &State_7783C0);
		inst->AddMethod(0x3ae, &Proc_776980, &State_777900);
		inst->AddMethod(0x3ae, &Proc_777620, &State_7778C0);
		inst->AddMethod(0x3ae, &Proc_7787E0, &State_778C70);
		inst->AddMethod(0x3ae, &Proc_778CD0, &State_778F90);
		inst->AddMethod(0x3ae, &Proc_776F00, &State_777930);
		inst->AddMethod(0x3ae, &Proc_776C90, &State_778CA0);
		inst->AddMethod(0x3b1, &Proc_776510, &State_776580);
		inst->AddMethod(0x3b2, &Proc_776510, &State_778280);
		inst->AddMethod(0x3b3, &Proc_7782A0, &State_779340);
		inst->AddMethod(0x3b4, &Proc_7782A0, &State_77B740);
		inst->AddMethod(0x3b5, &Proc_776980, &State_77B2F0);
		inst->AddMethod(0x3b5, &Proc_777620, &State_777870);
		inst->AddMethod(0x3b5, &Proc_7787E0, &State_77B4E0);
		inst->AddMethod(0x3b5, &Proc_778CD0, &State_778FC0);
		inst->AddMethod(0x3b5, &Proc_776F00, &State_77B630);
		inst->AddMethod(0x3b5, &Proc_776C90, &State_77B5D0);
		inst->AddMethod(0x3b6, &Proc_7787E0, &State_779CF0);
		inst->AddMethod(0x3b7, &Proc_776F00, &State_7774A0);

		inst->AddLocal(&Proc_776510, nullptr);
		inst->AddLocal(&Proc_779280, nullptr);
		inst->AddLocal(&Proc_7782A0, tNUMBER);
		inst->AddLocal(&Proc_7765C0, nullptr);
		inst->AddLocal(&Proc_776730, nullptr);
		inst->AddLocal(&Proc_77B770, tINTEGER);
		inst->AddLocal(&Proc_7783F0, tINTEGER);
		inst->AddLocal(&Proc_77B020, nullptr);
		inst->AddLocal(&Proc_777620, nullptr);
		inst->AddLocal(&Proc_776980, nullptr);
		inst->AddLocal(&Proc_779370, tINTEGER);
		inst->AddLocal(&Proc_77B350, nullptr);
		inst->AddLocal(&Proc_7787E0, tTRUTH);
		inst->AddLocal(&Proc_7787E0, tINTEGER);
		inst->AddLocal(&Proc_776C90, nullptr);
		inst->AddLocal(&Proc_779D40, tINTEGER);
		inst->AddLocal(&Proc_779D40, tINTEGER);
		inst->AddLocal(&Proc_776F00, nullptr);
		inst->AddLocal(&Proc_778CD0, nullptr);
		inst->AddLocal(&Proc_77AAB0, tTRUTH);
		inst->AddLocal(&Proc_77AAB0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

master_control_save_ctrl_PC::Create();
