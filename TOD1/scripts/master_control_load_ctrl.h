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
// states), Helper_747FA0 + State_74C2A0 (0x13A entry gate: the
// loadscreens/TextBox setup whose success installs Proc_74BE10
// as the thread handler via StoreMethodInformation), and
// Proc_747090 (second loader, installed by State_74C0A0; its
// BlockId branch fires scene TriggerScript(0x4A,0x4F,{slot-1,
// node}) then the (0x4B,0x50,{node}) tail), and State_746C40
// (0x273, the blockload-list builder: resets local0 s_blockload,
// fills pBlock/sTeleportName by the Cache[0x140]/[0x10C]/
// [0x110] property gates on the args node, duplicate-scans the
// params[0xC] list and op9-pushes when GetBlockId != 0, else
// sends -5 {Cache[0x314], 0.3f} to Cache254 params[0x60]).
// Proc_74A8F0 (the main blockload staging driver) and
// Proc_74B760 (its single-block variant) are ported below
// (2026-12-13 GOG re-census): the old SecuROM blocker
// Helper_745DA0/@406AB0 does not occur in TOD-GOG.exe --
// @0x745DA0 is four plaintext descendant walks
// (0x13A/0x13B/0x161/0x1DA), ported as Helper_745DA0 above
// the walk helpers; its op9 s_blockload pushes use the
// script-local BlockLoadListPushClone modelling (deep
// clone + op9 placeholder + op11 assign fixup).
// Native code dereferences
// the current node and params unchecked; null guards in this
// file are port-side. All registered handlers/bodies in this
// file are ported; no stubs remain.
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstring>

