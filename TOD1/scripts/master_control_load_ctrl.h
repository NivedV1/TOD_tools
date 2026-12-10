// master_control_load_ctrl script class.
//
// Native ctor 0x74C2F0 in the unpacked EXE (objdump: the
// "master_control_load_ctrl" string at 0x9C6B68 is pushed at
// 0x74C31B and Scriptbaked ctor 0x48A530 is called at 0x74C322 with
// ("master_control_load_ctrl" @0x9C6B68, "Node" @0x9BDE64, 0, 1));
// field_60 is stored at 0x74C338: movl $0x746410,0x60(%esi)). Then
// 38 AddMember calls (0x48AF10; order/defaults verified against the
// ctor push triples and unchanged), 14 AddMethod calls (0x48A690;
// push order per triple is state, thread, id) and 33 AddLocal calls
// (0x48A700; push order is type, proc). Local types are the
// DataType* globals the ctor loads: [0xA3CEE0]=tEntity,
// [0xA3CEB8]=tINTEGER, [0xA3CEC4]=tTRUTH, [0xA3CEB0]=tSTRING,
// [0xA3B920]=GlobalScriptsArray[95] ("s_blockload"),
// [0xA3B8F0]=GlobalScriptsArray[83] ("list(s_blockload)"); an
// immediate 0 is passed null (sentry precedent).
//
// Registration shape: 14 methods, all ids distinct (0x53, 0x54,
// 0x13A, 0x13C, 0x1D6, 0x273, 0x274, 0x354, 0x3B0, 0x403..0x407).
// Unique method handlers (2): 0x746410 (field_60; methods 0x13A,
// 0x13C, 0x1D6) and 0x74BE10 (the other 11); local-only procs (6
// more, installed via StoreMethodInformation/PushToCallStack and
// the 0x48F360 trampoline but never registered as method
// handlers): 0x74A8F0, 0x74B760, 0x747090, 0x745E80, 0x748840,
// 0x7478E0. AddLocal counts per proc (native order below) are
// preserved exactly; types are resolved above instead of nulled.
//
// Ported below: Proc_746410 (field_60), Proc_74BE10 (the main
// thread handler), Proc_745E80 (the Scene TriggerScript driver
// reached via State_74C0D0's Store; no body calls
// Scene::UpdateLoadedBlocks/LoadMap/LoadFragment directly -- the
// Scene-side entry is TriggerScript(0x49,0x4E,{...}) on the scene
// node, cf. Node::TriggerScript @86A2B0 index/key dispatch),
// State_7464D0 (0x1D6), State_7465C0 (0x13C, the s_blockload list
// sanitizer), State_7467E0 (0x53) with the descendant-walk helper
// Helper_746330, State_746820 (0x54), State_747060 (0x274),
// State_746780 (0x404) via the 0x48F360 trampoline to
// Helper_745B50, State_74C0A0 (0x403), State_74C0D0 (0x3B0) and
// State_74C240 (0x407) (the three StoreMethodInformation install
// states). Native code dereferences the current node and params
// unchecked; null guards in this file are port-side. Every other
// handler/body is an env-gated (TOD_SCRIPT_TRACE) stub preserving
// registration order and dispatch shape -- bodies run the native
// DecreaseStateMessageCount (0x48CD50) tail, handlers pop their own
// frame -- with a census of the skipped native body in its comment.
#include <cstddef>
#include <cstring>

