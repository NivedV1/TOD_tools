// master_ctrl_on_movable_object_ctrl script class.
//
// Native ctor 0x786C60 in TOD-GOG.exe (objdump: the
// "master_ctrl_on_movable_object_ctrl" string at 0x9C729C is pushed
// at 0x786C8B and Scriptbaked ctor 0x48A530 is called at 0x786C92
// with ("master_ctrl_on_movable_object_ctrl" @0x9C729C, "Node"
// @0x9BDE64, 0, 0)); field_60 is stored at 0x786CA8:
// movl $0x786880,0x60(%esi)). Then 1 AddMember call (0x48AF10;
// 0xBC1, null default), 5 AddMethod calls (0x48A690; push order
// per triple is state, thread, id) and 6 AddLocal calls
// (0x48A700; push order is type, proc), all on the field_60
// thread Proc_786880. Local types are the DataType* globals the
// ctor loads: [0xA3CEC4]=tTRUTH, [0xA3CEE0]=tEntity,
// [0xA3CEB8]=tINTEGER (x4).
//
// Registration shape: 5 methods (0x13A, 0x13C, 0x36C, 0x36D,
// 0x36E) on the single thread handler 0x786880 (field_60).
// Purpose: this node owns the params[0x04] list(entity) of
// movable objects -- 0x13A clears it, 0x13C filters out
// tagged-for-unload members, 0x36D appends an absent argument
// entity, 0x36E removes the first matching argument entity,
// and 0x36C broadcasts TriggerGlobalScript 0x36C with the
// argument word to every member. All registered handlers and
// bodies are ported below; no stubs remain. Native code
// dereferences the current node and params unchecked; null
// guards in this file are port-side.
#include <cstddef>
#include <cstdint>

