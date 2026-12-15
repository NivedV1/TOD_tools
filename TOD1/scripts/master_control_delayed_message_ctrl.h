// master_control_delayed_message_ctrl script class.
//
// Native ctor 0x73D7D0 in TOD-GOG.exe (the
// "master_control_delayed_message_ctrl" string at 0x9C67A4 is
// pushed at 0x73D7FB and Scriptbaked ctor 0x48A530 is called at
// 0x73D802 with ("master_control_delayed_message_ctrl" @0x9C67A4,
// "Node" @0x9BDE64, 0, 1)); field_60 is stored at 0x73D818:
// movl $0x73CDD0,0x60(%esi). Then 3 AddMember calls (0x48AF10;
// 0xD5C null, 0xF6 and 0x674 "false" @0x9B36E4), 7 AddMethod calls
// (0x48A690; push order per triple is state, thread, id) and 7
// AddLocal calls (0x48A700; push order is type, proc).
//
// Registration shape: 7 methods (0x13A, 0x13C, 0x190, 0x1C5, 0x228,
// 0x272, 0x2BE). Thread handlers (2): 0x73CDD0 (field_60; methods
// 0x13A/0x13C/0x2BE) and 0x73CED0 (0x190/0x1C5/0x228/0x272). Local
// types are the DataType* globals the ctor loads:
// [0xA3CEB8]=tINTEGER, [0xA3CEC4]=tTRUTH,
// [0xA3BA38]=GlobalScriptsArray[165] ("s_delayedmessage").
// AddLocal counts per proc (native order below) are preserved
// exactly; types are resolved instead of nulled.
//
// Ported below: Proc_73CDD0 (field_60 park handler), Proc_73CED0
// (the delayed-message timer pump over params[0x04]'s
// list(s_delayedmessage)), State_73CE90 (0x2BE), State_73D640
// (0x13A), State_73D6A0 (0x13C), State_73D2D0 (0x272), State_73D3D0
// (0x1C5), State_73D4E0 (0x190) and State_73D590 (0x228). All
// registered handlers/bodies in this file are ported; no stubs
// remain. Native code dereferences the current node and params
// unchecked; null guards in this file are port-side.
#include <cstddef>
#include <cstring>
#include <vector>

class master_control_delayed_message_ctrl : public Scriptbaked
{
public:
	//  Purpose: node-pointer validity probe for parameter words
	//  that hold node pointers (copied from the
	//  master_control_load_ctrl idiom).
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

	//  Purpose: reinterpret a local/parameter word as a float
	//  (s_delayedmessage.nTimer is a number field).
	static float WordFloat(const uint32_t word)
	{
		float f;
		std::memcpy(&f, &word, sizeof(f));
		return f;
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
	//  words (Proc_73CED0 mutates nTimer in place, as native).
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

	//  Purpose: script-local modelling of the native
	//  StructType::ReturnNew @0x87AE70 for an s_delayedmessage
	//  local (GlobalScriptsArray[165]; fields pCallBack (Entity),
	//  eMessage (integer), nTimer (number), bRealTime (truth) --
	//  all scalar words). The repo StructType has no ReturnNew
	//  override (DataType::ReturnNew only memsets the slot
	//  inline), so the native heap buffer is modelled with a
	//  zeroed new uint32_t[Size] whose address is stored in the
	//  slot, paired with DelayedStructDelete below (the
	//  master_control_load_ctrl BlockLoadNew precedent).
	static void DelayedStructNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[165];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		slot = (int)(uintptr_t)buf;
	}

