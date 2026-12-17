// Trigger_Activate_Vignette script class. Native ctor @0x7F2B80: Scriptbaked
// ctor 0x48A530 ("Trigger_Activate_Vignette", "Node", 0, 0),
// field_60 = 0x7F2890, 12 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 1 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x7F2890, state 0x7F2950
//   method 0x13c: thread 0x7F2890, state 0x7F2A10
//   method 0x1a0: thread 0x7F2890, state 0x7F2B30
//   method 0x1d7: thread 0x7F2890, state 0x7F2AF0
//   method 0x1e7: thread 0x7F2890, state 0x7F2940
//   method 0x1fb: thread 0x7F2890, state 0x7F2910
class Trigger_Activate_Vignette : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x7F2890
	//  (field_60 and AddLocal proc; thread handler for all
	//  Vignette methods, objdump): states 1/2 pop-wait via
	//  @0x48E8F0(2) when a saved callstack ref exists (-1 and
	//  the default state decrement the stack size word and pop
	//  the callstack, 1 returns); state 0 adjusts the stack by
	//  1 (@0x48E6A0) into the park epilogue (state=1, sleep
	//  flags, scene-time read, sleep-until -1).
	static void Handler_7F2890(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13B (@0x7F2950,
	//  objdump): runs Helper_7F2640 into a temp; a nonzero
	//  result goes straight to the tail decrease. Otherwise
	//  journals 7, zeroes params+0x20; when the
	//  CacheScriptNode params+0x254 node's params+0x90 word is
	//  zero, polls IsDisabled (@0x88C8D0) and zeroes thread
	//  local slot 0 when not disabled; journals 0xB, zeroes
	//  params+0x30; tail decrease (@0x48CD50).
	static void State_7F2950(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7F2640(thread, &tmp);
		if (tmp == 0 && node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(7);
			params[0x20 / sizeof(uint32_t)] = 0;
			if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) == 0)
			{
				bool disabled = false;
				node->IsDisabled(&disabled);
				if (!disabled)
					thread->CurrentLocalSlot(0) = 0;
			}
			node->_86B4B0(0xB);
			params[0x30 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7F2A10,
	//  objdump): clears params slots through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode — +0x20 (journal 7; a zeroed slot also
	//  journals 0xB and zeroes params+0x30), +0x24 (8), +0x28
	//  (9) — writing each pair[0] back, with a
	//  saved-callstack-ref bail to the tail decrease between
	//  slots; tail decrease (@0x48CD50).
	static void State_7F2A10(ScriptThread* thread, void*)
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

		const uint32_t cleared20 = clearSlot(0x20, 7);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (cleared20 == 0)
		{
			node->_86B4B0(0xB);
			params[0x30 / sizeof(uint32_t)] = 0;
		}
		clearSlot(0x24, 8);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x28, 9);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7F2B30,
	//  objdump): polls IsDisabled (@0x88C8D0); when
	//  ArgWord(args) == 0x13 and not disabled, runs
	//  Helper_7F2770(thread, 0) under this node; tail decrease
	//  (@0x48CD50).
	static void State_7F2B30(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		if (ArgWord(args) == 0x13 && !disabled)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_7F2770(thread);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7F2AF0,
	//  objdump): when params+0x30 is zero, runs Helper_7F2640
	//  into a temp, journals 0xB and stores the result into
	//  params+0x30; tail decrease (@0x48CD50).
	static void State_7F2AF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x30 / sizeof(uint32_t)] == 0)
		{
			int tmp = 0;
			Helper_7F2640(thread, &tmp);
			node->_86B4B0(0xB);
			node->m_Parameters[0x30 / sizeof(uint32_t)] = (uint32_t)tmp;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7F2940,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	//  Verified faithful: native @0x7f2940 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7F2940(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7F2910,
	//  objdump): when params+0x2C is zero and params+0x30 is
	//  nonzero, runs Helper_7F27F0(thread, 0); tail decrease
	//  (@0x48CD50).
	static void State_7F2910(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x2C / sizeof(uint32_t)] == 0 &&
		    node->m_Parameters[0x30 / sizeof(uint32_t)] != 0)
		{
			Helper_7F27F0(thread);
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

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (camera_basic_ai PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll one script-entity property word (@0x86A6A0
	//  thunk): node->GetScriptEntityPropertyValue(id, &out); out
	//  zeroed first (Trigger_Activate_Mounted_Gun
	//  PollWord_86A6A0 precedent).
	static uint32_t PollWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: model the native tSTRING PerformOperation(1) used by
	//  @0x631940: true when the string word is empty (compared
	//  against the empty-string constant @0x9B3356; the repo
	//  StringType has no PerformOperation override,
	//  Trigger_Activate_Mounted_Gun StringIsEmpty_631940
	//  precedent). A null word counts as empty (port-side guard).
	static bool StringIsEmpty_631940(const uint32_t word)
	{
		const char* text = (const char*)(uintptr_t)word;
		return !text || text[0] == '\0';
	}

	//  Purpose: run one operation of GlobalScriptsArray[65]
	//  (list(entity), @0xA3B8A8) through the DataType virtual so the
	//  port's ListType implementation owns the params layout
	//  (Trigger_Activate_Mounted_Gun ListOp_Entity precedent).
	static void ListOp_Entity(const int operationId, uint32_t* params)
	{
		if (GlobalScriptsArray[65])
			((DataType*)GlobalScriptsArray[65])->PerformOperation(operationId, params);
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

	//  Purpose: pair resolve @0x631940 (cdecl (thread, pair);
	//  pair[1] = node; called by Helper_7F2640 under
	//  CommonTriggerScriptNode). GOG has the real body in place
	//  at the VA (the old dump only had a SecuROM slot thunk), so
	//  this is a full port:
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5, re-polled before every
	//     comparison as native: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the
	//     name resolve below; any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string; a
	//     non-empty name also needs 0x5B7 == 0xB. Then finds that
	//     name below the base node (the parent for case 5, the
	//     CurrentScriptNode's scene for case 3), stores the result
	//     into 0x5B4 and gates on a saved callstack ref. 0x5B4
	//     nonzero, or 0x5B7 in {0xB, 0xE}, continues to the tail;
	//     otherwise pair[0] = 0;
	//   - tail: when the node has "ActionList" (@0x9C04D4),
	//     clears the 0x5B8 list (ListType op 3), walks the children
	//     that have the Cache params+0xD4 property and pushes those
	//     whose property word is 0 or 2 into the 0x5B8 list
	//     (ListType op 9); then, when the parent has "Reactivate"
	//     (@0x9C04C8), copies the parent's 0x5B9 word into the
	//     node's 0x5B9.
	//  pair[0] is written as ebx or 0 and left untouched on the
	//  callstack-ref returns. Null guards are port-side.
	static void VmPair_631940(ScriptThread* thread, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[1];
		if (!node || !node->m_Parameters)
			return;

		uint32_t one = 1;
		node->CallPropertySetter(0x5B3, &one);
		uint32_t zero = 0;
		node->CallPropertySetter(0x5B4, &zero);

		uint32_t ebx = 1;
		bool tail = false;

		//  0x631AA2 / 0x631BAE: name resolve shared by cases 3/5.
		//  Returns 0 = return without writing pair[0], 1 = pair[0]
		//  = 0, 2 = continue at the tail with ebx = 1.
		auto doPropCase = [&](const bool fromScene) -> int
		{
			uint32_t word = PollWord_86A6A0(node, 0x5B6);
			node->_86BB80(0x5B6, &word);
			ebx = 0xB;
			if (!StringIsEmpty_631940(word) &&
			    PollWord_86A6A0(node, 0x5B7) != ebx)
				return 1;

			Node* base = nullptr;
			if (fromScene)
			{
				Node* current = ScriptThread::CurrentScriptNode;
				base = current ? (Node*)current->GetScene() : nullptr;
			}
			else
			{
				base = node->m_Parent;
			}

			int findArgs[2] = {0, (int)word};
			if (base)
				base->FindNode_Impl(findArgs);
			const uint32_t found = (uint32_t)findArgs[0];
			node->CallPropertySetter(0x5B4, &found);

			if (thread && thread->HasCallStackRef())
				return 0;
			if (PollWord_86A6A0(node, 0x5B4) != 0)
				return 2;
			const uint32_t v7a = PollWord_86A6A0(node, 0x5B7);
			const uint32_t v7b = PollWord_86A6A0(node, 0x5B7);
			return (v7a == 0xB || v7b == 0xE) ? 2 : 1;
		};

		int code = -1;
		if (PollWord_86A6A0(node, 0x5B5) == 0)
		{
			Node* common = CommonScriptNode;
			uint32_t word = (common && common->m_Parameters)
				? common->m_Parameters[0x84 / sizeof(uint32_t)] : 0;
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 1)
		{
			zero = 0;
			node->CallPropertySetter(0x5B4, &zero);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 2)
		{
			Node* parent = node->m_Parent;
			uint32_t word = (uint32_t)(uintptr_t)(parent ? parent->m_Parent : nullptr);
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 4)
		{
			Node* parent = node->m_Parent;
			parent = parent ? parent->m_Parent : nullptr;
			uint32_t word = (uint32_t)(uintptr_t)(parent ? parent->m_Parent : nullptr);
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 3)
			code = doPropCase(true);
		else if (PollWord_86A6A0(node, 0x5B5) == 5)
			code = doPropCase(false);
		else
			tail = true;

		if (code == 0)
			return;
		if (code == 1)
		{
			pair[0] = 0;
			return;
		}
		if (code == 2)
		{
			ebx = 1;
			tail = true;
		}
		if (!tail)
			return;

		//  0x631CF2: tail.
		int args[2] = {0, (int)"ActionList"};
		node->HasProperty(args);
		if (args[0] != 0)
		{
			uint32_t list = PollWord_86A6A0(node, 0x5B8);
			node->_86BB80(0x5B8, &list);
			uint32_t clearParams[2] = {list, 0};
			ListOp_Entity(3, clearParams);

			for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
			{
				Node* cache = CacheScriptNode;
				const uint32_t cacheProp = (cache && cache->m_Parameters)
					? cache->m_Parameters[0xD4 / sizeof(uint32_t)] : 0;
				int propArgs[2] = {0, (int)cacheProp};
				child->HasPropertyId(propArgs);
				if (propArgs[0] == 0)
					continue;

				uint32_t value = 0;
				PollWord_869E80(child, ebx, value);
				if (value != 0)
				{
					PollWord_869E80(child, ebx, value);
					if (value != 2)
						continue;
				}

				uint32_t itemList = PollWord_86A6A0(node, 0x5B8);
				node->_86BB80(0x5B8, &itemList);
				uint32_t pushParams[2] = {(uint32_t)(uintptr_t)child, itemList};
				ListOp_Entity(9, pushParams);
			}

			Node* parent = node->m_Parent;
			int reactArgs[2] = {0, (int)"Reactivate"};
			if (parent)
				parent->HasProperty(reactArgs);
			if (reactArgs[0] != 0)
			{
				const uint32_t value = PollWord_86A6A0(parent, 0x5B9);
				node->CallPropertySetter(0x5B9, &value);
			}
		}

		pair[0] = ebx;
	}

	//  Purpose: name-resolve pair helper @0x632060 (cdecl
	//  (thread, pair); pair[1] = node): reads the raw node+0x44
	//  word of pair[1], pools its name (@488290) and models the
	//  native tSTRING sequence directly (the repo StringType has
	//  no PerformOperation override, Trigger_Activate_Mounted_Gun
	//  Helper_632060 precedent): operations 8/7 compute the name
	//  length, and when it exceeds 10, operation 10 prepares the
	//  name and operation 1 compares it with the "actionsound"
	//  literal (@0x9C04E8). A match fires
	//  CallPropertySetter(0x5BA, {node+0x44 word, 0}) on pair[1]
	//  (@0x86A6C0; native buffer[0] is the node+0x44 word).
	//  Always writes pair[0] = 1 and frees the pooled name
	//  (@4778D0) on exit. Null guards are port-side (native
	//  dereferences unchecked).
	static void Helper_632060(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* pairNode = (Node*)(uintptr_t)pair[1];
		uint32_t nameWord = 0;
		if (pairNode)
		{
			const uint32_t node44 = *(const uint32_t*)((const char*)pairNode + 0x44);
			Node* node44Ptr = (Node*)(uintptr_t)node44;
			if (node44Ptr)
			{
				const char* name = node44Ptr->GetName();
				nameWord = name ? PoolStrdup_488290(name) : 0;
				if (name && std::strlen(name) > 10 &&
				    std::strncmp(name, "actionsound", 11) == 0)
				{
					uint32_t setterPair[2] = {node44, 0};
					pairNode->CallPropertySetter(0x5BA, setterPair);
				}
			}
		}
		ReleaseStringWord_4778D0(nameWord);
		pair[0] = 1;
	}

	//  Purpose: pair-activate helper @0x631E90 (cdecl (thread,
	//  pair); pair[0] = node; called by Helper_7F2770 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA (the old dump only had a SecuROM slot thunk). When
	//  the node's 0x5BA word is nonzero it sends script -5 with
	//  that word to the Cache params+0x254 node's params+0x3C node
	//  (gating on a callstack ref). Then, when the node has
	//  "APBonus" (@0x9C04E0) and its 0x5BC word is positive, it
	//  fires TriggerGlobalScript 0x127 with that word on the Cache
	//  params+0x268 node's params+0x20 node. pair is not written.
	//  Null guards are port-side.
	static void VmPair_631E90(ScriptThread* thread, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[0];
		if (!node)
			return;

		if (PollWord_86A6A0(node, 0x5BA) != 0)
		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C);
			uint32_t args[1] = {PollWord_86A6A0(node, 0x5BA)};
			SendScript869E60(target, -5, args);
			if (thread && thread->HasCallStackRef())
				return;
		}

		int args[2] = {0, (int)"APBonus"};
		node->HasProperty(args);
		if (args[0] == 0)
			return;

		if ((int)PollWord_86A6A0(node, 0x5BC) <= 0)
			return;

		Node* target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
		uint32_t value = PollWord_86A6A0(node, 0x5BC);
		Trig86A340(target, 0x127, &value);
	}

	//  Purpose: pair helper @0x631F90 (cdecl (thread, pair);
	//  pair[0] = node; called by Helper_7F27F0 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA (the old dump only had a SecuROM slot thunk): sets
	//  0x5BE = 1 on the node, then, when its 0x5B5 word is 1,
	//  copies the parent's (node+0x40) 0x5BF word into 0x5B4.
	//  pair is not written. Null guards are port-side (native
	//  dereferences the parent unchecked; a missing parent leaves
	//  the copied value 0).
	static void VmPair_631F90(ScriptThread*, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[0];
		if (!node)
			return;

		uint32_t one = 1;
		node->CallPropertySetter(0x5BE, &one);
		if (PollWord_86A6A0(node, 0x5B5) != 1)
			return;

		uint32_t word = 0;
		Node* parent = node->m_Parent;
		if (parent)
			word = PollWord_86A6A0(parent, 0x5BF);
		node->CallPropertySetter(0x5B4, &word);
	}

	//  Purpose: vignette pair-resolve helper @0x7F2640 (cdecl
	//  (thread, &out)): probes this node under
	//  CommonTriggerScriptNode through VmPair_631940 (above,
	//  pair {0, node}); zero pair[0] writes *out = 0. Otherwise
	//  Helper_632060 runs (always pair[0] = 1) and writes
	//  *out = 1. Native leaves pair[0] uninitialized before the
	//  call; the port starts it at 0.
	static void Helper_7F2640(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631940(thread, pair);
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

	//  Purpose: vignette mode trigger helper @0x7F26C0 (cdecl
	//  (thread, 0); called by Helper_7F2770): switches on
	//  params+0x04. Mode 0x65 polls property 5 (@0x869E80) on
	//  the CacheScriptNode params+0x264 node's params+0x10
	//  object and triggers global script 0x22F on the poll
	//  result word (null args). Mode 0x64 polls property 5 on
	//  the same object and triggers 0x22E on the result word
	//  with {float params+0x0C, 0, 0}: the native argument buffer
	//  starts at the stack slot holding the timer, and its later
	//  slots alias the return address/thread argument, so only
	//  the first word is meaningful (the 0x22E state reads
	//  args[0]; zero-initialized reconstruction of the rest).
	//  Other modes return.
	static void Helper_7F26C0(ScriptThread* thread)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const obj = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
		if (params[0x04 / sizeof(uint32_t)] == 0x64)
		{
			uint32_t poll5 = 0;
			PollWord_869E80(obj, 5, poll5);
			int buf[3] = {0, 0, 0};
			*(float*)&buf[0] = *reinterpret_cast<const float*>(&params[0x0C / sizeof(uint32_t)]);
			Trig86A340((Node*)(uintptr_t)poll5, 0x22E, buf);
		}
		else if (params[0x04 / sizeof(uint32_t)] == 0x65)
		{
			uint32_t poll5 = 0;
			PollWord_869E80(obj, 5, poll5);
			Trig86A340((Node*)(uintptr_t)poll5, 0x22F, nullptr);
		}
	}

	//  Purpose: vignette settle helper @0x7F2770 (cdecl
	//  (thread, 0); called by State_7F2B30 and Helper_7F27F0):
	//  runs Helper_7F26C0; a saved callstack ref returns. Runs
	//  the VmPair_631E90 pair helper under CommonTriggerScriptNode
	//  (pair {node, 0}, its pair[0] is the node); a
	//  saved callstack ref returns. Polls script-entity
	//  property 0x5B9 (@0x86A6A0) on the node+0x40 object: zero
	//  returns; nonzero journals 0xA and zeroes params+0x2C.
	static void Helper_7F2770(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		Helper_7F26C0(thread);
		if (thread->HasCallStackRef())
			return;
		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631E90(thread, pair);
		if (thread->HasCallStackRef())
			return;
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		uint32_t out5B9 = 0;
		if (node40)
			node40->GetScriptEntityPropertyValue(0x5B9, (uint8_t*)&out5B9);
		if (out5B9 == 0)
			return;
		node->_86B4B0(0xA);
		node->m_Parameters[0x2C / sizeof(uint32_t)] = 0;
	}

	//  Purpose: vignette timer helper @0x7F27F0 (cdecl (thread,
	//  0); called by State_7F2910): runs the VmPair_631F90 pair
	//  helper under CommonTriggerScriptNode (pair {node, 0}, its
	//  pair[0] is the node); a saved callstack ref
	//  returns. params+0x18 float timer > 0 sends script -6
	//  (@0x869E60) to the CacheScriptNode params+0x254 node's
	//  params+0x50 object with {this node, 0x13, timer};
	//  otherwise runs Helper_7F2770 under this node.
	static void Helper_7F27F0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631F90(thread, pair);
		if (thread->HasCallStackRef())
			return;
		uint32_t* const params = node->m_Parameters;
		const float timer = *reinterpret_cast<const float*>(&params[0x18 / sizeof(uint32_t)]);
		if (timer > 0.0f)
		{
			int buf[3] = { (int)(uintptr_t)node, 0x13, 0 };
			*(float*)&buf[2] = timer;
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50),
			                 -6, buf);
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_7F2770(thread);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Vignette", "Node", false, false);

		//  *(inst+0x60) = 0x7F2890 (native ctor).
		inst->SetField60(&Handler_7F2890);

		inst->AddMember(0x5b7, (char*)"100", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x87a, nullptr, 0);
		inst->AddMember(0x5b5, (char*)"0", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);

		inst->AddMethod(0x13b, &Handler_7F2890, &State_7F2950);
		inst->AddMethod(0x13c, &Handler_7F2890, &State_7F2A10);
		inst->AddMethod(0x1a0, &Handler_7F2890, &State_7F2B30);
		inst->AddMethod(0x1d7, &Handler_7F2890, &State_7F2AF0);
		inst->AddMethod(0x1e7, &Handler_7F2890, &State_7F2940);
		inst->AddMethod(0x1fb, &Handler_7F2890, &State_7F2910);

		inst->AddLocal(&Handler_7F2890, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Vignette::Create();
