// master_control_cheat_ctrl script class.
//
// Native ctor 0x734210 in TOD-GOG.exe (the
// "master_control_cheat_ctrl" string at 0x9C66D4 is pushed at
// 0x73423B and Scriptbaked ctor 0x48A530 is called at 0x734242
// with ("master_control_cheat_ctrl" @0x9C66D4, "Node" @0x9BDE64,
// 0, 1)); field_60 is stored at 0x734258:
// movl $0x72FCE0,0x60(%esi). Then 102 AddMember calls (0x48AF10;
// order/defaults unchanged below), 4 AddMethod calls (0x48A690;
// push order per triple is state, thread, id) and 9 AddLocal
// calls (0x48A700; push order is type, proc). Local types are
// the DataType* globals the ctor loads: [0xA3CEB8]=tINTEGER,
// [0xA3CEC0]=tNUMBER, [0xA3BB04]=GlobalScriptsArray[216]
// ("list(word)"-family merge list used by Proc_731C60).
//
// Registration shape: 4 methods (0x13B: thread Proc_72FCE0 =
// field_60, state State_731C20; 0x3ED: Proc_72FCE0, State_730F10;
// 0x438: thread Proc_72FD50, State_734120; 0x439: Proc_72FD50,
// State_732D00); local-only procs 0x731C60 (x6: NUMBER x3,
// GlobalScriptsArray[216], INTEGER x2; installed by State_732D00
// via StoreMethodInformation @0x48CDF0, a2=-1) and 0x732DC0 (x1:
// INTEGER; installed by State_734120 via @0x48CDF0). This is the
// cheat-menu controller: the params words initialised by the
// members below (the 0xd88..0xdc4 cheat toggles) are driven by
// the two timer/easing thread machines.
//
// Ported below: Proc_72FCE0 (field_60), Proc_72FD50,
// Proc_731C60 and Proc_732DC0 (both thread machines, all
// states), State_731C20 (0x13B), State_730F10 (0x3ED),
// State_734120 (0x438) and State_732D00 (0x439), plus helpers
// 0x72FF90/0x72FFE0/0x730030, 0x730080, 0x730310, 0x730700,
// 0x730AA0, 0x730F30 (+ wrappers 0x7323C5/0x7323F0), 0x731240,
// 0x731320, 0x731440, 0x731550, 0x7317B0, 0x731950, 0x731B70,
// 0x732420, 0x732AB0 and 0x732D30. Native code dereferences
// the current node and params unchecked; null guards in this
// file are port-side. StoreMethodInformation wrappers verified
// in GOG: 0x48CE10 forwards with a2=0 and 0x48CDF0 with a2=-1
// into 0x48CD70; both are modelled with the repo
// StoreMethodInformation convention. ListType args are
// pointers to words in this port (List*Word helpers below).
//
// TODO: nothing outstanding in this file (4/4 methods, 9/9
// locals, both thread machines, all helpers).
#include <cstddef>
#include <cstring>

