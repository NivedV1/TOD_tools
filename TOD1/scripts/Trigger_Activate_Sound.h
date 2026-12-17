// Trigger_Activate_Sound script class. Native ctor @0x7EFBC0: Scriptbaked
// ctor 0x48A530 ("Trigger_Activate_Sound", "Node", 0, 0),
// field_60 = 0x7EF340, 21 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 1 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x7EF340, state 0x7EF3D0
//   method 0x13c: thread 0x7EF340, state 0x7EF490
//   method 0x1a0: thread 0x7EF340, state 0x7EFAA0
//   method 0x1d7: thread 0x7EF340, state 0x7EF5E0
//   method 0x1e7: thread 0x7EF340, state 0x7EF3C0
//   method 0x1fb: thread 0x7EF340, state 0x7EFB90
class Trigger_Activate_Sound : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x7EF340
	//  (field_60; thread handler for all Sound methods,
	//  objdump): states 1/2 pop-wait via @0x48E8F0(2) when a
	//  saved callstack ref exists (-1 and the default state
	//  decrement the stack size word and pop the callstack, 1
	//  returns); state 0 adjusts the stack by 1 (@0x48E6A0)
	//  into the park epilogue (state=1, sleep flags, scene-time
	//  read, sleep-until -1).
	static void Handler_7EF340(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13B (@0x7EF3D0,
	//  objdump): runs Helper_7EF140 into a temp; a nonzero
	//  result goes straight to the tail decrease. Otherwise
	//  journals 0xF, zeroes params+0x44; when the
	//  CacheScriptNode params+0x254 node's params+0x90 word is
	//  zero, polls IsDisabled (@0x88C8D0) and zeroes thread
	//  local slot 0 when not disabled; journals 0x13, zeroes
	//  params+0x54; tail decrease (@0x48CD50).
	static void State_7EF3D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7EF140(thread, &tmp);
		if (tmp == 0 && node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0xF);
			params[0x44 / sizeof(uint32_t)] = 0;
			if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) == 0)
			{
				bool disabled = false;
				node->IsDisabled(&disabled);
				if (!disabled)
					thread->CurrentLocalSlot(0) = 0;
			}
			node->_86B4B0(0x13);
			params[0x54 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7EF490,
	//  objdump): clears five params slots through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode — +0x44 (journal 0xF; a zeroed slot also
	//  journals 0x13 and zeroes params+0x54), +0x48 (0x10),
	//  +0x4C (0x11), +0x28 (8), +0x30 (0xA) — writing each
	//  pair[0] back, with a saved-callstack-ref bail to the
	//  tail decrease between slots; tail decrease
	//  (@0x48CD50).
	static void State_7EF490(ScriptThread* thread, void*)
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

		const uint32_t cleared44 = clearSlot(0x44, 0xF);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (cleared44 == 0)
		{
			node->_86B4B0(0x13);
			params[0x54 / sizeof(uint32_t)] = 0;
		}
		clearSlot(0x48, 0x10);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x4C, 0x11);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x28, 8);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x30, 0xA);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7EFAA0,
	//  objdump): polls IsDisabled (@0x88C8D0); when
	//  ArgWord(args) == 0x13 and not disabled, runs
	//  Helper_7EFA20(thread, 0) under this node; tail decrease
	//  (@0x48CD50).
	static void State_7EFAA0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		if (ArgWord(args) == 0x13 && !disabled)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_7EFA20(thread);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7EF5E0,
	//  objdump): when params+0x54 is zero, runs Helper_7EF140
	//  into a temp, journals 0x13 and stores the result into
	//  params+0x54; tail decrease (@0x48CD50).
	static void State_7EF5E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x54 / sizeof(uint32_t)] == 0)
		{
			int tmp = 0;
			Helper_7EF140(thread, &tmp);
			node->_86B4B0(0x13);
			node->m_Parameters[0x54 / sizeof(uint32_t)] = (uint32_t)tmp;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7EF3C0,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	//  Verified faithful: native @0x7ef3c0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7EF3C0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7EFB90,
	//  objdump): when params+0x50 is zero and params+0x54 is
	//  nonzero, runs Helper_7EFAF0(thread, 0); tail decrease
	//  (@0x48CD50).
	static void State_7EFB90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x50 / sizeof(uint32_t)] == 0 &&
		    node->m_Parameters[0x54 / sizeof(uint32_t)] != 0)
		{
			Helper_7EFAF0(thread);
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

	//  Purpose: poll one script-entity property word (@0x86A6A0):
	//  Node::GetScriptEntityPropertyValue(node, id, &out); out zeroed
	//  first (character_sound_ctrl PollWord_86A6A0 precedent).
	static uint32_t PollWord_86A6A0(Node* node, const uint32_t propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue((int)propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: native tSTRING PerformOperation(1) comparison with
	//  the empty-string constant (@0x9B3356): true when the string
	//  word is empty (the repo StringType has no PerformOperation
	//  override, Trigger_Activate_Weapons StringIsEmpty_631940
	//  precedent). A null word counts as empty (port-side guard).
	static bool StringIsEmpty_631940(const uint32_t word)
	{
		const char* const text = (const char*)(uintptr_t)word;
		return !text || text[0] == '\0';
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies (see Node.cpp).
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: indexed element of a params list chain (native
	//  idiom shared by the Root helpers): base = *(*(listWord+4)+4),
	//  element = *(base + (*(int32*)(listType+0x24) * index) * 4).
	//  Null chain links return nullptr (port guard; native
	//  dereferences directly).
	static Node* ElemAt(uint32_t listWord, int index, DataType* listType)
	{
		if (!listWord || !listType)
			return nullptr;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid)
			return nullptr;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base)
			return nullptr;
		const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
		return (Node*)(uintptr_t)(*(const uint32_t*)(uintptr_t)(
			base + (uint32_t)(scale * index) * 4));
	}

	//  Purpose: element-size word of a list type ([type+0x24],
	//  signed); zero when the type is missing (port guard).
	static int32_t ListElemSize(DataType* listType)
	{
		return listType ? *(const int32_t*)((const char*)listType + 0x24) : 0;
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

	//  Purpose: pair resolve helper @0x631940 (cdecl (thread,
	//  pair); pair[1] = node; called by Helper_7EF140 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA (TOD-GOG.exe objdump, 0x631940-0x631E7B), so this is
	//  a full port:
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5: 0 stores CommonScriptNode's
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
	//     whose property word (index 1) is 0 or 2 into the 0x5B8
	//     list (ListType op 9); then, when the parent has
	//     "Reactivate" (@0x9C04C8), copies the parent's 0x5B9
	//     word into the node's 0x5B9.
	//  pair[0] is written as ebx or 0 and left untouched on the
	//  callstack-ref returns (ebx is 1 on every reachable tail
	//  write). Null guards are port-side.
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
				Node* const current = ScriptThread::CurrentScriptNode;
				base = current ? (Node*)current->GetScene() : nullptr;
			}
			else
			{
				base = node->m_Parent;
			}

			int findArgs[2] = { 0, (int)word };
			if (base)
				base->FindNode_Impl(findArgs);
			const uint32_t found = (uint32_t)findArgs[0];
			node->CallPropertySetter(0x5B4, &found);

			if (thread && thread->HasCallStackRef())
				return 0;
			if (PollWord_86A6A0(node, 0x5B4) != 0)
				return 2;
			const uint32_t v7 = PollWord_86A6A0(node, 0x5B7);
			return (v7 == 0xB || v7 == 0xE) ? 2 : 1;
		};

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
			code = doPropCase(true);
			break;
		case 5:
			code = doPropCase(false);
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
		{
			ebx = 1;
			tail = true;
		}
		if (!tail)
			return;

		//  0x631CF2: tail.
		int actionArgs[2] = { 0, (int)(uintptr_t)"ActionList" };
		node->HasProperty(actionArgs);
		if (actionArgs[0] != 0)
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			uint32_t listWord = PollWord_86A6A0(node, 0x5B8);
			node->_86BB80(0x5B8, &listWord);
			if (listType)
			{
				//  Native passes &listWord as params[0] (op 3
				// reads the handle through it).
				int* clearArgs[1] = { (int*)&listWord };
				listType->PerformOperation(3, clearArgs);
			}

			for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
			{
				Node* const cache = CacheScriptNode;
				const uint32_t cacheProp = (cache && cache->m_Parameters)
					? cache->m_Parameters[0xD4 / sizeof(uint32_t)] : 0;
				int propArgs[2] = { 0, (int)cacheProp };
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
				if (listType)
				{
					int pushArgs[2] = { (int)(uintptr_t)child, (int)&itemList };
					listType->PerformOperation(9, pushArgs);
				}
			}

			Node* const parent = node->m_Parent;
			int reactArgs[2] = { 0, (int)(uintptr_t)"Reactivate" };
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
	//  (thread, pair); pair[1] = node): reads pair[1]'s first child
	//  (node+0x44), pools its name (@488290), gates on the length
	//  (> 10, the tSTRING op8/op7 result slot), takes the first 11
	//  chars (tSTRING op10 substr {out, 0xB, name}) and compares
	//  them against the "actionsound" literal (@0x9C04E8, tSTRING
	//  op1): equal fires CallPropertySetter(0x5BA, {child, 0}) on
	//  pair[1] (@0x86A6C0). Always writes pair[0] = 1 and frees the
	//  pooled name (@4778D0) on exit. The repo StringType has no
	//  PerformOperation override, so the ops are modelled directly
	//  (Trigger_Activate_Weapons Helper_632060 precedent); the
	//  pool/free pair mirrors the native allocation. Null guards
	//  are port-side (native dereferences unchecked).
	static void Helper_632060(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const pairNode = (Node*)(uintptr_t)pair[1];
		Node* const firstChild = pairNode ? pairNode->m_FirstChild : nullptr;
		uint32_t nameWord = 0;
		if (firstChild)
		{
			const char* const name = firstChild->GetName();
			nameWord = name ? PoolStrdup_488290(name) : 0;
		}
		const char* const pooled = (const char*)(uintptr_t)nameWord;
		if (pooled && std::strlen(pooled) > 10 &&
		    std::strncmp(pooled, "actionsound", 11) == 0)
		{
			uint32_t setterWord = (uint32_t)(uintptr_t)firstChild;
			pairNode->CallPropertySetter(0x5BA, &setterWord);
		}
		ReleaseStringWord_4778D0(nameWord);
		pair[0] = 1;
	}

	//  Purpose: pair-activate helper @0x631E90 (cdecl (thread,
	//  pair); pair[0] = node; called by Helper_7EFA20 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA (TOD-GOG.exe objdump, 0x631E90-0x631F8C). When the
	//  node's 0x5BA word is nonzero it sends script -5 with that
	//  word to the Cache params+0x254 node's params+0x3C node
	//  (gating on a callstack ref). Then, when the node has
	//  "APBonus" (@0x9C04E0) and its 0x5BC word is positive, it
	//  fires TriggerGlobalScript 0x127 with that word on the Cache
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
			uint32_t args[1] = { PollWord_86A6A0(node, 0x5BA) };
			SendScript869E60(target, -5, args);
			if (thread && thread->HasCallStackRef())
				return;
		}

		int hasArgs[2] = { 0, (int)(uintptr_t)"APBonus" };
		node->HasProperty(hasArgs);
		if (hasArgs[0] == 0)
			return;

		if ((int32_t)PollWord_86A6A0(node, 0x5BC) <= 0)
			return;

		Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
		uint32_t value = PollWord_86A6A0(node, 0x5BC);
		if (target)
			target->TriggerGlobalScript(0x127, &value);
	}

	//  Purpose: pair helper @0x631F90 (cdecl (thread, pair);
	//  pair[0] = node; called by Helper_7EFAF0 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA (TOD-GOG.exe objdump, 0x631F90-0x631FF2): sets
	//  0x5BE = 1 on the node, then, when its 0x5B5 word is 1,
	//  copies the parent's (node->m_Parent) 0x5BF word into 0x5B4.
	//  pair is not written. Null guards are port-side (native
	//  dereferences the parent unchecked; a missing parent leaves
	//  the copied value 0).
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

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: sound-activate mode dispatcher @0x7EF620 (cdecl
	//  (thread, 0); called by Helper_7EFA20): switches on
	//  params+0x08. Common send target is the CacheScriptNode
	//  params+0x254 node's params+0x3C object (@0x869E60).
	//  Mode 0/5: journal 0x150 on CacheScriptNode, store
	//  params+0x24 into Cache params+0x5C0, send -20 with
	//  {0, params+0x28, params+0x18 word, 0} (mode 5 first
	//  requires Cache params+0x5B4 < 1). Mode 1: params+0x30
	//  object gates HasPropertyId(Cache params+0xCC), poll
	//  property 0 == 9 and property 1 == 2, then global script
	//  0x23C on it with {0, params+0x28}; otherwise send -15
	//  with {params+0x28, params+0x30}. Mode 2: params+0x2C
	//  nonzero sends -16 with {params+0x2C} (saved-ref bail
	//  exits), then params+0x28 nonzero sends -16 with
	//  {0, params+0x28}. Mode 3 sends -21 with {params+0x2C,
	//  params+0x28}. Mode 4: params+0x30 nonzero journals 0xD6
	//  on CacheScriptNode and sends -3 to the Cache params+0x2AC
	//  object with {params+0x3D8-chain element at params+0x20,
	//  params+0x30}. Mode 6 (Cache params+0x5B4 > 0) sends -22
	//  null; mode 7 sends -23 null; mode 8 sends -24 null.
	//  Mode 9: params+0x30 zero sends -25 with {0, params+0x20,
	//  -1.0f}; otherwise GetWorldPos (@0x88CA80) on
	//  CacheScriptNode builds {x, y, z, 0} SetPos (@0x88D6C0) on
	//  the Cache params+0x284 object (saved-ref bail exits),
	//  journals 0xD6, then _86A250(0x48, {params+0x3D8-chain
	//  element, -1}) on it. Other modes return. Null guards are
	//  port-side.
	static void Helper_7EF620(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		auto send254 = [&](int scriptId, void* buf)
		{
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C),
			                 scriptId, buf);
		};
		auto journalCache150 = [&]()
		{
			if (CacheScriptNode)
			{
				CacheScriptNode->_86B4B0(0x150);
				if (CacheScriptNode->m_Parameters)
					CacheScriptNode->m_Parameters[0x5C0 / sizeof(uint32_t)] =
						params[0x24 / sizeof(uint32_t)];
			}
		};

		switch (params[0x08 / sizeof(uint32_t)])
		{
		case 0:
			journalCache150();
			{
				int buf[4] = {0, (int)params[0x28 / sizeof(uint32_t)],
				              (int)params[0x18 / sizeof(uint32_t)], 0};
				send254(-20, buf);
			}
			return;

		case 1:
		{
			bool triggered = false;
			Node* const obj30 = (Node*)(uintptr_t)params[0x30 / sizeof(uint32_t)];
			if (obj30)
			{
				int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
				((Entity*)obj30)->HasPropertyId(hasBuf);
				if (hasBuf[0] != 0)
				{
					uint32_t poll0 = 0;
					PollWord_869E80(obj30, 0, poll0);
					if (poll0 == 9)
					{
						uint32_t poll1 = 0;
						PollWord_869E80(obj30, 1, poll1);
						if (poll1 == 2)
						{
							int buf[2] = {0, (int)params[0x28 / sizeof(uint32_t)]};
							Trig86A340(obj30, 0x23C, buf);
							triggered = true;
						}
					}
				}
			}
			if (!triggered)
			{
				int buf[2] = { (int)params[0x28 / sizeof(uint32_t)],
				               (int)params[0x30 / sizeof(uint32_t)] };
				send254(-15, buf);
			}
			return;
		}

		case 2:
		{
			if (params[0x2C / sizeof(uint32_t)] != 0)
			{
				int sendWord = (int)params[0x2C / sizeof(uint32_t)];
				send254(-16, &sendWord);
				if (thread && thread->HasCallStackRef())
					return;
			}
			const uint32_t word28 = params[0x28 / sizeof(uint32_t)];
			if (word28 == 0)
				return;
			int buf[2] = {0, (int)word28};
			send254(-16, buf);
			return;
		}

		case 3:
		{
			int buf[2] = { (int)params[0x2C / sizeof(uint32_t)],
			               (int)params[0x28 / sizeof(uint32_t)] };
			send254(-21, buf);
			return;
		}

		case 4:
		{
			if (params[0x30 / sizeof(uint32_t)] == 0)
				return;
			Node* const target2AC = ParamNode(CacheScriptNode, 0x2AC);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xD6);
			Node* const obj = ElemAt(ParamWord(CacheScriptNode, 0x3D8),
			                         (int)params[0x20 / sizeof(uint32_t)], list65);
			int buf[2] = { (int)(uintptr_t)obj,
			               (int)params[0x30 / sizeof(uint32_t)] };
			SendScript869E60(target2AC, -3, buf);
			return;
		}

		case 5:
			if ((int32_t)ParamWord(CacheScriptNode, 0x5B4) >= 1)
				return;
			journalCache150();
			{
				int buf[4] = {0, (int)params[0x28 / sizeof(uint32_t)],
				              (int)params[0x18 / sizeof(uint32_t)], 0};
				send254(-20, buf);
			}
			return;

		case 6:
			if ((int32_t)ParamWord(CacheScriptNode, 0x5B4) <= 0)
				return;
			send254(-22, nullptr);
			return;

		case 7:
			send254(-23, nullptr);
			return;

		case 8:
			send254(-24, nullptr);
			return;

		case 9:
		{
			if (params[0x30 / sizeof(uint32_t)] == 0)
			{
				int buf[3] = {0, (int)params[0x20 / sizeof(uint32_t)],
				              (int)0xBF800000 /* -1.0f */};
				send254(-25, buf);
				return;
			}
			Node* const target284 = ParamNode(CacheScriptNode, 0x284);
			if (!target284 || !CacheScriptNode)
				return;
			Vector4f worldPos;
			CacheScriptNode->GetWorldPos(worldPos);
			Vector4f pos4(worldPos.x, worldPos.y, worldPos.z, 0.0f);
			target284->SetPos(pos4);
			if (thread && thread->HasCallStackRef())
				return;
			CacheScriptNode->_86B4B0(0xD6);
			Node* const obj = ElemAt(ParamWord(CacheScriptNode, 0x3D8),
			                         (int)params[0x20 / sizeof(uint32_t)], list65);
			int buf[2] = { (int)(uintptr_t)obj, -1 };
			target284->_86A250(0x48, buf);
			return;
		}

		default:
			return;
		}
	}

	//  Purpose: sound-settle helper @0x7EFA20 (cdecl (thread, 0);
	//  called by State_7EFAA0 and Helper_7EFAF0): runs
	//  Helper_7EF620; a saved callstack ref returns. Runs the
	//  @0x631E90 pair thunk under CommonTriggerScriptNode
	//  (pair {node, 0}, as native: pair[0] aliases the outgoing
	//  argument slot that is overwritten with this node);
	//  a saved callstack ref returns. Polls script-entity
	//  property 0x5B9 (@0x86A6A0) on the node+0x40 object: zero
	//  returns; nonzero journals 0x12 and zeroes params+0x50.
	static void Helper_7EFA20(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		Helper_7EF620(thread);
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
		node->_86B4B0(0x12);
		node->m_Parameters[0x50 / sizeof(uint32_t)] = 0;
	}

	//  Purpose: sound-activate helper @0x7EFAF0 (cdecl (thread,
	//  0); called by State_7EFB90): runs the @0x631F90 pair
	//  thunk under CommonTriggerScriptNode (pair {node, 0}, as
	//  native: pair[0] aliases the outgoing argument slot that is
	//  overwritten with this node); a saved callstack ref
	//  returns. params+0x3C float timer > 0 sends script -6
	//  (@0x869E60) to the CacheScriptNode params+0x254 node's
	//  params+0x50 object with {this node, 0x13, timer};
	//  otherwise runs Helper_7EFA20 under this node.
	static void Helper_7EFAF0(ScriptThread* thread)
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
		const float timer = *reinterpret_cast<const float*>(&params[0x3C / sizeof(uint32_t)]);
		if (timer > 0.0f)
		{
			int buf[3] = { (int)(uintptr_t)node, 0x13, (int)0 };
			*(float*)&buf[2] = timer;
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50),
			                 -6, buf);
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_7EFA20(thread);
	}

	//  Purpose: sound-resolve helper @0x7EF140 (cdecl (thread,
	//  &out); called by states 0x7EF3D0/0x7EF5E0): three
	//  FindNode_Impl (@0x88EB60) phases on this node (journals
	//  2/8 for params+0x10 -> params+0x28, 3/0xA for
	//  params+0x14 -> params+0x30, 5/9 for params+0x1C ->
	//  params+0x2C), each repeated on the GetScene() node
	//  (@0x88C570) when the first find is zero; a saved
	//  callstack ref bails without writing *out. Then the
	//  @0x631940 pair thunk under CommonTriggerScriptNode
	//  (full port above): zero pair[0] writes *out = 0.
	//  Otherwise Helper_632060 (always pair[0] = 1) writes
	//  *out = 1. Null guards are port-side.
	static void Helper_7EF140(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* const params = node->m_Parameters;

		auto findPhase = [&](int srcOffset, int dstOffset,
		                     uint32_t journalBefore, uint32_t journalAfter) -> bool
		{
			node->_86B4B0(journalBefore);
			{
				static const bool p0Log = std::getenv("TOD_P0_TRACE") != nullptr;
				if (p0Log)
					LogDump::LogA((char*)"P07EF140 node=%s srcOff=0x%x word=0x%x\n",
					              node->GetName() ? node->GetName() : "(null)", srcOffset,
					              params[srcOffset / sizeof(uint32_t)]);
			}
			int findArgs[2] = { 0, (int)params[srcOffset / sizeof(uint32_t)] };
			node->FindNode_Impl(findArgs);
			node->_86B4B0(journalAfter);
			params[dstOffset / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
				return false;
			if (findArgs[0] != 0)
				return true;
			Entity* const scene = node->GetScene();
			node->_86B4B0(journalBefore);
			int findArgs2[2] = { 0, (int)params[srcOffset / sizeof(uint32_t)] };
			if (scene)
				((Node*)scene)->FindNode_Impl(findArgs2);
			node->_86B4B0(journalAfter);
			params[dstOffset / sizeof(uint32_t)] = (uint32_t)findArgs2[0];
			return !thread->HasCallStackRef();
		};

		if (!findPhase(0x10, 0x28, 2, 8) && thread->HasCallStackRef())
			return;
		if (!findPhase(0x14, 0x30, 3, 0xA) && thread->HasCallStackRef())
			return;
		if (!findPhase(0x1C, 0x2C, 5, 9) && thread->HasCallStackRef())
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

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Sound", "Node", false, false);

		//  *(inst+0x60) = 0x7EF340 (native ctor).
		inst->SetField60(&Handler_7EF340);

		inst->AddMember(0x837, (char*)"0", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x896, nullptr, 0);
		inst->AddMember(0x897, nullptr, 0);
		inst->AddMember(0x898, (char*)"false", 0);
		inst->AddMember(0x899, nullptr, 0);
		inst->AddMember(0x89a, nullptr, 0);
		inst->AddMember(0x89b, (char*)"true", 0);
		inst->AddMember(0x89c, nullptr, 0);
		inst->AddMember(0x89d, nullptr, 0);
		inst->AddMember(0x89e, nullptr, 0);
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

		inst->AddMethod(0x13b, &Handler_7EF340, &State_7EF3D0);
		inst->AddMethod(0x13c, &Handler_7EF340, &State_7EF490);
		inst->AddMethod(0x1a0, &Handler_7EF340, &State_7EFAA0);
		inst->AddMethod(0x1d7, &Handler_7EF340, &State_7EF5E0);
		inst->AddMethod(0x1e7, &Handler_7EF340, &State_7EF3C0);
		inst->AddMethod(0x1fb, &Handler_7EF340, &State_7EFB90);

		inst->AddLocal(&Handler_7EF340, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Sound::Create();
