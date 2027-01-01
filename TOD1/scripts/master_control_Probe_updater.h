// master_control_Probe_updater script class.
//
// Native ctor 0x755090 in TOD-GOG.exe (the
// "master_control_Probe_updater" string at 0x9C6D1C is pushed at
// 0x7550BB and Scriptbaked ctor 0x48A530 is called at 0x7550C2 with
// ("master_control_Probe_updater" @0x9C6D1C, "Node" @0x9BDE64, 0,
// 1)); field_60 is stored at 0x7550D8: movl $0x754330,0x60(%esi)).
// Then 7 AddMember calls (0x48AF10; order/defaults unchanged
// below), 5 AddMethod calls (0x48A690; push order per triple is
// state, thread, id: 0x13C/0x754330/0x7543A0, 0x15C/0x754330/
// 0x7544F0, 0x1A4/0x754330/0x754470, 0x1A5/0x754330/0x754420,
// 0x3F8/0x754330/0x754FB0) and 7 AddLocal calls (0x48A700; push
// order is type, proc): one null local for the field_60 thread
// 0x754330 and six locals for the local-only proc 0x754C70
// (tINTEGER x5 from [0xA3CEB8], tTRUTH from [0xA3CEC4]).
// Method 0x3F8 installs Proc_754C70 over the field_60 thread via
// StoreMethodInformation @0x48CE10 (a2=0, Global[17] script from
// [0xA3B7E8]).
//
// This is the probe-entity list updater: the frame node's
// params+0x10/+0x14 lists hold probe entities (list(entity),
// Global[65]); the states filter/push/erase entries, and the
// installed Proc_754C70 thread walks the probe lists each frame,
// triggering script 0x44/0xAE on qualifying probe chains
// (Common84->68 params+0x294 gate, elem params+0x40/+0x44/+0x34
// mode words, property 0x1C polls) and ForceLodCalculation.
//
// Ported below: Proc_754330 (field_60), Proc_754C70 (local-only
// thread proc), all 5 method states, helpers 0x754580/0x7546A0/
// 0x7547C0/0x754940/0x754A60/0x754BA0, the unreferenced helper
// 0x754540, and the shared 0x62F310 list filter. Native code
// dereferences nodes unchecked; null guards here are port-side.
#include <cstddef>
#include <cstring>
#include <vector>

