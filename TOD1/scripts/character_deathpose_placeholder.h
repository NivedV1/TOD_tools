class character_deathpose_placeholder : public Scriptbaked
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
		//  Registry check (pointer comparisons only), same rationale as
		//  character_placeholder::ParamWord: a stale script-held node pointer
		//  points at freed memory whose m_Parameters can alias another
		//  allocation.
		if (!Node::IsLiveRegisteredNode(node) || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / 4];
	}
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (Node::IsLiveRegisteredNode(node) && node->m_Parameters)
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

	//  Purpose: VM pair helper @0x62E110 (character_player_ai
	//  copy): unless Common params[0x88] is set, clear the
	//  target node's Disable bit via SetFlags(flags & 0xFFE).
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || ParamWord(CommonScriptNode, 0x88) != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target || !IsRegisteredNode(target))
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: VM pair helper @0x62E140 (character_deathpose
	//  copy): node = CurrentScriptNode (native sets it to
	//  CommonScriptNode before the call); target = *targetSlot.
	//  Bail when target == node params[0x84], node
	//  params[0x88] != 0, or target == 0; else target
	//  SetFlags((flags & 0xFFE) | 1) (sets the Disable bit 0).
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

	//  Purpose: VM pair helper @0x62E180 (character_deathpose
	//  copy): SetFlags((flags & 0xFFF) | pair[1]) on pair[0]'s
	//  node; a null target is a no-op.
	//  Port guard: pair[0] is read from a hard-coded parameter slot, and a
	//  slot past the type's property block can hold a neighbouring object's
	//  header instead of a node (ASan: pair[0] == 0x56e7c010, the Character
	//  vtable, crashed SetFlags). Only dispatch to a registered node.
	static void Helper_62E180(uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* target = (Node*)(uintptr_t)pair[0];
		if (target && IsRegisteredNode(target))
			target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: VM pair helper @0x62E1B0 (traffic_vehicle_
	//  placeholder copy): when pair[0] is non-null, node
	//  SetFlags((flags & ~mask) & 0xFFF) via @0x500BE0.
	//  Port guard: see Helper_62E180 - validate the node pointer before the
	//  virtual call, because the pair word came from a parameter slot.
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* target = (Node*)(uintptr_t)pair[0];
		if (!target || !IsRegisteredNode(target))
			return;
		const uint32_t mask = pair[1];
		target->SetFlags((int)((target->m_Flags.m_Flags & ~mask) & 0xFFF));
	}

	//  Purpose: property-0xF store helper @0x5407D0 (objdump;
	//  ECX = obj word): StoreProperty(0xF, obj+0x104, tNUMBER)
	//  on obj, store the float-bits argument at obj+0x104,
	//  and run @0x8A2EE0 on obj when obj+0x30 is nonzero
	//  (unidentified leaf, modelled skipped).
	static void Helper_5407D0(char* obj, const uint32_t floatBits)
	{
		if (!obj)
			return;
		Node* const nodeObj = (Node*)(void*)obj;
		nodeObj->StoreProperty(0xF, obj + 0x104, tNUMBER);
		*(uint32_t*)(obj + 0x104) = floatBits;
		//  Native calls @0x8A2EE0 (unidentified) on obj here
		//  when *(obj+0x30) != 0; modelled skipped.
	}

	//  Purpose: death-pose state refresh helper @0x540810
	//  (REA pseudocode + objdump receivers). Runs on the
	//  CurrentScriptNode: when params[0x14] == 0, set user-type
	//  bit 0x40000, journal marker 0xF, clear params[0x44];
	//  else TriggerGlobalScript(0x339, {0}) on the
	//  params[0x14] node, then (no saved callstack) journal
	//  0xF, params[0x44] = 3 and set the same user-type bit.
	static void Helper_540810(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		if (ParamWord(node, 0x14) == 0)
		{
			node->SetUserType(node->GetUserType() | 0x40000);
			node->_86B4B0(0xF);
			SetParamWord(node, 0x44, 0);
			return;
		}
		{
			uint32_t buf[1] = { 0 };
			if (Node* const target14 = ParamNode(node, 0x14))
				target14->TriggerGlobalScript(0x339, buf);
		}
		if (thread && thread->HasSavedCallStack())
			return;
		node->_86B4B0(0xF);
		SetParamWord(node, 0x44, 3);
		node->SetUserType(node->GetUserType() | 0x40000);
	}

	//  Purpose: death-pose init/reset helper @0x540930 (REA
	//  pseudocode + objdump receivers). Sets user-type bits
	//  0x1000 and 0x40000 on this node, clears its model
	//  resource (SetModelRes @0x888E10 with ""), stores 3.5f
	//  bits at +0x104 via Helper_5407D0, flags this node
	//  {node, 2} through Helper_62E180 under Common, then
	//  (no saved callstack) zeroes params[0x18]/[0x14]/[0x44]
	//  with markers 4/3/0xF and sets params[0x34] = 2 (or 3
	//  when params[0x2C] != 0) with marker 0xB.
	static void Helper_540930(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		node->SetUserType(node->GetUserType() | 0x1000);
		node->SetUserType(node->GetUserType() | 0x40000);
		//  Native calls Model::SetModelRes @0x888E10 directly
		//  (private in Model.h); dispatch through the
		//  registered "modelres:string" setter instead.
		{
			const unsigned short modelresId = (unsigned short)GetProperty("modelres:string", true);
			const char* emptyName = "";
			node->CallPropertySetter(modelresId, &emptyName);
		}
		Helper_5407D0((char*)node, 0x40600000);
		{
			uint32_t pair[2] = { (uint32_t)(uintptr_t)node, 2 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(pair);
		}
		if (thread && thread->HasSavedCallStack())
			return;
		node->_86B4B0(4);
		SetParamWord(node, 0x18, 0);
		node->_86B4B0(3);
		SetParamWord(node, 0x14, 0);
		node->_86B4B0(0xF);
		SetParamWord(node, 0x44, 0);
		ScriptThread::CurrentScriptNode = node;
		node->_86B4B0(0xB);
		SetParamWord(node, 0x34, 2);
		if (ParamWord(node, 0x2C) != 0)
		{
			node->_86B4B0(0xB);
			SetParamWord(node, 0x34, 3);
		}
		{
			const uint32_t word34 = ParamWord(node, 0x34);
			node->_86B4B0(0xB);
			SetParamWord(node, 0x34, word34);
		}
	}

	//  Purpose: death-pose trigger helper @0x540A30 (REA
	//  pseudocode + objdump receivers). When params[0x44] is
	//  2 or 3: CallPropertySetter(0x282, {1}) on the
	//  params[0x14] node, Helper_540810, then (each step
	//  bailing on a saved callstack) CallPropertySetter
	//  (0x282, {0}) and send -10 {params[0x14] word} to the
	//  Cache params[0x254] node's params[0x40] node. Always
	//  ends by sending -12 {this node} to that same node.
	static void Helper_540A30(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const cache254_40 = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40);
		const uint32_t state44 = ParamWord(node, 0x44);
		if (state44 == 2 || state44 == 3)
		{
			Node* const target14 = ParamNode(node, 0x14);
			{
				uint32_t value = 1;
				if (target14)
					target14->CallPropertySetter(0x282, &value);
			}
			ScriptThread::CurrentScriptNode = node;
			Helper_540810(thread, 0);
			if (thread && thread->HasSavedCallStack())
				return;
			{
				uint32_t value = 0;
				if (target14)
					target14->CallPropertySetter(0x282, &value);
			}
			{
				uint32_t buf[1] = { ParamWord(node, 0x14) };
				SendScript(cache254_40, -10, buf);
			}
			if (thread && thread->HasSavedCallStack())
				return;
		}
		{
			uint32_t buf[1] = { (uint32_t)(uintptr_t)node };
			SendScript(cache254_40, -12, buf);
		}
	}

	//  Purpose: pose-index remap helper @0x541060 (REA
	//  pseudocode). Maps params[0x60] through the fixed
	//  table (0->1, 1->0, 2->3, 3->2, 4->0xB, 5->0x18,
	//  6->6, 7->0xC, 8->8, 9->0xF, 10->10, 11->0x1C, 12->7,
	//  13->13, 14->14, 15->9, 16->16, 17->17, 18->0x14,
	//  20->0x14, 21->21, 22->0xB, 24->5, 26->26, 27->1,
	//  28->0x1C, 29->0x1C, other->0) into params[0x64] with
	//  marker 0x17 journals, falling back to the mapped
	//  index, then to 0x17, when the Cache params[0x420]
	//  list element at that index is 0 (marker 0xE8 on the
	//  Cache node before each element read).
	static void Helper_541060(ScriptThread*, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		auto listElemWord = [&](const uint32_t listWord, const int index) -> uint32_t {
			if (!listWord || !listType)
				return 0;
			return listType->TypeId == DataType::TYPE_LIST ? static_cast<ListType*>(listType)->ReadElementWord(listWord, index) : 0;
		};
		const uint32_t index = ParamWord(node, 0x60);
		uint32_t mapped = 0;
		switch (index)
		{
		case 0: mapped = 1; break;
		case 1: mapped = 0; break;
		case 2: mapped = 3; break;
		case 3: mapped = 2; break;
		case 4: mapped = 0xB; break;
		case 5: mapped = 0x18; break;
		case 6: mapped = 6; break;
		case 7: mapped = 0xC; break;
		case 8: mapped = 8; break;
		case 9: mapped = 0xF; break;
		case 10: mapped = 10; break;
		case 11: mapped = 0x1C; break;
		case 12: mapped = 7; break;
		case 13: mapped = 13; break;
		case 14: mapped = 14; break;
		case 15: mapped = 9; break;
		case 16: mapped = 16; break;
		case 17: mapped = 17; break;
		case 18: mapped = 0x14; break;
		case 20: mapped = 0x14; break;
		case 21: mapped = 21; break;
		case 22: mapped = 0xB; break;
		case 24: mapped = 5; break;
		case 26: mapped = 26; break;
		case 27: mapped = 1; break;
		case 28: mapped = 0x1C; break;
		case 29: mapped = 0x1C; break;
		default: mapped = 0; break;
		}
		node->_86B4B0(0x17);
		SetParamWord(node, 0x64, index);
		const uint32_t list420 = ParamWord(CacheScriptNode, 0x420);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xE8);
		if (listElemWord(list420, (int)index) == 0)
		{
			node->_86B4B0(0x17);
			SetParamWord(node, 0x64, mapped);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xE8);
			if (listElemWord(list420, (int)mapped) == 0)
			{
				node->_86B4B0(0x17);
				SetParamWord(node, 0x64, 0x17);
			}
		}
	}

	//  Purpose: death-pose announce helper @0x541290 (REA
	//  pseudocode + objdump receivers; native (thread, buf)
	//  reached through the @0x48F360 trampoline, modelled as
	//  a direct call). Runs Helper_541060 first; when no
	//  saved callstack, journals marker 0xE8 on the Cache
	//  node, reads the Cache params[0x420] list element at
	//  params[0x64] and TriggerGlobalScript(0x46, {elem}) on
	//  the params[0x14] node (native reads the receiver from
	//  buf[0] in the params[0x14] == 0 branch; both resolve
	//  to the same params[0x14] word, as the trampoline
	//  caller seeds buf[0] with it). When params[0x14] != 0
	//  and still unsaved: CallPropertySetter(0x2D,
	//  {params[0x68] word}) on the params[0x14] node.
	static void Helper_541290(ScriptThread* thread, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		auto listElemWord = [&](const uint32_t listWord, const int index) -> uint32_t {
			if (!listWord || !listType)
				return 0;
			return listType->TypeId == DataType::TYPE_LIST ? static_cast<ListType*>(listType)->ReadElementWord(listWord, index) : 0;
		};
		(void)buf;
		Helper_541060(thread, 0);
		if (thread && thread->HasSavedCallStack())
			return;
		Node* const target14 = ParamNode(node, 0x14);
		{
			const uint32_t list420 = ParamWord(CacheScriptNode, 0x420);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xE8);
			uint32_t trigBuf[1] = { listElemWord(list420, (int)ParamWord(node, 0x64)) };
			if (target14)
				target14->TriggerGlobalScript(0x46, trigBuf);
		}
		if (ParamWord(node, 0x14) == 0)
			return;
		if (thread && thread->HasSavedCallStack())
			return;
		{
			uint32_t value = ParamWord(node, 0x68);
			if (target14)
				target14->CallPropertySetter(0x2D, &value);
		}
	}

	//  Purpose: death-pose place helper @0x5413A0 (REA
	//  pseudocode + objdump receivers). When params[0x14]
	//  == 0: journal 0xF and clear params[0x44]. Else:
	//  journal 4, params[0x18] = 1, run Helper_541290
	//  through the @0x48F360 trampoline (direct call here,
	//  CurrentScriptNode = this node, buf[0] seeded with
	//  params[0x14], script GlobalScriptsArray[396]), then
	//  (each step bailing on a saved callstack) copy this
	//  node's world position (@0x88CA80) onto the
	//  params[0x14] node (SetWorldPos @0x88E600), copy this
	//  node's world orient (@0x88CAE0) onto it likewise
	//  (SetWorldOrient @0x88E660), ForceLodCalculation
	//  (@0x88D0F0) on it, TriggerGlobalScript(0x338,
	//  {params[0x24], params[0x28]}) on it, poll property
	//  0x69F on it (discarded), CallPropertySetter(0x4A,
	//  {1}) on it twice, then: when params[0x20] == 0 clear
	//  user-type bit 0x40000 (mask 0xFFFBFFFF) and
	//  Helper_62E1B0 {params[0x14], 4} under Common, value
	//  0.3f; else Helper_62E180 {params[0x14], 4} under
	//  Common, value 0; TriggerGlobalScript(0x31F, {value})
	//  on the params[0x14] node; (unsaved) journal 6 and
	//  clear params[0x20].
	static void Helper_5413A0(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		if (ParamWord(node, 0x14) == 0)
		{
			node->_86B4B0(0xF);
			SetParamWord(node, 0x44, 0);
			return;
		}
		node->_86B4B0(4);
		SetParamWord(node, 0x18, 1);
		{
			int trampolineBuf[2] = { (int)ParamWord(node, 0x14), 0 };
			ScriptThread::CurrentScriptNode = node;
			Helper_541290(thread, trampolineBuf);
		}
		if (thread && thread->HasSavedCallStack())
			return;
		Node* const target14 = ParamNode(node, 0x14);
		{
			Vector4f pos;
			node->GetWorldPos(pos);
			int posBuf[4];
			std::memcpy(posBuf, &pos, sizeof(posBuf));
			if (target14)
				target14->SetWorldPos(posBuf);
		}
		if (thread && thread->HasSavedCallStack())
			return;
		{
			int orientBuf[4] = { 0, 0, 0, 0 };
			node->GetWorldOrient(orientBuf);
			if (target14)
			{
				Orientation orient{};
				std::memcpy(&orient, orientBuf, sizeof(orientBuf));
				target14->SetWorldOrient(orient); //  @88E660 -> @87F240
			}
		}
		if (thread && thread->HasSavedCallStack())
			return;
		if (target14)
			target14->ForceLodCalculation();
		if (thread && thread->HasSavedCallStack())
			return;
		if (target14)
		{
			uint32_t trigBuf[2] = { ParamWord(node, 0x24), ParamWord(node, 0x28) };
			target14->TriggerGlobalScript(0x338, trigBuf);
		}
		if (thread && thread->HasSavedCallStack())
			return;
		if (target14)
		{
			uint32_t poll69F[1] = { 0 };
			target14->GetScriptEntityPropertyValue(0x69F, (uint8_t*)poll69F);
			uint32_t one = 1;
			target14->CallPropertySetter(0x4A, &one);
			one = 1;
			target14->CallPropertySetter(0x4A, &one);
		}
		uint32_t trigValue;
		if (ParamWord(node, 0x20) == 0)
		{
			node->SetUserType(node->GetUserType() & 0xFFFBFFFF);
			uint32_t pair[2] = { ParamWord(node, 0x14), 4 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair);
			if (thread && thread->HasSavedCallStack())
				return;
			const float pointThree = 0.3f;
			trigValue = *reinterpret_cast<const uint32_t*>(&pointThree);
		}
		else
		{
			uint32_t pair[2] = { ParamWord(node, 0x14), 4 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(pair);
			if (thread && thread->HasSavedCallStack())
				return;
			trigValue = 0;
		}
		if (target14)
		{
			uint32_t trigBuf[1] = { trigValue };
			target14->TriggerGlobalScript(0x31F, trigBuf);
		}
		if (thread && thread->HasSavedCallStack())
			return;
		node->_86B4B0(6);
		SetParamWord(node, 0x20, 0);
	}

	//  Purpose: field_60 park thread handler @0x540B40
	//  (REA pseudocode): state 0 AdjustStackSize(3); states
	//  1/2 gate pop(2); other states pop (StackSize -= 3,
	//  PopFromCallstack @0x48E470). Park tail: state 1,
	//  sleep flags (bit 24 set / bit 25 clear =
	//  SetSleepFlags(true,false) @0x48CD00-clock read), sleep
	//  deadline -1. No self-push in the native body.
	static void Handler_540B40(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state == 0)
		{
			thread->AdjustStackSize(3);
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

	//  Purpose: watch thread handler @0x540C70 (REA
	//  pseudocode + objdump receivers). State 0:
	//  AdjustStackSize(1); set user-type bit 0x40000;
	//  journal marker 4; params[0x18] = 0; poll IsDisabled
	//  (@0x88C8D0) on this node into thread local slot 0.
	//  Gate 1: send -4 {this node} to the Cache
	//  params[0x2C4] node (@0x869E60). Gate 2: when slot 0
	//  is still 0, run Helper_62E110 {this node} under
	//  Common, then gate 3. Tail (and states 4/5 after
	//  gate 5): state 4, SetSleepTime(-1) (@0x48F2E0).
	//  Any gate -1 pops the 1-word frame.
	static void Handler_540C70(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!thread->HasSavedCallStack())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		auto tailSleep = [&]() {
			thread->SetCurrentStackState(4);
			thread->SetSleepTime(-1.0f, false);
		};
		if (state < 0 || state > 5)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3: goto Gate3Only;
		case 4:
		case 5:
			if (!gate(5))
				return;
			tailSleep();
			return;
		case 0:
			break;
		default:
			popTail();
			return;
		}
		// State 0 body.
		thread->AdjustStackSize(1);
		if (node)
			node->SetUserType(node->GetUserType() | 0x40000);
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x18, 0);
		{
			uint32_t disabledWord = 0;
			if (node)
				node->IsDisabled((bool*)&disabledWord);
			thread->CurrentLocalSlot(0) = (int)disabledWord;
		}
	Gate1:
		if (!gate(1))
			return;
		{
			uint32_t buf[1] = { (uint32_t)(uintptr_t)node };
			SendScript(ParamNode(CacheScriptNode, 0x2C4), -4, buf);
		}
	Gate2:
		if (!gate(2))
			return;
		if (thread->CurrentLocalSlot(0) == 0)
		{
			int bufWord = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &bufWord);
			goto Gate3Only;
		}
		goto Tail;
	Gate3Only:
		if (!gate(3))
			return;
	Tail:
		tailSleep();
	}

	//  Purpose: timed-send thread handler @0x540E00 (REA
	//  pseudocode + objdump receivers). State 0:
	//  AdjustStackSize(2); journal marker 4; read the
	//  params[0x30] float, clear params[0x18]; when the
	//  float is > 0 send -4 {this node, 0, float} to the
	//  Cache params[0x254] node's params[0x50] node
	//  (@0x869E60), then gate 1. Tail (state 1 after
	//  gate 1, and the float <= 0 path): state 2,
	//  SetSleepTime(-1) (@0x48F2E0). States 2/3 gate
	//  pop(3): anything but result 1 pops the 2-word frame
	//  (objdump-verified fallthrough).
	static void Handler_540E00(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!thread->HasSavedCallStack())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		auto tailSleep = [&]() {
			thread->SetCurrentStackState(2);
			thread->SetSleepTime(-1.0f, false);
		};
		float delay = 0.0f;
		if (state < 0 || state > 3)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2:
		case 3:
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(3);
				if (result == 1)
					return;
			}
			popTail();
			return;
		case 0:
			break;
		default:
			popTail();
			return;
		}
		// State 0 body.
		thread->AdjustStackSize(2);
		if (node)
			node->_86B4B0(4);
		{
			const uint32_t bits = ParamWord(node, 0x30);
			std::memcpy(&delay, &bits, sizeof(delay));
		}
		SetParamWord(node, 0x18, 0);
		if (delay > 0.0f)
		{
			uint32_t buf[3] = { (uint32_t)(uintptr_t)node, 0, *reinterpret_cast<const uint32_t*>(&delay) };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50), -4, buf);
		}
		else
		{
			tailSleep();
			return;
		}
	Gate1:
		if (!gate(1))
			return;
		tailSleep();
	}

	//  Paired method states (native addresses in names).
	//  Native 0x540BC0 (method id 0x13A, thread
	//  Handler_540B40) (objdump). Purpose: run
	//  Helper_540930(thread, 0). Decrease tail.
	static void State_540BC0(ScriptThread* thread, void*)
	{
		Helper_540930(thread, 0);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x540BE0 (method id 0x13C, thread
	//  Handler_540B40) (objdump). Purpose:
	//  TriggerGlobalScript(0x302, null) on this node
	//  (@0x86A340). Decrease tail (no saved bail).
	static void State_540BE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x302, nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x540C00 (method id 0x105, thread
	//  Handler_540B40) (objdump). Purpose: write thread
	//  local slot 0 ([0xA3B760] CurrentLocalOffset) into
	//  args word 0. Decrease tail.
	static void State_540C00(ScriptThread* thread, void* args)
	{
		if (args)
			*reinterpret_cast<uint32_t*>(args) = (uint32_t)thread->CurrentLocalSlot(0);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x540C20 (method id 0x144, thread
	//  Handler_540B40) (objdump). Purpose: run
	//  Helper_540A30(thread, 0). Decrease tail.
	static void State_540C20(ScriptThread* thread, void*)
	{
		Helper_540A30(thread, 0);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x540C40 (method id 0x335, thread
	//  Handler_540B40) (objdump). Purpose: set thread
	//  local slot 2 ([stack + 8] from local slot 0) = 1 and
	//  args word 0 = 1. Decrease tail.
	static void State_540C40(ScriptThread* thread, void* args)
	{
		thread->CurrentLocalSlot(2) = 1;
		if (args)
			*reinterpret_cast<uint32_t*>(args) = 1;
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x541600 (method id 0x161, thread
	//  Handler_540B40) (objdump). Purpose:
	//  StoreMethodInformation (@0x48CE10, a2=0) to
	//  Handler_540C70. Decrease tail.
	static void State_541600(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_540B40, 0, &Handler_540C70,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[396]);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x541040 (method id 0xD7, thread
	//  Handler_540E00) (objdump). Purpose: set thread
	//  local slot 0 = 2. Decrease tail.
	static void State_541040(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 2;
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x540FE0 (method id 0x1A0, thread
	//  Handler_540E00) (objdump). Purpose: when args word 0
	//  is nonzero, Decrease at once; else journal marker 9,
	//  params[0x2C] = 0, journal marker 0xB, read
	//  params[0x2C] back and set params[0x34] = 2 (3 when
	//  the read-back is nonzero). Decrease tail either way.
	static void State_540FE0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ArgWord(args) != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(9);
		SetParamWord(node, 0x2C, 0);
		ScriptThread::CurrentScriptNode = node;
		if (node)
			node->_86B4B0(0xB);
		{
			const uint32_t word2C = ParamWord(node, 0x2C);
			SetParamWord(node, 0x34, 2);
			if (word2C != 0)
			{
				if (node)
					node->_86B4B0(0xB);
				SetParamWord(node, 0x34, 3);
			}
		}
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x540F40 (method id 0x24D, thread
	//  Handler_540E00) (objdump). Purpose: set thread
	//  local slot 0 = 2. Decrease tail.
	static void State_540F40(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 2;
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x540F00 (method id 0x2AB, thread
	//  Handler_540E00) (objdump). Purpose: run
	//  Helper_540810(thread, 0); when no saved callstack,
	//  StoreMethodInformation (@0x48CDF0, a2=-1) to
	//  Handler_540C70. Decrease tail either way.
	static void State_540F00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_540810(thread, 0);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_540E00, -1, &Handler_540C70,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[396]);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x541630 (method id 0x300, thread
	//  Handler_540C70) (objdump). Purpose: run
	//  Helper_5413A0(thread, 0); when no saved callstack,
	//  StoreMethodInformation (@0x48CDF0, a2=-1) to
	//  Handler_540E00. Decrease tail either way.
	static void State_541630(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_5413A0(thread, 0);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_540C70, -1, &Handler_540E00,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[396]);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x540F60 (method id 0x302, thread
	//  Handler_540E00) (objdump). Purpose: run
	//  Helper_540810(thread, 0); when no saved callstack:
	//  Helper_62E140 {this node} under Common, clear this
	//  node's user-type bit 0x40000 (mask 0xFFFBFFFF),
	//  StoreMethodInformation (@0x48CDF0, a2=-1) to
	//  Handler_540C70. Decrease tail.
	static void State_540F60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_540810(thread, 0);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			int bufWord = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &bufWord);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->SetUserType(node->GetUserType() & 0xFFFBFFFF);
		thread->StoreMethodInformation(&Handler_540E00, -1, &Handler_540C70,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[396]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_deathpose_placeholder", "PlaceHolder", false, true);

		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"7", 0);
		inst->AddMember(0x27f, (char*)"9", 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x281, (char*)"0", 0);
		inst->AddMember(0xaf7, (char*)"false", 0);
		inst->AddMember(0xaf8, nullptr, 0);
		inst->AddMember(0xaf9, nullptr, 0);
		inst->AddMember(0x283, (char*)"false", 0);
		inst->AddMember(0x284, (char*)"0.000000", 0);
		inst->AddMember(0x1f0, nullptr, 0);
		inst->AddMember(0x2b7, (char*)"0", 0);
		inst->AddMember(0xab5, (char*)"-1", 0);
		inst->AddMember(0xab6, nullptr, 0);
		inst->AddMember(0x280, (char*)"0", 0);
		inst->AddMember(0xa7d, nullptr, 0);
		inst->AddMember(0xa89, (char*)"false", 0);
		inst->AddMember(0xa8a, nullptr, 0);
		inst->AddMember(0xafa, (char*)"false", 0);
		inst->AddMember(0x288, nullptr, 0);
		inst->AddMember(0x287, nullptr, 0);
		inst->AddMember(0x285, nullptr, 0);
		inst->AddMember(0x2af, nullptr, 0);
		inst->AddMember(0x286, nullptr, 0);
		inst->AddMember(0x2b0, (char*)"-1", 0);
		inst->AddMember(0xafb, nullptr, 0);
		inst->AddMember(0xafc, nullptr, 0);
		inst->AddMember(0xafd, nullptr, 0);
		inst->AddMember(0xafe, (char*)"false", 0);
		//  field_60 = Handler_540B40 (native ctor @0x541670
		//  store at 0x5416BB).
		inst->SetField60(&Handler_540B40);
		inst->AddMethod(0xD7, &Handler_540E00, &State_541040);
		inst->AddMethod(0x105, &Handler_540B40, &State_540C00);
		inst->AddMethod(0x13A, &Handler_540B40, &State_540BC0);
		inst->AddMethod(0x13C, &Handler_540B40, &State_540BE0);
		inst->AddMethod(0x144, &Handler_540B40, &State_540C20);
		inst->AddMethod(0x161, &Handler_540B40, &State_541600);
		inst->AddMethod(0x1A0, &Handler_540E00, &State_540FE0);
		inst->AddMethod(0x24D, &Handler_540E00, &State_540F40);
		inst->AddMethod(0x2AB, &Handler_540E00, &State_540F00);
		inst->AddMethod(0x300, &Handler_540C70, &State_541630);
		inst->AddMethod(0x302, &Handler_540E00, &State_540F60);
		inst->AddMethod(0x335, &Handler_540B40, &State_540C40);
		inst->AddLocal(&Handler_540B40, tEntity);
		inst->AddLocal(&Handler_540B40, tEntity);
		inst->AddLocal(&Handler_540B40, tTRUTH);
		inst->AddLocal(&Handler_540C70, tTRUTH);
		inst->AddLocal(&Handler_540E00, tINTEGER);
		inst->AddLocal(&Handler_540E00, tEntity);

		inst->CalculateSize();

		return inst;
	};
};

character_deathpose_placeholder::Create();
