class TargetVisibilityCtrl : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: read one parameters word at a byte offset
	//  (null-guarded; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (target_ctrl PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll a vec3 property (@0x869E80 into a zeroed
	//  float[3] buffer) used for the position reads in
	//  Helper_7BA360.
	static void PollVec3_869E80(Node* node, uint32_t propertyIndex, float* out3)
	{
		out3[0] = out3[1] = out3[2] = 0.0f;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)out3);
	}

	//  Purpose: test HasPropertyId (@0x86A130) for a property
	//  id word on a node, returning ga[0] (0 on a null node,
	//  port-side guard; target_system_database precedent).
	static int HasPropId_86A130(Node* node, uint32_t propertyId)
	{
		int ga[2] = {0, (int)propertyId};
		if (node)
			node->HasPropertyId(ga);
		return ga[0];
	}

	//  Purpose: add one script property (@0x869EA0
	//  AddScriptProperty) on a node; null guards are
	//  port-side (target_system_database AddProp_869EA0).
	static void AddProp_869EA0(Node* node, uint32_t propertyIndex, uint32_t value)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, &value);
	}

	//  Purpose: call TriggerGlobalScript (@0x86A340) on a
	//  node when present (port-side null guard).
	static void TriggerGlobal(Node* node, int scriptId)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, nullptr);
	}

	//  Purpose: element size in dwords of a list type
	//  ([type+0x24]); 0 for a null type (port-side guard).
	static int ListElemSizeDwords(DataType* type)
	{
		return type ? *(const int*)((const char*)type + 0x24) : 0;
	}

	//  Purpose: raw list count for a native-layout list
	//  storage word: [storage+8] / elemSizeDwords
	//  (target_system_database RawListCount precedent).
	static int RawListCount(uint32_t storageWord, DataType* type)
	{
		const int elemSize = ListElemSizeDwords(type);
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0)
			return 0;
		//  Port ListType storage is a std::vector<char>* (ReturnNew);
		//  the native [storage+8] word count does not exist here, so
		//  count = size / (elemSize*4) with a heap-plausibility guard.
		const auto* list = (const std::vector<char>*)(uintptr_t)storageWord;
		return (int)(list->size() / ((size_t)elemSize * 4));
	}

	//  Purpose: raw element word at an index in a
	//  native-layout list storage word (buffer =
	//  [[storage+4]+4], slot = buffer + elemSize*index*4,
	//  target_system_database RawListElemWord precedent);
	//  0 when any link is missing (port-side guard).
	static uint32_t RawListElemWord(uint32_t storageWord, int index, DataType* type)
	{
		const int elemSize = ListElemSizeDwords(type);
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0 || index < 0)
			return 0;
		//  Port ListType storage is a std::vector<char>* (see
		//  RawListCount); bounds-checked element word.
		auto* list = (std::vector<char>*)(uintptr_t)storageWord;
		const size_t stride = (size_t)elemSize * 4;
		if (((size_t)index + 1) * stride > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * stride);
	}

	//  Purpose: list(index) lookup of a value word in a
	//  list word via operation 7 on the given list type,
	//  repo pointer-array convention (bd807ca); -1 when
	//  the type/list is missing (port-side guard).
	static int ListIndexOf(DataType* type, uint32_t value, uint32_t listWord)
	{
		int index = -1;
		if (type && listWord)
		{
			int v = (int)value;
			int lw = (int)listWord;
			int* pp[3] = {&index, &v, &lw};
			type->PerformOperation(7, pp);
		}
		return index;
	}

	//  Purpose: erase the element at an index from a list
	//  word via operation 4 on the given list type, repo
	//  pointer-array convention.
	static void ListErase(DataType* type, int index, uint32_t listWord)
	{
		if (type && listWord)
		{
			int lw = (int)listWord;
			int* pp[2] = {&index, &lw};
			type->PerformOperation(4, pp);
		}
	}

	//  Purpose: push_back a value word onto a list word via
	//  operation 9 on the given list type, repo
	//  pointer-array convention, storing the (possibly
	//  relocated) list word back.
	static void ListPushBack(DataType* type, uint32_t value, uint32_t& listWord)
	{
		if (type)
		{
			int lw = (int)listWord;
			int* pp[2] = {(int*)(intptr_t)value, &lw};
			type->PerformOperation(9, pp);
			listWord = (uint32_t)lw;
		}
	}

	//  Purpose: clear a list word in place via operation 3
	//  on the given list type, repo pointer-array convention.
	static void ListClear(DataType* type, uint32_t& listWord)
	{
		if (type && listWord)
		{
			int* pp[1] = {(int*)&listWord};
			type->PerformOperation(3, pp);
		}
	}

	//  Purpose: set list[index] = value via operation 0xB
	//  ([](integer,x)) on the given list type, repo
	//  pointer-array convention (global_prop_list
	//  State_6890B0 precedent).
	static void ListSet(DataType* type, int index, int value, uint32_t listWord)
	{
		if (type && listWord)
		{
			int lw = (int)listWord;
			int* pp[3] = {&index, &value, &lw};
			type->PerformOperation(0xb, pp);
		}
	}

	//  Purpose: the Common node's params+0x84 node word
	//  (the observer/body node passed to Helper_7BA360).
	static Node* Common84Node()
	{
		return ParamNode(CommonScriptNode, 0x84);
	}

	//  Purpose: script-local modelling of the native
	//  StructType ops on the s_entity_pair local
	//  (GlobalScriptsArray[296] at [0xA3BC44]; note
	//  0xA3BC2C would be index 290, ScriptDatabase.cpp):
	//  ReturnNew (@0x87AE70, allocate Size dwords zeroed,
	//  store the buffer pointer into the slot) and
	//  Delete (@0x87AE10, free the buffer; the slot is
	//  NOT nulled, master_control_object_fade_ctrl
	//  FadeStructNew/Delete precedent). The repo
	//  StructType has no ReturnNew, so buffers are
	//  modelled with new uint32_t[] (not observable).
	static uint32_t* PairNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[296];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		slot = (int)(uintptr_t)buf;
		return buf;
	}

	static void PairDelete(int& slot)
	{
		delete[] (uint32_t*)(uintptr_t)(uint32_t)slot;
	}

	//  Purpose: modelled StructType self-clone
	//  (@0x87AD80) of an s_entity_pair word: allocates a
	//  fresh Size-dword buffer copying the source words
	//  (camera_sound_ctrl StructCloneSelf precedent);
	//  a null source yields a zeroed buffer.
	static uint32_t* PairCloneWord(uint32_t sourceWord)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[296];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		const uint32_t* const src = (const uint32_t*)(uintptr_t)sourceWord;
		if (src)
		{
			for (unsigned int i = 0; i < size; ++i)
				buf[i] = src[i];
		}
		return buf;
	}

	//  Purpose: dead helper @0x7B9820 (no caller and no
	//  registration found in the unpacked EXE; kept
	//  decoded for completeness): journals 0xE on the
	//  current node, then sets truth-list element
	//  buf[0] to 0 in the params+0x40 list(truth) via
	//  GlobalScriptsArray[334] operation 0xB.
	static void Helper_7B9820(ScriptThread*, const int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		node->_86B4B0(0xe);
		ListSet((DataType*)GlobalScriptsArray[334], buf[0], 0,
		        node->m_Parameters[0x40 / sizeof(uint32_t)]);
	}

	//  Purpose: park thread handler @0x7B9870 (field_60;
	//  thread handler for methods 0x13A/0x13C; objdump,
	//  cmp/dec chain, no jump table): state 0
	//  AdjustStackSize(4) and StructType ReturnNew
	//  (@0x87AE70) for the slot-1 s_entity_pair local
	//  (type [0xA3BC44] = GlobalScriptsArray[296]) at
	//  contents+LocalOffset*4+4, then the park epilogue.
	//  States 1/2 gate pop(2): -1 -> pop tail, 1 -> plain
	//  return, otherwise park. Pop tail: struct Delete
	//  (@0x87AE10) on slot 1, stack size -= 4, pop the
	//  callstack. Park epilogue: state 1, Sleeping set /
	//  SleepRealTime clear, GetSceneTime, deadline -1
	//  (database_enemy_speaks Handler_644CE0 shape).
	//  Null guards are port-side.
	static void Handler_7B9870(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(4);
			PairNew(thread->CurrentLocalSlot(1));
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
					goto POP_TAIL;
				if (result == 1)
					return;
			}
			break;

		default:
			goto POP_TAIL;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
		return;

	POP_TAIL:
		PairDelete(thread->CurrentLocalSlot(1));
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13C (@0x7B9930,
	//  objdump): refreshes the params+0x28 entity list
	//  through FilterListPairEraseTaggedForUnload
	//  (@62F310) under the Common node (journals 8,
	//  Global65 Delete of the old list, filtered clone
	//  stored; a set saved callstack ref bails to the
	//  Decrease tail); sweeps the params+0x2C
	//  list(s_entity_pair) (Global[370]): each element
	//  is cloned into slot 1 (StructType Clone
	//  @87AD80 / Delete @87AE10), and elements whose
	//  either entity field IsTaggedForUnload
	//  (@88D490) are zeroed (journal 9) and erased
	//  (operation 4); then sweeps params+0x18/params+0x1C
	//  in lockstep: tagged elements (slot 2) are looked
	//  up (operation 7, slot 3), erased from params+0x18
	//  (journals 4/4) and from params+0x1C truth list
	//  (journal 5). Ends with DecreaseStateMessageCount.
	//  Null guards are port-side; raw list accesses
	//  follow the target_system_database precedent.
	static void State_7B9930(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list334 = (DataType*)GlobalScriptsArray[334];
		DataType* const list370 = (DataType*)GlobalScriptsArray[370];

		node->_86B4B0(8);
		{
			uint32_t pair[2] = {0, params[0x28 / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			node->_86B4B0(8);
			if (list65)
				list65->Delete((char*)&params[0x28 / sizeof(uint32_t)]);
			params[0x28 / sizeof(uint32_t)] = pair[0];
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		//  Sweep 1: params+0x2C pair list (slot 0 index,
		//  slot 1 s_entity_pair clone).
		int& indexSlot = thread->CurrentLocalSlot(0);
		indexSlot = 0;
		node->_86B4B0(9);
		int count = RawListCount(params[0x2C / sizeof(uint32_t)], list370);
		while (indexSlot < count)
		{
			node->_86B4B0(9);
			const uint32_t elemWord = RawListElemWord(
				params[0x2C / sizeof(uint32_t)], indexSlot, list370);
			uint32_t* const cloned = PairCloneWord(elemWord);
			PairDelete(thread->CurrentLocalSlot(1));
			thread->CurrentLocalSlot(1) = (int)(uintptr_t)cloned;

			bool tagged = false;
			if (cloned)
			{
				Node* const field0 = (Node*)(uintptr_t)cloned[0];
				if (field0 && field0->GetIsTaggedForUnload())
					tagged = true;
				else
				{
					Node* const field1 = (Node*)(uintptr_t)cloned[1];
					if (field1 && field1->GetIsTaggedForUnload())
						tagged = true;
				}
			}
			if (tagged)
			{
				cloned[0] = 0;
				cloned[1] = 0;
				node->_86B4B0(9);
				ListErase(list370, indexSlot, params[0x2C / sizeof(uint32_t)]);
			}
			else
			{
				++indexSlot;
			}
			node->_86B4B0(9);
			count = RawListCount(params[0x2C / sizeof(uint32_t)], list370);
		}

		//  Sweep 2: params+0x18 entity list with the
		//  params+0x1C truth list (slot 2 element,
		//  slot 3 lookup index).
		indexSlot = 0;
		node->_86B4B0(4);
		count = RawListCount(params[0x18 / sizeof(uint32_t)], list65);
		while (indexSlot < count)
		{
			node->_86B4B0(4);
			const uint32_t elemWord = RawListElemWord(
				params[0x18 / sizeof(uint32_t)], indexSlot, list65);
			thread->CurrentLocalSlot(2) = (int)elemWord;
			Node* const elem = (Node*)(uintptr_t)elemWord;
			if (elem && elem->GetIsTaggedForUnload())
			{
				node->_86B4B0(4);
				const int found = ListIndexOf(list65, elemWord,
					params[0x18 / sizeof(uint32_t)]);
				thread->CurrentLocalSlot(3) = found;
				node->_86B4B0(4);
				ListErase(list65, found, params[0x18 / sizeof(uint32_t)]);
				node->_86B4B0(5);
				ListErase(list334, found, params[0x1C / sizeof(uint32_t)]);
			}
			else
			{
				++indexSlot;
			}
			node->_86B4B0(4);
			count = RawListCount(params[0x18 / sizeof(uint32_t)], list65);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x201 (@0x7B9BC0,
	//  objdump): when args[0] HasPropertyId(Cache
	//  params+0xCC) and its property 0 is zero, zeroes
	//  (operation 0xB) truth elements in the
	//  params+0x38 list(list(truth)) entries addressed
	//  by property 0x2C and by slot 2 (journals 0xC,
	//  slot 2 = 0..params+0x14-1); unregisters args[0]
	//  from params+0x18 (journal 4, erase op 4, journal
	//  5 erase from params+0x1C, journal 7 params+0x24
	//  = 0, slot 3 = lookup), similarly from params+0x28
	//  (journal 8); then, when args[0] property 6 leads
	//  to a node whose property 0x1A > -1, journals 0xE
	//  and zeroes that index in params+0x40.
	//  Ends with DecreaseStateMessageCount. Null guards
	//  are port-side.
	static void State_7B9BC0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !args)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list248 = (DataType*)GlobalScriptsArray[248];
		DataType* const list334 = (DataType*)GlobalScriptsArray[334];
		Node* const arg0 = (Node*)(uintptr_t)*(const uint32_t*)args;

		const int hasNode = HasPropId_86A130(arg0, ParamWord(CacheScriptNode, 0xCC));
		if (hasNode != 0)
		{
			uint32_t poll0 = 0;
			PollWord_869E80(arg0, 0, poll0);
			if (poll0 == 0)
			{
				int& indexSlot = thread->CurrentLocalSlot(2);
				indexSlot = 0;
				const int limit = (int)params[0x14 / sizeof(uint32_t)] - 1;
				if (limit >= 0)
				{
					for (;;)
					{
						node->_86B4B0(0xc);
						uint32_t idxA = 0;
						PollWord_869E80(arg0, 0x2c, idxA);
						const uint32_t elemA = RawListElemWord(
							params[0x38 / sizeof(uint32_t)], indexSlot, list248);
						ListSet(list334, (int)idxA, 0, elemA);

						node->_86B4B0(0xc);
						uint32_t idxB = 0;
						PollWord_869E80(arg0, 0x2c, idxB);
						const uint32_t elemB = RawListElemWord(
							params[0x38 / sizeof(uint32_t)], (int)idxB, list248);
						ListSet(list334, indexSlot, 0, elemB);

						++indexSlot;
						if (indexSlot > limit)
							break;
					}
				}
			}
		}

		node->_86B4B0(4);
		const int found18 = ListIndexOf(list65, (uint32_t)(uintptr_t)arg0,
			params[0x18 / sizeof(uint32_t)]);
		thread->CurrentLocalSlot(3) = found18;
		if (found18 > -1)
		{
			node->_86B4B0(4);
			ListErase(list65, found18, params[0x18 / sizeof(uint32_t)]);
			node->_86B4B0(5);
			ListErase(list334, found18, params[0x1C / sizeof(uint32_t)]);
			node->_86B4B0(7);
			params[0x24 / sizeof(uint32_t)] = 0;
		}

		node->_86B4B0(8);
		const int found28 = ListIndexOf(list65, (uint32_t)(uintptr_t)arg0,
			params[0x28 / sizeof(uint32_t)]);
		thread->CurrentLocalSlot(3) = found28;
		if (found28 > -1)
		{
			node->_86B4B0(8);
			ListErase(list65, found28, params[0x28 / sizeof(uint32_t)]);
		}

		uint32_t prop6 = 0;
		PollWord_869E80(arg0, 6, prop6);
		if (prop6 != 0)
		{
			uint32_t prop1A = 0;
			PollWord_869E80((Node*)(uintptr_t)prop6, 0x1a, prop1A);
			if ((int)prop1A > -1)
			{
				uint32_t prop6b = 0;
				PollWord_869E80(arg0, 6, prop6b);
				uint32_t value = 0;
				PollWord_869E80((Node*)(uintptr_t)prop6b, 0x1a, value);
				node->_86B4B0(0xe);
				ListSet(list334, (int)value, 0, params[0x40 / sizeof(uint32_t)]);
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: modelled advance step of the native
	//  @0x629A10 pair helper (SecuROM-thunked entry;
	//  plaintext continuation @0x629A2C): the pair input
	//  node is returned unchanged, unless its name is
	//  "NodeCursor" (@0x9C0204), in which case its next
	//  sibling is returned. Used by Helper_7B9EC0 under
	//  a temporary Common-node swap (Pedestriansystem
	//  Helper_795CD0 precedent for the walk shape).
	static uint32_t AdvanceNode_629A10(uint32_t inputWord)
	{
		Node* const input = (Node*)(uintptr_t)inputWord;
		if (!input)
			return 0;
		const char* const name = input->GetName();
		if (name)
		{
			const char* cursor = "NodeCursor";
			int i = 0;
			while (name[i] && cursor[i] && name[i] == cursor[i])
				++i;
			if (name[i] == '\0' && cursor[i] == '\0')
				return (uint32_t)(uintptr_t)input->m_NextSibling;
		}
		return inputWord;
	}

	//  Purpose: script-local init helper @0x7B9EC0
	//  (cdecl (thread, 0); called by State_7BC550,
	//  objdump): builds a temporary empty list(truth)
	//  (Global[334] ReturnNew @4C8A50), journals 0xA,
	//  journals 0xD and zeroes params+0x30, clears
	//  params+0x3C (list(entity), journal 0xE next) and
	//  params+0x40 (list(truth)); walks the first-child
	//  chain through AdvanceNode_629A10 (Common-node
	//  swap per advance): the first result is stored
	//  at params+0x44 (journal 0xF), subsequent results
	//  are push_back'd onto params+0x3C (journal 0xD
	//  each) with a 0 pushed onto params+0x40
	//  (journal 0xE each), gated on the thread saved
	//  callstack ref after each advance; then journals
	//  3, sets params+0x14 = 8, and builds 8 entries
	//  in params+0x38 (list(list(truth)) Global[248]):
	//  per entry the temp truth list is cleared
	//  (operation 3) and filled with 1s (operation 9,
	//  8 times), journalled 0xC and push_back'd. The
	//  temp list is Deleted (@8718D0) on exit.
	//  Null guards are port-side.
	static void Helper_7B9EC0(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list248 = (DataType*)GlobalScriptsArray[248];
		DataType* const list334 = (DataType*)GlobalScriptsArray[334];

		uint32_t emptyTruth = 0;
		if (list334)
			list334->ReturnNew(&emptyTruth);

		node->_86B4B0(0xa);
		node->_86B4B0(0xd);
		params[0x30 / sizeof(uint32_t)] = 0;
		ListClear(list65, params[0x3C / sizeof(uint32_t)]);
		node->_86B4B0(0xe);
		ListClear(list334, params[0x40 / sizeof(uint32_t)]);

		auto advance = [&](uint32_t inputWord) -> uint32_t {
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			return AdvanceNode_629A10(inputWord);
		};

		const uint32_t first = advance((uint32_t)(uintptr_t)node->m_FirstChild);
		node->_86B4B0(0xf);
		params[0x44 / sizeof(uint32_t)] = first;
		if (thread && thread->HasCallStackRef())
			goto CLEANUP;

		{
			Node* const firstNode = (Node*)(uintptr_t)first;
			uint32_t result = advance(firstNode
				? (uint32_t)(uintptr_t)firstNode->m_NextSibling : 0);
			if (thread && thread->HasCallStackRef())
				goto CLEANUP;
			while (result != 0)
			{
				node->_86B4B0(0xd);
				ListPushBack(list65, result, params[0x3C / sizeof(uint32_t)]);
				node->_86B4B0(0xe);
				ListPushBack(list334, 0, params[0x40 / sizeof(uint32_t)]);
				Node* const resultNode = (Node*)(uintptr_t)result;
				result = advance(resultNode
					? (uint32_t)(uintptr_t)resultNode->m_NextSibling : 0);
				if (thread && thread->HasCallStackRef())
					goto CLEANUP;
			}
		}

		node->_86B4B0(3);
		params[0x14 / sizeof(uint32_t)] = 8;
		if ((int)params[0x14 / sizeof(uint32_t)] - 1 >= 0)
		{
			for (int outer = 0; outer < 8; ++outer)
			{
				ListClear(list334, emptyTruth);
				for (uint32_t inner = 0; inner < params[0x14 / sizeof(uint32_t)]; ++inner)
					ListPushBack(list334, 1, emptyTruth);
				node->_86B4B0(0xc);
				ListPushBack(list248, emptyTruth, params[0x38 / sizeof(uint32_t)]);
			}
		}

	CLEANUP:
		if (list334)
			list334->Delete((char*)&emptyTruth);
	}

	//  Purpose: script-local helper @0x7BA140 (cdecl
	//  (thread, buf); called by State_7BC1A0, objdump):
	//  searches the params+0x2C list(s_entity_pair)
	//  (Global[370], journals 9 x2 per comparison,
	//  x2 more on the swapped-field retry) for a pair
	//  equal to buf[0..1] in either field order; when
	//  no element matches, journals 9 and push_backs
	//  (operation 9) a fresh s_entity_pair holding
	//  buf[0..1]. The temporary pair (StructType
	//  ReturnNew @87AE70) is Deleted (@87AE10) on
	//  exit. Null guards are port-side; raw list
	//  accesses follow the target_system_database
	//  precedent (see State_7B9930).
	static void Helper_7BA140(ScriptThread* thread, const uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list370 = (DataType*)GlobalScriptsArray[370];
		(void)thread;

		int pairSlotInt = 0;
		uint32_t* const pairBuf = PairNew(pairSlotInt);
		node->_86B4B0(9);
		const int count = RawListCount(params[0x2C / sizeof(uint32_t)], list370);
		bool found = false;
		for (int index = 0; index < count && !found; ++index)
		{
			node->_86B4B0(9);
			node->_86B4B0(9);
			uint32_t* const elem = (uint32_t*)(uintptr_t)RawListElemWord(
				params[0x2C / sizeof(uint32_t)], index, list370);
			if (elem && elem[0] == buf[0] && elem[1] == buf[1])
			{
				found = true;
				break;
			}
			node->_86B4B0(9);
			node->_86B4B0(9);
			uint32_t* const elem2 = (uint32_t*)(uintptr_t)RawListElemWord(
				params[0x2C / sizeof(uint32_t)], index, list370);
			if (elem2 && elem2[0] == buf[1] && elem2[1] == buf[0])
				found = true;
		}
		if (!found)
		{
			if (pairBuf)
			{
				pairBuf[0] = buf[0];
				if (pairBuf)
					pairBuf[1] = buf[1];
			}
			node->_86B4B0(9);
			ListPushBack(list370, (uint32_t)(uintptr_t)pairBuf,
			             params[0x2C / sizeof(uint32_t)]);
		}
		PairDelete(pairSlotInt);
	}

	//  Purpose: script-local helper @0x7BA2A0 (cdecl
	//  (thread, outSlot); called by State_7BBBC0,
	//  objdump): journals 0xD, scans the params+0x40
	//  truth list (journals 0xE per element, raw
	//  Global[334] elements) for the first zero entry
	//  (count from params+0x3C entity list); on a hit
	//  journals 0xE, sets that entry to 1 (operation
	//  0xB) and stores the index to *outSlot; when no
	//  entry is free (or the list is empty) stores -1.
	//  Journals 0xD at each advance. Null guards are
	//  port-side.
	static void Helper_7BA2A0(ScriptThread* thread, int* outSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!outSlot)
			return;
		if (!node || !node->m_Parameters)
		{
			*outSlot = -1;
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list334 = (DataType*)GlobalScriptsArray[334];
		(void)thread;

		node->_86B4B0(0xd);
		int count = RawListCount(params[0x3C / sizeof(uint32_t)], list65);
		for (int index = 0; index < count; ++index)
		{
			node->_86B4B0(0xe);
			const uint32_t truth = RawListElemWord(
				params[0x40 / sizeof(uint32_t)], index, list334);
			if (truth == 0)
			{
				node->_86B4B0(0xe);
				ListSet(list334, index, 1, params[0x40 / sizeof(uint32_t)]);
				*outSlot = index;
				return;
			}
			node->_86B4B0(0xd);
		}
		*outSlot = -1;
	}

	//  Purpose: visibility helper @0x7BA360 (SecuROM
	//  thunk entry `jmp *[0x12AEE00]`; plaintext body
	//  @0x7BA366-@0x7BB32B ported here as a structural
	//  skeleton, see below; (thread, buf) cdecl, buf[0]
	//  = subject node, buf[1] = observer node):
	//  faithful gates -- IsDisabled (@88C8D0) on buf[0]
	//  then buf[1]: either disabled journals 0xB and
	//  zeroes params+0x34, then returns. The subject
	//  position is read through the property 6 -> 4
	//  -> 4 chain (@0x869E80), the intermediate node
	//  is TriggerGlobalScript 0x2CD (@0x86A340, gated
	//  on the thread saved callstack ref), its Y is
	//  raised by 0.25 ([0x9B6AE0]); the observer
	//  position likewise, or via GetWorldPos
	//  (@0x88CA80) when the intermediate lacks
	//  HasPropertyId(Cache params+0xD0). The native
	//  SSE/x87 middle (@0x7BA75A-@0x7BB2F0: distance
	//  between the positions, early-outs at
	//  length <= 0.01 ([0x9B342C]) and when
	//  params+0x0C (float) < length, midpoint scaling
	//  by 0.5 ([0x9B37C8]), then an occlusion sweep
	//  over params+0x3C with TriggerScript
	//  0x3A/0x45/0x46 (@0x86A2B0), a SetWorldOrient
	//  (@0x88DB20) via Helper_629AD0 and a property
	//  0xF3 setter (@0x86A6C0)) is DOCUMENTED here as
	//  a skeleton: only the two distance early-outs
	//  (which journal 0xB and store the still-zero
	//  result into params+0x34) and the result-flag
	//  preset to 1 before the sweep are reproduced;
	//  the occlusion sweep itself is omitted, so a
	//  clear path stores 1 at params+0x34 (the sweep
	//  trigger at @0x7BB2F0 can clear it natively).
	//  Final: journal 0xB, params+0x34 = result.
	//  Null guards are port-side.
	static void Helper_7BA360(ScriptThread* thread, const uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf || !thread)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const subject = (Node*)(uintptr_t)buf[0];
		Node* const observer = (Node*)(uintptr_t)buf[1];

		bool disabled = false;
		if (subject)
			subject->IsDisabled(&disabled);
		if (disabled)
		{
			node->_86B4B0(0xb);
			params[0x34 / sizeof(uint32_t)] = 0;
			return;
		}
		disabled = false;
		if (observer)
			observer->IsDisabled(&disabled);
		if (disabled)
		{
			node->_86B4B0(0xb);
			params[0x34 / sizeof(uint32_t)] = 0;
			return;
		}

		//  Subject chain: prop6 -> prop4 node, trigger
		//  0x2CD on it, then prop4 vec3 (+0.25 Y).
		float posA[3] = {0.0f, 0.0f, 0.0f};
		{
			uint32_t mid1 = 0, mid2 = 0;
			PollWord_869E80(subject, 6, mid1);
			PollWord_869E80((Node*)(uintptr_t)mid1, 4, mid2);
			TriggerGlobal((Node*)(uintptr_t)mid2, 0x2cd);
			if (thread->HasCallStackRef())
				return;
			PollWord_869E80(subject, 6, mid1);
			PollWord_869E80((Node*)(uintptr_t)mid1, 4, mid2);
			PollVec3_869E80((Node*)(uintptr_t)mid2, 4, posA);
			posA[1] += 0.25f;
		}

		//  Observer chain: same, with the
		//  HasPropertyId(Cache+0xD0) branch.
		float posB[3] = {0.0f, 0.0f, 0.0f};
		{
			uint32_t mid1 = 0, mid2 = 0;
			PollWord_869E80(observer, 6, mid1);
			PollWord_869E80((Node*)(uintptr_t)mid1, 4, mid2);
			TriggerGlobal((Node*)(uintptr_t)mid2, 0x2cd);
			if (thread->HasCallStackRef())
				return;
			const int has = HasPropId_86A130((Node*)(uintptr_t)mid2,
				ParamWord(CacheScriptNode, 0xD0));
			if (has != 0)
			{
				PollVec3_869E80((Node*)(uintptr_t)mid2, 4, posB);
				posB[1] += 0.25f;
			}
			else if (mid2)
			{
				Vector4f worldPos;
				((Node*)(uintptr_t)mid2)->GetWorldPos(worldPos);
				const float* const wf = (const float*)&worldPos;
				posB[0] = wf[0];
				posB[1] = wf[1];
				posB[2] = wf[2];
				if (thread->HasCallStackRef())
					return;
			}
		}

		//  Distance early-outs (SSE @0x7BA75A-@0x7BA8FD).
		const float dx = posB[0] - posA[0];
		const float dy = posB[1] - posA[1];
		const float dz = posB[2] - posA[2];
		const float length = sqrtf(dx * dx + dy * dy + dz * dz);
		const float maxDist = *(const float*)&params[0x0C / sizeof(uint32_t)];
		if (length <= 0.01f || maxDist < length)
		{
			node->_86B4B0(0xb);
			params[0x34 / sizeof(uint32_t)] = 0;
			return;
		}

		//  Occlusion sweep omitted (documented
		//  skeleton above); native presets the
		//  result flag to 1 before it.
		node->_86B4B0(0xb);
		params[0x34 / sizeof(uint32_t)] = 1;
	}

	//  Purpose: main thread handler @0x7BB330 (thread
	//  handler for methods 0x1F6/0x201/0x2CE/0x2E0;
	//  jump table @0x7BBB84 verified from the exe:
	//  [0]=@7BB363, [1]=[2]=@7BB392, [3]=@7BBA22,
	//  [4]=[5]=@7BB3C0, [6]=[7]=@7BB3E6, [8]=@7BB5B3,
	//  [9]=@7BB77C, [10]=[11]=@7BB8E5; state > 11 ->
	//  stack size -= 13 + pop). 13 locals (slots:
	//  0 truth, 1-3 int, 4 truth, 5-7 entity, 8-12 int):
	//  state 0 AdjustStackSize(13) (0x48E6A0, imm 0xD)
	//  and SetScriptPriority(2) (@4A0C40) on the node,
	//  then the @7BB907 epilogue. States 1/2 gate
	//  pop(2), 4/5 gate pop(5), 6/7 gate pop(7), 10/11
	//  gate pop(11) into that epilogue; state 3 gates
	//  pop(3) into the @7BBA44 block; state 8 gates
	//  pop(8) into the @7BB5D5 tail; state 9 gates
	//  pop(9) into the @7BB79E tail. Gate -1 pops
	//  (stack size -= 13, PopFromCallstack), gate 1
	//  returns plain, no saved ref proceeds. The
	//  @7BB907 epilogue, @7BB408 main block, @7BB65F
	//  candidate scan and @7BB77C/@7BB83E loop are
	//  decoded in their blocks below (Helper_7BA360
	//  visibility calls included); frame-wait
	//  epilogues set state 6 (@7BB754 when
	//  params+0x48 > 0), 10 (@7BB636), 1 (@7BBB46) or
	//  4 (@7BBB3A) with SetFrameWait by
	//  SceneTimeSynced ([0x10000000] test).
	static void Handler_7BB330(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list248 = (DataType*)GlobalScriptsArray[248];
		DataType* const list290 = (DataType*)GlobalScriptsArray[290];
		DataType* const list334 = (DataType*)GlobalScriptsArray[334];
		DataType* const list370 = (DataType*)GlobalScriptsArray[370];

		int result = 0;
		int count = 0;
		uint32_t elemWord = 0;
		uint32_t* elemBuf = nullptr;
		uint32_t pollVal = 0;
		uint32_t buf[3] = {0, 0, 0};
		bool disabled = false;

		auto frameWait = [&]() {
			thread->SetFrameWait(thread->IsSceneTimeSynced()
				? Scene::TotalFrames + 1
				: Scene::NewFrameNumber + 1);
		};
		auto gate = [&](int index) -> int {
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(index) : 0;
		};

		switch ((int)thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(13);
			node->SetScriptPriority(2);
			goto EPILOGUE_S;

		case 1:
		case 2:
			result = gate(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
			goto EPILOGUE_S;

		case 3:
			goto GATE3;

		case 4:
		case 5:
			result = gate(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
			goto MAIN_A;

		case 6:
		case 7:
			result = gate(7);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
			goto MAIN_A;

		case 8:
			goto GATE8;

		case 9:
			goto GATE9;

		case 10:
		case 11:
			result = gate(11);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
			goto EPILOGUE_S;

		default:
			goto POP_EXIT;
		}

	MAIN_A:
		//  params+0x48 > 0 parks at state 6 (@7BB754);
		//  otherwise scan params+0x28 entities.
		if ((int)params[0x48 / sizeof(uint32_t)] > 0)
		{
			thread->GetCurrentStackElement()->m_Current = 6;
			frameWait();
			return;
		}
		node->_86B4B0(0xa);
		node->_86B4B0(8);
		params[0x30 / sizeof(uint32_t)] = 0;
		count = RawListCount(params[0x28 / sizeof(uint32_t)], list65);
		if (count > 0)
		{
			node->_86B4B0(8);
			thread->CurrentLocalSlot(7) = (int)RawListElemWord(
				params[0x28 / sizeof(uint32_t)], 0, list65);
			//  Erase disabled heads (@7BB487 loop).
			for (;;)
			{
				Node* const head = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(7);
				disabled = false;
				if (head)
					head->IsDisabled(&disabled);
				if (!disabled)
					break;
				node->_86B4B0(8);
				ListErase(list65, 0, params[0x28 / sizeof(uint32_t)]);
				node->_86B4B0(8);
				count = RawListCount(params[0x28 / sizeof(uint32_t)], list65);
				if (count == 0)
				{
					thread->CurrentLocalSlot(7) = 0;
					break;
				}
				node->_86B4B0(8);
				thread->CurrentLocalSlot(7) = (int)RawListElemWord(
					params[0x28 / sizeof(uint32_t)], 0, list65);
			}
			if (thread->CurrentLocalSlot(7) != 0)
			{
				Node* const head = ParamNode(node, 0x28);
				(void)head;
				elemWord = RawListElemWord(params[0x28 / sizeof(uint32_t)], 0, list65);
				node->_86B4B0(4);
				const int found = ListIndexOf(list65, elemWord,
					params[0x18 / sizeof(uint32_t)]);
				thread->CurrentLocalSlot(8) = found;
				if (found > -1)
				{
					node->_86B4B0(7);
					params[0x24 / sizeof(uint32_t)] = 1;
					node->_86B4B0(8);
					buf[0] = elemWord;
					buf[1] = ParamWord(CommonScriptNode, 0x84);
					buf[2] = 0;
					ScriptThread::CurrentScriptNode = node;
					Helper_7BA360(thread, buf);
					goto GATE8;
				}
			}
			goto STATE10;
		}
		//  @7BB65F: candidate scan over params+0x18.
		{
			node->_86B4B0(4);
			count = RawListCount(params[0x18 / sizeof(uint32_t)], list65);
			thread->CurrentLocalSlot(9) = count;
			if (count <= 0)
				goto STATE10;
			if (!((int)params[0x20 / sizeof(uint32_t)] < count))
			{
				node->_86B4B0(6);
				params[0x20 / sizeof(uint32_t)] = 0;
				count = thread->CurrentLocalSlot(9);
			}
			thread->CurrentLocalSlot(10) = 0;
			thread->CurrentLocalSlot(11) = 0;
			node->_86B4B0(4);
			thread->CurrentLocalSlot(7) = (int)RawListElemWord(
				params[0x18 / sizeof(uint32_t)],
				(int)params[0x20 / sizeof(uint32_t)], list65);
			thread->CurrentLocalSlot(12) = 1;
			{
				Node* const cache25C = ParamNode(CacheScriptNode, 0x25C);
				const int cacheVal = (int)ParamWord(cache25C, 0x38);
				if (cacheVal > -1)
				{
					node->_86B4B0(4);
					const uint32_t missionElem = RawListElemWord(
						ParamWord(cache25C, 0x1C), cacheVal, list290);
					const uint32_t* const missionBuf =
						(const uint32_t*)(uintptr_t)missionElem;
					//  Field at element+0x10 (native
					//  mov 0x10(%eax),%ecx).
					uint32_t propNodeWord = 0;
					if (missionBuf)
						propNodeWord = missionBuf[0x10 / sizeof(uint32_t)];
					uint32_t prop1B = 0;
					PollWord_869E80((Node*)(uintptr_t)propNodeWord, 0x1b, prop1B);
					if (prop1B == 1)
						thread->CurrentLocalSlot(12) = 4;
				}
			}
		}
		goto CHECK_TOP;

	GATE9:
		//  State 9 gate (@7BB77C), then the @7BB79E
		//  tail shared with the candidate loop.
		result = gate(9);
		if (result == -1)
			goto POP_EXIT;
		if (result == 1)
			return;
		if (params[0x24 / sizeof(uint32_t)] != 0)
		{
			node->_86B4B0(5);
			ListSet(list334, (int)params[0x20 / sizeof(uint32_t)],
			        (int)params[0x34 / sizeof(uint32_t)],
			        params[0x1C / sizeof(uint32_t)]);
		}
		++thread->CurrentLocalSlot(11);
		goto ADVANCE;

	CHECK_TOP:
		if (thread->CurrentLocalSlot(10) >= thread->CurrentLocalSlot(9) ||
		    thread->CurrentLocalSlot(11) >= thread->CurrentLocalSlot(12))
			goto STATE10;
		{
			Node* const cand = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(7);
			disabled = false;
			if (cand)
				cand->IsDisabled(&disabled);
			const int lod = cand ? (int)cand->GetLod() : 0;
			if (disabled || lod >= 7)
				goto ADVANCE;
			node->_86B4B0(7);
			params[0x24 / sizeof(uint32_t)] = 1;
			buf[0] = (uint32_t)(uintptr_t)cand;
			buf[1] = ParamWord(CommonScriptNode, 0x84);
			buf[2] = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_7BA360(thread, buf);
			goto GATE9;
		}

	ADVANCE:
		node->_86B4B0(6);
		++params[0x20 / sizeof(uint32_t)];
		++thread->CurrentLocalSlot(10);
		node->_86B4B0(4);
		count = RawListCount(params[0x18 / sizeof(uint32_t)], list65);
		if (!((int)params[0x20 / sizeof(uint32_t)] < count))
		{
			node->_86B4B0(6);
			params[0x20 / sizeof(uint32_t)] = 0;
		}
		node->_86B4B0(4);
		thread->CurrentLocalSlot(7) = (int)RawListElemWord(
			params[0x18 / sizeof(uint32_t)],
			(int)params[0x20 / sizeof(uint32_t)], list65);
		goto CHECK_TOP;

	GATE8:
		//  State 8 gate (@7BB5B3) and the @7BB5D5 tail.
		result = gate(8);
		if (result == -1)
			goto POP_EXIT;
		if (result == 1)
			return;
		if (params[0x24 / sizeof(uint32_t)] != 0)
		{
			node->_86B4B0(5);
			ListSet(list334, thread->CurrentLocalSlot(8),
			        (int)params[0x34 / sizeof(uint32_t)],
			        params[0x1C / sizeof(uint32_t)]);
			node->_86B4B0(8);
			ListErase(list65, 0, params[0x28 / sizeof(uint32_t)]);
		}
		goto STATE10;

	EPILOGUE_S:
		//  @7BB907 epilogue (loop restarts here after
		//  an erase of params+0x2C head element 0).
		if ((int)params[0x48 / sizeof(uint32_t)] > 0)
		{
			thread->GetCurrentStackElement()->m_Current = 1;
			frameWait();
			return;
		}
		node->_86B4B0(0xa);
		node->_86B4B0(9);
		params[0x30 / sizeof(uint32_t)] = 0;
		count = RawListCount(params[0x2C / sizeof(uint32_t)], list370);
		if (count <= 0)
		{
			thread->GetCurrentStackElement()->m_Current = 4;
			frameWait();
			return;
		}
		node->_86B4B0(9);
		elemWord = RawListElemWord(params[0x2C / sizeof(uint32_t)], 0, list370);
		elemBuf = (uint32_t*)(uintptr_t)elemWord;
		thread->CurrentLocalSlot(5) = elemBuf ? (int)elemBuf[0] : 0;
		node->_86B4B0(9);
		elemWord = RawListElemWord(params[0x2C / sizeof(uint32_t)], 0, list370);
		elemBuf = (uint32_t*)(uintptr_t)elemWord;
		thread->CurrentLocalSlot(6) = elemBuf ? (int)elemBuf[1] : 0;
		PollWord_869E80((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(5), 0x2c, pollVal);
		if ((int)pollVal == -1)
		{
			node->_86B4B0(9);
			ListErase(list370, 0, params[0x2C / sizeof(uint32_t)]);
			goto EPILOGUE_S;
		}
		PollWord_869E80((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(6), 0x2c, pollVal);
		if ((int)pollVal == -1)
		{
			node->_86B4B0(9);
			ListErase(list370, 0, params[0x2C / sizeof(uint32_t)]);
			goto EPILOGUE_S;
		}
		buf[0] = (uint32_t)thread->CurrentLocalSlot(5);
		buf[1] = (uint32_t)thread->CurrentLocalSlot(6);
		buf[2] = 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_7BA360(thread, buf);
		goto GATE3;

	GATE3:
		//  State 3 gate (@7BBA22) and the @7BBA44
		//  block (also reached from EPILOGUE_S).
		result = gate(3);
		if (result == -1)
			goto POP_EXIT;
		if (result == 1)
			return;
		node->_86B4B0(0xc);
		PollWord_869E80((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(5), 0x2c, pollVal);
		{
			const int idxA = (int)pollVal;
			uint32_t pollB = 0;
			PollWord_869E80((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(6), 0x2c, pollB);
			const uint32_t inner = RawListElemWord(
				params[0x38 / sizeof(uint32_t)], idxA, list248);
			ListSet(list334, (int)pollB,
			        (int)params[0x34 / sizeof(uint32_t)], inner);
		}
		node->_86B4B0(0xc);
		PollWord_869E80((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(6), 0x2c, pollVal);
		{
			const int idxA = (int)pollVal;
			uint32_t pollB = 0;
			PollWord_869E80((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(5), 0x2c, pollB);
			const uint32_t inner = RawListElemWord(
				params[0x38 / sizeof(uint32_t)], idxA, list248);
			ListSet(list334, (int)pollB,
			        (int)params[0x34 / sizeof(uint32_t)], inner);
		}
		node->_86B4B0(9);
		ListErase(list370, 0, params[0x2C / sizeof(uint32_t)]);
		thread->GetCurrentStackElement()->m_Current = 4;
		frameWait();
		return;

	STATE10:
		thread->GetCurrentStackElement()->m_Current = 10;
		frameWait();
		return;

	POP_EXIT:
		for (int i = 0; i < 13; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x1F6 (@0x7BBBC0,
	//  objdump): zeroes slot 0, then when args[0]
	//  HasPropertyId(Cache params+0xCC) and its
	//  property 0 is zero sets slot 0 = 1; when slot 0
	//  is zero registers args[0] (journals 4/5/7,
	//  push_back onto params+0x18/params+0x1C with 0,
	//  params+0x24 = 0); otherwise polls args[0]
	//  property 0x2C -- negative values are reset via
	//  AddScriptProperty to params+0x10 (journal 2,
	//  params+0x10 clamped against params+0x14).
	//  Finally Helper_7BA2A0 finds a free truth index
	//  (stored via AddScriptProperty 0x1A on the
	//  property-6 node), and -- ungated on the thread
	//  saved callstack ref -- adds property 0x1B = -100
	//  on the property-6 node. Ends with
	//  DecreaseStateMessageCount. Null guards port-side.
	static void State_7BBBC0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !args)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list334 = (DataType*)GlobalScriptsArray[334];
		Node* const arg0 = (Node*)(uintptr_t)*(const uint32_t*)args;
		int& slot0 = thread->CurrentLocalSlot(0);
		slot0 = 0;

		const int hasNode = HasPropId_86A130(arg0, ParamWord(CacheScriptNode, 0xCC));
		if (hasNode != 0)
		{
			uint32_t poll0 = 0;
			PollWord_869E80(arg0, 0, poll0);
			if (poll0 == 0)
				slot0 = 1;
		}

		if (slot0 == 0)
		{
			node->_86B4B0(4);
			ListPushBack(list65, (uint32_t)(uintptr_t)arg0,
			             params[0x18 / sizeof(uint32_t)]);
			node->_86B4B0(5);
			ListPushBack(list334, 0, params[0x1C / sizeof(uint32_t)]);
			node->_86B4B0(7);
			params[0x24 / sizeof(uint32_t)] = 0;
		}
		else
		{
			uint32_t poll2C = 0;
			PollWord_869E80(arg0, 0x2c, poll2C);
			if ((int)poll2C < 0)
			{
				AddProp_869EA0(arg0, 0x2c, params[0x10 / sizeof(uint32_t)]);
				node->_86B4B0(2);
				int value = (int)params[0x10 / sizeof(uint32_t)] + 1;
				const int limit = (int)params[0x14 / sizeof(uint32_t)] - 1;
				params[0x10 / sizeof(uint32_t)] = (uint32_t)value;
				if (value > limit)
				{
					node->_86B4B0(2);
					params[0x10 / sizeof(uint32_t)] = (uint32_t)limit;
				}
			}
		}

		uint32_t prop6 = 0;
		PollWord_869E80(arg0, 6, prop6);
		int freeIndex = -1;
		ScriptThread::CurrentScriptNode = node;
		Helper_7BA2A0(thread, &freeIndex);
		AddProp_869EA0((Node*)(uintptr_t)prop6, 0x1a, (uint32_t)freeIndex);
		if (!thread->HasCallStackRef())
		{
			uint32_t prop6b = 0;
			PollWord_869E80(arg0, 6, prop6b);
			AddProp_869EA0((Node*)(uintptr_t)prop6b, 0x1b, (uint32_t)-100);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2E0 (@0x7BBD80,
	//  objdump): zeroes slot 0, sets it to 1 when
	//  args[0] HasPropertyId(Cache params+0xCC) and its
	//  property 0 is zero; when slot 0 is zero looks
	//  args[0] up in params+0x18 (journal 4; negative
	//  bails), journals 5/4, re-looks-up and zeroes
	//  that index in params+0x1C (operation 0xB);
	//  otherwise (slot 0 set) requires property 0x2C
	//  >= 0 and Common params+0x84 node's params+0xC8
	//  >= 0 (negative bails), zeroes slot 1 and clears
	//  truth entries addressed by property 0x2C and
	//  slot 1 in params+0x38 (journals 0xC, loop to
	//  params+0x14). When args[1] is nonzero: journals
	//  0x10, params+0x48++, runs Helper_7BA360 with
	//  {Common84, Common84, args[0]} (gated), then
	//  either (slot 0 set) clears the two truth
	//  entries addressed by property 0x2C / CommonC8
	//  in params+0x38 with value params+0x34
	//  (journals 0xC), or (slot 0 zero) journals 5/4,
	//  looks args[0] up in params+0x18 and sets
	//  params+0x34 at that index in params+0x1C.
	//  Finally adds property 0x1B = -100 on the
	//  property-6 node. Ends with
	//  DecreaseStateMessageCount. Null guards port-side.
	static void State_7BBD80(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !args)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list248 = (DataType*)GlobalScriptsArray[248];
		DataType* const list334 = (DataType*)GlobalScriptsArray[334];
		const uint32_t* const argWords = (const uint32_t*)args;
		Node* const arg0 = (Node*)(uintptr_t)argWords[0];
		int& slot0 = thread->CurrentLocalSlot(0);
		int& slot1 = thread->CurrentLocalSlot(1);
		slot0 = 0;

		const int hasNode = HasPropId_86A130(arg0, ParamWord(CacheScriptNode, 0xCC));
		if (hasNode != 0)
		{
			uint32_t poll0 = 0;
			PollWord_869E80(arg0, 0, poll0);
			if (poll0 == 0)
				slot0 = 1;
		}

		if (slot0 == 0)
		{
			node->_86B4B0(4);
			const int found = ListIndexOf(list65, argWords[0],
				params[0x18 / sizeof(uint32_t)]);
			if (found < 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			node->_86B4B0(5);
			node->_86B4B0(4);
			const int found2 = ListIndexOf(list65, argWords[0],
				params[0x18 / sizeof(uint32_t)]);
			ListSet(list334, found2, 0, params[0x1C / sizeof(uint32_t)]);
		}
		else
		{
			uint32_t poll2C = 0;
			PollWord_869E80(arg0, 0x2c, poll2C);
			if ((int)poll2C < 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			Node* const common84 = Common84Node();
			const int commonC8 = (int)ParamWord(common84, 0xC8);
			if (commonC8 < 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			slot1 = 0;
			const int limit = (int)params[0x14 / sizeof(uint32_t)] - 1;
			if (limit >= 0)
			{
				for (;;)
				{
					node->_86B4B0(0xc);
					uint32_t idxA = 0;
					PollWord_869E80(arg0, 0x2c, idxA);
					const uint32_t elemA = RawListElemWord(
						params[0x38 / sizeof(uint32_t)], slot1, list248);
					ListSet(list334, (int)idxA, 0, elemA);
					node->_86B4B0(0xc);
					uint32_t idxB = 0;
					PollWord_869E80(arg0, 0x2c, idxB);
					const uint32_t elemB = RawListElemWord(
						params[0x38 / sizeof(uint32_t)], (int)idxB, list248);
					ListSet(list334, slot1, 0, elemB);
					++slot1;
					if (slot1 > limit)
						break;
				}
			}
		}

		if (argWords[1] != 0)
		{
			node->_86B4B0(0x10);
			++params[0x48 / sizeof(uint32_t)];
			uint32_t buf[3] = {ParamWord(CommonScriptNode, 0x84),
				ParamWord(CommonScriptNode, 0x84), argWords[0]};
			ScriptThread::CurrentScriptNode = node;
			Helper_7BA360(thread, buf);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (slot0 != 0)
			{
				node->_86B4B0(0xc);
				uint32_t idxA = 0;
				PollWord_869E80(arg0, 0x2c, idxA);
				const int commonC8 = (int)ParamWord(Common84Node(), 0xC8);
				const uint32_t elemA = RawListElemWord(
					params[0x38 / sizeof(uint32_t)], commonC8, list248);
				ListSet(list334, (int)idxA,
				        (int)params[0x34 / sizeof(uint32_t)], elemA);
				node->_86B4B0(0xc);
				uint32_t idxB = 0;
				PollWord_869E80(arg0, 0x2c, idxB);
				const uint32_t elemB = RawListElemWord(
					params[0x38 / sizeof(uint32_t)], (int)idxB, list248);
				ListSet(list334, commonC8,
				        (int)params[0x34 / sizeof(uint32_t)], elemB);
			}
			else
			{
				node->_86B4B0(5);
				node->_86B4B0(4);
				const int found = ListIndexOf(list65, argWords[0],
					params[0x18 / sizeof(uint32_t)]);
				ListSet(list334, found,
				        (int)params[0x34 / sizeof(uint32_t)],
				        params[0x1C / sizeof(uint32_t)]);
			}
		}

		uint32_t prop6 = 0;
		PollWord_869E80(arg0, 6, prop6);
		AddProp_869EA0((Node*)(uintptr_t)prop6, 0x1b, (uint32_t)-100);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2CE (@0x7BC1A0,
	//  objdump): journals 0xB, zeroes params+0x34; when
	//  args[1] IsDisabled (@88C8D0) bails (slot 4, the
	//  second truth local, holds the result), else
	//  stores 0 to slot 4 and, when args[1] and args[0]
	//  both HasPropertyId(Cache params+0xCC) with
	//  property 0 zero, sets slot 4 = 1. Slot 4 zero
	//  path: journals 4, looks args[1] up in params+0x18
	//  (slot 2; negative bails), journals 5/0xB and
	//  copies its params+0x1C entry to params+0x34,
	//  journals 8, looks args[1] up in params+0x28 --
	//  absent: polls (property 0 == 6 && 1 == 2) or
	//  (property 0 == 0xE) sets params+0x1C[slot2] = 1
	//  (journal 5, operation 0xB, journal 0xB,
	//  params+0x34 = 1), then journals 8 and pushes
	//  args[1] onto params+0x28; journals 0xA and
	//  params+0x30++. Slot 4 set path (@7BC440):
	//  polls property 0x2C on args[0]/args[1] (any
	//  negative, or >= params+0x14, bails), journals
	//  0xC, re-polls both, journals 0xB, copies
	//  params+0x38[idxA][idxB] truth to params+0x34,
	//  and runs Helper_7BA140({args[0], args[1]}).
	//  Ends with DecreaseStateMessageCount. Null
	//  guards are port-side.
	static void State_7BC1A0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !args)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list248 = (DataType*)GlobalScriptsArray[248];
		DataType* const list334 = (DataType*)GlobalScriptsArray[334];
		const uint32_t* const argWords = (const uint32_t*)args;
		Node* const arg0 = (Node*)(uintptr_t)argWords[0];
		Node* const arg1 = (Node*)(uintptr_t)argWords[1];

		node->_86B4B0(0xb);
		params[0x34 / sizeof(uint32_t)] = 0;
		bool disabled1 = false;
		if (arg1)
			arg1->IsDisabled(&disabled1);
		int& slot4 = thread->CurrentLocalSlot(4);
		if (disabled1)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		slot4 = 0;
		if (HasPropId_86A130(arg1, ParamWord(CacheScriptNode, 0xCC)) != 0)
		{
			uint32_t poll0 = 0;
			PollWord_869E80(arg1, 0, poll0);
			if (poll0 == 0 &&
			    HasPropId_86A130(arg0, ParamWord(CacheScriptNode, 0xCC)) != 0)
			{
				uint32_t poll0b = 0;
				PollWord_869E80(arg0, 0, poll0b);
				if (poll0b == 0)
					slot4 = 1;
			}
		}

		if (slot4 == 0)
		{
			node->_86B4B0(4);
			const int found18 = ListIndexOf(list65, argWords[1],
				params[0x18 / sizeof(uint32_t)]);
			thread->CurrentLocalSlot(2) = found18;
			if (found18 <= -1)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			node->_86B4B0(5);
			node->_86B4B0(0xb);
			params[0x34 / sizeof(uint32_t)] = RawListElemWord(
				params[0x1C / sizeof(uint32_t)], found18, list334);
			node->_86B4B0(8);
			const int found28 = ListIndexOf(list65, argWords[1],
				params[0x28 / sizeof(uint32_t)]);
			if (found28 == -1)
			{
				uint32_t poll0 = 0, poll1 = 0;
				PollWord_869E80(arg1, 0, poll0);
				PollWord_869E80(arg1, 1, poll1);
				bool setOne = false;
				if (poll0 == 6 && poll1 == 2)
					setOne = true;
				else
				{
					uint32_t poll0b = 0;
					PollWord_869E80(arg1, 0, poll0b);
					if (poll0b == 0xe)
						setOne = true;
				}
				if (setOne)
				{
					node->_86B4B0(5);
					ListSet(list334, found18, 1,
					        params[0x1C / sizeof(uint32_t)]);
					node->_86B4B0(0xb);
					params[0x34 / sizeof(uint32_t)] = 1;
				}
				node->_86B4B0(8);
				ListPushBack(list65, argWords[1],
				             params[0x28 / sizeof(uint32_t)]);
			}
			node->_86B4B0(0xa);
			++params[0x30 / sizeof(uint32_t)];
			thread->DecreaseStateMessageCount();
			return;
		}

		//  Slot 4 set path (@7BC440).
		uint32_t idx[4] = {0, 0, 0, 0};
		PollWord_869E80(arg0, 0x2c, idx[0]);
		PollWord_869E80(arg1, 0x2c, idx[1]);
		PollWord_869E80(arg0, 0x2c, idx[2]);
		PollWord_869E80(arg1, 0x2c, idx[3]);
		if ((int)idx[0] < 0 || (int)idx[1] < 0 ||
		    (int)idx[2] >= (int)params[0x14 / sizeof(uint32_t)] ||
		    (int)idx[3] >= (int)params[0x14 / sizeof(uint32_t)])
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0xc);
		uint32_t idxA = 0, idxB = 0;
		PollWord_869E80(arg0, 0x2c, idxA);
		PollWord_869E80(arg1, 0x2c, idxB);
		node->_86B4B0(0xb);
		{
			const uint32_t innerList = RawListElemWord(
				params[0x38 / sizeof(uint32_t)], (int)idxA, list248);
			params[0x34 / sizeof(uint32_t)] = RawListElemWord(
				innerList, (int)idxB, list334);
		}
		{
			uint32_t pair[2] = {argWords[0], argWords[1]};
			ScriptThread::CurrentScriptNode = node;
			Helper_7BA140(thread, pair);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x7BC550,
	//  objdump): runs Helper_7B9EC0 (init sweep), then,
	//  when no saved callstack ref is set, installs the
	//  Handler_7B9870 -> Handler_7BB330 transition pair
	//  (@0x48CE10, field_4=0) on the current node with
	//  dummy GlobalScriptsArray[233] ([0xA3BB38]).
	//  Ends with DecreaseStateMessageCount (native
	//  tail jmp @48CD50).
	static void State_7BC550(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (thread)
		{
			Helper_7B9EC0(thread, 0);
			if (!thread->HasCallStackRef())
			{
				thread->StoreMethodInformation(&Handler_7B9870, 0, &Handler_7BB330,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[233]);
			}
			thread->DecreaseStateMessageCount();
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("TargetVisibilityCtrl", "Node", false, true);

		//  *(inst+0x60) = @0x7B9870 (objdump Create
		//  @0x7BC5DB, movl $0x7B9870,0x60(%esi)).
		inst->SetField60(&Handler_7B9870);

		inst->AddMember(0xa0e, (char*)"0.100000", 0);
		inst->AddMember(0xa2e, (char*)"250.000000", 0);
		inst->AddMember(0xa2f, nullptr, 0);
		inst->AddMember(0xa30, nullptr, 0);
		inst->AddMember(0x9e4, nullptr, 0);
		inst->AddMember(0xa31, nullptr, 0);
		inst->AddMember(0xa32, (char*)"0", 0);
		inst->AddMember(0xa33, nullptr, 0);
		inst->AddMember(0xa34, nullptr, 0);
		inst->AddMember(0xa35, nullptr, 0);
		inst->AddMember(0xa36, (char*)"0", 0);
		inst->AddMember(0xa29, (char*)"false", 0);
		inst->AddMember(0xa37, nullptr, 0);
		inst->AddMember(0xa38, nullptr, 0);
		inst->AddMember(0xa39, nullptr, 0);
		inst->AddMember(0xa3a, nullptr, 0);
		inst->AddMember(0xa3b, (char*)"0", 0);
		inst->AddMember(0x674, (char*)"false", 0);

		//  Method registrations in Create @0x7BC709-0x7BC788:
		//  0x13A (thread @7B9870, state @7BC550), 0x13C
		//  (@7B9870/@7B9930), 0x1F6 (@7BB330/@7BBBC0),
		//  0x201 (@7BB330/@7B9BC0), 0x2CE (@7BB330/@7BC1A0),
		//  0x2E0 (@7BB330/@7BBD80).
		inst->AddMethod(0x13a, &Handler_7B9870, &State_7BC550);
		inst->AddMethod(0x13c, &Handler_7B9870, &State_7B9930);
		inst->AddMethod(0x1f6, &Handler_7BB330, &State_7BBBC0);
		inst->AddMethod(0x201, &Handler_7BB330, &State_7B9BC0);
		inst->AddMethod(0x2ce, &Handler_7BB330, &State_7BC1A0);
		inst->AddMethod(0x2e0, &Handler_7BB330, &State_7BBD80);

		//  Local registrations in Create @0x7BC78D-0x7BC8C6:
		//  (@7B9870, tINTEGER [0xA3CEB8]),
		//  (@7B9870, GlobalScriptsArray[296] [0xA3BC44],
		//  "s_entity_pair" in ScriptDatabase.cpp),
		//  (@7B9870, tEntity [0xA3CEE0]),
		//  (@7B9870, tINTEGER), then 13 (@7BB330, ...):
		//  tTRUTH, tINTEGER, tINTEGER, tINTEGER,
		//  tTRUTH, tEntity, tEntity, tEntity,
		//  tINTEGER x5.
		inst->AddLocal(&Handler_7B9870, tINTEGER);
		inst->AddLocal(&Handler_7B9870, (DataType*)GlobalScriptsArray[296]);
		inst->AddLocal(&Handler_7B9870, tEntity);
		inst->AddLocal(&Handler_7B9870, tINTEGER);
		inst->AddLocal(&Handler_7BB330, tTRUTH);
		inst->AddLocal(&Handler_7BB330, tINTEGER);
		inst->AddLocal(&Handler_7BB330, tINTEGER);
		inst->AddLocal(&Handler_7BB330, tINTEGER);
		inst->AddLocal(&Handler_7BB330, tTRUTH);
		inst->AddLocal(&Handler_7BB330, tEntity);
		inst->AddLocal(&Handler_7BB330, tEntity);
		inst->AddLocal(&Handler_7BB330, tEntity);
		inst->AddLocal(&Handler_7BB330, tINTEGER);
		inst->AddLocal(&Handler_7BB330, tINTEGER);
		inst->AddLocal(&Handler_7BB330, tINTEGER);
		inst->AddLocal(&Handler_7BB330, tINTEGER);
		inst->AddLocal(&Handler_7BB330, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

TargetVisibilityCtrl::Create();
