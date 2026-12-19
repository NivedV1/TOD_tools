class character_placeholder : public Scriptbaked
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
		//  Registry check (pointer comparisons only): stale script-held node
		//  pointers are freed memory whose m_Parameters can alias other
		//  allocations (observed heap-use-after-free under ASan).
		if (!Node::IsLiveRegisteredNode(node) || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / 4];
	}
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (Node::IsLiveRegisteredNode(node) && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}
	static float ParamFloat(Node* node, int byteOffset)
	{
		const uint32_t bits = ParamWord(node, byteOffset);
		float value;
		std::memcpy(&value, &bits, sizeof(value));
		return value;
	}
	static void SetParamFloat(Node* node, int byteOffset, const float value)
	{
		uint32_t bits;
		std::memcpy(&bits, &value, sizeof(bits));
		SetParamWord(node, byteOffset, bits);
	}
	static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}
	static void PollWord_86A6A0(Node* node, int propertyId, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}
	static void PollFloat_86A6A0(Node* node, int propertyId, float& out)
	{
		out = 0.0f;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}
	static int ListElemSize65()
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		return listType ? *(const int*)((const char*)listType + 0x24) : 0;
	}
	static const std::vector<char>* RawList65(const uint32_t listWord)
	{
		if (!listWord || listWord < 0x1000000)
			return nullptr;
		return (const std::vector<char>*)(uintptr_t)listWord;
	}
	static uint32_t ListElemWord(const uint32_t listWord, const int index)
	{
		const std::vector<char>* const list = RawList65(listWord);
		const int elemSize = ListElemSize65();
		if (!list || elemSize <= 0 || index < 0)
			return 0;
		const size_t stride = (size_t)elemSize * 4;
		if (((size_t)index + 1) * stride > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * stride);
	}
	static int ListCountWord(const uint32_t listWord)
	{
		const std::vector<char>* const list = RawList65(listWord);
		const int elemSize = ListElemSize65();
		if (!list || elemSize <= 0)
			return 0;
		return (int)(list->size() / ((size_t)elemSize * 4));
	}
	static Node* ListElemNode(const uint32_t listWord, const int index)
	{
		return (Node*)(uintptr_t)ListElemWord(listWord, index);
	}

	//  Purpose: raw CharacterPlaceHolder flag-word access
	//  (node words at +0x50/+0x58/+0x64/+0x6C/+0x7C/+0x84/
	//  +0x94/+0x98 are the entity's authored flag unions;
	//  the native helpers below read/write them by offset).
	static uint32_t& NodeWord(Node* node, const int byteOffset)
	{
		return *reinterpret_cast<uint32_t*>((char*)node + byteOffset);
	}
	static uint32_t NodeWordVal(Node* node, const int byteOffset)
	{
		return node ? NodeWord(node, byteOffset) : 0;
	}
	static float& NodeFloat(Node* node, const int byteOffset)
	{
		return *reinterpret_cast<float*>((char*)node + byteOffset);
	}
	//  Purpose: property-backed bitfield sync (@0x86A3C0
	//  StoreProperty): snapshot the masked field into a
	//  temp, StoreProperty(propId, &temp, type) on this
	//  node, then write the caller's value back into the
	//  masked bits (the native write-back reads the stack
	//  argument slot). Shared shape of the 0x5A19xx-0x5A21xx
	//  setters below.
	static void BitfieldSync(Node* node, const int wordOffset, const uint32_t mask, const int shift,
	                       const uint32_t propertyId, DataType* type, const int value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, wordOffset);
		int temp = (int)((word & mask) >> shift);
		node->StoreProperty((int)propertyId, &temp, type);
		word = (word & ~mask) | (((uint32_t)value << shift) & mask);
	}

	//  Purpose: CharacterPlaceHolder flag setters/getters on
	//  the node words (@0x5A1870-0x5A2350 family; thiscall on
	//  the placeholder node): direct bit writes, StoreProperty
	//  bitfield syncs (props 0xA-0x1D) and float property
	//  setters (props 0xF/0x10/0x1F into +0x5C/+0x60/+0x90).
	static void Helper_5A1870(Node* node)
	{
		Node* const sub = node ? (Node*)(uintptr_t)NodeWordVal(node, 0x30) : nullptr;
		(void)sub;
	}
	static bool NodeByte7F(Node* node)
	{
		Node* const sub = node ? ParamNode(node, 0x30) : nullptr;
		if (!sub)
			return false;
		return (*(const uint8_t*)((const char*)sub + 0x3d) >> 7) & 1;
	}
	static void SetNodeByte7F(Node* node, const bool value)
	{
		Node* const sub = node ? ParamNode(node, 0x30) : nullptr;
		if (!sub)
			return;
		uint8_t& byteRef = *reinterpret_cast<uint8_t*>((char*)sub + 0x3d);
		byteRef = (uint8_t)((byteRef & 0x7f) | (value ? 0x80 : 0));
	}
	static void Helper_5A1970(Node* node, const int value)
	{
		//  Native write-back loads the argument's second
		//  byte (%ah trick), so bit 8 ends up (value>>8)&1.
		BitfieldSync(node, 0x50, 0x100, 8, 0xb, tTRUTH, (value >> 8) & 1);
	}
	static void Helper_5A19C0(Node* node, const bool value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x50);
		if (value)
			word |= 0x200u;
		else
			word &= ~0x200u;
	}
	static void Helper_5A19F0(Node* node, const int value)
	{
		BitfieldSync(node, 0x58, 0x7, 0, 0xd, tINTEGER, value);
	}
	static void Helper_5A1A40(Node* node, const int value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x58);
		word = (word & ~0xf8u) | (((uint32_t)value << 3) & 0xf8u);
	}
	static void Helper_5A1A70(Node* node, const int value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x58);
		word = (word & ~0x1f00u) | (((uint32_t)value << 8) & 0x1f00u);
	}
	static void Helper_5A1A90(Node* node, const float value)
	{
		if (!node)
			return;
		float& field = NodeFloat(node, 0x5c);
		node->StoreProperty(0xf, &field, tNUMBER);
		field = value;
	}
	static void Helper_5A1AB0(Node* node, const float value)
	{
		if (!node)
			return;
		float& field = NodeFloat(node, 0x60);
		node->StoreProperty(0x10, &field, tNUMBER);
		field = value;
	}
	static void Helper_5A1AE0(Node* node, const int value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x64);
		word = (word & ~0xdu) | (((uint32_t)value * 2u) & 0xeu);
	}
	static void Helper_5A1B30(Node* node, const int value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x6c);
		word = (word & ~0x7cu) | (((uint32_t)value << 2) & 0x7cu);
	}
	static void Helper_5A1B50(Node* node, const int value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x6c);
		word = (word & ~0x180u) | (((uint32_t)value << 7) & 0x180u);
	}
	static void Helper_5A1B80(Node* node, const int value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x7c);
		word = (word & ~0x1u) | ((uint32_t)value & 0x1u);
	}
	static void Helper_5A1BA0(Node* node, const int value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x7c);
		word = (word & ~0x6u) | (((uint32_t)value * 2u) & 0x6u);
	}
	static void Helper_5A1BC0(Node* node, const bool value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x7c);
		if (value)
			word |= 0x8u;
		else
			word &= ~0x8u;
	}
	static void Helper_5A1BE0(Node* node, const bool value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x7c);
		if (value)
			word |= 0x10u;
		else
			word &= ~0x10u;
	}
	static void Helper_5A1C00(Node* node, const bool value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x7c);
		if (value)
			word |= 0x20u;
		else
			word &= ~0x20u;
	}
	static void Helper_5A1C20(Node* node, const int value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x7c);
		word = (word & ~0xc0u) | (((uint32_t)value << 6) & 0xc0u);
	}
	static void Helper_5A1C40(Node* node, const int value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x7c);
		word = (word & ~0x300u) | (((uint32_t)value << 8) & 0x300u);
	}
	static void Helper_5A1C60(Node* node, const bool value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x7c);
		if (value)
			word |= 0x400u;
		else
			word &= ~0x400u;
	}
	static void Helper_5A1CA0(Node* node, const bool value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x7c);
		if (value)
			word |= 0x40000u;
		else
			word &= ~0x40000u;
	}
	static void Helper_5A1CD0(Node* node, const int value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x84);
		word = (word & ~0x1fu) | ((uint32_t)value & 0x1fu);
	}
	static void Helper_5A1D00(Node* node, const int value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x84);
		word = (word & ~0x1e0u) | (((uint32_t)value << 5) & 0x1e0u);
	}
	static void Helper_5A1D20(Node* node, const int value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x84);
		word = (word & ~0x600u) | (((uint32_t)value << 9) & 0x600u);
	}
	static void Helper_5A1D50(Node* node, const float value)
	{
		if (!node)
			return;
		float& field = NodeFloat(node, 0x90);
		node->StoreProperty(0x1f, &field, tNUMBER);
		field = value;
	}
	static void Helper_5A18E0(Node* node, const int value)
	{
		BitfieldSync(node, 0x50, 0x30, 4, 0xa, tINTEGER, value);
	}
	static void Helper_5A1920(Node* node, const int value)
	{
		BitfieldSync(node, 0x50, 0xc0, 6, 0xe, tINTEGER, value);
	}
	static void Helper_5A1DA0(Node* node, const int value)
	{
		BitfieldSync(node, 0x94, 0x3f0000, 16, 0x11, tINTEGER, value);
	}
	static void Helper_5A1E00(Node* node, const int value)
	{
		BitfieldSync(node, 0x94, 0x400000, 22, 0x12, tTRUTH, value);
	}
	static void Helper_5A1E60(Node* node, const int value)
	{
		BitfieldSync(node, 0x94, 0x7f000000, 24, 0x14, tINTEGER, value);
	}
	static void Helper_5A1EC0(Node* node, const int value)
	{
		BitfieldSync(node, 0x98, 0xf, 0, 0x15, tINTEGER, value);
	}
	static void Helper_5A1F10(Node* node, const int value)
	{
		BitfieldSync(node, 0x98, 0x10, 4, 0x16, tTRUTH, value);
	}
	static void Helper_5A1F60(Node* node, const int value)
	{
		BitfieldSync(node, 0x98, 0x7e0, 5, 0x18, tINTEGER, value);
	}
	static void Helper_5A1FC0(Node* node, const int value)
	{
		BitfieldSync(node, 0x98, 0x1f800, 11, 0x17, tINTEGER, value);
	}
	static void Helper_5A2020(Node* node, const int value)
	{
		BitfieldSync(node, 0x98, 0x800000, 23, 0x19, tTRUTH, value);
	}
	static void Helper_5A2080(Node* node, const int value)
	{
		BitfieldSync(node, 0x98, 0x1000000, 24, 0x1a, tTRUTH, value);
	}
	static void Helper_5A20E0(Node* node, const int value)
	{
		BitfieldSync(node, 0x98, 0x2000000, 25, 0x1b, tTRUTH, value);
	}
	static void Helper_5A2140(Node* node, const int value)
	{
		BitfieldSync(node, 0x98, 0x3c000000, 26, 0x1c, tINTEGER, value);
	}
	static void Helper_5A21A0(Node* node, const int value)
	{
		BitfieldSync(node, 0x9c, 0x7, 0, 0x1d, tINTEGER, value);
	}

	//  Purpose: native @0x62E110 flag helper (animation copy):
	//  clear the target node's Disable bit via
	//  SetFlags(flags & 0xFFE) unless Common params[0x88] set.
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || ParamWord(CommonScriptNode, 0x88) != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target || !IsRegisteredNode(target))
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}
	//  Purpose: native @0x62E140 helper (animation copy):
	//  set the target node's Disable bit via
	//  SetFlags((flags & 0xFFE) | 1) unless target is this
	//  node's params[0x84], params[0x88] is set, or null.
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
	//  Purpose: pair-flag helper @0x62E180 (deathpose copy):
	//  SetFlags((flags & 0xFFF) | pair[1]) on pair[0]'s node.
	static void Helper_62E180(uint32_t pair[2])
	{
		Node* target = (Node*)(uintptr_t)pair[0];
		if (target)
			target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}
	//  Purpose: WeaponPlaceHolder subtype setters
	//  (@0x8CD240 SetWeaponSubType bits 3-7 and @0x5A2200
	//  SetMeleeWeaponSubType bits 8-10 of the word at
	//  +0x114; WeaponPlaceHolder.h layout).
	static void SetWeaponSubType(Node* node, const int value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x114);
		word = (word & ~0xf8u) | (((uint32_t)value << 3) & 0xf8u);
	}
	static void SetMeleeWeaponSubType(Node* node, const int value)
	{
		if (!node)
			return;
		uint32_t& word = NodeWord(node, 0x114);
		word = (word & ~0x700u) | (((uint32_t)value << 8) & 0x700u);
	}
	//  Purpose: CharacterPlaceHolder::SetUsingSecretFaction
	//  (@0x51D250): StoreProperty(19, &current, tTRUTH) then
	//  set bit 23 (UsingSecretFaction) of the +0x94 word.
	static void SetUsingSecretFaction(Node* node, const bool use)
	{
		if (!node)
			return;
		bool current = ((NodeWordVal(node, 0x94) >> 23) & 1) != 0;
		node->StoreProperty(19, &current, tTRUTH);
		uint32_t& word = NodeWord(node, 0x94);
		if (use)
			word |= 0x800000u;
		else
			word &= ~0x800000u;
	}

	//  Purpose: mode index getter @0x5A2350 (cdecl (thread,
	//  &out)): Helper_5A19F0(2); word+0x50 bit9 set ->
	//  Helper_5A19F0(3); else byte+0x96 & 0x3F == 6 ->
	//  Helper_5A19F0(params[0x5C] != 0 ? 2 : 1); *out =
	//  word+0x58 & 7.
	static void Helper_5A2350(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		Helper_5A19F0(node, 2);
		if (((NodeWordVal(node, 0x50) >> 9) & 1) != 0)
			Helper_5A19F0(node, 3);
		else if ((*(const uint8_t*)((const char*)node + 0x96) & 0x3f) == 6)
			Helper_5A19F0(node, ParamWord(node, 0x5c) != 0 ? 2 : 1);
		if (out)
			*out = (int)(NodeWordVal(node, 0x58) & 7);
	}

	//  Purpose: speed-table lookup @0x5A23B0 (cdecl (thread,
	//  &out)): index = node word+0x84 & 0x1F (HealthModify);
	//  *out = table[index] (0x0F=[0x9B38F4] 0.1, 0x10s...),
	//  0.0f for unlisted indices. Table floats are the
	//  [0x9Bxxxx] constants decoded at each case.
	static void Helper_5A23B0(ScriptThread*, float* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		float value = 0.0f;
		switch (node ? (NodeWordVal(node, 0x84) & 0x1f) : 0)
		{
		case 0: value = 0.1f; break;
		case 1: value = 1.0f; break;
		case 2: value = 0.5f; break;
		case 3: value = 0.75f; break;
		case 4: value = 0.9f; break;
		case 5: value = 0.25f; break;
		case 6: value = 1.1f; break;
		case 7: value = 1.25f; break;
		case 8: value = 1.5f; break;
		case 9: value = 1.75f; break;
		case 0xa: value = 2.0f; break;
		case 0xb: value = 2.5f; break;
		case 0xc: value = 3.0f; break;
		case 0xd: value = 4.0f; break;
		case 0xe: value = 6.0f; break;
		case 0xf: value = 8.5f; break;
		case 0x10: value = 11.0f; break;
		case 0x11: value = 0.05f; break;
		case 0x12: value = 0.01f; break;
		case 0x13: value = 16.0f; break;
		case 0x14: value = 21.0f; break;
		case 0x15: value = 31.0f; break;
		case 0x16: value = 51.0f; break;
		default: value = 0.0f; break;
		}
		if (out)
			*out = value;
	}
	//  Purpose: speed-table lookup @0x5A2630 (cdecl (thread,
	//  &out)): index = (word+0x84 >> 5) & 0xF (DamageModify);
	//  same constant pool subset as Helper_5A23B0.
	static void Helper_5A2630(ScriptThread*, float* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		float value = 0.0f;
		switch (node ? ((NodeWordVal(node, 0x84) >> 5) & 0xf) : 0)
		{
		case 0: value = 0.1f; break;
		case 1: value = 1.0f; break;
		case 2: value = 1.5f; break;
		case 3: value = 0.25f; break;
		case 4: value = 0.5f; break;
		case 5: value = 0.75f; break;
		case 6: value = 0.9f; break;
		case 7: value = 1.1f; break;
		case 8: value = 1.25f; break;
		case 9: value = 1.75f; break;
		case 0xa: value = 2.0f; break;
		case 0xb: value = 3.0f; break;
		case 0xc: value = 6.0f; break;
		case 0xd: value = 11.0f; break;
		case 0xe: value = 0.01f; break;
		case 0xf: value = 0.05f; break;
		default: value = 0.0f; break;
		}
		if (out)
			*out = value;
	}

	//  Purpose: mode index setter cascade @0x5A2800 (cdecl
	//  (thread, 0)): reads byte+0x96 & 0x3F (word+0x94
	//  FactionID-adjacent byte) and routes through
	//  Helper_5A1E60 (SecretFaction sync, prop 0x14) with a
	//  per-mode constant, with a nested switch on word+0x98
	//  bits 11-15 for mode 6 (including a Rand_number < 0.025
	//  ([0x9BF7F8]) pick of 9/3 for sub-mode 0x17).
	static void Helper_5A2800(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		const int mode = *(const uint8_t*)((const char*)node + 0x96) & 0x3f;
		switch (mode)
		{
		case 0: case 2: case 3: case 5: case 8: case 0x10: case 0x11:
			Helper_5A1E60(node, 3);
			return;
		case 1:
			Helper_5A1E60(node, 1);
			return;
		case 4:
			Helper_5A1E60(node, 4);
			return;
		case 6:
			break;
		case 7:
			Helper_5A1E60(node, 7);
			return;
		case 9: case 0xc: case 0xe: case 0x15: case 0x16: case 0x1b:
			Helper_5A1E60(node, 9);
			return;
		case 0xa: case 0xd: case 0x13: case 0x1a:
			Helper_5A1E60(node, 0xa);
			return;
		case 0xb: case 0x1c: case 0x1d:
			Helper_5A1E60(node, 0xb);
			return;
		case 0xf:
			Helper_5A1E60(node, 0xf);
			return;
		case 0x12:
			Helper_5A1E60(node, mode);
			return;
		default:
			return;
		}
		//  Native computes (word << 15) sar 26: bits 11..15
		//  sign-extended through bit 16.
		const int signedSub = (int)(NodeWordVal(node, 0x98) << 15) >> 26;
		switch (signedSub)
		{
		case 0: case 1: case 6:
			Helper_5A1E60(node, 1);
			return;
		case 2: case 3:
			Helper_5A1E60(node, 4);
			return;
		case 4: case 8: case 9: case 0xa: case 0xd: case 0x12: case 0x13: case 0x1a:
			Helper_5A1E60(node, 0xa);
			return;
		case 5: case 0xf: case 0x18:
			Helper_5A1E60(node, 0xe);
			return;
		case 7: case 0xc: case 0xe: case 0x10: case 0x11: case 0x15: case 0x16: case 0x1b:
			Helper_5A1E60(node, 9);
			return;
		case 0xb: case 0x1c: case 0x1d:
			Helper_5A1E60(node, 0xb);
			return;
		case 0x14:
			Helper_5A1E60(node, 0);
			return;
		case 0x17:
			{
				const int field58 = (int)((NodeWordVal(node, 0x58) >> 8) & 0x1f);
				if (field58 == 0 || field58 == 0xc)
				{
					Helper_5A1E60(node, 0xe);
					return;
				}
				float randF = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&randF);
				Helper_5A1E60(node, randF < 0.025f ? 9 : 3);
				return;
			}
		default:
			return;
		}
	}

	//  Purpose: params sync from a source node @0x5A2AA0
	//  (cdecl (thread, &srcWord)): polls sixteen authored
	//  properties on the source node (@0x86A6A0) into this
	//  node's flag words/floats through the 0x5A1xxx setters
	//  (props 0x28E/0x2A8/0x285/0x8A2/0x28F/0x2A0/0x2A1/
	//  0xAC5/0x290/0x295-0x297/0x293/0x294/0x2A6/0x2A7/0x29F/
	//  0x287/0x299/0x2A2/0x298/0x29A/0xAC3), markers 8/0xE/0xC
	//  interleaved; params[0x28]/[0x40]/[0x38] receive the
	//  0x8A2/0xAC5/0xAC3 words.
	static void Helper_5A2AA0(ScriptThread* thread, Node* srcNode)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !srcNode)
			return;
		uint32_t word = 0;
		PollWord_86A6A0(srcNode, 0x28e, word);
		Helper_5A1B30(node, (int)word);
		PollWord_86A6A0(srcNode, 0x2a8, word);
		Helper_5A1DA0(node, (int)word);
		PollWord_86A6A0(srcNode, 0x285, word);
		Helper_5A1A40(node, (int)word);
		PollWord_86A6A0(srcNode, 0x8a2, word);
		node->_86B4B0(8);
		SetParamWord(node, 0x28, word);
		PollWord_86A6A0(srcNode, 0x28f, word);
		Helper_5A1B50(node, (int)word);
		PollWord_86A6A0(srcNode, 0x2a0, word);
		Helper_5A1CD0(node, (int)word);
		PollWord_86A6A0(srcNode, 0x2a1, word);
		Helper_5A1D00(node, (int)word);
		PollWord_86A6A0(srcNode, 0xac5, word);
		node->_86B4B0(0xe);
		SetParamWord(node, 0x40, word);
		{
			float f = 0.0f;
			PollFloat_86A6A0(srcNode, 0x290, f);
			NodeFloat(node, 0x70) = f;
		}
		PollWord_86A6A0(srcNode, 0x295, word);
		Helper_5A1BC0(node, word != 0);
		PollWord_86A6A0(srcNode, 0x296, word);
		Helper_5A1BE0(node, word != 0);
		PollWord_86A6A0(srcNode, 0x297, word);
		Helper_5A1C00(node, word != 0);
		PollWord_86A6A0(srcNode, 0x293, word);
		Helper_5A1B80(node, word != 0);
		PollWord_86A6A0(srcNode, 0x294, word);
		Helper_5A1BA0(node, (int)word);
		PollWord_86A6A0(srcNode, 0x2a6, word);
		{
			uint8_t byte0 = (uint8_t)word;
			*reinterpret_cast<uint8_t*>((char*)node + 0x94) = byte0;
		}
		PollWord_86A6A0(srcNode, 0x2a7, word);
		*reinterpret_cast<uint8_t*>((char*)node + 0x95) = (uint8_t)word;
		{
			float f = 0.0f;
			PollFloat_86A6A0(srcNode, 0x29f, f);
			NodeFloat(node, 0x80) = f;
		}
		PollWord_86A6A0(srcNode, 0x287, word);
		(void)word;
		PollWord_86A6A0(srcNode, 0x299, word);
		Helper_5A1C40(node, (int)word);
		PollWord_86A6A0(srcNode, 0x2a2, word);
		Helper_5A1D20(node, (int)word);
		PollWord_86A6A0(srcNode, 0x298, word);
		Helper_5A1C20(node, (int)word);
		PollWord_86A6A0(srcNode, 0x29a, word);
		Helper_5A1C60(node, word != 0);
		{
			float f = 0.0f;
			PollFloat_86A6A0(srcNode, 0xac3, f);
			node->_86B4B0(0xc);
			SetParamFloat(node, 0x38, f);
		}
	}

	//  Purpose: LOD/fade sync @0x5A2D70 (cdecl (thread,
	//  &srcWord)): _86A250(0x45, {2, src params[0x14]
	//  params[0x50] word, "9B3356" ptr, "9BF188" ptr}) on the
	//  polled prop-3 node's params[0x14] params[0x50] node;
	//  when unsaved: CallPropertySetter(0x1F, {float at
	//  params[0x14] params[0x50]}) (@0x86A6C0) on it, its
	//  GetLodThreshold (@0x53FA20) -> SetLodThreshold
	//  (@0x5406A0), GetFadeThreshold (@0x53FA50) ->
	//  SetFadeThreshold (@0x540730), SetNodeByte7F from
	//  Helper_5A1870 (@0x5A1890), TriggerGlobalScript
	//  (0x2E4, {word+0x98 bits11-15}) (@0x86A340) on it.
	static void Helper_5A2D70(ScriptThread* thread, Node* srcNode)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !srcNode)
			return;
		Node* const param14Node = ParamNode(node, 0x14);
		Node* const target50 = ParamNode(param14Node, 0x50);
		uint32_t poll3 = 0;
		PollWord_869E80(srcNode, 3, poll3);
		uint32_t buf45[4] = { 2, ParamWord(target50, 0x50), 0x9b3356u, 0x9bf188u };
		if (target50)
			target50->_86A250(0x45, buf45);
		if (thread->HasSavedCallStack())
			return;
		PollWord_869E80(srcNode, 3, poll3);
		if (target50)
		{
			float f = ParamFloat(target50, 0x50);
			target50->CallPropertySetter(0x1f, &f);
			PollWord_869E80(srcNode, 3, poll3);
			target50->SetLodThreshold(target50->GetLodThreshold());
			PollWord_869E80(srcNode, 3, poll3);
			target50->SetFadeThreshold(target50->GetFadeThreshold());
			PollWord_869E80(srcNode, 3, poll3);
			SetNodeByte7F(target50, NodeByte7F(target50));
			PollWord_869E80(srcNode, 3, poll3);
			uint32_t idx = (NodeWordVal(node, 0x98) << 0xf) >> 0x1a;
			target50->TriggerGlobalScript(0x2e4, &idx);
		}
	}

	//  Purpose: weapon-sync state @0x5A2EC0 (cdecl (thread,
	//  &srcWord)); called from State_5A4AE0 under prop-1
	//  value 5: polls prop 3 on the source into a temp and
	//  prop 7 into node params[0x14]'s store, forwards
	//  CallPropertySetter(0x28, {1.0f}) (@0x86A6C0) on the
	//  source params[0x14] params[0x50] node, polls prop
	//  0x372 (@0x86A6A0) and TriggerGlobalScript(0x2FC,
	//  {source params[0x14] word}) (@0x86A340) on it; saved
	//  bail; prop-1 == 3 branch runs Helper_62E110 (under
	//  Common) on the prop-6 polled node, _86A250(0x45,
	//  {3, params14 params[0x50] word, name ptrs}) on the
	//  source, marker 0x87 and params[0x380]=1 on the
	//  prop-6 node's params; otherwise Helper_5A2D70. Tail:
	//  SendScript(-19, {source word}) (@0x869E60) to the
	//  source params[0x14] params[0x50] node, marker 0x30
	//  on its params[0xD8] node, entity-list op9 push of
	//  the prop-3 poll onto GlobalScriptsArray[65].
	static void Helper_5A2EC0(ScriptThread* thread, Node* srcNode)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !srcNode)
			return;
		uint32_t poll3 = 0;
		PollWord_869E80(srcNode, 3, poll3);
		uint32_t poll7 = 0;
		PollWord_869E80(srcNode, 7, poll7);
		Node* const param14Node = ParamNode(node, 0x14);
		Node* const target50 = ParamNode(param14Node, 0x50);
		{
			float one = 1.0f;
			if (target50)
				target50->CallPropertySetter(0x28, &one);
		}
		uint32_t prop372 = 0;
		PollWord_86A6A0(srcNode, 0x372, prop372);
		if (target50)
		{
			uint32_t buf[1] = { (uint32_t)(uintptr_t)param14Node };
			target50->TriggerGlobalScript(0x2fc, buf);
		}
		if (thread->HasSavedCallStack())
			return;
		PollWord_869E80(srcNode, 3, poll3);
		uint32_t poll7b = 0;
		PollWord_869E80(srcNode, 7, poll7b);
		uint32_t prop1 = 0;
		PollWord_869E80(srcNode, 1, prop1);
		if (prop1 == 3)
		{
			uint32_t poll6 = 0;
			PollWord_869E80(srcNode, 6, poll6);
			{
				int slot = (int)poll6;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, &slot);
				ScriptThread::CurrentScriptNode = node;
			}
			if (thread->HasSavedCallStack())
				return;
			uint32_t buf45[4] = { 3, ParamWord(target50, 0x50), 0x9beea8u, 0x9beea0u };
			if (target50)
				target50->_86A250(0x45, buf45);
			if (thread->HasSavedCallStack())
				return;
			Node* const poll6Node = (Node*)(uintptr_t)poll6;
			if (poll6Node)
			{
				poll6Node->_86B4B0(0x87);
				SetParamWord(poll6Node, 0x380, 1);
			}
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_5A2D70(thread, srcNode);
			if (thread->HasSavedCallStack())
				return;
		}
		PollWord_869E80(srcNode, 3, poll3);
		{
			uint32_t buf[1] = { (uint32_t)(uintptr_t)srcNode };
			SendScript_869E60(target50, -19, buf);
		}
		if (thread->HasSavedCallStack())
			return;
		Node* const holderD8 = ParamNode(param14Node, 0xd8);
		if (holderD8)
			holderD8->_86B4B0(0x30);
		PollWord_869E80(srcNode, 3, poll3);
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
		{
			uint32_t idxVal = poll3;
			uint32_t listWord = ParamWord(holderD8, 0x8);
			int* pp[2] = { (int*)&idxVal, (int*)&listWord };
			listType->PerformOperation(9, pp);
		}
	}

	//  Purpose: faction-list reconciliation @0x5A5240 (no
	//  args; this node): Helper_5A1FC0 with word+0x58
	//  bits3-7; Cache marker 0xE8 on Cache params[0x420]
	//  node; when Cache[0x420] element (word+0x58 bits3-7)
	//  is null: scan Cache params[0x538] elements (marker
	//  0x12E each: Cache marker on Cache params[0x538] node)
	//  for one whose prop 1 equals word+0x58 bits3-7 and
	//  prop 2 equals word+0x58 bits8-12; adopt the first
	//  match's prop 3 (into Helper_5A1FC0) and prop 4
	//  (into Helper_5A1A70) when the Cache[0x420] element
	//  at word+0x98 bits11-15 resolves; finally when that
	//  element is null set 0x17/0xD through the setters.
	static void Helper_5A5240()
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		Helper_5A1FC0(node, (int)((NodeWordVal(node, 0x58) >> 3) & 0x1f));
		Node* const cache420 = ParamNode(CacheScriptNode, 0x420);
		if (cache420)
			cache420->_86B4B0(0xe8);
		const uint32_t idx58 = (NodeWordVal(node, 0x58) >> 3) & 0x1f;
		if (ListElemWord(ParamWord(CacheScriptNode, 0x420), (int)idx58) != 0)
			return;
		Node* const cache538 = ParamNode(CacheScriptNode, 0x538);
		if (cache538)
			cache538->_86B4B0(0x12e);
		Node* foundNode = nullptr;
		const int count538 = ListCountWord(ParamWord(CacheScriptNode, 0x538));
		for (int i = 0; i < count538; ++i)
		{
			if (cache538)
				cache538->_86B4B0(0x12e);
			Node* const elem = ListElemNode(ParamWord(CacheScriptNode, 0x538), i);
			if (!elem)
				continue;
			uint32_t p1 = 0;
			PollWord_869E80(elem, 1, p1);
			if ((int)p1 != (int)idx58)
				continue;
			uint32_t p2 = 0;
			PollWord_869E80(elem, 2, p2);
			if ((int)p2 == (int)((NodeWordVal(node, 0x58) >> 8) & 0x1f))
			{
				foundNode = elem;
				break;
			}
		}
		if (cache538)
			cache538->_86B4B0(0x12e);
		uint32_t prop3 = 0;
		PollWord_869E80(foundNode, 3, prop3);
		if (ListElemWord(ParamWord(CacheScriptNode, 0x538), (int)prop3) != 0)
		{
			if (cache538)
				cache538->_86B4B0(0x12e);
			PollWord_869E80(foundNode, 3, prop3);
			Node* const byProp3 = ListElemNode(ParamWord(CacheScriptNode, 0x538), (int)prop3);
			uint32_t v1 = 0;
			PollWord_869E80(byProp3, 1, v1);
			Helper_5A1FC0(node, (int)v1);
			if (cache538)
				cache538->_86B4B0(0x12e);
			PollWord_869E80(foundNode, 3, prop3);
			Node* const byProp3b = ListElemNode(ParamWord(CacheScriptNode, 0x538), (int)prop3);
			uint32_t v2 = 0;
			PollWord_869E80(byProp3b, 2, v2);
			Helper_5A1A70(node, (int)v2);
			Node* const cache420b = ParamNode(CacheScriptNode, 0x420);
			if (cache420b)
				cache420b->_86B4B0(0xe8);
			const int idx98 = (int)((NodeWordVal(node, 0x98) << 0xf) >> 0x1a) & 0x1f;
			if (ListElemWord(ParamWord(CacheScriptNode, 0x420), idx98) == 0)
			{
				if (cache538)
					cache538->_86B4B0(0x12e);
				PollWord_869E80(foundNode, 3, prop3);
				if (ListElemWord(ParamWord(CacheScriptNode, 0x538), (int)prop3) != 0)
				{
					if (cache538)
						cache538->_86B4B0(0x12e);
					PollWord_869E80(foundNode, 4, prop3);
					Node* const byProp4 = ListElemNode(ParamWord(CacheScriptNode, 0x538), (int)prop3);
					uint32_t v1b = 0;
					PollWord_869E80(byProp4, 1, v1b);
					Helper_5A1FC0(node, (int)v1b);
					if (cache538)
						cache538->_86B4B0(0x12e);
					PollWord_869E80(foundNode, 4, prop3);
					Node* const byProp4b = ListElemNode(ParamWord(CacheScriptNode, 0x538), (int)prop3);
					uint32_t v2b = 0;
					PollWord_869E80(byProp4b, 2, v2b);
					Helper_5A1A70(node, (int)v2b);
				}
			}
		}
		Node* const cache420c = ParamNode(CacheScriptNode, 0x420);
		if (cache420c)
			cache420c->_86B4B0(0xe8);
		const int idx98b = (int)((NodeWordVal(node, 0x98) << 0xf) >> 0x1a) & 0x1f;
		if (ListElemWord(ParamWord(CacheScriptNode, 0x420), idx98b) == 0)
		{
			Helper_5A1FC0(node, 0x17);
			Helper_5A1A70(node, 0xd);
		}
	}

	//  Purpose: placement sync @0x5A5620 (cdecl (thread,
	//  &buf)): Helper_5A5240; saved bail; when
	//  params[0x14] is null poll prop 0x69F (@0x86A6A0),
	//  Cache marker 0xE8, TriggerGlobalScript(0x46,
	//  {Cache[0x420] element word+0x98 bits11-15})
	//  (@0x86A340) on the polled node, HasPropertyId
	//  (@0x86A130) with {0, Cache params[0x104] word} on
	//  it, then prop-0x69F -> CallPropertySetter(0x2D,
	//  {word+0x58 bits8-12}) (@0x86A6C0) when present.
	//  Else: _86A250(0x44, {Cache[0x420] element}) on the
	//  polled node, SetPos (@0x88D6C0) teleports from the
	//  word+0x98-bits11-15 table (17/1/2/3/4/0xB/0x1C
	//  hard-coded vec3s), then the same HasProperty tail.
	static void Helper_5A5620(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		Helper_5A5240();
		if (thread->HasSavedCallStack())
			return;
		Node* const param14Node = ParamNode(node, 0x14);
		const int idx98 = (int)((NodeWordVal(node, 0x98) << 0xf) >> 0x1a) & 0x1f;
		if (!param14Node)
		{
			uint32_t polled = 0;
			PollWord_86A6A0(node, 0x69f, polled);
			Node* const cache420 = ParamNode(CacheScriptNode, 0x420);
			if (cache420)
				cache420->_86B4B0(0xe8);
			uint32_t elemWord = ListElemWord(ParamWord(CacheScriptNode, 0x420), idx98);
			Node* const elem = (Node*)(uintptr_t)elemWord;
			if (elem)
				elem->TriggerGlobalScript(0x46, &elemWord);
			if (thread->HasSavedCallStack())
				return;
			PollWord_86A6A0(node, 0x69f, polled);
			int hasBuf[2] = { 0, (int)ParamWord(CacheScriptNode, 0x104) };
			Node* const polledNode = (Node*)(uintptr_t)polled;
			if (polledNode && polledNode->m_ScriptEntity)
				polledNode->HasPropertyId(hasBuf);
			if (hasBuf[0] != 0)
			{
				uint32_t v = (NodeWordVal(node, 0x58) >> 8) & 0x1f;
				polledNode->CallPropertySetter(0x2d, &v);
			}
			return;
		}
		Node* const cache420 = ParamNode(CacheScriptNode, 0x420);
		if (cache420)
			cache420->_86B4B0(0xe8);
		if (ListElemWord(ParamWord(CacheScriptNode, 0x420), idx98) != 0)
		{
			uint32_t elemWord = ListElemWord(ParamWord(CacheScriptNode, 0x420), idx98);
			int buf[2] = { (int)elemWord, -1 };
			Node* const target50 = ParamNode(param14Node, 0x50);
			if (target50)
				target50->_86A250(0x44, buf);
			if (thread->HasSavedCallStack())
				return;
			Node* const teleNode = ParamNode(target50, 0x10);
			auto F = [](const uint32_t bits) -> float {
				float value;
				std::memcpy(&value, &bits, sizeof(value));
				return value;
			};
			auto setPos = [&](const uint32_t bx, const uint32_t by, const uint32_t bz) {
				Vector4f rel;
				rel.x = F(bx);
				rel.y = F(by);
				rel.z = F(bz);
				rel.a = 0.0f;
				if (teleNode)
					teleNode->SetPos(rel);
			};
			switch (idx98)
			{
			case 0x17:
				setPos(0xbddea5f8, 0xbd1b0143, 0xbdc7ef17);
				setPos(0xbde00a7c, 0x3d190d17, 0xbdc449dc);
				setPos(0xbdd816ad, 0xb7fba882, 0xbdc904f7);
				setPos(0x3c067f0b, 0xba997c3d, 0xbd55cfab);
				break;
			case 1:
				setPos(0xbda80cfa, 0xbd094e5d, 0xbda11ba4);
				setPos(0xbda6937d, 0x3d0c77de, 0xbda0ba1f);
				break;
			case 2:
				setPos(0xbc0eac00, 0xb7fba882, 0xbd1b2c41);
				setPos(0xbde2f512, 0xbcfabda1, 0xbda606fb);
				setPos(0xbde30fd0, 0x3cec0725, 0xbda70da6);
				setPos(0xbddc22ab, 0xb7fba882, 0xbda9ef52);
				break;
			case 3:
				setPos(0xbc9e8e61, 0xb7fba882, 0xbcbf444e);
				setPos(0xbde5e918, 0xbcfaf640, 0xbda641b3);
				setPos(0xbde68f4b, 0x3ce63a5c, 0xbda7b2cc);
				setPos(0xbdd57b42, 0xb7fba882, 0xbd995a29);
				break;
			case 4:
				setPos(0xbca5a46a, 0xb7fba882, 0xbca0dfdf);
				setPos(0xbdc9f948, 0xbcd0c3d2, 0xbda04ea5);
				setPos(0xbdcdea03, 0x3cd6cd6c, 0xbda05e5f);
				setPos(0xbdceb91b, 0xb7fba882, 0xbda8d866);
				break;
			case 0xb:
				setPos(0xbdc13b19, 0xbcd7214f, 0xbd92ae8e);
				setPos(0xbdc13016, 0x3ccf82f5, 0xbd933c1d);
				setPos(0xbdbb4fe8, 0xb7fba882, 0xbd88deb1);
				break;
			case 0x1c:
				setPos(0xbdd71f36, 0xbce02646, 0xbd63821b);
				setPos(0xbdd1e8e6, 0x3cdd1e54, 0xbd6a4873);
				setPos(0xbdc9b952, 0xb7fba882, 0xbd7e8ff3);
				break;
			default:
				break;
			}
		}
		uint32_t polled = 0;
		PollWord_86A6A0(node, 0x69f, polled);
		int hasBuf[2] = { 0, (int)ParamWord(CacheScriptNode, 0x104) };
		Node* const polledNode = (Node*)(uintptr_t)polled;
		if (polledNode && polledNode->m_ScriptEntity)
			polledNode->HasPropertyId(hasBuf);
		if (hasBuf[0] != 0)
		{
			uint32_t v = (NodeWordVal(node, 0x58) >> 8) & 0x1f;
			polledNode->CallPropertySetter(0x2d, &v);
		}
	}

	//  Purpose: reset/teardown cascade @0x5A5E40 (cdecl
	//  (thread, 0)): when params[0x14] is null set user type
	//  bit 0x80 and Helper_5A18E0(0). Else: faction-index
	//  decrement of Cache params[0x28C] (SendScript -5 with
	//  word+0x98 bits0-3 when not 0/1 and params[0x30] set,
	//  marker 8, wrap at 0); prop-4 poll on params14/58node
	//  sends -35 to params14/48node; CallPropertySetter
	//  (0x28, {1.0f}) on params14/90node when set; sends
	//  -13/-2 to params14/48+70 nodes; Helper_5A1970(1),
	//  Helper_5A18E0(3), marker 0x10, params[0x48] = -100,
	//  user-type |0x80, prop 0x618 float -> Helper_5A1A90,
	//  Helper_5A1AE0(0), SendScript(-36, {0,0}) to
	//  params14/48; then per params[0x18] list element:
	//  prop 0x280 == 2 and prop 3 != 0 matching elements get
	//  Trigger 0x2AB/0x164 + SendScript(-10) to Cache254/
	//  params[0x40] (via prop-0x6BB match or prop-1 == 1
	//  with word+0x94 faction tiers 0xE), others get
	//  positional reparent/Trigger 0x301 + Helper_62E140
	//  under Common; list op4 removes processed indices.
	//  Tail: SendScript(-8, {params[0x14]}) to Cache
	//  params[0x26C] node; prop 0xACB branch sets params
	//  [0x60] and params[0x28] from prop 0x8A2; flag-clear
	//  (SetFlags & ~4) on params14/6C nodes' params[0x20]/
	//  [0x24] words when their Disable-class bit is set;
	//  ForceLodCalculation.
	static void Helper_5A5E40(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		Node* const param14Node = ParamNode(node, 0x14);
		if (!param14Node)
		{
			node->SetUserType(node->GetUserType() | 0x80);
			Helper_5A18E0(node, 0);
			return;
		}
		const uint32_t idx98 = NodeWordVal(node, 0x98) & 0xf;
		if (idx98 != 1 && (NodeWordVal(node, 0x98) & 0xf) != 0 && ParamWord(node, 0x30) != 0)
		{
			uint32_t idxCopy = idx98;
			Node* const param58 = ParamNode(param14Node, 0x58);
			SendScript_869E60(param58, -5, &idxCopy);
			if (thread->HasSavedCallStack())
				return;
			Node* const cache28c = ParamNode(CacheScriptNode, 0x28c);
			if (cache28c)
				cache28c->_86B4B0(8);
			SetParamWord(cache28c, 0x24, ParamWord(cache28c, 0x24) - 1);
			if ((int)ParamWord(cache28c, 0x24) < 0)
			{
				if (cache28c)
					cache28c->_86B4B0(8);
				SetParamWord(cache28c, 0x24, 0);
			}
		}
		uint32_t poll4 = 0;
		PollWord_869E80(ParamNode(param14Node, 0x58), 4, poll4);
		if (poll4 != 0)
		{
			SendScript_869E60(ParamNode(param14Node, 0x48), -35, nullptr);
			if (thread->HasSavedCallStack())
				return;
		}
		if (Node* const node90 = ParamNode(param14Node, 0x90))
		{
			float one = 1.0f;
			node90->CallPropertySetter(0x28, &one);
		}
		SendScript_869E60(ParamNode(param14Node, 0x48), -13, nullptr);
		if (thread->HasSavedCallStack())
			return;
		SendScript_869E60(ParamNode(param14Node, 0x70), -2, nullptr);
		if (thread->HasSavedCallStack())
			return;
		Helper_5A1970(node, 1);
		Helper_5A18E0(node, 3);
		node->_86B4B0(0x10);
		SetParamWord(node, 0x48, 0xffffff9c);
		node->SetUserType(node->GetUserType() | 0x80);
		{
			float f618 = 0.0f;
			PollFloat_86A6A0(ParamNode(param14Node, 0x58), 0x618, f618);
			Helper_5A1A90(node, f618);
		}
		Helper_5A1AE0(node, 0);
		{
			uint32_t buf[2] = { 0, 0 };
			SendScript_869E60(ParamNode(param14Node, 0x48), -36, buf);
		}
		if (thread->HasSavedCallStack())
			return;
		const int listCount = ListCountWord(ParamWord(node, 0x18));
		for (int index = 0; index < listCount; ++index)
		{
			node->_86B4B0(4);
			Node* const elem = ListElemNode(ParamWord(node, 0x18), index);
			uint32_t p280 = 0;
			uint32_t p3 = 0;
			PollWord_86A6A0(elem, 0x280, p280);
			PollWord_869E80(elem, 3, p3);
			bool handled = false;
			if (p280 == 2 && p3 != 0)
			{
				uint32_t p3b = 0;
				uint32_t p7 = 0;
				uint32_t p6bb = 0;
				PollWord_869E80(elem, 3, p3b);
				PollWord_869E80(elem, 7, p7);
				PollWord_86A6A0(elem, 0x6bb, p6bb);
				bool viaMatch = ((int)p6bb == (int)(uintptr_t)param14Node);
				if (!viaMatch)
				{
					uint32_t p1 = 0;
					PollWord_869E80(elem, 1, p1);
					const bool tier = ((NodeWordVal(node, 0x94) & 0x7f000000u) == 0xe000000u) ||
					                  ((NodeWordVal(node, 0x94) & 0x3f0000u) == 0xe0000u);
					viaMatch = (p1 == 1 && tier);
				}
				if (viaMatch)
				{
					if (elem)
						elem->TriggerGlobalScript(0x2ab, nullptr);
					if (thread->HasSavedCallStack())
						return;
					uint32_t p3c = 0;
					PollWord_869E80(elem, 3, p3c);
					if (elem)
						elem->TriggerGlobalScript(0x164, nullptr);
					if (thread->HasSavedCallStack())
						return;
					uint32_t bufv = p3c;
					SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -10, &bufv);
					if (thread->HasSavedCallStack())
						return;
					handled = true;
				}
				else
				{
					float pos[3] = { 0.0f, 0.0f, 0.0f };
					if (elem)
					{
						Vector4f wp;
						wp.x = wp.y = wp.z = wp.a = 0.0f;
						elem->GetWorldPos(wp);
						pos[0] = wp.x;
						pos[1] = wp.y;
						pos[2] = wp.z;
					}
					if (thread->HasSavedCallStack())
						return;
					Node* const elemParent = elem ? elem->m_Parent : nullptr;
					const int elemTier = (int)((NodeWordVal(elemParent, 0x14) >> 0x1c) & 7) - 1;
					Node* const nodeParent = node ? node->m_Parent : nullptr;
					const int nodeTier = (int)((NodeWordVal(nodeParent, 0x14) >> 0x1c) & 7) - 1;
					if (elemTier == nodeTier && nodeParent)
						elem->SetParent(ParamNode(nodeParent, 0x14));
					{
						int posBuf[3] = { (int)*(const uint32_t*)&pos[0], (int)*(const uint32_t*)&pos[1], (int)*(const uint32_t*)&pos[2] };
						if (elem)
							elem->SetWorldPos(posBuf);
					}
					if (thread->HasSavedCallStack())
						return;
					uint32_t two = 2;
					elem->CallPropertySetter(0x1f0, &two);
					const int mode96 = *(const uint8_t*)((const char*)node + 0x96) & 0x3f;
					if (mode96 == 0xd || mode96 == 0x12)
					{
						if (elem)
							elem->TriggerGlobalScript(0x2ab, nullptr);
						if (thread->HasSavedCallStack())
							return;
						uint32_t p3d = 0;
						PollWord_869E80(elem, 3, p3d);
						if (elem)
							elem->TriggerGlobalScript(0x164, nullptr);
						if (thread->HasSavedCallStack())
							return;
						uint32_t bufv = p3d;
						SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -10, &bufv);
						if (thread->HasSavedCallStack())
							return;
						if (elem)
							elem->TriggerGlobalScript(0x301, nullptr);
						if (thread->HasSavedCallStack())
							return;
						{
							int slot = (int)(uintptr_t)elem;
							ScriptThread::CurrentScriptNode = CommonScriptNode;
							Helper_62E140(thread, &slot);
							ScriptThread::CurrentScriptNode = node;
						}
						if (thread->HasSavedCallStack())
							return;
						handled = true;
					}
					else
					{
						node->_86B4B0(4);
						DataType* const listType = (DataType*)GlobalScriptsArray[65];
						if (listType)
						{
							int idxCopy = index;
							uint32_t listWord = ParamWord(node, 0x18);
							int* pp[2] = { &idxCopy, (int*)&listWord };
							listType->PerformOperation(4, pp);
						}
					}
				}
			}
			if (!handled)
			{
				if (elem)
					elem->TriggerGlobalScript(0x301, nullptr);
				if (thread->HasSavedCallStack())
					return;
				int slot = (int)(uintptr_t)elem;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
				ScriptThread::CurrentScriptNode = node;
				if (thread->HasSavedCallStack())
					return;
			}
			node->_86B4B0(4);
		}
		{
			uint32_t bufv = ParamWord(node, 0x14);
			SendScript_869E60(ParamNode(CacheScriptNode, 0x26c), -8, &bufv);
		}
		if (thread->HasSavedCallStack())
			return;
		uint32_t acb = 0;
		PollWord_86A6A0(ParamNode(param14Node, 0x58), 0xacb, acb);
		node->_86B4B0(0x16);
		if (acb == 0)
		{
			SetParamWord(node, 0x60, 0);
			uint32_t v8a2 = 0;
			PollWord_86A6A0(ParamNode(param14Node, 0x58), 0x8a2, v8a2);
			node->_86B4B0(8);
			SetParamWord(node, 0x28, v8a2);
		}
		else
			SetParamWord(node, 0x60, 1);
		if (ParamWord(node, 0x5c) != 0)
		{
			Node* const holder6c = ParamNode(param14Node, 0x6c);
			Node* const flags20 = ParamNode(holder6c, 0x20);
			if (flags20 && (((flags20->m_Flags.m_Flags & 0xfff) >> 2) & 1) != 0)
				flags20->SetFlags((int)((flags20->m_Flags.m_Flags & 0xfff) - 4));
			Node* const flags24 = ParamNode(holder6c, 0x24);
			if (flags24 && (((flags24->m_Flags.m_Flags & 0xfff) >> 2) & 1) != 0)
			{
				flags24->SetFlags((int)((flags24->m_Flags.m_Flags & 0xfff) - 4));
				node->ForceLodCalculation();
				return;
			}
		}
		node->ForceLodCalculation();
	}

	//  Purpose: emitter list flush @0x5A65E0 (cdecl (thread,
	//  0)): marker 0x30 on params[0x14]; for each element of
	//  the params[0x14]->params[0xD8] node's list word:
	//  SendScript(-15, {element}) (@0x869E60) to it (saved
	//  bail); marker 0x30 recomputed each iteration. Then
	//  SendScript(-15, {params[0x20] word}) and {-15,
	//  params[0x24] word} to those nodes under params[0x6C]
	//  of params[0x14]; _86A250(0x46, {2/0/1/3}) on
	//  params[0x14] params[0x50] node (saved bails between).
	static void Helper_5A65E0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		Node* const param14Node = ParamNode(node, 0x14);
		for (int index = 0; ; ++index)
		{
			Node* const holderD8 = ParamNode(param14Node, 0xd8);
			if (param14Node)
				param14Node->_86B4B0(0x30);
			const int count = ListCountWord(ParamWord(holderD8, 0x8));
			if (!(index < count))
				break;
			Node* const elem = ListElemNode(ParamWord(holderD8, 0x8), index);
			uint32_t buf[1] = { (uint32_t)(uintptr_t)elem };
			SendScript_869E60(elem, -15, buf);
			if (thread->HasSavedCallStack())
				return;
		}
		Node* const holder6c = ParamNode(param14Node, 0x6c);
		{
			uint32_t buf[1] = { ParamWord(holder6c, 0x20) };
			SendScript_869E60(ParamNode(holder6c, 0x20), -15, buf);
		}
		if (thread->HasSavedCallStack())
			return;
		{
			uint32_t buf[1] = { ParamWord(holder6c, 0x24) };
			SendScript_869E60(ParamNode(holder6c, 0x24), -15, buf);
		}
		Node* const target50 = ParamNode(param14Node, 0x50);
		static const int kModes[4] = { 2, 0, 1, 3 };
		for (int m = 0; m < 4; ++m)
		{
			int buf[2] = { 0, kModes[m] };
			if (target50)
				target50->_86A250(0x46, buf);
			if (thread->HasSavedCallStack())
				return;
		}
	}

	//  Purpose: random faction/weapon assignment @0x5A6760
	//  (cdecl (thread, 0)): Cache270 params[0x30] == 0 picks
	//  Helper_5A1A40(0x17) + Helper_5A1A70(Cache270
	//  params[0x2C]); else Rand_number branches (0.3 gate;
	//  Cache[0x420] element 0 + Rand < 0.6 picks
	//  Helper_5A1A40 0/1 and Helper_5A1A70 7/8 or 9/0xA;
	//  otherwise Rand_integer(bound 0x11) picks
	//  Helper_5A1A40(0x17) + Helper_5A1A70(result), flag set
	//  when word+0x58 bits8-12 lands 0xD/0xE). Tail: clear
	//  params[0x18] list (op3), SetWeaponSubType
	//  (@0x8CD240) from Cache270 lists/random/Common
	//  params[0x16C], subtype 4 remap for modes
	//  0xF/0x10/0x11, SetMeleeWeaponSubType (@0x5A2200) from
	//  Common params[0x170] when (word+0x114 & 0xF8) ==
	//  0x70, op9 push onto params[0x18], Helper_5A1DA0/
	//  5A1E60 by flag, then Helper_5A1CD0/5A1D00/5A1B50
	//  from Cache270 params[0x20]/[0x24]/[0x28].
	static void Helper_5A6760(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		bool flag = false;
		Node* const cache270 = ParamNode(CacheScriptNode, 0x270);
		if (ParamWord(cache270, 0x30) == 0)
		{
			Helper_5A1A40(node, 0x17);
			Helper_5A1A70(node, (int)ParamWord(cache270, 0x2c));
			flag = true;
		}
		else
		{
			float randF = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randF);
			if (0.3f <= randF)
			{
				Helper_5A1A40(node, 0x17);
				int randBuf[2] = { 0, 0x11 };
				if (tBuiltin)
					tBuiltin->Rand_integer(randBuf);
				Helper_5A1A70(node, randBuf[0]);
				const int field58 = (int)((NodeWordVal(node, 0x58) >> 8) & 0x1f);
				flag = (field58 == 0xd || field58 == 0xe);
			}
			else
			{
				Node* const cache420 = ParamNode(CacheScriptNode, 0x420);
				if (cache420)
					cache420->_86B4B0(0xe8);
				float randF2 = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&randF2);
				if (ListElemWord(ParamWord(CacheScriptNode, 0x420), 0) != 0 && randF2 < 0.6f)
				{
					Helper_5A1A40(node, 1);
					float randF3 = 0.0f;
					if (tBuiltin)
						tBuiltin->Rand_number(&randF3);
					Helper_5A1A70(node, randF3 <= 0.5f ? 7 : 8);
					flag = true;
				}
				else
				{
					Node* const cache420b = ParamNode(CacheScriptNode, 0x420);
					if (cache420b)
						cache420b->_86B4B0(0xe8);
					float randF4 = 0.0f;
					if (tBuiltin)
						tBuiltin->Rand_number(&randF4);
					if (ListElemWord(ParamWord(CacheScriptNode, 0x420), 0) != 0 && randF4 < 0.6f)
					{
						Helper_5A1A40(node, 0);
						float randF5 = 0.0f;
						if (tBuiltin)
							tBuiltin->Rand_number(&randF5);
						Helper_5A1A70(node, randF5 <= 0.5f ? 9 : 0xa);
						flag = true;
					}
					else
					{
						Helper_5A1A40(node, 0x17);
						float randF6 = 0.0f;
						if (tBuiltin)
							tBuiltin->Rand_number(&randF6);
						Helper_5A1A70(node, randF6 <= 0.5f ? 0xd : 0xe);
						flag = true;
					}
				}
			}
		}
		node->_86B4B0(4);
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
			{
				uint32_t word = ParamWord(node, 0x18);
				int* pp[1] = { (int*)&word };
				listType->PerformOperation(3, pp);
			}
		}
		Node* const weaponNode = ParamNode(node, 0x10);
		Node* const cache270Inner = ParamNode(cache270, 0x18);
		if (ParamWord(cache270, 0x18) != 0 && cache270Inner)
		{
			if (cache270Inner)
				cache270Inner->_86B4B0(6);
			Node* const listHolder = ParamNode(cache270Inner, 0x1c);
			if (listHolder)
				listHolder->_86B4B0(6);
			const int count = ListCountWord(ParamWord(listHolder, 0x8));
			int randBuf[2] = { 0, count };
			if (tBuiltin)
				tBuiltin->Rand_integer(randBuf);
			SetWeaponSubType(weaponNode, (int)ListElemWord(ParamWord(listHolder, 0x8), randBuf[0]));
		}
		else if (ParamWord(cache270, 0x10) != 0)
			SetWeaponSubType(weaponNode, (int)ParamWord(cache270, 0x14));
		else
		{
			int randBuf[2] = { 0, (int)ParamWord(CommonScriptNode, 0x16c) };
			if (tBuiltin)
				tBuiltin->Rand_integer(randBuf);
			SetWeaponSubType(weaponNode, randBuf[0]);
		}
		{
			const int subType = (int)((NodeWordVal(weaponNode, 0x114) >> 3) & 0x1f);
			if (subType == 0xf || subType == 0x11 || subType == 0x10)
				SetWeaponSubType(weaponNode, 4);
		}
		if ((NodeWordVal(weaponNode, 0x114) & 0xf8) == 0x70)
		{
			int randBuf[2] = { 0, (int)ParamWord(CommonScriptNode, 0x170) };
			if (tBuiltin)
				tBuiltin->Rand_integer(randBuf);
			SetMeleeWeaponSubType(weaponNode, randBuf[0]);
		}
		node->_86B4B0(4);
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
			{
				uint32_t elemWord = (uint32_t)(uintptr_t)weaponNode;
				uint32_t listWord = ParamWord(node, 0x18);
				int* pp[2] = { (int*)&elemWord, (int*)&listWord };
				listType->PerformOperation(9, pp);
			}
		}
		if (flag)
		{
			Helper_5A1DA0(node, 9);
			Helper_5A1E60(node, 9);
		}
		else
		{
			Helper_5A1DA0(node, 6);
			Helper_5A1E60(node, 3);
		}
		Helper_5A1CD0(node, (int)ParamWord(cache270, 0x20));
		Helper_5A1D00(node, (int)ParamWord(cache270, 0x24));
		Helper_5A1B50(node, (int)ParamWord(cache270, 0x28));
	}

	//  Purpose: main placement picker @0x5A6B70 (cdecl
	//  (thread, &outFlag)): zeroes the stack frame, marker
	//  0xD, params[0x3C] = 0, Helper_5A1DA0(6) +
	//  Helper_5A1CD0/5A1D00/5A1B50(1); SendScript(-5,
	//  {Cache28C world pos}) (@0x869E60) result float to
	//  params[0x30]; zero returns *out = 0. SendScript(-6)
	//  to Cache28C. Cache25C list index (params[0x38])
	//  gates tiers via its element word+8 (0/1/other)
	//  against the -6 result (9/8/13/14 remap to 1/2);
	//  negative index polls Cache28C -6/-7 (sentinel floats
	//  -NAN/0 keep 7, Rand>0.5 resends -7). Cache534
	//  element local_28 (marker 0x12D) Trigger 0x32A may
	//  replace the index (default 7); Cache538 empty
	//  checks (index and 0x14) return *out = 0. Stores the
	//  index float to params[0x3C], Trigger 0x32B on
	//  params14/58node, AddProperty 0x7E (4 -> Rand{4}+1),
	//  Helper_5A1E60 from Cache534 prop 0x2AB (or 6), the
	//  local_20 branch (Helper_5A1E60(0xE), Rand>0.3:
	//  SetUsingSecretFaction(1), Triggers 0x2C3/0x2C4/
	//  0x2C2 on Cache278/20node, Helper_5A1E60,
	//  Helper_5A1E00(1)); prop 1/2 -> Helper_5A1A40/70;
	//  Triggers 0x32C/0x32D on params14/58node return
	//  subtype indices mapped through SetWeaponSubType
	//  (@0x8CD240) / SetMeleeWeaponSubType (@0x5A2200)
	//  tables with op3-clear/op9-push of params[0x18];
	//  prop 9 / SetParent / CallPropertySetter(0xA73)
	//  funnel; Cache28C params[0x24]++, Helper_5A1EC0(0),
	//  *out = 1.
	static void Helper_5A6B70(ScriptThread* thread, int* outFlag)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		Node* const param14Node = ParamNode(node, 0x14);
		node->_86B4B0(0xd);
		SetParamWord(node, 0x3c, 0);
		Helper_5A1DA0(node, 6);
		Helper_5A1CD0(node, 1);
		Helper_5A1D00(node, 1);
		Helper_5A1B50(node, 1);
		Node* const cache28c = ParamNode(CacheScriptNode, 0x28c);
		float wp[3] = { 0.0f, 0.0f, 0.0f };
		if (cache28c)
		{
			Vector4f v;
			v.x = v.y = v.z = v.a = 0.0f;
			cache28c->GetWorldPos(v);
			wp[0] = v.x;
			wp[1] = v.y;
			wp[2] = v.z;
		}
		float bufSend[3] = { wp[0], wp[1], wp[2] };
		SendScript_869E60(cache28c, -5, bufSend);
		const float params30 = bufSend[0];
		SetParamFloat(node, 0x30, params30);
		if (thread->HasSavedCallStack())
			return;
		if (params30 == 0.0f)
		{
			if (outFlag)
				*outFlag = 0;
			return;
		}
		float buf6[3] = { wp[0], wp[1], wp[2] };
		SendScript_869E60(cache28c, -6, buf6);
		int tierIndex = (int)ParamWord(ParamNode(CacheScriptNode, 0x25c), 0x38);
		int local70 = 0;
		int local28v = (int)buf6[0];
		if (tierIndex >= 0)
		{
			Node* const cache25c = ParamNode(CacheScriptNode, 0x25c);
			Node* const listNode = ParamNode(cache25c, 0x1c);
			if (listNode)
				listNode->_86B4B0(4);
			const uint32_t elemWord = ListElemWord(ParamWord(listNode, 0x14), tierIndex);
			const int elemField = elemWord ? (int)*(const uint32_t*)(uintptr_t)(elemWord + 8) : 0;
			if (elemField == 0 || elemField == 1)
			{
				if (local28v == 9 || local28v == 8 || local28v == 13 || local28v == 14)
				{
					local70 = 1;
					local28v = 2;
				}
			}
			else
				local70 = 0;
		}
		int local20flag = 0;
		int local1c = (int)buf6[0];
		if (tierIndex < 0)
		{
			float buf6b[3] = { wp[0], wp[1], wp[2] };
			SendScript_869E60(cache28c, -6, buf6b);
			local1c = (int)buf6b[0];
			if (thread->HasSavedCallStack())
				return;
			bool to6e63 = false;
			if (buf6b[0] != buf6b[0])
				to6e63 = true;
			if (!to6e63)
			{
				float buf7[3] = { wp[0], wp[1], wp[2] };
				SendScript_869E60(cache28c, -7, buf7);
				if (buf7[0] == 0.0f)
					to6e63 = true;
			}
			if (!to6e63)
			{
				local28v = 7;
				local20flag = 1;
				float randF = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&randF);
				if (randF > 0.5f)
				{
					float buf7b[1] = { buf6b[0] };
					SendScript_869E60(cache28c, -7, buf7b);
					if (thread->HasSavedCallStack())
						return;
				}
			}
			else if (local28v == 1)
				local28v = 4;
		}
		else
		{
			Node* const cache25c = ParamNode(CacheScriptNode, 0x25c);
			Node* const listNode = ParamNode(cache25c, 0x1c);
			if (listNode)
				listNode->_86B4B0(4);
			const uint32_t elemWord = ListElemWord(ParamWord(listNode, 0x14), tierIndex);
			const int elemField = elemWord ? (int)*(const uint32_t*)(uintptr_t)(elemWord + 8) : 0;
			if (elemField != 0)
			{
				Node* const listNode2 = ParamNode(cache25c, 0x1c);
				if (listNode2)
					listNode2->_86B4B0(4);
				const uint32_t elemWord2 = ListElemWord(ParamWord(listNode2, 0x14), tierIndex);
				const int elemField2 = elemWord2 ? (int)*(const uint32_t*)(uintptr_t)(elemWord2 + 8) : 0;
				if (elemField2 != 1)
				{
					local70 = 0;
					goto Lab6F56;
				}
			}
			local70 = 1;
			if (local28v == 1)
				local28v = 4;
			goto LabAfterTier;
		Lab6F56:
			float buf6c[3] = { wp[0], wp[1], wp[2] };
			SendScript_869E60(cache28c, -6, buf6c);
			local1c = (int)buf6c[0];
			if (thread->HasSavedCallStack())
				return;
			if (buf6c[0] == buf6c[0] && buf6c[0] != 0.0f)
			{
				local28v = 7;
				local20flag = 1;
				float randF = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&randF);
				if (randF > 0.5f)
				{
					float buf7c[1] = { buf6c[0] };
					SendScript_869E60(cache28c, -7, buf7c);
					if (thread->HasSavedCallStack())
						return;
				}
			}
			else if (local28v == 1)
				local28v = 4;
		}
	LabAfterTier:
		Node* const cache534Node = ParamNode(CacheScriptNode, 0x534);
		if (cache534Node)
			cache534Node->_86B4B0(0x12d);
		Node* const elem534 = ListElemNode(ParamWord(CacheScriptNode, 0x534), local28v);
		int finalIndex = 7;
		if (elem534)
		{
			float trigBuf[3] = { wp[0], wp[1], wp[2] };
			elem534->TriggerGlobalScript(0x32a, trigBuf);
			finalIndex = (int)trigBuf[0];
			if (thread->HasSavedCallStack())
				return;
		}
		Node* const cache538Node = ParamNode(CacheScriptNode, 0x538);
		if (cache538Node)
			cache538Node->_86B4B0(0x12e);
		if (ListElemWord(ParamWord(CacheScriptNode, 0x538), finalIndex) == 0 &&
		    ListElemWord(ParamWord(CacheScriptNode, 0x538), 0x14) == 0)
		{
			if (outFlag)
				*outFlag = 0;
			return;
		}
		node->_86B4B0(0xd);
		SetParamFloat(node, 0x3c, *(const float*)&finalIndex);
		Node* const param58 = ParamNode(param14Node, 0x58);
		{
			float trigBuf[3] = { wp[0], wp[1], wp[2] };
			if (param58)
				param58->TriggerGlobalScript(0x32b, trigBuf);
			uint32_t v = *(const uint32_t*)&trigBuf[0];
			if (param58)
				param58->AddScriptProperty(0x7e, &v);
		}
		if (thread->HasSavedCallStack())
			return;
		{
			uint32_t poll7e = 0;
			PollWord_869E80(param58, 0x7e, poll7e);
			if ((int)poll7e == 4)
			{
				int randBuf[2] = { 0, 4 };
				if (tBuiltin)
					tBuiltin->Rand_integer(randBuf);
				uint32_t nv = (uint32_t)(randBuf[0] + 1);
				if (param58)
					param58->AddScriptProperty(0x7e, &nv);
			}
		}
		if (!elem534)
			Helper_5A1E60(node, 6);
		else
		{
			uint32_t p2ab = 0;
			PollWord_86A6A0(elem534, 0x2ab, p2ab);
			Helper_5A1E60(node, (int)p2ab);
		}
		if (local20flag != 0)
		{
			if (local1c == 6)
				local1c = 25;
			Helper_5A1E60(node, 0xe);
			float randF = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randF);
			if (randF > 0.3f)
			{
				SetUsingSecretFaction(node, true);
				Node* const target278 = ParamNode(ParamNode(CacheScriptNode, 0x278), 0x20);
				int byteVal = *(const uint8_t*)((const char*)node + 0x97) & 0x7f;
				target278->TriggerGlobalScript(0x2c3, &byteVal);
				int trigOut = byteVal;
				if (thread->HasSavedCallStack())
					return;
				target278->TriggerGlobalScript(0x2c4, &trigOut);
				if (thread->HasSavedCallStack())
					return;
				uint32_t buf2c2[2] = { (uint32_t)local1c, 4 };
				target278->TriggerGlobalScript(0x2c2, buf2c2);
				if (thread->HasSavedCallStack())
					return;
				if (local1c == 0)
				{
					uint32_t buf2c2b[2] = { 0, (uint32_t)finalIndex };
					//  Native second word is the -6 result word;
					//  finalIndex carries it here.
					target278->TriggerGlobalScript(0x2c2, buf2c2b);
					if (thread->HasSavedCallStack())
						return;
				}
				Helper_5A1E60(node, finalIndex);
				Helper_5A1E00(node, 1);
			}
		}
		{
			uint32_t p1 = 0;
			PollWord_869E80(node, 1, p1);
			Helper_5A1A40(node, (int)p1);
			uint32_t p2 = 0;
			PollWord_869E80(node, 2, p2);
			Helper_5A1A70(node, (int)p2);
		}
		int subtypeA = 0;
		{
			float trigBuf[3] = { wp[0], wp[1], wp[2] };
			if (param58)
				param58->TriggerGlobalScript(0x32c, trigBuf);
			subtypeA = (int)trigBuf[0];
		}
		if (thread->HasSavedCallStack())
			return;
		int subtypeB = 0;
		{
			float trigBuf[3] = { wp[0], wp[1], wp[2] };
			if (param58)
				param58->TriggerGlobalScript(0x32d, trigBuf);
			subtypeB = (int)trigBuf[0];
		}
		if (thread->HasSavedCallStack())
			return;
		node->_86B4B0(4);
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
			{
				uint32_t word = ParamWord(node, 0x18);
				int* pp[1] = { (int*)&word };
				listType->PerformOperation(3, pp);
			}
		}
		Node* const weaponNode = ParamNode(node, 0x10);
		if (subtypeA != 21 && weaponNode)
		{
			switch (subtypeA)
			{
			case 0: SetWeaponSubType(weaponNode, 0); break;
			case 1: SetWeaponSubType(weaponNode, 1); break;
			case 2: SetWeaponSubType(weaponNode, 2); break;
			case 3: SetWeaponSubType(weaponNode, 3); break;
			case 4: SetWeaponSubType(weaponNode, 5); break;
			case 5: SetWeaponSubType(weaponNode, 4); break;
			case 6: SetWeaponSubType(weaponNode, 6); break;
			case 7: SetWeaponSubType(weaponNode, 7); break;
			case 8: SetWeaponSubType(weaponNode, 8); break;
			case 9: SetWeaponSubType(weaponNode, 9); break;
			case 10: SetWeaponSubType(weaponNode, 10); break;
			case 11: SetWeaponSubType(weaponNode, 0xb); break;
			case 12: SetWeaponSubType(weaponNode, 0x12); break;
			case 13: SetWeaponSubType(weaponNode, 0x13); break;
			case 14: SetWeaponSubType(weaponNode, 0xc); break;
			case 15: SetWeaponSubType(weaponNode, 0xd); break;
			case 16: SetWeaponSubType(weaponNode, 0xe); SetMeleeWeaponSubType(weaponNode, 0); break;
			case 17: SetWeaponSubType(weaponNode, 0xe); SetMeleeWeaponSubType(weaponNode, 1); break;
			case 18: SetWeaponSubType(weaponNode, 0xe); SetMeleeWeaponSubType(weaponNode, 2); break;
			case 19: SetWeaponSubType(weaponNode, 0xe); SetMeleeWeaponSubType(weaponNode, 3); break;
			case 20: SetWeaponSubType(weaponNode, 0xe); SetMeleeWeaponSubType(weaponNode, 4); break;
			default: break;
			}
			node->_86B4B0(4);
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
			{
				uint32_t elemWord = (uint32_t)(uintptr_t)weaponNode;
				uint32_t listWord = ParamWord(node, 0x18);
				int* pp[2] = { (int*)&elemWord, (int*)&listWord };
				listType->PerformOperation(9, pp);
			}
		}
		if (subtypeB != 1 && subtypeB != 0 && ParamWord(node, 0x20) != 0)
		{
			Node* const propTarget = ParamNode(param14Node, 0x20);
			uint32_t typeVal = (uint32_t)subtypeB;
			if (propTarget)
			{
				propTarget->AddScriptProperty(9, &typeVal);
				propTarget->CallPropertySetter(0xa73, &typeVal);
			}
		}
		{
			uint32_t poll9 = 0;
			PollWord_869E80(node, 9, poll9);
			if (poll9 != 1)
			{
				Node* const poll9Node = (Node*)(uintptr_t)poll9;
				if (poll9Node)
					poll9Node->SetParent(node);
				uint32_t p3 = 0;
				PollWord_869E80(node, 3, p3);
				if (p3 != 0)
				{
					uint32_t p3b = 0;
					uint32_t p7 = 0;
					uint32_t p6bb = 0;
					PollWord_869E80(node, 3, p3b);
					PollWord_869E80(node, 7, p7);
					PollWord_86A6A0(node, 0x6bb, p6bb);
					if ((Node*)(uintptr_t)p6bb == (Node*)(uintptr_t)ParamWord(CommonScriptNode, 0x84))
						goto Lab793B;
				}
				if (subtypeB != 1 && subtypeB != 0)
				{
					node->_86B4B0(4);
					DataType* const listType = (DataType*)GlobalScriptsArray[65];
					if (listType)
					{
						uint32_t elemWord = ParamWord(node, 0x20);
						uint32_t listWord = ParamWord(node, 0x18);
						int* pp[2] = { (int*)&elemWord, (int*)&listWord };
						listType->PerformOperation(9, pp);
					}
				}
			}
		}
	Lab793B:
		{
			int zeroWord = 0;
			SendScript_869E60(cache28c, -8, &zeroWord);
		}
		if (!thread->HasSavedCallStack())
		{
			SetParamWord(cache28c, 0x24, ParamWord(cache28c, 0x24) + 1);
			Helper_5A1EC0(node, 0);
			node->_86B4B0(10);
			if (outFlag)
				*outFlag = 1;
		}
	}

	//  Purpose: params[0x18] list walk @0x5A79E0 (cdecl
	//  (thread, 0)): SendScript(-20, null) to params14/48
	//  node; per element: poll prop 1; SendScript(-15,
	//  {word+0x114 bits3-7 as float, 1, 0}) to it; marker
	//  0xC + zero params[0x3C] on params14/6Cnode; tier match
	//  ((word+0x7C<<15)>>27 == elem subtype or -1) sets
	//  params14/4Cnode params[0x94]/[0x98] to -1.0f/10000.0f
	//  (markers 0x1A/0x1B), else SendScript(-15) with the
	//  node tier and powf(prop 0xAEE/0xAF0, 2) (@0x465E90)
	//  filters (markers 0xCF/0x1A/0x1B); matched/owned
	//  elements (params[0x10]/[0x1C]) get Helper_62E110 +
	//  SetParent + CallPropertySetter(0x1F0, {3}) +
	//  GetWorldPos/SetWorldPos self-teleport, others
	//  Helper_62E110 + SetParent + SetWorldPos; Trigger
	//  0x249 on this node; marker 4 per iteration.
	static void Helper_5A79E0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		Node* const param14Node = ParamNode(node, 0x14);
		SendScript_869E60(ParamNode(param14Node, 0x48), -20, nullptr);
		if (thread->HasSavedCallStack())
			return;
		const int count = ListCountWord(ParamWord(node, 0x18));
		for (int index = 0; index < count; ++index)
		{
			Node* const elem = ListElemNode(ParamWord(node, 0x18), index);
			uint32_t p1 = 0;
			PollWord_869E80(elem, 1, p1);
			bool owned = false;
			if (p1 == 1)
			{
				float buf[3] = { (float)((NodeWordVal(elem, 0x114) >> 3) & 0x1f), 1.0f, 0.0f };
				SendScript_869E60(elem, -15, buf);
				if (thread->HasSavedCallStack())
					return;
				Node* const node6c = ParamNode(param14Node, 0x6c);
				if (node6c)
					node6c->_86B4B0(0xc);
				SetParamWord(node6c, 0x3c, 0);
				const int nodeTier = (int)((NodeWordVal(node, 0x7c) << 0xf) >> 0x1b);
				const int elemTier = (int)((NodeWordVal(elem, 0x114) >> 3) & 0x1f);
				Node* const node4c = ParamNode(param14Node, 0x4c);
				if (nodeTier == elemTier || nodeTier == -1)
				{
					if (node4c)
						node4c->_86B4B0(0x1a);
					SetParamFloat(node4c, 0x94, -1.0f);
					Node* const node4cb = ParamNode(param14Node, 0x4c);
					if (node4cb)
						node4cb->_86B4B0(0x1b);
					SetParamFloat(node4cb, 0x98, 10000.0f);
				}
				else
				{
					float buf2[4];
					if (nodeTier == -2)
					{
						Node* const cache3bc = ParamNode(CacheScriptNode, 0x3bc);
						if (cache3bc)
							cache3bc->_86B4B0(0xcf);
						uint32_t p50 = 0;
						PollWord_869E80(elem, 0x50, p50);
						buf2[0] = *(const float*)&p50;
						buf2[1] = 1.0f;
						buf2[2] = 0.0f;
						buf2[3] = 1.0f;
						SendScript_869E60(elem, -15, buf2);
					}
					else
					{
						buf2[0] = (float)nodeTier;
						buf2[1] = 1.0f;
						buf2[2] = 0.0f;
						buf2[3] = 0.0f;
						SendScript_869E60(elem, -15, buf2);
					}
					if (thread->HasSavedCallStack())
						return;
					Node* const node4c2 = ParamNode(param14Node, 0x4c);
					if (node4c2)
						node4c2->_86B4B0(0xcf);
					float paee = 0.0f;
					PollFloat_86A6A0(elem, 0xaee, paee);
					SetParamFloat(node4c2, 0x94, powf(paee, 2.0f));
					Node* const node4c3 = ParamNode(param14Node, 0x4c);
					if (node4c3)
						node4c3->_86B4B0(0xcf);
					float paf0 = 0.0f;
					PollFloat_86A6A0(elem, 0xaf0, paf0);
					SetParamFloat(node4c3, 0x98, powf(paf0, 2.0f));
				}
				owned = (elem == ParamNode(node, 0x10) || elem == ParamNode(node, 0x1c));
				if (owned)
				{
					int slot = (int)(uintptr_t)elem;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E110(thread, &slot);
					ScriptThread::CurrentScriptNode = node;
					if (thread->HasSavedCallStack())
						return;
					if (elem)
						elem->SetParent(node);
					uint32_t three = 3;
					node->CallPropertySetter(0x1f0, &three);
					float pos[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
					if (elem)
					{
						Vector4f wp;
						wp.x = wp.y = wp.z = wp.a = 0.0f;
						elem->GetWorldPos(wp);
						pos[0] = wp.x;
						pos[1] = wp.y;
						pos[2] = wp.z;
					}
					int posBuf[3] = { (int)*(const uint32_t*)&pos[0], (int)*(const uint32_t*)&pos[1], (int)*(const uint32_t*)&pos[2] };
					if (elem)
						elem->SetWorldPos(posBuf);
					if (thread->HasSavedCallStack())
						return;
					node->TriggerGlobalScript(0x249, &pos);
					if (thread->HasSavedCallStack())
						return;
				}
			}
			if (!owned)
			{
				int slot = (int)(uintptr_t)elem;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, &slot);
				ScriptThread::CurrentScriptNode = node;
				if (thread->HasSavedCallStack())
					return;
				if (elem)
					elem->SetParent(node);
				uint32_t three = 3;
				node->CallPropertySetter(0x1f0, &three);
				float pos[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
				if (elem)
				{
					Vector4f wp;
					wp.x = wp.y = wp.z = wp.a = 0.0f;
					elem->GetWorldPos(wp);
					pos[0] = wp.x;
					pos[1] = wp.y;
					pos[2] = wp.z;
				}
				int posBuf[3] = { (int)*(const uint32_t*)&pos[0], (int)*(const uint32_t*)&pos[1], (int)*(const uint32_t*)&pos[2] };
				if (elem)
					elem->SetWorldPos(posBuf);
				if (thread->HasSavedCallStack())
					return;
				node->TriggerGlobalScript(0x249, &pos);
				if (thread->HasSavedCallStack())
					return;
			}
			node->_86B4B0(4);
		}
	}

	//  Purpose: mode reset @0x5A7EA0 (cdecl (thread, 0));
	//  called from State_5A82F0: word+0x50 bits4-5 in
	//  {2,3} and params[0x14] set: marker 4 on params14
	//  node, its params[0x20] = 1, Helper_5A5E40(thread),
	//  saved bail, params14 params[0x20] = 0, SendScript
	//  (-10, {this params[0x14] word}) (@0x869E60) to
	//  Cache254/40node. Else/fallthrough: marker 0x15,
	//  params[0x5C] = 0, SendScript(-12, {this node}) to
	//  Cache254/40node.
	static void Helper_5A7EA0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		Node* const param14Node = ParamNode(node, 0x14);
		const int mode = (int)((NodeWordVal(node, 0x50) >> 4) & 3);
		if ((mode == 2 || mode == 3) && param14Node)
		{
			param14Node->_86B4B0(4);
			SetParamWord(param14Node, 0x20, 1);
			ScriptThread::CurrentScriptNode = node;
			Helper_5A5E40(thread);
			if (thread->HasSavedCallStack())
				return;
			param14Node->_86B4B0(4);
			SetParamWord(param14Node, 0x20, 0);
			uint32_t buf[1] = { ParamWord(node, 0x14) };
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -10, buf);
			if (thread->HasSavedCallStack())
				return;
		}
		node->_86B4B0(0x15);
		SetParamWord(node, 0x5c, 0);
		uint32_t buf[1] = { (uint32_t)(uintptr_t)node };
		SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -12, buf);
	}

	//  Purpose: child-tree collector @0x5A7F80 (cdecl
	//  (thread, &startNode); recursive): walks the
	//  first-child/next-sibling tree from startNode
	//  (params[0x44] of *startNode). HasPropertyId
	//  (@0x86A130) with {0, Cache params[0xCC] word} on
	//  each child; prop 0 == 9 -> prop 1 checks (1 or 5):
	//  marker 6 + params[0x20] = child when prop 1 == 5,
	//  poll prop 0xA73 (@0x86A6A0) when prop 9 == 0
	//  (marker 0xF0), SetWorldPos from the child's world
	//  pos (@0x88CA80/@0x88E600), op9 push {child,
	//  params[0x18]} onto the entity list, Helper_62E140
	//  under Common, params[0x10]/[0x1C] assignment by
	//  prop 1 (markers 2/5). Non-matching children recurse
	//  first; siblings chain via m_NextSibling.
	static void Helper_5A7F80(ScriptThread* thread, Node* startNode)
	{
		Node* node = startNode;
		while (node)
		{
			Node* const child = node->m_FirstChild;
			if (!child)
				return;
			int hasBuf[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
			if (child->m_ScriptEntity)
				child->HasPropertyId(hasBuf);
			uint32_t prop0 = 0;
			PollWord_869E80(child, 0, prop0);
			if (hasBuf[0] == 0 || prop0 != 9)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_5A7F80(thread, child);
				if (thread->HasSavedCallStack())
					return;
			}
			else
			{
				uint32_t prop1 = 0;
				PollWord_869E80(child, 1, prop1);
				if (prop1 != 0)
				{
					uint32_t prop1b = 0;
					PollWord_869E80(child, 1, prop1b);
					if (prop1b == 1 || prop1b == 5)
					{
						uint32_t prop1c = 0;
						PollWord_869E80(child, 1, prop1c);
						if (prop1c == 5)
						{
							child->_86B4B0(6);
							SetParamWord(ParamNode(ScriptThread::CurrentScriptNode, 0x18) ? ScriptThread::CurrentScriptNode : nullptr, 0x20, (uint32_t)(uintptr_t)child);
							uint32_t prop9 = 0;
							PollWord_869E80(child, 9, prop9);
							if (prop9 == 0)
							{
								child->_86B4B0(0xf0);
								uint32_t dummy = 1;
								PollWord_86A6A0(child, 0xa73, dummy);
							}
						}
						float pos[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
						{
							Vector4f wp;
							wp.x = wp.y = wp.z = wp.a = 0.0f;
							child->GetWorldPos(wp);
							pos[0] = wp.x;
							pos[1] = wp.y;
							pos[2] = wp.z;
						}
						int posBuf[3] = { (int)*(const uint32_t*)&pos[0], (int)*(const uint32_t*)&pos[1], (int)*(const uint32_t*)&pos[2] };
						child->SetWorldPos(posBuf);
						if (thread->HasSavedCallStack())
							return;
						child->_86B4B0(4);
						{
							DataType* const listType = (DataType*)GlobalScriptsArray[65];
							if (listType)
							{
								uint32_t elemWord = (uint32_t)(uintptr_t)child;
								uint32_t listWord = ParamWord(ScriptThread::CurrentScriptNode, 0x18);
								int* pp[2] = { (int*)&elemWord, (int*)&listWord };
								listType->PerformOperation(9, pp);
							}
						}
						{
							int slot = (int)(uintptr_t)child;
							Node* const savedNode = ScriptThread::CurrentScriptNode;
							ScriptThread::CurrentScriptNode = CommonScriptNode;
							Helper_62E140(thread, &slot);
							ScriptThread::CurrentScriptNode = savedNode;
						}
						if (thread->HasSavedCallStack())
							return;
						uint32_t prop1d = 0;
						PollWord_869E80(child, 1, prop1d);
						if (prop1d == 1)
						{
							Node* const thisNode = ScriptThread::CurrentScriptNode;
							if (ParamWord(thisNode, 0x10) == 0)
							{
								thisNode->_86B4B0(2);
								SetParamWord(thisNode, 0x10, (uint32_t)(uintptr_t)child);
							}
							else if (ParamWord(thisNode, 0x1c) == 0)
							{
								thisNode->_86B4B0(5);
								SetParamWord(thisNode, 0x1c, (uint32_t)(uintptr_t)child);
							}
						}
					}
					ScriptThread::CurrentScriptNode = node;
					Helper_5A7F80(thread, child);
					if (thread->HasSavedCallStack())
						return;
				}
				else if (child == ScriptThread::CurrentScriptNode)
				{
					ScriptThread::CurrentScriptNode = node;
					Helper_5A7F80(thread, child);
					if (thread->HasSavedCallStack())
						return;
				}
			}
			node = child->m_NextSibling;
		}
	}

	//  Purpose: Hamilton quaternion product a * b
	//  (bird_aictrl QuatMul copy): used by Helper_5A8EE0's
	//  conjugate-world-orient rotations.
	static void QuatMul(const float* a, const float* b, float* out)
	{
		const float x1 = a[0], y1 = a[1], z1 = a[2], w1 = a[3];
		const float x2 = b[0], y2 = b[1], z2 = b[2], w2 = b[3];
		out[0] = w1 * x2 + x1 * w2 + y1 * z2 - z1 * y2;
		out[1] = w1 * y2 - x1 * z2 + y1 * w2 + z1 * x2;
		out[2] = w1 * z2 + x1 * y2 - y1 * x2 + z1 * w2;
		out[3] = w1 * w2 - x1 * x2 - y1 * y2 - z1 * z2;
	}

	//  Purpose: spawn/activation cascade @0x5A8B30 (cdecl
	//  (thread, 0)): Helper_5A1EC0(1), marker 0xA,
	//  params[0x30] = 0. Byte+0x64 set path: Cache270
	//  params[0x0C] == 0 or word+0x9C bit3 -> (word+0x98
	//  bit4 clear and params[0x34] == 0) or word+0x58
	//  bits8-12 == 0x12 base Helper_5A6B70 (out flag ->
	//  Helper_5A1F10(1)); else Helper_5A6760. Then
	//  Helper_5A5620; Helper_5A2800 when unflagged;
	//  Helper_62E1B0({params14/50 word, 4}) under Common;
	//  per Common params[0x16C] count op11 assigns over
	//  params[0x14] params[0x6C] holder list (markers 2);
	//  SendScript(-7) to params14/68node pair; Helper_
	//  62E110 on params[0x90] node; sends -11/-2/-5 to
	//  params14/68node; Helper_5A79E0; Trigger 0x11E on
	//  this node; user-type |0x40 + params[0x28] params
	//  [0x0C] = 1 (marker 1); Helper_5A23B0 ->
	//  word+0x88, Helper_5A2630 -> word+0x8C;
	//  SetOpacity(1.0) (@0x4A5BA0 on Character cast),
	//  ForceLodCalculation.
	static void Helper_5A8B30(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		Helper_5A1EC0(node, 1);
		node->_86B4B0(10);
		bool flagged = false;
		SetParamWord(node, 0x30, 0);
		if ((*(const uint8_t*)((const char*)node + 0x64) & 1) != 0)
		{
			const bool cache270Zero = ParamWord(ParamNode(CacheScriptNode, 0x270), 0xc) == 0;
			const bool bit9c3 = ((NodeWordVal(node, 0x9c) >> 3) & 1) != 0;
			if (cache270Zero || bit9c3)
			{
				const bool bit98_4 = ((NodeWordVal(node, 0x98) >> 4) & 1) != 0;
				if ((!bit98_4 && ParamWord(node, 0x34) == 0) ||
				    (NodeWordVal(node, 0x58) & 0x1f00) == 0x1200)
				{
					int outFlag = 0;
					Helper_5A6B70(thread, &outFlag);
					if (outFlag != 0)
					{
						flagged = true;
						Helper_5A1F10(node, 1);
					}
					goto AfterSpawnPick;
				}
			}
			else
			{
				Helper_5A6760(thread);
				if (thread->HasSavedCallStack())
					return;
			}
			flagged = true;
		}
	AfterSpawnPick:
		Helper_5A5620(thread);
		if (thread->HasSavedCallStack())
			return;
		if (!flagged)
		{
			Helper_5A2800(thread);
			if (thread->HasSavedCallStack())
				return;
		}
		{
			uint32_t pair[2] = { ParamWord(ParamNode(node, 0x14), 0x50), 4 };
			Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(pair);
			ScriptThread::CurrentScriptNode = savedNode;
		}
		if (thread->HasSavedCallStack())
			return;
		{
			const int count16c = (int)ParamWord(CommonScriptNode, 0x16c);
			Node* const holder6c = ParamNode(ParamNode(node, 0x14), 0x6c);
			for (int i = 0; i < count16c; ++i)
			{
				if (holder6c)
					holder6c->_86B4B0(2);
				uint32_t listWord = ParamWord(holder6c, 0x14);
				int opBuf[3] = { i, 0, (int)listWord };
				listWord = *(const uint32_t*)(uintptr_t)(listWord + 4);
				DataType* const listType = (DataType*)GlobalScriptsArray[216];
				if (listType)
				{
					int idxCopy = i;
					uint32_t elemWord = ListElemWord(ParamWord(holder6c, 0x14), i);
					int* pp[2] = { &idxCopy, (int*)&elemWord };
					listType->PerformOperation(11, pp);
				}
				if (holder6c)
					holder6c->_86B4B0(2);
				int secondBuf[2] = { (int)ListElemWord(ParamWord(holder6c, 0x14), i), i };
				if (listType)
				{
					int* pp[2] = { &secondBuf[1], &secondBuf[0] };
					listType->PerformOperation(11, pp);
				}
			}
		}
		SendScript_869E60(ParamNode(ParamNode(node, 0x14), 0x68), -7, nullptr);
		if (thread->HasSavedCallStack())
			return;
		if (Node* const holder28 = ParamNode(ParamNode(node, 0x14), 0x28))
		{
			int slot = (int)(uintptr_t)holder28;
			Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
			ScriptThread::CurrentScriptNode = savedNode;
			if (thread->HasSavedCallStack())
				return;
		}
		SendScript_869E60(ParamNode(node, 0x14), -11, nullptr);
		if (thread->HasSavedCallStack())
			return;
		SendScript_869E60(ParamNode(node, 0x14), -2, nullptr);
		if (thread->HasSavedCallStack())
			return;
		SendScript_869E60(ParamNode(node, 0x14), -5, nullptr);
		if (thread->HasSavedCallStack())
			return;
		Helper_5A79E0(thread);
		if (thread->HasSavedCallStack())
			return;
		node->TriggerGlobalScript(0x11e, nullptr);
		if (thread->HasSavedCallStack())
			return;
		if (Node* const holder28 = ParamNode(ParamNode(node, 0x14), 0x28))
		{
			node->SetUserType(node->GetUserType() | 0x40);
			holder28->_86B4B0(1);
			SetParamWord(holder28, 0xc, 1);
		}
		{
			float spd = 0.0f;
			Helper_5A23B0(thread, &spd);
			uint32_t bits;
			std::memcpy(&bits, &spd, sizeof(bits));
			NodeWord(node, 0x88) = bits;
		}
		if (thread->HasSavedCallStack())
			return;
		{
			float spd = 0.0f;
			Helper_5A2630(thread, &spd);
			uint32_t bits;
			std::memcpy(&bits, &spd, sizeof(bits));
			NodeWord(node, 0x8c) = bits;
		}
		if (thread->HasSavedCallStack())
			return;
		((Character*)node)->SetOpacity(1.0f);
		node->ForceLodCalculation();
	}

	//  Purpose: full activation @0x5A8EE0 (cdecl (thread,
	//  0)); called from State_5AA930: params[0x14] null ->
	//  Helper_5A18E0(0) return. Helper_5A1970(1), user-type
	//  & ~0x80; Cache254 params[0x7C]/[0x8C] gate runs
	//  list216 op11 assign (count-1, 0xC, params[0x84]
	//  word) with markers 0x1C; Helper_5A65E0 +
	//  Helper_5A8B30 (saved bails); AddProperty(7,
	//  {node name ptr}) (@0x489EA0) on params[0x14];
	//  SendScript(-18, {Cache254/40 params[0x08] != 0 ?
	//  0.0f : 0.3f}) to params14/40node; graft offsets:
	//  GetPos(params14/50) with y = params[0x10C] + 1.07
	//  -> SetPos same node; GetPos/SetPos on params14/7C;
	//  SendScript(-20, {this node}) to params14/48;
	//  ForceLodCalculation; Trigger 0x242 ({this node}) on
	//  params14/58; params[0x2C] block (markers 0x13/0x2A/
	//  0x33/0x29/0x2C writes on params14/68node, Convert-
	//  FromWorldSpace (@0x88C960) of its [0xA4..]/[0xD0..]
	//  triples into [0x174..]/[0x180..] (markers 0x2F/0x30),
	//  conjugate-world-orient quat products into [0x18C..]
	//  (marker 0x31) and [0x19C..] (marker 0x32));
	//  marker 0x2A, params14 params[0xB8] = 1,
	//  SendScript(-9, {0.0f}) to params14/48. Tail:
	//  word+0x6C tier 5 sets params14/68 params[0x88] = 1
	//  (marker 0x13), SendScript(-6, {params[0x14]}) to
	//  Cache26C node, SendScript(-7, {params[0x14], tier9
	//  flag}) to Cache27C node by LOD distance < 50,
	//  _86A250(0x44, null) on params14/68 params[0x1F0]
	//  node, IgnoreNode chain on params[0x5C] params[0x20]
	//  node, Helper_62E110/Trigger 0x2FA/0x320 funnel with
	//  SendScript(-14) and Helper_62E180({node, 5}).
	static void Helper_5A8EE0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		Node* const param14Node = ParamNode(node, 0x14);
		if (!param14Node)
		{
			Helper_5A18E0(node, 0);
			return;
		}
		Helper_5A1970(node, 1);
		node->SetUserType(node->GetUserType() & ~0x80);
		{
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			const float f7c = ParamFloat(cache254, 0x7c);
			if (f7c != 0.0f && ParamWord(cache254, 0x8c) == 0)
			{
				const uint32_t word84 = ParamWord(cache254, 0x84);
				Node* const holder254 = ParamNode(CacheScriptNode, 0x254);
				if (holder254)
					holder254->_86B4B0(0x1c);
				Node* const holder254b = ParamNode(CacheScriptNode, 0x254);
				if (holder254b)
					holder254b->_86B4B0(0x1c);
				DataType* const listType = (DataType*)GlobalScriptsArray[216];
				if (listType)
				{
					int idxVal = (int)(ParamWord(cache254, 0x84) / 1) - 1;
					uint32_t listWord = ParamWord(cache254, 0x84);
					int* pp[3] = { &idxVal, (int*)"\f", (int*)&listWord };
					//  Native op11 args are {count-1, 0xC,
					//  listWord}; the middle word is the
					//  constant 12 (stack slot).
					int twelve = 0xc;
					int* pp2[3] = { &idxVal, &twelve, (int*)&listWord };
					(void)pp;
					listType->PerformOperation(11, pp2);
				}
				(void)word84;
			}
		}
		Helper_5A65E0(thread);
		if (thread->HasSavedCallStack())
			return;
		Helper_5A8B30(thread);
		if (thread->HasSavedCallStack())
			return;
		{
			uint32_t nameWord = (uint32_t)(uintptr_t)node->GetName();
			if (param14Node->m_ScriptEntity && param14Node->m_ScriptEntity->Script)
				param14Node->m_ScriptEntity->Script->AddProperty(param14Node, 7, (const int*)&nameWord);
		}
		{
			Node* const cache254_40 = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40);
			float f = ParamFloat(cache254_40, 0x8) == 0.0f ? 0.3f : 0.0f;
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -18, &f);
		}
		if (thread->HasSavedCallStack())
			return;
		{
			Node* const node50 = ParamNode(param14Node, 0x50);
			if (node50)
			{
				Vector4f pos;
				pos.x = pos.y = pos.z = pos.a = 0.0f;
				node50->GetPos(pos);
				pos.y = ParamFloat(param14Node, 0x10c) + 1.07f;
				node50->SetPos(pos);
			}
			Node* const node14_7c = ParamNode(param14Node, 0x7c);
			if (node14_7c)
			{
				Vector4f pos;
				pos.x = pos.y = pos.z = pos.a = 0.0f;
				node14_7c->GetPos(pos);
				node14_7c->SetPos(pos);
			}
		}
		{
			uint32_t selfWord = (uint32_t)(uintptr_t)node;
			SendScript_869E60(ParamNode(param14Node, 0x48), -20, &selfWord);
		}
		if (thread->HasSavedCallStack())
			return;
		node->ForceLodCalculation();
		if (thread->HasSavedCallStack())
			return;
		{
			uint32_t selfWord = (uint32_t)(uintptr_t)node;
			Node* const param58 = ParamNode(param14Node, 0x58);
			if (param58)
				param58->TriggerGlobalScript(0x242, &selfWord);
		}
		if (thread->HasSavedCallStack())
			return;
		if (ParamWord(node, 0x2c) != 0 && ((NodeWordVal(node, 0x6c) & 0x7c) != 0x20))
		{
			Node* const node68 = ParamNode(param14Node, 0x68);
			if (node68)
				node68->_86B4B0(0x13);
			SetParamWord(node68, 0x88, 0);
			if (ParamWord(node, 0x2c) == 0)
			{
				Node* const node68b = ParamNode(param14Node, 0x68);
				if (node68b)
					node68b->_86B4B0(0x2c);
				SetParamWord(node68b, 0x154, 1);
			}
			else
			{
				Node* const node68c = ParamNode(param14Node, 0x68);
				if (node68c)
					node68c->_86B4B0(0x2a);
				SetParamWord(node68c, 0x144, ParamWord(node, 0x2c));
				Node* const node68d = ParamNode(param14Node, 0x68);
				if (node68d)
					node68d->_86B4B0(0x33);
				SetParamWord(node68d, 0x1ac, 0);
				Node* const node68e = ParamNode(param14Node, 0x68);
				if (node68e)
					node68e->_86B4B0(0x29);
				SetParamWord(node68e, 0x140, ParamWord(node, 0x2c));
				Node* const node68f = ParamNode(param14Node, 0x68);
				if (node68f)
					node68f->_86B4B0(0x2c);
				SetParamWord(node68f, 0x154, 0);
			}
			if (ParamWord(node, 0x2c) != 0)
			{
				auto convertStore = [&](const int srcOff, const int markerVal, const int dstOff) {
					Node* const target68 = ParamNode(param14Node, 0x68);
					Vector4f inVec;
					inVec.x = ParamFloat(target68, srcOff);
					inVec.y = ParamFloat(target68, srcOff + 4);
					inVec.z = ParamFloat(target68, srcOff + 8);
					inVec.a = 0.0f;
					Vector4f outVec;
					outVec.x = outVec.y = outVec.z = outVec.a = 0.0f;
					if (target68)
						target68->ConvertFromWorldSpace(outVec, inVec);
					if (target68)
						target68->_86B4B0((uint32_t)markerVal);
					SetParamFloat(target68, dstOff, outVec.x);
					SetParamFloat(target68, dstOff + 4, outVec.y);
					SetParamFloat(target68, dstOff + 8, outVec.z);
				};
				convertStore(0xa4, 0x2f, 0x174);
				if (thread->HasSavedCallStack())
					return;
				convertStore(0xd0, 0x30, 0x180);
				if (thread->HasSavedCallStack())
					return;
				auto quatBlock = [&](const int srcOff, const int markerVal, const int dstOff) {
					Node* const target68 = ParamNode(param14Node, 0x68);
					float stored[4] = {
						ParamFloat(target68, srcOff),
						ParamFloat(target68, srcOff + 4),
						ParamFloat(target68, srcOff + 8),
						ParamFloat(target68, srcOff + 12),
					};
					float worldQ[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
					if (target68)
						target68->GetWorldOrient((int*)worldQ);
					float conjQ[4] = { -worldQ[0], -worldQ[1], -worldQ[2], worldQ[3] };
					float result[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
					QuatMul(conjQ, stored, result);
					if (target68)
						target68->_86B4B0((uint32_t)markerVal);
					SetParamFloat(target68, dstOff, result[0]);
					SetParamFloat(target68, dstOff + 4, result[1]);
					SetParamFloat(target68, dstOff + 8, result[2]);
					SetParamFloat(target68, dstOff + 12, result[3]);
				};
				quatBlock(0xb0, 0x31, 0x18c);
				if (thread->HasSavedCallStack())
					return;
				quatBlock(0xdc, 0x32, 0x19c);
				if (thread->HasSavedCallStack())
					return;
			}
			param14Node->_86B4B0(0x2a);
			SetParamWord(param14Node, 0xb8, 1);
			{
				float zero = 0.0f;
				SendScript_869E60(ParamNode(param14Node, 0x48), -9, &zero);
			}
			if (thread->HasSavedCallStack())
				return;
		}
		{
			Node* const node68 = ParamNode(param14Node, 0x68);
			if (node68)
				node68->_86B4B0(0x13);
			SetParamWord(node68, 0x88, 1);
		}
		{
			uint32_t bufv = ParamWord(node, 0x14);
			SendScript_869E60(ParamNode(CacheScriptNode, 0x26c), -6, &bufv);
		}
		if (thread->HasSavedCallStack())
			return;
		{
			Node* const cache27c = ParamNode(CacheScriptNode, 0x27c);
			const float lodDist = node->GetLodDistance();
			const int mode96 = *(const uint8_t*)((const char*)node + 0x96) & 0x3f;
			const uint32_t word14 = ParamWord(node, 0x14);
			float bufv[2] = { *(const float*)&word14, (mode96 == 9 && lodDist < 50.0f) ? 1.0f : 0.0f };
			SendScript_869E60(cache27c, -7, bufv);
		}
		if (thread->HasSavedCallStack())
			return;
		if (Node* const target1f0 = ParamNode(ParamNode(param14Node, 0x68), 0x1f0))
			target1f0->_86A250(0x44, nullptr);
		if (thread->HasSavedCallStack())
			return;
		Node* const node5c = ParamNode(node, 0x5c);
		if (!node5c)
		{
			node->RemoveIgnoreNode(nullptr);
			return;
		}
		Node* const ignoreTarget = ParamNode(node5c, 0x20);
		if (!ignoreTarget)
			return;
		{
			uint32_t bufv = ParamWord(node, 0x14);
			ignoreTarget->IgnoreNode(&bufv);
		}
		if (thread->HasSavedCallStack())
			return;
		ignoreTarget->IgnoreNode(nullptr);
		if (thread->HasSavedCallStack())
			return;
		{
			const uint32_t mode9c = NodeWordVal(node, 0x9c) & 7;
			uint32_t prop38 = 0;
			if (mode9c != 0)
				PollWord_869E80(node5c, 0x38, prop38);
			if (mode9c != 0 && prop38 != 0)
			{
				int slot = (int)(uintptr_t)node;
				Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, &slot);
				ScriptThread::CurrentScriptNode = node;
				if (thread->HasSavedCallStack())
					return;
				float pos[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
				{
					Vector4f wp;
					wp.x = wp.y = wp.z = wp.a = 0.0f;
					node->GetWorldPos(wp);
					pos[0] = wp.x;
					pos[1] = wp.y;
					pos[2] = wp.z;
				}
				if (thread->HasSavedCallStack())
					return;
				{
					int posBuf[3] = { (int)*(const uint32_t*)&pos[0], (int)*(const uint32_t*)&pos[1], (int)*(const uint32_t*)&pos[2] };
					node->SetWorldPos(posBuf);
				}
				if (thread->HasSavedCallStack())
					return;
				pos[1] = pos[1] + 1.2f;
				{
					int posBuf[3] = { (int)*(const uint32_t*)&pos[0], (int)*(const uint32_t*)&pos[1], (int)*(const uint32_t*)&pos[2] };
					node->SetWorldPos(posBuf);
				}
				if (thread->HasSavedCallStack())
					return;
				{
					uint32_t bufv = ParamWord(node, 0x14);
					node->TriggerGlobalScript(800, &bufv);
				}
				if (thread->HasSavedCallStack())
					return;
				{
					float f = *(const float*)&prop38;
					SendScript_869E60(ParamNode(param14Node, 0x48), -22, &f);
				}
				return;
			}
		}
		{
			int slot = (int)(uintptr_t)node;
			Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
			ScriptThread::CurrentScriptNode = node;
		}
		if (thread->HasSavedCallStack())
			return;
		{
			Node* const node58 = ParamNode(param14Node, 0x58);
			if (node58)
				node58->TriggerGlobalScript(0x2fa, nullptr);
		}
		if (thread->HasSavedCallStack())
			return;
		uint32_t mode9c = NodeWordVal(node, 0x9c) & 7;
		if (ParamNode(node5c, 0x20) == ParamNode(ParamNode(CacheScriptNode, 600), 0x24))
		{
			Node* const node4c = ParamNode(ParamNode(node5c, 0x20), 0x4c);
			uint32_t bufv = (uint32_t)(uintptr_t)node;
			SendScript_869E60(node4c, -14, &bufv);
			if (bufv != 0)
			{
				node->_86B4B0(6);
				uint32_t p0e = 0;
				PollWord_869E80(node4c, 0xe, p0e);
				if (p0e != 0)
					goto Lab04C;
			}
			mode9c = mode9c + 1;
		}
	Lab04C:
		{
			const uint32_t ignoreWord = (uint32_t)(uintptr_t)ignoreTarget;
			float bufv[2] = { *(const float*)&ignoreWord, (float)mode9c };
			SendScript_869E60(ParamNode(param14Node, 0x48), -14, bufv);
		}
		if (!thread->HasSavedCallStack() && ParamNode(ignoreTarget, 0xac))
		{
			uint32_t pair[2] = { (uint32_t)(uintptr_t)ParamNode(ignoreTarget, 0xac), 5 };
			Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(pair);
			ScriptThread::CurrentScriptNode = savedNode;
		}
	}

	//  Purpose: spawn init cascade @0x5AA110 (cdecl
	//  (thread, 0)); called from State_5AA910: two list216
	//  storages ReturnNew'd (@0x4C8A50), SetLodThreshold
	//  (0.1), SetFadeThreshold (0.01) x2 on this node,
	//  user-type |0x1000 and |0x80, Helper_62E180({node,
	//  2}) under Common; Helper_5A1970(0), marker 3,
	//  params[0x14] = 0, Helper_5A18E0(0), Helper_5A2350
	//  -> Helper_5A19F0; byte+0x64 bit0 -> Helper_5A1920
	//  (2); GetWorldPos/GetWorldOrient snapshots (saved
	//  bails); Helper_5A1FC0/5A1F60(word+0x58 bits3-7),
	//  Helper_5A1A90(0); scene FindNode_Impl (named by
	//  params[0x68] char*) -> params[0x2C] (marker 9);
	//  word+0x6C tier 7 -> Helper_5A1B30(0); params[0x10]/
	//  [0x1C] = 0 (markers 2/5); op3 clear params[0x18]
	//  list; Helper_5A7F80 child walk from parent word;
	//  two params[0x18] list passes (prop 0xAF2-gated
	//  list216 op9 appends of word+0x114 subtype indices,
	//  op7 index-of + op11 assign +1); any entry > 1
	//  keeps params[0x1C] (marker 0x15 -> params[0x5C] = 0)
	//  else params[0x1C] = 0 (marker 5); Cache470 gated
	//  Helper_5A23B0 speed * prop 0x619 (or *100) ->
	//  Helper_5A1AB0; Helper_5A1D50(0), prop-0 poll
	//  product when HasPropertyId Cache[0x150], and
	//  100.0f when word+0x90 == 0 and tier bits == 0x10;
	//  both list216 storages Deleted (@0x8718D0).
	static void Helper_5AA110(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		uint32_t listA = 0;
		uint32_t listB = 0;
		if (type216)
		{
			type216->ReturnNew(&listA);
			type216->ReturnNew(&listB);
		}
		node->SetLodThreshold(0.1f);
		node->SetFadeThreshold(0.01f);
		node->SetFadeThreshold(0.01f);
		node->SetUserType(node->GetUserType() | 0x1000);
		node->SetUserType(node->GetUserType() | 0x80);
		{
			uint32_t pair[2] = { (uint32_t)(uintptr_t)node, 2 };
			Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(pair);
			ScriptThread::CurrentScriptNode = savedNode;
		}
		if (thread->HasSavedCallStack())
			goto LabDeleteLists;
		Helper_5A1970(node, 0);
		node->_86B4B0(3);
		SetParamWord(node, 0x14, 0);
		Helper_5A18E0(node, 0);
		{
			int outF = 0;
			Helper_5A2350(thread, &outF);
			Helper_5A19F0(node, outF);
		}
		if (thread->HasSavedCallStack())
			goto LabDeleteLists;
		if ((*(const uint8_t*)((const char*)node + 0x64) & 1) != 0)
			Helper_5A1920(node, 2);
		{
			float pos[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			Vector4f wp;
			wp.x = wp.y = wp.z = wp.a = 0.0f;
			node->GetWorldPos(wp);
			pos[0] = wp.x;
			pos[1] = wp.y;
			pos[2] = wp.z;
		}
		if (thread->HasSavedCallStack())
			goto LabDeleteLists;
		{
			float quat[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			node->GetWorldOrient((int*)quat);
		}
		if (thread->HasSavedCallStack())
			goto LabDeleteLists;
		Helper_5A1FC0(node, (int)((NodeWordVal(node, 0x58) >> 3) & 0x1f));
		Helper_5A1F60(node, (int)((NodeWordVal(node, 0x58) >> 3) & 0x1f));
		Helper_5A1A90(node, 0.0f);
		{
			Node* const sceneNode = (Node*)node->GetScene();
			//  Port guard: the authoring VM stores a name string pointer
			//  in params+0x68, but this port has no VM setup for it, so
			//  the word is a serialized scalar (observed 0xffffff), which
			//  crashed Node::FindNode as a char* during Scene::Start.
			//  Only run the lookup when the word is a plausible string
			//  pointer.
			const uint32_t nameWord = ParamWord(node, 0x68);
			int args[2] = { 0, (int)nameWord };
			//  Validate without dereferencing unmapped words: the
			//  pointer must land in a readable mapping (cached
			//  /proc/self/maps ranges on Linux) and start printable.
			const bool plausibleName = [&]() -> bool {
				if (nameWord < 0x1000000 || (nameWord & 3) != 0)
					return false;
#ifdef PLATFORM_LINUX
				static bool rangesLoaded = false;
				static std::vector<std::pair<uintptr_t, uintptr_t>> readableRanges;
				if (!rangesLoaded)
				{
					rangesLoaded = true;
					if (FILE* maps = std::fopen("/proc/self/maps", "r"))
					{
						char line[512];
						while (std::fgets(line, sizeof(line), maps))
						{
							unsigned long start = 0, end = 0;
							char perms[8] = {};
							if (std::sscanf(line, "%lx-%lx %7s", &start, &end, perms) == 3 && perms[0] == 'r')
								readableRanges.emplace_back((uintptr_t)start, (uintptr_t)end);
						}
						std::fclose(maps);
					}
				}
				bool mapped = false;
				for (const auto& range : readableRanges)
					if ((uintptr_t)nameWord >= range.first && (uintptr_t)nameWord < range.second)
					{
						mapped = true;
						break;
					}
				if (!mapped)
					return false;
#endif
				const unsigned char* const name = reinterpret_cast<const unsigned char*>((uintptr_t)nameWord);
				return name[0] >= 0x20 && name[0] < 0x7f;
			}();
			if (sceneNode && plausibleName)
				sceneNode->FindNode_Impl(args);
			node->_86B4B0(9);
			SetParamWord(node, 0x2c, (uint32_t)args[0]);
		}
		if (thread->HasSavedCallStack())
			goto LabDeleteLists;
		if (((NodeWordVal(node, 0x6c) >> 2) & 0x1f) == 7)
			Helper_5A1B30(node, 0);
		node->_86B4B0(2);
		SetParamWord(node, 0x10, 0);
		node->_86B4B0(5);
		SetParamWord(node, 0x1c, 0);
		node->_86B4B0(4);
		{
			uint32_t word = ParamWord(node, 0x18);
			if (type216)
			{
				int* pp[1] = { (int*)&word };
				type216->PerformOperation(3, pp);
			}
		}
		Helper_5A7F80(thread, (Node*)(uintptr_t)ParamWord(node, 0x40));
		if (thread->HasSavedCallStack())
			goto LabDeleteLists;
		for (int index = -1; ; )
		{
			node->_86B4B0(4);
			index = index + 1;
			const int count = ListCountWord(ParamWord(node, 0x18));
			if (!(index < count))
				break;
			Node* const elem = ListElemNode(ParamWord(node, 0x18), index);
			uint32_t p1 = 0;
			PollWord_869E80(elem, 1, p1);
			if (p1 == 1)
			{
				if (elem)
					elem->_86B4B0(0xcf);
				const int subType = (int)((NodeWordVal(elem, 0x114) >> 3) & 0x1f);
				float pf = 0.0f;
				PollFloat_86A6A0(elem, 0xaf2, pf);
				if (pf != 0.0f)
				{
					if (type216)
					{
						uint32_t v = (uint32_t)subType;
						int* pp[2] = { (int*)&v, (int*)&listB };
						type216->PerformOperation(9, pp);
						uint32_t zero = 0;
						uint32_t listCopy = listA;
						int* pp2[2] = { (int*)&zero, (int*)&listCopy };
						type216->PerformOperation(9, pp2);
					}
				}
			}
		}
		for (int index = -1; ; )
		{
			node->_86B4B0(4);
			index = index + 1;
			const int count = ListCountWord(ParamWord(node, 0x18));
			if (!(index < count))
				break;
			Node* const elem = ListElemNode(ParamWord(node, 0x18), index);
			uint32_t p1 = 0;
			PollWord_869E80(elem, 1, p1);
			if (p1 == 1)
			{
				const int subType = (int)((NodeWordVal(elem, 0x114) >> 3) & 0x1f);
				int foundIndex = subType;
				if (type216)
				{
					int* pp[2] = { &foundIndex, (int*)&listB };
					type216->PerformOperation(7, pp);
				}
				if (foundIndex >= 0)
				{
					const int newVal = (int)ListElemWord(listA, foundIndex) + 1;
					if (type216)
					{
						int idxCopy = foundIndex;
						int valCopy = newVal;
						uint32_t listCopy = listA;
						int* pp[3] = { &idxCopy, &valCopy, (int*)&listCopy };
						type216->PerformOperation(11, pp);
					}
				}
			}
		}
		{
			bool anyBig = false;
			const int countA = ListCountWord(listA);
			for (int i = 0; i < countA; ++i)
			{
				if ((int)ListElemWord(listA, i) > 1)
					anyBig = true;
			}
			if (!anyBig)
			{
				node->_86B4B0(5);
				SetParamWord(node, 0x1c, 0);
			}
			else
			{
				node->_86B4B0(0x15);
				SetParamWord(node, 0x5c, 0);
				Node* const cache470 = ParamNode(CacheScriptNode, 0x470);
				if (cache470)
					cache470->_86B4B0(0xfc);
				const int idx58 = (int)((NodeWordVal(node, 0x58) >> 3) & 0x1f);
				float speed = 0.0f;
				Helper_5A23B0(thread, &speed);
				float factor = 0.0f;
				if (ListElemWord(ParamWord(CacheScriptNode, 0x470), idx58) == 0)
					factor = speed * 100.0f;
				else
				{
					if (cache470)
						cache470->_86B4B0(0xfc);
					float p619 = 0.0f;
					PollFloat_86A6A0(cache470, 0x619, p619);
					Helper_5A23B0(thread, &speed);
					factor = speed * p619;
				}
				Helper_5A1AB0(node, factor);
				if (!thread->HasSavedCallStack())
				{
					Helper_5A1D50(node, 0.0f);
					if (ParamWord(node, 0x44) != 0)
					{
						int hasBuf[2] = { 0, (int)ParamWord(CacheScriptNode, 0x150) };
						if (node->m_ScriptEntity)
							node->HasPropertyId(hasBuf);
						if (hasBuf[0] != 0)
						{
							float f1 = 0.0f;
							float f2 = 0.0f;
							PollFloat_869E80(node, 0, f1);
							PollFloat_869E80(node, 0, f2);
							Helper_5A1D50(node, f1 * f2);
						}
					}
					if (NodeFloat(node, 0x90) == 0.0f &&
					    ((NodeWordVal(node, 0x6c) & 0x7c) == 0x10))
						Helper_5A1D50(node, 100.0f);
				}
			}
		}
	LabDeleteLists:
		if (type216)
		{
			type216->Delete((char*)&listA);
			type216->Delete((char*)&listB);
		}
	}
	static void PollFloat_869E80(Node* node, uint32_t propertyIndex, float& out)
	{
		out = 0.0f;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Handler native @0x5A3100 (field_60; thread handler
	//  for methods 0x105/0x13A/0x13C/0x144/0x161/0x1A0/
	//  0x303/0x335): state 0 adjusts 6 stack words
	//  (@0x48E6A0) then parks; states 1/2 gate on 2
	//  (@0x48E8F0: -1 pop tail (stack -= 6, pop
	//  @0x48E470), 1 stays, else parks); park = state 1,
	//  Sleeping set / SleepRealTime clear, scene-time
	//  read, deadline -1. Other states take the pop tail.
	static void Handler_5A3100(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 6; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state == 0)
			thread->AdjustStackSize(6);
		else if (state == 1 || state == 2)
		{
			bool parked = false;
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
				parked = true;
			}
			(void)parked;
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

	//  Handler native @0x5A3760 (1 registered local,
	//  tINTEGER): state 0 adjusts 1 stack word and zeroes
	//  slot 0; every path decrements the stack size by 1
	//  and pops the callstack (@0x48E470).
	static void Handler_5A3760(ScriptThread* thread)
	{
		if (thread->CurrentStackState() == 0)
		{
			thread->AdjustStackSize(1);
			thread->CurrentLocalSlot(0) = 0;
		}
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Handler native @0x5A37A0 (thread handler for
	//  methods 0xD7/0x17A/0x195/0x19F/0x1A0/0x233/0x238/
	//  0x242/0x300): jump table @0x5A398C, states 0..8.
	//  State 0 adjusts 3 stack words (@0x48E6A0); word+0x94
	//  bit22 sends -4 {node, 10, 10.0f} (@0x869E60) to the
	//  Cache254 params[0x50] node, gate 1. Word+0x98 bit4
	//  sends -4 {node, 13, 10.0f} similarly, gate 2.
	//  Gates: state1=1, state2=2, states3/4=4, states5/6=6,
	//  states7/8=8 (@0x48E8F0: -1 pop tail (stack -= 3,
	//  pop), 1 stays). Shared tail: params[0x5C] set ->
	//  user-type |0x80 (state 3) when its params[0x20] is
	//  set else & ~0x80 (state 5), then frame-wait tail;
	//  params[0x5C] null -> state 7, SetSleepTime(-1.0f).
	static void Handler_5A37A0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 3; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 8)
		{
			popTail();
			return;
		}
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
		if (state == 0)
		{
			thread->AdjustStackSize(3);
			if (((NodeWordVal(node, 0x94) >> 22) & 1) != 0)
			{
				Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
				uint32_t buf[3] = { (uint32_t)(uintptr_t)node, 10 };
				float ten = 10.0f;
				std::memcpy(&buf[2], &ten, sizeof(float));
				SendScript_869E60(target, -4, buf);
			}
			if (!gate(1))
				return;
			goto Lab38E1;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Lab38E1;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Lab38E1;
		}
		if (state == 3 || state == 4)
		{
			if (!gate(4))
				return;
			goto Lab38E1;
		}
		if (state == 5 || state == 6)
		{
			if (!gate(6))
				return;
			goto Lab38E1;
		}
		if (state == 7 || state == 8)
		{
			if (!gate(8))
				return;
			goto Lab38E1;
		}
	Lab38E1:
		if (ParamWord(node, 0x5c) != 0)
		{
			Node* const target = ParamNode(node, 0x5c);
			if (ParamWord(target, 0x20) != 0)
			{
				node->SetUserType(node->GetUserType() | 0x80);
				thread->SetCurrentStackState(3);
			}
			else
			{
				node->SetUserType(node->GetUserType() & ~0x80);
				thread->SetCurrentStackState(5);
			}
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
		thread->SetCurrentStackState(7);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Handler native @0x5A4280 (thread handler for the
	//  gameplay methods): jump table @0x5A4780, states
	//  0..0x12. State 0 adjusts 7 stack words (@0x48E6A0),
	//  zeroes slot 2, Helper_5A1970(0), float word+0x54 > 0
	//  sends -4 {node, 0, value} to Cache254 params[0x50]
	//  (gate 1). Shared LAB_5A433D: SendScript(-12) to
	//  params14 params[0x68] node, gate 2, state 3 +
	//  frame-wait tail. Gates chain 4/6/7/8/9/0x10/0x12/
	//  0xA/0xB/0xC/0xD/0xE with Helper_5A2020/5A2080 clears
	//  + Trigger 0x19F/0x17A/0x233, StoreMethodInformation
	//  self-reinstall (@0x48CDF0, script 196) for mode
	//  0/1 or null params[0x14], Trigger 0x306, SetPos/
	//  SetWorldOrient graft from params[0x14]; tail sleep
	//  0.5f (state 0xF) or frame-wait (state 0x11) by
	//  word+0x7C bit17. Pop tail: stack -= 7, pop.
	static void Handler_5A4280(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 7; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x12)
		{
			popTail();
			return;
		}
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
		auto frameWait = [&]() {
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto reinstall = [&]() {
			thread->StoreMethodInformation(&Handler_5A4280, -1, &Handler_5A37A0, node, (Scriptbaked*)GlobalScriptsArray[196]);
		};
		if (state == 0)
		{
			thread->AdjustStackSize(7);
			thread->CurrentLocalSlot(2) = 0;
			Helper_5A1970(node, 0);
			const float f54 = NodeFloat(node, 0x54);
			if (f54 > 0.0f)
			{
				Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
				uint32_t buf[3] = { (uint32_t)(uintptr_t)node, 0 };
				std::memcpy(&buf[2], &f54, sizeof(float));
				SendScript_869E60(target, -4, buf);
			}
			if (!gate(1))
				return;
			goto Lab433D;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Lab433D;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			thread->SetCurrentStackState(3);
			frameWait();
			return;
		}
		if (state == 3 || state == 4)
		{
			if (!gate(4))
				return;
			thread->SetCurrentStackState(5);
			frameWait();
			return;
		}
		if (state == 5 || state == 6)
		{
			if (!gate(6))
				return;
			goto Lab43F7;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto Lab446F;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto Lab44D2;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto Lab4566;
		}
		if (state == 10)
		{
			if (!gate(0xa))
				return;
			goto Lab45B1;
		}
		if (state == 11)
		{
			if (!gate(0xb))
				return;
			goto Lab45F2;
		}
		if (state == 12)
		{
			if (!gate(0xc))
				return;
			goto Lab4643;
		}
		if (state == 13)
		{
			if (!gate(0xd))
				return;
			goto Lab46B5;
		}
		if (state == 14)
		{
			if (!gate(0xe))
				return;
			goto Lab4708;
		}
		if (state == 15 || state == 16)
		{
			if (!gate(0x10))
				return;
			goto Lab4566;
		}
		if (state == 17 || state == 18)
		{
			if (!gate(0x12))
				return;
			goto Lab4566;
		}
		popTail();
		return;

	Lab433D:
		{
			Node* const param14Node = ParamNode(node, 0x14);
			SendScript_869E60(ParamNode(param14Node, 0x68), -12, nullptr);
		}
		if (!gate(2))
			return;
		thread->SetCurrentStackState(3);
		frameWait();
		return;

	Lab43F7:
		if (((NodeWordVal(node, 0x98) >> 23) & 1) != 0)
		{
			Helper_5A2020(node, 0);
			Node* const target = ParamNode(ParamNode(node, 0x14), 0x58);
			uint32_t buf[2] = { ParamWord(node, 0x50), (NodeWordVal(node, 0x98) >> 26) & 0xf };
			if (target)
				target->TriggerGlobalScript(0x19f, buf);
		}
		if (!gate(7))
			return;
		goto Lab446F;

	Lab446F:
		if ((*(const uint8_t*)((const char*)node + 0x9b) & 1) != 0)
		{
			Helper_5A2080(node, 0);
			Node* const target = ParamNode(ParamNode(node, 0x14), 0x58);
			uint32_t buf[1] = { ParamWord(node, 0x54) };
			if (target)
				target->TriggerGlobalScript(0x17a, buf);
		}
		if (!gate(8))
			return;
		goto Lab44D2;

	Lab44D2:
		if (((NodeWordVal(node, 0x98) >> 25) & 1) != 0)
		{
			Node* const target = ParamNode(ParamNode(node, 0x14), 0x58);
			uint32_t buf[1] = { ParamWord(node, 0x58) };
			if (target)
				target->TriggerGlobalScript(0x233, buf);
		}
		if (!gate(9))
			return;
		goto Lab4566;

	Lab4566:
		{
			const int mode = (int)((NodeWordVal(node, 0x50) >> 4) & 3);
			if (mode == 0 || mode == 1)
			{
				reinstall();
				if (!gate(0xa))
					return;
			}
		}
		goto Lab45B1;

	Lab45B1:
		if (ParamWord(node, 0x14) == 0)
		{
			reinstall();
			if (!gate(0xb))
				return;
		}
		goto Lab45F2;

	Lab45F2:
		if (ParamWord(node, 0x5c) != 0 && ParamWord(ParamNode(node, 0x5c), 0x20) == 0)
		{
			node->TriggerGlobalScript(0x306, nullptr);
			if (!gate(0xc))
				return;
		}
		goto Lab4643;

	Lab4643:
		if (ParamWord(node, 0x14) != 0 && thread->CurrentLocalSlot(2) == 0 &&
		    (Node*)(uintptr_t)ParamWord(ParamNode(node, 0x14), 0x24) == node)
		{
			float pos[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			{
				Vector4f wp;
				wp.x = wp.y = wp.z = wp.a = 0.0f;
				node->GetWorldPos(wp);
				pos[0] = wp.x;
				pos[1] = wp.y;
				pos[2] = wp.z;
			}
			int posBuf[3] = { (int)*(const uint32_t*)&pos[0], (int)*(const uint32_t*)&pos[1], (int)*(const uint32_t*)&pos[2] };
			node->SetWorldPos(posBuf);
			if (!gate(0xd))
				return;
			goto Lab46B5;
		}
		goto Lab4708;

	Lab46B5:
		{
			Node* const param14Node = ParamNode(node, 0x14);
			float wo[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			if (param14Node)
				param14Node->GetWorldOrient((int*)wo);
			Orientation orient{};
			std::memcpy(&orient, wo, sizeof(wo));
			node->SetWorldOrient(orient);
		}
		if (!gate(0xe))
			return;
		goto Lab4708;

	Lab4708:
		if (((NodeWordVal(node, 0x7c) >> 17) & 1) == 0)
		{
			thread->SetCurrentStackState(0xf);
			thread->SetSleepTime(0.5f, false);
			return;
		}
		thread->SetCurrentStackState(0x11);
		frameWait();
	}

	//  Purpose: params cleanup cascade @0x5A3180 (method
	//  0x13C): when params[0x14] node is tagged for unload
	//  (@0x88D490): marker 3, params[0x14] = 0,
	//  Helper_62E140({this node}) under Common (saved
	//  bail). Marker 4; FilterListPairEraseTaggedForUnload
	//  (@0x62F310) on params[0x18] list word under Common;
	//  marker 4; list65 Delete on the slot; store pair[0]
	//  back (saved bail). Then ClearNodePairIfTaggedForUnload
	//  (@0x629490) over params[0x10] (marker 2), [0x1C]
	//  (marker 5), [0x2C] (marker 9), [0x40] (marker 0xE),
	//  [0x50] (marker 0x12), [0x54] (marker 0x13), [0x5C]
	//  (marker 0x15), each stored back after its marker;
	//  params[0x24] list FilterListPair + Delete (markers
	//  7/7); params[0x30] pair-clear (marker 0xA).
	static void State_5A3180(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		if (ParamWord(node, 0x14) != 0)
		{
			Node* const tagged = ParamNode(node, 0x14);
			if (tagged && tagged->GetIsTaggedForUnload())
			{
				node->_86B4B0(3);
				SetParamWord(node, 0x14, 0);
				int slot = (int)(uintptr_t)node;
				Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
				ScriptThread::CurrentScriptNode = savedNode;
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}
		node->_86B4B0(4);
		{
			uint32_t pair[2] = { 0, ParamWord(node, 0x18) };
			Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			ScriptThread::CurrentScriptNode = savedNode;
		}
		node->_86B4B0(4);
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
			{
				uint32_t word = ParamWord(node, 0x18);
				listType->Delete((char*)&word);
			}
		}
		//  The filtered pair[0] was journaled at the stack
		//  temp by the native helper; the port helper stores
		//  it back through the same slot:
		SetParamWord(node, 0x18, ParamWord(node, 0x18));
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		auto pairClear = [&](const int offset, const uint32_t marker) {
			uint32_t pair[2] = { 0, ParamWord(node, offset) };
			Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			ScriptThread::CurrentScriptNode = savedNode;
			node->_86B4B0(marker);
			SetParamWord(node, offset, pair[0]);
		};
		pairClear(0x10, 2);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		pairClear(0x1c, 5);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		pairClear(0x2c, 9);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		pairClear(0x40, 0xe);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		pairClear(0x50, 0x12);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		pairClear(0x54, 0x13);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		pairClear(0x5c, 0x15);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(7);
		{
			uint32_t pair[2] = { 0, ParamWord(node, 0x24) };
			Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			ScriptThread::CurrentScriptNode = savedNode;
			node->_86B4B0(7);
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
			{
				uint32_t word = ParamWord(node, 0x24);
				listType->Delete((char*)&word);
			}
			SetParamWord(node, 0x24, pair[0]);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		pairClear(0x30, 0xa);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x105 state @0x5A3470: SetLodThreshold
	//  (0.1) (@0x5406A0) and SetFadeThreshold (0.1) x2
	//  (@0x540730) on this node; slot 1 and *args both take
	//  params[0x4C].
	static void State_5A3470(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		node->SetLodThreshold(0.1f);
		node->SetFadeThreshold(0.1f);
		node->SetFadeThreshold(0.1f);
		const uint32_t value = ParamWord(node, 0x4c);
		thread->CurrentLocalSlot(1) = (int)value;
		if (args)
			*(uint32_t*)args = value;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x335 state @0x5A34D0: slot 5 =
	//  (params[0x5C] != 0) ? 1 : 0; *args = slot 5.
	static void State_5A34D0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const int value = ParamWord(node, 0x5c) != 0 ? 1 : 0;
		thread->CurrentLocalSlot(5) = value;
		if (args)
			*(int*)args = value;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x1A0 state @0x5A3510 (thread
	//  Handler_5A3100): args[0] == 5: poll prop 5
	//  (@0x869E80) on Cache264 params[0x10] node,
	//  TriggerGlobalScript(0x22F, null) (@0x86A340) on the
	//  polled node; saved bail; params[0x14] set: poll
	//  floats 0x618/0x619 (@0x86A6A0) on params14/58node;
	//  0x619 > 0x618: CallPropertySetter(0x618,
	//  {0x619 - 1.0f}) (@0x86A6C0) on it, zero-vector
	//  aliased buffer SendScript(-2) to params[0x14]
	//  ({10.0f, Common84, Common84, zero-vec fields, 2});
	//  params[0x14] null: Helper_62E140({this node}) under
	//  Common. Saved bail; SendScript(-15, null)
	//  (@0x869E60) to Common84 params[0x8C] node.
	static void State_5A3510(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t arg0 = ArgWord(args);
		if (arg0 != 5)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t poll5 = 0;
		PollWord_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 5, poll5);
		Node* const pollNode = (Node*)(uintptr_t)poll5;
		if (pollNode)
			pollNode->TriggerGlobalScript(0x22f, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const param14Node = ParamNode(node, 0x14);
		bool skipSend = false;
		if (param14Node)
		{
			Node* const param58 = ParamNode(param14Node, 0x58);
			float f618 = 0.0f;
			float f619 = 0.0f;
			PollFloat_86A6A0(param58, 0x618, f618);
			PollFloat_86A6A0(param58, 0x619, f619);
			if (f619 > f618)
			{
				const float scaled = f619 - 1.0f;
				param58->CallPropertySetter(0x618, &scaled);
				Vector4f zeroVec;
				zeroVec.x = zeroVec.y = zeroVec.z = zeroVec.a = 0.0f;
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				uint32_t buf[13] = { 0 };
				const float ten = 10.0f;
				std::memcpy(&buf[0], &ten, sizeof(float));
				buf[1] = ParamWord(CommonScriptNode, 0x84);
				buf[2] = buf[1];
				std::memcpy(&buf[4], &zeroVec.x, sizeof(float));
				std::memcpy(&buf[5], &zeroVec.y, sizeof(float));
				std::memcpy(&buf[7], &zeroVec.z, sizeof(float));
				buf[12] = 2;
				SendScript_869E60(param14Node, -2, buf);
			}
			else
				skipSend = true;
		}
		else
		{
			int slot = (int)(uintptr_t)node;
			Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			ScriptThread::CurrentScriptNode = savedNode;
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		(void)skipSend;
		SendScript_869E60(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x8c), -15, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x303 state @0x5A3720: byte+0x64 bit0
	//  clear: Helper_5A2800(thread) (saved bail Decreases);
	//  *args = byte+0x97 & 0x7F.
	static void State_5A3720(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if ((*(const uint8_t*)((const char*)node + 0x64) & 1) == 0)
		{
			Helper_5A2800(thread);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (args)
			*(int*)args = *(const uint8_t*)((const char*)node + 0x97) & 0x7f;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x195 state @0x5A39D0:
	//  Helper_5A2350(thread, &tmp) then Helper_5A19F0(tmp).
	static void State_5A39D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_5A2350(thread, &tmp);
		Helper_5A19F0(node, tmp);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x19F state @0x5A3A00 (thread
	//  Handler_5A37A0): Helper_5A2020(true); marker 0x12;
	//  params[0x50] = args[0]; Helper_5A2140(args[1]).
	static void State_5A3A00(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_5A2020(node, 1);
		node->_86B4B0(0x12);
		const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
		SetParamWord(node, 0x50, argWords ? argWords[0] : 0);
		Helper_5A2140(node, argWords ? (int)argWords[1] : 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x17A state @0x5A3A40:
	//  Helper_5A2080(true); marker 0x13; params[0x54] =
	//  args[0].
	static void State_5A3A40(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_5A2080(node, 1);
		node->_86B4B0(0x13);
		SetParamWord(node, 0x54, ArgWord(args));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x233 state @0x5A3A80:
	//  Helper_5A20E0(true); marker 0x14; params[0x58] =
	//  args[0].
	static void State_5A3A80(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_5A20E0(node, 1);
		node->_86B4B0(0x14);
		SetParamWord(node, 0x58, ArgWord(args));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x238 state @0x5A39B0:
	//  Helper_5A1CA0(true) (word+0x7C bit18).
	static void State_5A39B0(ScriptThread* thread, void*)
	{
		Helper_5A1CA0(ScriptThread::CurrentScriptNode, true);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0xD7 state @0x5A3AC0 (thread
	//  Handler_5A37A0): HasPropertyId {0, Cache[0xCC]} on
	//  CacheScriptNode. Failing: Helper_5A1A90(params[0x5C]
	//  + args float). Passing: Cache46C marker 0xFB, poll
	//  prop 0 on args node; Cache46C-list element check:
	//  null -> Helper_5A1A90(params[0x5C] + args float);
	//  else re-poll, element poll 0, Helper_5A1A90(args
	//  float * elem poll + poll value). Then params[0x5C]
	//  < params[0x60]: bit22 word+0x94 -> Helper_5A1E00(0)
	//  + Trigger 0x2C3/0x2C5 (bytes +0x96/+0x97) on
	//  Cache278/20node (saved bails); Trigger 0x200 on
	//  Cache264/2Cnode; slot1 loop over params[0x24] list
	//  Trigger 0x216 {elem, 3} (marker 7 each); byte+0x64:
	//  Cache28C null -> Decrease; word+0x9C bit3 ->
	//  Helper_62E140 under Common; SetUsingSecretFaction
	//  (0) (@0x51D250), Helper_5A1F10(0), Helper_5A1A90(0);
	//  else Helper_62E140 under Common, user-type & ~0x80,
	//  byte+0x6C bit0 -> SendScript(-4, {node, 9}) to
	//  Cache254/1Cnode. params[0x5C] >= params[0x60]:
	//  slot2 loop Trigger 0x227 over params[0x24] list.
	static void State_5A3AC0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const argsNode = args ? (Node*)(uintptr_t)ArgWord(args) : nullptr;
		const float argsFloat = args ? *(const float*)args : 0.0f;
		int hasBuf[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
		if (CacheScriptNode && CacheScriptNode->m_ScriptEntity)
			CacheScriptNode->HasPropertyId(hasBuf);
		if (hasBuf[0] == 0)
		{
			Helper_5A1A90(node, ParamFloat(node, 0x5c) + argsFloat);
			goto AfterSpeedSet;
		}
		{
			Node* const cache46c = ParamNode(CacheScriptNode, 0x46c);
			if (cache46c)
				cache46c->_86B4B0(0xfb);
			uint32_t poll0 = 0;
			PollWord_869E80(argsNode, 0, poll0);
			if (ListElemWord(ParamWord(CacheScriptNode, 0x46c), (int)poll0) == 0)
			{
				Helper_5A1A90(node, ParamFloat(node, 0x5c) + argsFloat);
			}
			else
			{
				if (cache46c)
					cache46c->_86B4B0(0xfb);
				uint32_t poll0b = 0;
				PollWord_869E80(argsNode, 0, poll0b);
				Node* const elem = ListElemNode(ParamWord(CacheScriptNode, 0x46c), (int)poll0b);
				uint32_t pollElem = 0;
				PollWord_869E80(elem, 0, pollElem);
				const float result = argsFloat * *(const float*)&pollElem + *(const float*)&poll0b;
				Helper_5A1A90(node, result);
			}
		}
	AfterSpeedSet:
		if (!(ParamFloat(node, 0x5c) < ParamFloat(node, 0x60)))
		{
			thread->CurrentLocalSlot(2) = -1;
			node->_86B4B0(7);
			thread->CurrentLocalSlot(2) = thread->CurrentLocalSlot(2) + 1;
			while (thread->CurrentLocalSlot(2) < ListCountWord(ParamWord(node, 0x24)))
			{
				Node* const elem = ListElemNode(ParamWord(node, 0x24), thread->CurrentLocalSlot(2));
				if (elem)
					elem->TriggerGlobalScript(0x227, nullptr);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				node->_86B4B0(7);
				thread->CurrentLocalSlot(2) = thread->CurrentLocalSlot(2) + 1;
			}
			thread->DecreaseStateMessageCount();
			return;
		}
		if (((NodeWordVal(node, 0x94) >> 22) & 1) != 0)
		{
			Helper_5A1E00(node, 0);
			Node* const target278 = ParamNode(ParamNode(CacheScriptNode, 0x278), 0x20);
			int byteVal = *(const uint8_t*)((const char*)node + 0x96) & 0x3f;
			target278->TriggerGlobalScript(0x2c3, &byteVal);
			int result = byteVal;
			target278->TriggerGlobalScript(0x2c5, &result);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			byteVal = *(const uint8_t*)((const char*)node + 0x97) & 0x7f;
			target278->TriggerGlobalScript(0x2c3, &byteVal);
			result = byteVal;
			target278->TriggerGlobalScript(0x2c5, &result);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			uint32_t selfWord = (uint32_t)(uintptr_t)node;
			Node* const target264 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x2c);
			if (target264)
				target264->TriggerGlobalScript(0x200, &selfWord);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->CurrentLocalSlot(1) = -1;
		node->_86B4B0(7);
		thread->CurrentLocalSlot(1) = thread->CurrentLocalSlot(1) + 1;
		while (thread->CurrentLocalSlot(1) < ListCountWord(ParamWord(node, 0x24)))
		{
			Node* const elem = ListElemNode(ParamWord(node, 0x24), thread->CurrentLocalSlot(1));
			uint32_t buf[2] = { (uint32_t)(uintptr_t)elem, 3 };
			if (elem)
				elem->TriggerGlobalScript(0x216, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			node->_86B4B0(7);
			thread->CurrentLocalSlot(1) = thread->CurrentLocalSlot(1) + 1;
		}
		if ((*(const uint8_t*)((const char*)node + 0x64) & 1) != 0)
		{
			if (ParamWord(CacheScriptNode, 0x28c) == 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (((NodeWordVal(node, 0x9c) >> 3) & 1) != 0)
			{
				int slot = (int)(uintptr_t)node;
				Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
				ScriptThread::CurrentScriptNode = savedNode;
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			SetUsingSecretFaction(node, false);
			Helper_5A1F10(node, 0);
			Helper_5A1A90(node, 0.0f);
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			int slot = (int)(uintptr_t)node;
			Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			ScriptThread::CurrentScriptNode = savedNode;
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->SetUserType(node->GetUserType() & ~0x80);
		if ((NodeWordVal(node, 0x6c) & 1) != 0)
		{
			uint32_t buf[2] = { (uint32_t)(uintptr_t)node, 9 };
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x242 state @0x5A3FF0 (thread
	//  Handler_5A37A0): Helper_5A2AA0(thread, args node);
	//  saved bail; word+0x6C bits2-6 == 0x1C ->
	//  Helper_5A1B30(0); Helper_5A1FC0/5A1F60 with
	//  word+0x58 bits3-7; Cache470 marker 0xFC; element
	//  (word+0x58 bits3-7) nonzero: poll 0x619 float on it,
	//  Helper_5A23B0 speed * poll; else Helper_5A23B0
	//  speed * 100.0 ([0x9B39C0]); Helper_5A1AB0(result).
	static void State_5A3FF0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const argsNode = args ? (Node*)(uintptr_t)ArgWord(args) : nullptr;
		Helper_5A2AA0(thread, argsNode);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if ((NodeWordVal(node, 0x6c) & 0x7c) == 0x1c)
			Helper_5A1B30(node, 0);
		const int field58 = (int)((NodeWordVal(node, 0x58) >> 3) & 0x1f);
		Helper_5A1FC0(node, field58);
		Helper_5A1F60(node, field58);
		Node* const cache470 = ParamNode(CacheScriptNode, 0x470);
		if (cache470)
			cache470->_86B4B0(0xfc);
		float result = 0.0f;
		if (ListElemWord(ParamWord(CacheScriptNode, 0x470), field58) != 0)
		{
			Node* const cache470b = ParamNode(CacheScriptNode, 0x470);
			if (cache470b)
				cache470b->_86B4B0(0xfc);
			Node* const elem = ListElemNode(ParamWord(CacheScriptNode, 0x470), field58);
			float p619 = 0.0f;
			PollFloat_86A6A0(elem, 0x619, p619);
			float spd = 0.0f;
			Helper_5A23B0(thread, &spd);
			result = spd * p619;
		}
		else
		{
			float spd = 0.0f;
			Helper_5A23B0(thread, &spd);
			result = spd * 100.0f;
		}
		Helper_5A1AB0(node, result);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x1A0 state @0x5A4130 (thread
	//  Handler_5A37A0): args[0] == 0xA with word+0x94 bit22:
	//  Helper_5A1E00(0) + Trigger 0x2C3/0x2C5 (bytes
	//  +0x96/+0x97) on Cache278/20node, SetUsingSecret-
	//  Faction(0); args[0] == 0xD with word+0x98 bit4:
	//  Helper_5A1F10(0); args[0] == 0xE: Helper_5A1970(0).
	static void State_5A4130(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const int arg0 = (int)ArgWord(args);
		if (arg0 == 0xa && ((NodeWordVal(node, 0x94) >> 22) & 1) != 0)
		{
			Helper_5A1E00(node, 0);
			Node* const target278 = ParamNode(ParamNode(CacheScriptNode, 0x278), 0x20);
			int byteVal = *(const uint8_t*)((const char*)node + 0x96) & 0x3f;
			target278->TriggerGlobalScript(0x2c3, &byteVal);
			int result = byteVal;
			target278->TriggerGlobalScript(0x2c5, &result);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			byteVal = *(const uint8_t*)((const char*)node + 0x97) & 0x7f;
			target278->TriggerGlobalScript(0x2c3, &byteVal);
			result = byteVal;
			target278->TriggerGlobalScript(0x2c5, &result);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			SetUsingSecretFaction(node, false);
		}
		if (arg0 == 0xd && ((NodeWordVal(node, 0x98) >> 4) & 1) != 0)
			Helper_5A1F10(node, 0);
		if (arg0 == 0xe)
			Helper_5A1970(node, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x336 state @0x5A47D0: slot 2 = 1;
	//  SetWorldPos (@0x88E600) on this node with args[0..2]
	//  (vec3); saved bail; SetWorldOrient (@0x88E660
	//  wrapper) with args[3..6] quat.
	static void State_5A47D0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->CurrentLocalSlot(2) = 1;
		const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
		int posBuf[3] = { argWords ? (int)argWords[0] : 0, argWords ? (int)argWords[1] : 0, argWords ? (int)argWords[2] : 0 };
		node->SetWorldPos(posBuf);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Orientation orient{};
		if (argWords)
			std::memcpy(&orient, argWords + 3, sizeof(float) * 3);
		node->SetWorldOrient(orient);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x337 state @0x5A4860: slot 2 = 0.
	static void State_5A4860(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(2) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x184 state @0x5A4880: Trigger 0x200
	//  ({this node}) on Cache264/2Cnode; slot loop over
	//  params[0x24] list (marker 7, Trigger 0x216
	//  {elem, 3} on each element, saved bail).
	static void State_5A4880(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			uint32_t buf[1] = { (uint32_t)(uintptr_t)node };
			Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x2c);
			if (target)
				target->TriggerGlobalScript(0x200, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->CurrentLocalSlot(5) = -1;
		node->_86B4B0(7);
		thread->CurrentLocalSlot(5) = thread->CurrentLocalSlot(5) + 1;
		while (thread->CurrentLocalSlot(5) < ListCountWord(ParamWord(node, 0x24)))
		{
			Node* const elem = ListElemNode(ParamWord(node, 0x24), thread->CurrentLocalSlot(5));
			uint32_t buf[2] = { (uint32_t)(uintptr_t)elem, 3 };
			if (elem)
				elem->TriggerGlobalScript(0x216, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			node->_86B4B0(7);
			thread->CurrentLocalSlot(5) = thread->CurrentLocalSlot(5) + 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x17B state @0x5A4990: slot 6 loop
	//  over params[0x24] list Trigger 0x227 (marker 7);
	//  then prop 0x618 >= 0x619 (@0x86A6A0 on params14/58
	//  node) and byte+0x6C bit0: SendScript(-4, {node, 9})
	//  (@0x869E60) to Cache254/1Cnode.
	static void State_5A4990(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->CurrentLocalSlot(6) = -1;
		node->_86B4B0(7);
		thread->CurrentLocalSlot(6) = thread->CurrentLocalSlot(6) + 1;
		while (thread->CurrentLocalSlot(6) < ListCountWord(ParamWord(node, 0x24)))
		{
			Node* const elem = ListElemNode(ParamWord(node, 0x24), thread->CurrentLocalSlot(6));
			if (elem)
				elem->TriggerGlobalScript(0x227, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			node->_86B4B0(7);
			thread->CurrentLocalSlot(6) = thread->CurrentLocalSlot(6) + 1;
		}
		Node* const param58 = ParamNode(ParamNode(node, 0x14), 0x58);
		float f618 = 0.0f;
		float f619 = 0.0f;
		PollFloat_86A6A0(param58, 0x618, f618);
		PollFloat_86A6A0(param58, 0x619, f619);
		if (!(f618 < f619) && ((NodeWordVal(node, 0x6c) & 1) != 0))
		{
			uint32_t buf[2] = { (uint32_t)(uintptr_t)node, 9 };
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x24C state @0x5A4AE0: args node
	//  nonzero, poll prop 3 nonzero, params[0x14] set with
	//  params[0x6C] set: poll 0xA7A on params14/58node
	//  (!= 0x1C), poll 3 then poll 7 (on the polled node),
	//  CallPropertySetter(0x6BB, {poll7}) (@0x86A6C0) on
	//  the prop-3 node; poll prop 1 == 1: poll 3/7 again,
	//  SendScript(-21, {poll7, poll3}) (@0x869E60) to the
	//  prop-3 node, Trigger 0x331 ({this node}) on
	//  params14/58node; poll prop 1 == 5: Helper_5A2EC0;
	//  Trigger 0x24A ({this node}) on the args node.
	static void State_5A4AE0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const argsNode = args ? (Node*)(uintptr_t)ArgWord(args) : nullptr;
		if (!argsNode)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t poll3 = 0;
		PollWord_869E80(argsNode, 3, poll3);
		if (poll3 == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const param14Node = ParamNode(node, 0x14);
		if (!param14Node || ParamWord(param14Node, 0x6c) == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t pa7a = 0;
			PollWord_86A6A0(ParamNode(param14Node, 0x58), 0xa7a, pa7a);
			if (pa7a == 0x1c)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		Node* poll3Node = (Node*)(uintptr_t)poll3;
		uint32_t poll7 = 0;
		PollWord_869E80(argsNode, 3, poll3);
		poll3Node = (Node*)(uintptr_t)poll3;
		PollWord_869E80(poll3Node, 7, poll7);
		if (poll3Node)
			poll3Node->CallPropertySetter(0x6bb, &poll7);
		uint32_t prop1 = 0;
		PollWord_869E80(argsNode, 1, prop1);
		if (prop1 == 1)
		{
			uint32_t poll3b = 0;
			PollWord_869E80(argsNode, 3, poll3b);
			Node* const poll3NodeB = (Node*)(uintptr_t)poll3b;
			uint32_t poll7b = 0;
			PollWord_869E80(poll3NodeB, 7, poll7b);
			uint32_t buf[2] = { poll7b, poll3b };
			SendScript_869E60(poll3NodeB, -21, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			{
				uint32_t selfBuf[1] = { (uint32_t)(uintptr_t)node };
				Node* const param58 = ParamNode(param14Node, 0x58);
				if (param58)
					param58->TriggerGlobalScript(0x331, selfBuf);
			}
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		else
		{
			uint32_t prop1b = 0;
			PollWord_869E80(argsNode, 1, prop1b);
			if (prop1b == 5)
			{
				Helper_5A2EC0(thread, argsNode);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}
		{
			uint32_t selfBuf[1] = { (uint32_t)(uintptr_t)node };
			argsNode->TriggerGlobalScript(0x24a, selfBuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x24D state @0x5A4C80: twin of
	//  State_5A4AE0 with SendScript(-24) (@0x869E60) at
	//  prop 1 == 1 and Helper_5A2220 (weapon subtype
	//  cascade) + Trigger 0x249 at prop 1 == 5.
	static void State_5A4C80(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const argsNode = args ? (Node*)(uintptr_t)ArgWord(args) : nullptr;
		if (!argsNode)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t poll3 = 0;
		PollWord_869E80(argsNode, 3, poll3);
		if (poll3 == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const param14Node = ParamNode(node, 0x14);
		if (!param14Node || ParamWord(param14Node, 0x6c) == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t prop1 = 0;
		PollWord_869E80(argsNode, 1, prop1);
		if (prop1 == 1)
		{
			Node* const poll3Node = (Node*)(uintptr_t)poll3;
			uint32_t poll7 = 0;
			PollWord_869E80(poll3Node, 7, poll7);
			uint32_t buf[2] = { poll7, poll3 };
			SendScript_869E60(poll3Node, -24, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		else
		{
			uint32_t prop1b = 0;
			PollWord_869E80(argsNode, 1, prop1b);
			if (prop1b == 5)
			{
				Helper_5A2220(thread, argsNode);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}
		{
			uint32_t selfBuf[1] = { (uint32_t)(uintptr_t)node };
			argsNode->TriggerGlobalScript(0x249, selfBuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: weapon subtype cascade @0x5A2220 (cdecl
	//  (thread, &srcWord)): _86A250(0x46, {2, params14
	//  params[0x50] word, name ptrs}) on the params[0x14]
	//  params[0x50] node; saved bail; poll prop 9 on the
	//  source node == 3: _86A250(0x46, {1, ...}) same
	//  target; poll prop 3 -> SendScript(-15, {poll})
	//  (@0x869E60) to params14 params[0x50] node; marker
	//  0x30 on params14 params[0xD8] node; poll prop 3,
	//  list216 op7 index-of in params[0xD8] list; index > -1:
	//  marker 0x30 again, op4 insert at index.
	static void Helper_5A2220(ScriptThread* thread, Node* srcNode)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !srcNode)
			return;
		Node* const param14Node = ParamNode(node, 0x14);
		Node* const target50 = ParamNode(param14Node, 0x50);
		{
			uint32_t buf[4] = { 2, ParamWord(target50, 0x50), 0x9b3356u, 0x9bf188u };
			if (target50)
				target50->_86A250(0x46, buf);
		}
		if (thread->HasSavedCallStack())
			return;
		uint32_t poll9 = 0;
		PollWord_869E80(srcNode, 9, poll9);
		if ((int)poll9 == 3)
		{
			uint32_t buf[4] = { 1, ParamWord(target50, 0x50), 0x9b3356u, 0x9bf188u };
			if (target50)
				target50->_86A250(0x46, buf);
			if (thread->HasSavedCallStack())
				return;
		}
		uint32_t poll3 = 0;
		PollWord_869E80(srcNode, 3, poll3);
		{
			uint32_t buf[1] = { poll3 };
			SendScript_869E60(target50, -15, buf);
		}
		if (thread->HasSavedCallStack())
			return;
		Node* const holderD8 = ParamNode(param14Node, 0xd8);
		if (holderD8)
			holderD8->_86B4B0(0x30);
		uint32_t poll3b = 0;
		PollWord_869E80(srcNode, 3, poll3b);
		DataType* const listType = (DataType*)GlobalScriptsArray[216];
		int foundIndex = (int)poll3b;
		if (listType)
		{
			uint32_t listWord = ParamWord(holderD8, 0x8);
			int* pp[2] = { &foundIndex, (int*)&listWord };
			listType->PerformOperation(7, pp);
		}
		if (foundIndex > -1)
		{
			if (holderD8)
				holderD8->_86B4B0(0x30);
			if (listType)
			{
				uint32_t listWord = ParamWord(holderD8, 0x8);
				int idxCopy = foundIndex;
				int valCopy = (int)poll3b;
				uint32_t wordCopy = listWord;
				int* pp[3] = { &idxCopy, &valCopy, (int*)&wordCopy };
				listType->PerformOperation(4, pp);
			}
		}
	}

	//  Purpose: method 0x1A0 state @0x5A4D90 (thread
	//  Handler_5A4280): args[0] == 0xA with word+0x94 bit22:
	//  Helper_5A1E00(0) + Triggers 0x2C3/0x2C5 + SetUsing-
	//  SecretFaction(0) (@0x51D250); args[0] == 0:
	//  Helper_5A19C0(0), Helper_5A2350 -> Helper_5A19F0
	//  (saved bail); args[0] == 0xE: Helper_5A1970(0).
	static void State_5A4D90(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const int arg0 = (int)ArgWord(args);
		if (arg0 == 0xa && ((NodeWordVal(node, 0x94) >> 22) & 1) != 0)
		{
			Helper_5A1E00(node, 0);
			Node* const target278 = ParamNode(ParamNode(CacheScriptNode, 0x278), 0x20);
			int byteVal = *(const uint8_t*)((const char*)node + 0x96) & 0x3f;
			target278->TriggerGlobalScript(0x2c3, &byteVal);
			int result = byteVal;
			target278->TriggerGlobalScript(0x2c5, &result);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			byteVal = *(const uint8_t*)((const char*)node + 0x97) & 0x7f;
			target278->TriggerGlobalScript(0x2c3, &byteVal);
			result = byteVal;
			target278->TriggerGlobalScript(0x2c5, &result);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			SetUsingSecretFaction(node, false);
		}
		if (arg0 == 0)
		{
			Helper_5A19C0(node, false);
			int tmp = 0;
			Helper_5A2350(thread, &tmp);
			Helper_5A19F0(node, tmp);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (arg0 == 0xe)
			Helper_5A1970(node, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x19F state @0x5A4EF0:
	//  params[0x14] set: TriggerGlobalScript(0x19F,
	//  {args[0], args[1]}) (@0x86A340) on params14/58node.
	static void State_5A4EF0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const param14Node = ParamNode(node, 0x14);
		if (param14Node)
		{
			const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
			uint32_t buf[2] = { argWords ? argWords[0] : 0, argWords ? argWords[1] : 0 };
			Node* const param58 = ParamNode(param14Node, 0x58);
			if (param58)
				param58->TriggerGlobalScript(0x19f, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x17A state @0x5A4F40:
	//  params[0x14] set: TriggerGlobalScript(0x17A,
	//  {args[0]}) (@0x86A340) on params14/58node.
	static void State_5A4F40(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const param14Node = ParamNode(node, 0x14);
		if (param14Node)
		{
			uint32_t buf[1] = { ArgWord(args) };
			Node* const param58 = ParamNode(param14Node, 0x58);
			if (param58)
				param58->TriggerGlobalScript(0x17a, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0xD7 state @0x5A4F80:
	//  params[0x14] set: SendScript(-2, {args[0..11]})
	//  (@0x869E60) to params14/58node (12-word args copy).
	static void State_5A4F80(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const param14Node = ParamNode(node, 0x14);
		if (param14Node)
		{
			uint32_t buf[12] = { 0 };
			if (args)
				std::memcpy(buf, args, sizeof(buf));
			SendScript_869E60(ParamNode(param14Node, 0x58), -2, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x233 state @0x5A5010:
	//  TriggerGlobalScript(0x233, {args[0]}) (@0x86A340)
	//  on params14/58node.
	static void State_5A5010(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { ArgWord(args) };
		Node* const param58 = ParamNode(ParamNode(node, 0x14), 0x58);
		if (param58)
			param58->TriggerGlobalScript(0x233, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x252 state @0x5A5050: poll prop 3
	//  on this node (@0x869E80); nonzero: marker 0x15,
	//  params[0x5C] = args node, IgnoreNode
	//  (@0x88F4D0) on args params[0x20] node with
	//  {params[0x14] word}, saved bail, IgnoreNode on
	//  params[0x14] node with {params[0x5C] params[0x20]
	//  word}, saved bail, Trigger 0x2FA on params14/58,
	//  Helper_5A21A0(1); tier bits (word+0x6C & 0x7C) ==
	//  0x10: SendScript(-37, {params14 params[0x48] word,
	//  params[0x5C] params[0x20] word}) to params14/48,
	//  else SendScript(-14, {same, 1}). Zero poll: marker
	//  0x15, params[0x5C] = args node, Helper_5A21A0(1).
	static void State_5A5050(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const argsNode = args ? (Node*)(uintptr_t)ArgWord(args) : nullptr;
		Node* const param14Node = ParamNode(node, 0x14);
		uint32_t poll3 = 0;
		PollWord_869E80(node, 3, poll3);
		node->_86B4B0(0x15);
		SetParamWord(node, 0x5c, (uint32_t)(uintptr_t)argsNode);
		if (poll3 == 0)
		{
			Helper_5A21A0(node, 1);
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { ParamWord(node, 0x14) };
			Node* const ignoreNode = ParamNode(argsNode, 0x20);
			if (ignoreNode)
				ignoreNode->IgnoreNode(buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { ParamWord(ParamNode(node, 0x5c), 0x20) };
			if (param14Node)
				param14Node->IgnoreNode(buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			Node* const param58 = ParamNode(param14Node, 0x58);
			if (param58)
				param58->TriggerGlobalScript(0x2fa, nullptr);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Helper_5A21A0(node, 1);
		const uint32_t wordA = ParamWord(param14Node, 0x48);
		const uint32_t wordB = ParamWord(ParamNode(node, 0x5c), 0x20);
		if ((NodeWordVal(node, 0x6c) & 0x7c) == 0x10)
		{
			uint32_t buf[2] = { wordA, wordB };
			SendScript_869E60(ParamNode(param14Node, 0x48), -37, buf);
		}
		else
		{
			uint32_t buf[3] = { wordA, wordB, 1 };
			SendScript_869E60(ParamNode(param14Node, 0x48), -14, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x238 state @0x5A51B0:
	//  Helper_5A1CA0(true); Trigger 0x238 (null) on
	//  params14/58node.
	static void State_5A51B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_5A1CA0(node, true);
		Node* const param58 = ParamNode(ParamNode(node, 0x14), 0x58);
		if (param58)
			param58->TriggerGlobalScript(0x238, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x234 state @0x5A51E0:
	//  TriggerGlobalScript(0x234, null) (@0x86A340) on
	//  params14/58node.
	static void State_5A51E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const param58 = ParamNode(ParamNode(node, 0x14), 0x58);
		if (param58)
			param58->TriggerGlobalScript(0x234, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x235 state @0x5A5210:
	//  TriggerGlobalScript(0x235, null) (@0x86A340) on
	//  params14/58node.
	static void State_5A5210(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const param58 = ParamNode(ParamNode(node, 0x14), 0x58);
		if (param58)
			param58->TriggerGlobalScript(0x235, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x161 state @0x5A81B0:
	//  SetTraverseDistance(100.0f) (@0x500BF0); slot 0 =
	//  0.0f; two GetPos (@0x483620) reads build the SetPos
	//  (@0x88D6C0) vector {pos2.x, pos2.y - 1.07
	//  ([0x9BF520]), pos1.z, 0}; StoreMethodInformation
	//  (Handler_5A3100, 0, Handler_5A37A0, node,
	//  GlobalScriptsArray[196]) (@0x48CE10; index
	//  (0xA3BAB4-0xA3B7A4)/4 = 196).
	static void State_5A81B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		node->SetTraverseDistance(100.0f);
		thread->CurrentLocalSlot(0) = 0;
		Vector4f pos1;
		Vector4f pos2;
		pos1.x = pos1.y = pos1.z = pos1.a = 0.0f;
		pos2.x = pos2.y = pos2.z = pos2.a = 0.0f;
		node->GetPos(pos1);
		node->GetPos(pos2);
		Vector4f outPos;
		outPos.x = pos2.x;
		outPos.y = pos2.y - 1.07f;
		outPos.z = pos1.z;
		outPos.a = 0.0f;
		node->SetPos(outPos);
		thread->StoreMethodInformation(&Handler_5A3100, 0, &Handler_5A37A0, node, (Scriptbaked*)GlobalScriptsArray[196]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x144 state @0x5A82F0:
	//  Helper_5A7EA0(thread); when unsaved,
	//  StoreMethodInformation(Handler_5A3100, 0,
	//  Handler_5A3760, node, GlobalScriptsArray[196])
	//  (@0x48CE10).
	static void State_5A82F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_5A7EA0(thread);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_5A3100, 0, &Handler_5A3760, node, (Scriptbaked*)GlobalScriptsArray[196]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x2AB state @0x5A8330: params[0x14]
	//  null -> Helper_5A1970(0) + StoreMethodInformation
	//  (Handler_5A4280, -1, Handler_5A37A0, node,
	//  GlobalScriptsArray[196]) (@0x48CDF0). Else mode =
	//  params14/68 params[0x294]; GetPos(Common84) and
	//  GetPos(params14); mode 1 with x-distance > 30.0
	//  ([0x9B744C]) or prop 0xA7A == 0x1C: Trigger 0x200
	//  on Cache264/2C, params[0x24] list Trigger 0x216
	//  loop, Cache270 marker 0, subtype-4 check sends
	//  -4 {node, 1}, byte+0x6C sends -4 {node, 9} to
	//  Cache254/1C, Trigger 0x302 on this node; otherwise
	//  Helper_5A5E40. Tail installs Handler_5A4280.
	static void State_5A8330(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const param14Node = ParamNode(node, 0x14);
		auto installTail = [&]() {
			Helper_5A1970(node, 0);
			thread->StoreMethodInformation(&Handler_5A4280, -1, &Handler_5A37A0, node, (Scriptbaked*)GlobalScriptsArray[196]);
		};
		if (!param14Node)
		{
			installTail();
			thread->DecreaseStateMessageCount();
			return;
		}
		const int mode294 = (int)ParamWord(ParamNode(param14Node, 0x68), 0x294);
		Vector4f posCommon;
		Vector4f pos14;
		posCommon.x = posCommon.y = posCommon.z = posCommon.a = 0.0f;
		pos14.x = pos14.y = pos14.z = pos14.a = 0.0f;
		if (Node* const common84 = ParamNode(CommonScriptNode, 0x84))
			common84->GetPos(posCommon);
		param14Node->GetPos(pos14);
		bool mainPath = false;
		if (mode294 == 1)
		{
			const float dist = posCommon.x - pos14.x;
			if (dist > 30.0f)
				mainPath = true;
		}
		if (!mainPath)
		{
			uint32_t pa7a = 0;
			PollWord_86A6A0(ParamNode(param14Node, 0x58), 0xa7a, pa7a);
			if (pa7a == 0x1c)
				mainPath = true;
			else
			{
				Helper_5A5E40(thread);
				if (!thread->HasSavedCallStack())
					installTail();
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			uint32_t bufv = (uint32_t)(uintptr_t)node;
			Node* const target264 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x2c);
			if (target264)
				target264->TriggerGlobalScript(0x200, &bufv);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->CurrentLocalSlot(3) = -1;
		node->_86B4B0(7);
		thread->CurrentLocalSlot(3) = thread->CurrentLocalSlot(3) + 1;
		while (thread->CurrentLocalSlot(3) < ListCountWord(ParamWord(node, 0x24)))
		{
			Node* const elem = ListElemNode(ParamWord(node, 0x24), thread->CurrentLocalSlot(3));
			uint32_t buf[2] = { (uint32_t)(uintptr_t)elem, 3 };
			if (elem)
				elem->TriggerGlobalScript(0x216, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			node->_86B4B0(7);
			thread->CurrentLocalSlot(3) = thread->CurrentLocalSlot(3) + 1;
		}
		{
			Node* const cache270word = ParamNode(ParamNode(CacheScriptNode, 0x270), 0x4);
			if (cache270word)
				cache270word->_86B4B0(0);
			const int idx18 = (int)ParamWord(ParamNode(param14Node, 0x18), 0x18);
			Node* const elemNode = ListElemNode(ParamWord(cache270word, 0x4), idx18);
			if (elemNode && NodeWordVal(elemNode, 0x4) == 4)
			{
				//  Native compares the first word reached
				//  through the Cache270 list element chain
				//  against 4 before the -4 send.
				uint32_t buf[2] = { (uint32_t)(uintptr_t)node, 1 };
				SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}
		if ((NodeWordVal(node, 0x6c) & 1) != 0)
		{
			uint32_t buf[2] = { (uint32_t)(uintptr_t)node, 9 };
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		node->TriggerGlobalScript(0x302, nullptr);
		if (!thread->HasSavedCallStack())
			installTail();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x306 state @0x5A8680:
	//  params[0x14] null -> Helper_5A1970(0) + install
	//  Handler_5A4280. Prop 0xA7A == 0x1C with
	//  params14 params[0x14] == 4, or mode294 == 1, or
	//  prop 0xA7A == 0x1C again: main path (Trigger 0x200,
	//  params[0x24] 0x216 loop, Cache270 subtype check,
	//  Trigger 0x302, SendScript(-10, {params[0x14]}) to
	//  Cache254/40); else Helper_5A5E40 + that send.
	//  Tail installs Handler_5A4280 via @0x48CDF0.
	static void State_5A8680(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const param14Node = ParamNode(node, 0x14);
		auto installTail = [&]() {
			Helper_5A1970(node, 0);
			thread->StoreMethodInformation(&Handler_5A4280, -1, &Handler_5A37A0, node, (Scriptbaked*)GlobalScriptsArray[196]);
		};
		if (!param14Node)
		{
			installTail();
			thread->DecreaseStateMessageCount();
			return;
		}
		bool mainPath = false;
		uint32_t pa7a = 0;
		PollWord_86A6A0(ParamNode(param14Node, 0x58), 0xa7a, pa7a);
		if (ParamWord(param14Node, 0x14) == 4 && (int)pa7a == 0x1c)
			mainPath = true;
		if (!mainPath)
		{
			const int mode294 = (int)ParamWord(ParamNode(ParamNode(param14Node, 0x68), 0x294), 0);
			//  Native reads mode294 from the params[0x68]
			//  node's params[0x294] word directly.
			const int modeVal = (int)ParamWord(ParamNode(param14Node, 0x68), 0x294);
			(void)mode294;
			if (modeVal == 1)
				mainPath = true;
			else
			{
				uint32_t pa7a2 = 0;
				PollWord_86A6A0(ParamNode(param14Node, 0x58), 0xa7a, pa7a2);
				if ((int)pa7a2 != 0x1c)
				{
					Helper_5A5E40(thread);
					{
						uint32_t buf[1] = { ParamWord(node, 0x14) };
						SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -10, buf);
					}
					if (!thread->HasSavedCallStack())
						installTail();
					thread->DecreaseStateMessageCount();
					return;
				}
				mainPath = true;
			}
		}
		{
			uint32_t bufv = (uint32_t)(uintptr_t)node;
			Node* const target264 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x2c);
			if (target264)
				target264->TriggerGlobalScript(0x200, &bufv);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->CurrentLocalSlot(4) = -1;
		node->_86B4B0(7);
		thread->CurrentLocalSlot(4) = thread->CurrentLocalSlot(4) + 1;
		while (thread->CurrentLocalSlot(4) < ListCountWord(ParamWord(node, 0x24)))
		{
			Node* const elem = ListElemNode(ParamWord(node, 0x24), thread->CurrentLocalSlot(4));
			uint32_t buf[2] = { (uint32_t)(uintptr_t)elem, 3 };
			if (elem)
				elem->TriggerGlobalScript(0x216, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			node->_86B4B0(7);
			thread->CurrentLocalSlot(4) = thread->CurrentLocalSlot(4) + 1;
		}
		{
			Node* const cache270word = ParamNode(ParamNode(CacheScriptNode, 0x270), 0x4);
			if (cache270word)
				cache270word->_86B4B0(0);
			const int idx18 = (int)ParamWord(ParamNode(param14Node, 0x18), 0x18);
			Node* const elemNode = ListElemNode(ParamWord(cache270word, 0x4), idx18);
			if (elemNode && NodeWordVal(elemNode, 0x4) == 4)
			{
				uint32_t buf[2] = { (uint32_t)(uintptr_t)node, 1 };
				SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}
		if ((NodeWordVal(node, 0x6c) & 1) != 0)
		{
			uint32_t buf[2] = { (uint32_t)(uintptr_t)node, 9 };
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		node->TriggerGlobalScript(0x302, nullptr);
		{
			uint32_t bufv = ParamWord(node, 0x14);
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -10, &bufv);
		}
		if (!thread->HasSavedCallStack())
			installTail();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x302 state @0x5A8950: word+0x94
	//  bit22: Helper_5A1E00(0) + Trigger 0x2C5
	//  ({params14 params[0x18] word}) on Cache278/20node
	//  (saved bail). Helper_5A5E40 (saved bail).
	//  Byte+0x64: Cache28Cword null -> install tail;
	//  word+0x9C bit3 -> Helper_62E140 under Common;
	//  SetUsingSecretFaction(0); params[0x5C] set ->
	//  Helper_5A1970(0) else SendScript(-4, {node, 14,
	//  10.0f}) to Cache254/50; Helper_5A1F10(0),
	//  Helper_5A1A90(0). Byte clear: Helper_62E140 under
	//  Common, user-type & ~0x80. Tail: Helper_5A1970(0) +
	//  StoreMethodInformation(Handler_5A4280, -1,
	//  Handler_5A37A0, node, GlobalScriptsArray[196]).
	static void State_5A8950(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto installTail = [&]() {
			Helper_5A1970(node, 0);
			thread->StoreMethodInformation(&Handler_5A4280, -1, &Handler_5A37A0, node, (Scriptbaked*)GlobalScriptsArray[196]);
		};
		if (((NodeWordVal(node, 0x94) >> 22) & 1) != 0)
		{
			Helper_5A1E00(node, 0);
			Node* const target278 = ParamNode(ParamNode(CacheScriptNode, 0x278), 0x20);
			uint32_t bufv = ParamWord(ParamNode(ParamNode(node, 0x14), 0x18), 0x18);
			if (target278)
				target278->TriggerGlobalScript(0x2c5, &bufv);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		Helper_5A5E40(thread);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if ((*(const uint8_t*)((const char*)node + 0x64) & 1) != 0)
		{
			if (ParamWord(CacheScriptNode, 0x28c) == 0)
			{
				installTail();
				thread->DecreaseStateMessageCount();
				return;
			}
			if (((NodeWordVal(node, 0x9c) >> 3) & 1) != 0)
			{
				int slot = (int)(uintptr_t)node;
				Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
				ScriptThread::CurrentScriptNode = savedNode;
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			SetUsingSecretFaction(node, false);
			if (ParamWord(node, 0x5c) != 0)
				Helper_5A1970(node, 0);
			else
			{
				uint32_t buf[3] = { (uint32_t)(uintptr_t)node, 14 };
				float ten = 10.0f;
				std::memcpy(&buf[2], &ten, sizeof(float));
				SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50), -4, buf);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			Helper_5A1F10(node, 0);
			Helper_5A1A90(node, 0.0f);
		}
		else
		{
			int slot = (int)(uintptr_t)node;
			Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			ScriptThread::CurrentScriptNode = savedNode;
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			node->SetUserType(node->GetUserType() & ~0x80);
		}
		installTail();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x30F state @0x5A8B00:
	//  Helper_5A5620(thread) with the args word in its
	//  stack buffer, then Decrease.
	static void State_5A8B00(ScriptThread* thread, void* args)
	{
		(void)args;
		Helper_5A5620(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x13A state @0x5AA910:
	//  Helper_5AA110(thread) spawn init, then Decrease.
	static void State_5AA910(ScriptThread* thread, void*)
	{
		Helper_5AA110(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x300 state @0x5AA930:
	//  Helper_5A8EE0(thread); when unsaved,
	//  StoreMethodInformation(Handler_5A37A0, -1,
	//  Handler_5A4280, node, GlobalScriptsArray[196])
	//  (@0x48CDF0).
	static void State_5AA930(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_5A8EE0(thread);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_5A37A0, -1, &Handler_5A4280, node, (Scriptbaked*)GlobalScriptsArray[196]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x242 state @0x5AA970 (thread
	//  Handler_5A4280): params[0x14] set:
	//  Helper_5A2AA0(thread, args node); saved bail;
	//  Helper_5A8B30(thread).
	static void State_5AA970(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x14) != 0)
		{
			Node* const argsNode = args ? (Node*)(uintptr_t)ArgWord(args) : nullptr;
			Helper_5A2AA0(thread, argsNode);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			Helper_5A8B30(thread);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_placeholder", "CharacterPlaceHolder", false, true);
		
		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0xabd, nullptr, 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0xabe, nullptr, 0);
		inst->AddMember(0xabf, nullptr, 0);
		inst->AddMember(0xac0, nullptr, 0);
		inst->AddMember(0x853, nullptr, 0);
		inst->AddMember(0x8a2, nullptr, 0);
		inst->AddMember(0xac1, nullptr, 0);
		inst->AddMember(0xac2, nullptr, 0);
		inst->AddMember(0xaa0, (char*)"false", 0);
		inst->AddMember(0xac3, (char*)"0.000000", 0);
		inst->AddMember(0xac4, (char*)"0", 0);
		inst->AddMember(0xac5, nullptr, 0);
		inst->AddMember(0xac6, (char*)"0", 0);
		inst->AddMember(0xac7, (char*)"-100", 0);
		inst->AddMember(0xab6, nullptr, 0);
		inst->AddMember(0xac8, nullptr, 0);
		inst->AddMember(0xac9, nullptr, 0);
		inst->AddMember(0xaca, nullptr, 0);
		inst->AddMember(0x6d0, nullptr, 0);
		inst->AddMember(0xacb, (char*)"false", 0);
		
		//  Native ctor 0x5aa9c0: field_60 0x5a3100, 37 methods, 17 locals (claim verified).
		inst->SetField60(&Handler_5A3100);
		inst->AddMethod(0xd7, &Handler_5A37A0, &State_5A3AC0);
		inst->AddMethod(0xd7, &Handler_5A4280, &State_5A4F80);
		inst->AddMethod(0x105, &Handler_5A3100, &State_5A3470);
		inst->AddMethod(0x13a, &Handler_5A3100, &State_5AA910);
		inst->AddMethod(0x13c, &Handler_5A3100, &State_5A3180);
		inst->AddMethod(0x144, &Handler_5A3100, &State_5A82F0);
		inst->AddMethod(0x161, &Handler_5A3100, &State_5A81B0);
		inst->AddMethod(0x17a, &Handler_5A37A0, &State_5A3A40);
		inst->AddMethod(0x17a, &Handler_5A4280, &State_5A4F40);
		inst->AddMethod(0x17b, &Handler_5A4280, &State_5A4990);
		inst->AddMethod(0x184, &Handler_5A4280, &State_5A4880);
		inst->AddMethod(0x195, &Handler_5A37A0, &State_5A39D0);
		inst->AddMethod(0x19f, &Handler_5A37A0, &State_5A3A00);
		inst->AddMethod(0x19f, &Handler_5A4280, &State_5A4EF0);
		inst->AddMethod(0x1a0, &Handler_5A3100, &State_5A3510);
		inst->AddMethod(0x1a0, &Handler_5A37A0, &State_5A4130);
		inst->AddMethod(0x1a0, &Handler_5A4280, &State_5A4D90);
		inst->AddMethod(0x233, &Handler_5A37A0, &State_5A3A80);
		inst->AddMethod(0x233, &Handler_5A4280, &State_5A5010);
		inst->AddMethod(0x234, &Handler_5A4280, &State_5A51E0);
		inst->AddMethod(0x235, &Handler_5A4280, &State_5A5210);
		inst->AddMethod(0x238, &Handler_5A37A0, &State_5A39B0);
		inst->AddMethod(0x238, &Handler_5A4280, &State_5A51B0);
		inst->AddMethod(0x242, &Handler_5A37A0, &State_5A3FF0);
		inst->AddMethod(0x242, &Handler_5A4280, &State_5AA970);
		inst->AddMethod(0x24c, &Handler_5A4280, &State_5A4AE0);
		inst->AddMethod(0x24d, &Handler_5A4280, &State_5A4C80);
		inst->AddMethod(0x252, &Handler_5A4280, &State_5A5050);
		inst->AddMethod(0x2ab, &Handler_5A4280, &State_5A8330);
		inst->AddMethod(0x300, &Handler_5A37A0, &State_5AA930);
		inst->AddMethod(0x302, &Handler_5A4280, &State_5A8950);
		inst->AddMethod(0x303, &Handler_5A3100, &State_5A3720);
		inst->AddMethod(0x306, &Handler_5A4280, &State_5A8680);
		inst->AddMethod(0x30f, &Handler_5A4280, &State_5A8B00);
		inst->AddMethod(0x335, &Handler_5A3100, &State_5A34D0);
		inst->AddMethod(0x336, &Handler_5A4280, &State_5A47D0);
		inst->AddMethod(0x337, &Handler_5A4280, &State_5A4860);
		//  Handler_5A3100 locals x6 (ctor @0x5AAEBA..:
		//  tNUMBER, tEntity x4, tTRUTH), Handler_5A3760 x1
		//  (tINTEGER), Handler_5A37A0 x3 (tEntity, tINTEGER
		//  x2), Handler_5A4280 x7 (tINTEGER, tEntity,
		//  tTRUTH, tINTEGER x4).
		inst->AddLocal(&Handler_5A3100, tNUMBER);
		inst->AddLocal(&Handler_5A3100, tEntity);
		inst->AddLocal(&Handler_5A3100, tEntity);
		inst->AddLocal(&Handler_5A3100, tEntity);
		inst->AddLocal(&Handler_5A3100, tEntity);
		inst->AddLocal(&Handler_5A3100, tTRUTH);
		inst->AddLocal(&Handler_5A3760, tINTEGER);
		inst->AddLocal(&Handler_5A37A0, tEntity);
		inst->AddLocal(&Handler_5A37A0, tINTEGER);
		inst->AddLocal(&Handler_5A37A0, tINTEGER);
		inst->AddLocal(&Handler_5A4280, tINTEGER);
		inst->AddLocal(&Handler_5A4280, tEntity);
		inst->AddLocal(&Handler_5A4280, tTRUTH);
		inst->AddLocal(&Handler_5A4280, tINTEGER);
		inst->AddLocal(&Handler_5A4280, tINTEGER);
		inst->AddLocal(&Handler_5A4280, tINTEGER);
		inst->AddLocal(&Handler_5A4280, tINTEGER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_placeholder::Create();
