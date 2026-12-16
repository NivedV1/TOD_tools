//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x668010, Handler_665630 @0x665630 (field_60; methods
//    0x13A/0x13B/0x13C/0x13E/0x144/0x161/0x165/0x2E3/0x2FC/0x2FD/
//    0x519/0x51A), Handler_665880 @0x665880 (0x19F/0x2FC/0x2FD),
//    Handler_665960 @0x665960 (0x24B/0x267/0x298), Handler_666130
//    @0x666130 (0x19F/0x51B/0x51C), Local_6657B0 @0x6657B0,
//    Local_665AB0 @0x665AB0, Local_665B70 @0x665B70, Local_667D00
//    @0x667D00, and unregistered helpers Helper_665C80 @0x665C80,
//    Helper_665F60 @0x665F60, Helper_666530 @0x666530, Helper_6668B0
//    @0x6668B0, Helper_667C10 @0x667C10. GlobalScriptsArray[319]
//    (@0xA3BCA0) is the baked script the method pairs are installed
//    against.
//
//  Default weapon (Model): a weapon model whose states arm the
//  muzzle/orientation machinery (Helper_665F60), copy weapon stats
//  from params+0x38 (Helper_6668B0), spin the barrel node
//  (Handler_666130) and fire the 0x4EB/0x165/0x13E/0x2E7 scripts on
//  the params+0x40/+0x3C nodes. Null guards are port-side (native
//  dereferences directly).

