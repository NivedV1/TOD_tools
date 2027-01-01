// tutorial_ctrl script class. Native ctor @0x801A20: Scriptbaked
// ctor 0x48A530 ("tutorial_ctrl", "Node", 0, 1),
// field_60 = 0x800F10, 4 AddMember calls (native order),
// 7 AddMethod calls (push order state, thread, id) and
// 8 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x800F10, state 0x801950
//   method 0x13c: thread 0x800F10, state 0x800F90
//   method 0x1e8: thread 0x801160, state 0x8011E0
//   method 0x1f0: thread 0x801160, state 0x8012E0
//   method 0x1f1: thread 0x801160, state 0x8019A0
//   method 0x1f2: thread 0x801160, state 0x801370
//   method 0x1f3: thread 0x801160, state 0x8019C0
class tutorial_ctrl : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @800F10
	//  (thread handler for method(s) 0x13A/0x13C, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 decrements the stack size word by 3 and pops, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 adjusts the stack by 3 (@0x48E6A0) into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_800F10(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(3);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
			}
			break;

		default:
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: park-variant thread handler @801160
	//  (thread handler for method(s) 0x1E8/0x1F0-0x1F3, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 decrements the stack size word by 3 and pops, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 adjusts the stack by 3 (@0x48E6A0) into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_801160(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(3);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
			}
			break;

		default:
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}


	//  Purpose: tutorial thread handler @0x8013F0
	//  (objdump): 5-state nested chain scan over thread
	//  local slots (slot0 outer index, slot1 inner index).
	//  State 0 adjusts by 2 (@0x48E6A0), sets state = 1
	//  and frame-waits (IsSceneTimeSynced ?
	//  TotalFrames+1 : NewFrameNumber+1,
	//  [0xA3DCE4]/[0xA3DCE0] inline). States 1/2 enter at
	//  gate pop(2) (PopFromStackAndSetCurrent @0x48E8F0
	//  when a saved callstack ref exists; -1 pop-exits
	//  dec2 @0x8015CE, 1 returns) with slot0 = 0 into the
	//  outer loop: slot0 > Common params+0x2B8 - 1
	//  pop-exits; slot1 resets to 0. Inner loop: slot1 >
	//  Common params+0x2BC - 1 increments slot0 and
	//  re-checks the outer bound; otherwise journal 2
	//  (@0x86B4B0) on this node and the nested lookup
	//  (documented reconstruction): outer element =
	//  ElemAt(params+0xC list word, slot0, GSA[365] type
	//  [0xA3BD58]), inner element = ElemAt(word at
	//  outer+4, slot1, GSA[65]); a mismatch increments
	//  slot1. On a match against params+0x10 word:
	//  journal 0, params+4 = slot0, journal 1,
	//  params+8 = slot1, Helper_800C80 (cdecl
	//  (thread, &buf{params+0x10 node's +0x44 word, 0}
	//  under this node), gate pop(3)
	//  (state 3), then send -4 (@0x869E60) to the Cache
	//  params+0x254 node's params+0x1C node with buf
	//  {params+0x10 word, 0x19}, and gate pop(4)
	//  (state 4) back into the inner increment.
	static void Handler_8013F0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (!params)
		{
			thread->PopFromCallstack();
			return;
		}
		const int slotOffset = thread->GetCurrentStackElement()->m_ParameterOffset;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const type365 = (DataType*)GlobalScriptsArray[365];

		auto popExit = [&]()
		{
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0: goto STATE0;
		case 1:
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4: goto GATE4;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(2);
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->StackSlotAt(slotOffset + 0) = 0;
		goto LOOP_OUTER;

	LOOP_OUTER:
		if (thread->StackSlotAt(slotOffset + 0) >
		    (int32_t)ParamWord(CommonScriptNode, 0x2B8) - 1)
		{
			popExit();
			return;
		}
		thread->StackSlotAt(slotOffset + 1) = 0;

	LOOP_INNER:
		if (thread->StackSlotAt(slotOffset + 1) >
		    (int32_t)ParamWord(CommonScriptNode, 0x2BC) - 1)
		{
			thread->StackSlotAt(slotOffset + 0) += 1;
			goto LOOP_OUTER;
		}
		node->_86B4B0(2);
		{
			Node* const outer = ElemAt(params[0xC / sizeof(uint32_t)],
				thread->StackSlotAt(slotOffset + 0), type365);
			uint32_t innerWord = 0;
			if (outer && type365 && type365->TypeId == DataType::TYPE_LIST)
			{
				const uint32_t* const elemWords = static_cast<const uint32_t*>(static_cast<ListType*>(type365)->ReadElementAddress(params[0xC / sizeof(uint32_t)], thread->StackSlotAt(slotOffset + 0)));
				if (elemWords)
					innerWord = elemWords[1];
			}
			Node* const inner = ElemAt(innerWord,
				thread->StackSlotAt(slotOffset + 1), list65);
			if ((uint32_t)(uintptr_t)inner !=
			    params[0x10 / sizeof(uint32_t)])
				goto INC_SLOT1;
		}
		node->_86B4B0(0);
		params[0x04 / sizeof(uint32_t)] =
			(uint32_t)thread->StackSlotAt(slotOffset + 0);
		node->_86B4B0(1);
		params[0x08 / sizeof(uint32_t)] =
			(uint32_t)thread->StackSlotAt(slotOffset + 1);
		{
			Node* const node10 = (Node*)(uintptr_t)params[0x10 / sizeof(uint32_t)];
			uint32_t helperBuf[2] = { 0, 0 };
			if (node10)
				helperBuf[0] = *(const uint32_t*)((const char*)node10 + 0x44);
			ScriptThread::CurrentScriptNode = node;
			Helper_800C80(thread, helperBuf);
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const sendTarget = ParamNode(
				ParamNode(CacheScriptNode, 0x254), 0x1C);
			uint32_t sendBuf[2] = {
				params[0x10 / sizeof(uint32_t)], 0x19
			};
			SendScript869E60(sendTarget, -4, sendBuf);
		}
		goto GATE4;

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	INC_SLOT1:
		thread->StackSlotAt(slotOffset + 1) += 1;
		goto LOOP_INNER;
	}


	//  Purpose: rebuild the tutorial-menu working struct @0x800DC0
	//  (cdecl (thread, flagPtr); objdump): journals 0 then 1 on the
	//  current node while setting its params+4/+8 to -1, allocates an
	//  s_tutorialmenu struct (GlobalScriptsArray[92]), zeroes its first
	//  word, and for every Common params+0x2B8 index clears its +4 list
	//  and refills it with Common params+0x2BC nulls (list65 op 3/9),
	//  journals 2, then pushes the struct into the current node's
	//  params+3 list (list365 op 9). Finally sets *flagPtr = 1 and frees
	//  the struct. Port deviation: the struct's +4 list is created with
	//  list65 ReturnNew because the port's StructType::ReturnNew only
	//  zeroes the buffer (native constructs each field), and it is kept
	//  alive because the stored struct is a shallow clone.
	static void Helper_800DC0(ScriptThread* thread, uint32_t* flagPtr)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list365 = (DataType*)GlobalScriptsArray[365];
		DataType* const type92 = (DataType*)GlobalScriptsArray[92];

		//  The struct record is inline in the port (StructType::StructType),
		//  so allocate its full width and let the type default-initialize it:
		//  ReturnNew zeroes the record and constructs the +4 `Tutorials`
		//  list field, which is what native @87AE70 does for each field.
		const unsigned int tutSize = (type92 && type92->Size) ? type92->Size : 2;
		uint32_t* const tut = new uint32_t[tutSize]();
		const uint32_t tutWord = (uint32_t)(uintptr_t)tut;

		node->_86B4B0(0);
		params[0x04 / sizeof(uint32_t)] = 0xFFFFFFFF;
		node->_86B4B0(1);
		params[0x08 / sizeof(uint32_t)] = 0xFFFFFFFF;

		if (tut)
		{
			if (type92)
				type92->ReturnNew(tut);   //  zeroes record, constructs Tutorials
			tut[0] = 0;
			for (int i = 0; i <= (int)ParamWord(CommonScriptNode, 0x2B8) - 1; ++i)
			{
				if (list65)
				{
					uint32_t clearBuf[1] = { tut[1] };
					list65->PerformOperation(3, clearBuf);
					for (int j = 0; j <= (int)ParamWord(CommonScriptNode, 0x2BC) - 1; ++j)
					{
						uint32_t push65[2] = { 0, tut[1] };
						list65->PerformOperation(9, push65);
					}
				}
				node->_86B4B0(2);
				if (list365)
				{
					uint32_t push365[2] = { tutWord, params[0xC / sizeof(uint32_t)] };
					list365->PerformOperation(9, push365);
				}
			}
		}
		if (flagPtr)
			*flagPtr = 1;
		//  The op9 push above deep-cloned the record (StructType::Clone), so
		//  the stored element owns its own Tutorials list and the temporary's
		//  list can be released here (native deletes the original too).
		if (type92)
			type92->Delete((char*)tut);
		delete[] tut;
	}

	//  Purpose: paired state for method 0x13A (@801950,
	//  objdump): runs Helper_800DC0; when it reports success stores
	//  method information pairing Handler_800F10 -> Handler_801160 on
	//  the current node with GlobalScriptsArray[335] via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_801950(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t flag = 0;
		Helper_800DC0(thread, &flag);
		if (flag)
			thread->StoreMethodInformation(&Handler_800F10, 0, &Handler_801160,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[335]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@800F90,
	//  objdump): for local0 in [0, Common params+0x2B8) and local1 in
	//  [0, Common params+0x2BC), journals 2 on the current node twice,
	//  filters the inner node pair for unload (@0x629490 under
	//  CurrentScriptNode = Common) and stores the surviving node into
	//  list365[local0]'s +4 list at local1 (list65 op 0xB). A set
	//  saved-callstack ref ends the walk. Journals 2 again and, when
	//  every inner element was non-null, clears list365[local0]'s first
	//  word. Tail decrease (@0x48CD50).
	static void State_800F90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list365 = (DataType*)GlobalScriptsArray[365];

		thread->CurrentLocalSlot(0) = 0;
		for (; thread->CurrentLocalSlot(0) <=
		       (int)ParamWord(CommonScriptNode, 0x2B8) - 1;
		     thread->CurrentLocalSlot(0)++)
		{
			thread->CurrentLocalSlot(2) = 1;
			for (thread->CurrentLocalSlot(1) = 0;
			     thread->CurrentLocalSlot(1) <=
			         (int)ParamWord(CommonScriptNode, 0x2BC) - 1;
			     thread->CurrentLocalSlot(1)++)
			{
				node->_86B4B0(2);
				node->_86B4B0(2);

				Node* const outer = ElemAt(params[0xC / sizeof(uint32_t)],
					thread->CurrentLocalSlot(0), list365);
				const uint32_t outerList = outer
					? *(uint32_t*)((char*)outer + 4) : 0;
				uint32_t pair[2] = {
					0,
					(uint32_t)(uintptr_t)ElemAt(outerList,
						thread->CurrentLocalSlot(1), list65)
				};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);

				if (list65)
				{
					uint32_t opBuf[3] = {
						(uint32_t)thread->CurrentLocalSlot(1),
						pair[0], outerList
					};
					list65->PerformOperation(0xB, opBuf);
				}
				if (thread->HasCallStackRef())
					break;

				node->_86B4B0(2);
				if (ElemAt(outerList, thread->CurrentLocalSlot(1), list65))
					thread->CurrentLocalSlot(2) = 0;
			}
			if (thread->HasCallStackRef())
				break;
			if (thread->CurrentLocalSlot(2))
			{
				node->_86B4B0(2);
				Node* const outer = ElemAt(params[0xC / sizeof(uint32_t)],
					thread->CurrentLocalSlot(0), list365);
				if (outer)
					*(uint32_t*)outer = 0;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E8 (@8011E0,
	//  objdump): args[0] is the actor node. Polls its properties 0 and
	//  1; the property-1 value goes into list365[local1][0] where
	//  local1 is the property-0 value. Then for every child of the
	//  actor, polls its property 0 and performs list65 op 0xB
	//  ([](integer,x)) with {polled index, child, list365[local1][1]}.
	//  Journals 2 before each polled block. Tail decrease
	//  (@0x48CD50).
	static void State_8011E0(ScriptThread* thread, void* argsPtr)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const args = (uint32_t*)argsPtr;
		Node* const actor = args ? (Node*)(uintptr_t)args[0] : nullptr;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list365 = (DataType*)GlobalScriptsArray[365];
		if (thread && node && node->m_Parameters && actor && list365)
		{
			uint32_t value = 0;
			PollWord_869E80(actor, 0, value);
			thread->CurrentLocalSlot(1) = (int)value;
			node->_86B4B0(2);

			PollWord_869E80(actor, 1, value);
			Node* const element = ElemAt(
				node->m_Parameters[0xC / sizeof(uint32_t)],
				thread->CurrentLocalSlot(1), list365);
			if (element)
				*(uint32_t*)element = value;

			Node* child = actor->m_FirstChild;
			thread->CurrentLocalSlot(0) = (int)(uintptr_t)child;
			while (child)
			{
				uint32_t prop = 0;
				PollWord_869E80(child, 0, prop);
				thread->CurrentLocalSlot(2) = (int)prop;
				node->_86B4B0(2);

				Node* const entry = ElemAt(
					node->m_Parameters[0xC / sizeof(uint32_t)],
					thread->CurrentLocalSlot(1), list365);
				uint32_t opBuf[3] = {
					prop,
					(uint32_t)(uintptr_t)child,
					entry ? *(uint32_t*)((char*)entry + 4) : 0
				};
				if (list65)
					list65->PerformOperation(0xB, opBuf);

				child = child->m_NextSibling;
				thread->CurrentLocalSlot(0) = (int)(uintptr_t)child;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1F0 (@8012E0,
	//  objdump): args = {outer index, inner index}. When both are
	//  inside CommonScriptNode's params+0x2B8/+0x2BC counts, journals
	//  2 on the current node, resolves list365[outer] then
	//  list65[inner] off its +4 word, and sets property 0x7C9 = 1 on
	//  the inner element (CallPropertySetter @0x86A6C0). Tail
	//  decrease (@0x48CD50).
	static void State_8012E0(ScriptThread* thread, void* argsPtr)
	{
		uint32_t* const args = (uint32_t*)argsPtr;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (thread && args && node && node->m_Parameters &&
		    CommonScriptNode && CommonScriptNode->m_Parameters)
		{
			const int outerIndex = (int)args[0];
			const int innerIndex = (int)args[1];
			if (outerIndex < (int)CommonScriptNode->m_Parameters[0x2B8 / sizeof(uint32_t)] &&
			    innerIndex < (int)CommonScriptNode->m_Parameters[0x2BC / sizeof(uint32_t)])
			{
				node->_86B4B0(2);
				Node* const outer = ElemAt(
					node->m_Parameters[0xC / sizeof(uint32_t)],
					outerIndex, (DataType*)GlobalScriptsArray[365]);
				Node* const inner = outer
					? ElemAt(*(uint32_t*)((char*)outer + 4), innerIndex,
					         (DataType*)GlobalScriptsArray[65])
					: nullptr;
				if (inner && inner->m_ScriptEntity)
				{
					uint32_t value = 1;
					inner->CallPropertySetter(0x7C9, &value);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1F1 (@0x8019A0,
	//  objdump): runs Helper_801600(thread, 0);
	//  tail decrease (@0x48CD50).
	static void State_8019A0(ScriptThread* thread, void*)
	{
		Helper_801600(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1F2 (@801370,
	//  objdump): args[0] is added as property 0x46 (@0x869EA0) on the
	//  Cache params+0x264 node's params+0x30 node; journals 0x12 on the
	//  params+0x264 node, stores the running thread into its
	//  params+0x50, then sends script -0xD (@0x869E60) to the Cache
	//  params+0x254 node. Tail decrease (@0x48CD50).
	static void State_801370(ScriptThread* thread, void* argsPtr)
	{
		uint32_t* const args = (uint32_t*)argsPtr;
		Node* const cacheNode = ParamNode(CacheScriptNode, 0x264);
		Node* const target = ParamNode(cacheNode, 0x30);
		if (target && args)
		{
			uint32_t value = args[0];
			if (target->m_ScriptEntity && target->m_ScriptEntity->Script)
				target->AddScriptProperty(0x46, &value);
		}
		if (cacheNode)
		{
			cacheNode->_86B4B0(0x12);
			if (cacheNode->m_Parameters)
				cacheNode->m_Parameters[0x50 / sizeof(uint32_t)] =
					(uint32_t)(uintptr_t)thread;
		}
		SendScript869E60(ParamNode(CacheScriptNode, 0x254), -0xD, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1F3 (@0x8019C0,
	//  objdump): runs Helper_801600(thread, 0); when no saved-callstack
	//  ref resulted, journals 3 (@0x86B4B0) and stores args[0] into the
	//  current node's params+0x10, then stores method information
	//  pairing Handler_801160 -> Handler_8013F0 on the current node
	//  with GlobalScriptsArray[335] via @0x48CE10 (field_4 = 0).
	//  Tail decrease (@0x48CD50).
	static void State_8019C0(ScriptThread* thread, void* argsPtr)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const args = (uint32_t*)argsPtr;
		Helper_801600(thread, 0);
		if (!thread->HasCallStackRef())
		{
			if (node)
			{
				node->_86B4B0(3);
				if (node->m_Parameters && args)
					node->m_Parameters[0x10 / sizeof(uint32_t)] = args[0];
			}
			thread->StoreMethodInformation(&Handler_801160, 0, &Handler_8013F0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[335]);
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
	//  first (camera_basic_ai PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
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

	//  Purpose: AddScriptProperty (@0x869EA0) with null guards;
	//  stores one dword property on the target node.
	static void AddProp869EA0(Node* node, uint32_t propertyIndex, int value)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptPropertyWord(propertyIndex, (const uint32_t)value);
	}

	//  Purpose: indexed element of a params list chain (native
	//  idiom shared by the Root helpers): base = *(*(listWord+4)+4),
	//  element = *(base + (*(int32*)(listType+0x24) * index) * 4).
	//  Null chain links return nullptr (port guard; native
	//  dereferences directly).
	static Node* ElemAt(uint32_t listWord, int index, DataType* listType)
	{
		//  Port lists are ListType::ListStorage (std::vector<char>), not the
		//  native list header; use the checked ListType accessor.
		if (!listWord || !listType || listType->TypeId != DataType::TYPE_LIST)
			return nullptr;
		return (Node*)(uintptr_t)static_cast<ListType*>(listType)->ReadElementWord(listWord, index);
	}

	//  Purpose: element-size word of a list type ([type+0x24],
	//  signed); zero when the type is missing (port guard).
	static int32_t ListElemSize(DataType* listType)
	{
		return listType ? *(const int32_t*)((const char*)listType + 0x24) : 0;
	}

	//  Purpose: documented no-op stubs for misc script-local
	//  helpers not decoded in-session (called at state tails
	//  with (thread)/(thread, &out) shapes; output buffers
	//  stay zero-initialised at call sites).
	static void HelperStubMisc(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: one-word property poll via @0x86A6A0
	//  (GetScriptEntityPropertyValue on the node itself;
	//  master_control_realtime_input_ctrl PollWord_86A6A0 precedent).
	static void PollWord_86A6A0(Node* node, const int propertyId, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}

	//  Purpose: recursive tutorial child walk @0x800860 (cdecl
	//  (thread, buf), buf = {start node, iterate-siblings flag};
	//  objdump): for each node, when it has the Cache params+0xCC
	//  property and its properties 0 and 1 poll as 0xC and 4, send
	//  script -5 to the Cache params+0x254 node's params+0x1C node
	//  with {node, hasproperty result}; then, still inside that branch,
	//  when it also has the Cache params+0x1B8 property, set property
	//  0x7CF to 0. Recurses into {m_FirstChild, 1} then (only when the
	//  incoming flag is set) walks the advanced m_NextSibling chain.
	//  Pair advances run under CurrentScriptNode = CommonScriptNode.
	//  A saved-callstack ref ends the walk.
	static void Helper_800860(ScriptThread* thread, uint32_t* buf)
	{
		if (!thread || !buf)
			return;
		Node* const savedCurrent = ScriptThread::CurrentScriptNode;
		Node* node = (Node*)(uintptr_t)buf[0];
		const bool iterateSiblings = buf[1] != 0;

		while (node)
		{
			if (CacheScriptNode && CacheScriptNode->m_Parameters)
			{
				uint32_t* const cacheParams = CacheScriptNode->m_Parameters;
				int hasPropArgs[2] = { 0, (int)cacheParams[0xCC / sizeof(uint32_t)] };
				node->HasPropertyId(hasPropArgs);
				if (hasPropArgs[0])
				{
					uint32_t prop = 0;
					PollWord_869E80(node, 0, prop);
					if (prop == 0xC)
					{
						PollWord_869E80(node, 1, prop);
						if (prop == 4)
						{
							uint32_t sendBuf[2] = {
								(uint32_t)(uintptr_t)node, (uint32_t)hasPropArgs[0]
							};
							SendScript869E60(
								ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1C),
								-5, sendBuf);
							if (thread->HasCallStackRef())
								return;
						}
						int hasProp2Args[2] = {
							0, (int)cacheParams[0x1B8 / sizeof(uint32_t)]
						};
						node->HasPropertyId(hasProp2Args);
						if (hasProp2Args[0] && node->m_ScriptEntity)
						{
							uint32_t zero = 0;
							node->CallPropertySetter(0x7CF, &zero);
						}
					}
				}
			}

			uint32_t childPair[2] = { 0, (uint32_t)(uintptr_t)node->m_FirstChild };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			AdvancePair_629A10(childPair);
			uint32_t childBuf[2] = { childPair[0], 1 };
			ScriptThread::CurrentScriptNode = savedCurrent;
			Helper_800860(thread, childBuf);
			if (thread->HasCallStackRef())
				return;

			if (!iterateSiblings)
				return;

			uint32_t siblingPair[2] = { 0, (uint32_t)(uintptr_t)node->m_NextSibling };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			AdvancePair_629A10(siblingPair);
			node = (Node*)(uintptr_t)siblingPair[0];
			if (thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: recursive tutorial child walk @0x800A00 (cdecl
	//  (thread, buf), buf[0] = start node; objdump): for each node,
	//  when it has the Cache params+0x1B0 property and its property
	//  0x5B7 polls as 0x5B, trigger global script 0x1EA on it and send
	//  script -5 to the Cache params+0x254 node's params+0x50 node
	//  with {node, 0x13}. Recurses into m_FirstChild then always walks
	//  the advanced m_NextSibling chain. Pair advances run under
	//  CurrentScriptNode = CommonScriptNode (restored around the
	//  recursion). A saved-callstack ref ends the walk.
	static void Helper_800A00(ScriptThread* thread, uint32_t* buf)
	{
		if (!thread || !buf)
			return;
		Node* const savedCurrent = ScriptThread::CurrentScriptNode;
		Node* node = (Node*)(uintptr_t)buf[0];

		while (node)
		{
			if (CacheScriptNode && CacheScriptNode->m_Parameters)
			{
				int hasPropArgs[2] = {
					0, (int)CacheScriptNode->m_Parameters[0x1B0 / sizeof(uint32_t)]
				};
				node->HasPropertyId(hasPropArgs);
				if (hasPropArgs[0])
				{
					uint32_t prop = 0;
					PollWord_86A6A0(node, 0x5B7, prop);
					if (prop == 0x5B)
					{
						node->TriggerGlobalScript(0x1EA, nullptr);
						if (thread->HasCallStackRef())
							return;
						uint32_t sendBuf[2] = { (uint32_t)(uintptr_t)node, 0x13 };
						SendScript869E60(
							ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50),
							-5, sendBuf);
						if (thread->HasCallStackRef())
							return;
					}
				}
			}

			uint32_t childPair[2] = { 0, (uint32_t)(uintptr_t)node->m_FirstChild };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			AdvancePair_629A10(childPair);
			uint32_t childBuf[2] = { childPair[0], 0 };
			ScriptThread::CurrentScriptNode = savedCurrent;
			Helper_800A00(thread, childBuf);
			if (thread->HasCallStackRef())
				return;

			uint32_t siblingPair[2] = { 0, (uint32_t)(uintptr_t)node->m_NextSibling };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			AdvancePair_629A10(siblingPair);
			node = (Node*)(uintptr_t)siblingPair[0];
			if (thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: recursive tutorial child walk @0x800B40 (cdecl
	//  (thread, buf), buf[0] = start node; objdump): for each node,
	//  when it has the Cache params+0x180 property trigger global
	//  script 0x1EB on it, otherwise when it has the Cache
	//  params+0x1B0 property set property 0x5BE to 0. Recurses into
	//  m_FirstChild then always walks the advanced m_NextSibling
	//  chain. Pair advances run under CurrentScriptNode =
	//  CommonScriptNode (restored around the recursion). A
	//  saved-callstack ref ends the walk.
	static void Helper_800B40(ScriptThread* thread, uint32_t* buf)
	{
		if (!thread || !buf)
			return;
		Node* const savedCurrent = ScriptThread::CurrentScriptNode;
		Node* node = (Node*)(uintptr_t)buf[0];

		while (node)
		{
			if (CacheScriptNode && CacheScriptNode->m_Parameters)
			{
				uint32_t* const cacheParams = CacheScriptNode->m_Parameters;
				int hasPropArgs[2] = { 0, (int)cacheParams[0x180 / sizeof(uint32_t)] };
				node->HasPropertyId(hasPropArgs);
				if (hasPropArgs[0])
				{
					node->TriggerGlobalScript(0x1EB, nullptr);
					if (thread->HasCallStackRef())
						return;
				}
				else
				{
					int hasProp2Args[2] = {
						0, (int)cacheParams[0x1B0 / sizeof(uint32_t)]
					};
					node->HasPropertyId(hasProp2Args);
					if (hasProp2Args[0] && node->m_ScriptEntity)
					{
						uint32_t zero = 0;
						node->CallPropertySetter(0x5BE, &zero);
					}
				}
			}

			uint32_t childPair[2] = { 0, (uint32_t)(uintptr_t)node->m_FirstChild };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			AdvancePair_629A10(childPair);
			uint32_t childBuf[2] = { childPair[0], 0 };
			ScriptThread::CurrentScriptNode = savedCurrent;
			Helper_800B40(thread, childBuf);
			if (thread->HasCallStackRef())
				return;

			uint32_t siblingPair[2] = { 0, (uint32_t)(uintptr_t)node->m_NextSibling };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			AdvancePair_629A10(siblingPair);
			node = (Node*)(uintptr_t)siblingPair[0];
			if (thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: advance a {result, node} pair over a child list
	//  (@0x629A10, same convention as the repo's Pair_629A10 /
	//  Helper_629A10 copies): result = node, or node->m_NextSibling
	//  when the node's name equals "NodeCursor" (native tSTRING
	//  PerformOperation(1) against the literal at 0x9C0204);
	//  a null/invalid node yields 0.
	static void AdvancePair_629A10(uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const input = (Node*)(uintptr_t)pair[1];
		if (!input || (uintptr_t)input < 0x1000000 || ((uintptr_t)input & 3) != 0)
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

	//  Purpose: recursive tutorial child walk @0x800C80 (cdecl
	//  (thread, buf), buf = {start node, iterate-siblings flag};
	//  objdump): for each node, when it has the Cache params+0xCC
	//  property and its properties 0 and 1 poll as 0xC and 4, send
	//  script -6 to the Cache params+0x254 node's params+0x1C node
	//  with {node, hasproperty result}; recurse into the advanced
	//  m_FirstChild pair with flag 1, then (only when the incoming
	//  flag is set) continue with the advanced m_NextSibling. Both
	//  pair advances run with CurrentScriptNode = CommonScriptNode
	//  (restored around the recursion, as native). A saved-callstack
	//  ref ends the walk.
	static void Helper_800C80(ScriptThread* thread, uint32_t* buf)
	{
		if (!thread || !buf)
			return;
		Node* const savedCurrent = ScriptThread::CurrentScriptNode;
		Node* node = (Node*)(uintptr_t)buf[0];
		const bool iterateSiblings = buf[1] != 0;

		while (node)
		{
			bool sent = false;
			if (CacheScriptNode && CacheScriptNode->m_Parameters)
			{
				int hasPropArgs[2] = { 0, (int)CacheScriptNode->m_Parameters[0xCC / sizeof(uint32_t)] };
				node->HasPropertyId(hasPropArgs);
				if (hasPropArgs[0])
				{
					uint32_t prop = 0;
					PollWord_869E80(node, 0, prop);
					if (prop == 0xC)
					{
						PollWord_869E80(node, 1, prop);
						if (prop == 4)
						{
							uint32_t sendBuf[2] = {
								(uint32_t)(uintptr_t)node, (uint32_t)hasPropArgs[0]
							};
							SendScript869E60(
								ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1C),
								-6, sendBuf);
							sent = true;
						}
					}
				}
			}
			if (sent && thread->HasCallStackRef())
				return;

			uint32_t childPair[2] = { 0, (uint32_t)(uintptr_t)node->m_FirstChild };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			AdvancePair_629A10(childPair);
			uint32_t childBuf[2] = { childPair[0], 1 };
			ScriptThread::CurrentScriptNode = savedCurrent;
			Helper_800C80(thread, childBuf);
			if (thread->HasCallStackRef())
				return;

			if (!iterateSiblings)
				return;

			uint32_t siblingPair[2] = { 0, (uint32_t)(uintptr_t)node->m_NextSibling };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			AdvancePair_629A10(siblingPair);
			node = (Node*)(uintptr_t)siblingPair[0];
			if (thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: tutorial-menu setup helper @0x801600 (cdecl
	//  (thread, unused); objdump): triggers 0x1ED on the Cache
	//  params+0x264 node's params+0x2C node, journals 4 on the Cache
	//  params+0x25C node and resets every entity of the list at that
	//  node's params+0x1C element 0x118's +0x40 list (property 6 = 0,
	//  setters 0x280 and 0xF6 = 0). Returns early (without the tail
	//  decrease) when the current node's params+1/+2 are -1; otherwise
	//  triggers 0x1EE on the params+0x264 node's params+0x48 and
	//  params+0x24 nodes, journals 2 and runs the 0x800A00 then 0x800B40
	//  walks on the list element selected by params+1/+2. Finally
	//  journals 0, sets params+1 = -1, journals 1 and sets params+2 = -1.
	//  A saved-callstack ref ends the helper early. Port note: the
	//  native outer list access uses a byte offset without the *4 dword
	//  scale; ElemAt (this file's convention) is used instead.
	static void Helper_801600(ScriptThread* thread, int)
	{
		Node* const current = ScriptThread::CurrentScriptNode;
		if (!thread || !current || !current->m_Parameters)
			return;
		uint32_t* const params = current->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const list365 = (DataType*)GlobalScriptsArray[365];

		if (Node* const triggerNode = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x2C))
			triggerNode->TriggerGlobalScript(0x1ED, nullptr);
		if (thread->HasCallStackRef())
			return;

		Node* const menuNode = ParamNode(CacheScriptNode, 0x25C);
		if (menuNode)
		{
			menuNode->_86B4B0(4);
			DataType* const list290 = (DataType*)GlobalScriptsArray[290];
			Node* const outerElem = ElemAt(ParamWord(menuNode, 0x1C), 0x118, list290);
			const uint32_t entityList =
				(outerElem && (uintptr_t)outerElem >= 0x1000000 &&
				 ((uintptr_t)outerElem & 3) == 0)
				? *(uint32_t*)((char*)outerElem + 0x40) : 0;
			for (int i = 0; list65; ++i)
			{
				int count = 0;
				uint32_t handle = entityList;
				int* sizeParams[2] = { &count, (int*)&handle };
				list65->PerformOperation(5, sizeParams);
				if (i >= count)
					break;
				Node* const elem = (Node*)(uintptr_t)ElemAt(entityList, i, list65);
				if (elem)
				{
					AddProp869EA0(elem, 6, 0);
					if (elem->m_ScriptEntity)
					{
						uint32_t zero = 0;
						elem->CallPropertySetter(0x280, &zero);
						elem->CallPropertySetter(0xF6, &zero);
					}
				}
				menuNode->_86B4B0(4);
			}
		}

		if (params[0x04 / sizeof(uint32_t)] == 0xFFFFFFFF ||
		    params[0x08 / sizeof(uint32_t)] == 0xFFFFFFFF)
			return;

		if (Node* const t48 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x48))
			t48->TriggerGlobalScript(0x1EE, nullptr);
		if (thread->HasCallStackRef())
			return;
		if (Node* const t24 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24))
			t24->TriggerGlobalScript(0x1EE, nullptr);
		if (thread->HasCallStackRef())
			return;

		//  list365[params+1] element's +4 list at params+2.
		auto selectedInner = [&]() -> uint32_t
		{
			Node* const outer = ElemAt(params[0xC / sizeof(uint32_t)],
				(int)params[0x04 / sizeof(uint32_t)], list365);
			if (!outer)
				return 0;
			const uint32_t* const elemWords = (list365 && list365->TypeId == DataType::TYPE_LIST)
				? static_cast<const uint32_t*>(static_cast<ListType*>(list365)->ReadElementAddress(params[0xC / sizeof(uint32_t)], (int)params[0x04 / sizeof(uint32_t)]))
				: nullptr;
			Node* const inner = ElemAt(elemWords ? elemWords[1] : 0,
				(int)params[0x08 / sizeof(uint32_t)], list65);
			return (uint32_t)(uintptr_t)inner;
		};

		current->_86B4B0(2);
		{
			uint32_t walkBuf[2] = { selectedInner(), 0 };
			Helper_800A00(thread, walkBuf);
		}
		if (thread->HasCallStackRef())
			return;

		current->_86B4B0(2);
		{
			uint32_t walkBuf[2] = { selectedInner(), 0 };
			Helper_800B40(thread, walkBuf);
		}
		if (thread->HasCallStackRef())
			return;

		current->_86B4B0(0);
		params[0x04 / sizeof(uint32_t)] = 0xFFFFFFFF;
		current->_86B4B0(1);
		params[0x08 / sizeof(uint32_t)] = 0xFFFFFFFF;
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("tutorial_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x800F10 (native ctor).
		inst->SetField60(&Handler_800F10);

		inst->AddMember(0x7cb, nullptr, 0);
		inst->AddMember(0x7cc, nullptr, 0);
		inst->AddMember(0x7cd, nullptr, 0);
		inst->AddMember(0x7ce, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_800F10, &State_801950);
		inst->AddMethod(0x13c, &Handler_800F10, &State_800F90);
		inst->AddMethod(0x1e8, &Handler_801160, &State_8011E0);
		inst->AddMethod(0x1f0, &Handler_801160, &State_8012E0);
		inst->AddMethod(0x1f1, &Handler_801160, &State_8019A0);
		inst->AddMethod(0x1f2, &Handler_801160, &State_801370);
		inst->AddMethod(0x1f3, &Handler_801160, &State_8019C0);

		inst->AddLocal(&Handler_800F10, tINTEGER);
		inst->AddLocal(&Handler_800F10, tINTEGER);
		inst->AddLocal(&Handler_800F10, tTRUTH);
		inst->AddLocal(&Handler_801160, nullptr);
		inst->AddLocal(&Handler_801160, tINTEGER);
		inst->AddLocal(&Handler_801160, tINTEGER);
		inst->AddLocal(&Handler_8013F0, tINTEGER);
		inst->AddLocal(&Handler_8013F0, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

tutorial_ctrl::Create();