class master_control_cheat_ctrl : public Scriptbaked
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
	// Purpose: raw param word by byte offset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}
	// Purpose: raw param word store by byte offset.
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
	// Purpose: one-word property poll via @0x86A6A0
	// (GetScriptEntityPropertyValue on the node itself; the
	// 0xF5 poll in State_734120). Out is zeroed first.
	static void PollScriptProp(Node* node, const int propertyId, uint32_t& out)
	{
		out = 0;
		if (node && IsRegisteredNode(node))
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}
	// Purpose: journal marker on a node when present (native
	// _86B4B0 dereferences the node unchecked).
	static void Marker(Node* node, const uint32_t marker)
	{
		if (node)
			node->_86B4B0(marker);
	}
	// Purpose: Cache params+0x254 node (root of the Cache254 ->
	// 0x2C chains in State_734120).
	static Node* Cache254()
	{
		return ParamNode(CacheScriptNode, 0x254);
	}
	// Purpose: Common params+0x84 node (compared against the
	// Cache254->2C params+0x150 word in State_734120).
	static Node* Common84()
	{
		return ParamNode(CommonScriptNode, 0x84);
	}

	// Native 0x72FCE0 (field_60; thread handler for methods
	// 0x13B/0x3ED, AddLocal x1 null), 0x72FCE0-0x72FD44 (tail
	// jmp PopFromCallstack), int3 pad to 0x72FD50; no jump
	// table (cmp/dec chain on [thread+0x40]+8 state).
	// Purpose: the cheat controller's idle park: state 0 parks
	// (state 1, Sleeping set / SleepRealTime clear, scene-time
	// read, deadline -1); states 1/2 gate pop(2) (-1 pops with
	// the plain PopFromCallstack tail, 1 returns, else parks);
	// other states pop. No stack-size adjustment (null local).
	static void Proc_72FCE0(ScriptThread* t)
	{
		Trace("[master_control_cheat_ctrl] thread 0x72fce0\n");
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

	// Native 0x72FD50 (thread handler for methods 0x438/0x439,
	// AddLocal x1 null), 0x72FD50-0x72FE04 (tail jmp
	// PopFromCallstack), jump table @0x72FE0C states 0..4 ->
	// 72FD72, 72FD9D x2, 72FDC9 x2 (read from the table
	// dwords); int3 pad to 0x72FF90. edi = frame node,
	// ebx = its params.
	// Purpose: the cheat-menu one-shot sleep thread: state 0
	// frame-parks at state 1 (+1 frame); states 1/2 gate(2),
	// then journal 4 on the frame node, clear its params+0x2C
	// and fall into the sleep tail (state 3, SetSleepTime
	// (-1.0f, false) @0x48F2E0); states 3/4 gate(4) then the
	// same sleep tail. Gate -1 pops, gate 1 is a plain ret.
	static void Proc_72FD50(ScriptThread* t)
	{
		Trace("[master_control_cheat_ctrl] thread 0x72fd50\n");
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
		if (state < 0 || state > 4)
		{
			t->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			t->SetCurrentStackState(1);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
		if (state == 1 || state == 2)
		{
			if (!gate(2))
				return;
			Marker(node, 4);
			SetParamWord(node, 0x2c, 0);
		}
		else
		{
			if (!gate(4))
				return;
		}
		t->SetCurrentStackState(3);
		t->SetSleepTime(-1.0f, false);
	}

	// Purpose: native 0x869E80 thunk poll (script-entity
	// property read into out via the node's script; out zeroed
	// first, load_ctrl PollEntityProp precedent). Used by the
	// list-element clamp helpers and the Cache264 polls.
	static void PollEntityProp(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}
	// Purpose: Cache params+0x264 node (the poll-4 / trigger
	// target chain of Helpers 731550/732AB0/730080).
	static Node* Cache264()
	{
		return ParamNode(CacheScriptNode, 0x264);
	}
	// Purpose: Cache params+0x2B0 node (target of the -13 sends
	// in Helpers 730310/730080 and the 72FF90 family).
	static Node* Cache2B0()
	{
		return ParamNode(CacheScriptNode, 0x2b0);
	}
	// Purpose: Cache params+0x258 node (the params+0x20 float
	// countdown node of Helper_730080).
	static Node* Cache258()
	{
		return ParamNode(CacheScriptNode, 0x258);
	}
	// Purpose: repo-convention ListType wrappers by global
	// index (216=list(integer) @A3BB04, 58=list(list(integer))
	// @A3B88C, 336=list(s_genericres), 403=list(list(...))):
	// args are pointers to words (op3 clear, op5 size, op9
	// push_back with the element value inline in pp[0], op10
	// index-read, op11 assign), as in master_control_save_ctrl.
	static uint32_t ListNewWord(const int globalIndex)
	{
		uint32_t word = 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (listType)
			listType->ReturnNew((void*)&word);
		return word;
	}
	static void ListDeleteWord(const uint32_t listWord, const int globalIndex)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !word)
			return;
		listType->Delete((char*)&word);
	}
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
	// Purpose: read all words of a list element into outWords
	// (native op10 index-read for multi-word struct elements;
	// load_ctrl BlockListIndexWords precedent).
	static void ListIndexWords(const uint32_t listWord, const int globalIndex, const int index, uint32_t* outWords)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !word || !outWords)
			return;
		int idx = index;
		int* pp[3] = { (int*)outWords, &idx, (int*)&word };
		listType->PerformOperation(10, pp);
	}
	// Purpose: deep clone of a list word via the element
	// type's Clone @0x8717D0 (save State_767A70 precedent);
	// returns the clone word (0 when unavailable).
	static uint32_t ListCloneWord(const uint32_t listWord, const int globalIndex)
	{
		uint32_t word = listWord;
		uint32_t dst = 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !word)
			return 0;
		listType->Clone((const int*)&word, (int*)&dst);
		return dst;
	}

	// Purpose: ControlSetup::GetControlId_Impl @0x9250E0
	// asm-shim (thiscall on the params+0x38 ControlSetup word;
	// ControlSetup.h cannot be included inside LoadScripts() --
	// master_control_save_ctrl's GetControlPos device, copied).
	int GetControlId_Impl_9250E0(const char* name)
		asm("_ZNK12ControlSetup17GetControlId_ImplEPKc");
	// Purpose: ControlSetup::IsControlPressed_Impl @0x925370
	// asm-shim (thiscall on the same word; save_ctrl device).
	bool IsControlPressed_Impl_925370(float control)
		asm("_ZNK12ControlSetup21IsControlPressed_ImplEf");
	// Purpose: control-id lookup on a raw ControlSetup word
	// (0 for a null word; native dereferences unchecked).
	static int ControlIdOf(const uint32_t setupWord, const char* name)
	{
		if (!setupWord)
			return 0;
		return (int)((master_control_cheat_ctrl*)(void*)(uintptr_t)setupWord)->GetControlId_Impl_9250E0(name);
	}
	// Purpose: control-pressed test on a raw ControlSetup word
	// (false for a null word).
	static bool ControlPressed(const uint32_t setupWord, const float control)
	{
		if (!setupWord)
			return false;
		return ((master_control_cheat_ctrl*)(void*)(uintptr_t)setupWord)->IsControlPressed_Impl_925370(control);
	}
	// Purpose: float bits of a raw word (property poll results
	// read as floats in Helper_730F30's 0xE0 adjustments).
	static float WordFloat(const uint32_t word)
	{
		return *reinterpret_cast<const float*>(&word);
	}
	// Purpose: float param word by byte offset.
	static float ParamFloat(Node* node, int byteOffset)
	{
		const uint32_t bits = ParamWord(node, byteOffset);
		return *reinterpret_cast<const float*>(&bits);
	}
	// Purpose: float param word store by byte offset.
	static void SetParamFloat(Node* node, int byteOffset, const float value)
	{
		SetParamWord(node, byteOffset, *reinterpret_cast<const uint32_t*>(&value));
	}
	// Purpose: native 0x86A6C0 CallPropertySetter(0xE0, &value)
	// float store on a node (Helper_730F30's property-0xE0
	// adjustments; null/registered guard as in save_ctrl).
	static void SetPropE0Float(Node* node, const float value)
	{
		if (node && IsRegisteredNode(node))
			node->CallPropertySetter(0xe0, &value);
	}
	// Purpose: float view of a thread local slot (the NUMBER
	// locals of Proc_731C60 read/written as floats).
	static float& LocalFloat(ScriptThread* t, const int index)
	{
		return *reinterpret_cast<float*>(&t->CurrentLocalSlot(index));
	}

	// Native 0x72FF90 (script-local helper called from
	// Proc_732DC0 with (thread, 0)). Purpose: send -13 {1} to
	// the Cache params+0x2B0 node ten times, bailing whenever
	// the thread gains a saved callstack ([thread+0x3C]).
	static void Helper_72FF90(ScriptThread* t, int*)
	{
		for (int i = 0; i <= 9; ++i)
		{
			uint32_t buf[1] = { 1 };
			SendScript(Cache2B0(), -13, buf);
			if (t && t->HasSavedCallStack())
				return;
		}
	}

	// Native 0x72FFE0 (script-local helper called from
	// Proc_732DC0 with (thread, 0)). Purpose: send -13 {0x22}
	// to the Cache params+0x2B0 node ten times, bailing on a
	// gained saved callstack. Twin of Helper_72FF90.
	static void Helper_72FFE0(ScriptThread* t, int*)
	{
		for (int i = 0; i <= 9; ++i)
		{
			uint32_t buf[1] = { 0x22 };
			SendScript(Cache2B0(), -13, buf);
			if (t && t->HasSavedCallStack())
				return;
		}
	}

	// Native 0x730030 (script-local helper called from
	// Proc_732DC0 with (thread, 0)). Purpose: send -13 {0x26}
	// to the Cache params+0x2B0 node ten times, bailing on a
	// gained saved callstack. Twin of Helper_72FF90.
	static void Helper_730030(ScriptThread* t, int*)
	{
		for (int i = 0; i <= 9; ++i)
		{
			uint32_t buf[1] = { 0x26 };
			SendScript(Cache2B0(), -13, buf);
			if (t && t->HasSavedCallStack())
				return;
		}
	}

	// Native 0x731320 (script-local helper called from
	// Helper_732420 with (thread, buf); buf[0] = list index,
	// buf[1] = signed addend). Purpose: poll property 2 on
	// the current node's params+0x20 node (journal 2), read
	// its GlobalScriptsArray[216] list element at buf[0],
	// add buf[1]; re-poll and re-read the element; when the
	// sum exceeds the element, assign the element back
	// (third poll, journal 2), else assign the sum. I.e. the
	// element becomes min(element + buf[1], element). The
	// native re-polls before every read/assign; mirrored.
	static void Helper_731320(ScriptThread*, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const target = ParamNode(node, 0x20);
		const int index = buf ? buf[0] : 0;
		const int addend = buf ? buf[1] : 0;
		uint32_t listWord = 0;
		PollEntityProp(target, 2, listWord);
		Marker(target, 2);
		const int sum = (int)ListIndexWord(listWord, 216, index) + addend;
		PollEntityProp(target, 2, listWord);
		Marker(target, 2);
		const uint32_t elem = ListIndexWord(listWord, 216, index);
		PollEntityProp(target, 2, listWord);
		Marker(target, 2);
		ListAssignWord(listWord, 216, index, sum > (int)elem ? elem : (uint32_t)sum);
	}

	// Native 0x731440 (script-local helper called from
	// Helper_731550 / Helper_732AB0 / Proc_732DC0 with
	// (thread, buf)). Purpose: twin of Helper_731320 on the
	// current node's params+0x1C node with property/marker 4:
	// element at buf[0] becomes min(element + buf[1],
	// element) in its GlobalScriptsArray[216] list.
	static void Helper_731440(ScriptThread*, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const target = ParamNode(node, 0x1c);
		const int index = buf ? buf[0] : 0;
		const int addend = buf ? buf[1] : 0;
		uint32_t listWord = 0;
		PollEntityProp(target, 4, listWord);
		Marker(target, 4);
		const int sum = (int)ListIndexWord(listWord, 216, index) + addend;
		PollEntityProp(target, 4, listWord);
		Marker(target, 4);
		const uint32_t elem = ListIndexWord(listWord, 216, index);
		PollEntityProp(target, 4, listWord);
		Marker(target, 4);
		ListAssignWord(listWord, 216, index, sum > (int)elem ? elem : (uint32_t)sum);
	}

	// Purpose: script-local modelling of the native
	// StructType ops on the s_genericres slot
	// (GlobalScriptsArray[255]; entity/number fields -- no
	// string or list fields are modelled here) for
	// Helper_730F30: ReturnNew is a zeroed Size-word buffer,
	// Delete frees it, and the per-element Clone (@0x87AD80)
	// is the repo op10 index-read of the whole struct element
	// into the slot buffer. Buffers are new[]'d here (native
	// uses the game allocator; not script-observable).
	static uint32_t* GenericResNew()
	{
		DataType* const type = (DataType*)GlobalScriptsArray[255];
		const unsigned int size = type ? type->Size : 0;
		return new uint32_t[size]();
	}
	// Native 0x730F30 (script-local helper called via the
	// 0x48F360 trampoline from Proc_732DC0 with
	// (thread, &deltaFloat) and directly from the 0x7323C5 /
	// 0x7323F0 float wrappers), 0x730F30-0x73123D ret. The
	// delta float sign selects the direction: +0.05f raises,
	// -0.05f lowers. Purpose: walk the
	// list(list(s_genericres)) (GlobalScriptsArray[403]) in
	// the Cache254->0x40 node's params+0x14 (journal 4):
	// for counter = 0,1,... while counter < count of the
	// first outer list's inner list (GlobalScriptsArray[336]
	// size divide in native), clone inner[counter] struct
	// element counter into the slot (Delete+Clone @0x87AD80
	// per iteration); when its word0 entity is nonzero:
	// via the property-0xF5 poll chain, add delta to the
	// entity's property 0xE0 float and setter it back; via
	// the property-0xF poll chain (@0x869E80), the same;
	// then via both chains again, setter the property-0xE0
	// value clamped into [0, 3.0f] (@0x9B3798; out-of-range
	// or unordered becomes 0). The native walks the raw
	// nested-list storage ([type+0x24] size divides, esi
	// stepping +4 per outer element, clone index = the loop
	// counter); modelled with the repo PerformOperation
	// nested-list reads above (double-check: the count
	// bound read and the clone-index pairing are the
	// literal native reads). Slot ReturnNew/Delete at entry
	// and exit (@0x87AE70/@0x87AE10 on GlobalScriptsArray[255]).
	static void Helper_730F30(ScriptThread*, float* deltaBuf)
	{
		const float delta = deltaBuf ? *deltaBuf : 0.0f;
		uint32_t* const slot = GenericResNew();
		DataType* const elemType = (DataType*)GlobalScriptsArray[255];
		const unsigned int elemSize = elemType ? elemType->Size : 0;
		int counter = -1;
		for (;;)
		{
			Node* const node40 = ParamNode(Cache254(), 0x40);
			Marker(node40, 4);
			++counter;
			const uint32_t outer = ParamWord(node40, 0x14);
			const uint32_t inner0 = ListIndexWord(outer, 403, 0);
			if (counter >= ListCountWord(inner0, 336))
				break;
			const uint32_t inner = ListIndexWord(outer, 403, counter);
			if (elemSize)
			{
				for (unsigned int w = 0; w < elemSize; ++w)
					slot[w] = 0;
				ListIndexWords(inner, 336, counter, slot);
			}
			Node* const entity = elemSize ? (Node*)(uintptr_t)slot[0] : nullptr;
			if (entity && IsRegisteredNode(entity))
			{
				//  Property-0xF5 chain: adjust by delta.
				{
					uint32_t outA = 0, outB = 0, propVal = 0;
					PollScriptProp(entity, 0xf5, outA);
					PollScriptProp(entity, 0xf5, outB);
					PollScriptProp((Node*)(uintptr_t)outB, 0xe0, propVal);
					SetPropE0Float((Node*)(uintptr_t)outA, delta + WordFloat(propVal));
				}
				//  Property-0xF chain (@0x869E80): adjust.
				{
					uint32_t outA = 0, outB = 0, propVal = 0;
					PollEntityProp(entity, 0xf, outA);
					PollEntityProp(entity, 0xf, outB);
					PollScriptProp((Node*)(uintptr_t)outB, 0xe0, propVal);
					SetPropE0Float((Node*)(uintptr_t)outA, delta + WordFloat(propVal));
				}
				//  Property-0xF5 chain: clamp into [0, 3].
				{
					uint32_t outA = 0, outB = 0, propVal = 0;
					PollScriptProp(entity, 0xf5, outA);
					PollScriptProp(entity, 0xf5, outB);
					PollScriptProp((Node*)(uintptr_t)outB, 0xe0, propVal);
					const float v = WordFloat(propVal);
					SetPropE0Float((Node*)(uintptr_t)outA, (v >= 0.0f && v <= 3.0f) ? v : 0.0f);
				}
				//  Property-0xF chain: clamp into [0, 3].
				{
					uint32_t outA = 0, outB = 0, propVal = 0;
					PollEntityProp(entity, 0xf, outA);
					PollEntityProp(entity, 0xf, outB);
					PollScriptProp((Node*)(uintptr_t)outB, 0xe0, propVal);
					const float v = WordFloat(propVal);
					SetPropE0Float((Node*)(uintptr_t)outA, (v >= 0.0f && v <= 3.0f) ? v : 0.0f);
				}
			}
		}
		delete[] slot;
	}

	// Native 0x7323F0 (script-local wrapper, trampoline target
	// from Proc_732DC0's 0x48F360 sites alongside 0x7323C5).
	// Purpose: call Helper_730F30(thread, &{-0.05f}
	// (@0x9BF518)) -- the property-0xE0 lowering pass.
	static void Helper_7323F0(ScriptThread* t, int*)
	{
		float delta = -0.05f;
		Helper_730F30(t, &delta);
	}

	// Native 0x7323C5 (script-local wrapper at the tail of
	// Proc_731C60's range, trampoline twin of Helper_7323F0).
	// Purpose: call Helper_730F30(thread, &{+0.05f}
	// (@0x9B3BE8)) -- the property-0xE0 raising pass.
	static void Helper_7323C5(ScriptThread* t, int*)
	{
		float delta = 0.05f;
		Helper_730F30(t, &delta);
	}

	// Native 0x731240 (script-local helper called from
	// Proc_732DC0 with (thread, 0)). Purpose: on the Cache
	// params+0x2B0 node (journal 2): read its params+0x2C
	// signed index; bail when -1 or >= the count of its
	// params+0x28 list (GlobalScriptsArray[368]
	// list(s_overall_award), native [elem+8]/Size divide);
	// journal 2 again, read element word0 at the index,
	// send -6 {elem0 - params+0x24 word} to the 0x2B0 node;
	// when the thread has no saved callstack, fire
	// TriggerGlobalScript(0x260, {1}) on the Cache264->0x44
	// node chain (@0x86A340).
	static void Helper_731240(ScriptThread* t, int*)
	{
		Node* const target = Cache2B0();
		Marker(target, 2);
		const int index = (int)ParamWord(target, 0x2c);
		if (index == -1)
			return;
		const uint32_t listWord = ParamWord(target, 0x28);
		if (index >= ListCountWord(listWord, 368))
			return;
		Marker(target, 2);
		const uint32_t elem0 = ListIndexWord(ParamWord(target, 0x28), 368, (int)ParamWord(target, 0x2c));
		uint32_t buf[1] = { elem0 - ParamWord(target, 0x24) };
		SendScript(target, -6, buf);
		if (t && t->HasSavedCallStack())
			return;
		uint32_t trigBuf[1] = { 1 };
		if (Node* const trigNode = ParamNode(Cache264(), 0x44))
			trigNode->TriggerGlobalScript(0x260, trigBuf);
	}

	// Native 0x731550 (script-local helper called from
	// Proc_731C60 state 1 with (thread, &modeBuf); mode =
	// *modeBuf). Purpose: dispatch on the mode word (the
	// Helper_7317B0 match index):
	// mode 3: poll property 4 on the current node's
	// params+0x1C node (journal 4), call Helper_731440 with
	// buf {1, list216[0]}; bail on a gained saved callstack;
	// poll property 4 on the Cache264->0x10 node and
	// TriggerGlobalScript(0x399, nullptr) on the result.
	// mode 2: for i = 2..10 (skipping 5 and 7): poll 4,
	// Helper_731440 with buf {i, list216[i]}, bail on saved;
	// then the same 0x399 trigger.
	// mode 1: count = Common params+0x16C word; bail when
	// count-1 < 0. For i = 0..count-1 (skipping 10, 15, 16,
	// 17): send -15 {i, 1, 0} to the Common84->0x6C node,
	// bail on saved.
	// mode 0: CallPropertySetter(0x618, &0.0f) on the
	// Common84->0x58 node; TriggerGlobalScript(0x3C4,
	// nullptr) on the Cache264->0x10 node.
	// Other modes return immediately.
	static void Helper_731550(ScriptThread* t, int* modeBuf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const int mode = modeBuf ? *modeBuf : 0;
		if (mode == 3 || mode == 2)
		{
			Node* const target = ParamNode(node, 0x1c);
			auto trigger399 = [&]() {
				uint32_t out = 0;
				PollEntityProp(ParamNode(Cache264(), 0x10), 4, out);
				if (Node* const trigNode = (Node*)(uintptr_t)out)
					if (IsRegisteredNode(trigNode))
						trigNode->TriggerGlobalScript(0x399, nullptr);
			};
			if (mode == 3)
			{
				uint32_t listWord = 0;
				PollEntityProp(target, 4, listWord);
				Marker(target, 4);
				int buf[2] = { 1, (int)ListIndexWord(listWord, 216, 0) };
				ScriptThread::CurrentScriptNode = node;
				Helper_731440(t, buf);
				if (t && t->HasSavedCallStack())
					return;
				trigger399();
				return;
			}
			for (int i = 2; i <= 10; ++i)
			{
				if (i == 5 || i == 7)
					continue;
				uint32_t listWord = 0;
				PollEntityProp(target, 4, listWord);
				Marker(target, 4);
				int buf[2] = { i, (int)ListIndexWord(listWord, 216, i) };
				ScriptThread::CurrentScriptNode = node;
				Helper_731440(t, buf);
				if (t && t->HasSavedCallStack())
					return;
			}
			trigger399();
			return;
		}
		if (mode == 1)
		{
			const int count = (int)ParamWord(CommonScriptNode, 0x16c);
			if (count - 1 < 0)
				return;
			Node* const target = ParamNode(Common84(), 0x6c);
			for (int i = 0;; ++i)
			{
				if (i != 10 && i != 15 && i != 16 && i != 17)
				{
					uint32_t buf[3] = { (uint32_t)i, 1, 0 };
					SendScript(target, -15, buf);
					if (t && t->HasSavedCallStack())
						return;
				}
				if (i >= count - 1)
					break;
			}
			return;
		}
		if (mode == 0)
		{
			if (Node* const target = ParamNode(Common84(), 0x58))
			{
				const float zero = 0.0f;
				if (IsRegisteredNode(target))
					target->CallPropertySetter(0x618, &zero);
			}
			if (Node* const trigNode = ParamNode(Cache264(), 0x10))
				trigNode->TriggerGlobalScript(0x3c4, nullptr);
		}
	}

	// Native 0x7317B0 (script-local helper called from
	// Proc_731C60 with (thread, buf); buf[0] is the out
	// index, buf[1] the GlobalScriptsArray[216] list word to
	// match). Purpose: allocate an empty list216 (ReturnNew
	// @0x4C8A50); result = -1. Bail (write -1) when
	// count(buf[1]) <= 0 ([elem+8]/Size divide) or the Common
	// params+0x314 count-1 < 0. Else for outer index
	// i = 0..Common314-1 (journal 0x66 on the current node):
	// clone element i of the current node's params+0x1B4
	// list (GlobalScriptsArray[58] list(list(integer));
	// ListType Clone @0x8717D0 into a fresh list, Delete
	// @0x8718D0 of the clone slot after the test); when the
	// clone's count equals count(buf[1]), result = 0 and
	// walk inner j: on a word mismatch mark the outer
	// element failed; on each match result = j; when every
	// inner word matches, stop (success). Write result to
	// buf[0]; Delete the entry list. (The native failed
	// marker slot is only written on inner matches/mismatch;
	// the all-match exit is modelled directly -- double-
	// check the empty-clone edge, where the native reads
	// that slot before any inner match.)
	static void Helper_7317B0(ScriptThread*, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t newList = ListNewWord(216);
		int result = -1;
		const uint32_t listB = buf ? (uint32_t)buf[1] : 0;
		if (ListCountWord(listB, 216) > 0)
		{
			const int limit = (int)ParamWord(CommonScriptNode, 0x314);
			if (limit - 1 >= 0)
			{
				int outerIdx = 0;
				for (;;)
				{
					Marker(node, 0x66);
					const uint32_t elemOuter = ListIndexWord(ParamWord(node, 0x1b4), 58, outerIdx);
					const uint32_t cloned = ListCloneWord(elemOuter, 216);
					bool matched = false;
					if (ListCountWord(listB, 216) == ListCountWord(cloned, 216))
					{
						result = 0;
						const int cnt = ListCountWord(cloned, 216);
						matched = true;
						for (int j = 0; j < cnt; ++j)
						{
							if (ListIndexWord(listB, 216, j) != ListIndexWord(cloned, 216, j))
							{
								matched = false;
								break;
							}
							result = j;
						}
						if (cnt == 0)
							matched = false;
					}
					ListDeleteWord(cloned, 216);
					if (matched)
						break;
					++outerIdx;
					if (outerIdx > limit - 1)
						break;
				}
			}
		}
		if (buf)
			buf[0] = result;
		ListDeleteWord(newList, 216);
	}

	// Native 0x730AA0 (script-local helper called from
	// State_730F10 and Helper_731B70 with (thread, 0)).
	// Purpose: (re)build the control-id table in the current
	// node's params: store the Cache params+0x304
	// ControlSetup word into params+0x38 (journal 7), then
	// for each (marker, control name, params offset) below:
	// bail when the thread gains a saved callstack,
	// params+off = GetControlId_Impl(setup, name) @0x9250E0.
	// The offsets 0x74..0xA8 are the fourteen control slots
	// polled by Proc_731C60's IsControlPressed_Impl blocks.
	static void Helper_730AA0(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t setupWord = ParamWord(CacheScriptNode, 0x304);
		Marker(node, 7);
		SetParamWord(node, 0x38, setupWord);
		struct Step { uint32_t marker; const char* name; int off; };
		static const Step steps[] = {
			{ 0x8, "control_change_to_player", 0x3c },
			{ 0x9, "teleport", 0x40 },
			{ 0x13, "menu_show", 0x68 },
			{ 0xa, "cheat", 0x44 },
			{ 0xf, "dpad_up", 0x58 },
			{ 0x12, "add_rewind_capsule", 0x64 },
			{ 0x10, "dpad_right", 0x5c },
			{ 0x11, "dpad_left", 0x60 },
			{ 0xb, "set_god_mode", 0x48 },
			{ 0xc, "set_unlimited_ammo", 0x4c },
			{ 0xd, "set_all_loco_moves", 0x50 },
			{ 0xe, "set_all_dual_upgrades", 0x54 },
			{ 0x14, "start_stop_game_log", 0x6c },
			{ 0x15, "show_hide_game_log", 0x70 },
			{ 0x16, "r1", 0x74 },
			{ 0x17, "r2", 0x78 },
			{ 0x18, "r3", 0x7c },
			{ 0x19, "l1", 0x80 },
			{ 0x1a, "l2", 0x84 },
			{ 0x1b, "l3", 0x88 },
			{ 0x1c, "dpad_left", 0x8c },
			{ 0x1d, "dpad_right", 0x90 },
			{ 0x1e, "dpad_up", 0x94 },
			{ 0x1f, "dpad_down", 0x98 },
			{ 0x20, "cross", 0x9c },
			{ 0x21, "square", 0xa0 },
			{ 0x22, "triangle", 0xa4 },
			{ 0x23, "circle", 0xa8 },
		};
		for (unsigned i = 0; i < sizeof(steps) / sizeof(steps[0]); ++i)
		{
			if (i > 0 && t && t->HasSavedCallStack())
				return;
			const int id = ControlIdOf(setupWord, steps[i].name);
			Marker(node, steps[i].marker);
			SetParamWord(node, steps[i].off, (uint32_t)id);
		}
	}

	// Native 0x731950 (script-local helper called from
	// Helper_731B70 with (thread, 0); thread unused).
	// Purpose: rebuild the current node's params+0x1B4 list
	// (GlobalScriptsArray[58]): allocate an empty list216
	// (ReturnNew @0x4C8A50), journal 0x66, clear the
	// params+0x1B4 list (op3) and the new list (op3); push
	// the new-list word into the params+0x1B4 list
	// Common params+0x314 times (journal 0x66 per push;
	// zero pushes when that count word is 0); then for
	// index 0..3: journal 0x66, assign the new-list word at
	// that index (op11), clear the new list (op3). Finally
	// journal 0x66 and Delete the new list (@0x8718D0).
	static void Helper_731950(ScriptThread*, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t newList = ListNewWord(216);
		Marker(node, 0x66);
		ListClearWord(ParamWord(node, 0x1b4), 58);
		ListClearWord(newList, 216);
		const int count = (int)ParamWord(CommonScriptNode, 0x314);
		if (count - 1 >= 0)
		{
			for (int i = 0; i < count; ++i)
			{
				Marker(node, 0x66);
				ListPushWord(ParamWord(node, 0x1b4), newList, 58);
			}
		}
		for (int idx = 0; idx < 4; ++idx)
		{
			Marker(node, 0x66);
			ListAssignWord(ParamWord(node, 0x1b4), 58, idx, newList);
			ListClearWord(newList, 216);
		}
		Marker(node, 0x66);
		ListDeleteWord(newList, 216);
	}

	// Native 0x731B70 (script-local helper called only from
	// State_731C20 with (thread, 0)). Purpose: copy the
	// Common84 params+0x8C word into the current node's
	// params+0x1C (journal 0) and its params+0x6C word into
	// params+0x20 (journal 1); run Helper_730AA0 (control-id
	// rebuild); bail on a gained saved callstack; journal 2;
	// journal 3 with params+0x24 = 0 stored before it;
	// params+0x28 = 0; run Helper_731950 (params+0x1B4 list
	// rebuild).
	static void Helper_731B70(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const common84 = Common84();
		Marker(node, 0);
		SetParamWord(node, 0x1c, ParamWord(common84, 0x8c));
		Marker(node, 1);
		SetParamWord(node, 0x20, ParamWord(common84, 0x6c));
		ScriptThread::CurrentScriptNode = node;
		Helper_730AA0(t, nullptr);
		if (t && t->HasSavedCallStack())
			return;
		Marker(node, 2);
		SetParamWord(node, 0x24, 0);
		Marker(node, 3);
		SetParamWord(node, 0x28, 0);
		ScriptThread::CurrentScriptNode = node;
		Helper_731950(t, nullptr);
	}

	// Native 0x730080 (script-local helper called from
	// Helper_732D30 with (thread, 0)). Purpose: for params
	// offsets 0x154/0x158/0x15C/0x160 with send values
	// 1/2/3/4: when the word is nonzero, send -13
	// {Cache2B0 word, value} to the Cache params+0x2B0 node,
	// bailing on a gained saved callstack. Then the
	// params+0xB0 float countdown: when it is > 0 (comiss
	// jbe else-branch incl. unordered): Cache258 node
	// params+0x20 -= params+0xB0 (journal 3 on the 258 node
	// before the store); when the result goes < 0: journal
	// 3 again, zero it, poll property 1 on the
	// Cache264->0x10 node and TriggerGlobalScript(0x22D,
	// nullptr) on the result; return. Else (<= 0): send
	// -2 to the Common84 node with the reconstructed
	// 12-word buffer {-params+0xB0, Common84 word,
	// Common84 word, -1.0f (@0x9B3364), chain word
	// (Common84->0x68->0x254), 0, 0, 0, 1.0f, 0, 0, 0}
	// (buffer reconstructed from the aliased stack stores;
	// double-check the middle words).
	static void Helper_730080(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		static const int offs[4] = { 0x154, 0x158, 0x15c, 0x160 };
		for (int i = 0; i < 4; ++i)
		{
			if (ParamWord(node, offs[i]) == 0)
				continue;
			Node* const target = Cache2B0();
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x2b0), (uint32_t)(i + 1) };
			SendScript(target, -13, buf);
			if (t && t->HasSavedCallStack())
				return;
		}
		const float b0 = ParamFloat(node, 0xb0);
		if (b0 > 0.0f)
		{
			Node* const node258 = Cache258();
			const float rest = ParamFloat(node258, 0x20) - b0;
			Marker(node258, 3);
			SetParamFloat(node258, 0x20, rest);
			if (!(0.0f <= ParamFloat(node258, 0x20)))
			{
				Marker(node258, 3);
				SetParamFloat(node258, 0x20, 0.0f);
				uint32_t out = 0;
				PollEntityProp(ParamNode(Cache264(), 0x10), 1, out);
				if (Node* const trigNode = (Node*)(uintptr_t)out)
					if (IsRegisteredNode(trigNode))
						trigNode->TriggerGlobalScript(0x22d, nullptr);
			}
			return;
		}
		{
			Node* const common84 = Common84();
			const float negB0 = 0.0f - b0;
			const float minusOne = -1.0f;
			const float one = 1.0f;
			uint32_t buf[12] = {
				*reinterpret_cast<const uint32_t*>(&negB0),
				ParamWord(CommonScriptNode, 0x84),
				ParamWord(CommonScriptNode, 0x84),
				*reinterpret_cast<const uint32_t*>(&minusOne),
				ParamWord(ParamNode(common84, 0x68), 0x254),
				0, 0, 0, *reinterpret_cast<const uint32_t*>(&one), 0, 0, 0
			};
			SendScript(common84, -2, buf);
		}
	}

	// Native 0x730310 (script-local helper called from
	// Helper_732D30 with (thread, 0)). Purpose: for each
	// (params offset, send value) pair below: when the word
	// is nonzero, send -13 {value} to the Cache params+0x2B0
	// node once, bailing on a gained saved callstack. (The
	// offset/value map is not monotonic: 0x1A4 sends 0x10,
	// 0x170 sends 0x21.)
	static void Helper_730310(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		struct Step { int off; uint32_t value; };
		static const Step steps[] = {
			{ 0x17c, 0x5 }, { 0x180, 0x6 }, { 0x184, 0x7 }, { 0x188, 0x8 },
			{ 0x18c, 0x9 }, { 0x190, 0xa }, { 0x194, 0xb }, { 0x198, 0xc },
			{ 0x19c, 0xd }, { 0x1a0, 0xe }, { 0x1a4, 0x10 }, { 0x1a8, 0x11 },
			{ 0x1ac, 0x12 }, { 0x168, 0x13 }, { 0x16c, 0x14 }, { 0x170, 0x21 },
			{ 0x174, 0x15 }, { 0x178, 0x17 },
		};
		for (unsigned i = 0; i < sizeof(steps) / sizeof(steps[0]); ++i)
		{
			if (ParamWord(node, steps[i].off) == 0)
				continue;
			uint32_t buf[1] = { steps[i].value };
			SendScript(Cache2B0(), -13, buf);
			if (t && t->HasSavedCallStack())
				return;
		}
	}

	// Native 0x730700 (script-local helper called from
	// Helper_732D30 with (thread, 0); thread unused).
	// Purpose: reset the cheat state: journal 0x25, clear
	// params+0xB0 as a float; then for each (marker, offset)
	// pair below journal the marker and clear the word to
	// 0. The offsets 0x124, 0x150 and 0x164 are skipped in
	// native (markers 0x42/0x4D/0x52 pair straight to the
	// next cleared offset), and params+0x1A8/+0x1AC are
	// cleared bare at the end (journal 0x64 before the
	// last pair's marker only).
	static void Helper_730700(ScriptThread*, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		struct Step { uint32_t marker; int off; };
		static const Step steps[] = {
			{ 0x25, 0xb0 },
			{ 0x27, 0xb8 }, { 0x28, 0xbc }, { 0x29, 0xc0 }, { 0x2a, 0xc4 },
			{ 0x2b, 0xc8 }, { 0x2c, 0xcc }, { 0x2d, 0xd0 }, { 0x2e, 0xd4 },
			{ 0x2f, 0xd8 }, { 0x30, 0xdc }, { 0x31, 0xe0 }, { 0x32, 0xe4 },
			{ 0x33, 0xe8 }, { 0x34, 0xec }, { 0x35, 0xf0 }, { 0x36, 0xf4 },
			{ 0x37, 0xf8 }, { 0x38, 0xfc }, { 0x39, 0x100 }, { 0x3a, 0x104 },
			{ 0x3b, 0x108 }, { 0x3c, 0x10c }, { 0x3d, 0x110 }, { 0x3e, 0x114 },
			{ 0x3f, 0x118 }, { 0x40, 0x11c }, { 0x41, 0x120 }, { 0x43, 0x128 },
			{ 0x44, 0x12c }, { 0x45, 0x130 }, { 0x46, 0x134 }, { 0x47, 0x138 },
			{ 0x48, 0x13c }, { 0x49, 0x140 }, { 0x4a, 0x144 }, { 0x4b, 0x148 },
			{ 0x4c, 0x14c }, { 0x4e, 0x154 }, { 0x4f, 0x158 }, { 0x50, 0x15c },
			{ 0x51, 0x160 }, { 0x53, 0x168 }, { 0x54, 0x16c }, { 0x55, 0x170 },
			{ 0x56, 0x174 }, { 0x57, 0x178 }, { 0x58, 0x17c }, { 0x59, 0x180 },
			{ 0x5a, 0x184 }, { 0x5b, 0x188 }, { 0x5c, 0x18c }, { 0x5d, 0x190 },
			{ 0x5e, 0x194 }, { 0x5f, 0x198 }, { 0x60, 0x19c }, { 0x61, 0x1a0 },
			{ 0x62, 0x1a4 }, { 0x63, 0x1a8 },
		};
		for (unsigned i = 0; i < sizeof(steps) / sizeof(steps[0]); ++i)
		{
			Marker(node, steps[i].marker);
			SetParamWord(node, steps[i].off, 0);
		}
		Marker(node, 0x64);
		SetParamWord(node, 0x1ac, 0);
	}

	// Native 0x732420 (script-local helper called from
	// Helper_732D30 with (thread, 0)). Purpose: for each
	// (params offset, send value) pair: when the word is
	// nonzero, send -15 {value, 1, 0} to the
	// Common84->0x6C node, bailing on a gained saved
	// callstack. (Offsets 0xC8/0xCC send 5/4 -- swapped in
	// native.) Then for each (params offset, list index)
	// pair: when params+offset > 0 (signed), call
	// Helper_731320 with buf {index, params+offset value}
	// under the current node, bailing on saved. Quirk
	// preserved: the index-7 entry gates on params+0x10C
	// but passes the params+0x108 value.
	static void Helper_732420(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		struct SendStep { int off; uint32_t value; };
		static const SendStep sends[] = {
			{ 0xb8, 0 }, { 0xbc, 1 }, { 0xc0, 2 }, { 0xc4, 3 }, { 0xc8, 5 },
			{ 0xcc, 4 }, { 0xd0, 6 }, { 0xd4, 7 }, { 0xdc, 8 }, { 0xd8, 9 },
			{ 0xe0, 0xb }, { 0xe4, 0xc }, { 0xe8, 0xd }, { 0xec, 0xe },
		};
		for (unsigned i = 0; i < sizeof(sends) / sizeof(sends[0]); ++i)
		{
			if (ParamWord(node, sends[i].off) == 0)
				continue;
			uint32_t buf[3] = { sends[i].value, 1, 0 };
			SendScript(ParamNode(Common84(), 0x6c), -15, buf);
			if (t && t->HasSavedCallStack())
				return;
		}
		struct ListStep { int gateOff; int valueOff; int index; };
		static const ListStep lists[] = {
			{ 0xf0, 0xf0, 0 }, { 0xf4, 0xf4, 1 }, { 0xf8, 0xf8, 2 },
			{ 0xfc, 0xfc, 5 }, { 0x100, 0x100, 3 }, { 0x104, 0x104, 4 },
			{ 0x108, 0x108, 6 }, { 0x10c, 0x108, 7 }, { 0x110, 0x110, 9 },
			{ 0x114, 0x114, 8 }, { 0x118, 0x118, 0xb }, { 0x11c, 0x11c, 0xc },
			{ 0x120, 0x120, 0xd },
		};
		for (unsigned i = 0; i < sizeof(lists) / sizeof(lists[0]); ++i)
		{
			if ((int)ParamWord(node, lists[i].gateOff) <= 0)
				continue;
			int buf[2] = { lists[i].index, (int)ParamWord(node, lists[i].valueOff) };
			ScriptThread::CurrentScriptNode = node;
			Helper_731320(t, buf);
			if (t && t->HasSavedCallStack())
				return;
		}
	}

	// Native 0x732AB0 (script-local helper called from
	// Helper_732D30 with (thread, 0)). Purpose: for params
	// offsets 0x128..0x14C (step 4) with list indices
	// 1..0xA: when the word > 0 (signed), call
	// Helper_731440 with buf {index, word} under the
	// current node, bailing on a gained saved callstack.
	// Tail: poll property 4 on the Cache264->0x10 node and
	// TriggerGlobalScript(0x399, nullptr) on the result.
	static void Helper_732AB0(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		for (int idx = 1; idx <= 0xa; ++idx)
		{
			const int off = 0x128 + (idx - 1) * 4;
			const int value = (int)ParamWord(node, off);
			if (value <= 0)
				continue;
			int buf[2] = { idx, value };
			ScriptThread::CurrentScriptNode = node;
			Helper_731440(t, buf);
			if (t && t->HasSavedCallStack())
				return;
		}
		uint32_t out = 0;
		PollEntityProp(ParamNode(Cache264(), 0x10), 4, out);
		if (Node* const trigNode = (Node*)(uintptr_t)out)
			if (IsRegisteredNode(trigNode))
				trigNode->TriggerGlobalScript(0x399, nullptr);
	}

	// Native 0x732D30 (script-local helper called from
	// Proc_732DC0 via the 0x48F360 trampoline with
	// (thread, 0)). Purpose: run Helper_730310, then (with
	// CurrentScriptNode restored to the entry node before
	// each) Helper_730080, Helper_732AB0 and Helper_732420,
	// bailing whenever the thread gains a saved callstack;
	// finally, when params+0x1B0 is nonzero, run
	// Helper_730700 (the state reset).
	static void Helper_732D30(ScriptThread* t, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_730310(t, nullptr);
		if (t && t->HasSavedCallStack())
			return;
		ScriptThread::CurrentScriptNode = node;
		Helper_730080(t, nullptr);
		if (t && t->HasSavedCallStack())
			return;
		ScriptThread::CurrentScriptNode = node;
		Helper_732AB0(t, nullptr);
		if (t && t->HasSavedCallStack())
			return;
		ScriptThread::CurrentScriptNode = node;
		Helper_732420(t, nullptr);
		if (t && t->HasSavedCallStack())
			return;
		if (ParamWord(node, 0x1b0) != 0)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_730700(t, nullptr);
		}
	}

	// Native 0x731C60 (local-only proc installed by
	// State_732D00's StoreMethodInformation @0x48CDF0 (a2=-1);
	// AddLocal x6: tNUMBER local0..2, GlobalScriptsArray[216]
	// local3 list, tINTEGER local4..5), 0x731C60-0x7323E0 ret,
	// jump table @0x7323A0 states 0..7 -> 731C93, 732220,
	// 732262, 73229D, 732346, 731CFA x2, 731D38 (read from the
	// table dwords); int3 pad to 0x7323F0. ebx = locals base,
	// esi = frame-node params, ebp = frame node.
	// Purpose: the cheat-input watcher thread: state 0 adjusts
	// by 6, ReturnNews the local3 list (@0x4C8A50), seeds
	// local0 = 10.0f (@0x9B3BA8), local1 = 0.5f (@0x9B37C8),
	// local2 = 0, local5 = GetSceneTime() - (int)(local0 *
	// -1000.0f [@0x9BDD70]) and falls into the deadline check:
	// while local5 > GetSceneTime() (unsigned ja) run the main
	// block, else install Proc_72FD50 over self via
	// StoreMethodInformation @0x48CDF0 (GlobalScriptsArray[245])
	// and gate(7) to the pop tail. States 5/6 gate(6) into the
	// deadline check. Main block: when local2 > local1
	// (comiss jbe skip): local2 = 0 and clear the local3 list
	// (op3). For params offsets 0x74..0xA8 (step 4): when
	// IsControlPressed_Impl(setup at params+0x38, float at
	// the offset) @0x925370: op9-push the offset word into
	// local3 and local2 = 0. Then Helper_7317B0 match into
	// local4. State 1 gate(1): when local4 > -1,
	// Helper_731550(thread, &{local4}). State 2 gate(2) into
	// the store block; state 3 gate(3); tail: local2 +=
	// Scene::RealTimePassed (@0xA3DCC0), GetWorldPos
	// (@0x88CA80) on the Common84->0x50 node and
	// TriggerScript(0x32, 0x32, {pos.x, pos.y, pos.z, 1.0f,
	// 1, 2}) on the frame node (buffer reconstructed as in
	// vehicle_ai State_8052A0). State 4 gate(4) then parks at
	// state 5 frame-wait (+1). Pop tail @0x731D52: Delete the
	// local3 list (@0x8718D0), StackSize -= 6,
	// PopFromCallstack.
	static void Proc_731C60(ScriptThread* t)
	{
		Trace("[master_control_cheat_ctrl] thread 0x731c60\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			ListDeleteWord((uint32_t)t->CurrentLocalSlot(3), 216);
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
		if (state < 0 || state > 7)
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
		case 6: goto blockGate56;
		case 7: goto blockGate7;
		}
	blockInit:
		t->AdjustStackSize(6);
		t->CurrentLocalSlot(3) = (int)ListNewWord(216);
		LocalFloat(t, 0) = 10.0f;
		LocalFloat(t, 1) = 0.5f;
		LocalFloat(t, 2) = 0.0f;
		t->CurrentLocalSlot(5) = t->GetSceneTime() - (int)(LocalFloat(t, 0) * -1000.0f);
		goto blockDeadline;
	blockGate56:
		if (t->HasSavedCallStack())
		{
			if (!gate(6))
				return;
		}
	blockDeadline:
		if (!((uint32_t)t->CurrentLocalSlot(5) > (uint32_t)t->GetSceneTime()))
		{
			t->StoreMethodInformation(&Proc_731C60, -1, &Proc_72FD50, node,
			                          (Scriptbaked*)GlobalScriptsArray[245]);
		blockGate7:
			if (!gate(7))
				return;
			popTail();
			return;
		}
		if (LocalFloat(t, 2) > LocalFloat(t, 1))
		{
			LocalFloat(t, 2) = 0.0f;
			ListClearWord((uint32_t)t->CurrentLocalSlot(3), 216);
		}
		for (int off = 0x74; off <= 0xa8; off += 4)
		{
			if (ControlPressed(ParamWord(node, 0x38), ParamFloat(node, off)))
			{
				ListPushWord((uint32_t)t->CurrentLocalSlot(3), ParamWord(node, off), 216);
				LocalFloat(t, 2) = 0.0f;
			}
		}
		{
			int buf[2] = { 0, t->CurrentLocalSlot(3) };
			ScriptThread::CurrentScriptNode = node;
			Helper_7317B0(t, buf);
			t->CurrentLocalSlot(4) = buf[0];
		}
	blockGate1:
		if (!gate(1))
			return;
		if (t->CurrentLocalSlot(4) > -1)
		{
			int buf[2] = { t->CurrentLocalSlot(4), 0 };
			ScriptThread::CurrentScriptNode = node;
			Helper_731550(t, buf);
		}
	blockGate2:
		if (!gate(2))
			return;
		t->StoreMethodInformation(&Proc_731C60, -1, &Proc_72FD50, node,
		                          (Scriptbaked*)GlobalScriptsArray[245]);
	blockGate3:
		if (!gate(3))
			return;
		{
			LocalFloat(t, 2) = LocalFloat(t, 2) + Scene::RealTimePassed;
			Node* const posNode = ParamNode(Common84(), 0x50);
			Vector4f pos;
			if (posNode)
				posNode->GetWorldPos(pos);
			const float one = 1.0f;
			int trigBuf[6] = { (int)*(const uint32_t*)&pos.x,
			                   (int)*(const uint32_t*)&pos.y,
			                   (int)*(const uint32_t*)&pos.z,
			                   (int)*(const uint32_t*)&one, 1, 2 };
			if (node)
				node->TriggerScript(0x32, 0x32, (const uint8_t*)trigBuf);
		}
	blockGate4:
		if (!gate(4))
			return;
		t->SetCurrentStackState(5);
		t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	// Purpose: scene node of a node (GetScene @0x88C570), or
	// null when unavailable (load_ctrl SceneNode precedent).
	static Node* SceneNodeOf(Node* node)
	{
		if (!node)
			return nullptr;
		Entity* const sceneEnt = node->GetScene();
		return sceneEnt ? static_cast<Node*>(sceneEnt) : nullptr;
	}

	// Native 0x732DC0 (local-only proc installed by
	// State_734120's StoreMethodInformation @0x48CDF0 (a2=-1);
	// AddLocal x1: tINTEGER local0), 0x732DC0-0x73407B ret
	// (tail jmp PopFromCallstack region), jump table @0x73408C
	// states 0..0x21 -> 732DF9, 732E83, 732EB1 x2, 732F8A,
	// 732FFD, 7330A0, 733132, 733179, 7331E9, 733233, 73327E,
	// 7332C9, 733328, 733380, 733426, 733460, 7334A5, 73355D,
	// 7335A5, 733614, 73365F, 7336A9, 733705, 73390D x2,
	// 733CE4, 733D3D, 733DAC, 733E7F, 733ED2, 733F62, 733FB5,
	// 734029 (read from the table dwords); int3 pad to
	// 0x734120. esi = thread, ebx = frame-node params,
	// edi = locals base (slot0 doubles as the loop counter
	// in the press48/4C/50/54 loops), ebp = 0, [esp+0x1C] =
	// frame node, [esp+0x14] = last IsControlPressed result.
	// Purpose: the cheat-apply machine (34 states, gates
	// 1..33 in sequence; gate -1 pops StackSize -= 1, gate 1
	// is a plain ret):
	// state 0: Adjust(1); poll prop7 on the Cache264
	//   params+0x24 node (out slot = Cache params+0x390 word
	//   slot), TriggerGlobalScript(0x1C9, {out, -1.0f, 0, 0,
	//   Cache params+0x2E0 word, 1, 1} -- buffer
	//   reconstructed from the aliased stores, double-check
	//   the two unwritten middle words) on that node.
	// state 1: gate(1) -> park below.
	// states 2/3 gate(3): journal 0x1E on Cache254; store the
	//   prop7 out word into the 0x24 node's params+0x8C;
	//   SetTimeMultiplier(1.0f) on the Cache254 node's scene
	//   (@0x88C570 + @0x70EE70).
	// press(params+0x78) (@0x925370 on the params+0x38 setup
	//   word): nonzero -> Helper_730F30(+0.05f) via the
	//   0x48F360 trampoline (CurrentScriptNode = frame node).
	// state 4 gate(4); press(params+0x84): nonzero ->
	//   Helper_730F30(-0.05f) trampoline. State 5 gate(5).
	// press(params+0x44): nonzero -> the word150 chain:
	//   Cache254->0x2C params+0x150 == Common84 word: send
	//   -48 (null buf) to Common84->0x48 node; state 6 gate(6).
	//   Else params+0x158 nonzero: poll 0xF5 on the 0x2C node
	//   (@0x86A6A0), TriggerGlobalScript(0x1DE, null) on the
	//   result; state 7 gate(7). (0x158 == 0 skips straight
	//   to the trigger block.)
	// trigger block: TriggerGlobalScript(0x3D3, {Cache264
	//   params+0x24 word}) on that word's node. State 8
	//   gate(8): journal 0x3D on Cache254; store the
	//   press(params+0x44) result into the chain node's
	//   params+0x108 (the params+0x150 word node, overwritten
	//   by the poll-0xF5 out word on the poll path -- the
	//   native [esp+0x74] slot); install Proc_72FD50 over self via
	//   StoreMethodInformation @0x48CDF0 (Global[245]).
	// state 9 gate(9): press(0x58) -> Helper_732D30.
	// state 10 gate(10): press(0x5C) -> Helper_72FF90.
	// state 11 gate(11): press(0x60) -> Helper_72FFE0.
	// state 12 gate(12): press(0x64) -> Helper_731440{1,1}.
	// state 13 gate(13): poll4/TriggerGlobalScript(0x399).
	// state 14 gate(14): press(0x3C) -> the 0x158 poll chain
	//   above; state 15 gate(15) (only on that path).
	// send -18 (null buf) to the Cache258 node. State 16
	//   gate(16): send -10 (null buf) to the Cache260->0x14
	//   node. State 17 gate(17): journal 0x4C on Common84;
	//   Cache254->0x2C params+0x150 = Cache254 node word;
	//   send -9 {word150, 0} to the Cache260->0x14 node.
	// state 18 gate(18): the 0x3D3 trigger block again.
	// state 19 gate(19): journal 0x3D on Cache254; store
	//   Common84 word into the Cache260->0x14 node's
	//   params+0x108; install Proc_72FD50 over self.
	// state 20 gate(20): press(0x74) -> Helper_730030.
	// state 21 gate(21): press(0x78) -> Helper_731240.
	// state 22 gate(22): press(0x40) -> send -11 (null buf)
	//   to the Cache254->0x2C node. State 23 gate(23).
	// press(0x48): journal 3 on the frame node; toggle
	//   params+0x28 = (params+0x28 == 0). When the toggle
	//   result is nonzero: journal 3 on Common84->0x88 node,
	//   its params+0x10 = 0.0f; journal 3 on Cache258; its
	//   params+0x20 = 0.0f; park at state 0x18 frame-wait.
	//   When zero: journal 1 on the 0x88 node, its
	//   params+0x8 = 0; sprite size pass (poll1/poll8 x2 on
	//   Cache264->0x10, Sprite::GetSpriteSize @0x5422D0,
	//   SetSpriteSize(0, size.y, size.z, 0) @0x8F3AA0);
	//   fall into the 0x22D trigger block.
	// states 24/25 gate(25): journal 1 on the 0x88 node,
	//   params+0x8 = last press result; sprite pass with a
	//   poll-0xE float, GetPos @0x483620 pair, Sprite size
	//   pass and SetPos (@0x88D6C0) with
	//   {vecB.x - sizeB.x + 2.0f, vecA.z, vecA.z, 0}
	//   (buffer reconstructed from the aliased stores --
	//   double-check words 1/2); then the 0x22D trigger
	//   block: poll1 on Cache264->0x10,
	//   TriggerGlobalScript(0x22D, null) on the result.
	// state 26 gate(26): TriggerGlobalScript(0x437,
	//   {params+0x24, params+0x28}) on the Cache264->0x1C
	//   node. State 27 gate(27).
	// press(0x4C): journal 2 on the frame node; toggle
	//   params+0x24 = (params+0x24 == 0). When nonzero:
	//   slot0 = 0, then loop (state 28 gate(28) per step):
	//   slot0++ first at the gate block; while slot0 <=
	//   Common params+0x16C-1 and slot0 not in {10,15,16,17}:
	//   send -15 {slot0, 1, 0} to Common84->0x6C. When zero
	//   (or loop end): the 0x437 trigger block again.
	// state 29 gate(29): press(0x50): slot0 = 2; loop while
	//   slot0 <= 10 (slot0 == 7 takes the gate path):
	//   Helper_731440{slot0, 1}; state 30 gate(30) per step,
	//   slot0++. End: poll4/0x399 trigger.
	// state 31 gate(31): press(0x54): slot0 = 0x13; loop
	//   (state 32 gate(32) per step, slot0++): while
	//   slot0 <= 0x17 send -13 {slot0} to Cache2B0. End:
	//   send -13 {0x21}. State 33 gate(33).
	// park (@0x734041): state = 2, frame-wait (+1).
	// Pop tail @0x734078: StackSize -= 1, PopFromCallstack.
	static void Proc_732DC0(ScriptThread* t)
	{
		Trace("[master_control_cheat_ctrl] thread 0x732dc0\n");
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		uint32_t pressedWord = 0;
		uint32_t prop7Out = 0;
		uint32_t gate8NodeWord = 0;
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
		auto park2 = [&]() {
			t->SetCurrentStackState(2);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		// Purpose (lambda): IsControlPressed_Impl @0x925370 on
		// the frame node's params+0x38 setup word with the
		// float at params+off; mirrors the native result slot
		// ([esp+0x14]) in pressedWord.
		auto press = [&](const int off) -> bool {
			const bool result = ControlPressed(ParamWord(node, 0x38), ParamFloat(node, off));
			pressedWord = result ? 1 : 0;
			return result;
		};
		// Purpose (lambda): the Cache254->0x2C params+0x158
		// poll chain: when the word is nonzero, poll 0xF5 on
		// the 0x2C node (@0x86A6A0) and
		// TriggerGlobalScript(0x1DE, nullptr) on the result;
		// returns whether the chain ran.
		auto poll158Chain = [&]() -> bool {
			Node* const node2c = ParamNode(Cache254(), 0x2c);
			if (ParamWord(node2c, 0x158) == 0)
				return false;
			uint32_t out = 0;
			PollScriptProp(node2c, 0xf5, out);
			gate8NodeWord = out;
			if (Node* const target = (Node*)(uintptr_t)out)
				if (IsRegisteredNode(target))
					target->TriggerGlobalScript(0x1de, nullptr);
			return true;
		};
		// Purpose (lambda): poll property 4 on the
		// Cache264->0x10 node (@0x869E80) and
		// TriggerGlobalScript(0x399, nullptr) on the result
		// (the repeated tail of Helpers 731550/732AB0).
		auto trigger399 = [&]() {
			uint32_t out = 0;
			PollEntityProp(ParamNode(Cache264(), 0x10), 4, out);
			if (Node* const target = (Node*)(uintptr_t)out)
				if (IsRegisteredNode(target))
					target->TriggerGlobalScript(0x399, nullptr);
		};
		// Purpose (lambda): TriggerGlobalScript(0x3D3,
		// {Cache264 params+0x24 word}) on that word's node
		// (@0x733152 / @0x73357D blocks).
		auto trigger3D3 = [&]() {
			Node* const node264 = Cache264();
			const uint32_t word24 = ParamWord(node264, 0x24);
			uint32_t buf[1] = { word24 };
			if (Node* const target = (Node*)(uintptr_t)word24)
				if (IsRegisteredNode(target))
					target->TriggerGlobalScript(0x3d3, buf);
		};
		if (state < 0 || state > 0x21)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: goto blockS0;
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
		case 23: goto blockGate23;
		case 24:
		case 25: goto blockGate25;
		case 26: goto blockGate26;
		case 27: goto blockGate27;
		case 28: goto blockLoop28Gate;
		case 29: goto blockGate29;
		case 30: goto blockLoop30Gate;
		case 31: goto blockGate31;
		case 32: goto blockLoop32Gate;
		case 33: goto blockGate33;
		}
	blockS0:
		t->AdjustStackSize(1);
		{
			Node* const node264 = Cache264();
			uint32_t out = ParamWord(CacheScriptNode, 0x390);
			PollEntityProp(ParamNode(node264, 0x24), 7, out);
			prop7Out = out;
			const float minusOne = -1.0f;
			uint32_t buf[7] = { out, *reinterpret_cast<const uint32_t*>(&minusOne), 0, 0,
			                    ParamWord(CacheScriptNode, 0x2e0), 1, 1 };
			if (Node* const target = ParamNode(node264, 0x24))
				target->TriggerGlobalScript(0x1c9, buf);
		}
	blockGate1:
		if (!gate(1))
			return;
		park2();
		return;
	blockGate3:
		if (!gate(3))
			return;
		{
			Node* const cache254 = Cache254();
			Marker(cache254, 0x1e);
			Node* const node24 = ParamNode(Cache264(), 0x24);
			SetParamWord(node24, 0x8c, prop7Out);
			if (Node* const scene = SceneNodeOf(cache254))
				static_cast<Scene*>(scene)->SetTimeMultiplier(1.0f);
		}
		if (press(0x78))
		{
			ScriptThread::CurrentScriptNode = node;
			float delta = 0.05f;
			Helper_730F30(t, &delta);
		}
	blockGate4:
		if (!gate(4))
			return;
		if (press(0x84))
		{
			ScriptThread::CurrentScriptNode = node;
			float delta = -0.05f;
			Helper_730F30(t, &delta);
		}
	blockGate5:
		if (!gate(5))
			return;
		if (press(0x44))
		{
			Node* const node2c = ParamNode(Cache254(), 0x2c);
			gate8NodeWord = ParamWord(node2c, 0x150);
			Node* const common84 = Common84();
			if (common84 && ParamWord(node2c, 0x150) == (uint32_t)(uintptr_t)common84)
			{
				SendScript(ParamNode(common84, 0x48), -48, nullptr);
				if (!gate(6))
					return;
			}
			else
			{
				poll158Chain();
				if (!gate(7))
					return;
			}
		}
		goto blockTrigger3D3;
	blockGate6:
		if (!gate(6))
			return;
		goto blockTrigger3D3;
	blockGate7:
		if (!gate(7))
			return;
	blockTrigger3D3:
		trigger3D3();
	blockGate8:
		if (!gate(8))
			return;
		{
			Node* const cache254 = Cache254();
			Marker(cache254, 0x3d);
			SetParamWord((Node*)(uintptr_t)gate8NodeWord, 0x108, pressedWord);
			t->StoreMethodInformation(&Proc_732DC0, -1, &Proc_72FD50, node,
			                          (Scriptbaked*)GlobalScriptsArray[245]);
		}
	blockGate9:
		if (!gate(9))
			return;
		if (press(0x58))
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_732D30(t, nullptr);
		}
	blockGate10:
		if (!gate(10))
			return;
		if (press(0x5c))
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_72FF90(t, nullptr);
		}
	blockGate11:
		if (!gate(11))
			return;
		if (press(0x60))
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_72FFE0(t, nullptr);
		}
	blockGate12:
		if (!gate(12))
			return;
		if (press(0x64))
		{
			int buf[2] = { 1, 1 };
			ScriptThread::CurrentScriptNode = node;
			Helper_731440(t, buf);
		}
	blockGate13:
		if (!gate(13))
			return;
		trigger399();
	blockGate14:
		if (!gate(14))
			return;
		if (press(0x3c) && poll158Chain())
		{
			if (!gate(15))
				return;
		}
		goto blockSend18;
	blockGate15:
		if (!gate(15))
			return;
	blockSend18:
		SendScript(Cache258(), -18, nullptr);
	blockGate16:
		if (!gate(16))
			return;
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -10, nullptr);
	blockGate17:
		if (!gate(17))
			return;
		{
			Node* const cache254 = Cache254();
			Node* const common84 = Common84();
			Marker(common84, 0x4c);
			Node* const node2c = ParamNode(cache254, 0x2c);
			SetParamWord(node2c, 0x150, (uint32_t)(uintptr_t)cache254);
			Node* const node14 = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
			uint32_t buf[2] = { ParamWord(node2c, 0x150), 0 };
			SendScript(node14, -9, buf);
		}
	blockGate18:
		if (!gate(18))
			return;
		trigger3D3();
	blockGate19:
		if (!gate(19))
			return;
		{
			Node* const cache254 = Cache254();
			Marker(cache254, 0x3d);
			Node* const node260 = ParamNode(CacheScriptNode, 0x260);
			SetParamWord(ParamNode(node260, 0x14), 0x108, (uint32_t)(uintptr_t)Common84());
			t->StoreMethodInformation(&Proc_732DC0, -1, &Proc_72FD50, node,
			                          (Scriptbaked*)GlobalScriptsArray[245]);
		}
	blockGate20:
		if (!gate(20))
			return;
		if (press(0x74))
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_730030(t, nullptr);
		}
	blockGate21:
		if (!gate(21))
			return;
		if (press(0x78))
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_731240(t, nullptr);
		}
	blockGate22:
		if (!gate(22))
			return;
		if (press(0x40))
		{
			SendScript(ParamNode(Cache254(), 0x2c), -11, nullptr);
		}
	blockGate23:
		if (!gate(23))
			return;
		if (!press(0x48))
			goto blockPress4C;
		{
			Marker(node, 3);
			const uint32_t toggle28 = ParamWord(node, 0x28) == 0 ? 1 : 0;
			SetParamWord(node, 0x28, toggle28);
			Node* const word88 = ParamNode(Common84(), 0x88);
			if (toggle28 != 0)
			{
				Marker(word88, 3);
				SetParamFloat(word88, 0x10, 0.0f);
				Marker(Cache258(), 3);
				SetParamFloat(word88, 0x20, 0.0f);
				t->SetCurrentStackState(0x18);
				t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
				return;
			}
			Marker(word88, 1);
			SetParamWord(word88, 0x8, pressedWord);
			//  Sprite size pass (poll1/poll8 x2, then
			//  GetSpriteSize/SetSpriteSize).
			uint32_t out1 = 0, out2 = 0, out3 = 0, out4 = 0;
			PollEntityProp(ParamNode(Cache264(), 0x10), 1, out1);
			PollEntityProp((Node*)(uintptr_t)out1, 8, out2);
			PollEntityProp(ParamNode(Cache264(), 0x10), 1, out3);
			PollEntityProp((Node*)(uintptr_t)out3, 8, out4);
			Vector4f sizeVec;
			if (Node* const sprite = (Node*)(uintptr_t)out4)
				if (IsRegisteredNode(sprite) && EntityType::IsParentOf(tSprite, sprite))
					static_cast<Sprite*>(sprite)->GetSpriteSize(sizeVec);
			if (Node* const sprite = (Node*)(uintptr_t)out2)
				if (IsRegisteredNode(sprite) && EntityType::IsParentOf(tSprite, sprite))
					static_cast<Sprite*>(sprite)->SetSpriteSize(Vector4f(0.0f, sizeVec.y, sizeVec.z, 0.0f));
		}
		goto blockTrigger22D;
	blockGate25:
		if (!gate(25))
			return;
		{
			Node* const word88 = ParamNode(Common84(), 0x88);
			Marker(word88, 1);
			SetParamWord(word88, 0x8, pressedWord);
			uint32_t out1 = 0, out2 = 0, out3 = 0, out4 = 0;
			PollEntityProp(ParamNode(Cache264(), 0x10), 1, out1);
			PollEntityProp((Node*)(uintptr_t)out1, 8, out2);
			PollEntityProp(ParamNode(Cache264(), 0x10), 1, out3);
			PollEntityProp((Node*)(uintptr_t)out3, 8, out4);
			Vector4f sizeA;
			if (Node* const sprite = (Node*)(uintptr_t)out4)
				if (IsRegisteredNode(sprite) && EntityType::IsParentOf(tSprite, sprite))
					static_cast<Sprite*>(sprite)->GetSpriteSize(sizeA);
			uint32_t out5 = 0, poll14 = 0;
			PollEntityProp(ParamNode(Cache264(), 0x10), 1, out5);
			PollEntityProp((Node*)(uintptr_t)out5, 0xe, poll14);
			if (Node* const sprite = (Node*)(uintptr_t)out2)
				if (IsRegisteredNode(sprite) && EntityType::IsParentOf(tSprite, sprite))
					static_cast<Sprite*>(sprite)->SetSpriteSize(Vector4f(WordFloat(poll14), sizeA.y, sizeA.z, 0.0f));
			uint32_t outB1 = 0, outB2 = 0, outB3 = 0, outB4 = 0;
			PollEntityProp(ParamNode(Cache264(), 0x10), 1, outB1);
			PollEntityProp((Node*)(uintptr_t)outB1, 8, outB2);
			PollEntityProp(ParamNode(Cache264(), 0x10), 1, outB3);
			PollEntityProp((Node*)(uintptr_t)outB3, 8, outB4);
			Vector4f vecA;
			if (Node* const posNode = (Node*)(uintptr_t)outB4)
				if (IsRegisteredNode(posNode))
					posNode->GetPos(vecA);
			uint32_t poll1out = 0, pollDC9 = 0;
			PollEntityProp(ParamNode(Cache264(), 0x10), 1, poll1out);
			PollScriptProp(node, 0xdc9, pollDC9);
			Vector4f vecB;
			if (Node* const posNode = (Node*)(uintptr_t)pollDC9)
				if (IsRegisteredNode(posNode))
					posNode->GetPos(vecB);
			uint32_t poll1out2 = 0, poll8out = 0;
			PollEntityProp(ParamNode(Cache264(), 0x10), 1, poll1out2);
			PollEntityProp((Node*)(uintptr_t)poll1out2, 8, poll8out);
			Vector4f sizeB;
			if (Node* const sprite = (Node*)(uintptr_t)poll8out)
				if (IsRegisteredNode(sprite) && EntityType::IsParentOf(tSprite, sprite))
					static_cast<Sprite*>(sprite)->GetSpriteSize(sizeB);
			if (Node* const sprite = (Node*)(uintptr_t)outB2)
				if (IsRegisteredNode(sprite) && EntityType::IsParentOf(tSprite, sprite))
					static_cast<Sprite*>(sprite)->SetPos(Vector4f(vecB.x - sizeB.x + 2.0f, vecA.z, vecA.z, 0.0f));
		}
	blockTrigger22D:
		{
			uint32_t out = 0;
			PollEntityProp(ParamNode(Cache264(), 0x10), 1, out);
			if (Node* const target = (Node*)(uintptr_t)out)
				if (IsRegisteredNode(target))
					target->TriggerGlobalScript(0x22d, nullptr);
		}
	blockGate26:
		if (!gate(26))
			return;
		{
			Node* const node1C = ParamNode(Cache264(), 0x1c);
			uint32_t buf[2] = { ParamWord(node, 0x24), ParamWord(node, 0x28) };
			if (node1C)
				node1C->TriggerGlobalScript(0x437, buf);
		}
	blockGate27:
		if (!gate(27))
			return;
	blockPress4C:
		if (press(0x4c))
		{
			Marker(node, 2);
			const uint32_t toggle24 = ParamWord(node, 0x24) == 0 ? 1 : 0;
			SetParamWord(node, 0x24, toggle24);
			if (toggle24 == 0)
			{
				Node* const node1C = ParamNode(Cache264(), 0x1c);
				uint32_t buf[2] = { ParamWord(node, 0x24), ParamWord(node, 0x28) };
				if (node1C)
					node1C->TriggerGlobalScript(0x437, buf);
			}
			else
			{
				t->CurrentLocalSlot(0) = 0;
				goto blockLoop28Head;
			}
		}
		goto blockGate29;
	blockLoop28Gate:
		if (!gate(28))
			return;
		++t->CurrentLocalSlot(0);
	blockLoop28Head:
		if (t->CurrentLocalSlot(0) > (int)ParamWord(CommonScriptNode, 0x16c) - 1)
			goto blockTrigger437B;
		if (t->CurrentLocalSlot(0) == 10 || t->CurrentLocalSlot(0) == 15
			|| t->CurrentLocalSlot(0) == 16 || t->CurrentLocalSlot(0) == 17)
			goto blockLoop28Gate;
		{
			uint32_t buf[3] = { (uint32_t)t->CurrentLocalSlot(0), 1, 0 };
			SendScript(ParamNode(Common84(), 0x6c), -15, buf);
		}
		goto blockLoop28Gate;
	blockTrigger437B:
		{
			Node* const node1C = ParamNode(Cache264(), 0x1c);
			uint32_t buf[2] = { ParamWord(node, 0x24), ParamWord(node, 0x28) };
			if (node1C)
				node1C->TriggerGlobalScript(0x437, buf);
		}
	blockGate29:
		if (!gate(29))
			return;
		if (press(0x50))
		{
			t->CurrentLocalSlot(0) = 2;
			goto blockLoop30Head;
		}
		goto blockGate31;
	blockLoop30Gate:
		if (!gate(30))
			return;
		++t->CurrentLocalSlot(0);
	blockLoop30Head:
		if (t->CurrentLocalSlot(0) > 10)
			goto blockTrigger399B;
		if (t->CurrentLocalSlot(0) != 7)
		{
			int buf[2] = { t->CurrentLocalSlot(0), 1 };
			ScriptThread::CurrentScriptNode = node;
			Helper_731440(t, buf);
		}
		goto blockLoop30Gate;
	blockTrigger399B:
		trigger399();
	blockGate31:
		if (!gate(31))
			return;
		if (press(0x54))
		{
			t->CurrentLocalSlot(0) = 0x13;
			goto blockLoop32Head;
		}
		goto blockGate33;
	blockLoop32Gate:
		if (!gate(32))
			return;
		++t->CurrentLocalSlot(0);
	blockLoop32Head:
		if (t->CurrentLocalSlot(0) > 0x17)
			goto blockFinalSend21;
		{
			uint32_t buf[1] = { (uint32_t)t->CurrentLocalSlot(0) };
			SendScript(Cache2B0(), -13, buf);
		}
		goto blockLoop32Gate;
	blockFinalSend21:
		{
			uint32_t buf[1] = { 0x21 };
			SendScript(Cache2B0(), -13, buf);
		}
	blockGate33:
		if (!gate(33))
			return;
		park2();
	}

	// Native 0x731C20 (method id 0x13B, thread Proc_72FCE0),
	// 0x731C20-0x731C5A (tail jmp 0x48CD50), int3 pad to
	// 0x731C60. Purpose: call Helper_731B70 (thread, 0)
	// @0x731C2F; when the thread has no saved callstack
	// ([thread+0x3C] == 0), install Proc_72FD50 over
	// Proc_72FCE0 via StoreMethodInformation @0x48CE10
	// (a2=0; CurrentScriptNode, GlobalScriptsArray[245]
	// @0xA3BB78); Decrease tail jmp.
	static void State_731C20(ScriptThread* t, void*)
	{
		Trace("[master_control_cheat_ctrl] state 0x731c20\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_731B70(t, nullptr);
		if (t && !t->HasSavedCallStack())
			t->StoreMethodInformation(&Proc_72FCE0, 0, &Proc_72FD50, node,
			                          (Scriptbaked*)GlobalScriptsArray[245]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x730F10 (method id 0x3ED, thread Proc_72FCE0),
	// 0x730F10-0x730F23 (tail jmp 0x48CD50), int3 pad to
	// 0x730F30. Purpose: call Helper_730AA0 (thread, 0)
	// @0x730F18 (the control-id table rebuild); Decrease
	// tail jmp.
	static void State_730F10(ScriptThread* t, void*)
	{
		Trace("[master_control_cheat_ctrl] state 0x730f10\n");
		Helper_730AA0(t, nullptr);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x734120 (method id 0x438, thread Proc_72FD50),
	// 0x734120-0x73420D ret, int3 pad to 0x734210. Callees:
	// _86B4B0 (0x86B4B0), send 0x869E60 (script -47),
	// property poll 0x86A6A0 (0xF5), TriggerGlobalScript
	// 0x86A340 (0x1DE), StoreMethodInformation @0x48CDF0,
	// Decrease (0x48CD50 call). Purpose: journal 4 on the
	// current node and set its params+0x2C = 1. Read the
	// Cache254->0x2C node's params+0x150 word; when it equals
	// the Common84 node word, send -47 {Common84 params+0x48
	// word} to that same word's node. Otherwise read
	// params+0x158 on the same node: when nonzero, poll
	// property 0xF5 on the 0x2C node into a word and
	// TriggerGlobalScript(0x1DE, nullptr) on it. On the send
	// and poll paths the install is skipped when the thread
	// gained a saved callstack (@0x7341E4 check); the
	// params+0x158 == 0 path stores unconditionally (@0x7341EB).
	// Install Proc_732DC0 over
	// Proc_72FD50 via StoreMethodInformation @0x48CDF0
	// (a2=-1; CurrentScriptNode, GlobalScriptsArray[245]
	// @0xA3BB78); then Decrease.
	static void State_734120(ScriptThread* t, void*)
	{
		Trace("[master_control_cheat_ctrl] state 0x734120\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Marker(node, 4);
		SetParamWord(node, 0x2c, 1);
		Node* const cache2c = ParamNode(Cache254(), 0x2c);
		const uint32_t word150 = ParamWord(cache2c, 0x150);
		Node* const common84 = Common84();
		bool storeSkipped = false;
		if (common84 && word150 == (uint32_t)(uintptr_t)common84)
		{
			const uint32_t targetWord = ParamWord(common84, 0x48);
			uint32_t buf[1] = { targetWord };
			SendScript((Node*)(uintptr_t)targetWord, -47, buf);
			storeSkipped = t && t->HasSavedCallStack();
		}
		else if (ParamWord(cache2c, 0x158) != 0)
		{
			uint32_t pollWord = 0;
			PollScriptProp(cache2c, 0xf5, pollWord);
			if (Node* const target = (Node*)(uintptr_t)pollWord)
				if (IsRegisteredNode(target))
					target->TriggerGlobalScript(0x1de, nullptr);
			storeSkipped = t && t->HasSavedCallStack();
		}
		//  The params+0x158 == 0 path jumps straight to the
		//  store (@0x7341EB) with no saved-callstack check.
		if (t && !storeSkipped)
			t->StoreMethodInformation(&Proc_72FD50, -1, &Proc_732DC0, node,
			                          (Scriptbaked*)GlobalScriptsArray[245]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x732D00 (method id 0x439, thread Proc_72FD50),
	// 0x732D00-0x732D26 (tail jmp 0x48CD50), int3 pad to
	// 0x732D30. Purpose: install Proc_731C60 over Proc_72FD50
	// via StoreMethodInformation @0x48CDF0 (a2=-1;
	// CurrentScriptNode, GlobalScriptsArray[245] @0xA3BB78);
	// Decrease tail jmp.
	static void State_732D00(ScriptThread* t, void*)
	{
		Trace("[master_control_cheat_ctrl] state 0x732d00\n");
		if (t)
			t->StoreMethodInformation(&Proc_72FD50, -1, &Proc_731C60, ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[245]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_cheat_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x72FCE0 at 0x734258 in native ctor 0x734210.
		inst->SetField60(&Proc_72FCE0);
		
		inst->AddMember(0xd67, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		inst->AddMember(0xd69, nullptr, 0);
		inst->AddMember(0xb4b, nullptr, 0);
		inst->AddMember(0xd6a, nullptr, 0);
		inst->AddMember(0xd6b, (char*)"0", 0);
		inst->AddMember(0xd6c, (char*)"true", 0);
		inst->AddMember(0xd6d, nullptr, 0);
		inst->AddMember(0xd6e, nullptr, 0);
		inst->AddMember(0xd6f, nullptr, 0);
		inst->AddMember(0xd70, nullptr, 0);
		inst->AddMember(0xd71, nullptr, 0);
		inst->AddMember(0xd72, nullptr, 0);
		inst->AddMember(0xd73, nullptr, 0);
		inst->AddMember(0xd74, nullptr, 0);
		inst->AddMember(0xd75, nullptr, 0);
		inst->AddMember(0xd76, nullptr, 0);
		inst->AddMember(0xd77, nullptr, 0);
		inst->AddMember(0xd78, nullptr, 0);
		inst->AddMember(0xc9c, nullptr, 0);
		inst->AddMember(0xd79, nullptr, 0);
		inst->AddMember(0xd7a, nullptr, 0);
		inst->AddMember(0xd7b, nullptr, 0);
		inst->AddMember(0xd7c, nullptr, 0);
		inst->AddMember(0xca3, nullptr, 0);
		inst->AddMember(0xd7d, nullptr, 0);
		inst->AddMember(0xd7e, nullptr, 0);
		inst->AddMember(0xca4, nullptr, 0);
		inst->AddMember(0xd7f, nullptr, 0);
		inst->AddMember(0xd80, nullptr, 0);
		inst->AddMember(0xd81, nullptr, 0);
		inst->AddMember(0xd82, nullptr, 0);
		inst->AddMember(0xd83, nullptr, 0);
		inst->AddMember(0xd84, nullptr, 0);
		inst->AddMember(0xd85, nullptr, 0);
		inst->AddMember(0xd86, nullptr, 0);
		inst->AddMember(0x83, nullptr, 0);
		inst->AddMember(0xd87, (char*)"0.000000", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0xd88, (char*)"false", 0);
		inst->AddMember(0xd89, (char*)"false", 0);
		inst->AddMember(0xd8a, (char*)"false", 0);
		inst->AddMember(0xd8b, (char*)"false", 0);
		inst->AddMember(0xd8c, (char*)"false", 0);
		inst->AddMember(0xd8d, (char*)"false", 0);
		inst->AddMember(0xd8e, (char*)"false", 0);
		inst->AddMember(0xd8f, (char*)"false", 0);
		inst->AddMember(0xd90, (char*)"false", 0);
		inst->AddMember(0xd91, (char*)"false", 0);
		inst->AddMember(0xd92, (char*)"false", 0);
		inst->AddMember(0xd93, (char*)"false", 0);
		inst->AddMember(0xd94, (char*)"false", 0);
		inst->AddMember(0xd95, (char*)"false", 0);
		inst->AddMember(0xd96, (char*)"0", 0);
		inst->AddMember(0xd97, (char*)"0", 0);
		inst->AddMember(0xd98, (char*)"0", 0);
		inst->AddMember(0xd99, (char*)"0", 0);
		inst->AddMember(0xd9a, (char*)"0", 0);
		inst->AddMember(0xd9b, (char*)"0", 0);
		inst->AddMember(0xd9c, (char*)"0", 0);
		inst->AddMember(0xd9d, (char*)"0", 0);
		inst->AddMember(0xd9e, (char*)"0", 0);
		inst->AddMember(0xd9f, (char*)"0", 0);
		inst->AddMember(0xda0, (char*)"0", 0);
		inst->AddMember(0xda1, (char*)"0", 0);
		inst->AddMember(0xda2, (char*)"0", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0xda3, (char*)"0", 0);
		inst->AddMember(0xda4, (char*)"0", 0);
		inst->AddMember(0xda5, (char*)"0", 0);
		inst->AddMember(0xda6, (char*)"0", 0);
		inst->AddMember(0xda7, (char*)"0", 0);
		inst->AddMember(0xda8, (char*)"0", 0);
		inst->AddMember(0xda9, (char*)"0", 0);
		inst->AddMember(0xdaa, (char*)"0", 0);
		inst->AddMember(0xdab, (char*)"0", 0);
		inst->AddMember(0xdac, (char*)"0", 0);
		inst->AddMember(0x9b, nullptr, 0);
		inst->AddMember(0xdad, (char*)"false", 0);
		inst->AddMember(0xdae, (char*)"false", 0);
		inst->AddMember(0xdaf, (char*)"false", 0);
		inst->AddMember(0xdb0, (char*)"false", 0);
		inst->AddMember(0xa3, nullptr, 0);
		inst->AddMember(0xdb1, (char*)"false", 0);
		inst->AddMember(0xdb2, (char*)"false", 0);
		inst->AddMember(0xdb3, (char*)"false", 0);
		inst->AddMember(0xdb4, (char*)"false", 0);
		inst->AddMember(0xdb5, (char*)"false", 0);
		inst->AddMember(0xdb6, (char*)"false", 0);
		inst->AddMember(0xdb7, (char*)"false", 0);
		inst->AddMember(0xdb8, (char*)"false", 0);
		inst->AddMember(0xdb9, (char*)"false", 0);
		inst->AddMember(0xdba, (char*)"false", 0);
		inst->AddMember(0xdbb, (char*)"false", 0);
		inst->AddMember(0xdbc, (char*)"false", 0);
		inst->AddMember(0xdbd, (char*)"false", 0);
		inst->AddMember(0xdbe, (char*)"false", 0);
		inst->AddMember(0xdbf, (char*)"false", 0);
		inst->AddMember(0xdc0, (char*)"false", 0);
		inst->AddMember(0xdc1, (char*)"false", 0);
		inst->AddMember(0xdc2, (char*)"false", 0);
		inst->AddMember(0xdc3, (char*)"false", 0);
		inst->AddMember(0xdc4, nullptr, 0);
		//  Registrations from native ctor 0x734210 (4 methods,
		//  9 locals, native order; field_60 0x72FCE0 above).
		inst->AddMethod(0x13b, &Proc_72FCE0, &State_731C20);
		inst->AddMethod(0x3ed, &Proc_72FCE0, &State_730F10);
		inst->AddMethod(0x438, &Proc_72FD50, &State_734120);
		inst->AddMethod(0x439, &Proc_72FD50, &State_732D00);

		inst->AddLocal(&Proc_72FCE0, nullptr);
		inst->AddLocal(&Proc_72FD50, nullptr);
		inst->AddLocal(&Proc_732DC0, tINTEGER);
		inst->AddLocal(&Proc_731C60, tNUMBER);
		inst->AddLocal(&Proc_731C60, tNUMBER);
		inst->AddLocal(&Proc_731C60, tNUMBER);
		inst->AddLocal(&Proc_731C60, (DataType*)GlobalScriptsArray[216]);
		inst->AddLocal(&Proc_731C60, tINTEGER);
		inst->AddLocal(&Proc_731C60, tINTEGER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_cheat_ctrl::Create();