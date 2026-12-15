// master_control_save_ctrl script class.
//
// Native ctor 0x775C40 in TOD-GOG.exe (the "master_control_save_ctrl"
// string at 0x9C7018 is pushed at 0x775C6B and Scriptbaked ctor
// 0x48A530 is called at 0x775C72 with ("master_control_save_ctrl"
// @0x9C7018, "Node" @0x9BDE64, 0, 1)); field_60 is stored at
// 0x775C88: movl $0x769970,0x60(%esi). Then 74 AddMember calls
// (0x48AF10; order/defaults unchanged below), 26 AddMethod calls
// (0x48A690; push order per triple is state, thread, id) and 21
// AddLocal calls (0x48A700; push order is type, proc). Local types
// are the DataType* globals the ctor loads: [0xA3CEB8]=tINTEGER,
// [0xA3CEC0]=tNUMBER; an immediate 0 is passed null.
//
// Registration shape: 26 methods (ids 0x13A, 0x13B, 0x161, 0x1DA,
// 0x1E7, 0x271, 0x3A0, 0x3A2, 0x3A5..0x3AB, 0x3AF, 0x3B3, 0x3B8,
// 0x3BD..0x3C1, and 0x3C2/0x3C3 twice each with different
// thread/state pairs). Thread procs: 0x769970 (field_60, locals
// x1 tINTEGER; methods 0x13A/0x13B/0x161/0x1DA/0x1E7/0x3A5/0x3AF/
// 0x3BD/0x3BE/0x3C0/0x3C1), 0x767A00 (locals x1 null; 0x271/0x3A0/
// 0x3A2/0x3A6/0x3A7/0x3A8/0x3A9/0x3AA/0x3AB/0x3B3/0x3B8), 0x76A7C0
// (locals x8: tINTEGER x6, tNUMBER x2; first 0x3C2/0x3C3) and
// 0x7718B0 (locals x8 likewise; second 0x3C2/0x3C3). Local-only
// procs (installed via StoreMethodInformation 0x48CE10): 0x769430
// (null), 0x767890 (null), 0x770AC0 (null).
//
// Ported below: Proc_769970 (field_60) and Proc_767A00 with their
// states (0x13A, 0x161, 0x1DA, 0x1E7, 0x271, 0x3A5, 0x3A7, 0x3A9,
// 0x3AA, 0x3AF, 0x3B3, 0x3B8, 0x3BE, 0x3C0, 0x3C1), local procs
// 0x769430 and 0x767890, and their helpers 0x767B10, 0x767BB0,
// 0x767D30, 0x767DA0, 0x7688F0, 0x768A40, 0x769270, 0x769C50 and
// 0x769530. StoreMethodInformation wrappers verified in GOG:
// 0x48CE10 forwards with a2=0 and 0x48CDF0 with a2=-1 into
// 0x48CD70; both are modelled with the repo StoreMethodInformation
// decreasing-only convention used by master_control_load_ctrl.
// ListType PerformOperation/Clone/Delete args are pointers to
// words in this port (see List*Word helpers below).
//
// TODO: unported 11 method handler(s) (0x13B/A, 0x3BD/A, 0x3A0/B,
// 0x3A2/B, 0x3A6/B, 0x3A8/B, 0x3AB/B, 0x3C2/C, 0x3C3/C, 0x3C2/D,
// 0x3C3/D), 17 local(s) (0x770AC0 x1 null, 0x76A7C0 x8, 0x7718B0
// x8) and the C/D thread-proc bodies (0x76A7C0, 0x7718B0) with
// states 0x76BC70, 0x76C420, 0x772CC0, 0x775280 and helpers
// 0x767E00, 0x769E10, 0x76A3E0, 0x76CDB0, 0x76D710, 0x76D9D0,
// 0x770AC0, 0x771150, 0x771380, 0x771620. field_60 (0x769970) is
// ported above.
#include <cstddef>
#include <cstring>

