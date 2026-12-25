// master_mission_ctrl script class.
//
// Native ctor 0x790A70 in the unpacked EXE (objdump: the
// "master_mission_ctrl" string at 0x9C73FC is pushed at 0x790A9B
// and Scriptbaked ctor 0x48A530 is called at 0x790AA2 with
// ("master_mission_ctrl" @0x9C73FC, "Node" @0x9BDE64, 0, 1));
// field_60 is stored at 0x790AB8: movl $0x789900,0x60(%esi)). Then
// 43 AddMember calls (0x48AF10; order/defaults verified against
// the ctor push triples and unchanged), 26 AddMethod calls
// (0x48A690; push order per triple is state, thread, id) and 33
// AddLocal calls (0x48A700; push order is type, proc). Local types
// are the DataType* globals the ctor loads:
// [0xA3CEB8]=tINTEGER, [0xA3CEC0]=tNUMBER, [0xA3CEC4]=tTRUTH,
// [0xA3CEB0]=tSTRING, [0xA3CEE0]=tEntity,
// [0xA3BBF8]=GlobalScriptsArray[277] ("s_mission_data"); an
// immediate 0 is passed null (sentry precedent).
//
// Registration shape: 26 methods (ids 0x13B, 0x1A0, 0x206, 0x208
// x4, 0x223, 0x26A, 0x285, 0x2BE, 0x2ED x2, 0x35E, 0x360..0x36A
// with 0x368 x2). Negative sends dispatch by index:
// _48A7E0 maps scriptId -13 to registration index 11
// (-2 - (-13)), i.e. method id 0x2ED / State_790120 under thread
// Proc_78D0E0 -- the send master_control's Proc_72C650 makes to
// the Cache params[0x25C] node. Unique method handlers (11):
// 0x789900 (field_60), 0x789E20, 0x78ED80, 0x788520, 0x790180,
// 0x7886A0, 0x78D0E0, 0x78A7C0, 0x788590, 0x78D3F0, 0x78A540;
// local-only procs (2 more): 0x78A3C0, 0x78B410. AddLocal counts
// per proc (native order below) are preserved exactly.
//
// Ported below: Proc_789900 (field_60), Proc_788520, Proc_788590,
// Proc_789E20 / Proc_78ED80 (the 0x208/0x368 launch resolvers,
// with Helper_78B770), Proc_78A3C0 (Cache314 fade timer),
// State_78CE00 (0x206, with Helper_78BC50), State_7899D0 (0x361),
// State_789C10 (0x362),
// Proc_790180 with Helper_78C2F0 / Helper_788740 (the 0x501050 VM
// thunk modelled as the Lever_Root no-op wake; see VmCall_501050),
// State_78CDA0 (0x13B entry gate) with Helper_78C720,
// Helper_789030 with Helper_62E110, State_789D10 (0x2ED @
// Proc_788520), State_78E930 (0x35E), State_78EAB0 (0x285),
// State_790120 (the -13 target, registration index 11),
// State_7899C0 (0x360, pure Decrease tail), State_789B20 (0x223),
// State_789B70 (0x1A0), State_790A20 (0x26A, the sole native
// install edge for thread Proc_790180), State_78ED50 (0x363),
// State_788670
// (0x364), the four method-0x208 mission-index states
// (State_790010/78FED0/78EBD0/7908E0 via MissionIndexState_208,
// the writers of params+0x5C), State_790730 (0x365),
// State_790770 (0x366),
// State_7907D0 (0x367), State_78FFE0 (0x368a), State_78FE50
// (0x368b), State_78E8B0 (0x369), State_78E900 (0x36A) -- the
// last group being StoreMethodInformation
// (0x48CDF0 phase -1) install states, most passing
// GlobalScriptsArray[194] ([0xA3BAAC]) as the script argument
// (GetGlobalScriptById(116), preserved not nulled). Native code
// dereferences the current node and params unchecked; null
// guards here are port-side. All registered handlers/bodies
// in this file are ported; no stubs remain.
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstring>