class master_control_load_ctrl : public Scriptbaked
{
public:
	// P0 diagnostic (TOD_P0_TRACE): gate values on the native
	// blockload chain (Proc_74BE10 tail / State_746C40 staging).
	// Log-only; no behavior change.
	static void P0GateLog(const char* fmt, ...)
	{
		static const bool enabled = std::getenv("TOD_P0_TRACE") != nullptr;
		if (!enabled)
			return;
		char buf[512];
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(buf, sizeof(buf), fmt, ap);
		va_end(ap);
		LogDump::LogA(buf);
	}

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
	// (Entity), sTeleportName (string), ScriptDatabase.cpp).
	// StructType owns the per-field walks now (StructType.cpp
	// overrides ReturnNew/Delete/Clone): ReturnNew comes from
	// StructType::NewRecordHandle (zeroed record, entity no-op,
	// string null per StringType::ReturnNew), Clone from
	// CloneRecordHandle plus an owned copy of the word1 string.
	// StructType::Delete treats strings as borrowed (see its note),
	// so BlockLoadDelete frees the word1 copy before releasing the
	// record.
	static uint32_t* BlockLoadNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[95];
		if (type && type->TypeId == DataType::TYPE_STRUCT)
			return ((StructType*)type)->NewRecordHandle(slot);
		slot = (int)(uintptr_t)new uint32_t[2]();
		return (uint32_t*)(uintptr_t)(uint32_t)slot;
	}
	static void BlockLoadDelete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (!buf)
			return;
		DataType* const type = (DataType*)GlobalScriptsArray[95];
		if (type && type->TypeId == DataType::TYPE_STRUCT)
		{
			//  word1 is an owned new char[] copy that StructType::Delete
			//  leaves to the owner (borrowed-string convention).
			if (buf[1])
				delete[] (char*)(uintptr_t)buf[1];
			buf[1] = 0;
			((StructType*)type)->DeleteRecordHandle(slot);
			return;
		}
		if (buf[1])
			delete[] (char*)(uintptr_t)buf[1];
		delete[] buf;
		slot = 0;
	}
	static uint32_t* BlockLoadCloneWords(const uint32_t* src)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[95];
		if (type && type->TypeId == DataType::TYPE_STRUCT)
		{
			int slot = 0;
			uint32_t* const buf = ((StructType*)type)->CloneRecordHandle(slot, src);
			if (buf && src && src[1])
			{
				const char* const s = (const char*)(uintptr_t)src[1];
				char* const copy = new char[std::strlen(s) + 1];
				std::strcpy(copy, s);
				buf[1] = (uint32_t)(uintptr_t)copy;
			}
			return buf;
		}
		uint32_t* const buf = new uint32_t[2]();
		if (src)
		{
			buf[0] = src[0];
			if (src[1])
			{
				const char* const s = (const char*)(uintptr_t)src[1];
				char* const copy = new char[std::strlen(s) + 1];
				std::strcpy(copy, s);
				buf[1] = (uint32_t)(uintptr_t)copy;
			}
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
		int idx = index;
		int* pp[3] = { (int*)out, &idx, (int*)&listWord };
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

	// Script-local modelling of the native list(s_blockload) op9
	// pushes in Proc_74A8F0 (@0x74AA1A/@0x74AB7C/@0x74AD14/
	// @0x74AF19; params buf = {L0 struct word, L2 list word}).
	// Native ListType op9 (@0x87161A) appends a deep clone of
	// the pointed-to struct (element-type vtable+0x10 with
	// source = the params array, so StructType::Clone
	// @0x87AD80 per-field-clones *params[0] -- deep string
	// copy for s_blockload's sTeleportName). The repo
	// ListType op9 shallow-Clones from the params array
	// itself (DataType::Clone memcpy; StructType has no
	// Clone override), so a 2-word struct push is modelled
	// as: op9-push a placeholder element, then op11-assign
	// the BlockLoadCloneWords deep clone into it (repo
	// StructType Delete is the no-op base, so the
	// placeholder's word1 -- the &listWord params slot --
	// is never freed; the clone buffer is freed after the
	// assign and the element owns the cloned string).
	// Native Proc_74A8F0 has no op11 sites (its only 0xB push
	// is gate 0xB @0x74B41E); the op11 fixup is repo-only.
	static void BlockListAssignWords(const uint32_t listWord, const int index, const uint32_t* srcWords)
	{
		if (!listWord || !srcWords)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[83];
		if (!listType)
			return;
		uint32_t word = listWord;
		int idx = index;
		int* pp[3] = { &idx, (int*)srcWords, (int*)&word };
		listType->PerformOperation(11, pp);
	}
	static void BlockLoadListPushClone(const uint32_t listWord, const uint32_t* srcWords)
	{
		if (!listWord || !srcWords)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[83];
		if (!listType)
			return;
		uint32_t* const clone = BlockLoadCloneWords(srcWords);
		uint32_t word = listWord;
		//  Placeholder array sized to the element (Clone reads Size
		//  words from the params array); zero-filled so no stack
		//  garbage enters the placeholder (op11 overwrites it all;
		//  StructType Delete is the no-op base in the port).
		const int elemSize = *(const int*)((const char*)listType + 0x24);
		std::vector<int*> ppStorage(elemSize > 2 ? (size_t)elemSize : 2, nullptr);
		ppStorage[0] = (int*)(uintptr_t)clone[0];
		ppStorage[1] = (int*)&word;
		listType->PerformOperation(9, ppStorage.data());
		BlockListAssignWords(listWord, BlockListCount(listWord) - 1, clone);
		delete[] clone;
	}

	// Native 0x488290 pool strdup ((str, 0x2D, allocIndex) cdecl,
	// plaintext): AllocatorsList[allocIndex] ([0xA3AFC0])
	// vtable+8 Allocate(len+1, "" @0x9B3356, 0) under the Released
	// gate ([0xA3AFBC]), then a strcpy loop; returns the copy (or
	// 0 for a null source here). Purpose: give a string field its
	// own owned copy of a borrowed/existing string (State_746C40's
	// "" reset of local0.sTeleportName). Script-local model: the
	// copy is new char[len+1] + strcpy, paired with delete[] in
	// ReleaseStringWord_4778D0 / BlockLoadDelete, matching this
	// file's BlockLoadCloneWords string model (the native pool
	// Allocate/ReleaseMemory pairing).
	static uint32_t PoolStrdup_488290(const char* src)
	{
		if (!src)
			return 0;
		char* const copy = new char[std::strlen(src) + 1];
		std::strcpy(copy, src);
		return (uint32_t)(uintptr_t)copy;
	}

	// Native 0x4778D0 ReleaseMemory (cdecl (ptr, 0, 0) at the
	// State_746C40 sites @0x746CAA/@0x746E88, plaintext): free an
	// owned string field before it is replaced. Script-local
	// model frees the PoolStrdup_488290 / BlockLoadCloneWords
	// new char[] copy with delete[] (repo StringType::Delete
	// pairing); the slot itself is overwritten by the caller, as
	// native (ReleaseMemory does not null it).
	static void ReleaseStringWord_4778D0(uint32_t& word)
	{
		if (word)
		{
			delete[] (char*)(uintptr_t)word;
			word = 0;
		}
	}

	// Native 0x5145F0 StringType::Clone ((dstSlot, srcSlot) cdecl
	// pushes at @0x746EA6: &field, &field -- the self-assign
	// form). Entry is a SecuROM VM thunk (jmp *[0x12AFA4C],
	// slot dword 0x01312880 in the image) with a junk computed
	// trampoline continuation, so the body is not statically
	// decodable; the repo StringType::Clone (StringType.cpp:83)
	// is a placeholder (allocates 45 uninitialised chars and
	// writes through the local parameter address) and cannot be
	// called. Modelled by its observable effect, per this file's
	// BlockLoadCloneWords precedent ('Clone memcpy's the struct
	// with a deep copy of the string field (native per-field
	// Clone)'): StructType::Clone @0x87AD80's plaintext
	// continuation (@0x87AD96) makes the string field's
	// vtable+0x10 Clone write an owned copy of *srcSlot into
	// *dstSlot, and the self-assign is the degenerate case --
	// a null word stays null, otherwise the word is replaced by
	// its own PoolStrdup_488290 copy (State_746C40 branch B: the
	// word was just assigned the borrowed property-0x8D5 string
	// after its previous owned copy was released, so the struct
	// must own a copy before the op9 push clone / pop Delete).
	static void StringCloneSelf_5145F0(uint32_t& word)
	{
		if (word)
			word = PoolStrdup_488290((const char*)(uintptr_t)word);
	}

	// list(entity) (GlobalScriptsArray[65]) ops in repo
	// PerformOperation conventions (3 clear, 9 push_back, 11
	// assign-at, 5 size, 10 index-read), for the entity lists in
	// the current node's params[0x34]/[0x38]/[0x40] slots used by
	// Helper_747FA0 and Proc_747090 (init_cache ListResize /
	// ListFill param shapes).
	static void EntityListClear(const uint32_t listWord)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return;
		int* pp[1] = { (int*)&word };
		listType->PerformOperation(3, pp);
	}
	static void EntityListPushWord(const uint32_t listWord, const uint32_t valueWord)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return;
		int* pp[2] = { (int*)(uintptr_t)valueWord, (int*)&word };
		listType->PerformOperation(9, pp);
	}
	static void EntityListAssignAt(const uint32_t listWord, const int index, const uint32_t valueWord)
	{
		uint32_t word = listWord;
		int idx = index;
		uint32_t val = valueWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return;
		int* pp[3] = { &idx, (int*)&val, (int*)&word };
		listType->PerformOperation(11, pp);
	}
	static int EntityListCount(const uint32_t listWord)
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

	// Native 0x869E80 thunk: m_ScriptEntity->Script
	// ([entity+0x28]) GetEntityPropertyValue(entity, propertyindex,
	// out) (0x489E50) -- script-entity property poll used by
	// Helper_747FA0 (properties 0..4) and Helper_745BB0 (8..12).
	static void PollEntityProp(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	// Native 0x62E140 helper ((thread, targetSlot) cdecl; thread arg
	// unused): node = CurrentScriptNode ([0xA3B75C]); target =
	// *targetSlot. Bail when target == node params[0x84], node
	// params[0x88] != 0, or target == 0; else target
	// SetFlags((flags & 0xFFE) | 1) (sets the Disable bit 0).
	// Mirrors bird_root/character_sentry_ai Helper_62E140.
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

	// Native 0x62E110 helper (0x44F946 thunk body at 0x62E115;
	// (thread, targetSlot)): unless CommonScriptNode params[0x88]
	// is set, clear the target node's Disable bit via
	// SetFlags(flags & 0xFFE). Mirrors init_cache VmCall44F946.
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || ParamWord(CommonScriptNode, 0x88) != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target || !IsRegisteredNode(target))
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	// Native 0x87E630 Folder::GetBlockId (sign-extended 28-bit
	// m_BlockId at node+0x50; Folder property block_id:
	// All=0|Map=1|Submap=2|Mission=3|Cutscene=4|Playerdata=5).
	// The pBlock elements polished by the loader procs are
	// folder nodes, so the poll goes through Folder_.
	static int BlockIdOf(Node* node)
	{
		if (!node || !IsRegisteredNode(node))
			return 0;
		return static_cast<Folder_*>(node)->GetBlockId();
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
		P0GateLog("P074BE10 tail: state=%d p4C=%u listCount=%d node=%p name=%s listWord=%u\n",
		          state, ParamWord(node, 0x4c), BlockListCount(ParamWord(node, 0xc)),
		          (void*)node, node && node->GetName() ? node->GetName() : "(null)",
		          ParamWord(node, 0xc));
		if (ParamWord(node, 0x4c) != 0 || BlockListCount(ParamWord(node, 0xc)) <= 0)
		{
			sleepTail();
			return;
		}
		bool clearList = ParamWord(ParamNode(CacheScriptNode, 0x254), 0x128) != 0;
		P0GateLog("P074BE10 gate: cache254_128=%u clearList=%d\n",
		          ParamWord(ParamNode(CacheScriptNode, 0x254), 0x128), clearList ? 1 : 0);
		if (!clearList)
		{
			uint32_t outWord = 0;
			if (Node* const pollNode = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x58))
				pollNode->GetScriptEntityPropertyValue(0xa7a, (uint8_t*)&outWord);
			P0GateLog("P074BE10 gate: pollA7A=0x%x (0x1c clears)\n", outWord);
			if (outWord == 0x1c)
			{
				clearList = true;
			}
			else
			{
				P0GateLog("P074BE10 gate: PUSH Proc_74A8F0\n");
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

	// Native 0x745DA0-0x745E2C ret (plain ret; callers add esp,8
	// for the two stack args), int3 pad to 0x745E80. Purpose:
	// broadcast the scene-init method ids to every descendant
	// of the buf[0] node (the pBlock word from the callers in
	// Proc_74A8F0 Loop5 / Proc_74B760): when *buf == 0 return;
	// otherwise walk descendants with TriggerGlobalScript
	// 0x13A (helper @0x7459D0), bail on a gained saved callstack
	// ([thread+0x3C]), restore CurrentScriptNode to the entry
	// node, walk 0x13B (@0x745A30), bail, restore, walk 0x161
	// (@0x745A90), bail, restore, walk 0x1DA (@0x745AF0). The
	// four walk helpers are the same recursive shape as
	// Helper_745B50 (first-child +0x44, sibling +0x34, bail on
	// saved callstack, CurrentScriptNode restored before the
	// recursion), differing only in the trigger id, so they
	// are modelled through WalkDescendants. GOG decode
	// (2026-12-13): this body is plaintext in TOD-GOG.exe --
	// the old dump's SecuROM continuation reading (a
	// CompiledAssetInfo ParseInfo/@0x406AB0 tail-call with an
	// undetermined VM `this`) does not occur here; @0x406AB0
	// is never called from this helper.
	static void Helper_745DA0(ScriptThread* t, uint32_t* buf)
	{
		if (!buf || buf[0] == 0)
			return;
		Node* const saved = ScriptThread::CurrentScriptNode;
		Node* const root = (Node*)(uintptr_t)buf[0];
		WalkDescendants(t, root, saved, 0x13a);
		if (t && t->HasSavedCallStack())
			return;
		ScriptThread::CurrentScriptNode = saved;
		WalkDescendants(t, root, saved, 0x13b);
		if (t && t->HasSavedCallStack())
			return;
		ScriptThread::CurrentScriptNode = saved;
		WalkDescendants(t, root, saved, 0x161);
		if (t && t->HasSavedCallStack())
			return;
		ScriptThread::CurrentScriptNode = saved;
		WalkDescendants(t, root, saved, 0x1da);
	}

	// Native 0x7458C0 (script-local helper called from
	// Proc_745E80's tail and from Proc_747090 / Proc_74A8F0 /
	// Proc_74B760): entry at 0x7458C0 loads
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

	// Native 0x745920-0x74597E ret, int3 pad to 0x745980
	// (script-local helper called from Proc_747090 with
	// (thread, &sceneWord)): plaintext twin of Helper_7458C0
	// walking the descendants of the buf[0] node with
	// TriggerGlobalScript(0x2BE, nullptr) (0x86A340), bailing on
	// a gained saved callstack, recursing with
	// CurrentScriptNode restored to the saved node.
	static void Helper_745920(ScriptThread* t, uint32_t* buf)
	{
		Node* const saved = ScriptThread::CurrentScriptNode;
		Node* const root = buf ? (Node*)(uintptr_t)buf[0] : nullptr;
		WalkDescendants(t, root, saved, 0x2be);
	}

	// Native 0x747FA0-0x748832 ret, int3 pad to 0x748840
	// (script-local helper called only from State_74C2A0 with
	// (thread, &out); no VM thunk -- all plaintext). edi =
	// CurrentScriptNode ([0xA3B75C]), esi = its params. Census:
	// _86B4B0 markers on edi (0x5, 0xA xN, 0xB xN, 0xD xN,
	// 0x14..0x1B), Global[65] list(entity) PerformOperation via
	// vtable+0x44 (op3 clear x3 on params[0x34]/[0x38]/[0x40],
	// op9 push xN, op11 assign-at), GetScene (0x88C570) x5,
	// FindNode_Impl (0x88EB60) x12, GetScriptEntityPropertyValue
	// (0x86A6A0) property 0xB43, PollEntityProp (0x869E80)
	// properties 0..4, HasProperty (0x86A0E0, "Sub_Map"),
	// TextBox::SetShouldScaleIfWidescreen (0x7458A0) x4,
	// Helper_62E140 x1, TriggerScript (0x86A2B0) x6. Every find
	// is followed by a [thread+0x3C] saved-callstack bail
	// (out untouched => 0 in the port). Logic: marker(5);
	// params[0x20] = parent of Common params[0x9C] node
	// ([node+0x40]); marker(0xA); clear params[0x34] list; push
	// Common params[0x2C4] zero words into it (loop counter
	// reloaded from the param each iteration). Find
	// "Main_Mission_Loadscreens" on the scene; for each child
	// (first-child/sibling walk): marker(0xA), poll 0xB43,
	// op11-assign into params[0x34] at the poll index. Find
	// "Side_Inter_Mission_Loadscreens"; per child, for
	// properties 0..4: poll (869E80); -1 skips the property;
	// else marker(0xA), re-poll, and only when the params[0x34]
	// element at the polled index is still zero: marker(0xA),
	// re-poll, op11-assign the child there. marker(0xB); clear
	// params[0x38]; find "ResetGame_Loadscreens"; push Common
	// params[0x2E4]+1 zero words when the count is >= 0 (the
	// native loop pushes count+1 times); per ResetGame child
	// with HasProperty("Sub_Map"): marker(0xB), poll property
	// 0 (869E80), op11-assign into params[0x38]. marker(0xD);
	// clear params[0x40]; find "LoadScreen_TB" and op9-push
	// each of its children into params[0x40] (marker(0xD) per
	// child). Find "LoadScreen_TB" again -> params[0x5C]
	// (marker(0x14) before the store); then on that node:
	// "LoadTB_MainTB" -> params[0x60] (marker 0x15),
	// "LoadTB_MainTB_S" -> params[0x64] (0x16), both
	// SetShouldScaleIfWidescreen(true); "LoadTB_MidTB" ->
	// params[0x68] (0x17), "LoadTB_LowTB" -> params[0x6C]
	// (0x18), "LoadingTB" -> params[0x70] (0x19, scale false),
	// "LoadingTB_BG" -> params[0x74] (0x1A, scale false),
	// "LoadBar" -> params[0x78] (0x1B) -- each store followed
	// by the saved-callstack check. Helper_62E140 disables the
	// LoadScreen_TB node with CurrentScriptNode =
	// CommonScriptNode (left set, as native). Then
	// TriggerScript(0x48,0xD3,{Cache params[0x2E4]}) on each
	// of params[0x60]/[0x64]/[0x68]/[0x6C] and ({Cache
	// params[0x2E0]}) on params[0x70]/[0x74], saved-check after
	// each. Full success: *out = 1. Found words are stored raw;
	// later reads go through ParamNode. Null bases are port-side
	// guards (native dereferences unchecked).
	static void Helper_747FA0(ScriptThread* t, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		auto saved = [&]() -> bool { return t->HasSavedCallStack(); };
		auto sceneNode = [&]() -> Node* { return SceneNode(node); };
		auto findOn = [&](Node* base, const char* name) -> uint32_t {
			if (!base)
				return 0;
			int fa[2] = { 0, (int)(uintptr_t)name };
			base->FindNode_Impl(fa);
			return (uint32_t)fa[0];
		};
		auto storeFind = [&](const char* name, const uint32_t marker, const int slotOff) -> bool {
			const uint32_t found = findOn(ParamNode(node, 0x5c), name);
			node->_86B4B0(marker);
			SetParamWord(node, slotOff, found);
			return saved();
		};

		node->_86B4B0(0x5);
		{
			Node* const common9c = ParamNode(CommonScriptNode, 0x9c);
			SetParamWord(node, 0x20, common9c ? (uint32_t)(uintptr_t)common9c->m_Parent : 0);
		}
		node->_86B4B0(0xa);
		EntityListClear(ParamWord(node, 0x34));
		{
			int counter = 0;
			int count = (int)ParamWord(CommonScriptNode, 0x2c4);
			if (count - 1 >= 0)
			{
				do
				{
					node->_86B4B0(0xa);
					EntityListPushWord(ParamWord(node, 0x34), 0);
					++counter;
					count = (int)ParamWord(CommonScriptNode, 0x2c4);
				} while (counter <= count - 1);
			}
		}
		{
			Node* const found = (Node*)(uintptr_t)findOn(sceneNode(), "Main_Mission_Loadscreens");
			if (saved())
				return;
			for (Node* child = (found && IsRegisteredNode(found)) ? found->m_FirstChild : nullptr; child;)
			{
				node->_86B4B0(0xa);
				uint32_t word = 0;
				child->GetScriptEntityPropertyValue(0xb43, (uint8_t*)&word);
				EntityListAssignAt(ParamWord(node, 0x34), (int)word, (uint32_t)(uintptr_t)child);
				child = child->m_NextSibling;
			}
		}
		{
			Node* const found = (Node*)(uintptr_t)findOn(sceneNode(), "Side_Inter_Mission_Loadscreens");
			if (saved())
				return;
			for (Node* child = (found && IsRegisteredNode(found)) ? found->m_FirstChild : nullptr; child;)
			{
				for (uint32_t prop = 0; prop < 5; ++prop)
				{
					uint32_t word = 0;
					PollEntityProp(child, prop, word);
					if (word == 0xffffffff)
						continue;
					node->_86B4B0(0xa);
					PollEntityProp(child, prop, word);
					if (EntityListIndexWord(ParamWord(node, 0x34), (int)word) != 0)
						continue;
					node->_86B4B0(0xa);
					PollEntityProp(child, prop, word);
					EntityListAssignAt(ParamWord(node, 0x34), (int)word, (uint32_t)(uintptr_t)child);
				}
				child = child->m_NextSibling;
			}
		}
		node->_86B4B0(0xb);
		EntityListClear(ParamWord(node, 0x38));
		Node* resetFirstChild = nullptr;
		{
			Node* const found = (Node*)(uintptr_t)findOn(sceneNode(), "ResetGame_Loadscreens");
			if (saved())
				return;
			if (found && IsRegisteredNode(found))
				resetFirstChild = found->m_FirstChild;
		}
		{
			int count = (int)ParamWord(CommonScriptNode, 0x2e4);
			if (count >= 0)
			{
				int counter = 0;
				do
				{
					node->_86B4B0(0xb);
					EntityListPushWord(ParamWord(node, 0x38), 0);
					count = (int)ParamWord(CommonScriptNode, 0x2e4);
					++counter;
				} while (counter <= count);
			}
		}
		for (Node* child = resetFirstChild; child; child = child->m_NextSibling)
		{
			int ga[2] = { 0, (int)(uintptr_t)"Sub_Map" };
			child->HasProperty(ga);
			if (ga[0] != 0)
			{
				node->_86B4B0(0xb);
				uint32_t word = 0;
				PollEntityProp(child, 0, word);
				EntityListAssignAt(ParamWord(node, 0x38), (int)word, (uint32_t)(uintptr_t)child);
			}
		}
		node->_86B4B0(0xd);
		EntityListClear(ParamWord(node, 0x40));
		{
			Node* const found = (Node*)(uintptr_t)findOn(sceneNode(), "LoadScreen_TB");
			if (saved())
				return;
			for (Node* child = (found && IsRegisteredNode(found)) ? found->m_FirstChild : nullptr; child;)
			{
				node->_86B4B0(0xd);
				EntityListPushWord(ParamWord(node, 0x40), (uint32_t)(uintptr_t)child);
				child = child->m_NextSibling;
			}
		}
		{
			const uint32_t found = findOn(sceneNode(), "LoadScreen_TB");
			node->_86B4B0(0x14);
			SetParamWord(node, 0x5c, found);
			if (saved())
				return;
		}
		if (storeFind("LoadTB_MainTB", 0x15, 0x60))
			return;
		if (storeFind("LoadTB_MainTB_S", 0x16, 0x64))
			return;
		if (Node* const tb = ParamNode(node, 0x60))
			static_cast<TextBox*>(tb)->SetShouldScaleIfWidescreen(true);
		if (Node* const tb = ParamNode(node, 0x64))
			static_cast<TextBox*>(tb)->SetShouldScaleIfWidescreen(true);
		if (storeFind("LoadTB_MidTB", 0x17, 0x68))
			return;
		if (storeFind("LoadTB_LowTB", 0x18, 0x6c))
			return;
		if (storeFind("LoadingTB", 0x19, 0x70))
			return;
		if (Node* const tb = ParamNode(node, 0x70))
			static_cast<TextBox*>(tb)->SetShouldScaleIfWidescreen(false);
		if (storeFind("LoadingTB_BG", 0x1a, 0x74))
			return;
		if (Node* const tb = ParamNode(node, 0x74))
			static_cast<TextBox*>(tb)->SetShouldScaleIfWidescreen(false);
		if (storeFind("LoadBar", 0x1b, 0x78))
			return;
		{
			int slot = (int)ParamWord(node, 0x5c);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
			if (saved())
				return;
		}
		{
			const int tbSlots[6] = { 0x60, 0x64, 0x68, 0x6c, 0x70, 0x74 };
			for (int i = 0; i < 6; ++i)
			{
				//  Native reads Cache params here (@74870F: [0xA3B58C]+0x18,
				//  +0x2E4/+0x2E0 TextSlot nodes), not Common (whose
				//  +0x2E4 word is the ResetGame count used above).
				uint32_t buf[1] = { ParamWord(CacheScriptNode, i < 4 ? 0x2e4 : 0x2e0) };
				if (Node* const tb = ParamNode(node, tbSlots[i]))
					tb->TriggerScript(0x48, 0xd3, (const uint8_t*)buf);
				if (saved())
					return;
			}
		}
		if (out)
			*out = 1;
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

	// Native 0x745BB0-0x745D95 ret, int3 pad to 0x745DA0
	// (script-local helper called from Proc_747090 gate7 with
	// (thread, 0); the 0 argument is never read). esi =
	// CurrentScriptNode kept throughout, edi = its params,
	// ebx = thread. Callees (all repo idioms): send -4
	// (0x869E60) to Cache params[0x260] node with buf
	// {float params[0x88], 0.0f}; bail on [thread+0x3C];
	// CacheScriptNode _86B4B0(0x138), params[0x560] = 0; when
	// Cache params[0x2CC] node exists: poll properties
	// 8/9/10/11 (0x869E80) on it into buf[0]/buf[3]/buf[4]/
	// buf[5] (buf[1]/buf[2] copy two stack slots the native
	// never writes -- modelled zero here), buf[6] = 0.0f;
	// TriggerGlobalScript(0x277, buf) (0x86A340) on it; bail;
	// poll property 12 into a slot; CurrentScriptNode =
	// CommonScriptNode; Helper_62E110 (0x62E110); bail. Tail
	// (also the Cache2CC==0 path): Cache params[0x270] node
	// _86B4B0(2), its params[0x0C] = 0; saved node
	// _86B4B0(0x1E), its params[0x84] = 0.
	static void Helper_745BB0(ScriptThread* t)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		auto saved = [&]() -> bool { return t->HasSavedCallStack(); };
		{
			uint32_t buf[2] = { ParamWord(node, 0x88), 0 };
			SendScript(ParamNode(CacheScriptNode, 0x260), -4, buf);
		}
		if (saved())
			return;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x138);
		SetParamWord(CacheScriptNode, 0x560, 0);
		if (Node* const cache2cc = ParamNode(CacheScriptNode, 0x2cc))
		{
			uint32_t buf[7] = {};
			PollEntityProp(cache2cc, 8, buf[0]);
			PollEntityProp(cache2cc, 9, buf[3]);
			PollEntityProp(cache2cc, 10, buf[4]);
			PollEntityProp(cache2cc, 11, buf[5]);
			cache2cc->TriggerGlobalScript(0x277, buf);
			if (saved())
				return;
			uint32_t pollWord = 0;
			PollEntityProp(cache2cc, 12, pollWord);
			int slot = (int)pollWord;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
			if (saved())
				return;
		}
		if (Node* const cache270 = ParamNode(CacheScriptNode, 0x270))
		{
			cache270->_86B4B0(2);
			SetParamWord(cache270, 0xc, 0);
		}
		node->_86B4B0(0x1e);
		SetParamWord(node, 0x84, 0);
	}

	// Native 0x747090 (local-only proc, installed by
	// State_74C0A0's Store; AddLocal x4: tINTEGER, tINTEGER,
	// tEntity, tINTEGER), 0x747090-0x747879 ret, jump table
	// @0x74787C states 0..0x16 -> 7470C7,7470FC,74713D,747196,
	// 747196,74728B,7472BC,747307,74733A,74737B,7473CF,7474A6,
	// 747575,7474DA,7475DB,74761C,74766A,74769B,7476EC,74772D,
	// 74776C,7477B7,74784B (read from the table dwords); int3
	// pad to 0x7478E0. edi = frame node, ebp = its params,
	// ebx = locals base (L0 int index, L1 int, L2 tEntity,
	// L3 int blockId-1). Census (all repo idioms): gates
	// 1,2,4..22 (0x48E8F0; -1 -> pop tail StackSize-=4 +
	// PopFromCallstack, 1 -> plain ret), _86B4B0 markers,
	// GetScene (0x88C570), TriggerScript (0x86A2B0) x9,
	// TriggerGlobalScript (0x86A340) x2, sends (0x869E60) x4,
	// HasPropertyId (0x86A130) vs Cache params[0x140],
	// Folder::GetBlockId (0x87E630) x2, FindNode_Impl
	// "StartMap", helpers 0x745BB0/0x745920/0x7458C0/
	// Helper_62E140, Rand_integer (0x484F80, tBuiltin),
	// Camera::SetFov (0x4ADB10 continuation: StoreProperty
	// 0xB + float at +0xB4). No direct
	// Scene::UpdateLoadedBlocks/LoadMap/LoadFragment call.
	// state 0: AdjustStackSize(4), marker(0x12), params[0x54]
	// =1, scene TriggerScript(0x45,0x4A,{1}). gate1: scene
	// (0x46,0x4B,{1}). gate2: state=3 + frame-wait park
	// (thread flag bit 0x10000000 selects
	// Scene::TotalFrames/NewFrameNumber at [0xA3DCE4]/
	// [0xA3DCE0], deadline [thread+0x30] = value+1), ret.
	// states 3/4: gate4; marker(0xD); if
	// EntityListCount(params[0x40])>0: marker(0xD),
	// L0 = Rand_integer(count), marker(0xD), marker(0xE),
	// params[0x44] = list[L0]; when that element is zero:
	// marker(0xA), L0=0, marker(0xE), params[0x44] =
	// params[0x34] list[0]; when nonzero L1=0 before the
	// common test. params[0x44]!=0 -> its
	// TriggerScript(0x46,0x120,{params[0x5C]}). gate5:
	// params[0x44] TriggerGlobalScript(0x11E,nullptr).
	// gate6: send -47 to Cache254 params[0x3C] node buf{1}.
	// gate7: Helper_745BB0 with CurrentScriptNode = frame
	// node. gate8: Helper_745920 walk on the scene node.
	// gate9: L2 = scene FindNode("StartMap"). gate10:
	// L2!=0, HasPropertyId(Cache params[0x140]) and
	// GetBlockId(L2)!=0 -> L3 = blockId-1, Cache25C node
	// marker(0x25) + params[0xA0]=L2, scene
	// TriggerScript(0x4A,0x4F,{L3,L2}) @0x74749D. gate11
	// fallthrough: marker(6), params[0x24]=1. Loop head:
	// params[0x24]>5 -> tail (scene (0x4B,0x50,{frameNode})
	// @0x7475D6); else scene TriggerScript(0x49,0x4E,
	// {params[0x24]}) and a nonzero result word broadcasts
	// Helper_745B50 (marker(4), params[0x1C]=0,
	// CurrentScriptNode = frame node). gate12: scene
	// (0x4A,0x4F,{params[0x24],0}). gate13: marker(6),
	// params[0x24]++, loop. Tail: gate14 Helper_7458C0 walk
	// on the scene; gate15 Helper_62E140 disable of
	// params[0x5C] under Common (skipped with gates 16/17/
	// marker(0xE) when params[0x44]==0 on the fallthrough;
	// states 16/17 enter at their gates); gate16
	// params[0x44] TriggerGlobalScript(0x11F,nullptr);
	// gate17 marker(0xE), params[0x44]=0. Then scene
	// (0x45,0x4A,{0}); gate18 scene (0x46,0x4B,{0}); gate19
	// send -48 to Cache254 params[0x3C]; gate20 send -9
	// buf{1} to Cache254 params[0x40]; gate21 Camera
	// SetFov(64.0f) on Cache260 node, then params[0xA4]==1
	// -> marker(0x24), params[0xA4]=0, pop tail; else
	// Cache264 node marker(0x12) params[0x50]=1, send -13
	// to the Cache254 node. gate22 -> pop tail.
	static void Proc_747090(ScriptThread* t)
	{
		Trace("[master_control_load_ctrl] thread 0x747090\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 4; ++i)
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
			//  Gate-chain probe (2026-12-13): one line per attempted
			//  scene trigger while the load gate chain runs, so a
			//  headless New Game run shows where it stops. Node::TriggerScript
			//  silently no-ops when the scene's sorted ScriptsList has no
			//  entry at index `id` with key `idA`.
			static int sceneTriggerLogged = 0;
			if (sceneTriggerLogged < 80)
				LogDump::LogA((char*)"LOAD gate scene trigger id=%d key=%d state=%d\n",
				              (int)id, (int)idA, state);
			++sceneTriggerLogged;
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(id, idA, (const uint8_t*)buf);
		};
		if (state < 0 || state > 0x16)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto block7470C7;
		case 1: goto blockGate1;
		case 2: goto blockGate2;
		case 3: case 4: goto blockGate4;
		case 5: goto blockGate5;
		case 6: goto blockGate6;
		case 7: goto blockGate7;
		case 8: goto blockGate8;
		case 9: goto blockGate9;
		case 10: goto blockGate10;
		case 11: goto blockGate11;
		case 12: goto blockGate12;
		case 13: goto blockGate13;
		case 14: goto blockGate14;
		case 15: goto blockGate15;
		case 16: goto blockGate16;
		case 17: goto blockGate17;
		case 18: goto blockGate18;
		case 19: goto blockGate19;
		case 20: goto blockGate20;
		case 21: goto blockGate21;
		case 22: goto blockGate22;
		}
	block7470C7:
		{
			t->AdjustStackSize(4);
			if (node)
				node->_86B4B0(0x12);
			SetParamWord(node, 0x54, 1);
			uint32_t buf[1] = { 1 };
			sceneTrigger(0x45, 0x4a, buf);
		}
	blockGate1:
		if (!gate(1))
			return;
		{
			uint32_t buf[1] = { 1 };
			sceneTrigger(0x46, 0x4b, buf);
		}
	blockGate2:
		if (!gate(2))
			return;
		t->SetCurrentStackState(3);
		t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	blockGate4:
		if (!gate(4))
			return;
		if (node)
			node->_86B4B0(0xd);
		//  Selection probe (2026-12-13): params+0x44 picks the node
		//  that receives 0x11E/0x11F at gates 5/16 (menu teardown).
		static bool gate4Probed = false;
		if (!gate4Probed)
		{
			gate4Probed = true;
			LogDump::LogA((char*)"LOAD gate4 probe: count40=%d word44before=%u count34=%d\n",
			              EntityListCount(ParamWord(node, 0x40)), ParamWord(node, 0x44),
			              EntityListCount(ParamWord(node, 0x34)));
		}
		if (EntityListCount(ParamWord(node, 0x40)) > 0)
		{
			if (node)
				node->_86B4B0(0xd);
			int riBuf[2] = { 0, EntityListCount(ParamWord(node, 0x40)) };
			if (tBuiltin)
				tBuiltin->Rand_integer(riBuf);
			t->CurrentLocalSlot(0) = riBuf[0];
			if (node)
			{
				node->_86B4B0(0xd);
				node->_86B4B0(0xe);
			}
			uint32_t elem = EntityListIndexWord(ParamWord(node, 0x40), t->CurrentLocalSlot(0));
			SetParamWord(node, 0x44, elem);
			if (elem != 0)
			{
				t->CurrentLocalSlot(1) = 0;
			}
			else
			{
				if (node)
					node->_86B4B0(0xa);
				t->CurrentLocalSlot(0) = 0;
				if (node)
					node->_86B4B0(0xe);
				SetParamWord(node, 0x44, EntityListIndexWord(ParamWord(node, 0x34), 0));
			}
			if (ParamWord(node, 0x44) != 0)
			{
				uint32_t buf[1] = { ParamWord(node, 0x5c) };
				if (Node* const target = ParamNode(node, 0x44))
					target->TriggerScript(0x46, 0x120, (const uint8_t*)buf);
			}
		}
	blockGate5:
		if (!gate(5))
			return;
		if (Node* const target = ParamNode(node, 0x44))
			target->TriggerGlobalScript(0x11e, nullptr);
	blockGate6:
		if (!gate(6))
			return;
		{
			uint32_t buf[1] = { 1 };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -47, buf);
		}
	blockGate7:
		if (!gate(7))
			return;
		ScriptThread::CurrentScriptNode = node;
		Helper_745BB0(t);
	blockGate8:
		if (!gate(8))
			return;
		{
			uint32_t sceneWord = (uint32_t)(uintptr_t)SceneNode(node);
			ScriptThread::CurrentScriptNode = node;
			Helper_745920(t, &sceneWord);
		}
	blockGate9:
		if (!gate(9))
			return;
		{
			uint32_t found = 0;
			if (Node* const scene = SceneNode(node))
			{
				int fa[2] = { 0, (int)(uintptr_t)"StartMap" };
				scene->FindNode_Impl(fa);
				found = (uint32_t)fa[0];
			}
			t->CurrentLocalSlot(2) = (int)found;
		}
	blockGate10:
		if (!gate(10))
			return;
		if (Node* const startMap = (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(2);
		    startMap && IsRegisteredNode(startMap))
		{
			bool hasProp = false;
			if (startMap->m_ScriptEntity)
			{
				int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0x140) };
				startMap->HasPropertyId(ga);
				hasProp = ga[0] != 0;
			}
			if (hasProp && BlockIdOf(startMap) != 0)
			{
				t->CurrentLocalSlot(3) = BlockIdOf(startMap) - 1;
				if (Node* const cache25c = ParamNode(CacheScriptNode, 0x25c))
				{
					cache25c->_86B4B0(0x25);
					SetParamWord(cache25c, 0xa0, (uint32_t)(uintptr_t)startMap);
				}
				uint32_t buf[2] = { (uint32_t)t->CurrentLocalSlot(3), (uint32_t)(uintptr_t)startMap };
				sceneTrigger(0x4a, 0x4f, buf);
			}
		}
	blockGate11:
		if (!gate(11))
			return;
		if (node)
			node->_86B4B0(6);
		SetParamWord(node, 0x24, 1);
	blockLoopHead:
		if ((int)ParamWord(node, 0x24) > 5)
			goto blockTail4B;
		{
			//  Native loop head @747508: buf = {out, slot} (slot stored
			//  at buf+4); GetLoadedBlock @89A4F0 reads args[1] as the
			//  index and overwrites args[0] with the block node.
			uint32_t buf[2] = { 0, ParamWord(node, 0x24) };
			sceneTrigger(0x49, 0x4e, buf);
			if (buf[0] != 0)
			{
				if (node)
				{
					node->_86B4B0(4);
					SetParamWord(node, 0x1c, 0);
				}
				ScriptThread::CurrentScriptNode = node;
				Helper_745B50(t, buf);
			}
		}
	blockGate12:
		if (!gate(12))
			return;
		{
			uint32_t buf[2] = { ParamWord(node, 0x24), 0 };
			sceneTrigger(0x4a, 0x4f, buf);
		}
	blockGate13:
		if (!gate(13))
			return;
		if (node)
			node->_86B4B0(6);
		if (node && node->m_Parameters)
			++node->m_Parameters[0x24 / 4];
		goto blockLoopHead;
	blockTail4B:
		{
			uint32_t buf[1] = { (uint32_t)(uintptr_t)node };
			sceneTrigger(0x4b, 0x50, buf);
		}
	blockGate14:
		if (!gate(14))
			return;
		{
			uint32_t sceneWord = (uint32_t)(uintptr_t)SceneNode(node);
			ScriptThread::CurrentScriptNode = node;
			Helper_7458C0(t, &sceneWord);
		}
	blockGate15:
		if (!gate(15))
			return;
		if (ParamWord(node, 0x44) == 0)
			goto block7476CD;
		{
			int slot = (int)ParamWord(node, 0x5c);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
		}
	blockGate16:
		if (!gate(16))
			return;
		{
			static bool gate16Probed = false;
			if (!gate16Probed)
			{
				gate16Probed = true;
				Node* const target = ParamNode(node, 0x44);
				LogDump::LogA((char*)"LOAD gate16 probe: target=%p name=%s word44=%u\n",
				              (void*)target, target && target->GetName() ? target->GetName() : "(null)",
				              ParamWord(node, 0x44));
			}
		}
		if (Node* const target = ParamNode(node, 0x44))
			target->TriggerGlobalScript(0x11f, nullptr);
	blockGate17:
		if (!gate(17))
			return;
		if (node)
			node->_86B4B0(0xe);
		SetParamWord(node, 0x44, 0);
	block7476CD:
		{
			uint32_t buf[1] = { 0 };
			sceneTrigger(0x45, 0x4a, buf);
		}
	blockGate18:
		if (!gate(18))
			return;
		{
			uint32_t buf[1] = { 0 };
			sceneTrigger(0x46, 0x4b, buf);
		}
	blockGate19:
		if (!gate(19))
			return;
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -48, nullptr);
	blockGate20:
		if (!gate(20))
			return;
		{
			uint32_t buf[1] = { 1 };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -9, buf);
		}
	blockGate21:
		if (!gate(21))
			return;
		if (Node* const camera = ParamNode(CacheScriptNode, 0x260))
			static_cast<Camera*>(camera)->SetFov(64.0f);
		if (ParamWord(node, 0xa4) == 1)
		{
			if (node)
				node->_86B4B0(0x24);
			SetParamWord(node, 0xa4, 0);
			popTail();
			return;
		}
		if (Node* const cache264 = ParamNode(CacheScriptNode, 0x264))
		{
			cache264->_86B4B0(0x12);
			SetParamWord(cache264, 0x50, 1);
		}
		SendScript(ParamNode(CacheScriptNode, 0x254), -13, nullptr);
	blockGate22:
		if (!gate(22))
			return;
		popTail();
	}

	//  Native 0x7478E0 (local-only proc installed by Proc_747090's
	//  gate 0x12; AddLocal x1: tINTEGER): 17-state dispatcher
	//  @0x747F58, ret @0x747F3A. Purpose: finish a blockload pass
	//  by probing the scene for the two "loader slot" nodes
	//  (TriggerScript 0x49/0x4E), copying their 0xA9F property
	//  into Cache25C params+0xB4/+0xB0, driving the marked node
	//  (Helper_62E140 on params+0x5C), sending -48/-9/-27 to the
	//  cache nodes, fading a common property (0x28 := 1.0f,
	//  0.2 s sleep), then running the trailing global triggers
	//  (0x11F, 0x45/0x4A, 0x46/0x4B, 0x47/0x4C) and clearing
	//  params+0x54 / local0 before popping. Callees (all
	//  plaintext, all ported): GetScene, TriggerScript x15,
	//  HasPropertyId/property poll/setter, sends x6,
	//  TriggerGlobalScript, Helper_62E140/62E110, 16 gates.
	//  The two out==0 branches skip the following entry gate,
	//  as in native.
	static void Proc_7478E0(ScriptThread* t)
	{
		Trace("[master_control_load_ctrl] thread 0x7478E0\n");
		if (!t)
			return;
		Node* const node = t->CurrentCallStackNode();
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		Node* const scene = SceneNode(node);
		Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
		Node* const cache25C = ParamNode(CacheScriptNode, 0x25c);
		Node* const common314 = ParamNode(CommonScriptNode, 0x314);
		const int state = t->CurrentStackState();
		if (state < 0 || state > 0x10)
		{
			t->DecrementStackSize();
			t->PopFromCallstack();
			return;
		}

		auto finish = [&]() {
			if (params && ParamWord(node, 0x4c) == 0)
			{
				if (node)
					node->_86B4B0(0x12);
				SetParamWord(node, 0x54, 0);
			}
			else
				t->CurrentLocalSlot(0) = 0;
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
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
		auto sceneTrigger = [&](const uint16_t id, const uint16_t idA, uint32_t* buf) {
			if (scene)
				scene->TriggerScript(id, idA, (const uint8_t*)buf);
		};
		auto hasProperty = [&](Node* target, const uint32_t propId, uint32_t& out) {
			out = 0;
			int ga[2] = { 0, (int)propId };
			if (target && target->m_ScriptEntity)
				target->HasPropertyId(ga);
			out = (uint32_t)ga[0];
		};

		//  Both lambdas return false on their early out==0 branch:
		//  native jumps straight into the next body, skipping that
		//  body's entry gate (@747D67/@747D99).
		auto action0 = [&]() -> bool {
			t->AdjustStackSize(1);
			uint32_t buf[2] = { 0, 1 };
			sceneTrigger(0x49, 0x4e, buf);
			if (buf[0] == 0)
			{
				uint32_t minusOne = 0xffffffffu;
				if (cache25C)
				{
					cache25C->_86B4B0(0x2a);
					SetParamWord(cache25C, 0xb4, minusOne);
				}
				return false;
			}
			sceneTrigger(0x49, 0x4e, buf);
			uint32_t has = 0;
			hasProperty((Node*)(uintptr_t)buf[0], ParamWord(CacheScriptNode, 0x12c), has);
			if (has == 0)
				return false;
			sceneTrigger(0x49, 0x4e, buf);
			uint32_t prop = 0;
			PollEntityProp((Node*)(uintptr_t)buf[0], 0xa9f, prop);
			if (cache25C)
			{
				cache25C->_86B4B0(0x2a);
				SetParamWord(cache25C, 0xb4, prop);
			}
			return true;
		};
		auto action2 = [&]() -> bool {
			uint32_t buf[2] = { 0, 0 };
			sceneTrigger(0x49, 0x4e, buf);
			if (buf[0] == 0)
			{
				uint32_t minusOne = 0xffffffffu;
				if (cache25C)
				{
					cache25C->_86B4B0(0x29);
					SetParamWord(cache25C, 0xb0, minusOne);
				}
				return false;
			}
			sceneTrigger(0x49, 0x4e, buf);
			uint32_t has = 0;
			hasProperty((Node*)(uintptr_t)buf[0], ParamWord(CacheScriptNode, 0x12c), has);
			if (has == 0)
				return false;
			sceneTrigger(0x49, 0x4e, buf);
			uint32_t prop = 0;
			PollEntityProp((Node*)(uintptr_t)buf[0], 0xa9f, prop);
			if (cache25C)
			{
				cache25C->_86B4B0(0x29);
				SetParamWord(cache25C, 0xb0, prop);
			}
			return true;
		};
		auto action3 = [&]() {
			if (ParamWord(node, 0x44) == 0)
				return;
			Node* const saved = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			int target = (int)ParamWord(node, 0x5c);
			Helper_62E140(t, &target);
			ScriptThread::CurrentScriptNode = saved;
		};
		auto action4 = [&]() {
			if (Node* const target = ParamNode(node, 0x44))
				target->TriggerGlobalScript(0x11f, nullptr);
		};
		auto action5 = [&]() {
			if (node)
			{
				node->_86B4B0(0xe);
				SetParamWord(node, 0x44, 0);
			}
		};
		auto action6 = [&]() {
			uint32_t zero[2] = { 0, 0 };
			sceneTrigger(0x45, 0x4a, zero);
		};
		auto action7 = [&]() {
			SendScript(ParamNode(cache254, 0x3c), -48, nullptr);
		};
		auto action8 = [&]() {
			uint32_t one = 1;
			SendScript(ParamNode(cache254, 0x40), -9, &one);
		};
		auto action9 = [&]() {
			SendScript(cache25C, -27, nullptr);
		};
		auto action10 = [&]() {
			if (ParamWord(node, 0xa8) == 0)
			{
				finish();
				return false;
			}
			if (node)
			{
				node->_86B4B0(0x25);
				SetParamWord(node, 0xa8, 0);
			}
			Node* const saved = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			int target = (int)ParamWord(CommonScriptNode, 0x314);
			Helper_62E110(t, &target);
			ScriptThread::CurrentScriptNode = saved;
			return true;
		};
		auto action11 = [&]() {
			const float one = 1.0f;
			if (common314)
				common314->CallPropertySetter(0x28, &one);
			t->SetCurrentStackState(10);
			t->SetSleepTime(0.2f, true);
		};
		auto action12 = [&]() {
			Node* const cache264 = ParamNode(CacheScriptNode, 0x264);
			if (cache264 && ParamWord(cache264, 0x50) == 0)
			{
				uint32_t zero = 0;
				SendScript(cache264, -7, &zero);
			}
		};
		auto action13 = [&]() {
			const float f03 = 0.3f;
			uint32_t buf[2] = { (uint32_t)(uintptr_t)common314, *reinterpret_cast<const uint32_t*>(&f03) };
			SendScript(ParamNode(cache254, 0x60), -5, buf);
		};
		auto action14 = [&]() {
			const float f04 = 4.0f;
			SendScript(ParamNode(cache254, 0x60), -16, &f04);
		};
		auto action15 = [&]() {
			uint32_t zero[2] = { 0, 0 };
			sceneTrigger(0x46, 0x4b, zero);
		};
		auto action16 = [&]() {
			sceneTrigger(0x47, 0x4c, nullptr);
		};

		//  Native jump table @0x747F58: state N enters at gate N
		//  (@7479ED..@747F4E) and falls through bodies N+1 onward.
		//  state 0 starts with its own body before gate 1; the
		//  out==0 branches inside bodies 0/2 jump directly into
		//  bodies 2/3 after writing -1 to cache25C params+B4/B0.
		if (state == 0)
		{
			const bool normalPath = action0();
			if (normalPath && !gate(1))
				return;
		}
		else if (state == 1 && !gate(1))
			return;
		if (state <= 1)
		{
			if (action2() && !gate(2))
				return;
		}
		else if (state == 2 && !gate(2))
			return;
		if (state <= 2)
		{
			action3();
			if (!gate(3))
				return;
		}
		if (state == 3 && !gate(3))
			return;
		if (state <= 3)
		{
			action4();
			if (!gate(4))
				return;
		}
		if (state == 4 && !gate(4))
			return;
		if (state <= 4)
		{
			action5();
			action6();
			if (!gate(5))
				return;
		}
		if (state == 5 && !gate(5))
			return;
		if (state <= 5)
		{
			action7();
			if (!gate(6))
				return;
		}
		if (state == 6 && !gate(6))
			return;
		if (state <= 6)
		{
			action8();
			if (!gate(7))
				return;
		}
		if (state == 7 && !gate(7))
			return;
		if (state <= 7)
		{
			action9();
			if (!gate(8))
				return;
		}
		if (state == 8 && !gate(8))
			return;
		if (state <= 8)
		{
			if (!action10())
				return;
			if (!gate(9))
				return;
		}
		if (state == 9 && !gate(9))
			return;
		if (state <= 9)
		{
			action11();
			return;
		}
		// states 10/11 share gate 11; state 12 enters at gate 12.
		if (state <= 11)
		{
			if (!gate(11))
				return;
			action12();
			if (!gate(12))
				return;
		}
		else if (state == 12)
		{
			if (!gate(12))
				return;
			action13();
			if (!gate(13))
				return;
		}
		else if (state == 13)
		{
			if (!gate(13))
				return;
			action14();
			if (!gate(14))
				return;
		}
		else if (state == 14)
		{
			if (!gate(14))
				return;
			action15();
			if (!gate(15))
				return;
		}
		else if (state == 15)
		{
			if (!gate(15))
				return;
			action16();
			if (!gate(16))
				return;
			finish();
			return;
		}
		else if (state == 16)
		{
			if (!gate(16))
				return;
			finish();
			return;
		}
		if (state <= 11)
		{
			action13();
			if (!gate(13))
				return;
		}
		action14();
		if (!gate(14))
			return;
		action15();
		if (!gate(15))
			return;
		action16();
		if (!gate(16))
			return;
		finish();
	}

	// Native 0x748840-0x74A859 ret, int3 pad to 0x74A85C, jump table
	// @0x74A85C states 0..0x24 (37 entries, dwords read from the file;
	// 3/4, 7/8, 9/10 and 11/12 share targets). AddLocal x6: tINTEGER,
	// s_blockload, tEntity, tINTEGER x3 -- six one-word locals L0..L5
	// (the s_blockload slot holds the StructType::ReturnNew buffer
	// pointer, as in Proc_746410; the pop tail releases it and does
	// StackSize -= 6).
	//
	// Purpose: the master load-screen driver, run as a resumable script
	// thread. It is a state dispatcher: early states show the loading
	// screen (scene TriggerScript 0x45/0x4A then 0x46/0x4B), park on frame
	// waits, then walk the blockload list in params[0xC] to pick the block
	// being loaded; the middle states lay out the load-screen text boxes
	// (params[0x60..0x74]) from an entity selected out of the
	// Cache[0x450] / params[0x34] / params[0x38] entity lists, driving
	// positions, colours, scales and text-slot indices, and the tail
	// states trigger the per-entity 0x46/0x47/0x11E scripts before
	// releasing the frame. Every state ends in one of the shared tails:
	// the normal gate continuation, the 0x74A6B6 shared body, or the
	// 0x74A836 pop tail (BlockLoadDelete(L1), StackSize -= 6,
	// PopFromCallstack).
	//
	// Notes:
	//  - edi is the local base and esi node->m_Parameters; native
	//    reloads edi after every call, which CurrentLocalSlot() makes
	//    implicit here.
	//  - L0 indexes the params[0x34] entity list (a block id-3
	//    property 0xB43 result); L2 is the pBlock of a cloned
	//    params[0xC] blockload element; L3 is the params[0xC] loop
	//    index; L4 is the random params[0x40] index; L5 is written but
	//    never read (kept for fidelity).
	//  - The 0xF4 journals go to CacheScriptNode, the others to the
	//    frame node.
	//  - @0x749AEE dereferences params[0x30] to get L2. It is not
	//    established what object params[0x30] points at (an
	//    s_blockload struct, a slot, or a list whose first word is the
	//    element base); the literal first-word load is kept, and
	//    BlockIdOf()/the property gates make a non-node value a safe
	//    no-op in the port.
	static void Proc_748840(ScriptThread* t)
	{
		Trace("[master_control_load_ctrl] thread 0x748840\n");
		if (!t)
			return;
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();

		auto popTail = [&]() {
			BlockLoadDelete(t->CurrentLocalSlot(1));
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
				popTail();
				return false;
			}
			return result != 1;
		};
		auto marker = [&](const uint32_t id) {
			if (node)
				node->_86B4B0(id);
		};
		auto cacheMarker = [&](const uint32_t id) {
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(id);
		};
		auto sceneTrigger = [&](const uint16_t id, const uint16_t idA, uint32_t* buf) {
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(id, idA, (const uint8_t*)buf);
		};
		auto fbits = [](const uint32_t word) {
			float f;
			std::memcpy(&f, &word, sizeof(f));
			return f;
		};
		auto entAt = [&](const int listOffset, const int index) -> Node* {
			return (Node*)(uintptr_t)EntityListIndexWord(ParamWord(node, listOffset), index);
		};
		auto list450Entity = [&]() -> Node* {
			return (Node*)(uintptr_t)EntityListIndexWord(ParamWord(CacheScriptNode, 0x450), t->CurrentLocalSlot(0));
		};
		auto hasPropertyId = [&](Node* const target, const uint32_t propertyId, uint32_t& out) {
			out = 0;
			int args[2] = { 0, (int)propertyId };
			if (target && target->m_ScriptEntity)
				target->HasPropertyId(args);
			out = (uint32_t)args[0];
		};
		auto pollVec = [&](Node* const target, const uint32_t propertyId, uint32_t out[4]) {
			out[0] = out[1] = out[2] = out[3] = 0;
			if (target && target->m_ScriptEntity && target->m_ScriptEntity->Script)
				target->m_ScriptEntity->Script->PollPropertyWord_869E80(target, propertyId, (int*)out);
		};
		auto frameWait = [&]() {
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto tb = [&](const int paramOffset) -> TextBox* {
			return static_cast<TextBox*>(ParamNode(node, paramOffset));
		};
		auto setProp = [&](const int paramOffset, const uint32_t propertyId, const float value) {
			if (Node* const target = ParamNode(node, paramOffset))
				target->CallPropertySetter((unsigned short)propertyId, &value);
		};
		auto setPos = [&](const int paramOffset, const float x, const float y, const float z, const float w) {
			if (Node* const target = ParamNode(node, paramOffset))
				target->SetPos(Vector4f(x, y, z, w));
		};
		auto setColor = [&](const int paramOffset, const float r, const float g, const float b, const float a) {
			if (TextBox* const target = tb(paramOffset))
				target->SetTextColor(ColorRGB(r, g, b, a));
		};
		auto setScale = [&](const int paramOffset, const float x, const float y, const float z, const float w) {
			float args[4] = { x, y, z, w };
			if (TextBox* const target = tb(paramOffset))
				target->SetTextScale(args);
		};
		auto setSlot = [&](const int paramOffset, const int index) {
			if (TextBox* const target = tb(paramOffset))
				target->SetTextSlotIndex(index);
		};
		auto setSpacing = [&](const int paramOffset, const float spacing) {
			if (TextBox* const target = tb(paramOffset))
				target->SetHorizontalSpacing(spacing);
		};
		auto resetTextSlots = [&]() {
			setSlot(0x60, 0);
			setSlot(0x64, 0);
			setSlot(0x68, 0);
			setSlot(0x6c, 0);
			setSlot(0x70, 0x50);
			setSlot(0x74, 0x50);
			int slot = (int)ParamWord(node, 0x5c);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		};
		auto applyTextSlots = [&]() {
			uint32_t value = 0;
			cacheMarker(0xf4);
			PollEntityProp(list450Entity(), 0x1e, value);
			setSlot(0x60, (int)value);
			cacheMarker(0xf4);
			PollEntityProp(list450Entity(), 0x1e, value);
			setSlot(0x64, (int)value);
			cacheMarker(0xf4);
			PollEntityProp(list450Entity(), 0x1f, value);
			setSlot(0x68, (int)value);
			cacheMarker(0xf4);
			PollEntityProp(list450Entity(), 0x20, value);
			setSlot(0x6c, (int)value);
			setSlot(0x70, 0x50);
			setSlot(0x74, 0x50);
			int slot = (int)ParamWord(node, 0x5c);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		};
		auto layoutDynamic = [&](const float scaleX) {
			uint32_t value[4];
			cacheMarker(0xf4);
			pollVec(list450Entity(), 0x22, value);
			setProp(0x60, 0x10e, fbits(value[0]));
			cacheMarker(0xf4);
			pollVec(list450Entity(), 0x21, value);
			setPos(0x60, fbits(value[0]), fbits(value[1]), fbits(value[2]), 0.0f);
			cacheMarker(0xf4);
			pollVec(list450Entity(), 0x22, value);
			setProp(0x64, 0x10e, fbits(value[0]));
			cacheMarker(0xf4);
			pollVec(list450Entity(), 0x24, value);
			setPos(0x64, fbits(value[0]), fbits(value[1]), fbits(value[2]), 0.0f);
			cacheMarker(0xf4);
			pollVec(list450Entity(), 0x23, value);
			setColor(0x60, fbits(value[0]), fbits(value[1]), fbits(value[2]), 0.0f);
			setSpacing(0x60, -0.5f);
			setSpacing(0x64, -0.5f);
			setScale(0x60, scaleX, 0.6f, 1.0f, 0.0f);
			setScale(0x64, scaleX, 0.6f, 1.0f, 0.0f);
		};
		auto layoutStatic = [&](const bool withScale) {
			setProp(0x60, 0x10e, 0.0f);
			setPos(0x60, 58.0f, 93.0f, 0.0f, 0.0f);
			setColor(0x60, 1.0f, 1.0f, 1.0f, 0.0f);
			setProp(0x64, 0x10e, 0.0f);
			setPos(0x64, 60.0f, 95.0f, 0.0f, 0.0f);
			setColor(0x64, 0.0f, 0.0f, 0.0f, 0.0f);
			setColor(0x60, 1.0f, 1.0f, 1.0f, 0.0f);
			setColor(0x64, 0.0f, 0.0f, 0.0f, 0.0f);
			if (withScale)
			{
				setScale(0x60, 0.7f, 0.5f, 1.0f, 0.0f);
				setScale(0x64, 0.7f, 0.5f, 1.0f, 0.0f);
				setScale(0x68, 0.5f, 0.4f, 1.0f, 0.0f);
				setScale(0x6c, 0.7f, 0.7f, 1.0f, 0.0f);
			}
			setPos(0x68, 64.0f, 445.0f, 0.0f, 0.0f);
			setPos(0x6c, 120.0f, 483.0f, 0.0f, 0.0f);
		};

		if (state < 0 || state > 0x24)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto S748873;
		case 1: goto S7488D5;
		case 2: goto S748926;
		case 3: case 4: goto S74897F;
		case 5: goto S7489B7;
		case 6: goto S748A84;
		case 7: case 8: goto S748AC6;
		case 9: case 10: goto S748AF4;
		case 11: case 12: goto S748B4C;
		case 13: goto S748BA5;
		case 14: goto S748BF7;
		case 15: goto S748C41;
		case 16: goto S748C91;
		case 17: goto S748CEC;
		case 18: goto S749767;
		case 19: goto S7497D1;
		case 20: goto S74983B;
		case 21: goto S74989A;
		case 22: goto S749998;
		case 23: goto S749A04;
		case 24: goto S749A70;
		case 25: goto S749AD0;
		case 26: goto S74A310;
		case 27: goto S74A37B;
		case 28: goto S74A3E6;
		case 29: goto S74A444;
		case 30: goto S74A55E;
		case 31: goto S74A5C9;
		case 32: goto S74A634;
		case 33: goto S74A694;
		case 34: goto S74A7AA;
		case 35: goto S74A7E7;
		case 36: goto S74A81C;
		}

	S748873:
	{
		t->AdjustStackSize(6);
		BlockLoadNew(t->CurrentLocalSlot(1));
		marker(0x12);
		SetParamWord(node, 0x54, 1);
		uint32_t buf[1] = { 1 };
		sceneTrigger(0x45, 0x4a, buf);
	}
	S7488D5:
	if (!gate(1))
		return;
	{
		uint32_t buf[1] = { 1 };
		sceneTrigger(0x46, 0x4b, buf);
	}
	S748926:
	if (!gate(2))
		return;
	t->SetCurrentStackState(3);
	frameWait();
	return;
	S74897F:
	if (!gate(4))
		return;
	if (ParamWord(CacheScriptNode, 0x314) == 0)
		goto S748B6E;
	S7489B7:
	if (!gate(5))
		return;
	{
		bool disabled = false;
		if (Node* const common = ParamNode(CacheScriptNode, 0x314))
			common->IsDisabled(&disabled);
		if (disabled)
			goto S748B6E;
		const float one = 1.0f;
		if (Node* const common = ParamNode(CacheScriptNode, 0x314))
			common->CallPropertySetter(0x28, &one);
	}
	{
		const float f = 0.6f;
		uint32_t buf[2] = { (uint32_t)(uintptr_t)ParamNode(CacheScriptNode, 0x314), 0 };
		std::memcpy(&buf[1], &f, sizeof(f));
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60), -4, buf);
	}
	S748A84:
	if (!gate(6))
		return;
	t->SetCurrentStackState(7);
	t->SetSleepTime(0.3f, true);
	return;
	S748AC6:
	if (!gate(8))
		return;
	t->SetCurrentStackState(9);
	goto S748B20;
	S748AF4:
	if (!gate(10))
		return;
	t->SetCurrentStackState(0xb);
	S748B20:
	frameWait();
	return;
	S748B4C:
	if (!gate(12))
		return;
	S748B6E:
	t->CurrentLocalSlot(0) = -1;
	if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x20))
		target->TriggerGlobalScript(0x1ee, nullptr);
	S748BA5:
	if (!gate(13))
		return;
	if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24))
		target->TriggerGlobalScript(0x1ee, nullptr);
	S748BF7:
	if (!gate(14))
		return;
	SendScript(ParamNode(CacheScriptNode, 0x264), -5, nullptr);
	S748C41:
	if (!gate(15))
		return;
	SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x64), -3, nullptr);
	S748C91:
	if (!gate(16))
		return;
	{
		uint32_t one = 1;
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -0x2f, &one);
	}
	S748CEC:
	if (!gate(17))
		return;
	marker(0);
	if (BlockListCount(ParamWord(node, 0xc)) <= 0)
		goto S749AE2;
	t->CurrentLocalSlot(3) = -1;
	BlockLoadDelete(t->CurrentLocalSlot(1));
	BlockLoadNew(t->CurrentLocalSlot(1));
	marker(0);
	for (;;)
	{
		++t->CurrentLocalSlot(3);
		if (t->CurrentLocalSlot(3) >= BlockListCount(ParamWord(node, 0xc)))
			break;
		BlockLoadDelete(t->CurrentLocalSlot(1));
		{
			uint32_t elem[4] = { 0, 0, 0, 0 };
			BlockListIndexWords(ParamWord(node, 0xc), t->CurrentLocalSlot(3), elem);
			t->CurrentLocalSlot(1) = (int)(uintptr_t)BlockLoadCloneWords(elem);
		}
		t->CurrentLocalSlot(2) = (int)*(uint32_t*)(uintptr_t)t->CurrentLocalSlot(1);
		if (t->CurrentLocalSlot(2) != 0)
		{
			uint32_t has = 0;
			hasPropertyId((Node*)(uintptr_t)t->CurrentLocalSlot(2), ParamWord(CacheScriptNode, 0x140), has);
			if (has != 0)
			{
				const int blockId = BlockIdOf((Node*)(uintptr_t)t->CurrentLocalSlot(2));
				if (blockId == 2)
				{
					uint32_t hasSpecific = 0;
					int args[2] = { 0, (int)(uintptr_t)"Specific_Id" };
					if (Node* const target = (Node*)(uintptr_t)t->CurrentLocalSlot(2))
					{
						if (target->m_ScriptEntity)
							target->HasProperty(args);
					}
					hasSpecific = (uint32_t)args[0];
					if (hasSpecific != 0)
					{
						uint32_t value = 0;
						if (Node* const target = (Node*)(uintptr_t)t->CurrentLocalSlot(2))
							target->GetScriptEntityPropertyValue(0xa9f, (uint8_t*)&value);
						marker(0x13);
						SetParamWord(node, 0x58, value);
					}
				}
				else if (blockId == 3)
				{
					uint32_t hasBlock = 0;
					hasPropertyId((Node*)(uintptr_t)t->CurrentLocalSlot(2), ParamWord(CacheScriptNode, 0x15c), hasBlock);
					if (hasBlock != 0)
					{
						uint32_t value = 0;
						if (Node* const target = (Node*)(uintptr_t)t->CurrentLocalSlot(2))
							target->GetScriptEntityPropertyValue(0xb43, (uint8_t*)&value);
						t->CurrentLocalSlot(0) = (int)value;
					}
				}
			}
		}
		marker(0);
	}
	S748EF1:
	if (t->CurrentLocalSlot(0) == -1)
		goto S7498AC;
	marker(0xa);
	if (!entAt(0x34, t->CurrentLocalSlot(0)))
		goto S74A6B6;
	marker(0xa);
	marker(0xe);
	SetParamWord(node, 0x44, (uint32_t)(uintptr_t)entAt(0x34, t->CurrentLocalSlot(0)));
	if (t->CurrentLocalSlot(0) > (int)ParamWord(CommonScriptNode, 0x2c0))
		goto S749250;
	S748F65:
	layoutDynamic(1.0f);
	goto S7495E6;
	S749250:
	layoutStatic(true);
	S7495E6:
	applyTextSlots();
	S749767:
	if (!gate(0x12))
		return;
	marker(0xa);
	{
		Node* const ent = entAt(0x34, t->CurrentLocalSlot(0));
		uint32_t buf[1] = { ParamWord(node, 0x5c) };
		if (ent)
			ent->TriggerScript(0x46, 0x120, (const uint8_t*)buf);
	}
	S7497D1:
	if (!gate(0x13))
		return;
	marker(0xa);
	{
		Node* const ent = entAt(0x34, t->CurrentLocalSlot(0));
		uint32_t buf[1] = { ParamWord(node, 0x78) };
		if (ent)
			ent->TriggerScript(0x47, 0x121, (const uint8_t*)buf);
	}
	S74983B:
	if (!gate(0x14))
		return;
	marker(0xa);
	{
		Node* const ent = entAt(0x34, t->CurrentLocalSlot(0));
		if (ent)
			ent->TriggerGlobalScript(0x11e, nullptr);
	}
	S74989A:
	if (!t->HasSavedCallStack())
		goto S74A6B6;
	{
		const int result = t->PopFromStackAndSetCurrent(0x15);
		if (result == -1)
		{
			popTail();
			return;
		}
		if (result == 1)
			return;
	}
	goto S74A6B6;

	S7498AC:
	if ((int)ParamWord(node, 0x58) == -1)
		goto S74A6B6;
	marker(0xb);
	if (!entAt(0x38, (int)ParamWord(node, 0x58)))
		goto S74A6B6;
	marker(0xb);
	marker(0xe);
	SetParamWord(node, 0x44, (uint32_t)(uintptr_t)entAt(0x38, (int)ParamWord(node, 0x58)));
	resetTextSlots();
	S749998:
	if (!gate(0x16))
		return;
	marker(0xb);
	{
		Node* const ent = entAt(0x38, (int)ParamWord(node, 0x58));
		uint32_t buf[1] = { ParamWord(node, 0x5c) };
		if (ent)
			ent->TriggerScript(0x46, 0x120, (const uint8_t*)buf);
	}
	S749A04:
	if (!gate(0x17))
		return;
	marker(0xb);
	{
		Node* const ent = entAt(0x38, (int)ParamWord(node, 0x58));
		uint32_t buf[1] = { ParamWord(node, 0x78) };
		if (ent)
			ent->TriggerScript(0x47, 0x121, (const uint8_t*)buf);
	}
	S749A70:
	if (!gate(0x18))
		return;
	marker(0xb);
	{
		Node* const ent = entAt(0x38, (int)ParamWord(node, 0x58));
		if (ent)
			ent->TriggerGlobalScript(0x11e, nullptr);
	}
	S749AD0:
	if (!t->HasSavedCallStack())
		goto S74A6B6;
	{
		const int result = t->PopFromStackAndSetCurrent(0x19);
		if (result == -1)
		{
			popTail();
			return;
		}
		if (result == 1)
			return;
	}
	goto S74A6B6;

	S749AE2:
	{
		marker(9);
		const uint32_t word = ParamWord(node, 0x30);
		const uint32_t l2 = word ? *(uint32_t*)(uintptr_t)word : 0;
		t->CurrentLocalSlot(2) = (int)l2;
		if (l2 != 0)
		{
			Node* const target = (Node*)(uintptr_t)l2;
			const int blockId = BlockIdOf(target);
			if (blockId == 2)
			{
				uint32_t has = 0;
				hasPropertyId(target, ParamWord(CacheScriptNode, 0x12c), has);
				if (has != 0)
				{
					uint32_t value = 0;
					target->GetScriptEntityPropertyValue(0xa9f, (uint8_t*)&value);
					marker(0x13);
					SetParamWord(node, 0x58, value);
				}
			}
			else if (blockId == 3)
			{
				uint32_t has = 0;
				hasPropertyId(target, ParamWord(CacheScriptNode, 0x15c), has);
				if (has != 0)
				{
					uint32_t value = 0;
					target->GetScriptEntityPropertyValue(0xb43, (uint8_t*)&value);
					t->CurrentLocalSlot(0) = (int)value;
				}
			}
		}
	}
	S749BC9:
	if (t->CurrentLocalSlot(0) == -1)
		goto S74A472;
	marker(0xa);
	if (!entAt(0x34, t->CurrentLocalSlot(0)))
		goto S74A6B6;
	marker(0xa);
	marker(0xe);
	SetParamWord(node, 0x44, (uint32_t)(uintptr_t)entAt(0x34, t->CurrentLocalSlot(0)));
	if (t->CurrentLocalSlot(0) > (int)ParamWord(CommonScriptNode, 0x2c0))
		goto S749F39;
	S749C3E:
	layoutDynamic(1.6f);
	goto S74A18F;
	S749F39:
	layoutStatic(false);
	S74A18F:
	applyTextSlots();
	S74A310:
	if (!gate(0x1a))
		return;
	marker(0xa);
	{
		Node* const ent = entAt(0x34, t->CurrentLocalSlot(0));
		uint32_t buf[1] = { ParamWord(node, 0x5c) };
		if (ent)
			ent->TriggerScript(0x46, 0x120, (const uint8_t*)buf);
	}
	S74A37B:
	if (!gate(0x1b))
		return;
	marker(0xa);
	{
		Node* const ent = entAt(0x34, t->CurrentLocalSlot(0));
		uint32_t buf[1] = { ParamWord(node, 0x78) };
		if (ent)
			ent->TriggerScript(0x47, 0x121, (const uint8_t*)buf);
	}
	S74A3E6:
	if (!gate(0x1c))
		return;
	marker(0xa);
	{
		Node* const ent = entAt(0x34, t->CurrentLocalSlot(0));
		if (ent)
			ent->TriggerGlobalScript(0x11e, nullptr);
	}
	S74A444:
	if (!t->HasSavedCallStack())
		goto S74A6B6;
	{
		const int result = t->PopFromStackAndSetCurrent(0x1d);
		if (result == -1)
		{
			popTail();
			return;
		}
		if (result == 1)
			return;
	}
	goto S74A6B6;

	S74A472:
	if ((int)ParamWord(node, 0x58) == -1)
		goto S74A6B6;
	marker(0xb);
	if (!entAt(0x38, (int)ParamWord(node, 0x58)))
		goto S74A6B6;
	marker(0xb);
	marker(0xe);
	SetParamWord(node, 0x44, (uint32_t)(uintptr_t)entAt(0x38, (int)ParamWord(node, 0x58)));
	resetTextSlots();
	S74A55E:
	if (!gate(0x1e))
		return;
	marker(0xb);
	{
		Node* const ent = entAt(0x38, (int)ParamWord(node, 0x58));
		uint32_t buf[1] = { ParamWord(node, 0x5c) };
		if (ent)
			ent->TriggerScript(0x46, 0x120, (const uint8_t*)buf);
	}
	S74A5C9:
	if (!gate(0x1f))
		return;
	marker(0xb);
	{
		Node* const ent = entAt(0x38, (int)ParamWord(node, 0x58));
		uint32_t buf[1] = { ParamWord(node, 0x78) };
		if (ent)
			ent->TriggerScript(0x47, 0x121, (const uint8_t*)buf);
	}
	S74A634:
	if (!gate(0x20))
		return;
	marker(0xb);
	{
		Node* const ent = entAt(0x38, (int)ParamWord(node, 0x58));
		if (ent)
			ent->TriggerGlobalScript(0x11e, nullptr);
	}
	S74A694:
	if (!t->HasSavedCallStack())
		goto S74A6B6;
	{
		const int result = t->PopFromStackAndSetCurrent(0x21);
		if (result == -1)
		{
			popTail();
			return;
		}
		if (result == 1)
			return;
	}

	S74A6B6:
	if (ParamWord(node, 0x44) != 0)
		goto S74A801;
	marker(0xd);
	if (EntityListCount(ParamWord(node, 0x40)) <= 0)
		goto S74A801;
	marker(0xd);
	{
		int randArgs[2] = { 0, EntityListCount(ParamWord(node, 0x40)) };
		if (tBuiltin)
			tBuiltin->Rand_integer(randArgs);
		t->CurrentLocalSlot(4) = randArgs[0];
	}
	marker(0xd);
	marker(0xe);
	{
		Node* const ent = entAt(0x40, t->CurrentLocalSlot(4));
		SetParamWord(node, 0x44, (uint32_t)(uintptr_t)ent);
		if (ent)
			t->CurrentLocalSlot(5) = 0;
		else
		{
			marker(0xa);
			t->CurrentLocalSlot(4) = 0;
			marker(0xe);
			SetParamWord(node, 0x44, (uint32_t)(uintptr_t)entAt(0x34, 0));
		}
	}
	if (ParamWord(node, 0x44) == 0)
		goto S74A801;
	{
		Node* const ent = ParamNode(node, 0x44);
		uint32_t buf[1] = { ParamWord(node, 0x5c) };
		if (ent)
			ent->TriggerScript(0x46, 0x120, (const uint8_t*)buf);
	}
	S74A7AA:
	if (!gate(0x22))
		return;
	{
		Node* const ent = ParamNode(node, 0x44);
		if (ent)
			ent->TriggerGlobalScript(0x11e, nullptr);
	}
	S74A7E7:
	if (!gate(0x23))
		return;
	S74A801:
	if (ParamWord(node, 0x84) == 0)
	{
		popTail();
		return;
	}
	{
		ScriptThread::CurrentScriptNode = node;
		Helper_745BB0(t);
	}
	S74A81C:
	if (!t->HasSavedCallStack())
	{
		popTail();
		return;
	}
	{
		const int result = t->PopFromStackAndSetCurrent(0x24);
		if (result == 1)
			return;
	}
	popTail();
	}

	// Native 0x74A8F0 (local-only proc, pushed by Proc_74BE10 /
	// State_74C240; AddLocal x9: s_blockload, tINTEGER,
	// list(s_blockload), tEntity, tINTEGER, tSTRING, tEntity,
	// tINTEGER, tINTEGER), 0x74A8F0-0x74B70B ret, jump table
	// @0x74B70C states 0..0x14. Purpose: the main blockload
	// staging driver. State 0: AdjustStackSize(9), ReturnNew
	// L0/L2, L5=0, state=1, PushToCallStack(Proc_748840) and
	// return. Gate 2 clears L2, then Loop1 over the frame
	// params[0xC] list (marker(0) in the condition and at the
	// body top): clone elem -> L0 (L3 = pBlock); BlockId==1 ->
	// scene TriggerScript(0x49,0x4E,{0,0}) and on a nonzero
	// result broadcast Helper_745B50 (marker(4), params[0x1C]
	// =0); gate 3 op9-pushes the clone into L2. Loop2 mirrors
	// it for BlockId==2 with buf {0,1}, gate 4, then poll
	// prop 2 (0x869E80) on L3, marker(0x145) on Cache and
	// Cache params[0x594] = poll. Loop3: op7 index-of the
	// clone in L2 (Global[83]); only when -1: scene
	// (0x49,0x4E,{0,blockId-1}) + broadcast, gate 5, op9 push.
	// Then marker(0x27) on the Cache25C node appends every
	// elem of its params[0xA8] list into L2 (same push) and
	// clears that list. Loop4 over L2: HasPropertyId(
	// Cache[0x140]) gate on L3; L4 = blockId-1; BlockId==3 ->
	// scene (0x4A,0x4F,{L4,L3}) + gate 6; BlockId==1 records
	// L3 to Cache25C params[0xA0] (marker(0x25)), ==2 to
	// params[0x9C] (marker(0x24)), then the same trigger +
	// gate 7. Post-loop scene (0x4B,0x50,{frameNode}), gate 8,
	// (0x4C,0x51,null), gate 9. Loop5 over L2 (L7 pre-increment
	// condition): clone elem -> L0 (Delete first), pool-strdup
	// its sTeleportName into L5 (ReleaseMemory of the old
	// first), tSTRING op2 != "" gate (modelled as a nonempty
	// string test, Proc_78A7C0 precedent); when nonempty,
	// FindNode_Impl(scene, L5) -> L6, gate 10, and when L6:
	// Cache258 params[0x24]==0 -> send -20 {L6} to Common
	// params[0x84] node's params[0x48], gate 13; else send
	// -43 {L6} to Cache258 params[0x24] node's params[0x48],
	// gate 11, send -9 {0} to Common params[0x84], gate 12.
	// Common tail: Helper_745DA0(thread, {L0.pBlock}) with
	// CurrentScriptNode = frame node, gate 14. Exhausted:
	// Helper_7458C0 walk on the scene node, gate 15, scene
	// (0x4D,0x52,null), gate 16, send -9
	// {Cache254 params[0x2C] node's params[0x150], 0} to
	// Cache260 params[0x14] node, gate 17, send -26 (null)
	// to Cache params[0x25C] node, gate 18, state=0x13 +
	// PushToCallStack(Proc_7478E0). States 0x13/0x14: gate
	// 0x14, marker(0), clear params[0xC] and L2 (op3), marker
	// (0x10), params[0x4C]=0, pop tail. Pop tail (gate -1 or
	// state >0x14): Delete L0, list Delete L2, ReleaseMemory
	// L5, StackSize -= 9, PopFromCallstack. Mid-loop gate
	// entries are bottom labels jumping to their native
	// continuation points. GOG re-census (2026-12-13): the
	// old SecuROM blocker Helper_745DA0/@406AB0 is plaintext
	// in TOD-GOG.exe -- @0x745DA0 is four descendant walks
	// (0x13A/0x13B/0x161/0x1DA via @0x7459D0/@0x745A30/
	// @0x745A90/@0x745AF0), ported above the walk helpers;
	// @0x406AB0 is not called from this proc at all.
	static void Proc_74A8F0(ScriptThread* t)
	{
		Trace("[master_control_load_ctrl] thread 0x74A8F0\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		uint32_t elemW[2] = {};
		uint32_t* clonedBuf = nullptr;
		uint32_t sendBuf[2] = {};
		uint32_t pollWord = 0;
		int fa[2] = {};
		// Descendant sends can change the VM's global local offset.
		// Keep this frame's base across those calls and re-fetch each
		// slot in case nested dispatch reallocates the flat stack.
		const unsigned base = t->GetCurrentStackElement()->m_LocalOffset;
		auto slot = [&](const int index) -> int& { return t->StackSlotAt(base + index); };
		auto l0buf = [&]() -> uint32_t* {
			return (uint32_t*)(uintptr_t)(uint32_t)slot(0);
		};
		auto l2word = [&]() -> uint32_t { return (uint32_t)slot(2); };
		auto l3node = [&]() -> Node* { return (Node*)(uintptr_t)(uint32_t)slot(3); };
		auto marker = [&](const uint32_t mark) {
			if (node)
				node->_86B4B0(mark);
		};
		auto popTail = [&]() {
			BlockLoadDelete(slot(0));
			if (DataType* const listType = (DataType*)GlobalScriptsArray[83])
				listType->Delete((char*)&slot(2));
			ReleaseStringWord_4778D0(reinterpret_cast<uint32_t&>(slot(5)));
			for (int i = 0; i < 9; ++i)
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
		auto sceneTrigger49 = [&](const uint32_t arg1) -> uint32_t {
			uint32_t buf[2] = { 0, arg1 };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x49, 0x4e, (const uint8_t*)buf);
			return buf[0];
		};
		auto broadcast = [&](const uint32_t resultWord) {
			marker(4);
			SetParamWord(node, 0x1c, 0);
			ScriptThread::CurrentScriptNode = node;
			uint32_t buf[1] = { resultWord };
			Helper_745B50(t, buf);
		};
		auto cloneElemToL0 = [&](const uint32_t listWord, const int index) {
			BlockListIndexWords(listWord, index, elemW);
			clonedBuf = BlockLoadCloneWords(elemW);
			BlockLoadDelete(slot(0));
			slot(0) = (int)(uintptr_t)clonedBuf;
			slot(3) = clonedBuf ? (int)clonedBuf[0] : 0;
		};
		auto pushL0ToL2 = [&]() {
			if (uint32_t* const buf = l0buf())
				BlockLoadListPushClone(l2word(), buf);
		};
		auto poll2Stamp = [&]() {
			PollEntityProp(l3node(), 2, pollWord);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x145);
			SetParamWord(CacheScriptNode, 0x594, pollWord);
		};
		if (state < 0 || state > 0x14)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1:
		case 2: goto Gate2;
		case 3: goto Gate3Entry;
		case 4: goto Gate4Entry;
		case 5: goto Gate5Entry;
		case 6: goto Gate6Entry;
		case 7: goto Gate7Entry;
		case 8: goto Gate8Entry;
		case 9: goto Gate9Entry;
		case 10: goto Gate10Entry;
		case 11: goto Gate11Entry;
		case 12: goto Gate12Entry;
		case 13: goto Gate13Entry;
		case 14: goto Gate14Entry;
		case 15: goto Gate15Entry;
		case 16: goto Gate16Entry;
		case 17: goto Gate17Entry;
		case 18: goto Gate18Entry;
		case 19:
		case 20: goto ClearPop;
		case 0: break;
		}
		// State 0 body.
		t->AdjustStackSize(9);
		BlockLoadNew(slot(0));
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[83];
			if (listType)
				listType->ReturnNew(&slot(2));
		}
		slot(5) = 0;
		t->SetCurrentStackState(1);
		t->PushToCallStack(&Proc_748840, 0, node, (void*)GlobalScriptsArray[360]);
		return;
	Gate2:
		if (!gate(2))
			return;
		BlockListClear(l2word());
		slot(1) = 0;
	Loop1Top:
		marker(0);
		if (!(slot(1) <= BlockListCount(ParamWord(node, 0xc)) - 1))
			goto Loop2Setup;
		marker(0);
		cloneElemToL0(ParamWord(node, 0xc), slot(1));
		if (BlockIdOf(l3node()) == 1)
		{
			if (const uint32_t result = sceneTrigger49(0))
				broadcast(result);
			if (!gate(3))
				return;
			pushL0ToL2();
		}
	Loop1Next:
		++slot(1);
		goto Loop1Top;
	Loop2Setup:
		slot(1) = 0;
	Loop2Top:
		marker(0);
		if (!(slot(1) <= BlockListCount(ParamWord(node, 0xc)) - 1))
			goto Loop3Setup;
		marker(0);
		cloneElemToL0(ParamWord(node, 0xc), slot(1));
		if (BlockIdOf(l3node()) == 2)
		{
			if (const uint32_t result = sceneTrigger49(1))
				broadcast(result);
			if (!gate(4))
				return;
			pushL0ToL2();
			poll2Stamp();
		}
	Loop2Next:
		++slot(1);
		goto Loop2Top;
	Loop3Setup:
		slot(1) = 0;
	Loop3Top:
		marker(0);
		if (!(slot(1) <= BlockListCount(ParamWord(node, 0xc)) - 1))
			goto AfterLoop3;
		marker(0);
		cloneElemToL0(ParamWord(node, 0xc), slot(1));
		if (uint32_t* const buf = l0buf())
		{
			if (BlockListIndexOf(l2word(), buf) == -1)
			{
				if (const uint32_t result = sceneTrigger49((uint32_t)(BlockIdOf(l3node()) - 1)))
					broadcast(result);
				if (!gate(5))
					return;
				pushL0ToL2();
			}
		}
	Loop3Next:
		++slot(1);
		goto Loop3Top;
	AfterLoop3:
		{
			Node* const cache25C = ParamNode(CacheScriptNode, 0x25c);
			if (cache25C)
				cache25C->_86B4B0(0x27);
			if (BlockListCount(ParamWord(cache25C, 0xa8)) != 0)
			{
				slot(1) = 0;
				if (cache25C)
					cache25C->_86B4B0(0x27);
				if (slot(1) <= BlockListCount(ParamWord(cache25C, 0xa8)) - 1)
				{
					do
					{
						if (cache25C)
							cache25C->_86B4B0(0x27);
						BlockListIndexWords(ParamWord(cache25C, 0xa8), slot(1), elemW);
						BlockLoadListPushClone(l2word(), elemW);
						++slot(1);
						if (cache25C)
							cache25C->_86B4B0(0x27);
					} while (slot(1) <= BlockListCount(ParamWord(cache25C, 0xa8)) - 1);
				}
				if (cache25C)
					cache25C->_86B4B0(0x27);
				BlockListClear(ParamWord(cache25C, 0xa8));
			}
			slot(1) = 0;
		}
	Loop4Top:
		if (!(BlockListCount(l2word()) - 1 >= slot(1)))
			goto PostLoop;
		cloneElemToL0(l2word(), slot(1));
		if (slot(3) != 0)
		{
			bool hasProp = false;
			if (Node* const l3 = l3node())
			{
				int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0x140) };
				if (l3->m_ScriptEntity)
					l3->HasPropertyId(ga);
				hasProp = ga[0] != 0;
			}
			if (hasProp)
			{
				slot(4) = BlockIdOf(l3node()) - 1;
				if (BlockIdOf(l3node()) == 3)
				{
					uint32_t buf[2] = { (uint32_t)slot(4), (uint32_t)slot(3) };
					if (Node* const scene = SceneNode(node))
						scene->TriggerScript(0x4a, 0x4f, (const uint8_t*)buf);
					if (!gate(6))
						return;
				}
				else
				{
					if (BlockIdOf(l3node()) == 1)
					{
						if (Node* const cache25C = ParamNode(CacheScriptNode, 0x25c))
						{
							cache25C->_86B4B0(0x25);
							SetParamWord(cache25C, 0xa0, (uint32_t)slot(3));
						}
					}
					else if (BlockIdOf(l3node()) == 2)
					{
						if (Node* const cache25C = ParamNode(CacheScriptNode, 0x25c))
						{
							cache25C->_86B4B0(0x24);
							SetParamWord(cache25C, 0x9c, (uint32_t)slot(3));
						}
					}
					uint32_t buf[2] = { (uint32_t)slot(4), (uint32_t)slot(3) };
					if (Node* const scene = SceneNode(node))
						scene->TriggerScript(0x4a, 0x4f, (const uint8_t*)buf);
					if (!gate(7))
						return;
				}
			}
		}
	Loop4Next:
		++slot(1);
		goto Loop4Top;
	PostLoop:
		{
			uint32_t buf[1] = { (uint32_t)(uintptr_t)node };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x4b, 0x50, (const uint8_t*)buf);
		}
		if (!gate(8))
			return;
	PostLoop4C:
		if (Node* const scene = SceneNode(node))
			scene->TriggerScript(0x4c, 0x51, nullptr);
		if (!gate(9))
			return;
	Loop5Setup:
		slot(7) = -1;
		BlockLoadDelete(slot(0));
		BlockLoadNew(slot(0));
	Loop5Top:
		while (++slot(7) < BlockListCount(l2word()))
		{
			BlockListIndexWords(l2word(), slot(7), elemW);
			clonedBuf = BlockLoadCloneWords(elemW);
			BlockLoadDelete(slot(0));
			slot(0) = (int)(uintptr_t)clonedBuf;
			{
				uint32_t* const buf = l0buf();
				const uint32_t clonedStr = buf ? buf[1] : 0;
				const uint32_t newWord = clonedStr ? PoolStrdup_488290((const char*)(uintptr_t)clonedStr) : 0;
				ReleaseStringWord_4778D0(reinterpret_cast<uint32_t&>(slot(5)));
				slot(5) = (int)newWord;
			}
			//  tSTRING PerformOperation(2) != "" gate (modelled
			//  as a nonempty-string test, Proc_78A7C0 precedent).
			if (slot(5) != 0 && ((const char*)(uintptr_t)(uint32_t)slot(5))[0] != '\0')
			{
				fa[0] = 0;
				fa[1] = slot(5);
				if (Node* const scene = SceneNode(node))
					scene->FindNode_Impl(fa);
				slot(6) = fa[0];
				if (!gate(10))
					return;
			Loop5FoundCheck:
				if (slot(6) != 0)
				{
					if (ParamWord(ParamNode(CacheScriptNode, 0x258), 0x24) == 0)
					{
						sendBuf[0] = (uint32_t)slot(6);
						SendScript(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48), -20, sendBuf);
						if (!gate(13))
							return;
					}
					else
					{
						sendBuf[0] = (uint32_t)slot(6);
						SendScript(ParamNode(ParamNode(ParamNode(CacheScriptNode, 0x258), 0x24), 0x48), -43, sendBuf);
						if (!gate(11))
							return;
					SendMinus9_5:
						sendBuf[0] = 0;
						SendScript(ParamNode(CommonScriptNode, 0x84), -9, sendBuf);
						if (!gate(12))
							return;
					}
				}
			}
		Loop5HelperTail:
			{
				uint32_t* const buf = l0buf();
				uint32_t tailBuf[1] = { buf ? buf[0] : 0 };
				ScriptThread::CurrentScriptNode = node;
				Helper_745DA0(t, tailBuf);
			}
			if (!gate(14))
				return;
		}
		{
			uint32_t sceneWord = (uint32_t)(uintptr_t)SceneNode(node);
			ScriptThread::CurrentScriptNode = node;
			Helper_7458C0(t, &sceneWord);
		}
		if (!gate(15))
			return;
	PostWalkTrigger:
		if (Node* const scene = SceneNode(node))
			scene->TriggerScript(0x4d, 0x52, nullptr);
		if (!gate(16))
			return;
	SendTail9:
		{
			uint32_t buf[2] = { ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c), 0x150), 0 };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -9, buf);
		}
		if (!gate(17))
			return;
	SendTail26:
		SendScript(ParamNode(CacheScriptNode, 0x25c), -26, nullptr);
		if (!gate(18))
			return;
	Push7478E0:
		t->SetCurrentStackState(0x13);
		t->PushToCallStack(&Proc_7478E0, 0, node, (void*)GlobalScriptsArray[360]);
		return;
	ClearPop:
		if (!gate(0x14))
			return;
		marker(0);
		BlockListClear(ParamWord(node, 0xc));
		BlockListClear(l2word());
		marker(0x10);
		SetParamWord(node, 0x4c, 0);
		g_LoadCtrlBlockLoadFinished = true;
		popTail();
		return;
	Gate3Entry:
		if (!gate(3))
			return;
		pushL0ToL2();
		goto Loop1Next;
	Gate4Entry:
		if (!gate(4))
			return;
		pushL0ToL2();
		poll2Stamp();
		goto Loop2Next;
	Gate5Entry:
		if (!gate(5))
			return;
		pushL0ToL2();
		goto Loop3Next;
	Gate6Entry:
		if (!gate(6))
			return;
		goto Loop4Next;
	Gate7Entry:
		if (!gate(7))
			return;
		goto Loop4Next;
	Gate8Entry:
		if (!gate(8))
			return;
		goto PostLoop4C;
	Gate9Entry:
		if (!gate(9))
			return;
		goto Loop5Setup;
	Gate10Entry:
		if (!gate(10))
			return;
		goto Loop5FoundCheck;
	Gate11Entry:
		if (!gate(11))
			return;
		goto SendMinus9_5;
	Gate12Entry:
		if (!gate(12))
			return;
		goto Loop5HelperTail;
	Gate13Entry:
		if (!gate(13))
			return;
		goto Loop5HelperTail;
	Gate14Entry:
		if (!gate(14))
			return;
		goto Loop5Top;
	Gate15Entry:
		if (!gate(15))
			return;
		goto PostWalkTrigger;
	Gate16Entry:
		if (!gate(16))
			return;
		goto SendTail9;
	Gate17Entry:
		if (!gate(17))
			return;
		goto SendTail26;
	Gate18Entry:
		if (!gate(18))
			return;
		goto Push7478E0;
	}

	// Native 0x74B760 (local-only proc, installed by
	// State_74C100's Store; AddLocal x4: tEntity, tSTRING,
	// tINTEGER, tEntity), 0x74B760-0x74BE0D ret, jump table
	// @0x74BDC0 states 0..0x10. Purpose: stage one folder
	// block (the s_blockload struct State_74C100 cloned over
	// params[0x30]) through the scene slot chain. State 0:
	// AdjustStackSize(4), L1 (string) = 0, state=1,
	// PushToCallStack(Proc_748840) and return. States 1/2:
	// gate 2, then marker(9), L0 = params[0x30] struct word0
	// (pBlock), marker(9), adopt its word1 string into L1
	// (StringType Clone self-assign @0x5145F0, old L1 freed).
	// When L0 != 0 and HasPropertyId(Cache params[0x140]):
	// L2 = GetBlockId(L0)-1; scene TriggerScript(0x49,0x4E,
	// {0,L2}); when L0 != result word: trigger again
	// ({0,L2}) and on a nonzero result broadcast
	// Helper_745B50 (marker(4), params[0x1C]=0), then gate 3:
	// BlockId==1 records L0 to Cache25C params[0xA0]
	// (marker(0x25)), ==2 to params[0x9C] (marker(0x24));
	// scene (0x4A,0x4F,{L2,L0}), gate 4, (0x4B,0x50,{node}),
	// gate 5, (0x4C,0x51,null), gate 6, Helper_745DA0({L0}),
	// gate 7, scene (0x4D,0x52,null), gate 8. When L0 equals
	// the first trigger result, jump straight to the string
	// gate. String gate (LAB @0x74BB3A): tSTRING op2 != ""
	// on L1 (modelled nonempty test); when nonempty,
	// FindNode_Impl(scene, L1) -> L3, gate 9, and when L3:
	// Cache258 params[0x24]==0 -> send -20 {L3} to Common
	// params[0x84] node's params[0x48], gate 12; else send
	// -43 {L3} to Cache258 params[0x24] node's params[0x48],
	// gate 10, send -9 {0} to Common params[0x84], gate 11.
	// Then Helper_7458C0 walk on the scene node, gate 13.
	// Tail (LAB @0x74BD10, also the L0==0 / no-property
	// entry): scene TriggerScript(0x46,0x4B,{0}); gate 14;
	// state=0xF + PushToCallStack(Proc_7478E0). States
	// 0xF/0x10: gate 0x10 into the pop tail. Pop tail:
	// ReleaseMemory(L1), StackSize -= 4, PopFromCallstack.
	// Mid-chain gate entries are bottom labels jumping to
	// their native continuation points. GOG decode
	// (2026-12-13, REA pseudocode + objdump): the
	// Helper_745DA0 tail-call here is the same plaintext
	// four-walk broadcast as in Proc_74A8F0.
	static void Proc_74B760(ScriptThread* t)
	{
		Trace("[master_control_load_ctrl] thread 0x74B760\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		uint32_t sendBuf[2] = {};
		int fa[2] = {};
		auto slot = [&](const int index) -> int& { return t->CurrentLocalSlot(index); };
		auto marker = [&](const uint32_t mark) {
			if (node)
				node->_86B4B0(mark);
		};
		auto popTail = [&]() {
			uint32_t stringWord = (uint32_t)t->CurrentLocalSlot(1);
			ReleaseStringWord_4778D0(stringWord);
			for (int i = 0; i < 4; ++i)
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
		auto sceneTrigger49 = [&]() -> uint32_t {
			uint32_t buf[2] = { 0, (uint32_t)t->CurrentLocalSlot(2) };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x49, 0x4e, (const uint8_t*)buf);
			return buf[0];
		};
		if (state < 0 || state > 0x10)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1:
		case 2: goto Gate2;
		case 3: goto Gate3Entry;
		case 4: goto Gate4Entry;
		case 5: goto Gate5Entry;
		case 6: goto Gate6Entry;
		case 7: goto Gate7Entry;
		case 8: goto Gate8Entry;
		case 9: goto Gate9Entry;
		case 10: goto Gate10Entry;
		case 11: goto Gate11Entry;
		case 12: goto Gate12Entry;
		case 13: goto Gate13Entry;
		case 14: goto Gate14Entry;
		case 15:
		case 16: goto Gate16Entry;
		case 0: break;
		}
		// State 0 body.
		t->AdjustStackSize(4);
		t->CurrentLocalSlot(1) = 0;
		t->SetCurrentStackState(1);
		t->PushToCallStack(&Proc_748840, 0, node, (void*)GlobalScriptsArray[360]);
		return;
	Gate2:
		if (!gate(2))
			return;
		marker(9);
		{
			uint32_t* const staged = (uint32_t*)(uintptr_t)ParamWord(node, 0x30);
			t->CurrentLocalSlot(0) = staged ? (int)staged[0] : 0;
		}
		marker(9);
		{
			uint32_t* const staged = (uint32_t*)(uintptr_t)ParamWord(node, 0x30);
			uint32_t strWord = staged ? staged[1] : 0;
			StringCloneSelf_5145F0(strWord);
			ReleaseStringWord_4778D0(reinterpret_cast<uint32_t&>(t->CurrentLocalSlot(1)));
			t->CurrentLocalSlot(1) = (int)strWord;
		}
		if (t->CurrentLocalSlot(0) != 0)
		{
			Node* const l0Node = (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(0);
			bool hasProp = false;
			{
				int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0x140) };
				if (l0Node && IsRegisteredNode(l0Node) && l0Node->m_ScriptEntity)
					l0Node->HasPropertyId(ga);
				hasProp = ga[0] != 0;
			}
			if (!hasProp)
				goto LabBd10;
			t->CurrentLocalSlot(2) = BlockIdOf(l0Node) - 1;
			if ((uint32_t)t->CurrentLocalSlot(0) == sceneTrigger49())
				goto StringGate;
			{
				const uint32_t result = sceneTrigger49();
				ScriptThread::CurrentScriptNode = node;
				if (result != 0)
				{
					marker(4);
					SetParamWord(node, 0x1c, 0);
					uint32_t buf[1] = { result };
					Helper_745B50(t, buf);
				}
			}
		}
		else
		{
			goto LabBd10;
		}
	Gate3Entry:
		if (!gate(3))
			return;
	BidRecord:
		if (BlockIdOf((Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(0)) == 1)
		{
			if (Node* const cache25C = ParamNode(CacheScriptNode, 0x25c))
			{
				cache25C->_86B4B0(0x25);
				SetParamWord(cache25C, 0xa0, (uint32_t)t->CurrentLocalSlot(0));
			}
		}
		else if (BlockIdOf((Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(0)) == 2)
		{
			if (Node* const cache25C = ParamNode(CacheScriptNode, 0x25c))
			{
				cache25C->_86B4B0(0x24);
				SetParamWord(cache25C, 0x9c, (uint32_t)t->CurrentLocalSlot(0));
			}
		}
		{
			uint32_t buf[2] = { (uint32_t)t->CurrentLocalSlot(2), (uint32_t)t->CurrentLocalSlot(0) };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x4a, 0x4f, (const uint8_t*)buf);
		}
	Gate4Entry:
		if (!gate(4))
			return;
	Trigger4B:
		{
			uint32_t buf[1] = { (uint32_t)(uintptr_t)node };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x4b, 0x50, (const uint8_t*)buf);
		}
	Gate5Entry:
		if (!gate(5))
			return;
	Trigger4C:
		if (Node* const scene = SceneNode(node))
			scene->TriggerScript(0x4c, 0x51, nullptr);
	Gate6Entry:
		if (!gate(6))
			return;
	HelperDA0:
		{
			uint32_t buf[1] = { (uint32_t)t->CurrentLocalSlot(0) };
			ScriptThread::CurrentScriptNode = node;
			Helper_745DA0(t, buf);
		}
	Gate7Entry:
		if (!gate(7))
			return;
	Trigger4D:
		if (Node* const scene = SceneNode(node))
			scene->TriggerScript(0x4d, 0x52, nullptr);
	Gate8Entry:
		if (!gate(8))
			return;
	StringGate:
		//  tSTRING PerformOperation(2) != "" gate (modelled
		//  as a nonempty-string test, Proc_78A7C0 precedent).
		if (t->CurrentLocalSlot(1) != 0 && ((const char*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(1))[0] != '\0')
		{
			fa[0] = 0;
			fa[1] = t->CurrentLocalSlot(1);
			if (Node* const scene = SceneNode(node))
				scene->FindNode_Impl(fa);
			t->CurrentLocalSlot(3) = fa[0];
			if (!gate(9))
				return;
		FoundCheck:
			if (t->CurrentLocalSlot(3) != 0)
			{
				sendBuf[0] = (uint32_t)t->CurrentLocalSlot(3);
				if (ParamWord(ParamNode(CacheScriptNode, 0x258), 0x24) == 0)
				{
					SendScript(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48), -20, sendBuf);
					if (!gate(12))
						return;
				}
				else
				{
					SendScript(ParamNode(ParamNode(ParamNode(CacheScriptNode, 0x258), 0x24), 0x48), -43, sendBuf);
					if (!gate(10))
						return;
				SendMinus9_B:
					sendBuf[0] = 0;
					SendScript(ParamNode(CommonScriptNode, 0x84), -9, sendBuf);
					if (!gate(11))
						return;
				}
			}
		}
	Helper7458C0Label:
		{
			uint32_t sceneWord = (uint32_t)(uintptr_t)SceneNode(node);
			ScriptThread::CurrentScriptNode = node;
			Helper_7458C0(t, &sceneWord);
		}
	Gate13Entry:
		if (!gate(13))
			return;
	LabBd10:
		{
			uint32_t buf[1] = { 0 };
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x46, 0x4b, (const uint8_t*)buf);
		}
	Gate14Entry:
		if (!gate(14))
			return;
	Push7478E0Label:
		t->SetCurrentStackState(0xf);
		t->PushToCallStack(&Proc_7478E0, 0, node, (void*)GlobalScriptsArray[360]);
		return;
	Gate9Entry:
		if (!gate(9))
			return;
		goto FoundCheck;
	Gate10Entry:
		if (!gate(10))
			return;
		goto SendMinus9_B;
	Gate11Entry:
		if (!gate(11))
			return;
		goto Helper7458C0Label;
	Gate12Entry:
		if (!gate(12))
			return;
		goto Helper7458C0Label;
	Gate16Entry:
		if (!gate(16))
			return;
		popTail();
		return;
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
	// 0x74C2A0-0x74C2DF (tail jmp), int3 pad to 0x74C2F0: calls
	// script-local Helper_747FA0(thread, &out) (plaintext, see
	// above: loadscreens/TextBox setup; *out = 1 only on the
	// full-success path). The native lea for &out points at the
	// caller's incoming thread-argument stack slot (dead after
	// the call copies it to esi, master_control State_72C580
	// precedent), so the slot the gate tests still holds the
	// thread pointer word on every helper bail path and 1 on
	// success -- the tested out!=0 therefore passes either way
	// in native, and the seed below mirrors that word exactly.
	// On out!=0: StoreMethodInformation via the 0x48CE10 phase-0
	// wrapper (pushes GlobalScriptsArray[360] @0xA3BDEC,
	// CurrentScriptNode [0xA3B75C], Proc_74BE10 @0x74C2CA,
	// Proc_746410): (Proc_746410, 0, Proc_74BE10,
	// CurrentScriptNode, GlobalScriptsArray[360]) -- this frame
	// is what installs the 74BE10 handler the _48A7E0 dispatch
	// needs for methods 0x53/0x54/0x273/0x274/0x354/0x3B0/
	// 0x403..0x407. DecreaseStateMessageCount (0x48CD50) tail
	// jmp either way.
	static void State_74C2A0(ScriptThread* t, void*)
	{
		Trace("[master_control_load_ctrl] state 0x74C2A0\n");
		// Native @0x74C2A6 saves CurrentScriptNode ([0xA3B75C]) into edi
		// BEFORE the helper call and pushes that saved edi (@0x74C2C9)
		// as the StoreMethodInformation node: Helper_747FA0 sets
		// CurrentScriptNode = CommonScriptNode for its 62E140 call and
		// does not restore it on bail/success exits, so re-reading the
		// global here attached the Proc_74BE10 thread to the common
		// node (its tail then read common params+0xC=0 forever and
		// Proc_74A8F0 was never pushed -- the native-chain stall).
		Node* const savedNode = ScriptThread::CurrentScriptNode;
		uint32_t outWord = (uint32_t)(uintptr_t)t;
		Helper_747FA0(t, &outWord);
		if (t)
		{
			if (outWord != 0)
				t->StoreMethodInformation(&Proc_746410, 0, &Proc_74BE10,
				                          savedNode,
				                          (Scriptbaked*)GlobalScriptsArray[360]);
			t->DecreaseStateMessageCount();
		}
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

	// Native 0x746C40 (method id 0x273, thread Proc_74BE10),
	// 0x746C40-0x747050 (rets at 0x746E28 / 0x74703D / 0x747050),
	// int3 pad to 0x747060; no jump table / state switch and no
	// AdjustStackSize (Proc_74BE10 state 0 ReturnNew'd the six
	// locals: L0/L1/L3 s_blockload, L2 truth, L4/L5 integer;
	// this body uses L0, L3, L4, L5). Purpose: the blockload-list
	// builder -- decide the s_blockload to append to the frame
	// node's params[0xC] list(s_blockload) (Global[83]) from the
	// args node word (*args; mission_ctrl State_790770 sends
	// TriggerGlobalScript(0x273, {missionNode}) to the LoadCtrl
	// node at Cache254 params[0x4C]), duplicate-scan that list,
	// and push {pBlock, sTeleportName} unless already present;
	// when no block resolves, send -5 to Cache254 params[0x60].
	// Census (all callees verified by objdump):
	// HasPropertyId (0x86A130) x3 against Cache ([0xA3B58C])
	// params[0x140]/[0x10C]/[0x110] on the args node;
	// GetScriptEntityPropertyValue (0x86A6A0) /
	// _86BB80 set (0x86BB80) x2 each (props 0x8D5, 0x5B6, each
	// get-then-set of the same stack slot); _86B4B0(0) x5 on
	// CurrentScriptNode ([0xA3B75C], never reassigned here);
	// Folder::GetBlockId (0x87E630) x1; struct Delete
	// (0x87AE10) x4 / ReturnNew (0x87AE70) x2 / Clone (0x87AD80,
	// SecuROM thunk jmp *[0x12AEB20]=0x012F9730 with plaintext
	// continuation @0x87AD96) x2 on L3; ReleaseMemory
	// (0x4778D0) x2 + pool strdup (0x488290) x1 with the ""
	// literal (@0x9B3356) on L0.sTeleportName; StringType::Clone
	// (0x5145F0) x1 self-assign (see StringCloneSelf_5145F0);
	// GetScene (0x88C570) x1 + FindNode_Impl (0x88EB60) x1;
	// send (0x869E60) x1; PerformOperation(9) via Global[83]
	// vtable+0x44 x1; DecreaseStateMessageCount (0x48CD50) x3
	// tails. One saved-stack gate only: [thread+0x3C] after the
	// branch-C pBlock store (@0x746F3B -> Decrease tail).
	// Gates: Cache254 ([Cache params+0x254]) params[0x128]!=0
	// (@0x746C7C) or *args==0 -> Decrease tail, L0 untouched.
	// Entry reset: L0.pBlock=0, ReleaseMemory(L0.sTeleportName),
	// word = "" literal, then pool-strdup of "" (null -> 0).
	// Branch A (has Cache[0x140]): L0.pBlock = *args word;
	// L4=-1, Delete+ReturnNew L3, _86B4B0(0), L4++ (=0); loop
	// over params[0xC] (raw elemSize*index addressing; count by
	// idiv on [type+0x24]): Delete L3, Clone elem -> L3, equal
	// pBlock -> Decrease tail; else _86B4B0(0), L4++, recheck.
	// Branch B (else has Cache[0x10C]): get+set prop 0x8D5 on
	// the args node; ReleaseMemory(L0.sTeleportName),
	// L0.sTeleportName = prop word, String Clone(&word,&word).
	// Branch C (has Cache[0x110], tested in both B outcomes):
	// GetScene, get+set prop 0x5B6, FindNode_Impl(scene,
	// prop-word string) -> L0.pBlock; saved-stack bail; L5=-1,
	// Delete+ReturnNew L3, _86B4B0(0), L5++ (=0); same loop
	// (equal pBlock -> Decrease tail).
	// Post-loop @0x746DC5: L0.pBlock==0 -> tail send;
	// GetBlockId(L0.pBlock)==0 -> Decrease tail; else
	// _86B4B0(0), op9 push of L0 into params[0xC] (native buf
	// {L0 struct word, params[0xC] list word} @0x746DE9 --
	// BlockLoadListPushClone: native op9 deep-clones *buf[0]
	// into *buf[1]'s list, clone+assign order matching the
	// Proc_74A8F0 sites), then the inline park-clear
	// ([thread+0x34] &= 0xFEFFFFFF, [thread+0x30] = -1 =
	// ClearSleepingAndFrameWait) + DecreaseStateMessageCount.
	// Tail send @0x746FF4: send -5 to Cache254 params[0x60]
	// node with {Cache params[0x314], 0.3f (@0x9B74EC bits
	// 0x3E19999A)}, then Decrease tail. Null bases are
	// port-side guards (native dereferences unchecked).
	static void State_746C40(ScriptThread* t, void* args)
	{
		Trace("[master_control_load_ctrl] state 0x746C40\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x128) != 0)
		{
			t->DecreaseStateMessageCount();
			return;
		}
		const uint32_t argWord = ArgWord(args);
		if (argWord == 0)
		{
			t->DecreaseStateMessageCount();
			return;
		}
		Node* const argNode = (Node*)(uintptr_t)argWord;
		const bool argUsable = IsRegisteredNode(argNode) && argNode->m_ScriptEntity;
		auto hasPropId = [&](const uint32_t propIdWord) -> bool {
			if (!argUsable)
				return false;
			int ga[2] = { 0, (int)propIdWord };
			argNode->HasPropertyId(ga);
			return ga[0] != 0;
		};
		auto getSetProp = [&](const uint32_t propId) -> uint32_t {
			uint32_t propWord = 0;
			if (argUsable)
			{
				argNode->GetScriptEntityPropertyValue((const int)propId, (uint8_t*)&propWord);
				P0GateLog("P0746C40 getSetProp id=0x%x afterGet=0x%x asStr='%s'\n", propId, propWord,
				          propWord > 0x1000000 ? (const char*)(uintptr_t)propWord : "(small)");
				argNode->_86BB80(propId, &propWord);
				P0GateLog("P0746C40 getSetProp id=0x%x afterSet=0x%x\n", propId, propWord);
			}
			return propWord;
		};
		auto marker0 = [&]() {
			if (node)
				node->_86B4B0(0);
		};
		// A nested load message can run on the caller's frame. Slot 0 can
		// hold the StartMap folder itself, so keep this request and the
		// duplicate scan local. The queue deep-copies the name on insertion.
		uint32_t block = 0;
		std::string teleportName;
		auto alreadyQueued = [&]() {
			marker0();
			const uint32_t list = ParamWord(node, 0xc);
			const int count = BlockListCount(list);
			for (int i = 0; i < count; ++i)
			{
				uint32_t elem[2] = {};
				BlockListIndexWords(list, i, elem);
				if (elem[0] == block)
					return true;
				marker0();
			}
			return false;
		};

		if (hasPropId(ParamWord(CacheScriptNode, 0x140)))
		{
			block = argWord;
			if (alreadyQueued())
			{
				t->DecreaseStateMessageCount();
				return;
			}
		}
		else
		{
			if (hasPropId(ParamWord(CacheScriptNode, 0x10c)))
			{
				const uint32_t propWord = getSetProp(0x8d5);
				P0GateLog("P0746C40 B: prop8D5 word=%u asStr='%s'\n", propWord,
				          propWord > 0x1000000 ? (const char*)(uintptr_t)propWord : "(small)");
				if (propWord)
					teleportName = (const char*)(uintptr_t)propWord;
			}
			if (hasPropId(ParamWord(CacheScriptNode, 0x110)))
			{
				const uint32_t nameWord = getSetProp(0x5b6);
				P0GateLog("P0746C40 C: prop5B6 word=%u asStr='%s'\n", nameWord,
				          nameWord > 0x1000000 ? (const char*)(uintptr_t)nameWord : "(small)");
				uint32_t foundWord = 0;
				if (Node* const scene = SceneNode(node))
				{
					if (nameWord != 0)
					{
						int fa[2] = { 0, (int)nameWord };
						scene->FindNode_Impl(fa);
						foundWord = (uint32_t)fa[0];
					}
				}
				block = foundWord;
				if (t->HasSavedCallStack())
				{
					t->DecreaseStateMessageCount();
					return;
				}
				if (alreadyQueued())
				{
					t->DecreaseStateMessageCount();
					return;
				}
			}
		}

		if (argNode && argNode->m_Parameters && hasPropId(ParamWord(CacheScriptNode, 0x10c)))
		{
			for (int wi = 0; wi < 48; ++wi)
				if (argNode->m_Parameters[wi])
					P0GateLog("P0746C40 paramscan word[%d] off=0x%x val=0x%x\n", wi, wi * 4, argNode->m_Parameters[wi]);
			// (member offsets are protected in Scriptbaked; paramscan
			// words above are enough to locate the string slots.)
		}
		P0GateLog("P0746C40: block=%u blockId=%d teleportName='%s' hasA140=%d hasA10C=%d hasA110=%d argNode=%s argType=%s cache140=0x%x cache10C=0x%x cache110=0x%x\n",
		          block, block ? BlockIdOf((Node*)(uintptr_t)block) : -1, teleportName.c_str(),
		          hasPropId(ParamWord(CacheScriptNode, 0x140)) ? 1 : 0,
		          hasPropId(ParamWord(CacheScriptNode, 0x10c)) ? 1 : 0,
		          hasPropId(ParamWord(CacheScriptNode, 0x110)) ? 1 : 0,
		          argNode && argNode->GetName() ? argNode->GetName() : "(null)",
		          argNode && argNode->m_ScriptEntity && argNode->m_ScriptEntity->TypeName.m_Str
		              ? argNode->m_ScriptEntity->TypeName.m_Str : "(null)",
		          ParamWord(CacheScriptNode, 0x140), ParamWord(CacheScriptNode, 0x10c),
		          ParamWord(CacheScriptNode, 0x110));
		if (!block)
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x314), 0x3e19999au };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60), -5, buf);
			t->DecreaseStateMessageCount();
			return;
		}
		if (BlockIdOf((Node*)(uintptr_t)block) == 0)
		{
			t->DecreaseStateMessageCount();
			return;
		}
		marker0();
		const uint32_t entry[2] = { block, (uint32_t)(uintptr_t)teleportName.c_str() };
		BlockLoadListPushClone(ParamWord(node, 0xc), entry);
		P0GateLog("P0746C40: QUEUED block=%u teleportName='%s' listCountNow=%d node=%p name=%s listWord=%u\n",
		          block, teleportName.c_str(), BlockListCount(ParamWord(node, 0xc)),
		          (void*)node, node && node->GetName() ? node->GetName() : "(null)",
		          ParamWord(node, 0xc));
		t->ClearSleepingAndFrameWait();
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

	//  Purpose: paired state for method 0x354 (@0x746880, objdump):
	//  appends two s_blockload entries to this node's params+0xC
	//  list (Global[83]) from the Cache params+0x25C node's
	//  params+0xA0 and params+0x9C words, with an owned empty
	//  string for each entry's teleport name, then decreases the
	//  state message count. Native @0x7468AC/@0x746936 reads the
	//  two words, @0x7468C8/@0x746948 frees the previous string
	//  (ReleaseMemory), @0x7468E7/@0x746967 pool-strdups the ""
	//  literal [0x9B3356], and @0x746920/@0x7469A0 perform the
	//  two op9 pushes with journaled marker 0 on CurrentScriptNode.
	//  The port builds the entries as script-local word buffers and
	//  uses BlockLoadListPushClone (deep string clone + op9 + the
	//  repo-only op11 fixup), so no L0 local is mutated directly.
	static void State_746880(ScriptThread* t, void*)
	{
		Trace("[master_control_load_ctrl] state 0x746880\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const cache25C = ParamNode(CacheScriptNode, 0x25c);
		const uint32_t listWord = ParamWord(node, 0xc);
		uint32_t words[2] = { ParamWord(cache25C, 0xa0), PoolStrdup_488290("") };
		if (node)
			node->_86B4B0(0);
		BlockLoadListPushClone(listWord, words);
		ReleaseStringWord_4778D0(words[1]);
		uint32_t words2[2] = { ParamWord(cache25C, 0x9c), PoolStrdup_488290("") };
		if (node)
			node->_86B4B0(0);
		BlockLoadListPushClone(listWord, words2);
		ReleaseStringWord_4778D0(words2[1]);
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

	//  Purpose: paired state for method 0x405 (@0x74C100, objdump):
	//  when Cache params+0x254 params+0x128 is clear, resets the
	//  local s_blockload struct's string to an owned "" and, if
	//  the argument node has the Cache params+0x140 property and
	//  a nonzero folder block id, records it in the struct's
	//  pBlock word; deep-clones that struct over CurrentScriptNode's
	//  params+0x30 struct slot (marker 9) and installs Proc_74B760
	//  as the next frame with GlobalScriptsArray[360]. Tail is
	//  DecreaseStateMessageCount (also taken directly by the
	//  params+0x128 gate). Native callees: ReleaseMemory +
	//  pool strdup @0x488290, HasPropertyId @0x86A130,
	//  GetBlockId @0x87E630, StructType Clone/Delete
	//  @0x87AD80/@0x87AE10, StoreMethodInformation @0x48CE10.
	static void State_74C100(ScriptThread* t, void* args)
	{
		Trace("[master_control_load_ctrl] state 0x74C100\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
		if (ParamWord(cache254, 0x128) != 0)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		if (t)
			t->CurrentLocalSlot(2) = 0;
		uint32_t* const local = t ? (uint32_t*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(1) : nullptr;
		if (local)
		{
			ReleaseStringWord_4778D0(local[1]);
			local[1] = PoolStrdup_488290("");
		}
		Node* const argNode = (Node*)(uintptr_t)ArgWord(args);
		int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0x140) };
		if (argNode && argNode->m_ScriptEntity)
			argNode->HasPropertyId(ga);
		if (ga[0] != 0 && BlockIdOf(argNode) != 0 && local)
			local[0] = (uint32_t)(uintptr_t)argNode;
		uint32_t* const clone = BlockLoadCloneWords(local);
		if (node)
			node->_86B4B0(9);
		if (node && node->m_Parameters)
		{
			int old = (int)node->m_Parameters[0x30 / sizeof(uint32_t)];
			BlockLoadDelete(old);
			node->m_Parameters[0x30 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)clone;
		}
		if (t)
		{
			t->StoreMethodInformation(&Proc_74BE10, 0, &Proc_74B760,
			                          node, (Scriptbaked*)GlobalScriptsArray[360]);
			t->DecreaseStateMessageCount();
		}
	}

	//  Purpose: paired state for method 0x406 (@0x7469C0, objdump):
	//  when Cache params+0x254 params+0x128 is clear and the
	//  argument node is set, sends -51 to the Cache254 params+0x3C
	//  node, stores CurrentScriptNode's params pointer at that
	//  node's params+0x114, then stages two s_blockload entries
	//  on the load node's params+0xC list: the argument node's
	//  name (property-poll 3 / Cache params+0x460 entity list,
	//  marker 0xF8) and an empty string (poll 2 / params+0x464,
	//  marker 0xF9); each entry's pBlock must have a nonzero
	//  GetBlockId. Tail: marker 0x25, params+0xA8 = 1, clear
	//  Sleeping/frame-wait, DecreaseStateMessageCount.
	//  Native @0x746A6F/@0x746A9A takes an owned copy of the
	//  arg node's GetName result; @0x746B41/@0x746B5F resets the
	//  second entry's name to an owned copy of "". The port
	//  builds both word buffers locally and uses
	//  BlockLoadListPushClone (deep string clone + op9 + repo-only
	//  op11 fixup) rather than mutating the native L0 local.
	static void State_7469C0(ScriptThread* t, void* args)
	{
		Trace("[master_control_load_ctrl] state 0x7469C0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
		if (ParamWord(cache254, 0x128) != 0 || ArgWord(args) == 0)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(cache254, 0x3c), -51, nullptr);
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (Node* const markerNode = ParamNode(cache254, 0x3c))
		{
			markerNode->_86B4B0(0x40);
			SetParamWord(markerNode, 0x114, (uint32_t)(uintptr_t)(node ? node->m_Parameters : nullptr));
		}
		Node* const argNode = (Node*)(uintptr_t)ArgWord(args);
		uint32_t nameWord = (uint32_t)(uintptr_t)PoolStrdup_488290(argNode ? argNode->GetName() : nullptr);
		auto stageEntry = [&](const uint32_t propertyId, const uint32_t markerId, const uint32_t listOffset, uint32_t stringWord) {
			uint32_t prop = 0;
			PollEntityProp(argNode, propertyId, prop);
			if ((int32_t)prop == -1)
				return;
			if (cache254)
				cache254->_86B4B0(markerId);
			uint32_t index = 0;
			PollEntityProp(argNode, propertyId, index);
			//  Native multiplies by list(entity) element size
			//  (1 dword) to index the raw list buffer; repo op10
			//  already takes the element index.
			const uint32_t elem = EntityListIndexWord(ParamWord(CacheScriptNode, listOffset), (int)index);
			if (!elem || !BlockIdOf((Node*)(uintptr_t)elem))
				return;
			if (node)
				node->_86B4B0(0);
			uint32_t src[2] = { elem, stringWord };
			BlockLoadListPushClone(ParamWord(node, 0xc), src);
		};
		stageEntry(3, 0xf8, 0x460, nameWord);
		uint32_t emptyWord = (uint32_t)(uintptr_t)PoolStrdup_488290("");
		stageEntry(2, 0xf9, 0x464, emptyWord);
		ReleaseStringWord_4778D0(nameWord);
		ReleaseStringWord_4778D0(emptyWord);
		if (node)
		{
			node->_86B4B0(0x25);
			SetParamWord(node, 0xa8, 1);
		}
		if (t)
		{
			t->ClearSleepingAndFrameWait();
			t->DecreaseStateMessageCount();
		}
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
		//	below in native order). All handlers/bodies are
		//	ported above (incl. Proc_74A8F0/Proc_74B760 via
		//	Helper_745DA0's GOG plaintext walks).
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