class master_ctrl_on_movable_object_ctrl : public Scriptbaked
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

	// Purpose: read one parameter word by byte offset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}

	// Purpose: write one parameter word by byte offset.
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}

	static uint32_t ArgWord(const void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }

	// Purpose: list(entity) (GlobalScriptsArray[65] @0xA3B8A8)
	// ops in repo PerformOperation conventions from
	// master_control_load_ctrl (op3 clear, op4 erase-at, op5
	// size, op9 push_back, op10 index-read). The native bodies
	// read the list count/elements inline from the list word;
	// the repo list storage is decoded through these ops.
	static void EntityListClear(const uint32_t listWord)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return;
		int* pp[1] = { (int*)&word };
		listType->PerformOperation(3, pp);
	}
	static void EntityListEraseAt(const uint32_t listWord, const int index)
	{
		uint32_t word = listWord;
		int idx = index;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return;
		int* pp[2] = { &idx, (int*)&word };
		listType->PerformOperation(4, pp);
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
	static void EntityListPushWord(const uint32_t listWord, const uint32_t valueWord)
	{
		uint32_t word = listWord;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !word)
			return;
		int* pp[2] = { (int*)(uintptr_t)valueWord, (int*)&word };
		listType->PerformOperation(9, pp);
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

	// Native 0x786880 (field_60; thread handler for all five
	// methods, AddLocal x6: local0 tTRUTH, local1 tEntity,
	// local2..5 tINTEGER), 0x786880-0x7868F9 ret, int3 pad to
	// 0x786900; no jump table (cmp/dec chain on
	// [thread+0x40]+8 state). Purpose: the idle park for the
	// movable-object list owner between its clear/filter/
	// add/remove/broadcast method calls. State 0:
	// AdjustStackSize(6) (0x48E6A0), then park. States 1/2:
	// saved-callstack gate index 2 (0x48E8F0); -1 -> pop tail
	// (stack-size word -= 6, PopFromCallstack 0x48E470 tail
	// jmp), 1 -> plain ret, else park. State >2: pop tail.
	// Park @0x7868C9: state=1, clear SleepRealTime/set
	// Sleeping, deadline -1 (the native GetSceneTime 0x48CD00
	// call on this path is on the dead bit-25-tested branch);
	// MarkSleepingNoFrameWait models it.
	static void Proc_786880(ScriptThread* t)
	{
		Trace("[master_ctrl_on_movable_object_ctrl] thread 0x786880\n");
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 6; ++i)
				t->DecrementStackSize();
			t->PopFromCallstack();
		};
		if (state == 0)
		{
			t->AdjustStackSize(6);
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

	// Native 0x786980 (method id 0x13A, thread Proc_786880),
	// 0x786980-0x7869B6 ret, int3 pad to 0x7869C0:
	// node _86B4B0(0), then PerformOperation(3) (clear) on the
	// params[0x04] list(entity) via Global[65] vtable+0x44,
	// then the DecreaseStateMessageCount (0x48CD50) tail.
	// Purpose: empty the movable-object member list when the
	// owner is (re)initialised.
	static void State_786980(ScriptThread* t, void*)
	{
		Trace("[master_ctrl_on_movable_object_ctrl] state 0x786980\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0);
		EntityListClear(ParamWord(node, 0x04));
		t->DecreaseStateMessageCount();
	}

	// Native 0x786900 (method id 0x13C, thread Proc_786880),
	// 0x786900-0x786970 ret, int3 pad to 0x786980 (objdump):
	// node _86B4B0(0); pair = {0, params[0x04]};
	// CurrentScriptNode = CommonScriptNode ([0xA3B590]);
	// FilterListPairEraseTaggedForUnload (0x62F310) on the pair
	// (pair[0] = filtered clone); node _86B4B0(0); the old
	// params[0x04] list is Deleted (Global[65]
	// ListType::Delete 0x8718D0 on &params[0x04]);
	// params[0x04] = pair[0]; DecreaseStateMessageCount tail.
	// Purpose: prune a member that is tagged for unload from
	// the movable-object list without disturbing the rest.
	static void State_786900(ScriptThread* t, void*)
	{
		Trace("[master_ctrl_on_movable_object_ctrl] state 0x786900\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			t->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0);
		uint32_t pair[2] = { 0, ParamWord(node, 0x04) };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::FilterListPairEraseTaggedForUnload(t, pair);
		node->_86B4B0(0);
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
			listType->Delete((char*)&node->m_Parameters[0x04 / sizeof(uint32_t)]);
		SetParamWord(node, 0x04, pair[0]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x7869C0 (method id 0x36D, thread Proc_786880),
	// 0x7869C0-0x786AAA ret, int3 pad to 0x786AB0. Locals
	// (base [[thread+8]+4] + [0xA3B760]*4): local0 = 0 (found
	// flag), local2 = -1 (scan index); node _86B4B0(0). Loop:
	// ++local2, recount the params[0x04] list; while
	// local2 < count: local1 = element[local2]; equal to
	// args[0] -> local0 = 1 and the Decrease tail directly;
	// else node _86B4B0(0), ++local2, recount, repeat at the
	// element read. Exhausted with local0 == 0: node
	// _86B4B0(0), PerformOperation(9) push_back of args[0]
	// onto params[0x04] (Global[65] vtable+0x44); Decrease
	// tail either way. Purpose: register the argument entity
	// as a movable object, once -- a second registration of
	// the same entity only sets the found flag.
	static void State_7869C0(ScriptThread* t, void* args)
	{
		Trace("[master_ctrl_on_movable_object_ctrl] state 0x7869C0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t arg0 = ArgWord(args);
		uint32_t elem = 0;
		t->CurrentLocalSlot(0) = 0;
		t->CurrentLocalSlot(2) = -1;
		if (node)
			node->_86B4B0(0);
		++t->CurrentLocalSlot(2);
		if (t->CurrentLocalSlot(2) < EntityListCount(ParamWord(node, 0x04)))
		{
			do
			{
				elem = EntityListIndexWord(ParamWord(node, 0x04), t->CurrentLocalSlot(2));
				t->CurrentLocalSlot(1) = (int)elem;
				if (elem == arg0)
				{
					t->CurrentLocalSlot(0) = 1;
					break;
				}
				if (node)
					node->_86B4B0(0);
				++t->CurrentLocalSlot(2);
			} while (t->CurrentLocalSlot(2) < EntityListCount(ParamWord(node, 0x04)));
		}
		if (t->CurrentLocalSlot(0) == 0)
		{
			if (node)
				node->_86B4B0(0);
			EntityListPushWord(ParamWord(node, 0x04), arg0);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x786AB0 (method id 0x36E, thread Proc_786880),
	// 0x786AB0-0x786B74 ret, int3 pad to 0x786B80. Locals:
	// local4 = 0 (scan index), local3 = params[0x04] element
	// count (read once, stored before the loop); node
	// _86B4B0(0). count-1 < 0 skips straight to the Decrease
	// tail. Loop: node _86B4B0(0); element[local4] == args[0]
	// -> node _86B4B0(0), PerformOperation(4) erase-at local4
	// (Global[65] vtable+0x44), local4 = local3 (so the loop
	// increment below exits); ++local4; while
	// local4 <= local3-1 repeat. Decrease tail. Purpose:
	// unregister the first matching argument entity from the
	// movable-object list.
	static void State_786AB0(ScriptThread* t, void* args)
	{
		Trace("[master_ctrl_on_movable_object_ctrl] state 0x786AB0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t arg0 = ArgWord(args);
		uint32_t elem = 0;
		t->CurrentLocalSlot(4) = 0;
		t->CurrentLocalSlot(3) = EntityListCount(ParamWord(node, 0x04));
		if (node)
			node->_86B4B0(0);
		if (t->CurrentLocalSlot(3) - 1 >= 0)
		{
			do
			{
				if (node)
					node->_86B4B0(0);
				elem = EntityListIndexWord(ParamWord(node, 0x04), t->CurrentLocalSlot(4));
				if (elem == arg0)
				{
					if (node)
						node->_86B4B0(0);
					EntityListEraseAt(ParamWord(node, 0x04), t->CurrentLocalSlot(4));
					t->CurrentLocalSlot(4) = t->CurrentLocalSlot(3);
				}
				++t->CurrentLocalSlot(4);
			} while (t->CurrentLocalSlot(4) <= t->CurrentLocalSlot(3) - 1);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x786B80 (method id 0x36C, thread Proc_786880),
	// 0x786B80-0x786C5D ret, int3 pad to 0x786C60. Locals:
	// local5 = -1 (scan index); node _86B4B0(0). Loop: ++local5,
	// recount the params[0x04] list; while local5 < count:
	// local1 = element[local5]; TriggerGlobalScript(0x36C,
	// {args[0]}) (0x86A340) on that element node; bail to the
	// Decrease tail whenever the thread gains a saved
	// callstack ([thread+0x3C] != 0); node _86B4B0(0), ++local5,
	// recount, repeat at the element read. Decrease tail.
	// Purpose: notify every registered movable object of an
	// event word (method 0x36C) without disturbing the list.
	static void State_786B80(ScriptThread* t, void* args)
	{
		Trace("[master_ctrl_on_movable_object_ctrl] state 0x786B80\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t elem = 0;
		t->CurrentLocalSlot(5) = -1;
		if (node)
			node->_86B4B0(0);
		++t->CurrentLocalSlot(5);
		if (t->CurrentLocalSlot(5) < EntityListCount(ParamWord(node, 0x04)))
		{
			do
			{
				elem = EntityListIndexWord(ParamWord(node, 0x04), t->CurrentLocalSlot(5));
				t->CurrentLocalSlot(1) = (int)elem;
				uint32_t buf[1] = { ArgWord(args) };
				Node* const elemNode = (Node*)(uintptr_t)elem;
				if (elemNode)
					elemNode->TriggerGlobalScript(0x36c, buf);
				if (t->HasSavedCallStack())
					break;
				if (node)
					node->_86B4B0(0);
				++t->CurrentLocalSlot(5);
			} while (t->CurrentLocalSlot(5) < EntityListCount(ParamWord(node, 0x04)));
		}
		t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_ctrl_on_movable_object_ctrl", "Node", false, false);

		//  *(inst+0x60) = 0x786880 at 0x786CA8 in native ctor 0x786C60.
		inst->SetField60(&Proc_786880);

		inst->AddMember(0xbc1, nullptr, 0);
		//	Registrations extracted from native ctor 0x786C60
		//	(field_60 0x786880 above; 5 methods and 6 locals
		//	below in native order). All handlers/bodies are
		//	ported above.
		inst->AddMethod(0x13a, &Proc_786880, &State_786980);
		inst->AddMethod(0x13c, &Proc_786880, &State_786900);
		inst->AddMethod(0x36c, &Proc_786880, &State_786B80);
		inst->AddMethod(0x36d, &Proc_786880, &State_7869C0);
		inst->AddMethod(0x36e, &Proc_786880, &State_786AB0);

		inst->AddLocal(&Proc_786880, tTRUTH);
		inst->AddLocal(&Proc_786880, tEntity);
		inst->AddLocal(&Proc_786880, tINTEGER);
		inst->AddLocal(&Proc_786880, tINTEGER);
		inst->AddLocal(&Proc_786880, tINTEGER);
		inst->AddLocal(&Proc_786880, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

master_ctrl_on_movable_object_ctrl::Create();
