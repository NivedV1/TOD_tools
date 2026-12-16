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
// 0x769530. Part 2 adds the remaining 11 method states (0x13B,
// 0x3BD, 0x3A0, 0x3A2, 0x3A6, 0x3A8, 0x3AB, 0x3C2/0x3C3 xC/D),
// local proc 0x770AC0, both 40/33-state thread machines
// (0x76A7C0, 0x7718B0), states 0x76BC70/0x76C420/0x772CC0/
// 0x775280, and helpers 0x767E00, 0x769E10, 0x76A3E0, 0x76CDB0,
// 0x76D710, 0x76D9D0, 0x771150, 0x771380, 0x771620 (+0x4AB1D0).
// StoreMethodInformation wrappers verified in GOG:
// 0x48CE10 forwards with a2=0 and 0x48CDF0 with a2=-1 into
// 0x48CD70; both are modelled with the repo StoreMethodInformation
// decreasing-only convention used by master_control_load_ctrl.
// ListType PerformOperation/Clone/Delete args are pointers to
// words in this port (see List*Word helpers below).
//
// TODO: nothing outstanding in this file (26/26 methods, 21/21
// locals, both thread machines). field_60 (0x769970) is ported
// above.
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

	// Purpose: native 0x86A6A0 GetScriptEntityPropertyValue poll
	// (node method; out zeroed first, PollEntityProp precedent).
	static void PollScriptProp(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && IsRegisteredNode(node))
			node->GetScriptEntityPropertyValue((int)propertyIndex, (uint8_t*)&out);
	}
	// Purpose: native 0x86A0E0 HasProperty("text_color") test on a
	// node (args {out, name}); false when node unusable.
	static bool HasTextColorProp(Node* node)
	{
		if (!node || !IsRegisteredNode(node))
			return false;
		int ga[2] = { 0, (int)(uintptr_t)"text_color" };
		node->HasProperty(ga);
		return ga[0] != 0;
	}
	// Purpose: four-word 0x869E80 property poll (ColorRGB buffer)
	// on a node; zeroed first.
	static void PollEntityProp4(Node* node, const uint32_t propertyIndex, uint32_t out4[4])
	{
		out4[0] = out4[1] = out4[2] = out4[3] = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)out4);
	}
	// Purpose: apply a polled colour buffer to the text-colour
	// node (State_76C420/0x775280 colour branch): sprite RGB
	// setters x4 when the node lacks "text_color", else the
	// TextBox text colour. Guards mirror Helper_769C50.
	static void ApplyPolledColor(Node* node, const uint32_t propIndex)
	{
		if (!node)
			return;
		const bool hasTextColor = HasTextColorProp(node);
		for (int rep = 0; rep < 4; ++rep)
		{
			uint32_t buf[4] = {};
			PollEntityProp4(node, propIndex, buf);
			if (hasTextColor)
			{
				if (EntityType::IsParentOf(tTextBox, node))
					static_cast<TextBox*>(node)->SetTextColor(*reinterpret_cast<const ColorRGB*>(buf));
				return;
			}
			if (EntityType::IsParentOf(tSprite, node))
			{
				Sprite* const spr = static_cast<Sprite*>(node);
				const ColorRGB col = *reinterpret_cast<const ColorRGB*>(buf);
				switch (rep)
				{
				case 0: spr->SetColorRGB1(col); break;
				case 1: spr->SetColorRGB2(col); break;
				case 2: spr->SetColorRGB3(col); break;
				default: spr->SetColorRGB4(col); break;
				}
			}
			if (hasTextColor)
				return;
		}
	}
	// Purpose: ListType op7 find-index on the Global[65] entity
	// list (key word in, index out; repo pp convention from
	// character_bone_ctrl Helper_5146A0).
	static int ListFindIndex65(const uint32_t listWord, const uint32_t keyWord)
	{
		int key = (int)keyWord;
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return -1;
		int* pp[2] = { &key, (int*)&word };
		listType->PerformOperation(7, pp);
		return key;
	}
	// Purpose: native 0x86A6C0 CallPropertySetter(0x28, &1.0f)
	// on a node (fade-in property); null-guarded.
	static void SetProp28One(Node* node)
	{
		if (!node || !IsRegisteredNode(node))
			return;
		const float one = 1.0f;
		node->CallPropertySetter(0x28, &one);
	}
	// Purpose: SendScript(-19, {0x5A, 0x3F000000=0.5f}) click
	// sound send to the Cache254 params+0x3C node (slot-change
	// helpers @0x771380/@0x771620/@0x76BC70/@0x772CC0 idiom).
	static void SendClickSound()
	{
		const float half = 0.5f;
		uint32_t buf[2] = { 0x5a, 0 };
		buf[1] = *reinterpret_cast<const uint32_t*>(&half);
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -19, buf);
	}
	// Purpose: (float)TextBox GetStringWidth (@8FE040) + 1.0f
	// on the params+0x9C node (thread-machine sprite sizing).
	static float StringWidthPlus1(Node* node)
	{
		if (node && EntityType::IsParentOf(tTextBox, node))
			return (float)static_cast<TextBox*>(node)->GetStringWidth() + 1.0f;
		return 1.0f;
	}
	// Purpose: native 0x60FA50 TextBox SetTextSlotIndex on a node
	// (guarded like Helper_769C50's text-colour sets).
	static void SetTextSlot(Node* node, const int slotIndex)
	{
		if (node && EntityType::IsParentOf(tTextBox, node))
			static_cast<TextBox*>(node)->SetTextSlotIndex(slotIndex);
	}

	// Purpose: node flags word at native +0xD8 (771150/76D710
	// bitfield reads), or 0 for an unusable node.
	static uint32_t FlagsWordD8(Node* node)
	{
		return (node && IsRegisteredNode(node))
			? *reinterpret_cast<const uint32_t*>((const char*)node + 0xd8) : 0;
	}
	// Purpose: native @0x485E20 "%i" formatter model (owned
	// string of a decimal int, for Helper_76D710).
	static uint32_t FormatInt_485E20(const int value)
	{
		char tmp[32] = {};
		std::snprintf(tmp, sizeof(tmp), "%i", value);
		return OwnedStrdup(tmp);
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

	// Native 0x769E10 (script-local helper (thread, 0), called
	// from State_76A7A0 and Proc_770AC0). Purpose: disable-flag
	// sweep (@62E140 under CommonScriptNode, bailing on a gained
	// saved callstack) over: Helper_767BB0 first, then the
	// params+0x40 entity list (journal 0xB), the params+0x68
	// list twice (journal 0x15), params+0x14, +0xD0, +0x80,
	// +0x84, +0xA8..+0xC4, +0xC8 (200), the params+0x6C list
	// (journal 0x16) plus its last element, then +0x70, +0x78,
	// +0x74, +0x7C; finally clone params+0x20 (Global[216]
	// Clone, journal 0x3), Delete params+0x1C (journal 0x2) and
	// store the clone in params+0x1C. Each list pass journals
	// its marker before the loop, per element and after each
	// increment, element indices 0..count-1.
	static void Helper_769E10(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		ScriptThread::CurrentScriptNode = node;
		Helper_767BB0(t, nullptr);
		if (t && t->HasSavedCallStack())
			return;
		auto disableList = [&](const unsigned listOff, const int marker) -> bool {
			node->_86B4B0(marker);
			if (ListCountWord(ParamWord(node, listOff), 65) - 1 < 0)
				return true;
			for (int i = 0;; ++i)
			{
				node->_86B4B0(marker);
				int slot = (int)ListIndexWord(ParamWord(node, listOff), 65, i);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(t, &slot);
				if (t && t->HasSavedCallStack())
					return false;
				node->_86B4B0(marker);
				if (i + 1 > ListCountWord(ParamWord(node, listOff), 65) - 1)
					break;
			}
			return true;
		};
		auto disableOne = [&](const unsigned off) -> bool {
			int slot = (int)ParamWord(node, off);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
			return !(t && t->HasSavedCallStack());
		};
		if (!disableList(0x40, 0xb))
			return;
		if (!disableList(0x68, 0x15))
			return;
		if (!disableList(0x68, 0x15))
			return;
		static const unsigned singles[] = { 0x14, 0xd0, 0x80, 0x84, 0xa8, 0xac, 0xb0, 0xb4, 0xb8, 0xbc, 0xc0, 0xc4, 0xc8 };
		for (unsigned off : singles)
			if (!disableOne(off))
				return;
		if (!disableList(0x6c, 0x16))
			return;
		node->_86B4B0(0x16);
		node->_86B4B0(0x16);
		{
			const int lastIdx = ListCountWord(ParamWord(node, 0x6c), 65) - 1;
			int slot = (int)ListIndexWord(ParamWord(node, 0x6c), 65, lastIdx);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
			if (t && t->HasSavedCallStack())
				return;
		}
		static const unsigned tail[] = { 0x70, 0x78, 0x74, 0x7c };
		for (unsigned off : tail)
			if (!disableOne(off))
				return;
		node->_86B4B0(3);
		uint32_t word = ParamWord(node, 0x20);
		DataType* const listType = (DataType*)GlobalScriptsArray[216];
		if (listType)
			listType->Clone((const int*)&word, (int*)&word);
		node->_86B4B0(2);
		if (listType && node->m_Parameters)
			listType->Delete((char*)&node->m_Parameters[0x1c / 4]);
		SetParamWord(node, 0x1c, word);
	}

	// Native 0x76A3E0 (script-local helper (thread, 0), called
	// from State_76A760 and Proc_770AC0). Purpose: when the
	// thread has no saved callstack, TriggerGlobalScript(0x3BA)
	// then (0x3BB when still clear) on the current node, then
	// the same disable sweep as Helper_769E10 over the
	// params+0x40 list (journal 0xB) and the clone swap
	// (journal 0x3/0x2), params+0x14, +0xD0, the params+0x68
	// list (0x15), params+0x6C last element (0x16 x2), +0x70,
	// +0x78, +0x74, +0x7C, and -- only when params+0x50==1 --
	// +0x80, +0x84.
	static void Helper_76A3E0(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		node->TriggerGlobalScript(0x3ba, nullptr);
		if (!t || !t->HasSavedCallStack())
		{
			node->TriggerGlobalScript(0x3bb, nullptr);
			if (!t || !t->HasSavedCallStack())
			{
				auto disableList = [&](const unsigned listOff, const int marker) -> bool {
					node->_86B4B0(marker);
					if (ListCountWord(ParamWord(node, listOff), 65) - 1 < 0)
						return true;
					for (int i = 0;; ++i)
					{
						node->_86B4B0(marker);
						int slot = (int)ListIndexWord(ParamWord(node, listOff), 65, i);
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E140(t, &slot);
						if (t && t->HasSavedCallStack())
							return false;
						node->_86B4B0(marker);
						if (i + 1 > ListCountWord(ParamWord(node, listOff), 65) - 1)
							break;
					}
					return true;
				};
				auto disableOne = [&](const unsigned off) -> bool {
					int slot = (int)ParamWord(node, off);
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(t, &slot);
					return !(t && t->HasSavedCallStack());
				};
				if (!disableList(0x40, 0xb))
					return;
				node->_86B4B0(3);
				uint32_t word = ParamWord(node, 0x20);
				DataType* const listType = (DataType*)GlobalScriptsArray[216];
				if (listType)
					listType->Clone((const int*)&word, (int*)&word);
				node->_86B4B0(2);
				if (listType && node->m_Parameters)
					listType->Delete((char*)&node->m_Parameters[0x1c / 4]);
				SetParamWord(node, 0x1c, word);
				if (!disableOne(0x14))
					return;
				if (!disableOne(0xd0))
					return;
				if (!disableList(0x68, 0x15))
					return;
				node->_86B4B0(0x16);
				node->_86B4B0(0x16);
				{
					int slot = (int)ListIndexWord(ParamWord(node, 0x6c), 65, ListCountWord(ParamWord(node, 0x6c), 65) - 1);
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(t, &slot);
					if (t && t->HasSavedCallStack())
						return;
				}
				static const unsigned tail[] = { 0x70, 0x78, 0x74, 0x7c };
				for (unsigned off : tail)
					if (!disableOne(off))
						return;
				if (ParamWord(node, 0x50) == 1)
				{
					if (!disableOne(0x80))
						return;
					disableOne(0x84);
				}
			}
		}
	}
	// Native 0x76CDB0 (script-local helper (thread, 0), called
	// from State_770A80 and Proc_770AC0). Purpose: save-exit
	// teardown: disable params+0x114 (@62E140 under Common),
	// TriggerGlobalScript(0x171, 0x3BC) on the current node,
	// SendScript(-5, null) to the Cache params+0x264 node,
	// TriggerGlobalScript(0x1EE); property-0x28=1.0 setters on
	// every params+0x6C list element (journal 0x16 per pass),
	// then on params+0x88/+0x8C/+0x90; when params+0x50==0,
	// disable those three; setters on +0x80/+0x84/+0x98/+0x9C/
	// +0xA0; enable +0x80/+0x84 (@62E110); sprite colours
	// {1,1,0,0} x4 on params+0xA8; enable +0xA8..+0xC8 series;
	// journal 0x44, params+0x124=0, sprite colours {1,1,1,0}
	// x4 on +0x90 and x4 on +0x94; enable the params+0x6C list
	// up to count-2 (0x16); finally poll-0x16 on params+0x48:
	// 1 -> slot-index from poll-0xBF7 (84->80, 48->84 nodes),
	// 2 -> 0xBF5, 0 -> 0xBF6, 3 -> slot 0x1C on both. Every
	// step bails when the thread gains a saved callstack.
	static void Helper_76CDB0(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		auto bail = [&]() { return t && t->HasSavedCallStack(); };
		auto disableOne = [&](const unsigned off) -> bool {
			int slot = (int)ParamWord(node, off);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
			return !bail();
		};
		auto enableOne = [&](const unsigned off) -> bool {
			int slot = (int)ParamWord(node, off);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
			return !bail();
		};
		if (!disableOne(0x114))
			return;
		node->TriggerGlobalScript(0x171, nullptr);
		if (bail())
			return;
		node->TriggerGlobalScript(0x3bc, nullptr);
		if (bail())
			return;
		SendScript(ParamNode(CacheScriptNode, 0x264), -5, nullptr);
		if (bail())
			return;
		node->TriggerGlobalScript(0x1ee, nullptr);
		if (bail())
			return;
		node->_86B4B0(0x16);
		if (ListCountWord(ParamWord(node, 0x6c), 65) - 1 >= 0)
		{
			for (int i = 0;; ++i)
			{
				node->_86B4B0(0x16);
				SetProp28One((Node*)(uintptr_t)ListIndexWord(ParamWord(node, 0x6c), 65, i));
				node->_86B4B0(0x16);
				if (i + 1 > ListCountWord(ParamWord(node, 0x6c), 65) - 1)
					break;
			}
		}
		static const unsigned setThree[] = { 0x88, 0x8c, 0x90 };
		for (unsigned off : setThree)
			SetProp28One(ParamNode(node, off));
		if (ParamWord(node, 0x50) == 0)
		{
			for (unsigned off : setThree)
				if (!disableOne(off))
					return;
		}
		static const unsigned setFive[] = { 0x80, 0x84, 0x98, 0x9c, 0xa0 };
		for (unsigned off : setFive)
			SetProp28One(ParamNode(node, off));
		if (!enableOne(0x80))
			return;
		if (!enableOne(0x84))
			return;
		{
			Node* const sprNode = ParamNode(node, 0xa8);
			if (sprNode && EntityType::IsParentOf(tSprite, sprNode))
			{
				Sprite* const spr = static_cast<Sprite*>(sprNode);
				const ColorRGB col(1.0f, 1.0f, 0.0f, 0.0f);
				spr->SetColorRGB1(col);
				spr->SetColorRGB2(col);
				spr->SetColorRGB3(col);
				spr->SetColorRGB4(col);
			}
		}
		static const unsigned enableSeries[] = { 0xa8, 0xac, 0xb0, 0xb4, 0xb8, 0xbc, 0xc0, 0xc4, 0xc8 };
		for (unsigned off : enableSeries)
			if (!enableOne(off))
				return;
		node->_86B4B0(0x44);
		SetParamWord(node, 0x124, 0);
		static const unsigned sprNodes[] = { 0x90, 0x94 };
		for (unsigned off : sprNodes)
		{
			Node* const sprNode = ParamNode(node, off);
			if (sprNode && EntityType::IsParentOf(tSprite, sprNode))
			{
				Sprite* const spr = static_cast<Sprite*>(sprNode);
				const ColorRGB col(1.0f, 1.0f, 1.0f, 0.0f);
				spr->SetColorRGB1(col);
				spr->SetColorRGB2(col);
				spr->SetColorRGB3(col);
				spr->SetColorRGB4(col);
			}
		}
		node->_86B4B0(0x16);
		if (ListCountWord(ParamWord(node, 0x6c), 65) - 2 > -1)
		{
			for (int i = 0;; ++i)
			{
				node->_86B4B0(0x16);
				int slot = (int)ListIndexWord(ParamWord(node, 0x6c), 65, i);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(t, &slot);
				if (bail())
					return;
				node->_86B4B0(0x16);
				if (i + 1 > ListCountWord(ParamWord(node, 0x6c), 65) - 2)
					break;
			}
		}
		uint32_t poll16 = 0;
		PollEntityProp(ParamNode(node, 0x48), 0x16, poll16);
		if (poll16 == 1)
		{
			uint32_t v = 0;
			PollScriptProp(ParamNode(node, 0x84), 0xbf7, v);
			SetTextSlot(ParamNode(node, 0x80), (int)v);
			PollScriptProp(ParamNode(node, 0x48), 0xbf7, v);
			SetTextSlot(ParamNode(node, 0x84), (int)v);
			return;
		}
		PollEntityProp(ParamNode(node, 0x48), 0x16, poll16);
		if (poll16 == 2)
		{
			uint32_t v = 0;
			PollScriptProp(ParamNode(node, 0x84), 0xbf5, v);
			SetTextSlot(ParamNode(node, 0x80), (int)v);
			PollScriptProp(ParamNode(node, 0x48), 0xbf5, v);
			SetTextSlot(ParamNode(node, 0x84), (int)v);
			return;
		}
		PollEntityProp(ParamNode(node, 0x48), 0x16, poll16);
		if (poll16 == 0)
		{
			uint32_t v = 0;
			PollScriptProp(ParamNode(node, 0x84), 0xbf6, v);
			SetTextSlot(ParamNode(node, 0x80), (int)v);
			PollScriptProp(ParamNode(node, 0x48), 0xbf6, v);
			SetTextSlot(ParamNode(node, 0x84), (int)v);
			return;
		}
		PollEntityProp(ParamNode(node, 0x48), 0x16, poll16);
		if (poll16 == 3)
		{
			SetTextSlot(ParamNode(node, 0x80), 0x1c);
			SetTextSlot(ParamNode(node, 0x84), 0x1c);
		}
	}

	// Native 0x76D710 (script-local helper (thread, 0), called
	// from Helper_771150). Purpose: refresh the slot-detail
	// textboxes for entry params+0x34 (index-1): journal 0x11,
	// SetText(params+0x58 list string) on params+0x70;
	// journal 0x12, SetTextSlotIndex(params+0x5C value) on
	// +0x74; journal 0x14, SetTextSlotIndex(params+0x64 value)
	// on +0x78; SetTextSlotIndex(0x7C) on +0x7C; journal 0x13,
	// TriggerScript(0x46,0xD1,{0,"%i" of params+0x60 value}) on
	// +0x7C and release the formatted string. Then the
	// params+0x74 node's flag field (<<5)>>0x15 decides:
	// 0 -> disable +0x70/+0x78; -1 -> disable +0x70, enable
	// +0x78, SetTextSlotIndex(0x140) on +0x78; other -> enable
	// +0x70/+0x78/+0x74/+0x7C (bailing on a gained saved
	// callstack in the -1/other paths); finally disable
	// +0x74 and +0x7C.
	static void Helper_76D710(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		const int idx = (int)ParamWord(node, 0x34) - 1;
		node->_86B4B0(0x11);
		if (Node* const tb70 = ParamNode(node, 0x70))
		{
			if (EntityType::IsParentOf(tTextBox, tb70))
				static_cast<TextBox*>(tb70)->SetText((const char*)(uintptr_t)ListIndexWord(ParamWord(node, 0x58), 50, idx));
		}
		node->_86B4B0(0x12);
		SetTextSlot(ParamNode(node, 0x74), (int)ListIndexWord(ParamWord(node, 0x5c), 216, idx));
		node->_86B4B0(0x14);
		SetTextSlot(ParamNode(node, 0x78), (int)ListIndexWord(ParamWord(node, 0x64), 216, idx));
		SetTextSlot(ParamNode(node, 0x7c), 0x7c);
		node->_86B4B0(0x13);
		{
			uint32_t formatted = FormatInt_485E20((int)ListIndexWord(ParamWord(node, 0x60), 216, idx));
			uint32_t buf[2] = { 0, formatted };
			if (Node* const target = ParamNode(node, 0x7c))
				target->TriggerScript(0x46, 0xd1, (const uint8_t*)buf);
			ReleaseOwnedString(formatted);
		}
		if (t && t->HasSavedCallStack())
			return;
		auto slotOf = [&](const unsigned off) {
			int slot = (int)ParamWord(node, off);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			return slot;
		};
		const int flagField = (int32_t)(FlagsWordD8(ParamNode(node, 0x74)) << 5) >> 0x15;
		if (flagField == 0)
		{
			int slot = slotOf(0x70);
			Helper_62E140(t, &slot);
			if (t && t->HasSavedCallStack())
				return;
			slot = slotOf(0x78);
			Helper_62E140(t, &slot);
			if (t && t->HasSavedCallStack())
				return;
		}
		else if (flagField != -1)
		{
			int slot = slotOf(0x70);
			Helper_62E110(t, &slot);
			if (t && t->HasSavedCallStack())
				return;
			slot = slotOf(0x78);
			Helper_62E110(t, &slot);
			if (t && t->HasSavedCallStack())
				return;
			slot = slotOf(0x74);
			Helper_62E110(t, &slot);
			if (t && t->HasSavedCallStack())
				return;
			slot = slotOf(0x7c);
			Helper_62E110(t, &slot);
			return;
		}
		else
		{
			int slot = slotOf(0x70);
			Helper_62E140(t, &slot);
			if (t && t->HasSavedCallStack())
				return;
			slot = slotOf(0x78);
			Helper_62E110(t, &slot);
			if (t && t->HasSavedCallStack())
				return;
			SetTextSlot(ParamNode(node, 0x78), 0x140);
		}
		int slot = slotOf(0x74);
		Helper_62E140(t, &slot);
		if (t && t->HasSavedCallStack())
			return;
		slot = slotOf(0x7c);
		Helper_62E140(t, &slot);
	}

	// Native 0x771150 (script-local helper (thread, 0), called
	// from Helper_771380/@0x771620 and Thread_7718B0 state 0xD).
	// Purpose: highlight the selected entry (params+0x34,
	// 1-based) of the params+0x68 entity list (journal 0x15 per
	// entry/pass): selected gets colour (0.8,0.14,0,0), the
	// params+0x14 cursor is sized {263,26,1,0} and moved to
	// (49, entryY,0,0); others (0,0,0,0); entries whose flag
	// field (bits 16..26) equals 0xC5 get (0.48,0.28,0.16,0).
	// Restores CurrentScriptNode, then runs Helper_76D710.
	static void Helper_771150(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const saved = node;
		node->_86B4B0(0x15);
		if (ListCountWord(ParamWord(node, 0x68), 65) > 0)
		{
			for (int i = 1;; ++i)
			{
				node->_86B4B0(0x15);
				Node* const elem = (Node*)(uintptr_t)ListIndexWord(ParamWord(node, 0x68), 65, i - 1);
				if (i == (int)ParamWord(node, 0x34))
				{
					if (elem && EntityType::IsParentOf(tTextBox, elem))
						static_cast<TextBox*>(elem)->SetTextColor(ColorRGB(0.8f, 0.14f, 0.0f, 0.0f));
					if (Node* const cursor = ParamNode(node, 0x14))
					{
						if (EntityType::IsParentOf(tSprite, cursor))
							static_cast<Sprite*>(cursor)->SetSpriteSize(Vector4f(263.0f, 26.0f, 1.0f, 0.0f));
						Vector4f pos;
						if (elem)
							elem->GetPos(pos);
						cursor->SetPos(Vector4f(49.0f, pos.y, 0.0f, 0.0f));
					}
				}
				else if (elem && EntityType::IsParentOf(tTextBox, elem))
				{
					static_cast<TextBox*>(elem)->SetTextColor(ColorRGB(0.0f, 0.0f, 0.0f, 0.0f));
				}
				if (elem && (FlagsWordD8(elem) & 0x7ff0000) == 0xc50000)
				{
					if (EntityType::IsParentOf(tTextBox, elem))
						static_cast<TextBox*>(elem)->SetTextColor(ColorRGB(0.48f, 0.28f, 0.16f, 0.0f));
				}
				node->_86B4B0(0x15);
				if (i + 1 > ListCountWord(ParamWord(node, 0x68), 65))
					break;
			}
		}
		ScriptThread::CurrentScriptNode = saved;
		Helper_76D710(t, nullptr);
	}

	// Native 0x771380 (script-local helper (thread, 0), called
	// from State_772CC0). Purpose: move the selection
	// (params+0x34, 1-based) down one: decrement with wraparound
	// to the params+0x54 list count (+0/+1 by poll-0x16 on the
	// params+0x48 node), then skip entries whose
	// TriggerScript(0x4A,0x10C,{params+0x3C,idx-1}) probe on
	// params+0x38 returns 0 (poll-0x16==1 path) or when
	// poll-0x16==0 and params+0xEC==0; a changed selection
	// sends the -19 click. Finally Helper_771150 and (when no
	// saved callstack) Helper_767E00 with {params+0x34-1}.
	static void Helper_771380(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const saved = node;
		const int entrySel = (int)ParamWord(node, 0x34);
		node->_86B4B0(8);
		SetParamWord(node, 0x34, ParamWord(node, 0x34) - 1);
		uint32_t poll16 = 0;
		PollEntityProp(ParamNode(node, 0x48), 0x16, poll16);
		if (poll16 == 0)
		{
			if (!((int)ParamWord(node, 0x34) > 1))
			{
				node->_86B4B0(0x10);
				node->_86B4B0(8);
				SetParamWord(node, 0x34, (uint32_t)(ListCountWord(ParamWord(node, 0x54), 216) + 1));
			}
		}
		else if (!((int)ParamWord(node, 0x34) > 0))
		{
			node->_86B4B0(0x10);
			node->_86B4B0(8);
			SetParamWord(node, 0x34, (uint32_t)ListCountWord(ParamWord(node, 0x54), 216));
		}
		PollEntityProp(ParamNode(node, 0x48), 0x16, poll16);
		if (poll16 == 1)
		{
			uint32_t probe = 0;
			{
				uint32_t buf[3] = { 0, ParamWord(node, 0x3c), ParamWord(node, 0x34) - 1 };
				if (Node* const target = ParamNode(node, 0x38))
					target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
				probe = buf[0];
			}
			while (probe == 0)
			{
				node->_86B4B0(8);
				SetParamWord(node, 0x34, ParamWord(node, 0x34) - 1);
				if ((int)ParamWord(node, 0x34) < 1)
				{
					node->_86B4B0(0x10);
					node->_86B4B0(8);
					SetParamWord(node, 0x34, (uint32_t)ListCountWord(ParamWord(node, 0x54), 216));
				}
				uint32_t buf[3] = { 0, ParamWord(node, 0x3c), ParamWord(node, 0x34) - 1 };
				if (Node* const target = ParamNode(node, 0x38))
					target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
				probe = buf[0];
			}
		}
		else
		{
			PollEntityProp(ParamNode(node, 0x48), 0x16, poll16);
			if (poll16 == 0 && ParamWord(node, 0xec) == 0)
			{
				uint32_t probe = 0;
				{
					uint32_t buf[3] = { 0, ParamWord(node, 0x3c), ParamWord(node, 0x34) - 1 };
					if (Node* const target = ParamNode(node, 0x38))
						target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
					probe = buf[0];
				}
				while (probe == 0)
				{
					node->_86B4B0(8);
					SetParamWord(node, 0x34, ParamWord(node, 0x34) - 1);
					if ((int)ParamWord(node, 0x34) < 2)
					{
						node->_86B4B0(0x10);
						node->_86B4B0(8);
						SetParamWord(node, 0x34, (uint32_t)(ListCountWord(ParamWord(node, 0x54), 216) + 1));
					}
					uint32_t buf[3] = { 0, ParamWord(node, 0x3c), ParamWord(node, 0x34) - 1 };
					if (Node* const target = ParamNode(node, 0x38))
						target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
					probe = buf[0];
				}
			}
		}
		if ((int)ParamWord(node, 0x34) != entrySel)
		{
			SendClickSound();
			if (t && t->HasSavedCallStack())
				return;
		}
		ScriptThread::CurrentScriptNode = saved;
		Helper_771150(t, nullptr);
		if (!t || !t->HasSavedCallStack())
		{
			int slot = (int)ParamWord(node, 0x34) - 1;
			ScriptThread::CurrentScriptNode = saved;
			Helper_767E00(t, &slot);
		}
	}

	// Native 0x771620 (script-local helper (thread, 0), called
	// from State_772CC0). Purpose: move the selection
	// (params+0x34) up one with wraparound (poll-based, 0xB cap
	// / params+0x54 count), then skip zero-probe entries like
	// Helper_771380's mirror; click sound on change; finally
	// Helper_771150 and Helper_767E00({params+0x34-1}).
	static void Helper_771620(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const saved = node;
		const int entrySel = (int)ParamWord(node, 0x34);
		node->_86B4B0(8);
		SetParamWord(node, 0x34, ParamWord(node, 0x34) + 1);
		if (11 < (int)ParamWord(node, 0x34))
		{
			uint32_t poll16 = 0;
			PollEntityProp(ParamNode(node, 0x48), 0x16, poll16);
			node->_86B4B0(8);
			SetParamWord(node, 0x34, poll16 == 0 ? 2 : 1);
		}
		uint32_t poll16 = 0;
		PollEntityProp(ParamNode(node, 0x48), 0x16, poll16);
		if (poll16 == 1)
		{
			uint32_t probe = 0;
			{
				uint32_t buf[3] = { 0, ParamWord(node, 0x3c), ParamWord(node, 0x34) - 1 };
				if (Node* const target = ParamNode(node, 0x38))
					target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
				probe = buf[0];
			}
			while (probe == 0)
			{
				node->_86B4B0(8);
				SetParamWord(node, 0x34, ParamWord(node, 0x34) + 1);
				node->_86B4B0(0x10);
				if (ListCountWord(ParamWord(node, 0x54), 216) < (int)ParamWord(node, 0x34))
				{
					node->_86B4B0(8);
					SetParamWord(node, 0x34, 1);
				}
				uint32_t buf[3] = { 0, ParamWord(node, 0x3c), ParamWord(node, 0x34) - 1 };
				if (Node* const target = ParamNode(node, 0x38))
					target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
				probe = buf[0];
			}
		}
		else
		{
			PollEntityProp(ParamNode(node, 0x48), 0x16, poll16);
			if (poll16 == 0 && ParamWord(node, 0xec) == 0)
			{
				uint32_t probe = 0;
				{
					uint32_t buf[3] = { 0, ParamWord(node, 0x3c), ParamWord(node, 0x34) - 1 };
					if (Node* const target = ParamNode(node, 0x38))
						target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
					probe = buf[0];
				}
				while (probe == 0)
				{
					node->_86B4B0(8);
					SetParamWord(node, 0x34, ParamWord(node, 0x34) + 1);
					if (11 < (int)ParamWord(node, 0x34))
					{
						node->_86B4B0(8);
						SetParamWord(node, 0x34, 2);
					}
					uint32_t buf[3] = { 0, ParamWord(node, 0x3c), ParamWord(node, 0x34) - 1 };
					if (Node* const target = ParamNode(node, 0x38))
						target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
					probe = buf[0];
				}
			}
		}
		if ((int)ParamWord(node, 0x34) != entrySel)
		{
			SendClickSound();
			if (t && t->HasSavedCallStack())
				return;
		}
		ScriptThread::CurrentScriptNode = saved;
		Helper_771150(t, nullptr);
		if (!t || !t->HasSavedCallStack())
		{
			int slot = (int)ParamWord(node, 0x34) - 1;
			ScriptThread::CurrentScriptNode = saved;
			Helper_767E00(t, &slot);
		}
	}

	// Native 0x767E00 (script-local helper (thread, &slot),
	// called from Helper_771380/@0x771620). Purpose: slot-detail
	// layout + enable/disable refresh. Layout chain (floats
	// params+0x130/+0x134/+0x138): place +0x9C at (P130,538),
	// +0xA0 right of +0x9C's box (+70), +0x98 right of +0xA0's
	// box; then +0x8C/+0x90/+0x88 under +0x9C/+0xA0/+0x98 at
	// (x-P138, P134); re-place +0xA0 at (P130,538) and +0x90
	// under it. Probe TriggerScript(0x4A,0x10C,{0,poll-0xB61 on
	// +0x48,*slot}) on +0x38: on zero, enable +0x8C/+0x9C and
	// disable +0xA4/+0x94/+0x9C/+0x8C; on nonzero, poll-0x16 on
	// +0x48 decides: !=1 enables +0xA4/+0x94, lays +0xA4 right
	// of +0xA0's box and +0x94 left of +0xA4 by its sprite size
	// (+18), then the flag-field (+0x78 node) refresh; ==1 skips
	// the layout. Refresh: flagField!=0x140 enables
	// +0x8C/+0x9C first; then disable +0x8C/+0x9C (and, on the
	// ==1/zero paths, +0xA4/+0x94). Bails on saved callstack.
	static void Helper_767E00(ScriptThread* t, int* slotPtr)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !slotPtr)
			return;
		const float p130 = ParamFloat(node, 0x130);
		const float p134 = ParamFloat(node, 0x134);
		const float p138 = ParamFloat(node, 0x138);
		auto setPos = [&](Node* n, float x, float y) {
			if (n && IsRegisteredNode(n))
				n->SetPos(Vector4f(x, y, 0.0f, 0.0f));
		};
		auto getPos = [&](Node* n) -> Vector4f {
			Vector4f v;
			if (n && IsRegisteredNode(n))
				n->GetPos(v);
			return v;
		};
		auto boxSize = [&](Node* n) -> Vector4f {
			Vector4f v;
			if (n && EntityType::IsParentOf(tTextBox, n))
				static_cast<TextBox*>(n)->GetActualBoxSize(v);
			return v;
		};
		Node* const n9c = ParamNode(node, 0x9c);
		Node* const nA0 = ParamNode(node, 0xa0);
		Node* const n98 = ParamNode(node, 0x98);
		setPos(n9c, p130, 538.0f);
		Vector4f pos9c = getPos(n9c);
		Vector4f box9c = boxSize(n9c);
		setPos(nA0, pos9c.x + box9c.x + 70.0f, 538.0f);
		Vector4f posA0 = getPos(nA0);
		Vector4f boxA0 = boxSize(nA0);
		setPos(n98, posA0.x + boxA0.x + 70.0f, 538.0f);
		pos9c = getPos(n9c);
		setPos(ParamNode(node, 0x8c), pos9c.x - p138, p134);
		posA0 = getPos(nA0);
		setPos(ParamNode(node, 0x90), posA0.x - p138, p134);
		Vector4f pos98 = getPos(n98);
		setPos(ParamNode(node, 0x88), pos98.x - p138, p134);
		setPos(nA0, p130, 538.0f);
		posA0 = getPos(nA0);
		setPos(ParamNode(node, 0x90), posA0.x - p138, p134);
		uint32_t pollB61 = 0;
		PollScriptProp(ParamNode(node, 0x48), 0xb61, pollB61);
		uint32_t probeBuf[3] = { 0, pollB61, (uint32_t)*slotPtr };
		if (Node* const target = ParamNode(node, 0x38))
			target->TriggerScript(0x4a, 0x10c, (const uint8_t*)probeBuf);
		auto bail = [&]() { return t && t->HasSavedCallStack(); };
		auto enableOne = [&](const unsigned off) -> bool {
			int slot = (int)ParamWord(node, off);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
			return !bail();
		};
		auto disableOne = [&](const unsigned off) -> bool {
			int slot = (int)ParamWord(node, off);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
			return !bail();
		};
		if (probeBuf[0] == 0)
		{
			if (!enableOne(0x8c))
				return;
			if (!enableOne(0x9c))
				return;
			if (!disableOne(0xa4))
				return;
			if (!disableOne(0x94))
				return;
			if (!disableOne(0x9c))
				return;
			disableOne(0x8c);
			return;
		}
		uint32_t poll16 = 0;
		PollEntityProp(ParamNode(node, 0x48), 0x16, poll16);
		if (poll16 != 1)
		{
			if (!enableOne(0xa4))
				return;
			if (!enableOne(0x94))
				return;
			posA0 = getPos(nA0);
			boxA0 = boxSize(nA0);
			Node* const nA4 = ParamNode(node, 0xa4);
			setPos(nA4, posA0.x + boxA0.x + 70.0f, 538.0f);
			Vector4f posA4 = getPos(nA4);
			Vector4f size94;
			if (Node* const n94 = ParamNode(node, 0x94))
			{
				if (EntityType::IsParentOf(tSprite, n94))
					static_cast<Sprite*>(n94)->GetSpriteSize(size94);
			}
			setPos(ParamNode(node, 0x94), posA4.x - (size94.x + 18.0f), p134);
			const int flagField = (int32_t)(FlagsWordD8(ParamNode(node, 0x78)) << 5) >> 0x15;
			if (flagField != 0x140)
			{
				if (!enableOne(0x8c))
					return;
				if (!enableOne(0x9c))
					return;
			}
			disableOne(0x8c);
			if (!bail())
				disableOne(0x9c);
			return;
		}
		{
			const int flagField = (int32_t)(FlagsWordD8(ParamNode(node, 0x78)) << 5) >> 0x15;
			if (flagField != 0x140)
			{
				if (!enableOne(0x8c))
					return;
				if (!enableOne(0x9c))
					return;
			}
			if (!disableOne(0x8c))
				return;
			if (!disableOne(0x9c))
				return;
			if (!disableOne(0xa4))
				return;
			disableOne(0x94);
		}
	}
	// Purpose: float word at a params byte offset (0 when the
	// node has no parameters); bit-cast read.
	static float ParamFloat(Node* node, int byteOffset)
	{
		const uint32_t bits = ParamWord(node, byteOffset);
		float f;
		std::memcpy(&f, &bits, sizeof(f));
		return f;
	}

	// Purpose: native @0x4AB1D0 Cache-property publisher
	// (called from Proc_770AC0 case 9/10 with CurrentScriptNode
	// = Cache): AddScriptProperty (@869EA0) the Cache params
	// words at +0x5CC..+0x6D0 onto SettingsSaveNode under
	// property indices 0..0x42 in native order.
	static void Helper_4AB1D0(ScriptThread*, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !node->m_ScriptEntity || !node->m_ScriptEntity->Script)
			return;
		// Native 0x4AB1EF loads the receiver from Cache+0x398.
		// Writing to Cache itself overwrites initialized property IDs.
		Node* const settings = ParamNode(node, 0x398);
		if (!settings || !Node::IsLiveRegisteredNode(settings) || !settings->m_ScriptEntity ||
		    !settings->m_ScriptEntity->Script || !settings->m_Parameters)
			return;
		static const struct { uint32_t prop; unsigned off; } pairs[] = {
			{ 0xd, 0x5ec }, { 0xe, 0x5f0 }, { 0xb, 0x5f4 }, { 0xc, 0x5f8 },
			{ 0, 0x5cc }, { 1, 0x5d4 }, { 2, 0x5d8 }, { 3, 0x5d0 },
			{ 4, 0x5e4 }, { 5, 0x5dc }, { 6, 0x5e0 }, { 7, 0x5e8 },
			{ 8, 0x5fc }, { 9, 0x600 }, { 0xa, 0x604 },
			{ 0x10, 0x608 }, { 0x11, 0x60c }, { 0x12, 0x610 },
			{ 0x13, 0x614 }, { 0x14, 0x618 }, { 0x15, 0x61c },
			{ 0x16, 0x620 }, { 0x17, 0x624 }, { 0x18, 0x628 },
			{ 0x19, 0x62c }, { 0x1a, 0x630 }, { 0x1b, 0x634 },
			{ 0x1c, 0x638 }, { 0x1d, 0x63c }, { 0x1e, 0x640 },
			{ 0x1f, 0x644 }, { 0x20, 0x648 }, { 0x21, 0x64c },
			{ 0x22, 0x650 }, { 0x23, 0x654 }, { 0x24, 0x658 },
			{ 0x25, 0x65c }, { 0x26, 0x660 }, { 0x27, 0x664 },
			{ 0x28, 0x668 }, { 0x29, 0x66c }, { 0x2a, 0x670 },
			{ 0x2b, 0x674 }, { 0x2c, 0x678 }, { 0x2d, 0x67c },
			{ 0x2e, 0x680 }, { 0x2f, 0x684 }, { 0x30, 0x688 },
			{ 0x31, 0x68c }, { 0x32, 0x690 }, { 0x33, 0x694 },
			{ 0x34, 0x698 }, { 0x35, 0x69c }, { 0x36, 0x6a0 },
			{ 0x37, 0x6a4 }, { 0x38, 0x6a8 }, { 0x39, 0x6ac },
			{ 0x3a, 0x6b0 }, { 0x3b, 0x6b4 }, { 0x3c, 0x6b8 },
			{ 0x3d, 0x6bc }, { 0x42, 0x6c0 }, { 0x3e, 0x6c4 },
			{ 0x3f, 0x6c8 }, { 0x40, 0x6cc }, { 0x41, 0x6d0 }
		};
		for (const auto& p : pairs)
		{
			uint32_t v = ParamWord(node, p.off);
			settings->AddScriptProperty(p.prop, &v);
		}
	}
	// Purpose: AddScriptProperty on a node word with the
	// m_ScriptEntity guard (Proc_770AC0 property publishes).
	static void AddPropGuarded(Node* node, const uint32_t prop, const uint32_t value)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(prop, &value);
	}
	// Purpose: find a named node under the node's scene
	// (GetScene @88C570 + FindNode_Impl @88EB60, Proc_770AC0
	// InitCache lookup); returns the found word or 0.
	static uint32_t FindInScene(Node* node, const char* name)
	{
		if (!node)
			return 0;
		Entity* const scene = node->GetScene();
		if (!scene)
			return 0;
		int fa[2] = { 0, (int)(uintptr_t)name };
		((Node*)scene)->FindNode_Impl(fa);
		return (uint32_t)fa[0];
	}

	// Native 0x770AC0 (local-only proc installed by
	// State_771880's StoreMethodInformation (0x48CE10, a2=0)
	// over Proc_769970; AddLocal x1 null), jump table states
	// 0..0x19. Purpose: save-controller boot sequence: find
	// "InitCache" in the scene into params+0x11C (journal
	// 0x42), publish property 6=1 on it, params+0x120=1
	// (journal 0x43 + frame-wait); then gate-chain sends
	// -21 to Cache254, scene TriggerScript(0x46,0x4B,{1}),
	// Helper_76CDB0, slot-index 0x1C stamps and PushToCallStack
	// (Proc_76A7C0); Helper_4AB1D0 Cache-property publish;
	// Cache314 disabled test branches to the fade/send/sleep
	// tail or Helper_76A3E0; the 0x12/0x13 path runs
	// Helper_769E10, property publishes, scene trigger 0 and
	// finally StoreMethodInformation via 0x48CDF0 (a2=-1,
	// Global[175]) reinstalling Proc_769430. Gate -1 pops.
	static void Proc_770AC0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl] thread 0x770ac0\n");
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
		auto frameWait = [&]() {
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state < 0 || state > 0x19)
		{
			t->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			SetParamWord(node, 0x11c, FindInScene(node, "InitCache"));
			if (node)
				node->_86B4B0(0x42);
		}
		else if (state == 2 || state == 3)
		{
			if (!gate(3))
				return;
			t->SetCurrentStackState(4);
			frameWait();
			return;
		}
		else if (state == 4 || state == 5)
		{
			if (!gate(5))
				return;
			SendScript(ParamNode(CacheScriptNode, 0x254), -21, nullptr);
			goto case6;
		}
		else if (state == 7)
			goto case7;
		else if (state == 8)
			goto case8;
		else if (state == 9 || state == 10)
			goto case9;
		else if (state == 11)
			goto case11;
		else if (state == 12)
			goto caseC;
		else if (state == 13)
			goto caseD;
		else if (state == 14 || state == 15)
		{
			if (!gate(0xf))
				return;
			t->SetCurrentStackState(0x10);
			frameWait();
			return;
		}
		else if (state == 16 || state == 17)
		{
			if (!gate(0x11))
				return;
			t->SetCurrentStackState(0x12);
			frameWait();
			return;
		}
		else if (state == 18 || state == 19)
		{
			if (!gate(0x13))
				return;
			if (node)
				node->_86B4B0(0xf);
			SetParamWord(node, 0x50, 1);
			ScriptThread::CurrentScriptNode = node;
			Helper_76A3E0(t, nullptr);
			goto case14b;
		}
		else if (state == 20)
			goto case14b;
		else if (state == 21)
			goto case15b;
		else if (state == 22)
			goto case16b;
		else if (state == 23)
			goto case17b;
		else if (state == 24)
			goto case18b;
		else if (state == 25)
			goto case19b;
		// state 0/1/6 fallthrough (case 1's gate also serves
		// state 0 after the InitCache lookup; state 6 falls
		// through directly).
		if (state == 6)
			goto case6;
		if (!gate(1))
			return;
		AddPropGuarded(ParamNode(node, 0x11c), 6, 1);
		if (node)
			node->_86B4B0(0x43);
		SetParamWord(node, 0x120, 1);
		t->SetCurrentStackState(2);
		frameWait();
		return;
	case6:
		if (!gate(6))
			return;
	case6body:
		{
			Entity* const scene = node ? node->GetScene() : nullptr;
			uint32_t buf[1] = { 1 };
			if (scene)
				((Node*)scene)->TriggerScript(0x46, 0x4b, (const uint8_t*)buf);
		}
	case7:
		if (!gate(7))
			return;
		if (node)
			node->_86B4B0(0xf);
		SetParamWord(node, 0x50, 1);
		ScriptThread::CurrentScriptNode = node;
		Helper_76CDB0(t, nullptr);
	case8:
		if (t->HasSavedCallStack())
		{
			const int result = t->PopFromStackAndSetCurrent(8);
			if (result == -1)
			{
				t->PopFromCallstack();
				return;
			}
			if (result == 1)
				return;
		}
		SetTextSlot(ParamNode(node, 0x80), 0x1c);
		SetTextSlot(ParamNode(node, 0x84), 0x1c);
		if (node)
			node->_86B4B0(2);
		ListAssignWord(ParamWord(node, 0x1c), 216, 0, 0x13e);
		t->SetCurrentStackState(9);
		t->PushToCallStack(&Proc_76A7C0, 0, node, (void*)GlobalScriptsArray[175]);
		return;
	case9:
		if (!gate(10))
			return;
		ScriptThread::CurrentScriptNode = CacheScriptNode;
		Helper_4AB1D0(t, nullptr);
	case11:
		if (!gate(11))
			return;
		{
			Node* const cache314 = ParamNode(CacheScriptNode, 0x314);
			bool disabled = false;
			if (cache314)
				cache314->IsDisabled(&disabled);
			if (disabled)
			{
				int slot = (int)ParamWord(CacheScriptNode, 0x314);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(t, &slot);
				goto caseC;
			}
		}
		if (node)
			node->_86B4B0(0xf);
		SetParamWord(node, 0x50, 1);
		ScriptThread::CurrentScriptNode = node;
		Helper_76A3E0(t, nullptr);
		goto case14b;
	caseC:
		if (!gate(12))
			return;
	caseCbody:
		SetProp28One(ParamNode(CacheScriptNode, 0x314));
		{
			const float fade = 0.3f;
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x314), 0 };
			buf[1] = *reinterpret_cast<const uint32_t*>(&fade);
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60), -4, buf);
		}
	caseD:
		if (!gate(13))
			return;
		t->SetCurrentStackState(14);
		t->SetSleepTime(0.3f, true);
		return;
	case14b:
		if (!gate(0x14))
			return;
		ScriptThread::CurrentScriptNode = node;
		Helper_769E10(t, nullptr);
	case15b:
		if (!gate(0x15))
			return;
		AddPropGuarded(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4c), 0x12, 0);
		{
			uint32_t buf[1] = { 1 };
			SendScript(ParamNode(CacheScriptNode, 0x264), -7, buf);
		}
	case16b:
		if (!gate(0x16))
			return;
		{
			Entity* const scene = node ? node->GetScene() : nullptr;
			uint32_t buf[1] = { 0 };
			if (scene)
				((Node*)scene)->TriggerScript(0x46, 0x4b, (const uint8_t*)buf);
		}
	case17b:
		if (!gate(0x17))
			return;
		if (Node* const target = ParamNode(node, 0x48))
			target->TriggerGlobalScript(0x3b2, nullptr);
	case18b:
		if (!gate(0x18))
			return;
		AddPropGuarded(ParamNode(node, 0x11c), 6, 0);
		if (node)
			node->_86B4B0(0x43);
		SetParamWord(node, 0x120, 0);
		t->StoreMethodInformation(&Proc_770AC0, -1, &Proc_769430, node,
		                          (Scriptbaked*)GlobalScriptsArray[175]);
	case19b:
		if (!gate(0x19))
			return;
		t->PopFromCallstack();
	}

	// Native 0x770A30 (method id 0x13B, thread Proc_769970).
	// Purpose: run Helper_76D9D0 (save-UI node discovery/init);
	// DecreaseStateMessageCount tail jmp.
	static void State_770A30(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x770a30\n");
		Helper_76D9D0(t, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x771880 (method id 0x3BD, thread Proc_769970).
	// Purpose: install Proc_770AC0 over Proc_769970 via
	// StoreMethodInformation @0x48CE10 (a2=0; CurrentScriptNode,
	// Global[175]); DecreaseStateMessageCount tail jmp.
	static void State_771880(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x771880\n");
		if (t)
			t->StoreMethodInformation(&Proc_769970, 0, &Proc_770AC0,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[175]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x76A7A0 (method id 0x3A0, thread Proc_767A00).
	// Purpose: run Helper_769E10 (disable sweep + list clone
	// swap); DecreaseStateMessageCount tail jmp.
	static void State_76A7A0(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x76a7a0\n");
		Helper_769E10(t, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x770A80 (method id 0x3A2, thread Proc_767A00).
	// Purpose: journal 0xF on the current node, store the args
	// word in params+0x50, run Helper_76CDB0 (save-exit
	// teardown); DecreaseStateMessageCount tail jmp.
	static void State_770A80(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl] state 0x770a80\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xf);
		SetParamWord(node, 0x50, ArgWord(args));
		ScriptThread::CurrentScriptNode = node;
		Helper_76CDB0(t, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x76A760 (method id 0x3A6, thread Proc_767A00).
	// Purpose: journal 0xF, store args word in params+0x50,
	// run Helper_76A3E0 (save-enter sweep); Decrease tail jmp.
	static void State_76A760(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl] state 0x76a760\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xf);
		SetParamWord(node, 0x50, ArgWord(args));
		ScriptThread::CurrentScriptNode = node;
		Helper_76A3E0(t, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x775C10 (method id 0x3A8, thread Proc_767A00).
	// Purpose: install Proc_7718B0 (thread D) over Proc_767A00
	// via StoreMethodInformation @0x48CE10 (a2=0;
	// CurrentScriptNode, Global[175]); Decrease tail jmp.
	static void State_775C10(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x775c10\n");
		if (t)
			t->StoreMethodInformation(&Proc_767A00, 0, &Proc_7718B0,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[175]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x770A50 (method id 0x3AB, thread Proc_767A00).
	// Purpose: install Proc_76A7C0 (thread C) over Proc_767A00
	// via StoreMethodInformation @0x48CE10 (a2=0;
	// CurrentScriptNode, Global[175]); Decrease tail jmp.
	static void State_770A50(ScriptThread* t, void*)
	{
		Trace("[master_control_save_ctrl] state 0x770a50\n");
		if (t)
			t->StoreMethodInformation(&Proc_767A00, 0, &Proc_76A7C0,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[175]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x76A7C0 (thread handler for 0x3C2/0x3C3 thread C,
	// AddLocal x8: tINTEGER x6, tNUMBER x2), jump table states
	// 0..0x27 @0x76BBC8 (states 0x1A/0x1B land on the pop tail).
	// Purpose: save-slot list boot/refresh machine: state 0
	// AdjustStackSize(8), property-0x28=1.0 stamps on the first
	// three params+0x40 entries and the whole params+0x6C list,
	// slot-index stamps from the params+0x1C merge list (with
	// the in-loop gate(1)), mode derivation into params+0x30
	// (1/2/3) and the {87,180+48k} entry layout; later states
	// walk the gate(1)..gate(0x27) chains (enable/disable
	// refreshes, Helper_769C50/767BB0/767D30/767DA0/769270
	// calls, the 0x48CDF0 self-store at 0x22) and the two
	// float timers (local6 += TimePassed vs params+0x18,
	// local7 += RealTimePassed vs 0.1) before frame-wait parks.
	// Gate -1 pops with 8 stack-size decrements.
	static void Proc_76A7C0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl] thread 0x76a7c0\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popCleanup = [&]() {
			for (int i = 0; i < 8; ++i)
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
		auto frameWaitTail = [&]() {
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto elem65 = [&](const unsigned listOff, const int idx) -> Node* {
			return (Node*)(uintptr_t)ListIndexWord(ParamWord(node, listOff), 65, idx);
		};
		auto elem216 = [&](const unsigned listOff, const int idx) -> uint32_t {
			return ListIndexWord(ParamWord(node, listOff), 216, idx);
		};
		auto count65 = [&](const unsigned listOff) -> int {
			return ListCountWord(ParamWord(node, listOff), 65);
		};
		auto count216 = [&](const unsigned listOff) -> int {
			return ListCountWord(ParamWord(node, listOff), 216);
		};
		auto setPosNode = [&](Node* n, const Vector4f& v) {
			if (n && IsRegisteredNode(n))
				n->SetPos(v);
		};
		auto getPosNode = [&](Node* n) -> Vector4f {
			Vector4f v;
			if (n && IsRegisteredNode(n))
				n->GetPos(v);
			return v;
		};
		auto boxSizeNode = [&](Node* n) -> Vector4f {
			Vector4f v;
			if (n && EntityType::IsParentOf(tTextBox, n))
				static_cast<TextBox*>(n)->GetActualBoxSize(v);
			return v;
		};
		if (state < 0 || state > 0x27 || state == 0x1a || state == 0x1b)
		{
			popCleanup();
			return;
		}
		int tmpMode = 0;
		float timerAcc = 0.0f;
		// Hoisted (uninitialized) so dispatch gotos to the
		// case12..case19/case11b/case1D labels below do not
		// cross initializations (compile-shape only).
		uint32_t poll31;
		uint32_t pollBF4;
		int slotScene;
		if (state == 0)
		{
			t->AdjustStackSize(8);
			if (node)
			{
				node->_86B4B0(0xb);
				SetProp28One(elem65(0x40, 0));
				node->_86B4B0(0xb);
				SetProp28One(elem65(0x40, 1));
				node->_86B4B0(0xb);
				SetProp28One(elem65(0x40, 2));
			}
			t->CurrentLocalSlot(0) = 0;
			if (node)
				node->_86B4B0(0x16);
			if (t->CurrentLocalSlot(0) <= count65(0x6c) - 1)
			{
				for (;;)
				{
					if (node)
						node->_86B4B0(0x16);
					SetProp28One(elem65(0x6c, t->CurrentLocalSlot(0)));
					t->CurrentLocalSlot(0) += 1;
					if (node)
						node->_86B4B0(0x16);
					if (!(t->CurrentLocalSlot(0) <= count65(0x6c) - 1))
						break;
				}
			}
			t->CurrentLocalSlot(0) = 0;
			if (node)
				node->_86B4B0(0xb);
			if (t->CurrentLocalSlot(0) <= count65(0x40) - 1)
			{
				for (;;)
				{
					if (node)
						node->_86B4B0(0xb);
					SetTextSlot(elem65(0x40, t->CurrentLocalSlot(0)), 0);
					t->CurrentLocalSlot(0) += 1;
					if (node)
						node->_86B4B0(0xb);
					if (!(t->CurrentLocalSlot(0) <= count65(0x40) - 1))
						break;
				}
			}
			t->CurrentLocalSlot(0) = 0;
			for (;;)
			{
				if (node)
					node->_86B4B0(2);
				if (!(t->CurrentLocalSlot(0) <= count216(0x1c) - 1))
					break;
				if (node)
				{
					node->_86B4B0(0xb);
					node->_86B4B0(2);
				}
				SetTextSlot(elem65(0x40, t->CurrentLocalSlot(0)),
				            (int)elem216(0x1c, t->CurrentLocalSlot(0)));
				if (node)
					node->_86B4B0(0xb);
				{
					int slot = (int)(uintptr_t)elem65(0x40, t->CurrentLocalSlot(0));
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E110(t, &slot);
				}
			case1:
				if (!gate(1))
					return;
				t->CurrentLocalSlot(0) += 1;
			}
			if (node)
				node->_86B4B0(2);
			if (elem216(0x1c, 1) == 0 || (node->_86B4B0(2), elem216(0x1c, 2) == 0))
			{
				tmpMode = 1;
				if (node)
				{
					node->_86B4B0(2);
					node->_86B4B0(7);
				}
				SetParamWord(node, 0x30, elem216(0x1c, 1) == 0 ? 2 : 1);
			}
			else
			{
				tmpMode = 0;
				if (node)
					node->_86B4B0(7);
				SetParamWord(node, 0x30, 3);
			}
			if (node)
			{
				node->_86B4B0(2);
				node->_86B4B0(2);
			}
			{
				const float v = (elem216(0x1c, 1) == 0 && elem216(0x1c, 2) == 0) ? 0.0f : 1.0f;
				if (Node* const target = ParamNode(node, 0x14))
					target->CallPropertySetter(0x28, &v);
			}
			if (node)
				node->_86B4B0(4);
			SetParamWord(node, 0x24, 0);
			if (node)
				node->_86B4B0(0xb);
			setPosNode(elem65(0x40, 0), Vector4f(87.0f, 180.0f, 0.0f, 0.0f));
			const uint32_t mode30 = ParamWord(node, 0x30);
			if (mode30 == 1)
			{
				if (node)
				{
					node->_86B4B0(0xb);
					node->_86B4B0(0xb);
				}
				const Vector4f box = boxSizeNode(elem65(0x40, 0));
				setPosNode(elem65(0x40, 1), Vector4f(87.0f, box.y + 180.0f + 48.0f, 0.0f, 0.0f));
				if (node)
					node->_86B4B0(8);
				SetParamWord(node, 0x34, 1);
			}
			else if (mode30 == 2)
			{
				if (node)
				{
					node->_86B4B0(0xb);
					node->_86B4B0(0xb);
				}
				const Vector4f box = boxSizeNode(elem65(0x40, 0));
				setPosNode(elem65(0x40, 1), Vector4f(87.0f, box.y + 180.0f + 48.0f, 0.0f, 0.0f));
				if (node)
					node->_86B4B0(8);
				SetParamWord(node, 0x34, 2);
				t->SetCurrentStackState(2);
				frameWaitTail();
				return;
			}
			else if (mode30 == 3)
			{
				if (node)
				{
					node->_86B4B0(0xb);
					node->_86B4B0(0xb);
				}
				const Vector4f box = boxSizeNode(elem65(0x40, 0));
				setPosNode(elem65(0x40, 1), Vector4f(87.0f, box.y + 180.0f + 48.0f, 0.0f, 0.0f));
				if (node)
				{
					node->_86B4B0(0xb);
					node->_86B4B0(0xb);
				}
				const Vector4f pos1 = getPosNode(elem65(0x40, 1));
				setPosNode(elem65(0x40, 2), Vector4f(87.0f, pos1.y + 28.0f, 0.0f, 0.0f));
				Vector4f size14;
				if (Node* const spr = ParamNode(node, 0x14))
				{
					if (EntityType::IsParentOf(tSprite, spr))
						static_cast<Sprite*>(spr)->GetSpriteSize(size14);
					if (EntityType::IsParentOf(tSprite, spr))
						static_cast<Sprite*>(spr)->SetSpriteSize(Vector4f(706.0f, size14.y, size14.z, 0.0f));
				}
				t->SetCurrentStackState(2);
				frameWaitTail();
				return;
			}
			t->SetCurrentStackState(2);
			frameWaitTail();
			return;
		}
		if (state == 1)
			goto case1Entry;
		if (state == 2 || state == 3)
			goto case2;
		if (state == 4)
			goto case4;
		if (state == 5)
			goto case5;
		if (state == 6)
			goto case6;
		if (state == 7)
			goto case7;
		if (state == 8)
			goto case8;
		if (state == 9)
			goto case9;
		if (state == 10)
			goto caseA;
		if (state == 11 || state == 12)
			goto caseBC;
		if (state == 13)
			goto case13;
		if (state == 14)
			goto case14;
		if (state == 15)
			goto case15;
		if (state == 16)
			goto case16;
		if (state == 17)
			goto case11b;
		if (state == 18)
			goto case12;
		if (state == 19)
			goto case13b;
		if (state == 20)
			goto case14b;
		if (state == 21)
			goto case15b;
		if (state == 22)
			goto case16b;
		if (state == 23)
			goto case17;
		if (state == 24)
			goto case18;
		if (state == 25)
			goto case19;
		if (state == 28)
			goto case1C;
		if (state == 29)
			goto case1D;
		if (state == 30)
			goto case1E;
		if (state == 31 || state == 32)
			goto case1F;
		if (state == 33)
			goto case21;
		if (state == 34)
			goto case22;
		if (state == 35)
			goto case23;
		if (state == 36)
			goto case24;
		if (state == 37 || state == 38)
			goto case25;
		if (state == 39)
			goto case27;
		popCleanup();
		return;
	case1Entry:
		if (!gate(1))
			return;
		t->CurrentLocalSlot(0) += 1;
		goto case1AfterInc;
	case1AfterInc:
		for (;;)
		{
			if (node)
				node->_86B4B0(2);
			if (!(t->CurrentLocalSlot(0) <= count216(0x1c) - 1))
				break;
			if (node)
			{
				node->_86B4B0(0xb);
				node->_86B4B0(2);
			}
			SetTextSlot(elem65(0x40, t->CurrentLocalSlot(0)),
			            (int)elem216(0x1c, t->CurrentLocalSlot(0)));
			if (node)
				node->_86B4B0(0xb);
			{
				int slot = (int)(uintptr_t)elem65(0x40, t->CurrentLocalSlot(0));
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(t, &slot);
			}
			if (!gate(1))
				return;
			t->CurrentLocalSlot(0) += 1;
		}
		goto state0Tail;
	case2:
		if (!gate(3))
			return;
		if (node)
			node->_86B4B0(2);
		if (elem216(0x1c, 2) != 0 || (node->_86B4B0(2), elem216(0x1c, 1) != 0))
		{
			tmpMode = 1;
			{
				int slot = (int)ParamWord(node, 0x14);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(t, &slot);
			}
			goto case4;
		}
		tmpMode = 0;
		goto tailCommon;
	case4:
		if (!gate(4))
			return;
		goto tailCommon;
	case5:
		ScriptThread::CurrentScriptNode = node;
		Helper_769C50(t, nullptr);
	case5b:
		if (!gate(5))
			return;
		if (node)
		{
			node->_86B4B0(0x16);
			node->_86B4B0(0x16);
		}
		{
			int slot = (int)(uintptr_t)elem65(0x6c, count65(0x6c) - 1);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
		}
	case6:
		if (!gate(6))
			return;
		{
			int slot = (int)ParamWord(node, 0x70);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
		}
	case7:
		if (!gate(7))
			return;
		{
			int slot = (int)ParamWord(node, 0x78);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
		}
	case8:
		if (!gate(8))
			return;
		{
			int slot = (int)ParamWord(node, 0x74);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
		}
	case9:
		if (!gate(9))
			return;
		{
			int slot = (int)ParamWord(node, 0x7c);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
		}
	caseA:
		if (!gate(10))
			return;
		t->SetCurrentStackState(11);
		t->PushToCallStack(&Proc_767890, 0, node, (void*)GlobalScriptsArray[175]);
		return;
	caseBC:
		if (!gate(12))
			return;
		ScriptThread::CurrentScriptNode = node;
		Helper_767BB0(t, nullptr);
	case13:
		if (!gate(13))
			return;
		if (node)
		{
			node->_86B4B0(2);
			node->_86B4B0(2);
		}
		if (elem216(0x1c, 1) == 0 && elem216(0x1c, 2) == 0 && ParamWord(node, 0x118) == 1)
		{
			SetTextSlot(ParamNode(node, 0x9c), 0x54);
			{
				Vector4f size9c;
				if (Node* const spr = ParamNode(node, 0x9c))
				{
					if (EntityType::IsParentOf(tSprite, spr))
						static_cast<Sprite*>(spr)->GetSpriteSize(size9c);
					if (EntityType::IsParentOf(tSprite, spr))
						static_cast<Sprite*>(spr)->SetSpriteSize(Vector4f(StringWidthPlus1(spr), size9c.y, size9c.z, 0.0f));
				}
			}
			{
				int slot = (int)ParamWord(node, 0xd0);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(t, &slot);
			}
		case14:
			if (!gate(14))
				return;
			{
				int slot = (int)ParamWord(node, 0x8c);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(t, &slot);
			}
		case15:
			if (!gate(15))
				return;
			{
				int slot = (int)ParamWord(node, 0x9c);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(t, &slot);
			}
		case16:
			if (!gate(16))
				return;
			goto case13Tail;
		}
		else
		{
			if (node)
			{
				node->_86B4B0(2);
				node->_86B4B0(2);
			}
			if (elem216(0x1c, 1) < 1 || elem216(0x1c, 2) < 1)
			{
				if (node)
				{
					node->_86B4B0(2);
					node->_86B4B0(2);
				}
				if ((int32_t)elem216(0x1c, 1) < 1 || (int32_t)elem216(0x1c, 2) != 0)
				{
					ScriptThread::CurrentScriptNode = node;
					Helper_767BB0(t, nullptr);
				case1C:
					if (!gate(0x1c))
						return;
					goto case13Tail;
				}
				else
				{
					poll31 = 0;
					PollEntityProp(ParamNode(node, 0x48), 0x31, poll31);
					SetTextSlot(ParamNode(node, 0x9c), (int)poll31);
					{
						Vector4f size9c;
						if (Node* const spr = ParamNode(node, 0x9c))
						{
							if (EntityType::IsParentOf(tSprite, spr))
								static_cast<Sprite*>(spr)->GetSpriteSize(size9c);
							if (EntityType::IsParentOf(tSprite, spr))
								static_cast<Sprite*>(spr)->SetSpriteSize(Vector4f(StringWidthPlus1(spr), size9c.y, size9c.z, 0.0f));
						}
					}
					{
						int slot = (int)ParamWord(node, 0x88);
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E140(t, &slot);
					}
				case12:
					if (!gate(0x12))
						return;
					{
						int slot = (int)ParamWord(node, 0x8c);
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E110(t, &slot);
					}
				case13b:
					if (!gate(0x13))
						return;
					{
						int slot = (int)ParamWord(node, 0x98);
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E140(t, &slot);
					}
				case14b:
					if (!gate(0x14))
						return;
					{
						int slot = (int)ParamWord(node, 0x9c);
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E110(t, &slot);
					}
				case15b:
					if (!gate(0x15))
						return;
					{
						int slot = (int)ParamWord(node, 0x90);
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E110(t, &slot);
					}
				case16b:
					if (!gate(0x16))
						return;
					{
						int slot = (int)ParamWord(node, 0xa0);
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E110(t, &slot);
					}
				case17:
					if (!gate(0x17))
						return;
					{
						int slot = (int)ParamWord(node, 0x9c);
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E140(t, &slot);
					}
				case18:
					if (!gate(0x18))
						return;
					{
						int slot = (int)ParamWord(node, 0x8c);
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E140(t, &slot);
					}
				case19:
					if (!gate(0x19))
						return;
					goto case13Tail;
				}
			}
			else
			{
				poll31 = 0;
				PollEntityProp(ParamNode(node, 0x48), 0x31, poll31);
				SetTextSlot(ParamNode(node, 0x9c), (int)poll31);
				{
					Vector4f size9c;
					if (Node* const spr = ParamNode(node, 0x9c))
					{
						if (EntityType::IsParentOf(tSprite, spr))
							static_cast<Sprite*>(spr)->GetSpriteSize(size9c);
						if (EntityType::IsParentOf(tSprite, spr))
							static_cast<Sprite*>(spr)->SetSpriteSize(Vector4f(StringWidthPlus1(spr), size9c.y, size9c.z, 0.0f));
					}
				}
				ScriptThread::CurrentScriptNode = node;
				Helper_767D30(t, nullptr);
			case11b:
				if (!gate(0x11))
					return;
				goto case13Tail;
			}
		}
	case13Tail:
		if (node)
			node->_86B4B0(0x41);
		SetParamWord(node, 0x118, 1);
		{
			pollBF4 = 0;
			PollScriptProp(ParamNode(node, 0x48), 0xbf4, pollBF4);
			if (pollBF4 == 1)
			{
				slotScene = node ? (int)(uintptr_t)node->GetScene() : 0;
				ScriptThread::CurrentScriptNode = node;
				Helper_767DA0(t, &slotScene);
			case1D:
				if (!gate(0x1d))
					return;
			}
		}
		timerAcc = 0.0f;
		if (0.0f < ParamFloat(node, 0x18))
			goto timer1Check;
		if (0.0f <= ParamFloat(node, 0x18))
		{
			{
				int slot = (int)ParamWord(node, 0xd0);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(t, &slot);
			}
		case23:
			if (!gate(0x23))
				return;
			t->CurrentLocalSlot(7) = 0;
			goto timer2Loop;
		}
		t->StoreMethodInformation(&Proc_76A7C0, -1, nullptr, node, nullptr);
	case22:
		if (t->HasSavedCallStack())
		{
			const int result = t->PopFromStackAndSetCurrent(0x22);
			if (result == 1)
				return;
		}
		popCleanup();
		return;
	timer1Check:
		t->CurrentLocalSlot(6) = (int)timerAcc;
		if ((float)t->CurrentLocalSlot(6) <= ParamFloat(node, 0x18) &&
		    ParamFloat(node, 0x18) != (float)t->CurrentLocalSlot(6))
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_769270(t, nullptr);
		case1E:
			if (!gate(0x1e))
				return;
			t->SetCurrentStackState(0x1f);
			frameWaitTail();
			return;
		}
		if (node)
			node->TriggerGlobalScript(0x3b7, nullptr);
	case21:
		if (t->HasSavedCallStack())
		{
			const int result = t->PopFromStackAndSetCurrent(0x21);
			if (result == 1)
				return;
			if (result == -1)
			{
				popCleanup();
				return;
			}
		}
		else
		{
			popCleanup();
			return;
		}
		popCleanup();
		return;
	case1F:
		if (!gate(0x20))
			return;
		timerAcc = (float)t->CurrentLocalSlot(6) + Scene::TimePassed;
		goto timer1Check;
	case27:
		if (!gate(0x27))
			return;
		goto timer2Loop;
	timer2Loop:
		while (0.1f < (float)t->CurrentLocalSlot(7) || (float)t->CurrentLocalSlot(7) == 0.1f)
		{
			t->CurrentLocalSlot(7) = 0;
			{
				const float tenth = 0.1f;
				uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&tenth) };
				SendScript(ParamNode(CacheScriptNode, 0x274), -4, buf);
			}
			if (!gate(0x27))
				return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_769270(t, nullptr);
	case24:
		if (!gate(0x24))
			return;
		t->SetCurrentStackState(0x25);
		frameWaitTail();
		return;
	case25:
		if (!gate(0x26))
			return;
		t->CurrentLocalSlot(7) = (int)((float)t->CurrentLocalSlot(7) + Scene::RealTimePassed);
		goto timer2Loop;
	state0Tail:
		// State-1 re-entry merge: the loop above exits to the
		// same journal-2 mode block as state 0 (duplicated
		// here because the state-0 copy sits inside its block).
		if (node)
			node->_86B4B0(2);
		if (elem216(0x1c, 1) == 0 || (node->_86B4B0(2), elem216(0x1c, 2) == 0))
		{
			tmpMode = 1;
			if (node)
			{
				node->_86B4B0(2);
				node->_86B4B0(7);
			}
			SetParamWord(node, 0x30, elem216(0x1c, 1) == 0 ? 2 : 1);
		}
		else
		{
			tmpMode = 0;
			if (node)
				node->_86B4B0(7);
			SetParamWord(node, 0x30, 3);
		}
		if (node)
		{
			node->_86B4B0(2);
			node->_86B4B0(2);
		}
		{
			const float v = (elem216(0x1c, 1) == 0 && elem216(0x1c, 2) == 0) ? 0.0f : 1.0f;
			if (Node* const target = ParamNode(node, 0x14))
				target->CallPropertySetter(0x28, &v);
		}
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x24, 0);
		if (node)
			node->_86B4B0(0xb);
		setPosNode(elem65(0x40, 0), Vector4f(87.0f, 180.0f, 0.0f, 0.0f));
		{
			const uint32_t mode30 = ParamWord(node, 0x30);
			if (mode30 == 1)
			{
				if (node)
				{
					node->_86B4B0(0xb);
					node->_86B4B0(0xb);
				}
				const Vector4f box = boxSizeNode(elem65(0x40, 0));
				setPosNode(elem65(0x40, 1), Vector4f(87.0f, box.y + 180.0f + 48.0f, 0.0f, 0.0f));
				if (node)
					node->_86B4B0(8);
				SetParamWord(node, 0x34, 1);
			}
			else if (mode30 == 2)
			{
				if (node)
				{
					node->_86B4B0(0xb);
					node->_86B4B0(0xb);
				}
				const Vector4f box = boxSizeNode(elem65(0x40, 0));
				setPosNode(elem65(0x40, 1), Vector4f(87.0f, box.y + 180.0f + 48.0f, 0.0f, 0.0f));
				if (node)
					node->_86B4B0(8);
				SetParamWord(node, 0x34, 2);
			}
			else if (mode30 == 3)
			{
				if (node)
				{
					node->_86B4B0(0xb);
					node->_86B4B0(0xb);
				}
				const Vector4f box = boxSizeNode(elem65(0x40, 0));
				setPosNode(elem65(0x40, 1), Vector4f(87.0f, box.y + 180.0f + 48.0f, 0.0f, 0.0f));
				if (node)
				{
					node->_86B4B0(0xb);
					node->_86B4B0(0xb);
				}
				const Vector4f pos1 = getPosNode(elem65(0x40, 1));
				setPosNode(elem65(0x40, 2), Vector4f(87.0f, pos1.y + 28.0f, 0.0f, 0.0f));
				Vector4f size14;
				if (Node* const spr = ParamNode(node, 0x14))
				{
					if (EntityType::IsParentOf(tSprite, spr))
						static_cast<Sprite*>(spr)->GetSpriteSize(size14);
					if (EntityType::IsParentOf(tSprite, spr))
						static_cast<Sprite*>(spr)->SetSpriteSize(Vector4f(706.0f, size14.y, size14.z, 0.0f));
				}
			}
		}
		t->SetCurrentStackState(2);
		frameWaitTail();
		return;
	tailCommon:
		ScriptThread::CurrentScriptNode = node;
		Helper_769C50(t, nullptr);
		goto case5b;
	}

	// Native 0x7718B0 (thread handler for 0x3C2/0x3C3 thread D,
	// AddLocal x8: tINTEGER x6, tNUMBER x2), jump table states
	// 0..0x20 @0x772C38. Purpose: load-screen slot boot/refresh
	// machine: state 0 polls property 0x16/0xBFC on the
	// params+0x48 node to seed params+0x34 (with probe loops
	// over TriggerScript(0x4A,0x10C) on params+0x38), stamps
	// the params+0x40/0x1C entries, then gate-chains the
	// enable refreshes, the params+0x68 entry build loop
	// (local0 index, local6 y-accumulator +25/entry, slot-text
	// stamps from params+0x54, Helper_768A40 remaps), then
	// Helper_771150/767E00, PushToCallStack(Proc_767890) and
	// the three-stage 0.1s timer loop (local7 +=
	// RealTimePassed, Helper_769270 pulses, SendScript(-4) to
	// the Cache params+0x274 node) with frame-wait parks.
	// Gate -1 pops with 8 stack-size decrements.
	static void Proc_7718B0(ScriptThread* t)
	{
		Trace("[master_control_save_ctrl] thread 0x7718b0\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popCleanup = [&]() {
			for (int i = 0; i < 8; ++i)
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
		auto frameWaitTail = [&]() {
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto elem65 = [&](const unsigned listOff, const int idx) -> Node* {
			return (Node*)(uintptr_t)ListIndexWord(ParamWord(node, listOff), 65, idx);
		};
		auto localFloat = [&](const int slot) -> float& {
			return *reinterpret_cast<float*>(&t->CurrentLocalSlot(slot));
		};
		auto probeSlot = [&](const uint32_t slot) -> uint32_t {
			uint32_t buf[3] = { 0, ParamWord(node, 0x3c), slot };
			if (Node* const target = ParamNode(node, 0x38))
				target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
			return buf[0];
		};
		// Hoisted (uninitialized) so dispatch gotos to the
		// in-loop caseA/caseB/case8/case9/caseC labels below do
		// not cross initializations (compile-shape only).
		uint32_t slotTextD;
		uint32_t poll16D;
		uint32_t probeA;
		uint32_t probeB;
		uint32_t r2A;
		uint32_t r2B;
		uint32_t p0A;
		uint32_t pbA[1];
		uint32_t p0B;
		uint32_t pbB[1];
		if (state < 0 || state > 0x20)
		{
			popCleanup();
			return;
		}
		if (state == 0)
		{
			t->AdjustStackSize(8);
			uint32_t poll16 = 0;
			PollEntityProp(ParamNode(node, 0x48), 0x16, poll16);
			if (poll16 == 0)
			{
				uint32_t v = 0;
				PollScriptProp(ParamNode(node, 0x48), 0xbfc, v);
				bool seeded = false;
				if ((int32_t)v > 0)
				{
					uint32_t v1 = 0, v2 = 0;
					PollScriptProp(ParamNode(node, 0x48), 0xbfc, v1);
					PollScriptProp(ParamNode(node, 0x48), 0xbfc, v2);
					if ((int32_t)(v1 + 1) > 1 && (int32_t)(v2 + 1) < 0xc)
					{
						uint32_t v3 = 0;
						PollScriptProp(ParamNode(node, 0x48), 0xbfc, v3);
						if (node)
							node->_86B4B0(8);
						SetParamWord(node, 0x34, v3 + 1);
						seeded = true;
					}
				}
				if (!seeded)
				{
					if (node)
						node->_86B4B0(8);
					SetParamWord(node, 0x34, 2);
				}
			}
			else
			{
				uint32_t v = 0;
				PollScriptProp(ParamNode(node, 0x48), 0xbfc, v);
				if ((int32_t)v < 0)
				{
					if (node)
						node->_86B4B0(8);
					SetParamWord(node, 0x34, 1);
					uint32_t probe = probeSlot(0);
					while (probe == 0)
					{
						if (node)
							node->_86B4B0(8);
						SetParamWord(node, 0x34, ParamWord(node, 0x34) + 1);
						if ((int)ParamWord(node, 0x34) > 10)
							break;
						probe = probeSlot(ParamWord(node, 0x34) - 1);
					}
				}
				else
				{
					uint32_t probe = probeSlot(v);
					if (probe == 0)
					{
						if (node)
							node->_86B4B0(8);
						SetParamWord(node, 0x34, 1);
						probe = probeSlot(0);
						while (probe == 0)
						{
							if (node)
								node->_86B4B0(8);
							SetParamWord(node, 0x34, ParamWord(node, 0x34) + 1);
							if ((int)ParamWord(node, 0x34) > 10)
								break;
							probe = probeSlot(ParamWord(node, 0x34) - 1);
						}
					}
					else
					{
						uint32_t v2 = 0;
						PollScriptProp(ParamNode(node, 0x48), 0xbfc, v2);
						if (node)
							node->_86B4B0(8);
						SetParamWord(node, 0x34, v2 + 1);
					}
				}
			}
			if (node)
				node->_86B4B0(4);
			SetParamWord(node, 0x24, 0);
			if (node)
				node->_86B4B0(0xb);
			{
				int slot = (int)(uintptr_t)elem65(0x40, 0);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(t, &slot);
			}
		}
		else if (state == 2)
			goto case2;
		else if (state == 3)
			goto case3;
		else if (state == 4)
			goto case4;
		else if (state == 5)
			goto case5;
		else if (state == 6)
			goto case6;
		else if (state == 7)
			goto case7;
		else if (state == 8)
			goto case8;
		else if (state == 9)
			goto case9;
		else if (state == 10)
			goto caseA;
		else if (state == 11)
			goto caseB;
		else if (state == 12)
			goto caseC;
		else if (state == 13)
			goto caseD;
		else if (state == 14)
			goto caseE;
		else if (state == 15 || state == 16)
			goto caseF;
		else if (state == 17)
			goto case11;
		else if (state == 18)
			goto case12;
		else if (state == 19 || state == 20)
			goto case13;
		else if (state == 21)
			goto case15;
		else if (state == 22 || state == 23)
			goto case16;
		else if (state == 24)
			goto case18;
		else if (state == 25)
			goto case19;
		else if (state == 26 || state == 27)
			goto case1A;
		else if (state == 28)
			goto case1C;
		else if (state == 29)
			goto case1D;
		else if (state == 30 || state == 31)
			goto case1E;
		else if (state == 32)
			goto case20;
		// case 1 fallthrough (state 0 tail + state 1 entry).
	case1:
		if (!gate(1))
			return;
		if (node)
			node->_86B4B0(0xb);
		SetProp28One(elem65(0x40, 0));
		if (node)
			node->_86B4B0(0xb);
		if (Node* const e0 = elem65(0x40, 0))
			if (IsRegisteredNode(e0))
				e0->SetPos(Vector4f(87.0f, 204.0f, 0.0f, 0.0f));
		if (node)
		{
			node->_86B4B0(0xb);
			node->_86B4B0(2);
		}
		SetTextSlot(elem65(0x40, 0), (int)ListIndexWord(ParamWord(node, 0x1c), 216, 0));
		if (node)
			node->_86B4B0(0xb);
		{
			int slot = (int)(uintptr_t)elem65(0x40, 0);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
	case2:
		if (!gate(2))
			return;
		ScriptThread::CurrentScriptNode = node;
		Helper_767D30(t, nullptr);
	case3:
		if (!gate(3))
			return;
		{
			uint32_t poll31 = 0;
			PollEntityProp(ParamNode(node, 0x48), 0x31, poll31);
			SetTextSlot(ParamNode(node, 0x9c), (int)poll31);
			Vector4f size9c;
			if (Node* const spr = ParamNode(node, 0x9c))
			{
				if (EntityType::IsParentOf(tSprite, spr))
					static_cast<Sprite*>(spr)->GetSpriteSize(size9c);
				if (EntityType::IsParentOf(tSprite, spr))
					static_cast<Sprite*>(spr)->SetSpriteSize(Vector4f(StringWidthPlus1(spr), size9c.y, size9c.z, 0.0f));
			}
			int slot = (int)ParamWord(node, 0x90);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
	case4:
		if (!gate(4))
			return;
		{
			int slot = (int)ParamWord(node, 0xa0);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
	case5:
		if (!gate(5))
			return;
		if (node)
		{
			node->_86B4B0(0x16);
			node->_86B4B0(0x16);
		}
		{
			int slot = (int)(uintptr_t)elem65(0x6c, ListCountWord(ParamWord(node, 0x6c), 65) - 1);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
	case6:
		if (!gate(6))
			return;
		localFloat(6) = 180.0f;
		{
			uint32_t poll16 = 0;
			PollEntityProp(ParamNode(node, 0x48), 0x16, poll16);
			uint32_t probe = probeSlot(0);
			t->CurrentLocalSlot(0) = (poll16 == 1 && probe != 0) ? 0 : 1;
		}
		while (t->CurrentLocalSlot(0) < 0xb)
		{
			if (node)
				node->_86B4B0(0x15);
			{
				int slot = (int)(uintptr_t)elem65(0x68, t->CurrentLocalSlot(0));
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(t, &slot);
			}
		case7:
			if (!gate(7))
				return;
			if (node)
				node->_86B4B0(0x15);
			SetProp28One(elem65(0x68, t->CurrentLocalSlot(0)));
			slotTextD = 0;
			{
				poll16D = 0;
				PollEntityProp(ParamNode(node, 0x48), 0x16, poll16D);
				if (poll16D == 1)
				{
					if (node)
						node->_86B4B0(0x10);
					if ((int32_t)ListIndexWord(ParamWord(node, 0x54), 216, t->CurrentLocalSlot(0)) == 0xc5)
					{
						probeA = probeSlot((uint32_t)t->CurrentLocalSlot(0));
						if (probeA != 0)
						{
							if (node)
								node->_86B4B0(0x3e);
							SetParamWord(node, 0x10c, t->CurrentLocalSlot(0) == 0 ? 1 : 0x58);
							if (node)
								node->_86B4B0(0x10);
							ListAssignWord(ParamWord(node, 0x54), 216, t->CurrentLocalSlot(0), ParamWord(node, 0x10c));
							{
								uint32_t buf[3] = { ParamWord(node, 0x3c), (uint32_t)t->CurrentLocalSlot(0), ParamWord(node, 0x44) };
								if (Node* const target = ParamNode(node, 0x38))
									target->TriggerScript(0x47, 0x109, (const uint8_t*)buf);
							}
						caseA:
							if (!gate(10))
								return;
							if (node)
								node->_86B4B0(0x3f);
							SetParamWord(node, 0x110, 0x1e);
							r2A = 0;
							{
								uint32_t buf[1] = { 0 };
								if (Node* const target = ParamNode(node, 0x38))
									target->TriggerScript(0x49, 0x10b, (const uint8_t*)buf);
								r2A = buf[0];
							}
							if (r2A == 0)
							{
								p0A = 0;
								PollEntityProp(ParamNode(node, 0x48), 0, p0A);
								pbA[0] = p0A;
								ScriptThread::CurrentScriptNode = node;
								Helper_768A40(t, (int*)pbA);
							caseB:
								if (!gate(11))
									return;
								if (node)
									node->_86B4B0(0x14);
								ListAssignWord(ParamWord(node, 0x64), 216, t->CurrentLocalSlot(0), ParamWord(node, 0x110));
								if (node)
									node->_86B4B0(0x12);
								ListAssignWord(ParamWord(node, 0x5c), 216, t->CurrentLocalSlot(0), ParamWord(node, 0x10c));
								if (node)
									node->_86B4B0(0x13);
								{
									uint32_t p1 = 0;
									PollEntityProp(ParamNode(node, 0x48), 1, p1);
									ListAssignWord(ParamWord(node, 0x60), 216, t->CurrentLocalSlot(0), p1);
								}
							}
							else
							{
								if (node)
									node->_86B4B0(0x11);
								ListAssignWord(ParamWord(node, 0x58), 50, t->CurrentLocalSlot(0), (uint32_t)(uintptr_t)"");
								if (node)
									node->_86B4B0(0x14);
								ListAssignWord(ParamWord(node, 0x64), 216, t->CurrentLocalSlot(0), 0xffffffff);
								if (node)
									node->_86B4B0(0x12);
								ListAssignWord(ParamWord(node, 0x5c), 216, t->CurrentLocalSlot(0), 0xffffffff);
								if (node)
									node->_86B4B0(0x13);
								ListAssignWord(ParamWord(node, 0x60), 216, t->CurrentLocalSlot(0), 0xffffffff);
							}
						}
					}
					if (node)
					{
						node->_86B4B0(0x15);
						node->_86B4B0(0x10);
					}
					slotTextD = ListIndexWord(ParamWord(node, 0x54), 216, t->CurrentLocalSlot(0));
				}
				else
				{
					if (node)
						node->_86B4B0(0x10);
					if ((int32_t)ListIndexWord(ParamWord(node, 0x54), 216, t->CurrentLocalSlot(0) - 1) == 0xc5 ||
					    (node->_86B4B0(0x10), (int32_t)ListIndexWord(ParamWord(node, 0x54), 216, t->CurrentLocalSlot(0) - 1) == 0x10f))
					{
						probeB = probeSlot((uint32_t)t->CurrentLocalSlot(0));
						if (probeB != 0)
						{
							if (node)
								node->_86B4B0(0x3e);
							SetParamWord(node, 0x10c, t->CurrentLocalSlot(0) == 0 ? 1 : 0x58);
							if (node)
								node->_86B4B0(0x10);
							ListAssignWord(ParamWord(node, 0x54), 216, t->CurrentLocalSlot(0) - 1, ParamWord(node, 0x10c));
							{
								uint32_t buf[3] = { ParamWord(node, 0x3c), (uint32_t)t->CurrentLocalSlot(0), ParamWord(node, 0x44) };
								if (Node* const target = ParamNode(node, 0x38))
									target->TriggerScript(0x47, 0x109, (const uint8_t*)buf);
							}
						case8:
							if (!gate(8))
								return;
							if (node)
								node->_86B4B0(0x3f);
							SetParamWord(node, 0x110, 0x1e);
							r2B = 0;
							{
								uint32_t buf[1] = { 0 };
								if (Node* const target = ParamNode(node, 0x38))
									target->TriggerScript(0x49, 0x10b, (const uint8_t*)buf);
								r2B = buf[0];
							}
							if (r2B == 0)
							{
								p0B = 0;
								PollEntityProp(ParamNode(node, 0x48), 0, p0B);
								pbB[0] = p0B;
								ScriptThread::CurrentScriptNode = node;
								Helper_768A40(t, (int*)pbB);
							case9:
								if (!gate(9))
									return;
								if (node)
									node->_86B4B0(0x14);
								ListAssignWord(ParamWord(node, 0x64), 216, t->CurrentLocalSlot(0) - 1, ParamWord(node, 0x110));
								if (node)
									node->_86B4B0(0x12);
								ListAssignWord(ParamWord(node, 0x5c), 216, t->CurrentLocalSlot(0) - 1, ParamWord(node, 0x10c));
								if (node)
									node->_86B4B0(0x13);
								{
									uint32_t p1 = 0;
									PollEntityProp(ParamNode(node, 0x48), 1, p1);
									ListAssignWord(ParamWord(node, 0x60), 216, t->CurrentLocalSlot(0) - 1, p1);
								}
							}
							else
							{
								if (node)
									node->_86B4B0(0x11);
								ListAssignWord(ParamWord(node, 0x58), 50, t->CurrentLocalSlot(0) - 1, (uint32_t)(uintptr_t)"");
								if (node)
									node->_86B4B0(0x14);
								ListAssignWord(ParamWord(node, 0x64), 216, t->CurrentLocalSlot(0) - 1, 0xffffffff);
								if (node)
									node->_86B4B0(0x12);
								ListAssignWord(ParamWord(node, 0x5c), 216, t->CurrentLocalSlot(0) - 1, 0xffffffff);
								if (node)
									node->_86B4B0(0x13);
								ListAssignWord(ParamWord(node, 0x60), 216, t->CurrentLocalSlot(0) - 1, 0xffffffff);
							}
						}
					}
					if (node)
					{
						node->_86B4B0(0x15);
						node->_86B4B0(0x10);
					}
					slotTextD = ListIndexWord(ParamWord(node, 0x54), 216, t->CurrentLocalSlot(0) - 1);
				}
			}
			SetTextSlot(elem65(0x68, t->CurrentLocalSlot(0)), (int)slotTextD);
			if (node)
				node->_86B4B0(0x15);
			if (Node* const e = elem65(0x68, t->CurrentLocalSlot(0)))
				if (IsRegisteredNode(e))
					e->SetPos(Vector4f(87.0f, localFloat(6), 0.0f, 0.0f));
			if (node)
				node->_86B4B0(0x15);
			{
				int slot = (int)(uintptr_t)elem65(0x68, t->CurrentLocalSlot(0));
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(t, &slot);
			}
		caseC:
			if (!gate(12))
				return;
			localFloat(6) += 25.0f;
			t->CurrentLocalSlot(0) += 1;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_771150(t, nullptr);
	caseD:
		if (!gate(13))
			return;
		{
			int slot = (int)ParamWord(node, 0x34) - 1;
			ScriptThread::CurrentScriptNode = node;
			Helper_767E00(t, &slot);
		}
	caseE:
		if (!gate(14))
			return;
		t->SetCurrentStackState(15);
		frameWaitTail();
		return;
	caseF:
		if (!gate(16))
			return;
		SetProp28One(ParamNode(node, 0x14));
		{
			int slot = (int)ParamWord(node, 0x14);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
	case11:
		if (!gate(17))
			return;
		{
			int slot = (int)ParamWord(node, 0xd0);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
	case12:
		if (!gate(18))
			return;
		t->SetCurrentStackState(19);
		t->PushToCallStack(&Proc_767890, 0, node, (void*)GlobalScriptsArray[175]);
		return;
	case13:
		if (!gate(20))
			return;
		localFloat(7) = 0.0f;
		goto timerA;
	case15:
		if (!gate(21))
			return;
		t->SetCurrentStackState(22);
		frameWaitTail();
		return;
	case16:
		if (!gate(23))
			return;
		localFloat(7) += Scene::RealTimePassed;
		goto timerA;
	case18:
		if (!gate(24))
			return;
		goto timerB;
	case19:
		if (!gate(25))
			return;
		t->SetCurrentStackState(26);
		frameWaitTail();
		return;
	case1A:
		if (!gate(27))
			return;
		localFloat(7) += Scene::RealTimePassed;
		goto timerB;
	case1C:
		if (!gate(28))
			return;
		goto timerC;
	case1D:
		if (!gate(29))
			return;
		t->SetCurrentStackState(30);
		frameWaitTail();
		return;
	case1E:
		if (!gate(31))
			return;
		localFloat(7) += Scene::RealTimePassed;
		goto timerC;
	case20:
		if (!gate(32))
			return;
		goto timerA;
	timerA:
		for (;;)
		{
			if (localFloat(7) <= 0.1f && localFloat(7) != 0.1f)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_769270(t, nullptr);
				goto case15;
			}
			localFloat(7) = 0.0f;
			{
				const float tenth = 0.1f;
				uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&tenth) };
				SendScript(ParamNode(CacheScriptNode, 0x274), -4, buf);
			}
		timerB:
			if (!gate(24))
				return;
			goto timerBbody;
		}
	timerBbody:
		if (localFloat(7) <= 0.1f && localFloat(7) != 0.1f)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_769270(t, nullptr);
			goto case19;
		}
		localFloat(7) = 0.0f;
		{
			const float tenth = 0.1f;
			uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&tenth) };
			SendScript(ParamNode(CacheScriptNode, 0x274), -4, buf);
		}
	case1Cbody:
		if (!gate(28))
			return;
		goto timerC;
	timerC:
		if (localFloat(7) <= 0.1f && localFloat(7) != 0.1f)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_769270(t, nullptr);
			goto case1D;
		}
		localFloat(7) = 0.0f;
		{
			const float tenth = 0.1f;
			uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&tenth) };
			SendScript(ParamNode(CacheScriptNode, 0x274), -4, buf);
		}
		if (!gate(32))
			return;
		goto timerA;
	}

	// Purpose: control-id word from the Cache254 params+0x30
	// node (states 76BC70/772CC0 input-id comparisons).
	static uint32_t CtrlIdWord(const unsigned off)
	{
		return ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x30), off);
	}
	// Purpose: elem216[1]/[2] "has slot" test pair with the
	// journal-2 stamps (states 76BC70/772CC0 branch guards):
	// journals 2, tests index 2 nonzero, journals 2 again and
	// tests index 1 nonzero; returns true when either hits.
	static bool HasSlotEntry(Node* node)
	{
		if (!node)
			return false;
		node->_86B4B0(2);
		if ((int32_t)ListIndexWord(ParamWord(node, 0x1c), 216, 2) != 0)
			return true;
		node->_86B4B0(2);
		return (int32_t)ListIndexWord(ParamWord(node, 0x1c), 216, 1) != 0;
	}

	// Native 0x76BC70 (method id 0x3C2, thread Proc_76A7C0).
	// Purpose: input-id dispatcher for the save-slot machine:
	// scene-time refresh (journal 4) with id70/id74 selection
	// steps (params+0x34 wrap, click sound, Helper_769C50);
	// id94 runs Helper_767BB0 then TriggerGlobalScript
	// 0x3B5/0x3B7 on params+0x48 and the 0x48CDF0 self-store
	// (Proc_76A7C0, a2=-1); id98 branches on params+0x124/
	// +0x128 (0/5/6, same 0x3B5/0x3AE/0x3B7 sends); id90 with
	// params+0x18==0 sends 0x3AE and stores; tail journals 6
	// and records the input id in params+0x2C; Decrease tail.
	// Bails to Decrease whenever the thread gains a saved
	// callstack.
	static void State_76BC70(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl] state 0x76bc70\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		const uint32_t inputId = ArgWord(args);
		auto bail = [&]() { return t && t->HasSavedCallStack(); };
		auto decrease = [&]() {
			if (t)
				t->DecreaseStateMessageCount();
		};
		auto trig48 = [&](const int scriptId, void* buf) {
			if (Node* const target = ParamNode(node, 0x48))
				target->TriggerGlobalScript(scriptId, buf);
		};
		auto storeThreadC = [&]() {
			t->StoreMethodInformation(&Proc_76A7C0, -1, nullptr, node, nullptr);
		};
		const int32_t sceneTime = (int32_t)ParamWord(ParamNode(CacheScriptNode, 0x274), 8);
		if ((int32_t)ParamWord(node, 0x28) < sceneTime - (int32_t)ParamWord(node, 0x24) ||
		    inputId != ParamWord(node, 0x2c))
		{
			node->_86B4B0(4);
			SetParamWord(node, 0x24, (uint32_t)sceneTime);
			if (inputId == CtrlIdWord(0x70))
			{
				t->CurrentLocalSlot(1) = (int)ParamWord(node, 0x34);
				if (ParamWord(node, 0x30) == 3)
				{
					node->_86B4B0(8);
					SetParamWord(node, 0x34, ParamWord(node, 0x34) + 1);
					if ((int32_t)ParamWord(node, 0x34) > 2)
					{
						node->_86B4B0(8);
						SetParamWord(node, 0x34, 1);
					}
				}
				if (t->CurrentLocalSlot(1) != (int)ParamWord(node, 0x34))
				{
					SendClickSound();
					if (bail())
					{
						decrease();
						return;
					}
				}
				ScriptThread::CurrentScriptNode = node;
				Helper_769C50(t, nullptr);
				if (bail())
				{
					decrease();
					return;
				}
			}
			if (inputId == CtrlIdWord(0x74))
			{
				t->CurrentLocalSlot(1) = (int)ParamWord(node, 0x34);
				if (ParamWord(node, 0x30) == 3)
				{
					node->_86B4B0(8);
					SetParamWord(node, 0x34, ParamWord(node, 0x34) - 1);
					if ((int32_t)ParamWord(node, 0x34) < 1)
					{
						node->_86B4B0(8);
						SetParamWord(node, 0x34, 2);
					}
				}
				if (t->CurrentLocalSlot(1) != (int)ParamWord(node, 0x34))
				{
					SendClickSound();
					if (bail())
					{
						decrease();
						return;
					}
				}
				ScriptThread::CurrentScriptNode = node;
				Helper_769C50(t, nullptr);
				if (bail())
				{
					decrease();
					return;
				}
			}
		}
		if (inputId == CtrlIdWord(0x94))
		{
			SendClickSound();
			if (bail())
			{
				decrease();
				return;
			}
			ScriptThread::CurrentScriptNode = node;
			Helper_767BB0(t, nullptr);
			if (bail())
			{
				decrease();
				return;
			}
			bool doStore = false;
			if (ParamFloat(node, 0x18) <= 0.0f)
			{
				if (HasSlotEntry(node))
				{
					uint32_t buf[1] = { ParamWord(node, 0x34) };
					trig48(0x3b5, buf);
				}
				else if (ParamWord(node, 0x120) == 0)
				{
					trig48(0x3b7, nullptr);
				}
				doStore = true;
			}
			else
			{
				trig48(0x3b7, nullptr);
				doStore = true;
			}
			if (doStore)
			{
				if (bail())
				{
					decrease();
					return;
				}
				storeThreadC();
				if (bail())
				{
					decrease();
					return;
				}
			}
		}
		if (inputId == CtrlIdWord(0x98))
		{
			bool toTail = false;
			if (ParamWord(node, 0x124) == 1)
			{
				const uint32_t kind = ParamWord(node, 0x128);
				if (kind == 0)
				{
					t->CurrentLocalSlot(2) = 1;
				}
				else if (kind == 5)
				{
					if (ParamFloat(node, 0x18) == 0.0f)
					{
						if (HasSlotEntry(node))
						{
							SendClickSound();
							if (bail())
							{
								decrease();
								return;
							}
							trig48(0x3ae, nullptr);
							if (bail())
							{
								decrease();
								return;
							}
							storeThreadC();
							if (bail())
							{
								decrease();
								return;
							}
						}
					}
				}
				else if (kind == 6)
				{
					SendClickSound();
					if (bail())
					{
						decrease();
						return;
					}
					ScriptThread::CurrentScriptNode = node;
					Helper_767BB0(t, nullptr);
					if (bail())
					{
						decrease();
						return;
					}
					if (0.0f < ParamFloat(node, 0x18))
					{
						trig48(0x3b7, nullptr);
					}
					else if (HasSlotEntry(node))
					{
						uint32_t buf[1] = { ParamWord(node, 0x34) };
						trig48(0x3b5, buf);
					}
					else if (ParamWord(node, 0x120) == 0)
					{
						trig48(0x3b7, nullptr);
					}
					if (bail())
					{
						decrease();
						return;
					}
					storeThreadC();
					if (bail())
					{
						decrease();
						return;
					}
				}
			}
			else if ((int32_t)ParamWord(node, 0x12c) >= 0)
			{
				SendClickSound();
				if (bail())
				{
					decrease();
					return;
				}
				ScriptThread::CurrentScriptNode = node;
				Helper_767BB0(t, nullptr);
				if (bail())
				{
					decrease();
					return;
				}
				if (0.0f < ParamFloat(node, 0x18))
				{
					trig48(0x3b7, nullptr);
				}
				else if (HasSlotEntry(node))
				{
					uint32_t buf[1] = { ParamWord(node, 0x34) };
					trig48(0x3b5, buf);
				}
				else if (ParamWord(node, 0x120) == 0)
				{
					trig48(0x3b7, nullptr);
				}
				if (bail())
				{
					decrease();
					return;
				}
				storeThreadC();
				if (bail())
				{
					decrease();
					return;
				}
			}
			else
				toTail = true;
			if (!toTail && ParamWord(node, 0x124) != 1 && (int32_t)ParamWord(node, 0x12c) < 0)
				toTail = true;
			(void)toTail;
		}
		if (inputId == CtrlIdWord(0x90) && ParamFloat(node, 0x18) == 0.0f)
		{
			if (HasSlotEntry(node))
			{
				t->CurrentLocalSlot(2) = 0;
				SendClickSound();
				if (bail())
				{
					decrease();
					return;
				}
				trig48(0x3ae, nullptr);
				if (bail())
				{
					decrease();
					return;
				}
				storeThreadC();
				if (bail())
				{
					decrease();
					return;
				}
			}
		}
		node->_86B4B0(6);
		SetParamWord(node, 0x2c, inputId);
		decrease();
	}

	// Native 0x76C420 (method id 0x3C3, thread Proc_76A7C0).
	// Purpose: mode dispatcher (args word1 -> local3): modes
	// 0/1 stamp local4=2; mode 2 finds args word0 in the
	// params+0x40 entity list (op7, journal 0xB), bounds-checks
	// it, sets params+0x34, runs Helper_769C50 and the click
	// sound (params+0x12C stamped on the journal-0x46 tail);
	// mode 3 stamps params+0x12C=-1; modes 4/5 stamp
	// params+0x128 via poll-3/0 and apply the polled text
	// colour (properties 4/5, then 6 again when polled
	// nonzero), stamping params+0x124=1/0 (journal 0x44).
	// DecreaseStateMessageCount on every exit.
	static void State_76C420(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl] state 0x76c420\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		auto decrease = [&]() {
			if (t)
				t->DecreaseStateMessageCount();
		};
		Node* const arg0Node = args ? (Node*)(uintptr_t)*reinterpret_cast<const uint32_t*>(args) : nullptr;
		const uint32_t mode = args ? reinterpret_cast<const uint32_t*>(args)[1] : 0;
		t->CurrentLocalSlot(3) = (int)mode;
		if (mode == 0 || mode == 1)
		{
			t->CurrentLocalSlot(4) = 2;
			decrease();
			return;
		}
		if (mode == 2)
		{
			node->_86B4B0(0xb);
			const int idx = ListFindIndex65(ParamWord(node, 0x40), ArgWord(args));
			t->CurrentLocalSlot(5) = idx;
			node->_86B4B0(0xb);
			if (idx < 0 || ListCountWord(ParamWord(node, 0x40), 65) <= idx)
			{
				node->_86B4B0(0x46);
				SetParamWord(node, 0x12c, (uint32_t)idx);
				decrease();
				return;
			}
			node->_86B4B0(8);
			SetParamWord(node, 0x34, (uint32_t)idx);
			ScriptThread::CurrentScriptNode = node;
			Helper_769C50(t, nullptr);
			if (!t || !t->HasSavedCallStack())
			{
				SendClickSound();
				if (!t || !t->HasSavedCallStack())
				{
					node->_86B4B0(0x46);
					SetParamWord(node, 0x12c, (uint32_t)t->CurrentLocalSlot(5));
				}
			}
			decrease();
			return;
		}
		if (mode == 3)
		{
			node->_86B4B0(0x46);
			SetParamWord(node, 0x12c, 0xffffffff);
			decrease();
			return;
		}
		if (mode == 4)
		{
			node->_86B4B0(0x46);
			SetParamWord(node, 0x12c, 0xffffffff);
			uint32_t poll3 = 0;
			PollEntityProp(arg0Node, 3, poll3);
			node->_86B4B0(0x45);
			SetParamWord(node, 0x128, poll3);
			SendClickSound();
			if (!t || !t->HasSavedCallStack())
			{
				ApplyPolledColor(arg0Node, 4);
				uint32_t poll6 = 0;
				PollEntityProp(arg0Node, 6, poll6);
				if (poll6 != 0)
				{
					PollEntityProp(arg0Node, 6, poll6);
					ApplyPolledColor(arg0Node, 4);
				}
				node->_86B4B0(0x44);
				SetParamWord(node, 0x124, 1);
			}
			decrease();
			return;
		}
		if (mode == 5)
		{
			node->_86B4B0(0x46);
			SetParamWord(node, 0x12c, 0xffffffff);
			node->_86B4B0(0x45);
			SetParamWord(node, 0x128, 0);
			ApplyPolledColor(arg0Node, 5);
			uint32_t poll6 = 0;
			PollEntityProp(arg0Node, 6, poll6);
			if (poll6 != 0)
			{
				PollEntityProp(arg0Node, 6, poll6);
				ApplyPolledColor(arg0Node, 5);
			}
			node->_86B4B0(0x44);
			SetParamWord(node, 0x124, 0);
			decrease();
			return;
		}
		decrease();
	}

	// Native 0x775280 (method id 0x3C3, thread Proc_7718B0).
	// Purpose: thread-D twin of State_76C420: mode 2 finds the
	// args node in the params+0x68 list (journal 0x15), sets
	// params+0x34 = idx+1, runs Helper_771150 and the click
	// sound; modes 0/1/3/4/5 mirror 76C420 (poll-3 stamp,
	// polled colour properties 4/5 + 6 repeat, params+0x124).
	// DecreaseStateMessageCount on every exit.
	static void State_775280(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl] state 0x775280\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		auto decrease = [&]() {
			if (t)
				t->DecreaseStateMessageCount();
		};
		Node* const arg0Node = args ? (Node*)(uintptr_t)*reinterpret_cast<const uint32_t*>(args) : nullptr;
		const uint32_t mode = args ? reinterpret_cast<const uint32_t*>(args)[1] : 0;
		t->CurrentLocalSlot(3) = (int)mode;
		if (mode == 0 || mode == 1)
		{
			t->CurrentLocalSlot(4) = 2;
			decrease();
			return;
		}
		if (mode == 2)
		{
			node->_86B4B0(0x15);
			const int idx = ListFindIndex65(ParamWord(node, 0x68), ArgWord(args));
			t->CurrentLocalSlot(5) = idx;
			node->_86B4B0(0x15);
			if (idx < 0 || ListCountWord(ParamWord(node, 0x68), 65) <= idx)
			{
				node->_86B4B0(0x46);
				SetParamWord(node, 0x12c, (uint32_t)idx);
				decrease();
				return;
			}
			node->_86B4B0(8);
			SetParamWord(node, 0x34, (uint32_t)(idx + 1));
			ScriptThread::CurrentScriptNode = node;
			Helper_771150(t, nullptr);
			if (!t || !t->HasSavedCallStack())
			{
				SendClickSound();
				if (!t || !t->HasSavedCallStack())
				{
					node->_86B4B0(0x46);
					SetParamWord(node, 0x12c, (uint32_t)t->CurrentLocalSlot(5));
				}
			}
			decrease();
			return;
		}
		if (mode == 3)
		{
			node->_86B4B0(0x46);
			SetParamWord(node, 0x12c, 0xffffffff);
			decrease();
			return;
		}
		if (mode == 4)
		{
			node->_86B4B0(0x46);
			SetParamWord(node, 0x12c, 0xffffffff);
			uint32_t poll3 = 0;
			PollEntityProp(arg0Node, 3, poll3);
			node->_86B4B0(0x45);
			SetParamWord(node, 0x128, poll3);
			SendClickSound();
			if (!t || !t->HasSavedCallStack())
			{
				ApplyPolledColor(arg0Node, 4);
				uint32_t poll6 = 0;
				PollEntityProp(arg0Node, 6, poll6);
				if (poll6 != 0)
				{
					PollEntityProp(arg0Node, 6, poll6);
					ApplyPolledColor(arg0Node, 4);
				}
				node->_86B4B0(0x44);
				SetParamWord(node, 0x124, 1);
			}
			decrease();
			return;
		}
		if (mode == 5)
		{
			node->_86B4B0(0x46);
			SetParamWord(node, 0x12c, 0xffffffff);
			node->_86B4B0(0x45);
			SetParamWord(node, 0x128, 0);
			ApplyPolledColor(arg0Node, 5);
			uint32_t poll6 = 0;
			PollEntityProp(arg0Node, 6, poll6);
			if (poll6 != 0)
			{
				PollEntityProp(arg0Node, 6, poll6);
				ApplyPolledColor(arg0Node, 5);
			}
			node->_86B4B0(0x44);
			SetParamWord(node, 0x124, 0);
			decrease();
			return;
		}
		decrease();
	}

	// Native 0x772CC0 (method id 0x3C2, thread Proc_7718B0).
	// Purpose: input-id dispatcher for the load-slot machine:
	// scene-time refresh with id70/id74 selection steps
	// (Helper_771380/@0x771620); id94 (flag-field gated) runs
	// the full slot-detail layout, the disable refresh,
	// SendClick + property-0xC00 clear + TriggerGlobalScript
	// 0x3B5 on params+0x48 and the 0x48CDF0 store; id98
	// branches on params+0x124/+0x128 (0/5/6/7 and the
	// params+0x12C>=0 path) with probe-gated short layouts
	// and 0x3B5/0x3B6/0x3AE sends; idA4 probe-gated full
	// layout + 0x3B6 + store. Tail: journal 6, params+0x2C =
	// input id, Decrease. Bails to Decrease on saved
	// callstack throughout. Layout/disable target lists are
	// asm-verified (SetPos sequence 9C,A0,98,8C,90,88,A0,90).
	static void State_772CC0(ScriptThread* t, void* args)
	{
		Trace("[master_control_save_ctrl] state 0x772cc0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		const uint32_t inputId = ArgWord(args);
		auto bail = [&]() { return t && t->HasSavedCallStack(); };
		auto decrease = [&]() {
			if (t)
				t->DecreaseStateMessageCount();
		};
		auto trig48 = [&](const int scriptId, void* buf) {
			if (Node* const target = ParamNode(node, 0x48))
				target->TriggerGlobalScript(scriptId, buf);
		};
		auto storeThreadD = [&]() {
			t->StoreMethodInformation(&Proc_7718B0, -1, nullptr, node, nullptr);
		};
		auto disableOne = [&](const unsigned off) -> bool {
			int slot = (int)ParamWord(node, off);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
			return !bail();
		};
		auto setPosN = [&](Node* n, const Vector4f& v) {
			if (n && IsRegisteredNode(n))
				n->SetPos(v);
		};
		auto getPosN = [&](Node* n) -> Vector4f {
			Vector4f v;
			if (n && IsRegisteredNode(n))
				n->GetPos(v);
			return v;
		};
		auto boxSizeN = [&](Node* n) -> Vector4f {
			Vector4f v;
			if (n && EntityType::IsParentOf(tTextBox, n))
				static_cast<TextBox*>(n)->GetActualBoxSize(v);
			return v;
		};
		auto layoutFull = [&]() {
			const float p130 = ParamFloat(node, 0x130);
			const float p134 = ParamFloat(node, 0x134);
			const float p138 = ParamFloat(node, 0x138);
			Node* const n9c = ParamNode(node, 0x9c);
			Node* const nA0 = ParamNode(node, 0xa0);
			Node* const n98 = ParamNode(node, 0x98);
			setPosN(n9c, Vector4f(p130, 538.0f, 0.0f, 0.0f));
			Vector4f pos9c = getPosN(n9c);
			Vector4f box9c = boxSizeN(n9c);
			setPosN(nA0, Vector4f(pos9c.x + box9c.x + 70.0f, 538.0f, 0.0f, 0.0f));
			Vector4f posA0 = getPosN(nA0);
			Vector4f boxA0 = boxSizeN(nA0);
			setPosN(n98, Vector4f(posA0.x + boxA0.x + 70.0f, 538.0f, 0.0f, 0.0f));
			pos9c = getPosN(n9c);
			setPosN(ParamNode(node, 0x8c), Vector4f(pos9c.x - p138, p134, 0.0f, 0.0f));
			posA0 = getPosN(nA0);
			setPosN(ParamNode(node, 0x90), Vector4f(posA0.x - p138, p134, 0.0f, 0.0f));
			Vector4f pos98 = getPosN(n98);
			setPosN(ParamNode(node, 0x88), Vector4f(pos98.x - p138, p134, 0.0f, 0.0f));
			setPosN(nA0, Vector4f(p130, 538.0f, 0.0f, 0.0f));
			posA0 = getPosN(nA0);
			setPosN(ParamNode(node, 0x90), Vector4f(posA0.x - p138, p134, 0.0f, 0.0f));
		};
		auto layoutShort = [&]() {
			const float p130 = ParamFloat(node, 0x130);
			const float p134 = ParamFloat(node, 0x134);
			const float p138 = ParamFloat(node, 0x138);
			Node* const n9c = ParamNode(node, 0x9c);
			setPosN(n9c, Vector4f(p130, 538.0f, 0.0f, 0.0f));
			Vector4f pos = getPosN(n9c);
			setPosN(ParamNode(node, 0x8c), Vector4f(pos.x - p138, p134, 0.0f, 0.0f));
		};
		auto disableSetA = [&]() -> bool {
			static const unsigned offs[] = { 0x9c, 0x8c, 0x98, 0x88, 0xa4, 0x94 };
			for (unsigned off : offs)
				if (!disableOne(off))
					return false;
			if (node)
				node->_86B4B0(0xb);
			{
				int slot = (int)(uintptr_t)((Node*)(uintptr_t)ListIndexWord(ParamWord(node, 0x40), 65, 0));
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(t, &slot);
				if (bail())
					return false;
			}
			if (node)
				node->_86B4B0(0xb);
			setPosN((Node*)(uintptr_t)ListIndexWord(ParamWord(node, 0x40), 65, 0),
			        Vector4f(87.0f, 204.0f, 0.0f, 0.0f));
			return true;
		};
		auto probe34m1 = [&]() -> uint32_t {
			uint32_t buf[3] = { 0, ParamWord(node, 0x3c), ParamWord(node, 0x34) - 1 };
			if (Node* const target = ParamNode(node, 0x38))
				target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
			return buf[0];
		};
		const int32_t sceneTime = (int32_t)ParamWord(ParamNode(CacheScriptNode, 0x274), 8);
		if ((int32_t)ParamWord(node, 0x28) < sceneTime - (int32_t)ParamWord(node, 0x24) ||
		    inputId != ParamWord(node, 0x2c))
		{
			node->_86B4B0(4);
			SetParamWord(node, 0x24, (uint32_t)sceneTime);
			if (inputId == CtrlIdWord(0x70))
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_771380(t, nullptr);
				if (bail())
				{
					decrease();
					return;
				}
			}
			else if (inputId == CtrlIdWord(0x74))
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_771620(t, nullptr);
				if (bail())
				{
					decrease();
					return;
				}
			}
		}
		if (inputId == CtrlIdWord(0x94) &&
		    (FlagsWordD8(ParamNode(node, 0x78)) & 0x7ff0000) != 0x1400000)
		{
			layoutFull();
			static const unsigned offs[] = { 0x9c, 0x8c, 0xa4, 0x94 };
			for (unsigned off : offs)
				if (!disableOne(off))
				{
					decrease();
					return;
				}
			if (node)
				node->_86B4B0(0xb);
			{
				int slot = (int)(uintptr_t)((Node*)(uintptr_t)ListIndexWord(ParamWord(node, 0x40), 65, 0));
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(t, &slot);
				if (bail())
				{
					decrease();
					return;
				}
			}
			if (node)
				node->_86B4B0(0xb);
			setPosN((Node*)(uintptr_t)ListIndexWord(ParamWord(node, 0x40), 65, 0),
			        Vector4f(87.0f, 204.0f, 0.0f, 0.0f));
			SendClickSound();
			if (bail())
			{
				decrease();
				return;
			}
			{
				const float zero = 0.0f;
				if (Node* const target = ParamNode(node, 0x48))
					target->CallPropertySetter(0xc00, &zero);
			}
			{
				uint32_t buf[1] = { ParamWord(node, 0x34) };
				trig48(0x3b5, buf);
			}
			if (bail())
			{
				decrease();
				return;
			}
			storeThreadD();
			if (bail())
			{
				decrease();
				return;
			}
		}
		if (inputId == CtrlIdWord(0x98))
		{
			if (ParamWord(node, 0x124) == 1)
			{
				const uint32_t kind = ParamWord(node, 0x128);
				if (kind == 0)
				{
					t->CurrentLocalSlot(1) = 0;
				}
				else if (kind == 5)
				{
					layoutShort();
					if (!disableSetA())
					{
						decrease();
						return;
					}
					SendClickSound();
					if (bail())
					{
						decrease();
						return;
					}
					trig48(0x3ae, nullptr);
					if (bail())
					{
						decrease();
						return;
					}
					storeThreadD();
					if (bail())
					{
						decrease();
						return;
					}
				}
				else if (kind == 6)
				{
					if ((FlagsWordD8(ParamNode(node, 0x78)) & 0x7ff0000) != 0x1400000)
					{
						t->CurrentLocalSlot(2) = (int)ParamWord(node, 0x34) - 1;
						if (probe34m1() != 0)
						{
							layoutShort();
							if (!disableSetA())
							{
								decrease();
								return;
							}
							SendClickSound();
							if (bail())
							{
								decrease();
								return;
							}
							{
								uint32_t buf[1] = { ParamWord(node, 0x34) };
								trig48(0x3b5, buf);
							}
							if (bail())
							{
								decrease();
								return;
							}
							storeThreadD();
							if (bail())
							{
								decrease();
								return;
							}
						}
					}
				}
				else if (kind == 7)
				{
					t->CurrentLocalSlot(2) = (int)ParamWord(node, 0x34) - 1;
					if (probe34m1() != 0)
					{
						layoutShort();
						if (!disableSetA())
						{
							decrease();
							return;
						}
						SendClickSound();
						if (bail())
						{
							decrease();
							return;
						}
						{
							uint32_t buf[1] = { ParamWord(node, 0x34) };
							trig48(0x3b6, buf);
						}
						if (bail())
						{
							decrease();
							return;
						}
						storeThreadD();
						if (bail())
						{
							decrease();
							return;
						}
					}
				}
			}
			else if ((int32_t)ParamWord(node, 0x12c) >= 0)
			{
				t->CurrentLocalSlot(2) = (int)ParamWord(node, 0x34) - 1;
				uint32_t poll16 = 0;
				bool goLayout = probe34m1() != 0;
				if (!goLayout)
				{
					PollEntityProp(ParamNode(node, 0x48), 0x16, poll16);
					if (poll16 == 0)
						goLayout = true;
				}
				if (goLayout)
				{
					layoutShort();
					if (!disableSetA())
					{
						decrease();
						return;
					}
					SendClickSound();
					if (bail())
					{
						decrease();
						return;
					}
					{
						uint32_t buf[1] = { ParamWord(node, 0x34) };
						trig48(0x3b5, buf);
					}
					if (bail())
					{
						decrease();
						return;
					}
					storeThreadD();
					if (bail())
					{
						decrease();
						return;
					}
				}
			}
		}
		if (inputId == CtrlIdWord(0xa4))
		{
			t->CurrentLocalSlot(2) = (int)ParamWord(node, 0x34) - 1;
			if (probe34m1() != 0)
			{
				layoutFull();
				if (!disableOne(0xa4))
				{
					decrease();
					return;
				}
				if (!disableOne(0x94))
				{
					decrease();
					return;
				}
				layoutFull();
				if (!disableSetA())
				{
					decrease();
					return;
				}
				SendClickSound();
				if (bail())
				{
					decrease();
					return;
				}
				{
					uint32_t buf[1] = { ParamWord(node, 0x34) };
					trig48(0x3b6, buf);
				}
				if (bail())
				{
					decrease();
					return;
				}
				storeThreadD();
				if (bail())
				{
					decrease();
					return;
				}
			}
		}
		if (node)
			node->_86B4B0(6);
		SetParamWord(node, 0x2c, inputId);
		decrease();
	}

	// Purpose: native @0x485E20 "%s_%i"-style formatter model
	// (one int argument; owned string for Helper_76D9D0's
	// BorderLine_/BorderCorner_/save%i node names).
	static uint32_t FormatNamedInt_485E20(const char* fmt, const int value)
	{
		char tmp[128] = {};
		std::snprintf(tmp, sizeof(tmp), fmt ? fmt : "", value);
		return OwnedStrdup(tmp);
	}
	// Purpose: native @0x4014B0 ReleaseMemory release of a
	// FormatNamedInt_485E20 owned string (Helper_76D9D0).
	static void ReleaseFormatted_4014B0(uint32_t& word)
	{
		ReleaseOwnedString(word);
	}

	// Native 0x76D9D0 (script-local helper (thread, 0), called
	// from State_770A30). Purpose: save-UI discovery/init:
	// find the named scene nodes (SubtitleHud, Question/
	// Answer1/Answer2 pushes into params+0x40, MsgBoxSelection-
	// Spr..HeaderLineBottom, BorderLine/Corner 1..5 into
	// params+0x6C, HeaderTB..Delete_Tb, LoadingTB.., Menu-
	// Cursor, save1..save11 into params+0x68, Menu_TextSlot,
	// Up/DownArrow) into their params slots, each journaled
	// (0x40, 0x0, 0x25..0x2F, 0x16, 0x1B..0x24, 0x30..0x39);
	// poll properties 0xB62/0xB61/0xBFA into params+0x38/+0x3C/
	// +0x44, stamp params+0x20 zeros x3 and clone it into
	// +0x1C (journals 3/2); TriggerScript(0x48,0xD3) Cache-word
	// probes on the found nodes; AddScriptProperty(3,{6,5,7})
	// on +0x8C/+0x90/+0x94 and +0x9C/+0xA0/+0xA4; slot-index
	// stamps from polls 0x30/0x31/0xBF8/0xBF9 + 0x50 constants
	// on +0x98/+0x9C/+0xA0/+0xA4/+0xD4/+0xD8; sprite sizing
	// (width+1) on +0x9C/+0xA0/+0xA4; the two layout-constant
	// sets (params+0x130/+0x134/+0x138 = 124/531/32 then
	// 114/537/22, journals 0x47/0x48/0x49), the six-block
	// position layout, disable +0x80/+0x84, Menu_TextSlot
	// triggers, and the final slot-11 probe branching to
	// Helper_4AB1D0 (Cache) or the Cache+0x3B8 key-string
	// series (@9247B0 SetKeyStr on elem0 of Cache params+0x3B0
	// list, journals 0xCC/0xCE on Cache) / TriggerGlobalScript
	// (0x3BD). Formatted node names are released via @0x4014B0
	// as they are replaced and once at the end. Bails to that
	// release whenever the thread gains a saved callstack.
	static void Helper_76D9D0(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t owned = 0;
		// Hoisted (uninitialized) so the `goto done` bail exits
		// above do not cross its initialization (compile-shape).
		uint32_t probe11;
		auto bail = [&]() { return t && t->HasSavedCallStack(); };
		auto findScene = [&](const char* name) -> uint32_t {
			return FindInScene(node, name);
		};
		auto findStore = [&](const char* name, const int journal, const unsigned off) -> uint32_t {
			const uint32_t found = findScene(name);
			if (node)
				node->_86B4B0(journal);
			SetParamWord(node, off, found);
			return found;
		};
		auto trigD3 = [&](Node* target, const unsigned cacheOff) {
			uint32_t buf[1] = { ParamWord(CacheScriptNode, cacheOff) };
			if (target && IsRegisteredNode(target))
				target->TriggerScript(0x48, 0xd3, (const uint8_t*)buf);
		};
		SetParamWord(node, 0x114, findScene("SubtitleHud"));
		if (node)
			node->_86B4B0(0x40);
		if (bail())
			goto done;
		{
			uint32_t v = 0;
			PollScriptProp(ParamNode(node, 0x48), 0xb62, v);
			if (node)
				node->_86B4B0(9);
			SetParamWord(node, 0x38, v);
			PollScriptProp(ParamNode(node, 0x48), 0xb61, v);
			if (node)
				node->_86B4B0(10);
			SetParamWord(node, 0x3c, v);
			PollScriptProp(ParamNode(node, 0x48), 0xbfa, v);
			if (node)
				node->_86B4B0(0xc);
			SetParamWord(node, 0x44, v);
		}
		for (int rep = 0; rep < 3; ++rep)
		{
			if (node)
				node->_86B4B0(3);
			ListPushWord(ParamWord(node, 0x20), 0, 216);
		}
		{
			if (node)
				node->_86B4B0(3);
			uint32_t word = ParamWord(node, 0x20);
			DataType* const listType = (DataType*)GlobalScriptsArray[216];
			if (listType)
				listType->Clone((const int*)&word, (int*)&word);
			if (node)
				node->_86B4B0(2);
			if (listType && node->m_Parameters)
				listType->Delete((char*)&node->m_Parameters[0x1c / 4]);
			SetParamWord(node, 0x1c, word);
		}
		if (ParamWord(CacheScriptNode, 0x38c) != 0)
		{
			static const char* const qaNames[] = { "Question", "Answer1", "Answer2" };
			for (const char* qaName : qaNames)
			{
				const uint32_t found = findScene(qaName);
				if (bail())
					goto done;
				if (found != 0)
				{
					if (node)
						node->_86B4B0(0xb);
					ListPushWord(ParamWord(node, 0x40), found, 65);
					trigD3((Node*)(uintptr_t)found, 0x2d4);
					if (bail())
						goto done;
				}
			}
		}
		findStore("MsgBoxSelectionSpr", 0, 0x14);
		if (bail())
			goto done;
		findStore("YellowBG", 0x25, 0xa8);
		if (bail())
			goto done;
		findStore("EffectBG", 0x26, 0xac);
		if (bail())
			goto done;
		findStore("TopBlackBg", 0x27, 0xb0);
		if (bail())
			goto done;
		findStore("TopEdgeBg", 0x28, 0xb4);
		if (bail())
			goto done;
		findStore("BottomBlackBg", 0x29, 0xb8);
		if (bail())
			goto done;
		findStore("BottomEdgeBg", 0x2a, 0xbc);
		if (bail())
			goto done;
		findStore("HeaderLineTop", 0x2b, 0xc0);
		if (bail())
			goto done;
		findStore("HeaderBg", 0x2c, 0xc4);
		if (bail())
			goto done;
		findStore("HeaderLineBottom", 0x2d, 0xc8);
		if (bail())
			goto done;
		if (node)
			node->_86B4B0(0x16);
		ListClearWord(ParamWord(node, 0x6c), 65);
		for (int i = 1; i < 6; ++i)
		{
			owned = FormatNamedInt_485E20("BorderLine_%i", i);
			{
				const uint32_t found = findScene((const char*)(uintptr_t)owned);
				if (bail())
					goto done;
				if (found != 0)
				{
					if (node)
						node->_86B4B0(0x16);
					ListPushWord(ParamWord(node, 0x6c), found, 65);
				}
			}
			ReleaseFormatted_4014B0(owned);
			owned = FormatNamedInt_485E20("BorderCorner_%i", i);
			{
				const uint32_t found = findScene((const char*)(uintptr_t)owned);
				if (bail())
					goto done;
				if (found != 0)
				{
					if (node)
						node->_86B4B0(0x16);
					ListPushWord(ParamWord(node, 0x6c), found, 65);
				}
			}
			ReleaseFormatted_4014B0(owned);
		}
		findStore("HeaderTB", 0x1b, 0x80);
		if (bail())
			goto done;
		findStore("HeaderTBBG", 0x1c, 0x84);
		if (bail())
			goto done;
		trigD3(ParamNode(node, 0x80), 0x2d4);
		if (bail())
			goto done;
		trigD3(ParamNode(node, 0x84), 0x2d4);
		if (bail())
			goto done;
		findStore("Date_time", 0x17, 0x70);
		if (bail())
			goto done;
		findStore("CurrMission", 0x18, 0x74);
		if (bail())
			goto done;
		findStore("Location", 0x19, 0x78);
		if (bail())
			goto done;
		findStore("GScore", 0x1a, 0x7c);
		if (bail())
			goto done;
		trigD3(ParamNode(node, 0x74), 0x2e4);
		if (bail())
			goto done;
		trigD3(ParamNode(node, 0x78), 0x2d4);
		if (bail())
			goto done;
		trigD3(ParamNode(node, 0x7c), 0x2d4);
		if (bail())
			goto done;
		ScriptThread::CurrentScriptNode = node;
		Helper_7688F0(t, nullptr);
		if (bail())
			goto done;
		findStore("KeySprites", 0x2e, 0xcc);
		if (bail())
			goto done;
		findStore("scroll_pc_spr", 0x1d, 0x88);
		if (bail())
			goto done;
		findStore("select_pc_spr", 0x1e, 0x8c);
		if (bail())
			goto done;
		findStore("back_pc_spr", 0x1f, 0x90);
		if (bail())
			goto done;
		findStore("delete_pc_spr", 0x20, 0x94);
		if (bail())
			goto done;
		AddPropGuarded(ParamNode(node, 0x8c), 3, 6);
		AddPropGuarded(ParamNode(node, 0x90), 3, 5);
		AddPropGuarded(ParamNode(node, 0x94), 3, 7);
		findStore("Scroll_Tb", 0x21, 0x98);
		if (bail())
			goto done;
		findStore("Select_Tb", 0x22, 0x9c);
		if (bail())
			goto done;
		findStore("Back_Tb", 0x23, 0xa0);
		if (bail())
			goto done;
		findStore("Delete_Tb", 0x24, 0xa4);
		if (bail())
			goto done;
		AddPropGuarded(ParamNode(node, 0x9c), 3, 6);
		AddPropGuarded(ParamNode(node, 0xa0), 3, 5);
		AddPropGuarded(ParamNode(node, 0xa4), 3, 7);
		findStore("LoadingTB", 0x30, 0xd4);
		if (bail())
			goto done;
		findStore("LoadingTB_BG", 0x31, 0xd8);
		if (bail())
			goto done;
		findStore("Loadbarframe", 0x32, 0xdc);
		if (bail())
			goto done;
		trigD3(ParamNode(node, 0x98), 0x2d4);
		if (bail())
			goto done;
		trigD3(ParamNode(node, 0x9c), 0x2d4);
		if (bail())
			goto done;
		trigD3(ParamNode(node, 0xa0), 0x2d4);
		if (bail())
			goto done;
		trigD3(ParamNode(node, 0xa4), 0x2d4);
		if (bail())
			goto done;
		trigD3(ParamNode(node, 0xd4), 0x2e0);
		if (bail())
			goto done;
		trigD3(ParamNode(node, 0xd8), 0x2e0);
		if (bail())
			goto done;
		{
			uint32_t v = 0;
			PollEntityProp(ParamNode(CacheScriptNode, 0x390), 0x30, v);
			SetTextSlot(ParamNode(node, 0x98), (int)v);
			PollEntityProp(ParamNode(CacheScriptNode, 0x390), 0x31, v);
			SetTextSlot(ParamNode(node, 0x9c), (int)v);
			PollScriptProp(ParamNode(node, 0x48), 0xbf8, v);
			SetTextSlot(ParamNode(node, 0xa0), (int)v);
			PollScriptProp(ParamNode(node, 0x48), 0xbf9, v);
			SetTextSlot(ParamNode(node, 0xa4), (int)v);
			SetTextSlot(ParamNode(node, 0xd4), 0x50);
			SetTextSlot(ParamNode(node, 0xd8), 0x50);
		}
		if (node)
		{
			node->_86B4B0(0x47);
			SetParamWord(node, 0x130, 0x42f80000);
			node->_86B4B0(0x48);
			SetParamWord(node, 0x134, 0x4404c000);
			node->_86B4B0(0x49);
			SetParamWord(node, 0x138, 0x42000000);
		}
		findStore("MenuCursor", 0x2f, 0xd0);
		if (bail())
			goto done;
		{
			static const unsigned sprOffs[] = { 0x9c, 0xa0, 0xa4 };
			for (unsigned off : sprOffs)
			{
				Node* const spr = ParamNode(node, off);
				Vector4f size;
				if (spr && EntityType::IsParentOf(tSprite, spr))
					static_cast<Sprite*>(spr)->GetSpriteSize(size);
				if (spr && EntityType::IsParentOf(tSprite, spr))
					static_cast<Sprite*>(spr)->SetSpriteSize(Vector4f(StringWidthPlus1(spr), size.y, size.z, 0.0f));
			}
		}
		if (node)
		{
			node->_86B4B0(0x47);
			SetParamWord(node, 0x130, 0x42e40000);
			node->_86B4B0(0x48);
			SetParamWord(node, 0x134, 0x44064000);
			node->_86B4B0(0x49);
			SetParamWord(node, 0x138, 0x41b00000);
		}
		for (int i = 1; i < 0xc; ++i)
		{
			owned = FormatNamedInt_485E20("save%i", i);
			const uint32_t found = findScene((const char*)(uintptr_t)owned);
			if (bail())
				goto done;
			if (found != 0)
			{
				if (node)
					node->_86B4B0(0x15);
				ListPushWord(ParamWord(node, 0x68), found, 65);
			}
			ReleaseFormatted_4014B0(owned);
		}
		if (node)
			node->_86B4B0(0x15);
		if (ListCountWord(ParamWord(node, 0x68), 65) - 1 >= 0)
		{
			for (int i = 0;; ++i)
			{
				if (node)
					node->_86B4B0(0x15);
				trigD3((Node*)(uintptr_t)ListIndexWord(ParamWord(node, 0x68), 65, i), 0x2d4);
				if (bail())
					goto done;
				if (node)
					node->_86B4B0(0x15);
				if (i + 1 > ListCountWord(ParamWord(node, 0x68), 65) - 1)
					break;
			}
		}
		if (node)
		{
			node->_86B4B0(0x35);
			SetParamWord(node, 0xe8, 0x41700000);
			node->_86B4B0(0x33);
			SetParamWord(node, 0xe0, 0x42700000);
			node->_86B4B0(0x34);
			SetParamWord(node, 0xe4, 0x42a00000);
			node->_86B4B0(0x37);
			SetParamWord(node, 0xf0, 0x3e99999a);
		}
		{
			const float p130 = ParamFloat(node, 0x130);
			const float p134 = ParamFloat(node, 0x134);
			const float p138 = ParamFloat(node, 0x138);
			auto setPosN = [&](Node* n, const Vector4f& v) {
				if (n && IsRegisteredNode(n))
					n->SetPos(v);
			};
			auto getPosN = [&](Node* n) -> Vector4f {
				Vector4f v;
				if (n && IsRegisteredNode(n))
					n->GetPos(v);
				return v;
			};
			auto boxSizeN = [&](Node* n) -> Vector4f {
				Vector4f v;
				if (n && EntityType::IsParentOf(tTextBox, n))
					static_cast<TextBox*>(n)->GetActualBoxSize(v);
				return v;
			};
			Node* const n9c = ParamNode(node, 0x9c);
			Node* const nA0 = ParamNode(node, 0xa0);
			Node* const n98 = ParamNode(node, 0x98);
			setPosN(n9c, Vector4f(p130, 538.0f, 0.0f, 0.0f));
			Vector4f pos9c = getPosN(n9c);
			Vector4f box9c = boxSizeN(n9c);
			setPosN(nA0, Vector4f(pos9c.x + box9c.x + 70.0f, 538.0f, 0.0f, 0.0f));
			Vector4f posA0 = getPosN(nA0);
			Vector4f boxA0 = boxSizeN(nA0);
			setPosN(n98, Vector4f(posA0.x + boxA0.x + 70.0f, 538.0f, 0.0f, 0.0f));
			pos9c = getPosN(n9c);
			setPosN(ParamNode(node, 0x8c), Vector4f(pos9c.x - p138, p134, 0.0f, 0.0f));
			posA0 = getPosN(nA0);
			setPosN(ParamNode(node, 0x90), Vector4f(posA0.x - p138, p134, 0.0f, 0.0f));
			Vector4f pos98 = getPosN(n98);
			setPosN(ParamNode(node, 0x88), Vector4f(pos98.x - p138, p134, 0.0f, 0.0f));
		}
		{
			int slot = (int)ParamWord(node, 0x80);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
			if (bail())
				goto done;
			slot = (int)ParamWord(node, 0x84);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
			if (bail())
				goto done;
		}
		{
			const uint32_t found = findScene("Menu_TextSlot");
			if (bail())
				goto done;
			for (int rep = 0; rep < 3; ++rep)
			{
				if (node)
					node->_86B4B0(0xb);
				uint32_t buf[1] = { found };
				if (Node* const target = (Node*)(uintptr_t)found)
					if (IsRegisteredNode(target))
						target->TriggerScript(0x48, 0xd3, (const uint8_t*)buf);
				if (bail())
					goto done;
			}
		}
		findStore("UpArrow", 0x38, 0xf4);
		if (bail())
			goto done;
		findStore("DownArrow", 0x39, 0xf8);
		if (bail())
			goto done;
		{
			uint32_t buf[2] = { 0, ParamWord(node, 0x3c) };
			if (Node* const target = ParamNode(node, 0x38))
				target->TriggerScript(0x5b, 0x11d, (const uint8_t*)buf);
		}
		if (bail())
			goto done;
		probe11 = 0;
		{
			uint32_t buf[3] = { 0, ParamWord(node, 0x3c), 0xb };
			if (Node* const target = ParamNode(node, 0x38))
				target->TriggerScript(0x4a, 0x10c, (const uint8_t*)buf);
			probe11 = buf[0];
		}
		if (probe11 == 0 && ParamWord(node, 0x100) == 0)
		{
			ScriptThread::CurrentScriptNode = CacheScriptNode;
			Helper_4AB1D0(t, nullptr);
		}
		else
		{
			uint32_t cacheResult = 0;
			{
				uint32_t buf[5] = { 0, ParamWord(CacheScriptNode, 0x398), ParamWord(node, 0x38),
				                   ParamWord(node, 0x3c), 0xb };
				if (Node* const target = ParamNode(CacheScriptNode, 0x398))
					target->TriggerScript(4, 4, (const uint8_t*)buf);
				cacheResult = buf[0];
			}
			if (!bail())
			{
				if (cacheResult == 0 && ParamWord(node, 0x100) == 0)
				{
					static const uint32_t keyProps[] = {
						0x10, 0x11, 0x12, 0x13, 0x15, 0x15, 0x16, 0x11, 0x18, 0x10,
						0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23,
						0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d,
						0x2e, 0x2f, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f, 0x40, 0x41
					};
					for (uint32_t prop : keyProps)
					{
						if (CacheScriptNode)
							CacheScriptNode->_86B4B0(0xcc);
						if (CacheScriptNode)
							CacheScriptNode->_86B4B0(0xce);
						uint32_t idx = 0;
						PollEntityProp(ParamNode(CacheScriptNode, 0x398), prop, idx);
						Node* const ctrlNode = (Node*)(uintptr_t)ListIndexWord(ParamWord(CacheScriptNode, 0x3b0), 216, 0);
						const char* keyStr = (const char*)(uintptr_t)ListIndexWord(ParamWord(CacheScriptNode, 0x3b8), 50, (int)idx);
						if (ctrlNode && EntityType::IsParentOf(tControl, ctrlNode))
							static_cast<Control*>(ctrlNode)->SetKeyStr(keyStr);
					}
				}
				else
				{
					if (Node* const target = ParamNode(node, 0x48))
						target->TriggerGlobalScript(0x3bd, nullptr);
				}
			}
		}
	done:
		ReleaseFormatted_4014B0(owned);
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
		inst->AddMethod(0x13a, &Proc_769970, &State_7699F0);
		inst->AddMethod(0x13b, &Proc_769970, &State_770A30);
		inst->AddMethod(0x161, &Proc_769970, &State_769A40);
		inst->AddMethod(0x1da, &Proc_769970, &State_769A80);
		inst->AddMethod(0x1e7, &Proc_769970, &State_769B10);
		inst->AddMethod(0x271, &Proc_767A00, &State_767AD0);
		inst->AddMethod(0x3a0, &Proc_767A00, &State_76A7A0);
		inst->AddMethod(0x3a2, &Proc_767A00, &State_770A80);
		inst->AddMethod(0x3a5, &Proc_769970, &State_769B20);
		inst->AddMethod(0x3a6, &Proc_767A00, &State_76A760);
		inst->AddMethod(0x3a7, &Proc_767A00, &State_769950);
		inst->AddMethod(0x3a8, &Proc_767A00, &State_775C10);
		inst->AddMethod(0x3a9, &Proc_767A00, &State_767A70);
		inst->AddMethod(0x3aa, &Proc_767A00, &State_769510);
		inst->AddMethod(0x3ab, &Proc_767A00, &State_770A50);
		inst->AddMethod(0x3af, &Proc_769970, &State_769C20);
		inst->AddMethod(0x3b3, &Proc_767A00, &State_767AF0);
		inst->AddMethod(0x3b8, &Proc_767A00, &State_7694F0);
		inst->AddMethod(0x3bd, &Proc_769970, &State_771880);
		inst->AddMethod(0x3be, &Proc_769970, &State_769C00);
		inst->AddMethod(0x3c0, &Proc_769970, &State_769B40);
		inst->AddMethod(0x3c1, &Proc_769970, &State_769B70);
		inst->AddMethod(0x3c2, &Proc_76A7C0, &State_76BC70);
		inst->AddMethod(0x3c2, &Proc_7718B0, &State_772CC0);
		inst->AddMethod(0x3c3, &Proc_76A7C0, &State_76C420);
		inst->AddMethod(0x3c3, &Proc_7718B0, &State_775280);

		inst->AddLocal(&Proc_769970, tINTEGER);
		inst->AddLocal(&Proc_769430, nullptr);
		inst->AddLocal(&Proc_767890, nullptr);
		inst->AddLocal(&Proc_767A00, nullptr);
		inst->AddLocal(&Proc_770AC0, nullptr);
		for (int i = 0; i < 6; ++i)
			inst->AddLocal(&Proc_76A7C0, tINTEGER);
		for (int i = 0; i < 2; ++i)
			inst->AddLocal(&Proc_76A7C0, tNUMBER);
		for (int i = 0; i < 6; ++i)
			inst->AddLocal(&Proc_7718B0, tINTEGER);
		for (int i = 0; i < 2; ++i)
			inst->AddLocal(&Proc_7718B0, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

master_control_save_ctrl::Create();
