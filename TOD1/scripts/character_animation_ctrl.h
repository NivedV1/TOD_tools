class character_animation_ctrl : public Scriptbaked
{
public:
	static bool IsRegisteredNode(Node* node)
	{
		if (!node)
			return false;
		for (int b = 0; b < 6; ++b)
			for (Entity* e : g_AssetManager->m_NodesList[b])
				if ((Node*)e == node)
					return true;
		return false;
	}
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / 4];
		return IsRegisteredNode(result) ? result : nullptr;
	}
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}
	static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	static void PollEntityProp_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}
	//  Purpose: read a params word as float bits.
	static float ParamFloat(Node* node, int byteOffset)
	{
		const uint32_t bits = ParamWord(node, byteOffset);
		float value;
		std::memcpy(&value, &bits, sizeof(value));
		return value;
	}
	//  Purpose: write a float into a params word (bit copy).
	static void SetParamFloat(Node* node, int byteOffset, const float value)
	{
		uint32_t bits;
		std::memcpy(&bits, &value, sizeof(bits));
		SetParamWord(node, byteOffset, bits);
	}
	// Read an animation or cache entity from the port's live list storage.
	static uint32_t ListElemWord(const uint32_t listWord, const int index)
	{
		const auto* listType = static_cast<const ListType*>(GlobalScriptsArray[65]);
		return listType ? listType->ReadElementWord(listWord, index) : 0;
	}
	// Bound animation selections by the number of initialized list entries.
	static int ListCountWord(uint32_t listWord)
	{
		auto* listType = static_cast<DataType*>(GlobalScriptsArray[65]);
		int count = 0;
		int* args[] = { &count, reinterpret_cast<int*>(&listWord) };
		if (listType)
			listType->PerformOperation(5, args);
		return count;
	}
	//  Purpose: HasPropertyId gate (@0x86A130): ga = {0, propWord}
	//  through Node::HasPropertyId; true when ga[0] comes back set.
	static bool HasPropertyWord(Node* node, const uint32_t propertyWord)
	{
		int ga[2] = { 0, (int)propertyWord };
		if (node && node->m_ScriptEntity)
			node->HasPropertyId(ga);
		return ga[0] != 0;
	}
	//  Purpose: s_genericres slot (GlobalScriptsArray[255], two
	//  entity words) ReturnNew (@0x87AE70) for Handler_50D430
	//  slot 7 (Conveyor_root GenericResReturnNew precedent).
	static void GenericResReturnNew(int& slot)
	{
		slot = (int)(uintptr_t)new uint32_t[2]();
	}
	//  Purpose: s_genericres slot Delete (@0x87AE10); native does
	//  not null the slot, the port zeroes it (frame is dead).
	static void GenericResDelete(int& slot)
	{
		delete[] (uint32_t*)(uintptr_t)(uint32_t)slot;
		slot = 0;
	}
	//  Purpose: native 0x4778D0 ReleaseMemory on an owned string
	//  word (master_control_load_ctrl ReleaseStringWord_4778D0
	//  copy): free the pool-strdup copy; slot not nulled natively,
	//  the port zeroes it (callers overwrite or frame is dead).
	static void ReleaseStringWord_4778D0(uint32_t& word)
	{
		if (word)
		{
			delete[] (char*)(uintptr_t)word;
			word = 0;
		}
	}
	//  Purpose: VM pair helper @0x629490 (character_player_ai
	//  copy): pair[0] = pair[1], cleared to 0 when that node is
	//  tagged for unload (Node::GetIsTaggedForUnload @88D490).
	static void Helper_629490(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		uint32_t value = pair[1];
		Node* const target = (Node*)(uintptr_t)value;
		if (value != 0 && target && IsRegisteredNode(target) && target->GetIsTaggedForUnload())
			value = 0;
		pair[0] = value;
	}
	//  Purpose: modelled advance step of native @0x629A10 pair
	//  helper (Trigger_Condition_Logical Pair_629A10 copy):
	//  pair[0] = pair[1], or its next sibling when pair[1] is
	//  named "NodeCursor"; null input yields 0.
	static void Helper_629A10(ScriptThread*, uint32_t pair[2])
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
	//  Purpose: VM pair helper @0x62E110 (character_player_ai
	//  copy): clear the target node's Disable bit via
	//  SetFlags(flags & 0xFFE) unless CommonScriptNode
	//  params[0x88] is set.
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || ParamWord(CommonScriptNode, 0x88) != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target || !IsRegisteredNode(target))
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}
	//  Purpose: native @0x62E140 helper (character_root copy):
	//  set the target node's Disable bit via
	//  SetFlags((flags & 0xFFE) | 1) unless target is this
	//  node's params[0x84], params[0x88] is set, or target null.
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xffe) | 1));
	}
	//  Purpose: native @0x62E1B0 flag helper (Door_AICtrl copy,
	//  cdecl (thread, pair) with pair = {nodeWord, maskWord}):
	//  node SetFlags((flags & ~mask) & 0xFFF).
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		const uint32_t mask = pair[1];
		target->SetFlags((int)((target->m_Flags.m_Flags & ~mask) & 0xFFF));
	}
	//  Purpose: float sine polynomial (@0x465AA0, callee-free
	//  leaf; character_player_ai Helper_465AA0 copy).
	static float Helper_465AA0(float x)
	{
		int sign = (x < 0.0f) ? -1 : 1;
		const float ax = (x < 0.0f) ? -x : x;
		if (ax > 210828720.0f)
			return 0.0f;
		const float scaled = ax * 0.31830987334251404f + 0.5f;
		const int q = (scaled == scaled) ? (int)scaled : (-2147483647 - 1);
		if (q & 1)
			sign = -sign;
		const float r = ax - (float)q * 3.1415927410125732f;
		if (r > -0.0001726334885461256f && r < 0.0001726334885461256f)
			return (float)sign * r;
		const float r2 = r * r;
		float p = r2 * 2.6019031338364584e-06f;
		p = p - 0.00019807417993433774f;
		p = p * r2;
		p = p + 0.008333025500178337f;
		p = p * r2;
		p = p - 0.16666656732559204f;
		p = p * r2;
		p = p + 1.0f;
		p = p * r;
		return (float)sign * p;
	}
	//  Purpose: float cosine (@0x4659A0): sinf(x + pi/2) via
	//  the sine leaf above (character_player_ai copy).
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}
	//  Purpose: modelled StringType::Clone @0x5145F0 (called by
	//  State_50D700 with dst==src slot preloaded with the
	//  params[0xE4] node's name from GetName @0x48C3E0; the
	//  master_control_load_ctrl note records the native body as
	//  not statically decodable through its thunk, so the
	//  observable effect is modelled: an owned copy of the
	//  source string, paired with ReleaseStringWord_4778D0).
	static uint32_t StringClone_5145F0(const char* src)
	{
		if (!src)
			return 0;
		char* const copy = new char[std::strlen(src) + 1];
		std::strcpy(copy, src);
		return (uint32_t)(uintptr_t)copy;
	}
	//  Purpose: shared speed-param body of the State_50F360
	//  family (states 0x92/0x5D8/0x5D9/0x5F2/0x5F3/0x5F6 and
	//  the arg-driven 0x677/0x678): marker 0x58 on the
	//  params[0xE8] node and zero its params[0x280]; write
	//  valueBits at params[byteOffset]; snapshot
	//  params[0x44/0x48/0x4C]; marker 0xB on this node;
	//  restore the three words; probe the params[0x30] node:
	//  HasPropertyId CacheScriptNode params[0x178] word
	//  (@0x86A130), and on success poll prop 0x1C
	//  (@0x869E80) -- zero polls fire TriggerGlobalScript
	//  (0x2ED, null) (@0x86A340) on the params[0x30] node.
	static void SpeedParamProbe(Node* node, const int byteOffset, const uint32_t valueBits)
	{
		Node* const targetE8 = ParamNode(node, 0xe8);
		if (targetE8)
			targetE8->_86B4B0(0x58);
		SetParamWord(targetE8, 0x280, 0);
		SetParamWord(node, byteOffset, valueBits);
		const uint32_t saved44 = ParamWord(node, 0x44);
		const uint32_t saved48 = ParamWord(node, 0x48);
		const uint32_t saved4c = ParamWord(node, 0x4c);
		if (node)
			node->_86B4B0(0xb);
		SetParamWord(node, 0x44, saved44);
		SetParamWord(node, 0x48, saved48);
		SetParamWord(node, 0x4c, saved4c);
		Node* const probe30 = ParamNode(node, 0x30);
		if (HasPropertyWord(probe30, ParamWord(CacheScriptNode, 0x178)))
		{
			uint32_t pollWord = 0;
			PollEntityProp_869E80(probe30, 0x1c, pollWord);
			if (pollWord == 0 && probe30)
				probe30->TriggerGlobalScript(0x2ed, nullptr);
		}
	}
	//  Purpose: list-cursor helper @0x50D2C0 (cdecl (thread);
	//  called by State_50D700 after the params[0xE4]/[0xE8]
	//  stores): first journals marker 6 on this node and
	//  runs list PerformOperation(9, {0, params[0x28] word})
	//  on GlobalScriptsArray[65] for each index 0..count-1
	//  (count = CommonScriptNode params[0x210] word); then
	//  walks siblings from *(this node +0x44) through
	//  Helper_629A10 advances under CommonScriptNode: each
	//  cursor node must HasPropertyId CacheScriptNode
	//  params[0xD8]; poll prop 0 on it, and when the index is
	//  in range of the params[0x28] list, journal marker 6,
	//  run PerformOperation(0xB, {index, params[0x28] word}).
	//  Saved callstack exits at once.
	static void Helper_50D2C0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		const int count = (int)ParamWord(CommonScriptNode, 0x210);
		for (int index = 0; index < count; ++index)
		{
			if (node)
				node->_86B4B0(6);
			uint32_t handle = ParamWord(node, 0x28);
			uint32_t opBuf[2] = { 0, (uint32_t)(uintptr_t)&handle };
			if (listType)
				listType->PerformOperation(9, (int*)opBuf);
		}
		uint32_t pair[2] = { 0, 0 };
		{
			Node* const savedNode = ScriptThread::CurrentScriptNode;
			const uint32_t cursorWord = *(const uint32_t*)((const char*)node + 0x44);
			pair[1] = cursorWord;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629A10(thread, pair);
			ScriptThread::CurrentScriptNode = savedNode;
		}
		while (!thread->HasSavedCallStack() && pair[0] != 0)
		{
			Node* const cursor = (Node*)(uintptr_t)pair[0];
			const bool hasProp = HasPropertyWord(cursor, ParamWord(CacheScriptNode, 0xd8));
			if (hasProp)
			{
				uint32_t pollWord = 0;
				PollEntityProp_869E80(cursor, 0, pollWord);
				const int32_t pollIndex = (int32_t)pollWord;
				if (node)
					node->_86B4B0(6);
				if (-1 < pollIndex && pollIndex < ListCountWord(ParamWord(node, 0x28)))
				{
					if (node)
						node->_86B4B0(6);
					int index = pollIndex;
					uint32_t value = (uint32_t)(uintptr_t)cursor;
					uint32_t handle = ParamWord(node, 0x28);
					int* opBuf[] = { &index, (int*)&value, (int*)&handle };
					if (listType)
						listType->PerformOperation(11, opBuf);
				}
			}
			uint32_t nextPair[2] = { 0, 0 };
			{
				Node* const savedNode = ScriptThread::CurrentScriptNode;
				const uint32_t nextWord = cursor ? *(const uint32_t*)((const char*)cursor + 0x34) : 0;
				nextPair[1] = nextWord;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_629A10(thread, nextPair);
				ScriptThread::CurrentScriptNode = savedNode;
			}
			pair[0] = nextPair[0];
			pair[1] = nextPair[1];
		}
	}
	//  Purpose: thread handler @0x50D270 (registered for method
	//  0x11E; also the StoreMethodInformation target of
	//  State_513690/State_50D700). State 0: state=1 and
	//  SetSleepTime(-1.0f, false) (@0x48F2E0), then return.
	//  States 1/2 gate on 2 (@0x48E8F0) when a saved callstack
	//  exists: result 1 stays, anything else pops the
	//  callstack (@0x48E470, no stack-size decrement). Other
	//  states pop the same way.
	static void Handler_50D270(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state == 0)
		{
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		if (state == 1 || state == 2)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
		}
		popTail();
	}
	//  Purpose: main thread handler @0x50D430 (field_60; thread
	//  handler for the other 113 methods; 22 registered locals
	//  spanning 39 stack dwords: words 0=tSTRING, 1=tTRUTH,
	//  2=tEntity, 3-5=tVECTOR, 6=tEntity, 7=s_genericres,
	//  8=tINTEGER, 9=tEntity, 10-13=tQUATERNION, 14=tEntity,
	//  15=tINTEGER, 16=tEntity, 17=tINTEGER, 18=tINTEGER,
	//  19=tEntity, 20=tTRUTH, 21-23=tVECTOR, 24=tINTEGER,
	//  25-27=tVECTOR, 28-31=tQUATERNION, 32-34=tVECTOR,
	//  35-38=tQUATERNION). State 0 adjusts 39 (@0x48E6A0),
	//  zeroes slot 0, ReturnNews slot 7 (@0x87AE70) and writes
	//  the identity quaternion (@0x9B70D4: 0,0,0,1) into
	//  slots 10-13, 28-31 and 35-38, then parks (state 1,
	//  sleeping flags, scene-time read, deadline -1). States
	//  1/2 gate on 2: -1 takes the pop tail (release string
	//  slot 0 @0x4778D0, Delete slot 7 @0x87AE10, stack size
	//  -= 39, pop callstack @0x48E470), 1 stays, else parks.
	//  Other states take the pop tail directly.
	static void Handler_50D430(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			ReleaseStringWord_4778D0(reinterpret_cast<uint32_t&>(thread->CurrentLocalSlot(0)));
			GenericResDelete(thread->CurrentLocalSlot(7));
			for (int i = 0; i < 0x27; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state == 0)
		{
			thread->AdjustStackSize(0x27);
			thread->CurrentLocalSlot(0) = 0;
			GenericResReturnNew(thread->CurrentLocalSlot(7));
			const float ident[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
			const int quatStarts[3] = { 10, 28, 35 };
			for (int q = 0; q < 3; ++q)
				for (int c = 0; c < 4; ++c)
					std::memcpy(&thread->CurrentLocalSlot(quatStarts[q] + c), &ident[c], sizeof(float));
		}
		else if (state == 1 || state == 2)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			popTail();
			return;
		}
		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}
	//  Purpose: thread proc @0x5134E0 (1 registered local,
	//  tINTEGER at slot 0; installed by State_513690's
	//  StoreMethodInformation). State 0 adjusts 1 and zeroes
	//  slot 0, then loops: while list element slot0 of this
	//  node's params[0x28] list (GlobalScriptsArray[65]) is
	//  null and slot0 <= CommonScriptNode params[0x210]-1,
	//  journal marker 6 and increment slot0. When element
	//  is non-null: journal marker 6, TriggerGlobalScript
	//  (0x11E) on this node, refresh the local base, repeat.
	//  When slot0 passes the count-1 bound: marker 6, poll
	//  prop 1 set 0 (AddScriptProperty @0x869EA0 on this
	//  node), marker 7, params[0x2C] = 0, marker 6, marker 8,
	//  params[0x30] = list element params[0x2C], marker 6,
	//  TriggerGlobalScript(0x59D) on this node, then the
	//  state-2 gate. States 1/2 gate on 1 (state 1) / 2
	//  (state 2): shared pop tail drops 1 stack word and
	//  pops the callstack. REA pseudocode + objdump verified.
	static void Local_5134E0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state == 1)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
			thread->CurrentLocalSlot(0) = thread->CurrentLocalSlot(0) + 1;
			goto Loop;
		}
		if (state == 2)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result != -1 && result == 1)
					return;
			}
			popTail();
			return;
		}
		if (state != 0)
		{
			popTail();
			return;
		}
		thread->AdjustStackSize(1);
		thread->CurrentLocalSlot(0) = 0;
	Loop:
		for (;;)
		{
			const int32_t index = thread->CurrentLocalSlot(0);
			if ((int)ParamWord(CommonScriptNode, 0x210) - 1 < index)
			{
				if (node)
					node->_86B4B0(6);
				{
					uint32_t zero = 0;
					Node* const elem0 = (Node*)(uintptr_t)ListElemWord(ParamWord(node, 0x28), 0);
					if (elem0 && IsRegisteredNode(elem0) && elem0->m_ScriptEntity)
						elem0->AddScriptProperty(1, &zero);
				}
				if (node)
					node->_86B4B0(7);
				SetParamWord(node, 0x2c, 0);
				if (node)
					node->_86B4B0(6);
				if (node)
					node->_86B4B0(8);
				SetParamWord(node, 0x30, ListElemWord(ParamWord(node, 0x28), (int)ParamWord(node, 0x2c)));
				if (node)
					node->_86B4B0(6);
				{
					Node* const elem0 = (Node*)(uintptr_t)ListElemWord(ParamWord(node, 0x28), 0);
					if (elem0 && IsRegisteredNode(elem0))
						elem0->TriggerGlobalScript(0x59d, nullptr);
				}
				if (thread->HasSavedCallStack())
				{
					const int result = thread->PopFromStackAndSetCurrent(2);
					if (result == 1)
						return;
				}
				popTail();
				return;
			}
			if (node)
				node->_86B4B0(6);
			const uint32_t elemWord = ListElemWord(ParamWord(node, 0x28), index);
			if (elemWord != 0)
			{
				if (node)
					node->_86B4B0(6);
				Node* const elem = (Node*)(uintptr_t)elemWord;
				if (elem && IsRegisteredNode(elem))
					elem->TriggerGlobalScript(0x11e, nullptr);
				if (thread->HasSavedCallStack())
				{
					const int result = thread->PopFromStackAndSetCurrent(1);
					if (result == -1)
					{
						popTail();
						return;
					}
					if (result == 1)
						return;
				}
			}
			thread->CurrentLocalSlot(0) = index + 1;
		}
	}
	//  Purpose: method 0x90 state @0x50FA20: marker 0xC on
	//  this node, params[0x50] = args[0]; marker 0 on the
	//  params[0xE8] node, its params[0x24] = args[0].
	static void State_50FA20(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t value = ArgWord(args);
		if (node)
			node->_86B4B0(0xc);
		SetParamWord(node, 0x50, value);
		Node* const targetE8 = ParamNode(node, 0xe8);
		if (targetE8)
			targetE8->_86B4B0(0);
		SetParamWord(targetE8, 0x24, value);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x91 state @0x50F9D0: same shape as
	//  State_50FA20 with value 0 (marker 0xC on this node,
	//  params[0x50] = 0; marker 0 on the params[0xE8] node,
	//  its params[0x24] = 0).
	static void State_50F9D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xc);
		SetParamWord(node, 0x50, 0);
		Node* const targetE8 = ParamNode(node, 0xe8);
		if (targetE8)
			targetE8->_86B4B0(0);
		SetParamWord(targetE8, 0x24, 0);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x92 state @0x50F360: SpeedParamProbe
	//  with params[0x4C] = 6.0f bits (0x40C00000).
	static void State_50F360(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const float value = 6.0f;
		SpeedParamProbe(node, 0x4c, *reinterpret_cast<const uint32_t*>(&value));
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x94 state @0x50F6B0: marker 0xB on
	//  this node, zero params[0x44/0x48/0x4C]; when
	//  params[0xE4] != CommonScriptNode params[0x84]: marker
	//  0x58 on the params[0xE8] node with its params[0x280]
	//  = 1, marker 0x17 with paramsE8[0x98] = 0, copy the
	//  params[0xE4] node's params[0xBC/0xC0/0xC4] into
	//  paramsE8[0xA4/0xA8/0xAC] (marker 0x1A), re-read them
	//  into paramsE8[0xD0/0xD4/0xD8] (marker 0x1D), marker
	//  0x23 and zero paramsE8[0x108/0x10C/0x110]. Finally
	//  TriggerGlobalScript(0x5F7, null) on params[0x30].
	static void State_50F6B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xb);
		SetParamWord(node, 0x44, 0);
		SetParamWord(node, 0x48, 0);
		SetParamWord(node, 0x4c, 0);
		if (ParamWord(node, 0xe4) != ParamWord(CommonScriptNode, 0x84))
		{
			Node* const targetE8 = ParamNode(node, 0xe8);
			if (targetE8)
				targetE8->_86B4B0(0x58);
			SetParamWord(targetE8, 0x280, 1);
			if (targetE8)
				targetE8->_86B4B0(0x17);
			SetParamWord(targetE8, 0x98, 0);
			Node* const sourceE4 = ParamNode(node, 0xe4);
			const uint32_t wordBc = ParamWord(sourceE4, 0xbc);
			const uint32_t wordC0 = ParamWord(sourceE4, 0xc0);
			const uint32_t wordC4 = ParamWord(sourceE4, 0xc4);
			if (targetE8)
				targetE8->_86B4B0(0x1a);
			SetParamWord(targetE8, 0xa4, wordBc);
			SetParamWord(targetE8, 0xa8, wordC0);
			SetParamWord(targetE8, 0xac, wordC4);
			const uint32_t wordA4 = ParamWord(targetE8, 0xa4);
			const uint32_t wordA8 = ParamWord(targetE8, 0xa8);
			const uint32_t wordAc = ParamWord(targetE8, 0xac);
			if (targetE8)
				targetE8->_86B4B0(0x1d);
			SetParamWord(targetE8, 0xd0, wordA4);
			SetParamWord(targetE8, 0xd4, wordA8);
			SetParamWord(targetE8, 0xd8, wordAc);
			if (targetE8)
				targetE8->_86B4B0(0x23);
			SetParamWord(targetE8, 0x108, 0);
			SetParamWord(targetE8, 0x10c, 0);
			SetParamWord(targetE8, 0x110, 0);
		}
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x5f7, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x11E state @0x513690: install thread
	//  proc Local_5134E0 for this node via
	//  StoreMethodInformation(Handler_50D270, -1, Local_5134E0,
	//  node, GlobalScriptsArray[21]) (@0x48CDF0 wrapper; index
	//  (0xA3B7F8-0xA3B7A4)/4 = 21), then Decrease.
	static void State_513690(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_50D270, -1, &Local_5134E0, node, (Scriptbaked*)GlobalScriptsArray[21]);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x11F state @0x50EF10: locals slot 17
	//  (byte +0x44) = 0 and slot 18 (+0x48) = list count of
	//  the params[0x28] list; while slot17 <= slot18-1:
	//  marker 6 on this node, TriggerGlobalScript(0x11F,
	//  null) on list element slot17; saved callstack breaks;
	//  slot17++.
	static void State_50EF10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->CurrentLocalSlot(17) = 0;
		thread->CurrentLocalSlot(18) = ListCountWord(ParamWord(node, 0x28));
		if (node)
			node->_86B4B0(6);
		while (thread->CurrentLocalSlot(17) <= thread->CurrentLocalSlot(18) - 1)
		{
			if (node)
				node->_86B4B0(6);
			Node* const elem = (Node*)(uintptr_t)ListElemWord(ParamWord(node, 0x28), thread->CurrentLocalSlot(17));
			if (elem && IsRegisteredNode(elem))
				elem->TriggerGlobalScript(0x11f, nullptr);
			if (thread->HasSavedCallStack())
				break;
			thread->CurrentLocalSlot(17) = thread->CurrentLocalSlot(17) + 1;
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x13A state @0x50D700: parent-of-parent
	//  (node->m_Parent->m_Parent via +0x40/+0x40 reads) into
	//  params[0xE4] (marker 0x25), its params[0x68] into
	//  params[0xE8] (marker 0x26), that node's params[0x70]
	//  into params[0xEC] (marker 0x27). Helper_50D2C0 runs;
	//  saved callstack returns. FindNode "CommonAnims" on the
	//  CommonScriptNode params[0x9C] node into params[0x18]
	//  (marker 2); saved check. Marker 0, FindNode named by
	//  params[0x10] char* on the same Common node into
	//  params[0x1C] (marker 3); saved check. When the second
	//  find is null: slot 0 (tSTRING) = StringClone of the
	//  params[0xE4] node's name (old slot released @0x4778D0).
	//  Marker 4, params[0x20] = params[0x1C]; parent user
	//  type |= 0x20 (@0x48F390/@0x48F3A0); StoreMethodInfo
	//  (Handler_50D430, 0, Handler_50D270, node,
	//  GlobalScriptsArray[21]) (@0x48CE10).
	static void State_50D700(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		Node* const grandparent = parent ? parent->m_Parent : nullptr;
		if (node)
			node->_86B4B0(0x25);
		SetParamWord(node, 0xe4, (uint32_t)(uintptr_t)grandparent);
		if (node)
			node->_86B4B0(0x26);
		SetParamWord(node, 0xe8, ParamWord(grandparent, 0x68));
		if (node)
			node->_86B4B0(0x27);
		SetParamWord(node, 0xec, ParamWord(ParamNode(node, 0xe4), 0x70));
		Helper_50D2C0(thread);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			Node* const common9c = ParamNode(CommonScriptNode, 0x9c);
			int findBuf[2] = { 0, (int)(uintptr_t)"CommonAnims" };
			if (common9c)
				common9c->FindNode_Impl(findBuf);
			if (node)
				node->_86B4B0(2);
			SetParamWord(node, 0x18, (uint32_t)findBuf[0]);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			if (node)
				node->_86B4B0(0);
			Node* const common9c = ParamNode(CommonScriptNode, 0x9c);
			const char* const name = (const char*)(uintptr_t)ParamWord(node, 0x10);
			int findBuf[2] = { 0, (int)(uintptr_t)name };
			if (common9c)
				common9c->FindNode_Impl(findBuf);
			if (node)
				node->_86B4B0(3);
			SetParamWord(node, 0x1c, (uint32_t)findBuf[0]);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (findBuf[0] == 0)
			{
				Node* const sourceE4 = ParamNode(node, 0xe4);
				const char* const srcName = sourceE4 ? sourceE4->GetName() : nullptr;
				const uint32_t cloned = StringClone_5145F0(srcName);
				ReleaseStringWord_4778D0(reinterpret_cast<uint32_t&>(thread->CurrentLocalSlot(0)));
				thread->CurrentLocalSlot(0) = (int)cloned;
			}
		}
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x20, ParamWord(node, 0x1c));
		if (parent)
			parent->SetUserType(parent->GetUserType() | 0x20);
		thread->StoreMethodInformation(&Handler_50D430, 0, &Handler_50D270, node, (Scriptbaked*)GlobalScriptsArray[21]);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x13B state @0x50D890: FindNode "bip"
	//  on the parent node (result kept), FindNode "chin" on
	//  that result; marker 0x30 on this node, params[0x110]
	//  = second find result.
	static void State_50D890(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		int findBip[2] = { 0, (int)(uintptr_t)"bip" };
		if (parent)
			parent->FindNode_Impl(findBip);
		Node* const bipNode = (Node*)(uintptr_t)(uint32_t)findBip[0];
		int findChin[2] = { 0, (int)(uintptr_t)"chin" };
		if (bipNode && IsRegisteredNode(bipNode))
			bipNode->FindNode_Impl(findChin);
		if (node)
			node->_86B4B0(0x30);
		SetParamWord(node, 0x110, (uint32_t)findChin[0]);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x13C state @0x50D620: run
	//  Helper_629490 (under CommonScriptNode) on pairs built
	//  from params[0x94], then [0x90], then [0xA8], journalling
	//  markers 0x17/0x16/0x1A on this node before each store;
	//  saved callstack after each of the first two stops.
	static void State_50D620(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const int offsets[3] = { 0x94, 0x90, 0xa8 };
		const uint32_t markers[3] = { 0x17, 0x16, 0x1a };
		for (int i = 0; i < 3; ++i)
		{
			uint32_t pair[2] = { 0, ParamWord(node, offsets[i]) };
			Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629490(thread, pair);
			ScriptThread::CurrentScriptNode = savedNode;
			if (node)
				node->_86B4B0(markers[i]);
			SetParamWord(node, offsets[i], pair[0]);
			if (i < 2 && thread->HasSavedCallStack())
				break;
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x174 state @0x5132F0:
	//  TriggerGlobalScript(0x323) on this node with buffer
	//  {1, 0x22}.
	static void State_5132F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[2] = { 1, 0x22 };
		if (node)
			node->TriggerGlobalScript(0x323, buf);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x177 state @0x510700:
	//  TriggerGlobalScript(0x177, null) on the params[0x30]
	//  node.
	static void State_510700(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x177, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x183 state @0x510A00:
	//  TriggerGlobalScript(0x183, null) on the params[0xE4]
	//  node's params[0x58] node; saved check; marker 0x11 on
	//  that node's params[0x28] node and zero its
	//  params[0x4C]; TriggerGlobalScript(0x183, null) on
	//  params[0x30]; saved check; SendScript(-11, null) to
	//  the params[0xE8] node.
	static void State_510A00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target58 = ParamNode(ParamNode(node, 0xe4), 0x58))
			target58->TriggerGlobalScript(0x183, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			Node* const target28 = ParamNode(ParamNode(node, 0xe4), 0x28);
			if (target28)
				target28->_86B4B0(0x11);
			SetParamWord(target28, 0x4c, 0);
		}
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x183, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0xe8), -11, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x18D state @0x510B00: when args[0]
	//  != 0: marker 6 on this node; AddScriptProperty(4,
	//  &args0) on list element 4 of the params[0x28] list
	//  (@0x869EA0); AddScriptProperty(4, &args0) again on
	//  the params[0xE4] node's params[0x58] node; marker 6;
	//  CallPropertySetter(0x2B5, &args1) (@0x86A6C0) on list
	//  element 4; TriggerGlobalScript(0x323) on this node
	//  with buffer {4, 0x2E}.
	static void State_510B00(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
		if (argWords && argWords[0] != 0)
		{
			if (node)
				node->_86B4B0(6);
			uint32_t value0 = argWords[0];
			Node* const elem4 = (Node*)(uintptr_t)ListElemWord(ParamWord(node, 0x28), 4);
			if (elem4 && IsRegisteredNode(elem4) && elem4->m_ScriptEntity)
				elem4->AddScriptProperty(4, &value0);
			uint32_t value0b = argWords[0];
			Node* const target58 = ParamNode(ParamNode(node, 0xe4), 0x58);
			if (target58)
				target58->AddScriptProperty(4, &value0b);
			if (node)
				node->_86B4B0(6);
			uint32_t value1 = argWords[1];
			Node* const elem4b = (Node*)(uintptr_t)ListElemWord(ParamWord(node, 0x28), 4);
			if (elem4b && IsRegisteredNode(elem4b))
				elem4b->CallPropertySetter(0x2b5, &value1);
			uint32_t buf[2] = { 4, 0x2e };
			if (node)
				node->TriggerGlobalScript(0x323, buf);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x194 state @0x510680:
	//  TriggerGlobalScript(0x194, null) on the params[0x30]
	//  node.
	static void State_510680(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x194, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x1C3 state @0x50FF90:
	//  TriggerGlobalScript(0x1C3) on the params[0x30] node
	//  with a 3-word copy of the sender args buffer.
	static void State_50FF90(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
		uint32_t buf[3] = { 0, 0, 0 };
		if (argWords)
		{
			buf[0] = argWords[0];
			buf[1] = argWords[1];
			buf[2] = argWords[2];
		}
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x1c3, buf);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x1D7 state @0x50EC00: marker 0xDC on
	//  the CacheScriptNode; TriggerScript(0x49, 0xFB,
	//  {params[0x110]}) (@0x86A2B0) on element 173 of the
	//  CacheScriptNode params[0x3F0] list; saved check;
	//  SendScript(-5, {this node, 0xC}) to the Cache
	//  params[0x254] node's params[0x50] node (@0x869E60);
	//  saved check; SendScript(-5, {this node, 0x14}) to
	//  the same node.
	static void State_50EC00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xdc);
		{
			uint32_t buf[1] = { ParamWord(node, 0x110) };
			Node* const elem = (Node*)(uintptr_t)ListElemWord(ParamWord(CacheScriptNode, 0x3f0), 173);
			if (elem && IsRegisteredNode(elem))
				elem->TriggerScript(0x49, 0xfb, (const uint8_t*)buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[2] = { (uint32_t)(uintptr_t)node, 0xc };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50), -5, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[2] = { (uint32_t)(uintptr_t)node, 0x14 };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50), -5, buf);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x218 state @0x50FF70:
	//  TriggerGlobalScript(0x218, null) on the params[0x30]
	//  node.
	static void State_50FF70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x218, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x21B state @0x510830: slot 20 = 0;
	//  marker 6; when element 20 of the params[0x28] list
	//  is non-null: TriggerGlobalScript(0x21B, {args[0]})
	//  on params[0x30]; saved bail; marker 6; poll prop
	//  0x12 on list element 18 -- equal to args[0]: TGS
	//  (0x600, null) on the params[0xE4] params[0x58] node;
	//  saved bail; poll prop 10 on the params[0xE4]
	//  params[0x28] node, marker 0x11 on that node and store
	//  poll at its params[0x4C]; TGS(0x323, {5, 0x2B}) on
	//  this node; saved bail; slot 20 = 1. Unequal: when
	//  params[0xE4] == CommonScriptNode params[0x84],
	//  SendScript(-7, null) to the Cache params[0x254]
	//  node; saved bail. Tail: marker 0x28, params[0xF0]
	//  = slot 20.
	static void State_510830(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t arg0 = ArgWord(args);
		thread->CurrentLocalSlot(20) = 0;
		if (node)
			node->_86B4B0(6);
		if (ListElemWord(ParamWord(node, 0x28), 20) != 0)
		{
			uint32_t buf[1] = { arg0 };
			if (Node* const target30 = ParamNode(node, 0x30))
				target30->TriggerGlobalScript(0x21b, buf);
			if (!thread->HasSavedCallStack())
			{
				if (node)
					node->_86B4B0(6);
				uint32_t pollWord = 0;
				Node* const elem18 = (Node*)(uintptr_t)ListElemWord(ParamWord(node, 0x28), 18);
				PollEntityProp_869E80(elem18 && IsRegisteredNode(elem18) ? elem18 : nullptr, 0x12, pollWord);
				if (pollWord == arg0)
				{
					if (Node* const target58 = ParamNode(ParamNode(node, 0xe4), 0x58))
						target58->TriggerGlobalScript(0x600, nullptr);
					if (!thread->HasSavedCallStack())
					{
						Node* const target28 = ParamNode(ParamNode(node, 0xe4), 0x28);
						uint32_t poll10 = 0;
						PollEntityProp_869E80(target28, 10, poll10);
						if (target28)
							target28->_86B4B0(0x11);
						SetParamWord(target28, 0x4c, poll10);
						uint32_t buf323[2] = { 5, 0x2b };
						if (node)
							node->TriggerGlobalScript(0x323, buf323);
						if (!thread->HasSavedCallStack())
							thread->CurrentLocalSlot(20) = 1;
					}
				}
				else if (ParamWord(node, 0xe4) == ParamWord(CommonScriptNode, 0x84))
				{
					SendScript(ParamNode(CacheScriptNode, 0x254), -7, nullptr);
				}
			}
		}
		if (!thread->HasSavedCallStack())
		{
			if (node)
				node->_86B4B0(0x28);
			SetParamWord(node, 0xf0, (uint32_t)thread->CurrentLocalSlot(20));
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x250 state @0x510720:
	//  TriggerGlobalScript(0x250, null) on the params[0x30]
	//  node.
	static void State_510720(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x250, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x254 state @0x510740:
	//  TriggerGlobalScript(0x254, null) on the params[0x30]
	//  node; saved check; marker 6; when params[0x30] word
	//  != list element 16 of the params[0x28] list: marker
	//  6, and when that element is non-null: marker 6,
	//  TriggerGlobalScript(0x322, null) on the element.
	static void State_510740(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x254, nullptr);
		if (!thread->HasSavedCallStack())
		{
			if (node)
				node->_86B4B0(6);
			const uint32_t elem16 = ListElemWord(ParamWord(node, 0x28), 16);
			if (ParamWord(node, 0x30) != elem16)
			{
				if (node)
					node->_86B4B0(6);
				if (elem16 != 0)
				{
					if (node)
						node->_86B4B0(6);
					Node* const elem = (Node*)(uintptr_t)elem16;
					if (elem && IsRegisteredNode(elem))
						elem->TriggerGlobalScript(0x322, nullptr);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x257 state @0x510410: marker 0x29
	//  on this node; params[0xF4] = 1; marker 6;
	//  AddScriptProperty(3, {1}) on list element 0 of the
	//  params[0x28] list; marker 6; TriggerGlobalScript
	//  (0x5EA, null) on that element.
	static void State_510410(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x29);
		SetParamWord(node, 0xf4, 1);
		if (node)
			node->_86B4B0(6);
		Node* const elem0 = (Node*)(uintptr_t)ListElemWord(ParamWord(node, 0x28), 0);
		{
			uint32_t value = 1;
			if (elem0 && IsRegisteredNode(elem0) && elem0->m_ScriptEntity)
				elem0->AddScriptProperty(3, &value);
		}
		if (node)
			node->_86B4B0(6);
		if (elem0 && IsRegisteredNode(elem0))
			elem0->TriggerGlobalScript(0x5ea, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x258 state @0x510510: marker 0x29
	//  on this node; params[0xF4] = 0; marker 1 on the
	//  params[0xE8] node, its params[0x28] = 0;
	//  TriggerGlobalScript(0x41E, null) on params[0x30].
	static void State_510510(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x29);
		SetParamWord(node, 0xf4, 0);
		Node* const targetE8 = ParamNode(node, 0xe8);
		if (targetE8)
			targetE8->_86B4B0(1);
		SetParamWord(targetE8, 0x28, 0);
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x41e, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x259 state @0x510490: when
	//  params[0x6C] != 1: marker 6; AddScriptProperty(3,
	//  {0}) on list element 0 of the params[0x28] list;
	//  marker 0x29 on this node; params[0xF4] = 0; marker
	//  1 on the params[0xE8] node, its params[0x28] = 0.
	static void State_510490(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x6c) != 1)
		{
			if (node)
				node->_86B4B0(6);
			Node* const elem0 = (Node*)(uintptr_t)ListElemWord(ParamWord(node, 0x28), 0);
			uint32_t value = 0;
			if (elem0 && IsRegisteredNode(elem0) && elem0->m_ScriptEntity)
				elem0->AddScriptProperty(3, &value);
			if (node)
				node->_86B4B0(0x29);
			SetParamWord(node, 0xf4, 0);
			Node* const targetE8 = ParamNode(node, 0xe8);
			if (targetE8)
				targetE8->_86B4B0(1);
			SetParamWord(targetE8, 0x28, 0);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x25A state @0x5112A0: when args[0]
	//  != 0: TriggerGlobalScript(0x322, null) on this
	//  node; saved check; marker 0x2A, params[0xF8] = 1;
	//  marker 0x3A on the params[0xE8] node, its
	//  params[0x1EC] = args[1]; marker 0x17,
	//  params[0x94] = args[0]; world pos (@0x88CA80) into
	//  params[0x98/0x9C/0xA0] (marker 0x18); saved check;
	//  TriggerGlobalScript(0x323) on this node with
	//  buffer {5, 0x11}.
	static void State_5112A0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
		Node* const marker = argWords ? (Node*)(uintptr_t)argWords[0] : nullptr;
		if (marker && IsRegisteredNode(marker))
		{
			if (node)
				node->TriggerGlobalScript(0x322, nullptr);
			//  Port shim: the dispatcher leaves a synthetic ref after a nested
			//  send that scheduled no continuation. This state is linear (no
			//  gate to resume at), so consume that ref; otherwise the teleport
			//  returns before recording the marker or entering the slide-wire
			//  movement state (verified under GDB).
			thread->ConsumeSyntheticCallRef();
			if (!thread->HasSavedCallStack())
			{
				if (node)
					node->_86B4B0(0x2a);
				SetParamWord(node, 0xf8, 1);
				Node* const targetE8 = ParamNode(node, 0xe8);
				if (targetE8)
					targetE8->_86B4B0(0x3a);
				SetParamWord(targetE8, 0x1ec, argWords[1]);
				if (node)
					node->_86B4B0(0x17);
				SetParamWord(node, 0x94, argWords[0]);
				Vector4f worldPos;
				worldPos.x = 0.0f;
				worldPos.y = 0.0f;
				worldPos.z = 0.0f;
				worldPos.a = 0.0f;
				// At 0x511331 the receiver is the supplied teleport marker.
				marker->GetWorldPos(worldPos);
				if (node)
					node->_86B4B0(0x18);
				uint32_t posWords[3];
				std::memcpy(posWords, &worldPos, sizeof(posWords));
				SetParamWord(node, 0x98, posWords[0]);
				SetParamWord(node, 0x9c, posWords[1]);
				SetParamWord(node, 0xa0, posWords[2]);
				if (!thread->HasSavedCallStack())
				{
					uint32_t buf[2] = { 5, 0x11 };
					if (node)
						node->TriggerGlobalScript(0x323, buf);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x299 state @0x510A80:
	//  TriggerGlobalScript(0x299, null) on the params[0x30]
	//  node.
	static void State_510A80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x299, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x29F state @0x510AA0:
	//  TriggerGlobalScript(0x29F, null) on the params[0x30]
	//  node.
	static void State_510AA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x29f, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x322 state @0x510100: marker 6 on
	//  this node; TriggerGlobalScript(0x322, null) on list
	//  element 16 of the params[0x28] list.
	static void State_510100(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(6);
		Node* const elem16 = (Node*)(uintptr_t)ListElemWord(ParamWord(node, 0x28), 16);
		if (elem16 && IsRegisteredNode(elem16))
			elem16->TriggerGlobalScript(0x322, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x323 state @0x50ED50 (list cursor
	//  switch): marker 6; when -1 < args[0] < params[0x28]
	//  list count: marker 6, slot 14 = element args[0];
	//  when slot14 != 0: AddScriptProperty(1, &args[1]) and
	//  TriggerGlobalScript(0x59C, null) on slot14 node;
	//  saved bail; poll prop 2 on slot14 -- non-zero:
	//  slot 15 = params[0x2C]; marker 7; params[0x2C] =
	//  args[0]; marker 6; when -1 < slot15, slot15 !=
	//  params[0x2C] and args[0] < count: marker 6, slot 16
	//  = element slot15, non-zero: TriggerGlobalScript
	//  (0x59E, null) on slot16 node; saved bail. Tail of
	//  the poll branch: marker 6, marker 8,
	//  params[0x30] = element params[0x2C];
	//  TriggerGlobalScript(0x59D, null) on slot14 node.
	static void State_50ED50(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
		if (node)
			node->_86B4B0(6);
		if (argWords && (int32_t)argWords[0] > -1 && (int32_t)argWords[0] < ListCountWord(ParamWord(node, 0x28)))
		{
			if (node)
				node->_86B4B0(6);
			const uint32_t elemWord = ListElemWord(ParamWord(node, 0x28), (int32_t)argWords[0]);
			thread->CurrentLocalSlot(14) = (int)elemWord;
			if (elemWord != 0)
			{
				Node* const elemNode = (Node*)(uintptr_t)elemWord;
				uint32_t value1 = argWords[1];
				if (elemNode && IsRegisteredNode(elemNode) && elemNode->m_ScriptEntity)
					elemNode->AddScriptProperty(1, &value1);
				if (elemNode && IsRegisteredNode(elemNode))
					elemNode->TriggerGlobalScript(0x59c, nullptr);
				if (!thread->HasSavedCallStack())
				{
					uint32_t pollWord = 0;
					PollEntityProp_869E80(elemNode && IsRegisteredNode(elemNode) ? elemNode : nullptr, 2, pollWord);
					if (pollWord != 0)
					{
						thread->CurrentLocalSlot(15) = (int)ParamWord(node, 0x2c);
						if (node)
							node->_86B4B0(7);
						SetParamWord(node, 0x2c, argWords[0]);
						if (node)
							node->_86B4B0(6);
						bool bailed = false;
						if ((int32_t)thread->CurrentLocalSlot(15) > -1 && (uint32_t)thread->CurrentLocalSlot(15) != ParamWord(node, 0x2c) && (int32_t)argWords[0] < ListCountWord(ParamWord(node, 0x28)))
						{
							if (node)
								node->_86B4B0(6);
							const uint32_t oldElemWord = ListElemWord(ParamWord(node, 0x28), thread->CurrentLocalSlot(15));
							thread->CurrentLocalSlot(16) = (int)oldElemWord;
							if (oldElemWord != 0)
							{
								Node* const oldElem = (Node*)(uintptr_t)oldElemWord;
								if (oldElem && IsRegisteredNode(oldElem))
									oldElem->TriggerGlobalScript(0x59e, nullptr);
								if (thread->HasSavedCallStack())
									bailed = true;
							}
						}
						if (!bailed)
						{
							if (node)
								node->_86B4B0(6);
							if (node)
								node->_86B4B0(8);
							SetParamWord(node, 0x30, ListElemWord(ParamWord(node, 0x28), (int32_t)ParamWord(node, 0x2c)));
							if (elemNode && IsRegisteredNode(elemNode))
								elemNode->TriggerGlobalScript(0x59d, nullptr);
						}
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x333 state @0x510140: when
	//  params[0x2C] == 0: marker 6; slot 19 = list element
	//  16 of the params[0x28] list; when non-zero:
	//  AddScriptProperty(4, &args[0]) on slot19 node;
	//  TriggerGlobalScript(0x40A, null) on params[0x30].
	static void State_510140(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x2c) == 0)
		{
			if (node)
				node->_86B4B0(6);
			const uint32_t elemWord = ListElemWord(ParamWord(node, 0x28), 16);
			thread->CurrentLocalSlot(19) = (int)elemWord;
			if (elemWord != 0)
			{
				Node* const elem = (Node*)(uintptr_t)elemWord;
				uint32_t value0 = ArgWord(args);
				if (elem && IsRegisteredNode(elem) && elem->m_ScriptEntity)
					elem->AddScriptProperty(4, &value0);
				if (Node* const target30 = ParamNode(node, 0x30))
					target30->TriggerGlobalScript(0x40a, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x409 state @0x510AC0: marker 0x28
	//  on this node; params[0xF0] = 0;
	//  TriggerGlobalScript(0x409, null) on params[0x30].
	static void State_510AC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x28);
		SetParamWord(node, 0xf0, 0);
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x409, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x40B state @0x5100A0: when
	//  params[0xF4] == 0: TriggerGlobalScript(0x40B, null)
	//  on the params[0x30] node.
	static void State_5100A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0xf4) == 0)
		{
			if (Node* const target30 = ParamNode(node, 0x30))
				target30->TriggerGlobalScript(0x40b, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x40C state @0x5100D0: when
	//  params[0xF4] == 0: TriggerGlobalScript(0x40C, null)
	//  on the params[0x30] node.
	static void State_5100D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0xf4) == 0)
		{
			if (Node* const target30 = ParamNode(node, 0x30))
				target30->TriggerGlobalScript(0x40c, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x40D state @0x510040: when
	//  params[0xF4] == 0: TriggerGlobalScript(0x40D, null)
	//  on the params[0x30] node.
	static void State_510040(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0xf4) == 0)
		{
			if (Node* const target30 = ParamNode(node, 0x30))
				target30->TriggerGlobalScript(0x40d, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x40E state @0x510070: when
	//  params[0xF4] == 0: TriggerGlobalScript(0x40E, null)
	//  on the params[0x30] node.
	static void State_510070(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0xf4) == 0)
		{
			if (Node* const target30 = ParamNode(node, 0x30))
				target30->TriggerGlobalScript(0x40e, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x40F state @0x5103F0:
	//  TriggerGlobalScript(0x40F, null) on the params[0x30]
	//  node.
	static void State_5103F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x40f, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x413 state @0x50FD10: when
	//  params[0xF4] == 0: TriggerGlobalScript(0x413, null)
	//  on the params[0x30] node.
	static void State_50FD10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0xf4) == 0)
		{
			if (Node* const target30 = ParamNode(node, 0x30))
				target30->TriggerGlobalScript(0x413, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x41E state @0x5105B0: when
	//  params[0xF4] == 0: marker 1 on the params[0xE8]
	//  node, its params[0x28] = 0; SendScript(-21, null)
	//  (@0x869E60 0xFFFFFFEB) to the params[0xE8] node;
	//  saved check; TriggerGlobalScript(0x41E, null) on
	//  params[0x30].
	static void State_5105B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0xf4) == 0)
		{
			Node* const targetE8 = ParamNode(node, 0xe8);
			if (targetE8)
				targetE8->_86B4B0(1);
			SetParamWord(targetE8, 0x28, 0);
			SendScript(targetE8, -21, nullptr);
			if (!thread->HasSavedCallStack())
			{
				if (Node* const target30 = ParamNode(node, 0x30))
					target30->TriggerGlobalScript(0x41e, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x42E state @0x5106E0:
	//  TriggerGlobalScript(0x42E, null) on the params[0x30]
	//  node.
	static void State_5106E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x42e, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x435 state @0x50FBD0: when
	//  params[0x2C] != 6: TriggerGlobalScript(0x323) on
	//  this node with buffer {6, 0x21}.
	static void State_50FBD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x2c) != 6)
		{
			uint32_t buf[2] = { 6, 0x21 };
			if (node)
				node->TriggerGlobalScript(0x323, buf);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x436 state @0x5101C0:
	//  TriggerGlobalScript(0x436, null) on the params[0x30]
	//  node.
	static void State_5101C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x436, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x583 state @0x50FAF0:
	//  TriggerGlobalScript(0x583, null) on the params[0x30]
	//  node.
	static void State_50FAF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x583, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x586 state @0x510640:
	//  TriggerGlobalScript(0x586, null) on the params[0x30]
	//  node.
	static void State_510640(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x586, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x588 state @0x5107F0:
	//  TriggerGlobalScript(0x588, null) on the params[0x30]
	//  node.
	static void State_5107F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x588, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x58A state @0x5101E0:
	//  TriggerGlobalScript(0x58A, null) on the params[0x30]
	//  node.
	static void State_5101E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x58a, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5AA state @0x510380:
	//  TriggerGlobalScript(0x5AA, null) on the params[0x30]
	//  node.
	static void State_510380(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x5aa, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5AD state @0x50FEE0:
	//  TriggerGlobalScript(0x5AD, null) on the params[0x30]
	//  node.
	static void State_50FEE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x5ad, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5AE state @0x50FC90:
	//  TriggerGlobalScript(0x5AE, null) on the params[0x30]
	//  node.
	static void State_50FC90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x5ae, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5AF state @0x50FCF0:
	//  TriggerGlobalScript(0x5AF, null) on the params[0x30]
	//  node.
	static void State_50FCF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x5af, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5B0 state @0x50FCD0:
	//  TriggerGlobalScript(0x5B0, null) on the params[0x30]
	//  node.
	static void State_50FCD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x5b0, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5B1 state @0x513330: marker 0x13
	//  on this node; params[0x84] = 0;
	//  TriggerGlobalScript(0x5B1, null) on params[0x30];
	//  saved check and params[0x84] == 0: velocity
	//  (@0x901B30 GetVelocity_Impl on this node) into
	//  params[0x78/0x7C/0x80] (marker 0x12 first).
	static void State_513330(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x13);
		SetParamWord(node, 0x84, 0);
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x5b1, nullptr);
		if (!thread->HasSavedCallStack() && ParamWord(node, 0x84) == 0)
		{
			Vector4f velocity;
			velocity.x = 0.0f;
			velocity.y = 0.0f;
			velocity.z = 0.0f;
			velocity.a = 0.0f;
			if (node)
			{
				//  Native calls the private _Impl (@0x901B30) on
				//  this node; the public GetVelocity (@0x50D240,
				//  character_root precedent) is used here.
				if (auto* const anim = dynamic_cast<AnimLayer*>(node))
					anim->GetVelocity(reinterpret_cast<uint32_t*>(&velocity));
			}
			if (node)
				node->_86B4B0(0x12);
			SetParamFloat(node, 0x78, velocity.x);
			SetParamFloat(node, 0x7c, velocity.y);
			SetParamFloat(node, 0x80, velocity.z);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5BC state @0x50FC10:
	//  TriggerGlobalScript(0x323) on this node with buffer
	//  {1, 0x13}.
	static void State_50FC10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[2] = { 1, 0x13 };
		if (node)
			node->TriggerGlobalScript(0x323, buf);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5BD state @0x510360:
	//  TriggerGlobalScript(0x5BD, null) on the params[0x30]
	//  node.
	static void State_510360(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x5bd, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5BE state @0x50FF00:
	//  TriggerGlobalScript(0x5BE, null) on the params[0x30]
	//  node.
	static void State_50FF00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x5be, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5BF state @0x50FF20:
	//  TriggerGlobalScript(0x5BF, null) on the params[0x30]
	//  node.
	static void State_50FF20(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x5bf, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5C2 state @0x50FD60:
	//  SendScript(-14, null) to the params[0xEC] node
	//  (@0x869E60 0xFFFFFFF2).
	static void State_50FD60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0xec), -14, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5D3 state @0x50FD80:
	//  SendScript(-31, null) to the params[0xEC] node
	//  (@0x869E60 0xFFFFFFE1).
	static void State_50FD80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0xec), -31, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5D4 state @0x50FDA0:
	//  SendScript(-32, null) to the params[0xEC] node
	//  (@0x869E60 0xFFFFFFE0).
	static void State_50FDA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0xec), -32, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5D5 state @0x50FDC0:
	//  SendScript(-33, null) to the params[0xEC] node
	//  (@0x869E60 0xFFFFFFDF).
	static void State_50FDC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0xec), -33, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5D6 state @0x50FDE0:
	//  SendScript(-34, null) to the params[0xEC] node
	//  (@0x869E60 0xFFFFFFDE).
	static void State_50FDE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0xec), -34, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5D7 state @0x50FE00:
	//  SendScript(-35, null) to the params[0xEC] node
	//  (@0x869E60 0xFFFFFFDD).
	static void State_50FE00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0xec), -35, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5D8 state @0x50F0F0:
	//  SpeedParamProbe with params[0x4C] = 3.0f bits
	//  (0x40400000).
	static void State_50F0F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const float value = 3.0f;
		SpeedParamProbe(node, 0x4c, *reinterpret_cast<const uint32_t*>(&value));
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5D9 state @0x50F430:
	//  SpeedParamProbe with params[0x4C] = 9.0f bits
	//  (0x41100000).
	static void State_50F430(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const float value = 9.0f;
		SpeedParamProbe(node, 0x4c, *reinterpret_cast<const uint32_t*>(&value));
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5DB state @0x5103A0: when
	//  params[0xF4] == 0: TriggerGlobalScript(0x323) on
	//  this node with buffer {1, 0x28}.
	static void State_5103A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0xf4) == 0)
		{
			uint32_t buf[2] = { 1, 0x28 };
			if (node)
				node->TriggerGlobalScript(0x323, buf);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5DD state @0x511B70:
	//  TriggerGlobalScript(0x5DD, null) on the params[0x30]
	//  node.
	static void State_511B70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x5dd, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5DF state @0x50EFF0:
	//  TriggerGlobalScript(0x5DF, &args0word) on the
	//  params[0x30] node (1-word copy of args[0]).
	static void State_50EFF0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { ArgWord(args) };
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x5df, buf);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5E0 state @0x511BB0:
	//  TriggerGlobalScript(0x5E0, null) on the params[0x30]
	//  node.
	static void State_511BB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x5e0, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5E3 state @0x511B90:
	//  TriggerGlobalScript(0x5E3, null) on the params[0x30]
	//  node.
	static void State_511B90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x5e3, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5EA state @0x510570: marker 1 on
	//  the params[0xE8] node; its params[0x28] = 1;
	//  TriggerGlobalScript(0x5EA, null) on params[0x30].
	static void State_510570(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const targetE8 = ParamNode(node, 0xe8);
		if (targetE8)
			targetE8->_86B4B0(1);
		SetParamWord(targetE8, 0x28, 1);
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x5ea, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5EF state @0x511BD0: marker 0x2E
	//  on this node; params[0x108] = 0;
	//  TriggerGlobalScript(0x5EF, null) on params[0x30].
	static void State_511BD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x2e);
		SetParamWord(node, 0x108, 0);
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x5ef, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5F2 state @0x50F1C0:
	//  SpeedParamProbe with params[0x44] = -3.0f bits
	//  (0xC0400000).
	static void State_50F1C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const float value = -3.0f;
		SpeedParamProbe(node, 0x44, *reinterpret_cast<const uint32_t*>(&value));
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5F3 state @0x50F290:
	//  SpeedParamProbe with params[0x44] = 3.0f bits
	//  (0x40400000).
	static void State_50F290(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const float value = 3.0f;
		SpeedParamProbe(node, 0x44, *reinterpret_cast<const uint32_t*>(&value));
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5F6 state @0x50F5E0:
	//  SpeedParamProbe with params[0x4C] = -4.0f bits
	//  (0xC0800000).
	static void State_50F5E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const float value = -4.0f;
		SpeedParamProbe(node, 0x4c, *reinterpret_cast<const uint32_t*>(&value));
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x5F7 state @0x510620:
	//  TriggerGlobalScript(0x5F7, null) on the params[0x30]
	//  node.
	static void State_510620(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x5f7, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x60F state @0x50FF40:
	//  TriggerGlobalScript(0x323) on this node with buffer
	//  {0, 0}.
	static void State_50FF40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[2] = { 0, 0 };
		if (node)
			node->TriggerGlobalScript(0x323, buf);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x612 state @0x510220: when
	//  params[0xF4] == 0: TriggerGlobalScript(0x612, null)
	//  on the params[0x30] node.
	static void State_510220(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0xf4) == 0)
		{
			if (Node* const target30 = ParamNode(node, 0x30))
				target30->TriggerGlobalScript(0x612, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x615 state @0x5102D0: dispatch on
	//  args[0] -- 3: TriggerGlobalScript(0x64F, null);
	//  4: (0x650, null); 6: (0x2F0, null); 8: (0x651,
	//  null) -- all on the params[0x30] node.
	static void State_5102D0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t mode = ArgWord(args);
		int scriptId = -1;
		if (mode == 3)
			scriptId = 0x64f;
		else if (mode == 4)
			scriptId = 0x650;
		else if (mode == 6)
			scriptId = 0x2f0;
		else if (mode == 8)
			scriptId = 0x651;
		if (scriptId >= 0)
		{
			if (Node* const target30 = ParamNode(node, 0x30))
				target30->TriggerGlobalScript(scriptId, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x619 state @0x50FB10: marker 6 on
	//  this node; slot 19 = list element 0 of the
	//  params[0x28] list; when non-zero:
	//  AddScriptProperty(4, &args[0]) on slot19 node
	//  (@0x869EA0).
	static void State_50FB10(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(6);
		const uint32_t elemWord = ListElemWord(ParamWord(node, 0x28), 0);
		thread->CurrentLocalSlot(19) = (int)elemWord;
		if (elemWord != 0)
		{
			Node* const elem = (Node*)(uintptr_t)elemWord;
			uint32_t value0 = ArgWord(args);
			if (elem && IsRegisteredNode(elem) && elem->m_ScriptEntity)
				elem->AddScriptProperty(4, &value0);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x61E state @0x50FB70: marker 6 on
	//  this node; slot 19 = list element 0 of the
	//  params[0x28] list; when non-zero:
	//  AddScriptProperty(5, &args[0]) on slot19 node
	//  (@0x869EA0).
	static void State_50FB70(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(6);
		const uint32_t elemWord = ListElemWord(ParamWord(node, 0x28), 0);
		thread->CurrentLocalSlot(19) = (int)elemWord;
		if (elemWord != 0)
		{
			Node* const elem = (Node*)(uintptr_t)elemWord;
			uint32_t value0 = ArgWord(args);
			if (elem && IsRegisteredNode(elem) && elem->m_ScriptEntity)
				elem->AddScriptProperty(5, &value0);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x621 state @0x510660:
	//  TriggerGlobalScript(0x621, null) on the params[0x30]
	//  node.
	static void State_510660(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x621, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x622 state @0x5106C0:
	//  TriggerGlobalScript(0x622, null) on the params[0x30]
	//  node.
	static void State_5106C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x622, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x623 state @0x5106A0:
	//  TriggerGlobalScript(0x623, null) on the params[0x30]
	//  node.
	static void State_5106A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x623, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x624 state @0x50EFC0:
	//  TriggerGlobalScript(0x624, &buf) on the params[0x30]
	//  node with a 1-word stack buffer (native passes an
	//  uninitialised word); args[0] = buf word afterwards.
	static void State_50EFC0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { 0 };
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x624, buf);
		if (args)
			*reinterpret_cast<uint32_t*>(args) = buf[0];
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x63D state @0x50FCB0:
	//  TriggerGlobalScript(0x63D, null) on the params[0x30]
	//  node.
	static void State_50FCB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x63d, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x64A state @0x50FE20:
	//  TriggerGlobalScript(0x64A, null) on the params[0x30]
	//  node.
	static void State_50FE20(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x64a, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x64B state @0x50FE40:
	//  TriggerGlobalScript(0x64B, null) on the params[0x30]
	//  node.
	static void State_50FE40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x64b, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x64C state @0x50FEC0:
	//  TriggerGlobalScript(0x64C, null) on the params[0x30]
	//  node.
	static void State_50FEC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x64c, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x64D state @0x510200:
	//  TriggerGlobalScript(0x64D, null) on the params[0x30]
	//  node.
	static void State_510200(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x64d, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x652 state @0x50FEA0:
	//  TriggerGlobalScript(0x652, null) on the params[0x30]
	//  node.
	static void State_50FEA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x652, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x65C state @0x50FE80:
	//  TriggerGlobalScript(0x65C, null) on the params[0x30]
	//  node.
	static void State_50FE80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x65c, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x664 state @0x510810:
	//  TriggerGlobalScript(0x664, null) on the params[0x30]
	//  node.
	static void State_510810(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x664, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x667 state @0x50FC50: marker 6 on
	//  this node; TriggerGlobalScript(0x667, null) on list
	//  element params[0x2C] of the params[0x28] list.
	static void State_50FC50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(6);
		Node* const elem = (Node*)(uintptr_t)ListElemWord(ParamWord(node, 0x28), (int32_t)ParamWord(node, 0x2c));
		if (elem && IsRegisteredNode(elem))
			elem->TriggerGlobalScript(0x667, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x671 state @0x50FAD0:
	//  TriggerGlobalScript(0x671, null) on the params[0x30]
	//  node.
	static void State_50FAD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x671, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x672 state @0x50FD40:
	//  TriggerGlobalScript(0x672, null) on the params[0x30]
	//  node.
	static void State_50FD40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x672, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x673 state @0x50FFE0: when
	//  params[0xF4] == 0: TriggerGlobalScript(0x673, null)
	//  on the params[0x30] node.
	static void State_50FFE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0xf4) == 0)
		{
			if (Node* const target30 = ParamNode(node, 0x30))
				target30->TriggerGlobalScript(0x673, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x674 state @0x510010: when
	//  params[0xF4] == 0: TriggerGlobalScript(0x674, null)
	//  on the params[0x30] node.
	static void State_510010(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0xf4) == 0)
		{
			if (Node* const target30 = ParamNode(node, 0x30))
				target30->TriggerGlobalScript(0x674, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x676 state @0x50ECE0: marker 0xDC
	//  on the CacheScriptNode; TriggerScript(0x49, 0xFB,
	//  {params[0x110]}) (@0x86A2B0) on element 173 of the
	//  CacheScriptNode params[0x3F0] list.
	static void State_50ECE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xdc);
		uint32_t buf[1] = { ParamWord(node, 0x110) };
		Node* const elem = (Node*)(uintptr_t)ListElemWord(ParamWord(CacheScriptNode, 0x3f0), 173);
		if (elem && IsRegisteredNode(elem))
			elem->TriggerScript(0x49, 0xfb, (const uint8_t*)buf);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x677 state @0x50F020:
	//  SpeedParamProbe with params[0x4C] = args[0] word.
	static void State_50F020(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SpeedParamProbe(node, 0x4c, ArgWord(args));
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x678 state @0x50F500:
	//  SpeedParamProbe with params[0x4C] = -args[0] float.
	static void State_50F500(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		float argFloat = 0.0f;
		{
			const uint32_t bits = ArgWord(args);
			std::memcpy(&argFloat, &bits, sizeof(argFloat));
		}
		const float negated = -argFloat;
		SpeedParamProbe(node, 0x4c, *reinterpret_cast<const uint32_t*>(&negated));
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x679 state @0x50F880: marker 0x58
	//  on the params[0xE8] node, zero its params[0x280];
	//  marker 0xB on this node; params[0x44/0x48/0x4C] =
	//  args[0..2]; then the shared probe (HasPropertyId
	//  Cache178 word on params[0x30], poll prop 0x1C zero
	//  fires TriggerGlobalScript(0x2ED, null) there).
	static void State_50F880(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const targetE8 = ParamNode(node, 0xe8);
		if (targetE8)
			targetE8->_86B4B0(0x58);
		SetParamWord(targetE8, 0x280, 0);
		if (node)
			node->_86B4B0(0xb);
		const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
		SetParamWord(node, 0x44, argWords ? argWords[0] : 0);
		SetParamWord(node, 0x48, argWords ? argWords[1] : 0);
		SetParamWord(node, 0x4c, argWords ? argWords[2] : 0);
		Node* const probe30 = ParamNode(node, 0x30);
		if (HasPropertyWord(probe30, ParamWord(CacheScriptNode, 0x178)))
		{
			uint32_t pollWord = 0;
			PollEntityProp_869E80(probe30, 0x1c, pollWord);
			if (pollWord == 0 && probe30)
				probe30->TriggerGlobalScript(0x2ed, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x67A state @0x50F930: marker 0xC on
	//  this node; params[0x50] = -180.0f bits (0xC3340000);
	//  marker 0 on the params[0xE8] node, its params[0x24]
	//  = same bits.
	static void State_50F930(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const float value = -180.0f;
		const uint32_t bits = *reinterpret_cast<const uint32_t*>(&value);
		if (node)
			node->_86B4B0(0xc);
		SetParamWord(node, 0x50, bits);
		Node* const targetE8 = ParamNode(node, 0xe8);
		if (targetE8)
			targetE8->_86B4B0(0);
		SetParamWord(targetE8, 0x24, bits);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x67B state @0x50F980: marker 0xC on
	//  this node; params[0x50] = 180.0f bits (0x43340000);
	//  marker 0 on the params[0xE8] node, its params[0x24]
	//  = same bits.
	static void State_50F980(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const float value = 180.0f;
		const uint32_t bits = *reinterpret_cast<const uint32_t*>(&value);
		if (node)
			node->_86B4B0(0xc);
		SetParamWord(node, 0x50, bits);
		Node* const targetE8 = ParamNode(node, 0xe8);
		if (targetE8)
			targetE8->_86B4B0(0);
		SetParamWord(targetE8, 0x24, bits);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x67C state @0x50FA70: marker 0xC on
	//  this node; params[0x50] = -params[0x50] float;
	//  marker 0 on the params[0xE8] node, its params[0x24]
	//  = same float.
	static void State_50FA70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const float value = -ParamFloat(node, 0x50);
		uint32_t bits;
		std::memcpy(&bits, &value, sizeof(bits));
		if (node)
			node->_86B4B0(0xc);
		SetParamWord(node, 0x50, bits);
		Node* const targetE8 = ParamNode(node, 0xe8);
		if (targetE8)
			targetE8->_86B4B0(0);
		SetParamWord(targetE8, 0x24, bits);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x67D state @0x510250: marker 6 on
	//  this node; slot 19 = list element 12 of the
	//  params[0x28] list; when non-zero:
	//  AddScriptProperty(3, &args[0]) on slot19 node;
	//  TriggerGlobalScript(0x64E, null) on params[0x30].
	static void State_510250(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(6);
		const uint32_t elemWord = ListElemWord(ParamWord(node, 0x28), 12);
		thread->CurrentLocalSlot(19) = (int)elemWord;
		if (elemWord != 0)
		{
			Node* const elem = (Node*)(uintptr_t)elemWord;
			uint32_t value0 = ArgWord(args);
			if (elem && IsRegisteredNode(elem) && elem->m_ScriptEntity)
				elem->AddScriptProperty(3, &value0);
			if (Node* const target30 = ParamNode(node, 0x30))
				target30->TriggerGlobalScript(0x64e, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x67E state @0x513140: sum the
	//  params[0xE8] node's params[0x108/0x10C/0x110] and
	//  [0x148/0x14C/0x150] float triples into a 4-word
	//  buffer (w = 0), ConvertDirectionFromWorldSpace
	//  (@0x88CA20) it on the params[0xE4] node in place;
	//  marker 0xE on this node; params[0x60/0x64/0x68] =
	//  buffer xyz.
	static void State_513140(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const targetE8 = ParamNode(node, 0xe8);
		float buf[4] = {
			ParamFloat(targetE8, 0x108) + ParamFloat(targetE8, 0x148),
			ParamFloat(targetE8, 0x10c) + ParamFloat(targetE8, 0x14c),
			ParamFloat(targetE8, 0x110) + ParamFloat(targetE8, 0x150),
			0.0f,
		};
		if (Node* const sourceE4 = ParamNode(node, 0xe4))
			sourceE4->ConvertDirectionFromWorldSpace((int*)buf);
		if (node)
			node->_86B4B0(0xe);
		SetParamFloat(node, 0x60, buf[0]);
		SetParamFloat(node, 0x64, buf[1]);
		SetParamFloat(node, 0x68, buf[2]);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x67F state @0x5133D0: marker 0x1F9
	//  on the CacheScriptNode; Cache params[0x864] = 0;
	//  SendScript(-10, null) to the Cache params[0x280]
	//  node (@0x869E60 0xFFFFFFF6); saved check;
	//  SendScript(-15, {0.25f, 0.1f}) to the same node
	//  (0xFFFFFFF1); saved check; marker 0x1F9 on Cache;
	//  Cache params[0x864] = 1; TriggerGlobalScript(0x675,
	//  null) on params[0x30].
	static void State_5133D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x1f9);
		SetParamWord(CacheScriptNode, 0x864, 0);
		SendScript(ParamNode(CacheScriptNode, 0x280), -10, nullptr);
		if (!thread->HasSavedCallStack())
		{
			const float quarter = 0.25f;
			const float tenth = 0.1f;
			uint32_t buf[2] = {
				*reinterpret_cast<const uint32_t*>(&quarter),
				*reinterpret_cast<const uint32_t*>(&tenth),
			};
			SendScript(ParamNode(CacheScriptNode, 0x280), -15, buf);
			if (!thread->HasSavedCallStack())
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0x1f9);
				SetParamWord(CacheScriptNode, 0x864, 1);
				if (Node* const target30 = ParamNode(node, 0x30))
					target30->TriggerGlobalScript(0x675, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x680 state @0x5134A0:
	//  TriggerGlobalScript(0x665, null) on the params[0x30]
	//  node.
	static void State_5134A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x665, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x681 state @0x5134C0:
	//  TriggerGlobalScript(0x666, null) on the params[0x30]
	//  node.
	static void State_5134C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target30 = ParamNode(node, 0x30))
			target30->TriggerGlobalScript(0x666, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: AnimLayer speed multiplier @0x5010A0
	//  (character_Normal_Move_ctrl SetSpeedMultiplier_5010A0
	//  copy): store the changed float at animLayer+0x8C via
	//  StoreProperty(31, speed, tNUMBER) when it differs.
	static void SetSpeedMultiplier_5010A0(Node* animLayer, float value)
	{
		if (!animLayer)
			return;
		float* speed = reinterpret_cast<float*>((char*)animLayer + 0x8C);
		if (*speed != value)
			animLayer->StoreProperty(31, speed, tNUMBER);
		*speed = value;
	}
	//  Purpose: contact-disable scan shared by State_511C10
	//  and State_510BE0 (both REA-verified identical): on the
	//  params[0xE4] node, ResolveObject (@0x88D080) with
	//  {0, CommonScriptNode params[0xBC] word}, saved bail;
	//  SetContactFilter (@0x88CD10) with {CommonBC word, 0},
	//  saved bail; slot 24 = 0; Contacts (@0x88CD30) count.
	//  Loop while slot24 <= count-1: contact node
	//  (GetContactNode @0x88CED0 {0, slot24, 0}); when it
	//  HasPropertyId CacheScriptNode params[0x1B4] word
	//  (@0x86A130): poll prop 5 (@0x869E80) -- non-zero:
	//  re-read contact node + poll 5 again; HasPropertyId
	//  Cache params[0x1B4] on it: false branch re-reads +
	//  polls into the result word; true branch reads a
	//  contact node, polls 5 twice into it (second into
	//  result), and when that is zero re-reads + polls
	//  once more. Helper_62E140 under CommonScriptNode on
	//  the result word; saved bail exits. Slot24++,
	//  Contacts refresh. Returns true when bailed.
	static bool ContactDisableScan(ScriptThread* thread, Node* targetE4)
	{
		if (!targetE4)
			return false;
		{
			int resArgs[2] = { 0, (int)ParamWord(CommonScriptNode, 0xbc) };
			targetE4->ResolveObject(resArgs);
		}
		if (thread->HasSavedCallStack())
			return true;
		{
			int filterArgs[2] = { (int)ParamWord(CommonScriptNode, 0xbc), 0 };
			targetE4->SetContactFilter(filterArgs);
		}
		if (thread->HasSavedCallStack())
			return true;
		thread->CurrentLocalSlot(24) = 0;
		int countBuf[1] = { 0 };
		targetE4->Contacts(countBuf);
		auto contactNodeWord = [&]() -> uint32_t {
			int nodeBuf[3] = { 0, thread->CurrentLocalSlot(24), 0 };
			targetE4->GetContactNode(nodeBuf);
			return (uint32_t)nodeBuf[0];
		};
		while (thread->CurrentLocalSlot(24) <= countBuf[0] - 1)
		{
			Node* const spawnNode = (Node*)(uintptr_t)contactNodeWord();
			if (HasPropertyWord(spawnNode && IsRegisteredNode(spawnNode) ? spawnNode : nullptr, ParamWord(CacheScriptNode, 0x1b4)))
			{
				uint32_t word7c = contactNodeWord();
				uint32_t word84 = 0;
				PollEntityProp_869E80((Node*)(uintptr_t)word7c, 5, word84);
				if (word84 != 0)
				{
					word7c = contactNodeWord();
					PollEntityProp_869E80((Node*)(uintptr_t)word7c, 5, word84);
					const bool hasSecond = HasPropertyWord((Node*)(uintptr_t)word7c, ParamWord(CacheScriptNode, 0x1b4));
					if (!hasSecond)
					{
						word7c = contactNodeWord();
						PollEntityProp_869E80((Node*)(uintptr_t)word7c, 5, word84);
					}
					else
					{
						uint32_t nodeWord = contactNodeWord();
						uint32_t tmpWord = 0;
						PollEntityProp_869E80((Node*)(uintptr_t)nodeWord, 5, tmpWord);
						PollEntityProp_869E80((Node*)(uintptr_t)nodeWord, 5, word84);
						if (word84 == 0)
						{
							nodeWord = contactNodeWord();
							PollEntityProp_869E80((Node*)(uintptr_t)nodeWord, 5, word84);
						}
					}
					int resultWord = (int)word84;
					Node* const savedNode = ScriptThread::CurrentScriptNode;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &resultWord);
					ScriptThread::CurrentScriptNode = savedNode;
					if (thread->HasSavedCallStack())
						return true;
				}
			}
			thread->CurrentLocalSlot(24) = thread->CurrentLocalSlot(24) + 1;
			targetE4->Contacts(countBuf);
		}
		return thread->HasSavedCallStack();
	}
	//  Purpose: method 0x251 state @0x5125A0: when args[0]
	//  != 0: TriggerGlobalScript(0x322, null) on this
	//  node; saved bail; SendScript(-11, null) to the
	//  params[0xE8] node; saved bail. Mode = paramsE8
	//  params[0x294]: world pos of the args[0] node
	//  (@0x88CA80), y += 1.04 when mode is 1 or 3;
	//  SetWorldPos (@0x88E600) on the params[0xE4] node;
	//  saved bail; world orient of args[0] node
	//  (@0x88CAE0) copied and SetWorldOrient (@0x88E660)
	//  on the params[0xE4] node; saved bail;
	//  SendScript(-22, null) to params[0xE8]; saved bail.
	//  World pos again (marker 0x49 on paramsE8) into
	//  paramsE8[0x23C/0x240/0x244]; saved bail; up vector
	//  (@0x487F10 tBuiltin) into paramsE8[0x1CC/0x1D0/
	//  0x1D4] (marker 0x36 on paramsE8). For paramsE4
	//  offsets 0x90/0x94/0x98 non-zero: Helper_62E110 on
	//  that word under CommonScriptNode (saved bail
	//  each). TriggerGlobalScript(0x323) on this node
	//  with buffer {1, 0x29}.
	static void State_5125A0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
		if (argWords && argWords[0] != 0)
		{
			Node* const sourceNode = (Node*)(uintptr_t)argWords[0];
			Node* const targetE8 = ParamNode(node, 0xe8);
			Node* const targetE4 = ParamNode(node, 0xe4);
			if (node)
				node->TriggerGlobalScript(0x322, nullptr);
			if (!thread->HasSavedCallStack())
			{
				SendScript(targetE8, -11, nullptr);
				if (!thread->HasSavedCallStack())
				{
					const int32_t mode = (int32_t)ParamWord(targetE8, 0x294);
					Vector4f pos;
					pos.x = 0.0f;
					pos.y = 0.0f;
					pos.z = 0.0f;
					pos.a = 0.0f;
					if (sourceNode && IsRegisteredNode(sourceNode))
						sourceNode->GetWorldPos(pos);
					if (mode == 1 || mode == 3)
						pos.y = pos.y + 1.04f;
					int posBuf[4];
					std::memcpy(posBuf, &pos, sizeof(posBuf));
					if (targetE4)
						targetE4->SetWorldPos(posBuf);
					if (!thread->HasSavedCallStack())
					{
						int orientBuf[4] = { 0, 0, 0, 0 };
						if (sourceNode && IsRegisteredNode(sourceNode))
							sourceNode->GetWorldOrient(orientBuf);
						Orientation orient{};
						std::memcpy(&orient, orientBuf, sizeof(orientBuf));
						if (targetE4)
							targetE4->SetWorldOrient(orient);
						if (!thread->HasSavedCallStack())
						{
							SendScript(targetE8, -22, nullptr);
							if (!thread->HasSavedCallStack())
							{
								Vector4f pos2;
								pos2.x = 0.0f;
								pos2.y = 0.0f;
								pos2.z = 0.0f;
								pos2.a = 0.0f;
								if (sourceNode && IsRegisteredNode(sourceNode))
									sourceNode->GetWorldPos(pos2);
								if (targetE8)
									targetE8->_86B4B0(0x49);
								SetParamFloat(targetE8, 0x23c, pos2.x);
								SetParamFloat(targetE8, 0x240, pos2.y);
								SetParamFloat(targetE8, 0x244, pos2.z);
								if (!thread->HasSavedCallStack())
								{
									Vector4f upVec;
									upVec.x = 0.0f;
									upVec.y = 0.0f;
									upVec.z = 0.0f;
									upVec.a = 0.0f;
									if (tBuiltin)
										tBuiltin->GetUpVector(upVec);
									if (targetE8)
										targetE8->_86B4B0(0x36);
									SetParamFloat(targetE8, 0x1cc, upVec.x);
									SetParamFloat(targetE8, 0x1d0, upVec.y);
									SetParamFloat(targetE8, 0x1d4, upVec.z);
									bool bailed = false;
									for (int off : { 0x90, 0x94, 0x98 })
									{
										if (ParamWord(targetE4, off) != 0)
										{
											int slotWord = (int)ParamWord(targetE4, off);
											Node* const savedNode = ScriptThread::CurrentScriptNode;
											ScriptThread::CurrentScriptNode = CommonScriptNode;
											Helper_62E110(thread, &slotWord);
											ScriptThread::CurrentScriptNode = savedNode;
											if (thread->HasSavedCallStack())
											{
												bailed = true;
												break;
											}
										}
									}
									if (!bailed)
									{
										uint32_t buf[2] = { 1, 0x29 };
										if (node)
											node->TriggerGlobalScript(0x323, buf);
									}
								}
							}
						}
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x1E5 state @0x511C10: when
	//  args[0] != 0: TriggerGlobalScript(0x322, null) on
	//  this node; saved bail; SendScript(-11, null) to
	//  params[0xE8]; saved bail; TriggerGlobalScript
	//  (0x323) on this node with {0, 0}; saved bail.
	//  Mode = paramsE8 params[0x294]: world pos of
	//  args[0] node (+1.04y for modes 1/3) SetWorldPos on
	//  params[0xE4]; saved bail; world orient of args[0]
	//  node SetWorldOrient on params[0xE4]; saved bail;
	//  SendScript(-22, null) to params[0xE8]; saved bail.
	//  World pos of args[0] (marker 0x49 on paramsE8) into
	//  paramsE8[0x23C..]; saved bail; up vector (marker
	//  0x36) into paramsE8[0x1CC..]; Helper_62E110 x3 on
	//  paramsE4[0x90/0x94/0x98] under Common (saved bail
	//  each). When paramsE4 params[0x14] == 7: world pos
	//  of args[0] (marker 0x6A on paramsE8) into
	//  paramsE8[0x2D0..]; saved bail; world pos of
	//  args[0] into slots 25-27; saved bail; world
	//  orient of params[0xE4] into slots 28-31; saved
	//  bail; ContactDisableScan on params[0xE4].
	static void State_511C10(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
		if (argWords && argWords[0] != 0)
		{
			Node* const sourceNode = (Node*)(uintptr_t)argWords[0];
			Node* const targetE8 = ParamNode(node, 0xe8);
			Node* const targetE4 = ParamNode(node, 0xe4);
			if (node)
				node->TriggerGlobalScript(0x322, nullptr);
			if (!thread->HasSavedCallStack())
			{
				SendScript(targetE8, -11, nullptr);
				if (!thread->HasSavedCallStack())
				{
					uint32_t buf323[2] = { 0, 0 };
					if (node)
						node->TriggerGlobalScript(0x323, buf323);
					if (!thread->HasSavedCallStack())
					{
						const int32_t mode = (int32_t)ParamWord(targetE8, 0x294);
						Vector4f pos;
						pos.x = 0.0f;
						pos.y = 0.0f;
						pos.z = 0.0f;
						pos.a = 0.0f;
						if (sourceNode && IsRegisteredNode(sourceNode))
							sourceNode->GetWorldPos(pos);
						if (mode == 1 || mode == 3)
							pos.y = pos.y + 1.04f;
						int posBuf[4];
						std::memcpy(posBuf, &pos, sizeof(posBuf));
						if (targetE4)
							targetE4->SetWorldPos(posBuf);
						if (!thread->HasSavedCallStack())
						{
							int orientBuf[4] = { 0, 0, 0, 0 };
							if (sourceNode && IsRegisteredNode(sourceNode))
								sourceNode->GetWorldOrient(orientBuf);
							Orientation orient{};
							std::memcpy(&orient, orientBuf, sizeof(orientBuf));
							if (targetE4)
								targetE4->SetWorldOrient(orient);
							if (!thread->HasSavedCallStack())
							{
								SendScript(targetE8, -22, nullptr);
								if (!thread->HasSavedCallStack())
								{
									Vector4f pos2;
									pos2.x = 0.0f;
									pos2.y = 0.0f;
									pos2.z = 0.0f;
									pos2.a = 0.0f;
									if (sourceNode && IsRegisteredNode(sourceNode))
										sourceNode->GetWorldPos(pos2);
									if (targetE8)
										targetE8->_86B4B0(0x49);
									SetParamFloat(targetE8, 0x23c, pos2.x);
									SetParamFloat(targetE8, 0x240, pos2.y);
									SetParamFloat(targetE8, 0x244, pos2.z);
									if (!thread->HasSavedCallStack())
									{
										Vector4f upVec;
										upVec.x = 0.0f;
										upVec.y = 0.0f;
										upVec.z = 0.0f;
										upVec.a = 0.0f;
										if (tBuiltin)
											tBuiltin->GetUpVector(upVec);
										if (targetE8)
											targetE8->_86B4B0(0x36);
										SetParamFloat(targetE8, 0x1cc, upVec.x);
										SetParamFloat(targetE8, 0x1d0, upVec.y);
										SetParamFloat(targetE8, 0x1d4, upVec.z);
										bool bailed = false;
										for (int off : { 0x90, 0x94, 0x98 })
										{
											if (ParamWord(targetE4, off) != 0)
											{
												int slotWord = (int)ParamWord(targetE4, off);
												Node* const savedNode = ScriptThread::CurrentScriptNode;
												ScriptThread::CurrentScriptNode = CommonScriptNode;
												Helper_62E110(thread, &slotWord);
												ScriptThread::CurrentScriptNode = savedNode;
												if (thread->HasSavedCallStack())
												{
													bailed = true;
													break;
												}
											}
										}
										if (!bailed && ParamWord(targetE4, 0x14) == 7)
										{
											Vector4f pos3;
											pos3.x = 0.0f;
											pos3.y = 0.0f;
											pos3.z = 0.0f;
											pos3.a = 0.0f;
											if (sourceNode && IsRegisteredNode(sourceNode))
												sourceNode->GetWorldPos(pos3);
											if (targetE8)
												targetE8->_86B4B0(0x6a);
											SetParamFloat(targetE8, 0x2d0, pos3.x);
											SetParamFloat(targetE8, 0x2d4, pos3.y);
											SetParamFloat(targetE8, 0x2d8, pos3.z);
											if (!thread->HasSavedCallStack())
											{
												Vector4f pos4;
												pos4.x = 0.0f;
												pos4.y = 0.0f;
												pos4.z = 0.0f;
												pos4.a = 0.0f;
												if (targetE4)
													targetE4->GetWorldPos(pos4);
												std::memcpy(&thread->CurrentLocalSlot(25), &pos4, sizeof(float));
												std::memcpy(&thread->CurrentLocalSlot(26), &pos4.y, sizeof(float));
												std::memcpy(&thread->CurrentLocalSlot(27), &pos4.z, sizeof(float));
												if (!thread->HasSavedCallStack())
												{
													int orientBuf2[4] = { 0, 0, 0, 0 };
													if (targetE4)
														targetE4->GetWorldOrient(orientBuf2);
													for (int c = 0; c < 4; ++c)
														thread->CurrentLocalSlot(28 + c) = orientBuf2[c];
													if (!thread->HasSavedCallStack())
														ContactDisableScan(thread, targetE4);
												}
											}
										}
									}
								}
							}
						}
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x1E4 state @0x510BE0:
	//  TriggerGlobalScript(0x322, null) on this node;
	//  saved bail; SendScript(-11, null) to params[0xE8];
	//  saved bail. Slots 21-23 (byte +0x54) = args[0..2];
	//  when paramsE8 params[0x294] is 1 or 3, slot 22
	//  float += 1.04. SetWorldPos(slots21-23) on
	//  params[0xE4]; saved bail; SendScript(-22, null) to
	//  params[0xE8]; saved bail. When paramsE4
	//  params[0x14] == 7: ContactDisableScan on
	//  params[0xE4]; saved bail; world pos of params[0xE4]
	//  (marker 0x6A on paramsE8) into paramsE8[0x2D0..];
	//  saved bail; world pos of params[0xE4] into slots
	//  25-27; saved bail; world orient of params[0xE4]
	//  into slots 28-31. When params[0x2C] != 6: marker
	//  0x49 on paramsE8, slots21-23 into
	//  paramsE8[0x23C..]; up vector (marker 0x36) into
	//  paramsE8[0x1CC..]; TriggerGlobalScript(0x323) on
	//  this node with {0, 0}.
	static void State_510BE0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const targetE8 = ParamNode(node, 0xe8);
		Node* const targetE4 = ParamNode(node, 0xe4);
		if (node)
			node->TriggerGlobalScript(0x322, nullptr);
		if (!thread->HasSavedCallStack())
		{
			SendScript(targetE8, -11, nullptr);
			if (!thread->HasSavedCallStack())
			{
				const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
				thread->CurrentLocalSlot(21) = argWords ? (int)argWords[0] : 0;
				thread->CurrentLocalSlot(22) = argWords ? (int)argWords[1] : 0;
				thread->CurrentLocalSlot(23) = argWords ? (int)argWords[2] : 0;
				{
					const int32_t mode = (int32_t)ParamWord(targetE8, 0x294);
					if (mode == 1 || mode == 3)
					{
						float yVal;
						std::memcpy(&yVal, &thread->CurrentLocalSlot(22), sizeof(yVal));
						yVal = yVal + 1.04f;
						std::memcpy(&thread->CurrentLocalSlot(22), &yVal, sizeof(yVal));
					}
				}
				{
					int posBuf[3] = { thread->CurrentLocalSlot(21), thread->CurrentLocalSlot(22), thread->CurrentLocalSlot(23) };
					if (targetE4)
						targetE4->SetWorldPos(posBuf);
				}
				if (!thread->HasSavedCallStack())
				{
					SendScript(targetE8, -22, nullptr);
					if (!thread->HasSavedCallStack())
					{
						if (ParamWord(targetE4, 0x14) == 7)
						{
							if (!ContactDisableScan(thread, targetE4) && ParamWord(targetE4, 0x14) == 7)
							{
								Vector4f posE4;
								posE4.x = 0.0f;
								posE4.y = 0.0f;
								posE4.z = 0.0f;
								posE4.a = 0.0f;
								if (targetE4)
									targetE4->GetWorldPos(posE4);
								if (targetE8)
									targetE8->_86B4B0(0x6a);
								SetParamFloat(targetE8, 0x2d0, posE4.x);
								SetParamFloat(targetE8, 0x2d4, posE4.y);
								SetParamFloat(targetE8, 0x2d8, posE4.z);
								if (!thread->HasSavedCallStack())
								{
									Vector4f posE4b;
									posE4b.x = 0.0f;
									posE4b.y = 0.0f;
									posE4b.z = 0.0f;
									posE4b.a = 0.0f;
									if (targetE4)
										targetE4->GetWorldPos(posE4b);
									std::memcpy(&thread->CurrentLocalSlot(25), &posE4b.x, sizeof(float));
									std::memcpy(&thread->CurrentLocalSlot(26), &posE4b.y, sizeof(float));
									std::memcpy(&thread->CurrentLocalSlot(27), &posE4b.z, sizeof(float));
									if (!thread->HasSavedCallStack())
									{
										int orientBuf[4] = { 0, 0, 0, 0 };
										if (targetE4)
											targetE4->GetWorldOrient(orientBuf);
										for (int c = 0; c < 4; ++c)
											thread->CurrentLocalSlot(28 + c) = orientBuf[c];
									}
								}
							}
						}
						if (!thread->HasSavedCallStack() && ParamWord(node, 0x2c) != 6)
						{
							if (targetE8)
								targetE8->_86B4B0(0x49);
							{
								float sx;
								std::memcpy(&sx, &thread->CurrentLocalSlot(21), sizeof(sx));
								float sy;
								std::memcpy(&sy, &thread->CurrentLocalSlot(22), sizeof(sy));
								float sz;
								std::memcpy(&sz, &thread->CurrentLocalSlot(23), sizeof(sz));
								SetParamFloat(targetE8, 0x23c, sx);
								SetParamFloat(targetE8, 0x240, sy);
								SetParamFloat(targetE8, 0x244, sz);
							}
							Vector4f upVec;
							upVec.x = 0.0f;
							upVec.y = 0.0f;
							upVec.z = 0.0f;
							upVec.a = 0.0f;
							if (tBuiltin)
								tBuiltin->GetUpVector(upVec);
							if (targetE8)
								targetE8->_86B4B0(0x36);
							SetParamFloat(targetE8, 0x1cc, upVec.x);
							SetParamFloat(targetE8, 0x1d0, upVec.y);
							SetParamFloat(targetE8, 0x1d4, upVec.z);
							uint32_t buf[2] = { 0, 0 };
							if (node)
								node->TriggerGlobalScript(0x323, buf);
						}
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x256 state @0x512A80: when
	//  args[0] != 0: SendScript(-5, null) to the Cache
	//  params[0x280] node; saved bail; SendScript(-11,
	//  null) to params[0xE8]; saved bail; marker 6;
	//  AddScriptProperty(0xB, &args[0]) on list element
	//  5 of the params[0x28] list; TriggerGlobalScript
	//  (0x1B5) on the Cache params[0x264] node with
	//  buffer {0, 0.0f, 0.0f, 1.0f, 0.3f bits, 1.0f bits};
	//  saved bail; SendScript(-18, null) to params[0xEC];
	//  saved bail. When params[0xE4] == Common
	//  params[0x84]: SetSpeedMultiplier(0.4f) on the
	//  params[0xE4] node's params[0x48] and [0x4C] nodes;
	//  Helper_62E110 x3 on paramsE4[0x90/0x94/0x98]
	//  under Common (saved bail each); Helper_62E1B0
	//  pairs {paramsE4[0x6C]node params[0x20], 4} and
	//  {+0x24, 4} under Common (saved bail each).
	//  Marker 0x23 on paramsE8; paramsE8 params[0x10C]
	//  float *= 0.2. World pos of Cache params[0x260]
	//  node + up vector*5 SetWorldPos on the Cache
	//  params[0x258] node's params[0x114] node; saved
	//  bail; its world orient SetWorldOrient there;
	//  saved bail. SendScript(-7, {Common[0x84]node
	//  params[0x50] word, zero vec4}) to the Cache
	//  params[0x258] node's params[0x14] node; saved
	//  bail. SendScript(-8, {Cache258[0x114] word,
	//  0.0f, 0.5f, 0.5f, 1.0f}) to the Cache260 node's
	//  params[0x14] node; saved bail. SendScript(-4,
	//  {this node, 1, 1.2f}) to the Common[0x84] node's
	//  params[0x50] node.
	static void State_512A80(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const targetE8 = ParamNode(node, 0xe8);
		Node* const targetE4 = ParamNode(node, 0xe4);
		const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
		if (argWords && argWords[0] != 0)
		{
			SendScript(ParamNode(CacheScriptNode, 0x280), -5, nullptr);
			if (!thread->HasSavedCallStack())
			{
				SendScript(targetE8, -11, nullptr);
				if (!thread->HasSavedCallStack())
				{
					if (node)
						node->_86B4B0(6);
					{
						uint32_t value0 = argWords[0];
						Node* const elem5 = (Node*)(uintptr_t)ListElemWord(ParamWord(node, 0x28), 5);
						if (elem5 && IsRegisteredNode(elem5) && elem5->m_ScriptEntity)
							elem5->AddScriptProperty(0xb, &value0);
					}
					{
						const float zeroF = 0.0f;
						const float oneF = 1.0f;
						const float point3 = 0.3f;
						uint32_t buf[6] = {
							0,
							*reinterpret_cast<const uint32_t*>(&zeroF),
							*reinterpret_cast<const uint32_t*>(&zeroF),
							*reinterpret_cast<const uint32_t*>(&oneF),
							*reinterpret_cast<const uint32_t*>(&point3),
							*reinterpret_cast<const uint32_t*>(&oneF),
						};
						if (Node* const cache264 = ParamNode(CacheScriptNode, 0x264))
							cache264->TriggerGlobalScript(0x1b5, buf);
					}
					if (!thread->HasSavedCallStack())
					{
						SendScript(ParamNode(node, 0xec), -18, nullptr);
						if (!thread->HasSavedCallStack())
						{
							bool bailed = false;
							if (ParamWord(node, 0xe4) == ParamWord(CommonScriptNode, 0x84))
							{
								SetSpeedMultiplier_5010A0(ParamNode(targetE4, 0x48), 0.4f);
								SetSpeedMultiplier_5010A0(ParamNode(targetE4, 0x4c), 0.4f);
								for (int off : { 0x90, 0x94, 0x98 })
								{
									if (ParamWord(targetE4, off) != 0)
									{
										int slotWord = (int)ParamWord(targetE4, off);
										Node* const savedNode = ScriptThread::CurrentScriptNode;
										ScriptThread::CurrentScriptNode = CommonScriptNode;
										Helper_62E110(thread, &slotWord);
										ScriptThread::CurrentScriptNode = savedNode;
										if (thread->HasSavedCallStack())
										{
											bailed = true;
											break;
										}
									}
								}
								if (!bailed)
								{
									Node* const node6c = ParamNode(targetE4, 0x6c);
									for (int poff : { 0x20, 0x24 })
									{
										uint32_t pair[2] = { ParamWord(node6c, poff), 4 };
										Node* const savedNode = ScriptThread::CurrentScriptNode;
										ScriptThread::CurrentScriptNode = CommonScriptNode;
										Helper_62E1B0(thread, pair);
										ScriptThread::CurrentScriptNode = savedNode;
										if (thread->HasSavedCallStack())
										{
											bailed = true;
											break;
										}
									}
								}
							}
							if (!bailed)
							{
								if (targetE8)
									targetE8->_86B4B0(0x23);
								SetParamFloat(targetE8, 0x10c, ParamFloat(targetE8, 0x10c) * 0.2f);
								Node* const cache260 = ParamNode(CacheScriptNode, 0x260);
								Node* const cache258_114 = ParamNode(ParamNode(CacheScriptNode, 0x258), 0x114);
								Vector4f basePos;
								basePos.x = 0.0f;
								basePos.y = 0.0f;
								basePos.z = 0.0f;
								basePos.a = 0.0f;
								if (cache260)
									cache260->GetWorldPos(basePos);
								Vector4f upVec;
								upVec.x = 0.0f;
								upVec.y = 0.0f;
								upVec.z = 0.0f;
								upVec.a = 0.0f;
								if (tBuiltin)
									tBuiltin->GetUpVector(upVec);
								Vector4f newPos;
								newPos.x = basePos.x + upVec.x * 5.0f;
								newPos.y = basePos.y + upVec.y * 5.0f;
								newPos.z = basePos.z + upVec.z * 5.0f;
								newPos.a = 0.0f;
								int posBuf[4];
								std::memcpy(posBuf, &newPos, sizeof(posBuf));
								if (cache258_114)
									cache258_114->SetWorldPos(posBuf);
								if (!thread->HasSavedCallStack())
								{
									int orientBuf[4] = { 0, 0, 0, 0 };
									if (cache260)
										cache260->GetWorldOrient(orientBuf);
									Orientation orient{};
									std::memcpy(&orient, orientBuf, sizeof(orientBuf));
									if (cache258_114)
										cache258_114->SetWorldOrient(orient);
									if (!thread->HasSavedCallStack())
									{
										Node* const common84 = ParamNode(CommonScriptNode, 0x84);
										Vector4f zeroVec;
										zeroVec.x = 0.0f;
										zeroVec.y = 0.0f;
										zeroVec.z = 0.0f;
										zeroVec.a = 0.0f;
										if (tBuiltin)
											tBuiltin->GetZeroVector(zeroVec);
										uint32_t buf7[5];
										buf7[0] = ParamWord(common84, 0x50);
										std::memcpy(&buf7[1], &zeroVec, sizeof(zeroVec));
										SendScript(ParamNode(ParamNode(CacheScriptNode, 0x258), 0x14), -7, buf7);
										if (!thread->HasSavedCallStack())
										{
											const float halfF = 0.5f;
											const float oneF = 1.0f;
											uint32_t buf8[5] = {
												(uint32_t)(uintptr_t)cache258_114,
												0,
												*reinterpret_cast<const uint32_t*>(&halfF),
												*reinterpret_cast<const uint32_t*>(&halfF),
												*reinterpret_cast<const uint32_t*>(&oneF),
											};
											SendScript(ParamNode(cache260, 0x14), -8, buf8);
											if (!thread->HasSavedCallStack())
											{
												const float onePoint2 = 1.2f;
												uint32_t buf4[3] = {
													(uint32_t)(uintptr_t)node,
													1,
													*reinterpret_cast<const uint32_t*>(&onePoint2),
												};
												SendScript(ParamNode(common84, 0x50), -4, buf4);
											}
										}
									}
								}
							}
						}
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x25B state @0x5113A0:
	//  SendScript(-11, null) to params[0xE8]; saved bail.
	//  When args[0] != 0: TriggerGlobalScript(0x322,
	//  null) on this node; saved bail. InVector
	//  (@0x9B70C4) converted to world on the args[0]
	//  node (ConvertDirectionToWorldSpace @0x88C9C0)
	//  into slots 32-34. World pos of args[0] node
	//  (@0x88CA80) added: slots 21-23 = dir + pos;
	//  mode = paramsE8[0x294] 1/3 adds 1.04 to slot 22.
	//  SetWorldPos(slots21-23) on params[0xE4]; saved
	//  bail. World orient of args[0] (@0x88CAE0)
	//  rotated by angle bits 0xBFC90FDB (-pi/2):
	//  r = (qx*cos - qz*sin, qw*sin + qy*cos,
	//  qz*cos + sin*qx, qw*cos - qy*sin) with
	//  Helper_4659A0/Helper_465AA0; SetWorldOrient
	//  (@0x88E660) on params[0xE4]; saved bail.
	//  SendScript(-22, null) to params[0xE8]; saved
	//  bail. When params[0x2C] != 6: marker 0x49 on
	//  paramsE8, slots21-23 into paramsE8[0x23C..];
	//  up vector (marker 0x36) into paramsE8[0x1CC..];
	//  SendScript(-55, {Cache params[0x844] word}) to
	//  the params[0xE4] node's params[0x4C] node;
	//  saved bail; marker 0x36 on the Cache
	//  params[0x254] node's params[0x3C] node, its
	//  params[0xEC] = Cache params[0x274] node's
	//  params[0x04] word; TriggerGlobalScript(0x323)
	//  on this node with {0, 0}.
	static void State_5113A0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const targetE8 = ParamNode(node, 0xe8);
		Node* const targetE4 = ParamNode(node, 0xe4);
		SendScript(targetE8, -11, nullptr);
		if (!thread->HasSavedCallStack())
		{
			const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
			if (argWords && argWords[0] != 0)
			{
				Node* const sourceNode = (Node*)(uintptr_t)argWords[0];
				if (node)
					node->TriggerGlobalScript(0x322, nullptr);
				if (!thread->HasSavedCallStack())
				{
					Vector4f dirVec;
					dirVec.x = 0.0f;
					dirVec.y = 0.0f;
					dirVec.z = 1.0f;
					dirVec.a = 0.0f;
					if (tBuiltin)
						tBuiltin->GetInVector(dirVec);
					if (sourceNode && IsRegisteredNode(sourceNode))
						sourceNode->ConvertDirectionToWorldSpaceV4((int*)&dirVec);
					std::memcpy(&thread->CurrentLocalSlot(32), &dirVec.x, sizeof(float));
					std::memcpy(&thread->CurrentLocalSlot(33), &dirVec.y, sizeof(float));
					std::memcpy(&thread->CurrentLocalSlot(34), &dirVec.z, sizeof(float));
					Vector4f srcPos;
					srcPos.x = 0.0f;
					srcPos.y = 0.0f;
					srcPos.z = 0.0f;
					srcPos.a = 0.0f;
					if (sourceNode && IsRegisteredNode(sourceNode))
						sourceNode->GetWorldPos(srcPos);
					float slotVals[3];
					std::memcpy(&slotVals[0], &thread->CurrentLocalSlot(32), sizeof(float));
					std::memcpy(&slotVals[1], &thread->CurrentLocalSlot(33), sizeof(float));
					std::memcpy(&slotVals[2], &thread->CurrentLocalSlot(34), sizeof(float));
					slotVals[0] = slotVals[0] + srcPos.x;
					slotVals[1] = slotVals[1] + srcPos.y;
					slotVals[2] = slotVals[2] + srcPos.z;
					std::memcpy(&thread->CurrentLocalSlot(21), &slotVals[0], sizeof(float));
					std::memcpy(&thread->CurrentLocalSlot(22), &slotVals[1], sizeof(float));
					std::memcpy(&thread->CurrentLocalSlot(23), &slotVals[2], sizeof(float));
					if (!thread->HasSavedCallStack())
					{
						const int32_t mode = (int32_t)ParamWord(targetE8, 0x294);
						if (mode == 1 || mode == 3)
						{
							float yVal = slotVals[1] + 1.04f;
							std::memcpy(&thread->CurrentLocalSlot(22), &yVal, sizeof(yVal));
							slotVals[1] = yVal;
						}
						int posBuf[3] = { 0, 0, 0 };
						std::memcpy(posBuf, &thread->CurrentLocalSlot(21), sizeof(posBuf));
						if (targetE4)
							targetE4->SetWorldPos(posBuf);
						if (!thread->HasSavedCallStack())
						{
							int orientBuf[4] = { 0, 0, 0, 0 };
							if (sourceNode && IsRegisteredNode(sourceNode))
								sourceNode->GetWorldOrient(orientBuf);
							float qx, qy, qz, qw;
							std::memcpy(&qx, &orientBuf[0], sizeof(float));
							std::memcpy(&qy, &orientBuf[1], sizeof(float));
							std::memcpy(&qz, &orientBuf[2], sizeof(float));
							std::memcpy(&qw, &orientBuf[3], sizeof(float));
							const uint32_t angleBits = 0xbfc90fdb;
							float angle;
							std::memcpy(&angle, &angleBits, sizeof(angle));
							const float cosA = Helper_4659A0(angle);
							const float sinA = Helper_465AA0(angle);
							float rot[4];
							rot[0] = qx * cosA - qz * sinA;
							rot[1] = qw * sinA + qy * cosA;
							rot[2] = qz * cosA + sinA * qx;
							rot[3] = qw * cosA - qy * sinA;
							Orientation orient{};
							std::memcpy(&orient, rot, sizeof(rot));
							if (targetE4)
								targetE4->SetWorldOrient(orient);
							if (!thread->HasSavedCallStack())
							{
								SendScript(targetE8, -22, nullptr);
								if (!thread->HasSavedCallStack() && ParamWord(node, 0x2c) != 6)
								{
									if (targetE8)
										targetE8->_86B4B0(0x49);
									SetParamFloat(targetE8, 0x23c, slotVals[0]);
									SetParamFloat(targetE8, 0x240, slotVals[1]);
									SetParamFloat(targetE8, 0x244, slotVals[2]);
									Vector4f upVec;
									upVec.x = 0.0f;
									upVec.y = 0.0f;
									upVec.z = 0.0f;
									upVec.a = 0.0f;
									if (tBuiltin)
										tBuiltin->GetUpVector(upVec);
									if (targetE8)
										targetE8->_86B4B0(0x36);
									SetParamFloat(targetE8, 0x1cc, upVec.x);
									SetParamFloat(targetE8, 0x1d0, upVec.y);
									SetParamFloat(targetE8, 0x1d4, upVec.z);
									{
										uint32_t buf[1] = { ParamWord(CacheScriptNode, 0x844) };
										SendScript(ParamNode(targetE4, 0x4c), -55, buf);
									}
									if (!thread->HasSavedCallStack())
									{
										Node* const cache254_3c = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c);
										if (cache254_3c)
											cache254_3c->_86B4B0(0x36);
										SetParamWord(cache254_3c, 0xec, ParamWord(ParamNode(CacheScriptNode, 0x274), 0x04));
										uint32_t buf323[2] = { 0, 0 };
										if (node)
											node->TriggerGlobalScript(0x323, buf323);
									}
								}
							}
						}
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x1A0 state @0x50D8F0 (args[0]
	//  dispatch). Args 0xC: GetScriptEntityPropertyValue
	//  (0xA7A) on the params[0xE4] node's params[0x58]
	//  node (@0x86A6A0); word == 0x1C falls to the 0x14
	//  branch. Slot 1 = 0; marker 6; poll prop 0xB on
	//  list element 5 of params[0x28] into slot 2. When
	//  slot2 != 0 and HasPropertyId Cache params[0x1C4]
	//  on slot2 node: out vector (@0x487E80) converted
	//  to world on slot2 (@0x88C9C0), halved into slots
	//  3-5; saved bail; shared probe (@0x88C790
	//  GetSharedProbe on this node) into slot 6; saved
	//  bail; TriggerGlobalScript(0xB8, null) on probe;
	//  saved bail; poll prop 0 on slot2; sum = slots3-5
	//  + up vector*2.1 + poll0; SetPos (@0x88D6C0) on
	//  probe; probe params[0xF0] = 0.2f; saved bail;
	//  CallPropertySetter(0xF3, {1.0f}) on probe
	//  (@0x86A6C0); probe params[0xE8] = Common
	//  params[0xBC] word; saved bail;
	//  TriggerScript(0x3A, 0x3A, {Common params[0x84]
	//  word}) on probe (@0x86A2B0); saved bail. Slot 8
	//  = -1; Delete+ReturnNew slot 7 (@0x87AE10/
	//  @0x87AE70); list = Cache params[0x254] node's
	//  params[0x40] node's params[0x14] word (types
	//  GlobalScriptsArray[403] scale for the base
	//  chain, [336] scale for count/elems): loop
	//  marker 4, slot8++, while slot8 < count: Delete
	//  slot7, Clone elem (@0x87AD80) into slot7, when
	//  its first float != 0 TriggerScript(0x3A, 0x3A,
	//  &floatword) on probe (saved bail). Then
	//  TriggerScript(0x44, 0xAE, null) on probe; saved
	//  bail. Poll prop 0 on slot2 again: sum1 = slots
	//  3-5 + up*1.2 + poll0; poll prop 0 again: sum2 =
	//  + up*2.5; TriggerScript(0x46, 0xB0, buf) on
	//  probe with buf = {result0, -NAN, sum1.xyz,
	//  sum2.xyz} (result word read back: == 0.0f sets
	//  slot 1 = 1; stored as float compare in native).
	//  Slot1 == 0 branch (also when poll/HasProp
	//  failed): poll prop 4 on paramsE4[0x58] node
	//  into slot 9; when != 0: three floats at
	//  paramsE8[0x2D0..]/[0x2DC..] built from
	//  GetScriptEntityPropertyValue 0xF5/0x799/0x79A
	//  (@0x86A6A0) on slot9 node over the last poll0
	//  triple (markers 0x6A/0x6B on paramsE8); orient
	//  from poll prop 0xD7 on slot9 node rotated by
	//  -pi/2 (Helper_4659A0/465AA0, same formula as
	//  State_5113A0) into paramsE8[0x2E8..] (marker
	//  0x6C). SendScript(-8, {12}) to paramsE8.
	//  Slot1 != 0 branch: SendScript(-5, null) to Cache
	//  params[0x280]; saved bail; SendScript(-9,
	//  {0.0f, Common params[0x84] word}) to Cache260
	//  node's params[0x14]; saved bail; SendScript
	//  (-10, null) there; saved bail; poll prop 4 on
	//  paramsE4[0x58] -- non-zero: TriggerGlobalScript
	//  (0x176, {1}) there (saved bail);
	//  TriggerGlobalScript(0x322, null) on this node;
	//  saved bail; poll prop 1 on Cache params[0x390]
	//  node; TriggerGlobalScript(0x1C9) on Cache260
	//  params[0x14] node with {poll1, 4.0f, Cache
	//  params[0x2E0] word, 1, 1}; saved bail; when
	//  params[0xE4] == Common params[0x84]:
	//  SetSpeedMultiplier(0.95f) on paramsE4[0x48] and
	//  [0x4C]; TriggerGlobalScript(0x323) on this node
	//  with {5, 0x10}.
	//  Args 0x14 branch: slot10 = sin(pi/4), slots
	//  11/12 = 0, slot13 = cos(pi/4)
	//  (Helper_465AA0/4659A0 @0x3F490FDB); when
	//  params[0x110] != 0: marker 0xDC on Cache;
	//  TriggerGlobalScript(0xF8) on element 173 of
	//  Cache params[0x3F0] list with {params[0x110],
	//  0,0,0, slot10, slot11, slot12, slot13}.
	//  Uncertainties: the slot1==0 velocity triple
	//  reuses the last poll0 buffer words natively
	//  (only word0 replaced per GetA0 call); GetOrient
	//  receiver for the rotation is modelled as the
	//  slot9 node (objdump ecx at @0x483680 site was
	//  not fully resolved); the TrigScript 0x46 buffer
	//  result word is compared as float per REA.
	static void State_50D8F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const targetE8 = ParamNode(node, 0xe8);
		Node* const targetE4 = ParamNode(node, 0xe4);
		const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
		const uint32_t modeArg = argWords ? argWords[0] : 0;
		float lastPoll0[3] = { 0.0f, 0.0f, 0.0f };
		if (modeArg == 0xc)
		{
			Node* const probe58 = ParamNode(targetE4, 0x58);
			uint32_t propWordA7a = 0;
			if (probe58)
				probe58->GetScriptEntityPropertyValue(0xa7a, (uint8_t*)&propWordA7a);
			bool fallTo14 = (propWordA7a == 0x1c);
			if (!fallTo14)
			{
				thread->CurrentLocalSlot(1) = 0;
				if (node)
					node->_86B4B0(6);
				Node* const elem5 = (Node*)(uintptr_t)ListElemWord(ParamWord(node, 0x28), 5);
				uint32_t pollB = 0;
				PollEntityProp_869E80(elem5 && IsRegisteredNode(elem5) ? elem5 : nullptr, 0xb, pollB);
				thread->CurrentLocalSlot(2) = (int)pollB;
				Node* const slot2Node = (Node*)(uintptr_t)pollB;
				if (pollB != 0 && HasPropertyWord(slot2Node && IsRegisteredNode(slot2Node) ? slot2Node : nullptr, ParamWord(CacheScriptNode, 0x1c4)))
				{
					Vector4f outVec;
					outVec.x = 0.0f;
					outVec.y = 0.0f;
					outVec.z = 0.0f;
					outVec.a = 0.0f;
					if (tBuiltin)
						tBuiltin->GetOutVector(outVec);
					if (slot2Node && IsRegisteredNode(slot2Node))
						slot2Node->ConvertDirectionToWorldSpaceV4((int*)&outVec);
					const float half = 0.5f;
					{
						float vx = outVec.x * half;
						float vy = outVec.y * half;
						float vz = outVec.z * half;
						std::memcpy(&thread->CurrentLocalSlot(3), &vx, sizeof(float));
						std::memcpy(&thread->CurrentLocalSlot(4), &vy, sizeof(float));
						std::memcpy(&thread->CurrentLocalSlot(5), &vz, sizeof(float));
					}
					if (!thread->HasSavedCallStack())
					{
						uint32_t probeWord = 0;
						if (node)
							node->GetSharedProbe((CollisionProbe**)&probeWord);
						thread->CurrentLocalSlot(6) = (int)probeWord;
						Node* const probeNode = (Node*)(uintptr_t)probeWord;
						if (!thread->HasSavedCallStack())
						{
							if (probeNode && IsRegisteredNode(probeNode))
								probeNode->TriggerGlobalScript(0xb8, nullptr);
							if (!thread->HasSavedCallStack())
							{
								{
									Vector4f pollVec;
									pollVec.x = 0.0f;
									pollVec.y = 0.0f;
									pollVec.z = 0.0f;
									pollVec.a = 0.0f;
									if (slot2Node && IsRegisteredNode(slot2Node) && slot2Node->m_ScriptEntity)
										slot2Node->GetScriptEntityPropertyValue(0, (uint8_t*)&pollVec);
									lastPoll0[0] = pollVec.x;
									lastPoll0[1] = pollVec.y;
									lastPoll0[2] = pollVec.z;
								}
								Vector4f upVec;
								upVec.x = 0.0f;
								upVec.y = 0.0f;
								upVec.z = 0.0f;
								upVec.a = 0.0f;
								if (tBuiltin)
									tBuiltin->GetUpVector(upVec);
								float slot3v[3];
								std::memcpy(&slot3v[0], &thread->CurrentLocalSlot(3), sizeof(float));
								std::memcpy(&slot3v[1], &thread->CurrentLocalSlot(4), sizeof(float));
								std::memcpy(&slot3v[2], &thread->CurrentLocalSlot(5), sizeof(float));
								float sum[3] = {
									slot3v[0] + upVec.x * 2.1f + lastPoll0[0],
									slot3v[1] + upVec.y * 2.1f + lastPoll0[1],
									slot3v[2] + upVec.z * 2.1f + lastPoll0[2],
								};
								Vector4f sumVec;
								sumVec.x = sum[0];
								sumVec.y = sum[1];
								sumVec.z = sum[2];
								sumVec.a = 0.0f;
								if (probeNode && IsRegisteredNode(probeNode))
									probeNode->SetPos(sumVec);
								const float point2 = 0.2f;
								SetParamFloat(probeNode, 0xf0, point2);
								if (!thread->HasSavedCallStack())
								{
									const float oneF = 1.0f;
									uint32_t oneBits = *reinterpret_cast<const uint32_t*>(&oneF);
									if (probeNode && IsRegisteredNode(probeNode))
										probeNode->CallPropertySetter(0xf3, &oneBits);
									SetParamWord(probeNode, 0xe8, ParamWord(CommonScriptNode, 0xbc));
									if (!thread->HasSavedCallStack())
									{
										uint32_t trigBuf[1] = { ParamWord(CommonScriptNode, 0x84) };
										if (probeNode && IsRegisteredNode(probeNode))
											probeNode->TriggerScript(0x3a, 0x3a, (const uint8_t*)trigBuf);
										if (!thread->HasSavedCallStack())
										{
											thread->CurrentLocalSlot(8) = -1;
											GenericResDelete(thread->CurrentLocalSlot(7));
											GenericResReturnNew(thread->CurrentLocalSlot(7));
											DataType* const type403 = (DataType*)GlobalScriptsArray[403];
											DataType* const type336 = (DataType*)GlobalScriptsArray[336];
											const int32_t scale403 = type403 ? *(const int32_t*)((const char*)type403 + 0x24) : 0;
											const int32_t scale336 = type336 ? *(const int32_t*)((const char*)type336 + 0x24) : 0;
											bool listBailed = false;
											for (;;)
											{
												if (node)
													node->_86B4B0(4);
												thread->CurrentLocalSlot(8) = thread->CurrentLocalSlot(8) + 1;
												const uint32_t listWord = ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), 0x14);
												int elemCount = 0;
												uint32_t elemBase = 0;
												if (listWord && scale336 != 0)
												{
													const uint32_t midWord = *(const uint32_t*)(uintptr_t)(listWord + 4);
													const uint32_t strideWord = midWord ? *(const uint32_t*)(uintptr_t)(midWord + 4 + (uint32_t)scale403 * 4) : 0;
													if (strideWord)
													{
														elemCount = (int)(*(const uint32_t*)(uintptr_t)(strideWord + 8)) / scale336;
														elemBase = *(const uint32_t*)(uintptr_t)(strideWord + 4);
													}
												}
												if (!(thread->CurrentLocalSlot(8) < elemCount))
													break;
												GenericResDelete(thread->CurrentLocalSlot(7));
												{
													uint32_t* const dstWords = (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(7);
													const uint32_t* const srcWords = (const uint32_t*)(uintptr_t)(elemBase + (uint32_t)(scale336 * thread->CurrentLocalSlot(8)) * 4);
													if (dstWords && srcWords && elemBase)
													{
														dstWords[0] = srcWords[0];
														dstWords[1] = srcWords[1];
													}
												}
												{
													uint32_t* const slot7Words = (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(7);
													float firstFloat = 0.0f;
													if (slot7Words)
														std::memcpy(&firstFloat, &slot7Words[0], sizeof(firstFloat));
													if (firstFloat != 0.0f)
													{
														uint32_t floatBuf[1] = { slot7Words ? slot7Words[0] : 0 };
														if (probeNode && IsRegisteredNode(probeNode))
															probeNode->TriggerScript(0x3a, 0x3a, (const uint8_t*)floatBuf);
														if (thread->HasSavedCallStack())
														{
															listBailed = true;
															break;
														}
													}
												}
											}
											if (!listBailed && !thread->HasSavedCallStack())
											{
												if (probeNode && IsRegisteredNode(probeNode))
													probeNode->TriggerScript(0x44, 0xae, nullptr);
												if (!thread->HasSavedCallStack())
												{
													{
														Vector4f pollVec;
														pollVec.x = 0.0f;
														pollVec.y = 0.0f;
														pollVec.z = 0.0f;
														pollVec.a = 0.0f;
														if (slot2Node && IsRegisteredNode(slot2Node) && slot2Node->m_ScriptEntity)
															slot2Node->GetScriptEntityPropertyValue(0, (uint8_t*)&pollVec);
														lastPoll0[0] = pollVec.x;
														lastPoll0[1] = pollVec.y;
														lastPoll0[2] = pollVec.z;
													}
													float sum1[3] = {
														slot3v[0] + upVec.x * 1.2f + lastPoll0[0],
														slot3v[1] + upVec.y * 1.2f + lastPoll0[1],
														slot3v[2] + upVec.z * 1.2f + lastPoll0[2],
													};
													{
														Vector4f pollVec;
														pollVec.x = 0.0f;
														pollVec.y = 0.0f;
														pollVec.z = 0.0f;
														pollVec.a = 0.0f;
														if (slot2Node && IsRegisteredNode(slot2Node) && slot2Node->m_ScriptEntity)
															slot2Node->GetScriptEntityPropertyValue(0, (uint8_t*)&pollVec);
														lastPoll0[0] = pollVec.x;
														lastPoll0[1] = pollVec.y;
														lastPoll0[2] = pollVec.z;
													}
													float sum2[3] = {
														slot3v[0] + upVec.x * 2.5f + lastPoll0[0],
														slot3v[1] + upVec.y * 2.5f + lastPoll0[1],
														slot3v[2] + upVec.z * 2.5f + lastPoll0[2],
													};
													const uint32_t negNanBits = 0xffc00000;
													uint32_t buf46[8] = { 0, negNanBits, 0, 0, 0, 0, 0, 0 };
													std::memcpy(&buf46[2], &sum1, sizeof(sum1));
													std::memcpy(&buf46[5], &sum2, sizeof(sum2));
													if (probeNode && IsRegisteredNode(probeNode))
														probeNode->TriggerScript(0x46, 0xb0, (const uint8_t*)buf46);
													{
														float resultFloat;
														std::memcpy(&resultFloat, &buf46[0], sizeof(resultFloat));
														if (resultFloat == 0.0f)
															thread->CurrentLocalSlot(1) = 1;
													}
												}
											}
										}
									}
								}
							}
						}
					}
				}
				if (!thread->HasSavedCallStack())
				{
					if (thread->CurrentLocalSlot(1) == 0)
					{
						Node* const probe58b = ParamNode(targetE4, 0x58);
						uint32_t poll4 = 0;
						PollEntityProp_869E80(probe58b, 4, poll4);
						thread->CurrentLocalSlot(9) = (int)poll4;
						Node* const slot9Node = (Node*)(uintptr_t)poll4;
						if (poll4 != 0)
						{
							uint32_t wordF5 = 0;
							if (slot9Node && IsRegisteredNode(slot9Node))
								slot9Node->GetScriptEntityPropertyValue(0xf5, (uint8_t*)&wordF5);
							uint32_t word799 = 0;
							if (slot9Node && IsRegisteredNode(slot9Node))
								slot9Node->GetScriptEntityPropertyValue(0x799, (uint8_t*)&word799);
							if (targetE8)
								targetE8->_86B4B0(0x6a);
							SetParamWord(targetE8, 0x2d0, word799);
							SetParamFloat(targetE8, 0x2d4, lastPoll0[1]);
							SetParamFloat(targetE8, 0x2d8, lastPoll0[2]);
							uint32_t wordF5b = 0;
							if (slot9Node && IsRegisteredNode(slot9Node))
								slot9Node->GetScriptEntityPropertyValue(0xf5, (uint8_t*)&wordF5b);
							uint32_t word79a = 0;
							if (slot9Node && IsRegisteredNode(slot9Node))
								slot9Node->GetScriptEntityPropertyValue(0x79a, (uint8_t*)&word79a);
							if (targetE8)
								targetE8->_86B4B0(0x6b);
							SetParamWord(targetE8, 0x2dc, word79a);
							SetParamFloat(targetE8, 0x2e0, lastPoll0[1]);
							SetParamFloat(targetE8, 0x2e4, lastPoll0[2]);
							//  Native GetOrient (@0x483680) read here
							//  is dead (its buffer is overwritten by
							//  the poll below); modelled skipped.
							Vector4f pollVecD7;
							pollVecD7.x = 0.0f;
							pollVecD7.y = 0.0f;
							pollVecD7.z = 0.0f;
							pollVecD7.a = 0.0f;
							if (slot9Node && IsRegisteredNode(slot9Node) && slot9Node->m_ScriptEntity)
								slot9Node->GetScriptEntityPropertyValue(0xd7, (uint8_t*)&pollVecD7);
							const float qx = pollVecD7.x;
							const float qy = pollVecD7.y;
							const float qz = pollVecD7.z;
							const float qw = pollVecD7.a;
							const uint32_t angleBits = 0xbfc90fdb;
							float angle;
							std::memcpy(&angle, &angleBits, sizeof(angle));
							const float cosA = Helper_4659A0(angle);
							const float sinA = Helper_465AA0(angle);
							float rot[4];
							rot[0] = qx * cosA + qw * 0.0f + (qy * 0.0f - qz * sinA);
							rot[1] = qw * sinA + qy * cosA + (qz * 0.0f - qx * 0.0f);
							rot[2] = qz * cosA + sinA * qx + qw * 0.0f;
							rot[3] = qw * cosA - (qy * sinA + qz * 0.0f + qx * 0.0f);
							if (targetE8)
								targetE8->_86B4B0(0x6c);
							SetParamFloat(targetE8, 0x2e8, rot[0]);
							SetParamFloat(targetE8, 0x2ec, rot[1]);
							SetParamFloat(targetE8, 0x2f0, rot[2]);
							SetParamFloat(targetE8, 0x2f4, rot[3]);
						}
						uint32_t buf12[1] = { 12 };
						SendScript(targetE8, -8, buf12);
					}
					else
					{
						SendScript(ParamNode(CacheScriptNode, 0x280), -5, nullptr);
						if (!thread->HasSavedCallStack())
						{
							const float zeroF = 0.0f;
							uint32_t buf9[2] = {
								*reinterpret_cast<const uint32_t*>(&zeroF),
								ParamWord(CommonScriptNode, 0x84),
							};
							SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -9, buf9);
							if (!thread->HasSavedCallStack())
							{
								SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -10, nullptr);
								if (!thread->HasSavedCallStack())
								{
									Node* const probe58c = ParamNode(targetE4, 0x58);
									uint32_t poll4b = 0;
									PollEntityProp_869E80(probe58c, 4, poll4b);
									if (poll4b != 0)
									{
										uint32_t buf1[1] = { 1 };
										if (probe58c)
											probe58c->TriggerGlobalScript(0x176, buf1);
										if (thread->HasSavedCallStack())
										{
											thread->DecreaseStateMessageCount();
											return;
										}
									}
									if (node)
										node->TriggerGlobalScript(0x322, nullptr);
									if (!thread->HasSavedCallStack())
									{
										uint32_t poll1 = 0;
										PollEntityProp_869E80(ParamNode(CacheScriptNode, 0x390), 1, poll1);
										const float fourF = 4.0f;
										uint32_t buf1c9[5] = {
											poll1,
											*reinterpret_cast<const uint32_t*>(&fourF),
											ParamWord(CacheScriptNode, 0x2e0),
											1,
											1,
										};
										if (Node* const target1c9 = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14))
											target1c9->TriggerGlobalScript(0x1c9, buf1c9);
										if (!thread->HasSavedCallStack())
										{
											if (ParamWord(node, 0xe4) == ParamWord(CommonScriptNode, 0x84))
											{
												SetSpeedMultiplier_5010A0(ParamNode(targetE4, 0x48), 0.95f);
												SetSpeedMultiplier_5010A0(ParamNode(targetE4, 0x4c), 0.95f);
											}
											uint32_t buf323[2] = { 5, 0x10 };
											if (node)
												node->TriggerGlobalScript(0x323, buf323);
										}
									}
								}
							}
						}
					}
				}
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (modeArg == 0x14)
		{
			const uint32_t angleBits = 0x3f490fdb;
			float angle;
			std::memcpy(&angle, &angleBits, sizeof(angle));
			const float cosA = Helper_4659A0(angle);
			const float sinA = Helper_465AA0(angle);
			std::memcpy(&thread->CurrentLocalSlot(10), &sinA, sizeof(float));
			thread->CurrentLocalSlot(11) = 0;
			thread->CurrentLocalSlot(12) = 0;
			std::memcpy(&thread->CurrentLocalSlot(13), &cosA, sizeof(float));
			if (ParamWord(node, 0x110) != 0)
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xdc);
				uint32_t buf[8] = {
					ParamWord(node, 0x110),
					0,
					0,
					0,
					(uint32_t)thread->CurrentLocalSlot(10),
					(uint32_t)thread->CurrentLocalSlot(11),
					(uint32_t)thread->CurrentLocalSlot(12),
					(uint32_t)thread->CurrentLocalSlot(13),
				};
				Node* const elem = (Node*)(uintptr_t)ListElemWord(ParamWord(CacheScriptNode, 0x3f0), 173);
				if (elem && IsRegisteredNode(elem))
					elem->TriggerGlobalScript(0xf8, buf);
			}
		}
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: method 0x313 state @0x50FE60:
	//  TriggerGlobalScript(0x313, null) on the params[0x30]
	//  node.
	static void State_50FE60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const target30 = ParamNode(node, 0x30);
		if (std::getenv("TOD_WIRE_TRACE"))
		{
			//  Census of the native 0x313 sender that should enter the wire
			//  travel state on the special-move ctrl.
			static int logged = 0;
			if (logged < 3)
			{
				++logged;
				ScriptThread* const targetThread = (target30 && target30->m_ScriptData)
					? target30->m_ScriptData->m_ScriptThread : nullptr;
				LogDump::LogA("WIRESEND anim_ctrl State_50FE60 node=%s(%p) target=%s(%p) thread=%p depth=%d state=%d\n",
				              node && node->GetName() ? node->GetName() : "?", (void*)node,
				              target30 && target30->GetName() ? target30->GetName() : "?", (void*)target30,
				              (void*)targetThread,
				              targetThread ? targetThread->CallStackDepth() : -1,
				              targetThread ? targetThread->CurrentStackState() : -1);
			}
		}
		if (target30)
			target30->TriggerGlobalScript(0x313, nullptr);
		thread->DecreaseStateMessageCount();
	}
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_animation_ctrl", "MotionLayer", false, true);
		
		inst->AddMember(0x169d, (char*)"PlayerAnims", 0);
		inst->AddMember(0x6fa, (char*)"1", 0);
		inst->AddMember(0x169e, nullptr, 0);
		inst->AddMember(0x169f, nullptr, 0);
		inst->AddMember(0x16a0, nullptr, 0);
		inst->AddMember(0x153f, nullptr, 0);
		inst->AddMember(0x61e, nullptr, 0);
		inst->AddMember(0x15c3, (char*)"0", 0);
		inst->AddMember(0xd56, nullptr, 0);
		inst->AddMember(0x1564, nullptr, 0);
		inst->AddMember(0x797, nullptr, 0);
		inst->AddMember(0xd4d, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0xd4f, (char*)"0.000000", 0);
		inst->AddMember(0xd4e, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x16a1, nullptr, 0);
		inst->AddMember(0x696, nullptr, 0);
		inst->AddMember(0x16a2, (char*)"false", 0);
		inst->AddMember(0x1600, (char*)"true", 0);
		inst->AddMember(0x1551, nullptr, 0);
		inst->AddMember(0x1550, nullptr, 0);
		inst->AddMember(0x1568, nullptr, 0);
		inst->AddMember(0x1569, nullptr, 0);
		inst->AddMember(0x14c6, nullptr, 0);
		inst->AddMember(0x1543, nullptr, 0);
		inst->AddMember(0x1545, nullptr, 0);
		inst->AddMember(0x154d, (char*)"false", 0);
		inst->AddMember(0x1518, nullptr, 0);
		inst->AddMember(0x15b8, nullptr, 0);
		inst->AddMember(0x15b9, (char*)"false", 0);
		inst->AddMember(0x15ba, nullptr, 0);
		inst->AddMember(0x15bb, nullptr, 0);
		inst->AddMember(0x15e1, (char*)"false", 0);
		inst->AddMember(0x14f5, (char*)"false", 0);
		inst->AddMember(0x16a3, (char*)"false", 0);
		inst->AddMember(0x16a4, (char*)"false", 0);
		inst->AddMember(0xd55, (char*)"false", 0);
		inst->AddMember(0x16a5, (char*)"false", 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0x1532, nullptr, 0);
		inst->AddMember(0x690, nullptr, 0);
		inst->AddMember(0xd53, nullptr, 0);
		inst->AddMember(0x1647, (char*)"false", 0);
		inst->AddMember(0x156b, nullptr, 0);
		inst->AddMember(0x8bc, (char*)"false", 0);
		inst->AddMember(0x156c, (char*)"false", 0);
		inst->AddMember(0x15fe, (char*)"true", 0);
		inst->AddMember(0x15bc, (char*)"false", 0);
		inst->AddMember(0x151b, (char*)"false", 0);
		inst->AddMember(0x16a6, nullptr, 0);
		//  field_60 = Handler_50D430 (native ctor movl
		//  $0x50D430,0x60(%esi) @0x51370B interleaved with
		//  the first AddMember; ctor @0x5136C0). ==
		inst->SetField60(&Handler_50D430);

		//  Method registration extracted from native ctor
		//  @0x5136C0 (114 AddMethod @0x48A690 triples; push
		//  order state, thread, id). Method 0x11E uses
		//  Handler_50D270 (its state installs Local_5134E0).
		inst->AddMethod(0x90, &Handler_50D430, &State_50FA20);
		inst->AddMethod(0x91, &Handler_50D430, &State_50F9D0);
		inst->AddMethod(0x92, &Handler_50D430, &State_50F360);
		inst->AddMethod(0x94, &Handler_50D430, &State_50F6B0);
		inst->AddMethod(0x11e, &Handler_50D270, &State_513690);
		inst->AddMethod(0x11f, &Handler_50D430, &State_50EF10);
		inst->AddMethod(0x13a, &Handler_50D430, &State_50D700);
		inst->AddMethod(0x13b, &Handler_50D430, &State_50D890);
		inst->AddMethod(0x13c, &Handler_50D430, &State_50D620);
		inst->AddMethod(0x174, &Handler_50D430, &State_5132F0);
		inst->AddMethod(0x177, &Handler_50D430, &State_510700);
		inst->AddMethod(0x183, &Handler_50D430, &State_510A00);
		inst->AddMethod(0x18d, &Handler_50D430, &State_510B00);
		inst->AddMethod(0x194, &Handler_50D430, &State_510680);
		inst->AddMethod(0x1a0, &Handler_50D430, &State_50D8F0);
		inst->AddMethod(0x1c3, &Handler_50D430, &State_50FF90);
		inst->AddMethod(0x1d7, &Handler_50D430, &State_50EC00);
		inst->AddMethod(0x1e4, &Handler_50D430, &State_510BE0);
		inst->AddMethod(0x1e5, &Handler_50D430, &State_511C10);
		inst->AddMethod(0x218, &Handler_50D430, &State_50FF70);
		inst->AddMethod(0x21b, &Handler_50D430, &State_510830);
		inst->AddMethod(0x250, &Handler_50D430, &State_510720);
		inst->AddMethod(0x251, &Handler_50D430, &State_5125A0);
		inst->AddMethod(0x254, &Handler_50D430, &State_510740);
		inst->AddMethod(0x256, &Handler_50D430, &State_512A80);
		inst->AddMethod(0x257, &Handler_50D430, &State_510410);
		inst->AddMethod(0x258, &Handler_50D430, &State_510510);
		inst->AddMethod(0x259, &Handler_50D430, &State_510490);
		inst->AddMethod(0x25a, &Handler_50D430, &State_5112A0);
		inst->AddMethod(0x25b, &Handler_50D430, &State_5113A0);
		inst->AddMethod(0x299, &Handler_50D430, &State_510A80);
		inst->AddMethod(0x29f, &Handler_50D430, &State_510AA0);
		inst->AddMethod(0x313, &Handler_50D430, &State_50FE60);
		inst->AddMethod(0x322, &Handler_50D430, &State_510100);
		inst->AddMethod(0x323, &Handler_50D430, &State_50ED50);
		inst->AddMethod(0x333, &Handler_50D430, &State_510140);
		inst->AddMethod(0x409, &Handler_50D430, &State_510AC0);
		inst->AddMethod(0x40b, &Handler_50D430, &State_5100A0);
		inst->AddMethod(0x40c, &Handler_50D430, &State_5100D0);
		inst->AddMethod(0x40d, &Handler_50D430, &State_510040);
		inst->AddMethod(0x40e, &Handler_50D430, &State_510070);
		inst->AddMethod(0x40f, &Handler_50D430, &State_5103F0);
		inst->AddMethod(0x413, &Handler_50D430, &State_50FD10);
		inst->AddMethod(0x41e, &Handler_50D430, &State_5105B0);
		inst->AddMethod(0x42e, &Handler_50D430, &State_5106E0);
		inst->AddMethod(0x435, &Handler_50D430, &State_50FBD0);
		inst->AddMethod(0x436, &Handler_50D430, &State_5101C0);
		inst->AddMethod(0x583, &Handler_50D430, &State_50FAF0);
		inst->AddMethod(0x586, &Handler_50D430, &State_510640);
		inst->AddMethod(0x588, &Handler_50D430, &State_5107F0);
		inst->AddMethod(0x58a, &Handler_50D430, &State_5101E0);
		inst->AddMethod(0x5aa, &Handler_50D430, &State_510380);
		inst->AddMethod(0x5ad, &Handler_50D430, &State_50FEE0);
		inst->AddMethod(0x5ae, &Handler_50D430, &State_50FC90);
		inst->AddMethod(0x5af, &Handler_50D430, &State_50FCF0);
		inst->AddMethod(0x5b0, &Handler_50D430, &State_50FCD0);
		inst->AddMethod(0x5b1, &Handler_50D430, &State_513330);
		inst->AddMethod(0x5bc, &Handler_50D430, &State_50FC10);
		inst->AddMethod(0x5bd, &Handler_50D430, &State_510360);
		inst->AddMethod(0x5be, &Handler_50D430, &State_50FF00);
		inst->AddMethod(0x5bf, &Handler_50D430, &State_50FF20);
		inst->AddMethod(0x5c2, &Handler_50D430, &State_50FD60);
		inst->AddMethod(0x5d3, &Handler_50D430, &State_50FD80);
		inst->AddMethod(0x5d4, &Handler_50D430, &State_50FDA0);
		inst->AddMethod(0x5d5, &Handler_50D430, &State_50FDC0);
		inst->AddMethod(0x5d6, &Handler_50D430, &State_50FDE0);
		inst->AddMethod(0x5d7, &Handler_50D430, &State_50FE00);
		inst->AddMethod(0x5d8, &Handler_50D430, &State_50F0F0);
		inst->AddMethod(0x5d9, &Handler_50D430, &State_50F430);
		inst->AddMethod(0x5db, &Handler_50D430, &State_5103A0);
		inst->AddMethod(0x5dd, &Handler_50D430, &State_511B70);
		inst->AddMethod(0x5df, &Handler_50D430, &State_50EFF0);
		inst->AddMethod(0x5e0, &Handler_50D430, &State_511BB0);
		inst->AddMethod(0x5e3, &Handler_50D430, &State_511B90);
		inst->AddMethod(0x5ea, &Handler_50D430, &State_510570);
		inst->AddMethod(0x5ef, &Handler_50D430, &State_511BD0);
		inst->AddMethod(0x5f2, &Handler_50D430, &State_50F1C0);
		inst->AddMethod(0x5f3, &Handler_50D430, &State_50F290);
		inst->AddMethod(0x5f6, &Handler_50D430, &State_50F5E0);
		inst->AddMethod(0x5f7, &Handler_50D430, &State_510620);
		inst->AddMethod(0x60f, &Handler_50D430, &State_50FF40);
		inst->AddMethod(0x612, &Handler_50D430, &State_510220);
		inst->AddMethod(0x615, &Handler_50D430, &State_5102D0);
		inst->AddMethod(0x619, &Handler_50D430, &State_50FB10);
		inst->AddMethod(0x61e, &Handler_50D430, &State_50FB70);
		inst->AddMethod(0x621, &Handler_50D430, &State_510660);
		inst->AddMethod(0x622, &Handler_50D430, &State_5106C0);
		inst->AddMethod(0x623, &Handler_50D430, &State_5106A0);
		inst->AddMethod(0x624, &Handler_50D430, &State_50EFC0);
		inst->AddMethod(0x63d, &Handler_50D430, &State_50FCB0);
		inst->AddMethod(0x64a, &Handler_50D430, &State_50FE20);
		inst->AddMethod(0x64b, &Handler_50D430, &State_50FE40);
		inst->AddMethod(0x64c, &Handler_50D430, &State_50FEC0);
		inst->AddMethod(0x64d, &Handler_50D430, &State_510200);
		inst->AddMethod(0x652, &Handler_50D430, &State_50FEA0);
		inst->AddMethod(0x65c, &Handler_50D430, &State_50FE80);
		inst->AddMethod(0x664, &Handler_50D430, &State_510810);
		inst->AddMethod(0x667, &Handler_50D430, &State_50FC50);
		inst->AddMethod(0x671, &Handler_50D430, &State_50FAD0);
		inst->AddMethod(0x672, &Handler_50D430, &State_50FD40);
		inst->AddMethod(0x673, &Handler_50D430, &State_50FFE0);
		inst->AddMethod(0x674, &Handler_50D430, &State_510010);
		inst->AddMethod(0x676, &Handler_50D430, &State_50ECE0);
		inst->AddMethod(0x677, &Handler_50D430, &State_50F020);
		inst->AddMethod(0x678, &Handler_50D430, &State_50F500);
		inst->AddMethod(0x679, &Handler_50D430, &State_50F880);
		inst->AddMethod(0x67a, &Handler_50D430, &State_50F930);
		inst->AddMethod(0x67b, &Handler_50D430, &State_50F980);
		inst->AddMethod(0x67c, &Handler_50D430, &State_50FA70);
		inst->AddMethod(0x67d, &Handler_50D430, &State_510250);
		inst->AddMethod(0x67e, &Handler_50D430, &State_513140);
		inst->AddMethod(0x67f, &Handler_50D430, &State_5133D0);
		inst->AddMethod(0x680, &Handler_50D430, &State_5134A0);
		inst->AddMethod(0x681, &Handler_50D430, &State_5134C0);

		//  Local registration (@0x514422-@0x5145D9, 24
		//  AddLocal @0x48A700 calls; push order type,
		//  proc; globals A3CEB0=tSTRING, A3CEC4=tTRUTH,
		//  A3CEE0=tEntity, A3CEB4=tVECTOR,
		//  A3BBA0=(DataType*)GlobalScriptsArray[255],
		//  A3CEB8=tINTEGER, A3CE98=tQUATERNION; the
		//  Handler_50D270 local is pushed null). The 22
		//  Handler_50D430 locals span 39 stack dwords
		//  (AdjustStackSize 0x27 in Handler_50D430).
		inst->AddLocal(&Handler_50D430, tSTRING);
		inst->AddLocal(&Handler_50D430, tTRUTH);
		inst->AddLocal(&Handler_50D430, tEntity);
		inst->AddLocal(&Handler_50D430, tVECTOR);
		inst->AddLocal(&Handler_50D430, tEntity);
		inst->AddLocal(&Handler_50D430, (DataType*)GlobalScriptsArray[255]);
		inst->AddLocal(&Handler_50D430, tINTEGER);
		inst->AddLocal(&Handler_50D430, tEntity);
		inst->AddLocal(&Handler_50D430, tQUATERNION);
		inst->AddLocal(&Handler_50D430, tEntity);
		inst->AddLocal(&Handler_50D430, tINTEGER);
		inst->AddLocal(&Handler_50D430, tEntity);
		inst->AddLocal(&Handler_50D430, tINTEGER);
		inst->AddLocal(&Handler_50D430, tINTEGER);
		inst->AddLocal(&Handler_50D430, tEntity);
		inst->AddLocal(&Handler_50D430, tTRUTH);
		inst->AddLocal(&Handler_50D430, tVECTOR);
		inst->AddLocal(&Handler_50D430, tINTEGER);
		inst->AddLocal(&Handler_50D430, tVECTOR);
		inst->AddLocal(&Handler_50D430, tQUATERNION);
		inst->AddLocal(&Handler_50D430, tVECTOR);
		inst->AddLocal(&Handler_50D430, tQUATERNION);
		inst->AddLocal(&Handler_50D270, nullptr);
		inst->AddLocal(&Local_5134E0, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

character_animation_ctrl::Create();
