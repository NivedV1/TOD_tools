// master_control_trigger_ctrl script class.
//
// Native ctor 0x7865E0 in TOD-GOG.exe (the
// "master_control_trigger_ctrl" string at 0x9C7238 is pushed at
// 0x78660B and Scriptbaked ctor 0x48A530 is called at 0x786612 with
// ("master_control_trigger_ctrl" @0x9C7238, "Node" @0x9BDE64, 0, 1));
// field_60 is stored at 0x786628: movl $0x785AD0,0x60(%esi).
// Then 5 AddMember calls (0x48AF10; 0xBC5..0xBC9, all null
// defaults), 7 AddMethod calls (0x48A690; push order per triple is
// state, thread, id) and 11 AddLocal calls (0x48A700; push order
// is type, proc).
//
// Registration shape: 7 methods (0x13C, 0x161, 0x1C2, 0x1E9, 0x1EC,
// 0x1FA, 0x1FE). Thread handlers (2): 0x785AD0 (field_60; methods
// 0x13C/0x161/0x1E9/0x1EC/0x1FE) and 0x786290 (0x1C2/0x1FA), plus
// the local-only proc 0x785EC0 pushed by 0x786290 (never registered
// as a method handler). Local types are the DataType* globals the
// ctor loads: [0xA3CEB8]=tINTEGER, [0xA3CEE0]=tEntity,
// [0xA3B9C4]=GlobalScriptsArray[136] ("s_pendinglogiccondition").
// AddLocal counts per proc (native order below) are preserved
// exactly; types are resolved instead of nulled.
//
// Ported below: Proc_785AD0 (field_60 park handler), Proc_786290
// (pending-logic pump: pushes Proc_785EC0 when the frame node's
// pending list params[0x14] is non-empty), Proc_785EC0 (the
// pending-condition processor), State_785B50 (0x13C), State_785C80
// (0x1FE), State_785D80 (0x1E9), State_785E20 (0x1EC), State_7863C0
// (0x1C2), State_786440 (0x1FA) and State_7865B0 (0x161). All
// registered handlers/bodies in this file are ported; no stubs
// remain. Native code dereferences the current node and params
// unchecked; null guards in this file are port-side.
#include <cstddef>
#include <cstring>
#include <vector>

class master_control_trigger_ctrl : public Scriptbaked
{
public:
	//  Purpose: node-pointer validity probe for parameter words
	//  that hold node pointers (copied from the
	//  master_control_load_ctrl idiom). Used when a native
	//  parameter word is re-read as a Node*.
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