class default_weapon : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)];
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: read a scalar parameter word at a node's parameters
	//  byteOffset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk);
	//  out zeroed first, routed through the node's baked script.
	static void PollWord_869E80(Node* node, const int propertyId, int* out)
	{
		*out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyId, out);
	}

	//  Purpose: read one entity property (@0x86A6A0 GetScriptEntity
	//  PropertyValue) on a node into a word slot.
	static void GetProp_86A6A0(Node* node, const int propertyId, uint32_t* out)
	{
		if (out)
			*out = 0;
		if (node && out)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)out);
	}

	//  Purpose: element scale (word count) of a list type at +0x24.
	static int ListElemScale(DataType* type)
	{
		return type ? *(const int*)((const char*)type + 0x24) : 0;
	}

	//  Purpose: element word of a list handle: [[list+4]+4] plus
	//  index*elemSize words. Null guards are port-side.
	static uint32_t ListElemWord(const uint32_t listHandle, DataType* type, const int index)
	{
		if (!listHandle || listHandle < 0x1000000)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listHandle + 4);
		if (!mid || mid < 0x1000000)
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base || base < 0x1000000)
			return 0;
		return *(const uint32_t*)(uintptr_t)(base + 4 * index * ListElemScale(type));
	}

	//  Purpose: raw word at [ptr+byteOffset] for the native double
	//  dereferences in Helper_6668B0's tail. Null guards port-side.
	static uint32_t RawWord(const uint32_t ptr, const int byteOffset)
	{
		if (!ptr || ptr < 0x1000000)
			return 0;
		return *(const uint32_t*)(uintptr_t)(ptr + byteOffset);
	}

	//  Purpose: native @0x62E110 flag helper (per-file copy): bail
	//  when Common params+0x88 is set or target null; else clear the
	//  Disable bit via SetFlags(flags & 0xFFE) on the target node.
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

	//  Purpose: native @0x62E140 flag helper (per-file copy): bail
	//  when target equals Current params+0x84, Current params+0x88
	//  is set, or target null; else set the Disable bit via
	//  SetFlags((flags & 0xFFE) | 1) on the target node.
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

	//  Purpose: native @0x62E180 pair-flag helper (per-file copy):
	//  when pair[0] is non-null, SetFlags((flags & 0xFFF) | pair[1]).
	static void Helper_62E180(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: native @0x62E1B0 pair-flag helper (per-file copy):
	//  when pair[0] is non-null, SetFlags((flags & ~pair[1]) & 0xFFF).
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & ~pair[1]) & 0xFFF));
	}

	//  Purpose: park helper @0x665C80 (cdecl (thread, unused);
	//  called by State_665EC0 with (thread, 0)): when params+0x3C is
	//  set, poll its property 0x17 and TriggerGlobalScript(0x332,
	//  {current node}) on the polled node (saved-ref bail); then
	//  TriggerGlobalScript(0x50B, {current node}) on the Cache
	//  params+0x544 node.
	static void Helper_665C80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		if (params[0x3C / sizeof(uint32_t)] != 0)
		{
			Node* const owner = ParamNode(node, 0x3C);
			int polled = 0;
			PollWord_869E80(owner, 0x17, &polled);
			int arg = (int)(uintptr_t)node;
			if (Node* const polledNode = (Node*)(uintptr_t)(uint32_t)polled)
				polledNode->TriggerGlobalScript(0x332, &arg);
			if (thread && thread->HasCallStackRef())
				return;
		}

		Node* const target = ParamNode(CacheScriptNode, 0x544);
		int arg = (int)(uintptr_t)node;
		if (target)
			target->TriggerGlobalScript(0x50B, &arg);
	}

	//  Purpose: interp helper @0x666530 (cdecl (thread, unused);
	//  called by Local_667D00 state 5 and Helper_6668B0): poll
	//  property 5 on params+0x40; the mode (bits 11..13 of the polled
	//  node's +0x114 word, or the Cache params+0x2C0 list entry at
	//  params+0x14 when those bits are clear, journal 0x1D on the
	//  Cache params+0x2C0 node) selects a [lo,hi] float pair in the
	//  Cache params+0x2C0 node's params (0xC/0x10, 0x14/0x18,
	//  0x1C/0x20, 0x24/0x28, 0x2C/0x30; mode 3 is the default);
	//  interp = lo + (hi-lo)*Rand_number. Then journal 0x1A on the
	//  current node and params+0x80 = (int)(interp * 0.01f *
	//  params+0x7C), clamped to >= 1 (journal 0x1A again), and when
	//  params+0x14 == 5 and the value is odd, bumped by 1 (journal
	//  0x1A again).
	static void Helper_666530(ScriptThread*, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const cache2C0 = ParamNode(CacheScriptNode, 0x2C0);

		int mode = 3;
		int polled = 0;
		PollWord_869E80(ParamNode(node, 0x40), 5, &polled);
		if (polled != 0)
		{
			int polled2 = 0;
			PollWord_869E80(ParamNode(node, 0x40), 5, &polled2);
			const uint32_t word114 = polled2
				? *(const uint32_t*)((const char*)(uintptr_t)(uint32_t)polled2 + 0x114) : 0;
			if ((word114 & 0x3800) == 0)
			{
				if (cache2C0)
					cache2C0->_86B4B0(0x1D);
				const uint32_t list = cache2C0 ? ParamWord(cache2C0, 0x7C) : 0;
				mode = (int)ListElemWord(list, (DataType*)GlobalScriptsArray[216],
				                         (int)params[0x14 / sizeof(uint32_t)]);
			}
			else
			{
				mode = (int)((word114 >> 11) & 7);
			}
		}

		float interp = 0.0f;
		if (mode >= 1 && mode <= 5 && cache2C0 && cache2C0->m_Parameters)
		{
			const int loOff = 0x0C + 4 * (mode - 1) * 2;
			const float lo = *(const float*)&cache2C0->m_Parameters[loOff / sizeof(uint32_t)];
			const float hi = *(const float*)&cache2C0->m_Parameters[(loOff + 4) / sizeof(uint32_t)];
			float rand01 = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&rand01);
			interp = (hi - lo) * rand01 + lo;
		}

		node->_86B4B0(0x1A);
		const float scaled = interp * 0.01f * (float)(int)params[0x7C / sizeof(uint32_t)];
		int value = (int)scaled;
		params[0x80 / sizeof(uint32_t)] = (uint32_t)value;
		if (value < 1)
		{
			node->_86B4B0(0x1A);
			params[0x80 / sizeof(uint32_t)] = 1;
			value = 1;
		}
		if ((int)params[0x14 / sizeof(uint32_t)] == 5 && (value & 1) != 0)
		{
			node->_86B4B0(0x1A);
			params[0x80 / sizeof(uint32_t)] = (uint32_t)(value + 1);
		}
	}

	//  Purpose: weapon-stat copy helper @0x6668B0 (cdecl (thread,
	//  outSlot); called by State_667C90 and Helper_667C10): resolve
	//  the entry from Cache params+0x424 (or +0x428 when
	//  params+0x14 == 0xE, journals 0xE9/0xEA on Cache), trigger
	//  script 0x46 with {entry} on the current node, then copy the
	//  params+0x3BC entry's fields (+0x38) and the weapon stats read
	//  from that node (properties 0x1F0, 0, 0xA76 x2, 0x1134,
	//  0x1236, 0x1D9, 0x17, 0x1238, 0x1152, 0x111F, 0x1153, 0xF5D,
	//  0xC7C, 0xA2C, 0x1253, 0x1254, 0x50, 0xAF2, 0x1235, 0xD5A,
	//  0x10FA, 0xD5B, 0x1242..0x1246, 0x291) into params+0x1C..0x10C,
	//  derive the frame-time properties 6/5/7/0xC/0xE/0xF/0x10/0x12/
	//  0x14/0x16/0x17 from the 0x1255..0x125A rates on that node, then
	//  switch on params+0x14 to set params+0x24/+0x28 (and fire 0x46
	//  on the Cache params+0x42C list entries, with property 10 =
	//  (list entry property 0x2E - 1) and property 0x2D set on the
	//  +0x38 node) and params+0x7C. Finally run Helper_666530 when
	//  params+0x30 == 0, copy the Cache params+0x40C entry words
	//  (type 203) into params+0xAC..0xB8, fire 0x50A on the Cache
	//  params+0x544 node, and run the flag helpers 0x62E180/0x62E1B0
	//  on {current node, 4} under Common according to the bit-2 flag
	//  test and the params+0x3C node's 0x372/0xF5/0x696 chain; sets
	//  *outSlot = 1 on completion (0 when the entry is null).
	static void Helper_6668B0(ScriptThread* thread, uint32_t* outSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const type203 = (DataType*)GlobalScriptsArray[203];
		DataType* const list216 = (DataType*)GlobalScriptsArray[216];

		uint32_t entry = 0;
		if ((int)params[0x14 / sizeof(uint32_t)] == 0xE)
		{
			const uint32_t list = ParamWord(CacheScriptNode, 0x428);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xEA);
			entry = ListElemWord(list, list65, (int)params[0x18 / sizeof(uint32_t)]);
		}
		else
		{
			const uint32_t list = ParamWord(CacheScriptNode, 0x424);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xE9);
			entry = ListElemWord(list, list65, (int)params[0x14 / sizeof(uint32_t)]);
		}
		if (entry == 0)
		{
			if (outSlot)
				*outSlot = 0;
			return;
		}
		{
			int buf[1] = {(int)entry};
			node->TriggerGlobalScript(0x46, buf);
		}
		if (thread && thread->HasCallStackRef())
			return;

		{
			const uint32_t list = ParamWord(CacheScriptNode, 0x3BC);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xCF);
			node->_86B4B0(10);
			params[0x38 / sizeof(uint32_t)] =
				ListElemWord(list, list65, (int)params[0x14 / sizeof(uint32_t)]);
		}
		Node* const statNode = ParamNode(node, 0x38);

		auto getWord = [&](int propId, int journalId, int paramOff) {
			uint32_t v = 0;
			GetProp_86A6A0(statNode, propId, &v);
			if (journalId >= 0)
				node->_86B4B0((uint32_t)journalId);
			if (paramOff >= 0)
				params[paramOff / sizeof(uint32_t)] = v;
			return v;
		};
		auto getFloat = [&](int propId, int journalId, int paramOff) {
			uint32_t v = getWord(propId, journalId, paramOff);
			return *(const float*)&v;
		};
		auto pollWord = [&](int propId, int journalId, int paramOff) {
			int v = 0;
			PollWord_869E80(statNode, propId, &v);
			node->_86B4B0((uint32_t)journalId);
			params[paramOff / sizeof(uint32_t)] = (uint32_t)v;
			return v;
		};

		getWord(0x1F0, 3, 0x1C);
		pollWord(0, 4, 0x20);
		getWord(0xA76, 0x13, 0x64);
		getWord(0xA76, 0x14, 0x68);
		{
			uint32_t discarded = 0;
			GetProp_86A6A0(statNode, 0x1134, &discarded);
		}
		getFloat(0x1236, 0x15, 0x6C);
		getWord(0x1D9, 0x16, 0x70);
		pollWord(0x17, 0x17, 0x74);
		getFloat(0x1238, 0x18, 0x78);
		getFloat(0x1152, 0x1E, 0x90);
		getFloat(0x111F, 0x1F, 0x94);
		getFloat(0x1153, 0x20, 0x98);
		getFloat(0xF5D, 0x1B, 0x84);
		getFloat(0xC7C, 0x1C, 0x88);
		getFloat(0xA2C, 0x1D, 0x8C);
		{
			const float a = getFloat(0x1253, -1, -1);
			const float b = getFloat(0x1253, -1, -1);
			node->_86B4B0(0x21);
			*(float*)&params[0x9C / sizeof(uint32_t)] = b * a;
		}
		{
			const float a = getFloat(0x1254, -1, -1);
			const float b = getFloat(0x1254, -1, -1);
			node->_86B4B0(0x22);
			*(float*)&params[0xA0 / sizeof(uint32_t)] = b * a;
		}
		pollWord(0x50, 0x23, 0xA4);
		getWord(0xAF2, 0xE, 0x50);
		getWord(0x1235, 0xF, 0x54);
		getWord(0xD5A, 0x10, 0x58);
		getWord(0x10FA, 0x11, 0x5C);
		getWord(0xD5B, 0x12, 0x60);
		getWord(0x1242, 0x31, 0xF8);
		getFloat(0x1243, 0x32, 0xFC);
		getFloat(0x1244, 0x33, 0x100);
		getFloat(0x1245, 0x34, 0x104);
		getFloat(0x1246, 0x35, 0x108);
		getWord(0x291, 0x36, 0x10C);

		auto addPropFloat = [&](int propSlot, float value) {
			if (statNode)
				statNode->AddScriptProperty((uint32_t)propSlot, (const uint32_t*)&value);
		};
		auto addPropWord = [&](int propSlot, uint32_t value) {
			if (statNode)
				statNode->AddScriptProperty((uint32_t)propSlot, (const uint32_t*)&value);
		};

		{
			float rate = 0.0f;
			uint32_t raw = 0;
			GetProp_86A6A0(statNode, 0x1255, &raw);
			rate = *(const float*)&raw;
			if (rate == 0.0f)
			{
				rate = 1.0f;
				if (statNode)
					statNode->CallPropertySetter(0x1255, &rate);
			}
			uint32_t b = 0;
			GetProp_86A6A0(statNode, 0x1255, &b);
			addPropFloat(6, 60.0f / *(const float*)&b);
		}
		{
			uint32_t b = 0;
			GetProp_86A6A0(statNode, 0x1256, &b);
			addPropFloat(5, 60.0f / *(const float*)&b);
		}
		{
			int polled = 0;
			PollWord_869E80(statNode, 5, &polled);
			addPropWord(7, (uint32_t)polled);
		}
		{
			uint32_t b = 0;
			GetProp_86A6A0(statNode, 0x1257, &b);
			float v = 60.0f / *(const float*)&b;
			if (statNode)
				statNode->CallPropertySetter(0xE4D, &v);
			uint32_t back = 0;
			GetProp_86A6A0(statNode, 0xE4D, &back);
			addPropWord(0xC, back);
		}
		{
			uint32_t v = 0;
			GetProp_86A6A0(statNode, 0x112C, &v);
			if (statNode)
				statNode->CallPropertySetter(0x112C, &v);
			float zero = 0.0f;
			addPropFloat(0xE, zero);
		}
		{
			uint32_t raw = 0;
			GetProp_86A6A0(statNode, 0x1258, &raw);
			float v = *(const float*)&raw;
			if (v == 0.0f)
			{
				v = 0.1f;
			}
			else
			{
				uint32_t b = 0;
				GetProp_86A6A0(statNode, 0x1258, &b);
				v = 60.0f / *(const float*)&b;
			}
			addPropFloat(0xF, v);
			int polled = 0;
			PollWord_869E80(statNode, 0xF, &polled);
			addPropWord(0x10, (uint32_t)polled);
		}
		{
			uint32_t v = 0;
			GetProp_86A6A0(statNode, 0x1130, &v);
			if (statNode)
				statNode->CallPropertySetter(0x1130, &v);
			float zero = 0.0f;
			addPropFloat(0x12, zero);
		}
		{
			uint32_t b = 0;
			GetProp_86A6A0(statNode, 0x1259, &b);
			float v = 60.0f / *(const float*)&b;
			if (statNode)
				statNode->CallPropertySetter(0x1132, &v);
			uint32_t back = 0;
			GetProp_86A6A0(statNode, 0x1132, &back);
			addPropWord(0x14, back);
		}
		{
			uint32_t v = 0;
			GetProp_86A6A0(statNode, 0x1134, &v);
			if (statNode)
				statNode->CallPropertySetter(0x1134, &v);
		}
		{
			uint32_t b = 0;
			GetProp_86A6A0(statNode, 0x125A, &b);
			const uint32_t v = (uint32_t)(100.0f / *(const float*)&b);
			addPropWord(0x16, v);
			int polled = 0;
			PollWord_869E80(statNode, 0x16, &polled);
			addPropWord(0x17, (uint32_t)polled);
		}

		//  Cache params+0x42C entries 0/1 and their property 0x2E - 1.
		uint32_t elem0 = 0;
		uint32_t elem1 = 0;
		float count0 = 0.0f;
		float count1 = 0.0f;
		{
			const uint32_t list = ParamWord(CacheScriptNode, 0x42C);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xEB);
			elem0 = ListElemWord(list, list65, 0);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xEB);
			uint32_t prop = 0;
			GetProp_86A6A0((Node*)(uintptr_t)elem0, 0x2E, &prop);
			count0 = (float)(int)(prop - 1);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xEB);
			elem1 = ListElemWord(list, list65, 1);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xEB);
			prop = 0;
			GetProp_86A6A0((Node*)(uintptr_t)elem1, 0x2E, &prop);
			count1 = (float)(int)(prop - 1);
		}

		const int mode = (int)params[0x14 / sizeof(uint32_t)];
		auto fireMode = [&](int p24, int p28, uint32_t elem, float count, int scale7C) {
			node->_86B4B0(5);
			params[0x24 / sizeof(uint32_t)] = (uint32_t)p24;
			node->_86B4B0(6);
			params[0x28 / sizeof(uint32_t)] = (uint32_t)p28;
			int polled = 0;
			PollWord_869E80(statNode, 9, &polled);
			int buf[1] = {(int)elem};
			if (Node* const elemNode = (Node*)(uintptr_t)elem)
				elemNode->TriggerGlobalScript(0x46, buf);
			if (thread && thread->HasCallStackRef())
				return false;
			addPropFloat(10, count);
			polled = 0;
			PollWord_869E80(statNode, 9, &polled);
			const uint32_t setterWord = (uint32_t)count;
			if (statNode)
				statNode->CallPropertySetter(0x2D, &setterWord);
			node->_86B4B0(0x19);
			params[0x7C / sizeof(uint32_t)] =
				params[0x68 / sizeof(uint32_t)] * (uint32_t)scale7C;
			return true;
		};
		auto fireNoTrigger = [&](int p24, int p28, int mult7C) {
			node->_86B4B0(5);
			params[0x24 / sizeof(uint32_t)] = (uint32_t)p24;
			node->_86B4B0(6);
			params[0x28 / sizeof(uint32_t)] = (uint32_t)p28;
			node->_86B4B0(0x19);
			params[0x7C / sizeof(uint32_t)] =
				params[0x68 / sizeof(uint32_t)] * (uint32_t)mult7C;
		};

		bool modeDone = true;
		switch (mode)
		{
		case 0: modeDone = fireMode(1, 0, elem0, count0, 1); break;
		case 1: modeDone = fireMode(1, 1, elem0, count0, 1); break;
		case 2: modeDone = fireMode(2, 1, elem1, count1, 1); break;
		case 3: modeDone = fireMode(2, 1, elem1, count1, 1); break;
		case 4: modeDone = fireMode(2, 2, elem0, count0, 1); break;
		case 5:
			node->_86B4B0(5);
			params[0x24 / sizeof(uint32_t)] = 1;
			node->_86B4B0(6);
			params[0x28 / sizeof(uint32_t)] = 1;
			{
				int polled = 0;
				PollWord_869E80(statNode, 9, &polled);
				int buf[1] = {(int)elem0};
				if (Node* const elemNode = (Node*)(uintptr_t)elem0)
					elemNode->TriggerGlobalScript(0x46, buf);
				if (thread && thread->HasCallStackRef())
					return;
				addPropFloat(10, count0);
				polled = 0;
				PollWord_869E80(statNode, 9, &polled);
				const uint32_t setterWord = (uint32_t)count0;
				if (statNode)
					statNode->CallPropertySetter(0x2D, &setterWord);
				node->_86B4B0(0x19);
				params[0x7C / sizeof(uint32_t)] = params[0x68 / sizeof(uint32_t)] << 1;
			}
			break;
		case 6: modeDone = fireMode(1, 0, elem1, count1, 1); break;
		case 7: case 8: case 9: case 10:
			modeDone = fireMode(2, 3, elem1, count1, 1); break;
		case 0xB: case 0x11: case 0x12: case 0x13:
			fireNoTrigger(4, -1, 5); break;
		case 0xC: fireNoTrigger(2, 1, 5); break;
		case 0xD: fireNoTrigger(2, 3, 5); break;
		case 0xE: fireNoTrigger(0, -1, 1); break;
		case 0xF: modeDone = fireMode(1, 1, elem0, count0, 1); break;
		case 0x10: modeDone = fireMode(6, 4, elem1, count1, 1); break;
		default: break;
		}
		if (!modeDone)
			return;

		if ((int)params[0x30 / sizeof(uint32_t)] == 0)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_666530(thread, nullptr);
			if (thread && thread->HasCallStackRef())
				return;
		}

		{
			const uint32_t list = ParamWord(CacheScriptNode, 0x40C);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xE3);
			node->_86B4B0(0x25);
			const uint32_t elem = ListElemWord(list, type203, mode);
			//  Native reads [[elem+4]+4] + k*scale65 for k = 0..3.
			const uint32_t base = RawWord(RawWord(elem, 4), 4);
			const int scale65 = ListElemScale(list65);
			params[0xAC / sizeof(uint32_t)] = base ? *(const uint32_t*)(uintptr_t)base : 0;
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xE3);
			node->_86B4B0(0x26);
			params[0xB0 / sizeof(uint32_t)] =
				base ? *(const uint32_t*)(uintptr_t)(base + 4 * scale65) : 0;
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xE3);
			node->_86B4B0(0x27);
			params[0xB4 / sizeof(uint32_t)] =
				base ? *(const uint32_t*)(uintptr_t)(base + 8 * scale65) : 0;
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xE3);
			node->_86B4B0(0x28);
			params[0xB8 / sizeof(uint32_t)] =
				base ? *(const uint32_t*)(uintptr_t)(base + 12 * scale65) : 0;
		}

		{
			Node* const target = ParamNode(CacheScriptNode, 0x544);
			int arg = (int)(uintptr_t)node;
			if (target)
				target->TriggerGlobalScript(0x50A, &arg);
		}
		if (thread && thread->HasCallStackRef())
			return;

		const uint32_t flagBit = (node->m_Flags.m_Flags & 0xFFF) >> 2 & 1;
		bool setOut = false;
		if (flagBit == 0)
		{
			Node* const owner = ParamNode(node, 0x3C);
			if (!owner)
			{
				setOut = true;
			}
			else
			{
				uint32_t f5 = 0;
				GetProp_86A6A0(owner, 0xF5, &f5);
				uint32_t p696 = 0;
				GetProp_86A6A0((Node*)(uintptr_t)f5, 0x696, &p696);
				if (p696 == 0x2B)
				{
					uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 4};
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E180(thread, pair);
				}
				else
				{
					setOut = true;
				}
			}
		}
		else
		{
			Node* const owner = ParamNode(node, 0x3C);
			if (!owner)
			{
				uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 4};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E1B0(thread, pair);
			}
			else
			{
				uint32_t out372 = 0;
				GetProp_86A6A0(owner, 0x372, &out372);
				int poll4 = 0;
				PollWord_869E80((Node*)(uintptr_t)out372, 4, &poll4);
				uint32_t f5 = 0;
				GetProp_86A6A0(owner, 0xF5, &f5);
				uint32_t p696 = 0;
				GetProp_86A6A0((Node*)(uintptr_t)f5, 0x696, &p696);
				if (poll4 != 0 || p696 == 0x2B)
				{
					setOut = true;
				}
				else
				{
					uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 4};
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E1B0(thread, pair);
				}
			}
		}
		if (!setOut)
		{
			if (thread && thread->HasCallStackRef())
				return;
		}
		if (outSlot)
			*outSlot = 1;
	}

	//  Purpose: reparent helper @0x667C10 (cdecl (thread, unused);
	//  called by State_667CE0 with (thread, 0)): poll property 9 on
	//  params+0x40, SetParent(params+0x40) on the current node, run
	//  Helper_6668B0, then (saved-ref gates) TriggerGlobalScript
	//  (0x13A, null) on params+0x40 and Helper_62E110 on the current
	//  node under CommonScriptNode.
	static void Helper_667C10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const parentNode = ParamNode(node, 0x40);

		int polled = 0;
		PollWord_869E80(parentNode, 9, &polled);
		if (parentNode)
			node->SetParent(parentNode);

		uint32_t out = 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_6668B0(thread, &out);
		if (thread && thread->HasCallStackRef())
			return;

		if (parentNode)
			parentNode->TriggerGlobalScript(0x13A, nullptr);
		if (thread && thread->HasCallStackRef())
			return;

		int slot = (int)(uintptr_t)node;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, &slot);
	}

	//  Purpose: muzzle setup helper @0x665F60 (cdecl (thread,
	//  outSlot); called by State_666110 with a stack out slot):
	//  journal 0 on the current node, params+0x10 = 3, enable aux
	//  quad tree; when params+0x2C/+0x30 are clear, bump the user
	//  type by 0x800 once and set flag bit 1 once (via
	//  SetFlags((flags & 0xFFF) + 2) when clear). Journal 0xB,
	//  params+0x3C = 0, resolve the "muzzle" child into params+0x40
	//  (journal 0xC); when no saved ref and the child exists, copy
	//  its position into params+0xBC..0xC4 (journal 0x29) and seed
	//  params+0xC8 = 0.5f (0x2A), +0xCC = 4.712389f (0x2B), +0xD0 =
	//  0 (0x2C), +0xD4 = 6.2831855f (0x2D), +0xD8 = 25.0f (0x2E);
	//  *outSlot mirrors the muzzle presence.
	static void Helper_665F60(ScriptThread* thread, uint32_t* outSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(0);
		params[0x10 / sizeof(uint32_t)] = 3;
		node->SetShouldUseAuxQuadTree(true);

		if (params[0x2C / sizeof(uint32_t)] == 0 && params[0x30 / sizeof(uint32_t)] == 0)
		{
			const int userType = node->GetUserType();
			if (((userType >> 11) & 1) == 0)
				node->SetUserType(userType + 0x800);
			const uint32_t flagWord = node->m_Flags.m_Flags & 0xFFF;
			if (((flagWord >> 1) & 1) == 0)
				node->SetFlags((int)(flagWord + 2));
		}

		node->_86B4B0(0xB);
		params[0x3C / sizeof(uint32_t)] = 0;
		int findArgs[2] = {0, (int)(uintptr_t)"muzzle"};
		node->FindNode_Impl(findArgs);
		node->_86B4B0(0xC);
		params[0x40 / sizeof(uint32_t)] = (uint32_t)findArgs[0];

		if (thread && thread->HasCallStackRef())
			return;
		if ((Node*)(uintptr_t)params[0x40 / sizeof(uint32_t)])
		{
			Vector4f pos;
			((Node*)(uintptr_t)params[0x40 / sizeof(uint32_t)])->GetPos(pos);
			node->_86B4B0(0x29);
			params[0xBC / sizeof(uint32_t)] = *(const uint32_t*)&pos.x;
			params[0xC0 / sizeof(uint32_t)] = *(const uint32_t*)&pos.y;
			params[0xC4 / sizeof(uint32_t)] = *(const uint32_t*)&pos.z;
			node->_86B4B0(0x2A);
			*(float*)&params[0xC8 / sizeof(uint32_t)] = 0.5f;
			node->_86B4B0(0x2B);
			*(float*)&params[0xCC / sizeof(uint32_t)] = 4.712389f;
			node->_86B4B0(0x2C);
			*(float*)&params[0xD0 / sizeof(uint32_t)] = 0.0f;
			node->_86B4B0(0x2D);
			*(float*)&params[0xD4 / sizeof(uint32_t)] = 6.2831855f;
			node->_86B4B0(0x2E);
			*(float*)&params[0xD8 / sizeof(uint32_t)] = 25.0f;
			if (outSlot)
				*outSlot = 1;
		}
		else if (outSlot)
		{
			*outSlot = 0;
		}
	}

	//  Purpose: park handler @0x665630 (field_60; thread handler for
	//  methods 0x13A/0x13B/0x13C/0x13E/0x144/0x161/0x165/0x2E3/
	//  0x2FC/0x2FD/0x519/0x51A): state 0 falls into the park
	//  epilogue, states 1/2 gate PopFromStackAndSetCurrent(2) when a
	//  saved callstack ref exists (-1 releases, 1 returns), any other
	//  state releases. Epilogue: state = 1, Sleeping set /
	//  SleepRealTime cleared, scene time read, sleep until -1.
	static void Handler_665630(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: park handler @0x665880 (thread handler for methods
	//  0x19F/0x2FC/0x2FD; jump table @0x665944, states 0..3):
	//  state 0 polls property 1 on params+0x3C; when it equals 7,
	//  polls property 0x17 on the same node and fires
	//  TriggerGlobalScript(0x2F7, {current node}) on the polled
	//  node, then gates pop(1); otherwise parks with state 2 and
	//  SetSleepTime(-1). State 1 enters at the gate pop(1). States
	//  2/3 gate pop(3) and release.
	static void Handler_665880(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		auto gate = [&](int words) -> int {
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(words);
			if (r == -1)
				return -1;
			if (r == 1)
				return 1;
			return 0;
		};
		auto parkSleep2 = [&]() {
			thread->GetCurrentStackElement()->m_Current = 2;
			thread->SetSleepTime(-1.0f, false);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			{
				int polled1 = 0;
				PollWord_869E80(ParamNode(node, 0x3C), 1, &polled1);
				if (polled1 == 7)
				{
					int polled17 = 0;
					PollWord_869E80(ParamNode(node, 0x3C), 0x17, &polled17);
					int arg = (int)(uintptr_t)node;
					if (Node* const target = (Node*)(uintptr_t)(uint32_t)polled17)
						target->TriggerGlobalScript(0x2F7, &arg);
					if (thread->HasCallStackRef())
					{
						const int r = gate(1);
						if (r == 1)
							return;
						if (r == -1)
						{
							thread->PopFromCallstack();
							return;
						}
					}
				}
			}
			parkSleep2();
			return;

		case 1:
			{
				const int r = gate(1);
				if (r == 1)
					return;
				if (r == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (!thread->HasCallStackRef())
				{
					parkSleep2();
					return;
				}
			}
			parkSleep2();
			return;

		case 2:
		case 3:
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: park handler @0x665960 (thread handler for methods
	//  0x24B/0x267/0x298): state 0 clears the 0x800 user-type bit on
	//  the current node when params+0x2C/+0x30 are clear and the bit
	//  is set, then parks; states 1/2 gate pop(2); any other state
	//  releases. Park epilogue: state = 1, Sleeping set /
	//  SleepRealTime cleared, scene time read, sleep until -1.
	static void Handler_665960(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			if (node && node->m_Parameters &&
			    node->m_Parameters[0x2C / sizeof(uint32_t)] == 0 &&
			    node->m_Parameters[0x30 / sizeof(uint32_t)] == 0)
			{
				const int userType = node->GetUserType();
				if (((userType >> 11) & 1) != 0)
					node->SetUserType(userType - 0x800);
			}
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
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
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: thread handler @0x666130 (methods 0x19F/0x51B/
	//  0x51C; jump table @0x666374, states 0..3, one local): state 0
	//  adjusts by 1 local, journals 0xB/0x2B on the current node,
	//  clears params+0x3C and seeds params+0xCC = 4.712389f.
	//  Common body (also states 2/3 after gate pop(3)): local 0 = 0,
	//  SetPos the node to {pos.x, local + params+0xC0, pos.z, 0},
	//  journal 0x2C, advance params+0xD0 by Scene::TimePassed * pi
	//  (wrapping past params+0xD4 with a second journal 0x2C),
	//  SetRotationY(params+0xD0), then gate pop(1) (state 1 enters
	//  here) and park: state = 2, frame-wait on TotalFrames+1 when
	//  scene-time synced else NewFrameNumber+1.
	static void Handler_666130(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto localF = [&](int index) -> float& {
			return *(float*)&thread->StackSlotAt(localOffset + (unsigned int)index);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			node->_86B4B0(0xB);
			params[0x3C / sizeof(uint32_t)] = 0;
			node->_86B4B0(0x2B);
			*(float*)&params[0xCC / sizeof(uint32_t)] = 4.712389f;
			break;

		case 1:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			thread->GetCurrentStackElement()->m_Current = 2;
			if (thread->IsSceneTimeSynced())
				thread->SetFrameWait(Scene::TotalFrames + 1);
			else
				thread->SetFrameWait(Scene::NewFrameNumber + 1);
			return;

		case 2:
		case 3:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(3);
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		localF(0) = 0.0f;
		{
			Vector4f pos;
			node->GetPos(pos);
			node->SetPos(Vector4f(pos.x, localF(0) + *(const float*)&params[0xC0 / sizeof(uint32_t)],
			                      pos.z, 0.0f));
		}
		node->_86B4B0(0x2C);
		{
			float angle = Scene::TimePassed * 3.1415927f +
			              *(const float*)&params[0xD0 / sizeof(uint32_t)];
			*(float*)&params[0xD0 / sizeof(uint32_t)] = angle;
			if (*(const float*)&params[0xD4 / sizeof(uint32_t)] < angle &&
			    angle != *(const float*)&params[0xD4 / sizeof(uint32_t)])
			{
				node->_86B4B0(0x2C);
				angle -= *(const float*)&params[0xD4 / sizeof(uint32_t)];
				*(float*)&params[0xD0 / sizeof(uint32_t)] = angle;
			}
			node->SetRotationY(angle);
		}

		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
			{
				thread->DecrementStackSize();
				thread->PopFromCallstack();
				return;
			}
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 2;
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: local handler @0x6657B0 (jump table @0x665864,
	//  states 0..4): state 0 fires TriggerGlobalScript(0x4EB) on
	//  params+0x40, gates pop(1); state 1 fires 0x165 on the same
	//  node, gates pop(2); state 2 parks (state = 3,
	//  SetSleepTime(-1)); states 3/4 gate pop(4) then park.
	static void Local_6657B0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;

		auto gate = [&](int words) -> int {
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(words);
			if (r == -1)
				return -1;
			if (r == 1)
				return 1;
			return 0;
		};
		auto parkSleep3 = [&]() {
			thread->GetCurrentStackElement()->m_Current = 3;
			thread->SetSleepTime(-1.0f, false);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			if (Node* const target = ParamNode(node, 0x40))
				target->TriggerGlobalScript(0x4EB, nullptr);
			{
				const int r = gate(1);
				if (r == 1)
					return;
				if (r == -1)
				{
					thread->PopFromCallstack();
					return;
				}
			}
			if (Node* const target = ParamNode(node, 0x40))
				target->TriggerGlobalScript(0x165, nullptr);
			{
				const int r = gate(2);
				if (r == 1)
					return;
				if (r == -1)
				{
					thread->PopFromCallstack();
					return;
				}
			}
			parkSleep3();
			return;

		case 1:
			{
				const int r = gate(1);
				if (r == 1)
					return;
				if (r == -1)
				{
					thread->PopFromCallstack();
					return;
				}
			}
			if (Node* const target = ParamNode(node, 0x40))
				target->TriggerGlobalScript(0x165, nullptr);
			{
				const int r = gate(2);
				if (r == 1)
					return;
				if (r == -1)
				{
					thread->PopFromCallstack();
					return;
				}
			}
			parkSleep3();
			return;

		case 2:
			{
				const int r = gate(2);
				if (r == 1)
					return;
				if (r == -1)
				{
					thread->PopFromCallstack();
					return;
				}
			}
			parkSleep3();
			return;

		case 3:
		case 4:
			{
				const int r = gate(4);
				if (r == 1)
					return;
				if (r == -1)
				{
					thread->PopFromCallstack();
					return;
				}
			}
			parkSleep3();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: local handler @0x665AB0 (jump table @0x665B58,
	//  states 0..3): states 1/2 gate pop(2); when the current node's
	//  LOD fade is 0, install the Local_665AB0 -> Handler_665960
	//  pair in phase -1 against GlobalScriptsArray[319] (gate
	//  pop(3)); then park with state = 1, SetSleepTime(1.0). State 0
	//  parks directly; state 3 gates pop(3) then parks.
	static void Local_665AB0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node)
			return;

		auto gate = [&](int words) -> int {
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(words);
			if (r == -1)
				return -1;
			if (r == 1)
				return 1;
			return 0;
		};
		auto parkSleep1 = [&]() {
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(1.0f, false);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			parkSleep1();
			return;

		case 1:
		case 2:
			{
				const int r = gate(2);
				if (r == 1)
					return;
				if (r == -1)
				{
					thread->PopFromCallstack();
					return;
				}
			}
			if (node->GetLodFade() == 0.0f)
			{
				thread->StoreMethodInformation(&Local_665AB0, -1, &Handler_665960,
				                               node, (Scriptbaked*)GlobalScriptsArray[319]);
				const int r = gate(3);
				if (r == 1)
					return;
				if (r == -1)
				{
					thread->PopFromCallstack();
					return;
				}
			}
			parkSleep1();
			return;

		case 3:
			{
				const int r = gate(3);
				if (r == 1)
					return;
				if (r == -1)
				{
					thread->PopFromCallstack();
					return;
				}
			}
			parkSleep1();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: local handler @0x665B70 (jump table @0x665C64,
	//  states 0..4): state 0 restores the 0x800 user-type bit on the
	//  current node when set, fires TriggerGlobalScript(0x4EB) on
	//  params+0x40, gates pop(1), runs Helper_62E140 on the current
	//  node under Common, gates pop(2), then parks (state = 3,
	//  SetSleepTime(-1)). State 1 enters at the helper; state 2 at
	//  the second gate; states 3/4 release via gate pop(4).
	static void Local_665B70(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;

		auto gate = [&](int words) -> int {
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(words);
			if (r == -1)
				return -1;
			if (r == 1)
				return 1;
			return 0;
		};
		auto parkSleep3 = [&]() {
			thread->GetCurrentStackElement()->m_Current = 3;
			thread->SetSleepTime(-1.0f, false);
		};
		auto runHelper = [&]() {
			int slot = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			{
				const int userType = node->GetUserType();
				if (((userType >> 11) & 1) != 0)
					node->SetUserType(userType - 0x800);
			}
			if (Node* const target = ParamNode(node, 0x40))
				target->TriggerGlobalScript(0x4EB, nullptr);
			{
				const int r = gate(1);
				if (r == 1)
					return;
				if (r == -1)
				{
					thread->PopFromCallstack();
					return;
				}
			}
			runHelper();
			{
				const int r = gate(2);
				if (r == 1)
					return;
				if (r == -1)
				{
					thread->PopFromCallstack();
					return;
				}
			}
			parkSleep3();
			return;

		case 1:
			runHelper();
			{
				const int r = gate(2);
				if (r == 1)
					return;
				if (r == -1)
				{
					thread->PopFromCallstack();
					return;
				}
			}
			parkSleep3();
			return;

		case 2:
			{
				const int r = gate(2);
				if (r == 1)
					return;
				if (r == -1)
				{
					thread->PopFromCallstack();
					return;
				}
			}
			parkSleep3();
			return;

		case 3:
		case 4:
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: local handler @0x667D00 (jump table @0x667F88,
	//  states 0..10): state 0 polls property 0x69F on params+0x3C;
	//  when set, TriggerScript(0x46, 0x57, {0}) on the polled node
	//  (gate pop(1)), then TriggerScript(0x46, 0x57, {1}) (gate
	//  pop(2)); when clear, TriggerGlobalScript(0x2E7, {current
	//  node}) on params+0x3C (gate pop(3), repeated, gate pop(4)).
	//  Then fires 0x13E on params+0x40 (gate pop(5)), runs
	//  Helper_666530 on the current node (gate pop(6)), fires 0x24B
	//  on the params+0x40 node's property 0x372 node (gate pop(7)),
	//  runs Helper_62E1B0 on {current node, 4} under Common (gate
	//  pop(8)) and parks (state = 9, SetSleepTime(-1)); states 9/10
	//  release via gate pop(10).
	static void Local_667D00(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		auto gate = [&](int words) -> int {
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(words);
			if (r == -1)
				return -1;
			if (r == 1)
				return 1;
			return 0;
		};
		auto releaseGate = [&](int words) -> bool {
			//  True when the caller should return (released or resumed).
			const int r = gate(words);
			if (r == 1)
				return true;
			if (r == -1)
			{
				thread->PopFromCallstack();
				return true;
			}
			return false;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			if (params[0x3C / sizeof(uint32_t)] != 0)
			{
				uint32_t polled = 0;
				GetProp_86A6A0(ParamNode(node, 0x3C), 0x69F, &polled);
				if (polled != 0)
				{
					GetProp_86A6A0(ParamNode(node, 0x3C), 0x69F, &polled);
					int buf = 0;
					if (Node* const target = (Node*)(uintptr_t)polled)
						target->TriggerScript(0x46, 0x57, (const uint8_t*)&buf);
					if (releaseGate(1))
						return;
					polled = 0;
					GetProp_86A6A0(ParamNode(node, 0x3C), 0x69F, &polled);
					buf = 1;
					if (Node* const target = (Node*)(uintptr_t)polled)
						target->TriggerScript(0x46, 0x57, (const uint8_t*)&buf);
					if (releaseGate(2))
						return;
				}
				goto fire2E7;
			}
			goto fire13E;

		case 1:
			if (releaseGate(1))
				return;
			{
				uint32_t polled = 0;
				GetProp_86A6A0(ParamNode(node, 0x3C), 0x69F, &polled);
				int buf = 1;
				if (Node* const target = (Node*)(uintptr_t)polled)
					target->TriggerScript(0x46, 0x57, (const uint8_t*)&buf);
			}
			if (releaseGate(2))
				return;
			goto fire2E7;

		case 2:
			if (releaseGate(2))
				return;
			goto fire2E7;

		case 3:
			if (releaseGate(3))
				return;
			goto fire2E7Second;

		case 4:
			if (releaseGate(4))
				return;
			goto fire13E;

		case 5:
			if (releaseGate(5))
				return;
			goto runHelper666530;

		case 6:
			if (releaseGate(6))
				return;
			goto fire24B;

		case 7:
			if (releaseGate(7))
				return;
			goto runHelper62E1B0;

		case 8:
			if (releaseGate(8))
				return;
			goto parkSleep;

		case 9:
		case 10:
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}

	fire2E7:
		{
			int arg = (int)(uintptr_t)node;
			if (Node* const target = ParamNode(node, 0x3C))
				target->TriggerGlobalScript(0x2E7, &arg);
		}
		if (releaseGate(3))
			return;
	fire2E7Second:
		{
			int arg = (int)(uintptr_t)node;
			if (Node* const target = ParamNode(node, 0x3C))
				target->TriggerGlobalScript(0x2E7, &arg);
		}
		if (releaseGate(4))
			return;
	fire13E:
		if (Node* const target = ParamNode(node, 0x40))
			target->TriggerGlobalScript(0x13E, nullptr);
		if (releaseGate(5))
			return;
	runHelper666530:
		ScriptThread::CurrentScriptNode = node;
		Helper_666530(thread, nullptr);
		if (releaseGate(6))
			return;
	fire24B:
		{
			uint32_t out = 0;
			GetProp_86A6A0(ParamNode(node, 0x40), 0x372, &out);
			if (Node* const target = (Node*)(uintptr_t)out)
				target->TriggerGlobalScript(0x24B, nullptr);
		}
		if (releaseGate(7))
			return;
	runHelper62E1B0:
		{
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 4};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair);
		}
		if (releaseGate(8))
			return;
	parkSleep:
		thread->GetCurrentStackElement()->m_Current = 9;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: paired state for method 0x13A (@0x666110): run
	//  Helper_665F60(thread, &out) with a stack temp (discarded);
	//  Decrease tail.
	static void State_666110(ScriptThread* thread, void*)
	{
		uint32_t out = 0;
		Helper_665F60(thread, &out);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x667C90): when
	//  params+0x2C/+0x30 are clear, run Helper_6668B0(thread, &tmp)
	//  and install the Handler_665630 -> Handler_666130 pair in
	//  phase 0 against GlobalScriptsArray[319]; Decrease tail.
	static void State_667C90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x2C / sizeof(uint32_t)] == 0 &&
		    node->m_Parameters[0x30 / sizeof(uint32_t)] == 0)
		{
			uint32_t out = 0;
			Helper_6668B0(thread, &out);
			thread->StoreMethodInformation(&Handler_665630, 0, &Handler_666130,
			                               node, (Scriptbaked*)GlobalScriptsArray[319]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x6656A0): clear the
	//  params+0x3C node pair when its node is tagged for unload
	//  (CurrentScriptNode = CommonScriptNode, @0x629490), journal
	//  0xB and store the cleared word back; Decrease tail.
	static void State_6656A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		uint32_t pair[2] = {0, params[0x3C / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(0xB);
		params[0x3C / sizeof(uint32_t)] = pair[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x667CE0): run
	//  Helper_667C10(thread, 0); Decrease tail.
	static void State_667CE0(ScriptThread* thread, void*)
	{
		Helper_667C10(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x665EC0): run
	//  Helper_665C80(thread, 0); Decrease tail.
	static void State_665EC0(ScriptThread* thread, void*)
	{
		Helper_665C80(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x665CF0): when
	//  params+0x2C is set, install the Handler_665630 ->
	//  Local_6657B0 pair in phase 0 against GlobalScriptsArray[319];
	//  Decrease tail.
	static void State_665CF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && node->m_Parameters[0x2C / sizeof(uint32_t)] != 0)
			thread->StoreMethodInformation(&Handler_665630, 0, &Local_6657B0,
			                               node, (Scriptbaked*)GlobalScriptsArray[319]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x165 (@0x665700): fire
	//  TriggerGlobalScript(0x165, null) on the params+0x40 node;
	//  Decrease tail.
	static void State_665700(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target = ParamNode(node, 0x40))
			target->TriggerGlobalScript(0x165, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19F (@0x6664A0, handler
	//  Handler_666130): journal 0xB, params+0x3C = args[0], install
	//  the Handler_666130 -> Handler_665880 pair in phase -1
	//  against GlobalScriptsArray[319]; Decrease tail.
	static void State_6664A0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xB);
		if (node && node->m_Parameters && args)
			node->m_Parameters[0x3C / sizeof(uint32_t)] = *(const uint32_t*)args;
		thread->StoreMethodInformation(&Handler_666130, -1, &Handler_665880,
		                               node, (Scriptbaked*)GlobalScriptsArray[319]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19F (@0x6664F0, handler
	//  Handler_665880): when args[1] == 0, install the
	//  Handler_665880 -> Handler_666130 pair in phase -1 against
	//  GlobalScriptsArray[319]; Decrease tail.
	static void State_6664F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (args && ((const uint32_t*)args)[1] == 0)
			thread->StoreMethodInformation(&Handler_665880, -1, &Handler_666130,
			                               node, (Scriptbaked*)GlobalScriptsArray[319]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x24B (@0x667FC0): fire
	//  TriggerGlobalScript(0x4EB, null) on the params+0x40 node;
	//  when no saved ref, install the Handler_665960 ->
	//  Local_667D00 pair in phase -1 against GlobalScriptsArray[319];
	//  Decrease tail.
	static void State_667FC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target = ParamNode(node, 0x40))
			target->TriggerGlobalScript(0x4EB, nullptr);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_665960, -1, &Local_667D00,
			                               node, (Scriptbaked*)GlobalScriptsArray[319]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x267 (@0x665A90): fire
	//  TriggerGlobalScript(0x4EB, null) on the params+0x40 node;
	//  Decrease tail.
	static void State_665A90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target = ParamNode(node, 0x40))
			target->TriggerGlobalScript(0x4EB, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x298 (@0x665A20): fire
	//  TriggerGlobalScript(0x4F3, null) on the params+0x40 node;
	//  when no saved ref and params+0x3C is set, read its property
	//  0x7AD; when set, read it again and fire 0x518 on the result
	//  node; Decrease tail.
	static void State_665A20(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (Node* const target = ParamNode(node, 0x40))
			target->TriggerGlobalScript(0x4F3, nullptr);

		if (!thread->HasCallStackRef() && node->m_Parameters[0x3C / sizeof(uint32_t)] != 0)
		{
			uint32_t prop = 0;
			GetProp_86A6A0(ParamNode(node, 0x3C), 0x7AD, &prop);
			if (prop != 0)
			{
				GetProp_86A6A0(ParamNode(node, 0x3C), 0x7AD, &prop);
				if (Node* const target = (Node*)(uintptr_t)prop)
					target->TriggerGlobalScript(0x518, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2E3 (@0x665E50): when
	//  params+0x2C is set and params+0x30 clear, fire 0x2E3 on the
	//  params+0x40 node's property 0x372 node and, when no saved
	//  ref, install the Handler_665630 -> Local_6657B0 pair in
	//  phase 0 against GlobalScriptsArray[319]; Decrease tail.
	static void State_665E50(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x2C / sizeof(uint32_t)] != 0 &&
		    node->m_Parameters[0x30 / sizeof(uint32_t)] == 0)
		{
			uint32_t prop = 0;
			GetProp_86A6A0(ParamNode(node, 0x40), 0x372, &prop);
			if (Node* const target = (Node*)(uintptr_t)prop)
				target->TriggerGlobalScript(0x2E3, nullptr);
			if (!thread->HasCallStackRef())
				thread->StoreMethodInformation(&Handler_665630, 0, &Local_6657B0,
				                               node, (Scriptbaked*)GlobalScriptsArray[319]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2FC (@0x665D60): when
	//  params+0x2C is set and params+0x30 clear, fire 0x2FC with
	//  {args[0]} on the params+0x40 node's property 0x372 node and,
	//  when no saved ref, install the Handler_665630 ->
	//  Handler_665960 pair in phase 0 against
	//  GlobalScriptsArray[319]; Decrease tail.
	static void State_665D60(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x2C / sizeof(uint32_t)] != 0 &&
		    node->m_Parameters[0x30 / sizeof(uint32_t)] == 0)
		{
			uint32_t prop = 0;
			GetProp_86A6A0(ParamNode(node, 0x40), 0x372, &prop);
			int buf[1] = {args ? (int)*(const uint32_t*)args : 0};
			if (Node* const target = (Node*)(uintptr_t)prop)
				target->TriggerGlobalScript(0x2FC, buf);
			if (!thread->HasCallStackRef())
				thread->StoreMethodInformation(&Handler_665630, 0, &Handler_665960,
				                               node, (Scriptbaked*)GlobalScriptsArray[319]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2FC (@0x665EE0, handler
	//  Handler_665880): journal 0xB, params+0x3C = args[0], install
	//  the Handler_665880 -> Handler_665960 pair in phase -1
	//  against GlobalScriptsArray[319]; Decrease tail.
	static void State_665EE0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xB);
		if (node && node->m_Parameters && args)
			node->m_Parameters[0x3C / sizeof(uint32_t)] = *(const uint32_t*)args;
		thread->StoreMethodInformation(&Handler_665880, -1, &Handler_665960,
		                               node, (Scriptbaked*)GlobalScriptsArray[319]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2FD (@0x665DE0): when
	//  params+0x2C is set and params+0x30 clear, fire 0x2FD on the
	//  params+0x40 node's property 0x372 node and, when no saved
	//  ref, install the Handler_665630 -> Local_6657B0 pair in
	//  phase 0 against GlobalScriptsArray[319]; Decrease tail.
	static void State_665DE0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x2C / sizeof(uint32_t)] != 0 &&
		    node->m_Parameters[0x30 / sizeof(uint32_t)] == 0)
		{
			uint32_t prop = 0;
			GetProp_86A6A0(ParamNode(node, 0x40), 0x372, &prop);
			if (Node* const target = (Node*)(uintptr_t)prop)
				target->TriggerGlobalScript(0x2FD, nullptr);
			if (!thread->HasCallStackRef())
				thread->StoreMethodInformation(&Handler_665630, 0, &Local_6657B0,
				                               node, (Scriptbaked*)GlobalScriptsArray[319]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2FD (@0x665F30, handler
	//  Handler_665880): install the Handler_665880 ->
	//  Local_665B70 pair in phase -1 against GlobalScriptsArray[319];
	//  Decrease tail.
	static void State_665F30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_665880, -1, &Local_665B70,
		                               node, (Scriptbaked*)GlobalScriptsArray[319]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x519 (@0x665D30): install
	//  the Handler_665630 -> Handler_665960 pair in phase 0 against
	//  GlobalScriptsArray[319]; Decrease tail.
	static void State_665D30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_665630, 0, &Handler_665960,
		                               node, (Scriptbaked*)GlobalScriptsArray[319]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x51A (@0x665720): store
	//  args[0] = 1 when params+0x14 is 0xB/0xC/0xD/0x12/0x13, else 0;
	//  Decrease tail.
	static void State_665720(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t mode = node ? ParamWord(node, 0x14) : 0;
		if (args)
			*(int*)args = (mode == 0xB || mode == 0xC || mode == 0xD || mode == 0x12 || mode == 0x13) ? 1 : 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x51B (@0x666390): copy the
	//  current node's world position into params+0xDC..0xE4
	//  (journal 0x2F); when no saved ref, copy its world orientation
	//  into params+0xE8..0xF4 (journal 0x30); Decrease tail.
	static void State_666390(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		Vector4f worldPos;
		node->GetWorldPos(worldPos);
		node->_86B4B0(0x2F);
		params[0xDC / sizeof(uint32_t)] = *(const uint32_t*)&worldPos.x;
		params[0xE0 / sizeof(uint32_t)] = *(const uint32_t*)&worldPos.y;
		params[0xE4 / sizeof(uint32_t)] = *(const uint32_t*)&worldPos.z;

		if (!thread->HasCallStackRef())
		{
			Orientation worldOrient;
			node->GetWorldOrient((int*)&worldOrient);
			node->_86B4B0(0x30);
			params[0xE8 / sizeof(uint32_t)] = ((const uint32_t*)&worldOrient)[0];
			params[0xEC / sizeof(uint32_t)] = ((const uint32_t*)&worldOrient)[1];
			params[0xF0 / sizeof(uint32_t)] = ((const uint32_t*)&worldOrient)[2];
			params[0xF4 / sizeof(uint32_t)] = ((const uint32_t*)&worldOrient)[3];
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x51C (@0x666420): apply
	//  params+0xDC..0xE4 as the current node's world position; when
	//  no saved ref, apply params+0xE8..0xF4 as its world
	//  orientation; Decrease tail.
	static void State_666420(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		int posBuf[3] = {(int)params[0xDC / sizeof(uint32_t)],
		                 (int)params[0xE0 / sizeof(uint32_t)],
		                 (int)params[0xE4 / sizeof(uint32_t)]};
		node->SetWorldPos(posBuf);

		if (!thread->HasCallStackRef())
		{
			Orientation orient;
			((uint32_t*)&orient)[0] = params[0xE8 / sizeof(uint32_t)];
			((uint32_t*)&orient)[1] = params[0xEC / sizeof(uint32_t)];
			((uint32_t*)&orient)[2] = params[0xF0 / sizeof(uint32_t)];
			((uint32_t*)&orient)[3] = params[0xF4 / sizeof(uint32_t)];
			node->SetWorldOrient(orient);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("default_weapon", "Model", false, true);
		inst->AddMember(0x373, nullptr, 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0xa78, nullptr, 0);
		inst->AddMember(0x1f0, nullptr, 0);
		inst->AddMember(0x10f2, nullptr, 0);
		inst->AddMember(0x1232, nullptr, 0);
		inst->AddMember(0x1233, nullptr, 0);
		inst->AddMember(0x11c0, (char*)"false", 0);
		inst->AddMember(0x1159, (char*)"false", 0);
		inst->AddMember(0x11c7, nullptr, 0);
		inst->AddMember(0x1234, nullptr, 0);
		inst->AddMember(0x6bb, nullptr, 0);
		inst->AddMember(0x6c0, nullptr, 0);
		inst->AddMember(0xa67, nullptr, 0);
		inst->AddMember(0xaf2, nullptr, 0);
		inst->AddMember(0x1235, nullptr, 0);
		inst->AddMember(0xd5a, nullptr, 0);
		inst->AddMember(0x10fa, nullptr, 0);
		inst->AddMember(0xd5b, nullptr, 0);
		inst->AddMember(0xa77, nullptr, 0);
		inst->AddMember(0xa76, nullptr, 0);
		inst->AddMember(0x1236, nullptr, 0);
		inst->AddMember(0x1d9, nullptr, 0);
		inst->AddMember(0x1237, nullptr, 0);
		inst->AddMember(0x1238, nullptr, 0);
		inst->AddMember(0x1239, nullptr, 0);
		inst->AddMember(0x123a, nullptr, 0);
		inst->AddMember(0xf5d, nullptr, 0);
		inst->AddMember(0xc7c, nullptr, 0);
		inst->AddMember(0xa2c, nullptr, 0);
		inst->AddMember(0x1152, nullptr, 0);
		inst->AddMember(0x111f, nullptr, 0);
		inst->AddMember(0x1153, nullptr, 0);
		inst->AddMember(0x123b, nullptr, 0);
		inst->AddMember(0x123c, nullptr, 0);
		inst->AddMember(0x123d, nullptr, 0);
		inst->AddMember(0x123e, nullptr, 0);
		inst->AddMember(0x1156, nullptr, 0);
		inst->AddMember(0x115a, nullptr, 0);
		inst->AddMember(0x123f, nullptr, 0);
		inst->AddMember(0x11bc, nullptr, 0);
		inst->AddMember(0xa5c, nullptr, 0);
		inst->AddMember(0xa5d, nullptr, 0);
		inst->AddMember(0x10e, nullptr, 0);
		inst->AddMember(0xa5e, nullptr, 0);
		inst->AddMember(0xa5f, nullptr, 0);
		inst->AddMember(0x9d5, nullptr, 0);
		inst->AddMember(0x1240, nullptr, 0);
		inst->AddMember(0x1241, nullptr, 0);
		inst->AddMember(0x1242, nullptr, 0);
		inst->AddMember(0x1243, nullptr, 0);
		inst->AddMember(0x1244, nullptr, 0);
		inst->AddMember(0x1245, nullptr, 0);
		inst->AddMember(0x1246, nullptr, 0);
		inst->AddMember(0x291, nullptr, 0);
		inst->SetField60(&Handler_665630);
		inst->AddMethod(0x13a, &Handler_665630, &State_666110);
		inst->AddMethod(0x13b, &Handler_665630, &State_667C90);
		inst->AddMethod(0x13c, &Handler_665630, &State_6656A0);
		inst->AddMethod(0x13e, &Handler_665630, &State_667CE0);
		inst->AddMethod(0x144, &Handler_665630, &State_665EC0);
		inst->AddMethod(0x161, &Handler_665630, &State_665CF0);
		inst->AddMethod(0x165, &Handler_665630, &State_665700);
		inst->AddMethod(0x19f, &Handler_666130, &State_6664A0);
		inst->AddMethod(0x19f, &Handler_665880, &State_6664F0);
		inst->AddMethod(0x24b, &Handler_665960, &State_667FC0);
		inst->AddMethod(0x267, &Handler_665960, &State_665A90);
		inst->AddMethod(0x298, &Handler_665960, &State_665A20);
		inst->AddMethod(0x2e3, &Handler_665630, &State_665E50);
		inst->AddMethod(0x2fc, &Handler_665630, &State_665D60);
		inst->AddMethod(0x2fc, &Handler_665880, &State_665EE0);
		inst->AddMethod(0x2fd, &Handler_665630, &State_665DE0);
		inst->AddMethod(0x2fd, &Handler_665880, &State_665F30);
		inst->AddMethod(0x519, &Handler_665630, &State_665D30);
		inst->AddMethod(0x51a, &Handler_665630, &State_665720);
		inst->AddMethod(0x51b, &Handler_666130, &State_666390);
		inst->AddMethod(0x51c, &Handler_666130, &State_666420);
		inst->AddLocal(&Handler_665630, nullptr);
		inst->AddLocal(&Local_6657B0, nullptr);
		inst->AddLocal(&Local_667D00, nullptr);
		inst->AddLocal(&Handler_666130, tNUMBER);
		inst->AddLocal(&Handler_665880, nullptr);
		inst->AddLocal(&Handler_665960, nullptr);
		inst->AddLocal(&Local_665AB0, nullptr);
		inst->AddLocal(&Local_665B70, nullptr);
		inst->CalculateSize();
		return inst;
	};
};

default_weapon::Create();
