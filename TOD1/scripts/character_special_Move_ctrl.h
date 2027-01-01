class character_special_Move_ctrl : public Scriptbaked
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
	//  Port fallback for the wire hang/glide state: the native state starts a
	//  hang animation through positional script sends, but the port's motion
	//  layer ends up with no bound animation slot. Find the authored slot by
	//  name in the character's animation dictionary.
	static AnimSlot* FindAnimSlotByName(Node* root, const char* const wanted)
	{
		if (!root || !wanted || !tAnimSlot)
			return nullptr;
		Node* stack[512];
		int depth[512];
		int top = 0;
		stack[top] = root;
		depth[top++] = 0;
		int visited = 0;
		while (top > 0 && visited++ < 4000)
		{
			Node* const n = stack[--top];
			const int d = depth[top];
			if (!n || d > 8)
				continue;
			const char* const nm = n->GetName();
			if (nm && std::strcmp(nm, wanted) == 0 &&
			    n->m_ScriptEntity && EntityType::IsParentOf(tAnimSlot, n))
				return static_cast<AnimSlot*>(n);
			for (Node* c = n->m_FirstChild; c && top < 512; c = c->m_NextSibling)
			{
				stack[top] = c;
				depth[top++] = d + 1;
			}
		}
		return nullptr;
	}

	//  Bind the authored slide clip to the motion layer when the native wire
	//  state left it without a target. MM010 opens on a descending slide; the
	//  wire_glide clip is an in-place hang with straight legs. The slot's
	//  animation asset is already loaded from the player animation dictionary.
	static void BindWireGlideFallback(Node* motionLayer)
	{
		if (!motionLayer || !motionLayer->m_ScriptEntity)
			return;
		AnimLayer* const layer = static_cast<AnimLayer*>(motionLayer);
		if (layer->GetTargetAnimNode())
			return;
		//  AnimationDict/CommonAnimDict/BaseAnimDict are parameters of the
		//  motion layer itself (0x10/0x18/0x1C), not of its parent.
		Node* const animDict = ParamNode(motionLayer, 0x1c);
		AnimSlot* const slot = FindAnimSlotByName(animDict, "slide");
		if (!slot)
		{
			if (std::getenv("TOD_WIRE_TRACE"))
				LogDump::LogA("WIREBIND layer=%p dict=%p slot=null\n", (void*)layer, (void*)animDict);
			return;
		}
		slot->ResolveGamePivotIndex();
		if (std::getenv("TOD_WIRE_TRACE"))
		{
			int startArgs[4] = {}, endArgs[4] = {};
			slot->GetGamePivotStartPos(startArgs);
			slot->GetGamePivotEndPos(endArgs);
			LogDump::LogA("WIREBIND layer=%p slot=%p name=%s pivot=%d start=(%.2f,%.2f,%.2f) end=(%.2f,%.2f,%.2f)\n",
			              (void*)layer, (void*)slot, slot->GetName() ? slot->GetName() : "(null)",
			              slot->GetGamePivotIndex(),
			              *(float*)&startArgs[0], *(float*)&startArgs[1], *(float*)&startArgs[2],
			              *(float*)&endArgs[0], *(float*)&endArgs[1], *(float*)&endArgs[2]);
		}
		layer->SetCrossTarget1(slot);
		layer->SetCrossBlendSpeed(0.0f);
		layer->SetTargetCrossBlendFactor(1.0f);
		layer->SetWeight(1.0f);
		layer->SetIsPlaying(true);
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
	static Node* ParentNode(Node* node)
	{
		return node ? node->m_Parent : nullptr;
	}
	static MotionLayer* MotionParent(Node* node)
	{
		Node* const parent = ParentNode(node);
		return parent ? dynamic_cast<MotionLayer*>(parent) : nullptr;
	}
	static bool IsPlayerNode(Node* node)
	{
		return node && ParamWord(node, 0x20) == ParamWord(CommonScriptNode, 0x84);
	}

	//  Purpose: float sine polynomial (@0x465AA0, callee-free leaf;
	//  bird_aictrl Helper_465AA0 copy): sign/fold by pi, tiny-angle
	//  shortcut, else sign * r * poly(r^2).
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

	//  Purpose: float cosine (@0x4659A0): sinf(x + pi/2) via the
	//  sine leaf above (bird_aictrl Helper_4659A0 precedent).
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Purpose: quaternion slerp (@0x46C070, ECX = out buffer;
	//  camera_basic_ai Helper_46C070 copy): interpolates q0 -> q1
	//  by t, stored over q1, flipping q1's sign on negative dot.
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

	//  Purpose: matrix-to-quaternion conversion (@0x46BB10,
	//  bird_aictrl Helper_46BB10 copy): standard trace-based
	//  conversion. Input is a 4x4 row-major matrix (16 floats),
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

	//  Purpose: ListStorage-backed list access by
	//  GlobalScriptsArray type index (65 = list(entity),
	//  216 = list(integer), 334 = list(truth); port
	//  ListStorage representation as in powerup_ctrl).
	//  Element words are read/written at the start of each
	//  element slot (stride = *(type+0x24) dwords).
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
	static void ListSetByType(const int typeIndex, const uint32_t listWord, const int index, const uint32_t value)
	{
		std::vector<char>* const list = RawListByType(listWord);
		const int elemSize = ListElemSizeByType(typeIndex);
		if (!list || elemSize <= 0 || index < 0)
			return;
		const size_t stride = (size_t)elemSize * 4;
		if (((size_t)index + 1) * stride > list->size())
			return;
		*(uint32_t*)(list->data() + (size_t)index * stride) = value;
	}
	static void ListPushByType(const int typeIndex, const uint32_t listWord, const uint32_t value)
	{
		std::vector<char>* const list = RawListByType(listWord);
		const int elemSize = ListElemSizeByType(typeIndex);
		if (!list || elemSize <= 0)
			return;
		const size_t stride = (size_t)elemSize * 4;
		const size_t offset = list->size();
		list->resize(offset + stride);
		*(uint32_t*)(list->data() + offset) = value;
	}
	static void ListClearByType(const int typeIndex, const uint32_t listWord)
	{
		(void)typeIndex;
		std::vector<char>* const list = RawListByType(listWord);
		if (list)
			list->clear();
	}
	//  Purpose: struct word pair access for the params[0x14]
	//  heap struct (word0 at +0, word1 at +4) used by the
	//  216/334 list helpers below.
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

	//  Purpose: native @0x5EFEC0 (thread, unused): TriggerScript
	//  0x45/0x60 then 0x44/0x5F on the Cache params[0x78C] node,
	//  journal marker 0xD on the current node, store the y-word
	//  difference of the two trigger buffers into params[0x3C].
	static void Helper_5EFEC0(ScriptThread* thread, int)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const cache78c = ParamNode(CacheScriptNode, 0x78c);
		float buf45[4] = {};
		float buf44[4] = {};
		if (cache78c)
		{
			cache78c->TriggerScript(0x45, 0x60, (const uint8_t*)buf45);
			cache78c->TriggerScript(0x44, 0x5f, (const uint8_t*)buf44);
		}
		if (node)
			node->_86B4B0(0xd);
		SetParamFloat(node, 0x3c, buf45[1] - buf44[1]);
	}

	//  Purpose: native @0x5EFFF0 (thread, vec3* in/out with a
	//  fourth bound word): when params[0x34] is set, poll
	//  properties 0 and 2 on the params[0x34] node, sum them,
	//  reduce the y sum by params[0x3C] until it is <= the
	//  bound word, then re-poll property 0: when the reduced y
	//  is below (prop0.y - params[0x3C]) journal marker 0x10
	//  and clear params[0x48], else poll property 0 again, set
	//  y = (prop2.y + prop0.y) - 2*params[0x3C], journal 0x10
	//  and set params[0x48]. When params[0x34] is clear, take
	//  the world position of the params[0x20] node instead.
	//  The xyz result is stored back unless the thread gained
	//  a saved callstack meanwhile (port bail checks).
	static void Helper_5EFFF0(ScriptThread* thread, float* vec)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !vec)
			return;
		float result[3] = { 0.0f, 0.0f, 0.0f };
		if (ParamWord(node, 0x34) == 0)
		{
			Node* const target20 = ParamNode(node, 0x20);
			Vector4f wp;
			if (target20)
				target20->GetWorldPos(wp);
			if (thread->HasSavedCallStack())
				return;
			result[0] = wp.x;
			result[1] = wp.y;
			result[2] = wp.z;
		}
		else
		{
			Node* const target34 = ParamNode(node, 0x34);
			float p0[3] = {};
			float p2[3] = {};
			PollWords_869E80(target34, 0, (uint32_t*)p0);
			PollWords_869E80(target34, 2, (uint32_t*)p2);
			const float sumX = p2[0] + p0[0];
			const float sumZ = p2[2] + p0[2];
			float sumY = p2[1] + p0[1];
			const float step = ParamFloat(node, 0x3c);
			const float bound = vec[3];
			while (!(sumY - step < bound || sumY - step == bound))
				sumY -= step;
			float p0b[3] = {};
			PollWords_869E80(target34, 0, (uint32_t*)p0b);
			if (sumY < p0b[1] - step)
			{
				node->_86B4B0(0x10);
				SetParamWord(node, 0x48, 0);
			}
			else
			{
				float p0c[3] = {};
				PollWords_869E80(target34, 0, (uint32_t*)p0c);
				sumY = (p2[1] + p0c[1]) - step * 2.0f;
				node->_86B4B0(0x10);
				SetParamWord(node, 0x48, 1);
			}
			result[0] = sumX;
			result[1] = sumY;
			result[2] = sumZ;
		}
		vec[0] = result[0];
		vec[1] = result[1];
		vec[2] = result[2];
	}

	//  Purpose: native @0x5EFCF0 (thread, unused): poll property
	//  9 on the params[0x50] node (discarded), convert the local
	//  offset {0, -0.03f (player) / -0.06f, -0.75f, 0} to world
	//  space on the current node, poll property 9 again, read
	//  the world orientation, then SetWorldEndOrient /
	//  SetWorldEndPos on the parent MotionLayer. Bail-outs on
	//  the thread saved callstack between stages.
	static void Helper_5EFCF0(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		Node* const target50 = ParamNode(node, 0x50);
		uint32_t discard[3] = {};
		PollWords_869E80(target50, 9, discard);
		const float constY = IsPlayerNode(node) ? -0.03f : -0.06f;
		Vector4f inVec(0.0f, constY, -0.75f, 0.0f);
		Vector4f outVec;
		node->ConvertToWorldSpace(outVec, inVec);
		if (thread->HasSavedCallStack())
			return;
		PollWords_869E80(target50, 9, discard);
		float orient[4] = {};
		node->GetWorldOrient((int*)orient);
		if (thread->HasSavedCallStack())
			return;
		MotionLayer* const motion = MotionParent(node);
		if (motion)
		{
			motion->SetWorldEndOrient(*reinterpret_cast<Orientation*>(orient));
			motion->SetWorldEndPos(Vector4f(outVec.x, outVec.y, outVec.z, 0.0f));
		}
	}

	//  Purpose: native @0x5F0500 (thread, unused): clear
	//  Disable-style flag bit 2 via SetFlags(flags & 0xFFF - 4)
	//  on the params[0x1C] node's params[0x20]/[0x24] nodes
	//  when set; player -> send -14 {1} to the params[0x20]
	//  node; params[0x50] set -> TriggerGlobalScript 0x4D8 on
	//  the params[0x50] node; marker 0x13 + params[0x54] = 0;
	//  parent MotionLayer SetUpdateAbsolute(false);
	//  TriggerGlobalScript 0x183 on the params[0x58] (of
	//  params[0x20]) node; marker 0x11 +
	//  params[0x28]-node params[0x4C] = 0; marker 0x12 +
	//  params[0x50] = 0; player -> poll property 0 on the
	//  Cache params[0x264] params[0x10] node and
	//  TriggerGlobalScript 0x4D7 on it.
	static void Helper_5F0500(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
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
		if (IsPlayerNode(node))
		{
			int one = 1;
			SendScript_869E60(ParamNode(node, 0x20), -14, &one);
			if (thread->HasSavedCallStack())
				return;
		}
		if (ParamWord(node, 0x50) != 0)
		{
			Node* const target50 = ParamNode(node, 0x50);
			if (target50)
				target50->TriggerGlobalScript(0x4d8, nullptr);
			if (thread->HasSavedCallStack())
				return;
		}
		node->_86B4B0(0x13);
		SetParamWord(node, 0x54, 0);
		if (MotionLayer* const motion = MotionParent(node))
			motion->SetUpdateAbsolute(false);
		{
			Node* const target183 = ParamNode(ParamNode(node, 0x20), 0x58);
			if (target183)
				target183->TriggerGlobalScript(0x183, nullptr);
		}
		if (thread->HasSavedCallStack())
			return;
		{
			Node* const target28 = ParamNode(ParamNode(node, 0x20), 0x28);
			if (target28)
				target28->_86B4B0(0x11);
			SetParamWord(target28, 0x4c, 0);
		}
		node->_86B4B0(0x12);
		SetParamWord(node, 0x50, 0);
		if (IsPlayerNode(node))
		{
			Node* const cache264_10 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
			uint32_t discard[4] = {};
			PollWords_869E80(cache264_10, 0, discard);
			if (cache264_10)
				cache264_10->TriggerGlobalScript(0x4d7, nullptr);
		}
	}

	//  Purpose: native @0x5F6720 (thread, unused): marker 0x14,
	//  clear the type-216 list at params[0x58]; for each index
	//  below the Common params[0x16C] count whose type-334
	//  truth-list element (struct word1 of the params[0x1C]
	//  node's params[0x14] struct) is nonzero: marker 2,
	//  zero that truth element, marker 0x14, push the index
	//  onto the params[0x58] type-216 list.
	static void Helper_5F6720(ScriptThread* thread, int)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		node->_86B4B0(0x14);
		ListClearByType(216, ParamWord(node, 0x58));
		Node* const holder1c = ParamNode(node, 0x1c);
		const uint32_t structPtr = ParamWord(holder1c, 0x14);
		const uint32_t list334 = StructWord(structPtr, 4);
		const int count = (int)ParamWord(CommonScriptNode, 0x16c);
		for (int i = 0; i < count; ++i)
		{
			if (holder1c)
				holder1c->_86B4B0(2);
			if (ListElemByType(334, list334, i) == 0)
				continue;
			if (holder1c)
				holder1c->_86B4B0(2);
			ListSetByType(334, list334, i, 0);
			node->_86B4B0(0x14);
			ListPushByType(216, ParamWord(node, 0x58), (uint32_t)i);
		}
	}

	//  Purpose: native @0x5F6820 (thread, unused): marker
	//  0x14; for each element (an index) of the type-216 list
	//  at params[0x58]: marker 2 on the params[0x1C] node,
	//  marker 0x14, set the type-334 truth-list element at
	//  that index (struct word1) to 1; finally marker 0x14
	//  and clear the params[0x58] list.
	static void Helper_5F6820(ScriptThread* thread, int)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		node->_86B4B0(0x14);
		Node* const holder1c = ParamNode(node, 0x1c);
		const uint32_t structPtr = ParamWord(holder1c, 0x14);
		const uint32_t list334 = StructWord(structPtr, 4);
		const int count = ListCountByType(216, ParamWord(node, 0x58));
		for (int i = 0; i < count; ++i)
		{
			if (holder1c)
				holder1c->_86B4B0(2);
			node->_86B4B0(0x14);
			const uint32_t elem = ListElemByType(216, ParamWord(node, 0x58), i);
			ListSetByType(334, list334, (int)elem, 1);
		}
		node->_86B4B0(0x14);
		ListClearByType(216, ParamWord(node, 0x58));
	}

	//  Purpose: field_60 handler native @0x5EF480 (park
	//  handler): state 0 parks (state 1, Sleeping set /
	//  SleepRealTime clear, scene-time read when the old
	//  SleepRealTime bit was clear, deadline -1); states 1/2
	//  gate on 2 (@0x48E8F0: -1 pop @0x48E470, 1 stays, else
	//  parks); every other state pops.
	static void Handler_5EF480(ScriptThread* thread)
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

	//  Purpose: method 0x13C state @0x5EF4F0: pair-clear
	//  (@0x629490) the params[0x34] and params[0x50] node
	//  words (marker 0xB / 0x12 journals), bailing to
	//  Decrease when the thread gained a saved callstack.
	static void State_5EF4F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			uint32_t pair[2] = { ParamWord(node, 0x34), ParamWord(node, 0x34) };
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			if (node)
				node->_86B4B0(0xb);
			SetParamWord(node, 0x34, pair[0]);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t pair[2] = { ParamWord(node, 0x50), ParamWord(node, 0x50) };
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			if (node)
				node->_86B4B0(0x12);
			SetParamWord(node, 0x50, pair[0]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x4CD state @0x5EF580: marker 0xB on
	//  the current node, params[0x34] = 0, Decrease.
	static void State_5EF580(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0xb);
		SetParamWord(node, 0x34, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x11E state @0x5EF5B0: latch the
	//  grandparent node (parent->parent->parent) and its
	//  params[0x68]/[0x60]/[0x6C] words into
	//  params[0x20]/[0x14]/[0x18]/[0x1C] (markers 6/3/4/5).
	static void State_5EF5B0(ScriptThread* thread, void*)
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
		SetParamWord(node, 0x18, ParamWord(gp, 0x60));
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x1c, ParamWord(gp, 0x6c));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x59C state @0x5EF620: marker 2,
	//  params[0x10] = 0; when params[0x0C] is one of
	//  0xC/0xD/0x11/0x2B/0x10, marker 2 again and
	//  params[0x10] = 1; Decrease.
	static void State_5EF620(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(2);
		SetParamWord(node, 0x10, 0);
		const uint32_t mode = ParamWord(node, 0xc);
		if (mode == 0xc || mode == 0xd || mode == 0x11 || mode == 0x2b || mode == 0x10)
		{
			if (node)
				node->_86B4B0(2);
			SetParamWord(node, 0x10, 1);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x13A state @0x5F04C0: marker 0x12,
	//  params[0x50] = 0, Helper_5EFEC0, Decrease.
	static void State_5F04C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x12);
		SetParamWord(node, 0x50, 0);
		Helper_5EFEC0(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x313 state @0x5EFA40: parent
	//  MotionLayer SetUpdateAbsolute(false); marker 8,
	//  params[0x28] = 0; marker 0x23 on the params[0x14]
	//  node with its params+0x108 zeroed (zero vec4 global),
	//  marker 0x26 likewise at +0x12C; send -36 {0,0} to the
	//  callstack node; Decrease.
	static void State_5EFA40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (MotionLayer* const motion = MotionParent(node))
			motion->SetUpdateAbsolute(false);
		if (node)
			node->_86B4B0(8);
		SetParamWord(node, 0x28, 0);
		Node* const node14 = ParamNode(node, 0x14);
		if (node14)
			node14->_86B4B0(0x23);
		SetParamWord(node14, 0x108, 0);
		SetParamWord(node14, 0x10c, 0);
		SetParamWord(node14, 0x110, 0);
		if (node14)
			node14->_86B4B0(0x26);
		SetParamWord(node14, 0x12c, 0);
		SetParamWord(node14, 0x130, 0);
		SetParamWord(node14, 0x134, 0);
		uint32_t buf[2] = { 0, 0 };
		SendScript_869E60(thread->CurrentCallStackNode(), -36, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5B6 state @0x5EFB80: send -11 (null)
	//  to the params[0x14] node; on the params[0x20]
	//  params[0x58] node CallPropertySetter(0xA2B, 0.0f) and
	//  AddScriptProperty(5, 25.0f); markers 0x2B/0x2C on the
	//  callstack node zero params[0xFC] / set params[0x100];
	//  TriggerGlobalScript 0x5BB on the 0x58 node; when
	//  params[0x18] is set, send -16 {0,2}, -11 {quat,2} and
	//  -5 (null) to the params[0x18] node (bail-outs between);
	//  send -36 {2,30} to the callstack node; Decrease.
	static void State_5EFB80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript_869E60(ParamNode(node, 0x14), -11, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const target58 = ParamNode(ParamNode(node, 0x20), 0x58);
		{
			float zero = 0.0f;
			if (target58)
				target58->CallPropertySetter(0xa2b, &zero);
			float v25 = 25.0f;
			if (target58)
				target58->AddScriptProperty(5, reinterpret_cast<const uint32_t*>(&v25));
		}
		Node* const stackNode = thread->CurrentCallStackNode();
		if (stackNode)
			stackNode->_86B4B0(0x2b);
		SetParamWord(stackNode, 0xfc, 0);
		if (stackNode)
			stackNode->_86B4B0(0x2c);
		SetParamWord(stackNode, 0x100, 1);
		if (target58)
			target58->TriggerGlobalScript(0x5bb, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node, 0x18) != 0)
		{
			Node* const node18 = ParamNode(node, 0x18);
			uint32_t buf0[2] = { 0, 2 };
			SendScript_869E60(node18, -16, buf0);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			uint32_t bufQ[5] = { ParamWord(node18, 0x10), ParamWord(node18, 0x14), ParamWord(node18, 0x18), ParamWord(node18, 0x1c), 2 };
			SendScript_869E60(node18, -11, bufQ);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			SendScript_869E60(node18, -5, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		uint32_t buf[2] = { 2, 30 };
		SendScript_869E60(stackNode, -36, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x313 state @0x5F7610: marker 9 on
	//  the parent node, parent params[0x34] = 0, install
	//  Handler_5F0C40 (next Handler_5F6940) via
	//  StoreMethodInformation(self, -1, next, node,
	//  GlobalScriptsArray[214]) (@0x48CDF0), Decrease.
	static void State_5F7610(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (parent)
			parent->_86B4B0(9);
		SetParamWord(parent, 0x34, 0);
		thread->StoreMethodInformation(&Handler_5F0C40, -1, &Handler_5F6940, node, (Scriptbaked*)GlobalScriptsArray[214]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x183 state @0x5F6630: Helper_5F0500,
	//  then (no saved callstack) send -36 {0,0} to the
	//  parent node; Decrease.
	static void State_5F6630(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_5F0500(thread, 0);
		if (!thread->HasSavedCallStack())
		{
			uint32_t buf[2] = { 0, 0 };
			SendScript_869E60(ParentNode(node), -36, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x1B9 state @0x5F6700: Helper_5EFCF0,
	//  Decrease.
	static void State_5F6700(ScriptThread* thread, void*)
	{
		Helper_5EFCF0(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x218 state @0x5F66E0: send -59
	//  (null) to the callstack node, Decrease.
	static void State_5F66E0(ScriptThread* thread, void*)
	{
		SendScript_869E60(thread->CurrentCallStackNode(), -59, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x299 state @0x5F6680: slot0 = 1,
	//  slot1 = -100, Decrease.
	static void State_5F6680(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 1;
		thread->CurrentLocalSlot(1) = -100;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x29F state @0x5F66B0: slot0 = 0,
	//  slot1 = -100, Decrease.
	static void State_5F66B0(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 0;
		thread->CurrentLocalSlot(1) = -100;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x59E state @0x5F65C0: player ->
	//  send -14 {1} to the params[0x20] node (bail);
	//  Helper_5F0500; when no saved callstack, reinstall
	//  Handler_5F58A0 with no next handler
	//  (StoreMethodInformation(self, -1, null, node, null));
	//  Decrease.
	static void State_5F65C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (IsPlayerNode(node))
		{
			int one = 1;
			SendScript_869E60(ParamNode(node, 0x20), -14, &one);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		Helper_5F0500(thread, 0);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_5F58A0, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x1D7 state @0x5F68F0: marker 0x14;
	//  when the type-216 list count at params[0x58] is
	//  positive, Helper_5F6820; Decrease.
	static void State_5F68F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x14);
		const int count = ListCountByType(216, ParamWord(node, 0x58));
		if (count > 0)
			Helper_5F6820(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5AF state @0x5F4940: send -5 (null)
	//  to the Cache params[0x280] node; marker 5 on the
	//  params[0x14] node, its params[0x38] = 0; when
	//  params[0x18] is set, send -16 {0,2}, -11 {quat,2} and
	//  -5 (null) to the params[0x18] node (bail-outs between);
	//  send -36 {0,0} to the callstack node; Decrease.
	static void State_5F4940(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -5, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const node14 = ParamNode(node, 0x14);
		if (node14)
			node14->_86B4B0(5);
		SetParamWord(node14, 0x38, 0);
		if (ParamWord(node, 0x18) != 0)
		{
			Node* const node18 = ParamNode(node, 0x18);
			uint32_t buf0[2] = { 0, 2 };
			SendScript_869E60(node18, -16, buf0);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			uint32_t bufQ[5] = { ParamWord(node18, 0x10), ParamWord(node18, 0x14), ParamWord(node18, 0x18), ParamWord(node18, 0x1c), 2 };
			SendScript_869E60(node18, -11, bufQ);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			SendScript_869E60(node18, -5, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		uint32_t buf[2] = { 0, 0 };
		SendScript_869E60(thread->CurrentCallStackNode(), -36, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x413 state @0x5F55A0:
	//  TriggerGlobalScript 0x5BA (null) on the current node,
	//  Decrease.
	static void State_5F55A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x5ba, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5BE state @0x5F57A0: unchecked
	//  dispatch index 0x5E with {Cache params[0x7A4], -1} on
	//  the parent node (@0x86A250), Decrease.
	static void State_5F57A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7a4), 0xffffffff };
		Node* const parent = ParentNode(node);
		if (parent)
			parent->_86A250(0x5e, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5BE state @0x5F4240 sibling body
	//  (same {Cache params[0x7A4], -1} dispatch on the
	//  parent node), Decrease. (Registered for method
	//  0x5BE thread @0x5F7660.)
	static void State_5F4240(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7a4), 0xffffffff };
		Node* const parent = ParentNode(node);
		if (parent)
			parent->_86A250(0x5e, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5BF state @0x5F57E0: player ->
	//  send -11 {0} to the Cache params[0x280] node (bail);
	//  send -22 (null) to the params[0x20] params[0x4C] node
	//  (bail); dispatch 0x5E {Cache params[0x7A0], -1} on the
	//  parent node (bail); marker 10, params[0x30] = 0;
	//  Decrease.
	static void State_5F57E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (IsPlayerNode(node))
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -11, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		SendScript_869E60(ParamNode(ParamNode(node, 0x20), 0x4c), -22, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7a0), 0xffffffff };
			Node* const parent = ParentNode(node);
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(10);
		SetParamWord(node, 0x30, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5BD state @0x5F55C0: parent
	//  params[0x88]==1 branch by parent params[0x8C]:
	//  (==1 && params[0x30]==0) player -> send -11 {1} to
	//  Cache280 node (bail), dispatch 0x5E {Cache7A8,Cache210}
	//  on parent (bail), marker 10 + params[0x30]=1;
	//  (==0) dispatch 0x5E {Cache7AC,Cache214} on parent
	//  (bail); (==4 && params[0x30]==0) player -> send -11
	//  {1} to Cache280 (bail), dispatch 0x5E {Cache7A8,
	//  Cache210} on parent (bail), marker 10 + params[0x30]=1.
	//  Then parent params[0x88]==4 -> marker 0x2B on parent,
	//  parent params[0xFC] = 0, TriggerGlobalScript 0x5BA on
	//  the current node. Decrease.
	static void State_5F55C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		auto dispatch7A8 = [&]() {
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7a8), ParamWord(CacheScriptNode, 0x210) };
			if (parent)
				parent->_86A250(0x5e, buf);
		};
		auto playerSend1 = [&]() -> bool {
			if (!IsPlayerNode(node))
				return true;
			uint32_t buf[1] = { 1 };
			SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -11, buf);
			return !thread->HasSavedCallStack();
		};
		if (ParamWord(parent, 0x88) == 1)
		{
			const uint32_t mode8c = ParamWord(parent, 0x8c);
			if (mode8c == 1 && ParamWord(node, 0x30) == 0)
			{
				if (!playerSend1())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				dispatch7A8();
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				if (node)
					node->_86B4B0(10);
				SetParamWord(node, 0x30, 1);
			}
			else if (mode8c == 0)
			{
				uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7ac), ParamWord(CacheScriptNode, 0x214) };
				if (parent)
					parent->_86A250(0x5e, buf);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			if (ParamWord(parent, 0x8c) == 4 && ParamWord(node, 0x30) == 0)
			{
				if (!playerSend1())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				dispatch7A8();
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				if (node)
					node->_86B4B0(10);
				SetParamWord(node, 0x30, 1);
			}
		}
		if (ParamWord(parent, 0x88) == 4)
		{
			if (parent)
				parent->_86B4B0(0x2b);
			SetParamWord(parent, 0xfc, 0);
			if (node)
				node->TriggerGlobalScript(0x5ba, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5BF state @0x5F4280: send -22
	//  (null) to the params[0x20] params[0x4C] node (bail);
	//  dispatch 0x5E {Cache params[0x7A0], -1} on the parent
	//  node (bail); marker 10, params[0x30] = 0; Decrease.
	static void State_5F4280(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript_869E60(ParamNode(ParamNode(node, 0x20), 0x4c), -22, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7a0), 0xffffffff };
			Node* const parent = ParentNode(node);
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(10);
		SetParamWord(node, 0x30, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5BD state @0x5F40E0: parent
	//  params[0x88]==1 -> TriggerGlobalScript 0x27B on the
	//  params[0x20] params[0x58] node (bail), send -22 to
	//  the params[0x20] params[0x4C] node (bail), then by
	//  parent params[0x8C]: (==1 && params[0x30]==0)
	//  dispatch 0x5E {Cache7A8,Cache210} on parent (bail),
	//  marker 10 + params[0x30]=1; (==0) dispatch 0x5E
	//  {Cache7AC,Cache214} on parent (bail); (==4 &&
	//  params[0x30]==0) dispatch 0x5E {Cache7A8,Cache20C}
	//  on parent (bail), marker 10 + params[0x30]=1.
	//  Decrease.
	static void State_5F40E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (ParamWord(parent, 0x88) != 1)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			Node* const target58 = ParamNode(ParamNode(node, 0x20), 0x58);
			if (target58)
				target58->TriggerGlobalScript(0x27b, nullptr);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		SendScript_869E60(ParamNode(ParamNode(node, 0x20), 0x4c), -22, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t mode8c = ParamWord(parent, 0x8c);
		if (mode8c == 1 && ParamWord(node, 0x30) == 0)
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7a8), ParamWord(CacheScriptNode, 0x210) };
			if (parent)
				parent->_86A250(0x5e, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (node)
				node->_86B4B0(10);
			SetParamWord(node, 0x30, 1);
		}
		else if (mode8c == 0)
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7ac), ParamWord(CacheScriptNode, 0x214) };
			if (parent)
				parent->_86A250(0x5e, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (ParamWord(parent, 0x8c) == 4 && ParamWord(node, 0x30) == 0)
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7a8), ParamWord(CacheScriptNode, 0x20c) };
			if (parent)
				parent->_86A250(0x5e, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (node)
				node->_86B4B0(10);
			SetParamWord(node, 0x30, 1);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5AE state @0x5F4A40: when the
	//  params[0x14] node's params[0x38] word is set (and the
	//  tSTRING PerformOperation(2) "Wire" gate buffer is
	//  nonzero; modelled player_ai-style): rotate the
	//  params[0x48..50] vector by -pi/2 with an eps snap
	//  ([0x9BFD08]) into slots 0-3, conjugate-multiply it
	//  with the params[0x108..10] vec3 into a scaled
	//  (x0.35, negated) velocity stored at params[0x108],
	//  copy params[0xA4..AC] to params[0xD0..D], marker 5
	//  on parent with params[0x24] = 8, marker 5 on the
	//  params[0x14] node with params[0x38] = 0, send -5 to
	//  Cache280 node; when the params[0x20] params[0x70]
	//  word is set send -12 (null) to it; send -36 {0,9} to
	//  the parent node. Decrease.
	static void State_5F4A40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		const uint32_t flag38 = ParamWord(node14, 0x38);
		int strBuf[4] = { (int)(uintptr_t)node, 0, (int)(uintptr_t)"Wire", (int)(uintptr_t)thread };
		if (tSTRING)
			tSTRING->PerformOperation(2, strBuf);
		if (flag38 != 0 && strBuf[0] != 0)
		{
			float qx = ParamFloat(node14, 0x48);
			float qy = ParamFloat(node14, 0x4c);
			float qz = ParamFloat(node14, 0x50);
			const float c = Helper_4659A0(-1.5707963705062866f);
			const float s = Helper_465AA0(-1.5707963705062866f);
			const float cs = (1.1920929e-07f <= fabsf(c)) ? c : 0.0f;
			const float sn = (1.1920929e-07f <= fabsf(s)) ? s : 0.0f;
			qx *= sn;
			qy *= sn;
			qz *= sn;
			float& s0 = *reinterpret_cast<float*>(&thread->CurrentLocalSlot(0));
			float& s1 = *reinterpret_cast<float*>(&thread->CurrentLocalSlot(1));
			float& s2 = *reinterpret_cast<float*>(&thread->CurrentLocalSlot(2));
			float& s3 = *reinterpret_cast<float*>(&thread->CurrentLocalSlot(3));
			s0 = qx;
			s1 = qy;
			s2 = qz;
			s3 = cs;
			const float vx = ParamFloat(node14, 0x108);
			const float vy = ParamFloat(node14, 0x10c);
			const float vz = ParamFloat(node14, 0x110);
			const float invLen = 1.0f / sqrtf(qy * qy + qz * qz + cs * cs + qx * qx);
			const float nx = -qx * invLen;
			const float ny = -qy * invLen;
			const float nz = -qz * invLen;
			const float nw = cs * invLen;
			const float rx = nw * vx + nx * 0.0f + (vz * ny - nz * vy);
			const float ry = vy * nw + ny * 0.0f + (nz * vx - vz * nx);
			const float rz = vz * nw + nz * 0.0f + (vx * nx - vy * 0.0f);
			const float rw = nw * 0.0f - (vx * nx + vy * nz + vz * ny);
			if (node14)
				node14->_86B4B0(0x23);
			SetParamFloat(node14, 0x108, 0.0f - (rw * qx + cs * rx + (ry * qz - rz * qy)) * 0.35f);
			SetParamFloat(node14, 0x10c, 0.0f - (rw * qy + ry * cs + (rz * qx - qz * rx)) * 0.35f);
			SetParamFloat(node14, 0x110, 0.0f - (rw * qz + rz * cs + (qy * rx - ry * qx)) * 0.35f);
			{
				const uint32_t a4 = ParamWord(node14, 0xa4);
				const uint32_t a8 = ParamWord(node14, 0xa8);
				const uint32_t ac = ParamWord(node14, 0xac);
				if (node14)
					node14->_86B4B0(0x1d);
				SetParamWord(node14, 0xd0, a4);
				SetParamWord(node14, 0xd4, a8);
				SetParamWord(node14, 0xd8, ac);
			}
			Node* const parent = ParentNode(node);
			if (parent)
				parent->_86B4B0(5);
			SetParamWord(parent, 0x24, 8);
			if (node14)
				node14->_86B4B0(5);
			SetParamWord(node14, 0x38, 0);
			SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -5, nullptr);
			if (!thread->HasSavedCallStack())
			{
				if (ParamWord(ParamNode(node, 0x20), 0x70) != 0)
				{
					SendScript_869E60(ParamNode(ParamNode(node, 0x20), 0x70), -12, nullptr);
					if (thread->HasSavedCallStack())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
				uint32_t buf[2] = { 0, 9 };
				SendScript_869E60(parent, -36, buf);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5BA state @0x5F5260: when the
	//  parent params[0xFC] is clear: slots 4-6 = the
	//  params[0x14] params[0x108..110] vec3 with slot5
	//  boosted by 0.8*length; marker 0x23, params[0x108] +=
	//  0.4*slots; marker 5 on parent with params[0x24] = 8;
	//  marker 5 on the params[0x14] node with
	//  params[0x38] = 0; TriggerGlobalScript 0x5B6 on the
	//  current node. Decrease.
	static void State_5F5260(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = ParentNode(node);
		if (ParamWord(parent, 0xfc) == 0)
		{
			Node* const node14 = ParamNode(node, 0x14);
			float& s4 = *reinterpret_cast<float*>(&thread->CurrentLocalSlot(4));
			float& s5 = *reinterpret_cast<float*>(&thread->CurrentLocalSlot(5));
			float& s6 = *reinterpret_cast<float*>(&thread->CurrentLocalSlot(6));
			s4 = ParamFloat(node14, 0x108);
			s5 = ParamFloat(node14, 0x10c);
			s6 = ParamFloat(node14, 0x110);
			s5 = sqrtf(s4 * s4 + s5 * s5 + s6 * s6) * 0.8f + s5;
			if (node14)
				node14->_86B4B0(0x23);
			SetParamFloat(node14, 0x108, s4 * 0.4f + ParamFloat(node14, 0x108));
			SetParamFloat(node14, 0x10c, s5 * 0.4f + ParamFloat(node14, 0x10c));
			SetParamFloat(node14, 0x110, s6 * 0.4f + ParamFloat(node14, 0x110));
			if (parent)
				parent->_86B4B0(5);
			SetParamWord(parent, 0x24, 8);
			if (node14)
				node14->_86B4B0(5);
			SetParamWord(node14, 0x38, 0);
			if (node)
				node->TriggerGlobalScript(0x5b6, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x313 state @0x5FA340: slot0 =
	//  Cache params[0x78C] word; CallPropertySetter(0x79,
	//  100.0f) on the slot0 node; dispatch 0x5E
	//  {slot0, -1} on the parent node; when no saved
	//  callstack, install Handler_5F0680 (next
	//  Handler_5F8FB0); Decrease.
	static void State_5FA340(ScriptThread* thread, void*)
	{
		if (std::getenv("TOD_WIRE_TRACE"))
		{
			static bool loggedEntry = false;
			if (!loggedEntry) { loggedEntry = true; LogDump::LogA("WIREHANDLER State_5FA340 entered (installs 5F0680 -> 5F8FB0)\n"); }
		}
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->CurrentLocalSlot(0) = (int)ParamWord(CacheScriptNode, 0x78c);
		Node* const slot0Node = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(0);
		{
			float v100 = 100.0f;
			if (slot0Node)
				slot0Node->CallPropertySetter(0x79, &v100);
		}
		{
			uint32_t buf[2] = { (uint32_t)(uintptr_t)slot0Node, 0xffffffff };
			Node* const parent = ParentNode(node);
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_5F0680, -1, &Handler_5F8FB0, node, (Scriptbaked*)GlobalScriptsArray[214]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x59E state @0x5FB720: when the
	//  params[0x20] params[0x24] word is set,
	//  TriggerGlobalScript 0x337 on that node (bail); when
	//  params[0x18] is set, send -15 (null) to the
	//  params[0x18] node (bail); install Handler_5FB2E0
	//  with no next handler and no script
	//  (StoreMethodInformation(self, -1, null, node, null));
	//  Decrease.
	static void State_5FB720(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(ParamNode(node, 0x20), 0x24) != 0)
		{
			Node* const target = ParamNode(ParamNode(node, 0x20), 0x24);
			if (target)
				target->TriggerGlobalScript(0x337, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (ParamWord(node, 0x18) != 0)
		{
			SendScript_869E60(ParamNode(node, 0x18), -15, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		thread->StoreMethodInformation(&Handler_5FB2E0, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: shared tail of the mode-install states
	//  (@0x5FB790/@0x5FBB40/@0x5FB860 mode switch): by
	//  params[0x0C] mode 0xC/0xD/0x10 (marker 0xE/0xF writes
	//  to params[0x40]/[0x44], next = Handler_5FB2E0),
	//  0x11 (next = Handler_5F8880), 0x2B (next =
	//  Handler_5F58A0), other modes install nothing.
	//  Returns true when an install was performed.
	static bool ModeInstallCommon(ScriptThread* thread, void (*selfHandler)(ScriptThread*), Node* node, Scriptbaked* script)
	{
		const uint32_t mode = ParamWord(node, 0xc);
		void (*nextHandler)(ScriptThread*) = nullptr;
		if (mode == 0xc)
		{
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x40, 1);
			nextHandler = &Handler_5FB2E0;
		}
		else if (mode == 0xd)
		{
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x40, 0);
			nextHandler = &Handler_5FB2E0;
		}
		else if (mode == 0x11)
		{
			nextHandler = &Handler_5F8880;
		}
		else if (mode == 0x2b)
		{
			nextHandler = &Handler_5F58A0;
		}
		else if (mode == 0x10)
		{
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x40, 1);
			if (node)
				node->_86B4B0(0xf);
			SetParamWord(node, 0x44, 1);
			nextHandler = &Handler_5FB2E0;
		}
		else
		{
			return false;
		}
		thread->StoreMethodInformation(selfHandler, -1, nextHandler, node, script);
		return true;
	}

	//  Purpose: method 0x59D state @0x5FB790: mode-install
	//  (ModeInstallCommon) reinstalling Handler_5FB2E0 with
	//  GlobalScriptsArray[214]; Decrease.
	static void State_5FB790(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		ModeInstallCommon(thread, &Handler_5FB2E0, node, (Scriptbaked*)GlobalScriptsArray[214]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x59D state @0x5FB860: when
	//  params[0x18] is set, send -16 {0,2}, -11 {quat,2},
	//  -5 (null) to the params[0x18] node (bail-outs);
	//  send -11 (null) to the params[0x14] node (bail); on
	//  the params[0x20] params[0x58] node
	//  CallPropertySetter(0xA2B, 0.0f) + AddScriptProperty
	//  (5, 25.0f); Helper_5F6820 (bail); mode-install
	//  reinstalling Handler_5F8880 with
	//  GlobalScriptsArray[214]; Decrease.
	static void State_5FB860(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x18) != 0)
		{
			Node* const node18 = ParamNode(node, 0x18);
			uint32_t buf0[2] = { 0, 2 };
			SendScript_869E60(node18, -16, buf0);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			uint32_t bufQ[5] = { ParamWord(node18, 0x10), ParamWord(node18, 0x14), ParamWord(node18, 0x18), ParamWord(node18, 0x1c), 2 };
			SendScript_869E60(node18, -11, bufQ);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			SendScript_869E60(node18, -5, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		SendScript_869E60(ParamNode(node, 0x14), -11, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			Node* const target58 = ParamNode(ParamNode(node, 0x20), 0x58);
			float zero = 0.0f;
			if (target58)
				target58->CallPropertySetter(0xa2b, &zero);
			float v25 = 25.0f;
			if (target58)
				target58->AddScriptProperty(5, reinterpret_cast<const uint32_t*>(&v25));
		}
		Helper_5F6820(thread, 0);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		ModeInstallCommon(thread, &Handler_5F8880, node, (Scriptbaked*)GlobalScriptsArray[214]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x59E state @0x5F8E80: send -11
	//  (null) to the params[0x14] node (bail); on the
	//  params[0x20] params[0x58] node
	//  CallPropertySetter(0xA2B, 0.0f) + AddScriptProperty
	//  (5, 25.0f); Helper_5F6820 (bail); when params[0x18]
	//  is set, send -16 {0,2}, -11 {quat,2}, -5 (null) to
	//  the params[0x18] node (bail-outs); reinstall
	//  Handler_5F8880 with no next handler
	//  (StoreMethodInformation(self, -1, null, node, null));
	//  Decrease.
	static void State_5F8E80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript_869E60(ParamNode(node, 0x14), -11, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			Node* const target58 = ParamNode(ParamNode(node, 0x20), 0x58);
			float zero = 0.0f;
			if (target58)
				target58->CallPropertySetter(0xa2b, &zero);
			float v25 = 25.0f;
			if (target58)
				target58->AddScriptProperty(5, reinterpret_cast<const uint32_t*>(&v25));
		}
		Helper_5F6820(thread, 0);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node, 0x18) != 0)
		{
			Node* const node18 = ParamNode(node, 0x18);
			uint32_t buf0[2] = { 0, 2 };
			SendScript_869E60(node18, -16, buf0);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			uint32_t bufQ[5] = { ParamWord(node18, 0x10), ParamWord(node18, 0x14), ParamWord(node18, 0x18), ParamWord(node18, 0x1c), 2 };
			SendScript_869E60(node18, -11, bufQ);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			SendScript_869E60(node18, -5, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		thread->StoreMethodInformation(&Handler_5F8880, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x59D state @0x5FBA30: player ->
	//  send -14 {1} to the params[0x20] node (bail);
	//  Helper_5F0500 (bail); mode-install reinstalling
	//  Handler_5F58A0 with GlobalScriptsArray[214];
	//  Decrease.
	static void State_5FBA30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (IsPlayerNode(node))
		{
			int one = 1;
			SendScript_869E60(ParamNode(node, 0x20), -14, &one);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		Helper_5F0500(thread, 0);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		ModeInstallCommon(thread, &Handler_5F58A0, node, (Scriptbaked*)GlobalScriptsArray[214]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x59D state @0x5FBB40 (native head;
	//  the registration ctor follows in the binary): send
	//  -11 (null) to the params[0x14] node (bail); when
	//  params[0x50] set and params[0x54]==1, Helper_5F0500
	//  (bail); mode-install installing Handler_5EF480
	//  (a2 = 0, @0x48CE10 wrapper) with
	//  GlobalScriptsArray[214]; Decrease.
	static void State_5FBB40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript_869E60(ParamNode(node, 0x14), -11, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node, 0x50) != 0 && ParamWord(node, 0x54) == 1)
		{
			Helper_5F0500(thread, 0);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			const uint32_t mode = ParamWord(node, 0xc);
			void (*nextHandler)(ScriptThread*) = nullptr;
			bool doInstall = true;
			if (mode == 0xc)
			{
				if (node)
					node->_86B4B0(0xe);
				SetParamWord(node, 0x40, 1);
				if (node)
					node->_86B4B0(0xf);
				SetParamWord(node, 0x44, 0);
				nextHandler = &Handler_5FB2E0;
			}
			else if (mode == 0xd)
			{
				if (node)
					node->_86B4B0(0xe);
				SetParamWord(node, 0x40, 0);
				if (node)
					node->_86B4B0(0xf);
				SetParamWord(node, 0x44, 0);
				nextHandler = &Handler_5FB2E0;
			}
			else if (mode == 0x11)
			{
				nextHandler = &Handler_5F8880;
			}
			else if (mode == 0x2b)
			{
				nextHandler = &Handler_5F58A0;
			}
			else if (mode == 0x10)
			{
				if (node)
					node->_86B4B0(0xe);
				SetParamWord(node, 0x40, 1);
				if (node)
					node->_86B4B0(0xf);
				SetParamWord(node, 0x44, 1);
				nextHandler = &Handler_5FB2E0;
			}
			else
			{
				doInstall = false;
			}
			if (doInstall)
				thread->StoreMethodInformation(&Handler_5EF480, 0, nextHandler, node, (Scriptbaked*)GlobalScriptsArray[214]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: Handler native @0x5EF680 (thread handler for
	//  method 0x313): jump table @0x5EFA24, states 0..5.
	//  State 0: marker 9, params[0x2C] = 0, marker 0xF on
	//  parent with parent params[0x6C] = 0x10; params[0x18]
	//  set -> send -10 {2.5f, 0} to it, gate 1. Shared quat
	//  block: rotate the params[0x18] node's params quat by
	//  0.0785398 rad about z (sin/cos @0x465AA0/@0x4659A0),
	//  send -11 {result, 0} to it, gate 2. LAB_5EF992:
	//  dispatch 0x5E {Cache790, Cache1FC} on parent, gate 3,
	//  state 4 + SetSleepTime(-1.0f). States 4/5 gate 5 then
	//  pop (@0x48E470, no stack decrement).
	static void Handler_5EF680(ScriptThread* thread)
	{
		if (std::getenv("TOD_WIRE_TRACE"))
		{
			static int lastState = -2;
			const int traceState = thread->CurrentStackState();
			if (traceState != lastState)
			{
				lastState = traceState;
				LogDump::LogA("WIREHANDLER 5EF680 state=%d\n", traceState);
			}
		}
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
		if (state == 0)
		{
			if (node)
				node->_86B4B0(9);
			SetParamWord(node, 0x2c, 0);
			Node* const parent = ParentNode(node);
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0x10);
			if (ParamWord(node, 0x18) != 0)
			{
				uint32_t buf[2] = { 0x40200000, 0 };
				SendScript_869E60(ParamNode(node, 0x18), -10, buf);
				if (!gate(1))
					return;
				goto QuatBlock;
			}
			goto Lab992;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto QuatBlock;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Lab992;
		}
		//  state == 3
		if (!gate(3))
			return;
		thread->SetCurrentStackState(4);
		thread->SetSleepTime(-1.0f, false);
		return;
	QuatBlock:
		{
			Node* const src = ParamNode(node, 0x18);
			const float qx = ParamFloat(src, 0x10);
			const float qy = ParamFloat(src, 0x14);
			const float qz = ParamFloat(src, 0x18);
			const float qw = ParamFloat(src, 0x1c);
			float orientTmp[4] = {};
			if (node)
				node->GetOrient(*reinterpret_cast<Orientation*>(orientTmp));
			const float c = Helper_4659A0(0.07853981852531433f);
			const float s = Helper_465AA0(0.07853981852531433f);
			uint32_t buf[5];
			float res[4];
			res[0] = qw * s + qx * c + (qy * 0.0f - qz * 0.0f);
			res[1] = qw * 0.0f + qy * c + (qz * s - qx * 0.0f);
			res[2] = qw * 0.0f + qz * c + (qx * 0.0f - qy * s);
			res[3] = qw * c - (qx * s + qy * 0.0f + qz * 0.0f);
			std::memcpy(buf, res, sizeof(res));
			buf[4] = 0;
			SendScript_869E60(src, -11, buf);
		}
		if (!gate(2))
			return;
	Lab992:
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x790), ParamWord(CacheScriptNode, 0x1fc) };
			Node* const parent = ParentNode(node);
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(3))
			return;
		thread->SetCurrentStackState(4);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: Handler native @0x5F0680 (thread handler for
	//  method 0x313): jump table @0x5F0C14, states 0..9,
	//  8 stack words. State 0 adjusts 8; params[0x18] set ->
	//  send -5 to it, gate 1, send -11 {0,0,0,1,2} to it,
	//  gate 2. LAB_5F074E: markers 8/9 zero params[0x28]/
	//  [0x2C], slots 1-3 = world pos of the params[0x20]
	//  node, gate 3, Helper_5EFFF0 on slots 1-3 into slots
	//  4-6, gate 4, dispatch 0x5E {Cache79C, Cache1FC} on
	//  parent, gate 5, slot7 = 0. LAB_5F0B3B (states 8/9,
	//  gate 9): slot7 += TimePassed*5; >= 1 -> SetWorldEndPos
	//  (slots 4-6) on parent MotionLayer, marker 0xF parent
	//  params[0x6C] = 0xF, state 6 + SetSleepTime(-1.0f).
	//  LAB_5F0901 (states 6/7, gate 7): lerp slots 1-6 by
	//  slot7, SetWorldEndPos, state 8 + frame-wait tail.
	//  Pop tail: stack -= 8, pop.
	static void Handler_5F0680(ScriptThread* thread)
	{
		if (std::getenv("TOD_WIRE_TRACE"))
		{
			static bool loggedEntry = false;
			if (!loggedEntry) { loggedEntry = true; LogDump::LogA("WIREHANDLER 5F0680 entered\n"); }
		}
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 8; ++i)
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		if (state == 0)
		{
			thread->AdjustStackSize(8);
			if (ParamWord(node, 0x18) != 0)
			{
				SendScript_869E60(ParamNode(node, 0x18), -5, nullptr);
				if (!gate(1))
					return;
				float buf[5] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };
				*(uint32_t*)(buf + 4) = 2;
				SendScript_869E60(ParamNode(node, 0x18), -11, buf);
				if (!gate(2))
					return;
			}
			goto Lab74E;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			{
				float buf[5] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };
				*(uint32_t*)(buf + 4) = 2;
				SendScript_869E60(ParamNode(node, 0x18), -11, buf);
			}
			if (!gate(2))
				return;
			goto Lab74E;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Lab74E;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto HelperBlock;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto DispatchBlock;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			slotF(7) = 0.0f;
			goto LabB3B;
		}
		if (state == 6 || state == 7)
		{
			if (!gate(7))
				return;
			goto Lab901;
		}
		//  states 8/9
		if (!gate(9))
			return;
		goto LabB3B;
	Lab74E:
		if (node)
			node->_86B4B0(8);
		SetParamWord(node, 0x28, 0);
		if (node)
			node->_86B4B0(9);
		SetParamWord(node, 0x2c, 0);
		{
			Vector4f wp;
			Node* const target20 = ParamNode(node, 0x20);
			if (target20)
				target20->GetWorldPos(wp);
			slotF(1) = wp.x;
			slotF(2) = wp.y;
			slotF(3) = wp.z;
		}
		if (!gate(3))
			return;
	HelperBlock:
		{
			float buf[4] = { slotF(1), slotF(2), slotF(3), 0.0f };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5EFFF0(thread, buf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			slotF(4) = buf[0];
			slotF(5) = buf[1];
			slotF(6) = buf[2];
		}
		if (!gate(4))
			return;
	DispatchBlock:
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x79c), ParamWord(CacheScriptNode, 0x1fc) };
			Node* const parent = ParentNode(node);
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(5))
			return;
		slotF(7) = 0.0f;
	LabB3B:
		slotF(7) = slotF(7) + Scene::TimePassed * 5.0f;
		if (slotF(7) >= 1.0f)
		{
			if (MotionLayer* const motion = MotionParent(node))
				motion->SetWorldEndPos(Vector4f(slotF(4), slotF(5), slotF(6), 0.0f));
			Node* const parent = ParentNode(node);
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0xf);
			thread->SetCurrentStackState(6);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
	Lab901:
		{
			const float t = slotF(7);
			const float posX = slotF(4) * t + slotF(1) * (1.0f - t);
			const float posY = slotF(5) * t + slotF(2) * (1.0f - t);
			const float posZ = slotF(6) * t + slotF(3) * (1.0f - t);
			if (MotionLayer* const motion = MotionParent(node))
				motion->SetWorldEndPos(Vector4f(posX, posY, posZ, 0.0f));
		}
		thread->SetCurrentStackState(8);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Purpose: Handler native @0x5FB2E0 (thread handler for
	//  methods 0x59D/0x59E): jump table @0x5FB6E0, states
	//  0..0xE, no stack adjustment (pop tail is plain
	//  PopFromCallstack). State 0: params[0x38] =
	//  params[0x18]-node params[0xB0] (marker 0xC), send -12
	//  to Cache260 params[0x0C] node, gate 1.
	//  LAB_5FB372: TriggerGlobalScript 0x27B on the
	//  params[0x20] params[0x58] node, gate 2, markers 9/8
	//  zero params[0x2C]/[0x28]; params[0x24] word set ->
	//  world pos + orient of the params[0x20] node,
	//  TriggerGlobalScript 0x336 {pos, quat} on it, gate 3.
	//  Markers 1/0 zero the params[0x14] params[0x28]/[0x24],
	//  gate 4, parent SetUpdateAbsolute(true), send -22 to
	//  the params[0x20] params[0x4C] node, gate 5. Then:
	//  params[0x40] set && params[0x44] clear ->
	//  params[0x34] = parent params[0x94] (marker 0xB),
	//  state 8, PushToCallStack(Handler_5FA3E0);
	//  params[0x40] set && params[0x44] set -> state 6,
	//  PushToCallStack(Handler_5FA3E0); params[0x44] set ->
	//  state 10, PushToCallStack(Handler_5F0C40); else
	//  params[0x34] = parent[0x90]-node parent word (marker
	//  0xB); its GetUserType bit 4 -> params[0x34] = its
	//  parent word (marker 0xB), state 0xC, Push(5F0C40);
	//  else zero vec to params[0x14] params[0x108] (marker
	//  0x23), send -36 {0,0} to parent, gate 0xE, pop.
	//  States 6/7, 8/9, 10/0xB, 12/0xD, 0xE: gate 7/9/0xB/
	//  0xD/0xE then pop (return only on result 1).
	static void Handler_5FB2E0(ScriptThread* thread)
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
		auto gatePopOnly = [&](const int gateIndex) {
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
		if (state >= 6)
		{
			if (state <= 7)
				gatePopOnly(7);
			else if (state <= 9)
				gatePopOnly(9);
			else if (state <= 0xb)
				gatePopOnly(0xb);
			else if (state <= 0xd)
				gatePopOnly(0xd);
			else
				gatePopOnly(0xe);
			return;
		}
		if (state == 0)
		{
			if (ParamWord(node, 0x18) != 0)
			{
				const float vB0 = ParamFloat(ParamNode(node, 0x18), 0xb0);
				if (node)
					node->_86B4B0(0xc);
				SetParamFloat(node, 0x38, vB0);
				SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x260), 0xc), -12, nullptr);
				if (!gate(1))
					return;
			}
			goto Lab372;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Lab372;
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
		//  state == 5
		if (!gate(5))
			return;
		goto Case5Body;
	Lab372:
		{
			Node* const target58 = ParamNode(ParamNode(node, 0x20), 0x58);
			if (target58)
				target58->TriggerGlobalScript(0x27b, nullptr);
		}
		if (!gate(2))
			return;
	Case2Body:
		if (node)
			node->_86B4B0(9);
		SetParamWord(node, 0x2c, 0);
		if (node)
			node->_86B4B0(8);
		SetParamWord(node, 0x28, 0);
		if (ParamWord(ParamNode(node, 0x20), 0x24) != 0)
		{
			Node* const target20 = ParamNode(node, 0x20);
			Vector4f wp;
			if (target20)
				target20->GetWorldPos(wp);
			float orient[4] = {};
			if (target20)
				target20->GetWorldOrient((int*)orient);
			uint32_t buf[7];
			float posv[3] = { wp.x, wp.y, wp.z };
			std::memcpy(buf, posv, sizeof(posv));
			std::memcpy(buf + 3, orient, sizeof(orient));
			Node* const target24 = ParamNode(ParamNode(node, 0x20), 0x24);
			if (target24)
				target24->TriggerGlobalScript(0x336, buf);
			if (!gate(3))
				return;
		}
	Case3Tail:
		{
			Node* const node14 = ParamNode(node, 0x14);
			if (node14)
				node14->_86B4B0(1);
			SetParamWord(node14, 0x28, 0);
			if (node14)
				node14->_86B4B0(0);
			SetParamWord(node14, 0x24, 0);
		}
		if (!gate(4))
			return;
	Case4Tail:
		if (MotionLayer* const motion = MotionParent(node))
			motion->SetUpdateAbsolute(true);
		SendScript_869E60(ParamNode(ParamNode(node, 0x20), 0x4c), -22, nullptr);
		if (!gate(5))
			return;
	Case5Body:
		if (ParamWord(node, 0x40) != 0)
		{
			if (ParamWord(node, 0x44) == 0)
			{
				Node* const parent = ParentNode(node);
				SetParamWord(node, 0x34, ParamWord(parent, 0x94));
				if (node)
					node->_86B4B0(0xb);
				thread->SetCurrentStackState(8);
				thread->PushToCallStack(&Handler_5FA3E0, 0, node, (Scriptbaked*)GlobalScriptsArray[214]);
				return;
			}
			thread->SetCurrentStackState(6);
			thread->PushToCallStack(&Handler_5FA3E0, 0, node, (Scriptbaked*)GlobalScriptsArray[214]);
			return;
		}
		if (ParamWord(node, 0x44) != 0)
		{
			thread->SetCurrentStackState(10);
			thread->PushToCallStack(&Handler_5F0C40, 0, node, (Scriptbaked*)GlobalScriptsArray[214]);
			return;
		}
		{
			Node* const parent = ParentNode(node);
			Node* const node90 = ParamNode(parent, 0x90);
			Node* const target = (Node*)(uintptr_t)ParamWord(node90, 0x40);
			if (node)
				node->_86B4B0(0xb);
			SetParamWord(node, 0x34, (uint32_t)(uintptr_t)target);
			const uint32_t userType = target ? target->GetUserType() : 0;
			if (((userType >> 4) & 1) != 0)
			{
				SetParamWord(node, 0x34, ParamWord(target, 0x40));
				if (node)
					node->_86B4B0(0xb);
				thread->SetCurrentStackState(0xc);
				thread->PushToCallStack(&Handler_5F0C40, 0, node, (Scriptbaked*)GlobalScriptsArray[214]);
				return;
			}
			Node* const node14 = ParamNode(node, 0x14);
			if (node14)
				node14->_86B4B0(0x23);
			SetParamWord(node14, 0x108, 0);
			SetParamWord(node14, 0x10c, 0);
			SetParamWord(node14, 0x110, 0);
			uint32_t buf[2] = { 0, 0 };
			SendScript_869E60(parent, -36, buf);
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(0xe);
				if (result == 1)
					return;
			}
			popTail();
		}
	}

	//  Purpose: Handler native @0x5F8880 (thread handler for
	//  methods 0x59D/0x59E/0x5B6): jump table @0x5F8E48,
	//  states 0..0xB, no stack adjustment. State 0: marker
	//  0xF on parent, parent params[0x6C] = 0x11; player ->
	//  send -11 {1} to Cache280 node, gate 1. Shared:
	//  Helper_5F6720, gate 2; params[0x1C] params[0x18]
	//  node checks -> send -21 to it, gate 3.
	//  TriggerGlobalScript 0x27B on params[0x20]
	//  params[0x58] node, gate 4; player -> 0xA2B property
	//  setter 50.0f/25.0f (or 0.0f) on the 0x58 node;
	//  markers 1/0 zero params[0x14] params[0x28]/[0x24],
	//  gate 5; params[0x18] set -> send -16 {1.5,2} to it,
	//  gate 6, rotate its quat by -0.15708 rad about z,
	//  send -11 {result,2} to it, gate 7, send -12 to
	//  Cache260 params[0x0C] node, gate 8. Send -17 to the
	//  params[0x14] node, gate 9, state 10 +
	//  PushToCallStack(Handler_5F7660). States 10/0xB:
	//  gate 0xB then pop (return only on result 1).
	static void Handler_5F8880(ScriptThread* thread)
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
			if (std::getenv("TOD_WIRE_TRACE") && result != 0)
			{
				//  Wire state census: where the native wire handler parks.
				static int lastState = -2, lastGate = -1, lastResult = 0;
				if (state != lastState || gateIndex != lastGate || result != lastResult)
				{
					lastState = state; lastGate = gateIndex; lastResult = result;
					LogDump::LogA("WIREGATE 5F8880 state=%d gate=%d result=%d\n", state, gateIndex, result);
				}
			}
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		if (state == 0xa || state == 0xb)
		{
			if (!thread->HasSavedCallStack())
			{
				popTail();
				return;
			}
			const int result = thread->PopFromStackAndSetCurrent(0xb);
			if (result == 1)
				return;
			popTail();
			return;
		}
		if (state == 0)
		{
			Node* const parent = ParentNode(node);
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0x11);
			if (IsPlayerNode(node))
			{
				uint32_t buf[1] = { 1 };
				SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -11, buf);
				if (!gate(1))
					return;
				goto SharedHelper;
			}
			goto SharedHelper;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto SharedHelper;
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
			goto Case5Body;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto QuatBlock;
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
		//  state == 9
		if (!gate(9))
			return;
		goto Case9Body;
	SharedHelper:
		Helper_5F6720(thread, 0);
		if (!gate(2))
			return;
	Case2Body:
		{
			Node* const node1c18 = ParamNode(ParamNode(node, 0x1c), 0x18);
			bool cond = false;
			if (node1c18 && ParamWord(node1c18, 0x28) != 0)
			{
				Node* const inner20 = ParamNode(node1c18, 0x20);
				if (ParamWord(inner20, 0x54) == 0 || ParamWord(node1c18, 0x2c) != 0)
					cond = true;
			}
			if (cond)
			{
				SendScript_869E60(node1c18, -21, nullptr);
				if (!gate(3))
					return;
			}
		}
	Case3Tail:
		{
			Node* const target58 = ParamNode(ParamNode(node, 0x20), 0x58);
			if (target58)
				target58->TriggerGlobalScript(0x27b, nullptr);
		}
		if (!gate(4))
			return;
	Case4Body:
		if (IsPlayerNode(node))
		{
			Node* const target58 = ParamNode(ParamNode(node, 0x20), 0x58);
			if (ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x25c), 0x18), 0x38) == 0)
			{
				float v50 = 50.0f;
				if (target58)
					target58->CallPropertySetter(0xa2b, &v50);
				float v25 = 25.0f;
				if (target58)
					target58->AddScriptProperty(5, reinterpret_cast<const uint32_t*>(&v25));
			}
			else
			{
				float zero = 0.0f;
				if (target58)
					target58->CallPropertySetter(0xa2b, &zero);
			}
		}
		{
			Node* const node14 = ParamNode(node, 0x14);
			if (node14)
				node14->_86B4B0(1);
			SetParamWord(node14, 0x28, 0);
			if (node14)
				node14->_86B4B0(0);
			SetParamWord(node14, 0x24, 0);
		}
		if (!gate(5))
			return;
	Case5Body:
		{
			Node* const node18 = ParamNode(node, 0x18);
			if (ParamWord(node, 0x18) != 0)
			{
				uint32_t buf0[2];
				{
					float f15 = 1.5f;
					std::memcpy(&buf0[0], &f15, sizeof(float));
				}
				buf0[1] = 2;
				SendScript_869E60(node18, -16, buf0);
				if (!gate(6))
					return;
				goto QuatBlock;
			}
			goto Case8Tail;
		}
	QuatBlock:
		{
			Node* const node18 = ParamNode(node, 0x18);
			const float qx = ParamFloat(node18, 0x10);
			const float qy = ParamFloat(node18, 0x14);
			const float qz = ParamFloat(node18, 0x18);
			const float qw = ParamFloat(node18, 0x1c);
			float orientTmp[4] = {};
			if (node)
				node->GetOrient(*reinterpret_cast<Orientation*>(orientTmp));
			const float c = Helper_4659A0(0.15707965f);
			const float s = Helper_465AA0(0.15707965f);
			float res[4];
			res[0] = qx * c - qz * s;
			res[1] = qw * s + qy * c;
			res[2] = qz * c + s * qx;
			res[3] = qw * c - qy * s;
			uint32_t buf[5];
			std::memcpy(buf, res, sizeof(res));
			buf[4] = 2;
			SendScript_869E60(node18, -11, buf);
		}
		if (!gate(7))
			return;
	Case7Body:
		SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x260), 0xc), -12, nullptr);
		if (!gate(8))
			return;
	Case8Tail:
		SendScript_869E60(ParamNode(node, 0x14), -17, nullptr);
		if (!gate(9))
			return;
	Case9Body:
		thread->SetCurrentStackState(10);
		thread->PushToCallStack(&Handler_5F7660, 0, node, (Scriptbaked*)GlobalScriptsArray[214]);
	}

	//  Purpose: Handler native @0x5F4300 (thread handler for
	//  methods 0x413/0x5AE/0x5AF/0x5BA/0x5BD/0x5BE/0x5BF):
	//  jump table @0x5F4908, states 0..0xC, 8 stack words.
	//  State 0 adjusts 8, slots 0-3 = identity quat, send
	//  -11 (null) to the params[0x14] node, gate 1; player ->
	//  send -22 to params[0x20] params[0x4C] node, gate 2,
	//  send -12 to Cache280 node, gate 3, send -11 {0} to
	//  Cache280 node, gate 4. Shared: zero vec4 to
	//  params[0x14] params+0x108 (marker 0x23),
	//  ConvertDirectionToWorldSpace({0,0,1,0}) on the parent
	//  params[0x94] node into params[0x14] params+0x1E0
	//  (marker 0x39), gate 5, dispatch 0x5E {Cache7A0,-1} on
	//  parent, gate 6, marker 5 + params[0x14]
	//  params[0x38] = 0, send -14 {2} to params[0x14] node,
	//  gate 7, slot7 = 0. LAB_5F468C (states 0xB/0xC gate
	//  0xC): parent params[0x44..4C] z > 0 && slot7 == 0 ->
	//  dispatch 0x5E {Cache7A8,Cache210} on parent, gate 8,
	//  send -11 {1} to Cache280, gate 9, marker 10 +
	//  params[0x30] = 1, slot7 = 1; z <= 0 && slot7 == 1 ->
	//  dispatch 0x5E {Cache7AC,Cache214} on parent, gate 10,
	//  slot7 = 0. Tail: marker 7, params[0x24] =
	//  Cache274-node params word +4, state 0xB + frame-wait.
	//  Pop tail: stack -= 8, pop.
	static void Handler_5F4300(ScriptThread* thread)
	{
		if (std::getenv("TOD_WIRE_TRACE"))
		{
			static bool loggedEntry = false;
			if (!loggedEntry) { loggedEntry = true; LogDump::LogA("WIREHANDLER 5F4300 entered\n"); }
		}
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 8; ++i)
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
			if (std::getenv("TOD_WIRE_TRACE") && result != 0)
			{
				//  Wire state census: where Handler_5F4300 parks.
				static int lastState = -2, lastGate = -1, lastResult = 0;
				if (state != lastState || gateIndex != lastGate || result != lastResult)
				{
					lastState = state; lastGate = gateIndex; lastResult = result;
					LogDump::LogA("WIREGATE 5F4300 state=%d gate=%d result=%d\n", state, gateIndex, result);
				}
			}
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
		Node* const parentL = ParentNode(node);
		float pzL = 0.0f;
		if (state == 0)
		{
			thread->AdjustStackSize(8);
			slotF(0) = 0.0f;
			slotF(1) = 0.0f;
			slotF(2) = 0.0f;
			slotF(3) = 1.0f;
			SendScript_869E60(ParamNode(node, 0x14), -11, nullptr);
			if (!gate(1))
				return;
			if (IsPlayerNode(node))
			{
				SendScript_869E60(ParamNode(ParamNode(node, 0x20), 0x4c), -22, nullptr);
				if (!gate(2))
					return;
				SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -12, nullptr);
				if (!gate(3))
					return;
				{
					uint32_t buf[1] = { 0 };
					SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -11, buf);
				}
				if (!gate(4))
					return;
			}
			goto SharedBlock;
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
			goto SharedBlock;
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
			thread->CurrentLocalSlot(7) = 0;
			goto Lab468C;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			{
				uint32_t buf1[1] = { 1 };
				SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -11, buf1);
			}
			if (!gate(9))
				return;
			if (node)
				node->_86B4B0(10);
			SetParamWord(node, 0x30, 1);
			thread->CurrentLocalSlot(7) = 1;
			goto SecondCheck;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			if (node)
				node->_86B4B0(10);
			SetParamWord(node, 0x30, 1);
			thread->CurrentLocalSlot(7) = 1;
			goto SecondCheck;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			thread->CurrentLocalSlot(7) = 0;
			goto TailBlock;
		}
		//  states 0xB/0xC
		if (!gate(0xc))
			return;
		goto Lab468C;
	Case1Body:
		if (IsPlayerNode(node))
		{
			SendScript_869E60(ParamNode(ParamNode(node, 0x20), 0x4c), -22, nullptr);
			if (!gate(2))
				return;
		Case2Body:
			SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -12, nullptr);
			if (!gate(3))
				return;
		Case3Body:
			{
				uint32_t buf[1] = { 0 };
				SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -11, buf);
			}
			if (!gate(4))
				return;
		}
	SharedBlock:
		{
			Node* const node14 = ParamNode(node, 0x14);
			if (node14)
				node14->_86B4B0(0x23);
			SetParamWord(node14, 0x108, 0);
			SetParamWord(node14, 0x10c, 0);
			SetParamWord(node14, 0x110, 0);
		}
		{
			float buf[4] = { 0.0f, 0.0f, 1.0f, 0.0f };
			Node* const target94 = ParamNode(ParentNode(node), 0x94);
			if (target94)
				target94->ConvertDirectionToWorldSpaceV4((int*)buf);
			Node* const node14 = ParamNode(node, 0x14);
			if (node14)
				node14->_86B4B0(0x39);
			SetParamFloat(node14, 0x1e0, buf[0]);
			SetParamFloat(node14, 0x1e4, buf[1]);
			SetParamFloat(node14, 0x1e8, buf[2]);
		}
		if (!gate(5))
			return;
	Case5Body:
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7a0), 0xffffffff };
			Node* const parent = ParentNode(node);
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(6))
			return;
	Case6Body:
		{
			Node* const node14 = ParamNode(node, 0x14);
			if (node14)
				node14->_86B4B0(5);
			SetParamWord(node14, 0x38, 0);
			uint32_t buf[1] = { 2 };
			SendScript_869E60(node14, -14, buf);
		}
		if (!gate(7))
			return;
		thread->CurrentLocalSlot(7) = 0;
	Lab468C:
		{
			pzL = ParamFloat(parentL, 0x4c);
			if (pzL > 0.0f && thread->CurrentLocalSlot(7) == 0)
			{
				uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7a8), ParamWord(CacheScriptNode, 0x210) };
				if (parentL)
					parentL->_86A250(0x5e, buf);
				if (!gate(8))
					return;
			Case8Body:
				{
					uint32_t buf1[1] = { 1 };
					SendScript_869E60(ParamNode(CacheScriptNode, 0x280), -11, buf1);
				}
				if (!gate(9))
					return;
			Case9Body:
				if (node)
					node->_86B4B0(10);
				SetParamWord(node, 0x30, 1);
				thread->CurrentLocalSlot(7) = 1;
			}
		SecondCheck:
			pzL = ParamFloat(parentL, 0x4c);
			if (pzL <= 0.0f && thread->CurrentLocalSlot(7) == 1)
			{
				uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7ac), ParamWord(CacheScriptNode, 0x214) };
				if (parentL)
					parentL->_86A250(0x5e, buf);
				if (!gate(10))
					return;
			Case10Body:
				thread->CurrentLocalSlot(7) = 0;
			}
		}
	TailBlock:
		{
			Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
			const uint32_t tailWord = ParamWord(cache274, 4);
			if (node)
				node->_86B4B0(7);
			SetParamWord(node, 0x24, tailWord);
		}
		thread->SetCurrentStackState(0xb);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Purpose: Handler native @0x5FA3E0 (teleport handler,
	//  pushed by Handler_5FB2E0): jump table @0x5FB2B0,
	//  states 0..0xB, 20 stack words. Slots: 1-3 start pos,
	//  4-7 start quat, 8-11 target quat, 12-14 end pos,
	//  15 timer. State 0 adjusts 20, identity quats to slots
	//  4-7/8-11/16-19, marker 0xF parent params[0x6C] = 0xC,
	//  markers 0x2A/0x33 zero params[0x14] params[0x144]/
	//  [0x1AC], marker 9 params[0x2C] = 0, slot0 = Cache
	//  params[0x78C] word, CallPropertySetter(0x79, 6.25f)
	//  on it, dispatch 0x5E {slot0,-1} on parent, gate 1,
	//  send -14 {3} to params[0x14] node, gate 2. Marker 9
	//  parent params[0x34] = 0; slots 1-7 = parent
	//  +0x164/+0x174 vec3/quat (MotionLayer start pos /
	//  start orient words); params[0x34] clear -> pop tail.
	//  Target quat = world orient of params[0x34] node
	//  rotated by -pi/2 about z, gate 3. params[0x44]
	//  clear: end pos = Helper_5EFFF0(world pos of
	//  params[0x20] params[0x50] node +y1.5 bound), gate 6,
	//  timer = 0. Else: end pos = Helper_5EFFF0(prop0 of
	//  params[0x20] params[0x50]... prop0 poll on
	//  params[0x34] node), gate 4, SetWorldEndPos/
	//  SetWorldEndOrient on parent, reinstall self (next
	//  Handler_5F8FB0), gate 5. params[0x18] set -> send
	//  -10 {0.5,0} to it, gate 7, send -11 {sin,0,0,cos,0}
	//  (0.54978 rad) to it, gate 8. LAB_5FB25A: state 9 +
	//  frame-wait. States 9/10 gate 10: timer +=
	//  TimePassed*2.5; >= 1 -> SetWorldEndPos/Orient (end
	//  pos/target quat), reinstall self (next 5F8FB0),
	//  gate 0xB; LAB_5FAF36: lerp start->end pos by timer,
	//  SetWorldEndPos, slerp start->target quat by timer,
	//  SetWorldEndOrient, state 9 + frame-wait. Pop tail:
	//  stack -= 20, pop.
	static void Handler_5FA3E0(ScriptThread* thread)
	{
		if (std::getenv("TOD_WIRE_TRACE"))
		{
			static bool loggedEntry = false;
			if (!loggedEntry) { loggedEntry = true; LogDump::LogA("WIREHANDLER 5FA3E0 entered\n"); }
		}
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 0x14; ++i)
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto frameWait9 = [&]() {
			thread->SetCurrentStackState(9);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state == 0)
		{
			thread->AdjustStackSize(0x14);
			slotF(4) = 0.0f;
			slotF(5) = 0.0f;
			slotF(6) = 0.0f;
			slotF(7) = 1.0f;
			slotF(8) = 0.0f;
			slotF(9) = 0.0f;
			slotF(10) = 0.0f;
			slotF(11) = 1.0f;
			slotF(16) = 0.0f;
			slotF(17) = 0.0f;
			slotF(18) = 0.0f;
			slotF(19) = 1.0f;
			Node* const parent = ParentNode(node);
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0xc);
			if (parent)
				parent->_86B4B0(0x2a);
			SetParamWord(ParamNode(node, 0x14), 0x144, 0);
			if (parent)
				parent->_86B4B0(0x33);
			SetParamWord(ParamNode(node, 0x14), 0x1ac, 0);
			if (parent)
				parent->_86B4B0(9);
			SetParamWord(node, 0x2c, 0);
			thread->CurrentLocalSlot(0) = (int)ParamWord(CacheScriptNode, 0x78c);
			Node* const slot0Node = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(0);
			{
				float v625 = 6.25f;
				if (slot0Node)
					slot0Node->CallPropertySetter(0x79, &v625);
			}
			{
				uint32_t buf[2] = { (uint32_t)(uintptr_t)slot0Node, 0xffffffff };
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
			goto Case4Body;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto CommonTail;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			slotF(15) = 0.0f;
			goto CommonTail;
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
			frameWait9();
			return;
		}
		if (state == 0xb)
		{
			if (!gate(0xb))
				return;
			goto LabFaf36;
		}
		//  states 9/10
		if (!gate(10))
			return;
		slotF(15) = slotF(15) + Scene::TimePassed * 2.5f;
		if (slotF(15) >= 1.0f)
		{
			if (MotionLayer* const motion = MotionParent(node))
			{
				motion->SetWorldEndPos(Vector4f(slotF(12), slotF(13), slotF(14), 0.0f));
				float tq[4] = { slotF(8), slotF(9), slotF(10), slotF(11) };
				motion->SetWorldEndOrient(*reinterpret_cast<Orientation*>(tq));
			}
			thread->StoreMethodInformation(&Handler_5FA3E0, -1, &Handler_5F8FB0, node, (Scriptbaked*)GlobalScriptsArray[214]);
			if (!gate(0xb))
				return;
		}
	LabFaf36:
		{
			const float t = slotF(15);
			const float px = slotF(12) * t + slotF(1) * (1.0f - t);
			const float py = slotF(13) * t + slotF(2) * (1.0f - t);
			const float pz = slotF(14) * t + slotF(3) * (1.0f - t);
			if (MotionLayer* const motion = MotionParent(node))
			{
				motion->SetWorldEndPos(Vector4f(px, py, pz, 0.0f));
				float q0[4] = { slotF(4), slotF(5), slotF(6), slotF(7) };
				float q1[4] = { slotF(8), slotF(9), slotF(10), slotF(11) };
				Helper_46C070(q0, q1, t);
				motion->SetWorldEndOrient(*reinterpret_cast<Orientation*>(q1));
			}
		}
		frameWait9();
		return;
	Case1Body:
		{
			uint32_t buf[1] = { 3 };
			SendScript_869E60(ParamNode(node, 0x14), -14, buf);
		}
		if (!gate(2))
			return;
	Case2Body:
		{
			Node* const parent = ParentNode(node);
			if (parent)
				parent->_86B4B0(9);
			SetParamWord(parent, 0x34, 0);
			if (MotionLayer* const motion = MotionParent(node))
			{
				Vector4f startPos;
				motion->GetWorldStartPos(startPos);
				slotF(1) = startPos.x;
				slotF(2) = startPos.y;
				slotF(3) = startPos.z;
				Orientation startOrient;
				motion->GetWorldStartOrient(startOrient);
				float so[4];
				std::memcpy(so, &startOrient, sizeof(so));
				slotF(4) = so[0];
				slotF(5) = so[1];
				slotF(6) = so[2];
				slotF(7) = so[3];
			}
		}
		if (ParamWord(node, 0x34) == 0)
		{
			popTail();
			return;
		}
		{
			float q[4] = {};
			if (node)
				node->GetOrient(*reinterpret_cast<Orientation*>(q));
			Node* const target34 = ParamNode(node, 0x34);
			if (target34)
				target34->GetWorldOrient((int*)q);
			const float qx = q[0], qy = q[1], qz = q[2], qw = q[3];
			const float c = Helper_4659A0(-1.5707963705062866f);
			const float s = Helper_465AA0(-1.5707963705062866f);
			slotF(8) = qx * c + qw * 0.0f + (qz * s - qy * 0.0f);
			slotF(9) = qy * c + qw * s + (qx * 0.0f - qz * 0.0f);
			slotF(10) = qz * c + qw * 0.0f + (qy * 0.0f - s * qx);
			slotF(11) = qw * c - (qz * 0.0f + qy * s + qx * 0.0f);
		}
		if (!gate(3))
			return;
	Case3Body:
		if (ParamWord(node, 0x44) == 0)
		{
			Vector4f wp;
			Node* const target50 = ParamNode(ParamNode(node, 0x20), 0x50);
			if (target50)
				target50->GetWorldPos(wp);
			float buf[4] = { wp.x, wp.y, wp.z, wp.y + 1.5f };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5EFFF0(thread, buf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			slotF(12) = buf[0];
			slotF(13) = buf[1];
			slotF(14) = buf[2];
			if (!gate(6))
				return;
			slotF(15) = 0.0f;
			goto CommonTail;
		}
		else
		{
			Node* const target34 = ParamNode(node, 0x34);
			uint32_t p0[3] = {};
			PollWords_869E80(target34, 0, p0);
			float buf[4];
			std::memcpy(buf, p0, sizeof(p0));
			buf[3] = *reinterpret_cast<float*>(&p0[1]);
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5EFFF0(thread, buf);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			slotF(12) = buf[0];
			slotF(13) = buf[1];
			slotF(14) = buf[2];
			if (!gate(4))
				return;
		}
	Case4Body:
		if (MotionLayer* const motion = MotionParent(node))
		{
			motion->SetWorldEndPos(Vector4f(slotF(12), slotF(13), slotF(14), 0.0f));
			float tq[4] = { slotF(8), slotF(9), slotF(10), slotF(11) };
			motion->SetWorldEndOrient(*reinterpret_cast<Orientation*>(tq));
		}
		thread->StoreMethodInformation(&Handler_5FA3E0, -1, &Handler_5F8FB0, node, (Scriptbaked*)GlobalScriptsArray[214]);
		if (!gate(5))
			return;
	CommonTail:
		if (ParamWord(node, 0x18) != 0)
		{
			Node* const node18 = ParamNode(node, 0x18);
			uint32_t buf[2];
			{
				float f05 = 0.5f;
				std::memcpy(&buf[0], &f05, sizeof(float));
			}
			buf[1] = 0;
			SendScript_869E60(node18, -10, buf);
			if (!gate(7))
				return;
		}
		else
		{
			goto DoneTail;
		}
	Case7Body:
		{
			Node* const node18 = ParamNode(node, 0x18);
			const float c = Helper_4659A0(0.5497786998748779f);
			const float s = Helper_465AA0(0.5497786998748779f);
			float bufq[5] = { s, 0.0f, 0.0f, c, 0.0f };
			SendScript_869E60(node18, -11, bufq);
		}
		if (!gate(8))
			return;
	DoneTail:
		frameWait9();
	}

	//  Purpose: Handler native @0x5F6940 (thread handler
	//  installed after Handler_5F0C40): jump table
	//  @0x5F75DC, states 0..9, 6 stack words. State 0
	//  adjusts 6, slots 1-4 = {0,0,0,1}, marker 0xF parent
	//  params[0x6C] = 0xE, dispatch 0x5E {Cache798,-1} on
	//  parent, gate 1. GetVelocity on parent AnimLayer ->
	//  slot0 = -vy, gate 2, marker 9 + params[0x2C] = 1;
	//  params[0x18] set && params[0x28] clear -> send -10
	//  {0.5,0} to it, gate 3, send -11 {sin,0,0,cos,0}
	//  (-0.54978 rad) to it, gate 4. params[0x34] set ->
	//  poll prop 1 into slot5. LAB_5F6C1B (states 8/9 gate
	//  9): slot0 += TimePassed*20; SetWorldEndPos(parent
	//  start pos with y -= slot0*TimePassed); start.y <=
	//  slot5 -> LAB_5F6FA8. Else world pos of params[0x20]
	//  node twice, dispatch 0x46 {wp-{0,1.5,0},0} on node;
	//  buffer word 0 set -> LAB_5F6FA8. LAB_5F6FA8: marker
	//  5 parent params[0x24] = 8; params[0x14] params108
	//  *= 0.2 (marker 0x23); convert {0,0,-1,0} on node,
	//  params108 = conv*2 + vel (y -= slot0*0.4) (marker
	//  0x23); gate 5, marker 0x6E + params[0x14]
	//  params[0x2FC] = 1, send -36 {0,9} to parent, gate 6.
	//  Parent params[0x4C] > 0 -> reinstall self (next
	//  Handler_5F0680), gate 7. State 8 + frame-wait.
	//  Pop tail: stack -= 6, pop.
	static void Handler_5F6940(ScriptThread* thread)
	{
		if (std::getenv("TOD_WIRE_TRACE"))
		{
			static int lastState = -2;
			const int traceState = thread->CurrentStackState();
			if (traceState != lastState)
			{
				lastState = traceState;
				LogDump::LogA("WIREHANDLER 5F6940 state=%d\n", traceState);
			}
		}
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 6; ++i)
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		if (state == 0)
		{
			thread->AdjustStackSize(6);
			slotF(1) = 0.0f;
			slotF(2) = 0.0f;
			slotF(3) = 0.0f;
			slotF(4) = 1.0f;
			Node* const parent = ParentNode(node);
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0xe);
			{
				uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x798), 0xffffffff };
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
			goto Case4Tail;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			{
				Node* const node14 = ParamNode(node, 0x14);
				if (node14)
					node14->_86B4B0(0x6e);
				SetParamWord(node14, 0x2fc, 1);
				uint32_t buf[2] = { 0, 9 };
				SendScript_869E60(ParentNode(node), -36, buf);
			}
			if (!gate(6))
				return;
			goto Case6Tail;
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
			goto FinalTail;
		}
		//  states 8/9
		if (!gate(9))
			return;
		goto Lab6C1B;
	Case1Body:
		{
			float vel[4] = {};
			Node* const parent = ParentNode(node);
			AnimLayer* const anim = parent ? dynamic_cast<AnimLayer*>(parent) : nullptr;
			if (anim)
				anim->GetVelocity((uint32_t*)vel);
			slotF(0) = 0.0f - vel[1];
		}
		if (!gate(2))
			return;
	Case2Body:
		if (node)
			node->_86B4B0(9);
		SetParamWord(node, 0x2c, 1);
		if (ParamWord(node, 0x18) != 0 && ParamWord(node, 0x28) == 0)
		{
			Node* const node18 = ParamNode(node, 0x18);
			uint32_t buf[2];
			{
				float f05 = 0.5f;
				std::memcpy(&buf[0], &f05, sizeof(float));
			}
			buf[1] = 0;
			SendScript_869E60(node18, -10, buf);
			if (!gate(3))
				return;
		}
		else
		{
			goto Case4Tail;
		}
	Case3Body:
		{
			Node* const node18 = ParamNode(node, 0x18);
			const float c = Helper_4659A0(-0.5497786998748779f);
			const float s = Helper_465AA0(-0.5497786998748779f);
			float bufq[5] = { s, 0.0f, 0.0f, c, 0.0f };
			SendScript_869E60(node18, -11, bufq);
		}
		if (!gate(4))
			return;
	Case4Tail:
		if (ParamWord(node, 0x34) != 0)
		{
			uint32_t p1 = 0;
			PollWord_869E80(ParamNode(node, 0x34), 1, p1);
			thread->CurrentLocalSlot(5) = (int)p1;
		}
	Lab6C1B:
		slotF(0) = slotF(0) + Scene::TimePassed * 20.0f;
		{
			Vector4f startPos;
			if (MotionLayer* const motion = MotionParent(node))
				motion->GetWorldStartPos(startPos);
			const float adjY = startPos.y - slotF(0) * Scene::TimePassed;
			float endPos[4] = { startPos.x, adjY, startPos.z, 0.0f };
			if (MotionLayer* const motion = MotionParent(node))
				motion->SetWorldEndPos(*reinterpret_cast<Vector4f*>(endPos));
			bool toLab6Fa8 = false;
			if (startPos.y <= slotF(5))
			{
				toLab6Fa8 = true;
			}
			else
			{
				Node* const target20 = ParamNode(node, 0x20);
				Vector4f wp;
				if (target20)
					target20->GetWorldPos(wp);
				if (target20)
					target20->GetWorldPos(wp);
				float buf46[4] = { wp.x - 0.0f, wp.y - 1.5f, wp.z - 0.0f, 0.0f };
				if (node)
					node->_86A250(0x46, buf46);
				if (buf46[0] != 0.0f)
					toLab6Fa8 = true;
			}
			if (toLab6Fa8)
			{
				Node* const parent = ParentNode(node);
				if (parent)
					parent->_86B4B0(5);
				SetParamWord(parent, 0x24, 8);
				Node* const node14 = ParamNode(node, 0x14);
				if (std::getenv("TOD_WIRE_TRACE") && node14)
					LogDump::LogA("WIREVEL node14=%p name=%s type=%s v=(%.2f,%.2f,%.2f) p1e0=(%.2f,%.2f,%.2f)\n",
					              (void*)node14, node14->GetName() ? node14->GetName() : "(null)",
					              node14->m_ScriptEntity ? node14->m_ScriptEntity->TypeName.m_Str : "(null)",
					              ParamFloat(node14, 0x108), ParamFloat(node14, 0x10c), ParamFloat(node14, 0x110),
					              ParamFloat(node14, 0x1e0), ParamFloat(node14, 0x1e4), ParamFloat(node14, 0x1e8));
				{
					const float vx = ParamFloat(node14, 0x108) * 0.2f;
					const float vy = ParamFloat(node14, 0x10c) * 0.2f;
					const float vz = ParamFloat(node14, 0x110) * 0.2f;
					if (node14)
						node14->_86B4B0(0x23);
					SetParamFloat(node14, 0x108, vx);
					SetParamFloat(node14, 0x10c, vy);
					SetParamFloat(node14, 0x110, vz);
				}
				{
					//  Native in-vector for the conversion is
					//  built from {0,0,-1,0} stack stores and
					//  the params108 vec3 locals (pseudocode
					//  buffer at &local_20); modelled with
					//  the stored {0,0,-1,0} vector.
					float conv[4] = { 0.0f, 0.0f, -1.0f, 0.0f };
					if (node)
						node->ConvertDirectionToWorldSpaceV4((int*)conv);
					const float velx = ParamFloat(node14, 0x108);
					const float vely = ParamFloat(node14, 0x10c);
					const float velz = ParamFloat(node14, 0x110);
					const float f = slotF(0) * 0.4f;
					if (node14)
						node14->_86B4B0(0x23);
					SetParamFloat(node14, 0x108, conv[0] * 2.0f + velx);
					SetParamFloat(node14, 0x10c, f * -1.0f + conv[1] * 2.0f + vely);
					SetParamFloat(node14, 0x110, conv[2] * 2.0f + velz);
				}
				if (!gate(5))
					return;
				{
					Node* const node14 = ParamNode(node, 0x14);
					if (node14)
						node14->_86B4B0(0x6e);
					SetParamWord(node14, 0x2fc, 1);
					uint32_t buf[2] = { 0, 9 };
					SendScript_869E60(ParentNode(node), -36, buf);
				}
				if (!gate(6))
					return;
			}
		}
	Case6Tail:
		if (ParamFloat(ParentNode(node), 0x4c) > 0.0f)
		{
			thread->StoreMethodInformation(&Handler_5F6940, -1, &Handler_5F0680, node, (Scriptbaked*)GlobalScriptsArray[214]);
			if (!gate(7))
				return;
		}
	FinalTail:
		thread->SetCurrentStackState(8);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Purpose: Handler native @0x5F7660 (thread handler
	//  for methods 0x5BD/0x5BE/0x5BF): jump table
	//  @0x5F883C, states 0..0xD, 21 stack words. Slots:
	//  0-2 end pos, 3-6 end quat, 7-9 direction, 10-12 up,
	//  13-16 basis quat, 17-19 target pos, 20 blend timer.
	//  State 0 adjusts 21, identity slots 3-6/13-16,
	//  marker 10 + params[0x30] = 0, marker 7 +
	//  params[0x24] = Cache274 word, dispatch 0x5E
	//  {Cache7A0,-1} on parent, gate 1, send -14 {3} to
	//  params[0x14] node, gate 2. Slots 0-6 = parent
	//  MotionLayer world end pos/orient; slots 7-9 =
	//  ConvertDirectionToWorldSpace(GetInVector) on node,
	//  gate 3. Marker 0x39 copies dir to params[0x14]
	//  params+0x1E0; parent params[0xF8] clear -> poll
	//  prop 4 on parent params[0x94] node into params[0x14]
	//  params[0x1EC] (marker 0x3A). Slot8 = 0; direction
	//  length^2 <= 0 -> TriggerGlobalScript 0x5B6 on node,
	//  gate 4; else normalize dir into slots 7-9. Slots
	//  10-12 = GetUpVector; slots 13-16 = Helper_46BB10 of
	//  the {cross, up, dir, identity} basis matrix. Slots
	//  17-19 = parent params[0x98..A0] with y += 0.04 -
	//  1.233651; slot20 = 0. Parent params[0xF8] set ->
	//  parent SetCrossBlendSpeed(0), dispatch 0x4B {1.0f}
	//  on parent, gate 5, parent SetTargetCrossBlendFactor
	//  (1.0), dispatch 0x46 {Cache7A0,-1} on parent, gate 6.
	//  Shared tail: SetCrossBlendSpeed(0),
	//  SetTargetCrossBlendFactor(1.0), slot20 = 1.
	//  LAB_5F819F (states 7/8 gate 8): slot20 >= 1 ->
	//  SetWorldEndPos/Orient (slots 17-19/13-16), state 9
	//  + frame-wait; else slot20 += TimePassed*4 clamped,
	//  lerp pos, SetWorldEndPos, slerp quat slots 3-6 ->
	//  13-16, SetWorldEndOrient, state 7 + frame-wait.
	//  States 9/10 gate 10: SetWorldEndPos/Orient,
	//  SetWorldPos(node, slots 17-19), gate 11, send -18
	//  {slots17-19, slots13-16, 1} to params[0x14] node,
	//  gate 12, marker 0x2A parent params[0xF8] = 0,
	//  reinstall self (next Handler_5F4300), gate 13 ->
	//  pop. Pop tail: stack -= 21, pop.
	static void Handler_5F7660(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 0x15; ++i)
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
			if (std::getenv("TOD_WIRE_TRACE") && result != 0)
			{
				//  Wire state census: where the native wire handler parks.
				static int lastState = -2, lastGate = -1, lastResult = 0;
				if (state != lastState || gateIndex != lastGate || result != lastResult)
				{
					lastState = state; lastGate = gateIndex; lastResult = result;
					LogDump::LogA("WIREGATE 5F7660 state=%d gate=%d result=%d\n", state, gateIndex, result);
				}
			}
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
		auto crossBlendTail = [&]() {
			if (AnimLayer* const anim = ParentNode(node) ? dynamic_cast<AnimLayer*>(ParentNode(node)) : nullptr)
			{
				anim->SetCrossBlendSpeed(0.0f);
				anim->SetTargetCrossBlendFactor(1.0f);
			}
			slotF(0x14) = 1.0f;
		};
		if (state == 0)
		{
			thread->AdjustStackSize(0x15);
			slotF(3) = 0.0f;
			slotF(4) = 0.0f;
			slotF(5) = 0.0f;
			slotF(6) = 1.0f;
			slotF(13) = 0.0f;
			slotF(14) = 0.0f;
			slotF(15) = 0.0f;
			slotF(16) = 1.0f;
			if (node)
				node->_86B4B0(10);
			SetParamWord(node, 0x30, 0);
			{
				const uint32_t w = ParamWord(ParamNode(CacheScriptNode, 0x274), 4);
				if (node)
					node->_86B4B0(7);
				SetParamWord(node, 0x24, w);
			}
			{
				uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7a0), 0xffffffff };
				Node* const parent = ParentNode(node);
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
			goto Case4Tail;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			Node* const parent = ParentNode(node);
			if (AnimLayer* const anim = parent ? dynamic_cast<AnimLayer*>(parent) : nullptr)
				anim->SetTargetCrossBlendFactor(1.0f);
			{
				uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7a0), 0xffffffff };
				if (parent)
					parent->_86A250(0x46, buf);
			}
			if (!gate(6))
				return;
			crossBlendTail();
			goto Lab819F;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			crossBlendTail();
			goto Lab819F;
		}
		if (state == 7 || state == 8)
		{
			if (!gate(8))
				return;
			goto Lab819F;
		}
		if (state == 9 || state == 10)
		{
			if (!gate(10))
				return;
			goto Case9Body;
		}
		if (state == 0xb)
		{
			if (!gate(0xb))
				return;
			goto Case11Body;
		}
		if (state == 0xc)
		{
			if (!gate(0xc))
				return;
			goto Case12Body;
		}
		//  state 0xD
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0xd);
			if (result == 1)
				return;
		}
		popTail();
		return;
	Case1Body:
		{
			uint32_t buf[1] = { 3 };
			SendScript_869E60(ParamNode(node, 0x14), -14, buf);
		}
		if (!gate(2))
			return;
	Case2Body:
		if (MotionLayer* const motion = MotionParent(node))
		{
			Vector4f endPos;
			motion->GetWorldEndPos(endPos);
			slotF(0) = endPos.x;
			slotF(1) = endPos.y;
			slotF(2) = endPos.z;
			Orientation endOrient;
			motion->GetWorldEndOrient(endOrient);
			float eo[4];
			std::memcpy(eo, &endOrient, sizeof(eo));
			slotF(3) = eo[0];
			slotF(4) = eo[1];
			slotF(5) = eo[2];
			slotF(6) = eo[3];
		}
		{
			Vector4f inVec;
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			float buf[4] = { inVec.x, inVec.y, inVec.z, inVec.a };
			if (node)
				node->ConvertDirectionToWorldSpaceV4((int*)buf);
			slotF(7) = buf[0];
			slotF(8) = buf[1];
			slotF(9) = buf[2];
		}
		if (!gate(3))
			return;
	Case3Body:
		{
			Node* const node14 = ParamNode(node, 0x14);
			if (node14)
				node14->_86B4B0(0x39);
			SetParamFloat(node14, 0x1e0, slotF(7));
			SetParamFloat(node14, 0x1e4, slotF(8));
			SetParamFloat(node14, 0x1e8, slotF(9));
		}
		if (ParamWord(ParentNode(node), 0xf8) == 0)
		{
			uint32_t pv = 0;
			PollWord_869E80(ParamNode(ParentNode(node), 0x94), 4, pv);
			Node* const node14 = ParamNode(node, 0x14);
			if (node14)
				node14->_86B4B0(0x3a);
			SetParamWord(node14, 0x1ec, pv);
		}
		slotF(8) = 0.0f;
		if (slotF(7) * slotF(7) + slotF(9) * slotF(9) + slotF(8) * slotF(8) <= 0.0f)
		{
			if (node)
				node->TriggerGlobalScript(0x5b6, nullptr);
			if (!gate(4))
				return;
		}
		else
		{
			const float len = sqrtf(slotF(7) * slotF(7) + slotF(8) * slotF(8) + slotF(9) * slotF(9));
			if (len != 0.0f)
			{
				slotF(7) /= len;
				slotF(8) /= len;
				slotF(9) /= len;
			}
		}
	Case4Tail:
		{
			Vector4f upVec;
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			slotF(10) = upVec.x;
			slotF(11) = upVec.y;
			slotF(12) = upVec.z;
			const float dx = slotF(7), dy = slotF(8), dz = slotF(9);
			const float ux = slotF(10), uy = slotF(11), uz = slotF(12);
			float mat[16] = {
				dy * uz - dz * uy, dz * ux - dx * uz, dx * uy - dy * ux,
				0.0f, ux, uy, uz, 0.0f, dx, dy, dz, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f
			};
			float outq[4] = {};
			Helper_46BB10(mat, outq);
			slotF(13) = outq[0];
			slotF(14) = outq[1];
			slotF(15) = outq[2];
			slotF(16) = outq[3];
		}
		{
			Node* const parent = ParentNode(node);
			slotF(0x11) = ParamFloat(parent, 0x98);
			slotF(0x12) = ParamFloat(parent, 0x9c) + 0.04f;
			slotF(0x13) = ParamFloat(parent, 0xa0);
			slotF(0x12) = slotF(0x12) - 1.233651f;
			slotF(0x14) = 0.0f;
		}
		if (ParamWord(ParentNode(node), 0xf8) != 0)
		{
			Node* const parent = ParentNode(node);
			if (AnimLayer* const anim = parent ? dynamic_cast<AnimLayer*>(parent) : nullptr)
				anim->SetCrossBlendSpeed(0.0f);
			{
				float oneF = 1.0f;
				if (parent)
					parent->_86A250(0x4b, &oneF);
				//  Port fallback: the positional send above does not bind the
				//  hang animation on the port's controller. Bind the authored
				//  wire_glide slot so the motion layer can advance the ride.
				BindWireGlideFallback(parent);
				//  Expose the ctrl node so Scene can dispatch the native
				//  travel state (0x313) outside this handler's call stack.
				Scene::WireTravelCtrlNode = node;
			}
			if (!gate(5))
				return;
			if (AnimLayer* const anim = parent ? dynamic_cast<AnimLayer*>(parent) : nullptr)
				anim->SetTargetCrossBlendFactor(1.0f);
			{
				uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x7a0), 0xffffffff };
				if (parent)
					parent->_86A250(0x46, buf);
			}
			if (!gate(6))
				return;
		}
		crossBlendTail();
	Lab819F:
		if (slotF(0x14) >= 1.0f)
		{
			if (MotionLayer* const motion = MotionParent(node))
			{
				motion->SetWorldEndPos(Vector4f(slotF(0x11), slotF(0x12), slotF(0x13), 0.0f));
				float tq[4] = { slotF(13), slotF(14), slotF(15), slotF(16) };
				motion->SetWorldEndOrient(*reinterpret_cast<Orientation*>(tq));
			}
			thread->SetCurrentStackState(9);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
		{
			float t = slotF(0x14) + Scene::TimePassed * 4.0f;
			if (t < 0.0f)
				t = 0.0f;
			else if (t > 1.0f)
				t = 1.0f;
			slotF(0x14) = t;
			const float px = slotF(0x11) * t + slotF(0) * (1.0f - t);
			const float py = slotF(0x12) * t + slotF(1) * (1.0f - t);
			const float pz = slotF(0x13) * t + slotF(2) * (1.0f - t);
			if (MotionLayer* const motion = MotionParent(node))
			{
				motion->SetWorldEndPos(Vector4f(px, py, pz, 0.0f));
				float q0[4] = { slotF(3), slotF(4), slotF(5), slotF(6) };
				float q1[4] = { slotF(13), slotF(14), slotF(15), slotF(16) };
				Helper_46C070(q0, q1, t);
				motion->SetWorldEndOrient(*reinterpret_cast<Orientation*>(q1));
			}
		}
		thread->SetCurrentStackState(7);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	Case9Body:
		if (MotionLayer* const motion = MotionParent(node))
		{
			motion->SetWorldEndPos(Vector4f(slotF(0x11), slotF(0x12), slotF(0x13), 0.0f));
			float tq[4] = { slotF(13), slotF(14), slotF(15), slotF(16) };
			motion->SetWorldEndOrient(*reinterpret_cast<Orientation*>(tq));
		}
		{
			//  Native SetWorldPos (@0x88E600) takes the
			//  slots 17-19 vec3 buffer.
			float buf[4] = { slotF(0x11), slotF(0x12), slotF(0x13), 0.0f };
			// The native receiver at 0x5F8718 is the entity in params+0x20.
			Node* const actor = ParamNode(node, 0x20);
			if (actor && Node::IsLiveRegisteredNode(actor) && actor->m_Parent && actor->m_Position)
			{
				//  Port deviation: SetWorldPos -> SetPos recursively marks
				//  every descendant's quad-tree flags, and the player's
				//  child chain still contains a stale node that crashes that
				//  walk. Apply the same world-to-local conversion and mark
				//  only the actor's own quad-tree; child world matrices are
				//  recomputed from local transforms each frame anyway.
				Vector4f local;
				actor->m_Parent->ConvertFromWorldSpace(
					local, Vector4f(buf[0], buf[1], buf[2], 0.0f));
				actor->m_Position->m_Position = local;
				if (actor->m_QuadTree)
					actor->m_QuadTree->m_Owner->_484CC0(0);
			}
		}
		if (!gate(0xb))
			return;
	Case11Body:
		{
			float buf[8] = { slotF(0x11), slotF(0x12), slotF(0x13), slotF(13), slotF(14), slotF(15), slotF(16), 0.0f };
			*(uint32_t*)(buf + 7) = 1;
			SendScript_869E60(ParamNode(node, 0x14), -18, buf);
		}
		if (!gate(0xc))
			return;
	Case12Body:
		{
			Node* const parent = ParentNode(node);
			if (parent)
				parent->_86B4B0(0x2a);
			SetParamWord(parent, 0xf8, 0);
		}
		thread->StoreMethodInformation(&Handler_5F7660, -1, &Handler_5F4300, node, (Scriptbaked*)GlobalScriptsArray[214]);
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(0xd);
			if (result == 1)
				return;
		}
		popTail();
	}

	//  Purpose: Handler native @0x5F8FB0 (thread handler
	//  pushed by Handler_5F0680/5FA3E0 installs): jump
	//  table @0x5FA304, states 0..0xE, 19 stack words.
	//  State 0 adjusts 19, slots 5-8 identity, marker 9
	//  params[0x2C] = 0, marker 0xF parent params[0x6C] =
	//  0xC; params[0x34] set -> poll prop 0 into slots 0-2;
	//  parent GetWorldEndPos y -> slot3, Cache params[0x790]
	//  -> slot4; params[0x18] set && params[0x28] clear ->
	//  send -10 {0.5,0} to it, gate 1. Send -11
	//  {sin,0,0,cos,0} (0.54978 rad) to params[0x18] node,
	//  gate 2. Parent start-pos y check: slot1 -
	//  params[0x3C] <= y -> marker 0x10 + params[0x48] = 0,
	//  reinstall self (next Handler_5EF680), gate 3.
	//  Parent params[0x4C] z <= 0: params[0x48] set ->
	//  endPos.y - slot3 < params[0x3C] -> LAB_5F94BA;
	//  else marker 0x10 + params[0x48] = 0, reinstall self
	//  (next Handler_5F6940), gate 4. LAB_5F94BA: world pos
	//  of params[0x20] params[0x50] node -> slots 9-11
	//  (+0.5 y), gate 5; slots 12-14 (+1.0 y); dispatch
	//  0x47 on params[0x14] node with {slot15word, -1,
	//  slots9-14}; buffer word0 set -> slot15 = node14
	//  params[0x1F0] node +0x80 word, HasPropertyId gate
	//  (Cache params[0xCC]) + prop0 poll != 0 -> tail;
	//  out/left vectors converted on node, Rand_number
	//  blend into slots 16-18, gate 6. Else (word0 clear):
	//  poll 0xF5, TriggerGlobalScript 0x323 {0,3}, gate 7
	//  path below. params[0x20] params[0x14] != 7: slots
	//  16-18 += params[0x14] params108 (marker 0x23);
	//  Cache274 tick delta > 200 -> params[0x4C] = tick
	//  (marker 0x11), send -11 to params[0x20]
	//  params[0x70] node, gate 10, polls 0x698/0x69D on
	//  params[0x20] node, world pos buffer, send -2
	//  {0, node20, node20, poll69D, slots16-18, wp, 1} to
	//  parent? (modelled parent), gate 11. Send -36 {0,3}
	//  to parent, gate 12. Else (==7): polls 0x698 x2,
	//  prop 0x23 vec add into slots 16-18,
	//  AddScriptProperty 0x23/0x73, tick delta < 0xC9 ->
	//  tail; params[0x4C] = tick (marker 0x11), poll
	//  0x62D, TriggerGlobalScript 0x5B3, gate 8, polls,
	//  world pos, TriggerGlobalScript 0xD7 buffer, gate 9.
	//  LAB_5FA2AE: state 0xD + frame-wait. Pop tail:
	//  stack -= 19, pop.
	static void Handler_5F8FB0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 0x13; ++i)
				thread->DecrementStackSize();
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto frameWait13 = [&]() {
			thread->SetCurrentStackState(0xd);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		Node* const node20 = ParamNode(node, 0x20);
		if (std::getenv("TOD_WIRE_TRACE"))
		{
			//  Wire-follow state census: which entity carries the wire attach
			//  point and where it is over time. The native travel blends the
			//  attach node's world position into the player target, so a
			//  static attach node means no travel regardless of the animation.
			static int lastLoggedSecond = -1;
			const int second = (int)(Scene::TotalFrames / 30);
			if (second != lastLoggedSecond)
			{
				lastLoggedSecond = second;
				Node* const attach = ParamNode(node20, 0x50);
				Vector4f np{}, ap{};
				if (node20) node20->GetWorldPos(np);
				if (attach) attach->GetWorldPos(ap);
				LogDump::LogA("WIRE5F8FB0 state=%d node20=%s(%p) attach=%s(%p) nodePos=(%.1f,%.1f,%.1f) attachPos=(%.1f,%.1f,%.1f)\n",
				              state,
				              node20 && node20->GetName() ? node20->GetName() : "?", (void*)node20,
				              attach && attach->GetName() ? attach->GetName() : "?", (void*)attach,
				              np.x, np.y, np.z, ap.x, ap.y, ap.z);
			}
		}
		Node* n1f0h = nullptr;
		uint32_t w80h = 0;
		Node* pollNodeH = nullptr;
		uint32_t hasBufH[4] = {};
		uint32_t poll0wH = 0;
		Vector4f outVecH;
		float conv1H[4] = {};
		Vector4f leftVecH;
		float conv2H[4] = {};
		float randFH = 0.0f;
		float blendH = 0.0f;
		Node* node14bH = nullptr;
		Vector4f curH;
		int32_t tickNowH = 0;
		int32_t tickPrevH = 0;
		Node* node14H = nullptr;
		uint32_t buf47H[8] = {};
		Node* pollNode7H = nullptr;
		uint32_t tmpwH = 0;
		uint32_t prop23H[3] = {};
		if (state == 0)
		{
			thread->AdjustStackSize(0x13);
			slotF(5) = 0.0f;
			slotF(6) = 0.0f;
			slotF(7) = 0.0f;
			slotF(8) = 1.0f;
			if (node)
				node->_86B4B0(9);
			SetParamWord(node, 0x2c, 0);
			Node* const parent = ParentNode(node);
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0xc);
			if (ParamWord(node, 0x34) != 0)
			{
				uint32_t p0[3] = {};
				PollWords_869E80(ParamNode(node, 0x34), 0, p0);
				thread->CurrentLocalSlot(0) = (int)p0[0];
				thread->CurrentLocalSlot(1) = (int)p0[1];
				thread->CurrentLocalSlot(2) = (int)p0[2];
			}
			if (MotionLayer* const motion = MotionParent(node))
			{
				Vector4f endPos;
				motion->GetWorldEndPos(endPos);
				slotF(3) = endPos.y;
			}
			thread->CurrentLocalSlot(4) = (int)ParamWord(CacheScriptNode, 0x790);
			if (ParamWord(node, 0x18) != 0 && ParamWord(node, 0x28) == 0)
			{
				uint32_t buf[2];
				{
					float f05 = 0.5f;
					std::memcpy(&buf[0], &f05, sizeof(float));
				}
				buf[1] = 0;
				SendScript_869E60(ParamNode(node, 0x18), -10, buf);
				if (!gate(1))
					return;
				goto Case1Send;
			}
			goto Case1Gate;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
		Case1Send:
			{
				const float c = Helper_4659A0(0.5497786998748779f);
				const float s = Helper_465AA0(0.5497786998748779f);
				float buf[5] = { s, 0.0f, 0.0f, c, 0.0f };
				SendScript_869E60(ParamNode(node, 0x18), -11, buf);
			}
		Case1Gate:
			if (!gate(2))
				return;
			goto PostSwitch;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto PostSwitch;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto PostSwitch2;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto Lab94Ba;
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
			goto Lab9Bb6;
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
		if (state == 9)
		{
			if (!gate(9))
				return;
			frameWait13();
			return;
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
			goto Case11Tail;
		}
		if (state == 0xc)
		{
			if (!gate(0xc))
				return;
			goto LabA2Ae;
		}
		//  states 0xD/0xE
		if (!gate(0xe))
			return;
		frameWait13();
		return;
	PostSwitch:
		{
			Node* const parent = ParentNode(node);
			const float startY = ParamFloat(parent, 0x168);
			if (slotF(1) - ParamFloat(node, 0x3c) <= startY)
			{
				if (node)
					node->_86B4B0(0x10);
				SetParamWord(node, 0x48, 0);
				thread->StoreMethodInformation(&Handler_5F8FB0, -1, &Handler_5EF680, node, (Scriptbaked*)GlobalScriptsArray[214]);
				if (!gate(3))
					return;
			}
		}
	PostSwitch2:
		{
			Node* const parent = ParentNode(node);
			const float pz = ParamFloat(parent, 0x4c);
			if (pz <= 0.0f)
			{
				bool toLab = false;
				if (ParamWord(node, 0x48) != 0)
				{
					Vector4f endPos;
					if (MotionLayer* const motion = MotionParent(node))
						motion->GetWorldEndPos(endPos);
					if (endPos.y - slotF(3) < ParamFloat(node, 0x3c))
						toLab = true;
				}
				if (!toLab)
				{
					if (node)
						node->_86B4B0(0x10);
					SetParamWord(node, 0x48, 0);
					thread->StoreMethodInformation(&Handler_5F8FB0, -1, &Handler_5F6940, node, (Scriptbaked*)GlobalScriptsArray[214]);
					if (!gate(4))
						return;
				}
			}
		}
	Lab94Ba:
		{
			Vector4f wp;
			Node* const target50 = ParamNode(node20, 0x50);
			if (target50)
				target50->GetWorldPos(wp);
			slotF(9) = wp.x;
			slotF(10) = wp.y + 0.5f;
			slotF(11) = wp.z;
		}
		if (!gate(5))
			return;
	Case5Body:
		slotF(12) = slotF(9);
		slotF(13) = slotF(10) + 0.5f;
		slotF(14) = slotF(11);
		{
			node14H = ParamNode(node, 0x14);
			//  Buffer word0 (fStack_2c) is uninitialized in
			//  the pseudocode locals; the dispatch writes
			//  the return word there. Modelled zeroed.
			buf47H[0] = 0xffffffff;
			buf47H[1] = 0xffffffff;
			buf47H[2] = buf47H[3] = buf47H[4] = buf47H[5] = buf47H[6] = buf47H[7] = 0;
			//  Native buffer (asm): {word0, -1, slot9, slot10,
			//  slot11, slot12, slot13, slot14} with word0 the
			//  params[0x1F0] word of the params[0x14] node.
			buf47H[0] = ParamWord(node14H, 0x1f0);
			buf47H[1] = 0xffffffff;
			buf47H[2] = (uint32_t)thread->CurrentLocalSlot(9);
			buf47H[3] = (uint32_t)thread->CurrentLocalSlot(10);
			buf47H[4] = (uint32_t)thread->CurrentLocalSlot(11);
			buf47H[5] = (uint32_t)thread->CurrentLocalSlot(12);
			buf47H[6] = (uint32_t)thread->CurrentLocalSlot(13);
			buf47H[7] = (uint32_t)thread->CurrentLocalSlot(14);
			if (node14H)
				node14H->_86A250(0x47, buf47H);
			if (buf47H[0] != 0)
			{
				n1f0h = (Node*)(uintptr_t)ParamWord(node14H, 0x1f0);
				w80h = n1f0h ? *(const uint32_t*)((const char*)n1f0h + 0x80) : 0;
				thread->CurrentLocalSlot(15) = (int)w80h;
				pollNodeH = (Node*)(uintptr_t)w80h;
				hasBufH[0] = 0;
				hasBufH[1] = ParamWord(CacheScriptNode, 0xcc);
				hasBufH[2] = 0;
				hasBufH[3] = 0;
				if (pollNodeH)
					pollNodeH->HasPropertyId((int*)hasBufH);
				poll0wH = 0;
				PollWord_869E80(node20, 0, poll0wH);
				if (hasBufH[0] == 0 || poll0wH != 0)
				{
					frameWait13();
					return;
				}
				if (tBuiltin)
					tBuiltin->GetOutVector(outVecH);
				conv1H[0] = slotF(12);
				conv1H[1] = slotF(13);
				conv1H[2] = slotF(14);
				conv1H[3] = 0.0f;
				if (node)
					node->ConvertDirectionToWorldSpaceV4((int*)conv1H);
				if (tBuiltin)
					tBuiltin->GetLeftVector(leftVecH);
				conv2H[0] = leftVecH.x;
				conv2H[1] = leftVecH.y;
				conv2H[2] = leftVecH.z;
				conv2H[3] = leftVecH.a;
				if (node)
					node->ConvertDirectionToWorldSpaceV4((int*)conv2H);
				randFH = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&randFH);
				blendH = randFH - 0.5f;
				slotF(16) = conv2H[0] * blendH * 6.0f + conv1H[0] * 3.0f;
				slotF(17) = conv2H[1] * blendH * 6.0f + conv1H[1] * 3.0f;
				slotF(18) = conv2H[2] * blendH * 6.0f + conv1H[2] * 3.0f;
				if (!gate(6))
					return;
			Lab9Bb6:
				if (ParamWord(node20, 0x14) != 7)
				{
					node14bH = ParamNode(node, 0x14);
					curH.x = ParamFloat(node14bH, 0x108);
					curH.y = ParamFloat(node14bH, 0x10c);
					curH.z = ParamFloat(node14bH, 0x110);
					slotF(16) += curH.x;
					slotF(17) += curH.y;
					slotF(18) += curH.z;
					if (node14bH)
						node14bH->_86B4B0(0x23);
					SetParamFloat(node14bH, 0x108, slotF(16));
					SetParamFloat(node14bH, 0x10c, slotF(17));
					SetParamFloat(node14bH, 0x110, slotF(18));
					tickNowH = (int32_t)ParamWord(ParamNode(CacheScriptNode, 0x274), 4);
					tickPrevH = (int32_t)ParamWord(node, 0x4c);
					if (tickNowH - tickPrevH > 200)
					{
						if (node)
							node->_86B4B0(0x11);
						SetParamWord(node, 0x4c, (uint32_t)tickNowH);
						SendScript_869E60(ParamNode(node20, 0x70), -11, nullptr);
						if (!gate(10))
							return;
					Case10Body:
						{
							uint32_t poll698 = 0, poll69d = 0;
							PollWord_86A6A0(node20, 0x698, poll698);
							PollWord_86A6A0(node20, 0x69d, poll69d);
							Vector4f wp2;
							if (node20)
								node20->GetWorldPos(wp2);
							uint32_t buf[11] = { 0, ParamWord(node, 0x20), ParamWord(node, 0x20), poll69d,
								(uint32_t)thread->CurrentLocalSlot(16), (uint32_t)thread->CurrentLocalSlot(17), (uint32_t)thread->CurrentLocalSlot(18), 0, 0, 0, 1 };
							float wpv[3] = { wp2.x, wp2.y, wp2.z };
							std::memcpy(buf + 7, wpv, sizeof(wpv));
							SendScript_869E60(ParentNode(node), -2, buf);
						}
						if (!gate(0xb))
							return;
					}
				Case11Tail:
					{
						uint32_t buf[2] = { 0, 3 };
						SendScript_869E60(ParentNode(node), -36, buf);
					}
					if (!gate(0xc))
						return;
					frameWait13();
					return;
				}
				//  params[0x20] params[0x14] == 7 path
				goto Case7Body;
			}
			//  dispatch word0 clear path
			{
				uint32_t pollF5 = 0;
				PollWord_86A6A0(node20, 0xf5, pollF5);
			}
			{
				uint32_t buf[2] = { 0, 3 };
				if (node20)
					node20->TriggerGlobalScript(0x323, buf);
			}
			if (!gate(7))
				return;
		Case7Body:
			{
				pollNode7H = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(15);
				tmpwH = 0;
				PollWord_86A6A0(pollNode7H ? pollNode7H : node20, 0x698, tmpwH);
				PollWord_86A6A0(pollNode7H ? pollNode7H : node20, 0x698, tmpwH);
				PollWords_869E80((Node*)(uintptr_t)tmpwH, 0x23, prop23H);
				slotF(16) += *reinterpret_cast<float*>(&prop23H[0]);
				slotF(17) += *reinterpret_cast<float*>(&prop23H[1]);
				slotF(18) += *reinterpret_cast<float*>(&prop23H[2]);
				{
					uint32_t bufv[3] = { (uint32_t)thread->CurrentLocalSlot(16), (uint32_t)thread->CurrentLocalSlot(17), (uint32_t)thread->CurrentLocalSlot(18) };
					Node* const addNode = (Node*)(uintptr_t)tmpwH;
					if (addNode)
						addNode->AddScriptProperty(0x23, bufv);
				}
				PollWord_86A6A0(pollNode7H ? pollNode7H : node20, 0x698, tmpwH);
				{
					uint32_t v20 = ParamWord(node, 0x20);
					Node* const addNode = pollNode7H ? pollNode7H : node20;
					if (addNode)
						addNode->AddScriptProperty(0x73, &v20);
				}
				tickNowH = (int32_t)ParamWord(ParamNode(CacheScriptNode, 0x274), 4);
				tickPrevH = (int32_t)ParamWord(node, 0x4c);
				if (tickNowH - tickPrevH < 0xc9)
				{
					frameWait13();
					return;
				}
				if (node)
					node->_86B4B0(0x11);
				SetParamWord(node, 0x4c, (uint32_t)tickNowH);
				{
					uint32_t poll62d = 0;
					PollWord_86A6A0(node20, 0x62d, poll62d);
				}
				if (node)
					node->TriggerGlobalScript(0x5b3, nullptr);
				if (!gate(8))
					return;
			Case8Tail:
				{
					uint32_t poll698 = 0, poll69d = 0;
					PollWord_86A6A0(node20, 0x698, poll698);
					PollWord_86A6A0(node20, 0x69d, poll69d);
					Vector4f wp2;
					if (node20)
						node20->GetWorldPos(wp2);
					uint32_t buf[11] = { 0, ParamWord(node, 0x20), ParamWord(node, 0x20), poll69d,
						(uint32_t)thread->CurrentLocalSlot(16), (uint32_t)thread->CurrentLocalSlot(17), (uint32_t)thread->CurrentLocalSlot(18), 0, 0, 0, 1 };
					float wpv[3] = { wp2.x, wp2.y, wp2.z };
					std::memcpy(buf + 7, wpv, sizeof(wpv));
					if (node20)
						node20->TriggerGlobalScript(0xd7, buf);
				}
				if (!gate(9))
					return;
				frameWait13();
				return;
			}
		}
	LabA2Ae:
		frameWait13();
	}

	//  Purpose: Handler native @0x5F0C40 (thread handler
	//  for method 0x313): jump table @0x5F4070, states
	//  0..0x19, 54 stack words. Slots: 0-2 in-vector,
	//  3-5 converted dir, 6-9 quat A, 10-13 quat B,
	//  14-17 quat C, 18-21 quat D, 22-25 quat E, 26-29 quat
	//  F, 30-32 start pos, 33-35 delta, 36-38 end pos,
	//  39 timer (else branch) / 40-42 start pos, 43-46 quat
	//  G, 47-50 end pos (if branch), 50-53 quat H.
	//  State 0 adjusts 54, identity quats to slots 6-29 and
	//  46-53, marker 0xF parent params[0x6C] = 0xD;
	//  params[0x34] set -> slots 0-2 = converted in-vector
	//  on node. Fallthrough: slots 3-5 = dir-converted
	//  slots 0-2, gate 2, marker 8 sets params[0x28] by
	//  dir.z sign. params[0x28]==0 branch: dispatch 0x5E
	//  {Cache794,Cache1FC} on parent, gate 0x11, send -14
	//  {3} to params[0x14] node, gate 0x12, parent end pos
	//  (vec3 copy @0x484ED0) into slots 40-42, Helper_5EFFF0
	//  (end pos, y+0.5 bound) into slots 43-45, gate 0x13,
	//  world orient of params[0x20] node into slots 46-49,
	//  gate 0x14; params[0x34] set -> rotate that quat by
	//  -pi/2 (z) into slots 50-53 (copy16 @0x48F2C0),
	//  gate 0x15. Slot39 = 0. LAB_5F3F2A: timer +=
	//  TimePassed*2.5; >= 1 -> SetWorldEndPos/Orient
	//  (slots 43-45/50-53), state 0x16 + sleep -1.
	//  LAB_5F3B40 (states 0x16/0x17 gate 0x17): lerp
	//  slots 40-42 -> 43-45, SetWorldEndPos, slerp slots
	//  46-49 -> 50-53, SetWorldEndOrient, state 0x18 +
	//  frame-wait. States 0x18/0x19 gate 0x19 ->
	//  LAB_5F3F2A. State 0xE gate 0xE -> state 0xF + sleep;
	//  states 0xF/0x10 gate 0x10 pop-only.
	//  Else branch: world orient of params[0x20] node into
	//  slots 6-9, gate 3; params[0x34] set -> rotate by
	//  -pi/2 into slots 10-13, gate 4. Marker 5 on Common
	//  node sets its params[0x54] = 1; slots 14-17 =
	//  params[0x18] node orient or identity; slots 18-21 =
	//  identity rotated by -pi/2; params[0x18] set -> send
	//  -10 {50,1} to it, gate 5. Dir.x > 0 swaps the
	//  +/-pi/4 rotations of slots 18-21 -> 22-25 and slots
	//  10-13 -> 26-29. Marker 9 parent params[0x34] = 1,
	//  dispatch 0x5E on parent, gate 6, send -14 {3} to
	//  params[0x14] node, gate 7, parent start pos into
	//  slots 30-32, dispatch 0x45 {Cache794,Cache1FC} and
	//  0x46 {res quat} on parent, conj-normalized quat
	//  chain into slots 33-35, gate 8, parent end pos via
	//  Helper_5EFFF0 (y+0.5) into slots 36-38 minus slots
	//  33-35. LAB_5F2E03 gate 9, slot39 = 0. LAB_5F2E57
	//  (states 0xC/0xD gate 0xD): timer >= 1 ->
	//  SetWorldStartOrient/Pos, params[0x18] set ->
	//  marker 0xE + params[0xB0] = 5.0, rotate slots 18-21
	//  by 0.7068583, send -11 {res,4} to it, gate 0xE,
	//  state 0xF + sleep. Else timer += TimePassed*2.5
	//  clamped; t >= 0.5 -> slerp F->B (2t-1),
	//  SetWorldStartOrient(identity), params[0x18] set ->
	//  slerp E->D, send -11 {identity quat,1} to it,
	//  gate 0xB; else slerp A->F (2t), SetWorldStartOrient
	//  (identity), params[0x18] set -> slerp C->E, send
	//  -11 to it, gate 10. Lerp slots 30-32 -> 36-38,
	//  SetWorldStartPos, state 0xC + frame-wait.
	//  States 10/0xB gate 10/0xB -> lerp tail. Pop tail:
	//  stack -= 54, pop.
	static void Handler_5F0C40(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 0x36; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x19)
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
		auto rotZ = [](const float qx, const float qy, const float qz, const float qw, const float c, const float s, float res[4]) {
			res[0] = qx * c - qz * s;
			res[1] = qw * s + qy * c;
			res[2] = qz * c + qx * s;
			res[3] = qw * c - qy * s;
		};
		auto frameWaitTail = [&](const int nextState) {
			thread->SetCurrentStackState(nextState);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		Node* const parent = ParentNode(node);
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node18 = ParamNode(node, 0x18);
		Node* const node20 = ParamNode(node, 0x20);
		if (state == 0)
		{
			thread->AdjustStackSize(0x36);
			for (int base = 6; base <= 26; base += 4)
			{
				slotF(base) = 0.0f;
				slotF(base + 1) = 0.0f;
				slotF(base + 2) = 0.0f;
				slotF(base + 3) = 1.0f;
			}
			slotF(0x2e) = 0.0f;
			slotF(0x2f) = 0.0f;
			slotF(0x30) = 0.0f;
			slotF(0x31) = 1.0f;
			slotF(0x32) = 0.0f;
			slotF(0x33) = 0.0f;
			slotF(0x34) = 0.0f;
			slotF(0x35) = 1.0f;
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0xd);
			if (ParamWord(node, 0x34) != 0)
			{
				Vector4f inVec;
				if (tBuiltin)
					tBuiltin->GetInVector(inVec);
				float buf[4] = { inVec.x, inVec.y, inVec.z, inVec.a };
				if (node)
					node->ConvertDirectionToWorldSpaceV4((int*)buf);
				slotF(0) = buf[0];
				slotF(1) = buf[1];
				slotF(2) = buf[2];
				if (!gate(1))
					return;
				goto AfterSwitch;
			}
			goto AfterSwitch;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto AfterSwitch;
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
			goto Marker5Block;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto DirRotateBlock;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto Send14Block;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto GetStartPosBlock;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto GetEndPosBlock;
		}
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto TimerZeroBlock;
		}
		if (state == 10)
		{
			if (!gate(10))
				return;
			goto PosLerpB;
		}
		if (state == 11)
		{
			if (!gate(0xb))
				return;
			goto PosLerpB;
		}
		if (state == 12 || state == 13)
		{
			if (!gate(0xd))
				return;
			goto TimerCheckElseEntry;
		}
		if (state == 14)
		{
			if (!gate(0xe))
				return;
			thread->SetCurrentStackState(0xf);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		if (state == 15 || state == 16)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(0x10);
				if (result == 1)
					return;
			}
			popTail();
			return;
		}
		if (state == 0x11)
		{
			if (!gate(0x11))
				return;
			goto Send14IfBlock;
		}
		if (state == 0x12)
		{
			if (!gate(0x12))
				return;
			goto Case12Body;
		}
		if (state == 0x13)
		{
			if (!gate(0x13))
				return;
			goto Case13Body;
		}
		if (state == 0x14)
		{
			if (!gate(0x14))
				return;
			goto Case14Body;
		}
		if (state == 0x15)
		{
			if (!gate(0x15))
				return;
			goto Slot39ZeroIf;
		}
		if (state == 0x16 || state == 0x17)
		{
			if (!gate(0x17))
				return;
			goto BlockA;
		}
		//  states 0x18/0x19
		if (!gate(0x19))
			return;
		goto TimerCheckIfEntry;
	AfterSwitch:
		{
			float buf[4] = { slotF(0), slotF(1), slotF(2), 0.0f };
			if (node)
				node->ConvertDirectionFromWorldSpaceV4((int*)buf);
			slotF(3) = buf[0];
			slotF(4) = buf[1];
			slotF(5) = buf[2];
		}
		if (!gate(2))
			return;
	Case2Body:
		if (node)
			node->_86B4B0(8);
		SetParamWord(node, 0x28, slotF(5) <= 0.0f ? 0 : 1);
		if (ParamWord(node, 0x28) == 0)
		{
			{
				uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x794), ParamWord(CacheScriptNode, 0x1fc) };
				if (parent)
					parent->_86A250(0x5e, buf);
			}
			if (!gate(0x11))
				return;
		Send14IfBlock:
			{
				uint32_t buf[1] = { 3 };
				SendScript_869E60(node14, -14, buf);
			}
			if (!gate(0x12))
				return;
		Case12Body:
			{
				Vector4f endPos;
				if (MotionLayer* const motion = MotionParent(node))
					motion->GetWorldEndPos(endPos);
				slotF(0x28) = endPos.x;
				slotF(0x29) = endPos.y;
				slotF(0x2a) = endPos.z;
				float buf3[4] = { endPos.x, endPos.y, endPos.z, endPos.y + 0.5f };
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = node;
				Helper_5EFFF0(thread, buf3);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
				slotF(0x2b) = buf3[0];
				slotF(0x2c) = buf3[1];
				slotF(0x2d) = buf3[2];
			}
			if (!gate(0x13))
				return;
		Case13Body:
			{
				float orient[4] = {};
				if (node20)
					node20->GetWorldOrient((int*)orient);
				slotF(0x2e) = orient[0];
				slotF(0x2f) = orient[1];
				slotF(0x30) = orient[2];
				slotF(0x31) = orient[3];
			}
			if (!gate(0x14))
				return;
		Case14Body:
			if (ParamWord(node, 0x34) != 0)
			{
				float q[4] = {};
				if (node20)
					node20->GetWorldOrient((int*)q);
				float tmp[4] = {};
				if (node)
					node->GetOrient(*reinterpret_cast<Orientation*>(tmp));
				const float c = Helper_4659A0(-1.5707963705062866f);
				const float s = Helper_465AA0(-1.5707963705062866f);
				float res[4];
				rotZ(q[0], q[1], q[2], q[3], c, s, res);
				slotF(0x32) = res[0];
				slotF(0x33) = res[1];
				slotF(0x34) = res[2];
				slotF(0x35) = res[3];
				if (!gate(0x15))
					return;
			}
		Slot39ZeroIf:
			slotF(0x27) = 0.0f;
		TimerCheckIfEntry:
			slotF(0x27) = slotF(0x27) + Scene::TimePassed * 2.5f;
			if (slotF(0x27) >= 1.0f)
			{
				if (MotionLayer* const motion = MotionParent(node))
				{
					motion->SetWorldEndPos(Vector4f(slotF(0x2b), slotF(0x2c), slotF(0x2d), 0.0f));
					float tq[4] = { slotF(0x32), slotF(0x33), slotF(0x34), slotF(0x35) };
					motion->SetWorldEndOrient(*reinterpret_cast<Orientation*>(tq));
				}
				thread->SetCurrentStackState(0x16);
				thread->SetSleepTime(-1.0f, false);
				return;
			}
		BlockA:
			{
				const float t = slotF(0x27);
				const float px = slotF(0x2b) * t + slotF(0x28) * (1.0f - t);
				const float py = slotF(0x2c) * t + slotF(0x29) * (1.0f - t);
				const float pz = slotF(0x2d) * t + slotF(0x2a) * (1.0f - t);
				if (MotionLayer* const motion = MotionParent(node))
				{
					motion->SetWorldEndPos(Vector4f(px, py, pz, 0.0f));
					float q0[4] = { slotF(0x2e), slotF(0x2f), slotF(0x30), slotF(0x31) };
					float q1[4] = { slotF(0x32), slotF(0x33), slotF(0x34), slotF(0x35) };
					Helper_46C070(q0, q1, t);
					motion->SetWorldEndOrient(*reinterpret_cast<Orientation*>(q1));
				}
			}
			frameWaitTail(0x18);
			return;
		}
		//  else branch (params[0x28] != 0)
		{
			float orient[4] = {};
			if (node20)
				node20->GetWorldOrient((int*)orient);
			slotF(6) = orient[0];
			slotF(7) = orient[1];
			slotF(8) = orient[2];
			slotF(9) = orient[3];
		}
		if (!gate(3))
			return;
	Case3Body:
		if (ParamWord(node, 0x34) != 0)
		{
			float q[4] = {};
			if (node20)
				node20->GetWorldOrient((int*)q);
			float tmp[4] = {};
			if (node)
				node->GetOrient(*reinterpret_cast<Orientation*>(tmp));
			const float c = Helper_4659A0(-1.5707963705062866f);
			const float s = Helper_465AA0(-1.5707963705062866f);
			float res[4];
			rotZ(q[0], q[1], q[2], q[3], c, s, res);
			slotF(10) = res[0];
			slotF(11) = res[1];
			slotF(12) = res[2];
			slotF(13) = res[3];
			if (!gate(4))
				return;
		}
	Marker5Block:
		if (CommonScriptNode)
			CommonScriptNode->_86B4B0(5);
		SetParamWord(CommonScriptNode, 0x54, 1);
		if (ParamWord(node, 0x18) == 0)
		{
			slotF(14) = 0.0f;
			slotF(15) = 0.0f;
			slotF(16) = 0.0f;
			slotF(17) = 1.0f;
		}
		else
		{
			float oq[4] = {};
			if (node18)
				node18->GetOrient(*reinterpret_cast<Orientation*>(oq));
			slotF(14) = oq[0];
			slotF(15) = oq[1];
			slotF(16) = oq[2];
			slotF(17) = oq[3];
		}
		{
			const float c = Helper_4659A0(-1.5707963705062866f);
			const float s = Helper_465AA0(-1.5707963705062866f);
			float res[4];
			rotZ(0.0f, 0.0f, 0.0f, 1.0f, c, s, res);
			slotF(18) = res[0];
			slotF(19) = res[1];
			slotF(20) = res[2];
			slotF(21) = res[3];
		}
		if (ParamWord(node, 0x18) != 0)
		{
			uint32_t buf[2];
			{
				float f50 = 50.0f;
				std::memcpy(&buf[0], &f50, sizeof(float));
			}
			buf[1] = 1;
			SendScript_869E60(node18, -10, buf);
			if (!gate(5))
				return;
		}
	DirRotateBlock:
		{
			float resA[4], resB[4];
			if (slotF(3) > 0.0f)
			{
				float c1 = Helper_4659A0(0.7853981852531433f);
				float s1 = Helper_465AA0(0.7853981852531433f);
				rotZ(slotF(18), slotF(19), slotF(20), slotF(21), c1, s1, resA);
				float c2 = Helper_4659A0(-0.7853981852531433f);
				float s2 = Helper_465AA0(-0.7853981852531433f);
				rotZ(slotF(10), slotF(11), slotF(12), slotF(13), c2, s2, resB);
			}
			else
			{
				float c1 = Helper_4659A0(-0.7853981852531433f);
				float s1 = Helper_465AA0(-0.7853981852531433f);
				rotZ(slotF(18), slotF(19), slotF(20), slotF(21), c1, s1, resA);
				float c2 = Helper_4659A0(0.7853981852531433f);
				float s2 = Helper_465AA0(0.7853981852531433f);
				rotZ(slotF(10), slotF(11), slotF(12), slotF(13), c2, s2, resB);
			}
			slotF(0x16) = resA[0];
			slotF(0x17) = resA[1];
			slotF(0x18) = resA[2];
			slotF(0x19) = resA[3];
			slotF(0x1a) = resB[0];
			slotF(0x1b) = resB[1];
			slotF(0x1c) = resB[2];
			slotF(0x1d) = resB[3];
		}
		if (parent)
			parent->_86B4B0(9);
		SetParamWord(parent, 0x34, 1);
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x794), ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (!gate(6))
			return;
	Send14Block:
		{
			uint32_t buf[1] = { 3 };
			SendScript_869E60(node14, -14, buf);
		}
		if (!gate(7))
			return;
	GetStartPosBlock:
		{
			Vector4f startPos;
			if (MotionLayer* const motion = MotionParent(node))
				motion->GetWorldStartPos(startPos);
			slotF(0x1e) = startPos.x;
			slotF(0x1f) = startPos.y;
			slotF(0x20) = startPos.z;
		}
		{
			uint32_t buf45[2] = { ParamWord(CacheScriptNode, 0x794), ParamWord(CacheScriptNode, 0x1fc) };
			if (parent)
				parent->_86A250(0x45, buf45);
			float buf44[4] = { slotF(0x1a), slotF(0x1b), slotF(0x1c), slotF(0x1d) };
			if (parent)
				parent->_86A250(0x44, buf44);
			//  Conj-normalized quat chain (pseudocode):
			//  diff = buf45xyz - buf44xyz... modelled with
			//  the dispatch buffers above (buf45 result in
			//  buf45 words 0-2 as floats, buf44 overwritten
			//  by the 0x44 dispatch).
			const float qx = slotF(10), qy = slotF(11), qz = slotF(12), qw = slotF(13);
			const float invLen = 1.0f / sqrtf(qx * qx + qy * qy + qz * qz + qw * qw);
			const float cnx = 0.0f - qx * invLen;
			const float cny = 0.0f - qy * invLen;
			const float cnz = 0.0f - qz * invLen;
			const float cnw = qw * invLen;
			float diffv[3];
			{
				float b45f[3];
				std::memcpy(b45f, buf45, sizeof(b45f));
				diffv[0] = b45f[0] - buf44[0];
				diffv[1] = b45f[1] - buf44[1];
				diffv[2] = b45f[2] - buf44[2];
			}
			//  tmp1 = conjNorm (x) {diff,0}; tmp2 = q (x) tmp1
			float tmp1[4];
			tmp1[0] = cnw * diffv[0] + cnx * 0.0f + (cny * 0.0f - cnz * diffv[1]);
			tmp1[1] = cnw * diffv[1] + cny * 0.0f + (cnz * diffv[0] - cnx * 0.0f);
			tmp1[2] = cnw * diffv[2] + cnz * 0.0f + (cnx * diffv[1] - cny * diffv[0]);
			tmp1[3] = cnw * 0.0f - (cnx * diffv[0] + cny * diffv[1] + cnz * diffv[2]);
			slotF(0x21) = qw * tmp1[0] + qx * tmp1[3] + (qy * tmp1[2] - qz * tmp1[1]);
			slotF(0x22) = qw * tmp1[1] + qy * tmp1[3] + (qz * tmp1[0] - qx * tmp1[2]);
			slotF(0x23) = qw * tmp1[2] + qz * tmp1[3] + (qx * tmp1[1] - qy * tmp1[0]);
		}
		if (!gate(8))
			return;
	GetEndPosBlock:
		{
			Vector4f endPos;
			if (MotionLayer* const motion = MotionParent(node))
				motion->GetWorldEndPos(endPos);
			float buf3[4] = { endPos.x, endPos.y, endPos.z, endPos.y + 0.5f };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5EFFF0(thread, buf3);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			slotF(0x24) = buf3[0] - slotF(0x21);
			slotF(0x25) = buf3[1] - slotF(0x22);
			slotF(0x26) = buf3[2] - slotF(0x23);
		}
		if (!gate(9))
			return;
	TimerZeroBlock:
		slotF(0x27) = 0.0f;
	TimerCheckElseEntry:
		if (slotF(0x27) >= 1.0f)
		{
			if (MotionLayer* const motion = MotionParent(node))
			{
				float tq[4] = { slotF(10), slotF(11), slotF(12), slotF(13) };
				motion->SetWorldStartOrient(*reinterpret_cast<Orientation*>(tq));
				motion->SetWorldStartPos(Vector4f(slotF(0x24), slotF(0x25), slotF(0x26), 0.0f));
			}
			if (ParamWord(node, 0x18) != 0)
			{
				if (node18)
					node18->_86B4B0(0xe);
				SetParamFloat(node18, 0xb0, 5.0f);
				float tmp[4] = {};
				if (node)
					node->GetOrient(*reinterpret_cast<Orientation*>(tmp));
				const float c = Helper_4659A0(0.7068583369255066f);
				const float s = Helper_465AA0(0.7068583369255066f);
				float res[4];
				rotZ(slotF(18), slotF(19), slotF(20), slotF(21), c, s, res);
				uint32_t buf[5];
				std::memcpy(buf, res, sizeof(res));
				buf[4] = 4;
				SendScript_869E60(node18, -11, buf);
				if (!gate(0xe))
					return;
			}
			thread->SetCurrentStackState(0xf);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		{
			float t = slotF(0x27) + Scene::TimePassed * 2.5f;
			float clamped = 0.0f;
			if (t >= 0.0f)
			{
				clamped = 1.0f;
				if (t <= 1.0f)
					clamped = t;
			}
			slotF(0x27) = clamped;
			t = clamped;
			if (t >= 0.5f)
			{
				float q0[4] = { slotF(0x1a), slotF(0x1b), slotF(0x1c), slotF(0x1d) };
				float q1[4] = { slotF(10), slotF(11), slotF(12), slotF(13) };
				Helper_46C070(q0, q1, t * 2.0f - 1.0f);
				slotF(10) = q1[0];
				slotF(11) = q1[1];
				slotF(12) = q1[2];
				slotF(13) = q1[3];
				if (MotionLayer* const motion = MotionParent(node))
				{
					float ident[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
					motion->SetWorldStartOrient(*reinterpret_cast<Orientation*>(ident));
				}
				if (ParamWord(node, 0x18) != 0)
				{
					float q0b[4] = { slotF(0x16), slotF(0x17), slotF(0x18), slotF(0x19) };
					float q1b[4] = { slotF(18), slotF(19), slotF(20), slotF(21) };
					Helper_46C070(q0b, q1b, slotF(0x27) * 2.0f - 1.0f);
					slotF(18) = q1b[0];
					slotF(19) = q1b[1];
					slotF(20) = q1b[2];
					slotF(21) = q1b[3];
					float bufq[5] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };
					*(uint32_t*)(bufq + 4) = 1;
					SendScript_869E60(node18, -11, bufq);
					if (!gate(0xb))
						return;
				}
			}
			else
			{
				float q0[4] = { slotF(6), slotF(7), slotF(8), slotF(9) };
				float q1[4] = { slotF(0x1a), slotF(0x1b), slotF(0x1c), slotF(0x1d) };
				Helper_46C070(q0, q1, t * 2.0f);
				slotF(0x1a) = q1[0];
				slotF(0x1b) = q1[1];
				slotF(0x1c) = q1[2];
				slotF(0x1d) = q1[3];
				if (MotionLayer* const motion = MotionParent(node))
				{
					float ident[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
					motion->SetWorldStartOrient(*reinterpret_cast<Orientation*>(ident));
				}
				if (ParamWord(node, 0x18) != 0)
				{
					float q0b[4] = { slotF(14), slotF(15), slotF(16), slotF(17) };
					float q1b[4] = { slotF(0x16), slotF(0x17), slotF(0x18), slotF(0x19) };
					Helper_46C070(q0b, q1b, slotF(0x27) * 2.0f);
					slotF(0x16) = q1b[0];
					slotF(0x17) = q1b[1];
					slotF(0x18) = q1b[2];
					slotF(0x19) = q1b[3];
					float bufq[5] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };
					*(uint32_t*)(bufq + 4) = 1;
					SendScript_869E60(node18, -11, bufq);
					if (!gate(10))
						return;
				}
			}
		}
	PosLerpB:
		{
			const float t = slotF(0x27);
			const float px = slotF(0x24) * t + slotF(0x1e) * (1.0f - t);
			const float py = slotF(0x25) * t + slotF(0x1f) * (1.0f - t);
			const float pz = slotF(0x26) * t + slotF(0x20) * (1.0f - t);
			if (MotionLayer* const motion = MotionParent(node))
				motion->SetWorldStartPos(Vector4f(px, py, pz, 0.0f));
		}
		frameWaitTail(0xc);
	}

	//  Purpose: Handler native @0x5F58A0 (thread handler
	//  for methods 0x183/0x1B9/0x218/0x299/0x29F/0x59D/
	//  0x59E): jump table @0x5F654C, states 0..0x1C, 13
	//  stack words. Slots: 0 flag, 1 last weapon index,
	//  2 node word, 3-5 converted prop9 dir, 6-8 converted
	//  prop10 dir, 9 angle int, 10 angle float, 11 weapon
	//  index, 12 frac. State 0 adjusts 13, slot0 = 0,
	//  slot1 = -100; params[0x50] clear ->
	//  TriggerGlobalScript 0x183 on params[0x20]
	//  params[0x58] node. Gate 1, send -36 {0,0} to parent,
	//  gate 2, state 3 + sleep -1. LAB_5F59C2 (states 3/4
	//  gate 4): player -> send -14 {0} to params[0x20]
	//  node, gate 5. LAB_5F5A0C: TriggerGlobalScript 0x320
	//  {params[0x20] word} on params[0x50] node, gate 6,
	//  marker 0x13 + params[0x54] = 1; slot2 = params[0x1C]
	//  params[0x20] word set -> Helper_62E180 {word,1}
	//  (CurrentScriptNode = Common), gate 7; slot2 =
	//  params[0x24] word set -> same, gate 8. Send -14 {0}
	//  to params[0x20] node, gate 9, parent
	//  SetUpdateAbsolute(true), marker 0xF parent
	//  params[0x6C] = 0x2B; player -> poll prop 0 on Cache
	//  params[0x264] params[0x10] node, TriggerGlobalScript
	//  0x22D on it, gate 10. Marker 0x1D6 on Cache,
	//  dispatch 0x5E {list65 elem0 of Cache7D8 node, -1} on
	//  parent, gate 11, send -14 {3} to params[0x14] node,
	//  gate 12, marker 9 parent params[0x34] = 0, marker 4
	//  params[0x14] params[0x34] = 0, parent
	//  SetCrossBlendSpeed(0) / SetTargetCrossBlendFactor
	//  (1.0), marker 0x1D6 on Cache, dispatch 0x5E {elem5,
	//  -1} on parent, gate 13, SetCrossBlendSpeed(0) /
	//  SetTargetCrossBlendFactor(slot11word). LAB_5F6071:
	//  params[0x50] clear -> TriggerGlobalScript 0x183,
	//  gate 14, send -36 {0,0} to parent, gate 15, state
	//  0x10 + sleep -1. States 0x10/0x11 gate 0x11 ->
	//  LAB_5F5DAA: slot0 set && player -> send -6
	//  {0.08,0.1,node} to Cache260 params[0x14] node,
	//  gate 0x12. Slots 3-5 = converted prop9 poll on
	//  params[0x50] node, gate 0x13; slots 6-8 = converted
	//  prop10 poll, gate 0x14. Angle = acos(dot) *
	//  Common params[0x4C] clamped [45,134.9] -> slot9;
	//  slot10 = (angle-45)*0.08888889; slot11 =
	//  round951640(slot10); slot12 = frac. Slot11 < 8:
	//  slot1 == slot11 -> SetTargetCrossBlendFactor(0);
	//  else SetTargetCrossBlendFactor(slot11f)/(1.0),
	//  marker 0x1D7 on Cache, slot0 clear -> dispatch 0x5E
	//  {elem slot11 of Cache7D8, -1} on parent (gate 0x16),
	//  else dispatch {elem of Cache7DC} (gate 0x17);
	//  SetCrossBlendSpeed(0)/SetTargetCrossBlendFactor
	//  (1.0), slot1 = slot11. Slot11 >= 8 && slot1 !=
	//  slot11 -> marker 0x1D7, dispatch {elem8 of Cache7D8}
	//  on parent, gate 0x19, SetSpeed(0)/SetTarget(0),
	//  slot1 = slot11. Helper_5EFCF0, gate 0x1A -> LAB
	//  state 0x1B + frame-wait. States 0x1B/0x1C gate
	//  0x1C -> LAB_5F6071. Pop tail: stack -= 13, pop.
	static void Handler_5F58A0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 0xd; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x1c)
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
		Node* const node20 = ParamNode(node, 0x20);
		AnimLayer* animH = nullptr;
		auto dispatchListElem = [&](const uint32_t listWord, const int index) {
			//  Native: marker 0x1D6 on CacheScriptNode, then
			//  unchecked dispatch 0x5E {list65 elem, -1} on
			//  the parent node; the list word is the Cache
			//  params[0x7D8]/[0x7DC] word (port ListStorage).
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x1d6);
			uint32_t buf[2] = { ListElemByType(65, listWord, index), 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
		};
		if (state == 0)
		{
			thread->AdjustStackSize(0xd);
			thread->CurrentLocalSlot(0) = 0;
			thread->CurrentLocalSlot(1) = -100;
			if (ParamWord(node, 0x50) != 0)
			{
				goto Lab59C2;
			}
			{
				Node* const target58 = ParamNode(node20, 0x58);
				if (target58)
					target58->TriggerGlobalScript(0x183, nullptr);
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
			thread->SetCurrentStackState(3);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		if (state == 3 || state == 4)
		{
			if (!gate(4))
				return;
			goto Lab59C2;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto Lab5A0C;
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
			goto Case10Tail;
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
			goto Case13Tail;
		}
		if (state == 14)
		{
			if (!gate(14))
				return;
			goto Case14Tail;
		}
		if (state == 15)
		{
			if (!gate(15))
				return;
			goto Case15Tail;
		}
		if (state == 16 || state == 17)
		{
			if (!gate(0x11))
				return;
			goto Lab5Daa;
		}
		if (state == 0x12)
		{
			if (!gate(0x12))
				return;
			goto Lab5DaaTail;
		}
		if (state == 0x13)
		{
			if (!gate(0x13))
				return;
			goto Case19Body;
		}
		if (state == 0x14)
		{
			if (!gate(0x14))
				return;
			goto Case20Body;
		}
		if (state == 0x15)
		{
			if (!gate(0x15))
				return;
			goto Case21Body;
		}
		if (state == 0x16)
		{
			if (!gate(0x16))
				return;
			goto AnimTailBlock;
		}
		if (state == 0x17)
		{
			if (!gate(0x17))
				return;
			goto AnimTailBlock;
		}
		if (state == 0x18)
		{
			if (!gate(0x18))
				return;
			goto AnimTailBlock;
		}
		if (state == 0x19)
		{
			if (!gate(0x19))
				return;
			goto AnimTailBlock2;
		}
		if (state == 0x1a)
		{
			if (!gate(0x1a))
				return;
			goto FinalTail;
		}
		//  states 0x1B/0x1C
		if (!gate(0x1c))
			return;
		goto Lab6071;
	Case1Body:
		{
			uint32_t buf[2] = { 0, 0 };
			SendScript_869E60(parent, -36, buf);
		}
		if (!gate(2))
			return;
		thread->SetCurrentStackState(3);
		thread->SetSleepTime(-1.0f, false);
		return;
	Lab59C2:
		if (IsPlayerNode(node))
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node20, -14, buf);
			if (!gate(5))
				return;
		}
	Lab5A0C:
		{
			uint32_t argWord = ParamWord(node, 0x20);
			Node* const target50 = ParamNode(node, 0x50);
			if (target50)
				target50->TriggerGlobalScript(0x320, &argWord);
		}
		if (!gate(6))
			return;
	Case6Body:
		if (node)
			node->_86B4B0(0x13);
		SetParamWord(node, 0x54, 1);
		thread->CurrentLocalSlot(2) = (int)ParamWord(ParamNode(node, 0x1c), 0x20);
		if (thread->CurrentLocalSlot(2) != 0)
		{
			uint32_t pair[2] = { ParamWord(ParamNode(node, 0x1c), 0x20), 1 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(thread, pair);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!gate(7))
				return;
		}
	Case7Tail:
		thread->CurrentLocalSlot(2) = (int)ParamWord(ParamNode(node, 0x1c), 0x24);
		if (thread->CurrentLocalSlot(2) != 0)
		{
			uint32_t pair[2] = { ParamWord(ParamNode(node, 0x1c), 0x24), 1 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(thread, pair);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!gate(8))
				return;
		}
	Case8Tail:
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(node20, -14, buf);
		}
		if (!gate(9))
			return;
	Case9Body:
		if (MotionLayer* const motion = MotionParent(node))
			motion->SetUpdateAbsolute(true);
		if (parent)
			parent->_86B4B0(0xf);
		SetParamWord(parent, 0x6c, 0x2b);
		if (IsPlayerNode(node))
		{
			Node* const cache264_10 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
			uint32_t discard = 0;
			PollWord_869E80(cache264_10, 0, discard);
			if (cache264_10)
				cache264_10->TriggerGlobalScript(0x22d, nullptr);
			if (!gate(10))
				return;
		}
	Case10Tail:
		dispatchListElem(ParamWord(CacheScriptNode, 0x7d8), 0);
		if (!gate(0xb))
			return;
	Case11Body:
		{
			uint32_t buf[1] = { 3 };
			SendScript_869E60(node14, -14, buf);
		}
		if (!gate(0xc))
			return;
	Case12Body:
		if (parent)
			parent->_86B4B0(9);
		SetParamWord(parent, 0x34, 0);
		if (node14)
			node14->_86B4B0(4);
		SetParamWord(node14, 0x34, 0);
		{
			AnimLayer* const anim = parent ? dynamic_cast<AnimLayer*>(parent) : nullptr;
			if (anim)
			{
				anim->SetCrossBlendSpeed(0.0f);
				anim->SetTargetCrossBlendFactor(1.0f);
			}
		}
		dispatchListElem(ParamWord(CacheScriptNode, 0x7d8), 5);
		if (!gate(0xd))
			return;
	Case13Tail:
		{
			AnimLayer* const anim = parent ? dynamic_cast<AnimLayer*>(parent) : nullptr;
			if (anim)
			{
				anim->SetCrossBlendSpeed(0.0f);
				anim->SetTargetCrossBlendFactor(1.0f);
			}
		}
		goto Lab6071;
	Lab6071:
		if (ParamWord(node, 0x50) == 0)
		{
			Node* const target58 = ParamNode(node20, 0x58);
			if (target58)
				target58->TriggerGlobalScript(0x183, nullptr);
			if (!gate(14))
				return;
		}
		else
		{
			goto Lab5Daa;
		}
	Case14Tail:
		{
			uint32_t buf[2] = { 0, 0 };
			SendScript_869E60(parent, -36, buf);
		}
		if (!gate(15))
			return;
	Case15Tail:
		thread->SetCurrentStackState(0x10);
		thread->SetSleepTime(-1.0f, false);
		return;
	Lab5Daa:
		if (thread->CurrentLocalSlot(0) != 0 && IsPlayerNode(node))
		{
			float buf[3] = { 0.08f, 0.1f, 0.0f };
			uint32_t bufBits[3];
			std::memcpy(bufBits, buf, sizeof(buf));
			bufBits[2] = (uint32_t)(uintptr_t)node;
			SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -6, bufBits);
			if (!gate(0x12))
				return;
		}
	Lab5DaaTail:
		{
			uint32_t p9[3] = {};
			PollWords_869E80(ParamNode(node, 0x50), 9, p9);
			float buf[4];
			std::memcpy(buf, p9, sizeof(p9));
			buf[3] = 0.0f;
			if (node)
				node->ConvertDirectionToWorldSpaceV4((int*)buf);
			slotF(3) = buf[0];
			slotF(4) = buf[1];
			slotF(5) = buf[2];
		}
		if (!gate(0x13))
			return;
	Case19Body:
		{
			uint32_t p10[3] = {};
			PollWords_869E80(ParamNode(node, 0x50), 10, p10);
			float buf[4];
			std::memcpy(buf, p10, sizeof(p10));
			buf[3] = 0.0f;
			if (node)
				node->ConvertDirectionToWorldSpaceV4((int*)buf);
			slotF(6) = buf[0];
			slotF(7) = buf[1];
			slotF(8) = buf[2];
		}
		if (!gate(0x14))
			return;
	Case20Body:
		{
			const float dot = slotF(7) * slotF(4) + slotF(8) * slotF(5) + slotF(3) * slotF(6);
			float angle = ParamFloat(CommonScriptNode, 0x4c) * acosf(dot);
			if (angle < 45.0f)
				angle = 45.0f;
			else if (angle > 134.9f)
				angle = 134.9f;
			thread->CurrentLocalSlot(9) = (int)angle;
			const float scaled = (angle - 45.0f) * 0.08888889f;
			slotF(10) = scaled;
			thread->CurrentLocalSlot(11) = (int)std::lround((double)scaled);
			slotF(12) = scaled - (float)thread->CurrentLocalSlot(11);
		}
		if (!gate(0x15))
			return;
	Case21Body:
		if (thread->CurrentLocalSlot(11) < 8)
		{
			animH = parent ? dynamic_cast<AnimLayer*>(parent) : nullptr;
			if (thread->CurrentLocalSlot(1) == thread->CurrentLocalSlot(11))
			{
				if (animH)
					animH->SetTargetCrossBlendFactor(0.0f);
			}
			else
			{
				if (animH)
				{
					animH->SetTargetCrossBlendFactor((float)thread->CurrentLocalSlot(11));
					animH->SetTargetCrossBlendFactor(1.0f);
				}
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0x1d7);
				if (thread->CurrentLocalSlot(0) == 0)
				{
					dispatchListElem(ParamWord(CacheScriptNode, 0x7d8), thread->CurrentLocalSlot(11) + 1);
					if (!gate(0x16))
						return;
				}
				else
				{
					dispatchListElem(ParamWord(CacheScriptNode, 0x7dc), thread->CurrentLocalSlot(11) + 1);
					if (!gate(0x17))
						return;
				}
			AnimTailBlock:
				if (animH)
				{
					animH->SetCrossBlendSpeed(0.0f);
					animH->SetTargetCrossBlendFactor(1.0f);
				}
				thread->CurrentLocalSlot(1) = thread->CurrentLocalSlot(11);
			}
		}
		else if (thread->CurrentLocalSlot(1) != thread->CurrentLocalSlot(11))
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x1d7);
			dispatchListElem(ParamWord(CacheScriptNode, 0x7d8), 8);
			if (!gate(0x19))
				return;
		AnimTailBlock2:
			{
				AnimLayer* const anim = parent ? dynamic_cast<AnimLayer*>(parent) : nullptr;
				if (anim)
				{
					anim->SetCrossBlendSpeed(0.0f);
					anim->SetTargetCrossBlendFactor(0.0f);
				}
			}
			thread->CurrentLocalSlot(1) = thread->CurrentLocalSlot(11);
		}
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5EFCF0(thread, 0);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(0x1a))
			return;
	FinalTail:
		thread->SetCurrentStackState(0x1b);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_special_Move_ctrl", "Node", false, true);

		inst->AddMember(0x151e, (char*)"5", 0);
		inst->AddMember(0x151f, (char*)"-1", 0);
		inst->AddMember(0x1520, (char*)"false", 0);
		inst->AddMember(0x1532, nullptr, 0);
		inst->AddMember(0x1557, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0x1558, (char*)"0", 0);
		inst->AddMember(0x1559, (char*)"false", 0);
		inst->AddMember(0x155a, (char*)"false", 0);
		inst->AddMember(0x155b, (char*)"false", 0);
		inst->AddMember(0x155c, nullptr, 0);
		inst->AddMember(0x155d, nullptr, 0);
		inst->AddMember(0x155e, nullptr, 0);
		inst->AddMember(0x155f, nullptr, 0);
		inst->AddMember(0x1560, nullptr, 0);
		inst->AddMember(0x1561, (char*)"false", 0);
		inst->AddMember(0x1562, nullptr, 0);
		inst->AddMember(0x1106, nullptr, 0);
		inst->AddMember(0x1563, (char*)"false", 0);
		inst->AddMember(0x140f, nullptr, 0);

		//  Native ctor 0x5fbb40: field_60 0x5ef480, 32 methods, 61 locals (claim verified).
		inst->SetField60(&Handler_5EF480);
		inst->AddMethod(0x11e, &Handler_5EF480, &State_5EF5B0);
		inst->AddMethod(0x13a, &Handler_5EF480, &State_5F04C0);
		inst->AddMethod(0x13c, &Handler_5EF480, &State_5EF4F0);
		inst->AddMethod(0x183, &Handler_5F58A0, &State_5F6630);
		inst->AddMethod(0x1b9, &Handler_5F58A0, &State_5F6700);
		inst->AddMethod(0x1d7, &Handler_5EF480, &State_5F68F0);
		inst->AddMethod(0x218, &Handler_5F58A0, &State_5F66E0);
		inst->AddMethod(0x299, &Handler_5F58A0, &State_5F6680);
		inst->AddMethod(0x29f, &Handler_5F58A0, &State_5F66B0);
		inst->AddMethod(0x313, &Handler_5EF680, &State_5EFA40);
		inst->AddMethod(0x313, &Handler_5F0680, &State_5FA340);
		inst->AddMethod(0x313, &Handler_5F0C40, &State_5F7610);
		inst->AddMethod(0x413, &Handler_5F4300, &State_5F55A0);
		inst->AddMethod(0x4cd, &Handler_5EF480, &State_5EF580);
		inst->AddMethod(0x59c, &Handler_5EF480, &State_5EF620);
		inst->AddMethod(0x59d, &Handler_5EF480, &State_5FBB40);
		inst->AddMethod(0x59d, &Handler_5FB2E0, &State_5FB790);
		inst->AddMethod(0x59d, &Handler_5F8880, &State_5FB860);
		inst->AddMethod(0x59d, &Handler_5F58A0, &State_5FBA30);
		inst->AddMethod(0x59e, &Handler_5FB2E0, &State_5FB720);
		inst->AddMethod(0x59e, &Handler_5F8880, &State_5F8E80);
		inst->AddMethod(0x59e, &Handler_5F58A0, &State_5F65C0);
		inst->AddMethod(0x5ae, &Handler_5F4300, &State_5F4A40);
		inst->AddMethod(0x5af, &Handler_5F4300, &State_5F4940);
		inst->AddMethod(0x5b6, &Handler_5F8880, &State_5EFB80);
		inst->AddMethod(0x5ba, &Handler_5F4300, &State_5F5260);
		inst->AddMethod(0x5bd, &Handler_5F7660, &State_5F40E0);
		inst->AddMethod(0x5bd, &Handler_5F4300, &State_5F55C0);
		inst->AddMethod(0x5be, &Handler_5F7660, &State_5F4240);
		inst->AddMethod(0x5be, &Handler_5F4300, &State_5F57A0);
		inst->AddMethod(0x5bf, &Handler_5F7660, &State_5F4280);
		inst->AddMethod(0x5bf, &Handler_5F4300, &State_5F57E0);
		inst->AddLocal(&Handler_5EF480, nullptr);  // type 0
		inst->AddLocal(&Handler_5FA3E0, nullptr);  // type None
		inst->AddLocal(&Handler_5FA3E0, nullptr);  // type None
		inst->AddLocal(&Handler_5FA3E0, nullptr);  // type None
		inst->AddLocal(&Handler_5FA3E0, nullptr);  // type None
		inst->AddLocal(&Handler_5FA3E0, nullptr);  // type None
		inst->AddLocal(&Handler_5FA3E0, nullptr);  // type None
		inst->AddLocal(&Handler_5FA3E0, nullptr);  // type None
		inst->AddLocal(&Handler_5F8FB0, nullptr);  // type None
		inst->AddLocal(&Handler_5F8FB0, nullptr);  // type None
		inst->AddLocal(&Handler_5F8FB0, nullptr);  // type None
		inst->AddLocal(&Handler_5F8FB0, nullptr);  // type None
		inst->AddLocal(&Handler_5F8FB0, nullptr);  // type None
		inst->AddLocal(&Handler_5F8FB0, nullptr);  // type None
		inst->AddLocal(&Handler_5F8FB0, nullptr);  // type None
		inst->AddLocal(&Handler_5F8FB0, nullptr);  // type None
		inst->AddLocal(&Handler_5EF680, nullptr);  // type 0
		inst->AddLocal(&Handler_5F6940, nullptr);  // type None
		inst->AddLocal(&Handler_5F6940, nullptr);  // type None
		inst->AddLocal(&Handler_5F6940, nullptr);  // type None
		inst->AddLocal(&Handler_5F0680, nullptr);  // type None
		inst->AddLocal(&Handler_5F0680, nullptr);  // type None
		inst->AddLocal(&Handler_5F0680, nullptr);  // type None
		inst->AddLocal(&Handler_5F0680, nullptr);  // type None
		inst->AddLocal(&Handler_5F0C40, nullptr);  // type None
		inst->AddLocal(&Handler_5F0C40, nullptr);  // type None
		inst->AddLocal(&Handler_5F0C40, nullptr);  // type None
		inst->AddLocal(&Handler_5F0C40, nullptr);  // type None
		inst->AddLocal(&Handler_5F0C40, nullptr);  // type None
		inst->AddLocal(&Handler_5F0C40, nullptr);  // type None
		inst->AddLocal(&Handler_5F0C40, nullptr);  // type None
		inst->AddLocal(&Handler_5F0C40, nullptr);  // type None
		inst->AddLocal(&Handler_5F0C40, nullptr);  // type None
		inst->AddLocal(&Handler_5F0C40, nullptr);  // type None
		inst->AddLocal(&Handler_5F0C40, nullptr);  // type None
		inst->AddLocal(&Handler_5F0C40, nullptr);  // type None
		inst->AddLocal(&Handler_5F0C40, nullptr);  // type None
		inst->AddLocal(&Handler_5F0C40, nullptr);  // type None
		inst->AddLocal(&Handler_5F0C40, nullptr);  // type None
		inst->AddLocal(&Handler_5F0C40, nullptr);  // type None
		inst->AddLocal(&Handler_5FB2E0, nullptr);  // type 0
		inst->AddLocal(&Handler_5F7660, nullptr);  // type None
		inst->AddLocal(&Handler_5F7660, nullptr);  // type None
		inst->AddLocal(&Handler_5F7660, nullptr);  // type None
		inst->AddLocal(&Handler_5F7660, nullptr);  // type None
		inst->AddLocal(&Handler_5F7660, nullptr);  // type None
		inst->AddLocal(&Handler_5F7660, nullptr);  // type None
		inst->AddLocal(&Handler_5F7660, nullptr);  // type None
		inst->AddLocal(&Handler_5F4300, nullptr);  // type None
		inst->AddLocal(&Handler_5F4300, nullptr);  // type None
		inst->AddLocal(&Handler_5F4300, nullptr);  // type None
		inst->AddLocal(&Handler_5F8880, nullptr);  // type 0
		inst->AddLocal(&Handler_5F58A0, nullptr);  // type None
		inst->AddLocal(&Handler_5F58A0, nullptr);  // type None
		inst->AddLocal(&Handler_5F58A0, nullptr);  // type None
		inst->AddLocal(&Handler_5F58A0, nullptr);  // type None
		inst->AddLocal(&Handler_5F58A0, nullptr);  // type None
		inst->AddLocal(&Handler_5F58A0, nullptr);  // type None
		inst->AddLocal(&Handler_5F58A0, nullptr);  // type None
		inst->AddLocal(&Handler_5F58A0, nullptr);  // type None
		inst->AddLocal(&Handler_5F58A0, nullptr);  // type None

		inst->CalculateSize();

		return inst;
	};
};

character_special_Move_ctrl::Create();
