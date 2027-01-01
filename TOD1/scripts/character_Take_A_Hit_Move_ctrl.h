class character_Take_A_Hit_Move_ctrl : public Scriptbaked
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

	//  Purpose: native @0x5FD750 (this = AnimLayer-ish node,
	//  int divisor): *(float*)(node + 0x60) = 25.0f /
	//  (float)divisor.
	static void Helper_5FD750(Node* node, int divisor)
	{
		if (node)
			NodeFloatRef(node, 0x60) = 25.0f / (float)divisor;
	}

	//  Purpose: native @0x5FD910 (thread, unused): random
	//  hit-group pick. Rand_integer(bound 12) -> idx; when
	//  idx == params[0x28], idx += 1 (wrap 11 -> 0). Group
	//  by idx/3 ranges {0,1,2}->{group0}, {3,4,5}->{3},
	//  {6,7,8}->{2}, {9,10,11}->{1}; when
	//  params[0x4C] + group == 2 and group changed, retry
	//  with idx+3 (wrap -9). Idx 5/11 -> group 0. Marker 5
	//  on parent with params[0x24] = table[idx] =
	//  {0,4,0,1,6,5,2,7,2,3,8,9}; marker 0x11
	//  params[0x4C] = group; marker 8 params[0x28] = idx.
	static void Helper_5FD910(ScriptThread* thread)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		auto groupOf = [](int idx) -> int {
			if (idx <= 2)
				return 0;
			if (idx <= 5)
				return 3;
			if (idx <= 8)
				return 2;
			return 1;
		};
		int randBuf[2] = { 0, 12 };
		if (tBuiltin)
			tBuiltin->Rand_integer(randBuf);
		int idx = randBuf[0];
		int group = groupOf(idx);
		if (idx == (int)ParamWord(node, 0x28))
		{
			idx += 1;
			if (idx > 11)
				idx = 0;
			group = groupOf(idx);
		}
		if ((int)ParamWord(node, 0x4c) + group == 2 && group != (int)ParamWord(node, 0x4c))
		{
			int idx3 = idx + 3;
			if (idx3 > 11)
				idx3 = idx - 9;
			idx = idx3;
			group = groupOf(idx);
			if (idx == (int)ParamWord(node, 0x28))
			{
				idx += 1;
				if (idx > 11)
				{
					idx = 0;
					group = 0;
				}
				else
				{
					group = groupOf(idx);
				}
			}
		}
		if (idx == 5 || idx == 11)
			group = 0;
		static const int kTable[12] = { 0, 4, 0, 1, 6, 5, 2, 7, 2, 3, 8, 9 };
		Node* const parent = ParentNode(node);
		if (parent)
			parent->_86B4B0(5);
		SetParamWord(parent, 0x24, (uint32_t)kTable[idx]);
		if (node)
			node->_86B4B0(0x11);
		SetParamWord(node, 0x4c, (uint32_t)group);
		if (node)
			node->_86B4B0(8);
		SetParamWord(node, 0x28, (uint32_t)idx);
	}

	//  Purpose: native @0x5FEAF0 (thread, uint* out):
	//  probe-seat setup. GetSharedProbe on node -> probe
	//  word (local_58[0]); no saved callstack ->
	//  TriggerGlobalScript 0xB8 on probe (bail); world pos
	//  of node -> SetPos(node, wp) (@0x88D6C0); probe
	//  +0xF0 = 0.1f (0x3DCCCCCD); CallPropertySetter
	//  (0xF3, 2.0f) on probe; probe +0xE8 = Common
	//  params[0xBC] word; TriggerScript 0x3A/0x3A
	//  {params[0x20] word} on params[0x20] node;
	//  TriggerScript 0x44/0xAE (null) on it; convert
	//  {0,1,1.5} and {0,-1,1.5} to world on node;
	//  TriggerScript 0x46/0xB0 {conv1.x, -1, conv1.y,
	//  conv1.z, conv2.x, conv2.y, conv2.z} on params[0x20]
	//  node; *out = (buffer word0 == 0).
	static void Helper_5FEAF0(ScriptThread* thread, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		Node* const node20 = ParamNode(node, 0x20);
		CollisionProbe* probe = nullptr;
		node->GetSharedProbe(&probe);
		Node* const probeNode = (Node*)(uintptr_t)probe;
		if (thread->HasSavedCallStack())
			return;
		if (probeNode)
			probeNode->TriggerGlobalScript(0xb8, nullptr);
		if (thread->HasSavedCallStack())
			return;
		Vector4f wp;
		node->GetWorldPos(wp);
		node->SetPos(wp);
		if (thread->HasSavedCallStack())
			return;
		if (probeNode)
		{
			*(float*)((char*)probeNode + 0xf0) = 0.1f;
			float twoF = 2.0f;
			probeNode->CallPropertySetter(0xf3, &twoF);
			NodeWordRef(probeNode, 0xe8) = ParamWord(CommonScriptNode, 0xbc);
		}
		if (thread->HasSavedCallStack())
			return;
		{
			uint32_t buf[1] = { ParamWord(node, 0x20) };
			if (node20)
				node20->TriggerScript(0x3a, 0x3a, (const uint8_t*)buf);
		}
		if (thread->HasSavedCallStack())
			return;
		if (node20)
			node20->TriggerScript(0x44, 0xae, nullptr);
		if (thread->HasSavedCallStack())
			return;
		Vector4f conv1In(0.0f, 1.0f, 1.5f, 0.0f);
		Vector4f conv1Out;
		node->ConvertToWorldSpace(conv1Out, conv1In);
		if (thread->HasSavedCallStack())
			return;
		Vector4f conv2In(0.0f, -1.0f, 1.5f, 0.0f);
		Vector4f conv2Out;
		node->ConvertToWorldSpace(conv2Out, conv2In);
		if (thread->HasSavedCallStack())
			return;
		uint32_t buf[8] = { 0xffffffff, 0xffffffff, 0, 0, 0, 0, 0, 0 };
		buf[0] = (uint32_t)conv1Out.x;
		buf[1] = 0xffffffff;
		buf[2] = (uint32_t)conv1Out.y;
		buf[3] = (uint32_t)conv1Out.z;
		buf[4] = (uint32_t)conv2Out.x;
		buf[5] = (uint32_t)conv2Out.y;
		buf[6] = (uint32_t)conv2Out.z;
		if (node20)
			node20->TriggerScript(0x46, 0xb0, (const uint8_t*)buf);
		if (out)
			*out = (buf[0] == 0) ? 1 : 0;
	}

	//  Purpose: field_60 handler native @0x5FD770 (park
	//  handler): state 0 parks (state 1, Sleeping set /
	//  SleepRealTime clear, scene-time read when old
	//  SleepRealTime bit was clear, deadline -1); states
	//  1/2 gate 2 (-1 pop @0x48E470, 1 stays, else parks);
	//  other states pop.
	static void Handler_5FD770(ScriptThread* thread)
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

	//  Purpose: Handler native @0x5FD8A0 (thread handler,
	//  park variant): identical park shape to
	//  Handler_5FD770 (state 0 parks, states 1/2 gate 2).
	static void Handler_5FD8A0(ScriptThread* thread)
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

	//  Purpose: Handler native @0x5FEDA0 (thread handler):
	//  state 0 sets state 1 and pushes Handler_5FD8A0
	//  (PushToCallStack next handler, 0, node,
	//  GlobalScriptsArray[260]); states 1/2 gate 2
	//  (-1 pop, 1 stays, else push again); other states
	//  pop. No saved callstack pushes as well.
	static void Handler_5FEDA0(ScriptThread* thread)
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
		thread->PushToCallStack(&Handler_5FD8A0, 0, thread->CurrentCallStackNode(), (Scriptbaked*)GlobalScriptsArray[260]);
	}

	//  Purpose: Handler native @0x5FEE00 (thread handler):
	//  jump table @0x5FEE94, states 0..3. State 0: current
	//  script node = callstack node, marker 0 on
	//  params[0x14] node, its params[0x24] = 0, gate 1.
	//  State 1: gate 1. States 2/3: gate 3. Common tail:
	//  state 2 + SetSleepTime(-1.0f). Pop tail is plain
	//  PopFromCallstack (no stack adjustment).
	static void Handler_5FEE00(ScriptThread* thread)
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
			Node* const node14 = ParamNode(node, 0x14);
			if (node14)
				node14->_86B4B0(0);
			SetParamFloat(ParamNode(node14, 0x18), 0x24, 0.0f);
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
		if (!gate(3))
			return;
	SleepTail:
		thread->SetCurrentStackState(2);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: method 0x322? state @0x6076F0: clear
	//  Sleeping bit, frame-wait deadline -1, Decrease.
	static void State_6076F0(ScriptThread* thread, void*)
	{
		thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x6076C0: install Handler_6073D0
	//  with no next handler and no script
	//  (StoreMethodInformation(self,-1,null,node,null)),
	//  Decrease.
	static void State_6076C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_6073D0, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x60AEA0: install Handler_60AC90
	//  with no next handler and no script, Decrease.
	static void State_60AEA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_60AC90, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x607710: install Handler_5FEF40
	//  (next Handler_5FF0E0) via
	//  StoreMethodInformation(self,-1,next,node,
	//  GlobalScriptsArray[260]), Decrease.
	static void State_607710(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_5FEF40, -1, &Handler_5FF0E0, node, (Scriptbaked*)GlobalScriptsArray[260]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x60B430: install Handler_6073D0
	//  (next Handler_60AC90) via StoreMethodInformation,
	//  Decrease.
	static void State_60B430(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_6073D0, -1, &Handler_60AC90, node, (Scriptbaked*)GlobalScriptsArray[260]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x60AC10: slot0 clear -> install
	//  Handler_609DF0 (next Handler_601410) via
	//  StoreMethodInformation(self,-1,next,node,
	//  GlobalScriptsArray[260]); Decrease.
	static void State_60AC10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (thread->CurrentLocalSlot(0) == 0)
			thread->StoreMethodInformation(&Handler_609DF0, -1, &Handler_601410, node, (Scriptbaked*)GlobalScriptsArray[260]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x60AC50: slot0 clear -> install
	//  Handler_600DE0 (next Handler_607790) via
	//  StoreMethodInformation, Decrease.
	static void State_60AC50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (thread->CurrentLocalSlot(0) == 0)
			thread->StoreMethodInformation(&Handler_600DE0, -1, &Handler_607790, node, (Scriptbaked*)GlobalScriptsArray[260]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Handler native @0x60AC90 (thread handler):
	//  jump table @0x60AE80, states 0..4, no stack
	//  adjustment. State 0: not player -> send -7 {1} to
	//  params[0x18] node, gate 1. Common: marker 0xF on
	//  parent, parent params[0x6C] = 0x22; poll 0x64E on
	//  params[0x18] node vec3 length: > 2.0 -> marker
	//  (modelled 0xC) params[0x38] = 0, reinstall self
	//  (next Handler_607790, GSA[260]), gate 2 (pop-only
	//  tail: return on 1 else pop); <= 2.0: params[0x14]
	//  params[0x294] == 3 -> marker params[0x38] = 0,
	//  reinstall self (next Handler_607790), gate 3;
	//  else marker params[0x38] = 1, reinstall self (next
	//  Handler_609DF0), gate 4. Pop tail is plain
	//  PopFromCallstack.
	static void Handler_60AC90(ScriptThread* thread)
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
		auto gatePopOnly = [&](const int gateIndex) {
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(gateIndex);
				if (result == 1)
					return;
			}
			popTail();
		};
		Node* const parent = ParentNode(node);
		Node* const node18 = ParamNode(node, 0x18);
		if (state == 0)
		{
			if (!IsPlayerNode(node))
			{
				uint32_t buf[1] = { 1 };
				SendScript_869E60(node18, -7, buf);
				if (!gate(1))
					return;
			}
			goto CommonBlock;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto CommonBlock;
		}
		if (state == 2)
		{
			gatePopOnly(2);
			return;
		}
		if (state == 3)
		{
			gatePopOnly(3);
			return;
		}
		//  state 4
		gatePopOnly(4);
		return;
	CommonBlock:
		if (parent)
			parent->_86B4B0(0xf);
		SetParamWord(parent, 0x6c, 0x22);
		{
			uint32_t pollBuf[3] = {};
			PollWords_869E80(node18, 0x64e, pollBuf);
			const float len = sqrtf(pollBuf[0] * pollBuf[0] + pollBuf[1] * pollBuf[1] + pollBuf[2] * pollBuf[2]);
			if (len > 2.0f)
			{
				if (node)
					node->_86B4B0(0xc);
				SetParamWord(node, 0x38, 0);
				thread->StoreMethodInformation(&Handler_60AC90, -1, &Handler_607790, node, (Scriptbaked*)GlobalScriptsArray[260]);
				gatePopOnly(2);
				return;
			}
			if (ParamWord(ParamNode(node, 0x14), 0x294) == 3)
			{
				if (node)
					node->_86B4B0(0xc);
				SetParamWord(node, 0x38, 0);
				thread->StoreMethodInformation(&Handler_60AC90, -1, &Handler_607790, node, (Scriptbaked*)GlobalScriptsArray[260]);
				gatePopOnly(3);
				return;
			}
			if (node)
				node->_86B4B0(0xc);
			SetParamWord(node, 0x38, 1);
			thread->StoreMethodInformation(&Handler_60AC90, -1, &Handler_609DF0, node, (Scriptbaked*)GlobalScriptsArray[260]);
			gatePopOnly(4);
		}
	}

	//  Purpose: Handler native @0x5FEF40 (thread handler):
	//  jump table @0x5FEFxx, states 0..4, 1 stack word.
	//  State 0 adjusts 1, marker 0xC params[0x38] = 0,
	//  marker 0x76 params[0x14] params[0x32C] = 1, marker
	//  299 on Cache52C node, slot0 = Cache52C list elem
	//  (index by parent params[0x24], modelled direct),
	//  dispatch 0x5E {slot0, -1} on parent, gate 1, send
	//  -14 {1} to parent, gate 2, parent AnimLayer
	//  SetBlendFinishedEvent(Cache208 word float), state
	//  3 + SetSleepTime(-1.0f). States 3/4 gate 4
	//  pop-only. Pop tail: stack -= 1, pop.
	static void Handler_5FEF40(ScriptThread* thread)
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
		Node* const parent = ParentNode(node);
		Node* const node14 = ParamNode(node, 0x14);
		if (state == 0)
		{
			thread->AdjustStackSize(1);
			if (node)
				node->_86B4B0(0xc);
			SetParamWord(node, 0x38, 0);
			if (node14)
				node14->_86B4B0(0x76);
			SetParamWord(ParamNode(node14, 0x18), 0x32c, 1);
			{
				Node* const cache52c = ParamNode(CacheScriptNode, 0x52c);
				if (cache52c)
					cache52c->_86B4B0(299);
				thread->CurrentLocalSlot(0) = (int)ListElemByType(65, ParamWord(CacheScriptNode, 0x52c), (int)ParamWord(parent, 0x24));
				uint32_t buf[2] = { (uint32_t)thread->CurrentLocalSlot(0), 0xffffffff };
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
		{
			uint32_t buf[1] = { 1 };
			SendScript_869E60(parent, -14, buf);
		}
		if (!gate(2))
			return;
	Case2Body:
		if (AnimLayer* const anim = AnimParent(node))
			anim->SetBlendFinishedEvent(ParamFloat(CacheScriptNode, 0x208));
		thread->SetCurrentStackState(3);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: state @0x5FFC10: marker 0x63 on
	//  params[0x14] node, its params[0x2B4] = 1, install
	//  Handler_5FF660 with no next handler and no script
	//  (StoreMethodInformation(self,-1,null,node,null)),
	//  Decrease.
	static void State_5FFC10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		if (node14)
			node14->_86B4B0(0x63);
		SetParamWord(ParamNode(node14, 0x18), 0x2b4, 1);
		thread->StoreMethodInformation(&Handler_5FF660, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x600FF0: marker 0x63 on
	//  params[0x14] node, its params[0x2B4] = 1, install
	//  Handler_600DE0 with no next handler and no script,
	//  Decrease.
	static void State_600FF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		if (node14)
			node14->_86B4B0(0x63);
		SetParamWord(ParamNode(node14, 0x18), 0x2b4, 1);
		thread->StoreMethodInformation(&Handler_600DE0, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x60AAF0: marker 0x63 on
	//  params[0x14] node, its params[0x2B4] = 1, install
	//  Handler_609DF0 with no next handler and no script,
	//  Decrease.
	static void State_60AAF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		if (node14)
			node14->_86B4B0(0x63);
		SetParamWord(ParamNode(node14, 0x18), 0x2b4, 1);
		thread->StoreMethodInformation(&Handler_609DF0, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x607740: marker 0x63 on
	//  params[0x14] node, its params[0x2B4] = 1, install
	//  Handler_5FF0E0 (next Handler_5FF2E0) via
	//  StoreMethodInformation(self,-1,next,node,
	//  GlobalScriptsArray[260]), Decrease.
	static void State_607740(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		if (node14)
			node14->_86B4B0(0x63);
		SetParamWord(ParamNode(node14, 0x18), 0x2b4, 1);
		thread->StoreMethodInformation(&Handler_5FF0E0, -1, &Handler_5FF2E0, node, (Scriptbaked*)GlobalScriptsArray[260]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x607AD0: marker 0xD, params[0x3C]
	//  = 0, marker 0x63 on params[0x14] node, its
	//  params[0x2B4] = 1, install Handler_607790 with no
	//  next handler and no script, Decrease.
	static void State_607AD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xd);
		SetParamWord(node, 0x3c, 0);
		Node* const node14 = ParamNode(node, 0x14);
		if (node14)
			node14->_86B4B0(0x63);
		SetParamWord(ParamNode(node14, 0x18), 0x2b4, 1);
		thread->StoreMethodInformation(&Handler_607790, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5FD840: marker 2, params[0x10]
	//  = 0; params[0x0C] mode in {0x22,0x23,0x28,0x13,
	//  0x29} -> marker 2 again, params[0x10] = 1;
	//  Decrease.
	static void State_5FD840(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(2);
		SetParamWord(node, 0x10, 0);
		const uint32_t mode = ParamWord(node, 0xc);
		if (mode == 0x22 || mode == 0x23 || mode == 0x28 || mode == 0x13 || mode == 0x29)
		{
			if (node)
				node->_86B4B0(2);
			SetParamWord(node, 0x10, 1);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5FD7E0: pair-clear (@0x629490)
	//  the params[0x2C] node word (marker 9 journal),
	//  Decrease.
	static void State_5FD7E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t pair[2] = { ParamWord(node, 0x2c), ParamWord(node, 0x2c) };
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		if (node)
			node->_86B4B0(9);
		SetParamWord(node, 0x2c, pair[0]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x601390: marker 0x13 on parent,
	//  parent params[0x84] = 1; marker 0x12 on parent,
	//  parent params[0x78..80] = {0, 0, 4.0} (slots from
	//  stack zero/const stores); Decrease.
	static void State_601390(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (parent)
			parent->_86B4B0(0x13);
		SetParamWord(parent, 0x84, 1);
		if (parent)
			parent->_86B4B0(0x12);
		SetParamFloat(parent, 0x78, 0.0f);
		SetParamFloat(parent, 0x7c, 0.0f);
		SetParamFloat(parent, 0x80, 4.0f);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x607B30: marker 0xD, params[0x3C]
	//  = 0, marker 0x63 on params[0x14] node, its
	//  params[0x2B4] = 1; params[0x0C] mode 0x28 ->
	//  install Handler_607790 (next Handler_607790);
	//  mode 0x13 -> install Handler_607790 (next
	//  Handler_5FEE00); other modes nothing; Decrease.
	static void State_607B30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xd);
		SetParamWord(node, 0x3c, 0);
		Node* const node14 = ParamNode(node, 0x14);
		if (node14)
			node14->_86B4B0(0x63);
		SetParamWord(ParamNode(node14, 0x18), 0x2b4, 1);
		const uint32_t mode = ParamWord(node, 0xc);
		if (mode == 0x28)
			thread->StoreMethodInformation(&Handler_607790, -1, &Handler_607790, node, (Scriptbaked*)GlobalScriptsArray[260]);
		else if (mode == 0x13)
			thread->StoreMethodInformation(&Handler_607790, -1, &Handler_5FEE00, node, (Scriptbaked*)GlobalScriptsArray[260]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x6012E0: marker 0x23 on
	//  params[0x14] node, its params[0x108..110] = zero
	//  vec4 globals (first 3), install Handler_600DE0
	//  (next Handler_5FF660) via StoreMethodInformation,
	//  Decrease.
	static void State_6012E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		if (node14)
			node14->_86B4B0(0x23);
		SetParamWord(node14, 0x108, 0);
		SetParamWord(node14, 0x10c, 0);
		SetParamWord(node14, 0x110, 0);
		thread->StoreMethodInformation(&Handler_600DE0, -1, &Handler_5FF660, node, (Scriptbaked*)GlobalScriptsArray[260]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5FEEB0: latch grandparent node
	//  into params[0x20], its params[0x68] into
	//  params[0x14], params[0x58] into params[0x18],
	//  params[0x4C] into params[0x1C] (markers 6/3/4/5),
	//  install Handler_5FD770 (next Handler_5FEDA0,
	//  a2=0) via StoreMethodInformation, Decrease.
	static void State_5FEEB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* gp = ParentNode(node);
		gp = ParentNode(gp);
		gp = ParentNode(gp);
		if (node)
			node->_86B4B0(6);
		SetParamWord(node, 0x20, (uint32_t)(uintptr_t)gp);
		if (node)
			node->_86B4B0(3);
		SetParamWord(node, 0x14, ParamWord(gp, 0x68));
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x18, ParamWord(gp, 0x58));
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x1c, ParamWord(gp, 0x4c));
		thread->StoreMethodInformation(&Handler_5FD770, 0, &Handler_5FEDA0, node, (Scriptbaked*)GlobalScriptsArray[260]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x60AB40: marker 0x23 on
	//  params[0x14] node, its params[0x108..110] = zero
	//  vec (first 3); marker 0x63 on it, params[0x2B4]
	//  = 1; install Handler_609DF0 (next Handler_5FF660)
	//  via StoreMethodInformation, Decrease.
	static void State_60AB40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		if (node14)
			node14->_86B4B0(0x23);
		SetParamWord(node14, 0x108, 0);
		SetParamWord(node14, 0x10c, 0);
		SetParamWord(node14, 0x110, 0);
		if (node14)
			node14->_86B4B0(0x63);
		SetParamWord(ParamNode(node14, 0x18), 0x2b4, 1);
		thread->StoreMethodInformation(&Handler_609DF0, -1, &Handler_5FF660, node, (Scriptbaked*)GlobalScriptsArray[260]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x60B380: params[0x0C] mode dispatch
	//  installs (all StoreMethodInformation(self=
	//  Handler_6073D0, -1, next, node, GSA[260])):
	//  0x22 -> next Handler_60AC90; 0x23 -> next
	//  Handler_6073D0; 0x28 -> next Handler_607790;
	//  0x13 -> next Handler_5FEE00; Decrease.
	static void State_60B380(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t mode = ParamWord(node, 0xc);
		if (mode == 0x22)
			thread->StoreMethodInformation(&Handler_6073D0, -1, &Handler_60AC90, node, (Scriptbaked*)GlobalScriptsArray[260]);
		else if (mode == 0x23)
			thread->StoreMethodInformation(&Handler_6073D0, -1, &Handler_6073D0, node, (Scriptbaked*)GlobalScriptsArray[260]);
		else if (mode == 0x28)
			thread->StoreMethodInformation(&Handler_6073D0, -1, &Handler_607790, node, (Scriptbaked*)GlobalScriptsArray[260]);
		else if (mode == 0x13)
			thread->StoreMethodInformation(&Handler_6073D0, -1, &Handler_5FEE00, node, (Scriptbaked*)GlobalScriptsArray[260]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x6007C0: marker 4 on params[0x20]
	//  node, its params[0x20] = 0; TriggerGlobalScript
	//  0x193 on params[0x18] node (bail); Trigger
	//  GlobalScript 0x5A6 {0} on params[0x18] node (bail);
	//  Helper_62E110 on params[0x14] params[0x344] node
	//  (Common current, bail); send -15 (null) to
	//  params[0x14] node (bail); install Handler_5FFC60
	//  with no next handler and no script, Decrease.
	static void State_6007C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		Node* const node14 = ParamNode(node, 0x14);
		if (node20)
			node20->_86B4B0(4);
		SetParamWord(ParamNode(node20, 0x18), 0x20, 0);
		if (node18)
			node18->TriggerGlobalScript(0x193, nullptr);
		if (!thread->HasSavedCallStack())
		{
			uint32_t buf[1] = { 0 };
			if (node18)
				node18->TriggerGlobalScript(0x5a6, buf);
			if (!thread->HasSavedCallStack())
			{
				{
					int slotWord = (int)ParamWord(ParamNode(node14, 0x18), 0x344);
					const Node* const savedNode = ScriptThread::CurrentScriptNode;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E110(thread, &slotWord);
					ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
				}
				if (!thread->HasSavedCallStack())
				{
					SendScript_869E60(node14, -15, nullptr);
					if (!thread->HasSavedCallStack())
						thread->StoreMethodInformation(&Handler_5FFC60, -1, nullptr, node, nullptr);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x60B2C0: send -11 (null) to
	//  params[0x14] node (bail); Helper_62E110 on
	//  params[0x14] params[0x344] node (Common current,
	//  bail); params[0x0C] mode dispatch installs
	//  Handler_601410 (next by mode: 0x22 ->
	//  Handler_60AC90, 0x23 -> Handler_6073D0, 0x28 ->
	//  Handler_607790, 0x13 -> Handler_5FEE00) via
	//  StoreMethodInformation(self,-1,next,node,
	//  GlobalScriptsArray[260]); Decrease.
	static void State_60B2C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		SendScript_869E60(node14, -11, nullptr);
		if (!thread->HasSavedCallStack())
		{
			{
				int slotWord = (int)ParamWord(ParamNode(node14, 0x18), 0x344);
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, &slotWord);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			}
			if (!thread->HasSavedCallStack())
			{
				const uint32_t mode = ParamWord(node, 0xc);
				void (*nextHandler)(ScriptThread*) = nullptr;
				if (mode == 0x22)
					nextHandler = &Handler_60AC90;
				else if (mode == 0x23)
					nextHandler = &Handler_6073D0;
				else if (mode == 0x28)
					nextHandler = &Handler_607790;
				else if (mode == 0x13)
					nextHandler = &Handler_5FEE00;
				if (nextHandler)
					thread->StoreMethodInformation(&Handler_601410, -1, nextHandler, node, (Scriptbaked*)GlobalScriptsArray[260]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x609AE0: poll 0x619 then 0x618 on
	//  params[0x18] node (floats); poll618 >= poll619 ->
	//  poll 0xA7A on it; poll 0xA7A == 0x1C -> install
	//  Handler_5FF660 (next Handler_601410, GSA[260]);
	//  else TriggerGlobalScript 0x5A6 {1} on params[0x18]
	//  node (bail), marker 0x10, params[0x48] = 0,
	//  install Handler_5FF660 (next Handler_5FFC60);
	//  Decrease.
	static void State_609AE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node18 = ParamNode(node, 0x18);
		float v619 = 0.0f, v618 = 0.0f;
		PollFloat_86A6A0(node18, 0x619, v619);
		PollFloat_86A6A0(node18, 0x618, v618);
		if (v618 >= v619)
		{
			uint32_t tmp = 0;
			PollWord_86A6A0(node18, 0xa7a, tmp);
		}
		uint32_t modeW = 0;
		PollWord_86A6A0(node18, 0xa7a, modeW);
		if (modeW == 0x1c)
		{
			thread->StoreMethodInformation(&Handler_5FF660, -1, &Handler_601410, node, (Scriptbaked*)GlobalScriptsArray[260]);
		}
		else
		{
			uint32_t buf[1] = { 1 };
			if (node18)
				node18->TriggerGlobalScript(0x5a6, buf);
			if (!thread->HasSavedCallStack())
			{
				if (node)
					node->_86B4B0(0x10);
				SetParamWord(node, 0x48, 0);
				thread->StoreMethodInformation(&Handler_5FF660, -1, &Handler_5FFC60, node, (Scriptbaked*)GlobalScriptsArray[260]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x60AED0: params[0x0C] mode dispatch
	//  installing Handler_60AC90 with next by mode
	//  (0x22 -> Handler_60AC90, 0x23 -> Handler_6073D0,
	//  0x28 -> Handler_607790, 0x13 -> Handler_5FEE00,
	//  0x29 -> Handler_609BC0) via StoreMethodInformation
	//  (self,-1,next,node,GlobalScriptsArray[260]);
	//  Decrease.
	static void State_60AED0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t mode = ParamWord(node, 0xc);
		void (*nextHandler)(ScriptThread*) = nullptr;
		if (mode == 0x22)
			nextHandler = &Handler_60AC90;
		else if (mode == 0x23)
			nextHandler = &Handler_6073D0;
		else if (mode == 0x28)
			nextHandler = &Handler_607790;
		else if (mode == 0x13)
			nextHandler = &Handler_5FEE00;
		else if (mode == 0x29)
			nextHandler = &Handler_609BC0;
		if (nextHandler)
			thread->StoreMethodInformation(&Handler_60AC90, -1, nextHandler, node, (Scriptbaked*)GlobalScriptsArray[260]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x60B460: params[0x0C] mode dispatch
	//  installing Handler_5FD8A0 with next by mode
	//  (0x22 -> Handler_60AC90, 0x23 -> Handler_6073D0,
	//  0x28 -> Handler_607790, 0x13 -> Handler_5FEE00,
	//  0x29 -> Handler_609BC0) via StoreMethodInformation;
	//  Decrease.
	static void State_60B460(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t mode = ParamWord(node, 0xc);
		void (*nextHandler)(ScriptThread*) = nullptr;
		if (mode == 0x22)
			nextHandler = &Handler_60AC90;
		else if (mode == 0x23)
			nextHandler = &Handler_6073D0;
		else if (mode == 0x28)
			nextHandler = &Handler_607790;
		else if (mode == 0x13)
			nextHandler = &Handler_5FEE00;
		else if (mode == 0x29)
			nextHandler = &Handler_609BC0;
		if (nextHandler)
			thread->StoreMethodInformation(&Handler_5FD8A0, -1, nextHandler, node, (Scriptbaked*)GlobalScriptsArray[260]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x609D20: params[0x0C] mode dispatch:
	//  0x22 -> marker 0x10, params[0x48] = 1, then
	//  TriggerGlobalScript 0x5AA (null) on node; 0x28 ->
	//  TriggerGlobalScript 0x5AA on node; 0x23 -> install
	//  Handler_5FFC60 (next Handler_6073D0); 0x13 ->
	//  install Handler_5FFC60 (next Handler_5FEE00);
	//  0x29 -> install Handler_5FFC60 (next
	//  Handler_5FFC60); all installs GSA[260]; Decrease.
	static void State_609D20(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t mode = ParamWord(node, 0xc);
		if (mode == 0x22)
		{
			if (node)
				node->_86B4B0(0x10);
			SetParamWord(node, 0x48, 1);
			if (node)
				node->TriggerGlobalScript(0x5aa, nullptr);
		}
		else if (mode == 0x28)
		{
			if (node)
				node->TriggerGlobalScript(0x5aa, nullptr);
		}
		else if (mode == 0x23)
		{
			thread->StoreMethodInformation(&Handler_5FFC60, -1, &Handler_6073D0, node, (Scriptbaked*)GlobalScriptsArray[260]);
		}
		else if (mode == 0x13)
		{
			thread->StoreMethodInformation(&Handler_5FFC60, -1, &Handler_5FEE00, node, (Scriptbaked*)GlobalScriptsArray[260]);
		}
		else if (mode == 0x29)
		{
			thread->StoreMethodInformation(&Handler_5FFC60, -1, &Handler_5FFC60, node, (Scriptbaked*)GlobalScriptsArray[260]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x60B0E0: marker 0x63 on
	//  params[0x14] node, its params[0x2B4] = 1; marker
	//  0x38 on params[0x20] node, its params[0x10C] =
	//  params[0x40] float; marker 0x39, params[0x110] =
	//  params[0x10C] value; params[0x0C] mode dispatch
	//  installing Handler_609DF0 (next by mode: 0x22 ->
	//  Handler_60AC90, 0x23 -> Handler_6073D0, 0x28 ->
	//  Handler_607790, 0x13 -> Handler_5FEE00) via
	//  StoreMethodInformation; Decrease.
	static void State_60B0E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node20 = ParamNode(node, 0x20);
		if (node14)
			node14->_86B4B0(0x63);
		SetParamWord(ParamNode(node14, 0x18), 0x2b4, 1);
		if (node20)
			node20->_86B4B0(0x38);
		SetParamFloat(ParamNode(node20, 0x18), 0x10c, ParamFloat(node, 0x40));
		if (node20)
			node20->_86B4B0(0x39);
		SetParamFloat(ParamNode(node20, 0x18), 0x110, ParamFloat(ParamNode(node20, 0x18), 0x10c));
		const uint32_t mode = ParamWord(node, 0xc);
		void (*nextHandler)(ScriptThread*) = nullptr;
		if (mode == 0x22)
			nextHandler = &Handler_60AC90;
		else if (mode == 0x23)
			nextHandler = &Handler_6073D0;
		else if (mode == 0x28)
			nextHandler = &Handler_607790;
		else if (mode == 0x13)
			nextHandler = &Handler_5FEE00;
		if (nextHandler)
			thread->StoreMethodInformation(&Handler_609DF0, -1, nextHandler, node, (Scriptbaked*)GlobalScriptsArray[260]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x60B1D0: same shape as State_60B0E0
	//  but installing Handler_600DE0 (next by mode as
	//  above); Decrease.
	static void State_60B1D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node20 = ParamNode(node, 0x20);
		if (node14)
			node14->_86B4B0(0x63);
		SetParamWord(ParamNode(node14, 0x18), 0x2b4, 1);
		if (node20)
			node20->_86B4B0(0x38);
		SetParamFloat(ParamNode(node20, 0x18), 0x10c, ParamFloat(node, 0x40));
		if (node20)
			node20->_86B4B0(0x39);
		SetParamFloat(ParamNode(node20, 0x18), 0x110, ParamFloat(ParamNode(node20, 0x18), 0x10c));
		const uint32_t mode = ParamWord(node, 0xc);
		void (*nextHandler)(ScriptThread*) = nullptr;
		if (mode == 0x22)
			nextHandler = &Handler_60AC90;
		else if (mode == 0x23)
			nextHandler = &Handler_6073D0;
		else if (mode == 0x28)
			nextHandler = &Handler_607790;
		else if (mode == 0x13)
			nextHandler = &Handler_5FEE00;
		if (nextHandler)
			thread->StoreMethodInformation(&Handler_600DE0, -1, nextHandler, node, (Scriptbaked*)GlobalScriptsArray[260]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x60AFB0: marker 0x63 on
	//  params[0x14] node, its params[0x2B4] = 1;
	//  params[0x0C] mode dispatch installing Handler_5FF660
	//  (next by mode: 0x22 -> Handler_60AC90, 0x23 ->
	//  Handler_6073D0, 0x13 -> Handler_5FEE00, 0x29 ->
	//  Handler_609BC0) via StoreMethodInformation;
	//  Decrease.
	static void State_60AFB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		if (node14)
			node14->_86B4B0(0x63);
		SetParamWord(ParamNode(node14, 0x18), 0x2b4, 1);
		const uint32_t mode = ParamWord(node, 0xc);
		void (*nextHandler)(ScriptThread*) = nullptr;
		if (mode == 0x22)
			nextHandler = &Handler_60AC90;
		else if (mode == 0x23)
			nextHandler = &Handler_6073D0;
		else if (mode == 0x13)
			nextHandler = &Handler_5FEE00;
		else if (mode == 0x29)
			nextHandler = &Handler_609BC0;
		if (nextHandler)
			thread->StoreMethodInformation(&Handler_5FF660, -1, nextHandler, node, (Scriptbaked*)GlobalScriptsArray[260]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x60B040: poll 0x618 then 0x619 on
	//  params[0x20] params[0x58] node (floats); poll618
	//  < poll619 (comiss jb) -> send -36 {0,0} to parent,
	//  Decrease; else install Handler_5FFC60 (next
	//  Handler_609DF0) via StoreMethodInformation,
	//  Decrease.
	static void State_60B040(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node20 = ParamNode(node, 0x20);
		Node* const target58 = ParamNode(node20, 0x58);
		float v618 = 0.0f, v619 = 0.0f;
		PollFloat_86A6A0(target58, 0x618, v618);
		PollFloat_86A6A0(target58, 0x619, v619);
		if (v618 < v619)
		{
			uint32_t buf[2] = { 0, 0 };
			SendScript_869E60(ParentNode(node), -36, buf);
		}
		else
		{
			thread->StoreMethodInformation(&Handler_5FFC60, -1, &Handler_609DF0, node, (Scriptbaked*)GlobalScriptsArray[260]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Handler native @0x609BC0 (thread handler):
	//  jump table @0x609D08, states 0..3. State 0: marker
	//  5 on parent, parent params[0x24] = 4; marker 0x12B
	//  on parent; dispatch 0x5E {Cache52C list elem by
	//  parent params[0x24] (modelled direct index, nested
	//  +3 offset modelled as index+3), -1} on parent,
	//  gate 1. Send -14 {0} to params[0x14] node, gate 2.
	//  Marker 0x11 on node, params[0x4C] = 0; reinstall
	//  self (next Handler_5FFC60), gate 3 -> pop. States
	//  1/2/3 are the gate-1/gate-2/gate-3 entries. Pop
	//  tail is plain PopFromCallstack.
	static void Handler_609BC0(ScriptThread* thread)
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
		Node* const parent = ParentNode(node);
		Node* const node14 = ParamNode(node, 0x14);
		if (state == 0)
		{
			if (parent)
				parent->_86B4B0(5);
			SetParamWord(parent, 0x24, 4);
			if (parent)
				parent->_86B4B0(0x12b);
			{
				//  Native nested list read (Cache52C struct
				//  chain, index = parent params[0x24] *
				//  scaleBad0 + 3*scale65 modelled direct).
				const int idx = (int)ParamWord(parent, 0x24) + 3;
				uint32_t buf[2] = { ListElemByType(65, ParamWord(CacheScriptNode, 0x52c), idx), 0xffffffff };
				if (parent)
					parent->_86A250(0x5e, buf);
			}
			if (!gate(1))
				return;
			goto Case12Send;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Case12Send;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Case2Tail;
		}
		//  state 3
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Case12Send:
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node14, -14, buf);
		}
		if (!gate(2))
			return;
	Case2Tail:
		if (node)
			node->_86B4B0(0x11);
		SetParamWord(node, 0x4c, 0);
		thread->StoreMethodInformation(&Handler_609BC0, -1, &Handler_5FFC60, node, (Scriptbaked*)GlobalScriptsArray[260]);
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == 1)
				return;
		}
		popTail();
	}

	//  Purpose: Handler native @0x600DE0 (thread handler):
	//  jump table @0x600DFFxx, states 0..6, 5 stack words.
	//  State 0 adjusts 5, slot0 = 0, marker 99 on
	//  params[0x14] node, its params[0x2B4] = 0; marker 0
	//  on params[0x18] node, its params[0x18] params
	//  [0x24] = 0, gate 1, send -22 to params[0x18] node,
	//  gate 2, dispatch 0x49 (null args) on params[0x18]
	//  node, gate 3. Marker 5 parent params[0x24] = 6;
	//  marker 300 on Cache530 node; dispatch 0x5E {Cache530
	//  list elem (index parent params[0x24] + 1 modelled),
	//  Cache1FC} on parent, gate 4, state 5 +
	//  SetSleepTime(-1.0f). States 5/6 gate 6 pop-only.
	//  Pop tail: stack -= 5, pop.
	static void Handler_600DE0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 5; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 6)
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
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node18 = ParamNode(node, 0x18);
		if (state == 0)
		{
			thread->AdjustStackSize(5);
			thread->CurrentLocalSlot(0) = 0;
			if (node14)
				node14->_86B4B0(99);
			SetParamWord(ParamNode(node14, 0x18), 0x2b4, 0);
			if (node18)
				node18->_86B4B0(0);
			SetParamWord(ParamNode(node18, 0x18), 0x24, 0);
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
			goto Case4Tail;
		}
		//  states 5/6
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(6);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Case1Body:
		SendScript_869E60(node18, -22, nullptr);
		if (!gate(2))
			return;
	Case2Body:
		if (node18)
			node18->_86A250(0x49, nullptr);
		if (!gate(3))
			return;
	Case3Body:
		if (parent)
			parent->_86B4B0(5);
		SetParamWord(parent, 0x24, 6);
		{
			Node* const cache530 = ParamNode(CacheScriptNode, 0x530);
			if (cache530)
				cache530->_86B4B0(300);
			uint32_t buf[2] = { ListElemByType(65, ParamWord(CacheScriptNode, 0x530), (int)ParamWord(parent, 0x24) + 1), ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(4))
			return;
	Case4Tail:
		thread->SetCurrentStackState(5);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: state @0x600B50: slot0 = 1, slots 1-3 =
	//  params[0x14] params[0x108..110] vec; store vec*0.4
	//  (marker 0x23 on params[0x14] node), restore vec
	//  (marker 0x23 again); Helper_5FD910; no bail ->
	//  marker 0x76 params[0x32C] = 1, marker 299 on
	//  Cache52C node, slot4 = Cache52C list elem (index
	//  parent params[0x24] + 1 modelled), Helper_5FD750
	//  (0x23) on params[0x14] node, dispatch 0x5E {slot4,
	//  -1} on parent, no bail -> send -14 {1} to parent;
	//  Decrease.
	static void State_600B50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node14 = ParamNode(node, 0x14);
		thread->CurrentLocalSlot(0) = 1;
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		slotF(1) = ParamFloat(ParamNode(node14, 0x18), 0x108);
		slotF(2) = ParamFloat(ParamNode(node14, 0x18), 0x10c);
		slotF(3) = ParamFloat(ParamNode(node14, 0x18), 0x110);
		if (node14)
			node14->_86B4B0(0x23);
		SetParamFloat(ParamNode(node14, 0x18), 0x108, slotF(1) * 0.4f);
		SetParamFloat(ParamNode(node14, 0x18), 0x10c, slotF(2) * 0.4f);
		SetParamFloat(ParamNode(node14, 0x18), 0x110, slotF(3) * 0.4f);
		if (node14)
			node14->_86B4B0(0x23);
		SetParamFloat(ParamNode(node14, 0x18), 0x108, slotF(1));
		SetParamFloat(ParamNode(node14, 0x18), 0x10c, slotF(2));
		SetParamFloat(ParamNode(node14, 0x18), 0x110, slotF(3));
		Helper_5FD910(thread);
		if (!thread->HasSavedCallStack())
		{
			if (node14)
				node14->_86B4B0(0x76);
			SetParamWord(ParamNode(node14, 0x18), 0x32c, 1);
			Node* const cache52c = ParamNode(CacheScriptNode, 0x52c);
			if (cache52c)
				cache52c->_86B4B0(299);
			thread->CurrentLocalSlot(4) = (int)ListElemByType(65, ParamWord(CacheScriptNode, 0x52c), (int)ParamWord(parent, 0x24) + 1);
			Helper_5FD750(node14, 0x23);
			uint32_t buf[2] = { (uint32_t)thread->CurrentLocalSlot(4), 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
			if (!thread->HasSavedCallStack())
			{
				uint32_t sbuf[1] = { 1 };
				SendScript_869E60(parent, -14, sbuf);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x601040: same shape as State_600B50
	//  plus, after the -14 send (no bail): marker 99 on
	//  params[0x14] node, its params[0x2B4] = 1; Decrease.
	static void State_601040(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node14 = ParamNode(node, 0x14);
		thread->CurrentLocalSlot(0) = 1;
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		slotF(1) = ParamFloat(ParamNode(node14, 0x18), 0x108);
		slotF(2) = ParamFloat(ParamNode(node14, 0x18), 0x10c);
		slotF(3) = ParamFloat(ParamNode(node14, 0x18), 0x110);
		if (node14)
			node14->_86B4B0(0x23);
		SetParamFloat(ParamNode(node14, 0x18), 0x108, slotF(1) * 0.4f);
		SetParamFloat(ParamNode(node14, 0x18), 0x10c, slotF(2) * 0.4f);
		SetParamFloat(ParamNode(node14, 0x18), 0x110, slotF(3) * 0.4f);
		if (node14)
			node14->_86B4B0(0x23);
		SetParamFloat(ParamNode(node14, 0x18), 0x108, slotF(1));
		SetParamFloat(ParamNode(node14, 0x18), 0x10c, slotF(2));
		SetParamFloat(ParamNode(node14, 0x18), 0x110, slotF(3));
		Helper_5FD910(thread);
		if (!thread->HasSavedCallStack())
		{
			if (node14)
				node14->_86B4B0(0x76);
			SetParamWord(ParamNode(node14, 0x18), 0x32c, 1);
			Node* const cache52c = ParamNode(CacheScriptNode, 0x52c);
			if (cache52c)
				cache52c->_86B4B0(299);
			thread->CurrentLocalSlot(4) = (int)ListElemByType(65, ParamWord(CacheScriptNode, 0x52c), (int)ParamWord(parent, 0x24) + 1);
			Helper_5FD750(node14, 0x23);
			uint32_t buf[2] = { (uint32_t)thread->CurrentLocalSlot(4), 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
			if (!thread->HasSavedCallStack())
			{
				uint32_t sbuf[1] = { 1 };
				SendScript_869E60(parent, -14, sbuf);
				if (!thread->HasSavedCallStack())
				{
					if (node14)
						node14->_86B4B0(99);
					SetParamWord(ParamNode(node14, 0x18), 0x2b4, 1);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x600880: params[0x20] params[0x14]
	//  != 7 && slot0 == 0: poll 0x294 on params[0x18] node
	//  == 2 && repoll == 3 -> slot0 untouched, Decrease;
	//  Cache274 tick delta vs params[0x34] > 0x1E ->
	//  zero vec into params[0x14] params[0x108..110]
	//  (marker 0x23); poll 0x619/0x618 on params[0x18]
	//  node: poll619 <= poll618 -> slot1 = params[0x14]
	//  params[0x258] word, CallPropertySetter(0x47, 0) on
	//  params[0x18] node; Helper_5FD910 (bail);
	//  params[0x2C] set -> CallPropertySetter(0x79,
	//  params[0x30] float) on params[0x18] node; marker
	//  0xC params[0x38] = 0; marker 299 on Cache52C node;
	//  slot2 = Cache52C elem (index parent params[0x24]
	//  + 3 modelled); slot2 set -> CallPropertySetter
	//  (0x79, 5.5f) on params[0x18] node, dispatch 0x5E
	//  {slot2, -1} on parent (bail); marker 0xB
	//  params[0x34] = Cache274 tick; params[0x48] set ->
	//  slot0 = 1; install Handler_5FFC60 (next
	//  Handler_5FFC60, GSA[260]); Decrease.
	static void State_600880(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		if (ParamWord(ParamNode(node20, 0x18), 0x14) != 7 && thread->CurrentLocalSlot(0) == 0)
		{
			uint32_t modeW = 0;
			PollWord_86A6A0(node18, 0x294, modeW);
			if (modeW == 2)
			{
				PollWord_86A6A0(node18, 0x294, modeW);
				if (modeW == 3)
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			const int32_t tickNow = (int32_t)ParamWord(ParamNode(CacheScriptNode, 0x274), 4);
			if (tickNow - (int32_t)ParamWord(node, 0x34) > 0x1e)
			{
				Vector4f zeroVec;
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				if (node14)
					node14->_86B4B0(0x23);
				SetParamFloat(ParamNode(node14, 0x18), 0x108, zeroVec.x);
				SetParamFloat(ParamNode(node14, 0x18), 0x10c, zeroVec.y);
				SetParamFloat(ParamNode(node14, 0x18), 0x110, zeroVec.z);
				float v619 = 0.0f, v618 = 0.0f;
				PollFloat_86A6A0(node18, 0x619, v619);
				PollFloat_86A6A0(node18, 0x618, v618);
				if (v619 <= v618)
				{
					thread->CurrentLocalSlot(1) = (int)ParamWord(ParamNode(node14, 0x18), 0x258);
					uint32_t zero = 0;
					if (node18)
						node18->CallPropertySetter(0x47, &zero);
				}
				Helper_5FD910(thread);
				if (!thread->HasSavedCallStack())
				{
					if (ParamWord(node, 0x2c) != 0)
					{
						float v30 = ParamFloat(node, 0x30);
						if (node18)
							node18->CallPropertySetter(0x79, &v30);
					}
					if (node)
						node->_86B4B0(0xc);
					SetParamWord(node, 0x38, 0);
					Node* const cache52c = ParamNode(CacheScriptNode, 0x52c);
					if (cache52c)
						cache52c->_86B4B0(299);
					thread->CurrentLocalSlot(2) = (int)ListElemByType(65, ParamWord(CacheScriptNode, 0x52c), (int)ParamWord(parent, 0x24) + 3);
					if (thread->CurrentLocalSlot(2) != 0)
					{
						float v55 = 5.5f;
						if (node18)
							node18->CallPropertySetter(0x79, &v55);
						uint32_t buf[2] = { (uint32_t)thread->CurrentLocalSlot(2), 0xffffffff };
						if (parent)
							parent->_86A250(0x5e, buf);
						if (!thread->HasSavedCallStack())
						{
							if (node)
								node->_86B4B0(0xb);
							SetParamWord(node, 0x34, ParamWord(ParamNode(CacheScriptNode, 0x274), 4));
							if (ParamWord(node, 0x48) != 0)
								thread->CurrentLocalSlot(0) = 1;
							thread->StoreMethodInformation(&Handler_5FFC60, -1, &Handler_5FFC60, node, (Scriptbaked*)GlobalScriptsArray[260]);
						}
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Handler native @0x6073D0 (thread handler):
	//  jump table @0x6076xx, states 0..8, 2 stack words.
	//  State 0 adjusts 2, slot0 = parent params[0xA8]
	//  word, slot1 = (parent params[0x6C] == 0x23);
	//  marker 0xF parent params[0x6C] = 0x23; slot1 set
	//  -> LAB_6075BF (state 5 + sleep 2.0f); else send
	//  -22 to params[0x18] node, gate 1, Helper_5FE340,
	//  gate 2, marker 300 on Cache530 node, dispatch 0x5E
	//  {Cache530 elem (index parent params[0x24] + 1
	//  modelled), Cache1FC} on parent, gate 3, send -14
	//  {0} to parent. LAB_607577 (state 4 gate 4):
	//  marker 1 params[0x18] params[0x28] = 0, marker
	//  0x1A parent params[0xA8] = 0. LAB_6075BF: state 5
	//  + SetSleepTime(2.0f). States 5/6 gate 6: send -30
	//  to params[0x20] params[0x70] node, gate 7 (state 7
	//  entry), marker 0x1A parent params[0xA8] = slot0,
	//  send -36 {0,0} to params[0x18] node, gate 8 ->
	//  pop. Pop tail: stack -= 2, pop.
	static void Handler_6073D0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 2; ++i)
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
		Node* const parent = ParentNode(node);
		Node* const node18 = ParamNode(node, 0x18);
		auto sleepTail = [&]() {
			thread->SetCurrentStackState(5);
			thread->SetSleepTime(2.0f, false);
		};
		if (state == 0)
		{
			thread->AdjustStackSize(2);
			thread->CurrentLocalSlot(0) = (int)ParamWord(parent, 0xa8);
			thread->CurrentLocalSlot(1) = (ParamWord(parent, 0x6c) == 0x23) ? 1 : 0;
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0x23);
			if (thread->CurrentLocalSlot(1) != 0)
			{
				sleepTail();
				return;
			}
			SendScript_869E60(node18, -22, nullptr);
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
			goto Lab7577;
		}
		if (state == 5 || state == 6)
		{
			if (!gate(6))
				return;
			goto Case56Body;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto Case7Body;
		}
		//  state 8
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
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5FE340(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(2))
			return;
	Case2Body:
		{
			Node* const cache530 = ParamNode(CacheScriptNode, 0x530);
			if (cache530)
				cache530->_86B4B0(300);
			uint32_t buf[2] = { ListElemByType(65, ParamWord(CacheScriptNode, 0x530), (int)ParamWord(parent, 0x24) + 1), ParamWord(CacheScriptNode, 0x1fc) };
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
	Lab7577:
		if (!gate(4))
			return;
		{
			Node* const node18_18 = ParamNode(node18, 0x18);
			if (node18)
				node18->_86B4B0(1);
			SetParamWord(node18_18, 0x28, 0);
		}
		if (parent)
			parent->_86B4B0(0x1a);
		SetParamWord(parent, 0xa8, 0);
		sleepTail();
		return;
	Case56Body:
		SendScript_869E60(ParamNode(ParamNode(node, 0x20), 0x70), -26, nullptr);
		if (!gate(7))
			return;
	Case7Body:
		if (parent)
			parent->_86B4B0(0x1a);
		SetParamWord(parent, 0xa8, (uint32_t)thread->CurrentLocalSlot(0));
		{
			uint32_t buf[2] = { 0, 0 };
			SendScript_869E60(node18, -36, buf);
		}
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(8);
			if (result == 1)
				return;
		}
		popTail();
	}


	//  Purpose: native @0x5FE340 (thread, unused): seat
	//  direction evaluator. Poll 0x64F vec on params[0x18]
	//  node, ConvertFromWorldSpace on it (bail check
	//  after first poll in native order: bail returns
	//  before second poll); poll 0x64F again, world pos
	//  diff normalized (x,y,0); ConvertDirectionToWorld
	//  Space on params[0x20] node; dot = dir . conv.
	//  Poll 0x1540 mode on params[0x18] node (mode 2 ->
	//  CallPropertySetter(0x1540, 0) on it; re-poll).
	//  Mode 0: dot < -0.8 -> result 6; dot <= 0.8 &&
	//  convPos.x > 0 -> result 1, marker 5 parent
	//  params[0x24] = result, return; dot <= 0.8 else ->
	//  result 3; dot > 0.8: Rand_number >= 0.3 -> result
	//  6 (marker, return), else result 0. Mode 1: dot >
	//  0.8 -> result 4 (marker, return); dot < -0.8 ->
	//  result 6; convPos.x > 0 -> result 5 (marker,
	//  return); else result 7. Other modes return.
	//  Common tail: marker 5 parent params[0x24] = result.
	static void Helper_5FE340(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		uint32_t pollBuf[4] = {};
		PollWords_869E80(node18, 0x64f, pollBuf);
		Vector4f convIn;
		convIn.x = *reinterpret_cast<float*>(&pollBuf[0]);
		convIn.y = *reinterpret_cast<float*>(&pollBuf[1]);
		convIn.z = *reinterpret_cast<float*>(&pollBuf[2]);
		convIn.a = *reinterpret_cast<float*>(&pollBuf[3]);
		Vector4f convOut;
		if (node18)
			node18->ConvertFromWorldSpace(convOut, convIn);
		if (thread->HasSavedCallStack())
			return;
		PollWords_869E80(node18, 0x64f, pollBuf);
		Vector4f wp;
		if (node)
			node->GetWorldPos(wp);
		const float diffX = *reinterpret_cast<float*>(&pollBuf[0]) - wp.x;
		const float diffY = *reinterpret_cast<float*>(&pollBuf[1]) - wp.y;
		float dirX = 0.0f, dirZ = 0.0f;
		if (diffX * diffX + diffY * diffY != 0.0f)
		{
			const float inv = 1.0f / sqrtf(diffX * diffX + diffY * diffY);
			dirX = diffX * inv;
			dirZ = diffY * inv;
		}
		float convDir[4] = { dirX, 0.0f, dirZ, 0.0f };
		if (node20)
			node20->ConvertDirectionToWorldSpaceV4((int*)convDir);
		const float dot = convDir[0] * dirX + convDir[2] * dirZ;
		if (thread->HasSavedCallStack())
			return;
		uint32_t modeW = 0;
		PollWord_86A6A0(node18, 0x1540, modeW);
		if (modeW == 2)
		{
			uint32_t zero = 0;
			if (node18)
				node18->CallPropertySetter(0x1540, &zero);
		}
		PollWord_86A6A0(node18, 0x1540, modeW);
		int result = 0;
		if (modeW == 0)
		{
			if (dot <= 0.8f)
			{
				if (dot < -0.8f)
					result = 6;
				else if (convOut.x > 0.0f)
					result = 1;
				else
					result = 3;
			}
			else
			{
				float randF = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&randF);
				if (randF >= 0.3f)
					result = 6;
				else
					result = 0;
			}
			if (result == 1 || result == 6)
			{
				if (parent)
					parent->_86B4B0(5);
				SetParamWord(parent, 0x24, (uint32_t)result);
				return;
			}
		}
		else
		{
			PollWord_86A6A0(node18, 0x1540, modeW);
			if (modeW != 1)
				return;
			if (dot > 0.8f)
				result = 4;
			else if (dot < -0.8f)
				result = 6;
			else if (convOut.x > 0.0f)
				result = 5;
			else
				result = 7;
			if (result == 4 || result == 5 || result == 6)
			{
				if (parent)
					parent->_86B4B0(5);
				SetParamWord(parent, 0x24, (uint32_t)result);
				return;
			}
		}
		if (parent)
			parent->_86B4B0(5);
		SetParamWord(parent, 0x24, (uint32_t)result);
	}
	//  Purpose: native @0x5FDBE0 (thread, unused): seat
	//  direction evaluator (variant of Helper_5FE340).
	//  Poll 0x64F vec on params[0x18] node, convert from
	//  world on it; poll again, world-pos diff normalized
	//  (x,y,0), ConvertDirectionToWorldSpace on
	//  params[0x20] node, dot = dir . conv (bails between
	//  stages). Poll 0x1540 mode on params[0x18] node:
	//  mode 0: dot > 0.8 -> result 0 (marker 5 parent
	//  params[0x24] = 0, marker 0x11 params[0x4C] = 0,
	//  return); dot < -0.8 -> result 2 (LAB_5FE216:
	//  marker 5 params[0x24] = 2, marker 0x11
	//  params[0x4C] = uVar3 (2), return); convPos.x > 0
	//  -> result 1 (marker 5, LAB_5FE1F1: marker 0x11
	//  params[0x4C] = 3, return); else result 3.
	//  Mode != 0: dot > 0.8 -> result 4 (LAB_5FE216 with
	//  uVar3 group from earlier (0 at that point));
	//  dot < -0.8 -> result 7 (marker 5, marker 0x11
	//  params[0x4C] = 2, return); convPos.x > 0: dot > 0
	//  -> result 5 (marker 5, marker 0x11 params[0x4C]
	//  = 0, return), else result 6 (marker 5,
	//  LAB_5FE1F1 params[0x4C] = 3); convPos.x <= 0:
	//  dot > 0 -> result 9 (LAB_5FE216), else result 8.
	//  Common tail: marker 5 params[0x24] = result,
	//  marker 0x11 params[0x4C] = 1.
	static void Helper_5FDBE0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		uint32_t pollBuf[4] = {};
		PollWords_869E80(node18, 0x64f, pollBuf);
		Vector4f convIn;
		convIn.x = *reinterpret_cast<float*>(&pollBuf[0]);
		convIn.y = *reinterpret_cast<float*>(&pollBuf[1]);
		convIn.z = *reinterpret_cast<float*>(&pollBuf[2]);
		convIn.a = *reinterpret_cast<float*>(&pollBuf[3]);
		Vector4f convOut;
		if (node18)
			node18->ConvertFromWorldSpace(convOut, convIn);
		if (thread->HasSavedCallStack())
			return;
		PollWords_869E80(node18, 0x64f, pollBuf);
		Vector4f wp;
		if (node)
			node->GetWorldPos(wp);
		const float diffX = *reinterpret_cast<float*>(&pollBuf[0]) - wp.x;
		const float diffY = *reinterpret_cast<float*>(&pollBuf[1]) - wp.y;
		float dirX = 0.0f, dirZ = 0.0f;
		if (diffX * diffX + diffY * diffY != 0.0f)
		{
			const float inv = 1.0f / sqrtf(diffX * diffX + diffY * diffY);
			dirX = diffX * inv;
			dirZ = diffY * inv;
		}
		float convDir[4] = { dirX, 0.0f, dirZ, 0.0f };
		if (node20)
			node20->ConvertDirectionToWorldSpaceV4((int*)convDir);
		//  Native dot: local_4 = dirX*convX + 0*convY + dirZ*convZ
		//  (buffer reshuffle in pseudocode); modelled direct.
		const float dot = dirX * convDir[0] + dirZ * convDir[2];
		if (thread->HasSavedCallStack())
			return;
		uint32_t modeW = 0;
		PollWord_86A6A0(node18, 0x1540, modeW);
		auto storeResult = [&](const int result, const int group) {
			if (parent)
				parent->_86B4B0(5);
			SetParamWord(parent, 0x24, (uint32_t)result);
			if (node)
				node->_86B4B0(0x11);
			SetParamWord(node, 0x4c, (uint32_t)group);
		};
		if (modeW == 0)
		{
			if (dot > 0.8f)
			{
				storeResult(0, 0);
				return;
			}
			if (dot < -0.8f)
			{
				storeResult(2, 2);
				return;
			}
			if (convOut.x > 0.0f)
			{
				storeResult(1, 3);
				return;
			}
			storeResult(3, 1);
			return;
		}
		if (dot > 0.8f)
		{
			storeResult(4, 0);
			return;
		}
		if (dot < -0.8f)
		{
			storeResult(7, 2);
			return;
		}
		if (convOut.x > 0.0f)
		{
			if (dot > 0.0f)
			{
				storeResult(5, 0);
				return;
			}
			storeResult(6, 3);
			return;
		}
		if (dot > 0.0f)
		{
			storeResult(9, 0);
			return;
		}
		storeResult(8, 1);
	}

	//  Purpose: Handler native @0x607790 (thread handler):
	//  jump table @0x6077BCxx, states 0..9, 15 stack
	//  words. State 0 adjusts 15; poll prop 0 on
	//  params[0x14] node > 0 -> marker 0xDC on node,
	//  TriggerGlobalScript 0xF7 {params[0x20]
	//  params[0x50] word} on that node, gate 1. Common:
	//  marker 4 on params[0x20] node, its params[0x20] = 1;
	//  marker 0x76 on params[0x14] node, its params
	//  [0x32C] = 1; params[0x20] params[0x70] set -> send
	//  -8 to it, gate 2, send -9 to it, gate 3. Slot14
	//  (0x38 bytes) = 0; marker 1 on params[0x14] node,
	//  its params[0x28] = 0; marker 0xF parent
	//  params[0x6C] = 0x28; send -22 to params[0x18]
	//  node, gate 4. Poll 0x619/0x618 on params[0x18]
	//  node: poll619 <= poll618 -> dispatch 0x49 (null)
	//  on params[0x18] node, gate 5. Helper_5FDBE0
	//  (CurrentScriptNode = node), gate 6, state 7 +
	//  PushToCallStack(Handler_5FEF40, GSA[260]).
	//  States 7/8 gate 8: reinstall self (next
	//  Handler_5FF660), gate 9 -> pop. Pop tail:
	//  stack -= 15, pop.
	static void Handler_607790(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 0xf; ++i)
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
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		float v619 = 0.0f, v618 = 0.0f;
		if (state == 0)
		{
			thread->AdjustStackSize(0xf);
			uint32_t pv = 0;
			PollWord_869E80(node14, 0, pv);
			if ((int)pv > 0)
			{
				if (node)
					node->_86B4B0(0xdc);
				uint32_t buf[1] = { ParamWord(ParamNode(node20, 0x18), 0x50) };
				Node* const target50 = ParamNode(node20, 0x50);
				if (target50)
					target50->TriggerGlobalScript(0xf7, buf);
				if (!gate(1))
					return;
			}
			goto CommonBlock;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto CommonBlock;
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
			goto Case6Tail;
		}
		if (state == 7 || state == 8)
		{
			if (!gate(8))
				return;
			goto Case78Body;
		}
		//  state 9
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(9);
			if (result == 1)
				return;
		}
		popTail();
		return;
	CommonBlock:
		if (node20)
			node20->_86B4B0(4);
		SetParamWord(ParamNode(node20, 0x18), 0x20, 1);
		if (node14)
			node14->_86B4B0(0x76);
		SetParamWord(ParamNode(node14, 0x18), 0x32c, 1);
		if (ParamWord(ParamNode(node20, 0x18), 0x70) != 0)
		{
			SendScript_869E60(ParamNode(node20, 0x70), -8, nullptr);
			if (!gate(2))
				return;
		Case2Body:
			SendScript_869E60(ParamNode(node20, 0x70), -9, nullptr);
			if (!gate(3))
				return;
		Case3Tail:
			(void)0;
		}
		thread->CurrentLocalSlot(14) = 0;
		if (node14)
			node14->_86B4B0(1);
		SetParamWord(ParamNode(node14, 0x18), 0x28, 0);
		if (parent)
			parent->_86B4B0(0xf);
		SetParamWord(parent, 0x6c, 0x28);
		SendScript_869E60(node18, -22, nullptr);
		if (!gate(4))
			return;
	Case4Body:
		{
			v619 = 0.0f; v618 = 0.0f;
			PollFloat_86A6A0(node18, 0x619, v619);
			PollFloat_86A6A0(node18, 0x618, v618);
			if (v619 <= v618)
			{
				if (node18)
					node18->_86A250(0x49, nullptr);
				if (!gate(5))
					return;
			Case5Tail:
				(void)0;
			}
		}
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5FDBE0(thread);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(6))
			return;
	Case6Tail:
		thread->SetCurrentStackState(7);
		thread->PushToCallStack(&Handler_5FEF40, 0, node, (Scriptbaked*)GlobalScriptsArray[260]);
		return;
	Case78Body:
		thread->StoreMethodInformation(&Handler_607790, -1, &Handler_5FF660, node, (Scriptbaked*)GlobalScriptsArray[260]);
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(9);
			if (result == 1)
				return;
		}
		popTail();
	}


	//  Purpose: Handler native @0x5FF0E0 (thread handler):
	//  jump table @0x5FF2D0, states 0..3, 1 stack word.
	//  State 0 adjusts 1, marker 0xC params[0x38] = 0,
	//  marker 299 on Cache52C node, slot0 = Cache52C list
	//  elem (index parent params[0x24], modelled direct),
	//  vec len*0.5 of params[0x14] params[0x108..110]
	//  rounded (@0x951640) + 3 -> params[0x24];
	//  Helper_5FD750(slot0 node, that value), marker 7 on
	//  node, dispatch 0x5E {slot0, -1} on parent, gate 1.
	//  Tail: parent AnimLayer SetBlendFinishedEvent
	//  (Cache params[0x208] float), state 2 +
	//  SetSleepTime(-1.0f). States 2/3 gate 3 pop-only.
	//  Pop tail: stack -= 1, pop.
	static void Handler_5FF0E0(ScriptThread* thread)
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
		Node* const node14 = ParamNode(node, 0x14);
		if (state == 0)
		{
			thread->AdjustStackSize(1);
			if (node)
				node->_86B4B0(0xc);
			SetParamWord(node, 0x38, 0);
			Node* const cache52c = ParamNode(CacheScriptNode, 0x52c);
			if (cache52c)
				cache52c->_86B4B0(299);
			thread->CurrentLocalSlot(0) = (int)ListElemByType(65, ParamWord(CacheScriptNode, 0x52c), (int)ParamWord(parent, 0x24));
			const float vx = ParamFloat(ParamNode(node14, 0x18), 0x108);
			const float vy = ParamFloat(ParamNode(node14, 0x18), 0x10c);
			const float vz = ParamFloat(ParamNode(node14, 0x18), 0x110);
			const float halfLen = sqrtf(vx * vx + vy * vy + vz * vz) * 0.5f;
			const int rounded = (int)std::lround((double)halfLen) + 3;
			SetParamWord(node, 0x24, (uint32_t)rounded);
			Helper_5FD750((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(0), rounded);
			if (node)
				node->_86B4B0(7);
			uint32_t buf[2] = { (uint32_t)thread->CurrentLocalSlot(0), 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
			if (!gate(1))
				return;
			goto Tail;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Tail;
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
	Tail:
		if (AnimLayer* const anim = AnimParent(node))
			anim->SetBlendFinishedEvent(ParamFloat(CacheScriptNode, 0x208));
		thread->SetCurrentStackState(2);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: Handler native @0x5FF660 (thread handler):
	//  jump table @0x5FFBDC, states 0..10, 8 stack words.
	//  State 0 adjusts 8, slots 3..6 = identity quat
	//  {0,0,0,1} (globals @0x9B70D4), marker 0xF
	//  params[0x44] = 0, marker 0x10 params[0x48] = 0,
	//  marker 0xDC on Cache3F0 node, TriggerScript
	//  (0x48, 0xFA, {params[0x20] params[0x50]}) on it,
	//  gate 1. Marker 0xE params[0x40] = params[0x20]
	//  params[0x10C] float; marker 0x38 params[0x20]
	//  params[0x10C] = 0; marker 0x39 params[0x110] = 0;
	//  marker 0xF parent params[0x6C] = 0xB. Slots 0..2 =
	//  params[0x14] params[0x1CC..1D4]; Helper_629AD0
	//  (CurrentScriptNode = Common) builds quat into
	//  slots 3..6, gate 2. Marker 0xDC on Cache3F0,
	//  world pos of params[0x20] node, TriggerGlobalScript
	//  0xF6 {wp, quat} on Cache3F0 node, gate 3.
	//  params[0x20] params[0x70] set -> send -10 to it,
	//  gate 4. Marker 0 on params[0x14] node, its
	//  params[0x24] = 0, gate 5, send -7 {0} to
	//  params[0x20] params[0x5C] node, gate 6. Marker
	//  0xC params[0x38] = 0, marker 299 on Cache52C node,
	//  dispatch 0x5E {Cache52C elem (index parent
	//  params[0x24] + 3 modelled), Cache1FC} on parent,
	//  gate 7, send -14 {0} to params[0x14] node, gate 8.
	//  Poll 0x619/0x618 on params[0x18] node: poll618 >=
	//  poll619 -> slot7 = params[0x14] params[0x258] node,
	//  CallPropertySetter(0x47, 0) on it; state 9 +
	//  SetSleepTime(-1.0f). States 9/10 gate 10 pop-only.
	//  Pop tail: stack -= 8, pop.
	static void Handler_5FF660(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 8; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 10)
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
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		Node* const cache3f0 = ParamNode(CacheScriptNode, 0x3f0);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		if (state == 0)
		{
			thread->AdjustStackSize(8);
			slotF(3) = 0.0f;
			slotF(4) = 0.0f;
			slotF(5) = 0.0f;
			slotF(6) = 1.0f;
			if (node)
				node->_86B4B0(0xf);
			SetParamWord(node, 0x44, 0);
			if (node)
				node->_86B4B0(0x10);
			SetParamWord(node, 0x48, 0);
			if (cache3f0)
				cache3f0->_86B4B0(0xdc);
			{
				uint32_t buf[1] = { ParamWord(ParamNode(node20, 0x18), 0x50) };
				if (cache3f0)
					cache3f0->TriggerScript(0x48, 0xfa, (const uint8_t*)buf);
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
			goto Case4Tail;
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
			goto Case8Tail;
		}
		//  states 9/10
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(10);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Case1Body:
		if (node)
			node->_86B4B0(0xe);
		SetParamFloat(node, 0x40, ParamFloat(ParamNode(node20, 0x18), 0x10c));
		if (node20)
			node20->_86B4B0(0x38);
		SetParamFloat(ParamNode(node20, 0x18), 0x10c, 0.0f);
		if (node20)
			node20->_86B4B0(0x39);
		SetParamFloat(ParamNode(node20, 0x18), 0x110, 0.0f);
		if (parent)
			parent->_86B4B0(0xf);
		SetParamWord(parent, 0x6c, 0xb);
		{
			float buf[7] = { 0.0f, 0.0f, 0.0f, 0.0f,
				ParamFloat(ParamNode(node14, 0x18), 0x1cc),
				ParamFloat(ParamNode(node14, 0x18), 0x1d0),
				ParamFloat(ParamNode(node14, 0x18), 0x1d4) };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629AD0(thread, buf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			thread->CurrentLocalSlot(0) = (int)ParamWord(ParamNode(node14, 0x18), 0x1cc);
			thread->CurrentLocalSlot(1) = (int)ParamWord(ParamNode(node14, 0x18), 0x1d0);
			thread->CurrentLocalSlot(2) = (int)ParamWord(ParamNode(node14, 0x18), 0x1d4);
			slotF(3) = buf[0];
			slotF(4) = buf[1];
			slotF(5) = buf[2];
			slotF(6) = buf[3];
		}
		if (!gate(2))
			return;
	Case2Body:
		if (cache3f0)
			cache3f0->_86B4B0(0xdc);
		{
			Vector4f wp;
			if (node20)
				node20->GetWorldPos(wp);
			uint32_t buf[7];
			buf[0] = (uint32_t)wp.x;
			buf[1] = (uint32_t)wp.y;
			buf[2] = (uint32_t)wp.z;
			buf[3] = (uint32_t)thread->CurrentLocalSlot(3);
			buf[4] = (uint32_t)thread->CurrentLocalSlot(4);
			buf[5] = (uint32_t)thread->CurrentLocalSlot(5);
			buf[6] = (uint32_t)thread->CurrentLocalSlot(6);
			if (cache3f0)
				cache3f0->TriggerGlobalScript(0xf6, buf);
		}
		if (!gate(3))
			return;
	Case3Body:
		if (ParamWord(ParamNode(node20, 0x18), 0x70) != 0)
		{
			SendScript_869E60(ParamNode(node20, 0x70), -10, nullptr);
			if (!gate(4))
				return;
		}
	Case4Tail:
		if (node14)
			node14->_86B4B0(0);
		SetParamWord(ParamNode(node14, 0x18), 0x24, 0);
		if (!gate(5))
			return;
	Case5Body:
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node20, 0x5c), -7, buf);
		}
		if (!gate(6))
			return;
	Case6Body:
		if (node)
			node->_86B4B0(0xc);
		SetParamWord(node, 0x38, 0);
		{
			Node* const cache52c = ParamNode(CacheScriptNode, 0x52c);
			if (cache52c)
				cache52c->_86B4B0(299);
			uint32_t buf[2] = { ListElemByType(65, ParamWord(CacheScriptNode, 0x52c), (int)ParamWord(parent, 0x24) + 3), ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(7))
			return;
	Case7Body:
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node14, -14, buf);
		}
		if (!gate(8))
			return;
	Case8Tail:
		{
			float v619 = 0.0f, v618 = 0.0f;
			PollFloat_86A6A0(node18, 0x619, v619);
			PollFloat_86A6A0(node18, 0x618, v618);
			if (v618 >= v619)
			{
				thread->CurrentLocalSlot(7) = (int)ParamWord(ParamNode(node14, 0x18), 0x258);
				uint32_t zero = 0;
				Node* const target258 = ParamNode(node14, 0x258);
				if (target258)
					target258->CallPropertySetter(0x47, &zero);
			}
		}
		thread->SetCurrentStackState(9);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: Handler native @0x5FFC60 (thread handler):
	//  jump table @0x600770, states 0..0x11, 8 stack
	//  words. State 0 adjusts 8, slot0 = 0,
	//  Helper_62E140 (Common current) on params[0x14]
	//  params[0x344] word, gate 1, send -16 to
	//  params[0x14] node, gate 2. Marker 0x38 on
	//  params[0x20] node params[0x10C] = 0; marker 0x39
	//  params[0x110] = 0; marker 0xF parent
	//  params[0x6C] = 0x29; slot3 = 0, send -3 to parent,
	//  gate 3. Marker 0x1A parent params[0xA8] = 0;
	//  marker 0x19 parent params[0xA4] = 0.0f;
	//  params[0x20] word != Common params[0x84] -> state
	//  4 + SetSleepTime(0.3f). Else slot4 = 2 +
	//  StoreMethodInformation(self, -1, Handler_5FF660,
	//  node, GSA[260]) when params[0x48] set, gate 6.
	//  States 7/8 gate 8: poll 0x154E on params[0x18]
	//  node > 0 or params[0x20] params[0x24] clear ->
	//  distance tail; else send -8 to params[0x20] node
	//  (buffer word2 = that params[0x24] word), slot3 =
	//  buffer word0, gate 9. Slot3 clear: HasPropertyId
	//  (Cache params[0xCC]) on params[0x20] params[0x38]
	//  node and poll prop 0 on it in {1,2,6,9} -> poll
	//  0x618 on params[0x20] params[0x58] node + 6.0 set
	//  back; slot5 = params[0x20] word (or its
	//  params[0x24] word when set); ratio 1 - poll618/
	//  poll619 on the 0x58 node; TriggerGlobalScript
	//  0x225 {slot5, ratio} on Cache params[0x264]
	//  params[0x34] node, gate 10. Poll0x619 <= poll0x618
	//  on the 0x58 node -> send -2 {1.0f, node20, node20,
	//  params[0x68] params[0x254], zero vec, world pos
	//  of node20, 1} to node20, gate 0xB. Distance tail:
	//  world-pos diff node20 vs Common params[0x84]
	//  node length2 < 6.0 -> slot3 = 0. Slot3 clear and
	//  node20 != Common params[0x84] -> state 7 +
	//  SetSleepTime(0.2f). Slot4 = params[0x14]
	//  params[0x258] word; CallPropertySetter(0x47,
	//  int-sum of Common params[0xBC..D4]) on it.
	//  Params[0x4C] == 0: dispatch 0x5E {Cache[0x71C],
	//  Cache[0x1FC]} on parent, gate 0xC; in {1,2,3}:
	//  dispatch {Cache[0x720], Cache[0x1FC]}, gate 0xD.
	//  Marker 0xB params[0x34] = Cache274 tick; slot6 =
	//  0.8f, slot7 = params[0x40] * 1.25f. States
	//  0xE/0xF gate 0xF: slot6 -= TimePassed, advance
	//  params[0x20] params[0x10C] by slot7 * TimePassed
	//  (markers 0x38/0x39). Timer <= 0: marker-copy
	//  params[0x40] into params[0x10C]/[0x110], state
	//  0x10 + SetSleepTime(-1.0f); else state 0xE +
	//  frame-wait. States 0x10/0x11 gate 0x11 pop-only.
	//  Pop tail: stack -= 8, pop.
	static void Handler_5FFC60(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 8; ++i)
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
		Node* const parent = ParentNode(node);
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		Node* const node20Params = ParamNode(node20, 0x18);
		Node* const node58 = ParamNode(node20, 0x58);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		if (state == 0)
		{
			thread->AdjustStackSize(8);
			thread->CurrentLocalSlot(0) = 0;
			{
				int slotWord = (int)ParamWord(ParamNode(node14, 0x18), 0x344);
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slotWord);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			}
			if (!gate(1))
				return;
			goto Case1Send;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Case1Send;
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
		if (state == 4 || state == 5)
		{
			if (!gate(5))
				return;
			goto LabE94;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto Lab403;
		}
		if (state == 7 || state == 8)
		{
			if (!gate(8))
				return;
			goto Case78Body;
		}
		if (state == 9)
		{
			//  Gate 9 is re-checked after the send below;
			//  the native state-9 entry jumps straight
			//  to the gate-9 test at its body.
			if (!gate(9))
				return;
			goto Case9Body;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			goto CaseABody;
		}
		if (state == 11)
		{
			if (!gate(11))
				return;
			goto DistanceTail;
		}
		if (state == 12)
		{
			if (!gate(12))
				return;
			goto MarkerBTail;
		}
		if (state == 13)
		{
			if (!gate(13))
				return;
			goto MarkerBTail;
		}
		if (state == 14 || state == 15)
		{
			if (!gate(15))
				return;
			goto Case1415Body;
		}
		//  states 16/17
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x11);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Case1Send:
		SendScript_869E60(node14, -16, nullptr);
		if (!gate(2))
			return;
	Case2Body:
		if (node20)
			node20->_86B4B0(0x38);
		SetParamFloat(node20Params, 0x10c, 0.0f);
		if (node20)
			node20->_86B4B0(0x39);
		SetParamFloat(node20Params, 0x110, 0.0f);
		if (parent)
			parent->_86B4B0(0xf);
		SetParamWord(parent, 0x6c, 0x29);
		thread->CurrentLocalSlot(3) = 0;
		SendScript_869E60(parent, -3, nullptr);
		if (!gate(3))
			return;
	Case3Body:
		if (parent)
			parent->_86B4B0(0x1a);
		SetParamWord(parent, 0xa8, 0);
		if (parent)
			parent->_86B4B0(0x19);
		SetParamFloat(parent, 0xa4, 0.0f);
		if (ParamWord(node, 0x20) != ParamWord(CommonScriptNode, 0x84))
		{
			thread->SetCurrentStackState(4);
			thread->SetSleepTime(0.3f, false);
			return;
		}
	LabE94:
		if (ParamWord(node, 0x48) != 0)
		{
			thread->CurrentLocalSlot(4) = 2;
			thread->StoreMethodInformation(&Handler_5FFC60, -1, &Handler_5FF660, node, (Scriptbaked*)GlobalScriptsArray[260]);
			if (!gate(6))
				return;
		}
		goto Lab403;
	Case78Body:
		{
			float v154e = 0.0f;
			PollFloat_86A6A0(node18, 0x154e, v154e);
			if (v154e > 0.0f || ParamWord(node20Params, 0x24) == 0)
				goto DistanceTail;
			uint32_t buf[3] = { 0, 0, ParamWord(node20Params, 0x24) };
			SendScript_869E60(node20, -8, buf);
			thread->CurrentLocalSlot(3) = (int)buf[0];
			if (!gate(9))
				return;
		}
	Case9Body:
		if (thread->CurrentLocalSlot(3) == 0)
		{
			Node* const node38 = ParamNode(node20, 0x38);
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
			if (node38)
				node38->HasPropertyId(ga);
			if (ga[0] != 0)
			{
				bool match = false;
				for (const uint32_t want : { 1u, 2u, 6u, 9u })
				{
					uint32_t pv = 0;
					PollWord_869E80(node38, 0, pv);
					if (pv == want)
					{
						match = true;
						break;
					}
				}
				if (match)
				{
					float v618 = 0.0f;
					PollFloat_86A6A0(node58, 0x618, v618);
					v618 += 6.0f;
					if (node58)
						node58->CallPropertySetter(0x618, &v618);
					thread->CurrentLocalSlot(5) = (int)ParamWord(node, 0x20);
					if (ParamWord(node20Params, 0x24) != 0)
						thread->CurrentLocalSlot(5) = (int)ParamWord(node20Params, 0x24);
					float f618 = 0.0f, f619 = 0.0f;
					PollFloat_86A6A0(node58, 0x618, f618);
					PollFloat_86A6A0(node58, 0x619, f619);
					const float ratio = 1.0f - f618 / f619;
					uint32_t tbuf[2] = { (uint32_t)thread->CurrentLocalSlot(5), 0 };
					std::memcpy(&tbuf[1], &ratio, sizeof(ratio));
					Node* const target225 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x34);
					if (target225)
						target225->TriggerGlobalScript(0x225, tbuf);
					if (!gate(10))
						return;
					goto CaseABody;
				}
			}
		}
		goto DistanceTail;
	CaseABody:
		{
			float v619 = 0.0f, v618 = 0.0f;
			PollFloat_86A6A0(node58, 0x619, v619);
			PollFloat_86A6A0(node58, 0x618, v618);
			if (v619 <= v618)
			{
				Vector4f zeroVec;
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				Vector4f wp;
				if (node20)
					node20->GetWorldPos(wp);
				uint32_t buf[11];
				buf[0] = 0x3f800000;
				buf[1] = ParamWord(node, 0x20);
				buf[2] = ParamWord(node, 0x20);
				buf[3] = ParamWord(ParamNode(node20, 0x68), 0x254);
				buf[4] = (uint32_t)zeroVec.x;
				buf[5] = (uint32_t)zeroVec.y;
				buf[6] = (uint32_t)zeroVec.z;
				buf[7] = (uint32_t)wp.x;
				buf[8] = (uint32_t)wp.y;
				buf[9] = (uint32_t)wp.z;
				buf[10] = 1;
				SendScript_869E60(node20, -2, buf);
				if (!gate(11))
					return;
			}
		}
	DistanceTail:
		{
			Vector4f wp20, wpCommon;
			if (node20)
				node20->GetWorldPos(wp20);
			Node* const common84 = ParamNode(CommonScriptNode, 0x84);
			if (common84)
				common84->GetWorldPos(wpCommon);
			const float dx = wp20.x - wpCommon.x;
			const float dy = wp20.y - wpCommon.y;
			const float dz = wp20.z - wpCommon.z;
			if (dx * dx + dy * dy + dz * dz < 6.0f)
				thread->CurrentLocalSlot(3) = 0;
		}
	Lab403:
		if (thread->CurrentLocalSlot(3) == 0 && ParamWord(node, 0x20) != ParamWord(CommonScriptNode, 0x84))
		{
			thread->SetCurrentStackState(7);
			thread->SetSleepTime(0.2f, false);
			return;
		}
		thread->CurrentLocalSlot(4) = (int)ParamWord(ParamNode(node14, 0x18), 0x258);
		{
			uint32_t sum = ParamWord(CommonScriptNode, 0xbc) + ParamWord(CommonScriptNode, 0xc0)
				+ ParamWord(CommonScriptNode, 0xc4) + ParamWord(CommonScriptNode, 0xd4);
			Node* const target258 = ParamNode(node14, 0x258);
			if (target258)
				target258->CallPropertySetter(0x47, &sum);
		}
		if (ParamWord(node, 0x4c) == 0)
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x71c), ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x5e, buf);
			if (!gate(12))
				return;
		}
		else if (ParamWord(node, 0x4c) == 1 || ParamWord(node, 0x4c) == 2 || ParamWord(node, 0x4c) == 3)
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x720), ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x5e, buf);
			if (!gate(13))
				return;
		}
	MarkerBTail:
		if (node)
			node->_86B4B0(0xb);
		SetParamWord(node, 0x34, ParamWord(ParamNode(CacheScriptNode, 0x274), 4));
		slotF(6) = 0.8f;
		slotF(7) = ParamFloat(node, 0x40) * 1.25f;
		goto TimerCheck;
	Case1415Body:
		slotF(6) -= Scene::TimePassed;
		{
			float nv = ParamFloat(node20Params, 0x10c) + slotF(7) * Scene::TimePassed;
			if (node20)
				node20->_86B4B0(0x38);
			SetParamFloat(node20Params, 0x10c, nv);
			nv = ParamFloat(node20Params, 0x10c);
			if (node20)
				node20->_86B4B0(0x39);
			SetParamFloat(node20Params, 0x110, nv);
		}
	TimerCheck:
		if (slotF(6) <= 0.0f)
		{
			float nv = ParamFloat(node, 0x40);
			if (node20)
				node20->_86B4B0(0x38);
			SetParamFloat(node20Params, 0x10c, nv);
			nv = ParamFloat(node20Params, 0x10c);
			if (node20)
				node20->_86B4B0(0x39);
			SetParamFloat(node20Params, 0x110, nv);
			thread->SetCurrentStackState(0x10);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		thread->SetCurrentStackState(0xe);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Purpose: Handler native @0x609DF0 (thread handler):
	//  jump table @0x60AAA0, states 0..0x10, 15 stack
	//  words. State 0 adjusts 15, slot0 = 0,
	//  Helper_5FEAF0 (CurrentScriptNode = node) -> out;
	//  out set -> marker 0xD params[0x3C] = 1,
	//  StoreMethodInformation(self, -1, Handler_600DE0,
	//  node, GSA[260]), gate 1. Marker 0xE params[0x40]
	//  = params[0x20] params[0x10C] float; params[0x20]
	//  params[0x70] set -> send -8 to it, gate 2; send
	//  -9 to it, gate 3. Slot5 = params[0x20]
	//  params[0x68] params[0x258] word,
	//  CallPropertySetter(0x47, 0.0f) on it; marker 0 on
	//  params[0x14] node, its params[0x24] = 0, gate 4,
	//  send -22 to params[0x18] node, gate 5, dispatch
	//  0x49 (null) on params[0x18] node, gate 6. Poll
	//  0x64F on params[0x18] node, ConvertFromWorldSpace
	//  on params[0x20] node -> slots 6..8, gate 7. Poll
	//  0x64F again, world pos of params[0x14] node,
	//  slots 9..11 = diff (x,y,z), gate 8: normalize
	//  slots 9..11 in place; GetInVector on normalized
	//  dir; ConvertDirectionToWorldSpace on params[0x20]
	//  node over poll vec; slot12 dot = conv . slots
	//  9..11, gate 9. Poll 0x1540 on params[0x18] node:
	//  mode 0: dot > 0.8 -> result 0; dot < -0.8 ->
	//  result 2; slot6.x > 0 -> result 1 else 3.
	//  Mode 1 (re-poll): dot > 0.8 -> 4; dot < -0.8 ->
	//  6; slot6.x > 0 -> 5 else 7. Mode 2 (re-poll):
	//  slot6.x > 0 -> 8 else 9. Marker 5 parent
	//  params[0x24] = result when set. Marker 0xC
	//  params[0x38] = 1; marker 99 on params[0x14] node
	//  params[0x2B4] = 0.0f; marker 300 on Cache530
	//  node; dispatch 0x5E {Cache530 elem (index parent
	//  params[0x24], modelled), Cache1FC} on parent,
	//  gate 10, send -14 {0} to params[0x18] node, gate
	//  11. Slot13 = 0.8f, slot14 = -params[0x20]
	//  params[0x10C] * 1.25f. States 0xC/0xD gate 0xD:
	//  slot13 -= TimePassed, advance params[0x10C] by
	//  slot14 * TimePassed (markers 0x38/0x39). Timer
	//  > 0 -> state 0xC + frame-wait; else zero
	//  params[0x10C]/[0x110] (markers), params[0x70]
	//  set -> send -10 to it, gate 0xE; state 0xF +
	//  SetSleepTime(-1.0f). States 0xF/0x10 gate 0x10
	//  pop-only. Pop tail: stack -= 15, pop.
	static void Handler_609DF0(ScriptThread* thread)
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
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		float pollDir[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		if (state == 0)
		{
			thread->AdjustStackSize(0xf);
			thread->CurrentLocalSlot(0) = 0;
			uint32_t outW = 0;
			{
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = node;
				Helper_5FEAF0(thread, &outW);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			}
			if (outW != 0)
			{
				if (node)
					node->_86B4B0(0xd);
				SetParamWord(node, 0x3c, 1);
				thread->StoreMethodInformation(&Handler_609DF0, -1, &Handler_600DE0, node, (Scriptbaked*)GlobalScriptsArray[260]);
			}
			if (!gate(1))
				return;
			goto Common1;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Common1;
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
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto Lab20f;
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
			goto Case11Tail;
		}
		if (state == 12 || state == 13)
		{
			if (!gate(13))
				return;
			goto CaseCD;
		}
		if (state == 14)
		{
			if (!gate(14))
				return;
			goto Case14Tail;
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
	Common1:
		if (node)
			node->_86B4B0(0xe);
		SetParamFloat(node, 0x40, ParamFloat(ParamNode(node20, 0x18), 0x10c));
		if (ParamWord(ParamNode(node20, 0x18), 0x70) != 0)
		{
			SendScript_869E60(ParamNode(node20, 0x70), -8, nullptr);
			if (!gate(2))
				return;
		}
	Case2Body:
		SendScript_869E60(ParamNode(node20, 0x70), -9, nullptr);
		if (!gate(3))
			return;
	Case3Body:
		thread->CurrentLocalSlot(5) = (int)ParamWord(ParamNode(ParamNode(node20, 0x68), 0x18), 0x258);
		{
			float zeroF = 0.0f;
			Node* const target258 = ParamNode(ParamNode(node20, 0x68), 0x258);
			if (target258)
				target258->CallPropertySetter(0x47, &zeroF);
		}
		if (node14)
			node14->_86B4B0(0);
		SetParamWord(ParamNode(node14, 0x18), 0x24, 0);
		if (!gate(4))
			return;
	Case4Body:
		SendScript_869E60(node18, -22, nullptr);
		if (!gate(5))
			return;
	Case5Body:
		if (node18)
			node18->_86A250(0x49, nullptr);
		if (!gate(6))
			return;
	Case6Body:
		{
			uint32_t pollBuf[4] = {};
			PollWords_869E80(node18, 0x64f, pollBuf);
			Vector4f convIn;
			convIn.x = *reinterpret_cast<float*>(&pollBuf[0]);
			convIn.y = *reinterpret_cast<float*>(&pollBuf[1]);
			convIn.z = *reinterpret_cast<float*>(&pollBuf[2]);
			convIn.a = *reinterpret_cast<float*>(&pollBuf[3]);
			Vector4f convOut;
			if (node20)
				node20->ConvertFromWorldSpace(convOut, convIn);
			slotF(6) = convOut.x;
			slotF(7) = convOut.y;
			slotF(8) = convOut.z;
		}
		if (!gate(7))
			return;
	Case7Body:
		{
			uint32_t pollBuf[4] = {};
			PollWords_869E80(node18, 0x64f, pollBuf);
			Vector4f wp;
			if (node14)
				node14->GetWorldPos(wp);
			slotF(9) = *reinterpret_cast<float*>(&pollBuf[0]) - wp.x;
			slotF(10) = *reinterpret_cast<float*>(&pollBuf[1]) - wp.y;
			slotF(11) = *reinterpret_cast<float*>(&pollBuf[2]) - wp.z;
			pollDir[0] = *reinterpret_cast<float*>(&pollBuf[0]);
			pollDir[1] = *reinterpret_cast<float*>(&pollBuf[1]);
			pollDir[2] = *reinterpret_cast<float*>(&pollBuf[2]);
			pollDir[3] = *reinterpret_cast<float*>(&pollBuf[3]);
		}
		if (!gate(8))
			return;
	Lab20f:
		{
			float dx = slotF(9), dy = slotF(10), dz = slotF(11);
			const float len2 = dx * dx + dy * dy + dz * dz;
			if (len2 != 0.0f)
			{
				const float inv = 1.0f / sqrtf(len2);
				dx *= inv;
				dy *= inv;
				dz *= inv;
			}
			slotF(9) = dx;
			slotF(10) = dy;
			slotF(11) = dz;
			Vector4f inVec(dx, dy, dz, 0.0f);
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			float convDir[4] = { pollDir[0], pollDir[1], pollDir[2], pollDir[3] };
			if (node20)
				node20->ConvertDirectionToWorldSpaceV4((int*)convDir);
			slotF(12) = convDir[0] * dx + convDir[1] * dy + convDir[2] * dz;
		}
		if (!gate(9))
			return;
	Case9Body:
		{
			const float dot = slotF(12);
			const float convX = slotF(6);
			int result = -1;
			uint32_t modeW = 0;
			PollWord_86A6A0(node18, 0x1540, modeW);
			if (modeW == 0)
			{
				if (dot > 0.8f)
					result = 0;
				else if (dot < -0.8f)
					result = 2;
				else
					result = (convX > 0.0f) ? 1 : 3;
			}
			else
			{
				PollWord_86A6A0(node18, 0x1540, modeW);
				if (modeW == 1)
				{
					if (dot > 0.8f)
						result = 4;
					else if (dot < -0.8f)
						result = 6;
					else
						result = (convX > 0.0f) ? 5 : 7;
				}
				else
				{
					PollWord_86A6A0(node18, 0x1540, modeW);
					if (modeW == 2)
						result = (convX > 0.0f) ? 8 : 9;
				}
			}
			if (result >= 0)
			{
				if (parent)
					parent->_86B4B0(5);
				SetParamWord(parent, 0x24, (uint32_t)result);
			}
		}
		if (node)
			node->_86B4B0(0xc);
		SetParamWord(node, 0x38, 1);
		if (node14)
			node14->_86B4B0(99);
		SetParamFloat(ParamNode(node14, 0x18), 0x2b4, 0.0f);
		{
			Node* const cache530 = ParamNode(CacheScriptNode, 0x530);
			if (cache530)
				cache530->_86B4B0(300);
			uint32_t buf[2] = { ListElemByType(65, ParamWord(CacheScriptNode, 0x530), (int)ParamWord(parent, 0x24)), ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(10))
			return;
	Case10Body:
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node14, -14, buf);
		}
		if (!gate(11))
			return;
	Case11Tail:
		slotF(13) = 0.8f;
		slotF(14) = -ParamFloat(ParamNode(node20, 0x18), 0x10c) * 1.25f;
		goto Lab98c;
	CaseCD:
		slotF(13) -= Scene::TimePassed;
		{
			float nv = ParamFloat(ParamNode(node20, 0x18), 0x10c) + slotF(14) * Scene::TimePassed;
			if (node20)
				node20->_86B4B0(0x38);
			SetParamFloat(ParamNode(node20, 0x18), 0x10c, nv);
			nv = ParamFloat(ParamNode(node20, 0x18), 0x10c);
			if (node20)
				node20->_86B4B0(0x39);
			SetParamFloat(ParamNode(node20, 0x18), 0x110, nv);
		}
	Lab98c:
		if (slotF(13) > 0.0f)
		{
			thread->SetCurrentStackState(0xc);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
		if (node20)
			node20->_86B4B0(0x38);
		SetParamFloat(ParamNode(node20, 0x18), 0x10c, 0.0f);
		{
			float nv = ParamFloat(ParamNode(node20, 0x18), 0x10c);
			if (node20)
				node20->_86B4B0(0x39);
			SetParamFloat(ParamNode(node20, 0x18), 0x110, nv);
		}
		if (ParamWord(ParamNode(node20, 0x18), 0x70) != 0)
		{
			SendScript_869E60(ParamNode(node20, 0x70), -10, nullptr);
			if (!gate(14))
				return;
		}
	Case14Tail:
		thread->SetCurrentStackState(0xf);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: state @0x607BB0: params[0x14] params
	//  [0x38] word not Common params[0x84] and not
	//  params[0x44]: slots 0..2 = normalized (params
	//  [0x120], params[0x124] + 5, params[0x128]) of
	//  params[0x14] params; marker 0xF6 on Cache458
	//  node; poll 0x191 on it -> slots 3..5 = dir *
	//  poll * 10; slots 6..8 = params[0x3C],
	//  params[0x40] + 0.5, params[0x44] of params[0x14]
	//  params. Poll prop 0 on Cache398 node > 0:
	//  HasPropertyId(Cache params[0xCC]) on the
	//  params[0x38] node of params[0x14] params set ->
	//  poll prop 0 on it == 0 and poll prop 1 != 8 ->
	//  marker 0xDC on Cache3F0 node, Helper_629AD0
	//  (Common current) builds quat from slots 0..2,
	//  GetOrient on params[0x20] node over the quat
	//  buffer, rotate by cos/sin(0.15707964), then
	//  TriggerGlobalScript 0xF6 {slots 6..8, rotated}
	//  on Cache3F0 node; bail to Decrease when saved.
	//  HasPropertyId(Cache params[0x124]) on the 0x38
	//  node clear -> TriggerGlobalScript 0xD7 {200.0f,
	//  node20, node20, params[0x54] float, slots 3..8,
	//  1} on the 0x38 node; bail likewise. Slot9 = 1;
	//  HasPropertyId(Cache[0xCC]) set and poll prop 0
	//  on the 0x38 node == 0 -> slot9 = 0; length of
	//  params[0x114..11C] vec < 1 -> slot9 = 0. Slot9
	//  set: slot10 = 0.02f, slots 11..13 = that vec
	//  adjusted by -(vec . params[0x48..50] vec) *
	//  (slot10 + 1) along params[0x48] vec; marker
	//  0x23 on params[0x14] node, its params[0x108..]
	//  = slots 11..13; CallPropertySetter(0x64F,
	//  params[0x3C..44] vec) on params[0x18] node;
	//  Helper_5FDBE0 (CurrentScriptNode = node); no
	//  saved callstack -> StoreMethodInformation
	//  (Handler_607790, 0, Handler_5FF0E0, node,
	//  GSA[260]). Decrease.
	static void State_607BB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node14Params = ParamNode(node14, 0x18);
		Node* const node38 = ParamNode(node14, 0x38);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		const uint32_t word38 = ParamWord(node14Params, 0x38);
		if (word38 != ParamWord(CommonScriptNode, 0x84) && word38 != ParamWord(node, 0x44))
		{
			float dx = ParamFloat(node14Params, 0x120);
			float dy = ParamFloat(node14Params, 0x124) + 5.0f;
			float dz = ParamFloat(node14Params, 0x128);
			if (dx * dx + dy * dy + dz * dz != 0.0f)
			{
				const float inv = 1.0f / sqrtf(dx * dx + dy * dy + dz * dz);
				dx *= inv;
				dy *= inv;
				dz *= inv;
			}
			slotF(0) = dx;
			slotF(1) = dy;
			slotF(2) = dz;
			Node* const cache458 = ParamNode(CacheScriptNode, 0x458);
			float poll191 = 0.0f;
			PollFloat_86A6A0(cache458, 0x191, poll191);
			slotF(3) = dx * poll191 * 10.0f;
			slotF(4) = dy * poll191 * 10.0f;
			slotF(5) = dz * poll191 * 10.0f;
			slotF(6) = ParamFloat(node14Params, 0x3c);
			slotF(7) = ParamFloat(node14Params, 0x40) + 0.5f;
			slotF(8) = ParamFloat(node14Params, 0x44);
			if (cache458)
				cache458->_86B4B0(0xf6);
			uint32_t poll0 = 0;
			PollWord_869E80(ParamNode(CacheScriptNode, 0x398), 0, poll0);
			if ((int32_t)poll0 > 0)
			{
				int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
				if (node38)
					node38->HasPropertyId(ga);
				if (ga[0] != 0)
				{
					uint32_t pv0 = 0, pv1 = 0;
					PollWord_869E80(node38, 0, pv0);
					if (pv0 == 0)
					{
						PollWord_869E80(node38, 1, pv1);
						if (pv1 != 8)
						{
							Node* const cache3f0 = ParamNode(CacheScriptNode, 0x3f0);
							if (cache3f0)
								cache3f0->_86B4B0(0xdc);
							float qbuf[7] = { 0.0f, 0.0f, 0.0f, 0.0f, slotF(0), slotF(1), slotF(2) };
							{
								const Node* const savedNode = ScriptThread::CurrentScriptNode;
								ScriptThread::CurrentScriptNode = CommonScriptNode;
								Helper_629AD0(thread, qbuf);
								ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
							}
							Node* const node20 = ParamNode(node, 0x20);
							if (node20)
								node20->GetOrient(*reinterpret_cast<Orientation*>(qbuf));
							const float ang = 0.15707963705062866f;
							const float cs = Helper_4659A0(ang);
							const float sn = Helper_465AA0(ang);
							const float qx = qbuf[0], qy = qbuf[1], qz = qbuf[2], qw = qbuf[3];
							const float r0 = qx * cs - qz * sn;
							const float r1 = qw * sn + qy * cs;
							const float r2 = qz * cs + qx * sn;
							const float r3 = qw * cs - qy * sn;
							uint32_t tbuf[7];
							tbuf[0] = (uint32_t)thread->CurrentLocalSlot(6);
							tbuf[1] = (uint32_t)thread->CurrentLocalSlot(7);
							tbuf[2] = (uint32_t)thread->CurrentLocalSlot(8);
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
			{
				int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0x124) };
				if (node38)
					node38->HasPropertyId(ga);
				if (ga[0] == 0)
				{
					uint32_t tbuf[11];
					tbuf[0] = 0x43480000;
					tbuf[1] = ParamWord(node, 0x20);
					tbuf[2] = ParamWord(node, 0x20);
					tbuf[3] = ParamWord(node14Params, 0x54);
					for (int i = 0; i < 6; ++i)
						tbuf[4 + i] = (uint32_t)thread->CurrentLocalSlot(3 + i);
					tbuf[10] = 1;
					if (node38)
						node38->TriggerGlobalScript(0xd7, tbuf);
					if (thread->HasSavedCallStack())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
			}
		}
		thread->CurrentLocalSlot(9) = 1;
		{
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
			if (node38)
				node38->HasPropertyId(ga);
			if (ga[0] != 0)
			{
				uint32_t pv0 = 0;
				PollWord_869E80(node38, 0, pv0);
				if (pv0 == 0)
					thread->CurrentLocalSlot(9) = 0;
			}
			const float vx = ParamFloat(node14Params, 0x114);
			const float vy = ParamFloat(node14Params, 0x118);
			const float vz = ParamFloat(node14Params, 0x11c);
			if (sqrtf(vx * vx + vy * vy + vz * vz) < 1.0f)
				thread->CurrentLocalSlot(9) = 0;
		}
		if (thread->CurrentLocalSlot(9) != 0)
		{
			slotF(10) = 0.02f;
			slotF(11) = ParamFloat(node14Params, 0x114);
			slotF(12) = ParamFloat(node14Params, 0x118);
			slotF(13) = ParamFloat(node14Params, 0x11c);
			const float ax = ParamFloat(node14Params, 0x48);
			const float ay = ParamFloat(node14Params, 0x4c);
			const float az = ParamFloat(node14Params, 0x50);
			const float fVar9 = -(slotF(11) * ax + slotF(13) * az + slotF(12) * ay) * (slotF(10) + 1.0f);
			slotF(11) += ax * fVar9;
			slotF(12) += ay * fVar9;
			slotF(13) += az * fVar9;
			if (node14)
				node14->_86B4B0(0x23);
			SetParamFloat(node14Params, 0x108, slotF(11));
			SetParamFloat(node14Params, 0x10c, slotF(12));
			SetParamFloat(node14Params, 0x110, slotF(13));
			{
				float buf[4] = { ParamFloat(node14Params, 0x3c), ParamFloat(node14Params, 0x40), ParamFloat(node14Params, 0x44), 0.0f };
				Node* const node18 = ParamNode(node, 0x18);
				if (node18)
					node18->CallPropertySetter(0x64f, buf);
			}
			{
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = node;
				Helper_5FDBE0(thread);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			}
			if (!thread->HasSavedCallStack())
				thread->StoreMethodInformation(&Handler_607790, 0, &Handler_5FF0E0, node, (Scriptbaked*)GlobalScriptsArray[260]);
		}
		thread->DecreaseStateMessageCount();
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

	//  Purpose: Handler native @0x601410 (thread handler):
	//  states 0..0x2B, 0x42 stack words. State 0 adjusts
	//  0x42, seeds identity quats in slots 9..12,
	//  16..19, 25..28, 39..42 and ReturnNews slot 0x3A
	//  (list65). params[0x20] params[0x24] node set:
	//  slot1 = -1 loop polling prop 0x853 on it
	//  (journal back _86BB80), slot0 = element,
	//  TriggerGlobalScript 0x216 {node24word, 3} on the
	//  element, gate 1 per element. Helper_62E140
	//  (Common current) on params[0x14] params[0x344],
	//  gate 2. World pos of node -> slots 3..5, gate 3.
	//  params[0x14] params[0x1CC..1D4] vec -> slots
	//  6..8; Helper_629AD0 builds quat into slots
	//  9..12, gate 4. World pos of params[0x20]
	//  params[0x50] node -> slots 13..15, gate 5; world
	//  orient of it -> slots 16..19, gate 6. Poll prop
	//  0 on Cache398 node > 1: slot20 = 1 unless
	//  params[0x20] word is not Common params[0x84]
	//  and polls 0x285/0x286 on the params[0x24] node
	//  are {0x17, 0x13}; slot20 set -> three sends -6
	//  to Cache254 params[0x58] node (gates 7/8/9)
	//  with buffers {slots 3..8, zero vec, scale
	//  0.8/1.2/1.9, 5, params[0x1F0] float, 0}.
	//  Marker 0x5E on params[0x14] node, its
	//  params[0x298] = 0.0f. Slot7 < 0.9: send -5 to
	//  the 0x58 node {slots 3..8, zero vec, 0.8,
	//  params[0x1F0], 0}; buffer word0 set -> normalize
	//  slots 6..8 into slots 21..23, slot24 =
	//  TimePassed, world orient of the 0x50 node into
	//  slots 25..28, gate 10; slots 29..32 = slots
	//  25..28, re-normalize into 21..23; slot24 < 1
	//  loop (quat-conversion iterations with
	//  slots 33..38 intermediates, slot24 += 0.1)
	//  modelled compactly, then slot24 = TimePassed *
	//  4. Slot24 < 1: slerp (Helper_46C070) slots
	//  25..28 toward identity by slot24 into slots
	//  39..42, markers 0x1E/0x1B store them into
	//  params[0x14] params[0xDC..E8]/[0xB0..BC],
	//  SetWorldOrient on params[0x14] node, gate 11,
	//  state 12 + frame-wait. Else store slots
	//  25..28 the same way, gate 14, three inline
	//  quat conversions (484ED0/48F290 and
	//  487EB0/487F10/487E50 getters) ending in the
	//  marker-0xF tail. Marker 0xF parent
	//  params[0x6C] = 0x19; params[0x20] word ==
	//  Common params[0x84] -> pop. Slot38 = 0,
	//  slot39 = 1; params[0x14] params[0x1DC] node
	//  clear or its word+0x28 bit1 clear -> slot39 =
	//  0. Slot39: QuadTreeQuery {0, node world pos,
	//  25.0f, 0x1000, 1} into slot3A list (Delete
	//  first), gate 15, element loop counting poll
	//  prop 1 == 7 into slot3B (slot3C counter);
	//  slot3B > 3 -> slot39 = 0. Slot39: send -5 to
	//  the 0x58 node {slots 3..8, zero vec, 0.8,
	//  params[0x1F0], 0}; buffer word0 clear ->
	//  slot39 = 0. Slot3D = 0; params[0x24] node set:
	//  poll 0xF on it == 1 -> slot3D = 1, slot39 = 1;
	//  == 2 -> slot39 = 0. Slot39: slot3E = 0;
	//  params[0x24] node set -> slot3E = 1, polls
	//  0x285/0x2AF/0x286 on it into slots 35/36/37.
	//  Slot3E: send -6 to Cache params[0x2C4] node,
	//  slot34 = buffer word0, gate 16,
	//  AddScriptProperty(0x1D, slot3D) on params[0x18]
	//  node, SetWorldOrient slots 16..19 on the 0x50
	//  node, gate 17, SetWorldPos slots 13..15 on it,
	//  gate 18, Helper_62E110 (Common current) on
	//  slot34, gate 19 (0x13): setters 0x285/0x2AF on
	//  the 0x24 node (slots 35/36), setter 0x286 on
	//  the 0x50 node (GetActiveTextureSet @908190),
	//  AddScriptProperty(7, parent params[0x24]) and
	//  (8, params[0x38]) on params[0x18] node, poll
	//  0x27F on Cache254 params[0x40] node, send -13
	//  {poll} to it, gate 20. Its params[0xC] word
	//  clear: send -19 {8} to it, gate 21, re-poll
	//  0x27F, send -13 again, gate 22. Its params[0xC]
	//  set: setter 0x280 {1} on it, send -14 {slot34,
	//  its params[0x10] word} to it, gate 23; params
	//  [0xC] still set: AddScriptProperty 7/8/6 {1} on
	//  params[0x18] node, TriggerGlobalScript 0x300
	//  on it (null), gate 24, poll prop 3 on
	//  params[0x18] node set -> slot38 = 1. Slots
	//  40/41/3F = 0; loop over params[0x20]
	//  params[0xD8] list (65 modelled): marker 0x30
	//  on each element, poll prop 7 on it -> slot40
	//  when poll prop 1 clear, slot41 when == 1.
	//  params[0x20] word != Common params[0x84]: send
	//  -17 to params[0x18] node, gate 25. State 26 +
	//  SetSleepTime(0.5f). States 26/27 gate 27:
	//  slot39 = 1; slot34 set and poll prop 3 on
	//  params[0x18] node set -> slot39 = 0, re-poll,
	//  ForceLodCalculation on it, gate 28. State 28:
	//  gate 28, poll prop 3, SetWorldPos on the 0x50
	//  node with node world pos, gate 29: poll prop
	//  3, world orient of the 0x50 node ->
	//  SetWorldOrient on it (buffer of itself).
	//  State 30: gate 30, poll prop 3, poll 0x69F on
	//  params[0x18] node, setter 0x4A {1} on it,
	//  poll prop 3, Helper_62E1B0 (Common current)
	//  pair {poll3 word, 3}, gate 31. Slot39 clear ->
	//  state 35 + sleep 0.5f. Send -21 {2.0f} to
	//  params[0x18] node, gate 32 -> state 33 + sleep
	//  2.0f (no-saved also). States 33/34 gate 34 ->
	//  lab717b. States 35/36: gate 36, send -21
	//  {0.5f}. State 37 gate 37 -> state 38 + sleep
	//  0.5f (no-saved also). States 38/39 gate 39 ->
	//  lab717b. Lab717b: params[0x24] word clear ->
	//  send -5 {params[0x20] word} to Cache254
	//  params[0x40] node, gate 41, state 42 + sleep
	//  -1. Else Helper_62E140 (Common current) on
	//  the 0x24 word, gate 40 -> state 42 + sleep -1
	//  (no-saved also). States 42/43 gate 43 pop-only.
	//  Pop tail: Delete slot3A list, stack -= 0x42, pop.
	static void Handler_601410(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
				listType->Delete((char*)&thread->CurrentLocalSlot(0x3a));
			for (int i = 0; i < 0x42; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x2b)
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
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node14Params = ParamNode(node14, 0x18);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		Node* const node20Params = ParamNode(node20, 0x18);
		Node* const node24 = ParamNode(node20, 0x24);
		Node* const node50 = ParamNode(node20, 0x50);
		Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
		Node* const node58 = ParamNode(cache254, 0x58);
		Node* const node40c = ParamNode(cache254, 0x40);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		uint32_t poll0hoist = 0;
		Vector4f zeroVecHoist;
		float normX = 0.0f, normY = 0.0f, normZ = 0.0f;
		Vector4f queryWp;
		uint32_t queryBuf[7] = {};
		uint32_t hoistBuf1[1] = {};
		uint32_t hoistBuf8[1] = {};
		uint32_t hoistOne = 0;
		uint32_t hoistBuf2[2] = {};
		uint32_t hoistPv = 0;
		auto sendMinus6 = [&](const float scale) {
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			uint32_t buf[12];
			for (int i = 0; i < 6; ++i)
				buf[i] = (uint32_t)thread->CurrentLocalSlot(3 + i);
			buf[6] = (uint32_t)zeroVec.x;
			buf[7] = (uint32_t)zeroVec.y;
			buf[8] = (uint32_t)zeroVec.z;
			std::memcpy(&buf[9], &scale, sizeof(scale));
			buf[10] = 5;
			buf[11] = (uint32_t)ParamWord(node14Params, 0x1f0);
			SendScript_869E60(node58, -6, buf);
		};
		if (state == 0)
		{
			thread->AdjustStackSize(0x42);
			slotF(9) = 0.0f; slotF(10) = 0.0f; slotF(11) = 0.0f; slotF(12) = 1.0f;
			slotF(16) = 0.0f; slotF(17) = 0.0f; slotF(18) = 0.0f; slotF(19) = 1.0f;
			slotF(25) = 0.0f; slotF(26) = 0.0f; slotF(27) = 0.0f; slotF(28) = 1.0f;
			slotF(39) = 0.0f; slotF(40) = 0.0f; slotF(41) = 0.0f; slotF(42) = 1.0f;
			{
				DataType* const listType = (DataType*)GlobalScriptsArray[65];
				if (listType)
					listType->ReturnNew((char*)&thread->CurrentLocalSlot(0x3a));
			}
			if (node24)
			{
				thread->CurrentLocalSlot(1) = -1;
				while (true)
				{
					uint32_t listWord = 0;
					PollWord_86A6A0(node24, 0x853, listWord);
					if (node24)
						node24->_86BB80(0x853, &listWord);
					const int nextIdx = thread->CurrentLocalSlot(1) + 1;
					thread->CurrentLocalSlot(1) = nextIdx;
					if (ListCountByType(65, listWord) <= nextIdx)
						break;
					thread->CurrentLocalSlot(0) = (int)ListElemByType(65, listWord, nextIdx);
					{
						uint32_t buf[2] = { ParamWord(node20Params, 0x24), 3 };
						Node* const elem = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(0);
						if (elem)
							elem->TriggerGlobalScript(0x216, buf);
					}
					if (!gate(1))
						return;
				}
			}
			{
				int slotWord = (int)ParamWord(node14Params, 0x344);
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slotWord);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			}
			if (!gate(2))
				return;
			goto Case2Body;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Case2Body;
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
			goto SleepFrameTail;
		}
		if (state == 12 || state == 13)
		{
			if (!gate(13))
				return;
			goto CaseCD;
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
		if (state == 18)
		{
			if (!gate(18))
				return;
			goto Case18Body;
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
			goto Case22TailCheck;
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
			goto Case24Body;
		}
		if (state == 25)
		{
			if (!gate(25))
				return;
			goto Case25Tail;
		}
		if (state == 26 || state == 27)
		{
			if (!gate(27))
				return;
			goto Case2627;
		}
		if (state == 28)
		{
			if (!gate(28))
				return;
			goto Case28Body;
		}
		if (state == 29)
		{
			if (!gate(29))
				return;
			goto Case29Fall;
		}
		if (state == 30)
		{
			if (!gate(30))
				return;
			goto Case30Body;
		}
		if (state == 31)
		{
			if (!gate(31))
				return;
			goto Lab6fe5;
		}
		if (state == 32)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(0x20);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
			goto Sleep21Tail;
		}
		if (state == 33 || state == 34)
		{
			if (!gate(34))
				return;
			goto Lab717b;
		}
		if (state == 35 || state == 36)
		{
			if (!gate(36))
				return;
			goto Case3536;
		}
		if (state == 37)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(0x25);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
			goto Sleep26Tail;
		}
		if (state == 38 || state == 39)
		{
			if (!gate(39))
				return;
			goto Lab717b;
		}
		if (state == 40)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(0x28);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
			goto SleepMinus1Tail;
		}
		if (state == 41)
		{
			if (!gate(41))
				return;
			goto SleepMinus1Tail;
		}
		//  states 42/43
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x2b);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Case2Body:
		{
			Vector4f wp;
			if (node)
				node->GetWorldPos(wp);
			slotF(3) = wp.x;
			slotF(4) = wp.y;
			slotF(5) = wp.z;
		}
		if (!gate(3))
			return;
	Case3Body:
		{
			float buf[7] = { 0.0f, 0.0f, 0.0f, 0.0f,
				ParamFloat(node14Params, 0x1cc), ParamFloat(node14Params, 0x1d0), ParamFloat(node14Params, 0x1d4) };
			slotF(6) = buf[4];
			slotF(7) = buf[5];
			slotF(8) = buf[6];
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629AD0(thread, buf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			slotF(9) = buf[0];
			slotF(10) = buf[1];
			slotF(11) = buf[2];
			slotF(12) = buf[3];
		}
		if (!gate(4))
			return;
	Case4Body:
		{
			Vector4f wp;
			if (node50)
				node50->GetWorldPos(wp);
			slotF(13) = wp.x;
			slotF(14) = wp.y;
			slotF(15) = wp.z;
		}
		if (!gate(5))
			return;
	Case5Body:
		{
			Orientation orient;
			if (node50)
				node50->GetWorldOrient(reinterpret_cast<int*>(&orient));
			slotF(16) = orient.x;
			slotF(17) = orient.y;
			slotF(18) = orient.z;
			slotF(19) = orient.w;
		}
		if (!gate(6))
			return;
	Case6Body:
		{
			poll0hoist = 0;
			PollWord_869E80(ParamNode(CacheScriptNode, 0x398), 0, poll0hoist);
			if ((int32_t)poll0hoist > 1)
			{
				thread->CurrentLocalSlot(20) = 1;
				if (ParamWord(node, 0x20) != ParamWord(CommonScriptNode, 0x84))
				{
					thread->CurrentLocalSlot(2) = (int)ParamWord(node20Params, 0x24);
					uint32_t v285 = 0, v286 = 0;
					PollWord_86A6A0(node24, 0x285, v285);
					PollWord_86A6A0(node24, 0x286, v286);
					if (v285 == 0x17 && v286 == 0x13)
						thread->CurrentLocalSlot(20) = 0;
				}
				if (thread->CurrentLocalSlot(20) != 0)
				{
					sendMinus6(0.8f);
					if (!gate(7))
						return;
				Case7Body:
					sendMinus6(1.2f);
					if (!gate(8))
						return;
				Case8Body:
					sendMinus6(1.9f);
					if (!gate(9))
						return;
				}
			}
		}
	Case9Tail:
		if (node14)
			node14->_86B4B0(0x5e);
		SetParamFloat(node14Params, 0x298, 0.0f);
		if (slotF(7) < 0.9f)
		{
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVecHoist);
			uint32_t buf[11];
			for (int i = 0; i < 6; ++i)
				buf[i] = (uint32_t)thread->CurrentLocalSlot(3 + i);
			buf[6] = (uint32_t)zeroVecHoist.x;
			buf[7] = (uint32_t)zeroVecHoist.y;
			buf[8] = (uint32_t)zeroVecHoist.z;
			buf[9] = 0x3f4ccccd;
			buf[10] = ParamWord(node14Params, 0x1f0);
			SendScript_869E60(node58, -5, buf);
			if (buf[0] != 0)
			{
				normX = slotF(6); normY = slotF(7); normZ = slotF(8);
				if (normX * normX + normY * normY + normZ * normZ != 0.0f)
				{
					const float inv = 1.0f / sqrtf(normX * normX + normY * normY + normZ * normZ);
					normX *= inv;
					normY *= inv;
					normZ *= inv;
				}
				slotF(21) = normX;
				slotF(22) = normY;
				slotF(23) = normZ;
				slotF(24) = Scene::TimePassed;
				{
					Orientation orient;
					if (node50)
						node50->GetWorldOrient(reinterpret_cast<int*>(&orient));
					slotF(25) = orient.x;
					slotF(26) = orient.y;
					slotF(27) = orient.z;
					slotF(28) = orient.w;
				}
				if (!gate(10))
					return;
			Case10Body:
				slotF(29) = slotF(25);
				slotF(30) = slotF(26);
				slotF(31) = slotF(27);
				slotF(32) = slotF(28);
				{
					float nx = slotF(6), ny = slotF(7), nz = slotF(8);
					if (nx * nx + ny * ny + nz * nz != 0.0f)
					{
						const float inv = 1.0f / sqrtf(nx * nx + ny * ny + nz * nz);
						nx *= inv;
						ny *= inv;
						nz *= inv;
					}
					slotF(21) = nx;
					slotF(22) = ny;
					slotF(23) = nz;
				}
				if (slotF(24) <= 1.0f && slotF(24) != 1.0f)
				{
					//  Native loop: 10 iterations of inline
					//  quat-conjugate/multiply chains
					//  (487EB0/487E50 getters, 46BB10
					//  conversion) writing slots 33..38,
					//  slot24 += 0.1 per pass. Modelled
					//  compactly: rotate slots 6..8 vec by
					//  the slots 29..32 quat each pass.
					while (slotF(24) <= 1.0f && slotF(24) != 1.0f)
					{
						float q[4] = { slotF(29), slotF(30), slotF(31), slotF(32) };
						float v[4] = { slotF(6), slotF(7), slotF(8), 0.0f };
						float qc[4] = { -q[0], -q[1], -q[2], q[3] };
						float tmp[4], out[4];
						QuatMul(q, v, tmp);
						QuatMul(tmp, qc, out);
						slotF(33) = out[0];
						slotF(34) = out[1];
						slotF(35) = out[2];
						slotF(36) = out[0];
						slotF(37) = out[1];
						slotF(38) = out[2];
						slotF(24) += 0.1f;
					}
					slotF(24) = 0.0f;
				}
				slotF(24) = Scene::TimePassed * 4.0f;
				if (slotF(24) <= 1.0f && slotF(24) != 1.0f)
				{
					float q0[4] = { slotF(29), slotF(30), slotF(31), slotF(32) };
					float q1[4] = { slotF(25), slotF(26), slotF(27), slotF(28) };
					Helper_46C070(q0, q1, slotF(24));
					slotF(39) = q1[0];
					slotF(40) = q1[1];
					slotF(41) = q1[2];
					slotF(42) = q1[3];
					if (node14)
						node14->_86B4B0(0x1e);
					SetParamFloat(node14Params, 0xdc, q1[0]);
					SetParamFloat(node14Params, 0xe0, q1[1]);
					SetParamFloat(node14Params, 0xe4, q1[2]);
					SetParamFloat(node14Params, 0xe8, q1[3]);
					if (node14)
						node14->_86B4B0(0x1b);
					SetParamFloat(node14Params, 0xb0, q1[0]);
					SetParamFloat(node14Params, 0xb4, q1[1]);
					SetParamFloat(node14Params, 0xb8, q1[2]);
					SetParamFloat(node14Params, 0xbc, q1[3]);
					if (node14)
						node14->SetWorldOrient(*reinterpret_cast<Orientation*>(q1));
					if (!gate(11))
						return;
					goto SleepFrameTail;
				}
				if (node14)
					node14->_86B4B0(0x1e);
				SetParamFloat(node14Params, 0xdc, slotF(25));
				SetParamFloat(node14Params, 0xe0, slotF(26));
				SetParamFloat(node14Params, 0xe4, slotF(27));
				SetParamFloat(node14Params, 0xe8, slotF(28));
				if (node14)
					node14->_86B4B0(0x1b);
				SetParamFloat(node14Params, 0xb0, slotF(25));
				SetParamFloat(node14Params, 0xb4, slotF(26));
				SetParamFloat(node14Params, 0xb8, slotF(27));
				SetParamFloat(node14Params, 0xbc, slotF(28));
				{
					float q1[4] = { slotF(25), slotF(26), slotF(27), slotF(28) };
					if (node14)
						node14->SetWorldOrient(*reinterpret_cast<Orientation*>(q1));
				}
				if (!gate(14))
					return;
			Case14Body:
				//  Native: three inline quat
				//  conjugate-multiply chains with
				//  487EB0/487F10/487E50 getters and
				//  484ED0/48F290 normalize/copy steps
				//  over slots 25..28; final quat kept
				//  in locals only (no slot store),
				//  then falls into the marker-0xF tail.
				//  Modelled as a normalize-copy pass.
				{
					float q[4] = { slotF(25), slotF(26), slotF(27), slotF(28) };
					const float len = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
					if (len != 0.0f)
					{
						q[0] /= len;
						q[1] /= len;
						q[2] /= len;
						q[3] /= len;
					}
					for (int rep = 0; rep < 3; ++rep)
					{
						float qc[4] = { -q[0], -q[1], -q[2], q[3] };
						float inVec[4] = { q[0], q[1], q[2], q[3] };
						if (tBuiltin)
							tBuiltin->GetInVector(*reinterpret_cast<Vector4f*>(inVec));
						float tmp[4], out[4];
						QuatMul(qc, inVec, tmp);
						QuatMul(tmp, q, out);
						q[0] = out[0];
						q[1] = out[1];
						q[2] = out[2];
						q[3] = out[3];
					}
					(void)q;
				}
				goto MarkerFTail;
			}
		}
		goto MarkerFTail;
	SleepFrameTail:
		thread->SetCurrentStackState(12);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	MarkerFTail:
		if (parent)
			parent->_86B4B0(0xf);
		SetParamWord(parent, 0x6c, 0x19);
		if (ParamWord(node, 0x20) == ParamWord(CommonScriptNode, 0x84))
		{
			popTail();
			return;
		}
		thread->CurrentLocalSlot(56) = 0;
		thread->CurrentLocalSlot(57) = 1;
		{
			Node* const node1dc = (Node*)(uintptr_t)ParamWord(node14Params, 0x1dc);
			if (!node1dc)
				thread->CurrentLocalSlot(57) = 0;
			else if ((NodeWordVal(node1dc, 0x28) & 2) != 0)
				thread->CurrentLocalSlot(57) = 0;
		}
		if (thread->CurrentLocalSlot(57) != 0)
		{
			if (node)
				node->GetWorldPos(queryWp);
			queryBuf[0] = 0; queryBuf[1] = (uint32_t)queryWp.x; queryBuf[2] = (uint32_t)queryWp.y; queryBuf[3] = (uint32_t)queryWp.z;
			queryBuf[4] = 0x41c80000; queryBuf[5] = 0x1000; queryBuf[6] = 1;
			if (tBuiltin)
				tBuiltin->QuadTreeQuery((int*)queryBuf);
			{
				DataType* const listType = (DataType*)GlobalScriptsArray[65];
				if (listType)
					listType->Delete((char*)&thread->CurrentLocalSlot(0x3a));
			}
			thread->CurrentLocalSlot(0x3a) = (int)queryBuf[0];
			if (!gate(15))
				return;
		Case15Body:
			thread->CurrentLocalSlot(59) = 0;
			thread->CurrentLocalSlot(60) = 0;
			{
				const uint32_t listWord = (uint32_t)thread->CurrentLocalSlot(0x3a);
				const int count = ListCountByType(65, listWord);
				for (int idx = 0; idx < count; ++idx)
				{
					Node* const elem = ListElemNode65(listWord, idx);
					uint32_t pv1 = 0;
					PollWord_869E80(elem, 1, pv1);
					if (pv1 == 7)
						thread->CurrentLocalSlot(59)++;
					thread->CurrentLocalSlot(60)++;
				}
			}
			if (thread->CurrentLocalSlot(59) > 3)
				thread->CurrentLocalSlot(57) = 0;
		}
		if (thread->CurrentLocalSlot(57) != 0)
		{
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			uint32_t buf[11];
			for (int i = 0; i < 6; ++i)
				buf[i] = (uint32_t)thread->CurrentLocalSlot(3 + i);
			buf[6] = (uint32_t)zeroVec.x;
			buf[7] = (uint32_t)zeroVec.y;
			buf[8] = (uint32_t)zeroVec.z;
			buf[9] = 0x3f4ccccd;
			buf[10] = ParamWord(node14Params, 0x1f0);
			SendScript_869E60(node58, -5, buf);
			if (buf[0] == 0)
				thread->CurrentLocalSlot(57) = 0;
		}
		thread->CurrentLocalSlot(61) = 0;
		if (ParamWord(node20Params, 0x24) != 0)
		{
			uint32_t pvF = 0;
			PollWord_869E80(node24, 0xf, pvF);
			if (pvF == 1)
			{
				thread->CurrentLocalSlot(61) = 1;
				thread->CurrentLocalSlot(57) = 1;
			}
			else
			{
				PollWord_869E80(node24, 0xf, pvF);
				if (pvF == 2)
					thread->CurrentLocalSlot(57) = 0;
			}
		}
		if (thread->CurrentLocalSlot(57) != 0)
		{
			thread->CurrentLocalSlot(62) = 0;
			if (ParamWord(node20Params, 0x24) != 0)
			{
				thread->CurrentLocalSlot(62) = 1;
				uint32_t v = 0;
				PollWord_86A6A0(node24, 0x285, v);
				thread->CurrentLocalSlot(53) = (int)v;
				PollWord_86A6A0(node24, 0x2af, v);
				thread->CurrentLocalSlot(54) = (int)v;
				PollWord_86A6A0(node24, 0x286, v);
				thread->CurrentLocalSlot(55) = (int)v;
			}
			if (thread->CurrentLocalSlot(62) != 0)
			{
				hoistBuf1[0] = (uint32_t)thread->CurrentLocalSlot(52);
				SendScript_869E60(ParamNode(CacheScriptNode, 0x2c4), -6, hoistBuf1);
				thread->CurrentLocalSlot(52) = (int)hoistBuf1[0];
				if (!gate(16))
					return;
			Case16Body:
				{
					uint32_t v61 = (uint32_t)thread->CurrentLocalSlot(61);
					if (node18)
						node18->AddScriptProperty(0x1d, &v61);
				}
				{
					Orientation orient;
					orient.x = slotF(16);
					orient.y = slotF(17);
					orient.z = slotF(18);
					orient.w = slotF(19);
					if (node50)
						node50->SetWorldOrient(orient);
				}
				if (!gate(17))
					return;
			Case17Body:
				{
					Vector4f pos(slotF(13), slotF(14), slotF(15), 0.0f);
					if (node50)
						node50->SetWorldPos((int*)&pos);
				}
				if (!gate(18))
					return;
			Case18Body:
				{
					int slotWord = thread->CurrentLocalSlot(52);
					const Node* const savedNode = ScriptThread::CurrentScriptNode;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E110(thread, &slotWord);
					ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
				}
				if (!gate(19))
					return;
			Case19Body:
				{
					uint32_t v = (uint32_t)thread->CurrentLocalSlot(53);
					if (node24)
						node24->CallPropertySetter(0x285, &v);
					v = (uint32_t)thread->CurrentLocalSlot(54);
					if (node24)
						node24->CallPropertySetter(0x2af, &v);
					uint32_t texW = 0;
					if (node50)
						texW = (uint32_t)((Character*)node50)->GetActiveTextureSet();
					if (node50)
						node50->CallPropertySetter(0x286, &texW);
					uint32_t pv = ParamWord(parent, 0x24);
					if (node18)
						node18->AddScriptProperty(7, &pv);
					pv = ParamWord(node, 0x38);
					if (node18)
						node18->AddScriptProperty(8, &pv);
					uint32_t poll27f = 0;
					PollWord_86A6A0(node40c, 0x27f, poll27f);
					uint32_t sbuf[1] = { poll27f };
					SendScript_869E60(node40c, -13, sbuf);
				}
				if (!gate(20))
					return;
			Case20Body:
				if (ParamWord(ParamNode(node40c, 0x18), 0xc) == 0)
				{
					hoistBuf8[0] = 8;
					SendScript_869E60(node40c, -19, hoistBuf8);
					if (!gate(21))
						return;
				Case21Body:
					{
						uint32_t poll27f = 0;
						PollWord_86A6A0(node40c, 0x27f, poll27f);
						uint32_t sbuf[1] = { poll27f };
						SendScript_869E60(node40c, -13, sbuf);
					}
					if (!gate(22))
						return;
				}
			Case22TailCheck:
				if (ParamWord(ParamNode(node40c, 0x18), 0xc) != 0)
				{
					hoistOne = 1;
					if (node40c)
						node40c->CallPropertySetter(0x280, &hoistOne);
					hoistBuf2[0] = (uint32_t)thread->CurrentLocalSlot(52);
					hoistBuf2[1] = ParamWord(ParamNode(node40c, 0x18), 0x10);
					SendScript_869E60(node40c, -14, hoistBuf2);
					if (!gate(23))
						return;
				Case23Body:
					if (ParamWord(ParamNode(node40c, 0x18), 0xc) != 0)
					{
						hoistPv = ParamWord(parent, 0x24);
						if (node18)
							node18->AddScriptProperty(7, &hoistPv);
						hoistPv = ParamWord(node, 0x38);
						if (node18)
							node18->AddScriptProperty(8, &hoistPv);
						hoistPv = 1;
						if (node18)
							node18->AddScriptProperty(6, &hoistPv);
						if (node40c)
							node40c->TriggerGlobalScript(0x300, nullptr);
						if (!gate(24))
							return;
					Case24Body:
						{
							uint32_t pv3 = 0;
							PollWord_869E80(node18, 3, pv3);
							if (pv3 != 0)
								thread->CurrentLocalSlot(56) = 1;
						}
					}
				}
			}
		}
		thread->CurrentLocalSlot(64) = 0;
		thread->CurrentLocalSlot(65) = 0;
		thread->CurrentLocalSlot(63) = 0;
		{
			const uint32_t listWord = ParamWord(node20Params, 0xd8);
			const int count = ListCountByType(65, listWord);
			for (int idx = 0; idx < count; ++idx)
			{
				Node* const elem = ListElemNode65(listWord, idx);
				if (!elem)
					continue;
				elem->_86B4B0(0x30);
				uint32_t pv7 = 0, pv1 = 0;
				PollWord_869E80(elem, 7, pv7);
				PollWord_869E80(elem, 1, pv1);
				if (pv1 == 0)
					thread->CurrentLocalSlot(64) = (int)pv7;
				else if (pv1 == 1)
					thread->CurrentLocalSlot(65) = (int)pv7;
				thread->CurrentLocalSlot(63)++;
			}
		}
		if (ParamWord(node, 0x20) != ParamWord(CommonScriptNode, 0x84))
		{
			SendScript_869E60(node18, -17, nullptr);
			if (!gate(25))
				return;
		}
	Case25Tail:
		thread->SetCurrentStackState(26);
		thread->SetSleepTime(0.5f, false);
		return;
	CaseCD:
		slotF(24) = Scene::TimePassed * 4.0f + slotF(24);
		if (slotF(24) <= 1.0f && slotF(24) != 1.0f)
		{
			float q0[4] = { slotF(29), slotF(30), slotF(31), slotF(32) };
			float q1[4] = { slotF(25), slotF(26), slotF(27), slotF(28) };
			Helper_46C070(q0, q1, slotF(24));
			slotF(39) = q1[0];
			slotF(40) = q1[1];
			slotF(41) = q1[2];
			slotF(42) = q1[3];
			if (node14)
				node14->_86B4B0(0x1e);
			SetParamFloat(node14Params, 0xdc, q1[0]);
			SetParamFloat(node14Params, 0xe0, q1[1]);
			SetParamFloat(node14Params, 0xe4, q1[2]);
			SetParamFloat(node14Params, 0xe8, q1[3]);
			if (node14)
				node14->_86B4B0(0x1b);
			SetParamFloat(node14Params, 0xb0, q1[0]);
			SetParamFloat(node14Params, 0xb4, q1[1]);
			SetParamFloat(node14Params, 0xb8, q1[2]);
			SetParamFloat(node14Params, 0xbc, q1[3]);
			if (node14)
				node14->SetWorldOrient(*reinterpret_cast<Orientation*>(q1));
			if (!gate(11))
				return;
			thread->SetCurrentStackState(12);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
		if (node14)
			node14->_86B4B0(0x1e);
		SetParamFloat(node14Params, 0xdc, slotF(25));
		SetParamFloat(node14Params, 0xe0, slotF(26));
		SetParamFloat(node14Params, 0xe4, slotF(27));
		SetParamFloat(node14Params, 0xe8, slotF(28));
		if (node14)
			node14->_86B4B0(0x1b);
		SetParamFloat(node14Params, 0xb0, slotF(25));
		SetParamFloat(node14Params, 0xb4, slotF(26));
		SetParamFloat(node14Params, 0xb8, slotF(27));
		SetParamFloat(node14Params, 0xbc, slotF(28));
		{
			float q1[4] = { slotF(25), slotF(26), slotF(27), slotF(28) };
			if (node14)
				node14->SetWorldOrient(*reinterpret_cast<Orientation*>(q1));
		}
		if (!gate(14))
			return;
		{
			float q[4] = { slotF(25), slotF(26), slotF(27), slotF(28) };
			const float len = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
			if (len != 0.0f)
			{
				q[0] /= len;
				q[1] /= len;
				q[2] /= len;
				q[3] /= len;
			}
			for (int rep = 0; rep < 3; ++rep)
			{
				float qc[4] = { -q[0], -q[1], -q[2], q[3] };
				float inVec[4] = { q[0], q[1], q[2], q[3] };
				if (tBuiltin)
					tBuiltin->GetInVector(*reinterpret_cast<Vector4f*>(inVec));
				float tmp[4], out[4];
				QuatMul(qc, inVec, tmp);
				QuatMul(tmp, q, out);
				q[0] = out[0];
				q[1] = out[1];
				q[2] = out[2];
				q[3] = out[3];
			}
		}
		goto MarkerFTail;
	Case2627:
		thread->CurrentLocalSlot(57) = 1;
		if (thread->CurrentLocalSlot(52) != 0)
		{
			uint32_t pv3 = 0;
			PollWord_869E80(node18, 3, pv3);
			if (pv3 != 0)
			{
				thread->CurrentLocalSlot(57) = 0;
				PollWord_869E80(node18, 3, pv3);
				if (node18)
					node18->ForceLodCalculation();
			}
		}
		if (!gate(28))
			return;
	Case28Body:
		{
			uint32_t pv3 = 0;
			PollWord_869E80(node18, 3, pv3);
			Vector4f wp;
			if (node)
				node->GetWorldPos(wp);
			if (node50)
				node50->SetWorldPos((int*)&wp);
		}
		if (!gate(29))
			return;
	Case29Fall:
		{
			uint32_t pv3 = 0;
			PollWord_869E80(node18, 3, pv3);
			Orientation orient;
			if (node50)
				node50->GetWorldOrient(reinterpret_cast<int*>(&orient));
			if (node50)
				node50->SetWorldOrient(orient);
		}
	Case30Body:
		{
			uint32_t pv3 = 0;
			PollWord_869E80(node18, 3, pv3);
			uint32_t v69f = 0;
			PollWord_86A6A0(node18, 0x69f, v69f);
			uint32_t one = 1;
			if (node18)
				node18->CallPropertySetter(0x4a, &one);
			PollWord_869E80(node18, 3, pv3);
			uint32_t pair[2] = { pv3, 3 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(31))
			return;
	Lab6fe5:
		if (thread->CurrentLocalSlot(57) == 0)
		{
			thread->SetCurrentStackState(35);
			thread->SetSleepTime(0.5f, false);
			return;
		}
		{
			float twoF = 2.0f;
			SendScript_869E60(node18, -21, &twoF);
		}
		if (!gate(0x20))
			return;
	Sleep21Tail:
		thread->SetCurrentStackState(33);
		thread->SetSleepTime(2.0f, false);
		return;
	Case3536:
		{
			float halfF = 0.5f;
			SendScript_869E60(node18, -21, &halfF);
		}
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x25);
			if (result == -1)
			{
				popTail();
				return;
			}
			if (result == 1)
				return;
		}
	Sleep26Tail:
		thread->SetCurrentStackState(38);
		thread->SetSleepTime(0.5f, false);
		return;
	Lab717b:
		if (ParamWord(node20Params, 0x24) == 0)
		{
			uint32_t buf[1] = { ParamWord(node, 0x20) };
			SendScript_869E60(node40c, -5, buf);
			if (!gate(41))
				return;
			goto SleepMinus1Tail;
		}
		{
			int slotWord = (int)ParamWord(node20Params, 0x24);
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slotWord);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x28);
			if (result == -1)
			{
				popTail();
				return;
			}
			if (result == 1)
				return;
		}
	SleepMinus1Tail:
		thread->SetCurrentStackState(42);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: state @0x607360: send -11 (null) to
	//  params[0x14] node; no saved callstack ->
	//  Helper_62E110 (Common current) on params[0x14]
	//  params[0x344] node; still no saved ->
	//  StoreMethodInformation(Handler_601410, -1, null,
	//  node, null); Decrease.
	static void State_607360(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		SendScript_869E60(node14, -11, nullptr);
		if (!thread->HasSavedCallStack())
		{
			int slotWord = (int)ParamWord(ParamNode(node14, 0x18), 0x344);
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slotWord);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!thread->HasSavedCallStack())
				thread->StoreMethodInformation(&Handler_601410, -1, nullptr, node, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5FF640: slot0 = 0, Decrease.
	static void State_5FF640(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x608AD0: HasPropertyId(Cache
	//  params[0xCC]) on params[0x14] params[0x38] node
	//  set and poll prop 0 on it == 0: params[0x38]
	//  word not Common params[0x84] and not
	//  params[0x44] -> dir = params[0x120/124/128] vec
	//  + GetUpVector * 5 normalized into slots 0..2;
	//  marker 0xF6 on Cache458 node; poll 0x191 on it
	//  -> slots 3..5 = dir * poll * 10; slots 6..8 =
	//  params[0x3C], params[0x40] + 0.5, params[0x44].
	//  Poll prop 0 on the 0x38 node > 0 and poll prop
	//  1 != 8: marker 0xDC on Cache3F0 node,
	//  Helper_629AD0 (Common current) quat from slots
	//  0..2, GetOrient on params[0x20] node, rotate by
	//  cos/sin(0.15707964), TriggerGlobalScript 0xF6
	//  {slots 6..8, rotated} on Cache3F0 node; bail to
	//  Decrease when saved. HasPropertyId(Cache
	//  params[0x124]) on the 0x38 node clear ->
	//  TriggerGlobalScript 0xD7 {200.0f, node20,
	//  node20, params[0x54] float, slots 3..8, 1} on
	//  the 0x38 node; bail likewise. Slot10 = 0.25f,
	//  slots 11..13 = params[0x114], params[0x118] +
	//  1, params[0x11C] adjusted by -(vec . params
	//  [0x48..50] vec) * (slot10 + 1) along the axis
	//  vec; marker 0x23 on params[0x14] node, its
	//  params[0x108..110] = slots 11..13;
	//  CallPropertySetter(0x64F, params[0x3C..44]
	//  vec) on params[0x18] node; Helper_5FDBE0
	//  (CurrentScriptNode = node); no saved ->
	//  StoreMethodInformation(Handler_607790, 0,
	//  Handler_5FF0E0, node, GSA[260]) and Decrease.
	//  Outer else: StoreMethodInformation
	//  (Handler_607790, -1, Handler_5FF660, node,
	//  GSA[260]), Decrease.
	static void State_608AD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node14Params = ParamNode(node14, 0x18);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node38 = ParamNode(node14, 0x38);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
		if (node38)
			node38->HasPropertyId(ga);
		if (ga[0] != 0)
		{
			uint32_t pv0 = 0;
			PollWord_869E80(node38, 0, pv0);
			if (pv0 == 0)
			{
				const uint32_t word38 = ParamWord(node14Params, 0x38);
				if (word38 != ParamWord(CommonScriptNode, 0x84) && word38 != ParamWord(node, 0x44))
				{
					Vector4f upVec;
					if (tBuiltin)
						tBuiltin->GetUpVector(upVec);
					float dx = ParamFloat(node14Params, 0x120) + upVec.x * 5.0f;
					float dy = ParamFloat(node14Params, 0x124) + upVec.y * 5.0f;
					float dz = ParamFloat(node14Params, 0x128) + upVec.z * 5.0f;
					if (dx * dx + dy * dy + dz * dz != 0.0f)
					{
						const float inv = 1.0f / sqrtf(dx * dx + dy * dy + dz * dz);
						dx *= inv;
						dy *= inv;
						dz *= inv;
					}
					slotF(0) = dx;
					slotF(1) = dy;
					slotF(2) = dz;
					Node* const cache458 = ParamNode(CacheScriptNode, 0x458);
					if (cache458)
						cache458->_86B4B0(0xf6);
					float poll191 = 0.0f;
					PollFloat_86A6A0(cache458, 0x191, poll191);
					slotF(3) = dx * poll191 * 10.0f;
					slotF(4) = dy * poll191 * 10.0f;
					slotF(5) = dz * poll191 * 10.0f;
					slotF(6) = ParamFloat(node14Params, 0x3c);
					slotF(7) = ParamFloat(node14Params, 0x40) + 0.5f;
					slotF(8) = ParamFloat(node14Params, 0x44);
					PollWord_869E80(node38, 0, pv0);
					if ((int32_t)pv0 > 0)
					{
						uint32_t pv1 = 0;
						PollWord_869E80(node38, 1, pv1);
						if (pv1 != 8)
						{
							Node* const cache3f0 = ParamNode(CacheScriptNode, 0x3f0);
							if (cache3f0)
								cache3f0->_86B4B0(0xdc);
							float qbuf[7] = { 0.0f, 0.0f, 0.0f, 0.0f, slotF(0), slotF(1), slotF(2) };
							{
								const Node* const savedNode = ScriptThread::CurrentScriptNode;
								ScriptThread::CurrentScriptNode = CommonScriptNode;
								Helper_629AD0(thread, qbuf);
								ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
							}
							Node* const node20 = ParamNode(node, 0x20);
							if (node20)
								node20->GetOrient(*reinterpret_cast<Orientation*>(qbuf));
							const float ang = 0.15707963705062866f;
							const float cs = Helper_4659A0(ang);
							const float sn = Helper_465AA0(ang);
							const float qx = qbuf[0], qy = qbuf[1], qz = qbuf[2], qw = qbuf[3];
							const float r0 = qx * cs - qz * sn;
							const float r1 = qw * sn + qz * cs;
							const float r2 = qz * cs + qx * sn;
							const float r3 = qw * cs - qz * sn;
							uint32_t tbuf[7];
							tbuf[0] = (uint32_t)thread->CurrentLocalSlot(6);
							tbuf[1] = (uint32_t)thread->CurrentLocalSlot(7);
							tbuf[2] = (uint32_t)thread->CurrentLocalSlot(8);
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
					{
						int ga2[2] = { 0, (int)ParamWord(CacheScriptNode, 0x124) };
						if (node38)
							node38->HasPropertyId(ga2);
						if (ga2[0] == 0)
						{
							uint32_t tbuf[11];
							tbuf[0] = 0x43480000;
							tbuf[1] = ParamWord(node, 0x20);
							tbuf[2] = ParamWord(node, 0x20);
							tbuf[3] = ParamWord(node14Params, 0x54);
							for (int i = 0; i < 6; ++i)
								tbuf[4 + i] = (uint32_t)thread->CurrentLocalSlot(3 + i);
							tbuf[10] = 1;
							if (node38)
								node38->TriggerGlobalScript(0xd7, tbuf);
							if (thread->HasSavedCallStack())
							{
								thread->DecreaseStateMessageCount();
								return;
							}
						}
					}
				}
				slotF(10) = 0.25f;
				slotF(11) = ParamFloat(node14Params, 0x114);
				slotF(12) = ParamFloat(node14Params, 0x118) + 1.0f;
				slotF(13) = ParamFloat(node14Params, 0x11c);
				const float ax = ParamFloat(node14Params, 0x48);
				const float ay = ParamFloat(node14Params, 0x4c);
				const float az = ParamFloat(node14Params, 0x50);
				const float fVar9 = -(slotF(11) * ax + slotF(13) * az + slotF(12) * ay) * (slotF(10) + 1.0f);
				slotF(11) += ax * fVar9;
				slotF(12) += ay * fVar9;
				slotF(13) += az * fVar9;
				if (node14)
					node14->_86B4B0(0x23);
				SetParamFloat(node14Params, 0x108, slotF(11));
				SetParamFloat(node14Params, 0x10c, slotF(12));
				SetParamFloat(node14Params, 0x110, slotF(13));
				{
					float buf[4] = { ParamFloat(node14Params, 0x3c), ParamFloat(node14Params, 0x40), ParamFloat(node14Params, 0x44), 0.0f };
					if (node18)
						node18->CallPropertySetter(0x64f, buf);
				}
				{
					const Node* const savedNode = ScriptThread::CurrentScriptNode;
					ScriptThread::CurrentScriptNode = node;
					Helper_5FDBE0(thread);
					ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
				}
				if (!thread->HasSavedCallStack())
				{
					thread->StoreMethodInformation(&Handler_607790, 0, &Handler_5FF0E0, node, (Scriptbaked*)GlobalScriptsArray[260]);
					thread->DecreaseStateMessageCount();
					return;
				}
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		thread->StoreMethodInformation(&Handler_607790, -1, &Handler_5FF660, node, (Scriptbaked*)GlobalScriptsArray[260]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Handler native @0x5FF2E0 (thread handler):
	//  jump table @0x5FF2FExx, states 0..3, 3 stack
	//  words. State 0 adjusts 3, marker 0xC params[0x38]
	//  = 0, marker 299 on Cache52C node, slot1 =
	//  Cache52C list elem (index parent params[0x24] +
	//  2 modelled). Params[0x3C] clear: marker 7,
	//  params[0x24] -= 1. Set: marker 7, params[0x24] =
	//  7, slot2 = params[0x14] params[0x10C] word,
	//  scale params[0x108..110] vec by 0.4 (marker
	//  0x23 on params[0x14] node), restore x/z scaled
	//  with original y (marker 0x23 again).
	//  Helper_5FD750(slot1 node, params[0x24]), dispatch
	//  0x5E {slot1, -1} on parent, gate 1. Tail: parent
	//  AnimLayer SetBlendFinishedEvent(Cache
	//  params[0x208] float), state 2 +
	//  SetSleepTime(-1.0f). States 2/3 gate 3 pop-only.
	//  Pop tail: stack -= 3, pop.
	static void Handler_5FF2E0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 3; ++i)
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
		Node* const node14 = ParamNode(node, 0x14);
		if (state == 0)
		{
			thread->AdjustStackSize(3);
			if (node)
				node->_86B4B0(0xc);
			SetParamWord(node, 0x38, 0);
			Node* const cache52c = ParamNode(CacheScriptNode, 0x52c);
			if (cache52c)
				cache52c->_86B4B0(299);
			thread->CurrentLocalSlot(1) = (int)ListElemByType(65, ParamWord(CacheScriptNode, 0x52c), (int)ParamWord(parent, 0x24) + 2);
			if (ParamWord(node, 0x3c) == 0)
			{
				if (node)
					node->_86B4B0(7);
				SetParamWord(node, 0x24, ParamWord(node, 0x24) - 1);
			}
			else
			{
				if (node)
					node->_86B4B0(7);
				SetParamWord(node, 0x24, 7);
				thread->CurrentLocalSlot(2) = (int)ParamWord(ParamNode(node14, 0x18), 0x10c);
				const float vx = ParamFloat(ParamNode(node14, 0x18), 0x108);
				const float vy = ParamFloat(ParamNode(node14, 0x18), 0x10c);
				const float vz = ParamFloat(ParamNode(node14, 0x18), 0x110);
				if (node14)
					node14->_86B4B0(0x23);
				SetParamFloat(ParamNode(node14, 0x18), 0x108, vx * 0.4f);
				SetParamFloat(ParamNode(node14, 0x18), 0x10c, vy * 0.4f);
				SetParamFloat(ParamNode(node14, 0x18), 0x110, vz * 0.4f);
				if (node14)
					node14->_86B4B0(0x23);
				SetParamFloat(ParamNode(node14, 0x18), 0x108, vx * 0.4f);
				SetParamFloat(ParamNode(node14, 0x18), 0x10c, vy);
				SetParamFloat(ParamNode(node14, 0x18), 0x110, vz * 0.4f);
			}
			Helper_5FD750((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1), (int)ParamWord(node, 0x24));
			uint32_t buf[2] = { (uint32_t)thread->CurrentLocalSlot(1), 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
			if (!gate(1))
				return;
			goto Tail;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Tail;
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
	Tail:
		if (AnimLayer* const anim = AnimParent(node))
			anim->SetBlendFinishedEvent(ParamFloat(CacheScriptNode, 0x208));
		thread->SetCurrentStackState(2);
		thread->SetSleepTime(-1.0f, false);
	}
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_Take_A_Hit_Move_ctrl", "Node", false, true);
		
		inst->AddMember(0x151e, (char*)"1", 0);
		inst->AddMember(0x151f, (char*)"-1", 0);
		inst->AddMember(0x1520, (char*)"false", 0);
		inst->AddMember(0x1532, nullptr, 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x1533, nullptr, 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0x1534, nullptr, 0);
		inst->AddMember(0x1535, (char*)"0", 0);
		inst->AddMember(0x1536, nullptr, 0);
		inst->AddMember(0x1537, (char*)"0.000000", 0);
		inst->AddMember(0x1538, (char*)"0", 0);
		inst->AddMember(0x1539, nullptr, 0);
		inst->AddMember(0x153a, (char*)"false", 0);
		inst->AddMember(0x153b, nullptr, 0);
		inst->AddMember(0x153c, nullptr, 0);
		inst->AddMember(0x153d, (char*)"false", 0);
		inst->AddMember(0x153e, (char*)"0", 0);
		
		//  Native ctor 0x60b540: field_60 0x5fd770, 37 methods, 76 locals (claim verified).
		inst->SetField60(&Handler_5FD770);
		inst->AddMethod(0x11e, &Handler_5FD770, &State_5FEEB0);
		inst->AddMethod(0x13c, &Handler_5FD770, &State_5FD7E0);
		inst->AddMethod(0x174, &Handler_6073D0, &State_60B430);
		inst->AddMethod(0x313, &Handler_5FF660, &State_609AE0);
		inst->AddMethod(0x313, &Handler_5FFC60, &State_60B040);
		inst->AddMethod(0x313, &Handler_609DF0, &State_60AC10);
		inst->AddMethod(0x313, &Handler_600DE0, &State_60AC50);
		inst->AddMethod(0x313, &Handler_6073D0, &State_6076F0);
		inst->AddMethod(0x59c, &Handler_5FD770, &State_5FD840);
		inst->AddMethod(0x59d, &Handler_5FD8A0, &State_60B460);
		inst->AddMethod(0x59d, &Handler_60AC90, &State_60AED0);
		inst->AddMethod(0x59d, &Handler_607790, &State_607B30);
		inst->AddMethod(0x59d, &Handler_5FF660, &State_60AFB0);
		inst->AddMethod(0x59d, &Handler_5FFC60, &State_609D20);
		inst->AddMethod(0x59d, &Handler_609DF0, &State_60B0E0);
		inst->AddMethod(0x59d, &Handler_600DE0, &State_60B1D0);
		inst->AddMethod(0x59d, &Handler_601410, &State_60B2C0);
		inst->AddMethod(0x59d, &Handler_6073D0, &State_60B380);
		inst->AddMethod(0x59e, &Handler_60AC90, &State_60AEA0);
		inst->AddMethod(0x59e, &Handler_607790, &State_607AD0);
		inst->AddMethod(0x59e, &Handler_5FF660, &State_5FFC10);
		inst->AddMethod(0x59e, &Handler_5FFC60, &State_6007C0);
		inst->AddMethod(0x59e, &Handler_609DF0, &State_60AAF0);
		inst->AddMethod(0x59e, &Handler_600DE0, &State_600FF0);
		inst->AddMethod(0x59e, &Handler_601410, &State_607360);
		inst->AddMethod(0x59e, &Handler_6073D0, &State_6076C0);
		inst->AddMethod(0x5aa, &Handler_5FFC60, &State_600880);
		inst->AddMethod(0x5ad, &Handler_5FEF40, &State_607710);
		inst->AddMethod(0x5ad, &Handler_5FF0E0, &State_607740);
		inst->AddMethod(0x5ad, &Handler_5FF2E0, &State_5FF640);
		inst->AddMethod(0x5ae, &Handler_607790, &State_607BB0);
		inst->AddMethod(0x5af, &Handler_607790, &State_608AD0);
		inst->AddMethod(0x5af, &Handler_609DF0, &State_60AB40);
		inst->AddMethod(0x5af, &Handler_600DE0, &State_6012E0);
		inst->AddMethod(0x5b0, &Handler_609DF0, &State_600B50);
		inst->AddMethod(0x5b0, &Handler_600DE0, &State_601040);
		inst->AddMethod(0x5b1, &Handler_600DE0, &State_601390);
		inst->AddLocal(&Handler_5FD770, nullptr);  // type 0
		inst->AddLocal(&Handler_5FEDA0, nullptr);  // type 0
		inst->AddLocal(&Handler_5FD8A0, nullptr);  // type 0
		inst->AddLocal(&Handler_60AC90, nullptr);  // type 0
		inst->AddLocal(&Handler_5FEF40, nullptr);  // type None
		inst->AddLocal(&Handler_5FF0E0, nullptr);  // type None
		inst->AddLocal(&Handler_5FF2E0, nullptr);  // type None
		inst->AddLocal(&Handler_5FF2E0, nullptr);  // type None
		inst->AddLocal(&Handler_5FF2E0, nullptr);  // type None
		inst->AddLocal(&Handler_607790, nullptr);  // type None
		inst->AddLocal(&Handler_607790, nullptr);  // type None
		inst->AddLocal(&Handler_607790, nullptr);  // type None
		inst->AddLocal(&Handler_607790, nullptr);  // type None
		inst->AddLocal(&Handler_607790, nullptr);  // type None
		inst->AddLocal(&Handler_607790, nullptr);  // type None
		inst->AddLocal(&Handler_607790, nullptr);  // type None
		inst->AddLocal(&Handler_5FF660, nullptr);  // type None
		inst->AddLocal(&Handler_5FF660, nullptr);  // type None
		inst->AddLocal(&Handler_5FF660, nullptr);  // type None
		inst->AddLocal(&Handler_609BC0, nullptr);  // type 0
		inst->AddLocal(&Handler_5FFC60, nullptr);  // type None
		inst->AddLocal(&Handler_5FFC60, nullptr);  // type None
		inst->AddLocal(&Handler_5FFC60, nullptr);  // type None
		inst->AddLocal(&Handler_5FFC60, nullptr);  // type None
		inst->AddLocal(&Handler_5FFC60, nullptr);  // type None
		inst->AddLocal(&Handler_5FFC60, nullptr);  // type None
		inst->AddLocal(&Handler_5FFC60, nullptr);  // type None
		inst->AddLocal(&Handler_5FFC60, nullptr);  // type None
		inst->AddLocal(&Handler_609DF0, nullptr);  // type None
		inst->AddLocal(&Handler_609DF0, nullptr);  // type None
		inst->AddLocal(&Handler_609DF0, nullptr);  // type None
		inst->AddLocal(&Handler_609DF0, nullptr);  // type None
		inst->AddLocal(&Handler_609DF0, nullptr);  // type None
		inst->AddLocal(&Handler_609DF0, nullptr);  // type None
		inst->AddLocal(&Handler_609DF0, nullptr);  // type None
		inst->AddLocal(&Handler_609DF0, nullptr);  // type None
		inst->AddLocal(&Handler_609DF0, nullptr);  // type None
		inst->AddLocal(&Handler_600DE0, nullptr);  // type None
		inst->AddLocal(&Handler_600DE0, nullptr);  // type None
		inst->AddLocal(&Handler_600DE0, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_601410, nullptr);  // type None
		inst->AddLocal(&Handler_5FEE00, nullptr);  // type 0
		inst->AddLocal(&Handler_6073D0, nullptr);  // type None
		inst->AddLocal(&Handler_6073D0, nullptr);  // type None
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_Take_A_Hit_Move_ctrl::Create();
