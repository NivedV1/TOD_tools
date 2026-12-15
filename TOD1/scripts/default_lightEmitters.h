//  Ported from TOD-GOG.exe (objdump).
//  Ctor @0x65E770; field_60 @0x65D470; 8 members, 8 methods, 4 locals,
//  9 distinct bodies (Handler_65D470, State_65D530, State_65D7A0,
//  State_65D8C0, State_65DD50, State_65DEE0, State_65E5F0,
//  State_65E620, State_65E6D0) plus unregistered helpers @0x65D3B0,
//  @0x65DA30 and @0x65DBA0.
//  Purpose: default_lightEmitters manages a Folder's light-emitter
//  child lists: params+4 is the working list(entity), params+8 the
//  emitter list and params+0xC the pending list (all Global[65]).
//  Handler_65D470 owns the locals (slot0 entity, slot1 list, slot2
//  entity, slot3 vec3); states move emitters between the lists,
//  reparent them to this node at the origin, reposition them to
//  world spots chosen by the Cache +0x284/+0x288 nodes, and keep
//  params+0x10/params+0x14 as the current emitter records.
class default_lightEmitters : public Scriptbaked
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
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	static DataType* List65Type()
	{
		return (DataType*)GlobalScriptsArray[65];
	}

	//  Purpose: native raw list decode for Global[65] list(entity)
	//  (count = [storage+8] / [type+0x24], element words at
	//  [[storage+4]+4] + elemSize*idx*4), modelled on the port's
	//  std::vector<char> list storage (Neighborhood ListCount copy).
	static int RawListCount65(const uint32_t listWord)
	{
		DataType* const listType = List65Type();
		if (!listType || !listWord || listWord < 0x1000000)
			return 0;
		const int strideWords = *(const int*)((const char*)listType + 0x24);
		if (strideWords <= 0)
			return 0;
		const auto* list = reinterpret_cast<const std::vector<char>*>((uintptr_t)listWord);
		return (int)(list->size() / ((size_t)strideWords * sizeof(uint32_t)));
	}

	static uint32_t RawListElemWord65(const uint32_t listWord, const int index)
	{
		DataType* const listType = List65Type();
		if (!listType || !listWord || listWord < 0x1000000 || index < 0)
			return 0;
		const int strideWords = *(const int*)((const char*)listType + 0x24);
		if (strideWords <= 0)
			return 0;
		auto* list = reinterpret_cast<std::vector<char>*>((uintptr_t)listWord);
		const size_t strideBytes = (size_t)strideWords * sizeof(uint32_t);
		if (((size_t)index + 1) * strideBytes > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * strideBytes);
	}

	//  Purpose: Global[65] list operations used throughout native
	//  (vtable+0x44 PerformOperation): op4 erase-at {index, list},
	//  op9 push_back {value, list}, op11 assign {index, value, list}
	//  (repo pointer-slot convention, Neighborhood copy).
	static void ListErase65(const uint32_t listWord, const int index)
	{
		DataType* const listType = List65Type();
		if (!listType || !listWord)
			return;
		uint32_t word = listWord;
		int idx = index;
		int* pp[2] = {&idx, (int*)&word};
		listType->PerformOperation(4, pp);
	}

	static void ListPush65(const uint32_t listWord, const uint32_t valueWord)
	{
		DataType* const listType = List65Type();
		if (!listType || !listWord)
			return;
		uint32_t word = listWord;
		int* pp[2] = {(int*)(uintptr_t)valueWord, (int*)&word};
		listType->PerformOperation(9, pp);
	}

	static void ListAssign65(const uint32_t listWord, const int index, const uint32_t valueWord)
	{
		DataType* const listType = List65Type();
		if (!listType || !listWord)
			return;
		uint32_t word = listWord;
		int idx = index;
		int* pp[3] = {&idx, (int*)(uintptr_t)valueWord, (int*)&word};
		listType->PerformOperation(11, pp);
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out). Out is
	//  zeroed first (HUD_mission PollWord_869E80 copy).
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: native @0x62E110 flag helper (HUD_countdown copy):
	//  bail when Common params[0x88] is set or target null; else
	//  SetFlags on the target node with (flags & 0xFFE).
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		if (CommonScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: native @0x62E140 flag helper (HUD_countdown copy):
	//  bail when target equals CurrentScriptNode params+0x84,
	//  params+0x88 != 0, or target null; else
	//  SetFlags((flags & 0xFFE) | 1) on the target.
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	//  Purpose: modelled advance step of native @0x629A10 pair
	//  helper (character_animation_ctrl Helper_629A10 copy):
	//  pair[0] = pair[1], or its next sibling when pair[1] is
	//  named "NodeCursor" (@0x9C0204); null input yields 0.
	static void Pair_629A10(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const input = (Node*)(uintptr_t)pair[1];
		if (!input || (uintptr_t)input < 0x1000000)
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

	//  Purpose: emitter-list drain helper @0x65DBA0 (cdecl
	//  (thread, outSlot); called by State_65DD50/State_65DEE0/
	//  State_65E620/State_65E6D0; objdump): journals _86B4B0(0) on
	//  the current node; when the params+4 list is non-empty takes
	//  its first element (journals 0 twice more) and erases it
	//  (op4); otherwise takes the first element of the params+8
	//  list (journals 1 twice), erases it and the params+0xC head
	//  (journals 2 between), and triggers script 0x93 (@0x86A340)
	//  on it, bailing when a saved callstack ref is set. Common
	//  tail: SetParent (@0x88E9A0) the taken node to this node,
	//  SetPos (@0x88D6C0) it to the zero vec [0x9B7084], journal 1,
	//  push it into the params+8 list (op9), journal 2, push 0
	//  into the params+0xC list (op9), and store it through
	//  outSlot. Null-element guards are port-side.
	static void Helper_65DBA0(ScriptThread* thread, uint32_t* outSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !outSlot)
			return;
		uint32_t* const params = node->m_Parameters;
		uint32_t takenWord = 0;

		node->_86B4B0(0);
		if (RawListCount65(params[0x04 / sizeof(uint32_t)]) > 0)
		{
			node->_86B4B0(0);
			takenWord = RawListElemWord65(params[0x04 / sizeof(uint32_t)], 0);
			node->_86B4B0(0);
			ListErase65(params[0x04 / sizeof(uint32_t)], 0);
		}
		else
		{
			node->_86B4B0(1);
			takenWord = RawListElemWord65(params[0x08 / sizeof(uint32_t)], 0);
			node->_86B4B0(1);
			ListErase65(params[0x08 / sizeof(uint32_t)], 0);
			node->_86B4B0(2);
			ListErase65(params[0x0C / sizeof(uint32_t)], 0);
			if (Node* const taken = (Node*)(uintptr_t)takenWord)
				taken->TriggerGlobalScript(0x93, nullptr);
			if (thread && thread->HasCallStackRef())
				return;
		}

		if (Node* const taken = (Node*)(uintptr_t)takenWord)
		{
			taken->SetParent(node);
			taken->SetPos(Vector4f(0.0f, 0.0f, 0.0f, 0.0f));
		}
		node->_86B4B0(1);
		ListPush65(params[0x08 / sizeof(uint32_t)], takenWord);
		node->_86B4B0(2);
		ListPush65(params[0x0C / sizeof(uint32_t)], 0);
		*outSlot = takenWord;
	}

	//  Purpose: emitter-by-value remover helper @0x65DA30 (cdecl
	//  (thread, pair); pair[0] is the match word, called by
	//  State_65E5F0; objdump): journals _86B4B0(2) then (6);
	//  params+0x1C = count(params+0xC list) - 1; walks indices
	//  downwards: journal 2, and on a params+0xC element equal to
	//  pair[0] journals 1, reparents the params+8 element at the
	//  same index to this node (@0x88E9A0), triggers script 0x93
	//  (@0x86A340) on it, bails on a saved callstack ref, then
	//  journals 1/2/0 around erasing both lists at the index and
	//  pushing the element into the params+4 list (op9). Journal
	//  6 after each index. Tail: when params+0x10 == pair[0],
	//  journals _86B4B0(3) and zeroes params+0x10.
	static void Helper_65DA30(ScriptThread* thread, uint32_t* pair)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !pair)
			return;
		uint32_t* const params = node->m_Parameters;
		int& indexRef = *(int*)&params[0x1C / sizeof(uint32_t)];

		node->_86B4B0(2);
		node->_86B4B0(6);
		indexRef = RawListCount65(params[0x0C / sizeof(uint32_t)]) - 1;

		while (indexRef >= 0)
		{
			const int index = indexRef;
			node->_86B4B0(2);
			const uint32_t elemC = RawListElemWord65(params[0x0C / sizeof(uint32_t)], index);
			if (elemC == pair[0])
			{
				node->_86B4B0(1);
				const uint32_t elem8 = RawListElemWord65(params[0x08 / sizeof(uint32_t)], index);
				Node* const elemNode = (Node*)(uintptr_t)elem8;
				if (elemNode)
				{
					elemNode->SetParent(node);
					elemNode->TriggerGlobalScript(0x93, nullptr);
				}
				if (thread && thread->HasCallStackRef())
					return;
				node->_86B4B0(1);
				ListErase65(params[0x08 / sizeof(uint32_t)], index);
				node->_86B4B0(2);
				ListErase65(params[0x0C / sizeof(uint32_t)], index);
				node->_86B4B0(0);
				ListPush65(params[0x04 / sizeof(uint32_t)], elem8);
			}
			node->_86B4B0(6);
			indexRef = index - 1;
		}

		if (params[0x10 / sizeof(uint32_t)] == pair[0])
		{
			node->_86B4B0(3);
			params[0x10 / sizeof(uint32_t)] = 0;
		}
	}

	//  Purpose: child-chain collector helper @0x65D3B0 (cdecl
	//  (thread, 0); called by State_65D7A0; objdump): pair[1] =
	//  node+0x44 (m_FirstChild word); under CommonScriptNode run
	//  Pair_629A10 (@0x629A10, NodeCursor advances to its next
	//  sibling); bail on a saved callstack ref or a zero result.
	//  Loop: journal _86B4B0(0) on the original node, push the
	//  result into the params+4 list (op9), take result+0x34
	//  (m_NextSibling) through Pair_629A10 under CommonScriptNode
	//  again, bail on a saved ref, repeat while non-zero.
	static void Helper_65D3B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node->m_FirstChild};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Pair_629A10(thread, pair);
		uint32_t link = pair[0];
		if (thread->HasCallStackRef() || link == 0)
			return;

		while (link != 0)
		{
			node->_86B4B0(0);
			ListPush65(params[0x04 / sizeof(uint32_t)], link);
			Node* const linkNode = (Node*)(uintptr_t)link;
			const uint32_t nextWord = linkNode ? (uint32_t)(uintptr_t)linkNode->m_NextSibling : 0;
			uint32_t pair2[2] = {0, nextWord};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Pair_629A10(thread, pair2);
			if (thread->HasCallStackRef())
				return;
			link = pair2[0];
		}
	}

	//  Purpose: thread handler @0x65D470 (field_60; thread handler
	//  for all eight methods; objdump): state 0 AdjustStackSize(6)
	//  @48E6A0 and ReturnNew (@0x4C8A50 on Global[65]) the slot1
	//  list local, then parks; states 1/2 gate pop(2) (-1 -> popup
	//  release, 1 -> plain return, no ref/0 -> park); other states
	//  release. Release Deletes (@0x8718D0) slot1, subtracts 6 from
	//  the stack-size word, and pops the callstack. Park epilogue
	//  (state 1, Sleeping set / SleepRealTime clear, scene
	//  time read @48CD00, sleep-until -1).
	static void Handler_65D470(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		DataType* const list65 = List65Type();

		auto release = [&]() {
			if (list65)
				list65->Delete((char*)&thread->CurrentLocalSlot(1)); //  @8718D0
			for (int i = 0; i < 6; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(6);
			if (list65)
				list65->ReturnNew(&thread->CurrentLocalSlot(1)); //  @4C8A50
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

	//  Purpose: paired state for method 0x129 (@0x65E5F0,
	//  objdump): runs Helper_65DA30(thread, {args[0]}) then the
	//  DecreaseStateMessageCount tail (@0x48CD50).
	static void State_65E5F0(ScriptThread* thread, void* args)
	{
		uint32_t pair[1] = {args ? *(const uint32_t*)args : 0};
		Helper_65DA30(thread, pair);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x51E (@0x65E620,
	//  objdump): runs Helper_65DBA0 into slot2; when no saved
	//  callstack ref: reparent slot2 to args[0] node (@0x88E9A0),
	//  journals _86B4B0(2) twice, assigns args[0] over the last
	//  params+0xC list element (op11, count-1), journals
	//  _86B4B0(3) and stores slot2 into params+0x10. Ends with
	//  DecreaseStateMessageCount.
	static void State_65E620(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;

		uint32_t resultWord = 0;
		Helper_65DBA0(thread, &resultWord);
		thread->CurrentLocalSlot(2) = (int)resultWord;
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* const result = (Node*)(uintptr_t)resultWord;
		Node* const argNode = args ? (Node*)(uintptr_t)*(const uint32_t*)args : nullptr;
		if (result)
			result->SetParent(argNode);
		node->_86B4B0(2);
		node->_86B4B0(2);
		const int lastC = RawListCount65(params[0x0C / sizeof(uint32_t)]) - 1;
		ListAssign65(params[0x0C / sizeof(uint32_t)], lastC,
		             args ? *(const uint32_t*)args : 0);
		node->_86B4B0(3);
		params[0x10 / sizeof(uint32_t)] = resultWord;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x51F (@0x65E6D0,
	//  objdump): runs Helper_65DBA0 into slot2; when no saved
	//  callstack ref: SetWorldPos (@0x88E600) slot2 with the args
	//  vec3, bailing on a saved ref, then journals _86B4B0(3) and
	//  stores slot2 into params+0x10. Ends with
	//  DecreaseStateMessageCount.
	static void State_65E6D0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;

		uint32_t resultWord = 0;
		Helper_65DBA0(thread, &resultWord);
		thread->CurrentLocalSlot(2) = (int)resultWord;
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (Node* const result = (Node*)(uintptr_t)resultWord)
		{
			const uint32_t* const argWords = (const uint32_t*)args;
			int posWords[4] = {
				args ? (int)argWords[0] : 0,
				args ? (int)argWords[1] : 0,
				args ? (int)argWords[2] : 0, 0};
			result->SetWorldPos(posWords);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(3);
		params[0x10 / sizeof(uint32_t)] = resultWord;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: element word of the Cache params+0x3D8 storage at a
	//  byte-scaled offset, for State_65DEE0's segments (native:
	//  buffer = [[word+4]+4] with word = CacheParams+0x3D8 word,
	//  word at buffer + [Global65 type+0x24] * scaleBytes where
	//  scaleBytes is 0x114/0x118 by segment; objdump). Guards are
	//  port-side.
	static uint32_t Cache3D8ElemWord(const int scaleBytes)
	{
		const uint32_t word = ParamWord(CacheScriptNode, 0x3D8);
		if (word < 0x1000000)
			return 0;
		const uint32_t inner = *(const uint32_t*)(uintptr_t)(word + 4);
		if (inner < 0x1000000)
			return 0;
		const uint32_t buffer = *(const uint32_t*)(uintptr_t)(inner + 4);
		if (buffer < 0x1000000)
			return 0;
		DataType* const listType = List65Type();
		const int elemSize = listType ? *(const int*)((const char*)listType + 0x24) : 1;
		return *(const uint32_t*)(uintptr_t)(buffer + (uint32_t)(elemSize * scaleBytes));
	}

	//  Purpose: paired state for method 0x25E (@0x65DEE0,
	//  objdump; selector = args[0], args[1] must be non-zero):
	//  every case ends at the DecreaseStateMessageCount tail
	//  (@0x48CD50), bailing there early whenever a saved
	//  callstack ref appears after a segment.
	//   0x12: GetWorldPos (@0x88CA80) of the args[1] node into the
	//     slot3 vec3 local, triggers 0x51F with that vec on this
	//     node (@0x86A340), draws Rand_number (@0x484FA0) and
	//     SetWorldPos (@0x88E600) the Cache params+0x284 node
	//     (rand > 0.5f [0x9B37C8]) or +0x288 node with slot3, runs
	//     _86A250(0x48, {params+0x14, -1}) on it, triggers 0x51E
	//     {args[1]} on this node, Helper_62E110 params+0x10 under
	//     Common, polls property 3 (@0x869E80) on params+0x10,
	//     journals _86B4B0(0xD6) on Cache and triggers 0xE6 with
	//     {Cache3D8 elem at 0x114, -1}, then Helper_65DBA0 into
	//     slot2, SetParent(args[1]), journals 2/2, op11-assigns
	//     args[1] over the last params+0xC element, polls
	//     property 3 on slot2, triggers 0xE6 {elem at 0x118, -1},
	//     and Helper_62E110 params+0x10 again.
	//   0x11: same world-pos/0x51F head and rand branch, then
	//     _86A250(0x48, {params+0x18, -1}) and straight to the tail.
	//   0xB: triggers 0x51E {args[1]}, polls 3 on params+0x10,
	//     journal 0xD6 + 0xE6 {elem 0x114}, Helper_65DBA0 into
	//     slot2, SetParent(args[1]), journals 2/2, op11 args[1],
	//     Helper_62E110 params+0x10, poll 3 on slot2, then the
	//     shared 0x118 tail (poll-word journal + 0xE6).
	//   0xA: triggers 0x51E {args[1]}, Helper_62E110 params+0x10,
	//     poll 3 on params+0x10, then the shared 0x118 tail.
	//  Approximation: the native 0xE6 trigger's `this` comes from
	//  a frame slot not fully recoverable from the slice; the
	//  port triggers on the current node with the same pair.
	static void State_65DEE0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args || !thread)
			return;
		if (*(const uint32_t*)((const char*)args + 4) == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const uint32_t* const argWords = (const uint32_t*)args;
		const uint32_t selector = argWords[0];
		Node* const arg1Node = (Node*)(uintptr_t)argWords[1];

		auto bail = [&]() -> bool {
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return true;
			}
			return false;
		};
		auto triggerE6 = [&](const int scaleBytes) {
			uint32_t pair[2] = {Cache3D8ElemWord(scaleBytes), 0xFFFFFFFFu};
			node->TriggerGlobalScript(0xE6, pair);
		};
		auto journalD6 = [&]() {
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xD6);
		};
		auto pollParams10 = [&]() {
			uint32_t polled = 0;
			PollWord_869E80(ParamNode(node, 0x10), 3, polled);
		};
		auto helper62E110Params10 = [&]() {
			int slot = (int)ParamWord(node, 0x10);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
		};
		auto op11LastC = [&]() {
			const int lastC = RawListCount65(params[0x0C / sizeof(uint32_t)]) - 1;
			ListAssign65(params[0x0C / sizeof(uint32_t)], lastC, argWords[1]);
		};
		auto sharedTail118 = [&]() {
			uint32_t polled = 0;
			PollWord_869E80(ParamNode(node, 0x10), 3, polled);
			journalD6();
			triggerE6(0x118);
		};

		if (selector == 0x12 || selector == 0x11)
		{
			Vector4f worldPos;
			if (arg1Node)
				arg1Node->GetWorldPos(worldPos);
			float& slot3x = *(float*)&thread->CurrentLocalSlot(3);
			float& slot3y = *(float*)&thread->CurrentLocalSlot(4);
			float& slot3z = *(float*)&thread->CurrentLocalSlot(5);
			slot3x = worldPos.x;
			slot3y = worldPos.y;
			slot3z = worldPos.z;
			if (bail())
				return;

			{
				uint32_t pair[3] = {
					*(const uint32_t*)&worldPos.x,
					*(const uint32_t*)&worldPos.y,
					*(const uint32_t*)&worldPos.z};
				node->TriggerGlobalScript(0x51F, pair);
			}
			if (bail())
				return;

			float randBuf = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randBuf);
			Node* const spotNode = (randBuf <= 0.5f)
				? ParamNode(CacheScriptNode, 0x288)
				: ParamNode(CacheScriptNode, 0x284);
			if (spotNode)
			{
				int posWords[4] = {
					(int)*(const uint32_t*)&slot3x,
					(int)*(const uint32_t*)&slot3y,
					(int)*(const uint32_t*)&slot3z, 0};
				spotNode->SetWorldPos(posWords);
			}
			if (bail())
				return;

			if (spotNode)
			{
				uint32_t pair[2] = {
					params[(selector == 0x12 ? 0x14 : 0x18) / sizeof(uint32_t)],
					0xFFFFFFFFu};
				spotNode->_86A250(0x48, pair);
			}
			if (selector == 0x11)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (bail())
				return;

			{
				uint32_t pair[2] = {argWords[1], 0};
				node->TriggerGlobalScript(0x51E, pair);
			}
			if (bail())
				return;
			helper62E110Params10();
			if (bail())
				return;
			pollParams10();
			journalD6();
			triggerE6(0x114);

			uint32_t resultWord = 0;
			Helper_65DBA0(thread, &resultWord);
			thread->CurrentLocalSlot(2) = (int)resultWord;
			if (bail())
				return;
			if (Node* const result = (Node*)(uintptr_t)resultWord)
				result->SetParent(arg1Node);
			node->_86B4B0(2);
			node->_86B4B0(2);
			op11LastC();
			{
				uint32_t polled = 0;
				PollWord_869E80((Node*)(uintptr_t)resultWord, 3, polled);
			}
			journalD6();
			triggerE6(0x118);
			if (bail())
				return;
			helper62E110Params10();
			thread->DecreaseStateMessageCount();
			return;
		}

		if (selector == 0xB)
		{
			{
				uint32_t pair[2] = {argWords[1], 0};
				node->TriggerGlobalScript(0x51E, pair);
			}
			if (bail())
				return;
			pollParams10();
			journalD6();
			triggerE6(0x114);

			uint32_t resultWord = 0;
			Helper_65DBA0(thread, &resultWord);
			thread->CurrentLocalSlot(2) = (int)resultWord;
			if (bail())
				return;
			if (Node* const result = (Node*)(uintptr_t)resultWord)
				result->SetParent(arg1Node);
			node->_86B4B0(2);
			node->_86B4B0(2);
			op11LastC();
			helper62E110Params10();
			if (bail())
				return;
			{
				uint32_t polled = 0;
				PollWord_869E80((Node*)(uintptr_t)resultWord, 3, polled);
			}
			journalD6();
			triggerE6(0x118);
			thread->DecreaseStateMessageCount();
			return;
		}

		if (selector == 0xA)
		{
			{
				uint32_t pair[2] = {argWords[1], 0};
				node->TriggerGlobalScript(0x51E, pair);
			}
			if (bail())
				return;
			helper62E110Params10();
			if (bail())
				return;
			sharedTail118();
			thread->DecreaseStateMessageCount();
			return;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x131 (@0x65DD50,
	//  objdump): Helper_65DBA0 into slot2; when no saved ref:
	//  triggers 0x67 (@0x86A340) on slot2, bails on a saved ref,
	//  SetParent (@0x88E9A0) slot2 to args[1], SetPos (@0x88D6C0)
	//  slot2 to the zero vec [0x9B7084], journals _86B4B0(2)
	//  twice, op11-assigns args[1] over the last params+0xC
	//  element, Helper_62E110 (@0x62E110) on slot2 under
	//  CommonScriptNode, polls property 3 (@0x869E80) on slot2,
	//  and triggers 0xE6 with {args[0], -1}. Ends with
	//  DecreaseStateMessageCount.
	static void State_65DD50(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;
		const uint32_t* const argWords = (const uint32_t*)args;
		const uint32_t arg1Word = args ? argWords[1] : 0;

		uint32_t resultWord = 0;
		Helper_65DBA0(thread, &resultWord);
		thread->CurrentLocalSlot(2) = (int)resultWord;
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* const result = (Node*)(uintptr_t)resultWord;
		if (result)
			result->TriggerGlobalScript(0x67, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (result)
		{
			result->SetParent((Node*)(uintptr_t)arg1Word);
			result->SetPos(Vector4f(0.0f, 0.0f, 0.0f, 0.0f));
		}
		node->_86B4B0(2);
		node->_86B4B0(2);
		const int lastC = RawListCount65(params[0x0C / sizeof(uint32_t)]) - 1;
		ListAssign65(params[0x0C / sizeof(uint32_t)], lastC, arg1Word);

		{
			int slot = (int)resultWord;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		uint32_t polled = 0;
		PollWord_869E80(result, 3, polled);
		uint32_t pair[2] = {args ? argWords[0] : 0, 0xFFFFFFFFu};
		//  Native this for the 0xE6 trigger comes from a frame
		//  slot; the port triggers on the current node (see
		//  State_65DEE0 note).
		node->TriggerGlobalScript(0xE6, pair);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x310 (@0x65D8C0,
	//  objdump): journals _86B4B0(6), zeroes params+0x1C index,
	//  journals _86B4B0(1); loops while index < count(params+8
	//  list): journal 1, and when the params+8 element equals
	//  args[0] reparents args[0] to this node (@0x88E9A0),
	//  journals 1/2/0 around erasing both params+8 and params+0xC
	//  at the index and pushing args[0] into params+4 (op9),
	//  then Helper_62E140 on args[0] under CommonScriptNode,
	//  bailing to the tail on a saved ref; on a mismatch journals
	//  6 and increments. Journal 1 after each step. Ends with
	//  DecreaseStateMessageCount.
	static void State_65D8C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;
		int& indexRef = *(int*)&params[0x1C / sizeof(uint32_t)];
		const uint32_t argWord = args ? *(const uint32_t*)args : 0;

		node->_86B4B0(6);
		indexRef = 0;
		node->_86B4B0(1);

		while (indexRef < RawListCount65(params[0x08 / sizeof(uint32_t)]))
		{
			const int index = indexRef;
			node->_86B4B0(1);
			const uint32_t elem8 = RawListElemWord65(params[0x08 / sizeof(uint32_t)], index);
			if (elem8 == argWord)
			{
				if (Node* const argNode = (Node*)(uintptr_t)argWord)
					argNode->SetParent(node);
				node->_86B4B0(1);
				ListErase65(params[0x08 / sizeof(uint32_t)], index);
				node->_86B4B0(2);
				ListErase65(params[0x0C / sizeof(uint32_t)], index);
				node->_86B4B0(0);
				ListPush65(params[0x04 / sizeof(uint32_t)], argWord);
				{
					int slot = (int)argWord;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot);
				}
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			else
			{
				node->_86B4B0(6);
				indexRef = index + 1;
			}
			node->_86B4B0(1);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x65D530,
	//  objdump): journals _86B4B0(7), zeroes params+0x20 index,
	//  journals _86B4B0(2); loops while index < count(params+0xC
	//  list): journal 2; a zero params+0xC element takes the
	//  params+8 element (slot0, journals 1/1, reparent to this
	//  node @0x88E9A0) and erases both lists at the index pushing
	//  into params+4 (journals 2/0 around the erases/push); a
	//  non-zero element tagged for unload (@0x88D490) does the
	//  same plus triggers 0x93 on it (@0x86A340), bailing on a
	//  saved ref; a live element journals 7 and increments.
	//  Journal 2 after each step. Ends with
	//  DecreaseStateMessageCount.
	static void State_65D530(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;
		int& indexRef = *(int*)&params[0x20 / sizeof(uint32_t)];
		int& slot0 = thread->CurrentLocalSlot(0);

		node->_86B4B0(7);
		indexRef = 0;
		node->_86B4B0(2);

		while (indexRef < RawListCount65(params[0x0C / sizeof(uint32_t)]))
		{
			const int index = indexRef;
			node->_86B4B0(2);
			const uint32_t elemC = RawListElemWord65(params[0x0C / sizeof(uint32_t)], index);
			if (elemC == 0)
			{
				node->_86B4B0(1);
				const uint32_t elem8 = RawListElemWord65(params[0x08 / sizeof(uint32_t)], index);
				slot0 = (int)elem8;
				if (Node* const elemNode = (Node*)(uintptr_t)elem8)
					elemNode->SetParent(node);
				node->_86B4B0(1);
				ListErase65(params[0x08 / sizeof(uint32_t)], index);
				node->_86B4B0(2);
				ListErase65(params[0x0C / sizeof(uint32_t)], index);
				node->_86B4B0(0);
				ListPush65(params[0x04 / sizeof(uint32_t)], elem8);
			}
			else if (Node* const elemCNode = (Node*)(uintptr_t)elemC)
			{
				node->_86B4B0(2);
				if (!elemCNode->GetIsTaggedForUnload())
				{
					node->_86B4B0(7);
					indexRef = index + 1;
				}
				else
				{
					node->_86B4B0(1);
					const uint32_t elem8 = RawListElemWord65(params[0x08 / sizeof(uint32_t)], index);
					slot0 = (int)elem8;
					if (Node* const elemNode = (Node*)(uintptr_t)elem8)
						elemNode->SetParent(node);
					if (Node* const slotNode = (Node*)(uintptr_t)(uint32_t)slot0)
						slotNode->TriggerGlobalScript(0x93, nullptr);
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
					node->_86B4B0(1);
					ListErase65(params[0x08 / sizeof(uint32_t)], index);
					node->_86B4B0(2);
					ListErase65(params[0x0C / sizeof(uint32_t)], index);
					node->_86B4B0(0);
					ListPush65(params[0x04 / sizeof(uint32_t)], (uint32_t)slot0);
				}
			}
			node->_86B4B0(2);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x65D7A0,
	//  objdump): runs Helper_65D3B0(thread, 0); when no saved
	//  callstack ref: journals _86B4B0(0xE2) on the Cache
	//  params+0x408 word node, self-clones (@0x8717D0) the first
	//  word of that word's +4 storage chain into slot1 (Deleting
	//  @0x8718D0 the old slot1 list), journals _86B4B0(4) on this
	//  node and stores slot1's first element word into
	//  params+0x14; journals 0xE2 again, self-clones the element
	//  at index [Global[203] +0x24] of the same storage into
	//  slot1, journals _86B4B0(5) and stores its first element
	//  into params+0x18. Ends with DecreaseStateMessageCount.
	//  Approximation: the native raw storage chains
	//  ([[word+4]+4] buffer) are read literally with port-side
	//  plausible-pointer guards; the self-clone/Delete sequence
	//  follows the database_enemy_speaks Helper_644DE0 idiom.
	static void State_65D7A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = List65Type();
		int& slot1 = thread->CurrentLocalSlot(1);

		Helper_65D3B0(thread, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		auto storageBuffer = [&]() -> uint32_t {
			const uint32_t word = ParamWord(CacheScriptNode, 0x408);
			if (word < 0x1000000)
				return 0;
			const uint32_t inner = *(const uint32_t*)(uintptr_t)(word + 4);
			if (inner < 0x1000000)
				return 0;
			return *(const uint32_t*)(uintptr_t)(inner + 4);
		};
		auto journal408 = [&]() {
			const uint32_t word = ParamWord(CacheScriptNode, 0x408);
			if (word >= 0x1000000)
				((Node*)(uintptr_t)word)->_86B4B0(0xE2);
		};
		auto installClone = [&](const uint32_t handleWord) {
			if (!list65)
				return;
			uint32_t cloned = handleWord;
			list65->Clone((const int*)&cloned, (int*)&cloned); //  @8717D0
			list65->Delete((char*)&slot1); //  @8718D0
			slot1 = (int)cloned;
		};

		journal408();
		{
			const uint32_t buffer = storageBuffer();
			const uint32_t firstWord = buffer >= 0x1000000 ? *(const uint32_t*)(uintptr_t)buffer : 0;
			installClone(firstWord);
		}
		node->_86B4B0(4);
		params[0x14 / sizeof(uint32_t)] = RawListElemWord65((uint32_t)slot1, 0);

		journal408();
		{
			DataType* const type203 = (DataType*)GlobalScriptsArray[203];
			const int elemIndex = type203 ? *(const int*)((const char*)type203 + 0x24) : 0;
			const uint32_t buffer = storageBuffer();
			uint32_t elemWord = 0;
			if (buffer >= 0x1000000 && elemIndex >= 0 && elemIndex < 10000)
				elemWord = *(const uint32_t*)(uintptr_t)(buffer + (uint32_t)elemIndex * sizeof(uint32_t));
			installClone(elemWord);
		}
		node->_86B4B0(5);
		params[0x18 / sizeof(uint32_t)] = RawListElemWord65((uint32_t)slot1, 0);

		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("default_lightEmitters", "Folder", false, false);
		inst->AddMember(0x1277, nullptr, 0);
		inst->AddMember(0x1278, nullptr, 0);
		inst->AddMember(0x1279, nullptr, 0);
		inst->AddMember(0x127a, nullptr, 0);
		inst->AddMember(0x5cb, nullptr, 0);
		inst->AddMember(0x127b, nullptr, 0);
		inst->AddMember(0x84d, nullptr, 0);
		inst->AddMember(0xb29, nullptr, 0);
		inst->SetField60(&Handler_65D470);
		inst->AddMethod(0x129, &Handler_65D470, &State_65E5F0);
		inst->AddMethod(0x131, &Handler_65D470, &State_65DD50);
		inst->AddMethod(0x13a, &Handler_65D470, &State_65D7A0);
		inst->AddMethod(0x13c, &Handler_65D470, &State_65D530);
		inst->AddMethod(0x25e, &Handler_65D470, &State_65DEE0);
		inst->AddMethod(0x310, &Handler_65D470, &State_65D8C0);
		inst->AddMethod(0x51e, &Handler_65D470, &State_65E620);
		inst->AddMethod(0x51f, &Handler_65D470, &State_65E6D0);
		inst->AddLocal(&Handler_65D470, tEntity);
		inst->AddLocal(&Handler_65D470, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_65D470, tEntity);
		inst->AddLocal(&Handler_65D470, tVECTOR);
		inst->CalculateSize();
		return inst;
	};
};

default_lightEmitters::Create();
