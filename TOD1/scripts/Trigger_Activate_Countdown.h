class Trigger_Activate_Countdown : public Scriptbaked
{
public:
	//  Purpose: node word at a byte offset in a node's parameter
	//  block as a Node* (params walks). Null guards are port-side
	//  (native dereferences unchecked); Area_Damage precedent.
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (camera_system SendScript).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (camera_system PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll one entity property word (@0x86A6A0
	//  GetScriptEntityPropertyValue) into out (zeroed first).
	//  Null guards are port-side (native dereferences unchecked).
	static void PollWord_86A6A0(Node* node, int propertyId, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}

	//  Purpose: add one script property (@0x869EA0
	//  AddScriptProperty) storing one word on the target node.
	//  Null guards are port-side (camera_basic_ai AddProp869EA0).
	static void AddProp_869EA0(Node* node, int propertyIndex, uint32_t value)
	{
		if (node && node->m_ScriptEntity)
			node->AddScriptProperty(propertyIndex, &value);
	}

	//  Purpose: model the native tSTRING PerformOperation(1)
	//  used by @0x631940: true when the string word is empty.
	//  Op 1 calls AreEqual(params[1], params[2]) and stores the bool
	//  result (1 = equal); the empty-string constant is @0x9B3356.
	//  The repo StringType has no PerformOperation override, so this
	//  is modelled directly (Trigger_Activate_Prop
	//  StringIsEmpty_631940 precedent). A null word counts as empty
	//  (port-side guard; native dereferences it).
	static bool StringIsEmpty_631940(const uint32_t word)
	{
		const char* text = (const char*)(uintptr_t)word;
		return !text || text[0] == '\0';
	}

	//  Purpose: run one operation of GlobalScriptsArray[65]
	//  (list(entity), @0xA3B8A8) through the DataType virtual so the
	//  port's ListType implementation owns the params layout
	//  (Trigger_Activate_Prop ListOp_Entity precedent).
	static void ListOp_Entity(const int operationId, uint32_t* params)
	{
		if (GlobalScriptsArray[65])
			((DataType*)GlobalScriptsArray[65])->PerformOperation(operationId, params);
	}

	//  Purpose: pair resolve @0x631940 (cdecl (thread, pair);
	//  pair[1] = node): GOG has the real body in place at the VA,
	//  so this is a full port (Trigger_Activate_Prop VmPair_631940
	//  precedent, re-verified @0x631940):
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5, re-polled before every
	//     comparison as native: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the
	//     name resolve below; any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string. An
	//     EMPTY name also needs 0x5B7 == 0xB, otherwise pair[0] = 0
	//     (native: `je find` on the op1 result, i.e. find when the
	//     name is non-empty, @0x631A84). Then finds that name below
	//     the base node (the parent for case 5, the
	//     CurrentScriptNode's scene for case 3), stores the result
	//     into 0x5B4 and gates on a saved callstack ref. 0x5B4
	//     nonzero, or 0x5B7 in {0xB, 0xE}, continues to the tail;
	//     otherwise pair[0] = 0;
	//   - tail: when the node has "ActionList" (@0x9C04D4,
	//     @0x86A0E0), clears the 0x5B8 list (ListType op 3), walks
	//     the children that have the Cache params+0xD4 property
	//     (@0x86A130) and pushes those whose property word is 0 or 2
	//     into the 0x5B8 list (ListType op 9); then, when the parent
	//     has "Reactivate" (@0x9C04C8), copies the parent's 0x5B9
	//     word into the node's 0x5B9.
	//  pair[0] is written as ebx or 0 and left untouched on the
	//  callstack-ref returns. ebx is 1 on every reachable write
	//  (@0x631CED restores it), the 0xB flag only distinguishing the
	//  case-3/5 name gate. Null guards are port-side.
	static void VmPair_631940(ScriptThread* thread, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[1];
		if (!node || !node->m_Parameters)
			return;

		auto poll = [&](Node* target, int propertyId) -> uint32_t
		{
			uint32_t value = 0;
			PollWord_86A6A0(target, propertyId, value);
			return value;
		};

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
			uint32_t word = poll(node, 0x5B6);
			node->_86BB80(0x5B6, &word);
			ebx = 0xB;
			if (StringIsEmpty_631940(word) && poll(node, 0x5B7) != ebx)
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
			if (poll(node, 0x5B4) != 0)
				return 2;
			const uint32_t v7a = poll(node, 0x5B7);
			const uint32_t v7b = poll(node, 0x5B7);
			return (v7a == 0xB || v7b == 0xE) ? 2 : 1;
		};

		int code = -1;
		if (poll(node, 0x5B5) == 0)
		{
			Node* common = CommonScriptNode;
			uint32_t word = (common && common->m_Parameters)
				? common->m_Parameters[0x84 / sizeof(uint32_t)] : 0;
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
		}
		else if (poll(node, 0x5B5) == 1)
		{
			zero = 0;
			node->CallPropertySetter(0x5B4, &zero);
			tail = true;
		}
		else if (poll(node, 0x5B5) == 2)
		{
			Node* parent = node->m_Parent;
			uint32_t word = (uint32_t)(uintptr_t)(parent ? parent->m_Parent : nullptr);
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
		}
		else if (poll(node, 0x5B5) == 4)
		{
			Node* parent = node->m_Parent;
			parent = parent ? parent->m_Parent : nullptr;
			uint32_t word = (uint32_t)(uintptr_t)(parent ? parent->m_Parent : nullptr);
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
		}
		else if (poll(node, 0x5B5) == 3)
			code = doPropCase(true);
		else if (poll(node, 0x5B5) == 5)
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
		int args[2] = {0, (int)(uintptr_t)"ActionList"};
		node->HasProperty(args);
		if (args[0] != 0)
		{
			uint32_t list = poll(node, 0x5B8);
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

				uint32_t itemList = poll(node, 0x5B8);
				node->_86BB80(0x5B8, &itemList);
				uint32_t pushParams[2] = {(uint32_t)(uintptr_t)child, itemList};
				ListOp_Entity(9, pushParams);
			}

			Node* parent = node->m_Parent;
			int reactArgs[2] = {0, (int)(uintptr_t)"Reactivate"};
			if (parent)
				parent->HasProperty(reactArgs);
			if (reactArgs[0] != 0)
			{
				const uint32_t value = poll(parent, 0x5B9);
				node->CallPropertySetter(0x5B9, &value);
			}
		}

		pair[0] = ebx;
	}

	//  Purpose: plaintext pair helper @0x632060 (cdecl (thread,
	//  pair); pair[1] = node): always writes pair[0] = 1 at the
	//  common exit. When the node's first child exists, its name gates
	//  on length (> 10, the tSTRING op8/op7 result slot), the first 11
	//  chars (tSTRING op10 substr) are compared against
	//  "actionsound" (@0x9C04E8, tSTRING op1), and an equal prefix
	//  fires CallPropertySetter(0x5BA, &firstChild) on the node
	//  (@0x86A6C0). The repo StringType has no PerformOperation
	//  override, so the ops are modelled directly
	//  (Trigger_Activate_Prop Helper_632060 precedent; native body
	//  re-checked @0x632060). Null guards are port-side (native
	//  dereferences unchecked).
	static void Helper_632060(ScriptThread*, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[1];
		Node* firstChild = node ? node->m_FirstChild : nullptr;
		if (firstChild)
		{
			const char* name = firstChild->GetName();
			if (name && std::strlen(name) > 10 &&
			    std::strncmp(name, "actionsound", 11) == 0)
			{
				uint32_t word = (uint32_t)(uintptr_t)firstChild;
				node->CallPropertySetter(0x5BA, &word);
			}
		}
		pair[0] = 1;
	}

	//  Purpose: probe helper @0x7DFB20 (cdecl (thread, out)): GOG
	//  has the real body in place at the VA (the old dump only had
	//  a SecuROM slot thunk). Saves CurrentScriptNode ([0xA3B75C]),
	//  points CurrentScriptNode at CommonTriggerScriptNode
	//  ([0xA3B598]) and runs VmPair_631940 on pair {unset,
	//  savedNode}; a zero pair[0] writes *out = 0. Otherwise it
	//  re-runs Helper_632060 on the same pair under
	//  CommonTriggerScriptNode and writes *out = (pair[0] != 0).
	//  pair[0] starts zeroed here (port-side; native leaves it
	//  uninitialized before the first call and VmPair_631940 can
	//  return without writing it). Invoked by State_7DFDD0 /
	//  State_7DFF70 with (thread, &out); callers test/store out.
	static void VmCall_7DFB20(ScriptThread* thread, int* out)
	{
		if (!thread || !out)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631940(thread, pair);
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}
		pair[1] = (uint32_t)(uintptr_t)node;
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Helper_632060(thread, pair);
		*out = pair[0] != 0 ? 1 : 0;
	}

	//  Purpose: pair-activate helper @0x631E90 (cdecl (thread,
	//  pair); pair[0] = node): GOG has the real body in place at
	//  the VA. Invoked by Handler_7E0510 state 15 under
	//  CommonTriggerScriptNode. When the node's 0x5BA word is
	//  nonzero it sends script -5 with that word to the Cache
	//  params+0x254 node's params+0x3C node (gating on a callstack
	//  ref). Then, when the node has "APBonus" (@0x9C04E0,
	//  @0x86A0E0) and its 0x5BC word is positive, it fires
	//  TriggerGlobalScript 0x127 with that word (@0x86A340) on the
	//  Cache params+0x268 node's params+0x20 node. pair is not
	//  written. Null guards are port-side (Trigger_Activate_Prop
	//  VmPair_631E90 precedent, re-verified @0x631E90).
	static void VmCall_631E90(ScriptThread* thread, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[0];
		if (!node)
			return;

		uint32_t prop5BA = 0;
		PollWord_86A6A0(node, 0x5BA, prop5BA);
		if (prop5BA != 0)
		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C);
			uint32_t args[1] = {prop5BA};
			SendScript(target, -5, args);
			if (thread && thread->HasCallStackRef())
				return;
		}

		int args[2] = {0, (int)(uintptr_t)"APBonus"};
		node->HasProperty(args);
		if (args[0] == 0)
			return;

		uint32_t value = 0;
		PollWord_86A6A0(node, 0x5BC, value);
		if ((int32_t)value <= 0)
			return;

		Node* target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
		PollWord_86A6A0(node, 0x5BC, value);
		if (target)
			target->TriggerGlobalScript(0x127, &value);
	}

	//  Purpose: native @0x62E110 helper ((thread, targetSlot)):
	//  unless CommonScriptNode params+0x88 is set, clear the
	//  target's Disable bit via SetFlags(flags & 0xFFE)
	//  (pallet Helper_62E110 precedent; native body @0x62E115).
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || !CommonScriptNode->m_Parameters ||
		    CommonScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: release one owned string word (@0x4778D0
	//  ReleaseMemory, via the @0x4014B0 wrapper at the native
	//  call site); port strings are new char[] allocations
	//  (master_mission_ctrl ReleaseStringWord precedent).
	static void ReleaseStringWord(uint32_t word)
	{
		if (word)
			delete[] (char*)(uintptr_t)word;
	}

	//  Purpose: format countdown seconds for the text box.
	//  Documented structural skeleton of helper @0x7DFBB0
	//  (cdecl (thread, buf); buf[0] = owned string word out,
	//  buf[1] = float seconds in): the native body assembles
	//  the text through the DataType string machinery ("%i"
	//  zero-padded integer part for totals < 10, ":" join,
	//  "%.2n" fraction part, '-' concat @0x488290) and frees
	//  the old *buf word via ReleaseMemory (@0x4778D0) before
	//  storing the new allocation. This skeleton keeps the
	//  owned-string contract (old word released, new char[]
	//  stored) with an snprintf("%.2f") approximation of the
	//  assembled text; exact native text layout remains a
	//  documented deviation pending a runtime capture.
	static void Helper_7DFBB0(ScriptThread*, uint32_t* bufWords)
	{
		if (!bufWords)
			return;
		const float seconds = *(const float*)&bufWords[1];
		char tmp[32];
		std::snprintf(tmp, sizeof(tmp), "%.2f", (double)seconds);
		ReleaseStringWord(bufWords[0]);
		char* copy = new char[std::strlen(tmp) + 1];
		std::strcpy(copy, tmp);
		bufWords[0] = (uint32_t)(uintptr_t)copy;
	}

	//  Purpose: raw list(entity) reads for the params+0x48 list
	//  in Helper_7E0240 (Area_Damage EntityList precedent):
	//  count = [storage+8] / elemSizeDwords (Global65 type
	//  +0x24), buffer = [[storage+4]+4]. Null/empty storage
	//  reads as count 0.
	static int EntityListCount(uint32_t storageWord)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[65];
		const int elemSize = type ? *(const int*)((const char*)type + 0x24) : 0;
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0)
			return 0;
		const auto* list = (const std::vector<char>*)(uintptr_t)storageWord;
		return (int)(list->size() / ((size_t)elemSize * 4));
	}

	static uint32_t EntityListElemWord(uint32_t storageWord, int index)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[65];
		const int elemSize = type ? *(const int*)((const char*)type + 0x24) : 0;
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0 || index < 0)
			return 0;
		auto* list = (std::vector<char>*)(uintptr_t)storageWord;
		const size_t stride = (size_t)elemSize * 4;
		if (((size_t)index + 1) * stride > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * stride);
	}

	//  Purpose: countdown-mode dispatch helper @0x7E0240
	//  (cdecl (thread, 0); called by Handler_7E0510 at its
	//  @0x7E0C33 fallthrough under this node): dispatches on
	//  params+0x08. Mode 0x19: polls Cache params+0x264 ->
	//  params+0x20 node property 2 twice, zero bails, then
	//  TriggerGlobalScript 0x288 (args null) on the result.
	//  Mode 0x18: same double poll of property 2, then
	//  TriggerGlobalScript 0x287 with the params+0x1C float
	//  word on the result. Mode 0x17: polls property 0 on the
	//  chain node, TriggerGlobalScript 0x286 there, gates on
	//  thread+0x3C, AddScriptProperty(parent, 2, 0) on the
	//  result's parent, polls properties 0x5BF/0x7FD on this
	//  node's parent, TriggerGlobalScript 0x19F (args =
	//  {0x7FD word}) on the params+0x34 node, gates again,
	//  re-polls storing 0x5BF -> params+0x50 (journal
	//  _86B4B0(0x12)) and 0x7FD -> params+0x54 (journal
	//  _86B4B0(0x13)), journals _86B4B0(0x10), sweeps the
	//  params+0x48 list(entity) firing TriggerGlobalScript
	//  0x1FB (args null, journal 0x10 per step, thread+0x3C
	//  gate exits the helper), then TriggerGlobalScript
	//  0x216 (args {node, 5}) on the params+0x34 node. Other
	//  modes return. No DecreaseStateMessageCount (helper).
	//  Null guards are port-side.
	static void Helper_7E0240(ScriptThread* thread, int)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;
		auto chainNode = [&]() -> Node*
		{
			return ParamNode(ParamNode(CacheScriptNode, 0x264), 0x20);
		};

		const int mode = (int)params[0x08 / sizeof(uint32_t)];
		uint32_t out = 0;
		uint32_t out2 = 0;

		if (mode == 0x19)
		{
			PollWord_869E80(chainNode(), 2, out);
			if (out == 0)
				return;
			PollWord_869E80(chainNode(), 2, out2);
			Node* result = (Node*)(uintptr_t)out2;
			if (result)
				result->TriggerGlobalScript(0x288, nullptr);
			return;
		}
		if (mode == 0x18)
		{
			PollWord_869E80(chainNode(), 2, out);
			if (out == 0)
				return;
			PollWord_869E80(chainNode(), 2, out2);
			uint32_t argWord = params[0x1C / sizeof(uint32_t)];
			Node* result = (Node*)(uintptr_t)out2;
			if (result)
				result->TriggerGlobalScript(0x287, &argWord);
			return;
		}
		if (mode != 0x17)
			return;

		PollWord_869E80(chainNode(), 0, out);
		{
			Node* result = (Node*)(uintptr_t)out;
			if (result)
				result->TriggerGlobalScript(0x286, nullptr);
		}
		if (thread->HasCallStackRef())
			return;

		PollWord_869E80(chainNode(), 0, out);
		Node* outNode = (Node*)(uintptr_t)out;
		Node* outParent = outNode ? outNode->m_Parent : nullptr;
		AddProp_869EA0(outParent, 2, 0);

		Node* nodeParent = node->m_Parent;
		uint32_t prop5BF = 0;
		uint32_t prop7FD = 0;
		PollWord_86A6A0(nodeParent, 0x5BF, prop5BF);
		PollWord_86A6A0(nodeParent, 0x7FD, prop7FD);
		{
			Node* target = ParamNode(node, 0x34);
			uint32_t argWord = prop7FD;
			if (target)
				target->TriggerGlobalScript(0x19F, &argWord);
		}
		if (thread->HasCallStackRef())
			return;

		PollWord_86A6A0(nodeParent, 0x5BF, prop5BF);
		node->_86B4B0(0x12);
		params[0x50 / sizeof(uint32_t)] = prop5BF;
		PollWord_86A6A0(nodeParent, 0x7FD, prop7FD);
		node->_86B4B0(0x13);
		params[0x54 / sizeof(uint32_t)] = prop7FD;

		node->_86B4B0(0x10);
		int index = 0;
		if (EntityListCount(params[0x48 / sizeof(uint32_t)]) > 0)
		{
			for (;;)
			{
				const uint32_t storage = params[0x48 / sizeof(uint32_t)];
				node->_86B4B0(0x10);
				Node* element = (Node*)(uintptr_t)EntityListElemWord(storage, index);
				if (element)
					element->TriggerGlobalScript(0x1FB, nullptr);
				if (thread->HasCallStackRef())
					return;
				++index;
				node->_86B4B0(0x10);
				if (index > EntityListCount(params[0x48 / sizeof(uint32_t)]) - 1)
					break;
			}
		}

		{
			Node* target = ParamNode(node, 0x34);
			uint32_t buf[2] = {(uint32_t)(uintptr_t)node, 5};
			if (target)
				target->TriggerGlobalScript(0x216, buf);
		}
	}

	//  Purpose: park thread handler @0x7DFD40 (field_60; thread
	//  handler for methods 0x13B/0x13C/0x144/0x1A0/0x1D7/0x1E7/
	//  0x1FB/0x287/0x288): AdjustStackSize(1) on state 0,
	//  states 1/2 gate pop(2) with a one-slot decrement on the
	//  pop paths, then the park epilogue (state 1, Sleeping
	//  set / SleepRealTime clear, GetSceneTime, deadline -1);
	//  default pops (objdump shape identical to Combo
	//  Handler_7DF670).
	static void Handler_7DFD40(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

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

	//  Purpose: countdown timer thread handler @0x7E0510
	//  (thread handler for methods 0x289/0x28A; locals slot 0
	//  tNUMBER, slot 1 tTRUTH, slots 2/3 tINTEGER): jump-table
	//  dispatch on states 0..16 (@0x7E0E68, objdump) sharing
	//  native fallthrough blocks. State 0 AdjustStackSize(4),
	//  zeroes slot 1, and when params+0x2C > 0 sends -6
	//  {node, 0x13, params+0x2C} to the Cache params+0x254 ->
	//  params+0x50 node, then gate pop(1) into the state=2
	//  SetSleepTime(-1, false) epilogue. States 2/3 gate
	//  pop(3) into the shared body: journal 6, params+0x20 =
	//  params+0x1C * 0.66 ([0x9BF294]); params+0x1C <= 0 goes
	//  to the Helper_7E0240 fallthrough, else journal 4,
	//  params+0x18 = params+0x1C, slot 0 = params+0x1C -
	//  params+0x20 (journal 7), params+0x24 = params+0x1C -
	//  slot 0. Mode params+0x08 == 0x17 takes the chain branch
	//  (AddProp(chain, 2, node), Helper_62E110 on the chain
	//  property-0/1 results under CommonScriptNode, gates
	//  pop(4)/pop(5), CallPropertySetter 0x28 = 1.0 on the
	//  property-0/1 results) into the states 10/11 body;
	//  other modes go to the mode-0x19 segment. States 6/7
	//  gate pop(7), then the slot-1 framewait-6 exit or the
	//  text-format segment (Helper_7DFBB0 skeleton above,
	//  TextBox SetText, ReleaseMemory) when the chain
	//  property-0 result's parent property 2 equals this
	//  node, else the timer segment. State 8 gates pop(8),
	//  mirrors chain property-1 text onto property-0 text
	//  (GetText/SetText) and sets the text color from the
	//  params+0x18/0x20/0x24/0x1C ratios (0.8/0.2 literals,
	//  slot 0 divisor). The timer segment journals 4 after
	//  decrementing params+0x18 by Scene::TimePassed
	//  (@0xA3DCC4), sends -19 {0x7E, -1.0} to the Cache
	//  params+0x254 -> params+0x3C node while 0 < params+
	//  0x18 < 30 ([0x9B744C]) and the truncated second
	//  changed, gates pop(9), and frame-waits at state 10.
	//  States 10/11 gate pop(11): params+0x18 > 0 re-enters
	//  the states 6/7 body, else the params+0x40/0x5B9 clear
	//  + TriggerGlobalScript 0x286 fallthrough through gates
	//  pop(12) (AddProp(parent, 2, 0), journal 4, params+0x18
	//  = 0, StoreMethodInformation @0x48CDF0 pairing this
	//  handler to null) and pop(13) into the mode-0x19
	//  segment / Helper_7E0240 fallthrough. State 14 gates
	//  pop(14) into the same AddProp/journal/zero segment.
	//  State 15 gates pop(15) into the VmCall_631E90 pair
	//  helper under CommonTriggerScriptNode; state 16
	//  gates pop(16) into the parent property-0x5B9 clear
	//  (journal 0xE) and the pop tail. Pop tail decrements
	//  the stack size by 4 (addw -4 @0x7E0CC2) and pops the
	//  callstack; default (>16) pops the same way.
	//  Gates are pop(i) per entry state with -1 -> pop tail
	//  and 1 -> plain return. Null guards are port-side.
	static void Handler_7E0510(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *(float*)&params[byteOffset / sizeof(uint32_t)];
		};
		auto popTail = [&]()
		{
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gatePass = [&](int gateIndex) -> bool
		{
			if (!thread->HasCallStackRef())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			if (result == 1)
				return false;
			return true;
		};
		auto chainNode = [&]() -> Node*
		{
			return ParamNode(ParamNode(CacheScriptNode, 0x264), 0x20);
		};
		auto frameWait = [&]()
		{
			thread->SetFrameWait(thread->IsSceneTimeSynced()
				? Scene::TotalFrames + 1
				: Scene::NewFrameNumber + 1);
		};

		uint32_t outWord = 0;
		uint32_t outWord2 = 0;
		Node* resultNode = nullptr;
		Node* parentNode = nullptr;
		Node* textNode = nullptr;
		float colorFirst = 0.0f;
		float colorSecond = 0.0f;

		switch ((int)thread->GetCurrentStackElement()->m_Current)
		{
		case 0: goto L0;
		case 1: goto Lg1;
		case 2:
		case 3: goto Lg3;
		case 4: goto Lg4;
		case 5: goto Lg5;
		case 6:
		case 7: goto Lg7;
		case 8: goto Lg8;
		case 9: goto Lg9;
		case 10:
		case 11: goto Lg11;
		case 12: goto Lg12;
		case 13: goto Lg13;
		case 14: goto Lg14;
		case 15: goto Lg15;
		case 16: goto Lg16;
		default: goto LpopTail;
		}

	L0:
		thread->AdjustStackSize(4);
		thread->CurrentLocalSlot(1) = 0;
		if (paramF(0x2C) > 0.0f)
		{
			uint32_t buf[3] = {
				(uint32_t)(uintptr_t)node,
				0x13,
				params[0x2C / sizeof(uint32_t)],
			};
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			SendScript(target, -6, buf);
			goto Lg1;
		}
		goto LbodyA;

	Lg1:
		if (!gatePass(1))
			return;
		thread->GetCurrentStackElement()->m_Current = 2;
		thread->SetSleepTime(-1.0f, false);
		return;

	Lg3:
		if (!gatePass(3))
			return;

	LbodyA:
		node->_86B4B0(6);
		paramF(0x20) = paramF(0x1C) * 0.66f;
		if (paramF(0x1C) <= 0.0f)
			goto Lhelper;
		node->_86B4B0(4);
		params[0x18 / sizeof(uint32_t)] = params[0x1C / sizeof(uint32_t)];
		*(float*)&thread->CurrentLocalSlot(0) = paramF(0x1C) - paramF(0x20);
		node->_86B4B0(7);
		paramF(0x24) = paramF(0x1C) - *(const float*)&thread->CurrentLocalSlot(0);
		if ((int)params[0x08 / sizeof(uint32_t)] != 0x17)
			goto Lcmp19;
		AddProp_869EA0(chainNode(), 2, (uint32_t)(uintptr_t)node);
		PollWord_869E80(chainNode(), 0, outWord);
		{
			int slotWord = (int)outWord;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slotWord);
		}
		goto Lg4;

	Lg4:
		if (!gatePass(4))
			return;
		PollWord_869E80(chainNode(), 1, outWord);
		{
			int slotWord = (int)outWord;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slotWord);
		}

	Lg5:
		if (!gatePass(5))
			return;
		PollWord_869E80(chainNode(), 0, outWord);
		resultNode = (Node*)(uintptr_t)outWord;
		if (resultNode)
		{
			float one = 1.0f;
			resultNode->CallPropertySetter(0x28, &one);
		}
		PollWord_869E80(chainNode(), 1, outWord);
		resultNode = (Node*)(uintptr_t)outWord;
		if (resultNode)
		{
			float one = 1.0f;
			resultNode->CallPropertySetter(0x28, &one);
		}
		goto Lbody10_11;

	Lg7:
		if (!gatePass(7))
			return;

	Lbody6_7:
		if (thread->CurrentLocalSlot(1) != 0)
			goto Lframe6;
		PollWord_869E80(chainNode(), 0, outWord);
		resultNode = (Node*)(uintptr_t)outWord;
		parentNode = resultNode ? resultNode->m_Parent : nullptr;
		PollWord_869E80(parentNode, 2, outWord2);
		if (outWord2 != (uint32_t)(uintptr_t)node)
			goto Ltimer;
		PollWord_869E80(chainNode(), 0, outWord);
		resultNode = (Node*)(uintptr_t)outWord;
		{
			uint32_t fmtBuf[2] = {0, params[0x18 / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = node;
			Helper_7DFBB0(thread, fmtBuf);
			if (resultNode)
				((TextBox*)resultNode)->SetText((const char*)(uintptr_t)fmtBuf[0]);
			ReleaseStringWord(fmtBuf[0]);
		}

	Lg8:
		if (!gatePass(8))
			return;
		PollWord_869E80(chainNode(), 1, outWord);
		textNode = (Node*)(uintptr_t)outWord;
		PollWord_869E80(chainNode(), 0, outWord2);
		{
			Node* srcNode = (Node*)(uintptr_t)outWord2;
			const char* txt = srcNode ? ((TextBox*)srcNode)->GetText() : "";
			if (textNode)
				((TextBox*)textNode)->SetText(txt);
		}
		if (paramF(0x18) < paramF(0x20))
			goto LcolorAlt;
		PollWord_869E80(chainNode(), 0, outWord);
		colorFirst = (paramF(0x1C) - paramF(0x18)) /
			*(const float*)&thread->CurrentLocalSlot(0) * 0.8f;
		colorSecond = 0.8f;
		goto Lcolor;

	LcolorAlt:
		PollWord_869E80(chainNode(), 0, outWord);
		colorFirst = 0.8f;
		colorSecond = (paramF(0x18) / paramF(0x24)) * 0.8f;

	Lcolor:
		{
			ColorRGB color(colorFirst, colorSecond, 0.2f, 0.0f);
			if (textNode)
				((TextBox*)textNode)->SetTextColor(color);
		}

	Ltimer:
		thread->CurrentLocalSlot(2) = (int)paramF(0x18);
		node->_86B4B0(4);
		paramF(0x18) = paramF(0x18) - Scene::TimePassed;
		thread->CurrentLocalSlot(3) = (int)paramF(0x18);
		if (thread->CurrentLocalSlot(2) - thread->CurrentLocalSlot(3) <= 0)
			goto Lframe10;
		if (30.0f <= paramF(0x18))
			goto Lframe10;
		{
			float minusOne = -1.0f;
			uint32_t buf[2] = {0x7E, *(const uint32_t*)&minusOne};
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C);
			SendScript(target, -19, buf);
		}

	Lg9:
		if (!gatePass(9))
			return;

	Lframe10:
		thread->GetCurrentStackElement()->m_Current = 10;
		frameWait();
		return;

	Lg11:
		if (!gatePass(11))
			return;

	Lbody10_11:
		if (paramF(0x18) > 0.0f)
			goto Lbody6_7;
		if (params[0x40 / sizeof(uint32_t)] == 0)
			goto Lcmp19;
		PollWord_86A6A0(node->m_Parent, 0x5B9, outWord);
		if (outWord != 0)
		{
			node->_86B4B0(0xE);
			params[0x40 / sizeof(uint32_t)] = 0;
		}
		PollWord_869E80(chainNode(), 0, outWord);
		resultNode = (Node*)(uintptr_t)outWord;
		if (resultNode)
			resultNode->TriggerGlobalScript(0x286, nullptr);

	Lg12:
		if (!gatePass(12))
			return;
		PollWord_869E80(chainNode(), 0, outWord);
		resultNode = (Node*)(uintptr_t)outWord;
		parentNode = resultNode ? resultNode->m_Parent : nullptr;
		AddProp_869EA0(parentNode, 2, 0);
		node->_86B4B0(4);
		paramF(0x18) = 0.0f;
		thread->StoreMethodInformation(&Handler_7E0510, -1, nullptr, node, nullptr);

	Lg13:
		if (!gatePass(13))
			return;

	Lcmp19:
		if ((int)params[0x08 / sizeof(uint32_t)] != 0x19)
			goto Lhelper;
		PollWord_869E80(chainNode(), 0, outWord);
		resultNode = (Node*)(uintptr_t)outWord;
		parentNode = resultNode ? resultNode->m_Parent : nullptr;
		PollWord_869E80(parentNode, 2, outWord2);
		if (outWord2 != (uint32_t)(uintptr_t)node)
			goto Lhelper;
		PollWord_869E80(chainNode(), 0, outWord);
		resultNode = (Node*)(uintptr_t)outWord;
		if (resultNode)
			resultNode->TriggerGlobalScript(0x286, nullptr);

	Lg14:
		if (!gatePass(14))
			return;
		PollWord_869E80(chainNode(), 0, outWord);
		resultNode = (Node*)(uintptr_t)outWord;
		parentNode = resultNode ? resultNode->m_Parent : nullptr;
		AddProp_869EA0(parentNode, 2, 0);
		node->_86B4B0(4);
		paramF(0x18) = 0.0f;

	Lhelper:
		ScriptThread::CurrentScriptNode = node;
		Helper_7E0240(thread, 0);

	Lg15:
		if (!gatePass(15))
			return;
		{
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			VmCall_631E90(thread, pair);
		}

	Lg16:
		if (!gatePass(16))
			return;
		PollWord_86A6A0(node->m_Parent, 0x5B9, outWord);
		if (outWord == 0)
			goto LpopTail;
		node->_86B4B0(0xE);
		params[0x40 / sizeof(uint32_t)] = 0;

	LpopTail:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
		return;

	Lframe6:
		thread->GetCurrentStackElement()->m_Current = 6;
		frameWait();
		return;
	}

	//  Purpose: paired state for method 0x1E7 (@0x7DFDC0,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7DFDC0(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7DFDD0,
	//  objdump): probes through VmCall_7DFB20 (above);
	//  a nonzero probe ends the state. Otherwise journals
	//  _86B4B0(0xB) clearing params+0x34, then zeroes local
	//  slot 0 unless the Cache params+0x254 node's
	//  params+0x90 word is zero AND this node IsDisabled
	//  (@0x88C8D0) reports true, and journals _86B4B0(0xF)
	//  clearing params+0x44. Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7DFDD0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		int probeOut = 0;
		VmCall_7DFB20(thread, &probeOut);
		if (probeOut != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0xB);
		params[0x34 / sizeof(uint32_t)] = 0;

		Node* cache254 = ParamNode(CacheScriptNode, 0x254);
		const uint32_t chain90 = (cache254 && cache254->m_Parameters)
			? cache254->m_Parameters[0x90 / sizeof(uint32_t)]
			: 0;
		bool zeroSlot = true;
		if (chain90 == 0)
		{
			bool disabled = false;
			node->IsDisabled(&disabled);
			zeroSlot = !disabled;
		}
		if (zeroSlot)
			thread->CurrentLocalSlot(0) = 0;

		node->_86B4B0(0xF);
		params[0x44 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7DFE90,
	//  objdump): runs params+0x34/+0x38/+0x3C nodes through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode, journaling _86B4B0(0xB/0xC/0xD) on
	//  this node before each store-back and bailing to the
	//  DecreaseStateMessageCount tail on a saved callstack
	//  ref after the first two stores; a zero first result
	//  also journals _86B4B0(0xF) and clears params+0x44.
	//  Leaves CurrentScriptNode at CommonScriptNode (native).
	//  Null guards are port-side.
	static void State_7DFE90(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		auto clearPair = [&](int byteOffset) -> uint32_t
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair[2] = {0, params[byteOffset / sizeof(uint32_t)]};
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			return pair[0];
		};

		uint32_t result = clearPair(0x34);
		node->_86B4B0(0xB);
		params[0x34 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0xF);
			params[0x44 / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x38);
		node->_86B4B0(0xC);
		params[0x38 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x3C);
		node->_86B4B0(0xD);
		params[0x3C / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7DFF70,
	//  objdump): when params+0x44 is zero, probes through
	//  VmCall_7DFB20 (above), journals _86B4B0(0xF)
	//  and stores the probe word into params+0x44. Ends with
	//  a tail DecreaseStateMessageCount. Null guards are
	//  port-side.
	static void State_7DFF70(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x44 / sizeof(uint32_t)] == 0)
			{
				int probeOut = 0;
				VmCall_7DFB20(thread, &probeOut);
				node->_86B4B0(0xF);
				params[0x44 / sizeof(uint32_t)] = (uint32_t)probeOut;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x287 (@0x7DFFB0,
	//  objdump): journals _86B4B0(0x15), stores args[0] into
	//  params+0x5C, and when params+0x18 float is positive,
	//  journals _86B4B0(4) and adds the args[0] float into
	//  params+0x18. Ends with a tail
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7DFFB0(ScriptThread* thread, void* args)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			const uint32_t* data = (const uint32_t*)args;
			const uint32_t argWord = data ? data[0] : 0;
			const float argFloat = *(const float*)&argWord;

			node->_86B4B0(0x15);
			params[0x5C / sizeof(uint32_t)] = argWord;
			float& param18 = *(float*)&params[0x18 / sizeof(uint32_t)];
			if (param18 > 0.0f)
			{
				node->_86B4B0(4);
				param18 = param18 + argFloat;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x288 (@0x7E0000,
	//  objdump): when params+0x18 - params+0x5C floats is
	//  positive, journals _86B4B0(4), stores the difference
	//  into params+0x18, journals _86B4B0(4) again, zeroes
	//  params+0x18 (journal _86B4B0(0xE)) and sets
	//  params+0x40 = 1. Ends with a tail
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7E0000(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			float& param18 = *(float*)&params[0x18 / sizeof(uint32_t)];
			const float param5C = *(const float*)&params[0x5C / sizeof(uint32_t)];
			if (param18 - param5C > 0.0f)
			{
				node->_86B4B0(4);
				param18 = param18 - param5C;
				node->_86B4B0(4);
				param18 = 0.0f;
				node->_86B4B0(0xE);
				params[0x40 / sizeof(uint32_t)] = 1;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x7E0070,
	//  objdump): bails to DecreaseStateMessageCount unless
	//  params+0x08 == 0x17. Polls property 0 on the Cache
	//  params+0x264 -> params+0x20 node, then property 2 on
	//  that result's parent; bails unless that word equals
	//  this node. Then sets the chain result's text to
	//  "0.00" via TextBox::SetText (@0x8FD8F0, [0x9C9740]),
	//  journals _86B4B0(4) zeroing params+0x18, re-polls
	//  property 0 and TriggerGlobalScript 0x286 (args null)
	//  on the result, gates on thread+0x3C, re-polls
	//  property 0 and AddScriptProperty(parent, 2, 0) on its
	//  parent, and journals _86B4B0(4) zeroing params+0x18
	//  again. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences).
	static void State_7E0070(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			auto chainNode = [&]() -> Node*
			{
				return ParamNode(ParamNode(CacheScriptNode, 0x264), 0x20);
			};
			auto param18 = [&]() -> float&
			{
				return *(float*)&params[0x18 / sizeof(uint32_t)];
			};

			if ((int)params[0x08 / sizeof(uint32_t)] == 0x17)
			{
				uint32_t out = 0;
				uint32_t out2 = 0;
				PollWord_869E80(chainNode(), 0, out);
				Node* first = (Node*)(uintptr_t)out;
				Node* firstParent = first ? first->m_Parent : nullptr;
				PollWord_869E80(firstParent, 2, out2);
				if (out2 == (uint32_t)(uintptr_t)node)
				{
					PollWord_869E80(chainNode(), 0, out);
					Node* result = (Node*)(uintptr_t)out;
					if (result)
						((TextBox*)result)->SetText("0.00");
					node->_86B4B0(4);
					param18() = 0.0f;

					PollWord_869E80(chainNode(), 0, out);
					result = (Node*)(uintptr_t)out;
					if (result)
						result->TriggerGlobalScript(0x286, nullptr);
					if (!thread->HasCallStackRef())
					{
						PollWord_869E80(chainNode(), 0, out);
						Node* outNode = (Node*)(uintptr_t)out;
						Node* outParent = outNode ? outNode->m_Parent : nullptr;
						AddProp_869EA0(outParent, 2, 0);
						node->_86B4B0(4);
						param18() = 0.0f;
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E01C0,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node;
	//  when args[0] == 0x13 and not disabled, clears the
	//  Sleeping bit and sets the frame-wait deadline -1
	//  ([thread+0x34] &= ~bit24, [thread+0x30] = -1; port
	//  ClearSleepingAndFrameWait). Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7E01C0(ScriptThread* thread, void* args)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		const int* data = (const int*)args;
		if (data && data[0] == 0x13 && !disabled)
			thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x289 (@0x7E0200,
	//  objdump): sets local slot 1 (tTRUTH) of the thread
	//  handler @0x7E0510 to 1 ([[thread+8]+4][CurrentLocal
	//  Offset + 1]). Ends with a tail
	//  DecreaseStateMessageCount. Null guard is port-side.
	static void State_7E0200(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		thread->CurrentLocalSlot(1) = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x28A (@0x7E0220,
	//  objdump): sets local slot 1 (tTRUTH) of the thread
	//  handler @0x7E0510 to 0 ([[thread+8]+4][CurrentLocal
	//  Offset + 1]). Ends with a tail
	//  DecreaseStateMessageCount. Null guard is port-side.
	static void State_7E0220(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		thread->CurrentLocalSlot(1) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7E0EB0,
	//  objdump): when params+0x40 is zero and params+0x44 is
	//  set, installs the Handler_7DFD40 -> Handler_7E0510
	//  transition pair (@0x48CE10, field_4=0) with this node
	//  and GlobalScriptsArray[100] ([0xA3B934]). Ends with a
	//  tail DecreaseStateMessageCount. Null guards are
	//  port-side.
	static void State_7E0EB0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x40 / sizeof(uint32_t)] == 0 &&
			    params[0x44 / sizeof(uint32_t)] != 0)
			{
				thread->StoreMethodInformation(&Handler_7DFD40, 0, &Handler_7E0510,
				                               node, (Scriptbaked*)GlobalScriptsArray[100]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Countdown", "Node", false, true);

		//  *(inst+0x60) = @0x7DFD40 (objdump @0x7E0F3B).
		inst->SetField60(&Handler_7DFD40);

		inst->AddMember(0x5b7, (char*)"23", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"0", 0);
		inst->AddMember(0x5b6, (char*)"", 0);
		inst->AddMember(0x91a, nullptr, 0);
		inst->AddMember(0x91b, (char*)"10.000000", 0);
		inst->AddMember(0x91c, nullptr, 0);
		inst->AddMember(0x91d, nullptr, 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"1", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b8, nullptr, 0);
		inst->AddMember(0x5b9, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x7fd, nullptr, 0);
		inst->AddMember(0x8aa, nullptr, 0);
		inst->AddMember(0x8ab, nullptr, 0);

		//  Method registrations in Create @0x7E0EF0 (objdump):
		//  0x13B (@7DFD40/@7DFDD0), 0x13C (@7DFD40/@7DFE90),
		//  0x144 (@7DFD40/@7E0070), 0x1A0 (@7DFD40/@7E01C0),
		//  0x1D7 (@7DFD40/@7DFF70), 0x1E7 (@7DFD40/@7DFDC0),
		//  0x1FB (@7DFD40/@7E0EB0), 0x287 (@7DFD40/@7DFFB0),
		//  0x288 (@7DFD40/@7E0000), 0x289 (@7E0510/@7E0200),
		//  0x28A (@7E0510/@7E0220). All 11 method registrations
		//  are ported here.
		inst->AddMethod(0x13b, &Handler_7DFD40, &State_7DFDD0);
		inst->AddMethod(0x13c, &Handler_7DFD40, &State_7DFE90);
		inst->AddMethod(0x144, &Handler_7DFD40, &State_7E0070);
		inst->AddMethod(0x1a0, &Handler_7DFD40, &State_7E01C0);
		inst->AddMethod(0x1d7, &Handler_7DFD40, &State_7DFF70);
		inst->AddMethod(0x1e7, &Handler_7DFD40, &State_7DFDC0);
		inst->AddMethod(0x1fb, &Handler_7DFD40, &State_7E0EB0);
		inst->AddMethod(0x287, &Handler_7DFD40, &State_7DFFB0);
		inst->AddMethod(0x288, &Handler_7DFD40, &State_7E0000);
		inst->AddMethod(0x289, &Handler_7E0510, &State_7E0200);
		inst->AddMethod(0x28a, &Handler_7E0510, &State_7E0220);

		//  Local registrations in Create (objdump @0x7E119E):
		//  (@7DFD40, tINTEGER [0xA3CEB8]), (@7E0510, tNUMBER
		//  [0xA3CEC0]), (@7E0510, tTRUTH [0xA3CEC4]),
		//  (@7E0510, tINTEGER), (@7E0510, tINTEGER).
		inst->AddLocal(&Handler_7DFD40, tINTEGER);
		inst->AddLocal(&Handler_7E0510, tNUMBER);
		inst->AddLocal(&Handler_7E0510, tTRUTH);
		inst->AddLocal(&Handler_7E0510, tINTEGER);
		inst->AddLocal(&Handler_7E0510, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Countdown::Create();
