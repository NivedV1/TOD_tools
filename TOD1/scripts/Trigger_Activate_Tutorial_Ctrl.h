// Trigger_Activate_Tutorial_Ctrl script class. Native ctor @0x7F2450: Scriptbaked
// ctor 0x48A530 ("Trigger_Activate_Tutorial_Ctrl", "Node", 0, 0),
// field_60 = 0x7F2160, 14 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 1 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x7F2160, state 0x7F2220
//   method 0x13c: thread 0x7F2160, state 0x7F22E0
//   method 0x1a0: thread 0x7F2160, state 0x7F2400
//   method 0x1d7: thread 0x7F2160, state 0x7F23C0
//   method 0x1e7: thread 0x7F2160, state 0x7F2210
//   method 0x1fb: thread 0x7F2160, state 0x7F21E0
class Trigger_Activate_Tutorial_Ctrl : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x7F2160
	//  (field_60 and AddLocal proc; thread handler for all
	//  Tutorial_Ctrl methods, objdump): states 1/2 pop-wait via
	//  @0x48E8F0(2) when a saved callstack ref exists (-1 and
	//  the default state decrement the stack size word and pop
	//  the callstack, 1 returns); state 0 adjusts the stack by
	//  1 (@0x48E6A0) into the park epilogue (state=1, sleep
	//  flags, scene-time read, sleep-until -1).
	static void Handler_7F2160(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13B (@0x7F2220,
	//  objdump): runs Helper_7F1F40 into a temp; a nonzero
	//  result goes straight to the tail decrease. Otherwise
	//  journals 8, zeroes params+0x24; when the
	//  CacheScriptNode params+0x254 node's params+0x90 word is
	//  zero, polls IsDisabled (@0x88C8D0) and zeroes thread
	//  local slot 0 when not disabled; journals 0xC, zeroes
	//  params+0x34; tail decrease (@0x48CD50).
	static void State_7F2220(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7F1F40(thread, &tmp);
		if (tmp == 0 && node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(8);
			params[0x24 / sizeof(uint32_t)] = 0;
			if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) == 0)
			{
				bool disabled = false;
				node->IsDisabled(&disabled);
				if (!disabled)
					thread->CurrentLocalSlot(0) = 0;
			}
			node->_86B4B0(0xC);
			params[0x34 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7F22E0,
	//  objdump): clears params slots through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode — +0x24 (journal 8; a zeroed slot also
	//  journals 0xC and zeroes params+0x34), +0x28 (9), +0x2C
	//  (0xA) — writing each pair[0] back, with a
	//  saved-callstack-ref bail to the tail decrease between
	//  slots; tail decrease (@0x48CD50).
	static void State_7F22E0(ScriptThread* thread, void*)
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
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7F2400,
	//  objdump): polls IsDisabled (@0x88C8D0); when
	//  ArgWord(args) == 0x13 and not disabled, runs
	//  Helper_7F2040(thread, 0) under this node; tail decrease
	//  (@0x48CD50).
	static void State_7F2400(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		if (ArgWord(args) == 0x13 && !disabled)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_7F2040(thread);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7F23C0,
	//  objdump): when params+0x34 is zero, runs Helper_7F1F40
	//  into a temp, journals 0xC and stores the result into
	//  params+0x34; tail decrease (@0x48CD50).
	static void State_7F23C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x34 / sizeof(uint32_t)] == 0)
		{
			int tmp = 0;
			Helper_7F1F40(thread, &tmp);
			node->_86B4B0(0xC);
			node->m_Parameters[0x34 / sizeof(uint32_t)] = (uint32_t)tmp;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7F2210,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	//  Verified faithful: native @0x7f2210 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7F2210(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7F21E0,
	//  objdump): when params+0x30 is zero and params+0x34 is
	//  nonzero, runs Helper_7F20C0(thread, 0); tail decrease
	//  (@0x48CD50).
	static void State_7F21E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x30 / sizeof(uint32_t)] == 0 &&
		    node->m_Parameters[0x34 / sizeof(uint32_t)] != 0)
		{
			Helper_7F20C0(thread);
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

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (camera_system PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: test HasPropertyId (@0x86A130) for a property id
	//  word on a node, returning ga[0] (Trigger_Activate_Area_Damage
	//  HasPropId_86A130 precedent; port-side null guard).
	static int HasPropId_86A130(Node* node, uint32_t propertyId)
	{
		int ga[2] = {0, (int)propertyId};
		if (node)
			node->HasPropertyId(ga);
		return ga[0];
	}

	//  Purpose: first args word of a method call (zero for null
	//  args; native dereferences directly).
	static uint32_t ArgWord(void* args) { return args ? *(const uint32_t*)args : 0; }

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

	//  Purpose: trigger pair-resolve helper @0x631940 (cdecl
	//  (thread, pair); pair[1] = node, pair[0] = result out word;
	//  objdump-verified in TOD-GOG.exe, where the real body sits at
	//  the thunk VA itself): sets properties 0x5B3 = 1 and 0x5B4 = 0
	//  on the node, then resolves 0x5B4 from the node's 0x5B5 mode:
	//    0 -> CommonScriptNode params+0x84
	//    1 -> 0
	//    2 -> node->parent->parent
	//    4 -> node->parent->parent->parent
	//    3 / 5 -> name lookup: the 0x5B6 property word through
	//           tSTRING PerformOperation(1, {out, "", word}) (the
	//           [0x9B3356] empty literal); a nonzero result
	//           requires 0x5B7 to read 0xB. Then FindNode_Impl
	//           (@88EB60) of the 0x5B6 name on CurrentScriptNode's
	//           scene (mode 3, @88C570) or on node->parent (mode 5),
	//           stored back into 0x5B4; a saved callstack ref bails
	//           without touching pair[0]; a nonzero 0x5B4 or a
	//           0x5B7 reading of 0xB/0xE continues, anything else
	//           writes pair[0] = 0 and returns.
	//  Final block: when the node HasProperty("ActionList")
	//  (@86A0E0, [0x9C04D4]) the 0x5B8 list handle is re-read per use
	//  (_86BB80) and cleared (list op 3); every child (+0x44/+0x34)
	//  that HasPropertyId the CacheScriptNode params+0xD4 id and whose
	//  property 1 is 0 or 2 is push_back'ed (list op 9); then, when the
	//  parent HasProperty("Reactivate") ([0x9C04C8]), the parent's
	//  0x5B9 property is copied onto the node. pair[0] = 1 on this path.
	//  tSTRING PerformOperation is the DataType base no-op in the port,
	//  so the op-1 result stays 0 (documented deviation, Helper_632060
	//  precedent). Null guards are port-side.
	static void Thunk_631940(ScriptThread* thread, uint32_t pair[2])
	{
		Node* const node = pair ? (Node*)(uintptr_t)pair[1] : nullptr;
		if (!node)
			return;

		const uint32_t one = 1;
		const uint32_t zero = 0;
		node->CallPropertySetter(0x5B3, &one);
		node->CallPropertySetter(0x5B4, &zero);

		uint32_t mode = 0;
		node->GetScriptEntityPropertyValue(0x5B5, (uint8_t*)&mode);
		if (mode == 0)
		{
			const uint32_t common84 = ParamWord(CommonScriptNode, 0x84);
			node->CallPropertySetter(0x5B4, &common84);
		}
		else if (mode == 1)
		{
			const uint32_t value = 0;
			node->CallPropertySetter(0x5B4, &value);
		}
		else if (mode == 2)
		{
			Node* const parent = node->m_Parent;
			const uint32_t value = (parent && parent->m_Parent)
				? (uint32_t)(uintptr_t)parent->m_Parent : 0;
			node->CallPropertySetter(0x5B4, &value);
		}
		else if (mode == 4)
		{
			Node* const parent = node->m_Parent;
			Node* const grand = parent ? parent->m_Parent : nullptr;
			const uint32_t value = grand ? (uint32_t)(uintptr_t)grand->m_Parent : 0;
			node->CallPropertySetter(0x5B4, &value);
		}
		else if (mode == 3 || mode == 5)
		{
			uint32_t nameWord = 0;
			node->GetScriptEntityPropertyValue(0x5B6, (uint8_t*)&nameWord);
			node->_86BB80(0x5B6, &nameWord);

			//  tSTRING PerformOperation(1) on {out, "", nameWord}:
			//  the port's StringType inherits the base no-op, so
			//  eq[0] stays 0 (documented deviation).
			int eq[3] = {0, (int)(uintptr_t)"", (int)nameWord};
			if (tSTRING)
				tSTRING->PerformOperation(1, eq);
			const int eqResult = eq[0];

			uint32_t prop5B7 = 0;
			node->GetScriptEntityPropertyValue(0x5B7, (uint8_t*)&prop5B7);
			if (eqResult != 0 && prop5B7 != 0xB)
			{
				pair[0] = 0;
				return;
			}

			Node* findRoot = nullptr;
			if (mode == 5)
			{
				findRoot = node->m_Parent;
			}
			else
			{
				Node* const current = ScriptThread::CurrentScriptNode;
				findRoot = current ? (Node*)current->GetScene() : nullptr;
			}

			uint32_t nameWord2 = 0;
			node->GetScriptEntityPropertyValue(0x5B6, (uint8_t*)&nameWord2);
			node->_86BB80(0x5B6, &nameWord2);
			int findArgs[2] = {0, (int)nameWord2};
			if (findRoot)
				findRoot->FindNode_Impl(findArgs);
			const uint32_t found = (uint32_t)findArgs[0];
			node->CallPropertySetter(0x5B4, &found);
			if (thread && thread->HasCallStackRef())
				return;

			uint32_t prop5B4 = 0;
			node->GetScriptEntityPropertyValue(0x5B4, (uint8_t*)&prop5B4);
			if (prop5B4 != 0)
				goto FINAL;

			uint32_t first5B7 = 0;
			uint32_t second5B7 = 0;
			node->GetScriptEntityPropertyValue(0x5B7, (uint8_t*)&first5B7);
			node->GetScriptEntityPropertyValue(0x5B7, (uint8_t*)&second5B7);
			if (first5B7 != 0xB && second5B7 != 0xE)
			{
				pair[0] = 0;
				return;
			}
		}

	FINAL:
		{
			int hasActionList[2] = {0, (int)(uintptr_t)"ActionList"};
			node->HasProperty(hasActionList);
			if (hasActionList[0] != 0)
			{
				DataType* const listType = (DataType*)GlobalScriptsArray[65];

				uint32_t handle = 0;
				node->GetScriptEntityPropertyValue(0x5B8, (uint8_t*)&handle);
				node->_86BB80(0x5B8, &handle);
				if (listType)
				{
					//  Repo op 3 convention: p[0] holds the address of
					//  the list-handle word (camera_sound_ctrl
					//  EntityListClear precedent).
					int* clearArgs[1] = {(int*)&handle};
					listType->PerformOperation(3, clearArgs);   //  clear
				}

				const uint32_t elementId = ParamWord(CacheScriptNode, 0xD4);
				for (Node* child = (Node*)node->GetFirstChild(); child != nullptr;
				     child = (Node*)child->GetNextSibling())
				{
					if (HasPropId_86A130(child, elementId) == 0)
						continue;
					uint32_t polled = 0;
					PollWord_869E80(child, 1, polled);
					if (polled != 0)
					{
						PollWord_869E80(child, 1, polled);
						if (polled != 2)
							continue;
					}
					uint32_t pushHandle = 0;
					node->GetScriptEntityPropertyValue(0x5B8, (uint8_t*)&pushHandle);
					node->_86BB80(0x5B8, &pushHandle);
					if (!listType)
						continue;
					//  Repo op 9 convention: handle pointer at p[1].
					int pushArgs[2] = {(int)(uintptr_t)child, (int)&pushHandle};
					listType->PerformOperation(9, pushArgs);   //  push_back
				}

				Node* const parent = node->m_Parent;
				int hasReactivate[2] = {0, (int)(uintptr_t)"Reactivate"};
				if (parent)
					parent->HasProperty(hasReactivate);
				if (hasReactivate[0] != 0)
				{
					uint32_t prop5B9 = 0;
					if (parent)
						parent->GetScriptEntityPropertyValue(0x5B9, (uint8_t*)&prop5B9);
					node->CallPropertySetter(0x5B9, &prop5B9);
				}
			}
		}
		if (pair)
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

	//  Purpose: property/pair resolve helper @0x631E90 (cdecl
	//  (thread, pair); pair[0] = node; objdump-verified in
	//  TOD-GOG.exe where the real body sits at the thunk VA):
	//  reads property 0x5BA on the node; when nonzero re-reads the
	//  CacheScriptNode params+0x254 node's params+0x3C target, reads
	//  that target's 0x5BA and sends script -5 with it (@0x869E60;
	//  bails on a saved callstack ref). Then, when the node
	//  HasProperty("APBonus", @86A0E0) and property 0x5BC reads
	//  positive, triggers global script 0x127 (@86A340) on the
	//  CacheScriptNode params+0x268 node's params+0x20 node with the
	//  0x5BC word as its single argument. Null guards are port-side.
	static void Thunk_631E90(ScriptThread* thread, uint32_t* pair)
	{
		Node* const pairNode = pair ? (Node*)(uintptr_t)pair[0] : nullptr;
		if (!pairNode)
			return;

		uint32_t word5BA = 0;
		pairNode->GetScriptEntityPropertyValue(0x5BA, (uint8_t*)&word5BA);
		if (word5BA != 0)
		{
			Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C);
			uint32_t arg = 0;
			if (target)
				target->GetScriptEntityPropertyValue(0x5BA, (uint8_t*)&arg);
			SendScript869E60(target, -5, &arg);
			if (thread && thread->HasCallStackRef())
				return;
		}

		int hasAPBonus[2] = {0, (int)(uintptr_t)"APBonus"};
		pairNode->HasProperty(hasAPBonus);
		if (hasAPBonus[0] == 0)
			return;

		uint32_t word5BC = 0;
		pairNode->GetScriptEntityPropertyValue(0x5BC, (uint8_t*)&word5BC);
		if ((int)word5BC <= 0)
			return;

		Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
		uint32_t arg = 0;
		pairNode->GetScriptEntityPropertyValue(0x5BC, (uint8_t*)&arg);
		Trig86A340(target, 0x127, &arg);
	}

	//  Purpose: property resolve helper @0x631F90 (cdecl
	//  (thread, pair); pair[0] = node; objdump-verified in
	//  TOD-GOG.exe where the real body sits at the thunk VA
	//  itself): sets property 0x5BE = 1 on the node and, when its
	//  0x5B5 property reads 1, copies the node's parent (+0x40)
	//  property 0x5BF into the node's 0x5B4 property. pair[1] is
	//  not touched. (Native reads 0x5B5 into the second-argument
	//  stack slot, so pair[0] itself is not clobbered.) Null
	//  guards are port-side.
	static void Thunk_631F90(ScriptThread*, uint32_t* pair)
	{
		Node* const pairNode = pair ? (Node*)(uintptr_t)pair[0] : nullptr;
		if (!pairNode)
			return;
		const uint32_t one = 1;
		pairNode->CallPropertySetter(0x5BE, &one);

		uint32_t mode = 0;
		pairNode->GetScriptEntityPropertyValue(0x5B5, (uint8_t*)&mode);
		if (mode == 1)
		{
			Node* const parent = pairNode->m_Parent;
			uint32_t parentWord = 0;
			if (parent)
				parent->GetScriptEntityPropertyValue(0x5BF, (uint8_t*)&parentWord);
			pairNode->CallPropertySetter(0x5B4, &parentWord);
		}
	}

	//  Purpose: tutorial pair-resolve helper @0x7F1F40 (cdecl
	//  (thread, &out)): probes this node under
	//  CommonTriggerScriptNode through the pair thunk
	//  @0x631940 (pair {scratch, node}); zero pair[0]
	//  writes *out = 0. Otherwise Helper_632060 runs on the same
	//  pair (always pair[0] = 1 in the port's structural copy) and
	//  writes *out = 1.
	static void Helper_7F1F40(ScriptThread* thread, int* out)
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

	//  Purpose: tutorial-mode trigger helper @0x7F1FC0 (cdecl
	//  (thread, 0); called by Helper_7F2040): switches on
	//  params+0x04. Mode 0x79 triggers global script 0x1F0
	//  (@0x86A340) on the CacheScriptNode params+0x310 object
	//  with {params+0x0C, params+0x10}; mode 0x71 triggers
	//  0x1F2 on it with {params+0x0C}; any other mode returns.
	static void Helper_7F1FC0(ScriptThread* thread)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const target = ParamNode(CacheScriptNode, 0x310);
		if (params[0x04 / sizeof(uint32_t)] == 0x79)
		{
			int buf[2] = { (int)params[0x0C / sizeof(uint32_t)],
			               (int)params[0x10 / sizeof(uint32_t)] };
			Trig86A340(target, 0x1F0, buf);
		}
		else if (params[0x04 / sizeof(uint32_t)] == 0x71)
		{
			int buf[1] = { (int)params[0x0C / sizeof(uint32_t)] };
			Trig86A340(target, 0x1F2, buf);
		}
	}

	//  Purpose: tutorial settle helper @0x7F2040 (cdecl
	//  (thread, 0); called by State_7F2400 and Helper_7F20C0):
	//  runs Helper_7F1FC0; a saved callstack ref returns. Runs
	//  the @0x631E90 pair thunk under CommonTriggerScriptNode
	//  (pair {node, 0}: the native pair aliases the thread
	//  argument slot and starts with the node there); a
	//  saved callstack ref returns. Polls script-entity
	//  property 0x5B9 (@0x86A6A0) on the node's parent (+0x40): zero
	//  returns; nonzero journals 0xB and zeroes params+0x30.
	static void Helper_7F2040(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		Helper_7F1FC0(thread);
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
		node->_86B4B0(0xB);
		node->m_Parameters[0x30 / sizeof(uint32_t)] = 0;
	}

	//  Purpose: tutorial timer helper @0x7F20C0 (cdecl (thread,
	//  0); called by State_7F21E0): runs the @0x631F90 pair
	//  thunk under CommonTriggerScriptNode (pair {node, 0}); a
	//  saved callstack ref returns. params+0x1C float timer > 0 sends
	//  script -6 (@0x869E60) to the CacheScriptNode params+0x254 node's
	//  params+0x50 object with {this node, 0x13, timer};
	//  otherwise runs Helper_7F2040 under this node.
	static void Helper_7F20C0(ScriptThread* thread)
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
		const float timer = *reinterpret_cast<const float*>(&params[0x1C / sizeof(uint32_t)]);
		if (timer > 0.0f)
		{
			int buf[3] = { (int)(uintptr_t)node, 0x13, 0 };
			*(float*)&buf[2] = timer;
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50),
			                 -6, buf);
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_7F2040(thread);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Tutorial_Ctrl", "Node", false, false);

		//  *(inst+0x60) = 0x7F2160 (native ctor).
		inst->SetField60(&Handler_7F2160);

		inst->AddMember(0x5b7, (char*)"113", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x87c, (char*)"0", 0);
		inst->AddMember(0x87d, (char*)"0", 0);
		inst->AddMember(0x5b6, (char*)"", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b5, (char*)"0", 0);

		inst->AddMethod(0x13b, &Handler_7F2160, &State_7F2220);
		inst->AddMethod(0x13c, &Handler_7F2160, &State_7F22E0);
		inst->AddMethod(0x1a0, &Handler_7F2160, &State_7F2400);
		inst->AddMethod(0x1d7, &Handler_7F2160, &State_7F23C0);
		inst->AddMethod(0x1e7, &Handler_7F2160, &State_7F2210);
		inst->AddMethod(0x1fb, &Handler_7F2160, &State_7F21E0);

		inst->AddLocal(&Handler_7F2160, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Tutorial_Ctrl::Create();
