//  Ported members (decoded from TOD-GOG.exe objdump):
//    ctor @0x67B680 (Scriptbaked "Destroyable_Objects_Sound_Ctrl",
//    parent "Node", a3/a4 = 0/1; field_60 = Handler_67A740),
//    Handler_67A6A0 @0x67A6A0 (method 0x11E thread handler),
//    Handler_67A740 @0x67A740 (field_60; methods 0x13A/0x144/0x318),
//    Handler_67A870 @0x67A870 (methods 0x526/0x52A/0x52B/0x52C),
//    State_67B630 @0x67B630 (0x11E), State_67B5A0 @0x67B5A0 (0x13A),
//    State_67B610 @0x67B610 (0x144), State_67A7C0 @0x67A7C0 (0x318),
//    State_67A9A0 @0x67A9A0 (0x526), State_67B660 @0x67B660 (0x52A),
//    State_67A8E0 @0x67A8E0 (0x52B), State_67AB80 @0x67AB80 (0x52C),
//    plus the unregistered callees Local_67B520 @0x67B520 (stop-all),
//    Local_67AC90 @0x67AC90 (sound-class poll/clone) and
//    Local_67B3C0 @0x67B3C0 (emitter gatherer) they call.
//  Members 9, methods 8, locals 5 (2x tINTEGER on Handler_67A740,
//  untyped on Handler_67A6A0, tEntity+tNUMBER on Handler_67A870).
//
//  Purpose: per-destroyable-object sound controller. It gathers the
//  object's "Sound Emitter" child nodes into its params+0x04
//  list(entity), classifies the object's entity property 1 into a
//  sound index (Local_67AC90), and on the 0x526-0x52C triggers
//  plays/pauses sounds on the current emitter by forwarding
//  properties onto it (State_67A9A0/67A8E0/67AB80). Runs as the
//  script thread handler pair installed by states 0x11E/0x13A.
class Destroyable_Objects_Sound_Ctrl : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters byte
	//  offset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: read one scalar parameter word at a node's
	//  parameters byte offset (0 when the node has no parameters).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: write one scalar parameter word at a node's
	//  parameters byte offset.
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / sizeof(uint32_t)] = value;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out is
	//  zeroed first (HUD_mission PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: the list(entity) type at GlobalScriptsArray[65]
	//  (@0xA3B8A8), used for every emitter-list operation below.
	static DataType* ListType65()
	{
		return (DataType*)GlobalScriptsArray[65];
	}

	//  Purpose: element count of a list(entity) handle word via
	//  PerformOperation(5) (size) on GlobalScriptsArray[65]
	//  (native: [handle+8] / type word at +0x24).
	static int ListCount65(const uint32_t listWord)
	{
		int count = 0;
		if (DataType* const listType = ListType65())
		{
			uint32_t handle = listWord;
			int* pp[2] = {&count, (int*)&handle};
			listType->PerformOperation(5, pp);
		}
		return count;
	}

	//  Purpose: element word at `index` of a list(entity) handle
	//  via PerformOperation(10) ([](integer)) on
	//  GlobalScriptsArray[65] (native raw walk
	//  [[handle+4]+4][index*elemSize]).
	static uint32_t ListElemWord65(const uint32_t listWord, const int index)
	{
		uint32_t word = 0;
		if (DataType* const listType = ListType65())
		{
			uint32_t handle = listWord;
			int idx = index;
			int* pp[3] = {(int*)&word, &idx, (int*)&handle};
			listType->PerformOperation(10, pp);
		}
		return word;
	}

	//  Purpose: element node at `index` of a list(entity) handle
	//  in the current node's params+0x04 emitter list.
	static Node* ListElemNode65(const uint32_t listWord, const int index)
	{
		return (Node*)(uintptr_t)ListElemWord65(listWord, index);
	}

	//  Purpose: push_back one entity word onto a list(entity)
	//  handle via PerformOperation(9) on GlobalScriptsArray[65]
	//  (native buffer {elementWord, listWord}).
	static void ListPushBack65(const uint32_t elementWord, const uint32_t listWord)
	{
		if (DataType* const listType = ListType65())
		{
			uint32_t buf[2] = {elementWord, listWord};
			listType->PerformOperation(9, (int*)buf);
		}
	}

	//  Purpose: CacheScriptNode params+0x274 node's params+0x04
	//  word (the scene-time stamp @0x67A9A0/0x67AB80 compare
	//  against; native reads [Cache+0x18]+0x274 -> +0x18 -> +4).
	static uint32_t CacheStampWord()
	{
		return ParamWord(ParamNode(CacheScriptNode, 0x274), 0x04);
	}

	//  Purpose: thread handler @0x67A6A0 for method 0x11E (the
	//  "parking" handler State_67B630 installs): state 0 parks
	//  forever (state 1, SetSleepTime(-1.0f, false) @0x48F2E0);
	//  states 1/2 pop(2) when a saved callstack ref exists
	//  (-1 and the fallthrough both release via
	//  PopFromCallstack @0x48E470, 1 returns parked); any other
	//  state releases. No AdjustStackSize and no stack-size
	//  decrement in this variant.
	static void Handler_67A6A0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->CurrentStackState())
		{
		case 0:
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: park tail of Handler_67A740 (native 0x67A789
	//  block): state 1, Sleeping bit set / SleepRealTime bit
	//  cleared, the GetSceneTime read (@0x48CD00) is
	//  unconditional (the test on the masked flags word tests a
	//  bit the preceding or'ing always cleared -- dead branch),
	//  sleep deadline -1 (HUD_countdown ParkTail precedent).
	static void ParkTail_67A740(ScriptThread* thread)
	{
		thread->GetSceneTime();
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: release tail of Handler_67A740/Handler_67A870
	//  (native addw -2 on the stack-size word @0x34, then jmp
	//  PopFromCallstack @0x48E470).
	static void ReleaseTailDec2(ScriptThread* thread)
	{
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: field_60 thread handler @0x67A740 (methods
	//  0x13A/0x144/0x318): state 0 AdjustStackSize(2)
	//  (@0x48E6A0) then parks; states 1/2 gated pop(2) --
	//  no saved ref parks, -1 releases with the stack-size
	//  decrement, 1 returns parked, anything else parks; any
	//  other state releases with the decrement.
	static void Handler_67A740(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->CurrentStackState())
		{
		case 0:
			thread->AdjustStackSize(2);
			ParkTail_67A740(thread);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					ReleaseTailDec2(thread);
					return;
				}
				if (result == 1)
					return;
			}
			ParkTail_67A740(thread);
			return;

		default:
			ReleaseTailDec2(thread);
			return;
		}
	}

	//  Purpose: thread handler @0x67A870 for methods
	//  0x526/0x52A/0x52B/0x52C: state 0 AdjustStackSize(2),
	//  state 1, SetSleepTime(-1.0f, false); states 1/2 pop(2)
	//  when a saved callstack ref exists (1 returns parked,
	//  -1 and the fallthrough, and the no-ref case, all
	//  release with the stack-size decrement); any other
	//  state releases with the decrement.
	static void Handler_67A870(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->CurrentStackState())
		{
		case 0:
			thread->AdjustStackSize(2);
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			ReleaseTailDec2(thread);
			return;

		default:
			ReleaseTailDec2(thread);
			return;
		}
	}

	//  Purpose: stop-all local @0x67B520 (cdecl (thread, unused);
	//  called by State_67B610 (method 0x144) with a null second
	//  argument): journals 0 on the current node, then walks
	//  the params+0x04 emitter list; every non-null element
	//  gets TriggerGlobalScript(0x67, null) (@0x86A340) and a
	//  journal 0 on this node follows each sent element. A set
	//  thread saved-callstack word breaks the walk early
	//  exactly as native. The loop bound is re-read from the
	//  list after every element, as native.
	static void Local_67B520(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;

		node->_86B4B0(0);

		for (int index = 0; index < ListCount65(ParamWord(node, 0x04)); ++index)
		{
			if (Node* const element = ListElemNode65(ParamWord(node, 0x04), index))
				element->TriggerGlobalScript(0x67, nullptr);

			if (thread && thread->HasCallStackRef())
				break;

			node->_86B4B0(0);
		}
	}

	//  Purpose: sound-class poll local @0x67AC90 (cdecl
	//  (thread, unused); called by State_67B660 (method 0x52A)
	//  and by Local_67B3C0): repeatedly polls entity property 1
	//  (@0x869E80 on the node's script entity) and maps the
	//  value to the sound index stored at params+0x0C (journal
	//  2 on the current node precedes every store; the first
	//  two probes, 0x3C and 0x32, jump straight to the tail
	//  leaving the old index in place):
	//    0 or 0x12 -> 1; 1 -> 2; 2 -> 4; 0x45/0x46/3/0x14 -> 5;
	//    4 -> 6; 0x1D -> 3;
	//    0xC/0xB/0xA/0x3C -> 8;
	//    9,0x10,0x15,0x16,0x35,0x49,0x4A,0x4B,0xF,0xE,0x26,0x28,
	//    0x29,0x1A,0x3F,0x40,0x41,0x4C -> 9;
	//    0x17/0x18/0x19 -> 7; 0x1B/0x1C/0x34 -> 10;
	//    0x42/0x43/0x44 -> 11;
	//    0x2F/0x30/0x38/0x3D/7/0x22/0x23/0x24 -> 12;
	//    0x37/0x25/0x5A/0x5B -> 13;
	//    0x3E/0xA/0x54/0x5C -> 15 (the 0xA arm is unreachable --
	//    0xA already mapped to 8 above; kept in native order);
	//    anything else -> 0.
	//  Tail: journals 0xE2 on CacheScriptNode, fetches element
	//  params+0x0C of the CacheScriptNode params+0x408 list
	//  (type GlobalScriptsArray[203] @0xA3BAD0, op10),
	//  self-Clones it through list65 (@0x8717D0), journals 3,
	//  Deletes the old params+0x10 list (@0x8718D0) and stores
	//  the clone there, then copies its first three element
	//  words to params+0x14/+0x18/+0x1C behind journals
	//  4/5/6 (journal 3 between each store).
	static void Local_67AC90(ScriptThread* thread, void*)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		uint32_t polled = 0;
		auto poll1 = [&]() {
			PollWord_869E80(node, 1, polled);
		};
		auto storeIndex = [&](const uint32_t value) {
			node->_86B4B0(2);
			params[0x0C / sizeof(uint32_t)] = value;
		};

		poll1();
		if (polled == 0x3C)
			goto Tail;
		poll1();
		if (polled == 0x32)
			goto Tail;
		poll1();
		if (polled == 0)
		{
			storeIndex(1);
			goto Tail;
		}
		poll1();
		if (polled == 0x12)
		{
			storeIndex(1);
			goto Tail;
		}
		poll1();
		if (polled == 1)
		{
			storeIndex(2);
			goto Tail;
		}
		poll1();
		if (polled == 2)
		{
			storeIndex(4);
			goto Tail;
		}
		poll1();
		if (polled == 0x45 || polled == 0x46 || polled == 3 || polled == 0x14)
		{
			storeIndex(5);
			goto Tail;
		}
		poll1();
		if (polled == 4)
		{
			storeIndex(6);
			goto Tail;
		}
		poll1();
		if (polled == 0x1D)
		{
			storeIndex(3);
			goto Tail;
		}
		poll1();
		if (polled == 0xC || polled == 0xB || polled == 0x0A || polled == 0x3C)
		{
			storeIndex(8);
			goto Tail;
		}
		poll1();
		if (polled == 9 || polled == 0x10 || polled == 0x15 || polled == 0x16 ||
		    polled == 0x35 || polled == 0x49 || polled == 0x4A || polled == 0x4B ||
		    polled == 0x0F || polled == 0x0E || polled == 0x26 || polled == 0x28 ||
		    polled == 0x29 || polled == 0x1A || polled == 0x3F || polled == 0x40 ||
		    polled == 0x41 || polled == 0x4C)
		{
			storeIndex(9);
			goto Tail;
		}
		poll1();
		if (polled == 0x17 || polled == 0x18 || polled == 0x19)
		{
			storeIndex(7);
			goto Tail;
		}
		poll1();
		if (polled == 0x1B || polled == 0x1C || polled == 0x34)
		{
			storeIndex(10);
			goto Tail;
		}
		poll1();
		if (polled == 0x42 || polled == 0x43 || polled == 0x44)
		{
			storeIndex(11);
			goto Tail;
		}
		poll1();
		if (polled == 0x2F || polled == 0x30 || polled == 0x38 || polled == 0x3D ||
		    polled == 7 || polled == 0x22 || polled == 0x23 || polled == 0x24)
		{
			storeIndex(12);
			goto Tail;
		}
		poll1();
		if (polled == 0x37 || polled == 0x25 || polled == 0x5A || polled == 0x5B)
		{
			storeIndex(13);
			goto Tail;
		}
		poll1();
		if (polled == 0x3E || polled == 0x0A || polled == 0x54 || polled == 0x5C)
		{
			storeIndex(15);
			goto Tail;
		}
		storeIndex(0);

	Tail:
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xE2);

		uint32_t elementWord = 0;
		{
			DataType* const type203 = (DataType*)GlobalScriptsArray[203];
			const uint32_t listWord = ParamWord(CacheScriptNode, 0x408);
			if (type203)
			{
				int idx = (int)params[0x0C / sizeof(uint32_t)];
				uint32_t handle = listWord;
				int* pp[3] = {(int*)&elementWord, &idx, (int*)&handle};
				type203->PerformOperation(10, pp);
			}
		}

		uint32_t working = elementWord;
		if (DataType* const listType = ListType65())
			listType->Clone((const int*)&working, (int*)&working);

		node->_86B4B0(3);
		if (DataType* const listType = ListType65())
			listType->Delete((char*)&params[0x10 / sizeof(uint32_t)]);
		params[0x10 / sizeof(uint32_t)] = working;

		node->_86B4B0(3);
		node->_86B4B0(4);
		params[0x14 / sizeof(uint32_t)] = ListElemWord65(working, 0);

		node->_86B4B0(3);
		node->_86B4B0(5);
		params[0x18 / sizeof(uint32_t)] = ListElemWord65(working, 1);

		node->_86B4B0(3);
		node->_86B4B0(6);
		params[0x1C / sizeof(uint32_t)] = ListElemWord65(working, 2);
	}

	//  Purpose: emitter gatherer @0x67B3C0 (cdecl
	//  (thread, int* outFlag); called by State_67B5A0): finds
	//  "Sound Emitter1" (@0x88EB60 FindNode_Impl on the current
	//  node); when missing, falls back to "Sound Emitter" and,
	//  if that is missing too, writes *outFlag = 0 and returns.
	//  Found emitters are push_back'ed (PerformOperation(9) on
	//  GlobalScriptsArray[65], pair {node, params+0x04 word},
	//  journal 0 before each push) in the order Emitter1,
	//  Emitter2 (@0x9C2340), Emitter3 (@0x9C2330) -- a missing
	//  Emitter2/Emitter3 is silently skipped. Finally runs
	//  Local_67AC90 and, when the thread has no saved
	//  callstack ref, writes *outFlag = 1. A set saved-callstack
	//  word bails out at every checkpoint exactly as native.
	static void Local_67B3C0(ScriptThread* thread, int* outFlag)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;

		int found[2] = {0, (int)(uintptr_t)"Sound Emitter1"};
		node->FindNode_Impl(found);
		if (thread && thread->HasCallStackRef())
			return;

		int emitter = found[0];
		if (!emitter)
		{
			found[0] = 0;
			found[1] = (int)(uintptr_t)"Sound Emitter";
			node->FindNode_Impl(found);
			if (thread && thread->HasCallStackRef())
				return;
			emitter = found[0];
			if (!emitter)
			{
				if (outFlag)
					*outFlag = 0;
				return;
			}
		}

		node->_86B4B0(0);
		ListPushBack65((uint32_t)emitter, ParamWord(node, 0x04));

		found[0] = 0;
		found[1] = (int)(uintptr_t)"Sound Emitter2";
		node->FindNode_Impl(found);
		if (thread && thread->HasCallStackRef())
			return;
		if (found[0])
		{
			node->_86B4B0(0);
			ListPushBack65((uint32_t)found[0], ParamWord(node, 0x04));
		}

		found[0] = 0;
		found[1] = (int)(uintptr_t)"Sound Emitter3";
		node->FindNode_Impl(found);
		if (thread && thread->HasCallStackRef())
			return;
		if (found[0])
		{
			node->_86B4B0(0);
			ListPushBack65((uint32_t)found[0], ParamWord(node, 0x04));
		}

		ScriptThread::CurrentScriptNode = node;
		Local_67AC90(thread, nullptr);
		if (thread && thread->HasCallStackRef())
			return;
		if (outFlag)
			*outFlag = 1;
	}

	//  Purpose: paired state for method 0x11E (@0x67B630):
	//  installs the (Handler_67A6A0, Handler_67A870) pair via
	//  StoreMethodInformation (@0x48CDF0 wrapper, field_4 = -1,
	//  current node, GlobalScriptsArray[96] @0xA3B924), then
	//  DecreaseStateMessageCount (@0x48CD50).
	static void State_67B630(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_67A6A0, -1, &Handler_67A870,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[96]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x67B5A0): runs
	//  the emitter gatherer Local_67B3C0 with a stack success
	//  flag; on failure zeroes local slot 0 and decreases; on
	//  success installs the (Handler_67A740, Handler_67A6A0)
	//  pair via StoreMethodInformation (@0x48CE10 wrapper,
	//  field_4 = 0, current node, GlobalScriptsArray[96]),
	//  then decreases.
	static void State_67B5A0(ScriptThread* thread, void*)
	{
		int outFlag = 0;
		Local_67B3C0(thread, &outFlag);
		if (!outFlag)
		{
			thread->CurrentLocalSlot(0) = 0;
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->StoreMethodInformation(&Handler_67A740, 0, &Handler_67A6A0,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[96]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x67B610):
	//  broadcasts the stop-all Local_67B520 (TriggerGlobalScript
	//  0x67 to every emitter), then decreases.
	static void State_67B610(ScriptThread* thread, void*)
	{
		Local_67B520(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x318 (@0x67A7C0):
	//  journals 0 on the current node, zeroes local slot 1,
	//  then loops while slot1 <= (params+0x04 emitter count - 1):
	//  journal 0, SetNoUpdatePos(true) (@0x4B8FB0) on list
	//  element slot1, slot1++, journal 0. Tail:
	//  DecreaseStateMessageCount.
	static void State_67A7C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		thread->CurrentLocalSlot(1) = 0;
		node->_86B4B0(0);

		while (thread->CurrentLocalSlot(1) <= ListCount65(ParamWord(node, 0x04)) - 1)
		{
			node->_86B4B0(0);
			if (Node* const element = ListElemNode65(ParamWord(node, 0x04), thread->CurrentLocalSlot(1)))
				((SoundEmitter*)element)->SetNoUpdatePos(true);
			thread->CurrentLocalSlot(1) = thread->CurrentLocalSlot(1) + 1;
			node->_86B4B0(0);
			if (!(thread->CurrentLocalSlot(1) <= ListCount65(ParamWord(node, 0x04)) - 1))
				break;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x526 (@0x67A9A0): plays
	//  a sound on the current emitter. The float argument word
	//  at *args must exceed 1.0f ([0x9B33EC], jbe decreases)
	//  and either the scene-time stamp delta (Cache params
	//  +0x274 -> +0x04 word minus params+0x20) must exceed
	//  0x14 or params+0x18 must be zero, else only the stamp
	//  tail runs. Main path: journal 0; slot0 (tEntity local)
	//  = list element params+0x08 of the params+0x04 list;
	//  poll property 0x1E6 (@0x86A6A0) on the params+0x18 node
	//  and CallPropertySetter(0x1E6) (@0x86A6C0) it onto slot0;
	//  slot1 (tNUMBER local) = min(*args * 0.1f ([0x9B38F4]),
	//  1.0f), set as property 0x1E2 on slot0; same poll/set
	//  forwarding for 0x1DC and 0x1DD between the params+0x18
	//  node and slot0; TriggerScript(0x49, 0xE7, {params+0x18
	//  word, -1}) (@0x86A2B0) on slot0; when the thread has no
	//  saved callstack ref, journal 1, advance params+0x08
	//  (journal 0, wrapping to 0 behind journal 1 at the list
	//  end), and re-check the ref. Stamp tail (delta <= 0x14
	//  or params+0x18 == 0, and the fallthrough): journal 7,
	//  params+0x20 = stamp word. Tail:
	//  DecreaseStateMessageCount.
	static void State_67A9A0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int& slot0 = thread->CurrentLocalSlot(0);
		float& slot1 = *(float*)&thread->CurrentLocalSlot(1);
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const float argFloat = *(const float*)args;

		if (argFloat <= 1.0f)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		const uint32_t stamp = CacheStampWord();
		const int32_t stampDelta = (int32_t)stamp - (int32_t)params[0x20 / sizeof(uint32_t)];
		if (stampDelta > 0x14 && params[0x18 / sizeof(uint32_t)] != 0)
		{
			node->_86B4B0(0);
			slot0 = (int)ListElemWord65(params[0x04 / sizeof(uint32_t)],
			                           (int)params[0x08 / sizeof(uint32_t)]);
			Node* const slotNode = (Node*)(uintptr_t)(uint32_t)slot0;
			Node* const sourceNode = ParamNode(node, 0x18);

			uint32_t tmp = 0;
			if (sourceNode)
				sourceNode->GetScriptEntityPropertyValue(0x1E6, (uint8_t*)&tmp);
			if (slotNode)
				slotNode->CallPropertySetter(0x1E6, &tmp);

			const float scaled = argFloat * 0.1f;
			slot1 = (scaled > 1.0f) ? 1.0f : scaled;
			if (slotNode)
				slotNode->CallPropertySetter(0x1E2, &slot1);

			tmp = 0;
			if (sourceNode)
				sourceNode->GetScriptEntityPropertyValue(0x1DC, (uint8_t*)&tmp);
			if (slotNode)
				slotNode->CallPropertySetter(0x1DC, &tmp);

			tmp = 0;
			if (sourceNode)
				sourceNode->GetScriptEntityPropertyValue(0x1DD, (uint8_t*)&tmp);
			if (slotNode)
				slotNode->CallPropertySetter(0x1DD, &tmp);

			uint32_t pair[2] = {params[0x18 / sizeof(uint32_t)], 0xFFFFFFFFu};
			if (slotNode)
				slotNode->TriggerScript(0x49, 0xE7, (const uint8_t*)pair);

			if (!thread->HasCallStackRef())
			{
				ScriptThread::CurrentScriptNode = node;
				node->_86B4B0(1);
				params[0x08 / sizeof(uint32_t)] = params[0x08 / sizeof(uint32_t)] + 1;
				node->_86B4B0(0);
				if ((int)params[0x08 / sizeof(uint32_t)] >= ListCount65(params[0x04 / sizeof(uint32_t)]))
				{
					node->_86B4B0(1);
					params[0x08 / sizeof(uint32_t)] = 0;
				}
				if (!thread->HasCallStackRef())
				{
					node->_86B4B0(7);
					params[0x20 / sizeof(uint32_t)] = stamp;
				}
			}
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(7);
		params[0x20 / sizeof(uint32_t)] = stamp;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x52B (@0x67A8E0):
	//  when params+0x14 is non-zero, journals 0 and fires
	//  TriggerGlobalScript(0xE6, {params+0x14, -1}) (@0x86A340)
	//  on list element params+0x08 of the params+0x04 list;
	//  when the thread has no saved callstack ref, journals 1,
	//  advances params+0x08 (journal 0, wrapping to 0 behind
	//  journal 1 at the list end). Tail:
	//  DecreaseStateMessageCount.
	static void State_67A8E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		if (params[0x14 / sizeof(uint32_t)] != 0)
		{
			node->_86B4B0(0);
			uint32_t pair[2] = {params[0x14 / sizeof(uint32_t)], 0xFFFFFFFFu};
			if (Node* const element = ListElemNode65(params[0x04 / sizeof(uint32_t)],
			                                         (int)params[0x08 / sizeof(uint32_t)]))
				element->TriggerGlobalScript(0xE6, pair);

			if (!thread->HasCallStackRef())
			{
				ScriptThread::CurrentScriptNode = node;
				node->_86B4B0(1);
				params[0x08 / sizeof(uint32_t)] = params[0x08 / sizeof(uint32_t)] + 1;
				node->_86B4B0(0);
				if ((int)params[0x08 / sizeof(uint32_t)] >= ListCount65(params[0x04 / sizeof(uint32_t)]))
				{
					node->_86B4B0(1);
					params[0x08 / sizeof(uint32_t)] = 0;
				}
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x52C (@0x67AB80):
	//  when params+0x1C is non-zero and the scene-time stamp
	//  delta (Cache params+0x274 -> +0x04 word minus
	//  params+0x24) exceeds 0x14, journals 0 and fires
	//  TriggerGlobalScript(0xE6, {params+0x1C, -1}) (@0x86A340)
	//  on list element params+0x08 of the params+0x04 list;
	//  when the thread has no saved callstack ref, journals 1,
	//  advances params+0x08 (journal 0, wrapping to 0 behind
	//  journal 1 at the list end), and re-checks the ref
	//  before the stamp tail. Stamp tail (delta <= 0x14 or the
	//  fallthrough): journal 8, params+0x24 = stamp word.
	//  Tail: DecreaseStateMessageCount.
	static void State_67AB80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		if (params[0x1C / sizeof(uint32_t)] != 0)
		{
			const uint32_t stamp = CacheStampWord();
			const int32_t stampDelta = (int32_t)stamp - (int32_t)params[0x24 / sizeof(uint32_t)];
			if (stampDelta > 0x14)
			{
				node->_86B4B0(0);
				uint32_t pair[2] = {params[0x1C / sizeof(uint32_t)], 0xFFFFFFFFu};
				if (Node* const element = ListElemNode65(params[0x04 / sizeof(uint32_t)],
				                                         (int)params[0x08 / sizeof(uint32_t)]))
					element->TriggerGlobalScript(0xE6, pair);

				if (!thread->HasCallStackRef())
				{
					ScriptThread::CurrentScriptNode = node;
					node->_86B4B0(1);
					params[0x08 / sizeof(uint32_t)] = params[0x08 / sizeof(uint32_t)] + 1;
					node->_86B4B0(0);
					if ((int)params[0x08 / sizeof(uint32_t)] >= ListCount65(params[0x04 / sizeof(uint32_t)]))
					{
						node->_86B4B0(1);
						params[0x08 / sizeof(uint32_t)] = 0;
					}
					if (!thread->HasCallStackRef())
					{
						node->_86B4B0(8);
						params[0x24 / sizeof(uint32_t)] = stamp;
					}
				}
				thread->DecreaseStateMessageCount();
				return;
			}

			node->_86B4B0(8);
			params[0x24 / sizeof(uint32_t)] = stamp;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x52A (@0x67B660):
	//  runs the sound-class poll Local_67AC90, then decreases.
	static void State_67B660(ScriptThread* thread, void*)
	{
		Local_67AC90(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Destroyable_Objects_Sound_Ctrl", "Node", false, true);
		inst->AddMember(0x12f1, nullptr, 0);
		inst->AddMember(0x12f2, (char*)"0", 0);
		inst->AddMember(0x12f3, nullptr, 0);
		inst->AddMember(0x12f4, nullptr, 0);
		inst->AddMember(0x12f5, nullptr, 0);
		inst->AddMember(0x12f6, nullptr, 0);
		inst->AddMember(0x12f7, nullptr, 0);
		inst->AddMember(0x12f8, (char*)"0", 0);
		inst->AddMember(0x12f9, (char*)"0", 0);
		inst->SetField60(&Handler_67A740);
		inst->AddMethod(0x11e, &Handler_67A6A0, &State_67B630);
		inst->AddMethod(0x13a, &Handler_67A740, &State_67B5A0);
		inst->AddMethod(0x144, &Handler_67A740, &State_67B610);
		inst->AddMethod(0x318, &Handler_67A740, &State_67A7C0);
		inst->AddMethod(0x526, &Handler_67A870, &State_67A9A0);
		inst->AddMethod(0x52a, &Handler_67A870, &State_67B660);
		inst->AddMethod(0x52b, &Handler_67A870, &State_67A8E0);
		inst->AddMethod(0x52c, &Handler_67A870, &State_67AB80);
		inst->AddLocal(&Handler_67A740, tINTEGER);
		inst->AddLocal(&Handler_67A740, tINTEGER);
		inst->AddLocal(&Handler_67A6A0, nullptr);
		inst->AddLocal(&Handler_67A870, tEntity);
		inst->AddLocal(&Handler_67A870, tNUMBER);
		inst->CalculateSize();
		return inst;
	};
};

Destroyable_Objects_Sound_Ctrl::Create();
