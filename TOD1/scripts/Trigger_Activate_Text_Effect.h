// Trigger_Activate_Text_Effect script class. Native ctor @0x7F0340: Scriptbaked
// ctor 0x48A530 ("Trigger_Activate_Text_Effect", "Node", 0, 0),
// field_60 = 0x7F0050, 18 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 1 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x7F0050, state 0x7F0110
//   method 0x13c: thread 0x7F0050, state 0x7F01D0
//   method 0x1a0: thread 0x7F0050, state 0x7F02F0
//   method 0x1d7: thread 0x7F0050, state 0x7F02B0
//   method 0x1e7: thread 0x7F0050, state 0x7F0100
//   method 0x1fb: thread 0x7F0050, state 0x7F00D0
class Trigger_Activate_Text_Effect : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x7F0050
	//  (field_60; thread handler for all Text_Effect methods,
	//  objdump): states 1/2 pop-wait via @0x48E8F0(2) when a
	//  saved callstack ref exists (-1 and the default state
	//  decrement the stack size word and pop the callstack, 1
	//  returns); state 0 adjusts the stack by 1 (@0x48E6A0)
	//  into the park epilogue (state=1, sleep flags, scene-time
	//  read, sleep-until -1).
	static void Handler_7F0050(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
				if (result != -1)
					break;
			}
			else
			{
				break;
			}
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;

		default:
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x13B (@0x7F0110,
	//  objdump): runs Helper_7EFE10 into a temp; a nonzero
	//  result goes straight to the tail decrease. Otherwise
	//  journals 0xC, zeroes params+0x40, then zeroes thread
	//  local slot 0 unless the CacheScriptNode params+0x254
	//  node's params+0x90 word is zero AND this node IsDisabled
	//  (@0x88C8D0) reports true (the 0x90 gate skips the poll
	//  and goes straight to the store); journals 0x10, zeroes
	//  params+0x50; tail decrease (@0x48CD50).
	static void State_7F0110(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7EFE10(thread, &tmp);
		if (tmp == 0 && node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0xC);
			params[0x40 / sizeof(uint32_t)] = 0;
			bool zeroSlot =
				ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) != 0;
			if (!zeroSlot)
			{
				bool disabled = false;
				node->IsDisabled(&disabled);
				zeroSlot = !disabled;
			}
			if (zeroSlot)
				thread->CurrentLocalSlot(0) = 0;
			node->_86B4B0(0x10);
			params[0x50 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7F01D0,
	//  objdump): clears params slots through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode — +0x40 (journal 0xC; a zeroed slot
	//  also journals 0x10 and zeroes params+0x50), +0x44
	//  (0xD), +0x48 (0xE) — writing each pair[0] back, with a
	//  saved-callstack-ref bail to the tail decrease between
	//  slots; tail decrease (@0x48CD50).
	static void State_7F01D0(ScriptThread* thread, void*)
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

		const uint32_t cleared40 = clearSlot(0x40, 0xC);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (cleared40 == 0)
		{
			node->_86B4B0(0x10);
			params[0x50 / sizeof(uint32_t)] = 0;
		}
		clearSlot(0x44, 0xD);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x48, 0xE);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7F02F0,
	//  objdump): polls IsDisabled (@0x88C8D0); when
	//  ArgWord(args) == 0x13 and not disabled, runs
	//  Helper_7EFF30(thread, 0) under this node; tail decrease
	//  (@0x48CD50).
	static void State_7F02F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		if (ArgWord(args) == 0x13 && !disabled)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_7EFF30(thread);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7F02B0,
	//  objdump): when params+0x50 is zero, runs Helper_7EFE10
	//  into a temp, journals 0x10 and stores the result into
	//  params+0x50; tail decrease (@0x48CD50).
	static void State_7F02B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x50 / sizeof(uint32_t)] == 0)
		{
			int tmp = 0;
			Helper_7EFE10(thread, &tmp);
			node->_86B4B0(0x10);
			node->m_Parameters[0x50 / sizeof(uint32_t)] = (uint32_t)tmp;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7F0100,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	//  Verified faithful: native @0x7f0100 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7F0100(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7F00D0,
	//  objdump): when params+0x4C is zero and params+0x50 is
	//  nonzero, runs Helper_7EFFB0(thread, 0); tail decrease
	//  (@0x48CD50).
	static void State_7F00D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x4C / sizeof(uint32_t)] == 0 &&
		    node->m_Parameters[0x50 / sizeof(uint32_t)] != 0)
		{
			Helper_7EFFB0(thread);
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

	//  Purpose: first args word of a method call (zero for null
	//  args; native dereferences directly).
	static uint32_t ArgWord(void* args) { return args ? *(const uint32_t*)args : 0; }

	//  Purpose: poll one script-entity property word (@0x86A6A0
	//  GetScriptEntityPropertyValue); out zeroed first
	//  (character_sound_ctrl PollWord_86A6A0 precedent).
	static uint32_t PollWord_86A6A0(Node* node, const uint32_t propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue((int)propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (camera_basic_ai PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: native tSTRING PerformOperation(1) comparison with
	//  the empty-string constant (@0x9B3356): true when the string
	//  word is empty (the repo StringType has no PerformOperation
	//  override, Trigger_Activate_Mounted_Gun StringIsEmpty_631940
	//  precedent). A null word counts as empty (port-side guard).
	static bool StringIsEmpty_631940(const uint32_t word)
	{
		const char* const text = (const char*)(uintptr_t)word;
		return !text || text[0] == '\0';
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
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

	//  Purpose: pair resolve @0x631940 (cdecl (thread, pair);
	//  pair[1] = node; pair[0] = result; called by Helper_7EFE10
	//  under CommonTriggerScriptNode). GOG has the real body in
	//  place at the VA (no SecuROM slot jump), so this is a full
	//  port:
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5 (polled once here; native
	//     re-polls before each comparison and the poll has no
	//     side effects): 0 stores CommonScriptNode's params+0x84
	//     into 0x5B4; 1 stores 0; 2 stores the grandparent; 4 the
	//     great-grandparent; 3 and 5 run the name resolve below;
	//     any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string
	//     (@0x9B3356, tSTRING op1); a non-empty name also needs
	//     0x5B7 == 0xB. Then polls/journals 0x5B6 again and finds
	//     that name below the base node (the parent for case 5,
	//     CurrentScriptNode's scene for case 3), stores the result
	//     into 0x5B4 and gates on a saved callstack ref. 0x5B4
	//     nonzero, or 0x5B7 in {0xB, 0xE}, continues to the tail;
	//     otherwise pair[0] = 0;
	//   - tail: when the node has "ActionList" (@0x9C04D4),
	//     clears the 0x5B8 list (ListType op 3), walks the
	//     children that have the Cache params+0xD4 property and
	//     pushes those whose property word (index 1) is 0 or 2
	//     into the 0x5B8 list (ListType op 9); then, when the
	//     parent has "Reactivate" (@0x9C04C8), copies the
	//     parent's 0x5B9 word into the node's 0x5B9.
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
			if (!StringIsEmpty_631940(word) &&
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
	//  (thread, pair); pair[1] = node): pools the name (@488290)
	//  of pair[1]'s first child (node+0x44) and lowercases it in
	//  place (tSTRING op8 @0x87A679); when its length (op7
	//  @0x87A651) exceeds 10, it takes the first 11 chars (op10
	//  @0x87A6C0, substring {out, 0, 11, name}) and compares them
	//  with "actionsound" (@0x9C04E8, op1 @0x87A4A1 = AreEqual);
	//  an equal prefix fires CallPropertySetter(0x5BA, {child})
	//  on pair[1] (@0x86A6C0). Always writes pair[0] = 1 and
	//  frees the pooled name (@4778D0) on exit. The repo
	//  StringType has no PerformOperation override, so the decoded
	//  ops are modelled directly (Trigger_Activate_Weapons
	//  Helper_632060 precedent); the ASCII lowercase matches the
	//  native CRT tolower for the name characters involved. Null
	//  guards are port-side (native dereferences unchecked).
	static void Helper_632060(ScriptThread*, uint32_t pair[2])
	{
		Node* const pairNode = pair ? (Node*)(uintptr_t)pair[1] : nullptr;
		Node* const firstChild = pairNode ? pairNode->m_FirstChild : nullptr;
		uint32_t nameWord = 0;
		if (firstChild)
		{
			const char* const name = firstChild->GetName();
			nameWord = name ? PoolStrdup_488290(name) : 0;
		}
		char* const pooled = (char*)(uintptr_t)nameWord;
		if (pooled)
		{
			for (char* p = pooled; *p; ++p)
			{
				if (*p >= 'A' && *p <= 'Z')
					*p = (char)(*p - 'A' + 'a');
			}
			if (std::strlen(pooled) > 10 &&
			    std::strncmp(pooled, "actionsound", 11) == 0)
			{
				uint32_t childWord = (uint32_t)(uintptr_t)firstChild;
				pairNode->CallPropertySetter(0x5BA, &childWord);
			}
		}
		ReleaseStringWord_4778D0(nameWord);
		if (pair)
			pair[0] = 1;
	}

	//  Purpose: pair-activate helper @0x631E90 (cdecl (thread,
	//  pair); pair[0] = node; called by Helper_7EFF30 under
	//  CommonTriggerScriptNode). GOG has the real body in place
	//  at the VA. When the node's 0x5BA word is nonzero it re-reads
	//  it and sends script -5 with that word to the Cache
	//  params+0x254 node's params+0x3C node (gating on a callstack
	//  ref). Then, when the node has "APBonus" (@0x9C04E0) and its
	//  0x5BC word is positive, it fires TriggerGlobalScript 0x127
	//  with that word on the Cache params+0x268 node's params+0x20
	//  node. pair is not written. Null guards are port-side.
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

	//  Purpose: pair helper @0x631F90 (cdecl (thread, pair);
	//  pair[0] = node; called by Helper_7EFFB0 under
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

	//  Purpose: text pair-resolve helper @0x7EFE10 (cdecl
	//  (thread, &out)): probes this node under
	//  CommonTriggerScriptNode through the pair thunk @0x631940
	//  (full port above; native pair[1] = this node); zero pair[0]
	//  writes *out = 0. Otherwise Helper_632060 runs under
	//  CommonTriggerScriptNode and *out = 1 when its pair[0] word
	//  is nonzero (it always writes 1; the tSTRING ops inside are
	//  the port's documented deviation).
	static void Helper_7EFE10(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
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
		*out = pair2[0] != 0 ? 1 : 0;
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies (see Node.cpp).
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: text-effect trigger helper @0x7EFE90 (cdecl
	//  (thread, 0); called by Helper_7EFF30): builds a 10-word
	//  buffer {params+0x08, params+0x18, params+0x1C,
	//  params+0x20, float params+0x24, float params+0x28,
	//  params+0x10, params+0x14, CacheScriptNode params+0x2E0,
	//  params+0x2C} and triggers global script 0x23A
	//  (@0x86A340) on the CacheScriptNode params+0x264 node's
	//  params+0x14 object.
	static void Helper_7EFE90(ScriptThread* thread)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		int buf[10] = {
			(int)params[0x08 / sizeof(uint32_t)],
			(int)params[0x18 / sizeof(uint32_t)],
			(int)params[0x1C / sizeof(uint32_t)],
			(int)params[0x20 / sizeof(uint32_t)],
			0, 0,
			(int)params[0x10 / sizeof(uint32_t)],
			(int)params[0x14 / sizeof(uint32_t)],
			(int)ParamWord(CacheScriptNode, 0x2E0),
			(int)params[0x2C / sizeof(uint32_t)]
		};
		*(float*)&buf[4] = *reinterpret_cast<const float*>(&params[0x24 / sizeof(uint32_t)]);
		*(float*)&buf[5] = *reinterpret_cast<const float*>(&params[0x28 / sizeof(uint32_t)]);
		Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x14), 0x23A, buf);
	}

	//  Purpose: text settle helper @0x7EFF30 (cdecl (thread, 0);
	//  called by State_7F02F0 and Helper_7EFFB0): runs
	//  Helper_7EFE90; a saved callstack ref returns. Runs the
	//  @0x631E90 pair thunk under CommonTriggerScriptNode
	//  (native builds the pair in its outgoing argument slot with
	//  pair[0] = this node); a saved callstack ref returns. Polls
	//  script-entity property 0x5B9 (@0x86A6A0) on the node+0x40
	//  object: zero returns; nonzero journals 0xF and zeroes
	//  params+0x4C.
	static void Helper_7EFF30(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		Helper_7EFE90(thread);
		if (thread->HasCallStackRef())
			return;
		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Thunk_631E90(thread, pair);
		if (thread->HasCallStackRef())
			return;
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		uint32_t out5B9 = 0;
		if (node40)
			node40->GetScriptEntityPropertyValue(0x5B9, (uint8_t*)&out5B9);
		if (out5B9 == 0)
			return;
		node->_86B4B0(0xF);
		node->m_Parameters[0x4C / sizeof(uint32_t)] = 0;
	}

	//  Purpose: text timer helper @0x7EFFB0 (cdecl (thread, 0);
	//  called by State_7F00D0): runs the @0x631F90 pair thunk
	//  under CommonTriggerScriptNode (native pair[0] = this
	//  node); a saved callstack ref returns. params+0x38 float
	//  timer > 0 sends script -6 (@0x869E60) to the
	//  CacheScriptNode params+0x254 node's params+0x50 object
	//  with {this node, 0x13, timer}; otherwise runs Helper_7EFF30
	//  under this node.
	static void Helper_7EFFB0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Thunk_631F90(thread, pair);
		if (thread->HasCallStackRef())
			return;
		uint32_t* const params = node->m_Parameters;
		const float timer = *reinterpret_cast<const float*>(&params[0x38 / sizeof(uint32_t)]);
		if (timer > 0.0f)
		{
			int buf[3] = { (int)(uintptr_t)node, 0x13, 0 };
			*(float*)&buf[2] = timer;
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50),
			                 -6, buf);
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_7EFF30(thread);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Text_Effect", "Node", false, false);

		//  *(inst+0x60) = 0x7F0050 (native ctor).
		inst->SetField60(&Handler_7F0050);

		inst->AddMember(0x88e, nullptr, 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x88f, nullptr, 0);
		inst->AddMember(0x890, nullptr, 0);
		inst->AddMember(0x891, nullptr, 0);
		inst->AddMember(0x892, (char*)"1.000000", 0);
		inst->AddMember(0x893, nullptr, 0);
		inst->AddMember(0x894, (char*)"false", 0);
		inst->AddMember(0x5b7, (char*)"62", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b5, nullptr, 0);

		inst->AddMethod(0x13b, &Handler_7F0050, &State_7F0110);
		inst->AddMethod(0x13c, &Handler_7F0050, &State_7F01D0);
		inst->AddMethod(0x1a0, &Handler_7F0050, &State_7F02F0);
		inst->AddMethod(0x1d7, &Handler_7F0050, &State_7F02B0);
		inst->AddMethod(0x1e7, &Handler_7F0050, &State_7F0100);
		inst->AddMethod(0x1fb, &Handler_7F0050, &State_7F00D0);

		inst->AddLocal(&Handler_7F0050, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Text_Effect::Create();
