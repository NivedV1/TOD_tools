//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x65FA10, Handler_65EA30 @0x65EA30 (field_60; methods
//    0x13A/0x13C/0x310/0x311), State_65EAB0 @0x65EAB0 (0x13A),
//    State_65EAD0 @0x65EAD0 (0x13C), State_65EDB0 @0x65EDB0 (0x310),
//    State_65F8C0 @0x65F8C0 (0x311), Local_65F2E0 @0x65F2E0 (LOD
//    emitter refresh walker installed by 0x311), plus the
//    unregistered helpers Helper_65E940 @0x65E940, Helper_65EF20
//    @0x65EF20 and Helper_65F0B0 @0x65F0B0.
//
//  Loop-sound emitter folder: it walks the entity lists at
//  params+0x04/+0x08, erasing tagged-for-unload entries (op 0xB on
//  GlobalScriptsArray[65]), firing script 0x67 and reparenting
//  survivors to this node, then filters params+0x0C/+0x10. The
//  0x311 state tests an emitter word against the two lists and
//  installs Local_65F2E0, which force-LODs candidates, picks the
//  nearest usable entry (Helper_65F0B0) and attaches it
//  (Helper_65EF20). Null guards are port-side (native dereferences
//  directly).
class default_loopSoundEmitters : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)];
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: read a scalar parameter word at a node's parameters
	//  byteOffset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: element scale (word count) of the list type at
	//  +0x24 (GlobalScriptsArray[65] @0xA3B8A8, list(entity)).
	static int List65ElemScale()
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		return listType ? *(const int*)((const char*)listType + 0x24) : 0;
	}

	//  Purpose: element count of a native list handle:
	//  [handle+8] / elemScale (the inline count idiom).
	static int ListCount(const uint32_t listHandle)
	{
		if (!listHandle || listHandle < 0x1000000)
			return 0;
		const int scale = List65ElemScale();
		if (!scale)
			return 0;
		return (int)(*(const int*)(uintptr_t)(listHandle + 8) / scale);
	}

	//  Purpose: element word of a list handle: [[list+4]+4] plus
	//  index*elemSize words (Goodie_Default ListElemWord copy).
	static uint32_t ListElemWord(const uint32_t listHandle, const int index)
	{
		if (!listHandle || listHandle < 0x1000000)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listHandle + 4);
		if (!mid || mid < 0x1000000)
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base || base < 0x1000000)
			return 0;
		return *(const uint32_t*)(uintptr_t)(base + 4 * index * List65ElemScale());
	}

	//  Purpose: run a list/entity PerformOperation (vtable+0x44)
	//  on GlobalScriptsArray[65] with the native two/three-word
	//  buffer convention passed as an array of pointers to the
	//  caller-owned buf words (default_GFX EntityListOp65 copy).
	static void ListOp65(const int op, uint32_t* buf, const int count)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType)
			return;
		int* pp[3];
		for (int i = 0; i < count && i < 3; ++i)
			pp[i] = (int*)&buf[i];
		listType->PerformOperation(op, pp);
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk);
	//  out zeroed first, routed through the node's baked script.
	static void PollWord_869E80(Node* node, const int propertyId, int& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyId, &out);
	}

	//  Purpose: native pair helper @0x629A10 (HUD_combo_reaction_sign
	//  Pair_629A10 copy): pair[0] = pair[1], or pair[1]->m_NextSibling
	//  when pair[1] is named "NodeCursor"; null input yields 0.
	static void Pair_629A10(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const input = (Node*)(uintptr_t)pair[1];
		if (!input)
		{
			pair[0] = 0;
			return;
		}
		const char* const name = input->GetName();
		if (name && std::strcmp(name, "NodeCursor") == 0)
			pair[0] = (uint32_t)(uintptr_t)input->m_NextSibling;
		else
			pair[0] = pair[1];
	}

	//  Purpose: frame-wait tail (native @0x65F856/@0x65F867 blocks):
	//  wait on Scene::TotalFrames + 1 (@A3DCE4) when the thread is
	//  scene-time synced, else Scene::NewFrameNumber + 1 (@A3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: attach helper @0x65EF20 (called by Local_65F2E0 with
	//  a {index, node} pair slot): journal 1, erase op 0xB on
	//  GlobalScriptsArray[65] for {index, pairNode, params+0x08};
	//  journal 0, fire script 0x67 on the params+0x04 list entry;
	//  journal 0, SetParent(pairNode) (@0x88E9A0) on it; journal 0,
	//  SetPos({0,0,0,1}) ([0x9B7084] vector) on it; journal 0,
	//  ForceLodCalculation (@0x88D0F0); journal 0, fire 0x312 with
	//  {entry} on the pair node. Bailouts on a saved callstack ref
	//  after the fire and after the LOD force, as native.
	static void Helper_65EF20(ScriptThread* thread, uint32_t* pair)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !pair)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(1);
		{
			uint32_t buf[3] = {pair[0], pair[1], params[0x08 / sizeof(uint32_t)]};
			ListOp65(0xB, buf, 3);
		}
		node->_86B4B0(0);
		Node* const entry = (Node*)(uintptr_t)ListElemWord(params[0x04 / sizeof(uint32_t)], (int)pair[0]);
		if (entry)
			entry->TriggerGlobalScript(0x67, nullptr);
		if (thread && thread->HasCallStackRef())
			return;

		node->_86B4B0(0);
		if (entry)
			entry->SetParent((Node*)(uintptr_t)pair[1]);
		node->_86B4B0(0);
		if (entry)
			entry->SetPos(Vector4f(0.0f, 0.0f, 0.0f, 1.0f));
		node->_86B4B0(0);
		if (entry)
			entry->ForceLodCalculation();
		if (thread && thread->HasCallStackRef())
			return;

		node->_86B4B0(0);
		if (Node* const pairNode = (Node*)(uintptr_t)pair[1])
		{
			uint32_t arg = (uint32_t)(uintptr_t)entry;
			pairNode->TriggerGlobalScript(0x312, &arg);
		}
	}

	//  Purpose: nearest-slot search helper @0x65F0B0 (called by
	//  Local_65F2E0 with a slot holding the candidate node): scans
	//  the params+0x08 list (journal 1) for the first empty slot
	//  (ebx); when none, scans from params+0x18 wrapping, skipping
	//  the Cache params+0x258 node's params+0x24 word, for the
	//  first entry whose LOD distance minus 1.5f ([0x9B74F4]) is
	//  below the candidate's LOD distance (@0x493F70). On a hit:
	//  journal 5, params+0x18 = ebx, fire 0x314 on the entry
	//  (journal 1), erase op 0xB {ebx, 0, list} (journal 5),
	//  params+0x18++ wrapping to 0 at the count. Writes the chosen
	//  index (or -1) to *outSlot unless the thread gained a
	//  callstack ref, in which case the slot is left untouched.
	static void Helper_65F0B0(ScriptThread* thread, int* outSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !outSlot)
			return;
		uint32_t* const params = node->m_Parameters;
		const uint32_t listWord = params[0x08 / sizeof(uint32_t)];

		node->_86B4B0(1);
		int found = -1;
		int index = 0;
		while (ListCount(listWord) > 0)
		{
			node->_86B4B0(1);
			if (ListElemWord(listWord, index) == 0)
			{
				node->_86B4B0(1);
				found = index;
				index = ListCount(listWord);
			}
			else
			{
				++index;
			}
			node->_86B4B0(1);
			if (index >= ListCount(listWord))
				break;
		}

		if ((int)params[0x18 / sizeof(uint32_t)] < 0)
		{
			node->_86B4B0(5);
			params[0x18 / sizeof(uint32_t)] = 0;
		}

		if (found < 0)
		{
			*outSlot = found;
			return;
		}

		int cursor = (int)params[0x18 / sizeof(uint32_t)];
		bool hit = false;
		while (!hit)
		{
			node->_86B4B0(1);
			const uint32_t entryWord = ListElemWord(listWord, cursor);
			uint32_t cacheWord = 0;
			if (Node* const cached = ParamNode(CacheScriptNode, 0x258))
				cacheWord = ParamWord(cached, 0x24);
			bool matched = (entryWord == cacheWord);
			if (!matched)
			{
				node->_86B4B0(1);
				Node* const entryNode = (Node*)(uintptr_t)entryWord;
				const float entryDistance = entryNode ? entryNode->GetLodDistance() - 1.5f : 0.0f;
				float candidateDistance = 0.0f;
				if (Node* const candidate = (Node*)(uintptr_t)(uint32_t)*outSlot)
					candidateDistance = candidate->GetLodDistance();
				matched = (candidateDistance <= entryDistance);
			}
			if (matched)
			{
				hit = true;
				break;
			}
			node->_86B4B0(0);
			++cursor;
			if (cursor >= ListCount(listWord))
				cursor = 0;
			if (cursor == (int)params[0x18 / sizeof(uint32_t)])
			{
				*outSlot = -1;
				return;
			}
		}

		node->_86B4B0(5);
		params[0x18 / sizeof(uint32_t)] = (uint32_t)cursor;
		if (Node* const entryNode = (Node*)(uintptr_t)ListElemWord(listWord, cursor))
			entryNode->TriggerGlobalScript(0x314, nullptr);
		if (thread && thread->HasCallStackRef())
			return;
		node->_86B4B0(1);
		{
			uint32_t buf[3] = {(uint32_t)cursor, 0, listWord};
			ListOp65(0xB, buf, 3);
		}
		node->_86B4B0(5);
		params[0x18 / sizeof(uint32_t)] = (uint32_t)(cursor + 1);
		node->_86B4B0(0);
		if ((int)params[0x18 / sizeof(uint32_t)] >= ListCount(listWord))
		{
			node->_86B4B0(5);
			params[0x18 / sizeof(uint32_t)] = 0;
		}
		*outSlot = cursor;
	}

	//  Purpose: park handler @0x65EA30 (field_60; thread handler for
	//  methods 0x13A/0x13C/0x310/0x311): state 0 adjusts by 1 local;
	//  states 1/2 gate PopFromStackAndSetCurrent(2) when a saved
	//  callstack ref exists, any other state releases. Release drops
	//  one stack word then pops. Park epilogue: state 1, Sleeping
	//  set / SleepRealTime cleared, scene time read (unless already
	//  real-time), sleep until -1.
	static void Handler_65EA30(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

		auto release = [&]()
		{
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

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
					release();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			release();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: detach-chain helper @0x65E940 (called by
	//  State_65EAB0 with a null second argument): loop { pair =
	//  {node word at node+0x44, node word at pairNode+0x34} resolved
	//  under CommonScriptNode via Pair_629A10 (@0x629A10); bail on a
	//  saved callstack ref or a null pair word; journal 0, op 9
	//  {pair0, params+0x04}; journal 1, op 9 {0, params+0x08} }.
	static void Helper_65E940(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		uint32_t pairWord = *(const uint32_t*)((const char*)node + 0x44);
		for (;;)
		{
			uint32_t pair[2] = {0, pairWord};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Pair_629A10(thread, pair);
			if (thread && thread->HasCallStackRef())
				return;
			if (!pair[0])
				return;

			node->_86B4B0(0);
			{
				uint32_t buf[2] = {pair[0], params[0x04 / sizeof(uint32_t)]};
				ListOp65(9, buf, 2);
			}
			node->_86B4B0(1);
			{
				uint32_t buf[2] = {0, params[0x08 / sizeof(uint32_t)]};
				ListOp65(9, buf, 2);
			}

			Node* const pairNode = (Node*)(uintptr_t)pair[0];
			pairWord = pairNode ? *(const uint32_t*)((const char*)pairNode + 0x34) : 0;
			uint32_t pair2[2] = {0, pairWord};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Pair_629A10(thread, pair2);
			if (thread && thread->HasCallStackRef())
				return;
			if (!pair2[0])
				return;
			pairWord = pair2[0];
		}
	}

	//  Purpose: paired state for method 0x13A (@0x65EAB0, objdump):
	//  Helper_65E940(thread, 0); Decrease tail.
	static void State_65EAB0(ScriptThread* thread, void*)
	{
		Helper_65E940(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x65EAD0, objdump):
	//  local0 = 0 (journal 1). Loop over the params+0x08 list
	//  (journal 1 each): skip null/untagged entries; for tagged
	//  ones journal 1, erase op 0xB {i, 0, list08}, journal 0, fire
	//  0x67 on the params+0x04 entry (saved-callstack bail), journal
	//  0, SetParent(current node) on it (@0x88E9A0). Second loop
	//  over params+0x04 (journal 0): SetParent on tagged entries.
	//  Then filter params+0x0C (journal 2) and params+0x10
	//  (journal 3) through the @0x62F430 reverse list-filter pair
	//  helper, Deleting the old list word (@0x8718D0) and storing
	//  the filtered clone. Decrease tail.
	static void State_65EAD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto local = [&](int index) -> int& { return thread->StackSlotAt(localOffset + (unsigned int)index); };

		const uint32_t listA = params[0x08 / sizeof(uint32_t)];
		const uint32_t listB = params[0x04 / sizeof(uint32_t)];

		local(0) = 0;
		node->_86B4B0(1);
		while (local(0) < ListCount(listA))
		{
			node->_86B4B0(1);
			const uint32_t entryWord = ListElemWord(listA, local(0));
			if (entryWord != 0)
			{
				node->_86B4B0(1);
				Node* const entryNode = (Node*)(uintptr_t)entryWord;
				if (entryNode->GetIsTaggedForUnload())
				{
					node->_86B4B0(1);
					{
						uint32_t buf[3] = {(uint32_t)local(0), 0, listA};
						ListOp65(0xB, buf, 3);
					}
					node->_86B4B0(0);
					if (Node* const other = (Node*)(uintptr_t)ListElemWord(listB, local(0)))
						other->TriggerGlobalScript(0x67, nullptr);
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
					node->_86B4B0(0);
					if (Node* const other = (Node*)(uintptr_t)ListElemWord(listB, local(0)))
						other->SetParent(node);
				}
			}
			++local(0);
			node->_86B4B0(1);
		}

		local(0) = 0;
		node->_86B4B0(0);
		while (local(0) < ListCount(listB))
		{
			node->_86B4B0(0);
			const uint32_t entryWord = ListElemWord(listB, local(0));
			if (entryWord != 0)
			{
				node->_86B4B0(0);
				Node* const entryNode = (Node*)(uintptr_t)entryWord;
				if (entryNode->GetIsTaggedForUnload())
				{
					node->_86B4B0(0);
					entryNode->SetParent(node);
				}
			}
			++local(0);
			node->_86B4B0(0);
		}

		auto filterParam = [&](const int off, const uint32_t marker)
		{
			node->_86B4B0(marker);
			uint32_t pair[2] = {0, params[off / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			node->_86B4B0(marker);
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
				listType->Delete((char*)&params[off / sizeof(uint32_t)]);
			params[off / sizeof(uint32_t)] = pair[0];
		};
		filterParam(0x0C, 2);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		filterParam(0x10, 3);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x310 (@0x65EDB0, objdump):
	//  local0 = 0 (journal 1). Loop over the params+0x08 list
	//  (journal 1): when the entry word equals the saved local0
	//  word, journal 1, erase op 0xB {i, 0, list08}, journal 0,
	//  SetParent(current node) on the params+0x04 entry, journal 0,
	//  fire 0x67 on it (saved-callstack bail to the Decrease tail);
	//  otherwise just advance. Decrease tail.
	static void State_65EDB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto local = [&](int index) -> int& { return thread->StackSlotAt(localOffset + (unsigned int)index); };

		const uint32_t listA = params[0x08 / sizeof(uint32_t)];
		const uint32_t listB = params[0x04 / sizeof(uint32_t)];

		local(0) = 0;
		node->_86B4B0(1);
		while (local(0) < ListCount(listA))
		{
			node->_86B4B0(1);
			const uint32_t entryWord = ListElemWord(listA, local(0));
			if (entryWord == (uint32_t)local(0))
			{
				node->_86B4B0(1);
				{
					uint32_t buf[3] = {(uint32_t)local(0), 0, listA};
					ListOp65(0xB, buf, 3);
				}
				node->_86B4B0(0);
				if (Node* const other = (Node*)(uintptr_t)ListElemWord(listB, local(0)))
					other->SetParent(node);
				node->_86B4B0(0);
				if (Node* const other = (Node*)(uintptr_t)ListElemWord(listB, local(0)))
					other->TriggerGlobalScript(0x67, nullptr);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				node->_86B4B0(1);
			}
			else
			{
				++local(0);
			}
			node->_86B4B0(1);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: LOD refresh walker @0x65F2E0 (installed by
	//  State_65F8C0; jump table states 0..9, locals: 0 = index,
	//  1 = remaining count, 2 = entity candidate, 3 = chosen slot).
	//  State 0 adjusts by 4 locals, params+0x14 = 1 (journal 4),
	//  gates pop(9); walks the params+0x10 list backwards
	//  (journal 3): ForceLodCalculation on each entry, gates
	//  pop(1)/pop(2)/pop(3); when its LOD distance (@0x493F70) is
	//  positive and property 1 is set with property 0x1DD present
	//  (@0x86A6A0), Helper_65F0B0 picks a slot; a non-negative pick
	//  erases op 4 {index, 0, list10} (journal 3) and attaches via
	//  Helper_65EF20. Then walks params+0x0C (journal 2, gates
	//  pop(4)/pop(5)/pop(6)): first/last entry by params+0x1C,
	//  same LOD/property test, op 4 erase, Helper_65EF20; on no
	//  pick with params+0x1C clear, op 4 {0,0,list0C} and op 9
	//  {entry, list0C}. Advances local0 (journal 6, params+0x1C = 0,
	//  journal 2) up to six times. When the list is exhausted:
	//  journal 4, params+0x14 = 0, reinstall Local_65F2E0 in phase
	//  -1 (@0x48CDF0, null state), gate pop(7); otherwise parks in
	//  state 8 with a frame wait. Release drops four stack words
	//  then pops.
	static void Local_65F2E0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto local = [&](int index) -> int& { return thread->StackSlotAt(localOffset + (unsigned int)index); };

		auto gate = [&](int words) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(words);
			if (r == -1)
				return -1;
			if (r == 1)
				return 1;
			return 0;
		};
		auto gated = [&](int words) -> bool
		{
			//  true = caller should return (1 = plain return handled
			//  by the release inside when -1).
			const int r = gate(words);
			if (r == 1)
			{
				return true;
			}
			if (r == -1)
			{
				for (int i = 0; i < 4; ++i)
					thread->DecrementStackSize();
				thread->PopFromCallstack();
				return true;
			}
			return false;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(4);
			ScriptThread::CurrentScriptNode = node;
			params[0x14 / sizeof(uint32_t)] = 1;
			node->_86B4B0(4);
			break;
		case 8:
		case 9:
			if (gated(9))
				return;
			break;
		default:
			break;
		}

		ScriptThread::CurrentScriptNode = node;
		local(0) = 0;
		node->SetScriptPriority(2);
		node->_86B4B0(3);
		{
			const uint32_t listWord = params[0x10 / sizeof(uint32_t)];
			local(1) = ListCount(listWord);
		}

		while (local(1) > 0)
		{
			node->_86B4B0(3);
			--local(1);
			{
				const uint32_t listWord = params[0x10 / sizeof(uint32_t)];
				local(2) = (int)ListElemWord(listWord, local(1));
			}
			if (Node* const entry = (Node*)(uintptr_t)(uint32_t)local(2))
				entry->ForceLodCalculation();
			if (gated(1))
				return;

			local(3) = -1;
			if (Node* const entry = (Node*)(uintptr_t)(uint32_t)local(2))
			{
				if (entry->GetLodDistance() > 0.0f)
				{
					int propWord = 0;
					PollWord_869E80(entry, 1, propWord);
					if (propWord != 0)
					{
						uint32_t prop1DD = 0;
						((Node*)(uintptr_t)propWord)->GetScriptEntityPropertyValue(0x1DD, (uint8_t*)&prop1DD);
						if (entry->GetLodDistance() > 0.0f)
						{
							int slot = local(2);
							ScriptThread::CurrentScriptNode = node;
							Helper_65F0B0(thread, &slot);
							local(3) = slot;
						}
					}
				}
			}
			if (local(3) >= 0)
			{
				node->_86B4B0(3);
				{
					uint32_t buf[3] = {(uint32_t)local(1), 0, params[0x10 / sizeof(uint32_t)]};
					ListOp65(4, buf, 3);
				}
				uint32_t pair[2] = {(uint32_t)local(3), (uint32_t)local(2)};
				ScriptThread::CurrentScriptNode = node;
				Helper_65EF20(thread, pair);
				if (gated(3))
					return;
			}
		}

		//  Second walk over params+0x0C.
		for (;;)
		{
			node->_86B4B0(2);
			const uint32_t listWord = params[0x0C / sizeof(uint32_t)];
			const int count = ListCount(listWord);
			if (count <= 0 || local(0) >= 6)
				break;

			local(3) = -1;
			if (params[0x1C / sizeof(uint32_t)] != 0)
			{
				node->_86B4B0(2);
				node->_86B4B0(2);
				local(2) = (int)ListElemWord(listWord, count - 1);
			}
			else
			{
				node->_86B4B0(2);
				local(2) = (int)ListElemWord(listWord, 0);
			}
			if (Node* const entry = (Node*)(uintptr_t)(uint32_t)local(2))
				entry->ForceLodCalculation();
			if (gated(4))
				return;

			if (Node* const entry = (Node*)(uintptr_t)(uint32_t)local(2))
			{
				if (entry->GetLodDistance() > 0.0f)
				{
					int propWord = 0;
					PollWord_869E80(entry, 1, propWord);
					if (propWord != 0)
					{
						uint32_t prop1DD = 0;
						((Node*)(uintptr_t)propWord)->GetScriptEntityPropertyValue(0x1DD, (uint8_t*)&prop1DD);
						if (entry->GetLodDistance() > 0.0f)
						{
							int slot = local(2);
							ScriptThread::CurrentScriptNode = node;
							Helper_65F0B0(thread, &slot);
							local(3) = slot;
						}
					}
				}
			}

			if (local(3) >= 0)
			{
				if (params[0x1C / sizeof(uint32_t)] == 0)
				{
					node->_86B4B0(2);
					uint32_t buf[3] = {0, 0, listWord};
					ListOp65(4, buf, 3);
				}
				else
				{
					node->_86B4B0(2);
					node->_86B4B0(2);
					uint32_t buf[3] = {(uint32_t)(count - 1), 0, listWord};
					ListOp65(4, buf, 3);
				}
				uint32_t pair[2] = {(uint32_t)local(3), (uint32_t)local(2)};
				ScriptThread::CurrentScriptNode = node;
				Helper_65EF20(thread, pair);
				if (gated(6))
					return;
			}
			else if (params[0x1C / sizeof(uint32_t)] == 0)
			{
				node->_86B4B0(2);
				{
					uint32_t buf[3] = {0, 0, listWord};
					ListOp65(4, buf, 3);
				}
				node->_86B4B0(2);
				{
					uint32_t buf[2] = {(uint32_t)local(2), listWord};
					ListOp65(9, buf, 2);
				}
			}

			node->_86B4B0(6);
			params[0x1C / sizeof(uint32_t)] = 0;
			++local(0);
			node->_86B4B0(2);
			if (local(0) >= count)
				local(0) = 6;
		}

		node->_86B4B0(2);
		if (ListCount(params[0x0C / sizeof(uint32_t)]) > 0)
		{
			thread->GetCurrentStackElement()->m_Current = 8;
			FrameWaitTail(thread);
			return;
		}

		node->_86B4B0(4);
		params[0x14 / sizeof(uint32_t)] = 0;
		thread->StoreMethodInformation(&Local_65F2E0, -1, nullptr,
		                               node, (Scriptbaked*)GlobalScriptsArray[0]);
		if (gated(7))
			return;

		thread->GetCurrentStackElement()->m_Current = 8;
		FrameWaitTail(thread);
	}

	//  Purpose: paired state for method 0x311 (@0x65F8C0, objdump):
	//  args[0] is the candidate word. When zero, just Decrease.
	//  Journal 2, op 7 {args0, params+0x0C}; a result > -1 succeeds
	//  (writes 1 to the out slot). Else journal 3, op 7 {args0,
	//  params+0x10}; > -1 succeeds. Else poll property 0 of the
	//  candidate (@0x869E80): when set, journal 3, op 9 {args0,
	//  params+0x10}; when clear, journal 2, op 9 {args0,
	//  params+0x0C}, journal 6, params+0x1C = 1. When params+0x14
	//  is clear, install the Handler_65EA30/Local_65F2E0 pair in
	//  phase 0 (@0x48CE10) against GlobalScriptsArray[326].
	//  Decrease tail.
	static void State_65F8C0(ScriptThread* thread, void* args)
	{
		uint32_t* const argWords = (uint32_t*)args;
		if (!args || argWords[0] == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		uint32_t outSlot = 0;
		auto listOpResult = [&](const int op, const uint32_t first, const uint32_t second) -> int
		{
			uint32_t buf[2] = {first, second};
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			int result = (int)buf[0];
			if (listType)
			{
				int* pp[2] = {(int*)&buf[0], (int*)&buf[1]};
				listType->PerformOperation(op, pp);
				result = (int)buf[0];
			}
			return result;
		};

		node->_86B4B0(2);
		if (listOpResult(7, argWords[0], params[0x0C / sizeof(uint32_t)]) > -1)
		{
			outSlot = 1;
			argWords[0] = outSlot;
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(3);
		if (listOpResult(7, argWords[0], params[0x10 / sizeof(uint32_t)]) > -1)
		{
			outSlot = 1;
			argWords[0] = outSlot;
			thread->DecreaseStateMessageCount();
			return;
		}

		int polled = 0;
		PollWord_869E80((Node*)(uintptr_t)argWords[0], 0, polled);
		if (polled != 0)
		{
			node->_86B4B0(3);
			listOpResult(9, argWords[0], params[0x10 / sizeof(uint32_t)]);
		}
		else
		{
			node->_86B4B0(2);
			listOpResult(9, argWords[0], params[0x0C / sizeof(uint32_t)]);
			node->_86B4B0(6);
			params[0x1C / sizeof(uint32_t)] = 1;
		}

		if (params[0x14 / sizeof(uint32_t)] == 0)
			thread->StoreMethodInformation(&Handler_65EA30, 0, &Local_65F2E0,
			                               node, (Scriptbaked*)GlobalScriptsArray[326]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("default_loopSoundEmitters", "Folder", false, true);
		inst->AddMember(0x1270, nullptr, 0);
		inst->AddMember(0x1271, nullptr, 0);
		inst->AddMember(0x1272, nullptr, 0);
		inst->AddMember(0x1273, nullptr, 0);
		inst->AddMember(0x1274, (char*)"false", 0);
		inst->AddMember(0x1275, (char*)"0", 0);
		inst->AddMember(0x1276, (char*)"false", 0);
		inst->SetField60(&Handler_65EA30);
		inst->AddMethod(0x13a, &Handler_65EA30, &State_65EAB0);
		inst->AddMethod(0x13c, &Handler_65EA30, &State_65EAD0);
		inst->AddMethod(0x310, &Handler_65EA30, &State_65EDB0);
		inst->AddMethod(0x311, &Handler_65EA30, &State_65F8C0);
		inst->AddLocal(&Handler_65EA30, tINTEGER);
		inst->AddLocal(&Local_65F2E0, tINTEGER);
		inst->AddLocal(&Local_65F2E0, tINTEGER);
		inst->AddLocal(&Local_65F2E0, tEntity);
		inst->AddLocal(&Local_65F2E0, tINTEGER);
		inst->CalculateSize();
		return inst;
	};
};

default_loopSoundEmitters::Create();
