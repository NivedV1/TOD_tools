// Trigger_Lock_To_Mounted_Weapon script class. Native ctor @0x7FC520: Scriptbaked
// ctor 0x48A530 ("Trigger_Lock_To_Mounted_Weapon", "Node", 0, 1),
// field_60 = 0x7FBE30, 14 AddMember calls (native order),
// 5 AddMethod calls (push order state, thread, id) and
// 2 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7FBE30, state 0x7FC280
//   method 0x13c: thread 0x7FBE30, state 0x7FBEB0
//   method 0x1d7: thread 0x7FBE30, state 0x7FC2F0
//   method 0x1e7: thread 0x7FBE30, state 0x7FBEA0
//   method 0x1fb: thread 0x7FBE30, state 0x7FC4E0
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x7FBE30.
class Trigger_Lock_To_Mounted_Weapon : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x7FBE30 when park-shaped,
	//  plus any byte-identical siblings): state 0 falls through,
	//  states 1/2 pop-wait via @48E8F0(2) (-1 pops the callstack,
	//  1 returns), any other state pops the callstack; park
	//  epilogue state=1, sleep flags, scene-time read, sleep-until
	//  -1 (HUD_menues Handler_6D8360 shape, same as
	//  Trigger_Root_Menu::ParkHandler).
	static void ParkHandler(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: park field_60 and thread handler and local proc @0x7FBE30 (methods 0x13a, 0x13c, 0x1d7, 0x1e7, 0x1fb). Native body is the shared park shape; body in ParkHandler.
	static void Handler_7FBE30(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: lock thread handler @0x7FC340 (AddLocal proc;
	//  also the StoreMethodInformation target of State_7FC4E0):
	//  6-state machine on the current stack element's m_Current
	//  (jump table @0x7FC4BC). State 0 runs the pair helper
	//  @0x631F90 under CommonTriggerScriptNode (pair[0] = node;
	//  native reuses the caller's second argument slot for it) and
	//  gates pop(1); state 1 gates pop(1); states 2/3 gate pop(3),
	//  journal _86B4B0(6) on the stack node and subtract
	//  Scene::RealTimePassed (@0xA3DCC0) from the params+0x1C
	//  float timer. States 0-3 then share the timer check: timer > 0
	//  re-arms state 2 with a frame wait (Scene::TotalFrames/
	//  NewFrameNumber + 1 by SceneTimeSynced); otherwise
	//  Helper_7FC0F0 runs under this node. State 4 (and the helper
	//  path) gates pop(4), runs the @0x631E90 pair helper under
	//  CommonTriggerScriptNode (pair[0] = node) and gates pop(5);
	//  state 5 enters at the pop(5) gate. The tail polls
	//  script-entity property 0x5B9 (@0x86A6A0) on the node+0x40
	//  object: zero pops the callstack; nonzero journals
	//  _86B4B0(0xB), zeroes params+0x30 and pops. Gates call
	//  PopFromStackAndSetCurrent(k) (@0x48E8F0) when a saved
	//  callstack ref exists (-1 pops, 1 returns). Null guard is
	//  port-side.
	static void Handler_7FC340(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;

		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			Thunk_631F90(thread, pair);
			const int r = gate(1);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			goto TIMER_CHECK;
		}

		case 1:
		{
			const int r = gate(1);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			goto TIMER_CHECK;
		}

		case 2:
		case 3:
		{
			const int r = gate(3);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			if (node)
				node->_86B4B0(6);
			if (params)
				*reinterpret_cast<float*>(&params[0x1C / sizeof(uint32_t)]) -= Scene::RealTimePassed;
			goto TIMER_CHECK;
		}

		case 4:
			goto POP4_GATE;

		case 5:
			goto POP5_GATE;

		default:
			goto POP_EXIT;
		}

	TIMER_CHECK:
		if (params &&
		    *reinterpret_cast<float*>(&params[0x1C / sizeof(uint32_t)]) > 0.0f)
		{
			thread->GetCurrentStackElement()->m_Current = 2;
			thread->SetFrameWait(thread->IsSceneTimeSynced()
				? Scene::TotalFrames + 1
				: Scene::NewFrameNumber + 1);
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_7FC0F0(thread);

	POP4_GATE:
	{
		const int r = gate(4);
		if (r == -1)
			goto POP_EXIT;
		if (r == 1)
			return;
	}
	{
		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Thunk_631E90(thread, pair);
	}

	POP5_GATE:
	{
		const int r = gate(5);
		if (r == -1)
			goto POP_EXIT;
		if (r == 1)
			return;
	}
	{
		Node* node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		uint32_t out5B9 = 0;
		if (node40)
			node40->GetScriptEntityPropertyValue(0x5B9, (uint8_t*)&out5B9);
		if (out5B9 == 0)
			goto POP_EXIT;
		if (node)
			node->_86B4B0(0xB);
		if (params)
			params[0x30 / sizeof(uint32_t)] = 0;
	}

	POP_EXIT:
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13A (@0x7FC280, objdump):
	//  runs Helper_7FBFE0 into a temp; when the result is zero
	//  and the CacheScriptNode params+0x254 node's params+0x90
	//  word is zero, polls IsDisabled (@0x88C8D0) on this node
	//  (result discarded), then journals _86B4B0(0xC) and zeroes
	//  params+0x34; tail decrease (@0x48CD50).
	static void State_7FC280(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7FBFE0(thread, &tmp);
		if (tmp == 0 && node)
		{
			if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) == 0)
			{
				bool disabled = false;
				node->IsDisabled(&disabled);
			}
			node->_86B4B0(0xC);
			if (node->m_Parameters)
				node->m_Parameters[0x34 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7FBEB0, objdump):
	//  clears four params slots through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode — params+0x24 (journal 8), params+0x28
	//  (journal 9), params+0x2C (journal 0xA), params+0x10
	//  (journal 3) — writing each pair[0] back, with a saved-
	//  callstack-ref bail to the tail decrease between slots;
	//  a zeroed +0x24 or +0x10 slot also journals 0xC and zeroes
	//  params+0x34; tail decrease (@0x48CD50).
	static void State_7FBEB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		auto clearSlot = [&](int offset, uint32_t journal) -> uint32_t
		{
			uint32_t pair[2] = {0, params[offset / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(journal);
			params[offset / sizeof(uint32_t)] = pair[0];
			return pair[0];
		};

		const uint32_t cleared24 = clearSlot(0x24, 8);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (cleared24 == 0)
		{
			node->_86B4B0(0xC);
			params[0x34 / sizeof(uint32_t)] = 0;
		}

		clearSlot(0x28, 9);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		clearSlot(0x2C, 0xA);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		const uint32_t cleared10 = clearSlot(0x10, 3);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (cleared10 == 0)
		{
			node->_86B4B0(0xC);
			params[0x34 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7FC2F0, objdump):
	//  when params+0x34 is zero, runs Helper_7FBFE0 into a temp,
	//  journals _86B4B0(0xC) on this node and stores the result
	//  into params+0x34; tail decrease (@0x48CD50).
	static void State_7FC2F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x34 / sizeof(uint32_t)] == 0)
		{
			int tmp = 0;
			Helper_7FBFE0(thread, &tmp);
			node->_86B4B0(0xC);
			node->m_Parameters[0x34 / sizeof(uint32_t)] = (uint32_t)tmp;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7FBEA0, objdump):
	//  two-instruction tail decrease only (@0x48CD50).
	//  Verified faithful: native @0x7fbea0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7FBEA0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7FC4E0, objdump):
	//  when CommonScriptNode params+0x30 is zero and params+0x34
	//  is nonzero, stores method information pairing
	//  Handler_7FBE30 -> Handler_7FC340 on CommonScriptNode with
	//  GlobalScriptsArray[327] (@0xA3BCC0) via the @0x48CE10
	//  wrapper (StoreMethodInformation field_4 = 0); tail
	//  decrease (@0x48CD50).
	static void State_7FC4E0(ScriptThread* thread, void*)
	{
		uint32_t* const params = CommonScriptNode ? CommonScriptNode->m_Parameters : nullptr;
		if (params && params[0x30 / sizeof(uint32_t)] == 0 &&
		    params[0x34 / sizeof(uint32_t)] != 0)
		{
			thread->StoreMethodInformation(&Handler_7FBE30, 0, &Handler_7FC340,
			                               CommonScriptNode,
			                               (Scriptbaked*)GlobalScriptsArray[327]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: read one parameters word (byte offset) of a node;
	//  zero when the node or its parameters are missing (port
	//  guard; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset; nullptr when the slot holds no plausible node
	//  pointer (template slots can still hold serialized ids;
	//  Node::TriggerGlobalScript guard precedent).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		Node* result = (Node*)(uintptr_t)ParamWord(node, byteOffset);
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: poll one script-entity property word (@0x86A6A0):
	//  Node::GetScriptEntityPropertyValue(node, id, &out); out zeroed
	//  first (Trigger_Activate_Weapons PollWord_86A6A0 precedent).
	static uint32_t PollWord_86A6A0(Node* node, const uint32_t propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue((int)propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (Trigger_Activate_Weapons PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: native tSTRING PerformOperation(1) comparison with the
	//  empty-string constant (@0x9B3356; the StringType op1 block
	//  @0x87A4A1 stores the AreEqual bool, so 1 means equal/empty):
	//  true when the string word is empty (the repo StringType has no
	//  PerformOperation override). A null word counts as empty
	//  (port-side guard; native dereferences it).
	static bool StringIsEmpty_631940(const uint32_t word)
	{
		const char* const text = (const char*)(uintptr_t)word;
		return !text || text[0] == '\0';
	}

	//  Purpose: AddScriptProperty (@0x869EA0) with null guards;
	//  stores one dword property on the target node.
	static void AddProp869EA0(Node* node, uint32_t propertyIndex, int value)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptPropertyWord(propertyIndex, (const uint32_t)value);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies (see Node.cpp).
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: native @0x488290 pool strdup (master_control_load_ctrl
	//  PoolStrdup_488290 precedent): give a string word its own
	//  owned copy (new char[len+1] + strcpy here, paired with
	//  ReleaseStringWord_4778D0 below).
	static uint32_t PoolStrdup_488290(const char* src)
	{
		if (!src)
			return 0;
		char* const copy = new char[std::strlen(src) + 1];
		std::strcpy(copy, src);
		return (uint32_t)(uintptr_t)copy;
	}

	//  Purpose: native @0x4778D0 ReleaseMemory (master_control_load_ctrl
	//  ReleaseStringWord_4778D0 precedent): free an owned string
	//  word before it is replaced; the slot is zeroed here
	//  (native leaves the slot unchanged, freeing only).
	static void ReleaseStringWord_4778D0(uint32_t& word)
	{
		if (word)
		{
			delete[] (char*)(uintptr_t)word;
			word = 0;
		}
	}

	//  Purpose: pair resolve helper @0x631940 (cdecl
	//  (thread, pair); pair[1] = node; pair[0] = result; called by
	//  Helper_7FBFE0 under CommonTriggerScriptNode). GOG has the
	//  real body in place at the VA (no SecuROM slot), so this is a
	//  full port:
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5 (polled once here; native
	//     re-polls before each comparison and the poll has no side
	//     effects): 0 stores CommonScriptNode's params+0x84 into
	//     0x5B4; 1 stores 0; 2 stores the grandparent; 4 the
	//     great-grandparent; 3 and 5 run the name resolve below;
	//     any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string
	//     (@0x9B3356, tSTRING op1). The op1 result is the AreEqual
	//     bool (1 = equal), so native's `je` on zero means:
	//     non-empty continues, an empty name also needs
	//     0x5B7 == 0xB.
	//     Then polls/journals 0x5B6 again and finds that name below
	//     the base node (the parent for case 5,
	//     CommonTriggerScriptNode's scene for case 3), stores the
	//     result into 0x5B4 and gates on a saved callstack ref.
	//     0x5B4 nonzero, or 0x5B7 in {0xB, 0xE}, continues to the
	//     tail; otherwise pair[0] = 0;
	//   - tail: when the node has "ActionList" (@0x9C04D4), clears
	//     the 0x5B8 list (ListType op 3), walks the children that
	//     have the Cache params+0xD4 property and pushes those
	//     whose property word (index 1) is 0 or 2 into the 0x5B8
	//     list (ListType op 9); then, when the parent has
	//     "Reactivate" (@0x9C04C8), copies the parent's 0x5B9 word
	//     into the node's 0x5B9.
	//  pair[0] = 1 on the tail path and is left untouched on the
	//  callstack-ref returns. The list operations use the port
	//  ListType layout (ListType.cpp cases 3/9): op 3 reads the
	//  handle at params[0], op 9 at params[1], so both pass the
	//  address of the handle word. Null guards are port-side.
	static void Thunk_631940(ScriptThread* thread, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* const node = (Node*)(uintptr_t)pair[1];
		if (!node || !node->m_Parameters)
			return;

		uint32_t one = 1;
		node->CallPropertySetter(0x5B3, &one);
		uint32_t zero = 0;
		node->CallPropertySetter(0x5B4, &zero);

		//  0x631AA2 / 0x631BAE: name resolve shared by cases 3/5.
		//  Returns 0 = return without writing pair[0], 1 = pair[0]
		//  = 0, 2 = continue at the tail.
		auto doNameCase = [&](const bool fromScene) -> int
		{
			uint32_t word = PollWord_86A6A0(node, 0x5B6);
			node->_86BB80(0x5B6, &word);
			if (StringIsEmpty_631940(word) &&
			    PollWord_86A6A0(node, 0x5B7) != 0xB)
				return 1;

			Node* base = nullptr;
			if (fromScene)
			{
				Node* const current = ScriptThread::CurrentScriptNode;
				base = current ? (Node*)current->GetScene() : nullptr;
			}
			else
			{
				base = node->m_Parent;
			}

			uint32_t word2 = PollWord_86A6A0(node, 0x5B6);
			node->_86BB80(0x5B6, &word2);
			int findArgs[2] = {0, (int)word2};
			if (base)
				base->FindNode_Impl(findArgs);
			const uint32_t found = (uint32_t)findArgs[0];
			node->CallPropertySetter(0x5B4, &found);

			if (thread && thread->HasCallStackRef())
				return 0;
			if (PollWord_86A6A0(node, 0x5B4) != 0)
				return 2;
			//  Native polls 0x5B7 twice (compared with 0xB, then
			//  0xE); the poll has no side effects, so two reads
			//  decide both.
			const uint32_t first5B7 = PollWord_86A6A0(node, 0x5B7);
			const uint32_t second5B7 = PollWord_86A6A0(node, 0x5B7);
			return (first5B7 == 0xB || second5B7 == 0xE) ? 2 : 1;
		};

		bool tail = false;
		int code = -1;
		switch (PollWord_86A6A0(node, 0x5B5))
		{
		case 0:
		{
			Node* const common = CommonScriptNode;
			const uint32_t word = (common && common->m_Parameters)
				? common->m_Parameters[0x84 / sizeof(uint32_t)] : 0;
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
			break;
		}
		case 1:
			zero = 0;
			node->CallPropertySetter(0x5B4, &zero);
			tail = true;
			break;
		case 2:
		{
			Node* const parent = node->m_Parent;
			const uint32_t word =
				(uint32_t)(uintptr_t)(parent ? parent->m_Parent : nullptr);
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
			break;
		}
		case 4:
		{
			Node* parent = node->m_Parent;
			parent = parent ? parent->m_Parent : nullptr;
			const uint32_t word =
				(uint32_t)(uintptr_t)(parent ? parent->m_Parent : nullptr);
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
			break;
		}
		case 3:
			code = doNameCase(true);
			break;
		case 5:
			code = doNameCase(false);
			break;
		default:
			tail = true;
			break;
		}

		if (code == 0)
			return;
		if (code == 1)
		{
			pair[0] = 0;
			return;
		}
		if (code == 2)
			tail = true;
		if (!tail)
			return;

		//  0x631CF2: tail.
		int actionArgs[2] = {0, (int)(uintptr_t)"ActionList"};
		node->HasProperty(actionArgs);
		if (actionArgs[0] != 0)
		{
			uint32_t list = PollWord_86A6A0(node, 0x5B8);
			node->_86BB80(0x5B8, &list);
			int* clearArgs[1] = {(int*)&list};
			if (GlobalScriptsArray[65])
				((DataType*)GlobalScriptsArray[65])->PerformOperation(3, clearArgs);

			for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
			{
				const uint32_t cacheProp = ParamWord(CacheScriptNode, 0xD4);
				int propArgs[2] = {0, (int)cacheProp};
				child->HasPropertyId(propArgs);
				if (propArgs[0] == 0)
					continue;

				uint32_t value = 0;
				PollWord_869E80(child, 1, value);
				if (value != 0)
				{
					PollWord_869E80(child, 1, value);
					if (value != 2)
						continue;
				}

				uint32_t itemList = PollWord_86A6A0(node, 0x5B8);
				node->_86BB80(0x5B8, &itemList);
				int pushArgs[2] = {(int)(uintptr_t)child, (int)(uintptr_t)&itemList};
				if (GlobalScriptsArray[65])
					((DataType*)GlobalScriptsArray[65])->PerformOperation(9, pushArgs);
			}

			Node* const parent = node->m_Parent;
			int reactArgs[2] = {0, (int)(uintptr_t)"Reactivate"};
			if (parent)
				parent->HasProperty(reactArgs);
			if (reactArgs[0] != 0)
			{
				const uint32_t value = PollWord_86A6A0(parent, 0x5B9);
				node->CallPropertySetter(0x5B9, &value);
			}
		}

		pair[0] = 1;
	}

	//  Purpose: name-resolve pair helper @0x632060 (cdecl
	//  (thread, pair); pair[1] = node): reads the raw node+0x44
	//  word of pair[1], pools its name (@488290), runs tSTRING
	//  PerformOperation 8/7 on the name word and, when the index
	//  result exceeds 10, operations 10/1 (the latter against
	//  the "actionsound" literal); when the operation-10 word is
	//  nonzero it calls CallPropertySetter(0x5BA, {0, node+0x44
	//  word}) on pair[1]. Always writes pair[0] = 1 and frees the
	//  pooled name (@4778D0) on exit. Structural port:
	//  tSTRING PerformOperation is the DataType base no-op in the
	//  port, so the buffers stay zero-initialized and the 0x5BA
	//  setter is not reached here (documented deviation;
	//  Trigger_Activate_Camera Helper_632060 precedent).
	static void Helper_632060(ScriptThread*, uint32_t pair[2])
	{
		Node* pairNode = pair ? (Node*)(uintptr_t)pair[1] : nullptr;
		uint32_t nameWord = 0;
		if (pairNode)
		{
			const uint32_t node44 = *(const uint32_t*)((const char*)pairNode + 0x44);
			Node* node44Ptr = (Node*)(uintptr_t)node44;
			if (node44Ptr)
			{
				const char* name = node44Ptr->GetName();
				nameWord = name ? PoolStrdup_488290(name) : 0;

				DataType* const stringType = tSTRING;
				if (stringType)
				{
					int buf8[2] = {0, (int)nameWord};
					stringType->PerformOperation(8, buf8);
					int buf7[2] = {0, (int)nameWord};
					stringType->PerformOperation(7, buf7);
					if (buf7[0] > 10)
					{
						int buf10[3] = {0, 0xB, (int)nameWord};
						stringType->PerformOperation(10, buf10);
						int buf1[2] = {0, (int)(uintptr_t)"actionsound"};
						stringType->PerformOperation(1, buf1);
						uint32_t released = (uint32_t)buf1[0];
						ReleaseStringWord_4778D0(released);
						if (buf10[0] != 0)
						{
							uint32_t setterPair[2] = {0, node44};
							pairNode->CallPropertySetter(0x5BA, setterPair);
						}
					}
				}
			}
		}
		ReleaseStringWord_4778D0(nameWord);
		if (pair)
			pair[0] = 1;
	}

	//  Purpose: pair helper @0x631F90 (cdecl (thread, pair);
	//  pair[0] = node; called by Handler_7FC340 state 0 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA: sets 0x5BE = 1 on the node, then, when its 0x5B5
	//  word is 1, copies the parent's (node->m_Parent) 0x5BF word
	//  into 0x5B4. pair is not written. Null guards are port-side
	//  (native dereferences the parent unchecked; a missing parent
	//  leaves the copied value 0).
	static void Thunk_631F90(ScriptThread*, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* const node = (Node*)(uintptr_t)pair[0];
		if (!node)
			return;

		uint32_t one = 1;
		node->CallPropertySetter(0x5BE, &one);
		if (PollWord_86A6A0(node, 0x5B5) != 1)
			return;

		uint32_t word = 0;
		Node* const parent = node->m_Parent;
		if (parent)
			word = PollWord_86A6A0(parent, 0x5BF);
		node->CallPropertySetter(0x5B4, &word);
	}

	//  Purpose: pair-activate helper @0x631E90 (cdecl (thread,
	//  pair); pair[0] = node; called by Handler_7FC340 after the
	//  pop(4) gate under CommonTriggerScriptNode). GOG has the real
	//  body in place at the VA. When the node's 0x5BA word is
	//  nonzero it re-reads it and sends script -5 with that word to
	//  the Cache params+0x254 node's params+0x3C node (gating on a
	//  callstack ref). Then, when the node has "APBonus"
	//  (@0x9C04E0) and its 0x5BC word is positive, it fires
	//  TriggerGlobalScript 0x127 with that word on the Cache
	//  params+0x268 node's params+0x20 node. pair is not written.
	//  Null guards are port-side.
	static void Thunk_631E90(ScriptThread* thread, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* const node = (Node*)(uintptr_t)pair[0];
		if (!node)
			return;

		if (PollWord_86A6A0(node, 0x5BA) != 0)
		{
			Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C);
			uint32_t args[1] = {PollWord_86A6A0(node, 0x5BA)};
			SendScript869E60(target, -5, args);
			if (thread && thread->HasCallStackRef())
				return;
		}

		int args[2] = {0, (int)(uintptr_t)"APBonus"};
		node->HasProperty(args);
		if (args[0] == 0)
			return;

		if ((int32_t)PollWord_86A6A0(node, 0x5BC) <= 0)
			return;

		Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
		uint32_t value = PollWord_86A6A0(node, 0x5BC);
		if (target)
			target->TriggerGlobalScript(0x127, &value);
	}

	//  Purpose: lock-resolve helper @0x7FBFE0 (cdecl (thread,
	//  &out); called by states 0x7FC280/0x7FC2F0): probes this
	//  node under CommonTriggerScriptNode through the pair helper
	//  @0x631940 (full port above); a zero pair[0] writes
	//  *out = 0. Otherwise the @0x632060 name-resolve pair helper
	//  runs (always pair[0] = 1 in the port's structural copy),
	//  then FindNode_Impl (@0x88EB60)
	//  runs on this node with args {params+0x0C} between journals
	//  _86B4B0(2)/_86B4B0(3); the found word is stored to
	//  params+0x10. A saved callstack ref bails without writing
	//  *out; a nonzero found word writes *out = 1. When zero, the
	//  same find repeats on the GetScene() node (@0x88C570):
	//  nonzero writes *out = 1, zero writes *out = 0. Null guards
	//  are port-side.
	static void Helper_7FBFE0(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* const params = node->m_Parameters;

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Thunk_631940(thread, pair);
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}

		uint32_t pair2[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Helper_632060(thread, pair2);
		if (pair2[0] == 0)
		{
			*out = 0;
			return;
		}

		node->_86B4B0(2);
		int findArgs[1] = { (int)params[0x0C / sizeof(uint32_t)] };
		node->FindNode_Impl(findArgs);
		node->_86B4B0(3);
		params[0x10 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread->HasCallStackRef())
			return;
		if (findArgs[0] != 0)
		{
			*out = 1;
			return;
		}

		Entity* const scene = node->GetScene();
		node->_86B4B0(2);
		int findArgs2[1] = { (int)params[0x0C / sizeof(uint32_t)] };
		if (scene)
			((Node*)scene)->FindNode_Impl(findArgs2);
		node->_86B4B0(3);
		params[0x10 / sizeof(uint32_t)] = (uint32_t)findArgs2[0];
		if (thread->HasCallStackRef())
			return;
		*out = (findArgs2[0] != 0) ? 1 : 0;
	}

	//  Purpose: lock-mode helper @0x7FC0F0 (cdecl (thread, 0);
	//  called by Handler_7FC340's timer path under this node):
	//  mode = params+0x04. The params+0x10 node gets script
	//  property 0x20 (AddScriptProperty @0x869EA0): 0 in mode 0
	//  (bails first when params+0x10 is zero), 1 in mode 2 and in
	//  every other mode. Mode 0 then sends script -14
	//  (@0x869E60, arg word = the params+0x10 node) to the
	//  CacheScriptNode params+0x254 node, bails on a saved
	//  callstack ref, journals _86B4B0(0x2E) on the
	//  CacheScriptNode params+0x258 node, stores 1 into its
	//  params+0xFC and triggers global script 0x21C
	//  (@0x86A340) on the params+0x10 node. Mode 2 journals the
	//  0x258 node, stores 0 into its params+0xFC, sends script -7
	//  to the Cache254 node, bails on a saved callstack ref and
	//  triggers global script 0x21D on the params+0x10 node.
	//  Other modes only journal the 0x258 node and store 0 into
	//  its params+0xFC. Null guards are port-side.
	static void Helper_7FC0F0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const target = ParamNode(node, 0x10);
		const uint32_t mode = params[0x04 / sizeof(uint32_t)];

		Node* const cache258 = ParamNode(CacheScriptNode, 0x258);
		auto store258 = [&](uint32_t value)
		{
			if (cache258)
			{
				cache258->_86B4B0(0x2E);
				if (cache258->m_Parameters)
					cache258->m_Parameters[0xFC / sizeof(uint32_t)] = value;
			}
		};

		if (mode == 0)
		{
			if (!target)
				return;
			AddProp869EA0(target, 0x20, 0);
			int sendWord = (int)(uintptr_t)target;
			SendScript869E60(ParamNode(CacheScriptNode, 0x254), -14, &sendWord);
			if (thread->HasCallStackRef())
				return;
			store258(1);
			Trig86A340(target, 0x21C, nullptr);
			return;
		}

		AddProp869EA0(target, 0x20, 1);
		store258(0);
		if (mode == 2)
		{
			SendScript869E60(ParamNode(CacheScriptNode, 0x254), -7, nullptr);
			if (thread->HasCallStackRef())
				return;
			Trig86A340(target, 0x21D, nullptr);
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Lock_To_Mounted_Weapon", "Node", false, true);

		//  *(inst+0x60) = 0x7FBE30 (native ctor).
		inst->SetField60(&Handler_7FBE30);

		inst->AddMember(0x837, (char*)"0", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x838, nullptr, 0);
		inst->AddMember(0x839, nullptr, 0);
		inst->AddMember(0x5b7, (char*)"56", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b5, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_7FBE30, &State_7FC280);
		inst->AddMethod(0x13c, &Handler_7FBE30, &State_7FBEB0);
		inst->AddMethod(0x1d7, &Handler_7FBE30, &State_7FC2F0);
		inst->AddMethod(0x1e7, &Handler_7FBE30, &State_7FBEA0);
		inst->AddMethod(0x1fb, &Handler_7FBE30, &State_7FC4E0);

		inst->AddLocal(&Handler_7FBE30, nullptr);
		inst->AddLocal(&Handler_7FC340, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Lock_To_Mounted_Weapon::Create();
