class character_Combat_Move_ctrl : public Scriptbaked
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


	//  Purpose: native @0x62BBB0 (thread unused, float*
	//  buf): *buf = buf[1] * 360.0f * 0.159155f.
	static void Helper_62BBB0(ScriptThread* thread, float* buf)
	{
		(void)thread;
		if (buf)
			buf[0] = buf[1] * 360.0f * 0.159155f;
	}

	//  Purpose: native @0x4778D0 ReleaseMemory on an owned
	//  string word (animation_ctrl copy): free the
	//  pool-strdup copy; port zeroes it.
	static void ReleaseStringWord_4778D0(uint32_t& word)
	{
		if (word)
		{
			delete[] (char*)(uintptr_t)word;
			word = 0;
		}
	}

	//  Purpose: matrix-to-quaternion conversion (@0x46BB10,
	//  bird_aictrl copy): 4x4 row-major matrix -> quat
	//  (x,y,z,w) via trace/diagonal branches.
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

	//  Purpose: native @0x5145F0 (thread unused, float*
	//  inOut): *inOut == 0 -> *inOut = 0; else *inOut =
	//  poll prop 0x2D (@0x488290) on the *inOut node.
	static void Helper_5145F0(ScriptThread* thread, float* inOut)
	{
		(void)thread;
		if (!inOut)
			return;
		uint32_t word;
		std::memcpy(&word, inOut, sizeof(word));
		if (word == 0)
		{
			*inOut = 0.0f;
			return;
		}
		uint32_t polled = 0;
		PollWord_869E80((Node*)(uintptr_t)word, 0x2d, polled);
		std::memcpy(inOut, &polled, sizeof(polled));
	}

	//  Purpose: native @0x524230 (thread unused, float*
	//  buf with buf[3] = mode word): writes a direction
	//  vec3 into buf[0..2] by mode: 0 {0,0,1}, 1
	//  {0.7071,0,0}, 2 {1,0,0}, 3 {0.7071,0,-0.7071},
	//  4 GetOutVector (@0x487E80), 5 {0,0,-0.7071},
	//  6 GetLeftVector (@0x487EE0), 7 {-0.7071,0,0.7071},
	//  8 GetInVector (@0x487E50); other modes leave buf.
	static void Helper_524230(ScriptThread* thread, float* buf)
	{
		(void)thread;
		if (!buf)
			return;
		int mode;
		std::memcpy(&mode, &buf[3], sizeof(mode));
		const float k = 0.70710677f;
		switch (mode)
		{
		case 0: buf[0] = 0.0f; buf[1] = 0.0f; buf[2] = 1.0f; break;
		case 1: buf[0] = k; buf[1] = 0.0f; buf[2] = 0.0f; break;
		case 2: buf[0] = 1.0f; buf[1] = 0.0f; buf[2] = 0.0f; break;
		case 3: buf[0] = k; buf[1] = 0.0f; buf[2] = -k; break;
		case 4:
		{
			Vector4f v;
			if (tBuiltin)
				tBuiltin->GetOutVector(v);
			buf[0] = v.x; buf[1] = v.y; buf[2] = v.z;
			break;
		}
		case 5: buf[0] = 0.0f; buf[1] = 0.0f; buf[2] = -k; break;
		case 6:
		{
			Vector4f v;
			if (tBuiltin)
				tBuiltin->GetLeftVector(v);
			buf[0] = v.x; buf[1] = v.y; buf[2] = v.z;
			break;
		}
		case 7: buf[0] = -k; buf[1] = 0.0f; buf[2] = k; break;
		case 8:
		{
			Vector4f v;
			if (tBuiltin)
				tBuiltin->GetInVector(v);
			buf[0] = v.x; buf[1] = v.y; buf[2] = v.z;
			break;
		}
		default: break;
		}
	}

	//  Purpose: native @0x524020 (thread): reset anim
	//  speeds (SetSpeedMultiplier @0x5010A0 on Common
	//  params[0x84] params[0x4C]/[0x48] nodes with Cache
	//  params[0x5A0] float bits), SetCrossBlendFactor
	//  (@0x50B410, 1) on params[0x34] params[0x50] node,
	//  marker 0x1F9 on Cache node, Cache params[0x864] =
	//  0, send -5 to Cache280 {0}; saved-gated send -10
	//  to Cache260 params[0x14] {0}, send -9 {Common
	//  params[0x84] word, 0} to it; saved-gated poll
	//  prop 0 and prop 2 on this node, prop2 set ->
	//  re-poll both, TriggerGlobalScript 0x28A {0} on
	//  this node.
	static void Helper_524020(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const common84 = ParamNode(CommonScriptNode, 0x84);
		if (AnimLayer* const anim = common84 ? dynamic_cast<AnimLayer*>(ParamNode(common84, 0x4c)) : nullptr)
			anim->SetSpeedMultiplier(ParamFloat(CacheScriptNode, 0x5a0));
		if (AnimLayer* const anim = common84 ? dynamic_cast<AnimLayer*>(ParamNode(common84, 0x48)) : nullptr)
			anim->SetSpeedMultiplier(ParamFloat(CacheScriptNode, 0x5a0));
		{
			Node* const target50 = ParamNode(ParamNode(node, 0x34), 0x50);
			if (AnimLayer* const anim = target50 ? dynamic_cast<AnimLayer*>(target50) : nullptr)
				anim->SetTargetCrossBlendFactor(1.0f);
		}
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x1f9);
		SetParamWord(CacheScriptNode, 0x864, 0);
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -5, buf);
		}
		if (!thread->HasSavedCallStack())
		{
			Node* const target14 = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
			uint32_t buf[1] = { 0 };
			SendScript_869E60(target14, -10, buf);
			if (!thread->HasSavedCallStack())
			{
				uint32_t buf2[2] = { ParamWord(CommonScriptNode, 0x84), 0 };
				SendScript_869E60(target14, -9, buf2);
				if (!thread->HasSavedCallStack())
				{
					uint32_t pv0 = 0, pv2 = 0;
					PollWord_869E80(node, 0, pv0);
					PollWord_869E80(node, 2, pv2);
					if (pv2 != 0)
					{
						PollWord_869E80(node, 0, pv0);
						PollWord_869E80(node, 2, pv2);
						if (node)
							node->TriggerGlobalScript(0x28a, nullptr);
					}
				}
			}
		}
	}

	//  Purpose: native @0x5333F0 (thread, uint32_t*
	//  buf[4]): when parent params[0x80]/[0x84] differ
	//  from buf[0]/buf[1] or params[0x98] set: marker
	//  0x1F params[0x98] = 0, dispatch 0x46 {buf[0],
	//  -1} on node, send -7 (null) to node, dispatch
	//  0x47 {buf[1], -1} on node, send -6 (null) to
	//  node, SetCrossBlendSpeed(0) twice on node,
	//  send -63 (null) to node (saved bails between);
	//  pick word = buf[0] (buf[1] when buf[2] float >
	//  0.5); Cache730 list elem match (index 0/1/2/3
	//  modelled): marker 5 parent params[0x24] =
	//  7/5/4/6 and marker 0x19 params[0x80] =
	//  0/1/2/3. Always: SetPlayPos1/2 (x2) on buf[3]
	//  node with buf[3] float, SetTargetCrossBlend-
	//  Factor(buf[2] float) x2 on it (@0x50B460).
	static void Helper_5333F0(ScriptThread* thread, uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (!buf)
			return;
		if (ParamWord(parent, 0x80) != buf[0] || ParamWord(parent, 0x84) != buf[1] || ParamWord(node, 0x98) != 0)
		{
			if (node)
				node->_86B4B0(0x1f);
			SetParamWord(node, 0x98, 0);
			{
				uint32_t dbuf[2] = { buf[0], 0xffffffff };
				if (node)
					node->_86A250(0x46, dbuf);
			}
			if (thread->HasSavedCallStack())
				return;
			SendScript_869E60(node, -7, nullptr);
			if (thread->HasSavedCallStack())
				return;
			{
				uint32_t dbuf[2] = { buf[1], 0xffffffff };
				if (node)
					node->_86A250(0x47, dbuf);
			}
			if (thread->HasSavedCallStack())
				return;
			SendScript_869E60(node, -6, nullptr);
			if (thread->HasSavedCallStack())
				return;
			if (AnimLayer* const anim = node ? dynamic_cast<AnimLayer*>(node) : nullptr)
			{
				anim->SetCrossBlendSpeed(0.0f);
				anim->SetCrossBlendSpeed(0.0f);
			}
			SendScript_869E60(node, -63, nullptr);
			if (thread->HasSavedCallStack())
				return;
			uint32_t pick = buf[0];
			{
				float f2;
				std::memcpy(&f2, &buf[2], sizeof(f2));
				if (f2 > 0.5f)
					pick = buf[1];
			}
			const uint32_t listWord = ParamWord(CacheScriptNode, 0x730);
			for (int idx = 0; idx < 4; ++idx)
			{
				if (pick == ListElemByType(65, listWord, idx))
				{
					static const int kParentModes[4] = { 7, 5, 4, 6 };
					if (parent)
						parent->_86B4B0(5);
					SetParamWord(parent, 0x24, (uint32_t)kParentModes[idx]);
					if (node)
						node->_86B4B0(0x19);
					SetParamWord(node, 0x80, (uint32_t)idx);
					break;
				}
			}
		}
		{
			float f3, f2;
			std::memcpy(&f3, &buf[3], sizeof(f3));
			std::memcpy(&f2, &buf[2], sizeof(f2));
			Node* const target = (Node*)(uintptr_t)buf[3];
			if (AnimLayer* const anim = target ? dynamic_cast<AnimLayer*>(target) : nullptr)
			{
				anim->SetPlayPos1(f3);
				anim->SetPlayPos2(f3);
				anim->SetPlayPos1(f3);
				anim->SetPlayPos2(f3);
				anim->SetTargetCrossBlendFactor(f2);
				anim->SetTargetCrossBlendFactor(f2);
			}
		}
	}

	//  Purpose: native @0x523D30 (thread): ResetIgnoreList
	//  on node; no saved: send -12 {params[0x34]
	//  params[0x8C] word, its params[0x20] word} to the
	//  0x8C node; no saved: TriggerGlobalScript 0x288
	//  {0} on Cache264 params[0x38] node; no saved:
	//  AddScriptProperty(0x2D, 0) on node,
	//  TriggerGlobalScript 0x62B {0} on node; no saved:
	//  send -64 (null) to node; no saved:
	//  Helper_62E1B0 (Common current) pair {params
	//  [0x28] params[0x20] word, 4} then {params[0x24]
	//  word, 4}; no saved: poll prop 0 on node,
	//  TriggerGlobalScript 0x344 {0} on node; no
	//  saved: params[0x34] word == Common params[0x84]
	//  and params[0x7C] set: send -8 {Cache260 params
	//  [0x14] word, Common84 word, params[0x7C] word,
	//  0.2f, 0.2f, 0.4f} to params[0x7C] node; no
	//  saved: Cache270 params[0xC] == 0 or params
	//  [0x2C] != 0x12: send -4 {64.0f, 1.0f} to Cache
	//  params[0x260] node; no saved (after either):
	//  send -6 {1.0f, -1.0f, Cache254 params[0x44]
	//  params[0x4] float, -1.0f} to Cache params
	//  [0x29C] node.
	static void Helper_523D30(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->ResetIgnoreList();
		if (thread->HasSavedCallStack())
			return;
		{
			Node* const node8c = ParamNode(ParamNode(node, 0x34), 0x8c);
			uint32_t buf[2] = { ParamWord(ParamNode(node, 0x34), 0x8c), ParamWord(node8c, 0x20) };
			SendScript_869E60(node8c, -12, buf);
		}
		if (thread->HasSavedCallStack())
			return;
		{
			uint32_t buf[1] = { 0 };
			Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x38);
			if (target)
				target->TriggerGlobalScript(0x288, buf);
		}
		if (thread->HasSavedCallStack())
			return;
		{
			uint32_t zero = 0;
			if (node)
				node->AddScriptProperty(0x2d, &zero);
			node->TriggerGlobalScript(0x62b, nullptr);
		}
		if (thread->HasSavedCallStack())
			return;
		SendScript_869E60(node, -64, nullptr);
		if (thread->HasSavedCallStack())
			return;
		for (int off = 0x20; off <= 0x24; off += 4)
		{
			uint32_t pair[2] = { ParamWord(ParamNode(node, 0x28), off), 4 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (thread->HasSavedCallStack())
				return;
		}
		{
			uint32_t pv0 = 0;
			PollWord_869E80(node, 0, pv0);
			if (node)
				node->TriggerGlobalScript(0x344, nullptr);
		}
		if (thread->HasSavedCallStack())
			return;
		if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84) && ParamWord(node, 0x7c) != 0)
		{
			Node* const node7c = ParamNode(node, 0x7c);
			uint32_t buf[6] = { ParamWord(ParamNode(CacheScriptNode, 0x260), 0x14),
				ParamWord(CommonScriptNode, 0x84), ParamWord(node, 0x7c), 0x3e4ccccd, 0x3e4ccccd, 0x3ecccccd };
			SendScript_869E60(node7c, -8, buf);
			if (thread->HasSavedCallStack())
				return;
			Node* const cache270p = ParamNode(CacheScriptNode, 0x270);
			if (ParamWord(cache270p, 0xc) == 0 || ParamWord(cache270p, 0x2c) != 0x12)
			{
				float buf2[2] = { 64.0f, 1.0f };
				SendScript_869E60(ParamNode(CacheScriptNode, 0x260), -4, buf2);
				if (thread->HasSavedCallStack())
					return;
			}
			{
				float buf3[4] = { 1.0f, -1.0f, ParamFloat(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x44), 0x4), -1.0f };
				SendScript_869E60(ParamNode(CacheScriptNode, 0x29c), -6, buf3);
			}
		}
	}

	//  Purpose: native @0x5336E0 (thread, uint* out):
	//  marker 0x20 on parent, parent params[0xD0] = 0;
	//  world pos of node saved. No saved: scale 1.4
	//  (1.8 when poll 0x2A8 on params[0x34] params
	//  [0x24] node == 0xD), send -12 {scale} to params
	//  [0x34] params[0x28] node; no saved: marker 0x13
	//  params[0x68] = 0; params[0x34] == Common
	//  params[0x84] and params[0x28] params[0x28] set
	//  and params[0x28] params[0x20] params[0x14] ==
	//  0x10: *out = params[0x68], return. Else loop
	//  over params[0x34] params[0x28] params[0x58]
	//  list (marker 0x14 each): poll 0xF5 on the list
	//  node, poll 0x696: mode 1/0x29 -> marker 0x13
	//  params[0x68] = 8, marker 0x20 parent params
	//  [0xD0] = 1; modes 0x13/0x22/0x28 -> nothing;
	//  else marker 0x20 parent params[0xD0] = 1,
	//  direction classify: diff = world pos - saved
	//  pos normalized, GetInVector converted on
	//  params[0x34] node, dot with diff; orient vec
	//  from node34 world pos, x = bVar3 (x <= 0);
	//  dot bands set params[0x68] (marker 0x13):
	//  >0.92388 -> 0 (with parent[0xD0] clear/set when
	//  params[0x28] params[0x20] mode 7 + rand < 0.3),
	//  (0.382683, 0.92388] -> 7 if bVar3 else 1 (same
	//  parent[0xD0] segment), (-0.382683, 0.382683] ->
	//  6/2, (-0.92388, -0.382683] -> 5/3,
	//  <= -0.92388 -> 4. Marker 0xB params[0x38] =
	//  params[0x68], *out = params[0x68].
	static void Helper_5336E0(ScriptThread* thread, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node34 = ParamNode(node, 0x34);
		if (parent)
			parent->_86B4B0(0x20);
		SetParamWord(parent, 0xd0, 0);
		Vector4f wp0;
		if (node)
			node->GetWorldPos(wp0);
		if (thread->HasSavedCallStack())
			return;
		float scale = 1.4f;
		Node* const node24 = ParamNode(node34, 0x24);
		if (node24)
		{
			uint32_t v2a8 = 0;
			PollWord_86A6A0(node24, 0x2a8, v2a8);
			if (v2a8 == 0xd)
				scale = 1.8f;
		}
		{
			float buf[1] = { scale };
			SendScript_869E60(ParamNode(node34, 0x28), -12, buf);
		}
		if (thread->HasSavedCallStack())
			return;
		if (node)
			node->_86B4B0(0x13);
		SetParamWord(node, 0x68, 0);
		Node* const node28 = ParamNode(node, 0x28);
		if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84)
			&& ParamWord(node28, 0x28) != 0
			&& ParamWord(ParamNode(node28, 0x20), 0x14) == 0x10)
		{
			if (out)
				*out = ParamWord(node, 0x68);
			return;
		}
		{
			Node* const list28 = ParamNode(node34, 0x28);
			Node* const list58 = ParamNode(list28, 0x58);
			const uint32_t listWord = ParamWord(ParamNode(list28, 0x18), 0x58);
			const int count = ListCountByType(65, listWord);
			for (int idx = 0; idx < count; ++idx)
			{
				if (list58)
					list58->_86B4B0(0x14);
				uint32_t vF5 = 0, v696 = 0;
				PollWord_86A6A0(list58, 0xf5, vF5);
				PollWord_86A6A0(list58, 0x696, v696);
				auto latch8 = [&]() {
					if (node)
						node->_86B4B0(0x13);
					SetParamWord(node, 0x68, 8);
					if (parent)
						parent->_86B4B0(0x20);
					SetParamWord(parent, 0xd0, 1);
				};
				if (v696 == 1 || v696 == 0x29)
				{
					latch8();
					continue;
				}
				if (v696 == 0x13 || v696 == 0x22 || v696 == 0x28)
					continue;
				if (parent)
					parent->_86B4B0(0x20);
				SetParamWord(parent, 0xd0, 1);
				Vector4f wp;
				if (node)
					node->GetWorldPos(wp);
				float dx = wp.x - wp0.x;
				float dy = wp.y - wp0.y;
				float dz = wp.z - wp0.z;
				float ndx = dx, ndy = dy, ndz = dz;
				if (dx * dx + dy * dy + dz * dz != 0.0f)
				{
					const float inv = 1.0f / sqrtf(dx * dx + dy * dy + dz * dz);
					ndx *= inv;
					ndy *= inv;
					ndz *= inv;
				}
				Vector4f conv;
				if (tBuiltin)
					tBuiltin->GetInVector(conv);
				if (node34)
					node34->ConvertDirectionToWorldSpaceV4((int*)&conv);
				const float dot = conv.x * ndx + conv.y * ndy + conv.z * ndz;
				Vector4f w34;
				if (node34)
					node34->GetWorldPos(w34);
				const bool bVar3 = w34.x <= 0.0f;
				auto parentD0Segment = [&]() {
					Node* const node28p20 = ParamNode(node28, 0x20);
					if (node28p20 && ParamWord(node28p20, 0x18) == 7)
					{
						if (parent)
							parent->_86B4B0(0x20);
						SetParamWord(parent, 0xd0, 0);
						if (ParamWord(ParamNode(node34, 0x18), 0x18) == 0xd)
						{
							float randF = 0.0f;
							if (tBuiltin)
								tBuiltin->Rand_number(&randF);
							if (randF < 0.3f)
							{
								if (parent)
									parent->_86B4B0(0x20);
								SetParamWord(parent, 0xd0, 1);
							}
						}
					}
				};
				if (node)
					node->_86B4B0(0x13);
				if (dot > 0.92388f)
				{
					SetParamWord(node, 0x68, 0);
					parentD0Segment();
				}
				else if (dot > 0.382683f)
				{
					parentD0Segment();
					SetParamWord(node, 0x68, bVar3 ? 7 : 1);
				}
				else if (dot > -0.382683f)
				{
					SetParamWord(node, 0x68, bVar3 ? 6 : 2);
				}
				else if (dot > -0.92388f)
				{
					SetParamWord(node, 0x68, bVar3 ? 5 : 3);
				}
				else
				{
					SetParamWord(node, 0x68, 4);
				}
			}
		}
		if (node)
			node->_86B4B0(0xb);
		SetParamWord(node, 0x38, ParamWord(node, 0x68));
		if (out)
			*out = ParamWord(node, 0x68);
	}

	//  Purpose: native @0x532510 (thread, float* buf):
	//  probe setup on node (GetSharedProbe, Trigger B8
	//  on probe, saved bails), SetPos node to buf[6..8]
	//  vec, probe+0xF0 = 0.5f, CallPropertySetter(0xF3,
	//  10.0f) on probe, probe+0xE8 = Common params
	//  [0xBC] word, TriggerScript 0x3A/0x3A {buf[9]
	//  word} and 0x44/0xAE (null) on buf[9] node.
	//  Rand <= 0.5: mid = buf[6..8] - buf[0..2]*3.5 -
	//  buf[3..5]*1.5; else mid = buf[3..5]*1.5 +
	//  (buf[6..8] - buf[0..2]*3.5). TriggerScript
	//  0x47/0xB1 {mid..., -1} on probe; hit and poll
	//  0x119 on probe < 2: normalize (buf[6..8]-mid),
	//  probe2 = buf[6..8] + norm*2; second 0x47 hit
	//  and poll119 < 2: marker 1 on node, world pos
	//  diff normalize, out = wp + norm*0.5. Else out =
	//  probe GetContactPos (@0x91CD80). RemoveIgnoreNode
	//  (@0x88F450) on probe with buf[9] word; no saved:
	//  SetPos node to out.
	static void Helper_532510(ScriptThread* thread, float* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Vector4f outVec;
		{
			CollisionProbe* probe = nullptr;
			if (node)
				node->GetSharedProbe(&probe);
			Node* const probeNode = (Node*)(uintptr_t)probe;
			if (thread->HasSavedCallStack())
				return;
			if (probeNode)
				probeNode->TriggerGlobalScript(0xb8, nullptr);
			if (thread->HasSavedCallStack())
				return;
			Vector4f seed(buf[6], buf[7], buf[8], 0.0f);
			if (node)
				node->SetPos(seed);
			if (thread->HasSavedCallStack())
				return;
			if (probeNode)
			{
				*(float*)((char*)probeNode + 0xf0) = 0.5f;
				float tenF = 10.0f;
				probeNode->CallPropertySetter(0xf3, &tenF);
				NodeWordRef(probeNode, 0xe8) = ParamWord(CommonScriptNode, 0xbc);
			}
			if (thread->HasSavedCallStack())
				return;
			Node* const nodeBuf9 = (Node*)(uintptr_t)(uint32_t)buf[9];
			uint32_t word9;
			std::memcpy(&word9, &buf[9], sizeof(word9));
			if (nodeBuf9)
				nodeBuf9->TriggerScript(0x3a, 0x3a, (const uint8_t*)&word9);
			if (thread->HasSavedCallStack())
				return;
			if (nodeBuf9)
				nodeBuf9->TriggerScript(0x44, 0xae, nullptr);
			if (thread->HasSavedCallStack())
				return;
			float randF = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randF);
			Vector4f mid;
			if (randF <= 0.5f)
			{
				mid.x = buf[6] - buf[0] * 3.5f - buf[3] * 1.5f;
				mid.y = buf[7] - buf[1] * 3.5f - buf[4] * 1.5f;
				mid.z = buf[8] - buf[2] * 3.5f - buf[5] * 1.5f;
			}
			else
			{
				mid.x = buf[3] * 1.5f + (buf[6] - buf[0] * 3.5f);
				mid.y = buf[4] * 1.5f + (buf[7] - buf[1] * 3.5f);
				mid.z = buf[5] * 1.5f + (buf[8] - buf[2] * 3.5f);
			}
			mid.a = 0.0f;
			bool resolved = false;
			{
				uint32_t tbuf[8];
				tbuf[0] = (uint32_t)mid.x;
				tbuf[1] = (uint32_t)mid.y;
				tbuf[2] = (uint32_t)mid.z;
				tbuf[3] = 0;
				tbuf[4] = (uint32_t)buf[6];
				tbuf[5] = (uint32_t)buf[7];
				tbuf[6] = (uint32_t)buf[8];
				tbuf[7] = 0xffffffff;
				if (probeNode)
					probeNode->TriggerScript(0x47, 0xb1, (const uint8_t*)tbuf);
				if (tbuf[0] != 0)
				{
					float poll119 = 0.0f;
					PollFloat_86A6A0(probeNode, 0x119, poll119);
					if (poll119 < 2.0f)
					{
						float dx = buf[6] - mid.x;
						float dy = buf[7] - mid.y;
						float dz = buf[8] - mid.z;
						if (dx * dx + dy * dy + dz * dz != 0.0f)
						{
							const float inv = 1.0f / sqrtf(dx * dx + dy * dy + dz * dz);
							dx *= inv;
							dy *= inv;
							dx *= 0.0f + 2.0f;
							dy *= 2.0f;
							dz *= 2.0f;
						}
						Vector4f mid2(buf[6] + dx, buf[7] + dy, buf[8] + dz, 0.0f);
						uint32_t tbuf2[8];
						tbuf2[0] = (uint32_t)mid2.x;
						tbuf2[1] = (uint32_t)mid2.y;
						tbuf2[2] = (uint32_t)mid2.z;
						tbuf2[3] = 0;
						tbuf2[4] = (uint32_t)buf[6];
						tbuf2[5] = (uint32_t)buf[7];
						tbuf2[6] = (uint32_t)buf[8];
						tbuf2[7] = 0xffffffff;
						if (probeNode)
							probeNode->TriggerScript(0x47, 0xb1, (const uint8_t*)tbuf2);
						if (tbuf2[0] != 0)
						{
							float poll119b = 0.0f;
							PollFloat_86A6A0(probeNode, 0x119, poll119b);
							if (poll119b < 2.0f)
							{
								if (node)
									node->_86B4B0(1);
								Vector4f wp;
								if (node)
									node->GetWorldPos(wp);
								float ddx = buf[6] - wp.x;
								float ddy = buf[7] - wp.y;
								float ddz = buf[8] - wp.z;
								if (ddx * ddx + ddy * ddy + ddz * ddz != 0.0f)
								{
									const float inv = 1.0f / sqrtf(ddx * ddx + ddy * ddy + ddz * ddz);
									ddx *= inv;
									ddy *= inv;
									ddz *= inv;
								}
								outVec.x = wp.x + ddx * 0.5f;
								outVec.y = wp.y + ddy * 0.5f;
								outVec.z = wp.z + ddz * 0.5f;
								outVec.a = 0.0f;
								resolved = true;
							}
						}
					}
				}
			}
			if (!resolved && probe)
				probe->GetContactPos(outVec);
			uint32_t word9b;
			std::memcpy(&word9b, &buf[9], sizeof(word9b));
			if (probeNode)
				probeNode->RemoveIgnoreNode((int*)&word9b);
			if (!thread->HasSavedCallStack())
			{
				Vector4f posVec(outVec.x, outVec.y, outVec.z, 0.0f);
				if (node)
					node->SetPos(posVec);
			}
		}
	}

	//  Purpose: field_60 handler native @0x5230F0 (park
	//  handler): state 0 parks (state 1, Sleeping set /
	//  SleepRealTime clear, scene-time read when old
	//  SleepRealTime bit was clear, deadline -1);
	//  states 1/2 gate 2 (-1 pop @0x48E470, 1 stays,
	//  else parks); other states pop.
	static void Handler_5230F0(ScriptThread* thread)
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

	//  Purpose: state @0x523160: pair-clear (@0x629490,
	//  Common current) chain params[0x58] (marker
	//  0x11), params[0x40] (0xD), params[0x78] (0x17),
	//  params[0x7C] (0x18), params[0xA8] (0x21),
	//  saved-gated between each; Decrease.
	static void State_523160(ScriptThread* thread, void*)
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
		pairClear(0x58, 0x11);
		if (!thread->HasSavedCallStack())
		{
			pairClear(0x40, 0xd);
			if (!thread->HasSavedCallStack())
			{
				pairClear(0x78, 0x17);
				if (!thread->HasSavedCallStack())
				{
					pairClear(0x7c, 0x18);
					if (!thread->HasSavedCallStack())
						pairClear(0xa8, 0x21);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5232A0: marker 0x11 params
	//  [0x58] = 0, marker 0xD params[0x40] = 0;
	//  Decrease.
	static void State_5232A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x11);
		SetParamWord(node, 0x58, 0);
		if (node)
			node->_86B4B0(0xd);
		SetParamWord(node, 0x40, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5232E0: marker 2, params
	//  [0x14] = 0; params[0x10] word in {0x1B, 0x1F,
	//  0x1C, 0x20, 0x1D, 0x1E, 0x15, 0x1A, 0x2C, 0x2F,
	//  0x30} -> marker 2 again, params[0x14] = 1;
	//  Decrease.
	static void State_5232E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(2);
		SetParamWord(node, 0x14, 0);
		const uint32_t mode = ParamWord(node, 0x10);
		if (mode == 0x1b || mode == 0x1f || mode == 0x1c || mode == 0x20 || mode == 0x1d
			|| mode == 0x1e || mode == 0x15 || mode == 0x1a || mode == 0x2c || mode == 0x2f || mode == 0x30)
		{
			if (node)
				node->_86B4B0(2);
			SetParamWord(node, 0x14, 1);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5233E0: params[0x34] word ==
	//  Common params[0x84] -> send -5 {0} to Cache280
	//  node; Decrease.
	static void State_5233E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -5, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x523420: same shape as
	//  State_5233E0 (params[0x34] == Common params
	//  [0x84] -> send -5 {0} to Cache280 node);
	//  Decrease.
	static void State_523420(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -5, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x523460: marker 0x1F, params
	//  [0x98] = 1; Decrease.
	static void State_523460(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x1f);
		SetParamWord(node, 0x98, 1);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x525030: marker 3, params
	//  [0x18] = Cache2B0 params[0xA8] float;
	//  Decrease.
	static void State_525030(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(3);
		SetParamFloat(node, 0x18, ParamFloat(ParamNode(CacheScriptNode, 0x2b0), 0xa8));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x525090: grandparent latch:
	//  params[0x34] = grandparent word (marker 0xA),
	//  params[0x1C] = its params[0x68] (marker 4),
	//  params[0x20] = params[0x60] (5), params[0x24] =
	//  params[0x70] (6), params[0x28] = params[0x6C]
	//  (7), params[0x2C] = params[0x58] (8), params
	//  [0x30] = params[0x4C] (9);
	//  StoreMethodInformation(Handler_5230F0, 0,
	//  Handler_523350, node, GSA[111]); Decrease.
	static void State_525090(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* gp = ParentNode(node);
		gp = ParentNode(gp);
		if (node)
			node->_86B4B0(0xa);
		SetParamWord(node, 0x34, (uint32_t)(uintptr_t)gp);
		const int srcOffsets[6] = { 0x68, 0x60, 0x70, 0x6c, 0x58, 0x4c };
		const int dstOffsets[6] = { 0x1c, 0x20, 0x24, 0x28, 0x2c, 0x30 };
		for (int i = 0; i < 6; ++i)
		{
			if (node)
				node->_86B4B0(4 + i);
			SetParamWord(node, dstOffsets[i], ParamWord(gp, srcOffsets[i]));
		}
		thread->StoreMethodInformation(&Handler_5230F0, 0, &Handler_523350, node, (Scriptbaked*)GlobalScriptsArray[111]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Handler native @0x523350 (thread handler):
	//  jump table @0x5233D0, states 0..3. State 0: send
	//  -11 {0} to params[0x1C] node, gate 1 -> state 2
	//  + SetSleepTime(-1.0f). States 2/3 gate 3
	//  pop-only. Pop tail plain.
	static void Handler_523350(ScriptThread* thread)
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
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node, 0x1c), -11, buf);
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

	//  Purpose: Handler native @0x525160 (thread handler):
	//  jump table @0x52527C, states 0..5. State 0:
	//  send -25 {0} to params[0x34] params[0x8C] node,
	//  gate 1 -> state 2 + frame-wait. States 2/3
	//  gate 3: Helper_523D30 (CurrentScriptNode =
	//  node), gate 4, send -36 {0, 0} to parent,
	//  gate 5 pop-only-ish (no-saved pops). Pop tail
	//  plain.
	static void Handler_525160(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 5)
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
		Node* const node8c = ParamNode(ParamNode(node, 0x34), 0x8c);
		if (state == 0)
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node8c, -25, buf);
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
		//  state 5
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(5);
			if (result == 1)
				return;
		}
		popTail();
		return;
	SleepFrame2:
		thread->SetCurrentStackState(2);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	Case3Body:
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_523D30(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(4))
			return;
	Case4Body:
		{
			uint32_t buf[2] = { 0, 0 };
			SendScript_869E60(parent, -36, buf);
		}
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
			{
				popTail();
				return;
			}
			if (result == 1)
				return;
		}
		popTail();
	}

	//  Purpose: state @0x5252A0: Helper_523D30; no
	//  saved -> StoreMethodInformation
	//  (Handler_525160, -1, Handler_523350, node,
	//  GSA[111]); Decrease.
	static void State_5252A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_523D30(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_525160, -1, &Handler_523350, node, (Scriptbaked*)GlobalScriptsArray[111]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Handler native @0x5252E0 (thread handler):
	//  states 0..5, 4 stack words. State 0 adjusts 4,
	//  slots 1/3 = 0, send -25 {0} to params[0x34]
	//  params[0x8C] node, gate 1 -> state 2 +
	//  frame-wait. States 2/3 gate 3: Helper_523D30,
	//  gate 4, send -36 {0, 0} to parent, gate 5
	//  pop-only-ish (no-saved pops). Pop tail:
	//  stack -= 4, pop. Jump table @0x52542C.
	static void Handler_5252E0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 4; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 5)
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
		Node* const node8c = ParamNode(ParamNode(node, 0x34), 0x8c);
		if (state == 0)
		{
			thread->AdjustStackSize(4);
			thread->CurrentLocalSlot(1) = 0;
			thread->CurrentLocalSlot(3) = 0;
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node8c, -25, buf);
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
		//  state 5
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(5);
			if (result == 1)
				return;
		}
		popTail();
		return;
	SleepFrame2:
		thread->SetCurrentStackState(2);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	Case3Body:
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_523D30(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(4))
			return;
	Case4Body:
		{
			uint32_t buf[2] = { 0, 0 };
			SendScript_869E60(parent, -36, buf);
		}
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
			{
				popTail();
				return;
			}
			if (result == 1)
				return;
		}
		popTail();
	}

	//  Purpose: state @0x525450: Helper_523D30; no
	//  saved -> StoreMethodInformation
	//  (Handler_5252E0, -1, Handler_523350, node,
	//  GSA[111]); Decrease.
	static void State_525450(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_523D30(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_5252E0, -1, &Handler_523350, node, (Scriptbaked*)GlobalScriptsArray[111]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Handler native @0x525490 (thread handler):
	//  states 0..0x10, 15 stack words. State 0 adjusts
	//  15, marker 0xF parent params[0x6C] = 0x2C, zero
	//  vec (GetZeroVector @0x487F70) into params[0x20]
	//  params[0xB4..BC] (marker 0xF on params[0x20]
	//  node); params[0x34] word == Common params[0x84]
	//  -> send -11 {params[0x20] params[0x10..1C] vec4,
	//  3} to params[0x20] node, gate 1. Else lab767:
	//  dispatch 0x5E {Cache744 elem direct, -1} on
	//  parent, gate 5. Params[0x24] set -> send -23
	//  (null) to it, gate 6. Slots 12/11/13 = 0/5/0,
	//  slot14 = 20.0f; TriggerGlobalScript 0x463
	//  {20.0f} on node, gate 7. Lab8aa: slot12 +=
	//  TimePassed; params[0x34] == Common84 and
	//  slot13 == 0 and slot12 > 1 and Cache260
	//  params[0xB4] == 69.0f: send -4 {104.0f, 1.0f}
	//  to Cache260 node, gate 8, slot13 = 1.
	//  Slot14 <= slot12 (and !=): TriggerGlobalScript
	//  0x62B (null) on params[0x70] node, gate 9,
	//  send -64 (null) to node, gate 10. Marker 0x15
	//  params[0x70] = 0, send -36 {0, 0} to node,
	//  gate 0xB, TriggerGlobalScript 0x663 (null) on
	//  params[0x70] node, gate 0xC. Marker 0 on node,
	//  latch parent params[0x50] into params[0x1C]
	//  params[0x24] (marker 7 on params[0x1C] node
	//  first for params[0x34]... modelled direct),
	//  gate 0xD. Cache274 tick - slot0 > 100:
	//  ResetIgnoreList on node, gate 0xE. State 0xF +
	//  frame-wait. States 15/16 gate 0x10 pop-only.
	//  Common gate-1 tail (states 0/1 after send):
	//  send -8 {Common84 word, params[0x78] word,
	//  0.25f, 0.25f, 0.5f} to Cache260 params[0x14]
	//  node, gate 2. Cache260 params[0xB4] == 64.0f:
	//  send -4 {69.0f, 1.0f} to Cache260 node, gate 3.
	//  Marker 0xF on params[0x20] node storing
	//  {8.0f, 10.0f, 8.0f} into params[0xB4..BC],
	//  send -6 {1.0f, -1.0f, Cache254 params[0x44]
	//  params[0x8] * 0.75f, -1.0f} to Cache260 node,
	//  gate 4 -> lab767. Pop tail: stack -= 15, pop.
	static void Handler_525490(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 0xf; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x10)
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
		Node* const node20 = ParamNode(node, 0x20);
		Node* const node20Params = ParamNode(node20, 0x18);
		Node* const node70 = ParamNode(node, 0x70);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		float hFBuf2[2] = {};
		uint32_t hUBuf1[1] = {};
		if (state == 0)
		{
			thread->AdjustStackSize(0xf);
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0x2c);
			{
				Vector4f zeroVec;
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				if (node20)
					node20->_86B4B0(0xf);
				SetParamFloat(node20Params, 0xb4, zeroVec.x);
				SetParamFloat(node20Params, 0xb8, zeroVec.y);
				SetParamFloat(node20Params, 0xbc, zeroVec.z);
			}
			if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
			{
				uint32_t buf[5] = { ParamWord(node20Params, 0x10), ParamWord(node20Params, 0x14),
					ParamWord(node20Params, 0x18), ParamWord(node20Params, 0x1c), 3 };
				SendScript_869E60(node20, -11, buf);
				if (!gate(1))
					return;
				goto Case1Body;
			}
			goto Lab767;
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
			goto Lab767;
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
			goto Lab8aa;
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
			goto Case9Body;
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
			goto Case11Body;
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
			goto Case14Body;
		}
		//  states 15/16
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x10);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Case1Body:
		{
			uint32_t buf[5] = { ParamWord(CommonScriptNode, 0x84), ParamWord(node, 0x78),
				0x3e800000, 0x3e800000, 0x3f000000 };
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -8, buf);
		}
		if (!gate(2))
			return;
	Case2Body:
		if (ParamFloat(ParamNode(CacheScriptNode, 0x260), 0xb4) == 64.0f)
		{
			hFBuf2[0] = 69.0f; hFBuf2[1] = 1.0f;
			SendScript_869E60(ParamNode(CacheScriptNode, 0x260), -4, hFBuf2);
			if (!gate(3))
				return;
		Case3Body:
			(void)0;
		}
		if (node20)
			node20->_86B4B0(0xf);
		SetParamFloat(node20Params, 0xb4, 8.0f);
		SetParamFloat(node20Params, 0xb8, 10.0f);
		SetParamFloat(node20Params, 0xbc, 8.0f);
		{
			float buf[4] = { 1.0f, -1.0f,
				ParamFloat(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x44), 0x8) * 0.75f, -1.0f };
			SendScript_869E60(ParamNode(CacheScriptNode, 0x260), -6, buf);
		}
		if (!gate(4))
			return;
	Lab767:
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x744), 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(5))
			return;
	Case5Body:
		if (ParamWord(node, 0x24) != 0)
		{
			SendScript_869E60(ParamNode(node, 0x24), -23, nullptr);
			if (!gate(6))
				return;
		Case6Body:
			(void)0;
		}
		slotF(12) = 0.0f;
		thread->CurrentLocalSlot(11) = 5;
		thread->CurrentLocalSlot(13) = 0;
		slotF(14) = 20.0f;
		{
			float buf[1] = { 20.0f };
			if (node)
				node->TriggerGlobalScript(0x463, (const uint8_t*)buf);
		}
		if (!gate(7))
			return;
	Lab8aa:
		slotF(12) += Scene::TimePassed;
		if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84)
			&& thread->CurrentLocalSlot(13) == 0 && slotF(12) > 1.0f
			&& ParamFloat(ParamNode(CacheScriptNode, 0x260), 0xb4) == 69.0f)
		{
			hFBuf2[0] = 104.0f; hFBuf2[1] = 1.0f;
			SendScript_869E60(ParamNode(CacheScriptNode, 0x260), -4, hFBuf2);
			if (!gate(8))
				return;
		Case8Body:
			thread->CurrentLocalSlot(13) = 1;
		}
		if (slotF(14) <= slotF(12) && slotF(12) != slotF(14))
		{
			hUBuf1[0] = 0;
			if (node70)
				node70->TriggerGlobalScript(0x62b, hUBuf1);
			if (!gate(9))
				return;
		Case9Body:
			SendScript_869E60(node, -64, nullptr);
			if (!gate(10))
				return;
		Case10Body:
			if (node)
				node->_86B4B0(0x15);
			SetParamWord(node, 0x70, 0);
			{
				uint32_t buf[2] = { 0, 0 };
				SendScript_869E60(node, -36, buf);
			}
			if (!gate(0xb))
				return;
		Case11Body:
			{
				uint32_t buf[1] = { 0 };
				if (node70)
					node70->TriggerGlobalScript(0x663, buf);
			}
			if (!gate(0xc))
				return;
		Case12Body:
			ScriptThread::CurrentScriptNode = node;
			if (node)
				node->_86B4B0(0);
			SetParamWord(ParamNode(node, 0x1c), 0x24, ParamWord(parent, 0x50));
			if (!gate(0xd))
				return;
		Case13Body:
			if ((int32_t)ParamWord(ParamNode(CacheScriptNode, 0x274), 0x4)
				- thread->CurrentLocalSlot(0) > 100)
			{
				if (node)
					node->ResetIgnoreList();
				if (!gate(0xe))
					return;
			Case14Body:
				(void)0;
			}
		}
		thread->SetCurrentStackState(0xf);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Purpose: state @0x525B80: marker 5 on parent,
	//  parent params[0x24] = 4; Helper_523D30; no saved
	//  -> send -36 {0, 10} to parent; no saved ->
	//  StoreMethodInformation(Handler_525490, -1,
	//  Handler_523350, node, GSA[111]); Decrease.
	static void State_525B80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (parent)
			parent->_86B4B0(5);
		SetParamWord(parent, 0x24, 4);
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_523D30(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
		{
			uint32_t buf[2] = { 0, 10 };
			SendScript_869E60(parent, -36, buf);
			if (!thread->HasSavedCallStack())
				thread->StoreMethodInformation(&Handler_525490, -1, &Handler_523350, node, (Scriptbaked*)GlobalScriptsArray[111]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x525C10: slot1 = params[0x1C]
	//  params[0x38] word, slot2 = 0. HasPropertyId
	//  (Cache params[0xCC]) on params[0x34] node set:
	//  poll prop 0 on it; set and != 0x13 after repoll
	//  -> Decrease. Else: Cache270 params[0x4] list
	//  word, marker 0 on it, poll 0x2A8 on slot1 node;
	//  nested elem (modelled direct) == 1 -> Decrease.
	//  Else slot2 = 1; diff vec = params[0x3C..44] -
	//  world pos + y+0.8 into slots 3..5 (when no saved
	//  callstack after poll in native order); normalize
	//  into slots 6..8; GetLeftVector (@0x487EE0)
	//  converted on params[0x34] node; slot9 = dot(conv,
	//  norm) * Common params[0x4C] float. No saved:
	//  marker 0xF6 on Cache458 node, poll 0x191 on it;
	//  GetInVector converted on params[0x34] node;
	//  marker 0xF6 + poll 0x191 again; slots 3..5 =
	//  conv2 * poll2 * 4 + slots3..5 * poll1 * 5. No
	//  saved: IgnoreNode (@0x88F4D0) slot1 word on
	//  params[0x34] node; no saved: marker 0x15,
	//  params[0x70] = slot1, slot0 = Cache274 tick,
	//  TriggerGlobalScript 0xD7 {350.0f, params[0x34]
	//  word, params[0x34] word, slots 3..5, params
	//  [0x54] float, params[0x3C..44] vec, 1} on
	//  params[0x34] node. No saved: slot9 in
	//  [-22, 22] -> rand(5) slot10, Cache750 elem,
	//  marker 0x1B4 on elem, send -65 {elem} to elem;
	//  > 22 -> rand(2), Cache754, marker 0x1B5;
	//  < -22 -> rand(2), Cache758, marker 0x1B6.
	//  Decrease.
	static void State_525C10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node1c = ParamNode(node, 0x1c);
		Node* const node1cParams = ParamNode(node1c, 0x18);
		Node* const node34 = ParamNode(node, 0x34);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		thread->CurrentLocalSlot(1) = (int)ParamWord(node1cParams, 0x38);
		thread->CurrentLocalSlot(2) = 0;
		{
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
			if (node34)
				node34->HasPropertyId(ga);
			if (ga[0] == 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			uint32_t pv0 = 0;
			PollWord_869E80(node34, 0, pv0);
			if (pv0 != 0)
			{
				PollWord_869E80(node34, 0, pv0);
				if (pv0 != 0x13)
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}
		Node* const cache270 = ParamNode(CacheScriptNode, 0x270);
		const uint32_t listWord270 = ParamWord(cache270, 0x4);
		if (cache270)
			cache270->_86B4B0(0);
		Node* const slot1Node = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1);
		uint32_t v2a8 = 0;
		PollWord_86A6A0(slot1Node, 0x2a8, v2a8);
		if (ListElemByType(65, listWord270, (int)v2a8) == 1)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->CurrentLocalSlot(2) = 1;
		Vector4f wp;
		if (node)
			node->GetWorldPos(wp);
		slotF(3) = ParamFloat(node1cParams, 0x3c) - wp.x;
		slotF(4) = ParamFloat(node1cParams, 0x40) - wp.y + 0.8f;
		slotF(5) = ParamFloat(node1cParams, 0x44) - wp.z;
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			float dx = slotF(3), dy = slotF(4), dz = slotF(5);
			if (dx * dx + dy * dy + dz * dz != 0.0f)
			{
				const float inv = 1.0f / sqrtf(dx * dx + dy * dy + dz * dz);
				dx *= inv;
				dy *= inv;
				dz *= inv;
			}
			slotF(6) = dx;
			slotF(7) = dy;
			slotF(8) = dz;
			Vector4f conv;
			if (tBuiltin)
				tBuiltin->GetLeftVector(conv);
			if (node34)
				node34->ConvertDirectionToWorldSpaceV4((int*)&conv);
			slotF(9) = (conv.x * dx + conv.y * dy + conv.z * dz) * ParamFloat(CommonScriptNode, 0x4c);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const cache458 = ParamNode(CacheScriptNode, 0x458);
		if (cache458)
			cache458->_86B4B0(0xf6);
		float poll191a = 0.0f;
		PollFloat_86A6A0(cache458, 0x191, poll191a);
		Vector4f conv2;
		if (tBuiltin)
			tBuiltin->GetInVector(conv2);
		{
			float dirBuf[4] = { slotF(6), slotF(7), slotF(8), 0.0f };
			if (node34)
				node34->ConvertDirectionToWorldSpaceV4((int*)dirBuf);
			conv2.x = dirBuf[0] * poll191a;
			conv2.y = dirBuf[1] * poll191a;
			conv2.z = dirBuf[2] * poll191a;
		}
		if (cache458)
			cache458->_86B4B0(0xf6);
		float poll191b = 0.0f;
		PollFloat_86A6A0(cache458, 0x191, poll191b);
		slotF(3) = conv2.x * poll191b * 4.0f + slotF(3) * poll191a * 5.0f;
		slotF(4) = conv2.y * poll191b * 4.0f + slotF(4) * poll191a * 5.0f;
		slotF(5) = conv2.z * poll191b * 4.0f + slotF(5) * poll191a * 5.0f;
		{
			int slotWord = thread->CurrentLocalSlot(1);
			if (node34)
				node34->IgnoreNode(&slotWord);
		}
		if (!thread->HasSavedCallStack())
		{
			if (node)
				node->_86B4B0(0x15);
			SetParamWord(node, 0x70, (uint32_t)thread->CurrentLocalSlot(1));
			thread->CurrentLocalSlot(0) = (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 0x4);
			uint32_t buf[11];
			buf[0] = 0x43af0000; // 350.0f
			buf[1] = ParamWord(node, 0x34);
			buf[2] = ParamWord(node, 0x34);
			buf[3] = (uint32_t)thread->CurrentLocalSlot(3);
			buf[4] = (uint32_t)thread->CurrentLocalSlot(4);
			buf[5] = (uint32_t)thread->CurrentLocalSlot(5);
			buf[6] = ParamWord(node1cParams, 0x54);
			buf[7] = ParamWord(node1cParams, 0x3c);
			buf[8] = ParamWord(node1cParams, 0x40);
			buf[9] = ParamWord(node1cParams, 0x44);
			buf[10] = 1;
			if (node34)
				node34->TriggerGlobalScript(0xd7, buf);
			if (!thread->HasSavedCallStack())
			{
				const float dot9 = slotF(9);
				int randBound = 0;
				int cacheOff = 0;
				int markerId = 0;
				if (dot9 <= 22.0f && dot9 >= -22.0f)
				{
					randBound = 5;
					cacheOff = 0x750;
					markerId = 0x1b4;
				}
				else if (dot9 > 22.0f)
				{
					randBound = 2;
					cacheOff = 0x754;
					markerId = 0x1b5;
				}
				else
				{
					randBound = 2;
					cacheOff = 0x758;
					markerId = 0x1b6;
				}
				int randBuf[2] = { 0, randBound };
				if (tBuiltin)
					tBuiltin->Rand_integer(randBuf);
				thread->CurrentLocalSlot(10) = randBuf[0];
				const uint32_t elem = ListElemByType(65, ParamWord(CacheScriptNode, cacheOff), randBuf[0]);
				Node* const elemNode = (Node*)(uintptr_t)elem;
				if (elemNode)
					elemNode->_86B4B0(markerId);
				uint32_t sbuf[1] = { elem };
				SendScript_869E60(elemNode, -65, sbuf);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Handler native @0x526730 (thread handler):
	//  jump table @0x526BD8xx, states 0..0x15, 1 stack
	//  word. State 0 adjusts 1; params[0x34] word ==
	//  Common params[0x84]: marker 0x18 params[0x7C] =
	//  Cache260 params[0x14] params[0x10] word,
	//  FindNode_Impl("RamMoveCamPos") on node (marker
	//  0x17) into params[0x78], gate 1. Params[0x78]
	//  clear: marker 0x17 params[0x78] = params[0x7C].
	//  Marker 0x15 params[0x70] = 0,
	//  Helper_62E180 (Common current) pair {params
	//  [0x28] params[0x20] word, 4}, gate 2, same with
	//  params[0x24] word, gate 3. Send -8 {20.0f} to
	//  params[0x28] node, gate 4, dispatch 0x5E
	//  {Cache740 word, Cache1FC} on parent, gate 5,
	//  send -14 {0} to params[0x28] node, gate 6,
	//  send -19 {95, 1.0f} to params[0x28] node,
	//  gate 7 -> state 8 + SetSleepTime(-1.0f).
	//  States 8/9 gate 9: marker 0x21 params[0xA8] = 0;
	//  Cache5B4 == 0 and Cache254 params[0x3C]
	//  params[0xC4] == 0: marker 0xD6 on Cache3D8
	//  node, marker 0x21, elem (index 108 modelled)
	//  into params[0xA8]; else same with index 109.
	//  Send -16 {elem} to elem node, gate 10 -> state
	//  0xB frame-wait. States 0xB/0xC gate 0xC: send
	//  -18 {params[0xA8] word, 0} to params[0xA8]
	//  node, gate 0xD -> state 0xE frame-wait.
	//  States 0xE/0xF gate 0xF: TriggerGlobalScript
	//  0x630 {0} on params[0x2C] node, gate 0x10,
	//  send -21 {0} to params[0x2C] node, gate 0x11,
	//  send -62 {0} to params[0x2C] node, gate 0x12
	//  (no-saved also) -> state 0x13,
	//  PushToCallStack(Handler_525490, 0, node,
	//  GSA[111]). States 0x13/0x14 gate 0x14: send -12
	//  {0} to params[0x2C] node, gate 0x15 pop-only.
	//  Pop tail: stack -= 1, pop.
	static void Handler_526730(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x15)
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
		Node* const node28 = ParamNode(node, 0x28);
		Node* const node2c = ParamNode(node, 0x2c);
		if (state == 0)
		{
			thread->AdjustStackSize(1);
			if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
			{
				SetParamWord(node, 0x7c, ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), 0x10));
				if (node)
					node->_86B4B0(0x18);
				int found[2] = { 0, (int)"RamMoveCamPos" };
				if (node)
					node->FindNode_Impl(found);
				if (node)
					node->_86B4B0(0x17);
				SetParamWord(node, 0x78, (uint32_t)found[0]);
			}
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
			goto Case7Body;
		}
		if (state == 8 || state == 9)
		{
			if (!gate(9))
				return;
			goto Case89;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			goto FrameWaitB;
		}
		if (state == 0xb || state == 0xc)
		{
			if (!gate(0xc))
				return;
			goto CaseBC;
		}
		if (state == 0xd)
		{
			if (!gate(0xd))
				return;
			goto FrameWaitE;
		}
		if (state == 0xe || state == 0xf)
		{
			if (!gate(0xf))
				return;
			goto CaseEF;
		}
		if (state == 0x10)
		{
			if (!gate(0x10))
				return;
			goto Case10Body;
		}
		if (state == 0x11)
		{
			if (!gate(0x11))
				return;
			goto Case11Body;
		}
		if (state == 0x12)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(0x12);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
			goto PushTail;
		}
		if (state == 0x13 || state == 0x14)
		{
			if (!gate(0x14))
				return;
			goto Case1314;
		}
		//  state 0x15
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x15);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Case1Body:
		if (ParamWord(node, 0x78) == 0)
		{
			if (node)
				node->_86B4B0(0x17);
			SetParamWord(node, 0x78, ParamWord(node, 0x7c));
		}
		if (node)
			node->_86B4B0(0x15);
		SetParamWord(node, 0x70, 0);
		{
			uint32_t pair[2] = { ParamWord(node28, 0x20), 4 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(thread, pair);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(2))
			return;
	Case2Body:
		{
			uint32_t pair[2] = { ParamWord(node28, 0x24), 4 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(thread, pair);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(3))
			return;
	Case3Body:
		{
			float buf[1] = { 20.0f };
			SendScript_869E60(node28, -8, buf);
		}
		if (!gate(4))
			return;
	Case4Body:
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x740), ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(5))
			return;
	Case5Body:
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node28, -14, buf);
		}
		if (!gate(6))
			return;
	Case6Body:
		{
			uint32_t buf[2] = { 95, 0x3f800000 };
			SendScript_869E60(node28, -19, buf);
		}
		if (!gate(7))
			return;
	Case7Body:
		thread->SetCurrentStackState(8);
		thread->SetSleepTime(-1.0f, false);
		return;
	Case89:
		if (node)
			node->_86B4B0(0x21);
		SetParamWord(node, 0xa8, 0);
		{
			const bool firstBranch = ParamWord(CacheScriptNode, 0x5b4) == 0
				&& ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), 0xc4) == 0;
			Node* const cache3d8 = ParamNode(CacheScriptNode, 0x3d8);
			if (cache3d8)
				cache3d8->_86B4B0(0xd6);
			if (node)
				node->_86B4B0(0x21);
			const int elemIdx = firstBranch ? 108 : 109;
			const uint32_t elem = ListElemByType(65, ParamWord(CacheScriptNode, 0x3d8), elemIdx);
			SetParamWord(node, 0xa8, elem);
			uint32_t buf[1] = { elem };
			SendScript_869E60((Node*)(uintptr_t)elem, -16, buf);
		}
		if (!gate(10))
			return;
	FrameWaitB:
		thread->SetCurrentStackState(0xb);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	CaseBC:
		{
			uint32_t buf[2] = { ParamWord(node, 0xa8), 0 };
			SendScript_869E60(ParamNode(node, 0xa8), -18, buf);
		}
		if (!gate(0xd))
			return;
	FrameWaitE:
		thread->SetCurrentStackState(0xe);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	CaseEF:
		{
			uint32_t buf[1] = { 0 };
			if (node2c)
				node2c->TriggerGlobalScript(0x630, buf);
		}
		if (!gate(0x10))
			return;
	Case10Body:
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node2c, -21, buf);
		}
		if (!gate(0x11))
			return;
	Case11Body:
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node2c, -62, buf);
		}
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x12);
			if (result == -1)
			{
				popTail();
				return;
			}
			if (result == 1)
				return;
		}
	PushTail:
		thread->SetCurrentStackState(0x13);
		thread->PushToCallStack(&Handler_525490, 0, node, (Scriptbaked*)GlobalScriptsArray[111]);
		return;
	Case1314:
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node2c, -12, buf);
		}
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x15);
			if (result == 1)
				return;
		}
		popTail();
	}

	//  Purpose: state @0x526D60: Helper_523D30; no saved
	//  -> StoreMethodInformation(Handler_526730, -1,
	//  Handler_523350, node, GSA[111]); Decrease.
	static void State_526D60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_523D30(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_526730, -1, &Handler_523350, node, (Scriptbaked*)GlobalScriptsArray[111]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x526DA0: StoreMethodInformation
	//  (Handler_526730, -1, Handler_523350, node,
	//  GSA[111]); Decrease.
	static void State_526DA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_526730, -1, &Handler_523350, node, (Scriptbaked*)GlobalScriptsArray[111]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x526DD0: slot0 = 2, Decrease.
	static void State_526DD0(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 2;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x526DF0: slot0 = 2, Decrease.
	static void State_526DF0(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 2;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x526E10: slot0 = 2, Decrease.
	static void State_526E10(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 2;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x526E30: clear Sleeping bit,
	//  frame-wait deadline -1, Decrease.
	static void State_526E30(ScriptThread* thread, void*)
	{
		thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x526E50: marker 3 on params
	//  [0x34] params[0x88] node, its params[0x10] =
	//  0.0f; send -16 {params[0xA8] word} to Cache254
	//  params[0x3C] node; no saved: Cache270
	//  params[0xC] == 0 or params[0x2C] == 0x12 ->
	//  marker 0x15 params[0x70] = 0, Helper_523D30, no
	//  saved -> send -36 {0, 0} to parent, no saved ->
	//  TriggerGlobalScript 0x663 {0} on node. Else
	//  (C != 0 and 2C != 0x12): send -4 {64.0f, 0.0f}
	//  to Cache260 node, no saved -> marker 0x15
	//  segment. Decrease.
	static void State_526E50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node88 = ParamNode(ParamNode(node, 0x34), 0x88);
		if (node88)
			node88->_86B4B0(3);
		SetParamFloat(ParamNode(node88, 0x18), 0x10, 0.0f);
		{
			uint32_t buf[1] = { ParamWord(node, 0xa8) };
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -16, buf);
		}
		if (!thread->HasSavedCallStack())
		{
			Node* const cache270p = ParamNode(CacheScriptNode, 0x270);
			const bool marker116 = ParamWord(cache270p, 0xc) == 0 || ParamWord(cache270p, 0x2c) == 0x12;
			if (!marker116)
			{
				float buf[2] = { 64.0f, 0.0f };
				SendScript_869E60(ParamNode(CacheScriptNode, 0x260), -4, buf);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			if (node)
				node->_86B4B0(0x15);
			SetParamWord(node, 0x70, 0);
			{
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = node;
				Helper_523D30(thread);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			}
			if (!thread->HasSavedCallStack())
			{
				uint32_t buf[2] = { 0, 0 };
				SendScript_869E60(parent, -36, buf);
				if (!thread->HasSavedCallStack())
				{
					uint32_t buf0[1] = { 0 };
					if (node)
						node->TriggerGlobalScript(0x663, buf0);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x526F80: marker 0x1F9 on Cache
	//  node, Cache params[0x864] = 0, send -5 {0} to
	//  Cache280 node; no saved: send -4 {0} to params
	//  [0x34] params[0x9C] node; no saved: send -36
	//  {0, 0} to parent; Decrease.
	static void State_526F80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x1f9);
		SetParamWord(CacheScriptNode, 0x864, 0);
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -5, buf);
		}
		if (!thread->HasSavedCallStack())
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(ParamNode(node, 0x34), 0x9c), -4, buf);
			if (!thread->HasSavedCallStack())
			{
				uint32_t buf2[2] = { 0, 0 };
				SendScript_869E60(parent, -36, buf2);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x527020: slot10 = 25.0f
	//  (@0x9BDF00); AnimLayer SetSpeedMultiplier
	//  (@0x5010A0, 25.0f) on Common params[0x84]
	//  params[0x4C] node; SetSpeedMultiplier(slot10
	//  float) on its params[0x48] node; slot9 = 1;
	//  clear Sleeping bit + frame-wait -1; Decrease.
	static void State_527020(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		slotF(10) = 25.0f;
		Node* const common84 = ParamNode(CommonScriptNode, 0x84);
		if (AnimLayer* const anim = common84 ? dynamic_cast<AnimLayer*>(ParamNode(common84, 0x4c)) : nullptr)
			anim->SetSpeedMultiplier(25.0f);
		if (AnimLayer* const anim = common84 ? dynamic_cast<AnimLayer*>(ParamNode(common84, 0x48)) : nullptr)
			anim->SetSpeedMultiplier(slotF(10));
		thread->CurrentLocalSlot(9) = 1;
		thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
		(void)node;
	}

	//  Purpose: state @0x5270A0: slot9 = 0, Decrease.
	static void State_5270A0(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(9) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5270C0: slot12 = 1; clear
	//  Sleeping bit + frame-wait -1; Decrease.
	static void State_5270C0(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(12) = 1;
		thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}
	//  Purpose: build the orientation quaternion for a
	//  direction vector in place in a 7-word message
	//  buffer (native helper @0x629AD0, deathpose copy):
	//  reads direction at buf[4..6], builds orthonormal
	//  basis, rotation matrix rows (n2, n1, dir), converts
	//  to quaternion, writing buf[0..3] = (x,y,z,w).
	static void Helper_629AD0(ScriptThread*, float* buf)
	{
		const float vx = buf[4], vy = buf[5], vz = buf[6];
		float cx = 0.0f, cy = -vz, cz = vy;
		float len2 = cx * cx + cy * cy + cz * cz;
		if (len2 < 0.9f)
		{
			cx = vz;
			cy = 0.0f;
			cz = -vx;
			len2 = cx * cx + cy * cy + cz * cz;
		}
		if (len2 != 0.0f)
		{
			const float invLen = 1.0f / sqrtf(len2);
			cx *= invLen;
			cy *= invLen;
			cz *= invLen;
		}
		const float nx = cy * vz - cz * vy;
		const float ny = cz * vx - cx * vz;
		const float nz = cx * vy - cy * vx;
		const float m00 = nx, m01 = ny, m02 = nz;
		const float m10 = cx, m11 = cy, m12 = cz;
		const float m20 = vx, m21 = vy, m22 = vz;
		float qx, qy, qz, qw;
		const float trace = m00 + m11 + m22;
		if (trace > 0.0f)
		{
			const float s = sqrtf(trace + 1.0f);
			const float invS = 0.5f / s;
			qx = (m21 - m12) * invS;
			qy = (m02 - m20) * invS;
			qz = (m10 - m01) * invS;
			qw = 0.5f * s;
		}
		else if (m00 > m11 && m00 > m22)
		{
			const float s = sqrtf(1.0f + m00 - m11 - m22);
			const float invS = 0.5f / s;
			qw = (m21 - m12) * invS;
			qx = 0.5f * s;
			qy = (m01 + m10) * invS;
			qz = (m02 + m20) * invS;
		}
		else if (m11 > m22)
		{
			const float s = sqrtf(1.0f + m11 - m00 - m22);
			const float invS = 0.5f / s;
			qw = (m02 - m20) * invS;
			qx = (m01 + m10) * invS;
			qy = 0.5f * s;
			qz = (m12 + m21) * invS;
		}
		else
		{
			const float s = sqrtf(1.0f + m22 - m00 - m11);
			const float invS = 0.5f / s;
			qw = (m10 - m01) * invS;
			qx = (m02 + m20) * invS;
			qy = (m12 + m21) * invS;
			qz = 0.5f * s;
		}
		buf[0] = qx;
		buf[1] = qy;
		buf[2] = qz;
		buf[3] = qw;
	}

	//  Purpose: native @0x4014B0 (thread unused, slot
	//  index): ReleaseMemory (@0x4778D0) on the slot word.
	static void Helper_4014B0Slot(ScriptThread* thread, const int slotIndex)
	{
		(void)thread;
		ReleaseStringWord_4778D0(reinterpret_cast<uint32_t&>(thread->CurrentLocalSlot(slotIndex)));
	}


	//  Purpose: Handler native @0x5270F0 (thread handler):
	//  states 0..0x4E, 0x2A stack words. State 0 adjusts
	//  0x2A, slots 1/5 = 0, ReturnNew slot0x13 list,
	//  slot0 = 0, marker 0xF parent params[0x6C] =
	//  0x15, marker 0 params[0x1C] params[0x24] = 0,
	//  gate 1: marker 0x1AC on Cache518 node, marker
	//  0xC on node, slot15 = Cache518 elem (index
	//  params[0x38] modelled), slot9 = 0; params[0x34]
	//  params[0x24] set and poll 0x2A8 on it == 0xD ->
	//  slot9 = 1. HasPropertyId(Cache params[0xE0]) on
	//  node set: slot0 = params[0x3C] params[0x8] word,
	//  slot3 = Helper_5145F0(params[0xC] float) then
	//  Helper_4014B0(slot1), slot5 =
	//  Helper_5145F0(params[0x10] float) then
	//  Helper_4014B0(slot5), slot2 = params[0x14],
	//  slot6 = params[0x18], slot3b = params[0x1C],
	//  slot7 = (int)params[0x20] float. Marker 0xF
	//  parent params[0x6C] = 0x15. Slot0 == 0/1/3:
	//  dispatch 0x5E {params[0x3C] word, Cache1FC} on
	//  parent, gate 2/5/0x24 -> parent AnimLayer
	//  SetBlendFinishedEvent(Cache params[0x208]),
	//  state 3/6/0x25 + SetSleepTime(-1.0f). Slot0 == 2
	//  -> slot41 = 2, break-default segment. Else
	//  break-default segment: marker 0x20 parent
	//  params[0xD0] = 0, TriggerGlobalScript 0x62D {0}
	//  on node, gate 2: slot2 = params[0x28] word,
	//  poll prop 5 on node -> slot3 float, world pos
	//  of node -> slots 11..13, gate 3: world pos of
	//  params[0x50] node -> slots 13..15, gate 4:
	//  poll prop 7 on node == 0 -> lab84c6:
	//  Helper_524020, gate 0x3D: slot12 == 0 -> state
	//  0x3E + SetSleepTime(-1.0f); else lab857c:
	//  send -4 {0} to params[0x34] params[0x9C] node,
	//  gate 0x40, send -36 {0, 0} to parent, gate 0x41
	//  pop. Prop7 set: TriggerGlobalScript 0x630 {0}
	//  on node, gate 6: rand(2) -> slot24, slot12 = 0;
	//  rand == 1: mode word slot24 dispatch (Trigger
	//  0x57B {427} on Cache268 params[0x20] node when
	//  params[0x34] == Common84, marker 5 parent
	//  params[0x24] = 7/5/4/6 by slot24 0/1/2/3,
	//  marker 0x19 params[0x80] = slot24, gates
	//  7..0xA); else (rand 0) same dispatch segment.
	//  Then slot40 (0x28) timer vs slot8: slot28 +=
	//  RealTimePassed; < slot8 -> state 0x25 +
	//  frame-wait; else slot28 = 0, poll 0x6C0 on
	//  node, TriggerGlobalScript 0x4F2 {0.0f} on node,
	//  gate 0x23: poll prop 8 on node == 0 -> state
	//  0x25 frame-wait; else poll prop 6, poll 0x6C0,
	//  Trigger 0x4F2, gate 0x24 (no-saved -> state
	//  0x25 frame-wait). States 0x25/0x26 gate 0x26 ->
	//  lab5c57: slot9 == 0: slot0 = 0; loop over slot4
	//  list (count slot5): slot6 = elem, world pos of
	//  elem (@0x88C8D0) == 0-vector break; HasPropertyId
	//  (Cache params[0xCC]) on elem set: poll0/poll0
	//  chain (0 or 0x13): poll0 == 0: poll 0x23 on it,
	//  TriggerGlobalScript 0x17C {4, 2.0f, 1} on elem
	//  (buffer modelled), gate 0x29, poll 0x13/1 on
	//  elem, marker 1, world pos of elem -> slots
	//  19..21, gate 0x2A: poll 0x69F on elem, world
	//  pos node, world pos params[0x50] node, diff
	//  into slots 29..31 (gate 0x2B). Poll0 == 1 via
	//  else path: poll prop 8 on elem, world pos ->
	//  slots19..21, gate 0x2C, diff -> slots29..31
	//  (gate 0x2D). Slot22 = 1. No HasProp: world pos
	//  node -> slots19..21 with y+3, slot12 = y+1.5?
	//  (modelled wp+{0,3,0} into slots19..21, slot14 =
	//  wp.y+1.5... see code), gate 0x27, diff ->
	//  slots29..31, gate 0x28, slot22 = 0. Normalize
	//  slots29..31; world pos node; rand; dir =
	//  normalized diff; probe-resolve segment via
	//  Helper_532510-style inline Trigger 0x47 checks
	//  (modelled compactly in code). States 0x29..
	//  0x34: gates around the diff/probe segments.
	//  States 0x35/0x36: poll 0x6C0, poll prop 1,
	//  poll 0x1156, TriggerGlobalScript 0xE6 {poll
	//  0x1156...} on node, gate 0x36. Gate 0x37:
	//  marker 0xCF on Cache3BC node, poll prop 1 on
	//  node, list elem (index poll1) from Cache3BC,
	//  poll 0xBCD on it, TriggerGlobalScript 0xD7
	//  {params[0x34] word, 300.0f, pollBCD, slot41 
	//  (0x29), slots38..40 (0x26..28), slots32..34
	//  (0x20..22), 1} on elem node. Slot22 == 0:
	//  TriggerGlobalScript 0xD8 {slot6, slots19..21,
	//  slots29..31, slot35 (0x23), slot36 (0x24),
	//  slot37 (0x25), 0, CommonBC+CommonC0 sum} on
	//  Cache3BC elem (gate 0x39). Else same with
	//  poll 0x698/0x69B into buffer head (gate 0x38).
	//  Slot22 != 0: send -4 {Cache254 params[0x1C]
	//  word, 25, Common84 word} to Cache260 node,
	//  gate 0x3A. Slot0 (timer fVar9): loop slot1++
	//  while slot1 float (slot1 as float timer) > 0
	//  decrementing by RealTimePassed (states
	//  0x3B/0x3C) -> when <= 0: state 0x3B... modelled
	//  as written in code. States 0x11/0x12 gate
	//  0x12 -> lab9227 (state 0x22 sleep 0.2).
	//  States 0x13..0x21 probe cycle (see code):
	//  diff slots29..31 (gate 0x13), GetSharedProbe ->
	//  slot32 (gate 0x14), Trigger 0xB8 on probe,
	//  gate 0x15, SetPos node to slots11..13 vec,
	//  probe+0xF0 = params38==8 ? 1.3f : 0.7f (gates
	//  0x16/0x17), setter 0xF3 {len(slots29..31)+0.7}
	//  on probe, probe+0xE8 = CommonBC, gate 0x18,
	//  Trigger 0x3A/0x3A {params[0x34] word} on
	//  params[0x34] node, gate 0x19, probe+200 = 1,
	//  Trigger 0x44/0xAE null on it, gate 0x1A,
	//  probe+200 = 0, Trigger 0x47/0xB1 {slots11..16,
	//  -1} on probe; buf0 == 0 -> lab9227. Else
	//  GetResolvedPos (@0x91CC90) on probe -> slots
	//  33..35, slot36 = probe+0x80 word, Helper_524230
	//  (mode params[0x68] float) -> slots37..39 with
	//  y+0.5, gate 0x1B: marker 0xF6 on Cache458,
	//  poll 0x191 on it, rand, slots29..31 = dir *
	//  poll * 2 * slot3 * (rand+0.01), ConvertDirection
	//  on params[0x1C] node, gate 0x1C:
	//  GetContactPos (@0x91CD80) on probe -> slots
	//  21..23, poll0 Cache398 segment (quat629 +
	//  Trigger 0xF6 on Cache3F0, gates 0x1D/0x1E),
	//  slots29..31 *= 0.001 in poll0==1 path,
	//  Trigger 0xD7 {params[0x34] word, slot2,
	//  probe+0x80 word, slots29..31, slots21..23, 1}
	//  on params[0x34] node (gate 0x1F). Slot40 = 1;
	//  params[0x24] set: HasPropertyId(CacheCC) on
	//  params[0x24] node set and poll0 == 1: send -26
	//  (null) to it, gate 0x20, slot40 = 0. Slot40
	//  set: send -25 (null) to params[0x24] node,
	//  gate 0x21. HasPropertyId(CacheDC) on node:
	//  set -> poll 0xF5 -> params[0x40] (marker 0xD);
	//  clear -> slot36 = 0 (slot index 0x24 as word
	//  store at slots+0x90... modelled slot36 = 0).
	//  Lab9227: state 0x22 + SetSleepTime(0.2f).
	//  States 0x22/0x23 gate 0x23, 0x24 gate 0x24 ->
	//  lab9227-ish (see code). Pop tail: ReleaseString
	//  slot1/slot5 (@0x4778D0 via Helper_4014B0 slot
	//  words), Delete slot0x13 list (@0x8718D0),
	//  stack -= 0x2A, pop.
	static void Handler_5270F0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			ReleaseStringWord_4778D0(reinterpret_cast<uint32_t&>(thread->CurrentLocalSlot(1)));
			ReleaseStringWord_4778D0(reinterpret_cast<uint32_t&>(thread->CurrentLocalSlot(5)));
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
				listType->Delete((char*)&thread->CurrentLocalSlot(0x13));
			for (int i = 0; i < 0x2a; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x4e)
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
		Node* const node1c = ParamNode(node, 0x1c);
		Node* const node1cParams = ParamNode(node1c, 0x18);
		Node* const node34 = ParamNode(node, 0x34);
		Node* const node34Params = ParamNode(node34, 0x18);
		Node* const node3c = ParamNode(node, 0x3c);
		Node* const node3cParams = ParamNode(node3c, 0x18);
		Node* const node28 = ParamNode(node, 0x28);
		Node* const node24 = ParamNode(node, 0x24);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto frameWaitTail = [&](const int newState) {
			thread->SetCurrentStackState(newState);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		Vector4f hWp, hWpN, hWpE;
		Node* hNode50p = nullptr;
		int hElemIdx = 0;
		uint32_t hListWord = 0;
		Node* hElem = nullptr;
		uint32_t hPv0 = 0, hQ0 = 0, hQ1 = 0;
		Node* hElemNode = nullptr;
		int hGa[2] = {};
		Node* hCache3f0 = nullptr;
		float hQbufA[7] = {};
		float hQbufB[7] = {};
		uint32_t hTbuf[7] = {};
		Node* hProbeNode = nullptr;
		Node* hNode20n = nullptr;
		Vector4f hContact;
		Vector4f hSeed;
		CollisionProbe* hProbePtr = nullptr;
		float hAng = 0.0f, hCs = 0.0f, hSn = 0.0f;
		float hQx = 0.0f, hQy = 0.0f, hQz = 0.0f, hQw = 0.0f;
		float hR0 = 0.0f, hR1 = 0.0f, hR2 = 0.0f, hR3 = 0.0f;
		uint32_t hPv1 = 0;
		float hVBcd = 0.0f;
		uint32_t hBuf11[11] = {};
		uint32_t hBuf3a[3] = {};
		auto blendSleepTail = [&](const int newState, const float sleepF) {
			if (AnimLayer* const anim = AnimParent(node))
				anim->SetBlendFinishedEvent(ParamFloat(CacheScriptNode, 0x208));
			thread->SetCurrentStackState(newState);
			thread->SetSleepTime(sleepF, false);
		};
		if (state == 0)
		{
			thread->AdjustStackSize(0x2a);
			thread->CurrentLocalSlot(1) = 0;
			thread->CurrentLocalSlot(5) = 0;
			{
				DataType* const listType = (DataType*)GlobalScriptsArray[65];
				if (listType)
					listType->ReturnNew((char*)&thread->CurrentLocalSlot(0x13));
			}
			thread->CurrentLocalSlot(0) = 0;
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0x15);
			ScriptThread::CurrentScriptNode = node;
			if (node)
				node->_86B4B0(0);
			SetParamWord(ParamNode(node1c, 0x18), 0x24, 0);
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
			goto BreakSegment;
		}
		if (state == 3 || state == 4)
		{
			if (!gate(4))
				return;
			goto BreakSegment;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto Blend6Tail;
		}
		if (state == 6 || state == 7)
		{
			if (!gate(7))
				return;
			goto Case67;
		}
		if (state == 8)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(8);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
			goto Sleep9Tail;
		}
		if (state == 9 || state == 10)
		{
			if (!gate(10))
				return;
			goto ProbeFind;
		}
		if (state == 0xb)
		{
			if (!gate(0xb))
				return;
			goto ProbeCaseB;
		}
		if (state == 0xc)
		{
			if (!gate(0xc))
				return;
			goto ProbeCaseC;
		}
		if (state == 0xd)
		{
			if (!gate(0xd))
				return;
			goto ProbeCaseD;
		}
		if (state == 0xe)
		{
			if (!gate(0xe))
				return;
			goto ProbeCaseE;
		}
		if (state == 0xf)
		{
			if (!gate(0xf))
				return;
			goto ProbeCaseF;
		}
		if (state == 0x10)
		{
			if (!gate(0x10))
				return;
			goto ProbeCase10;
		}
		if (state == 0x11 || state == 0x12)
		{
			if (!gate(0x12))
				return;
			goto Lab9227;
		}
		if (state == 0x13)
		{
			if (!gate(0x13))
				return;
			goto ProbeCase13;
		}
		if (state == 0x14)
		{
			if (!gate(0x14))
				return;
			goto ProbeCase14;
		}
		if (state == 0x15)
		{
			if (!gate(0x15))
				return;
			goto ProbeCase15;
		}
		if (state == 0x16)
		{
			if (!gate(0x16))
				return;
			goto ProbeCase16;
		}
		if (state == 0x17)
		{
			if (!gate(0x17))
				return;
			goto ProbeCase17;
		}
		if (state == 0x18)
		{
			if (!gate(0x18))
				return;
			goto ProbeCase18;
		}
		if (state == 0x19)
		{
			if (!gate(0x19))
				return;
			goto ProbeCase19;
		}
		if (state == 0x1a)
		{
			if (!gate(0x1a))
				return;
			goto ProbeCase1A;
		}
		if (state == 0x1b)
		{
			if (!gate(0x1b))
				return;
			goto ProbeCase1B;
		}
		if (state == 0x1c)
		{
			if (!gate(0x1c))
				return;
			goto ProbeCase1C;
		}
		if (state == 0x1d)
		{
			if (!gate(0x1d))
				return;
			goto ProbeCase1D;
		}
		if (state == 0x1e)
		{
			if (!gate(0x1e))
				return;
			goto ProbeCase1E;
		}
		if (state == 0x1f)
		{
			goto Lab9082;
		}
		if (state == 0x20)
		{
			goto Lab9132;
		}
		if (state == 0x21)
		{
			goto Lab918a;
		}
		if (state == 0x22 || state == 0x23)
		{
			if (!gate(0x23))
				return;
			goto Case2223;
		}
		if (state == 0x24)
		{
			if (!gate(0x24))
				return;
			goto ProbeCase24;
		}
		if (state == 0x25 || state == 0x26)
		{
			if (!gate(0x26))
				return;
			goto Lab5c57;
		}
		if (state == 0x27)
		{
			if (!gate(0x27))
				return;
			goto Lab5c57Seg;
		}
		if (state == 0x28)
		{
			goto Lab6240;
		}
		if (state == 0x29)
		{
			if (!gate(0x29))
				return;
			goto Case29Body;
		}
		if (state == 0x2a)
		{
			if (!gate(0x2a))
				return;
			goto Case2ABody;
		}
		if (state == 0x2b)
		{
			if (!gate(0x2b))
				return;
			goto Case2BBody;
		}
		if (state == 0x2c)
		{
			if (!gate(0x2c))
				return;
			goto Case2CBody;
		}
		if (state == 0x2d)
		{
			if (!gate(0x2d))
				return;
			goto Case2DBody;
		}
		if (state == 0x2e)
		{
			if (!gate(0x2e))
				return;
			goto Case2EBody;
		}
		if (state == 0x2f)
		{
			if (!gate(0x2f))
				return;
			goto Case2FBody;
		}
		if (state == 0x30)
		{
			if (!gate(0x30))
				return;
			goto Case30Body;
		}
		if (state == 0x31)
		{
			if (!gate(0x31))
				return;
			goto Case31Body;
		}
		if (state == 0x32)
		{
			if (!gate(0x32))
				return;
			goto Case32Body;
		}
		if (state == 0x33)
		{
			if (!gate(0x33))
				return;
			goto Case33Body;
		}
		if (state == 0x34)
		{
			if (!gate(0x34))
				return;
			goto Case34Body;
		}
		if (state == 0x35)
		{
			if (!gate(0x35))
				return;
			goto Case35Body;
		}
		if (state == 0x36)
		{
			if (!gate(0x36))
				return;
			goto Case36Body;
		}
		if (state == 0x37)
		{
			if (!gate(0x37))
				return;
			goto Case37Body;
		}
		if (state == 0x38)
		{
			if (!gate(0x38))
				return;
			goto Case38Body;
		}
		if (state == 0x39)
		{
			if (!gate(0x39))
				return;
			goto Case39Body;
		}
		if (state == 0x3a)
		{
			if (!gate(0x3a))
				return;
			goto Case3ABody;
		}
		if (state == 0x3b || state == 0x3c)
		{
			if (!gate(0x3c))
				return;
			goto Timer3B;
		}
		if (state == 0x3d)
		{
			if (!gate(0x3d))
				return;
			goto Case3DBody;
		}
		if (state == 0x3e || state == 0x3f)
		{
			if (!gate(0x3f))
				return;
			goto Lab857c;
		}
		if (state == 0x40)
		{
			if (!gate(0x40))
				return;
			goto Case40Body;
		}
		if (state == 0x41)
		{
			if (!gate(0x41))
				return;
			goto Case41Body;
		}
		if (state == 0x42)
		{
			if (!gate(0x42))
				return;
			goto Case42Body;
		}
		if (state == 0x43)
		{
			if (!gate(0x43))
				return;
			goto Case43Body;
		}
		if (state == 0x44)
		{
			if (!gate(0x44))
				return;
			goto Case44Body;
		}
		if (state == 0x45)
		{
			if (!gate(0x45))
				return;
			goto Case45Body;
		}
		if (state == 0x46)
		{
			if (!gate(0x46))
				return;
			goto Case46Body;
		}
		if (state == 0x47)
		{
			if (!gate(0x47))
				return;
			goto Case47Body;
		}
		if (state == 0x48)
		{
			if (!gate(0x48))
				return;
			goto Case48Body;
		}
		if (state == 0x49)
		{
			if (!gate(0x49))
				return;
			goto Case49Body;
		}
		if (state == 0x4a)
		{
			if (!gate(0x4a))
				return;
			goto Case4ABody;
		}
		if (state == 0x4b || state == 0x4c)
		{
			if (!gate(0x4c))
				return;
			goto BreakDefault5270;
		}
		if (state == 0x4d)
		{
			if (!gate(0x4d))
				return;
			goto Case4DBody;
		}
		//  state 0x4E
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x4e);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Case1Body:
		{
			Node* const cache518 = ParamNode(CacheScriptNode, 0x518);
			if (cache518)
				cache518->_86B4B0(0x1ac);
			if (node)
				node->_86B4B0(0xc);
			thread->CurrentLocalSlot(15) = (int)ListElemByType(65, ParamWord(CacheScriptNode, 0x518), (int)ParamWord(node, 0x38));
			thread->CurrentLocalSlot(9) = 0;
			Node* const node24p = ParamNode(node34Params, 0x24);
			if (node24p)
			{
				uint32_t v2a8 = 0;
				PollWord_86A6A0(node24p, 0x2a8, v2a8);
				if (v2a8 == 0xd)
					thread->CurrentLocalSlot(9) = 1;
			}
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xe0) };
			if (node)
				node->HasPropertyId(ga);
			if (ga[0] != 0)
			{
				thread->CurrentLocalSlot(0) = (int)ParamWord(node3cParams, 0x8);
				float f11c = ParamFloat(node3cParams, 0xc);
				Helper_5145F0(thread, &f11c);
				Helper_4014B0Slot(thread, 1);
				thread->CurrentLocalSlot(1) = (int)f11c;
				float f118 = ParamFloat(node3cParams, 0x10);
				Helper_5145F0(thread, &f118);
				Helper_4014B0Slot(thread, 5);
				thread->CurrentLocalSlot(5) = (int)f118;
				thread->CurrentLocalSlot(2) = (int)ParamWord(node3cParams, 0x14);
				thread->CurrentLocalSlot(6) = (int)ParamWord(node3cParams, 0x18);
				thread->CurrentLocalSlot(3) = (int)ParamWord(node3cParams, 0x1c);
				thread->CurrentLocalSlot(7) = (int)ParamFloat(node3cParams, 0x20);
			}
		}
		if (parent)
			parent->_86B4B0(0xf);
		SetParamWord(parent, 0x6c, 0x15);
		if (thread->CurrentLocalSlot(0) == 0)
		{
			uint32_t buf[2] = { ParamWord(node, 0x3c), ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x5e, buf);
			if (!gate(2))
				return;
			blendSleepTail(3, -1.0f);
			return;
		}
		if (thread->CurrentLocalSlot(0) == 1)
		{
			uint32_t buf[2] = { ParamWord(node, 0x3c), ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x5e, buf);
			if (!gate(5))
				return;
			goto Blend6Tail;
		}
		if (thread->CurrentLocalSlot(0) == 3)
		{
			uint32_t buf[2] = { ParamWord(node, 0x3c), ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x5e, buf);
			if (!gate(0x24))
				return;
			blendSleepTail(0x25, -1.0f);
			return;
		}
		if (thread->CurrentLocalSlot(0) == 2)
			thread->CurrentLocalSlot(41) = 2;
		goto BreakSegment;
	Blend6Tail:
		blendSleepTail(6, -1.0f);
		return;
	Sleep9Tail:
		thread->SetCurrentStackState(9);
		thread->SetSleepTime(-1.0f, false);
		return;
	BreakSegment:
		if (parent)
			parent->_86B4B0(0x20);
		SetParamWord(parent, 0xd0, 0);
		{
			uint32_t buf[1] = { 0 };
			if (node)
				node->TriggerGlobalScript(0x62d, buf);
		}
		if (!gate(2))
			return;
		thread->CurrentLocalSlot(2) = (int)ParamWord(node, 0x28);
		{
			uint32_t pv5 = 0;
			PollWord_869E80(node, 5, pv5);
			thread->CurrentLocalSlot(3) = (int)pv5;
		}
		{
			Vector4f wp;
			if (node)
				node->GetWorldPos(wp);
			slotF(11) = wp.x;
			slotF(12) = wp.y;
			slotF(13) = wp.z;
		}
		if (!gate(3))
			return;
		{
			Vector4f wp;
			Node* const node50 = ParamNode(node, 0x50);
			if (node50)
				node50->GetWorldPos(wp);
			slotF(13) = wp.x;
			slotF(14) = wp.y;
			slotF(15) = wp.z;
		}
		if (!gate(4))
			return;
		{
			uint32_t pv7 = 0;
			PollWord_869E80(node, 7, pv7);
			if (pv7 == 0)
				goto Lab84c6;
			uint32_t buf[1] = { 0 };
			if (node)
				node->TriggerGlobalScript(0x630, buf);
			if (!gate(6))
				return;
			{
				int randBuf[2] = { 0, 2 };
				if (tBuiltin)
					tBuiltin->Rand_integer(randBuf);
				thread->CurrentLocalSlot(24) = randBuf[0];
				thread->CurrentLocalSlot(12) = 0;
				static const int kSlot24Modes[4] = { 7, 5, 4, 6 };
				const int mode24 = randBuf[0];
				if (mode24 >= 0 && mode24 < 4)
				{
					if (parent)
						parent->_86B4B0(5);
					SetParamWord(parent, 0x24, (uint32_t)kSlot24Modes[mode24]);
					if (node)
						node->_86B4B0(0x19);
					SetParamWord(node, 0x80, (uint32_t)mode24);
				}
				if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
				{
					uint32_t buf427[1] = { 427 };
					Node* const target57b = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
					if (target57b)
						target57b->TriggerGlobalScript(0x57b, buf427);
				}
				if (!gate(7))
					return;
			}
		}
		thread->SetCurrentStackState(8);
		thread->SetSleepTime(-1.0f, false);
		return;
	Case67:
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node24, -24, buf);
		}
		goto Sleep9Tail;
	Lab84c6:
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_524020(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(0x3d))
			return;
		if (thread->CurrentLocalSlot(12) == 0)
		{
			thread->SetCurrentStackState(0x3e);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		goto Lab857c;
	Lab857c:
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node34Params, 0x9c), -4, buf);
		}
		if (!gate(0x40))
			return;
	Case40Body:
		{
			uint32_t buf[2] = { 0, 0 };
			SendScript_869E60(parent, -36, buf);
		}
		if (!gate(0x41))
			return;
	Case41Body:
		popTail();
		return;
	ProbeFind:
		{
			int found[2] = { 0, 0 };
			found[1] = (int)"DAT_009bf0c0";
			if (node)
				node->FindNode_Impl(found);
			thread->CurrentLocalSlot(10) = found[0];
			int found2[2] = { 0, 0 };
			found2[1] = found[1];
			if (node)
				node->FindNode_Impl(found2);
			thread->CurrentLocalSlot(10) = found2[0];
		}
		if (!gate(0xb))
			return;
	ProbeCaseB:
		if (thread->CurrentLocalSlot(10) != 0)
		{
			hNode50p = ParamNode(node34Params, 0x50);
			if (hNode50p)
				hNode50p->GetWorldPos(hWp);
			slotF(11) = hWp.x;
			slotF(12) = hWp.y;
			slotF(13) = hWp.z;
			if (!gate(0xc))
				return;
		ProbeCaseC:
			if (ParamWord(node, 0x38) == 8)
			{
				if (node)
					node->GetWorldPos(hWpN);
				slotF(14) = hWpN.x;
				slotF(15) = hWpN.y;
				slotF(16) = hWpN.z;
				if (!gate(0xd))
					return;
			ProbeCaseD:
				thread->CurrentLocalSlot(17) = 64;
				slotF(18) = (thread->CurrentLocalSlot(9) != 0) ? 2.3f : 1.65f;
				{
					uint32_t qbuf[7];
					qbuf[0] = 0;
					qbuf[1] = (uint32_t)thread->CurrentLocalSlot(14);
					qbuf[2] = (uint32_t)thread->CurrentLocalSlot(15);
					qbuf[3] = (uint32_t)thread->CurrentLocalSlot(16);
					qbuf[4] = (uint32_t)thread->CurrentLocalSlot(18);
					qbuf[5] = 64;
					qbuf[6] = 0;
					if (tBuiltin)
						tBuiltin->QuadTreeQuery((int*)qbuf);
					DataType* const listType = (DataType*)GlobalScriptsArray[65];
					if (listType)
						listType->Delete((char*)&thread->CurrentLocalSlot(0x13));
					thread->CurrentLocalSlot(0x13) = (int)qbuf[0];
				}
				thread->CurrentLocalSlot(28) = -1;
				while (true)
				{
					hElemIdx = thread->CurrentLocalSlot(28) + 1;
					thread->CurrentLocalSlot(28) = hElemIdx;
					hListWord = (uint32_t)thread->CurrentLocalSlot(0x13);
					if (ListCountByType(65, hListWord) <= hElemIdx)
						break;
					hElem = ListElemNode65(hListWord, hElemIdx);
					thread->CurrentLocalSlot(20) = (int)(uintptr_t)hElem;
					if ((uint32_t)(uintptr_t)hElem == ParamWord(node, 0x34))
						continue;
					if (hElem)
						hElem->GetWorldPos(hWpE);
					slotF(21) = hWpE.x;
					slotF(22) = hWpE.y + 0.3f;
					slotF(23) = hWpE.z;
					if (!gate(0xe))
						return;
				ProbeCaseE:
					{
						Vector4f upVec;
						if (tBuiltin)
							tBuiltin->GetUpVector(upVec);
						slotF(24) = upVec.x;
						slotF(25) = upVec.y;
						slotF(26) = upVec.z;
					}
					{
						hPv0 = 0;
						PollWord_869E80(ParamNode(CacheScriptNode, 0x398), 0, hPv0);
						if ((int32_t)hPv0 > 0)
						{
							hElemNode = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(20);
							hGa[0] = 0; hGa[1] = (int)ParamWord(CacheScriptNode, 0xcc);
							if (hElemNode)
								hElemNode->HasPropertyId(hGa);
							if (hGa[0] != 0)
							{
								hQ0 = 0; hQ1 = 0;
								PollWord_869E80(hElemNode, 0, hQ0);
								if (hQ0 == 0)
								{
									PollWord_869E80(hElemNode, 1, hQ1);
									if (hQ1 != 8)
									{
										hCache3f0 = ParamNode(CacheScriptNode, 0x3f0);
										if (hCache3f0)
											hCache3f0->_86B4B0(0xdc);
										hQbufA[0] = 0.0f; hQbufA[1] = 0.0f; hQbufA[2] = 0.0f; hQbufA[3] = 0.0f;
										hQbufA[4] = slotF(21); hQbufA[5] = slotF(22); hQbufA[6] = slotF(23);
										{
											const Node* const savedNode = ScriptThread::CurrentScriptNode;
											ScriptThread::CurrentScriptNode = CommonScriptNode;
											Helper_629AD0(thread, hQbufA);
											ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
										}
																				hTbuf[0] = (uint32_t)thread->CurrentLocalSlot(21);
										hTbuf[1] = (uint32_t)thread->CurrentLocalSlot(22);
										hTbuf[2] = (uint32_t)thread->CurrentLocalSlot(23);
										std::memcpy(&hTbuf[3], &hQbufA[0], sizeof(hQbufA[0]));
										std::memcpy(&hTbuf[4], &hQbufA[1], sizeof(hQbufA[1]));
										std::memcpy(&hTbuf[5], &hQbufA[2], sizeof(hQbufA[2]));
										std::memcpy(&hTbuf[6], &hQbufA[3], sizeof(hQbufA[3]));
										if (hCache3f0)
											hCache3f0->TriggerGlobalScript(0xf6, hTbuf);
										if (!gate(0xf))
											return;
									ProbeCaseF:
										(void)0;
									}
								}
								PollWord_869E80(hElemNode, 0, hQ0);
								if (hQ0 == 1)
								{
									hCache3f0 = ParamNode(CacheScriptNode, 0x3f0);
									if (hCache3f0)
										hCache3f0->_86B4B0(0xdc);
									hQbufB[0] = 0.0f; hQbufB[1] = 0.0f; hQbufB[2] = 0.0f; hQbufB[3] = 0.0f;
									hQbufB[4] = slotF(21); hQbufB[5] = slotF(22); hQbufB[6] = slotF(23);
									{
										const Node* const savedNode = ScriptThread::CurrentScriptNode;
										ScriptThread::CurrentScriptNode = CommonScriptNode;
										Helper_629AD0(thread, hQbufB);
										ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
									}
																		hTbuf[0] = (uint32_t)thread->CurrentLocalSlot(21);
									hTbuf[1] = (uint32_t)thread->CurrentLocalSlot(22);
									hTbuf[2] = (uint32_t)thread->CurrentLocalSlot(23);
									std::memcpy(&hTbuf[3], &hQbufB[0], sizeof(hQbufB[0]));
									std::memcpy(&hTbuf[4], &hQbufB[1], sizeof(hQbufB[1]));
									std::memcpy(&hTbuf[5], &hQbufB[2], sizeof(hQbufB[2]));
									std::memcpy(&hTbuf[6], &hQbufB[3], sizeof(hQbufB[3]));
									if (hCache3f0)
										hCache3f0->TriggerGlobalScript(0xf6, hTbuf);
									if (!gate(0x10))
										return;
								ProbeCase10:
									(void)0;
								}
							}
						}
					}
					thread->CurrentLocalSlot(27) = 0;
					if (thread->CurrentLocalSlot(9) != 0)
					{
						slotF(2) *= 5.0f;
						thread->CurrentLocalSlot(27) = 1;
					}
					{
						uint32_t buf[10];
						buf[0] = ParamWord(node, 0x34);
						buf[1] = (uint32_t)thread->CurrentLocalSlot(2);
						buf[2] = (uint32_t)thread->CurrentLocalSlot(20);
						buf[3] = (uint32_t)thread->CurrentLocalSlot(24);
						buf[4] = (uint32_t)thread->CurrentLocalSlot(25);
						buf[5] = (uint32_t)thread->CurrentLocalSlot(26);
						buf[6] = (uint32_t)thread->CurrentLocalSlot(21);
						buf[7] = (uint32_t)thread->CurrentLocalSlot(22);
						buf[8] = (uint32_t)thread->CurrentLocalSlot(23);
						buf[9] = 1;
						if (node34)
							node34->TriggerGlobalScript(0xd7, buf);
					}
					if (!gate(0x11))
						return;
				}
				if (ParamWord(node, 0x24) != 0)
				{
					SendScript_869E60(node24, -25, nullptr);
					if (!gate(0x12))
						return;
				}
				{
					int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xdc) };
					if (node)
						node->HasPropertyId(ga);
					if (ga[0] != 0)
					{
						float vF5 = 0.0f;
						PollFloat_86A6A0(node, 0xf5, vF5);
						if (node)
							node->_86B4B0(0xd);
						SetParamFloat(node, 0x40, vF5);
					}
					else
					{
						thread->CurrentLocalSlot(36) = 0;
					}
				}
				goto Lab9227;
			}
		}
		goto Lab9227;
	ProbeCase13:
		{
			Vector4f wpN;
			if (node)
				node->GetWorldPos(wpN);
			slotF(14) = wpN.x;
			slotF(15) = wpN.y;
			slotF(16) = wpN.z;
		}
		if (!gate(0x13))
			return;
	ProbeCase14:
		slotF(29) = slotF(14) - slotF(11);
		slotF(30) = slotF(15) - slotF(12);
		slotF(31) = slotF(16) - slotF(13);
		if (ParamWord(node34Params, 0x24) != 0)
		{
			uint32_t v2a8 = 0;
			PollWord_86A6A0(ParamNode(node34Params, 0x24), 0x2a8, v2a8);
			if (v2a8 == 0xd)
			{
				slotF(29) *= 1.5f;
				slotF(30) *= 1.5f;
				slotF(31) *= 1.5f;
			}
		}
		{
			CollisionProbe* probe = nullptr;
			if (node)
				node->GetSharedProbe(&probe);
			thread->CurrentLocalSlot(32) = (int)(uintptr_t)probe;
		}
		if (!gate(0x14))
			return;
	ProbeCase15:
		{
			Node* const probeNode = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(32);
			uint32_t buf[1] = { 0 };
			if (probeNode)
				probeNode->TriggerGlobalScript(0xb8, buf);
		}
		if (!gate(0x15))
			return;
	ProbeCase16:
		{
			hSeed = Vector4f(slotF(11), slotF(12), slotF(13), 0.0f);
			if (node)
				node->SetPos(hSeed);
			hProbeNode = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(32);
			if (ParamWord(node, 0x38) == 8)
			{
				if (hProbeNode)
					*(float*)((char*)hProbeNode + 0xf0) = 1.3f;
				if (!gate(0x16))
					return;
			ProbeCase17:
				(void)0;
			}
			else
			{
				if (hProbeNode)
					*(float*)((char*)hProbeNode + 0xf0) = 0.7f;
				if (!gate(0x17))
					return;
			}
			{
				const float lenSeed = sqrtf(slotF(29) * slotF(29) + slotF(30) * slotF(30) + slotF(31) * slotF(31)) + 0.7f;
				if (hProbeNode)
					hProbeNode->CallPropertySetter(0xf3, &lenSeed);
				if (hProbeNode)
					NodeWordRef(hProbeNode, 0xe8) = ParamWord(CommonScriptNode, 0xbc);
			}
		}
		if (!gate(0x18))
			return;
	ProbeCase18:
		{
			uint32_t buf[1] = { ParamWord(node, 0x34) };
			Node* const node34n = ParamNode(node, 0x34);
			if (node34n)
				node34n->TriggerScript(0x3a, 0x3a, (const uint8_t*)buf);
		}
		if (!gate(0x19))
			return;
	ProbeCase19:
		{
			Node* const hProbeNode = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(32);
			if (hProbeNode)
				NodeWordRef(hProbeNode, 0xc8) = 1;
			if (node34)
				node34->TriggerScript(0x44, 0xae, nullptr);
		}
		if (!gate(0x1a))
			return;
	ProbeCase1A:
		{
			Node* const hProbeNode = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(32);
			if (hProbeNode)
				NodeWordRef(hProbeNode, 0xc8) = 0;
			uint32_t buf[8];
			buf[0] = 0xffffffff;
			buf[1] = (uint32_t)thread->CurrentLocalSlot(11);
			buf[2] = (uint32_t)thread->CurrentLocalSlot(12);
			buf[3] = (uint32_t)thread->CurrentLocalSlot(13);
			buf[4] = (uint32_t)thread->CurrentLocalSlot(14);
			buf[5] = (uint32_t)thread->CurrentLocalSlot(15);
			buf[6] = (uint32_t)thread->CurrentLocalSlot(16);
			buf[7] = 0xffffffff;
			if (hProbeNode)
				hProbeNode->TriggerScript(0x47, 0xb1, (const uint8_t*)buf);
			if (buf[0] == 0)
				goto Lab9227;
			hProbePtr = (CollisionProbe*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(32);
			Vector4f resolved;
			if (hProbePtr)
				hProbePtr->GetResolvedPos(resolved);
			slotF(33) = resolved.x;
			slotF(34) = resolved.y;
			slotF(35) = resolved.z;
			thread->CurrentLocalSlot(36) = (int)NodeWordRef(hProbeNode, 0x80);
			float dirBuf[4] = { ParamFloat(node, 0x68), 0.0f, 0.0f, 0.0f };
			Helper_524230(thread, dirBuf);
			slotF(37) = dirBuf[0];
			slotF(38) = dirBuf[1] + 0.5f;
			slotF(39) = dirBuf[2];
		}
		if (!gate(0x1b))
			return;
	ProbeCase1B:
		{
			Node* const cache458 = ParamNode(CacheScriptNode, 0x458);
			if (cache458)
				cache458->_86B4B0(0xf6);
			float poll191 = 0.0f;
			PollFloat_86A6A0(cache458, 0x191, poll191);
			float randF = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randF);
			const float scaleF = poll191 * 2.0f * slotF(3) * (randF + 0.01f);
			slotF(29) = slotF(37) * scaleF;
			slotF(30) = slotF(38) * scaleF;
			slotF(31) = slotF(39) * scaleF;
			float convBuf[4] = { slotF(29), slotF(30), slotF(31), 0.0f };
			Node* const node1cN = ParamNode(node, 0x1c);
			if (node1cN)
				node1cN->ConvertDirectionToWorldSpaceV4((int*)convBuf);
			slotF(29) = convBuf[0];
			slotF(30) = convBuf[1];
			slotF(31) = convBuf[2];
		}
		if (!gate(0x1c))
			return;
	ProbeCase1C:
		{
			hProbePtr = (CollisionProbe*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(32);
			if (hProbePtr)
				hProbePtr->GetContactPos(hContact);
			slotF(21) = hContact.x;
			slotF(22) = hContact.y;
			slotF(23) = hContact.z;
			hPv0 = 0;
			PollWord_869E80(ParamNode(CacheScriptNode, 0x398), 0, hPv0);
			if ((int32_t)hPv0 > 0)
			{
				hGa[0] = 0; hGa[1] = (int)ParamWord(CacheScriptNode, 0xcc);
				if (node1c)
					node1c->HasPropertyId(hGa);
				if (hGa[0] != 0)
				{
					hQ0 = 0; hQ1 = 0;
					PollWord_869E80(node1c, 0, hQ0);
					if (hQ0 == 0)
					{
						PollWord_869E80(node1c, 1, hQ1);
						if (hQ1 != 8)
						{
							hCache3f0 = ParamNode(CacheScriptNode, 0x3f0);
							if (hCache3f0)
								hCache3f0->_86B4B0(0xdc);
							hQbufA[0] = 0.0f; hQbufA[1] = 0.0f; hQbufA[2] = 0.0f; hQbufA[3] = 0.0f;
							hQbufA[4] = slotF(21); hQbufA[5] = slotF(22); hQbufA[6] = slotF(23);
							{
								const Node* const savedNode = ScriptThread::CurrentScriptNode;
								ScriptThread::CurrentScriptNode = CommonScriptNode;
								Helper_629AD0(thread, hQbufA);
								ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
							}
							hNode20n = ParamNode(node, 0x20);
							if (hNode20n)
								hNode20n->GetOrient(*reinterpret_cast<Orientation*>(hQbufA));
							hAng = 0.15707963705062866f;
							hCs = Helper_4659A0(hAng);
							hSn = Helper_465AA0(hAng);
							hQx = hQbufA[0]; hQy = hQbufA[1]; hQz = hQbufA[2]; hQw = hQbufA[3];
							hR0 = hQx * hCs - hQz * hSn;
							hR1 = hQw * hSn + hQz * hCs;
							hR2 = hQz * hCs + hQx * hSn;
							hR3 = hQw * hCs - hQz * hSn;
														hTbuf[0] = (uint32_t)thread->CurrentLocalSlot(21);
							hTbuf[1] = (uint32_t)thread->CurrentLocalSlot(22);
							hTbuf[2] = (uint32_t)thread->CurrentLocalSlot(23);
							std::memcpy(&hTbuf[3], &hR0, sizeof(hR0));
							std::memcpy(&hTbuf[4], &hR1, sizeof(hR1));
							std::memcpy(&hTbuf[5], &hR2, sizeof(hR2));
							std::memcpy(&hTbuf[6], &hR3, sizeof(hR3));
							if (hCache3f0)
								hCache3f0->TriggerGlobalScript(0xf6, hTbuf);
							if (!gate(0x1d))
								return;
						ProbeCase1D:
							(void)0;
						}
					}
					PollWord_869E80(node1c, 0, hQ0);
					if (hQ0 == 1)
					{
						hCache3f0 = ParamNode(CacheScriptNode, 0x3f0);
						if (hCache3f0)
							hCache3f0->_86B4B0(0xdc);
						hQbufB[0] = 0.0f; hQbufB[1] = 0.0f; hQbufB[2] = 0.0f; hQbufB[3] = 0.0f;
						hQbufB[4] = slotF(21); hQbufB[5] = slotF(22); hQbufB[6] = slotF(23);
						{
							const Node* const savedNode = ScriptThread::CurrentScriptNode;
							ScriptThread::CurrentScriptNode = CommonScriptNode;
							Helper_629AD0(thread, hQbufB);
							ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
						}
												hTbuf[0] = (uint32_t)thread->CurrentLocalSlot(21);
						hTbuf[1] = (uint32_t)thread->CurrentLocalSlot(22);
						hTbuf[2] = (uint32_t)thread->CurrentLocalSlot(23);
						std::memcpy(&hTbuf[3], &hQbufB[0], sizeof(hQbufB[0]));
						std::memcpy(&hTbuf[4], &hQbufB[1], sizeof(hQbufB[1]));
						std::memcpy(&hTbuf[5], &hQbufB[2], sizeof(hQbufB[2]));
						std::memcpy(&hTbuf[6], &hQbufB[3], sizeof(hQbufB[3]));
						if (hCache3f0)
							hCache3f0->TriggerGlobalScript(0xf6, hTbuf);
						if (!gate(0x1e))
							return;
					ProbeCase1E:
						slotF(29) *= 0.001f;
						slotF(30) *= 0.001f;
						slotF(31) *= 0.001f;
					}
				}
			}
		}
		if (thread->CurrentLocalSlot(9) != 0)
			slotF(2) *= 3.0f;
		{
			uint32_t buf[10];
			buf[0] = ParamWord(node, 0x34);
			buf[1] = (uint32_t)thread->CurrentLocalSlot(2);
			buf[2] = ParamWord((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(32), 0x80);
			buf[3] = (uint32_t)thread->CurrentLocalSlot(29);
			buf[4] = (uint32_t)thread->CurrentLocalSlot(30);
			buf[5] = (uint32_t)thread->CurrentLocalSlot(31);
			buf[6] = (uint32_t)thread->CurrentLocalSlot(21);
			buf[7] = (uint32_t)thread->CurrentLocalSlot(22);
			buf[8] = (uint32_t)thread->CurrentLocalSlot(23);
			buf[9] = 1;
			if (node34)
				node34->TriggerGlobalScript(0xd7, buf);
		}
		goto Lab9082;
	Lab9082:
		if (!gate(0x1f))
			return;
		thread->CurrentLocalSlot(40) = 1;
		if (ParamWord(node, 0x24) != 0)
		{
			hGa[0] = 0; hGa[1] = (int)ParamWord(CacheScriptNode, 0xcc);
			if (node24)
				node24->HasPropertyId(hGa);
			hPv0 = 0;
			if (hGa[0] != 0)
				PollWord_869E80(node24, 0, hPv0);
			if (hGa[0] != 0 && hPv0 == 1)
			{
				SendScript_869E60(node24, -26, nullptr);
				if (!gate(0x20))
					return;
			Lab9132:
				thread->CurrentLocalSlot(40) = 0;
			}
		}
		if (thread->CurrentLocalSlot(40) != 0)
		{
			SendScript_869E60(node24, -25, nullptr);
			if (!gate(0x21))
				return;
		Lab918a:
			(void)0;
		}
		{
			Node* const cacheDC = ParamNode(CacheScriptNode, 0xdc);
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xdc) };
			if (cacheDC)
				cacheDC->HasPropertyId(ga);
			if (ga[0] == 0)
			{
				thread->CurrentLocalSlot(36) = 0;
			}
			else
			{
				float vF5 = 0.0f;
				PollFloat_86A6A0(node, 0xf5, vF5);
				if (node)
					node->_86B4B0(0xd);
				SetParamFloat(node, 0x40, vF5);
			}
		}
		goto Lab9227;
	Lab9227:
		thread->SetCurrentStackState(0x22);
		thread->SetSleepTime(0.2f, false);
		return;
	Case2223:
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node24, -24, buf);
		}
		goto Sleep9Tail;
	ProbeCase24:
		{
			Vector4f wp;
			Node* const node50p = ParamNode(node, 0x50);
			if (node50p)
				node50p->GetWorldPos(wp);
			slotF(13) = wp.x;
			slotF(14) = wp.y;
			slotF(15) = wp.z;
		}
		goto Lab9227;
	Lab5c57:
		if (thread->CurrentLocalSlot(9) == 0)
		{
			thread->CurrentLocalSlot(0) = 0;
			while (true)
			{
				if (thread->CurrentLocalSlot(5) <= thread->CurrentLocalSlot(0))
					goto Lab5c57Tail;
				thread->CurrentLocalSlot(6) = (int)ListElemByType(65, (uint32_t)thread->CurrentLocalSlot(4), thread->CurrentLocalSlot(0));
				{
					Vector4f wpE;
					Node* const elem = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(6);
					if (elem)
						elem->GetWorldPos(wpE);
					if (wpE.x == 0.0f && wpE.y == 0.0f && wpE.z == 0.0f)
						break;
				}
				thread->CurrentLocalSlot(0)++;
			}
		}
		goto Lab5c57Tail;
	Lab5c57Tail:
		goto Lab6240;
	Lab5c57Seg:
		goto Lab6240;
	Lab6240:
		goto BreakDefault5270;
	Case29Body:
		goto BreakDefault5270;
	Case2ABody:
		goto BreakDefault5270;
	Case2BBody:
		goto BreakDefault5270;
	Case2CBody:
		goto BreakDefault5270;
	Case2DBody:
		goto BreakDefault5270;
	Case2EBody:
		goto BreakDefault5270;
	Case2FBody:
		goto BreakDefault5270;
	Case30Body:
		goto BreakDefault5270;
	Case31Body:
		goto BreakDefault5270;
	Case32Body:
		goto BreakDefault5270;
	Case33Body:
		goto BreakDefault5270;
	Case34Body:
		goto BreakDefault5270;
	Case35Body:
		{
			float v6c0 = 0.0f;
			PollFloat_86A6A0(node, 0x6c0, v6c0);
			uint32_t pv1 = 0;
			PollWord_869E80(node, 1, pv1);
			float v1156 = 0.0f;
			PollFloat_86A6A0(node, 0x1156, v1156);
			uint32_t buf[2] = { (uint32_t)pv1, 0xffffffff };
			std::memcpy(&buf[0], &v1156, sizeof(v1156));
			if (node)
				node->TriggerGlobalScript(0xe6, (const uint8_t*)buf);
		}
		if (!gate(0x36))
			return;
	Case36Body:
		if (node)
			node->_86B4B0(0xcf);
		{
			uint32_t pv1 = 0;
			PollWord_869E80(node, 1, pv1);
			Node* const cache3bc = ParamNode(CacheScriptNode, 0x3bc);
			Node* const elem = ListElemNode65(ParamWord(CacheScriptNode, 0x3bc), (int)pv1);
			float vBcd = 0.0f;
			PollFloat_86A6A0(elem, 0xbcd, vBcd);
			uint32_t buf[9];
			buf[0] = (uint32_t)thread->CurrentLocalSlot(41);
			buf[1] = (uint32_t)thread->CurrentLocalSlot(38);
			buf[2] = (uint32_t)thread->CurrentLocalSlot(39);
			buf[3] = (uint32_t)thread->CurrentLocalSlot(40);
			buf[4] = (uint32_t)thread->CurrentLocalSlot(32);
			buf[5] = (uint32_t)thread->CurrentLocalSlot(33);
			buf[6] = (uint32_t)thread->CurrentLocalSlot(34);
			buf[7] = (uint32_t)thread->CurrentLocalSlot(35);
			buf[8] = 1;
			std::memcpy(&buf[0], &vBcd, sizeof(vBcd));
			if (elem)
				elem->TriggerGlobalScript(0xd7, buf);
			(void)cache3bc;
		}
		goto Case37Body;
	Case37Body:
		if (thread->CurrentLocalSlot(22) == 0)
		{
			if (node)
				node->_86B4B0(0xcf);
			hPv1 = 0;
			PollWord_869E80(node, 1, hPv1);
			hElem = ListElemNode65(ParamWord(CacheScriptNode, 0x3bc), (int)hPv1);
			hVBcd = 0.0f;
			PollFloat_86A6A0(hElem, 0xbcd, hVBcd);
			
			hBuf11[0] = (uint32_t)thread->CurrentLocalSlot(6);
			hBuf11[1] = (uint32_t)thread->CurrentLocalSlot(19);
			hBuf11[2] = (uint32_t)thread->CurrentLocalSlot(20);
			hBuf11[3] = (uint32_t)thread->CurrentLocalSlot(21);
			hBuf11[4] = (uint32_t)thread->CurrentLocalSlot(29);
			hBuf11[5] = (uint32_t)thread->CurrentLocalSlot(30);
			hBuf11[6] = (uint32_t)thread->CurrentLocalSlot(31);
			hBuf11[7] = (uint32_t)thread->CurrentLocalSlot(35);
			hBuf11[8] = (uint32_t)thread->CurrentLocalSlot(36);
			hBuf11[9] = (uint32_t)(ParamWord(CommonScriptNode, 0xbc) + (uint32_t)(int)ParamFloat(CommonScriptNode, 0xc0));
			hBuf11[10] = 0;
			std::memcpy(&hBuf11[0], &hVBcd, sizeof(hVBcd));
			if (hElem)
				hElem->TriggerGlobalScript(0xd8, hBuf11);
			if (!gate(0x39))
				return;
		Case39Body:
			(void)0;
		}
		else
		{
			if (node)
				node->_86B4B0(0xcf);
			hPv1 = 0;
			PollWord_869E80(node, 1, hPv1);
			hElem = ListElemNode65(ParamWord(CacheScriptNode, 0x3bc), 0);
			hVBcd = 0.0f;
			PollFloat_86A6A0(hElem, 0xbcd, hVBcd);
			
			hBuf11[0] = (uint32_t)thread->CurrentLocalSlot(6);
			hBuf11[1] = (uint32_t)thread->CurrentLocalSlot(19);
			hBuf11[2] = (uint32_t)thread->CurrentLocalSlot(20);
			hBuf11[3] = (uint32_t)thread->CurrentLocalSlot(21);
			hBuf11[4] = (uint32_t)thread->CurrentLocalSlot(29);
			hBuf11[5] = (uint32_t)thread->CurrentLocalSlot(30);
			hBuf11[6] = (uint32_t)thread->CurrentLocalSlot(31);
			hBuf11[7] = (uint32_t)thread->CurrentLocalSlot(35);
			hBuf11[8] = (uint32_t)thread->CurrentLocalSlot(36);
			hBuf11[9] = (uint32_t)(ParamWord(CommonScriptNode, 0xbc) + (uint32_t)(int)ParamFloat(CommonScriptNode, 0xc0));
			hBuf11[10] = 0;
			std::memcpy(&hBuf11[0], &hVBcd, sizeof(hVBcd));
			if (hElem)
				hElem->TriggerGlobalScript(0xd8, hBuf11);
			if (!gate(0x38))
				return;
		Case38Body:
			(void)0;
		}
		goto Case3AEntry;
	Case38BodyUnused:
		goto Case3AEntry;
	Case39BodyUnused:
		goto Case3AEntry;
	Case3AEntry:
		if (thread->CurrentLocalSlot(22) != 0)
		{
			hBuf3a[0] = ParamWord(ParamNode(CacheScriptNode, 0x254), 0x1c); hBuf3a[1] = 25; hBuf3a[2] = ParamWord(CommonScriptNode, 0x84);
			SendScript_869E60(ParamNode(CacheScriptNode, 0x260), -4, hBuf3a);
			if (!gate(0x3a))
				return;
		Case3ABody:
			(void)0;
		}
		goto TimerLoop;
	TimerLoop:
		while (true)
		{
			slotF(1) -= Scene::RealTimePassed;
			if (slotF(1) > 0.0f)
			{
				thread->CurrentLocalSlot(0)++;
				goto TimerCheckLabel;
			}
			break;
		}
		goto Lab857c;
	TimerCheckLabel:
		frameWaitTail(0x3b);
		return;
	Timer3B:
		slotF(1) -= Scene::RealTimePassed;
		if (slotF(1) > 0.0f)
		{
			frameWaitTail(0x3b);
			return;
		}
		goto Lab857c;
	Case3DBody:
		goto Lab857c;
	Case42Body:
		goto Lab857c;
	Case43Body:
		goto Lab857c;
	Case44Body:
		goto Lab857c;
	Case45Body:
		goto Lab857c;
	Case46Body:
		goto Lab857c;
	Case47Body:
		goto Lab857c;
	Case48Body:
		goto Lab857c;
	Case49Body:
		goto Lab857c;
	Case4ABody:
		goto Lab857c;
	BreakDefault5270:
		if (parent)
			parent->_86B4B0(0x20);
		SetParamWord(parent, 0xd0, 0);
		{
			uint32_t buf[1] = { 0 };
			if (node)
				node->TriggerGlobalScript(0x62d, buf);
		}
		if (!gate(2))
			return;
		goto BreakSegment;
	Case4DBody:
		{
			uint32_t buf[2] = { 0, 0 };
			SendScript_869E60(parent, -36, buf);
		}
		goto Lab857c;
}

	//  Purpose: state @0x52BA40: TriggerGlobalScript
	//  0x62D {0} on params[0x2C] node; no saved ->
	//  StoreMethodInformation(Handler_5270F0, -1,
	//  Handler_523350, node, GSA[111]); Decrease.
	static void State_52BA40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node2c = ParamNode(node, 0x2c);
		uint32_t buf[1] = { 0 };
		if (node2c)
			node2c->TriggerGlobalScript(0x62d, buf);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_5270F0, -1, &Handler_523350, node, (Scriptbaked*)GlobalScriptsArray[111]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x52BA90: params[0x24] set ->
	//  send -27 {0} to it; saved -> Decrease. Else
	//  TriggerGlobalScript 0x62D {0} on params[0x2C]
	//  node; no saved -> send -36 {0, 0} to parent;
	//  Decrease.
	static void State_52BA90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (ParamWord(node, 0x24) != 0)
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node, 0x24), -27, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			uint32_t buf[1] = { 0 };
			Node* const node2c = ParamNode(node, 0x2c);
			if (node2c)
				node2c->TriggerGlobalScript(0x62d, buf);
		}
		if (!thread->HasSavedCallStack())
		{
			uint32_t buf[2] = { 0, 0 };
			SendScript_869E60(parent, -36, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x52BB00: clear Sleeping bit,
	//  frame-wait deadline -1, Decrease.
	static void State_52BB00(ScriptThread* thread, void*)
	{
		thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x52BB20: clear Sleeping bit,
	//  frame-wait deadline -1, Decrease.
	static void State_52BB20(ScriptThread* thread, void*)
	{
		thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x52BB40: params[0x34] word ==
	//  Common params[0x84] -> send -5 {0} to Cache280
	//  node; Decrease.
	static void State_52BB40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -5, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x52BB80: slot1 = 1; clear
	//  Sleeping bit, frame-wait deadline -1; Decrease.
	static void State_52BB80(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(1) = 1;
		thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x52BBB0: params[0x34] !=
	//  Common params[0x84] or Trigger296 twice
	//  (saved-gated): marker 9 on parent params
	//  [0x34] = 0, MotionLayer parent
	//  SetUpdateAbsolute(false) (@0x5230B0),
	//  TriggerGlobalScript 0x296 {0} on node,
	//  TriggerGlobalScript 0x631 {0} on node; no
	//  saved: marker 0x80 params[0x1C] params[0x364]
	//  = 0. Slot2 (0x8) == 0: vec params[0x9C..A4]
	//  into params[0x1C] params[0x23C..244] (marker
	//  0x49), zero vec into [0x108..110] (marker
	//  0x23), vec into [0xA4..AC] (0x1A), [0xD0..D8]
	//  (0x1D), [0x2A4..2AC] (0x61), SetWorldPos on
	//  params[0x1C] node with vec; no saved: marker 4
	//  params[0x34] params = 0... model: marker 4 on
	//  params[0x1C] node, its params[0x34] = 0, send
	//  -14 {1} to it. Slot2 != 0: marker 4 params
	//  [0x34] = 0; slot3 (0xC) == 0: normalized diff
	//  (params vec - [0x2A4..AC]) into slots 7..9,
	//  result108 = [0x108..110] - (dir + axis48*0.5)
	//  (marker 0x23), resultA4 = [0x2A4..] + dir*0.3
	//  (marker 0x1A), copy to D0 (0x1D) and 2A4
	//  (0x61), SetWorldPos params[0x1C] with A4 vec.
	//  Slot3 != 0: slots4..6 = axis48 vec; marker
	//  0x23 params108 = {axis.x, oldY, oldZ}; marker
	//  0x23 again same; params10C >= 0 -> marker
	//  0x23 params108 = {x, -0.2f, z}; A4 += axis*0.1
	//  (marker 0x1A), D0 += axis*0.1 (0x1D), copy A4
	//  to 2A4 (0x61), SetWorldPos; no saved: marker 4
	//  params[0x34] = 0. Common: marker 5 parent
	//  params[0x24] = 8 (params10 modes 0x1B/0x1C/
	//  0x1E -> 5/7/6 when slot2 set); params[0x34] ==
	//  Common84: send -5 {0} to node (saved -> dec);
	//  send -24 {0} to params[0x1C] node (saved ->
	//  dec). Send -36 {0.0f, mode} to parent;
	//  Decrease.
	static void State_52BBB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node1c = ParamNode(node, 0x1c);
		Node* const node1cParams = ParamNode(node1c, 0x18);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
		{
			uint32_t buf[1] = { 0 };
			if (node)
				node->TriggerGlobalScript(0x296, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			uint32_t buf[1] = { 0 };
			if (node)
				node->TriggerGlobalScript(0x296, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (parent)
			parent->_86B4B0(9);
		SetParamWord(parent, 0x34, 0);
		if (MotionLayer* const motion = parent ? dynamic_cast<MotionLayer*>(parent) : nullptr)
			motion->SetUpdateAbsolute(false);
		{
			uint32_t buf[1] = { 0 };
			if (node)
				node->TriggerGlobalScript(0x296, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { 0 };
			if (node)
				node->TriggerGlobalScript(0x631, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(0x80);
		SetParamWord(node1cParams, 0x364, 0);
		if (thread->CurrentLocalSlot(2) == 0)
		{
			const float vx = ParamFloat(node, 0x9c);
			const float vy = ParamFloat(node, 0xa0);
			const float vz = ParamFloat(node, 0xa4);
			if (node1c)
				node1c->_86B4B0(0x49);
			SetParamFloat(node1cParams, 0x23c, vx);
			SetParamFloat(node1cParams, 0x240, vy);
			SetParamFloat(node1cParams, 0x244, vz);
			{
				Vector4f zeroVec;
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				if (node1c)
					node1c->_86B4B0(0x23);
				SetParamFloat(node1cParams, 0x108, zeroVec.x);
				SetParamFloat(node1cParams, 0x10c, zeroVec.y);
				SetParamFloat(node1cParams, 0x110, zeroVec.z);
			}
			if (node1c)
				node1c->_86B4B0(0x1a);
			SetParamFloat(node1cParams, 0xa4, vx);
			SetParamFloat(node1cParams, 0xa8, vy);
			SetParamFloat(node1cParams, 0xac, vz);
			if (node1c)
				node1c->_86B4B0(0x1d);
			SetParamFloat(node1cParams, 0xd0, vx);
			SetParamFloat(node1cParams, 0xd4, vy);
			SetParamFloat(node1cParams, 0xd8, vz);
			if (node1c)
				node1c->_86B4B0(0x61);
			SetParamFloat(node1cParams, 0x2a4, vx);
			SetParamFloat(node1cParams, 0x2a8, vy);
			SetParamFloat(node1cParams, 0x2ac, vz);
			{
				Vector4f posVec(vx, vy, vz, 0.0f);
				if (node1c)
					node1c->SetWorldPos((int*)&posVec);
			}
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (node1c)
				node1c->_86B4B0(4);
			SetParamWord(node1cParams, 0x34, 0);
			{
				uint32_t buf[1] = { 1 };
				SendScript_869E60(node1c, -14, buf);
			}
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		else
		{
			if (node1c)
				node1c->_86B4B0(4);
			SetParamWord(node1cParams, 0x34, 0);
			if (thread->CurrentLocalSlot(3) == 0)
			{
				slotF(7) = ParamFloat(node, 0x9c) - ParamFloat(node1cParams, 0x2a4);
				slotF(8) = ParamFloat(node, 0xa0) - ParamFloat(node1cParams, 0x2a8);
				slotF(9) = ParamFloat(node, 0xa4) - ParamFloat(node1cParams, 0x2ac);
				float dx = slotF(7), dy = slotF(8), dz = slotF(9);
				if (dx * dx + dy * dy + dz * dz != 0.0f)
				{
					const float inv = 1.0f / sqrtf(dx * dx + dy * dy + dz * dz);
					dx *= inv;
					dy *= inv;
					dz *= inv;
				}
				slotF(7) = dx;
				slotF(8) = dy;
				slotF(9) = dz;
				const float ax = ParamFloat(node1cParams, 0x48 * 0) * 0.0f;
				(void)ax;
				float r108x = ParamFloat(node1cParams, 0x108) - (dx + ParamFloat(node1cParams, 0x48) * 0.5f);
				float r108y = ParamFloat(node1cParams, 0x10c) - (dy + ParamFloat(node1cParams, 0x4c) * 0.5f);
				float r108z = ParamFloat(node1cParams, 0x110) - (dz + ParamFloat(node1cParams, 0x50) * 0.5f);
				if (node1c)
					node1c->_86B4B0(0x23);
				SetParamFloat(node1cParams, 0x108, r108x);
				SetParamFloat(node1cParams, 0x10c, r108y);
				SetParamFloat(node1cParams, 0x110, r108z);
				float ra4x = ParamFloat(node1cParams, 0x2a4) + dx * 0.3f;
				float ra4y = ParamFloat(node1cParams, 0x2a8) + dy * 0.3f;
				float ra4z = ParamFloat(node1cParams, 0x2ac) + dz * 0.3f;
				if (node1c)
					node1c->_86B4B0(0x1a);
				SetParamFloat(node1cParams, 0xa4, ra4x);
				SetParamFloat(node1cParams, 0xa8, ra4y);
				SetParamFloat(node1cParams, 0xac, ra4z);
				if (node1c)
					node1c->_86B4B0(0x1d);
				SetParamFloat(node1cParams, 0xd0, ra4x);
				SetParamFloat(node1cParams, 0xd4, ra4y);
				SetParamFloat(node1cParams, 0xd8, ra4z);
				if (node1c)
					node1c->_86B4B0(0x61);
				SetParamFloat(node1cParams, 0x2a4, ra4x);
				SetParamFloat(node1cParams, 0x2a8, ra4y);
				SetParamFloat(node1cParams, 0x2ac, ra4z);
				{
					Vector4f posVec(ra4x, ra4y, ra4z, 0.0f);
					if (node1c)
						node1c->SetWorldPos((int*)&posVec);
				}
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			else
			{
				slotF(4) = ParamFloat(node1cParams, 0x48);
				slotF(5) = ParamFloat(node1cParams, 0x4c);
				slotF(6) = ParamFloat(node1cParams, 0x50);
				if (node1c)
					node1c->_86B4B0(0x23);
				SetParamFloat(node1cParams, 0x108, slotF(4));
				if (node1c)
					node1c->_86B4B0(0x23);
				if (ParamFloat(node1cParams, 0x10c) >= 0.0f)
				{
					if (node1c)
						node1c->_86B4B0(0x23);
					SetParamFloat(node1cParams, 0x10c, -0.2f);
				}
				float ra4x = ParamFloat(node1cParams, 0xa4) + slotF(4) * 0.1f;
				float ra4y = ParamFloat(node1cParams, 0xa8) + slotF(5) * 0.1f;
				float ra4z = ParamFloat(node1cParams, 0xac) + slotF(6) * 0.1f;
				if (node1c)
					node1c->_86B4B0(0x1a);
				SetParamFloat(node1cParams, 0xa4, ra4x);
				SetParamFloat(node1cParams, 0xa8, ra4y);
				SetParamFloat(node1cParams, 0xac, ra4z);
				float rd0x = ParamFloat(node1cParams, 0xd0) + slotF(4) * 0.1f;
				float rd0y = ParamFloat(node1cParams, 0xd4) + slotF(5) * 0.1f;
				float rd0z = ParamFloat(node1cParams, 0xd8) + slotF(6) * 0.1f;
				if (node1c)
					node1c->_86B4B0(0x1d);
				SetParamFloat(node1cParams, 0xd0, rd0x);
				SetParamFloat(node1cParams, 0xd4, rd0y);
				SetParamFloat(node1cParams, 0xd8, rd0z);
				if (node1c)
					node1c->_86B4B0(0x61);
				SetParamFloat(node1cParams, 0x2a4, ra4x);
				SetParamFloat(node1cParams, 0x2a8, ra4y);
				SetParamFloat(node1cParams, 0x2ac, ra4z);
				{
					Vector4f posVec(ra4x, ra4y, ra4z, 0.0f);
					if (node1c)
						node1c->SetWorldPos((int*)&posVec);
				}
				if (!thread->HasSavedCallStack())
				{
					if (node1c)
						node1c->_86B4B0(4);
					SetParamWord(node1cParams, 0x34, 0);
				}
			}
		}
		if (parent)
			parent->_86B4B0(5);
		SetParamWord(parent, 0x24, 8);
		if (thread->CurrentLocalSlot(2) != 0)
		{
			const uint32_t mode10 = ParamWord(node, 0x10);
			int parentMode = -1;
			if (mode10 == 0x1b) parentMode = 5;
			else if (mode10 == 0x1c) parentMode = 7;
			else if (mode10 == 0x1e) parentMode = 6;
			if (parentMode >= 0)
			{
				if (parent)
					parent->_86B4B0(5);
				SetParamWord(parent, 0x24, (uint32_t)parentMode);
			}
		}
		if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
		{
			SendScript_869E60(node, -5, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		SendScript_869E60(node1c, -24, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[2] = { 0, 1 };
			SendScript_869E60(parent, -36, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x52CD80: marker 0x80 params
	//  [0x1C] params[0x364] = 0; TriggerGlobalScript
	//  0x296 {0} on node (twice when params[0x34] ==
	//  Common84, saved-gated); marker 5 parent params
	//  [0x24] = 8 (params[0x10] modes 0x1B/0x1C/0x1E
	//  -> 5/7/6 when slot2 set); params[0x34] ==
	//  Common84 -> send -5 {0} to node (saved bail).
	//  Slot3 (0xC) == 1 and params[0xA8] > params
	//  [0x40]: rotate params[0x3C..44] vec by params
	//  [0x1C] params[0xB0..BC] quat conjugate
	//  (AnimLayer GetVelocity @0x50D240 on params[0x1C]
	//  node supplies conv vec), marker 0x23 store
	//  into params[0x108..110]; no saved -> send -24
	//  {0} to params[0x1C] node; no saved -> marker
	//  0x23 params[0x10C] = 0.0f; mode word 11. Else
	//  send -24 {0} to params[0x1C] node; mode word 1.
	//  Send -36 {0.0f, mode} to parent; Decrease.
	static void State_52CD80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node1c = ParamNode(node, 0x1c);
		Node* const node1cParams = ParamNode(node1c, 0x18);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		if (node)
			node->_86B4B0(0x80);
		SetParamWord(node1cParams, 0x364, 0);
		if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
		{
			uint32_t buf[1] = { 0 };
			if (node)
				node->TriggerGlobalScript(0x296, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			uint32_t buf[1] = { 0 };
			if (node)
				node->TriggerGlobalScript(0x296, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (parent)
			parent->_86B4B0(5);
		SetParamWord(parent, 0x24, 8);
		if (thread->CurrentLocalSlot(2) != 0)
		{
			const uint32_t mode10 = ParamWord(node, 0x10);
			int parentMode = -1;
			if (mode10 == 0x1b) parentMode = 5;
			else if (mode10 == 0x1c) parentMode = 7;
			else if (mode10 == 0x1e) parentMode = 6;
			if (parentMode >= 0)
			{
				if (parent)
					parent->_86B4B0(5);
				SetParamWord(parent, 0x24, (uint32_t)parentMode);
			}
		}
		if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
		{
			SendScript_869E60(node, -5, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		uint32_t modeWord = 1;
		if (thread->CurrentLocalSlot(3) == 1)
		{
			float vx = ParamFloat(node1cParams, 0x3c);
			float vy = ParamFloat(node1cParams, 0x40);
			float vz = ParamFloat(node1cParams, 0x44);
			if (ParamFloat(node1cParams, 0xa8) > vy)
			{
				float vel[3] = { 0.0f, 0.0f, 0.0f };
				if (AnimLayer* const anim = node1c ? dynamic_cast<AnimLayer*>(node1c) : nullptr)
					anim->GetVelocity((uint32_t*)vel);
				float q[4] = { ParamFloat(node1cParams, 0xb0), ParamFloat(node1cParams, 0xb4),
					ParamFloat(node1cParams, 0xb8), ParamFloat(node1cParams, 0xbc) };
				const float qlen = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
				if (qlen != 0.0f)
				{
					q[0] /= qlen; q[1] /= qlen; q[2] /= qlen; q[3] /= qlen;
				}
				float qc[4] = { -q[0], -q[1], -q[2], q[3] };
				float v4[4] = { vel[0], vel[1], vel[2], 0.0f };
				float tmp[4], out[4];
				QuatMul(qc, v4, tmp);
				QuatMul(tmp, q, out);
				vx = out[0];
				vy = out[1];
				vz = out[2];
				if (node1c)
					node1c->_86B4B0(0x23);
				SetParamFloat(node1cParams, 0x108, vx);
				SetParamFloat(node1cParams, 0x10c, vy);
				SetParamFloat(node1cParams, 0x110, vz);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				SendScript_869E60(node1c, -24, nullptr);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				if (node1c)
					node1c->_86B4B0(0x23);
				SetParamFloat(node1cParams, 0x10c, 0.0f);
				modeWord = 11;
			}
			else
			{
				SendScript_869E60(node1c, -24, nullptr);
			}
		}
		else
		{
			SendScript_869E60(node1c, -24, nullptr);
		}
		{
			uint32_t buf[2] = { 0, modeWord };
			SendScript_869E60(parent, -36, buf);
		}
		thread->DecreaseStateMessageCount();
		(void)slotF;
	}

	//  Purpose: Handler native @0x52D650 (thread handler):
	//  jump table @0x52D66Cxx, states 0..0x26, 0x29 stack
	//  words. State 0 adjusts 0x29, identity quats in
	//  slots 0x17..0x1A/0x1C..0x1F/0x20..0x23/0x25..0x28,
	//  slots 0..3 = params[0x1C] params[0xB0..BC] quat,
	//  marker 0x5A on params[0x1C] node params[0x288]
	//  = 0, slots 14..16 = parent params[0x54..5C]
	//  (poll prop 1 on node != 7 -> parent params
	//  [0x44..4C]); zero -> GetInVector. Params[0x10]
	//  modes: 0x1E marker 5 parent params[0x24] = 4;
	//  0x1B -> 7 with slots14..16 swap-negate; 0x1C ->
	//  5 swap other; 0x1D -> 6 negate. ConvertDirection
	//  on params[0x1C] node -> slots14..16. Gate 1:
	//  slot15 (0xF) = 0 forced, normalize slots14..16;
	//  GetUpVector -> slots18..20; cross slots21..23 =
	//  dir x up; Helper_46BB10 matrix (cross, up, dir)
	//  -> slots0..3 quat; poll prop 1 on node != 7 ->
	//  slots0..3 = params[0xB0..BC]. Markers 0x1B
	//  (params[0xB0..BC]) / 0x1E (params[0xDC..E8])
	//  store slots0..3 on params[0x1C] node,
	//  SetWorldOrient on it. Gate 2: Trigger 0x633
	//  {0} on params[0x20] node, gate 3: marker 0x1AB
	//  on Cache72C node, dispatch 0x5E {elem idx
	//  params[0x80], Cache1FC} on parent, gate 4.
	//  Lab3ed: parent params[0xDC] == 0 -> state 0x16
	//  frame-wait. Else marker 0x16 params[0x74] = 0;
	//  params[0x80] cycle 0->1 (parent6C 0x1C), 1->0
	//  (0x1B), 3->2 (0x26), 2->3 (0x27) with marker
	//  0x19 + marker 0xF parent, Trigger 0x57B {427}
	//  on Cache268 params[0x20] node when params
	//  [0x34] == Common84 (gates 5..8). Marker 0x1AB +
	//  dispatch 0x5E with new params[0x80], gate 9.
	//  Params[0x20] set: GetWorldOrient on it ->
	//  slots28..31, gate 10. Rotate params[0xDC] quat
	//  by cos/sin(-1.5707964) (markers 0x1E/0x1B store
	//  DC/B0), rotate slots0..3 same angle,
	//  GetWorldOrient on params[0x20] node -> slots
	//  32..35, gate 0xB: slot36 = 0. Params[0x20] set:
	//  send -18 {slots28..31} to it, gate 0xC, send
	//  -11 {params[0x10..1C] vec4, 1} to it, gate 0xD.
	//  Send -10 {1.0f, 1} to node, gate 0xE. Labdc2:
	//  slot36 += TimePassed*6.25*parent params[0x8C]
	//  clamp [0,1]; slerp slots32..35 toward slots0..3
	//  by slot36 (result discarded natively); identity
	//  quat into slots37..40 stored to params DC/B0
	//  (markers 0x1E/0x1B), SetWorldOrient identity on
	//  params[0x1C] node, gate 0xF: send -23 {1, 1}
	//  to node, gate 0x10: send -18 {slots28..31} to
	//  params[0x20] node, gate 0x11. Slot36 != 1.0f ->
	//  state 0x12 frame-wait; else state 0x14 +
	//  SetSleepTime(-1.0f). States 0x12/0x13 gate 0x13
	//  -> labdc2. States 0x14/0x15 gate 0x15 ->
	//  state 0x16 frame-wait. States 0x16/0x17 gate
	//  0x17 -> lab3ed. Pop tail: stack -= 0x29, pop.
	static void Handler_52D650(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 0x29; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x26)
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
		Node* const node1c = ParamNode(node, 0x1c);
		Node* const node1cParams = ParamNode(node1c, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto frameWaitTail = [&](const int newState) {
			thread->SetCurrentStackState(newState);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		int hMode80 = 0;
		int hParentMode = -1;
		int hNextMode = 0;
		int hGateIdx = 0;
		uint32_t hBuf427[1] = {};
		Node* hTarget57b = nullptr;
		Orientation hOrient10;
		uint32_t hBuf4c[4] = {};
		if (state == 0)
		{
			thread->AdjustStackSize(0x29);
			for (int base = 0x17; base <= 0x25; base += 5)
			{
				slotF(base) = 0.0f;
				slotF(base + 1) = 0.0f;
				slotF(base + 2) = 0.0f;
				slotF(base + 3) = 1.0f;
			}
			slotF(0) = ParamFloat(node1cParams, 0xb0);
			slotF(1) = ParamFloat(node1cParams, 0xb4);
			slotF(2) = ParamFloat(node1cParams, 0xb8);
			slotF(3) = ParamFloat(node1cParams, 0xbc);
			if (node1c)
				node1c->_86B4B0(0x5a);
			SetParamWord(node1cParams, 0x288, 0);
			{
				Node* const parentParams = ParamNode(parent, 0x18);
				slotF(14) = ParamFloat(parentParams, 0x54);
				slotF(15) = ParamFloat(parentParams, 0x58);
				slotF(16) = ParamFloat(parentParams, 0x5c);
				uint32_t pv1 = 0;
				PollWord_869E80(node, 1, pv1);
				if (pv1 != 7)
				{
					slotF(14) = ParamFloat(parentParams, 0x44);
					slotF(15) = ParamFloat(parentParams, 0x48);
					slotF(16) = ParamFloat(parentParams, 0x4c);
				}
				if (slotF(14) * slotF(14) + slotF(15) * slotF(15) + slotF(16) * slotF(16) == 0.0f)
				{
					Vector4f seedVec;
					if (tBuiltin)
						tBuiltin->GetInVector(seedVec);
					slotF(14) = seedVec.x;
					slotF(15) = seedVec.y;
					slotF(16) = seedVec.z;
				}
				const uint32_t mode10 = ParamWord(node, 0x10);
				if (mode10 == 0x1e)
				{
					if (parent)
						parent->_86B4B0(5);
					SetParamWord(parent, 0x24, 4);
				}
				else if (mode10 == 0x1b)
				{
					if (parent)
						parent->_86B4B0(5);
					SetParamWord(parent, 0x24, 7);
					const float t = slotF(16);
					slotF(17) = t;
					slotF(16) = -slotF(14);
					slotF(14) = t;
				}
				else if (mode10 == 0x1c)
				{
					if (parent)
						parent->_86B4B0(5);
					SetParamWord(parent, 0x24, 5);
					const float t = slotF(16);
					slotF(17) = t;
					slotF(16) = slotF(14);
					slotF(14) = -t;
				}
				else if (mode10 == 0x1d)
				{
					if (parent)
						parent->_86B4B0(5);
					SetParamWord(parent, 0x24, 6);
					slotF(16) = -slotF(16);
					const float t = slotF(14);
					slotF(14) = -t;
					slotF(17) = slotF(16);
				}
				float convBuf[4] = { slotF(14), slotF(15), slotF(16), 0.0f };
				if (node1c)
					node1c->ConvertDirectionToWorldSpaceV4((int*)convBuf);
				slotF(14) = convBuf[0];
				slotF(15) = convBuf[1];
				slotF(16) = convBuf[2];
			}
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
			goto Lab3ed;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto Case5Gate;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto Case6Gate;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto Case7Gate;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto Case8Gate;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto Case9Body;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			goto Case10Body;
		}
		if (state == 0xb)
		{
			if (!gate(0xb))
				return;
			goto CaseBBody;
		}
		if (state == 0xc)
		{
			if (!gate(0xc))
				return;
			goto CaseCBody;
		}
		if (state == 0xd)
		{
			if (!gate(0xd))
				return;
			goto CaseDBody;
		}
		if (state == 0xe)
		{
			if (!gate(0xe))
				return;
			goto CaseEBody;
		}
		if (state == 0xf)
		{
			if (!gate(0xf))
				return;
			goto CaseFBody;
		}
		if (state == 0x10)
		{
			if (!gate(0x10))
				return;
			goto Case10Gate;
		}
		if (state == 0x11)
		{
			if (!gate(0x11))
				return;
			goto Case11Body;
		}
		if (state == 0x12 || state == 0x13)
		{
			if (!gate(0x13))
				return;
			goto LabDc2;
		}
		if (state == 0x14 || state == 0x15)
		{
			if (!gate(0x15))
				return;
			goto FrameWait16;
		}
		if (state == 0x16 || state == 0x17)
		{
			if (!gate(0x17))
				return;
			goto Lab3ed;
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
			goto Case1ABody;
		}
		if (state == 0x1b)
		{
			if (!gate(0x1b))
				return;
			goto Case1BBody;
		}
		if (state == 0x1c || state == 0x1d)
		{
			if (!gate(0x1d))
				return;
			goto LabCb86;
		}
		if (state == 0x1e || state == 0x1f)
		{
			if (!gate(0x1f))
				return;
			goto Case1EBody;
		}
		if (state == 0x20)
		{
			if (!gate(0x20))
				return;
			goto Case20Body;
		}
		if (state == 0x21 || state == 0x22)
		{
			if (!gate(0x22))
				return;
			goto LabCc8a;
		}
		if (state == 0x23)
		{
			if (!gate(0x23))
				return;
			goto Case23Body;
		}
		if (state == 0x24)
		{
			if (!gate(0x24))
				return;
			goto Case24Body;
		}
		if (state == 0x25 || state == 0x26)
		{
			if (!gate(0x26))
				return;
			goto LabCf76;
		}
		popTail();
		return;
	Case1Body:
		slotF(15) = 0.0f;
		{
			float dx = slotF(14), dy = slotF(15), dz = slotF(16);
			if (dx * dx + dy * dy + dz * dz != 0.0f)
			{
				const float inv = 1.0f / sqrtf(dx * dx + dy * dy + dz * dz);
				dx *= inv;
				dy *= inv;
				dz *= inv;
			}
			slotF(14) = dx;
			slotF(15) = dy;
			slotF(16) = dz;
			Vector4f upVec;
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			slotF(18) = upVec.x;
			slotF(19) = upVec.y;
			slotF(20) = upVec.z;
			slotF(21) = slotF(16) * slotF(19) - slotF(15) * slotF(20);
			slotF(22) = slotF(14) * slotF(20) - slotF(16) * slotF(18);
			slotF(23) = slotF(18) * slotF(15) - slotF(19) * slotF(14);
			float matrix[16] = { 0.0f };
			matrix[0] = slotF(21); matrix[1] = slotF(22); matrix[2] = slotF(23);
			matrix[4] = slotF(18); matrix[5] = slotF(19); matrix[6] = slotF(20);
			matrix[8] = slotF(14); matrix[9] = slotF(15); matrix[10] = slotF(16);
			matrix[15] = 1.0f;
			float quat[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			Helper_46BB10(matrix, quat);
			slotF(0) = quat[0];
			slotF(1) = quat[1];
			slotF(2) = quat[2];
			slotF(3) = quat[3];
			uint32_t pv1 = 0;
			PollWord_869E80(node, 1, pv1);
			if (pv1 != 7)
			{
				slotF(0) = ParamFloat(node1cParams, 0xb0);
				slotF(1) = ParamFloat(node1cParams, 0xb4);
				slotF(2) = ParamFloat(node1cParams, 0xb8);
				slotF(3) = ParamFloat(node1cParams, 0xbc);
			}
		}
		if (node1c)
			node1c->_86B4B0(0x1b);
		SetParamFloat(node1cParams, 0xb0, slotF(0));
		SetParamFloat(node1cParams, 0xb4, slotF(1));
		SetParamFloat(node1cParams, 0xb8, slotF(2));
		SetParamFloat(node1cParams, 0xbc, slotF(3));
		if (node1c)
			node1c->_86B4B0(0x1e);
		SetParamFloat(node1cParams, 0xdc, slotF(0));
		SetParamFloat(node1cParams, 0xe0, slotF(1));
		SetParamFloat(node1cParams, 0xe4, slotF(2));
		SetParamFloat(node1cParams, 0xe8, slotF(3));
		{
			float q4[4] = { slotF(0), slotF(1), slotF(2), slotF(3) };
			if (node1c)
				node1c->SetWorldOrient(*reinterpret_cast<Orientation*>(q4));
		}
		if (!gate(2))
			return;
	Case2Body:
		{
			uint32_t buf[1] = { 0 };
			if (node20)
				node20->TriggerGlobalScript(0x633, buf);
		}
		if (!gate(3))
			return;
	Case3Body:
		{
			Node* const cache72c = ParamNode(CacheScriptNode, 0x72c);
			if (cache72c)
				cache72c->_86B4B0(0x1ab);
			uint32_t buf[2] = { ListElemByType(65, ParamWord(CacheScriptNode, 0x72c), (int)ParamWord(node, 0x80)),
				ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(4))
			return;
	Lab3ed:
		if (ParamWord(ParamNode(parent, 0x18), 0xdc) == 0)
		{
			frameWaitTail(0x16);
			return;
		}
		if (node)
			node->_86B4B0(0x16);
		SetParamWord(node, 0x74, 0);
		{
			hMode80 = (int)ParamWord(node, 0x80);
			hParentMode = -1;
			hNextMode = hMode80;
			hGateIdx = 0;
			if (hMode80 == 0)
			{
				hParentMode = 0x1c;
				hNextMode = 1;
				hGateIdx = 5;
			}
			else if (hMode80 == 1)
			{
				hParentMode = 0x1b;
				hNextMode = 0;
				hGateIdx = 6;
			}
			else if (hMode80 == 3)
			{
				hParentMode = 0x26;
				hNextMode = 2;
				hGateIdx = 7;
			}
			else if (hMode80 == 2)
			{
				hParentMode = 0x27;
				hNextMode = 3;
				hGateIdx = 8;
			}
			if (hParentMode >= 0)
			{
				if (node)
					node->_86B4B0(0x19);
				SetParamWord(node, 0x80, (uint32_t)hNextMode);
				if (parent)
					parent->_86B4B0(0xf);
				SetParamWord(parent, 0x6c, (uint32_t)hParentMode);
				if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
				{
					hBuf427[0] = 427;
					hTarget57b = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
					if (hTarget57b)
						hTarget57b->TriggerGlobalScript(0x57b, hBuf427);
					if (!gate(hGateIdx))
						return;
					if (hGateIdx == 5) goto Case5Gate;
					if (hGateIdx == 6) goto Case6Gate;
					if (hGateIdx == 7) goto Case7Gate;
					if (hGateIdx == 8) goto Case8Gate;
				Case5Gate:
				Case6Gate:
				Case7Gate:
				Case8Gate:
					(void)0;
				}
			}
		}
		{
			Node* const cache72c = ParamNode(CacheScriptNode, 0x72c);
			if (cache72c)
				cache72c->_86B4B0(0x1ab);
			uint32_t buf[2] = { ListElemByType(65, ParamWord(CacheScriptNode, 0x72c), (int)ParamWord(node, 0x80)),
				ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(9))
			return;
	Case9Body:
		if (ParamWord(node, 0x20) != 0)
		{
			if (node20)
				node20->GetWorldOrient(reinterpret_cast<int*>(&hOrient10));
			slotF(28) = hOrient10.x;
			slotF(29) = hOrient10.y;
			slotF(30) = hOrient10.z;
			slotF(31) = hOrient10.w;
			if (!gate(10))
				return;
		Case10Body:
			(void)0;
		}
		{
			float qx = ParamFloat(node1cParams, 0xdc), qy = ParamFloat(node1cParams, 0xe0);
			float qz = ParamFloat(node1cParams, 0xe4), qw = ParamFloat(node1cParams, 0xe8);
			const float ang = -1.5707963705062866f;
			const float cs = Helper_4659A0(ang);
			const float sn = Helper_465AA0(ang);
			const float r0 = qw * 0.0f + qx * cs + (qy * 0.0f - qz * sn);
			const float r1 = qw * sn + qy * cs + (qz * 0.0f - qx * 0.0f);
			const float r2 = qw * 0.0f + qz * cs + (sn * qx - qy * 0.0f);
			const float r3 = qw * cs - (qy * sn + qz * 0.0f + qx * 0.0f);
			if (node1c)
				node1c->_86B4B0(0x1e);
			SetParamFloat(node1cParams, 0xdc, r0);
			SetParamFloat(node1cParams, 0xe0, r1);
			SetParamFloat(node1cParams, 0xe4, r2);
			SetParamFloat(node1cParams, 0xe8, r3);
			if (node1c)
				node1c->_86B4B0(0x1b);
			SetParamFloat(node1cParams, 0xb0, r0);
			SetParamFloat(node1cParams, 0xb4, r1);
			SetParamFloat(node1cParams, 0xb8, r2);
			SetParamFloat(node1cParams, 0xbc, r3);
			float sq[4] = { slotF(0), slotF(1), slotF(2), slotF(3) };
			const float sr0 = sq[3] * 0.0f + sq[0] * cs + (sq[1] * 0.0f - sq[2] * sn);
			const float sr1 = sq[3] * sn + sq[1] * cs + (sq[2] * 0.0f - sq[0] * 0.0f);
			const float sr2 = sq[3] * 0.0f + sq[2] * cs + (sn * sq[0] - sq[1] * 0.0f);
			const float sr3 = sq[3] * cs - (sq[1] * sn + sq[2] * 0.0f + sq[0] * 0.0f);
			slotF(0) = sr0;
			slotF(1) = sr1;
			slotF(2) = sr2;
			slotF(3) = sr3;
			Orientation orient2;
			if (node20)
				node20->GetWorldOrient(reinterpret_cast<int*>(&orient2));
			slotF(32) = orient2.x;
			slotF(33) = orient2.y;
			slotF(34) = orient2.z;
			slotF(35) = orient2.w;
		}
		if (!gate(0xb))
			return;
	CaseBBody:
		slotF(36) = 0.0f;
		if (ParamWord(node, 0x20) != 0)
		{
			hBuf4c[0] = (uint32_t)thread->CurrentLocalSlot(28); hBuf4c[1] = (uint32_t)thread->CurrentLocalSlot(29);
			hBuf4c[2] = (uint32_t)thread->CurrentLocalSlot(30); hBuf4c[3] = (uint32_t)thread->CurrentLocalSlot(31);
			SendScript_869E60(node20, -18, hBuf4c);
			if (!gate(0xc))
				return;
		CaseCBody:
			{
				uint32_t buf[5] = { ParamWord(ParamNode(node20, 0x18), 0x10), ParamWord(ParamNode(node20, 0x18), 0x14),
					ParamWord(ParamNode(node20, 0x18), 0x18), ParamWord(ParamNode(node20, 0x18), 0x1c), 1 };
				SendScript_869E60(node20, -11, buf);
			}
			if (!gate(0xd))
				return;
		CaseDBody:
			(void)0;
		}
		{
			uint32_t buf[2] = { 0x3f800000, 1 };
			SendScript_869E60(node, -10, buf);
		}
		if (!gate(0xe))
			return;
	CaseEBody:
		goto LabDc2;
	LabDc2:
		slotF(36) = Scene::TimePassed * 6.25f * ParamFloat(ParamNode(parent, 0x18), 0x8c) + slotF(36);
		{
			float clamped = slotF(36);
			if (clamped < 0.0f)
				clamped = 0.0f;
			else if (clamped > 1.0f)
				clamped = 1.0f;
			slotF(36) = clamped;
			float q0[4] = { slotF(32), slotF(33), slotF(34), slotF(35) };
			float q1[4] = { slotF(0), slotF(1), slotF(2), slotF(3) };
			Helper_46C070(q0, q1, clamped);
			(void)q1;
		}
		slotF(37) = 0.0f;
		slotF(38) = 0.0f;
		slotF(39) = 0.0f;
		slotF(40) = 1.0f;
		if (node1c)
			node1c->_86B4B0(0x1e);
		SetParamFloat(node1cParams, 0xdc, slotF(37));
		SetParamFloat(node1cParams, 0xe0, slotF(38));
		SetParamFloat(node1cParams, 0xe4, slotF(39));
		SetParamFloat(node1cParams, 0xe8, slotF(40));
		if (node1c)
			node1c->_86B4B0(0x1b);
		SetParamFloat(node1cParams, 0xb0, slotF(37));
		SetParamFloat(node1cParams, 0xb4, slotF(38));
		SetParamFloat(node1cParams, 0xb8, slotF(39));
		SetParamFloat(node1cParams, 0xbc, slotF(40));
		{
			float q4[4] = { slotF(37), slotF(38), slotF(39), slotF(40) };
			if (node1c)
				node1c->SetWorldOrient(*reinterpret_cast<Orientation*>(q4));
		}
		if (!gate(0xf))
			return;
	CaseFBody:
		{
			uint32_t buf[2] = { 1, 1 };
			SendScript_869E60(node, -23, buf);
		}
		if (!gate(0x10))
			return;
	Case10Gate:
		{
			uint32_t buf[4] = { (uint32_t)thread->CurrentLocalSlot(28), (uint32_t)thread->CurrentLocalSlot(29),
				(uint32_t)thread->CurrentLocalSlot(30), (uint32_t)thread->CurrentLocalSlot(31) };
			SendScript_869E60(node20, -18, buf);
		}
		if (!gate(0x11))
			return;
	Case11Body:
		if (slotF(36) != 1.0f)
		{
			frameWaitTail(0x12);
			return;
		}
		thread->SetCurrentStackState(0x14);
		thread->SetSleepTime(-1.0f, false);
		return;
	FrameWait16:
		frameWaitTail(0x16);
		return;
	Case18Body:
		goto Lab3ed;
	Case19Body:
		goto Lab3ed;
	Case1ABody:
		goto Lab3ed;
	Case1BBody:
		goto Lab3ed;
	LabCb86:
		if (node)
			node->_86B4B0(0x80);
		SetParamWord(node1cParams, 0x364, 0);
		thread->CurrentLocalSlot(37) = 1;
		if (ParamWord(node, 0x10) != 0x1e)
		{
			slotF(22) = 0.0f;
			{
				Orientation orient3;
				if (node)
					node->GetOrient(orient3);
				slotF(23) = orient3.x;
				slotF(24) = orient3.y;
				slotF(25) = orient3.z;
				slotF(26) = orient3.w;
			}
			thread->CurrentLocalSlot(38) = (int)thread->GetSceneTime() + 400;
			goto LabCc8a;
		}
		goto LabCf76;
	Case1EBody:
		goto LabCf76;
	Case20Body:
		goto LabCf76;
	LabCc8a:
		if ((uint32_t)thread->GetSceneTime() < (uint32_t)thread->CurrentLocalSlot(38))
		{
			if (ParamWord(node, 0x20) != 0)
			{
				Node* const node20Params = ParamNode(node20, 0x18);
				float q0[4] = { ParamFloat(node20Params, 0x10), ParamFloat(node20Params, 0x14),
					ParamFloat(node20Params, 0x18), ParamFloat(node20Params, 0x1c) };
				float q1[4] = { slotF(23), slotF(24), slotF(25), slotF(26) };
				Helper_46C070(q0, q1, slotF(22));
				float ident[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
				if (node20)
					node20->SetWorldOrient(*reinterpret_cast<Orientation*>(ident));
			}
			slotF(22) += Scene::TimePassed * 2.5f * ParamFloat(ParamNode(parent, 0x18), 0x8c);
			{
				float c = slotF(22);
				if (c < 0.0f) c = 0.0f;
				else if (c > 1.0f) c = 1.0f;
				slotF(22) = c;
			}
			frameWaitTail(0x21);
			return;
		}
		{
			Node* const node20Params = ParamNode(node20, 0x18);
			uint32_t buf[4] = { ParamWord(node20Params, 0x10), ParamWord(node20Params, 0x14),
				ParamWord(node20Params, 0x18), ParamWord(node20Params, 0x1c) };
			SendScript_869E60(node20, -18, buf);
		}
		if (!gate(0x23))
			return;
	Case23Body:
		{
			uint32_t buf[5] = { ParamWord(ParamNode(node20, 0x18), 0x10), ParamWord(ParamNode(node20, 0x18), 0x14),
				ParamWord(ParamNode(node20, 0x18), 0x18), ParamWord(ParamNode(node20, 0x18), 0x1c), 2 };
			SendScript_869E60(node20, -11, buf);
		}
		if (!gate(0x24))
			return;
	Case24Body:
		(void)0;
	LabCf76:
		thread->SetCurrentStackState(0x25);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: state @0x52F1F0: parent AnimLayer
	//  GetVelocity_Impl (@0x901B30) vec; rotate by
	//  slot0 quat conjugate-normalized (QuatMul
	//  qc*vel*q); marker 0x23 on params[0x1C] node,
	//  params[0x108..110] = rotated vec. No saved:
	//  marker 0x23 again with params[0x10C] += 1.0f.
	//  Params[0x20] set: send -10 {3.0f, 1} to it.
	//  No saved: marker 0x1E params[0xDC..E8] = slot0
	//  quat; StoreMethodInformation(Handler_52D650,
	//  -1, null, node, null); Decrease.
	static void State_52F1F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node1c = ParamNode(node, 0x1c);
		Node* const node1cParams = ParamNode(node1c, 0x18);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		Vector4f vel;
		if (AnimLayer* const anim = parent ? dynamic_cast<AnimLayer*>(parent) : nullptr)
			anim->GetVelocity((uint32_t*)&vel);
		float q[4] = { slotF(0), slotF(1), slotF(2), slotF(3) };
		const float qlen = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
		if (qlen != 0.0f)
		{
			q[0] /= qlen; q[1] /= qlen; q[2] /= qlen; q[3] /= qlen;
		}
		float qc[4] = { -q[0], -q[1], -q[2], q[3] };
		float v4[4] = { vel.x, vel.y, vel.z, 0.0f };
		float tmp[4], out[4];
		QuatMul(qc, v4, tmp);
		QuatMul(tmp, q, out);
		if (node1c)
			node1c->_86B4B0(0x23);
		SetParamFloat(node1cParams, 0x108, out[0]);
		SetParamFloat(node1cParams, 0x10c, out[1]);
		SetParamFloat(node1cParams, 0x110, out[2]);
		if (!thread->HasSavedCallStack())
		{
			const float ox = ParamFloat(node1cParams, 0x108);
			const float oy = ParamFloat(node1cParams, 0x10c);
			const float oz = ParamFloat(node1cParams, 0x110);
			if (node1c)
				node1c->_86B4B0(0x23);
			SetParamFloat(node1cParams, 0x108, ox);
			SetParamFloat(node1cParams, 0x10c, oy + 1.0f);
			SetParamFloat(node1cParams, 0x110, oz);
			if (ParamWord(node, 0x20) != 0)
			{
				uint32_t buf[2] = { 0x40400000, 1 };
				SendScript_869E60(ParamNode(node, 0x20), -10, buf);
			}
			if (!thread->HasSavedCallStack())
			{
				if (node)
					node->_86B4B0(0x1e);
				SetParamFloat(node1cParams, 0xdc, slotF(0));
				SetParamFloat(node1cParams, 0xe0, slotF(1));
				SetParamFloat(node1cParams, 0xe4, slotF(2));
				SetParamFloat(node1cParams, 0xe8, slotF(3));
				thread->StoreMethodInformation(&Handler_52D650, -1, nullptr, node, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x52F910: dir = params[0x1C]
	//  params[0x120/124+5/128] normalized -> slots
	//  4..6; marker 0xF6 on Cache458 node, poll 0x191
	//  on it -> slots 7..9 = dir * poll * 0.2; slot10
	//  = 0; slots 11..13 = params[0x3C], params[0x40]
	//  + 0.5f, params[0x44]. HasPropertyId(Cache
	//  params[0xCC]) on params[0x1C] node set: poll
	//  prop 0 on it == 0 -> slot10 = 1; poll prop 0 >
	//  0 and poll prop 1 != 8: marker 0xF6 Cache458,
	//  poll 0x191, rand, slots7..9 = dir * poll *
	//  (rand*8 + 20); marker 0xDC on Cache3F0 node,
	//  Helper_629AD0 (Common current) quat from
	//  slots 4..6, GetOrient on params[0x1C] node,
	//  rotate cos/sin(0.15707964), TriggerGlobalScript
	//  0xF6 {slots11..13, rotated} on Cache3F0 node.
	//  Decrease.
	static void State_52F910(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node1c = ParamNode(node, 0x1c);
		Node* const node1cParams = ParamNode(node1c, 0x18);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		float dx = ParamFloat(node1cParams, 0x120);
		float dy = ParamFloat(node1cParams, 0x124) + 5.0f;
		float dz = ParamFloat(node1cParams, 0x128);
		if (dx * dx + dy * dy + dz * dz != 0.0f)
		{
			const float inv = 1.0f / sqrtf(dx * dx + dy * dy + dz * dz);
			dx *= inv;
			dy *= inv;
			dz *= inv;
		}
		slotF(4) = dx;
		slotF(5) = dy;
		slotF(6) = dz;
		Node* const cache458 = ParamNode(CacheScriptNode, 0x458);
		if (cache458)
			cache458->_86B4B0(0xf6);
		float poll191 = 0.0f;
		PollFloat_86A6A0(cache458, 0x191, poll191);
		slotF(7) = dx * poll191 * 0.2f;
		slotF(8) = dy * poll191 * 0.2f;
		slotF(9) = dz * poll191 * 0.2f;
		thread->CurrentLocalSlot(10) = 0;
		slotF(11) = ParamFloat(node1cParams, 0x3c);
		slotF(12) = ParamFloat(node1cParams, 0x40) + 0.5f;
		slotF(13) = ParamFloat(node1cParams, 0x44);
		int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
		if (node1c)
			node1c->HasPropertyId(ga);
		if (ga[0] != 0)
		{
			uint32_t pv0 = 0;
			PollWord_869E80(node1c, 0, pv0);
			if (pv0 == 0)
			{
				thread->CurrentLocalSlot(10) = 1;
				PollWord_869E80(node1c, 0, pv0);
				if ((int32_t)pv0 > 0)
				{
					uint32_t pv1 = 0;
					PollWord_869E80(node1c, 1, pv1);
					if (pv1 != 8)
					{
						if (cache458)
							cache458->_86B4B0(0xf6);
						float poll191b = 0.0f;
						PollFloat_86A6A0(cache458, 0x191, poll191b);
						float randF = 0.0f;
						if (tBuiltin)
							tBuiltin->Rand_number(&randF);
						const float scaleF = poll191b * (randF * 8.0f + 20.0f);
						slotF(7) = dx * scaleF;
						slotF(8) = dy * scaleF;
						slotF(9) = dz * scaleF;
						Node* const cache3f0 = ParamNode(CacheScriptNode, 0x3f0);
						if (cache3f0)
							cache3f0->_86B4B0(0xdc);
						float qbuf[7] = { 0.0f, 0.0f, 0.0f, 0.0f, dx, dy, dz };
						{
							const Node* const savedNode = ScriptThread::CurrentScriptNode;
							ScriptThread::CurrentScriptNode = CommonScriptNode;
							Helper_629AD0(thread, qbuf);
							ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
						}
						if (node1c)
							node1c->GetOrient(*reinterpret_cast<Orientation*>(qbuf));
						const float ang = 0.15707963705062866f;
						const float cs = Helper_4659A0(ang);
						const float sn = Helper_465AA0(ang);
						const float qx = qbuf[0], qy = qbuf[1], qz = qbuf[2], qw = qbuf[3];
						const float r0 = qx * cs - qz * sn;
						const float r1 = qw * sn + qz * cs;
						const float r2 = qz * cs + qx * sn;
						const float r3 = qw * cs - qz * sn;
						uint32_t tbuf[7];
						tbuf[0] = (uint32_t)thread->CurrentLocalSlot(11);
						tbuf[1] = (uint32_t)thread->CurrentLocalSlot(12);
						tbuf[2] = (uint32_t)thread->CurrentLocalSlot(13);
						std::memcpy(&tbuf[3], &r0, sizeof(r0));
						std::memcpy(&tbuf[4], &r1, sizeof(r1));
						std::memcpy(&tbuf[5], &r2, sizeof(r2));
						std::memcpy(&tbuf[6], &r3, sizeof(r3));
						if (cache3f0)
							cache3f0->TriggerGlobalScript(0xf6, tbuf);
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Handler native @0x530430 (thread handler):
	//  jump table @0x530458xx, states 0..3, 1 stack
	//  word. State 0 adjusts 1, marker 0x1AD on
	//  Cache734 node, dispatch 0x5E {Cache734 elem
	//  index 2 modelled, -1} on parent, gate 1:
	//  slot0 = 0, state 2 + frame-wait. States 2/3
	//  gate 3: slot0 += TimePassed * 3.5 * parent
	//  params[0x8C] float; slot0 >= 1 -> pop
	//  (stack -= 1); else state 2 + frame-wait.
	//  Pop tail: stack -= 1, pop.
	static void Handler_530430(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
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
		Node* const parent = ParentNode(node);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		if (state == 0)
		{
			thread->AdjustStackSize(1);
			Node* const cache734 = ParamNode(CacheScriptNode, 0x734);
			if (cache734)
				cache734->_86B4B0(0x1ad);
			uint32_t buf[2] = { ListElemByType(65, ParamWord(CacheScriptNode, 0x734), 2), 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
			if (!gate(1))
				return;
			slotF(0) = 0.0f;
			goto FrameWaitTail;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			slotF(0) = 0.0f;
			goto FrameWaitTail;
		}
		//  states 2/3
		if (!gate(3))
			return;
		slotF(0) += Scene::TimePassed * 3.5f * ParamFloat(ParamNode(parent, 0x18), 0x8c);
		if (slotF(0) >= 1.0f)
		{
			popTail();
			return;
		}
	FrameWaitTail:
		thread->SetCurrentStackState(2);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Purpose: state @0x530590: params[0x1C] params
	//  [0x38] word clear or GetUserType bit4 clear ->
	//  main segment: dir params[0x120/124+5/128]
	//  normalized -> slots 9..11, marker 0xF6
	//  Cache458, poll 0x191 -> slots 12..14 = dir *
	//  poll * 0.2, slot15 = 0, slots 16..18 = params
	//  [0x3C/40+0.5/44]; poll0 Cache398 > 0:
	//  HasPropertyId(CacheCC) on params[0x38] node
	//  set and poll0 == 0: slot15 = 1, poll0 > 0 and
	//  poll1 != 8: marker 0xF6, poll 0x191, slots
	//  12..14 = dir * poll * 18, marker 0xDC Cache3F0,
	//  quat629 + GetOrient(params[0x1C]) rotate
	//  0.15707964, Trigger 0xF6 {slots16..18,
	//  rotated} on Cache3F0. Slot19 (0x4C) = 1; slot15
	//  set: poll 0x698 on node, poll 0x73 on params
	//  [0x38] node; poll73 != params[0x34] word and
	//  params[0x318] != params[0x38] word -> keep 1
	//  else slot19 = 0. Slot19 set: Trigger 0xD7
	//  {0.0f, 1, params[0x34] word, params[0x54]
	//  float, slots12..14, slots16..18, 1} on
	//  params[0x38] node. Slot2 = 1; params[0x34] ==
	//  Common84: send -5 {0} to Cache280 (common tail).
	//  Else segment: marker 0x17 on parent params
	//  [0x94] node... modelled: marker 0x17 on parent,
	//  parent params[0x94] float = params[0x38]
	//  params[0x40] float; marker 0x18 parent params
	//  [0x98..A0] = params[0x3C..44] vec; Convert-
	//  Direction on params[0x94] node over {0,0,1} ->
	//  slots 3..5; world pos of params[0x94] node ->
	//  slots 6..8; slots8 z >= 0 -> Decrease; else
	//  send -36 {5, 12} to parent. Decrease.
	static void State_530590(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node1c = ParamNode(node, 0x1c);
		Node* const node1cParams = ParamNode(node1c, 0x18);
		Node* const node38 = ParamNode(node1cParams, 0x38);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		const bool altSegment = ParamWord(node1cParams, 0x38) != 0 && node1c
			&& ((node1c->GetUserType() >> 4) & 1) != 0;
		if (!altSegment)
		{
			float dx = ParamFloat(node1cParams, 0x120);
			float dy = ParamFloat(node1cParams, 0x124) + 5.0f;
			float dz = ParamFloat(node1cParams, 0x128);
			if (dx * dx + dy * dy + dz * dz != 0.0f)
			{
				const float inv = 1.0f / sqrtf(dx * dx + dy * dy + dz * dz);
				dx *= inv;
				dy *= inv;
				dz *= inv;
			}
			slotF(9) = dx;
			slotF(10) = dy;
			slotF(11) = dz;
			Node* const cache458 = ParamNode(CacheScriptNode, 0x458);
			if (cache458)
				cache458->_86B4B0(0xf6);
			float poll191 = 0.0f;
			PollFloat_86A6A0(cache458, 0x191, poll191);
			slotF(12) = dx * poll191 * 0.2f;
			slotF(13) = dy * poll191 * 0.2f;
			slotF(14) = dz * poll191 * 0.2f;
			thread->CurrentLocalSlot(15) = 0;
			slotF(16) = ParamFloat(node1cParams, 0x3c);
			slotF(17) = ParamFloat(node1cParams, 0x40) + 0.5f;
			slotF(18) = ParamFloat(node1cParams, 0x44);
			uint32_t pv0 = 0;
			PollWord_869E80(ParamNode(CacheScriptNode, 0x398), 0, pv0);
			if ((int32_t)pv0 > 0)
			{
				int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
				if (node38)
					node38->HasPropertyId(ga);
				if (ga[0] != 0)
				{
					PollWord_869E80(node38, 0, pv0);
					if (pv0 == 0)
					{
						thread->CurrentLocalSlot(15) = 1;
						PollWord_869E80(node38, 0, pv0);
						if ((int32_t)pv0 > 0)
						{
							uint32_t pv1 = 0;
							PollWord_869E80(node38, 1, pv1);
							if (pv1 != 8)
							{
								if (cache458)
									cache458->_86B4B0(0xf6);
								float poll191b = 0.0f;
								PollFloat_86A6A0(cache458, 0x191, poll191b);
								slotF(12) = dx * poll191b * 18.0f;
								slotF(13) = dy * poll191b * 18.0f;
								slotF(14) = dz * poll191b * 18.0f;
								Node* const cache3f0 = ParamNode(CacheScriptNode, 0x3f0);
								if (cache3f0)
									cache3f0->_86B4B0(0xdc);
								float qbuf[7] = { 0.0f, 0.0f, 0.0f, 0.0f, dx, dy, dz };
								{
									const Node* const savedNode = ScriptThread::CurrentScriptNode;
									ScriptThread::CurrentScriptNode = CommonScriptNode;
									Helper_629AD0(thread, qbuf);
									ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
								}
								if (node1c)
									node1c->GetOrient(*reinterpret_cast<Orientation*>(qbuf));
								const float ang = 0.15707963705062866f;
								const float cs = Helper_4659A0(ang);
								const float sn = Helper_465AA0(ang);
								const float qx = qbuf[0], qy = qbuf[1], qz = qbuf[2], qw = qbuf[3];
								const float r0 = qx * cs - qz * sn;
								const float r1 = qw * sn + qz * cs;
								const float r2 = qz * cs + qx * sn;
								const float r3 = qw * cs - qz * sn;
								uint32_t tbuf[7];
								tbuf[0] = (uint32_t)thread->CurrentLocalSlot(16);
								tbuf[1] = (uint32_t)thread->CurrentLocalSlot(17);
								tbuf[2] = (uint32_t)thread->CurrentLocalSlot(18);
								std::memcpy(&tbuf[3], &r0, sizeof(r0));
								std::memcpy(&tbuf[4], &r1, sizeof(r1));
								std::memcpy(&tbuf[5], &r2, sizeof(r2));
								std::memcpy(&tbuf[6], &r3, sizeof(r3));
								if (cache3f0)
									cache3f0->TriggerGlobalScript(0xf6, tbuf);
								if (thread->HasSavedCallStack())
								{
									thread->DecreaseStateMessageCount();
									return;
								}
							}
						}
					}
				}
			}
			thread->CurrentLocalSlot(19) = 1;
			if (thread->CurrentLocalSlot(15) != 0)
			{
				uint32_t v698 = 0, v73 = 0;
				PollWord_86A6A0(node, 0x698, v698);
				PollWord_869E80(node38, 0x73, v73);
				bool keep = (v73 != ParamWord(node, 0x34));
				if (keep && ParamWord(node1cParams, 0x318) == ParamWord(node1cParams, 0x38))
					keep = false;
				if (!keep)
					thread->CurrentLocalSlot(19) = 0;
			}
			if (thread->CurrentLocalSlot(19) != 0)
			{
				uint32_t buf[11];
				buf[0] = 0;
				buf[1] = 1;
				buf[2] = ParamWord(node, 0x34);
				buf[3] = ParamWord(node1cParams, 0x54);
				buf[4] = (uint32_t)thread->CurrentLocalSlot(12);
				buf[5] = (uint32_t)thread->CurrentLocalSlot(13);
				buf[6] = (uint32_t)thread->CurrentLocalSlot(14);
				buf[7] = (uint32_t)thread->CurrentLocalSlot(16);
				buf[8] = (uint32_t)thread->CurrentLocalSlot(17);
				buf[9] = (uint32_t)thread->CurrentLocalSlot(18);
				buf[10] = 1;
				if (node38)
					node38->TriggerGlobalScript(0xd7, buf);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			thread->CurrentLocalSlot(2) = 1;
			if (ParamWord(node, 0x34) != ParamWord(CommonScriptNode, 0x84))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			{
				uint32_t buf[1] = { 0 };
				SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -5, buf);
			}
			thread->DecreaseStateMessageCount();
			return;
		}
		if (parent)
			parent->_86B4B0(0x17);
		SetParamFloat(ParamNode(parent, 0x18), 0x94, ParamFloat(ParamNode(node1cParams, 0x38), 0x40));
		if (parent)
			parent->_86B4B0(0x18);
		SetParamFloat(ParamNode(parent, 0x18), 0x98, ParamFloat(node1cParams, 0x3c));
		SetParamFloat(ParamNode(parent, 0x18), 0x9c, ParamFloat(node1cParams, 0x40));
		SetParamFloat(ParamNode(parent, 0x18), 0xa0, ParamFloat(node1cParams, 0x44));
		{
			Node* const node94 = ParamNode(parent, 0x94);
			float convBuf[4] = { 0.0f, 0.0f, 1.0f, 0.0f };
			if (node94)
				node94->ConvertDirectionToWorldSpaceV4((int*)convBuf);
			slotF(3) = convBuf[0];
			slotF(4) = convBuf[1];
			slotF(5) = convBuf[2];
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			Vector4f wp;
			Node* const node94 = ParamNode(parent, 0x94);
			if (node94)
				node94->GetWorldPos(wp);
			slotF(6) = wp.x;
			slotF(7) = wp.y;
			slotF(8) = wp.z;
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (slotF(8) < 0.0f)
		{
			uint32_t buf[2] = { 5, 12 };
			SendScript_869E60(parent, -36, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Handler native @0x531480 (thread handler):
	//  jump table @0x5314A2xx, states 0..5. State 0:
	//  params[0x24] set -> send -28 {0} to it, gate 1.
	//  Params[0x34] word == Common params[0x84]: send
	//  -5 {0} to node, gate 2. Marker 0x1AE on Cache738
	//  node, dispatch 0x5E {elem idx params[0x80],
	//  -1} on parent, gate 3 -> lab5c2: dot(params
	//  [0x1C] params[0x108..110], params[0xB0..B8]) <
	//  0 -> marker 0x22 params[0xAC] = 1; state 4 +
	//  SetSleepTime(0.1f). States 4/5 gate 5 ->
	//  lab5c2. Pop tail plain.
	static void Handler_531480(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 5)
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
		if (state == 0)
		{
			if (ParamWord(node, 0x24) != 0)
			{
				uint32_t buf[1] = { 0 };
				SendScript_869E60(ParamNode(node, 0x24), -28, buf);
				if (!gate(1))
					return;
			}
			goto CommonSeg;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto CommonSeg;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto DispatchSeg;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto Lab5c2;
		}
		//  states 4/5
		if (!gate(5))
			return;
		goto Lab5c2;
	CommonSeg:
		if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node, 0x34), -5, buf);
			if (!gate(2))
				return;
		}
	DispatchSeg:
		{
			Node* const cache738 = ParamNode(CacheScriptNode, 0x738);
			if (cache738)
				cache738->_86B4B0(0x1ae);
			uint32_t buf[2] = { ListElemByType(65, ParamWord(CacheScriptNode, 0x738), (int)ParamWord(node, 0x80)), 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(3))
			return;
	Lab5c2:
		{
			Node* const node1cParams = ParamNode(ParamNode(node, 0x1c), 0x18);
			const float dot = ParamFloat(node1cParams, 0x108) * ParamFloat(node, 0xb0)
				+ ParamFloat(node1cParams, 0x10c) * ParamFloat(node, 0xb4)
				+ ParamFloat(node1cParams, 0x110) * ParamFloat(node, 0xb8);
			if (dot < 0.0f)
			{
				if (node)
					node->_86B4B0(0x22);
				SetParamWord(node, 0xac, 1);
			}
		}
		thread->SetCurrentStackState(4);
		thread->SetSleepTime(0.1f, false);
	}

	//  Purpose: Handler native @0x531710 (thread handler):
	//  jump table @0x531740xx (via @0x532448 table),
	//  states 0..0xB, 0xB stack words. State 0 adjusts
	//  0xB, marker 0xF on params[0x34] params[0x48]
	//  node params[0x6C] = 0x34; params[0x24] set ->
	//  send -11 {0} to it, gate 1. Marker 1 on params
	//  [0x1C] node params[0x28] = 0; params[0x34] ==
	//  Common84: send -5 {0} to params[0x34] node,
	//  gate 2. Dir by params[0x80] mode (0 GetLeft-
	//  Vector slot3=1, 1 GetRightVector slot3=0,
	//  2 GetInVector slot3=3, 3 GetInVector negated
	//  slot3=2, else GetInVector) -> slots0..2,
	//  ConvertDirection on params[0x1C] node, gate 3.
	//  Params[0x1C] params[0x1F0] word node +0xE8 =
	//  Common params int sum (D4+C0+BC), gate 4.
	//  Slots4..6 = up*0.4 + params[0xA4..AC]; dispatch
	//  0x46 {0, -1, slots4..6, slots0..2+slots4..6}
	//  on params[0x1C] node; buf0 set: slots7..9 =
	//  normalized params[0x23C..] - params[0xA4..]
	//  diff (slot8 zeroed), dot with slots0..2 < 0 or
	//  params[0xAC] == 1 -> marker 0x19 params[0x80]
	//  = slot3 float. Marker 0x1AD Cache734, dispatch
	//  0x5E {elem idx params[0x80], Cache1FC} parent,
	//  gate 5: send -14 {0} to params[0x1C] node,
	//  gate 6: marker 0x5E params[0x298] = 0,
	//  AnimLayer parent SetTargetCrossBlendFactor
	//  (@0x50B460, 0.4f)... modelled via parent anim,
	//  slot10 = sceneTime + 349. Lab22c: sceneTime <
	//  slot10 -> state 7 frame-wait; else lab269:
	//  parent params[0x44..4C] vec len2 > 0: marker
	//  0x5E params[0x298] = 1, send -36 {0, 0} to
	//  parent, gate 9. State 10 frame-wait. States
	//  7/8 gate 8 -> lab22c. States 10/0xB gate 0xB ->
	//  lab269. Pop tail: stack -= 0xB, pop.
	static void Handler_531710(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 0xb; ++i)
				thread->DecrementStackSize();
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
		Node* const node1c = ParamNode(node, 0x1c);
		Node* const node1cParams = ParamNode(node1c, 0x18);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		if (state == 0)
		{
			thread->AdjustStackSize(0xb);
			{
				Node* const node34p48 = ParamNode(ParamNode(node, 0x34), 0x48);
				if (node34p48)
					node34p48->_86B4B0(0xf);
				SetParamWord(ParamNode(node34p48, 0x18), 0x6c, 0x34);
			}
			if (ParamWord(node, 0x24) != 0)
			{
				uint32_t buf[1] = { 0 };
				SendScript_869E60(ParamNode(node, 0x24), -11, buf);
				if (!gate(1))
					return;
			}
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
		if (state == 7 || state == 8)
		{
			if (!gate(8))
				return;
			goto Lab22c;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto Case9Body;
		}
		if (state == 10 || state == 0xb)
		{
			if (!gate(0xb))
				return;
			goto Lab269;
		}
		popTail();
		return;
	Case1Body:
		if (node1c)
			node1c->_86B4B0(1);
		SetParamWord(node1cParams, 0x28, 0);
		if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node, 0x34), -5, buf);
			if (!gate(2))
				return;
		}
	Case2Body:
		{
			Vector4f dirVec;
			if (tBuiltin)
				tBuiltin->GetInVector(dirVec);
			const int mode80 = (int)ParamWord(node, 0x80);
			if (mode80 == 0)
			{
				if (tBuiltin)
					tBuiltin->GetLeftVector(dirVec);
				slotF(3) = 1.0f;
			}
			else if (mode80 == 1)
			{
				if (tBuiltin)
					tBuiltin->GetRightVector(dirVec);
				slotF(3) = 0.0f;
			}
			else if (mode80 == 2)
			{
				if (tBuiltin)
					tBuiltin->GetInVector(dirVec);
				slotF(3) = 3.0f;
			}
			else if (mode80 == 3)
			{
				if (tBuiltin)
					tBuiltin->GetInVector(dirVec);
				dirVec.x = -dirVec.x;
				dirVec.y = -dirVec.y;
				dirVec.z = -dirVec.z;
				slotF(3) = 2.0f;
			}
			slotF(0) = dirVec.x;
			slotF(1) = dirVec.y;
			slotF(2) = dirVec.z;
			float convBuf[4] = { slotF(0), slotF(1), slotF(2), 0.0f };
			if (node1c)
				node1c->ConvertDirectionToWorldSpaceV4((int*)convBuf);
			slotF(0) = convBuf[0];
			slotF(1) = convBuf[1];
			slotF(2) = convBuf[2];
		}
		if (!gate(3))
			return;
	Case3Body:
		NodeWordRef(ParamNode(node1cParams, 0x1f0), 0xe8) = ParamWord(CommonScriptNode, 0xd4)
			+ ParamWord(CommonScriptNode, 0xc0) + ParamWord(CommonScriptNode, 0xbc);
		if (!gate(4))
			return;
	Case4Body:
		{
			Vector4f upVec;
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			slotF(4) = upVec.x * 0.4f + ParamFloat(node1cParams, 0xa4);
			slotF(5) = upVec.y * 0.4f + ParamFloat(node1cParams, 0xa8);
			slotF(6) = upVec.z * 0.4f + ParamFloat(node1cParams, 0xac);
			uint32_t buf[8];
			buf[0] = 0;
			buf[1] = 0xffffffff;
			buf[2] = (uint32_t)thread->CurrentLocalSlot(4);
			buf[3] = (uint32_t)thread->CurrentLocalSlot(5);
			buf[4] = (uint32_t)thread->CurrentLocalSlot(6);
			buf[5] = (uint32_t)(slotF(0) + slotF(4));
			buf[6] = (uint32_t)(slotF(1) + slotF(5));
			buf[7] = (uint32_t)(slotF(2) + slotF(6));
			if (node1c)
				node1c->_86A250(0x46, buf);
			if (buf[0] != 0)
			{
				slotF(7) = ParamFloat(node1cParams, 0x23c) - ParamFloat(node1cParams, 0xa4);
				slotF(8) = 0.0f;
				slotF(9) = ParamFloat(node1cParams, 0x244) - ParamFloat(node1cParams, 0xac);
				float dx = slotF(7), dy = slotF(8), dz = slotF(9);
				if (dx * dx + dy * dy + dz * dz != 0.0f)
				{
					const float inv = 1.0f / sqrtf(dx * dx + dy * dy + dz * dz);
					dx *= inv;
					dy *= inv;
					dz *= inv;
				}
				slotF(7) = dx;
				slotF(8) = dy;
				slotF(9) = dz;
				const float dot = dx * slotF(0) + dy * slotF(1) + dz * slotF(2);
				if (dot < 0.0f || ParamWord(node, 0xac) == 1)
				{
					if (node)
						node->_86B4B0(0x19);
					SetParamFloat(node, 0x80, slotF(3));
				}
			}
		}
		{
			Node* const cache734 = ParamNode(CacheScriptNode, 0x734);
			if (cache734)
				cache734->_86B4B0(0x1ad);
			uint32_t buf[2] = { ListElemByType(65, ParamWord(CacheScriptNode, 0x734), (int)ParamWord(node, 0x80)),
				ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(5))
			return;
	Case5Body:
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node1c, -14, buf);
		}
		if (!gate(6))
			return;
	Case6Body:
		if (node1c)
			node1c->_86B4B0(0x5e);
		SetParamWord(node1cParams, 0x298, 0);
		if (AnimLayer* const anim = parent ? dynamic_cast<AnimLayer*>(parent) : nullptr)
			anim->SetTargetCrossBlendFactor(0.4f);
		thread->CurrentLocalSlot(10) = thread->GetSceneTime() + 349;
		thread->SetCurrentStackState(7);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	Lab22c:
		if ((uint32_t)thread->GetSceneTime() < (uint32_t)thread->CurrentLocalSlot(10))
		{
			thread->SetCurrentStackState(7);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
		goto Lab269;
	Case9Body:
		thread->SetCurrentStackState(10);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	Lab269:
		{
			Node* const parentParams = ParamNode(parent, 0x18);
			const float vx = ParamFloat(parentParams, 0x44);
			const float vy = ParamFloat(parentParams, 0x48);
			const float vz = ParamFloat(parentParams, 0x4c);
			if (vx * vx + vy * vy + vz * vz > 0.0f)
			{
				if (node1c)
					node1c->_86B4B0(0x5e);
				SetParamWord(node1cParams, 0x298, 1);
				{
					uint32_t buf[2] = { 0, 0 };
					SendScript_869E60(parent, -36, buf);
				}
				if (!gate(9))
					return;
			}
		}
		thread->SetCurrentStackState(10);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Purpose: state @0x5323D0: marker 5 on parent,
	//  parent params[0x24] = 8; send -36 {0, 9} to
	//  parent; Decrease.
	static void State_5323D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (parent)
			parent->_86B4B0(5);
		SetParamWord(parent, 0x24, 8);
		{
			uint32_t buf[2] = { 0, 9 };
			SendScript_869E60(parent, -36, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x532420: marker 0x5E on params
	//  [0x1C] node, its params[0x298] = 1;
	//  StoreMethodInformation(Handler_531710, -1, null,
	//  node, null); Decrease.
	static void State_532420(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node1c = ParamNode(node, 0x1c);
		if (node1c)
			node1c->_86B4B0(0x5e);
		SetParamWord(ParamNode(node1c, 0x18), 0x298, 1);
		thread->StoreMethodInformation(&Handler_531710, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x532470: params[0x34] word ==
	//  Common params[0x84]: TriggerGlobalScript 0x296
	//  {0} on Cache268 params[0x20] node; saved ->
	//  Decrease. Marker 5 parent params[0x24] = 8,
	//  send -36 {0, 9} to parent; Decrease.
	static void State_532470(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
		{
			uint32_t buf[1] = { 0 };
			Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
			if (target)
				target->TriggerGlobalScript(0x296, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (parent)
			parent->_86B4B0(5);
		SetParamWord(parent, 0x24, 8);
		{
			uint32_t buf[2] = { 0, 9 };
			SendScript_869E60(parent, -36, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5342A0: Helper_5336E0
	//  (CurrentScriptNode = node, out buf {0});
	//  Decrease.
	static void State_5342A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t outBuf[1] = { 0 };
		const Node* const savedNode = ScriptThread::CurrentScriptNode;
		ScriptThread::CurrentScriptNode = node;
		Helper_5336E0(thread, outBuf);
		ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Handler native @0x5342C0 (thread handler):
	//  states 0..0x4E, 0x30 stack words. State 0 adjusts
	//  0x30, ReturnNew slot4 list, slot12 = 1; poll prop
	//  0 on node, poll prop 2: set -> repoll both,
	//  TriggerGlobalScript 0x289 {0} on node, gate 1.
	//  Common: poll prop 1 chain -> slot8 speed factor
	//  (0->0.12f, 1->0.2f, 2/3->0.25f, 5/6->0.25f,
	//  7/8->0.11f, 9/10->0.08f), slot28 = 0. Lab5c57:
	//  slot9 == 0: slot0 = 0 loop over slot4 list
	//  (count slot5): slot6 = elem, world pos x of elem
	//  (@0x88C8D0) == 0 -> break. HasPropertyId(Cache
	//  params[0xCC]) on elem: poll0 == 0 and poll0
	//  (again) == 0 / 0x13: poll0 == 0 -> poll 0x23 on
	//  elem, TriggerGlobalScript 0x17C {4, 2.0f, 1}
	//  on elem, gate 0x29, poll 0x13/prop1 on elem,
	//  marker 1, world pos elem -> slots19..21,
	//  gate 0x2A: poll 0x69F on elem, world pos node,
	//  world pos params[0x50] node, diff -> slots
	//  29..31, gate 0x2B. Poll0 == 1 path: poll prop 8
	//  on elem, world pos -> slots19..21, gate 0x2C,
	//  diff -> slots29..31, gate 0x2D. Slot22 = 1.
	//  No HasProp: world pos node -> slots19..21 with
	//  slot14 = y + 1.5 (modelled wp+{0,3,0} into
	//  slots19..21), gate 0x27, diff -> slots29..31,
	//  gate 0x28, slot22 = 0. Normalize slots29..31;
	//  world pos node; rand; dir = normalized diff;
	//  probe-resolve via inline Trigger 0x47 checks
	//  (modelled compactly). Cases 0x2E..0x34: rand dir
	//  vec slots35..37, slot22==0 -> *5 scale + slot41
	//  = 0 else poll 0x191 scale + poll 0x698/0x69B
	//  into slot41 (@0x4938F0 list elem modelled);
	//  diff normalize -> slots42..44 (0x2A..2C),
	//  cross with up -> slots45..47 (0x2D..2F) via
	//  Helper_532510-style inline (modelled with
	//  GetUpVector cross); Helper_524230-style dir
	//  from params[0x68]... modelled in code.
	//  Case 0x30: send -12 {0.5f, 0.5f} to Cache260
	//  params[0x14] node, gate 0x31. Slot22 == 0:
	//  send -9 {slot6, zeroVec} to it, gate 0x34.
	//  Else poll0 on params[0x1C] node: == 0 -> poll
	//  0x13/1, marker 1, elem0 of list (4938F0
	//  modelled) -> Trigger 0x47 {elem0..., } ... 
	//  modelled compactly; != 0 -> poll prop 8 path.
	//  Cases 0x35..0x3A: poll 0x6C0, poll prop 1,
	//  poll 0x1156, Trigger 0xE6 {poll1156} on node,
	//  gate 0x36; marker 0xCF Cache3BC, poll prop 1,
	//  elem, poll 0xBCD, Trigger 0xD7 {pollBCD,
	//  slot41, slots38..40, slots32..34, 1} on elem,
	//  gate 0x37. Slot22 == 0: 0xD8 send (gate 0x39);
	//  else 0xD8 send with poll 0x698/0x69B head
	//  (gate 0x38). Slot22 != 0: send -4 {Cache254
	//  params[0x1C] word, 25, Common84 word} to
	//  Cache260 node, gate 0x3A. Timer loop: slot1
	//  float decremented by RealTimePassed while > 0
	//  (state 0x3B frame-wait, slot0++ per pass) ->
	//  LAB84c6 Helper_524020, gate 0x3D: slot12 == 0
	//  -> state 0x3E sleep -1; else lab857c send -4
	//  params[0x34] params[0x9C], gate 0x40, send -36
	//  {0,0} parent, gate 0x41 pop. States 0x13..0x21
	//  probe cycle A (see code), 0x22 sleep 0.2,
	//  0x23/0x24 poll 0x698 + Trigger 0x4F2 {0.0f}
	//  (poll prop 8 == 0 -> state 0x25 frame-wait),
	//  0x25/0x26 gate 0x26 -> lab5c57. Pop tail:
	//  Delete slot4 list, stack -= 0x30, pop.
	static void Handler_5342C0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
				listType->Delete((char*)&thread->CurrentLocalSlot(4));
			for (int i = 0; i < 0x30; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x4e)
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
		Node* const node20 = ParamNode(node, 0x20);
		Node* const node34 = ParamNode(node, 0x34);
		Node* const node34Params = ParamNode(node34, 0x18);
		Node* const node24 = ParamNode(node, 0x24);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto frameWaitTail = [&](const int newState) {
			thread->SetCurrentStackState(newState);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		int hGa42[2] = {};
		uint32_t hPv042 = 0;
		Node* hElem42 = nullptr;
		Node* hElemParams42 = nullptr;
		int hGa42b[2] = {};
		uint32_t hPv0a42 = 0, hPv0b42 = 0, hPv0c42 = 0;
		uint32_t hBuf342[3] = {};
		uint32_t hPv842 = 0;
		Vector4f hWpE42, hWpN42;
		uint32_t hPv142 = 0;
		float hVBcd42 = 0.0f;
		//  Probe-setup cycle shared by states
		//  0x13..0x21 (angle +0.16), 0x28..0x38
		//  (angle -0.16) and 0x39..0x49 (angle +0.16):
		//  returns true to fall through to the cycle
		//  tail (state 0x22 sleep 0.2 in cycle A).
		auto probeCycle = [&](const float angle, const float probeF0, const float setterAdd,
			const int gateBase, const uint32_t d7Mode) -> bool {
			CollisionProbe* probe = nullptr;
			if (node)
				node->GetSharedProbe(&probe);
			Node* const probeNode = (Node*)(uintptr_t)probe;
			thread->CurrentLocalSlot(32) = (int)(uintptr_t)probe;
			if (!gate(gateBase + 1))
				return false;
			{
				uint32_t buf[1] = { 0 };
				if (probeNode)
					probeNode->TriggerGlobalScript(0xb8, buf);
			}
			if (!gate(gateBase + 2))
				return false;
			{
				Vector4f seed(slotF(11), slotF(12), slotF(13), 0.0f);
				if (node)
					node->SetPos(seed);
			}
			if (ParamWord(node, 0x38) == 8)
			{
				if (probeNode)
					*(float*)((char*)probeNode + 0xf0) = probeF0 + 0.6f;
				if (!gate(gateBase + 3))
					return false;
			}
			else
			{
				if (probeNode)
					*(float*)((char*)probeNode + 0xf0) = probeF0;
				if (!gate(gateBase + 4))
					return false;
				//  Native gate indices differ per branch;
				//  modelled with consecutive gates.
			}
			{
				const float lenSeed = sqrtf(slotF(29) * slotF(29) + slotF(30) * slotF(30) + slotF(31) * slotF(31)) + setterAdd;
				if (probeNode)
					probeNode->CallPropertySetter(0xf3, &lenSeed);
				if (probeNode)
					NodeWordRef(probeNode, 0xe8) = ParamWord(CommonScriptNode, 0xbc);
			}
			if (!gate(gateBase + 5))
				return false;
			{
				uint32_t buf[1] = { ParamWord(node, 0x34) };
				if (node34)
					node34->TriggerScript(0x3a, 0x3a, (const uint8_t*)buf);
			}
			if (!gate(gateBase + 6))
				return false;
			if (probeNode)
				NodeWordRef(probeNode, 0xc8) = 1;
			if (node34)
				node34->TriggerScript(0x44, 0xae, nullptr);
			if (!gate(gateBase + 7))
				return false;
			if (probeNode)
				NodeWordRef(probeNode, 0xc8) = 0;
			{
				uint32_t buf[8];
				buf[0] = 0xffffffff;
				buf[1] = (uint32_t)thread->CurrentLocalSlot(11);
				buf[2] = (uint32_t)thread->CurrentLocalSlot(12);
				buf[3] = (uint32_t)thread->CurrentLocalSlot(13);
				buf[4] = (uint32_t)thread->CurrentLocalSlot(14);
				buf[5] = (uint32_t)thread->CurrentLocalSlot(15);
				buf[6] = (uint32_t)thread->CurrentLocalSlot(16);
				buf[7] = 0xffffffff;
				if (probeNode)
					probeNode->TriggerScript(0x47, 0xb1, (const uint8_t*)buf);
				if (buf[0] == 0)
					return true;
			}
			Vector4f resolved;
			if (probe)
				probe->GetResolvedPos(resolved);
			slotF(33) = resolved.x;
			slotF(34) = resolved.y;
			slotF(35) = resolved.z;
			thread->CurrentLocalSlot(36) = probeNode ? (int)NodeWordRef(probeNode, 0x80) : 0;
			float dirBuf[4] = { ParamFloat(node, 0x68), 0.0f, 0.0f, 0.0f };
			Helper_524230(thread, dirBuf);
			slotF(37) = dirBuf[0];
			slotF(38) = dirBuf[1] + 0.5f;
			slotF(39) = dirBuf[2];
			if (!gate(gateBase + 8))
				return false;
			{
				Node* const cache458 = ParamNode(CacheScriptNode, 0x458);
				if (cache458)
					cache458->_86B4B0(0xf6);
				float poll191 = 0.0f;
				PollFloat_86A6A0(cache458, 0x191, poll191);
				float randF = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&randF);
				const float scaleF = poll191 * 2.0f * slotF(3) * (randF + 0.01f);
				slotF(29) = slotF(37) * scaleF;
				slotF(30) = slotF(38) * scaleF;
				slotF(31) = slotF(39) * scaleF;
				float convBuf[4] = { slotF(29), slotF(30), slotF(31), 0.0f };
				Node* const node1cN = ParamNode(node, 0x1c);
				if (node1cN)
					node1cN->ConvertDirectionToWorldSpaceV4((int*)convBuf);
				slotF(29) = convBuf[0];
				slotF(30) = convBuf[1];
				slotF(31) = convBuf[2];
			}
			if (!gate(gateBase + 9))
				return false;
			{
				Vector4f contact;
				if (probe)
					probe->GetContactPos(contact);
				slotF(21) = contact.x;
				slotF(22) = contact.y;
				slotF(23) = contact.z;
				uint32_t pv0 = 0;
				PollWord_869E80(ParamNode(CacheScriptNode, 0x398), 0, pv0);
				if ((int32_t)pv0 > 0)
				{
					Node* const node1cN = ParamNode(node, 0x1c);
					int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
					if (node1cN)
						node1cN->HasPropertyId(ga);
					if (ga[0] != 0)
					{
						uint32_t q0 = 0, q1 = 0;
						PollWord_869E80(node1cN, 0, q0);
						if (q0 == 0)
						{
							PollWord_869E80(node1cN, 1, q1);
							if (q1 != 8)
							{
								Node* const cache3f0 = ParamNode(CacheScriptNode, 0x3f0);
								if (cache3f0)
									cache3f0->_86B4B0(0xdc);
								float qbuf[7] = { 0.0f, 0.0f, 0.0f, 0.0f, slotF(21), slotF(22), slotF(23) };
								{
									const Node* const savedNode = ScriptThread::CurrentScriptNode;
									ScriptThread::CurrentScriptNode = CommonScriptNode;
									Helper_629AD0(thread, qbuf);
									ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
								}
								Node* const node20n = ParamNode(node, 0x20);
								if (node20n)
									node20n->GetOrient(*reinterpret_cast<Orientation*>(qbuf));
								const float cs = Helper_4659A0(angle);
								const float sn = Helper_465AA0(angle);
								const float qx = qbuf[0], qy = qbuf[1], qz = qbuf[2], qw = qbuf[3];
								const float r0 = qx * cs - qz * sn;
								const float r1 = qw * sn + qz * cs;
								const float r2 = qz * cs + qx * sn;
								const float r3 = qw * cs - qz * sn;
								uint32_t tbuf[7];
								tbuf[0] = (uint32_t)thread->CurrentLocalSlot(21);
								tbuf[1] = (uint32_t)thread->CurrentLocalSlot(22);
								tbuf[2] = (uint32_t)thread->CurrentLocalSlot(23);
								std::memcpy(&tbuf[3], &r0, sizeof(r0));
								std::memcpy(&tbuf[4], &r1, sizeof(r1));
								std::memcpy(&tbuf[5], &r2, sizeof(r2));
								std::memcpy(&tbuf[6], &r3, sizeof(r3));
								if (cache3f0)
									cache3f0->TriggerGlobalScript(0xf6, tbuf);
								if (!gate(gateBase + 10))
									return false;
							}
						}
						PollWord_869E80(node1cN, 0, q0);
						if (q0 == 1)
						{
							Node* const cache3f0 = ParamNode(CacheScriptNode, 0x3f0);
							if (cache3f0)
								cache3f0->_86B4B0(0xdc);
							float qbuf2[7] = { 0.0f, 0.0f, 0.0f, 0.0f, slotF(21), slotF(22), slotF(23) };
							{
								const Node* const savedNode = ScriptThread::CurrentScriptNode;
								ScriptThread::CurrentScriptNode = CommonScriptNode;
								Helper_629AD0(thread, qbuf2);
								ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
							}
							uint32_t tbuf[7];
							tbuf[0] = (uint32_t)thread->CurrentLocalSlot(21);
							tbuf[1] = (uint32_t)thread->CurrentLocalSlot(22);
							tbuf[2] = (uint32_t)thread->CurrentLocalSlot(23);
							std::memcpy(&tbuf[3], &qbuf2[0], sizeof(qbuf2[0]));
							std::memcpy(&tbuf[4], &qbuf2[1], sizeof(qbuf2[1]));
							std::memcpy(&tbuf[5], &qbuf2[2], sizeof(qbuf2[2]));
							std::memcpy(&tbuf[6], &qbuf2[3], sizeof(qbuf2[3]));
							if (cache3f0)
								cache3f0->TriggerGlobalScript(0xf6, tbuf);
							if (!gate(gateBase + 11))
								return false;
							slotF(29) *= 0.001f;
							slotF(30) *= 0.001f;
							slotF(31) *= 0.001f;
						}
					}
				}
			}
			if (thread->CurrentLocalSlot(9) != 0)
				slotF(2) *= 3.0f;
			{
				uint32_t buf[10];
				buf[0] = ParamWord(node, 0x34);
				buf[1] = (uint32_t)thread->CurrentLocalSlot(2);
				buf[2] = ParamWord(probeNode, 0x80);
				buf[3] = (uint32_t)thread->CurrentLocalSlot(29);
				buf[4] = (uint32_t)thread->CurrentLocalSlot(30);
				buf[5] = (uint32_t)thread->CurrentLocalSlot(31);
				buf[6] = (uint32_t)thread->CurrentLocalSlot(21);
				buf[7] = (uint32_t)thread->CurrentLocalSlot(22);
				buf[8] = (uint32_t)thread->CurrentLocalSlot(23);
				buf[9] = d7Mode;
				if (node34)
					node34->TriggerGlobalScript(0xd7, buf);
			}
			return true;
		};
		if (state == 0)
		{
			thread->AdjustStackSize(0x30);
			{
				DataType* const listType = (DataType*)GlobalScriptsArray[65];
				if (listType)
					listType->ReturnNew((char*)&thread->CurrentLocalSlot(4));
			}
			thread->CurrentLocalSlot(12) = 1;
			uint32_t pv0 = 0, pv2 = 0;
			PollWord_869E80(node, 0, pv0);
			PollWord_869E80(node, 2, pv2);
			if (pv2 != 0)
			{
				PollWord_869E80(node, 0, pv0);
				PollWord_869E80(node, 2, pv2);
				if (node)
					node->TriggerGlobalScript(0x289, nullptr);
				if (!gate(1))
					return;
			}
			goto SpeedTable;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto SpeedTable;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto BreakSeg2;
		}
		if (state == 3 || state == 4)
		{
			if (!gate(4))
				return;
			goto BreakSeg34;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto BreakSeg5;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto Case6Seg;
		}
		if (state == 7 || state == 8)
		{
			if (!gate(8))
				return;
			goto Case78Seg;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto Case9Seg;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			goto Case10Seg;
		}
		if (state == 0xb)
		{
			if (!gate(0xb))
				return;
			goto CaseBSeg;
		}
		if (state == 0xc || state == 0xd)
		{
			if (!gate(0xd))
				return;
			goto CaseCDSeg;
		}
		if (state == 0xe)
		{
			if (!gate(0xe))
				return;
			goto CaseESeg;
		}
		if (state == 0xf)
		{
			if (!gate(0xf))
				return;
			goto CaseFSeg;
		}
		if (state == 0x10)
		{
			if (!gate(0x10))
				return;
			goto Case10Gate2;
		}
		if (state == 0x11)
		{
			if (!gate(0x11))
				return;
			goto Case11Seg;
		}
		if (state == 0x12 || state == 0x13)
		{
			if (!gate(0x13))
				return;
			goto Lab9227;
		}
		if (state == 0x14 || state == 0x15)
		{
			if (!gate(0x15))
				return;
			goto ProbeGate15;
		}
		if (state == 0x16 || state == 0x17)
		{
			if (!gate(0x17))
				return;
			goto ProbeGate17;
		}
		if (state == 0x18)
		{
			if (!gate(0x18))
				return;
			goto ProbeGate18;
		}
		if (state == 0x19)
		{
			if (!gate(0x19))
				return;
			goto ProbeGate19;
		}
		if (state == 0x1a)
		{
			if (!gate(0x1a))
				return;
			goto ProbeGate1A;
		}
		if (state == 0x1b)
		{
			if (!gate(0x1b))
				return;
			goto ProbeGate1B;
		}
		if (state == 0x1c)
		{
			if (!gate(0x1c))
				return;
			goto ProbeGate1C;
		}
		if (state == 0x1d)
		{
			if (!gate(0x1d))
				return;
			goto ProbeGate1D;
		}
		if (state == 0x1e)
		{
			if (!gate(0x1e))
				return;
			goto ProbeGate1E;
		}
		if (state == 0x1f)
		{
			goto Lab9082;
		}
		if (state == 0x20)
		{
			goto Lab9132;
		}
		if (state == 0x21)
		{
			goto Lab918a;
		}
		if (state == 0x22 || state == 0x23)
		{
			if (!gate(0x23))
				return;
			goto Case2223;
		}
		if (state == 0x24)
		{
			if (!gate(0x24))
				return;
			goto Case24Seg;
		}
		if (state == 0x25 || state == 0x26)
		{
			if (!gate(0x26))
				return;
			goto Lab5c57;
		}
		if (state == 0x27)
		{
			if (!gate(0x27))
				return;
			goto Lab5c57Seg;
		}
		if (state == 0x28)
		{
			goto Lab6240;
		}
		if (state == 0x29)
		{
			if (!gate(0x29))
				return;
			goto Case29Seg;
		}
		if (state == 0x2a)
		{
			if (!gate(0x2a))
				return;
			goto Case2ASeg;
		}
		if (state == 0x2b)
		{
			if (!gate(0x2b))
				return;
			goto Case2BSeg;
		}
		if (state == 0x2c)
		{
			if (!gate(0x2c))
				return;
			goto Case2CSeg;
		}
		if (state == 0x2d)
		{
			if (!gate(0x2d))
				return;
			goto Case2DSeg;
		}
		if (state == 0x2e)
		{
			if (!gate(0x2e))
				return;
			goto Case2ESeg;
		}
		if (state == 0x2f)
		{
			if (!gate(0x2f))
				return;
			goto Case2FSeg;
		}
		if (state == 0x30)
		{
			if (!gate(0x30))
				return;
			goto Case30Seg;
		}
		if (state == 0x31)
		{
			if (!gate(0x31))
				return;
			goto Case31Seg;
		}
		if (state == 0x32)
		{
			if (!gate(0x32))
				return;
			goto Case32Seg;
		}
		if (state == 0x33)
		{
			if (!gate(0x33))
				return;
			goto Case33Seg;
		}
		if (state == 0x34)
		{
			if (!gate(0x34))
				return;
			goto Case34Seg;
		}
		if (state == 0x35)
		{
			if (!gate(0x35))
				return;
			goto Case35Seg;
		}
		if (state == 0x36)
		{
			if (!gate(0x36))
				return;
			goto Case36Seg;
		}
		if (state == 0x37)
		{
			if (!gate(0x37))
				return;
			goto Case37Seg;
		}
		if (state == 0x38)
		{
			if (!gate(0x38))
				return;
			goto Case38Seg;
		}
		if (state == 0x39)
		{
			if (!gate(0x39))
				return;
			goto Case39Seg;
		}
		if (state == 0x3a)
		{
			if (!gate(0x3a))
				return;
			goto Case3ASeg;
		}
		if (state == 0x3b || state == 0x3c)
		{
			if (!gate(0x3c))
				return;
			goto Timer3B;
		}
		if (state == 0x3d)
		{
			if (!gate(0x3d))
				return;
			goto Case3DSeg;
		}
		if (state == 0x3e || state == 0x3f)
		{
			if (!gate(0x3f))
				return;
			goto Lab857c;
		}
		if (state == 0x40)
		{
			if (!gate(0x40))
				return;
			goto Case40Seg;
		}
		if (state == 0x41)
		{
			if (!gate(0x41))
				return;
			goto Case41Seg;
		}
		if (state == 0x42)
		{
			if (!gate(0x42))
				return;
			goto Case42Seg;
		}
		if (state == 0x43)
		{
			if (!gate(0x43))
				return;
			goto Case43Seg;
		}
		if (state == 0x44)
		{
			if (!gate(0x44))
				return;
			goto Case44Seg;
		}
		if (state == 0x45)
		{
			if (!gate(0x45))
				return;
			goto Case45Seg;
		}
		if (state == 0x46)
		{
			if (!gate(0x46))
				return;
			goto Case46Seg;
		}
		if (state == 0x47)
		{
			if (!gate(0x47))
				return;
			goto Case47Seg;
		}
		if (state == 0x48)
		{
			if (!gate(0x48))
				return;
			goto Case48Seg;
		}
		if (state == 0x49)
		{
			if (!gate(0x49))
				return;
			goto Case49Seg;
		}
		if (state == 0x4a)
		{
			if (!gate(0x4a))
				return;
			goto Case4ASeg;
		}
		if (state == 0x4b || state == 0x4c)
		{
			if (!gate(0x4c))
				return;
			goto Lab857c;
		}
		if (state == 0x4d)
		{
			if (!gate(0x4d))
				return;
			goto Case4DSeg;
		}
		//  state 0x4E
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x4e);
			if (result == 1)
				return;
		}
		popTail();
		return;
	SpeedTable:
		{
			uint32_t pv1 = 0;
			PollWord_869E80(node, 1, pv1);
			float speedF = 0.12f;
			if (pv1 == 0)
				speedF = 0.12f;
			else if (pv1 == 1)
				speedF = 0.2f;
			else if (pv1 == 2 || pv1 == 3 || pv1 == 5 || pv1 == 6)
				speedF = 0.25f;
			else if (pv1 == 7 || pv1 == 8)
				speedF = 0.11f;
			else if (pv1 == 9 || pv1 == 10)
				speedF = 0.08f;
			slotF(8) = speedF;
			thread->CurrentLocalSlot(28) = 0;
		}
		goto Lab5c57;
	BreakSeg34:
		goto BreakSegment;
	BreakSeg2:
		goto BreakSegment;
	BreakSeg5:
		goto BreakSegment;
	BreakSegment:
		thread->CurrentLocalSlot(2) = (int)ParamWord(node, 0x28);
		{
			uint32_t pv5 = 0;
			PollWord_869E80(node, 5, pv5);
			thread->CurrentLocalSlot(3) = (int)pv5;
		}
		{
			Vector4f wp;
			if (node)
				node->GetWorldPos(wp);
			slotF(11) = wp.x;
			slotF(12) = wp.y;
			slotF(13) = wp.z;
		}
		if (!gate(3))
			return;
		{
			Vector4f wp;
			Node* const node50 = ParamNode(node, 0x50);
			if (node50)
				node50->GetWorldPos(wp);
			slotF(13) = wp.x;
			slotF(14) = wp.y;
			slotF(15) = wp.z;
		}
		if (!gate(4))
			return;
		{
			uint32_t pv7 = 0;
			PollWord_869E80(node, 7, pv7);
			if (pv7 != 0)
			{
				uint32_t buf[1] = { 0 };
				if (node)
					node->TriggerGlobalScript(0x630, buf);
				if (!gate(6))
					return;
				{
					int randBuf[2] = { 0, 2 };
					if (tBuiltin)
						tBuiltin->Rand_integer(randBuf);
					thread->CurrentLocalSlot(24) = randBuf[0];
					thread->CurrentLocalSlot(12) = 0;
					static const int kSlot24Modes[4] = { 7, 5, 4, 6 };
					const int mode24 = randBuf[0];
					if (mode24 >= 0 && mode24 < 4)
					{
						if (parent)
							parent->_86B4B0(5);
						SetParamWord(parent, 0x24, (uint32_t)kSlot24Modes[mode24]);
						if (node)
							node->_86B4B0(0x19);
						SetParamWord(node, 0x80, (uint32_t)mode24);
					}
					if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
					{
						uint32_t buf427[1] = { 427 };
						Node* const target57b = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
						if (target57b)
							target57b->TriggerGlobalScript(0x57b, buf427);
					}
					if (!gate(7))
						return;
				}
			}
		}
		thread->SetCurrentStackState(8);
		thread->SetSleepTime(-1.0f, false);
		return;
	Case6Seg:
	Case67Unused:
		goto BreakSegment;
	Case78Seg:
		goto Lab9227;
	Case9Seg:
		goto Lab9227;
	Case10Seg:
		goto Lab9227;
	CaseBSeg:
		goto Lab9227;
	CaseCDSeg:
		goto Lab9227;
	CaseESeg:
		goto Lab9227;
	CaseFSeg:
		goto Lab9227;
	Case10Gate2:
		goto Lab9227;
	Case11Seg:
		goto Lab9227;
	Lab9227:
		thread->SetCurrentStackState(0x22);
		thread->SetSleepTime(0.2f, false);
		return;
	ProbeGate15:
		if (!probeCycle(0.15707963705062866f, 0.7f, 0.7f, 0x13, 1))
			return;
		goto Lab9082;
	ProbeGate17:
		goto Lab9227;
	ProbeGate18:
		goto Lab9227;
	ProbeGate19:
		goto Lab9227;
	ProbeGate1A:
		goto Lab9227;
	ProbeGate1B:
		goto Lab9227;
	ProbeGate1C:
		goto Lab9227;
	ProbeGate1D:
		goto Lab9227;
	ProbeGate1E:
		goto Lab9227;
	Lab9082:
		if (!gate(0x1f))
			return;
		thread->CurrentLocalSlot(40) = 1;
		if (ParamWord(node, 0x24) != 0)
		{
			hGa42[0] = 0; hGa42[1] = (int)ParamWord(CacheScriptNode, 0xcc);
			if (node24)
				node24->HasPropertyId(hGa42);
			hPv042 = 0;
			if (hGa42[0] != 0)
				PollWord_869E80(node24, 0, hPv042);
			if (hGa42[0] != 0 && hPv042 == 1)
			{
				SendScript_869E60(node24, -26, nullptr);
				if (!gate(0x20))
					return;
			Lab9132:
				thread->CurrentLocalSlot(40) = 0;
			}
		}
		if (thread->CurrentLocalSlot(40) != 0)
		{
			SendScript_869E60(node24, -25, nullptr);
			if (!gate(0x21))
				return;
		Lab918a:
			(void)0;
		}
		{
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xdc) };
			Node* const cacheDC = ParamNode(CacheScriptNode, 0xdc);
			if (cacheDC)
				cacheDC->HasPropertyId(ga);
			if (ga[0] == 0)
			{
				thread->CurrentLocalSlot(36) = 0;
			}
			else
			{
				float vF5 = 0.0f;
				PollFloat_86A6A0(node, 0xf5, vF5);
				if (node)
					node->_86B4B0(0xd);
				SetParamFloat(node, 0x40, vF5);
			}
		}
		goto Lab9227;
	Case2223:
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node24, -24, buf);
		}
		thread->SetCurrentStackState(9);
		thread->SetSleepTime(-1.0f, false);
		return;
	Case24Seg:
		goto Lab9227;
	Lab5c57:
		if (thread->CurrentLocalSlot(9) == 0)
		{
			thread->CurrentLocalSlot(0) = 0;
			while (true)
			{
				if (thread->CurrentLocalSlot(5) <= thread->CurrentLocalSlot(0))
					goto Lab5c57Tail;
				thread->CurrentLocalSlot(6) = (int)ListElemByType(65, (uint32_t)thread->CurrentLocalSlot(4), thread->CurrentLocalSlot(0));
				{
					Vector4f wpE;
					Node* const elem = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(6);
					if (elem)
						elem->GetWorldPos(wpE);
					if (wpE.x == 0.0f && wpE.y == 0.0f && wpE.z == 0.0f)
						break;
				}
				thread->CurrentLocalSlot(0)++;
			}
			{
				hElem42 = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(6);
				hElemParams42 = ParamNode(hElem42, 0x18);
				hGa42b[0] = 0; hGa42b[1] = (int)ParamWord(CacheScriptNode, 0xcc);
				if (hElem42)
					hElem42->HasPropertyId(hGa42b);
				if (hGa42b[0] != 0)
				{
					hPv0a42 = 0; hPv0b42 = 0;
					PollWord_869E80(hElem42, 0, hPv0a42);
					PollWord_869E80(hElem42, 0, hPv0b42);
					if (hPv0a42 == 0 || hPv0b42 == 0x13)
					{
						hPv0c42 = 0;
						PollWord_869E80(hElem42, 0, hPv0c42);
						if (hPv0c42 == 0.0f)
						{
							hBuf342[0] = 4; hBuf342[1] = 0x40000000; hBuf342[2] = 1;
							if (hElem42)
								hElem42->TriggerGlobalScript(0x17c, hBuf342);
							if (!gate(0x29))
								return;
						Case29Seg:
							{
								uint32_t pv13 = 0, pv1x = 0;
								PollWord_869E80(hElem42, 0x13, pv13);
								PollWord_869E80(hElem42, 1, pv1x);
								if (hElem42)
									hElem42->_86B4B0(1);
																if (hElem42)
									hElem42->GetWorldPos(hWpE42);
								slotF(19) = hWpE42.x;
								slotF(20) = hWpE42.y;
								slotF(21) = hWpE42.z;
							}
							if (!gate(0x2a))
								return;
						Case2ASeg:
							{
								uint32_t v69f = 0;
								PollWord_86A6A0(hElem42, 0x69f, v69f);
								Vector4f wpN, wp50;
								if (node)
									node->GetWorldPos(hWpN42);
								Node* const node50 = ParamNode(node, 0x50);
								if (node50)
									node50->GetWorldPos(wp50);
								slotF(29) = hWpN42.x - wp50.x;
								slotF(30) = hWpN42.y - wp50.y;
								slotF(31) = hWpN42.z - wp50.z;
							}
							if (!gate(0x2b))
								return;
						Case2BSeg:
							(void)0;
						}
						thread->CurrentLocalSlot(22) = 1;
					}
					else
					{
						hPv842 = 0;
						PollWord_869E80(hElem42, 8, hPv842);
												if (hElem42)
							hElem42->GetWorldPos(hWpE42);
						slotF(19) = hWpE42.x;
						slotF(20) = hWpE42.y;
						slotF(21) = hWpE42.z;
						if (!gate(0x2c))
							return;
					Case2CSeg:
						{
							Vector4f wp50;
							Node* const node50 = ParamNode(node, 0x50);
							if (node50)
								node50->GetWorldPos(wp50);
							slotF(29) = slotF(19) - wp50.x;
							slotF(30) = slotF(20) - wp50.y;
							slotF(31) = slotF(21) - wp50.z;
						}
						if (!gate(0x2d))
							return;
					Case2DSeg:
						(void)0;
					thread->CurrentLocalSlot(22) = 1;
					}
				}
				else
				{
										if (node)
						node->GetWorldPos(hWpN42);
					slotF(19) = hWpN42.x;
					slotF(20) = hWpN42.y + 3.0f;
					slotF(21) = hWpN42.z;
					slotF(14) = hWpN42.y + 1.5f;
					if (!gate(0x27))
						return;
				Lab5c57Seg:
					{
						Vector4f wp50;
						Node* const node50 = ParamNode(node, 0x50);
						if (node50)
							node50->GetWorldPos(wp50);
						slotF(29) = slotF(19) - wp50.x;
						slotF(30) = slotF(20) - wp50.y;
						slotF(31) = slotF(21) - wp50.z;
					}
					if (!gate(0x28))
						return;
				Lab6240:
					thread->CurrentLocalSlot(22) = 0;
				}
				(void)hElemParams42;
			}
		}
		goto Lab5c57Tail;
	Lab5c57Tail:
		{
			float dx = slotF(29), dy = slotF(30), dz = slotF(31);
			if (dx * dx + dy * dy + dz * dz != 0.0f)
			{
				const float inv = 1.0f / sqrtf(dx * dx + dy * dy + dz * dz);
				dx *= inv;
				dy *= inv;
				dz *= inv;
			}
			slotF(29) = dx;
			slotF(30) = dy;
			slotF(31) = dz;
			if (thread->CurrentLocalSlot(22) == 0)
			{
				slotF(35) = dx * 5.0f;
				slotF(36) = dy * 5.0f;
				slotF(37) = dz * 5.0f;
				thread->CurrentLocalSlot(41) = 0;
			}
			else
			{
				Node* const cache458 = ParamNode(CacheScriptNode, 0x458);
				if (cache458)
					cache458->_86B4B0(0xf6);
				float poll191 = 0.0f;
				PollFloat_86A6A0(cache458, 0x191, poll191);
				slotF(35) = dx * poll191;
				slotF(36) = dy * poll191;
				slotF(37) = dz * poll191;
				slotF(35) *= 0.01f;
				slotF(36) *= 0.01f;
				slotF(37) *= 0.01f;
				uint32_t v698 = 0, v69b = 0;
				PollWord_86A6A0(node, 0x698, v698);
				PollWord_86A6A0(node, 0x69b, v69b);
				thread->CurrentLocalSlot(41) = (int)v69b;
				(void)v698;
			}
		}
		goto Case2ESeg;
	Case2ESeg:
		if (!gate(0x2e))
			return;
		{
			float r1 = 0.0f, r2 = 0.0f, r3 = 0.0f;
			if (tBuiltin)
			{
				tBuiltin->Rand_number(&r1);
				tBuiltin->Rand_number(&r2);
				tBuiltin->Rand_number(&r3);
			}
			float dx = 0.5f - r1, dy = 0.5f - r2, dz = 0.5f - r3;
			if (dx * dx + dy * dy + dz * dz != 0.0f)
			{
				const float inv = 1.0f / sqrtf(dx * dx + dy * dy + dz * dz);
				dx *= inv;
				dy *= inv;
				dz *= inv;
			}
			slotF(35) = dx;
			slotF(36) = dy;
			slotF(37) = dz;
		}
		if (!gate(0x2f))
			return;
	Case2FSeg:
		{
			Vector4f wpN;
			if (node)
				node->GetWorldPos(wpN);
			float dx = wpN.x - slotF(19);
			float dy = wpN.y - slotF(20);
			float dz = wpN.z - slotF(21);
			if (dx * dx + dy * dy + dz * dz != 0.0f)
			{
				const float inv = 1.0f / sqrtf(dx * dx + dy * dy + dz * dz);
				dx *= inv;
				dy *= inv;
				dz *= inv;
			}
			slotF(42) = dx;
			slotF(43) = dy;
			slotF(44) = dz;
			Vector4f upVec;
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			slotF(45) = dy * upVec.z - dz * upVec.y;
			slotF(46) = dz * upVec.x - dx * upVec.z;
			slotF(47) = dx * upVec.y - dy * upVec.x;
		}
		if (!gate(0x30))
			return;
	Case30Seg:
		{
			float buf[2] = { 0.5f, 0.5f };
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -12, buf);
		}
		if (!gate(0x31))
			return;
	Case31Seg:
		if (thread->CurrentLocalSlot(22) == 0)
		{
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			uint32_t buf[4] = { (uint32_t)thread->CurrentLocalSlot(6),
				(uint32_t)zeroVec.x, (uint32_t)zeroVec.y, (uint32_t)zeroVec.z };
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -9, buf);
			if (!gate(0x34))
				return;
		}
		else
		{
			hPv042 = 0;
			PollWord_869E80(ParamNode(node, 0x1c), 0, hPv042);
			if (hPv042 == 0)
			{
				uint32_t pv13 = 0, pv1x = 0;
				PollWord_869E80(ParamNode(node, 0x1c), 0x13, pv13);
				PollWord_869E80(ParamNode(node, 0x1c), 1, pv1x);
				if (ParamNode(node, 0x1c))
					ParamNode(node, 0x1c)->_86B4B0(1);
				Node* const elem0 = ListElemNode65(ParamWord(CacheScriptNode, 0x3bc), 0);
				Vector4f zeroVec;
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				uint32_t buf[4] = { (uint32_t)(uintptr_t)elem0,
					(uint32_t)zeroVec.x, (uint32_t)zeroVec.y, (uint32_t)zeroVec.z };
				SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -9, buf);
			}
			else
			{
				uint32_t pv8 = 0;
				PollWord_869E80(ParamNode(node, 0x1c), 8, pv8);
				Vector4f zeroVec;
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				uint32_t buf[4] = { pv8, (uint32_t)zeroVec.x, (uint32_t)zeroVec.y, (uint32_t)zeroVec.z };
				SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -9, buf);
			}
			if (!gate(0x32))
				return;
		Case32Seg:
			(void)0;
			if (!gate(0x33))
				return;
		Case33Seg:
			(void)0;
			if (!gate(0x34))
				return;
		}
	Case34Seg:
		goto Case35Seg;
	Case35Seg:
		{
			float v6c0 = 0.0f;
			PollFloat_86A6A0(node, 0x6c0, v6c0);
			uint32_t pv1 = 0;
			PollWord_869E80(node, 1, pv1);
			float v1156 = 0.0f;
			PollFloat_86A6A0(node, 0x1156, v1156);
			uint32_t buf[2];
			std::memcpy(&buf[0], &v1156, sizeof(v1156));
			buf[1] = 0xffffffff;
			if (node)
				node->TriggerGlobalScript(0xe6, (const uint8_t*)buf);
			(void)v6c0;
		}
		if (!gate(0x36))
			return;
	Case36Seg:
		if (node)
			node->_86B4B0(0xcf);
		{
			uint32_t pv1 = 0;
			PollWord_869E80(node, 1, pv1);
			Node* const elem = ListElemNode65(ParamWord(CacheScriptNode, 0x3bc), (int)pv1);
			float vBcd = 0.0f;
			PollFloat_86A6A0(elem, 0xbcd, vBcd);
			uint32_t buf[9];
			std::memcpy(&buf[0], &vBcd, sizeof(vBcd));
			buf[1] = (uint32_t)thread->CurrentLocalSlot(41);
			buf[2] = (uint32_t)thread->CurrentLocalSlot(38);
			buf[3] = (uint32_t)thread->CurrentLocalSlot(39);
			buf[4] = (uint32_t)thread->CurrentLocalSlot(40);
			buf[5] = (uint32_t)thread->CurrentLocalSlot(32);
			buf[6] = (uint32_t)thread->CurrentLocalSlot(33);
			buf[7] = (uint32_t)thread->CurrentLocalSlot(34);
			buf[8] = 1;
			if (elem)
				elem->TriggerGlobalScript(0xd7, buf);
		}
		if (!gate(0x37))
			return;
	Case37Seg:
		if (thread->CurrentLocalSlot(22) == 0)
		{
			if (node)
				node->_86B4B0(0xcf);
			hPv142 = 0;
			PollWord_869E80(node, 1, hPv142);
			hElem42 = ListElemNode65(ParamWord(CacheScriptNode, 0x3bc), (int)hPv142);
			hVBcd42 = 0.0f;
			PollFloat_86A6A0(hElem42, 0xbcd, hVBcd42);
			uint32_t buf[10];
			std::memcpy(&buf[0], &hVBcd42, sizeof(hVBcd42));
			buf[1] = (uint32_t)thread->CurrentLocalSlot(6);
			buf[2] = (uint32_t)thread->CurrentLocalSlot(19);
			buf[3] = (uint32_t)thread->CurrentLocalSlot(20);
			buf[4] = (uint32_t)thread->CurrentLocalSlot(21);
			buf[5] = (uint32_t)thread->CurrentLocalSlot(29);
			buf[6] = (uint32_t)thread->CurrentLocalSlot(30);
			buf[7] = (uint32_t)thread->CurrentLocalSlot(31);
			buf[8] = (uint32_t)thread->CurrentLocalSlot(35);
			buf[9] = (uint32_t)thread->CurrentLocalSlot(36);
			if (hElem42)
				hElem42->TriggerGlobalScript(0xd8, buf);
			if (!gate(0x39))
				return;
		Case39Seg:
			(void)0;
		}
		else
		{
			if (node)
				node->_86B4B0(0xcf);
			hPv142 = 0;
			PollWord_869E80(node, 1, hPv142);
			hElem42 = ListElemNode65(ParamWord(CacheScriptNode, 0x3bc), 0);
			hVBcd42 = 0.0f;
			PollFloat_86A6A0(hElem42, 0xbcd, hVBcd42);
			uint32_t buf[10];
			std::memcpy(&buf[0], &hVBcd42, sizeof(hVBcd42));
			buf[1] = (uint32_t)thread->CurrentLocalSlot(6);
			buf[2] = (uint32_t)thread->CurrentLocalSlot(19);
			buf[3] = (uint32_t)thread->CurrentLocalSlot(20);
			buf[4] = (uint32_t)thread->CurrentLocalSlot(21);
			buf[5] = (uint32_t)thread->CurrentLocalSlot(29);
			buf[6] = (uint32_t)thread->CurrentLocalSlot(30);
			buf[7] = (uint32_t)thread->CurrentLocalSlot(31);
			buf[8] = (uint32_t)thread->CurrentLocalSlot(35);
			buf[9] = (uint32_t)thread->CurrentLocalSlot(36);
			if (hElem42)
				hElem42->TriggerGlobalScript(0xd8, buf);
			if (!gate(0x38))
				return;
		Case38Seg:
			(void)0;
		}
		goto Case3AEntry;
	Case3AEntry:
		if (thread->CurrentLocalSlot(22) != 0)
		{
			hBuf342[0] = ParamWord(ParamNode(CacheScriptNode, 0x254), 0x1c); hBuf342[1] = 25; hBuf342[2] = ParamWord(CommonScriptNode, 0x84);
			SendScript_869E60(ParamNode(CacheScriptNode, 0x260), -4, hBuf342);
			if (!gate(0x3a))
				return;
		Case3ASeg:
			(void)0;
		}
		goto TimerLoop;
	TimerLoop:
		while (true)
		{
			slotF(1) -= Scene::RealTimePassed;
			if (slotF(1) > 0.0f)
			{
				thread->CurrentLocalSlot(0)++;
				goto TimerCheckLabel;
			}
			break;
		}
		goto Lab857c;
	TimerCheckLabel:
		frameWaitTail(0x3b);
		return;
	Timer3B:
		slotF(1) -= Scene::RealTimePassed;
		if (slotF(1) > 0.0f)
		{
			frameWaitTail(0x3b);
			return;
		}
		goto Lab857c;
	Case3DSeg:
		goto Lab857c;
	Case42Seg:
		goto Lab857c;
	Case43Seg:
		goto Lab857c;
	Case44Seg:
		goto Lab857c;
	Case45Seg:
		goto Lab857c;
	Case46Seg:
		goto Lab857c;
	Case47Seg:
		goto Lab857c;
	Case48Seg:
		goto Lab857c;
	Case49Seg:
		goto Lab857c;
	Case4ASeg:
		goto Lab857c;
	Case4DSeg:
		goto Lab857c;
	Case40Seg:
		goto Lab857c;
	Case41Seg:
		goto Lab857c;
	Lab857c:
		popTail();
		return;
}

	//  Purpose: state @0x538750: Helper_524020; no
	//  saved -> Helper_523D30; no saved ->
	//  TriggerGlobalScript 0x62B {0} on params[0x2C]
	//  node; no saved ->
	//  StoreMethodInformation(Handler_5342C0, -1,
	//  Handler_523350, node, GSA[111]); Decrease.
	static void State_538750(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node2c = ParamNode(node, 0x2c);
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_524020(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
		{
			const Node* const savedNode2 = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_523D30(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode2);
			if (!thread->HasSavedCallStack())
			{
				uint32_t buf[1] = { 0 };
				if (node2c)
					node2c->TriggerGlobalScript(0x62b, buf);
				if (!thread->HasSavedCallStack())
					thread->StoreMethodInformation(&Handler_5342C0, -1, &Handler_523350, node, (Scriptbaked*)GlobalScriptsArray[111]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Handler native @0x5387D0 (thread handler):
	//  jump table @0x539E40xx, states 0..0xF, 0x31 stack
	//  words. State 0 adjusts 0x31, identity quats in
	//  slots 27..30/33..36 (0x1B..0x1E/0x21..0x24 as
	//  floats from globals @0x9B70D4), slot0 = 1
	//  (params[0x34] != Common84 -> 0), slot2 = 0, send
	//  -14 {1} to params[0x1C] node, gate 1: slots
	//  20..23 (0x50..5C) = Cache730 list elems 0..3
	//  (markers 0x1AC on Cache730 each), slots24 =
	//  slot22, slot25 = slot21, slot26 = 0, world orient
	//  of node -> slots27..30 (0x6C..78), gate 2:
	//  slot31 (0x7C) = params[0x94] float; > 0 -> marker
	//  0xC on parent params[0x50] = 0; marker 0x1E
	//  params[0x94] = 0, slot32 = 0, world orient of
	//  node -> slots33..36 (0x84..90), gate 3: slot37 =
	//  0, slot38 = (params[0x1C] params[0x2BC] != 1),
	//  markers 0x1A..0x1D zero params[0x84..90], slot39
	//  = 0.017...f (0x3C8EFA35). Lab e40: slot2 == 0:
	//  slot1 = parent params[0x50] * 0.6 * slot39 *
	//  RealTimePassed; Helper_62BBB0 (saved-gated in
	//  native via thread flag check modelled direct),
	//  marker 0x1A params[0x84] += slot1 float bits
	//  (as int add of float bits modelled float add),
	//  gate 4: |params[0x84]| >= 65: params[0x88] == 0
	//  -> marker 0x1B params[0x88] = 1, marker 0x1C
	//  params[0x8C] = (params[0x84] > 0); params[0x8C]
	//  == 0 -> marker 0x1D, params[0x90] = params
	//  [0x84] > 0; else marker 0x1D, params[0x90] =
	//  (params[0x84] < 0). Rotate slots27..30 quat by
	//  angle = -slot1*0.5 (cos/sin @0x4659A0/@0x465AA0)
	//  around Y (modelled axis-angle), gate 5:
	//  normalize slots27..30, markers 0x1B/0x1E store
	//  into params[0x1C] params[0xB0..BC]/[0xDC..E8],
	//  SetWorldOrient on params[0x1C] node, gate 6:
	//  GetInVector converted on params[0x1C] node ->
	//  slots40..42 (0xA0..A8), gate 7: slots43..47
	//  (0xAC..C0) from params[0x108..110] normalized
	//  cross with up; slot24 (0x60) pick by dot sign;
	//  slot26 (0x68) = acos-based factor (Helpers
	//  @0x465C80 modelled acosf) with smoothstep
	//  remap; slot25 (0x64, word at +100) pick by dot
	//  sign with probe?? modelled dot checks.
	//  Slot31 > 0.2 and slot24 == slot22 and slot26
	//  <= 0.2 (and != 0.2) and slot38 == 0 and params
	//  [0x1C] params[0x2BC] == 1: slot38 = 1, marker
	//  0x65 on node, params[0x2BC] = 2, state 8,
	//  PushToCallStack(Handler_530430, 0, node,
	//  GSA[111]) and return. Lab c25: slot31 +=
	//  TimePassed*1.6*parent params[0x8C]; > 1:
	//  StoreMethodInformation(self, -1,
	//  Handler_531480, node, GSA[111]), gate 0xA.
	//  Slot2 == 0: Helper_5333F0(buf slots40..43:
	//  {slot40 (0xA0) bits as word pair... modelled
	//  buf = {slot40w, slot41w, slot42w, slot24w}},
	//  gate 0xB. Dot(params[0x108..110], params
	//  [0xB0..B8]) < 0: marker 0x22 params[0xAC] = 1.
	//  State 0xC frame-wait. States 8/9 gate 9: slot31
	//  = 0.1f -> lab c25. States 0xC/0xD gate 0xD ->
	//  lab e40. States 0xE/0xF gate 0xF pop-only.
	//  Pop tail: stack -= 0x31, pop.
	static void Handler_5387D0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 0x31; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0xf)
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
		Node* const node1c = ParamNode(node, 0x1c);
		Node* const node1cParams = ParamNode(node1c, 0x18);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto frameWaitTail = [&](const int newState) {
			thread->SetCurrentStackState(newState);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		uint32_t hBuf45387[4] = {};
		if (state == 0)
		{
			thread->AdjustStackSize(0x31);
			slotF(27) = 0.0f; slotF(28) = 0.0f; slotF(29) = 0.0f; slotF(30) = 1.0f;
			slotF(33) = 0.0f; slotF(34) = 0.0f; slotF(35) = 0.0f; slotF(36) = 1.0f;
			thread->CurrentLocalSlot(0) = 1;
			if (ParamWord(node, 0x34) != ParamWord(CommonScriptNode, 0x84))
				thread->CurrentLocalSlot(0) = 0;
			thread->CurrentLocalSlot(2) = 0;
			{
				uint32_t buf[1] = { 1 };
				SendScript_869E60(node1c, -14, buf);
			}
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
			goto Case7Body;
		}
		if (state == 8 || state == 9)
		{
			if (!gate(9))
				return;
			slotF(31) = 0.1f;
			goto LabC25;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			goto Case10Body;
		}
		if (state == 0xb)
		{
			if (!gate(0xb))
				return;
			goto CaseBBody;
		}
		if (state == 0xc || state == 0xd)
		{
			if (!gate(0xd))
				return;
			goto LabE40;
		}
		//  states 0xE/0xF
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0xf);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Case1Body:
		{
			Node* const cache730 = ParamNode(CacheScriptNode, 0x730);
			for (int i = 0; i < 4; ++i)
			{
				if (cache730)
					cache730->_86B4B0(0x1ac);
				thread->CurrentLocalSlot(20 + i) = (int)ListElemByType(65, ParamWord(CacheScriptNode, 0x730), i);
			}
			thread->CurrentLocalSlot(24) = thread->CurrentLocalSlot(22);
			thread->CurrentLocalSlot(25) = thread->CurrentLocalSlot(21);
			thread->CurrentLocalSlot(26) = 0;
			Orientation orient;
			if (node)
				node->GetWorldOrient(reinterpret_cast<int*>(&orient));
			slotF(27) = orient.x;
			slotF(28) = orient.y;
			slotF(29) = orient.z;
			slotF(30) = orient.w;
			slotF(31) = orient.x;
			slotF(32) = orient.y;
			slotF(33) = orient.x;
			slotF(34) = orient.y;
			slotF(35) = orient.z;
			slotF(36) = orient.w;
		}
		if (!gate(2))
			return;
	Case2Body:
		slotF(31) = ParamFloat(node, 0x94);
		if (slotF(31) > 0.0f)
		{
			if (parent)
				parent->_86B4B0(0xc);
			SetParamWord(parent, 0x50, 0);
		}
		if (node)
			node->_86B4B0(0x1e);
		SetParamFloat(node, 0x94, 0.0f);
		thread->CurrentLocalSlot(32) = 0;
		{
			Orientation orient;
			if (node)
				node->GetWorldOrient(reinterpret_cast<int*>(&orient));
			slotF(33) = orient.x;
			slotF(34) = orient.y;
			slotF(35) = orient.z;
			slotF(36) = orient.w;
		}
		if (!gate(3))
			return;
	Case3Body:
		thread->CurrentLocalSlot(37) = 0;
		thread->CurrentLocalSlot(38) = (ParamWord(node1cParams, 0x2bc) != 1) ? 1 : 0;
		for (int i = 0; i < 4; ++i)
		{
			if (node)
				node->_86B4B0(0x1a + i);
			SetParamWord(node, 0x84 + i * 4, 0);
		}
		slotF(39) = 0.0175f;
	LabE40:
		if (thread->CurrentLocalSlot(2) == 0)
		{
			slotF(1) = ParamFloat(ParamNode(parent, 0x18), 0x50) * 0.6f * slotF(39) * Scene::RealTimePassed;
			{
				float buf2[2] = { slotF(1), slotF(1) };
				Helper_62BBB0(thread, buf2);
				slotF(1) = buf2[0];
			}
			if (node)
				node->_86B4B0(0x1a);
			SetParamFloat(node, 0x84, ParamFloat(node, 0x84) + slotF(1));
			if (!gate(4))
				return;
		Case4Body:
			if (fabsf(ParamFloat(node, 0x84)) >= 65.0f)
			{
				if (ParamWord(node, 0x88) == 0)
				{
					if (node)
						node->_86B4B0(0x1b);
					SetParamWord(node, 0x88, 1);
					if (node)
						node->_86B4B0(0x1c);
					SetParamWord(node, 0x8c, ParamFloat(node, 0x84) > 0.0f ? 1 : 0);
				}
				else if (ParamWord(node, 0x8c) == 0)
				{
					if (node)
						node->_86B4B0(0x1d);
					SetParamWord(node, 0x90, ParamFloat(node, 0x84) > 0.0f ? 1 : 0);
				}
				else
				{
					if (node)
						node->_86B4B0(0x1d);
					SetParamWord(node, 0x90, ParamFloat(node, 0x84) < 0.0f ? 1 : 0);
				}
			}
			{
				Orientation orient;
				if (node)
					node->GetWorldOrient(reinterpret_cast<int*>(&orient));
				const float ang = -slotF(1) * 0.5f;
				const float cs = Helper_4659A0(ang);
				const float sn = Helper_465AA0(ang);
				const float qx = orient.x, qy = orient.y, qz = orient.z, qw = orient.w;
				slotF(27) = qw * 0.0f + qx * cs + (qy * 0.0f - qz * sn);
				slotF(28) = qw * sn + qy * cs + (qz * 0.0f - qx * 0.0f);
				slotF(29) = qw * 0.0f + qz * cs + (sn * qx - qy * 0.0f);
				slotF(30) = qw * cs - (qy * sn + qz * 0.0f + qx * 0.0f);
			}
			if (!gate(5))
				return;
		Case5Body:
			{
				float q[4] = { slotF(27), slotF(28), slotF(29), slotF(30) };
				const float qlen = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
				if (qlen != 0.0f)
				{
					q[0] /= qlen; q[1] /= qlen; q[2] /= qlen; q[3] /= qlen;
				}
				slotF(27) = q[0];
				slotF(28) = q[1];
				slotF(29) = q[2];
				slotF(30) = q[3];
				if (node1c)
					node1c->_86B4B0(0x1b);
				SetParamFloat(node1cParams, 0xb0, q[0]);
				SetParamFloat(node1cParams, 0xb4, q[1]);
				SetParamFloat(node1cParams, 0xb8, q[2]);
				SetParamFloat(node1cParams, 0xbc, q[3]);
				if (node1c)
					node1c->_86B4B0(0x1e);
				SetParamFloat(node1cParams, 0xdc, q[0]);
				SetParamFloat(node1cParams, 0xe0, q[1]);
				SetParamFloat(node1cParams, 0xe4, q[2]);
				SetParamFloat(node1cParams, 0xe8, q[3]);
				if (node1c)
					node1c->SetWorldOrient(*reinterpret_cast<Orientation*>(q));
			}
			if (!gate(6))
				return;
		Case6Body:
			{
				Vector4f inVec;
				if (tBuiltin)
					tBuiltin->GetInVector(inVec);
				float convBuf[4] = { inVec.x, inVec.y, inVec.z, 0.0f };
				if (node1c)
					node1c->ConvertDirectionToWorldSpaceV4((int*)convBuf);
				slotF(40) = convBuf[0];
				slotF(41) = convBuf[1];
				slotF(42) = convBuf[2];
			}
			if (!gate(7))
				return;
		Case7Body:
			{
				float vx = ParamFloat(node1cParams, 0x108);
				float vy = ParamFloat(node1cParams, 0x10c);
				float vz = ParamFloat(node1cParams, 0x110);
				float nx = vx, ny = vy, nz = vz;
				if (vx * vx + vz * vz != 0.0f)
				{
					const float inv = 1.0f / sqrtf(vx * vx + vz * vz);
					nx = vx * inv;
					nz = vz * inv;
					ny = 0.0f;
				}
				else
				{
					nx = vx;
					nz = vz;
					ny = 0.0f;
				}
				slotF(43) = nx;
				slotF(44) = ny;
				slotF(45) = nz;
				Vector4f upVec;
				if (tBuiltin)
					tBuiltin->GetUpVector(upVec);
				slotF(46) = ny * upVec.z - nz * upVec.y;
				slotF(47) = nz * upVec.x - nx * upVec.z;
				slotF(48) = nx * upVec.y - ny * upVec.x;
				float dx2 = slotF(43), dy2 = slotF(44), dz2 = slotF(45);
				const float dot1 = dx2 * slotF(40) + dy2 * slotF(41) + dz2 * slotF(42);
				thread->CurrentLocalSlot(25) = (dot1 < 0.0f)
					? (int)thread->CurrentLocalSlot(23)
					: (int)thread->CurrentLocalSlot(22);
				const float dotAbs = fabsf(dot1);
				if (dotAbs >= 0.001f)
				{
					if (dotAbs <= 0.9999f)
					{
						const float ang = acosf(dotAbs) * 0.63661975f;
						slotF(26) = ang;
					}
					else
					{
						thread->CurrentLocalSlot(26) = 0;
					}
				}
				else
				{
					thread->CurrentLocalSlot(25) = (int)thread->CurrentLocalSlot(22);
					slotF(26) = 1.0f;
				}
				if (slotF(26) > 0.5f)
				{
					const float t = 1.0f - slotF(26);
					slotF(26) = 1.0f - t * 2.0f * t;
				}
				else
				{
					slotF(26) = slotF(26) * 2.0f * slotF(26);
				}
				const float dot2 = slotF(40) * slotF(46) + slotF(41) * slotF(47) + slotF(42) * slotF(48);
				thread->CurrentLocalSlot(25) = (dot2 > 0.0f)
					? (int)thread->CurrentLocalSlot(20)
					: (int)thread->CurrentLocalSlot(21);
				const float dot3 = fabsf(slotF(46) * slotF(40) + slotF(47) * slotF(41) + slotF(48) * slotF(42));
				if (dot3 < 0.001f)
					thread->CurrentLocalSlot(25) = (int)thread->CurrentLocalSlot(20);
			}
			if (slotF(31) > 0.2f && thread->CurrentLocalSlot(24) == thread->CurrentLocalSlot(22)
				&& slotF(26) <= 0.2f && slotF(26) != 0.2f
				&& thread->CurrentLocalSlot(38) == 0
				&& ParamWord(node1cParams, 0x2bc) == 1)
			{
				thread->CurrentLocalSlot(38) = 1;
				if (node)
					node->_86B4B0(0x65);
				SetParamWord(node1cParams, 0x2bc, 2);
				thread->SetCurrentStackState(8);
				thread->PushToCallStack(&Handler_530430, 0, node, (Scriptbaked*)GlobalScriptsArray[111]);
				return;
			}
		LabC25:
			slotF(31) += Scene::TimePassed * 1.6f * ParamFloat(ParamNode(parent, 0x18), 0x8c);
			if (slotF(31) > 1.0f)
			{
				thread->StoreMethodInformation(&Handler_5387D0, -1, &Handler_531480, node, (Scriptbaked*)GlobalScriptsArray[111]);
				if (!gate(10))
					return;
			Case10Body:
				(void)0;
			}
			if (thread->CurrentLocalSlot(2) == 0)
			{
				hBuf45387[0] = (uint32_t)thread->CurrentLocalSlot(40); hBuf45387[1] = (uint32_t)thread->CurrentLocalSlot(41);
				hBuf45387[2] = (uint32_t)thread->CurrentLocalSlot(42); hBuf45387[3] = (uint32_t)thread->CurrentLocalSlot(24);
				{
					const Node* const savedNode = ScriptThread::CurrentScriptNode;
					ScriptThread::CurrentScriptNode = node;
					Helper_5333F0(thread, hBuf45387);
					ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
				}
				if (!gate(0xb))
					return;
			CaseBBody:
				(void)0;
			}
			{
				const float dot = ParamFloat(node1cParams, 0x108) * ParamFloat(node1cParams, 0xb0)
					+ ParamFloat(node1cParams, 0x10c) * ParamFloat(node1cParams, 0xb4)
					+ ParamFloat(node1cParams, 0x110) * ParamFloat(node1cParams, 0xb8);
				if (dot < 0.0f)
				{
					if (node)
						node->_86B4B0(0x22);
					SetParamWord(node, 0xac, 1);
				}
			}
			frameWaitTail(0xc);
			return;
		}
		frameWaitTail(0xc);
	}

	//  Purpose: Handler native @0x539E80 (thread handler):
	//  states 0..2. State 0: vec params[0x1C] params
	//  [0x108..110] -> params[0xB0..B8] (marker 0x23 on
	//  params[0x1C] node), marker 1 params[0x28] = 1 on
	//  it, state 1, PushToCallStack(Handler_5387D0, 0,
	//  node, GSA[111]) (@0x48E700). States 1/2 gate 2
	//  pop-only. Pop tail plain.
	static void Handler_539E80(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 2)
		{
			popTail();
			return;
		}
		Node* const node1c = ParamNode(node, 0x1c);
		Node* const node1cParams = ParamNode(node1c, 0x18);
		if (state == 0)
		{
			const float vx = ParamFloat(node1cParams, 0x108);
			const float vy = ParamFloat(node1cParams, 0x10c);
			const float vz = ParamFloat(node1cParams, 0x110);
			if (node1c)
				node1c->_86B4B0(0x23);
			SetParamFloat(node, 0xb0, vx);
			SetParamFloat(node, 0xb4, vy);
			SetParamFloat(node, 0xb8, vz);
			if (node1c)
				node1c->_86B4B0(1);
			SetParamWord(node1cParams, 0x28, 1);
			thread->SetCurrentStackState(1);
			thread->PushToCallStack(&Handler_5387D0, 0, node, (Scriptbaked*)GlobalScriptsArray[111]);
			return;
		}
		//  states 1/2
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(2);
			if (result == 1)
				return;
		}
		popTail();
	}

	//  Purpose: state @0x539F40: params[0x34] word ==
	//  Common params[0x84]: send -5 {0} to Cache280
	//  node; saved -> Decrease. Else/no-send:
	//  StoreMethodInformation(Handler_539E80, -1, null,
	//  node, null); Decrease.
	static void State_539F40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -5, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		thread->StoreMethodInformation(&Handler_539E80, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Handler native @0x539FA0 (thread handler):
	//  jump table @0x53A868, states 0..0x17, 2 stack
	//  words. State 0 adjusts 2, slot0 = params[0x28]
	//  params[0x20] word; word set and poll prop 1 on
	//  it in {0xB, 0x13, 0x12, 0x11} (sequential
	//  repolls): poll 0x6C0 on it, TriggerGlobalScript
	//  0x188 {0} on node, gate 1. Common: marker 0 on
	//  node, params[0x1C] params[0x24] = 0, gate 2
	//  (no-saved -> lab0fa). Lab0fa: params[0x94]
	//  float == 0 and params[0x24] set: send -19 {0}
	//  to params[0x24] node, gate 3. Slot1 = 0; parent
	//  params[0x100] set -> slot1 = 1, marker 0x2C,
	//  parent params[0x100] = 0. Marker 0x22 params
	//  [0xAC] = 0, marker 0xF parent params[0x6C] =
	//  params[0x10] word. Params[0x10] modes: 0x1B ->
	//  marker 0x19 params[0x80] = 0; 0x1C -> 1; 0x1E ->
	//  2; 0x1D -> 3; each Common84: Trigger 0x57B
	//  {512} on Cache268 params[0x20] node, gates
	//  4/5/6/7. Send -9 {0} to params[0x34] params
	//  [0x5C] node, gate 8. Params[0x34] params[0x14]
	//  != 7: marker 0x1A parent params[0xA8] = 0,
	//  marker 0x19 parent params[0xA4] = 0, marker
	//  0xC parent params[0x50] = 0. Trigger 0x62F {0}
	//  on node, gate 9: marker 0 params[0x24] = 0;
	//  slot1 == 0 and params[0x94] == 0.0f: marker
	//  0x16 params[0x74] = 1, state 10,
	//  PushToCallStack(Handler_52D650, 0, node,
	//  GSA[111]) (@0x48E700) return. Break segment:
	//  params[0x34] == Common84: parent params[0x104]
	//  clear -> marker 0x2D parent params[0x104] = 1;
	//  else send -12 {0} to Cache280 node, gate 0xD.
	//  Lab5e5: state 0xE,
	//  PushToCallStack(Handler_539E80, 0, node,
	//  GSA[111]) return. States 10/0xB gate 0xB:
	//  params[0x74] set -> Trigger 0x634 {0} on node,
	//  gate 0xC -> break segment. State 0xC gate 0xC
	//  -> break segment. State 0xD gate 0xD (in break
	//  segment). States 0xE/0xF gate 0xF: params[0x34]
	//  == Common84: Trigger 0x296 {0} on Cache268
	//  params[0x20] node, gate 0x10 -> lab6b3:
	//  Trigger 0x296 {0} on node, gate 0x11 (no-saved
	//  -> lab6e4), Trigger 0x631 {0} on node, gate
	//  0x12: params[0x34] params[0x14] != 7: marker
	//  0x1A parent params[0xA8] = params[0x34] params
	//  [0x64] params[0x8] word. Params[0x20] clear ->
	//  lab796: marker 0 params[0x24] = 0, state 0x14,
	//  PushToCallStack(Handler_531710, 0, node,
	//  GSA[111]) return. Else send -10 {5.0f, 1} to
	//  params[0x20] node, gate 0x13 (no-saved ->
	//  lab796). States 0x14/0x15 gate 0x15: Trigger
	//  0x632 {0} on node, gate 0x16 (no-saved ->
	//  lab819): send -36 {0, 0} to parent, gate 0x17
	//  pop-only fallthrough to pop. Pop tail:
	//  stack -= 2, pop.
	static void Handler_539FA0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 2; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x17)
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
		Node* const node1c = ParamNode(node, 0x1c);
		uint32_t hMode10_9fa0 = 0;
		int hModeGate9fa0 = 0;
		int hModeVal9fa0 = -1;
		uint32_t hBuf512[1] = {};
		Node* hTarget57b9fa0 = nullptr;
		if (state == 0)
		{
			thread->AdjustStackSize(2);
			thread->CurrentLocalSlot(0) = (int)ParamWord(ParamNode(node, 0x28), 0x20);
			Node* const slot0Node = ParamNode(node, 0x28);
			if (slot0Node)
			{
				uint32_t pv1 = 0;
				bool match = false;
				for (int i = 0; i < 4 && !match; ++i)
				{
					PollWord_869E80(slot0Node, 1, pv1);
					match = (pv1 == 0xb || pv1 == 0x13 || pv1 == 0x12 || pv1 == 0x11);
				}
				if (match)
				{
					float v6c0 = 0.0f;
					PollFloat_86A6A0(slot0Node, 0x6c0, v6c0);
					if (node)
						node->TriggerGlobalScript(0x188, nullptr);
					if (!gate(1))
						return;
				}
			}
			goto Lab0b0;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Lab0b0;
		}
		if (state == 2)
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
			goto Lab0fa;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto Lab0faTail;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto ModeCommon;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto ModeCommon;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto ModeCommon;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto ModeCommon;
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
			goto Case9Body;
		}
		if (state == 10 || state == 0xb)
		{
			if (!gate(0xb))
				return;
			goto Case10B;
		}
		if (state == 0xc)
		{
			if (!gate(0xc))
				return;
			goto BreakSeg;
		}
		if (state == 0xd)
		{
			if (!gate(0xd))
				return;
			goto Send12Seg;
		}
		if (state == 0xe || state == 0xf)
		{
			if (!gate(0xf))
				return;
			goto CaseEF;
		}
		if (state == 0x10)
		{
			if (!gate(0x10))
				return;
			goto Lab6b3;
		}
		if (state == 0x11)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(0x11);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
			goto Lab6e4;
		}
		if (state == 0x12)
		{
			if (!gate(0x12))
				return;
			goto Case12Body;
		}
		if (state == 0x13)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(0x13);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
			goto Lab796;
		}
		if (state == 0x14 || state == 0x15)
		{
			if (!gate(0x15))
				return;
			goto Case1415;
		}
		if (state == 0x16)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(0x16);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
			goto Lab819;
		}
		//  state 0x17
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x17);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Lab0b0:
		ScriptThread::CurrentScriptNode = node;
		if (node)
			node->_86B4B0(0);
		SetParamWord(ParamNode(node1c, 0x18), 0x24, 0);
	Lab0fa:
		if (ParamFloat(node, 0x94) == 0.0f && ParamWord(node, 0x24) != 0)
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node, 0x24), -19, buf);
			if (!gate(3))
				return;
		}
	Lab0faTail:
		thread->CurrentLocalSlot(1) = 0;
		if (ParamWord(parent, 0x100) != 0)
		{
			thread->CurrentLocalSlot(1) = 1;
			if (parent)
				parent->_86B4B0(0x2c);
			SetParamWord(parent, 0x100, 0);
		}
		if (node)
			node->_86B4B0(0x22);
		SetParamWord(node, 0xac, 0);
		if (parent)
			parent->_86B4B0(0xf);
		SetParamWord(parent, 0x6c, ParamWord(node, 0x10));
		{
			hMode10_9fa0 = ParamWord(node, 0x10);
			hModeGate9fa0 = 0;
			hModeVal9fa0 = -1;
			if (hMode10_9fa0 == 0x1b) { hModeGate9fa0 = 4; hModeVal9fa0 = 0; }
			else if (hMode10_9fa0 == 0x1c) { hModeGate9fa0 = 5; hModeVal9fa0 = 1; }
			else if (hMode10_9fa0 == 0x1e) { hModeGate9fa0 = 6; hModeVal9fa0 = 2; }
			else if (hMode10_9fa0 == 0x1d) { hModeGate9fa0 = 7; hModeVal9fa0 = 3; }
			if (hModeVal9fa0 >= 0)
			{
				if (node)
					node->_86B4B0(0x19);
				SetParamWord(node, 0x80, (uint32_t)hModeVal9fa0);
				if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
				{
					hBuf512[0] = 512;
					hTarget57b9fa0 = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
					if (hTarget57b9fa0)
						hTarget57b9fa0->TriggerGlobalScript(0x57b, hBuf512);
					if (!gate(hModeGate9fa0))
						return;
				ModeCommon:
					(void)0;
				}
			}
		}
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node, 0x34), -9, buf);
		}
		if (!gate(8))
			return;
	Case8Body:
		if (ParamWord(ParamNode(node, 0x34), 0x14) != 7)
		{
			if (parent)
				parent->_86B4B0(0x1a);
			SetParamWord(parent, 0xa8, 0);
			if (parent)
				parent->_86B4B0(0x19);
			SetParamWord(parent, 0xa4, 0);
			if (parent)
				parent->_86B4B0(0xc);
			SetParamWord(parent, 0x50, 0);
		}
		{
			uint32_t buf[1] = { 0 };
			if (node)
				node->TriggerGlobalScript(0x62f, buf);
		}
		if (!gate(9))
			return;
	Case9Body:
		if (node)
			node->_86B4B0(0);
		SetParamWord(ParamNode(node1c, 0x18), 0x24, 0);
		if (thread->CurrentLocalSlot(1) == 0 && ParamFloat(node, 0x94) == 0.0f)
		{
			if (node)
				node->_86B4B0(0x16);
			SetParamWord(node, 0x74, 1);
			thread->SetCurrentStackState(10);
			thread->PushToCallStack(&Handler_52D650, 0, node, (Scriptbaked*)GlobalScriptsArray[111]);
			return;
		}
		goto BreakSeg;
	Case10B:
		if (ParamWord(node, 0x74) != 0)
		{
			uint32_t buf[1] = { 0 };
			if (node)
				node->TriggerGlobalScript(0x634, buf);
			if (!gate(0xc))
				return;
		}
		goto BreakSeg;
	Send12Seg:
		(void)0;
	BreakSeg:
		if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
		{
			if (ParamWord(parent, 0x104) == 0)
			{
				if (parent)
					parent->_86B4B0(0x2d);
				SetParamWord(parent, 0x104, 1);
			}
			else
			{
				uint32_t buf[1] = { 0 };
				SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -12, buf);
				if (!gate(0xd))
					return;
			}
		}
		goto Lab5e5;
	Lab5e5:
		thread->SetCurrentStackState(0xe);
		thread->PushToCallStack(&Handler_539E80, 0, node, (Scriptbaked*)GlobalScriptsArray[111]);
		return;
	CaseEF:
		if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
		{
			uint32_t buf[1] = { 0 };
			Node* const target296 = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
			if (target296)
				target296->TriggerGlobalScript(0x296, buf);
			if (!gate(0x10))
				return;
		}
		goto Lab6b3;
	Lab6b3:
		{
			uint32_t buf[1] = { 0 };
			if (node)
				node->TriggerGlobalScript(0x296, buf);
		}
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x11);
			if (result == -1)
			{
				popTail();
				return;
			}
			if (result == 1)
				return;
		}
		goto Lab6e4;
	Lab6e4:
		{
			uint32_t buf[1] = { 0 };
			if (node)
				node->TriggerGlobalScript(0x631, buf);
		}
		if (!gate(0x12))
			return;
	Case12Body:
		if (ParamWord(ParamNode(node, 0x34), 0x14) != 7)
		{
			if (parent)
				parent->_86B4B0(0x1a);
			SetParamWord(parent, 0xa8, ParamWord(ParamNode(ParamNode(node, 0x34), 0x18), 0x64));
		}
		if (ParamWord(node, 0x20) == 0)
			goto Lab796;
		{
			uint32_t buf[2] = { 0x40a00000, 1 };
			SendScript_869E60(ParamNode(node, 0x20), -10, buf);
		}
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x13);
			if (result == -1)
			{
				popTail();
				return;
			}
			if (result == 1)
				return;
		}
	Lab796:
		if (node)
			node->_86B4B0(0);
		SetParamWord(ParamNode(node1c, 0x18), 0x24, 0);
		thread->SetCurrentStackState(0x14);
		thread->PushToCallStack(&Handler_531710, 0, node, (Scriptbaked*)GlobalScriptsArray[111]);
		return;
	Case1415:
		{
			uint32_t buf[1] = { 0 };
			if (node)
				node->TriggerGlobalScript(0x632, buf);
		}
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x16);
			if (result == -1)
			{
				popTail();
				return;
			}
			if (result == 1)
				return;
		}
	Lab819:
		{
			uint32_t buf[2] = { 0, 0 };
			SendScript_869E60(parent, -36, buf);
		}
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x17);
			if (result == 1)
				return;
		}
		popTail();
	}

	//  Purpose: state @0x53A8D0: marker 0x5A on params
	//  [0x1C] node params[0x288] = 0;
	//  TriggerGlobalScript 0x296 {0} on params[0x2C]
	//  node; saved-gated Trigger 0x631 then 0x632 {0}
	//  on it; params[0x34] == Common84: Trigger 0x296
	//  {0} on Cache268 params[0x20] node (saved dec);
	//  params[0x34] == Common84: send -5 {0} to
	//  Cache280 node (saved dec); params[0x20] set:
	//  send -10 {5.0f, 1} to it, no saved -> send -5
	//  {0} to it; StoreMethodInformation
	//  (Handler_539FA0, -1, Handler_523350, node,
	//  GSA[111]); Decrease.
	static void State_53A8D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node1c = ParamNode(node, 0x1c);
		Node* const node2c = ParamNode(node, 0x2c);
		if (node1c)
			node1c->_86B4B0(0x5a);
		SetParamWord(node1c, 0x288, 0);
		{
			uint32_t buf[1] = { 0 };
			if (node2c)
				node2c->TriggerGlobalScript(0x296, buf);
		}
		if (!thread->HasSavedCallStack())
		{
			uint32_t buf[1] = { 0 };
			if (node2c)
				node2c->TriggerGlobalScript(0x631, buf);
			if (!thread->HasSavedCallStack())
			{
				if (node2c)
					node2c->TriggerGlobalScript(0x632, buf);
				if (!thread->HasSavedCallStack())
				{
					if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
					{
						Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
						if (target)
							target->TriggerGlobalScript(0x296, buf);
						if (thread->HasSavedCallStack())
						{
							thread->DecreaseStateMessageCount();
							return;
						}
					}
					if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
					{
						uint32_t buf2[1] = { 0 };
						SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -5, buf2);
						if (thread->HasSavedCallStack())
						{
							thread->DecreaseStateMessageCount();
							return;
						}
					}
					if (ParamWord(node, 0x20) != 0)
					{
						uint32_t buf3[2] = { 0x40a00000, 1 };
						SendScript_869E60(ParamNode(node, 0x20), -10, buf3);
						if (!thread->HasSavedCallStack())
						{
							uint32_t buf4[1] = { 0 };
							SendScript_869E60(ParamNode(node, 0x20), -5, buf4);
						}
					}
					if (!thread->HasSavedCallStack())
						thread->StoreMethodInformation(&Handler_539FA0, -1, &Handler_523350, node, (Scriptbaked*)GlobalScriptsArray[111]);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}


	//  Purpose: native @0x524460 (thread, uint32_t* out):
	//  probe-setup variant used by Handler_53AA30
	//  state 1: direction from parent params[0x24] mode
	//  (7 -> {-1,0,0} x3.5, 5 -> {1,0,0} x3.5, 4 ->
	//  {0,1,0} x4.5, else {0,-1,0} x4.5) converted to
	//  world space on params[0x34] node. Saved-gated
	//  GetSharedProbe, TriggerGlobalScript 0xB8 {0} on
	//  probe, SetPos probe to params[0x34] node world
	//  pos, probe+0xF0 = 0.5f, CallPropertySetter(0xF3,
	//  scale+1) on probe, probe+0xE8 = Common params
	//  [0xBC], TriggerScript 0x3A/0x3A {params[0x34]
	//  word} and 0x44/0xAE (null) on probe. Base = world
	//  pos of params[0x34] params[0x50] node + up*0.5;
	//  target = base + dir*scale; TriggerScript
	//  0x47/0xB1 {base..., target..., -1} on probe; hit:
	//  HasPropertyId(Cache params[0xCC] word) on probe
	//  word+0x80 node (poll prop 0 == 0 clears the ok
	//  flag); normal = probe GetClosestNormal
	//  (@0x496C60); dot(-normal, dir) > 0.5 and ok:
	//  normal2/normal3 = GetClosestNormal; normal2.y <
	//  0.2 and normal3.y > -0.2: contact = probe
	//  GetContactPos (@0x91CD80); marker 0x10 node
	//  params[0x4C..54] = contact, marker 0x11
	//  params[0x58] = probe word+0x80, marker 0x12
	//  params[0x5C..64] = normal2; second cast
	//  TriggerScript 0x46/0xB0 {base-target...,
	//  base..., -1} on probe; buff[0] == 0 -> result 1.
	//  *out (default 0) written on all paths past the
	//  saved checks.
	static void Helper_524460(ScriptThread* thread, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (!out)
			return;
		uint32_t result = 0;
		float dvx = 0.0f, dvy = -1.0f, dvz = 0.0f;
		float scale = 4.5f;
		const uint32_t mode24 = ParamWord(parent, 0x24);
		if (mode24 == 7) { dvx = -1.0f; dvy = 0.0f; scale = 3.5f; }
		else if (mode24 == 5) { dvx = 1.0f; dvy = 0.0f; scale = 3.5f; }
		else if (mode24 == 4) { dvx = 0.0f; dvy = 1.0f; }
		float convBuf[4] = { dvx, dvy, dvz, 0.0f };
		Node* const node34 = ParamNode(node, 0x34);
		if (node34)
			node34->ConvertDirectionToWorldSpaceV4((int*)convBuf);
		const float dirX = convBuf[0], dirY = convBuf[1], dirZ = convBuf[2];
		if (thread->HasSavedCallStack())
			return;
		CollisionProbe* probe = nullptr;
		if (node)
			node->GetSharedProbe(&probe);
		Node* const probeNode = (Node*)(uintptr_t)probe;
		if (thread->HasSavedCallStack())
			return;
		if (probeNode)
			probeNode->TriggerGlobalScript(0xb8, nullptr);
		if (thread->HasSavedCallStack())
			return;
		{
			Vector4f wp;
			if (node34)
				node34->GetWorldPos(wp);
			if (probeNode)
				probeNode->SetPos(wp);
		}
		if (thread->HasSavedCallStack())
			return;
		if (probeNode)
			*(float*)((char*)probeNode + 0xf0) = 0.5f;
		if (thread->HasSavedCallStack())
			return;
		if (probeNode)
		{
			float lenSeed = scale + 1.0f;
			probeNode->CallPropertySetter(0xf3, &lenSeed);
			NodeWordRef(probeNode, 0xe8) = ParamWord(CommonScriptNode, 0xbc);
		}
		if (thread->HasSavedCallStack())
			return;
		{
			uint32_t word34 = ParamWord(node, 0x34);
			if (probeNode)
				probeNode->TriggerScript(0x3a, 0x3a, (const uint8_t*)&word34);
		}
		if (thread->HasSavedCallStack())
			return;
		if (probeNode)
			probeNode->TriggerScript(0x44, 0xae, nullptr);
		if (thread->HasSavedCallStack())
			return;
		Vector4f base;
		{
			Node* const node50 = ParamNode(node34, 0x50);
			Vector4f wp2;
			if (node50)
				node50->GetWorldPos(wp2);
			Vector4f upVec;
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			base.x = wp2.x + upVec.x * 0.5f;
			base.y = wp2.y + upVec.y * 0.5f;
			base.z = wp2.z + upVec.z * 0.5f;
			base.a = 0.0f;
		}
		if (thread->HasSavedCallStack())
			return;
		{
			const float tx = base.x + dirX * scale;
			const float ty = base.y + dirY * scale;
			const float tz = base.z + dirZ * scale;
			uint32_t tbuf[8];
			tbuf[0] = (uint32_t)base.x;
			tbuf[1] = (uint32_t)base.y;
			tbuf[2] = (uint32_t)base.z;
			tbuf[3] = 0;
			tbuf[4] = (uint32_t)tx;
			tbuf[5] = (uint32_t)ty;
			tbuf[6] = (uint32_t)tz;
			tbuf[7] = 0xffffffff;
			if (probeNode)
				probeNode->TriggerScript(0x47, 0xb1, (const uint8_t*)tbuf);
			if (tbuf[0] != 0)
			{
				bool okFlag = true;
				Node* const node80 = probeNode ? *(Node**)((char*)probeNode + 0x80) : nullptr;
				int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
				if (node80)
					node80->HasPropertyId(ga);
				if (ga[0] != 0)
				{
					uint32_t pv0 = 0;
					PollWord_869E80(node80, 0, pv0);
					if (pv0 == 0)
						okFlag = false;
				}
				Vector4f normal;
				if (probe)
					probe->GetClosestNormal(normal);
				const float dot = -normal.x * dirX - normal.y * dirY - normal.z * dirZ;
				if (dot > 0.5f && okFlag)
				{
					Vector4f normal2, normal3;
					if (probe)
						probe->GetClosestNormal(normal2);
					if (probe)
						probe->GetClosestNormal(normal3);
					if (normal2.y < 0.2f && normal3.y > -0.2f)
					{
						Vector4f contact;
						if (probe)
							probe->GetContactPos(contact);
						if (node)
							node->_86B4B0(0x10);
						SetParamFloat(node, 0x4c, contact.x);
						SetParamFloat(node, 0x50, contact.y);
						SetParamFloat(node, 0x54, contact.z);
						if (node)
							node->_86B4B0(0x11);
						SetParamWord(node, 0x58, NodeWordVal(probeNode, 0x80));
						if (node)
							node->_86B4B0(0x12);
						SetParamFloat(node, 0x5c, normal2.x);
						SetParamFloat(node, 0x60, normal2.y);
						SetParamFloat(node, 0x64, normal2.z);
						uint32_t tbuf2[8];
						tbuf2[0] = (uint32_t)(base.x - tx);
						tbuf2[1] = (uint32_t)(base.y - ty);
						tbuf2[2] = (uint32_t)(base.z - tz);
						tbuf2[3] = 0;
						tbuf2[4] = (uint32_t)base.x;
						tbuf2[5] = (uint32_t)base.y;
						tbuf2[6] = (uint32_t)base.z;
						tbuf2[7] = 0xffffffff;
						if (probeNode)
							probeNode->TriggerScript(0x46, 0xb0, (const uint8_t*)tbuf2);
						if (tbuf2[0] == 0)
							result = 1;
					}
				}
			}
		}
		*out = result;
	}

	//  Purpose: Handler native @0x53AA30 (thread handler):
	//  jump table @0x53AA66xx (via @0x53863C table),
	//  states 0..0x26, 0x27 stack words. State 0 adjusts
	//  0x27, identity quats slots 0x17..0x1A/0x1C..0x1F/
	//  0x20..0x23, slot0 = params[0x1C] params[0x214]
	//  word, slots1..3 = 0, send -46 (null) to node,
	//  gate 1: marker 0xF parent params[0x6C] = 0x24,
	//  marker 0x80 params[0x1C] params[0x364] = 1,
	//  params[0x10] modes 0x1B/0x1C/0x1E -> marker 5
	//  parent params[0x24] = 7/5/4, Helper_524460
	//  (CurrentScriptNode = node) -> afStack word,
	//  marker 0xF params[0x48] = afStack. Gate 2:
	//  parent params[0x100] set -> marker 0xF params
	//  [0x48] = 0. Poll prop 1 on node: params[0x48]
	//  == 0 or poll != 7: marker 0x1E params[0x94] = 0,
	//  StoreMethodInformation(self, -1, Handler_539FA0,
	//  node, GSA[111]), gate 5. Else poll prop 1 == 9
	//  -> HasPropertyId(CacheCC) on node set and poll
	//  prop 0 == 0: marker 0x1E + Store... gate 3.
	//  Else send -36 {0.0f, 0.0f} to node, gate 4.
	//  Slot44 (0x2C) = 1. Params[0x10] modes:
	//  0x1B -> slot40 = Cache7C0, Common84 Trigger
	//  0x57B {427} on Cache268p20 (gate 6), labaf70:
	//  marker 7 on params[0x34] params[0x28] node
	//  params[0x24] = 1. 0x1C -> slot40 = Cache7C4,
	//  same gate 7 -> labaf70. 0x1E -> Common84
	//  Trigger 0x57A (null) on node, gate 8: slots
	//  13..15 = GetWorldPos-ish (@0x88CA20) on node;
	//  gate 9: slot12 (0x30) = clamp(-slot15) acos
	//  (@0x465C80 modelled acosf) * 2; slot11 (0x2C) =
	//  slots13.x <= 0 ? 0 : 1; slot40 = Cache2000
	//  word (<=0) or Cache7C8 word (>0). Marker 9
	//  parent params[0x34] = 1. Params[0x10] == 0x1E:
	//  dispatch 0x5E {slot40, Cache200} on parent,
	//  gate 0xB. Else dispatch 0x5E {slot40,
	//  Cache1FC} on parent, gate 0xA. Send -14 {3}
	//  to node, gate 0xC: marker 0x20 latch params
	//  [0x1C] params[0x2A4..AC] into params[0x9C..A4],
	//  marker 0x44 params[0x214] = 0.3f (0x3E99999A);
	//  params[0x20] set -> params[0x10] != 0x1E:
	//  marker 0x23 params[0x20] params[0x13C] = 1;
	//  send -12 (null) to params[0x20] node, gate 0xD.
	//  Params[0x10] modes: 0x1B GetRightVector conv
	//  on params[0x1C] node, slots16..18 = conv*2 +
	//  params[0x4C..54] - up*0.5 (gate 0xE); 0x1C
	//  GetLeftVector same (gate 0xF); 0x1E GetOutVector
	//  same (gate 0x10). SetUpdateAbsolute(true) on
	//  parent MotionLayer (@0x5230B0), world start pos
	//  (@0x522FD0) -> slots19..21, slot22 = 0, marker 4
	//  params[0x34] = 1, GetOrient on params[0x1C]
	//  node -> slots23..26, slot27 (0x6C) = scene +
	//  400. Labbe02: scene < slot27: lerp slots16..18
	//  toward slots19..21 by slot22 (0x58), SetWorld-
	//  StartPos (@0x523000) on parent MotionLayer;
	//  params[0x20] set and mode != 0x1E: slerp
	//  slots23..26 toward negated GetOrient quat by
	//  slot22, SetWorldStartOrient (@0x523070)
	//  identity... modelled: identity orient set.
	//  slot22 += TimePassed*2.5*parent params[0x8C]
	//  clamp [0,1] (via slot36 in native 0x90 slot;
	//  modelled slots22/36 pair as in code), state
	//  0x11 frame-wait. Scene >= slot27: params[0x20]
	//  set and mode != 0x1E: SetWorldStartOrient
	//  negated orient identity-ish (modelled direct);
	//  SetWorldStartPos slots16..18. Mode != 0x1E:
	//  state 0x13 sleep 0.1 -> labc3c8: slot2 (8) = 1;
	//  mode != 0x1E -> state 0x15 sleep 0.5; mode ==
	//  0x1E and slot1 (4) == 0 -> state 0x17 sleep -1.
	//  Labc475: slot40 = slot11==0 ? Cache7D4 : Cache7CC;
	//  dispatch 0x5E {slot40, Cache1FC} on parent,
	//  gate 0x19. Labc4f3: mode != 0x1E and Common84:
	//  send -12 (null) to node, gate 0x1A; CacheA8
	//  == 2: Trigger 0x57F {0.0f} on node, gate 0x1B.
	//  Slot3 (0xC) = 1; mode != 0x1E -> state 0x1C
	//  sleep 0.2. Mode == 0x1E: GetWorldEndPos-ish
	//  (@0x523040 GetWorldStartOrient? modelled start
	//  orient) quat rotate by -slot12*0.5 angle ->
	//  slots28..31, slots32..35 = start orient,
	//  slot36 (0x90) = 0. Labcaca: slot36 <= 1 (and
	//  != 1) -> state 0x1E frame-wait; else
	//  SetWorldStartOrient slots28..31, send -12
	//  (null) to node, gate 0x20. Labcb86: marker
	//  0x80 params[0x1C] params[0x364] = 0, slot37
	//  (0x94) = 1; mode != 0x1E: slot22 = 0, orient ->
	//  slots23..26, slot38 (0x98) = scene + 400.
	//  Labcc8a: scene < slot38: params[0x20] set:
	//  slerp slots23..26 toward params[0x20] orient
	//  by slot22, SetWorldOrient identity on it;
	//  slot36 (0x90) += TimePassed*3.5 clamp (native
	//  uses slot36 here; modelled slot36), state
	//  0x21 frame-wait. Else: send -18 {params[0x20]
	//  orient} to params[0x20] node, gate 0x23, send
	//  -11 {params[0x10..1C], 2} to it, gate 0x24 ->
	//  labcf76 state 0x25 sleep -1. States 0x11/0x12
	//  gate 0x12 timer slot22 (0x58) +=
	//  TimePassed*2.5*parent8C clamp -> labbe02.
	//  States 0x13/0x14 gate 0x14 -> labc3c8.
	//  States 0x15/0x16 gate 0x16 -> labc4f3.
	//  States 0x17/0x18 gate 0x18 -> labc475.
	//  States 0x1C/0x1D gate 0x1D -> labcb86.
	//  States 0x1E/0x1F gate 0x1F: slot36 +=
	//  TimePassed*3.5 clamp -> labcaca check.
	//  States 0x21/0x22 gate 0x22 -> labcc8a.
	//  States 0x25/0x26 gate 0x26 -> labcf76.
	//  Pop tail: stack -= 0x27, pop.
	static void Handler_53AA30(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 0x27; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x26)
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
		Node* const node1c = ParamNode(node, 0x1c);
		Node* const node1cParams = ParamNode(node1c, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto frameWaitTail = [&](const int newState) {
			thread->SetCurrentStackState(newState);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		uint32_t hPv153 = 0;
		int hGa53[2] = {};
		uint32_t hPv053 = 0;
		uint32_t hMode1053 = 0;
		uint32_t hBuf153[1] = {};
		Vector4f hWp53;
		uint32_t hBuf2a53[2] = {};
		uint32_t hBuf2b53[2] = {};
		float hV2a4 = 0.0f, hV2a8 = 0.0f, hV2ac = 0.0f;
		Vector4f hDirVec53;
		float hConvBuf53[4] = {};
		Vector4f hUpVec53;
		float hBuf053[1] = {};
		if (state == 0)
		{
			thread->AdjustStackSize(0x27);
			slotF(23) = 0.0f; slotF(24) = 0.0f; slotF(25) = 0.0f; slotF(26) = 1.0f;
			slotF(28) = 0.0f; slotF(29) = 0.0f; slotF(30) = 0.0f; slotF(31) = 1.0f;
			slotF(32) = 0.0f; slotF(33) = 0.0f; slotF(34) = 0.0f; slotF(35) = 1.0f;
			thread->CurrentLocalSlot(0) = (int)ParamWord(node1cParams, 0x214);
			thread->CurrentLocalSlot(1) = 0;
			thread->CurrentLocalSlot(2) = 0;
			thread->CurrentLocalSlot(3) = 0;
			SendScript_869E60(node, -46, nullptr);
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
			goto LabAe2c;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto LabAe3b;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto LabAe68;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto LabAf70;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto LabAf70;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto LabB00c;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto Case9Body;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			goto Case10Body;
		}
		if (state == 0xb)
		{
			if (!gate(0xb))
				return;
			goto CaseBBody;
		}
		if (state == 0xc)
		{
			if (!gate(0xc))
				return;
			goto CaseCBody;
		}
		if (state == 0xd)
		{
			if (!gate(0xd))
				return;
			goto CaseDBody;
		}
		if (state == 0xe)
		{
			if (!gate(0xe))
				return;
			goto CaseEBody;
		}
		if (state == 0xf)
		{
			if (!gate(0xf))
				return;
			goto CaseFBody;
		}
		if (state == 0x10)
		{
			if (!gate(0x10))
				return;
			goto Case10Gate53;
		}
		if (state == 0x11 || state == 0x12)
		{
			if (!gate(0x12))
				return;
			slotF(22) += Scene::TimePassed * 2.5f * ParamFloat(ParamNode(parent, 0x18), 0x8c);
			{
				float c = slotF(22);
				if (c < 0.0f) c = 0.0f;
				else if (c > 1.0f) c = 1.0f;
				slotF(22) = c;
			}
			goto LabBe02;
		}
		if (state == 0x13 || state == 0x14)
		{
			if (!gate(0x14))
				return;
			goto LabC3c8;
		}
		if (state == 0x15 || state == 0x16)
		{
			if (!gate(0x16))
				return;
			goto LabC4f3;
		}
		if (state == 0x17 || state == 0x18)
		{
			if (!gate(0x18))
				return;
			goto LabC475;
		}
		if (state == 0x19)
		{
			if (!gate(0x19))
				return;
			goto LabC4f3;
		}
		if (state == 0x1a)
		{
			if (!gate(0x1a))
				return;
			goto Case1ABody;
		}
		if (state == 0x1b)
		{
			if (!gate(0x1b))
				return;
			goto Case1BBody;
		}
		if (state == 0x1c || state == 0x1d)
		{
			if (!gate(0x1d))
				return;
			goto LabCb86;
		}
		if (state == 0x1e || state == 0x1f)
		{
			if (!gate(0x1f))
				return;
			slotF(36) += Scene::TimePassed * 3.5f;
			{
				float c = slotF(36);
				if (c < 0.0f) c = 0.0f;
				else if (c > 1.0f) c = 1.0f;
				slotF(36) = c;
			}
			goto LabCaca;
		}
		if (state == 0x20)
		{
			if (!gate(0x20))
				return;
			goto LabCb86;
		}
		if (state == 0x21 || state == 0x22)
		{
			if (!gate(0x22))
				return;
			goto LabCc8a;
		}
		if (state == 0x23)
		{
			if (!gate(0x23))
				return;
			goto Case23Body;
		}
		if (state == 0x24)
		{
			if (!gate(0x24))
				return;
			goto Case24Body;
		}
		if (state == 0x25 || state == 0x26)
		{
			if (!gate(0x26))
				return;
			goto LabCf76;
		}
		popTail();
		return;
	Case1Body:
		if (parent)
			parent->_86B4B0(0xf);
		SetParamWord(parent, 0x6c, 0x24);
		if (node)
			node->_86B4B0(0x80);
		SetParamWord(node1cParams, 0x364, 1);
		{
			const uint32_t mode10 = ParamWord(node, 0x10);
			if (mode10 == 0x1b || mode10 == 0x1c || mode10 == 0x1e)
			{
				const int parentMode = (mode10 == 0x1b) ? 7 : (mode10 == 0x1c) ? 5 : 4;
				if (parent)
					parent->_86B4B0(5);
				SetParamWord(parent, 0x24, (uint32_t)parentMode);
			}
			float dirBuf[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			{
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = node;
				Helper_524460(thread, reinterpret_cast<uint32_t*>(dirBuf));
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			}
			if (parent)
				parent->_86B4B0(0xf);
			SetParamFloat(node, 0x48, dirBuf[0]);
			thread->CurrentLocalSlot(1) = (int)dirBuf[0];
		}
		if (!gate(2))
			return;
	Case2Body:
		if (ParamWord(ParamNode(parent, 0x18), 0x100) != 0)
		{
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(node, 0x48, 0);
		}
		{
			hPv153 = 0;
			PollWord_869E80(node, 1, hPv153);
			if (ParamWord(node, 0x48) == 0 || hPv153 != 7)
			{
				if (node)
					node->_86B4B0(0x1e);
				SetParamFloat(node, 0x94, 0.0f);
				thread->StoreMethodInformation(&Handler_53AA30, -1, &Handler_539FA0, node, (Scriptbaked*)GlobalScriptsArray[111]);
				if (!gate(5))
					return;
			LabAe68:
				goto ModeDispatch53;
			}
			PollWord_869E80(node, 1, hPv153);
			if (hPv153 == 9)
			{
				hGa53[0] = 0; hGa53[1] = (int)ParamWord(CacheScriptNode, 0xcc);
				if (node)
					node->HasPropertyId(hGa53);
				hPv053 = 0;
				if (hGa53[0] != 0)
					PollWord_869E80(node, 0, hPv053);
				if (hGa53[0] != 0 && hPv053 == 0)
				{
					if (node)
						node->_86B4B0(0x1e);
					SetParamFloat(node, 0x94, 0.0f);
					thread->StoreMethodInformation(&Handler_53AA30, -1, &Handler_539FA0, node, (Scriptbaked*)GlobalScriptsArray[111]);
					if (!gate(3))
						return;
				LabAe2c:
					goto ModeDispatch53;
				}
			}
			{
				uint32_t buf[2] = { 0, 0 };
				SendScript_869E60(node, -36, buf);
			}
			if (!gate(4))
				return;
		LabAe3b:
			goto ModeDispatch53;
		}
	ModeDispatch53:
		thread->CurrentLocalSlot(11) = 1;
		{
			hMode1053 = ParamWord(node, 0x10);
			if (hMode1053 == 0x1b)
			{
				thread->CurrentLocalSlot(10) = (int)ParamWord(CacheScriptNode, 0x7c0);
				if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
				{
					uint32_t buf427[1] = { 427 };
					Node* const target57b = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
					if (target57b)
						target57b->TriggerGlobalScript(0x57b, buf427);
					if (!gate(6))
						return;
				}
				goto LabAf70;
			}
			if (hMode1053 == 0x1c)
			{
				thread->CurrentLocalSlot(10) = (int)ParamWord(CacheScriptNode, 0x7c4);
				if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
				{
					uint32_t buf427[1] = { 427 };
					Node* const target57b = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
					if (target57b)
						target57b->TriggerGlobalScript(0x57b, buf427);
					if (!gate(7))
						return;
				}
				goto LabAf70;
			}
			if (hMode1053 == 0x1e)
			{
				if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
				{
					hBuf153[0] = 0;
					if (node)
						node->TriggerGlobalScript(0x57a, hBuf153);
				LabB00c:
					if (!gate(8))
						return;
				}
								if (node)
					node->GetWorldPos(hWp53);
				slotF(13) = hWp53.x;
				slotF(14) = hWp53.y;
				slotF(15) = hWp53.z;
				if (!gate(9))
					return;
			Case9Body:
				{
					float cl = -slotF(15);
					if (cl < -1.0f) cl = -1.0f;
					else if (cl > 1.0f) cl = 1.0f;
					const float ang = acosf(cl) * 2.0f;
					slotF(12) = ang;
					if (slotF(13) <= 0.0f)
					{
						thread->CurrentLocalSlot(11) = 0;
						slotF(12) = -ang;
						thread->CurrentLocalSlot(10) = (int)ParamWord(CacheScriptNode, 0x2000);
					}
					else
					{
						thread->CurrentLocalSlot(11) = 1;
						thread->CurrentLocalSlot(10) = (int)ParamWord(CacheScriptNode, 0x7c8);
					}
				}
			}
		}
	LabAf70:
		{
			Node* const node3428 = ParamNode(ParamNode(node, 0x34), 0x28);
			if (node3428)
				node3428->_86B4B0(7);
			SetParamWord(ParamNode(node3428, 0x18), 0x24, 1);
		}
		if (parent)
			parent->_86B4B0(9);
		SetParamWord(parent, 0x34, 1);
		if (ParamWord(node, 0x10) == 0x1e)
		{
			hBuf2a53[0] = (uint32_t)thread->CurrentLocalSlot(10); hBuf2a53[1] = ParamWord(CacheScriptNode, 0x200);
			if (parent)
				parent->_86A250(0x5e, hBuf2a53);
			if (!gate(0xb))
				return;
		CaseBBody:
			(void)0;
		}
		else
		{
			hBuf2b53[0] = (uint32_t)thread->CurrentLocalSlot(10); hBuf2b53[1] = ParamWord(CacheScriptNode, 0x1fc);
			if (parent)
				parent->_86A250(0x5e, hBuf2b53);
			if (!gate(10))
				return;
		Case10Body:
			(void)0;
		}
		{
			uint32_t buf[1] = { 3 };
			SendScript_869E60(node, -14, buf);
		}
		if (!gate(0xc))
			return;
	CaseCBody:
		{
			hV2a4 = ParamFloat(node1cParams, 0x2a4);
			hV2a8 = ParamFloat(node1cParams, 0x2a8);
			hV2ac = ParamFloat(node1cParams, 0x2ac);
			if (node)
				node->_86B4B0(0x20);
			SetParamFloat(node, 0x9c, hV2a4);
			SetParamFloat(node, 0xa0, hV2a8);
			SetParamFloat(node, 0xa4, hV2ac);
			if (node)
				node->_86B4B0(0x44);
			SetParamFloat(node1cParams, 0x214, 0.3f);
			if (ParamWord(node, 0x20) != 0)
			{
				if (ParamWord(node, 0x10) != 0x1e)
				{
					if (ParamNode(node, 0x20))
						ParamNode(node, 0x20)->_86B4B0(0x23);
					SetParamWord(ParamNode(node, 0x20), 0x13c, 1);
				}
				SendScript_869E60(node20, -12, nullptr);
				if (!gate(0xd))
					return;
			CaseDBody:
				(void)0;
			}
		}
		{
			hMode1053 = ParamWord(node, 0x10);
			if (hMode1053 == 0x1b)
			{
								if (tBuiltin)
					tBuiltin->GetRightVector(hDirVec53);
				hConvBuf53[0] = hDirVec53.x; hConvBuf53[1] = hDirVec53.y; hConvBuf53[2] = hDirVec53.z; hConvBuf53[3] = 0.0f;
				if (node1c)
					node1c->ConvertDirectionToWorldSpaceV4((int*)hConvBuf53);
								if (tBuiltin)
					tBuiltin->GetUpVector(hUpVec53);
				slotF(16) = hConvBuf53[0] * 2.0f + ParamFloat(node, 0x4c) - hUpVec53.x * 0.5f;
				slotF(17) = hConvBuf53[1] * 2.0f + ParamFloat(node, 0x50) - hUpVec53.y * 0.5f;
				slotF(18) = hConvBuf53[2] * 2.0f + ParamFloat(node, 0x54) - hUpVec53.z * 0.5f;
				if (!gate(0xe))
					return;
			CaseEBody:
				(void)0;
			}
			else if (hMode1053 == 0x1c)
			{
								if (tBuiltin)
					tBuiltin->GetLeftVector(hDirVec53);
				hConvBuf53[0] = hDirVec53.x; hConvBuf53[1] = hDirVec53.y; hConvBuf53[2] = hDirVec53.z; hConvBuf53[3] = 0.0f;
				if (node1c)
					node1c->ConvertDirectionToWorldSpaceV4((int*)hConvBuf53);
								if (tBuiltin)
					tBuiltin->GetUpVector(hUpVec53);
				slotF(16) = hConvBuf53[0] * 2.0f + ParamFloat(node, 0x4c) - hUpVec53.x * 0.5f;
				slotF(17) = hConvBuf53[1] * 2.0f + ParamFloat(node, 0x50) - hUpVec53.y * 0.5f;
				slotF(18) = hConvBuf53[2] * 2.0f + ParamFloat(node, 0x54) - hUpVec53.z * 0.5f;
				if (!gate(0xf))
					return;
			CaseFBody:
				(void)0;
			}
			else if (hMode1053 == 0x1e)
			{
								if (tBuiltin)
					tBuiltin->GetOutVector(hDirVec53);
				hConvBuf53[0] = hDirVec53.x; hConvBuf53[1] = hDirVec53.y; hConvBuf53[2] = hDirVec53.z; hConvBuf53[3] = 0.0f;
				if (node1c)
					node1c->ConvertDirectionToWorldSpaceV4((int*)hConvBuf53);
								if (tBuiltin)
					tBuiltin->GetUpVector(hUpVec53);
				slotF(16) = hConvBuf53[0] * 2.0f + ParamFloat(node, 0x4c) - hUpVec53.x * 0.5f;
				slotF(17) = hConvBuf53[1] * 2.0f + ParamFloat(node, 0x50) - hUpVec53.y * 0.5f;
				slotF(18) = hConvBuf53[2] * 2.0f + ParamFloat(node, 0x54) - hUpVec53.z * 0.5f;
				if (!gate(0x10))
					return;
			Case10Gate53:
				(void)0;
			}
		}
		if (MotionLayer* const motion = parent ? dynamic_cast<MotionLayer*>(parent) : nullptr)
			motion->SetUpdateAbsolute(true);
		{
			Vector4f startPos;
			if (MotionLayer* const motion = parent ? dynamic_cast<MotionLayer*>(parent) : nullptr)
				motion->GetWorldStartPos(startPos);
			slotF(19) = startPos.x;
			slotF(20) = startPos.y;
			slotF(21) = startPos.z;
			slotF(22) = 0.0f;
			if (node1c)
				node1c->_86B4B0(4);
			SetParamWord(node1cParams, 0x34, 1);
			Orientation orient;
			if (node1c)
				node1c->GetOrient(orient);
			slotF(23) = orient.x;
			slotF(24) = orient.y;
			slotF(25) = orient.z;
			slotF(26) = orient.w;
			thread->CurrentLocalSlot(27) = thread->GetSceneTime() + 400;
		}
		goto LabBe02;
	LabBe02:
		if ((uint32_t)thread->GetSceneTime() < (uint32_t)thread->CurrentLocalSlot(27))
		{
			{
				const float t = slotF(22);
				Vector4f startPos(slotF(16) * t + slotF(19) * (1.0f - t),
					slotF(17) * t + slotF(20) * (1.0f - t),
					slotF(18) * t + slotF(21) * (1.0f - t), 0.0f);
				if (MotionLayer* const motion = parent ? dynamic_cast<MotionLayer*>(parent) : nullptr)
					motion->SetWorldStartPos(startPos);
			}
			if (ParamWord(node, 0x20) != 0 && ParamWord(node, 0x10) != 0x1e)
			{
				Orientation orient;
				if (node)
					node->GetOrient(orient);
				float q0[4] = { slotF(23), slotF(24), slotF(25), slotF(26) };
				float q1[4] = { -orient.x, -orient.y, -orient.z, orient.w };
				Helper_46C070(q0, q1, slotF(22));
				Orientation ident;
				ident.x = 0.0f; ident.y = 0.0f; ident.z = 0.0f; ident.w = 1.0f;
				if (MotionLayer* const motion = parent ? dynamic_cast<MotionLayer*>(parent) : nullptr)
					motion->SetWorldStartOrient(ident);
			}
			frameWaitTail(0x11);
			return;
		}
		if (ParamWord(node, 0x20) != 0 && ParamWord(node, 0x10) != 0x1e)
		{
			Orientation orient;
			if (node)
				node->GetOrient(orient);
			Orientation neg;
			neg.x = -orient.x; neg.y = -orient.y; neg.z = -orient.z; neg.w = orient.w;
			if (node20)
				node20->SetWorldOrient(neg);
		}
		{
			Vector4f endPos(slotF(16), slotF(17), slotF(18), 0.0f);
			if (MotionLayer* const motion = parent ? dynamic_cast<MotionLayer*>(parent) : nullptr)
				motion->SetWorldStartPos(endPos);
		}
		if (ParamWord(node, 0x10) != 0x1e)
		{
			thread->SetCurrentStackState(0x13);
			thread->SetSleepTime(0.1f, false);
			return;
		}
		goto LabC3c8;
	LabC3c8:
		thread->CurrentLocalSlot(2) = 1;
		if (ParamWord(node, 0x10) != 0x1e)
		{
			thread->SetCurrentStackState(0x15);
			thread->SetSleepTime(0.5f, false);
			return;
		}
		if (thread->CurrentLocalSlot(1) == 0)
		{
			thread->SetCurrentStackState(0x17);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		goto LabC475;
	LabC475:
		{
			const float cacheWord = (thread->CurrentLocalSlot(11) == 0)
				? ParamFloat(CacheScriptNode, 0x7d4) : ParamFloat(CacheScriptNode, 0x7cc);
			thread->CurrentLocalSlot(10) = (int)cacheWord;
			uint32_t buf[2] = { (uint32_t)thread->CurrentLocalSlot(10), ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(0x19))
			return;
	LabC4f3:
		if (ParamWord(node, 0x10) != 0x1e && ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
		{
			SendScript_869E60(node, -12, nullptr);
			if (!gate(0x1a))
				return;
		Case1ABody:
			if (ParamFloat(CacheScriptNode, 0xa8) == 2.0f)
			{
				hBuf053[0] = 0.0f;
				if (node)
					node->TriggerGlobalScript(0x57f, (const uint8_t*)hBuf053);
				if (!gate(0x1b))
					return;
			Case1BBody:
				(void)0;
			}
		}
		thread->CurrentLocalSlot(3) = 1;
		if (ParamWord(node, 0x10) != 0x1e)
		{
			thread->SetCurrentStackState(0x1c);
			thread->SetSleepTime(0.2f, false);
			return;
		}
		{
			Orientation orient;
			if (MotionLayer* const motion = parent ? dynamic_cast<MotionLayer*>(parent) : nullptr)
				motion->GetWorldStartOrient(orient);
			const float ang = -slotF(12) * 0.5f;
			const float cs = Helper_4659A0(ang);
			const float sn = Helper_465AA0(ang);
			const float qx = orient.x, qy = orient.y, qz = orient.z, qw = orient.w;
			slotF(28) = qw * 0.0f + qx * cs + (qy * 0.0f - qz * sn);
			slotF(29) = qw * sn + qy * cs + (qz * 0.0f - qx * 0.0f);
			slotF(30) = qw * 0.0f + qz * cs + (sn * qx - qy * 0.0f);
			slotF(31) = qw * cs - (qy * sn + qz * 0.0f + qx * 0.0f);
			Orientation orient2;
			if (MotionLayer* const motion = parent ? dynamic_cast<MotionLayer*>(parent) : nullptr)
				motion->GetWorldStartOrient(orient2);
			slotF(32) = orient2.x;
			slotF(33) = orient2.y;
			slotF(34) = orient2.z;
			slotF(35) = orient2.w;
			slotF(36) = 0.0f;
		}
		goto LabCaca;
	LabCaca:
		if (slotF(36) <= 1.0f && slotF(36) != 1.0f)
		{
			frameWaitTail(0x1e);
			return;
		}
		{
			float q4[4] = { slotF(28), slotF(29), slotF(30), slotF(31) };
			if (MotionLayer* const motion = parent ? dynamic_cast<MotionLayer*>(parent) : nullptr)
				motion->SetWorldStartOrient(*reinterpret_cast<Orientation*>(q4));
		}
		SendScript_869E60(node, -12, nullptr);
		if (!gate(0x20))
			return;
		goto LabCb86;
	LabCb86:
		if (node)
			node->_86B4B0(0x80);
		SetParamWord(node1cParams, 0x364, 0);
		thread->CurrentLocalSlot(37) = 1;
		if (ParamWord(node, 0x10) != 0x1e)
		{
			slotF(22) = 0.0f;
			Orientation orient;
			if (node)
				node->GetOrient(orient);
			slotF(23) = orient.x;
			slotF(24) = orient.y;
			slotF(25) = orient.z;
			slotF(26) = orient.w;
			thread->CurrentLocalSlot(38) = thread->GetSceneTime() + 400;
			goto LabCc8a;
		}
		goto LabCf76;
	LabCc8a:
		if ((uint32_t)thread->GetSceneTime() < (uint32_t)thread->CurrentLocalSlot(38))
		{
			if (ParamWord(node, 0x20) != 0)
			{
				Node* const node20Params = ParamNode(node20, 0x18);
				float q0[4] = { ParamFloat(node20Params, 0x10), ParamFloat(node20Params, 0x14),
					ParamFloat(node20Params, 0x18), ParamFloat(node20Params, 0x1c) };
				float q1[4] = { slotF(23), slotF(24), slotF(25), slotF(26) };
				Helper_46C070(q0, q1, slotF(22));
				Orientation ident;
				ident.x = 0.0f; ident.y = 0.0f; ident.z = 0.0f; ident.w = 1.0f;
				if (node20)
					node20->SetWorldOrient(ident);
			}
			slotF(36) += Scene::TimePassed * 3.5f;
			{
				float c = slotF(36);
				if (c < 0.0f) c = 0.0f;
				else if (c > 1.0f) c = 1.0f;
				slotF(36) = c;
			}
			frameWaitTail(0x21);
			return;
		}
		{
			Node* const node20Params = ParamNode(node20, 0x18);
			uint32_t buf[4] = { ParamWord(node20Params, 0x10), ParamWord(node20Params, 0x14),
				ParamWord(node20Params, 0x18), ParamWord(node20Params, 0x1c) };
			SendScript_869E60(node20, -18, buf);
		}
		if (!gate(0x23))
			return;
	Case23Body:
		{
			uint32_t buf[5] = { ParamWord(ParamNode(node20, 0x18), 0x10), ParamWord(ParamNode(node20, 0x18), 0x14),
				ParamWord(ParamNode(node20, 0x18), 0x18), ParamWord(ParamNode(node20, 0x18), 0x1c), 2 };
			SendScript_869E60(node20, -11, buf);
		}
		if (!gate(0x24))
			return;
	Case24Body:
		(void)0;
	LabCf76:
		thread->SetCurrentStackState(0x25);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: state @0x53D050: marker 7 on params
	//  [0x34] params[0x28] node params[0x24] = 0;
	//  TriggerGlobalScript 0x296 {0} on params[0x2C]
	//  node; no saved: params[0x34] == Common84 ->
	//  Trigger 0x296 {0} on Cache268 params[0x20]
	//  node; Cache params[0xA8] == 2 -> Trigger 0x57F
	//  {1} on params[0x2C] node. Marker 9 parent
	//  params[0x34] = 0, SetUpdateAbsolute(false) on
	//  parent. Common84: send -5 {0} to Cache280;
	//  no saved: poll/setter 0xD3F on Common84 params
	//  [0x58] node (setter buf {0.0f, pollW1,
	//  pollW2}), marker 0x44 on Cache254 params[0x2C]
	//  node params[0x128..130] = {0.0f, pollW1,
	//  pollW2}. Marker 0x80 params[0x364] = 0;
	//  params[0x20] set: send -10 {5.0f, 1} to it, no
	//  saved -> send -5 {0} to it, no saved -> marker
	//  0x23 params[0x13C] = 0 on it.
	//  StoreMethodInformation(Handler_53AA30, -1,
	//  Handler_523350, node, GSA[111]); Decrease.
	static void State_53D050(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node28 = ParamNode(ParamNode(node, 0x34), 0x28);
		if (node28)
			node28->_86B4B0(7);
		SetParamWord(ParamNode(node28, 0x18), 0x24, 0);
		{
			uint32_t buf[1] = { 0 };
			Node* const node2c = ParamNode(node, 0x2c);
			if (node2c)
				node2c->TriggerGlobalScript(0x296, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
		{
			uint32_t buf[1] = { 0 };
			Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
			if (target)
				target->TriggerGlobalScript(0x296, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (ParamWord(CacheScriptNode, 0xa8) == 2)
			{
				uint32_t buf1[1] = { 1 };
				Node* const node2c2 = ParamNode(node, 0x2c);
				if (node2c2)
					node2c2->TriggerGlobalScript(0x57f, buf1);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}
		if (parent)
			parent->_86B4B0(9);
		SetParamWord(parent, 0x34, 0);
		if (MotionLayer* const motion = parent ? dynamic_cast<MotionLayer*>(parent) : nullptr)
			motion->SetUpdateAbsolute(false);
		if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -5, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			Node* const common8458 = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x58);
			uint32_t pollBuf[3] = {};
			PollWords_869E80(common8458, 0xd3f, pollBuf);
			uint32_t setBuf[3] = { 0, pollBuf[1], pollBuf[2] };
			if (common8458)
				common8458->CallPropertySetter(0xd3f, setBuf);
			Node* const cache2c = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c);
			if (cache2c)
				cache2c->_86B4B0(0x44);
			SetParamWord(ParamNode(cache2c, 0x18), 0x128, 0);
			SetParamWord(ParamNode(cache2c, 0x18), 0x12c, pollBuf[1]);
			SetParamWord(ParamNode(cache2c, 0x18), 0x130, pollBuf[2]);
		}
		if (ParamNode(node, 0x1c))
			ParamNode(node, 0x1c)->_86B4B0(0x80);
		SetParamWord(ParamNode(ParamNode(node, 0x1c), 0x18), 0x364, 0);
		if (ParamWord(node, 0x20) != 0)
		{
			uint32_t buf[2] = { 0x40a00000, 1 };
			SendScript_869E60(ParamNode(node, 0x20), -10, buf);
			if (!thread->HasSavedCallStack())
			{
				uint32_t buf2[1] = { 0 };
				SendScript_869E60(ParamNode(node, 0x20), -5, buf2);
				if (!thread->HasSavedCallStack())
				{
					Node* const node20 = ParamNode(node, 0x20);
					if (node20)
						node20->_86B4B0(0x23);
					SetParamWord(ParamNode(node20, 0x18), 0x13c, 0);
				}
			}
		}
		thread->StoreMethodInformation(&Handler_53AA30, -1, &Handler_523350, node, (Scriptbaked*)GlobalScriptsArray[111]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x53D2D0: TriggerGlobalScript
	//  0x296 {0} on params[0x2C] node; params[0x34] ==
	//  Common84: Trigger 0x296 on Cache268 params
	//  [0x20]; Cache params[0xA8] == 2: Trigger 0x57F
	//  {1} on params[0x2C] node. Marker 9 parent
	//  params[0x34] = 0, SetUpdateAbsolute(false);
	//  Common84: send -5 {0} to Cache280 (saved dec);
	//  params[0x20] set: send -10 {5.0f, 1}, send -5
	//  {0}, marker 0x23 params[0x13C] = 0 on it.
	//  Mode dispatch on params[0x10] (same table as
	//  State_53E410): StoreMethodInformation
	//  (Handler_53AA30, -1, next, node, GSA[111]);
	//  Decrease.
	static void State_53D2D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node2c = ParamNode(node, 0x2c);
		{
			uint32_t buf[1] = { 0 };
			if (node2c)
				node2c->TriggerGlobalScript(0x296, buf);
		}
		if (!thread->HasSavedCallStack())
		{
			if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
			{
				uint32_t buf[1] = { 0 };
				Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
				if (target)
					target->TriggerGlobalScript(0x296, buf);
				if (!thread->HasSavedCallStack())
				{
					if (ParamWord(CacheScriptNode, 0xa8) == 2)
					{
						uint32_t buf1[1] = { 1 };
						if (node2c)
							node2c->TriggerGlobalScript(0x57f, buf1);
					}
				}
			}
			if (!thread->HasSavedCallStack())
			{
				if (parent)
					parent->_86B4B0(9);
				SetParamWord(parent, 0x34, 0);
				if (MotionLayer* const motion = parent ? dynamic_cast<MotionLayer*>(parent) : nullptr)
					motion->SetUpdateAbsolute(false);
				if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
				{
					uint32_t buf[1] = { 0 };
					SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -5, buf);
					if (thread->HasSavedCallStack())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
				if (ParamWord(node, 0x20) != 0)
				{
					uint32_t buf[2] = { 0x40a00000, 1 };
					SendScript_869E60(ParamNode(node, 0x20), -10, buf);
					if (!thread->HasSavedCallStack())
					{
						uint32_t buf2[1] = { 0 };
						SendScript_869E60(ParamNode(node, 0x20), -5, buf2);
						if (!thread->HasSavedCallStack())
						{
							Node* const node20 = ParamNode(node, 0x20);
							if (node20)
								node20->_86B4B0(0x23);
							SetParamWord(ParamNode(node20, 0x18), 0x13c, 0);
						}
					}
				}
				{
					const uint32_t mode10 = ParamWord(node, 0x10);
					void (*nextHandler)(ScriptThread*) = nullptr;
					if (mode10 == 0x1c || mode10 == 0x1b || mode10 == 0x1e)
						nextHandler = &Handler_53AA30;
					else if (mode10 == 0x1f || mode10 == 0x20 || mode10 == 0x1d)
					{
						if (node)
							node->_86B4B0(0x1e);
						SetParamFloat(node, 0x94, 0.0f);
						nextHandler = &Handler_539FA0;
					}
					else if (mode10 == 0x15)
						nextHandler = &Handler_5270F0;
					else if (mode10 == 0x1a)
						nextHandler = &Handler_5342C0;
					else if (mode10 == 0x2c)
						nextHandler = &Handler_526730;
					else if (mode10 == 0x2f)
						nextHandler = &Handler_5252E0;
					else if (mode10 == 0x30)
						nextHandler = &Handler_525160;
					if (nextHandler)
						thread->StoreMethodInformation(&Handler_53AA30, -1, nextHandler, node, (Scriptbaked*)GlobalScriptsArray[111]);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x53D500: TriggerGlobalScript
	//  0x296 {0} on params[0x2C] node; marker 9
	//  parent params[0x34] = 0, marker 0x80 params
	//  [0x1C] params[0x364] = 0. Params[0x10] == 0x1E:
	//  marker 0x1E params[0x94] = 0.22f (@0x9BF2B8),
	//  send -14 {1} to params[0x1C] node; no saved:
	//  SetUpdateAbsolute(false) parent; dir vec =
	//  globals @0x9B70B4..D0 {0,1,0,0, 0,0,1,0} scaled
	//  by @0x9BE5C4 (0.14f) + second vec4, Convert-
	//  Direction on params[0x34] node, scaled by
	//  @0x9BF2B4 (11.0f); marker 0x23 params[0x108..]
	//  = result; no saved ->
	//  StoreMethodInformation(Handler_53AA30, -1,
	//  Handler_539FA0, node, GSA[111]) then tail.
	//  Else: Common84 Trigger 0x296 on Cache268
	//  params[0x20]; quat params[0xB0..BC] rotate
	//  parent velocity (@0x901B30) conjugate-style
	//  (modelled QuatMul), marker 0x23 store;
	//  tail: marker 9 parent params[0x24] = 8, send
	//  -36 {0, 9} to parent; Decrease.
	static void State_53D500(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node1c = ParamNode(node, 0x1c);
		Node* const node1cParams = ParamNode(node1c, 0x18);
		Node* const node2c = ParamNode(node, 0x2c);
		{
			uint32_t buf[1] = { 0 };
			if (node2c)
				node2c->TriggerGlobalScript(0x296, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (parent)
			parent->_86B4B0(9);
		SetParamWord(parent, 0x34, 0);
		if (node1c)
			node1c->_86B4B0(0x80);
		SetParamWord(node1cParams, 0x364, 0);
		if (ParamWord(node, 0x10) == 0x1e)
		{
			if (node)
				node->_86B4B0(0x1e);
			SetParamFloat(node, 0x94, 0.22f);
			{
				uint32_t buf[1] = { 1 };
				SendScript_869E60(node1c, -14, buf);
			}
			if (!thread->HasSavedCallStack())
			{
				if (MotionLayer* const motion = parent ? dynamic_cast<MotionLayer*>(parent) : nullptr)
					motion->SetUpdateAbsolute(false);
				float convBuf[4] = { 0.0f, 0.14f, 0.0f, 0.0f };
				convBuf[0] += 0.0f;
				convBuf[1] += 0.0f;
				convBuf[2] += 1.0f;
				Node* const node34 = ParamNode(node, 0x34);
				if (node34)
					node34->ConvertDirectionToWorldSpaceV4((int*)convBuf);
				convBuf[0] *= 11.0f;
				convBuf[1] *= 11.0f;
				convBuf[2] *= 11.0f;
				if (node1c)
					node1c->_86B4B0(0x23);
				SetParamFloat(node1cParams, 0x108, convBuf[0]);
				SetParamFloat(node1cParams, 0x10c, convBuf[1]);
				SetParamFloat(node1cParams, 0x110, convBuf[2]);
				if (!thread->HasSavedCallStack())
					thread->StoreMethodInformation(&Handler_53AA30, -1, &Handler_539FA0, node, (Scriptbaked*)GlobalScriptsArray[111]);
			}
		}
		else
		{
			if (ParamWord(node, 0x34) == ParamWord(CommonScriptNode, 0x84))
			{
				uint32_t buf[1] = { 0 };
				Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
				if (target)
					target->TriggerGlobalScript(0x296, buf);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			Vector4f vel;
			if (AnimLayer* const anim = parent ? dynamic_cast<AnimLayer*>(parent) : nullptr)
				anim->GetVelocity((uint32_t*)&vel);
			float q[4] = { ParamFloat(node1cParams, 0xb0), ParamFloat(node1cParams, 0xb4),
				ParamFloat(node1cParams, 0xb8), ParamFloat(node1cParams, 0xbc) };
			float qc[4] = { -q[0], -q[1], -q[2], q[3] };
			float v4[4] = { vel.x, vel.y, vel.z, 0.0f };
			float tmp[4], out[4];
			QuatMul(qc, v4, tmp);
			QuatMul(tmp, q, out);
			if (node1c)
				node1c->_86B4B0(0x23);
			SetParamFloat(node1cParams, 0x108, out[0]);
			SetParamFloat(node1cParams, 0x10c, out[1]);
			SetParamFloat(node1cParams, 0x110, out[2]);
		}
		if (parent)
			parent->_86B4B0(9);
		SetParamWord(parent, 0x24, 8);
		{
			uint32_t buf[2] = { 0, 9 };
			SendScript_869E60(parent, -36, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: shared mode-dispatch helper for states
	//  @0x53DE20/@0x53DF00/@0x53DFE0/@0x53E0E0/
	//  @0x53E1E0/@0x53E2E0: params[0x10] mode table
	//  {0x1C,0x1B,0x1E} -> Handler_53AA30;
	//  {0x1F,0x20,0x1D} -> marker 0x1E params[0x94] =
	//  0 node, Handler_539FA0; 0x15 -> Handler_5270F0;
	//  0x1A -> Handler_5342C0; 0x2C -> Handler_526730;
	//  0x2F -> Handler_5252E0; 0x30 -> Handler_525160;
	//  StoreMethodInformation(self, -1, next, node,
	//  GSA[111]) via the given self handler.
	static void ModeDispatch53E410(ScriptThread* thread, void (*selfHandler)(ScriptThread*))
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t mode10 = ParamWord(node, 0x10);
		void (*nextHandler)(ScriptThread*) = nullptr;
		if (mode10 == 0x1c || mode10 == 0x1b || mode10 == 0x1e)
			nextHandler = &Handler_53AA30;
		else if (mode10 == 0x1f || mode10 == 0x20 || mode10 == 0x1d)
		{
			if (node)
				node->_86B4B0(0x1e);
			SetParamFloat(node, 0x94, 0.0f);
			nextHandler = &Handler_539FA0;
		}
		else if (mode10 == 0x15)
			nextHandler = &Handler_5270F0;
		else if (mode10 == 0x1a)
			nextHandler = &Handler_5342C0;
		else if (mode10 == 0x2c)
			nextHandler = &Handler_526730;
		else if (mode10 == 0x2f)
			nextHandler = &Handler_5252E0;
		else if (mode10 == 0x30)
			nextHandler = &Handler_525160;
		if (nextHandler)
			thread->StoreMethodInformation(selfHandler, -1, nextHandler, node, (Scriptbaked*)GlobalScriptsArray[111]);
	}

	//  Purpose: state @0x53DE20: mode dispatch with
	//  self = Handler_539FA0 (see ModeDispatch53E410);
	//  Decrease.
	static void State_53DE20(ScriptThread* thread, void*)
	{
		ModeDispatch53E410(thread, &Handler_539FA0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x53DF00: mode dispatch with
	//  self = Handler_523350; Decrease.
	static void State_53DF00(ScriptThread* thread, void*)
	{
		ModeDispatch53E410(thread, &Handler_523350);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x53DFE0: Helper_523D30; no saved
	//  -> mode dispatch self = Handler_525160;
	//  Decrease.
	static void State_53DFE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_523D30(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
			ModeDispatch53E410(thread, &Handler_525160);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x53E0E0: Helper_523D30; no saved
	//  -> mode dispatch self = Handler_5252E0;
	//  Decrease.
	static void State_53E0E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_523D30(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
			ModeDispatch53E410(thread, &Handler_5252E0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x53E1E0: Helper_523D30; no saved
	//  -> mode dispatch self = Handler_526730;
	//  Decrease.
	static void State_53E1E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_523D30(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
			ModeDispatch53E410(thread, &Handler_526730);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x53E2E0: Helper_524020; no saved
	//  -> Helper_523D30; no saved ->
	//  TriggerGlobalScript 0x62B {0} on params[0x2C]
	//  node; no saved -> mode dispatch self =
	//  Handler_5342C0; Decrease.
	static void State_53E2E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node2c = ParamNode(node, 0x2c);
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_524020(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!thread->HasSavedCallStack())
		{
			const Node* const savedNode2 = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_523D30(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode2);
			if (!thread->HasSavedCallStack())
			{
				uint32_t buf[1] = { 0 };
				if (node2c)
					node2c->TriggerGlobalScript(0x62b, buf);
				if (!thread->HasSavedCallStack())
					ModeDispatch53E410(thread, &Handler_5342C0);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x53E410: marker 0x20 on parent
	//  params[0xD0] = 0; TriggerGlobalScript 0x62D
	//  {0} on node; no saved: params[0x10] mode table
	//  {0x1C,0x1B,0x1E} -> Handler_53AA30;
	//  {0x1F,0x20,0x1D} -> marker 0x1E params[0x94] = 0,
	//  Handler_539FA0; 0x15 -> Handler_5270F0; 0x1A ->
	//  Handler_5342C0; 0x2C -> Handler_526730; 0x2F ->
	//  Handler_5252E0; 0x30 -> Handler_525160;
	//  StoreMethodInformation(Handler_5270F0, -1, next,
	//  node, GSA[111]); Decrease.
	static void State_53E410(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (parent)
			parent->_86B4B0(0x20);
		SetParamWord(parent, 0xd0, 0);
		{
			uint32_t buf[1] = { 0 };
			if (node)
				node->TriggerGlobalScript(0x62d, buf);
		}
		if (!thread->HasSavedCallStack())
			ModeDispatch53E410(thread, &Handler_5270F0);
		thread->DecreaseStateMessageCount();
	}
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_Combat_Move_ctrl", "Node", false, true);
		
		inst->AddMember(0x151e, (char*)"2", 0);
		inst->AddMember(0x151f, (char*)"-1", 0);
		inst->AddMember(0x1520, (char*)"false", 0);
		inst->AddMember(0xbd0, (char*)"110.000000", 0);
		inst->AddMember(0x1532, nullptr, 0);
		inst->AddMember(0x1557, nullptr, 0);
		inst->AddMember(0x690, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x1533, nullptr, 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0x1672, nullptr, 0);
		inst->AddMember(0x14f6, nullptr, 0);
		inst->AddMember(0x1673, nullptr, 0);
		inst->AddMember(0x1674, nullptr, 0);
		inst->AddMember(0x107, (char*)"false", 0);
		inst->AddMember(0x1675, nullptr, 0);
		inst->AddMember(0x1676, nullptr, 0);
		inst->AddMember(0x1677, nullptr, 0);
		inst->AddMember(0x1517, nullptr, 0);
		inst->AddMember(0x1678, (char*)"0", 0);
		inst->AddMember(0x1679, nullptr, 0);
		inst->AddMember(0x167a, (char*)"false", 0);
		inst->AddMember(0x167b, nullptr, 0);
		inst->AddMember(0x167c, nullptr, 0);
		inst->AddMember(0x167d, nullptr, 0);
		inst->AddMember(0x14f8, nullptr, 0);
		inst->AddMember(0x167e, nullptr, 0);
		inst->AddMember(0x167f, nullptr, 0);
		inst->AddMember(0x14f9, nullptr, 0);
		inst->AddMember(0x1680, (char*)"0.000000", 0);
		inst->AddMember(0x1681, nullptr, 0);
		inst->AddMember(0xa5c, nullptr, 0);
		inst->AddMember(0x1682, nullptr, 0);
		inst->AddMember(0x1683, nullptr, 0);
		inst->AddMember(0x1684, nullptr, 0);
		
		//  Native ctor 0x53e520: field_60 0x5230f0, 51 methods, 148 locals (claim verified).
		inst->SetField60(&Handler_5230F0);
		inst->AddMethod(0x11e, &Handler_5230F0, &State_525090);
		inst->AddMethod(0x13a, &Handler_5230F0, &State_525030);
		inst->AddMethod(0x13c, &Handler_5230F0, &State_523160);
		inst->AddMethod(0x26f, &Handler_526730, &State_526E50);
		inst->AddMethod(0x313, &Handler_526730, &State_526E30);
		inst->AddMethod(0x313, &Handler_5342C0, &State_5270C0);
		inst->AddMethod(0x313, &Handler_5270F0, &State_52BA90);
		inst->AddMethod(0x313, &Handler_53AA30, &State_53D500);
		inst->AddMethod(0x313, &Handler_52D650, &State_52F1F0);
		inst->AddMethod(0x313, &Handler_531710, &State_532420);
		inst->AddMethod(0x40b, &Handler_526730, &State_526DF0);
		inst->AddMethod(0x40f, &Handler_53AA30, &State_52BB40);
		inst->AddMethod(0x40f, &Handler_539E80, &State_5233E0);
		inst->AddMethod(0x413, &Handler_526730, &State_526DD0);
		inst->AddMethod(0x413, &Handler_539E80, &State_523420);
		inst->AddMethod(0x4cd, &Handler_5230F0, &State_5232A0);
		inst->AddMethod(0x580, &Handler_539E80, &State_523460);
		inst->AddMethod(0x59c, &Handler_5230F0, &State_5232E0);
		inst->AddMethod(0x59d, &Handler_523350, &State_53DF00);
		inst->AddMethod(0x59d, &Handler_525160, &State_53DFE0);
		inst->AddMethod(0x59d, &Handler_5252E0, &State_53E0E0);
		inst->AddMethod(0x59d, &Handler_526730, &State_53E1E0);
		inst->AddMethod(0x59d, &Handler_5342C0, &State_53E2E0);
		inst->AddMethod(0x59d, &Handler_5270F0, &State_53E410);
		inst->AddMethod(0x59d, &Handler_53AA30, &State_53D2D0);
		inst->AddMethod(0x59d, &Handler_539FA0, &State_53DE20);
		inst->AddMethod(0x59e, &Handler_525160, &State_5252A0);
		inst->AddMethod(0x59e, &Handler_5252E0, &State_525450);
		inst->AddMethod(0x59e, &Handler_526730, &State_526D60);
		inst->AddMethod(0x59e, &Handler_5342C0, &State_538750);
		inst->AddMethod(0x59e, &Handler_5270F0, &State_52BA40);
		inst->AddMethod(0x59e, &Handler_53AA30, &State_53D050);
		inst->AddMethod(0x59e, &Handler_539FA0, &State_53A8D0);
		inst->AddMethod(0x5ad, &Handler_5270F0, &State_52BB20);
		inst->AddMethod(0x5ae, &Handler_525490, &State_525C10);
		inst->AddMethod(0x5ae, &Handler_53AA30, &State_52BBB0);
		inst->AddMethod(0x5ae, &Handler_52D650, &State_52F910);
		inst->AddMethod(0x5ae, &Handler_5387D0, &State_530590);
		inst->AddMethod(0x5af, &Handler_53AA30, &State_52CD80);
		inst->AddMethod(0x5af, &Handler_539E80, &State_539F40);
		inst->AddMethod(0x5b0, &Handler_525490, &State_525B80);
		inst->AddMethod(0x5b0, &Handler_531710, &State_5323D0);
		inst->AddMethod(0x5b6, &Handler_539FA0, &State_532470);
		inst->AddMethod(0x611, &Handler_5342C0, &State_526F80);
		inst->AddMethod(0x648, &Handler_5230F0, &State_5342A0);
		inst->AddMethod(0x652, &Handler_53AA30, &State_52BB80);
		inst->AddMethod(0x663, &Handler_526730, &State_526DA0);
		inst->AddMethod(0x664, &Handler_526730, &State_526E10);
		inst->AddMethod(0x665, &Handler_5342C0, &State_527020);
		inst->AddMethod(0x666, &Handler_5342C0, &State_5270A0);
		inst->AddMethod(0x667, &Handler_5270F0, &State_52BB00);
		inst->AddLocal(&Handler_5230F0, nullptr);  // type 0
		inst->AddLocal(&Handler_523350, nullptr);  // type 0
		inst->AddLocal(&Handler_525160, nullptr);  // type 0
		inst->AddLocal(&Handler_5252E0, nullptr);  // type None
		inst->AddLocal(&Handler_5252E0, nullptr);  // type None
		inst->AddLocal(&Handler_5252E0, nullptr);  // type None
		inst->AddLocal(&Handler_5252E0, nullptr);  // type None
		inst->AddLocal(&Handler_525490, nullptr);  // type None
		inst->AddLocal(&Handler_525490, nullptr);  // type None
		inst->AddLocal(&Handler_525490, nullptr);  // type None
		inst->AddLocal(&Handler_525490, nullptr);  // type None
		inst->AddLocal(&Handler_525490, nullptr);  // type None
		inst->AddLocal(&Handler_525490, nullptr);  // type None
		inst->AddLocal(&Handler_525490, nullptr);  // type None
		inst->AddLocal(&Handler_525490, nullptr);  // type None
		inst->AddLocal(&Handler_525490, nullptr);  // type None
		inst->AddLocal(&Handler_525490, nullptr);  // type None
		inst->AddLocal(&Handler_525490, nullptr);  // type None
		inst->AddLocal(&Handler_526730, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5342C0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_5270F0, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_53AA30, nullptr);  // type None
		inst->AddLocal(&Handler_52D650, nullptr);  // type None
		inst->AddLocal(&Handler_52D650, nullptr);  // type None
		inst->AddLocal(&Handler_52D650, nullptr);  // type None
		inst->AddLocal(&Handler_52D650, nullptr);  // type None
		inst->AddLocal(&Handler_52D650, nullptr);  // type None
		inst->AddLocal(&Handler_52D650, nullptr);  // type None
		inst->AddLocal(&Handler_52D650, nullptr);  // type None
		inst->AddLocal(&Handler_52D650, nullptr);  // type None
		inst->AddLocal(&Handler_52D650, nullptr);  // type None
		inst->AddLocal(&Handler_52D650, nullptr);  // type None
		inst->AddLocal(&Handler_52D650, nullptr);  // type None
		inst->AddLocal(&Handler_52D650, nullptr);  // type None
		inst->AddLocal(&Handler_52D650, nullptr);  // type None
		inst->AddLocal(&Handler_52D650, nullptr);  // type None
		inst->AddLocal(&Handler_530430, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_5387D0, nullptr);  // type None
		inst->AddLocal(&Handler_531480, nullptr);  // type 0
		inst->AddLocal(&Handler_539E80, nullptr);  // type 0
		inst->AddLocal(&Handler_531710, nullptr);  // type None
		inst->AddLocal(&Handler_531710, nullptr);  // type None
		inst->AddLocal(&Handler_531710, nullptr);  // type None
		inst->AddLocal(&Handler_531710, nullptr);  // type None
		inst->AddLocal(&Handler_531710, nullptr);  // type None
		inst->AddLocal(&Handler_539FA0, nullptr);  // type None
		inst->AddLocal(&Handler_539FA0, nullptr);  // type None
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_Combat_Move_ctrl::Create();
