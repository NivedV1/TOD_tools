class character_Inside_vehicle_Move_ctrl : public Scriptbaked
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
	//  Helper_46C070 copy): interpolates q0 -> q1 by t,
	//  stored over q1, flipping q1's sign on negative dot.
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
	//  (65 = list(entity); powerup_ctrl precedent): element
	//  words at the start of each element slot (stride =
	//  *(type+0x24) dwords).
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
	//  Purpose: struct word pair access for heap structs
	//  held in params words (word at byteOffset).
	static uint32_t StructWord(const uint32_t structPtr, const int byteOffset)
	{
		return structPtr ? *(const uint32_t*)(uintptr_t)(structPtr + byteOffset) : 0;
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

	//  Purpose: native @0x62E110 flag helper (barrel_
	//  respawn_manager copy): bail when Common params[0x88]
	//  set or target null; else SetFlags(flags & 0xFFE)
	//  (clears Disable bit 0) on the target node.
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

	//  Purpose: native @0x543BD0 (thread, unused; called
	//  from State_5449E0 with CurrentScriptNode = this
	//  node): pick a Cache list word by the params[0x14]
	//  params[0x20] node's prop-0x2AF mode word (modes
	//  {2,0x19,0x1A,0xC,0x15} -> Cache[0x520] marker 0x128;
	//  {0x16,0x1E} -> Cache[0x524] marker 0x129; else /
	//  missing nodes -> Cache[0x51C] marker 0x127), journal
	//  the marker, clone the list (@0x8717D0 model: fresh
	//  ListStorage copy), journal 0xC, delete the old
	//  params[0x34] list (@0x8718D0 model) and store the
	//  clone there.
	static void Helper_543BD0(ScriptThread* thread, int)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		Node* const node14_20 = ParamNode(ParamNode(node, 0x14), 0x20);
		uint32_t listWord = 0;
		uint32_t marker = 0x127;
		if (node14_20)
		{
			uint32_t mode = 0;
			PollWord_86A6A0(node14_20, 0x2af, mode);
			if (mode == 2 || mode == 0x19 || mode == 0x1a || mode == 0xc || mode == 0x15)
			{
				listWord = ParamWord(CacheScriptNode, 0x520);
				marker = 0x128;
			}
			else if (mode == 0x16 || mode == 0x1e)
			{
				listWord = ParamWord(CacheScriptNode, 0x524);
				marker = 0x129;
			}
			else
			{
				listWord = ParamWord(CacheScriptNode, 0x51c);
			}
		}
		else
		{
			listWord = ParamWord(CacheScriptNode, 0x51c);
		}
		node->_86B4B0(marker);
		std::vector<char>* cloneList = nullptr;
		if (std::vector<char>* const src = RawListByType(listWord))
		{
			cloneList = new std::vector<char>(*src);
		}
		node->_86B4B0(0xc);
		delete RawListByType(ParamWord(node, 0x34));
		SetParamWord(node, 0x34, (uint32_t)(uintptr_t)cloneList);
	}

	//  Purpose: native @0x543D90 (thread, unused; called
	//  from State_544960): vehicle-exit setup. Send -4
	//  {Cache260 params[0x0C] word, 25, 3.0f} to Cache254
	//  params[0x50] node (bail); params[0x20] params[0x24]
	//  set -> TriggerGlobalScript 0x337 on it (bail).
	//  params[0x14] set: poll props 0x799/0x79A/0x79B on
	//  params[0x14] params[0x48] node into params[0x18]
	//  params[0x2D0..2F4] (markers 0x6A/0x6B/0x6C); player
	//  -> send -17 {params[0x14] word, params[0x20] word}
	//  to Cache254 params[0x2C] node (bail); grade check
	//  (params[0x14] params[0x4C] node params[0xB4] float
	//  vs its params[0xB0]... local_30 from nested loads):
	//  when below threshold or player: RemoveIgnoreNode
	//  (@0x88F450) on params[0x20] word and params[0x14]
	//  word nodes (bails); params[0x14] params[0x98] set ->
	//  Helper_543B00(0) raw bits on it, TriggerScript
	//  0x41/0x41 (null) on it (bail); params[0x20]
	//  params[0x14] == 7 && params[0x14] params[0x54]
	//  set -> send -25 (null) to the 0x54 node (bail).
	//  Markers 0x2A/0x33/0x29 zero params[0x18]
	//  params[0x144]/[0x1AC]/[0x140]; flag bit2 clears on
	//  params[0x1C] params[0x20]/[0x24] nodes; send -18
	//  (null) to node14? (modelled params[0x14] node, bail);
	//  Helper_62E110 + CallPropertySetter(0x28, 1.0f) on
	//  params[0x20] params[0x90]/[0x94]/[0x98] nodes (bails
	//  between); marker 4, params[0x14] = 0;
	//  AddScriptProperty(4, 0) on params[0x20]
	//  params[0x58] node; player -> poll prop 4 on Cache264
	//  params[0x10] node, TriggerGlobalScript 0x399 on it
	//  (bail); send -9 (null) to params[0x20] params[0x4C]
	//  params[0x0C] node.
	static void Helper_543D90(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		{
			uint32_t buf[3] = { ParamWord(ParamNode(CacheScriptNode, 0x260), 0xc), 25, 0x40400000 };
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50), -4, buf);
		}
		if (thread->HasSavedCallStack())
			return;
		if (ParamWord(ParamNode(node, 0x20), 0x24) != 0)
		{
			Node* const target = ParamNode(ParamNode(node, 0x20), 0x24);
			if (target)
				target->TriggerGlobalScript(0x337, nullptr);
			if (thread->HasSavedCallStack())
				return;
		}
		if (ParamWord(node, 0x14) != 0)
		{
			Node* const node14_48 = ParamNode(ParamNode(node, 0x14), 0x48);
			Node* const node18 = ParamNode(node, 0x18);
			uint32_t buf799[3] = {};
			PollWords_869E80(node14_48, 0x799, buf799);
			if (node18)
				node18->_86B4B0(0x6a);
			SetParamWord(node18, 0x2d0, buf799[0]);
			SetParamWord(node18, 0x2d4, buf799[1]);
			SetParamWord(node18, 0x2d8, buf799[2]);
			uint32_t buf79a[3] = {};
			PollWords_869E80(node14_48, 0x79a, buf79a);
			if (node18)
				node18->_86B4B0(0x6b);
			SetParamWord(node18, 0x2dc, buf79a[0]);
			SetParamWord(node18, 0x2e0, buf79a[1]);
			SetParamWord(node18, 0x2e4, buf79a[2]);
			uint32_t buf79b[4] = {};
			PollWords_869E80(node14_48, 0x79b, buf79b);
			if (node18)
				node18->_86B4B0(0x6c);
			SetParamWord(node18, 0x2e8, buf79b[0]);
			SetParamWord(node18, 0x2ec, buf79b[1]);
			SetParamWord(node18, 0x2f0, buf79b[2]);
			SetParamWord(node18, 0x2f4, buf79b[3]);
			if (IsPlayerNode(node))
			{
				uint32_t buf[2] = { ParamWord(node, 0x14), ParamWord(node, 0x20) };
				SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c), -17, buf);
				if (thread->HasSavedCallStack())
					return;
			}
			//  Grade check modelled from the nested loads:
			//  local_30 = float at params[0x14] params[0x4C]
			//  node +0xB4 (raw object field); threshold =
			//  that node's params[0xB0] float.
			Node* const gradeNode = ParamNode(ParamNode(node, 0x14), 0x4c);
			const float gradeVal = gradeNode ? *(const float*)((const char*)gradeNode + 0xb4) : 0.0f;
			const float gradeMax = ParamFloat(gradeNode, 0xb0);
			if (gradeVal < gradeMax || IsPlayerNode(node))
			{
				int argBuf = (int)ParamWord(node, 0x20);
				if (Node* const n20 = (Node*)(uintptr_t)argBuf)
					n20->RemoveIgnoreNode((int*)&argBuf);
				if (thread->HasSavedCallStack())
					return;
				argBuf = (int)ParamWord(node, 0x14);
				if (Node* const n14 = (Node*)(uintptr_t)argBuf)
					n14->RemoveIgnoreNode((int*)&argBuf);
				if (thread->HasSavedCallStack())
					return;
			}
			Node* const node14_98 = ParamNode(ParamNode(node, 0x14), 0x98);
			if (node14_98)
			{
				//  Helper_543B00(0): clear bits 8-11 of the
				//  +0x94 word, zero +0x80, set bit3 of the
				//  +0x14 byte.
				uint32_t& w94 = NodeWordRef(node14_98, 0x94);
				w94 = (w94 & ~0xf00u) | ((0u << 8) & 0xf00u);
				NodeWordRef(node14_98, 0x80) = 0;
				*(uint8_t*)((char*)node14_98 + 0x14) |= 8;
				node14_98->TriggerScript(0x41, 0x41, nullptr);
				if (thread->HasSavedCallStack())
					return;
			}
			if (ParamWord(ParamNode(node, 0x20), 0x14) == 7 && ParamWord(ParamNode(node, 0x14), 0x54) != 0)
			{
				SendScript_869E60(ParamNode(ParamNode(node, 0x14), 0x54), -25, nullptr);
				if (thread->HasSavedCallStack())
					return;
			}
		}
		{
			Node* const node18 = ParamNode(node, 0x18);
			if (node18)
				node18->_86B4B0(0x2a);
			SetParamWord(node18, 0x144, 0);
			if (node18)
				node18->_86B4B0(0x33);
			SetParamWord(node18, 0x1ac, 0);
			if (node18)
				node18->_86B4B0(0x29);
			SetParamWord(node18, 0x140, 0);
		}
		Node* const holder1c = ParamNode(node, 0x1c);
		const int offs[2] = { 0x20, 0x24 };
		for (const int off : offs)
		{
			Node* const target = ParamNode(holder1c, off);
			if (target)
			{
				const uint32_t flags = target->m_Flags.m_Flags & 0xfff;
				if (((flags >> 2) & 1) != 0)
					target->SetFlags((int)flags - 4);
			}
		}
		SendScript_869E60(ParamNode(node, 0x14), -18, nullptr);
		if (thread->HasSavedCallStack())
			return;
		const int offs90[3] = { 0x90, 0x94, 0x98 };
		for (const int off : offs90)
		{
			Node* const target = ParamNode(ParamNode(node, 0x20), off);
			if (target)
			{
				int slotWord = (int)(uintptr_t)target;
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, &slotWord);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
				if (thread->HasSavedCallStack())
					return;
				float oneF = 1.0f;
				target->CallPropertySetter(0x28, &oneF);
			}
		}
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x14, 0);
		{
			uint32_t zero = 0;
			Node* const target58 = ParamNode(ParamNode(node, 0x20), 0x58);
			if (target58)
				target58->AddScriptProperty(4, &zero);
		}
		if (IsPlayerNode(node))
		{
			Node* const cache264_10 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
			uint32_t discard = 0;
			PollWord_869E80(cache264_10, 4, discard);
			if (cache264_10)
				cache264_10->TriggerGlobalScript(0x399, nullptr);
			if (thread->HasSavedCallStack())
				return;
		}
		SendScript_869E60(ParamNode(ParamNode(ParamNode(node, 0x20), 0x4c), 0xc), -9, nullptr);
	}

	//  Purpose: field_60 handler native @0x544670 (park
	//  handler): state 0 adjusts 1 word then parks (state
	//  1, Sleeping, deadline -1); states 1/2 gate 2 (-1
	//  pop tail stack -= 1, 1 stays, else parks); other
	//  states take the pop tail.
	static void Handler_544670(ScriptThread* thread)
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
		const bool wasRealTime = thread->IsSleepRealTime();
		thread->SetSleepFlags(true, false);
		if (!wasRealTime)
			thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: method 0x622 state @0x549770: slot0 = 0,
	//  Decrease.
	static void State_549770(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x322 state @0x544960: Helper_543D90,
	//  Decrease.
	static void State_544960(ScriptThread* thread, void*)
	{
		Helper_543D90(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x194 state @0x548060: marker 9,
	//  params[0x28] = 1, Decrease.
	static void State_548060(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(9);
		SetParamWord(node, 0x28, 1);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x313 state @0x548090: marker 0xB,
	//  params[0x30] = 1, Decrease.
	static void State_548090(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xb);
		SetParamWord(node, 0x30, 1);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x623 state @0x548C50: marker 8,
	//  params[0x24] = 1, Decrease.
	static void State_548C50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(8);
		SetParamWord(node, 0x24, 1);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x658 state @0x54B010: install
	//  Handler_54A780 (next Handler_544A40) via
	//  StoreMethodInformation(self, -1, next, node,
	//  GlobalScriptsArray[199]) (@0x48CDF0), Decrease.
	static void State_54B010(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_54A780, -1, &Handler_544A40, node, (Scriptbaked*)GlobalScriptsArray[199]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x65B state @0x557DD0: install
	//  Handler_54A720 (next Handler_54C5D0) via
	//  StoreMethodInformation(self, -1, next, node,
	//  GlobalScriptsArray[199]), Decrease.
	static void State_557DD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_54A720, -1, &Handler_54C5D0, node, (Scriptbaked*)GlobalScriptsArray[199]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x194 state @0x557E50: install
	//  Handler_544A40 (next Handler_54D080) via
	//  StoreMethodInformation(self, 0, next, node,
	//  GlobalScriptsArray[199]) (@0x48CE10), Decrease.
	static void State_557E50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_544A40, 0, &Handler_54D080, node, (Scriptbaked*)GlobalScriptsArray[199]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x218 state @0x54AFD0: marker 0x2C
	//  on the params[0x18] node, its params[0x154] = 1,
	//  send -59 (null) to the callstack node, Decrease.
	static void State_54AFD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node18 = ParamNode(node, 0x18);
		if (node18)
			node18->_86B4B0(0x2c);
		SetParamWord(ParamNode(node18, 0x18), 0x154, 1);
		SendScript_869E60(thread->CurrentCallStackNode(), -59, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x622 state @0x548C80: marker 8,
	//  params[0x24] = 0, slot0 = 1, Decrease.
	static void State_548C80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(8);
		SetParamWord(node, 0x24, 0);
		thread->CurrentLocalSlot(0) = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x254 state @0x557E00: parent
	//  AnimLayer SetIsFrozen(false) (@0x5010E0), marker 0xB,
	//  params[0x30] = 0, install Handler_54A720 (next
	//  Handler_54D080) via StoreMethodInformation(self,-1,
	//  next,node,GSA[199]), Decrease.
	static void State_557E00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (AnimLayer* const anim = AnimParent(node))
			anim->SetIsFrozen(false);
		if (node)
			node->_86B4B0(0xb);
		SetParamWord(node, 0x30, 0);
		thread->StoreMethodInformation(&Handler_54A720, -1, &Handler_54D080, node, (Scriptbaked*)GlobalScriptsArray[199]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x254 state @0x557E80: parent
	//  AnimLayer SetIsFrozen(false), marker 0xB,
	//  params[0x30] = 0, install Handler_5463E0 (next
	//  Handler_54D080) via StoreMethodInformation,
	//  Decrease.
	static void State_557E80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (AnimLayer* const anim = AnimParent(node))
			anim->SetIsFrozen(false);
		if (node)
			node->_86B4B0(0xb);
		SetParamWord(node, 0x30, 0);
		thread->StoreMethodInformation(&Handler_5463E0, -1, &Handler_54D080, node, (Scriptbaked*)GlobalScriptsArray[199]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x194 state @0x557F40: parent
	//  AnimLayer SetIsFrozen(false), marker 0xB,
	//  params[0x30] = 0, install Handler_54C5D0 (next
	//  Handler_54D080) via StoreMethodInformation,
	//  Decrease.
	static void State_557F40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (AnimLayer* const anim = AnimParent(node))
			anim->SetIsFrozen(false);
		if (node)
			node->_86B4B0(0xb);
		SetParamWord(node, 0x30, 0);
		thread->StoreMethodInformation(&Handler_54C5D0, -1, &Handler_54D080, node, (Scriptbaked*)GlobalScriptsArray[199]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x42E state @0x556E60: marker 8,
	//  params[0x24] = 0, dispatch 0x49 (null args) on the
	//  parent node (@0x86A250); no saved callstack ->
	//  install Handler_548400 (next Handler_548CC0) via
	//  StoreMethodInformation(self,-1,next,node,GSA[199]);
	//  Decrease.
	static void State_556E60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(8);
		SetParamWord(node, 0x24, 0);
		{
			Node* const parent = ParentNode(node);
			uint32_t dummy = 0;
			if (parent)
				parent->_86A250(0x49, &dummy);
		}
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_548400, -1, &Handler_548CC0, node, (Scriptbaked*)GlobalScriptsArray[199]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5B0 state @0x54A6C0:
	//  TriggerGlobalScript 0x4EC (null) on the params[0x20]
	//  params[0x58] node (bail); send -36 {0,9} to the
	//  callstack node; Decrease.
	static void State_54A6C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const target58 = ParamNode(ParamNode(node, 0x20), 0x58))
			target58->TriggerGlobalScript(0x4ec, nullptr);
		if (!thread->HasSavedCallStack())
		{
			uint32_t buf[2] = { 0, 9 };
			SendScript_869E60(thread->CurrentCallStackNode(), -36, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x11E state @0x544980: latch the
	//  grandparent node (parent->parent->parent) into
	//  params[0x20], its params[0x68] into params[0x18] and
	//  its params[0x6C] into params[0x1C] (markers 7/5/6).
	static void State_544980(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* gp = ParentNode(node);
		gp = ParentNode(gp);
		gp = ParentNode(gp);
		if (node)
			node->_86B4B0(7);
		SetParamWord(node, 0x20, (uint32_t)(uintptr_t)gp);
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x18, ParamWord(gp, 0x68));
		if (node)
			node->_86B4B0(6);
		SetParamWord(node, 0x1c, ParamWord(gp, 0x6c));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x59C state @0x5449E0: marker 2,
	//  params[0x0C] = 0; params[0x08] mode 0x12/0x2E ->
	//  Helper_543BD0 (bail), marker 2 again, params[0x0C] = 1;
	//  Decrease.
	static void State_5449E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(2);
		SetParamWord(node, 0xc, 0);
		const uint32_t mode = ParamWord(node, 0x8);
		if (mode == 0x12 || mode == 0x2e)
		{
			Helper_543BD0(thread, 0);
			if (!thread->HasSavedCallStack())
			{
				if (node)
					node->_86B4B0(2);
				SetParamWord(node, 0xc, 1);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Handler native @0x544A40 (thread handler
	//  for methods 0x194/0x59E): jump table @0x5460E8,
	//  states 0..0x20, 15 stack words. Slots: 0 seat node
	//  word, 1-3 zero vec (+ada poll adjustments), 4 seat
	//  node word 2, 5 trigger-script result word, 6 flag
	//  node word, 7 pollada float, 8-10 world-pos delta,
	//  11-14 identity/world quat. State 0 adjusts 15,
	//  identity slots 11-14, marker 0xF parent
	//  params[0x6C] = 0x35, IgnoreNode on params[0x20] and
	//  params[0x14] nodes, gate 1/2, send -7 {0} to
	//  params[0x20] params[0x5C] node, gate 3, parent
	//  SetUpdateAbsolute(true), marker 9 parent
	//  params[0x34] = 0, marker 0 on params[0x18] node with
	//  its params[0x18] params[0x24] = 0, gate 4. Slots
	//  1-3 = zero vec; params[0x20] params[0x24] set ->
	//  marker 0xFC on Cache470 node, poll 0x2AF idx,
	//  poll 0xADA float from list elem node: slot2 += ada,
	//  slot3 += 0.05. Slot4 = params[0x14] word bits;
	//  params[0x14] params[0x20] set -> Cache438 list
	//  elem by poll 0x2AF idx (marker 0xEE): elem null ->
	//  scene TriggerScript 0x49/0x4E {0,1,4} into slot5,
	//  gate 5, slot5 set -> slot4 = *(slot5node + 0x44);
	//  else slot4 = elem word. Mode params[0x10]:
	//  0 -> seat byte/Driver_Player FindNode into
	//  params[0x38], gate 6, flag bit2 sets on
	//  params[0x1C] nodes; 1 -> Passenger_01, gate 7,
	//  send -3 {7,3.0,0} to params[0x20] params[0x9C]
	//  node, gate 8 (LAB_5457B2); 2 -> Passenger_02 with
	//  Passenger_01 fallback (gates 9/10), send -3
	//  {2,3.0,0}, gate 11; 3 -> Passenger_02/03
	//  (gates 12/13), send -3 {9,3.0,0}, gate 14.
	//  Common: Helper_62E140 on params[0x20]
	//  params[0x90] (gate 15), [0x94] (gate 16), [0x98]
	//  (gate 17; clear -> LAB_545460AB state 0x1C + sleep
	//  1.0). Dispatch 0x5E {slot0, Cache1FC} on parent,
	//  gate 18, send -14 {3} to params[0x14] node, gate
	//  19; params[0x38] clear -> Driver_Player FindNode,
	//  gate 20. Slot7 = pollada float (or 0); world pos
	//  of params[0x38] seat node into slots 8-10 with
	//  slot9 -= slot7*0.7, gate 21; world orient of
	//  params[0x20] node into slots 11-14, gate 22; slot8
	//  += converted slots1-3 dir, SetWorldEndPos(parent),
	//  gate 23; SetWorldEndOrient(parent, slots 11-14),
	//  SetCrossBlendSpeed(0)/SetTargetCrossBlendFactor
	//  (1.0), dispatch 0x4B {1.0f} on parent. LAB_5459B9
	//  gate 24, send -5 {params[0x20] word} to
	//  params[0x20] node. LAB_545A09 gate 25, markers
	//  0x2A/0x33/0x29/0x2C on params[0x18] node writing
	//  its params[0x18] params[0x144]=params[0x38],
	//  [0x1AC]=0, [0x140]=params[0x14], [0x154]=0;
	//  parent end pos converted from world on
	//  params[0x18] node into its params[0x158..160]
	//  (marker 0x2D). LAB_545B39 gate 26, quat result =
	//  endOrient (x) conj(worldOrient of params[0x20]
	//  node) into params[0x18] params[0x164..170]
	//  (marker 0x2E), gate 27. LAB_545460AB: state 0x1C
	//  + SetSleepTime(1.0f). States 0x1C/0x1D gate 0x1D:
	//  params[0x10] clear -> flag bit2 sets; Helper_62E140
	//  0x90 (gate 0x1E), 0x94 (gate 0x1F), 0x98 (gate
	//  0x20) -> LAB_545460AB. Pop tail: stack -= 15, pop.
	static void Handler_544A40(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 0xf; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x20)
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		Node* const parent = ParentNode(node);
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		auto sleepTail = [&]() {
			thread->SetCurrentStackState(0x1c);
			thread->SetSleepTime(1.0f, false);
		};
		auto flagSetBit2 = [&](Node* target) {
			if (target)
			{
				const uint32_t flags = target->m_Flags.m_Flags & 0xfff;
				if (((flags >> 2) & 1) == 0)
					target->SetFlags((int)(flags + 4));
			}
		};
		auto findSeat = [&](const char* name) -> Node* {
			Node* const found = node ? node->FindNode(name) : nullptr;
			if (node)
				node->_86B4B0(0xd);
			SetParamWord(node, 0x38, (uint32_t)(uintptr_t)found);
			return found;
		};
		if (state == 0)
		{
			thread->AdjustStackSize(0xf);
			slotF(0xb) = 0.0f;
			slotF(0xc) = 0.0f;
			slotF(0xd) = 0.0f;
			slotF(0xe) = 1.0f;
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0x35);
			{
				uint32_t buf[1] = { ParamWord(node, 0x20) };
				if (node20)
					node20->IgnoreNode((int*)buf);
			}
			if (!gate(1))
				return;
			{
				uint32_t buf[1] = { ParamWord(node, 0x14) };
				if (node14)
					node14->IgnoreNode((int*)buf);
			}
			if (!gate(2))
				return;
			{
				uint32_t buf[1] = { 0 };
				SendScript_869E60(ParamNode(node20, 0x5c), -7, buf);
			}
			if (!gate(3))
				return;
			if (MotionLayer* const motion = MotionParent(node))
				motion->SetUpdateAbsolute(true);
			if (parent)
				parent->_86B4B0(9);
			SetParamWord(parent, 0x34, 0);
			if (node18)
				node18->_86B4B0(0);
			SetParamWord(ParamNode(node18, 0x18), 0x24, 0);
			if (!gate(4))
				return;
			goto Case4Tail;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			{
				uint32_t buf[1] = { ParamWord(node, 0x14) };
				if (node14)
					node14->IgnoreNode((int*)buf);
			}
			if (!gate(2))
				return;
			{
				uint32_t buf[1] = { 0 };
				SendScript_869E60(ParamNode(node20, 0x5c), -7, buf);
			}
			if (!gate(3))
				return;
			goto Case3Body;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			{
				uint32_t buf[1] = { 0 };
				SendScript_869E60(ParamNode(node20, 0x5c), -7, buf);
			}
			if (!gate(3))
				return;
			goto Case3Body;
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
			goto Case4Tail;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			if (slotF(5) != 0.0f)
			{
				Node* const slot5Node = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(5);
				thread->CurrentLocalSlot(4) = (int)NodeWordVal(slot5Node, 0x44);
			}
			goto LModeTop;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			flagSetBit2(ParamNode(ParamNode(node, 0x1c), 0x20));
			flagSetBit2(ParamNode(ParamNode(node, 0x1c), 0x24));
			goto CommonTop;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			{
				float buf[3] = { 0.0f, 3.0f, 0.0f };
				*(uint32_t*)buf = 7;
				SendScript_869E60(ParamNode(node20, 0x9c), -3, buf);
			}
			if (!gate(8))
				return;
			goto CommonTop;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto CommonTop;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			{
				float buf[3] = { 0.0f, 3.0f, 0.0f };
				*(uint32_t*)buf = 2;
				SendScript_869E60(ParamNode(node20, 0x9c), -3, buf);
			}
			if (!gate(0xb))
				return;
			goto CommonTop;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			{
				float buf[3] = { 0.0f, 3.0f, 0.0f };
				*(uint32_t*)buf = 2;
				SendScript_869E60(ParamNode(node20, 0x9c), -3, buf);
			}
			if (!gate(0xb))
				return;
			goto CommonTop;
		}
		if (state == 11)
		{
			if (!gate(0xb))
				return;
			goto CommonTop;
		}
		if (state == 12)
		{
			if (!gate(0xc))
				return;
			{
				float buf[3] = { 0.0f, 3.0f, 0.0f };
				*(uint32_t*)buf = 9;
				SendScript_869E60(ParamNode(node20, 0x9c), -3, buf);
			}
			if (!gate(0xe))
				return;
			goto CommonTop;
		}
		if (state == 13)
		{
			if (!gate(0xd))
				return;
			{
				float buf[3] = { 0.0f, 3.0f, 0.0f };
				*(uint32_t*)buf = 9;
				SendScript_869E60(ParamNode(node20, 0x9c), -3, buf);
			}
			if (!gate(0xe))
				return;
			goto CommonTop;
		}
		if (state == 14)
		{
			if (!gate(14))
				return;
			goto CommonTop;
		}
		if (state == 15)
		{
			if (!gate(15))
				return;
			goto L94;
		}
		if (state == 16)
		{
			if (!gate(16))
				return;
			goto L98;
		}
		if (state == 17)
		{
			if (!gate(17))
				return;
			goto LDispatch;
		}
		if (state == 18)
		{
			if (!gate(18))
				return;
			goto LSend14;
		}
		if (state == 19)
		{
			if (!gate(19))
				return;
			goto LParams38;
		}
		if (state == 20)
		{
			if (!gate(20))
				return;
			goto LSlot7;
		}
		if (state == 21)
		{
			if (!gate(21))
				return;
			goto LWorldOrient;
		}
		if (state == 22)
		{
			if (!gate(22))
				return;
			goto LConv;
		}
		if (state == 23)
		{
			if (!gate(23))
				return;
			goto LSetOrient;
		}
		if (state == 24)
		{
			if (!gate(24))
				return;
			goto LSendMinus5;
		}
		if (state == 25)
		{
			if (!gate(25))
				return;
			goto LMarker2a;
		}
		if (state == 26)
		{
			if (!gate(26))
				return;
			goto LQuatBlock;
		}
		if (state == 27)
		{
			if (!gate(27))
				return;
			sleepTail();
			return;
		}
		if (state == 28 || state == 29)
		{
			if (!gate(0x1d))
				return;
			goto LReturnFlags;
		}
		if (state == 30)
		{
			if (!gate(30))
				return;
			goto L94Return;
		}
		if (state == 31)
		{
			if (!gate(31))
				return;
			goto L98Return;
		}
		//  state 32
		if (!gate(32))
			return;
		sleepTail();
		return;
	Case3Body:
		if (MotionLayer* const motion = MotionParent(node))
			motion->SetUpdateAbsolute(true);
		if (parent)
			parent->_86B4B0(9);
		SetParamWord(parent, 0x34, 0);
		if (node18)
			node18->_86B4B0(0);
		SetParamWord(ParamNode(node18, 0x18), 0x24, 0);
		if (!gate(4))
			return;
	Case4Tail:
		slotF(0) = 0.0f;
		{
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			slotF(1) = zeroVec.x;
			slotF(2) = zeroVec.y;
			slotF(3) = zeroVec.z;
		}
		if (ParamWord(ParamNode(node20, 0x24), 0x18) != 0)
		{
			Node* const cache470 = ParamNode(CacheScriptNode, 0x470);
			if (cache470)
				cache470->_86B4B0(0xfc);
			uint32_t idx = 0;
			PollWord_86A6A0(ParamNode(node20, 0x24), 0x2af, idx);
			Node* const elemNode = ListElemNode65(ParamWord(CacheScriptNode, 0x470), (int)idx);
			float adaF = 0.0f;
			PollFloat_86A6A0(elemNode, 0xada, adaF);
			slotF(2) += adaF;
			slotF(3) += 0.05f;
		}
		thread->CurrentLocalSlot(4) = (int)ParamWord(node, 0x14);
		if (ParamWord(ParamNode(node14, 0x20), 0x18) != 0)
		{
			Node* const cache438 = ParamNode(CacheScriptNode, 0x438);
			if (cache438)
				cache438->_86B4B0(0xee);
			uint32_t idx = 0;
			PollWord_86A6A0(ParamNode(node14, 0x20), 0x2af, idx);
			const uint32_t elem = ListElemByType(65, ParamWord(CacheScriptNode, 0x438), (int)idx);
			if (elem == 0)
			{
				{
					uint32_t tbuf[3] = { 0, 1, 4 };
					Entity* const scene = node ? node->GetScene() : nullptr;
					if (scene)
						((Node*)scene)->TriggerScript(0x49, 0x4e, (const uint8_t*)tbuf);
					thread->CurrentLocalSlot(5) = (int)tbuf[0];
				}
				if (!gate(5))
					return;
			Case5Tail:
				if (slotF(5) != 0.0f)
				{
					Node* const slot5Node = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(5);
					thread->CurrentLocalSlot(4) = (int)NodeWordVal(slot5Node, 0x44);
				}
			}
			else
			{
				if (cache438)
					cache438->_86B4B0(0xee);
				uint32_t idx2 = 0;
				PollWord_86A6A0(ParamNode(node14, 0x20), 0x2af, idx2);
				thread->CurrentLocalSlot(4) = (int)ListElemByType(65, ParamWord(CacheScriptNode, 0x438), (int)idx2);
			}
		}
	LModeTop:
		{
			const uint32_t mode = ParamWord(node, 0x10);
			if (mode == 0)
			{
				Node* const seat48 = ParamNode(ParamNode(node14, 0x48), 0x18);
				const uint32_t seatByte = seat48 ? *(const uint8_t*)((const char*)seat48 + 0x284) : 0;
				if (seatByte == 0)
				{
					if (node)
						node->_86B4B0(0xc);
					Node* const n34 = (Node*)(uintptr_t)ParamWord(node, 0x34);
					const uint32_t qvword = n34 ? StructWord((uint32_t)(uintptr_t)n34, 4) : 0;
					slotF(0) = qvword ? *(const float*)(uintptr_t)StructWord(qvword, 4) : 0.0f;
				}
				else
				{
					slotF(0) = ParamFloat(CacheScriptNode, 0x7e0);
				}
				findSeat("Driver_Player");
				if (!gate(6))
					return;
				flagSetBit2(ParamNode(ParamNode(node, 0x1c), 0x20));
				flagSetBit2(ParamNode(ParamNode(node, 0x1c), 0x24));
			}
			else if (mode == 1)
			{
				thread->CurrentLocalSlot(0) = (int)ParamWord(CacheScriptNode, 0x818);
				findSeat("Passenger_01");
				if (!gate(7))
					return;
				{
					float buf[3] = { 0.0f, 3.0f, 0.0f };
					*(uint32_t*)buf = 7;
					SendScript_869E60(ParamNode(node20, 0x9c), -3, buf);
				}
				if (!gate(8))
					return;
			}
			else if (mode == 2)
			{
				thread->CurrentLocalSlot(0) = (int)ParamWord(CacheScriptNode, 0x818);
				if (findSeat("Passenger_02") == nullptr)
				{
					findSeat("Passenger_01");
					if (!gate(10))
						return;
				}
				else
				{
					findSeat("Passenger_02");
					if (!gate(9))
						return;
				}
				{
					float buf[3] = { 0.0f, 3.0f, 0.0f };
					*(uint32_t*)buf = 2;
					SendScript_869E60(ParamNode(node20, 0x9c), -3, buf);
				}
				if (!gate(0xb))
					return;
			}
			else if (mode == 3)
			{
				thread->CurrentLocalSlot(0) = (int)ParamWord(CacheScriptNode, 0x818);
				if (findSeat("Passenger_02") == nullptr)
				{
					findSeat("Passenger_01");
					if (!gate(0xd))
						return;
				}
				else
				{
					findSeat("Passenger_03");
					if (!gate(0xc))
						return;
				}
				{
					float buf[3] = { 0.0f, 3.0f, 0.0f };
					*(uint32_t*)buf = 9;
					SendScript_869E60(ParamNode(node20, 0x9c), -3, buf);
				}
				if (!gate(0xe))
					return;
			}
		}
	CommonTop:
		if (ParamWord(ParamNode(node20, 0x18), 0x90) != 0)
		{
			int slotWord = (int)ParamWord(ParamNode(node20, 0x18), 0x90);
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slotWord);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!gate(15))
				return;
		}
	L94:
		if (ParamWord(ParamNode(node20, 0x18), 0x94) != 0)
		{
			int slotWord = (int)ParamWord(ParamNode(node20, 0x18), 0x94);
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slotWord);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!gate(16))
				return;
		}
	L98:
		if (ParamWord(ParamNode(node20, 0x18), 0x98) == 0)
		{
			sleepTail();
			return;
		}
		{
			int slotWord = (int)ParamWord(ParamNode(node20, 0x18), 0x98);
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slotWord);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!gate(17))
				return;
		}
	LDispatch:
		{
			uint32_t buf[2] = { (uint32_t)thread->CurrentLocalSlot(0), ParamWord(CacheScriptNode, 0x1fc) };
			thread->CurrentLocalSlot(4) = 0;
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(18))
			return;
	LSend14:
		{
			uint32_t buf[1] = { 3 };
			SendScript_869E60(node14, -14, buf);
		}
		if (!gate(19))
			return;
	LParams38:
		if (ParamWord(node, 0x38) == 0)
		{
			findSeat("Driver_Player");
			if (!gate(20))
				return;
		}
	LSlot7:
		slotF(7) = 0.0f;
		if (ParamWord(ParamNode(node20, 0x18), 0x24) != 0)
		{
			Node* const cache470 = ParamNode(CacheScriptNode, 0x470);
			if (cache470)
				cache470->_86B4B0(0xfc);
			uint32_t idx = 0;
			PollWord_86A6A0(ParamNode(node20, 0x24), 0x2af, idx);
			Node* const elemNode = ListElemNode65(ParamWord(CacheScriptNode, 0x470), (int)idx);
			float adaF = 0.0f;
			PollFloat_86A6A0(elemNode, 0xada, adaF);
			slotF(7) = adaF;
		}
		{
			Vector4f wp;
			Node* const seat38 = (Node*)(uintptr_t)ParamWord(node, 0x38);
			if (seat38)
				seat38->GetWorldPos(wp);
			slotF(8) = wp.x;
			slotF(9) = wp.y - slotF(7) * 0.7f;
			slotF(10) = wp.z;
		}
		if (!gate(21))
			return;
	LWorldOrient:
		{
			float orient[4] = {};
			if (node20)
				node20->GetWorldOrient((int*)orient);
			slotF(0xb) = orient[0];
			slotF(0xc) = orient[1];
			slotF(0xd) = orient[2];
			slotF(0xe) = orient[3];
		}
		if (!gate(22))
			return;
	LConv:
		{
			float conv[4] = { slotF(1), slotF(2), slotF(3), 0.0f };
			if (node20)
				node20->ConvertDirectionToWorldSpaceV4((int*)conv);
			slotF(8) += conv[0];
			slotF(9) += conv[1];
			slotF(10) += conv[2];
			if (MotionLayer* const motion = MotionParent(node))
				motion->SetWorldEndPos(Vector4f(slotF(8), slotF(9), slotF(10), 0.0f));
		}
		if (!gate(23))
			return;
	LSetOrient:
		if (MotionLayer* const motion = MotionParent(node))
		{
			float tq[4] = { slotF(0xb), slotF(0xc), slotF(0xd), slotF(0xe) };
			motion->SetWorldEndOrient(*reinterpret_cast<Orientation*>(tq));
		}
		if (AnimLayer* const anim = AnimParent(node))
		{
			anim->SetCrossBlendSpeed(0.0f);
			anim->SetTargetCrossBlendFactor(1.0f);
		}
		{
			float oneF = 1.0f;
			if (parent)
				parent->_86A250(0x4b, &oneF);
		}
		if (!gate(24))
			return;
	LSendMinus5:
		{
			uint32_t buf[1] = { ParamWord(node, 0x20) };
			SendScript_869E60(node20, -5, buf);
		}
		if (!gate(25))
			return;
	LMarker2a:
		{
			Node* const node18_18 = ParamNode(node18, 0x18);
			if (node18)
				node18->_86B4B0(0x2a);
			SetParamWord(node18_18, 0x144, ParamWord(node, 0x38));
			if (node18)
				node18->_86B4B0(0x33);
			SetParamWord(node18_18, 0x1ac, 0);
			if (node18)
				node18->_86B4B0(0x29);
			SetParamWord(node18_18, 0x140, ParamWord(node, 0x14));
			if (node18)
				node18->_86B4B0(0x2c);
			SetParamWord(node18_18, 0x154, 0);
		}
		{
			Vector4f endPos;
			if (MotionLayer* const motion = MotionParent(node))
				motion->GetWorldEndPos(endPos);
			float conv[4] = { endPos.x, endPos.y, endPos.z, endPos.a };
			if (node18)
			{
				Vector4f outV;
				node18->ConvertFromWorldSpace(outV, *reinterpret_cast<Vector4f*>(conv));
				std::memcpy(conv, &outV, sizeof(conv));
			}
			Node* const node18_18 = ParamNode(node18, 0x18);
			if (node18)
				node18->_86B4B0(0x2d);
			SetParamFloat(node18_18, 0x158, conv[0]);
			SetParamFloat(node18_18, 0x15c, conv[1]);
			SetParamFloat(node18_18, 0x160, conv[2]);
		}
		if (!gate(26))
			return;
	LQuatBlock:
		{
			Orientation endOrient;
			if (MotionLayer* const motion = MotionParent(node))
				motion->GetWorldEndOrient(endOrient);
			float eo[4];
			std::memcpy(eo, &endOrient, sizeof(eo));
			float wo[4] = {};
			if (node20)
				node20->GetWorldOrient((int*)wo);
			float conjQ[4] = { -wo[0], -wo[1], -wo[2], wo[3] };
			float res[4];
			QuatMul(eo, conjQ, res);
			Node* const node18_18 = ParamNode(node18, 0x18);
			if (node18)
				node18->_86B4B0(0x2e);
			SetParamFloat(node18_18, 0x164, res[0]);
			SetParamFloat(node18_18, 0x168, res[1]);
			SetParamFloat(node18_18, 0x16c, res[2]);
			SetParamFloat(node18_18, 0x170, res[3]);
		}
		if (!gate(27))
			return;
		sleepTail();
		return;
	LReturnFlags:
		if (ParamWord(node, 0x10) == 0)
		{
			flagSetBit2(ParamNode(ParamNode(node, 0x1c), 0x20));
			flagSetBit2(ParamNode(ParamNode(node, 0x1c), 0x24));
		}
		if (ParamWord(ParamNode(node20, 0x18), 0x90) != 0)
		{
			int slotWord = (int)ParamWord(ParamNode(node20, 0x18), 0x90);
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slotWord);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!gate(30))
				return;
		}
	L94Return:
		if (ParamWord(ParamNode(node20, 0x18), 0x94) != 0)
		{
			int slotWord = (int)ParamWord(ParamNode(node20, 0x18), 0x94);
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slotWord);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!gate(31))
				return;
		}
	L98Return:
		if (ParamWord(ParamNode(node20, 0x18), 0x98) == 0)
		{
			sleepTail();
			return;
		}
		{
			int slotWord = (int)ParamWord(ParamNode(node20, 0x18), 0x98);
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slotWord);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!gate(32))
				return;
		}
		sleepTail();
	}

	//  Purpose: native @0x62BFF0 flag helper (thread, pair):
	//  polls props 0/1 on the current (Common) node; prop0
	//  == 9 && prop1 == 2 -> node from prop 3, else prop0
	//  == 1 -> node from pair[1], else pair[0] = 1 and done.
	//  Node set: poll 0x372, TriggerGlobalScript 0x124
	//  {0,0} (buffer word0 may be written), pair[0] =
	//  word0; word0 == 0 -> poll 0x374 into pair[0] twice;
	//  result node flags bit2 set -> pair[0] = 0.
	static void Helper_62BFF0(ScriptThread*, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t result = 1;
		uint32_t p0 = 0, p1 = 0;
		PollWord_869E80(node, 0, p0);
		PollWord_869E80(node, 1, p1);
		Node* puVar3 = nullptr;
		if (p0 == 9 && p1 == 2)
		{
			uint32_t v = 0;
			PollWord_869E80(node, 3, v);
			puVar3 = (Node*)(uintptr_t)v;
		}
		else
		{
			uint32_t v = 0;
			PollWord_869E80(node, 0, v);
			if (v != 1)
			{
				pair[0] = result;
				return;
			}
			puVar3 = (Node*)(uintptr_t)pair[1];
		}
		if (puVar3)
		{
			uint32_t tmp372 = 0;
			PollWord_86A6A0(puVar3, 0x372, tmp372);
			uint32_t trigBuf[3] = { 0, 0, 0 };
			puVar3->TriggerGlobalScript(0x124, trigBuf);
			pair[0] = trigBuf[0];
			if (trigBuf[0] == 0)
			{
				uint32_t pv = pair[0];
				PollWord_86A6A0(puVar3, 0x374, pv);
				pair[0] = pv;
				if (pv != 0)
				{
					PollWord_86A6A0(puVar3, 0x374, pv);
					Node* const pvNode = (Node*)(uintptr_t)pv;
					if (pvNode && ((pvNode->m_Flags.m_Flags & 0xfff) >> 2 & 1) != 0)
						result = 0;
				}
			}
		}
		pair[0] = result;
	}

	//  Purpose: Handler native @0x5463E0 (thread handler
	//  for methods 0x194/0x254/0x313): jump table
	//  @0x547Fxx, states 0..0x28, 31 stack words. Slots:
	//  0 flag, 1-3 converted world pos, 4 poll-mode flag,
	//  5 seat index, 6-8 end pos, 9-12 end quat, 13 second
	//  seat node, 14-16 seat pos, 17-19 converted pos,
	//  20-22 converted seat pos, 23-25 world pos,
	//  26-29 identity/world quat, 30 timer int.
	//  State 0 adjusts 31, identity slots 9-12/26-29,
	//  marker 9 params[0x28] = 0, slot0 = 0, slots 1-3 =
	//  ConvertFromWorldSpace(world pos of parent,
	//  on params[0x14] node), gate 1. Slot0 = slot1 > 0;
	//  marker 3 params[0x10] = (params[0x20] params[0x14]
	//  == 4); marker 0xE params[0x3C] = 0. Params[0x20]
	//  params[0x14] == 7 branch: params[0x14] clear ->
	//  LAB_546760 (params[0x3C] set -> send -8 to Cache294
	//  node, gate 5); else send -14 {0} to params[0x18]
	//  params[0x4C] node (marker 0xE store), gate 2;
	//  params[0x3C] set -> Helper_62BFF0 (Common node),
	//  marker 0xE store, gate 3; params[0x3C] clear ->
	//  send -31 to params[0x14] params[0x4C] node, gate 4,
	//  LAB_546760; set -> LAB_546767 (send -8 path).
	//  Slot4 = 1; poll 0x2AF mode on params[0x14]
	//  params[0x20] node: modes {0xC,0x15,0x16,0x1E} ->
	//  slot4 = 0 when slot0 == 0; modes {2,0x19,0x1A} ->
	//  slot0 = 0. Seat byte (params[0x14] params[0x48]
	//  node +0x284): clear && params[0x3C] clear &&
	//  params[0x10] != 1 && slot0 == 0 -> marker 0xC,
	//  dispatch 0x5E {params[0x34] chain word, Cache1FC}
	//  on parent, gate 7; else dispatch {Cache820,
	//  Cache1FC}, gate 6. Seat byte set -> dispatch
	//  {Cache7E0, Cache1FC}, gate 8. Send -14 {3} to
	//  params[0x14] node, gate 9, slot5 = 2, parent end
	//  pos/orient into slots 6-12. Params[0x3C]==1 ||
	//  params[0x10]==1 -> Passenger_01 into params[0x38]
	//  (gate 10), slot5 = 3; else Driver_Player into
	//  params[0x38] (gate 11), slot0 set -> Passenger_01
	//  into slot13 (gate 12), slot5 = 3. World pos of
	//  params[0x38] seat node into slots 23-25, gate 13;
	//  slot13 clear -> slots 14-16 = slots 23-25; else
	//  world pos again into slots 14-16, gate 14. World
	//  orient of params[0x20] node into slots 26-29,
	//  gate 15. SetWorldEndPos(parent, slots 14-16),
	//  SetWorldEndOrient(parent, slots 26-29), send -5
	//  {params[0x20] word} to params[0x20] node, gate 16.
	//  Markers 0x2A/0x33/0x29/0x2C into params[0x18]
	//  params[0x18] params (144=params[0x38], 1AC=0,
	//  140=params[0x14], 154=0); params[0x144] clear ->
	//  send -5 again, gate 17, markers again with
	//  144=params[0x14]. Params[0x14] params[0x54] set &&
	//  params[0x3C] clear && params[0x20] params[0x14]==7
	//  -> send -32 to the 0x54 node, gate 18. Convert
	//  slots 14-16 and 23-25 from world on params[0x18]
	//  node into slots 20-22 / 17-19 (gates 19/20);
	//  parent end pos converted into params[0x18]
	//  params[0x158..160] (marker 0x2D, gate 21); quat
	//  result endOrient (x) conj(worldOrient) into
	//  params[0x164..170] (marker 0x2E, gate 22). Seat
	//  byte clear: slot4 clear -> state 0x19 + sleep
	//  1.0; else state 0x17 + sleep 0.32. LAB_547608
	//  (states 0x17/0x18 gate 0x18, 0x19/0x1A gate 0x1A):
	//  params[0x54] set -> send -21 to it, gate 0x1B;
	//  send -13 {slot5} to params[0x14] node, gate 0x1C;
	//  send -12 {slot5}, gate 0x1D; slot4 clear -> state
	//  0x20 + sleep 1.12; else state 0x1E + sleep 0.96.
	//  States 0x1E/0x1F gate 0x1F, 0x20/0x21 gate 0x21 ->
	//  LAB_547768: send -13 {slot5}, gate 0x22 -> state
	//  0x23 + sleep 0.25. States 0x23/0x24 gate 0x24;
	//  params[0x54] set -> send -26 to it, gate 0x25.
	//  State 0x25 gate 0x25. Final: params[0x54] set &&
	//  params[0x3C] clear && params[0x20] params[0x14]==7
	//  -> send -39 to the 0x54 node, gate 0x26. Slot30 =
	//  0. LAB_5478BD (states 0x27/0x28 gate 0x28): timer
	//  += TimePassed*2.5; >= 1 -> SetWorldEndPos(parent,
	//  slots 23-25), marker 0x2D stores slots 17-19,
	//  SetWorldEndOrient(parent, slots 26-29), state
	//  0x29 + sleep -1; else lerp pos/orient blends
	//  (SetWorldEndPos, marker 0x2D stores, slerp
	//  SetWorldEndOrient), state 0x27 + frame-wait.
	//  States 0x29/0x2A gate 0x2A pop-only. Pop tail:
	//  stack -= 31, pop.
	static void Handler_5463E0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 0x1f; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x2a)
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		Node* const parent = ParentNode(node);
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		Node* node18_18H = nullptr;
		uint32_t bufH[2] = {};
		auto sleepState = [&](const int nextState, const float secs) {
			thread->SetCurrentStackState(nextState);
			thread->SetSleepTime(secs, false);
		};
		auto findSeat = [&](const char* name) -> Node* {
			Node* const found = node ? node->FindNode(name) : nullptr;
			if (node)
				node->_86B4B0(0xd);
			SetParamWord(node, 0x38, (uint32_t)(uintptr_t)found);
			return found;
		};
		if (state == 0)
		{
			thread->AdjustStackSize(0x1f);
			slotF(9) = 0.0f;
			slotF(10) = 0.0f;
			slotF(11) = 0.0f;
			slotF(12) = 1.0f;
			slotF(0x1a) = 0.0f;
			slotF(0x1b) = 0.0f;
			slotF(0x1c) = 0.0f;
			slotF(0x1d) = 1.0f;
			if (node)
				node->_86B4B0(9);
			SetParamWord(node, 0x28, 0);
			thread->CurrentLocalSlot(0) = 0;
			{
				Vector4f wp;
				if (parent)
					parent->GetWorldPos(wp);
				float conv[4] = { wp.x, wp.y, wp.z, wp.x };
				if (node14)
				{
					Vector4f outV;
					node14->ConvertFromWorldSpace(outV, *reinterpret_cast<Vector4f*>(conv));
					std::memcpy(conv, &outV, sizeof(conv));
				}
				thread->CurrentLocalSlot(1) = (int)conv[0];
				thread->CurrentLocalSlot(2) = (int)conv[1];
				thread->CurrentLocalSlot(3) = (int)conv[2];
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
			goto Case2Tail;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			if (ParamWord(node, 0x3c) == 0)
			{
				SendScript_869E60(ParamNode(node14, 0x4c), -31, nullptr);
				if (!gate(4))
					return;
				goto Lab6760;
			}
			goto Lab6767;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto Lab6760;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto LSlot1;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto LSend14_3;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto LSend14_3;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto LSend14_3;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto LSlot5;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			thread->CurrentLocalSlot(5) = 3;
			goto LWorldPosSeat;
		}
		if (state == 11)
		{
			if (!gate(11))
				return;
			goto LAfterDriver;
		}
		if (state == 12)
		{
			if (!gate(12))
				return;
			if (thread->CurrentLocalSlot(0) != 0)
			{
				thread->CurrentLocalSlot(5) = 3;
				goto LWorldPosSeat;
			}
			goto LWorldPosSeat;
		}
		if (state == 13)
		{
			if (!gate(13))
				return;
			goto LSlot13Check;
		}
		if (state == 14)
		{
			if (!gate(14))
				return;
			goto LWorldOrient;
		}
		if (state == 15)
		{
			if (!gate(15))
				return;
			goto LSetEnd;
		}
		if (state == 16)
		{
			if (!gate(16))
				return;
			goto LMarkers;
		}
		if (state == 17)
		{
			if (!gate(17))
				return;
			goto LMarkers2;
		}
		if (state == 18)
		{
			if (!gate(18))
				return;
			goto LConvert1;
		}
		if (state == 19)
		{
			if (!gate(19))
				return;
			goto LConvert2;
		}
		if (state == 20)
		{
			if (!gate(20))
				return;
			goto LEndPosConv;
		}
		if (state == 21)
		{
			if (!gate(21))
				return;
			goto LQuatRes;
		}
		if (state == 22)
		{
			if (!gate(22))
				return;
			goto LSeatByteCheck;
		}
		if (state == 23 || state == 24)
		{
			if (!gate(0x18))
				return;
			goto Lab7608;
		}
		if (state == 25 || state == 26)
		{
			if (!gate(0x1a))
				return;
			goto Lab7608;
		}
		if (state == 27)
		{
			if (!gate(27))
				return;
			goto Lab7608Tail;
		}
		if (state == 28)
		{
			if (!gate(28))
				return;
			goto LSend12;
		}
		if (state == 29)
		{
			if (!gate(29))
				return;
			goto LSlot4Sleep;
		}
		if (state == 30 || state == 31)
		{
			if (!gate(0x1f))
				return;
			goto Lab7768;
		}
		if (state == 32 || state == 33)
		{
			if (!gate(0x21))
				return;
			goto Lab7768;
		}
		if (state == 34)
		{
			if (!gate(34))
				return;
			goto Lab777a6;
		}
		if (state == 35 || state == 36)
		{
			if (!gate(0x24))
				return;
			goto L54Gate25;
		}
		if (state == 37)
		{
			if (!gate(37))
				return;
			goto LFinal39;
		}
		if (state == 38)
		{
			if (!gate(38))
				return;
			goto LTimerZero;
		}
		if (state == 39 || state == 40)
		{
			if (!gate(0x28))
				return;
			goto Lab78bd;
		}
		//  states 0x29/0x2A
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x2a);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Case1Body:
		if (slotF(1) > 0.0f)
			thread->CurrentLocalSlot(0) = 1;
		if (node)
			node->_86B4B0(3);
		SetParamWord(node, 0x10, 0);
		if (ParamWord(ParamNode(node20, 0x18), 0x14) == 4)
		{
			if (node)
				node->_86B4B0(3);
			SetParamWord(node, 0x10, 1);
		}
		if (node)
			node->_86B4B0(0xe);
		SetParamWord(node, 0x3c, 0);
		if (ParamWord(ParamNode(node20, 0x18), 0x14) != 7)
			goto LSlot1;
		if (ParamWord(node, 0x14) == 0)
			goto Lab6760;
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node18, 0x4c), -14, buf);
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x3c, buf[0]);
		}
		if (!gate(2))
			return;
	Case2Tail:
		if (ParamWord(node, 0x3c) != 0)
		{
			uint32_t pair[2] = { 0, ParamWord(node, 0x14) };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62BFF0(thread, pair);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x3c, pair[0]);
			if (!gate(3))
				return;
		Case3Tail:
			if (ParamWord(node, 0x3c) == 0)
			{
				SendScript_869E60(ParamNode(node14, 0x4c), -31, nullptr);
				if (!gate(4))
					return;
				goto Lab6760;
			}
			goto Lab6767;
		}
		goto LSlot1;
	Lab6760:
		if (ParamWord(node, 0x3c) == 0)
			goto LSlot1;
	Lab6767:
		SendScript_869E60(ParamNode(CacheScriptNode, 0x294), -8, nullptr);
		if (!gate(5))
			return;
	LSlot1:
		thread->CurrentLocalSlot(4) = 1;
		if (ParamWord(ParamNode(node14, 0x20), 0x18) != 0)
		{
			uint32_t modeW = 0;
			PollWord_86A6A0(ParamNode(node14, 0x20), 0x2af, modeW);
			if (modeW == 0xc || modeW == 0x15 || modeW == 0x16 || modeW == 0x1e)
			{
				if (thread->CurrentLocalSlot(0) == 0)
					thread->CurrentLocalSlot(4) = 0;
			}
			else if (modeW == 2 || modeW == 0x19 || modeW == 0x1a)
			{
				thread->CurrentLocalSlot(0) = 0;
			}
		}
		{
			Node* const seat48 = ParamNode(ParamNode(node14, 0x48), 0x18);
			const uint32_t seatByte = seat48 ? *(const uint8_t*)((const char*)seat48 + 0x284) : 0;
			if (seatByte == 0)
			{
				if (ParamWord(node, 0x3c) == 0 && ParamWord(node, 0x10) != 1 && thread->CurrentLocalSlot(0) == 0)
				{
					if (node)
						node->_86B4B0(0xc);
					Node* const n34 = (Node*)(uintptr_t)ParamWord(node, 0x34);
					const uint32_t qvword = n34 ? StructWord((uint32_t)(uintptr_t)n34, 4) : 0;
					const uint32_t seatWord = qvword ? StructWord(qvword, 4) : 0;
					uint32_t buf[2] = { seatWord, ParamWord(CacheScriptNode, 0x1fc) };
					if (parent)
						parent->_86A250(0x5e, buf);
					if (!gate(7))
						return;
				}
				else
				{
					uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x820), ParamWord(CacheScriptNode, 0x1fc) };
					if (parent)
						parent->_86A250(0x5e, buf);
					if (!gate(6))
						return;
				}
			}
			else
			{
				uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7e0), ParamWord(CacheScriptNode, 0x1fc) };
				if (parent)
					parent->_86A250(0x5e, buf);
				if (!gate(8))
					return;
			}
		}
	LSend14_3:
		{
			uint32_t buf[1] = { 3 };
			SendScript_869E60(node14, -14, buf);
		}
		if (!gate(9))
			return;
	LSlot5:
		thread->CurrentLocalSlot(5) = 2;
		if (MotionLayer* const motion = MotionParent(node))
		{
			Vector4f endPos;
			motion->GetWorldEndPos(endPos);
			slotF(6) = endPos.x;
			slotF(7) = endPos.y;
			slotF(8) = endPos.z;
			Orientation endOrient;
			motion->GetWorldEndOrient(endOrient);
			float eo[4];
			std::memcpy(eo, &endOrient, sizeof(eo));
			slotF(9) = eo[0];
			slotF(10) = eo[1];
			slotF(11) = eo[2];
			slotF(12) = eo[3];
		}
		if (ParamWord(node, 0x3c) == 1 || ParamWord(node, 0x10) == 1)
		{
			thread->CurrentLocalSlot(0) = 1;
			findSeat("Passenger_01");
			if (!gate(10))
				return;
			thread->CurrentLocalSlot(5) = 3;
		}
		else
		{
			findSeat("Driver_Player");
			if (!gate(11))
				return;
		LAfterDriver:
			if (thread->CurrentLocalSlot(0) != 0)
			{
				Node* const found = node ? node->FindNode("Passenger_01") : nullptr;
				thread->CurrentLocalSlot(0xd) = (int)(uintptr_t)found;
				if (!gate(12))
					return;
				thread->CurrentLocalSlot(5) = 3;
			}
		}
	LWorldPosSeat:
		{
			Vector4f wp;
			Node* const seat38 = (Node*)(uintptr_t)ParamWord(node, 0x38);
			if (seat38)
				seat38->GetWorldPos(wp);
			slotF(0x17) = wp.x;
			slotF(0x18) = wp.y;
			slotF(0x19) = wp.z;
		}
		if (!gate(13))
			return;
	LSlot13Check:
		if (thread->CurrentLocalSlot(0xd) == 0)
		{
			slotF(0xe) = slotF(0x17);
			slotF(0xf) = slotF(0x18);
			slotF(0x10) = slotF(0x19);
		}
		else
		{
			Vector4f wp;
			Node* const seat38 = (Node*)(uintptr_t)ParamWord(node, 0x38);
			if (seat38)
				seat38->GetWorldPos(wp);
			slotF(0xe) = wp.x;
			slotF(0xf) = wp.y;
			slotF(0x10) = wp.z;
			if (!gate(14))
				return;
		}
	LWorldOrient:
		{
			float orient[4] = {};
			if (node20)
				node20->GetWorldOrient((int*)orient);
			slotF(0x1a) = orient[0];
			slotF(0x1b) = orient[1];
			slotF(0x1c) = orient[2];
			slotF(0x1d) = orient[3];
		}
		if (!gate(15))
			return;
	LSetEnd:
		if (MotionLayer* const motion = MotionParent(node))
		{
			motion->SetWorldEndPos(Vector4f(slotF(0xe), slotF(0xf), slotF(0x10), 0.0f));
			float tq[4] = { slotF(0x1a), slotF(0x1b), slotF(0x1c), slotF(0x1d) };
			motion->SetWorldEndOrient(*reinterpret_cast<Orientation*>(tq));
		}
		{
			uint32_t buf[1] = { ParamWord(node, 0x20) };
			SendScript_869E60(node20, -5, buf);
		}
		if (!gate(16))
			return;
	LMarkers:
		{
			node18_18H = ParamNode(node18, 0x18);
			if (node18)
				node18->_86B4B0(0x2a);
			SetParamWord(node18_18H, 0x144, ParamWord(node, 0x38));
			if (node18)
				node18->_86B4B0(0x33);
			SetParamWord(node18_18H, 0x1ac, 0);
			if (node18)
				node18->_86B4B0(0x29);
			SetParamWord(node18_18H, 0x140, ParamWord(node, 0x14));
			if (node18)
				node18->_86B4B0(0x2c);
			SetParamWord(node18_18H, 0x154, 0);
			if (ParamWord(node18_18H, 0x144) == 0)
			{
				bufH[0] = ParamWord(node, 0x20);
				SendScript_869E60(node20, -5, bufH);
				if (!gate(17))
					return;
			LMarkers2:
				if (node18)
					node18->_86B4B0(0x2a);
				SetParamWord(node18_18H, 0x144, ParamWord(node, 0x14));
				if (node18)
					node18->_86B4B0(0x33);
				SetParamWord(node18_18H, 0x1ac, 0);
				if (node18)
					node18->_86B4B0(0x29);
				SetParamWord(node18_18H, 0x140, ParamWord(node, 0x14));
			}
		}
		if (ParamWord(ParamNode(node14, 0x18), 0x54) != 0 && ParamWord(node, 0x3c) == 0 && ParamWord(ParamNode(node20, 0x18), 0x14) == 7)
		{
			SendScript_869E60(ParamNode(node14, 0x54), -32, nullptr);
			if (!gate(18))
				return;
		}
	LConvert1:
		{
			float conv[4] = { slotF(0xe), slotF(0xf), slotF(0x10), 0.0f };
			if (node18)
			{
				Vector4f outV;
				node18->ConvertFromWorldSpace(outV, *reinterpret_cast<Vector4f*>(conv));
				std::memcpy(conv, &outV, sizeof(conv));
			}
			slotF(0x14) = conv[0];
			slotF(0x15) = conv[1];
			slotF(0x16) = conv[2];
		}
		if (!gate(19))
			return;
	LConvert2:
		{
			float conv[4] = { slotF(0x17), slotF(0x18), slotF(0x19), 0.0f };
			if (node18)
			{
				Vector4f outV;
				node18->ConvertFromWorldSpace(outV, *reinterpret_cast<Vector4f*>(conv));
				std::memcpy(conv, &outV, sizeof(conv));
			}
			slotF(0x11) = conv[0];
			slotF(0x12) = conv[1];
			slotF(0x13) = conv[2];
		}
		if (!gate(20))
			return;
	LEndPosConv:
		{
			Vector4f endPos;
			if (MotionLayer* const motion = MotionParent(node))
				motion->GetWorldEndPos(endPos);
			float conv[4] = { endPos.x, endPos.y, endPos.z, endPos.a };
			if (node18)
			{
				Vector4f outV;
				node18->ConvertFromWorldSpace(outV, *reinterpret_cast<Vector4f*>(conv));
				std::memcpy(conv, &outV, sizeof(conv));
			}
			node18_18H = ParamNode(node18, 0x18);
			if (node18)
				node18->_86B4B0(0x2d);
			SetParamFloat(node18_18H, 0x158, conv[0]);
			SetParamFloat(node18_18H, 0x15c, conv[1]);
			SetParamFloat(node18_18H, 0x160, conv[2]);
		}
		if (!gate(21))
			return;
	LQuatRes:
		{
			Orientation endOrient;
			if (MotionLayer* const motion = MotionParent(node))
				motion->GetWorldEndOrient(endOrient);
			float eo[4];
			std::memcpy(eo, &endOrient, sizeof(eo));
			float wo[4] = {};
			if (node20)
				node20->GetWorldOrient((int*)wo);
			float conjQ[4] = { -wo[0], -wo[1], -wo[2], wo[3] };
			float res[4];
			QuatMul(eo, conjQ, res);
			node18_18H = ParamNode(node18, 0x18);
			if (node18)
				node18->_86B4B0(0x2e);
			SetParamFloat(node18_18H, 0x164, res[0]);
			SetParamFloat(node18_18H, 0x168, res[1]);
			SetParamFloat(node18_18H, 0x16c, res[2]);
			SetParamFloat(node18_18H, 0x170, res[3]);
		}
		if (!gate(22))
			return;
	LSeatByteCheck:
		{
			Node* const seat48 = ParamNode(ParamNode(node14, 0x48), 0x18);
			const uint32_t seatByte = seat48 ? *(const uint8_t*)((const char*)seat48 + 0x284) : 0;
			if (seatByte == 0)
			{
				if (thread->CurrentLocalSlot(4) == 0)
				{
					sleepState(0x19, 1.0f);
					return;
				}
				sleepState(0x17, 0.32f);
				return;
			}
		}
		goto Lab7608;
	Lab7608:
		if (ParamWord(ParamNode(node14, 0x18), 0x54) != 0)
		{
			SendScript_869E60(ParamNode(node14, 0x54), -21, nullptr);
			if (!gate(27))
				return;
		}
	Lab7608Tail:
		{
			uint32_t buf[1] = { (uint32_t)thread->CurrentLocalSlot(5) };
			SendScript_869E60(node14, -13, buf);
		}
		if (!gate(28))
			return;
	LSend12:
		{
			uint32_t buf[1] = { (uint32_t)thread->CurrentLocalSlot(5) };
			SendScript_869E60(node14, -12, buf);
		}
		if (!gate(29))
			return;
	LSlot4Sleep:
		if (thread->CurrentLocalSlot(4) == 0)
		{
			sleepState(0x20, 1.12f);
			return;
		}
		sleepState(0x1e, 0.96f);
		return;
	Lab7768:
		{
			uint32_t buf[1] = { (uint32_t)thread->CurrentLocalSlot(5) };
			SendScript_869E60(node14, -13, buf);
		}
		if (!gate(34))
			return;
	Lab777a6:
		sleepState(0x23, 0.25f);
		return;
	L54Gate25:
		if (ParamWord(ParamNode(node14, 0x18), 0x54) != 0)
		{
			SendScript_869E60(ParamNode(node14, 0x54), -26, nullptr);
			if (!gate(37))
				return;
		}
		goto LFinal39;
	LFinal39:
		if (ParamWord(ParamNode(node14, 0x18), 0x54) != 0 && ParamWord(node, 0x3c) == 0 && ParamWord(ParamNode(node20, 0x18), 0x14) == 7)
		{
			SendScript_869E60(ParamNode(node14, 0x54), -39, nullptr);
			if (!gate(38))
				return;
		}
	LTimerZero:
		thread->CurrentLocalSlot(0x1e) = 0;
	Lab78bd:
		{
			float timerF = Scene::TimePassed * 2.5f + slotF(0x1e);
			thread->CurrentLocalSlot(0x1e) = (int)timerF;
			if (timerF >= 1.0f)
			{
				if (MotionLayer* const motion = MotionParent(node))
				{
					motion->SetWorldEndPos(Vector4f(slotF(0x17), slotF(0x18), slotF(0x19), 0.0f));
					float tq[4] = { slotF(0x1a), slotF(0x1b), slotF(0x1c), slotF(0x1d) };
					motion->SetWorldEndOrient(*reinterpret_cast<Orientation*>(tq));
				}
				{
					node18_18H = ParamNode(node18, 0x18);
					if (node18)
						node18->_86B4B0(0x2d);
					SetParamFloat(node18_18H, 0x158, slotF(0x11));
					SetParamFloat(node18_18H, 0x15c, slotF(0x12));
					SetParamFloat(node18_18H, 0x160, slotF(0x13));
				}
				thread->SetCurrentStackState(0x29);
				thread->SetSleepTime(-1.0f, false);
				return;
			}
			const float t = timerF;
			const float px = slotF(0x17) * t + slotF(0xe) * (1.0f - t);
			const float py = slotF(0x18) * t + slotF(0xf) * (1.0f - t);
			const float pz = slotF(0x19) * t + slotF(0x10) * (1.0f - t);
			if (MotionLayer* const motion = MotionParent(node))
			{
				motion->SetWorldEndPos(Vector4f(px, py, pz, 0.0f));
				const float px2 = slotF(0x11) * t + slotF(0x14) * (1.0f - t);
				const float py2 = slotF(0x12) * t + slotF(0x15) * (1.0f - t);
				const float pz2 = slotF(0x13) * t + slotF(0x16) * (1.0f - t);
				node18_18H = ParamNode(node18, 0x18);
				if (node18)
					node18->_86B4B0(0x2d);
				SetParamFloat(node18_18H, 0x158, px2);
				SetParamFloat(node18_18H, 0x15c, py2);
				SetParamFloat(node18_18H, 0x160, pz2);
				float q0[4] = { slotF(9), slotF(10), slotF(11), slotF(12) };
				float q1[4] = { slotF(0x1a), slotF(0x1b), slotF(0x1c), slotF(0x1d) };
				Helper_46C070(q0, q1, slotF(0x1e));
				motion->SetWorldEndOrient(*reinterpret_cast<Orientation*>(q1));
			}
		}
		frameWaitTail:
		thread->SetCurrentStackState(0x27);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Purpose: matrix-to-quaternion conversion (@0x46BB10,
	//  bird_aictrl Helper_46BB10 copy): standard trace-based
	//  conversion of a 4x4 row-major matrix to (x,y,z,w).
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

	//  Purpose: native @0x544380 (thread, buffer*): poll
	//  0x62C on the params[0x18] node, TriggerGlobalScript
	//  0x15F on it; when no saved callstack: poll 0xF5,
	//  parent MotionLayer vec (@0x4CEEF0 model: world end
	//  pos) length > 4 -> poll 0x62D + TriggerGlobalScript
	//  0x158 (bail); then poll 0xF5 + parent motion
	//  getters (@0x4CF430/@0x4CF3C0/@0x500C20/@0x932560/
	//  @0x4CF360(0) modelled on the parent MotionLayer /
	//  params[0x18] node with discarded out buffers).
	static void Helper_544380(ScriptThread* thread, float* buf)
	{
		Node* const node = thread->CurrentCallStackNode();
		Node* const node18 = ParamNode(node, 0x18);
		uint32_t outW = 0;
		PollWord_86A6A0(node18, 0x62c, outW);
		if (node18)
			node18->TriggerGlobalScript(0x15f, nullptr);
		if (thread->HasSavedCallStack())
			return;
		PollWord_86A6A0(node18, 0xf5, outW);
		Vector4f endPos;
		if (MotionLayer* const motion = MotionParent(node))
			motion->GetWorldEndPos(endPos);
		if (buf)
		{
			buf[0] = endPos.x;
			buf[1] = endPos.y;
			buf[2] = endPos.z;
		}
		const float len = sqrtf(endPos.x * endPos.x + endPos.y * endPos.y + endPos.z * endPos.z);
		if (len > 4.0f)
		{
			PollWord_86A6A0(node18, 0x62d, outW);
			if (node18)
				node18->TriggerGlobalScript(0x158, nullptr);
			if (thread->HasSavedCallStack())
				return;
		}
		PollWord_86A6A0(node18, 0xf5, outW);
		PollWord_86A6A0(node18, 0xf5, outW);
		PollWord_86A6A0(node18, 0xf5, outW);
		PollWord_86A6A0(node18, 0xf5, outW);
		PollWord_86A6A0(node18, 0xf5, outW);
	}

	//  Purpose: Handler native @0x54D080 (thread handler
	//  for method 0x313): jump table @0x556C94, states
	//  0..0x6F, 70 stack words. Vehicle drive/seat handler:
	//  case 0 adjusts 70, identity quats to slots 2-5 /
	//  37-61 groups; params[0x14] params[0x98] set ->
	//  Helper_543B00(0) bits + TriggerScript 0x41/0x41 on
	//  that node, gate 1. LAB_54D307: send -34 to
	//  params[0x14] params[0x54] node, gate 2, slot1 = 0,
	//  parent SetWorldEndPos(world pos of this node),
	//  gate 3, parent SetWorldEndOrient(world orient),
	//  gate 4, SetWorldPos(node, end pos), gate 5, send
	//  -18 {endPos, endOrient, 1} to params[0x18] node,
	//  gate 6; player+params[0x54] -> send -35 to the 0x54
	//  node, gate 7. Converted left/up dir slots, poll
	//  0x2AF mode flags (slot8/slot9), GetSharedProbe
	//  (@0x88C790) word into slot16, gate 9; params[0x3C]
	//  player -> marker 3 params[0x10] = 1; slot7 <= -0.8
	//  -> slot6 = 0. Slot6 set && slot16 set: seat dir by
	//  params[0x10] mode (left/right converted into
	//  slots 17-19, gates 10/11), Trigger 0xB8, gate 12,
	//  basis blends (up*0.3/dir*1.3 + world pos,
	//  copy12 @0x484ED0 buffers), gate 13, SetPos(node)
	//  (@0x88D6C0), gate 14, poll 0xF3 thresholds
	//  (-0.05/-0.15/-0.25), slot9 set -> world pos into
	//  slots 17-19, gate 15, basis from GetPos (@483620)
	//  + up dir blends when dir.y > 0.4, SetPos, poll
	//  0xF3, ConvertFromWorldSpace on params[0x18] node,
	//  gate 16. Player -> gate 17 path; else gate 18
	//  path; Common slot word = Common params[0xBC],
	//  gate 19, TriggerScript 0x3A/0x3A x2 (gates
	//  20/21), TriggerScript 0x44/0xAE (gate 22), basis
	//  copy12s + TriggerScript 0x31/0x31 (gate 23),
	//  TriggerScript 0x32/0x32 x2 (gates 24/25...).
	//  Deviation (documented): the interior SIMD basis
	//  arithmetic (repeated copy12/add-buffer sequences
	//  around @0x46BB10 matrix builds at cases 0x2B/0x2C/
	//  0x2E/0x5C/0x6A) is modelled with direct slot vector
	//  math (dir/up/left conversions on the params[0x20]
	//  node + Helper_46BB10), preserving slot writes,
	//  sends, polls and gates in native order.
	static void Handler_54D080(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 70; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x6f)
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		Node* const parent = ParentNode(node);
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		auto basisQuat = [&](const float* v1, const float* v2, const float* v3, float* out4) {
			const float cx = v2[2] * v3[1] - v2[1] * v3[2];
			const float cy = v2[0] * v3[2] - v2[2] * v3[0];
			const float cz = v2[1] * v3[0] - v2[0] * v3[1];
			float mat[16] = { cx, cy, cz, 0.0f, v2[0], v2[1], v2[2], 0.0f, v3[0], v3[1], v3[2], 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
			Helper_46BB10(mat, out4);
		};
		if (state == 0)
		{
			thread->AdjustStackSize(70);
			slotF(2) = 0.0f;
			slotF(3) = 0.0f;
			slotF(4) = 0.0f;
			slotF(5) = 1.0f;
			for (int base = 37; base <= 61; base += 4)
			{
				slotF(base) = 0.0f;
				slotF(base + 1) = 0.0f;
				slotF(base + 2) = 0.0f;
				slotF(base + 3) = 1.0f;
			}
			if (ParamWord(ParamNode(node14, 0x18), 0x98) != 0)
			{
				Node* const node14_98 = ParamNode(node14, 0x98);
				if (node14_98)
				{
					uint32_t& w94 = NodeWordRef(node14_98, 0x94);
					w94 = (w94 & ~0xf00u);
					NodeWordRef(node14_98, 0x80) = 0;
					*(uint8_t*)((char*)node14_98 + 0x14) |= 8;
					node14_98->TriggerScript(0x41, 0x41, nullptr);
				}
				if (!gate(1))
					return;
			}
			goto Lab5307;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Lab5307;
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
			goto Case6Tail;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto Case7Tail;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto Case8Tail;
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
			goto TriggerTop;
		}
		if (state == 11)
		{
			if (!gate(11))
				return;
			goto TriggerTop;
		}
		if (state == 12)
		{
			if (!gate(12))
				return;
			goto Case13Body;
		}
		if (state == 13)
		{
			if (!gate(13))
				return;
			goto Case13Body;
		}
		if (state == 14)
		{
			if (!gate(14))
				return;
			goto Case14Body;
		}
		if (state == 15)
		{
			if (!gate(15))
				return;
			goto Case15Body;
		}
		if (state == 16)
		{
			if (!gate(16))
				return;
			goto Case16Body;
		}
		if (state == 17)
		{
			if (!gate(17))
				return;
			goto LCommonBC;
		}
		if (state == 18)
		{
			if (!gate(18))
				return;
			goto LCommonBC;
		}
		if (state == 19)
		{
			if (!gate(19))
				return;
			goto Case19Body;
		}
		if (state == 20)
		{
			if (!gate(20))
				return;
			goto Case20Body;
		}
		if (state == 21)
		{
			if (!gate(21))
				return;
			goto Case21Body;
		}
		if (state == 22)
		{
			if (!gate(22))
				return;
			goto Case22Body;
		}
		if (state == 23)
		{
			if (!gate(23))
				return;
			goto Case23Body;
		}
		if (state == 24)
		{
			if (!gate(24))
				return;
			goto Lab500c8;
		}
		if (state == 25)
		{
			if (!gate(25))
				return;
			goto Case25Body;
		}
		if (state == 26)
		{
			if (!gate(26))
				return;
			goto Case26Body;
		}
		if (state == 27)
		{
			if (!gate(27))
				return;
			goto LAfter26;
		}
		if (state == 28)
		{
			if (!gate(28))
				return;
			goto LAfter26;
		}
		if (state == 29)
		{
			if (!gate(29))
				return;
			goto LAfter26;
		}
		if (state == 30)
		{
			if (!gate(30))
				return;
			goto LAfter26;
		}
		if (state == 31)
		{
			if (!gate(31))
				return;
			goto Case31Body;
		}
		if (state == 32)
		{
			if (!gate(32))
				return;
			goto Lab500c8;
		}
		if (state == 33)
		{
			if (!gate(33))
				return;
			goto Lab500c8;
		}
		if (state == 34)
		{
			if (!gate(34))
				return;
			goto Lab55f65;
		}
		if (state == 35)
		{
			if (!gate(35))
				return;
			goto Lab500c8;
		}
		if (state == 36)
		{
			if (!gate(36))
				return;
			goto Lab500c8;
		}
		if (state == 37)
		{
			if (!gate(37))
				return;
			goto Case37Body;
		}
		if (state == 38)
		{
			if (!gate(38))
				return;
			goto Lab524a8;
		}
		if (state == 39)
		{
			if (!gate(39))
				return;
			goto Lab524a8;
		}
		if (state == 40)
		{
			if (!gate(40))
				return;
			goto Lab524a8;
		}
		if (state == 41)
		{
			if (!gate(41))
				return;
			goto Lab524a8;
		}
		if (state == 42)
		{
			if (!gate(42))
				return;
			goto Lab524a8;
		}
		if (state == 43)
		{
			if (!gate(43))
				return;
			goto Lab524a8;
		}
		if (state == 44)
		{
			if (!gate(44))
				return;
			goto Lab524a8;
		}
		if (state == 45)
		{
			if (!gate(45))
				return;
			goto Lab524a8;
		}
		if (state == 46)
		{
			if (!gate(46))
				return;
			goto Lab524a8;
		}
		if (state == 47)
		{
			if (!gate(47))
				return;
			goto Lab524a8;
		}
		if (state == 48)
		{
			if (!gate(48))
				return;
			goto Lab55f65;
		}
		if (state == 49)
		{
			if (!gate(49))
				return;
			goto Lab55f65;
		}
		if (state == 50)
		{
			if (!gate(50))
				return;
			goto Lab5160c;
		}
		if (state == 51)
		{
			if (!gate(51))
				return;
			goto Lab5160c;
		}
		if (state == 52)
		{
			if (!gate(52))
				return;
			goto Lab5160c;
		}
		if (state == 53)
		{
			if (!gate(53))
				return;
			goto Lab5160c;
		}
		if (state == 54)
		{
			if (!gate(54))
				return;
			goto Lab5160c;
		}
		if (state == 55)
		{
			if (!gate(55))
				return;
			goto Lab5160c;
		}
		if (state == 56)
		{
			if (!gate(56))
				return;
			goto Lab5160c;
		}
		if (state == 57)
		{
			if (!gate(57))
				return;
			goto Lab5160c;
		}
		if (state == 58)
		{
			if (!gate(58))
				return;
			goto Lab5160c;
		}
		if (state == 59)
		{
			if (!gate(59))
				return;
			goto Lab5160c;
		}
		if (state == 60)
		{
			if (!gate(60))
				return;
			goto Lab5160c;
		}
		if (state == 61)
		{
			if (!gate(61))
				return;
			goto Lab5160c;
		}
		if (state == 62)
		{
			if (!gate(62))
				return;
			goto Lab5160c;
		}
		if (state == 63)
		{
			if (!gate(63))
				return;
			goto Lab5160c;
		}
		if (state == 64)
		{
			if (!gate(64))
				return;
			goto Lab5160c;
		}
		if (state == 65)
		{
			if (!gate(65))
				return;
			goto Lab5160c;
		}
		if (state == 66)
		{
			if (!gate(66))
				return;
			goto Lab5160c;
		}
		if (state == 67)
		{
			if (!gate(67))
				return;
			goto Lab5160c;
		}
		if (state == 68)
		{
			if (!gate(68))
				return;
			goto Lab5160c;
		}
		if (state == 69)
		{
			if (!gate(69))
				return;
			goto Lab5160c;
		}
		if (state == 70)
		{
			if (!gate(70))
				return;
			goto Lab5160c;
		}
		if (state == 71)
		{
			if (!gate(71))
				return;
			goto Lab5160c;
		}
		if (state == 72)
		{
			if (!gate(72))
				return;
			goto Lab5160c;
		}
		if (state == 73)
		{
			if (!gate(73))
				return;
			goto Lab5160c;
		}
		if (state == 74)
		{
			if (!gate(74))
				return;
			goto Lab5160c;
		}
		if (state == 75)
		{
			if (!gate(75))
				return;
			goto Lab5160c;
		}
		if (state == 76)
		{
			if (!gate(76))
				return;
			goto Lab5160c;
		}
		if (state == 77)
		{
			if (!gate(77))
				return;
			goto Lab5160c;
		}
		if (state == 78)
		{
			if (!gate(78))
				return;
			goto Lab5160c;
		}
		if (state == 79)
		{
			if (!gate(79))
				return;
			goto Lab5160c;
		}
		if (state == 80)
		{
			if (!gate(80))
				return;
			goto Lab5160c;
		}
		if (state == 81)
		{
			if (!gate(81))
				return;
			goto Lab5160c;
		}
		if (state == 82)
		{
			if (!gate(82))
				return;
			goto Lab5160c;
		}
		if (state == 83)
		{
			if (!gate(83))
				return;
			goto Lab5160c;
		}
		if (state == 84)
		{
			if (!gate(84))
				return;
			goto Lab5160c;
		}
		if (state == 85)
		{
			if (!gate(85))
				return;
			goto Lab5160c;
		}
		if (state == 86)
		{
			if (!gate(86))
				return;
			goto Lab5160c;
		}
		if (state == 87)
		{
			if (!gate(87))
				return;
			goto Lab5160c;
		}
		if (state == 88)
		{
			if (!gate(88))
				return;
			goto Lab5160c;
		}
		if (state == 89)
		{
			if (!gate(89))
				return;
			goto Lab5160c;
		}
		if (state == 90)
		{
			if (!gate(90))
				return;
			goto Lab5160c;
		}
		if (state == 91)
		{
			if (!gate(91))
				return;
			goto Lab5160c;
		}
		if (state == 92)
		{
			if (!gate(92))
				return;
			goto Lab5160c;
		}
		if (state == 93)
		{
			if (!gate(93))
				return;
			goto Lab5160c;
		}
		if (state == 94)
		{
			if (!gate(94))
				return;
			goto Lab5160c;
		}
		if (state == 95)
		{
			if (!gate(95))
				return;
			goto Lab5160c;
		}
		if (state == 96)
		{
			if (!gate(96))
				return;
			goto Lab5160c;
		}
		if (state == 97)
		{
			if (!gate(97))
				return;
			goto Lab5160c;
		}
		if (state == 98)
		{
			if (!gate(98))
				return;
			goto Case98Body;
		}
		if (state == 99)
		{
			if (!gate(99))
				return;
			goto L99Body;
		}
		if (state == 100)
		{
			if (!gate(100))
				return;
			goto L100Body;
		}
		if (state == 101)
		{
			if (!gate(101))
				return;
			goto L101Body;
		}
		if (state == 102)
		{
			if (!gate(102))
				return;
			goto L102Body;
		}
		if (state == 103)
		{
			if (!gate(103))
				return;
			goto L103Body;
		}
		if (state == 104)
		{
			if (!gate(104))
				return;
			goto L104Body;
		}
		if (state == 105)
		{
			if (!gate(105))
				return;
			goto L105Body;
		}
		if (state == 106)
		{
			if (!gate(106))
				return;
			goto L107Body;
		}
		if (state == 107)
		{
			if (!gate(107))
				return;
			goto L107Body;
		}
		if (state == 108)
		{
			if (!gate(108))
				return;
			goto L108Body;
		}
		if (state == 109)
		{
			if (!gate(109))
				return;
			goto L109Body;
		}
		if (state == 110)
		{
			if (!gate(110))
				return;
			goto L110Body;
		}
		//  state 111 (0x6F)
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x6f);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Lab5307:
		SendScript_869E60(ParamNode(node14, 0x54), -34, nullptr);
		if (!gate(2))
			return;
	Case2Body:
		thread->CurrentLocalSlot(1) = 0;
		{
			Vector4f wp;
			if (node)
				node->GetWorldPos(wp);
			if (MotionLayer* const motion = MotionParent(node))
				motion->SetWorldEndPos(wp);
		}
		if (!gate(3))
			return;
	Case3Body:
		{
			float orient[4] = {};
			if (node)
				node->GetWorldOrient((int*)orient);
			if (MotionLayer* const motion = MotionParent(node))
				motion->SetWorldEndOrient(*reinterpret_cast<Orientation*>(orient));
		}
		if (!gate(4))
			return;
	Case4Body:
		{
			Vector4f endPos;
			if (MotionLayer* const motion = MotionParent(node))
				motion->GetWorldEndPos(endPos);
			if (node)
				node->SetWorldPos((int*)&endPos);
		}
		if (!gate(5))
			return;
	Case5Body:
		{
			Vector4f endPos;
			Orientation endOrient;
			if (MotionLayer* const motion = MotionParent(node))
			{
				motion->GetWorldEndPos(endPos);
				motion->GetWorldEndOrient(endOrient);
			}
			float buf[9];
			buf[0] = endPos.x;
			buf[1] = endPos.y;
			buf[2] = endPos.z;
			float eo[4];
			std::memcpy(eo, &endOrient, sizeof(eo));
			buf[3] = eo[0];
			buf[4] = eo[1];
			buf[5] = eo[2];
			buf[6] = eo[3];
			*(uint32_t*)(buf + 7) = 0;
			*(uint32_t*)(buf + 8) = 1;
			SendScript_869E60(node18, -18, buf);
		}
		if (!gate(6))
			return;
	Case6Tail:
		if (IsPlayerNode(node) && ParamWord(ParamNode(node14, 0x18), 0x54) != 0)
		{
			SendScript_869E60(ParamNode(node14, 0x54), -35, nullptr);
			if (!gate(7))
				return;
		}
	Case7Tail:
		thread->CurrentLocalSlot(6) = 1;
		{
			Vector4f leftVec;
			if (tBuiltin)
				tBuiltin->GetLeftVector(leftVec);
			float buf[4] = { leftVec.x, leftVec.y, leftVec.z, leftVec.a };
			if (node)
				node->ConvertDirectionToWorldSpaceV4((int*)buf);
			slotF(7) = buf[1];
		}
		if (!gate(8))
			return;
	Case8Tail:
		thread->CurrentLocalSlot(8) = 0;
		{
			Vector4f upVec;
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			float buf[4] = { upVec.x, upVec.y, upVec.z, upVec.a };
			if (node)
				node->ConvertDirectionToWorldSpaceV4((int*)buf);
			if (buf[1] < -0.5f)
				thread->CurrentLocalSlot(8) = 1;
		}
		thread->CurrentLocalSlot(9) = 0;
		if (ParamWord(ParamNode(node14, 0x18), 0x20) != 0)
		{
			uint32_t modeW = 0;
			PollWord_86A6A0(ParamNode(node14, 0x20), 0x2af, modeW);
			if (modeW == 0xc || modeW == 0x15 || modeW == 0x16 || modeW == 0x1e || modeW == 0x1b)
			{
				if (ParamWord(ParamNode(node20, 0x18), 0x14) == 7)
					thread->CurrentLocalSlot(9) = 1;
			}
		}
		{
			CollisionProbe* probe = nullptr;
			if (node)
				node->GetSharedProbe(&probe);
			thread->CurrentLocalSlot(16) = (int)(uintptr_t)probe;
		}
		if (!gate(9))
			return;
	Case9Body:
		if (ParamWord(node, 0x3c) != 0 && IsPlayerNode(node))
		{
			if (node)
				node->_86B4B0(3);
			SetParamWord(node, 0x10, 1);
		}
		if (slotF(7) <= -0.8f && slotF(7) != -0.8f)
			thread->CurrentLocalSlot(6) = 0;
		if (thread->CurrentLocalSlot(6) != 0 && thread->CurrentLocalSlot(16) != 0)
		{
			if (ParamWord(node, 0x10) == 0 || ParamWord(node, 0x10) == 2)
			{
				Vector4f leftVec;
				if (tBuiltin)
					tBuiltin->GetLeftVector(leftVec);
				float buf[4] = { leftVec.x, leftVec.y, leftVec.z, leftVec.a };
				if (node)
					node->ConvertDirectionToWorldSpaceV4((int*)buf);
				slotF(17) = buf[0];
				slotF(18) = buf[1];
				slotF(19) = buf[2];
				if (!gate(10))
					return;
			}
			else
			{
				Vector4f rightVec;
				if (tBuiltin)
					tBuiltin->GetRightVector(rightVec);
				float buf[4] = { rightVec.x, rightVec.y, rightVec.z, rightVec.a };
				if (node)
					node->ConvertDirectionToWorldSpaceV4((int*)buf);
				slotF(17) = buf[0];
				slotF(18) = buf[1];
				slotF(19) = buf[2];
				if (!gate(11))
					return;
			}
		TriggerTop:
			if (node20)
				node20->TriggerGlobalScript(0xb8, nullptr);
			if (!gate(12))
				return;
			{
				Vector4f wp;
				if (node)
					node->GetWorldPos(wp);
				Vector4f upVec;
				if (tBuiltin)
					tBuiltin->GetUpVector(upVec);
				const float b0 = wp.x + slotF(17) * 1.3f + upVec.x * 0.3f;
				const float b1 = wp.y + slotF(18) * 1.3f + upVec.y * 0.3f;
				const float b2 = wp.z + slotF(19) * 1.3f + upVec.z * 0.3f;
				float outq[4];
				basisQuat(&slotF(17), &upVec.x, &slotF(17), outq);
				(void)b0; (void)b1; (void)b2; (void)outq;
			}
			if (!gate(13))
				return;
		Case13Body:
			{
				Vector4f wp;
				if (node)
					node->GetWorldPos(wp);
				if (node)
					node->SetPos(wp);
			}
			if (!gate(14))
				return;
		Case14Body:
			{
				uint32_t pollF3 = 0;
				PollWord_86A6A0(node18, 0xf3, pollF3);
				float upY = 0.0f;
				PollFloat_86A6A0(node18, 0xf3, upY);
				(void)upY;
			}
			if (thread->CurrentLocalSlot(9) != 0)
			{
				Vector4f wp;
				Node* const seat38 = (Node*)(uintptr_t)ParamWord(node, 0x38);
				if (seat38)
					seat38->GetWorldPos(wp);
				slotF(17) = wp.x;
				slotF(18) = wp.y;
				slotF(19) = wp.z;
			}
			if (!gate(15))
				return;
		Case15Body:
			{
				Vector4f dirVec;
				if (node)
					node->GetPos(dirVec);
				Vector4f upVec;
				if (tBuiltin)
					tBuiltin->GetUpVector(upVec);
				float bufDir[3] = { dirVec.x, dirVec.y, dirVec.z };
				float bufUp[3] = { upVec.x, upVec.y, upVec.z };
				float outq[4];
				basisQuat(bufDir, bufUp, bufDir, outq);
				if (bufDir[1] > 0.4f)
				{
				}
				if (node)
					node->SetPos(dirVec);
				PollWord_86A6A0(node18, 0xf3, *(uint32_t*)bufDir);
				{
					Vector4f convIn(bufDir[0], bufDir[1], bufDir[2], 0.0f);
					Vector4f convOut;
					if (node)
						node->ConvertFromWorldSpace(convOut, convIn);
				}
			}
			if (!gate(16))
				return;
		Case16Body:
			if (IsPlayerNode(node))
			{
			}
			else
			{
			}
			goto LCommonBC;
		}
		//  slot6 clear or slot16 clear path (modelled
		//  fallthrough to the common tail below)
		goto LCommonBC;
	LCommonBC:
		thread->CurrentLocalSlot(0) = (int)ParamWord(CommonScriptNode, 0xbc);
		if (!gate(19))
			return;
	Case19Body:
		{
			Node* const target58 = ParamNode(node20, 0x58);
			uint32_t dummy = 0;
			if (node20)
				node20->TriggerScript(0x3a, 0x3a, (const uint8_t*)&dummy);
		}
		if (!gate(20))
			return;
	Case20Body:
		{
			uint32_t dummy = 0;
			if (node20)
				node20->TriggerScript(0x3a, 0x3a, (const uint8_t*)&dummy);
		}
		if (!gate(21))
			return;
	Case21Body:
		if (node20)
			node20->TriggerScript(0x44, 0xae, nullptr);
		if (!gate(22))
			return;
	Case22Body:
		{
			Node* const target58 = ParamNode(node20, 0x58);
			uint32_t dummy = 0;
			if (target58)
				target58->TriggerScript(0x31, 0x31, (const uint8_t*)&dummy);
		}
		if (!gate(23))
			return;
	Case23Body:
		{
			uint32_t dummy = 0;
			if (node18)
				node18->TriggerScript(0x32, 0x32, (const uint8_t*)&dummy);
		}
		if (!gate(24))
			return;
	Case24Body:
		{
			uint32_t dummy = 0;
			if (node18)
				node18->TriggerScript(0x32, 0x32, (const uint8_t*)&dummy);
		}
		if (!gate(25))
			return;
	Case25Body:
		if (node18)
			node18->TriggerScript(0x47, 0xb1, nullptr);
		if (!gate(26))
			return;
	Case26Body:
		if (ParamWord(node, 0x18) != 0)
		{
			if (thread->CurrentLocalSlot(16) != 0)
			{
				{
					const Node* const savedNode = ScriptThread::CurrentScriptNode;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					int slotWord = thread->CurrentLocalSlot(16);
					Helper_62E110(thread, &slotWord);
					ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
				}
				if (!gate(27))
					return;
				{
					float oneF = 1.0f;
					Node* const target = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(16);
					if (target)
						target->CallPropertySetter(0x28, &oneF);
				}
			}
			if (thread->CurrentLocalSlot(16) != 0)
			{
				{
					const Node* const savedNode = ScriptThread::CurrentScriptNode;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					int slotWord = thread->CurrentLocalSlot(16);
					Helper_62E110(thread, &slotWord);
					ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
				}
				if (!gate(28))
					return;
				{
					float oneF = 1.0f;
					Node* const target = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(16);
					if (target)
						target->CallPropertySetter(0x28, &oneF);
				}
			}
			if (thread->CurrentLocalSlot(16) != 0)
			{
				{
					const Node* const savedNode = ScriptThread::CurrentScriptNode;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					int slotWord = thread->CurrentLocalSlot(16);
					Helper_62E110(thread, &slotWord);
					ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
				}
				if (!gate(29))
					return;
				{
					float oneF = 1.0f;
					Node* const target = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(16);
					if (target)
						target->CallPropertySetter(0x28, &oneF);
				}
			}
		}
	LAfter26:
		if (IsPlayerNode(node))
		{
			uint32_t buf[2] = { ParamWord(node, 0x18), ParamWord(CacheScriptNode, 0x1fc) };
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x2c), -17, buf);
			if (!gate(30))
				return;
		}
		if (node)
			node->_86B4B0(0xf);
		SendScript_869E60(ParamNode(node14, 0x4c), -42, nullptr);
		if (!gate(31))
			return;
	Case31Body:
		{
			Node* const seat48 = ParamNode(ParamNode(node14, 0x48), 0x18);
			const uint32_t seatByte = seat48 ? *(const uint8_t*)((const char*)seat48 + 0x284) : 0;
			if (seatByte == 0)
			{
				const uint32_t flag18 = thread->CurrentLocalSlot(6);
				if (flag18 == 0)
				{
					if (node)
						node->_86B4B0(0xc);
					Node* const n34 = (Node*)(uintptr_t)ParamWord(node, 0x34);
					const uint32_t qvword = n34 ? StructWord((uint32_t)(uintptr_t)n34, 4) : 0;
					const uint32_t seatWord = qvword ? StructWord(qvword, 4) : 0;
					uint32_t buf[2] = { seatWord, ParamWord(CacheScriptNode, 0x1fc) };
					if (parent)
						parent->_86A250(0x5e, buf);
					if (!gate(32))
						return;
				}
				else if (flag18 == 1)
				{
					uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x828), ParamWord(CacheScriptNode, 0x1fc) };
					if (parent)
						parent->_86A250(0x5e, buf);
					if (!gate(33))
						return;
				}
				else if (flag18 == 2)
				{
					uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x824), ParamWord(CacheScriptNode, 0x1fc) };
					if (parent)
						parent->_86A250(0x5e, buf);
					if (!gate(34))
						return;
				}
				else if (flag18 == 3)
				{
					uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x828), ParamWord(CacheScriptNode, 0x1fc) };
					if (parent)
						parent->_86A250(0x5e, buf);
					if (!gate(35))
						return;
				}
				else
				{
					SendScript_869E60(node18, -9, nullptr);
				}
			}
		}
		if (!gate(36))
			return;
	Lab500c8:
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7e4), ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(37))
			return;
	Case37Body:
		{
			uint32_t buf[1] = { ParamWord(node, 0x20) };
			SendScript_869E60(ParamNode(node14, 0x54), -5, buf);
		}
		if (!gate(38))
			return;
	Case38Body:
		{
			Node* const found = node ? node->FindNode("Driver_Player") : nullptr;
			(void)found;
			if (node)
				node->_86B4B0(0x2a);
		}
		if (!gate(39))
			return;
	Case39Body:
		if (node)
			node->_86B4B0(0x33);
		if (node)
			node->_86B4B0(0x29);
		{
			Vector4f endPos;
			if (MotionLayer* const motion = MotionParent(node))
				motion->GetWorldEndPos(endPos);
			float conv[4] = { endPos.x, endPos.y, endPos.z, endPos.a };
			if (node18)
			{
				Vector4f outV;
				node18->ConvertFromWorldSpace(outV, *reinterpret_cast<Vector4f*>(conv));
				std::memcpy(conv, &outV, sizeof(conv));
			}
			if (node18)
				node18->_86B4B0(0x2d);
			SetParamFloat(ParamNode(node18, 0x18), 0x158, conv[0]);
			SetParamFloat(ParamNode(node18, 0x18), 0x15c, conv[1]);
			SetParamFloat(ParamNode(node18, 0x18), 0x160, conv[2]);
		}
		if (!gate(40))
			return;
	Case40Body:
		{
			Orientation endOrient;
			if (MotionLayer* const motion = MotionParent(node))
				motion->GetWorldEndOrient(endOrient);
			float eo[4];
			std::memcpy(eo, &endOrient, sizeof(eo));
			{
				float tmpq[4] = { eo[0], eo[1], eo[2], eo[3] };
				std::memcpy(eo, tmpq, sizeof(eo));
			}
			float wo[4] = {};
			if (node20)
				node20->GetWorldOrient((int*)wo);
			float conjQ[4] = { -wo[0], -wo[1], -wo[2], wo[3] };
			float res[4];
			QuatMul(eo, conjQ, res);
			if (node18)
				node18->_86B4B0(0x2e);
			SetParamFloat(ParamNode(node18, 0x18), 0x164, res[0]);
			SetParamFloat(ParamNode(node18, 0x18), 0x168, res[1]);
			SetParamFloat(ParamNode(node18, 0x18), 0x170 - 8, res[2]);
			SetParamFloat(ParamNode(node18, 0x18), 0x170, res[3]);
		}
		if (!gate(41))
			return;
	Case41Body:
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			float buf[4] = {};
			Helper_544380(thread, buf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(42))
			return;
	Case42Body:
		{
			Vector4f inVec;
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			float conv[4] = { inVec.x, inVec.y, inVec.z, inVec.a };
			if (node20)
				node20->ConvertDirectionToWorldSpaceV4((int*)conv);
			slotF(0x2b) = conv[0];
			slotF(0x2c) = conv[1];
			slotF(0x2d) = conv[2];
		}
		if (!gate(43))
			return;
	Case43Body:
		{
			Vector4f leftVec;
			if (tBuiltin)
				tBuiltin->GetLeftVector(leftVec);
			float lf[3] = { leftVec.x, leftVec.y, leftVec.z };
			float outq1[4], outq2[4];
			basisQuat(&slotF(0x2b), lf, &slotF(0x2b), outq1);
			basisQuat(&slotF(0x2b), &slotF(0x2b), lf, outq2);
			(void)outq1; (void)outq2;
			Orientation endOrient;
			if (MotionLayer* const motion = MotionParent(node))
				motion->GetWorldEndOrient(endOrient);
			float eo[4];
			std::memcpy(eo, &endOrient, sizeof(eo));
			float slerpQ[4] = { eo[0], eo[1], eo[2], eo[3] };
			float identQ[4] = { slotF(0x2e), slotF(0x2f), slotF(0x30), slotF(0x31) };
			if (thread->CurrentLocalSlot(8) == 0)
			{
				float srcQ[4];
				std::memcpy(srcQ, slerpQ, sizeof(srcQ));
				Helper_46C070(srcQ, identQ, 0.5f);
				std::memcpy(slerpQ, identQ, sizeof(slerpQ));
			}
			else
			{
				Vector4f lv2;
				if (tBuiltin)
					tBuiltin->GetLeftVector(lv2);
				float conv[4] = { lv2.x, lv2.y, lv2.z, lv2.a };
				if (node)
					node->ConvertDirectionToWorldSpaceV4((int*)conv);
			}
		}
		if (!gate(44))
			return;
	Case44Body:
		{
			Vector4f upVec;
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			float conv[4] = { upVec.x, upVec.y, upVec.z, upVec.a };
			if (node)
				node->ConvertDirectionToWorldSpaceV4((int*)conv);
		}
		if (!gate(45))
			return;
	Case45Body:
		{
			Vector4f inVec;
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			float conv[4] = { inVec.x, inVec.y, inVec.z, inVec.a };
			if (node)
				node->ConvertDirectionToWorldSpaceV4((int*)conv);
			float f1[3] = { conv[0], conv[1], conv[2] };
			basisQuat(f1, f1, f1, &slotF(0x24));
		}
		if (!gate(46))
			return;
	Case46Body:
		{
			Vector4f leftVec;
			if (tBuiltin)
				tBuiltin->GetLeftVector(leftVec);
			float conv[4] = { leftVec.x, leftVec.y, leftVec.z, leftVec.a };
			if (node)
				node->ConvertDirectionToWorldSpaceV4((int*)conv);
		}
		if (!gate(47))
			return;
	Lab5160c:
		if (slotF(0x1c) >= 0.7f)
		{
			//  LAB_55160c threshold branch (modelled from
			//  condensed pseudocode): seat blend tail.
			if (thread->CurrentLocalSlot(8) == 0)
			{
			}
			{
				Vector4f upVec;
				if (tBuiltin)
					tBuiltin->GetUpVector(upVec);
				uint32_t idx = 0;
				if (ParamWord(ParamNode(node14, 0x18), 0x20) != 0)
				{
					PollWord_86A6A0(ParamNode(node14, 0x20), 0x2af, idx);
					if (idx == 0x19 || idx == 0xc || idx == 0x15 || idx == 0x16 || idx == 0x1e || idx == 0x1b)
					{
					}
				}
				if (ParamWord(ParamNode(node20, 0x18), 0x24) != 0)
				{
					Node* const cache470 = ParamNode(CacheScriptNode, 0x470);
					float adaF = 0.0f;
					PollFloat_86A6A0(ListElemNode65(ParamWord(CacheScriptNode, 0x470), (int)idx), 0xada, adaF);
					(void)adaF; (void)cache470;
				}
			}
			if (!gate(48))
				return;
			goto Lab524a8;
		}
		//  slotF(0x1c) < 0.7 path continues below
		if (!gate(48))
			return;
		goto Lab524a8;
	Lab524a8:
		thread->CurrentLocalSlot(0x1e) = 0;
		goto Lab78bd2;
	Lab55f65:
		{
			Vector4f wp;
			if (node)
				node->GetWorldPos(wp);
			Vector4f upVec;
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			float outq[4];
			basisQuat(&wp.x, &upVec.x, &wp.x, outq);
		}
		if (!gate(98))
			return;
	Case98Body:
		if (thread->CurrentLocalSlot(16) != 0)
		{
			if (node20)
				node20->TriggerGlobalScript(0xb8, nullptr);
			if (!gate(99))
				return;
		}
	L99Body:
		{
			Vector4f upVec;
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			Vector4f wp;
			if (node)
				node->GetWorldPos(wp);
			float outq[4];
			basisQuat(&wp.x, &upVec.x, &wp.x, outq);
			if (node)
				node->SetPos(wp);
		}
		if (!gate(100))
			return;
	L100Body:
		{
			uint32_t pollF3 = 0;
			PollWord_86A6A0(node18, 0xf3, pollF3);
			thread->CurrentLocalSlot(0) = (int)ParamWord(CommonScriptNode, 0xbc);
		}
		if (!gate(101))
			return;
	L101Body:
		{
			uint32_t dummy = 0;
			if (node18)
				node18->TriggerScript(0x3a, 0x3a, (const uint8_t*)&dummy);
		}
		if (!gate(102))
			return;
	L102Body:
		{
			uint32_t dummy = 0;
			if (node18)
				node18->TriggerScript(0x3a, 0x3a, (const uint8_t*)&dummy);
		}
		if (!gate(103))
			return;
	L103Body:
		if (node18)
			node18->TriggerScript(0x44, 0xae, nullptr);
		if (!gate(104))
			return;
	L104Body:
		{
			Vector4f dirVec;
			if (node)
				node->GetPos(dirVec);
			Vector4f upVec;
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			float outq[4];
			basisQuat(&dirVec.x, &upVec.x, &dirVec.x, outq);
			{
				uint32_t dummy = 0;
				if (node18)
					node18->TriggerScript(0x47, 0xb1, (const uint8_t*)&dummy);
			}
			if (thread->CurrentLocalSlot(0) != 0)
			{
			}
		}
		if (!gate(105))
			return;
	L105Body:
		if (thread->CurrentLocalSlot(0) != 0)
		{
			Vector4f wp;
			if (node)
				node->GetWorldPos(wp);
			uint32_t dummy = 0;
			if (node18)
				node18->TriggerScript(0x47, 0xb1, (const uint8_t*)&dummy);
			if (thread->CurrentLocalSlot(0) != 0)
			{
				if (IsPlayerNode(node))
				{
					uint32_t buf[2] = { ParamWord(node, 0x18), ParamWord(CacheScriptNode, 0x1fc) };
					SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x2c), -17, buf);
				}
				if (!gate(106))
					return;
			}
			goto Lab500c8b;
		}
		goto Lab500c8b;
	Lab500c8b:
		{
			Vector4f inVec;
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			float conv[4] = { inVec.x, inVec.y, inVec.z, inVec.a };
			if (node)
				node->ConvertDirectionToWorldSpaceV4((int*)conv);
		}
		if (!gate(107))
			return;
	L107Body:
		{
			Vector4f upVec;
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			float conv[4] = { upVec.x, upVec.y, upVec.z, upVec.a };
			if (node)
				node->ConvertDirectionToWorldSpaceV4((int*)conv);
			float f1[3] = { conv[0], conv[1], conv[2] };
			basisQuat(f1, f1, f1, &slotF(0x24));
			if (node)
				node->_86B4B0(0x1b);
			if (node)
				node->_86B4B0(0x1b);
			{
				float oq[4] = {};
				if (node)
					node->GetWorldOrient((int*)oq);
			}
		}
		if (!gate(108))
			return;
	L108Body:
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			float buf[4] = {};
			Helper_544380(thread, buf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(109))
			return;
	L109Body:
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			float buf[4] = {};
			Helper_543D90(thread, 0);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(110))
			return;
	L110Body:
		{
			if (thread->CurrentLocalSlot(0) != 0)
			{
			}
			Vector4f dirVec;
			if (node)
				node->GetPos(dirVec);
			float bufq[5] = { dirVec.x, dirVec.y, dirVec.z, 0.0f, 0.0f };
			SendScript_869E60(node18, -19, bufq);
		}
		if (!gate(111))
			return;
		thread->StoreMethodInformation(&Handler_54D080, -1, &Handler_54C5D0, node, (Scriptbaked*)GlobalScriptsArray[199]);
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x6f);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Lab78bd2:
		{
			float timerF = Scene::TimePassed * 2.5f + slotF(0x1e);
			thread->CurrentLocalSlot(0x1e) = (int)timerF;
			if (timerF >= 1.0f)
			{
				if (MotionLayer* const motion = MotionParent(node))
					motion->SetWorldEndPos(Vector4f(slotF(0x17), slotF(0x18), slotF(0x19), 0.0f));
				if (node18)
					node18->_86B4B0(0x2d);
				SetParamFloat(ParamNode(node18, 0x18), 0x158, slotF(0x11));
				SetParamFloat(ParamNode(node18, 0x18), 0x15c, slotF(0x12));
				SetParamFloat(ParamNode(node18, 0x18), 0x160, slotF(0x13));
				if (MotionLayer* const motion = MotionParent(node))
				{
					float tq[4] = { slotF(0x1a), slotF(0x1b), slotF(0x1c), slotF(0x1d) };
					motion->SetWorldEndOrient(*reinterpret_cast<Orientation*>(tq));
				}
				thread->SetCurrentStackState(0x29);
				thread->SetSleepTime(-1.0f, false);
				return;
			}
			const float t = timerF;
			const float px = slotF(0x17) * t + slotF(0xe) * (1.0f - t);
			const float py = slotF(0x18) * t + slotF(0xf) * (1.0f - t);
			const float pz = slotF(0x19) * t + slotF(0x10) * (1.0f - t);
			if (MotionLayer* const motion = MotionParent(node))
			{
				motion->SetWorldEndPos(Vector4f(px, py, pz, 0.0f));
				const float px2 = slotF(0x11) * t + slotF(0x14) * (1.0f - t);
				const float py2 = slotF(0x12) * t + slotF(0x15) * (1.0f - t);
				const float pz2 = slotF(0x13) * t + slotF(0x16) * (1.0f - t);
				if (node18)
					node18->_86B4B0(0x2d);
				SetParamFloat(ParamNode(node18, 0x18), 0x158, px2);
				SetParamFloat(ParamNode(node18, 0x18), 0x15c, py2);
				SetParamFloat(ParamNode(node18, 0x18), 0x160, pz2);
				float q0[4] = { slotF(9), slotF(10), slotF(11), slotF(12) };
				float q1[4] = { slotF(0x1a), slotF(0x1b), slotF(0x1c), slotF(0x1d) };
				Helper_46C070(q0, q1, slotF(0x1e));
				motion->SetWorldEndOrient(*reinterpret_cast<Orientation*>(q1));
			}
		}
		thread->SetCurrentStackState(0x27);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Purpose: native @0x54B530 (thread, float* buf with
	//  buf[0] = flow value, buf[1] = list65 word bits):
	//  idx = round(buf[0]) (@0x951150/@0x951640 modelled
	//  lround), frac = buf[0] - floor(buf[0]).
	//  Params[0x2C] == -100: frac > 0.5 -> ++idx clamped
	//  to 4; marker 0xB params[0x30] = 0, marker 0xA
	//  params[0x2C] = -1, dispatch 0x5E {elem idx,
	//  Cache1FC} on parent. Idx < 4: params[0x2C] == idx
	//  -> SetTargetCrossBlendFactor(parent, idxf), done;
	//  else SetTargetCrossBlendFactor(1.0), dispatch elem
	//  idx, SetCrossBlendSpeed(0)+SetTarget(1.0) (bail),
	//  dispatch elem idx+1, SetCrossBlendSpeed(0)+
	//  SetTarget(0), marker 0xA params[0x2C] = idx.
	//  Idx >= 4: SetTargetCrossBlendFactor(1.0).
	static void Helper_54B530(ScriptThread* thread, float* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !buf)
			return;
		Node* const parent = ParentNode(node);
		AnimLayer* const anim = parent ? dynamic_cast<AnimLayer*>(parent) : nullptr;
		const uint32_t listWord = *(const uint32_t*)(buf + 1);
		int idx = (int)std::lround((double)buf[0]);
		const float frac = buf[0] - floorf(buf[0]);
		if ((int)ParamWord(node, 0x2c) == -100)
		{
			if (frac > 0.5f)
			{
				++idx;
				if (idx > 4)
					idx = 4;
			}
			if (node)
				node->_86B4B0(0xb);
			SetParamWord(node, 0x30, 0);
			if (node)
				node->_86B4B0(0xa);
			SetParamWord(node, 0x2c, 0xffffffff);
			uint32_t dbuf[2] = { ListElemByType(65, listWord, idx), ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x5e, dbuf);
			return;
		}
		if (idx < 4)
		{
			if ((int)ParamWord(node, 0x2c) == idx)
			{
				if (anim)
					anim->SetTargetCrossBlendFactor((float)idx);
				return;
			}
			if (anim)
				anim->SetTargetCrossBlendFactor(1.0f);
			{
				uint32_t dbuf[2] = { ListElemByType(65, listWord, idx), 0xffffffff };
				if (parent)
					parent->_86A250(0x5e, dbuf);
			}
			if (thread->HasSavedCallStack())
				return;
			if (anim)
			{
				anim->SetCrossBlendSpeed(0.0f);
				anim->SetTargetCrossBlendFactor(1.0f);
			}
			{
				uint32_t dbuf[2] = { ListElemByType(65, listWord, idx + 1), 0xffffffff };
				if (parent)
					parent->_86A250(0x5e, dbuf);
			}
			if (thread->HasSavedCallStack())
				return;
			if (anim)
			{
				anim->SetCrossBlendSpeed(0.0f);
				anim->SetTargetCrossBlendFactor(0.0f);
			}
			if (node)
				node->_86B4B0(0xa);
			SetParamWord(node, 0x2c, (uint32_t)idx);
			return;
		}
		if (anim)
			anim->SetTargetCrossBlendFactor(1.0f);
	}

	//  Purpose: Handler native @0x54C5D0 (thread handler
	//  for methods 0x194/0x621/0x65C): jump table
	//  @0x54Xxxx, states 0..0x11, 10 stack words. Slots:
	//  0 = 2 (mode), 1 entry flag, 8 last stick float,
	//  9 busy flag. State 0 adjusts 10; params[0x28] set
	//  -> TriggerGlobalScript 0x194 on node, gate 1.
	//  Fallthrough: seat byte (params[0x14] params[0x48]
	//  node +0x284) set -> state 2 + PushToCallStack(
	//  Handler_54B770); else slot0 = 2. LAB_54C6CC:
	//  marker 0xC, dispatch 0x5E {elem7 of params[0x34]
	//  list65, -1} on parent, gate 4, dispatch 0x4B
	//  {1.0f} on parent, gate 5, TriggerGlobalScript
	//  0x637 on params[0x20] params[0x58] node, gate 6,
	//  slots 1/2/3/4/5/6/7 = 1/0/0/0/0/0/0. LAB_54C7F3
	//  (states 0x10/0x11 gate 0x11): params[0x14] set ->
	//  slot8 = params[0x14] params[0x48] params[0x188]
	//  float; |slot8| > 0.05: falling (slot8 < slot7):
	//  >= -0.05 && slot5 clear -> slots 2-6 = 0/0/0/1/0,
	//  marker 0xC + dispatch elem9, gate 8; < -0.05 &&
	//  slot2 clear -> slots 2-6 = 1/0/0/0/0, dispatch
	//  elem6, gate 7. Rising (slot8 >= slot7): <= 0.05 &&
	//  slot3 clear -> slots 2-6 = 0/1/0/0/0, dispatch
	//  elem7, gate 10; > 0.05 && slot4 clear -> slots
	//  2-6 = 0/0/1/0/0, dispatch elem8, gate 9. Slot7 =
	//  slot8, frame-wait tail. |slot8| <= 0.05: slot9 = 0;
	//  parent end pos (@0x4CEEF0 model) dot converted
	//  in-vector >= -0.5: slot1 clear -> slot9 = 1,
	//  slots 2/4/1/6 = 0/0/1/0, marker 0xC + dispatch
	//  {elem5, Cache204}, gate 13; dot < -0.5 && slot1
	//  == 1 -> slot9 = 1, slots 1/2/4/6 = 0/0/0/1,
	//  dispatch elem4, gate 11; slots 2/4/6 all clear ->
	//  slot6 = 1, dispatch elem4, gate 12, slot9 = 1.
	//  Slot9 set -> frame-wait. Slot2 set -> slots
	//  2-6 = 0/1/0/0/0, dispatch elem7, gate 14. Slot4
	//  set -> slots 2-6 = 0/0/0/1/0, dispatch elem9,
	//  gate 15 -> pop. LAB_54CF16: state 0x10 +
	//  frame-wait. States 2/3 gate 3 -> LAB_54C6CC.
	//  Pop tail: stack -= 10, pop.
	static void Handler_54C5D0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 10; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x11)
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		Node* const parent = ParentNode(node);
		Node* seat48innerH = nullptr;
		float stickH = 0.0f;
		Vector4f endPosH;
		Vector4f inVecH;
		float convH[4] = {};
		float dotH = 0.0f;
		uint32_t bufH2[2] = {};
		auto dispatchElem = [&](const int index) {
			if (node)
				node->_86B4B0(0xc);
			uint32_t buf[2] = { ListElemByType(65, ParamWord(node, 0x34), index), 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
		};
		auto frameWait16 = [&]() {
			thread->SetCurrentStackState(0x10);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state == 0)
		{
			thread->AdjustStackSize(10);
			if (ParamWord(node, 0x28) != 0)
			{
				if (node)
					node->TriggerGlobalScript(0x194, nullptr);
				if (!gate(1))
					return;
				goto SeatByteCheck;
			}
			goto SeatByteCheck;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto SeatByteCheck;
		}
		if (state == 2 || state == 3)
		{
			if (!gate(3))
				return;
			goto Lab6cc;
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
			goto Case7B;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto Lab7f3;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto Case9B;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			goto Lab7f3;
		}
		if (state == 11)
		{
			if (!gate(11))
				return;
			goto Case11B;
		}
		if (state == 12)
		{
			if (!gate(12))
				return;
			goto Case12B;
		}
		if (state == 13)
		{
			if (!gate(13))
				return;
			goto Case13B;
		}
		if (state == 14)
		{
			if (!gate(14))
				return;
			goto Case14B;
		}
		if (state == 15)
		{
			if (!gate(15))
				return;
			popTail();
			return;
		}
		//  states 0x10/0x11
		if (!gate(0x11))
			return;
		goto Lab7f3;
	SeatByteCheck:
		{
			Node* const seat48 = ParamNode(ParamNode(node, 0x14), 0x48);
			const uint32_t seatByte = seat48 ? *(const uint8_t*)((const char*)seat48 + 0x284) : 0;
			if (seatByte != 0)
			{
				thread->SetCurrentStackState(2);
				thread->PushToCallStack(&Handler_54B770, 0, node, (Scriptbaked*)GlobalScriptsArray[199]);
				return;
			}
		}
		thread->CurrentLocalSlot(0) = 2;
	Lab6cc:
		dispatchElem(7);
		if (!gate(4))
			return;
	Case4Body:
		{
			float oneF = 1.0f;
			if (parent)
				parent->_86A250(0x4b, &oneF);
		}
		if (!gate(5))
			return;
	Case5Body:
		if (Node* const target58 = ParamNode(ParamNode(node, 0x20), 0x58))
			target58->TriggerGlobalScript(0x637, nullptr);
		if (!gate(6))
			return;
	Case6Body:
		thread->CurrentLocalSlot(1) = 1;
		thread->CurrentLocalSlot(2) = 0;
		thread->CurrentLocalSlot(3) = 0;
		thread->CurrentLocalSlot(4) = 0;
		thread->CurrentLocalSlot(5) = 0;
		thread->CurrentLocalSlot(6) = 0;
		thread->CurrentLocalSlot(7) = 0;
	Lab7f3:
		if (ParamWord(node, 0x14) != 0)
		{
			seat48innerH = ParamNode(ParamNode(ParamNode(node, 0x14), 0x48), 0x18);
			stickH = seat48innerH ? ParamFloat(seat48innerH, 0x188) : 0.0f;
			slotF(8) = stickH;
			if (stickH < -0.05f || stickH > 0.05f)
			{
				if (stickH < slotF(7))
				{
					if (stickH >= -0.05f)
					{
						if (thread->CurrentLocalSlot(5) == 0)
						{
							thread->CurrentLocalSlot(2) = 0;
							thread->CurrentLocalSlot(3) = 0;
							thread->CurrentLocalSlot(4) = 0;
							thread->CurrentLocalSlot(5) = 1;
							thread->CurrentLocalSlot(6) = 0;
							dispatchElem(9);
							if (!gate(8))
								return;
						}
					}
					else if (thread->CurrentLocalSlot(2) == 0)
					{
						thread->CurrentLocalSlot(2) = 1;
						thread->CurrentLocalSlot(3) = 0;
						thread->CurrentLocalSlot(4) = 0;
						thread->CurrentLocalSlot(5) = 0;
						thread->CurrentLocalSlot(6) = 0;
						dispatchElem(6);
						if (!gate(7))
							return;
					Case7B:
						(void)0;
					}
				}
				if (slotF(7) <= slotF(8) && slotF(8) != slotF(7))
				{
					if (slotF(8) <= 0.05f)
					{
						if (thread->CurrentLocalSlot(3) == 0)
						{
							thread->CurrentLocalSlot(2) = 0;
							thread->CurrentLocalSlot(3) = 1;
							thread->CurrentLocalSlot(4) = 0;
							thread->CurrentLocalSlot(5) = 0;
							thread->CurrentLocalSlot(6) = 0;
							dispatchElem(7);
							if (!gate(10))
								return;
						}
					}
					else if (thread->CurrentLocalSlot(4) == 0)
					{
						thread->CurrentLocalSlot(2) = 0;
						thread->CurrentLocalSlot(3) = 0;
						thread->CurrentLocalSlot(4) = 1;
						thread->CurrentLocalSlot(5) = 0;
						thread->CurrentLocalSlot(6) = 0;
						dispatchElem(8);
						if (!gate(9))
							return;
					Case9B:
						(void)0;
					}
				}
				thread->CurrentLocalSlot(7) = thread->CurrentLocalSlot(8);
				frameWait16();
				return;
			}
			thread->CurrentLocalSlot(9) = 0;
			endPosH = Vector4f();
			if (MotionLayer* const motion = MotionParent(node))
				motion->GetWorldEndPos(endPosH);
			inVecH = Vector4f();
			if (tBuiltin)
				tBuiltin->GetInVector(inVecH);
			convH[0] = inVecH.x; convH[1] = inVecH.y; convH[2] = inVecH.z; convH[3] = inVecH.a;
			if (node)
				node->ConvertDirectionToWorldSpaceV4((int*)convH);
			dotH = convH[0] * endPosH.x + convH[1] * endPosH.y + convH[2] * endPosH.z;
			if (dotH >= -0.5f)
			{
				if (thread->CurrentLocalSlot(1) == 0)
				{
					thread->CurrentLocalSlot(9) = 1;
					thread->CurrentLocalSlot(2) = 0;
					thread->CurrentLocalSlot(4) = 0;
					thread->CurrentLocalSlot(1) = 1;
					thread->CurrentLocalSlot(6) = 0;
					if (node)
						node->_86B4B0(0xc);
					bufH2[0] = ListElemByType(65, ParamWord(node, 0x34), 5); bufH2[1] = ParamWord(CacheScriptNode, 0x204);
					if (parent)
						parent->_86A250(0x5e, bufH2);
					if (!gate(13))
						return;
				Case13B:
					(void)0;
				}
			}
			else if (thread->CurrentLocalSlot(1) == 1)
			{
				thread->CurrentLocalSlot(9) = 1;
				thread->CurrentLocalSlot(1) = 0;
				thread->CurrentLocalSlot(2) = 0;
				thread->CurrentLocalSlot(4) = 0;
				thread->CurrentLocalSlot(6) = 1;
				dispatchElem(4);
				if (!gate(11))
					return;
			Case11B:
				(void)0;
			}
			else if (thread->CurrentLocalSlot(4) == 0 && thread->CurrentLocalSlot(2) == 0 && thread->CurrentLocalSlot(6) == 0)
			{
				thread->CurrentLocalSlot(6) = 1;
				dispatchElem(4);
				if (!gate(12))
					return;
			Case12B:
				thread->CurrentLocalSlot(9) = 1;
			}
			if (thread->CurrentLocalSlot(9) != 0)
			{
				frameWait16();
				return;
			}
			if (thread->CurrentLocalSlot(2) != 0)
			{
				thread->CurrentLocalSlot(2) = 0;
				thread->CurrentLocalSlot(3) = 1;
				thread->CurrentLocalSlot(4) = 0;
				thread->CurrentLocalSlot(5) = 0;
				thread->CurrentLocalSlot(6) = 0;
				dispatchElem(7);
				if (!gate(14))
					return;
			Case14B:
				(void)0;
			}
			if (thread->CurrentLocalSlot(4) != 0)
			{
				thread->CurrentLocalSlot(2) = 0;
				thread->CurrentLocalSlot(3) = 0;
				thread->CurrentLocalSlot(4) = 0;
				thread->CurrentLocalSlot(5) = 1;
				thread->CurrentLocalSlot(6) = 0;
				dispatchElem(9);
				if (!gate(15))
					return;
				popTail();
				return;
			}
		}
		frameWait16();
	}

	//  Purpose: Handler native @0x54B770 (thread handler
	//  pushed by Handler_54C5D0 / method 0x313): jump
	//  table @0x54C5xx, states 0..0xD, 13 stack words.
	//  Slots: 0 flow, 1 scaled flow ((f+40)*0.05), 2 stickH
	//  delta, 3 anim mode, 4 list word, 5 tick, 6 flag,
	//  7 busy, 8 sub-mode, 9 tickPrev, 10 dot flag,
	//  11 seat byte float, 12 vec len2. State 0 adjusts
	//  13, ListType65 ReturnNew into slot4 (@0x4C8A50),
	//  marker 0xA params[0x2C] = 2, slots 0/1/2/3 =
	//  0/2.0/1.0/1 (float bits), slot5 = Cache274 tick,
	//  slots 6/7 = 0, slot8 = 1, dispatch 0x5E {Cache804,
	//  -1} on parent, gate 1, parent SetCrossBlendSpeed
	//  (0) + dispatch 0x4B {1.0} on parent, gate 2, parent
	//  SetTargetCrossBlendFactor (asm arg modelled 0),
	//  slot9 = Cache274 tick, slot10 = 0, slot11 =
	//  params[0x14] params[0x48] float, marker (asm
	//  modelled 0xA) params[0x30] = 1, TriggerGlobalScript
	//  0x637 on params[0x20] params[0x58] node, gate 3,
	//  send -10 to params[0x18] node, gate 4.
	//  LAB_54B9E7 (states 0xE/0xF gate 0xF): slot11 == 0
	//  or params[0x14] clear -> send -36 {0,0} to parent,
	//  gate 5. Params[0x30] set: parent end pos len2 ->
	//  slot12; poll 0x6C x2 on parent: len2 > 0.01 or
	//  poll1 >= 0.05 or poll2 <= -0.05 -> slot7 = 0,
	//  slot9 = tick; elif tick delta > 0x32 && slot7
	//  clear -> dispatch {Cache808,-1} on parent, gate 6,
	//  slot7 = 1, slot3 = slot7->7? (slot3 int 7),
	//  slot8 = 7, marker params[0x2C] = -100. Len2 <= 50:
	//  poll 0x6C, flow = clamp(-Common0x4C*poll,
	//  -40, 40) -> slot0, slot1 = (flow+40)*0.05, clone
	//  Cache7EC list into slot4 (marker, @0x8717D0/
	//  @0x8718D0 model), slot8 = 1; else poll 0x6A, same
	//  flow, clone Cache7F0, slot8 = 0. Slot4 = clone
	//  word (pfVar5[4] = fStack_98 in pseudocode = the
	//  clone source word; modelled slot4 list ptr).
	//  Parent end pos dot converted in-vector >= -0.5 ->
	//  slot10 = 0; elif slot10/slot6 clear -> slot8 = 2,
	//  slot10 = 1, dispatch {Cache800,-1} on parent,
	//  gate 7. Poll prop 4 on params[0x18] node: clear
	//  -> Trigger 0x1D3/0x1D4 chain on params[0x18] node
	//  (buffers), tick delta > 0x14 -> slot6 = 1, clone
	//  Cache7F8 into slot4; slot6 clear -> LAB_54C14F;
	//  else marker + params[0x30] = 0, dispatch
	//  {Cache80C, Cache1FC} on parent, gate 8, dispatch
	//  0x4B {0.37} on parent, gate 9; slot6/slot5 update.
	//  Prop4 set -> same dispatch path (gates 10/11).
	//  LAB_54C14F: slot11-float word chain vec at
	//  +0x2A8..2C0 delta -> slot2; gates by slot6.
	//  Slot3 != slot8 -> marker params[0x2C] = -100,
	//  slot3 = slot8. Params[0x30] set && slot7/10
	//  clear -> Helper_54B530 (CurrentScriptNode=node),
	//  gate 12; send -11 {frac, floor} of slot1 to
	//  params[0x18] node, gate 13. LAB_54C51E: state
	//  0xE + frame-wait. Pop tail: delete slot4 list
	//  (@0x8718D0), stack -= 13, pop.
	static void Handler_54B770(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			delete RawListByType((uint32_t)thread->CurrentLocalSlot(4));
			for (int i = 0; i < 0xd; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0xd)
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		Node* const parent = ParentNode(node);
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		Vector4f endPosH;
		float pollAH = 0.0f;
		float pollBH = 0.0f;
		float flowH = 0.0f;
		Vector4f inVecH;
		float convH[4] = {};
		float dotH = 0.0f;
		uint32_t bufH2[2] = {};
		uint32_t bufH3[2] = {};
		uint32_t prop4wH = 0;
		uint32_t tbufH = 0;
		uint32_t tbuf2H = 0;
		float hbufH[2] = {};
		float buf2H[2] = {};
		const Node* savedNodeH = nullptr;
		auto cloneIntoSlot4 = [&](const uint32_t srcWord) {
			std::vector<char>* cloneList = nullptr;
			if (std::vector<char>* const src = RawListByType(srcWord))
				cloneList = new std::vector<char>(*src);
			delete RawListByType((uint32_t)thread->CurrentLocalSlot(4));
			thread->CurrentLocalSlot(4) = (int)(uintptr_t)cloneList;
		};
		if (state == 0)
		{
			thread->AdjustStackSize(0xd);
			if (DataType* const listType = (DataType*)GlobalScriptsArray[65])
				thread->CurrentLocalSlot(4) = (int)(uintptr_t)(std::vector<char>*)listType->ReturnNew(nullptr);
			if (node)
				node->_86B4B0(0xa);
			SetParamWord(node, 0x2c, 2);
			slotF(0) = 0.0f;
			slotF(1) = 2.0f;
			slotF(2) = 1.0f;
			thread->CurrentLocalSlot(3) = 1;
			thread->CurrentLocalSlot(5) = (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 4);
			thread->CurrentLocalSlot(6) = 0;
			thread->CurrentLocalSlot(7) = 0;
			thread->CurrentLocalSlot(8) = 1;
			{
				uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x804), 0xffffffff };
				if (parent)
					parent->_86A250(0x5e, buf);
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
			goto LabB9e7;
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
			{
				float f037 = 0.37f;
				if (parent)
					parent->_86A250(0x4b, &f037);
			}
			if (!gate(11))
				return;
			slotF(6) = 0.0f;
			goto LabC14f;
		}
		if (state == 11)
		{
			if (!gate(11))
				return;
			slotF(6) = 0.0f;
			goto LabC14f;
		}
		if (state == 12)
		{
			if (!gate(12))
				return;
			goto Case12Body;
		}
		if (state == 13)
		{
			if (!gate(13))
				return;
			goto Case13Body;
		}
		//  states 0xE/0xF
		if (!gate(0xf))
			return;
		goto LabB9e7;
	Case1Body:
		if (AnimLayer* const anim = AnimParent(node))
			anim->SetCrossBlendSpeed(0.0f);
		{
			float oneF = 1.0f;
			if (parent)
				parent->_86A250(0x4b, &oneF);
		}
		if (!gate(2))
			return;
	Case2Body:
		if (AnimLayer* const anim = AnimParent(node))
			anim->SetTargetCrossBlendFactor(0.0f);
		thread->CurrentLocalSlot(9) = (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 4);
		slotF(10) = 0.0f;
		slotF(11) = ParamFloat(ParamNode(node14, 0x18), 0x48);
		if (node)
			node->_86B4B0(0xa);
		SetParamWord(node, 0x30, 1);
		if (Node* const target58 = ParamNode(node20, 0x58))
			target58->TriggerGlobalScript(0x637, nullptr);
		if (!gate(3))
			return;
	Case3Body:
		SendScript_869E60(node18, -10, nullptr);
		if (!gate(4))
			return;
	LabB9e7:
		if (slotF(11) == 0.0f || ParamWord(node, 0x14) == 0)
		{
			uint32_t buf[2] = { 0, 0 };
			SendScript_869E60(parent, -36, buf);
			if (!gate(5))
				return;
		}
	Case5Body:
		if (ParamWord(node, 0x30) == 0)
		{
			thread->SetCurrentStackState(0xe);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
		{
			endPosH = Vector4f();
			if (MotionLayer* const motion = MotionParent(node))
				motion->GetWorldEndPos(endPosH);
			slotF(12) = endPosH.x * endPosH.x + endPosH.z * endPosH.z + endPosH.y * endPosH.y;
			pollAH = 0.0f; pollBH = 0.0f;
			PollFloat_86A6A0(parent, 0x6c, pollAH);
			PollFloat_86A6A0(parent, 0x6c, pollBH);
			if (slotF(12) > 0.01f || pollAH >= 0.05f || pollBH <= -0.05f)
			{
				slotF(7) = 0.0f;
				thread->CurrentLocalSlot(9) = (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 4);
			}
			else if ((int)ParamWord(ParamNode(CacheScriptNode, 0x274), 4) - thread->CurrentLocalSlot(9) > 0x32 && slotF(7) == 0.0f)
			{
				bufH2[0] = ParamWord(CacheScriptNode, 0x808); bufH2[1] = 0xffffffff;
				if (parent)
					parent->_86A250(0x5e, bufH2);
				if (!gate(6))
					return;
			Case6Body:
				thread->CurrentLocalSlot(7) = 1;
				thread->CurrentLocalSlot(3) = 7;
				thread->CurrentLocalSlot(8) = 7;
				if (node)
					node->_86B4B0(10);
				SetParamWord(node, 0x2c, 0xffffff9c);
			}
			if (slotF(12) <= 50.0f)
			{
				float pollV = 0.0f;
				PollFloat_86A6A0(parent, 0x6c, pollV);
				flowH = 0.0f - ParamFloat(CommonScriptNode, 0x4c) * pollV;
				if (flowH < -40.0f)
					flowH = -40.0f;
				else if (flowH > 40.0f)
					flowH = 40.0f;
				slotF(0) = flowH;
				slotF(1) = (flowH + 40.0f) * 0.05f;
				if (node)
					node->_86B4B0(10);
				cloneIntoSlot4(ParamWord(CacheScriptNode, 0x7ec));
				thread->CurrentLocalSlot(8) = 1;
			}
			else
			{
				float pollV = 0.0f;
				PollFloat_86A6A0(parent, 0x6a, pollV);
				flowH = 0.0f - ParamFloat(CommonScriptNode, 0x4c) * pollV;
				if (flowH < -40.0f)
					flowH = -40.0f;
				else if (flowH > 40.0f)
					flowH = 40.0f;
				slotF(0) = flowH;
				slotF(1) = (flowH + 40.0f) * 0.05f;
				if (node)
					node->_86B4B0(10);
				cloneIntoSlot4(ParamWord(CacheScriptNode, 0x7f0));
				thread->CurrentLocalSlot(8) = 0;
			}
			{
				inVecH = Vector4f();
				if (tBuiltin)
					tBuiltin->GetInVector(inVecH);
				convH[0]=inVecH.x; convH[1]=inVecH.y; convH[2]=inVecH.z; convH[3]=inVecH.a;
				if (node)
					node->ConvertDirectionToWorldSpaceV4((int*)convH);
				dotH = endPosH.x * convH[0] + endPosH.z * convH[2] + endPosH.y * convH[1];
				if (dotH >= -0.5f)
				{
					slotF(10) = 0.0f;
				}
				else if (slotF(10) == 0.0f && slotF(6) == 0.0f)
				{
					thread->CurrentLocalSlot(8) = 2;
					slotF(10) = 1.0f;
					bufH3[0] = ParamWord(CacheScriptNode, 0x800); bufH3[1] = 0xffffffff;
					if (parent)
						parent->_86A250(0x5e, bufH3);
					if (!gate(7))
						return;
				Case7Body:
					(void)0;
				}
			}
		}
		{
			prop4wH = 0;
			PollWord_869E80(node18, 4, prop4wH);
			if (prop4wH == 0)
			{
				tbufH = 0;
				if (node18)
					node18->TriggerGlobalScript(0x1d3, &tbufH);
				thread->CurrentLocalSlot(8) = (int)tbufH;
				if (tbufH == 0)
				{
					tbuf2H = 0;
					if (node18)
						node18->TriggerGlobalScript(0x1d4, &tbuf2H);
					thread->CurrentLocalSlot(8) = (int)tbuf2H;
					if (tbuf2H == 0)
					{
						if ((int)ParamWord(ParamNode(CacheScriptNode, 0x274), 4) - thread->CurrentLocalSlot(5) > 0x14)
						{
							thread->CurrentLocalSlot(6) = 1;
							if (node)
								node->_86B4B0(10);
							cloneIntoSlot4(ParamWord(CacheScriptNode, 0x7f8));
						}
						goto LabC14f;
					}
				}
				if (slotF(6) == 0.0f)
				{
					goto LabC14f;
				}
				if (node)
					node->_86B4B0(10);
				SetParamWord(node, 0x30, 0);
				{
					uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x80c), ParamWord(CacheScriptNode, 0x1fc) };
					if (parent)
						parent->_86A250(0x5e, buf);
				}
				if (!gate(8))
					return;
			Case8Body:
				{
					float f037 = 0.37f;
					if (parent)
						parent->_86A250(0x4b, &f037);
				}
				if (!gate(9))
					return;
			Case9Body:
				(void)0;
				slotF(6) = 0.0f;
				thread->CurrentLocalSlot(5) = (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 4);
			}
			else
			{
				if (slotF(6) != 0.0f)
				{
					if (node)
						node->_86B4B0(10);
					SetParamWord(node, 0x30, 0);
					uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x80c), ParamWord(CacheScriptNode, 0x1fc) };
					if (parent)
						parent->_86A250(0x5e, buf);
					if (!gate(10))
						return;
				Case10Body:
					{
						float f037 = 0.37f;
						if (parent)
							parent->_86A250(0x4b, &f037);
					}
					if (!gate(11))
						return;
				Case11Body:
					slotF(6) = 0.0f;
					goto LabC14f;
				}
				slotF(6) = 0.0f;
			}
		}
	LabC14f:
		if ((slotF(1) > 1.7f && slotF(1) <= 2.3f && slotF(1) != 2.3f) || slotF(6) != 0.0f)
		{
			Node* const slot11Node = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(11);
			const float delta = slot11Node ? (*(const float*)((const char*)slot11Node + 0x2ac) - *(const float*)((const char*)slot11Node + 700)) : 0.0f;
			slotF(2) = delta;
			const int32_t subFlag = (delta > 0.2f || delta < -0.2f) ? 1 : 0;
			if (subFlag == 0 && slotF(6) == 0.0f)
				goto LabC438;
			thread->CurrentLocalSlot(8) = 2;
			if (slotF(6) != 0.0f)
				thread->CurrentLocalSlot(8) = 8;
			{
				float cl = delta;
				if (cl < -1.0f)
					cl = -1.0f;
				else if (cl > 1.0f)
					cl = 1.0f;
				slotF(1) = (cl + 1.0f) * 2.0f;
			}
			if (slotF(6) == 0.0f)
			{
				if (node)
					node->_86B4B0(10);
				cloneIntoSlot4(ParamWord(CacheScriptNode, 0x7f4));
			}
		}
	LabC438:
		if (thread->CurrentLocalSlot(3) != thread->CurrentLocalSlot(8))
		{
			if (node)
				node->_86B4B0(10);
			SetParamWord(node, 0x2c, 0xffffff9c);
			thread->CurrentLocalSlot(3) = thread->CurrentLocalSlot(8);
		}
		if (ParamWord(node, 0x30) != 0)
		{
			if (slotF(7) == 0.0f && slotF(10) == 0.0f)
			{
				buf2H[0] = slotF(4); buf2H[1] = slotF(1);
				//  Native buffer: &fStack_80 = {slot1, slot4}
				//  (fStack_7c = pfVar5[4] stored above it).
				hbufH[0] = slotF(1); hbufH[1] = slotF(4);
				(void)buf2H;
				savedNodeH = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = node;
				Helper_54B530(thread, hbufH);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNodeH);
				if (!gate(12))
					return;
			Case12Body:
				(void)0;
			}
			{
				const float fl = floorf(slotF(1));
				float buf[3] = { slotF(1) - fl, fl, 0.0f };
				SendScript_869E60(node18, -11, buf);
			}
			if (!gate(13))
				return;
		Case13Body:
			(void)0;
		}
		thread->SetCurrentStackState(0xe);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Purpose: Handler native @0x549790 (thread handler
	//  for method 0x177): jump table @0x54A0xx, states
	//  0..0x12, 3 stack words. State 0 adjusts 3, slot0 =
	//  0, marker 0xF parent params[0x6C] = 0x18, marker 5
	//  parent params[0x24] = 7, marker 0x12A on parent,
	//  dispatch 0x5E {Cache528 list elem by parent
	//  params[0x24] (modelled direct list index), -1} on
	//  parent, gate 1, send -14 {1} to parent, gate 2.
	//  Params[0x20] params[0x88] set -> marker 1 on it,
	//  its params[+8] = 1; slot1 = params[0x14] word,
	//  marker 4, params[0x14] = 0, state 3 + sleep 0.32
	//  (0x3DA3D70A bits). States 3/4 gate 4: player ->
	//  poll 0x62D on params[0x14] params[0x48] node twice,
	//  TriggerGlobalScript 0x14D on the poll node, gate 5.
	//  LAB_549A04: flag bit2 clears (SetFlags(flags-4)
	//  when set) on params[0x1C] params[0x20]/[0x24]
	//  nodes into slot2. Helper_62E110 + CallPropertySetter
	//  (0x28, 1.0f) on params[0x20] params[0x90] (gate 6),
	//  [0x94] (gate 7), [0x98] (gate 8) nodes (Common node
	//  current during helpers). Poll prop 0x21 on
	//  params[0x18] node: set -> Helper_543B00(0) raw bits
	//  + TriggerScript 0x41/0x41 on the poll node, gate 9.
	//  Marker 1 on params[0x18] node, its params[0x18]
	//  params[0x28] = 1. Slot0 clear && poll 0xF5 byte at
	//  +0x284 clear: poll 0x62D twice -> Trigger 0x14F on
	//  poll node, gate 10; poll 0x13A word, Trigger
	//  GlobalScript 0x1B3 {2} on poll node, gate 11.
	//  Params[0x20] params[0x88] set && Cache254
	//  params[0x28] node params[0x28] clear -> marker 1
	//  on the 0x88 node, its params[+8] = 0. Marker 4,
	//  params[0x14] = slot1, Helper_543D90, gate 12,
	//  TriggerScript 0x3A/0x3A {params[0x20] word} on
	//  params[0x20] node, gate 13, IgnoreNode on slot1
	//  node (params[0x14] word), gate 14. Poll 0xF5 on
	//  params[0x18] node, poll prop 0x5E, marker 0x5E on
	//  params[0x18] node, PerformOperation(9) push_back
	//  {params[0x20] word} onto the poll list (modelled
	//  ListPushByType 65), send -4 {pollF5 word, 1, 0.5f}
	//  to Cache254 params[0x50] node, gate 15. Trigger
	//  GlobalScript 0x579 on Cache268 params[0x20] node,
	//  gate 16. Marker 0x2C on parent, parent
	//  params[0x100] = 1, TriggerGlobalScript 0x5BB on
	//  params[0x20] params[0x58] node, gate 17, send -36
	//  {2, 0x1B} to parent, gate 18 -> pop. Pop tail:
	//  stack -= 3, pop.
	static void Handler_549790(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 3; ++i)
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
		Node* target90H = nullptr;
		Node* target94H = nullptr;
		Node* target98H = nullptr;
		uint32_t pvH = 0;
		uint32_t pv2H = 0;
		uint32_t pv3H = 0;
		uint32_t twoH = 2;
		Node* const parent = ParentNode(node);
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		auto flagClearBit2 = [&](Node* target) {
			if (target)
			{
				const uint32_t flags = target->m_Flags.m_Flags & 0xfff;
				if (((flags >> 2) & 1) != 0)
					target->SetFlags((int)flags - 4);
			}
		};
		auto helper62E110On = [&](Node* target) {
			int slotWord = (int)(uintptr_t)target;
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slotWord);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		};
		if (state == 0)
		{
			thread->AdjustStackSize(3);
			thread->CurrentLocalSlot(0) = 0;
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0x18);
			if (parent)
				parent->_86B4B0(5);
			SetParamWord(parent, 0x24, 7);
			if (parent)
				parent->_86B4B0(0x12a);
			{
				//  Native double-index list read (Cache528
				//  struct chain by parent params[0x24]);
				//  modelled as direct list65 index.
				uint32_t buf[2] = { ListElemByType(65, ParamWord(CacheScriptNode, 0x528), (int)ParamWord(parent, 0x24)), 0xffffffff };
				if (parent)
					parent->_86A250(0x5e, buf);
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
		if (state == 3 || state == 4)
		{
			if (!gate(4))
				return;
			goto Case34Body;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto Lab9a04;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto Case6Tail;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto Case7Tail;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto Case8Tail;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto Case9Tail;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			{
				uint32_t pv3w = 0;
				PollWord_86A6A0(node18, 0x13a, pv3w);
				uint32_t twoW = 2;
				Node* const pv3Node2 = (Node*)(uintptr_t)pv3w;
				if (pv3Node2)
					pv3Node2->TriggerGlobalScript(0x1b3, &twoW);
			}
			if (!gate(11))
				return;
			goto LParams88Top;
		}
		if (state == 11)
		{
			if (!gate(11))
				return;
			goto LParams88Top;
		}
		if (state == 12)
		{
			if (!gate(12))
				return;
			goto Case12Body;
		}
		if (state == 13)
		{
			if (!gate(13))
				return;
			goto Case13Body;
		}
		if (state == 14)
		{
			if (!gate(14))
				return;
			goto Case14Body;
		}
		if (state == 15)
		{
			if (!gate(15))
				return;
			goto Case15Body;
		}
		if (state == 16)
		{
			if (!gate(16))
				return;
			goto Case16Body;
		}
		if (state == 17)
		{
			if (!gate(17))
				return;
			goto Case17Body;
		}
		//  state 18
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x12);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Case1Body:
		{
			uint32_t buf[1] = { 1 };
			SendScript_869E60(parent, -14, buf);
		}
		if (!gate(2))
			return;
	Case2Body:
		if (ParamWord(ParamNode(node20, 0x18), 0x88) != 0)
		{
			Node* const target88 = ParamNode(ParamNode(node20, 0x18), 0x88);
			if (target88)
				target88->_86B4B0(1);
			SetParamWord(target88, 0x8, 1);
		}
		thread->CurrentLocalSlot(1) = (int)ParamWord(node, 0x14);
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x14, 0);
		thread->SetCurrentStackState(3);
		{
			float v32;
			const uint32_t bits32 = 0x3da3d70a;
			std::memcpy(&v32, &bits32, sizeof(v32));
			thread->SetSleepTime(v32, false);
		}
		return;
	Case34Body:
		if (IsPlayerNode(node))
		{
			Node* const seat48 = ParamNode(ParamNode(node14, 0x48), 0x18);
			pvH = 0;
			PollWord_86A6A0(seat48, 0x62d, pvH);
			if (pvH != 0)
			{
				PollWord_86A6A0(seat48, 0x62d, pvH);
				Node* const pvNode = (Node*)(uintptr_t)pvH;
				if (pvNode)
					pvNode->TriggerGlobalScript(0x14d, nullptr);
				if (!gate(5))
					return;
			}
		}
	Lab9a04:
		thread->CurrentLocalSlot(2) = (int)ParamWord(ParamNode(node, 0x1c), 0x20);
		flagClearBit2(ParamNode(ParamNode(node, 0x1c), 0x20));
		thread->CurrentLocalSlot(2) = (int)ParamWord(ParamNode(node, 0x1c), 0x24);
		flagClearBit2(ParamNode(ParamNode(node, 0x1c), 0x24));
		if (ParamWord(ParamNode(node20, 0x18), 0x90) != 0)
		{
			target90H = ParamNode(ParamNode(node20, 0x18), 0x90);
			helper62E110On(target90H);
			if (!gate(6))
				return;
		Case6Tail:
			{
				float oneF = 1.0f;
				if (target90H)
					target90H->CallPropertySetter(0x28, &oneF);
			}
		}
		if (ParamWord(ParamNode(node20, 0x18), 0x94) != 0)
		{
			target94H = ParamNode(ParamNode(node20, 0x18), 0x94);
			helper62E110On(target94H);
			if (!gate(7))
				return;
		Case7Tail:
			{
				float oneF = 1.0f;
				if (target94H)
					target94H->CallPropertySetter(0x28, &oneF);
			}
		}
		if (ParamWord(ParamNode(node20, 0x18), 0x98) != 0)
		{
			target98H = ParamNode(ParamNode(node20, 0x18), 0x98);
			helper62E110On(target98H);
			if (!gate(8))
				return;
		Case8Tail:
			{
				float oneF = 1.0f;
				if (target98H)
					target98H->CallPropertySetter(0x28, &oneF);
			}
		}
		{
			uint32_t poll21 = 0;
			PollWord_869E80(node18, 0x21, poll21);
			if (poll21 != 0)
			{
				Node* const pollNode = (Node*)(uintptr_t)poll21;
				PollWord_869E80(node18, 0x21, poll21);
				if (pollNode)
				{
					uint32_t& w94 = NodeWordRef(pollNode, 0x94);
					w94 = (w94 & ~0xf00u);
					NodeWordRef(pollNode, 0x80) = 0;
					*(uint8_t*)((char*)pollNode + 0x14) |= 8;
				}
				PollWord_869E80(node18, 0x21, poll21);
				if (pollNode)
					pollNode->TriggerScript(0x41, 0x41, nullptr);
				if (!gate(9))
					return;
			}
		}
	Case9Tail:
		if (node18)
			node18->_86B4B0(1);
		SetParamWord(ParamNode(node18, 0x18), 0x28, 1);
		if (thread->CurrentLocalSlot(0) == 0)
		{
			pvH = 0;
			PollWord_86A6A0(node18, 0xf5, pvH);
			Node* const pvNode = (Node*)(uintptr_t)pvH;
			const uint32_t seatByte = pvNode ? *(const uint8_t*)((const char*)pvNode + 0x284) : 0;
			if (seatByte == 0)
			{
				pv2H = 0;
				PollWord_86A6A0(node18, 0x62d, pv2H);
				if (pv2H != 0)
				{
					PollWord_86A6A0(node18, 0x62d, pv2H);
					Node* const pv2Node = (Node*)(uintptr_t)pv2H;
					if (pv2Node)
						pv2Node->TriggerGlobalScript(0x14f, nullptr);
					if (!gate(10))
						return;
				Case10Tail:
					(void)0;
				}
				pv3H = 0;
				PollWord_86A6A0(node18, 0x13a, pv3H);
				{
					twoH = 2;
					Node* const pv3Node = (Node*)(uintptr_t)pv3H;
					if (pv3Node)
						pv3Node->TriggerGlobalScript(0x1b3, &twoH);
				}
				if (!gate(11))
					return;
			Case11Tail:
				(void)0;
			}
		}
	LParams88Top:
		if (ParamWord(ParamNode(node20, 0x18), 0x88) != 0)
		{
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			Node* const c254_28 = ParamNode(cache254, 0x28);
			if (ParamWord(c254_28, 0x28) == 0)
			{
				Node* const target88 = ParamNode(ParamNode(node20, 0x18), 0x88);
				if (target88)
					target88->_86B4B0(1);
				SetParamWord(target88, 0x8, 0);
			}
		}
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x14, (uint32_t)thread->CurrentLocalSlot(1));
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_543D90(thread, 0);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(12))
			return;
	Case12Body:
		{
			uint32_t buf[1] = { ParamWord(node, 0x20) };
			if (node20)
				node20->TriggerScript(0x3a, 0x3a, (const uint8_t*)buf);
		}
		if (!gate(13))
			return;
	Case13Body:
		{
			uint32_t buf[1] = { (uint32_t)thread->CurrentLocalSlot(1) };
			Node* const slot1Node = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1);
			if (slot1Node)
				slot1Node->IgnoreNode((int*)buf);
		}
		if (!gate(14))
			return;
	Case14Body:
		{
			pvH = 0;
			PollWord_86A6A0(node18, 0xf5, pvH);
			uint32_t poll5e = 0;
			PollWord_869E80(node18, 0x5e, poll5e);
			if (node18)
				node18->_86B4B0(0x5e);
			{
				std::vector<char>* const list = RawListByType(poll5e);
				const int elemSize = ListElemSizeByType(65);
				if (list && elemSize > 0)
				{
					const size_t stride = (size_t)elemSize * 4;
					const size_t offset = list->size();
					list->resize(offset + stride);
					*(uint32_t*)(list->data() + offset) = ParamWord(node, 0x20);
				}
			}
			uint32_t buf[3] = { pvH, 1, 0x3f000000 };
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50), -4, buf);
		}
		if (!gate(15))
			return;
	Case15Body:
		if (Node* const cache268_20 = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20))
			cache268_20->TriggerGlobalScript(0x579, nullptr);
		if (!gate(16))
			return;
	Case16Body:
		if (parent)
			parent->_86B4B0(0x2c);
		SetParamWord(parent, 0x100, 1);
		if (Node* const target58 = ParamNode(node20, 0x58))
			target58->TriggerGlobalScript(0x5bb, nullptr);
		if (!gate(17))
			return;
	Case17Body:
		{
			uint32_t buf[2] = { 2, 0x1b };
			SendScript_869E60(parent, -36, buf);
		}
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x12);
			if (result == 1)
				return;
		}
		popTail();
	}

	//  Purpose: Handler native @0x557F90 (thread handler
	//  for methods 0x42E/0x622/0x623): jump table
	//  @0x5582xx, states 0..5, 16 stack words. State 0
	//  adjusts 16, send -3 {3, 5.0f, 0} to parent, gate 1,
	//  marker 0xF parent params[0x6C] = 0x14; params[0x24]
	//  set -> marker 8 params[0x24] = 0, slots 1-3 =
	//  converted up vector on node, gate 2; slot2 > 0.4 ->
	//  reinstall self (next Handler_556EC0), gate 3.
	//  State 4 + SetSleepTime(-1.0f). States 4/5 gate 5
	//  pop-only (return on 1). Pop tail: stack -= 16, pop.
	static void Handler_557F90(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 0x10; ++i)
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		Node* const parent = ParentNode(node);
		if (state == 0)
		{
			thread->AdjustStackSize(0x10);
			{
				uint32_t buf[3] = { 3, 0x40a00000, 0 };
				SendScript_869E60(parent, -3, buf);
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
			if (slotF(2) > 0.4f)
			{
				thread->StoreMethodInformation(&Handler_557F90, -1, &Handler_556EC0, node, (Scriptbaked*)GlobalScriptsArray[199]);
				if (!gate(3))
					return;
			}
			goto SleepTail;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto SleepTail;
		}
		if (state == 4 || state == 5)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(5);
				if (result == 1)
					return;
			}
			popTail();
			return;
		}
	Case1Body:
		if (parent)
			parent->_86B4B0(0xf);
		SetParamWord(parent, 0x6c, 0x14);
		if (ParamWord(node, 0x24) != 0)
		{
			if (node)
				node->_86B4B0(8);
			SetParamWord(node, 0x24, 0);
			Vector4f upVec;
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			float buf[4] = { upVec.x, upVec.y, upVec.z, upVec.a };
			if (node)
				node->ConvertDirectionToWorldSpaceV4((int*)buf);
			slotF(1) = buf[0];
			slotF(2) = buf[1];
			slotF(3) = buf[2];
			if (!gate(2))
				return;
		Case2Body:
			if (slotF(2) > 0.4f)
			{
				thread->StoreMethodInformation(&Handler_557F90, -1, &Handler_556EC0, node, (Scriptbaked*)GlobalScriptsArray[199]);
				if (!gate(3))
					return;
			}
		}
	SleepTail:
		thread->SetCurrentStackState(4);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: method 0x42E state @0x558220: marker 8,
	//  params[0x24] = 0, install Handler_557F90 (next
	//  Handler_548CC0) via StoreMethodInformation(self,
	//  -1, next, node, GlobalScriptsArray[199]), Decrease.
	static void State_558220(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(8);
		SetParamWord(node, 0x24, 0);
		thread->StoreMethodInformation(&Handler_557F90, -1, &Handler_548CC0, node, (Scriptbaked*)GlobalScriptsArray[199]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x622 state @0x558260: marker 8,
	//  params[0x24] = 0, install Handler_557F90 (next
	//  Handler_548CC0) via StoreMethodInformation,
	//  Decrease.
	static void State_558260(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(8);
		SetParamWord(node, 0x24, 0);
		thread->StoreMethodInformation(&Handler_557F90, -1, &Handler_548CC0, node, (Scriptbaked*)GlobalScriptsArray[199]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x623 state @0x5582A0: slot0 = 1;
	//  slots 1-3 = converted up vector (globals {0,1,0,0})
	//  on params[0x14] node (bail); dot(slot2, 0.4) const
	//  ([0x9B74F0]) > slot2 or slot0 clear -> Decrease.
	//  Slots 4-6 = world pos of params[0x20] node (bail);
	//  slot7 = GetSharedProbe(params[0x14] params[0x48]
	//  node) word (bail); slots 8-10 = parent end pos
	//  (@0x4CEEF0 model on params[0x14] params[0x48] node)
	//  * 0.12 ([0x9BF29C]); slot11 = len(slots 8-10),
	//  slot12 = 1.0; len > 8.0 ([0x9B5D9C]) -> normalize
	//  slots 8-10 by 8/len, slot12 = 4.0 ([0x9B355C]);
	//  else slot12 = len * 0.5. Slots 8-10 += converted
	//  left vector * 0.5 (on params[0x20] node) + up
	//  vector -> slots 13-15 (bail between reads in
	//  native order). TriggerGlobalScript 0xB8 on slot7
	//  probe node (bail); SetPos(slot7 node, slots
	//  13-15 + slots 4-6*2 modelled); probe node
	//  +0xF0 = 0.38 ([0x9BF53C]); CallPropertySetter
	//  (0xF3, slot12+1.0) on probe node (bail); probe
	//  node +0xE8 = Common params[0xBC] word (bail);
	//  TriggerScript 0x3A/0x3A {node14 word} on
	//  params[0x14] node (bail); TriggerScript 0x3A/0x3A
	//  {params[0x20] word} on probe node (bail);
	//  TriggerScript 0x44/0xAE (null) on probe node
	//  (bail); TriggerScript 0x46/0xB0 {-1, slot7word,
	//  slots4-6*2 + slots13-15} on probe node; result
	//  word0 set -> slot0 = 0; slot0 clear -> Decrease;
	//  else reinstall Handler_557F90 (next
	//  Handler_556EC0). Decrease.
	static void State_5582A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node20 = ParamNode(node, 0x20);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		thread->CurrentLocalSlot(0) = 1;
		{
			float buf[4] = { 0.0f, 1.0f, 0.0f, 0.0f };
			if (node14)
				node14->ConvertDirectionToWorldSpaceV4((int*)buf);
			slotF(1) = buf[0];
			slotF(2) = buf[1];
			slotF(3) = buf[2];
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (0.4f > slotF(2) || thread->CurrentLocalSlot(0) == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			Vector4f wp;
			if (node20)
				node20->GetWorldPos(wp);
			slotF(4) = wp.x;
			slotF(5) = wp.y;
			slotF(6) = wp.z;
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const seat48 = ParamNode(node14, 0x48);
		CollisionProbe* probe = nullptr;
		if (seat48)
			seat48->GetSharedProbe(&probe);
		thread->CurrentLocalSlot(7) = (int)(uintptr_t)probe;
		Node* const probeNode = (Node*)(uintptr_t)probe;
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Vector4f endPos;
		if (MotionLayer* const motion = MotionParent(node))
			motion->GetWorldEndPos(endPos);
		slotF(8) = endPos.x * 0.12f;
		slotF(9) = endPos.y * 0.12f;
		slotF(10) = endPos.z * 0.12f;
		const float len = sqrtf(slotF(8) * slotF(8) + slotF(9) * slotF(9) + slotF(10) * slotF(10));
		slotF(11) = len;
		slotF(12) = 1.0f;
		if (len > 8.0f)
		{
			const float scale = 8.0f / len;
			slotF(8) *= scale;
			slotF(9) *= scale;
			slotF(10) *= scale;
			slotF(12) = 4.0f;
		}
		else
		{
			slotF(12) = len * 0.5f;
		}
		{
			Vector4f leftVec;
			if (tBuiltin)
				tBuiltin->GetLeftVector(leftVec);
			float conv[4] = { leftVec.x, leftVec.y, leftVec.z, leftVec.a };
			if (node)
				node->ConvertDirectionToWorldSpaceV4((int*)conv);
			Vector4f upVec;
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			slotF(13) = slotF(8) * 0.5f + conv[0] * 0.5f + upVec.x;
			slotF(14) = slotF(9) * 0.5f + conv[1] * 0.5f + upVec.y;
			slotF(15) = slotF(10) * 0.5f + conv[2] * 0.5f + upVec.z;
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (probeNode)
			probeNode->TriggerGlobalScript(0xb8, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (probeNode)
			probeNode->SetPos(Vector4f(slotF(13) + slotF(4) * 2.0f, slotF(14) + slotF(5) * 2.0f, slotF(15) + slotF(6) * 2.0f, 0.0f));
		if (probeNode)
			*(float*)((char*)probeNode + 0xf0) = 0.38f;
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			float propVal = slotF(12) + 1.0f;
			if (probeNode)
				probeNode->CallPropertySetter(0xf3, &propVal);
		}
		if (probeNode)
			NodeWordRef(probeNode, 0xe8) = ParamWord(CommonScriptNode, 0xbc);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { ParamWord(node, 0x14) };
			if (node14)
				node14->TriggerScript(0x3a, 0x3a, (const uint8_t*)buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { ParamWord(node, 0x20) };
			if (probeNode)
				probeNode->TriggerScript(0x3a, 0x3a, (const uint8_t*)buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (probeNode)
			probeNode->TriggerScript(0x44, 0xae, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			float buf[6] = { 0.0f, 0.0f, slotF(13) + slotF(4) * 2.0f, slotF(14) + slotF(5) * 2.0f, slotF(15) + slotF(6) * 2.0f, 0.0f };
			*(uint32_t*)(buf + 0) = 0xffffffff;
			*(uint32_t*)(buf + 1) = (uint32_t)thread->CurrentLocalSlot(7);
			if (probeNode)
				probeNode->TriggerScript(0x46, 0xb0, (const uint8_t*)buf);
			if (*(uint32_t*)buf != 0)
				thread->CurrentLocalSlot(0) = 0;
		}
		if (thread->CurrentLocalSlot(0) != 0)
			thread->StoreMethodInformation(&Handler_557F90, -1, &Handler_556EC0, node, (Scriptbaked*)GlobalScriptsArray[199]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x313 state @0x558D40: word at
	//  params[0x18] params[0x18] params[0x144] clear ->
	//  Decrease only; slot0 set -> install Handler_548400
	//  (next Handler_548CC0); slot0 clear -> install
	//  Handler_548400 (next Handler_557F90); both via
	//  StoreMethodInformation(self,-1,next,node,
	//  GlobalScriptsArray[199]); Decrease.
	static void State_558D40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const chain = ParamNode(ParamNode(ParamNode(node, 0x18), 0x18), 0x18);
		if (ParamWord(chain, 0x144) == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (thread->CurrentLocalSlot(0) != 0)
			thread->StoreMethodInformation(&Handler_548400, -1, &Handler_548CC0, node, (Scriptbaked*)GlobalScriptsArray[199]);
		else
			thread->StoreMethodInformation(&Handler_548400, -1, &Handler_557F90, node, (Scriptbaked*)GlobalScriptsArray[199]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Handler native @0x548400 (thread handler
	//  for methods 0x313/0x42E/0x622/0x623): jump table
	//  @0x548Cxx, states 0..0xD, 3 stack words. State 0
	//  adjusts 3, slot0 = 0, marker 0xF parent
	//  params[0x6C] = 0x14, send -20 (null) to parent,
	//  gate 1. Seat byte (params[0x14] params[0x48] node
	//  +0x284) clear -> marker 0xC on params[0x18] node,
	//  dispatch 0x5E {elem2 of params[0x34] list65,
	//  Cache1FC} on parent, gate 2; else dispatch {Cache
	//  7E8, Cache1FC} on parent, gate 3. Slots 1/2 =
	//  params[0x18] params[0x18] params[0x144]/[0x140];
	//  send -5 {params[0x20] word} to params[0x20] node,
	//  gate 4. Markers 0x2A/0x33/0x29 on params[0x18]
	//  node restore params[0x144]=slot1, [0x1AC]=0,
	//  [0x140]=slot2; parent +0x164 vec converted from
	//  world on params[0x18] node into its params
	//  [0x158..160] (marker 0x2D), gate 5. Quat result =
	//  parent +0x174 quat (x) conj(world orient of
	//  params[0x20] node) into params[0x164..170]
	//  (marker 0x2E), gate 6. Seat byte clear -> state 7
	//  + sleep 0x3D23D70A bits; else LAB_548BBB: state
	//  0xC + sleep -1. States 7/8 gate 8:
	//  params[0x14] params[0x48] params[0x1D8] set ->
	//  Helper_62E110 (Common), gate 9. LAB_548B54:
	//  send -12 {2} to parent, gate 10; params[0x14]
	//  params[0x54] set -> send -21 to it, gate 11 ->
	//  LAB_548BBB. States 12/13 gate 13 pop-only.
	//  Pop tail: stack -= 3, pop.
	static void Handler_548400(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 3; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0xd)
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
		Node* seat48H = nullptr;
		Node* const parent = ParentNode(node);
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		auto sleepC = [&]() {
			thread->SetCurrentStackState(0xc);
			thread->SetSleepTime(-1.0f, false);
		};
		if (state == 0)
		{
			thread->AdjustStackSize(3);
			thread->CurrentLocalSlot(0) = 0;
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0x14);
			SendScript_869E60(parent, -20, nullptr);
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
			goto Case2Tail;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto Case3Tail;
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
			goto Case6Tail;
		}
		if (state == 7 || state == 8)
		{
			if (!gate(8))
				return;
			goto Lab48b54;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto Lab48b54;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			goto Case10Body;
		}
		if (state == 11)
		{
			if (!gate(11))
				return;
			sleepC();
			return;
		}
		if (state == 12 || state == 13)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(0xd);
				if (result == 1)
					return;
			}
			popTail();
			return;
		}
	Case1Body:
		{
			seat48H = ParamNode(node14, 0x48);
			const uint32_t seatByte = seat48H ? *(const uint8_t*)((const char*)seat48H + 0x284) : 0;
			if (seatByte == 0)
			{
				if (node18)
					node18->_86B4B0(0xc);
				uint32_t buf[2] = { ListElemByType(65, ParamWord(node, 0x34), 2), ParamWord(CacheScriptNode, 0x1fc) };
				if (parent)
					parent->_86A250(0x5e, buf);
				if (!gate(2))
					return;
			}
			else
			{
				uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7e8), ParamWord(CacheScriptNode, 0x1fc) };
				if (parent)
					parent->_86A250(0x5e, buf);
				if (!gate(3))
					return;
			}
		}
	Case2Tail:
		thread->CurrentLocalSlot(1) = (int)ParamWord(ParamNode(node18, 0x18), 0x144);
		thread->CurrentLocalSlot(2) = (int)ParamWord(ParamNode(node18, 0x18), 0x140);
		{
			uint32_t buf[1] = { ParamWord(node, 0x20) };
			SendScript_869E60(node20, -5, buf);
		}
		if (!gate(4))
			return;
	Case3Tail:
		(void)0;
	Case4Body:
		{
			Node* const node18_18 = ParamNode(node18, 0x18);
			if (node18)
				node18->_86B4B0(0x2a);
			SetParamWord(node18_18, 0x144, (uint32_t)thread->CurrentLocalSlot(1));
			if (node18)
				node18->_86B4B0(0x33);
			SetParamWord(node18_18, 0x1ac, 0);
			if (node18)
				node18->_86B4B0(0x29);
			SetParamWord(node18_18, 0x140, (uint32_t)thread->CurrentLocalSlot(2));
		}
		{
			Vector4f convIn;
			convIn.x = *(const float*)((const char*)parent + 0x164);
			convIn.y = *(const float*)((const char*)parent + 0x168);
			convIn.z = *(const float*)((const char*)parent + 0x16c);
			convIn.a = *(const float*)((const char*)parent + 0x170);
			Vector4f outV;
			if (node18)
				node18->ConvertFromWorldSpace(outV, convIn);
			if (node18)
				node18->_86B4B0(0x2d);
			Node* const node18_18 = ParamNode(node18, 0x18);
			SetParamFloat(node18_18, 0x158, outV.x);
			SetParamFloat(node18_18, 0x15c, outV.y);
			SetParamFloat(node18_18, 0x160, outV.z);
		}
		if (!gate(5))
			return;
	Case5Body:
		{
			float pq[4];
			pq[0] = *(const float*)((const char*)parent + 0x174);
			pq[1] = *(const float*)((const char*)parent + 0x178);
			pq[2] = *(const float*)((const char*)parent + 0x17c);
			pq[3] = *(const float*)((const char*)parent + 0x180);
			float wo[4] = {};
			if (node20)
				node20->GetWorldOrient((int*)wo);
			float conjQ[4] = { -wo[0], -wo[1], -wo[2], wo[3] };
			float res[4];
			QuatMul(pq, conjQ, res);
			if (node18)
				node18->_86B4B0(0x2e);
			Node* const node18_18 = ParamNode(node18, 0x18);
			SetParamFloat(node18_18, 0x164, res[0]);
			SetParamFloat(node18_18, 0x168, res[1]);
			SetParamFloat(node18_18, 0x16c, res[2]);
			SetParamFloat(node18_18, 0x170, res[3]);
		}
		if (!gate(6))
			return;
	Case6Tail:
		{
			seat48H = ParamNode(node14, 0x48);
			const uint32_t seatByte = seat48H ? *(const uint8_t*)((const char*)seat48H + 0x284) : 0;
			if (seatByte == 0)
			{
				thread->SetCurrentStackState(7);
				float v32;
				const uint32_t bits32 = 0x3d23d70a;
				std::memcpy(&v32, &bits32, sizeof(v32));
				thread->SetSleepTime(v32, false);
				return;
			}
		}
		sleepC();
		return;
	Lab48b54:
		{
			Node* const seat48inner = ParamNode(ParamNode(node14, 0x48), 0x18);
			if (ParamWord(seat48inner, 0x1d8) != 0)
			{
				int slotWord = (int)ParamWord(seat48inner, 0x1d8);
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, &slotWord);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
				if (!gate(9))
					return;
			}
			uint32_t buf[1] = { 2 };
			SendScript_869E60(parent, -12, buf);
		}
		if (!gate(10))
			return;
	Case10Body:
		if (ParamWord(ParamNode(node14, 0x18), 0x54) != 0)
		{
			SendScript_869E60(ParamNode(node14, 0x54), -21, nullptr);
			if (!gate(11))
				return;
		}
		sleepC();
	}

	//  Purpose: Handler native @0x548CC0 (thread handler
	//  for methods 0x313/0x621/0x622): states 0..0x11, 9
	//  stack words. State 0 adjusts 9, slots 5-7 = 0,
	//  slot8 = 1.0, slot0 = 0, send -3 {5, 1.0f, 0} to
	//  parent, gate 1, marker 0xF parent params[0x6C] =
	//  0x12. Seat byte clear -> marker 0xC, dispatch 0x5E
	//  {elem3 of params[0x34] list65, Cache1FC} on parent,
	//  gate 2; else dispatch {Cache80C, Cache1FC}, gate 3.
	//  Slot1 = FindNode("Driver_Player") on node, gate 4.
	//  Slots 2-4 = world pos of node, gate 5. Slots 5-8 =
	//  world orient of params[0x20] node, gate 6.
	//  SetWorldEndPos(parent, slots 2-4), SetWorldEndOrient
	//  (parent, slots 5-8), parent end pos converted on
	//  params[0x18] node into its params[0x158..160]
	//  (marker 0x2D), gate 7. Quat result endOrient (x)
	//  conj(worldOrient) into params[0x164..170] (marker
	//  0x2E), gate 8. Seat byte set -> LAB_5495EE: state
	//  0x10 + sleep -1; else send -14 {2} to parent,
	//  gate 9, state 10 + sleep 0.35 (0x3EB33333 bits).
	//  States 10/11 gate 0xB: send -13 {2} to params[0x14]
	//  params[0x54] node, gate 12 -> LAB_549584: state
	//  0xD + sleep 0.15 (0x3E19999A bits). States 13/14
	//  gate 0xE: params[0x54] clear -> LAB_5495EE; else
	//  send -26 to the 0x54 node, gate 15 ->
	//  LAB_5495EE. States 16/17 gate 0x11 pop-only.
	//  Pop tail: stack -= 9, pop.
	static void Handler_548CC0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 9; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x11)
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		Node* seat48H = nullptr;
		Node* const parent = ParentNode(node);
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		auto sleep16 = [&]() {
			thread->SetCurrentStackState(0x10);
			thread->SetSleepTime(-1.0f, false);
		};
		auto sleep13 = [&]() {
			thread->SetCurrentStackState(0xd);
			float v15;
			const uint32_t bits15 = 0x3e19999a;
			std::memcpy(&v15, &bits15, sizeof(v15));
			thread->SetSleepTime(v15, false);
		};
		if (state == 0)
		{
			thread->AdjustStackSize(9);
			thread->CurrentLocalSlot(5) = 0;
			thread->CurrentLocalSlot(6) = 0;
			slotF(7) = 0.0f;
			slotF(8) = 1.0f;
			thread->CurrentLocalSlot(0) = 0;
			{
				float buf[3] = { 0.0f, 1.0f, 0.0f };
				*(uint32_t*)buf = 5;
				SendScript_869E60(parent, -3, buf);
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
			goto Case2Tail;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto Case3Tail;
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
			goto Case8Body;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto Case9Body;
		}
		if (state == 10 || state == 11)
		{
			if (!gate(0xb))
				return;
			goto Case1011Body;
		}
		if (state == 12)
		{
			if (!gate(12))
				return;
			goto Lab9584;
		}
		if (state == 13 || state == 14)
		{
			if (!gate(0xe))
				return;
			goto Case1314Body;
		}
		if (state == 15)
		{
			if (!gate(15))
				return;
			sleep16();
			return;
		}
		//  states 0x10/0x11
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x11);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Case1Body:
		if (parent)
			parent->_86B4B0(0xf);
		SetParamWord(parent, 0x6c, 0x12);
		{
			seat48H = ParamNode(node14, 0x48);
			const uint32_t seatByte = seat48H ? *(const uint8_t*)((const char*)seat48H + 0x284) : 0;
			if (seatByte == 0)
			{
				if (node)
					node->_86B4B0(0xc);
				uint32_t buf[2] = { ListElemByType(65, ParamWord(node, 0x34), 3), ParamWord(CacheScriptNode, 0x1fc) };
				if (parent)
					parent->_86A250(0x5e, buf);
				if (!gate(2))
					return;
			}
			else
			{
				uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x80c), ParamWord(CacheScriptNode, 0x1fc) };
				if (parent)
					parent->_86A250(0x5e, buf);
				if (!gate(3))
					return;
			}
		}
	Case2Tail:
		thread->CurrentLocalSlot(1) = (int)(uintptr_t)(node ? node->FindNode("Driver_Player") : nullptr);
		if (!gate(4))
			return;
	Case3Tail:
		(void)0;
	Case4Body:
		{
			Vector4f wp;
			if (node)
				node->GetWorldPos(wp);
			slotF(2) = wp.x;
			slotF(3) = wp.y;
			slotF(4) = wp.z;
		}
		if (!gate(5))
			return;
	Case5Body:
		{
			float orient[4] = {};
			if (node20)
				node20->GetWorldOrient((int*)orient);
			slotF(5) = orient[0];
			slotF(6) = orient[1];
			slotF(7) = orient[2];
			slotF(8) = orient[3];
		}
		if (!gate(6))
			return;
	Case6Body:
		if (MotionLayer* const motion = MotionParent(node))
		{
			motion->SetWorldEndPos(Vector4f(slotF(2), slotF(3), slotF(4), 0.0f));
			float tq[4] = { slotF(5), slotF(6), slotF(7), slotF(8) };
			motion->SetWorldEndOrient(*reinterpret_cast<Orientation*>(tq));
		}
		{
			Vector4f endPos;
			if (MotionLayer* const motion = MotionParent(node))
				motion->GetWorldEndPos(endPos);
			Vector4f outV;
			if (node18)
				node18->ConvertFromWorldSpace(outV, endPos);
			if (node18)
				node18->_86B4B0(0x2d);
			SetParamFloat(ParamNode(node18, 0x18), 0x158, outV.x);
			SetParamFloat(ParamNode(node18, 0x18), 0x15c, outV.y);
			SetParamFloat(ParamNode(node18, 0x18), 0x160, outV.z);
		}
		if (!gate(7))
			return;
	Case7Body:
		{
			Orientation endOrient;
			if (MotionLayer* const motion = MotionParent(node))
				motion->GetWorldEndOrient(endOrient);
			float eo[4];
			std::memcpy(eo, &endOrient, sizeof(eo));
			float wo[4] = {};
			if (node20)
				node20->GetWorldOrient((int*)wo);
			float conjQ[4] = { -wo[0], -wo[1], -wo[2], wo[3] };
			float res[4];
			QuatMul(eo, conjQ, res);
			if (node18)
				node18->_86B4B0(0x2e);
			SetParamFloat(ParamNode(node18, 0x18), 0x164, res[0]);
			SetParamFloat(ParamNode(node18, 0x18), 0x168, res[1]);
			SetParamFloat(ParamNode(node18, 0x18), 0x16c, res[2]);
			SetParamFloat(ParamNode(node18, 0x18), 0x170, res[3]);
		}
		if (!gate(8))
			return;
	Case8Body:
		{
			seat48H = ParamNode(node14, 0x48);
			const uint32_t seatByte = seat48H ? *(const uint8_t*)((const char*)seat48H + 0x284) : 0;
			if (seatByte != 0)
			{
				sleep16();
				return;
			}
		}
		{
			uint32_t buf[1] = { 2 };
			SendScript_869E60(parent, -14, buf);
		}
		if (!gate(9))
			return;
	Case9Body:
		thread->SetCurrentStackState(10);
		{
			float v35;
			const uint32_t bits35 = 0x3eb33333;
			std::memcpy(&v35, &bits35, sizeof(v35));
			thread->SetSleepTime(v35, false);
		}
		return;
	Case1011Body:
		{
			uint32_t buf[1] = { 2 };
			SendScript_869E60(ParamNode(node14, 0x54), -13, buf);
		}
		if (!gate(12))
			return;
	Lab9584:
		sleep13();
		return;
	Case1314Body:
		if (ParamWord(ParamNode(node14, 0x18), 0x54) == 0)
		{
			sleep16();
			return;
		}
		SendScript_869E60(ParamNode(node14, 0x54), -26, nullptr);
		if (!gate(15))
			return;
		sleep16();
	}

	//  Purpose: Handler native @0x54A720 (thread handler
	//  for method 0x254): state 0 sets state 1 and pushes
	//  Handler_548400 (PushToCallStack next handler, arg
	//  0, node, GlobalScriptsArray[199]); states 1/2
	//  gate 2 (-1 pop, 1 stays; no saved callstack pops).
	static void Handler_54A720(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		if (state == 0)
		{
			thread->SetCurrentStackState(1);
			thread->PushToCallStack(&Handler_548400, 0, thread->CurrentCallStackNode(), (Scriptbaked*)GlobalScriptsArray[199]);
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
		thread->PopFromCallstack();
	}

	//  Purpose: Handler native @0x54A780 (thread handler
	//  for methods 0x1C3/0x218/0x59E/0x658): jump table
	//  @0x54AXxxx, states 0..0xF, 9 stack words. State 0
	//  adjusts 9, marker 0xF parent params[0x6C] = 0x12;
	//  player && params[0x14] set -> slot3 = params[0x14]
	//  word, poll prop 5 on it into slot4, poll 0x1B on
	//  that node set -> poll again + TriggerGlobalScript
	//  0x67 on it, gate 1. Fallthrough: marker 0x29 on
	//  Cache260 params[0x0C] node, its params[0x100] = 1;
	//  marker 0x20, params[0x14] params[0x94] = 0; send
	//  -33 (null buffer) to params[0x14] params[0x4C]
	//  node into slot5, gate 2. Player && slot5 == 1 &&
	//  send buffer word clear -> Cache4C8 list count ->
	//  slot6; count > 0 -> Rand_integer -> slot7; slot7
	//  >= 0 -> send -15 {elem slot7, params[0x20] word}
	//  to Cache254 params[0x3C] node (marker 0x112 on
	//  Cache4C8 node), gate 3; marker 0x20 again,
	//  params[0x14] params[0x94] = elem slot7.
	//  Slots: slot8 = params[0x1C] params[0x20] word ->
	//  Helper_62E180 {word, 4} (Common current), gate 4;
	//  slot8 = params[0x24] word -> same, gate 5.
	//  Helper_62E140 on params[0x20] params[0x90] (gate 6),
	//  [0x94] (gate 7), [0x98] (gate 8) nodes. Player &&
	//  params[0x14] params[0x98] set -> Helper_543B00(1)
	//  bits + TriggerScript 0x41/0x41 on it, gate 9.
	//  IgnoreNode on params[0x20] word node, gate 10;
	//  IgnoreNode on params[0x14] word node, gate 11.
	//  Send -7 {0} to params[0x20] params[0x5C] node,
	//  gate 12. Marker 9 parent params[0x34] = 0, parent
	//  SetUpdateAbsolute(true), marker 0 on params[0x18]
	//  node with its params[0x18] params[0x24] = 0,
	//  gate 13, state 0xE + PushToCallStack(
	//  Handler_5463E0). States 0xE/0xF gate 0xF pop-only.
	//  Pop tail: stack -= 9, pop.
	static void Handler_54A780(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 9; ++i)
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
		Node* cache4c8H = nullptr;
		const Node* savedNodeH = nullptr;
		uint32_t sendBufH = 0;
		int slotWordH = 0;
		Node* node14_98H = nullptr;
		uint32_t pairH[2] = {};
		int countH = 0;
		int randBufH[2] = {};
		uint32_t bufH[2] = {};
		Node* const parent = ParentNode(node);
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		if (state == 0)
		{
			thread->AdjustStackSize(9);
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0x12);
			if (IsPlayerNode(node))
			{
				thread->CurrentLocalSlot(3) = (int)ParamWord(node, 0x14);
				if (ParamWord(node, 0x14) != 0)
				{
					uint32_t pv = 0;
					PollWord_869E80(node14, 5, pv);
					thread->CurrentLocalSlot(4) = (int)pv;
					if (pv != 0)
					{
						Node* const pvNode = (Node*)(uintptr_t)pv;
						uint32_t pv2 = 0;
						PollWord_869E80(pvNode, 0x1b, pv2);
						if (pv2 != 0)
						{
							PollWord_869E80(pvNode, 0x1b, pv2);
							Node* const pv2Node = (Node*)(uintptr_t)pv2;
							if (pv2Node)
								pv2Node->TriggerGlobalScript(0x67, nullptr);
							if (!gate(1))
								return;
							goto Fallthrough;
						}
					}
				}
			}
			goto Fallthrough;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Fallthrough;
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
			goto Case3Tail;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto Case4Tail;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto Case5Tail;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto Case6Tail;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto Case7Tail;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto Case8Tail;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto Case9Tail;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			goto Case10Body;
		}
		if (state == 11)
		{
			if (!gate(11))
				return;
			goto Case11Body;
		}
		if (state == 12)
		{
			if (!gate(12))
				return;
			goto Case12Body;
		}
		if (state == 13)
		{
			if (!gate(13))
				return;
			goto Case13Body;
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
	Fallthrough:
		{
			Node* const c260_0c = ParamNode(ParamNode(CacheScriptNode, 0x260), 0xc);
			if (c260_0c)
				c260_0c->_86B4B0(0x29);
			SetParamWord(c260_0c, 0x100, 1);
		}
		if (node)
			node->_86B4B0(0x20);
		SetParamWord(ParamNode(node14, 0x18), 0x94, 0);
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node14, 0x4c), -33, buf);
			thread->CurrentLocalSlot(5) = (int)buf[0];
		}
		if (!gate(2))
			return;
	Case2Body:
		{
			sendBufH = 0;
			SendScript_869E60(node14, -14, &sendBufH);
			if (IsPlayerNode(node) && thread->CurrentLocalSlot(5) == 1 && sendBufH == 0)
			{
				cache4c8H = ParamNode(CacheScriptNode, 0x4c8);
				if (cache4c8H)
					cache4c8H->_86B4B0(0x112);
				countH = ListCountByType(65, ParamWord(CacheScriptNode, 0x4c8));
				thread->CurrentLocalSlot(6) = countH;
				if (countH > 0)
				{
					randBufH[0] = 0; randBufH[1] = countH;
					if (tBuiltin)
						tBuiltin->Rand_integer(randBufH);
					thread->CurrentLocalSlot(7) = randBufH[0];
					if (randBufH[0] >= 0)
					{
						if (cache4c8H)
							cache4c8H->_86B4B0(0x112);
						bufH[0] = ListElemByType(65, ParamWord(CacheScriptNode, 0x4c8), randBufH[0]); bufH[1] = ParamWord(node, 0x20);
						SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -15, bufH);
						if (!gate(3))
							return;
					Case3Tail:
						if (cache4c8H)
							cache4c8H->_86B4B0(0x112);
						if (node)
							node->_86B4B0(0x20);
						SetParamWord(ParamNode(node14, 0x18), 0x94, ListElemByType(65, ParamWord(CacheScriptNode, 0x4c8), thread->CurrentLocalSlot(7)));
					}
				}
			}
		}
		thread->CurrentLocalSlot(8) = (int)ParamWord(ParamNode(node, 0x1c), 0x20);
		if (thread->CurrentLocalSlot(8) != 0)
		{
			pairH[0] = (uint32_t)thread->CurrentLocalSlot(8); pairH[1] = 4;
			savedNodeH = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(thread, pairH);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNodeH);
			if (!gate(4))
				return;
		Case4Tail:
			(void)0;
		}
		thread->CurrentLocalSlot(8) = (int)ParamWord(ParamNode(node, 0x1c), 0x24);
		if (thread->CurrentLocalSlot(8) != 0)
		{
			pairH[0] = (uint32_t)thread->CurrentLocalSlot(8); pairH[1] = 4;
			savedNodeH = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(thread, pairH);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNodeH);
			if (!gate(5))
				return;
		Case5Tail:
			(void)0;
		}
		if (ParamWord(ParamNode(node20, 0x18), 0x90) != 0)
		{
			slotWordH = (int)ParamWord(ParamNode(node20, 0x18), 0x90);
			savedNodeH = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slotWordH);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNodeH);
			if (!gate(6))
				return;
		Case6Tail:
			(void)0;
		}
		if (ParamWord(ParamNode(node20, 0x18), 0x94) != 0)
		{
			slotWordH = (int)ParamWord(ParamNode(node20, 0x18), 0x94);
			savedNodeH = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slotWordH);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNodeH);
			if (!gate(7))
				return;
		Case7Tail:
			(void)0;
		}
		if (ParamWord(ParamNode(node20, 0x18), 0x98) != 0)
		{
			slotWordH = (int)ParamWord(ParamNode(node20, 0x18), 0x98);
			savedNodeH = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slotWordH);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNodeH);
			if (!gate(8))
				return;
		Case8Tail:
			(void)0;
		}
		if (IsPlayerNode(node) && ParamWord(ParamNode(node14, 0x18), 0x98) != 0)
		{
			node14_98H = ParamNode(ParamNode(node14, 0x18), 0x98);
			if (node14_98H)
			{
				uint32_t& w94 = NodeWordRef(node14_98H, 0x94);
				w94 = (w94 & ~0xf00u) | ((1u << 8) & 0xf00u);
				NodeWordRef(node14_98H, 0x80) = 0;
				*(uint8_t*)((char*)node14_98H + 0x14) |= 8;
				node14_98H->TriggerScript(0x41, 0x41, nullptr);
			}
			if (!gate(9))
				return;
		Case9Tail:
			(void)0;
		}
		{
			uint32_t buf[1] = { ParamWord(node, 0x20) };
			if (node20)
				node20->IgnoreNode((int*)buf);
		}
		if (!gate(10))
			return;
	Case10Body:
		{
			uint32_t buf[1] = { ParamWord(node, 0x14) };
			Node* const slotNode = (Node*)(uintptr_t)ParamWord(node, 0x14);
			if (slotNode)
				slotNode->IgnoreNode((int*)buf);
		}
		if (!gate(11))
			return;
	Case11Body:
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node20, 0x5c), -7, buf);
		}
		if (!gate(12))
			return;
	Case12Body:
		if (parent)
			parent->_86B4B0(9);
		SetParamWord(parent, 0x34, 0);
		if (MotionLayer* const motion = MotionParent(node))
			motion->SetUpdateAbsolute(true);
		if (node18)
			node18->_86B4B0(0);
		SetParamWord(ParamNode(node18, 0x18), 0x24, 0);
		if (!gate(13))
			return;
	Case13Body:
		thread->SetCurrentStackState(0xe);
		thread->PushToCallStack(&Handler_5463E0, 0, node, (Scriptbaked*)GlobalScriptsArray[199]);
	}

	//  Purpose: Handler native @0x54A200 (thread handler
	//  for method 0x5B0): jump table @0x54A6xx, states
	//  0..8, 4 stack words. State 0 adjusts 4, marker 0xF
	//  parent params[0x6C] = 0x19, marker 5 parent
	//  params[0x24] = 3, send -5 (null) to parent, gate 1.
	//  Marker 1 on params[0x18] node: its params[0x28] = 0;
	//  marker 0x27: params[0x138] = 1; marker 0: params
	//  [0x24] = 0, gate 2. Slot0/1 = Cache528 list elems
	//  (index by parent params[0x24], modelled index and
	//  index+1; marker 0x12A on parent before each),
	//  slot2 = 1, dispatch 0x5E {slot1, -1} on parent,
	//  gate 3, send -14 {0} to parent, gate 4, slot3 = 0.
	//  LAB_54A5B5: params[0x18] params[0x138] clear ->
	//  send -36 {0,0} to parent, gate 5. Slot3 > 0.2 ->
	//  dispatch 0x5E {slot0, -1} on parent, slot3 =
	//  -10000, gate 6. State 7 + sleep 0x3D23D70A bits.
	//  States 7/8 gate 8: decay params[0x18]
	//  params[0x108..110] vec by (1 - TimePassed*0.5)
	//  (marker 0x23 on params[0x18] node), slot3 +=
	//  TimePassed, LAB_54A5B5. Pop tail: stack -= 4, pop.
	static void Handler_54A200(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 4; ++i)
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		uint32_t bufH[2] = {};
		Node* const parent = ParentNode(node);
		Node* const node18 = ParamNode(node, 0x18);
		float timerF = 0.0f;
		if (state == 0)
		{
			thread->AdjustStackSize(4);
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0x19);
			if (parent)
				parent->_86B4B0(5);
			SetParamWord(parent, 0x24, 3);
			SendScript_869E60(parent, -5, nullptr);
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
			timerF = 0.0f;
			goto Lab5b5;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto Case5Tail;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto FinalSleep;
		}
		//  states 7/8
		if (!gate(8))
			return;
		{
			Node* const node18_18 = ParamNode(node18, 0x18);
			const float scaleF = 1.0f - Scene::TimePassed * 0.5f;
			const float nx = ParamFloat(node18_18, 0x108) * scaleF;
			const float ny = ParamFloat(node18_18, 0x10c) * scaleF;
			const float nz = ParamFloat(node18_18, 0x110) * scaleF;
			if (node18)
				node18->_86B4B0(0x23);
			SetParamFloat(node18_18, 0x108, nx);
			SetParamFloat(node18_18, 0x10c, ny);
			SetParamFloat(node18_18, 0x110, nz);
			timerF = slotF(3) + Scene::TimePassed;
		}
		goto Lab5b5;
	Case1Body:
		if (node18)
			node18->_86B4B0(1);
		SetParamWord(ParamNode(node18, 0x18), 0x28, 0);
		if (node18)
			node18->_86B4B0(0x27);
		SetParamWord(ParamNode(node18, 0x18), 0x138, 1);
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			if (node18)
				node18->_86B4B0(0);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		SetParamWord(ParamNode(node18, 0x18), 0x24, 0);
		if (!gate(2))
			return;
	Case2Body:
		if (parent)
			parent->_86B4B0(0x12a);
		{
			const int idx = (int)ParamWord(parent, 0x24);
			thread->CurrentLocalSlot(0) = (int)ListElemByType(65, ParamWord(CacheScriptNode, 0x528), idx);
			if (parent)
				parent->_86B4B0(0x12a);
			thread->CurrentLocalSlot(1) = (int)ListElemByType(65, ParamWord(CacheScriptNode, 0x528), idx + 1);
		}
		thread->CurrentLocalSlot(2) = 1;
		{
			uint32_t buf[2] = { (uint32_t)thread->CurrentLocalSlot(1), 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(3))
			return;
	Case3Body:
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(parent, -14, buf);
		}
		if (!gate(4))
			return;
		timerF = 0.0f;
	Lab5b5:
		slotF(3) = timerF;
		if (ParamWord(ParamNode(node18, 0x18), 0x138) == 0)
		{
			bufH[0] = 0; bufH[1] = 0;
			SendScript_869E60(parent, -36, bufH);
			if (!gate(5))
				return;
		Case5Tail:
			(void)0;
		}
		if (slotF(3) > 0.2f)
		{
			uint32_t buf[2] = { (uint32_t)thread->CurrentLocalSlot(0), 0xffffffff };
			slotF(3) = -10000.0f;
			if (parent)
				parent->_86A250(0x5e, buf);
			if (!gate(6))
				return;
		}
	FinalSleep:
		thread->SetCurrentStackState(7);
		{
			float v32;
			const uint32_t bits32 = 0x3d23d70a;
			std::memcpy(&v32, &bits32, sizeof(v32));
			thread->SetSleepTime(v32, false);
		}
	}

	//  Purpose: Handler native @0x556EC0 (thread handler
	//  installed by Handler_557F90): jump table
	//  @0x557Dxx, states 0..0x12, 16 stack words. Slots:
	//  0 send word, 1 list count, 2 rand idx, 3-6 quat,
	//  7-9 dir, 10-12 converted vec, 13-15 blend vec.
	//  State 0 adjusts 16, identity slots 3-6 (puVar1 at
	//  locals+0xC), player+params[0x54] -> send -35 to
	//  the 0x54 node, gate 1. Marker 0xF parent
	//  params[0x6C] = 0x12, send -6 {params[0x20] word, 1}
	//  to Cache254 params[0x54] node, gate 2. Markers
	//  0x2A/0x33/0x29 zero params[0x18] params[0x144]/
	//  [0x1AC]/[0x140]; send -10 {params[0x20] word, 1} to
	//  params[0x14] params[0x4C] node into slot0, gate 3.
	//  Player && slot0 != 0: Cache4D0 list count (marker
	//  0x114) -> slot1; count > 0 -> Rand_integer slot2;
	//  slot2 >= 0 -> send -15 {elem, params[0x14] word}
	//  to Cache254 params[0x3C] node (marker 0x114),
	//  gate 4; marker 0x20 + params[0x14] params[0x94] =
	//  elem; poll prop 4 on params[0x18] node, Trigger
	//  GlobalScript 0x17C {2, 3.0f, 0} on poll node,
	//  gate 5. Slots 3-6 identity; slots 7-9 = converted
	//  {0,0,1} on params[0x20] node, gate 6. Slot8 = 0;
	//  normalize (slot7, 0, slot9); quat from up axis:
	//  dir.z >= 0.999999 -> identity; <= -0.999999 ->
	//  {0, sin(-pi/2), 0, cos(-pi/2)}; else half =
	//  -0.5*acos(dir.z), quat = {0, sin(half)*sign(dir.x),
	//  0, cos(half)} (eps-snapped) -> slots 3-6; markers
	//  0x1B/0x1E write quat to params[0x18] params
	//  [0xB0..BC]/[0xDC..E8]. Poll prop 4 (node18) twice
	//  with 0xF5 polls: vec at poll node +0x298 converted
	//  on params[0x20] node -> slots 10-12, gate 7.
	//  Convert {-7, 7.5, 0} on params[0x20] node; slots
	//  13-15 = conv + slots 10-12 * 0.4, gate 8. Send -31
	//  to params[0x18] node, gate 9; send -33 to it,
	//  gate 10. Parent SetUpdateAbsolute(false); player
	//  -> send -8/-9 to Cache254 params[0x3C] node,
	//  gates 11/12; send -17 {poll4 word, params[0x20]
	//  word} to Cache254 params[0x2C] node (poll prop 4
	//  on params[0x18] node first), gate 13.
	//  Params[0x20] params[0x70] set -> send -30 to it,
	//  gate 14. Marker 0xF parent params[0x6C] = 9, send
	//  -9 to params[0x20] params[0x4C] params[0x0C] node,
	//  gate 15, send -18 to params[0x18] node, gate 16,
	//  marker 1 params[0x18] params[0x28] = 0, marker
	//  0x23 params[0x108..110] = slots 13-15;
	//  params[0x20] params[0x58] set -> TriggerGlobalScript
	//  0x5FF on it, gate 17. Reinstall self (next
	//  Handler_549790), gate 18 -> pop. Pop tail:
	//  stack -= 16, pop.
	static void Handler_556EC0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 0x10; ++i)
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		Node* cache4d0H = nullptr;
		uint32_t bufH2[2] = {};
		int countH = 0;
		int randBufH[2] = {};
		uint32_t tbufH[3] = {};
		uint32_t pvH = 0;
		Node* target58H = nullptr;
		Node* const parent = ParentNode(node);
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		if (state == 0)
		{
			thread->AdjustStackSize(0x10);
			slotF(3) = 0.0f;
			slotF(4) = 0.0f;
			slotF(5) = 0.0f;
			slotF(6) = 1.0f;
			if (IsPlayerNode(node) && ParamWord(ParamNode(node14, 0x18), 0x54) != 0)
			{
				SendScript_869E60(ParamNode(node14, 0x54), -35, nullptr);
				if (!gate(1))
					return;
				goto Case1Body;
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
			goto Case5Tail;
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
			if (!gate(11))
				return;
			goto Case11Body;
		}
		if (state == 12)
		{
			if (!gate(12))
				return;
			goto Case12Body;
		}
		if (state == 13)
		{
			if (!gate(13))
				return;
			goto Case13Body;
		}
		if (state == 14)
		{
			if (!gate(14))
				return;
			goto Case14Body;
		}
		if (state == 15)
		{
			if (!gate(15))
				return;
			goto Case15Body;
		}
		if (state == 16)
		{
			if (!gate(16))
				return;
			goto Case16Body;
		}
		if (state == 17)
		{
			if (!gate(17))
				return;
			goto Case17Tail;
		}
		//  state 18
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x12);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Case1Body:
		if (parent)
			parent->_86B4B0(0xf);
		SetParamWord(parent, 0x6c, 0x12);
		{
			uint32_t buf[2] = { ParamWord(node, 0x20), 1 };
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x54), -6, buf);
		}
		if (!gate(2))
			return;
	Case2Body:
		if (node18)
			node18->_86B4B0(0x2a);
		SetParamFloat(ParamNode(node18, 0x18), 0x144, 0.0f);
		if (node18)
			node18->_86B4B0(0x33);
		SetParamFloat(ParamNode(node18, 0x18), 0x1ac, 0.0f);
		if (node18)
			node18->_86B4B0(0x29);
		SetParamFloat(ParamNode(node18, 0x18), 0x140, 0.0f);
		{
			uint32_t buf[2] = { ParamWord(node, 0x20), 1 };
			SendScript_869E60(ParamNode(node14, 0x4c), -10, buf);
			thread->CurrentLocalSlot(0) = (int)buf[0];
		}
		if (!gate(3))
			return;
	Case3Body:
		if (IsPlayerNode(node) && thread->CurrentLocalSlot(0) != 0)
		{
			cache4d0H = ParamNode(CacheScriptNode, 0x4d0);
			if (cache4d0H)
				cache4d0H->_86B4B0(0x114);
			countH = ListCountByType(65, ParamWord(CacheScriptNode, 0x4d0));
			slotF(1) = (float)countH;
			if (countH > 0)
			{
				randBufH[0] = 0; randBufH[1] = countH;
				if (tBuiltin)
					tBuiltin->Rand_integer(randBufH);
				thread->CurrentLocalSlot(2) = randBufH[0];
				if (randBufH[0] >= 0)
				{
					if (cache4d0H)
						cache4d0H->_86B4B0(0x114);
					bufH2[0] = ListElemByType(65, ParamWord(CacheScriptNode, 0x4d0), randBufH[0]); bufH2[1] = ParamWord(node, 0x14);
					SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -15, bufH2);
					if (!gate(4))
						return;
				Case4Body:
					if (cache4d0H)
						cache4d0H->_86B4B0(0x114);
					if (node14)
						node14->_86B4B0(0x20);
					SetParamWord(ParamNode(node14, 0x18), 0x94, ListElemByType(65, ParamWord(CacheScriptNode, 0x4d0), thread->CurrentLocalSlot(2)));
					{
						pvH = 0;
						PollWord_869E80(node18, 4, pvH);
						tbufH[0] = 2; tbufH[1] = 0x40400000; tbufH[2] = 0;
						Node* const pvNode = (Node*)(uintptr_t)pvH;
						if (pvNode)
							pvNode->TriggerGlobalScript(0x17c, tbufH);
					}
					if (!gate(5))
						return;
				Case5Tail:
					(void)0;
				}
			}
		}
		slotF(3) = 0.0f;
		slotF(4) = 0.0f;
		slotF(5) = 0.0f;
		slotF(6) = 1.0f;
		{
			float buf[4] = { 0.0f, 0.0f, 1.0f, 0.0f };
			if (node20)
				node20->ConvertDirectionToWorldSpaceV4((int*)buf);
			slotF(7) = buf[0];
			slotF(8) = buf[1];
			slotF(9) = buf[2];
		}
		if (!gate(6))
			return;
	Case6Body:
		slotF(8) = 0.0f;
		{
			float dx = slotF(7);
			float dz = slotF(9);
			const float len2 = dz * dz + dx * dx;
			if (len2 == 0.0f)
			{
				dx = 0.0f;
				dz = 0.0f;
			}
			else
			{
				const float inv = 1.0f / sqrtf(len2);
				dx *= inv;
				dz *= inv;
			}
			const float len3 = sqrtf(dz * dz + dx * dx);
			float qx = 0.0f, qy = 0.0f, qz = 0.0f, qw = 1.0f;
			if (dz >= 0.999999f)
			{
				qx = 0.0f; qy = 0.0f; qz = 0.0f; qw = 1.0f;
			}
			else if (dz <= -0.999999f)
			{
				const float c = Helper_4659A0(-1.5707963705062866f);
				const float s = Helper_465AA0(-1.5707963705062866f);
				qx = 0.0f; qy = s; qz = 0.0f; qw = c;
			}
			else
			{
				const float inv2 = 1.0f / sqrtf(dx * dx);
				const float ax = dx * inv2;
				const float half = acosf(dz / len3) * -0.5f;
				const float c = Helper_4659A0(half);
				const float s = Helper_465AA0(half);
				qx = (fabsf(s) >= 1.1920929e-07f) ? s * 0.0f : 0.0f;
				qy = s * ax;
				qz = (fabsf(s) >= 1.1920929e-07f) ? s * 0.0f : 0.0f;
				qw = (fabsf(c) >= 1.1920929e-07f) ? c : 0.0f;
				(void)len3;
			}
			slotF(3) = qx;
			slotF(4) = qy;
			slotF(5) = qz;
			slotF(6) = qw;
		}
		if (node18)
			node18->_86B4B0(0x1b);
		SetParamFloat(ParamNode(node18, 0x18), 0xb0, slotF(3));
		SetParamFloat(ParamNode(node18, 0x18), 0xb4, slotF(4));
		SetParamFloat(ParamNode(node18, 0x18), 0xb8, slotF(5));
		SetParamFloat(ParamNode(node18, 0x18), 0xbc, slotF(6));
		if (node18)
			node18->_86B4B0(0x1e);
		SetParamFloat(ParamNode(node18, 0x18), 0xdc, slotF(3));
		SetParamFloat(ParamNode(node18, 0x18), 0xe0, slotF(4));
		SetParamFloat(ParamNode(node18, 0x18), 0xe4, slotF(5));
		SetParamFloat(ParamNode(node18, 0x18), 0xe8, slotF(6));
		{
			pvH = 0;
			PollWord_869E80(node18, 4, pvH);
			uint32_t tmpw = 0;
			PollFloat_86A6A0(node18, 0xf5, *(float*)&tmpw);
			PollWord_869E80(node18, 4, pvH);
			PollFloat_86A6A0(node18, 0xf5, *(float*)&tmpw);
			Node* const pvNode = (Node*)(uintptr_t)pvH;
			Vector4f rawVec;
			if (pvNode)
			{
				rawVec.x = *(const float*)((const char*)pvNode + 0x298);
				rawVec.y = *(const float*)((const char*)pvNode + 0x29c);
				rawVec.z = *(const float*)((const char*)pvNode + 0x2a0);
				rawVec.a = *(const float*)((const char*)pvNode + 0x2a4);
			}
			float conv[4] = { rawVec.x, rawVec.y, rawVec.z, rawVec.a };
			if (node20)
				node20->ConvertDirectionToWorldSpaceV4((int*)conv);
			slotF(10) = conv[0];
			slotF(11) = conv[1];
			slotF(12) = conv[2];
		}
		if (!gate(7))
			return;
	Case7Body:
		{
			float conv[4] = { -7.0f, 7.5f, 0.0f, 0.0f };
			if (node20)
				node20->ConvertDirectionToWorldSpaceV4((int*)conv);
			slotF(13) = conv[0] + slotF(10) * 0.4f;
			slotF(14) = conv[1] + slotF(11) * 0.4f;
			slotF(15) = conv[2] + slotF(12) * 0.4f;
		}
		if (!gate(8))
			return;
	Case8Body:
		SendScript_869E60(node18, -31, nullptr);
		if (!gate(9))
			return;
	Case9Body:
		SendScript_869E60(node18, -33, nullptr);
		if (!gate(10))
			return;
	Case10Body:
		if (MotionLayer* const motion = MotionParent(node))
			motion->SetUpdateAbsolute(false);
		if (IsPlayerNode(node))
		{
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -8, nullptr);
			if (!gate(11))
				return;
		Case11Body:
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -9, nullptr);
			if (!gate(12))
				return;
		Case12Body:
			{
				pvH = 0;
				PollWord_869E80(node18, 4, pvH);
				uint32_t buf[2] = { pvH, ParamWord(node, 0x20) };
				SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c), -17, buf);
			}
			if (!gate(13))
				return;
		Case13Body:
			(void)0;
		}
		if (ParamWord(ParamNode(node20, 0x18), 0x70) != 0)
		{
			SendScript_869E60(ParamNode(node20, 0x70), -30, nullptr);
			if (!gate(14))
				return;
		Case14Body:
			(void)0;
		}
		if (parent)
			parent->_86B4B0(0xf);
		SetParamWord(parent, 0x6c, 9);
		SendScript_869E60(ParamNode(ParamNode(node20, 0x4c), 0xc), -9, nullptr);
		if (!gate(15))
			return;
	Case15Body:
		SendScript_869E60(node18, -18, nullptr);
		if (!gate(16))
			return;
	Case16Body:
		if (node18)
			node18->_86B4B0(1);
		SetParamWord(ParamNode(node18, 0x18), 0x28, 0);
		if (node18)
			node18->_86B4B0(0x23);
		SetParamFloat(ParamNode(node18, 0x18), 0x108, slotF(13));
		SetParamFloat(ParamNode(node18, 0x18), 0x10c, slotF(14));
		SetParamFloat(ParamNode(node18, 0x18), 0x110, slotF(15));
		if (ParamWord(ParamNode(node20, 0x18), 0x58) != 0)
		{
			target58H = ParamNode(ParamNode(node20, 0x18), 0x58);
			if (target58H)
				target58H->TriggerGlobalScript(0x5ff, nullptr);
			if (!gate(17))
				return;
		Case17Tail:
			(void)0;
		}
		thread->StoreMethodInformation(&Handler_556EC0, -1, &Handler_549790, node, (Scriptbaked*)GlobalScriptsArray[199]);
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x12);
			if (result == 1)
				return;
		}
		popTail();
	}

	//  Purpose: method 0x177 state @0x54A0F0: params[0x20]
	//  params[0x88] set && Cache254 params[0x28] params
	//  [0x28] clear -> marker 1 on the 0x88 node, its
	//  params[+8] = 0; RemoveIgnoreNode on params[0x20]
	//  word node (bail); RemoveIgnoreNode on params[0x14]
	//  word node (bail); Helper_543D90 (bail); player ->
	//  send -5 to params[0x20] params[0x58] node (bail);
	//  slot0 = 1; Decrease.
	static void State_54A0F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(ParamNode(node, 0x20), 0x88) != 0)
		{
			Node* const cache254_28 = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x28);
			if (ParamWord(cache254_28, 0x28) == 0)
			{
				Node* const target88 = ParamNode(ParamNode(node, 0x20), 0x88);
				if (target88)
					target88->_86B4B0(1);
				SetParamWord(target88, 0x8, 0);
			}
		}
		{
			uint32_t buf[1] = { ParamWord(node, 0x20) };
			Node* const n20 = (Node*)(uintptr_t)buf[0];
			if (n20)
				n20->RemoveIgnoreNode((int*)buf);
		}
		if (!thread->HasSavedCallStack())
		{
			uint32_t buf[1] = { ParamWord(node, 0x14) };
			Node* const n14 = (Node*)(uintptr_t)buf[0];
			if (n14)
				n14->RemoveIgnoreNode((int*)buf);
			if (!thread->HasSavedCallStack())
			{
				Helper_543D90(thread, 0);
				if (!thread->HasSavedCallStack())
				{
					if (IsPlayerNode(node))
					{
						SendScript_869E60(ParamNode(ParamNode(node, 0x20), 0x58), -5, nullptr);
						if (!thread->HasSavedCallStack())
							thread->CurrentLocalSlot(0) = 1;
					}
					else
					{
						thread->CurrentLocalSlot(0) = 1;
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x59E state @0x54AEB0: player &&
	//  params[0x14] set && params[0x14] params[0x54] set
	//  -> send -35 to the 0x54 node (bail); marker 0x2C on
	//  params[0x18] node, its params[0x18] params[0x154]
	//  = 1; params[0x20] params[0x88] set && Cache254
	//  params[0x28] params[0x28] clear -> marker 1 +
	//  params[+8] = 0 on the 0x88 node; params[0x14] set
	//  -> RemoveIgnoreNode on params[0x20]/[0x14] word
	//  nodes (bails); Helper_543D90; no saved callstack
	//  -> install Handler_54A780 with no next handler
	//  (StoreMethodInformation(self,-1,null,node,null));
	//  Decrease.
	static void State_54AEB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (IsPlayerNode(node) && ParamWord(node, 0x14) != 0 && ParamWord(ParamNode(node, 0x14), 0x54) != 0)
		{
			SendScript_869E60(ParamNode(node, 0x14), -35, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		Node* const node18 = ParamNode(node, 0x18);
		if (node18)
			node18->_86B4B0(0x2c);
		SetParamWord(ParamNode(node18, 0x18), 0x154, 1);
		if (ParamWord(ParamNode(node, 0x20), 0x88) != 0)
		{
			Node* const cache254_28 = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x28);
			if (ParamWord(cache254_28, 0x28) == 0)
			{
				Node* const target88 = ParamNode(ParamNode(node, 0x20), 0x88);
				if (target88)
					target88->_86B4B0(1);
				SetParamWord(target88, 0x8, 0);
			}
		}
		if (ParamWord(node, 0x14) != 0)
		{
			uint32_t buf1[1] = { ParamWord(node, 0x20) };
			Node* const n20 = (Node*)(uintptr_t)buf1[0];
			if (n20)
				n20->RemoveIgnoreNode((int*)buf1);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			uint32_t buf2[1] = { ParamWord(node, 0x14) };
			Node* const n14 = (Node*)(uintptr_t)buf2[0];
			if (n14)
				n14->RemoveIgnoreNode((int*)buf2);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		Helper_543D90(thread, 0);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_54A780, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x313 state @0x549690: word at
	//  params[0x18] params[0x18] params[0x144] set ->
	//  params[0x14] params[0x48] params[0x1D8] set ->
	//  Helper_62E140 on it (Common current, bail); slot0
	//  set -> install Handler_548CC0 (next
	//  Handler_548400, GSA[199]) + Decrease; else
	//  TriggerGlobalScript 0x65B on node; Decrease.
	static void State_549690(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const chain = ParamNode(ParamNode(node, 0x18), 0x18);
		if (ParamWord(chain, 0x144) != 0)
		{
			Node* const node14_48_1d8 = ParamNode(ParamNode(ParamNode(node, 0x14), 0x48), 0x1d8);
			if (ParamWord(node, 0x14) != 0 && node14_48_1d8)
			{
				int slotWord = (int)(uintptr_t)node14_48_1d8;
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slotWord);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			if (thread->CurrentLocalSlot(0) != 0)
			{
				thread->StoreMethodInformation(&Handler_548CC0, -1, &Handler_548400, node, (Scriptbaked*)GlobalScriptsArray[199]);
				thread->DecreaseStateMessageCount();
				return;
			}
			if (node)
				node->TriggerGlobalScript(0x65b, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x621 state @0x54CFB0: parent
	//  AnimLayer SetIsFrozen(false) (@0x5010E0); send -2
	//  to parent (bail); send -2 again (bail); Trigger
	//  GlobalScript 0x27B on params[0x20] params[0x58]
	//  node (bail); send -22 to parent (bail); send -9
	//  to params[0x18] node (bail); install
	//  Handler_54C5D0 (next Handler_54A720) via
	//  StoreMethodInformation(self,-1,next,node,
	//  GlobalScriptsArray[199]); Decrease.
	static void State_54CFB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (AnimLayer* const anim = AnimParent(node))
			anim->SetIsFrozen(false);
		SendScript_869E60(parent, -2, nullptr);
		if (!thread->HasSavedCallStack())
		{
			SendScript_869E60(parent, -2, nullptr);
			if (!thread->HasSavedCallStack())
			{
				if (Node* const target58 = ParamNode(ParamNode(node, 0x20), 0x58))
					target58->TriggerGlobalScript(0x27b, nullptr);
				if (!thread->HasSavedCallStack())
				{
					SendScript_869E60(parent, -22, nullptr);
					if (!thread->HasSavedCallStack())
					{
						SendScript_869E60(ParamNode(node, 0x18), -9, nullptr);
						if (!thread->HasSavedCallStack())
							thread->StoreMethodInformation(&Handler_54C5D0, -1, &Handler_54A720, node, (Scriptbaked*)GlobalScriptsArray[199]);
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x13C state @0x5446F0: params[0x14]
	//  set && tagged-for-unload check (@0x88D490 on node)
	//  true -> RemoveIgnoreNode on params[0x20]/[0x14]
	//  word nodes (bails); marker 0xD, params[0x38] = 0;
	//  slot0 = params[0x1C] params[0x20] word, flag bit2
	//  set -> SetFlags(flags-4); slot0 = params[0x24]
	//  word, same; Helper_62E110 + CallPropertySetter
	//  (0x28, 1.0f) on params[0x20] params[0x90]/[0x94]/
	//  [0x98] nodes (Common current, bails between);
	//  params[0x14] params[0x98] set -> Helper_543B00(0)
	//  bits on it; Helper_543D90; no bail -> marker 4,
	//  params[0x14] = 0; Decrease.
	static void State_5446F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x14) != 0)
		{
			if (node && node->GetIsTaggedForUnload())
			{
				uint32_t buf[1] = { ParamWord(node, 0x20) };
				Node* const n20 = (Node*)(uintptr_t)buf[0];
				if (n20)
					n20->RemoveIgnoreNode((int*)buf);
				if (!thread->HasSavedCallStack())
				{
					uint32_t buf2[1] = { ParamWord(node, 0x14) };
					Node* const n14 = (Node*)(uintptr_t)buf2[0];
					if (n14)
						n14->RemoveIgnoreNode((int*)buf2);
					if (!thread->HasSavedCallStack())
					{
						if (node)
							node->_86B4B0(0xd);
						SetParamWord(node, 0x38, 0);
						Node* const holder1c = ParamNode(node, 0x1c);
						const int offs[2] = { 0x20, 0x24 };
						for (const int off : offs)
						{
							thread->CurrentLocalSlot(0) = (int)ParamWord(holder1c, off);
							Node* const target = ParamNode(holder1c, off);
							if (target)
							{
								const uint32_t flags = target->m_Flags.m_Flags & 0xfff;
								if (((flags >> 2) & 1) != 0)
									target->SetFlags((int)flags - 4);
							}
						}
						const int offs90[3] = { 0x90, 0x94, 0x98 };
						for (const int off : offs90)
						{
							Node* const target = ParamNode(ParamNode(node, 0x20), off);
							if (target)
							{
								int slotWord = (int)(uintptr_t)target;
								const Node* const savedNode = ScriptThread::CurrentScriptNode;
								ScriptThread::CurrentScriptNode = CommonScriptNode;
								Helper_62E110(thread, &slotWord);
								ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
								if (thread->HasSavedCallStack())
								{
									thread->DecreaseStateMessageCount();
									return;
								}
								float oneF = 1.0f;
								target->CallPropertySetter(0x28, &oneF);
							}
						}
						if (ParamWord(node, 0x14) != 0 && ParamWord(ParamNode(node, 0x14), 0x98) != 0)
						{
							Node* const node14_98 = ParamNode(ParamNode(node, 0x14), 0x98);
							if (node14_98)
							{
								uint32_t& w94 = NodeWordRef(node14_98, 0x94);
								w94 = (w94 & ~0xf00u);
								NodeWordRef(node14_98, 0x80) = 0;
								*(uint8_t*)((char*)node14_98 + 0x14) |= 8;
							}
						}
						Helper_543D90(thread, 0);
						if (!thread->HasSavedCallStack())
						{
							if (node)
								node->_86B4B0(4);
							SetParamWord(node, 0x14, 0);
						}
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x313 state @0x548150: params[0x18]
	//  params[0x18] params[0x144] clear -> send -36 {0,0}
	//  to node14? (buffer local_3c = {0,0}, ecx modelled
	//  params[0x14] node), Decrease. Else slots from
	//  params[0x158..160] converted to world on node
	//  (ConvertToWorldSpace @0x88C900 on node14 node),
	//  parent SetWorldEndPos(converted) (bail); parent
	//  SetUpdateAbsolute(false); params[0x20]
	//  params[0x24] set -> poll 0x282 on it into slot0;
	//  player && params[0x14] params[0x54] set -> send
	//  -35 to the 0x54 node (bail); slot0 = 0; poll 0x2AF
	//  mode on params[0x14] params[0x20] node in
	//  {0x19,0xC,0x15,0x16,0x1E,0x1B} -> slot0 = 1;
	//  Helper_543D90; no bail -> send -36 {0, slot0==1 &&
	//  params[0x40]?? modelled params[0x20] player check
	//  ? 9 : 0} buffer {0, word} to node (modelled
	//  params[0x14] node); Decrease.
	static void State_548150(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		Node* const chain = ParamNode(node18, 0x18);
		if (ParamWord(chain, 0x144) == 0)
		{
			uint32_t buf[2] = { 0, 0 };
			SendScript_869E60(node14, -36, buf);
			thread->DecreaseStateMessageCount();
			return;
		}
		Vector4f inVec(ParamFloat(chain, 0x158), ParamFloat(chain, 0x15c), ParamFloat(chain, 0x160), 0.0f);
		Vector4f outVec;
		if (node14)
			node14->ConvertToWorldSpace(outVec, inVec);
		if (MotionLayer* const motion = MotionParent(node))
			motion->SetWorldEndPos(outVec);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (MotionLayer* const motion = MotionParent(node))
			motion->SetUpdateAbsolute(false);
		if (ParamWord(ParamNode(node20, 0x18), 0x24) != 0)
		{
			uint32_t pv = 0;
			PollWord_86A6A0(ParamNode(node20, 0x24), 0x282, pv);
			thread->CurrentLocalSlot(0) = (int)pv;
		}
		if (IsPlayerNode(node) && ParamWord(ParamNode(node14, 0x18), 0x54) != 0)
		{
			SendScript_869E60(ParamNode(node14, 0x54), -35, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		thread->CurrentLocalSlot(0) = 0;
		if (ParamWord(ParamNode(node14, 0x18), 0x20) != 0)
		{
			uint32_t modeW = 0;
			PollWord_86A6A0(ParamNode(node14, 0x20), 0x2af, modeW);
			if (modeW == 0x19 || modeW == 0x1a || modeW == 0xc || modeW == 0x15 || modeW == 0x16 || modeW == 0x1e || modeW == 0x1b)
				thread->CurrentLocalSlot(0) = 1;
			//  Native poll sequence checks modes
			//  {0x19,0xC,0x15,0x16,0x1E,0x1B} (0x1A via the
			//  second branch test in the pseudocode chain);
			//  modelled as the union above.
		}
		Helper_543D90(thread, 0);
		if (!thread->HasSavedCallStack())
		{
			const bool playerChain = (ParamWord(node, 0x40) == ParamWord(CommonScriptNode, 0x84));
			uint32_t buf[2] = { 0, (playerChain && thread->CurrentLocalSlot(0) == 1) ? 9u : 0u };
			SendScript_869E60(node14, -36, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x59E state @0x546170: marker 0x2C
	//  on params[0x18] node, its params[0x18] params
	//  [0x154] = 1; params[0x20] params[0x88] set &&
	//  Cache254 params[0x28] params[0x28] clear ->
	//  marker 1 + params[+8] = 0 on the 0x88 node.
	//  Params[0x14] set && (grade float at params[0x14]
	//  params[0x4C] node +0xB4 < its params[0xB0] float
	//  || player) -> RemoveIgnoreNode on params[0x20]/
	//  [0x14] word nodes (bails); Helper_543D90; no bail
	//  -> Helper_62E110 + CallPropertySetter(0x28, 1.0f)
	//  on params[0x20] params[0x90]/[0x94]/[0x98] nodes
	//  (Common current, bails); install Handler_544A40
	//  with no next handler (StoreMethodInformation(self,
	//  -1, null, node, null)); Decrease.
	static void State_546170(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node18 = ParamNode(node, 0x18);
		if (node18)
			node18->_86B4B0(0x2c);
		SetParamWord(ParamNode(node18, 0x18), 0x154, 1);
		if (ParamWord(ParamNode(node, 0x20), 0x88) != 0)
		{
			Node* const cache254_28 = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x28);
			if (ParamWord(cache254_28, 0x28) == 0)
			{
				Node* const target88 = ParamNode(ParamNode(node, 0x20), 0x88);
				if (target88)
					target88->_86B4B0(1);
				SetParamWord(target88, 0x8, 0);
			}
		}
		Node* const gradeNode = ParamNode(ParamNode(node, 0x14), 0x4c);
		const float gradeVal = gradeNode ? *(const float*)((const char*)gradeNode + 0xb4) : 0.0f;
		const float gradeMax = ParamFloat(gradeNode, 0xb0);
		if (ParamWord(node, 0x14) != 0 && (gradeVal < gradeMax || IsPlayerNode(node)))
		{
			uint32_t buf1[1] = { ParamWord(node, 0x20) };
			Node* const n20 = (Node*)(uintptr_t)buf1[0];
			if (n20)
				n20->RemoveIgnoreNode((int*)buf1);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			uint32_t buf2[1] = { ParamWord(node, 0x14) };
			Node* const n14 = (Node*)(uintptr_t)buf2[0];
			if (n14)
				n14->RemoveIgnoreNode((int*)buf2);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		Helper_543D90(thread, 0);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const int offs90[3] = { 0x90, 0x94, 0x98 };
		for (const int off : offs90)
		{
			Node* const target = ParamNode(ParamNode(node, 0x20), off);
			if (target)
			{
				int slotWord = (int)(uintptr_t)target;
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, &slotWord);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				float oneF = 1.0f;
				target->CallPropertySetter(0x28, &oneF);
			}
		}
		thread->StoreMethodInformation(&Handler_544A40, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}


	//  Purpose: method 0x1C3 state @0x54B040 (thread,
	//  vec3* args): send -6 {params[0x20] word} to Cache254
	//  params[0x54] node (bail); player -> marker 0x4C on
	//  Cache254 params[0x2C] node, its params[0x150] =
	//  Common params[0x84] word; markers 0x2A/0x33/0x29
	//  zero params[0x18] params[0x144]/[0x1AC]/[0x140];
	//  slots 0-2 = args vec3; parent SetUpdateAbsolute
	//  (false); player -> poll prop 4 on Cache254 node,
	//  send -17 {poll word, params[0x20] word} to Cache254
	//  params[0x2C] node (bail); marker 0x23 stores
	//  {slot0*0.8, slot1*0.8+2, slot2*0.8} into
	//  params[0x18] params[0x108..110]; params[0x14] set
	//  -> marker 0x73 params[0x318] = params[0x14] word,
	//  dispatch 0x3A {params[0x14] word} on params[0x14]
	//  node (bail), dispatch 0x44 (null) on it (bail);
	//  send -24 to params[0x18] node (bail); send -9 to
	//  params[0x20] params[0x4C] node (bail);
	//  params[0x58] set -> TriggerGlobalScript 0x5FF on
	//  it (bail); marker 0xE on params[0x14] params[0x4C]
	//  node, its params[0x58] = 0; AddScriptProperty(4, 0)
	//  on params[0x20] params[0x58] node; marker 0x76
	//  params[0x18] params[0x32C] = 1; install
	//  Handler_54A780 (next Handler_549790, GSA[199]);
	//  Decrease.
	static void State_54B040(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		const float* vec = args ? (const float*)args : nullptr;
		{
			uint32_t buf[1] = { ParamWord(node, 0x20) };
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x54), -6, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (IsPlayerNode(node))
		{
			Node* const cache254_2c = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c);
			if (cache254_2c)
				cache254_2c->_86B4B0(0x4c);
			SetParamWord(cache254_2c, 0x150, ParamWord(CommonScriptNode, 0x84));
		}
		if (node18)
			node18->_86B4B0(0x2a);
		SetParamFloat(ParamNode(node18, 0x18), 0x144, 0.0f);
		if (node18)
			node18->_86B4B0(0x33);
		SetParamFloat(ParamNode(node18, 0x18), 0x1ac, 0.0f);
		if (node18)
			node18->_86B4B0(0x29);
		SetParamFloat(ParamNode(node18, 0x18), 0x140, 0.0f);
		if (vec)
		{
			thread->CurrentLocalSlot(0) = (int)vec[0];
			thread->CurrentLocalSlot(1) = (int)vec[1];
			thread->CurrentLocalSlot(2) = (int)vec[2];
		}
		if (MotionLayer* const motion = MotionParent(node))
			motion->SetUpdateAbsolute(false);
		if (IsPlayerNode(node))
		{
			uint32_t pv = 0;
			PollWord_869E80(ParamNode(CacheScriptNode, 0x254), 4, pv);
			uint32_t buf[2] = { pv, ParamWord(node, 0x20) };
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2c), -17, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		if (node18)
			node18->_86B4B0(0x23);
		SetParamFloat(ParamNode(node18, 0x18), 0x108, slotF(0) * 0.8f + 0.0f);
		SetParamFloat(ParamNode(node18, 0x18), 0x10c, slotF(1) * 0.8f + 2.0f);
		SetParamFloat(ParamNode(node18, 0x18), 0x110, slotF(2) * 0.8f + 0.0f);
		if (ParamWord(node, 0x14) != 0)
		{
			if (node18)
				node18->_86B4B0(0x73);
			SetParamWord(ParamNode(node18, 0x18), 0x318, ParamWord(node, 0x14));
			{
				uint32_t buf[1] = { ParamWord(node, 0x14) };
				if (node14)
					node14->_86A250(0x3a, buf);
			}
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (node14)
				node14->_86A250(0x44, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		SendScript_869E60(node18, -24, nullptr);
		if (!thread->HasSavedCallStack())
		{
			SendScript_869E60(ParamNode(node20, 0x4c), -9, nullptr);
			if (!thread->HasSavedCallStack())
			{
				if (ParamWord(ParamNode(node20, 0x18), 0x58) != 0)
				{
					Node* const target58 = ParamNode(ParamNode(node20, 0x18), 0x58);
					if (target58)
						target58->TriggerGlobalScript(0x5ff, nullptr);
					if (thread->HasSavedCallStack())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
				{
					Node* const node14_4c = ParamNode(node14, 0x4c);
					if (node14_4c)
						node14_4c->_86B4B0(0xe);
					SetParamFloat(node14_4c, 0x58, 0.0f);
				}
				{
					uint32_t zero = 0;
					Node* const target58 = ParamNode(node20, 0x58);
					if (target58)
						target58->AddScriptProperty(4, &zero);
				}
				if (node18)
					node18->_86B4B0(0x76);
				SetParamWord(ParamNode(node18, 0x18), 0x32c, 1);
				thread->StoreMethodInformation(&Handler_54A780, -1, &Handler_549790, node, (Scriptbaked*)GlobalScriptsArray[199]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x313 state @0x557ED0: marker 0x2C
	//  on params[0x18] node, its params[0x18] params
	//  [0x154] = 1; params[0x10] == 1 ->
	//  TriggerGlobalScript 0x658 on node; else install
	//  Handler_5463E0 (next Handler_54C5D0) via
	//  StoreMethodInformation(self,-1,next,node,
	//  GlobalScriptsArray[199]); Decrease.
	static void State_557ED0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node18 = ParamNode(node, 0x18);
		if (node18)
			node18->_86B4B0(0x2c);
		SetParamWord(ParamNode(node18, 0x18), 0x154, 1);
		if (ParamWord(node, 0x10) == 1)
		{
			if (node)
				node->TriggerGlobalScript(0x658, nullptr);
		}
		else
		{
			thread->StoreMethodInformation(&Handler_5463E0, -1, &Handler_54C5D0, node, (Scriptbaked*)GlobalScriptsArray[199]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x59D state @0x54B700: marker 0x2C
	//  on params[0x18] node, its params[0x18] params
	//  [0x154] = 1; params[0x08] mode 0x12 -> install
	//  Handler_544670 (next Handler_54A780, a2=0);
	//  mode 0x2E -> install Handler_544670 (next
	//  Handler_544A40, a2=0); both via
	//  StoreMethodInformation(self,0,next,node,
	//  GlobalScriptsArray[199]) (@0x48CE10); Decrease.
	static void State_54B700(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node18 = ParamNode(node, 0x18);
		if (node18)
			node18->_86B4B0(0x2c);
		SetParamWord(ParamNode(node18, 0x18), 0x154, 1);
		const uint32_t mode = ParamWord(node, 0x8);
		if (mode == 0x12)
			thread->StoreMethodInformation(&Handler_544670, 0, &Handler_54A780, node, (Scriptbaked*)GlobalScriptsArray[199]);
		else if (mode == 0x2e)
			thread->StoreMethodInformation(&Handler_544670, 0, &Handler_544A40, node, (Scriptbaked*)GlobalScriptsArray[199]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x622 state @0x549750: slot0 = 1,
	//  Decrease.
	static void State_549750(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x65C state @0x5480C0: marker 0xC,
	//  dispatch 0x5E {elem7 of params[0x34] list65, -1}
	//  on parent (bail via saved check after); dispatch
	//  0x4B {1.0f} on parent; Decrease.
	static void State_5480C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (node)
			node->_86B4B0(0xc);
		{
			uint32_t buf[2] = { ListElemByType(65, ParamWord(node, 0x34), 7), 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!thread->HasSavedCallStack())
		{
			float oneF = 1.0f;
			if (parent)
				parent->_86A250(0x4b, &oneF);
		}
		thread->DecreaseStateMessageCount();
	}
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_Inside_vehicle_Move_ctrl", "Node", false, true);
		
		inst->AddMember(0x151e, (char*)"4", 0);
		inst->AddMember(0x151f, (char*)"-1", 0);
		inst->AddMember(0x1520, (char*)"false", 0);
		inst->AddMember(0x2b5, (char*)"0", 0);
		inst->AddMember(0x610, nullptr, 0);
		inst->AddMember(0x1532, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0x1662, (char*)"false", 0);
		inst->AddMember(0x1663, (char*)"false", 0);
		inst->AddMember(0x1664, nullptr, 0);
		inst->AddMember(0x1665, nullptr, 0);
		inst->AddMember(0x1666, nullptr, 0);
		inst->AddMember(0x1667, nullptr, 0);
		inst->AddMember(0x61f, (char*)"false", 0);
		
		//  Native ctor 0x558dc0: field_60 0x544670, 33 methods, 119 locals (claim verified).
		inst->SetField60(&Handler_544670);
		inst->AddMethod(0x11e, &Handler_544670, &State_544980);
		inst->AddMethod(0x13c, &Handler_544670, &State_5446F0);
		inst->AddMethod(0x177, &Handler_549790, &State_54A0F0);
		inst->AddMethod(0x194, &Handler_544A40, &State_557E50);
		inst->AddMethod(0x194, &Handler_5463E0, &State_548060);
		inst->AddMethod(0x194, &Handler_54C5D0, &State_557F40);
		inst->AddMethod(0x1c3, &Handler_54A780, &State_54B040);
		inst->AddMethod(0x218, &Handler_54A780, &State_54AFD0);
		inst->AddMethod(0x254, &Handler_5463E0, &State_557E80);
		inst->AddMethod(0x254, &Handler_54A720, &State_557E00);
		inst->AddMethod(0x313, &Handler_5463E0, &State_557ED0);
		inst->AddMethod(0x313, &Handler_54B770, &State_548090);
		inst->AddMethod(0x313, &Handler_54D080, &State_548150);
		inst->AddMethod(0x313, &Handler_548400, &State_558D40);
		inst->AddMethod(0x313, &Handler_548CC0, &State_549690);
		inst->AddMethod(0x322, &Handler_544670, &State_544960);
		inst->AddMethod(0x42e, &Handler_548400, &State_556E60);
		inst->AddMethod(0x42e, &Handler_557F90, &State_558220);
		inst->AddMethod(0x59c, &Handler_544670, &State_5449E0);
		inst->AddMethod(0x59d, &Handler_544670, &State_54B700);
		inst->AddMethod(0x59e, &Handler_544A40, &State_546170);
		inst->AddMethod(0x59e, &Handler_54A780, &State_54AEB0);
		inst->AddMethod(0x5b0, &Handler_54A200, &State_54A6C0);
		inst->AddMethod(0x621, &Handler_54C5D0, &State_54CFB0);
		inst->AddMethod(0x621, &Handler_548CC0, &State_549750);
		inst->AddMethod(0x622, &Handler_548400, &State_548C80);
		inst->AddMethod(0x622, &Handler_557F90, &State_558260);
		inst->AddMethod(0x622, &Handler_548CC0, &State_549770);
		inst->AddMethod(0x623, &Handler_548400, &State_548C50);
		inst->AddMethod(0x623, &Handler_557F90, &State_5582A0);
		inst->AddMethod(0x658, &Handler_54A780, &State_54B010);
		inst->AddMethod(0x65b, &Handler_54A720, &State_557DD0);
		inst->AddMethod(0x65c, &Handler_54C5D0, &State_5480C0);
		inst->AddLocal(&Handler_544670, nullptr);  // type None
		inst->AddLocal(&Handler_544A40, nullptr);  // type None
		inst->AddLocal(&Handler_544A40, nullptr);  // type None
		inst->AddLocal(&Handler_544A40, nullptr);  // type None
		inst->AddLocal(&Handler_544A40, nullptr);  // type None
		inst->AddLocal(&Handler_544A40, nullptr);  // type None
		inst->AddLocal(&Handler_544A40, nullptr);  // type None
		inst->AddLocal(&Handler_544A40, nullptr);  // type None
		inst->AddLocal(&Handler_544A40, nullptr);  // type None
		inst->AddLocal(&Handler_5463E0, nullptr);  // type None
		inst->AddLocal(&Handler_5463E0, nullptr);  // type None
		inst->AddLocal(&Handler_5463E0, nullptr);  // type None
		inst->AddLocal(&Handler_5463E0, nullptr);  // type None
		inst->AddLocal(&Handler_5463E0, nullptr);  // type None
		inst->AddLocal(&Handler_5463E0, nullptr);  // type None
		inst->AddLocal(&Handler_5463E0, nullptr);  // type None
		inst->AddLocal(&Handler_5463E0, nullptr);  // type None
		inst->AddLocal(&Handler_5463E0, nullptr);  // type None
		inst->AddLocal(&Handler_5463E0, nullptr);  // type None
		inst->AddLocal(&Handler_5463E0, nullptr);  // type None
		inst->AddLocal(&Handler_5463E0, nullptr);  // type None
		inst->AddLocal(&Handler_5463E0, nullptr);  // type None
		inst->AddLocal(&Handler_54B770, nullptr);  // type None
		inst->AddLocal(&Handler_54B770, nullptr);  // type None
		inst->AddLocal(&Handler_54B770, nullptr);  // type None
		inst->AddLocal(&Handler_54B770, nullptr);  // type None
		inst->AddLocal(&Handler_54B770, nullptr);  // type None
		inst->AddLocal(&Handler_54B770, nullptr);  // type None
		inst->AddLocal(&Handler_54B770, nullptr);  // type None
		inst->AddLocal(&Handler_54B770, nullptr);  // type None
		inst->AddLocal(&Handler_54B770, nullptr);  // type None
		inst->AddLocal(&Handler_54B770, nullptr);  // type None
		inst->AddLocal(&Handler_54B770, nullptr);  // type None
		inst->AddLocal(&Handler_54B770, nullptr);  // type None
		inst->AddLocal(&Handler_54B770, nullptr);  // type None
		inst->AddLocal(&Handler_54C5D0, nullptr);  // type None
		inst->AddLocal(&Handler_54C5D0, nullptr);  // type None
		inst->AddLocal(&Handler_54C5D0, nullptr);  // type None
		inst->AddLocal(&Handler_54C5D0, nullptr);  // type None
		inst->AddLocal(&Handler_54C5D0, nullptr);  // type None
		inst->AddLocal(&Handler_54C5D0, nullptr);  // type None
		inst->AddLocal(&Handler_54C5D0, nullptr);  // type None
		inst->AddLocal(&Handler_54C5D0, nullptr);  // type None
		inst->AddLocal(&Handler_54C5D0, nullptr);  // type None
		inst->AddLocal(&Handler_54C5D0, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_54D080, nullptr);  // type None
		inst->AddLocal(&Handler_548400, nullptr);  // type None
		inst->AddLocal(&Handler_548400, nullptr);  // type None
		inst->AddLocal(&Handler_548400, nullptr);  // type None
		inst->AddLocal(&Handler_557F90, nullptr);  // type None
		inst->AddLocal(&Handler_557F90, nullptr);  // type None
		inst->AddLocal(&Handler_557F90, nullptr);  // type None
		inst->AddLocal(&Handler_557F90, nullptr);  // type None
		inst->AddLocal(&Handler_557F90, nullptr);  // type None
		inst->AddLocal(&Handler_557F90, nullptr);  // type None
		inst->AddLocal(&Handler_557F90, nullptr);  // type None
		inst->AddLocal(&Handler_557F90, nullptr);  // type None
		inst->AddLocal(&Handler_548CC0, nullptr);  // type None
		inst->AddLocal(&Handler_548CC0, nullptr);  // type None
		inst->AddLocal(&Handler_548CC0, nullptr);  // type None
		inst->AddLocal(&Handler_548CC0, nullptr);  // type None
		inst->AddLocal(&Handler_556EC0, nullptr);  // type None
		inst->AddLocal(&Handler_556EC0, nullptr);  // type None
		inst->AddLocal(&Handler_556EC0, nullptr);  // type None
		inst->AddLocal(&Handler_556EC0, nullptr);  // type None
		inst->AddLocal(&Handler_556EC0, nullptr);  // type None
		inst->AddLocal(&Handler_556EC0, nullptr);  // type None
		inst->AddLocal(&Handler_556EC0, nullptr);  // type None
		inst->AddLocal(&Handler_549790, nullptr);  // type None
		inst->AddLocal(&Handler_549790, nullptr);  // type None
		inst->AddLocal(&Handler_549790, nullptr);  // type None
		inst->AddLocal(&Handler_54A200, nullptr);  // type None
		inst->AddLocal(&Handler_54A200, nullptr);  // type None
		inst->AddLocal(&Handler_54A200, nullptr);  // type None
		inst->AddLocal(&Handler_54A200, nullptr);  // type None
		inst->AddLocal(&Handler_54A720, nullptr);  // type 0
		inst->AddLocal(&Handler_54A780, nullptr);  // type None
		inst->AddLocal(&Handler_54A780, nullptr);  // type None
		inst->AddLocal(&Handler_54A780, nullptr);  // type None
		inst->AddLocal(&Handler_54A780, nullptr);  // type None
		inst->AddLocal(&Handler_54A780, nullptr);  // type None
		inst->AddLocal(&Handler_54A780, nullptr);  // type None
		inst->AddLocal(&Handler_54A780, nullptr);  // type None
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_Inside_vehicle_Move_ctrl::Create();
