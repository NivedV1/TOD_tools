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
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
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
		//  Purpose: raw list(entity) element word of a Cache
		//  parameter. Native reads the three-level list chain
		//  [[word+4]+4] + elemSize*index*4, but the port's
		//  list(entity) DataType stores a std::vector<char>*
		//  directly (ListType::ReturnNew; traffic_vehicle_placeholder
		//  ListStorageElemWord precedent). Decode with the port
		//  representation and bounds-check the index; zero on a
		//  missing/short list instead of chasing a node pointer
		//  as a list (observed SIGSEGV at Scene::Start).
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		auto listElemWord = [&](const uint32_t listWord, const int index) -> uint32_t {
			if (!listWord || !listType || index < 0)
				return 0;
			const int stride = *(const int*)((const char*)listType + 0x24);
			if (stride <= 0)
				return 0;
			auto* list = reinterpret_cast<const std::vector<char>*>((uintptr_t)listWord);
			if (listWord < 0x1000000 || (((size_t)index + 1) * (size_t)stride * 4) > list->size())
				return 0;
			return *(const uint32_t*)(list->data() + (size_t)index * (size_t)stride * 4);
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

	//  character_player_ai batch 6 state bodies (subagent port; main file not
	//  edited). Reference: TOD-GOG.exe (ImageBase 0x400000), objdump extents to
	//  next known State_/Handler_ address + REA pseudocode (file-offset =
	//  VA - 0x400000). Helpers first, then states in prompt order. All bodies
	//  end with the native Decrease tail (@0x48CD50) unless noted.

	//  Purpose: VM pair helper @0x629490 (native pushes (thread, &pair);
	//  thread unused by the body): pair[0] = pair[1] (a node word), cleared
	//  to 0 when that node is tagged for unload
	//  (Node::GetIsTaggedForUnload @88D490); pair[1] untouched.
	//  Body mirrors the character_Normal_Move_ctrl Helper_629490 copy.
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

	//  Purpose: recursive layer-flag helper @0x62F020 (native (thread, &slot),
	//  slot[0] = node word): walk the node's child list (m_FirstChild @+0x44,
	//  m_NextSibling @+0x34), resetting CurrentScriptNode to the entry node
	//  before each recursive call and bailing when the thread gains a saved
	//  callstack; finally clear bits 24/25 (mask 0xF3FFFFFF) of the +0x34
	//  thread-flags word reached via node->m_ScriptData (+0x20) ->
	//  m_ScriptThread (+4) on the original node.
	static void Helper_62F020(ScriptThread* thread, int* slot)
	{
	if (!thread || !slot)
		return;
	Node* const savedNode = ScriptThread::CurrentScriptNode;
	Node* const node = (Node*)(uintptr_t)(uint32_t)*slot;
	Node* child = node ? node->m_FirstChild : nullptr;
	while (child)
	{
		ScriptThread::CurrentScriptNode = savedNode;
		int childSlot = (int)(uintptr_t)child;
		Helper_62F020(thread, &childSlot);
		if (thread->HasSavedCallStack())
			return;
		child = child->m_NextSibling;
	}
	if (node && node->m_ScriptData && node->m_ScriptData->m_ScriptThread)
	{
		uint32_t* const flagWord = (uint32_t*)((char*)node->m_ScriptData->m_ScriptThread + 0x34);
		*flagWord &= 0xf3ffffff;
	}
	}

	//  Purpose: matrix-to-quaternion conversion (@0x46BB10, trace/diagonal
	//  branch selection; copied from character_Normal_Move_ctrl
	//  Helper_46BB10). Input is a 4x4 row-major matrix (16 floats),
	//  output the quaternion (x,y,z,w) written to out4.
	static void Helper_46BB10(const float* m, float* out4)
	{
	const float trace = m[0] + m[5] + m[10];
	if (trace > 0.0f)
	{
		const float s = sqrtf(trace + 1.0f) * 2.0f;
		out4[3] = 0.25f * s;
		out4[0] = (m[9] - m[6]) / s;
		out4[1] = (m[2] - m[8]) / s;
		out4[2] = (m[7] - m[1]) / s;
	}
	else if (m[0] > m[5] && m[0] > m[10])
	{
		const float s = sqrtf(1.0f + m[0] - m[5] - m[10]) * 2.0f;
		out4[3] = (m[9] - m[6]) / s;
		out4[0] = 0.25f * s;
		out4[1] = (m[1] + m[4]) / s;
		out4[2] = (m[2] + m[8]) / s;
	}
	else if (m[5] > m[10])
	{
		const float s = sqrtf(1.0f + m[5] - m[0] - m[10]) * 2.0f;
		out4[3] = (m[2] - m[8]) / s;
		out4[0] = (m[1] + m[4]) / s;
		out4[1] = 0.25f * s;
		out4[2] = (m[6] + m[9]) / s;
	}
	else
	{
		const float s = sqrtf(1.0f + m[10] - m[0] - m[5]) * 2.0f;
		out4[3] = (m[7] - m[1]) / s;
		out4[0] = (m[2] + m[8]) / s;
		out4[1] = (m[6] + m[9]) / s;
		out4[2] = 0.25f * s;
	}
	}

	//  Purpose: float arcsine (@0x465C90: flds arg; call CRT asin
	//  @952D50; ret). libm asinf substituted for the native CRT leaf
	//  (Helper_46C070 precedent).
	static float Helper_465C90(float x)
	{
	return asinf(x);
	}

	//  GFXEffect vignette texture getter/setter on the Cache29C node
	//  (asm shims to the repo GFXEffect methods, mangled names from
	//  GFXEffect.cpp.o; GFXEffect.h is not included in this TU;
	//  master_control_realtime_input_ctrl precedent). Native passes the
	//  Cache29C node pointer as GFXEffect this.
	const char* GetVignetteTexture_8E2C30()
		asm("_ZNK9GFXEffect18GetVignetteTextureEv");
	void SetVignetteTexture_8E3070(const char* texturepath)
		asm("_ZN9GFXEffect18SetVignetteTextureEPKc");

	//  Purpose: script-local helper @0x5AC390 (native (thread, 0), called
	//  from State_5B70B0 with CurrentScriptNode restored to this node):
	//  stamina-style ratio driver. ratio = params[0x20] / params[0x1C] on
	//  this node, clamped to [0,1]; send -8 {ratio bits} to the parent
	//  params[0x8C] node; when ratio >= 0.66 and the send buffer word comes
	//  back 0: when ratio >= 0.8 send -2 {5, 0.3f, 0.15f} to the Cache254
	//  params[0x64] node (bail on saved callstack); poll prop 0x46 on the
	//  Cache29C params[0xD4] node and journal it back (@0x86BB80); run the
	//  tSTRING PerformOperation(2) != "" gate with buffer operands
	//  {result, prop-0x46 word, @0x8E2C30 vignette texture word}
	//  (master_control_realtime_input_ctrl State_759DC0 precedent) and,
	//  when it passes, re-poll prop 0x46, journal it, then call the
	//  @0x8E3070 vignette-texture setter on the Cache29C node. Then send
	//  -10 {0.7f,0,0}, -9 {0.1f, prop+0.1, prop*0.4+0.1, -1.0f},
	//  -14 {2.0f} and -15 {prop*0.6f} to the Cache29C node (each followed
	//  by a saved-callstack bail); when the Cache29C params[0x18] float is
	//  below prop, send -21 {0.1f, prop+0.1, prop, -1.0f} to it (bail on
	//  saved); finally journal marker 0x32 on the Cache29C node and set
	//  its params[0xE0] = 1.
	static void Helper_5AC390(ScriptThread* thread, int)
	{
	Node* const node = ScriptThread::CurrentScriptNode;
	if (!node || !node->m_Parameters)
		return;
	auto paramFloat = [&](Node* n, const int off) -> float {
		const uint32_t bits = ParamWord(n, off);
		float f;
		std::memcpy(&f, &bits, sizeof(f));
		return f;
	};
	const float ratio = paramFloat(node, 0x20) / paramFloat(node, 0x1c);
	float clamped;
	if (ratio < 0.0f)
		clamped = 0.0f;
	else
	{
		clamped = 1.0f;
		if (ratio <= 1.0f)
			clamped = ratio;
	}
	{
		Node* const parent = node->m_Parent;
		Node* const target = ParamNode(parent, 0x8c);
		uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&clamped) };
		SendScript(target, -8, buf);
		if (!(clamped >= 0.66f && buf[0] == 0))
			return;
	}
	Node* const cache29c = ParamNode(CacheScriptNode, 0x29c);
	if (clamped >= 0.8f)
	{
		const float a = 0.3f;
		const float b = 0.15f;
		uint32_t buf[3] = { 5, *reinterpret_cast<const uint32_t*>(&a), *reinterpret_cast<const uint32_t*>(&b) };
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x64), -2, buf);
		if (thread->HasSavedCallStack())
			return;
	}
	const char* const vignette = cache29c
		? ((character_player_ai*)(void*)cache29c)->GetVignetteTexture_8E2C30() : nullptr;
	Node* const targetD4 = ParamNode(cache29c, 0xd4);
	uint32_t prop46 = 0;
	if (targetD4)
		targetD4->GetScriptEntityPropertyValue(0x46, (uint8_t*)&prop46);
	if (targetD4)
		targetD4->_86BB80(0x46, &prop46);
	{
		//  Native: tSTRING PerformOperation(2, buf) != "" gate with
		//  buf words {result, prop46 word, vignette texture word}
		//  (master_control_realtime_input_ctrl State_759DC0 precedent).
		int strBuf[3] = { 0, (int)prop46, (int)(uintptr_t)vignette };
		if (tSTRING)
			tSTRING->PerformOperation(2, strBuf);
		if (strBuf[0] != 0)
		{
			uint32_t prop46b = 0;
			if (targetD4)
				targetD4->GetScriptEntityPropertyValue(0x46, (uint8_t*)&prop46b);
			if (targetD4)
				targetD4->_86BB80(0x46, &prop46b);
			if (cache29c)
				((character_player_ai*)(void*)cache29c)->SetVignetteTexture_8E3070((const char*)(uintptr_t)prop46b);
		}
	}
	float propF;
	std::memcpy(&propF, &prop46, sizeof(propF));
	{
		const float seven = 0.7f;
		uint32_t buf[3] = { *reinterpret_cast<const uint32_t*>(&seven), 0, 0 };
		SendScript(cache29c, -10, buf);
	}
	if (thread->HasSavedCallStack())
		return;
	const float propPlus = propF + 0.1f;
	{
		const float tenth = 0.1f;
		const float scaled = propF * 0.4f + 0.1f;
		const float negOne = -1.0f;
		uint32_t buf[4] = {
			*reinterpret_cast<const uint32_t*>(&tenth),
			*reinterpret_cast<const uint32_t*>(&propPlus),
			*reinterpret_cast<const uint32_t*>(&scaled),
			*reinterpret_cast<const uint32_t*>(&negOne),
		};
		SendScript(cache29c, -9, buf);
	}
	if (thread->HasSavedCallStack())
		return;
	{
		const float two = 2.0f;
		uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&two) };
		SendScript(cache29c, -14, buf);
	}
	if (thread->HasSavedCallStack())
		return;
	{
		const float scaled = propF * 0.6f;
		uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&scaled) };
		SendScript(cache29c, -15, buf);
	}
	if (thread->HasSavedCallStack())
		return;
	if (paramFloat(cache29c, 0x18) < propF)
	{
		const float tenth = 0.1f;
		const float negOne = -1.0f;
		uint32_t buf[4] = {
			*reinterpret_cast<const uint32_t*>(&tenth),
			*reinterpret_cast<const uint32_t*>(&propPlus),
			*reinterpret_cast<const uint32_t*>(&propF),
			*reinterpret_cast<const uint32_t*>(&negOne),
		};
		SendScript(cache29c, -21, buf);
		if (thread->HasSavedCallStack())
			return;
	}
	if (cache29c)
		cache29c->_86B4B0(0x32);
	SetParamWord(cache29c, 0xe0, 1);
	}

	//  Thread handlers for character_player_ai (native addresses in names).
	//  Audit complete: every Handler_ body below was checked
	//  against the native function at its VA in TOD-GOG.exe
	//  (objdump extents to the next known function + REA
	//  cross-check). Park-shaped handlers keep the native
	//  park dispatch (state 0 AdjustStackSize where native
	//  adjusts, states 1/2 gate(2) via @0x48E8F0, release tail
	//  @0x48E470 with the native frame drop, park tail
	//  state=1 + sleep flags/@0x48F2E0); handlers whose native
	//  bodies carry probe sends, jump tables or pushes past
	//  the park tail are ported in full with their native
	//  gates, Adjust counts and tails. Documented runtime
	//  deviations already in the file (self-push removals that
	//  avoid hangs in Scene::Start) are preserved.
	//  Handler native @0X5AB0E0: 1 method(s), 1 local(s). Purpose: idle
	//  park thread. No AdjustStackSize in native: state 0 sets state 1
	//  and sleeps -1 via SetSleepTime (@0x48F2E0, -1.0f/false); states
	//  1/2 gate on 2 (result -1 or 0 pop @0x48E470, result 1 stays,
	//  no saved callstack pops); any other state pops. No frame drop.
	static void Handler_5AB0E0(ScriptThread* thread)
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

	//  Handler native @0X5AB130: 1 method(s), 1 local(s). Purpose: idle
	//  park thread, identical shape to Handler_5AB0E0. No
	//  AdjustStackSize in native: state 0 sets state 1 and sleeps -1
	//  via SetSleepTime (@0x48F2E0, -1.0f/false); states 1/2 gate on 2
	//  (result -1 or 0 pop @0x48E470, result 1 stays, no saved
	//  callstack pops); any other state pops. No frame drop.
	static void Handler_5AB130(ScriptThread* thread)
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

	//  Handler native @0X5AB1A0: 3 method(s), 1 local(s). Purpose:
	//  countdown/rotation driver. No AdjustStackSize in native.
	//  State 0 clears params[0x118] node's params[0xA8] (marker
	//  0x1A), params[0x120] node's params[0x08] (marker 0) and
	//  params[0x130] node's params[0x1C] (marker 4), then sends
	//  -5 (null) (@0x869E60) to the params[0x128] node. Gate 2
	//  journals marker 0x28 here and copies params[0xE0] to
	//  params[0xE4]. Shared section: when params[0x5C] == 0 and
	//  poll 0xF (@0x869E80) on the Cache264 params[0x10] node is
	//  0, it fires TriggerGlobalScript(0x27B, null) (@0x86A340)
	//  when params[0xE4] < 0 (gate 3; state 3 enters there),
	//  then sets state 4 and the frame-wait tail (+1 frame).
	//  Otherwise marker 0x28 + params[0xE4] = params[0xE0];
	//  states 4/5 gate on 5 into params[0xE4] -= TimePassed
	//  ([0xA3DCC4]) and this section. When params[0xE4] <= 0 it
	//  fires TriggerGlobalScript(0x27B) and gates on 12 (state
	//  12) into the pop (@0x48E470, no frame drop); states
	//  10/11 gate on 11 into this check. While params[0xE4] > 0:
	//  AnimLayer::SetWeight(0) (@0x5AB060) on the params[0x130]
	//  node when Cache274 params[0x04] - params[0xDC] < 0x1E,
	//  send -10 {10.0f, 2} to the params[0x128] node, gate on
	//  6. When the params[0x128] node's params[0x13C] == 0 and
	//  the params[0x118] node's params[0x6C] == 0x11: send -16
	//  {1.5f, 2} to params[0x128], gate on 7, rotate its
	//  params[0x10..0x1C] quat by (params[0x5C] * -0.5) then by
	//  ((params[0x60] - 0.31415927f) * -0.5) (Helper_4659A0/
	//  Helper_465AA0) and send -11 {result, 2} to it, gate on 8.
	//  When params[0x13C] == 0 but params[0x6C] != 0x11: rotate
	//  by (params[0x5C] * -0.5) only, send -11, gate on 9.
	//  Deviation: native loads this node's orient[1]
	//  (GetOrient @0x483680, xmm7) into the two-stage rotation;
	//  REA renders those factors as 0.0 and they are modelled
	//  0.0 here (the first of the two dead GetOrient calls is
	//  modelled skipped, cf. Handler_5AE260). Shared tail:
	//  when params[0x5C] != params[0x68] or the poll above is
	//  non-zero, marker 0x28 + params[0xE4] = params[0xE0];
	//  params[0x68] = params[0x5C], marker 0x13, state 10 and
	//  the frame-wait tail. State 1 and any other state pop.
	static void Handler_5AB1A0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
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
		auto pollF = [&]() -> uint32_t {
			uint32_t word = 0;
			PollEntityProp_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 0xf, word);
			return word;
		};
		auto frameTail = [&]() {
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state < 0 || state > 12)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 2:
			goto Gate2;
		case 3:
			goto Gate3;
		case 4:
		case 5:
			if (!gate(5))
				return;
			if (node)
				node->_86B4B0(0x28);
			setParamFloat(node, 0xe4, paramFloat(node, 0xe4) - Scene::TimePassed);
			goto Lab;
		case 6:
			goto Gate6;
		case 7:
			goto BranchAFlow;
		case 8:
			if (!gate(8))
				return;
			goto SecCCF;
		case 9:
			if (!gate(9))
				return;
			goto SecCCF;
		case 10:
		case 11:
			if (!gate(11))
				return;
			goto CheckE4;
		case 12:
			if (!gate(12))
				return;
			popTail();
			return;
		case 1:
			popTail();
			return;
		case 0:
			break;
		}
		// State 0 body.
		if (Node* const target118 = ParamNode(node, 0x118))
			target118->_86B4B0(0x1a);
		SetParamWord(ParamNode(node, 0x118), 0xa8, 0);
		if (Node* const target120 = ParamNode(node, 0x120))
			target120->_86B4B0(0);
		SetParamWord(ParamNode(node, 0x120), 0x8, 0);
		if (Node* const target130 = ParamNode(node, 0x130))
			target130->_86B4B0(4);
		SetParamWord(ParamNode(node, 0x130), 0x1c, 0);
		SendScript(ParamNode(node, 0x128), -5, nullptr);
	Gate2:
		if (!gate(2))
			return;
		if (node)
			node->_86B4B0(0x28);
		SetParamWord(node, 0xe4, ParamWord(node, 0xe0));
	Lab:
		if (paramFloat(node, 0x5c) == 0.0f && pollF() == 0)
		{
			if (paramFloat(node, 0xe4) < 0.0f)
			{
				if (node)
					node->TriggerGlobalScript(0x27b, nullptr);
			Gate3:
				if (!gate(3))
					return;
			}
			thread->SetCurrentStackState(4);
			frameTail();
			return;
		}
		if (node)
			node->_86B4B0(0x28);
		SetParamWord(node, 0xe4, ParamWord(node, 0xe0));
	CheckE4:
		if (paramFloat(node, 0xe4) <= 0.0f)
		{
			if (node)
				node->TriggerGlobalScript(0x27b, nullptr);
			if (!gate(12))
				return;
			popTail();
			return;
		}
		{
			const int diff = (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 4) - (int)ParamWord(node, 0xdc);
			if (diff < 0x1e)
			{
				if (Node* const target130 = ParamNode(node, 0x130))
				{
					if (auto* const anim = dynamic_cast<AnimLayer*>(target130))
						anim->SetWeight(0.0f); //  native @5AB060
				}
			}
			const float ten = 10.0f;
			uint32_t buf[2] = { *reinterpret_cast<const uint32_t*>(&ten), 2 };
			SendScript(ParamNode(node, 0x128), -10, buf);
		}
	Gate6:
		if (!gate(6))
			return;
		if (ParamWord(ParamNode(node, 0x128), 0x13c) != 0)
			goto SecCCF;
		if (ParamWord(ParamNode(node, 0x118), 0x6c) != 0x11)
			goto BranchB;
	BranchAFlow:
		if (state != 7)
		{
			const float one5 = 1.5f;
			uint32_t buf[2] = { *reinterpret_cast<const uint32_t*>(&one5), 2 };
			SendScript(ParamNode(node, 0x128), -16, buf);
		}
		if (!gate(7))
			return;
		{
			Node* const target128 = ParamNode(node, 0x128);
			const float qx = paramFloat(target128, 0x10);
			const float qy = paramFloat(target128, 0x14);
			const float qz = paramFloat(target128, 0x18);
			const float qw = paramFloat(target128, 0x1c);
			const float angleB = paramFloat(node, 0x5c) * -0.5f;
			const float cosB = Helper_4659A0(angleB);
			const float sinB = Helper_465AA0(angleB);
			//  Two-stage rotation (see deviation note above).
			const float mid0 = qw * sinB + qx * cosB;
			const float mid1 = qy * cosB + qz * sinB;
			const float mid2 = qz * cosB - qy * sinB;
			const float mid3 = qw * cosB - qx * sinB;
			const float angleA = (paramFloat(node, 0x60) - 0.31415927f) * -0.5f;
			const float cosA = Helper_4659A0(angleA);
			const float sinA = Helper_465AA0(angleA);
			const float out0 = mid0 * cosA - mid2 * sinA;
			const float out1 = mid3 * sinA + mid1 * cosA;
			const float out2 = mid2 * cosA + sinA * mid0;
			const float out3 = mid3 * cosA - mid1 * sinA;
			uint32_t rbuf[5];
			std::memcpy(&rbuf[0], &out0, sizeof(out0));
			std::memcpy(&rbuf[1], &out1, sizeof(out1));
			std::memcpy(&rbuf[2], &out2, sizeof(out2));
			std::memcpy(&rbuf[3], &out3, sizeof(out3));
			rbuf[4] = 2;
			SendScript(target128, -11, rbuf);
		}
		if (!gate(8))
			return;
		goto SecCCF;
	BranchB:
		{
			Node* const target128 = ParamNode(node, 0x128);
			const float qx = paramFloat(target128, 0x10);
			const float qy = paramFloat(target128, 0x14);
			const float qz = paramFloat(target128, 0x18);
			const float qw = paramFloat(target128, 0x1c);
			const float angleB = paramFloat(node, 0x5c) * -0.5f;
			const float cosB = Helper_4659A0(angleB);
			const float sinB = Helper_465AA0(angleB);
			const float out0 = qw * sinB + qx * cosB;
			const float out1 = qy * cosB + qz * sinB;
			const float out2 = qz * cosB - qy * sinB;
			const float out3 = qw * cosB - qx * sinB;
			uint32_t rbuf[5];
			std::memcpy(&rbuf[0], &out0, sizeof(out0));
			std::memcpy(&rbuf[1], &out1, sizeof(out1));
			std::memcpy(&rbuf[2], &out2, sizeof(out2));
			std::memcpy(&rbuf[3], &out3, sizeof(out3));
			rbuf[4] = 2;
			SendScript(target128, -11, rbuf);
		}
		if (!gate(9))
			return;
	SecCCF:
		{
			bool needMarker = (paramFloat(node, 0x5c) != paramFloat(node, 0x68));
			if (!needMarker)
				needMarker = (pollF() != 0);
			if (needMarker)
			{
				if (node)
					node->_86B4B0(0x28);
				SetParamWord(node, 0xe4, ParamWord(node, 0xe0));
			}
			SetParamWord(node, 0x68, ParamWord(node, 0x5c));
			if (node)
				node->_86B4B0(0x13);
		}
		thread->SetCurrentStackState(10);
		frameTail();
	}

	//  Handler native @0X5ABFB0: 2 method(s), 1 local(s). Purpose:
	//  probe chain into Handler_5AB1A0. No AdjustStackSize in
	//  native. State 0 sends -85 {0} (@0x869E60) to the
	//  params[0x118] node. After gate 2: when params[0xB8] == 2
	//  send -25 (null) to the params[0x120] node and gate on 3;
	//  otherwise send -24 (null) to it and gate on 4. The shared
	//  tail sets state 5 and pushes Handler_5AB1A0 (native
	//  PushToCallStack @0x48E700, script [0xA3B890] =
	//  GlobalScriptsArray[59]). States 5/6 gate on 6 into a
	//  sleep -1 tail (SetSleepTime @0x48F2E0, state 7); states
	//  7/8 gate on 8 into the pop (@0x48E470, no frame drop);
	//  state 1 and any other state pop.
	static void Handler_5ABFB0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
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
		if (state < 0 || state > 8)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 2:
			goto Gate2;
		case 3:
			goto Gate3;
		case 4:
			goto Gate4;
		case 5:
		case 6:
			if (!gate(6))
				return;
			thread->SetCurrentStackState(7);
			thread->SetSleepTime(-1.0f, false);
			return;
		case 7:
		case 8:
			gateTail(8);
			return;
		case 1:
			popTail();
			return;
		case 0:
			break;
		}
		// State 0 body.
		{
			uint32_t buf[1] = { 0 };
			SendScript(ParamNode(node, 0x118), -85, buf);
		}
	Gate2:
		if (!gate(2))
			return;
		if (ParamWord(node, 0xb8) == 2)
		{
			SendScript(ParamNode(node, 0x120), -25, nullptr);
		Gate3:
			if (!gate(3))
				return;
			goto Push5AB1A0;
		}
		SendScript(ParamNode(node, 0x120), -24, nullptr);
	Gate4:
		if (!gate(4))
			return;
	Push5AB1A0:
		thread->SetCurrentStackState(5);
		thread->PushToCallStack(&Handler_5AB1A0, 0, node, nullptr);
	}

	//  Purpose: recursive layer-flag setter @0x62EF90 (native
	//  (thread, &slot), slot[0] = node word; Combo_Input_Ctrl
	//  Local_62EF90 copy): walk the node's child list
	//  (m_FirstChild @+0x44, m_NextSibling @+0x34), resetting
	//  CurrentScriptNode to the entry node before each recursive
	//  call and bailing when the thread gains a saved callstack;
	//  finally, on the original node's script thread (+0x34
	//  flags word via m_ScriptData->m_ScriptThread), set bit 27
	//  (0x8000000) when IsThreadExists (@0x48CC50) finds that
	//  thread, else set bit 26 (0x4000000).
	static void Helper_62EF90(ScriptThread* thread, int* slot)
	{
		if (!thread || !slot)
			return;
		Node* const savedNode = ScriptThread::CurrentScriptNode;
		Node* const node = (Node*)(uintptr_t)(uint32_t)*slot;
		Node* child = node ? node->m_FirstChild : nullptr;
		while (child)
		{
			ScriptThread::CurrentScriptNode = savedNode;
			int childSlot = (int)(uintptr_t)child;
			Helper_62EF90(thread, &childSlot);
			if (thread->HasSavedCallStack())
				return;
			child = child->m_NextSibling;
		}
		if (node && node->m_ScriptData && node->m_ScriptData->m_ScriptThread)
		{
			ScriptThread* const scriptThread = node->m_ScriptData->m_ScriptThread;
			uint32_t* const flagWord = (uint32_t*)((char*)scriptThread + 0x34);
			if (ScriptThread::IsThreadExists(scriptThread))
				*flagWord |= 0x8000000u;
			else
				*flagWord |= 0x4000000u;
		}
	}

	//  Handler native @0X5AC8D0: 0 method(s), 1 local(s). Purpose:
	//  freeze chain. No AdjustStackSize in native. State 0 sends
	//  -13 (null) (@0x869E60) to the params[0x12C] node. Gate 1
	//  runs Helper_62EF90 (thread, &parent params[0x50] word;
	//  CurrentScriptNode = Common node @0xA3B590). Gate 2, then
	//  three wake checks in order on the params[0x124],
	//  params[0x120] and params[0x12C] nodes: when the node's
	//  script thread (+0x20 -> +4) is present, run the @0x501050
	//  wake (set bit 27/26 on that thread by IsThreadExists) and
	//  when this thread's Suspended bit (bit 26 of [thread+0x34])
	//  is set, park at state 3/4/5 respectively and return.
	//  Otherwise TriggerScript(0x4C, 0x83, {parent params[0x50],
	//  1}) (@0x86A2B0) on the params[0xBC] node, gating on 6
	//  when the parent params[0x34] word is 0 or on 7 when set.
	//  Shared tail: marker 0x2E on the parent, its
	//  params[0xD0] = 1, Character::SetIsFrozen(true)
	//  (@0x5AB010) on the parent params[0x50] node, gate 9
	//  (states 8/9) and the frame-wait tail (state 8, +1 frame).
	//  States 10/11 gate on 11 into the pop (@0x48E470, no
	//  frame drop); any other state pops.
	static void Handler_5AC8D0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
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
		//  @0x501050 wake on a script thread: set bit 27 when
		//  IsThreadExists finds it, else bit 26 (flags +0x34).
		auto wake501050 = [&](ScriptThread* th) {
			if (!th)
				return;
			uint32_t* const flagWord = (uint32_t*)((char*)th + 0x34);
			*flagWord |= ScriptThread::IsThreadExists(th) ? 0x8000000u : 0x4000000u;
		};
		auto wakeCheck = [&](Node* target, const int parkState) -> bool {
			ScriptThread* const th = (target && target->m_ScriptData) ? target->m_ScriptData->m_ScriptThread : nullptr;
			if (!th)
				return false;
			wake501050(th);
			if (((*reinterpret_cast<const uint32_t*>((const char*)thread + 0x34) >> 26) & 1) != 0)
			{
				thread->SetCurrentStackState(parkState);
				return true;
			}
			return false;
		};
		if (state < 0 || state > 11)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 2:
			if (!gate(2))
				return;
			goto Wake124;
		case 3:
			goto Wake120;
		case 4:
			goto Wake12C;
		case 5:
			goto TrigSec;
		case 6:
			if (!gate(6))
				return;
			goto AfterTrig;
		case 7:
			if (!gate(7))
				return;
			goto AfterTrig;
		case 8:
		case 9:
			if (!gate(9))
				return;
			goto FrameTail;
		case 10:
		case 11:
			gateTail(11);
			return;
		case 1:
			goto Gate1;
		case 0:
			break;
		}
		// State 0 body.
		SendScript(ParamNode(node, 0x12c), -13, nullptr);
	Gate1:
		if (!gate(1))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			int slot = (int)ParamWord(parent, 0x50);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62EF90(thread, &slot);
		}
		if (!gate(2))
			return;
	Wake124:
		if (wakeCheck(ParamNode(node, 0x124), 3))
			return;
	Wake120:
		if (wakeCheck(ParamNode(node, 0x120), 4))
			return;
	Wake12C:
		if (wakeCheck(ParamNode(node, 0x12c), 5))
			return;
	TrigSec:
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			uint32_t buf[2] = { ParamWord(parent, 0x50), 1 };
			if (Node* const target = ParamNode(node, 0xbc))
				target->TriggerScript(0x4c, 0x83, (const uint8_t*)buf);
			if (ParamWord(parent, 0x34) == 0)
			{
				if (!gate(6))
					return;
			}
			else
			{
				if (!gate(7))
					return;
			}
		}
	AfterTrig:
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(0x2e);
			SetParamWord(parent, 0xd0, 1);
			if (Node* const target50 = ParamNode(parent, 0x50))
			{
				if (auto* const character = dynamic_cast<Character*>(target50))
					character->SetIsFrozen(true); //  native @5AB010
			}
		}
	FrameTail:
		thread->SetCurrentStackState(8);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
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

	//  Handler native @0X5AD2D0: 1 method(s), 1 local(s),
	//  AdjustStackSize(1). Purpose: send/rotation chain. State 0
	//  adjusts the 1-word frame and sends -10 {10.0f, 2}
	//  (@0x869E60) to the params[0x128] node. Gate 1 sends -8
	//  {2} to the parent node's params[0x5C] node. Gate 2
	//  journals marker 0x3F here, stores 4 to params[0x140] and
	//  sends -85 {1} to the params[0x118] node. Gate 3 (states
	//  10/11 gate on 11): when the params[0x130] node's
	//  params[0x10] is set and not 5/6, marker 0x1F here,
	//  params[0xB8] = 0 and TriggerGlobalScript(0x61A, null)
	//  (@0x86A340) here, gate on 4. Local slot 0 is then
	//  cleared. When the params[0x128] node's params[0x13C] is
	//  0: params[0x118] params[0x6C] == 0x11 sends -16 {1.5f,
	//  2} to params[0x128] (gate 5), then the two-stage
	//  rotation of its params[0x10..0x1C] quat (by
	//  params[0x5C] * -0.5, then (params[0x60] -
	//  0.31415927f) * -0.5; Helper_4659A0/Helper_465AA0) and
	//  send -11 {result, 2} to it (gate 6); slot 0 sets when
	//  params[0x5C/0x60/0x64] squared sum is 0. params[0x6C]
	//  == 0xC skips the -16 send (gate 6 directly). Any other
	//  params[0x6C]: single-stage rotation, send -11 (gate 7);
	//  slot 0 sets when |params[0x5C]| < 0.01. Deviation: the
	//  two-stage branch's node orient[1] (GetOrient @0x483680)
	//  factors are rendered 0.0 by REA and modelled 0.0 here
	//  (cf. Handler_5AB1A0). Tail: convert (0, 1.5f, 10.0f) to
	//  world space on the params[0x128] node's params[0xD0]
	//  node (@0x88C900 -> ConvertToWorldSpace @0x88BDE0),
	//  marker 3 on the parent params[0x5C] node, store the
	//  result to its params[0x14/0x18/0x1C]. Gate 8; when slot
	//  0 is set, TriggerGlobalScript(0x61B, null) here and
	//  gate on 9. Tail sets state 10 and the frame-wait
	//  (+1 frame). Pop drops the 1-word frame (@0x48E470);
	//  any state > 11 pops.
	static void Handler_5AD2D0(ScriptThread* thread)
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
		auto frameTail = [&]() {
			thread->SetCurrentStackState(10);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state < 0 || state > 11)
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
			if (!gate(4))
				return;
			goto AfterGate4;
		case 5:
			if (!gate(5))
				return;
			goto BranchAMath;
		case 6:
			if (!gate(6))
				return;
			goto CheckVecA;
		case 7:
			if (!gate(7))
				return;
			goto CheckVecB;
		case 8:
			goto Gate8;
		case 9:
			goto Gate9;
		case 10:
		case 11:
			if (!gate(11))
				return;
			goto Lab;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(1);
		{
			const float ten = 10.0f;
			uint32_t buf[2] = { *reinterpret_cast<const uint32_t*>(&ten), 2 };
			SendScript(ParamNode(node, 0x128), -10, buf);
		}
	Gate1:
		if (!gate(1))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			uint32_t buf[1] = { 2 };
			SendScript(ParamNode(parent, 0x5c), -8, buf);
		}
	Gate2:
		if (!gate(2))
			return;
		if (node)
			node->_86B4B0(0x3f);
		SetParamWord(node, 0x140, 4);
		{
			uint32_t buf[1] = { 1 };
			SendScript(ParamNode(node, 0x118), -85, buf);
		}
	Gate3:
		if (!gate(3))
			return;
	Lab:
		{
			const uint32_t mode130 = ParamWord(ParamNode(node, 0x130), 0x10);
			if (mode130 != 0 && mode130 != 6 && mode130 != 5)
			{
				if (node)
					node->_86B4B0(0x1f);
				SetParamWord(node, 0xb8, 0);
				if (node)
					node->TriggerGlobalScript(0x61a, nullptr);
				if (!gate(4))
					return;
			}
		}
	AfterGate4:
		thread->CurrentLocalSlot(0) = 0;
		if (ParamWord(ParamNode(node, 0x128), 0x13c) != 0)
			goto TailSec;
		{
			const uint32_t stance = ParamWord(ParamNode(node, 0x118), 0x6c);
			if (stance == 0xc || stance == 0x11)
				goto BranchAEntry;
		}
		goto BranchBEntry;
	BranchAEntry:
		if (ParamWord(ParamNode(node, 0x118), 0x6c) == 0x11)
		{
			const float one5 = 1.5f;
			uint32_t buf[2] = { *reinterpret_cast<const uint32_t*>(&one5), 2 };
			SendScript(ParamNode(node, 0x128), -16, buf);
			if (!gate(5))
				return;
		}
	BranchAMath:
				{
					Node* const target128 = ParamNode(node, 0x128);
					const float qx = paramFloat(target128, 0x10);
					const float qy = paramFloat(target128, 0x14);
					const float qz = paramFloat(target128, 0x18);
					const float qw = paramFloat(target128, 0x1c);
					const float angleB = paramFloat(node, 0x5c) * -0.5f;
					const float cosB = Helper_4659A0(angleB);
					const float sinB = Helper_465AA0(angleB);
					const float mid0 = qw * sinB + qx * cosB;
					const float mid1 = qy * cosB + qz * sinB;
					const float mid2 = qz * cosB - qy * sinB;
					const float mid3 = qw * cosB - qx * sinB;
					const float angleA = (paramFloat(node, 0x60) - 0.31415927f) * -0.5f;
					const float cosA = Helper_4659A0(angleA);
					const float sinA = Helper_465AA0(angleA);
					const float out0 = mid0 * cosA - mid2 * sinA;
					const float out1 = mid3 * sinA + mid1 * cosA;
					const float out2 = mid2 * cosA + sinA * mid0;
					const float out3 = mid3 * cosA - mid1 * sinA;
					uint32_t rbuf[5];
					std::memcpy(&rbuf[0], &out0, sizeof(out0));
					std::memcpy(&rbuf[1], &out1, sizeof(out1));
					std::memcpy(&rbuf[2], &out2, sizeof(out2));
					std::memcpy(&rbuf[3], &out3, sizeof(out3));
					rbuf[4] = 2;
					SendScript(target128, -11, rbuf);
				}
		if (!gate(6))
			return;
	CheckVecA:
		{
			const float vx = paramFloat(node, 0x5c);
			const float vy = paramFloat(node, 0x60);
			const float vz = paramFloat(node, 0x64);
			if (vx * vx + vy * vy + vz * vz == 0.0f)
				thread->CurrentLocalSlot(0) = 1;
		}
		goto TailSec;
	BranchBEntry:
		{
				Node* const target128 = ParamNode(node, 0x128);
				const float qx = paramFloat(target128, 0x10);
				const float qy = paramFloat(target128, 0x14);
				const float qz = paramFloat(target128, 0x18);
				const float qw = paramFloat(target128, 0x1c);
				const float angleB = paramFloat(node, 0x5c) * -0.5f;
				const float cosB = Helper_4659A0(angleB);
				const float sinB = Helper_465AA0(angleB);
				const float out0 = qw * sinB + qx * cosB;
				const float out1 = qy * cosB + qz * sinB;
				const float out2 = qz * cosB - qy * sinB;
				const float out3 = qw * cosB - qx * sinB;
				uint32_t rbuf[5];
				std::memcpy(&rbuf[0], &out0, sizeof(out0));
				std::memcpy(&rbuf[1], &out1, sizeof(out1));
				std::memcpy(&rbuf[2], &out2, sizeof(out2));
				std::memcpy(&rbuf[3], &out3, sizeof(out3));
				rbuf[4] = 2;
				SendScript(target128, -11, rbuf);
			}
			if (!gate(7))
				return;
	CheckVecB:
			{
				const float vx = paramFloat(node, 0x5c);
				if ((vx < 0.0f ? -vx : vx) < 0.01f)
					thread->CurrentLocalSlot(0) = 1;
			}
	TailSec:
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			Node* const parent5c = ParamNode(parent, 0x5c);
			Vector4f dirVec(0.0f, 1.5f, 10.0f, 0.0f);
			Vector4f outVec = dirVec;
			if (Node* const convNode = ParamNode(ParamNode(node, 0x128), 0xd0))
				convNode->ConvertToWorldSpace(outVec, dirVec); //  native @88C900
			dirVec = outVec;
			if (parent5c)
				parent5c->_86B4B0(3);
			setParamFloat(parent5c, 0x14, dirVec.x);
			setParamFloat(parent5c, 0x18, dirVec.y);
			setParamFloat(parent5c, 0x1c, dirVec.z);
		}
	Gate8:
		if (!gate(8))
			return;
		if (thread->CurrentLocalSlot(0) != 0)
		{
			if (node)
				node->TriggerGlobalScript(0x61b, nullptr);
		Gate9:
			if (!gate(9))
				return;
		}
		frameTail();
	}

	//  Handler native @0X5ADF40: 5 method(s), 1 local(s),
	//  AdjustStackSize(1). Purpose: params[0xB8] dispatch. State
	//  0 adjusts the 1-word frame, journals marker 0x3F here and
	//  stores 0xD to params[0x140]; when the params[0x12C] node's
	//  params[0x28] is set it fires TriggerGlobalScript(0x497,
	//  null) (@0x86A340) on the Cache264 params[0x10] node and
	//  gates on 2. The shared dispatch on params[0xB8] pushes
	//  Handler_5ABFB0 (PushToCallStack @0x48E700, script
	//  [0xA3B890] = GlobalScriptsArray[59]) with state 3 (value
	//  0), state 5 (value 2) or state 7 (any other value except
	//  1); value 1 instead clears local slot 0 and takes the
	//  sleep tail (state 9 + SetSleepTime -1 (@0x48F2E0)).
	//  States 3/4 gate on 4, 5/6 on 6 and 7/8 on 8 into that
	//  sleep tail (result 1 = stay). States 9/10 gate on 10 into
	//  the pop (1-word frame drop + @0x48E470); state 1 and any
	//  other state pop the same way.
	static void Handler_5ADF40(ScriptThread* thread)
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
		auto push5ABFB0 = [&](const int nextState) {
			thread->SetCurrentStackState(nextState);
			thread->PushToCallStack(&Handler_5ABFB0, 0, node, nullptr);
		};
		if (state < 0 || state > 10)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 2:
			if (!gate(2))
				return;
			goto Dispatch;
		case 3:
		case 4:
			if (!gate(4))
				return;
			goto SleepTail;
		case 5:
		case 6:
			if (!gate(6))
				return;
			goto SleepTail;
		case 7:
		case 8:
			if (!gate(8))
				return;
			goto SleepTail;
		case 9:
		case 10:
			gateTail(10);
			return;
		case 1:
			popTail();
			return;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(1);
		if (node)
			node->_86B4B0(0x3f);
		SetParamWord(node, 0x140, 0xd);
		if (ParamWord(ParamNode(node, 0x12c), 0x28) != 0)
		{
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
				target->TriggerGlobalScript(0x497, nullptr);
			if (!gate(2))
				return;
		}
	Dispatch:
		{
			const uint32_t mode = ParamWord(node, 0xb8);
			if (mode == 0)
			{
				push5ABFB0(3);
				return;
			}
			if (mode == 1)
			{
				thread->CurrentLocalSlot(0) = 0;
				goto SleepTail;
			}
			if (mode == 2)
			{
				push5ABFB0(5);
				return;
			}
			push5ABFB0(7);
			return;
		}
	SleepTail:
		thread->SetCurrentStackState(9);
		thread->SetSleepTime(-1.0f, false);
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

	//  Handler native @0X5B0010: 7 method(s), 4 local(s),
	//  AdjustStackSize(4). Purpose: probe-refresh chain. State 0
	//  adjusts the 4-word frame, loads local slots 0/1 with
	//  params[0x48]/[0x28] and sends -21 {slot0, slot1}
	//  (@0x869E60) to the params[0x120] node. Gate 2 fires
	//  TriggerGlobalScript(0x497, null) (@0x86A340) on the
	//  Cache264 params[0x10] node. Gate 3, then send -24 (null)
	//  to the params[0x120] node. Gate 4 (states 5/6 gate on 6)
	//  journals marker 0xD0 on the Cache node, polls property
	//  0x1B (@0x869E80) on the first element of the Cache
	//  params[0x3C0] list (native triple-deref chain; port list
	//  representation as in Helper_5B4970, bounds-checked,
	//  zero when missing), journals marker 0xD here, stores the
	//  poll word to params[0x48], marker 5, copies
	//  params[0x48] back to params[0x28], sets state 5 and the
	//  frame-wait tail (+1 frame). State 1 and any other state
	//  drop the 4-word frame and pop (@0x48E470).
	static void Handler_5B0010(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 4; ++i)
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
		if (state < 0 || state > 6)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 2:
			goto Gate2;
		case 3:
			goto Gate3;
		case 4:
			goto Gate4;
		case 5:
		case 6:
			if (!gate(6))
				return;
			goto PollSec;
		case 1:
			popTail();
			return;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(4);
		thread->CurrentLocalSlot(0) = (int)ParamWord(node, 0x48);
		thread->CurrentLocalSlot(1) = (int)ParamWord(node, 0x28);
		SendScript(ParamNode(node, 0x120), -21, &thread->CurrentLocalSlot(0));
	Gate2:
		if (!gate(2))
			return;
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
			target->TriggerGlobalScript(0x497, nullptr);
	Gate3:
		if (!gate(3))
			return;
		SendScript(ParamNode(node, 0x120), -24, nullptr);
	Gate4:
		if (!gate(4))
			return;
	PollSec:
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xd0);
		{
			uint32_t pollWord = 0;
			const uint32_t listWord = ParamWord(CacheScriptNode, 0x3c0);
			Node* pollNode = nullptr;
			if (listWord >= 0x1000000)
			{
				const auto* list = reinterpret_cast<const std::vector<char>*>((uintptr_t)listWord);
				if (list && list->size() >= sizeof(uint32_t))
					pollNode = (Node*)(uintptr_t)(*(const uint32_t*)list->data());
			}
			PollEntityProp_869E80(pollNode, 0x1b, pollWord);
			if (node)
				node->_86B4B0(0xd);
			SetParamWord(node, 0x48, pollWord);
			if (node)
				node->_86B4B0(5);
			SetParamWord(node, 0x28, ParamWord(node, 0x48));
		}
		thread->SetCurrentStackState(5);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Handler native @0X5B03A0: 3 method(s), 3 local(s),
	//  AdjustStackSize(5). Purpose: probe/rotation chain.
	//  State 0 adjusts the 5-word frame, clears slot 0 and
	//  sends -85 {0} (@0x869E60) to the params[0x118] node.
	//  Gate 2 fires TriggerGlobalScript(0x3E4, null) (@0x86A340)
	//  on the Cache264 params[0x10] node. Gate 3 sends -21
	//  (null) to the params[0x120] node. Gate 4: when
	//  params[0x24] is 0, state 0xE + SetSleepTime(-1, false);
	//  otherwise slot 1 = the params[0x24] node's
	//  params[0x14] word and TriggerGlobalScript(0x1BB, null)
	//  on that node. Gate 5 journals marker 0x28 here and
	//  copies params[0xE0] to params[0xE4]. Shared section
	//  (states 12/13 gate on 13): TriggerGlobalScript(0x1C0,
	//  {10.0f, 2}) on the slot 1 node. Gate 6 polls property
	//  0xBEE (@0x86A6A0) on the slot 1 node (vec4), rotates it
	//  by params[0x60] * -0.5 then params[0x5C] * -0.5
	//  (Helper_4659A0/Helper_465AA0; node orient factors
	//  rendered 0.0 by REA and modelled 0.0 here, cf.
	//  Handler_5AB1A0) and fires TriggerGlobalScript(0x1C1,
	//  {result, 2}) on the slot 1 node. Gate 7 zeroes slots
	//  2/3/4 (GetZeroVector @0x487F70), polls prop 4 on the
	//  slot 1 node, sets slot 4 = -|params[0x64] *
	//  params[0x60] * 0.5|, polls prop 4 again (vec3 into a
	//  scratch copy) and negates slot 4 when its third word
	//  is negative, then fires TriggerGlobalScript(0x1BA,
	//  {slot2, slot3, slot4, 2}) on the slot 1 node. Gate 8
	//  polls prop 8 and fires TriggerGlobalScript(0x1BD,
	//  {oldSlot4 - slot4, 2}) on it. Gate 9: when
	//  params[0x5C/0x60/0x64] are all zero and poll 0x13 on
	//  the slot 1 node is 2, TriggerGlobalScript(0x1BB, null)
	//  on it (gate 10). Then when the params[0x24] node's
	//  params[0x48] node's byte at +0x284 is set and its
	//  rear velocity (@0x4CF400 float4 at *(node+0x298)) z is
	//  negative, TriggerGlobalScript(0x422, null) here (gate
	//  11). Tail: state 0xC + frame-wait (+1 frame). States
	//  14/15 gate on 15 into the pop (5-word frame drop +
	//  @0x48E470); state 1 and any other state pop.
	static void Handler_5B03A0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 5; ++i)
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
		auto paramFloat = [&](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto slot1Node = [&]() -> Node* {
			return (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1);
		};
		auto pollVec = [&](Node* target, const uint32_t prop, float* out3) {
			out3[0] = out3[1] = out3[2] = 0.0f;
			if (target && IsRegisteredNode(target))
				target->GetScriptEntityPropertyValue((int)prop, (uint8_t*)out3);
		};
		if (state < 0 || state > 15)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 2:
			goto Gate2;
		case 3:
			goto Gate3;
		case 4:
			goto Gate4;
		case 5:
			goto Gate5;
		case 6:
			goto Gate6;
		case 7:
			goto Gate7;
		case 8:
			goto Gate8;
		case 9:
			goto Gate9;
		case 10:
			if (!gate(10))
				return;
			goto VelSec;
		case 11:
			if (!gate(11))
				return;
			goto TailSec;
		case 12:
		case 13:
			if (!gate(13))
				return;
			goto Lab;
		case 14:
		case 15:
			gateTail(15);
			return;
		case 1:
			popTail();
			return;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(5);
		thread->CurrentLocalSlot(0) = 0;
		{
			uint32_t buf[1] = { 0 };
			SendScript(ParamNode(node, 0x118), -85, buf);
		}
	Gate2:
		if (!gate(2))
			return;
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
			target->TriggerGlobalScript(0x3e4, nullptr);
	Gate3:
		if (!gate(3))
			return;
		SendScript(ParamNode(node, 0x120), -21, nullptr);
	Gate4:
		if (!gate(4))
			return;
		if (ParamWord(node, 0x24) == 0)
		{
			thread->SetCurrentStackState(0xe);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		thread->CurrentLocalSlot(1) = (int)ParamWord(ParamNode(node, 0x24), 0x14);
		if (Node* const target = slot1Node())
			target->TriggerGlobalScript(0x1bb, nullptr);
	Gate5:
		if (!gate(5))
			return;
		if (node)
			node->_86B4B0(0x28);
		SetParamWord(node, 0xe4, ParamWord(node, 0xe0));
	Lab:
		{
			const float ten = 10.0f;
			uint32_t buf[2] = { *reinterpret_cast<const uint32_t*>(&ten), 2 };
			if (Node* const target = slot1Node())
				target->TriggerGlobalScript(0x1c0, buf);
		}
	Gate6:
		if (!gate(6))
			return;
		{
			float qv[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			if (Node* const target = slot1Node())
			{
				if (IsRegisteredNode(target))
					target->GetScriptEntityPropertyValue(0xbee, (uint8_t*)qv);
			}
			const float angleA = paramFloat(node, 0x60) * -0.5f;
			const float cosA = Helper_4659A0(angleA);
			const float sinA = Helper_465AA0(angleA);
			const float angleB = paramFloat(node, 0x5c) * -0.5f;
			const float cosB = Helper_4659A0(angleB);
			const float sinB = Helper_465AA0(angleB);
			//  REA first stage: poll vec4 ascending (x,y,z,w).
			const float mid0 = qv[3] * sinB + qv[0] * cosB;
			const float mid1 = qv[1] * cosB + qv[2] * sinB;
			const float mid2 = qv[2] * cosB - qv[1] * sinB;
			const float mid3 = qv[3] * cosB - qv[0] * sinB;
			const float out0 = mid0 * cosA - mid2 * sinA;
			const float out1 = mid3 * sinA + mid1 * cosA;
			const float out2 = mid2 * cosA + sinA * mid0;
			const float out3 = mid3 * cosA - mid1 * sinA;
			uint32_t buf[5];
			std::memcpy(&buf[0], &out0, sizeof(out0));
			std::memcpy(&buf[1], &out1, sizeof(out1));
			std::memcpy(&buf[2], &out2, sizeof(out2));
			std::memcpy(&buf[3], &out3, sizeof(out3));
			buf[4] = 2;
			if (Node* const target = slot1Node())
				target->TriggerGlobalScript(0x1c1, buf);
		}
	Gate7:
		if (!gate(7))
			return;
		{
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			slotF(2) = zeroVec.x;
			slotF(3) = zeroVec.y;
			slotF(4) = zeroVec.z;
			float poll4a[3] = { 0.0f, 0.0f, 0.0f };
			pollVec(slot1Node(), 4, poll4a);
			const float prod = paramFloat(node, 0x64) * paramFloat(node, 0x60) * 0.5f;
			const float oldSlot4 = slotF(4);
			slotF(4) = -(prod < 0.0f ? -prod : prod);
			float poll4b[3] = { slotF(2), slotF(3), slotF(4) };
			pollVec(slot1Node(), 4, poll4b);
			if (poll4b[2] < 0.0f)
				slotF(4) = -slotF(4);
			uint32_t buf[4];
			const float s2 = slotF(2);
			const float s3 = slotF(3);
			const float s4 = slotF(4);
			std::memcpy(&buf[0], &s2, sizeof(s2));
			std::memcpy(&buf[1], &s3, sizeof(s3));
			std::memcpy(&buf[2], &s4, sizeof(s4));
			buf[3] = 2;
			if (Node* const target = slot1Node())
				target->TriggerGlobalScript(0x1ba, buf);
			(void)oldSlot4;
		}
	Gate8:
		if (!gate(8))
			return;
		{
			float poll8v[3] = { 0.0f, 0.0f, 0.0f };
			pollVec(slot1Node(), 8, poll8v);
			const float diff = poll8v[2] - slotF(4);
			uint32_t buf[2];
			std::memcpy(&buf[0], &diff, sizeof(diff));
			buf[1] = 2;
			if (Node* const target = slot1Node())
				target->TriggerGlobalScript(0x1bd, buf);
		}
	Gate9:
		if (!gate(9))
			return;
		if (paramFloat(node, 0x5c) == 0.0f && paramFloat(node, 0x60) == 0.0f && paramFloat(node, 0x64) == 0.0f)
		{
			uint32_t poll13 = 0;
			PollEntityProp_869E80(slot1Node(), 0x13, poll13);
			if (poll13 == 2)
			{
				if (Node* const target = slot1Node())
					target->TriggerGlobalScript(0x1bb, nullptr);
				if (!gate(10))
					return;
			}
		}
	VelSec:
		if (Node* const velNode = ParamNode(ParamNode(node, 0x24), 0x48))
		{
			if (*(const uint8_t*)((const char*)velNode + 0x284) != 0)
			{
				float vel[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
				const float* const src = *(float* const*)((const char*)velNode + 0x298);
				if (src)
				{
					vel[0] = src[0];
					vel[1] = src[1];
					vel[2] = src[2];
					vel[3] = src[3];
				}
				if (vel[2] < 0.0f)
				{
					if (node)
						node->TriggerGlobalScript(0x422, nullptr);
					if (!gate(11))
						return;
				}
			}
		}
	TailSec:
		thread->SetCurrentStackState(0xc);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Handler native @0X5B1060: 4 method(s), 2 local(s),
	//  AdjustStackSize(4). Purpose: countdown/rotation chain
	//  (short form of Handler_5B03A0). State 0 adjusts the
	//  4-word frame, clears slot 0; when params[0x24] is set,
	//  slot 0 = its params[0x14] word and
	//  TriggerGlobalScript(0x1BB, null) (@0x86A340) on that
	//  node (gate 2). Gate 2/3 fallthrough fires
	//  TriggerGlobalScript(0x497, null) on the Cache264
	//  params[0x10] node; gate 3 sends -24 (null) (@0x869E60)
	//  to the params[0x120] node. Gate 4 journals marker 0x28
	//  here and copies params[0xE0] to params[0xE4]. Shared
	//  section (states 9/10 gate on 10): when the
	//  params[0x120] node's params[0x08] == 0 and
	//  params[0xE4] <= 0, StoreMethodInformation (@0x48CDF0)
	//  to Handler_5B03A0 (gate 11 into the pop, 4-word frame
	//  drop + @0x48E470). Otherwise marker 0x28 and
	//  params[0xE4] -= TimePassed ([0xA3DCC4]); when slot 0
	//  is set, TriggerGlobalScript(0x1C0, {10.0f, 2}) on the
	//  slot 0 node (gate 5), poll property 0xBEE (@0x86A6A0,
	//  vec4) on it, rotate by params[0x60] * -0.375 then
	//  params[0x5C] * -0.5 (Helper_4659A0/Helper_465AA0;
	//  orient factors rendered 0.0 by REA, modelled 0.0 here,
	//  cf. Handler_5AB1A0) and fire
	//  TriggerGlobalScript(0x1C1, {result, 2}) on it (gate 6).
	//  Slots 1/2/3 are zeroed (GetZeroVector @0x487F70), prop
	//  4 is polled on the slot 0 node, slot 3 =
	//  -|params[0x64] * params[0x60] * 0.5|, prop 4 polled
	//  again into a scratch vec3 and slot 3 negated when its
	//  third word is negative, then
	//  TriggerGlobalScript(0x1BA, {slot1, slot2, slot3, 2})
	//  (gate 7); poll prop 8 and
	//  TriggerGlobalScript(0x1BD, {poll8.z - slot3, 2})
	//  (gate 8) on the slot 0 node. Tail: state 9 +
	//  frame-wait (+1 frame). State 1 and any other state pop.
	static void Handler_5B1060(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 4; ++i)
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
		auto paramFloat = [&](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto slot0Node = [&]() -> Node* {
			return (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(0);
		};
		auto pollVec = [&](Node* target, const uint32_t prop, float* out3) {
			out3[0] = out3[1] = out3[2] = 0.0f;
			if (target && IsRegisteredNode(target))
				target->GetScriptEntityPropertyValue((int)prop, (uint8_t*)out3);
		};
		if (state < 0 || state > 11)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 2:
			goto Gate2;
		case 3:
			goto Gate3;
		case 4:
			goto Gate4;
		case 5:
			if (!gate(5))
				return;
			goto Gate5Math;
		case 6:
			if (!gate(6))
				return;
			goto Gate6Sec;
		case 7:
			if (!gate(7))
				return;
			goto Gate7Sec;
		case 8:
			if (!gate(8))
				return;
			goto Tail9;
		case 9:
		case 10:
			if (!gate(10))
				return;
			goto Lab;
		case 11:
			gateTail(11);
			return;
		case 1:
			popTail();
			return;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(4);
		thread->CurrentLocalSlot(0) = 0;
		if (ParamWord(node, 0x24) != 0)
		{
			thread->CurrentLocalSlot(0) = (int)ParamWord(ParamNode(node, 0x24), 0x14);
			if (Node* const target = slot0Node())
				target->TriggerGlobalScript(0x1bb, nullptr);
			goto Gate2;
		}
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
			target->TriggerGlobalScript(0x497, nullptr);
		goto Gate3;
	Gate2:
		if (!gate(2))
			return;
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
			target->TriggerGlobalScript(0x497, nullptr);
	Gate3:
		if (!gate(3))
			return;
		SendScript(ParamNode(node, 0x120), -24, nullptr);
	Gate4:
		if (!gate(4))
			return;
		if (node)
			node->_86B4B0(0x28);
		SetParamWord(node, 0xe4, ParamWord(node, 0xe0));
	Lab:
		if (ParamWord(ParamNode(node, 0x120), 0x8) == 0 && paramFloat(node, 0xe4) <= 0.0f)
		{
			thread->StoreMethodInformation(&Handler_5B1060, -1, &Handler_5B03A0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[59]);
			if (!gate(11))
				return;
			popTail();
			return;
		}
		if (node)
			node->_86B4B0(0x28);
		{
			uint32_t bits;
			const float v = paramFloat(node, 0xe4) - Scene::TimePassed;
			std::memcpy(&bits, &v, sizeof(bits));
			SetParamWord(node, 0xe4, bits);
		}
		if (thread->CurrentLocalSlot(0) != 0)
		{
			const float ten = 10.0f;
			uint32_t buf[2] = { *reinterpret_cast<const uint32_t*>(&ten), 2 };
			if (Node* const target = slot0Node())
				target->TriggerGlobalScript(0x1c0, buf);
			if (!gate(5))
				return;
			goto Gate5Math;
		}
		goto Tail9;
	Gate5Math:
		{
			float qv[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			if (Node* const target = slot0Node())
			{
				if (IsRegisteredNode(target))
					target->GetScriptEntityPropertyValue(0xbee, (uint8_t*)qv);
			}
			const float angleA = paramFloat(node, 0x60) * -0.375f;
			const float cosA = Helper_4659A0(angleA);
			const float sinA = Helper_465AA0(angleA);
			const float angleB = paramFloat(node, 0x5c) * -0.5f;
			const float cosB = Helper_4659A0(angleB);
			const float sinB = Helper_465AA0(angleB);
			const float mid0 = qv[3] * sinB + qv[0] * cosB;
			const float mid1 = qv[1] * cosB + qv[2] * sinB;
			const float mid2 = qv[2] * cosB - qv[1] * sinB;
			const float mid3 = qv[3] * cosB - qv[0] * sinB;
			const float out0 = mid0 * cosA - mid2 * sinA;
			const float out1 = mid3 * sinA + mid1 * cosA;
			const float out2 = mid2 * cosA + sinA * mid0;
			const float out3 = mid3 * cosA - mid1 * sinA;
			uint32_t rbuf[5];
			std::memcpy(&rbuf[0], &out0, sizeof(out0));
			std::memcpy(&rbuf[1], &out1, sizeof(out1));
			std::memcpy(&rbuf[2], &out2, sizeof(out2));
			std::memcpy(&rbuf[3], &out3, sizeof(out3));
			rbuf[4] = 2;
			if (Node* const target = slot0Node())
				target->TriggerGlobalScript(0x1c1, rbuf);
		}
		if (!gate(6))
			return;
	Gate6Sec:
		{
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				slotF(1) = zeroVec.x;
				slotF(2) = zeroVec.y;
				slotF(3) = zeroVec.z;
				float poll4a[3] = { 0.0f, 0.0f, 0.0f };
				pollVec(slot0Node(), 4, poll4a);
				const float prod = paramFloat(node, 0x64) * paramFloat(node, 0x60) * 0.5f;
				slotF(3) = -(prod < 0.0f ? -prod : prod);
				float poll4b[3] = { slotF(1), slotF(2), slotF(3) };
				pollVec(slot0Node(), 4, poll4b);
				if (poll4b[2] < 0.0f)
					slotF(3) = -slotF(3);
				uint32_t buf[4];
				const float s1 = slotF(1);
				const float s2 = slotF(2);
				const float s3 = slotF(3);
				std::memcpy(&buf[0], &s1, sizeof(s1));
				std::memcpy(&buf[1], &s2, sizeof(s2));
				std::memcpy(&buf[2], &s3, sizeof(s3));
				buf[3] = 2;
				if (Node* const target = slot0Node())
					target->TriggerGlobalScript(0x1ba, buf);
			}
		if (!gate(7))
			return;
	Gate7Sec:
		{
			float poll8v[3] = { 0.0f, 0.0f, 0.0f };
				pollVec(slot0Node(), 8, poll8v);
				const float diff = poll8v[2] - slotF(3);
				uint32_t buf[2];
				std::memcpy(&buf[0], &diff, sizeof(diff));
				buf[1] = 2;
			if (Node* const target = slot0Node())
				target->TriggerGlobalScript(0x1bd, buf);
		}
		if (!gate(8))
			return;
	Tail9:
		thread->SetCurrentStackState(9);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Handler native @0X5B1C30: 9 method(s), 6 local(s),
	//  AdjustStackSize(6). Purpose: stance timer chain. State 0
	//  adjusts the 6-word frame and sends -11 (null) (@0x869E60)
	//  to the Cache260 params[0x14] node. Gate 2 sends -37
	//  {params[0x24] word} to the params[0x118] node. Gate 3
	//  sends -11 {params[0x24] word} to the Cache260
	//  params[0xC] node. Gate 4 journals marker 5, stores
	//  55.0f ([0x9BF97C]) to params[0x28], marker 7, 75.0f
	//  ([0x9BF1F4]) to params[0x30]; when the Cache params[0xA8]
	//  == 2 it runs Helper_5AC6D0 (thread, &0-word;
	//  CurrentScriptNode = this node) and gates on 5. The tail
	//  sets state 6 and sleeps 0.7f (SetSleepTime @0x48F2E0).
	//  States 6/7 gate on 7, then read the params[0x24] node's
	//  params[0x48] node's float4 (@0x4CF400: the 4 floats at
	//  *(node+0x298)): |z| > 1.0 stores GetSceneTime
	//  (@0x48CD00) + 400 into local slot 5 and falls into the
	//  deadline check; otherwise state 10 + sleep 0.4f. States
	//  8/9 gate on 9 into the deadline check: while slot 5 is
	//  still ahead of the scene time, marker 0xA2 on that
	//  params[0x48] node with its params[0x390] = 1.0f, marker
	//  0xA7 with its params[0x3A4] = 1, state 8 and the
	//  frame-wait tail (+1 frame); once reached, state 12 and
	//  push Handler_5B03A0 (PushToCallStack @0x48E700, script
	//  [0xA3B890] = GlobalScriptsArray[59]). States 10/11 gate
	//  on 11 into that push; states 12/13 gate on 13 into a
	//  sleep -1 tail (state 14); states 14/15 gate on 15 into
	//  the pop (6-word frame drop + @0x48E470). State 1 and any
	//  other state pop the same way.
	static void Handler_5B1C30(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 6; ++i)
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
		if (state < 0 || state > 15)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 2:
			goto Gate2;
		case 3:
			goto Gate3;
		case 4:
			goto Gate4;
		case 5:
			goto Gate5Flow;
		case 6:
		case 7:
			if (!gate(7))
				return;
			goto VelSec;
		case 8:
		case 9:
			if (!gate(9))
				return;
			goto DeadlineSec;
		case 10:
		case 11:
			if (!gate(11))
				return;
			goto Push5B03A0;
		case 12:
		case 13:
			if (!gate(13))
				return;
			thread->SetCurrentStackState(14);
			thread->SetSleepTime(-1.0f, false);
			return;
		case 14:
		case 15:
			gateTail(15);
			return;
		case 1:
			popTail();
			return;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(6);
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -11, nullptr);
	Gate2:
		if (!gate(2))
			return;
		{
			uint32_t buf[1] = { ParamWord(node, 0x24) };
			SendScript(ParamNode(node, 0x118), -37, buf);
		}
	Gate3:
		if (!gate(3))
			return;
		{
			uint32_t buf[1] = { ParamWord(node, 0x24) };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0xc), -11, buf);
		}
	Gate4:
		if (!gate(4))
			return;
		if (node)
			node->_86B4B0(5);
		{
			const float v55 = 55.0f;
			SetParamWord(node, 0x28, *reinterpret_cast<const uint32_t*>(&v55));
		}
		if (node)
			node->_86B4B0(7);
		{
			const float v75 = 75.0f;
			SetParamWord(node, 0x30, *reinterpret_cast<const uint32_t*>(&v75));
		}
	Gate5Flow:
		{
			bool helperRan = (state == 5);
			if (ParamWord(CacheScriptNode, 0xa8) == 2)
			{
				uint32_t word = 0;
				ScriptThread::CurrentScriptNode = node;
				Helper_5AC6D0(thread, &word);
				helperRan = true;
			}
			if (helperRan)
			{
				if (!gate(5))
					return;
			}
		}
		thread->SetCurrentStackState(6);
		thread->SetSleepTime(0.7f, false);
		return;
	VelSec:
		{
			float vel[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			if (Node* const velNode = ParamNode(ParamNode(node, 0x24), 0x48))
			{
				//  Native @0x4CF400 copies the 4 floats at
				//  *(node+0x298) into the output buffer.
				const float* const src = *(float* const*)((const char*)velNode + 0x298);
				if (src)
				{
					vel[0] = src[0];
					vel[1] = src[1];
					vel[2] = src[2];
					vel[3] = src[3];
				}
			}
			const float absZ = vel[2] < 0.0f ? -vel[2] : vel[2];
			if (absZ <= 1.0f)
			{
				thread->SetCurrentStackState(10);
				thread->SetSleepTime(0.4f, false);
				return;
			}
			thread->CurrentLocalSlot(5) = thread->GetSceneTime() + 0x190;
		}
	DeadlineSec:
		if ((uint32_t)thread->CurrentLocalSlot(5) <= (uint32_t)thread->GetSceneTime())
			goto Push5B03A0;
		{
			Node* const velNode = ParamNode(ParamNode(node, 0x24), 0x48);
			if (velNode)
				velNode->_86B4B0(0xa2);
			{
				const float one = 1.0f;
				SetParamWord(velNode, 0x390, *reinterpret_cast<const uint32_t*>(&one));
			}
			if (velNode)
				velNode->_86B4B0(0xa7);
			SetParamWord(velNode, 0x3a4, 1);
		}
		thread->SetCurrentStackState(8);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	Push5B03A0:
		thread->SetCurrentStackState(12);
		thread->PushToCallStack(&Handler_5B03A0, 0, node, nullptr);
	}

	//  Handler native @0X5B27F0: 0 method(s), 1 local(s),
	//  AdjustStackSize(1). Purpose: distance-band weight driver.
	//  State 0 adjusts the 1-word frame; for the params[0x118]
	//  and params[0x130] nodes, when IsDisabled (@0x88C8D0)
	//  reports set, SetFlags((flags & 0xFFF) - 1) (@0x500BE0
	//  vtable+0x10) on that node. Then AnimLayer::SetWeight
	//  (@0x5AB060) with params[0xC0] on params[0x118] and
	//  params[0xC4] on params[0x130]; marker 0x1A on
	//  params[0x118] with its params[0xA8] = params[0xCC] word;
	//  marker 0x2E on the parent with its params[0xD0] = 0;
	//  clear bits 24/25 (0xF3FFFFFF) on the params[0x124]
	//  node's script thread flags word when present. States
	//  3/4 gate on 4 into the distance section: slot 0 =
	//  |worldPos(parent) - worldPos(params[0xCC] node)|
	//  (GetWorldPos @0x88CA80). Gate 1 (state 1) bands on slot
	//  0, each band journaling marker 0xB on the params[0x118]
	//  node and rewriting its params[0x44]/[0x48] unchanged
	//  with params[0x4C] = 9.0f (dist > 12), 6.0f (5 < dist
	//  <= 12), 3.0f (1.5 < dist <= 5) or 0.0f (dist <= 1.5).
	//  Then when worldPos(params[0xCC]).y - worldPos(parent).y
	//  > 3.0 ([0x9B3798]) send -44 (null) (@0x869E60) to the
	//  params[0x118] node and gate on 2 (state 2 enters there).
	//  Tail: state 3 + SetSleepTime(0.2f, false) (@0x48F2E0).
	//  Pop drops the 1-word frame (@0x48E470); any state > 4
	//  pops.
	static void Handler_5B27F0(ScriptThread* thread)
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
		auto paramFloat = [&](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto setWeight = [&](Node* target, const float value) {
			if (target)
			{
				if (auto* const anim = dynamic_cast<AnimLayer*>(target))
					anim->SetWeight(value); //  native @5AB060
			}
		};
		auto clearDisabled118 = [&](Node* target) {
			if (!target)
				return;
			bool disabled = false;
			target->IsDisabled(&disabled); //  @88C8D0
			if (disabled)
				target->SetFlags((int)((target->m_Flags.m_Flags & 0xfff) - 1)); //  @500BE0
		};
		auto worldPosOf = [&](Node* target) -> Vector4f {
			Vector4f out(0.0f, 0.0f, 0.0f, 0.0f);
			if (target)
				target->GetWorldPos(out); //  @88CA80
			return out;
		};
		if (state < 0 || state > 4)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1:
			goto Gate1;
		case 2:
			if (!gate(2))
				return;
			goto TailSleep;
		case 3:
		case 4:
			if (!gate(4))
				return;
			goto DistSec;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(1);
		clearDisabled118(ParamNode(node, 0x118));
		clearDisabled118(ParamNode(node, 0x130));
		setWeight(ParamNode(node, 0x118), paramFloat(node, 0xc0));
		setWeight(ParamNode(node, 0x130), paramFloat(node, 0xc4));
		if (Node* const target118 = ParamNode(node, 0x118))
			target118->_86B4B0(0x1a);
		SetParamWord(ParamNode(node, 0x118), 0xa8, ParamWord(node, 0xcc));
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(0x2e);
			SetParamWord(parent, 0xd0, 0);
		}
		if (Node* const target124 = ParamNode(node, 0x124))
		{
			if (target124->m_ScriptData && target124->m_ScriptData->m_ScriptThread)
			{
				uint32_t* const flagWord = (uint32_t*)((char*)target124->m_ScriptData->m_ScriptThread + 0x34);
				*flagWord &= 0xf3ffffffu;
			}
		}
	DistSec:
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			const Vector4f posA = worldPosOf(parent);
			const Vector4f posB = worldPosOf(ParamNode(node, 0xcc));
			const float dx = posA.x - posB.x;
			const float dy = posA.y - posB.y;
			const float dz = posA.z - posB.z;
			const float dist = sqrtf(dx * dx + dy * dy + dz * dz);
			uint32_t distBits;
			std::memcpy(&distBits, &dist, sizeof(distBits));
			thread->CurrentLocalSlot(0) = (int)distBits;
		}
	Gate1:
		if (!gate(1))
			return;
		{
			float dist;
			const uint32_t distBits = (uint32_t)thread->CurrentLocalSlot(0);
			std::memcpy(&dist, &distBits, sizeof(dist));
			auto band = [&](const float value) {
				Node* const target118 = ParamNode(node, 0x118);
				const uint32_t old44 = ParamWord(target118, 0x44);
				const uint32_t old48 = ParamWord(target118, 0x48);
				if (target118)
					target118->_86B4B0(0xb);
				SetParamWord(target118, 0x44, old44);
				SetParamWord(target118, 0x48, old48);
				SetParamWord(target118, 0x4c, *reinterpret_cast<const uint32_t*>(&value));
			};
			if (dist > 12.0f)
				band(9.0f);
			else if (dist > 5.0f)
				band(6.0f);
			else if (dist > 1.5f)
				band(3.0f);
			else
				band(0.0f);
		}
		{
			const Vector4f posCC = worldPosOf(ParamNode(node, 0xcc));
			Node* const parent = node ? node->m_Parent : nullptr;
			const Vector4f posParent = worldPosOf(parent);
			if (3.0f < posCC.y - posParent.y)
			{
				SendScript(ParamNode(node, 0x118), -44, nullptr);
				if (!gate(2))
					return;
			}
		}
	TailSleep:
		thread->SetCurrentStackState(3);
		thread->SetSleepTime(0.2f, false);
	}

	//  Handler native @0X5B2DB0: 4 method(s), 1 local(s),
	//  AdjustStackSize(3). Purpose: frame-drop tail only. State 0
	//  adjusts the 3-word frame; every state then drops those 3
	//  words ([thread+0x34] -= 3) and pops the callstack
	//  (@0x48E470). No gate and no park tail in native.
	static void Handler_5B2DB0(ScriptThread* thread)
	{
		if (thread->CurrentStackState() == 0)
			thread->AdjustStackSize(3);
		for (int i = 0; i < 3; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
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

	//  Handler native @0X5B46B0: 2 method(s), 1 local(s). Purpose:
	//  Cache-probe chain. No AdjustStackSize in native. State 0
	//  fires TriggerGlobalScript(0x1EE, null) (@0x86A340) on the
	//  Cache264 params[0x24] node. Gate 1 branches on the
	//  Cache254 params[0x28] word: when set, send -36 {0,0}
	//  (@0x869E60) to the params[0x118] node, gate on 6, journal
	//  marker 0x3F here, store 4 to params[0x140], send -15
	//  (null) to the Cache254 node, gate on 7, fire
	//  TriggerGlobalScript(0x35F, null) here and gate on 8 into
	//  the sleep tail. When clear and the Cache25C params[0x38]
	//  index is negative, send -36 {0,0} to params[0x118], gate
	//  on 2, send -15 (null) to the Cache254 node and gate on 3
	//  into the sleep tail. When the index is >= 0 (Cache25C
	//  marker 4 first), element+8 of that list entry (stride from
	//  GlobalScriptsArray[290] @0xA3BC2C +0x24, port list
	//  representation as in Helper_5B4970) decides: == 2 ->
	//  marker 0x12 on the Cache264 node, its params[0x50] = 2,
	//  send -13 (null) to the Cache254 node, gate on 4;
	//  otherwise send -10 {0} to the Cache25C node, gate on 5.
	//  Sleep tail: state 9 + SetSleepTime (-1, false)
	//  (@0x48F2E0). States 9/10 gate on 10 into that tail. No
	//  frame drop (@0x48E470 only); any other state pops.
	static void Handler_5B46B0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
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
		if (state < 0 || state > 10)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1:
			goto Gate1;
		case 2:
			goto Gate2Flow;
		case 3:
			goto Gate3Flow;
		case 4:
			goto Gate4Flow;
		case 5:
			goto Gate5Flow;
		case 6:
			goto Gate6;
		case 7:
			goto Gate7;
		case 8:
			goto Gate8;
		case 9:
		case 10:
			if (!gate(10))
				return;
			goto SleepTail;
		case 0:
			break;
		}
		// State 0 body.
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24))
			target->TriggerGlobalScript(0x1ee, nullptr);
	Gate1:
		if (!gate(1))
			return;
		if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x28) == 0)
		{
			if ((int)ParamWord(ParamNode(CacheScriptNode, 0x25c), 0x38) < 0)
			{
				uint32_t buf[2] = { 0, 0 };
				SendScript(ParamNode(node, 0x118), -36, buf);
				goto Gate2Flow;
			}
			// Cache25C params[0x38] >= 0 section.
			if (Node* const target25c = ParamNode(CacheScriptNode, 0x25c))
				target25c->_86B4B0(4);
			{
				Node* const cache25c = ParamNode(CacheScriptNode, 0x25c);
				const int index = (int)ParamWord(cache25c, 0x38);
				const uint32_t listWord = ParamWord(cache25c, 0x1c);
				uint32_t elemPlus8 = 0;
				DataType* const listType = (DataType*)GlobalScriptsArray[290];
				const int stride = listType ? *(const int*)((const char*)listType + 0x24) : 0;
				if (listWord && stride > 0 && index >= 0 && listWord >= 0x1000000)
				{
					const auto* list = reinterpret_cast<const std::vector<char>*>((uintptr_t)listWord);
					const size_t off = (size_t)index * (size_t)stride * 4;
					if (off + 12 <= list->size())
						elemPlus8 = *(const uint32_t*)(list->data() + off + 8);
				}
				if (elemPlus8 == 2)
				{
					Node* const cache264 = ParamNode(CacheScriptNode, 0x264);
					if (cache264)
						cache264->_86B4B0(0x12);
					SetParamWord(cache264, 0x50, 2);
					SendScript(ParamNode(CacheScriptNode, 0x254), -13, nullptr);
					goto Gate4Flow;
				}
				{
					uint32_t buf[1] = { 0 };
					SendScript(cache25c, -10, buf);
				}
				goto Gate5Flow;
			}
		}
		goto SecElse;
	Gate2Flow:
		if (!gate(2))
			return;
		SendScript(ParamNode(CacheScriptNode, 0x254), -15, nullptr);
	Gate3Flow:
		if (!gate(3))
			return;
		goto SleepTail;
	Gate4Flow:
		if (!gate(4))
			return;
		goto SleepTail;
	Gate5Flow:
		if (!gate(5))
			return;
		goto SleepTail;
		// Cache254 params[0x28] != 0 section (@0x5B4843).
	SecElse:
		{
			uint32_t buf[2] = { 0, 0 };
			SendScript(ParamNode(node, 0x118), -36, buf);
		}
	Gate6:
		if (!gate(6))
			return;
		if (node)
			node->_86B4B0(0x3f);
		SetParamWord(node, 0x140, 4);
		SendScript(ParamNode(CacheScriptNode, 0x254), -15, nullptr);
	Gate7:
		if (!gate(7))
			return;
		if (node)
			node->TriggerGlobalScript(0x35f, nullptr);
	Gate8:
		if (!gate(8))
			return;
	SleepTail:
		thread->SetCurrentStackState(9);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Handler native @0X5B4D10: 1 method(s), 1 local(s). Purpose:
	//  random-send chain. No AdjustStackSize in native. State 0
	//  sends -5 (null) (@0x869E60) to the params[0x128] node.
	//  Gate 1, then send -22 (null) to the params[0x130] node.
	//  Gate 2 draws rf = Rand_number (tBuiltin @0x484FA0): when
	//  rf < 0.5 send -52 {2, 0.0f, zeroVec} and gate on 3,
	//  otherwise send -52 {3, 0.0f, zeroVec} (zeroVec from
	//  GetZeroVector @0x487F70) and gate on 4, both to the
	//  params[0x130] node. The shared section journals marker
	//  0x3F here, stores 6 to params[0x140], then checks the
	//  params[0x118] node's params[0x6C]: 0xC/0x11 with a
	//  non-zero params[0x5C/0x60/0x64] vector, or any other value
	//  with |params[0x5C]| > 0.01 ([0x9B342C]), calls
	//  StoreMethodInformation (@0x48CDF0) to Handler_5AD2D0 and
	//  gates on 5 (first branch) / 6 (second). The tail sets
	//  state 7 and the frame-wait (+1 frame). States 7/8 enter
	//  at gate 8 into the shared section. No frame drop
	//  (@0x48E470 only); any other state pops.
	static void Handler_5B4D10(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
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
		if (state < 0 || state > 8)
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
			goto Gate4;
		case 5:
			goto Gate5;
		case 6:
			goto Gate6;
		case 7:
		case 8:
			if (!gate(8))
				return;
			goto Lab;
		case 0:
			break;
		}
		// State 0 body.
		SendScript(ParamNode(node, 0x128), -5, nullptr);
	Gate1:
		if (!gate(1))
			return;
		SendScript(ParamNode(node, 0x130), -22, nullptr);
	Gate2:
		if (!gate(2))
			return;
		{
			float rf = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&rf);
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			const uint32_t mode = (rf < 0.5f) ? 2 : 3;
			uint32_t buf[5] = {
				mode,
				0,
				*reinterpret_cast<const uint32_t*>(&zeroVec.x),
				*reinterpret_cast<const uint32_t*>(&zeroVec.y),
				*reinterpret_cast<const uint32_t*>(&zeroVec.z),
			};
			SendScript(ParamNode(node, 0x130), -52, buf);
			if (state == 3 || (state != 4 && rf < 0.5f))
			{
				if (!gate(3))
					return;
			}
			else if (rf >= 0.5f)
			{
				if (!gate(4))
					return;
			}
		}
		if (node)
			node->_86B4B0(0x3f);
		SetParamWord(node, 0x140, 6);
		goto Lab;
	Gate3:
		// Native state 3 enters after the send, at gate 3.
		if (!gate(3))
			return;
		if (node)
			node->_86B4B0(0x3f);
		SetParamWord(node, 0x140, 6);
		goto Lab;
	Gate4:
		if (!gate(4))
			return;
		if (node)
			node->_86B4B0(0x3f);
		SetParamWord(node, 0x140, 6);
		goto Lab;
	Lab:
		{
			const float vx = paramFloat(node, 0x5c);
			const float vy = paramFloat(node, 0x60);
			const float vz = paramFloat(node, 0x64);
			const uint32_t stance = ParamWord(ParamNode(node, 0x118), 0x6c);
			if (stance == 0xc || stance == 0x11)
			{
				if (0.0f < vx * vx + vy * vy + vz * vz)
				{
					thread->StoreMethodInformation(&Handler_5B4D10, -1, &Handler_5AD2D0,
					                               node,
					                               (Scriptbaked*)GlobalScriptsArray[59]);
					goto Gate5;
				}
				goto Tail7;
			}
			if (0.01f < (vx < 0.0f ? -vx : vx))
			{
				thread->StoreMethodInformation(&Handler_5B4D10, -1, &Handler_5AD2D0,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[59]);
				goto Gate6;
			}
		}
		goto Tail7;
	Gate5:
		if (!gate(5))
			return;
		goto Tail7;
	Gate6:
		if (!gate(6))
			return;
	Tail7:
		thread->SetCurrentStackState(7);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Handler native @0X5B5230: 5 method(s), 1 local(s). Purpose:
	//  stance-kick chain. No AdjustStackSize in native. State 0
	//  journals marker 0x3F on this node, stores 4 to
	//  params[0x140], fires TriggerGlobalScript(0x3E4, null)
	//  (@0x86A340) on the Cache264 params[0x10] node. Gate 2 then
	//  journals marker 0x1A on the params[0x118] node, clears its
	//  params[0xA8] and sends -21 (null) (@0x869E60) to the
	//  params[0x120] node. Gate 3 sets state 4 and pushes
	//  Handler_5B4D10 (native PushToCallStack @0x48E700, script
	//  [0xA3B890] = GlobalScriptsArray[59]). State 1 pops
	//  directly; states 4/5 gate on 5 into the pop (@0x48E470, no
	//  frame drop); any other state pops.
	static void Handler_5B5230(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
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
		if (state < 0 || state > 5)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 2:
			goto Gate2;
		case 3:
			goto Gate3;
		case 4:
		case 5:
			if (!gate(5))
				return;
			popTail();
			return;
		case 1:
			popTail();
			return;
		case 0:
			break;
		}
		// State 0 body.
		if (node)
			node->_86B4B0(0x3f);
		SetParamWord(node, 0x140, 4);
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
			target->TriggerGlobalScript(0x3e4, nullptr);
	Gate2:
		if (!gate(2))
			return;
		if (Node* const target118 = ParamNode(node, 0x118))
			target118->_86B4B0(0x1a);
		SetParamWord(ParamNode(node, 0x118), 0xa8, 0);
		SendScript(ParamNode(node, 0x120), -21, nullptr);
	Gate3:
		if (!gate(3))
			return;
		thread->SetCurrentStackState(4);
		thread->PushToCallStack(&Handler_5B4D10, 0, node, nullptr);
	}

	//  Handler native @0X5B54A0: 1 method(s), 1 local(s). Purpose:
	//  weight-reset chain. No AdjustStackSize in native. State 0
	//  sends -8 {0} (@0x869E60) to the parent node's params[0x5C]
	//  node (native node+0x40 = parent). Gate 2 journals marker
	//  0x3F on this node, stores 0x15 to params[0x140] and fires
	//  TriggerGlobalScript(0x3E4, null) (@0x86A340) on the
	//  Cache264 params[0x10] node. Gate 3, then send -2 (null) to
	//  the params[0x12C] node. Gate 4: AnimLayer::SetWeight(0)
	//  (@0x5AB060) on the params[0x130] node; marker 0x26 here,
	//  params[0xDC] = Cache274 params[0x04] word, send -52 (null)
	//  to the params[0x118] node. Gate 5 (states 6/7 gate on 7):
	//  when the params[0x118] node's params[0x6C] == 0x15, reset
	//  that weight again when Cache274 params[0x04]-params[0xDC]
	//  < 0x1E, then set state 6 and the frame-wait tail (+1 frame).
	//  Otherwise send -21 (null) to the params[0x120] node, gate
	//  on 8, StoreMethodInformation (@0x48CDF0) to
	//  Handler_5B5230 and gate on 9 into the pop (@0x48E470, no
	//  frame drop). State 1 and any other state pop.
	static void Handler_5B54A0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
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
		auto setWeightZero130 = [&]() {
			if (Node* const target130 = ParamNode(node, 0x130))
			{
				if (auto* const anim = dynamic_cast<AnimLayer*>(target130))
					anim->SetWeight(0.0f); //  native @5AB060
			}
		};
		if (state < 0 || state > 9)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 2:
			goto Gate2;
		case 3:
			goto Gate3;
		case 4:
			goto Gate4;
		case 5:
			goto Gate5;
		case 6:
		case 7:
			if (!gate(7))
				return;
			goto Sec118;
		case 8:
			goto Gate8;
		case 9:
			gateTail(9);
			return;
		case 1:
			popTail();
			return;
		case 0:
			break;
		}
		// State 0 body.
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			uint32_t buf[1] = { 0 };
			SendScript(ParamNode(parent, 0x5c), -8, buf);
		}
	Gate2:
		if (!gate(2))
			return;
		if (node)
			node->_86B4B0(0x3f);
		SetParamWord(node, 0x140, 0x15);
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
			target->TriggerGlobalScript(0x3e4, nullptr);
	Gate3:
		if (!gate(3))
			return;
		SendScript(ParamNode(node, 0x12c), -2, nullptr);
	Gate4:
		if (!gate(4))
			return;
		setWeightZero130();
		{
			const uint32_t cacheWord = ParamWord(ParamNode(CacheScriptNode, 0x274), 4);
			if (node)
				node->_86B4B0(0x26);
			SetParamWord(node, 0xdc, cacheWord);
		}
		SendScript(ParamNode(node, 0x118), -52, nullptr);
	Gate5:
		if (!gate(5))
			return;
	Sec118:
		if (ParamWord(ParamNode(node, 0x118), 0x6c) == 0x15)
			goto FrameTail;
		SendScript(ParamNode(node, 0x120), -21, nullptr);
	Gate8:
		if (!gate(8))
			return;
		thread->StoreMethodInformation(&Handler_5B54A0, -1, &Handler_5B5230,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		if (!gate(9))
			return;
		popTail();
		return;
	FrameTail:
		{
			const int diff = (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 4) - (int)ParamWord(node, 0xdc);
			if (diff < 0x1e)
				setWeightZero130();
		}
		thread->SetCurrentStackState(6);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Handler native @0X5B5950: 7 method(s), 1 local(s),
	//  AdjustStackSize(1). Purpose: stance-pair setup. State 0
	//  adjusts the 1-word frame and sends -85 {0} (@0x869E60) to
	//  the params[0x118] node. Gate 2 journals marker 5 on this
	//  node, stores 15.0f ([0x9BEE9C]) to params[0x28], marker 7,
	//  75.0f ([0x9BF1F4]) to params[0x30]; when the Cache node's
	//  params[0xA8] == 2 it runs Helper_5AC6D0 (thread, &0-word;
	//  CurrentScriptNode = this node) and gates on 3. Either way
	//  local slot 0 is cleared, state is set to 4 and
	//  Handler_5B5230 is pushed (PushToCallStack @0x48E700, script
	//  [0xA3B890] = GlobalScriptsArray[59]). State 1 pops directly
	//  (1-word frame drop + @0x48E470); states 4/5 gate on 5 and
	//  6/7 on 7 into that pop (result 1 = stay); other states pop.
	static void Handler_5B5950(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		bool helperRan = false;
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
		case 2:
			goto Gate2;
		case 3:
			goto Gate3Check;
		case 4:
		case 5:
			if (gate(5))
				goto Push5230;
			return;
		case 6:
		case 7:
			gateTail(7);
			return;
		case 1:
			popTail();
			return;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(1);
		{
			uint32_t buf[1] = { 0 };
			SendScript(ParamNode(node, 0x118), -85, buf);
		}
	Gate2:
		if (!gate(2))
			return;
		if (node)
			node->_86B4B0(5);
		{
			const float fifteen = 15.0f;
			SetParamWord(node, 0x28, *reinterpret_cast<const uint32_t*>(&fifteen));
		}
		if (node)
			node->_86B4B0(7);
		{
			const float seventyFive = 75.0f;
			SetParamWord(node, 0x30, *reinterpret_cast<const uint32_t*>(&seventyFive));
		}
		if (ParamWord(CacheScriptNode, 0xa8) == 2)
		{
			uint32_t word = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_5AC6D0(thread, &word);
			helperRan = true;
		}
	Gate3Check:
		if (state == 3 || helperRan)
		{
			if (!gate(3))
				return;
		}
		thread->CurrentLocalSlot(0) = 0;
		goto Push5230;
	Push5230:
		thread->SetCurrentStackState(4);
		thread->PushToCallStack(&Handler_5B5230, 0, node, nullptr);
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

	//  Handler native @0X5B89A0: 1 method(s), 1 local(s). Purpose:
	//  kick-off thread. No AdjustStackSize in native. State 0 sets
	//  the CURRENT element's state to 1, then pushes Handler_5B6E10
	//  with that element's node (script [0xA3B890] =
	//  GlobalScriptsArray[59]). States 1/2 gate on 2 (result -1
	//  pops, result 1 stays); the shared tail sets state 3 and
	//  sleeps -1 via SetSleepTime (@0x48F2E0). States 3/4 gate on 4
	//  (result -1 or 0 pops, result 1 stays, no saved callstack
	//  pops); any other state pops. No frame drop (@0x48E470 only).
	//  Deviation kept: the former port pushed Handler_5B89A0
	//  itself, which re-entered case 0 forever and hung
	//  Scene::Start's 0x13B broadcast before the title/menu; it
	//  also wrote state 1 to the NEW element after the push,
	//  skipping the callee's case 0. Both are avoided here.
	static void Handler_5B89A0(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state == 0)
		{
			auto* const current = thread->GetCurrentStackElement();
			current->m_Current = 1;
			Node* const currentNode = current->m_NodePtr;
			thread->PushToCallStack(&Handler_5B6E10, 0, currentNode, nullptr);
			return;
		}
		if (state == 1 || state == 2)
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
			thread->SetCurrentStackState(3);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		if (state == 3 || state == 4)
		{
			if (!thread->HasSavedCallStack())
			{
				popTail();
				return;
			}
			const int result = thread->PopFromStackAndSetCurrent(4);
			if (result == 1)
				return;
			popTail();
			return;
		}
		popTail();
	}

	//  Paired method states (native addresses in names), each
	//  with its native body and DecreaseStateMessageCount
	//  (@0x48CD50) tail; audit complete (see header note above
	//  the thread handlers).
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
	// Native 0x5ACE90 (method id 0x13C, thread Handler_5ACE10),
	// 0x5ACE90-0x5AD056 call Decrease/ret (objdump). Purpose: refresh
	// seven node-word params through Helper_629490 (pair[1] = current
	// word, CurrentScriptNode set to the Common node, result stored
	// back): offsets/markers 0x108/0x31, 0xCC/0x24, 0xBC/0x20,
	// 0x24/4, 0x88/0x17, 0x8C/0x18, 0x90/0x19. Each store is followed by
	// a saved-callstack bail to Decrease. Decrease tail.
	static void State_5ACE90(ScriptThread* thread, void*)
	{
	Node* const node = ScriptThread::CurrentScriptNode;
	struct Step { int off; uint32_t marker; };
	const Step steps[] = {
		{ 0x108, 0x31 }, { 0xcc, 0x24 }, { 0xbc, 0x20 }, { 0x24, 4 },
		{ 0x88, 0x17 }, { 0x8c, 0x18 }, { 0x90, 0x19 },
	};
	for (const Step& step : steps)
	{
		uint32_t pair[2] = { 0, ParamWord(node, step.off) };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_629490(thread, pair);
		if (node)
			node->_86B4B0(step.marker);
		SetParamWord(node, step.off, pair[0]);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
	}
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
	// Native 0x5B6900 (method id 0x176, thread Handler_5B1C30),
	// 0x5B6900-0x5B6B38 call Decrease/ret (objdump). Purpose: teardown
	// chain. Send -35 (null) to the params[0x24] node's params[0x4C]
	// node; when that node's params[0x54] is set send -25 (null) to it
	// (saved bail). Send -17 {params[0x24] word, parent word} to the
	// Cache254 params[0x2C] node; send -35 (null) to params[0x118];
	// marker 4 here and params[0x24] = 0; send -6 {parent word} to the
	// Cache254 params[0x54] node. Markers 0x2A/0x33/0x29 on the
	// params[0x124] node clearing its params[0x144]/[0x1AC]/[0x140];
	// send -11 (null) to it (saved bail). Run Helper_62E110 (Current
	// node = Common) on each set parent params[0x90]/[0x94]/[0x98] word
	// (saved bail each). Send -36 {0,9} to params[0x118] (saved bail);
	// StoreMethodInformation (@0x48CDF0) to Handler_5B5950. Decrease.
	static void State_5B6900(ScriptThread* thread, void*)
	{
	Node* const node = ScriptThread::CurrentScriptNode;
	Node* const parent = node ? node->m_Parent : nullptr;
	Node* const node24 = ParamNode(node, 0x24);
	SendScript(ParamNode(node24, 0x4c), -35, nullptr);
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	if (ParamWord(node24, 0x54) != 0)
	{
		SendScript(ParamNode(node24, 0x54), -25, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
	}
	{
		uint32_t buf[2] = { ParamWord(node, 0x24), (uint32_t)(uintptr_t)parent };
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c), -17, buf);
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	SendScript(ParamNode(node, 0x118), -35, nullptr);
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	if (node)
		node->_86B4B0(4);
	SetParamWord(node, 0x24, 0);
	{
		uint32_t buf[1] = { (uint32_t)(uintptr_t)parent };
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x54), -6, buf);
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	Node* const target124 = ParamNode(node, 0x124);
	if (target124)
		target124->_86B4B0(0x2a);
	SetParamWord(target124, 0x144, 0);
	if (target124)
		target124->_86B4B0(0x33);
	SetParamWord(target124, 0x1ac, 0);
	if (target124)
		target124->_86B4B0(0x29);
	SetParamWord(target124, 0x140, 0);
	SendScript(target124, -11, nullptr);
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	for (int off : { 0x90, 0x94, 0x98 })
	{
		if (ParamWord(parent, off) != 0)
		{
			int slotWord = (int)ParamWord(parent, off);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slotWord);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
	}
	{
		uint32_t buf[2] = { 0, 9 };
		SendScript(ParamNode(node, 0x118), -36, buf);
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	thread->StoreMethodInformation(&Handler_5B1C30, -1, &Handler_5B5950,
	                               node,
	                               (Scriptbaked*)GlobalScriptsArray[59]);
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
	// Native 0x5B34F0 (method id 0x21E, thread Handler_5B6E10),
	// 0x5B34F0-0x5B3688 ret (objdump; two Decrease tails). Purpose:
	// args {a0, a1, a2}. When a0 == 9 and a1 == 1: poll prop 0xF on the
	// a2 node, journal marker 0xF on it, FindNode_Impl (@0x88EB60) on it
	// with the poll word as the name pointer, then send -8 {a2, found,
	// 0.25f, 0.25f, 0.5f} to the Cache260 params[0x14] node (saved bail
	// -> Decrease). When a0 == 9 and a1 == 0: send the same buffer with
	// found = 0 to that node, Decrease. Otherwise: journal markers
	// 0x14/0x15/0x16 on the params[0x118] node storing a0/a1/a2 at its
	// params[0x88]/[0x8C]/[0x90], send -60 (null) to it. Decrease tail.
	static void State_5B34F0(ScriptThread* thread, void* args)
	{
	Node* const node = ScriptThread::CurrentScriptNode;
	const uint32_t* const argWords = (const uint32_t*)args;
	const uint32_t a0 = argWords ? argWords[0] : 0;
	const uint32_t a1 = argWords ? argWords[1] : 0;
	const uint32_t a2 = argWords ? argWords[2] : 0;
	if (a0 == 9)
	{
		if (a1 == 1)
		{
			Node* const argNode = (Node*)(uintptr_t)a2;
			uint32_t pollWord = 0;
			PollEntityProp_869E80(argNode, 0xf, pollWord);
			if (argNode)
				argNode->_86B4B0(0xf);
			int findBuf[2] = { 0, (int)pollWord };
			if (argNode && IsRegisteredNode(argNode))
				argNode->FindNode_Impl(findBuf);
			const uint32_t found = (uint32_t)findBuf[0];
			const float quarter = 0.25f;
			const float half = 0.5f;
			uint32_t buf[5] = {
				a2,
				found,
				*reinterpret_cast<const uint32_t*>(&quarter),
				*reinterpret_cast<const uint32_t*>(&quarter),
				*reinterpret_cast<const uint32_t*>(&half),
			};
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -8, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (a1 == 0)
		{
			const float quarter = 0.25f;
			const float half = 0.5f;
			uint32_t buf[5] = {
				a2,
				0,
				*reinterpret_cast<const uint32_t*>(&quarter),
				*reinterpret_cast<const uint32_t*>(&quarter),
				*reinterpret_cast<const uint32_t*>(&half),
			};
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -8, buf);
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->DecreaseStateMessageCount();
		return;
	}
	Node* const target118 = ParamNode(node, 0x118);
	if (target118)
		target118->_86B4B0(0x14);
	SetParamWord(target118, 0x88, a0);
	if (target118)
		target118->_86B4B0(0x15);
	SetParamWord(target118, 0x8c, a1);
	if (target118)
		target118->_86B4B0(0x16);
	SetParamWord(target118, 0x90, a2);
	SendScript(target118, -60, nullptr);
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
	// Native 0x5B4020 (method id 0x3E8, thread Handler_5B3690),
	// 0x5B4020-0x5B467B call Decrease/ret (objdump). Purpose: per-frame
	// stance timer/rotation. Args {dt, flag} floats. Slot 6 += dt
	// clamped to [0,8]; slot 15 = 1.0f. When flag != 0: slot 13 += dt,
	// capped at 1.5. (The slot16 branch for slot6 > 8 is dead after the
	// clamp; kept literal.) Rotate the slots 8-11 quat by
	// cos/sin(dt*0.4*-0.5) (Helper_4659A0/Helper_465AA0) and normalize
	// it. Slot 17 = min(slot13, 1.0). Slot 12 = params[0x128] float
	// [0x78] - slot6*0.4 + slot17*3.0, floor -1.6. Slot 18 =
	// params128[0x74] - slot15*slot13. Sends to the params[0x128]
	// node, each gated on no saved callstack: -11 {slots 8-11 quat, 2},
	// -7 {slot12 word, 2}, -20 {slot18 word, 2}, -13 (null); then -15
	// {RealTimePassed (@A3DCC0)} to the Cache260 params[0x14] node and
	// -10 {RealTimePassed} to the Cache260 params[0xC] node (saved
	// bail). Finally slot 0 = slot 6 when unsaved. Decrease tail.
	static void State_5B4020(ScriptThread* thread, void* args)
	{
	Node* const node = ScriptThread::CurrentScriptNode;
	const float* const argFloats = (const float*)args;
	const float dt = argFloats ? argFloats[0] : 0.0f;
	const float flag = argFloats ? argFloats[1] : 0.0f;
	auto slotF = [&](const int index) -> float& {
		return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
	};
	auto paramFloat = [&](Node* n, const int off) -> float {
		const uint32_t bits = ParamWord(n, off);
		float f;
		std::memcpy(&f, &bits, sizeof(f));
		return f;
	};
	float t = slotF(6) + dt;
	slotF(6) = t;
	if (t < 0.0f)
		t = 0.0f;
	else if (t > 8.0f)
		t = 8.0f;
	slotF(6) = t;
	slotF(15) = 1.0f;
	if (flag != 0.0f)
	{
		float v = slotF(13) + dt;
		slotF(13) = v;
		if (v > 1.5f)
			slotF(13) = 1.5f;
	}
	if (slotF(6) > 8.0f)
	{
		float v = (slotF(6) - 8.0f) * 0.06f;
		slotF(16) = v;
		if (v > 0.4f)
			slotF(16) = 0.4f;
		slotF(15) = 1.0f - slotF(16);
	}
	{
		const float a = slotF(8);
		const float b = slotF(9);
		const float c = slotF(10);
		const float d = slotF(11);
		const float angle = dt * 0.4f * -0.5f;
		const float cosT = Helper_4659A0(angle);
		const float sinT = Helper_465AA0(angle);
		slotF(8) = a * cosT - c * sinT;
		slotF(9) = b * cosT + d * sinT;
		slotF(10) = c * cosT + a * sinT;
		slotF(11) = d * cosT - b * sinT;
		const float inv = 1.0f / sqrtf(slotF(8) * slotF(8) + slotF(9) * slotF(9) +
		                               slotF(10) * slotF(10) + slotF(11) * slotF(11));
		slotF(8) *= inv;
		slotF(9) *= inv;
		slotF(10) *= inv;
		slotF(11) *= inv;
	}
	slotF(17) = slotF(13);
	if (slotF(13) > 1.0f)
		slotF(17) = 1.0f;
	Node* const target128 = ParamNode(node, 0x128);
	slotF(12) = (paramFloat(target128, 0x78) - slotF(6) * 0.4f) + slotF(17) * 3.0f;
	if (slotF(12) > -1.6f)
		thread->CurrentLocalSlot(12) = (int)0xbfcccccd;
	slotF(18) = paramFloat(target128, 0x74) - slotF(15) * slotF(13);
	{
		uint32_t buf[5] = {
			(uint32_t)thread->CurrentLocalSlot(8),
			(uint32_t)thread->CurrentLocalSlot(9),
			(uint32_t)thread->CurrentLocalSlot(10),
			(uint32_t)thread->CurrentLocalSlot(11),
			2,
		};
		SendScript(target128, -11, buf);
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	{
		uint32_t buf[2] = { (uint32_t)thread->CurrentLocalSlot(12), 2 };
		SendScript(target128, -7, buf);
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	{
		uint32_t buf[2] = { (uint32_t)thread->CurrentLocalSlot(18), 2 };
		SendScript(target128, -20, buf);
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	SendScript(target128, -13, nullptr);
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	{
		const float rt = Scene::RealTimePassed;
		uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&rt) };
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -15, buf);
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	{
		const float rt = Scene::RealTimePassed;
		uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&rt) };
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0xc), -10, buf);
	}
	if (!thread->HasSavedCallStack())
		thread->CurrentLocalSlot(0) = thread->CurrentLocalSlot(6);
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
	// Native 0x5B2120 (method id 0x421, thread Handler_5B1C30),
	// 0x5B2120-0x5B2200 jmp Decrease (objdump). Purpose: when thread
	// local slot 1 ([[stack]+4][idx] + 4) is set, set slot 2 = 1; read
	// the subobject word at params[0x24] node's params[0x48] (raw
	// pointer): when its byte at +0x284 is set and the float at +0x2A0
	// is negative, clear slot 2; when slot 2 is set send -87 (null) to
	// the params[0x118] node. Decrease tail.
	static void State_5B2120(ScriptThread* thread, void*)
	{
	Node* const node = ScriptThread::CurrentScriptNode;
	if (thread->CurrentLocalSlot(1) != 0)
	{
		thread->CurrentLocalSlot(2) = 1;
		Node* const node24 = ParamNode(node, 0x24);
		const uint32_t subWord = ParamWord(node24, 0x48);
		if (subWord != 0)
		{
			const char* const sub = (const char*)(uintptr_t)subWord;
			if (sub[0x284] != 0)
			{
				float f;
				std::memcpy(&f, sub + 0x2a0, sizeof(f));
				if (f < 0.0f)
					thread->CurrentLocalSlot(2) = 0;
			}
		}
		if (thread->CurrentLocalSlot(2) != 0)
			SendScript(ParamNode(node, 0x118), -87, nullptr);
	}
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
	// Native 0x5B22A0 (method id 0x425, thread Handler_5B1C30),
	// 0x5B22A0-0x5B27CF call Decrease/ret (objdump). Purpose: args is an
	// out-word pointer receiving thread slot 3 on the normal exits
	// (saved-callstack bails skip the write). Clear slot 3; when the
	// params[0x24] node's params[0x10] is 2/0x19/1, or the params[0x12C]
	// node's params[0x28] is 0, or params[0x24] params[0x70] is 0, write
	// slot 3 and Decrease. Poll IsDisabled (@0x88C8D0) on the
	// params[0x70] node and flag bit 2 (Invisible, mask 0xFFF>>2) of its
	// +0x28 flags word: either set -> write slot 3, Decrease. Trigger
	// GlobalScript(0x4F2, {receiver word, 0}) on the params[0x20]-node's
	// params[0x40] node (saved bail -> Decrease, no write). Marker 0xCF
	// on the Cache params[0x3BC] list node; read prop 0xBCD (@0x86A6A0)
	// on list element [params[0x20] params[0x14]] -> slot 4. When the
	// result is nonzero use it as the trigger receiver; when zero,
	// re-marker 0xCF and read prop 0xBCD on element 0 as the receiver.
	// Build the 14-word buffer {params[0x24] word, params[0x70] word, 6,
	// worldPos.x, worldPos.y+0.75, worldPos.z, zeroVec x3, zeroVec x3,
	// 0, Common params[0xBC] word} (world pos @0x88CA80 of the
	// params[0x70] node; zero vectors @0x487F70) and
	// TriggerGlobalScript(0xD8, buf) on the receiver (saved bail); set
	// slot 3 = 1, write it out. Decrease tail.
	static void State_5B22A0(ScriptThread* thread, void* args)
	{
	Node* const node = ScriptThread::CurrentScriptNode;
	uint32_t* const argWords = (uint32_t*)args;
	auto finishOut = [&]() {
		if (argWords)
			argWords[0] = (uint32_t)thread->CurrentLocalSlot(3);
		thread->DecreaseStateMessageCount();
	};
	auto bailNoWrite = [&]() {
		thread->DecreaseStateMessageCount();
	};
	auto listElem = [&](uint32_t listWord, int index) -> uint32_t {
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		const int elemSize = listType ? (int)listType->Size : 0;
		if (!listWord || elemSize <= 0 || index < 0)
			return 0;
		const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
		if (!data)
			return 0;
		return *(const uint32_t*)(data + (size_t)elemSize * (size_t)index);
	};
	thread->CurrentLocalSlot(3) = 0;
	Node* const node24 = ParamNode(node, 0x24);
	const uint32_t mode10 = ParamWord(node24, 0x10);
	if (mode10 == 2 || mode10 == 0x19 || mode10 == 1)
	{
		finishOut();
		return;
	}
	Node* const node12c = ParamNode(node, 0x12c);
	if (ParamWord(node12c, 0x28) == 0)
	{
		finishOut();
		return;
	}
	Node* const node70 = ParamNode(node24, 0x70);
	if (ParamWord(node24, 0x70) == 0 || !node70)
	{
		finishOut();
		return;
	}
	bool disabled = false;
	node70->IsDisabled(&disabled);
	const bool invisibleBit = ((node70->m_Flags.m_Flags & 0xfff) >> 2 & 1) != 0;
	if (disabled || invisibleBit)
	{
		finishOut();
		return;
	}
	Node* const node20 = ParamNode(node12c, 0x20);
	Node* const trig4F2 = ParamNode(node20, 0x40);
	{
		uint32_t buf[2] = { (uint32_t)(uintptr_t)trig4F2, 0 };
		if (trig4F2)
			trig4F2->TriggerGlobalScript(0x4f2, buf);
	}
	if (thread->HasSavedCallStack())
	{
		bailNoWrite();
		return;
	}
	const uint32_t list3BCWord = ParamWord(CacheScriptNode, 0x3bc);
	Node* const list3BCNode = (Node*)(uintptr_t)list3BCWord;
	uint32_t trigReceiver = 0;
	bool haveReceiver = false;
	if (list3BCNode)
		list3BCNode->_86B4B0(0xcf);
	{
		const uint32_t elemWord = listElem(list3BCWord, (int)ParamWord(node20, 0x14));
		Node* const elemNode = (Node*)(uintptr_t)elemWord;
		uint32_t propWord = 0;
		if (elemNode)
			elemNode->GetScriptEntityPropertyValue(0xbcd, (uint8_t*)&propWord);
		thread->CurrentLocalSlot(4) = (int)propWord;
		if (propWord != 0)
		{
			trigReceiver = propWord;
			haveReceiver = true;
		}
	}
	if (!haveReceiver)
	{
		if (list3BCNode)
			list3BCNode->_86B4B0(0xcf);
		const uint32_t elemWord = listElem(list3BCWord, 0);
		Node* const elemNode = (Node*)(uintptr_t)elemWord;
		uint32_t propWord = 0;
		if (elemNode)
			elemNode->GetScriptEntityPropertyValue(0xbcd, (uint8_t*)&propWord);
		trigReceiver = propWord;
	}
	Vector4f wpos(0.0f, 0.0f, 0.0f, 0.0f);
	if (node70)
		node70->GetWorldPos(wpos);
	Vector4f zeroVec1(0.0f, 0.0f, 0.0f, 0.0f);
	Vector4f zeroVec2(0.0f, 0.0f, 0.0f, 0.0f);
	if (tBuiltin)
	{
		tBuiltin->GetZeroVector(zeroVec1);
		tBuiltin->GetZeroVector(zeroVec2);
	}
	const float wyPlus = wpos.y + 0.75f;
	uint32_t buf[14] = {
		ParamWord(node, 0x24),
		ParamWord(node24, 0x70),
		6,
		*reinterpret_cast<const uint32_t*>(&wpos.x),
		*reinterpret_cast<const uint32_t*>(&wyPlus),
		*reinterpret_cast<const uint32_t*>(&wpos.z),
		*reinterpret_cast<const uint32_t*>(&zeroVec1.x),
		*reinterpret_cast<const uint32_t*>(&zeroVec1.y),
		*reinterpret_cast<const uint32_t*>(&zeroVec1.z),
		*reinterpret_cast<const uint32_t*>(&zeroVec2.x),
		*reinterpret_cast<const uint32_t*>(&zeroVec2.y),
		*reinterpret_cast<const uint32_t*>(&zeroVec2.z),
		0,
		ParamWord(CommonScriptNode, 0xbc),
	};
	{
		Node* const receiver = (Node*)(uintptr_t)trigReceiver;
		if (receiver)
			receiver->TriggerGlobalScript(0xd8, buf);
	}
	if (thread->HasSavedCallStack())
	{
		bailNoWrite();
		return;
	}
	thread->CurrentLocalSlot(3) = 1;
	finishOut();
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
	// Native 0x5B6B50 (method id 0x51C, thread Handler_5B2DB0),
	// 0x5B6B50-0x5B6DFB call Decrease/ret (objdump). Purpose: unfreeze
	// reset. Run Helper_62F020 on the parent params[0x50] word
	// (CurrentScriptNode = Common; saved bail); clear bits 24/25 of the
	// thread-flags word (+0x34) via m_ScriptData->m_ScriptThread on the
	// params[0x124]/[0x120]/[0x12C] nodes; send -37 (null) to the
	// params[0x12C] node (saved bail); marker 0x2E on the parent and
	// its params[0xD0] = 0; SetIsFrozen(false) (@0x5AB010,
	// Character::SetIsFrozen) on the parent params[0x50] node. When
	// parent params[0x34] == 1: snapshot that node's world pos
	// (@0x88CA80) into thread slots 0-2 (saved bail), SetPos
	// (@0x88D6C0) the zero vector (GetZeroVector @0x487F70, w = 0) and
	// SetOrient (@0x88DB20) identity on it, send -19 {slot0..2 words}
	// to the params[0x118] node (saved bail). Else SetPos the all-zero
	// .rdata vector and SetOrient identity on it. StoreMethodInformation
	// (@0x48CDF0) to Handler_5B5950. Decrease tail.
	static void State_5B6B50(ScriptThread* thread, void*)
	{
	Node* const node = ScriptThread::CurrentScriptNode;
	Node* const parent = node ? node->m_Parent : nullptr;
	{
		int pair[2] = { (int)ParamWord(parent, 0x50), 0 };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62F020(thread, pair);
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	for (int off : { 0x124, 0x120, 0x12c })
	{
		Node* const link = ParamNode(node, off);
		if (link && link->m_ScriptData && link->m_ScriptData->m_ScriptThread)
		{
			uint32_t* const flagWord = (uint32_t*)((char*)link->m_ScriptData->m_ScriptThread + 0x34);
			*flagWord &= 0xf3ffffff;
		}
	}
	SendScript(ParamNode(node, 0x12c), -37, nullptr);
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	if (parent)
		parent->_86B4B0(0x2e);
	SetParamWord(parent, 0xd0, 0);
	Node* const target50 = ParamNode(parent, 0x50);
	if (target50)
	{
		if (auto* const character = dynamic_cast<Character*>(target50))
			character->SetIsFrozen(false);
	}
	auto identityOrient = [&]() {
		const float q[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
		Orientation orient{};
		std::memcpy(&orient, q, sizeof(q));
		if (target50)
			target50->SetOrient(orient);
	};
	if (ParamWord(parent, 0x34) == 1)
	{
		Vector4f wpos(0.0f, 0.0f, 0.0f, 0.0f);
		if (target50)
			target50->GetWorldPos(wpos);
		float comps[4];
		std::memcpy(comps, &wpos, sizeof(comps));
		thread->CurrentLocalSlot(0) = (int)*reinterpret_cast<const uint32_t*>(&comps[0]);
		thread->CurrentLocalSlot(1) = (int)*reinterpret_cast<const uint32_t*>(&comps[1]);
		thread->CurrentLocalSlot(2) = (int)*reinterpret_cast<const uint32_t*>(&comps[2]);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
		if (tBuiltin)
			tBuiltin->GetZeroVector(zeroVec);
		Vector4f pos(zeroVec.x, zeroVec.y, zeroVec.z, 0.0f);
		if (target50)
			target50->SetPos(pos);
		identityOrient();
		uint32_t buf[3] = {
			(uint32_t)thread->CurrentLocalSlot(0),
			(uint32_t)thread->CurrentLocalSlot(1),
			(uint32_t)thread->CurrentLocalSlot(2),
		};
		SendScript(ParamNode(node, 0x118), -19, buf);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
	}
	else
	{
		Vector4f pos(0.0f, 0.0f, 0.0f, 0.0f);
		if (target50)
			target50->SetPos(pos);
		identityOrient();
	}
	thread->StoreMethodInformation(&Handler_5B2DB0, -1, &Handler_5B5950,
	                               node,
	                               (Scriptbaked*)GlobalScriptsArray[59]);
	thread->DecreaseStateMessageCount();
	}
	// Native 0x5B30F0 (method id 0x524, thread Handler_5B6E10),
	// 0x5B30F0-0x5B34DE call Decrease/ret (objdump). Purpose: target
	// stance probe. Args {a0 node word, a1 float bits}. When
	// float(a1) < 1.5: TriggerGlobalScript(0x166, null) on a0's
	// great-grandparent (parent chain x3; saved bail). Clear slot 4;
	// pick slot 4 by HasPropertyId(Cache params[0xCC]) (@0x86A130):
	// parent of a0 when it has the property, else grandparent, else
	// great-grandparent, else 0. Poll prop 0 (@0x869E80) on slot 4:
	// != 1 clears slot 4. Bail to Decrease when slot 4 is 0, equals
	// params[0x24], or float(a1) < 1.0. Read prop 0x372
	// (@0x86A6A0) on slot 4, TriggerGlobalScript(0x123) on the result
	// node with a result word buffer; bail when that word is 0.
	// slot5 = Cache params[0x4D4] list count ([list+8] / list(entity)
	// Size [GlobalScriptsArray[65]+0x24], sentry State_5D0730 idiom;
	// marker 0x115 on the list node first); bail when <= 0. Scene
	// (GetScene @0x88C570) TriggerScript(0x49,0x4E) into a word buffer
	// -> slot 6 (saved bail). Journal marker 0xF8 on the Cache
	// params[0x460] list node before each compare of slot 6 against
	// list elements 1, 2, 3; no match -> Decrease. Rand_integer
	// (@0x484F80, bound 1000): bail unless params[0x138] delta from
	// Cache274 params[4] exceeds rand+1000. Marker 0x3D on Cache274,
	// params[0x138] = its params[4]; slot7 = Rand_integer(bound
	// slot5); marker 0x115 on the Cache4D4 list; send -15 {list[slot7]
	// via [[list+4]+4 + slot7*elemSize], a0} to the Cache254
	// params[0x3C] node. Decrease tail.
	static void State_5B30F0(ScriptThread* thread, void* args)
	{
	Node* const node = ScriptThread::CurrentScriptNode;
	const uint32_t* const argWords = (const uint32_t*)args;
	const uint32_t arg0 = argWords ? argWords[0] : 0;
	const float arg1f = argWords ? *reinterpret_cast<const float*>(&argWords[1]) : 0.0f;
	auto parentOf = [](Node* n) -> Node* { return n ? n->m_Parent : nullptr; };
	auto paramFloat = [&](Node* n, const int off) -> float {
		const uint32_t bits = ParamWord(n, off);
		float f;
		std::memcpy(&f, &bits, sizeof(f));
		return f;
	};
	auto hasPropCacheCC = [&](Node* n) -> bool {
		int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
		if (n && n->m_ScriptEntity)
			n->HasPropertyId(ga);
		return ga[0] != 0;
	};
	auto listElem = [&](uint32_t listWord, int index) -> uint32_t {
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		const int elemSize = listType ? (int)listType->Size : 0;
		if (!listWord || elemSize <= 0 || index < 0)
			return 0;
		const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
		if (!data)
			return 0;
		return *(const uint32_t*)(data + (size_t)elemSize * (size_t)index);
	};
	Node* const arg0Node = (Node*)(uintptr_t)arg0;
	if (arg1f < 1.5f)
	{
		Node* const ggParent = parentOf(parentOf(parentOf(arg0Node)));
		if (ggParent)
			ggParent->TriggerGlobalScript(0x166, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
	}
	thread->CurrentLocalSlot(4) = 0;
	Node* const argParent = parentOf(arg0Node);
	const Node* const argGrand = parentOf(argParent);
	const Node* const argGreat = parentOf(const_cast<Node*>(argGrand));
	if (hasPropCacheCC(argParent))
		thread->CurrentLocalSlot(4) = (int)(uintptr_t)argParent;
	else if (hasPropCacheCC(const_cast<Node*>(argGrand)))
		thread->CurrentLocalSlot(4) = (int)(uintptr_t)argGrand;
	else if (hasPropCacheCC(const_cast<Node*>(argGreat)))
		thread->CurrentLocalSlot(4) = (int)(uintptr_t)argGreat;
	if (thread->CurrentLocalSlot(4) != 0)
	{
		Node* const slot4Node = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(4);
		uint32_t poll = 0;
		PollEntityProp_869E80(slot4Node, 0, poll);
		if (poll != 1)
			thread->CurrentLocalSlot(4) = 0;
	}
	{
		const uint32_t slot4Word = (uint32_t)thread->CurrentLocalSlot(4);
		if (slot4Word == 0 || slot4Word == ParamWord(node, 0x24) || arg1f < 1.0f)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
	}
	Node* const slot4Node = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(4);
	uint32_t prop372 = 0;
	if (slot4Node)
		slot4Node->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372);
	uint32_t trigWord = 0;
	{
		Node* const trigNode = (Node*)(uintptr_t)prop372;
		if (trigNode)
			trigNode->TriggerGlobalScript(0x123, &trigWord);
	}
	if (trigWord == 0)
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	const uint32_t list4D4Word = ParamWord(CacheScriptNode, 0x4d4);
	{
		Node* const listNode = (Node*)(uintptr_t)list4D4Word;
		if (listNode)
			listNode->_86B4B0(0x115);
	}
	int count = 0;
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		const int elemSize = listType ? (int)listType->Size : 0;
		if (list4D4Word && elemSize > 0)
			count = (list4D4Word >= 0x1000000) ? (int)(((const std::vector<char>*)(uintptr_t)list4D4Word)->size() / ((size_t)elemSize * 4)) : 0;
	}
	thread->CurrentLocalSlot(5) = count;
	if (count <= 0)
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	{
		Entity* const sceneEnt = node ? node->GetScene() : nullptr;
		uint32_t trigBuf[2] = { 0, 0 };
		if (sceneEnt)
			((Node*)sceneEnt)->TriggerScript(0x49, 0x4e, (const uint8_t*)trigBuf);
		thread->CurrentLocalSlot(6) = (int)trigBuf[0];
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	const uint32_t list460Word = ParamWord(CacheScriptNode, 0x460);
	Node* const list460Node = (Node*)(uintptr_t)list460Word;
	const uint32_t slot6Word = (uint32_t)thread->CurrentLocalSlot(6);
	bool matched = false;
	if (list460Node)
		list460Node->_86B4B0(0xf8);
	if (slot6Word == listElem(list460Word, 1))
		matched = true;
	else
	{
		if (list460Node)
			list460Node->_86B4B0(0xf8);
		if (slot6Word == listElem(list460Word, 2))
			matched = true;
		else
		{
			if (list460Node)
				list460Node->_86B4B0(0xf8);
			if (slot6Word != listElem(list460Word, 3))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
	}
	(void)matched;
	Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
	{
		int riBuf[2] = { 0, 1000 };
		if (tBuiltin)
			tBuiltin->Rand_integer(riBuf);
		const int diff = (int)ParamWord(cache274, 4) - (int)ParamWord(node, 0x138);
		if (!(riBuf[0] + 1000 < diff))
		{
			thread->DecreaseStateMessageCount();
			return;
		}
	}
	if (cache274)
		cache274->_86B4B0(0x3d);
	SetParamWord(node, 0x138, ParamWord(cache274, 4));
	{
		int riBuf[2] = { 0, thread->CurrentLocalSlot(5) };
		if (tBuiltin)
			tBuiltin->Rand_integer(riBuf);
		thread->CurrentLocalSlot(7) = riBuf[0];
	}
	{
		Node* const listNode = (Node*)(uintptr_t)list4D4Word;
		if (listNode)
			listNode->_86B4B0(0x115);
	}
	{
		const uint32_t elem = listElem(list4D4Word, thread->CurrentLocalSlot(7));
		uint32_t buf[2] = { elem, arg0 };
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -15, buf);
	}
	thread->DecreaseStateMessageCount();
	}
	// Native 0x5B70B0 (method id 0x534, thread Handler_5B6E10),
	// 0x5B70B0-0x5B8808 call Decrease/ret (objdump). Purpose: per-frame
	// player stance/mode update. Polls are on the params[0x8C] node
	// (the stance node) unless noted; HasPropertyId gates use the
	// Cache params[0xCC] word. Outline:
	//  - When the stance node has the property: poll 0 == 1 with
	//    params[0x118] mode 0xC -> Decrease; poll 0 == 6 -> marker 0x1C
	//    here, params[0xAC] = 0.
	//  - Mode in {0x14,0x12,0x2E}: marker 0x1C, params[0xAC] = 0.
	//  - params[0x24] set: send -14 {result float} to its params[0x4C]
	//    node; nonzero result: marker 6 on parent params[0x48] node,
	//    read prop 0x2B5 on element 16 of its params[0x28] list
	//    (Global65 stride); == 1 -> Decrease.
	//  - params[0x90] float equals params[0x124] floats at
	//    +0x250/+0x254/+0x258: marker 0x3C here, params[0x134] = 0/1/2.
	//  - Slot 1 clear branch: parent params[0x88] node's params[8] or
	//    Cache254 params[0x118] set -> flag word = 1 branch (Common
	//    params[0x114] float >= params[0x84] clears params[0x84] with
	//    marker 0x16, else falls into the shared section); else flag
	//    word = 0 into the shared section. Shared: params[0x88] set +
	//    poll 0 == 0 on this node scaled by a Cache398-poll-selected
	//    Cache2B0 float (marker 0x16); marker 3; params[0x20] +=
	//    params[0x84] (x params[0x4C] from params[0xFC]/mode 0x2B
	//    branch); TriggerGlobalScript(0x3C4) on Cache264 params[0x10]
	//    (saved bail); when params[0x84] > 0 and Cache398 poll 0 > 1
	//    and params[0x124] params[0x294] == 0: slot8 = params[0x20] /
	//    params[0x1C]; when > 0.5 send -6 (13-word buffer: params124
	//    fields, zeroVec, (slot8-0.5)*2.5, 5, params124[0x1F0], 0) to
	//    Cache254 params[0x58] (saved bail); when slot8 > 0.9 and
	//    Cache3F0 list element 0x2C4 is set: marker 0xDC on the Cache3F0
	//    node (journaled twice), TriggerGlobalScript(0xF7, {parent
	//    params[0x50] float}) on that element (saved bail); restore
	//    CurrentScriptNode, Helper_5AC390, saved bail.
	//  - params[0x88] == 0 -> Decrease. HasProperty + poll 0 == 0:
	//    poll 0x23, TriggerGlobalScript(0x17C, {6, 1.0f, 0}) on its
	//    result node (saved bail).
	//  - Mode != 0x2B and params[0xAC] in {1,2}: has-property gate,
	//    poll 0 != 8 and the Common-flags mask test: TriggerGlobal
	//    Script(0x373, {params[0x84]*1.25f}) here (saved bail); clamp
	//    params[0x98] to >= 1 (marker 0x1A), scale vec94 (z then x by
	//    5, marker 0x1A each) when its length2 < 1; slot9 = mode,
	//    slot10 = 1; when params[0x118] params[0x2C] == 0 send -90
	//    {result} to params[0x118] -> slot10 (saved bail). When mode
	//    not in {0x12,0x14}, Cache254 params[0x30] params[0xD4] == 0
	//    and slot10 != 0: blend params[0x124] vec108 by vec94*0.75
	//    (marker 0x23); slot11 by poll1 == 0xC + prop 0x63E on the
	//    stance node (poll 0 == 1 gate, props 0xF5/0x63E); clamp vec108
	//    y to 13 when slot11 == 0 (marker 0x23); slot12 = |vec108|;
	//    rescale to 19 when longer (marker 0x23); normalize (vec94 x,
	//    0, vec94 z) into slots 13-15; ConvertDirectionFromWorld
	//    Space (@0x88CA20) on this node in place (saved bail); stance
	//    poll 0 in {0,1}: marker 0x73 on parent params[0x68] node, its
	//    params[0x318] = params[0x8C] float, dispatch _86A250(0x3A,
	//    {params[0x8C] word}) and _86A250(0x44, null) on its
	//    params[0x1F0] node (saved bails). When params[0x124]
	//    params[0x294] != 1: params[0x1C] <= params[0x20] stores
	//    Handler_5B3690 (saved bail); direction code from slots 15/13
	//    (>0.707 -> 0x1E, <-0.707 -> 0x1D, else x>=0 -> 0x1C / 0x1B)
	//    into slot 16; markers 0x2C/0x2D on params[0x118] setting
	//    params[0x100] = 1 / [0x104] = 0; send -36 {2, slot16} to it
	//    (saved bail).
	//  - HasProperty + params[0x88] and again has-property + poll 0
	//    == 0: poll 0 on Cache278 params[0x20] node, marker 0 on it,
	//    prop 0x2A8 on params[0x88] node, nested list lookup
	//    (Global58 outer index = parent params[0x18], Global216 inner
	//    index = prop) -> slot 17 (8 -> 1); slot17 == 1: prop 0x372 on
	//    params[0x88] node, TriggerGlobalScript(0x5DA, null) on the
	//    result (saved bail).
	//  - params[0x1C] <= params[0x20]: send -2 {5, 0.3f, 0.15f} to the
	//    Cache254 params[0x64] node; unsaved: TriggerGlobalScript
	//    (0x625, null) here; unsaved: StoreMethodInformation
	//    (@0x48CDF0) to Handler_5B3690. Decrease tail.
	static void State_5B70B0(ScriptThread* thread, void*)
	{
	Node* const node = ScriptThread::CurrentScriptNode;
	Node* const parent = node ? node->m_Parent : nullptr;
	Node* const node88 = ParamNode(node, 0x88);
	Node* const node88c = ParamNode(node, 0x8c);
	Node* const node118 = ParamNode(node, 0x118);
	Node* const node124 = ParamNode(node, 0x124);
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
	auto hasPropCacheCC = [&](Node* n) -> bool {
		int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
		if (n && n->m_ScriptEntity)
			n->HasPropertyId(ga);
		return ga[0] != 0;
	};
	auto pollWord = [&](Node* n, const uint32_t prop) -> uint32_t {
		uint32_t word = 0;
		PollEntityProp_869E80(n, prop, word);
		return word;
	};
	auto listElem = [&](uint32_t listWord, const int typeIndex, int index) -> uint32_t {
		DataType* const listType = (DataType*)GlobalScriptsArray[typeIndex];
		const int elemSize = listType ? (int)listType->Size : 0;
		if (!listWord || elemSize <= 0 || index < 0)
			return 0;
		const char* const data = (listWord >= 0x1000000) ? ((const std::vector<char>*)(uintptr_t)listWord)->data() : nullptr;
		if (!data)
			return 0;
		return *(const uint32_t*)(data + (size_t)elemSize * (size_t)index);
	};
	auto rawListElem = [&](uint32_t listWord, const int typeIndex, int index) -> uint32_t {
		DataType* const listType = (DataType*)GlobalScriptsArray[typeIndex];
		const int elemSize = listType ? (int)listType->Size : 0;
		if (!listWord || listWord < 0x1000000 || elemSize <= 0 || index < 0)
			return 0;
		const uint32_t* const base = (const uint32_t*)((const char*)(uintptr_t)listWord + 4);
		const char* const data = (const char*)(uintptr_t)(*base) + 4;
		return *(const uint32_t*)(data + (size_t)elemSize * (size_t)index * 4);
	};
	auto bail = [&]() -> bool {
		if (!thread->HasSavedCallStack())
			return false;
		thread->DecreaseStateMessageCount();
		return true;
	};

	if (hasPropCacheCC(node88c))
	{
		if (pollWord(node88c, 0) == 1 && ParamWord(node118, 0x6c) == 0xc)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (pollWord(node88c, 0) == 6)
		{
			if (node)
				node->_86B4B0(0x1c);
			SetParamWord(node, 0xac, 0);
		}
	}
	{
		const uint32_t mode = ParamWord(node118, 0x6c);
		if (mode == 0x14 || mode == 0x12 || mode == 0x2e)
		{
			if (node)
				node->_86B4B0(0x1c);
			SetParamWord(node, 0xac, 0);
		}
	}
	if (ParamWord(node, 0x24) != 0)
	{
		Node* const node24 = ParamNode(node, 0x24);
		Node* const recv4c = ParamNode(node24, 0x4c);
		uint32_t sendBuf[1] = { 0 };
		SendScript(recv4c, -14, sendBuf);
		float sendRes;
		std::memcpy(&sendRes, sendBuf, sizeof(sendRes));
		if (sendRes != 0.0f)
		{
			Node* const parent48 = ParamNode(parent, 0x48);
			if (parent48)
				parent48->_86B4B0(6);
			const uint32_t elemWord = listElem(ParamWord(parent48, 0x28), 65, 16);
			Node* const elemNode = (Node*)(uintptr_t)elemWord;
			uint32_t propWord = 0;
			if (elemNode)
				elemNode->GetScriptEntityPropertyValue(0x2b5, (uint8_t*)&propWord);
			if (propWord == 1)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
	}
	{
		const float stance = paramFloat(node, 0x90);
		if (stance == paramFloat(node124, 0x250))
		{
			if (node)
				node->_86B4B0(0x3c);
			SetParamWord(node, 0x134, 0);
		}
		if (stance == paramFloat(node124, 0x254))
		{
			if (node)
				node->_86B4B0(0x3c);
			SetParamWord(node, 0x134, 1);
		}
		if (stance == paramFloat(node124, 0x258))
		{
			if (node)
				node->_86B4B0(0x3c);
			SetParamWord(node, 0x134, 2);
		}
	}
	uint32_t flagWord = 0;
	if (thread->CurrentLocalSlot(1) == 0)
	{
		Node* const parent88 = ParamNode(parent, 0x88);
		Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
		if (ParamWord(parent88, 8) != 0 || ParamWord(cache254, 0x118) != 0)
		{
			flagWord = 1;
			goto Lab72fa;
		}
		flagWord = 0;
		goto Lab7320;
	}
	Lab72fa:
	flagWord = 1;
	if (!(paramFloat(CommonScriptNode, 0x114) < paramFloat(node, 0x84)))
	{
		if (node)
			node->_86B4B0(0x16);
		SetParamWord(node, 0x84, 0);
		goto AfterPart3;
	}
	Lab7320:
	if (ParamWord(node, 0x88) != 0)
	{
		if (hasPropCacheCC(node) && pollWord(node, 0) == 0)
		{
			Node* const cache398 = ParamNode(CacheScriptNode, 0x398);
			Node* const cache2b0 = ParamNode(CacheScriptNode, 0x2b0);
			float scale;
			if (pollWord(cache398, 1) == 0)
				scale = paramFloat(cache2b0, 0x90);
			else if (pollWord(cache398, 1) == 2)
				scale = paramFloat(cache2b0, 0x98);
			else
				scale = paramFloat(cache2b0, 0x94);
			if (node)
				node->_86B4B0(0x16);
			setParamFloat(node, 0x84, paramFloat(node, 0x84) * scale);
		}
	}
	{
		float add;
		if (ParamWord(node, 0xfc) == 0 && ParamWord(node118, 0x6c) != 0x2b)
		{
			if (node)
				node->_86B4B0(3);
			add = paramFloat(node, 0x84);
		}
		else
		{
			if (node)
				node->_86B4B0(3);
			add = paramFloat(node, 0x4c) * paramFloat(node, 0x84);
		}
		setParamFloat(node, 0x20, paramFloat(node, 0x20) + add);
	}
	if (Node* const trig = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
		trig->TriggerGlobalScript(0x3c4, nullptr);
	if (bail())
		return;
	if (paramFloat(node, 0x84) > 0.0f)
	{
		Node* const cache398 = ParamNode(CacheScriptNode, 0x398);
		if (pollWord(cache398, 0) > 1 && ParamWord(node124, 0x294) == 0)
		{
			slotF(8) = paramFloat(node, 0x20) / paramFloat(node, 0x1c);
			if (slotF(8) > 0.5f)
			{
				Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				const float scaled = (slotF(8) - 0.5f) * 2.5f;
				uint32_t buf[13] = {
					ParamWord(node124, 0x2a4),
					ParamWord(node124, 0x2a8),
					ParamWord(node124, 0x2ac),
					ParamWord(node124, 0x1cc),
					ParamWord(node124, 0x1d0),
					ParamWord(node124, 0x1d4),
					*reinterpret_cast<const uint32_t*>(&zeroVec.x),
					*reinterpret_cast<const uint32_t*>(&zeroVec.y),
					*reinterpret_cast<const uint32_t*>(&zeroVec.z),
					*reinterpret_cast<const uint32_t*>(&scaled),
					5,
					ParamWord(node124, 0x1f0),
					0,
				};
				SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x58), -6, buf);
				if (bail())
					return;
				ScriptThread::CurrentScriptNode = node;
			}
			const uint32_t list3F0Word = ParamWord(CacheScriptNode, 0x3f0);
			Node* const list3F0Node = (Node*)(uintptr_t)list3F0Word;
			if (list3F0Node)
				list3F0Node->_86B4B0(0xdc);
			if (slotF(8) > 0.9f)
			{
				const uint32_t elemWord = listElem(list3F0Word, 65, 0x2c4);
				if (elemWord != 0)
				{
					if (list3F0Node)
						list3F0Node->_86B4B0(0xdc);
					float bufF = paramFloat(parent, 0x50);
					Node* const elemNode = (Node*)(uintptr_t)elemWord;
					if (elemNode)
						elemNode->TriggerGlobalScript(0xf7, &bufF);
					if (bail())
						return;
				}
			}
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_5AC390(thread, 0);
		if (bail())
			return;
	}
	AfterPart3:
	if (ParamWord(node, 0x88) == 0)
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	if (hasPropCacheCC(node) && pollWord(node, 0) == 0)
	{
		const uint32_t poll23 = pollWord(node88c, 0x23);
		const float one = 1.0f;
		uint32_t buf[3] = { 6, *reinterpret_cast<const uint32_t*>(&one), 0 };
		Node* const trigNode = (Node*)(uintptr_t)poll23;
		if (trigNode)
			trigNode->TriggerGlobalScript(0x17c, buf);
		if (bail())
			return;
	}
	if (ParamWord(node118, 0x6c) != 0x2b &&
	    (ParamWord(node, 0xac) == 1 || ParamWord(node, 0xac) == 2))
	{
		if (hasPropCacheCC(node))
		{
			const uint32_t poll0 = pollWord(node88c, 0);
			Node* const common84 = ParamNode(CommonScriptNode, 0x84);
			const uint32_t commonFlags = common84 ? common84->m_Flags.m_Flags : 0;
			if (poll0 != 8 && ((ParamWord(CommonScriptNode, 0xac) & commonFlags & 0xfff) == 0))
			{
				float buf373 = paramFloat(node, 0x84) * 1.25f;
				if (node)
					node->TriggerGlobalScript(0x373, &buf373);
				if (bail())
					return;
				float vx = paramFloat(node, 0x94);
				float vy = paramFloat(node, 0x98);
				float vz = paramFloat(node, 0x9c);
				if (vy < 1.0f)
				{
					vy = 1.0f;
					setParamFloat(node, 0x98, vy);
					if (node)
						node->_86B4B0(0x1a);
				}
				if (vx * vx + vy * vy + vz * vz < 1.0f)
				{
					vz *= 5.0f;
					setParamFloat(node, 0x9c, vz);
					if (node)
						node->_86B4B0(0x1a);
					vx *= 5.0f;
					setParamFloat(node, 0x94, vx);
					if (node)
						node->_86B4B0(0x1a);
				}
				thread->CurrentLocalSlot(9) = (int)ParamWord(node118, 0x6c);
				thread->CurrentLocalSlot(10) = 1;
				if (ParamWord(node118, 0x2c) == 0)
				{
					uint32_t buf90 = (uint32_t)thread->CurrentLocalSlot(10);
					SendScript(node118, -90, buf90 ? (void*)&buf90 : nullptr);
					thread->CurrentLocalSlot(10) = (int)buf90;
					if (bail())
						return;
				}
				Node* const cache254_30 = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x30);
				const uint32_t mode9 = (uint32_t)thread->CurrentLocalSlot(9);
				if (mode9 != 0x12 && mode9 != 0x14 && ParamWord(cache254_30, 0xd4) == 0 &&
				    thread->CurrentLocalSlot(10) != 0)
				{
					float tx = paramFloat(node124, 0x108) + paramFloat(node, 0x94) * 0.75f;
					float ty = paramFloat(node124, 0x10c) + paramFloat(node, 0x98) * 0.75f;
					float tz = paramFloat(node124, 0x110) + paramFloat(node, 0x9c) * 0.75f;
					if (node)
						node->_86B4B0(0x23);
					setParamFloat(node124, 0x108, tx);
					setParamFloat(node124, 0x10c, ty);
					setParamFloat(node124, 0x110, tz);
					thread->CurrentLocalSlot(11) = 0;
					if (pollWord(node88c, 0) == 1)
					{
						const uint32_t poll1 = pollWord(node88c, 1);
						uint32_t propF5 = 0;
						if (node88c)
							node88c->GetScriptEntityPropertyValue(0xf5, (uint8_t*)&propF5);
						uint32_t prop63e = 0;
						if (node88c)
							node88c->GetScriptEntityPropertyValue(0x63e, (uint8_t*)&prop63e);
						if (poll1 == 0xc && prop63e != 0)
							thread->CurrentLocalSlot(11) = 1;
					}
					tx = paramFloat(node124, 0x108);
					ty = paramFloat(node124, 0x10c);
					tz = paramFloat(node124, 0x110);
					if (ty > 13.0f && thread->CurrentLocalSlot(11) == 0)
					{
						ty = 13.0f;
						if (node)
							node->_86B4B0(0x23);
						setParamFloat(node124, 0x108, tx);
						setParamFloat(node124, 0x10c, ty);
						setParamFloat(node124, 0x110, tz);
					}
					const float len = sqrtf(tx * tx + ty * ty + tz * tz);
					slotF(12) = len;
					if (len > 19.0f)
					{
						const float s = 19.0f / len;
						if (node)
							node->_86B4B0(0x23);
						setParamFloat(node124, 0x108, tx * s);
						setParamFloat(node124, 0x10c, ty * s);
						setParamFloat(node124, 0x110, tz * s);
					}
					{
						const float dx = paramFloat(node, 0x94);
						const float dz = paramFloat(node, 0x9c);
						const float len2 = dx * dx + dz * dz;
						if (len2 != 0.0f)
						{
							const float inv = 1.0f / sqrtf(len2);
							slotF(13) = dx * inv;
							slotF(14) = 0.0f;
							slotF(15) = dz * inv;
						}
						else
						{
							slotF(13) = dx;
							slotF(14) = 0.0f;
							slotF(15) = dz;
						}
					}
					{
						int dirBuf[4] = {
							thread->CurrentLocalSlot(13),
							thread->CurrentLocalSlot(14),
							thread->CurrentLocalSlot(15),
							0,
						};
						if (node)
							node->ConvertDirectionFromWorldSpaceV4(dirBuf);
						thread->CurrentLocalSlot(13) = dirBuf[0];
						thread->CurrentLocalSlot(14) = dirBuf[1];
						thread->CurrentLocalSlot(15) = dirBuf[2];
					}
					if (bail())
						return;
					if (pollWord(node88c, 0) == 0 || pollWord(node88c, 0) == 1)
					{
						Node* const parent68 = ParamNode(parent, 0x68);
						if (parent68)
							parent68->_86B4B0(0x73);
						setParamFloat(parent68, 0x318, paramFloat(node, 0x8c));
						Node* const recv1f0 = ParamNode(ParamNode(parent, 0x68), 0x1f0);
						uint32_t arg8c = ParamWord(node, 0x8c);
						if (recv1f0)
							recv1f0->_86A250(0x3a, &arg8c);
						if (bail())
							return;
						Node* const recv1f0b = ParamNode(ParamNode(parent, 0x68), 0x1f0);
						if (recv1f0b)
							recv1f0b->_86A250(0x44, nullptr);
						if (bail())
							return;
					}
					if (ParamWord(node124, 0x294) != 1)
					{
						if (paramFloat(node, 0x1c) <= paramFloat(node, 0x20))
						{
							thread->StoreMethodInformation(&Handler_5B6E10, -1, &Handler_5B3690,
							                               node,
							                               (Scriptbaked*)GlobalScriptsArray[59]);
							if (bail())
								return;
						}
						uint32_t dirCode;
						if (slotF(15) > 0.707f)
							dirCode = 0x1e;
						else if (slotF(15) < -0.707f)
							dirCode = 0x1d;
						else
							dirCode = (slotF(13) >= 0.0f) ? 0x1c : 0x1b;
						thread->CurrentLocalSlot(16) = (int)dirCode;
						if (node118)
							node118->_86B4B0(0x2c);
						SetParamWord(node118, 0x100, 1);
						if (node118)
							node118->_86B4B0(0x2d);
						SetParamWord(node118, 0x104, 0);
						uint32_t buf36[2] = { 2, dirCode };
						SendScript(node118, -36, buf36);
						if (bail())
							return;
					}
				}
			}
		}
	}
	if (hasPropCacheCC(node) && ParamWord(node, 0x88) != 0)
	{
		if (hasPropCacheCC(node) && pollWord(node, 0) == 0)
		{
			Node* const cache278 = ParamNode(CacheScriptNode, 0x278);
			Node* const recv20 = ParamNode(cache278, 0x20);
			const uint32_t poll0c = pollWord(recv20, 0);
			if (recv20)
				recv20->_86B4B0(0);
			const uint32_t idx58 = ParamWord(parent, 0x18);
			uint32_t prop2a8 = 0;
			if (node88)
				node88->GetScriptEntityPropertyValue(0x2a8, (uint8_t*)&prop2a8);
			const uint32_t outer = rawListElem(poll0c, 58, (int)idx58);
			const uint32_t slot17Word = rawListElem(outer, 216, (int)prop2a8);
			thread->CurrentLocalSlot(17) = (int)slot17Word;
			if (slot17Word == 8)
				thread->CurrentLocalSlot(17) = 1;
			if (thread->CurrentLocalSlot(17) == 1)
			{
				uint32_t prop372 = 0;
				if (node88)
					node88->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372);
				Node* const trigNode = (Node*)(uintptr_t)prop372;
				if (trigNode)
					trigNode->TriggerGlobalScript(0x5da, nullptr);
				if (bail())
					return;
			}
		}
	}
	if (paramFloat(node, 0x1c) <= paramFloat(node, 0x20))
	{
		const float a = 0.3f;
		const float b = 0.15f;
		uint32_t buf[3] = {
			5,
			*reinterpret_cast<const uint32_t*>(&a),
			*reinterpret_cast<const uint32_t*>(&b),
		};
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x64), -2, buf);
		if (!thread->HasSavedCallStack())
		{
			if (node)
				node->TriggerGlobalScript(0x625, nullptr);
			if (!thread->HasSavedCallStack())
			{
				thread->StoreMethodInformation(&Handler_5B6E10, -1, &Handler_5B3690,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[59]);
			}
		}
	}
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
	// Native 0x5B50E0 (method id 0x61B, thread Handler_5AD2D0),
	// 0x5B50E0-0x5B521A call Decrease/ret (objdump). Purpose: reset
	// chain to the params[0x128] node, each step gated on no saved
	// callstack (thread+0x3C): send -6 {2.0f,10.0f,1.0f,2}, -10
	// {5.0f,2}, -11 {params128 +0x10..1C words,2}, -5 (null) to it;
	// send -8 {0} to the parent params[0x5C] node; send -85 {0} to the
	// params[0x118] node; StoreMethodInformation (@0x48CDF0) to
	// Handler_5B4D10. Decrease tail throughout.
	static void State_5B50E0(ScriptThread* thread, void*)
	{
	Node* const node = ScriptThread::CurrentScriptNode;
	Node* const parent = node ? node->m_Parent : nullptr;
	Node* const target128 = ParamNode(node, 0x128);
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
		SendScript(target128, -6, buf);
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	{
		const float five = 5.0f;
		uint32_t buf[2] = { *reinterpret_cast<const uint32_t*>(&five), 2 };
		SendScript(target128, -10, buf);
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	{
		uint32_t buf[5] = {
			ParamWord(target128, 0x10),
			ParamWord(target128, 0x14),
			ParamWord(target128, 0x18),
			ParamWord(target128, 0x1c),
			2,
		};
		SendScript(target128, -11, buf);
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	SendScript(target128, -5, nullptr);
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	{
		uint32_t buf[1] = { 0 };
		SendScript(ParamNode(parent, 0x5c), -8, buf);
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	{
		uint32_t buf[1] = { 0 };
		SendScript(ParamNode(node, 0x118), -85, buf);
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	thread->StoreMethodInformation(&Handler_5AD2D0, -1, &Handler_5B4D10,
	                               node,
	                               (Scriptbaked*)GlobalScriptsArray[59]);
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
	// Native 0x5AF1A0 (method id 0x631, thread Handler_5AE260),
	// 0x5AF1A0-0x5AF7E0 call Decrease/ret (objdump). Purpose: facing
	// quat rebuild, variant of State_5AF8C0. TriggerGlobalScript
	// (0x3E4, null) on the Cache264 params[0x10] node (saved bail);
	// send -2 (null) to the params[0x12C] node (saved bail); slots
	// 4/5 = 0/1; slots 0-3 = params[0x128] world orient (saved bail).
	// ConvertDirectionToWorldSpace {0,0,1,0} on the Cache260 node into
	// slots 16-18 (saved bail); zero slot 17; normalize slots 16-18.
	// Slots 19-21 = GetUpVector (@0x487F10 on tBuiltin); slots 22-24 =
	// cross(up, dir); matrix-to-quat (Helper_46BB10) into slots 7-10;
	// slots 11-14 = parent world orient. Saved bail, else slot 15 = 0.
	// Decrease tail.
	static void State_5AF1A0(ScriptThread* thread, void*)
	{
	Node* const node = ScriptThread::CurrentScriptNode;
	auto slotF = [&](const int index) -> float& {
		return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
	};
	if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
		target->TriggerGlobalScript(0x3e4, nullptr);
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	SendScript(ParamNode(node, 0x12c), -2, nullptr);
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	thread->CurrentLocalSlot(4) = 0;
	thread->CurrentLocalSlot(5) = 1;
	{
		Node* const target128 = ParamNode(node, 0x128);
		int orientBuf[4] = { 0, 0, 0, 0 };
		if (target128)
			target128->GetWorldOrient(orientBuf);
		thread->CurrentLocalSlot(0) = orientBuf[0];
		thread->CurrentLocalSlot(1) = orientBuf[1];
		thread->CurrentLocalSlot(2) = orientBuf[2];
		thread->CurrentLocalSlot(3) = orientBuf[3];
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	{
		const float one = 1.0f;
		int dirBuf[4] = { 0, 0, (int)*reinterpret_cast<const uint32_t*>(&one), 0 };
		Node* const cache260 = ParamNode(CacheScriptNode, 0x260);
		if (cache260)
			cache260->ConvertDirectionToWorldSpaceV4(dirBuf);
		thread->CurrentLocalSlot(16) = dirBuf[0];
		thread->CurrentLocalSlot(17) = dirBuf[1];
		thread->CurrentLocalSlot(18) = dirBuf[2];
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	slotF(17) = 0.0f;
	{
		const float x = slotF(16);
		const float y = slotF(17);
		const float z = slotF(18);
		const float len2 = x * x + y * y + z * z;
		if (len2 != 0.0f)
		{
			const float inv = 1.0f / sqrtf(len2);
			slotF(16) = x * inv;
			slotF(17) = y * inv;
			slotF(18) = z * inv;
		}
	}
	{
		Vector4f upVec(0.0f, 0.0f, 0.0f, 0.0f);
		if (tBuiltin)
			tBuiltin->GetUpVector(upVec);
		slotF(19) = upVec.x;
		slotF(20) = upVec.y;
		slotF(21) = upVec.z;
	}
	slotF(22) = slotF(18) * slotF(20) - slotF(17) * slotF(21);
	slotF(23) = slotF(21) * slotF(16) - slotF(18) * slotF(19);
	slotF(24) = slotF(17) * slotF(19) - slotF(20) * slotF(16);
	{
		const float matrix[16] = {
			slotF(22), slotF(23), slotF(24), 0.0f,
			slotF(19), slotF(20), slotF(21), 0.0f,
			slotF(16), slotF(17), slotF(18), 0.0f,
			0.0f, 0.0f, 0.0f, 1.0f,
		};
		float quat[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		Helper_46BB10(matrix, quat);
		thread->CurrentLocalSlot(7) = (int)*reinterpret_cast<const uint32_t*>(&quat[0]);
		thread->CurrentLocalSlot(8) = (int)*reinterpret_cast<const uint32_t*>(&quat[1]);
		thread->CurrentLocalSlot(9) = (int)*reinterpret_cast<const uint32_t*>(&quat[2]);
		thread->CurrentLocalSlot(10) = (int)*reinterpret_cast<const uint32_t*>(&quat[3]);
	}
	{
		Node* const parent = node ? node->m_Parent : nullptr;
		int orientBuf[4] = { 0, 0, 0, 0 };
		if (parent)
			parent->GetWorldOrient(orientBuf);
		thread->CurrentLocalSlot(11) = orientBuf[0];
		thread->CurrentLocalSlot(12) = orientBuf[1];
		thread->CurrentLocalSlot(13) = orientBuf[2];
		thread->CurrentLocalSlot(14) = orientBuf[3];
	}
	if (!thread->HasSavedCallStack())
		thread->CurrentLocalSlot(15) = 0;
	thread->DecreaseStateMessageCount();
	}
	// Native 0x5B5C60 (method id 0x632, thread Handler_5AE260),
	// 0x5B5C60-0x5B6654 call Decrease/ret (objdump). Purpose: journal
	// the slot 7-10 quat to the params[0x124] node (marker 0x1B, store
	// at params+0xB0; marker 0x1E, store at params+0xDC) and apply it
	// via SetWorldOrient (@0x88E660 wrapper) on the parent. Saved bail.
	// Send -18 {slots 0-3} to the params[0x128] node; saved bail.
	// Copy that node's orient (@0x483680) into its params+0x20 block
	// (marker 2). Marker 0x2E here, params[0xFC] = 0. Re-read its
	// orient and its params+0x10 quat: form the negated-xyz product
	// quat p, normalize with xyz negated (see body), multiply by the
	// (0,1,0,0) quat and store the result xyz into thread slots
	// 25/26/27 (the fourth component lands in a dead buffer word).
	// Marker 0x44 on the Cache254 params[0x2C] node; its
	// params[0x128] = -asin(slot26) (@0x465C90; the native self-stores
	// at +0x12C/+0x130 are no-ops). StoreMethodInformation
	// (@0x48CDF0) to Handler_5B5950. Decrease tail.
	static void State_5B5C60(ScriptThread* thread, void*)
	{
	Node* const node = ScriptThread::CurrentScriptNode;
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
	float q[4] = { slotF(7), slotF(8), slotF(9), slotF(10) };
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
	{
		Node* const parent = node ? node->m_Parent : nullptr;
		if (parent)
		{
			Orientation orient{};
			std::memcpy(&orient, q, sizeof(q));
			parent->SetWorldOrient(orient); //  @88E660 -> @87F240
		}
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	{
		uint32_t buf[4] = {
			(uint32_t)thread->CurrentLocalSlot(0),
			(uint32_t)thread->CurrentLocalSlot(1),
			(uint32_t)thread->CurrentLocalSlot(2),
			(uint32_t)thread->CurrentLocalSlot(3),
		};
		SendScript(ParamNode(node, 0x128), -18, buf);
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	Node* const target128 = ParamNode(node, 0x128);
	{
		Orientation orient{};
		if (target128)
			target128->GetOrient(orient);
		float comps[4];
		std::memcpy(comps, &orient, sizeof(comps));
		if (target128)
			target128->_86B4B0(2);
		SetParamWord(target128, 0x20, *reinterpret_cast<const uint32_t*>(&comps[0]));
		SetParamWord(target128, 0x24, *reinterpret_cast<const uint32_t*>(&comps[1]));
		SetParamWord(target128, 0x28, *reinterpret_cast<const uint32_t*>(&comps[2]));
		SetParamWord(target128, 0x2c, *reinterpret_cast<const uint32_t*>(&comps[3]));
	}
	if (node)
		node->_86B4B0(0x2e);
	SetParamWord(node, 0xfc, 0);
	{
		Orientation orient{};
		if (target128)
			target128->GetOrient(orient);
		float o2[4];
		std::memcpy(o2, &orient, sizeof(o2));
		const float a = paramFloat(target128, 0x10);
		const float b = paramFloat(target128, 0x14);
		const float c = paramFloat(target128, 0x18);
		const float d = paramFloat(target128, 0x1c);
		const float x = o2[0];
		const float y = o2[1];
		const float z = o2[2];
		const float w = o2[3];
		const float na = -a;
		const float nb = -b;
		const float nc = -c;
		const float pw = d * w - (na * x + nc * z + nb * y);
		const float px = w * na + d * x + (nc * y - z * nb);
		const float py = nb * w + y * d + (z * na - nc * x);
		const float pz = nc * w + z * d + (nb * x - y * na);
		const float inv = 1.0f / sqrtf(py * py + pz * pz + pw * pw + px * px);
		const float nx = -px * inv;
		const float ny = -py * inv;
		const float nz = -pz * inv;
		const float nw = pw * inv;
		const float m15 = ny;
		const float m14 = -nx;
		const float m13 = nw;
		const float mw = -ny;
		slotF(25) = mw * px + pw * m15 + (m14 * pz - m13 * py);
		slotF(26) = mw * py + m14 * pw + (m13 * px - pz * m15);
		slotF(27) = mw * pz + m13 * pw + (py * m15 - m14 * px);
	}
	{
		Node* const target254_2c = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c);
		const float asinVal = Helper_465C90(slotF(26));
		if (target254_2c)
			target254_2c->_86B4B0(0x44);
		setParamFloat(target254_2c, 0x128, -asinVal);
	}
	thread->StoreMethodInformation(&Handler_5AE260, -1, &Handler_5B5950,
	                               node,
	                               (Scriptbaked*)GlobalScriptsArray[59]);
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
	// Native 0x5AF8C0 (method id 0x634, thread Handler_5AE260),
	// 0x5AF8C0-0x5AFEE1 call Decrease/ret (objdump). Purpose: facing
	// quat rebuild. Slot 6 = 1; slots 0-3 = params[0x128] world orient
	// (GetWorldOrient @0x88CAE0; saved bail). ConvertDirectionToWorld
	// Space (@0x88C9C0) the {0,0,1,0} vector on the Cache260 node into
	// thread slots 16-18 (saved bail); zero slot 17 (y); normalize
	// slots 16-18 (identity when the length is 0). Slots 19-21 =
	// {0,1,0}; slots 22-24 = cross(up, dir). Build the 16-float matrix
	// {cross,0, up,0, dir,0, 0,0,0,1} and convert with Helper_46BB10
	// (@0x46BB10) into slots 7-10; slots 11-14 = parent world orient
	// (GetWorldOrient). Saved bail, else slots 15 and 4 = 0. Decrease.
	static void State_5AF8C0(ScriptThread* thread, void*)
	{
	Node* const node = ScriptThread::CurrentScriptNode;
	auto slotF = [&](const int index) -> float& {
		return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
	};
	thread->CurrentLocalSlot(6) = 1;
	{
		Node* const target128 = ParamNode(node, 0x128);
		int orientBuf[4] = { 0, 0, 0, 0 };
		if (target128)
			target128->GetWorldOrient(orientBuf);
		thread->CurrentLocalSlot(0) = orientBuf[0];
		thread->CurrentLocalSlot(1) = orientBuf[1];
		thread->CurrentLocalSlot(2) = orientBuf[2];
		thread->CurrentLocalSlot(3) = orientBuf[3];
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	{
		const float one = 1.0f;
		int dirBuf[4] = { 0, 0, (int)*reinterpret_cast<const uint32_t*>(&one), 0 };
		Node* const cache260 = ParamNode(CacheScriptNode, 0x260);
		if (cache260)
			cache260->ConvertDirectionToWorldSpaceV4(dirBuf);
		thread->CurrentLocalSlot(16) = dirBuf[0];
		thread->CurrentLocalSlot(17) = dirBuf[1];
		thread->CurrentLocalSlot(18) = dirBuf[2];
	}
	if (thread->HasSavedCallStack())
	{
		thread->DecreaseStateMessageCount();
		return;
	}
	slotF(17) = 0.0f;
	{
		const float x = slotF(16);
		const float y = slotF(17);
		const float z = slotF(18);
		const float len2 = x * x + y * y + z * z;
		if (len2 != 0.0f)
		{
			const float inv = 1.0f / sqrtf(len2);
			slotF(16) = x * inv;
			slotF(17) = y * inv;
			slotF(18) = z * inv;
		}
	}
	slotF(19) = 0.0f;
	slotF(20) = 1.0f;
	slotF(21) = 0.0f;
	slotF(22) = slotF(18) * slotF(20) - slotF(17) * slotF(21);
	slotF(23) = slotF(21) * slotF(16) - slotF(18) * slotF(19);
	slotF(24) = slotF(17) * slotF(19) - slotF(20) * slotF(16);
	{
		const float matrix[16] = {
			slotF(22), slotF(23), slotF(24), 0.0f,
			slotF(19), slotF(20), slotF(21), 0.0f,
			slotF(16), slotF(17), slotF(18), 0.0f,
			0.0f, 0.0f, 0.0f, 1.0f,
		};
		float quat[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		Helper_46BB10(matrix, quat);
		thread->CurrentLocalSlot(7) = (int)*reinterpret_cast<const uint32_t*>(&quat[0]);
		thread->CurrentLocalSlot(8) = (int)*reinterpret_cast<const uint32_t*>(&quat[1]);
		thread->CurrentLocalSlot(9) = (int)*reinterpret_cast<const uint32_t*>(&quat[2]);
		thread->CurrentLocalSlot(10) = (int)*reinterpret_cast<const uint32_t*>(&quat[3]);
	}
	{
		Node* const parent = node ? node->m_Parent : nullptr;
		int orientBuf[4] = { 0, 0, 0, 0 };
		if (parent)
			parent->GetWorldOrient(orientBuf);
		thread->CurrentLocalSlot(11) = orientBuf[0];
		thread->CurrentLocalSlot(12) = orientBuf[1];
		thread->CurrentLocalSlot(13) = orientBuf[2];
		thread->CurrentLocalSlot(14) = orientBuf[3];
	}
	if (!thread->HasSavedCallStack())
	{
		thread->CurrentLocalSlot(15) = 0;
		thread->CurrentLocalSlot(4) = 0;
	}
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
		//  Complete: all 23 thread-handler bodies and the 92
		//  paired states (native addresses in the Handler_/
		//  State_ names above; AdjustStackSize values are the
		//  native state-0 pushes where recorded in the
		//  comments) are ported and audited against TOD-GOG.exe
		//  (see header note above the thread handlers).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_player_ai::Create();