class master_control_load_ctrl : public Scriptbaked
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

	// Script-local modelling of the native StructType ops on the
	// s_blockload local (GlobalScriptsArray[95]; fields pBlock
	// (Entity), sTeleportName (string), ScriptDatabase.cpp): the
	// repo StructType has no ReturnNew/Delete/Clone override (see
	// master_control's WaitingStruct* modelling), so ReturnNew is
	// a zeroed buffer (entity no-op, string null per
	// StringType::ReturnNew), Delete frees the string field then
	// the buffer, and Clone memcpy's the struct with a deep copy
	// of the string field (native per-field Clone). Buffers are
	// new[]'d here (native uses the game allocator; not
	// script-observable).
	static uint32_t* BlockLoadNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[95];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		slot = (int)(uintptr_t)buf;
		return buf;
	}
	static void BlockLoadDelete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (!buf)
			return;
		DataType* const type = (DataType*)GlobalScriptsArray[95];
		if (type && type->Size > 1 && buf[1])
		{
			delete[] (char*)(uintptr_t)buf[1];
			buf[1] = 0;
		}
		delete[] buf;
	}
	static uint32_t* BlockLoadCloneWords(const uint32_t* src)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[95];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		if (src && size)
			std::memcpy(buf, src, size * sizeof(uint32_t));
		if (src && size > 1 && src[1])
		{
			const char* const s = (const char*)(uintptr_t)src[1];
			char* const copy = new char[std::strlen(s) + 1];
			std::strcpy(copy, s);
			buf[1] = (uint32_t)(uintptr_t)copy;
		}
		return buf;
	}

	// list(s_blockload) (GlobalScriptsArray[83]) ops in repo
	// PerformOperation conventions (5 size, 10 index, 7 index-of,
	// 4 erase-at, 3 clear), as in master_control's WaitingList*.
	static int BlockListCount(const uint32_t listWord)
	{
		if (!listWord)
			return 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[83];
		if (!listType)
			return 0;
		int count = 0;
		int* pp[2] = { &count, (int*)&listWord };
		listType->PerformOperation(5, pp);
		return count;
	}
	static void BlockListIndexWords(const uint32_t listWord, const int index, uint32_t* out)
	{
		if (!listWord || !out)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[83];
		if (!listType)
			return;
		int* pp[3] = { (int*)out, (int*)(intptr_t)index, (int*)&listWord };
		listType->PerformOperation(10, pp);
	}
	static int BlockListIndexOf(const uint32_t listWord, const uint32_t* valueWords)
	{
		if (!listWord || !valueWords)
			return -1;
		DataType* const listType = (DataType*)GlobalScriptsArray[83];
		if (!listType)
			return -1;
		int idx = -1;
		int* pp[3] = { &idx, (int*)valueWords, (int*)&listWord };
		listType->PerformOperation(7, pp);
		return idx;
	}
	static void BlockListEraseAt(const uint32_t listWord, const int index)
	{
		if (!listWord)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[83];
		if (!listType)
			return;
		int idx = index;
		int* pp[2] = { &idx, (int*)&listWord };
		listType->PerformOperation(4, pp);
	}
	static void BlockListClear(const uint32_t listWord)
	{
		if (!listWord)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[83];
		if (!listType)
			return;
		int* pp[1] = { (int*)&listWord };
		listType->PerformOperation(3, pp);
	}

	// Thread-flag helpers for the descendant-walk helpers below
	// (native sets/clears bits 26/27 (Suspended/MarkedForSuspend)
	// of [thread+0x34]; master_control's OtherThreadFlagsByte
	// device, copied).
	static unsigned char& OtherThreadFlagsByte(ScriptThread* other)
	{
		struct FlagsProbe : ScriptThread
		{
			static size_t FlagsOffset()
			{
				return offsetof(FlagsProbe, m_ThreadFlags);
			}
		};
		return *reinterpret_cast<unsigned char*>(
			reinterpret_cast<char*>(other) + FlagsProbe::FlagsOffset());
	}
	static ScriptThread* NodeScriptThread(Node* node)
	{
		return (node && node->m_ScriptData) ? node->m_ScriptData->m_ScriptThread : nullptr;
	}

	// Native 0x746410 (field_60; thread handler for methods
	// 0x13A/0x13C/0x1D6, AddLocal x2: local0 tEntity, local1
	// s_blockload), 0x746410-0x7464C6 ret, int3 pad to 0x7464D0; no
	// jump table (cmp/dec chain on [thread+0x40]+8 state).
	// state 0: AdjustStackSize(2) (0x48E6A0), ReturnNew the
	// local1 s_blockload struct via Global[95] (0x87AE70), then
	// park. states 1/2: saved-callstack gate index 2 (0x48E8F0);
	// -1 -> pop tail, 1 -> return, else park. Pop tail @0x746451:
	// StructType::Delete on &local1 (0x87AE10), StackSize -= 2,
	// PopFromCallstack (0x48E470 tail jmp). Park @0x746495:
	// state=1, clear SleepRealTime/set Sleeping, deadline -1 at
	// [thread+0x2C]. No _86B4B0 markers and no params-slot stores
	// occur in this body.
	static void Proc_746410(ScriptThread* t)
	{
		Trace("[master_control_load_ctrl] thread 0x746410\n");
		const int state = t->CurrentStackState();
		if (state == 0)
		{
			t->AdjustStackSize(2);
			BlockLoadNew(t->CurrentLocalSlot(1));
		}
		else if (state == 1 || state == 2)
		{
			if (t->HasSavedCallStack())
			{
				const int result = t->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					BlockLoadDelete(t->CurrentLocalSlot(1));
					t->DecrementStackSize();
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
			BlockLoadDelete(t->CurrentLocalSlot(1));
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->PopFromCallstack();
			return;
		}
		t->SetCurrentStackState(1);
		t->MarkSleepingNoFrameWait();
	}

	// Native 0x74BE10 (thread handler for 11 methods, AddLocal x6:
	// local0 s_blockload, local1 s_blockload, local2 tTRUTH,
	// local3 s_blockload, local4 tINTEGER, local5 tINTEGER),
	// 0x74BE10-0x74C076 ret, jump table @0x74C078 states 0..6 ->
	// 74BE41, 74BE99 x2, 74BED9 x2, 74BF2D x2 (read from the table
	// dwords); int3 pad to 0x74C0A0.
	// state 0 @74BE41: AdjustStackSize(6), ReturnNew the three
	// s_blockload locals (0, 1, 3) via Global[95], frame node
	// _86B4B0(0x10), params[0x4C]=0, fall through to the tail.
	// states 1/2 @74BE99: gate 2; fall through to the sleep tail
	// @74BEBB (state=3, SetSleepTime(-1.0f,false)).
	// states 3/4 @74BED9: gate 4; fall through to the frame-wait
	// tail (state=5, [thread+0x30] = (SceneTimeSynced ?
	// TotalFrames : NewFrameNumber) + 1).
	// states 5/6 @74BF2D: gate 6; Cache params[0x254] node
	// params[0x3C] node _86B4B0(0x40), its params[0x114]=0; fall
	// through to the common tail @74BF7A.
	// Tail @74BF7A: frame node _86B4B0(0); params[0x4C]!=0 or
	// BlockListCount(params[0xC])<=0 -> sleep tail. Cache254
	// params[0x128]!=0 -> clear block. Else poll property 0xA7A on
	// Common params[0x84] node params[0x58] node: ==0x1C -> clear
	// block; else state=1, PushToCallStack(Proc_74A8F0, 0, frame
	// node, GlobalScriptsArray[360]) (0x48E700; [0xA3BDEC] is
	// Global[360], GetGlobalScriptById(100), preserved not nulled
	// per master_control's State_72EDE0 precedent) and return.
	// Clear block @74BFED: frame node _86B4B0(0), clear the
	// params[0xC] list via Global[83] PerformOperation(3), sleep
	// tail. Pop cleanup @74C03A (state>6 or gate -1): Delete the
	// three struct locals, StackSize -= 6, PopFromCallstack.
	// Plain ret @74C071 (gate result 1).
	static void Proc_74BE10(ScriptThread* t)
	{
		Trace("[master_control_load_ctrl] thread 0x74BE10\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popCleanup = [&]() {
			BlockLoadDelete(t->CurrentLocalSlot(0));
			BlockLoadDelete(t->CurrentLocalSlot(1));
			BlockLoadDelete(t->CurrentLocalSlot(3));
			for (int i = 0; i < 6; ++i)
				t->DecrementStackSize();
			t->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!t->HasSavedCallStack())
				return true;
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popCleanup();
				return false;
			}
			return result != 1;
		};
		auto sleepTail = [&]() {
			t->SetCurrentStackState(3);
			t->SetSleepTime(-1.0f, false);
		};
		if (state < 0 || state > 6)
		{
			popCleanup();
			return;
		}
		if (state == 0)
		{
			t->AdjustStackSize(6);
			BlockLoadNew(t->CurrentLocalSlot(0));
			BlockLoadNew(t->CurrentLocalSlot(1));
			BlockLoadNew(t->CurrentLocalSlot(3));
			if (node)
				node->_86B4B0(0x10);
			SetParamWord(node, 0x4c, 0);
		}
		else if (state == 1 || state == 2)
		{
			if (!gate(2))
				return;
			sleepTail();
			return;
		}
		else if (state == 3 || state == 4)
		{
			if (!gate(4))
				return;
			t->SetCurrentStackState(5);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
		else
		{
			if (!gate(6))
				return;
			if (Node* const cache254Node = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c))
			{
				cache254Node->_86B4B0(0x40);
				SetParamWord(cache254Node, 0x114, 0);
			}
		}
		// Common tail @74BF7A (state 0 fallthrough and gate-6 tail).
		if (node)
			node->_86B4B0(0);
		if (ParamWord(node, 0x4c) != 0 || BlockListCount(ParamWord(node, 0xc)) <= 0)
		{
			sleepTail();
			return;
		}
		bool clearList = ParamWord(ParamNode(CacheScriptNode, 0x254), 0x128) != 0;
		if (!clearList)
		{
			uint32_t outWord = 0;
			if (Node* const pollNode = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x58))
				pollNode->GetScriptEntityPropertyValue(0xa7a, (uint8_t*)&outWord);
			if (outWord == 0x1c)
			{
				clearList = true;
			}
			else
			{
				t->SetCurrentStackState(1);
				t->PushToCallStack(&Proc_74A8F0, 0, node, (void*)GlobalScriptsArray[360]);
				return;
			}
		}
		if (node)
			node->_86B4B0(0);
		BlockListClear(ParamWord(node, 0xc));
		sleepTail();
	}

	// Native 0x746330-0x746405 ret, int3 pad to 0x746410
	// (script-local helper called only from State_7467E0 with
	// (thread, &sceneSlot)). Walks the descendants of *sceneSlot:
	// for each child (first-child +0x44, then sibling +0x34):
	// IsSuspended poll (0x88E430) -- if suspended and its script
	// thread exists, clear the thread's suspend bits and arm the
	// re-suspend below; TriggerGlobalScript(0x13C, nullptr) on the
	// child (0x86A340); bail if the thread gained a saved
	// callstack; if armed, set the child's thread suspend bit
	// (0x8000000 if IsThreadExists (0x48CC50), else 0x4000000);
	// recurse into the child with CurrentScriptNode restored to
	// the saved node; bail if saved; advance to the sibling.
	static void WalkChildren13C(ScriptThread* t, Node* node, Node* savedCurrent)
	{
		if (!node)
			return;
		for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
		{
			bool suspended = false;
			child->IsSuspended(&suspended);
			bool arm = false;
			if (suspended)
			{
				arm = true;
				if (ScriptThread* const other = NodeScriptThread(child))
					OtherThreadFlagsByte(other) &= (unsigned char)~0x0C;
			}
			child->TriggerGlobalScript(0x13c, nullptr);
			if (t->HasSavedCallStack())
				return;
			if (arm)
			{
				if (ScriptThread* const other = NodeScriptThread(child))
				{
					unsigned char& flags = OtherThreadFlagsByte(other);
					if (ScriptThread::IsThreadExists(other))
						flags |= (unsigned char)0x08;
					else
						flags |= (unsigned char)0x04;
				}
			}
			int32_t childSlot = (int32_t)(uintptr_t)child;
			ScriptThread::CurrentScriptNode = savedCurrent;
			WalkChildren13C(t, child, savedCurrent);
			if (t->HasSavedCallStack())
				return;
		}
	}
	static void Helper_746330(ScriptThread* t, int* rootSlot)
	{
		if (!rootSlot)
			return;
		Node* const root = (Node*)(uintptr_t)(uint32_t)*rootSlot;
		WalkChildren13C(t, root, ScriptThread::CurrentScriptNode);
	}

	// Native 0x745B50-0x745BAE ret, int3 pad to 0x745BB0
	// (script-local helper invoked synchronously through the
	// 0x48F360 trampoline from Proc_745E80/State_746780 with
	// (thread, buf) where buf[0] is a node word). Walks the
	// descendants of the buf[0] node (first-child +0x44, sibling
	// +0x34), TriggerGlobalScript(0x144, nullptr) (0x86A340) on
	// each, bailing whenever the thread gains a saved callstack,
	// recursing with CurrentScriptNode restored to the saved node.
	static void WalkDescendants(ScriptThread* t, Node* node, Node* saved, const int scriptId)
	{
		if (!node)
			return;
		for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
		{
			child->TriggerGlobalScript(scriptId, nullptr);
			if (t->HasSavedCallStack())
				return;
			int32_t childSlot = (int32_t)(uintptr_t)child;
			ScriptThread::CurrentScriptNode = saved;
			WalkDescendants(t, (Node*)(uintptr_t)(uint32_t)childSlot, saved, scriptId);
			if (t->HasSavedCallStack())
				return;
		}
	}
	static void Helper_745B50(ScriptThread* t, uint32_t* buf)
	{
		Node* const saved = ScriptThread::CurrentScriptNode;
		Node* const root = buf ? (Node*)(uintptr_t)buf[0] : nullptr;
		WalkDescendants(t, root, saved, 0x144);
	}

	// Native 0x7458C0 (script-local helper called from
	// Proc_745E80's tail and from the stubbed Proc_74A8F0 /
	// Proc_74B760 / Proc_747090): entry at 0x7458C0 loads
	// ecx=*buf and push ebx, then jmp *[0x12AE908] -- a .securom
	// VM thunk; the plaintext continuation @0x7458CD (with the
	// saved CurrentScriptNode in ebx, as in its clean twin
	// Helper_745920 @0x745920) walks the descendants of the buf[0]
	// node with TriggerGlobalScript(0x1D7, nullptr) (0x86A340),
	// bailing on a gained saved callstack, recursing with
	// CurrentScriptNode restored. 0x7458C0-0x74591E ret (int3 pad
	// to 0x745920). Ported from the continuation per the
	// master_control StructType::Clone precedent.
	static void Helper_7458C0(ScriptThread* t, uint32_t* buf)
	{
		Node* const saved = ScriptThread::CurrentScriptNode;
		Node* const root = buf ? (Node*)(uintptr_t)buf[0] : nullptr;
		WalkDescendants(t, root, saved, 0x1d7);
	}

	// Native 0x745E80 (local-only proc, installed by
	// State_74C0D0's StoreMethodInformation; AddLocal x1 with null
	// type), 0x745E80-0x7462F5 ret, jump table @0x7462F8 states
	// 0..12 -> 745EA3,745ECE,745F34,745FB3,745FFC,7460A3,7460EC,
	// 746139,74619E,74621C,74625F,746294,7462CD (read from the
	// table dwords); exits through the table garbage to the
	// helper at 0x746330. No AdjustStackSize (null-typed local).
	// This is the Scene-loading driver: every block calls
	// TriggerScript on the frame node's scene (GetScene 0x88C570,
	// TriggerScript 0x86A2B0) with (0x49,0x4E,{1}/{2}/{0}),
	// (0x4A,0x4F,{1,0}/{2,0}/{0,0}) or (0x4B,0x50,{frameNode}),
	// saving the result word to Cache params[0x25C] node
	// params[0x9C] (first block) / params[0xA0] (gate-7 block),
	// and broadcasting Helper_745B50 walks (via the 0x48F360
	// trampoline, which sets CurrentScriptNode to the frame node
	// and calls the proc synchronously with (thread, {result}))
	// whenever a (0x49,0x4E) result word is nonzero (after
	// _86B4B0(0x4) and params[0x1C]=0 on the frame node). Gates
	// 1..12 (0x48E8F0) interleave; gate -1 -> pop cleanup, 1 ->
	// plain ret. Tail: Helper_7458C0 walk on the scene node with
	// CurrentScriptNode = frame node, gate 12, pop.
	static void Proc_745E80(ScriptThread* t)
	{
		Trace("[master_control_load_ctrl] thread 0x745E80\n");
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
		auto sceneTrigger = [&](const uint16_t id, const uint16_t idA, uint32_t* buf) {
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(id, idA, (const uint8_t*)buf);
		};
		auto walkBroadcast = [&](const uint32_t resultWord) {
			if (node)
			{
				node->_86B4B0(0x4);
				SetParamWord(node, 0x1c, 0);
			}
			ScriptThread::CurrentScriptNode = node;
			uint32_t buf[1] = { resultWord };
			Helper_745B50(t, buf);
		};
		auto cache25cStore = [&](const int off, const uint32_t marker, const uint32_t arg1) {
			if (Node* const cache25c = ParamNode(CacheScriptNode, 0x25c))
			{
				uint32_t buf[2] = { 0, arg1 };
				sceneTrigger(0x49, 0x4e, buf);
				cache25c->_86B4B0(marker);
				SetParamWord(cache25c, off, buf[0]);
			}
		};
		if (state < 0 || state > 12)
		{
			t->PopFromCallstack();
			return;
		}
		switch (state)
		{
		case 0: goto block745EA3;
		case 1: goto blockGate1;
		case 2: goto blockGate2;
		case 3: goto blockGate3;
		case 4: goto blockGate4;
		case 5: goto blockGate5;
		case 6: goto blockGate6;
		case 7: goto blockGate7;
		case 8: goto blockGate8;
		case 9: goto blockGate9;
		case 10: goto blockGate10;
		case 11: goto blockGate11;
		case 12: goto blockGate12;
		}
	block745EA3:
		{
			uint32_t buf[2] = { 0, 1 };
			sceneTrigger(0x49, 0x4e, buf);
			if (buf[0] == 0)
				goto block74601E;
		}
	blockGate1:
		if (!gate(1))
			return;
		cache25cStore(0x9c, 0x24, 1);
	blockGate2:
		if (!gate(2))
			return;
		{
			uint32_t buf[2] = { 0, 1 };
			sceneTrigger(0x49, 0x4e, buf);
			if (buf[0] != 0)
				walkBroadcast(buf[0]);
		}
	blockGate3:
		if (!gate(3))
			return;
		{
			uint32_t buf[2] = { 1, 0 };
			sceneTrigger(0x4a, 0x4f, buf);
		}
	blockGate4:
		if (!gate(4))
			return;
	block74601E:
		{
			uint32_t buf[2] = { 0, 2 };
			sceneTrigger(0x49, 0x4e, buf);
			if (buf[0] != 0)
			{
				uint32_t buf2[2] = { 0, 2 };
				sceneTrigger(0x49, 0x4e, buf2);
				if (buf2[0] != 0)
					walkBroadcast(buf2[0]);
			}
		}
	blockGate5:
		if (!gate(5))
			return;
		{
			uint32_t buf[2] = { 2, 0 };
			sceneTrigger(0x4a, 0x4f, buf);
		}
	blockGate6:
		if (!gate(6))
			return;
		{
			uint32_t buf[2] = { 0, 0 };
			sceneTrigger(0x49, 0x4e, buf);
			if (buf[0] == 0)
				goto blockTail;
		}
	blockGate7:
		if (!gate(7))
			return;
		cache25cStore(0xa0, 0x25, 0);
	blockGate8:
		if (!gate(8))
			return;
		{
			uint32_t buf[2] = { 0, 0 };
			sceneTrigger(0x49, 0x4e, buf);
			if (buf[0] != 0)
				walkBroadcast(buf[0]);
		}
	blockGate9:
		if (!gate(9))
			return;
		{
			uint32_t buf[2] = { 0, 0 };
			sceneTrigger(0x4a, 0x4f, buf);
		}
	blockGate10:
		if (!gate(10))
			return;
	blockTail:
		{
			uint32_t buf[2] = { (uint32_t)(uintptr_t)node, 0 };
			sceneTrigger(0x4b, 0x50, buf);
		}
	blockGate11:
		if (!gate(11))
			return;
		{
			uint32_t sceneWord = (uint32_t)(uintptr_t)SceneNode(node);
			ScriptThread::CurrentScriptNode = node;
			Helper_7458C0(t, &sceneWord);
		}
	blockGate12:
		if (!gate(12))
			return;
		t->PopFromCallstack();
	}

	// Native 0x745E80-family stubbed handlers are documented at
	// their registrations below.

	// Native 0x747090 (local-only proc, installed by
	// State_74C0A0's Store; AddLocal x4: tINTEGER, tINTEGER,
	// tEntity, tINTEGER): SKIPPED (large dispatcher, ~0x850 bytes
	// to 0x747879 ret). Callees in that span: GetScene (0x88C570)
	// x11, TriggerScript (0x86A2B0) x9, TriggerGlobalScript
	// (0x86A340) x2, sends (0x869E60) x4, property polls
	// (0x86A130/0x86A6A0), helpers 0x7458C0/0x745920/0x745BB0,
	// Helper_62E140 (0x62E140), and 21 saved-callstack gates; no
	// Scene::UpdateLoadedBlocks/LoadMap/LoadFragment direct call.
	// Stub pops its own frame.
	static void Proc_747090(ScriptThread* t)
	{
		Trace("[master_control_load_ctrl] thread 0x747090 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Native 0x7478E0 (local-only proc; AddLocal x1: tINTEGER):
	// SKIPPED (large dispatcher, ~0x960 bytes to its ret at
	// 0x748832 region). Callees: GetScene x14, FindNode_Impl
	// (0x88EB60) x12, TriggerScript x15, sends x6, property
	// get/set (0x869E80/0x86A6C0), helpers 0x7458A0 x4 (the
	// TriggerGlobalScript(0x1D7)-family walk at 0x7458A0),
	// Helper_62E140 x2, 15 gates. Stub pops its own frame.
	static void Proc_7478E0(ScriptThread* t)
	{
		Trace("[master_control_load_ctrl] thread 0x7478E0 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Native 0x748840 (local-only proc; AddLocal x6: tINTEGER,
	// s_blockload, tEntity, tINTEGER x3): SKIPPED (largest proc,
	// ~0x20B0 bytes). Callees: 30 gates, sends x4, property
	// get x18/set x9, TriggerScript x11, TriggerGlobalScript x7,
	// TextBox SetTextSlotIndex (0x60FA50) x24 / SetTextColor
	// (0x8FCFE0) x10 / SetTextScale (0x8FD200) x8 / (0x8FD270) x4,
	// Node::SetPos (0x88D6C0) x12, Helper_62E110 x4. Stub pops
	// its own frame.
	static void Proc_748840(ScriptThread* t)
	{
		Trace("[master_control_load_ctrl] thread 0x748840 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Native 0x74A8F0 (local-only proc, pushed by Proc_74BE10 /
	// State_74C240; AddLocal x9: s_blockload, tINTEGER,
	// list(s_blockload), tEntity, tINTEGER, tSTRING, tEntity,
	// tINTEGER, tEntity): SKIPPED (large, ~0xE70 bytes). Callees:
	// GetScene x10, TriggerScript x8, sends x5, FindNode_Impl x1,
	// Folder::GetBlockId (0x87E630) x7, struct Clone/Delete
	// (0x87AD80/0x87AE10) x5/x7, helpers 0x7458C0/0x745DA0,
	// 17 gates. Stub pops its own frame.
	static void Proc_74A8F0(ScriptThread* t)
	{
		Trace("[master_control_load_ctrl] thread 0x74A8F0 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Native 0x74B760 (local-only proc, installed by
	// State_74C100's Store; AddLocal x4: tEntity, tSTRING,
	// tINTEGER, tEntity): SKIPPED (large, ~0x6B0 bytes). Callees:
	// GetScene x9, TriggerScript x7, sends x3, helpers
	// 0x7458C0/0x745DA0, Folder::GetBlockId x3, 14 gates. Stub
	// pops its own frame.
	static void Proc_74B760(ScriptThread* t)
	{
		Trace("[master_control_load_ctrl] thread 0x74B760 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Native 0x7467E0 (method id 0x53, thread Proc_74BE10),
	// 0x7467E0-0x746814 ret, int3 pad to 0x746820: scene =
	// GetScene (0x88C570) on the current node, stored to a stack
	// slot; Helper_746330(thread, &slot); DecreaseStateMessageCount
	// tail. CurrentScriptNode is re-stored (unchanged) around the
	// GetScene call.
	static void State_7467E0(ScriptThread* t, void*)
	{
		Trace("[master_control_load_ctrl] state 0x7467E0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		int sceneSlot = (int)(uintptr_t)SceneNode(node);
		ScriptThread::CurrentScriptNode = node;
		Helper_746330(t, &sceneSlot);
		t->DecreaseStateMessageCount();
	}

	// Native 0x746820 (method id 0x54, thread Proc_74BE10),
	// 0x746820-0x74686D (tail jmp), int3 pad to 0x746880: send -11
	// (0x869E60) to Cache params[0x254] node params[0x40]; if the
	// thread has no saved callstack, TriggerGlobalScript(0x2BD,
	// nullptr) (0x86A340) on Cache params[0x278] node params[0x24];
	// DecreaseStateMessageCount tail jmp.
	static void State_746820(ScriptThread* t, void*)
	{
		Trace("[master_control_load_ctrl] state 0x746820\n");
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -11, nullptr);
		if (!t->HasSavedCallStack())
		{
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x278), 0x24))
				target->TriggerGlobalScript(0x2bd, nullptr);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x74C2A0 (method id 0x13A, thread Proc_746410),
	// 0x74C2A0-0x74C2DF (tail jmp), int3 pad to 0x74C2F0: SKIPPED.
	// Calls script-local helper 0x747FA0 (thread, &out) -- a large
	// body (~0x600 bytes: list Global[65] clear/push loops over
	// Common params[0x2C4], GetScene/FindNode_Impl walks with
	// is-saved bails, property 0xB43 polls) -- then, when out!=0,
	// StoreMethodInformation via 0x48CE10 (phase 0):
	// (Proc_746410, 0, Proc_74BE10, CurrentScriptNode,
	// GlobalScriptsArray[360]); DecreaseStateMessageCount tail.
	// Stub runs the DecreaseStateMessageCount tail.
	static void State_74C2A0(ScriptThread* t, void*)
	{
		Trace("[master_control_load_ctrl] state 0x74C2A0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7465C0 (method id 0x13C, thread Proc_746410),
	// 0x7465C0-0x746775 ret, int3 pad to 0x746780. Callees:
	// GetIsTaggedForUnload (0x88D490) x2, _86B4B0 markers x10,
	// StructType Clone (0x87AD80) / Delete (0x87AE10),
	// FilterListPairEraseTaggedForUnload (0x62F310),
	// ListType::Delete (0x8718D0) on Global[65]. Logic (node =
	// CurrentScriptNode): if params[0x20] node tagged ->
	// _86B4B0(0x5), params[0x20]=0. _86B4B0(0x6), params[0x24]=0
	// (list index). _86B4B0(0); while index <
	// BlockListCount(params[0xC]): clone elem[index] (op10) into
	// local1 (Delete old first); if the clone's pBlock node is
	// tagged: cloned pBlock=0, _86B4B0(0) x2, erase the element
	// (op7 index-of the elem words, then op4); else _86B4B0(0x6),
	// index++. Loop recounts after _86B4B0(0). Tail: _86B4B0(1);
	// FilterListPairEraseTaggedForUnload over
	// {0, params[0x10]} with CurrentScriptNode=CommonScriptNode;
	// _86B4B0(1); delete params[0x10] list (Global[65]
	// ListType::Delete); params[0x10] = filtered list;
	// DecreaseStateMessageCount.
	static void State_7465C0(ScriptThread* t, void*)
	{
		Trace("[master_control_load_ctrl] state 0x7465C0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (Node* const tagged = ParamNode(node, 0x20))
		{
			if (tagged->GetIsTaggedForUnload())
			{
				node->_86B4B0(0x5);
				SetParamWord(node, 0x20, 0);
			}
		}
		node->_86B4B0(0x6);
		SetParamWord(node, 0x24, 0);
		node->_86B4B0(0);
		while ((int)ParamWord(node, 0x24) < BlockListCount(ParamWord(node, 0xc)))
		{
			DataType* const type = (DataType*)GlobalScriptsArray[95];
			const unsigned int size = type ? type->Size : 0;
			uint32_t elem[2] = {};
			BlockListIndexWords(ParamWord(node, 0xc), (int)ParamWord(node, 0x24), elem);
			uint32_t* const cloned = BlockLoadCloneWords(elem);
			BlockLoadDelete(t->CurrentLocalSlot(1));
			t->CurrentLocalSlot(1) = (int)(uintptr_t)cloned;
			bool erased = false;
			if (cloned && cloned[0] != 0)
			{
				Node* const pBlock = (Node*)(uintptr_t)cloned[0];
				if (IsRegisteredNode(pBlock) && pBlock->GetIsTaggedForUnload())
				{
					cloned[0] = 0;
					node->_86B4B0(0);
					node->_86B4B0(0);
					if (size > 0)
					{
						const int idx = BlockListIndexOf(ParamWord(node, 0xc), elem);
						if (idx >= 0)
							BlockListEraseAt(ParamWord(node, 0xc), idx);
					}
					erased = true;
				}
			}
			if (!erased)
			{
				node->_86B4B0(0x6);
				if (node->m_Parameters)
					++node->m_Parameters[0x24 / 4];
			}
			node->_86B4B0(0);
		}
		node->_86B4B0(0x1);
		{
			uint32_t pair[2] = { 0, ParamWord(node, 0x10) };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(t, pair);
			node->_86B4B0(0x1);
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
				listType->Delete((char*)&node->m_Parameters[0x10 / 4]);
			SetParamWord(node, 0x10, pair[0]);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x7464D0 (method id 0x1D6, thread Proc_746410),
	// 0x7464D0-0x7465BD ret, int3 pad to 0x7465C0. Callees:
	// GetScene (0x88C570) x2, TriggerScript (0x86A2B0) x2,
	// GetScriptEntityPropertyValue (0x86A6A0) x1, _86B4B0 x2.
	// Logic: buf={0,1}; scene TriggerScript(0x49,0x4E,buf);
	// local0 = buf[0]; saved-callstack bail to the Decrease tail.
	// If buf[0]==0: Cache params[0x25C] node _86B4B0(0x2A), its
	// params[0xB4] = -1. Else: scene TriggerScript again, poll
	// property 0xA9F on the (new) buf[0] node into a stack slot;
	// Cache25C node _86B4B0(0x2A), its params[0xB4] = poll result.
	// DecreaseStateMessageCount tail.
	static void State_7464D0(ScriptThread* t, void*)
	{
		Trace("[master_control_load_ctrl] state 0x7464D0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[2] = { 0, 1 };
		if (Node* const scene = SceneNode(node))
			scene->TriggerScript(0x49, 0x4e, (const uint8_t*)buf);
		t->CurrentLocalSlot(0) = (int)buf[0];
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		Node* const cache25c = ParamNode(CacheScriptNode, 0x25c);
		if (buf[0] == 0)
		{
			if (cache25c)
			{
				cache25c->_86B4B0(0x2a);
				SetParamWord(cache25c, 0xb4, 0xffffffff);
			}
		}
		else
		{
			uint32_t buf2[2] = { 0, 1 };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x49, 0x4e, (const uint8_t*)buf2);
			uint32_t outWord = 0;
			Node* const pollNode = (Node*)(uintptr_t)buf2[0];
			if (IsRegisteredNode(pollNode) && pollNode->m_ScriptEntity)
				pollNode->GetScriptEntityPropertyValue(0xa9f, (uint8_t*)&outWord);
			if (cache25c)
			{
				cache25c->_86B4B0(0x2a);
				SetParamWord(cache25c, 0xb4, outWord);
			}
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x746C40 (method id 0x273, thread Proc_74BE10):
	// SKIPPED. Census: 0x746C40-0x747050 (rets at 0x746E28 /
	// 0x74703D / 0x747050 within the span; int3 pad to 0x747060).
	// Callees: HasPropertyId (0x86A130) x3, property get/set
	// (0x86A6A0/0x86BB80), _86B4B0 x5, GetBlockId (0x87E630),
	// struct Clone/Delete/ReturnNew (0x87AD80/0x87AE10/0x87AE70)
	// and the unported game-allocator string copy 0x488290
	// (pool strdup) + ReleaseMemory (0x4778D0) on s_blockload
	// string fields; list loop over params[0xC] (Global[83])
	// with op9 pushes. Stub runs the DecreaseStateMessageCount
	// tail.
	static void State_746C40(ScriptThread* t, void*)
	{
		Trace("[master_control_load_ctrl] state 0x746C40 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x747060 (method id 0x274, thread Proc_74BE10),
	// 0x747060-0x747080 (tail jmp), int3 pad to 0x747090:
	// CurrentScriptNode _86B4B0(0x25), params[0xA8]=1,
	// DecreaseStateMessageCount tail jmp.
	static void State_747060(ScriptThread* t, void*)
	{
		Trace("[master_control_load_ctrl] state 0x747060\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0x25);
			SetParamWord(node, 0xa8, 1);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x746880 (method id 0x354, thread Proc_74BE10):
	// SKIPPED. Census: 0x746880-0x7469B3 ret, int3 pad to
	// 0x7469C0. Callees: ReleaseMemory (0x4778D0) x2, pool strdup
	// (0x488290) x2 with the "" literal (0x9B3356), _86B4B0 x2,
	// PerformOperation(9) pushes x2 into params[0xC] list
	// (Global[83]) built from Cache params[0x25C] node
	// params[0xA0]/params[0x9C] string fields. Stub runs the
	// DecreaseStateMessageCount tail.
	static void State_746880(ScriptThread* t, void*)
	{
		Trace("[master_control_load_ctrl] state 0x746880 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x74C0D0 (method id 0x3B0, thread Proc_74BE10),
	// 0x74C0D0-0x74C0F6 (tail jmp), int3 pad to 0x74C100: single
	// StoreMethodInformation via the 0x48CE10 phase-0 wrapper:
	// (Proc_74BE10, 0, Proc_745E80, CurrentScriptNode,
	// GlobalScriptsArray[360]); DecreaseStateMessageCount tail.
	static void State_74C0D0(ScriptThread* t, void*)
	{
		Trace("[master_control_load_ctrl] state 0x74C0D0\n");
		t->StoreMethodInformation(&Proc_74BE10, 0, &Proc_745E80,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[360]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x74C0A0 (method id 0x403, thread Proc_74BE10),
	// 0x74C0A0-0x74C0C6 (tail jmp), int3 pad to 0x74C0D0: single
	// StoreMethodInformation via 0x48CE10: (Proc_74BE10, 0,
	// Proc_747090, CurrentScriptNode, GlobalScriptsArray[360]);
	// DecreaseStateMessageCount tail.
	static void State_74C0A0(ScriptThread* t, void*)
	{
		Trace("[master_control_load_ctrl] state 0x74C0A0\n");
		t->StoreMethodInformation(&Proc_74BE10, 0, &Proc_747090,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[360]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x746780 (method id 0x404, thread Proc_74BE10),
	// 0x746780-0x7467CE (tail jmp), int3 pad to 0x7467E0: if the
	// args word *(args) != 0: CurrentScriptNode _86B4B0(0x4),
	// params[0x1C]=0, then the 0x48F360 trampoline (thread,
	// Proc_745B50, buf={args word}, CurrentScriptNode,
	// GlobalScriptsArray[360]) calls Helper_745B50 synchronously;
	// DecreaseStateMessageCount tail jmp either way.
	static void State_746780(ScriptThread* t, void* args)
	{
		Trace("[master_control_load_ctrl] state 0x746780\n");
		if (ArgWord(args) != 0)
		{
			Node* const node = ScriptThread::CurrentScriptNode;
			if (node)
			{
				node->_86B4B0(0x4);
				SetParamWord(node, 0x1c, 0);
			}
			ScriptThread::CurrentScriptNode = node;
			uint32_t buf[1] = { ArgWord(args) };
			Helper_745B50(t, buf);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x74C100 (method id 0x405, thread Proc_74BE10):
	// SKIPPED. Census: 0x74C100-0x74C23D ret, int3 pad to
	// 0x74C240. Callees: ReleaseMemory (0x4778D0) + pool strdup
	// (0x488290) on the local0 s_blockload string, HasPropertyId
	// (0x86A130) on Cache params[0x140] node, Folder::GetBlockId
	// (0x87E630), struct Clone/Delete (0x87AD80/0x87AE10) into
	// local3, _86B4B0(0x9), StoreMethodInformation via 0x48CE10
	// (Proc_74BE10, 0, Proc_74B760, node, Global[360]) when Cache
	// params[0x254] node params[0x128]==0. Stub runs the
	// DecreaseStateMessageCount tail.
	static void State_74C100(ScriptThread* t, void*)
	{
		Trace("[master_control_load_ctrl] state 0x74C100 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7469C0 (method id 0x406, thread Proc_74BE10):
	// SKIPPED. Census: 0x7469C0-0x746C3A ret, int3 pad to
	// 0x746C40. Callees: send -51 (0x869E60) to Cache254
	// params[0x3C] node (gated on Cache254 params[0x128]==0 and
	// args word!=0), Node::GetName (0x48C3E0), ReleaseMemory
	// (0x4778D0) x2, StringType::Clone (0x5145F0) x2, property
	// polls 3/2 (0x869E80) with list(Global... [65]) index reads
	// from Cache params[0x460]/[0x464], GetBlockId (0x87E630) x2,
	// PerformOperation(9) pushes x2, _86B4B0(0x25) +
	// params[0xA8]=1 tail. Stub runs the Decrease tail.
	static void State_7469C0(ScriptThread* t, void*)
	{
		Trace("[master_control_load_ctrl] state 0x7469C0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x74C240 (method id 0x407, thread Proc_74BE10),
	// 0x74C240-0x74C29B (tail jmp), int3 pad to 0x74C2A0:
	// CurrentScriptNode _86B4B0(0); if BlockListCount of
	// params[0xC] (Global[83]) > 0: _86B4B0(0x10),
	// params[0x4C]=1, StoreMethodInformation via 0x48CE10
	// (Proc_74BE10, 0, Proc_74A8F0, CurrentScriptNode,
	// GlobalScriptsArray[360]); DecreaseStateMessageCount tail.
	static void State_74C240(ScriptThread* t, void*)
	{
		Trace("[master_control_load_ctrl] state 0x74C240\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0);
		if (BlockListCount(ParamWord(node, 0xc)) > 0)
		{
			if (node)
			{
				node->_86B4B0(0x10);
				SetParamWord(node, 0x4c, 1);
			}
			t->StoreMethodInformation(&Proc_74BE10, 0, &Proc_74A8F0,
			                          node,
			                          (Scriptbaked*)GlobalScriptsArray[360]);
		}
		t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_load_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x746410 at 0x74C338 in native ctor 0x74C2F0.
		inst->SetField60(&Proc_746410);

		inst->AddMember(0xcee, nullptr, 0);
		inst->AddMember(0xcef, nullptr, 0);
		inst->AddMember(0xcf0, nullptr, 0);
		inst->AddMember(0xcf1, nullptr, 0);
		inst->AddMember(0xcf2, nullptr, 0);
		inst->AddMember(0xcf3, nullptr, 0);
		inst->AddMember(0x84d, nullptr, 0);
		inst->AddMember(0xcf4, nullptr, 0);
		inst->AddMember(0xcf5, nullptr, 0);
		inst->AddMember(0xcf6, nullptr, 0);
		inst->AddMember(0xc0c, nullptr, 0);
		inst->AddMember(0xcf7, nullptr, 0);
		inst->AddMember(0xcf8, nullptr, 0);
		inst->AddMember(0xcf9, nullptr, 0);
		inst->AddMember(0xcfa, nullptr, 0);
		inst->AddMember(0xcfb, nullptr, 0);
		inst->AddMember(0xcfc, (char*)"false", 0);
		inst->AddMember(0xb3c, nullptr, 0);
		inst->AddMember(0x9a7, nullptr, 0);
		inst->AddMember(0xcfd, nullptr, 0);
		inst->AddMember(0xcfe, nullptr, 0);
		inst->AddMember(0xcff, nullptr, 0);
		inst->AddMember(0xd00, nullptr, 0);
		inst->AddMember(0xd01, nullptr, 0);
		inst->AddMember(0xd02, nullptr, 0);
		inst->AddMember(0xc08, nullptr, 0);
		inst->AddMember(0xc09, nullptr, 0);
		inst->AddMember(0xc0b, nullptr, 0);
		inst->AddMember(0xb37, nullptr, 0);
		inst->AddMember(0xb38, nullptr, 0);
		inst->AddMember(0x902, (char*)"false", 0);
		inst->AddMember(0x8fd, nullptr, 0);
		inst->AddMember(0x8fe, nullptr, 0);
		inst->AddMember(0x8ff, nullptr, 0);
		inst->AddMember(0x900, nullptr, 0);
		inst->AddMember(0x901, nullptr, 0);
		inst->AddMember(0xd03, nullptr, 0);
		inst->AddMember(0xd04, (char*)"false", 0);
		//	Registrations extracted from native ctor 0x74C2F0
		//	(field_60 0x746410 above; 14 methods and 33 locals
		//	below in native order). Ported handlers/states are
		//	above; the rest are stubs preserving registration
		//	indices and dispatch shape (see their censuses).
		inst->AddMethod(0x53, &Proc_74BE10, &State_7467E0);
		inst->AddMethod(0x54, &Proc_74BE10, &State_746820);
		inst->AddMethod(0x13A, &Proc_746410, &State_74C2A0);
		inst->AddMethod(0x13C, &Proc_746410, &State_7465C0);
		inst->AddMethod(0x1D6, &Proc_746410, &State_7464D0);
		inst->AddMethod(0x273, &Proc_74BE10, &State_746C40);
		inst->AddMethod(0x274, &Proc_74BE10, &State_747060);
		inst->AddMethod(0x354, &Proc_74BE10, &State_746880);
		inst->AddMethod(0x3B0, &Proc_74BE10, &State_74C0D0);
		inst->AddMethod(0x403, &Proc_74BE10, &State_74C0A0);
		inst->AddMethod(0x404, &Proc_74BE10, &State_746780);
		inst->AddMethod(0x405, &Proc_74BE10, &State_74C100);
		inst->AddMethod(0x406, &Proc_74BE10, &State_7469C0);
		inst->AddMethod(0x407, &Proc_74BE10, &State_74C240);

		inst->AddLocal(&Proc_746410, tEntity);
		inst->AddLocal(&Proc_746410, (DataType*)GlobalScriptsArray[95]);
		inst->AddLocal(&Proc_74BE10, (DataType*)GlobalScriptsArray[95]);
		inst->AddLocal(&Proc_74BE10, (DataType*)GlobalScriptsArray[95]);
		inst->AddLocal(&Proc_74BE10, tTRUTH);
		inst->AddLocal(&Proc_74BE10, (DataType*)GlobalScriptsArray[95]);
		inst->AddLocal(&Proc_74BE10, tINTEGER);
		inst->AddLocal(&Proc_74BE10, tINTEGER);
		inst->AddLocal(&Proc_74A8F0, (DataType*)GlobalScriptsArray[95]);
		inst->AddLocal(&Proc_74A8F0, tINTEGER);
		inst->AddLocal(&Proc_74A8F0, (DataType*)GlobalScriptsArray[83]);
		inst->AddLocal(&Proc_74A8F0, tEntity);
		inst->AddLocal(&Proc_74A8F0, tINTEGER);
		inst->AddLocal(&Proc_74A8F0, tSTRING);
		inst->AddLocal(&Proc_74A8F0, tEntity);
		inst->AddLocal(&Proc_74A8F0, tINTEGER);
		inst->AddLocal(&Proc_74A8F0, tEntity);
		inst->AddLocal(&Proc_74B760, tEntity);
		inst->AddLocal(&Proc_74B760, tSTRING);
		inst->AddLocal(&Proc_74B760, tINTEGER);
		inst->AddLocal(&Proc_74B760, tEntity);
		inst->AddLocal(&Proc_747090, tINTEGER);
		inst->AddLocal(&Proc_747090, tINTEGER);
		inst->AddLocal(&Proc_747090, tEntity);
		inst->AddLocal(&Proc_747090, tINTEGER);
		inst->AddLocal(&Proc_745E80, nullptr);
		inst->AddLocal(&Proc_748840, tINTEGER);
		inst->AddLocal(&Proc_748840, (DataType*)GlobalScriptsArray[95]);
		inst->AddLocal(&Proc_748840, tEntity);
		inst->AddLocal(&Proc_748840, tINTEGER);
		inst->AddLocal(&Proc_748840, tINTEGER);
		inst->AddLocal(&Proc_748840, tINTEGER);
		inst->AddLocal(&Proc_7478E0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

master_control_load_ctrl::Create();
