class character_action_ctrl_monitor : public Scriptbaked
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

	//  Purpose: sub-object truth-bit leaf @0x50B3D0 (objdump;
	//  ECX = obj word, here params[0x0C]'s sub-object): the
	//  signed byte at obj+0x8C indexes the word table at
	//  obj+0x90; returns bit 10 of that entry, or 0 when the
	//  index byte is negative.
	static uint32_t Helper_50B3D0(const char* obj)
	{
		if (!obj)
			return 0;
		const int index = (int)(signed char)obj[0x8C];
		if (index < 0)
			return 0;
		const uint32_t* const table = *(uint32_t* const*)(obj + 0x90);
		if (!table)
			return 0;
		return (table[index] >> 10) & 1u;
	}

	//  Purpose: sub-object word leaf @0x50B490 (objdump;
	//  ECX = obj word, here params[0x4C]'s node word): returns
	//  the word at obj+0x80 when obj+0x98 == 1, else the word
	//  at obj+0x84.
	static uint32_t Helper_50B490(const char* obj)
	{
		if (!obj)
			return 0;
		return (*(const uint32_t*)(obj + 0x98) == 1)
			? *(const uint32_t*)(obj + 0x80)
			: *(const uint32_t*)(obj + 0x84);
	}

	//  Purpose: sub-object word leaf @0x50B4B0 (objdump;
	//  sibling of Helper_50B490 with the branches swapped):
	//  returns the word at obj+0x84 when obj+0x98 == 1, else
	//  the word at obj+0x80.
	static uint32_t Helper_50B4B0(const char* obj)
	{
		if (!obj)
			return 0;
		return (*(const uint32_t*)(obj + 0x98) == 1)
			? *(const uint32_t*)(obj + 0x84)
			: *(const uint32_t*)(obj + 0x80);
	}

	//  Purpose: truth-property store leaf @0x50B410 (objdump;
	//  ECX = obj word, one stack argument whose slot is
	//  overwritten with obj+0x64 bit 15 before the call, so
	//  the passed value itself is dead): StoreProperty(0xB,
	//  buf, tTRUTH) on obj with buf = {bit15(obj+0x64), ?},
	//  then write buf[1]'s low byte back into obj+0x64 bit 15.
	static void Helper_50B410(char* obj, uint32_t)
	{
		if (!obj)
			return;
		uint32_t bits = *(uint32_t*)(obj + 0x64);
		uint32_t buf[2] = { (bits >> 15) & 1u, 0 };
		((Node*)(void*)obj)->StoreProperty(0xB, buf, tTRUTH);
		const uint32_t resultBit = ((const uint8_t*)buf)[4] & 1u;
		bits = (bits & ~0x8000u) | ((resultBit << 15) & 0x8000u);
		*(uint32_t*)(obj + 0x64) = bits;
	}

	//  Purpose: sub-object table leaves @0x50D150/@0x50D180/
	//  @0x50D1B0/@0x50D1E0/@0x50D210 (objdump; ECX = obj word,
	//  here params[0x0C]'s sub-object): the signed byte at
	//  obj+0x8D indexes 24-byte records at *(obj+0xA0);
	//  returns record word at +4/+8/+0xC/+0x10/+0x14
	//  respectively, or 0 when the index byte is negative.
	static uint32_t Helper_50D150(const char* obj)
	{
		if (!obj)
			return 0;
		const int index = (int)(signed char)obj[0x8D];
		if (index < 0)
			return 0;
		const char* const base = *(char* const*)(obj + 0xA0);
		if (!base)
			return 0;
		return *(const uint32_t*)(base + index * 24 + 4);
	}
	static uint32_t Helper_50D180(const char* obj)
	{
		if (!obj)
			return 0;
		const int index = (int)(signed char)obj[0x8D];
		if (index < 0)
			return 0;
		const char* const base = *(char* const*)(obj + 0xA0);
		if (!base)
			return 0;
		return *(const uint32_t*)(base + index * 24 + 8);
	}
	static uint32_t Helper_50D1B0(const char* obj)
	{
		if (!obj)
			return 0;
		const int index = (int)(signed char)obj[0x8D];
		if (index < 0)
			return 0;
		const char* const base = *(char* const*)(obj + 0xA0);
		if (!base)
			return 0;
		return *(const uint32_t*)(base + index * 24 + 0xC);
	}
	static uint32_t Helper_50D1E0(const char* obj)
	{
		if (!obj)
			return 0;
		const int index = (int)(signed char)obj[0x8D];
		if (index < 0)
			return 0;
		const char* const base = *(char* const*)(obj + 0xA0);
		if (!base)
			return 0;
		return *(const uint32_t*)(base + index * 24 + 0x10);
	}
	static uint32_t Helper_50D210(const char* obj)
	{
		if (!obj)
			return 0;
		const int index = (int)(signed char)obj[0x8D];
		if (index < 0)
			return 0;
		const char* const base = *(char* const*)(obj + 0xA0);
		if (!base)
			return 0;
		return *(const uint32_t*)(base + index * 24 + 0x14);
	}

	//  Purpose: list-membership probe @0x50BF60 (cdecl
	//  (thread, buf); objdump). Journals marker 0xD4 on the
	//  Cache node (before the loop, per element and per loop
	//  tail), walks the Cache params[0x3D0] list comparing
	//  each element against this node's params[0x18] (when
	//  buf[1] != 0) or params[0x14] (when buf[1] == 0);
	//  buf[0] = 1 on a match, else 0 (also 0 for an empty
	//  list). Elements are read through the raw
	//  [[list+4]+4 + index*elemSize*4] chain (player_ai
	//  listElemWord idiom).
	static void Helper_50BF60(ScriptThread*, int* buf)
	{
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		buf[0] = 0;
		if (!node || !node->m_Parameters || !CacheScriptNode)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		auto listCount = [&](const uint32_t listWord) -> int {
			if (!listWord || !listType)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
			if (scale <= 0)
				return 0;
			return (int)(*(const int32_t*)(uintptr_t)(listWord + 8) / scale);
		};
		auto listElem = [&](const uint32_t listWord, const int index) -> uint32_t {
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
		CacheScriptNode->_86B4B0(0xD4);
		for (int index = 0;; ++index)
		{
			const uint32_t listWord = ParamWord(CacheScriptNode, 0x3D0);
			if (index >= listCount(listWord))
				return;
			CacheScriptNode->_86B4B0(0xD4);
			const uint32_t elem = listElem(listWord, index);
			const uint32_t target = buf[1] != 0
				? ParamWord(node, 0x18)
				: ParamWord(node, 0x14);
			if (elem == target)
			{
				buf[0] = 1;
				return;
			}
			CacheScriptNode->_86B4B0(0xD4);
		}
	}

	//  Purpose: action-anim node setup helper @0x50B6E0
	//  (objdump). Runs on the CurrentScriptNode: zeroes
	//  params[0x08]/[0x0C]/[0x14]/[0x18] and sets
	//  params[0x10]/[0x1C] = -1 with markers 0..5, then
	//  resolves six FindNode_Impl (@0x88EB60) chains under
	//  the Common params[0x9C] node (PlayerAnims/...), storing
	//  each result at params[0x24]/[0x28]/[0x2C]/[0x30]/
	//  [0x34]/[0x38] with markers 7/8/9/0xA/0xB/0xC, bailing
	//  to the exit whenever the thread gains a saved
	//  callstack ([thread+0x3C]).
	static void Helper_50B6E0(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		auto findChain = [&](std::initializer_list<const char*> names) -> uint32_t {
			Node* current = ParamNode(CommonScriptNode, 0x9C);
			uint32_t result = 0;
			for (const char* name : names)
			{
				int findArgs[2] = { 0, (int)(uintptr_t)name };
				if (current)
					current->FindNode_Impl(findArgs);
				result = (uint32_t)findArgs[0];
				current = (Node*)(uintptr_t)result;
			}
			return result;
		};
		node->_86B4B0(0);
		SetParamWord(node, 0x08, 0);
		node->_86B4B0(1);
		SetParamWord(node, 0x0C, 0);
		node->_86B4B0(2);
		SetParamWord(node, 0x10, 0xFFFFFFFF);
		node->_86B4B0(3);
		SetParamWord(node, 0x14, 0);
		node->_86B4B0(4);
		SetParamWord(node, 0x18, 0);
		node->_86B4B0(5);
		SetParamWord(node, 0x1C, 0xFFFFFFFF);
		node->_86B4B0(7);
		SetParamWord(node, 0x24, findChain({ "PlayerAnims", "normal", "idles", "stand_grenade", "handgrenade", "High" }));
		if (thread && thread->HasSavedCallStack())
			return;
		node->_86B4B0(8);
		SetParamWord(node, 0x28, findChain({ "PlayerAnims", "normal", "idles", "stand_grenade", "handgrenade", "Low" }));
		if (thread && thread->HasSavedCallStack())
			return;
		node->_86B4B0(9);
		SetParamWord(node, 0x2C, findChain({ "PlayerAnims", "actions", "handgrenade", "high", "shoot" }));
		if (thread && thread->HasSavedCallStack())
			return;
		node->_86B4B0(0xA);
		SetParamWord(node, 0x30, findChain({ "PlayerAnims", "actions", "handgrenade", "low", "shoot" }));
		if (thread && thread->HasSavedCallStack())
			return;
		node->_86B4B0(0xB);
		SetParamWord(node, 0x34, findChain({ "PlayerAnims", "vehicle", "dirtbike", "enter" }));
		if (thread && thread->HasSavedCallStack())
			return;
		node->_86B4B0(0xC);
		SetParamWord(node, 0x38, findChain({ "PlayerAnims", "vehicle", "dirtbike", "Idle_driving" }));
	}

	//  Purpose: anim-state select helper @0x50BB90 (cdecl
	//  (thread, buf); objdump). Reads the byte at
	//  params[0x50] node's params[0x20] node's params[0x24]
	//  word, stamps it (low byte) into buf[1]'s sub-object
	//  bytes at +0x8C and +0x8D, then: when the +0x8C truth
	//  bit (Helper_50B3D0) is set, buf[0] = Helper_50D1B0;
	//  else buf[0] = 0 (the native Helper_50D150 call on
	//  that path is dead). buf[1] is the params[0x0C]
	//  sub-object word supplied by the caller.
	static void Helper_50BB90(ScriptThread*, int* buf)
	{
		if (!buf)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		buf[0] = 0;
		if (!node || !node->m_Parameters)
			return;
		const uint32_t byteWord = ParamWord(ParamNode(ParamNode(node, 0x50), 0x20), 0x24);
		char* const obj = (char*)(uintptr_t)(uint32_t)buf[1];
		if (!obj)
			return;
		obj[0x8C] = (char)(byteWord & 0xFF);
		obj[0x8D] = (char)(byteWord & 0xFF);
		if (Helper_50B3D0(obj) != 0)
			buf[0] = (int)Helper_50D1B0(obj);
	}

	//  Purpose: Cache-list select helper @0x50BEA0 (cdecl
	//  (thread, slot); REA pseudocode). When the
	//  params[0x50] node's params[0x28] != 0: when its
	//  params[0x2C] != 0, journal marker 0xD4 on the Cache
	//  node and take element 0x10 of the Cache
	//  params[0x3D0] list; else when the params[0x20] node's
	//  params[0x28] != -1, journal 0xD4 and take that-index
	//  element. Otherwise *slot = 0. Elements are read
	//  through the raw [[list+4]+4 + index*elemSize*4]
	//  chain.
	static void Helper_50BEA0(ScriptThread*, int* slot)
	{
		if (!slot)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		*slot = 0;
		if (!node || !node->m_Parameters)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		auto listElem = [&](const uint32_t listWord, const int index) -> uint32_t {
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
		Node* const node50 = ParamNode(node, 0x50);
		if (ParamWord(node50, 0x28) != 0)
		{
			if (ParamWord(node50, 0x2C) != 0)
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xD4);
				*slot = (int)listElem(ParamWord(CacheScriptNode, 0x3D0), 0x10);
				return;
			}
			Node* const node50_20 = ParamNode(node50, 0x20);
			const uint32_t indexWord = ParamWord(node50_20, 0x28);
			if ((int32_t)indexWord != -1)
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xD4);
				*slot = (int)listElem(ParamWord(CacheScriptNode, 0x3D0), (int)indexWord);
				return;
			}
		}
	}

	//  Purpose: action-state compute helper @0x50C050
	//  (cdecl (thread, slot); REA pseudocode + objdump
	//  receivers). Runs on the CurrentScriptNode: journal
	//  3, params[0x14] = params[0x18]; journal 2,
	//  params[0x10] = parent params[0x10]. When the
	//  params[0x50] node's params[0x28] == 0: journal 5,
	//  params[0x1C] = -1, *slot = 0, return. When
	//  params[0x1C] == 5: journal 5, params[0x1C] = -1.
	//  Walk the params[0x48] node's params[0xD8] list
	//  (marker 0x30 on the params[0x48] node before the
	//  loop, per element and per loop tail): for each
	//  nonzero element, poll props 7 (discarded) and 1
	//  (@0x869E80) on it; when prop 1 == 3 and the
	//  params[0x48] word != Common params[0x84]: journal 5
	//  on this node, params[0x1C] = 5; else erase the
	//  element (list op 4). Then, unless params[0x1C] == 5:
	//  when the params[0x50] node's params[0x20] word is 0,
	//  *slot = 0 and return; else journal 5 and set
	//  params[0x1C] from the params[0x20] node's
	//  params[0x24] when params[0x2C] == 0, that node's
	//  params[0x14] == 0x10, or the params[0x4C] node's
	//  params[0x6C] == 0x12, else 3. Stamp params[0x1C]'s
	//  low byte into the params[0x0C] sub-object bytes at
	//  +0x8C/+0x8D, then switch on params[0x10] to pick
	//  *slot from the sub-object table leaves (case 2 also
	//  polls props 0xF5/0x696 down the parent chain; case 6
	//  also runs Helper_50BF60). Default *slot =
	//  Helper_50D150; unlisted nonzero values give 0.
	static void Helper_50C050(ScriptThread* thread, int* slot)
	{
		if (!slot)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		*slot = 0;
		if (!node || !node->m_Parameters)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		auto listCount = [&](const uint32_t listWord) -> int {
			if (!listWord || !listType)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
			if (scale <= 0)
				return 0;
			return (int)(*(const int32_t*)(uintptr_t)(listWord + 8) / scale);
		};
		auto listElem = [&](const uint32_t listWord, const int index) -> uint32_t {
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
		Node* const node48 = ParamNode(node, 0x48);
		node->_86B4B0(3);
		SetParamWord(node, 0x14, ParamWord(node, 0x18));
		{
			Node* const parent = node->m_Parent;
			const uint32_t parent10 = ParamWord(parent, 0x10);
			node->_86B4B0(2);
			SetParamWord(node, 0x10, parent10);
		}
		if (ParamWord(ParamNode(node, 0x50), 0x28) == 0)
		{
			node->_86B4B0(5);
			SetParamWord(node, 0x1C, 0xFFFFFFFF);
			*slot = 0;
			return;
		}
		if (ParamWord(node, 0x1C) == 5)
		{
			node->_86B4B0(5);
			SetParamWord(node, 0x1C, 0xFFFFFFFF);
		}
		if (node48)
			node48->_86B4B0(0x30);
		for (int idx = 0;;)
		{
			uint32_t listWord = ParamWord(node48, 0xD8);
			if (idx >= listCount(listWord))
				break;
			if (node48)
				node48->_86B4B0(0x30);
			const uint32_t elem = listElem(listWord, idx);
			if (elem != 0)
			{
				Node* const elemNode = (Node*)(uintptr_t)elem;
				uint32_t pollTmp = 0;
				PollEntityProp_869E80(elemNode, 7, pollTmp);
				uint32_t poll1 = 0;
				PollEntityProp_869E80(elemNode, 1, poll1);
				if (poll1 == 3)
				{
					if (ParamWord(node, 0x48) != ParamWord(CommonScriptNode, 0x84))
					{
						node->_86B4B0(5);
						SetParamWord(node, 0x1C, 5);
					}
					else
					{
						if (node48)
							node48->_86B4B0(0x30);
						if (listType)
						{
							int idxVar = idx;
							uint32_t listVar = ParamWord(node48, 0xD8);
							int* pp[2] = { &idxVar, (int*)&listVar };
							listType->PerformOperation(4, pp);
						}
					}
				}
			}
			++idx;
			listWord = ParamWord(node48, 0xD8);
			if (node48)
				node48->_86B4B0(0x30);
			if (idx >= listCount(listWord))
				break;
		}
		if (ParamWord(node, 0x1C) != 5)
		{
			Node* const node50 = ParamNode(node, 0x50);
			Node* const node50_20 = ParamNode(node50, 0x20);
			if (ParamWord(node50, 0x20) == 0)
			{
				*slot = 0;
				return;
			}
			const uint32_t word2C = ParamWord(node50, 0x2C);
			if (word2C == 0 || ParamWord(node50_20, 0x14) == 0x10
				|| ParamWord(ParamNode(node, 0x4C), 0x6C) == 0x12)
			{
				node->_86B4B0(5);
				SetParamWord(node, 0x1C, ParamWord(node50_20, 0x24));
			}
			else
			{
				node->_86B4B0(5);
				SetParamWord(node, 0x1C, 3);
			}
		}
		char* const objC = (char*)(uintptr_t)ParamWord(node, 0xC);
		if (objC)
		{
			objC[0x8C] = (char)(ParamWord(node, 0x1C) & 0xFF);
			objC[0x8D] = (char)(ParamWord(node, 0x1C) & 0xFF);
		}
		const uint32_t mode = ParamWord(node, 0x10);
		auto setSlot = [&](const uint32_t value) { *slot = (int)value; };
		if (mode == 1)
		{
			if (Helper_50B3D0(objC) != 0)
			{
				if (ParamWord(ParamNode(node, 0x4C), 0x6C) != 4)
				{
					setSlot(Helper_50D180(objC));
					return;
				}
			}
			setSlot(Helper_50D150(objC));
			return;
		}
		if (mode == 2)
		{
			if ((Helper_50B3D0(objC) & 0xFF) != 0)
			{
				Node* greatGrand = node->m_Parent
					? (node->m_Parent->m_Parent ? node->m_Parent->m_Parent->m_Parent : nullptr)
					: nullptr;
				uint32_t pollF5 = 0;
				if (greatGrand)
					greatGrand->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&pollF5);
				Node* const pollNode = (Node*)(uintptr_t)pollF5;
				uint32_t poll696 = 0;
				if (pollNode)
					pollNode->GetScriptEntityPropertyValue(0x696, (uint8_t*)&poll696);
				if (poll696 != 4)
				{
					setSlot(Helper_50D1B0(objC));
					return;
				}
			}
			setSlot(Helper_50D150(objC));
			return;
		}
		if (mode == 3)
		{
			if (Helper_50B3D0(objC) != 0)
			{
				const uint32_t first = Helper_50D1E0(objC);
				if (first == 0 || ParamWord(ParamNode(ParamNode(node, 0x50), 0x20), 0x14) == 6)
				{
					setSlot(Helper_50D180(objC));
					return;
				}
				setSlot(Helper_50D1E0(objC));
				return;
			}
			setSlot(Helper_50D150(objC));
			return;
		}
		if (mode == 4)
		{
			if (Helper_50B3D0(objC) != 0)
			{
				const uint32_t first = Helper_50D210(objC);
				if (first != 0 && ParamWord(ParamNode(ParamNode(node, 0x50), 0x20), 0x14) != 6)
				{
					setSlot(Helper_50D210(objC));
					return;
				}
			}
			setSlot(Helper_50D1B0(objC));
			return;
		}
		if (mode == 5)
		{
			*slot = 0;
			return;
		}
		if (mode == 6)
		{
			const int32_t word6C = (int32_t)ParamWord(ParamNode(node, 0x4C), 0x6C);
			const bool inRange = ((0x1A < word6C) && (word6C < 0x21))
				|| word6C == 0x26 || word6C == 0x27 || word6C == 0x34;
			ScriptThread::CurrentScriptNode = node;
			if (!inRange)
			{
				int buf[2] = { 0, 0 };
				Helper_50BF60(thread, buf);
				if (buf[0] != 0)
				{
					setSlot(ParamWord(node, 0x14));
					return;
				}
			}
			setSlot(Helper_50D150(objC));
			return;
		}
		if (mode == 7 || mode == 8)
		{
			if ((Helper_50B3D0(objC) & 0xFF) == 0)
			{
				setSlot(Helper_50D150(objC));
				return;
			}
			setSlot(Helper_50D1B0(objC));
			return;
		}
		if (mode != 0)
		{
			*slot = 0;
			return;
		}
		setSlot(Helper_50D150(objC));
	}

	//  Purpose: action-state apply helper @0x50C530 (cdecl
	//  (thread, slot); objdump flow). Runs on the
	//  CurrentScriptNode. When the parent's params[0x10]
	//  == 6: when the params[0x4C] node's params[0x6C] is
	//  0x12/0x11/0xC/0xD/0xE/0xF/0x10, send -67 (null) to
	//  the parent and return; else probe Helper_50BF60 with
	//  buf[1] = 1 (in-range 0x1B..0x20/0x26/0x27/0x34) --
	//  a hit journals 4, params[0x18] = params[0x14] and
	//  returns -- or buf[1] = 0 (out of range) -- a hit
	//  returns at once; either miss falls into the main
	//  body. Main body: when params[0x18] == 0 send -67 to
	//  the parent; else stamp params[0x1C]'s low byte into
	//  the params[0x0C] (+0x8C) and params[0x08] (+0x8C)
	//  sub-objects, journal 0xD and set params[0x3C] from
	//  their truth bits (params[0x08] == 0 -> 1), journal
	//  0xE, params[0x40] = params[0x0C] truth bit, then
	//  Helper_50B410 on the params[0x48]->params[0x50]
	//  sub-object. When params[0x18] == params[0x14]: when
	//  params[0x1C] is 1/2/5, stamp +0x8D and send -75 to
	//  the parent when params[0x14] matches Helper_50D210
	//  or Helper_50D1E0. Else: when both params[0x14] and
	//  params[0x18] repeat params[0x24]/[0x28]/[0x2C]/
	//  [0x30] and params[0x44] == 0, send -80 {1} to the
	//  parent; when params[0x44] != 0 journal 0xF, clear
	//  params[0x44] and send -75; else (params[0x44] == 0)
	//  branch on the params[0x4C] params[0x6C] range and
	//  *slot with Helper_50BF60, sending -80 {0}/{1} to
	//  the parent accordingly.
	static void Helper_50C530(ScriptThread* thread, int* slot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const parent = node->m_Parent;
		if (ParamWord(parent, 0x10) == 6)
		{
			const uint32_t word6C = ParamWord(ParamNode(node, 0x4C), 0x6C);
			if (word6C == 0x12 || word6C == 0x11 || word6C == 0xC || word6C == 0xD
				|| word6C == 0xE || word6C == 0xF || word6C == 0x10)
			{
				SendScript(parent, -67, nullptr);
				return;
			}
			const int32_t signed6C = (int32_t)word6C;
			const bool inRange = (signed6C >= 0x1B && signed6C <= 0x20)
				|| (int32_t)word6C == 0x26 || (int32_t)word6C == 0x27 || (int32_t)word6C == 0x34;
			if (inRange)
			{
				int buf[2] = { 0, 1 };
				Helper_50BF60(thread, buf);
				if (buf[0] != 0)
				{
					node->_86B4B0(4);
					SetParamWord(node, 0x18, ParamWord(node, 0x14));
					return;
				}
			}
			else
			{
				int buf[2] = { 0, 0 };
				Helper_50BF60(thread, buf);
				if (buf[0] != 0)
					return;
			}
		}
		// Main body (native LAB_50c61d; ebp = 1 here).
		if (ParamWord(node, 0x18) == 0)
		{
			SendScript(parent, -67, nullptr);
			return;
		}
		char* const objC = (char*)(uintptr_t)ParamWord(node, 0xC);
		char* const obj8 = (char*)(uintptr_t)ParamWord(node, 0x08);
		if (objC)
			objC[0x8C] = (char)(ParamWord(node, 0x1C) & 0xFF);
		if (ParamWord(node, 0x08) == 0)
		{
			node->_86B4B0(0xD);
			SetParamWord(node, 0x3C, 1);
		}
		else
		{
			if (obj8)
				obj8[0x8C] = (char)(ParamWord(node, 0x1C) & 0xFF);
			const uint32_t bit8 = Helper_50B3D0(obj8);
			const uint32_t bitC = Helper_50B3D0(objC);
			node->_86B4B0(0xD);
			SetParamWord(node, 0x3C, (bit8 == 0 && bitC != 0) ? 1 : 0);
		}
		{
			const uint32_t truthBit = Helper_50B3D0(objC);
			node->_86B4B0(0xE);
			SetParamWord(node, 0x40, truthBit);
			char* const obj4850 = (char*)(uintptr_t)ParamWord(ParamNode(node, 0x48), 0x50);
			Helper_50B410(obj4850, (truthBit != 0) ? 1 : 0);
		}
		if (ParamWord(node, 0x18) == ParamWord(node, 0x14))
		{
			const uint32_t word1C = ParamWord(node, 0x1C);
			if (word1C == 1 || word1C == 2 || word1C == 5)
			{
				ScriptThread::CurrentScriptNode = node;
				if (objC)
					objC[0x8D] = (char)(word1C & 0xFF);
				const uint32_t word14 = ParamWord(node, 0x14);
				const uint32_t first = objC ? Helper_50D210(objC) : 0;
				if (first == word14 || (objC && Helper_50D1E0(objC) == word14))
					SendScript(parent, -75, nullptr);
			}
			return;
		}
		{
			const uint32_t word14 = ParamWord(node, 0x14);
			const uint32_t word18 = ParamWord(node, 0x18);
			auto inSet = [&](const uint32_t v) {
				return v == ParamWord(node, 0x24) || v == ParamWord(node, 0x28)
					|| v == ParamWord(node, 0x2C) || v == ParamWord(node, 0x30);
			};
			if (inSet(word14) && inSet(word18) && ParamWord(node, 0x44) == 0)
			{
				uint32_t buf[1] = { 1 };
				SendScript(parent, -80, buf);
				return;
			}
			if (ParamWord(node, 0x44) != 0)
			{
				node->_86B4B0(0xF);
				SetParamWord(node, 0x44, 0);
				SendScript(parent, -75, nullptr);
				return;
			}
		}
		// params[0x44] == 0 branch (native 0x50c79b).
		ScriptThread::CurrentScriptNode = node;
		{
			const int32_t word6C = (int32_t)ParamWord(ParamNode(node, 0x4C), 0x6C);
			const bool inRange = (word6C >= 0x1B && word6C <= 0x20)
				|| word6C == 0x26 || word6C == 0x27 || word6C == 0x34;
			if (!inRange)
			{
				uint32_t buf[1] = { 0 };
				SendScript(parent, -80, buf);
				return;
			}
		}
		if (slot && *slot == 0)
		{
			uint32_t buf[1] = { 1 };
			SendScript(parent, -80, buf);
			return;
		}
		if (ParamWord(parent, 0x10) != 6)
		{
			uint32_t buf[1] = { 0 };
			SendScript(parent, -80, buf);
			return;
		}
		{
			int buf[2] = { 0, 1 };
			ScriptThread::CurrentScriptNode = node;
			Helper_50BF60(thread, buf);
			uint32_t sendBuf[1] = { buf[0] != 0 ? 1u : 0u };
			SendScript(parent, -80, sendBuf);
		}
	}

	//  Purpose: cross-blend factor helper @0x50B460 (ECX =
	//  obj, one float stack argument; objdump): when the
	//  word at obj+0x98 == 1, subtract the [0x9BEFC8] float
	//  (0.0f) first; then AnimLayer::SetCrossBlendFactor
	//  (@0x901A30) on obj.
	static void Helper_50B460(Node* obj, const uint32_t floatBits)
	{
		if (!obj)
			return;
		float value;
		std::memcpy(&value, &floatBits, sizeof(value));
		if (*(const uint32_t*)((const char*)obj + 0x98) == 1)
			value -= 0.0f;
		if (AnimLayer* const anim = dynamic_cast<AnimLayer*>(obj))
			anim->SetCrossBlendFactor(value);
	}

	//  Purpose: field_60 park thread handler @0x50B4E0 (REA
	//  pseudocode): state 0 falls straight into the park
	//  tail (no AdjustStackSize), states 1/2 gate pop(2)
	//  into the same tail, any other state pops the
	//  callstack (@0x48E470, no stack-size decrement).
	//  Park tail: state 1, sleep flags, scene-time read,
	//  sleep-until -1.
	static void Handler_50B4E0(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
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
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			thread->PopFromCallstack();
			return;
		}
		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: park thread handler @0x50B5B0 (REA
	//  pseudocode + objdump): state 0 sets state 1 and
	//  SetSleepTime(-1) (@0x48F2E0, no AdjustStackSize);
	//  states 1/2 gate pop(2) -- anything but result 1
	//  pops the callstack (@0x48E470, objdump-verified
	//  fallthrough); any other state pops the same way.
	static void Handler_50B5B0(ScriptThread* thread)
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
			popTail();
			return;
		}
		popTail();
	}

	//  Purpose: action monitor thread handler @0x50C8E0
	//  (REA pseudocode + objdump receivers). Adjust(1) with
	//  one INTEGER local. State 0: refresh params[0x0C] from
	//  Helper_50B490 on the params[0x4C] sub-object (marker
	//  1), then frame-wait. States 1/2 gate pop(2): refresh
	//  likewise, and when the refreshed word differs from
	//  params[0x08], run Helper_50C050 into params[0x18]
	//  (marker 4) and gate pop(3) into the apply step;
	//  equal words fall into LAB_ca0d. State 3 enters at
	//  gate 3: journal 0, params[0x08] = params[0x0C],
	//  Helper_50C530 {1}, then gate pop(4) into LAB_ca0d.
	//  LAB_ca0d: when the parent's +0x88 byte bit 0 is clear
	//  and parent params[0x10] is nonzero: value 9 clears
	//  local slot 0 and frame-waits; otherwise refresh,
	//  Helper_50C050 into params[0x18] (marker 4), gate
	//  pop(5): journal 0xF, params[0x44] = 1,
	//  Helper_50C530 {0}, gate pop(6). Frame-wait tail:
	//  state 1, framewait = scene frame + 1 (bit 28 selects
	//  TotalFrames). Any gate -1 pops the 1-word frame.
	static void Handler_50C8E0(ScriptThread* thread)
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
		auto refreshWord = [&]() -> uint32_t {
			const char* const obj = (const char*)(uintptr_t)ParamWord(node, 0x4C);
			const uint32_t value = Helper_50B490(obj);
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0x0C, value);
			return value;
		};
		auto frameWaitTail = [&]() {
			thread->SetCurrentStackState(1);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state < 0 || state > 6)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1:
		case 2:
			goto Gate2Flow;
		case 3:
			goto Gate3Flow;
		case 4:
			if (!gate(4))
				return;
			goto LabCa0d;
		case 5:
			goto Gate5Flow;
		case 6:
			goto Gate6Flow;
		case 0:
			break;
		default:
			popTail();
			return;
		}
		// State 0 body.
		thread->AdjustStackSize(1);
		refreshWord();
		frameWaitTail();
		return;
	Gate2Flow:
		if (!gate(2))
			return;
		{
			const uint32_t value = refreshWord();
			if (value != ParamWord(node, 0x08))
			{
				int tmp = 0;
				ScriptThread::CurrentScriptNode = node;
				Helper_50C050(thread, &tmp);
				if (node)
					node->_86B4B0(4);
				SetParamWord(node, 0x18, (uint32_t)tmp);
				goto Gate3Flow;
			}
		}
		goto LabCa0d;
	Gate3Flow:
		if (!gate(3))
			return;
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0x08, ParamWord(node, 0x0C));
		{
			int tmp = 1;
			ScriptThread::CurrentScriptNode = node;
			Helper_50C530(thread, &tmp);
		}
		if (!gate(4))
			return;
	LabCa0d:
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			const bool parentBitSet = !parent
				|| ((*(const uint8_t*)((const char*)parent + 0x88) & 1) != 0);
			if (!parentBitSet)
			{
				const uint32_t parentWord10 = ParamWord(parent, 0x10);
				if (parentWord10 != 0)
				{
					if (parentWord10 == 9)
					{
						thread->CurrentLocalSlot(0) = 0;
						frameWaitTail();
						return;
					}
					refreshWord();
					{
						int tmp = 0;
						ScriptThread::CurrentScriptNode = node;
						Helper_50C050(thread, &tmp);
						if (node)
							node->_86B4B0(4);
						SetParamWord(node, 0x18, (uint32_t)tmp);
					}
					goto Gate5Flow;
				}
			}
		}
		frameWaitTail();
		return;
	Gate5Flow:
		if (!gate(5))
			return;
		if (node)
			node->_86B4B0(0xF);
		SetParamWord(node, 0x44, 1);
		{
			int tmp = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_50C530(thread, &tmp);
		}
	Gate6Flow:
		if (!gate(6))
			return;
		frameWaitTail();
	}

	//  Purpose: park thread handler @0x50BC90 (REA
	//  pseudocode): state 0 AdjustStackSize(5) (five
	//  tEntity locals); states 1/2 gate pop(2); other
	//  states pop (StackSize -= 5, PopFromCallstack).
	//  Park tail: state 1, sleep flags, scene-time read,
	//  sleep-until -1. No self-push in the native body.
	static void Handler_50BC90(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state == 0)
		{
			thread->AdjustStackSize(5);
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

	//  Paired method states (native addresses in names).
	//  Native 0x50CE00 (method id 0x11E, thread
	//  Handler_50B5B0) (objdump). Purpose:
	//  StoreMethodInformation (@0x48CDF0, a2=-1) to
	//  Handler_50C8E0. Decrease tail.
	static void State_50CE00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_50B5B0, -1, &Handler_50C8E0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[279]);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x50BB00 (method id 0x13A, thread
	//  Handler_50B4E0) (objdump). Purpose: run
	//  Helper_50B6E0(thread, 0); when no saved callstack,
	//  StoreMethodInformation (@0x48CE10, a2=0) to
	//  Handler_50B5B0. Decrease tail either way.
	static void State_50BB00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_50B6E0(thread, 0);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_50B4E0, 0, &Handler_50B5B0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[279]);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x50B550 (method id 0x13B, thread
	//  Handler_50B4E0) (objdump). Purpose: copy the
	//  parent params[0x14] word chain into this node's
	//  params[0x48] (marker 0x10), that node's
	//  params[0x48] into params[0x4C] (marker 0x11), and
	//  the params[0x48] node's params[0x6C] into
	//  params[0x50] (marker 0x12). Decrease tail.
	static void State_50B550(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const parent = node->m_Parent;
		const uint32_t parent14 = ParamWord(parent, 0x14);
		node->_86B4B0(0x10);
		SetParamWord(node, 0x48, parent14);
		node->_86B4B0(0x11);
		SetParamWord(node, 0x4C, ParamWord((Node*)(uintptr_t)parent14, 0x48));
		{
			const uint32_t word6C = ParamWord((Node*)(uintptr_t)ParamWord(node, 0x48), 0x6C);
			node->_86B4B0(0x12);
			SetParamWord(node, 0x50, word6C);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x50CDD0 (method id 0x2BE, thread
	//  Handler_50B4E0) (objdump). Purpose:
	//  StoreMethodInformation (@0x48CE10, a2=0) to
	//  Handler_50C8E0. Decrease tail.
	static void State_50CDD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_50B4E0, 0, &Handler_50C8E0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[279]);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x50CB40 (method id 0x581, thread
	//  Handler_50C8E0) (objdump). Purpose: journal 0,
	//  params[0x08] = params[0x0C], refresh params[0x0C]
	//  from Helper_50B490 (journal 1), Helper_50C050 into
	//  params[0x18] (journal 4); when no saved callstack:
	//  journal 0xF, params[0x44] = 0, then Helper_50C530
	//  with slot = (params[0x08] != params[0x0C]). Decrease
	//  tail.
	static void State_50CB40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0x08, ParamWord(node, 0x0C));
		{
			const uint32_t value = Helper_50B490((const char*)(uintptr_t)ParamWord(node, 0x4C));
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0x0C, value);
		}
		int tmp = 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_50C050(thread, &tmp);
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x18, (uint32_t)tmp);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(0xF);
		SetParamWord(node, 0x44, 0);
		ScriptThread::CurrentScriptNode = node;
		{
			int slot2 = (ParamWord(node, 0x08) != ParamWord(node, 0x0C)) ? 1 : 0;
			Helper_50C530(thread, &slot2);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x50CCB0 (method id 0x582, thread
	//  Handler_50C8E0) (objdump). Purpose: as
	//  State_50CB40 but params[0x44] = 1.
	static void State_50CCB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0x08, ParamWord(node, 0x0C));
		{
			const uint32_t value = Helper_50B490((const char*)(uintptr_t)ParamWord(node, 0x4C));
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0x0C, value);
		}
		int tmp = 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_50C050(thread, &tmp);
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x18, (uint32_t)tmp);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(0xF);
		SetParamWord(node, 0x44, 1);
		ScriptThread::CurrentScriptNode = node;
		{
			int slot2 = (ParamWord(node, 0x08) != ParamWord(node, 0x0C)) ? 1 : 0;
			Helper_50C530(thread, &slot2);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x50BC00 (method id 0x641, thread
	//  Handler_50C8E0) (objdump). Purpose: args word 0 = 1
	//  when params[0x14] repeats one of
	//  params[0x24]/[0x28]/[0x2C]/[0x30] and params[0x18]
	//  repeats one of them too, else 0. Decrease tail.
	static void State_50BC00(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t result = 0;
		const uint32_t word14 = ParamWord(node, 0x14);
		auto inSet = [&](const uint32_t v) {
			return v == ParamWord(node, 0x24) || v == ParamWord(node, 0x28)
				|| v == ParamWord(node, 0x2C) || v == ParamWord(node, 0x30);
		};
		if (inSet(word14) && inSet(ParamWord(node, 0x18)))
			result = 1;
		if (args)
			*reinterpret_cast<uint32_t*>(args) = result;
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x50CD70 (method id 0x659, thread
	//  Handler_50C8E0) (objdump). Purpose:
	//  StoreMethodInformation (@0x48CDF0, a2=-1) to
	//  Handler_50BC90. Decrease tail.
	static void State_50CD70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_50C8E0, -1, &Handler_50BC90,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[279]);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x50BC50 (method id 0x668, thread
	//  Handler_50C8E0) (objdump). Purpose: args word 0 = 1
	//  when the params[0x4C] node's params[0x6C] (signed)
	//  lies in [0x1B, 0x20] or equals 0x26/0x27/0x34, else
	//  0. Decrease tail.
	static void State_50BC50(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const int32_t word6C = (int32_t)ParamWord(ParamNode(node, 0x4C), 0x6C);
		const bool inRange = (word6C >= 0x1B && word6C <= 0x20)
			|| word6C == 0x26 || word6C == 0x27 || word6C == 0x34;
		if (args)
			*reinterpret_cast<uint32_t*>(args) = inRange ? 1 : 0;
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x50CC00 (method id 0x685, thread
	//  Handler_50C8E0) (objdump). Purpose: journal 0,
	//  params[0x08] = params[0x0C], refresh params[0x0C]
	//  from Helper_50B490 (journal 1), Helper_50BEA0 into
	//  params[0x18] (journal 4); when no saved callstack
	//  and params[0x08] == params[0x0C], Helper_50C530 with
	//  slot = (params[0x08] != params[0x0C] ? 1 : 0)
	//  (both paths call it; see objdump 0x50cc6c/0x50cc8e).
	//  Decrease tail.
	static void State_50CC00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0x08, ParamWord(node, 0x0C));
		{
			const uint32_t value = Helper_50B490((const char*)(uintptr_t)ParamWord(node, 0x4C));
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0x0C, value);
		}
		int tmp = 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_50BEA0(thread, &tmp);
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x18, (uint32_t)tmp);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		{
			int slot2 = (ParamWord(node, 0x08) != ParamWord(node, 0x0C)) ? 1 : 0;
			Helper_50C530(thread, &slot2);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x50CDA0 (method id 0x657, thread
	//  Handler_50BC90) (objdump). Purpose:
	//  StoreMethodInformation (@0x48CDF0, a2=-1) to
	//  Handler_50C8E0. Decrease tail.
	static void State_50CDA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_50BC90, -1, &Handler_50C8E0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[279]);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x50BD10 (method id 0x65A, thread
	//  Handler_50BC90) (objdump). Purpose: when the
	//  params[0x50] node's params[0x28] is 0, Decrease at
	//  once. Else journal 5, params[0x1C] = that node's
	//  params[0x20] node's params[0x24]; slot 0 =
	//  Helper_50B490(params[0x4C] sub-object), slot 1 =
	//  Helper_50B4B0 (params[0x34] equality swaps in
	//  params[0x38]). When the parent params[0x10] is 7 or
	//  8: slot 2 = Helper_50BB90({slot 1}), slot 4 =
	//  Helper_50BB90({slot 0}) (saved bails between),
	//  dispatch _86A250(0x46, {slot 2, -1}) and
	//  _86A250(0x47, {slot 4, -1}) on the parent
	//  (@0x86A250), AnimLayer::SetCrossBlendSpeed(0)
	//  (@0x501140) on the parent twice around
	//  Helper_50B460(parent, slot 4 float), then send -63
	//  (null) to the parent. Otherwise send -67 (null) to
	//  the parent. Decrease tail either way.
	static void State_50BD10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const node50 = ParamNode(node, 0x50);
		if (ParamWord(node50, 0x28) == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			const uint32_t word24 = ParamWord(ParamNode(node50, 0x20), 0x24);
			node->_86B4B0(5);
			SetParamWord(node, 0x1C, word24);
		}
		const char* const obj4C = (const char*)(uintptr_t)ParamWord(node, 0x4C);
		thread->CurrentLocalSlot(0) = (int)Helper_50B490(obj4C);
		thread->CurrentLocalSlot(1) = (int)Helper_50B4B0(obj4C);
		if ((uint32_t)thread->CurrentLocalSlot(1) == ParamWord(node, 0x34))
			thread->CurrentLocalSlot(1) = (int)ParamWord(node, 0x38);
		Node* const parent = node->m_Parent;
		const uint32_t parent10 = ParamWord(parent, 0x10);
		if (parent10 != 7 && parent10 != 8)
		{
			SendScript(parent, -67, nullptr);
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			int buf[2] = { 0, thread->CurrentLocalSlot(1) };
			ScriptThread::CurrentScriptNode = node;
			Helper_50BB90(thread, buf);
			thread->CurrentLocalSlot(2) = buf[0];
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			int buf[2] = { 0, thread->CurrentLocalSlot(0) };
			ScriptThread::CurrentScriptNode = node;
			Helper_50BB90(thread, buf);
			thread->CurrentLocalSlot(4) = buf[0];
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t dispatchBuf[2] = { (uint32_t)thread->CurrentLocalSlot(2), 0xFFFFFFFF };
			if (parent)
				parent->_86A250(0x46, dispatchBuf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (parent)
		{
			if (AnimLayer* const anim = dynamic_cast<AnimLayer*>(parent))
				anim->SetCrossBlendSpeed(0.0f);
		}
		{
			uint32_t dispatchBuf[2] = { (uint32_t)thread->CurrentLocalSlot(4), 0xFFFFFFFF };
			if (parent)
				parent->_86A250(0x47, dispatchBuf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Helper_50B460(parent, (uint32_t)thread->CurrentLocalSlot(4));
		if (parent)
		{
			if (AnimLayer* const anim = dynamic_cast<AnimLayer*>(parent))
				anim->SetCrossBlendSpeed(0.0f);
		}
		SendScript(parent, -63, nullptr);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_action_ctrl_monitor", "Node", false, true);

		inst->AddMember(0x16a7, nullptr, 0);
		inst->AddMember(0x16a8, nullptr, 0);
		inst->AddMember(0x16a9, nullptr, 0);
		inst->AddMember(0x16aa, nullptr, 0);
		inst->AddMember(0x16ab, nullptr, 0);
		inst->AddMember(0x165a, nullptr, 0);
		inst->AddMember(0x16ac, nullptr, 0);
		inst->AddMember(0x16ad, nullptr, 0);
		inst->AddMember(0x16ae, nullptr, 0);
		inst->AddMember(0x16af, nullptr, 0);
		inst->AddMember(0x16b0, nullptr, 0);
		inst->AddMember(0x16b1, nullptr, 0);
		inst->AddMember(0x16b2, nullptr, 0);
		inst->AddMember(0x16b3, nullptr, 0);
		inst->AddMember(0x16b4, nullptr, 0);
		inst->AddMember(0x166d, nullptr, 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		//  field_60 = Handler_50B4E0 (native ctor @0x50CE30
		//  store at 0x50CE78).
		inst->SetField60(&Handler_50B4E0);
		inst->AddMethod(0x11E, &Handler_50B5B0, &State_50CE00);
		inst->AddMethod(0x13A, &Handler_50B4E0, &State_50BB00);
		inst->AddMethod(0x13B, &Handler_50B4E0, &State_50B550);
		inst->AddMethod(0x2BE, &Handler_50B4E0, &State_50CDD0);
		inst->AddMethod(0x581, &Handler_50C8E0, &State_50CB40);
		inst->AddMethod(0x582, &Handler_50C8E0, &State_50CCB0);
		inst->AddMethod(0x641, &Handler_50C8E0, &State_50BC00);
		inst->AddMethod(0x657, &Handler_50BC90, &State_50CDA0);
		inst->AddMethod(0x659, &Handler_50C8E0, &State_50CD70);
		inst->AddMethod(0x65A, &Handler_50BC90, &State_50BD10);
		inst->AddMethod(0x668, &Handler_50C8E0, &State_50BC50);
		inst->AddMethod(0x685, &Handler_50C8E0, &State_50CC00);
		inst->AddLocal(&Handler_50B4E0, nullptr);
		inst->AddLocal(&Handler_50B5B0, nullptr);
		inst->AddLocal(&Handler_50C8E0, tINTEGER);
		inst->AddLocal(&Handler_50BC90, tEntity);
		inst->AddLocal(&Handler_50BC90, tEntity);
		inst->AddLocal(&Handler_50BC90, tEntity);
		inst->AddLocal(&Handler_50BC90, tEntity);
		inst->AddLocal(&Handler_50BC90, tEntity);

		inst->CalculateSize();

		return inst;
	};
};

character_action_ctrl_monitor::Create();