	//  Purpose: read a node-pointer parameter word by byte offset,
	//  or null when it is not a plausible heap node pointer.
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / 4];
		return IsRegisteredNode(result) ? result : nullptr;
	}

	//  Purpose: read one parameter word by byte offset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}

	//  Purpose: write one parameter word by byte offset.
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}

	//  Purpose: poll one entity property word through the
	//  script-entity thunk @0x869E80 (Script->
	//  GetEntityPropertyValue(node, id, &out)); out is zeroed
	//  first. Used by State_786440's property-0x10 polls.
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: element count of a list parameter word through
	//  the list type's PerformOperation op5 (size), following the
	//  master_control_load_ctrl conventions (pp = {&count, &list}).
	static int ListCountOf(DataType* listType, const uint32_t listWord)
	{
		if (!listType || !listWord)
			return 0;
		uint32_t word = listWord;
		int count = 0;
		int* pp[2] = { &count, (int*)&word };
		listType->PerformOperation(5, pp);
		return count;
	}

	//  Purpose: pointer to the inline element words of a list
	//  parameter at an index. Native decodes the element with the
	//  two-level [[list+4]+4] + elemSize*index*4 chain; the port's
	//  list storage is a std::vector<char> (ListType::ReturnNew),
	//  so the element is decoded from the vector data instead
	//  (character_trigger_ctrl Helper_60C990 precedent), with a
	//  bounds guard. The returned storage is the element's own
	//  words (native mutates/reads them in place).
	static uint32_t* ListElemPtrOf(DataType* listType, const uint32_t listWord, const int index)
	{
		if (!listType || !listWord || index < 0 || listWord < 0x1000000)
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

	//  Purpose: index-of scan of a list parameter (PerformOperation
	//  op7, pp = {&idx, &x, &list}); returns -1 when absent.
	//  Used by the 0x1FE/0x1E9/0x1EC states and Proc_785EC0's
	//  actor probes on the params+0xC/+0x10/+0x08 entity lists.
	static int ListIndexOf(DataType* listType, const uint32_t listWord, const uint32_t valueWord)
	{
		if (!listType || !listWord)
			return -1;
		uint32_t listVar = listWord;
		uint32_t xVar = valueWord;
		int idx = -1;
		int* pp[3] = { &idx, (int*)&xVar, (int*)&listVar };
		listType->PerformOperation(7, pp);
		return idx;
	}

	//  Purpose: erase the element at an index from a list
	//  parameter (PerformOperation op4, pp = {&idx, &list}).
	static void ListEraseAt(DataType* listType, const uint32_t listWord, const int index)
	{
		if (!listType || !listWord)
			return;
		uint32_t listVar = listWord;
		int idxVar = index;
		int* pp[2] = { &idxVar, (int*)&listVar };
		listType->PerformOperation(4, pp);
	}

	//  Purpose: append one word to a list(entity) parameter
	//  (PerformOperation op9, pp = {value, &list}).
	static void ListPushWord(DataType* listType, const uint32_t listWord, const uint32_t valueWord)
	{
		if (!listType || !listWord)
			return;
		uint32_t listVar = listWord;
		int* pp[2] = { (int*)(uintptr_t)valueWord, (int*)&listVar };
		listType->PerformOperation(9, pp);
	}

	//  Purpose: script-local modelling of the native
	//  StructType::ReturnNew @0x87AE70 for the
	//  s_pendinglogiccondition local (GlobalScriptsArray[136];
	//  fields logic_condition (integer), actor (Entity) --
	//  both scalar words). The repo StructType has no ReturnNew
	//  override (DataType::ReturnNew only memsets the slot
	//  inline), so the native heap buffer is modelled with a
	//  zeroed new uint32_t[Size] whose address is stored in the
	//  slot, paired with StructBufferDelete below (the
	//  master_control_load_ctrl BlockLoadNew precedent).
	static void PendingStructNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[136];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		slot = (int)(uintptr_t)buf;
	}

	//  Purpose: paired delete for PendingStructNew (native
	//  StructType::Delete @0x87AE10 on the local slot's buffer;
	//  scalar fields own nothing, so freeing the buffer is the
	//  whole operation). The slot itself is overwritten by the
	//  caller, as native.
	static void PendingStructDelete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (buf)
			delete[] buf;
	}

	//  Purpose: native StructType::Clone @0x87AD80 self-assign
	//  form used by Proc_785EC0 (@0x785F87): the caller's stack
	//  slot holds the source struct pointer, Clone allocates a
	//  new buffer, memcpy's the (scalar) fields into it and
	//  stores the new buffer back into the slot. Returns a fresh
	//  zeroed buffer memcpy'd from srcWords; the caller deletes
	//  the old local buffer and installs this one, matching the
	//  native Delete-then-store sequence.
	static uint32_t* PendingStructCloneWords(const uint32_t* srcWords)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[136];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		if (srcWords && size)
			std::memcpy(buf, srcWords, size * sizeof(uint32_t));
		return buf;
	}

	//  Purpose: script-local modelling of the native
	//  list(s_pendinglogiccondition) op9 push (GlobalScriptsArray
	//  [69], used by State_7863C0 @0x786417). Native ListType op9
	//  appends a clone of the pointed-to struct; the repo ListType
	//  op9 memcpy-Clones from the params array itself (DataType::
	//  Clone; StructType has no Clone override), so a struct push
	//  is modelled as: op9-push a placeholder element, then
	//  op11-assign the deep clone into it (the
	//  master_control_load_ctrl BlockLoadListPushClone precedent;
	//  the fields are scalar, so the clone is a plain memcpy).
	//  Native has no op11 site here; the fixup is repo-only.
	static void PendingListPushClone(const uint32_t listWord, const uint32_t* srcWords)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[69];
		if (!listType || !listWord || !srcWords)
			return;
		uint32_t* const clone = PendingStructCloneWords(srcWords);
		uint32_t word = listWord;
		const int elemSize = *(const int*)((const char*)listType + 0x24);
		std::vector<int*> ppStorage(elemSize > 2 ? (size_t)elemSize : 2, nullptr);
		ppStorage[0] = (int*)(uintptr_t)clone[0];
		ppStorage[1] = (int*)&word;
		listType->PerformOperation(9, ppStorage.data());
		const int idx = ListCountOf(listType, listWord) - 1;
		if (idx >= 0)
		{
			uint32_t listVar = listWord;
			int idxVar = idx;
			int* pp[3] = { &idxVar, (int*)clone, (int*)&listVar };
			listType->PerformOperation(11, pp);
		}
		delete[] clone;
	}

	// Native 0x785AD0 (field_60; thread handler for methods
	// 0x13C/0x161/0x1E9/0x1EC/0x1FE, AddLocal x2: local0/local1
	// tINTEGER), 0x785AD0-0x785B49 ret, int3 pad to 0x785B50; no
	// jump table (cmp/dec chain on [thread+0x40]+8 state).
	// Purpose: idle park for this control node -- every method on
	// this thread runs, parks the thread asleep, and resumes park
	// on gate 2; it owns no logic of its own. state 0:
	// AdjustStackSize(2) (0x48E6A0) then the park tail. states
	// 1/2: saved-callstack gate index 2 (0x48E8F0); -1 -> pop
	// tail (StackSize -= 2, PopFromCallstack 0x48E470), 1 ->
	// plain ret, else (0 or no saved callstack) park. Any other
	// state pops the same way. Park @0x785B19: state=1, clear
	// SleepRealTime/set Sleeping, deadline -1 at [thread+0x2C].
	static void Proc_785AD0(ScriptThread* t)
	{
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		if (state == 0)
		{
			t->AdjustStackSize(2);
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

	// Native 0x786290 (thread handler for methods 0x1C2/0x1FA,
	// AddLocal x3: local0 s_pendinglogiccondition, local1
	// tEntity, local2 tINTEGER), 0x786290-0x78639A ret, jump table
	// @0x7863A0 states 0..4 -> 7862C0,7862E7 x2,78630A x2 (read
	// from the table dwords); int3 pad to 0x7863C0. Purpose: pump
	// for the pending-logic-condition queue on the frame node's
	// params[0x14] list -- when the queue is non-empty it pushes
	// Proc_785EC0 (the processor) onto the call stack; when empty
	// it sleeps. state 0: AdjustStackSize(3) (0x48E6A0), ReturnNew
	// local0 via Global[136] (0x87AE70), then the common tail.
	// states 1/2: gate 2; fall through to the push tail.
	// states 3/4: gate 4; fall through to the common tail.
	// Common tail @0x786324: frame node _86B4B0(4); pending-list
	// (Global[69]) count of params[0x14] != 0 -> push tail, else
	// state=1 + SetSleepTime(-1.0f, false) (0x48F2E0) and ret.
	// Push tail @0x78635D: state=3, PushToCallStack(Proc_785EC0,
	// 0, frame node, GlobalScriptsArray[252]) (0x48E700). Pop
	// cleanup @0x786382 (gate -1 / state>4): Delete local0
	// (0x87AE10), StackSize -= 3, PopFromCallstack.
	static void Proc_786290(ScriptThread* t)
	{
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		auto popCleanup = [&]() {
			PendingStructDelete(t->CurrentLocalSlot(0));
			for (int i = 0; i < 3; ++i)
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
		auto pushTail = [&]() {
			t->SetCurrentStackState(3);
			t->PushToCallStack(&Proc_785EC0, 0, node, (void*)GlobalScriptsArray[252]);
		};
		if (state < 0 || state > 4)
		{
			popCleanup();
			return;
		}
		if (state == 0)
		{
			t->AdjustStackSize(3);
			PendingStructNew(t->CurrentLocalSlot(0));
		}
		else if (state == 1 || state == 2)
		{
			if (!gate(2))
				return;
			pushTail();
			return;
		}
		else
		{
			if (!gate(4))
				return;
		}
		// Common tail @0x786324 (state 0 fallthrough and gate-4 tail).
		if (node)
			node->_86B4B0(4);
		DataType* const pendingListType = (DataType*)GlobalScriptsArray[69];
		if (ListCountOf(pendingListType, ParamWord(node, 0x14)) != 0)
		{
			pushTail();
			return;
		}
		t->SetCurrentStackState(1);
		t->SetSleepTime(-1.0f, false);
	}

	// Native 0x785EC0 (local-only proc pushed by Proc_786290;
	// AddLocal x6: local0 s_pendinglogiccondition, local1
	// tEntity, local2 tINTEGER(logic_condition copy), local3
	// tEntity(actor copy), local4 tEntity(prop-0x851 copy),
	// local5 tINTEGER(scan index)), 0x785EC0-0x786282 ret (cmp/dec
	// chain on state 0/1/2, no jump table); int3 pad to 0x786290.
	// Purpose: drain the pending-logic-condition queue entries
	// (list(s_pendinglogiccondition) at params[0x14]): for each
	// entry, log it into the frame node's entity lists by its
	// logic_condition (1 -> params[0xC], 9 -> params[0x10], when
	// the actor is not already listed), then scan the params[0x08]
	// entity list for entities whose property 0x835 equals the
	// condition and whose property 0x84F/0x851 match (triggering
	// global script 0x222 on them), with the 0x18/0x17/0x833
	// property-setter special case. state 0: AdjustStackSize(6),
	// ReturnNew local0, loop1 head. Other states pop-cleanup.
	// Loop1 @0x785F40: marker 4; pending count <= 0 -> pop
	// cleanup; marker 4; Clone element 0 into local0 (Delete old
	// local0 first); marker 4; erase element 0 (op4) from the
	// pending list; local2/local3 = entry fields; logic==1 ->
	// marker 2, op7 actor in params[0xC]: found -> loop1, else
	// marker 2 + op9 push actor; logic==9 -> marker 3, op7 actor
	// in params[0x10]: found -> loop1, else marker 3 + op9 push;
	// fall through with local5 = -1. Loop2 @0x7860AF: marker 1;
	// local5++ (=index); params[0x08] count test -> loop1 head;
	// local1 = element; poll prop 0x835 == local2: then poll
	// 0x84F, write it back (_86BB80), tSTRING-compare it against
	// "" -- equal: TriggerGlobalScript(0x222, {local3}) on the
	// element, then gate 2; non-equal: poll 0x851 into local4,
	// == local3: trigger 0x222, then gate 1; gate -1 -> pop
	// cleanup, 1 -> plain ret, else loop2. prop 0x835 != local2:
	// == 0x18 and re-poll == 0x17 and prop 0x833 == 0 ->
	// CallPropertySetter(0x7CF, {0,0}) on the element (native
	// buf[0] is a stale reused stack slot -- modelled zeroed).
	// Pop cleanup @0x785EFA: Delete local0, StackSize -= 6,
	// PopFromCallstack.
	static void Proc_785EC0(ScriptThread* t)
	{
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		DataType* const pendingListType = (DataType*)GlobalScriptsArray[69];
		DataType* const entityListType = (DataType*)GlobalScriptsArray[65];
		auto popCleanup = [&]() {
			PendingStructDelete(t->CurrentLocalSlot(0));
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
		// Resume inside loop2 after a TriggerGlobalScript (states
		// 1/2 @0x7861B0/@0x7861F0): gate 1 (state 1) or gate 2
		// (state 2), then continue the scan at its head (marker 1
		// + advance) with local5 preserved.
		bool resumeLoop2 = false;
		if (state == 1 || state == 2)
		{
			if (!gate(state))
				return;
			resumeLoop2 = true;
		}
		else if (state != 0)
		{
			popCleanup();
			return;
		}
		else
		{
			t->AdjustStackSize(6);
			PendingStructNew(t->CurrentLocalSlot(0));
		}

		bool backToLoop1 = false;
		for (;;)
		{
			if (resumeLoop2)
			{
				resumeLoop2 = false;
				goto Loop2Body;
			}
			// Loop1 head @0x785F40.
			if (node)
				node->_86B4B0(4);
			if (ListCountOf(pendingListType, ParamWord(node, 0x14)) <= 0)
			{
				popCleanup();
				return;
			}
			if (node)
				node->_86B4B0(4);
			{
				uint32_t* const elem0 = ListElemPtrOf(pendingListType, ParamWord(node, 0x14), 0);
				uint32_t* const clone = PendingStructCloneWords(elem0);
				PendingStructDelete(t->CurrentLocalSlot(0));
				t->CurrentLocalSlot(0) = (int)(uintptr_t)clone;
			}
			if (node)
				node->_86B4B0(4);
			ListEraseAt(pendingListType, ParamWord(node, 0x14), 0);
			{
				uint32_t* const entry = (uint32_t*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(0);
				const uint32_t logic = entry ? entry[0] : 0;
				const uint32_t actor = entry ? entry[1] : 0;
				t->CurrentLocalSlot(2) = (int)logic;
				t->CurrentLocalSlot(3) = (int)actor;
			}
			backToLoop1 = false;
			if ((uint32_t)t->CurrentLocalSlot(2) == 1)
			{
				if (node)
					node->_86B4B0(2);
				if (ListIndexOf(entityListType, ParamWord(node, 0x0c),
				                (uint32_t)t->CurrentLocalSlot(3)) != -1)
				{
					backToLoop1 = true;
				}
				else
				{
					if (node)
						node->_86B4B0(2);
					ListPushWord(entityListType, ParamWord(node, 0x0c),
					             (uint32_t)t->CurrentLocalSlot(3));
				}
			}
			if (!backToLoop1 && (uint32_t)t->CurrentLocalSlot(2) == 9)
			{
				if (node)
					node->_86B4B0(3);
				if (ListIndexOf(entityListType, ParamWord(node, 0x10),
				                (uint32_t)t->CurrentLocalSlot(3)) != -1)
				{
					backToLoop1 = true;
				}
				else
				{
					if (node)
						node->_86B4B0(3);
					ListPushWord(entityListType, ParamWord(node, 0x10),
					             (uint32_t)t->CurrentLocalSlot(3));
				}
			}
			if (backToLoop1)
				continue;
			t->CurrentLocalSlot(5) = -1;
		Loop2Body:
			for (;;)
			{
				if (node)
					node->_86B4B0(1);
				const int index = ++t->CurrentLocalSlot(5);
				if (index >= ListCountOf(entityListType, ParamWord(node, 0x08)))
					break;
				uint32_t* const elemPtr = ListElemPtrOf(entityListType, ParamWord(node, 0x08), index);
				const uint32_t elemWord = elemPtr ? elemPtr[0] : 0;
				t->CurrentLocalSlot(1) = (int)elemWord;
				Node* const elemNode = (Node*)(uintptr_t)elemWord;
				uint32_t poll835 = 0;
				if (elemNode)
					elemNode->GetScriptEntityPropertyValue(0x835, (uint8_t*)&poll835);
				if (poll835 != (uint32_t)t->CurrentLocalSlot(2))
				{
					// Special case @0x78621B: the logic condition
					// (local2, still in eax from the compare at
					// 0x7860FD) == 0x18, re-poll prop 0x835 ==
					// 0x17, prop 0x833 == 0.
					if ((uint32_t)t->CurrentLocalSlot(2) == 0x18)
					{
						uint32_t poll835b = 0;
						if (elemNode)
							elemNode->GetScriptEntityPropertyValue(0x835, (uint8_t*)&poll835b);
						if (poll835b == 0x17)
						{
							uint32_t poll833 = 0;
							if (elemNode)
								elemNode->GetScriptEntityPropertyValue(0x833, (uint8_t*)&poll833);
							if (poll833 == 0)
							{
								uint32_t setterBuf[2] = { 0, 0 };
								if (elemNode)
									elemNode->CallPropertySetter(0x7cf, setterBuf);
							}
						}
					}
					continue;
				}
				uint32_t poll84F = 0;
				if (elemNode)
					elemNode->GetScriptEntityPropertyValue(0x84f, (uint8_t*)&poll84F);
				if (elemNode)
					elemNode->_86BB80(0x84f, &poll84F);
				const char* const nameStr = poll84F ? (const char*)(uintptr_t)poll84F : "";
				int strBuf[2] = { (int)(uintptr_t)nameStr, (int)(uintptr_t)"" };
				if (tSTRING)
					tSTRING->PerformOperation(2, strBuf);
				if (strBuf[0] == 0)
				{
					uint32_t trigBuf[1] = { (uint32_t)t->CurrentLocalSlot(3) };
					if (elemNode)
						elemNode->TriggerGlobalScript(0x222, trigBuf);
					if (!gate(2))
						return;
					continue;
				}
				uint32_t poll851 = 0;
				if (elemNode)
					elemNode->GetScriptEntityPropertyValue(0x851, (uint8_t*)&poll851);
				t->CurrentLocalSlot(4) = (int)poll851;
				if (poll851 != (uint32_t)t->CurrentLocalSlot(3))
					continue;
				{
					uint32_t trigBuf[1] = { (uint32_t)t->CurrentLocalSlot(3) };
					if (elemNode)
						elemNode->TriggerGlobalScript(0x222, trigBuf);
				}
				if (!gate(1))
					return;
			}
			// Loop2 exhausted: back to loop1 head (@0x78627E).
		}
	}

	// Native 0x785B50 (method id 0x13C, thread Proc_785AD0)
	// (objdump). Purpose: refresh this trigger node's three
	// entity-list parameters (params[0x08]/[0x0C]/[0x10]) by
	// filtering out tagged-for-unload elements (each under
	// CommonScriptNode, journaled 1/2/3, saved-callstack bail
	// after the first two). Decrease tail.
	// @0x62F310 filters params[0x08]; @0x62F430 (reverse variant;
	// the repo @62F310 wrapper is used per camera_sound_ctrl
	// precedent) filters params[0x0C] and params[0x10]. Each old
	// list is Deleted (Global[65] Delete @0x8718D0) and replaced
	// by the filtered clone after a same-marker journal.
	static void State_785B50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		auto filterParam = [&](const int off, const uint32_t marker) {
			node->_86B4B0(marker);
			uint32_t pair[2] = { 0, ParamWord(node, off) };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			node->_86B4B0(marker);
			if (listType)
				listType->Delete((char*)&node->m_Parameters[off / sizeof(uint32_t)]);
			SetParamWord(node, off, pair[0]);
		};
		filterParam(0x08, 1);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		filterParam(0x0c, 2);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		filterParam(0x10, 3);
		thread->DecreaseStateMessageCount();
	}

	// Native 0x785C80 (method id 0x1FE, thread Proc_785AD0)
	// (objdump). Purpose: remove the argument entity (args[0])
	// from this node's params[0x0C] and params[0x10] entity lists
	// when present (index-of stored into local0, erase-at when
	// found; journals 2 around the first list, 3 around the
	// second). Decrease tail.
	static void State_785C80(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		const uint32_t arg0 = args ? *(const uint32_t*)args : 0;
		node->_86B4B0(2);
		thread->CurrentLocalSlot(0) = ListIndexOf(listType, ParamWord(node, 0x0c), arg0);
		if (thread->CurrentLocalSlot(0) != -1)
		{
			node->_86B4B0(2);
			ListEraseAt(listType, ParamWord(node, 0x0c), thread->CurrentLocalSlot(0));
		}
		node->_86B4B0(3);
		thread->CurrentLocalSlot(0) = ListIndexOf(listType, ParamWord(node, 0x10), arg0);
		if (thread->CurrentLocalSlot(0) != -1)
		{
			node->_86B4B0(3);
			ListEraseAt(listType, ParamWord(node, 0x10), thread->CurrentLocalSlot(0));
		}
		thread->DecreaseStateMessageCount();
	}

	// Native 0x785D80 (method id 0x1E9, thread Proc_785AD0)
	// (objdump). Purpose: remove the argument entity (args[0])
	// from this node's params[0x08] entity list when present
	// (index-of into local1, erase-at when found; journal 1
	// around both). Decrease tail.
	static void State_785D80(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		const uint32_t arg0 = args ? *(const uint32_t*)args : 0;
		node->_86B4B0(1);
		thread->CurrentLocalSlot(1) = ListIndexOf(listType, ParamWord(node, 0x08), arg0);
		if (thread->CurrentLocalSlot(1) > -1)
		{
			node->_86B4B0(1);
			ListEraseAt(listType, ParamWord(node, 0x08), thread->CurrentLocalSlot(1));
		}
		thread->DecreaseStateMessageCount();
	}

	// Native 0x785E20 (method id 0x1EC, thread Proc_785AD0)
	// (objdump). Purpose: add the argument entity (args[0]) to
	// this node's params[0x08] entity list when absent
	// (index-of into local1; journal 1 around both). Decrease
	// tail.
	static void State_785E20(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		const uint32_t arg0 = args ? *(const uint32_t*)args : 0;
		node->_86B4B0(1);
		thread->CurrentLocalSlot(1) = ListIndexOf(listType, ParamWord(node, 0x08), arg0);
		if (thread->CurrentLocalSlot(1) < 0)
		{
			node->_86B4B0(1);
			ListPushWord(listType, ParamWord(node, 0x08), arg0);
		}
		thread->DecreaseStateMessageCount();
	}

	// Native 0x7863C0 (method id 0x1C2, thread Proc_786290)
	// (objdump). Purpose: enqueue a pending logic condition on
	// this node's params[0x14] list: local0's fields are set from
	// the arguments ({logic_condition=args[0], actor=args[1]}),
	// journal 4, then the struct is pushed (op9 clone) and the
	// thread is woken (Sleeping bit cleared, frame-wait -1).
	// Decrease tail.
	static void State_7863C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
		uint32_t* const entry = (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(0);
		if (entry)
		{
			entry[0] = argWords ? argWords[0] : 0;
			entry[1] = argWords ? argWords[1] : 0;
		}
		node->_86B4B0(4);
		PendingListPushClone(ParamWord(node, 0x14), entry);
		thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	// Native 0x786440 (method id 0x1FA, thread Proc_786290)
	// (objdump). Purpose: broadcast a logic condition to every
	// entity in this node's params[0x08] list whose property
	// 0x835 equals 6 and whose property 0x10 matches args[2]
	// (directly, or under args[1] when prop 0x7E6 == 0 and
	// (args[2] & prop0x10) > 0): TriggerGlobalScript(0x222,
	// {args[1]}) on each, journal 1 per step, saved-callstack
	// bail to the Decrease tail. Runs only when args[0] == 6.
	// Decrease tail.
	static void State_786440(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
		auto argWord = [&](const int i) -> uint32_t { return argWords ? argWords[i] : 0; };
		if (argWord(0) != 6)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(1);
		thread->CurrentLocalSlot(2) = -1;
		for (;;)
		{
			const int index = ++thread->CurrentLocalSlot(2);
			if (index >= ListCountOf(listType, ParamWord(node, 0x08)))
				break;
			uint32_t* const elemPtr = ListElemPtrOf(listType, ParamWord(node, 0x08), index);
			const uint32_t elemWord = elemPtr ? elemPtr[0] : 0;
			thread->CurrentLocalSlot(1) = (int)elemWord;
			Node* const elemNode = (Node*)(uintptr_t)elemWord;
			uint32_t poll835 = 0;
			if (elemNode)
				elemNode->GetScriptEntityPropertyValue(0x835, (uint8_t*)&poll835);
			if (poll835 == 6)
			{
				uint32_t poll10 = 0;
				PollWord_869E80(elemNode, 0x10, poll10);
				bool fire = false;
				if (poll10 == argWord(2))
				{
					fire = true;
				}
				else
				{
					uint32_t poll7E6 = 0;
					if (elemNode)
						elemNode->GetScriptEntityPropertyValue(0x7e6, (uint8_t*)&poll7E6);
					if (poll7E6 == 0)
					{
						uint32_t poll10b = 0;
						PollWord_869E80(elemNode, 0x10, poll10b);
						if ((int32_t)(argWord(2) & poll10b) > 0)
							fire = true;
					}
				}
				if (fire)
				{
					uint32_t trigBuf[1] = { argWord(1) };
					if (elemNode)
						elemNode->TriggerGlobalScript(0x222, trigBuf);
					if (thread->HasSavedCallStack())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
			}
			node->_86B4B0(1);
		}
		thread->DecreaseStateMessageCount();
	}

	// Native 0x7865B0 (method id 0x161, thread Proc_785AD0)
	// (objdump). Purpose: hand this node over to the
	// pending-logic pump thread Proc_786290 (script
	// GlobalScriptsArray[252], @0xA3BB94) via
	// StoreMethodInformation (@0x48CE10, a2=0 stores 0). Tail
	// Decrease (@0x48CD50, tail-jumped in native).
	static void State_7865B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Proc_785AD0, 0, &Proc_786290,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[252]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_trigger_ctrl", "Node", false, true);

		inst->AddMember(0xbc5, nullptr, 0);
		inst->AddMember(0xbc6, nullptr, 0);
		inst->AddMember(0xbc7, nullptr, 0);
		inst->AddMember(0xbc8, nullptr, 0);
		inst->AddMember(0xbc9, nullptr, 0);
		//  field_60 = Proc_785AD0 (native ctor @0x7865E0 store
		//  at 0x786628).
		inst->SetField60(&Proc_785AD0);
		inst->AddMethod(0x13c, &Proc_785AD0, &State_785B50);
		inst->AddMethod(0x161, &Proc_785AD0, &State_7865B0);
		inst->AddMethod(0x1c2, &Proc_786290, &State_7863C0);
		inst->AddMethod(0x1e9, &Proc_785AD0, &State_785D80);
		inst->AddMethod(0x1ec, &Proc_785AD0, &State_785E20);
		inst->AddMethod(0x1fa, &Proc_786290, &State_786440);
		inst->AddMethod(0x1fe, &Proc_785AD0, &State_785C80);
		inst->AddLocal(&Proc_785AD0, tINTEGER);
		inst->AddLocal(&Proc_785AD0, tINTEGER);
		inst->AddLocal(&Proc_785EC0, (DataType*)GlobalScriptsArray[136]);
		inst->AddLocal(&Proc_785EC0, tEntity);
		inst->AddLocal(&Proc_785EC0, tINTEGER);
		inst->AddLocal(&Proc_785EC0, tEntity);
		inst->AddLocal(&Proc_785EC0, tEntity);
		inst->AddLocal(&Proc_785EC0, tINTEGER);
		inst->AddLocal(&Proc_786290, (DataType*)GlobalScriptsArray[136]);
		inst->AddLocal(&Proc_786290, tEntity);
		inst->AddLocal(&Proc_786290, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

master_control_trigger_ctrl::Create();
