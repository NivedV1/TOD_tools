class Trigger_Activate_Color : public Scriptbaked
{
public:
	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (bird_root SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: pair-resolve helper @0x7DEC10 (cdecl (thread, out);
	//  called by State_7DF090 and State_7DF1C0). GOG has the real
	//  body in place at the VA (the old dump only had a SecuROM slot
	//  jump). Under CommonTriggerScriptNode it probes the current
	//  node through VmPair_631940 on a {0, node} pair; when pair[0]
	//  is nonzero the plaintext helper Helper_632060 runs on the same
	//  pair (again under CommonTriggerScriptNode). Finally
	//  *out = pair[0] != 0. CurrentScriptNode is left as
	//  CommonTriggerScriptNode (native never restores it). Null
	//  guards are port-side.
	static void Helper_7DEC10(ScriptThread* thread, uint32_t* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631940(thread, pair);
		if (pair[0] != 0)
		{
			pair[1] = (uint32_t)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			Helper_632060(thread, pair);
		}
		if (out)
			*out = (pair[0] != 0) ? 1 : 0;
	}

	//  Purpose: trigger-update helper @0x7DEEB0 (cdecl (thread,
	//  unused); called by Helper_7DEF30 on the <= 0.0 branch and by
	//  State_7DF200 when args[0] == 0x13 and the node is enabled).
	//  GOG has the real body in place at the VA. Runs
	//  Helper_7DEC90 (color-slot updates) and bails on a saved
	//  callstack ref; then probes the current node through
	//  VmPair_631E90 under CommonTriggerScriptNode and bails on a
	//  saved ref again; finally, when the node's parent 0x5B9 word is
	//  nonzero, journals _86B4B0(0xC) on the node and clears
	//  params+0x44. CurrentScriptNode is left as
	//  CommonTriggerScriptNode (native never restores it). Null
	//  guards are port-side.
	static void Helper_7DEEB0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;

		Helper_7DEC90(thread, 0);
		if (!thread || thread->HasCallStackRef())
			return;

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631E90(thread, pair);
		if (thread->HasCallStackRef())
			return;

		if (PollWord_86A6A0(node->m_Parent, 0x5B9) != 0)
		{
			node->_86B4B0(0xC);
			params[0x44 / sizeof(uint32_t)] = 0;
		}
	}

	//  Purpose: color pair helper @0x631F90 (cdecl (thread, pair);
	//  pair[0] = node; called by Helper_7DEF30 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA (the old dump only had a SecuROM slot jump): sets
	//  0x5BE = 1 on the node, polls 0x5B5 into pair[0] (native
	//  overwrites the node slot), and when it is 1 copies the
	//  parent's 0x5BF word into the node's 0x5B4. Null guards are
	//  port-side (native dereferences the parent unchecked; a
	//  missing parent leaves the copied value 0).
	static void VmPair_631F90(ScriptThread*, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[0];
		if (!node)
			return;

		uint32_t one = 1;
		node->CallPropertySetter(0x5BE, &one);
		pair[0] = PollWord_86A6A0(node, 0x5B5);
		if (pair[0] != 1)
			return;

		uint32_t word = 0;
		Node* parent = node->m_Parent;
		if (parent)
			word = PollWord_86A6A0(parent, 0x5BF);
		node->CallPropertySetter(0x5B4, &word);
	}

	//  Purpose: poll one entity property word (@0x86A6A0 thunk):
	//  node->GetScriptEntityPropertyValue(id, &out); out zeroed
	//  first (Trigger_Activate_Prop PollWord_86A6A0 precedent).
	static uint32_t PollWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (Trigger_Activate_Prop PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll one entity property into a three-word vector
	//  (@0x869E80 thunk, Script->PollPropertyWord_869E80(node, id,
	//  out)); out zeroed first (native passes a reused stack slot).
	static void PollVec3_869E80(Node* node, uint32_t propertyIndex, uint32_t out[3])
	{
		out[0] = out[1] = out[2] = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)out);
	}

	//  Purpose: model the native tSTRING PerformOperation(1) used by
	//  @0x631940: true when the string word is empty (compared with
	//  the empty-string constant @0x9B3356; the repo StringType has
	//  no PerformOperation override, Trigger_Activate_Prop
	//  StringIsEmpty_631940 precedent). A null word counts as empty
	//  (port-side guard). The 0x631940 name gate also requires
	//  property 0x5B7 == 0xB.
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

	//  Purpose: prop-target pair resolve @0x631940 (cdecl (thread,
	//  pair); pair[1] = node; called by Helper_7DEC10 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA, so this is a full port (Trigger_Activate_Prop
	//  VmPair_631940 precedent):
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5, re-polled before every
	//     comparison as native: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the
	//     name resolve below; any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string; an
	//     empty name also needs 0x5B7 == 0xB. Then finds that name
	//     below the base node (the parent for case 5, the
	//     CurrentScriptNode's scene for case 3), stores the result
	//     into 0x5B4 and gates on a saved callstack ref. 0x5B4
	//     nonzero, or 0x5B7 in {0xB, 0xE}, continues to the tail;
	//     otherwise pair[0] = 0;
	//   - tail: when the node has "ActionList" (@0x9C04D4), clears
	//     the 0x5B8 list (ListType op 3), walks the children that
	//     have the Cache params+0xD4 property and pushes those whose
	//     property word (index ebx) is 0 or 2 into the 0x5B8 list
	//     (ListType op 9); then, when the parent has "Reactivate"
	//     (@0x9C04C8), copies the parent's 0x5B9 word into the
	//     node's 0x5B9.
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
			if (StringIsEmpty_631940(word) &&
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

	//  Purpose: plaintext pair helper @0x632060 (cdecl (thread,
	//  pair); pair[1] = node): always writes pair[0] = 1 at the
	//  common exit. When the node's first child exists, its name gates
	//  on length (> 10, the tSTRING op8/op7 result slot), the first 11
	//  chars (tSTRING op10 substr) are compared against
	//  "actionsound" (@0x9C04E8, tSTRING op1), and an equal prefix
	//  fires CallPropertySetter(0x5BA, &firstChild) on the node
	//  (@0x86A6C0). The repo StringType has no PerformOperation
	//  override, so the ops are modelled directly
	//  (Trigger_Activate_Prop Helper_632060 precedent). Null guards
	//  are port-side (native dereferences unchecked).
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

	//  Purpose: prop-activate pair helper @0x631E90 (cdecl
	//  (thread, pair); pair[0] = node; called by Helper_7DEEB0 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA. When the node's 0x5BA word is nonzero it sends script
	//  -5 with that word to the Cache params+0x254 node's params+0x3C
	//  node (gating on a callstack ref). Then, when the node has
	//  "APBonus" (@0x9C04E0) and its 0x5BC word is positive, it fires
	//  TriggerGlobalScript 0x127 with that word on the Cache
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
			SendScript(target, -5, args);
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
		if (target)
			target->TriggerGlobalScript(0x127, &value);
	}

	//  Purpose: color-trigger update helper @0x7DEC90 (cdecl
	//  (thread, unused); called by Helper_7DEEB0). GOG has the real
	//  body in place at the VA. It operates on the color slots that
	//  default_global_light State_65AC40 registers on the Cache node
	//  (params+0x55C / +0x558 and the counter at +0x564). When the
	//  current node's params[1] is 0x66 it increments the counter
	//  (journal 0x139 before the store) and fires
	//  TriggerGlobalScript 0x28B on each registered slot with
	//  {params+0xC xyz, params+0x24} (slot 0x55C) and
	//  {params+0x18 xyz, params+0x24} (slot 0x558), bailing on a
	//  saved callstack ref after each. When params[1] is 0x67 it
	//  decrements the counter (journal before the store); while it
	//  stays positive it returns; at zero it journals again, clamps
	//  to 0, and fires 0x28B on each slot with the slot's entity
	//  property 3 (0x55C) / 4 (0x558) xyz plus params+0x24, bailing
	//  on a saved ref after the first. Null guards are port-side.
	static void Helper_7DEC90(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !CacheScriptNode || !CacheScriptNode->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;
		uint32_t* cache = CacheScriptNode->m_Parameters;

		if (params[1] == 0x66)
		{
			int count = (int)cache[0x564 / sizeof(uint32_t)];
			++count;
			CacheScriptNode->_86B4B0(0x139);
			cache[0x564 / sizeof(uint32_t)] = (uint32_t)count;

			Node* slot = (Node*)(uintptr_t)cache[0x55C / sizeof(uint32_t)];
			if (slot)
			{
				uint32_t args[4] = {
					params[0x0C / sizeof(uint32_t)], params[0x10 / sizeof(uint32_t)],
					params[0x14 / sizeof(uint32_t)], params[0x24 / sizeof(uint32_t)]};
				slot->TriggerGlobalScript(0x28B, args);
				if (thread && thread->HasCallStackRef())
					return;
			}
			slot = (Node*)(uintptr_t)cache[0x558 / sizeof(uint32_t)];
			if (slot)
			{
				uint32_t args[4] = {
					params[0x18 / sizeof(uint32_t)], params[0x1C / sizeof(uint32_t)],
					params[0x20 / sizeof(uint32_t)], params[0x24 / sizeof(uint32_t)]};
				slot->TriggerGlobalScript(0x28B, args);
				if (thread && thread->HasCallStackRef())
					return;
			}
		}

		if (params[1] != 0x67)
			return;

		int count = (int)cache[0x564 / sizeof(uint32_t)] - 1;
		CacheScriptNode->_86B4B0(0x139);
		cache[0x564 / sizeof(uint32_t)] = (uint32_t)count;
		if ((int)cache[0x564 / sizeof(uint32_t)] > 0)
			return;

		CacheScriptNode->_86B4B0(0x139);
		cache[0x564 / sizeof(uint32_t)] = 0;

		Node* slot = (Node*)(uintptr_t)cache[0x55C / sizeof(uint32_t)];
		if (slot)
		{
			uint32_t prop[3];
			PollVec3_869E80(slot, 3, prop);
			uint32_t args[4] = {
				prop[0], prop[1], prop[2], params[0x24 / sizeof(uint32_t)]};
			slot->TriggerGlobalScript(0x28B, args);
			if (thread && thread->HasCallStackRef())
				return;
		}
		slot = (Node*)(uintptr_t)cache[0x558 / sizeof(uint32_t)];
		if (slot)
		{
			uint32_t prop[3];
			PollVec3_869E80(slot, 4, prop);
			uint32_t args[4] = {
				prop[0], prop[1], prop[2], params[0x24 / sizeof(uint32_t)]};
			slot->TriggerGlobalScript(0x28B, args);
		}
	}


	//  Purpose: script-local resolve/send helper @0x7DEF30
	//  (cdecl (thread, 0); called by State_7DF050): swaps
	//  CurrentScriptNode to CommonTriggerScriptNode, runs the
	//  pair helper VmPair_631F90 on a {node, 0} pair, bails to the
	//  return when the thread has a saved callstack ref (leaving
	//  CurrentScriptNode swapped, as native), else compares
	//  params+0x30 (float) with 0.0 ([0x9B3490]): greater sends
	//  script -10 to the CacheScriptNode params+0x254 node's
	//  params+0x50 node with buf {current node, 0x13, params+0x30
	//  float} (CurrentScriptNode stays swapped, as native);
	//  not greater restores CurrentScriptNode and calls
	//  Helper_7DEEB0.
	static void Helper_7DEF30(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631F90(thread, pair);

		if (thread->HasCallStackRef())
			return;

		const float value30 = *(const float*)&params[0x30 / sizeof(uint32_t)];
		if (value30 > 0.0f)
		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			uint32_t buf[3] = {(uint32_t)(uintptr_t)node, 0x13, *(const uint32_t*)&value30};
			SendScript(target, -10, buf);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_7DEEB0(thread, 0);
		}
	}

	//  Purpose: park thread handler @0x7DEFD0 (field_60; thread
	//  handler for methods 0x13B/0x13C/0x1A0/0x1D7/0x1E7/0x1FB):
	//  AdjustStackSize(1) on state 0, states 1/2 gate pop(2)
	//  with a one-slot decrement on the pop paths, then the
	//  park epilogue (state 1, Sleeping set / SleepRealTime
	//  clear, GetSceneTime, deadline -1); default pops.
	static void Handler_7DEFD0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13B (@0x7DF090,
	//  objdump): runs the @7DEC10 pair-resolve helper into a local
	//  word; when that word is nonzero it only decreases the state
	//  message count. Otherwise journals _86B4B0(9) on the current
	//  node and zeroes params+0x38; when the CacheScriptNode
	//  params+0x254 node's params+0x90 word is zero, polls
	//  IsDisabled (@88C8D0) on the current node into the local word
	//  and zeroes local slot 0 only when that poll reads zero (a
	//  nonzero cache word zeroes the slot directly); always then
	//  journals _86B4B0(0xD) and zeroes params+0x48. Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7DF090(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		uint32_t out = 0;
		Helper_7DEC10(thread, &out);
		if (out != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(9);
		params[0x38 / sizeof(uint32_t)] = 0;

		if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) == 0)
		{
			int disabled = 0;
			node->IsDisabled((bool*)&disabled);
			if (disabled == 0)
				thread->CurrentLocalSlot(0) = 0;
		}

		node->_86B4B0(13);
		params[0x48 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7DF150,
	//  objdump): resolves params+0x38 through the
	//  ClearNodePairIfTaggedForUnload helper (@629490) under
	//  CommonScriptNode (left set as native), journals
	//  _86B4B0(9), stores the resolved word back, and when the
	//  thread has no saved callstack ref and the resolved word
	//  is zero, journals _86B4B0(0xD) and zeroes params+0x48.
	//  Ends with DecreaseStateMessageCount.
	static void State_7DF150(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		uint32_t pair[2] = {0, params[0x38 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);

		node->_86B4B0(9);
		const uint32_t resolved = pair[0];
		params[0x38 / sizeof(uint32_t)] = resolved;

		if (!thread->HasCallStackRef() && resolved == 0)
		{
			node->_86B4B0(13);
			params[0x48 / sizeof(uint32_t)] = 0;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7DF200,
	//  objdump): polls IsDisabled (@88C8D0) on the current node
	//  into a local word; when the first args word equals
	//  0x13 and the poll reads zero, calls Helper_7DEEB0
	//  (thread, 0) with CurrentScriptNode kept as this node.
	//  Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences unchecked).
	static void State_7DF200(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread)
			return;
		if (node && args && *(const int*)args == 0x13)
		{
			int disabled = 0;
			node->IsDisabled((bool*)&disabled);
			if (disabled == 0)
				Helper_7DEEB0(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7DF1C0,
	//  objdump): when params+0x48 is zero, runs the @7DEC10
	//  pair-resolve helper into a local word, journals _86B4B0(0xD)
	//  on the current node and stores the word into params+0x48.
	//  Ends with DecreaseStateMessageCount (tail jump).
	static void State_7DF1C0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		if (params[0x48 / sizeof(uint32_t)] == 0)
		{
			uint32_t local = 0;
			Helper_7DEC10(thread, &local);
			node->_86B4B0(13);
			params[0x48 / sizeof(uint32_t)] = local;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7DF080,
	//  objdump): bare tail jump to DecreaseStateMessageCount.
	static void State_7DF080(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7DF050,
	//  objdump): when params+0x44 is zero and params+0x48 is
	//  nonzero, runs Helper_7DEF30 (the send helper above).
	//  Ends with DecreaseStateMessageCount (tail jump).
	static void State_7DF050(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread)
			return;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x44 / sizeof(uint32_t)] == 0 &&
		    node->m_Parameters[0x48 / sizeof(uint32_t)] != 0)
		{
			Helper_7DEF30(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Color", "Node", false, false);

		//  *(inst+0x60) = @0x7DEFD0 (objdump @0x7DF29B).
		inst->SetField60(&Handler_7DEFD0);

		inst->AddMember(0x837, (char*)"102", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x922, (char*)"-1.000000 -1.000000 -1.000000", 0);
		inst->AddMember(0x923, (char*)"-1.000000 -1.000000 -1.000000", 0);
		inst->AddMember(0x8e0, (char*)"-1.000000", 0);
		inst->AddMember(0x5b7, (char*)"102", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b5, nullptr, 0);

		//  Method registrations in Create @0x7DF250 (objdump):
		//  0x13B (thread @7DEFD0, state @7DF090), 0x13C
		//  (@7DEFD0/@7DF150), 0x1A0 (@7DEFD0/@7DF200), 0x1D7
		//  (@7DEFD0/@7DF1C0), 0x1E7 (@7DEFD0/@7DF080), 0x1FB
		//  (@7DEFD0/@7DF050). All 6 method registrations are
		//  ported here.
		inst->AddMethod(0x13b, &Handler_7DEFD0, &State_7DF090);
		inst->AddMethod(0x13c, &Handler_7DEFD0, &State_7DF150);
		inst->AddMethod(0x1a0, &Handler_7DEFD0, &State_7DF200);
		inst->AddMethod(0x1d7, &Handler_7DEFD0, &State_7DF1C0);
		inst->AddMethod(0x1e7, &Handler_7DEFD0, &State_7DF080);
		inst->AddMethod(0x1fb, &Handler_7DEFD0, &State_7DF050);

		//  Local registrations in Create (objdump @0x7DF423):
		//  (@7DEFD0, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7DEFD0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Color::Create();
