class character_combat_ctrl : public Scriptbaked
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
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}
	static void PollWords_869E80(Node* node, uint32_t propertyIndex, uint32_t* out)
	{
		if (node && Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)out);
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
	static Node* ParentNode(Node* node)
	{
		return node ? node->m_Parent : nullptr;
	}
	static MotionLayer* MotionParent(Node* node)
	{
		Node* const parent = ParentNode(node);
		return parent ? dynamic_cast<MotionLayer*>(parent) : nullptr;
	}
	static AnimLayer* AnimParent(Node* node)
	{
		Node* const parent = ParentNode(node);
		return parent ? dynamic_cast<AnimLayer*>(parent) : nullptr;
	}
	static uint32_t& NodeWordRef(Node* node, const int byteOffset)
	{
		return *reinterpret_cast<uint32_t*>((char*)node + byteOffset);
	}
	static float& NodeFloatRef(Node* node, const int byteOffset)
	{
		return *reinterpret_cast<float*>((char*)node + byteOffset);
	}
	static uint32_t NodeWordVal(Node* node, const int byteOffset)
	{
		return node ? NodeWordRef(node, byteOffset) : 0;
	}
	static bool IsPlayerNode(Node* node)
	{
		return node && ParamWord(node, 0x20) == ParamWord(CommonScriptNode, 0x84);
	}

	//  Purpose: float sine polynomial (@0x465AA0, callee-free
	//  leaf; bird_aictrl Helper_465AA0 copy).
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
	//  the sine leaf above.
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Purpose: quaternion slerp (@0x46C070; camera_basic_ai
	//  Helper_46C070 copy).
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

	//  Purpose: Hamilton quaternion product (bird_aictrl
	//  QuatMul copy): out = a (x) b, x/y/z/w order.
	static void QuatMul(const float* a, const float* b, float* out)
	{
		const float a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3];
		const float b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3];
		out[0] = a3 * b0 + b3 * a0 + (b2 * a1 - a2 * b1);
		out[1] = b1 * a3 + a1 * b3 + (a2 * b0 - b2 * a0);
		out[2] = a2 * b3 + b2 * a3 + (b1 * a0 - a1 * b0);
		out[3] = a3 * b3 - (a0 * b0 + a2 * b2 + a1 * b1);
	}

	//  Purpose: ListStorage-backed list access by type index
	//  (65 = list(entity); powerup_ctrl precedent).
	static int ListElemSizeByType(const int typeIndex)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[typeIndex];
		return type ? *(const int*)((const char*)type + 0x24) : 0;
	}
	static std::vector<char>* RawListByType(const uint32_t listWord)
	{
		if (!listWord || listWord < 0x1000000)
			return nullptr;
		return (std::vector<char>*)(uintptr_t)listWord;
	}
	static int ListCountByType(const int typeIndex, const uint32_t listWord)
	{
		std::vector<char>* const list = RawListByType(listWord);
		const int elemSize = ListElemSizeByType(typeIndex);
		if (!list || elemSize <= 0)
			return 0;
		return (int)(list->size() / ((size_t)elemSize * 4));
	}
	static uint32_t ListElemByType(const int typeIndex, const uint32_t listWord, const int index)
	{
		std::vector<char>* const list = RawListByType(listWord);
		const int elemSize = ListElemSizeByType(typeIndex);
		if (!list || elemSize <= 0 || index < 0)
			return 0;
		const size_t stride = (size_t)elemSize * 4;
		if (((size_t)index + 1) * stride > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * stride);
	}
	static Node* ListElemNode65(const uint32_t listWord, const int index)
	{
		return (Node*)(uintptr_t)ListElemByType(65, listWord, index);
	}
	static uint32_t StructWord(const uint32_t structPtr, const int byteOffset)
	{
		return structPtr ? *(const uint32_t*)(uintptr_t)(structPtr + byteOffset) : 0;
	}

	//  Purpose: native @0x62E110 flag helper (barrel_
	//  respawn_manager copy): bail when Common params[0x88]
	//  set or target null; else SetFlags(flags & 0xFFE).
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

	//  Purpose: native @0x62E140 flag helper (traffic_vehicle_
	//  placeholder copy): bail when target equals Common
	//  params+0x84, params+0x88 != 0, or target null; else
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

	//  Purpose: native @0x62E180 flag helper (traffic_vehicle_
	//  placeholder copy): when pair[0] is non-null, node
	//  SetFlags((flags & 0xFFF) | pair[1]) via @0x500BE0.
	static void Helper_62E180(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}


	//  Purpose: native @0x62E1B0 flag helper (cdecl
	//  (thread, pair) with pair = {nodeWord, maskWord}):
	//  when pair[0] non-null, node
	//  SetFlags((flags & ~mask) & 0xFFF) via @0x500BE0.
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & ~pair[1]) & 0xFFF));
	}

	//  Purpose: native @0x51DCC0 (thread unused): if
	//  params[0x7C] params[0x20] word clear, poll 0xA2B
	//  on params[0x70] node into buf0 and send -13
	//  {75.0f, buf0 + 50.0f} to params[0x78] node;
	//  else send -13 {75.0f, 50.0f} to it.
	static void Helper_51DCC0(ScriptThread* thread)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		float buf[3] = { 0.0f, 75.0f, 0.0f };
		if (ParamWord(ParamNode(node, 0x7c), 0x20) == 0)
		{
			PollFloat_86A6A0(ParamNode(node, 0x70), 0xa2b, buf[0]);
			buf[2] = buf[0] + 50.0f;
		}
		else
		{
			buf[2] = 50.0f;
		}
		SendScript_869E60(ParamNode(node, 0x78), -13, &buf[1]);
	}

	//  Purpose: native @0x51DD30 (thread unused): like
	//  Helper_51DCC0 but send -14 {params[0x8] word,
	//  75.0f, poll-or-50} to params[0x78] node.
	static void Helper_51DD30(ScriptThread* thread)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		float buf[3] = { 0.0f, 75.0f, 0.0f };
		if (ParamWord(ParamNode(node, 0x7c), 0x20) == 0)
		{
			PollFloat_86A6A0(ParamNode(node, 0x70), 0xa2b, buf[0]);
			buf[2] = buf[0] + 50.0f;
		}
		else
		{
			buf[2] = 50.0f;
		}
		uint32_t sbuf[3] = { ParamWord(node, 0x8), 0, 0 };
		std::memcpy(&sbuf[1], &buf[1], sizeof(buf[1]));
		std::memcpy(&sbuf[2], &buf[2], sizeof(buf[2]));
		SendScript_869E60(ParamNode(node, 0x78), -14, sbuf);
	}

	//  Purpose: native @0x51D760 (thread): latch
	//  params[0x40] into params[0x8] (marker 0) and
	//  params[0x34] (marker 7). HasPropertyId(Cache
	//  params[0xC8]) on params[0x40] node clear:
	//  marker 1 params[0xC] = params[0x8], marker 4
	//  params[0x74] params[0x1C] = same, send -45 {0}
	//  to params[0x74] node. Set: poll prop 6 on the
	//  0x40 node, poll prop 4 on its result, marker 1
	//  params[0xC] = poll4, marker 4 latch = poll4,
	//  send -45 {3} to params[0x74] node. No saved
	//  callstack after the send and params[0x8]
	//  changed: marker 0xF on params[0x80] node, its
	//  params[0x5C] = 10.0f.
	static void Helper_51D760(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t old8 = ParamWord(node, 0x8);
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0x8, ParamWord(node, 0x40));
		if (node)
			node->_86B4B0(7);
		SetParamWord(node, 0x34, ParamWord(node, 0x8));
		Node* const node40 = ParamNode(node, 0x40);
		int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xc8) };
		if (node40)
			node40->HasPropertyId(ga);
		if (ga[0] == 0)
		{
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0xc, ParamWord(node, 0x8));
			Node* const node74 = ParamNode(node, 0x74);
			if (node74)
				node74->_86B4B0(4);
			SetParamWord(ParamNode(node74, 0x18), 0x1c, ParamWord(node, 0x8));
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node74, -45, buf);
		}
		else
		{
			uint32_t poll6 = 0, poll4 = 0;
			PollWord_869E80(node40, 6, poll6);
			PollWord_869E80((Node*)(uintptr_t)poll6, 4, poll4);
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0xc, poll4);
			Node* const node74 = ParamNode(node, 0x74);
			if (node74)
				node74->_86B4B0(4);
			SetParamWord(ParamNode(node74, 0x18), 0x1c, poll4);
			uint32_t buf[1] = { 3 };
			SendScript_869E60(node74, -45, buf);
		}
		if (!thread->HasSavedCallStack() && old8 != ParamWord(node, 0x8))
		{
			Node* const node80 = ParamNode(node, 0x80);
			if (node80)
				node80->_86B4B0(0xf);
			SetParamFloat(ParamNode(node80, 0x18), 0x5c, 10.0f);
		}
	}

	//  Purpose: native @0x51D430 (thread, int* mode):
	//  parent params[0x14] != 7: poll prop 0x22 on
	//  parent params[0x58] node set -> mode = 6.
	//  Mode sends to params[0x78] node: 0 -> -19 {0},
	//  1 -> -20 {params[0x8]}, 2 -> -21 {params[0x8]},
	//  4 -> -19 {params[0x8]}, 5 -> -22 {0},
	//  6 -> -23 {params[0x8]}; saved bail. Then latch
	//  from params[0x78] params[0x2C]/[0x30] (or zero
	//  params[0x74] params[0x1C] with marker 4 when
	//  0x2C clear): marker 0 params[0x8], marker 7
	//  params[0x34], marker 1 params[0xC]; params
	//  [0x60] set -> poll6 on node, poll5 on its
	//  result into params[0xC]; marker 4 latch
	//  params[0x74] params[0x1C], send -45 {3} to
	//  params[0x74] node. No saved and params[0x8]
	//  changed: marker 0xA on params[0x80] node, its
	//  params[0x38] = 0. HasPropertyId(Cache
	//  params[0xCC]) on params[0x8] node set, poll
	//  prop 0 on it == 0xE, Cache params[0xA8] != 2
	//  and params[0x7C] params[0x28] set: retry loop
	//  (max 3) polling 0x10F2 on params[0x7C]
	//  params[0x20] node (0 < v < 6 exits), send -46
	//  {0} to params[0x7C] node, marker 0x22 params
	//  [0x94] = 1 on it, send -28 {retry, 0, 1} to it.
	static void Helper_51D430(ScriptThread* thread, int* modePtr)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		int mode = modePtr ? *modePtr : 0;
		if (ParamWord(parent, 0x14) != 7)
		{
			uint32_t pv = 0;
			PollWord_869E80(ParamNode(parent, 0x58), 0x22, pv);
			if (pv != 0)
				mode = 6;
		}
		const uint32_t old8 = ParamWord(node, 0x8);
		Node* const node78 = ParamNode(node, 0x78);
		int sendId = 0;
		uint32_t sendWord = 0;
		bool doSend = true;
		switch (mode)
		{
		case 0: sendId = -19; sendWord = 0; break;
		case 1: sendId = -20; sendWord = old8; break;
		case 2: sendId = -21; sendWord = old8; break;
		case 4: sendId = -19; sendWord = old8; break;
		case 5: sendId = -22; sendWord = 0; break;
		case 6: sendId = -23; sendWord = old8; break;
		default: doSend = false; break;
		}
		if (doSend)
		{
			uint32_t buf[1] = { sendWord };
			SendScript_869E60(node78, sendId, buf);
			if (thread->HasSavedCallStack())
				return;
		}
		const uint32_t word2c = ParamWord(ParamNode(node78, 0x18), 0x2c);
		Node* const node74 = ParamNode(node, 0x74);
		if (word2c == 0)
		{
			if (node)
				node->_86B4B0(4);
			SetParamWord(ParamNode(node74, 0x18), 0x1c, 0);
			return;
		}
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0x8, word2c);
		if (node)
			node->_86B4B0(7);
		SetParamWord(node, 0x34, ParamWord(node, 0x8));
		uint32_t latch = ParamWord(ParamNode(node78, 0x18), 0x30);
		if (node)
			node->_86B4B0(1);
		SetParamWord(node, 0xc, latch);
		if (ParamWord(node, 0x8) != 0)
		{
			if (ParamWord(node, 0x60) != 0)
			{
				uint32_t poll6 = 0, poll5 = 0;
				PollWord_869E80(node, 6, poll6);
				PollWord_869E80((Node*)(uintptr_t)poll6, 5, poll5);
				if (node)
					node->_86B4B0(1);
				SetParamWord(node, 0xc, poll5);
				latch = poll5;
			}
			if (node74)
				node74->_86B4B0(4);
			SetParamWord(ParamNode(node74, 0x18), 0x1c, latch);
			uint32_t buf[1] = { 3 };
			SendScript_869E60(node74, -45, buf);
			if (!thread->HasSavedCallStack())
			{
				if (old8 != ParamWord(node, 0x8))
				{
					Node* const node80 = ParamNode(node, 0x80);
					if (node80)
						node80->_86B4B0(0xa);
					SetParamWord(ParamNode(node80, 0x18), 0x38, 0);
				}
				Node* const node8 = ParamNode(node, 0x8);
				int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
				if (node8)
					node8->HasPropertyId(ga);
				uint32_t pv0 = 0;
				if (ga[0] != 0)
					PollWord_869E80(node8, 0, pv0);
				if (ga[0] != 0 && pv0 == 0xe && ParamWord(CacheScriptNode, 0xa8) != 2
					&& ParamWord(ParamNode(node, 0x7c), 0x28) != 0)
				{
					Node* const target20 = ParamNode(ParamNode(node, 0x7c), 0x20);
					Node* const node7c = ParamNode(node, 0x7c);
					for (int retry = 0;; ++retry)
					{
						uint32_t v10f2 = 0;
						PollWord_86A6A0(target20, 0x10f2, v10f2);
						if ((int32_t)v10f2 > 0)
						{
							PollWord_86A6A0(target20, 0x10f2, v10f2);
							if ((int32_t)v10f2 < 6)
								return;
						}
						if (retry > 2)
							return;
						SendScript_869E60(node7c, -46, nullptr);
						if (thread->HasSavedCallStack())
							return;
						if (node)
							node->_86B4B0(0x22);
						SetParamWord(ParamNode(node7c, 0x18), 0x94, 1);
						uint32_t buf[3] = { (uint32_t)retry, 0, 1 };
						SendScript_869E60(node7c, -28, buf);
						if (thread->HasSavedCallStack())
							return;
					}
				}
			}
		}
	}

	//  Purpose: native @0x51DA60 (thread, int* arg):
	//  parent params[0x48] params[0x6C] == 0x2B: poll
	//  prop 5 on params[0x70] node, send -15 {poll5,
	//  150.0f} to it. Params[0x7C] params[0x20] clear:
	//  send -10 {360.0f, 1.5f} to params[0x78] node.
	//  Parent params[0x14] == 7: HasPropertyId(Cache
	//  params[0xCC]) on params[0x70] node clear ->
	//  marker 8 on node, params[0x78] params[0x28] = 0;
	//  poll prop 0 on parent params[0x48] node == 0 ->
	//  poll 0x372 on it, poll 0xA7A on its result ==
	//  0x1C -> same clear; poll prop 0 != 0x13 ->
	//  clear. Else send -24 {*arg, poll7 on params
	//  [0x70] node, pollA2B on it + params[0x7C]
	//  params[0x20] params[0x8C] float} to params
	//  [0x78] node. Parent != 7: send -10 {params
	//  [0x38] float, pollA2B + 0x8C float} to params
	//  [0x78] node.
	static void Helper_51DA60(ScriptThread* thread, int* argPtr)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node70 = ParamNode(node, 0x70);
		Node* const node78 = ParamNode(node, 0x78);
		Node* const parent48 = ParamNode(parent, 0x48);
		if (ParamWord(ParamNode(parent48, 0x18), 0x6c) == 0x2b)
		{
			uint32_t poll5 = 0;
			PollWord_869E80(node70, 5, poll5);
			float buf[2];
			std::memcpy(&buf[0], &poll5, sizeof(buf[0]));
			buf[1] = 150.0f;
			SendScript_869E60(node70, -15, buf);
			return;
		}
		if (ParamWord(ParamNode(node, 0x7c), 0x20) == 0)
		{
			float buf[2] = { 360.0f, 1.5f };
			SendScript_869E60(node78, -10, buf);
			return;
		}
		if (ParamWord(parent, 0x14) == 7)
		{
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
			if (node70)
				node70->HasPropertyId(ga);
			auto clearLatch = [&]() {
				if (node)
					node->_86B4B0(8);
				SetParamWord(ParamNode(ParamNode(node, 0x78), 0x18), 0x28, 0);
			};
			if (ga[0] == 0)
			{
				clearLatch();
				return;
			}
			uint32_t pv0 = 0;
			PollWord_869E80(parent48, 0, pv0);
			if (pv0 == 0)
			{
				uint32_t v372 = 0, vA7A = 0;
				PollWord_86A6A0(parent48, 0x372, v372);
				PollWord_86A6A0((Node*)(uintptr_t)v372, 0xa7a, vA7A);
				if (vA7A == 0x1c)
				{
					clearLatch();
					return;
				}
			}
			else
			{
				PollWord_869E80(parent48, 0, pv0);
				if (pv0 != 0x13)
				{
					clearLatch();
					return;
				}
			}
			uint32_t poll7 = 0;
			PollWord_869E80(node70, 7, poll7);
			float sum = 0.0f;
			PollFloat_86A6A0(node70, 0xa2b, sum);
			sum += ParamFloat(ParamNode(ParamNode(node, 0x7c), 0x20), 0x8c);
			uint32_t buf[4] = { argPtr ? (uint32_t)*argPtr : 0, poll7, 0, 0 };
			std::memcpy(&buf[2], &sum, sizeof(sum));
			SendScript_869E60(node78, -24, buf);
			return;
		}
		{
			float first = ParamFloat(node, 0x38);
			float sum = 0.0f;
			PollFloat_86A6A0(node70, 0xa2b, sum);
			sum += ParamFloat(ParamNode(ParamNode(node, 0x7c), 0x20), 0x8c);
			float buf[2] = { first, sum };
			SendScript_869E60(node78, -10, buf);
		}
	}

	//  Purpose: native @0x51DE40 (thread, uint* out):
	//  *out = 1; parent word != Common params[0x84]
	//  -> *out stays 1... wait: when parent word
	//  differs *out = 1 and return. Else inspect
	//  parent params[0x6C] node's params[0x14] mode:
	//  {0xB,0xD,0xE,0x11,0x13} or (0x10 with Cache2B0
	//  params[0x1A8]/[0x1AC] both 0.0f) -> *out = 0.
	static void Helper_51DE40(ScriptThread* thread, uint32_t* out)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (!out)
			return;
		*out = 1;
		if ((uint32_t)(uintptr_t)parent != ParamWord(CommonScriptNode, 0x84))
			return;
		Node* const node6c = ParamNode(parent, 0x6c);
		const uint32_t mode14 = ParamWord(node6c, 0x14);
		bool zero = (mode14 == 0xb || mode14 == 0xd || mode14 == 0xe || mode14 == 0x11 || mode14 == 0x13);
		if (mode14 == 0x10)
		{
			Node* const cache2b0 = ParamNode(CacheScriptNode, 0x2b0);
			zero = ParamFloat(cache2b0, 0x1a8) == 0.0f && ParamFloat(cache2b0, 0x1ac) == 0.0f;
		}
		if (zero && node6c)
			*out = 0;
	}

	//  Purpose: native @0x51DDB0 (thread unused):
	//  params[0x7C] params[0x20] clear -> send -11
	//  {360.0f, 1.5f} to params[0x78] node; else send
	//  -11 {params[0x38] float, pollA2B on params
	//  [0x7C] params[0x20] node + its params[0x8C]
	//  float} to params[0x78] node.
	static void Helper_51DDB0(ScriptThread* thread)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node7c20 = ParamNode(ParamNode(node, 0x7c), 0x20);
		if (!node7c20)
		{
			float buf[2] = { 360.0f, 1.5f };
			SendScript_869E60(ParamNode(node, 0x78), -11, buf);
			return;
		}
		float sum = 0.0f;
		PollFloat_86A6A0(node7c20, 0xa2b, sum);
		sum += ParamFloat(ParamNode(node7c20, 0x18), 0x8c);
		float buf[2] = { ParamFloat(node, 0x38), sum };
		SendScript_869E60(ParamNode(node, 0x78), -11, buf);
	}

	//  Purpose: native @0x51D950 (thread unused):
	//  parent params[0x48] params[0x6C] == 0x2B: poll
	//  prop 5 on params[0x70] node, send -15 {poll5,
	//  150.0f} to it. Params[0x7C] params[0x20] clear:
	//  send -10 {360.0f, 1.5f} to params[0x78] node.
	//  Else first word = poll5 on params[0x70] node
	//  (parent mode 7) or params[0x38] float, second =
	//  pollA2B on params[0x7C] params[0x20] node +
	//  its params[0x8C] float; send -10 to params
	//  [0x78] node.
	static void Helper_51D950(ScriptThread* thread)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node70 = ParamNode(node, 0x70);
		Node* const node78 = ParamNode(node, 0x78);
		Node* const parent48 = ParamNode(parent, 0x48);
		if (ParamWord(ParamNode(parent48, 0x18), 0x6c) == 0x2b)
		{
			uint32_t poll5 = 0;
			PollWord_869E80(node70, 5, poll5);
			float buf[2];
			std::memcpy(&buf[0], &poll5, sizeof(buf[0]));
			buf[1] = 150.0f;
			SendScript_869E60(node70, -15, buf);
			return;
		}
		Node* const node7c20 = ParamNode(ParamNode(node, 0x7c), 0x20);
		if (!node7c20)
		{
			float buf[2] = { 360.0f, 1.5f };
			SendScript_869E60(node78, -10, buf);
			return;
		}
		float first = 0.0f;
		if (ParamWord(parent, 0x14) == 7)
		{
			uint32_t poll5 = 0;
			PollWord_869E80(node70, 5, poll5);
			std::memcpy(&first, &poll5, sizeof(first));
		}
		else
		{
			first = ParamFloat(node, 0x38);
		}
		float sum = ParamFloat(ParamNode(node7c20, 0x18), 0x8c);
		float pollA2B = 0.0f;
		PollFloat_86A6A0(node7c20, 0xa2b, pollA2B);
		sum += pollA2B;
		float buf[2] = { first, sum };
		SendScript_869E60(node78, -10, buf);
	}

	//  Purpose: native @0x51D8B0 (thread unused):
	//  parent params[0x48] params[0x6C] == 0x2B: poll
	//  prop 5 on params[0x70] node, send -15 {poll5,
	//  150.0f} to it. Else poll5/poll6 on params
	//  [0x70] node, send -10 {poll5, poll6} to params
	//  [0x78] node.
	static void Helper_51D8B0(ScriptThread* thread)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node70 = ParamNode(node, 0x70);
		Node* const node78 = ParamNode(node, 0x78);
		Node* const parent48 = ParamNode(parent, 0x48);
		uint32_t poll5 = 0;
		PollWord_869E80(node70, 5, poll5);
		if (ParamWord(ParamNode(parent48, 0x18), 0x6c) == 0x2b)
		{
			float buf[2];
			std::memcpy(&buf[0], &poll5, sizeof(buf[0]));
			buf[1] = 150.0f;
			SendScript_869E60(node70, -15, buf);
			return;
		}
		uint32_t poll6 = 0;
		PollWord_869E80(node70, 6, poll6);
		float buf[2];
		std::memcpy(&buf[0], &poll5, sizeof(buf[0]));
		std::memcpy(&buf[1], &poll6, sizeof(buf[1]));
		SendScript_869E60(node78, -10, buf);
	}

	//  Purpose: native @0x51D250 SetUsingSecretFaction
	//  (placeholder copy): StoreProperty(19, &current,
	//  tTRUTH), then set/clear bit 23 of word+0x94.
	static void Helper_51D250(Node* node, const bool use)
	{
		if (!node)
			return;
		bool current = ((NodeWordVal(node, 0x94) >> 23) & 1) != 0;
		node->StoreProperty(19, &current, tTRUTH);
		uint32_t& word = NodeWordRef(node, 0x94);
		if (use)
			word |= 0x800000u;
		else
			word &= ~0x800000u;
	}

	//  Purpose: field_60 handler native @0x51D2A0 (park
	//  handler): state 0 parks (state 1, Sleeping set /
	//  SleepRealTime clear, scene-time read when old
	//  SleepRealTime bit was clear, deadline -1);
	//  states 1/2 gate 2 (-1 pop @0x48E470, 1 stays,
	//  else parks); other states pop.
	static void Handler_51D2A0(ScriptThread* thread)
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
		const bool wasRealTime = thread->IsSleepRealTime();
		thread->SetSleepFlags(true, false);
		if (!wasRealTime)
			thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: state @0x51D310: pair-clear (@0x629490,
	//  Common current) params[0x8], marker 0, store
	//  back; no saved: same for params[0xC] (marker 1);
	//  no saved: same for params[0x40] (marker 0xA);
	//  Decrease.
	static void State_51D310(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto pairClear = [&](const int byteOffset, const int marker) {
			uint32_t pair[2] = { ParamWord(node, byteOffset), ParamWord(node, byteOffset) };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (node)
				node->_86B4B0(marker);
			SetParamWord(node, byteOffset, pair[0]);
		};
		pairClear(0x8, 0);
		if (!thread->HasSavedCallStack())
		{
			pairClear(0xc, 1);
			if (!thread->HasSavedCallStack())
				pairClear(0x40, 0xa);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x51D3D0: marker 0, params[0x8]
	//  = 0, Decrease.
	static void State_51D3D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0x8, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x51D400 / @0x520740: params
	//  [0x44] set -> send -68 {0} to params[0x7C] node;
	//  Decrease.
	static void State_51D400(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x44) != 0)
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node, 0x7c), -68, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x520740: same shape as
	//  State_51D400 (params[0x44] set -> send -68 {0}
	//  to params[0x7C] node), Decrease.
	static void State_520740(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x44) != 0)
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node, 0x7c), -68, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Handler native @0x51DF00 (thread handler):
	//  jump table @0x51DF88, states 0..3. State 0:
	//  CurrentScriptNode = node, marker 0xE params
	//  [0x50] = -1, gate 1 -> state 2 + SetSleepTime
	//  (-1.0f). States 2/3 gate 3 pop-only. Pop tail is
	//  plain PopFromCallstack.
	static void Handler_51DF00(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 3)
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
			ScriptThread::CurrentScriptNode = node;
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x50, 0xffffffff);
			if (!gate(1))
				return;
			goto SleepTail;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto SleepTail;
		}
		//  states 2/3
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == 1)
				return;
		}
		popTail();
		return;
	SleepTail:
		thread->SetCurrentStackState(2);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: Handler native @0x51DFA0 (thread handler):
	//  jump table @0x51E058, states 0..4. State 0:
	//  CurrentScriptNode = node, marker 0xE params
	//  [0x50] = 1, gate 1, send -22 to params[0x74]
	//  node, gate 2 -> state 3 + SetSleepTime(-1.0f).
	//  States 3/4 gate 4 pop-only. Pop tail plain.
	static void Handler_51DFA0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 4)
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
		Node* const node74 = ParamNode(node, 0x74);
		if (state == 0)
		{
			ScriptThread::CurrentScriptNode = node;
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x50, 1);
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto SleepTail;
		}
		//  states 3/4
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(4);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Case1Body:
		SendScript_869E60(node74, -22, nullptr);
		if (!gate(2))
			return;
	SleepTail:
		thread->SetCurrentStackState(3);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: Handler native @0x51E070 (thread handler):
	//  jump table @0x51E3B4, states 0..0xE. State 0:
	//  CurrentScriptNode = node, marker 0xE params
	//  [0x50] = 9, gate 1. Marker 0xA on params[0x80]
	//  node, its params[0x38] = 0; TriggerGlobalScript
	//  0x60B {0} on params[0x70] node, gate 2. Parent
	//  params[0x14] != 7: send -2 {0} to params[0x7C]
	//  node, gate 3. Marker 4 params[0x18] = 0, marker
	//  3 params[0x14] = 0, marker 4 on params[0x74]
	//  node storing parent word into its params
	//  [0x1C], send -45 {1} to it, gate 4 -> state 5 +
	//  frame-wait. States 5/6 gate 6 -> lab274.
	//  States 7 gate 7 -> lab274. States 8 gate 8 ->
	//  StoreMethodInformation(self, -1,
	//  Handler_5208B0, node, GSA[132]), gate 9 ->
	//  lab274. States 10/11 gate 0xB: params[0x5C]
	//  float > 0 -> marker 0x11, subtract
	//  RealTimePassed; still > 0 -> lab274; <= 0 ->
	//  marker 0x11 again, params[0x5C] = 0,
	//  params[0x58] set -> TriggerGlobalScript 0x41C
	//  {0} on node, gate 0xC -> lab274. States 12
	//  gate 0xC, 13/14 gate 0xE -> lab274. Lab274:
	//  Helper_51DCC0 (CurrentScriptNode = node),
	//  gate 7 (already) -> params[0x78] params[0x28]
	//  set: Helper_51D430(mode from stack buf {4}),
	//  gate 8 -> StoreMethodInformation(self, -1,
	//  Handler_5208B0, node, GSA[132]), gate 9 ->
	//  lab274 loop. Params[0x28] clear: parent
	//  params[0x14] == 7 -> state 0xA + frame-wait;
	//  else state 0xD + sleep deadline scene/real
	//  time + 200 (Sleeping set, SleepRealTime
	//  clear). Pop tail plain.
	static void Handler_51E070(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0xe)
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
		auto frameWaitTail = [&](const int newState) {
			thread->SetCurrentStackState(newState);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		Node* const parent = ParentNode(node);
		Node* const node70 = ParamNode(node, 0x70);
		Node* const node74 = ParamNode(node, 0x74);
		Node* const node78 = ParamNode(node, 0x78);
		Node* const node80 = ParamNode(node, 0x80);
		if (state == 0)
		{
			ScriptThread::CurrentScriptNode = node;
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x50, 9);
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Case2Body;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto Case3Body;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto SleepFrame5;
		}
		if (state == 5 || state == 6)
		{
			if (!gate(6))
				return;
			goto Lab274;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto Lab274;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto Case8Body;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto Lab274;
		}
		if (state == 10 || state == 11)
		{
			if (!gate(0xb))
				return;
			goto Case1011;
		}
		if (state == 12)
		{
			if (!gate(0xc))
				return;
			goto Lab274;
		}
		//  states 13/14
		if (!gate(0xe))
			return;
		goto Lab274;
	Case1Body:
		if (node80)
			node80->_86B4B0(0xa);
		SetParamWord(ParamNode(node80, 0x18), 0x38, 0);
		{
			uint32_t buf[1] = { 0 };
			if (node70)
				node70->TriggerGlobalScript(0x60b, buf);
		}
		if (!gate(2))
			return;
	Case2Body:
		if (ParamWord(parent, 0x14) != 7)
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node, 0x7c), -2, buf);
			if (!gate(3))
				return;
		}
	Case3Body:
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x18, 0);
		if (node)
			node->_86B4B0(3);
		SetParamWord(node, 0x14, 0);
		if (node74)
			node74->_86B4B0(4);
		SetParamWord(ParamNode(node74, 0x18), 0x1c, (uint32_t)(uintptr_t)parent);
		{
			uint32_t buf[1] = { 1 };
			SendScript_869E60(node74, -45, buf);
		}
		if (!gate(4))
			return;
	SleepFrame5:
		frameWaitTail(5);
		return;
	Case8Body:
		thread->StoreMethodInformation(&Handler_51E070, -1, &Handler_5208B0, node, (Scriptbaked*)GlobalScriptsArray[132]);
		if (!gate(9))
			return;
		goto Lab274;
	Case1011:
		if (ParamFloat(node, 0x5c) > 0.0f)
		{
			if (node)
				node->_86B4B0(0x11);
			const float nv = ParamFloat(node, 0x5c) - Scene::RealTimePassed;
			SetParamFloat(node, 0x5c, nv);
			if (nv > 0.0f)
				goto Lab274;
			if (node)
				node->_86B4B0(0x11);
			SetParamFloat(node, 0x5c, 0.0f);
			if (ParamWord(node, 0x58) != 0)
			{
				uint32_t buf[1] = { 0 };
				if (node)
					node->TriggerGlobalScript(0x41c, buf);
				if (!gate(0xc))
					return;
			}
		}
		goto Lab274;
	Lab274:
		while (true)
		{
			{
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = node;
				Helper_51DCC0(thread);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			}
			if (!gate(7))
				return;
			if (ParamWord(ParamNode(node78, 0x18), 0x28) == 0)
			{
				if (ParamWord(parent, 0x14) == 7)
				{
					frameWaitTail(0xa);
					return;
				}
				thread->SetCurrentStackState(0xd);
				thread->SetSleepFlags(true, false);
				thread->SetSleepUntil(thread->GetSceneTime() + 200);
				return;
			}
			{
				int modeBuf[1] = { 4 };
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = node;
				Helper_51D430(thread, modeBuf);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			}
			if (!gate(8))
				return;
			thread->StoreMethodInformation(&Handler_51E070, -1, &Handler_5208B0, node, (Scriptbaked*)GlobalScriptsArray[132]);
			if (!gate(9))
				return;
		}
	}

	//  Purpose: Handler native @0x51E3F0 (thread handler):
	//  jump table @0x51E618, states 0..0xB. State 0:
	//  CurrentScriptNode = node, marker 0xE params
	//  [0x50] = 0xB, gate 1 -> state 2 + frame-wait.
	//  States 2/3 gate 3: TriggerGlobalScript 0x608
	//  {0} on params[0x70] node, gate 4,
	//  TriggerGlobalScript 0x60D {0} on it, gate 5,
	//  send -45 {3} to params[0x74] node, gate 6,
	//  send -30 {0} to it, gate 7. Params[0x44] set:
	//  send -49 {0} to params[0x7C] node, gate 8.
	//  Segment: params[0x74] params[0x10] clear ->
	//  TriggerGlobalScript 0x233 {parent word} on
	//  node, gate 9. Tail: state 0xA +
	//  SetSleepTime(0.2f). States 10/11 gate 0xB ->
	//  segment. Pop tail plain.
	static void Handler_51E3F0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0xb)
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
		Node* const parent = ParentNode(node);
		Node* const node70 = ParamNode(node, 0x70);
		Node* const node74 = ParamNode(node, 0x74);
		if (state == 0)
		{
			ScriptThread::CurrentScriptNode = node;
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x50, 0xb);
			if (!gate(1))
				return;
			goto SleepFrame2;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto SleepFrame2;
		}
		if (state == 2 || state == 3)
		{
			if (!gate(3))
				return;
			goto Case3Body;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto Case4Body;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto Case5Body;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto Case6Body;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto Case7Body;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto Segment;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto SleepTail;
		}
		//  states 10/11
		if (!gate(0xb))
			return;
		goto Segment;
	SleepFrame2:
		thread->SetCurrentStackState(2);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	Case3Body:
		{
			uint32_t buf[1] = { 0 };
			if (node70)
				node70->TriggerGlobalScript(0x608, buf);
		}
		if (!gate(4))
			return;
	Case4Body:
		{
			uint32_t buf[1] = { 0 };
			if (node70)
				node70->TriggerGlobalScript(0x60d, buf);
		}
		if (!gate(5))
			return;
	Case5Body:
		{
			uint32_t buf[1] = { 3 };
			SendScript_869E60(node74, -45, buf);
		}
		if (!gate(6))
			return;
	Case6Body:
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node74, -30, buf);
		}
		if (!gate(7))
			return;
	Case7Body:
		if (ParamWord(node, 0x44) != 0)
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node, 0x7c), -49, buf);
			if (!gate(8))
				return;
		}
	Segment:
		if (ParamWord(ParamNode(node74, 0x18), 0x10) == 0)
		{
			uint32_t buf[1] = { (uint32_t)(uintptr_t)parent };
			if (node)
				node->TriggerGlobalScript(0x233, buf);
			if (!gate(9))
				return;
		}
	SleepTail:
		thread->SetCurrentStackState(0xa);
		thread->SetSleepTime(0.2f, false);
	}

	//  Purpose: Handler native @0x51E890 (thread handler):
	//  jump table @0x51E96Cxx, states 0..4. State 0:
	//  CurrentScriptNode = node, marker 0xE params
	//  [0x50] = 0, gate 1, send -22 to params[0x74]
	//  node, gate 2 -> install tail. Tail: marker 0
	//  params[0x8] = 0, state 3,
	//  PushToCallStack(Handler_51DFA0, 0, node,
	//  GSA[132]) (@0x48E700). State 4 gate 4 ->
	//  install tail. Pop tail plain.
	static void Handler_51E890(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 4)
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
		Node* const node74 = ParamNode(node, 0x74);
		if (state == 0)
		{
			ScriptThread::CurrentScriptNode = node;
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x50, 0);
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto InstallTail;
		}
		//  states 3/4 (shared gate-4 entry @0x51E911)
		if (!gate(4))
			return;
		goto InstallTail;
	Case1Body:
		SendScript_869E60(node74, -22, nullptr);
		if (!gate(2))
			return;
	InstallTail:
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0x8, 0);
		thread->SetCurrentStackState(3);
		thread->PushToCallStack(&Handler_51DFA0, 0, node, (Scriptbaked*)GlobalScriptsArray[132]);
	}

	//  Purpose: state @0x51E650: marker 0xA, params
	//  [0x40] = *args word. Args set: Helper_51D760
	//  (CurrentScriptNode = node); no saved ->
	//  StoreMethodInformation(Handler_51E3F0, -1,
	//  null, node, GSA[132]). Args clear:
	//  TriggerGlobalScript 0x60B on params[0x70]
	//  node (null args); no saved ->
	//  TriggerGlobalScript 0x60A {0} on it; no saved
	//  -> send -2 {0} to params[0x7C] node; no saved
	//  -> marker 0 params[0x8] = 0, marker 0xA params
	//  [0x40] = 0, StoreMethodInformation(same).
	//  Decrease.
	static void State_51E650(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node70 = ParamNode(node, 0x70);
		if (node)
			node->_86B4B0(0xa);
		const uint32_t argWord = args ? *(const uint32_t*)args : 0;
		SetParamWord(node, 0x40, argWord);
		if (argWord != 0)
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D760(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!thread->HasSavedCallStack())
				thread->StoreMethodInformation(&Handler_51E3F0, -1, nullptr, node, (Scriptbaked*)GlobalScriptsArray[132]);
		}
		else
		{
			if (node70)
				node70->TriggerGlobalScript(0x60b, nullptr);
			if (!thread->HasSavedCallStack())
			{
				uint32_t buf[1] = { 0 };
				if (node70)
					node70->TriggerGlobalScript(0x60a, buf);
				if (!thread->HasSavedCallStack())
				{
					SendScript_869E60(ParamNode(node, 0x7c), -2, buf);
					if (!thread->HasSavedCallStack())
					{
						if (node)
							node->_86B4B0(0);
						SetParamWord(node, 0x8, 0);
						if (node)
							node->_86B4B0(0xa);
						SetParamWord(node, 0x40, 0);
						thread->StoreMethodInformation(&Handler_51E3F0, -1, nullptr, node, (Scriptbaked*)GlobalScriptsArray[132]);
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x51E980: marker 0xA, params
	//  [0x40] = *args word. Args set: Helper_51D760;
	//  no saved -> StoreMethodInformation
	//  (Handler_51E890, 0, Handler_51E3F0, node,
	//  GSA[132]). Args clear: TriggerGlobalScript
	//  0x60B (null) then 0x60A {0} on params[0x70]
	//  node (saved-gated). Decrease.
	static void State_51E980(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node70 = ParamNode(node, 0x70);
		if (node)
			node->_86B4B0(0xa);
		const uint32_t argWord = args ? *(const uint32_t*)args : 0;
		SetParamWord(node, 0x40, argWord);
		if (argWord != 0)
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D760(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!thread->HasSavedCallStack())
				thread->StoreMethodInformation(&Handler_51E890, 0, &Handler_51E3F0, node, (Scriptbaked*)GlobalScriptsArray[132]);
		}
		else
		{
			if (node70)
				node70->TriggerGlobalScript(0x60b, nullptr);
			if (!thread->HasSavedCallStack())
			{
				uint32_t buf[1] = { 0 };
				if (node70)
					node70->TriggerGlobalScript(0x60a, buf);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x51E720: marker 0 params
	//  [0x8] = 0, marker 0xA params[0x40] = 0, send
	//  -2 {0} to params[0x7C] node; saved-gated
	//  TriggerGlobalScript 0x635/0x60B/0x60A {0} on
	//  params[0x70] node; no saved ->
	//  StoreMethodInformation(Handler_51E3F0, -1,
	//  null, node, GSA[132]); Decrease.
	static void State_51E720(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node70 = ParamNode(node, 0x70);
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0x8, 0);
		if (node)
			node->_86B4B0(0xa);
		SetParamWord(node, 0x40, 0);
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node, 0x7c), -2, buf);
		}
		if (!thread->HasSavedCallStack())
		{
			uint32_t buf[1] = { 0 };
			if (node70)
				node70->TriggerGlobalScript(0x635, buf);
			if (!thread->HasSavedCallStack())
			{
				if (node70)
					node70->TriggerGlobalScript(0x60b, buf);
				if (!thread->HasSavedCallStack())
				{
					if (node70)
						node70->TriggerGlobalScript(0x60a, buf);
					if (!thread->HasSavedCallStack())
						thread->StoreMethodInformation(&Handler_51E3F0, -1, nullptr, node, (Scriptbaked*)GlobalScriptsArray[132]);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x51E7C0: marker 0xA params
	//  [0x40] = 0; latch parent params[0x58/4C/28/
	//  6C/5C/48] into params[0x70/74/78/7C/80/84]
	//  (markers 0x14..0x19); StoreMethodInformation
	//  (Handler_51D2A0, 0, Handler_51DF00, node,
	//  GSA[132]); Decrease.
	static void State_51E7C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (node)
			node->_86B4B0(0xa);
		SetParamWord(node, 0x40, 0);
		const int srcOffsets[6] = { 0x58, 0x4c, 0x28, 0x6c, 0x5c, 0x48 };
		const int dstOffsets[6] = { 0x70, 0x74, 0x78, 0x7c, 0x80, 0x84 };
		for (int i = 0; i < 6; ++i)
		{
			if (node)
				node->_86B4B0(0x14 + i);
			SetParamWord(node, dstOffsets[i], ParamWord(parent, srcOffsets[i]));
		}
		thread->StoreMethodInformation(&Handler_51D2A0, 0, &Handler_51DF00, node, (Scriptbaked*)GlobalScriptsArray[132]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x51EA20: StoreMethodInformation
	//  (Handler_51E890, -1, Handler_51DF00, node,
	//  GSA[132]); Decrease.
	static void State_51EA20(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_51E890, -1, &Handler_51DF00, node, (Scriptbaked*)GlobalScriptsArray[132]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x51EA50: StoreMethodInformation
	//  (Handler_51E890, -1, Handler_51E890, node,
	//  GSA[132]); Decrease.
	static void State_51EA50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_51E890, -1, &Handler_51E890, node, (Scriptbaked*)GlobalScriptsArray[132]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x51EA80: StoreMethodInformation
	//  (Handler_51DF00, -1, Handler_51E890, node,
	//  GSA[132]); Decrease.
	static void State_51EA80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_51DF00, -1, &Handler_51E890, node, (Scriptbaked*)GlobalScriptsArray[132]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Handler native @0x51EAB0 (thread handler):
	//  states 0..0x1E, 5 stack words. State 0 adjusts
	//  5, CurrentScriptNode = node, marker 0xE params
	//  [0x50] = 2, gate 1, send -22 to params[0x74]
	//  node, gate 2. Marker 0 params[0x8] = 0; poll
	//  prop 1 on params[0x70] node == 7 -> poll prop 5
	//  on it, marker 8 params[0x38] = poll5; state 3 +
	//  frame-wait. Break-default segment (states
	//  3/4, 9/10, 16/17, 27/28, 29/30): params[0x40]
	//  clear -> poll5/poll6 on params[0x70] node, send
	//  -10 {poll5, poll6} to params[0x78] node, gate
	//  0xB. Params[0x78] params[0x28] clear: slot0 = 0;
	//  params[0x24] node set and poll 0x289 on it == 1
	//  -> slot0 = 1, state 0x10 +
	//  SetSleepTime(0.25f); slot0 set -> same. Else
	//  lab3e6 tail (below). Params[0x28] set: send
	//  -19 {params[0x8]} to params[0x78] node, gate
	//  0xC, marker 0 latch params[0x78] params[0x2C]
	//  into params[0x8], marker 7 params[0x34], world
	//  pos of node into params[0x1C..24] (marker 5),
	//  gate 0xD, marker 6 copy to params[0x28..30],
	//  world-pos diff parent vs params[0x8] node
	//  squared length into params[0x10] (marker 2),
	//  gate 0xE, TriggerGlobalScript 0x608 {0} on
	//  params[0x70] node, gate 0xF -> lab3e6.
	//  Params[0x40] set: send -19 {params[0x8]} to
	//  params[0x78] node -> case5 segment. Case 5:
	//  gate 5, marker 0 params[0x8] = params[0x40],
	//  marker 7 params[0x34], world-pos diff parent
	//  vs params[0x8] node into params[0x10] (marker
	//  2), gate 6, Helper_51D760 (CurrentScriptNode =
	//  node), gate 7, TriggerGlobalScript 0x608 {0}
	//  on params[0x70] node, gate 8 -> state 9 +
	//  SetSleepTime(0.1f). States 0x10/0x11 gate
	//  0x11: parent params[0x24] word set -> send -17
	//  {6.0f} to params[0x78] node, gate 0x12.
	//  Params[0x78] params[0x28] clear -> lab3e6.
	//  Else slots 2/3 = 0, slot4 = -1, gate 0x13 ->
	//  slot3 = 1 -> lab142: slot3 set -> send -19
	//  {params[0x8]} to params[0x78] node, gate 0x18;
	//  marker 0 latch params[0x78] params[0x2C] into
	//  params[0x8], marker 7 params[0x34]; world pos
	//  parent vs node diff, marker 2, params[0x10] =
	//  len2; gate 0x19, TriggerGlobalScript 0x608
	//  {0} on params[0x70] node, gate 0x1A. Loop
	//  (states 22/23 gate 0x17, entered via labecfe):
	//  marker 0x14 on params[0x78] params[0x58]
	//  list node, slot4++, element into slot1; count
	//  exhausted -> lab142. Element == Common
	//  params[0x84]: poll prop 0 on Cache278
	//  params[0x20] node, marker 0 on params[0x24]
	//  node, poll 0x2AB on it, slot2 = nested list
	//  elem (modelled). Else poll prop 5 on element
	//  set and params[0x24] set: same chain plus poll
	//  prop 5 on element and poll 0x2AB on its
	//  result into slot2 (modelled direct). Slot2 ==
	//  4: SetUsingSecretFaction(1) on params[0x24]
	//  node (@0x51D250), poll 0x2AB on parent, marker
	//  2 parent params[0x18] = result, slot3 = 1 ->
	//  lab142. Poll 0x2A8 on params[0x24] node (then
	//  on element) == 0xE, or poll 0x2AB == 0xE, or
	//  poll 0x2A8 == 0x21: poll prop 0xF on element
	//  and prop 1 on its result (twice); first > 0
	//  and second < 5 (modes) -> SetUsingSecret-
	//  Faction, marker 2 parent latch,
	//  TriggerGlobalScript 0x5E7 {slot1} on params
	//  [0x70] node, gate 0x13 -> slot3 = 1 -> lab142.
	//  Else loop. Final polls (prop1 >= 1 and <= 4
	//  chain): TriggerGlobalScript 0x5DF {slot1} on
	//  params[0x84] node, gate 0x14,
	//  TriggerGlobalScript 0x5E9 {0} on params[0x70]
	//  node, gate 0x15 -> state 0x16 +
	//  SetSleepTime(-1.0f). Lab3e6: poll prop 1 on
	//  params[0x70] node != 7 -> state 0x1D +
	//  SetSleepTime(rand*0.1 + 0.2) (@0x484FA0);
	//  == 7 -> state 0x1B + frame-wait. Pop tail:
	//  stack -= 5, pop.
	static void Handler_51EAB0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 5; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x1e)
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
		auto frameWaitTail = [&](const int newState) {
			thread->SetCurrentStackState(newState);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		Node* const parent = ParentNode(node);
		Node* const node70 = ParamNode(node, 0x70);
		Node* const node74 = ParamNode(node, 0x74);
		Node* const node78 = ParamNode(node, 0x78);
		Node* const node24 = ParamNode(parent, 0x24);
		uint32_t bdPv5 = 0, bdPv6 = 0;
		uint32_t bdBuf2[2] = {};
		Vector4f bdWp;
		Node* bdNode8 = nullptr;
		Vector4f bdWpParent, bdWp8;
		float bdDx = 0.0f, bdDy = 0.0f, bdDz = 0.0f;
		uint32_t bdBuf1[1] = {};
		if (state == 0)
		{
			thread->AdjustStackSize(5);
			ScriptThread::CurrentScriptNode = node;
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x50, 2);
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Case2Body;
		}
		if (state == 3 || state == 4)
		{
			if (!gate(4))
				return;
			goto BreakDefault;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto Case5Body;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto Case6Body;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto Case7Body;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto Case8Body;
		}
		if (state == 9 || state == 10)
		{
			if (!gate(10))
				return;
			goto BreakDefault;
		}
		if (state == 0xb)
		{
			if (!gate(0xb))
				return;
			goto Gate11Tail;
		}
		if (state == 0xc)
		{
			if (!gate(0xc))
				return;
			goto Case12Body;
		}
		if (state == 0xd)
		{
			if (!gate(0xd))
				return;
			goto Case13Body;
		}
		if (state == 0xe)
		{
			if (!gate(0xe))
				return;
			goto Case14Body;
		}
		if (state == 0xf)
		{
			if (!gate(0xf))
				return;
			goto Lab3e6;
		}
		if (state == 0x10 || state == 0x11)
		{
			if (!gate(0x11))
				return;
			goto Case1011;
		}
		if (state == 0x12)
		{
			if (!gate(0x12))
				return;
			goto Gate12Tail;
		}
		if (state == 0x13)
		{
			if (!gate(0x13))
				return;
			thread->CurrentLocalSlot(3) = 1;
			goto Lab142;
		}
		if (state == 0x14)
		{
			if (!gate(0x14))
				return;
			goto Case14GateBody;
		}
		if (state == 0x15)
		{
			if (!gate(0x15))
				return;
			goto Sleep16Tail;
		}
		if (state == 0x16 || state == 0x17)
		{
			if (!gate(0x17))
				return;
			goto LabEcfe;
		}
		if (state == 0x18)
		{
			if (!gate(0x18))
				return;
			goto Case18Body;
		}
		if (state == 0x19)
		{
			if (!gate(0x19))
				return;
			goto Case19Body;
		}
		if (state == 0x1a)
		{
			if (!gate(0x1a))
				return;
			goto Lab3e6;
		}
		if (state == 0x1b || state == 0x1c)
		{
			if (!gate(0x1c))
				return;
			goto BreakDefault;
		}
		//  states 0x1D/0x1E (gate 0x1E -> break-default)
		if (!gate(0x1e))
			return;
		goto BreakDefault;
	Case1Body:
		SendScript_869E60(node74, -22, nullptr);
		if (!gate(2))
			return;
	Case2Body:
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0x8, 0);
		{
			uint32_t pv1 = 0;
			PollWord_869E80(node70, 1, pv1);
			if (pv1 == 7)
			{
				uint32_t pv5 = 0;
				PollWord_869E80(node70, 5, pv5);
				if (node)
					node->_86B4B0(8);
				SetParamWord(node, 0x38, pv5);
			}
		}
		frameWaitTail(3);
		return;
	Case5Body:
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0x8, ParamWord(node, 0x40));
		if (node)
			node->_86B4B0(7);
		SetParamWord(node, 0x34, ParamWord(node, 0x8));
		{
			Vector4f wpParent, wp8;
			if (parent)
				parent->GetWorldPos(wpParent);
			Node* const node8 = ParamNode(node, 0x8);
			if (node8)
				node8->GetWorldPos(wp8);
			if (node)
				node->_86B4B0(2);
			const float dx = wpParent.x - wp8.x;
			const float dy = wpParent.y - wp8.y;
			const float dz = wpParent.z - wp8.z;
			SetParamFloat(node, 0x10, dx * dx + dy * dy + dz * dz);
		}
		if (!gate(6))
			return;
	Case6Body:
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D760(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(7))
			return;
	Case7Body:
		{
			uint32_t buf[1] = { 0 };
			if (node70)
				node70->TriggerGlobalScript(0x608, buf);
		}
		if (!gate(8))
			return;
	Case8Body:
		thread->SetCurrentStackState(9);
		thread->SetSleepTime(0.1f, false);
		return;
	BreakDefault:
		if (ParamWord(node, 0x40) == 0)
		{
			bdPv5 = 0; bdPv6 = 0;
			PollWord_869E80(node70, 5, bdPv5);
			PollWord_869E80(node70, 6, bdPv6);
			bdBuf2[0] = bdPv5; bdBuf2[1] = bdPv6;
			SendScript_869E60(node78, -10, bdBuf2);
			if (!gate(0xb))
				return;
		Gate11Tail:
			if (ParamWord(ParamNode(node78, 0x18), 0x28) == 0)
			{
				thread->CurrentLocalSlot(0) = 0;
				if (node24)
				{
					uint32_t v289 = 0;
					PollWord_86A6A0(node24, 0x289, v289);
					if (v289 == 1)
						thread->CurrentLocalSlot(0) = 1;
				}
				if (thread->CurrentLocalSlot(0) != 0)
				{
					thread->SetCurrentStackState(0x10);
					thread->SetSleepTime(0.25f, false);
					return;
				}
				goto Lab3e6;
			}
			{
				uint32_t buf[1] = { ParamWord(node, 0x8) };
				SendScript_869E60(node78, -19, buf);
			}
			if (!gate(0xc))
				return;
		Case12Body:
			if (node)
				node->_86B4B0(0);
			SetParamWord(node, 0x8, ParamWord(ParamNode(node78, 0x18), 0x2c));
			if (node)
				node->_86B4B0(7);
			SetParamWord(node, 0x34, ParamWord(node, 0x8));
			{
				bdNode8 = ParamNode(node, 0x8);
				if (bdNode8)
					bdNode8->GetWorldPos(bdWp);
				if (node)
					node->_86B4B0(5);
				SetParamFloat(node, 0x1c, bdWp.x);
				SetParamFloat(node, 0x20, bdWp.y);
				SetParamFloat(node, 0x24, bdWp.z);
			}
			if (!gate(0xd))
				return;
		Case13Body:
			if (node)
				node->_86B4B0(6);
			SetParamWord(node, 0x28, ParamWord(node, 0x1c));
			SetParamWord(node, 0x2c, ParamWord(node, 0x20));
			SetParamWord(node, 0x30, ParamWord(node, 0x24));
			{
				if (parent)
					parent->GetWorldPos(bdWpParent);
				bdNode8 = ParamNode(node, 0x8);
				if (bdNode8)
					bdNode8->GetWorldPos(bdWp8);
				if (node)
					node->_86B4B0(2);
				bdDx = bdWpParent.x - bdWp8.x;
				bdDy = bdWpParent.y - bdWp8.y;
				bdDz = bdWpParent.z - bdWp8.z;
				SetParamFloat(node, 0x10, bdDx * bdDx + bdDy * bdDy + bdDz * bdDz);
			}
			if (!gate(0xe))
				return;
		Case14Body:
			{
				uint32_t buf[1] = { 0 };
				if (node70)
					node70->TriggerGlobalScript(0x608, buf);
			}
			if (!gate(0xf))
				return;
			goto Lab3e6;
		}
		{
			uint32_t buf[1] = { ParamWord(node, 0x8) };
			SendScript_869E60(node78, -19, buf);
		}
		goto Case5Body;
	Case1011:
		if (node24)
		{
			float sixF = 6.0f;
			SendScript_869E60(node78, -17, &sixF);
			if (!gate(0x12))
				return;
		}
	Gate12Tail:
		if (ParamWord(ParamNode(node78, 0x18), 0x28) == 0)
			goto Lab3e6;
		thread->CurrentLocalSlot(2) = 0;
		thread->CurrentLocalSlot(3) = 0;
		thread->CurrentLocalSlot(4) = -1;
		goto LabEcfe;
	Lab142:
		if (thread->CurrentLocalSlot(3) != 0)
		{
			bdBuf1[0] = ParamWord(node, 0x8);
			SendScript_869E60(node78, -19, bdBuf1);
			if (!gate(0x18))
				return;
		Case18Body:
			if (node)
				node->_86B4B0(0);
			SetParamWord(node, 0x8, ParamWord(ParamNode(node78, 0x18), 0x2c));
			if (node)
				node->_86B4B0(7);
			SetParamWord(node, 0x34, ParamWord(node, 0x8));
			{
				if (parent)
					parent->GetWorldPos(bdWpParent);
				if (node)
					node->GetWorldPos(bdWp8);
				if (node)
					node->_86B4B0(2);
				bdDx = bdWpParent.x - bdWp8.x;
				bdDy = bdWpParent.y - bdWp8.y;
				bdDz = bdWpParent.z - bdWp8.z;
				SetParamFloat(node, 0x10, bdDx * bdDx + bdDy * bdDy + bdDz * bdDz);
			}
			if (!gate(0x19))
				return;
		Case19Body:
			{
				uint32_t buf[1] = { 0 };
				if (node70)
					node70->TriggerGlobalScript(0x608, buf);
			}
			if (!gate(0x1a))
				return;
		}
		goto Lab3e6;
	LabEcfe:
		while (true)
		{
			Node* const list58 = ParamNode(node78, 0x58);
			if (list58)
				list58->_86B4B0(0x14);
			const int elemIdx = thread->CurrentLocalSlot(4) + 1;
			thread->CurrentLocalSlot(4) = elemIdx;
			const uint32_t listWord = ParamWord(ParamNode(node78, 0x18), 0x58);
			if (ListCountByType(65, listWord) <= elemIdx)
				break;
			Node* const elem = ListElemNode65(listWord, elemIdx);
			thread->CurrentLocalSlot(1) = (int)(uintptr_t)elem;
			if ((uint32_t)(uintptr_t)elem == ParamWord(CommonScriptNode, 0x84))
			{
				Node* const cache27820 = ParamNode(ParamNode(CacheScriptNode, 0x278), 0x20);
				uint32_t poll0w = 0;
				PollWord_869E80(cache27820, 0, poll0w);
				if (node24)
					node24->_86B4B0(0);
				uint32_t idx2ab = 0;
				PollWord_86A6A0(node24, 0x2ab, idx2ab);
				thread->CurrentLocalSlot(2) = (int)ListElemByType(65, poll0w, (int)idx2ab);
			}
			else
			{
				uint32_t poll5w = 0;
				PollWord_869E80(elem, 5, poll5w);
				if (node24 && poll5w != 0)
				{
					Node* const cache27820 = ParamNode(ParamNode(CacheScriptNode, 0x278), 0x20);
					uint32_t poll0w = 0;
					PollWord_869E80(cache27820, 0, poll0w);
					if (node24)
						node24->_86B4B0(0);
					uint32_t idx2ab = 0;
					PollWord_86A6A0(node24, 0x2ab, idx2ab);
					uint32_t poll5b = 0;
					PollWord_869E80(elem, 5, poll5b);
					uint32_t idx2ab2 = 0;
					PollWord_86A6A0((Node*)(uintptr_t)poll5b, 0x2ab, idx2ab2);
					(void)idx2ab2;
					thread->CurrentLocalSlot(2) = (int)ListElemByType(65, poll0w, (int)idx2ab);
				}
			}
			if (thread->CurrentLocalSlot(2) == 4)
			{
				if (node24)
					Helper_51D250(node24, true);
				uint32_t v2ab = 0;
				PollWord_86A6A0(parent, 0x2ab, v2ab);
				if (parent)
					parent->_86B4B0(2);
				SetParamWord(parent, 0x18, v2ab);
				thread->CurrentLocalSlot(3) = 1;
				break;
			}
			auto pollPairAccept = [&]() -> bool {
				uint32_t tNode = 0, pv1a = 0, pv1b = 0;
				PollWord_869E80(elem, 0xf, tNode);
				PollWord_869E80((Node*)(uintptr_t)tNode, 1, pv1a);
				PollWord_869E80(elem, 0xf, tNode);
				PollWord_869E80((Node*)(uintptr_t)tNode, 1, pv1b);
				return (int32_t)pv1a > 0 && (int32_t)pv1b < 5;
			};
			bool accepted = false;
			{
				uint32_t v2a8 = 0;
				PollWord_86A6A0(node24, 0x2a8, v2a8);
				if (v2a8 == 0xe)
				{
					accepted = pollPairAccept();
				}
				else
				{
					uint32_t v2ab = 0;
					PollWord_86A6A0(node24, 0x2ab, v2ab);
					if (v2ab == 0xe)
					{
						accepted = pollPairAccept();
					}
					else
					{
						uint32_t v2a8b = 0;
						PollWord_86A6A0(node24, 0x2a8, v2a8b);
						if (v2a8b == 0x21)
						{
							accepted = pollPairAccept();
						}
						else if (pollPairAccept())
						{
							uint32_t buf[1] = { (uint32_t)(uintptr_t)elem };
							Node* const node84 = ParamNode(node, 0x84);
							if (node84)
								node84->TriggerGlobalScript(0x5df, buf);
							goto Case14Gate;
						}
					}
				}
			}
			if (accepted)
			{
				if (node24)
					Helper_51D250(node24, true);
				uint32_t v2ab = 0;
				PollWord_86A6A0(parent, 0x2ab, v2ab);
				if (parent)
					parent->_86B4B0(2);
				SetParamWord(parent, 0x18, v2ab);
				uint32_t buf[1] = { (uint32_t)(uintptr_t)elem };
				if (node70)
					node70->TriggerGlobalScript(0x5e7, buf);
				if (!gate(0x13))
					return;
				thread->CurrentLocalSlot(3) = 1;
				break;
			}
		}
		goto Lab142;
	Case14Gate:
		if (!gate(0x14))
			return;
	Case14GateBody:
		if (node70)
			node70->TriggerGlobalScript(0x5e9, nullptr);
		if (!gate(0x15))
			return;
	Sleep16Tail:
		thread->SetCurrentStackState(0x16);
		thread->SetSleepTime(-1.0f, false);
		return;
	Lab3e6:
		{
			uint32_t pv1 = 0;
			PollWord_869E80(node70, 1, pv1);
			if (pv1 != 7)
			{
				thread->SetCurrentStackState(0x1d);
				float randF = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&randF);
				thread->SetSleepTime(randF * 0.1f + 0.2f, false);
				return;
			}
		}
		frameWaitTail(0x1b);
	}

	//  Purpose: Handler native @0x51FC70 (thread handler):
	//  jump table @0x5206B8, states 0..0x21, 1 stack
	//  word. State 0 adjusts 1, CurrentScriptNode =
	//  node, marker 0xE params[0x50] = 5, gate 1.
	//  Params[0x8] set: world pos of it into params
	//  [0x1C..24] (marker 5), gate 2, marker 6 copy to
	//  params[0x28..30]. Marker 0x12, params[0x60] = 0,
	//  Helper_51D430(mode 0, CurrentScriptNode =
	//  node), gate 3, TriggerGlobalScript 0x60D {0}
	//  on params[0x70] node, gate 4. Params[0x44] set:
	//  send -49 {0} to params[0x7C] node, gate 5.
	//  Parent params[0x14] == 7: send -30 {0} to
	//  params[0x74] node, gate 6. Marker 4 params
	//  [0x18] = 0 -> lab10d. States 9/10 gate 0xA:
	//  Helper_51DA60(mode buf = params[0x14] word,
	//  CurrentScriptNode = node), gate 0xB.
	//  Params[0x78] params[0x28] set and
	//  Helper_51DE40 != 0: marker 0 params[0x8] =
	//  params[0x14], state 0xD + frame-wait.
	//  Params[0x28] clear or DE40 == 0: marker 3
	//  params[0x14] = 0, StoreMethodInformation
	//  (self, -1, Handler_521220, node, GSA[132]),
	//  gate 0xC -> lab10d. States 13/14 gate 0xE ->
	//  lab10d. States 16/17 gate 0x11: Helper_51DDB0,
	//  gate 0x12; params[0x28] set and DE40 != 0:
	//  Helper_51D430(mode 0), gate 0x14, state 0x15 +
	//  sleep rand*0.3+0.2 and return via common
	//  random-sleep tail (0x9B74EC=0.3 scale, +0.2).
	//  Else StoreMethodInformation(self, -1,
	//  Handler_521220...), gate 0x13 -> lab10d.
	//  States 21/22 gate 0x16 -> lab10d (pop-only via
	//  gate-0x16 shared test). States 29/30 gate
	//  0x1E: slot0 (param timer) -= RealTimePassed;
	//  > 0 -> lab10d; <= 0 -> state 0x1D frame-wait
	//  via lab5fe. States 31/32 gate 0x20: slot0 -=
	//  RealTimePassed; > 0 -> lab10d. Lab10d: params
	//  [0x14] != params[0x8]: marker 4 params[0x18] =
	//  params[0x14], marker 3 params[0x14] =
	//  params[0x8]. Helper_51D950, gate 7.
	//  Params[0x28] set and DE40 != 0 -> segment276:
	//  params[0x18] clear -> marker 4 params[0x18] =
	//  params[0x14]; parent mode 7 and params[0x18]
	//  set: Helper_51DA60(params[0x18] word), gate
	//  0x17; params[0x28] clear -> marker 4 params
	//  [0x18] = 0. TriggerGlobalScript 0x60D {0} on
	//  params[0x70] node, gate 0x18. Params[0x8] set:
	//  marker 6 copy params[0x1C..] to params[0x28..],
	//  world pos of params[0x8] node into params
	//  [0x1C..24] (marker 5), gate 0x19; world-pos
	//  diff parent vs params[0x8] node into params
	//  [0x10] (marker 2), gate 0x1A. Parent mode != 7:
	//  send -30 {0} to params[0x74] node, gate 0x1B.
	//  Slot0 = 0.0f when parent mode == 7 (after
	//  Helper_51D430 mode 0 when mode 7, gate 0x1C) ->
	//  state 0x1D frame-wait; else Helper_51D430
	//  (mode 0), gate 0x1F, state 0x20 + sleep
	//  rand*0.4+0.2. Params[0x28] clear segment:
	//  parent mode 7: params[0x18] set ->
	//  Helper_51DA60(params[0x18]), gate 8;
	//  params[0x28] clear -> marker 4 params[0x18] =
	//  0; params[0x14] clear -> StoreMethodInformation
	//  (self, -1, Handler_521220, node, GSA[132]),
	//  gate 0xF -> lab10d; else state 9 +
	//  frame-wait. Parent mode != 7: state 0x10 +
	//  frame-wait. Pop tail: stack -= 1, pop.
	static void Handler_51FC70(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x21)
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
		auto frameWaitTail = [&](const int newState) {
			thread->SetCurrentStackState(newState);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto randSleepTail = [&](const int newState, const float scale) {
			thread->SetCurrentStackState(newState);
			float randF = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randF);
			thread->SetSleepTime(randF * scale + 0.2f, false);
		};
		Node* const parent = ParentNode(node);
		Node* const node70 = ParamNode(node, 0x70);
		Node* const node74 = ParamNode(node, 0x74);
		Node* const node78 = ParamNode(node, 0x78);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		Vector4f fcWp;
		Node* fcNode8 = nullptr;
		int fcModeBuf[1] = { 0 };
		auto callWithNode = [&](auto fn) {
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			fn();
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		};
		if (state == 0)
		{
			thread->AdjustStackSize(1);
			ScriptThread::CurrentScriptNode = node;
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x50, 5);
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Case2Body;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto Case3Body;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto Case4Body;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto Case5Body;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto Case6Body;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto Lab10d;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto Case8Body;
		}
		if (state == 9 || state == 10)
		{
			if (!gate(0xa))
				return;
			goto Case910;
		}
		if (state == 11)
		{
			if (!gate(0xb))
				return;
			goto Case11Body;
		}
		if (state == 12)
		{
			if (!gate(0xc))
				return;
			goto Lab10d;
		}
		if (state == 13 || state == 14)
		{
			if (!gate(0xe))
				return;
			goto Lab10d;
		}
		if (state == 15)
		{
			if (!gate(0xf))
				return;
			goto Lab10d;
		}
		if (state == 16 || state == 17)
		{
			if (!gate(0x11))
				return;
			goto Case1617;
		}
		if (state == 18)
		{
			if (!gate(0x12))
				return;
			goto Case18Body;
		}
		if (state == 19)
		{
			if (!gate(0x13))
				return;
			goto Lab10d;
		}
		if (state == 20)
		{
			if (!gate(0x14))
				return;
			goto Sleep15Tail;
		}
		if (state == 21 || state == 22)
		{
			if (!gate(0x16))
				return;
			goto Lab10d;
		}
		if (state == 23)
		{
			if (!gate(0x17))
				return;
			goto Case23Body;
		}
		if (state == 24)
		{
			if (!gate(0x18))
				return;
			goto Case24Body;
		}
		if (state == 25)
		{
			if (!gate(0x19))
				return;
			goto Case25Body;
		}
		if (state == 26)
		{
			if (!gate(0x1a))
				return;
			goto Case26Body;
		}
		if (state == 27)
		{
			if (!gate(0x1b))
				return;
			goto Case27Tail;
		}
		if (state == 28)
		{
			if (!gate(0x1c))
				return;
			goto Case28Body;
		}
		if (state == 29 || state == 30)
		{
			if (!gate(0x1e))
				return;
			goto Case2930;
		}
		if (state == 31)
		{
			if (!gate(0x1f))
				return;
			goto Sleep20Tail;
		}
		//  states 32/33 (gate 0x21 @0x5200EB)
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x21);
			if (result == -1)
			{
				popTail();
				return;
			}
			if (result == 1)
				return;
		}
		goto Lab10d;
	Case1Body:
		if (ParamWord(node, 0x8) != 0)
		{
			fcNode8 = ParamNode(node, 0x8);
			if (fcNode8)
				fcNode8->GetWorldPos(fcWp);
			if (node)
				node->_86B4B0(5);
			SetParamFloat(node, 0x1c, fcWp.x);
			SetParamFloat(node, 0x20, fcWp.y);
			SetParamFloat(node, 0x24, fcWp.z);
			if (!gate(2))
				return;
		Case2Body:
			if (node)
				node->_86B4B0(6);
			SetParamWord(node, 0x28, ParamWord(node, 0x1c));
			SetParamWord(node, 0x2c, ParamWord(node, 0x20));
			SetParamWord(node, 0x30, ParamWord(node, 0x24));
		}
		if (node)
			node->_86B4B0(0x12);
		SetParamWord(node, 0x60, 0);
		{
			int modeBuf[1] = { 0 };
			callWithNode([&]() { Helper_51D430(thread, modeBuf); });
		}
		if (!gate(3))
			return;
	Case3Body:
		{
			uint32_t buf[1] = { 0 };
			if (node70)
				node70->TriggerGlobalScript(0x60d, buf);
		}
		if (!gate(4))
			return;
	Case4Body:
		if (ParamWord(node, 0x44) != 0)
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node, 0x7c), -49, buf);
			if (!gate(5))
				return;
		}
	Case5Body:
		if (ParamWord(parent, 0x14) == 7)
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node74, -30, buf);
			if (!gate(6))
				return;
		}
	Case6Body:
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x18, 0);
		goto Lab10d;
	Case910:
		{
			int modeBuf[1] = { (int)ParamWord(node, 0x14) };
			const Node* const savedNode2 = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51DA60(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode2);
		}
		if (!gate(0xb))
			return;
	Case11Body:
		if (ParamWord(ParamNode(node78, 0x18), 0x28) != 0)
		{
			uint32_t de40out = 0;
			callWithNode([&]() { Helper_51DE40(thread, &de40out); });
			if (de40out != 0)
			{
				if (node)
					node->_86B4B0(0);
				SetParamWord(node, 0x8, ParamWord(node, 0x14));
				frameWaitTail(0xd);
				return;
			}
		}
		if (node)
			node->_86B4B0(3);
		SetParamWord(node, 0x14, 0);
		thread->StoreMethodInformation(&Handler_51FC70, -1, &Handler_521220, node, (Scriptbaked*)GlobalScriptsArray[132]);
		if (!gate(0xc))
			return;
		goto Lab10d;
	Case1617:
		callWithNode([&]() { Helper_51DDB0(thread); });
		if (!gate(0x12))
			return;
	Case18Body:
		if (ParamWord(ParamNode(node78, 0x18), 0x28) != 0)
		{
			uint32_t de40out = 0;
			callWithNode([&]() { Helper_51DE40(thread, &de40out); });
			if (de40out != 0)
			{
				int modeBuf[1] = { 0 };
				callWithNode([&]() { Helper_51D430(thread, modeBuf); });
				if (!gate(0x14))
					return;
				goto Sleep15Tail;
			}
		}
		thread->StoreMethodInformation(&Handler_51FC70, -1, &Handler_521220, node, (Scriptbaked*)GlobalScriptsArray[132]);
		if (!gate(0x13))
			return;
		goto Lab10d;
	Sleep15Tail:
		randSleepTail(0x15, 0.3f);
		return;
	Case2930:
		{
			const float nv = slotF(0) - Scene::RealTimePassed;
			slotF(0) = nv;
			if (nv > 0.0f)
				goto Lab10d;
		}
		frameWaitTail(0x1d);
		return;
	Case31BodyUnused:
		slotF(0) = 0.0f;
		frameWaitTail(0x1d);
		return;
	Lab10d:
		if (ParamWord(node, 0x14) != ParamWord(node, 0x8))
		{
			if (node)
				node->_86B4B0(4);
			SetParamWord(node, 0x18, ParamWord(node, 0x14));
			if (node)
				node->_86B4B0(3);
			SetParamWord(node, 0x14, ParamWord(node, 0x8));
		}
		callWithNode([&]() { Helper_51D950(thread); });
		if (!gate(7))
			return;
		if (ParamWord(ParamNode(node78, 0x18), 0x28) == 0)
			goto Seg193;
		{
			uint32_t de40out = 0;
			callWithNode([&]() { Helper_51DE40(thread, &de40out); });
			if (de40out == 0)
				goto Seg193;
		}
		goto Seg276;
	Seg193:
		if (ParamWord(parent, 0x14) != 7)
		{
			frameWaitTail(0x10);
			return;
		}
		if (ParamWord(node, 0x18) != 0)
		{
			int modeBuf[1] = { (int)ParamWord(node, 0x18) };
			callWithNode([&]() { Helper_51DA60(thread, modeBuf); });
			if (!gate(8))
				return;
			if (ParamWord(ParamNode(node78, 0x18), 0x28) == 0)
			{
				if (node)
					node->_86B4B0(4);
				SetParamWord(node, 0x18, 0);
			}
		}
		if (ParamWord(node, 0x14) == 0)
		{
			thread->StoreMethodInformation(&Handler_51FC70, -1, &Handler_521220, node, (Scriptbaked*)GlobalScriptsArray[132]);
			if (!gate(0xf))
				return;
			goto Lab10d;
		}
		frameWaitTail(9);
		return;
	Seg276:
		if (ParamWord(node, 0x18) == 0)
		{
			if (node)
				node->_86B4B0(4);
			SetParamWord(node, 0x18, ParamWord(node, 0x14));
		}
		if (ParamWord(parent, 0x14) == 7)
		{
			if (ParamWord(node, 0x18) != 0)
			{
				fcModeBuf[0] = (int)ParamWord(node, 0x18);
				callWithNode([&]() { Helper_51DA60(thread, fcModeBuf); });
				if (!gate(0x17))
					return;
			Case23Body:
				if (ParamWord(ParamNode(node78, 0x18), 0x28) == 0)
				{
					if (node)
						node->_86B4B0(4);
					SetParamWord(node, 0x18, 0);
				}
			}
		}
		{
			uint32_t buf[1] = { 0 };
			if (node70)
				node70->TriggerGlobalScript(0x60d, buf);
		}
		if (!gate(0x18))
			return;
	Case24Body:
		if (ParamWord(node, 0x8) != 0)
		{
			if (node)
				node->_86B4B0(6);
			SetParamWord(node, 0x28, ParamWord(node, 0x1c));
			SetParamWord(node, 0x2c, ParamWord(node, 0x20));
			SetParamWord(node, 0x30, ParamWord(node, 0x24));
			{
				Vector4f wp;
				Node* const node8 = ParamNode(node, 0x8);
				if (node8)
					node8->GetWorldPos(wp);
				if (node)
					node->_86B4B0(5);
				SetParamFloat(node, 0x1c, wp.x);
				SetParamFloat(node, 0x20, wp.y);
				SetParamFloat(node, 0x24, wp.z);
			}
			if (!gate(0x19))
				return;
		Case25Body:
			{
				Vector4f wpParent, wp8;
				if (parent)
					parent->GetWorldPos(wpParent);
				Node* const node8 = ParamNode(node, 0x8);
				if (node8)
					node8->GetWorldPos(wp8);
				if (node)
					node->_86B4B0(2);
				const float dx = wpParent.x - wp8.x;
				const float dy = wpParent.y - wp8.y;
				const float dz = wpParent.z - wp8.z;
				SetParamFloat(node, 0x10, dx * dx + dy * dy + dz * dz);
			}
			if (!gate(0x1a))
				return;
		Case26Body:
			if (ParamWord(parent, 0x14) != 7)
			{
				uint32_t buf[1] = { 0 };
				SendScript_869E60(node74, -30, buf);
				if (!gate(0x1b))
					return;
			}
		Case27Tail:
			if (ParamWord(parent, 0x14) == 7)
			{
				fcModeBuf[0] = 0;
				callWithNode([&]() { Helper_51D430(thread, fcModeBuf); });
				if (!gate(0x1c))
					return;
			Case28Body:
				slotF(0) = 0.0f;
			Lab5fe:
				frameWaitTail(0x1d);
				return;
			}
			{
				int modeBuf[1] = { 0 };
				callWithNode([&]() { Helper_51D430(thread, modeBuf); });
			}
			if (!gate(0x1f))
				return;
			randSleepTail(0x20, 0.4f);
			return;
		}
		if (ParamWord(parent, 0x14) == 7)
		{
			int modeBuf[1] = { 0 };
			callWithNode([&]() { Helper_51D430(thread, modeBuf); });
			if (!gate(0x1c))
				return;
			slotF(0) = 0.0f;
			frameWaitTail(0x1d);
			return;
		}
		{
			int modeBuf[1] = { 0 };
			callWithNode([&]() { Helper_51D430(thread, modeBuf); });
		}
		if (!gate(0x1f))
			return;
	Sleep20Tail:
		randSleepTail(0x20, 0.4f);
		return;
	Case8Body:
		if (!gate(8))
			return;
		if (ParamWord(ParamNode(node78, 0x18), 0x28) == 0)
		{
			if (node)
				node->_86B4B0(4);
			SetParamWord(node, 0x18, 0);
		}
		if (ParamWord(node, 0x14) == 0)
		{
			thread->StoreMethodInformation(&Handler_51FC70, -1, &Handler_521220, node, (Scriptbaked*)GlobalScriptsArray[132]);
			if (!gate(0xf))
				return;
			goto Lab10d;
		}
		frameWaitTail(9);
	}

	//  Purpose: Handler native @0x521000 (thread handler):
	//  jump table @0x5211D4xx, states 0..4, 1 stack
	//  word. State 0 adjusts 1, CurrentScriptNode =
	//  node, marker 0xE params[0x50] = 10, gate 1.
	//  Marker 0x12 params[0x60] = 1; poll prop 6 on
	//  params[0x8] node, poll prop 5 on its result;
	//  marker 1 params[0xC] = poll5; marker 4 on
	//  params[0x74] node latch = poll5; send -45 {3}
	//  to params[0x74] node, gate 2. Slot0 = 0.3 ->
	//  lab113f: slot0 -= TimePassed*0.25 +
	//  RealTimePassed*0.75; > 0 -> state 3 +
	//  frame-wait; <= 0 -> marker 0x12 params[0x60] =
	//  0 then pop. States 3/4 gate 4 -> lab113f.
	//  Pop tail: stack -= 1, pop.
	static void Handler_521000(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 4)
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
		Node* const node74 = ParamNode(node, 0x74);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		if (state == 0)
		{
			thread->AdjustStackSize(1);
			ScriptThread::CurrentScriptNode = node;
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x50, 10);
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Case2Body;
		}
		//  states 3/4
		if (!gate(4))
			return;
		goto Lab113f;
	Case1Body:
		if (node)
			node->_86B4B0(0x12);
		SetParamWord(node, 0x60, 1);
		{
			uint32_t poll6 = 0, poll5 = 0;
			PollWord_869E80(ParamNode(node, 0x8), 6, poll6);
			PollWord_869E80((Node*)(uintptr_t)poll6, 5, poll5);
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0xc, poll5);
			if (node74)
				node74->_86B4B0(4);
			SetParamWord(ParamNode(node74, 0x18), 0x1c, poll5);
			uint32_t buf[1] = { 3 };
			SendScript_869E60(node74, -45, buf);
		}
		if (!gate(2))
			return;
	Case2Body:
		slotF(0) = 0.3f;
	Lab113f:
		slotF(0) -= Scene::TimePassed * 0.25f + Scene::RealTimePassed * 0.75f;
		if (slotF(0) > 0.0f)
		{
			thread->SetCurrentStackState(3);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
		if (node)
			node->_86B4B0(0x12);
		SetParamWord(node, 0x60, 0);
		popTail();
	}

	//  Purpose: Handler native @0x5208B0 (thread handler):
	//  jump table @0x520DDC, states 0..0xC, 3 stack
	//  words. State 0 adjusts 3, CurrentScriptNode =
	//  node, marker 0xE params[0x50] = 8, gate 1,
	//  TriggerGlobalScript 0x60D {0} on params[0x70]
	//  node, gate 2, marker 4 params[0x18] = 0, slot1
	//  = 0 -> labbb7 loop: params[0x14] != params
	//  [0x8] -> marker 4 params[0x18] = params[0x14],
	//  marker 3 params[0x14] = params[0x8];
	//  Helper_51DCC0 (CurrentScriptNode = node),
	//  gate 3. Params[0x78] params[0x28] set -> break:
	//  Helper_51D430(mode 4), gate 6 -> sleep tail.
	//  Else send -12 {buf0} to params[0x70] node;
	//  parent params[0x14] == 7 and (buf0 == 0 or
	//  Cache254 params[0x2C] params[0x134] == 0):
	//  send -5 (null) to node, gate 4.
	//  StoreMethodInformation(self, -1,
	//  Handler_51E070, node, GSA[132]), gate 5 ->
	//  loop. States 7/8 gate 8: params[0x5C] > 0 ->
	//  marker 0x11, subtract RealTimePassed; <= 0 ->
	//  marker 0x11, params[0x5C] = 0, params[0x58]
	//  set -> TriggerGlobalScript 0x41C {0} on node,
	//  gate 9 -> laba29. Laba29: slot1 == 0 and
	//  params[0x8] set: HasPropertyId(Cache
	//  params[0xCC]) on params[0x8] node set, poll
	//  prop 0 on it == 0xE, Cache params[0xA8] != 2,
	//  slot2 = params[0x7C] params[0x20] set: poll
	//  0x10F2 on slot2 node twice; (0 < first and
	//  second < 6) or poll prop 1 on it == 0xF or
	//  == 0x10 -> send -8 {0.14f, 0.1f, 1} to slot2
	//  node, gate 10, slot1 = 1. States 10 gate 10,
	//  11/12 gate 0xC -> labbb7. Sleep tail (gate 6
	//  pass): parent params[0x14] != 7 -> state 0xB +
	//  sleep deadline scene/real + 200; else state 7
	//  + frame-wait. Pop tail: stack -= 3, pop.
	static void Handler_5208B0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 3; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0xc)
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
		Node* const parent = ParentNode(node);
		Node* const node70 = ParamNode(node, 0x70);
		Node* const node78 = ParamNode(node, 0x78);
		uint32_t lpBuf0 = 0;
		uint32_t lpChain134 = 0;
		if (state == 0)
		{
			thread->AdjustStackSize(3);
			ScriptThread::CurrentScriptNode = node;
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x50, 8);
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Case2Body;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto LoopGate3;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto LoopGate4;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto LabBb7;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto SleepTail;
		}
		if (state == 7 || state == 8)
		{
			if (!gate(8))
				return;
			goto Case78;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto LabA29;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			thread->CurrentLocalSlot(1) = 1;
			goto LabBb7;
		}
		//  states 11/12
		if (!gate(0xc))
			return;
		goto LabBb7;
	Case1Body:
		{
			uint32_t buf[1] = { 0 };
			if (node70)
				node70->TriggerGlobalScript(0x60d, buf);
		}
		if (!gate(2))
			return;
	Case2Body:
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x18, 0);
		thread->CurrentLocalSlot(1) = 0;
	LabBb7:
		while (true)
		{
			if (ParamWord(node, 0x14) != ParamWord(node, 0x8))
			{
				if (node)
					node->_86B4B0(4);
				SetParamWord(node, 0x18, ParamWord(node, 0x14));
				if (node)
					node->_86B4B0(3);
				SetParamWord(node, 0x14, ParamWord(node, 0x8));
			}
			{
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = node;
				Helper_51DCC0(thread);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			}
			if (!gate(3))
				return;
		LoopGate3:
			if (ParamWord(ParamNode(node78, 0x18), 0x28) != 0)
				break;
			{
				lpBuf0 = 0;
				SendScript_869E60(node70, -12, &lpBuf0);
				lpChain134 = ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c), 0x134);
				if (ParamWord(parent, 0x14) == 7 && (lpBuf0 == 0 || lpChain134 == 0))
				{
					SendScript_869E60(node, -5, nullptr);
					if (!gate(4))
						return;
				LoopGate4:
					(void)0;
				}
			}
			thread->StoreMethodInformation(&Handler_5208B0, -1, &Handler_51E070, node, (Scriptbaked*)GlobalScriptsArray[132]);
			if (!gate(5))
				return;
		}
		{
			int modeBuf[1] = { 4 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(6))
			return;
	SleepTail:
		if (ParamWord(parent, 0x14) != 7)
		{
			thread->SetCurrentStackState(0xb);
			thread->SetSleepFlags(true, false);
			thread->SetSleepUntil(thread->GetSceneTime() + 200);
			return;
		}
		thread->SetCurrentStackState(7);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	Case78:
		if (ParamFloat(node, 0x5c) > 0.0f)
		{
			if (node)
				node->_86B4B0(0x11);
			const float nv = ParamFloat(node, 0x5c) - Scene::RealTimePassed;
			SetParamFloat(node, 0x5c, nv);
			if (nv <= 0.0f)
			{
				if (node)
					node->_86B4B0(0x11);
				SetParamFloat(node, 0x5c, 0.0f);
				if (ParamWord(node, 0x58) != 0)
				{
					uint32_t buf[1] = { 0 };
					if (node)
						node->TriggerGlobalScript(0x41c, buf);
					if (!gate(9))
						return;
				}
			}
		}
		goto LabA29;
	LabA29:
		if (thread->CurrentLocalSlot(1) == 0 && ParamWord(node, 0x8) != 0)
		{
			Node* const node8 = ParamNode(node, 0x8);
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
			if (node8)
				node8->HasPropertyId(ga);
			uint32_t pv0 = 0;
			if (ga[0] != 0)
				PollWord_869E80(node8, 0, pv0);
			thread->CurrentLocalSlot(2) = (int)ParamWord(ParamNode(node, 0x7c), 0x20);
			if (ga[0] != 0 && pv0 == 0xe && ParamWord(CacheScriptNode, 0xa8) != 2
				&& thread->CurrentLocalSlot(2) != 0)
			{
				Node* const node20 = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(2);
				uint32_t vA = 0, vB = 0;
				PollWord_86A6A0(node20, 0x10f2, vA);
				PollWord_86A6A0(node20, 0x10f2, vB);
				uint32_t pv1 = 0;
				bool accept = ((int32_t)vA > 0 && (int32_t)vB < 6);
				if (!accept)
				{
					PollWord_869E80(node20, 1, pv1);
					accept = (pv1 == 0xf);
				}
				if (!accept)
				{
					PollWord_869E80(node20, 1, pv1);
					accept = (pv1 == 0x10);
				}
				if (accept)
				{
					float buf[3] = { 0.14f, 0.1f, 1.0f };
					SendScript_869E60(node20, -8, buf);
					if (!gate(10))
						return;
					thread->CurrentLocalSlot(1) = 1;
				}
			}
		}
		goto LabBb7;
	}

	//  Purpose: Handler native @0x521220 (thread handler):
	//  states 0..0x13, no stack words. State 0:
	//  CurrentScriptNode = node, marker 0xE params
	//  [0x50] = 4, gate 1: marker 0xA on params[0x80]
	//  node params[0x38] = 0, marker 0/1/4/3 zero
	//  params[0x8]/[0xC]/[0x18]/[0x14],
	//  TriggerGlobalScript 0x60B {0} on params[0x70]
	//  node, gate 2. Parent params[0x14] == 7: marker
	//  4 params[0x74] latch = parent, send -45 {1} to
	//  params[0x74] node, gate 5. Else send -2 {0} to
	//  params[0x7C] node, gate 3, send -22 {0} to
	//  params[0x74] node, gate 4. Common tail: state 6
	//  + frame-wait. States 6/7 gate 7, 16/17 gate
	//  0x11, 18/19 gate 0x13 -> break segment:
	//  Helper_51D8B0 (CurrentScriptNode = node),
	//  gate 8. Params[0x28] clear or Helper_51DE40 ==
	//  0: TriggerGlobalScript 0x60A {0} on params
	//  [0x70] node, gate 9 -> tailcheck. Else
	//  Helper_51D430(mode 0), gate 10: params[0x8]
	//  clear -> marker 2 params[0x10] = 0; else
	//  world-pos diff params[0x8] node vs node into
	//  params[0x10] (marker 2), gate 0xB.
	//  Helper_51D950, gate 0xC: params[0x28] clear ->
	//  TriggerGlobalScript 0x608 {0} on params[0x70]
	//  node, gate 0xF -> tailcheck. Else
	//  Helper_51D430(mode 0), gate 0xD,
	//  StoreMethodInformation(self, -1,
	//  Handler_51FC70, node, GSA[132]), gate 0xE ->
	//  tailcheck. Tailcheck: parent params[0x14] != 7
	//  -> state 0x12 + SetSleepTime(0.2f); else state
	//  0x10 + frame-wait. Pop tail plain.
	static void Handler_521220(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x13)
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
		Node* const parent = ParentNode(node);
		Node* const node70 = ParamNode(node, 0x70);
		Node* const node74 = ParamNode(node, 0x74);
		Node* const node78 = ParamNode(node, 0x78);
		Node* const node80 = ParamNode(node, 0x80);
		uint32_t c3Buf[1] = { 0 };
		Vector4f c10Wp8, c10WpNode;
		Node* c10Node8 = nullptr;
		float c10Dx = 0.0f, c10Dy = 0.0f, c10Dz = 0.0f;
		if (state == 0)
		{
			ScriptThread::CurrentScriptNode = node;
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x50, 4);
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Case2Body;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto Case3Body;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto FrameWait6;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto FrameWait6;
		}
		if (state == 6 || state == 7)
		{
			if (!gate(7))
				return;
			goto BreakSeg;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto Case8Body;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto TailCheck;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			goto Case10Body;
		}
		if (state == 11)
		{
			if (!gate(0xb))
				return;
			goto Case11Tail;
		}
		if (state == 12)
		{
			if (!gate(0xc))
				return;
			goto Case12Body;
		}
		if (state == 13)
		{
			if (!gate(0xd))
				return;
			goto Case13Body;
		}
		if (state == 14)
		{
			if (!gate(0xe))
				return;
			goto TailCheck;
		}
		if (state == 15)
		{
			if (!gate(0xf))
				return;
			goto TailCheck;
		}
		if (state == 0x10 || state == 0x11)
		{
			if (!gate(0x11))
				return;
			goto BreakSeg;
		}
		//  states 0x12/0x13
		if (!gate(0x13))
			return;
		goto BreakSeg;
	Case1Body:
		if (node80)
			node80->_86B4B0(0xa);
		SetParamWord(ParamNode(node80, 0x18), 0x38, 0);
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0x8, 0);
		if (node)
			node->_86B4B0(1);
		SetParamWord(node, 0xc, 0);
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x18, 0);
		if (node)
			node->_86B4B0(3);
		SetParamWord(node, 0x14, 0);
		{
			uint32_t buf[1] = { 0 };
			if (node70)
				node70->TriggerGlobalScript(0x60b, buf);
		}
		if (!gate(2))
			return;
	Case2Body:
		if (ParamWord(parent, 0x14) == 7)
		{
			if (node74)
				node74->_86B4B0(4);
			SetParamWord(ParamNode(node74, 0x18), 0x1c, (uint32_t)(uintptr_t)parent);
			uint32_t buf[1] = { 1 };
			SendScript_869E60(node74, -45, buf);
			if (!gate(5))
				return;
		}
		else
		{
			c3Buf[0] = 0;
			SendScript_869E60(ParamNode(node, 0x7c), -2, c3Buf);
			if (!gate(3))
				return;
		Case3Body:
			SendScript_869E60(node74, -22, c3Buf);
			if (!gate(4))
				return;
		}
	FrameWait6:
		thread->SetCurrentStackState(6);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	BreakSeg:
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D8B0(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(8))
			return;
	Case8Body:
		{
			bool use60a = (ParamWord(ParamNode(node78, 0x18), 0x28) == 0);
			if (!use60a)
			{
				uint32_t de40out = 0;
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = node;
				Helper_51DE40(thread, &de40out);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
				use60a = (de40out == 0);
			}
			if (use60a)
			{
				uint32_t buf[1] = { 0 };
				if (node70)
					node70->TriggerGlobalScript(0x60a, buf);
				if (!gate(9))
					return;
				goto TailCheck;
			}
		}
		{
			int modeBuf[1] = { 0 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(10))
			return;
	Case10Body:
		if (ParamWord(node, 0x8) == 0)
		{
			if (node)
				node->_86B4B0(2);
			SetParamFloat(node, 0x10, 0.0f);
		}
		else
		{
			c10Node8 = ParamNode(node, 0x8);
			if (c10Node8)
				c10Node8->GetWorldPos(c10Wp8);
			if (node)
				node->GetWorldPos(c10WpNode);
			if (node)
				node->_86B4B0(2);
			c10Dx = c10Wp8.x - c10WpNode.x;
			c10Dy = c10Wp8.y - c10WpNode.y;
			c10Dz = c10Wp8.z - c10WpNode.z;
			SetParamFloat(node, 0x10, c10Dx * c10Dx + c10Dy * c10Dy + c10Dz * c10Dz);
			if (!gate(0xb))
				return;
		Case11Tail:
			(void)0;
		}
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D950(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(0xc))
			return;
	Case12Body:
		if (ParamWord(ParamNode(node78, 0x18), 0x28) == 0)
		{
			uint32_t buf[1] = { 0 };
			if (node70)
				node70->TriggerGlobalScript(0x608, buf);
			if (!gate(0xf))
				return;
			goto TailCheck;
		}
		{
			int modeBuf[1] = { 0 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(0xd))
			return;
	Case13Body:
		thread->StoreMethodInformation(&Handler_521220, -1, &Handler_51FC70, node, (Scriptbaked*)GlobalScriptsArray[132]);
		if (!gate(0xe))
			return;
	TailCheck:
		if (ParamWord(parent, 0x14) != 7)
		{
			thread->SetCurrentStackState(0x12);
			thread->SetSleepTime(0.2f, false);
			return;
		}
		thread->SetCurrentStackState(0x10);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Purpose: Handler native @0x521A80 (thread handler):
	//  jump table @0x521CF4, states 0..8, 1 stack word.
	//  State 0 adjusts 1, CurrentScriptNode = node,
	//  marker 0xE params[0x50] = 6, gate 1: marker
	//  0x12 params[0x60] = 0 -> loop: Helper_51D950,
	//  gate 2; params[0x78] params[0x28] set and
	//  Helper_51DE40 != 0 -> break: Helper_51D430
	//  (mode 4), gate 4 -> sleep tail. Else
	//  StoreMethodInformation(self, -1,
	//  Handler_521220, node, GSA[132]), gate 3 ->
	//  loop. States 5/6 gate 6: slot0 -=
	//  RealTimePassed; > 0 -> state 5 frame-wait;
	//  <= 0 -> loop. States 7/8 gate 8 -> loop.
	//  Sleep tail: parent params[0x14] != 7 -> state
	//  7 + sleep deadline scene/real + 200; else
	//  slot0 = 0.1 -> state 5 frame-wait. Pop tail:
	//  stack -= 1, pop.
	static void Handler_521A80(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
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
		auto frameWaitTail = [&](const int newState) {
			thread->SetCurrentStackState(newState);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		Node* const parent = ParentNode(node);
		Node* const node78 = ParamNode(node, 0x78);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		if (state == 0)
		{
			thread->AdjustStackSize(1);
			ScriptThread::CurrentScriptNode = node;
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x50, 6);
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto LoopGate2;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto LoopBody;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto SleepTail;
		}
		if (state == 5 || state == 6)
		{
			if (!gate(6))
				return;
			goto Case56;
		}
		//  states 7/8
		if (!gate(8))
			return;
		goto LoopBody;
	Case1Body:
		if (node)
			node->_86B4B0(0x12);
		SetParamWord(node, 0x60, 0);
	LoopBody:
		while (true)
		{
			{
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = node;
				Helper_51D950(thread);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			}
			if (!gate(2))
				return;
		LoopGate2:
			if (ParamWord(ParamNode(node78, 0x18), 0x28) != 0)
			{
				uint32_t de40out = 0;
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = node;
				Helper_51DE40(thread, &de40out);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
				if (de40out != 0)
					break;
			}
			thread->StoreMethodInformation(&Handler_521A80, -1, &Handler_521220, node, (Scriptbaked*)GlobalScriptsArray[132]);
			if (!gate(3))
				return;
		}
		{
			int modeBuf[1] = { 4 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(4))
			return;
	SleepTail:
		if (ParamWord(parent, 0x14) != 7)
		{
			thread->SetCurrentStackState(7);
			thread->SetSleepFlags(true, false);
			thread->SetSleepUntil(thread->GetSceneTime() + 200);
			return;
		}
		slotF(0) = 0.1f;
		frameWaitTail(5);
		return;
	Case56:
		slotF(0) -= Scene::RealTimePassed;
		if (slotF(0) > 0.0f)
		{
			frameWaitTail(5);
			return;
		}
		goto LoopBody;
	}

	//  Purpose: Handler native @0x521E40 (thread handler):
	//  jump table @0x522124, states 0..9, 1 stack word.
	//  State 0 adjusts 1, CurrentScriptNode = node,
	//  marker 0xE params[0x50] = 7, gate 1,
	//  TriggerGlobalScript 0x636 {0} on params[0x70]
	//  node. Gate loop (gateIdx 2, then 4): poll
	//  0x151C on params[0x70] node, poll prop 0xC on
	//  it, poll 0xA2B on it, send -15 {poll151c,
	//  pollC + pollA2B} to params[0x78] node, gate 3.
	//  Params[0x28] set and Helper_51DE40 != 0:
	//  Helper_51D430(mode 4) -> case5. Else
	//  StoreMethodInformation(self, -1,
	//  Handler_521220, node, GSA[132]), gate 4 ->
	//  loop. Case 5 (gate 5): parent params[0x14] !=
	//  7 -> state 8 + sleep deadline +200; else
	//  slot0 = 0.1 -> state 6 frame-wait. States 6/7
	//  gate 7: slot0 -= RealTimePassed; > 0 -> state
	//  6 frame-wait; <= 0 -> loop. States 8/9 gate 9
	//  (no-saved -> loop; -1 pop; 1 stay; else loop).
	//  Pop tail: stack -= 1, pop.
	static void Handler_521E40(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 1; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 9)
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
		Node* const parent = ParentNode(node);
		Node* const node70 = ParamNode(node, 0x70);
		Node* const node78 = ParamNode(node, 0x78);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		uint32_t lpPoll151c = 0, lpPollC = 0;
		float lpPollA2B = 0.0f, lpSumF = 0.0f;
		uint32_t lpBuf[2] = {};
		int lpGateIdx = 4;
		if (state == 0)
		{
			thread->AdjustStackSize(1);
			ScriptThread::CurrentScriptNode = node;
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x50, 7);
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 2)
		{
			//  Gate-2 loop entry (native re-tests gate
			//  with idx 2 at the loop top).
			goto LoopTop;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto LoopGate3;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto LoopTop;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto Case5Body;
		}
		if (state == 6 || state == 7)
		{
			if (!gate(7))
				return;
			goto Case67;
		}
		//  states 8/9
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(9);
			if (result == -1)
			{
				popTail();
				return;
			}
			if (result == 1)
				return;
		}
		goto LoopTop;
	Case1Body:
		{
			uint32_t buf[1] = { 0 };
			if (node70)
				node70->TriggerGlobalScript(0x636, buf);
		}
	LoopTop:
		{
			lpGateIdx = (state == 2) ? 2 : 4;
			while (true)
			{
				if (thread->HasSavedCallStack())
				{
					const int result = thread->PopFromStackAndSetCurrent(lpGateIdx);
					if (result == -1)
					{
						popTail();
						return;
					}
					if (result == 1)
						return;
				}
				lpPoll151c = 0; lpPollC = 0; lpPollA2B = 0.0f;
				PollWord_86A6A0(node70, 0x151c, lpPoll151c);
				PollWord_869E80(node70, 0xc, lpPollC);
				PollFloat_86A6A0(node70, 0xa2b, lpPollA2B);
				{
					float cF;
					std::memcpy(&cF, &lpPollC, sizeof(cF));
					lpSumF = lpPollA2B + cF;
				}
				lpBuf[0] = lpPoll151c; lpBuf[1] = 0;
				std::memcpy(&lpBuf[1], &lpSumF, sizeof(lpSumF));
				SendScript_869E60(node78, -15, lpBuf);
				if (!gate(3))
					return;
			LoopGate3:
				if (ParamWord(ParamNode(node78, 0x18), 0x28) != 0)
				{
					uint32_t de40out = 0;
					const Node* const savedNode = ScriptThread::CurrentScriptNode;
					ScriptThread::CurrentScriptNode = node;
					Helper_51DE40(thread, &de40out);
					ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
					if (de40out != 0)
					{
						int modeBuf[1] = { 4 };
						const Node* const savedNode2 = ScriptThread::CurrentScriptNode;
						ScriptThread::CurrentScriptNode = node;
						Helper_51D430(thread, modeBuf);
						ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode2);
						if (!gate(5))
							return;
						goto Case5Body;
					}
				}
				thread->StoreMethodInformation(&Handler_521E40, -1, &Handler_521220, node, (Scriptbaked*)GlobalScriptsArray[132]);
				if (!gate(4))
					return;
				lpGateIdx = 4;
				if (!thread->HasSavedCallStack())
				{
					popTail();
					return;
				}
			}
		}
	Case5Body:
		if (ParamWord(parent, 0x14) != 7)
		{
			thread->SetCurrentStackState(8);
			thread->SetSleepFlags(true, false);
			thread->SetSleepUntil(thread->GetSceneTime() + 200);
			return;
		}
		slotF(0) = 0.1f;
		thread->SetCurrentStackState(6);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	Case67:
		slotF(0) -= Scene::RealTimePassed;
		if (slotF(0) > 0.0f)
		{
			thread->SetCurrentStackState(6);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
		goto LoopTop;
	}

	//  Purpose: Handler native @0x522430 (thread handler):
	//  jump table @0x522648, states 0..8. State 0:
	//  CurrentScriptNode = node, marker 0xE params
	//  [0x50] = 3, gate 1. Poll prop 1 on params[0x70]
	//  node == 8 -> pop. Marker 0xF on params[0x80]
	//  node, its params[0x5C] = 20.0f. Parent params
	//  [0x14] == 7: send -30 {0} to params[0x74] node,
	//  gate 2. Params[0x3C] set: marker 9 params
	//  [0x3C] = 0, marker 0x10 params[0x58] = 0,
	//  marker 0x11 params[0x5C] = 0.0f,
	//  Helper_51DD30, gate 3, Helper_51D430(mode 4),
	//  gate 4, state 5,
	//  PushToCallStack(Handler_5208B0, 0, node,
	//  GSA[132]) (@0x48E700) and return. Params[0x3C]
	//  clear: state 7,
	//  PushToCallStack(Handler_521220, 0, node,
	//  GSA[132]) and return. States 5/6 gate 6
	//  pop-only, 7/8 gate 8 pop-only. Pop tail plain.
	static void Handler_522430(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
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
		Node* const parent = ParentNode(node);
		Node* const node70 = ParamNode(node, 0x70);
		Node* const node74 = ParamNode(node, 0x74);
		Node* const node80 = ParamNode(node, 0x80);
		if (state == 0)
		{
			ScriptThread::CurrentScriptNode = node;
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x50, 3);
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Case1Body;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Case2Body;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto Case3Body;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto Case4Body;
		}
		if (state == 5 || state == 6)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(6);
				if (result == 1)
					return;
			}
			popTail();
			return;
		}
		//  states 7/8
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(8);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Case1Body:
		{
			uint32_t pv1 = 0;
			PollWord_869E80(node70, 1, pv1);
			if (pv1 == 8)
			{
				popTail();
				return;
			}
		}
		if (node80)
			node80->_86B4B0(0xf);
		SetParamFloat(ParamNode(node80, 0x18), 0x5c, 20.0f);
		if (ParamWord(parent, 0x14) == 7)
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node74, -30, buf);
			if (!gate(2))
				return;
		}
	Case2Body:
		if (ParamWord(node, 0x3c) == 0)
		{
			thread->SetCurrentStackState(7);
			thread->PushToCallStack(&Handler_521220, 0, node, (Scriptbaked*)GlobalScriptsArray[132]);
			return;
		}
		if (node)
			node->_86B4B0(9);
		SetParamWord(node, 0x3c, 0);
		if (node)
			node->_86B4B0(0x10);
		SetParamWord(node, 0x58, 0);
		if (node)
			node->_86B4B0(0x11);
		SetParamFloat(node, 0x5c, 0.0f);
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51DD30(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(3))
			return;
	Case3Body:
		{
			int modeBuf[1] = { 4 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(4))
			return;
	Case4Body:
		thread->SetCurrentStackState(5);
		thread->PushToCallStack(&Handler_5208B0, 0, node, (Scriptbaked*)GlobalScriptsArray[132]);
	}

	//  Purpose: state @0x51FC00: StoreMethodInformation
	//  (Handler_51EAB0, -1, null, node, null);
	//  Decrease.
	static void State_51FC00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_51EAB0, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x51FC30: TriggerGlobalScript
	//  0x62C {0} on params[0x70] node; Decrease.
	static void State_51FC30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node70 = ParamNode(node, 0x70);
		uint32_t buf[1] = { 0 };
		if (node70)
			node70->TriggerGlobalScript(0x62c, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x51FC50: same shape as
	//  State_51FC30 (TriggerGlobalScript 0x62C {0} on
	//  params[0x70] node), Decrease.
	static void State_51FC50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node70 = ParamNode(node, 0x70);
		uint32_t buf[1] = { 0 };
		if (node70)
			node70->TriggerGlobalScript(0x62c, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x520770: Helper_51D950
	//  (CurrentScriptNode = node); no saved ->
	//  Helper_51D430(mode 1); Decrease.
	static void State_520770(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D950(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
		{
			int modeBuf[1] = { 1 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5207C0: Helper_51D950; no
	//  saved -> Helper_51D430(mode 2); Decrease.
	static void State_5207C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D950(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
		{
			int modeBuf[1] = { 2 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x520810: Helper_51D950; no
	//  saved -> Helper_51D430(mode 1); Decrease.
	static void State_520810(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D950(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
		{
			int modeBuf[1] = { 1 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x520860: Helper_51D950; no
	//  saved -> Helper_51D430(mode 2); Decrease.
	static void State_520860(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D950(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
		{
			int modeBuf[1] = { 2 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x520E10: params[0x5C] float >
	//  0 -> marker 0x10 params[0x58] = 1, Decrease.
	//  Else parent params[0x14] == 7: send -12 {buf0}
	//  to params[0x4C] params[0xC] node; buf0 == 0 or
	//  Cache254 params[0x2C] params[0x134] == 0 ->
	//  send -5 {0} to Cache280 node (saved -> Decrease
	//  only, no install). Then (or parent != 7)
	//  StoreMethodInformation(Handler_5208B0, -1,
	//  Handler_51FC70, node, GSA[132]); Decrease.
	static void State_520E10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (ParamFloat(node, 0x5c) > 0.0f)
		{
			if (node)
				node->_86B4B0(0x10);
			SetParamWord(node, 0x58, 1);
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(parent, 0x14) == 7)
		{
			uint32_t buf0 = 0;
			Node* const target = ParamNode(ParamNode(parent, 0x4c), 0xc);
			SendScript_869E60(target, -12, &buf0);
			const uint32_t chain134 = ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c), 0x134);
			if (buf0 == 0 || chain134 == 0)
			{
				uint32_t buf[1] = { 0 };
				SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -5, buf);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}
		thread->StoreMethodInformation(&Handler_5208B0, -1, &Handler_51FC70, node, (Scriptbaked*)GlobalScriptsArray[132]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x520ED0: Helper_51DCC0; no
	//  saved -> Helper_51D430(mode 1); Decrease.
	static void State_520ED0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51DCC0(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
		{
			int modeBuf[1] = { 1 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x520F20: Helper_51DCC0; no
	//  saved -> Helper_51D430(mode 2); Decrease.
	static void State_520F20(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51DCC0(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
		{
			int modeBuf[1] = { 2 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x520F70: StoreMethodInformation
	//  (Handler_51E070, -1, Handler_51FC70, node,
	//  GSA[132]); Decrease.
	static void State_520F70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_51E070, -1, &Handler_51FC70, node, (Scriptbaked*)GlobalScriptsArray[132]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x520FA0: params[0x5C] float >
	//  0 -> marker 0x10 params[0x58] = 1, Decrease.
	//  Else StoreMethodInformation(Handler_51E070,
	//  -1, Handler_51FC70, node, GSA[132]); Decrease.
	static void State_520FA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamFloat(node, 0x5c) > 0.0f)
		{
			if (node)
				node->_86B4B0(0x10);
			SetParamWord(node, 0x58, 1);
		}
		else
		{
			thread->StoreMethodInformation(&Handler_51E070, -1, &Handler_51FC70, node, (Scriptbaked*)GlobalScriptsArray[132]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5211F0: StoreMethodInformation
	//  (Handler_51E890, 0, Handler_51EAB0, node,
	//  GSA[132]); Decrease.
	static void State_5211F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_51E890, 0, &Handler_51EAB0, node, (Scriptbaked*)GlobalScriptsArray[132]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x521810: Helper_51D950; no
	//  saved -> Helper_51D430(mode 0); no saved ->
	//  marker 0x10 params[0x58] = 0, marker 0x11
	//  params[0x5C] = 0.0f,
	//  StoreMethodInformation(Handler_521220, -1,
	//  Handler_5208B0, node, GSA[132]); Decrease.
	static void State_521810(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D950(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
		{
			int modeBuf[1] = { 0 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!thread->HasSavedCallStack())
			{
				if (node)
					node->_86B4B0(0x10);
				SetParamWord(node, 0x58, 0);
				if (node)
					node->_86B4B0(0x11);
				SetParamFloat(node, 0x5c, 0.0f);
				thread->StoreMethodInformation(&Handler_521220, -1, &Handler_5208B0, node, (Scriptbaked*)GlobalScriptsArray[132]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5218A0: marker 0x10 params
	//  [0x58] = 0, marker 0x11 params[0x5C] = 0.0f;
	//  Helper_51DD30; no saved -> Helper_51D430
	//  (mode 4); no saved ->
	//  StoreMethodInformation(Handler_521220, -1,
	//  Handler_5208B0, node, GSA[132]); Decrease.
	static void State_5218A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x10);
		SetParamWord(node, 0x58, 0);
		if (node)
			node->_86B4B0(0x11);
		SetParamFloat(node, 0x5c, 0.0f);
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51DD30(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
		{
			int modeBuf[1] = { 4 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!thread->HasSavedCallStack())
				thread->StoreMethodInformation(&Handler_521220, -1, &Handler_5208B0, node, (Scriptbaked*)GlobalScriptsArray[132]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x521930: StoreMethodInformation
	//  (Handler_51FC70, 0, Handler_521000, node,
	//  GSA[132]); Decrease.
	static void State_521930(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_51FC70, 0, &Handler_521000, node, (Scriptbaked*)GlobalScriptsArray[132]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x521960: Helper_51D950; no
	//  saved -> Helper_51D430(mode 0); no saved ->
	//  marker 0x10/0x11 clear,
	//  StoreMethodInformation(Handler_51FC70, -1,
	//  Handler_5208B0, node, GSA[132]); Decrease.
	static void State_521960(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D950(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
		{
			int modeBuf[1] = { 0 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!thread->HasSavedCallStack())
			{
				if (node)
					node->_86B4B0(0x10);
				SetParamWord(node, 0x58, 0);
				if (node)
					node->_86B4B0(0x11);
				SetParamFloat(node, 0x5c, 0.0f);
				thread->StoreMethodInformation(&Handler_51FC70, -1, &Handler_5208B0, node, (Scriptbaked*)GlobalScriptsArray[132]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5219F0: marker 0x10 params
	//  [0x58] = 0, marker 0x11 params[0x5C] = 0.0f;
	//  Helper_51DD30; no saved -> Helper_51D430
	//  (mode 4); no saved ->
	//  StoreMethodInformation(Handler_51FC70, -1,
	//  Handler_5208B0, node, GSA[132]); Decrease.
	static void State_5219F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x10);
		SetParamWord(node, 0x58, 0);
		if (node)
			node->_86B4B0(0x11);
		SetParamFloat(node, 0x5c, 0.0f);
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51DD30(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
		{
			int modeBuf[1] = { 4 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!thread->HasSavedCallStack())
				thread->StoreMethodInformation(&Handler_51FC70, -1, &Handler_5208B0, node, (Scriptbaked*)GlobalScriptsArray[132]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x521D20: StoreMethodInformation
	//  (Handler_521A80, 0, Handler_521000, node,
	//  GSA[132]); Decrease.
	static void State_521D20(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_521A80, 0, &Handler_521000, node, (Scriptbaked*)GlobalScriptsArray[132]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x521D50: marker 0x10 params
	//  [0x58] = 0, marker 0x11 params[0x5C] = 0.0f;
	//  StoreMethodInformation(Handler_521A80, -1,
	//  Handler_5208B0, node, GSA[132]); Decrease.
	static void State_521D50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x10);
		SetParamWord(node, 0x58, 0);
		if (node)
			node->_86B4B0(0x11);
		SetParamFloat(node, 0x5c, 0.0f);
		thread->StoreMethodInformation(&Handler_521A80, -1, &Handler_5208B0, node, (Scriptbaked*)GlobalScriptsArray[132]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x521DB0: Helper_51DCC0; no
	//  saved -> Helper_51D430(mode 0); no saved ->
	//  marker 0x10/0x11 clear,
	//  StoreMethodInformation(Handler_521A80, -1,
	//  Handler_5208B0, node, GSA[132]); Decrease.
	static void State_521DB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51DCC0(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
		{
			int modeBuf[1] = { 0 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!thread->HasSavedCallStack())
			{
				if (node)
					node->_86B4B0(0x10);
				SetParamWord(node, 0x58, 0);
				if (node)
					node->_86B4B0(0x11);
				SetParamFloat(node, 0x5c, 0.0f);
				thread->StoreMethodInformation(&Handler_521A80, -1, &Handler_5208B0, node, (Scriptbaked*)GlobalScriptsArray[132]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x522150: Helper_51DCC0; no
	//  saved -> Helper_51D430(mode 0); no saved ->
	//  marker 0x10/0x11 clear,
	//  StoreMethodInformation(Handler_521E40, -1,
	//  Handler_5208B0, node, GSA[132]); Decrease.
	static void State_522150(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51DCC0(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
		{
			int modeBuf[1] = { 0 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!thread->HasSavedCallStack())
			{
				if (node)
					node->_86B4B0(0x10);
				SetParamWord(node, 0x58, 0);
				if (node)
					node->_86B4B0(0x11);
				SetParamFloat(node, 0x5c, 0.0f);
				thread->StoreMethodInformation(&Handler_521E40, -1, &Handler_5208B0, node, (Scriptbaked*)GlobalScriptsArray[132]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5221E0: poll prop 6 on
	//  params[0x70] node, send -10 {poll6, 360.0f} to
	//  params[0x78] node; no saved ->
	//  Helper_51D430(mode 5); no saved ->
	//  StoreMethodInformation(Handler_521E40, -1,
	//  Handler_521A80, node, GSA[132]); Decrease.
	static void State_5221E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node70 = ParamNode(node, 0x70);
		Node* const node78 = ParamNode(node, 0x78);
		uint32_t poll6 = 0;
		PollWord_869E80(node70, 6, poll6);
		uint32_t buf[2] = { poll6, 0x43b40000 };
		SendScript_869E60(node78, -10, buf);
		if (!thread->HasSavedCallStack())
		{
			int modeBuf[1] = { 5 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!thread->HasSavedCallStack())
				thread->StoreMethodInformation(&Handler_521E40, -1, &Handler_521A80, node, (Scriptbaked*)GlobalScriptsArray[132]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x522280: parent params[0x14]
	//  == 7: send -5 {0} to Cache280 node; saved ->
	//  Decrease only. Else/no-send:
	//  StoreMethodInformation(Handler_5208B0, -1,
	//  Handler_521A80, node, GSA[132]); Decrease.
	static void State_522280(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (ParamWord(parent, 0x14) == 7)
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -5, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		thread->StoreMethodInformation(&Handler_5208B0, -1, &Handler_521A80, node, (Scriptbaked*)GlobalScriptsArray[132]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5222E0: parent params[0x14]
	//  == 7: slot0 = 0, send -5 {0} to Cache280 node;
	//  saved -> Decrease. Else poll prop 6 on params
	//  [0x70] node, send -10 {poll6, 360.0f} to params
	//  [0x78] node; no saved -> Helper_51D430
	//  (mode 5); no saved ->
	//  StoreMethodInformation(Handler_5208B0, -1,
	//  Handler_521A80, node, GSA[132]); Decrease.
	static void State_5222E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node70 = ParamNode(node, 0x70);
		Node* const node78 = ParamNode(node, 0x78);
		if (ParamWord(parent, 0x14) == 7)
		{
			thread->CurrentLocalSlot(0) = 0;
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -5, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			uint32_t poll6 = 0;
			PollWord_869E80(node70, 6, poll6);
			uint32_t buf[2] = { poll6, 0x43b40000 };
			SendScript_869E60(node78, -10, buf);
		}
		if (!thread->HasSavedCallStack())
		{
			int modeBuf[1] = { 5 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!thread->HasSavedCallStack())
				thread->StoreMethodInformation(&Handler_5208B0, -1, &Handler_521A80, node, (Scriptbaked*)GlobalScriptsArray[132]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5223C0: Helper_51D950; no
	//  saved -> Helper_51D430(mode 5); no saved ->
	//  StoreMethodInformation(Handler_51E070, -1,
	//  Handler_521A80, node, GSA[132]); Decrease.
	static void State_5223C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D950(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
		{
			int modeBuf[1] = { 5 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!thread->HasSavedCallStack())
				thread->StoreMethodInformation(&Handler_51E070, -1, &Handler_521A80, node, (Scriptbaked*)GlobalScriptsArray[132]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x522670: marker 0 params
	//  [0x8] = 0; TriggerGlobalScript 0x635 {0} on
	//  params[0x70] node; no saved ->
	//  StoreMethodInformation(Handler_522430, -1,
	//  null, node, null); Decrease.
	static void State_522670(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node70 = ParamNode(node, 0x70);
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0x8, 0);
		{
			uint32_t buf[1] = { 0 };
			if (node70)
				node70->TriggerGlobalScript(0x635, buf);
		}
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_522430, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5226C0: marker 0 params
	//  [0x8] = 0; StoreMethodInformation
	//  (Handler_522430, 0, Handler_521220, node,
	//  GSA[132]); Decrease.
	static void State_5226C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0x8, 0);
		thread->StoreMethodInformation(&Handler_522430, 0, &Handler_521220, node, (Scriptbaked*)GlobalScriptsArray[132]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x522700: parent params[0x14]
	//  == 7 and Common params[0x84] node params
	//  [0x48] params[0x6C] == 0x14 -> Decrease only.
	//  Else params[0x40] clear ->
	//  StoreMethodInformation(Handler_51E890, 0,
	//  Handler_522430, node, GSA[132]); saved-gated
	//  Helper_51D760 then StoreMethodInformation
	//  (Handler_51E890, 0, Handler_51E3F0, node,
	//  GSA[132]); Decrease.
	static void State_522700(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const common84 = ParamNode(CommonScriptNode, 0x84);
		if (ParamWord(parent, 0x14) == 7 && ParamWord(ParamNode(ParamNode(common84, 0x18), 0x48), 0x6c) == 0x14)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node, 0x40) == 0)
		{
			thread->StoreMethodInformation(&Handler_51E890, 0, &Handler_522430, node, (Scriptbaked*)GlobalScriptsArray[132]);
		}
		else
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D760(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!thread->HasSavedCallStack())
				thread->StoreMethodInformation(&Handler_51E890, 0, &Handler_51E3F0, node, (Scriptbaked*)GlobalScriptsArray[132]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x522790: marker 9 params
	//  [0x3C] = 1; StoreMethodInformation
	//  (Handler_51E890, 0, Handler_522430, node,
	//  GSA[132]); Decrease.
	static void State_522790(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(9);
		SetParamWord(node, 0x3c, 1);
		thread->StoreMethodInformation(&Handler_51E890, 0, &Handler_522430, node, (Scriptbaked*)GlobalScriptsArray[132]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5227D0: Helper_51D950; no
	//  saved -> Helper_51D430(mode 1); no saved ->
	//  StoreMethodInformation(Handler_51FC70, -1,
	//  Handler_521A80, node, GSA[132]); Decrease.
	static void State_5227D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D950(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
		{
			int modeBuf[1] = { 1 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!thread->HasSavedCallStack())
				thread->StoreMethodInformation(&Handler_51FC70, -1, &Handler_521A80, node, (Scriptbaked*)GlobalScriptsArray[132]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x522840: Helper_51D950; no
	//  saved -> Helper_51D430(mode 2); no saved ->
	//  StoreMethodInformation(Handler_51FC70, -1,
	//  Handler_521A80, node, GSA[132]); Decrease.
	static void State_522840(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D950(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
		{
			int modeBuf[1] = { 2 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_51D430(thread, modeBuf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!thread->HasSavedCallStack())
				thread->StoreMethodInformation(&Handler_51FC70, -1, &Handler_521A80, node, (Scriptbaked*)GlobalScriptsArray[132]);
		}
		thread->DecreaseStateMessageCount();
	}
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_combat_ctrl", "Node", false, true);
		
		inst->AddMember(0xbd1, nullptr, 0);
		inst->AddMember(0x1120, nullptr, 0);
		inst->AddMember(0xc7d, nullptr, 0);
		inst->AddMember(0x1686, nullptr, 0);
		inst->AddMember(0x1687, nullptr, 0);
		inst->AddMember(0x1688, nullptr, 0);
		inst->AddMember(0x15c1, nullptr, 0);
		inst->AddMember(0x15c2, nullptr, 0);
		inst->AddMember(0x151c, (char*)"25.000000", 0);
		inst->AddMember(0x1689, (char*)"false", 0);
		inst->AddMember(0x88b, nullptr, 0);
		inst->AddMember(0x15ff, (char*)"true", 0);
		inst->AddMember(0x168a, (char*)"false", 0);
		inst->AddMember(0x168b, (char*)"true", 0);
		inst->AddMember(0xa7a, nullptr, 0);
		inst->AddMember(0xd54, (char*)"false", 0);
		inst->AddMember(0x168c, (char*)"false", 0);
		inst->AddMember(0x168d, (char*)"0.500000", 0);
		inst->AddMember(0x168e, (char*)"true", 0);
		inst->AddMember(0xd52, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x1533, nullptr, 0);
		inst->AddMember(0x168f, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		inst->AddMember(0x164c, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		
		//  Native ctor 0x5228b0: field_60 0x51d2a0, 43 methods, 20 locals (claim verified).
		inst->SetField60(&Handler_51D2A0);
		inst->AddMethod(0x93, &Handler_522430, &State_522670);
		inst->AddMethod(0x93, &Handler_51EAB0, &State_51FC00);
		inst->AddMethod(0x93, &Handler_51E3F0, &State_51E720);
		inst->AddMethod(0x11e, &Handler_51E890, &State_51EA50);
		inst->AddMethod(0x11e, &Handler_51DF00, &State_51EA80);
		inst->AddMethod(0x11f, &Handler_51E890, &State_51EA20);
		inst->AddMethod(0x13a, &Handler_51D2A0, &State_51E7C0);
		inst->AddMethod(0x13c, &Handler_51D2A0, &State_51D310);
		inst->AddMethod(0x233, &Handler_51E890, &State_51E980);
		inst->AddMethod(0x233, &Handler_51E3F0, &State_51E650);
		inst->AddMethod(0x41b, &Handler_521220, &State_5218A0);
		inst->AddMethod(0x41b, &Handler_51FC70, &State_5219F0);
		inst->AddMethod(0x41b, &Handler_521A80, &State_521DB0);
		inst->AddMethod(0x41b, &Handler_521E40, &State_522150);
		inst->AddMethod(0x41b, &Handler_51EAB0, &State_51FC50);
		inst->AddMethod(0x41c, &Handler_5208B0, &State_520E10);
		inst->AddMethod(0x41c, &Handler_51E070, &State_520FA0);
		inst->AddMethod(0x4e3, &Handler_522430, &State_5226C0);
		inst->AddMethod(0x4e3, &Handler_51E890, &State_51D3D0);
		inst->AddMethod(0x4ec, &Handler_51E890, &State_5211F0);
		inst->AddMethod(0x58d, &Handler_51FC70, &State_520740);
		inst->AddMethod(0x58d, &Handler_51E3F0, &State_51D400);
		inst->AddMethod(0x5f8, &Handler_51E890, &State_522700);
		inst->AddMethod(0x61d, &Handler_51E890, &State_522790);
		inst->AddMethod(0x669, &Handler_521220, &State_521810);
		inst->AddMethod(0x669, &Handler_51FC70, &State_521960);
		inst->AddMethod(0x669, &Handler_521A80, &State_521D50);
		inst->AddMethod(0x669, &Handler_5208B0, &State_522280);
		inst->AddMethod(0x669, &Handler_51EAB0, &State_51FC30);
		inst->AddMethod(0x669, &Handler_51E070, &State_520F70);
		inst->AddMethod(0x66a, &Handler_51FC70, &State_521930);
		inst->AddMethod(0x66a, &Handler_521A80, &State_521D20);
		inst->AddMethod(0x66b, &Handler_51FC70, &State_5227D0);
		inst->AddMethod(0x66b, &Handler_521A80, &State_520770);
		inst->AddMethod(0x66b, &Handler_521E40, &State_520810);
		inst->AddMethod(0x66b, &Handler_5208B0, &State_520ED0);
		inst->AddMethod(0x66c, &Handler_51FC70, &State_522840);
		inst->AddMethod(0x66c, &Handler_521A80, &State_5207C0);
		inst->AddMethod(0x66c, &Handler_521E40, &State_520860);
		inst->AddMethod(0x66c, &Handler_5208B0, &State_520F20);
		inst->AddMethod(0x66d, &Handler_521E40, &State_5221E0);
		inst->AddMethod(0x66d, &Handler_5208B0, &State_5222E0);
		inst->AddMethod(0x66d, &Handler_51E070, &State_5223C0);
		inst->AddLocal(&Handler_51D2A0, nullptr);  // type 0
		inst->AddLocal(&Handler_51DF00, nullptr);  // type 0
		inst->AddLocal(&Handler_51E890, nullptr);  // type 0
		inst->AddLocal(&Handler_51DFA0, nullptr);  // type 0
		inst->AddLocal(&Handler_51EAB0, nullptr);  // type None
		inst->AddLocal(&Handler_51EAB0, nullptr);  // type None
		inst->AddLocal(&Handler_51EAB0, nullptr);  // type None
		inst->AddLocal(&Handler_51EAB0, nullptr);  // type None
		inst->AddLocal(&Handler_51EAB0, nullptr);  // type None
		inst->AddLocal(&Handler_521220, nullptr);  // type 0
		inst->AddLocal(&Handler_51FC70, nullptr);  // type None
		inst->AddLocal(&Handler_521A80, nullptr);  // type None
		inst->AddLocal(&Handler_521E40, nullptr);  // type None
		inst->AddLocal(&Handler_5208B0, nullptr);  // type None
		inst->AddLocal(&Handler_5208B0, nullptr);  // type None
		inst->AddLocal(&Handler_5208B0, nullptr);  // type None
		inst->AddLocal(&Handler_51E070, nullptr);  // type 0
		inst->AddLocal(&Handler_522430, nullptr);  // type 0
		inst->AddLocal(&Handler_521000, nullptr);  // type None
		inst->AddLocal(&Handler_51E3F0, nullptr);  // type 0
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_combat_ctrl::Create();