class master_mission_ctrl : public Scriptbaked
{
public:
	// P0 diagnostic (TOD_P0_TRACE): mission-cascade milestones.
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
	// s_mission_data local (GlobalScriptsArray[277]; fields in
	// ScriptDatabase.cpp/the builtin-structures order (17 words,
	// corroborated by Helper_78C720's byte offsets): Mission_Valid
	// (truth) word0, Mission(int) 1, Mission_type(int) 2,
	// Award_achived(int) 3, Mission_Entity(Entity) 4,
	// Mission_complete(truth) 5, Mission_open(truth) 6,
	// Mission_name(int) 7, Mission_start_submap(int) 8,
	// Highest_Score(int) 9, Current_Score(int) 10,
	// L_Combo(number) 11, Best_Move_string(string) 12,
	// Best_Move(int) 13, FollowUpMission(int) 14,
	// MissionConditions(list(Entity)) 15, ObjectiveList(list) 16;
	// Size=17 dwords). ReturnNew (0x87AE70) allocates a zeroed
	// buffer and per-field ReturnNew's (null string; empty lists
	// for the two list fields); Delete (0x87AE10) per-field
	// Deletes then frees (the slot itself is not nulled, as
	// native). The repo StructType has no such overrides, so
	// they are modelled here (master_control's WaitingStruct*
	// precedent; ListType::ReturnNew/Delete exist in-repo).
	static uint32_t* MissionDataNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[277];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType && size > 16)
		{
			listType->ReturnNew(&buf[15]);
			listType->ReturnNew(&buf[16]);
		}
		slot = (int)(uintptr_t)buf;
		return buf;
	}
	static void MissionDataDelete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (!buf)
			return;
		DataType* const type = (DataType*)GlobalScriptsArray[277];
		const unsigned int size = type ? type->Size : 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType && size > 16)
		{
			listType->Delete((char*)&buf[15]);
			listType->Delete((char*)&buf[16]);
		}
		if (size > 12 && buf[12])
		{
			delete[] (char*)(uintptr_t)buf[12];
			buf[12] = 0;
		}
		delete[] buf;
	}

	// list(s_mission_data) (GlobalScriptsArray[290]) element read
	// (op10), master_control WaitingListIndex idiom.
	static void MissionListIndexWords(const uint32_t listWord, const int index, uint32_t* out)
	{
		if (!listWord || !out)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[290];
		if (!listType)
			return;
		int idx = index;
		int* pp[3] = { (int*)out, &idx, (int*)&listWord };
		listType->PerformOperation(10, pp);
	}

	// Native 0x488290 pool strdup ((str, 0x2D, allocIndex) cdecl;
	// Helper_78C720 inlines this pattern for the word12 "" reset):
	// AllocatorsList[allocIndex] ([0xA3AFC0]) vtable+8
	// Allocate(len+1, "" @0x9B3356, 0) under the Released gate
	// ([0xA3AFBC]), then a strcpy loop. Script-local model (the
	// master_control_load_ctrl PoolStrdup_488290 precedent):
	// new char[len+1] + strcpy, paired with delete[] in
	// ReleaseStringWord_4778D0 / MissionDataDelete.
	static uint32_t PoolStrdup_488290(const char* src)
	{
		if (!src)
			return 0;
		char* const copy = new char[std::strlen(src) + 1];
		std::strcpy(copy, src);
		return (uint32_t)(uintptr_t)copy;
	}

	// Native 0x4778D0 ReleaseMemory (cdecl (ptr, 0, 0) at the
	// Helper_78C720 Loop-A site @0x78C806 and at the Proc_78D3F0
	// string-replace sites): frees the owned string copy before
	// it is replaced (the slot itself is overwritten by the
	// caller, as native). Model as in load_ctrl.
	static void ReleaseStringWord_4778D0(uint32_t& word)
	{
		if (word)
		{
			delete[] (char*)(uintptr_t)word;
			word = 0;
		}
	}

	// Native 0x5145F0 StringType::Clone (cdecl (dstSlot, srcSlot)
	// pushes -- the self-assign form &word/&word at the Proc_78D3F0
	// sites). Same undecodable SecuROM VM entry as load_ctrl's
	// StringCloneSelf_5145F0: the repo StringType::Clone is a
	// placeholder that cannot be called, so the observable effect
	// is modelled instead -- a non-null word is replaced by its own
	// owned PoolStrdup_488290 copy (the source is often a borrowed
	// property string or an EXE literal, so the struct must own a
	// copy).
	static void StringCloneSelf_5145F0(uint32_t& word)
	{
		if (word)
			word = PoolStrdup_488290((const char*)(uintptr_t)word);
	}

	// list(s_mission_data) (GlobalScriptsArray[290]) ops in repo
	// PerformOperation conventions (5 size, 3 clear, 11 assign)
	// for Helper_78C720's list290 writes, as in load_ctrl's
	// BlockList* helpers. Native writes the list elements
	// in place with raw [[list+4]+4] indexing; the port clones
	// an element with op10, mutates the words, and assigns it
	// back with op11 (repo op11's StructType Delete is the
	// no-op base and its Clone is the shallow CopyValue, so
	// the string/list pointers cloned by op10 are transferred
	// intact and the stack word buffer owns nothing).
	static int MissionListCount(const uint32_t listWord)
	{
		if (!listWord)
			return 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[290];
		if (!listType)
			return 0;
		int count = 0;
		uint32_t word = listWord;
		int* pp[2] = { &count, (int*)&word };
		listType->PerformOperation(5, pp);
		return count;
	}
	static void MissionListClear(const uint32_t listWord)
	{
		if (!listWord)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[290];
		if (!listType)
			return;
		uint32_t word = listWord;
		int* pp[1] = { (int*)&word };
		listType->PerformOperation(3, pp);
	}
	static void MissionListAssignWords(const uint32_t listWord, const int index, const uint32_t* srcWords)
	{
		if (!listWord || !srcWords)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[290];
		if (!listType)
			return;
		uint32_t word = listWord;
		int idx = index;
		int* pp[3] = { &idx, (int*)srcWords, (int*)&word };
		listType->PerformOperation(11, pp);
	}

	// Deep clone of one s_mission_data word buffer, modelling
	// native StructType::Clone @0x87AD80 (entry setup
	// @87AD80-87AD90: eax=[this+0x40]=Size, ecx=*src saved at
	// [esp+8], then jmp *[0x12AEB20]=0x012F9730; plaintext
	// continuation @87AD96 allocates Size*4, stores it into
	// *to, then per-field Clones via field-type vtable+0x10
	// over the field table at [this+0x30]/count [this+0x34],
	// 0x18-byte entries with the dword offset at +0x14 -- see
	// master_control's WaitingStructClone comment): memcpy the
	// 17 words, deep-copy the word12 string (StringType field
	// Clone), and deep-clone the word15/16 list(Entity) fields
	// through the repo ListType::Clone (which is a real deep
	// clone: new ListStorage + per-element Clone; entity
	// elements clone shallow). Adapted from load_ctrl's
	// BlockLoadCloneWords (s_blockload's string field) to this
	// struct's string + two nested-list fields.
	static uint32_t* MissionDataCloneWords(const uint32_t* src)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[277];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		if (src && size)
			std::memcpy(buf, src, size * sizeof(uint32_t));
		if (src && size > 12 && src[12])
			buf[12] = PoolStrdup_488290((const char*)(uintptr_t)src[12]);
		DataType* const entityListType = (DataType*)GlobalScriptsArray[65];
		if (entityListType)
		{
			for (unsigned int field = 15; field <= 16; ++field)
			{
				if (size <= field)
					break;
				if (src && src[field])
					entityListType->Clone((const int*)&src[field], (int*)&buf[field]);
				else
					entityListType->ReturnNew(&buf[field]);
			}
		}
		return buf;
	}

	// Script-local modelling of the native list(s_mission_data)
	// op9 push in Helper_78C720 Loop A (@0x78C8E6; params buf =
	// {p struct word, list290 word}). Native ListType op9
	// appends a deep clone of the pointed-to struct (element
	// StructType::Clone per-field-clones *params[0]). The repo
	// op9 shallow-Clones from the params array itself
	// (DataType::Clone memcpy over Size words -- for this
	// 17-word struct the params array is over-sized to 17
	// slots here so the placeholder copy stays in bounds), so
	// the push is modelled as in load_ctrl's
	// BlockLoadListPushClone: op9-push a placeholder element,
	// then op11-assign the MissionDataCloneWords deep clone
	// into it (the clone buffer array is freed afterwards; the
	// element owns the cloned string and lists). Native
	// Helper_78C720 has no op11 site; the fixup is repo-only.
	static void MissionListPushClone(const uint32_t listWord, const uint32_t* srcWords)
	{
		if (!listWord || !srcWords)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[290];
		if (!listType)
			return;
		uint32_t* const clone = MissionDataCloneWords(srcWords);
		uint32_t word = listWord;
		int* pp[17] = {};
		pp[0] = (int*)(uintptr_t)clone[0];
		pp[1] = (int*)&word;
		listType->PerformOperation(9, pp);
		MissionListAssignWords(listWord, MissionListCount(listWord) - 1, clone);
		delete[] clone;
	}

	// list(entity) (GlobalScriptsArray[65]) ops in repo
	// PerformOperation conventions (3 clear, 9 push, 5 size,
	// 10 index) plus the native direct ListType::Delete
	// (0x8718D0) / Clone (0x8717D0) calls on a list slot --
	// load_ctrl's EntityList* precedents adapted. Repo
	// ListType::Delete frees the ListStorage and nulls the
	// slot (native frees the list object without nulling;
	// every native call site immediately overwrites the slot).
	static void MissionEntityListClear(const uint32_t listWord)
	{
		if (!listWord)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType)
			return;
		uint32_t word = listWord;
		int* pp[1] = { (int*)&word };
		listType->PerformOperation(3, pp);
	}
	static void MissionEntityListPushWord(const uint32_t listWord, const uint32_t valueWord)
	{
		if (!listWord)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType)
			return;
		uint32_t word = listWord;
		int* pp[2] = { (int*)(intptr_t)valueWord, (int*)&word };
		listType->PerformOperation(9, pp);
	}
	static int MissionEntityListCount(const uint32_t listWord)
	{
		if (!listWord)
			return 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType)
			return 0;
		int count = 0;
		uint32_t word = listWord;
		int* pp[2] = { &count, (int*)&word };
		listType->PerformOperation(5, pp);
		return count;
	}
	static uint32_t MissionEntityListIndexWord(const uint32_t listWord, const int index)
	{
		if (!listWord)
			return 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType)
			return 0;
		uint32_t word = listWord;
		uint32_t out = 0;
		int idx = index;
		int* pp[3] = { (int*)&out, &idx, (int*)&word };
		listType->PerformOperation(10, pp);
		return out;
	}
	//  list(entity) op7 (index-of), State_7899D0's ObjectiveList
	//  membership test (native PerformOperation(7) via Global[65]
	//  vtable+0x44 @0x789AB1), repo pp convention as in
	//  load_ctrl's BlockListIndexOf. Purpose: first index of the
	//  value word in the entity list, or -1.
	static int MissionEntityListIndexOf(const uint32_t listWord, const uint32_t valueWord)
	{
		if (!listWord)
			return -1;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType)
			return -1;
		uint32_t word = listWord;
		uint32_t val = valueWord;
		int idx = -1;
		int* pp[3] = { &idx, (int*)&val, (int*)&word };
		listType->PerformOperation(7, pp);
		return idx;
	}
	static void MissionEntityListDeleteWord(uint32_t& word)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
			listType->Delete((char*)&word);
	}
	static void MissionEntityListCloneSelf(uint32_t& word)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
			listType->Clone((const int*)&word, (int*)&word);
	}

	// Native 0x869E80 thunk: m_ScriptEntity->Script ([entity+0x28]
	// via [node+4]) GetEntityPropertyValue(entity, propertyindex,
	// out) (0x489E50) -- script-entity property poll (load_ctrl's
	// PollEntityProp precedent). Out is zeroed first (native
	// passes an uninitialized stack slot; missing properties
	// leave the zero here, as in the other script ports).
	static void PollEntityProp_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		//  Port guard (live-node): callers poll node words read
		//  from not-yet-initialized param slots (their VM setups
		//  are unresolved), which can hold garbage pointers instead
		//  of null (observed SIGSEGV at node=0xbe5d2f1b on the
		//  New Game loader path). TriggerGlobalScript precedent.
		if (node && Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	// Node-returning variants of the native polls used by
	// Helper_788740/Helper_78C2F0: 0x86A6A0
	// GetScriptEntityPropertyValue and 0x869E80 both write a node
	// word that the callers then use as the receiver for
	// TriggerGlobalScript / VM wake / suspend-flag clears.
	static Node* PollPropNode_86A6A0(Node* node, const uint32_t propertyId)
	{
		uint32_t word = 0;
		//  Live-node guard as in PollEntityProp_869E80 above.
		if (node && Node::IsLiveRegisteredNode(node))
			node->GetScriptEntityPropertyValue((int)propertyId, (uint8_t*)&word);
		return (Node*)(uintptr_t)word;
	}
	static Node* PollPropNode_869E80(Node* node, const uint32_t propertyIndex)
	{
		uint32_t word = 0;
		PollEntityProp_869E80(node, propertyIndex, word);
		return (Node*)(uintptr_t)word;
	}

	// VM-thunk wake call @0x501050 -> @13126A0: entry is
	// jmp *[0x12AF840] (slot dword read from the image is
	// 0x013126A0, a .securom VM block); the bytes after the entry
	// @0x501056 (pushf/clc/mov ecx,[0x12AE4B8]; sbb ecx,[0x78A944];
	// mov ecx,[ecx]; popf; jmp 0x653507) are NOT a plaintext
	// continuation of this thunk -- that sled resolves
	// ecx := CacheScriptNode ([0xA3B58C] = [0x12AE4B8] - [0x78A944]
	// dereferenced) and falls into a shuffled TriggerGlobalScript
	// (0x273) fragment, inconsistent with every 0x501050 call
	// site; the @0x13126A0 target itself is a SecuROM dispatcher
	// (push/push/pushf/subl/popf/ret obfuscation), so the body is
	// not statically recoverable (contrast StructType::Clone
	// @87AD80 -> plaintext continuation @87AD96). Semantics from
	// all 36 in-image call sites, and the 10 in
	// Helper_788740/Helper_78C2F0 censused here: ecx is the sole
	// argument (a ScriptThread*), there are no stack args, and
	// the return is discarded at every site -- no control flow
	// depends on it. Identical in shape to Lever_Root's
	// VmCall_13126A0 (same thunk, ecx = child
	// m_ScriptData->m_ScriptThread, no-op stub accepted pending
	// a runtime capture); the same documented no-op wake model
	// is justified here: every site is a fire-and-forget nudge
	// of that node's script thread after a property poll,
	// before independent subsequent logic. What would resolve
	// it: a runtime capture of the thread state before/after
	// (e.g. its sleep/frame-wait/suspend flags) at one site.
	// Purpose: model the native VM wake on the given thread.
	static void VmCall_501050(ScriptThread*)
	{
	}

	// The shared native walk behind every 0x501050 site in the
	// helpers below: sd = [node+0x20] (m_ScriptData); when sd and
	// thr = [sd+4] (m_ScriptThread) are both non-null, call
	// 0x501050 with ecx = thr (setne-tested). Purpose: wake the
	// node's script thread via the VM thunk.
	static void WakeNodeThread501050(Node* node)
	{
		if (node && node->m_ScriptData && node->m_ScriptData->m_ScriptThread)
			VmCall_501050(node->m_ScriptData->m_ScriptThread);
	}

	// The shared native flag clear in the helpers below:
	// [thr+0x34] &= 0xF3FFFFFF on the node's script thread
	// (clears the Suspended/MarkedForSuspend flag bits 26/27;
	// direct-offset write per ScriptThread.h's porting note).
	// Purpose: unsuspend the node's script thread in place.
	static void ClearNodeThreadSuspendFlags(Node* node)
	{
		if (node && node->m_ScriptData && node->m_ScriptData->m_ScriptThread)
		{
			ScriptThread* const thr = node->m_ScriptData->m_ScriptThread;
			*reinterpret_cast<uint32_t*>(reinterpret_cast<char*>(thr) + 0x34) &= 0xF3FFFFFFu;
		}
	}

	// Script-local copy of the native 0x62E140 helper (Lever_Root
	// precedent): bail when target == CurrentScriptNode
	// params[0x84], params[0x88] != 0, or target == 0; else
	// target SetFlags((flags & 0xFFE) | 1). Purpose: disable the
	// target node unless it is the registered child slot.
	// Runs under whatever CurrentScriptNode the caller set
	// (Helper_788740 sets CommonScriptNode first, as native).
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xffe) | 1));
	}

	// Native 0x62E110 helper (0x44F946 thunk body at 0x62E115;
	// (thread, targetSlot)): unless CommonScriptNode params[0x88]
	// is set, clear the target node's Disable bit via
	// SetFlags(flags & 0xFFE). Mirrors master_control_load_ctrl
	// Helper_62E110. Purpose: enable the node whose pointer word
	// sits in *targetSlot (at Helper_789030 entry: the mission
	// node's params[0x98] word).
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || ParamWord(CommonScriptNode, 0x88) != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target || !IsRegisteredNode(target))
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	// Native 0x789900 (field_60; thread handler for methods
	// 0x13B/0x1A0/0x206/0x223/0x2BE/0x360/0x361, AddLocal x5:
	// local0 s_mission_data, locals1-4 tINTEGER),
	// 0x789900-0x7899B2 ret, int3 pad to 0x7899C0; cmp/dec chain
	// on [thread+0x40]+8 state. state 0: AdjustStackSize(5),
	// ReturnNew the local0 s_mission_data struct via Global[277]
	// (0x87AE70), park. states 1/2: gate index 2 (0x48E8F0); -1 ->
	// pop tail, 1 -> return, else park. Pop tail @0x789941:
	// StructType::Delete on &local0 (0x87AE10), StackSize -= 5,
	// PopFromCallstack tail jmp. Park @0x789981: state=1, flags
	// clear/set, deadline -1 (master_control Proc_72BCE0 shape).
	static void Proc_789900(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x789900\n");
		const int state = t->CurrentStackState();
		if (state == 0)
		{
			t->AdjustStackSize(5);
			MissionDataNew(t->CurrentLocalSlot(0));
		}
		else if (state == 1 || state == 2)
		{
			if (t->HasSavedCallStack())
			{
				const int result = t->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					MissionDataDelete(t->CurrentLocalSlot(0));
					for (int i = 0; i < 5; ++i)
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
			MissionDataDelete(t->CurrentLocalSlot(0));
			for (int i = 0; i < 5; ++i)
				t->DecrementStackSize();
			t->PopFromCallstack();
			return;
		}
		t->SetCurrentStackState(1);
		t->MarkSleepingNoFrameWait();
	}

	// Native 0x788520 (thread handler for methods 0x208c/0x26A/
	// 0x2EDb/0x362, AddLocal x1 null type), 0x788520-0x788580 ret,
	// int3 pad to 0x788584 (pop tail jmp). cmp/dec chain: state 0
	// -> park directly; state 1 -> gate 2 (-1 pop, 1 return,
	// else park); any other state -> pop tail (PopFromCallstack
	// jmp 0x48E470). Park @0x788550: state=1, clear
	// SleepRealTime/set Sleeping, deadline -1 at [thread+0x2C].
	// No AdjustStackSize despite the null-typed local.
	static void Proc_788520(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x788520\n");
		const int state = t->CurrentStackState();
		if (state == 1)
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

	// Native 0x788590 (thread handler for methods 0x363/0x364,
	// AddLocal x1 null type), 0x788590-0x788648 ret, jump table
	// @0x788654 states 0..3 -> 7885B1, 7885F7, 788614 x2 (read
	// from the table dwords); int3 pad to 0x788670.
	// state 0 @7885B1: frame node _86B4B0(0x19), params[0x70]=1;
	// Cache params[0x264] node _86B4B0(0x12), its params[0x50]=5;
	// send -13 (0x869E60) to Cache params[0x254] node; fall
	// through to gate 1 @7885F7. states 1/2/3 enter at gate
	// 1/3/3. Sleep tail @78862E: state=2,
	// SetSleepTime(-1.0f,false). Pop tail @788649
	// (PopFromCallstack jmp). Plain ret @788611 (gate result 1).
	static void Proc_788590(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x788590\n");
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
		if (state < 0 || state > 3)
		{
			t->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			if (node)
			{
				node->_86B4B0(0x19);
				SetParamWord(node, 0x70, 1);
			}
			if (Node* const cache264 = ParamNode(CacheScriptNode, 0x264))
			{
				cache264->_86B4B0(0x12);
				SetParamWord(cache264, 0x50, 5);
			}
			SendScript(ParamNode(CacheScriptNode, 0x254), -13, nullptr);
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
		t->SetSleepTime(-1.0f, false);
	}

	// Native 0x789E20 (thread handler for methods
	// 0x208a/0x368a; AddLocal x2: tEntity, tTRUTH),
	// 0x789E20-0x78A397 ret, jump table states 0..7 (states
	// 6/7 share the sleep-tail gate 7). Purpose: resolve the
	// mission to launch from params[0x40]/[0x68] and stamp
	// its name strings into params[0x30]/[0x34]. State 0:
	// Adjust(2); local0 = Cache254 params[0x2C] node's
	// params[0x168] word; when nonzero, AddScriptProperty
	// (0x869EA0, prop 0x20={1}) on it and send -7 (null args)
	// to the Cache254 node, then gate 1 (TriggerGlobalScript
	// 0x21D on local0) and gate 2; a zero local0 jumps
	// straight to the gate-2 tail. Gate-2 tail: when
	// params[0x38] == 0xC, marker(0x2E) on the Cache258 node
	// and its params[0xFC] = 0; TriggerGlobalScript(0x345)
	// on Cache264 params[0x14]. Gate 3: marker(0xC),
	// params[0x3C] = params[0x38]; marker(3) on Cache258 and
	// its params[0x20] = 0; poll prop 1 (0x869E80) on
	// Cache264 params[0x10], TriggerGlobalScript(0x22D) on
	// the poll result. Gate 4: params[0x40] == -1 walks
	// params[0x68]: marker(0x14), params[0x5C] = params[0x68],
	// marker(0x11), params[0x50] = 0, then for i in
	// 0..params[0x68] stamp elem[i].word5 (Mission_complete)
	// = 1 (marker(4) before, marker(0x11) after the store).
	// Otherwise follow FollowUpMission word14 links from
	// params[0x40]: local1 (truth) tracks validity -- loop
	// top exits to the name tail when local1 != 0; each step
	// marker(4), reads word14, marker(4)+marker(0x14),
	// params[0x5C] = word14, marker(4), and when the new
	// elem's word0 (Mission_Valid) == 0 stamps its word5 = 1
	// (marker(4) first) leaving local1 = 0, else local1 = 1.
	// A -1 word14 breaks to: params[0x88] == 1 ->
	// marker(0x14), params[0x5C] = 0x50 and loop again; else
	// StoreMethodInformation via 0x48CDF0 (789E20, 0, node,
	// 0) -- a null next proc in port terms -- then gate 5
	// loop-backs to the loop top (state 5 enters at gate 5).
	// Name tail: params[0x88] == 1 -> marker(0x14),
	// params[0x5C] = 0x50; marker(4); poll prop 7 on the
	// current mission's Mission_Entity (word4); marker(7)
	// on it; owned strdup (0x488290) or 0; marker(9);
	// ReleaseMemory + params[0x30] = that string; marker(4);
	// poll prop 9; marker(9) on the entity; strdup-or-0;
	// marker(10); ReleaseMemory + params[0x34] = string;
	// sleep tail (state=6, SetSleepTime(-1,false) shape:
	// flags & 0xFDFFFFFF | 0x1000000, deadline -1). States
	// 6/7 enter at gate 7 into the sleep tail. Pop tail:
	// StackSize -= 2, PopFromCallstack. List290 reads/writes
	// go through MissionListIndexWords/AssignWords (raw
	// struct-pointer words in native).
	static void Proc_789E20(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x789E20\n");
		if (!t)
			return;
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
		auto sleepTail = [&]() {
			t->SetCurrentStackState(6);
			t->SetSleepTime(-1.0f, false);
		};
		auto elemWord = [&](const uint32_t index, const int wordIndex) -> uint32_t {
			uint32_t elem[17] = {};
			MissionListIndexWords(ParamWord(node, 0x1c), (int)index, elem);
			return elem[wordIndex];
		};
		auto assignWord = [&](const uint32_t index, const int wordIndex, const uint32_t value) {
			uint32_t elem[17] = {};
			MissionListIndexWords(ParamWord(node, 0x1c), (int)index, elem);
			elem[wordIndex] = value;
			MissionListAssignWords(ParamWord(node, 0x1c), (int)index, elem);
		};
		if (state < 0 || state > 7)
		{
			popTail();
			return;
		}
		if (state == 5)
			goto Gate5;
		if (state >= 6)
			goto Gate7;
		if (state == 4)
			goto Gate4;
		if (state == 3)
			goto Gate3;
		if (state == 2)
			goto Gate2;
		if (state == 1)
			goto Gate1;
		// State 0 body.
		t->AdjustStackSize(2);
		t->CurrentLocalSlot(0) = (int)ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c), 0x168);
		if (t->CurrentLocalSlot(0) != 0)
		{
			uint32_t one = 1;
			if (Node* const local0Node = ParamNode(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c), 0x168))
				local0Node->AddScriptProperty(0x20, &one);
			SendScript(ParamNode(CacheScriptNode, 0x254), -7, nullptr);
		}
		else
		{
			goto Gate2Body;
		}
	Gate1:
		if (!gate(1))
			return;
		if (Node* const local0Node = (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(0))
			if (IsRegisteredNode(local0Node))
				local0Node->TriggerGlobalScript(0x21d, nullptr);
	Gate2:
		if (!gate(2))
			return;
	Gate2Body:
		if (ParamWord(node, 0x38) == 0xc)
		{
			Node* const cache258 = ParamNode(CacheScriptNode, 0x258);
			if (cache258)
				cache258->_86B4B0(0x2e);
			SetParamWord(cache258, 0xfc, 0);
		}
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x14))
			target->TriggerGlobalScript(0x345, nullptr);
	Gate3:
		if (!gate(3))
			return;
		if (node)
			node->_86B4B0(0xc);
		SetParamWord(node, 0x3c, ParamWord(node, 0x38));
		if (Node* const cache258 = ParamNode(CacheScriptNode, 0x258))
		{
			cache258->_86B4B0(3);
			SetParamWord(cache258, 0x20, 0);
		}
		{
			uint32_t pollWord = 0;
			PollEntityProp_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 1, pollWord);
			if (Node* const pollNode = (Node*)(uintptr_t)pollWord)
				if (IsRegisteredNode(pollNode))
					pollNode->TriggerGlobalScript(0x22d, nullptr);
		}
	Gate4:
		if (!gate(4))
			return;
		if ((int32_t)ParamWord(node, 0x40) == -1)
		{
			if (node)
				node->_86B4B0(0x14);
			SetParamWord(node, 0x5c, ParamWord(node, 0x68));
			if (node)
				node->_86B4B0(0x11);
			SetParamWord(node, 0x50, 0);
			if ((int32_t)ParamWord(node, 0x68) > -1)
			{
				do
				{
					if (node)
						node->_86B4B0(4);
					assignWord(ParamWord(node, 0x50), 5, 1); //  Mission_complete
					if (node)
						node->_86B4B0(0x11);
					SetParamWord(node, 0x50, ParamWord(node, 0x50) + 1);
				} while ((int32_t)ParamWord(node, 0x50) <= (int32_t)ParamWord(node, 0x68));
			}
			goto NameTail;
		}
		t->CurrentLocalSlot(1) = 0;
		if (node)
			node->_86B4B0(0x14);
		SetParamWord(node, 0x5c, ParamWord(node, 0x40));
	LoopTop:
		if (t->CurrentLocalSlot(1) != 0)
			goto NameTail;
		if (node)
			node->_86B4B0(4);
		if ((int32_t)elemWord(ParamWord(node, 0x5c), 14) == -1) //  FollowUpMission
			goto BreakFollow;
		if (node)
			node->_86B4B0(4);
		if (node)
			node->_86B4B0(0x14);
		SetParamWord(node, 0x5c, elemWord(ParamWord(node, 0x5c), 14));
		if (node)
			node->_86B4B0(4);
		if (elemWord(ParamWord(node, 0x5c), 0) == 0) //  Mission_Valid
		{
			if (node)
				node->_86B4B0(4);
			assignWord(ParamWord(node, 0x5c), 5, 1); //  Mission_complete
			t->CurrentLocalSlot(1) = 0;
		}
		else
		{
			t->CurrentLocalSlot(1) = 1;
		}
		goto LoopTop;
	BreakFollow:
		if (ParamWord(node, 0x88) == 1)
		{
			if (node)
				node->_86B4B0(0x14);
			SetParamWord(node, 0x5c, 0x50);
			goto LoopTop;
		}
		t->StoreMethodInformation(&Proc_789E20, -1, nullptr, node, nullptr);
	Gate5:
		if (!gate(5))
			return;
		goto LoopTop;
	NameTail:
		if (ParamWord(node, 0x88) == 1)
		{
			if (node)
				node->_86B4B0(0x14);
			SetParamWord(node, 0x5c, 0x50);
		}
		if (node)
			node->_86B4B0(4);
		{
			Node* const entityNode = (Node*)(uintptr_t)elemWord(ParamWord(node, 0x5c), 4);
			uint32_t slot = 0;
			PollEntityProp_869E80(entityNode, 7, slot);
			if (entityNode && IsRegisteredNode(entityNode))
				entityNode->_86B4B0(7);
			slot = slot ? PoolStrdup_488290((const char*)(uintptr_t)slot) : 0;
			if (node)
				node->_86B4B0(9);
			{
				uint32_t oldWord = ParamWord(node, 0x30);
				ReleaseStringWord_4778D0(oldWord);
			}
			SetParamWord(node, 0x30, slot);
			if (node)
				node->_86B4B0(4);
			slot = 0;
			PollEntityProp_869E80(entityNode, 9, slot);
			if (entityNode && IsRegisteredNode(entityNode))
				entityNode->_86B4B0(9);
			slot = slot ? PoolStrdup_488290((const char*)(uintptr_t)slot) : 0;
			if (node)
				node->_86B4B0(10);
			{
				uint32_t oldWord = ParamWord(node, 0x34);
				ReleaseStringWord_4778D0(oldWord);
			}
			SetParamWord(node, 0x34, slot);
		}
		sleepTail();
		return;
	Gate7:
		if (!gate(7))
			return;
		sleepTail();
	}


	//  Native 0x78BF60-0x78C2EC (helper called from Proc_78D3F0
	//  state 1 @0x78D4AD with (thread, &index), also used by
	//  Proc_78ED80). Purpose: refresh one s_mission_data entry of
	//  CurrentScriptNode params+0x1C list290 at the given index.
	//  Sequence (objdump): Current_Score (word 10) = params+0x4C;
	//  if not (Highest_Score (word 9) > params+0x4C): Highest_Score
	//  = params+0x4C, marker(4), Award_achived (word 3) = 2, then
	//  marker(0xF4)+poll 0xF on the index's Cache params+0x450
	//  entity: if Highest_Score < poll marker(4)+award=5 else
	//  marker(0xF4)+poll 0x13: < poll -> marker(0xF4)+poll 0x16
	//  (< poll -> continue, else marker(4)+award=3) else
	//  marker(4)+award=4. Then marker(4); if not (params+0x20
	//  float < L_Combo (word 11)): marker(4), L_Combo =
	//  params+0x20, marker(4), release Best_Move_string (word 12),
	//  = "", marker(4), Best_Move (word 13) = params+0x24.
	//  Tail: marker(7), params+0x28 = 0, marker(8), params+0x2C = 0.
	//  The params+0x48 <= 0 early path goes straight to the tail.
	//  Reads/writes use the MissionList* op10/op11 helpers so the
	//  element is updated in place, as native's raw pointer writes.
	static void Helper_78BF60(ScriptThread*, uint32_t* indexWord)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !indexWord)
			return;
		const int index = (int)*indexWord;
		const uint32_t listWord = ParamWord(node, 0x1c);
		auto marker = [&](const uint32_t mark) { node->_86B4B0(mark); };
		auto tail = [&]() {
			marker(7);
			SetParamWord(node, 0x28, 0);
			marker(8);
			SetParamWord(node, 0x2c, 0);
		};
		if ((int32_t)ParamWord(node, 0x48) <= 0 ||
		    !listWord || index < 0 || index >= MissionListCount(listWord))
		{
			tail();
			return;
		}
		uint32_t elem[17] = {};
		MissionListIndexWords(listWord, index, elem);
		const uint32_t score = ParamWord(node, 0x4c);
		elem[10] = score; //  Current_Score
		if ((int32_t)elem[9] <= (int32_t)score)
		{
			elem[9] = score; //  Highest_Score
			elem[3] = 2;     //  Award_achived
			marker(4);
			const uint32_t entity =
			    MissionEntityListIndexWord(ParamWord(CacheScriptNode, 0x450), index);
			uint32_t poll = 0;
			marker(0xf4);
			PollEntityProp_869E80((Node*)(uintptr_t)entity, 0xf, poll);
			if ((int32_t)score < (int32_t)poll)
			{
				marker(0xf4);
				PollEntityProp_869E80((Node*)(uintptr_t)entity, 0x13, poll);
				if ((int32_t)score < (int32_t)poll)
				{
					marker(0xf4);
					PollEntityProp_869E80((Node*)(uintptr_t)entity, 0x16, poll);
					if ((int32_t)score < (int32_t)poll)
						goto comboSection;
					marker(4);
					elem[3] = 3;
				}
				else
				{
					marker(4);
					elem[3] = 4;
				}
			}
			else
			{
				marker(4);
				elem[3] = 5;
			}
		}
	comboSection:
		{
			marker(4);
			const float combo = *reinterpret_cast<const float*>(&node->m_Parameters[0x20 / 4]);
			const float listed = *reinterpret_cast<const float*>(&elem[11]);
			if (!(combo < listed))
			{
				marker(4);
				elem[11] = node->m_Parameters[0x20 / 4];
				marker(4);
				ReleaseStringWord_4778D0(elem[12]);
				elem[12] = PoolStrdup_488290("");
				marker(4);
				elem[13] = ParamWord(node, 0x24);
			}
			MissionListAssignWords(listWord, index, elem);
		}
		tail();
	}

	// Native 0x78B770-0x78BC41 ret, int3 pad to 0x78BC50
	// (helper called only from Proc_78ED80 after its word2==2
	// block, with CurrentScriptNode = the mission node;
	// REA/Ghidra pseudocode + objdump). Purpose: recompute
	// Mission_open (word6) for every entry of the params[0x1C]
	// list290: marker(0x11), params[0x50]=0, marker(4); for
	// i in 0..count-1 (count re-read per iteration): marker(4);
	// when elem[i].word4 (Mission_Entity) != 0: marker(4);
	// ok = (elem[i].word5 == 0) -- a complete mission is not
	// re-opened; when ok, marker(4) and: word2==0 missions
	// either scan their MissionConditions (word15 list) when
	// params[0x58]==1, or (otherwise) poll prop 0x1D on the
	// entity -- poll==0 with i!=0 walks back to the previous
	// word2==0 entry j and ok requires elem[j].word5==1;
	// word2!=0 missions scan conditions directly. The scan
	// (shared body, counters local8/local_c in native): entry
	// counter=-1, marker(4), counter++ (=0); while counter <
	// conditions count: element = conditions[counter];
	// marker(4); poll prop 0xB43 on the element (mission
	// index), poll prop 1 on it; when
	// elem[poll].word3 (Award_achived) < poll1 the scan fails
	// (ok=0); else marker(4), counter++. Open test: ok ->
	// marker(4); elem[i].word0 (Mission_Valid)==1 ->
	// marker(4), elem[i].word6 = 1; otherwise marker(4),
	// elem[i].word6 = 0. Loop tail: marker(0x11), i++,
	// marker(4). The native s_mission_data ReturnNew/Delete
	// temp (0x87AE70/0x87AE10 on &buf) holds only scratch
	// words here and is modelled with plain locals. List290
	// reads/writes go through MissionListIndexWords/
	// AssignWords; conditions through MissionEntityList*.
	static void Helper_78B770(ScriptThread* t)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		auto marker = [&](const uint32_t mark) { node->_86B4B0(mark); };
		auto elemWord = [&](const uint32_t index, const int wordIndex) -> uint32_t {
			uint32_t elem[17] = {};
			MissionListIndexWords(ParamWord(node, 0x1c), (int)index, elem);
			return elem[wordIndex];
		};
		auto assignWord = [&](const uint32_t index, const int wordIndex, const uint32_t value) {
			uint32_t elem[17] = {};
			MissionListIndexWords(ParamWord(node, 0x1c), (int)index, elem);
			elem[wordIndex] = value;
			MissionListAssignWords(ParamWord(node, 0x1c), (int)index, elem);
		};
		auto scanConditions = [&]() -> bool {
			int counter = -1;
			marker(4);
			++counter;
			while (counter < (int)MissionEntityListCount(elemWord(ParamWord(node, 0x50), 15)))
			{
				Node* const elemNode = (Node*)(uintptr_t)MissionEntityListIndexWord(elemWord(ParamWord(node, 0x50), 15), counter);
				marker(4);
				uint32_t pollB43 = 0;
				if (elemNode && IsRegisteredNode(elemNode) && elemNode->m_ScriptEntity)
					elemNode->GetScriptEntityPropertyValue(0xb43, (uint8_t*)&pollB43);
				uint32_t poll1 = 0;
				PollEntityProp_869E80(elemNode, 1, poll1);
				if ((int32_t)elemWord(pollB43, 3) < (int32_t)poll1)
					return false;
				marker(4);
				++counter;
			}
			return true;
		};
		marker(0x11);
		SetParamWord(node, 0x50, 0);
		marker(4);
		if ((int32_t)ParamWord(node, 0x50) <= MissionListCount(ParamWord(node, 0x1c)) - 1)
		{
			do
			{
				marker(4);
				if (elemWord(ParamWord(node, 0x50), 4) != 0)
				{
					marker(4);
					bool ok = elemWord(ParamWord(node, 0x50), 5) == 0; //  Mission_complete
					bool opened = false;
					if (ok)
					{
						marker(4);
						if (elemWord(ParamWord(node, 0x50), 2) == 0) //  Mission_type
						{
							if (ParamWord(node, 0x58) == 1)
							{
								ok = scanConditions();
							}
							else
							{
								marker(4);
								uint32_t poll1D = 0;
								PollEntityProp_869E80((Node*)(uintptr_t)elemWord(ParamWord(node, 0x50), 4), 0x1d, poll1D);
								if (poll1D == 0 && ParamWord(node, 0x50) != 0)
								{
									int j = (int)ParamWord(node, 0x50) - 1;
									marker(4);
									uint32_t typeWord = elemWord((uint32_t)j, 2);
									while (typeWord != 0)
									{
										--j;
										marker(4);
										if (j < 0)
											break;
										typeWord = elemWord((uint32_t)j, 2);
									}
									marker(4);
									ok = elemWord((uint32_t)j, 5) == 1;
								}
								else
								{
									ok = false;
								}
							}
						}
						else
						{
							ok = scanConditions();
						}
					}
					if (ok)
					{
						marker(4);
						if (elemWord(ParamWord(node, 0x50), 0) == 1) //  Mission_Valid
						{
							marker(4);
							assignWord(ParamWord(node, 0x50), 6, 1); //  Mission_open
							opened = true;
						}
					}
					if (!opened)
					{
						marker(4);
						assignWord(ParamWord(node, 0x50), 6, 0); //  Mission_open
					}
				}
				marker(0x11);
				SetParamWord(node, 0x50, ParamWord(node, 0x50) + 1);
				marker(4);
			} while ((int32_t)ParamWord(node, 0x50) <= MissionListCount(ParamWord(node, 0x1c)) - 1);
		}
	}

	// Native 0x78ED80 (thread handler for methods
	// 0x208b/0x368b; AddLocal x5: tEntity, tSTRING, tINTEGER,
	// tTRUTH, tEntity), 0x78ED80-0x78F02C + 0x78F030-0x78FDFC,
	// jump table @0x78FE00 states 0..16 -> 78EDB3, 78EE45,
	// 78EE85, 78EF14, 78F21B, pop, pop, 78F2A6, 78F5CA,
	// 78F7AD, 78F8B5, 78F690, 78FC63, 78FCC6, 78FD72,
	// 78FD9E, 78FD9E. Purpose: the type-aware mission launch
	// resolver. State 0: Adjust(5); local1 (string) = 0;
	// local0 = Cache254 params[0x2C] node's params[0x168]
	// word; when nonzero AddScriptProperty(0x20,{1}) on it
	// and send -7 to Cache254, gate 1 triggers 0x21D on
	// local0; zero local0 jumps to the gate-2 body. Gates
	// 2/3/4 mirror Proc_789E20 (0x2E/0xFC stamp on Cache258
	// for params[0x38]==0xC, Trigger 0x345 on Cache264
	// params[0x14]; params[0x3C]=params[0x38] stamping prior
	// word2==0 missions complete, then the FollowUp walk
	// stamping word5 on invalid successors, Helper_78BF60
	// on params[0x3C]; Cache258 marker(3)+params[0x20]=0,
	// poll 1 on Cache264 params[0x10], Trigger 0x22D).
	// Gate 7 branches on elem[params[0x3C]].word2
	// (Mission_type): ==1 polls prop 0x1B on its entity --
	// when 0 and params[0x88]==0, marker(0x15), params[0x60]
	// ++, local2 (int) = FollowUp of params[0x40] (or of
	// elem[0] when params[0x40]==-1), clamped >= 0, then
	// follows word14 while word2 != 0 (word14==-1 peeks
	// elem[word14].word2, modelled invalid-index -> break);
	// word14==-1 at the end stamps params[0x58]=1
	// (marker(0x13)), else poll 0x1D on elem[local2] entity:
	// params[0x60] < poll -> marker(0x13), params[0x58]=0;
	// otherwise marker(0x13), params[0x58]=1 and when the
	// Cache2B0 node's params[0x1F8] != 0: marker(0x76) on
	// it, clear it, send -4 {node,0x17,3.0f} to Cache254
	// params[0x50], gate 8. Then (params[0x88]==0) the
	// Proc_789E20-style resolution: params[0x40]==-1 stamps
	// 0..params[0x68] complete; else follow word14 from
	// params[0x40] with local3 (truth) validity (Store
	// null-next + gate 9 loop-back on -1). word2==0 missions
	// follow word14 from params[0x3C] (params[0x3C]==0x1C
	// sets params[0x88]=1 via marker(0x1F) and params[0x5C]
	// =0x50 with local3=1; Store + gate 10 otherwise);
	// other types Store null-next + gate 11. Tail:
	// params[0x88]==1 -> marker(0x14), params[0x5C]=0x50;
	// marker(4), poll 7 / marker(7) on the entity,
	// strdup-or-0 into params[0x30] (marker(9)); params[0x3C]
	// ==0x46 uses the "Teleport_After_Tutorial" literal
	// (StringCloneSelf), else poll 9 / marker(9) on the
	// entity (marker(4) first) with StringCloneSelf; both
	// marker(10) + Release + params[0x34]. marker(4): when
	// elem[params[0x5C]].word2==2, poll 0x2D on Cache264
	// params[0x30]; poll==1 && params[0x8C]==0 stamps
	// word5=1/word3=5 on valid missions before
	// params[0x3C]; Helper_78B770; gate 12. elem word2==0 ->
	// Store(78ED80,-1,78D0E0,node,Global[194]) + gate 13.
	// elem word2==2: marker(4), poll 0x17; poll==1 or
	// params[0x5C]==0x50 -> same Store + gate 14. Sleep tail
	// (state=0xF, SetSleepTime(-1,false)); states 15/16 gate
	// 16 into it. Pop tail: ReleaseMemory(local1),
	// StackSize -= 5, PopFromCallstack. Mid-loop gate entries
	// (8/9/10/12/13/14) are bottom labels jumping back to
	// their continuation points, as in Proc_747090.
	static void Proc_78ED80(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x78ED80\n");
		if (!t)
			return;
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		uint32_t slotWord = 0;
		uint32_t pollWord = 0;
		uint32_t typeVar = 0;
		auto popTail = [&]() {
			uint32_t stringWord = (uint32_t)t->CurrentLocalSlot(1);
			ReleaseStringWord_4778D0(stringWord);
			for (int i = 0; i < 5; ++i)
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
			t->SetCurrentStackState(0xf);
			t->SetSleepTime(-1.0f, false);
		};
		auto elemWord = [&](const uint32_t index, const int wordIndex) -> uint32_t {
			uint32_t elem[17] = {};
			MissionListIndexWords(ParamWord(node, 0x1c), (int)index, elem);
			return elem[wordIndex];
		};
		auto assignWord = [&](const uint32_t index, const int wordIndex, const uint32_t value) {
			uint32_t elem[17] = {};
			MissionListIndexWords(ParamWord(node, 0x1c), (int)index, elem);
			elem[wordIndex] = value;
			MissionListAssignWords(ParamWord(node, 0x1c), (int)index, elem);
		};
		auto marker = [&](const uint32_t mark) {
			if (node)
				node->_86B4B0(mark);
		};
		if (state < 0 || state > 16)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3: goto Gate3;
		case 4: goto Gate4;
		case 5:
		case 6:
			popTail();
			return;
		case 7: goto Gate7;
		case 8: goto Gate8Entry;
		case 9: goto Gate9Entry;
		case 10: goto Gate10Entry;
		case 11: goto Gate11;
		case 12: goto Gate12Entry;
		case 13: goto Gate13Entry;
		case 14: goto Gate14Entry;
		case 15:
		case 16: goto Gate16;
		case 0: break;
		}
		// State 0 body.
		t->AdjustStackSize(5);
		t->CurrentLocalSlot(1) = 0;
		t->CurrentLocalSlot(0) = (int)ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c), 0x168);
		if (t->CurrentLocalSlot(0) != 0)
		{
			uint32_t one = 1;
			if (Node* const local0Node = ParamNode(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c), 0x168))
				local0Node->AddScriptProperty(0x20, &one);
			SendScript(ParamNode(CacheScriptNode, 0x254), -7, nullptr);
		}
		else
		{
			goto Gate2Body;
		}
	Gate1:
		if (!gate(1))
			return;
		if (Node* const local0Node = (Node*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(0))
			if (IsRegisteredNode(local0Node))
				local0Node->TriggerGlobalScript(0x21d, nullptr);
	Gate2:
		if (!gate(2))
			return;
	Gate2Body:
		if (ParamWord(node, 0x38) == 0xc)
		{
			Node* const cache258 = ParamNode(CacheScriptNode, 0x258);
			if (cache258)
				cache258->_86B4B0(0x2e);
			SetParamWord(cache258, 0xfc, 0);
		}
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x14))
			target->TriggerGlobalScript(0x345, nullptr);
	Gate3:
		if (!gate(3))
			return;
		marker(0xc);
		SetParamWord(node, 0x3c, ParamWord(node, 0x38));
		marker(4);
		if (elemWord(ParamWord(node, 0x3c), 2) == 0)
		{
			marker(0x11);
			SetParamWord(node, 0x50, 0);
			if ((int32_t)ParamWord(node, 0x3c) > -1)
			{
				do
				{
					marker(4);
					if (elemWord(ParamWord(node, 0x50), 2) == 0)
					{
						marker(4);
						assignWord(ParamWord(node, 0x50), 5, 1); //  Mission_complete
					}
					marker(0x11);
					SetParamWord(node, 0x50, ParamWord(node, 0x50) + 1);
				} while ((int32_t)ParamWord(node, 0x50) <= (int32_t)ParamWord(node, 0x3c));
			}
		}
		marker(0x11);
		SetParamWord(node, 0x50, ParamWord(node, 0x3c));
		marker(4);
		if ((int32_t)ParamWord(node, 0x50) < MissionListCount(ParamWord(node, 0x1c)))
		{
			do
			{
				marker(4);
				bool badType = false;
				if (elemWord(ParamWord(node, 0x50), 2) != 0)
				{
					marker(4);
					badType = elemWord(ParamWord(node, 0x50), 2) != 2;
				}
				if (badType)
					break;
				marker(4);
				if ((int32_t)elemWord(ParamWord(node, 0x50), 14) == -1)
					break;
				marker(4);
				marker(4);
				if (elemWord(elemWord(ParamWord(node, 0x50), 14), 2) == 0)
				{
					marker(4);
					marker(4);
					if (elemWord(elemWord(ParamWord(node, 0x50), 14), 0) != 0)
						break;
					marker(4);
					marker(4);
					assignWord(elemWord(ParamWord(node, 0x50), 14), 5, 1); //  Mission_complete
					marker(4);
					marker(0x11);
					SetParamWord(node, 0x50, elemWord(ParamWord(node, 0x50), 14));
				}
				else
				{
					marker(4);
					marker(0x11);
					SetParamWord(node, 0x50, elemWord(ParamWord(node, 0x50), 14));
				}
				marker(4);
			} while ((int32_t)ParamWord(node, 0x50) < MissionListCount(ParamWord(node, 0x1c)));
		}
		{
			uint32_t indexWord = ParamWord(node, 0x3c);
			ScriptThread::CurrentScriptNode = node;
			Helper_78BF60(t, &indexWord);
		}
	Gate4:
		if (!gate(4))
			return;
		if (Node* const cache258 = ParamNode(CacheScriptNode, 0x258))
		{
			cache258->_86B4B0(3);
			SetParamWord(cache258, 0x20, 0);
		}
		PollEntityProp_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 1, pollWord);
		if (Node* const pollNode = (Node*)(uintptr_t)pollWord)
			if (IsRegisteredNode(pollNode))
				pollNode->TriggerGlobalScript(0x22d, nullptr);
	Gate7:
		if (!gate(7))
			return;
		marker(4);
		if (elemWord(ParamWord(node, 0x3c), 2) == 1)
			goto Gate7Type1;
		marker(4);
		if (elemWord(ParamWord(node, 0x3c), 2) == 0)
			goto Gate7Type0;
		t->StoreMethodInformation(&Proc_78ED80, -1, nullptr, node, nullptr);
		goto Gate11;
	Gate7Type1:
		marker(4);
		PollEntityProp_869E80((Node*)(uintptr_t)elemWord(ParamWord(node, 0x3c), 4), 0x1b, pollWord);
		if (pollWord != 0)
			goto Type1Tail337;
		if (ParamWord(node, 0x88) != 0)
			goto Type1Tail337;
		marker(0x15);
		SetParamWord(node, 0x60, ParamWord(node, 0x60) + 1);
		if ((int32_t)ParamWord(node, 0x40) == -1)
		{
			marker(4);
			t->CurrentLocalSlot(2) = (int)elemWord(0, 14);
		}
		else
		{
			marker(4);
			t->CurrentLocalSlot(2) = (int)elemWord(ParamWord(node, 0x40), 14);
		}
		if (t->CurrentLocalSlot(2) < 0)
			t->CurrentLocalSlot(2) = 0;
		marker(4);
		typeVar = elemWord((uint32_t)t->CurrentLocalSlot(2), 2);
		while (typeVar != 0)
		{
			marker(4);
			const uint32_t w14 = elemWord((uint32_t)t->CurrentLocalSlot(2), 14);
			if ((int32_t)w14 == -1)
			{
				marker(4);
				marker(4);
				//  Native indexes elem[w14] with w14 == -1 (reads
				//  before the list data); modelled invalid -> word2 0.
				if (elemWord(w14, 2) != 2)
					break;
				marker(4);
				t->CurrentLocalSlot(2) = (int)w14;
			}
			else
			{
				marker(4);
				t->CurrentLocalSlot(2) = (int)w14;
			}
			marker(4);
			typeVar = elemWord((uint32_t)t->CurrentLocalSlot(2), 2);
		}
		marker(4);
		if ((int32_t)elemWord((uint32_t)t->CurrentLocalSlot(2), 14) == -1)
		{
			marker(0x13);
			SetParamWord(node, 0x58, 1);
		}
		else
		{
			marker(4);
			PollEntityProp_869E80((Node*)(uintptr_t)elemWord((uint32_t)t->CurrentLocalSlot(2), 4), 0x1d, pollWord);
			if ((int32_t)ParamWord(node, 0x60) < (int32_t)pollWord)
				goto LabF631;
			marker(0x13);
			SetParamWord(node, 0x58, 1);
			if (Node* const cache2B0 = ParamNode(CacheScriptNode, 0x2b0))
			{
				if (ParamWord(cache2B0, 0x1f8) != 0)
				{
					cache2B0->_86B4B0(0x76);
					SetParamWord(cache2B0, 0x1f8, 0);
					uint32_t buf[3] = { (uint32_t)(uintptr_t)node, 0x17, 0x40400000u };
					SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50), -4, buf);
					if (!gate(8))
						return;
					goto Type1Tail337;
				}
			}
		}
		goto Type1Tail337;
	LabF631:
		marker(0x13);
		SetParamWord(node, 0x58, 0);
	Type1Tail337:
		if (ParamWord(node, 0x88) == 0)
		{
			if ((int32_t)ParamWord(node, 0x40) == -1)
			{
				marker(0x14);
				SetParamWord(node, 0x5c, ParamWord(node, 0x68));
				marker(0x11);
				SetParamWord(node, 0x50, 0);
				if ((int32_t)ParamWord(node, 0x68) > -1)
				{
					do
					{
						marker(4);
						assignWord(ParamWord(node, 0x50), 5, 1); //  Mission_complete
						marker(0x11);
						SetParamWord(node, 0x50, ParamWord(node, 0x50) + 1);
					} while ((int32_t)ParamWord(node, 0x50) <= (int32_t)ParamWord(node, 0x68));
				}
				goto AfterGate7;
			}
			goto Loop40Init;
		}
		goto AfterGate7;
	Loop40Init:
		t->CurrentLocalSlot(3) = 0;
		marker(0x14);
		SetParamWord(node, 0x5c, ParamWord(node, 0x40));
	Loop40Top:
		while (t->CurrentLocalSlot(3) == 0)
		{
			marker(4);
			if ((int32_t)elemWord(ParamWord(node, 0x5c), 14) == -1)
			{
				t->StoreMethodInformation(&Proc_78ED80, -1, nullptr, node, nullptr);
				if (!gate(9))
					return;
				continue;
			}
			marker(4);
			marker(0x14);
			SetParamWord(node, 0x5c, elemWord(ParamWord(node, 0x5c), 14));
			marker(4);
			if (elemWord(ParamWord(node, 0x5c), 0) == 0)
			{
				marker(4);
				assignWord(ParamWord(node, 0x5c), 5, 1); //  Mission_complete
				t->CurrentLocalSlot(3) = 0;
			}
			else
			{
				t->CurrentLocalSlot(3) = 1;
			}
		}
		goto AfterGate7;
	Gate7Type0:
		t->CurrentLocalSlot(3) = 0;
		marker(0x14);
		SetParamWord(node, 0x5c, ParamWord(node, 0x3c));
	Loop3CTop:
		while (t->CurrentLocalSlot(3) == 0)
		{
			marker(4);
			if ((int32_t)elemWord(ParamWord(node, 0x5c), 14) == -1)
			{
				if (ParamWord(node, 0x3c) == 0x1c)
				{
					marker(0x1f);
					SetParamWord(node, 0x88, 1);
					marker(0x14);
					SetParamWord(node, 0x5c, 0x50);
					t->CurrentLocalSlot(3) = 1;
					break;
				}
				t->StoreMethodInformation(&Proc_78ED80, -1, nullptr, node, nullptr);
				if (!gate(10))
					return;
				continue;
			}
			marker(4);
			marker(0x14);
			SetParamWord(node, 0x5c, elemWord(ParamWord(node, 0x5c), 14));
			marker(4);
			if (elemWord(ParamWord(node, 0x5c), 0) == 0)
			{
				marker(4);
				assignWord(ParamWord(node, 0x5c), 5, 1); //  Mission_complete
				t->CurrentLocalSlot(3) = 0;
			}
			else
			{
				t->CurrentLocalSlot(3) = 1;
			}
		}
	Gate11:
		goto AfterGate7;
	AfterGate7:
		if (ParamWord(node, 0x88) == 1)
		{
			marker(0x14);
			SetParamWord(node, 0x5c, 0x50);
		}
		marker(4);
		{
			Node* const entityNode = (Node*)(uintptr_t)elemWord(ParamWord(node, 0x5c), 4);
			PollEntityProp_869E80(entityNode, 7, slotWord);
			if (entityNode && IsRegisteredNode(entityNode))
				entityNode->_86B4B0(7);
			slotWord = slotWord ? PoolStrdup_488290((const char*)(uintptr_t)slotWord) : 0;
			marker(9);
			{
				uint32_t oldWord = ParamWord(node, 0x30);
				ReleaseStringWord_4778D0(oldWord);
			}
			SetParamWord(node, 0x30, slotWord);
			if (ParamWord(node, 0x3c) == 0x46)
			{
				slotWord = (uint32_t)(uintptr_t)"Teleport_After_Tutorial";
				StringCloneSelf_5145F0(slotWord);
				marker(10);
				uint32_t oldWord = ParamWord(node, 0x34);
				ReleaseStringWord_4778D0(oldWord);
				SetParamWord(node, 0x34, slotWord);
			}
			else
			{
				marker(4);
				slotWord = 0;
				PollEntityProp_869E80(entityNode, 9, slotWord);
				if (entityNode && IsRegisteredNode(entityNode))
					entityNode->_86B4B0(9);
				StringCloneSelf_5145F0(slotWord);
				marker(10);
				uint32_t oldWord = ParamWord(node, 0x34);
				ReleaseStringWord_4778D0(oldWord);
				SetParamWord(node, 0x34, slotWord);
			}
		}
		marker(4);
		if (elemWord(ParamWord(node, 0x5c), 2) == 2)
		{
			PollEntityProp_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x30), 0x2d, pollWord);
			if (pollWord == 1 && ParamWord(node, 0x8c) == 0)
			{
				marker(0x11);
				SetParamWord(node, 0x50, 0);
				marker(4);
				if ((int32_t)ParamWord(node, 0x50) <= MissionListCount(ParamWord(node, 0x1c)) - 1)
				{
					do
					{
						marker(4);
						if (elemWord(ParamWord(node, 0x50), 0) == 1)
						{
							marker(4);
							if (elemWord(ParamWord(node, 0x3c), 2) == 0 && (int32_t)ParamWord(node, 0x50) < (int32_t)ParamWord(node, 0x3c))
							{
								marker(4);
								assignWord(ParamWord(node, 0x50), 5, 1); //  Mission_complete
								marker(4);
								assignWord(ParamWord(node, 0x50), 3, 5); //  Award_achived
							}
						}
						marker(0x11);
						SetParamWord(node, 0x50, ParamWord(node, 0x50) + 1);
						marker(4);
					} while ((int32_t)ParamWord(node, 0x50) <= MissionListCount(ParamWord(node, 0x1c)) - 1);
				}
			}
			ScriptThread::CurrentScriptNode = node;
			Helper_78B770(t);
			if (!gate(12))
				return;
		}
	AfterGate12:
		marker(4);
		if (elemWord(ParamWord(node, 0x5c), 2) == 0)
		{
			t->StoreMethodInformation(&Proc_78ED80, -1, &Proc_78D0E0,
			                          node,
			                          (Scriptbaked*)GlobalScriptsArray[194]);
			if (!gate(13))
				return;
		}
	AfterGate13:
		marker(4);
		if (elemWord(ParamWord(node, 0x5c), 2) == 2)
		{
			marker(4);
			PollEntityProp_869E80((Node*)(uintptr_t)elemWord(ParamWord(node, 0x5c), 4), 0x17, pollWord);
			if (pollWord == 1 || ParamWord(node, 0x5c) == 0x50)
			{
				t->StoreMethodInformation(&Proc_78ED80, -1, &Proc_78D0E0,
				                          node,
				                          (Scriptbaked*)GlobalScriptsArray[194]);
				if (!gate(14))
					return;
			}
		}
		goto SleepTail;
	Gate16:
		if (!gate(16))
			return;
	SleepTail:
		sleepTail();
		return;
	Gate8Entry:
		if (!gate(8))
			return;
		goto Type1Tail337;
	Gate9Entry:
		if (!gate(9))
			return;
		goto Loop40Top;
	Gate10Entry:
		if (!gate(10))
			return;
		goto Loop3CTop;
	Gate12Entry:
		if (!gate(12))
			return;
		goto AfterGate12;
	Gate13Entry:
		if (!gate(13))
			return;
		goto AfterGate13;
	Gate14Entry:
		if (!gate(14))
			return;
		goto SleepTail;
	}

	// Native 0x788740-0x78902B ret, int3 pad to 0x789030
	// (helper called from Helper_78C2F0 below with (thread, 0);
	// arg2 is never read). Purpose: a fixed cascade over the
	// Cache264 node's slots (0xC/0x10/0x14/0x20/0x40), polling
	// each working node, clearing its script thread's suspend
	// bits while IsSuspended, firing TriggerGlobalScript ids,
	// and VM-waking the thread when the suspend flag was set.
	// Every TriggerGlobalScript/TriggerScript/Helper_62E140
	// site is followed by the [thread+0x3C] bail (HasSaved-
	// CallStack -> return); the working node W is re-polled
	// before each use (native reloads the poll result from its
	// stack slot each time, so the repeated polls below are
	// faithful, not redundant). Callees: IsSuspended (0x88E430)
	// x8, TriggerGlobalScript (0x86A340) x13, property get
	// 0x86A6A0 (0xB3D) x7, polls 0x869E80 (1/2/0xC/0) x17,
	// VM wake 0x501050 x8 (identical guard/walk/arg shape at
	// every site), TriggerScript (0x86A2B0) x1, Helper_62E140
	// x1. Float bufs are dedicated locals in the port (native
	// stores them into the reused arg1 stack home slot).
	static void Helper_788740(ScriptThread* t)
	{
		Node* const cache264 = ParamNode(CacheScriptNode, 0x264);
		auto srcC = [&]() { return ParamNode(cache264, 0xC); };
		auto bail = [&]() { return t && t->HasSavedCallStack(); };
		auto suspended = [](Node* n) {
			bool out = false;
			if (n)
				n->IsSuspended(&out);
			return out;
		};
		bool flag = false;
		// Block 1 (@788740): IsSuspended(nodeC); while
		// suspended, set flag and clear nodeC's thread suspend
		// bits; then Trigger(0x341) on nodeC.
		{
			Node* const n = srcC();
			if (suspended(n))
			{
				flag = true;
				ClearNodeThreadSuspendFlags(n);
			}
			if (n)
				n->TriggerGlobalScript(0x341, nullptr);
		}
		if (bail())
			return;
		// Block 2: Trigger(0x342, &0.0f) on nodeC; wake nodeC
		// when flag was set, then clear flag.
		{
			Node* const n = srcC();
			float zero = 0.0f;
			if (n)
				n->TriggerGlobalScript(0x342, &zero);
		}
		if (bail())
			return;
		if (flag)
		{
			WakeNodeThread501050(srcC());
			flag = false;
		}
		// Block 3: W = prop 0xB3D(nodeC); if IsSuspended(W):
		// flag = 1, clear bits on a fresh prop poll; then
		// Trigger(0x343, &Cache268params[0x2C] float) on a
		// fresh prop poll.
		{
			if (suspended(PollPropNode_86A6A0(srcC(), 0xb3d)))
			{
				flag = true;
				ClearNodeThreadSuspendFlags(PollPropNode_86A6A0(srcC(), 0xb3d));
			}
			Node* const w = PollPropNode_86A6A0(srcC(), 0xb3d);
			const uint32_t fbits = ParamWord(ParamNode(CacheScriptNode, 0x268), 0x2c);
			float f;
			std::memcpy(&f, &fbits, sizeof(f));
			if (w)
				w->TriggerGlobalScript(0x343, &f);
		}
		if (bail())
			return;
		// Block 4: Trigger(0x344) on prop poll; wake prop poll
		// when flag set, then clear flag.
		{
			Node* const w = PollPropNode_86A6A0(srcC(), 0xb3d);
			if (w)
				w->TriggerGlobalScript(0x344, nullptr);
		}
		if (bail())
			return;
		if (flag)
		{
			WakeNodeThread501050(PollPropNode_86A6A0(srcC(), 0xb3d));
			flag = false;
		}
		// Block 5 (poll 1): suspend-clear on fresh poll;
		// Trigger(0x341), Trigger(0x344) on fresh polls; wake
		// on fresh poll when flag set, then clear flag.
		{
			if (suspended(PollPropNode_869E80(srcC(), 1)))
			{
				flag = true;
				ClearNodeThreadSuspendFlags(PollPropNode_869E80(srcC(), 1));
			}
			Node* const w1 = PollPropNode_869E80(srcC(), 1);
			if (w1)
				w1->TriggerGlobalScript(0x341, nullptr);
		}
		if (bail())
			return;
		{
			Node* const w = PollPropNode_869E80(srcC(), 1);
			if (w)
				w->TriggerGlobalScript(0x344, nullptr);
		}
		if (bail())
			return;
		if (flag)
		{
			WakeNodeThread501050(PollPropNode_869E80(srcC(), 1));
			flag = false;
		}
		// Block 6 (slot 0x10): W = poll 0xC; TriggerScript
		// (0x4F, 0x102, &1.0f) on W; Helper_62E140 on a fresh
		// poll under CommonScriptNode (left set, as native).
		{
			Node* const src10 = ParamNode(cache264, 0x10);
			Node* const w = PollPropNode_869E80(src10, 0xc);
			const float one = 1.0f;
			if (w)
				w->TriggerScript(0x4f, 0x102, (const uint8_t*)&one);
			if (bail())
				return;
			Node* const w2 = PollPropNode_869E80(src10, 0xc);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			int targetWord = (int)(uintptr_t)w2;
			Helper_62E140(t, &targetWord);
		}
		if (bail())
			return;
		// Block 7 (slot 0x10, poll 0): suspend-clear; then
		// Trigger(0x344) on fresh poll; wake on fresh poll
		// when flag set, then clear flag.
		{
			Node* const src10 = ParamNode(cache264, 0x10);
			if (suspended(PollPropNode_869E80(src10, 0)))
			{
				flag = true;
				ClearNodeThreadSuspendFlags(PollPropNode_869E80(src10, 0));
			}
			Node* const w = PollPropNode_869E80(src10, 0);
			if (w)
				w->TriggerGlobalScript(0x344, nullptr);
		}
		if (bail())
			return;
		if (flag)
		{
			WakeNodeThread501050(PollPropNode_869E80(ParamNode(cache264, 0x10), 0));
			flag = false;
		}
		// Blocks 8-10: IsSuspended(slot node) -> flag + clear;
		// Trigger on the slot node; wake it when flag set.
		{
			Node* const src14 = ParamNode(cache264, 0x14);
			if (suspended(src14))
			{
				flag = true;
				ClearNodeThreadSuspendFlags(src14);
			}
			if (src14)
				src14->TriggerGlobalScript(0x345, nullptr);
		}
		if (bail())
			return;
		if (flag)
		{
			WakeNodeThread501050(ParamNode(cache264, 0x14));
			flag = false;
		}
		{
			Node* const src40 = ParamNode(cache264, 0x40);
			if (suspended(src40))
			{
				flag = true;
				ClearNodeThreadSuspendFlags(src40);
			}
			if (src40)
				src40->TriggerGlobalScript(0x341, nullptr);
		}
		if (bail())
			return;
		if (flag)
		{
			WakeNodeThread501050(ParamNode(cache264, 0x40));
			flag = false;
		}
		{
			Node* const src20 = ParamNode(cache264, 0x20);
			if (suspended(src20))
			{
				flag = true;
				ClearNodeThreadSuspendFlags(src20);
			}
			if (src20)
				src20->TriggerGlobalScript(0x341, nullptr);
		}
		if (bail())
			return;
		if (flag)
		{
			WakeNodeThread501050(ParamNode(cache264, 0x20));
			flag = false;
		}
		// Block 11 (poll 2 on nodeC): suspend-clear; then
		// Trigger(0x346) on fresh poll; wake on fresh poll
		// when flag set (native does not reset the flag here;
		// it is dead afterwards).
		{
			if (suspended(PollPropNode_869E80(srcC(), 2)))
			{
				flag = true;
				ClearNodeThreadSuspendFlags(PollPropNode_869E80(srcC(), 2));
			}
			Node* const w = PollPropNode_869E80(srcC(), 2);
			if (w)
				w->TriggerGlobalScript(0x346, nullptr);
		}
		if (bail())
			return;
		if (flag)
			WakeNodeThread501050(PollPropNode_869E80(srcC(), 2));
		// Block 12: clear suspend bits on slot 0x18 node's
		// thread, then Trigger(0x29E) on it (no bail after).
		{
			Node* const src18 = ParamNode(cache264, 0x18);
			ClearNodeThreadSuspendFlags(src18);
			if (src18)
				src18->TriggerGlobalScript(0x29e, nullptr);
		}
	}

	// Native 0x789030 (entry sled: sub esp,0x34; jmp 0x6F140D
	// pushf/clc/adc shuffle resolving eax := *(&[0xA3B75C]), the
	// current node; jmp 0x789038), body 0x789038-0x7898F5 ret
	// (REA pseudocode ev_2eea68d9... + objdump ecx tracking).
	// Purpose: enable the node stored in the current node's
	// params[0x98] (Helper_62E110 under
	// CurrentScriptNode = CommonScriptNode, left set as native),
	// then a fixed cascade over the Cache264 node's slots
	// 0xC/0x10: poll working nodes, clear suspend bits while
	// IsSuspended, fire TriggerGlobalScript ids 0x347/0x344
	// (slotC poll 1), 0x348/0x343/0x344 (property 0xB3D poll),
	// 0x344 (slot10 poll 0), VM-wake when a suspend flag was
	// set, and finally rescale the slot10-chain sprite:
	// size = GetSpriteSize(poll8(poll1(src10)) second chain),
	// SetSpriteSize(first poll8-chain node,
	// {scale, size.y, size.z, 0}) where scale is the poll-0xE
	// float (Cache254[0x28] word != 0), (f1/f2)*poll0xE float
	// (word28 == 0 and f1 > 0), or 0 (word28 == 0 and f1 <= 0);
	// f1/f2 are the Common84->0x88 node's params[0x10]/[0xC]
	// floats. Every Trigger site is followed by the
	// [thread+0x3C] bail; working nodes are re-polled before
	// each use (native reloads poll results from stack slots;
	// Helper_788740 precedent).
	static void Helper_789030(ScriptThread* t)
	{
		auto bail = [&]() { return t && t->HasSavedCallStack(); };
		auto suspended = [](Node* n) {
			bool out = false;
			if (n)
				n->IsSuspended(&out);
			return out;
		};
		auto srcC = [&]() { return ParamNode(ParamNode(CacheScriptNode, 0x264), 0xC); };
		auto src10 = [&]() { return ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10); };

		// Entry: enable the params[0x98] word's node under
		// CurrentScriptNode = CommonScriptNode (sled eax).
		{
			int slotWord = (int)ParamWord(ScriptThread::CurrentScriptNode, 0x98);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slotWord);
		}
		if (bail())
			return;

		bool flagC = false;
		bool flagW = false;

		// Block A (slotC poll 1): suspend-clear -> flagC;
		// Trigger 0x347, Trigger 0x344 on fresh polls; wake on
		// fresh poll when flagC set, then clear flagC.
		{
			if (suspended(PollPropNode_869E80(srcC(), 1)))
			{
				ClearNodeThreadSuspendFlags(PollPropNode_869E80(srcC(), 1));
				flagC = true;
			}
			if (Node* const w = PollPropNode_869E80(srcC(), 1))
				w->TriggerGlobalScript(0x347, nullptr);
		}
		if (bail())
			return;
		{
			if (Node* const w = PollPropNode_869E80(srcC(), 1))
				w->TriggerGlobalScript(0x344, nullptr);
		}
		if (bail())
			return;
		if (flagC)
			WakeNodeThread501050(PollPropNode_869E80(srcC(), 1));
		flagC = false;

		// Block B: IsSuspended(slotC node) -> flagC + clear.
		{
			if (suspended(srcC()))
			{
				ClearNodeThreadSuspendFlags(srcC());
				flagC = true;
			}
		}

		// Block C (property 0xB3D on slotC): suspend-clear ->
		// flagW; Trigger 0x348 (&Cache268 params[0x34] float),
		// 0x343 (&Cache268 params[0x2C] float), 0x344 on fresh
		// polls; wake flagC on direct slotC, flagW on fresh
		// prop poll, then clear flagC.
		{
			if (suspended(PollPropNode_86A6A0(srcC(), 0xb3d)))
			{
				ClearNodeThreadSuspendFlags(PollPropNode_86A6A0(srcC(), 0xb3d));
				flagW = true;
			}
			Node* const w = PollPropNode_86A6A0(srcC(), 0xb3d);
			const uint32_t fbits = ParamWord(ParamNode(CacheScriptNode, 0x268), 0x34);
			float f;
			std::memcpy(&f, &fbits, sizeof(f));
			if (w)
				w->TriggerGlobalScript(0x348, &f);
		}
		if (bail())
			return;
		{
			Node* const w = PollPropNode_86A6A0(srcC(), 0xb3d);
			const uint32_t fbits = ParamWord(ParamNode(CacheScriptNode, 0x268), 0x2c);
			float f;
			std::memcpy(&f, &fbits, sizeof(f));
			if (w)
				w->TriggerGlobalScript(0x343, &f);
		}
		if (bail())
			return;
		{
			if (Node* const w = PollPropNode_86A6A0(srcC(), 0xb3d))
				w->TriggerGlobalScript(0x344, nullptr);
		}
		if (bail())
			return;
		if (flagC)
			WakeNodeThread501050(srcC());
		if (flagW)
			WakeNodeThread501050(PollPropNode_86A6A0(srcC(), 0xb3d));
		flagC = false;

		// Block D (slot10 poll 0): suspend-clear -> flagC;
		// Trigger 0x344 on fresh poll; wake on fresh poll.
		{
			if (suspended(PollPropNode_869E80(src10(), 0)))
			{
				flagC = true;
				ClearNodeThreadSuspendFlags(PollPropNode_869E80(src10(), 0));
			}
			if (Node* const w = PollPropNode_869E80(src10(), 0))
				w->TriggerGlobalScript(0x344, nullptr);
		}
		if (bail())
			return;
		if (flagC)
			WakeNodeThread501050(PollPropNode_869E80(src10(), 0));

		// Tail (sprite rescale): A1 = poll1(src10),
		// B1 = poll8(A1), A2 = poll1(src10), B2 = poll8(A2);
		// size = GetSpriteSize(B2); scale by branch (below);
		// SetSpriteSize(B1, {scale, size.y, size.z, 0}).
		{
			Node* const a1 = PollPropNode_869E80(src10(), 1);
			Node* const b1 = PollPropNode_869E80(a1, 8);
			Node* const a2 = PollPropNode_869E80(src10(), 1);
			Node* const b2 = PollPropNode_869E80(a2, 8);
			Vector4f size(0.0f, 0.0f, 0.0f, 0.0f);
			if (b2)
				((Sprite*)b2)->GetSpriteSize(size);
			float scale = 0.0f;
			Node* const master = ParamNode(CacheScriptNode, 0x254);
			if (ParamWord(ParamNode(master, 0x28), 0x28) == 0)
			{
				Node* const n88 = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x88);
				const uint32_t f1bits = ParamWord(n88, 0x10);
				float f1;
				std::memcpy(&f1, &f1bits, sizeof(f1));
				if (f1 > 0.0f)
				{
					const uint32_t f2bits = ParamWord(n88, 0xC);
					float f2;
					std::memcpy(&f2, &f2bits, sizeof(f2));
					Node* const a3 = PollPropNode_869E80(src10(), 1);
					const uint32_t sbits = (uint32_t)(uintptr_t)PollPropNode_869E80(a3, 0xe);
					float sf;
					std::memcpy(&sf, &sbits, sizeof(sf));
					scale = (f1 / f2) * sf;
				}
			}
			else
			{
				Node* const a3 = PollPropNode_869E80(src10(), 1);
				const uint32_t sbits = (uint32_t)(uintptr_t)PollPropNode_869E80(a3, 0xe);
				std::memcpy(&scale, &sbits, sizeof(scale));
			}
			if (b1)
			{
				Vector4f out(scale, size.y, size.z, 0.0f);
				((Sprite*)b1)->SetSpriteSize(out);
			}
		}
	}

	// Native 0x78C2F0-0x78C713 ret, int3 pad to 0x78C720
	// (helper called from Proc_790180 @7902CE with (thread, 0)
	// and CurrentScriptNode = the thread handler's node; also
	// from Proc_78D0E0). Purpose: drive the
	// Common84 node's 0x8C child (sends -12/-16, marker/journal
	// and zeroing on its 0x88 sibling), the Cache264/268/258
	// working nodes (triggers 0x22D/0x269/0x247, suspend-bit
	// clears, VM wakes), copy Cache268 params[0xC4]/[0xD0] into
	// the current node's params[0x20]/[0x24], resolve the
	// current mission's params[0x4C] (entity-list poll 0xF or
	// Cache268 params[0x40]), send -9, VM-wake Cache268, then
	// hand off to Helper_788740. Bails (HasSavedCallStack ->
	// return) follow sends/triggers only, as native; the
	// marker/poll/wake middle section has none. Callees
	// (re-verified): sends 0x869E60 x4 (-12/-16/-22/-9),
	// _86B4B0 x9, polls 0x869E80 x5 (slotC 1 x3, slot10 1,
	// entity 0xF), TriggerGlobalScript x3, VM wake x2,
	// Helper_788740 x1.
	static void Helper_78C2F0(ScriptThread* t, void*)
	{
		Node* const csn = ScriptThread::CurrentScriptNode;
		auto bail = [&]() { return t && t->HasSavedCallStack(); };
		Node* const common84 = ParamNode(CommonScriptNode, 0x84);
		Node* const sw = ParamNode(common84, 0x8c);
		{
			const uint32_t v = ParamWord(sw, 0x1c);
			uint32_t buf[2] = { v, v };
			SendScript(sw, -12, buf);
		}
		if (bail())
			return;
		SendScript(sw, -16, nullptr);
		if (bail())
			return;
		if (Node* const sw2 = ParamNode(common84, 0x88))
		{
			sw2->_86B4B0(3);
			SetParamWord(sw2, 0x10, 0);
		}
		SendScript(common84, -22, nullptr);
		if (bail())
			return;
		if (Node* const cache258 = ParamNode(CacheScriptNode, 0x258))
		{
			cache258->_86B4B0(3);
			SetParamWord(cache258, 0x20, 0);
		}
		Node* const cache264 = ParamNode(CacheScriptNode, 0x264);
		Node* const node10 = ParamNode(cache264, 0x10);
		{
			Node* const w = PollPropNode_869E80(node10, 1);
			if (w)
				w->TriggerGlobalScript(0x22d, nullptr);
		}
		if (bail())
			return;
		Node* const cache268 = ParamNode(CacheScriptNode, 0x268);
		ClearNodeThreadSuspendFlags(cache268);
		{
			Node* const rcv = ParamNode(cache268, 0x20);
			uint32_t buf[1] = { 1 };
			if (rcv)
				rcv->TriggerGlobalScript(0x269, buf);
		}
		if (bail())
			return;
		Node* const nodeC = ParamNode(cache264, 0xC);
		ClearNodeThreadSuspendFlags(PollPropNode_869E80(nodeC, 1));
		{
			Node* const w = PollPropNode_869E80(nodeC, 1);
			uint32_t buf[1] = { ParamWord(csn, 0x94) };
			if (w)
				w->TriggerGlobalScript(0x247, buf);
		}
		if (bail())
			return;
		WakeNodeThread501050(PollPropNode_869E80(nodeC, 1));
		if (csn)
			csn->_86B4B0(5);
		SetParamWord(csn, 0x20, ParamWord(cache268, 0xc4));
		if (csn)
			csn->_86B4B0(6);
		SetParamWord(csn, 0x24, ParamWord(cache268, 0xd0));
		if ((int32_t)ParamWord(csn, 0x38) != -1)
		{
			if (csn)
				csn->_86B4B0(4);
			uint32_t elem[17] = {};
			MissionListIndexWords(ParamWord(csn, 0x1c), (int)ParamWord(csn, 0x38), elem);
			if (elem[2] != 2)
			{
				if (ParamWord(csn, 0x74) != 0)
				{
					if (csn)
						csn->_86B4B0(0x1a);
					SetParamWord(csn, 0x74, 0);
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0xf4);
					Node* const elem450 = (Node*)(uintptr_t)MissionEntityListIndexWord(ParamWord(CacheScriptNode, 0x450), (int)ParamWord(csn, 0x38));
					uint32_t pollWord = 0;
					PollEntityProp_869E80(elem450, 0xf, pollWord);
					if (csn)
						csn->_86B4B0(0x10);
					SetParamWord(csn, 0x4c, pollWord);
				}
				else
				{
					if (csn)
						csn->_86B4B0(0x10);
					SetParamWord(csn, 0x4c, ParamWord(cache268, 0x40));
				}
			}
		}
		{
			uint32_t buf[1] = { 1 };
			SendScript(cache268, -9, buf);
		}
		if (bail())
			return;
		WakeNodeThread501050(cache268);
		ScriptThread::CurrentScriptNode = csn;
		Helper_788740(t);
	}

	// Native 0x790180 (thread handler for methods
	// 0x208d/0x365/0x366/0x367; AddLocal x2: tEntity, tTRUTH),
	// 0x790180-0x790701 ret (plain-ret epilogue @0x7906FA),
	// cmp state,0xA with dword jump table @0x790704 states
	// 0..10 -> 7901B3, 79029C, 7902D6, 790510, 79053A, 79062A,
	// 79062A, 79066B, 79068D, 7906B3, 7906B3 (any state >10 ->
	// pop tail). Purpose: per-frame mission watchdog -- state
	// 0 arms the Cache314 node (IsDisabled / property 0x28
	// float check, setter 0x28=1.0f + send -4 with
	// {Cache314 word, 0.3f} args when disabled or float == 0),
	// states 0/1 run Helper_78C2F0 once, state 2 records
	// params[0xAC]=1 and evaluates the mission stores
	// (params[0x38]==-1 -> (790180,-1,788520) @7904FF;
	// params[0x48]==1 and elem word2==2 -> (790180,-1,788520)
	// @790483; poll 0x17==1 and params[0x48]==1 ->
	// (790180,-1,78ED80) @7904E5), states 3/4 gate onward,
	// the @790560 block stamps Cache264 params[0x50] with the
	// state-0 spill word (its 28/params[0x48] branch differs
	// only in a dead stack spill) and frame-waits (state=5,
	// [thread+0x30] = frame counter +1 by the SceneTimeSynced
	// bit) unless the scene word at +0x5C == 2 or its float at
	// +0x114 <= 0.0, states 5/6 gate 6, the @79064c tail sends
	// -13 to Cache254 (skipped on state-7 entry) and gates 7,
	// states 8/9/10 gate 8/0xA onto the sleep tail @7906CD
	// (state=9, SetSleepTime(-1.0f,false)). Terminal paths
	// (verified, no spin): every gate result -1 -> pop tail
	// @7906ED (StackSize -= 2, PopFromCallstack), result 1 ->
	// plain ret (a new frame is on top), other/no-saved ->
	// fallthrough; every other exit sleeps, frame-waits or
	// pops. The state-0 spill word v (native stack slot
	// mirrored to local1) is 1 on the setter path and 0 on the
	// property-nonzero path; the gate-1 local store does not
	// touch the spill, as native.
	static void Proc_790180(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x790180\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		int v = 0;
		auto popTail = [&]() {
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		// Gate helper: 0 = continue, 1 = popped, 2 = plain ret.
		auto gate = [&](const int gateIndex) -> int {
			if (!t->HasSavedCallStack())
				return 0;
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return 1;
			}
			return result == 1 ? 2 : 0;
		};
		auto sleepTail = [&]() {
			t->SetCurrentStackState(9);
			t->SetSleepTime(-1.0f, false);
		};
		if (state < 0 || state > 10)
		{
			popTail();
			return;
		}
		bool helperDone = false;
		if (state == 0)
		{
			t->AdjustStackSize(2);
			t->CurrentLocalSlot(1) = 0;
			Node* const node314 = ParamNode(CacheScriptNode, 0x314);
			bool disabled = false;
			if (node314)
				node314->IsDisabled(&disabled);
			bool propertyNonzero = false;
			if (!disabled && node314)
			{
				uint32_t fbits = 0;
				node314->GetScriptEntityPropertyValue(0x28, (uint8_t*)&fbits);
				float f;
				std::memcpy(&f, &fbits, sizeof(f));
				propertyNonzero = f != 0.0f;
			}
			if (propertyNonzero)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_78C2F0(t, nullptr);
				helperDone = true;
			}
			else
			{
				v = 1;
				const float one = 1.0f;
				if (node314)
					node314->CallPropertySetter(0x28, &one);
				const float f03 = 0.3f;
				uint32_t buf[2] = { (uint32_t)(uintptr_t)node314,
				                    *reinterpret_cast<const uint32_t*>(&f03) };
				SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60), -4, buf);
			}
		}
		if (state <= 2)
		{
			if (!helperDone)
			{
				if (gate(1))
					return;
				t->CurrentLocalSlot(1) = 1;
				ScriptThread::CurrentScriptNode = node;
				Helper_78C2F0(t, nullptr);
			}
			if (gate(2))
				return;
			if (node)
				node->_86B4B0(0x28);
			SetParamWord(node, 0xac, 1);
			if ((int32_t)ParamWord(node, 0x38) == -1)
			{
				t->StoreMethodInformation(&Proc_790180, -1, &Proc_788520,
				                          node,
				                          (Scriptbaked*)GlobalScriptsArray[194]);
				if (gate(8))
					return;
				sleepTail();
				return;
			}
			if (node)
			{
				node->_86B4B0(4);
				node->_86B4B0(4);
			}
			uint32_t poll1B = 0;
			{
				uint32_t elem[17] = {};
				MissionListIndexWords(ParamWord(node, 0x1c), (int)ParamWord(node, 0x38), elem);
				PollEntityProp_869E80((Node*)(uintptr_t)elem[4], 0x1b, poll1B);
			}
			if (ParamWord(node, 0x48) == 1)
			{
				uint32_t elem[17] = {};
				MissionListIndexWords(ParamWord(node, 0x1c), (int)ParamWord(node, 0x38), elem);
				if (elem[2] == 1 && ParamWord(node, 0x74) == 0 && poll1B == 0)
				{
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0xf4);
					Node* const elem450 = (Node*)(uintptr_t)MissionEntityListIndexWord(ParamWord(CacheScriptNode, 0x450), (int)ParamWord(node, 0x38));
					uint32_t poll16 = 0;
					PollEntityProp_869E80(elem450, 0x16, poll16);
					if ((int32_t)ParamWord(node, 0x4c) < (int32_t)poll16)
					{
						uint32_t one = 1;
						if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x30))
							target->AddScriptProperty(0x47, &one);
						if (node)
							node->_86B4B0(0xf);
						SetParamWord(node, 0x48, 0);
					}
				}
			}
			if (ParamWord(node, 0x48) == 1)
			{
				if (node)
					node->_86B4B0(4);
				uint32_t elem[17] = {};
				MissionListIndexWords(ParamWord(node, 0x1c), (int)ParamWord(node, 0x38), elem);
				elem[5] = 1;
				MissionListAssignWords(ParamWord(node, 0x1c), (int)ParamWord(node, 0x38), elem);
			}
			if (node)
				node->_86B4B0(4);
			if (ParamWord(node, 0x48) == 1)
			{
				uint32_t elem[17] = {};
				MissionListIndexWords(ParamWord(node, 0x1c), (int)ParamWord(node, 0x38), elem);
				if (elem[2] == 2)
				{
					t->StoreMethodInformation(&Proc_790180, -1, &Proc_788520,
					                          node,
					                          (Scriptbaked*)GlobalScriptsArray[194]);
					if (gate(3))
						return;
					goto tail560;
				}
			}
			if (node)
				node->_86B4B0(4);
			{
				uint32_t elem[17] = {};
				MissionListIndexWords(ParamWord(node, 0x1c), (int)ParamWord(node, 0x38), elem);
				uint32_t poll17 = 0;
				PollEntityProp_869E80((Node*)(uintptr_t)elem[4], 0x17, poll17);
				if (poll17 == 1 && ParamWord(node, 0x48) == 1)
				{
					t->StoreMethodInformation(&Proc_790180, -1, &Proc_78ED80,
					                          node,
					                          (Scriptbaked*)GlobalScriptsArray[194]);
					if (gate(4))
						return;
				}
			}
			goto tail560;
		}
		if (state == 3)
		{
			if (gate(3))
				return;
			goto tail560;
		}
		if (state == 4)
		{
			if (gate(4))
				return;
			goto tail560;
		}
		if (state == 5 || state == 6)
		{
			if (gate(6))
				return;
			goto tail64c;
		}
		if (state == 8)
		{
			if (gate(8))
				return;
			sleepTail();
			return;
		}
		if (state >= 9)
		{
			if (gate(10))
				return;
			sleepTail();
			return;
		}
	tail560:
		if (Node* const node264 = ParamNode(CacheScriptNode, 0x264))
		{
			node264->_86B4B0(0x12);
			SetParamWord(node264, 0x50, (uint32_t)v);
		}
		{
			Node* const scene = SceneNode(node);
			uint32_t sceneWord = 0;
			float sceneFloat = 0.0f;
			if (scene)
			{
				sceneWord = *reinterpret_cast<const uint32_t*>(reinterpret_cast<const char*>(scene) + 0x5c);
				std::memcpy(&sceneFloat, reinterpret_cast<const char*>(scene) + 0x114, sizeof(sceneFloat));
			}
			if (sceneWord == 2 || !(sceneFloat > 0.0f))
				goto tail64c;
			t->SetCurrentStackState(5);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
	tail64c:
		if (state != 7)
		{
			if (ParamWord(node, 0x74) != 0)
			{
				sleepTail();
				return;
			}
			SendScript(ParamNode(CacheScriptNode, 0x254), -13, nullptr);
		}
		if (gate(7))
			return;
		sleepTail();
	}

	// Proc_7886A0 (method 0x285; AddLocal x1 null type): thread
	// handler @0x7886A0 (Ghidra pseudocode this session; the
	// ~0x1260-byte census range covers the following helpers
	// Helper_788740/Helper_789030, already ported). State 0
	// fires TriggerGlobalScript(0x282, {node}) on this node and
	// falls into gate 1; states 2/3 gate(3); the shared tail
	// parks at state 2 with SetSleepTime(-1,false); default pops
	// the frame. Purpose: notify the mission node that the
	// 0x285 install chain reached this waiter frame.
	static void Proc_7886A0(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x7886A0\n");
		if (!t)
			return;
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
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
		switch (state)
		{
		case 0:
			if (node)
			{
				uint32_t argWord = (uint32_t)(uintptr_t)node;
				node->TriggerGlobalScript(0x282, &argWord);
			}
			[[fallthrough]];
		case 1:
			if (!gate(1))
				return;
			break;
		case 2:
		case 3:
			if (!gate(3))
				return;
			break;
		default:
			popTail();
			return;
		}
		t->SetCurrentStackState(2);
		t->SetSleepTime(-1.0f, false);
	}

	// Native 0x78D0E0-0x78D3A2 ret (thread handler for method
	// 0x2EDa -- the -13 thread; AddLocal x1 tEntity; objdump):
	// byte-clamped jump table (state cmp 0x1B, byte@0x78D3CC ->
	// slots [0,9,9,9,1,2,3,9x15,4,5,5,6,7,8] -> dwords @0x78D3A4).
	// Slot 0 (state 0): AdjustStackSize(1), node journal 0x22,
	// params[0x94]=0; params[0xAC]==0 -> Helper_78C2F0 (with
	// CurrentScriptNode=node), gate pop(4); journal 0x28,
	// params[0xAC]=0. Slot 2: TriggerGlobalScript(0x1EE) on the
	// Cache params+0x264 node's params+0x20 and +0x24 nodes with
	// gates pop(5)/(6). Slot 3: local0 = Cache params+0x254 node
	// params+0x5C node params+0x48 word; property 4 poll
	// (@869E80) on the Cache params+0x398 node: ==1 with
	// params+0x5C set -> CallPropertySetter(0x16, 2) (@869EA0) on
	// the +0x5C node's params+0x48 node and send -7 (@869E60) to
	// the +0x5C node, gate pop(0x16), journal 0x26,
	// params[0xA4]=1, sleep tail (state 0x17,
	// SetSleepTime(-1,false)); ==1 with params+0x5C clear ->
	// slot 6 gate pop(0x19) then TriggerGlobalScript(0x2ED) on
	// the frame node into slot 7; !=1 -> TriggerGlobalScript
	// (0x2ED) on the frame node (slot 8, strict gate pop(0x1B)
	// then pop). Slot 1 (state 4): gate pop(4) into the journal
	// 0x28 block. Slot 5 (states 23/24): gate pop(0x18) into the
	// sleep tail. Slot 7 (state 26): pop unless gate pop(0x1A)
	// returns 1. Slot 9 (states 1-3,7-21): pop tail
	// (StackSize -= 1 + PopFromCallstack).
	static void Proc_78D0E0(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x78D0E0\n");
		if (!t || !t->GetCurrentStackElement())
			return;
		Node* const node = t->CurrentCallStackNode();
		uint32_t* const parameters = node ? node->m_Parameters : nullptr;
		const int state = t->CurrentStackState();

		auto gate = [&](const int gateIndex) -> int {
			if (!t->HasSavedCallStack())
				return 0;
			const int result = t->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
				return -1;
			if (result == 1)
				return 1;
			return 0;
		};
		auto popTail = [&]() {
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		auto sleepTail = [&]() {
			t->SetCurrentStackState(0x17);
			t->SetSleepTime(-1.0f, false);
		};

		if (state < 0 || state > 0x1B)
		{
			popTail();
			return;
		}

		//  Byte-table slot for entry states other than 0.
		int slot = -1;
		switch (state)
		{
		case 4: slot = 1; break;
		case 5: slot = 2; break;
		case 6: slot = 3; break;
		case 22: slot = 4; break;
		case 23:
		case 24: slot = 5; break;
		case 25: slot = 6; break;
		case 26: slot = 7; break;
		case 27: slot = 8; break;
		default: break;
		}
		if (slot == 9 || (state != 0 && slot < 0))
		{
			popTail();
			return;
		}

		if (state == 0)
		{
			t->AdjustStackSize(1);
			if (node)
				node->_86B4B0(0x22);
			SetParamWord(node, 0x94, 0);
			if (ParamWord(node, 0xac) == 0)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_78C2F0(t, nullptr);
				if (t->HasSavedCallStack())
				{
					const int g = gate(4);
					if (g < 0)
					{
						popTail();
						return;
					}
					if (g > 0)
						return;
				}
				if (node)
					node->_86B4B0(0x28);
				SetParamWord(node, 0xac, 0);
			}
			slot = 2;
		}
		else if (slot == 1)
		{
			if (t->HasSavedCallStack())
			{
				const int g = gate(4);
				if (g < 0)
				{
					popTail();
					return;
				}
				if (g > 0)
					return;
			}
			if (node)
				node->_86B4B0(0x28);
			SetParamWord(node, 0xac, 0);
			slot = 2;
		}

		if (slot == 2)
		{
			//  Direct state-5 entry lands at the gate-5 check
			//  (@78D1A5), past the first 0x1EE trigger (@78D184),
			//  which only the slot-0/1 fallthrough runs.
			if (state == 0 || state == 4)
			{
				if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x20))
					target->TriggerGlobalScript(0x1EE, nullptr);
			}
			if (t->HasSavedCallStack())
			{
				const int g = gate(5);
				if (g < 0)
				{
					popTail();
					return;
				}
				if (g > 0)
					return;
			}
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24))
				target->TriggerGlobalScript(0x1EE, nullptr);
			slot = 3;
		}

		if (slot == 3)
		{
			if (t->HasSavedCallStack())
			{
				const int g = gate(6);
				if (g < 0)
				{
					popTail();
					return;
				}
				if (g > 0)
					return;
			}

			t->CurrentLocalSlot(0) = ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x5C), 0x48);

			uint32_t prop4 = 0;
			PollEntityProp_869E80(ParamNode(CacheScriptNode, 0x398), 4, prop4);
			if (prop4 != 1)
			{
				slot = 8;
			}
			else if (ParamWord(node, 0x5c) != 0)
			{
				Node* const node5c = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x5C);
				if (Node* const setterNode = ParamNode(node5c, 0x48))
				{
					int two = 2;
					setterNode->CallPropertySetter(0x16, &two);
				}
				SendScript(node5c, -7, nullptr);
				slot = 4;
			}
			else
			{
				slot = 6;
			}
		}

		if (slot == 4)
		{
			if (t->HasSavedCallStack())
			{
				const int g = gate(0x16);
				if (g < 0)
				{
					popTail();
					return;
				}
				if (g > 0)
					return;
			}
			if (node)
				node->_86B4B0(0x26);
			SetParamWord(node, 0xa4, 1);
			sleepTail();
			return;
		}

		if (slot == 5)
		{
			if (t->HasSavedCallStack())
			{
				const int g = gate(0x18);
				if (g < 0)
				{
					popTail();
					return;
				}
				if (g > 0)
					return;
			}
			sleepTail();
			return;
		}

		if (slot == 6)
		{
			if (t->HasSavedCallStack())
			{
				const int g = gate(0x19);
				if (g < 0)
				{
					popTail();
					return;
				}
				if (g > 0)
					return;
			}
			if (node)
				node->TriggerGlobalScript(0x2ED, nullptr);
			slot = 7;
		}

		if (slot == 7)
		{
			if (!t->HasSavedCallStack())
			{
				popTail();
				return;
			}
			const int result = t->PopFromStackAndSetCurrent(0x1A);
			if (result == 1)
				return;
			popTail();
			return;
		}

		//  Slot 8 (state 27 entry and the prop4 != 1 path).
		if (node)
			node->TriggerGlobalScript(0x2ED, nullptr);
		if (!t->HasSavedCallStack())
		{
			popTail();
			return;
		}
		{
			const int result = t->PopFromStackAndSetCurrent(0x1B);
			if (result == 1)
				return;
			popTail();
		}
	}

	// Native 0x78A7C0-0x78B3A6 ret (jump table @0x78B3A8),
	// thread handler of method 0x35E and the Store target
	// installed by State_78E900; AddLocal x8: slot0 tSTRING,
	// slots1-5 tEntity, slot6 tINTEGER, slot7 tEntity.
	// Purpose: the mission-thread entry/advance machine.
	// State 0 (AdjustStackSize(8)) zeroes the string local,
	// sets params[0x80]=1 / params[0x7C]=0 (markers 0x1D/
	// 0x1C/4, stores precede markers), then adopts the
	// current mission entity's property-0x18 string into
	// slot0 (StringType PerformOperation(2) != "" gate,
	// StringCloneSelf_5145F0, ReleaseStringWord replace).
	// The VM tail stub at [0x12AE984] (0x12F8DC0) then
	// resumes inline at the state-1 FindNode chain:
	// FindNode(scene, slot0) -> slot1, "%s_movie" under it
	// -> slot1, gate(1), "%s_player" under slot1 ->
	// params[0x7C]. Each later state gates then sends scene
	// triggers / Cache-node sends (-7/-8/-9/-10/-14/-15),
	// polls slot nodes (property 5 -> slot4 -> 0x2AB +
	// Helper_62E140 under Common; property 9 on the
	// params[0x5C] mission entity -> FindNode by that name
	// -> slot5), and state 14 zeroes Cache+0x274
	// params[0xC], sends -4 (args {node, 22, 3.0f}) to
	// MasterControl params[0x50] when params[0x78] and the
	// Cache+0x2B0 node's params[0x1F4] are set. The
	// params[0x3C] != 0x46 loop walks the params[0x84] list
	// (slot6 counter, marker 0x1E per element,
	// TriggerGlobalScript(0x216, {Common+0x84 node, 6}) per
	// element), then sends -10 to Cache+0x290, (state 17,
	// params[0x7C]==0 path) -14/-15/-10 to the Cache+0x260
	// nodes, clears the params[0x84] list (Global65
	// PerformOperation(3)), optionally (params[0x38]==0x1C)
	// finds "Conveyor" in the scene and triggers 0x35D on
	// it, triggers 0x35E on this node, and pops (slot0
	// string released, StackSize -= 8, PopFromCallstack).
	// Structure follows Proc_78D3F0 (gate/popTail labels in
	// native address order; REA pseudocode ev_4c5f02cd...
	// + objdump ecx/stack-slot tracking). Modelled
	// unknowns: the state-0 VM tail stub (result discarded
	// natively; port continues inline at the state-1
	// FindNode chain with slot0 as the first search name),
	// the StringType PerformOperation(2) gate (modelled
	// as poll-string != ""), and slot0 release modelled
	// with ReleaseStringWord_4778D0 (native 4014B0).
	static void Proc_78A7C0(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x78A7C0\n");
		if (!t)
			return;
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto slot = [&](const int index) -> uint32_t& {
			return (uint32_t&)t->CurrentLocalSlot(index);
		};
		auto marker = [&](const uint32_t mark) {
			if (node)
				node->_86B4B0(mark);
		};
		auto popTail = [&]() {
			ReleaseStringWord_4778D0(slot(0));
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
				popTail();
				return false;
			}
			return result != 1;
		};
		auto missionWord = [&](const int offset, const int word) -> uint32_t {
			uint32_t elem[17] = {};
			MissionListIndexWords(ParamWord(node, offset), (int)ParamWord(node, offset == 0x1c ? 0x38 : 0x5c), elem);
			return elem[word];
		};
		auto entityNode38 = [&]() -> Node* {
			uint32_t elem[17] = {};
			MissionListIndexWords(ParamWord(node, 0x1c), (int)ParamWord(node, 0x38), elem);
			return (Node*)(uintptr_t)elem[4];
		};
		auto entityNode5C = [&]() -> Node* {
			uint32_t elem[17] = {};
			MissionListIndexWords(ParamWord(node, 0x1c), (int)ParamWord(node, 0x5c), elem);
			return (Node*)(uintptr_t)elem[4];
		};
		auto findOn = [&](Node* base, const char* name) -> Node* {
			if (!base)
				return nullptr;
			int fa[2] = {0, (int)(uintptr_t)name};
			base->FindNode_Impl(fa);
			return (Node*)(uintptr_t)(uint32_t)fa[0];
		};


		switch (state)
		{
		case 0:
			goto L78A7FB;
		case 1:
			goto L78A9BF;
		case 2:
			goto L78AA4F;
		case 3:
			goto L78AAA5;
		case 4:
			goto L78AB07;
		case 5:
			goto L78ABCB;
		case 6:
			goto L78AC1C;
		case 7:
			goto L78AC7C;
		case 8:
			goto L78ACBF;
		case 9:
			goto L78AD1D;
		case 0xa:
			goto L78ADD4;
		case 0xb:
			goto L78AE32;
		case 0xc:
			goto L78AE89;
		case 0xd:
			goto L78AF03;
		case 0xe:
			goto L78AF54;
		case 0xf:
			goto L78B01F;
		case 0x10:
			goto L78B054;
		case 0x11:
			goto L78B132;
		case 0x12:
			goto L78B193;
		case 0x13:
			goto L78B1FB;
		case 0x14:
			goto L78B263;
		case 0x15:
			goto L78B2EA;
		case 0x16:
			goto L78B331;
		case 0x17:
			goto L78B369;
		default:
			popTail();
			return;
		}

	L78A7FB: // State 0 body.
		t->AdjustStackSize(8);
		slot(0) = 0;
		marker(0x1d);
		SetParamWord(node, 0x80, 1);
		marker(0x1c);
		SetParamWord(node, 0x7c, 0);
		marker(4);
		{
			uint32_t pollStr = 0;
			PollEntityProp_869E80(entityNode38(), 0x18, pollStr);
			if (Node* const en = entityNode38())
				en->_86B4B0(0x18);
			// StringType PerformOperation(2) gate (see header).
			if (pollStr != 0 && ((const char*)(uintptr_t)pollStr)[0] != '\0')
			{
				marker(4);
				PollEntityProp_869E80(entityNode38(), 0x18, pollStr);
				if (Node* const en = entityNode38())
					en->_86B4B0(0x18);
				StringCloneSelf_5145F0(pollStr);
				ReleaseStringWord_4778D0(slot(0));
				slot(0) = pollStr;
				// Native: GetScene + VM tail stub [0x12AE984]
				// resuming inline at L78A94B; see header.
				goto L78A94B;
			}
		}
		goto L78AA71;

	L78A94B: // State-0 inline resume: FindNode chain.
		{
			Node* const scene = SceneNode(node);
			slot(1) = (uint32_t)(uintptr_t)findOn(scene, (const char*)(uintptr_t)slot(0));
			char movieBuf[256];
			std::snprintf(movieBuf, sizeof(movieBuf), "%s_movie",
			              (const char*)(uintptr_t)slot(0));
			slot(1) = (uint32_t)(uintptr_t)findOn((Node*)(uintptr_t)slot(1), movieBuf);
		}
	L78A9BF: // Gate 1 (state 1 entry).
		if (!gate(1))
			return;
		if (slot(1) != 0)
		{
			char playerBuf[256];
			std::snprintf(playerBuf, sizeof(playerBuf), "%s_player",
			              (const char*)(uintptr_t)slot(0));
			uint32_t found = (uint32_t)(uintptr_t)findOn((Node*)(uintptr_t)slot(1), playerBuf);
			marker(0x1c);
			SetParamWord(node, 0x7c, found);
			goto L78AA4F;
		}
		goto L78AA71;

	L78AA4F: // Gate 2 (state 2 entry).
		if (!gate(2))
			return;
	L78AA71: // Post-switch common: send -9.
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0xc), -9, nullptr);
	L78AAA5: // Gate 3 (state 3 entry).
		if (!gate(3))
			return;
		{
			float one = 1.0f; // [0x9B33EC]
			SendScript(ParamNode(CacheScriptNode, 0x280), -7, &one);
		}
	L78AB07: // Gate 4 (state 4 entry).
		if (!gate(4))
			return;
		marker(4);
		if ((missionWord(0x1c, 2) != 2 || ParamWord(node, 0x3c) == 0x3c) &&
		    ParamWord(ParamNode(CacheScriptNode, 0x258), 0x24) != 0)
		{
			slot(3) = ParamWord(ParamNode(CacheScriptNode, 0x258), 0x24);
			int one = 1;
			SendScript(ParamNode(CacheScriptNode, 0x258), -7, &one);
			goto L78ABCB;
		}
		goto L78AE54;

	L78ABCB: // Gate 5 (state 5 entry).
		if (!gate(5))
			return;
		SendScript(ParamNode(CacheScriptNode, 0x254), -8, nullptr);
	L78AC1C: // Gate 6 (state 6 entry).
		if (!gate(6))
			return;
		{
			uint32_t pollWord = 0;
			PollEntityProp_869E80((Node*)(uintptr_t)slot(3), 5, pollWord);
			slot(4) = pollWord;
			if (pollWord != 0)
			{
				((Node*)(uintptr_t)pollWord)->TriggerGlobalScript(0x2ab, nullptr);
				goto L78AC7C;
			}
		}
		goto L78ACE1;

	L78AC7C: // Gate 7 (state 7 entry, inside poll5 != 0).
		if (!gate(7))
			return;
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			int targetWord = (int)slot(4);
			Helper_62E140(t, &targetWord);
		}
	L78ACBF: // Gate 8 (state 8 entry, inside poll5 != 0).
		if (!gate(8))
			return;
	L78ACE1: // State 8 tail / poll5 == 0 join: send -10.
		{
			uint32_t wordArg = slot(3);
			SendScript((Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x40),
			           -10, &wordArg);
		}
	L78AD1D: // Gate 9 (state 9 entry).
		if (!gate(9))
			return;
		if (ParamWord(node, 0x3c) != 0x3c)
		{
			Node* const scene = SceneNode(node);
			marker(4);
			uint32_t nameWord = 0;
			PollEntityProp_869E80(entityNode5C(), 9, nameWord);
			if (Node* const en = entityNode5C())
				en->_86B4B0(9);
			slot(5) = (uint32_t)(uintptr_t)findOn(scene, (const char*)(uintptr_t)nameWord);
			goto L78ADD4;
		}
		goto L78AE54;

	L78ADD4: // Gate 10 (state 10 entry, inside params3C != 0x3C).
		if (!gate(0xa))
			return;
		{
			uint32_t wordArg = slot(5);
			SendScript(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48),
			           -20, &wordArg);
		}
	L78AE32: // Gate 11 (state 11 entry).
		if (!gate(0xb))
			return;
	L78AE54: // State 11/4-false/9-equal join: send -10.
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -10, nullptr);
	L78AE89: // Gate 12 (state 12 entry).
		if (!gate(0xc))
			return;
		{
			uint32_t buf[2] = { ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c), 0x150), 0 };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -9, buf);
		}
	L78AF03: // Gate 13 (state 13 entry).
		if (!gate(0xd))
			return;
		SendScript(ParamNode(CacheScriptNode, 0x2c4), -5, nullptr);
	L78AF54: // Gate 14 (state 14 entry).
		if (!gate(0xe))
			return;
		if (ParamWord(node, 0x78) != 0 &&
		    ParamWord(ParamNode(CacheScriptNode, 0x2b0), 0x1f4) != 0)
		{
			if (Node* const n = ParamNode(CacheScriptNode, 0x2b0))
				n->_86B4B0(0x75);
			SetParamWord(ParamNode(CacheScriptNode, 0x2b0), 0x1f4, 0);
			{
				uint32_t buf[3] = { (uint32_t)(uintptr_t)node, 0x16, 0x40400000 };
				SendScript((Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x50),
				           -4, buf);
			}
	L78B01F: // Gate 15 (state 15 entry, inside the send block).
			if (!gate(0xf))
				return;
		}
	L78B041: // params[0x3C] != 0x46 loop over the params[0x84] list.
		if (ParamWord(node, 0x3c) != 0x46)
		{
			slot(6) = 0xFFFFFFFF;
			while (true)
			{
				marker(0x1e);
				slot(6) += 1;
				if (slot(6) >= (uint32_t)MissionEntityListCount(ParamWord(node, 0x84)))
					break;
				slot(2) = MissionEntityListIndexWord(ParamWord(node, 0x84), (int)slot(6));
				if (slot(2) == 0)
					continue;
				{
					uint32_t buf[2] = { ParamWord(CommonScriptNode, 0x84), 6 };
					if (Node* const rcv = (Node*)(uintptr_t)slot(2))
						rcv->TriggerGlobalScript(0x216, buf);
				}
	L78B054: // Gate 16 (state 16 entry, per element).
				if (!gate(0x10))
					return;
			}
		}
	L78B104: // Send -10 to Cache+0x290.
		SendScript(ParamNode(CacheScriptNode, 0x290), -10, nullptr);
	L78B132: // Gate 17 (state 17 entry).
		if (!gate(0x11))
			return;
		if (ParamWord(node, 0x7c) == 0)
		{
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -14, nullptr);
	L78B193: // Gate 18 (state 18 entry, inside params7C == 0).
			if (!gate(0x12))
				return;
			{
				float f = 0.01f; // [0x9B342C]
				SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -15, &f);
			}
	L78B1FB: // Gate 19 (state 19 entry, inside params7C == 0).
			if (!gate(0x13))
				return;
			{
				float f = 0.01f; // [0x9B342C]
				SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0xc), -10, &f);
			}
	L78B263: // Gate 20 (state 20 entry, inside params7C == 0).
			if (!gate(0x14))
				return;
		}
	L78B285: // Marker + list clear + Conveyor chain.
		marker(0x1e);
		MissionEntityListClear(ParamWord(node, 0x84));
		if (ParamWord(node, 0x38) == 0x1c)
		{
			slot(7) = (uint32_t)(uintptr_t)findOn(SceneNode(node), "Conveyor");
	L78B2EA: // Gate 21 (state 21 entry, inside params38 == 0x1C).
			if (!gate(0x15))
				return;
			if (slot(7) != 0)
			{
				if (Node* const conv = (Node*)(uintptr_t)slot(7))
					conv->TriggerGlobalScript(0x35d, nullptr);
	L78B331: // Gate 22 (state 22 entry, inside slot7 != 0).
				if (!gate(0x16))
					return;
			}
		}
		if (node)
			node->TriggerGlobalScript(0x35e, nullptr);
	L78B369: // Gate 23 (state 23 entry): any-but-1 falls to pop tail.
		if (!gate(0x17))
			return;
		popTail();
	}

	// Native 0x78D3F0-0x78E80C ret (int3 pad to 0x78E819), thread
	// handler of method 0x369 and the Store target installed by
	// State_790120 for the -13 thread; AddLocal x4: tEntity x4.
	// Purpose: the mission scoring / completion phase machine. Each
	// state gate-checks and then advances the current mission entry
	// of the s_mission_data list at params[0x1C]: it polls the
	// Mission_Entity node, fires TriggerGlobalScript(0x273)
	// notifications carrying the polled entity word at
	// Cache254 params[0x4C], updates the score strings at
	// params[0x30]/[0x34], and drives the mission nodes
	// (Cache params[0x254] children, [0x258], [0x2B0], [0x460],
	// [0x464]) with script sends before parking or sleeping.
	// Structure: entry loads node = current stack node, params =
	// node params, locals = [thread+8]->[4] + localIndex*4 and
	// state = stack state; state > 0x21 -> pop tail
	// (StackSize -= 4 on the 16-bit [+0x34] half, PopFromCallstack).
	// The 33-state jump table @0x78E824 (read from the table
	// dwords) enters each state at its gate; every gate is
	// `if [thread+0x3C] { r = PopFromStackAndSetCurrent(N);
	// r == -1 -> pop tail; r == 1 -> plain ret; }` followed by the
	// state body, and bodies fall through into the next state's
	// gate in native address order (the port keeps the native
	// block order with labels; a few branches jump past a gate into
	// a body, preserved exactly).
	// Callee census (objdump, verified): _86B4B0 x47, gates
	// 0x48E8F0 x30, polls 0x869E80 x26, TriggerGlobalScript
	// 0x86A340 x14, sends 0x869E60 x14, 0x5145F0 x7, 0x4014B0 x6
	// (ReleaseMemory wrapper), 0x62E140 x2, 0x4778D0 x2, and
	// 0x78BF60, 0x48F2E0, 0x48E6A0, 0x48E470, 0x488290 x1 each.
	// List element reads are the native raw [[params+0x1C]+4] /
	// [[Cache+0x460 or 0x464]+4] indexing (Global[290] /
	// Global[65]) modelled with MissionListIndexWords /
	// MissionEntityListIndexWord.
	// Runtime capture (native Win10 x64, unpacked EXE, live base
	// 0x400000): the two 0x273 sites at @0x78E11B/@0x78E191 each
	// hit once after params+0x64 == 0 and params+0x3C == 0x46,
	// both calling 0x86A340 with arg1=0x273 on the SAME receiver
	// (Cache->params+0x254->params+0x4C) and a one-dword buffer
	// holding Cache params+0x460 element 1 / params+0x464 element
	// 2. The ported L78E0D1/L78E125 blocks match that exactly;
	// gate 8 is skipped when thread+0x3C is clear, as modelled.
	// Remaining link: in the captured runs params+0x3C was -1/0
	// (set at L78D4B5 from params+0x38 <- params+0x5C), so the
	// real trigger still needs whoever writes params+0x5C on the
	// mission node; the capture forced 0x46 to reach this path.
	static void Proc_78D3F0(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x78D3F0\n");
		if (!t)
			return;
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		P0GateLog("P078D3F0 entry state=%d p3C=0x%x\n", state,
		          node && node->m_Parameters ? node->m_Parameters[0x3C / sizeof(uint32_t)] : 0);

		//  Native frame registers: ebp = stack node, ebx = its
		//  params, edi = locals base ([thread+8]->[4] + index*4).
		//  The native reloads edi after calls that can change the
		//  frame; the port re-reads the slots through
		//  CurrentLocalSlot at each use for the same reason.
		uint32_t out = 0;      //  poll/scratch word ([esp+0x10..0x18])
		uint32_t strWord = 0;  //  string scratch ([esp+0x10])
		uint32_t listWord = 0;
		Node* receiver = nullptr; //  [esp+0x44] scratch
		int target = 0;

		auto slot = [&](const int index) -> int& { return t->CurrentLocalSlot(index); };
		auto marker = [&](const uint32_t mark) {
			if (node)
				node->_86B4B0(mark);
		};
		auto cacheMarker = [&](const uint32_t mark) {
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(mark);
		};
		auto cache254 = [&]() -> Node* { return ParamNode(CacheScriptNode, 0x254); };
		auto receiver254 = [&]() -> Node* { return ParamNode(cache254(), 0x4c); };
		auto missionWord = [&](const int index, const int word) -> uint32_t {
			uint32_t elem[17] = {};
			MissionListIndexWords(ParamWord(node, 0x1c), index, elem);
			return elem[word];
		};
		auto missionNode = [&](const int index, const int word) -> Node* {
			return (Node*)(uintptr_t)missionWord(index, word);
		};
		auto popTail = [&]() {
			for (int i = 0; i < 4; ++i)
				t->DecrementStackSize();
			t->PopFromCallstack();
		};
		//  Gate @0x48E8F0: returns false when the frame was popped
		//  (-1) or a new frame became current (1, native plain
		//  ret); true to continue the body chain.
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
		//  Owned-string replace (0x4014B0 release + slot store).
		auto replaceParamString = [&](const int offset, const uint32_t value) {
			uint32_t old = ParamWord(node, offset);
			P0GateLog("P078D3F0 replaceParamString off=0x%x old=0x%x val=0x%x str='%s'\n",
			          offset, old, value,
			          value > 0x1000000 ? (const char*)(uintptr_t)value : "(small)");
			ReleaseStringWord_4778D0(old);
			SetParamWord(node, offset, value);
		};
		//  Recurring notification: Cache marker, Entity property poll,
		//  then TriggerGlobalScript(0x273, {list[index]}) on the
		//  receiver (native re-polls between marker and index read).
		auto triggerElem = [&](Node* const rcv, Node* const src, const uint32_t prop,
		                       const uint32_t mark, const uint32_t list) {
			cacheMarker(mark);
			PollEntityProp_869E80(src, prop, out);
			uint32_t args[1] = { MissionEntityListIndexWord(list, (int)out) };
			if (rcv)
				rcv->TriggerGlobalScript(0x273, args);
		};

		if (state < 0 || state > 0x21)
		{
			popTail();
			return;
		}
		//  Jump table @0x78E824: state -> block address.
		switch (state)
		{
		case 0x00: goto L78D427;
		case 0x01: goto L78D474;
		case 0x02: goto L78D4B5;
		case 0x03: goto L78D56C;
		case 0x04: goto L78D5FE;
		case 0x05: goto L78D661;
		case 0x06: goto L78D6EA;
		case 0x07: goto L78D781;
		case 0x08: goto L78E125;
		case 0x09: goto L78E19B;
		case 0x0a: goto L78E1D8;
		case 0x0b: goto L78D91C;
		case 0x0c: goto L78DA18;
		case 0x0d: goto L78E568;
		case 0x0e: goto L78E5B5;
		case 0x0f: goto L78E615;
		case 0x10: goto L78E658;
		case 0x11: goto L78E6A5;
		case 0x12: goto L78DB55;
		case 0x13: goto L78DC50;
		case 0x14: goto L78DD1B;
		case 0x15: goto L78DD68;
		case 0x16: goto L78DDC8;
		case 0x17: goto L78DE0B;
		case 0x18: goto L78DE58;
		case 0x19: goto L78DF68;
		case 0x1a: goto L78E060;
		case 0x1b: goto L78E28F;
		case 0x1c: goto L78E305;
		case 0x1d: goto L78E37C;
		case 0x1e: goto L78E763;
		case 0x1f: goto L78E7B0;
		case 0x20: goto L78E7D2;
		}

	L78D427: //  state 0: arm the frame and reset the mission flags.
		t->AdjustStackSize(4);
		marker(0x26);
		SetParamWord(node, 0xa4, 0);
		SendScript(ParamNode(cache254(), 0x3c), -0x20, nullptr);

	L78D474: //  gate 1, then refresh the previous mission entry.
		if (!gate(1))
			return;
		if ((int32_t)ParamWord(node, 0x38) >= 0)
		{
			uint32_t indexWord = ParamWord(node, 0x38);
			ScriptThread::CurrentScriptNode = node;
			Helper_78BF60(t, &indexWord);
		}

	L78D4B5: //  gate 2: select the mission at params[0x5C].
		if (!gate(2))
			return;
		marker(0xc);
		SetParamWord(node, 0x3c, ParamWord(node, 0x38));
		marker(0xb);
		SetParamWord(node, 0x38, ParamWord(node, 0x5c));
		marker(4);
		PollEntityProp_869E80(missionNode((int)ParamWord(node, 0x5c), 4), 0x1b, out);
		marker(0x1b);
		if (out != 1)
		{
			SetParamWord(node, 0x78, 0);
			goto L78D58E; //  native jmp @0x78D67F, past gate 3
		}
		SetParamWord(node, 0x78, 1);
		SendScript(ParamNode(CacheScriptNode, 0x2b0), -0xb, nullptr);

	L78D56C: //  gate 3
		if (!gate(3))
			return;
	L78D58E:
		marker(4);
		if (missionWord((int)ParamWord(node, 0x38), 2) != 0)
			goto L78D684;
		marker(0xd);
		SetParamWord(node, 0x40, ParamWord(node, 0x38));
		if (ParamWord(node, 0x38) != 1 || ParamWord(node, 0x88) != 0)
			goto L78D620; //  native jne @0x78D5CD/@0x78D5D7, past gate 4
		SendScript(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x8c), -0x11, nullptr);

	L78D5FE: //  gate 4
		if (!gate(4))
			return;

	L78D620:
		{
			uint32_t args[2] = { 0xd, (uint32_t)(uintptr_t)node };
			SendScript(ParamNode(cache254(), 0x1c), -4, args);
		}

	L78D661: //  gate 5
		if (!gate(5))
			return;
		goto L78D7A3;

	L78D684:
		marker(4);
		if (missionWord((int)ParamWord(node, 0x38), 2) != 1)
			goto L78D718;
		{
			uint32_t args[2] = { 0xd, (uint32_t)(uintptr_t)node };
			SendScript(ParamNode(cache254(), 0x1c), -4, args);
		}

	L78D6EA: //  gate 6
		if (!gate(6))
			return;
		goto L78D7A3;

	L78D718:
		marker(4);
		if (missionWord((int)ParamWord(node, 0x38), 2) != 2)
			goto L78D7A3; //  native jne @0x78D73E, past gate 7
		{
			uint32_t args[2] = { 0xc, (uint32_t)(uintptr_t)node };
			SendScript(ParamNode(cache254(), 0x1c), -4, args);
		}

	L78D781: //  gate 7
		if (!gate(7))
			return;

	L78D7A3: //  common mission block: record the mission and
		//  dispatch on its flags.
		marker(4);
		slot(0) = (int)missionWord((int)ParamWord(node, 0x5c), 4);
		marker(0x21);
		SetParamWord(node, 0x90, 1);
		if (ParamWord(node, 0x64) != 0)
			goto L78E22F;
		if ((int32_t)ParamWord(node, 0x3c) == 0x46)
			goto L78E0D1;
		if ((int32_t)ParamWord(node, 0x3c) == -1)
			goto L78DE86;

	L78D7FD:
		marker(4);
		if (missionWord((int)ParamWord(node, 0x3c), 2) == 1 && ParamWord(node, 0x88) != 1)
			goto L78DA43;

	L78D832: //  watch the Mission_Entity at params[0x5C] (property
		//  0xA) against Cache params[0x460].
		PollEntityProp_869E80((Node*)(uintptr_t)slot(0), 0xa, out);
		if ((int32_t)out == -1)
			goto L78D93E;
		listWord = ParamWord(CacheScriptNode, 0x460);
		cacheMarker(0xf8);
		PollEntityProp_869E80((Node*)(uintptr_t)slot(0), 0xa, out);
		if (MissionEntityListIndexWord(listWord, (int)out) == 0)
			goto L78D93E;
		receiver = receiver254();
		triggerElem(receiver, (Node*)(uintptr_t)slot(0), 0xa, 0xf8, listWord);

	L78D91C: //  gate 11
		if (!gate(0xb))
			return;

	L78D93E: //  same watch for property 0xB against Cache params[0x464].
		PollEntityProp_869E80((Node*)(uintptr_t)slot(0), 0xb, out);
		if ((int32_t)out == -1)
			goto L78E49A;
		listWord = ParamWord(CacheScriptNode, 0x464);
		cacheMarker(0xf9);
		PollEntityProp_869E80((Node*)(uintptr_t)slot(0), 0xb, out);
		if (MissionEntityListIndexWord(listWord, (int)out) == 0)
			goto L78E49A; //  native @0x78E496 -> @0x78E49A
		receiver = receiver254();
		triggerElem(receiver, (Node*)(uintptr_t)slot(0), 0xb, 0xf9, listWord);

	L78DA18: //  gate 12
		if (!gate(0xc))
			return;
		goto L78E49A;

	L78DA43: //  Mission_type 1 + params[0x88] set: same watch on
		//  local3 = Mission_Entity of the current mission.
		marker(4);
		slot(3) = (int)missionWord((int)ParamWord(node, 0x3c), 4);
		PollEntityProp_869E80((Node*)(uintptr_t)slot(3), 0xa, out);
		if ((int32_t)out == -1)
			goto L78DB77;
		listWord = ParamWord(CacheScriptNode, 0x460);
		cacheMarker(0xf8);
		PollEntityProp_869E80((Node*)(uintptr_t)slot(3), 0xa, out);
		if (MissionEntityListIndexWord(listWord, (int)out) == 0)
			goto L78DB77;
		receiver = receiver254();
		triggerElem(receiver, (Node*)(uintptr_t)slot(3), 0xa, 0xf8, listWord);

	L78DB55: //  gate 18
		if (!gate(0x12))
			return;

	L78DB77:
		PollEntityProp_869E80((Node*)(uintptr_t)slot(3), 0xb, out);
		if ((int32_t)out == -1)
			goto L78DC76;
		listWord = ParamWord(CacheScriptNode, 0x464);
		cacheMarker(0xf9);
		PollEntityProp_869E80((Node*)(uintptr_t)slot(3), 0xb, out);
		if (MissionEntityListIndexWord(listWord, (int)out) == 0)
			goto L78DC72;
		receiver = receiver254();
		triggerElem(receiver, (Node*)(uintptr_t)slot(3), 0xb, 0xf9, listWord);

	L78DC50: //  gate 19
		if (!gate(0x13))
			return;

	L78DC72:
	L78DC76: //  replace the params[0x34] string with the polled
		//  property 9 of local3.
		PollEntityProp_869E80((Node*)(uintptr_t)slot(3), 9, strWord);
		if (Node* const n = (Node*)(uintptr_t)slot(3))
			n->_86B4B0(9);
		StringCloneSelf_5145F0(strWord);
		marker(0xa);
		replaceParamString(0x34, strWord);
		//  VM boundary @0x78DCBB (jmp *[0x12AE708]); the plaintext
		//  continuation @0x78DCC1 is entered with ecx =
		//  CacheScriptNode (the only reading consistent with the
		//  identical @0x78E50C sequence; the VM's register effects
		//  are not statically decodable).
		{
			Node* const cache258 = ParamNode(CacheScriptNode, 0x258);
			if (ParamWord(cache258, 0x24) == 0)
				goto L78E420;
			slot(1) = (int)ParamWord(cache258, 0x24);
			uint32_t args[1] = { 1 };
			SendScript(cache258, -7, args);
		}

	L78DD1B: //  gate 20
		if (!gate(0x14))
			return;
		SendScript(cache254(), -8, nullptr);

	L78DD68: //  gate 21, then feed local1's property 5 to local2.
		if (!gate(0x15))
			return;
		PollEntityProp_869E80((Node*)(uintptr_t)slot(1), 5, out);
		slot(2) = (int)out;
		if (out == 0)
			goto L78DE2D; //  native je @0x78DDA6, past gates 22/23
		if (Node* const n = (Node*)(uintptr_t)out)
			n->TriggerGlobalScript(0x2ab, nullptr);

	L78DDC8: //  gate 22
		if (!gate(0x16))
			return;
		target = slot(2);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(t, &target);

	L78DE0B: //  gate 23
		if (!gate(0x17))
			return;

	L78DE2D:
		{
			uint32_t args[1] = { (uint32_t)slot(1) };
			SendScript(ParamNode(cache254(), 0x40), -0xa, args);
		}

	L78DE58: //  gate 24
		if (!gate(0x18))
			return;
		goto L78E420;

	L78DE86: //  params[0x3C] == -1: watch local0 property 0xA
		//  against Cache params[0x460].
		PollEntityProp_869E80((Node*)(uintptr_t)slot(0), 0xa, out);
		if ((int32_t)out == -1)
			goto L78DF8A;
		listWord = ParamWord(CacheScriptNode, 0x460);
		cacheMarker(0xf8);
		PollEntityProp_869E80((Node*)(uintptr_t)slot(0), 0xa, out);
		if (MissionEntityListIndexWord(listWord, (int)out) == 0)
			goto L78DF8A;
		receiver = receiver254();
		triggerElem(receiver, (Node*)(uintptr_t)slot(0), 0xa, 0xf8, listWord);

	L78DF68: //  gate 25
		if (!gate(0x19))
			return;

	L78DF8A: //  same for property 0xB against Cache params[0x464].
		PollEntityProp_869E80((Node*)(uintptr_t)slot(0), 0xb, out);
		if ((int32_t)out == -1)
			goto L78E086;
		listWord = ParamWord(CacheScriptNode, 0x464);
		cacheMarker(0xf9);
		PollEntityProp_869E80((Node*)(uintptr_t)slot(0), 0xb, out);
		if (MissionEntityListIndexWord(listWord, (int)out) == 0)
			goto L78E082;
		receiver = receiver254();
		triggerElem(receiver, (Node*)(uintptr_t)slot(0), 0xb, 0xf9, listWord);

	L78E060: //  gate 26
		if (!gate(0x1a))
			return;

	L78E082:
	L78E086: //  replace params[0x34] with polled property 9 of local0.
		PollEntityProp_869E80((Node*)(uintptr_t)slot(0), 9, strWord);
		if (Node* const n = (Node*)(uintptr_t)slot(0))
			n->_86B4B0(9);
		StringCloneSelf_5145F0(strWord);
		marker(0xa);
		replaceParamString(0x34, strWord);
		goto L78E420;

	L78E0D1: //  params[0x3C] == 0x46: notify the first entries of both
		//  entity lists. (The native addresses list element k as
		//  [[list+4]+4] + [Global[65]+0x24]*k dwords, so the
		//  [type+0x24]*4 / *8 scaling at these sites is k = 1 / 2.)
		receiver = receiver254();
		cacheMarker(0xf8);
		{
			uint32_t args[1] = { MissionEntityListIndexWord(ParamWord(CacheScriptNode, 0x460), 1) };
			if (receiver)
				receiver->TriggerGlobalScript(0x273, args);
		}

	L78E125: //  gate 8
		if (!gate(8))
			return;
		receiver = receiver254();
		cacheMarker(0xf9);
		{
			uint32_t args[1] = { MissionEntityListIndexWord(ParamWord(CacheScriptNode, 0x464), 2) };
			if (receiver)
				receiver->TriggerGlobalScript(0x273, args);
		}

	L78E19B: //  gate 9
		if (!gate(9))
			return;
		SendScript(ParamNode(cache254(), 0x2b0), -0xc, nullptr);

	L78E1D8: //  gate 10
		if (!gate(10))
			return;
		//  Native clones the borrowed EXE literal @0x9C73E4
		//  ("Teleport_After_Tutorial") into the params[0x34] slot.
		strWord = PoolStrdup_488290("Teleport_After_Tutorial");
		marker(0xa);
		replaceParamString(0x34, strWord);
		goto L78E420;

	L78E22F: //  params[0x64] != 0 (current mission is type 1).
		if ((int32_t)ParamWord(node, 0x3c) != 0)
			goto L78E35D;
		receiver = receiver254();
		cacheMarker(0xf8);
		{
			uint32_t args[1] = { MissionEntityListIndexWord(ParamWord(CacheScriptNode, 0x460), 1) };
			if (receiver)
				receiver->TriggerGlobalScript(0x273, args);
		}

	L78E28F: //  gate 27
		if (!gate(0x1b))
			return;
		receiver = receiver254();
		cacheMarker(0xf9);
		{
			uint32_t args[1] = { MissionEntityListIndexWord(ParamWord(CacheScriptNode, 0x464), 2) };
			if (receiver)
				receiver->TriggerGlobalScript(0x273, args);
		}

	L78E305: //  gate 28
		if (!gate(0x1c))
			return;
		strWord = PoolStrdup_488290("Teleport_After_Tutorial");
		marker(0xa);
		replaceParamString(0x34, strWord);
		goto L78E3D2;

	L78E35D:
		receiver = receiver254();
		if (receiver)
			receiver->TriggerGlobalScript(0x354, nullptr);

	L78E37C: //  gate 29
		if (!gate(0x1d))
			return;
		strWord = PoolStrdup_488290("");
		marker(0xa);
		replaceParamString(0x34, strWord);

	L78E3D2:
		marker(0x16);
		//  VM boundary @0x78E3E2 (jmp *[0x12AED44]); continuation
		//  @0x78E3E8 (junk pop esp) clones "" into params[0x34]
		//  (edx = &slot survives the VM block).
		strWord = PoolStrdup_488290("");
		marker(0xa);
		replaceParamString(0x34, strWord);
		goto L78E420;

	L78E420: //  score string from the current mission's entity, then
		//  notify Cache254 params[0x3C] (native splits this block
		//  around the 0x78E49A chain: @0x78E491 jmp 0x78E6BF).
		marker(4);
		{
			Node* const e4 = missionNode((int)ParamWord(node, 0x38), 4);
			PollEntityProp_869E80(e4, 7, out);
			if (e4)
				e4->_86B4B0(7);
		}
		if (out != 0)
			out = PoolStrdup_488290((const char*)(uintptr_t)out);
		goto L78E6BF;

	L78E49A: //  replace params[0x34] with polled property 9 of local0,
		//  then (mission type 1 only) notify Cache params[0x258].
		PollEntityProp_869E80((Node*)(uintptr_t)slot(0), 9, strWord);
		if (Node* const n = (Node*)(uintptr_t)slot(0))
			n->_86B4B0(9);
		StringCloneSelf_5145F0(strWord);
		marker(0xa);
		replaceParamString(0x34, strWord);
		marker(4);
		if (missionWord((int)ParamWord(node, 0x3c), 2) != 1)
			goto L78E420;
		{
			Node* const cache258 = ParamNode(CacheScriptNode, 0x258);
			if (ParamWord(cache258, 0x24) == 0)
				goto L78E420;
			slot(1) = (int)ParamWord(cache258, 0x24);
			uint32_t args[1] = { 1 };
			SendScript(cache258, -9, args);
		}

	L78E568: //  gate 13
		if (!gate(0xd))
			return;
		SendScript(cache254(), -8, nullptr);

	L78E5B5: //  gate 14: feed local1's property 5 to local2.
		if (!gate(0xe))
			return;
		PollEntityProp_869E80((Node*)(uintptr_t)slot(1), 5, out);
		slot(2) = (int)out;
		if (out == 0)
			goto L78E67A; //  native je @0x78E5F3, past gates 15/16
		if (Node* const n = (Node*)(uintptr_t)out)
			n->TriggerGlobalScript(0x2ab, nullptr);

	L78E615: //  gate 15
		if (!gate(0xf))
			return;

	L78E637:
		target = slot(2);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(t, &target);

	L78E658: //  gate 16
		if (!gate(0x10))
			return;

	L78E67A:
		{
			uint32_t args[1] = { (uint32_t)slot(1) };
			SendScript(ParamNode(cache254(), 0x40), -0xa, args);
		}

	L78E6A5: //  gate 17
		if (!gate(0x11))
			return;
		goto L78E420;

	L78E6BF:
		marker(9);
		replaceParamString(0x30, out);
		{
			Node* const rcv = ParamNode(cache254(), 0x3c);
			marker(4);
			Node* const e4 = missionNode((int)ParamWord(node, 0x38), 4);
			PollEntityProp_869E80(e4, 0x19, out);
			if (e4)
				e4->_86B4B0(0x19);
			uint32_t args[1] = { out };
			SendScript(rcv, -0x21, args);
		}

	L78E763: //  gate 30
		if (!gate(0x1e))
			return;
		{
			Node* const rcv = receiver254();
			uint32_t args[1] = { (uint32_t)(uintptr_t)node };
			if (rcv)
				rcv->TriggerGlobalScript(0x273, args);
		}

	L78E7B0: //  gate 31
		if (!gate(0x1f))
			return;
		goto L78E7EC;

	L78E7D2: //  gate 32
		if (!gate(0x21))
			return;

	L78E7EC: //  sleep tail: park at state 0x20 with no frame wait.
		g_P0MissionCascadeParked = true;
		t->SetCurrentStackState(0x20);
		t->SetSleepTime(-1.0f, false);
	}

	// Native 0x78A540-0x78A7A0 ret (jump table @0x78A7A4),
	// thread handler of method 0x36A and the Store target
	// installed by State_78E8B0; AddLocal x1 null type.
	// Purpose: the post-mission-list phase machine. State 0
	// reads the current s_mission_data entry's Mission_type
	// (word2 at params[0x38] index): type 0 sends -2 (args
	// &index) to MasterControl params[0x14] then runs the
	// gate1/trigger357/gate2 chain into the state-2 body;
	// type 2 sends -2 then gate3/trigger357/gate4 to the
	// sleep tail; any other type sleeps immediately.
	// trigger357 fires TriggerGlobalScript(0x357) on the
	// Cache params[0x388] node with args &{MasterControl
	// params[0x14] node's params[0x04] word}. The state-2
	// body zeroes params[0x58]/[0x60] (markers 0x13/0x15)
	// and writes Cache+0x258 params[0xFC] = (params[0x38]
	// == 0xC) (marker 0x2E on that node), then parks at
	// state 5 (SetSleepTime(-1)). States 5/6 gate(6) to the
	// same sleep tail; default pops the frame
	// (PopFromCallstack @48E470, no stack-size decrement).
	// Structure follows Proc_78D3F0: gate(n) is
	// PopFromStackAndSetCurrent when [thread+0x3C] is set
	// (-1 -> pop tail, 1 -> plain ret), bodies fall through
	// gate labels in native address order (REA pseudocode
	// ev_bd3466cd-session + objdump verified).
	static void Proc_78A540(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x78A540\n");
		if (!t)
			return;
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto marker = [&](const uint32_t mark) {
			if (node)
				node->_86B4B0(mark);
		};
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
			g_P0MissionStartParked = true;
			t->SetCurrentStackState(5);
			t->SetSleepTime(-1.0f, false);
		};
		auto trigger357 = [&]() {
			Node* const inner = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x14);
			uint32_t word = ParamWord(inner, 0x4);
			if (Node* const recv = ParamNode(CacheScriptNode, 0x388))
				recv->TriggerGlobalScript(0x357, &word);
		};
		auto sendMinus2 = [&]() {
			uint32_t indexWord = ParamWord(node, 0x38);
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x14), -2, &indexWord);
		};
		auto missionType = [&]() -> uint32_t {
			uint32_t elem[17] = {};
			MissionListIndexWords(ParamWord(node, 0x1c), (int)ParamWord(node, 0x38), elem);
			return elem[2];
		};

		switch (state)
		{
		case 1:
			goto L78A686;
		case 2:
			goto L78A6DA;
		case 3:
			goto L78A5E4;
		case 4:
			goto L78A638;
		case 5:
		case 6:
			goto L78A75E;
		case 0:
			break;
		default:
			t->PopFromCallstack();
			return;
		}

		// State 0 body.
		marker(4);
		if (missionType() == 0)
			goto L78A662;
		marker(4);
		if (missionType() != 2)
		{
			sleepTail();
			return;
		}
		sendMinus2();
		goto L78A5E4;

	L78A662: // type 0: send -2, gate1, trigger357, gate2 chain
		sendMinus2();
	L78A686: // gate 1 (case 1 entry)
		if (!gate(1))
			return;
		trigger357();
	L78A6DA: // gate 2 (case 2 entry)
		if (!gate(2))
			return;
		// State 2 body.
		marker(0x13);
		SetParamWord(node, 0x58, 0);
		marker(0x15);
		SetParamWord(node, 0x60, 0);
		{
			Node* const cache258 = ParamNode(CacheScriptNode, 0x258);
			if (cache258)
				cache258->_86B4B0(0x2e);
			SetParamWord(cache258, 0xfc, ParamWord(node, 0x38) == 0xc ? 1 : 0);
		}
		sleepTail();
		return;

	L78A5E4: // gate 3 (case 3 entry)
		if (!gate(3))
			return;
		trigger357();
	L78A638: // gate 4 (case 4 entry)
		if (!gate(4))
			return;
		sleepTail();
		return;

	L78A75E: // gate 6 (cases 5/6 entry)
		if (!gate(6))
			return;
		sleepTail();
	}

	// Native 0x78A3C0 (local-only proc, AddLocal x1: tNUMBER;
	// jump table @0x78A52C states 0..3 -> 78A3EC, 78A48D,
	// 78A4B5, 78A4B5), 0x78A3C0-0x78A52B ret. Purpose: arm the
	// Cache314 node's property 0x28 fade (setter 1.0f at
	// [0x9B33EC], then send -4 {Cache314 word, 0.3f [0x9B74EC]}
	// to Cache254 params[0x60]) when that node IsDisabled
	// (0x88C8D0), then run a 0.3 float timer in local0 that
	// frame-waits (state=2, [thread+0x30] = frame counter +1
	// by the SceneTimeSynced-after bit) until it expires
	// (local0 -= RealTimePassed [0xA3DCC0] at gate 3) and pops
	// (decw [thread+0x34] StackSize -= 1, PopFromCallstack).
	// Gate 1 (post-arm) seeds local0 = 0.3f. Same shape as
	// Proc_78B410's timer tails.
	static void Proc_78A3C0(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x78A3C0\n");
		if (!t)
			return;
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
		auto frameWaitTail = [&]() {
			t->SetCurrentStackState(2);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		switch (state)
		{
		case 1:
			goto Gate1;
		case 2:
		case 3:
			goto Gate3;
		case 0:
			break;
		default:
			popTail();
			return;
		}
		// State 0 body.
		t->AdjustStackSize(1);
		{
			Node* const node314 = ParamNode(CacheScriptNode, 0x314);
			bool disabled = false;
			if (node314)
				node314->IsDisabled(&disabled);
			if (!disabled)
			{
				popTail();
				return;
			}
			const float one = 1.0f;
			node314->CallPropertySetter(0x28, &one);
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x314), 0x3e99999au };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60), -4, buf);
		}
	Gate1:
		if (!gate(1))
			return;
		reinterpret_cast<float&>(t->CurrentLocalSlot(0)) = 0.3f;
		frameWaitTail();
		return;
	Gate3:
		if (!gate(3))
			return;
		{
			float& timer = reinterpret_cast<float&>(t->CurrentLocalSlot(0));
			timer -= Scene::RealTimePassed;
			if (timer <= 0.0f)
			{
				popTail();
				return;
			}
		}
		frameWaitTail();
	}

	// Proc_78B410 (local-only, AddLocal x1: tNUMBER): thread
	// handler @0x78B410 (Ghidra pseudocode this session; the
	// ~0x1990-byte census range covers the following helpers,
	// already ported). Switch on state: 0 arms local0 (float
	// timer) via Adjust(1), CallPropertySetter(0x28, {1.0f}) on
	// this node, sets CurrentScriptNode=CommonScriptNode and
	// runs Helper_62E110 on the Cache+0x314 word, then falls
	// into gate 1; 1 -> gate1, marker(0x3F) on MasterControl,
	// its params+0x110=1, 0x35F trigger on this node, gate2;
	// 2 -> gate2, send -15 to this node; 3 -> gate3,
	// local0=0.2, frame-wait tail at state 4; 4/5 -> gate5,
	// local0 -= RealTimePassed, frame-wait at state 4 (or 6
	// when expired); 6/7 -> gate7, state 8 frame-wait;
	// 8/9 -> gate9, GetScene, TriggerScript(0x47,0x4C) on this
	// node; 10 -> gate10, when params+0x80 != 0 send -5
	// {Cache+0x314 word, 0.3f} to MasterControl+0x60 node,
	// gate11, marker(0x1D), params+0x80=0; then Store
	// (Proc_78B410,-1,Proc_788520) and gate12 into the default
	// pop tail (StackSize -= 1, PopFromCallstack). Frame-wait
	// tail (LAB_78B5FC): WaitForFrame = (scene-time-synced ?
	// TotalFrames : NewFrameNumber) + 1.
	static void Proc_78B410(ScriptThread* t)
	{
		Trace("[master_mission_ctrl] thread 0x78B410\n");
		if (!t)
			return;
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
		auto frameWaitTail = [&]() {
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		switch (state)
		{
		case 1:
			goto Gate1;
		case 2:
			goto Gate2;
		case 3:
			goto Gate3;
		case 4:
		case 5:
			goto Gate5;
		case 6:
		case 7:
			goto Gate7;
		case 8:
		case 9:
			goto Gate9;
		case 10:
		case 11:
			goto Gate10Top;
		case 12:
			goto Gate12;
		case 0:
			break;
		default:
			popTail();
			return;
		}

		// State 0 body.
		t->AdjustStackSize(1);
		{
			float one = 1.0f;
			if (node)
				node->CallPropertySetter(0x28, &one);
		}
		{
			uint32_t word314 = ParamWord(CacheScriptNode, 0x314);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, (int*)&word314);
			ScriptThread::CurrentScriptNode = node;
		}
	Gate1:
		if (!gate(1))
			return;
		if (Node* const cache254 = ParamNode(CacheScriptNode, 0x254))
			cache254->_86B4B0(0x3f);
		SetParamWord(ParamNode(CacheScriptNode, 0x254), 0x110, 1);
		if (node)
			node->TriggerGlobalScript(0x35f, nullptr);
	Gate2:
		if (!gate(2))
			return;
		SendScript(node, -15, nullptr);
	Gate3:
		if (!gate(3))
			return;
		reinterpret_cast<float&>(t->CurrentLocalSlot(0)) = 0.2f;
		t->SetCurrentStackState(4);
		frameWaitTail();
		return;
	Gate5:
		if (!gate(5))
			return;
		{
			float& timer = reinterpret_cast<float&>(t->CurrentLocalSlot(0));
			timer -= Scene::RealTimePassed;
			if (timer <= 0.0f)
			{
				t->SetCurrentStackState(6);
				frameWaitTail();
				return;
			}
		}
		t->SetCurrentStackState(4);
		frameWaitTail();
		return;
	Gate7:
		if (!gate(7))
			return;
		t->SetCurrentStackState(8);
		frameWaitTail();
		return;
	Gate9:
		if (!gate(9))
			return;
		SceneNode(node);
		if (node)
			node->TriggerScript(0x47, 0x4c, nullptr);
	Gate10Top:
		if (state != 11 && !gate(10))
			return;
		if (ParamWord(node, 0x80) != 0 || state == 11)
		{
			if (state != 11)
			{
				uint32_t args[2] = { ParamWord(CacheScriptNode, 0x314), 0x3e99999a };
				SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60), -5, args);
			}
			if (!gate(11))
				return;
			if (node)
				node->_86B4B0(0x1d);
			SetParamWord(node, 0x80, 0);
		}
		t->StoreMethodInformation(&Proc_78B410, -1, &Proc_788520,
		                          node, (Scriptbaked*)GlobalScriptsArray[194]);
	Gate12:
		if (!gate(12))
			return;
		popTail();
	}

	// Native 0x78C720-0x78CD9E ret, int3 pad to 0x78CDA0
	// (helper called only from State_78CDA0 below with
	// (thread, &out); edi = CurrentScriptNode ([0xA3B75C]) kept
	// in a register throughout, esi = its params, ebp+8 =
	// thread, ebp+0xC = out). Purpose: build the s_mission_data
	// list in CurrentScriptNode params[0x1C] from Common
	// params[0x2C4] / Cache params[0x450], then signal the
	// install in the caller. Fresh census (objdump): _86B4B0
	// x28 (markers on edi except the three 0xF4 sites on
	// CacheScriptNode [0xA3B58C]: pre-LoopB, body top, after
	// each increment), PerformOperation (vtable+0x44) x5
	// (op3 clear x3: list290 params[0x1C] via Global[290]
	// @0x78C786, p word16 via Global[65] @0x78C8BC, tmp via
	// Global[65] @0x78CBF2; op9 push x2: Loop-A clone into
	// list290 @0x78C8E6, Loop-B child into tmp @0x78CB43),
	// 0x869E80 polls x5, 0x8718D0 ListDelete x2 (dest word15
	// @0x78CB8E, tmp epilogue @0x78CD93), and x1 each:
	// 0x87AE70 Global[277] ReturnNew (p), 0x4C8A50 Global[65]
	// ReturnNew (tmp), 0x4778D0 ReleaseMemory (p word12),
	// 0x86A0E0 HasProperty, 0x86A6A0 property 0xB43 poll,
	// 0x8717D0 ListClone (dest word15 self-clone), 0x88C570
	// GetScene, 0x88EB60 FindNode_Impl, 0x87AE10 Global[277]
	// Delete (p epilogue). No saved-callstack bails inside:
	// *out=1 is written only at the very end, when
	// [thread+0x3C] == 0.
	// 0x86A0E0 verdict: entry is jmp *[0x12B085C] (6 bytes);
	// the slot dword read from the image is 0x01313AF0 (a
	// .securom VM block). The @+6 continuation @0x86A0E6 is
	// NOT a plaintext body (unlike StructType::Clone @87AD80
	// -> @87AD96): it decodes as the SecuROM sled
	// movl $0x27D,[0x131BA7D]; jmp 0x12C423C (.securom), so
	// there is no decodable continuation. The repo equivalent
	// is used instead, exactly as load_ctrl's Helper_747FA0
	// uses it for the same thunk ("Sub_Map"): Entity::
	// HasProperty @0x86A0E0 (Entity.h:57, Entity.cpp:190:
	// *args = m_ScriptEntity->HasPropertyId(
	// GetPropertyIdByName(args[1]))). Arg setup verified at
	// @0x78CAF0-78CAFD: ecx = the child node ([E+0x44] walk,
	// sibling [child+0x34]), the single stack arg points at
	// {out, "m_condition" @0x9C73D8} (buf[1] written at
	// 0x78CAF5, out tested at 0x78CB06) -- the repo method's
	// {out, name} shape on the child receiver.
	// Loops (params[0x50] is the loop index i throughout;
	// list element reads/writes are raw [[list+4]+4] +
	// i*[type+0x24] in native and go through the MissionList*/
	// MissionEntityList* op10/op11/op5 modelling above):
	//  Loop A (i <= CommonScriptNode params[0x2C4], count
	//  reloaded per iteration; entered only when count >= 0):
	//  p words 3=1, 4=0, 5=0, 6=0, 7=0, 8=0, 9=-1, 10=0,
	//  11=0.0f (xorps), 13=0, 14=-1 (words 0/1/2/15 stay as
	//  ReturnNew'd: zero / empty list); word12 string =
	//  ReleaseMemory(old) then an owned copy of ""
	//  ([0x9B3356] literal + the inline 0x488290-pattern
	//  allocator strdup @0x78C82B-78C882); clear p word16;
	//  marker(4); op9 deep-clone push of p; marker(0x11); i++.
	//  Loop B over CacheScriptNode params[0x450]
	//  list(entity) elements E (count = [list+8]/elemSize,
	//  recomputed after each increment): when E != 0, dest
	//  word4=E and polls 0x869E80 on E for props
	//  0/4/0xC/8/0x1A -> dest words 0/7/8/2/14 (each fill
	//  preceded by marker(4)); then walk E's children
	//  (first-child +0x44, sibling +0x34): HasProperty
	//  ("m_condition") and, on a hit, prop 0xB43 poll
	//  (0x86A6A0) != -1 -> op9 push the child into tmp.
	//  Every iteration (including E == 0, which jumps
	//  straight to @0x78CB63) then runs: marker(4);
	//  ListDelete(&dest word15); dest word15 = tmp;
	//  ListClone(&dest word15, &dest word15) (the new list
	//  replaces the slot, leaving tmp's old list object
	//  solely in tmp); op3 clear tmp; marker(0x11); i++.
	//  Loop C scans list290 for the first i with word2==2,
	//  word0==1 and i != 2 (marker(4) before each word read,
	//  marker(0x11)+increment+marker(4) on a miss) ->
	//  marker(0x17), params[0x68] = i.
	//  Tail: marker(0x13)/params[0x58]=0, marker(0xC)/
	//  params[0x3C]=-1, marker(0xB)/params[0x38]=-1,
	//  marker(0x1F)/params[0x88]=0; GetScene + FindNode_Impl
	//  ("SubtitleHud" @0x9C4D50) on edi -> marker(0x23) ->
	//  params[0x98]; if [thread+0x3C] == 0: *out = 1; Struct
	//  Delete p, ListDelete tmp.
	static void Helper_78C720(ScriptThread* t, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		auto marker = [&](const uint32_t mark) {
			node->_86B4B0(mark);
		};
		auto cacheMarkerF4 = [&]() {
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xf4);
		};
		int pSlot = 0;
		uint32_t* const p = MissionDataNew(pSlot);
		uint32_t tmpWord = 0;
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
				listType->ReturnNew(&tmpWord);
		}
		marker(4);
		MissionListClear(ParamWord(node, 0x1c));
		marker(0x11);
		SetParamWord(node, 0x50, 0);
		if ((int32_t)ParamWord(CommonScriptNode, 0x2c4) >= 0)
		{
			do
			{
				if (p)
				{
					p[3] = 1;
					p[4] = 0;
					p[5] = 0;
					p[6] = 0;
					p[7] = 0;
					p[8] = 0;
					p[9] = 0xffffffff;
					p[10] = 0;
					const float zero = 0.0f;
					p[11] = *reinterpret_cast<const uint32_t*>(&zero);
					ReleaseStringWord_4778D0(p[12]);
					p[12] = PoolStrdup_488290("");
					p[13] = 0;
					p[14] = 0xffffffff;
					MissionEntityListClear(p[16]);
				}
				marker(4);
				MissionListPushClone(ParamWord(node, 0x1c), p);
				marker(0x11);
				SetParamWord(node, 0x50, ParamWord(node, 0x50) + 1);
			} while ((int32_t)ParamWord(node, 0x50) <= (int32_t)ParamWord(CommonScriptNode, 0x2c4));
		}
		marker(0x11);
		SetParamWord(node, 0x50, 0);
		cacheMarkerF4();
		if ((int32_t)ParamWord(node, 0x50) <= MissionEntityListCount(ParamWord(CacheScriptNode, 0x450)) - 1)
		{
			do
			{
				cacheMarkerF4();
				const int index = (int)ParamWord(node, 0x50);
				const uint32_t eWord = MissionEntityListIndexWord(ParamWord(CacheScriptNode, 0x450), index);
				uint32_t dest[17] = {};
				MissionListIndexWords(ParamWord(node, 0x1c), index, dest);
				if (eWord != 0)
				{
					Node* const eNode = (Node*)(uintptr_t)eWord;
					marker(4);
					dest[4] = eWord;
					uint32_t outWord = 0;
					marker(4);
					PollEntityProp_869E80(eNode, 0, outWord);
					dest[0] = outWord;
					marker(4);
					PollEntityProp_869E80(eNode, 4, outWord);
					dest[7] = outWord;
					marker(4);
					PollEntityProp_869E80(eNode, 0xc, outWord);
					dest[8] = outWord;
					marker(4);
					PollEntityProp_869E80(eNode, 8, outWord);
					dest[2] = outWord;
					marker(4);
					PollEntityProp_869E80(eNode, 0x1a, outWord);
					dest[14] = outWord;
					for (Node* child = eNode->m_FirstChild; child; child = child->m_NextSibling)
					{
						int ga[2] = { 0, (int)(uintptr_t)"m_condition" };
						if (child->m_ScriptEntity)
							child->HasProperty(ga);
						if (ga[0] == 0)
							continue;
						uint32_t pollWord = 0xffffffff;
						if (child->m_ScriptEntity)
							child->GetScriptEntityPropertyValue(0xb43, (uint8_t*)&pollWord);
						if ((int32_t)pollWord != -1)
							MissionEntityListPushWord(tmpWord, (uint32_t)(uintptr_t)child);
					}
				}
				marker(4);
				MissionEntityListDeleteWord(dest[15]);
				dest[15] = tmpWord;
				MissionEntityListCloneSelf(dest[15]);
				MissionEntityListClear(tmpWord);
				MissionListAssignWords(ParamWord(node, 0x1c), index, dest);
				marker(0x11);
				SetParamWord(node, 0x50, ParamWord(node, 0x50) + 1);
				cacheMarkerF4();
			} while ((int32_t)ParamWord(node, 0x50) <= MissionEntityListCount(ParamWord(CacheScriptNode, 0x450)) - 1);
		}
		marker(0x11);
		SetParamWord(node, 0x50, 0);
		marker(4);
		if ((int32_t)ParamWord(node, 0x50) <= MissionListCount(ParamWord(node, 0x1c)) - 1)
		{
			for (;;)
			{
				const int index = (int)ParamWord(node, 0x50);
				marker(4);
				uint32_t elem[17] = {};
				MissionListIndexWords(ParamWord(node, 0x1c), index, elem);
				bool found = false;
				if (elem[2] == 2)
				{
					marker(4);
					uint32_t elemAgain[17] = {};
					MissionListIndexWords(ParamWord(node, 0x1c), index, elemAgain);
					if (elemAgain[0] == 1 && index != 2)
					{
						marker(0x17);
						SetParamWord(node, 0x68, (uint32_t)index);
						found = true;
					}
				}
				if (found)
					break;
				marker(0x11);
				SetParamWord(node, 0x50, ParamWord(node, 0x50) + 1);
				marker(4);
				if ((int32_t)ParamWord(node, 0x50) > MissionListCount(ParamWord(node, 0x1c)) - 1)
					break;
			}
		}
		marker(0x13);
		SetParamWord(node, 0x58, 0);
		marker(0xc);
		SetParamWord(node, 0x3c, 0xffffffff);
		marker(0xb);
		SetParamWord(node, 0x38, 0xffffffff);
		marker(0x1f);
		SetParamWord(node, 0x88, 0);
		uint32_t foundWord = 0;
		if (Node* const scene = SceneNode(node))
		{
			int fa[2] = { 0, (int)(uintptr_t)"SubtitleHud" };
			scene->FindNode_Impl(fa);
			foundWord = (uint32_t)fa[0];
		}
		marker(0x23);
		SetParamWord(node, 0x98, foundWord);
		if (!t->HasSavedCallStack() && out)
			*out = 1;
		MissionDataDelete(pSlot);
		MissionEntityListDeleteWord(tmpWord);
	}

	// Native 0x78CDA0 (method id 0x13B, thread Proc_789900),
	// 0x78CDA0-0x78CDF8 (tail jmp), int3 pad to 0x78CE00.
	// Pushes re-verified @0x78CDA0-0x78CDF8: esi =
	// CurrentScriptNode ([0xA3B75C]), edi = its params
	// ([esi+0x18]); push 0xC, ecx=esi, call _86B4B0;
	// [edi+0x3C] = -1; edi = thread (reloaded from the stack
	// slot); lea of that same thread-argument slot pushed as
	// Helper_78C720's &out (the slot-aliasing trick of
	// master_control's State_72C580 / load_ctrl's State_74C2A0:
	// the tested word holds the thread pointer on every path
	// the helper does not write 1 over it, so it is seeded
	// with the thread word below); CurrentScriptNode
	// re-stored (mov [0xA3B75C],esi @0x78CDC5) before the
	// helper call; if the out word != 0: pushes at
	// @0x78CDDB-0x78CDED are GlobalScriptsArray[194]
	// ([0xA3BAAC]), esi (the entry CurrentScriptNode),
	// $0x788520, $0x789900 with ecx=edi (thread) ->
	// StoreMethodInformation via the 0x48CE10 phase-0 wrapper:
	// (Proc_789900, 0, Proc_788520, CurrentScriptNode,
	// GlobalScriptsArray[194]); DecreaseStateMessageCount
	// (0x48CD50) tail jmp either way.
	static void State_78CDA0(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78CDA0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xc);
		SetParamWord(node, 0x3c, 0xffffffff);
		uint32_t outWord = (uint32_t)(uintptr_t)t;
		ScriptThread::CurrentScriptNode = node;
		Helper_78C720(t, &outWord);
		if (t)
		{
			if (outWord != 0)
			{
				t->StoreMethodInformation(&Proc_789900, 0, &Proc_788520,
				                          node,
				                          (Scriptbaked*)GlobalScriptsArray[194]);
			}
			t->DecreaseStateMessageCount();
		}
	}

	// Native 0x789B70 (method id 0x1A0, thread Proc_789900),
	// 0x789B70-0x789C0F ret, int3 pad to 0x789C10. Callees:
	// TriggerGlobalScript (0x86A340) x1, Decrease tail. Logic:
	// args word 0x16 -> buf = {Cache params[0x5A8] word + 0x4D,
	// 1, -1.0f ([0x9B3364]), 0}; args word 0x17 -> buf word0 =
	// Cache params[0x5A8] word + 0x49 (same buf shape);
	// TriggerGlobalScript(0x231, buf) on Cache params[0x264] node
	// params[0x48]; DecreaseStateMessageCount.
	static void State_789B70(ScriptThread* t, void* args)
	{
		Trace("[master_mission_ctrl] state 0x789B70\n");
		const uint32_t arg0 = ArgWord(args);
		if (arg0 == 0x16 || arg0 == 0x17)
		{
			const float negOne = -1.0f;
			uint32_t buf[4] = { ParamWord(CacheScriptNode, 0x5a8) + (arg0 == 0x16 ? 0x4d : 0x49),
				1, *reinterpret_cast<const uint32_t*>(&negOne), 0 };
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x48))
				target->TriggerGlobalScript(0x231, buf);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x78BC50-0x78BF52 ret, int3 pad to 0x78BF60
	// (helper called from State_78CE00 with (thread, &buf)
	// where buf[0] is the args node word; REA/Ghidra
	// pseudocode ev_ (file-offset 0x38BC50) + objdump).
	// Purpose: tell the Cache264 params[0x2C] node (method
	// 0x207) how to launch the mission named by the args
	// node's property 0x7FE words: resolve the mission index
	// (prop 0x7FE on the args node) in the params[0x1C]
	// list290; when its Mission_type word2 == 1, poll
	// property 0x1B (0x869E80) on its Mission_Entity word4,
	// else jump straight to the prop-0x7FF selection. The
	// 0x207 buffer is {argsNode, tag, word}: tag is 0xE when
	// word2==1 and poll 0x1B != 0, 0 when word2==1 and
	// poll 0x1B == 0, 1 otherwise; word is the mission's
	// word8 (Mission_start_submap, list290 re-read by a
	// fresh prop-0x7FE poll) when the first prop-0x7FF poll
	// is -1, else a second prop-0x7FF poll on the args node.
	// Markers (0x4 on the current node) precede the first
	// 0x7FE poll, the word2==1 re-poll, and each word8-path
	// re-poll. List290 element reads are raw
	// [[list+4]+4] struct-pointer words in native; modelled
	// through MissionListIndexWords (op10) as elsewhere.
	static void Helper_78BC50(ScriptThread* t, uint32_t* argSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		Node* const argNode = argSlot ? (Node*)(uintptr_t)*argSlot : nullptr;
		auto pollArg = [&](const uint32_t propId) -> uint32_t {
			uint32_t outWord = 0;
			if (argNode && IsRegisteredNode(argNode) && argNode->m_ScriptEntity)
				argNode->GetScriptEntityPropertyValue((const int)propId, (uint8_t*)&outWord);
			return outWord;
		};
		auto elemWord = [&](const uint32_t index, const int wordIndex) -> uint32_t {
			uint32_t elem[17] = {};
			MissionListIndexWords(ParamWord(node, 0x1c), (int)index, elem);
			return elem[wordIndex];
		};
		auto trigger207 = [&](const uint32_t tag, const uint32_t word) {
			uint32_t buf[3] = { (uint32_t)(uintptr_t)argNode, tag, word };
			if (Node* const receiver = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x2c))
				receiver->TriggerGlobalScript(0x207, buf);
		};
		node->_86B4B0(4);
		uint32_t tag = 0;
		if (elemWord(pollArg(0x7fe), 2) == 1)
		{
			node->_86B4B0(4);
			const uint32_t index = pollArg(0x7fe);
			uint32_t poll1B = 0;
			PollEntityProp_869E80((Node*)(uintptr_t)elemWord(index, 4), 0x1b, poll1B);
			if (poll1B != 0)
			{
				tag = 0xe;
				if ((int32_t)pollArg(0x7ff) == -1)
				{
					node->_86B4B0(4);
					trigger207(tag, elemWord(pollArg(0x7fe), 8));
					return;
				}
				trigger207(tag, pollArg(0x7ff));
				return;
			}
			tag = 0;
			if ((int32_t)pollArg(0x7ff) == -1)
			{
				node->_86B4B0(4);
				trigger207(tag, elemWord(pollArg(0x7fe), 8));
				return;
			}
		}
		else
		{
			tag = 1;
			if ((int32_t)pollArg(0x7ff) == -1)
			{
				node->_86B4B0(4);
				trigger207(tag, elemWord(pollArg(0x7fe), 8));
				return;
			}
		}
		trigger207(tag, pollArg(0x7ff));
	}

	// Native 0x78CE00 (method id 0x206, thread Proc_789900),
	// 0x78CE00-0x78D00D (rets at 0x78CF97 / 0x78D00D), next
	// function 0x78D010 (objdump). Purpose: gate the mission
	// launch on the current mission's flags: bail to the
	// Decrease tail when the scene word at +0x5C == 1; else
	// resolve the args node's mission (prop 0x7FE) -- when
	// its Mission_open word6 == 1, or when the re-polled
	// mission has Mission_complete word5 == 1 and a second
	// re-polled mission has Mission_type word2 == 1, hand
	// off to Helper_78BC50 (when the third poll's mission
	// word6 == 1) or fire TriggerGlobalScript(0x200, {args
	// node}) on the Cache264 params[0x2C] node; that path
	// then enables the args node's parent under Common
	// (Helper_62E110). When the word5/word2 tests fail,
	// fire 0x200 the same way and, unless params[0x88] is
	// set, disable the parent (Helper_62E140). Saved-
	// callstack bails go to the Decrease tail. Markers
	// (0x4 on the current node): before the first poll,
	// before the second/third polls, and at the hand-off.
	static void State_78CE00(ScriptThread* t, void* args)
	{
		Trace("[master_mission_ctrl] state 0x78CE00\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		{
			Node* const scene = SceneNode(node);
			uint32_t sceneWord = 0;
			if (scene)
				sceneWord = *reinterpret_cast<const uint32_t*>(reinterpret_cast<const char*>(scene) + 0x5c);
			if (sceneWord == 1)
			{
				t->DecreaseStateMessageCount();
				return;
			}
		}
		Node* const argNode = (Node*)(uintptr_t)ArgWord(args);
		auto poll7FE = [&]() -> uint32_t {
			uint32_t outWord = 0;
			if (argNode && IsRegisteredNode(argNode) && argNode->m_ScriptEntity)
				argNode->GetScriptEntityPropertyValue((const int)0x7fe, (uint8_t*)&outWord);
			return outWord;
		};
		auto elemWord = [&](const uint32_t index, const int wordIndex) -> uint32_t {
			uint32_t elem[17] = {};
			MissionListIndexWords(ParamWord(node, 0x1c), (int)index, elem);
			return elem[wordIndex];
		};
		auto parentWord = [&]() -> uint32_t {
			return (argNode && IsRegisteredNode(argNode) && argNode->m_Parent)
				? (uint32_t)(uintptr_t)argNode->m_Parent : 0;
		};
		auto trigger200 = [&]() {
			uint32_t buf[1] = { ArgWord(args) };
			if (Node* const receiver = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x2c))
				receiver->TriggerGlobalScript(0x200, buf);
		};
		node->_86B4B0(4);
		bool handoff = elemWord(poll7FE(), 6) == 1;
		if (!handoff)
		{
			node->_86B4B0(4);
			const uint32_t index2 = poll7FE();
			node->_86B4B0(4);
			const uint32_t index3 = poll7FE();
			if (elemWord(index2, 5) != 1 || elemWord(index3, 2) != 1)
			{
				trigger200();
				if (t->HasSavedCallStack() || ParamWord(node, 0x88) != 0)
				{
					t->DecreaseStateMessageCount();
					return;
				}
				int slot = (int)parentWord();
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(t, &slot);
				t->DecreaseStateMessageCount();
				return;
			}
		}
		node->_86B4B0(4);
		if (elemWord(poll7FE(), 6) == 1)
		{
			uint32_t buf[1] = { ArgWord(args) };
			ScriptThread::CurrentScriptNode = node;
			Helper_78BC50(t, buf);
		}
		else
		{
			trigger200();
		}
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			int slot = (int)parentWord();
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
		t->DecreaseStateMessageCount();
	}

	//  Shared body of the four method-0x208 paired states. Purpose:
	//  select a mission index from the caller's arg0, store arg1 at
	//  params+0x70, then follow the mission-data FollowUpMission
	//  word (14) to the first mission whose Mission_Valid word is
	//  set, journalling each list touch. Finally installs
	//  Proc_78D0E0 (or Proc_788590 in State_78EBD0's submap branch)
	//  as the next frame with GlobalScriptsArray[194] and decreases
	//  the state message count. Native @0x78EBD0/@0x78FED0/
	//  @0x790010/@0x7908E0 (all four are identical apart from the
	//  marker order, the follow-up variant, and the installed thread).
	//  The two follow-up variants are: (a) while the current entry
	//  is invalid, set word5 = 1 then jump to word14; (b) jump to
	//  word14 while the current entry is invalid. Both stop when
	//  word14 == -1 or a valid entry is reached.
	static void MissionIndexState_208(ScriptThread* t, void* args,
	                                  const uint32_t firstMarker, const uint32_t secondMarker,
	                                  const bool arg0First, const bool clearThenFollow,
	                                  const bool submapBranch,
	                                  void (*threadProc)(ScriptThread*))
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters || !args)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		const uint32_t arg0 = ArgWord(args);
		const uint32_t arg1 = ((const uint32_t*)args)[1];
		if (arg0First)
		{
			node->_86B4B0(firstMarker);
			SetParamWord(node, 0x5c, arg0);
			node->_86B4B0(secondMarker);
			SetParamWord(node, 0x70, arg1);
		}
		else
		{
			node->_86B4B0(firstMarker);
			SetParamWord(node, 0x70, arg1);
			node->_86B4B0(secondMarker);
			SetParamWord(node, 0x5c, arg0);
		}
		node->_86B4B0(4);
		const uint32_t listWord = ParamWord(node, 0x1c);
		auto elemWords = [&](const uint32_t index, uint32_t* out) {
			for (int i = 0; i < 17; ++i)
				out[i] = 0;
			MissionListIndexWords(listWord, (int)index, out);
		};
		auto assignWord = [&](const uint32_t index, const int wordIndex, const uint32_t value) {
			uint32_t elem[17] = {};
			MissionListIndexWords(listWord, (int)index, elem);
			elem[wordIndex] = value;
			MissionListAssignWords(listWord, (int)index, elem);
		};
		uint32_t index = ParamWord(node, 0x5c);
		uint32_t elem[17] = {};
		elemWords(index, elem);
		while (elem[0] == 0)
		{
			node->_86B4B0(4);
			if (clearThenFollow)
				assignWord(index, 5, 1); //  Mission_complete
			const uint32_t next = elem[14]; //  FollowUpMission
			if ((int32_t)next == -1)
				break;
			if (next == index)
				break; // port guard: self-follow would spin forever (native word14 is a valid next index or -1)
			node->_86B4B0(0x14);
			SetParamWord(node, 0x5c, next);
			index = next;
			elemWords(index, elem);
		}
		void (*nextProc)(ScriptThread*) = &Proc_78D0E0;
		if (submapBranch && arg1 != 0)
		{
			//  Native @0x78ECF2: journal, then test the final entry's
			//  word2 (+8, Mission_type); nonzero installs
			//  Proc_788590, zero keeps Proc_78D0E0.
			node->_86B4B0(4);
			if (elem[2] != 0) //  Mission_type
				nextProc = &Proc_788590;
		}
		t->StoreMethodInformation(threadProc, -1, nextProc, node,
		                          (Scriptbaked*)GlobalScriptsArray[194]);
		t->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x208 on Proc_789E20. Selects
	//  the mission at arg0 (params+0x5C) and arg1 (params+0x70),
	//  follows invalid mission-data entries through FollowUpMission
	//  (marker order 0x14 then 0x19), then installs Proc_78D0E0.
	static void State_790010(ScriptThread* t, void* args)
	{
		Trace("[master_mission_ctrl] state 0x790010\n");
		MissionIndexState_208(t, args, 0x14, 0x19, true, false, false, &Proc_789E20);
	}

	//  Purpose: paired state for method 0x208 on Proc_78ED80.
	//  Identical to State_790010 (markers 0x14 then 0x19, no
	//  Mission_complete write in the follow loop) except it
	//  installs thread Proc_78ED80 as the next frame.
	//  Native @0x78FED0-0x78FFCF.
	static void State_78FED0(ScriptThread* t, void* args)
	{
		Trace("[master_mission_ctrl] state 0x78FED0\n");
		MissionIndexState_208(t, args, 0x14, 0x19, true, false, false, &Proc_78ED80);
	}

	//  Purpose: paired state for method 0x208 on Proc_788520.
	//  Marker order is reversed (arg1/0x19 first, arg0/0x14
	//  second) and the follow loop stamps Mission_complete=1 on
	//  each invalid entry it skips. Tail: arg1==0 keeps
	//  Proc_78D0E0; otherwise a nonzero Mission_type word2 on
	//  the final entry installs Proc_788590 instead.
	//  Native @0x78EBD0-0x78ED4B (sister block @0x78ED50).
	static void State_78EBD0(ScriptThread* t, void* args)
	{
		Trace("[master_mission_ctrl] state 0x78EBD0\n");
		MissionIndexState_208(t, args, 0x19, 0x14, false, true, true, &Proc_788520);
	}

	//  Purpose: paired state for method 0x208 on Proc_790180.
	//  Same marker order as State_790010, but the follow loop
	//  stamps Mission_complete=1 on each skipped invalid entry;
	//  installs thread Proc_790180. Native @0x7908E0-0x790A0D.
	static void State_7908E0(ScriptThread* t, void* args)
	{
		Trace("[master_mission_ctrl] state 0x7908E0\n");
		MissionIndexState_208(t, args, 0x14, 0x19, true, true, false, &Proc_790180);
	}

	// Native 0x789B20 (method id 0x223, thread Proc_789900),
	// 0x789B20-0x789B6E ret, int3 pad to 0x789B70: if args word
	// *(args) != 0: CurrentScriptNode _86B4B0(0x1E), then push the
	// args word into params[0x84] (list(entity), Global[65]
	// PerformOperation(9)); DecreaseStateMessageCount.
	static void State_789B20(ScriptThread* t, void* args)
	{
		Trace("[master_mission_ctrl] state 0x789B20\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ArgWord(args) != 0)
		{
			if (node)
				node->_86B4B0(0x1e);
			uint32_t listWord = ParamWord(node, 0x84);
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType && listWord)
			{
				int* pp[2] = { (int*)(intptr_t)ArgWord(args), (int*)&listWord };
				listType->PerformOperation(9, pp);
			}
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x790A20 (method id 0x26A, thread Proc_788520),
	// 0x790A20-0x790A5E (tail jmp), int3 pad to 0x790A70 (this
	// script's ctor). Purpose: record the caller's arg word in
	// params[0x48] and install thread Proc_790180 as the -1
	// successor frame -- the sole native install edge for
	// Proc_790180 (pattern-identical to State_788670's install
	// form). Pushes re-verified @0x790A20-0x790A5E: esi =
	// CurrentScriptNode ([0xA3B75C]), edi = its params
	// ([esi+0x18]); push 0xF, ecx=esi, call _86B4B0 @790A2B;
	// eax=args ([esp+0x10]), [edi+0x48]=*eax @790A38; then
	// pushes GlobalScriptsArray[194] ([0xA3BAAC]), esi (node),
	// $0x790180, $0x788520 with ecx=thread (reloaded to esi)
	// -> StoreMethodInformation via 0x48CDF0 (Proc_788520, -1,
	// Proc_790180, CurrentScriptNode, GlobalScriptsArray[194]);
	// DecreaseStateMessageCount (0x48CD50) tail jmp @790A5E.
	static void State_790A20(ScriptThread* t, void* args)
	{
		Trace("[master_mission_ctrl] state 0x790A20\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xf);
		SetParamWord(node, 0x48, ArgWord(args));
		t->StoreMethodInformation(&Proc_788520, -1, &Proc_790180,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[194]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x78EAB0 (method id 0x285, thread Proc_7886A0),
	// 0x78EAB0-0x78EBC8 (tail jmp), int3 pad to 0x78EBD0
	// (REA pseudocode + objdump): clear params[0x7C], zero the
	// Cache+0x274 node's params[0xC] (marker 2 on that node),
	// TriggerScript(0x47,0x4C) on the scene, send -7 (args &1)
	// to the Cache+0x264 node, TriggerScript(0x45,0x4A,&0) on
	// the scene, Helper_789030, send -16 (args &4.0f) to the
	// Cache+0x254 (MasterControl) node, then
	// StoreMethodInformation via 0x48CDF0 (Proc_7886A0, -1,
	// Proc_78B410, CurrentScriptNode, GlobalScriptsArray[194]);
	// DecreaseStateMessageCount tail. Every send/trigger is
	// followed by the [thread+0x3C] bail to the tail.
	static void State_78EAB0(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78EAB0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x1c);
		SetParamWord(node, 0x7c, 0);
		Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
		if (cache274)
			cache274->_86B4B0(2);
		SetParamWord(cache274, 0xc, 0);
		if (Node* const scene = SceneNode(node))
			scene->TriggerScript(0x47, 0x4c, nullptr);
		if (t->HasCallStackRef())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		int one = 1;
		SendScript(ParamNode(CacheScriptNode, 0x264), -7, &one);
		if (t->HasCallStackRef())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		int zero = 0;
		if (Node* const scene = SceneNode(node))
			scene->TriggerScript(0x45, 0x4a, (const uint8_t*)&zero);
		if (t->HasCallStackRef())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_789030(t);
		if (t->HasCallStackRef())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		float four = 4.0f; // [0x9B355C]
		SendScript(ParamNode(CacheScriptNode, 0x254), -16, &four);
		if (t->HasCallStackRef())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		t->StoreMethodInformation(&Proc_7886A0, -1, &Proc_78B410,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[194]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x78D010 (method id 0x2BE, thread Proc_789900),
	// 0x78D010-0x78D0DE ret (objdump): when the Cache params+0x268
	// node IsSuspended (@88E430): clears flags bits 24/25/26
	// (and 0xF3FFFFFF) on the word2 node at +0x34 when its +0x20
	// chain word and that node's +4 word are set, then direct-
	// sends script -7 (@869E60) to the +0x268 node (gated tail
	// when a callstack ref exists). Falls through to
	// Helper_78C720 (thread-slot out seeding as in State_78CDA0),
	// Helper_788740 (thread only), both gated, then installs
	// (Proc_789900, 0, Proc_788520, CurrentScriptNode,
	// GlobalScriptsArray[194]) via @48CE10; Decrease tail.
	static void State_78D010(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78D010\n");
		Node* const node268 = ParamNode(CacheScriptNode, 0x268);
		Node* const node = ScriptThread::CurrentScriptNode;

		bool suspended = false;
		if (node268)
			node268->IsSuspended(&suspended);
		if (suspended)
		{
			if (Node* const sub = ParamNode(node268, 0x20))
			{
				if (const uint32_t word4 = *(const uint32_t*)((const char*)sub + 4))
				{
					Node* const subSub = (Node*)(uintptr_t)word4;
					*(uint32_t*)((char*)subSub + 0x34) &= 0xF3FFFFFFu;
				}
			}
			SendScript(node268, -7, nullptr);
			if (t->HasCallStackRef())
			{
				t->DecreaseStateMessageCount();
				return;
			}
		}

		uint32_t outWord = (uint32_t)(uintptr_t)t;
		ScriptThread::CurrentScriptNode = node;
		Helper_78C720(t, &outWord);
		if (t->HasCallStackRef())
		{
			t->DecreaseStateMessageCount();
			return;
		}

		ScriptThread::CurrentScriptNode = node;
		Helper_788740(t);
		if (t->HasCallStackRef())
		{
			t->DecreaseStateMessageCount();
			return;
		}

		t->StoreMethodInformation(&Proc_789900, 0, &Proc_788520,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[194]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x790120 (method id 0x2ED, thread Proc_78D0E0;
	// registration index 11 -- the -13 dispatch target from
	// master_control Proc_72C650), 0x790120-0x790170 (tail jmp),
	// int3 pad to 0x790180. Callees: TriggerGlobalScript
	// (0x86A340) x1, StoreMethodInformation via 0x48CDF0
	// (phase -1). Logic: TriggerGlobalScript(0x34E, nullptr) on
	// Cache params[0x264] node params[0x30]; if the thread has
	// no saved callstack, StoreMethodInformation(Proc_78D0E0,
	// -1, Proc_78D3F0, CurrentScriptNode,
	// GlobalScriptsArray[194]); DecreaseStateMessageCount tail.
	static void State_790120(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x790120\n");
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x30))
			target->TriggerGlobalScript(0x34e, nullptr);
		if (!t->HasSavedCallStack())
		{
			t->StoreMethodInformation(&Proc_78D0E0, -1, &Proc_78D3F0,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[194]);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x789D10 (method id 0x2ED, thread Proc_788520),
	// 0x789D10-0x789E1E ret, int3 pad to 0x789E20 (REA
	// pseudocode ev_bd3466cd... + objdump): when params[0xA4]
	// is 0, send -7 (args &1) to the Cache+0x264 node,
	// TriggerScript(0x45,0x4A,&0) then (0x46,0x4B,&0) on the
	// scene, run Helper_789030 under the restored current
	// node, set params[0x80]=1 (marker 0x1D on this node),
	// zero MasterControl (Cache+0x254) params[0x110] (marker
	// 0x3F on the MasterControl node), and send -15 (null
	// args) to MasterControl; DecreaseStateMessageCount tail.
	// Every send/trigger/helper site is followed by the
	// [thread+0x3C] bail to the tail.
	static void State_789D10(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x789D10\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0xa4) == 0)
		{
			int one = 1;
			SendScript(ParamNode(CacheScriptNode, 0x264), -7, &one);
			if (t->HasCallStackRef())
			{
				t->DecreaseStateMessageCount();
				return;
			}
			int zero = 0;
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x45, 0x4a, (const uint8_t*)&zero);
			if (t->HasCallStackRef())
			{
				t->DecreaseStateMessageCount();
				return;
			}
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x46, 0x4b, (const uint8_t*)&zero);
			if (t->HasCallStackRef())
			{
				t->DecreaseStateMessageCount();
				return;
			}
			ScriptThread::CurrentScriptNode = node;
			Helper_789030(t);
			if (t->HasCallStackRef())
			{
				t->DecreaseStateMessageCount();
				return;
			}
			if (node)
				node->_86B4B0(0x1d);
			SetParamWord(node, 0x80, 1);
			Node* const master = ParamNode(CacheScriptNode, 0x254);
			if (master)
				master->_86B4B0(0x3f);
			SetParamWord(master, 0x110, 0);
			SendScript(master, -15, nullptr);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x78E930 (method id 0x35E, thread Proc_78A7C0),
	// 0x78E930-0x78EAA2 (tail jmp), int3 pad to 0x78EAB0
	// (REA pseudocode + objdump): send -34 (null args) to the
	// node at MasterControl (Cache+0x254) params[0x3C]; then,
	// when params[0x7C] != 0, StoreMethodInformation via
	// 0x48CDF0 (Proc_78A7C0, -1, Proc_7886A0, CurrentScriptNode,
	// GlobalScriptsArray[194]) and finish. Otherwise set
	// params[0x80]=1 (marker 0x1D on this node), zero the
	// Cache+0x274 node's params[0xC] (marker 2 on that node),
	// TriggerScript(0x47,0x4C) on the scene, send -7 (args &1)
	// to the Cache+0x264 node, TriggerScript(0x45,0x4A,&0) and
	// (0x46,0x4B,&0) on the scene, Helper_789030, send -16
	// (args &4.0f) to MasterControl, then Store (Proc_78A7C0,
	// -1, Proc_78B410, node, Global[194]); Decrease tail.
	// Every send/trigger/helper site is followed by the
	// [thread+0x3C] bail to the tail.
	static void State_78E930(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78E930\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -34, nullptr);
		if (t->HasCallStackRef())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node, 0x7c) != 0)
		{
			t->StoreMethodInformation(&Proc_78A7C0, -1, &Proc_7886A0,
			                          node,
			                          (Scriptbaked*)GlobalScriptsArray[194]);
		}
		else
		{
			if (node)
				node->_86B4B0(0x1d);
			SetParamWord(node, 0x80, 1);
			Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
			if (cache274)
				cache274->_86B4B0(2);
			SetParamWord(cache274, 0xc, 0);
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x47, 0x4c, nullptr);
			if (t->HasCallStackRef())
			{
				t->DecreaseStateMessageCount();
				return;
			}
			int one = 1;
			SendScript(ParamNode(CacheScriptNode, 0x264), -7, &one);
			if (t->HasCallStackRef())
			{
				t->DecreaseStateMessageCount();
				return;
			}
			int zero = 0;
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x45, 0x4a, (const uint8_t*)&zero);
			if (t->HasCallStackRef())
			{
				t->DecreaseStateMessageCount();
				return;
			}
			if (Node* const scene = SceneNode(node))
				scene->TriggerScript(0x46, 0x4b, (const uint8_t*)&zero);
			if (t->HasCallStackRef())
			{
				t->DecreaseStateMessageCount();
				return;
			}
			ScriptThread::CurrentScriptNode = node;
			Helper_789030(t);
			if (t->HasCallStackRef())
			{
				t->DecreaseStateMessageCount();
				return;
			}
			float four = 4.0f; // [0x9B355C]
			SendScript(ParamNode(CacheScriptNode, 0x254), -16, &four);
			if (t->HasCallStackRef())
			{
				t->DecreaseStateMessageCount();
				return;
			}
			t->StoreMethodInformation(&Proc_78A7C0, -1, &Proc_78B410,
			                          node,
			                          (Scriptbaked*)GlobalScriptsArray[194]);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x7899C0 (method id 0x360, thread Proc_789900),
	// 0x7899C0-0x7899C4: mov ecx,[esp+4]; jmp 0x48CD50 -- the
	// native body is exactly the DecreaseStateMessageCount tail
	// (int3 pad to 0x7899D0).
	//  Verified faithful: native @0x7899c0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7899C0(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x7899C0\n");
		t->DecreaseStateMessageCount();
	}

	// Native 0x7899D0 (method id 0x361, thread Proc_789900),
	// 0x7899D0-0x789B17 ret, int3 pad to 0x789B20 (objdump).
	// Purpose: register the args node's parent mission in
	// the current mission's ObjectiveList (word16 list),
	// de-duplicated. Logic: *args == 0 -> Decrease tail.
	// Local3 (L3 integer) = params[0x38]; when the args
	// node's parent ([node+0x40]) exists and passes
	// HasPropertyId (0x86A130) against Cache params[0x15C],
	// local3 is replaced by a prop-0xB43 poll (0x86A6A0) on
	// that parent. local3 < 0 -> tail. Else marker(4),
	// list290 elem = params[0x1C][local3] (raw
	// [[list+4]+4] struct-pointer word), op7 PerformOperation
	// (Global[65] vtable+0x44) index-of the args word in
	// elem word16 (+0x40) -> local4 (L4); when local4 == -1:
	// marker(4) again and op9-push the args word into that
	// list (elem re-read). Decrease tail. The raw elem/list
	// words are modelled through MissionListIndexWords
	// (op10) and MissionEntityListIndexOf/PushWord (op7/op9
	// on Global[65]) as elsewhere in this file.
	static void State_7899D0(ScriptThread* t, void* args)
	{
		Trace("[master_mission_ctrl] state 0x7899D0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters || ArgWord(args) == 0)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		t->CurrentLocalSlot(3) = (int)ParamWord(node, 0x38);
		Node* const argNode = (Node*)(uintptr_t)ArgWord(args);
		Node* const parent = (argNode && IsRegisteredNode(argNode)) ? argNode->m_Parent : nullptr;
		if (parent && parent->m_ScriptEntity)
		{
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0x15c) };
			parent->HasPropertyId(ga);
			if (ga[0] != 0)
			{
				uint32_t outWord = 0;
				parent->GetScriptEntityPropertyValue(0xb43, (uint8_t*)&outWord);
				t->CurrentLocalSlot(3) = (int)outWord;
			}
		}
		if (t->CurrentLocalSlot(3) < 0)
		{
			t->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(4);
		auto elemWord16 = [&]() -> uint32_t {
			uint32_t elem[17] = {};
			MissionListIndexWords(ParamWord(node, 0x1c), t->CurrentLocalSlot(3), elem);
			return elem[16];
		};
		const int index = MissionEntityListIndexOf(elemWord16(), ArgWord(args));
		t->CurrentLocalSlot(4) = index;
		if (index == -1)
		{
			node->_86B4B0(4);
			MissionEntityListPushWord(elemWord16(), ArgWord(args));
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x789C10 (method id 0x362, thread Proc_788520),
	// 0x789C10-0x789CFC (tail jmp), int3 pad to 0x789D10
	// (objdump). Purpose: mark every mission before the
	// current one (params[0x38] index) complete-but-not-open
	// with award 2. Logic: node _86B4B0(4);
	// elem=list290[params[0x38]] (raw [[params+0x1C]+4]
	// indexing scaled by [Global[290]+0x24], struct-pointer
	// word); if elem word2 (+8 Mission_type) != 0 -> Decrease
	// tail. Else _86B4B0(0x11), params[0x50](i)=0, and if
	// params[0x38]-1 < 0 -> tail; else loop
	// i=0..params[0x38]-1: _86B4B0(4), elem[i] word5 (+0x14
	// Mission_complete)=1, _86B4B0(4) [the store instruction
	// precedes this marker call], elem[i] word6 (+0x18
	// Mission_open)=0, _86B4B0(4), elem[i] word3 (+0xC
	// Award_achived)=2, _86B4B0(0x11), i++. The raw
	// struct-pointer writes are modelled through the
	// op10/op11 clone-read/assign helpers (each write
	// re-reads the element, as native re-loads the pointer).
	static void State_789C10(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x789C10\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(4);
		auto elemWord = [&](const int index, const int wordIndex) -> uint32_t {
			uint32_t elem[17] = {};
			MissionListIndexWords(ParamWord(node, 0x1c), index, elem);
			return elem[wordIndex];
		};
		if (elemWord((int)ParamWord(node, 0x38), 2) != 0)
		{
			t->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0x11);
		SetParamWord(node, 0x50, 0);
		if ((int32_t)ParamWord(node, 0x38) - 1 < 0)
		{
			t->DecreaseStateMessageCount();
			return;
		}
		auto assignWord = [&](const int index, const int wordIndex, const uint32_t value) {
			uint32_t elem[17] = {};
			MissionListIndexWords(ParamWord(node, 0x1c), index, elem);
			elem[wordIndex] = value;
			MissionListAssignWords(ParamWord(node, 0x1c), index, elem);
		};
		while ((int32_t)ParamWord(node, 0x50) <= (int32_t)ParamWord(node, 0x38) - 1)
		{
			const int index = (int)ParamWord(node, 0x50);
			node->_86B4B0(4);
			assignWord(index, 5, 1); //  Mission_complete
			node->_86B4B0(4);
			assignWord(index, 6, 0); //  Mission_open
			node->_86B4B0(4);
			assignWord(index, 3, 2); //  Award_achived
			node->_86B4B0(0x11);
			SetParamWord(node, 0x50, ParamWord(node, 0x50) + 1);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x78ED50 (method id 0x363, thread Proc_788590),
	// 0x78ED50-0x78ED76 (tail jmp), int3 pad to 0x78ED80: single
	// StoreMethodInformation via 0x48CDF0: (Proc_788590, -1,
	// Proc_78D0E0, CurrentScriptNode, GlobalScriptsArray[194]);
	// DecreaseStateMessageCount tail.
	static void State_78ED50(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78ED50\n");
		t->StoreMethodInformation(&Proc_788590, -1, &Proc_78D0E0,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[194]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x788670 (method id 0x364, thread Proc_788590),
	// 0x788670-0x788696 (tail jmp), int3 pad to 0x7886A0: single
	// StoreMethodInformation via 0x48CDF0: (Proc_788590, -1,
	// Proc_788520, CurrentScriptNode, GlobalScriptsArray[194]);
	// DecreaseStateMessageCount tail.
	static void State_788670(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x788670\n");
		t->StoreMethodInformation(&Proc_788590, -1, &Proc_788520,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[194]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x790730 (method id 0x365, thread Proc_790180),
	// 0x790730-0x79075F (tail jmp), int3 pad to 0x790770: if
	// CurrentScriptNode params[0x48] == 1: StoreMethodInformation
	// via 0x48CDF0 (Proc_790180, -1, Proc_78ED80,
	// CurrentScriptNode, GlobalScriptsArray[194]);
	// DecreaseStateMessageCount tail jmp either way.
	static void State_790730(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x790730\n");
		if (ParamWord(ScriptThread::CurrentScriptNode, 0x48) == 1)
		{
			t->StoreMethodInformation(&Proc_790180, -1, &Proc_78ED80,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[194]);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x790770 (method id 0x366, thread Proc_790180),
	// 0x790770-0x7907CF ret, int3 pad to 0x7907D0. Callees:
	// TriggerGlobalScript (0x86A340) x1, StoreMethodInformation
	// via 0x48CDF0. Logic: buf = {CurrentScriptNode word};
	// TriggerGlobalScript(0x273, buf) on Cache params[0x254] node
	// params[0x4C]; if the thread has no saved callstack:
	// StoreMethodInformation(Proc_790180, -1, Proc_788520,
	// CurrentScriptNode, GlobalScriptsArray[194]);
	// DecreaseStateMessageCount.
	static void State_790770(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x790770\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { (uint32_t)(uintptr_t)node };
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4c))
			target->TriggerGlobalScript(0x273, buf);
		if (!t->HasSavedCallStack())
		{
			t->StoreMethodInformation(&Proc_790180, -1, &Proc_788520,
			                          node,
			                          (Scriptbaked*)GlobalScriptsArray[194]);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x7907D0 (method id 0x367, thread Proc_790180),
	// 0x7907D0-0x7908D3 ret, int3 pad to 0x7908E0. Callees:
	// _86B4B0 x3, property poll 7 (0x869E80) x1, FindNode_Impl
	// (0x88EB60) x1, StoreMethodInformation via 0x48CDF0 x2.
	// Logic: node _86B4B0(0x4); mission = list[290] elem at
	// params[0x38] (op10 words); if elem word5 (byte +0x14) != 0:
	// Store(Proc_790180, -1, Proc_78ED80, node, Global[194]).
	// Else: poll property 7 on elem word4 (Mission_Entity) node
	// -> name word; FindNode_Impl(name) on the scene; local0 =
	// found word; if no saved callstack: Store(Proc_790180, -1,
	// Proc_789E20, node, Global[194]); DecreaseStateMessageCount.
	static void State_7907D0(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x7907D0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x4);
		uint32_t elem[17] = {};
		MissionListIndexWords(ParamWord(node, 0x1c), (int)ParamWord(node, 0x38), elem);
		if (elem[5] != 0)
		{
			t->StoreMethodInformation(&Proc_790180, -1, &Proc_78ED80,
			                          node,
			                          (Scriptbaked*)GlobalScriptsArray[194]);
			t->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(0x4);
		uint32_t nameWord = elem[4];
		{
			Node* const entityNode = (Node*)(uintptr_t)elem[4];
			uint32_t outWord = 0;
			if (IsRegisteredNode(entityNode) && entityNode->m_ScriptEntity)
				entityNode->GetScriptEntityPropertyValue(0x7, (uint8_t*)&outWord);
			nameWord = outWord;
			if (IsRegisteredNode(entityNode))
				entityNode->_86B4B0(0x7);
		}
		int fa[2] = { 0, (int)nameWord };
		if (Node* const scene = SceneNode(node))
			scene->FindNode_Impl(fa);
		t->CurrentLocalSlot(0) = fa[0];
		if (!t->HasSavedCallStack())
		{
			t->StoreMethodInformation(&Proc_790180, -1, &Proc_789E20,
			                          node,
			                          (Scriptbaked*)GlobalScriptsArray[194]);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x78FFE0 (method id 0x368, thread Proc_789E20),
	// 0x78FFE0-0x790006 (tail jmp), int3 pad to 0x790010: single
	// StoreMethodInformation via 0x48CDF0: (Proc_789E20, -1,
	// Proc_78D0E0, CurrentScriptNode, GlobalScriptsArray[194]);
	// DecreaseStateMessageCount tail.
	static void State_78FFE0(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78FFE0\n");
		t->StoreMethodInformation(&Proc_789E20, -1, &Proc_78D0E0,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[194]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x78FE50 (method id 0x368, thread Proc_78ED80),
	// 0x78FE50-0x78FEC1 (tail jmp), int3 pad to 0x78FED0.
	// Purpose: record whether the current mission (index
	// params[0x3C]) is type 1 in params[0x64], then hand off to
	// the -13 thread. Logic: node _86B4B0(4); mission =
	// list[290] elem at params[0x3C] (op10 words); _86B4B0(0x16);
	// params[0x64] = (elem word2 (+8 Mission_type) == 1);
	// StoreMethodInformation via 0x48CDF0 (Proc_78ED80, -1,
	// Proc_78D0E0, CurrentScriptNode, GlobalScriptsArray[194]);
	// DecreaseStateMessageCount tail jmp.
	static void State_78FE50(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78FE50\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x4);
		uint32_t elem[17] = {};
		MissionListIndexWords(ParamWord(node, 0x1c), (int)ParamWord(node, 0x3c), elem);
		if (node)
			node->_86B4B0(0x16);
		SetParamWord(node, 0x64, elem[2] == 1 ? 1 : 0);
		t->StoreMethodInformation(&Proc_78ED80, -1, &Proc_78D0E0,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[194]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x78E8B0 (method id 0x369, thread Proc_78D3F0),
	// 0x78E8B0-0x78E8EE (tail jmp), int3 pad to 0x78E900.
	// Purpose: clear the phase flag at params[0x90] and hand off
	// to the 0x36A thread. Logic: node _86B4B0(0x21),
	// params[0x90]=0; StoreMethodInformation via 0x48CDF0
	// (Proc_78D3F0, -1, Proc_78A540, CurrentScriptNode,
	// GlobalScriptsArray[194]); DecreaseStateMessageCount tail.
	static void State_78E8B0(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78E8B0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0x21);
			SetParamWord(node, 0x90, 0);
		}
		t->StoreMethodInformation(&Proc_78D3F0, -1, &Proc_78A540,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[194]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x78E900 (method id 0x36A, thread Proc_78A540),
	// 0x78E900-0x78E926 (tail jmp), int3 pad to 0x78E930: single
	// StoreMethodInformation via 0x48CDF0: (Proc_78A540, -1,
	// Proc_78A7C0, CurrentScriptNode, GlobalScriptsArray[194]);
	// DecreaseStateMessageCount tail.
	static void State_78E900(ScriptThread* t, void*)
	{
		Trace("[master_mission_ctrl] state 0x78E900\n");
		t->StoreMethodInformation(&Proc_78A540, -1, &Proc_78A7C0,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[194]);
		t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_mission_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x789900 at 0x790AB8 in native ctor 0x790A70.
		inst->SetField60(&Proc_789900);

		inst->AddMember(0x373, nullptr, 0);
		inst->AddMember(0xb1e, nullptr, 0);
		inst->AddMember(0xb1f, nullptr, 0);
		inst->AddMember(0xb20, nullptr, 0);
		inst->AddMember(0x7d1, nullptr, 0);
		inst->AddMember(0xb21, (char*)"0.000000", 0);
		inst->AddMember(0xb22, (char*)"0", 0);
		inst->AddMember(0xb23, (char*)"0", 0);
		inst->AddMember(0xb24, (char*)"0", 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0x8d5, nullptr, 0);
		inst->AddMember(0x803, (char*)"-1", 0);
		inst->AddMember(0x86e, (char*)"-1", 0);
		inst->AddMember(0xb25, (char*)"-1", 0);
		inst->AddMember(0xb26, nullptr, 0);
		inst->AddMember(0xb27, nullptr, 0);
		inst->AddMember(0xb28, nullptr, 0);
		inst->AddMember(0x84d, nullptr, 0);
		inst->AddMember(0xb29, nullptr, 0);
		inst->AddMember(0xb2a, (char*)"false", 0);
		inst->AddMember(0x7fe, nullptr, 0);
		inst->AddMember(0xb2b, (char*)"0", 0);
		inst->AddMember(0xb2c, (char*)"false", 0);
		inst->AddMember(0xb2d, nullptr, 0);
		inst->AddMember(0xb2e, nullptr, 0);
		inst->AddMember(0xb2f, nullptr, 0);
		inst->AddMember(0xb30, (char*)"false", 0);
		inst->AddMember(0x873, (char*)"false", 0);
		inst->AddMember(0xb31, nullptr, 0);
		inst->AddMember(0x912, nullptr, 0);
		inst->AddMember(0xb32, nullptr, 0);
		inst->AddMember(0x872, nullptr, 0);
		inst->AddMember(0xb33, (char*)"false", 0);
		inst->AddMember(0xb34, nullptr, 0);
		inst->AddMember(0xb35, nullptr, 0);
		inst->AddMember(0xb36, nullptr, 0);
		inst->AddMember(0xb37, nullptr, 0);
		inst->AddMember(0xb38, nullptr, 0);
		inst->AddMember(0xb39, nullptr, 0);
		inst->AddMember(0xb3a, nullptr, 0);
		inst->AddMember(0xb3b, (char*)"false", 0);
		inst->AddMember(0xb3c, nullptr, 0);
		inst->AddMember(0x6c4, nullptr, 0);
		//	Registrations extracted from native ctor 0x790A70
		//	(field_60 0x789900 above; 26 methods and 33 locals
		//	below in native order).
		inst->AddMethod(0x13B, &Proc_789900, &State_78CDA0);
		inst->AddMethod(0x1A0, &Proc_789900, &State_789B70);
		inst->AddMethod(0x206, &Proc_789900, &State_78CE00);
		inst->AddMethod(0x208, &Proc_789E20, &State_790010);
		inst->AddMethod(0x208, &Proc_78ED80, &State_78FED0);
		inst->AddMethod(0x208, &Proc_788520, &State_78EBD0);
		inst->AddMethod(0x208, &Proc_790180, &State_7908E0);
		inst->AddMethod(0x223, &Proc_789900, &State_789B20);
		inst->AddMethod(0x26A, &Proc_788520, &State_790A20);
		inst->AddMethod(0x285, &Proc_7886A0, &State_78EAB0);
		inst->AddMethod(0x2BE, &Proc_789900, &State_78D010);
		inst->AddMethod(0x2ED, &Proc_78D0E0, &State_790120);
		inst->AddMethod(0x2ED, &Proc_788520, &State_789D10);
		inst->AddMethod(0x35E, &Proc_78A7C0, &State_78E930);
		inst->AddMethod(0x360, &Proc_789900, &State_7899C0);
		inst->AddMethod(0x361, &Proc_789900, &State_7899D0);
		inst->AddMethod(0x362, &Proc_788520, &State_789C10);
		inst->AddMethod(0x363, &Proc_788590, &State_78ED50);
		inst->AddMethod(0x364, &Proc_788590, &State_788670);
		inst->AddMethod(0x365, &Proc_790180, &State_790730);
		inst->AddMethod(0x366, &Proc_790180, &State_790770);
		inst->AddMethod(0x367, &Proc_790180, &State_7907D0);
		inst->AddMethod(0x368, &Proc_789E20, &State_78FFE0);
		inst->AddMethod(0x368, &Proc_78ED80, &State_78FE50);
		inst->AddMethod(0x369, &Proc_78D3F0, &State_78E8B0);
		inst->AddMethod(0x36A, &Proc_78A540, &State_78E900);

		inst->AddLocal(&Proc_789900, (DataType*)GlobalScriptsArray[277]);
		inst->AddLocal(&Proc_789900, tINTEGER);
		inst->AddLocal(&Proc_789900, tINTEGER);
		inst->AddLocal(&Proc_789900, tINTEGER);
		inst->AddLocal(&Proc_789900, tINTEGER);
		inst->AddLocal(&Proc_788520, nullptr);
		inst->AddLocal(&Proc_788590, nullptr);
		inst->AddLocal(&Proc_790180, tEntity);
		inst->AddLocal(&Proc_790180, tTRUTH);
		inst->AddLocal(&Proc_78ED80, tEntity);
		inst->AddLocal(&Proc_78ED80, tSTRING);
		inst->AddLocal(&Proc_78ED80, tINTEGER);
		inst->AddLocal(&Proc_78ED80, tTRUTH);
		inst->AddLocal(&Proc_78ED80, tEntity);
		inst->AddLocal(&Proc_789E20, tEntity);
		inst->AddLocal(&Proc_789E20, tTRUTH);
		inst->AddLocal(&Proc_78A3C0, tNUMBER);
		inst->AddLocal(&Proc_78D0E0, tEntity);
		inst->AddLocal(&Proc_78D3F0, tEntity);
		inst->AddLocal(&Proc_78D3F0, tEntity);
		inst->AddLocal(&Proc_78D3F0, tEntity);
		inst->AddLocal(&Proc_78D3F0, tEntity);
		inst->AddLocal(&Proc_78A540, nullptr);
		inst->AddLocal(&Proc_78A7C0, tSTRING);
		inst->AddLocal(&Proc_78A7C0, tEntity);
		inst->AddLocal(&Proc_78A7C0, tEntity);
		inst->AddLocal(&Proc_78A7C0, tEntity);
		inst->AddLocal(&Proc_78A7C0, tEntity);
		inst->AddLocal(&Proc_78A7C0, tEntity);
		inst->AddLocal(&Proc_78A7C0, tINTEGER);
		inst->AddLocal(&Proc_78A7C0, tEntity);
		inst->AddLocal(&Proc_7886A0, nullptr);
		inst->AddLocal(&Proc_78B410, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

master_mission_ctrl::Create();
