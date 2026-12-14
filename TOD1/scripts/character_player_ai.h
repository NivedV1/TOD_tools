class character_player_ai : public Scriptbaked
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

	// Native 0x5ACB80 (helper called from State_5B8960-family
	// states with (thread); REA pseudocode + objdump receiver
	// tracking). Purpose: reset this character's animation
	// layers for a stance change: TriggerScript(0x45,0x4A)
	// on the scene node (@0x88C570 GetScene); when no saved
	// callstack at each step: send -7 {1.0f} to the Cache
	// params[0x29C] node; marker 2 on the parent, clear its
	// params[0x18], AnimLayer::SetIsFrozen(false) (@0x5010E0)
	// on the parent; clear bits 24/25 (mask 0xF3FFFFFF) of
	// the +0x34 word behind each of the params[0x130]/
	// [0x120]/[0x12C] nodes' params[0x20] subobjects; marker
	// 3 on this node, params[0x20] = 0; poll prop 1 on the
	// Cache264 params[0x10] node and TriggerGlobalScript
	// (0x22D) on the result; send -7 {1} to Cache264; send
	// -6 {2.0f,10.0f,1.0f,2}, -17 {params[0x128] +0x70/74/78,
	// 2}, -10 {5.0f,2}, -11 {params[0x128] +0x10..1C, 2} and
	// -5 to the params[0x128] node.
	static void Helper_5ACB80(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		auto bail = [&]() { return thread->HasSavedCallStack(); };
		uint32_t local18 = 0;
		{
			Entity* scene = node->GetScene();
			local18 = (uint32_t)(uintptr_t)scene;
			uint32_t buf[1] = { 0 };
			if (scene)
				reinterpret_cast<Node*>(scene)->TriggerScript(0x45, 0x4a, (const uint8_t*)buf);
		}
		if (bail())
			return;
		{
			const float one = 1.0f;
			uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&one) };
			SendScript(ParamNode(CacheScriptNode, 0x29c), -7, buf);
		}
		if (bail())
			return;
		{
			Node* const parent = node->m_Parent;
			if (parent)
				parent->_86B4B0(2);
			SetParamWord(parent, 0x18, 0);
			if (parent)
			{
				if (auto* const anim = dynamic_cast<AnimLayer*>(parent))
					anim->SetIsFrozen(false);
			}
		}
		for (int off : { 0x130, 0x120, 0x12c })
		{
			Node* const layerNode = ParamNode(node, off);
			const uint32_t subWord = ParamWord(layerNode, 0x20);
			if (subWord != 0)
			{
				uint32_t* const sub = (uint32_t*)(uintptr_t)subWord;
				if (sub[1] != 0)
				{
					uint32_t* const flagWord = (uint32_t*)((char*)(uintptr_t)sub[1] + 0x34);
					*flagWord &= 0xf3ffffff;
				}
			}
		}
		if (node)
			node->_86B4B0(3);
		SetParamWord(node, 0x20, 0);
		{
			uint32_t pollWord = 0;
			PollEntityProp_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 1, pollWord);
			Node* const pollNode = (Node*)(uintptr_t)pollWord;
			if (pollNode && IsRegisteredNode(pollNode))
				pollNode->TriggerGlobalScript(0x22d, nullptr);
		}
		if (bail())
			return;
		{
			uint32_t buf[1] = { 1 };
			SendScript(ParamNode(CacheScriptNode, 0x264), -7, buf);
		}
		if (bail())
			return;
		{
			const float two = 2.0f;
			const float ten = 10.0f;
			const float one = 1.0f;
			uint32_t buf[4] = {
				*reinterpret_cast<const uint32_t*>(&two),
				*reinterpret_cast<const uint32_t*>(&ten),
				*reinterpret_cast<const uint32_t*>(&one),
				2,
			};
			SendScript(ParamNode(node, 0x128), -6, buf);
		}
		if (bail())
			return;
		{
			Node* const target128 = ParamNode(node, 0x128);
			uint32_t buf[4] = {
				ParamWord(target128, 0x70),
				ParamWord(target128, 0x74),
				ParamWord(target128, 0x78),
				2,
			};
			SendScript(target128, -17, buf);
		}
		if (bail())
			return;
		{
			const float five = 5.0f;
			uint32_t buf[2] = { *reinterpret_cast<const uint32_t*>(&five), 2 };
			SendScript(ParamNode(node, 0x128), -10, buf);
		}
		if (bail())
			return;
		{
			Node* const target128 = ParamNode(node, 0x128);
			uint32_t buf[5] = {
				ParamWord(target128, 0x10),
				ParamWord(target128, 0x14),
				ParamWord(target128, 0x18),
				ParamWord(target128, 0x1c),
				2,
			};
			SendScript(target128, -11, buf);
		}
		if (bail())
			return;
		SendScript(ParamNode(node, 0x128), -5, nullptr);
	}

	// Purpose: choose this node's params[0x28]/[0x30] float
	// pair by stance source. When *word == 0 and
	// params[0x24] != 0: marker 5, params[0x28] = Cache
	// params[0x2B0] node's params[0x78], marker 7,
	// params[0x30] = that node's params[0x7C]. Otherwise
	// send -8 with a 1-word buffer to the parent node's
	// params[0x8C] node and read the buffer back: when
	// *word == 0, buffer != 0 and that node's
	// params[0x20] == 2 -> marker 5, params[0x28] = buffer,
	// marker 7, params[0x30] = Cache2B0 params[0x84]; else
	// when *word == 0 and the params[0x118] node's
	// params[0x6C] == 0x24 -> marker 5, params[0x28] =
	// buffer, marker 7, params[0x30] = Cache2B0
	// params[0x8C]; else when the params[0x12C] node's
	// params[0x2C] != 0 -> marker 5, params[0x28] = 15.0f
	// (@0x9BEE9C), marker 7, params[0x30] = 75.0f
	// (@0x9BF1F4); else marker 5, params[0x28] = buffer,
	// marker 7, params[0x30] = Cache2B0 params[0x74].
	// No saved-callstack check after the -8 send in native.
	static void Helper_5AC6D0(ScriptThread*, uint32_t* wordPtr)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !wordPtr)
			return;
		const uint32_t flag = *wordPtr;
		if (flag == 0 && ParamWord(node, 0x24) != 0)
		{
			Node* const cache2b0 = ParamNode(CacheScriptNode, 0x2b0);
			if (node)
				node->_86B4B0(5);
			SetParamWord(node, 0x28, ParamWord(cache2b0, 0x78));
			if (node)
				node->_86B4B0(7);
			SetParamWord(node, 0x30, ParamWord(cache2b0, 0x7c));
			return;
		}
		Node* const parent = node->m_Parent;
		Node* const parent8c = ParamNode(parent, 0x8c);
		uint32_t buf[1] = { 0 };
		SendScript(parent8c, -8, buf);
		if (flag == 0 && buf[0] != 0 && ParamWord(parent8c, 0x20) == 2)
		{
			if (node)
				node->_86B4B0(5);
			SetParamWord(node, 0x28, buf[0]);
			if (node)
				node->_86B4B0(7);
			SetParamWord(node, 0x30, ParamWord(ParamNode(CacheScriptNode, 0x2b0), 0x84));
			return;
		}
		if (flag == 0 && ParamWord(ParamNode(node, 0x118), 0x6c) == 0x24)
		{
			if (node)
				node->_86B4B0(5);
			SetParamWord(node, 0x28, buf[0]);
			if (node)
				node->_86B4B0(7);
			SetParamWord(node, 0x30, ParamWord(ParamNode(CacheScriptNode, 0x2b0), 0x8c));
			return;
		}
		if (ParamWord(ParamNode(node, 0x12c), 0x2c) != 0)
		{
			const float fifteen = 15.0f;
			const float seventyFive = 75.0f;
			if (node)
				node->_86B4B0(5);
			SetParamWord(node, 0x28, *reinterpret_cast<const uint32_t*>(&fifteen));
			if (node)
				node->_86B4B0(7);
			SetParamWord(node, 0x30, *reinterpret_cast<const uint32_t*>(&seventyFive));
			return;
		}
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x28, buf[0]);
		if (node)
			node->_86B4B0(7);
		SetParamWord(node, 0x30, ParamWord(ParamNode(CacheScriptNode, 0x2b0), 0x74));
	}

	// Purpose: character setup copy. Marker 9 here,
	// params[0x38] = 1000.0f ([0x9B3954]); then copy the
	// parent node's params[0x48/0x64/0x68/0x60/0x6C/0x4C]
	// words into params[0x118/0x120/0x124/0x128/0x12C/0x130]
	// with markers 0x35/0x37/0x38/0x39/0x3A/0x3B here before
	// each store. Marker 0xCA on the Cache node; when
	// element 7 (*28 = scale*7*4, list(entity) type
	// GlobalScriptsArray[65] @0xA3B8A8 chain
	// [[list+4]+4 + scale*index*4]) of the Cache
	// params[0x3A8] list is nonzero: marker 0xFC on Cache,
	// poll property 0x619 (@0x86A6A0) on element 20 of the
	// Cache params[0x470] list (*80 = scale*20*4), marker 2
	// here + params[0x1C] = poll float, marker 3 +
	// params[0x20] = 0.0f, marker 6 + params[0x2C] = 100.0f
	// ([0x9B39C0]). Then marker 1 + params[0x18] = 7, marker
	// 0, params[0x14] = parent params[0x10] word, marker
	// 0x11, marker 0x1F + params[0x58] = 1, marker 0x27 +
	// params[0xB8] = 0, marker 0x28 + params[0xE0] = 2.0f
	// ([0x9B363C]), marker 0x13 on the params[0x124] node +
	// params[0xE4] = 0.0f, that node's params[0x88] = 0,
	// marker 0x15 on it + its params[0x90] = 1. Marker 0xFC
	// on Cache, poll 0x1442 (@0x86A6A0) on Cache470 element
	// 20, marker 0xE here + params[0x4C] = poll float. Tail:
	// FindNode_Impl (@0x88EB60) on the Cache params[0x384]
	// node for "SombreroMove_Hat" / "Wrestler_Placeholder" /
	// "Mexican_Placeholder" / "Logical_Camera_Target"
	// ([0x9BF9CC]/[0x9BF9B4]/[0x9BF9A0]/[0x9BF988]), markers
	// 0x31/0x32/0x33/0x34 here, results stored to
	// params[0x108/0x10C/0x110/0x114]; after each of the
	// first three stores a saved callstack ([thread+0x3C])
	// returns at once. Raw list-chain reads and null guards
	// are port-side (Trigger_Condition ElemAt precedent).
	static void Helper_5B4970(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		auto setParamFloat = [&](Node* n, const int off, const float value) {
			uint32_t bits;
			std::memcpy(&bits, &value, sizeof(bits));
			SetParamWord(n, off, bits);
		};
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		auto listElemWord = [&](const uint32_t listWord, const int index) -> uint32_t {
			if (!listWord || !listType)
				return 0;
			const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
			if (!mid)
				return 0;
			const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
			if (!base)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
			return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
		};
		auto findOnCache384 = [&](const char* name) -> uint32_t {
			Node* const target384 = ParamNode(CacheScriptNode, 0x384);
			if (!target384)
				return 0;
			int find[2] = { 0, (int)(uintptr_t)name };
			target384->FindNode_Impl(find);
			return (uint32_t)find[0];
		};
		Node* const parent = node->m_Parent;
		if (node)
			node->_86B4B0(9);
		setParamFloat(node, 0x38, 1000.0f);
		{
			const uint32_t word = ParamWord(parent, 0x48);
			if (node)
				node->_86B4B0(0x35);
			SetParamWord(node, 0x118, word);
		}
		{
			const uint32_t word = ParamWord(parent, 0x64);
			if (node)
				node->_86B4B0(0x37);
			SetParamWord(node, 0x120, word);
		}
		{
			const uint32_t word = ParamWord(parent, 0x68);
			if (node)
				node->_86B4B0(0x38);
			SetParamWord(node, 0x124, word);
		}
		{
			const uint32_t word = ParamWord(parent, 0x60);
			if (node)
				node->_86B4B0(0x39);
			SetParamWord(node, 0x128, word);
		}
		{
			const uint32_t word = ParamWord(parent, 0x6c);
			if (node)
				node->_86B4B0(0x3a);
			SetParamWord(node, 0x12c, word);
		}
		{
			const uint32_t word = ParamWord(parent, 0x4c);
			if (node)
				node->_86B4B0(0x3b);
			SetParamWord(node, 0x130, word);
		}
		{
			const uint32_t list3A8 = ParamWord(CacheScriptNode, 0x3a8);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xca);
			if (listElemWord(list3A8, 7) != 0)
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xfc);
				float poll619 = 0.0f;
				if (Node* const elem = (Node*)(uintptr_t)listElemWord(ParamWord(CacheScriptNode, 0x470), 20))
					elem->GetScriptEntityPropertyValue(0x619, (uint8_t*)&poll619);
				if (node)
					node->_86B4B0(2);
				setParamFloat(node, 0x1c, poll619);
				if (node)
					node->_86B4B0(3);
				setParamFloat(node, 0x20, 0.0f);
				if (node)
					node->_86B4B0(6);
				setParamFloat(node, 0x2c, 100.0f);
			}
		}
		if (node)
			node->_86B4B0(1);
		SetParamWord(node, 0x18, 7);
		if (node)
			node->_86B4B0(0);
		{
			const uint32_t word = ParamWord(parent, 0x10);
			SetParamWord(node, 0x14, word);
			if (node)
				node->_86B4B0(0x11);
		}
		SetParamWord(node, 0x58, 1);
		if (node)
			node->_86B4B0(0x1f);
		SetParamWord(node, 0xb8, 0);
		if (node)
			node->_86B4B0(0x27);
		setParamFloat(node, 0xe0, 2.0f);
		if (node)
			node->_86B4B0(0x28);
		setParamFloat(node, 0xe4, 0.0f);
		{
			Node* const target124 = ParamNode(node, 0x124);
			if (target124)
				target124->_86B4B0(0x13);
			SetParamWord(target124, 0x88, 0);
			if (target124)
				target124->_86B4B0(0x15);
			SetParamWord(target124, 0x90, 1);
		}
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xfc);
		{
			float poll1442 = 0.0f;
			if (Node* const elem = (Node*)(uintptr_t)listElemWord(ParamWord(CacheScriptNode, 0x470), 20))
				elem->GetScriptEntityPropertyValue(0x1442, (uint8_t*)&poll1442);
			if (node)
				node->_86B4B0(0xe);
			setParamFloat(node, 0x4c, poll1442);
		}
		{
			const uint32_t found = findOnCache384("SombreroMove_Hat");
			if (node)
				node->_86B4B0(0x31);
			SetParamWord(node, 0x108, found);
		}
		if (thread && thread->HasSavedCallStack())
			return;
		{
			const uint32_t found = findOnCache384("Wrestler_Placeholder");
			if (node)
				node->_86B4B0(0x32);
			SetParamWord(node, 0x10c, found);
		}
		if (thread && thread->HasSavedCallStack())
			return;
		{
			const uint32_t found = findOnCache384("Mexican_Placeholder");
			if (node)
				node->_86B4B0(0x33);
			SetParamWord(node, 0x110, found);
		}
		if (thread && thread->HasSavedCallStack())
			return;
		{
			const uint32_t found = findOnCache384("Logical_Camera_Target");
			if (node)
				node->_86B4B0(0x34);
			SetParamWord(node, 0x114, found);
		}
	}

	//  Thread handlers for character_player_ai (native addresses in names).
	//  Park-shaped ports (character_root Handler_5C3060 precedent):
	//  state 0 AdjustStackSize(native Adjust) + push a second
	//  frame for this handler so the thread stays live for
	//  later dispatch; states 1/2 gate(2); other states pop
	//  (StackSize -= Adjust, PopFromCallstack); park tail
	//  state=1, sleep flags, deadline -1. The full native
	//  per-frame bodies past the park tail are NOT yet
	//  ported (see TODO census in Create()); registration
	//  + dispatch shape + thread lifetime match native.
	//  Handler native @0X5AB0E0: 1 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5AB0E0(ScriptThread* thread)
	{
		const int adjustCount = 1;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5AB0E0, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X5AB130: 1 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5AB130(ScriptThread* thread)
	{
		const int adjustCount = 1;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5AB130, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X5AB1A0: 3 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5AB1A0(ScriptThread* thread)
	{
		const int adjustCount = 1;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5AB1A0, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X5ABFB0: 2 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5ABFB0(ScriptThread* thread)
	{
		const int adjustCount = 1;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5ABFB0, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X5AC8D0: 0 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5AC8D0(ScriptThread* thread)
	{
		const int adjustCount = 1;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5AC8D0, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X5ACE10: 10 method(s), 1 local(s), AdjustStackSize(1).
	//  Purpose: field_60 idle thread for this script. State 0
	//  adjusts the 1-word frame; states 1/2 gate on 2
	//  (result 1 = stay); the shared tail sets state 1,
	//  sleep flags (bit 24 set / bit 25 clear =
	//  SetSleepFlags(true,false) @0x48CD00-clock read),
	//  reads the scene time and sets the sleep deadline
	//  -1. Other states drop the frame and pop
	//  (@0x48E470). No self-push in the native body.
	static void Handler_5ACE10(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state == 0)
		{
			thread->AdjustStackSize(1);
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

	//  Handler native @0X5AD2D0: 1 method(s), 1 local(s), AdjustStackSize(1).
	static void Handler_5AD2D0(ScriptThread* thread)
	{
		const int adjustCount = 1;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5AD2D0, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X5ADF40: 5 method(s), 1 local(s), AdjustStackSize(1).
	static void Handler_5ADF40(ScriptThread* thread)
	{
		const int adjustCount = 1;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5ADF40, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: quaternion slerp (@0x46C070, ECX = out
	//  buffer, in place on q1): interpolates q0 -> q1 by
	//  t (bird_aictrl/camera_basic_ai Helper_46C070 ports,
	//  libm acosf/sinf substituted for the native CRT
	//  leaves).
	static void Helper_46C070(const float* q0, float* q1, float t)
	{
		const float w0 = q1[0], w1 = q1[1], w2 = q1[2], w3 = q1[3];
		float dot = q0[2] * w2 + q0[1] * w1 + w3 * q0[3] + q0[0] * w0;
		const bool flip = dot < 0.0f;
		if (flip)
			dot = -dot;
		float f0, f1;
		if (1.0f - dot <= 0.01f)
		{
			f0 = 1.0f - t;
			f1 = t;
		}
		else
		{
			const float theta = acosf(dot);
			const float sinTheta = sinf(theta);
			f0 = sinf((1.0f - t) * theta) / sinTheta;
			f1 = sinf(t * theta) / sinTheta;
		}
		if (flip)
			f1 = -f1;
		q1[0] = q0[0] * f0 + w0 * f1;
		q1[1] = q0[1] * f0 + w1 * f1;
		q1[2] = q0[2] * f0 + w2 * f1;
		q1[3] = q0[3] * f0 + w3 * f1;
	}

	//  Handler native @0X5AE260: 9 method(s), 13 local(s), AdjustStackSize(33).
	//  Purpose: player_ai orientation blend driver. State 0
	//  sets identity quats in locals 0-3/7-10/11-14/29-32
	//  then overwrites locals 0-3 with the params[0x128]
	//  node's world orient (@0x88CAE0). Gate 1 zeroes
	//  locals 4-6 and sends -24 to the params[0x120] node;
	//  gate 4 sends -12 to the Cache260 params[0xC] node;
	//  gate 5 fires TriggerGlobalScript(0x497) on the
	//  Cache264 params[0x10] node when the params[0x12C]
	//  node's params[0x28] is set (then gate 6). The shared
	//  section clears local 6 when the params[0x118] node's
	//  params[0x50] is non-zero; while local 6 is set it
	//  advances local 15 by 2*RealTimePassed (@A3DCC0)
	//  clamped to [0,1], slerps locals 11-14 toward 7-10 by
	//  local 15 (Helper_46C070) into locals 29-32, journals
	//  markers 0x1B/0x1E on the params[0x124] node storing
	//  the result at its params+0xB0/+0xDC blocks, and
	//  applies it via SetWorldOrient (@0x88E660 wrapper of
	//  @0x87F240) on the parent node; gate 7 sends -18
	//  {locals 0-3} to params[0x128]; gate 8 copies the
	//  params[0x128] node's orient (@0x483680) into its
	//  params+0x20 block (marker 2 first) and, at local
	//  15 == 1.0, clears local 6 / sets local 4 = 1.0f
	//  bits. When local 5 == 0 it rotates the params[0x128]
	//  quat by cos/sin of
	//  RealTimePassed*0.5*params[0x78]*0.0055555557*-0.5
	//  and sends -11 {result,2} to params[0x128], then
	//  gate 9 normalizes the params[0x128] quat (marker 2).
	//  Otherwise it advances local 15 by
	//  1.6*TimePassed (@A3DCC4), repeats the slerp/store/
	//  apply section, gate 10 sends -18 {locals 0-3} to
	//  params[0x128], and gate 11 repeats the orient copy,
	//  journals marker 0x26 on params[0x128] and stores
	//  (1-local15)*0.7 + local15*0.2 at its params+0x148.
	//  Tail: state 0xC + frame wait. States 0xC/0xD gate
	//  on 0xD into the shared section; any gate -1 pops
	//  the 33-word frame. Receivers verified from objdump
	//  (@0x5AE260-0x5AF1xx); node+0x40 = parent.
	static void Handler_5AE260(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		float q[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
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
		auto popTail = [&]() {
			for (int i = 0; i < 0x21; ++i)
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
		auto copyOrient128 = [&]() {
			Node* const target128 = ParamNode(node, 0x128);
			if (target128)
			{
				Orientation orient{};
				target128->GetOrient(orient);
				float comps[4];
				std::memcpy(comps, &orient, sizeof(comps));
				target128->_86B4B0(2);
				SetParamWord(target128, 0x20, *reinterpret_cast<const uint32_t*>(&comps[0]));
				SetParamWord(target128, 0x24, *reinterpret_cast<const uint32_t*>(&comps[1]));
				SetParamWord(target128, 0x28, *reinterpret_cast<const uint32_t*>(&comps[2]));
				SetParamWord(target128, 0x2c, *reinterpret_cast<const uint32_t*>(&comps[3]));
			}
		};
		auto storeResult124 = [&]() {
			Node* const target124 = ParamNode(node, 0x124);
			if (target124)
				target124->_86B4B0(0x1b);
			setParamFloat(target124, 0xb0, q[0]);
			setParamFloat(target124, 0xb4, q[1]);
			setParamFloat(target124, 0xb8, q[2]);
			setParamFloat(target124, 0xbc, q[3]);
			if (target124)
				target124->_86B4B0(0x1e);
			setParamFloat(target124, 0xdc, q[0]);
			setParamFloat(target124, 0xe0, q[1]);
			setParamFloat(target124, 0xe4, q[2]);
			setParamFloat(target124, 0xe8, q[3]);
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
			{
				Orientation orient{};
				std::memcpy(&orient, q, sizeof(q));
				parent->SetWorldOrient(orient); //  @88E660 -> @87F240
			}
			thread->CurrentLocalSlot(29) = (int)*reinterpret_cast<const uint32_t*>(&q[0]);
			thread->CurrentLocalSlot(30) = (int)*reinterpret_cast<const uint32_t*>(&q[1]);
			thread->CurrentLocalSlot(31) = (int)*reinterpret_cast<const uint32_t*>(&q[2]);
			thread->CurrentLocalSlot(32) = (int)*reinterpret_cast<const uint32_t*>(&q[3]);
		};
		if (state < 0 || state > 0xd)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 4: goto Gate4;
		case 5: goto Gate5;
		case 6: goto Gate6;
		case 7: goto Gate7;
		case 8: goto Gate8;
		case 9: goto Gate9;
		case 0xa: goto Gate10;
		case 0xb: goto Gate11;
		case 0xc:
		case 0xd:
			if (!gate(0xd))
				return;
			goto Lab;
		case 0:
			break;
		default:
			popTail();
			return;
		}
		// State 0 body.
		thread->AdjustStackSize(0x21);
		thread->CurrentLocalSlot(0) = 0;
		thread->CurrentLocalSlot(1) = 0;
		thread->CurrentLocalSlot(2) = 0;
		slotF(3) = 1.0f;
		thread->CurrentLocalSlot(7) = 0;
		thread->CurrentLocalSlot(8) = 0;
		thread->CurrentLocalSlot(9) = 0;
		slotF(10) = 1.0f;
		thread->CurrentLocalSlot(11) = 0;
		thread->CurrentLocalSlot(12) = 0;
		thread->CurrentLocalSlot(13) = 0;
		slotF(14) = 1.0f;
		thread->CurrentLocalSlot(29) = 0;
		thread->CurrentLocalSlot(30) = 0;
		thread->CurrentLocalSlot(31) = 0;
		slotF(32) = 1.0f;
		if (Node* const target128 = ParamNode(node, 0x128))
		{
			int orientBuf[4] = { 0, 0, 0, 0 };
			target128->GetWorldOrient(orientBuf);
			thread->CurrentLocalSlot(0) = orientBuf[0];
			thread->CurrentLocalSlot(1) = orientBuf[1];
			thread->CurrentLocalSlot(2) = orientBuf[2];
			thread->CurrentLocalSlot(3) = orientBuf[3];
		}
	Gate1:
		if (!gate(1))
			return;
		slotF(4) = 0.0f;
		slotF(5) = 0.0f;
		slotF(6) = 0.0f;
		SendScript(ParamNode(node, 0x120), -24, nullptr);
	Gate4:
		if (!gate(4))
			return;
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0xc), -12, nullptr);
	Gate5:
		if (!gate(5))
			return;
		if (ParamWord(ParamNode(node, 0x12c), 0x28) != 0)
		{
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
				target->TriggerGlobalScript(0x497, nullptr);
			goto Gate6;
		}
		goto Lab;
	Gate6:
		if (!gate(6))
			return;
	Lab:
		if (paramFloat(ParamNode(node, 0x118), 0x50) != 0.0f)
			slotF(6) = 0.0f;
		if (slotF(6) != 0.0f)
		{
			float t = Scene::RealTimePassed * 2.0f + slotF(15);
			slotF(15) = t;
			if (t < 0.0f)
				t = 0.0f;
			else if (1.0f < t)
				t = 1.0f;
			slotF(15) = t;
			const float q0[4] = { slotF(11), slotF(12), slotF(13), slotF(14) };
			q[0] = slotF(7);
			q[1] = slotF(8);
			q[2] = slotF(9);
			q[3] = slotF(10);
			Helper_46C070(q0, q, t);
			storeResult124();
			goto Gate7Flow;
		}
		goto AfterBlendA;
	Gate7:
		goto Gate7Flow;
	Gate7Flow:
		if (!gate(7))
			return;
		{
			uint32_t buf[4] = {
				(uint32_t)thread->CurrentLocalSlot(0),
				(uint32_t)thread->CurrentLocalSlot(1),
				(uint32_t)thread->CurrentLocalSlot(2),
				(uint32_t)thread->CurrentLocalSlot(3),
			};
			SendScript(ParamNode(node, 0x128), -18, buf);
		}
	Gate8:
		goto Gate8Flow;
	Gate8Flow:
		if (!gate(8))
			return;
		copyOrient128();
		if (slotF(15) == 1.0f)
		{
			slotF(6) = 0.0f;
			thread->CurrentLocalSlot(4) = 1;
		}
	AfterBlendA:
		if (slotF(5) == 0.0f)
		{
			Node* const target128 = ParamNode(node, 0x128);
			const float a = paramFloat(target128, 0x20);
			const float b = paramFloat(target128, 0x24);
			const float c = paramFloat(target128, 0x28);
			const float d = paramFloat(target128, 0x2c);
			//  The native GetOrient read into the scratch
			//  quat here is dead (overwritten by the sin
			//  result below); modelled skipped.
			const float angle = Scene::RealTimePassed * 0.5f * paramFloat(node, 0x78) * 0.0055555557f * -0.5f;
			const float cosT = Helper_4659A0(angle);
			const float sinT = Helper_465AA0(angle);
			uint32_t buf[5] = { 0, 0, 0, 0, 2 };
			const float r0 = a * cosT + d * sinT;
			const float r1 = b * cosT + c * sinT;
			const float r2 = c * cosT - b * sinT;
			const float r3 = d * cosT - a * sinT;
			std::memcpy(&buf[0], &r0, sizeof(r0));
			std::memcpy(&buf[1], &r1, sizeof(r1));
			std::memcpy(&buf[2], &r2, sizeof(r2));
			std::memcpy(&buf[3], &r3, sizeof(r3));
			SendScript(target128, -11, buf);
			goto Gate9Flow;
		}
		else
		{
			float t = Scene::TimePassed * 1.6f + slotF(15);
			slotF(15) = t;
			if (t < 0.0f)
				t = 0.0f;
			else if (1.0f < t)
				t = 1.0f;
			slotF(15) = t;
			const float q0[4] = { slotF(11), slotF(12), slotF(13), slotF(14) };
			q[0] = slotF(7);
			q[1] = slotF(8);
			q[2] = slotF(9);
			q[3] = slotF(10);
			Helper_46C070(q0, q, t);
			storeResult124();
			goto Gate10Flow;
		}
	Gate9:
		goto Gate9Flow;
	Gate9Flow:
		if (!gate(9))
			return;
		{
			Node* const target128 = ParamNode(node, 0x128);
			if (target128)
				target128->_86B4B0(2);
			const float a = paramFloat(target128, 0x20);
			const float b = paramFloat(target128, 0x24);
			const float c = paramFloat(target128, 0x28);
			const float d = paramFloat(target128, 0x2c);
			const float inv = 1.0f / sqrtf(a * a + b * b + c * c + d * d);
			setParamFloat(target128, 0x20, a * inv);
			setParamFloat(target128, 0x24, b * inv);
			setParamFloat(target128, 0x28, c * inv);
			setParamFloat(target128, 0x2c, d * inv);
		}
		goto Tail12;
	Gate10:
		goto Gate10Flow;
	Gate10Flow:
		if (!gate(10))
			return;
		{
			uint32_t buf[4] = {
				(uint32_t)thread->CurrentLocalSlot(0),
				(uint32_t)thread->CurrentLocalSlot(1),
				(uint32_t)thread->CurrentLocalSlot(2),
				(uint32_t)thread->CurrentLocalSlot(3),
			};
			SendScript(ParamNode(node, 0x128), -18, buf);
		}
	Gate11:
		goto Gate11Flow;
	Gate11Flow:
		if (!gate(11))
			return;
		copyOrient128();
		{
			Node* const target128 = ParamNode(node, 0x128);
			if (target128)
				target128->_86B4B0(0x26);
			const float t = slotF(15);
			setParamFloat(target128, 0x148, (1.0f - t) * 0.7f + t * 0.2f);
		}
	Tail12:
		thread->SetCurrentStackState(0xc);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	}

	//  Handler native @0X5B0010: 7 method(s), 4 local(s), AdjustStackSize(4).
	static void Handler_5B0010(ScriptThread* thread)
	{
		const int adjustCount = 4;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5B0010, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X5B03A0: 3 method(s), 3 local(s), AdjustStackSize(5).
	static void Handler_5B03A0(ScriptThread* thread)
	{
		const int adjustCount = 5;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5B03A0, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X5B1060: 4 method(s), 2 local(s), AdjustStackSize(4).
	static void Handler_5B1060(ScriptThread* thread)
	{
		const int adjustCount = 4;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5B1060, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X5B1C30: 9 method(s), 6 local(s), AdjustStackSize(6).
	static void Handler_5B1C30(ScriptThread* thread)
	{
		const int adjustCount = 6;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5B1C30, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X5B27F0: 0 method(s), 1 local(s), AdjustStackSize(1).
	static void Handler_5B27F0(ScriptThread* thread)
	{
		const int adjustCount = 1;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5B27F0, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X5B2DB0: 4 method(s), 1 local(s), AdjustStackSize(3).
	static void Handler_5B2DB0(ScriptThread* thread)
	{
		const int adjustCount = 3;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5B2DB0, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: VM pair helper @0x62E110: clear the target
	//  node's Disable bit via SetFlags(flags & 0xFFE)
	//  unless the CommonScriptNode parameter at +0x88 is
	//  set (master_control_load_ctrl Helper_62E110 copy).
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || ParamWord(CommonScriptNode, 0x88) != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target || !IsRegisteredNode(target))
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: float sine polynomial (@0x465AA0, callee-free
	//  leaf; bird_aictrl/camera_system copies).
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

	//  Purpose: float cosine (@0x4659A0): sinf(x + pi/2)
	//  via the sine leaf above.
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Handler native @0X5B3690: 4 method(s), 16 local(s), AdjustStackSize(19).
	//  Purpose: player_ai character setup chain (states
	//  0..0x13). State 0 inits locals (8/9/10 = 0, 11 =
	//  1.0f, 4 = 25.0f bits, 5 = Cache274 params+4 word,
	//  0/1/2/3/7/13/14 = 0), journals marker 0x3F on this
	//  node, stores 0x1C to params[0x140], sends -67
	//  {parent word} to the Cache254 params[0x3C] node.
	//  Gates 1..0x11 then step the chain: -8/-9 to the
	//  parent params[0x70] node; -36 {1,0x22} to
	//  params[0x118]; -3 {7,20.0f,0} to the parent
	//  params[0x9C] node; poll prop 2 on the Cache264
	//  params[0x20] node, TriggerGlobalScript(0x288) on a
	//  non-zero result (re-poll first); -36 to
	//  params[0x12C]; -5 to the Cache264 node; Cache =
	//  Common node + Helper_62E110 on the Cache264
	//  params[0x24] word; marker 2 + params[0x18] = 0xB on
	//  the parent; -5 to params[0x128]; -6 {2.0f,10.0f,
	//  1.0f,2} to params[0x128]; -17 {params128 +0x70/74/
	//  78 floats, 2} to params[0x128]; -10 {5.0f,2} to
	//  params[0x128]; -11 {params128 +0x10..1C words,2}
	//  to params[0x128]. Gate 0x10 computes slot 12 =
	//  params128[0x78] - 2.0 and rotates the params128
	//  +0x10 quat by cos/sin(-0.25) into locals 8-11,
	//  journals marker 0x1F9 on the Common node, clears
	//  Common params[0x864] and sends -37 to the Cache254
	//  node. Gate 0x11 pass (or states 0x12/0x13) sets
	//  state 0x12 and sleeps -1 (@0x48F2E0). Any gate
	//  result -1 drops the 19-word frame and pops
	//  (@0x48E470). Receivers verified from objdump
	//  (@0x5B3690-0x5B3Fxx); node+0x40 = parent.
	static void Handler_5B3690(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto paramFloat = [&](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto popTail = [&]() {
			for (int i = 0; i < 0x13; ++i)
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
		auto pollProp2 = [&]() -> uint32_t {
			uint32_t word = 0;
			PollEntityProp_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x20), 2, word);
			return word;
		};
		if (state < 0 || state > 0x13)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 4: goto Gate4;
		case 5: goto Gate5;
		case 6: goto Gate6;
		case 7: goto Gate7;
		case 8: goto Gate8;
		case 9: goto Gate9;
		case 0xa: goto Gate10;
		case 0xb: goto Gate11;
		case 0xc: goto Gate12;
		case 0xd: goto Gate13;
		case 0xe: goto Gate14;
		case 0xf: goto Gate15;
		case 0x10: goto Gate16;
		case 0x11: goto Gate17;
		case 0x12:
		case 0x13:
			if (!gate(0x13))
				return;
			goto TailSleep;
		case 0:
			break;
		default:
			popTail();
			return;
		}
		// State 0 body.
		thread->AdjustStackSize(0x13);
		thread->CurrentLocalSlot(8) = 0;
		thread->CurrentLocalSlot(9) = 0;
		thread->CurrentLocalSlot(10) = 0;
		slotF(11) = 1.0f;
		if (node)
			node->_86B4B0(0x3f);
		SetParamWord(node, 0x140, 0x1c);
		thread->CurrentLocalSlot(0) = 0;
		thread->CurrentLocalSlot(4) = (int)0x41c80000; //  25.0f bits
		thread->CurrentLocalSlot(1) = 0;
		thread->CurrentLocalSlot(2) = 0;
		thread->CurrentLocalSlot(3) = 0;
		thread->CurrentLocalSlot(5) = (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 4);
		thread->CurrentLocalSlot(7) = 0;
		thread->CurrentLocalSlot(13) = 0;
		thread->CurrentLocalSlot(14) = 0;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			uint32_t buf[1] = { (uint32_t)(uintptr_t)parent };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -67, buf);
		}
	Gate1:
		if (!gate(1))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			SendScript(ParamNode(parent, 0x70), -8, nullptr);
		}
	Gate4:
		if (!gate(4))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			SendScript(ParamNode(parent, 0x70), -9, nullptr);
		}
	Gate5:
		if (!gate(5))
			return;
		{
			uint32_t buf[2] = { 1, 0x22 };
			SendScript(ParamNode(node, 0x118), -36, buf);
		}
	Gate6:
		if (!gate(6))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			const float twenty = 20.0f;
			uint32_t buf[3] = { 7, *reinterpret_cast<const uint32_t*>(&twenty), 0 };
			SendScript(ParamNode(parent, 0x9c), -3, buf);
		}
	Gate7:
		if (!gate(7))
			return;
		if (pollProp2() != 0)
		{
			const uint32_t word = pollProp2();
			Node* const target = (Node*)(uintptr_t)word;
			if (target && IsRegisteredNode(target))
				target->TriggerGlobalScript(0x288, nullptr);
			goto Gate8Entry;
		}
		goto LabSend36;
	Gate8:
		goto Gate8Entry;
	Gate8Entry:
		if (!gate(8))
			return;
	LabSend36:
		SendScript(ParamNode(node, 0x12c), -36, nullptr);
	Gate9:
		if (!gate(9))
			return;
		SendScript(ParamNode(CacheScriptNode, 0x264), -5, nullptr);
	Gate10:
		if (!gate(10))
			return;
		{
			int slotWord = (int)ParamWord(ParamNode(CacheScriptNode, 0x264), 0x24);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slotWord);
		}
	Gate11:
		if (!gate(11))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(2);
			SetParamWord(parent, 0x18, 0xb);
		}
		SendScript(ParamNode(node, 0x128), -5, nullptr);
	Gate12:
		if (!gate(12))
			return;
		{
			const float two = 2.0f;
			const float ten = 10.0f;
			const float one = 1.0f;
			uint32_t buf[4] = {
				*reinterpret_cast<const uint32_t*>(&two),
				*reinterpret_cast<const uint32_t*>(&ten),
				*reinterpret_cast<const uint32_t*>(&one),
				2,
			};
			SendScript(ParamNode(node, 0x128), -6, buf);
		}
	Gate13:
		if (!gate(13))
			return;
		{
			Node* const target128 = ParamNode(node, 0x128);
			uint32_t buf[4] = {
				ParamWord(target128, 0x70),
				ParamWord(target128, 0x74),
				ParamWord(target128, 0x78),
				2,
			};
			SendScript(target128, -17, buf);
		}
	Gate14:
		if (!gate(14))
			return;
		{
			const float five = 5.0f;
			uint32_t buf[2] = { *reinterpret_cast<const uint32_t*>(&five), 2 };
			SendScript(ParamNode(node, 0x128), -10, buf);
		}
	Gate15:
		if (!gate(15))
			return;
		{
			Node* const target128 = ParamNode(node, 0x128);
			uint32_t buf[5] = {
				ParamWord(target128, 0x10),
				ParamWord(target128, 0x14),
				ParamWord(target128, 0x18),
				ParamWord(target128, 0x1c),
				2,
			};
			SendScript(target128, -11, buf);
		}
	Gate16:
		if (!gate(16))
			return;
		{
			Node* const target128 = ParamNode(node, 0x128);
			const float a = paramFloat(target128, 0x10);
			const float b = paramFloat(target128, 0x14);
			const float c = paramFloat(target128, 0x18);
			const float d = paramFloat(target128, 0x1c);
			slotF(12) = paramFloat(target128, 0x78) - 2.0f;
			const float cosT = Helper_4659A0(-0.25f);
			const float sinT = Helper_465AA0(-0.25f);
			slotF(8) = cosT * a + d * sinT;
			slotF(9) = cosT * b - c * sinT;
			slotF(10) = cosT * c + b * sinT;
			slotF(11) = cosT * d - a * sinT;
		}
		if (CommonScriptNode)
			CommonScriptNode->_86B4B0(0x1f9);
		SetParamWord(CommonScriptNode, 0x864, 0);
		SendScript(ParamNode(CacheScriptNode, 0x254), -37, nullptr);
	Gate17:
		if (!gate(17))
			return;
	TailSleep:
		thread->SetCurrentStackState(0x12);
		thread->SetSleepTime(-1.0f, false);
		return;
	}

	//  Handler native @0X5B46B0: 2 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5B46B0(ScriptThread* thread)
	{
		const int adjustCount = 1;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5B46B0, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X5B4D10: 1 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5B4D10(ScriptThread* thread)
	{
		const int adjustCount = 1;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5B4D10, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X5B5230: 5 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5B5230(ScriptThread* thread)
	{
		const int adjustCount = 1;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5B5230, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X5B54A0: 1 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5B54A0(ScriptThread* thread)
	{
		const int adjustCount = 1;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5B54A0, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X5B5950: 7 method(s), 1 local(s), AdjustStackSize(1).
	static void Handler_5B5950(ScriptThread* thread)
	{
		const int adjustCount = 1;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5B5950, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X5B6E10: 12 method(s), 16 local(s), AdjustStackSize(18).
	//  Purpose: player_ai stance/move setup driver. State 0
	//  adjusts the 18-word frame, zeroes locals 0/1 and sends
	//  -13 (null) to the parent node's params[0x74] node
	//  (native node+0x40 = parent, m_Parent). Gate 1 then
	//  journals marker 0xB on the params[0x120] node and
	//  clears its params[0x44], journals marker 0x11 on the
	//  params[0x118] node and clears its params[0x74], and
	//  sends -19 {0} to the params[0x128] node. Gate 2 sends
	//  -14 {1} to the parent node. Gate 3 journals marker 1
	//  on the parent params[0x28] node, sets its
	//  params[0xC] = 1, sets state 4 and pushes
	//  Handler_5B5950 (native script [0xA3B890] =
	//  GlobalScriptsArray[59]). States 4/5 gate on 5, then
	//  set state 6 and sleep -1 (@0x48F2E0); states 6/7
	//  gate on 7 (result 1 = stay). Shared tail drops the
	//  18-word frame and pops (@0x48E470). Receivers
	//  verified from objdump (@0x5B6E10-0x5B6Fxx).
	static void Handler_5B6E10(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 0x12; ++i)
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
		auto gateTail = [&](const int gateIndex) {
			if (!thread->HasSavedCallStack())
			{
				popTail();
				return;
			}
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == 1)
				return;
			popTail();
		};
		if (state < 0 || state > 7)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1:
			goto Gate1;
		case 2:
			goto Gate2;
		case 3:
			goto Gate3;
		case 4:
		case 5:
			if (!thread->HasSavedCallStack())
			{
				thread->SetCurrentStackState(6);
				thread->SetSleepTime(-1.0f, false);
				return;
			}
			{
				const int result = thread->PopFromStackAndSetCurrent(5);
				if (result == 1)
					return;
				if (result == -1)
				{
					popTail();
					return;
				}
			}
			thread->SetCurrentStackState(6);
			thread->SetSleepTime(-1.0f, false);
			return;
		case 6:
		case 7:
			gateTail(7);
			return;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(0x12);
		thread->CurrentLocalSlot(0) = 0;
		thread->CurrentLocalSlot(1) = 0;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			SendScript(ParamNode(parent, 0x74), -13, nullptr);
		}
	Gate1:
		if (!gate(1))
			return;
		if (Node* const target120 = ParamNode(node, 0x120))
		{
			target120->_86B4B0(0xb);
			SetParamWord(target120, 0x44, 0);
		}
		if (Node* const target118 = ParamNode(node, 0x118))
		{
			target118->_86B4B0(0x11);
			SetParamWord(target118, 0x74, 0);
		}
		{
			uint32_t buf = 0;
			SendScript(ParamNode(node, 0x128), -19, &buf);
		}
	Gate2:
		if (!gate(2))
			return;
		{
			uint32_t buf = 1;
			Node* const parent = node ? node->m_Parent : nullptr;
			SendScript(parent, -14, &buf);
		}
	Gate3:
		if (!gate(3))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			Node* const parent28 = ParamNode(parent, 0x28);
			if (parent28)
				parent28->_86B4B0(1);
			SetParamWord(parent28, 0xc, 1);
		}
		thread->SetCurrentStackState(4);
		thread->PushToCallStack(&Handler_5B5950, 0, node, nullptr);
		return;
	}

	//  Handler native @0X5B89A0: 1 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5B89A0(ScriptThread* thread)
	{
		const int adjustCount = 1;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5B89A0, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;
		default:
			popTail();
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Paired method states (native addresses in names) are
	//  DecreaseStateMessageCount stubs preserving dispatch;
	//  bodies not yet ported (see TODO census in Create()).
	// Native 0x5B8C50 (method id 0x11E, thread Handler_5AB0E0),
	// 0x5B8C50-0x5B8C76 jmp 0x48CD50 (objdump). Purpose:
	// StoreMethodInformation (@0x48CDF0) to Handler_5B89A0.
	// Decrease tail (jmp).
	static void State_5B8C50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_5AB0E0, -1, &Handler_5B89A0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B8A50 (method id 0x11F, thread Handler_5B89A0),
	// 0x5B8A50-0x5B8A76 jmp 0x48CD50 (objdump). Purpose:
	// StoreMethodInformation (@0x48CDF0) to Handler_5AB0E0.
	// Decrease tail (jmp).
	static void State_5B8A50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_5B89A0, -1, &Handler_5AB0E0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B4CD0 (method id 0x13B, thread Handler_5ACE10),
	// 0x5B4CD0-0x5B4D0A jmp 0x48CD50 (objdump). Purpose: run
	// Helper_5B4970(thread, 0); when no saved callstack
	// ([thread+0x3C] == 0), StoreMethodInformation
	// (@0x48CE10) to Handler_5AB0E0. Decrease tail either way.
	static void State_5B4CD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_5B4970(thread, nullptr);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_5ACE10, 0, &Handler_5AB0E0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[59]);
		}
		thread->DecreaseStateMessageCount();
	}
	static void State_5ACE90(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AD100 (method id 0x13D, thread Handler_5ACE10),
	// 0x5AD100-0x5AD119 (tail jmp) (objdump). Purpose: call
	// the native helper @0x5AB010 (ecx = the parent node's
	// params[0x50] node, stack arg 0) -- that helper is
	// Character::SetIsFrozen(false), already ported
	// (Character.cpp; StoreProperty(10) when the freeze bit
	// changes). Decrease tail (jmp).
	static void State_5AD100(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		Node* const target = ParamNode(parent, 0x50);
		if (target)
		{
			if (auto* const character = dynamic_cast<Character*>(target))
				character->SetIsFrozen(false);
		}
		thread->DecreaseStateMessageCount();
	}
	static void State_5B6900(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	// Purpose: journal marker 0xD on this node, copy thread
	// local slot 0 to params[0x48]; marker 5, copy slot 1 to
	// params[0x28] (comiss params[0x20] vs params[0x1C] in
	// between, jb = params[0x20] < params[0x1C]).
	// Params[0x20] < params[0x1C] -> StoreMethodInformation
	// (@0x48CDF0) to Handler_5B5950. Else when the parent
	// params[0x88] node's params[0x8] is 0:
	// TriggerGlobalScript(0x620, null) on this node.
	// Decrease tail either way.
	static void State_5B6670(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto paramFloat = [&](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		if (node)
			node->_86B4B0(0xd);
		SetParamWord(node, 0x48, (uint32_t)thread->CurrentLocalSlot(0));
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x28, (uint32_t)thread->CurrentLocalSlot(1));
		if (!(paramFloat(node, 0x20) >= paramFloat(node, 0x1c)))
		{
			thread->StoreMethodInformation(&Handler_5B0010, -1, &Handler_5B5950,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[59]);
		}
		else
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (ParamWord(ParamNode(parent, 0x88), 0x8) == 0 && node)
				node->TriggerGlobalScript(0x620, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B5B10 (method id 0x18E, thread Handler_5B5950),
	// 0x5B5B10-0x5B5BD8 ret (objdump). Purpose: send -5
	// (null) to the params[0x128] node (saved bail ->
	// Decrease); marker 4 on this node; params[0x24] =
	// args[0] word; send -4 {7, that node's params[0x20]
	// word or the word itself when 0} to the Cache254
	// params[0x1C] node; when unsaved StoreMethodInformation
	// (@0x48CDF0) to Handler_5B1C30. Decrease tail.
	static void State_5B5B10(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x128), -5, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(4);
		const uint32_t* const argWords = (const uint32_t*)args;
		const uint32_t arg0 = argWords ? argWords[0] : 0;
		SetParamWord(node, 0x24, arg0);
		Node* const argNode = (Node*)(uintptr_t)arg0;
		const uint32_t word20 = ParamWord(argNode, 0x20);
		uint32_t buf[2] = { 7, word20 != 0 ? word20 : arg0 };
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_5B5950, -1, &Handler_5B1C30,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[59]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Handler_5B6E10. Decrease tail (jmp).
	static void State_5B2F10(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(2) = 0;
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AD1E0 (method id 0x1D6, thread Handler_5ACE10),
	// 0x5AD1E0-0x5AD23B jmp 0x48CD50 (objdump). Purpose: when
	// params[0x20] (float) * 2.0f ([0x9B363C]) exceeds
	// params[0x1C] (float): marker 3 on this node,
	// params[0x20] = params[0x1C] * 0.5f ([0x9B37C8]), and
	// TriggerGlobalScript(0x3C4, null) on the Cache264
	// params[0x10] node. Decrease tail either way.
	static void State_5AD1E0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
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
		if (paramFloat(node, 0x20) * 2.0f > paramFloat(node, 0x1c))
		{
			if (node)
				node->_86B4B0(3);
			setParamFloat(node, 0x20, paramFloat(node, 0x1c) * 0.5f);
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
				target->TriggerGlobalScript(0x3c4, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AD070 (method id 0x1D7, thread Handler_5ACE10),
	// 0x5AD070-0x5AD0EE jmp 0x48CD50 (objdump). Purpose:
	// swap collision-ignore between this node's parent
	// (node+0x40) and the params[0x24] node, when the latter
	// word is set (@@0x88F450 = Node::RemoveIgnoreNode,
	// @0x88F4D0 = Node::IgnoreNode, TOD1/Node.h:269-270;
	// args[0] is the other node): parent.RemoveIgnoreNode
	// {params24-node}; saved bail -> Decrease;
	// parent.IgnoreNode {params24-node}; saved bail;
	// params24-node.RemoveIgnoreNode {parent}; saved bail;
	// params24-node.IgnoreNode {parent}. Decrease tail.
	static void State_5AD070(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x24) == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const parent = node ? node->m_Parent : nullptr;
		Node* const target24 = ParamNode(node, 0x24);
		if (!parent || !target24)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		int buf[1] = { (int)(uintptr_t)target24 };
		parent->RemoveIgnoreNode(buf);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		buf[0] = (int)(uintptr_t)target24;
		parent->IgnoreNode(buf);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		buf[0] = (int)(uintptr_t)parent;
		target24->RemoveIgnoreNode(buf);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		buf[0] = (int)(uintptr_t)parent;
		target24->IgnoreNode(buf);
		thread->DecreaseStateMessageCount();
	}
	static void State_5B34F0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AE1C0 (method id 0x250, thread Handler_5B5950),
	// 0x5AE1C0-0x5AE210 jmp 0x48CD50 (objdump). Purpose: send
	// -11 (null) to the parent params[0x74] node (saved bail
	// -> Decrease), then -10 (null) to the params[0x130] node
	// (saved bail), then -23 (null) to the params[0x118] node.
	// Decrease tail. (node+0x40 = parent.)
	static void State_5AE1C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		SendScript(ParamNode(parent, 0x74), -11, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x130), -10, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x118), -23, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B0280 (method id 0x250, thread Handler_5B0010),
	// 0x5B0280-0x5B02EB jmp 0x48CD50 (objdump). Purpose:
	// journal marker 0xD on this node, copy thread local
	// slot 0 (word at [A3B760]+offset*4+0) to params[0x48];
	// marker 5, copy slot 1 ([...+4]) to params[0x28]; send
	// -11 (null) to the parent node's params[0x74] node
	// (node+0x40 = parent); saved bail -> Decrease; send
	// -10 (null) to the params[0x130] node. Decrease tail.
	static void State_5B0280(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xd);
		SetParamWord(node, 0x48, (uint32_t)thread->CurrentLocalSlot(0));
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x28, (uint32_t)thread->CurrentLocalSlot(1));
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			SendScript(ParamNode(parent, 0x74), -11, nullptr);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x130), -10, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B8820 (method id 0x250, thread Handler_5B3690),
	// 0x5B8820-0x5B885A ret (objdump). Purpose: when thread
	// local slot 14 ([[stack]+4][idx] + 0x38) is 0,
	// StoreMethodInformation (@0x48CDF0) to Handler_5B46B0.
	// Decrease tail (jmp).
	static void State_5B8820(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (thread->CurrentLocalSlot(14) == 0)
		{
			thread->StoreMethodInformation(&Handler_5B3690, -1, &Handler_5B46B0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[59]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AE220 (method id 0x253, thread Handler_5B5950),
	// 0x5AE220-0x5AE25A jmp 0x48CD50 (objdump). Purpose:
	// send -12 (null) to the parent node's params[0x74] node
	// (saved bail -> Decrease); then send -10 (null) to the
	// params[0x130] node. Decrease tail.
	static void State_5AE220(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		SendScript(ParamNode(parent, 0x74), -12, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x130), -10, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B2080 (method id 0x253, thread Handler_5B1C30),
	// 0x5B2080-0x5B2113 jmp 0x48CD50 (objdump). Purpose:
	// when thread local slot 1 (Handler_5B1C30) is nonzero:
	// slot 2 = 1; then, when the params[0x24] node's
	// params[0x48] node's params[0x4E4] or params[0xA8] is
	// nonzero, slot 2 = 0. When slot 2 is set: send -5
	// {1} to that params[0x48] node (saved bail ->
	// Decrease), send -15 (null) to the params[0x118] node.
	// Decrease tail (slot 1 clear or slot 2 clear -> tail).
	static void State_5B2080(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (thread->CurrentLocalSlot(1) == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->CurrentLocalSlot(2) = 1;
		{
			Node* const target24 = ParamNode(node, 0x24);
			if (target24)
			{
				Node* const target48 = ParamNode(target24, 0x48);
				if (ParamWord(target48, 0x4e4) != 0 || ParamWord(target48, 0xa8) != 0)
					thread->CurrentLocalSlot(2) = 0;
			}
		}
		if (thread->CurrentLocalSlot(2) == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			Node* const target48 = ParamNode(ParamNode(node, 0x24), 0x48);
			uint32_t buf[1] = { 1 };
			SendScript(target48, -5, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x118), -15, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B5750 (method id 0x27B, thread Handler_5ADF40),
	// 0x5B5750-0x5B57BB jmp 0x48CD50 (objdump). Purpose:
	// fire TriggerGlobalScript(0x3E4, null) (@0x86A340) on
	// the Cache264 params[0x10] node; saved-callstack bail
	// -> Decrease; send -5 (null) (@0x869E60) to the
	// params[0x128] node; saved bail; StoreMethodInformation
	// (@0x48CDF0) to Handler_5B5230. Decrease tail.
	static void State_5B5750(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
			target->TriggerGlobalScript(0x3e4, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x128), -5, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->StoreMethodInformation(&Handler_5ADF40, -1, &Handler_5B5230,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B1B40 (method id 0x27B, thread Handler_5B1060),
	// 0x5B1B40-0x5B1B84 jmp 0x48CD50 (objdump). Purpose: send
	// -5 (null) to the params[0x24] node's params[0x14] node
	// (saved bail -> Decrease); StoreMethodInformation
	// (@0x48CDF0) to Handler_5B03A0. Decrease tail.
	static void State_5B1B40(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(ParamNode(node, 0x24), 0x14), -5, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->StoreMethodInformation(&Handler_5B1060, -1, &Handler_5B03A0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AD120 (method id 0x2BE, thread Handler_5ACE10),
	// 0x5AD120-0x5AD1D4 jmp 0x48CD50 (objdump). Purpose:
	// marker 3 on the Cache params[0x258] node and clear its
	// params[0x20] (0.0f); TriggerGlobalScript(0x3C4, null)
	// on the Cache264 params[0x10] node; saved bail ->
	// Decrease between each remaining step:
	// TriggerGlobalScript(0x176, {1}) on this node;
	// TriggerGlobalScript(0x183, null) on this node;
	// marker 0x2E on this node, params[0xFC] = 0,
	// TriggerGlobalScript(0x35F, null) on this node.
	// Decrease tail.
	static void State_5AD120(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const cache258 = ParamNode(CacheScriptNode, 0x258))
		{
			cache258->_86B4B0(3);
			SetParamWord(cache258, 0x20, 0);
		}
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
			target->TriggerGlobalScript(0x3c4, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { 1 };
			if (node)
				node->TriggerGlobalScript(0x176, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->TriggerGlobalScript(0x183, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(0x2e);
		SetParamWord(node, 0xfc, 0);
		if (node)
			node->TriggerGlobalScript(0x35f, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B8920 (method id 0x35F, thread Handler_5B46B0),
	// 0x5B8920-0x5B895A ret (objdump). Purpose: identical to
	// State_5B8960: Helper_5ACB80, then (no saved callstack)
	// StoreMethodInformation (@0x48CDF0) to Handler_5B6E10.
	// Decrease tail (jmp).
	static void State_5B8920(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_5ACB80(thread);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_5B46B0, -1, &Handler_5B6E10,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[59]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B4690 (method id 0x372, thread Handler_5B3690),
	// 0x5B4690-0x5B469E (tail jmp) (objdump). Purpose: zero
	// the first word of the args block ([esp+8]) -- an
	// out/result word reported back to the caller. Decrease
	// tail (jmp to 0x48CD50 with thread in ecx).
	static void State_5B4690(ScriptThread* thread, void* args)
	{
		if (args)
			*reinterpret_cast<uint32_t*>(args) = 0;
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B2F30 (method id 0x372, thread Handler_5B6E10),
	// 0x5B2F30-0x5B2F8D jmp 0x48CD50 (objdump). Purpose: set
	// thread local slot 3 ([[thread+8]+4][CurrentLocalOffset]
	// + 0xC) = 1; when the parent params[0x88] node's
	// params[0x8] word is 0 and params[0x3C] (float) +
	// args[1] (float) exceeds params[0x38] (float), clear
	// slot 3; store slot 3 into args[0]. Decrease tail.
	// (node+0x40 = parent.)
	static void State_5B2F30(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto paramFloat = [&](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		thread->CurrentLocalSlot(3) = 1;
		Node* const parent = node ? node->m_Parent : nullptr;
		if (ParamWord(ParamNode(parent, 0x88), 0x8) == 0)
		{
			const uint32_t* const argWords = (const uint32_t*)args;
			const uint32_t arg1Bits = argWords ? argWords[1] : 0;
			float arg1;
			std::memcpy(&arg1, &arg1Bits, sizeof(arg1));
			if (paramFloat(node, 0x3c) + arg1 > paramFloat(node, 0x38))
				thread->CurrentLocalSlot(3) = 0;
		}
		if (args)
			*reinterpret_cast<uint32_t*>(args) = (uint32_t)thread->CurrentLocalSlot(3);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B2FA0 (method id 0x373, thread Handler_5B6E10),
	// 0x5B2FA0-0x5B303C jmp 0x48CD50 (objdump). Purpose:
	// accumulate args[0] float into params[0x3C] (clamped at
	// params[0x38]) and fire TriggerGlobalScript(0x496).
	// Bail -> Decrease when args[0] == 0.0f (ucomiss vs
	// [0x9B3490]=0.0f + lahf/test/jnp: equal only), when the
	// parent params[0x88] node's params[0x8] is set, or
	// when the scene (@0x88C570 GetScene) word at +0x5C is
	// 2. Otherwise marker 0xA on this node, params[0x3C] +=
	// args[0] (marker 0xA again + clamp to params[0x38]
	// when over), TriggerGlobalScript(0x496, null) on the
	// Cache264 params[0x10] node. Decrease tail.
	static void State_5B2FA0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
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
		const float argF = args ? *reinterpret_cast<const float*>(args) : 0.0f;
		if (argF == 0.0f)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Entity* const scene = node ? node->GetScene() : nullptr;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (ParamWord(ParamNode(parent, 0x88), 0x8) != 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		const int sceneField = scene ? *(const int*)((const char*)scene + 0x5c) : 0;
		if (sceneField == 2)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(0xa);
		const float result = paramFloat(node, 0x3c) + argF;
		setParamFloat(node, 0x3c, result);
		if (result > paramFloat(node, 0x38))
		{
			if (node)
				node->_86B4B0(0xa);
			setParamFloat(node, 0x3c, paramFloat(node, 0x38));
		}
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
			target->TriggerGlobalScript(0x496, nullptr);
		thread->DecreaseStateMessageCount();
	}
	static void State_5B4020(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B8860 (method id 0x3E9, thread Handler_5B3690),
	// 0x5B8860-0x5B8916 ret (objdump). Purpose: run
	// Helper_5ACB80; when no saved callstack: marker 0x3F
	// on this node, params[0x140] = 4, send -36 {0,0} to
	// the params[0x118] node; when still unsaved send -15
	// (null) to the Cache254 node; when still unsaved set
	// thread local slot 14 = 1 ([[stack]+4][idx] + 0x38)
	// and StoreMethodInformation (@0x48CDF0) to
	// Handler_5B6E10. Decrease tail.
	static void State_5B8860(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_5ACB80(thread);
		if (!thread->HasSavedCallStack())
		{
			if (node)
				node->_86B4B0(0x3f);
			SetParamWord(node, 0x140, 4);
			uint32_t buf[2] = { 0, 0 };
			SendScript(ParamNode(node, 0x118), -36, buf);
			if (!thread->HasSavedCallStack())
			{
				SendScript(ParamNode(CacheScriptNode, 0x254), -15, nullptr);
				if (!thread->HasSavedCallStack())
				{
					thread->CurrentLocalSlot(14) = 1;
					thread->StoreMethodInformation(&Handler_5B3690, -1, &Handler_5B6E10,
					                               node,
					                               (Scriptbaked*)GlobalScriptsArray[59]);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B8960 (method id 0x3E9, thread Handler_5B46B0),
	// 0x5B8960-0x5B899A ret (objdump). Purpose: run
	// Helper_5ACB80; when no saved callstack,
	// StoreMethodInformation (@0x48CDF0) to Handler_5B6E10.
	// Decrease tail (jmp).
	static void State_5B8960(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_5ACB80(thread);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_5B46B0, -1, &Handler_5B6E10,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[59]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Handler_5B6E10. Decrease tail (jmp).
	static void State_5B2EF0(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(1) = 0;
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B2E90 (method id 0x3EC, thread Handler_5B6E10),
	// 0x5B2E90-0x5B2EE4 jmp 0x48CD50 (objdump). Purpose: send
	// -5 (null) to the params[0x118] node (saved bail ->
	// Decrease), then -3 (null) to the params[0x118] node
	// (saved bail); set thread local slot 1
	// ([[thread+8]+4][CurrentLocalOffset] + 4) = 1.
	// Decrease tail.
	static void State_5B2E90(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x118), -5, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x118), -3, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->CurrentLocalSlot(1) = 1;
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B8AB0 (method id 0x414, thread Handler_5B5230),
	// 0x5B8AB0-0x5B8C4F ret (objdump). Purpose: send -3
	// {0, 1.0f, 0} to the parent params[0x9C] node (saved
	// bail -> Decrease). When the params[0x128] node's
	// params[0x28] is 0: params[0x130] node's params[0xB8]
	// == 0 -> send -51 then (unsaved) -52 to the
	// params[0x118] node, Decrease. Else: marker 0xD on
	// the Cache254 params[0x2C] node (its params[0x4C] =
	// 0.0f), marker 0x1F here, marker 0x20 on params[0x118]
	// with params[0xB8] = 0 and its params[0xD0] = 0, send
	// -51 to it (saved bail); its params[0xD0] != 0 ->
	// Store to Handler_5B54A0, Decrease. Else Cache274
	// params[0x04] - params[0xDC] > 0x1E: send -49 to
	// params[0x12C], (unsaved) Store to Handler_5ADF40.
	// Decrease tail throughout.
	static void State_5B8AB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		{
			const float one = 1.0f;
			uint32_t buf[3] = { 0, *reinterpret_cast<const uint32_t*>(&one), 0 };
			SendScript(ParamNode(parent, 0x9c), -3, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(ParamNode(node, 0x128), 0x28) == 0)
		{
			if (ParamWord(ParamNode(node, 0x130), 0xb8) == 0)
			{
				SendScript(ParamNode(node, 0x118), -51, nullptr);
				if (!thread->HasSavedCallStack())
					SendScript(ParamNode(node, 0x118), -52, nullptr);
			}
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			Node* const cache254_2c = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c);
			if (cache254_2c)
				cache254_2c->_86B4B0(0xd);
			SetParamWord(cache254_2c, 0x4c, 0);
		}
		if (node)
			node->_86B4B0(0x1f);
		if (Node* const target118 = ParamNode(node, 0x118))
			target118->_86B4B0(0x20);
		SetParamWord(node, 0xb8, 0);
		SetParamWord(ParamNode(node, 0x118), 0xd0, 0);
		SendScript(ParamNode(node, 0x118), -51, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(ParamNode(node, 0x118), 0xd0) != 0)
		{
			thread->StoreMethodInformation(&Handler_5B5230, -1, &Handler_5B54A0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[59]);
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			const int diff = (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 4) - (int)ParamWord(node, 0xdc);
			if (diff > 0x1e)
			{
				SendScript(ParamNode(node, 0x12c), -49, nullptr);
				if (!thread->HasSavedCallStack())
				{
					thread->StoreMethodInformation(&Handler_5B5230, -1, &Handler_5ADF40,
					                               node,
					                               (Scriptbaked*)GlobalScriptsArray[59]);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}
	// Purpose: marker 0x20 on the params[0x118] node, clear
	// its params[0xD0], send -51 (null) to it; saved bail ->
	// Decrease. When its params[0xD0] is set: send -5 to the
	// params[0x128] node (saved bail), then
	// TriggerGlobalScript(0x61C, null) on this node. Else
	// when Cache274 params[0x04] - params[0xDC] > 0x1E:
	// marker 0xD on the Cache254 params[0x2C] node (its
	// params[0x4C] = 0.0f) and send -49 (null) to the
	// params[0x12C] node. Decrease tail throughout.
	static void State_5AC110(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target118 = ParamNode(node, 0x118))
			target118->_86B4B0(0x20);
		SetParamWord(ParamNode(node, 0x118), 0xd0, 0);
		SendScript(ParamNode(node, 0x118), -51, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(ParamNode(node, 0x118), 0xd0) != 0)
		{
			SendScript(ParamNode(node, 0x128), -5, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (node)
				node->TriggerGlobalScript(0x61c, nullptr);
		}
		else
		{
			const int diff = (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 4) - (int)ParamWord(node, 0xdc);
			if (diff > 0x1e)
			{
				Node* const cache254_2c = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c);
				if (cache254_2c)
					cache254_2c->_86B4B0(0xd);
				SetParamWord(cache254_2c, 0x4c, 0);
				SendScript(ParamNode(node, 0x12c), -49, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5ABF60 (method id 0x414, thread Handler_5AB1A0),
	// 0x5ABF60-0x5ABFAA ret (objdump). Purpose: when the
	// params[0x130] node's params[0x7C] word is 0, send -30
	// (null) to that node (saved bail -> Decrease); then
	// marker 0x28 on this node and params[0xE4] =
	// params[0xE0]. Decrease tail (jmp).
	static void State_5ABF60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const target130 = ParamNode(node, 0x130);
		if (ParamWord(target130, 0x7c) == 0)
		{
			SendScript(target130, -30, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (node)
			node->_86B4B0(0x28);
		SetParamWord(node, 0xe4, ParamWord(node, 0xe0));
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AFF60 (method id 0x414, thread Handler_5AE260),
	// 0x5AFF60-0x5AFFC9 ret (objdump). Purpose: send -3
	// {6, 1.0f, 0} to the parent node's params[0x9C] node
	// (saved bail -> Decrease); then send -49 (null) to
	// the params[0x12C] node. Decrease tail.
	static void State_5AFF60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		const float one = 1.0f;
		uint32_t buf[3] = { 6, *reinterpret_cast<const uint32_t*>(&one), 0 };
		SendScript(ParamNode(parent, 0x9c), -3, buf);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		SendScript(ParamNode(node, 0x12c), -49, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B67A0 (method id 0x414, thread Handler_5B03A0),
	// 0x5B67A0-0x5B6832 jmp 0x48CD50 (objdump). Purpose:
	// unless the Common params[0x84] -> params[0x48] node's
	// params[0x6C] == 0x14 while the parent params[0x14] ==
	// 7 (then Decrease tail only): when the params[0x12C]
	// node's params[0x28] is set, set thread local slot 0
	// = 1, send -49 (null) to the params[0x12C] node (saved
	// bail -> Decrease), StoreMethodInformation
	// (@0x48CDF0) to Handler_5B1060. Decrease tail.
	static void State_5B67A0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		bool skip = false;
		if (ParamWord(parent, 0x14) == 7)
		{
			Node* const common48 = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48);
			if (ParamWord(common48, 0x6c) == 0x14)
				skip = true;
		}
		if (!skip && ParamWord(ParamNode(node, 0x12c), 0x28) != 0)
		{
			thread->CurrentLocalSlot(0) = 1;
			SendScript(ParamNode(node, 0x12c), -49, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			thread->StoreMethodInformation(&Handler_5B03A0, -1, &Handler_5B1060,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[59]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B1BE0 (method id 0x414, thread Handler_5B1060),
	// 0x5B1BE0-0x5B1C21 jmp 0x48CD50 (objdump). Purpose: when
	// the params[0x12C] node's params[0x28] word is nonzero:
	// marker 0x28 on this node, params[0xE4] = params[0xE0],
	// send -49 (null) to the params[0x12C] node. Decrease
	// tail (no saved-callstack bail in this body).
	static void State_5B1BE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(ParamNode(node, 0x12c), 0x28) != 0)
		{
			if (node)
				node->_86B4B0(0x28);
			SetParamWord(node, 0xe4, ParamWord(node, 0xe0));
			SendScript(ParamNode(node, 0x12c), -49, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AB180 (method id 0x415, thread Handler_5B5230),
	// 0x5AB180-0x5AB19B (tail jmp) (objdump). Purpose: send
	// -2 (null args, native @0x869E60) to the params[0x12C]
	// node. Decrease tail (jmp).
	static void State_5AB180(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x12c), -2, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AE150 (method id 0x415, thread Handler_5ADF40),
	// 0x5AE150-0x5AE16B (tail jmp) (objdump). Purpose:
	// identical body to State_5AB180: send -2 (null args,
	// native @0x869E60) to the params[0x12C] node. Decrease
	// tail (jmp).
	static void State_5AE150(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x12c), -2, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AFFD0 (method id 0x415, thread Handler_5AE260),
	// 0x5AFFD0-0x5AFFEB jmp 0x48CD50 (objdump). Purpose:
	// send -2 (null) to the params[0x12C] node. Decrease
	// tail (jmp), no saved-callstack check in native.
	static void State_5AFFD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x12c), -2, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B1040 (method id 0x415, thread Handler_5B03A0),
	// 0x5B1040-0x5B105B jmp 0x48CD50 (objdump). Purpose:
	// send -2 (null) to the params[0x12C] node. Decrease
	// tail (jmp), no saved-callstack check in native.
	static void State_5B1040(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x12c), -2, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B1BC0 (method id 0x415, thread Handler_5B1060),
	// 0x5B1BC0-0x5B1BDB jmp 0x48CD50 (objdump). Purpose:
	// send -2 (null) to the params[0x12C] node. Decrease
	// tail (jmp), no saved-callstack check in native.
	static void State_5B1BC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x12c), -2, nullptr);
		thread->DecreaseStateMessageCount();
	}
	static void State_5B2120(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B2210 (method id 0x422, thread Handler_5B1C30),
	// 0x5B2210-0x5B222B jmp 0x48CD50 (objdump). Purpose:
	// send -88 (null) to the params[0x118] node. Decrease
	// tail (jmp), no saved-callstack check in native.
	static void State_5B2210(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x118), -88, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B2230 (method id 0x423, thread Handler_5B1C30),
	// 0x5B2230-0x5B228F jmp 0x48CD50 (objdump). Purpose: set
	// thread local slot 2 ([[thread+8]+4][CurrentLocalOffset]
	// + 8) = 1; when the params[0x24] node's params[0x48]
	// node's params[0x4E4] word is non-zero, clear slot 2;
	// while slot 2 is set, send -89 (null) to the
	// params[0x118] node. Decrease tail.
	static void State_5B2230(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->CurrentLocalSlot(2) = 1;
		if (ParamWord(node, 0x24) != 0)
		{
			Node* const target48 = ParamNode(ParamNode(node, 0x24), 0x48);
			if (ParamWord(target48, 0x4e4) != 0)
				thread->CurrentLocalSlot(2) = 0;
		}
		if (thread->CurrentLocalSlot(2) != 0)
			SendScript(ParamNode(node, 0x118), -89, nullptr);
		thread->DecreaseStateMessageCount();
	}
	static void State_5B22A0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AE1A0 (method id 0x435, thread Handler_5B5950),
	// 0x5AE1A0-0x5AE1BB jmp 0x48CD50 (objdump). Purpose:
	// send -47 (null) to the params[0x118] node. Decrease
	// tail (jmp), no saved-callstack check in native.
	static void State_5AE1A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x118), -47, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B0220 (method id 0x435, thread Handler_5B0010),
	// 0x5B0220-0x5B0272 jmp 0x48CD50 (objdump). Purpose:
	// marker 0xD on this node, params[0x48] = thread local
	// slot 0 ([[thread+8]+4][CurrentLocalOffset]), marker 5
	// on this node, params[0x28] = thread local slot 1, then
	// send -47 (null) to the params[0x118] node. Decrease tail.
	static void State_5B0220(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xd);
		SetParamWord(node, 0x48, (uint32_t)thread->CurrentLocalSlot(0));
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x28, (uint32_t)thread->CurrentLocalSlot(1));
		SendScript(ParamNode(node, 0x118), -47, nullptr);
		thread->DecreaseStateMessageCount();
	}
	static void State_5B6B50(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B30F0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B70B0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B5820 (method id 0x57E, thread Handler_5ADF40),
	// 0x5B5820-0x5B594A ret (objdump). Purpose: send -86
	// {0} to the params[0x118] node (saved bail ->
	// Decrease); TriggerGlobalScript(0x3E4) on the Cache264
	// params[0x10] node (saved bail); send -10 {5.0f, 0} to
	// the params[0x128] node (saved bail); marker 9 on it
	// and copy its params+0x70..78 to +0x7C..84; marker 2
	// on it and copy its params+0x10..1C to +0x20..2C;
	// StoreMethodInformation (@0x48CDF0) to Handler_5B5230.
	// Decrease tail.
	static void State_5B5820(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf0[1] = { 0 };
		SendScript(ParamNode(node, 0x118), -86, buf0);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
			target->TriggerGlobalScript(0x3e4, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			const float five = 5.0f;
			uint32_t buf[2] = { *reinterpret_cast<const uint32_t*>(&five), 0 };
			SendScript(ParamNode(node, 0x128), -10, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const target128 = ParamNode(node, 0x128);
		if (target128)
			target128->_86B4B0(9);
		SetParamWord(target128, 0x7c, ParamWord(target128, 0x70));
		SetParamWord(target128, 0x80, ParamWord(target128, 0x74));
		SetParamWord(target128, 0x84, ParamWord(target128, 0x78));
		if (target128)
			target128->_86B4B0(2);
		SetParamWord(target128, 0x20, ParamWord(target128, 0x10));
		SetParamWord(target128, 0x24, ParamWord(target128, 0x14));
		SetParamWord(target128, 0x28, ParamWord(target128, 0x18));
		SetParamWord(target128, 0x2c, ParamWord(target128, 0x1c));
		thread->StoreMethodInformation(&Handler_5ADF40, -1, &Handler_5B5230,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AD2A0 (method id 0x57F, thread Handler_5ACE10),
	// 0x5AD2A0-0x5AD2C0 jmp 0x48CD50 (objdump). Purpose:
	// run Helper_5AC6D0(thread, &args[0] word). Decrease
	// tail (jmp).
	static void State_5AD2A0(ScriptThread* thread, void* args)
	{
		uint32_t word = ArgWord(args);
		Helper_5AC6D0(thread, &word);
		thread->DecreaseStateMessageCount();
	}
	// Purpose: identical to State_5AC110 except the entry
	// gate (params[0x80] == 0 -> Decrease tail only) and the
	// timed-out branch, which sends -68 (null) instead of
	// -49 to the params[0x12C] node: marker 0x20 on the
	// params[0x118] node, clear its params[0xD0], send -51
	// to it (saved bail); its params[0xD0] set -> send -5 to
	// params[0x128] (saved bail), TriggerGlobalScript(0x61C)
	// on this node; else Cache274[0x04] - params[0xDC] >
	// 0x1E -> marker 0xD on Cache254 params[0x2C] (its
	// params[0x4C] = 0.0f), send -68 to params[0x12C].
	// Decrease tail throughout.
	static void State_5AC200(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x80) == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (Node* const target118 = ParamNode(node, 0x118))
			target118->_86B4B0(0x20);
		SetParamWord(ParamNode(node, 0x118), 0xd0, 0);
		SendScript(ParamNode(node, 0x118), -51, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(ParamNode(node, 0x118), 0xd0) != 0)
		{
			SendScript(ParamNode(node, 0x128), -5, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (node)
				node->TriggerGlobalScript(0x61c, nullptr);
		}
		else
		{
			const int diff = (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 4) - (int)ParamWord(node, 0xdc);
			if (diff > 0x1e)
			{
				Node* const cache254_2c = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c);
				if (cache254_2c)
					cache254_2c->_86B4B0(0xd);
				SetParamWord(cache254_2c, 0x4c, 0);
				SendScript(ParamNode(node, 0x12c), -68, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AFFF0 (method id 0x58D, thread Handler_5AE260),
	// 0x5AFFF0-0x5B000B jmp 0x48CD50 (objdump). Purpose:
	// send -68 (null) to the params[0x12C] node. Decrease
	// tail (jmp), no saved-callstack check in native.
	static void State_5AFFF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x12c), -68, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B7050 (method id 0x5BB, thread Handler_5B6E10),
	// 0x5B7050-0x5B7076 jmp 0x48CD50 (objdump). Purpose:
	// StoreMethodInformation (@0x48CE10) to Handler_5AE260.
	// Decrease tail (jmp).
	static void State_5B7050(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_5B6E10, 0, &Handler_5AE260,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}
	// Handler_5B0010. Decrease tail.
	static void State_5B5C10(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x128), -5, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->StoreMethodInformation(&Handler_5B5950, -1, &Handler_5B0010,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AC300-0x5AC38B ret (helper called from
	// State_5B53E0 with (thread, &out); REA pseudocode +
	// objdump). Purpose: report whether the params[0x120]
	// node's params[0x8] target is in a ready stance:
	// target word 0 -> *out=0. HasPropertyId(Cache[0xCC]) on
	// target absent -> 0. Poll prop 0 on target: 0 -> 1;
	// nonzero -> re-poll, 0x13 -> 1, else 0.
	static void Helper_5AC300(ScriptThread*, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (out)
			*out = 0;
		if (!out || !node || !node->m_Parameters)
			return;
		Node* const target = ParamNode(ParamNode(node, 0x120), 0x8);
		if (ParamWord(ParamNode(node, 0x120), 0x8) == 0 || !target)
			return;
		int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
		if (target->m_ScriptEntity)
			target->HasPropertyId(ga);
		if (ga[0] == 0)
			return;
		uint32_t poll = 0;
		PollEntityProp_869E80(target, 0, poll);
		if (poll == 0)
		{
			*out = 1;
			return;
		}
		PollEntityProp_869E80(target, 0, poll);
		if (poll == 0x13)
			*out = 1;
	}

	// Native 0x5B53E0 (method id 0x608, thread Handler_5B5230),
	// 0x5B53E0-0x5B5492 ret (objdump). Purpose: when Cache
	// params[0xA8] == 2, gate on Helper_5AC300 (out==0 ->
	// Decrease tail); then params[0x120] node's params[0x8]
	// == 0 -> tail; params[0x12C] node's params[0x28] != 0
	// -> marker(0x1F) on this node, params[0xB8]=0,
	// StoreMethodInformation via 0x48CDF0 (Handler_5B5230,
	// -1, Handler_5ADF40, node, GlobalScriptsArray[59]
	// [0xA3B890]), Decrease. Else marker(0) on the
	// params[0x120] node, its params[0x8]=0, Decrease tail.
	static void State_5B53E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(CacheScriptNode, 0xa8) == 2)
		{
			uint32_t out = 0;
			Helper_5AC300(thread, &out);
			if (out == 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (ParamWord(ParamNode(node, 0x120), 0x8) != 0)
		{
			if (ParamWord(ParamNode(node, 0x12c), 0x28) != 0)
			{
				if (node)
					node->_86B4B0(0x1f);
				SetParamWord(node, 0xb8, 0);
				thread->StoreMethodInformation(&Handler_5B5230, -1, &Handler_5ADF40,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[59]);
			}
			else if (Node* const target120 = ParamNode(node, 0x120))
			{
				target120->_86B4B0(0);
				SetParamWord(target120, 0x8, 0);
			}
		}
		thread->DecreaseStateMessageCount();
	}
	// Purpose: offer fallback to Handler_5B1060. When this
	// node's params[0x120] node's params[0x8] is set and the
	// params[0x12C] node's params[0x28] is set and thread
	// local slot 0 (Handler_5B03A0 truth local) is set,
	// StoreMethodInformation (@0x48CDF0) to Handler_5B1060.
	// Otherwise (params[0x8] set but the 0x28 word or slot 0
	// clear): marker 0 on the params[0x120] node and clear
	// its params[0x8]. Params[0x8] clear -> Decrease tail only.
	static void State_5B6710(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(ParamNode(node, 0x120), 0x8) != 0)
		{
			if (ParamWord(ParamNode(node, 0x12c), 0x28) != 0 && thread->CurrentLocalSlot(0) != 0)
			{
				thread->StoreMethodInformation(&Handler_5B03A0, -1, &Handler_5B1060,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[59]);
			}
			else if (Node* const target120 = ParamNode(node, 0x120))
			{
				target120->_86B4B0(0);
				SetParamWord(target120, 0x8, 0);
			}
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5ABEF0 (method id 0x60B, thread Handler_5AB1A0),
	// 0x5ABEF0-0x5ABF53 ret (objdump). Purpose: fire
	// TriggerGlobalScript(0x498, {0}) on the Cache264 node's
	// params[0x10] node; when no saved callstack,
	// StoreMethodInformation via 0x48CDF0 (Handler_5AB1A0,
	// -1, Handler_5AB1A0, node, GlobalScriptsArray[59]
	// [0xA3B890]). Decrease tail.
	// Native 0x5B6840 (method id 0x19B, thread Handler_5B1C30),
	// 0x5B6840-0x5B68F3 ret (objdump). Purpose: when
	// params[0x24] node word is set, send -4 with buf
	// {8, word20-or-nodeword} to Cache254 params[0x1C] node
	// (word20 = that node's params[0x20] word; saved bail ->
	// Decrease). Then marker(4) on this node, params[0x24]=0,
	// StoreMethodInformation via 0x48CDF0 (Handler_5B1C30,
	// -1, Handler_5B5950, node, GlobalScriptsArray[59]).
	// Decrease tail.
	static void State_5B6840(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x24) != 0)
		{
			Node* const node24 = ParamNode(node, 0x24);
			const uint32_t word20 = ParamWord(node24, 0x20);
			uint32_t buf[2] = { 8, word20 != 0 ? word20 : ParamWord(node, 0x24) };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x24, 0);
		thread->StoreMethodInformation(&Handler_5B1C30, -1, &Handler_5B5950,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}

	// Native 0x5ABEA0 (method id 0x60D, thread Handler_5AB1A0),
	// 0x5ABEA0-0x5ABEE1 (tail jmp) (objdump). Purpose: when
	// the params[0x12C] node's params[0x54] word is 0, fire
	// TriggerGlobalScript(0x497, nullptr) on the Cache264
	// node's params[0x10] node. Decrease tail either way.
	// (No StoreMethodInformation in this body.)
	static void State_5ABEA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(ParamNode(node, 0x12c), 0x54) == 0)
		{
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
				target->TriggerGlobalScript(0x497, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	static void State_5ABEF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { 0 };
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
			target->TriggerGlobalScript(0x498, buf);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_5AB1A0, -1, &Handler_5AB1A0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[59]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AFF10 (method id 0x60B, thread Handler_5AE260),
	// 0x5AFF10-0x5AFF52 ret (objdump). Purpose: clear thread
	// local slot 28 ([[stack]+4][CurrentLocalOffset] + 0x70,
	// Trigger_Activate_Mission State_7E80F0 precedent);
	// fire TriggerGlobalScript(0x498, {0}) on the Cache264
	// node's params[0x10] node. Decrease tail (jmp).
	static void State_5AFF10(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(28) = 0;
		uint32_t buf[1] = { 0 };
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
			target->TriggerGlobalScript(0x498, buf);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B0310 (method id 0x60B, thread Handler_5B0010),
	// 0x5B0310-0x5B0373 ret (objdump). Purpose: fire
	// TriggerGlobalScript(0x498, {0}) on the Cache264 node's
	// params[0x10] node; when no saved callstack, fire
	// TriggerGlobalScript(0x497, null) on the same node.
	// Decrease tail.
	static void State_5B0310(ScriptThread* thread, void*)
	{
		uint32_t buf[1] = { 0 };
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
			target->TriggerGlobalScript(0x498, buf);
		if (!thread->HasSavedCallStack())
		{
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
				target->TriggerGlobalScript(0x497, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AFEF0 (method id 0x60D, thread Handler_5AE260),
	// 0x5AFEF0-0x5AFF07 ret (objdump). Purpose: clear thread
	// local slot 28 ([[stack]+4][CurrentLocalOffset] + 0x70).
	// Decrease tail (jmp).
	static void State_5AFEF0(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(28) = 0;
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B5350 (method id 0x61A, thread Handler_5B5230),
	// 0x5B5350-0x5B5376 jmp 0x48CD50 (objdump). Purpose:
	// StoreMethodInformation (@0x48CDF0) to Handler_5ADF40.
	// Decrease tail (jmp).
	static void State_5B5350(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_5B5230, -1, &Handler_5ADF40,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B50B0 (method id 0x61B, thread Handler_5B4D10),
	// 0x5B50B0-0x5B50D6 jmp 0x48CD50 (objdump). Purpose:
	// StoreMethodInformation via 0x48CDF0 (Handler_5B4D10,
	// -1, Handler_5B4D10, node, GlobalScriptsArray[59]
	// [0xA3B890]; self-store, both handlers 0x5B4D10).
	// Decrease tail (jmp).
	static void State_5B50B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_5B4D10, -1, &Handler_5B4D10,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}
	static void State_5B50E0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B57C0 (method id 0x61C, thread Handler_5ADF40),
	// 0x5B57C0-0x5B5810 jmp 0x48CD50 (objdump). Purpose: fire
	// TriggerGlobalScript(0x3E4, null) on the Cache264
	// params[0x10] node (saved bail -> Decrease);
	// StoreMethodInformation (@0x48CDF0) to Handler_5B54A0.
	// Decrease tail.
	static void State_5B57C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
			target->TriggerGlobalScript(0x3e4, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->StoreMethodInformation(&Handler_5ADF40, -1, &Handler_5B54A0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B7080 (method id 0x620, thread Handler_5B6E10),
	// 0x5B7080-0x5B70A6 jmp 0x48CD50 (objdump). Purpose:
	// StoreMethodInformation (@0x48CDF0) to Handler_5B3690.
	// Decrease tail (jmp).
	static void State_5B7080(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_5B6E10, -1, &Handler_5B3690,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B01C0 (method id 0x625, thread Handler_5B0010),
	// 0x5B01C0-0x5B021B jmp 0x48CD50 (objdump). Purpose:
	// marker 0xD on this node, params[0x48] = thread local
	// slot 0 ([[thread+8]+4][CurrentLocalOffset]), marker 5
	// on this node, params[0x28] = thread local slot 1, then
	// send -7 (null) to the Cache254 node. Decrease tail.
	static void State_5B01C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xd);
		SetParamWord(node, 0x48, (uint32_t)thread->CurrentLocalSlot(0));
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x28, (uint32_t)thread->CurrentLocalSlot(1));
		SendScript(ParamNode(CacheScriptNode, 0x254), -7, nullptr);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B2040 (method id 0x625, thread Handler_5B1C30),
	// 0x5B2040-0x5B2056 (tail jmp) (objdump). Purpose: clear
	// thread local slot 0 (Handler_5B1C30's INTEGER local,
	// native byte offset 0). Decrease tail (jmp).
	static void State_5B2040(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 0;
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AD240 (method id 0x628, thread Handler_5ACE10),
	// 0x5AD240-0x5AD256 (tail jmp) (objdump). Purpose: set
	// thread local slot 0 (Handler_5ACE10's INTEGER local,
	// native byte offset 0 from the locals base) to 2.
	// Decrease tail (jmp).
	static void State_5AD240(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 2;
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AD260 (method id 0x629, thread Handler_5ACE10),
	// 0x5AD260-0x5AD276 (tail jmp) (objdump). Purpose:
	// identical body to State_5AD240: set thread local
	// slot 0 to 2. Decrease tail (jmp).
	static void State_5AD260(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 2;
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AD280 (method id 0x62A, thread Handler_5ACE10),
	// 0x5AD280-0x5AD296 (tail jmp) (objdump). Purpose:
	// identical body to State_5AD240: set thread local
	// slot 0 to 2. Decrease tail (jmp).
	static void State_5AD280(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 2;
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B8A80 (method id 0x62B, thread Handler_5AB130),
	// 0x5B8A80-0x5B8AA6 jmp 0x48CD50 (objdump). Purpose:
	// StoreMethodInformation (@0x48CDF0) to Handler_5B5230.
	// Decrease tail (jmp).
	static void State_5B8A80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_5AB130, -1, &Handler_5B5230,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B5380 (method id 0x62C, thread Handler_5B5230),
	// 0x5B5380-0x5B53D1 jmp 0x48CD50 (objdump). Purpose: when
	// the params[0x12C] node's params[0x28] word is non-zero:
	// marker 0x1F on this node, params[0xB8] = 2, and
	// StoreMethodInformation (@0x48CDF0) to Handler_5ADF40.
	// Decrease tail either way (no saved-callstack gate).
	static void State_5B5380(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(ParamNode(node, 0x12c), 0x28) != 0)
		{
			if (node)
				node->_86B4B0(0x1f);
			SetParamWord(node, 0xb8, 2);
			thread->StoreMethodInformation(&Handler_5B5230, -1, &Handler_5ADF40,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[59]);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B5700 (method id 0x62D, thread Handler_5B54A0),
	// 0x5B5700-0x5B5742 jmp 0x48CD50 (objdump). Purpose:
	// send -21 (null) to the params[0x120] node (saved bail
	// -> Decrease); then StoreMethodInformation (@0x48CDF0)
	// to Handler_5B5230. Decrease tail.
	static void State_5B5700(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x120), -21, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->StoreMethodInformation(&Handler_5B54A0, -1, &Handler_5B5230,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AE170 (method id 0x62E, thread Handler_5ADF40),
	// 0x5AE170-0x5AE199 jmp 0x48CD50 (objdump). Purpose:
	// when the params[0x130] node's params[0x7C] word is 0,
	// fire TriggerGlobalScript(0x27B, null) on this node
	// (ECX = CurrentScriptNode [0xA3B75C], untouched through
	// the test). Decrease tail (jmp).
	static void State_5AE170(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(ParamNode(node, 0x130), 0x7c) == 0)
		{
			if (node)
				node->TriggerGlobalScript(0x27b, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B5AE0 (method id 0x62F, thread Handler_5B5950),
	// 0x5B5AE0-0x5B5B06 ret (objdump). Purpose:
	// StoreMethodInformation (@0x48CDF0) to Handler_5AE260.
	// Decrease tail (jmp).
	static void State_5B5AE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_5B5950, -1, &Handler_5AE260,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B5BE0 (method id 0x630, thread Handler_5B5950),
	// 0x5B5BE0-0x5B5C06 jmp 0x48CD50 (objdump). Purpose:
	// StoreMethodInformation (@0x48CE10) to Handler_5AB130.
	// Decrease tail (jmp).
	static void State_5B5BE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_5B5950, 0, &Handler_5AB130,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}
	static void State_5AF1A0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B5C60(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AF7F0 (method id 0x633, thread Handler_5AE260),
	// 0x5AF7F0-0x5AF8BF ret (objdump). Purpose: send -18
	// {thread locals 0-3 words} to the params[0x128] node;
	// when no saved callstack, copy that node's orient
	// (@0x483680) into its params+0x20 block (marker 2 on
	// it first). Decrease tail.
	static void State_5AF7F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[4] = {
			(uint32_t)thread->CurrentLocalSlot(0),
			(uint32_t)thread->CurrentLocalSlot(1),
			(uint32_t)thread->CurrentLocalSlot(2),
			(uint32_t)thread->CurrentLocalSlot(3),
		};
		Node* const target128 = ParamNode(node, 0x128);
		SendScript(target128, -18, buf);
		if (!thread->HasSavedCallStack() && target128)
		{
			Orientation orient{};
			target128->GetOrient(orient);
			float comps[4];
			std::memcpy(comps, &orient, sizeof(comps));
			target128->_86B4B0(2);
			SetParamWord(target128, 0x20, *reinterpret_cast<const uint32_t*>(&comps[0]));
			SetParamWord(target128, 0x24, *reinterpret_cast<const uint32_t*>(&comps[1]));
			SetParamWord(target128, 0x28, *reinterpret_cast<const uint32_t*>(&comps[2]));
			SetParamWord(target128, 0x2c, *reinterpret_cast<const uint32_t*>(&comps[3]));
		}
		thread->DecreaseStateMessageCount();
	}
	static void State_5AF8C0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B02F0 (method id 0x635, thread Handler_5B0010),
	// 0x5B02F0-0x5B0307 ret (objdump). Purpose: clear thread
	// local slot 2 ([[stack]+4][CurrentLocalOffset] + 8,
	// Trigger_Activate_Mission State_7E80F0 precedent).
	// Decrease tail (jmp).
	static void State_5B02F0(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(2) = 0;
		thread->DecreaseStateMessageCount();
	}
	// Handler_5B0010. Decrease tail (jmp).
	static void State_5B0380(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(3) = 0;
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B1B90 (method id 0x636, thread Handler_5B1060),
	// 0x5B1B90-0x5B1BB2 jmp 0x48CD50 (objdump). Purpose:
	// marker 0x28 on this node; params[0xE4] = params[0xE0].
	// Decrease tail (jmp).
	static void State_5B1B90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x28);
		SetParamWord(node, 0xe4, ParamWord(node, 0xe0));
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B2060 (method id 0x637, thread Handler_5B1C30),
	// 0x5B2060-0x5B2077 (tail jmp) (objdump). Purpose: set
	// thread local slot 1 (Handler_5B1C30's TRUTH local,
	// native byte offset 4) to 1. Decrease tail (jmp).
	static void State_5B2060(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(1) = 1;
		thread->DecreaseStateMessageCount();
	}
	// Handler_5B27F0. Decrease tail (jmp).
	static void State_5B2DE0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x24);
		SetParamWord(node, 0xcc, ArgWord(args));
		thread->StoreMethodInformation(&Handler_5B2DB0, -1, &Handler_5B27F0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B2E30 (method id 0x639, thread Handler_5B2DB0),
	// 0x5B2E30-0x5B2E56 jmp 0x48CD50 (objdump). Purpose:
	// StoreMethodInformation via 0x48CE10 (Handler_5B2DB0,
	// -1, Handler_5AC8D0, node, GlobalScriptsArray[59]
	// [0xA3B890]). Decrease tail (jmp).
	static void State_5B2E30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_5B2DB0, 0, &Handler_5AC8D0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B2E60 (method id 0x63A, thread Handler_5B2DB0),
	// 0x5B2E60-0x5B2E80 jmp 0x48CD50 (objdump). Purpose:
	// marker 0x23 on this node; params[0xC8] = 1. Decrease
	// tail (jmp).
	static void State_5B2E60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x23);
		SetParamWord(node, 0xc8, 1);
		thread->DecreaseStateMessageCount();
	}
	// Handler_5B2DB0. Decrease tail (no saved-callstack gate).
	static void State_5B6FF0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x20);
		SetParamWord(node, 0xbc, ArgWord(args));
		if (node)
			node->_86B4B0(0x1f);
		SetParamWord(node, 0xb8, 1);
		thread->StoreMethodInformation(&Handler_5B6E10, 0, &Handler_5B2DB0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5B3050 (method id 0x63C, thread Handler_5B6E10),
	// 0x5B3050-0x5B30EA jmp 0x48CD50 (objdump). Purpose:
	// marker 0xA on this node; params[0x3C] float -=
	// args[0] float (clamped at 0 with a second marker 0xA
	// when the result goes negative); when Cache274
	// params[0x04] - params[0x13C] > 0x32: marker 0x3E on
	// this node, params[0x13C] = Cache274 params[0x04] word,
	// TriggerGlobalScript(0x496, null) on the Cache264
	// params[0x10] node. Decrease tail.
	static void State_5B3050(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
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
		const float argF = args ? *reinterpret_cast<const float*>(args) : 0.0f;
		if (node)
			node->_86B4B0(0xa);
		const float result = paramFloat(node, 0x3c) - argF;
		setParamFloat(node, 0x3c, result);
		if (result < 0.0f)
		{
			if (node)
				node->_86B4B0(0xa);
			setParamFloat(node, 0x3c, 0.0f);
		}
		{
			const int diff = (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 4) - (int)ParamWord(node, 0x13c);
			if (diff > 0x32)
			{
				if (node)
					node->_86B4B0(0x3e);
				SetParamWord(node, 0x13c, ParamWord(ParamNode(CacheScriptNode, 0x274), 4));
				if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
					target->TriggerGlobalScript(0x496, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_player_ai", "Node", false, true);
		
		inst->AddMember(0x373, nullptr, 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x619, nullptr, 0);
		inst->AddMember(0x618, nullptr, 0);
		inst->AddMember(0x610, nullptr, 0);
		inst->AddMember(0x151d, nullptr, 0);
		inst->AddMember(0x1582, nullptr, 0);
		inst->AddMember(0x1583, (char*)"75.000000", 0);
		inst->AddMember(0xa2b, (char*)"0.000000", 0);
		inst->AddMember(0x107b, (char*)"1000.000000", 0);
		inst->AddMember(0x107a, (char*)"0.000000", 0);
		inst->AddMember(0x15e5, nullptr, 0);
		inst->AddMember(0x15e6, nullptr, 0);
		inst->AddMember(0x151c, nullptr, 0);
		inst->AddMember(0x1442, nullptr, 0);
		inst->AddMember(0xdec, nullptr, 0);
		inst->AddMember(0x675, (char*)"true", 0);
		inst->AddMember(0x15e7, (char*)"true", 0);
		inst->AddMember(0xd3f, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x15e8, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0xd52, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x15e9, (char*)"false", 0);
		inst->AddMember(0x64a, nullptr, 0);
		inst->AddMember(0x64b, nullptr, 0);
		inst->AddMember(0x64c, nullptr, 0);
		inst->AddMember(0x64d, nullptr, 0);
		inst->AddMember(0x64e, nullptr, 0);
		inst->AddMember(0x64f, nullptr, 0);
		inst->AddMember(0x650, nullptr, 0);
		inst->AddMember(0x285, (char*)"20", 0);
		inst->AddMember(0x1443, (char*)"0", 0);
		inst->AddMember(0x15ea, nullptr, 0);
		inst->AddMember(0xca5, nullptr, 0);
		inst->AddMember(0x15eb, nullptr, 0);
		inst->AddMember(0x15ec, nullptr, 0);
		inst->AddMember(0x15ed, (char*)"false", 0);
		inst->AddMember(0x15a5, nullptr, 0);
		inst->AddMember(0x15ee, nullptr, 0);
		inst->AddMember(0x15ef, (char*)"0", 0);
		inst->AddMember(0x15f0, nullptr, 0);
		inst->AddMember(0x15f1, nullptr, 0);
		inst->AddMember(0x2a4, (char*)"1.000000", 0);
		inst->AddMember(0x2a6, (char*)"1", 0);
		inst->AddMember(0x2a7, (char*)"0", 0);
		inst->AddMember(0x1519, (char*)"1", 0);
		inst->AddMember(0x15f2, (char*)"false", 0);
		inst->AddMember(0x83c, (char*)"false", 0);
		inst->AddMember(0x1293, (char*)"false", 0);
		inst->AddMember(0x145b, (char*)"true", 0);
		inst->AddMember(0xa7b, nullptr, 0);
		inst->AddMember(0x15e2, nullptr, 0);
		inst->AddMember(0x15e3, nullptr, 0);
		inst->AddMember(0x7a8, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0x690, nullptr, 0);
		inst->AddMember(0x15f3, nullptr, 0);
		inst->AddMember(0x15f4, nullptr, 0);
		inst->AddMember(0x1557, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		inst->AddMember(0x1533, nullptr, 0);
		inst->AddMember(0x1540, nullptr, 0);
		inst->AddMember(0x15f5, nullptr, 0);
		inst->AddMember(0x15f6, nullptr, 0);
		inst->AddMember(0xa7a, nullptr, 0);
		inst->AddMember(0x154e, (char*)"0.000000", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		//  field_60 = Handler_5ACE10 (native ctor store).
		inst->SetField60(&Handler_5ACE10);

		//  Method registration extracted from native ctor
		//  (92 methods; park handlers + stub states above).
		inst->AddMethod(0x11E, &Handler_5AB0E0, &State_5B8C50);
		inst->AddMethod(0x11F, &Handler_5B89A0, &State_5B8A50);
		inst->AddMethod(0x13B, &Handler_5ACE10, &State_5B4CD0);
		inst->AddMethod(0x13C, &Handler_5ACE10, &State_5ACE90);
		inst->AddMethod(0x13D, &Handler_5ACE10, &State_5AD100);
		inst->AddMethod(0x176, &Handler_5B1C30, &State_5B6900);
		inst->AddMethod(0x183, &Handler_5B0010, &State_5B6670);
		inst->AddMethod(0x18E, &Handler_5B5950, &State_5B5B10);
		inst->AddMethod(0x19A, &Handler_5B6E10, &State_5B2F10);
		inst->AddMethod(0x19B, &Handler_5B1C30, &State_5B6840);
		inst->AddMethod(0x1D6, &Handler_5ACE10, &State_5AD1E0);
		inst->AddMethod(0x1D7, &Handler_5ACE10, &State_5AD070);
		inst->AddMethod(0x21E, &Handler_5B6E10, &State_5B34F0);
		inst->AddMethod(0x250, &Handler_5B5950, &State_5AE1C0);
		inst->AddMethod(0x250, &Handler_5B0010, &State_5B0280);
		inst->AddMethod(0x250, &Handler_5B3690, &State_5B8820);
		inst->AddMethod(0x253, &Handler_5B5950, &State_5AE220);
		inst->AddMethod(0x253, &Handler_5B1C30, &State_5B2080);
		inst->AddMethod(0x27B, &Handler_5ADF40, &State_5B5750);
		inst->AddMethod(0x27B, &Handler_5B1060, &State_5B1B40);
		inst->AddMethod(0x2BE, &Handler_5ACE10, &State_5AD120);
		inst->AddMethod(0x35F, &Handler_5B46B0, &State_5B8920);
		inst->AddMethod(0x372, &Handler_5B3690, &State_5B4690);
		inst->AddMethod(0x372, &Handler_5B6E10, &State_5B2F30);
		inst->AddMethod(0x373, &Handler_5B6E10, &State_5B2FA0);
		inst->AddMethod(0x3E8, &Handler_5B3690, &State_5B4020);
		inst->AddMethod(0x3E9, &Handler_5B3690, &State_5B8860);
		inst->AddMethod(0x3E9, &Handler_5B46B0, &State_5B8960);
		inst->AddMethod(0x3EB, &Handler_5B6E10, &State_5B2EF0);
		inst->AddMethod(0x3EC, &Handler_5B6E10, &State_5B2E90);
		inst->AddMethod(0x414, &Handler_5B5230, &State_5B8AB0);
		inst->AddMethod(0x414, &Handler_5ABFB0, &State_5AC110);
		inst->AddMethod(0x414, &Handler_5AB1A0, &State_5ABF60);
		inst->AddMethod(0x414, &Handler_5AE260, &State_5AFF60);
		inst->AddMethod(0x414, &Handler_5B03A0, &State_5B67A0);
		inst->AddMethod(0x414, &Handler_5B1060, &State_5B1BE0);
		inst->AddMethod(0x415, &Handler_5B5230, &State_5AB180);
		inst->AddMethod(0x415, &Handler_5ADF40, &State_5AE150);
		inst->AddMethod(0x415, &Handler_5AE260, &State_5AFFD0);
		inst->AddMethod(0x415, &Handler_5B03A0, &State_5B1040);
		inst->AddMethod(0x415, &Handler_5B1060, &State_5B1BC0);
		inst->AddMethod(0x421, &Handler_5B1C30, &State_5B2120);
		inst->AddMethod(0x422, &Handler_5B1C30, &State_5B2210);
		inst->AddMethod(0x423, &Handler_5B1C30, &State_5B2230);
		inst->AddMethod(0x425, &Handler_5B1C30, &State_5B22A0);
		inst->AddMethod(0x435, &Handler_5B5950, &State_5AE1A0);
		inst->AddMethod(0x435, &Handler_5B0010, &State_5B0220);
		inst->AddMethod(0x51C, &Handler_5B2DB0, &State_5B6B50);
		inst->AddMethod(0x524, &Handler_5B6E10, &State_5B30F0);
		inst->AddMethod(0x534, &Handler_5B6E10, &State_5B70B0);
		inst->AddMethod(0x57E, &Handler_5ADF40, &State_5B5820);
		inst->AddMethod(0x57F, &Handler_5ACE10, &State_5AD2A0);
		inst->AddMethod(0x58D, &Handler_5ABFB0, &State_5AC200);
		inst->AddMethod(0x58D, &Handler_5AE260, &State_5AFFF0);
		inst->AddMethod(0x5BB, &Handler_5B6E10, &State_5B7050);
		inst->AddMethod(0x600, &Handler_5B5950, &State_5B5C10);
		inst->AddMethod(0x608, &Handler_5B5230, &State_5B53E0);
		inst->AddMethod(0x608, &Handler_5B03A0, &State_5B6710);
		inst->AddMethod(0x60B, &Handler_5AB1A0, &State_5ABEF0);
		inst->AddMethod(0x60B, &Handler_5AE260, &State_5AFF10);
		inst->AddMethod(0x60B, &Handler_5B0010, &State_5B0310);
		inst->AddMethod(0x60D, &Handler_5AB1A0, &State_5ABEA0);
		inst->AddMethod(0x60D, &Handler_5AE260, &State_5AFEF0);
		inst->AddMethod(0x61A, &Handler_5B5230, &State_5B5350);
		inst->AddMethod(0x61B, &Handler_5B4D10, &State_5B50B0);
		inst->AddMethod(0x61B, &Handler_5AD2D0, &State_5B50E0);
		inst->AddMethod(0x61C, &Handler_5ADF40, &State_5B57C0);
		inst->AddMethod(0x620, &Handler_5B6E10, &State_5B7080);
		inst->AddMethod(0x625, &Handler_5B0010, &State_5B01C0);
		inst->AddMethod(0x625, &Handler_5B1C30, &State_5B2040);
		inst->AddMethod(0x628, &Handler_5ACE10, &State_5AD240);
		inst->AddMethod(0x629, &Handler_5ACE10, &State_5AD260);
		inst->AddMethod(0x62A, &Handler_5ACE10, &State_5AD280);
		inst->AddMethod(0x62B, &Handler_5AB130, &State_5B8A80);
		inst->AddMethod(0x62C, &Handler_5B5230, &State_5B5380);
		inst->AddMethod(0x62D, &Handler_5B54A0, &State_5B5700);
		inst->AddMethod(0x62E, &Handler_5ADF40, &State_5AE170);
		inst->AddMethod(0x62F, &Handler_5B5950, &State_5B5AE0);
		inst->AddMethod(0x630, &Handler_5B5950, &State_5B5BE0);
		inst->AddMethod(0x631, &Handler_5AE260, &State_5AF1A0);
		inst->AddMethod(0x632, &Handler_5AE260, &State_5B5C60);
		inst->AddMethod(0x633, &Handler_5AE260, &State_5AF7F0);
		inst->AddMethod(0x634, &Handler_5AE260, &State_5AF8C0);
		inst->AddMethod(0x635, &Handler_5B0010, &State_5B02F0);
		inst->AddMethod(0x636, &Handler_5B0010, &State_5B0380);
		inst->AddMethod(0x636, &Handler_5B1060, &State_5B1B90);
		inst->AddMethod(0x637, &Handler_5B1C30, &State_5B2060);
		inst->AddMethod(0x638, &Handler_5B2DB0, &State_5B2DE0);
		inst->AddMethod(0x639, &Handler_5B2DB0, &State_5B2E30);
		inst->AddMethod(0x63A, &Handler_5B2DB0, &State_5B2E60);
		inst->AddMethod(0x63B, &Handler_5B6E10, &State_5B6FF0);
		inst->AddMethod(0x63C, &Handler_5B6E10, &State_5B3050);

		//  Local registration (76 locals in native order).
		inst->AddLocal(&Handler_5ACE10, tINTEGER);
		inst->AddLocal(&Handler_5AB0E0, nullptr);
		inst->AddLocal(&Handler_5B89A0, nullptr);
		inst->AddLocal(&Handler_5AB130, nullptr);
		inst->AddLocal(&Handler_5B4D10, nullptr);
		inst->AddLocal(&Handler_5AD2D0, tTRUTH);
		inst->AddLocal(&Handler_5B5230, nullptr);
		inst->AddLocal(&Handler_5B54A0, nullptr);
		inst->AddLocal(&Handler_5AB1A0, nullptr);
		inst->AddLocal(&Handler_5ABFB0, nullptr);
		inst->AddLocal(&Handler_5ADF40, tINTEGER);
		inst->AddLocal(&Handler_5B5950, tTRUTH);
		inst->AddLocal(&Handler_5AE260, tQUATERNION);
		inst->AddLocal(&Handler_5AE260, tTRUTH);
		inst->AddLocal(&Handler_5AE260, tTRUTH);
		inst->AddLocal(&Handler_5AE260, tTRUTH);
		inst->AddLocal(&Handler_5AE260, tQUATERNION);
		inst->AddLocal(&Handler_5AE260, tQUATERNION);
		inst->AddLocal(&Handler_5AE260, tNUMBER);
		inst->AddLocal(&Handler_5AE260, tVECTOR);
		inst->AddLocal(&Handler_5AE260, tVECTOR);
		inst->AddLocal(&Handler_5AE260, tVECTOR);
		inst->AddLocal(&Handler_5AE260, tVECTOR);
		inst->AddLocal(&Handler_5AE260, tINTEGER);
		inst->AddLocal(&Handler_5AE260, tQUATERNION);
		inst->AddLocal(&Handler_5B0010, tNUMBER);
		inst->AddLocal(&Handler_5B0010, tNUMBER);
		inst->AddLocal(&Handler_5B0010, tINTEGER);
		inst->AddLocal(&Handler_5B0010, tINTEGER);
		inst->AddLocal(&Handler_5B03A0, tTRUTH);
		inst->AddLocal(&Handler_5B03A0, tEntity);
		inst->AddLocal(&Handler_5B03A0, tVECTOR);
		inst->AddLocal(&Handler_5B1060, tEntity);
		inst->AddLocal(&Handler_5B1060, tVECTOR);
		inst->AddLocal(&Handler_5B1C30, tINTEGER);
		inst->AddLocal(&Handler_5B1C30, tTRUTH);
		inst->AddLocal(&Handler_5B1C30, tTRUTH);
		inst->AddLocal(&Handler_5B1C30, tTRUTH);
		inst->AddLocal(&Handler_5B1C30, tEntity);
		inst->AddLocal(&Handler_5B1C30, tINTEGER);
		inst->AddLocal(&Handler_5AC8D0, nullptr);
		inst->AddLocal(&Handler_5B27F0, tNUMBER);
		inst->AddLocal(&Handler_5B2DB0, tVECTOR);
		inst->AddLocal(&Handler_5B6E10, tTRUTH);
		inst->AddLocal(&Handler_5B6E10, tTRUTH);
		inst->AddLocal(&Handler_5B6E10, tINTEGER);
		inst->AddLocal(&Handler_5B6E10, tTRUTH);
		inst->AddLocal(&Handler_5B6E10, tEntity);
		inst->AddLocal(&Handler_5B6E10, tINTEGER);
		inst->AddLocal(&Handler_5B6E10, tEntity);
		inst->AddLocal(&Handler_5B6E10, tINTEGER);
		inst->AddLocal(&Handler_5B6E10, tNUMBER);
		inst->AddLocal(&Handler_5B6E10, tINTEGER);
		inst->AddLocal(&Handler_5B6E10, tTRUTH);
		inst->AddLocal(&Handler_5B6E10, tTRUTH);
		inst->AddLocal(&Handler_5B6E10, tNUMBER);
		inst->AddLocal(&Handler_5B6E10, tVECTOR);
		inst->AddLocal(&Handler_5B6E10, tINTEGER);
		inst->AddLocal(&Handler_5B6E10, tINTEGER);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B3690, tTRUTH);
		inst->AddLocal(&Handler_5B3690, tTRUTH);
		inst->AddLocal(&Handler_5B3690, tTRUTH);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B3690, tINTEGER);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B3690, tQUATERNION);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B3690, tTRUTH);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B46B0, nullptr);
		//  TODO: port 23 thread-handler bodies and 92 paired
		//  states (native addresses in the Handler_/State_ names
		//  above; AdjustStackSize values are the native state-0
		//  pushes where recorded in the comments). Registration
		//  landed first (character_root precedent): dispatch and
		//  thread lifetime now match native; bodies are the
		//  remaining work (all plaintext-portable per census).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_player_ai::Create();