class master_control_Probe_updater : public Scriptbaked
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
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}
	static uint32_t* ParamWords(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		return reinterpret_cast<uint32_t*>(reinterpret_cast<char*>(node->m_Parameters) + byteOffset);
	}
	// Purpose: journal marker on a node when present (native
	// _86B4B0 dereferences the node unchecked).
	static void Marker(Node* node, const uint32_t marker)
	{
		if (node)
			node->_86B4B0(marker);
	}
	// Purpose: one-word property poll via @0x86A6A0
	// (GetScriptEntityPropertyValue on the node itself).
	static void PollWord_86A6A0(Node* node, const int propertyId, uint32_t& out)
	{
		out = 0;
		if (node && IsRegisteredNode(node))
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}
	// Purpose: native 0x869E80 thunk poll (script-entity
	// property read into out; zeroed first).
	static void PollEntityProp_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}
	// Purpose: HasPropertyId test (@0x86A130, args {out, idWord})
	// on a node (collision_ctrl HasPropId copy).
	static bool HasPropId(Node* node, const uint32_t idWord)
	{
		if (!node || !IsRegisteredNode(node))
			return false;
		int ga[2] = { 0, (int)idWord };
		node->HasProperty(ga);
		return ga[0] != 0;
	}
	// Purpose: Common params+0x84 node (root of the Common chain
	// through params+0x68/0x1F0/0x294 in Helper_7547C0).
	static Node* Common84()
	{
		return ParamNode(CommonScriptNode, 0x84);
	}

	// Purpose: native raw list decode used throughout the probe
	// helpers (count = [storage+8] / [type+0x24], element words
	// at [[storage+4]+4] + elemSize*idx*4). The port's list
	// storage is a std::vector<char> (ListType::ReturnNew), so
	// the count is size/strideBytes and the element is read
	// from the vector data (pedestrian_path_ctrl precedent),
	// with bounds guards.
	static int RawListCount(const uint32_t listWord, const int globalIndex)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !listWord || listWord < 0x1000000)
			return 0;
		const int strideWords = *(const int*)((const char*)listType + 0x24);
		if (strideWords <= 0)
			return 0;
		const auto* list = reinterpret_cast<const std::vector<char>*>((uintptr_t)listWord);
		return (int)(list->size() / ((size_t)strideWords * sizeof(uint32_t)));
	}
	static uint32_t* RawListElemPtr(const uint32_t listWord, const int globalIndex, const int index)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !listWord || listWord < 0x1000000 || index < 0)
			return nullptr;
		const int strideWords = *(const int*)((const char*)listType + 0x24);
		if (strideWords <= 0)
			return nullptr;
		const size_t strideBytes = (size_t)strideWords * sizeof(uint32_t);
		auto* list = reinterpret_cast<std::vector<char>*>((uintptr_t)listWord);
		if (((size_t)index + 1) * strideBytes > list->size())
			return nullptr;
		return reinterpret_cast<uint32_t*>(list->data() + (size_t)index * strideBytes);
	}
	static uint32_t RawListElemWord(const uint32_t listWord, const int globalIndex, const int index)
	{
		uint32_t* const elem = RawListElemPtr(listWord, globalIndex, index);
		return elem ? elem[0] : 0;
	}
	static Node* RawListElemNode(const uint32_t listWord, const int globalIndex, const int index)
	{
		const uint32_t word = RawListElemWord(listWord, globalIndex, index);
		Node* const node = (Node*)(uintptr_t)word;
		return (word && IsRegisteredNode(node)) ? node : nullptr;
	}
	// Purpose: repo-convention Global[65] list(entity) wrappers
	// (op4 erase, op7 find, op9 push; args are pointers to
	// words, per ListType::PerformOperation's p[] layout) for
	// the probe lists in the frame node's params slots.
	static void ListEraseAt65(const uint32_t listWord, const int index)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return;
		int idx = index;
		int* pp[2] = { &idx, (int*)&word };
		listType->PerformOperation(4, pp);
	}
	static int ListFindIndex65(const uint32_t listWord, const uint32_t valueWord)
	{
		uint32_t word = listWord;
		uint32_t val = valueWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return -1;
		int idx = -1;
		int* pp[3] = { &idx, (int*)&val, (int*)&word };
		listType->PerformOperation(7, pp);
		return idx;
	}
	static void ListPush65Word(const uint32_t listWord, const uint32_t valueWord)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return;
		int* pp[2] = { (int*)(uintptr_t)valueWord, (int*)&word };
		listType->PerformOperation(9, pp);
	}
	// Purpose: Global[65] list Delete of a params slot word
	// (native ListType::Delete @0x8718D0 on &params+4 slot in
	// State_7543A0).
	static void ListDelete65Word(const uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType && listWord)
			listType->Delete((char*)&listWord);
	}

	// Purpose: VM pair helper @0x62F310 (pedestrian_path_ctrl
	// copy): clones pair[1]'s Global[65] entity list, erases
	// every element whose node is tagged for unload (op4),
	// clones again, deletes the old pair[1] list and stores
	// the filtered clone at pair[0].
	static void Helper_62F310(ScriptThread*, int* pairBuf)
	{
		if (!pairBuf)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		uint32_t cloneWord = 0;
		if (listType)
			listType->ReturnNew((char*)&cloneWord);
		uint32_t sourceWord = (uint32_t)pairBuf[1];
		if (listType)
			listType->Clone((const int*)&sourceWord, (int*)&sourceWord);
		if (listType)
			listType->Delete((char*)&cloneWord);
		cloneWord = sourceWord;
		for (int idx = 0; idx < RawListCount(cloneWord, 65); ++idx)
		{
			const uint32_t elem = RawListElemWord(cloneWord, 65, idx);
			if (elem == 0)
				continue;
			Node* const elemNode = (Node*)(uintptr_t)elem;
			if (!IsRegisteredNode(elemNode) || !elemNode->GetIsTaggedForUnload())
				continue;
			ListEraseAt65(cloneWord, idx);
		}
		sourceWord = cloneWord;
		if (listType)
			listType->Clone((const int*)&sourceWord, (int*)&sourceWord);
		if (listType)
			listType->Delete((char*)pairBuf);
		pairBuf[0] = (int)sourceWord;
		if (listType)
			listType->Delete((char*)&cloneWord);
	}

	// Native 0x754330 (field_60; thread handler for methods
	// 0x13C/0x15C/0x1A4/0x1A5/0x3F8, AddLocal x1 null), 0x754330-
	// 0x754394 ret (tail jmp PopFromCallstack), int3 pad to
	// 0x7543A0; no jump table (cmp/dec chain on [thread+0x40]+8
	// state).
	// Purpose: the idle park for the probe updater between
	// installs: state 0 parks; states 1/2 gate pop(2) (-1 pops
	// with the plain PopFromCallstack tail, 1 returns, else
	// parks); other states pop. Park: state=1, Sleeping set /
	// frame-wait clear, deadline -1 (MarkSleepingNoFrameWait
	// precedent from master_control_time_ctrl).
	static void Proc_754330(ScriptThread* t)
	{
		Trace("[master_control_Probe_updater] thread 0x754330\n");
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

	// Native 0x754540-0x754572 ret, int3 pad to 0x754580
	// (script-local helper with no static callers or pushes in
	// TOD-GOG.exe; ported for completeness). Purpose: when the
	// Cache params+0x258 node's params+0x24 word is nonzero,
	// TriggerScript(0x44, 0xAE, nullptr) (@0x86A2B0) on the
	// params+0x48 node's params+0x2D0 node.
	static void Helper_754540(ScriptThread*)
	{
		if (Node* const w24 = ParamNode(ParamNode(CacheScriptNode, 0x258), 0x24))
		{
			if (Node* const target = ParamNode(ParamNode(w24, 0x48), 0x2d0))
				target->TriggerScript(0x44, 0xae, nullptr);
		}
	}

	// Native 0x754580-0x75469F ret, int3 pad to 0x7546A0
	// (script-local helper called from State_754FB0 with
	// (thread, buf) where buf = {targetListWord, outerIndex}).
	// Purpose: copy probe words from a Cache chain list into
	// the frame node's target list: outer list = Cache
	// params+0x254 node -> params+0x40 node -> params+0x14 list
	// (Global[403] outer elements); the outer element at
	// buf[1] holds an inner list word at +4 (Global[336]
	// elements) whose byte count at +8 bounds the loop; each
	// inner element's first word is op9-pushed (Global[65]) into
	// buf[0]. Markers 4 on the Cache254->40 node at entry, per
	// iteration (head) and after each push.
	static void Helper_754580(ScriptThread*, uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const cache254_40 = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40);
		Marker(cache254_40, 4);
		const uint32_t type336 = (uint32_t)(uintptr_t)(DataType*)GlobalScriptsArray[336];
		const int stride336 = type336 ? *(const int*)((const char*)(uintptr_t)type336 + 0x24) : 0;
		if (stride336 <= 0)
			return;
		auto outerElemWords = [&]() -> uint32_t* {
			Node* const n = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40);
			return RawListElemPtr(ParamWord(n, 0x14), 403, (int)buf[1]);
		};
		uint32_t* const firstElem = outerElemWords();
		if (!firstElem)
			return;
		const int innerCount = (int)firstElem[2] / stride336;
		if (innerCount - 1 < 0)
			return;
		for (int esi = 0; esi <= innerCount - 1; ++esi)
		{
			Marker(cache254_40, 4);
			uint32_t* const elemWords = outerElemWords();
			if (!elemWords)
				return;
			const uint32_t innerWord = RawListElemWord(elemWords[1], 336, esi);
			ListPush65Word(buf[0], innerWord);
			Marker(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), 4);
		}
	}

	// Native 0x7546A0-0x7547B1 ret, int3 pad to 0x7547C0
	// (script-local helper called from Proc_754C70 with
	// (thread, buf) where buf = {outIndex, inIndex}).
	// Purpose: single-step probe advance over the frame node's
	// params+0x10 list (list(entity)): marker 3; an empty list
	// writes buf[1] back and returns. Otherwise clamp buf[1]
	// to the last index, marker 3, and when the element at
	// buf[1] is nonzero and its property 0x1C poll (@0x869E80)
	// is nonzero (re-polled), TriggerScript(0x44, 0xAE, {that})
	// on the element; a gained saved callstack returns with
	// buf[0] untouched. Advance: index+1 wrapping to 0 past the
	// last index, written to buf[0].
	static void Helper_7546A0(ScriptThread* t, uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		Marker(node, 3);
		const int count = RawListCount(ParamWord(node, 0x10), 65);
		if (count == 0)
		{
			buf[0] = buf[1];
			return;
		}
		Marker(node, 3);
		int esi = (int)buf[1];
		const int last = count - 1;
		if (esi > last)
			esi = 0;
		Marker(node, 3);
		Node* const elemNode = RawListElemNode(ParamWord(node, 0x10), 65, esi);
		bool advance = true;
		if (elemNode)
		{
			Marker(node, 3);
			uint32_t out = 0;
			PollEntityProp_869E80(elemNode, 0x1c, out);
			if (out != 0)
			{
				Marker(node, 3);
				uint32_t out2 = 0;
				PollEntityProp_869E80(elemNode, 0x1c, out2);
				uint32_t trigBuf[1] = { out2 };
				elemNode->TriggerScript(0x44, 0xae, (const uint8_t*)trigBuf);
				if (t && t->HasSavedCallStack())
					return;
			}
		}
		(void)advance;
		++esi;
		if (esi > last)
			esi = 0;
		buf[0] = (uint32_t)esi;
	}

	// Native 0x7547C0-0x75493B ret, int3 pad to 0x754940
	// (script-local helper called from Proc_754C70 with
	// (thread, buf) where buf = {outIndex, inIndex}).
	// Purpose: trigger the Common84->68 params+0x1F0 node's
	// script 0x44 (_86A250 @0x86A250, nullptr args) for a
	// qualifying probe: when the frame node's params+0x1C
	// mode word is 1, the Common84 params+0xA0 word must be
	// set or the Common84->68 node's params+0x294 word must
	// be 1 (else buf[0] = inIndex), then marker 5, params+0x18
	// incremented and the trigger fired; a gained saved
	// callstack returns with buf[0] untouched. Otherwise
	// (mode != 1) scan at most two params+0x04 list elements
	// from buf[1] (wrapping): an element whose params+0x40
	// mode word is 1 with params+0xA0 set gets the same
	// marker/increment/trigger on its own params+0x68 chain;
	// buf[0] receives the index after the last advance.
	static void Helper_7547C0(ScriptThread* t, uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		int edi = (int)buf[1];
		if (ParamWord(node, 0x1c) == 1)
		{
			Node* const common84 = Common84();
			if (ParamWord(common84, 0xa0) == 0)
			{
				if (ParamWord(ParamNode(common84, 0x68), 0x294) != 1)
				{
					buf[0] = (uint32_t)edi;
					return;
				}
			}
			Marker(node, 5);
			SetParamWord(node, 0x18, ParamWord(node, 0x18) + 1);
			if (Node* const target = ParamNode(ParamNode(Common84(), 0x68), 0x1f0))
				target->_86A250(0x44, nullptr);
			if (t && t->HasSavedCallStack())
				return;
			buf[0] = (uint32_t)edi;
			return;
		}
		Marker(node, 0);
		int last = RawListCount(ParamWord(node, 0x4), 65) - 1;
		int curIndex = edi;
		int counter = 1;
		bool found = false;
		for (;;)
		{
			if (!found)
			{
				Marker(node, 0);
				const uint32_t elemWord = RawListElemWord(ParamWord(node, 0x4), 65, curIndex);
				Node* const elemNode = (elemWord && IsRegisteredNode((Node*)(uintptr_t)elemWord))
					? (Node*)(uintptr_t)elemWord : nullptr;
				{
					uint32_t* const elemParams = ParamWords(elemNode, 0);
					if (elemParams && elemParams[0x40 / 4] == 1 && elemParams[0xa0 / 4] != 0)
					{
						Marker(node, 5);
						found = true;
						SetParamWord(node, 0x18, ParamWord(node, 0x18) + 1);
						if (Node* const target = ParamNode(ParamNode(elemNode, 0x68), 0x1f0))
							target->_86A250(0x44, nullptr);
						if (t && t->HasSavedCallStack())
							return;
					}
				}
				++curIndex;
				if (curIndex > last)
					curIndex = 0;
				edi = curIndex;
			}
			++counter;
			if (counter > 2)
				break;
		}
		buf[0] = (uint32_t)edi;
	}

	// Native 0x754940-0x754A5B ret, int3 pad to 0x754A60
	// (script-local helper called from Proc_754C70 with
	// (thread, buf) where buf = {outIndex, inIndex}).
	// Purpose: single-probe trigger over the frame node's
	// params+0x08 list: marker 1 twice; the element at buf[1]
	// qualifies when its params+0x44 mode word is 1, its
	// params+0x48 node's params+0x2AC word is set, and it is
	// not the Cache params+0x258 node's params+0x24 word.
	// Qualifying: marker 5, params+0x18 incremented,
	// TriggerScript(0x44, 0xAE, nullptr) on its params+0x48
	// node's params+0x2D0 node, ForceLodCalculation
	// (@0x88D0F0) on its params+0x20 node when set, and the
	// same trigger on its params+0x4C node's params+0x50
	// node; saved-callstack bails leave buf[0] untouched.
	// Advance writes the wrapped next index to buf[0].
	static void Helper_754940(ScriptThread* t, uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		Marker(node, 1);
		const int last = RawListCount(ParamWord(node, 0x8), 65) - 1;
		int index = (int)buf[1];
		Marker(node, 1);
		Node* const elemNode = RawListElemNode(ParamWord(node, 0x8), 65, index);
		if (elemNode && ParamWord(elemNode, 0x44) == 1)
		{
			Node* const inner = ParamNode(elemNode, 0x48);
			if (inner && ParamWord(inner, 0x2ac) != 0
				&& elemNode != (Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x258), 0x24))
			{
				Marker(node, 5);
				SetParamWord(node, 0x18, ParamWord(node, 0x18) + 1);
				if (Node* const target = ParamNode(inner, 0x2d0))
					target->TriggerScript(0x44, 0xae, nullptr);
				if (t && t->HasSavedCallStack())
					return;
				if (Node* const lodNode = ParamNode(elemNode, 0x20))
				{
					lodNode->ForceLodCalculation();
					if (t && t->HasSavedCallStack())
						return;
				}
				if (Node* const target2 = ParamNode(ParamNode(elemNode, 0x4c), 0x50))
					target2->TriggerScript(0x44, 0xae, nullptr);
				if (t && t->HasSavedCallStack())
					return;
			}
		}
		++index;
		if (index > last)
			index = 0;
		buf[0] = (uint32_t)index;
	}

	// Native 0x754A60-0x754B9D ret, int3 pad to 0x754BA0
	// (script-local helper called from Proc_754C70 with
	// (thread, buf) where buf = {outIndex, inIndex}).
	// Purpose: paint qualifying probes in the params+0x14
	// list: marker 4; walk from buf[1] (wrapping, at most 9
	// qualifying-candidate probes and 3 hits): an element
	// with property 0x626 poll (@0x86A6A0) nonzero (re-polled)
	// and property 0xB poll (@0x869E80) nonzero gets marker 5,
	// hit count incremented, property 8 poll node word's raw
	// +0xB4 float set to 20.0f ([0x9B3BA0]), params+0x18
	// incremented and _86A250(0x44, nullptr) on that node;
	// a gained saved callstack returns with buf[0]
	// untouched. buf[0] receives the wrapped next index.
	static void Helper_754A60(ScriptThread* t, uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		Marker(node, 4);
		const int last = RawListCount(ParamWord(node, 0x14), 65) - 1;
		int index = (int)buf[1];
		int hits = 0;
		int counter = 0;
		for (;;)
		{
			if (counter > 8)
				break;
			Marker(node, 4);
			Node* const elemNode = RawListElemNode(ParamWord(node, 0x14), 65, index);
			if (elemNode)
			{
				++counter;
				uint32_t out626 = 0;
				PollWord_86A6A0(elemNode, 0x626, out626);
				if (out626 != 0)
				{
					PollWord_86A6A0(elemNode, 0x626, out626);
					uint32_t outB = 0;
					PollEntityProp_869E80(elemNode, 0xb, outB);
					if (outB != 0)
					{
						Marker(node, 5);
						++hits;
						uint32_t out8 = 0;
						PollEntityProp_869E80(elemNode, 8, out8);
						SetParamWord(node, 0x18, ParamWord(node, 0x18) + 1);
						Node* const node8 = (Node*)(uintptr_t)out8;
						if (out8 != 0 && IsRegisteredNode(node8))
						{
							*reinterpret_cast<float*>((char*)node8 + 0xb4) = 20.0f;
							node8->_86A250(0x44, nullptr);
						}
						if (t && t->HasSavedCallStack())
							return;
					}
				}
			}
			++index;
			if (index > last)
				index = 0;
			if (hits > 2)
				break;
		}
		buf[0] = (uint32_t)index;
	}

	// Native 0x754BA0-0x754C6D ret, int3 pad to 0x754C70
	// (script-local helper called from Proc_754C70 with
	// (thread, buf) where buf = {outIndex, inIndex}).
	// Purpose: single-probe trigger over the frame node's
	// params+0x0C list: marker 2 twice; the element at buf[1]
	// qualifies when its params+0x34 mode word is 1 and its
	// params+0x20 node's params+0x4C word is set. Qualifying:
	// marker 5, params+0x18 incremented, _86A250(0x44,
	// nullptr) on its params+0x10 node, ForceLodCalculation
	// (@0x88D0F0) on its params+0x18 node when that word is
	// set; saved-callstack bails leave buf[0] untouched.
	// Advance writes the wrapped next index to buf[0].
	static void Helper_754BA0(ScriptThread* t, uint32_t* buf)
	{
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		Marker(node, 2);
		const int last = RawListCount(ParamWord(node, 0xc), 65) - 1;
		int index = (int)buf[1];
		Marker(node, 2);
		Node* const elemNode = RawListElemNode(ParamWord(node, 0xc), 65, index);
		if (elemNode && ParamWord(elemNode, 0x34) == 1)
		{
			Node* const inner20 = ParamNode(elemNode, 0x20);
			if (inner20 && ParamWord(inner20, 0x4c) != 0)
			{
				Marker(node, 5);
				SetParamWord(node, 0x18, ParamWord(node, 0x18) + 1);
				if (Node* const target = ParamNode(elemNode, 0x10))
					target->_86A250(0x44, nullptr);
				if (t && t->HasSavedCallStack())
					return;
				if (Node* const lodNode = ParamNode(elemNode, 0x18))
				{
					lodNode->ForceLodCalculation();
					if (t && t->HasSavedCallStack())
						return;
				}
			}
		}
		++index;
		if (index > last)
			index = 0;
		buf[0] = (uint32_t)index;
	}

	// Native 0x754C70 (local-only proc installed by
	// State_754FB0's Store; AddLocal x6: tINTEGER slots 0-4,
	// tTRUTH slot5), 0x754C70-0x754F72 ret, jump table
	// @0x754F88 states 0..9 -> 754CA3, 754D4E, 754D92, 754DD6,
	// 754E31, 754E8A, 754ED2, 754F16, 754CD5 x2 (read from the
	// table dwords); pop tail @0x754F73 (StackSize -= 6).
	// edi = locals base, ebx = frame node, ebp = its params.
	// Purpose: the per-frame probe updater thread: state 0
	// adjusts by 6, zeroes slots 0-4, sets slot5 (toggle)=1;
	// the common block (also states 8/9 via gate 9) journals
	// marker 5, clears params+0x18 (marker 6), cycles
	// params+0x1C 1..2 (marker 6 on wrap), then runs the
	// helpers in sequence with gates 1-7 interleaved:
	// Helper_7547C0 on slot0, Helper_754940 on slot1,
	// Helper_754A60 on slot3, the Cache258->24->48->2D0
	// TriggerScript(0x44,0xAE) chain, and when slot5 is set
	// and params+0x18 < 2: Helper_754BA0 on slot2 then
	// Helper_7547C0 on slot0 again. Finally Helper_7546A0 on
	// slot4, slot5 toggled, frame-park at state 8.
	static void Proc_754C70(ScriptThread* t)
	{
		Trace("[master_control_Probe_updater] thread 0x754c70\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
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
		auto framePark8 = [&]() {
			t->SetCurrentStackState(8);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto runHelper = [&](void (*helper)(ScriptThread*, uint32_t*), int& slot) {
			uint32_t buf[2] = { 0, (uint32_t)slot };
			ScriptThread::CurrentScriptNode = node;
			helper(t, buf);
			slot = (int)buf[0];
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
		case 2: goto blockGate2b;
		case 3: goto blockGate3b;
		case 4: goto blockGate4b;
		case 5: goto blockGate5b;
		case 6: goto blockGate6b;
		case 7: goto blockGate7b;
		case 8:
		case 9: goto blockGate9;
		}
	blockInit:
		t->AdjustStackSize(6);
		t->CurrentLocalSlot(0) = 0;
		t->CurrentLocalSlot(1) = 0;
		t->CurrentLocalSlot(2) = 0;
		t->CurrentLocalSlot(3) = 0;
		t->CurrentLocalSlot(4) = 0;
		t->CurrentLocalSlot(5) = 1;
		goto blockCommon;
	blockGate9:
		if (!gate(9))
			return;
	blockCommon:
		Marker(node, 5);
		SetParamWord(node, 0x18, 0);
		Marker(node, 6);
		{
			const int c = (int)ParamWord(node, 0x1c) + 1;
			SetParamWord(node, 0x1c, (uint32_t)c);
			if (c > 2)
			{
				Marker(node, 6);
				SetParamWord(node, 0x1c, 0);
			}
		}
		runHelper(&Helper_7547C0, t->CurrentLocalSlot(0));
	blockGate1:
		if (!gate(1))
			return;
		runHelper(&Helper_754940, t->CurrentLocalSlot(1));
	blockGate2b:
		if (!gate(2))
			return;
		runHelper(&Helper_754A60, t->CurrentLocalSlot(3));
	blockGate3b:
		if (!gate(3))
			return;
	{
		if (Node* const cache258_24 = ParamNode(ParamNode(CacheScriptNode, 0x258), 0x24))
		{
			if (Node* const target = ParamNode(ParamNode(cache258_24, 0x48), 0x2d0))
				target->TriggerScript(0x44, 0xae, nullptr);
		}
	}
	blockGate4b:
		if (!gate(4))
			return;
		if (t->CurrentLocalSlot(5) != 0 && (int)ParamWord(node, 0x18) < 2)
		{
			runHelper(&Helper_754BA0, t->CurrentLocalSlot(2));
		blockGate5b:
			if (!gate(5))
				return;
			if ((int)ParamWord(node, 0x18) < 2)
			{
				runHelper(&Helper_7547C0, t->CurrentLocalSlot(0));
			blockGate6b:
				if (!gate(6))
					return;
			}
		}
		runHelper(&Helper_7546A0, t->CurrentLocalSlot(4));
	blockGate7b:
		if (!gate(7))
			return;
		t->CurrentLocalSlot(5) = (t->CurrentLocalSlot(5) == 0) ? 1 : 0;
		framePark8();
	}

	// Native 0x7543A0 (method id 0x13C, thread Proc_754330).
	// Purpose: filter the frame node's params+0x04 probe list:
	// marker 0, Helper_62F310 under CommonScriptNode on
	// {out, params+4 list}, marker 0, delete the old list
	// (@0x8718D0 on the params+4 slot by Global[65]) and store
	// the filtered clone into params+4; Decrease tail.
	static void State_7543A0(ScriptThread* t, void*)
	{
		Trace("[master_control_Probe_updater] state 0x7543a0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Marker(node, 0);
		int pair[2] = { 0, (int)ParamWord(node, 0x4) };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62F310(t, pair);
		Marker(node, 0);
		ListDelete65Word(ParamWord(node, 0x4));
		SetParamWord(node, 0x4, (uint32_t)pair[0]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x754420 (method id 0x1A5, thread Proc_754330).
	// Purpose: marker 3, op9-push (Global[65]) args[0] into
	// the frame node's params+0x10 list; Decrease tail.
	static void State_754420(ScriptThread* t, void* args)
	{
		Trace("[master_control_Probe_updater] state 0x754420\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Marker(node, 3);
		const uint32_t value = args ? *reinterpret_cast<const uint32_t*>(args) : 0;
		ListPush65Word(ParamWord(node, 0x10), value);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x754470 (method id 0x1A4, thread Proc_754330).
	// Purpose: marker 3 twice, op7-find (Global[65]) args[0]
	// in the params+0x10 list, op4-erase that index; Decrease
	// tail.
	static void State_754470(ScriptThread* t, void* args)
	{
		Trace("[master_control_Probe_updater] state 0x754470\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Marker(node, 3);
		Marker(node, 3);
		const uint32_t value = args ? *reinterpret_cast<const uint32_t*>(args) : 0;
		const uint32_t listWord = ParamWord(node, 0x10);
		const int idx = ListFindIndex65(listWord, value);
		ListEraseAt65(listWord, idx);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x7544F0 (method id 0x15C, thread Proc_754330).
	// Purpose: marker 4, op9-push (Global[65]) args[0] into
	// the frame node's params+0x14 list; Decrease tail.
	static void State_7544F0(ScriptThread* t, void* args)
	{
		Trace("[master_control_Probe_updater] state 0x7544f0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Marker(node, 4);
		const uint32_t value = args ? *reinterpret_cast<const uint32_t*>(args) : 0;
		ListPush65Word(ParamWord(node, 0x14), value);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x754FB0 (method id 0x3F8, thread Proc_754330).
	// Purpose: merge the Cache chain probe lists into the
	// frame node's lists: marker 0 + Helper_754580 over
	// params+0x04 (index 1), marker 1 + Helper_754580 over
	// params+0x08 (index 6), marker 2 + Helper_754580 over
	// params+0x0C (index 8), bailing to Decrease on a gained
	// saved callstack between merges; then install
	// Proc_754C70 over Proc_754330 via StoreMethodInformation
	// @0x48CE10 (a2=0; CurrentScriptNode, Global[17]);
	// Decrease tail (also the early-bail target).
	static void State_754FB0(ScriptThread* t, void*)
	{
		Trace("[master_control_Probe_updater] state 0x754fb0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Marker(node, 0);
		{
			uint32_t buf[2] = { ParamWord(node, 0x4), 1 };
			ScriptThread::CurrentScriptNode = node;
			Helper_754580(t, buf);
		}
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		Marker(node, 1);
		{
			uint32_t buf[2] = { ParamWord(node, 0x8), 6 };
			ScriptThread::CurrentScriptNode = node;
			Helper_754580(t, buf);
		}
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		Marker(node, 2);
		{
			uint32_t buf[2] = { ParamWord(node, 0xc), 8 };
			ScriptThread::CurrentScriptNode = node;
			Helper_754580(t, buf);
		}
		if (t && t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		if (t)
			t->StoreMethodInformation(&Proc_754330, 0, &Proc_754C70, node,
			                          (Scriptbaked*)GlobalScriptsArray[17]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_Probe_updater", "Node", false, true);

		inst->AddMember(0xcc5, nullptr, 0);
		inst->AddMember(0xcc6, nullptr, 0);
		inst->AddMember(0xcc7, nullptr, 0);
		inst->AddMember(0xcc8, nullptr, 0);
		inst->AddMember(0xcc9, nullptr, 0);
		inst->AddMember(0xcca, nullptr, 0);
		inst->AddMember(0xccb, nullptr, 0);

		inst->AddMethod(0x13c, &Proc_754330, &State_7543A0);
		inst->AddMethod(0x15c, &Proc_754330, &State_7544F0);
		inst->AddMethod(0x1a4, &Proc_754330, &State_754470);
		inst->AddMethod(0x1a5, &Proc_754330, &State_754420);
		inst->AddMethod(0x3f8, &Proc_754330, &State_754FB0);

		inst->AddLocal(&Proc_754330, nullptr);
		inst->AddLocal(&Proc_754C70, tINTEGER);
		inst->AddLocal(&Proc_754C70, tINTEGER);
		inst->AddLocal(&Proc_754C70, tINTEGER);
		inst->AddLocal(&Proc_754C70, tINTEGER);
		inst->AddLocal(&Proc_754C70, tINTEGER);
		inst->AddLocal(&Proc_754C70, tTRUTH);

		inst->CalculateSize();

		return inst;
	};
};

master_control_Probe_updater::Create();