	//  Purpose: paired delete for DelayedStructNew (native
	//  StructType::Delete @0x87AE10 on the local slot's buffer;
	//  scalar fields own nothing, so freeing the buffer is the
	//  whole operation). The slot itself is overwritten by the
	//  caller, as native.
	static void DelayedStructDelete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (buf)
			delete[] buf;
	}

	//  Purpose: native StructType::Clone @0x87AD80 self-assign
	//  form used by the CED0/D2D0/D3D0/D6A0 sites: the caller's
	//  stack slot holds the source struct pointer, Clone
	//  allocates a new buffer, memcpy's the (scalar) fields into
	//  it and stores the new buffer back into the slot. Returns a
	//  fresh buffer memcpy'd from srcWords; the caller deletes
	//  the old local buffer and installs this one, matching the
	//  native Delete-then-store sequence.
	static uint32_t* DelayedStructCloneWords(const uint32_t* srcWords)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[165];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		if (srcWords && size)
			std::memcpy(buf, srcWords, size * sizeof(uint32_t));
		return buf;
	}

	//  Purpose: script-local modelling of the native
	//  list(s_delayedmessage) op9 push (GlobalScriptsArray[119],
	//  used by State_73D4E0 @0x73D550 and State_73D590 @0x73D600).
	//  Native ListType op9 appends a clone of the pointed-to
	//  struct; the repo ListType op9 memcpy-Clones from the
	//  params array itself (DataType::Clone; StructType has no
	//  Clone override), so a struct push is modelled as:
	//  op9-push a placeholder element, then op11-assign the
	//  clone into it (the master_control_load_ctrl
	//  BlockLoadListPushClone precedent; the fields are scalar,
	//  so the clone is a plain memcpy). Native has no op11 site
	//  here; the fixup is repo-only.
	static void DelayedListPushClone(const uint32_t listWord, const uint32_t* srcWords)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[119];
		if (!listType || !listWord || !srcWords)
			return;
		uint32_t* const clone = DelayedStructCloneWords(srcWords);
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

	// Native 0x73CDD0 (field_60; thread handler for methods
	// 0x13A/0x13C/0x2BE, AddLocal x2: local0 tINTEGER, local1
	// s_delayedmessage), 0x73CDD0-0x73CE86 ret, int3 pad to
	// 0x73CE90; no jump table (cmp/dec chain on state).
	// Purpose: idle park for this control node between queueing
	// and pumping -- method 0x13A/0x13C hand the node to the pump
	// thread (Proc_73CED0); this thread just sleeps. state 0:
	// AdjustStackSize(2) (0x48E6A0), ReturnNew local1 via
	// Global[165] (0x87AE70), then the park tail. states 1/2:
	// saved-callstack gate index 2 (0x48E8F0); -1 -> pop tail
	// (Delete local1, StackSize -= 2, PopFromCallstack), 1 ->
	// plain ret, else park. Any other state pops the same way.
	// Park @0x73CE55: state=1, clear SleepRealTime/set Sleeping,
	// deadline -1 at [thread+0x2C].
	static void Proc_73CDD0(ScriptThread* t)
	{
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			DelayedStructDelete(t->CurrentLocalSlot(1));
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		if (state == 0)
		{
			t->AdjustStackSize(2);
			DelayedStructNew(t->CurrentLocalSlot(1));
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

	// Native 0x73CED0 (thread handler for methods
	// 0x190/0x1C5/0x228/0x272, AddLocal x5: local0 tINTEGER(index),
	// local1 s_delayedmessage, local2 tTRUTH, local3
	// s_delayedmessage, local4 s_delayedmessage),
	// 0x73CED0-0x73D2B3 ret, jump table @0x73D2B4 states 0..5 ->
	// 73CF03,73D10D,73CF4B x2,73CF96 x2 (read from the table
	// dwords); int3 pad to 0x73D2D0. Purpose: the delayed-message
	// timer pump over the params[0x04] list(s_delayedmessage)
	// queue. Each pass decrements every queued message's nTimer
	// by Scene::RealTimePassed (@0xA3DCC0, bRealTime) or
	// Scene::TimePassed (@0xA3DCC4), fires
	// TriggerGlobalScript(0x1A0, {eMessage, <stale>}) on the
	// callback for expired entries (gate 1), then re-scans the
	// queue cloning each entry into local4 and erasing expired
	// ones; when the queue empties it clears params[0x08] and
	// sleeps, otherwise it frame-waits. state 0:
	// AdjustStackSize(5), ReturnNew local1/local3/local4, then
	// loop1. state 1: gate 1 inside loop1 (after a trigger).
	// states 2/3: gate 3, then the frame-wait park (state=4,
	// deadline = (SceneTimeSynced ? TotalFrames : NewFrameNumber)
	// + 1). states 4/5: gate 5, then loop1 with local0 = 0.
	// Loop1 @0x73CFB8: local0 = 0 (@0x73D139 entry re-zeroes it
	// for loop2); per element: marker 0, count test, markers 0/0,
	// nTimer -= delta by bRealTime, marker 0, !(0 > nTimer) ->
	// advance; expired: markers 0/0, trigger 0x1A0 on
	// pCallBack with buf {eMessage, stale stack word (native
	// buf[1] is never written in this block -- modelled 0)},
	// gate 1 (saved: -1 pop, 1 plain ret), advance. Loop2
	// @0x73D139: local0 = 0, marker 0; while local0 < count:
	// marker 0, clone element into local4 (Delete old local4),
	// expired (0 > nTimer): marker 0 + op4 erase at local0, else
	// local0++; marker 0. Tail: marker 0; count == 0: marker 1 +
	// params[0x08] = 0; params[0x08] != 0 -> frame-wait park,
	// else state=2 + SetSleepTime(-1.0f, false). Pop cleanup
	// @0x73D272: Delete local1/local3/local4, StackSize -= 5,
	// PopFromCallstack. Float tests use !(0 > nTimer) so NaN
	// behaviour matches comiss/jbe.
	static void Proc_73CED0(ScriptThread* t)
	{
		Node* const node = t->CurrentCallStackNode();
		const int state = t->CurrentStackState();
		DataType* const listType = (DataType*)GlobalScriptsArray[119];
		auto popCleanup = [&]() {
			DelayedStructDelete(t->CurrentLocalSlot(1));
			DelayedStructDelete(t->CurrentLocalSlot(3));
			DelayedStructDelete(t->CurrentLocalSlot(4));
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
				popCleanup();
				return false;
			}
			return result != 1;
		};
		auto frameWaitPark = [&]() {
			t->SetCurrentStackState(4);
			t->SetFrameWait((t->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state < 0 || state > 5)
		{
			popCleanup();
			return;
		}
		if (state == 1)
		{
			// Resume inside loop1 after a 0x1A0 trigger: gate 1,
			// then advance local0 and re-enter the loop head.
			if (!gate(1))
				return;
			t->CurrentLocalSlot(0) += 1;
		}
		else if (state == 2 || state == 3)
		{
			if (!gate(3))
				return;
			frameWaitPark();
			return;
		}
		else
		{
			if (state == 4 || state == 5)
			{
				if (!gate(5))
					return;
			}
			else
			{
				t->AdjustStackSize(5);
				DelayedStructNew(t->CurrentLocalSlot(1));
				DelayedStructNew(t->CurrentLocalSlot(3));
				DelayedStructNew(t->CurrentLocalSlot(4));
			}
			t->CurrentLocalSlot(0) = 0;
		}
		// Loop1 @0x73CFB8 (marker 0 at the head, @0x73CFBE).
		for (;;)
		{
			if (node)
				node->_86B4B0(0);
			if (t->CurrentLocalSlot(0) > ListCountOf(listType, ParamWord(node, 0x04)) - 1)
				break;
			uint32_t* const elem = ListElemPtrOf(listType, ParamWord(node, 0x04), t->CurrentLocalSlot(0));
			if (node)
				node->_86B4B0(0);
			if (node)
				node->_86B4B0(0);
			if (node)
				node->_86B4B0(0);
			if (elem)
			{
				const float delta = elem[3] != 0 ? Scene::RealTimePassed : Scene::TimePassed;
				const float newTimer = WordFloat(elem[2]) - delta;
				std::memcpy(&elem[2], &newTimer, sizeof(newTimer));
			}
			if (node)
				node->_86B4B0(0);
			if (elem && !(0.0f > WordFloat(elem[2])))
			{
				t->CurrentLocalSlot(0) += 1;
				continue;
			}
			if (node)
				node->_86B4B0(0);
			if (node)
				node->_86B4B0(0);
			{
				// Native buf[1] is an unwritten stale stack word
				// here (@0x73D0D3 writes only buf[0]); modelled 0.
				uint32_t trigBuf[2] = { elem ? elem[1] : 0, 0 };
				if (elem)
				{
					Node* const cbNode = (Node*)(uintptr_t)elem[0];
					if (cbNode)
						cbNode->TriggerGlobalScript(0x1a0, trigBuf);
				}
			}
			if (!gate(1))
				return;
			t->CurrentLocalSlot(0) += 1;
		}
		// Loop2 @0x73D139: re-scan, erasing expired entries.
		t->CurrentLocalSlot(0) = 0;
		if (node)
			node->_86B4B0(0);
		while (t->CurrentLocalSlot(0) < ListCountOf(listType, ParamWord(node, 0x04)))
		{
			if (node)
				node->_86B4B0(0);
			{
				uint32_t* const elem = ListElemPtrOf(listType, ParamWord(node, 0x04), t->CurrentLocalSlot(0));
				uint32_t* const clone = DelayedStructCloneWords(elem);
				DelayedStructDelete(t->CurrentLocalSlot(4));
				t->CurrentLocalSlot(4) = (int)(uintptr_t)clone;
			}
			uint32_t* const entry4 = (uint32_t*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(4);
			if (entry4 && !(0.0f > WordFloat(entry4[2])))
			{
				t->CurrentLocalSlot(0) += 1;
			}
			else
			{
				if (node)
					node->_86B4B0(0);
				ListEraseAt(listType, ParamWord(node, 0x04), t->CurrentLocalSlot(0));
			}
			if (node)
				node->_86B4B0(0);
		}
		if (node)
			node->_86B4B0(0);
		if (ListCountOf(listType, ParamWord(node, 0x04)) == 0)
		{
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0x08, 0);
		}
		if (ParamWord(node, 0x08) != 0)
		{
			frameWaitPark();
			return;
		}
		t->SetCurrentStackState(2);
		t->SetSleepTime(-1.0f, false);
	}

	// Native 0x73CE90 (method id 0x2BE, thread Proc_73CDD0)
	// (objdump). Purpose: drop every queued delayed message on
	// this node (clear the params[0x04] list(s_delayedmessage)
	// with op3, journaled 0). Decrease tail.
	static void State_73CE90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		DataType* const listType = (DataType*)GlobalScriptsArray[119];
		node->_86B4B0(0);
		uint32_t listWord = ParamWord(node, 0x04);
		if (listType && listWord)
		{
			int* pp[1] = { (int*)&listWord };
			listType->PerformOperation(3, pp);
		}
		thread->DecreaseStateMessageCount();
	}

	// Native 0x73D640 (method id 0x13A, thread Proc_73CDD0)
	// (objdump). Purpose: scene-init entry -- clear the
	// params[0x04] delayed-message queue (op3, journaled 0) and
	// hand the node to the pump thread Proc_73CED0 (script
	// GlobalScriptsArray[137], @0xA3B9C8) via
	// StoreMethodInformation (@0x48CE10, a2=0). Decrease tail.
	static void State_73D640(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		DataType* const listType = (DataType*)GlobalScriptsArray[119];
		node->_86B4B0(0);
		uint32_t listWord = ParamWord(node, 0x04);
		if (listType && listWord)
		{
			int* pp[1] = { (int*)&listWord };
			listType->PerformOperation(3, pp);
		}
		thread->StoreMethodInformation(&Proc_73CDD0, 0, &Proc_73CED0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[137]);
		thread->DecreaseStateMessageCount();
	}

	// Native 0x73D6A0 (method id 0x13C, thread Proc_73CDD0)
	// (objdump). Purpose: purge queued messages whose callback
	// node is tagged for unload: scan the params[0x04] queue,
	// cloning each entry into local1; a tagged callback
	// (GetIsTaggedForUnload @0x88D490) zeroes the clone's
	// pCallBack and erases the entry (op4), advancing only on
	// the untagged path (journals 0). Then hand the node to the
	// pump thread Proc_73CED0 (GlobalScriptsArray[137]) via
	// StoreMethodInformation (@0x48CE10, a2=0). Decrease tail.
	static void State_73D6A0(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		DataType* const listType = (DataType*)GlobalScriptsArray[119];
		thread->CurrentLocalSlot(0) = 0;
		node->_86B4B0(0);
		while (thread->CurrentLocalSlot(0) < ListCountOf(listType, ParamWord(node, 0x04)))
		{
			node->_86B4B0(0);
			uint32_t* const elem = ListElemPtrOf(listType, ParamWord(node, 0x04), thread->CurrentLocalSlot(0));
			uint32_t* const clone = DelayedStructCloneWords(elem);
			DelayedStructDelete(thread->CurrentLocalSlot(1));
			thread->CurrentLocalSlot(1) = (int)(uintptr_t)clone;
			uint32_t* const entry1 = (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1);
			Node* const callback = entry1 ? (Node*)(uintptr_t)entry1[0] : nullptr;
			bool tagged = false;
			if (callback)
				tagged = callback->GetIsTaggedForUnload();
			if (!tagged)
			{
				thread->CurrentLocalSlot(0) += 1;
			}
			else
			{
				if (entry1)
					entry1[0] = 0;
				node->_86B4B0(0);
				ListEraseAt(listType, ParamWord(node, 0x04), thread->CurrentLocalSlot(0));
			}
			node->_86B4B0(0);
		}
		thread->StoreMethodInformation(&Proc_73CDD0, 0, &Proc_73CED0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[137]);
		thread->DecreaseStateMessageCount();
	}

	// Native 0x73D2D0 (method id 0x272, thread Proc_73CED0)
	// (objdump). Purpose: probe the queue for a message id --
	// scan params[0x04], cloning each entry into local3; when an
	// entry's eMessage equals args[1], local2 (truth) is set to
	// 1. The result is stored back into args[0] (the caller's
	// out word). Journals 0. Decrease tail.
	static void State_73D2D0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		DataType* const listType = (DataType*)GlobalScriptsArray[119];
		const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
		const uint32_t wanted = argWords ? argWords[1] : 0;
		thread->CurrentLocalSlot(0) = 0;
		thread->CurrentLocalSlot(2) = 0;
		node->_86B4B0(0);
		while (thread->CurrentLocalSlot(0) < ListCountOf(listType, ParamWord(node, 0x04)))
		{
			node->_86B4B0(0);
			uint32_t* const elem = ListElemPtrOf(listType, ParamWord(node, 0x04), thread->CurrentLocalSlot(0));
			uint32_t* const clone = DelayedStructCloneWords(elem);
			DelayedStructDelete(thread->CurrentLocalSlot(3));
			thread->CurrentLocalSlot(3) = (int)(uintptr_t)clone;
			uint32_t* const entry3 = (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(3);
			if (entry3 && entry3[1] == wanted)
				thread->CurrentLocalSlot(2) = 1;
			thread->CurrentLocalSlot(0) += 1;
			node->_86B4B0(0);
		}
		if (args)
			*(uint32_t*)args = (uint32_t)thread->CurrentLocalSlot(2);
		thread->DecreaseStateMessageCount();
	}

	// Native 0x73D3D0 (method id 0x1C5, thread Proc_73CED0)
	// (objdump). Purpose: cancel queued messages matching both
	// args[0] (callback) and args[1] (eMessage): scan
	// params[0x04], cloning each entry into local3; on a full
	// match erase the entry (op4, journaled 0), otherwise
	// advance. Decrease tail.
	static void State_73D3D0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		DataType* const listType = (DataType*)GlobalScriptsArray[119];
		const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
		const uint32_t wantCallback = argWords ? argWords[0] : 0;
		const uint32_t wantMessage = argWords ? argWords[1] : 0;
		thread->CurrentLocalSlot(0) = 0;
		node->_86B4B0(0);
		while (thread->CurrentLocalSlot(0) < ListCountOf(listType, ParamWord(node, 0x04)))
		{
			node->_86B4B0(0);
			uint32_t* const elem = ListElemPtrOf(listType, ParamWord(node, 0x04), thread->CurrentLocalSlot(0));
			uint32_t* const clone = DelayedStructCloneWords(elem);
			DelayedStructDelete(thread->CurrentLocalSlot(3));
			thread->CurrentLocalSlot(3) = (int)(uintptr_t)clone;
			uint32_t* const entry3 = (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(3);
			if (entry3 && entry3[1] == wantMessage && entry3[0] == wantCallback)
			{
				node->_86B4B0(0);
				ListEraseAt(listType, ParamWord(node, 0x04), thread->CurrentLocalSlot(0));
			}
			else
			{
				thread->CurrentLocalSlot(0) += 1;
			}
			node->_86B4B0(0);
		}
		thread->DecreaseStateMessageCount();
	}

	// Native 0x73D4E0 (method id 0x190, thread Proc_73CED0)
	// (objdump). Purpose: queue a delayed message on the
	// params[0x04] queue from the arguments
	// ({pCallBack=args[0], eMessage=args[1], nTimer=args[2],
	// bRealTime=0}; journal 0, op9 push clone), then wake the
	// pump (params[0x08] set with journal 1, Sleeping bit
	// cleared, frame-wait -1) when the queue was idle. Decrease
	// tail.
	static void State_73D4E0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
		uint32_t* const entry1 = (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1);
		if (entry1)
		{
			entry1[0] = argWords ? argWords[0] : 0;
			entry1[1] = argWords ? argWords[1] : 0;
			entry1[2] = argWords ? argWords[2] : 0;
			entry1[3] = 0;
		}
		node->_86B4B0(0);
		DelayedListPushClone(ParamWord(node, 0x04), entry1);
		if (ParamWord(node, 0x08) == 0)
		{
			node->_86B4B0(1);
			SetParamWord(node, 0x08, 1);
			thread->ClearSleepingAndFrameWait();
		}
		thread->DecreaseStateMessageCount();
	}

	// Native 0x73D590 (method id 0x228, thread Proc_73CED0)
	// (objdump). Purpose: queue a real-time delayed message --
	// identical to State_73D4E0 (0x190) except bRealTime = 1, so
	// the pump decrements nTimer by Scene::RealTimePassed.
	// Decrease tail.
	static void State_73D590(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
		uint32_t* const entry1 = (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1);
		if (entry1)
		{
			entry1[0] = argWords ? argWords[0] : 0;
			entry1[1] = argWords ? argWords[1] : 0;
			entry1[2] = argWords ? argWords[2] : 0;
			entry1[3] = 1;
		}
		node->_86B4B0(0);
		DelayedListPushClone(ParamWord(node, 0x04), entry1);
		if (ParamWord(node, 0x08) == 0)
		{
			node->_86B4B0(1);
			SetParamWord(node, 0x08, 1);
			thread->ClearSleepingAndFrameWait();
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_delayed_message_ctrl", "Node", false, true);

		inst->AddMember(0xd5c, nullptr, 0);
		inst->AddMember(0xf6, (char*)"false", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		//  field_60 = Proc_73CDD0 (native ctor @0x73D7D0 store
		//  at 0x73D818).
		inst->SetField60(&Proc_73CDD0);
		inst->AddMethod(0x13a, &Proc_73CDD0, &State_73D640);
		inst->AddMethod(0x13c, &Proc_73CDD0, &State_73D6A0);
		inst->AddMethod(0x190, &Proc_73CED0, &State_73D4E0);
		inst->AddMethod(0x1c5, &Proc_73CED0, &State_73D3D0);
		inst->AddMethod(0x228, &Proc_73CED0, &State_73D590);
		inst->AddMethod(0x272, &Proc_73CED0, &State_73D2D0);
		inst->AddMethod(0x2be, &Proc_73CDD0, &State_73CE90);
		inst->AddLocal(&Proc_73CDD0, tINTEGER);
		inst->AddLocal(&Proc_73CDD0, (DataType*)GlobalScriptsArray[165]);
		inst->AddLocal(&Proc_73CED0, tINTEGER);
		inst->AddLocal(&Proc_73CED0, (DataType*)GlobalScriptsArray[165]);
		inst->AddLocal(&Proc_73CED0, tTRUTH);
		inst->AddLocal(&Proc_73CED0, (DataType*)GlobalScriptsArray[165]);
		inst->AddLocal(&Proc_73CED0, (DataType*)GlobalScriptsArray[165]);

		inst->CalculateSize();

		return inst;
	};
};

master_control_delayed_message_ctrl::Create();