class master_control_save_ctrl : public Scriptbaked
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

	// Purpose: ControlSetup::GetControlPos_Impl @0x925170
	// asm-shim (thiscall on the params+0xD0 ControlSetup word;
	// ControlSetup.h cannot be included inside LoadScripts() --
	// master_control.h's device, copied).
	int GetControlPos_Impl_925170(int control)
		asm("_ZNK12ControlSetup18GetControlPos_ImplEi");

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
	// read into out; zeroed first, load_ctrl precedent).
	static void PollEntityProp(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	// Purpose: native 0x62E140 disable-flag helper (sets target
	// Disable bit unless current node is its params+0x84 self or
	// params+0x88 gate is set; load_ctrl copy).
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
	// Disable bit unless Common params+0x88 is set; load_ctrl copy).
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
	// (65=list(entity) @A3B8A8, 50 @A3B86C, 216 @A3BB04): args are
	// pointers to words (op3 clear, op5 size, op9 push_back with
	// the element value inline in pp[0], op10 index, op11 assign).
	static void ListClearWord(const uint32_t listWord, const int globalIndex)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !word)
			return;
		int* pp[1] = { (int*)&word };
		listType->PerformOperation(3, pp);
	}
	static void ListPushWord(const uint32_t listWord, const uint32_t valueWord, const int globalIndex)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !word)
			return;
		int* pp[2] = { (int*)(uintptr_t)valueWord, (int*)&word };
		listType->PerformOperation(9, pp);
	}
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

	// Purpose: owned new char[] copy of a formatted string
	// (native pool strdup model, master_control_load_ctrl
	// PoolStrdup_488290 precedent); freed by ReleaseOwnedString.
	static uint32_t OwnedStrdup(const char* src)
	{
		if (!src)
			src = "";
		char* const copy = new char[std::strlen(src) + 1];
		std::strcpy(copy, src);
		return (uint32_t)(uintptr_t)copy;
	}
	// Purpose: free an OwnedStrdup/FormStr word (native
	// ReleaseMemory @0x4778D0 (ptr,0,0) model: delete[] pairing).
	static void ReleaseOwnedString(uint32_t& word)
	{
		if (word)
		{
			delete[] (char*)(uintptr_t)word;
			word = 0;
		}
	}
	// Purpose: native @0x485E20 "%s -" formatter model (custom
	// varargs formatter; builds "<src> -" as an owned string for
	// Helper_769530's Global[50] string-list assign).
	static uint32_t FormatDash_485E20(const char* src)
	{
		char tmp[512] = {};
		std::snprintf(tmp, sizeof(tmp), "%s -", src ? src : "");
		return OwnedStrdup(tmp);
	}
	// Purpose: native @0x485E20 debug-console formatter model for
	// Helper_769270 ("MouseDeltaX: %n\nMouseDeltaY: %n\nx_id: %i\n
	// y_id: %i\n" @0x9C2F18; %n is the native number specifier,
	// modelled with %f here).
	static uint32_t FormatMouse_485E20(const float mx, const float my, const int xid, const int yid)
	{
		char tmp[256] = {};
		std::snprintf(tmp, sizeof(tmp), "MouseDeltaX: %f\nMouseDeltaY: %f\nx_id: %i\ny_id: %i\n",
		              (double)mx, (double)my, xid, yid);
		return OwnedStrdup(tmp);
	}

	// Purpose: native @0x4AB940 screen-resolution setter (mode
	// word *buf: 0=640x480, 1=800x600, 2=1024x768, 3=1280x1024,
	// 4=1600x1200 via tBuiltin SetScreenResolution @0x4853F0;
	// thread arg unused). Called by State_769A80 under Cache.
	static void Helper_4AB940(ScriptThread*, int* buf)
	{
		const int mode = buf ? *buf : 0;
		int pair[2] = { 0, 0 };
		switch (mode)
		{
		case 0: pair[0] = 640; pair[1] = 480; break;
		case 1: pair[0] = 800; pair[1] = 600; break;
		case 2: pair[0] = 1024; pair[1] = 768; break;
		case 3: pair[0] = 1280; pair[1] = 1024; break;
		case 4: pair[0] = 1600; pair[1] = 1200; break;
		default: return;
		}
		if (tBuiltin)
			tBuiltin->SetScreenResolution(pair);
	}

	// Native 0x767B10 (script-local helper called from
	// State_769B20 with (thread, 0)). Purpose: probe the
	// params+0x38 node with TriggerScript(0x44,0x106,{params+0x3C})
	// (params+0x4C=2 first); on a nonzero result word, sweep
	// TriggerScript(0x4A,0x10C,{params+0x3C,i}) for i=0..10,
	// clearing params+0x4C on any nonzero result; on a zero first
	// result, journal 0xE and set params+0x4C=1.
	static void Helper_767B10(ScriptThread*, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		node->_86B4B0(0xE);
		uint32_t buf[2] = { 0, ParamWord(node, 0x3c) };
		SetParamWord(node, 0x4c, 2);
		if (Node* const target = ParamNode(node, 0x38))
			target->TriggerScript(0x44, 0x106, (const uint8_t*)buf);
		if (buf[0] == 0)
		{
			node->_86B4B0(0xE);
			SetParamWord(node, 0x4c, 1);
			return;
		}
		for (int i = 0; i <= 10; ++i)
		{
			uint32_t buf2[2] = { ParamWord(node, 0x3c), (uint32_t)i };
			if (Node* const target = ParamNode(node, 0x38))
				target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf2);
			if (buf2[0] != 0)
			{
				node->_86B4B0(0xE);
				SetParamWord(node, 0x4c, 0);
			}
		}
	}

	// Native 0x767BB0 (script-local helper called from
	// State_769510 with (thread, 0) and from Helper_769E10).
	// Purpose: disable-flag sweep (@62E140 under CommonScriptNode)
	// over current-node params+0x88..0xA4 (step 4), bailing when
	// the thread gains a saved callstack. Leaves
	// CurrentScriptNode = CommonScriptNode, as native.
	static void Helper_767BB0(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		static const unsigned offsets[] = { 0x88, 0x8c, 0x90, 0x94, 0x98, 0x9c, 0xa0, 0xa4 };
		for (unsigned off : offsets)
		{
			int slot = (int)ParamWord(node, off);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
			if (t && t->HasSavedCallStack())
				return;
		}
	}

	// Native 0x767D30 (script-local helper called from
	// State_7694F0 with (thread, 0)). Purpose: enable-flag pair
	// (@62E110 under CommonScriptNode) over current-node
	// params+0x90 then params+0xA0, bailing after the first when
	// the thread gains a saved callstack.
	static void Helper_767D30(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		static const unsigned offsets[] = { 0x90, 0xa0 };
		for (unsigned off : offsets)
		{
			int slot = (int)ParamWord(node, off);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
			if (t && t->HasSavedCallStack())
				return;
		}
	}

	// Purpose: recursive descendant walk for Helper_767DA0
	// (TriggerGlobalScript(0x1D6) per descendant, bailing on a
	// gained saved callstack, CurrentScriptNode restored to the
	// entry node before each recursion).
	static void WalkDescendants1D6(ScriptThread* t, Node* node, Node* saved)
	{
		if (!node)
			return;
		for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
		{
			child->TriggerGlobalScript(0x1d6, nullptr);
			if (t && t->HasSavedCallStack())
				return;
			ScriptThread::CurrentScriptNode = saved;
			WalkDescendants1D6(t, child, saved);
			if (t && t->HasSavedCallStack())
				return;
		}
	}
	// Native 0x767DA0 (script-local helper (thread, &rootWord)).
	// Purpose: broadcast TriggerGlobalScript(0x1D6, nullptr) to
	// every descendant of the *rootWord node.
	static void Helper_767DA0(ScriptThread* t, int* rootSlot)
	{
		Node* const saved = ScriptThread::CurrentScriptNode;
		Node* const root = rootSlot ? (Node*)(uintptr_t)(uint32_t)*rootSlot : nullptr;
		WalkDescendants1D6(t, root, saved);
	}

	// Native 0x7688F0 (script-local helper called from
	// Helper_769530 with (thread, 0)). Purpose: clear the four
	// slot-text lists (params+0x58 via Global[50], params+0x5C/
	// 0x60/0x64 via Global[216]; markers 0x11..0x14), then push
	// 13 placeholder elements into each ("" into params+0x58,
	// 0 into the Global[216] lists, same markers per push).
	static void Helper_7688F0(ScriptThread*, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		node->_86B4B0(0x11);
		ListClearWord(ParamWord(node, 0x58), 50);
		node->_86B4B0(0x12);
		ListClearWord(ParamWord(node, 0x5c), 216);
		node->_86B4B0(0x13);
		ListClearWord(ParamWord(node, 0x60), 216);
		node->_86B4B0(0x14);
		ListClearWord(ParamWord(node, 0x64), 216);
		for (int i = 0; i < 13; ++i)
		{
			node->_86B4B0(0x11);
			ListPushWord(ParamWord(node, 0x58), (uint32_t)(uintptr_t)"", 50);
			node->_86B4B0(0x12);
			ListPushWord(ParamWord(node, 0x5c), 0, 216);
			node->_86B4B0(0x13);
			ListPushWord(ParamWord(node, 0x60), 0, 216);
			node->_86B4B0(0x14);
			ListPushWord(ParamWord(node, 0x64), 0, 216);
		}
	}

	// Native 0x768A40 (script-local helper (thread, &buf)).
	// Purpose: map *buf (a save-slot kind word) to its text-slot
	// index in params+0x10C (journal 0x3E; kinds 2,4,7,9,0xD,0x11,
	// 0x13,0x16,0x19 and 0x50 also journal 0x3F and set
	// params+0x110=0x7B; any other kind journals 0x3F only and
	// sets params+0x110=0x91). When params+0x110 is then 0x91 or
	// 0x7B, poll property 2 on the params+0x44 node and remap
	// params+0x10C through the second table (0x12F..0x140, kind
	// 0x14 also journals 0x3F and clears params+0x110).
	static void Helper_768A40(ScriptThread*, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		const uint32_t kind = (uint32_t)*buf;
		static const uint32_t slots[0x1d] = {
			0x40, 0x41, 0x41, 0x42, 0x42, 0x43, 0x44, 0x44, 0x45, 0x45,
			0x46, 0x47, 0x48, 0x48, 0x49, 0x4a, 0x4b, 0x4b, 0x4c, 0x4c,
			0x4d, 0x4e, 0x4e, 0x4f, 0x50, 0x50, 0x51, 0x52, 0x53
		};
		static const bool flagKind[0x1d] = {
			false, false, true, false, true, false, false, true, false, true,
			false, false, false, true, false, false, false, true, false, true,
			false, false, true, false, false, true, false, false, false
		};
		if (kind == 0x50)
		{
			node->_86B4B0(0x3e);
			node->_86B4B0(0x3f);
			SetParamWord(node, 0x10c, 0x53);
			SetParamWord(node, 0x110, 0x7b);
		}
		else if (kind < 0x1d)
		{
			node->_86B4B0(0x3e);
			SetParamWord(node, 0x10c, slots[kind]);
			if (flagKind[kind])
			{
				node->_86B4B0(0x3f);
				SetParamWord(node, 0x110, 0x7b);
			}
		}
		else
		{
			node->_86B4B0(0x3f);
			SetParamWord(node, 0x110, 0x91);
		}
		const uint32_t mark = ParamWord(node, 0x110);
		if (mark != 0x91 && mark != 0x7b)
			return;
		uint32_t poll = 0;
		PollEntityProp(ParamNode(node, 0x44), 2, poll);
		uint32_t slot = 0;
		bool hit = true;
		switch (poll)
		{
		case 0: slot = 0x12f; break;
		case 1: slot = 0x130; break;
		case 2: slot = 0x131; break;
		case 3: slot = 0x132; break;
		case 4: slot = 0x133; break;
		case 5: slot = 0x134; break;
		case 6: slot = 0x135; break;
		case 7: slot = 0x136; break;
		case 8: slot = 0x137; break;
		case 9: slot = 0x138; break;
		case 0xa: slot = 0x139; break;
		case 0xb: slot = 0x13a; break;
		case 0xc: slot = 0x136; break;
		case 0xd: slot = 0x13b; break;
		case 0xe: slot = 0x13c; break;
		case 0xf: slot = 0x13d; break;
		case 0x10: slot = 0x13e; break;
		case 0x11: slot = 0x13e; break;
		case 0x12: slot = 0x13f; break;
		case 0x13: slot = 0x139; break;
		case 0x14:
			node->_86B4B0(0x3e);
			node->_86B4B0(0x3f);
			SetParamWord(node, 0x10c, 0x140);
			SetParamWord(node, 0x110, 0);
			return;
		default: hit = false; break;
		}
		if (hit)
		{
			node->_86B4B0(0x3e);
			SetParamWord(node, 0x10c, slot);
		}
	}

	// Native 0x769270 (script-local helper (thread, 0)).
	// Purpose: debug-console mouse-delta readout: read the two
	// control positions (Cache254 params+0x2C node's params+0xC4/
	// 0xC8 words) from the Cache254 params+0xD0 ControlSetup,
	// draw the debug text box at {20,20,30,2,12}, print the
	// formatted "MouseDeltaX/Y, x_id/y_id" text, free it, and
	// move the current node's params+0xD0 node to (mx,my,0,0).
	// Bails when the thread gains a saved callstack after either
	// control read.
	static void Helper_769270(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
		Node* const setupNode = ParamNode(cache254, 0x2c);
		const uint32_t setupWord = ParamWord(cache254, 0xd0);
		const bool haveSetup = setupWord && IsRegisteredNode((Node*)(uintptr_t)setupWord);
		const int xid = (int)ParamWord(setupNode, 0xc4);
		const float mx = haveSetup
			? (float)((master_control_save_ctrl*)(void*)(uintptr_t)setupWord)->GetControlPos_Impl_925170(xid) : 0.0f;
		if (t && t->HasSavedCallStack())
			return;
		const int yid = (int)ParamWord(setupNode, 0xc8);
		const float my = haveSetup
			? (float)((master_control_save_ctrl*)(void*)(uintptr_t)setupWord)->GetControlPos_Impl_925170(yid) : 0.0f;
		if (t && t->HasSavedCallStack())
			return;
		uint32_t boxBuf[6] = { 0, 20, 20, 30, 2, 12 };
		if (tBuiltin)
			tBuiltin->DebugConsoleTextBox((int*)boxBuf);
		uint32_t formatted = FormatMouse_485E20(mx, my, xid, yid);
		if (tBuiltin)
			tBuiltin->DebugConsolePrint((int*)&formatted);
		ReleaseOwnedString(formatted);
		if (Node* const target = ParamNode(node, 0xd0))
			target->SetPos(Vector4f(mx, my, 0.0f, 0.0f));
	}

	// Native 0x769C50 (script-local helper (thread, 0)).
	// Purpose: highlight the selected save-slot entry: walk the
	// params+0x40 entity list (Global[65], journal 0xB per entry
	// and per pass); the entry whose index equals params+0x34
	// gets the warm text colour (0.8,0.14,0,0), the cursor node
	// (params+0x14) is sized {704,26,1,0} (Sprite SetSpriteSize
	// @0x8F3AA0) and moved to (49, entryY-6,0,0), all other
	// entries get colour (0,0,0,0).
	static void Helper_769C50(ScriptThread*, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		node->_86B4B0(0xb);
		if (ListCountWord(ParamWord(node, 0x40), 65) - 1 < 1)
			return;
		for (int i = 1;; ++i)
		{
			node->_86B4B0(0xb);
			Node* const elem = (Node*)(uintptr_t)ListIndexWord(ParamWord(node, 0x40), 65, i);
			if ((uint32_t)i == ParamWord(node, 0x34))
			{
				if (elem && EntityType::IsParentOf(tTextBox, elem))
					static_cast<TextBox*>(elem)->SetTextColor(ColorRGB(0.8f, 0.14f, 0.0f, 0.0f));
				if (Node* const cursor = ParamNode(node, 0x14))
				{
					if (EntityType::IsParentOf(tSprite, cursor))
						static_cast<Sprite*>(cursor)->SetSpriteSize(Vector4f(704.0f, 26.0f, 1.0f, 0.0f));
					Vector4f pos;
					if (elem)
						elem->GetPos(pos);
					cursor->SetPos(Vector4f(49.0f, pos.y - 6.0f, 0.0f, 0.0f));
				}
			}
			else if (elem && EntityType::IsParentOf(tTextBox, elem))
			{
				static_cast<TextBox*>(elem)->SetTextColor(ColorRGB(0.0f, 0.0f, 0.0f, 0.0f));
			}
			node->_86B4B0(0xb);
			if (i + 1 > ListCountWord(ParamWord(node, 0x40), 65) - 1)
				break;
		}
	}

	// Native 0x769530 (script-local helper called from
	// State_769950 with (thread, 0)). Purpose: rebuild the save
	// slot text/index lists for slots starting at the
	// params+0x48 poll-0x16 flag (ebx = poll!=1, then counting
	// to 0xB): clear params+0x54 (Global[216]), refill the four
	// slot lists via Helper_7688F0, then per slot probe
	// TriggerScript(0x4A,0x10C,{params+0x3C,slot}) on the
	// params+0x38 node; nonzero slots journal the slot text id
	// (params+0x10C = 1 or 0x58), append it to params+0x54, fetch
	// the slot label via TriggerScript(0x53,0x115,...) and store
	// "<label> -" into the params+0x58 string list, then either
	// (TriggerScript(0x49,0x10B) zero) remap via Helper_768A40 on
	// the params+0x44 poll-0 word and fill the index lists, or
	// blank them ("", -1). Zero slots pick params+0x10C from
	// poll-0x16/params+0xEC (0xC5 or 0x10F) and append it.
	static void Helper_769530(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		node->_86B4B0(0x10);
		ListClearWord(ParamWord(node, 0x54), 216);
		ScriptThread::CurrentScriptNode = node;
		Helper_7688F0(t, nullptr);
		if (t && t->HasSavedCallStack())
			return;
		uint32_t poll16 = 0;
		PollEntityProp(ParamNode(node, 0x48), 0x16, poll16);
		int slot = poll16 != 1 ? 1 : 0;
		for (;;)
		{
			Node* const n38 = ParamNode(node, 0x38);
			uint32_t buf[3] = { 0, ParamWord(node, 0x3c), (uint32_t)slot };
			if (n38)
				n38->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
			if (buf[0] == 0)
			{
				uint32_t p = 0;
				PollEntityProp(ParamNode(node, 0x48), 0x16, p);
				if (p != 0)
				{
					uint32_t p2 = 0;
					PollEntityProp(ParamNode(node, 0x48), 0x16, p2);
					if (p2 == 1)
					{
						node->_86B4B0(0x3e);
						SetParamWord(node, 0x10c, 0xc5);
					}
				}
				else if (ParamWord(node, 0xec) == 1)
				{
					node->_86B4B0(0x3e);
					SetParamWord(node, 0x10c, 0xc5);
				}
				else
				{
					node->_86B4B0(0x3e);
					SetParamWord(node, 0x10c, 0x10f);
				}
				node->_86B4B0(0x10);
				ListPushWord(ParamWord(node, 0x54), ParamWord(node, 0x10c), 216);
			}
			else
			{
				node->_86B4B0(0x3e);
				SetParamWord(node, 0x10c, slot != 0 ? 0x58 : 1);
				node->_86B4B0(0x10);
				ListPushWord(ParamWord(node, 0x54), ParamWord(node, 0x10c), 216);
				node->_86B4B0(0x11);
				uint32_t buf2[4] = { 0, 0, ParamWord(node, 0x3c), (uint32_t)slot };
				if (n38)
					n38->TriggerScript(0x53, 0x115, (const uint8_t*)buf2);
				uint32_t formatted = FormatDash_485E20((const char*)(uintptr_t)buf2[0]);
				ListAssignWord(ParamWord(node, 0x58), 50, slot, formatted);
				ReleaseOwnedString(formatted);
				if (t && t->HasSavedCallStack())
					return;
				uint32_t buf3[4] = { 0, ParamWord(node, 0x3c), (uint32_t)slot, ParamWord(node, 0x44) };
				if (n38)
					n38->TriggerScript(0x47, 0x109, (const uint8_t*)buf3);
				if (t && t->HasSavedCallStack())
					return;
				node->_86B4B0(0x3f);
				SetParamWord(node, 0x110, 0x1e);
				uint32_t buf4[1] = { 0 };
				if (n38)
					n38->TriggerScript(0x49, 0x10b, (const uint8_t*)buf4);
				if (buf4[0] == 0)
				{
					uint32_t p0 = 0;
					PollEntityProp(ParamNode(node, 0x44), 0, p0);
					uint32_t pb[1] = { p0 };
					ScriptThread::CurrentScriptNode = node;
					Helper_768A40(t, (int*)pb);
					if (t && t->HasSavedCallStack())
						return;
					node->_86B4B0(0x14);
					ListAssignWord(ParamWord(node, 0x64), 216, slot, ParamWord(node, 0x110));
					node->_86B4B0(0x12);
					ListAssignWord(ParamWord(node, 0x5c), 216, slot, ParamWord(node, 0x10c));
					node->_86B4B0(0x13);
					uint32_t p1 = 0;
					PollEntityProp(ParamNode(node, 0x44), 1, p1);
					ListAssignWord(ParamWord(node, 0x60), 216, slot, p1);
				}
				else
				{
					node->_86B4B0(0x11);
					ListAssignWord(ParamWord(node, 0x58), 50, slot, (uint32_t)(uintptr_t)"");
					node->_86B4B0(0x14);
					ListAssignWord(ParamWord(node, 0x64), 216, slot, 0xffffffff);
					node->_86B4B0(0x12);
					ListAssignWord(ParamWord(node, 0x5c), 216, slot, 0xffffffff);
					node->_86B4B0(0x13);
					ListAssignWord(ParamWord(node, 0x60), 216, slot, 0xffffffff);
				}
			}
			++slot;
			if (slot >= 0xb)
				break;
		}
	}

	// Native 0x769970 (field_60; thread handler for methods
	// 0x13A/0x13B/0x161/0x1DA/0x1E7/0x3A5/0x3AF/0x3BD/0x3BE/0x3C0/
	// 0x3C1, AddLocal x1: local0 tINTEGER), 0x769970-0x7699E7 ret.
	// Purpose: park thread handler for the save controller:
	// state 0 adjusts the stack by 1 and parks (state 1, Sleeping
	// set / SleepRealTime clear, scene-time read, deadline -1);
	// states 1/2 gate pop(2) (-1 pops with the stack-size
	// decrement, 1 returns, else parks); other states pop.
	static void Proc_769970(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl] thread 0x769970\n");
		const int state = t->CurrentStackState();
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
			t->DecrementStackSize();
			t->PopFromCallstack();
			return;
		}
		t->SetCurrentStackState(1);
		t->SetSleepFlags(true, false);
		t->GetSceneTime();
		t->SetSleepUntil(-1);
	}

	// Native 0x767A00 (thread handler for 0x271/0x3A0/0x3A2/0x3A6/
	// 0x3A7/0x3A8/0x3A9/0x3AA/0x3AB/0x3B3/0x3B8, AddLocal x1 null),
	// 0x767A00-0x767A64 (tail jmp PopFromCallstack). Purpose:
	// park thread handler (no stack-size adjustment, null local):
	// state 0 parks; states 1/2 gate pop(2) (-1/-other pops/parks
	// as in Proc_769970 but without the stack decrement, 1
	// returns); other states pop.
	static void Proc_767A00(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl] thread 0x767a00\n");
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

	// Native 0x769430 (local-only proc installed by
	// State_769A40's StoreMethodInformation; AddLocal x1 null),
	// 0x769430-0x7694D6 (tail jmp PopFromCallstack), jump table
	// @0x7694DC states 0..4 -> 7694AF, 76944E x2, 769495 x2.
	// Purpose: chain into Proc_767A00: state 0 installs
	// Proc_767A00 via PushToCallStack (Global[175] @0xA3BA60) and
	// returns; states 1/2 gate pop(2) then frame-wait park
	// (state 3); states 3/4 gate pop(4) then the install block.
	static void Proc_769430(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl] thread 0x769430\n");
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
		t->PushToCallStack(&Proc_767A00, 0, node, (void*)GlobalScriptsArray[175]);
	}

	// Native 0x767890 (local-only proc, AddLocal x1 null),
	// 0x767890-0x7679E6 ret, jump table @0x7679E8 states 0..5 ->
	// 7678AE, 767937, 767976 x2, 7679C1 x2. Purpose: fade-in
	// driver for the Cache params+0x314 node: state 0 pops when
	// that node IsDisabled, else sets its property 0x28 to 1.0
	// and sends -5 {node, 0.3f} to the Cache254 params+0x60 node,
	// then gate(1) sleeps 0.3s (state 2); states 2/3 gate(3) then
	// frame-wait park (state 4); states 4/5 gate(5) then pop.
	static void Proc_767890(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl] thread 0x767890\n");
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
		if (state < 0 || state > 5)
		{
			popTail();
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
			popTail();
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
				popTail();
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

	// Native 0x7699F0 (method id 0x13A, thread Proc_769970).
	// Purpose: locate the "PC_SaveCtrl" node under the current
	// node (FindNode_Impl), journal 0xD on the current node and
	// store the found word in params+0x48; Decrease tail.
	static void State_7699F0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x7699f0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		int fa[2] = { 0, (int)(uintptr_t)"PC_SaveCtrl" };
		if (node)
			node->FindNode_Impl(fa);
		if (node)
			node->_86B4B0(0xd);
		SetParamWord(node, 0x48, (uint32_t)fa[0]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x769A40 (method id 0x161, thread Proc_769970).
	// Purpose: when params+0x120 is clear, install Proc_769430
	// over Proc_769970 via StoreMethodInformation @0x48CE10
	// (a2=0; CurrentScriptNode, Global[175]); Decrease tail.
	static void State_769A40(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x769a40\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x120) == 0 && t)
			t->StoreMethodInformation(&Proc_769970, 0, &Proc_769430, node,
			                          (Scriptbaked*)GlobalScriptsArray[175]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x769A80 (method id 0x1DA, thread Proc_769970).
	// Purpose: apply the Cache params+0x398 node's poll-8 mode as
	// the screen resolution (Helper_4AB940 under Cache as
	// CurrentScriptNode, left set as native), then copy its
	// poll-9 float into tBuiltin SetLodFactor; Decrease tail.
	// Bails to Decrease when the thread gains a saved callstack.
	static void State_769A80(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x769a80\n");
		Node* const cache398 = ParamNode(CacheScriptNode, 0x398);
		uint32_t mode = 0;
		PollEntityProp(cache398, 8, mode);
		ScriptThread::CurrentScriptNode = CacheScriptNode;
		Helper_4AB940(t, (int*)&mode);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		uint32_t lodBits = 0;
		PollEntityProp(cache398, 9, lodBits);
		float lod;
		std::memcpy(&lod, &lodBits, sizeof(lod));
		if (tBuiltin)
			tBuiltin->SetLodFactor(&lod);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x769B10 (method id 0x1E7, thread Proc_769970).
	// Purpose: empty state; DecreaseStateMessageCount tail only.
	static void State_769B10(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x769b10\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x767AD0 (method id 0x271, thread Proc_767A00).
	// Purpose: TriggerGlobalScript(0x271, nullptr) on the
	// params+0x48 node; Decrease tail jmp.
	static void State_767AD0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x767ad0\n");
		if (Node* const target = ParamNode(ScriptThread::CurrentScriptNode, 0x48))
			target->TriggerGlobalScript(0x271, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x769B20 (method id 0x3A5, thread Proc_769970).
	// Purpose: run Helper_767B10 (slot probe sweep);
	// Decrease tail jmp.
	static void State_769B20(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x769b20\n");
		Helper_767B10(t, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x769950 (method id 0x3A7, thread Proc_767A00).
	// Purpose: run Helper_769530 (slot text/list rebuild);
	// Decrease tail jmp.
	static void State_769950(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x769950\n");
		Helper_769530(t, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x767A70 (method id 0x3A9, thread Proc_767A00).
	// Purpose: clone the Global[216] list(word) merge of
	// params+0x20 (ListType Clone @0x8717D0 self-clone on a word
	// copy, journal 0x3 before), Delete the old params+0x1C list
	// (@0x8718D0, journal 0x2 before) and store the clone in
	// params+0x1C; Decrease call tail.
	static void State_767A70(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x767a70\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(3);
		uint32_t word = ParamWord(node, 0x20);
		DataType* const listType = (DataType*)GlobalScriptsArray[216];
		if (listType)
			listType->Clone((const int*)&word, (int*)&word);
		if (node)
			node->_86B4B0(2);
		if (listType && node && node->m_Parameters)
			listType->Delete((char*)&node->m_Parameters[0x1c / 4]);
		SetParamWord(node, 0x1c, word);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x769510 (method id 0x3AA, thread Proc_767A00).
	// Purpose: run Helper_767BB0 (params+0x88..0xA4 disable
	// sweep under Common); Decrease tail jmp.
	static void State_769510(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x769510\n");
		Helper_767BB0(t, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x769C20 (method id 0x3AF, thread Proc_769970).
	// Purpose: run Helper_768A40 with buf={*args word} (slot-kind
	// text-id remap); Decrease tail jmp.
	static void State_769C20(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl] state 0x769c20\n");
		uint32_t buf[1] = { ArgWord(args) };
		Helper_768A40(t, (int*)buf);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x767AF0 (method id 0x3B3, thread Proc_767A00).
	// Purpose: TriggerGlobalScript(0x3B3, nullptr) on the
	// params+0x48 node; Decrease tail jmp.
	static void State_767AF0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x767af0\n");
		if (Node* const target = ParamNode(ScriptThread::CurrentScriptNode, 0x48))
			target->TriggerGlobalScript(0x3b3, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7694F0 (method id 0x3B8, thread Proc_767A00).
	// Purpose: run Helper_767D30 (params+0x90/0xA0 enable pair
	// under Common); Decrease tail jmp.
	static void State_7694F0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x7694f0\n");
		Helper_767D30(t, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x769C00 (method id 0x3BE, thread Proc_769970).
	// Purpose: TriggerGlobalScript(0x3B4, nullptr) on the
	// params+0x48 node; Decrease tail jmp.
	static void State_769C00(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x769c00\n");
		if (Node* const target = ParamNode(ScriptThread::CurrentScriptNode, 0x48))
			target->TriggerGlobalScript(0x3b4, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x769B40 (method id 0x3C0, thread Proc_769970).
	// Purpose: TriggerGlobalScript(0x3BE, {current node}) on the
	// current node itself; Decrease call tail.
	static void State_769B40(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x769b40\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { (uint32_t)(uintptr_t)node };
		if (node)
			node->TriggerGlobalScript(0x3be, buf);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x769B70 (method id 0x3C1, thread Proc_769970).
	// Purpose: probe the params+0x38 node with
	// TriggerScript(0x4A,0x10C,{params+0x3C,0xB}); on a nonzero
	// result, ask the Cache params+0x398 node with
	// TriggerScript(4,4,{params+0x38,params+0x3C,0xB}) and store
	// its result word in local0; Decrease call tail.
	static void State_769B70(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x769b70\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t buf[3] = { 0, ParamWord(node, 0x3c), 0xb };
			if (Node* const target = ParamNode(node, 0x38))
				target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
			if (buf[0] != 0)
			{
				uint32_t buf2[4] = { 0, ParamWord(node, 0x38), ParamWord(node, 0x3c), 0xb };
				if (Node* const cache398 = ParamNode(CacheScriptNode, 0x398))
					cache398->TriggerScript(4, 4, (const uint8_t*)buf2);
				if (t)
					t->CurrentLocalSlot(0) = (int)buf2[0];
			}
		}
		if (t)
			t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_save_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x769970 at 0x775C88 in native ctor 0x775C40.
		inst->SetField60(&Proc_769970);

		inst->AddMember(0xc1a, nullptr, 0);
		inst->AddMember(0xc06, nullptr, 0);
		inst->AddMember(0xc04, nullptr, 0);
		inst->AddMember(0xc1b, nullptr, 0);
		inst->AddMember(0xc1c, (char*)"0", 0);
		inst->AddMember(0xc1d, (char*)"15", 0);
		inst->AddMember(0xc1e, nullptr, 0);
		inst->AddMember(0xc1f, nullptr, 0);
		inst->AddMember(0xc05, (char*)"1", 0);
		inst->AddMember(0xb62, nullptr, 0);
		inst->AddMember(0xb61, nullptr, 0);
		inst->AddMember(0xc07, nullptr, 0);
		inst->AddMember(0xbfa, nullptr, 0);
		inst->AddMember(0x8d8, nullptr, 0);
		inst->AddMember(0xc03, (char*)"0", 0);
		inst->AddMember(0xc20, nullptr, 0);
		inst->AddMember(0xc0e, nullptr, 0);
		inst->AddMember(0xc21, nullptr, 0);
		inst->AddMember(0xc22, nullptr, 0);
		inst->AddMember(0xc23, nullptr, 0);
		inst->AddMember(0xc24, nullptr, 0);
		inst->AddMember(0xc25, nullptr, 0);
		inst->AddMember(0xc26, nullptr, 0);
		inst->AddMember(0xc27, nullptr, 0);
		inst->AddMember(0xc28, nullptr, 0);
		inst->AddMember(0xc29, nullptr, 0);
		inst->AddMember(0xc2a, nullptr, 0);
		inst->AddMember(0xc02, nullptr, 0);
		inst->AddMember(0xc2b, nullptr, 0);
		inst->AddMember(0xc2c, nullptr, 0);
		inst->AddMember(0xc2d, nullptr, 0);
		inst->AddMember(0xc2e, nullptr, 0);
		inst->AddMember(0xc2f, nullptr, 0);
		inst->AddMember(0xc30, nullptr, 0);
		inst->AddMember(0xc31, nullptr, 0);
		inst->AddMember(0xc32, nullptr, 0);
		inst->AddMember(0xc33, nullptr, 0);
		inst->AddMember(0xc18, nullptr, 0);
		inst->AddMember(0xc34, nullptr, 0);
		inst->AddMember(0xc35, nullptr, 0);
		inst->AddMember(0xc36, nullptr, 0);
		inst->AddMember(0xc37, nullptr, 0);
		inst->AddMember(0xc38, nullptr, 0);
		inst->AddMember(0xc39, nullptr, 0);
		inst->AddMember(0xc3a, nullptr, 0);
		inst->AddMember(0xc3b, nullptr, 0);
		inst->AddMember(0xbfd, nullptr, 0);
		inst->AddMember(0xc3c, nullptr, 0);
		inst->AddMember(0xc08, nullptr, 0);
		inst->AddMember(0xc09, nullptr, 0);
		inst->AddMember(0xc0a, nullptr, 0);
		inst->AddMember(0xc3d, nullptr, 0);
		inst->AddMember(0xc3e, nullptr, 0);
		inst->AddMember(0xc3f, nullptr, 0);
		inst->AddMember(0xc0d, nullptr, 0);
		inst->AddMember(0xc40, nullptr, 0);
		inst->AddMember(0xc41, nullptr, 0);
		inst->AddMember(0xc42, nullptr, 0);
		inst->AddMember(0xbff, nullptr, 0);
		inst->AddMember(0xc43, nullptr, 0);
		inst->AddMember(0xc44, nullptr, 0);
		inst->AddMember(0xc45, nullptr, 0);
		inst->AddMember(0xc14, (char*)"0", 0);
		inst->AddMember(0xc13, (char*)"0", 0);
		inst->AddMember(0xb36, nullptr, 0);
		inst->AddMember(0xc19, (char*)"true", 0);
		inst->AddMember(0xc46, nullptr, 0);
		inst->AddMember(0xc47, nullptr, 0);
		inst->AddMember(0xc48, (char*)"false", 0);
		inst->AddMember(0xc49, (char*)"0", 0);
		inst->AddMember(0xc4a, (char*)"-1", 0);
		inst->AddMember(0xc4b, (char*)"114.000000", 0);
		inst->AddMember(0xc4c, (char*)"537.000000", 0);
		inst->AddMember(0xc4d, (char*)"22.000000", 0);
		//	Registrations from native ctor 0x775C40 (26 methods,
		//	21 locals in native order; field_60 0x769970 above).
		//	Ported: 15 methods and 4 locals below. Remaining
		//	11 methods (0x13B, 0x3A0, 0x3A2, 0x3A6, 0x3A8, 0x3AB,
		//	0x3BD, 0x3C2 x2, 0x3C3 x2) and 17 locals (0x770AC0 x1,
		//	0x76A7C0 x8, 0x7718B0 x8) stay TODO (see file header).
		inst->AddMethod(0x13a, &Proc_769970, &State_7699F0);
		inst->AddMethod(0x161, &Proc_769970, &State_769A40);
		inst->AddMethod(0x1da, &Proc_769970, &State_769A80);
		inst->AddMethod(0x1e7, &Proc_769970, &State_769B10);
		inst->AddMethod(0x271, &Proc_767A00, &State_767AD0);
		inst->AddMethod(0x3a5, &Proc_769970, &State_769B20);
		inst->AddMethod(0x3a7, &Proc_767A00, &State_769950);
		inst->AddMethod(0x3a9, &Proc_767A00, &State_767A70);
		inst->AddMethod(0x3aa, &Proc_767A00, &State_769510);
		inst->AddMethod(0x3af, &Proc_769970, &State_769C20);
		inst->AddMethod(0x3b3, &Proc_767A00, &State_767AF0);
		inst->AddMethod(0x3b8, &Proc_767A00, &State_7694F0);
		inst->AddMethod(0x3be, &Proc_769970, &State_769C00);
		inst->AddMethod(0x3c0, &Proc_769970, &State_769B40);
		inst->AddMethod(0x3c1, &Proc_769970, &State_769B70);

		inst->AddLocal(&Proc_769970, tINTEGER);
		inst->AddLocal(&Proc_769430, nullptr);
		inst->AddLocal(&Proc_767890, nullptr);
		inst->AddLocal(&Proc_767A00, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

master_control_save_ctrl::Create();
