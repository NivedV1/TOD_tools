class character_goodie_ctrl : public Scriptbaked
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
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: vec4 source helper @0x5422D0 (called with the slot0
	//  node in ECX from Handler_542880): buf = {node+0x80 float,
	//  node+0x84 float, 1.0f, 0}; returns buf. The two node words
	//  are read as floats by the callers (sprite-size components).
	static float* Helper_5422D0(Node* node, float* buf)
	{
		if (!node || !buf)
			return buf;
		buf[0] = *(const float*)((const char*)node + 0x80);
		buf[1] = *(const float*)((const char*)node + 0x84);
		buf[2] = 1.0f;
		buf[3] = 0.0f;
		return buf;
	}

	//  Purpose: goodie list reset helper @0x5423D0 (called from
	//  states 0x13A/0x2BE with (thread, 0)): marker 1/2/3/4 on this
	//  node interleaved with params[0x08] = params[0x0C] =
	//  params[0x10] = 0 stores; PerformOperation(3) clear of the
	//  params[0x14] list (type GlobalScriptsArray[216] @0xA3BB04);
	//  PerformOperation(9) placeholder pushes looped
	//  Common-params[0x1A0] times (marker 4 each); then
	//  PerformOperation(11) assignments (idx,val) =
	//  (7,5),(8,1),(9,2),(10,3),(11,4),(12,6),(13,7),(14,8),
	//  (15,9),(16,10),(17,11), each preceded by marker 4 on this
	//  node. Original return value of the op11 calls is unused.
	static void Helper_5423D0(ScriptThread*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[216];
		auto listWord = [&]() -> uint32_t {
			return ParamWord(node, 0x14);
		};
		node->_86B4B0(1);
		SetParamWord(node, 0x8, 0);
		node->_86B4B0(2);
		SetParamWord(node, 0xc, 0);
		node->_86B4B0(3);
		SetParamWord(node, 0x10, 0);
		node->_86B4B0(4);
		if (listType)
		{
			uint32_t word = listWord();
			int* pp3[1] = { (int*)&word };
			listType->PerformOperation(3, pp3);
		}
		const int count = (int)ParamWord(CommonScriptNode, 0x1a0);
		for (int i = 0; i < count; ++i)
		{
			node->_86B4B0(4);
			if (listType)
			{
				uint32_t word = listWord();
				uint32_t zero = 0;
				int* pp9[2] = { (int*)&zero, (int*)&word };
				listType->PerformOperation(9, pp9);
			}
		}
		static const int kAssign[11][2] = {
			{ 7, 5 }, { 8, 1 }, { 9, 2 }, { 10, 3 }, { 11, 4 }, { 12, 6 },
			{ 13, 7 }, { 14, 8 }, { 15, 9 }, { 16, 10 }, { 17, 11 },
		};
		for (const auto& pair : kAssign)
		{
			node->_86B4B0(4);
			if (listType)
			{
				int idx = pair[0];
				int val = pair[1];
				uint32_t word = listWord();
				int* pp11[3] = { &idx, &val, (int*)&word };
				listType->PerformOperation(11, pp11);
			}
		}
	}

	//  Purpose: goodie slot adjust helper @0x542DF0 (called from
	//  State_543010 modes 7..0x11 with args {mode, (int)value}):
	//  marker 4 here; idx = element args[0] of the params[0x14]
	//  list (type GlobalScriptsArray[216] chain); newVal = element
	//  args[0] of the params[0x20] node's params[0x14] list's +4
	//  word + args[1]; when the count word at that list element
	//  (+0) is below newVal: marker 0 here + params[0x04] = 0.
	//  Else PerformOperation(11, {idx, newVal, list}) on type 216;
	//  when the params[0x20] node's params[0x1C] == 0 and idx != 1:
	//  marker 6 here + store idx there; poll prop 4 (@0x869E80) on
	//  this node (discarded); TriggerGlobalScript(0x399, null)
	//  (@0x86A340) on this node; when no saved callstack: marker 0
	//  here + params[0x04] = 1.
	static void Helper_542DF0(ScriptThread* thread, const int* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
			return;
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		auto listElemWord = [&](const uint32_t listWord, const int index) -> uint32_t {
			if (!listWord || !type216)
				return 0;
			const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
			if (!mid)
				return 0;
			const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
			if (!base)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)type216 + 0x24);
			return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
		};
		if (node)
			node->_86B4B0(4);
		const int idx = (int)listElemWord(ParamWord(node, 0x14), args[0]);
		Node* const node20 = ParamNode(node, 0x20);
		const uint32_t list20Word = ParamWord(node20, 0x14);
		if (node)
			node->_86B4B0(4);
		const uint32_t elem20 = listElemWord(list20Word, idx);
		const int plusWord = elem20 ? (int)*(const uint32_t*)(uintptr_t)(elem20 + 4) : 0;
		const int newVal = plusWord + args[1];
		if (node)
			node->_86B4B0(4);
		const int countWord = (int)listElemWord(list20Word, idx);
		if (countWord < newVal)
		{
			node->_86B4B0(0);
			SetParamWord(node, 0x4, 0);
			return;
		}
		if (type216)
		{
			int idxCopy = idx;
			int valCopy = newVal;
			uint32_t word = list20Word;
			int* pp11[3] = { &idxCopy, &valCopy, (int*)&word };
			type216->PerformOperation(11, pp11);
		}
		if (ParamWord(node20, 0x1c) == 0 && idx != 1)
		{
			node->_86B4B0(6);
			SetParamWord(node20, 0x1c, (uint32_t)idx);
		}
		uint32_t discarded = 0;
		PollEntityProp_869E80(node, 4, discarded);
		node->TriggerGlobalScript(0x399, nullptr);
		if (thread && !thread->HasSavedCallStack())
		{
			node->_86B4B0(0);
			SetParamWord(node, 0x4, 1);
		}
	}

	//  Handler native @0x542310 (field_60; thread handler for
	//  methods 0x13A/0x2BE): park thread with no frame adjust.
	//  States 1/2 gate on 2 (@0x48E8F0: -1 plain pop @0x48E470,
	//  1 stays); tail sets state 1, sleep flags, scene-time read,
	//  deadline -1. Any other state pops plainly.
	static void Handler_542310(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state == 0)
		{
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

	//  Handler native @0x542380 (thread handler for method 0x11E):
	//  state 0 sets state 1 and sleeps -1.0s (@0x48F2E0
	//  SetSleepTime(-1.0f, false)); states 1/2 gate on 2 (result 1
	//  stays); every other path plain-pops (@0x48E470).
	static void Handler_542380(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		if (state == 0)
		{
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		if ((state == 1 || state == 2) && thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(2);
			if (result == 1)
				return;
		}
		thread->PopFromCallstack();
	}

	//  Handler native @0x542760 (thread handler for methods
	//  0x25C/0x25D/0x4CC/0x614): park thread. State 0 adjusts the
	//  3-word frame (@0x48E6A0); states 1/2 gate on 2 (-1 pops
	//  dec3, 1 stays); tail sets state 1, sleep flags, scene-time
	//  read, deadline -1. Any other state pops dec3 (@0x48E470).
	static void Handler_542760(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 3; ++i)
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

	//  Handler native @0x542880 (installed by State_542F80 /
	//  State_543010 mode 4 via StoreMethodInformation @0x48CE10;
	//  owns locals slot0 = entity (poll-8 result), slot1 = entity
	//  word (poll-1 result), slot2 = ratio): sprite-size driver.
	//  State 0 adjusts 3, marker 1 here, params[0x08] = 1; polls
	//  prop 1 on the Cache params[0x264].params[0x10] node
	//  (discarded into the query node word), prop 8 on its result
	//  -> slot0, prop 1 on the 0x264/0x10 node again -> slot1;
	//  Helper_5422D0(slot0 node) vec; poll prop 0xE on the slot1
	//  node -> x; SetSpriteSize({x, vec.y, vec.z, 0}) (@0x8F3AA0)
	//  on the slot0 node; TriggerGlobalScript(0x22D, null)
	//  (@0x86A340) on the slot1 node. Falls into gate(1).
	//  States 2/3 gate on 3 into the shared section: when
	//  params[0x10] > 0: slot2 = params[0x10]/params[0x0C];
	//  Helper_5422D0; poll 0xE(slot1) * slot2 -> x;
	//  SetSpriteSize on slot0; GetPos (@0x483620) on slot0
	//  (y/z kept); GetScriptEntityPropertyValue(0xDC9)
	//  (@0x86A6A0) on slot0 (discarded); GetPos(slot0) again ->
	//  pos; Helper_5422D0 again -> vec; SetPos({(pos.x - vec.x)
	//  + 2.0 ([0x9B363C]), posY, posZ, 0}) (@0x88D6C0) on slot0;
	//  marker 3 here; params[0x10] -= TimePassed (@0xA3DCC4);
	//  state 2 + frame wait. Else: Helper_5422D0,
	//  SetSpriteSize({0, vec.y, vec.z, 0}) on slot0; marker 3,
	//  params[0x10] = 0; marker 2, params[0x0C] = 0; when the
	//  Cache params[0x254].params[0x28] node's params[0x28] == 0:
	//  marker 1 here, params[0x08] = 0; TriggerGlobalScript(0x22D)
	//  on slot1. State 4 enters at gate(4) +
	//  StoreMethodInformation(&Handler_542880, -1, nullptr, node,
	//  nullptr) (@0x48CDF0); state 5 enters at gate(5); any gate
	//  -1 pops dec3; other states pop dec3. Frame-wait tail as in
	//  Handler_540180. Receivers verified from objdump
	//  (@0x542880-0x542Bxx).
	static void Handler_542880(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		if (!node || !node->m_Parameters)
			return;
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 3; ++i)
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
		auto paramFloat = [&](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto setParamFloat = [&](Node* n, const int off, const float value) {
			uint32_t bits;
			std::memcpy(&bits, &value, sizeof(bits));
			SetParamWord(n, off, bits);
		};
		auto slotNode = [&](const int index) -> Node* {
			return (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(index);
		};
		if (state < 0 || state > 5)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1Flow;
		case 2:
		case 3:
			if (!gate(3))
				return;
			goto Shared;
		case 4: goto Gate4Flow;
		case 5: goto Gate5Flow;
		case 0:
			break;
		default:
			popTail();
			return;
		}
		// State 0 body.
		thread->AdjustStackSize(3);
		if (node)
			node->_86B4B0(1);
		SetParamWord(node, 0x8, 1);
		{
			Node* const queryNode = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
			uint32_t pollWord = 0;
			PollEntityProp_869E80(queryNode, 1, pollWord);
			Node* const slot0Node = (Node*)(uintptr_t)pollWord;
			PollEntityProp_869E80(slot0Node, 8, pollWord);
			thread->CurrentLocalSlot(0) = (int)pollWord;
			uint32_t pollWord1 = 0;
			PollEntityProp_869E80(queryNode, 1, pollWord1);
			thread->CurrentLocalSlot(1) = (int)pollWord1;
		}
		{
			Node* const slot0Node = slotNode(0);
			float vec[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			Helper_5422D0(slot0Node, vec);
			uint32_t pollE = 0;
			PollEntityProp_869E80(slotNode(1), 0xe, pollE);
			float sizeX;
			std::memcpy(&sizeX, &pollE, sizeof(sizeX));
			Vector4f sizeVec(sizeX, vec[1], vec[2], 0.0f);
			if (slot0Node)
				((Sprite*)slot0Node)->SetSpriteSize(sizeVec);
		}
		if (Node* const slot1Node = slotNode(1))
			slot1Node->TriggerGlobalScript(0x22d, nullptr);
	Gate1Flow:
		if (!gate(1))
			return;
	Shared:
		if (paramFloat(node, 0x10) > 0.0f)
		{
			const float ratio = paramFloat(node, 0x10) / paramFloat(node, 0xc);
			thread->CurrentLocalSlot(2) = (int)*reinterpret_cast<const uint32_t*>(&ratio);
			float vec[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			Helper_5422D0(slotNode(0), vec);
			uint32_t pollE = 0;
			PollEntityProp_869E80(slotNode(1), 0xe, pollE);
			float pollEF;
			std::memcpy(&pollEF, &pollE, sizeof(pollEF));
			const float sizeX = pollEF * ratio;
			Vector4f sizeVec(sizeX, vec[1], vec[2], 0.0f);
			if (Node* const slot0Node = slotNode(0))
				((Sprite*)slot0Node)->SetSpriteSize(sizeVec);
			Vector4f posA(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* const slot0Node = slotNode(0))
				slot0Node->GetPos(posA);
			if (Node* const slot0Node = slotNode(0))
			{
				uint32_t discarded = 0;
				slot0Node->GetScriptEntityPropertyValue(0xdc9, (uint8_t*)&discarded);
			}
			Vector4f posB(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* const slot0Node = slotNode(0))
				slot0Node->GetPos(posB);
			float vec2[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			Helper_5422D0(slotNode(0), vec2);
			Vector4f newPos((posB.x - vec2[0]) + 2.0f, posA.y, posA.z, 0.0f);
			if (Node* const slot0Node = slotNode(0))
				slot0Node->SetPos(newPos);
			if (node)
				node->_86B4B0(3);
			setParamFloat(node, 0x10, paramFloat(node, 0x10) - Scene::TimePassed);
			thread->SetCurrentStackState(2);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
		{
			float vec[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			Helper_5422D0(slotNode(0), vec);
			Vector4f sizeVec(0.0f, vec[1], vec[2], 0.0f);
			if (Node* const slot0Node = slotNode(0))
				((Sprite*)slot0Node)->SetSpriteSize(sizeVec);
			if (node)
				node->_86B4B0(3);
			SetParamWord(node, 0x10, 0);
			if (node)
				node->_86B4B0(2);
			SetParamWord(node, 0xc, 0);
			Node* const target28 = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x28);
			if (ParamWord(target28, 0x28) == 0)
			{
				if (node)
					node->_86B4B0(1);
				SetParamWord(node, 0x8, 0);
			}
			if (Node* const slot1Node = slotNode(1))
				slot1Node->TriggerGlobalScript(0x22d, nullptr);
		}
		goto Gate4Flow;
	Gate4Flow:
		if (!gate(4))
			return;
		thread->StoreMethodInformation(&Handler_542880, -1, nullptr,
		                               node,
		                               nullptr);
	Gate5Flow:
		if (!gate(5))
			return;
		popTail();
		return;
	}

	//  State native @0x542F50 (method 0x11E, thread Handler_542380):
	//  StoreMethodInformation via @0x48CDF0 (a2 = -1):
	//  (&Handler_542380, -1, &Handler_542760, node,
	//  GlobalScriptsArray[174] [0xA3BB5C]). Decrease tail.
	static void State_542F50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		thread->StoreMethodInformation(&Handler_542380, -1, &Handler_542760,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[174]);
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x5426B0 (method 0x13A, thread Handler_542310):
	//  Helper_5423D0(thread, 0); with no saved callstack: copy the
	//  parent node's params[0x58]/[0x84]/[0x8C] words (node+0x40 =
	//  m_Parent) into params[0x18]/[0x1C]/[0x20] with markers
	//  5/6/7 here before each store; StoreMethodInformation via
	//  @0x48CE10 (phase 0): (&Handler_542310, 0, &Handler_542380,
	//  node, GlobalScriptsArray[174]). Decrease tail.
	static void State_5426B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		Helper_5423D0(thread);
		if (!thread->HasSavedCallStack())
		{
			Node* const parent = node->m_Parent;
			{
				const uint32_t word = ParamWord(parent, 0x58);
				node->_86B4B0(5);
				SetParamWord(node, 0x18, word);
			}
			{
				const uint32_t word = ParamWord(parent, 0x84);
				node->_86B4B0(6);
				SetParamWord(node, 0x1c, word);
			}
			{
				const uint32_t word = ParamWord(parent, 0x8c);
				node->_86B4B0(7);
				SetParamWord(node, 0x20, word);
			}
			thread->StoreMethodInformation(&Handler_542310, 0, &Handler_542380,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[174]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x5427E0 (method 0x25C, thread Handler_542760):
	//  when the parent node's params[0x14] == 7 and the Cache
	//  params[0x254] node's params[0x28] node's params[0x28] == 0:
	//  marker 1 here + params[0x08] = 1. Decrease tail.
	static void State_5427E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		Node* const parent = node->m_Parent;
		Node* const cache254Node = ParamNode(CacheScriptNode, 0x254);
		Node* const target28 = ParamNode(cache254Node, 0x28);
		if (ParamWord(parent, 0x14) == 7 && ParamWord(target28, 0x28) == 0)
		{
			node->_86B4B0(1);
			SetParamWord(node, 0x8, 1);
		}
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x542830 (method 0x25D, thread Handler_542760):
	//  same gate as State_5427E0; on pass: marker 1 here +
	//  params[0x08] = 0. Decrease tail.
	static void State_542830(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		Node* const parent = node->m_Parent;
		Node* const cache254Node = ParamNode(CacheScriptNode, 0x254);
		Node* const target28 = ParamNode(cache254Node, 0x28);
		if (ParamWord(parent, 0x14) == 7 && ParamWord(target28, 0x28) == 0)
		{
			node->_86B4B0(1);
			SetParamWord(node, 0x8, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x542740 (method 0x2BE, thread Handler_542310):
	//  Helper_5423D0(thread, 0). Decrease tail (no saved-callstack
	//  check in native).
	static void State_542740(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Helper_5423D0(thread);
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x543010 (method 0x4CC, thread Handler_542760;
	//  args: [0] int mode, [1] float value): mode dispatch.
	//  Modes -1..1: slot1 = params[0x18]; poll prop 0x618
	//  (@0x86A6A0) on the params[0x18] node; nonzero -> subtract
	//  args[1] float, CallPropertySetter(0x618) (@0x86A6C0),
	//  re-poll, clamp at 0.0f with a second setter; when the
	//  parent's params[0x14] == 7 TriggerGlobalScript(0x3C4, null)
	//  (@0x86A340) on the Cache params[0x264].params[0x10] node;
	//  marker 0 + params[0x04] = 1 tail. Poll zero / no target ->
	//  marker 0 + params[0x04] = 0 tail.
	//  Modes 2/0x12/0x13: loop slot0 = 0..(int)args[1]-1 sending
	//  -13 {1 / 0x22 / 0x26} (@0x869E60) to the Cache
	//  params[0x2B0] node (saved bail each); then when that node's
	//  params[0x1E0]/[0x1E4]/[0x1E8] word is set: marker
	//  0x70/0x71/0x72 on it, clear the word, and
	//  TriggerGlobalScript(0x231, {Cache params[0x5A8] word +
	//  0x11/0x12/0x10, 1, -1.0f, 0}) on the Cache
	//  params[0x264].params[0x48] node.
	//  Mode 3: parent params[0x14] != 7 -> marker 0 + params[0x04]
	//  = 0 tail; else marker 1, *(params[0x1C] node params + 0x08)
	//  = args[1] float, SendScript(-12, null) (@0x869E60) here.
	//  Mode 4: the State_5427E0 gate -> marker 3,
	//  params[0x10] += args[1] float, marker 2, params[0x0C] =
	//  params[0x10] word, marker 0, params[0x04] = 1,
	//  StoreMethodInformation via @0x48CE10 (phase 0):
	//  (&Handler_542760, 0, &Handler_542880, node,
	//  GlobalScriptsArray[174]).
	//  Modes 5/6: poll prop 5 (@0x869E80) on the Cache
	//  params[0x264].params[0x0C] node; nonzero -> poll 1 twice
	//  (once on this node discarded, once on that node), poll 7
	//  on it, AddScriptProperty(7, {args[1]*0.01 + poll7})
	//  (@0x869EA0) on it; marker 0 + params[0x04] = 1 tail.
	//  Modes 7..0x11: Helper_542DF0(thread, {mode, (int)args[1]});
	//  mode 8 additionally clears Cache params[0x2B0] params[0x1DC]
	//  (marker 0x6F on it) and fires TriggerGlobalScript(0x231,
	//  {+7, 1, -1.0f, 0}) on the 0x264/0x48 node.
	//  Modes 0x14/0x15: SendScript(-6, {(int)args[1]}) to the Cache
	//  params[0x2B0] node; TriggerGlobalScript(0x260, {1}) on the
	//  Cache params[0x264].params[0x44] node; when Cache
	//  params[0x2B0] params[0x1EC] is set: marker 0x73 on it, clear
	//  it, TriggerGlobalScript(0x231, {+0x4B, 1, -1.0f, 0}) on the
	//  0x264/0x48 node; marker 0 + params[0x04] = 1.
	//  Saved-callstack bails go to the plain Decrease tail.
	//  Receivers verified from objdump (@0x543010-0x5438xx).
	static void State_543010(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t* const w = args ? reinterpret_cast<const uint32_t*>(args) : nullptr;
		auto wordAt = [&](const int i) -> uint32_t { return w ? w[i] : 0; };
		auto floatAt = [&](const int i) -> float {
			const uint32_t bits = wordAt(i);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto setParamFloat = [&](Node* n, const int off, const float value) {
			uint32_t bits;
			std::memcpy(&bits, &value, sizeof(bits));
			SetParamWord(n, off, bits);
		};
		auto marker0Set1 = [&]() {
			node->_86B4B0(0);
			SetParamWord(node, 0x4, 1);
		};
		auto fire231 = [&](Node* const cache2b0, const int markerId, const int paramOff, const int addend) {
			if (ParamWord(cache2b0, paramOff) == 0)
				return;
			if (cache2b0)
				cache2b0->_86B4B0(markerId);
			SetParamWord(cache2b0, paramOff, 0);
			Node* const target48 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x48);
			const float negOne = -1.0f;
			uint32_t buf[4] = {
				ParamWord(CacheScriptNode, 0x5a8) + (uint32_t)addend,
				1,
				*reinterpret_cast<const uint32_t*>(&negOne),
				0,
			};
			if (target48)
				target48->TriggerGlobalScript(0x231, buf);
		};
		const int mode = (int)wordAt(0);
		if (mode > -1 && mode < 2)
		{
			const uint32_t targetWord = ParamWord(node, 0x18);
			thread->CurrentLocalSlot(1) = (int)targetWord;
			Node* const target = ParamNode(node, 0x18);
			float poll618 = 0.0f;
			if (target)
				target->GetScriptEntityPropertyValue(0x618, (uint8_t*)&poll618);
			if (targetWord != 0 && poll618 != 0.0f)
			{
				if (target)
					target->GetScriptEntityPropertyValue(0x618, (uint8_t*)&poll618);
				float diff = poll618 - floatAt(1);
				if (target)
					target->CallPropertySetter(0x618, &diff);
				if (target)
					target->GetScriptEntityPropertyValue(0x618, (uint8_t*)&poll618);
				if (poll618 < 0.0f)
				{
					poll618 = 0.0f;
					if (target)
						target->CallPropertySetter(0x618, &poll618);
				}
				Node* const parent = node->m_Parent;
				if (ParamWord(parent, 0x14) == 7)
				{
					if (Node* const t = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
						t->TriggerGlobalScript(0x3c4, nullptr);
					if (thread->HasSavedCallStack())
						goto tail;
				}
				goto set1Tail;
			}
			goto set0Tail;
		}
		if (mode == 2 || mode == 0x12 || mode == 0x13)
		{
			const int sendVal = (mode == 2) ? 1 : (mode == 0x12) ? 0x22 : 0x26;
			const int markerId = (mode == 2) ? 0x70 : (mode == 0x12) ? 0x71 : 0x72;
			const int paramOff = (mode == 2) ? 0x1e0 : (mode == 0x12) ? 0x1e4 : 0x1e8;
			const int addend = (mode == 2) ? 0x11 : (mode == 0x12) ? 0x12 : 0x10;
			thread->CurrentLocalSlot(0) = 0;
			const int limit = (int)floatAt(1) - 1;
			while (thread->CurrentLocalSlot(0) <= limit)
			{
				uint32_t buf[1] = { (uint32_t)sendVal };
				SendScript(ParamNode(CacheScriptNode, 0x2b0), -13, buf);
				if (thread->HasSavedCallStack())
					goto tail;
				thread->CurrentLocalSlot(0) += 1;
			}
			fire231(ParamNode(CacheScriptNode, 0x2b0), markerId, paramOff, addend);
			thread->DecreaseStateMessageCount();
			return;
		}
		if (mode == 3)
		{
			Node* const parent = node->m_Parent;
			if (ParamWord(parent, 0x14) != 7)
				goto set0Tail;
			{
				const float value = floatAt(1);
				node->_86B4B0(1);
				Node* const target1C = ParamNode(node, 0x1c);
				const uint32_t bits = *reinterpret_cast<const uint32_t*>(&value);
				SetParamWord(target1C, 0x8, bits);
			}
			SendScript(node, -12, nullptr);
			goto set1Tail;
		}
		{
			Node* const parent = node->m_Parent;
			Node* const target28 = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x28);
			if (mode == 4 && ParamWord(parent, 0x14) == 7 && ParamWord(target28, 0x28) == 0)
			{
				node->_86B4B0(3);
				setParamFloat(node, 0x10, floatAt(1) + [&]() {
					const uint32_t bits = ParamWord(node, 0x10);
					float f;
					std::memcpy(&f, &bits, sizeof(f));
					return f;
				}());
				node->_86B4B0(2);
				SetParamWord(node, 0xc, ParamWord(node, 0x10));
				node->_86B4B0(0);
				SetParamWord(node, 0x4, 1);
				thread->StoreMethodInformation(&Handler_542760, 0, &Handler_542880,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[174]);
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (mode == 5 || mode == 6)
		{
			Node* const targetC = ParamNode(ParamNode(CacheScriptNode, 0x264), 0xc);
			uint32_t discarded = 0;
			PollEntityProp_869E80(node, 1, discarded);
			uint32_t poll5 = 0;
			PollEntityProp_869E80(targetC, 5, poll5);
			if (poll5 != 0)
			{
				PollEntityProp_869E80(node, 1, discarded);
				uint32_t poll1 = 0;
				PollEntityProp_869E80(targetC, 1, poll1);
				uint32_t poll7 = 0;
				PollEntityProp_869E80(targetC, 7, poll7);
				float poll7F;
				std::memcpy(&poll7F, &poll7, sizeof(poll7F));
				float newValue = floatAt(1) * 0.01f + poll7F;
				if (targetC)
					targetC->AddScriptProperty(7, reinterpret_cast<const uint32_t*>(&newValue));
				goto set1Tail;
			}
			goto tail;
		}
		if (mode > 6 && mode < 0x12)
		{
			int helperArgs[2] = { mode, (int)floatAt(1) };
			Helper_542DF0(thread, helperArgs);
			Node* const cache2b0 = ParamNode(CacheScriptNode, 0x2b0);
			if (!thread->HasSavedCallStack() && mode == 8 && ParamWord(cache2b0, 0x1dc) != 0)
			{
				fire231(cache2b0, 0x6f, 0x1dc, 7);
				thread->DecreaseStateMessageCount();
				return;
			}
			goto tail;
		}
		if (mode == 0x14 || mode == 0x15)
		{
			const int intValue = (int)floatAt(1);
			uint32_t buf[1] = { (uint32_t)intValue };
			SendScript(ParamNode(CacheScriptNode, 0x2b0), -6, buf);
			if (!thread->HasSavedCallStack())
			{
				uint32_t buf1[1] = { 1 };
				if (Node* const t = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x44))
					t->TriggerGlobalScript(0x260, buf1);
				if (!thread->HasSavedCallStack())
				{
					fire231(ParamNode(CacheScriptNode, 0x2b0), 0x73, 0x1ec, 0x4b);
					if (thread->HasSavedCallStack())
						goto tail;
					marker0Set1();
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			goto tail;
		}
		goto tail;
	set1Tail:
		if (!thread->HasSavedCallStack())
		{
			marker0Set1();
			thread->DecreaseStateMessageCount();
			return;
		}
		goto tail;
	set0Tail:
		node->_86B4B0(0);
		SetParamWord(node, 0x4, 0);
	tail:
		thread->DecreaseStateMessageCount();
	}

	//  State native @0x542F80 (method 0x614, thread Handler_542760;
	//  args[0] float): under the State_5427E0 gate (parent
	//  params[0x14] == 7 and Cache254 params[0x28] node's
	//  params[0x28] == 0): marker 3 here, params[0x10] += args[0],
	//  marker 2 here, params[0x0C] = params[0x10] word,
	//  StoreMethodInformation via @0x48CE10 (phase 0):
	//  (&Handler_542760, 0, &Handler_542880, node,
	//  GlobalScriptsArray[174]). Decrease tail.
	static void State_542F80(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		Node* const parent = node->m_Parent;
		Node* const target28 = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x28);
		if (ParamWord(parent, 0x14) == 7 && ParamWord(target28, 0x28) == 0)
		{
			float value = 0.0f;
			if (args)
				std::memcpy(&value, args, sizeof(value));
			node->_86B4B0(3);
			float current;
			{
				const uint32_t bits = ParamWord(node, 0x10);
				std::memcpy(&current, &bits, sizeof(current));
			}
			const float sum = value + current;
			const uint32_t bits = *reinterpret_cast<const uint32_t*>(&sum);
			SetParamWord(node, 0x10, bits);
			node->_86B4B0(2);
			SetParamWord(node, 0xc, ParamWord(node, 0x10));
			thread->StoreMethodInformation(&Handler_542760, 0, &Handler_542880,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[174]);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_goodie_ctrl", "Node", false, true);
		
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x6ad, nullptr, 0);
		inst->AddMember(0xb50, nullptr, 0);
		inst->AddMember(0xb4f, nullptr, 0);
		inst->AddMember(0x1669, nullptr, 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x166a, nullptr, 0);
		inst->AddMember(0xd67, nullptr, 0);
		//	Ctor native @0x5438A0 (push site 0x5438CB): field_60 =
		//	Handler_542310; 7 AddMethod (@0x48A690), 8 AddLocal
		//	(@0x48A700: null, null, [0xA3CEB8]=tINTEGER,
		//	[0xA3CEE0]=tEntity x2 (Handler_542760), tEntity x2 +
		//	[0xA3CEC0]=tNUMBER (Handler_542880)) -- counts
		//	cross-checked against the skeleton census (7 handlers,
		//	8 locals).
		inst->SetField60(&Handler_542310);
		inst->AddMethod(0x11e, &Handler_542380, &State_542F50);
		inst->AddMethod(0x13a, &Handler_542310, &State_5426B0);
		inst->AddMethod(0x25c, &Handler_542760, &State_5427E0);
		inst->AddMethod(0x25d, &Handler_542760, &State_542830);
		inst->AddMethod(0x2be, &Handler_542310, &State_542740);
		inst->AddMethod(0x4cc, &Handler_542760, &State_543010);
		inst->AddMethod(0x614, &Handler_542760, &State_542F80);
		inst->AddLocal(&Handler_542310, nullptr);
		inst->AddLocal(&Handler_542380, nullptr);
		inst->AddLocal(&Handler_542760, tINTEGER);
		inst->AddLocal(&Handler_542760, tEntity);
		inst->AddLocal(&Handler_542760, tEntity);
		inst->AddLocal(&Handler_542880, tEntity);
		inst->AddLocal(&Handler_542880, tEntity);
		inst->AddLocal(&Handler_542880, tNUMBER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_goodie_ctrl::Create();
