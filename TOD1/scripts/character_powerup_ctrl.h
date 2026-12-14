class character_powerup_ctrl : public Scriptbaked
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

	//  Purpose: element size (dwords) of a GlobalScriptsArray list
	//  type: *(type + 0x24) ([0xA3B8A8]=65, [0xA3BB04]=216,
	//  [0xA3BCDC]=334 in this script).
	static int32_t ListTypeScale(const int typeIndex)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[typeIndex];
		if (!type)
			return 0;
		return *(const int32_t*)((const char*)type + 0x24);
	}

	//  Purpose: count of a list word for the given type, as the
	//  native code computes it inline: *(list+8) / elemSize.
	static int ListCountByType(const int typeIndex, const uint32_t listWord)
	{
		if (!listWord)
			return 0;
		const int32_t scale = ListTypeScale(typeIndex);
		if (scale == 0)
			return 0;
		return *(const int32_t*)((const char*)(uintptr_t)listWord + 8) / scale;
	}

	//  Purpose: element word of a list at index for the given type:
	//  buffer = *(*(list+4)+4), element = *(buffer + scale*index*4).
	static uint32_t ListElemByType(const int typeIndex, const uint32_t listWord, const int index)
	{
		if (!listWord)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid)
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base)
			return 0;
		const int32_t scale = ListTypeScale(typeIndex);
		return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
	}

	//  Purpose: word0/word1 of the struct pointed to by
	//  params[0x14] (a pair of list words used throughout this
	//  script): *(struct+0) and *(struct+4); 0 when no struct.
	static uint32_t Struct14Word0(Node* node)
	{
		const uint32_t s = ParamWord(node, 0x14);
		return s ? *(const uint32_t*)(uintptr_t)s : 0;
	}
	static uint32_t Struct14Word1(Node* node)
	{
		const uint32_t s = ParamWord(node, 0x14);
		return s ? *(const uint32_t*)(uintptr_t)(s + 4) : 0;
	}

	//  Purpose: PerformOperation(11) (set element) on the type-216
	//  list at listWord: repo pp convention {&index, &value, &list}.
	static void List216Set(const uint32_t listWord, int index, uint32_t value)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[216];
		if (!type || !listWord)
			return;
		uint32_t list = listWord;
		int* pp[3] = { &index, (int*)&value, (int*)&list };
		type->PerformOperation(11, pp);
	}

	//  Purpose: PerformOperation(11) on an arbitrary GlobalScripts
	//  list type (216 / 334 in this script), repo pp convention.
	static void ListSetByType(const int typeIndex, const uint32_t listWord, int index, uint32_t value)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[typeIndex];
		if (!type || !listWord)
			return;
		uint32_t list = listWord;
		int* pp[3] = { &index, (int*)&value, (int*)&list };
		type->PerformOperation(11, pp);
	}

	//  Purpose: poll property 4 on the Cache264 params[0x10] node
	//  and TriggerGlobalScript(0x399) on the result (native
	//  0x869E80 poll + 0x86A340 tail used by several bodies here).
	static void PollCache264Trigger399()
	{
		uint32_t pollWord = 0;
		PollEntityProp_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 4, pollWord);
		Node* const pollNode = (Node*)(uintptr_t)pollWord;
		if (pollNode && IsRegisteredNode(pollNode))
			pollNode->TriggerGlobalScript(0x399, nullptr);
	}

	//  Purpose: native @0x62E110 helper (character_root copy):
	//  unless CommonScriptNode params[0x88] is set, clear the
	//  target node's Disable bit via SetFlags(flags & 0xFFE).
	//  *targetSlot holds a node word.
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
	//  bail when target == CurrentScriptNode params[0x84],
	//  params[0x88] != 0, or target == 0; else target
	//  SetFlags((flags & 0xFFE) | 1). *targetSlot holds a node word.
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

	//  Purpose: forward index scan (@0x5BCBA0, (thread,&out)):
	//  find the next nonzero element216(s0) index after
	//  params[0x1C] within Common params[0x1A4], else the first
	//  nonzero from index 2 within params[0x1C]; index 5 never
	//  qualifies. Fallback: params[0x1C] when element216 at
	//  params[0x1C] is > 0, else 0. Marker 4 on this node per test.
	static void Helper_5BCBA0(ScriptThread*, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!out)
			return;
		*out = 0;
		if (!node || !node->m_Parameters)
			return;
		const uint32_t s0 = Struct14Word0(node);
		int idx = (int)ParamWord(node, 0x1c) + 1;
		const int commonLimit = (int)ParamWord(CommonScriptNode, 0x1a4);
		while (idx < commonLimit)
		{
			if (node)
				node->_86B4B0(4);
			const int32_t elem = (int32_t)ListElemByType(216, s0, idx);
			if (elem > 0 && idx != 5)
			{
				*out = (uint32_t)idx;
				return;
			}
			++idx;
		}
		idx = 2;
		const int limit = (int)ParamWord(node, 0x1c);
		while (idx < limit)
		{
			if (node)
				node->_86B4B0(4);
			const int32_t elem = (int32_t)ListElemByType(216, s0, idx);
			if (elem > 0 && idx != 5)
			{
				*out = (uint32_t)idx;
				return;
			}
			++idx;
		}
		if (node)
			node->_86B4B0(4);
		const int32_t atLimit = (int32_t)ListElemByType(216, s0, limit);
		*out = (atLimit < 1) ? 0u : (uint32_t)limit;
	}

	//  Purpose: backward index scan (@0x5BCCA0, (thread,&out)):
	//  mirror of Helper_5BCBA0 scanning down from
	//  params[0x1C]-1 to 2, then down from
	//  Common params[0x1A4]-1 while above params[0x1C]; index 5
	//  never qualifies. Same fallback as the forward scan.
	//  Marker 4 on this node per test.
	static void Helper_5BCCA0(ScriptThread*, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!out)
			return;
		*out = 0;
		if (!node || !node->m_Parameters)
			return;
		const uint32_t s0 = Struct14Word0(node);
		int idx = (int)ParamWord(node, 0x1c) - 1;
		while (idx >= 2)
		{
			if (node)
				node->_86B4B0(4);
			const int32_t elem = (int32_t)ListElemByType(216, s0, idx);
			if (elem > 0 && idx != 5)
			{
				*out = (uint32_t)idx;
				return;
			}
			--idx;
		}
		idx = (int)ParamWord(CommonScriptNode, 0x1a4) - 1;
		const int limit = (int)ParamWord(node, 0x1c);
		while (idx > limit)
		{
			if (node)
				node->_86B4B0(4);
			const int32_t elem = (int32_t)ListElemByType(216, s0, idx);
			if (elem > 0 && idx != 5)
			{
				*out = (uint32_t)idx;
				return;
			}
			--idx;
		}
		if (node)
			node->_86B4B0(4);
		const int32_t atLimit = (int32_t)ListElemByType(216, s0, limit);
		*out = (atLimit < 1) ? 0u : (uint32_t)limit;
	}

	//  Purpose: powerup availability gate (@0x5BCD90,
	//  (thread, pair[2])): pair[0] receives 1 when the powerup is
	//  available, else 0. Zero (early) when the Common84 node's
	//  params[0x68] node's params[0x2C8] is set, when any element
	//  of the Cache254->params[0x50] node's params[0x04] list
	//  (type at [0xA3B980]) has its +4 word == 12, or when
	//  Cache254 params[0xAC] is set. Mode = pair[1]: modes
	//  3/9/4/6/8 consult the player stance word (Common84 ->
	//  params[0x48] node params[0x6C]) ranges
	//  8..20 / 24..40 / 43..44 / 46..49 / 52..54 / 56 (result 0 in
	//  range), then the parent->params[0x4C] node's params[0x10]
	//  == 6 test; mode 6 additionally polls IsDisabled on the
	//  params[0x0C] node's params[0x108] node and property 3 on
	//  it. Modes 2/10 need that same parent word == 6. All other
	//  modes leave pair[0] = 1. Marker 0 on the Cache254
	//  params[0x50] node per list test.
	static void Helper_5BCD90(ScriptThread*, uint32_t* pair)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!pair)
			return;
		pair[0] = 1;
		if (!node || !node->m_Parameters)
		{
			pair[0] = 0;
			return;
		}
		Node* const common84 = ParamNode(CommonScriptNode, 0x84);
		if (ParamWord(ParamNode(common84, 0x68), 0x2c8) != 0)
		{
			pair[0] = 0;
			return;
		}
		Node* const cache254_50 = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
		const uint32_t listWord = ParamWord(cache254_50, 0x04);
		if (cache254_50)
			cache254_50->_86B4B0(0);
		const int count = ListCountByType( (0xA3B980 - 0xA3B7A4) / 4, listWord);
		for (int i = 0; i <= count - 1; ++i)
		{
			if (cache254_50)
				cache254_50->_86B4B0(0);
			const uint32_t elemWord = ListElemByType((0xA3B980 - 0xA3B7A4) / 4, listWord, i);
			const uint32_t field4 = elemWord ? *(const uint32_t*)(uintptr_t)(elemWord + 4) : 0;
			if (field4 == 0xc)
			{
				pair[0] = 0;
				return;
			}
			if (cache254_50)
				cache254_50->_86B4B0(0);
		}
		if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0xac) != 0)
		{
			pair[0] = 0;
			return;
		}
		const uint32_t mode = pair[1];
		uint32_t result = 1;
		Node* const parent = node->m_Parent;
		const uint32_t parentWord = ParamWord(ParamNode(parent, 0x4c), 0x10);
		if (mode == 3 || mode == 9 || mode == 4 || mode == 6 || mode == 8)
		{
			const int32_t stance = (int32_t)ParamWord(ParamNode(common84, 0x48), 0x6c);
			if ((stance >= 8 && stance <= 0x14) ||
			    (stance >= 0x18 && stance <= 0x28) ||
			    (stance >= 0x2b && stance <= 0x2c) ||
			    (stance >= 0x2e && stance <= 0x31) ||
			    (stance >= 0x34 && stance <= 0x36) ||
			    stance == 0x38)
				result = 0;
			if (parentWord == 6)
			{
				result = 0;
			}
			else if (result != 0 && mode == 6)
			{
				Node* const target108 = ParamNode(ParamNode(node, 0x0c), 0x108);
				uint32_t disabled = 0;
				if (target108)
					target108->IsDisabled(reinterpret_cast<bool*>(&disabled));
				if (disabled == 0)
				{
					result = 0;
				}
				else
				{
					uint32_t poll3 = 0;
					PollEntityProp_869E80(target108, 3, poll3);
					if (poll3 != 0)
					{
						pair[0] = 0;
						return;
					}
				}
			}
		}
		else if (mode == 2 || mode == 10)
		{
			if (parentWord == 6)
				result = 0;
		}
		pair[0] = result;
	}

	//  Purpose: rebuild the params[0x14] struct lists from the
	//  params[0x18] list (@0x5BD0F0, (thread, unused)): marker 4,
	//  then for each index in the s0 list: marker 5, marker 4,
	//  op11 set s0[i] = elem216(params[0x18] list, i), marker 4,
	//  op11 set s0[i] = 0, marker 4. Ends marker 6,
	//  params[0x1C] = 0.
	static void Helper_5BD0F0(ScriptThread*, int*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		if (!type216)
			return;
		const uint32_t s0 = Struct14Word0(node);
		if (node)
			node->_86B4B0(4);
		const int count = ListCountByType(216, s0);
		for (int i = 0; i <= count - 1; ++i)
		{
			if (node)
				node->_86B4B0(5);
			if (node)
				node->_86B4B0(4);
			List216Set(s0, i, ListElemByType(216, ParamWord(node, 0x18), i));
			if (node)
				node->_86B4B0(4);
			List216Set(s0, i, 0);
			if (node)
				node->_86B4B0(4);
		}
		if (node)
			node->_86B4B0(6);
		SetParamWord(node, 0x1c, 0);
	}

	//  Purpose: powerup table build (@0x5BD1E0, (thread,&out)):
	//  marker 8, params[0x24] = 0 (marker 4); clear both
	//  params[0x14] struct lists (type216 op3, marker 4 before
	//  the second); for i in 0..Common params[0x1A4]-1: marker 4,
	//  push_back i onto s0 (op9), marker 4, push_back i onto s1
	//  (op9), marker 5, push_back i onto params[0x18] (op9).
	//  Then 24 op11 stores (marker 4 before each): indices 0..11
	//  with values {0, Cache2B0 params[0xF8/FC/100/104], 0,
	//  params[0x10C], 0, params[0x114/118/11C/120]} into the s1
	//  list, and indices 0..11 with values {0, Cache2B0
	//  params[0x164/168/16C/170], 0, params[0x178], 0,
	//  params[0x180/184/188/18C]} into the s0 list (Cache2B0 =
	//  CacheScriptNode params[0x2B0] node). Finally marker 6 and
	//  params[0x1C] = 5 when element216(s0, 5) > 0 else 0;
	//  *out = 1 either way.
	static void Helper_5BD1E0(ScriptThread*, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		if (!type216)
			return;
		const uint32_t s0 = Struct14Word0(node);
		const uint32_t s1 = Struct14Word1(node);
		if (node)
			node->_86B4B0(8);
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x24, 0);
		{
			uint32_t list = s0;
			int* pp[1] = { (int*)&list };
			type216->PerformOperation(3, pp);
		}
		if (node)
			node->_86B4B0(4);
		{
			uint32_t list = s1;
			int* pp[1] = { (int*)&list };
			type216->PerformOperation(3, pp);
		}
		const int limit = (int)ParamWord(CommonScriptNode, 0x1a4);
		for (int i = 0; i <= limit - 1; ++i)
		{
			if (node)
				node->_86B4B0(4);
			{
				uint32_t list = s0;
				int idx = i;
				int* pp[2] = { &idx, (int*)&list };
				type216->PerformOperation(9, pp);
			}
			if (node)
				node->_86B4B0(4);
			{
				uint32_t list = s1;
				int idx = i;
				int* pp[2] = { &idx, (int*)&list };
				type216->PerformOperation(9, pp);
			}
			if (node)
				node->_86B4B0(5);
			{
				uint32_t list = ParamWord(node, 0x18);
				int idx = i;
				int* pp[2] = { &idx, (int*)&list };
				type216->PerformOperation(9, pp);
			}
		}
		Node* const cache2b0 = ParamNode(CacheScriptNode, 0x2b0);
		const uint32_t valuesA[12] = {
			0,
			ParamWord(cache2b0, 0xf8),
			ParamWord(cache2b0, 0xfc),
			ParamWord(cache2b0, 0x100),
			ParamWord(cache2b0, 0x104),
			0,
			ParamWord(cache2b0, 0x10c),
			0,
			ParamWord(cache2b0, 0x114),
			ParamWord(cache2b0, 0x118),
			ParamWord(cache2b0, 0x11c),
			ParamWord(cache2b0, 0x120),
		};
		const uint32_t valuesB[12] = {
			0,
			ParamWord(cache2b0, 0x164),
			ParamWord(cache2b0, 0x168),
			ParamWord(cache2b0, 0x16c),
			ParamWord(cache2b0, 0x170),
			0,
			ParamWord(cache2b0, 0x178),
			0,
			ParamWord(cache2b0, 0x180),
			ParamWord(cache2b0, 0x184),
			ParamWord(cache2b0, 0x188),
			ParamWord(cache2b0, 0x18c),
		};
		for (int i = 0; i < 12; ++i)
		{
			if (node)
				node->_86B4B0(4);
			List216Set(s1, i, valuesA[i]);
		}
		for (int i = 0; i < 12; ++i)
		{
			if (node)
				node->_86B4B0(4);
			List216Set(s0, i, valuesB[i]);
		}
		if (node)
			node->_86B4B0(4);
		if (node)
			node->_86B4B0(6);
		const int32_t elem5 = (int32_t)ListElemByType(216, s0, 5);
		SetParamWord(node, 0x1c, elem5 > 0 ? 5 : 0);
		if (out)
			*out = 1;
	}

	//  Purpose: powerup reset tail (@0x5BCA00, (thread, unused)):
	//  send -4 to the params[0x10] node (saved bail), send -42
	//  to the params[0x04] node (saved bail); then the
	//  params[0x14] struct increment: index 8 when params[0x1C]
	//  is 8 else 6 (marker 4 twice before the compare, twice
	//  more before the store when s0[index] < s1[index]):
	//  set s0[index] = s0[index] + 1 (op11). Finally poll
	//  property 4 on the Cache264 params[0x10] node and
	//  TriggerGlobalScript(0x399) on the result; when no saved
	//  callstack, TriggerGlobalScript(0x330) on this node.
	static void Helper_5BCA00(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		SendScript(ParamNode(node, 0x10), -4, nullptr);
		if (thread->HasSavedCallStack())
			return;
		SendScript(ParamNode(node, 0x04), -42, nullptr);
		if (thread->HasSavedCallStack())
			return;
		const uint32_t s0 = Struct14Word0(node);
		const uint32_t s1 = Struct14Word1(node);
		const int index = (ParamWord(node, 0x1c) == 8) ? 8 : 6;
		if (node)
			node->_86B4B0(4);
		if (node)
			node->_86B4B0(4);
		const int32_t elemS0 = (int32_t)ListElemByType(216, s0, index);
		const int32_t elemS1 = (int32_t)ListElemByType(216, s1, index);
		if (elemS0 < elemS1)
		{
			if (node)
				node->_86B4B0(4);
			if (node)
				node->_86B4B0(4);
			List216Set(s0, index, (uint32_t)(elemS0 + 1));
		}
		PollCache264Trigger399();
		if (!thread->HasSavedCallStack() && node)
			node->TriggerGlobalScript(0x330, nullptr);
	}

	//  Purpose: probe-node forwarding (@0x5B9FA0, (thread,&word)):
	//  poll property 5 on the word's node (into a stack copy, as
	//  native); when nonzero, poll 5 again, poll property 0x289
	//  on that result, and when it is 1, poll property 0x372 on
	//  the original word's node and TriggerGlobalScript(0x2FB)
	//  on the 0x372 result node.
	static void Helper_5B9FA0(ScriptThread*, uint32_t* wordPtr)
	{
		if (!wordPtr)
			return;
		uint32_t word = *wordPtr;
		Node* const target = (Node*)(uintptr_t)word;
		PollEntityProp_869E80(target, 5, word);
		if (word == 0)
			return;
		uint32_t poll5 = 0;
		PollEntityProp_869E80(target, 5, poll5);
		Node* const pollNode = (Node*)(uintptr_t)poll5;
		uint32_t prop289 = 0;
		if (pollNode && IsRegisteredNode(pollNode) && pollNode->m_ScriptEntity)
			pollNode->GetScriptEntityPropertyValue(0x289, (uint8_t*)&prop289);
		if (prop289 != 1)
			return;
		uint32_t prop372 = 0;
		if (target && IsRegisteredNode(target) && target->m_ScriptEntity)
			target->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372);
		Node* const propNode = (Node*)(uintptr_t)prop372;
		if (propNode && IsRegisteredNode(propNode))
			propNode->TriggerGlobalScript(0x2fb, nullptr);
	}

	//  Purpose: index fixup (@0x5C00C0, (thread,&index)): marker 4
	//  on this node; when element216(s0, *index) == 0: run
	//  Helper_5BCBA0 into *index, marker 6, params[0x1C] =
	//  *index, saved bail; then poll property 4 on the Cache264
	//  params[0x10] node and TriggerGlobalScript(0x399) on the
	//  result. CurrentScriptNode is restored to this node before
	//  the Helper_5BCBA0 call (native does so explicitly).
	static void Helper_5C00C0(ScriptThread* thread, int* indexPtr)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !indexPtr || !node || !node->m_Parameters)
			return;
		if (node)
			node->_86B4B0(4);
		const uint32_t s0 = Struct14Word0(node);
		if (ListElemByType(216, s0, *indexPtr) == 0)
		{
			ScriptThread::CurrentScriptNode = node;
			uint32_t found = 0;
			Helper_5BCBA0(thread, &found);
			*indexPtr = (int)found;
			if (node)
				node->_86B4B0(6);
			SetParamWord(node, 0x1c, found);
			if (thread->HasSavedCallStack())
				return;
		}
		PollCache264Trigger399();
	}

	//  Purpose: rebuild s0 from the params[0x18] list with a zero
	//  second word per index (@0x5C0160, (thread, unused)):
	//  marker 4; for i in 0..count216(s0)-1: marker 4, marker 5,
	//  op11 set s0[i] = elem216(params[0x18] list, i) (already
	//  the stored value read back), marker 5, op11 set
	//  params[0x18] list[i] = 0; marker 4 per iteration. Ends
	//  (CurrentScriptNode restored) Helper_5C00C0(thread, &idx2).
	static void Helper_5C0160(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		if (node)
			node->_86B4B0(4);
		const uint32_t s0 = Struct14Word0(node);
		const int count = ListCountByType(216, s0);
		for (int i = 0; i <= count - 1; ++i)
		{
			if (node)
				node->_86B4B0(4);
			if (node)
				node->_86B4B0(5);
			List216Set(s0, i, ListElemByType(216, ParamWord(node, 0x18), i));
			if (node)
				node->_86B4B0(5);
			ListSetByType(216, ParamWord(node, 0x18), i, 0);
			if (node)
				node->_86B4B0(4);
		}
		int idx = 2;
		ScriptThread::CurrentScriptNode = node;
		Helper_5C00C0(thread, &idx);
	}

	//  Purpose: probe direction search (@0x5BA020, (thread,out3)):
	//  find a valid Navigator target point around this node.
	//  wp1 = GetWorldPos on the Common84 params[0x50] node,
	//  wp2 = GetWorldPos on the Cache params[0x260] node; the
	//  shared probe (GetSharedProbe on this node) is positioned
	//  at wp1 (SetPos, +0xF0 = 0.5, setter 0xF3 = 4.0,
	//  +0xE8 = Common params[0xD0]|params[0xBC], TriggerScript
	//  (0x44,0xAE)); every saved-callstack check returns at once
	//  without writing *out3. When |wp2-wp1|^2 > 1 it first
	//  probes Right*1.25, then Left*1.25, then wp2 itself
	//  (candidates converted on the Common84 player node);
	//  misses (or poll-119 <= 0.1, or up-dot-normal <= 0.8 on the
	//  probe's ClosestNormal) advance through the straight,
	//  (-1.25,0,0), (1.25,0,1.25), (-1.25,0,1.25) and (0,0,1.25)
	//  cascade around wp1 in the order of the native goto graph
	//  (a hit-fail at (+1.25,0,0) skips to (1.25,0,1.25)); all
	//  misses yield the zero vector. A probe triggers
	//  TriggerScript(0x47,0xB1,{hit,-1,candidate,point-up*2}) on
	//  the probe; success reads the probe's next-target point
	//  (@91CD80 on the probe object) and writes
	//  {x, y+0.1, z} to *out3.
	static void Helper_5BA020(ScriptThread* thread, float* out3)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !out3 || !node)
			return;
		auto bail = [&]() { return thread->HasSavedCallStack(); };
		Vector4f wp1(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const src50 = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x50))
			src50->GetWorldPos(wp1);
		if (bail())
			return;
		Vector4f wp2(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const cache260 = ParamNode(CacheScriptNode, 0x260))
			cache260->GetWorldPos(wp2);
		if (bail())
			return;
		CollisionProbe* probe = nullptr;
		node->GetSharedProbe(&probe);
		Node* const probeNode = probe;
		if (bail())
			return;
		if (probeNode)
			probeNode->TriggerGlobalScript(0xb8, nullptr);
		if (bail())
			return;
		if (probeNode)
			probeNode->SetPos(wp1);
		if (probeNode)
			*reinterpret_cast<float*>((char*)probeNode + 0xf0) = 0.5f;
		if (bail())
			return;
		{
			const float four = 4.0f;
			if (probeNode)
				probeNode->CallPropertySetter(0xf3, &four);
		}
		if (probeNode)
			*reinterpret_cast<uint32_t*>((char*)probeNode + 0xe8) =
				ParamWord(CommonScriptNode, 0xd0) | ParamWord(CommonScriptNode, 0xbc);
		if (bail())
			return;
		if (probeNode)
			probeNode->TriggerScript(0x44, 0xae, nullptr);
		if (bail())
			return;
		Node* const player = ParamNode(CommonScriptNode, 0x84);
		Vector4f result(0.0f, 0.0f, 0.0f, 0.0f);
		//  One probe block: 0 = miss, 1 = hit-but-rejected, 2 = success.
		auto probeBlock = [&](const Vector4f& candidate) -> int {
			if (bail())
				return 3;
			Vector4f up(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetUpVector(up);
			struct ProbeBuf { uint32_t hit; int32_t minus1; float cand[3]; float probePt[3]; };
			ProbeBuf buf{};
			buf.hit = 0;
			buf.minus1 = -1;
			buf.cand[0] = candidate.x;
			buf.cand[1] = candidate.y;
			buf.cand[2] = candidate.z;
			buf.probePt[0] = candidate.x - up.x * 2.0f;
			buf.probePt[1] = candidate.y - up.y * 2.0f;
			buf.probePt[2] = candidate.z - up.z * 2.0f;
			if (probeNode)
				probeNode->TriggerScript(0x47, 0xb1, (const uint8_t*)&buf);
			if (buf.hit == 0)
				return 0;
			float poll119 = 0.0f;
			if (probeNode)
				probeNode->GetScriptEntityPropertyValue(0x119, (uint8_t*)&poll119);
			Vector4f normal(0.0f, 0.0f, 0.0f, 0.0f);
			if (probe)
				probe->GetClosestNormal(normal);
			if (!(poll119 > 0.1f))
				return 1;
			Vector4f up2(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetUpVector(up2);
			const float dot = up2.x * normal.x + up2.y * normal.y + up2.z * normal.z;
			if (!(dot > 0.8f))
				return 1;
			Vector4f nt(0.0f, 0.0f, 0.0f, 0.0f);
			reinterpret_cast<Navigator*>(probeNode)->GetNextTargetPoint(nt);
			result = Vector4f(nt.x, nt.y + 0.1f, nt.z, nt.a);
			return 2;
		};
		auto convertCandidate = [&](const Vector4f& dir, const Vector4f& base) {
			Vector4f buf = dir;
			if (player)
				player->ConvertDirectionToWorldSpace((int*)&buf);
			return Vector4f(buf.x + base.x, buf.y + base.y, buf.z + base.z, buf.a);
		};
		const float dx = wp2.x - wp1.x;
		const float dy = wp2.y - wp1.y;
		const float dz = wp2.z - wp1.z;
		if (dx * dx + dy * dy + dz * dz > 1.0f)
		{
			Vector4f right(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetRightVector(right);
			const Vector4f rightDir(right.x * 1.25f, right.y * 1.25f, right.z * 1.25f, right.a);
			int res = probeBlock(convertCandidate(rightDir, wp2));
			if (res == 3)
				return;
			if (res != 2)
			{
				Vector4f left(0.0f, 0.0f, 0.0f, 0.0f);
				if (tBuiltin)
					tBuiltin->GetLeftVector(left);
				const Vector4f leftDir(left.x * 1.25f, left.y * 1.25f, left.z * 1.25f, left.a);
				res = probeBlock(convertCandidate(leftDir, wp2));
				if (res == 3)
					return;
				if (res != 2)
				{
					res = probeBlock(wp2);
					if (res == 3)
						return;
					if (res != 2)
						goto CascadeRight;
				}
			}
			goto Finish;
		}
	CascadeRight:
		{
			int res = probeBlock(convertCandidate(Vector4f(1.25f, 0.0f, 0.0f, 1.25f), wp1));
			if (res == 3)
				return;
			if (res == 2)
				goto Finish;
			if (res == 0)
			{
				res = probeBlock(convertCandidate(Vector4f(-1.25f, 0.0f, 0.0f, -1.25f), wp1));
				if (res == 3)
					return;
				if (res == 2)
					goto Finish;
			}
			goto CascadeDiagA;
		}
	CascadeDiagA:
		{
			int res = probeBlock(convertCandidate(Vector4f(1.25f, 0.0f, 1.25f, 1.25f), wp1));
			if (res == 3)
				return;
			if (res == 2)
				goto Finish;
		}
		{
			int res = probeBlock(convertCandidate(Vector4f(-1.25f, 0.0f, 1.25f, -1.25f), wp1));
			if (res == 3)
				return;
			if (res == 2)
				goto Finish;
		}
		{
			int res = probeBlock(convertCandidate(Vector4f(0.0f, 0.0f, 1.25f, 0.0f), wp1));
			if (res == 3)
				return;
			if (res == 2)
				goto Finish;
		}
		{
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			result = zeroVec;
		}
	Finish:
		out3[0] = result.x;
		out3[1] = result.y;
		out3[2] = result.z;
	}

	//  Purpose: park thread handler @0x5B9EA0 (field_60; thread
	//  handler for methods 0x13A/0x1D7/0x22C/0x2BE/0x352/0x3CF/
	//  0x3EA/0x53F; objdump + REA). State 0 falls into the park
	//  tail: state=1, sleep flags (bit24 set / bit25 clear),
	//  scene-time read (@48CD00), sleep deadline -1. States 1/2
	//  gate on 2 (result 1 = stay); gate result -1 and any other
	//  state pop (@48E470, no stack-size decrement: no Adjust in
	//  native).
	static void Handler_5B9EA0(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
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
		}
		else if (state != 0)
		{
			popTail();
			return;
		}
		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: park thread handler @0x5B9F10 (thread handler for
	//  methods 0x11E/0x26E; objdump + REA). State 0 sets state=1
	//  and SetSleepTime(-1.0f,false) (@48F2E0); states 1/2 gate
	//  on 2 with result 1 staying, every other outcome pops the
	//  callstack (@48E470, no stack-size decrement).
	static void Handler_5B9F10(ScriptThread* thread)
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
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
		}
		popTail();
	}

	//  Purpose: thread handler @0x5BDB40 (thread handler for
	//  methods 0x26D/0x26E/0x39C/0x3DA/0x3E5/0x3E6; objdump +
	//  REA). State 0: marker 7 on this node, params[0x20] = 0;
	//  when params[0x24] != 0, Helper_5BD1E0 (CurrentScriptNode
	//  restored to this node) then gate 1 into the poll section:
	//  poll property 4 on the Cache264 params[0x10] node,
	//  TriggerGlobalScript(0x399) on the result, gate 2 into the
	//  tail (state=3, SetSleepTime(-1.0f,false)). State 1 enters
	//  at gate 1; state 2 at gate 2 (into the tail); states 3/4
	//  gate on 4 into the tail. Any gate result -1 (or any other
	//  state) pops (@48E470, no stack-size decrement).
	static void Handler_5BDB40(ScriptThread* thread)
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
		auto tailSleep = [&]() {
			thread->SetCurrentStackState(3);
			thread->SetSleepTime(-1.0f, false);
		};
		if (state < 0 || state > 4)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3:
		case 4:
			if (!gate(4))
				return;
			tailSleep();
			return;
		case 0:
			break;
		}
		// State 0 body.
		if (node)
			node->_86B4B0(7);
		SetParamWord(node, 0x20, 0);
		if (ParamWord(node, 0x24) != 0)
		{
			ScriptThread::CurrentScriptNode = node;
			uint32_t outWord = 0;
			Helper_5BD1E0(thread, &outWord);
			goto Gate1;
		}
		goto PollSection;
	Gate1:
		if (!gate(1))
			return;
	PollSection:
		PollCache264Trigger399();
		goto Gate2;
	Gate2:
		if (!gate(2))
			return;
		tailSleep();
	}

	//  Purpose: speed-pitch thread handler @0x5C0420 (no methods;
	//  StoreMethodInformation target of State_5C0CB0; objdump +
	//  REA). State 0: AdjustStackSize(5), slot0 =
	//  Cache params[0x5A0] float * 100.0, slot1 = 15.0, send -7
	//  {0.01f} to the Cache params[0x280] node, gate 1 into the
	//  frame-wait tail with state=2. States 2/3 gate on 3:
	//  SetSpeedMultiplier(slot0) (@5010A0) on the Common84
	//  params[0x4C] and params[0x48] AnimLayers, slot2 = 0,
	//  slot3 = 1.0, into the shared section. States 4/5 gate on
	//  5 into the shared section: when slot1 < slot2: slot3 =
	//  0.4, send -7 {1.0} to Cache280, gate 6, restore both
	//  AnimLayers to the Cache params[0x5A0] value, send -4 to
	//  the params[0x10] node, gate 7, Helper_5C00C0(index 7),
	//  gate 8, slot4 = scene time + 200, into the deadline
	//  section; otherwise (slot1 >= slot2): slot3 -=
	//  RealTimePassed clamped to [0.4,1.0] above 0.4 (marker
	//  0xD6 on the Cache node, SoundSlot::TimePitchFactor =
	//  slot3), slot2 += RealTimePassed, state=4 frame wait.
	//  Deadline section (states 6/9/10 and the gate-8 fallout):
	//  slot4 <= now stores Handler_5BDB40 via
	//  StoreMethodInformation (@48CDF0) then gate 11 pops (a
	//  passing gate 11 also pops); slot4 > now sets
	//  slot3 = (slot3+1)*0.5 (marker 0xD6 on Cache,
	//  TimePitchFactor = slot3), state=9 frame wait. State 6
	//  enters at gate 6, state 7 at gate 7, state 8 at gate 8,
	//  states 9/10 at gate 10 into the deadline section. Any
	//  gate result -1 drops the 5-word frame and pops.
	static void Handler_5C0420(ScriptThread* thread)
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
		auto setSpeedMult = [&](Node* animNode, const float value) {
			if (auto* const anim = dynamic_cast<AnimLayer*>(animNode))
				anim->SetSpeedMultiplier(value);
		};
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
		auto frameWaitTail = [&]() {
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state < 0 || state > 0xb)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2:
		case 3:
			if (!gate(3))
				return;
			setSpeedMult(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x4c), slotF(0));
			setSpeedMult(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48), slotF(0));
			slotF(2) = 0.0f;
			slotF(3) = 1.0f;
			goto Shared;
		case 4:
		case 5:
			if (!gate(5))
				return;
			goto Shared;
		case 6: goto Gate6;
		case 7: goto Gate7;
		case 8: goto Gate8;
		case 9:
		case 10:
			if (!gate(10))
				return;
			goto Deadline;
		case 0xb: goto Gate11;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(5);
		slotF(0) = paramFloat(CacheScriptNode, 0x5a0) * 100.0f;
		slotF(1) = 15.0f;
		{
			const float v = 0.01f;
			uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&v) };
			SendScript(ParamNode(CacheScriptNode, 0x280), -7, buf);
		}
	Gate1:
		if (!gate(1))
			return;
		thread->SetCurrentStackState(2);
		frameWaitTail();
		return;
	Shared:
		if (slotF(1) >= slotF(2))
			goto Decay;
		slotF(3) = 0.4f;
		{
			const float v = 1.0f;
			uint32_t buf[1] = { *reinterpret_cast<const uint32_t*>(&v) };
			SendScript(ParamNode(CacheScriptNode, 0x280), -7, buf);
		}
	Gate6:
		if (!gate(6))
			return;
		setSpeedMult(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x4c), paramFloat(CacheScriptNode, 0x5a0));
		setSpeedMult(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48), paramFloat(CacheScriptNode, 0x5a0));
		SendScript(ParamNode(node, 0x10), -4, nullptr);
	Gate7:
		if (!gate(7))
			return;
		{
			int idx = 7;
			ScriptThread::CurrentScriptNode = node;
			Helper_5C00C0(thread, &idx);
		}
	Gate8:
		if (!gate(8))
			return;
		thread->CurrentLocalSlot(4) = (int)thread->GetSceneTime() + 200;
		goto Deadline;
	Decay:
		slotF(3) = slotF(3) - Scene::RealTimePassed;
		if (slotF(3) > 0.4f)
		{
			float v = slotF(3);
			if (v < 0.4f)
				v = 0.4f;
			else if (v > 1.0f)
				v = 1.0f;
			slotF(3) = v;
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xd6);
			SoundSlot::TimePitchFactor = slotF(3);
		}
		slotF(2) = Scene::RealTimePassed + slotF(2);
		thread->SetCurrentStackState(4);
		frameWaitTail();
		return;
	Deadline:
		if ((uint32_t)thread->CurrentLocalSlot(4) <= (uint32_t)thread->GetSceneTime())
		{
			thread->StoreMethodInformation(&Handler_5C0420, -1, &Handler_5BDB40,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[270]);
			goto Gate11;
		}
		slotF(3) = (slotF(3) + 1.0f) * 0.5f;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xd6);
		SoundSlot::TimePitchFactor = slotF(3);
		thread->SetCurrentStackState(9);
		frameWaitTail();
		return;
	Gate11:
		if (!gate(11))
			return;
		popTail();
	}

	//  Purpose: powerup-activation thread handler @0x5BF2F0
	//  (thread handler for methods 0x26D/0x26E/0x270/0x616;
	//  objdump + REA). State 0: AdjustStackSize(9), marker 7,
	//  params[0x20] = params[0x1C], marker 4 twice, op11 set
	//  s0[params[0x1C]] = element216(s0, params[0x1C]) - 1, send
	//  -8 {params[0x1C], 60.0f} to the params[0x10] node, gate 1.
	//  Modes 2/10 (gate 2/4), mode 9 (gate 6 -> slot5 = 15.0,
	//  slot6 = 0, send -62, gate 7, send -8 {slot5} to the
	//  params[0x08] node, gate 8, Cache254-params[0x3C]-15
	//  section gates 9/10 into the slot6 timer at LAB_B6D), mode
	//  3 (the params[0x04]-struct rebuild: slots 0-8 built from
	//  poll 0x1F0 / elem334/216 tests with Cache3BC polls, then
	//  send -26 {6} to params[0x04], gate 0x11, send -66, gate
	//  0x12, send -84 {params[0x1C]} to the parent's params[0x48]
	//  node, gate 0x13 into the tail) and modes 4/6/8 (optional
	//  699-block, send -66 gate 0x17, send -84 gate 0x18) each
	//  branch on the shared condition
	//  699 < Cache274 params[0x04] - Cache254->0x3C params[0x104]:
	//  marker 0xFF on the Cache node, send -15 {elem65(Cache
	//  params[0x47C] list, mode index), Common84 word} to the
	//  Cache254 params[0x3C] node (mode indices 10->2, 2->1,
	//  9->5, 3->3, 4->0, 6->4, 8->7), then its gate. Timer
	//  section (states 11/12 gate 0xC): slot6 <= slot5 advances
	//  slot6 by TimePassed and re-parks at state 0xB, else send
	//  -47 to params[0x04], gate 0xD, TriggerGlobalScript
	//  (0x270, {9}) on this node, gate 0xE,
	//  StoreMethodInformation (@48CDF0) to Handler_5BDB40, gate
	//  0xF into the tail. Tail (LAB_5BF612): state=0x19,
	//  SetSleepTime(-1.0f,false). States 25/26 gate on 0x1A with
	//  a passing gate popping; any gate result -1 drops the
	//  9-word frame and pops.
	static void Handler_5BF2F0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto popTail = [&]() {
			for (int i = 0; i < 9; ++i)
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
			thread->SetCurrentStackState(0x19);
			thread->SetSleepTime(-1.0f, false);
		};
		auto modeWord = [&]() { return ParamWord(node, 0x1c); };
		auto cache699 = [&]() -> bool {
			const int32_t a = (int32_t)ParamWord(ParamNode(CacheScriptNode, 0x274), 0x04);
			const int32_t b = (int32_t)ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), 0x104);
			return (a - b) > 699;
		};
		auto sendCache47C = [&](const int elemIndex, const int gateIndex) -> bool {
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xff);
			const uint32_t elem = ListElemByType(65, ParamWord(CacheScriptNode, 0x47c), elemIndex);
			uint32_t buf[2] = { elem, ParamWord(CommonScriptNode, 0x84) };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -15, buf);
			return gate(gateIndex);
		};
		if (state < 0 || state > 0x1a)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3: goto Gate3;
		case 4: goto Gate4;
		case 5: goto Gate5;
		case 6: goto Gate6;
		case 7: goto Gate7;
		case 8: goto Gate8;
		case 9:
			if (!gate(9))
				return;
			goto Timer;
		case 10:
			if (!gate(10))
				return;
			goto Timer;
		case 0xb:
		case 0xc:
			if (!gate(0xc))
				return;
			goto Timer;
		case 0xd: goto Gate13;
		case 0xe: goto Gate14;
		case 0xf: goto Gate15;
		case 0x10:
			if (!gate(0x10))
				return;
			goto Gate17Entry;
		case 0x11: goto Gate17Entry;
		case 0x12: goto Gate18Entry;
		case 0x13: goto Gate19Entry;
		case 0x14: goto Gate20Entry;
		case 0x15: goto Gate21Entry;
		case 0x16: goto Gate22Entry;
		case 0x17: goto Gate23Entry;
		case 0x18: goto Gate24Entry;
		case 0x19:
		case 0x1a:
			if (!gate(0x1a))
				return;
			popTail();
			return;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(9);
		if (node)
			node->_86B4B0(7);
		SetParamWord(node, 0x20, ParamWord(node, 0x1c));
		if (node)
			node->_86B4B0(4);
		if (node)
			node->_86B4B0(4);
		{
			const uint32_t s0 = Struct14Word0(node);
			const int mode = (int)modeWord();
			List216Set(s0, mode, ListElemByType(216, s0, mode) - 1);
		}
		{
			const float sixty = 60.0f;
			uint32_t buf[2] = { modeWord(), *reinterpret_cast<const uint32_t*>(&sixty) };
			SendScript(ParamNode(node, 0x10), -8, buf);
		}
	Gate1:
		if (!gate(1))
			return;
		if (modeWord() == 10)
		{
			if (cache699())
			{
				if (!sendCache47C(2, 2))
					return;
			}
			SendScript(ParamNode(node, 0x04), -64, nullptr);
		Gate3:
			if (!gate(3))
				return;
			tailSleep();
			return;
		}
		if (modeWord() == 2)
		{
			if (cache699())
			{
				if (!sendCache47C(1, 4))
					return;
			}
			SendScript(ParamNode(node, 0x04), -60, nullptr);
		Gate5:
			if (!gate(5))
				return;
			tailSleep();
			return;
		}
		if (modeWord() == 9)
		{
			if (cache699())
			{
				if (!sendCache47C(5, 6))
					return;
			}
			slotF(5) = 15.0f;
			slotF(6) = 0.0f;
			SendScript(ParamNode(node, 0x04), -62, nullptr);
		Gate7:
			if (!gate(7))
				return;
			{
				uint32_t buf[1] = { (uint32_t)thread->CurrentLocalSlot(5) };
				SendScript(ParamNode(node, 0x08), -8, buf);
			}
		Gate8:
			if (!gate(8))
				return;
			if (ParamWord(CacheScriptNode, 0x5b4) == 0 &&
			    ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), 0xc4) == 0)
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xd6);
				Node* const cache3d8 = ParamNode(CacheScriptNode, 0x3d8);
				uint32_t buf[2] = { ListElemByType(65, ParamWord(CacheScriptNode, 0x3d8), 110), 0 };
				SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -15, buf);
				(void)cache3d8;
			Gate9:
				if (!gate(9))
					return;
				goto Timer;
			}
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xd6);
				uint32_t buf[2] = {
					ListElemByType(65, ParamWord(CacheScriptNode, 0x3d8), 111),
					ParamWord(CommonScriptNode, 0x84),
				};
				SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -15, buf);
			Gate10:
				if (!gate(10))
					return;
			}
			goto Timer;
		}
		if (modeWord() == 3)
		{
			if (cache699())
			{
				if (!sendCache47C(3, 0x10))
					return;
			}
			Node* const p04 = ParamNode(node, 0x04);
			if (ParamWord(p04, 0x28) == 0)
			{
				thread->CurrentLocalSlot(0) = -1;
			}
			else
			{
				thread->CurrentLocalSlot(0) = (int)ParamWord(ParamNode(p04, 0x20), 0x14);
			}
			thread->CurrentLocalSlot(1) = 0;
			thread->CurrentLocalSlot(2) = 0;
			thread->CurrentLocalSlot(4) = 0;
			thread->CurrentLocalSlot(3) = 0;
			Node* const cache3bc = ParamNode(CacheScriptNode, 0x3bc);
			if (cache3bc)
				cache3bc->_86B4B0(0xcf);
			{
				Node* const pcNode = (Node*)(uintptr_t)ListElemByType(65, ParamWord(cache3bc, 0x04), 6);
				uint32_t poll1f0 = 0;
				if (pcNode && IsRegisteredNode(pcNode) && pcNode->m_ScriptEntity)
					pcNode->GetScriptEntityPropertyValue(0x1f0, (uint8_t*)&poll1f0);
				thread->CurrentLocalSlot(7) = (int)poll1f0;
			}
			const uint32_t s0of04 = Struct14Word0(p04);
			if (p04)
				p04->_86B4B0(2);
			if ((int32_t)ListElemByType(334, s0of04, thread->CurrentLocalSlot(7)) == 0)
			{
				if (p04)
					p04->_86B4B0(2);
				ListSetByType(334, s0of04, thread->CurrentLocalSlot(7), 1);
				thread->CurrentLocalSlot(1) = 1;
			}
			uint32_t structPtr04 = ParamWord(p04, 0x14);
			auto structWordAt = [&](const int off) -> uint32_t {
				return structPtr04 ? *(const uint32_t*)(uintptr_t)(structPtr04 + off) : 0;
			};
			if (p04)
				p04->_86B4B0(2);
			if ((int32_t)ListElemByType(216, structWordAt(0x10), 6) == 0 ||
			    (p04->_86B4B0(2), (int32_t)ListElemByType(216, structWordAt(0x14), 6) == 0))
			{
				if (p04)
					p04->_86B4B0(2);
				if (cache3bc)
					cache3bc->_86B4B0(0xcf);
				uint32_t pollA76 = 0;
				{
					Node* const pcNode = (Node*)(uintptr_t)ListElemByType(65, ParamWord(cache3bc, 0x04), 6);
					if (pcNode && IsRegisteredNode(pcNode) && pcNode->m_ScriptEntity)
						pcNode->GetScriptEntityPropertyValue(0xa76, (uint8_t*)&pollA76);
				}
				List216Set(structWordAt(0x10), 6, pollA76);
				if (p04)
					p04->_86B4B0(2);
				if (cache3bc)
					cache3bc->_86B4B0(0xcf);
				uint32_t pollA76b = 0;
				{
					Node* const pcNode = (Node*)(uintptr_t)ListElemByType(65, ParamWord(cache3bc, 0x04), 6);
					if (pcNode && IsRegisteredNode(pcNode) && pcNode->m_ScriptEntity)
						pcNode->GetScriptEntityPropertyValue(0xa76, (uint8_t*)&pollA76b);
				}
				List216Set(structWordAt(0x14), 6, pollA76b);
				thread->CurrentLocalSlot(8) = 1;
			}
			if (p04)
				p04->_86B4B0(2);
			if ((int32_t)ListElemByType(334, s0of04, thread->CurrentLocalSlot(7)) == 0)
			{
				if (p04)
					p04->_86B4B0(2);
				ListSetByType(334, s0of04, thread->CurrentLocalSlot(7), 1);
				thread->CurrentLocalSlot(2) = 1;
			}
			if (ParamWord(ParamNode(CacheScriptNode, 0x2b0), 0x198) == 0)
			{
				Node* const cache2b0 = ParamNode(CacheScriptNode, 0x2b0);
				if (cache2b0)
					cache2b0->_86B4B0(0x5e);
				SetParamWord(cache2b0, 0x198, 1);
				thread->CurrentLocalSlot(3) = 1;
			}
			{
				uint32_t buf[1] = { 6 };
				SendScript(ParamNode(node, 0x04), -26, buf);
			}
		Gate17:
			if (!gate(0x11))
				return;
			SendScript(ParamNode(node, 0x04), -66, nullptr);
		Gate18:
			if (!gate(0x12))
				return;
			{
				uint32_t buf[1] = { modeWord() };
				SendScript(ParamNode(node->m_Parent, 0x48), -84, buf);
			}
		Gate19:
			if (!gate(0x13))
				return;
			tailSleep();
			return;
		}
		if (modeWord() == 4 || modeWord() == 6 || modeWord() == 8)
		{
			if (cache699())
			{
				if (modeWord() == 4)
				{
					if (!sendCache47C(0, 0x14))
						return;
				}
				else if (modeWord() == 6)
				{
					if (!sendCache47C(4, 0x15))
						return;
				}
				else
				{
					if (!sendCache47C(7, 0x16))
						return;
				}
			}
			SendScript(ParamNode(node, 0x04), -66, nullptr);
		Gate23:
			if (!gate(0x17))
				return;
			{
				uint32_t buf[1] = { modeWord() };
				SendScript(ParamNode(node->m_Parent, 0x48), -84, buf);
			}
		Gate24:
			if (!gate(0x18))
				return;
			tailSleep();
			return;
		}
		tailSleep();
		return;
	Gate2:
		if (!gate(2))
			return;
		SendScript(ParamNode(node, 0x04), -64, nullptr);
		goto Gate3;
	Gate4:
		if (!gate(4))
			return;
		SendScript(ParamNode(node, 0x04), -60, nullptr);
		goto Gate5;
	Gate6:
		if (!gate(6))
			return;
		slotF(5) = 15.0f;
		slotF(6) = 0.0f;
		SendScript(ParamNode(node, 0x04), -62, nullptr);
		goto Gate7;
	Gate9Entry:
		if (!gate(9))
			return;
		goto Timer;
	Gate10Entry:
		if (!gate(10))
			return;
		goto Timer;
	Gate13:
		if (!gate(0xd))
			return;
		{
			uint32_t buf[1] = { 9 };
			if (node)
				node->TriggerGlobalScript(0x270, buf);
		}
	Gate14:
		if (!gate(0xe))
			return;
		thread->StoreMethodInformation(&Handler_5BF2F0, -1, &Handler_5BDB40,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[270]);
	Gate15:
		if (!gate(0xf))
			return;
		tailSleep();
		return;
	Gate17Entry:
		if (!gate(0x11))
			return;
		SendScript(ParamNode(node, 0x04), -66, nullptr);
		goto Gate18Entry;
	Gate18Entry:
		if (!gate(0x12))
			return;
		{
			uint32_t buf[1] = { modeWord() };
			SendScript(ParamNode(node->m_Parent, 0x48), -84, buf);
		}
	Gate19Entry:
		if (!gate(0x13))
			return;
		tailSleep();
		return;
	Gate20Entry:
		if (!gate(0x14))
			return;
		SendScript(ParamNode(node, 0x04), -66, nullptr);
		goto Gate23Entry;
	Gate21Entry:
		if (!gate(0x15))
			return;
		SendScript(ParamNode(node, 0x04), -66, nullptr);
		goto Gate23Entry;
	Gate22Entry:
		if (!gate(0x16))
			return;
		SendScript(ParamNode(node, 0x04), -66, nullptr);
		goto Gate23Entry;
	Gate23Entry:
		if (!gate(0x17))
			return;
		{
			uint32_t buf[1] = { modeWord() };
			SendScript(ParamNode(node->m_Parent, 0x48), -84, buf);
		}
	Gate24Entry:
		if (!gate(0x18))
			return;
		tailSleep();
		return;
	Timer:
		if (slotF(6) <= slotF(5))
		{
			slotF(6) = slotF(6) + Scene::TimePassed;
			thread->SetCurrentStackState(0xb);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
		SendScript(ParamNode(node, 0x04), -47, nullptr);
		goto Gate13;
	}

	//  Purpose: powerup target thread handler @0x5BDD60 (thread
	//  handler for methods 0x26E/0x270/0x330/0x349; objdump +
	//  REA). State 0: AdjustStackSize(0x13), ReturnNew empty
	//  list65 into slots 14/15, slot6 = 2.0, slot7 = 0, slot2 =
	//  the params[0x0C] node's params[0x10C] (params[0x1C] == 8)
	//  or params[0x110] target node word; setter 0x282 = 0 on the
	//  target, slot1 = poll 3 on the target; when nonzero setter
	//  0x282 = 1, TriggerGlobalScript(0x2AB) on the target, gate
	//  1, send -10 {slot1} to the Cache254 params[0x40] node,
	//  gate 2 into the main section. Main section: poll 0x282 on
	//  the target -- nonzero: when slot7 > slot6, setter 0x282 =
	//  0, Helper_5BCA00, gate 3, StoreMethodInformation
	//  (@48CDF0) to Handler_5BDB40, gate 4; slot7 += TimePassed,
	//  state=5 frame wait. Zero: GetUserType|0x80 ->
	//  SetUserType on the target, setter 0x287 = 0,
	//  Helper_5BA020 into slots 3-5, gate 7; zero-vector compare
	//  (zero -> Helper_5BCA00, gate 8, Store, gate 9), then
	//  SetWorldPos/slots3-5 on the target, gate 10, player
	//  GetWorldOrient, SetWorldOrient on the target, gate 11,
	//  setter 0x287 = 0, the params[0x1C]==8 Cache420 random
	//  setter 0x285/0x286 chain (elem65 indices 1/0, rand<0.6,
	//  then rand<=0.5 int picks 13/14, 9/10 or 7/8), setter
	//  0x2A8 (13 when mode 8 else 18), Helper_62E110 under
	//  Common on slot2, gate 12, slot7 = 0 into the E52F
	//  section. E52F: poll 0x280 on the target -- != 2: when
	//  slot7 > slot6, Helper_62E140 under Common on slot2, gate
	//  0xD, Helper_5BCA00, gate 0xE, Store, gate 0xF; slot7 +=
	//  TimePassed, state=0x10 frame wait. == 2: poll 3 / poll
	//  0x23 on the target, TriggerGlobalScript(0x17C,{0,-1,0})
	//  on the poll-3 result, gate 0x12, poll 3 -> poll 0xF ->
	//  setter 0xE0 = 1.0 on the 0xF result, poll 3 -> poll 0xF5
	//  on the poll-3 result -> setter 0xE0 = 1.0 on that result,
	//  send -5 {slot2,5} and -4 {slot2,5,25.0} to the Cache254
	//  params[0x50] node (gates 0x13/0x14), poll 0x2A8 on the
	//  target: != 0x12 sends -15 {elem65(Cache3D8,94), slot2}
	//  to Cache254 params[0x3C] (marker 0xD6 on the Cache3D8
	//  node), gate 0x20 into state=0x21 sleep -1; == 0x12 clears
	//  slot14 (op3), slot8 = 0, slot11 = 2.5, slot12 = 0x100000,
	//  QuadTreeQuery {0,parent world pos,20.0,slot12,0} into
	//  slot15 (Delete first), gate 0x15, then walks slot15
	//  (slot16 from -1) calling Helper_5B9FA0 for entries that
	//  are neither the Common84 player nor its poll 3 (gate
	//  0x16 per call); Cache5B4/Cache254-3C-params0xC4 clear
	//  sends -15 {elem65(Cache3D8,145),0} (gate 0x17) into the
	//  BEB68 timer. BEB68: slot8/slot11 -= RealTimePassed;
	//  slot8 > 0 and slot11 <= 0: slot11 = 7, re-query (30.0),
	//  gate 0x19, erase from slot15 every slot14 entry found by
	//  index-of (op7/op4), then walk slot15 (slot18): entries
	//  passing the player/poll-3 tests poll 0x372/0x618/0x372/
	//  0x619 chain on the entry and its 0x372 result; when the
	//  0x619 float beats the 0x618 value, draw Rand_integer
	//  (bound 3) into slot9 (re-drawn while equal to slot10,
	//  slot10 = slot9) and send -15 {elem65(Cache3D8,
	//  127/143/144 for 0/1/2), entry} (gates 0x1A/0x1B/0x1C) --
	//  other draws go straight to the push section. slot8 <= 0:
	//  Rand_number, Rand_integer (bound 3) + 116 (<= 0.5) or
	//  + 91, send -15 {elem65(Cache3D8, slot9), slot2}, gate
	//  0x18, slot8 = 8. Push section (LAB_115): op9 push_back
	//  the entry onto slot14, Helper_5B9FA0 on it, gate 0x1D,
	//  state=0x1E frame wait. States 30/31 gate on 0x1F into
	//  BEB68; states 33/34 gate on 0x22 into the pop. Pop tail:
	//  Delete slots 14/15 (@8718D0), stack size -= 0x13, pop.
	//  Any gate result -1 takes the pop tail.
	static void Handler_5BDD60(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		auto popTail = [&]() {
			if (list65)
			{
				list65->Delete((char*)&thread->CurrentLocalSlot(14));
				list65->Delete((char*)&thread->CurrentLocalSlot(15));
			}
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
		auto frameWaitTail = [&]() {
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto target2 = [&]() -> Node* {
			return (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(2);
		};
		auto setWordProp = [&](Node* n, const uint32_t prop, const uint32_t value) {
			if (n)
				n->CallPropertySetter(prop, &value);
		};
		auto pollWordProp = [&](Node* n, const uint32_t prop, uint32_t& out) {
			out = 0;
			if (n && IsRegisteredNode(n) && n->m_ScriptEntity)
				n->GetScriptEntityPropertyValue((const int)prop, (uint8_t*)&out);
		};
		Vector4f vecA(0.0f, 0.0f, 0.0f, 0.0f);
		Vector4f vecB(0.0f, 0.0f, 0.0f, 0.0f);
		uint32_t qbuf[7] = { 0, 0, 0, 0, 0, 0, 0 };
		uint32_t buf2[2] = { 0, 0 };
		uint32_t buf3[3] = { 0, 0, 0 };
		uint32_t buf4[4] = { 0, 0, 0, 0 };
		uint32_t wordA = 0;
		uint32_t wordB = 0;
		float floatA = 0.0f;
		//	Hoisted declarations (goto-over-init fix): variables whose
		//	initializers were crossed by switch-state gotos are declared
		//	here, before the switch; sites assign to them in place.
		Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
		int slot2intE52F = 0;
		Node* cache3d8HN = nullptr;
		uint32_t elemWordHN = 0;
		uint32_t poll3wordHN = 0;
		int local60HN = 0;
		Node* elemNodeHN = nullptr;
		uint32_t poll372aHN = 0;
		uint32_t poll618HN = 0;
		uint32_t poll372bHN = 0;
		float poll619HN = 0.0f;
		auto randInt3HN = [&]() -> int {
			int rbuf[2] = { 0, 3 };
			if (tBuiltin)
				tBuiltin->Rand_integer(rbuf);
			return rbuf[0];
		};
		int drawHN = 0;
		int elemIndexHN = 0;
		float randNumHN = 0.0f;
		int rbufHN[2] = { 0, 0 };
		if (state < 0 || state > 0x22)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3: goto Gate3;
		case 4: goto Gate4;
		case 5:
		case 6: goto Gate6;
		case 7: goto Gate7;
		case 8: goto Gate8S;
		case 9: goto Gate9S;
		case 10: goto Gate10;
		case 11: goto Gate11;
		case 12: goto Gate12;
		case 13: goto Gate13;
		case 14: goto Gate14;
		case 15: goto Gate15;
		case 16:
		case 17: goto Gate17;
		case 18: goto Gate18;
		case 19: goto Gate19;
		case 20: goto Gate20;
		case 21: goto Gate21;
		case 22: goto Gate22;
		case 23: goto Gate23;
		case 24: goto Gate24;
		case 25: goto Gate25;
		case 26: goto Gate26;
		case 27: goto Gate27;
		case 28: goto Gate28;
		case 29: goto Gate29;
		case 30:
		case 31: goto Gate31;
		case 32: goto Gate32;
		case 33:
		case 34:
			if (!gate(0x22))
				return;
			popTail();
			return;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(0x13);
		if (list65)
		{
			list65->ReturnNew((char*)&thread->CurrentLocalSlot(14));
			list65->ReturnNew((char*)&thread->CurrentLocalSlot(15));
		}
		slotF(6) = 2.0f;
		slotF(7) = 0.0f;
		thread->CurrentLocalSlot(2) = (int)ParamWord(ParamNode(node, 0x0c),
			ParamWord(node, 0x1c) == 8 ? 0x10c : 0x110);
		setWordProp(target2(), 0x282, 0);
		PollEntityProp_869E80(target2(), 3, wordA);
		thread->CurrentLocalSlot(1) = (int)wordA;
		if (wordA == 0)
			goto LabDF2F;
		setWordProp(target2(), 0x282, 1);
		if (Node* const t2 = target2())
			if (IsRegisteredNode(t2))
				t2->TriggerGlobalScript(0x2ab, nullptr);
	Gate1:
		if (!gate(1))
			return;
		{
			buf2[0] = (uint32_t)thread->CurrentLocalSlot(1);
			buf2[1] = 0;
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -10, buf2);
		}
	Gate2:
		if (!gate(2))
			return;
		goto LabDF2F;
	Gate6:
		if (!gate(6))
			return;
	LabDF2F:
		pollWordProp(target2(), 0x282, wordA);
		if ((int32_t)wordA != 0)
		{
			if (slotF(7) > slotF(6))
			{
				setWordProp(target2(), 0x282, 0);
				ScriptThread::CurrentScriptNode = node;
				Helper_5BCA00(thread, 0);
			Gate3:
				if (!gate(3))
					return;
				thread->StoreMethodInformation(&Handler_5BDD60, -1, &Handler_5BDB40,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[270]);
			Gate4:
				if (!gate(4))
					return;
			}
			slotF(7) = Scene::TimePassed + slotF(7);
			thread->SetCurrentStackState(5);
			frameWaitTail();
			return;
		}
		{
			const int userType = target2() ? target2()->GetUserType() : 0;
			if (target2())
				target2()->SetUserType(userType | 0x80);
		}
		setWordProp(target2(), 0x287, 0);
		ScriptThread::CurrentScriptNode = node;
		{
			float outVec[3] = { 0.0f, 0.0f, 0.0f };
			Helper_5BA020(thread, outVec);
			slotF(3) = outVec[0];
			slotF(4) = outVec[1];
			slotF(5) = outVec[2];
		}
	Gate7:
		if (!gate(7))
			return;
		{
			zeroVec = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			if (slotF(3) == zeroVec.x && slotF(4) == zeroVec.y && slotF(5) == zeroVec.z)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_5BCA00(thread, 0);
			Gate8S:
				if (!gate(8))
					return;
				thread->StoreMethodInformation(&Handler_5BDD60, -1, &Handler_5BDB40,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[270]);
			Gate9S:
				if (!gate(9))
					return;
			}
		}
		{
			buf4[0] = (uint32_t)thread->CurrentLocalSlot(3);
			buf4[1] = (uint32_t)thread->CurrentLocalSlot(4);
			buf4[2] = (uint32_t)thread->CurrentLocalSlot(5);
			buf4[3] = 0;
			if (Node* const t2 = target2())
				t2->SetWorldPos((int*)buf4);
		}
	Gate10:
		if (!gate(10))
			return;
		{
			int orientBuf[4] = { 0, 0, 0, 0 };
			if (Node* const player = ParamNode(CommonScriptNode, 0x84))
				player->GetWorldOrient(orientBuf);
			Orientation orient{};
			std::memcpy(&orient, orientBuf, sizeof(orientBuf));
			if (Node* const t2 = target2())
				t2->SetWorldOrient(orient);
		}
	Gate11:
		if (!gate(11))
			return;
		setWordProp(target2(), 0x287, 0);
		{
			uint32_t setter2A8 = 18;
			if (ParamWord(node, 0x1c) == 8)
			{
				Node* const cache420 = ParamNode(CacheScriptNode, 0x420);
				auto randNumber = [&]() -> float {
					float r = 0.0f;
					if (tBuiltin)
						tBuiltin->Rand_number(&r);
					return r;
				};
				if (cache420)
					cache420->_86B4B0(0xe8);
				float r1 = randNumber();
				const uint32_t elem1 = ListElemByType(65, ParamWord(CacheScriptNode, 0x420), 1);
				if (elem1 == 0 || r1 >= 0.6f)
				{
					if (cache420)
						cache420->_86B4B0(0xe8);
					const float r2 = randNumber();
					const uint32_t elem0 = ListElemByType(65, ParamWord(CacheScriptNode, 0x420), 0);
					if (elem0 == 0 || r2 >= 0.6f)
					{
						setWordProp(target2(), 0x285, 3);
						const float r3 = randNumber();
						setWordProp(target2(), 0x286, r3 <= 0.5f ? 13u : 14u);
					}
					else
					{
						setWordProp(target2(), 0x285, 0);
						const float r3 = randNumber();
						setWordProp(target2(), 0x286, r3 <= 0.5f ? 9u : 10u);
					}
				}
				else
				{
					setWordProp(target2(), 0x285, 1);
					const float r3 = randNumber();
					setWordProp(target2(), 0x286, r3 <= 0.5f ? 7u : 8u);
				}
				setter2A8 = 13;
			}
			setWordProp(target2(), 0x2a8, setter2A8);
		}
		{
			int slot2int = thread->CurrentLocalSlot(2);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot2int);
			ScriptThread::CurrentScriptNode = node;
		}
	Gate12:
		if (!gate(12))
			return;
		slotF(7) = 0.0f;
		goto E52F;
	Gate17:
		if (!gate(0x11))
			return;
	E52F:
		pollWordProp(target2(), 0x280, wordA);
		if ((int32_t)wordA != 2)
		{
			if (slotF(7) > slotF(6))
			{
				slot2intE52F = thread->CurrentLocalSlot(2);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot2intE52F);
			Gate13:
				if (!gate(0xd))
					return;
				ScriptThread::CurrentScriptNode = node;
				Helper_5BCA00(thread, 0);
			Gate14:
				if (!gate(0xe))
					return;
				thread->StoreMethodInformation(&Handler_5BDD60, -1, &Handler_5BDB40,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[270]);
			Gate15:
				if (!gate(0xf))
					return;
			}
			slotF(7) = Scene::TimePassed + slotF(7);
			thread->SetCurrentStackState(0x10);
			frameWaitTail();
			return;
		}
		PollEntityProp_869E80(target2(), 3, wordA);
		PollEntityProp_869E80((Node*)(uintptr_t)wordA, 0x23, wordB);
		{
			const float negOne = -1.0f;
			buf3[0] = 0;
			buf3[1] = *reinterpret_cast<const uint32_t*>(&negOne);
			buf3[2] = 0;
			Node* const pollNode = (Node*)(uintptr_t)wordA;
			if (pollNode && IsRegisteredNode(pollNode))
				pollNode->TriggerGlobalScript(0x17c, buf3);
		}
	Gate18:
		if (!gate(0x12))
			return;
		PollEntityProp_869E80(target2(), 3, wordA);
		PollEntityProp_869E80((Node*)(uintptr_t)wordA, 0xf, wordB);
		{
			const float one = 1.0f;
			uint32_t bits = *reinterpret_cast<const uint32_t*>(&one);
			Node* const bNode = (Node*)(uintptr_t)wordB;
			if (bNode)
				bNode->CallPropertySetter(0xe0, &bits);
		}
		PollEntityProp_869E80(target2(), 3, wordA);
		pollWordProp((Node*)(uintptr_t)wordA, 0xf5, wordB);
		{
			const float one = 1.0f;
			uint32_t bits = *reinterpret_cast<const uint32_t*>(&one);
			Node* const bNode = (Node*)(uintptr_t)wordB;
			if (bNode)
				bNode->CallPropertySetter(0xe0, &bits);
		}
		buf2[0] = (uint32_t)thread->CurrentLocalSlot(2);
		buf2[1] = 5;
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50), -5, buf2);
	Gate19:
		if (!gate(0x13))
			return;
		{
			const float twentyFive = 25.0f;
			buf3[0] = (uint32_t)thread->CurrentLocalSlot(2);
			buf3[1] = 5;
			buf3[2] = *reinterpret_cast<const uint32_t*>(&twentyFive);
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50), -4, buf3);
		}
	Gate20:
		if (!gate(0x14))
			return;
		pollWordProp(target2(), 0x2a8, wordA);
		if ((int32_t)wordA != 0x12)
		{
			cache3d8HN = ParamNode(CacheScriptNode, 0x3d8);
			if (cache3d8HN)
				cache3d8HN->_86B4B0(0xd6);
			buf2[0] = ListElemByType(65, ParamWord(CacheScriptNode, 0x3d8), 94);
			buf2[1] = (uint32_t)thread->CurrentLocalSlot(2);
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -15, buf2);
		Gate32:
			if (!gate(0x20))
				return;
			thread->SetCurrentStackState(0x21);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		{
			uint32_t slot14copy = (uint32_t)thread->CurrentLocalSlot(14);
			if (list65)
			{
				int* pp[1] = { (int*)&slot14copy };
				list65->PerformOperation(3, pp);
			}
		}
		slotF(8) = 0.0f;
		slotF(11) = 2.5f;
		thread->CurrentLocalSlot(12) = 0x100000;
		if (Node* const parent = node ? node->m_Parent : nullptr)
			parent->GetWorldPos(vecA);
		qbuf[0] = 0;
		qbuf[1] = *reinterpret_cast<const uint32_t*>(&vecA.x);
		qbuf[2] = *reinterpret_cast<const uint32_t*>(&vecA.y);
		qbuf[3] = *reinterpret_cast<const uint32_t*>(&vecA.z);
		{
			const float twenty = 20.0f;
			qbuf[4] = *reinterpret_cast<const uint32_t*>(&twenty);
		}
		qbuf[5] = (uint32_t)thread->CurrentLocalSlot(12);
		qbuf[6] = 0;
		if (tBuiltin)
			tBuiltin->QuadTreeQuery((int*)qbuf);
		if (list65)
			list65->Delete((char*)&thread->CurrentLocalSlot(15));
		thread->CurrentLocalSlot(15) = (int)qbuf[0];
	Gate21:
		if (!gate(0x15))
			return;
		thread->CurrentLocalSlot(16) = -1;
		while (true)
		{
			thread->CurrentLocalSlot(16) += 1;
			if (ListCountByType(65, (uint32_t)thread->CurrentLocalSlot(15)) <= thread->CurrentLocalSlot(16))
				break;
			elemWordHN = ListElemByType(65, (uint32_t)thread->CurrentLocalSlot(15), thread->CurrentLocalSlot(16));
			thread->CurrentLocalSlot(13) = (int)elemWordHN;
			poll3wordHN = 0;
			PollEntityProp_869E80(ParamNode(CommonScriptNode, 0x84), 3, poll3wordHN);
			if (elemWordHN != ParamWord(CommonScriptNode, 0x84) && elemWordHN != poll3wordHN)
			{
				local60HN = (int)elemWordHN;
				ScriptThread::CurrentScriptNode = node;
				Helper_5B9FA0(thread, (uint32_t*)&local60HN);
			Gate22:
				if (!gate(0x16))
					return;
			}
		}
		if (ParamWord(CacheScriptNode, 0x5b4) == 0 &&
		    ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), 0xc4) == 0)
		{
			cache3d8HN = ParamNode(CacheScriptNode, 0x3d8);
			if (cache3d8HN)
				cache3d8HN->_86B4B0(0xd6);
			buf2[0] = ListElemByType(65, ParamWord(CacheScriptNode, 0x3d8), 145);
			buf2[1] = 0;
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -15, buf2);
		Gate23:
			if (!gate(0x17))
				return;
		}
		goto BEB68;
	Gate31:
		if (!gate(0x1f))
			return;
	BEB68:
		slotF(8) = slotF(8) - Scene::RealTimePassed;
		slotF(11) = slotF(11) - Scene::RealTimePassed;
		if (slotF(8) > 0.0f)
		{
			if (slotF(11) <= 0.0f)
			{
				slotF(11) = 7.0f;
				if (Node* const parent = node ? node->m_Parent : nullptr)
					parent->GetWorldPos(vecA);
				qbuf[0] = 0;
				qbuf[1] = *reinterpret_cast<const uint32_t*>(&vecA.x);
				qbuf[2] = *reinterpret_cast<const uint32_t*>(&vecA.y);
				qbuf[3] = *reinterpret_cast<const uint32_t*>(&vecA.z);
				{
					const float thirty = 30.0f;
					qbuf[4] = *reinterpret_cast<const uint32_t*>(&thirty);
				}
				qbuf[5] = (uint32_t)thread->CurrentLocalSlot(12);
				qbuf[6] = 0;
				if (tBuiltin)
					tBuiltin->QuadTreeQuery((int*)qbuf);
				if (list65)
					list65->Delete((char*)&thread->CurrentLocalSlot(15));
				thread->CurrentLocalSlot(15) = (int)qbuf[0];
			Gate25:
				if (!gate(0x19))
					return;
				thread->CurrentLocalSlot(17) = 0;
				while (thread->CurrentLocalSlot(17) < ListCountByType(65, (uint32_t)thread->CurrentLocalSlot(14)))
				{
					const uint32_t elemWord = ListElemByType(65, (uint32_t)thread->CurrentLocalSlot(14), thread->CurrentLocalSlot(17));
					thread->CurrentLocalSlot(13) = (int)elemWord;
					int idx = -1;
					uint32_t list15 = (uint32_t)thread->CurrentLocalSlot(15);
					uint32_t elemCopy = elemWord;
					if (list65)
					{
						int* pp[3] = { &idx, (int*)&elemCopy, (int*)&list15 };
						list65->PerformOperation(7, pp);
					}
					thread->CurrentLocalSlot(0) = idx;
					if (idx != -1 && list65)
					{
						int* pp[2] = { &idx, (int*)&list15 };
						list65->PerformOperation(4, pp);
						thread->CurrentLocalSlot(15) = (int)list15;
					}
					thread->CurrentLocalSlot(17) += 1;
				}
				thread->CurrentLocalSlot(18) = 0;
				while (thread->CurrentLocalSlot(18) < ListCountByType(65, (uint32_t)thread->CurrentLocalSlot(15)))
				{
					elemWordHN = ListElemByType(65, (uint32_t)thread->CurrentLocalSlot(15), thread->CurrentLocalSlot(18));
					thread->CurrentLocalSlot(13) = (int)elemWordHN;
					poll3wordHN = 0;
					PollEntityProp_869E80(ParamNode(CommonScriptNode, 0x84), 3, poll3wordHN);
					if (elemWordHN == ParamWord(CommonScriptNode, 0x84) || elemWordHN == poll3wordHN)
					{
						thread->CurrentLocalSlot(18) += 1;
						continue;
					}
					elemNodeHN = (Node*)(uintptr_t)elemWordHN;
					poll372aHN = 0;
					pollWordProp(elemNodeHN, 0x372, poll372aHN);
					poll618HN = 0;
					pollWordProp((Node*)(uintptr_t)poll372aHN, 0x618, poll618HN);
					poll372bHN = 0;
					pollWordProp(elemNodeHN, 0x372, poll372bHN);
					poll619HN = 0.0f;
					{
						Node* const bNode = (Node*)(uintptr_t)poll372bHN;
						if (bNode && IsRegisteredNode(bNode) && bNode->m_ScriptEntity)
							bNode->GetScriptEntityPropertyValue(0x619, (uint8_t*)&poll619HN);
					}
					float poll618f;
					std::memcpy(&poll618f, &poll618HN, sizeof(poll618f));
					if (poll619HN <= poll618f)
					{
						thread->CurrentLocalSlot(18) += 1;
						continue;
					}
					drawHN = randInt3HN();
					thread->CurrentLocalSlot(9) = drawHN;
					while (drawHN == thread->CurrentLocalSlot(10))
					{
						drawHN = randInt3HN();
						thread->CurrentLocalSlot(9) = drawHN;
					}
					thread->CurrentLocalSlot(10) = drawHN;
					if (drawHN == 0 || drawHN == 1 || drawHN == 2)
					{
						cache3d8HN = ParamNode(CacheScriptNode, 0x3d8);
						if (cache3d8HN)
							cache3d8HN->_86B4B0(0xd6);
						elemIndexHN = drawHN == 0 ? 127 : (drawHN == 1 ? 143 : 144);
						buf2[0] = ListElemByType(65, ParamWord(CacheScriptNode, 0x3d8), elemIndexHN);
						buf2[1] = elemWordHN;
						SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -15, buf2);
						if (drawHN == 0)
						{
						Gate26:
							if (!gate(0x1a))
								return;
						}
						else if (drawHN == 1)
						{
						Gate27:
							if (!gate(0x1b))
								return;
						}
						else
						{
						Gate28:
							if (!gate(0x1c))
								return;
						}
						goto Lab115;
					}
					goto Lab115;
				}
			}
		}
		else
		{
			randNumHN = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randNumHN);
			rbufHN[0] = 0;
			rbufHN[1] = 3;
			if (tBuiltin)
				tBuiltin->Rand_integer(rbufHN);
			drawHN = rbufHN[0] + (randNumHN <= 0.5f ? 0x74 : 0x5b);
			thread->CurrentLocalSlot(9) = drawHN;
			cache3d8HN = ParamNode(CacheScriptNode, 0x3d8);
			if (cache3d8HN)
				cache3d8HN->_86B4B0(0xd6);
			buf2[0] = ListElemByType(65, ParamWord(CacheScriptNode, 0x3d8), drawHN);
			buf2[1] = (uint32_t)thread->CurrentLocalSlot(2);
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -15, buf2);
		Gate24:
			if (!gate(0x18))
				return;
			slotF(8) = 8.0f;
		}
		goto Lab16E;
	Lab115:
		{
			uint32_t list14 = (uint32_t)thread->CurrentLocalSlot(14);
			uint32_t elemCopy = (uint32_t)thread->CurrentLocalSlot(13);
			if (list65)
			{
				int* pp[2] = { (int*)&elemCopy, (int*)&list14 };
				list65->PerformOperation(9, pp);
			}
		}
		{
			int local60 = thread->CurrentLocalSlot(13);
			ScriptThread::CurrentScriptNode = node;
			Helper_5B9FA0(thread, (uint32_t*)&local60);
		}
	Gate29:
		if (!gate(0x1d))
			return;
	Lab16E:
		thread->SetCurrentStackState(0x1e);
		frameWaitTail();
	}

	//  Native 0x5C0280 (method id 0x11E, thread Handler_5B9F10),
	//  objdump + REA. Purpose: copy the parent packet into this
	//  node: poll property 5 on the Cache264 params[0x10] node ->
	//  marker 3, params[0x10] = poll; parent params[0x6C] ->
	//  marker 0, params[0x04]; parent params[0x88] -> marker 1,
	//  params[0x08]; parent params[0x58] -> marker 2,
	//  params[0x0C]; StoreMethodInformation (@48CDF0, phase -1)
	//  to Handler_5BDB40 on this node (GlobalScriptsArray[270]
	//  @0xA3BBDC). Decrease tail.
	static void State_5C0280(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t poll5 = 0;
		PollEntityProp_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 5, poll5);
		if (node)
			node->_86B4B0(3);
		SetParamWord(node, 0x10, poll5);
		Node* const parent = node ? node->m_Parent : nullptr;
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0x04, ParamWord(parent, 0x6c));
		if (node)
			node->_86B4B0(1);
		SetParamWord(node, 0x08, ParamWord(parent, 0x88));
		if (node)
			node->_86B4B0(2);
		SetParamWord(node, 0x0c, ParamWord(parent, 0x58));
		thread->StoreMethodInformation(&Handler_5B9F10, -1, &Handler_5BDB40,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[270]);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5BD990 (method id 0x13A, thread Handler_5B9EA0),
	//  objdump + REA. Purpose: Helper_5BD1E0(thread,&out); when
	//  out != 0, StoreMethodInformation (@48CE10, phase 0) to
	//  Handler_5B9F10 on this node (GlobalScriptsArray[270]).
	//  Decrease tail.
	static void State_5BD990(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t out = 0;
		Helper_5BD1E0(thread, &out);
		if (out != 0)
		{
			thread->StoreMethodInformation(&Handler_5B9EA0, 0, &Handler_5B9F10,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[270]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5BC6E0 (method id 0x1D7, thread Handler_5B9EA0),
	//  objdump + REA. Purpose: dispatch on params[0x20]. 0: just
	//  Decrease. 6/8: TriggerGlobalScript(0x349) on this node,
	//  Decrease. 3 (marker 6 on the Common84 params[0x48] node,
	//  TriggerGlobalScript(0x611) on element 2 of that node's
	//  params[0x28] list65) and 4 (same with 0x26F): then, when
	//  no saved callstack, TriggerGlobalScript(0x270,
	//  {params[0x20]}) on this node. Decrease tail.
	static void State_5BC6E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t mode = ParamWord(node, 0x20);
		if (mode != 0)
		{
			if (mode == 6 || mode == 8)
			{
				if (node)
					node->TriggerGlobalScript(0x349, nullptr);
			}
			else if (mode == 3 || mode == 4)
			{
				Node* const player48 = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48);
				if (player48)
					player48->_86B4B0(6);
				Node* const elemNode = (Node*)(uintptr_t)ListElemByType(65, ParamWord(player48, 0x28), 2);
				if (elemNode && IsRegisteredNode(elemNode))
					elemNode->TriggerGlobalScript(mode == 3 ? 0x611 : 0x26f, nullptr);
				if (!thread->HasSavedCallStack())
				{
					uint32_t buf[1] = { mode };
					if (node)
						node->TriggerGlobalScript(0x270, buf);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5C0260 (method id 0x22C, thread Handler_5B9EA0),
	//  objdump + REA. Purpose: Helper_5C0160(thread). Decrease
	//  tail.
	static void State_5C0260(ScriptThread* thread, void*)
	{
		Helper_5C0160(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5BC930 (method id 0x26D, thread Handler_5BF2F0),
	//  objdump + REA. Purpose: marker 4 on this node; op11 set
	//  s0[*args] = 0 (type216). When *args == params[0x20]:
	//  params[0x1C] == 4 -> marker 6 on the Common84 params[0x48]
	//  node, TriggerGlobalScript(0x26F) on element 2 of that
	//  node's params[0x28] list65, Decrease; else
	//  TriggerGlobalScript(0x270, {*args}) on this node. Decrease
	//  tail.
	static void State_5BC930(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(4);
		List216Set(Struct14Word0(node), (int)ArgWord(args), 0);
		if (ArgWord(args) == ParamWord(node, 0x20))
		{
			if (ParamWord(node, 0x1c) == 4)
			{
				Node* const player48 = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48);
				if (player48)
					player48->_86B4B0(6);
				Node* const elemNode = (Node*)(uintptr_t)ListElemByType(65, ParamWord(player48, 0x28), 2);
				if (elemNode && IsRegisteredNode(elemNode))
					elemNode->TriggerGlobalScript(0x26f, nullptr);
				thread->DecreaseStateMessageCount();
				return;
			}
			uint32_t buf[1] = { ArgWord(args) };
			if (node)
				node->TriggerGlobalScript(0x270, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5C0340 (method id 0x26D, thread Handler_5BDB40),
	//  objdump + REA. Purpose: marker 4 on this node; op11 set
	//  s0[*args] = 0 (type216). When *args == params[0x1C]:
	//  Helper_5C00C0(thread,&idx) with idx = *args
	//  (CurrentScriptNode restored to this node), saved bail to
	//  the Decrease tail; then poll property 4 on the Cache264
	//  params[0x10] node and TriggerGlobalScript(0x399) on the
	//  result. Decrease tail.
	static void State_5C0340(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(4);
		List216Set(Struct14Word0(node), (int)ArgWord(args), 0);
		if (ArgWord(args) == ParamWord(node, 0x1c))
		{
			int idx = (int)ArgWord(args);
			ScriptThread::CurrentScriptNode = node;
			Helper_5C00C0(thread, &idx);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		PollCache264Trigger399();
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5BC910 (method id 0x26E, thread Handler_5BF2F0),
	//  objdump. Purpose: *args = 1. Decrease tail.
	static void State_5BC910(ScriptThread* thread, void* args)
	{
		if (args)
			*reinterpret_cast<uint32_t*>(args) = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5B9F60 (method id 0x26E, thread Handler_5B9F10),
	//  objdump + REA. Purpose: *args = 0. Decrease tail.
	static void State_5B9F60(ScriptThread* thread, void* args)
	{
		if (args)
			*reinterpret_cast<uint32_t*>(args) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5B9F80 (method id 0x26E, thread Handler_5BDB40),
	//  objdump + REA. Purpose: *args = 0. Decrease tail.
	static void State_5B9F80(ScriptThread* thread, void* args)
	{
		if (args)
			*reinterpret_cast<uint32_t*>(args) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5BC8F0 (method id 0x26E, thread Handler_5BDD60),
	//  objdump. Purpose: *args = 1. Decrease tail.
	static void State_5BC8F0(ScriptThread* thread, void* args)
	{
		if (args)
			*reinterpret_cast<uint32_t*>(args) = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5C08C0 (method id 0x270, thread Handler_5BF2F0),
	//  objdump + REA. Purpose: when *args is neither 8 nor 6,
	//  send -4 to the params[0x10] node (saved bail to Decrease);
	//  Helper_5C00C0(thread,&idx) with idx = *args (saved bail).
	//  *args == 3: slots 1/2/4 gates zero the s0/s1/type334 lists
	//  of the params[0x04] node (op11 {slot7,0,list} under marker
	//  2 on that node, type334 for s0/s1); slot4 nonzero also
	//  polls 0xA76 on element 6 of the Cache3BC params[0x04]
	//  list65 (marker 0xCF on the Cache node) and op11-stores
	//  element216(struct+0x10,6)-poll and element216(struct+
	//  0x14,6)-poll at index 6 of those lists; slot3 nonzero
	//  clears Cache2B0 params[0x198] (marker 0x5E on that node);
	//  send -42 to params[0x04] (saved bail); slot0 == -1 sends
	//  -13 to params[0x04], else marker 2 on params[0x04], marker
	//  0xCF on Cache, poll 0x1F0 on element65(Cache3BC list,
	//  slot0), and sends -13 when element334(s0, poll) == 0 else
	//  -26 {slot0} to params[0x04]; saved bail. Other args: send
	//  -42 to params[0x04] (saved bail); when slot5-slot6 floats
	//  > 0, marker 3 on the params[0x08] node and subtract the
	//  delta from its params[0x10] float. Finally
	//  StoreMethodInformation (@48CDF0) to Handler_5BDB40 on
	//  this node (GlobalScriptsArray[270]). Decrease tail.
	static void State_5C08C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto slotI = [&](const int index) -> int& {
			return thread->CurrentLocalSlot(index);
		};
		auto pollOnElem65 = [&](Node* listNode, const int index, const uint32_t prop, uint32_t& out) {
			out = 0;
			Node* const elem = (Node*)(uintptr_t)ListElemByType(65, ParamWord(listNode, 0x04), index);
			if (elem && IsRegisteredNode(elem) && elem->m_ScriptEntity)
				elem->GetScriptEntityPropertyValue((const int)prop, (uint8_t*)&out);
		};
		if (ArgWord(args) != 8 && ArgWord(args) != 6)
		{
			SendScript(ParamNode(node, 0x10), -4, nullptr);
			if (thread->HasSavedCallStack())
				goto tail;
		}
		{
			int idx = (int)ArgWord(args);
			ScriptThread::CurrentScriptNode = node;
			Helper_5C00C0(thread, &idx);
			if (thread->HasSavedCallStack())
				goto tail;
		}
		if (ArgWord(args) == 3)
		{
			Node* const p04 = ParamNode(node, 0x04);
			const uint32_t structPtr04 = ParamWord(p04, 0x14);
			auto structWordAt = [&](const int off) -> uint32_t {
				return structPtr04 ? *(const uint32_t*)(uintptr_t)(structPtr04 + off) : 0;
			};
			if ((int32_t)slotI(1) != 0)
			{
				if (p04)
					p04->_86B4B0(2);
				ListSetByType(334, ArgWord(args), slotI(7), 0);
			}
			if ((int32_t)slotI(2) != 0)
			{
				if (p04)
					p04->_86B4B0(2);
				ListSetByType(334, structWordAt(4), slotI(7), 0);
			}
			if ((int32_t)slotI(4) != 0)
			{
				if (p04)
					p04->_86B4B0(2);
				if (p04)
					p04->_86B4B0(2);
				Node* const cache3bc = ParamNode(CacheScriptNode, 0x3bc);
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xcf);
				uint32_t pollA76 = 0;
				pollOnElem65(cache3bc, 6, 0xa76, pollA76);
				List216Set(structWordAt(0x10), 6,
					ListElemByType(216, structWordAt(0x10), 6) - pollA76);
				if (p04)
					p04->_86B4B0(2);
				pollOnElem65(cache3bc, 6, 0xa76, pollA76);
				List216Set(structWordAt(0x14), 6,
					ListElemByType(216, structWordAt(0x14), 6) - pollA76);
			}
			if ((int32_t)slotI(3) != 0)
			{
				Node* const cache2b0 = ParamNode(CacheScriptNode, 0x2b0);
				if (cache2b0)
					cache2b0->_86B4B0(0x5e);
				SetParamWord(cache2b0, 0x198, 0);
			}
			SendScript(ParamNode(node, 0x04), -42, nullptr);
			if (thread->HasSavedCallStack())
				goto tail;
			if (slotI(0) == -1)
			{
				SendScript(ParamNode(node, 0x04), -13, nullptr);
			}
			else
			{
				if (p04)
					p04->_86B4B0(2);
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xcf);
				uint32_t poll1f0 = 0;
				pollOnElem65(ParamNode(CacheScriptNode, 0x3bc), slotI(0), 0x1f0, poll1f0);
				if ((int32_t)ListElemByType(334, Struct14Word0(p04), (int)poll1f0) == 0)
				{
					SendScript(ParamNode(node, 0x04), -13, nullptr);
				}
				else
				{
					uint32_t buf[1] = { (uint32_t)slotI(0) };
					SendScript(ParamNode(node, 0x04), -26, buf);
				}
			}
			if (thread->HasSavedCallStack())
				goto tail;
		}
		else
		{
			SendScript(ParamNode(node, 0x04), -42, nullptr);
			if (thread->HasSavedCallStack())
				goto tail;
			const float delta = *reinterpret_cast<const float*>(&thread->CurrentLocalSlot(5)) -
				*reinterpret_cast<const float*>(&thread->CurrentLocalSlot(6));
			if (delta > 0.0f)
			{
				Node* const p08 = ParamNode(node, 0x08);
				const uint32_t bits = ParamWord(p08, 0x10);
				float cur;
				std::memcpy(&cur, &bits, sizeof(cur));
				if (p08)
					p08->_86B4B0(3);
				const float nv = cur - delta;
				SetParamWord(p08, 0x10, *reinterpret_cast<const uint32_t*>(&nv));
			}
		}
		thread->StoreMethodInformation(&Handler_5BF2F0, -1, &Handler_5BDB40,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[270]);
	tail:
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5C0870 (method id 0x270, thread Handler_5BDD60),
	//  objdump + REA. Purpose: Helper_5C00C0(thread,&idx) with
	//  idx = *args; when no saved callstack, send -42 to the
	//  params[0x04] node. Decrease tail.
	static void State_5C0870(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int idx = (int)ArgWord(args);
		Helper_5C00C0(thread, &idx);
		if (!thread->HasSavedCallStack())
			SendScript(ParamNode(node, 0x04), -42, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5BD9E0 (method id 0x2BE, thread Handler_5B9EA0),
	//  objdump + REA. Purpose: TriggerGlobalScript(0x26E,&out)
	//  on this node; out == 0 -> Helper_5BD1E0(thread,&out)
	//  (CurrentScriptNode restored to this node); else marker 8,
	//  params[0x24] = 1, TriggerGlobalScript(0x270,
	//  {params[0x1C]}) on this node, and when no saved
	//  callstack TriggerGlobalScript(0x349) on this node.
	//  Decrease tail.
	static void State_5BD9E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t out = 0;
		if (node)
			node->TriggerGlobalScript(0x26e, &out);
		if (out == 0)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_5BD1E0(thread, &out);
		}
		else
		{
			if (node)
				node->_86B4B0(8);
			SetParamWord(node, 0x24, 1);
			uint32_t buf[1] = { ParamWord(node, 0x1c) };
			if (node)
				node->TriggerGlobalScript(0x270, buf);
			if (!thread->HasSavedCallStack())
			{
				if (node)
					node->TriggerGlobalScript(0x349, nullptr);
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5BF280 (method id 0x330, thread Handler_5BDD60),
	//  objdump + REA. Purpose: send -67 {slot2} to the Cache254
	//  params[0x3C] node; when no saved callstack,
	//  StoreMethodInformation (@48CDF0, phase -1) to
	//  Handler_5BDB40 on this node (GlobalScriptsArray[270]).
	//  Decrease tail.
	static void State_5BF280(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { (uint32_t)thread->CurrentLocalSlot(2) };
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -67, buf);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_5BDD60, -1, &Handler_5BDB40,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[270]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5BC870 (method id 0x349, thread Handler_5BDD60),
	//  objdump + REA. Purpose: send -5 {slot2, 5} to the
	//  Cache254 params[0x50] node; when no saved callstack,
	//  TriggerGlobalScript(0x1A0, {5}) on the slot2 node.
	//  Decrease tail.
	static void State_5BC870(ScriptThread* thread, void*)
	{
		uint32_t buf[2] = { (uint32_t)thread->CurrentLocalSlot(2), 5 };
		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50), -5, buf);
		if (!thread->HasSavedCallStack())
		{
			uint32_t buf2[1] = { 5 };
			Node* const slot2Node = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(2);
			if (slot2Node && IsRegisteredNode(slot2Node))
				slot2Node->TriggerGlobalScript(0x1a0, buf2);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5BDB20 (method id 0x352, thread Handler_5B9EA0),
	//  objdump + REA. Purpose: Helper_5BD1E0(thread,&out).
	//  Decrease tail.
	static void State_5BDB20(ScriptThread* thread, void*)
	{
		uint32_t out = 0;
		Helper_5BD1E0(thread, &out);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5C0CB0 (method id 0x39C, thread Handler_5BDB40),
	//  objdump + REA. Purpose: dispatch on params[0x1C]. Modes
	//  2/9/10 and 3/4/6/8: marker 4, element216(s0, mode) >= 1
	//  required, Helper_5BCD90(thread,pair{0,mode}) nonzero
	//  required; then (2/9/10) TriggerGlobalScript(0x188) on the
	//  parent of the params[0x04]->params[0x20] node, send -2 to
	//  params[0x04], Store to Handler_5BF2F0; (3/4/6/8) send -83
	//  to the parent's params[0x48] node, that node's
	//  params[0xCC] required nonzero, then the same 0x188/-2/
	//  Store tail (saved bail to Decrease after each step).
	//  Mode 7: marker 4 twice more, op11 s0[7] =
	//  element216(s0,7)-1, send -8 {7, 60.0f} to params[0x10],
	//  Store to Handler_5C0420. Other modes except 0/1/5:
	//  marker 4, element216(s0,mode) > 0 required, marker 4
	//  twice, op11 s0[mode] = element-1, Helper_5C00C0(mode),
	//  Decrease. Modes 0/1/5 and failed preconditions go
	//  straight to Decrease. StoreCommon is
	//  StoreMethodInformation (@48CDF0, phase -1) from
	//  Handler_5BDB40 on this node (GlobalScriptsArray[270]).
	static void State_5C0CB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t mode = ParamWord(node, 0x1c);
		auto marker4 = [&]() { if (node) node->_86B4B0(4); };
		auto elemMode = [&]() -> int32_t {
			return (int32_t)ListElemByType(216, Struct14Word0(node), (int)mode);
		};
		auto gateBCD90 = [&]() -> bool {
			if (elemMode() < 1)
				return false;
			ScriptThread::CurrentScriptNode = node;
			uint32_t pair[2] = { 0, mode };
			Helper_5BCD90(thread, pair);
			return pair[0] != 0;
		};
		auto trigger188Tail = [&]() -> bool {
			Node* const p04 = ParamNode(node, 0x04);
			Node* const p20 = ParamNode(p04, 0x20);
			Node* const target = p20 ? p20->m_Parent : nullptr;
			if (target)
				target->TriggerGlobalScript(0x188, nullptr);
			if (thread->HasSavedCallStack())
				return false;
			SendScript(ParamNode(node, 0x04), -2, nullptr);
			if (thread->HasSavedCallStack())
				return false;
			return true;
		};
		if (mode == 2 || mode == 9 || mode == 10)
		{
			marker4();
			if (!gateBCD90())
				goto tail;
			if (!trigger188Tail())
				goto tail;
			thread->StoreMethodInformation(&Handler_5BDB40, -1, &Handler_5BF2F0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[270]);
			goto tail;
		}
		if (mode == 3 || mode == 4 || mode == 6 || mode == 8)
		{
			marker4();
			if (!gateBCD90())
				goto tail;
			SendScript(ParamNode(node ? node->m_Parent : nullptr, 0x48), -83, nullptr);
			if (thread->HasSavedCallStack())
				goto tail;
			if (ParamWord(ParamNode(node ? node->m_Parent : nullptr, 0x48), 0xcc) == 0)
				goto tail;
			if (!trigger188Tail())
				goto tail;
			thread->StoreMethodInformation(&Handler_5BDB40, -1, &Handler_5BF2F0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[270]);
			goto tail;
		}
		if (mode == 7)
		{
			marker4();
			if (elemMode() < 1)
				goto tail;
			marker4();
			marker4();
			List216Set(Struct14Word0(node), (int)mode, (uint32_t)(elemMode() - 1));
			{
				const float sixty = 60.0f;
				uint32_t buf[2] = { mode, *reinterpret_cast<const uint32_t*>(&sixty) };
				SendScript(ParamNode(node, 0x10), -8, buf);
			}
			if (thread->HasSavedCallStack())
				goto tail;
			thread->StoreMethodInformation(&Handler_5BDB40, -1, &Handler_5C0420,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[270]);
			goto tail;
		}
		if (mode == 0 || mode == 1 || mode == 5)
			goto tail;
		marker4();
		if (elemMode() <= 0)
			goto tail;
		marker4();
		marker4();
		List216Set(Struct14Word0(node), (int)mode, (uint32_t)(elemMode() - 1));
		{
			int idx = (int)mode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5C00C0(thread, &idx);
		}
		thread->DecreaseStateMessageCount();
		return;
	tail:
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5BC7D0 (method id 0x3CF, thread Handler_5B9EA0),
	//  objdump + REA. Purpose: marker 4 on this node; *args =
	//  (element216(s0, args[1]) > 0) ? 1 : 0. Decrease tail.
	static void State_5BC7D0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(4);
		const uint32_t* const w = args ? reinterpret_cast<const uint32_t*>(args) : nullptr;
		if (args)
			*reinterpret_cast<uint32_t*>(args) =
				((int32_t)ListElemByType(216, Struct14Word0(node), w ? (int)w[1] : 0) > 0) ? 1u : 0u;
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5C03F0 (method id 0x3DA, thread Handler_5BDB40),
	//  objdump + REA. Purpose: Helper_5C00C0(thread,&idx) with
	//  idx copied from *args first. Decrease tail.
	static void State_5C03F0(ScriptThread* thread, void* args)
	{
		int idx = (int)ArgWord(args);
		Helper_5C00C0(thread, &idx);
		thread->DecreaseStateMessageCount();
	}

	//  Shared body of State_5BDC60 (0x3E6) / State_5BDCE0
	//  (0x3E5) (objdump): Helper_5BCBA0 resp. Helper_5BCCA0 into
	//  a local, marker 6 on this node, params[0x1C] = local;
	//  when no saved callstack, poll property 4 on the Cache264
	//  params[0x10] node and TriggerGlobalScript(0x48F) on the
	//  result. Decrease tail.
	static void IndexScanState(ScriptThread* thread, const bool forward)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t found = 0;
		if (forward)
			Helper_5BCBA0(thread, &found);
		else
			Helper_5BCCA0(thread, &found);
		if (node)
			node->_86B4B0(6);
		SetParamWord(node, 0x1c, found);
		if (!thread->HasSavedCallStack())
		{
			uint32_t pollWord = 0;
			PollEntityProp_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 4, pollWord);
			Node* const pollNode = (Node*)(uintptr_t)pollWord;
			if (pollNode && IsRegisteredNode(pollNode))
				pollNode->TriggerGlobalScript(0x48f, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}
	static void State_5BDC60(ScriptThread* thread, void*)
	{
		IndexScanState(thread, true);
	}
	static void State_5BDCE0(ScriptThread* thread, void*)
	{
		IndexScanState(thread, false);
	}

	//  Native 0x5BC820 (method id 0x3EA, thread Handler_5B9EA0),
	//  objdump + REA. Purpose: marker 4 on this node; when
	//  element216(s0, 1) > 0, send -36 to the Cache254 node.
	//  Decrease tail.
	static void State_5BC820(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(4);
		if ((int32_t)ListElemByType(216, Struct14Word0(node), 1) > 0)
			SendScript(ParamNode(CacheScriptNode, 0x254), -36, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5BDA80 (method id 0x53F, thread Handler_5B9EA0),
	//  objdump + REA. Purpose: Helper_5BD0F0(thread,0); when no
	//  saved callstack: TriggerGlobalScript(0x26E,&out) on this
	//  node; out != 0 -> TriggerGlobalScript(0x270,
	//  {params[0x1C]}) on this node (saved bail to Decrease);
	//  then poll property 4 on the Cache264 params[0x10] node
	//  and TriggerGlobalScript(0x399) on the result. Decrease
	//  tail.
	static void State_5BDA80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_5BD0F0(thread, nullptr);
		if (!thread->HasSavedCallStack())
		{
			uint32_t out = 0;
			if (node)
				node->TriggerGlobalScript(0x26e, &out);
			if (out != 0)
			{
				uint32_t buf[1] = { ParamWord(node, 0x1c) };
				if (node)
					node->TriggerGlobalScript(0x270, buf);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			PollCache264Trigger399();
		}
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x5C0090 (method id 0x616, thread Handler_5BF2F0),
	//  objdump + REA. Purpose: StoreMethodInformation
	//  (@48CDF0, phase -1) to Handler_5BDD60 on this node
	//  (GlobalScriptsArray[270]). Decrease tail.
	static void State_5C0090(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_5BF2F0, -1, &Handler_5BDD60,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[270]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_powerup_ctrl", "Node", false, true);

		inst->AddMember(0x15dc, nullptr, 0);
		inst->AddMember(0x15dd, nullptr, 0);
		inst->AddMember(0x1509, nullptr, 0);
		inst->AddMember(0x15de, nullptr, 0);
		inst->AddMember(0x8d4, nullptr, 0);
		inst->AddMember(0x15df, nullptr, 0);
		inst->AddMember(0xb51, nullptr, 0);
		inst->AddMember(0x8d3, nullptr, 0);
		inst->AddMember(0x15e0, nullptr, 0);
		//	field_60 = Handler_5B9EA0 (@0x5C1048 store in ctor @0x5C1000).
		inst->SetField60(&Handler_5B9EA0);

		//	Method registration (@0x5C10D4-@0x5C12DF, objdump
		//	census 2026-12-14; 24 methods): (id, handler, state).
		inst->AddMethod(0x11E, &Handler_5B9F10, &State_5C0280);
		inst->AddMethod(0x13A, &Handler_5B9EA0, &State_5BD990);
		inst->AddMethod(0x1D7, &Handler_5B9EA0, &State_5BC6E0);
		inst->AddMethod(0x22C, &Handler_5B9EA0, &State_5C0260);
		inst->AddMethod(0x26D, &Handler_5BF2F0, &State_5BC930);
		inst->AddMethod(0x26D, &Handler_5BDB40, &State_5C0340);
		inst->AddMethod(0x26E, &Handler_5BF2F0, &State_5BC910);
		inst->AddMethod(0x26E, &Handler_5B9F10, &State_5B9F60);
		inst->AddMethod(0x26E, &Handler_5BDB40, &State_5B9F80);
		inst->AddMethod(0x26E, &Handler_5BDD60, &State_5BC8F0);
		inst->AddMethod(0x270, &Handler_5BF2F0, &State_5C08C0);
		inst->AddMethod(0x270, &Handler_5BDD60, &State_5C0870);
		inst->AddMethod(0x2BE, &Handler_5B9EA0, &State_5BD9E0);
		inst->AddMethod(0x330, &Handler_5BDD60, &State_5BF280);
		inst->AddMethod(0x349, &Handler_5BDD60, &State_5BC870);
		inst->AddMethod(0x352, &Handler_5B9EA0, &State_5BDB20);
		inst->AddMethod(0x39C, &Handler_5BDB40, &State_5C0CB0);
		inst->AddMethod(0x3CF, &Handler_5B9EA0, &State_5BC7D0);
		inst->AddMethod(0x3DA, &Handler_5BDB40, &State_5C03F0);
		inst->AddMethod(0x3E5, &Handler_5BDB40, &State_5BDCE0);
		inst->AddMethod(0x3E6, &Handler_5BDB40, &State_5BDC60);
		inst->AddMethod(0x3EA, &Handler_5B9EA0, &State_5BC820);
		inst->AddMethod(0x53F, &Handler_5B9EA0, &State_5BDA80);
		inst->AddMethod(0x616, &Handler_5BF2F0, &State_5C0090);

		//	Local registration (@0x5C12E4-@0x5C1553, objdump
		//	census 2026-12-14; 34 locals; globals: A3CEB8=tINTEGER,
		//	A3CEC0=tNUMBER, A3CEC4=tTRUTH, A3CEE0=tEntity,
		//	A3CEB4=tVECTOR, [0xA3B8A8]=(DataType*)GlobalScriptsArray[65],
		//	0=nullptr).
		inst->AddLocal(&Handler_5B9EA0, nullptr);
		inst->AddLocal(&Handler_5B9F10, nullptr);
		inst->AddLocal(&Handler_5BDB40, nullptr);
		inst->AddLocal(&Handler_5C0420, tNUMBER);
		inst->AddLocal(&Handler_5C0420, tNUMBER);
		inst->AddLocal(&Handler_5C0420, tNUMBER);
		inst->AddLocal(&Handler_5C0420, tNUMBER);
		inst->AddLocal(&Handler_5C0420, tINTEGER);
		inst->AddLocal(&Handler_5BDD60, tINTEGER);
		inst->AddLocal(&Handler_5BDD60, tEntity);
		inst->AddLocal(&Handler_5BDD60, tEntity);
		inst->AddLocal(&Handler_5BDD60, tVECTOR);
		inst->AddLocal(&Handler_5BDD60, tNUMBER);
		inst->AddLocal(&Handler_5BDD60, tNUMBER);
		inst->AddLocal(&Handler_5BDD60, tNUMBER);
		inst->AddLocal(&Handler_5BDD60, tINTEGER);
		inst->AddLocal(&Handler_5BDD60, tINTEGER);
		inst->AddLocal(&Handler_5BDD60, tNUMBER);
		inst->AddLocal(&Handler_5BDD60, tINTEGER);
		inst->AddLocal(&Handler_5BDD60, tEntity);
		inst->AddLocal(&Handler_5BDD60, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_5BDD60, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_5BDD60, tINTEGER);
		inst->AddLocal(&Handler_5BDD60, tINTEGER);
		inst->AddLocal(&Handler_5BDD60, tINTEGER);
		inst->AddLocal(&Handler_5BF2F0, tINTEGER);
		inst->AddLocal(&Handler_5BF2F0, tTRUTH);
		inst->AddLocal(&Handler_5BF2F0, tTRUTH);
		inst->AddLocal(&Handler_5BF2F0, tTRUTH);
		inst->AddLocal(&Handler_5BF2F0, tTRUTH);
		inst->AddLocal(&Handler_5BF2F0, tNUMBER);
		inst->AddLocal(&Handler_5BF2F0, tNUMBER);
		inst->AddLocal(&Handler_5BF2F0, tINTEGER);
		inst->AddLocal(&Handler_5BF2F0, tTRUTH);

		inst->CalculateSize();

		return inst;
	};
};

character_powerup_ctrl::Create();
