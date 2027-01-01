//  Ported from TOD-GOG.exe (see per-function purpose notes).
class character_action_ctrl : public Scriptbaked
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


	//  Purpose: native @0x501050 suspend-mark (GOG body at the
	//  former SecuROM thunk site; verified against TOD-GOG.exe):
	//  ecx = script thread; calls IsThreadExists @0x48CC50; sets
	//  bit 27 (0x8000000, MarkedForSuspend) in the thread flag
	//  word at +0x34 when the thread exists, else bit 26
	//  (0x4000000, Suspended). Precedent: HUD_combo_root.h.
	static void VmCall_501050(ScriptThread* thread)
	{
		if (!thread)
			return;
		uint32_t* const flagWord = reinterpret_cast<uint32_t*>(reinterpret_cast<char*>(thread) + 0x34);
		*flagWord |= ScriptThread::IsThreadExists(thread) ? 0x8000000u : 0x4000000u;
	}

	//  Purpose: handler native @0x5016A0 (jump table
	//  @0x501760, states 0..3): state 0 marker 1 on
	//  the callstack node, params[0x10] = 5,
	//  TriggerScript(0x47, 0x65, {params[0x64], Cache
	//  params[0x1FC]}) (@0x86A2B0) then gate 1;
	//  state 1 gate 1 (-1 pop @0x48E470, 1 stays,
	//  else sleep tail state 2, -1.0f); states 2/3
	//  gate 3 then pop; state > 3 pops.
	static void Handler_5016A0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		if (state < 0 || state > 3)
		{
			thread->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0x10, 5);
			uint32_t buf[2] = { ParamWord(node, 0x64), ParamWord(CacheScriptNode, 0x1fc) };
			if (node)
				node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
		}
		if (state == 0 || state == 1)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			thread->SetCurrentStackState(2);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		//  states 2/3
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == 1)
				return;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: handler native @0x501770 (jump table
	//  @0x501830, states 0..3): state 0 marker 1 on
	//  the callstack node, params[0x10] = 5,
	//  TriggerScript(0x47, 0x65, {params[0x68], Cache
	//  params[0x1FC]}) (@0x86A2B0) then gate 1;
	//  state 1 gate 1 (-1 pop @0x48E470, 1 stays,
	//  else sleep tail state 2, -1.0f); states 2/3
	//  gate 3 then pop; state > 3 pops.
	static void Handler_501770(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		if (state < 0 || state > 3)
		{
			thread->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0x10, 5);
			uint32_t buf[2] = { ParamWord(node, 0x68), ParamWord(CacheScriptNode, 0x1fc) };
			if (node)
				node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
		}
		if (state == 0 || state == 1)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			thread->SetCurrentStackState(2);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		//  states 2/3
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == 1)
				return;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: native @0x502170 target-change notify
	//  helper (cdecl (thread, pair), thread unused
	//  natively): pair = {flag, value}. Forwards
	//  {value} via TriggerGlobalScript 0x498
	//  (flag != 0) / 0x499 (flag == 0) (@0x86A340)
	//  on the Cache params[0x264] params[0x10] node,
	//  except the forwarded word is zeroed when
	//  Cache params[0xA8] == 2, value != 0,
	//  HasPropertyId (Cache params[0x1CC])
	//  (@0x86A130) hits on the value node, its poll
	//  prop 0 (@0x869E80) == 1, and poll prop 0xA0C
	//  (@0x86A6A0) on the value node's parent
	//  (node+0x40) == 2. Called from Helper_5047D0
	//  with {0/1, pollWord} pairs.
	static void Helper_502170(ScriptThread* thread, uint32_t* pair)
	{
		(void)thread;
		if (!pair)
			return;
		bool zeroResult = false;
		if (ParamWord(CacheScriptNode, 0xa8) == 2 && pair[1] != 0)
		{
			Node* const target = (Node*)(uintptr_t)pair[1];
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0x1cc) };
			if (target)
				target->HasPropertyId(ga);
			if (ga[0] != 0)
			{
				uint32_t poll0 = 0;
				PollWord_869E80(target, 0, poll0);
				if (poll0 == 1)
				{
					uint32_t pollA0C = 0;
					PollWord_86A6A0(ParentNode(target), 0xa0c, pollA0C);
					if (pollA0C == 2)
						zeroResult = true;
				}
			}
		}
		uint32_t outWord = zeroResult ? 0 : pair[1];
		Node* const recv = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
		if (recv)
			recv->TriggerGlobalScript(pair[0] == 0 ? 0x499 : 0x498, &outWord);
	}

	//  Purpose: action-local helper @0x502240
	//  (called from State_507A50): when the
	//  params[0x14] params[0x5C] chain node is
	//  present, send -8 {3} to it (saved bail);
	//  then pick a value from the params[0x88]
	//  node -- params[0x2C] set -> 4; else
	//  params[0x20] zero -> bail with no second
	//  send; that node's params[0x24] == 1, or
	//  poll prop 4 on the params[0x14]
	//  params[0x58] node nonzero, or the
	//  params[0x48] node's params[0x6C] == 0x11
	//  -> 2, else 1 -- and send -12 {value} to
	//  the chain node.
	static void Helper_502240(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		if (ParamWord(node14, 0x5c) == 0)
			return;
		{
			uint32_t buf[1] = { 3 };
			SendScript_869E60(ParamNode(node14, 0x5c), -8, buf);
		}
		if (thread->HasSavedCallStack())
			return;
		Node* const node88 = ParamNode(node, 0x88);
		uint32_t value;
		if (ParamWord(node88, 0x2c) != 0)
		{
			value = 4;
		}
		else
		{
			const uint32_t word20 = ParamWord(node88, 0x20);
			if (word20 == 0)
				return;
			if (ParamWord((Node*)(uintptr_t)word20, 0x24) == 1)
			{
				value = 2;
			}
			else
			{
				uint32_t pollOut = word20;
				PollWord_869E80(ParamNode(node14, 0x58), 4, pollOut);
				if (pollOut != 0)
				{
					value = 2;
				}
				else
				{
					value = (ParamWord((Node*)(uintptr_t)ParamWord(node14, 0x48), 0x6c) == 0x11) ? 2 : 1;
				}
			}
		}
		{
			uint32_t buf[1] = { value };
			SendScript_869E60(ParamNode(node14, 0x5c), -12, buf);
		}
	}

	//  Purpose: native @0x502340 aim-point helper
	//  (cdecl (thread, out3)): under
	//  CurrentScriptNode = node, marker 6, zeroes
	//  params[0x24..0x2C]; A = GetWorldPos
	//  (@0x88CA80) on the params[0x14] params[0x50]
	//  node and facing D = normalized
	//  ConvertDirectionToWorldSpace (@0x88C9C0) of
	//  {0,0,1} on it (normalize skipped at zero
	//  length). TriggerGlobalScript 0x2CD (null)
	//  (@0x86A340) on the params[0x1C] node, then
	//  target T = GetWorldPos on it when
	//  HasPropertyId (Cache params[0xD0])
	//  (@0x86A130) misses, else poll prop 4 vec3
	//  (@0x869E80) on it. Writes out3 =
	//  normalize(A + D * (dot(D, normalize(T-A)) *
	//  |T-A|) - T) * 2 + T (normalizes skipped at
	//  zero length), marker 0x13, params[0x78] =
	//  0.0f; saved stack bails before the
	//  conversion, around the trigger, and after
	//  the miss-path GetWorldPos, leaving out3
	//  untouched. Called from Helper_5042A0.
	static void Helper_502340(ScriptThread* thread, float* out3)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(6);
		SetParamFloat(node, 0x24, 0.0f);
		SetParamFloat(node, 0x28, 0.0f);
		SetParamFloat(node, 0x2c, 0.0f);
		Node* const recv50 = ParamNode(ParamNode(node, 0x14), 0x50);
		Vector4f wp;
		if (recv50)
			recv50->GetWorldPos(wp);
		const float ax = wp.x, ay = wp.y, az = wp.z;
		if (thread->HasSavedCallStack())
			return;
		int conv[6] = { 0, 0, 0, 0, 0, 0x3f800000 };
		if (recv50)
			recv50->ConvertDirectionToWorldSpace(conv);
		float dx = *(float*)&conv[0];
		float dy = *(float*)&conv[1];
		float dz = *(float*)&conv[2];
		{
			const float len2 = dx * dx + dy * dy + dz * dz;
			if (len2 != 0.0f)
			{
				const float inv = 1.0f / sqrtf(len2);
				dx *= inv;
				dy *= inv;
				dz *= inv;
			}
		}
		if (thread->HasSavedCallStack())
			return;
		Node* const node1c = ParamNode(node, 0x1c);
		if (node1c)
			node1c->TriggerGlobalScript(0x2cd, nullptr);
		if (thread->HasSavedCallStack())
			return;
		float tx, ty, tz;
		int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xd0) };
		if (node1c)
			node1c->HasPropertyId(ga);
		if (ga[0] == 0)
		{
			Vector4f wp2;
			if (node1c)
				node1c->GetWorldPos(wp2);
			tx = wp2.x;
			ty = wp2.y;
			tz = wp2.z;
			if (thread->HasSavedCallStack())
				return;
		}
		else
		{
			float pollT[3] = { 0.0f, 0.0f, 0.0f };
			PollWords_869E80(node1c, 4, (uint32_t*)pollT);
			tx = pollT[0];
			ty = pollT[1];
			tz = pollT[2];
		}
		float vnx = tx - ax, vny = ty - ay, vnz = tz - az;
		const float vlen2 = vnx * vnx + vny * vny + vnz * vnz;
		if (vlen2 != 0.0f)
		{
			const float inv = 1.0f / sqrtf(vlen2);
			vnx *= inv;
			vny *= inv;
			vnz *= inv;
		}
		const float dist = sqrtf(vlen2);
		const float proj = (dx * vnx + dy * vny + dz * vnz) * dist;
		float wnx = ax + dx * proj - tx;
		float wny = ay + dy * proj - ty;
		float wnz = az + dz * proj - tz;
		{
			const float len2 = wnx * wnx + wny * wny + wnz * wnz;
			if (len2 != 0.0f)
			{
				const float inv = 1.0f / sqrtf(len2);
				wnx *= inv;
				wny *= inv;
				wnz *= inv;
			}
		}
		const float fx = wnx * 2.0f + tx;
		const float fy = wny * 2.0f + ty;
		const float fz = wnz * 2.0f + tz;
		if (node)
			node->_86B4B0(0x13);
		SetParamFloat(node, 0x78, 0.0f);
		out3[0] = fx;
		out3[1] = fy;
		out3[2] = fz;
	}

	//  Purpose: native @0x5031B0 steering-point helper
	//  (cdecl (thread, buf4), buf4[3] = dt in): saves
	//  params[0x24..0x2C], TriggerGlobalScript 0x2CD
	//  (null) (@0x86A340) on the params[0x1C] node,
	//  then target T = GetWorldPos (@0x88CA80) on it
	//  when HasPropertyId (Cache params[0xD0])
	//  (@0x86A130) misses, else poll prop 4 vec3
	//  (@0x869E80) on it. Random offsets
	//  (Rand_number @0x484FA0 on tBuiltin interleaved
	//  with params[0x88] params[0x20] params[0x78]
	//  reads): {(r0-0.5)*0.5*c0, (r1-0.4)*2*c1,
	//  (r2-0.5)*0.5*c2}. Velocity params[0x24..0x2C]
	//  *= 1-dt*0.7 (marker 6 both sides), +=
	//  off*15*dt + normalize-or-raw(T -
	//  params[0x4C..0x54])*15*dt; point =
	//  params[0x4C..0x54] + vel*dt, pulled back by
	//  savedVel*0.2*dt when it ends farther from T
	//  than the start point, Y clamped to T.y+-1
	//  when |T.y-Y| > 1. Marker 3, params[0x18] = 0
	//  only when |T.x-X| >= 1 and |T.z-Z| >= 1 (else
	//  1). Writes buf4[0..2] only (buf4[3]
	//  preserved); saved stack bails after the
	//  trigger and after the miss-path GetWorldPos.
	//  Called from Helper_5042A0 with buf4[3] = 0.2f.
	static void Helper_5031B0(ScriptThread* thread, float* buf4)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const float savedX = ParamFloat(node, 0x24);
		const float savedY = ParamFloat(node, 0x28);
		const float savedZ = ParamFloat(node, 0x2c);
		Node* const node1c = ParamNode(node, 0x1c);
		if (node1c)
			node1c->TriggerGlobalScript(0x2cd, nullptr);
		if (thread->HasSavedCallStack())
			return;
		float tx, ty, tz;
		int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xd0) };
		if (node1c)
			node1c->HasPropertyId(ga);
		if (ga[0] == 0)
		{
			Vector4f wp;
			if (node1c)
				node1c->GetWorldPos(wp);
			tx = wp.x;
			ty = wp.y;
			tz = wp.z;
			if (thread->HasSavedCallStack())
				return;
		}
		else
		{
			float pollT[3] = { 0.0f, 0.0f, 0.0f };
			PollWords_869E80(node1c, 4, (uint32_t*)pollT);
			tx = pollT[0];
			ty = pollT[1];
			tz = pollT[2];
		}
		float rand0 = 0.0f, rand1 = 0.0f, rand2 = 0.0f;
		if (tBuiltin)
			tBuiltin->Rand_number(&rand0);
		const float chain0 = ParamFloat(ParamNode(ParamNode(node, 0x88), 0x20), 0x78);
		if (tBuiltin)
			tBuiltin->Rand_number(&rand1);
		const float chain1 = ParamFloat(ParamNode(ParamNode(node, 0x88), 0x20), 0x78);
		if (tBuiltin)
			tBuiltin->Rand_number(&rand2);
		const float chain2 = ParamFloat(ParamNode(ParamNode(node, 0x88), 0x20), 0x78);
		const float offX = (rand0 - 0.5f) * 0.5f * chain0;
		const float offY = (rand1 - 0.4f) * 2.0f * chain1;
		const float offZ = (rand2 - 0.5f) * 0.5f * chain2;
		const float curX = ParamFloat(node, 0x4c);
		const float curY = ParamFloat(node, 0x50);
		const float curZ = ParamFloat(node, 0x54);
		float dirX = tx - curX, dirY = ty - curY, dirZ = tz - curZ;
		const float dlen2 = dirX * dirX + dirY * dirY + dirZ * dirZ;
		if (dlen2 != 0.0f)
		{
			const float inv = 1.0f / sqrtf(dlen2);
			dirX *= inv;
			dirY *= inv;
			dirZ *= inv;
		}
		const float dt = buf4[3];
		const float pushX = dirX * 15.0f * dt;
		const float pushY = dirY * 15.0f * dt;
		const float pushZ = dirZ * 15.0f * dt;
		if (node)
			node->_86B4B0(6);
		const float decay = 1.0f - dt * 0.7f;
		float velX = ParamFloat(node, 0x24) * decay;
		float velY = ParamFloat(node, 0x28) * decay;
		float velZ = ParamFloat(node, 0x2c) * decay;
		SetParamFloat(node, 0x24, velX);
		SetParamFloat(node, 0x28, velY);
		SetParamFloat(node, 0x2c, velZ);
		if (node)
			node->_86B4B0(6);
		velX += offX * 15.0f * dt + pushX;
		velY += offY * 15.0f * dt + pushY;
		velZ += offZ * 15.0f * dt + pushZ;
		SetParamFloat(node, 0x24, velX);
		SetParamFloat(node, 0x28, velY);
		SetParamFloat(node, 0x2c, velZ);
		float newX = curX + velX * dt;
		float newY = curY + velY * dt;
		float newZ = curZ + velZ * dt;
		const float ndx = tx - newX, ndy = ty - newY, ndz = tz - newZ;
		if (dlen2 < ndx * ndx + ndy * ndy + ndz * ndz)
		{
			newX -= savedX * 0.2f * dt;
			newY -= savedY * 0.2f * dt;
			newZ -= savedZ * 0.2f * dt;
		}
		if (1.0f < fabsf(ty - newY))
			newY = (ty <= newY) ? ty + 1.0f : ty - 1.0f;
		const bool zeroFlag = 1.0f <= fabsf(tx - newX) && 1.0f <= fabsf(tz - newZ);
		if (node)
			node->_86B4B0(3);
		SetParamWord(node, 0x18, zeroFlag ? 0 : 1);
		buf4[0] = newX;
		buf4[1] = newY;
		buf4[2] = newZ;
	}

	//  Purpose: native @0x5042A0 look-at/target-point helper:
	//  maintains the vec3 in this node's params[0x4C..0x54]
	//  and publishes it to params[0x40..0x48] (*buf == 0) or
	//  params[0x34..0x3C] (*buf != 0), then pushes it into
	//  the params[0x88] target node's params[0x44..0x4C]
	//  (marker 0xD on that target). Called from the action
	//  handlers with buf = {1}, from State_5060B0 with {1},
	//  and from Helper_5047D0 with mode 0/1 words. Latches
	//  params[0x1C] = params[0x14] / params[0x30] = 1
	//  (markers 4/7, marker 5 + params[0x20] = 1 when the
	//  params[0x14] node's params[0x14] != 7), or refreshes
	//  via Helper_502340 when params[0x20] is set. Phase is
	//  params[0x30]: 0 = GetWorldPos on the params[0x1C]
	//  node; 1 = ConvertToWorldSpace of {0.1f, 1.0f, 10.0f}
	//  on the Cache params[0x260] node when that word == 7,
	//  else on the params[0x1C] node; 2 = poll 0x13 on the
	//  params[0x1C] node, poll 0xA2A on its result, then
	//  GetWorldPos on that result; 3 = marker 3,
	//  params[0x18] = 1, then (params[0x14] word == 7, or
	//  the params[0x88] node's params[0x20] word's
	//  params[0x20] not in {4, 5}) TriggerGlobalScript
	//  0x2CD on the params[0x1C] node and HasPropertyId
	//  (Cache params[0xD0]) on it -> poll 4 vec3 when set
	//  (skips the saved-stack check), else GetWorldPos on
	//  it; otherwise Helper_5031B0 with buf[3] = 0.2f.
	//  Marker 10 precedes every params[0x4C] store; saved
	//  stack bails after the phase switch and after the
	//  TriggerGlobalScript calls.
	static void Helper_5042A0(ScriptThread* thread, uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t targetWord = 0;
		float pub0 = 0.0f, pub1 = 0.0f, pub2 = 0.0f;
		auto storeCur = [&](const float x, const float y, const float z) {
			if (node)
				node->_86B4B0(10);
			SetParamFloat(node, 0x4c, x);
			SetParamFloat(node, 0x50, y);
			SetParamFloat(node, 0x54, z);
		};
		if (ParamWord(node, 0x1c) == 0)
		{
			if (node)
				node->_86B4B0(4);
			SetParamWord(node, 0x1c, ParamWord(node, 0x14));
			if (node)
				node->_86B4B0(7);
			SetParamWord(node, 0x30, 1);
			if (ParamWord(ParamNode(node, 0x14), 0x14) != 7)
			{
				if (node)
					node->_86B4B0(5);
				SetParamWord(node, 0x20, 1);
			}
		}
		else if (ParamWord(ParamNode(node, 0x14), 0x14) != 7)
		{
			if (ParamWord(node, 0x1c) == ParamWord(node, 0x14))
			{
				if (node)
					node->_86B4B0(5);
				SetParamWord(node, 0x20, 1);
			}
			else if (ParamWord(node, 0x20) != 0)
			{
				float initVec[3] = { 0.0f, 0.0f, 0.0f };
				ScriptThread::CurrentScriptNode = node;
				Helper_502340(thread, initVec);
				storeCur(initVec[0], initVec[1], initVec[2]);
				if (thread->HasSavedCallStack())
					return;
				if (node)
					node->_86B4B0(5);
				SetParamWord(node, 0x20, 0);
			}
		}
		const uint32_t phase = ParamWord(node, 0x30);
		if (phase == 0)
		{
			Vector4f wp;
			Node* const node1c = ParamNode(node, 0x1c);
			if (node1c)
				node1c->GetWorldPos(wp);
			storeCur(wp.x, wp.y, wp.z);
		}
		else if (phase == 1)
		{
			Vector4f inVec(0.1f, 1.0f, 10.0f, 0.0f);
			Vector4f outVec;
			Node* const recv = (ParamWord(ParamNode(node, 0x14), 0x14) == 7)
				? ParamNode(CacheScriptNode, 0x260)
				: ParamNode(node, 0x1c);
			if (recv)
				recv->ConvertToWorldSpace(outVec, inVec);
			storeCur(outVec.x, outVec.y, outVec.z);
		}
		else if (phase == 2)
		{
			uint32_t poll13 = 0;
			uint32_t pollA2A = 0;
			PollWord_869E80(ParamNode(node, 0x1c), 0x13, poll13);
			PollWord_86A6A0((Node*)(uintptr_t)poll13, 0xa2a, pollA2A);
			Vector4f wp;
			Node* const wpNode = (Node*)(uintptr_t)pollA2A;
			if (wpNode)
				wpNode->GetWorldPos(wp);
			storeCur(wp.x, wp.y, wp.z);
		}
		else if (phase == 3)
		{
			if (node)
				node->_86B4B0(3);
			SetParamWord(node, 0x18, 1);
			bool use5031B0 = false;
			if (ParamWord(ParamNode(node, 0x14), 0x14) != 7)
			{
				const uint32_t w20 = ParamWord(ParamNode(node, 0x88), 0x20);
				Node* const wNode = (Node*)(uintptr_t)w20;
				use5031B0 = (w20 != 0 && (ParamWord(wNode, 0x20) == 4 || ParamWord(wNode, 0x20) == 5));
			}
			if (use5031B0)
			{
				float buf5031[4] = { 0.0f, 0.0f, 0.0f, 0.2f };
				ScriptThread::CurrentScriptNode = node;
				Helper_5031B0(thread, buf5031);
				storeCur(buf5031[0], buf5031[1], buf5031[2]);
			}
			else
			{
				Node* const node1c = ParamNode(node, 0x1c);
				if (node1c)
					node1c->TriggerGlobalScript(0x2cd, nullptr);
				if (thread->HasSavedCallStack())
					return;
				int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xd0) };
				Node* const node1c2 = ParamNode(node, 0x1c);
				if (node1c2)
					node1c2->HasPropertyId(ga);
				if (ga[0] != 0)
				{
					uint32_t vecW[3] = { 0, 0, 0 };
					PollWords_869E80(ParamNode(node, 0x1c), 4, vecW);
					if (node)
						node->_86B4B0(10);
					SetParamWord(node, 0x4c, vecW[0]);
					SetParamWord(node, 0x50, vecW[1]);
					SetParamWord(node, 0x54, vecW[2]);
					goto Publish5042A0;
				}
				{
					Vector4f wp;
					Node* const node1c3 = ParamNode(node, 0x1c);
					if (node1c3)
						node1c3->GetWorldPos(wp);
					storeCur(wp.x, wp.y, wp.z);
				}
			}
		}
		else
		{
			goto Publish5042A0;
		}
		if (thread->HasSavedCallStack())
			return;
	Publish5042A0:
		if (buf[0] == 0)
		{
			if (node)
				node->_86B4B0(9);
			SetParamFloat(node, 0x40, ParamFloat(node, 0x4c));
			SetParamFloat(node, 0x44, ParamFloat(node, 0x50));
			SetParamFloat(node, 0x48, ParamFloat(node, 0x54));
			Node* const node88 = ParamNode(node, 0x88);
			if (ParamWord(node88, 0x2c) == 0)
				return;
			if (ParamWord(node88, 0x24) == 0)
				return;
			targetWord = ParamWord(node88, 0x24);
			pub0 = ParamFloat(node, 0x40);
			pub1 = ParamFloat(node, 0x44);
			pub2 = ParamFloat(node, 0x48);
		}
		else
		{
			if (node)
				node->_86B4B0(8);
			SetParamFloat(node, 0x34, ParamFloat(node, 0x4c));
			SetParamFloat(node, 0x38, ParamFloat(node, 0x50));
			SetParamFloat(node, 0x3c, ParamFloat(node, 0x54));
			Node* const node88 = ParamNode(node, 0x88);
			if (ParamWord(node88, 0x28) == 0)
				return;
			if (ParamWord(node88, 0x20) == 0)
				return;
			targetWord = ParamWord(node88, 0x20);
			pub0 = ParamFloat(node, 0x34);
			pub1 = ParamFloat(node, 0x38);
			pub2 = ParamFloat(node, 0x3c);
		}
		{
			Node* const targetNode = (Node*)(uintptr_t)targetWord;
			if (targetNode)
				targetNode->_86B4B0(0xd);
			SetParamFloat(targetNode, 0x44, pub0);
			SetParamFloat(targetNode, 0x48, pub1);
			SetParamFloat(targetNode, 0x4c, pub2);
		}
	}

	//  Purpose: native @0x5047D0 per-tick target resolver
	//  for this action node: called by the action handlers
	//  as Helper_5047D0(thread, 0) (the int word is unused
	//  in the native body) under CurrentScriptNode = node.
	//  When the params[0x14] node's params[0x14] != 7 it
	//  only publishes Helper_5042A0 mode 0 when the
	//  params[0x88] node's params[0x2C] is set. When == 7
	//  and that node's params[0x48] node's params[0x6C]
	//  == 0x2B, it polls props 0xF/0x10 on the Cache
	//  params[0x264] node's params[0x10] node and notifies
	//  via Helper_502170 pairs {1, 0} / {0, 0}. Otherwise
	//  it resolves a candidate word from the params[0x14]
	//  node's params[0x64] node (params[0x18]/params[0x14]
	//  when the params[0x88] node's params[0x54] == 0, else
	//  params[0x8]) and an alt word (params[0x14], or the
	//  candidate when that is 0; stays 0 in the params[0x54]
	//  != 0 case), compares poll-6/poll-4 chains on them
	//  against Cache-prop 0xF/0x10 results with
	//  Helper_502170 notifications, then stamps
	//  params[0x1C] (marker 4) from poll-6/poll-4 chains
	//  and publishes Helper_5042A0 mode 0 then mode 1.
	//  Whenever the params[0x88] node's params[0x2C] == 0
	//  (and the 0x2B case does not apply) it instead runs
	//  the two Helper_502170 notifications {flag, poll4}
	//  and {0, 0} on the params[0x64] poll chain.
	static void Helper_5047D0(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* node14 = nullptr;
		Node* node88 = nullptr;
		Node* node64 = nullptr;
		Node* cache264_10 = nullptr;
		uint32_t a[5] = { 0, 0, 0, 0, 0 };
		uint32_t temp = 0;
		uint32_t candWord = 0;
		auto call502170A1 = [&]() {
			ScriptThread::CurrentScriptNode = node;
			Helper_502170(thread, &a[1]);
			return thread->HasSavedCallStack();
		};
		a[4] = 0;
		node14 = ParamNode(node, 0x14);
		if (ParamWord(node14, 0x14) != 7)
		{
			if (ParamWord(ParamNode(node, 0x88), 0x2c) == 0)
				return;
			a[1] = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_5042A0(thread, &a[1]);
			return;
		}
		a[0] = ParamWord(node14, 0x48);
		if (ParamWord(ParamNode(node14, 0x48), 0x6c) == 0x2b)
		{
			cache264_10 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
			PollWord_869E80(cache264_10, 0xf, a[0]);
			if (a[0] != 0)
			{
				a[3] = 1;
				a[4] = 0;
				ScriptThread::CurrentScriptNode = node;
				Helper_502170(thread, &a[3]);
				if (thread->HasSavedCallStack())
					return;
			}
			PollWord_869E80(cache264_10, 0x10, a[0]);
			if (a[0] == 0)
				return;
			a[3] = 0;
			a[4] = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_502170(thread, &a[3]);
			return;
		}
		node88 = ParamNode(node, 0x88);
		if (ParamWord(node88, 0x2c) == 0)
		{
			node64 = ParamNode(node14, 0x64);
			if (ParamWord(node64, 0x14) == 0)
			{
				a[3] = 1;
				a[4] = 0;
			}
			else
			{
				const uint32_t word64_14 = ParamWord(node64, 0x14);
				a[0] = word64_14;
				cache264_10 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
				PollWord_869E80((Node*)(uintptr_t)word64_14, 6, temp);
				PollWord_869E80((Node*)(uintptr_t)temp, 4, a[0]);
				PollWord_869E80(cache264_10, 0xf, temp);
				if (a[0] == temp)
				{
					a[3] = 0;
					a[4] = 0;
					ScriptThread::CurrentScriptNode = node;
					Helper_502170(thread, &a[3]);
					return;
				}
				a[3] = 1;
				PollWord_869E80((Node*)(uintptr_t)word64_14, 6, temp);
				PollWord_869E80((Node*)(uintptr_t)temp, 4, a[0]);
				a[4] = a[0];
			}
			ScriptThread::CurrentScriptNode = node;
			a[0] = a[4];
			Helper_502170(thread, &a[3]);
			if (thread->HasSavedCallStack())
				return;
			a[3] = 0;
			a[4] = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_502170(thread, &a[3]);
			return;
		}
		node64 = ParamNode(node14, 0x64);
		if (ParamWord(node88, 0x54) == 0)
		{
			candWord = ParamWord(node64, 0x18);
			a[0] = ParamWord(node64, 0x14);
			if (candWord == 0)
				candWord = a[0];
			a[4] = a[0];
			if (a[0] == 0)
				a[4] = candWord;
		}
		else
		{
			candWord = ParamWord(node64, 0x8);
			a[0] = candWord;
		}
		cache264_10 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
		if (candWord == 0)
		{
			a[2] = 0;
			a[1] = 1;
			if (call502170A1())
				return;
		}
		else
		{
			PollWord_869E80((Node*)(uintptr_t)candWord, 6, temp);
			PollWord_869E80((Node*)(uintptr_t)temp, 4, a[0]);
			PollWord_869E80(cache264_10, 0xf, temp);
			if (a[0] != temp)
			{
				a[1] = 1;
				PollWord_869E80((Node*)(uintptr_t)candWord, 6, temp);
				PollWord_869E80((Node*)(uintptr_t)temp, 4, a[0]);
				a[2] = a[0];
				if (call502170A1())
					return;
			}
		}
		if (a[4] == 0)
		{
			a[1] = 0;
			a[2] = 0;
			if (call502170A1())
				return;
		}
		else
		{
			PollWord_869E80((Node*)(uintptr_t)a[4], 6, temp);
			PollWord_869E80((Node*)(uintptr_t)temp, 4, a[0]);
			PollWord_869E80(cache264_10, 0x10, temp);
			if (a[0] != temp)
			{
				a[1] = 0;
				PollWord_869E80((Node*)(uintptr_t)a[4], 6, temp);
				PollWord_869E80((Node*)(uintptr_t)temp, 4, a[0]);
				a[2] = a[0];
				if (call502170A1())
					return;
			}
		}
		if (candWord == a[4])
		{
			a[1] = 0;
			a[2] = 0;
			if (call502170A1())
				return;
		}
		if (a[4] != 0)
		{
			PollWord_869E80((Node*)(uintptr_t)a[4], 6, temp);
			PollWord_869E80((Node*)(uintptr_t)temp, 4, a[0]);
			if (node)
				node->_86B4B0(4);
			SetParamWord(node, 0x1c, a[0]);
			a[1] = 0;
		}
		else if (candWord != 0)
		{
			PollWord_869E80((Node*)(uintptr_t)candWord, 6, temp);
			PollWord_869E80((Node*)(uintptr_t)temp, 4, a[0]);
			if (node)
				node->_86B4B0(4);
			SetParamWord(node, 0x1c, a[0]);
			a[1] = 0;
		}
		else
		{
			if (node)
				node->_86B4B0(4);
			SetParamWord(node, 0x1c, 0);
			a[1] = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_5042A0(thread, &a[1]);
			if (thread->HasSavedCallStack())
				return;
			if (node)
				node->_86B4B0(4);
			SetParamWord(node, 0x1c, 0);
			a[1] = 1;
			ScriptThread::CurrentScriptNode = node;
			Helper_5042A0(thread, &a[1]);
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_5042A0(thread, &a[1]);
		if (thread->HasSavedCallStack())
			return;
		if (candWord != 0)
		{
			PollWord_869E80((Node*)(uintptr_t)candWord, 6, temp);
			PollWord_869E80((Node*)(uintptr_t)temp, 4, a[0]);
		}
		else
		{
			PollWord_869E80((Node*)(uintptr_t)a[4], 6, temp);
			PollWord_869E80((Node*)(uintptr_t)temp, 4, a[0]);
		}
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x1c, a[0]);
		a[1] = 1;
		ScriptThread::CurrentScriptNode = node;
		Helper_5042A0(thread, &a[1]);
	}

	//  Purpose: handler native @0x505220 (thread
	//  handler, jump table @0x50539C, states 0..8):
	//  sibling of Handler_5053C0 with params[0x10] = 7
	//  in state 0 (marker 1, send -6 (null) to
	//  params[0x0C] node). Helper_5042A0 (thread, {1})
	//  (gate 2); params[0x14] params[0x14] == 7 ->
	//  Helper_5047D0 (thread, 0), gate 3, frame-wait
	//  state 4; else Helper_5047D0, gate 6, state 7
	//  sleep 0.2f. States 4/5 gate 5, 6 gate 6 and
	//  7/8 gate 8 enter the Helper_5042A0 / sleep
	//  segments. Pop: pop only.
	static void Handler_505220(ScriptThread* thread)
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
		auto frameWaitTail = [&]() {
			thread->SetCurrentStackState(4);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto Sleep7Seg5052;
		}
		if (state == 4 || state == 5)
		{
			if (!gate(5))
				return;
			goto HelperSeg5052;
		}
		if (state == 7 || state == 8)
		{
			if (!gate(8))
				return;
			goto HelperSeg5052;
		}
		if (state == 0)
		{
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0x10, 7);
			SendScript_869E60(ParamNode(node, 0xc), -6, nullptr);
			if (!gate(1))
				return;
			goto HelperSeg5052;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto HelperSeg5052;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Check7Seg5052;
		}
		//  state 3
		if (!gate(3))
			return;
		frameWaitTail();
		return;
	HelperSeg5052:
		{
			uint32_t buf5042[1] = { 1 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5042A0(thread, buf5042);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(2))
			return;
	Check7Seg5052:
		if (ParamWord(ParamNode(node, 0x14), 0x14) == 7)
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5047D0(thread, 0);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!gate(3))
				return;
			frameWaitTail();
			return;
		}
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5047D0(thread, 0);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(6))
			return;
	Sleep7Seg5052:
		thread->SetCurrentStackState(7);
		thread->SetSleepTime(0.2f, false);
	}

	//  Purpose: action-local helper @0x5059E0:
	//  when params[0xB8] is set, _86A250(0x46,
	//  {3}) on the params[0x14] params[0x50]
	//  node (saved bail), Helper_62E140 on
	//  params[0xB8] under CommonScriptNode
	//  (left set as native; saved bail),
	//  marker 0x21 on this node, params[0xB8]
	//  = 0. Tail (also when params[0xB8] was
	//  clear): clear bits 26-27 (0xF3FFFFFF)
	//  of the +0x34 flag word on the script
	//  thread reached via the params[0x88]
	//  node's m_ScriptData->m_ScriptThread.
	static void Helper_5059E0(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0xb8) != 0)
		{
			Node* const target50 = ParamNode(ParamNode(node, 0x14), 0x50);
			{
				uint32_t buf[1] = { 3 };
				if (target50)
					target50->_86A250(0x46, buf);
			}
			if (thread->HasSavedCallStack())
				return;
			{
				uint32_t local = ParamWord(node, 0xb8);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, (int*)&local);
			}
			if (thread->HasSavedCallStack())
				return;
			if (node)
				node->_86B4B0(0x21);
			SetParamWord(node, 0xb8, 0);
		}
		Node* const node88 = (Node*)(uintptr_t)ParamWord(node, 0x88);
		if (node88 && node88->m_ScriptData && node88->m_ScriptData->m_ScriptThread)
		{
			ScriptThread* const thr = node88->m_ScriptData->m_ScriptThread;
			*reinterpret_cast<uint32_t*>(reinterpret_cast<char*>(thr) + 0x34) &= 0xf3ffffffu;
		}
	}

	//  Purpose: state @0x505BA0 (method 0x1D6,
	//  paired Handler_505A90): AnimLayer
	//  SetIsFrozen(false) (@0x5010E0) on this
	//  node; Decrease.
	static void State_505BA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			static_cast<AnimLayer*>(node)->SetIsFrozen(false);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5012C0 (method 0x5AD,
	//  paired Handler_501230):
	//  TriggerGlobalScript 0x67 (null) on this
	//  node (@0x86A340); Decrease.
	static void State_5012C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x67, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x501340 (method 0x682,
	//  paired Handler_5061B0):
	//  TriggerGlobalScript 0x67 (null) on this
	//  node (@0x86A340); Decrease.
	static void State_501340(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x67, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x501470 (method 0x5AD,
	//  paired Handler_505220):
	//  TriggerGlobalScript 0x660 (null) on this
	//  node (@0x86A340); Decrease.
	static void State_501470(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x660, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5015A0 (method 0x682,
	//  paired Handler_5014D0):
	//  TriggerGlobalScript 0x67 (null) on this
	//  node (@0x86A340); Decrease.
	static void State_5015A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x67, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x501B70 (method 0x682,
	//  paired Handler_50A1E0):
	//  TriggerGlobalScript 0x67 (null) on this
	//  node (@0x86A340); Decrease.
	static void State_501B70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x67, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x501EF0 (method 0x313,
	//  paired Handler_501C70):
	//  TriggerGlobalScript 0x410 (null) on this
	//  node (@0x86A340); Decrease.
	static void State_501EF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x410, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x505BC0 (method 0x13A, paired
	//  Handler_505A90): action-cfg setup on node.
	//  params[0x14] = parent (or grandparent when
	//  HasPropertyId (@0x86A130, Cache params[0xCC])
	//  on the parent is clear), blend/event = -1,
	//  params[0x1C]/[0x20]/[0x7C] = 0/1/0, then
	//  FindNode_Impl (@0x88EB60) chains (saved-gated
	//  between segments): ActionCtrlMonitor ->
	//  params[0xC]; Common params[0x9C] ->
	//  CommonAnims -> Actionbreaks (local slot 0);
	//  slot 0 -> point_left/summonwave_left ->
	//  params[0x58]/[0x5C]; Common params[0x9C] ->
	//  actions (slot 1) -> panic/steal/
	//  use_vendingmachine/use_phone_grab/
	//  use_phone_pose/use_phone_hangup ->
	//  params[0x60]/[0x64]/[0x68]/[0x6C]/[0x70]/
	//  [0x74], markers 0/0xB..0x12 interleaved;
	//  no saved -> StoreMethodInformation
	//  (Handler_505A90, 0, Handler_5011E0, node,
	//  GSA[142]) (@0x48CE10); Decrease.
	static void State_505BC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto findNode = [&](Node* context, const char* name) -> uint32_t {
			int findArgs[2] = { 0, (int)(uintptr_t)name };
			if (context)
				context->FindNode_Impl(findArgs);
			return (uint32_t)findArgs[0];
		};
		Node* const parent = ParentNode(node);
		int hasArgs[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
		if (parent)
			parent->HasPropertyId(hasArgs);
		const uint32_t parentWord = hasArgs[0] == 0
			? (uint32_t)(uintptr_t)ParentNode(parent)
			: (uint32_t)(uintptr_t)parent;
		if (node)
			node->_86B4B0(2);
		SetParamWord(node, 0x14, parentWord);
		if (node)
		{
			static_cast<AnimLayer*>(node)->SetBlendFinishedEvent(0xffffffffu);
			static_cast<AnimLayer*>(node)->SetEvent(0xffffffffu);
		}
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x1c, 0);
		if (node)
			node->_86B4B0(5);
		SetParamWord(node, 0x20, 1);
		if (node)
			node->_86B4B0(0x14);
		SetParamWord(node, 0x7c, 0);
		const uint32_t monitorWord = findNode(node, "ActionCtrlMonitor");
		if (node)
			node->_86B4B0(0);
		SetParamWord(node, 0xc, monitorWord);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t commonAnimsWord = findNode(ParamNode(CommonScriptNode, 0x9c), "CommonAnims");
		const uint32_t actionBreaksWord = findNode((Node*)(uintptr_t)commonAnimsWord, "Actionbreaks");
		thread->CurrentLocalSlot(0) = (int)actionBreaksWord;
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t pointLeftWord = findNode((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(0), "point_left");
		if (node)
			node->_86B4B0(0xb);
		SetParamWord(node, 0x58, pointLeftWord);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t summonWord = findNode((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(0), "summonwave_left");
		if (node)
			node->_86B4B0(0xc);
		SetParamWord(node, 0x5c, summonWord);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t actionsWord = findNode(ParamNode(CommonScriptNode, 0x9c), "actions");
		thread->CurrentLocalSlot(1) = (int)actionsWord;
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t panicWord = findNode((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1), "panic");
		if (node)
			node->_86B4B0(0xd);
		SetParamWord(node, 0x60, panicWord);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t stealWord = findNode((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1), "steal");
		if (node)
			node->_86B4B0(0xe);
		SetParamWord(node, 0x64, stealWord);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t vendingWord = findNode((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1), "use_vendingmachine");
		if (node)
			node->_86B4B0(0xf);
		SetParamWord(node, 0x68, vendingWord);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t phoneGrabWord = findNode((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1), "use_phone_grab");
		if (node)
			node->_86B4B0(0x10);
		SetParamWord(node, 0x6c, phoneGrabWord);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t phonePoseWord = findNode((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1), "use_phone_pose");
		if (node)
			node->_86B4B0(0x11);
		SetParamWord(node, 0x70, phonePoseWord);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t phoneHangupWord = findNode((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1), "use_phone_hangup");
		if (node)
			node->_86B4B0(0x12);
		SetParamWord(node, 0x74, phoneHangupWord);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_505A90, 0, &Handler_5011E0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x505F40 (method 0x416,
	//  paired Handler_508F80): local slot 0 = 0
	//  ([[thread+8]+4][CurrentLocalOffset] via
	//  [0xA3B760]); Decrease.
	static void State_505F40(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x505FC0 (method 0x250,
	//  paired Handler_508F80): local slot 0 = 0
	//  ([[thread+8]+4][CurrentLocalOffset] via
	//  [0xA3B760]); Decrease.
	static void State_505FC0(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x506330 (method 0x682,
	//  paired Handler_5092D0):
	//  TriggerGlobalScript 0x67 (null) on this
	//  node (@0x86A340); Decrease.
	static void State_506330(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x67, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: handler native @0x506750 (thread
	//  handler, 2 stack words, states 0..0xD, jump
	//  table @0x506C30): weapon hold/aim follow
	//  handler, sibling of Handler_506D60. State 0
	//  adjusts 2, slot0 = params[0x10] == 3, marker
	//  1, params[0x10] = 1, send -6 (null) to
	//  params[0xC] node. Gate 1: slot0 clear ->
	//  marker 0x14, params[0x7C] = 0. Break paths
	//  run Helper_5042A0 (thread, {1}) with this node
	//  current (DAT_00a3b75c set in asm). Gate 3:
	//  params[0xC] params[0x1C] >= 0 -> byte copy
	//  into params[0xC]+0xC struct +0x8C,
	//  ActionAnimInfoListAimHighLow (@0x50B3F0) ->
	//  GetWorldPos on params[0x14] node params
	//  [0x50] node, slot1 = squared distance to
	//  params[0x34..0x3C]. Gate 4: params[0x14]
	//  params[0x14] != 7 range checks vs params
	//  [0x98]/[0x94] and params[0x88] params[0x3C]
	//  -> send -57/-54 (null) to params[0x88] node
	//  (gates 6/5); params[0x8C] <= slot1 with
	//  slot1 != params[0x8C] -> StoreMethodInformation
	//  (self, -1, Handler_506D60, node, GSA[142])
	//  gate 7. State 7 gates 7 directly into the
	//  Helper_5047D0 tail (jump table entry past the
	//  store; no re-store). Params[0x14] params
	//  [0x14] != 7 -> Helper_5047D0, gate 0xB, state
	//  0xC sleep 0.2f; else Helper_5047D0 gate 8 ->
	//  state 9 frame-wait. States 2/default pop;
	//  9/10 gate 10 -> Helper_5042A0 path; 0xC/0xD
	//  gate 0xD -> Helper_5042A0 path. Pop tail:
	//  stack -= 2, pop.
	static void Handler_506750(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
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
		Node* const node0c = ParamNode(node, 0xc);
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node88 = ParamNode(node, 0x88);
		float hP98 = 0.0f, hP94 = 0.0f;
		float hSlot1f = 0.0f;
		uint32_t hP88flag = 0;
		const Node* hSavedNode2 = nullptr;
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		if (state == 2)
		{
			popTail();
			return;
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
			goto AfterGate5;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto StoreCheck5067;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto Check7Seg5067;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto FrameWait9;
		}
		if (state == 11)
		{
			if (!gate(0xb))
				return;
			thread->SetCurrentStackState(0xc);
			thread->SetSleepTime(0.2f, false);
			return;
		}
		if (state == 9 || state == 10)
		{
			if (!gate(10))
				return;
			goto Helper5042A0Seg;
		}
		if (state == 12 || state == 13)
		{
			if (!gate(0xd))
				return;
			goto Helper5042A0Seg;
		}
		if (state == 0)
		{
			thread->AdjustStackSize(2);
			thread->CurrentLocalSlot(0) = 0;
			if (ParamWord(node, 0x10) == 3)
				thread->CurrentLocalSlot(0) = 1;
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0x10, 1);
			SendScript_869E60(node0c, -6, nullptr);
		}
		if (state == 0 || state == 1)
		{
			if (!gate(1))
				return;
			if (thread->CurrentLocalSlot(0) == 0)
			{
				if (node)
					node->_86B4B0(0x14);
				SetParamWord(node, 0x7c, 0);
			}
		}
	Helper5042A0Seg:
		{
			uint32_t buf5042[1] = { 1 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5042A0(thread, buf5042);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(3))
			return;
	Case3Body:
		if ((int32_t)ParamWord(node0c, 0x1c) >= 0)
		{
			uint32_t* const innerStruct = (uint32_t*)(uintptr_t)StructWord(ParamWord(node0c, 0x18), 0xc);
			if (innerStruct)
				*(uint8_t*)((char*)innerStruct + 0x8c) = (uint8_t)ParamWord(node0c, 0x1c);
			const char* const animSlot = (const char*)(uintptr_t)StructWord(ParamWord(node0c, 0x18), 0xc);
			bool aimHighLow = false;
			if (animSlot)
			{
				const int8_t aimIdx = *(const int8_t*)(animSlot + 0x8c);
				if (aimIdx >= 0)
				{
					const uint32_t* const aimTable = *(const uint32_t* const*)(animSlot + 0x90);
					aimHighLow = aimTable && ((aimTable[aimIdx] >> 11) & 1) != 0;
				}
			}
			if (aimHighLow)
			{
				Vector4f wp;
				Node* const node1450 = ParamNode(node14, 0x50);
				if (node1450)
					node1450->GetWorldPos(wp);
				const float dx = wp.x - ParamFloat(node, 0x34);
				const float dy = wp.y - ParamFloat(node, 0x38);
				const float dz = wp.z - ParamFloat(node, 0x3c);
				thread->CurrentLocalSlot(1) = (int)(dz * dz + dy * dy + dx * dx);
			}
		}
		if (!gate(4))
			return;
	Case4Body:
		if ((int32_t)ParamWord(node14, 0x14) != 7)
		{
			hSlot1f = slotF(1);
			hP98 = ParamFloat(node, 0x98);
			hP94 = ParamFloat(node, 0x94);
			hP88flag = ParamWord(node88, 0x3c);
			if (hP98 < hSlot1f || hP98 == hSlot1f || hP88flag != 0)
			{
				if (hP94 <= hSlot1f && hSlot1f != hP94 && hP88flag != 0)
				{
					SendScript_869E60(node88, -57, nullptr);
					if (!gate(6))
						return;
				}
			}
			else
			{
				SendScript_869E60(node88, -54, nullptr);
				if (!gate(5))
					return;
			AfterGate5:
				goto StoreCheck5067;
			}
		}
	StoreCheck5067:
		if (ParamFloat(node, 0x8c) <= slotF(1) && slotF(1) != ParamFloat(node, 0x8c))
		{
			thread->StoreMethodInformation(&Handler_506750, -1, &Handler_506D60, node, (Scriptbaked*)GlobalScriptsArray[142]);
			if (!gate(7))
				return;
		}
	Check7Seg5067:
		if ((int32_t)ParamWord(node14, 0x14) != 7)
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5047D0(thread, 0);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!gate(0xb))
				return;
			thread->SetCurrentStackState(0xc);
			thread->SetSleepTime(0.2f, false);
			return;
		}
		hSavedNode2 = ScriptThread::CurrentScriptNode;
		ScriptThread::CurrentScriptNode = node;
		Helper_5047D0(thread, 0);
		ScriptThread::CurrentScriptNode = const_cast<Node*>(hSavedNode2);
		if (!gate(8))
			return;
	FrameWait9:
		thread->SetCurrentStackState(9);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Purpose: state @0x506CF0 (method 0x5AD,
	//  paired Handler_506750):
	//  TriggerGlobalScript 0x660 (null) on this
	//  node (@0x86A340); Decrease.
	static void State_506CF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x660, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x507300 (method 0x5AD,
	//  paired Handler_506D60):
	//  TriggerGlobalScript 0x660 (null) on this
	//  node (@0x86A340); Decrease.
	static void State_507300(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x660, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: handler native @0x5073B0 (thread
	//  handler, 1 stack word, states 0..2):
	//  state 0 adjusts 1, slot 0 = 0, state 1,
	//  PushToCallStack(Handler_506D60, 0, node,
	//  GSA[142]). States 1/2 saved-stack gate 2
	//  (1 stays, else pop). Pop tail: stack -= 1,
	//  pop.
	static void Handler_5073B0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 2)
		{
			popTail();
			return;
		}
		if (state == 0)
		{
			thread->AdjustStackSize(1);
			thread->CurrentLocalSlot(0) = 0;
			thread->SetCurrentStackState(1);
			thread->PushToCallStack(&Handler_506D60, 0, node, (Scriptbaked*)GlobalScriptsArray[142]);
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

	//  Purpose: handler native @0x507430 (thread
	//  handler, 1 stack word, jump table @0x507870,
	//  states 0..10): state 0 adjusts 1;
	//  params[0x88] params[0x20] node null ->
	//  marker 0x18 on node, params[0x8C] = 10.0f,
	//  marker 0x19, params[0x90] = 4.0f, else
	//  params[0x8C]/[0x90] = that node's params
	//  [0xA0]/[0x9C]; Helper_5042A0 (thread, {1})
	//  under this node, gate 1. Slot 0 = squared
	//  distance from params[0x34..0x3C] to
	//  GetWorldPos on the params[0x14] params
	//  [0x50] node, gate 2. Params[0x14] params
	//  [0x14] != 7 range checks vs params
	//  [0x98]/[0x94] and params[0x88] params
	//  [0x3C] -> send -57/-54 (null) to the
	//  params[0x88] node (gates 4/3). Common:
	//  params[0x14] params[0x48] node params
	//  [0x6C] == 0x12 -> Helper_502240, gate 8,
	//  state 9 push Handler_505220; else
	//  Helper_502240, gate 5, state 6 push
	//  Handler_5073B0. States 6/7 gate 7 and
	//  9/10 gate 10 then pop. Pop tail:
	//  stack -= 1, pop.
	static void Handler_507430(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node88 = ParamNode(node, 0x88);
		Node* const node88_20 = ParamNode(node88, 0x20);
		float hVal90 = 0.0f;
		bool hIs12 = false;
		if (state == 6 || state == 7)
		{
			if (!gate(7))
				return;
			popTail();
			return;
		}
		if (state == 9 || state == 10)
		{
			if (!gate(10))
				return;
			popTail();
			return;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto Push505220Seg507430;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto Push5073B0Seg507430;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto CommonSeg507430;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto CommonSeg507430;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto RangeSeg507430;
		}
		if (state == 0)
		{
			thread->AdjustStackSize(1);
			if (!node88_20)
			{
				if (node)
					node->_86B4B0(0x18);
				SetParamFloat(node, 0x8c, 10.0f);
				if (node)
					node->_86B4B0(0x19);
				hVal90 = 4.0f;
			}
			else
			{
				const float val8c = ParamFloat(node88_20, 0xa0);
				if (node)
					node->_86B4B0(0x18);
				SetParamFloat(node, 0x8c, val8c);
				hVal90 = ParamFloat(node88_20, 0x9c);
				if (node)
					node->_86B4B0(0x19);
			}
			SetParamFloat(node, 0x90, hVal90);
			{
				uint32_t buf5042[1] = { 1 };
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = node;
				Helper_5042A0(thread, buf5042);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			}
			if (!gate(1))
				return;
			goto DistSeg507430;
		}
		//  state 1
		if (!gate(1))
			return;
	DistSeg507430:
		{
			Vector4f wp;
			Node* const node1450 = ParamNode(node14, 0x50);
			if (node1450)
				node1450->GetWorldPos(wp);
			const float dx = wp.x - ParamFloat(node, 0x34);
			const float dy = wp.y - ParamFloat(node, 0x38);
			const float dz = wp.z - ParamFloat(node, 0x3c);
			slotF(0) = dz * dz + dy * dy + dx * dx;
		}
		if (!gate(2))
			return;
	RangeSeg507430:
		if ((int32_t)ParamWord(node14, 0x14) != 7)
		{
			if (ParamFloat(node, 0x98) < slotF(0) || ParamFloat(node, 0x98) == slotF(0) || ParamWord(node88, 0x3c) != 0)
			{
				if (ParamFloat(node, 0x94) <= slotF(0) && slotF(0) != ParamFloat(node, 0x94) && ParamWord(node88, 0x3c) != 0)
				{
					SendScript_869E60(node88, -57, nullptr);
					if (!gate(4))
						return;
				}
			}
			else
			{
				SendScript_869E60(node88, -54, nullptr);
				if (!gate(3))
					return;
			}
		}
	CommonSeg507430:
		hIs12 = ParamWord(ParamNode(node14, 0x48), 0x6c) == 0x12;
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_502240(thread, 0);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (hIs12)
		{
			if (!gate(8))
				return;
			goto Push505220Seg507430;
		}
		if (!gate(5))
			return;
	Push5073B0Seg507430:
		thread->SetCurrentStackState(6);
		thread->PushToCallStack(&Handler_5073B0, 0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		return;
	Push505220Seg507430:
		thread->SetCurrentStackState(9);
		thread->PushToCallStack(&Handler_505220, 0, node, (Scriptbaked*)GlobalScriptsArray[142]);
	}

	//  Purpose: state @0x507A50 (method 0x584,
	//  paired Handler_507430): runs the
	//  action-local helper Helper_502240
	//  (thread, 0); Decrease.
	static void State_507A50(ScriptThread* thread, void*)
	{
		Helper_502240(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x506180 (method 0x688,
	//  paired Handler_508F80): marker 0x14 on
	//  node, params[0x7C] = *argWords word;
	//  Decrease.
	static void State_506180(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x14);
		SetParamWord(node, 0x7c, argWords ? *(const uint32_t*)argWords : 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x504FA0 (method 0x4EA,
	//  paired Handler_504D80):
	//  StoreMethodInformation(Handler_504D80,
	//  -1, Handler_504D80, node, GSA[142])
	//  (@0x48CDF0, self-reinstall); Decrease.
	static void State_504FA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_504D80, -1, &Handler_504D80, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5051F0 (method 0x4EA,
	//  paired Handler_504FD0):
	//  StoreMethodInformation(Handler_504FD0,
	//  -1, Handler_504FD0, node, GSA[142])
	//  (@0x48CDF0, self-reinstall); Decrease.
	static void State_5051F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_504FD0, -1, &Handler_504FD0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x507A20 (method 0x410,
	//  paired Handler_507430):
	//  StoreMethodInformation(Handler_507430,
	//  -1, Handler_5061B0, node, GSA[142])
	//  (@0x48CDF0); Decrease.
	static void State_507A20(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_507430, -1, &Handler_5061B0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x507BD0 (method 0x313,
	//  paired Handler_5016A0):
	//  StoreMethodInformation(Handler_5016A0,
	//  -1, Handler_5061B0, node, GSA[142])
	//  (@0x48CDF0); Decrease.
	static void State_507BD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_5016A0, -1, &Handler_5061B0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x507C00 (method 0x410,
	//  paired Handler_5016A0):
	//  StoreMethodInformation(Handler_5016A0,
	//  -1, Handler_5061B0, node, GSA[142])
	//  (@0x48CDF0); Decrease.
	static void State_507C00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_5016A0, -1, &Handler_5061B0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x507C30 (method 0x313,
	//  paired Handler_501770):
	//  StoreMethodInformation(Handler_501770,
	//  -1, Handler_5061B0, node, GSA[142])
	//  (@0x48CDF0); Decrease.
	static void State_507C30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_501770, -1, &Handler_5061B0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x507C60 (method 0x410,
	//  paired Handler_501770):
	//  StoreMethodInformation(Handler_501770,
	//  -1, Handler_5061B0, node, GSA[142])
	//  (@0x48CDF0); Decrease.
	static void State_507C60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_501770, -1, &Handler_5061B0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x507D30 (method 0x5ED, paired
	//  Handler_5055B0): TriggerScript (0x47, 0x65,
	//  {params[0x70], Cache params[0x20C]}) (@0x86A2B0)
	//  on node; no saved -> Helper_5059E0 (thread, 0),
	//  still no saved -> StoreMethodInformation
	//  (Handler_5055B0, -1, Handler_5061B0, node,
	//  GSA[142]) (@0x48CDF0); Decrease.
	static void State_507D30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[2];
		buf[0] = ParamWord(node, 0x70);
		buf[1] = ParamWord(CacheScriptNode, 0x20c);
		if (node)
			node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
		if (!thread->HasSavedCallStack())
		{
			Helper_5059E0(thread, 0);
			if (!thread->HasSavedCallStack())
				thread->StoreMethodInformation(&Handler_5055B0, -1, &Handler_5061B0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: handler native @0x507DB0 (thread
	//  handler, 3 stack words, jump table
	//  @0x507F40, states 0..3; table data ends
	//  at Handler_507F50's entry @0x507F50, no
	//  shared tail): state 0 adjusts 3.
	//  Slots = {Rand_number*10 - 5, Rand_number
	//  *2 + 1, 8.0} (@0x484FA0 on tBuiltin).
	//  ConvertToWorldSpace (@0x88C900) of the
	//  slot vec on the params[0x14] node,
	//  marker 3 on the params[0x14] params
	//  [0x5C] chain node, chain params
	//  [0x14..0x1C] = converted vec, gate 1.
	//  Sleep tail: state 2,
	//  SetSleepTime(Rand_number*4 + 2). States
	//  2/3 gate 3 -> slot segment. Pop tail:
	//  stack -= 3, pop.
	static void Handler_507DB0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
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
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		Node* hNode14 = nullptr;
		Node* hChain = nullptr;
		if (state == 2 || state == 3)
		{
			if (!gate(3))
				return;
			goto RandSeg507DB0;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto SleepTail507DB0;
		}
		if (state == 0)
			thread->AdjustStackSize(3);
	RandSeg507DB0:
		slotF(2) = 8.0f;
		{
			float randA = 0.0f;
			float randB = 0.0f;
			if (tBuiltin)
			{
				tBuiltin->Rand_number(&randA);
				tBuiltin->Rand_number(&randB);
			}
			slotF(0) = randA * 10.0f - 5.0f;
			slotF(1) = randB * 2.0f + 1.0f;
		}
		hNode14 = ParamNode(node, 0x14);
		hChain = ParamNode(hNode14, 0x5c);
		{
			Vector4f inVec(slotF(0), slotF(1), slotF(2), 0.0f);
			Vector4f outVec;
			if (hNode14)
				hNode14->ConvertToWorldSpace(outVec, inVec);
			if (hChain)
				hChain->_86B4B0(3);
			SetParamFloat(hChain, 0x14, outVec.x);
			SetParamFloat(hChain, 0x18, outVec.y);
			SetParamFloat(hChain, 0x1c, outVec.z);
		}
		if (!gate(1))
			return;
	SleepTail507DB0:
		thread->SetCurrentStackState(2);
		{
			float randC = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randC);
			thread->SetSleepTime(randC * 4.0f + 2.0f, false);
		}
	}

	//  Purpose: state @0x5081C0 (method 0x689,
	//  paired Handler_501F90):
	//  StoreMethodInformation(Handler_501F90,
	//  0, Handler_507F50, node, GSA[142])
	//  (@0x48CE10); Decrease.
	static void State_5081C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_501F90, 0, &Handler_507F50, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	static void Helper_5082D0(ScriptThread* thread, float* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		auto fbitsOf = [](const float value) -> int {
			uint32_t bits;
			std::memcpy(&bits, &value, sizeof(bits));
			return (int)bits;
		};
		uint32_t listWord = 0;
		if (list65)
			list65->ReturnNew((char*)&listWord);
		if (node14)
			node14->SetUserType(node14->GetUserType() & 0xFFEFFFFF);
		Vector4f worldPos;
		if (node)
			node->GetWorldPos(worldPos);
		const float radius = 7.0f;
		int query[8] = { 0, fbitsOf(worldPos.x), fbitsOf(worldPos.y), fbitsOf(worldPos.z), fbitsOf(radius), 0x100000, 1, 0 };
		if (tBuiltin)
			tBuiltin->QuadTreeQuery(query);
		if (list65)
			list65->Delete((char*)&listWord);
		listWord = (uint32_t)query[0];
		if (!thread->HasSavedCallStack())
		{
			if (node14)
				node14->SetUserType(node14->GetUserType() | 0x100000);
			uint32_t bestWord = 0;
			float bestDist2 = 1000.0f;
			int index = 0;
			while (index < ListCountByType(65, listWord))
			{
				const uint32_t elemWord = ListElemByType(65, listWord, index);
				Node* const candNode = (Node*)(uintptr_t)elemWord;
				Vector4f candPos;
				if (candNode)
					candNode->GetPos(candPos);
				Vector4f convIn(candPos.x, candPos.y, candPos.z, 0.0f);
				Vector4f convBuf;
				if (node14)
					node14->ConvertFromWorldSpace(convBuf, convIn);
				float dx = convBuf.x, dy = convBuf.y, dz = convBuf.z;
				const float len2 = dx * dx + dy * dy + dz * dz;
				if (len2 != 0.0f)
				{
					const float inv = 1.0f / sqrtf(len2);
					dx *= inv;
					dy *= inv;
					dz *= inv;
				}
				if (0.3f < dz)
				{
					Vector4f node14Pos;
					if (node14)
						node14->GetPos(node14Pos);
					Vector4f candPos2;
					if (candNode)
						candNode->GetPos(candPos2);
					const float ddx = node14Pos.x - candPos2.x;
					const float ddy = node14Pos.y - candPos2.y;
					const float ddz = node14Pos.z - candPos2.z;
					const float dist2 = ddz * ddz + ddy * ddy + ddx * ddx;
					if (dist2 < bestDist2)
					{
						bestWord = elemWord;
						bestDist2 = dist2;
					}
				}
				++index;
			}
			if (out)
			{
				uint32_t bits = bestWord;
				std::memcpy(out, &bits, sizeof(bits));
			}
		}
		if (list65)
			list65->Delete((char*)&listWord);
	}

	static void Helper_508950(ScriptThread* thread, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		auto fbitsOf = [](const float value) -> int {
			uint32_t bits;
			std::memcpy(&bits, &value, sizeof(bits));
			return (int)bits;
		};
		uint32_t listWord = 0;
		if (list65)
			list65->ReturnNew((char*)&listWord);
		Vector4f worldPos;
		if (node)
			node->GetWorldPos(worldPos);
		const float radius = 7.0f;
		int query[8] = { 0, fbitsOf(worldPos.x), fbitsOf(worldPos.y), fbitsOf(worldPos.z), fbitsOf(radius), 0x800000, 1, 0 };
		if (tBuiltin)
			tBuiltin->QuadTreeQuery(query);
		if (list65)
			list65->Delete((char*)&listWord);
		listWord = (uint32_t)query[0];
		if (!thread->HasSavedCallStack())
		{
			uint32_t bestWord = 0;
			float bestDist2 = 1000.0f;
			int index = 0;
			while (index < ListCountByType(65, listWord))
			{
				const uint32_t elemWord = ListElemByType(65, listWord, index);
				Node* const candNode = (Node*)(uintptr_t)elemWord;
				uint32_t pollBuf[3] = {};
				PollWords_869E80(candNode, 2, pollBuf);
				Vector4f convIn(*reinterpret_cast<float*>(&pollBuf[0]), *reinterpret_cast<float*>(&pollBuf[1]), *reinterpret_cast<float*>(&pollBuf[2]), 0.0f);
				Vector4f convBuf;
				if (node14)
					node14->ConvertFromWorldSpace(convBuf, convIn);
				float dx = convBuf.x, dy = convBuf.y, dz = convBuf.z;
				const float len2 = dx * dx + dy * dy + dz * dz;
				if (len2 != 0.0f)
				{
					const float inv = 1.0f / sqrtf(len2);
					dx *= inv;
					dy *= inv;
					dz *= inv;
				}
				if (0.3f < dz)
				{
					Vector4f node14Pos;
					if (node14)
						node14->GetPos(node14Pos);
					uint32_t pollBuf2[3] = {};
					PollWords_869E80(candNode, 2, pollBuf2);
					const float ddx = node14Pos.x - *reinterpret_cast<float*>(&pollBuf2[0]);
					const float ddy = node14Pos.y - *reinterpret_cast<float*>(&pollBuf2[1]);
					const float ddz = node14Pos.z - *reinterpret_cast<float*>(&pollBuf2[2]);
					const float dist2 = ddz * ddz + ddy * ddy + ddx * ddx;
					if (dist2 < bestDist2)
					{
						bestWord = elemWord;
						bestDist2 = dist2;
					}
				}
				++index;
			}
			if (out)
				*out = bestWord;
		}
		if (list65)
			list65->Delete((char*)&listWord);
	}

	//  Purpose: state @0x5090B0 (method 0x11F,
	//  paired Handler_508F80):
	//  StoreMethodInformation(Handler_508F80,
	//  -1, Handler_5011E0, node, GSA[142])
	//  (@0x48CDF0); Decrease.
	static void State_5090B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_508F80, -1, &Handler_5011E0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x509230 (method 0x64F,
	//  paired Handler_508F80):
	//  StoreMethodInformation(Handler_508F80,
	//  0, Handler_501230, node, GSA[142])
	//  (@0x48CE10); Decrease.
	static void State_509230(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_508F80, 0, &Handler_501230, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x509260 (method 0x661,
	//  paired Handler_501230):
	//  StoreMethodInformation(Handler_501230,
	//  -1, Handler_5061B0, node, GSA[142])
	//  (@0x48CDF0); Decrease.
	static void State_509260(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_501230, -1, &Handler_5061B0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x505F10 (method 0x13B,
	//  paired Handler_505A90): capture the
	//  params[0x14] node's params[0x6C] word,
	//  marker 0x17 on node, params[0x88] =
	//  captured word; Decrease.
	static void State_505F10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		const uint32_t captured6c = ParamWord(node14, 0x6c);
		if (node)
			node->_86B4B0(0x17);
		SetParamWord(node, 0x88, captured6c);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x507A70 (method 0x675,
	//  paired Handler_507430): when the
	//  params[0x88] node's params[0x20] word is
	//  present, TriggerGlobalScript 0x4E9
	//  (null) on its params[0x40] node
	//  (@0x86A340); Decrease.
	static void State_507A70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node88 = ParamNode(node, 0x88);
		Node* const node20 = ParamNode(node88, 0x20);
		if (node20)
		{
			Node* const target = ParamNode(node20, 0x40);
			if (target)
				target->TriggerGlobalScript(0x4e9, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5060B0 (method 0x687,
	//  paired Handler_508F80): runs the
	//  action-local helper Helper_5042A0
	//  (thread, {1} buffer word); Decrease.
	static void State_5060B0(ScriptThread* thread, void*)
	{
		uint32_t buf[1] = { 1 };
		Helper_5042A0(thread, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x501430 (method 0x682,
	//  paired Handler_505220): marker 0x14 on
	//  node, params[0x7C] = 0,
	//  TriggerGlobalScript 0x67 (null) on node
	//  (@0x86A340); Decrease.
	static void State_501430(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x14);
		SetParamWord(node, 0x7c, 0);
		if (node)
			node->TriggerGlobalScript(0x67, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x501490 (method 0x682,
	//  paired Handler_5053C0): marker 0x14 on
	//  node, params[0x7C] = 0,
	//  TriggerGlobalScript 0x67 (null) on node
	//  (@0x86A340); Decrease.
	static void State_501490(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x14);
		SetParamWord(node, 0x7c, 0);
		if (node)
			node->TriggerGlobalScript(0x67, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x506C70: marker 0x14 on node,
	//  params[0x7C] = 0, TriggerGlobalScript 0x67
	//  (null) on node; Decrease.
	static void State_506C70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x14);
		SetParamWord(node, 0x7c, 0);
		if (node)
			node->TriggerGlobalScript(0x67, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x507280: marker 0x14 on node,
	//  params[0x7C] = 0, TriggerGlobalScript 0x67
	//  (null) on node; Decrease. (Identical body
	//  to State_506C70 for the Handler_506D60
	//  variant.)
	static void State_507280(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x14);
		SetParamWord(node, 0x7c, 0);
		if (node)
			node->TriggerGlobalScript(0x67, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5090E0: when params[0x10]
	//  != 6, StoreMethodInformation(Handler_508F80,
	//  0, Handler_5014D0, node, GSA[142])
	//  (@0x48CE10); Decrease.
	static void State_5090E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x10) != 6)
			thread->StoreMethodInformation(&Handler_508F80, 0, &Handler_5014D0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x509120: when params[0x10]
	//  != 6, StoreMethodInformation(Handler_508F80,
	//  0, Handler_5016A0, node, GSA[142])
	//  (@0x48CE10); Decrease.
	static void State_509120(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x10) != 6)
			thread->StoreMethodInformation(&Handler_508F80, 0, &Handler_5016A0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x509160: when params[0x10]
	//  != 6, StoreMethodInformation(Handler_508F80,
	//  0, Handler_501770, node, GSA[142])
	//  (@0x48CE10); Decrease.
	static void State_509160(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x10) != 6)
			thread->StoreMethodInformation(&Handler_508F80, 0, &Handler_501770, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5091F0: when params[0x10]
	//  != 6, StoreMethodInformation(Handler_508F80,
	//  0, Handler_501F90, node, GSA[142])
	//  (@0x48CE10); Decrease.
	static void State_5091F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x10) != 6)
			thread->StoreMethodInformation(&Handler_508F80, 0, &Handler_501F90, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x509290 (method 0x420, paired
	//  Handler_5061B0): when the params[0x14]
	//  params[0x48] node's params[0x6C] != 0x14,
	//  StoreMethodInformation(Handler_5061B0, -1,
	//  Handler_507430, node, GSA[142]) (@0x48CDF0);
	//  Decrease.
	static void State_509290(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node48 = ParamNode(node14, 0x48);
		if (ParamWord(node48, 0x6c) != 0x14)
			thread->StoreMethodInformation(&Handler_5061B0, -1, &Handler_507430, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: handler native @0x5092D0 (thread
	//  handler, 5 stack words, jump table
	//  @0x509594, states 0..10): state 0 adjusts
	//  5, slots 1/2 = 0; params[0x14] params
	//  [0x48] node params[0x6C] == 0x12 ->
	//  StoreMethodInformation(Handler_5092D0, -1,
	//  Handler_507430, node, GSA[142]), gate 1.
	//  Body: marker 1 on node, params[0x10] = 6,
	//  slot 0 = float bits at node+0x8C;
	//  params[0x88] params[0x20] node params
	//  [0x28] != -1 -> send -13 (null) to the
	//  params[0x0C] node, gate 2. Marker 0x14,
	//  params[0x7C] = 0; player params[0x14] ==
	//  Common params[0x84] -> send -12 {0} to
	//  the params[0x14] params[0x5C] chain node
	//  (gate 4), send -8 {0} to it (gate 5).
	//  Params[0x88] params[0x20] params[0x28]
	//  != -1 -> state 9 sleep -1.0f; else slot
	//  4 = GetSceneTime() + 1000, timer check:
	//  scene time < slot 4 -> state 6 frame-
	//  wait. States 6/7 gate 7: node+0x8C float
	//  == 100.0f -> TriggerGlobalScript 0x313
	//  (null) on node, gate 8, sleep tail;
	//  else timer check. States 9/10 gate 10
	//  -> sleep tail; state 3 pops directly.
	//  Pop tail: stack -= 5, pop.
	static void Handler_5092D0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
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
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node0c = ParamNode(node, 0xc);
		Node* const node88 = ParamNode(node, 0x88);
		Node* const node88_20 = ParamNode(node88, 0x20);
		Node* const chainNode = ParamNode(node14, 0x5c);
		if (state == 3)
		{
			popTail();
			return;
		}
		if (state == 6 || state == 7)
		{
			if (!gate(7))
				return;
			goto SpeedCheckSeg5092;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto SleepTail5092;
		}
		if (state == 9 || state == 10)
		{
			if (!gate(10))
				return;
			goto SleepTail5092;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto Send8Seg5092;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto DeadlineSeg5092;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Marker14Seg5092;
		}
		if (state == 0)
		{
			thread->AdjustStackSize(5);
			thread->CurrentLocalSlot(1) = 0;
			thread->CurrentLocalSlot(2) = 0;
			if (ParamWord(ParamNode(node14, 0x48), 0x6c) == 0x12)
			{
				thread->StoreMethodInformation(&Handler_5092D0, -1, &Handler_507430, node, (Scriptbaked*)GlobalScriptsArray[142]);
				if (!gate(1))
					return;
			}
		}
		else if (state == 1)
		{
			if (!gate(1))
				return;
		}
		//  body (states 0/1 fallthrough)
		if (node)
			node->_86B4B0(1);
		SetParamWord(node, 0x10, 6);
		thread->CurrentLocalSlot(0) = (int)NodeWordVal(node, 0x8c);
		if ((int32_t)ParamWord(node88_20, 0x28) != -1)
		{
			SendScript_869E60(node0c, -13, nullptr);
			if (!gate(2))
				return;
		}
	Marker14Seg5092:
		if (node)
			node->_86B4B0(0x14);
		SetParamWord(node, 0x7c, 0);
		if (ParamWord(node, 0x14) != ParamWord(CommonScriptNode, 0x84))
			goto DeadlineSeg5092;
		{
			uint32_t buf12[1] = { 0 };
			SendScript_869E60(chainNode, -12, buf12);
		}
		if (!gate(4))
			return;
	Send8Seg5092:
		{
			uint32_t buf8[1] = { 0 };
			SendScript_869E60(chainNode, -8, buf8);
		}
		if (!gate(5))
			return;
	DeadlineSeg5092:
		if ((int32_t)ParamWord(node88_20, 0x28) != -1)
			goto SleepTail5092;
		thread->CurrentLocalSlot(4) = thread->GetSceneTime() + 1000;
		goto TimerCheckSeg5092;
	SpeedCheckSeg5092:
		if (node && *(const float*)((const char*)node + 0x8c) == 100.0f)
			goto TriggerSeg5092;
	TimerCheckSeg5092:
		if ((uint32_t)thread->GetSceneTime() < (uint32_t)thread->CurrentLocalSlot(4))
		{
			thread->SetCurrentStackState(6);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}
	TriggerSeg5092:
		if (std::getenv("TOD_WIRE_TRACE"))
		{
			//  Census of the native 0x313 sender in the action ctrl.
			static int logged = 0;
			if (logged < 3)
			{
				++logged;
				ScriptThread* const targetThread = (node && node->m_ScriptData)
					? node->m_ScriptData->m_ScriptThread : nullptr;
				LogDump::LogA("WIRESEND action_ctrl Handler_5092D0 node=%s(%p) thread=%p depth=%d state=%d\n",
				              node && node->GetName() ? node->GetName() : "?", (void*)node,
				              (void*)targetThread,
				              targetThread ? targetThread->CallStackDepth() : -1,
				              targetThread ? targetThread->CurrentStackState() : -1);
			}
		}
		if (node)
			node->TriggerGlobalScript(0x313, nullptr);
		if (!gate(8))
			return;
	SleepTail5092:
		thread->SetCurrentStackState(9);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: state @0x50A600: AnimLayer
	//  SetIsFrozen(false) (@0x5010E0) on node,
	//  StoreMethodInformation(Handler_505A90, 0,
	//  Handler_508F80, node, GSA[142])
	//  (@0x48CE10); Decrease.
	static void State_50A600(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			static_cast<AnimLayer*>(node)->SetIsFrozen(false);
		thread->StoreMethodInformation(&Handler_505A90, 0, &Handler_508F80, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x506CB0: when params[0x7C]
	//  set, StoreMethodInformation(Handler_506750,
	//  -1, Handler_504D80, node, GSA[142])
	//  (@0x48CDF0); Decrease.
	static void State_506CB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x7c) != 0)
			thread->StoreMethodInformation(&Handler_506750, -1, &Handler_504D80, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5072C0: when params[0x7C]
	//  set, StoreMethodInformation(Handler_506D60,
	//  -1, Handler_504FD0, node, GSA[142])
	//  (@0x48CDF0); Decrease.
	static void State_5072C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x7c) != 0)
			thread->StoreMethodInformation(&Handler_506D60, -1, &Handler_504FD0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x507370: when params[0x7C]
	//  set, StoreMethodInformation(Handler_505220,
	//  -1, Handler_5053C0, node, GSA[142])
	//  (@0x48CDF0); Decrease.
	static void State_507370(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x7c) != 0)
			thread->StoreMethodInformation(&Handler_505220, -1, &Handler_5053C0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x501360: TriggerScript
	//  (0x46, 0x64, {params[0x0C] params[0x18],
	//  Cache params[0x1FC]}) (@0x86A2B0) on node;
	//  Decrease.
	static void State_501360(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[2];
		buf[0] = ParamWord(ParamNode(node, 0xc), 0x18);
		buf[1] = ParamWord(CacheScriptNode, 0x1fc);
		if (node)
			node->TriggerScript(0x46, 0x64, (const uint8_t*)buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5015C0: TriggerScript
	//  (0x46, 0x64, {params[0x0C] params[0x18],
	//  Cache params[0x1FC]}) (@0x86A2B0) on node;
	//  Decrease. (Identical body to State_501360
	//  for the Handler_5014D0 variant.)
	static void State_5015C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[2];
		buf[0] = ParamWord(ParamNode(node, 0xc), 0x18);
		buf[1] = ParamWord(CacheScriptNode, 0x1fc);
		if (node)
			node->TriggerScript(0x46, 0x64, (const uint8_t*)buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x501B90: TriggerScript
	//  (0x46, 0x64, {params[0x0C] params[0x18],
	//  Cache params[0x1FC]}) (@0x86A2B0) on node;
	//  Decrease. (Identical body to State_501360
	//  for the Handler_50A1E0 variant.)
	static void State_501B90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[2];
		buf[0] = ParamWord(ParamNode(node, 0xc), 0x18);
		buf[1] = ParamWord(CacheScriptNode, 0x1fc);
		if (node)
			node->TriggerScript(0x46, 0x64, (const uint8_t*)buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x502120: marker 0x16 on
	//  node, params[0x84] = *argWords word,
	//  StoreMethodInformation(Handler_501F90, 0,
	//  Handler_501C70, node, GSA[142])
	//  (@0x48CE10); Decrease.
	static void State_502120(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x16);
		SetParamWord(node, 0x84, argWords ? *(const uint32_t*)argWords : 0);
		thread->StoreMethodInformation(&Handler_501F90, 0, &Handler_501C70, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x509640: AnimLayer
	//  SetSpeedMultiplier(local slot 0 float)
	//  (@0x5010A0) on node,
	//  StoreMethodInformation(Handler_5092D0, -1,
	//  Handler_5014D0, node, GSA[142])
	//  (@0x48CDF0); Decrease.
	static void State_509640(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const float slot0f = *reinterpret_cast<const float*>(&thread->CurrentLocalSlot(0));
		if (node)
			static_cast<AnimLayer*>(node)->SetSpeedMultiplier(slot0f);
		thread->StoreMethodInformation(&Handler_5092D0, -1, &Handler_5014D0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x509690: marker 0x1C on
	//  node, params[0x9C] = *argWords word,
	//  StoreMethodInformation(Handler_507430, -1,
	//  Handler_5092D0, node, GSA[142])
	//  (@0x48CDF0); Decrease.
	static void State_509690(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x1c);
		SetParamWord(node, 0x9c, argWords ? *(const uint32_t*)argWords : 0);
		thread->StoreMethodInformation(&Handler_507430, -1, &Handler_5092D0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x50A720: marker 0x1C on
	//  node, params[0x9C] = *argWords word,
	//  StoreMethodInformation(Handler_5061B0, -1,
	//  Handler_5092D0, node, GSA[142])
	//  (@0x48CDF0); Decrease.
	static void State_50A720(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x1c);
		SetParamWord(node, 0x9c, argWords ? *(const uint32_t*)argWords : 0);
		thread->StoreMethodInformation(&Handler_5061B0, -1, &Handler_5092D0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x50A640: send -2 (null)
	//  to params[0x0C] node; no saved ->
	//  StoreMethodInformation(Handler_5011E0, -1,
	//  Handler_508F80, node, GSA[142]);
	//  Decrease.
	static void State_50A640(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript_869E60(ParamNode(node, 0xc), -2, nullptr);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_5011E0, -1, &Handler_508F80, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x506D10: TriggerGlobalScript
	//  0x58B (null) on params[0x14] params[0x58]
	//  node; no saved ->
	//  StoreMethodInformation(Handler_504D80, -1,
	//  Handler_506750, node, GSA[142]); Decrease.
	static void State_506D10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const target = ParamNode(ParamNode(node, 0x14), 0x58);
		if (target)
			target->TriggerGlobalScript(0x58b, nullptr);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_504D80, -1, &Handler_506750, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x507320: TriggerGlobalScript
	//  0x58B (null) on params[0x14] params[0x58]
	//  node; no saved ->
	//  StoreMethodInformation(Handler_504FD0, -1,
	//  Handler_506D60, node, GSA[142]); Decrease.
	static void State_507320(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const target = ParamNode(ParamNode(node, 0x14), 0x58);
		if (target)
			target->TriggerGlobalScript(0x58b, nullptr);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_504FD0, -1, &Handler_506D60, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x505560: TriggerGlobalScript
	//  0x58B (null) on params[0x14] params[0x58]
	//  node; no saved ->
	//  StoreMethodInformation(Handler_5053C0, -1,
	//  Handler_505220, node, GSA[142]); Decrease.
	static void State_505560(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const target = ParamNode(ParamNode(node, 0x14), 0x58);
		if (target)
			target->TriggerGlobalScript(0x58b, nullptr);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_5053C0, -1, &Handler_505220, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x507CD0: params[0x14] !=
	//  Common params[0x84] -> Helper_5059E0
	//  (thread, 0); no saved ->
	//  StoreMethodInformation(Handler_5055B0, -1,
	//  Handler_5061B0, node, GSA[142]); Decrease.
	static void State_507CD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x14) != ParamWord(CommonScriptNode, 0x84))
		{
			Helper_5059E0(thread, 0);
			if (!thread->HasSavedCallStack())
				thread->StoreMethodInformation(&Handler_5055B0, -1, &Handler_5061B0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5012E0: TriggerScript
	//  (0x47, 0x65, {*argWords word, -1})
	//  (@0x86A2B0) on node; no saved ->
	//  AnimLayer SetBlendFinishedEvent(Cache
	//  params[0x208]) (@0x5011A0) on node;
	//  Decrease.
	static void State_5012E0(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[2];
		buf[0] = argWords ? *(const uint32_t*)argWords : 0;
		buf[1] = 0xffffffffu;
		if (node)
			node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
		if (!thread->HasSavedCallStack() && node)
			static_cast<AnimLayer*>(node)->SetBlendFinishedEvent(ParamWord(CacheScriptNode, 0x208));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x505F60: local slot 1 =
	//  params[0x88] params[0x20] word; word set ->
	//  poll prop 0x6C0 (@0x86A6A0) on it and
	//  TriggerGlobalScript 0x4F0 (null) on the
	//  poll-result node; Decrease.
	static void State_505F60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t word20 = ParamWord(ParamNode(node, 0x88), 0x20);
		thread->CurrentLocalSlot(1) = (int)word20;
		if (word20 != 0)
		{
			uint32_t poll6c0 = 0;
			PollWord_86A6A0((Node*)(uintptr_t)word20, 0x6c0, poll6c0);
			Node* const pollNode = (Node*)(uintptr_t)poll6c0;
			if (pollNode)
				pollNode->TriggerGlobalScript(0x4f0, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x504F20: byte at
	//  GetTargetAnimNode (@0x50B490) on params[0x14]
	//  params[0x48] node +0x8C = byte of params[0x0C]
	//  params[0x1C]; bit 10 of table entry at
	//  params[0x0C] params[0x0C] node +0x8C-indexed
	//  +0x90 table (@0x50B3D0 shape) set -> marker
	//  0x14 on node, params[0x7C] = 1; Decrease.
	static void State_504F20(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		Node* const obj48 = ParamNode(node14, 0x48);
		Node* const targetAnim = obj48 ? static_cast<AnimLayer*>(obj48)->GetTargetAnimNode() : nullptr;
		if (targetAnim)
			*(uint8_t*)((char*)targetAnim + 0x8c) = (uint8_t)ParamWord(ParamNode(node, 0xc), 0x1c);
		Node* const nodeC = (Node*)(uintptr_t)ParamWord(node, 0xc);
		Node* const nodeCC = nodeC ? (Node*)(uintptr_t)ParamWord(nodeC, 0xc) : nullptr;
		bool flagBit = false;
		if (nodeCC)
		{
			const int index = (int)(signed char)*((const char*)nodeCC + 0x8c);
			if (index >= 0)
			{
				const uint32_t* const table = *(uint32_t* const*)((const char*)nodeCC + 0x90);
				if (table)
					flagBit = ((table[index] >> 10) & 1u) != 0;
			}
		}
		if (flagBit)
		{
			if (node)
				node->_86B4B0(0x14);
			SetParamWord(node, 0x7c, 1);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x509070: TriggerGlobalScript 0x67
	//  (null) on node; no saved ->
	//  StoreMethodInformation(Handler_508F80, -1,
	//  Handler_508F80, node, GSA[142]); Decrease.
	static void State_509070(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->TriggerGlobalScript(0x67, nullptr);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_508F80, -1, &Handler_508F80, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x505170: write params[0xC] node
	//  params[0x1C] low byte into the target anim node
	//  (params[0x14] params[0x48] node GetTargetAnimNode,
	//  +0x8C); byte >= 0 with anim-info bit 10 set ->
	//  marker 0x14 on node, params[0x7C] = 1; Decrease.
	static void State_505170(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const animLayer14 = ParamNode(node, 0x14);
		AnimLayer* const animLayer = animLayer14 ? dynamic_cast<AnimLayer*>(ParamNode(animLayer14, 0x48)) : nullptr;
		Node* const animInfo = animLayer ? animLayer->GetTargetAnimNode() : nullptr;
		bool flag = false;
		if (animInfo)
		{
			Node* const nodeC = ParamNode(node, 0xc);
			const uint8_t animByte = nodeC ? *(const uint8_t*)((const char*)nodeC->m_Parameters + 0x1c) : 0;
			*(uint8_t*)((char*)animInfo + 0x8c) = animByte;
			Node* const animInfo2 = animLayer->GetTargetAnimNode();
			if (animInfo2)
			{
				const int imgByte = *(const int8_t*)((const char*)animInfo2 + 0x8c);
				if (imgByte >= 0)
				{
					const uint32_t infoWord = NodeWordVal(animInfo2, 0x90);
					const uint32_t word = *(const uint32_t*)(uintptr_t)(infoWord + (uint32_t)imgByte * 4);
					flag = ((word >> 10) & 1) != 0;
				}
			}
		}
		if (flag)
		{
			if (node)
				node->_86B4B0(0x14);
			SetParamWord(node, 0x7c, 1);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5095C0: SetSpeedMultiplier
	//  (local slot 0 float bits) on node; poll prop
	//  0xA7A on params[0x14] params[0x58] node; result
	//  6 -> StoreMethodInformation(Handler_5092D0, -1,
	//  Handler_5061B0, node, GSA[142]), else
	//  Handler_507430; Decrease.
	static void State_5095C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t slotBits = (uint32_t)thread->CurrentLocalSlot(0);
		float slotFloat;
		std::memcpy(&slotFloat, &slotBits, sizeof(slotFloat));
		if (AnimLayer* const anim = node ? dynamic_cast<AnimLayer*>(node) : nullptr)
			anim->SetSpeedMultiplier(slotFloat);
		uint32_t pollA7A = 0;
		PollWord_86A6A0(ParamNode(ParamNode(node, 0x14), 0x58), 0xa7a, pollA7A);
		if (pollA7A == 6)
			thread->StoreMethodInformation(&Handler_5092D0, -1, &Handler_5061B0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		else
			thread->StoreMethodInformation(&Handler_5092D0, -1, &Handler_507430, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: field_60 handler native @0x505A90
	//  (park handler, 2 stack words): state 0 adjusts
	//  stack by 2 then parks (state 1, Sleeping set /
	//  SleepRealTime clear, scene time read, deadline
	//  -1); states 1/2 gate 2 (-1 -> decrement x2 +
	//  pop @0x48E470, 1 stays, else parks); other
	//  states decrement x2 + pop.
	static void Handler_505A90(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popDec = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state == 0)
		{
			thread->AdjustStackSize(2);
		}
		else if (state == 1 || state == 2)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popDec();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			popDec();
			return;
		}
		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: state @0x5065C0: SetSpeedMultiplier
	//  (100.0f) on node; params[0x88] params[0x20] node
	//  present with params[0x28] != -1, or -1 with
	//  local slot 1 set -> TriggerGlobalScript 0x189
	//  (null) on node, else slot 1 = 1; Decrease.
	static void State_5065C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (AnimLayer* const anim = node ? dynamic_cast<AnimLayer*>(node) : nullptr)
			anim->SetSpeedMultiplier(100.0f);
		Node* const node88 = ParamNode(node, 0x88);
		Node* const node20 = ParamNode(node88, 0x20);
		if (!node20)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if ((int32_t)ParamWord(node20, 0x28) != -1 || thread->CurrentLocalSlot(1) != 0)
		{
			if (node)
				node->TriggerGlobalScript(0x189, nullptr);
		}
		else
		{
			thread->CurrentLocalSlot(1) = 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x50A690: markers 0x1D/0x1E/0x1F
	//  on node copying arg words 0..4 to params
	//  [0xA0]/[0xA4]/[0xA8]/[0xAC]/[0xB0]; params
	//  [0x10] != 6 -> StoreMethodInformation
	//  (Handler_508F80, 0, Handler_50A1E0, node,
	//  GSA[142]); Decrease.
	static void State_50A690(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t* const args = argWords ? (const uint32_t*)argWords : nullptr;
		if (node)
			node->_86B4B0(0x1d);
		SetParamWord(node, 0xa0, args ? args[0] : 0);
		if (node)
			node->_86B4B0(0x1e);
		SetParamWord(node, 0xa4, args ? args[1] : 0);
		if (node)
			node->_86B4B0(0x1f);
		SetParamWord(node, 0xa8, args ? args[2] : 0);
		SetParamWord(node, 0xac, args ? args[3] : 0);
		SetParamWord(node, 0xb0, args ? args[4] : 0);
		if (ParamWord(node, 0x10) != 6)
			thread->StoreMethodInformation(&Handler_508F80, 0, &Handler_50A1E0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5091A0: params[0x10] != 6 ->
	//  marker 0x21 on node, params[0xB8] = *argWords,
	//  StoreMethodInformation(Handler_508F80, 0,
	//  Handler_5055B0, node, GSA[142]); Decrease.
	static void State_5091A0(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x10) != 6)
		{
			if (node)
				node->_86B4B0(0x21);
			SetParamWord(node, 0xb8, argWords ? *(const uint32_t*)argWords : 0);
			thread->StoreMethodInformation(&Handler_508F80, 0, &Handler_5055B0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5013B0: TriggerScript
	//  (0x47, 0x65, {params[0xC] params[0x18], -1}) on
	//  node (saved bail); params[0xC] params[0x3C] set
	//  -> SetCrossBlendSpeed(100.0f) on node; *argWords
	//  set -> TriggerScript(0x4A, 0x68, null) on node;
	//  Decrease.
	static void State_5013B0(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const nodeC = ParamNode(node, 0xc);
		uint32_t buf[2] = { ParamWord(nodeC, 0x18), 0xffffffff };
		if (node)
			node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(nodeC, 0x3c) != 0)
		{
			if (AnimLayer* const anim = node ? dynamic_cast<AnimLayer*>(node) : nullptr)
				anim->SetCrossBlendSpeed(100.0f);
		}
		if (argWords && *(const uint32_t*)argWords != 0 && node)
			node->TriggerScript(0x4a, 0x68, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x507B50: params[0x14] params
	//  [0x5C] node marker 0/clear params[0x8] when
	//  params[0x14] != 7, send -14 {0} to params[0x14]
	//  node (saved bail); SetScriptPriority(1) on node,
	//  StoreMethodInformation(Handler_5014D0, -1,
	//  Handler_507430, node, GSA[142]); Decrease.
	static void State_507B50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		if (ParamWord(node14, 0x14) != 7)
		{
			Node* const target = ParamNode(node14, 0x5c);
			uint32_t buf[1] = { 0 };
			if (target)
				target->_86B4B0(0);
			SetParamWord(target, 0x8, 0);
			SendScript_869E60(node14, -14, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		node->SetScriptPriority(1);
		thread->StoreMethodInformation(&Handler_5014D0, -1, &Handler_507430, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x50A4C0: params[0x14] params
	//  [0x5C] node marker 0/clear params[0x8] when
	//  params[0x14] != 7, send -14 {0} to params[0x14]
	//  node (saved bail); SetScriptPriority(1) on node,
	//  StoreMethodInformation(Handler_50A1E0, -1,
	//  Handler_507430, node, GSA[142]); Decrease.
	static void State_50A4C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		if (ParamWord(node14, 0x14) != 7)
		{
			Node* const target = ParamNode(node14, 0x5c);
			uint32_t buf[1] = { 0 };
			if (target)
				target->_86B4B0(0);
			SetParamWord(target, 0x8, 0);
			SendScript_869E60(node14, -14, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		node->SetScriptPriority(1);
		thread->StoreMethodInformation(&Handler_50A1E0, -1, &Handler_507430, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x501610: TriggerScript
	//  (0x47, 0x65, {params[0xC] params[0x18], Cache
	//  params[0x1FC]}) on node (saved bail); params
	//  [0xC] params[0x3C] set -> SetCrossBlendSpeed
	//  (100.0f) on node; *argWords set ->
	//  TriggerScript(0x4A, 0x68, null) on node;
	//  Decrease.
	static void State_501610(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const nodeC = ParamNode(node, 0xc);
		uint32_t buf[2] = { ParamWord(nodeC, 0x18), ParamWord(CacheScriptNode, 0x1fc) };
		if (node)
			node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(nodeC, 0x3c) != 0)
		{
			if (AnimLayer* const anim = node ? dynamic_cast<AnimLayer*>(node) : nullptr)
				anim->SetCrossBlendSpeed(100.0f);
		}
		if (argWords && *(const uint32_t*)argWords != 0 && node)
			node->TriggerScript(0x4a, 0x68, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x501BE0: TriggerScript
	//  (0x47, 0x65, {params[0xC] params[0x18], Cache
	//  params[0x1FC]}) on node (saved bail); params
	//  [0xC] params[0x3C] set -> SetCrossBlendSpeed
	//  (100.0f) on node; *argWords set ->
	//  TriggerScript(0x4A, 0x68, null) on node;
	//  Decrease.
	static void State_501BE0(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const nodeC = ParamNode(node, 0xc);
		uint32_t buf[2] = { ParamWord(nodeC, 0x18), ParamWord(CacheScriptNode, 0x1fc) };
		if (node)
			node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(nodeC, 0x3c) != 0)
		{
			if (AnimLayer* const anim = node ? dynamic_cast<AnimLayer*>(node) : nullptr)
				anim->SetCrossBlendSpeed(100.0f);
		}
		if (argWords && *(const uint32_t*)argWords != 0 && node)
			node->TriggerScript(0x4a, 0x68, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x505B10: pair-clear
	//  (@0x629490, Common current) on params[0x1C]
	//  (marker 4), then on params[0x84] (marker 0x16),
	//  saved-gated between; Decrease.
	static void State_505B10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			uint32_t pair[2] = { 0, ParamWord(node, 0x1c) };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (node)
				node->_86B4B0(4);
			SetParamWord(node, 0x1c, pair[0]);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t pair[2] = { 0, ParamWord(node, 0x84) };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (node)
				node->_86B4B0(0x16);
			SetParamWord(node, 0x84, pair[0]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5060E0: params[0xC] params
	//  [0x1C] signed < 0 -> Decrease; else write its
	//  low byte into the target anim node (params
	//  [0x14] params[0x48] node GetTargetAnimNode,
	//  +0x8C); byte < 0 or anim-info bit 10 clear ->
	//  marker 0x14 on node, params[0x7C] = 0; bit set
	//  -> marker 0x14, params[0x7C] = 1; Decrease.
	static void State_5060E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const nodeC = ParamNode(node, 0xc);
		const int32_t animWord = (int32_t)ParamWord(nodeC, 0x1c);
		if (animWord >= 0)
		{
			Node* const animLayer14 = ParamNode(node, 0x14);
			AnimLayer* const animLayer = animLayer14 ? dynamic_cast<AnimLayer*>(ParamNode(animLayer14, 0x48)) : nullptr;
			Node* const animInfo = animLayer ? animLayer->GetTargetAnimNode() : nullptr;
			int result = 0;
			if (animInfo)
			{
				*(uint8_t*)((char*)animInfo + 0x8c) = (uint8_t)animWord;
				Node* const animInfo2 = animLayer->GetTargetAnimNode();
				if (animInfo2)
				{
					const int imgByte = *(const int8_t*)((const char*)animInfo2 + 0x8c);
					if (imgByte >= 0)
					{
						const uint32_t infoWord = NodeWordVal(animInfo2, 0x90);
						const uint32_t word = *(const uint32_t*)(uintptr_t)(infoWord + (uint32_t)imgByte * 4);
						result = (int)((word >> 10) & 1);
					}
				}
			}
			if (node)
				node->_86B4B0(0x14);
			SetParamWord(node, 0x7c, result != 0 ? 1 : 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x507C90: Helper_5059E0
	//  (thread, 0); no saved ->
	//  StoreMethodInformation(Handler_5055B0, -1,
	//  Handler_5061B0, node, GSA[142]); Decrease.
	static void State_507C90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_5059E0(thread, 0);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_5055B0, -1, &Handler_5061B0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: handler native @0x501230 (jump table
	//  @0x5012A8, states 0..3): state 0
	//  TriggerGlobalScript 0x67 (null) on the callstack
	//  node then gate 1; state 1 gate 1 (-1 pop
	//  @0x48E470, 1 stays, else sleep tail state 2,
	//  -1.0f); states 2/3 gate 3 then pop;
	//  state > 3 pops.
	static void Handler_501230(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		if (state < 0 || state > 3)
		{
			thread->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			if (node)
				node->TriggerGlobalScript(0x67, nullptr);
		}
		if (state == 0 || state == 1)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			thread->SetCurrentStackState(2);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		//  states 2/3
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == 1)
				return;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: state @0x507AB0: send -8 {0} to
	//  params[0x14] params[0x5C] node (saved bail);
	//  params[0x14] != 7 -> that node marker 0/clear
	//  params[0x8], send -14 {0} to params[0x14] node
	//  (saved bail); SetScriptPriority(1) on node,
	//  StoreMethodInformation(Handler_5014D0, -1,
	//  Handler_5061B0, node, GSA[142]); Decrease.
	static void State_507AB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node14, 0x5c), -8, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node14, 0x14) != 7)
		{
			Node* const target = ParamNode(node14, 0x5c);
			uint32_t buf[1] = { 0 };
			if (target)
				target->_86B4B0(0);
			SetParamWord(target, 0x8, 0);
			SendScript_869E60(node14, -14, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		node->SetScriptPriority(1);
		thread->StoreMethodInformation(&Handler_5014D0, -1, &Handler_5061B0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x50A420: send -8 {0} to
	//  params[0x14] params[0x5C] node (saved bail);
	//  params[0x14] != 7 -> that node marker 0/clear
	//  params[0x8], send -14 {0} to params[0x14] node
	//  (saved bail); SetScriptPriority(1) on node,
	//  StoreMethodInformation(Handler_50A1E0, -1,
	//  Handler_5061B0, node, GSA[142]); Decrease.
	static void State_50A420(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node14, 0x5c), -8, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node14, 0x14) != 7)
		{
			Node* const target = ParamNode(node14, 0x5c);
			uint32_t buf[1] = { 0 };
			if (target)
				target->_86B4B0(0);
			SetParamWord(target, 0x8, 0);
			SendScript_869E60(node14, -14, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		node->SetScriptPriority(1);
		thread->StoreMethodInformation(&Handler_50A1E0, -1, &Handler_5061B0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: handler native @0x501AD0 (park
	//  handler): state 0 targets params[0x14] params
	//  [0x5C] node (marker 3), copies params
	//  [0xA8]/[0xAC]/[0xB0] to its params
	//  [0x14]/[0x18]/[0x1C], then parks (state 1,
	//  sleep -1.0f); states 1/2 gate 2 (-1 pop
	//  @0x48E470, 1 stays, else pop); other states
	//  pop.
	static void Handler_501AD0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		if (state == 0)
		{
			Node* const target = ParamNode(ParamNode(node, 0x14), 0x5c);
			if (target)
				target->_86B4B0(3);
			SetParamWord(target, 0x14, ParamWord(node, 0xa8));
			SetParamWord(target, 0x18, ParamWord(node, 0xac));
			SetParamWord(target, 0x1c, ParamWord(node, 0xb0));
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
		thread->PopFromCallstack();
	}

	//  Purpose: state @0x5096E0: send -8 {0} to
	//  params[0x14] params[0x5C] node (saved bail);
	//  params[0x14] != 7 -> that node marker 0/clear
	//  params[0x8], send -14 {0} to params[0x14] node
	//  (saved bail); marker 0x1C on node, params
	//  [0x9C] = *argWords, SetScriptPriority(1) on
	//  node, StoreMethodInformation(Handler_5014D0,
	//  -1, Handler_5092D0, node, GSA[142]); Decrease.
	static void State_5096E0(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node14, 0x5c), -8, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node14, 0x14) != 7)
		{
			Node* const target = ParamNode(node14, 0x5c);
			uint32_t buf[1] = { 0 };
			if (target)
				target->_86B4B0(0);
			SetParamWord(target, 0x8, 0);
			SendScript_869E60(node14, -14, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (node)
			node->_86B4B0(0x1c);
		SetParamWord(node, 0x9c, argWords ? *(const uint32_t*)argWords : 0);
		node->SetScriptPriority(1);
		thread->StoreMethodInformation(&Handler_5014D0, -1, &Handler_5092D0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x50A540: send -8 {0} to
	//  params[0x14] params[0x5C] node (saved bail);
	//  params[0x14] != 7 -> that node marker 0/clear
	//  params[0x8], send -14 {0} to params[0x14] node
	//  (saved bail); marker 0x1C on node, params
	//  [0x9C] = *argWords, SetScriptPriority(1) on
	//  node, StoreMethodInformation(Handler_50A1E0,
	//  -1, Handler_5092D0, node, GSA[142]); Decrease.
	static void State_50A540(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		{
			uint32_t buf[1] = { 0 };
			SendScript_869E60(ParamNode(node14, 0x5c), -8, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(node14, 0x14) != 7)
		{
			Node* const target = ParamNode(node14, 0x5c);
			uint32_t buf[1] = { 0 };
			if (target)
				target->_86B4B0(0);
			SetParamWord(target, 0x8, 0);
			SendScript_869E60(node14, -14, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (node)
			node->_86B4B0(0x1c);
		SetParamWord(node, 0x9c, argWords ? *(const uint32_t*)argWords : 0);
		node->SetScriptPriority(1);
		thread->StoreMethodInformation(&Handler_50A1E0, -1, &Handler_5092D0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: handler native @0x5014D0 (jump table
	//  @0x501588, states 0..3): state 0 marker 1 on
	//  the callstack node, params[0x10] = 5,
	//  TriggerScript(0x47, 0x65, {params[0x60], -1})
	//  then gate 1; state 1 gate 1 (-1 pop
	//  @0x48E470, 1 stays, else sleep tail state 2,
	//  -1.0f); states 2/3 gate 3 then pop;
	//  state > 3 pops.
	static void Handler_5014D0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		if (state < 0 || state > 3)
		{
			thread->PopFromCallstack();
			return;
		}
		if (state == 0)
		{
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0x10, 5);
			uint32_t buf[2] = { ParamWord(node, 0x60), 0xffffffff };
			if (node)
				node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
		}
		if (state == 0 || state == 1)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			thread->SetCurrentStackState(2);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		//  states 2/3
		if (thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == 1)
				return;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: state @0x506640: params[0x88] params
	//  [0x20] node present with params[0x28] == -1 and
	//  params[0x14] != -1 -> marker 2 on params[0x88]
	//  node; type-65 list word at params[0x14]
	//  params[0x10] index params[0x20] params[0x14]
	//  signed > 0 with node word +0x28 bit 2 set ->
	//  SetFlags((word & 0xFFF) - 4) on params[0x20]
	//  node (@0x500BE0); local slot 2 set ->
	//  TriggerGlobalScript 0x189 (null) on node, else
	//  slot 1 = 1; Decrease.
	static void State_506640(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node88 = ParamNode(node, 0x88);
		Node* const node20 = ParamNode(node88, 0x20);
		if (node20 && (int32_t)ParamWord(node20, 0x28) == -1 && (int32_t)ParamWord(node20, 0x14) != -1)
		{
			if (node88)
				node88->_86B4B0(2);
			Node* const target = ParamNode(node88, 0x14);
			const int listIndex = (int32_t)ParamWord(node20, 0x14) * ListElemSizeByType(65);
			const uint32_t listWord1 = ParamWord(target, 0x10);
			const uint32_t listWord2 = listWord1 ? *(const uint32_t*)(uintptr_t)(listWord1 + 4) : 0;
			const uint32_t listBase = listWord2 ? *(const uint32_t*)(uintptr_t)(listWord2 + 4) : 0;
			const int32_t listVal = listBase ? *(const int32_t*)(uintptr_t)(listBase + (uint32_t)listIndex * 4) : 0;
			if (listVal > 0)
			{
				const uint32_t nodeWord28 = NodeWordVal(node20, 0x28);
				if (((nodeWord28 & 0xfff) >> 2 & 1) != 0)
					node20->SetFlags((int)((nodeWord28 & 0xfff) - 4));
			}
			if (thread->CurrentLocalSlot(2) != 0)
			{
				if (node)
					node->TriggerGlobalScript(0x189, nullptr);
			}
			else
			{
				thread->CurrentLocalSlot(1) = 1;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: handler native @0x5011E0 (park
	//  handler): state 0 parks (state 1, sleep
	//  -1.0f); states 1/2 with saved stack gate 2
	//  (1 stays, else pop @0x48E470); other paths
	//  pop.
	static void Handler_5011E0(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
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
		thread->PopFromCallstack();
	}

	//  Purpose: state @0x507910: TriggerScript
	//  (0x47, 0x65, {params[0xC] params[0x18], Cache
	//  params[0x1FC]}) on node (saved bail); params
	//  [0xC] params[0x3C] set -> SetCrossBlendSpeed
	//  (100.0f) on node; SetBlendFinishedEvent(Cache
	//  params[0x208]) on node; *argWords set ->
	//  TriggerScript(0x4A, 0x68, null) on node (saved
	//  bail); write params[0xC] params[0x1C] low byte
	//  into the target anim node (params[0x14]
	//  params[0x48] node GetTargetAnimNode, +0x8C);
	//  byte < 0 or anim-info bit 10 clear -> marker
	//  0x14 on node, params[0x7C] = 0; Decrease.
	static void State_507910(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const nodeC = ParamNode(node, 0xc);
		uint32_t buf[2] = { ParamWord(nodeC, 0x18), ParamWord(CacheScriptNode, 0x1fc) };
		if (node)
			node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(nodeC, 0x3c) != 0)
		{
			if (AnimLayer* const anim = node ? dynamic_cast<AnimLayer*>(node) : nullptr)
				anim->SetCrossBlendSpeed(100.0f);
		}
		if (AnimLayer* const anim = node ? dynamic_cast<AnimLayer*>(node) : nullptr)
			anim->SetBlendFinishedEvent(ParamWord(CacheScriptNode, 0x208));
		if (argWords && *(const uint32_t*)argWords != 0)
		{
			if (node)
				node->TriggerScript(0x4a, 0x68, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		Node* const animLayer14 = ParamNode(node, 0x14);
		AnimLayer* const animLayer = animLayer14 ? dynamic_cast<AnimLayer*>(ParamNode(animLayer14, 0x48)) : nullptr;
		Node* const animInfo = animLayer ? animLayer->GetTargetAnimNode() : nullptr;
		bool doMarker = true;
		if (animInfo)
		{
			const uint8_t animByte = nodeC ? *(const uint8_t*)((const char*)nodeC->m_Parameters + 0x1c) : 0;
			*(uint8_t*)((char*)animInfo + 0x8c) = animByte;
			Node* const animInfo2 = animLayer->GetTargetAnimNode();
			const int imgByte = animInfo2 ? *(const int8_t*)((const char*)animInfo2 + 0x8c) : -1;
			if (imgByte >= 0 && animInfo2)
			{
				const uint32_t infoWord = NodeWordVal(animInfo2, 0x90);
				const uint32_t word = *(const uint32_t*)(uintptr_t)(infoWord + (uint32_t)imgByte * 4);
				doMarker = ((word >> 10) & 1) == 0;
			}
		}
		if (doMarker)
		{
			if (node)
				node->_86B4B0(0x14);
			SetParamWord(node, 0x7c, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x506350 (method 0x683, paired
	//  Handler_5092D0): slot 3 float = 1.0, send -12
	//  {out} to the params[0x0C] node. Out clear and
	//  params[0x9C] > 0: poll prop 0x78 on the
	//  params[0x0C] params[0x18] node twice; second
	//  poll nonzero -> slot 3 = 1.0 / poll, speed =
	//  slot3 / params[0x9C] * slot0 float. Otherwise
	//  speed = slot0 float. SetSpeedMultiplier
	//  (@0x5010A0) on node with that speed, then
	//  TriggerScript (0x46, 0x64, {params[0x0C]
	//  params[0x18], Cache params[0x1FC]}) on node;
	//  Decrease.
	static void State_506350(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		slotF(3) = 1.0f;
		Node* const node0c = ParamNode(node, 0xc);
		uint32_t bufSend[1] = { 0 };
		SendScript_869E60(node0c, -12, bufSend);
		float speedF;
		if (bufSend[0] == 0 && ParamFloat(node, 0x9c) > 0.0f)
		{
			Node* const nodeD = ParamNode(node0c, 0x18);
			float poll1 = 0.0f;
			PollFloat_86A6A0(nodeD, 0x78, poll1);
			if (poll1 != 0.0f)
			{
				float poll2 = 0.0f;
				PollFloat_86A6A0(nodeD, 0x78, poll2);
				slotF(3) = 1.0f / poll2;
			}
			speedF = slotF(3) / ParamFloat(node, 0x9c) * slotF(0);
		}
		else
		{
			speedF = slotF(0);
		}
		if (node)
			static_cast<AnimLayer*>(node)->SetSpeedMultiplier(speedF);
		uint32_t bufTrig[2];
		bufTrig[0] = ParamWord(node0c, 0x18);
		bufTrig[1] = ParamWord(CacheScriptNode, 0x1fc);
		if (node)
			node->TriggerScript(0x46, 0x64, (const uint8_t*)bufTrig);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x505FE0 (method 0x58F, paired
	//  Handler_508F80): selector = *argWords word.
	//  0/1/3: marker 7 on node, params[0x30] =
	//  selector. 2: HasPropertyId (@0x86A130,
	//  {out, Cache params[0xB8]}) on the params[0x1C]
	//  node; marker 7, params[0x30] = 2 when out
	//  set, else 3. Other selectors: no-op.
	//  Decrease on every path.
	static void State_505FE0(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t selector = argWords ? *(const uint32_t*)argWords : 0;
		if (selector == 2)
		{
			Node* const target = ParamNode(node, 0x1c);
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xb8) };
			if (target)
				target->HasPropertyId(ga);
			if (node)
				node->_86B4B0(7);
			SetParamWord(node, 0x30, ga[0] != 0 ? selector : 3);
		}
		else if (selector == 0 || selector == 1 || selector == 3)
		{
			if (node)
				node->_86B4B0(7);
			SetParamWord(node, 0x30, selector);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: handler native @0x508F80 (thread
	//  handler, 2 stack words, jump table @0x509058,
	//  states 0..4): state 0 adjusts 2; when the
	//  params[0x14] node params[0x14] == 7, stores
	//  its params[0x48] word to this node +0xA0
	//  (direct field store), then PushToCallStack
	//  (Handler_5061B0, 0, node, GSA[142]) with
	//  state 1. States 1/2 gate 2 -> frame-wait
	//  state 3; states 3/4 gate 4 -> push tail.
	//  Pop tail: stack -= 2, pop.
	static void Handler_508F80(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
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
		auto frameWaitTail = [&]() {
			thread->SetCurrentStackState(3);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state == 0)
		{
			thread->AdjustStackSize(2);
			Node* const node14 = ParamNode(node, 0x14);
			if (ParamWord(node14, 0x14) == 7 && node)
				*(uint32_t*)((char*)node + 0xa0) = ParamWord(node14, 0x48);
		}
		else if (state == 1 || state == 2)
		{
			if (!gate(2))
				return;
			frameWaitTail();
			return;
		}
		else
		{
			if (!gate(4))
				return;
		}
		thread->SetCurrentStackState(1);
		thread->PushToCallStack(&Handler_5061B0, 0, node, (Scriptbaked*)GlobalScriptsArray[142]);
	}

	//  Purpose: state @0x5078A0 (method 0x683, paired
	//  Handler_507430): TriggerScript (0x46, 0x64,
	//  {params[0x0C] params[0x18], Cache
	//  params[0x1FC]}) (@0x86A2B0) on node; no saved
	//  -> AnimLayer SetBlendFinishedEvent(Cache
	//  params[0x208]) (@0x5011A0) on node; Decrease.
	static void State_5078A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[2];
		buf[0] = ParamWord(ParamNode(node, 0xc), 0x18);
		buf[1] = ParamWord(CacheScriptNode, 0x1fc);
		if (node)
			node->TriggerScript(0x46, 0x64, (const uint8_t*)buf);
		if (!thread->HasSavedCallStack() && node)
			static_cast<AnimLayer*>(node)->SetBlendFinishedEvent(ParamWord(CacheScriptNode, 0x208));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: handler native @0x5061B0 (thread
	//  handler, jump table @0x50630C, states 0..7):
	//  player-parent state 0 runs Helper_5059E0
	//  (thread, 0) under this node. Body: markers
	//  1/0x14 on node, params[0x10]/[0x7C] = 0, sends
	//  -12 {0} / -8 {0} to the params[0x14]
	//  params[0x5C] chain node (gates 3/4, skipped
	//  when chain null), send -6 (null) to the
	//  params[0x0C] node (gate 5), marker 4,
	//  params[0x1C] = 0, state 6 sleep -1.0f.
	//  Gates 1/3/4/5 between segments; state 2 pops
	//  directly; states 6/7 gate 7 then pop.
	static void Handler_5061B0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 7)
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
		Node* hNode14 = nullptr;
		Node* hChain = nullptr;
		uint32_t hBuf[1] = { 0 };
		if (state == 2)
		{
			popTail();
			return;
		}
		if (state == 6 || state == 7)
		{
			if (!thread->HasSavedCallStack())
			{
				popTail();
				return;
			}
			if (!gate(7))
				return;
			popTail();
			return;
		}
		if (state == 0)
		{
			if (ParamWord(node, 0x14) == ParamWord(CommonScriptNode, 0x84))
			{
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = node;
				Helper_5059E0(thread, 0);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			}
			if (!gate(1))
				return;
			goto Body5061;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Body5061;
		}
		if (state == 3)
			goto Gate3Seg5061;
		if (state == 4)
			goto Gate4Seg5061;
		//  state 5
		goto Gate5Seg5061;
	Body5061:
		hNode14 = ParamNode(node, 0x14);
		hChain = ParamNode(hNode14, 0x5c);
		if (node)
			node->_86B4B0(1);
		if (node)
			node->_86B4B0(0x14);
		SetParamWord(node, 0x10, 0);
		SetParamWord(node, 0x7c, 0);
		if (!hChain)
			goto ThirdSend5061;
		hBuf[0] = 0;
		SendScript_869E60(hChain, -12, hBuf);
	Gate3Seg5061:
		if (!gate(3))
			return;
		hNode14 = ParamNode(node, 0x14);
		hChain = ParamNode(hNode14, 0x5c);
		hBuf[0] = 0;
		SendScript_869E60(hChain, -8, hBuf);
	Gate4Seg5061:
		if (!gate(4))
			return;
	ThirdSend5061:
		SendScript_869E60(ParamNode(node, 0xc), -6, nullptr);
	Gate5Seg5061:
		if (!gate(5))
			return;
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x1c, 0);
		thread->SetCurrentStackState(6);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: handler native @0x501F90 (thread
	//  handler, jump table @0x5020FC, states 0..6):
	//  state 0: marker 1 on node, params[0x10] = 9;
	//  chain node (params[0x14] params[0x5C]) set ->
	//  marker 0 on it, its params[8] = 1, send -14
	//  {1} to the params[0x14] node (gate 1). Sends
	//  -12 {0} / -8 {0} to the chain node (gates
	//  2/3), TriggerGlobalScript 0x67 (null) on
	//  node (gate 4), state 5 sleep -1.0f. States
	//  5/6 gate 6 -> sleep tail. Pop: pop only.
	static void Handler_501F90(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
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
		Node* hNode14 = nullptr;
		Node* hChain = nullptr;
		uint32_t hBuf[1] = { 0 };
		if (state == 5 || state == 6)
		{
			if (!gate(6))
				return;
			goto SleepTail501F;
		}
		if (state == 0)
		{
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0x10, 9);
			hNode14 = ParamNode(node, 0x14);
			hChain = ParamNode(hNode14, 0x5c);
			if (!hChain)
				goto TrigSeg501F;
			if (hChain)
				hChain->_86B4B0(0);
			SetParamWord(hChain, 8, 1);
			hBuf[0] = 1;
			SendScript_869E60(hNode14, -14, hBuf);
			if (!gate(1))
				return;
			goto Send12Seg501F;
		}
		if (state == 1)
			goto Gate1Seg501F;
		if (state == 2)
			goto Gate2Seg501F;
		if (state == 3)
			goto Gate3Seg501F;
		//  state 4
		goto Gate4Seg501F;
	Gate1Seg501F:
		if (!gate(1))
			return;
	Send12Seg501F:
		hNode14 = ParamNode(node, 0x14);
		hChain = ParamNode(hNode14, 0x5c);
		hBuf[0] = 0;
		SendScript_869E60(hChain, -12, hBuf);
	Gate2Seg501F:
		if (!gate(2))
			return;
		hNode14 = ParamNode(node, 0x14);
		hChain = ParamNode(hNode14, 0x5c);
		hBuf[0] = 0;
		SendScript_869E60(hChain, -8, hBuf);
	Gate3Seg501F:
		if (!gate(3))
			return;
	TrigSeg501F:
		if (node)
			node->TriggerGlobalScript(0x67, nullptr);
	Gate4Seg501F:
		if (!gate(4))
			return;
	SleepTail501F:
		thread->SetCurrentStackState(5);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: state @0x506470 (method 0x684, paired
	//  Handler_5092D0): like State_506350 (slot 3 =
	//  1.0, send -12 {out} to params[0x0C] node,
	//  poll-based speed or slot0 float,
	//  SetSpeedMultiplier on node), then
	//  TriggerScript (0x47, 0x65, {params[0x0C]
	//  params[0x18], -1}) on node; no saved and
	//  params[0x0C] params[0x3C] set ->
	//  SetCrossBlendSpeed(100.0f) (@0x501140) on
	//  node; *argWords set -> TriggerScript
	//  (0x4A, 0x68, null) on node; Decrease.
	static void State_506470(ScriptThread* thread, void* argWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		slotF(3) = 1.0f;
		Node* const node0c = ParamNode(node, 0xc);
		uint32_t bufSend[1] = { 0 };
		SendScript_869E60(node0c, -12, bufSend);
		float speedF;
		if (bufSend[0] == 0 && ParamFloat(node, 0x9c) > 0.0f)
		{
			Node* const nodeD = ParamNode(node0c, 0x18);
			float poll1 = 0.0f;
			PollFloat_86A6A0(nodeD, 0x78, poll1);
			if (poll1 != 0.0f)
			{
				float poll2 = 0.0f;
				PollFloat_86A6A0(nodeD, 0x78, poll2);
				slotF(3) = 1.0f / poll2;
			}
			speedF = slotF(3) / ParamFloat(node, 0x9c) * slotF(0);
		}
		else
		{
			speedF = slotF(0);
		}
		if (node)
			static_cast<AnimLayer*>(node)->SetSpeedMultiplier(speedF);
		uint32_t bufTrig[2];
		bufTrig[0] = ParamWord(node0c, 0x18);
		bufTrig[1] = 0xffffffffu;
		if (node)
			node->TriggerScript(0x47, 0x65, (const uint8_t*)bufTrig);
		if (!thread->HasSavedCallStack())
		{
			if (ParamWord(node0c, 0x3c) != 0 && node)
				static_cast<AnimLayer*>(node)->SetCrossBlendSpeed(100.0f);
			if (argWords && *(const uint32_t*)argWords != 0 && node)
				node->TriggerScript(0x4a, 0x68, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x501F50 (method 0x5FA, paired
	//  Handler_501C70): TriggerScript (0x47, 0x65,
	//  {params[0x5C], Cache params[0x1FC]})
	//  (@0x86A2B0) on node; Decrease.
	static void State_501F50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[2];
		buf[0] = ParamWord(node, 0x5c);
		buf[1] = ParamWord(CacheScriptNode, 0x1fc);
		if (node)
			node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: handler native @0x5053C0 (thread
	//  handler, jump table @0x50553C, states 0..8):
	//  state 0: marker 1, params[0x10] = 8, send -6
	//  (null) to params[0x0C] node. Helper_5042A0
	//  (thread, {1}) under this node (gate 2).
	//  params[0x14] params[0x14] == 7 ->
	//  Helper_5047D0 (thread, 0), gate 3,
	//  frame-wait state 4; else Helper_5047D0,
	//  gate 6, state 7 sleep 0.2f. States 4/5 gate
	//  5 and 7/8 gate 8 enter the Helper_5042A0
	//  segment; state 6 gates 6. Pop: pop only.
	static void Handler_5053C0(ScriptThread* thread)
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
		auto frameWaitTail = [&]() {
			thread->SetCurrentStackState(4);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto Sleep7Seg5053;
		}
		if (state == 4 || state == 5)
		{
			if (!gate(5))
				return;
			goto HelperSeg5053;
		}
		if (state == 7 || state == 8)
		{
			if (!gate(8))
				return;
			goto HelperSeg5053;
		}
		if (state == 0)
		{
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0x10, 8);
			SendScript_869E60(ParamNode(node, 0xc), -6, nullptr);
			if (!gate(1))
				return;
			goto HelperSeg5053;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto HelperSeg5053;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Check7Seg5053;
		}
		//  state 3
		if (!gate(3))
			return;
		frameWaitTail();
		return;
	HelperSeg5053:
		{
			uint32_t buf5042[1] = { 1 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5042A0(thread, buf5042);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(2))
			return;
	Check7Seg5053:
		if (ParamWord(ParamNode(node, 0x14), 0x14) == 7)
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5047D0(thread, 0);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!gate(3))
				return;
			frameWaitTail();
			return;
		}
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5047D0(thread, 0);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(6))
			return;
	Sleep7Seg5053:
		thread->SetCurrentStackState(7);
		thread->SetSleepTime(0.2f, false);
	}

	//  Purpose: handler native @0x501C70 (thread
	//  handler, jump table @0x501ED0, states 0..4):
	//  state 0: chain node (params[0x14]
	//  params[0x5C]) set -> send -8 {2} to it
	//  (gate 1). Poll prop 6 on the params[0x84]
	//  node, poll prop 5 on its result node,
	//  TriggerGlobalScript 0x2CD (null) on that
	//  result node (gate 2). Repoll 6/5, poll prop
	//  4 vec3 on the second result, marker 3 on
	//  the chain node, chain params[0x14..0x1C] =
	//  {vec0, vec1 - 0.05f, vec2}, frame-wait
	//  state 3. States 3/4 gate 4 -> vec segment.
	//  Pop: pop only.
	static void Handler_501C70(ScriptThread* thread)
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
		auto frameWaitTail = [&]() {
			thread->SetCurrentStackState(3);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		Node* hChain = nullptr;
		uint32_t hOut = 0;
		uint32_t hVec[3] = { 0, 0, 0 };
		if (state == 3 || state == 4)
		{
			if (!gate(4))
				return;
			goto VecSeg501C;
		}
		if (state == 0)
		{
			hChain = ParamNode(ParamNode(node, 0x14), 0x5c);
			if (hChain)
			{
				uint32_t buf8[1] = { 2 };
				SendScript_869E60(hChain, -8, buf8);
				if (!gate(1))
					return;
			}
			goto PollSeg501C;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto PollSeg501C;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto VecSeg501C;
		}
	PollSeg501C:
		{
			uint32_t outA = 0;
			PollWord_869E80(ParamNode(node, 0x84), 6, outA);
			uint32_t outB = 0;
			PollWord_869E80((Node*)(uintptr_t)outA, 5, outB);
			Node* const trigNode = (Node*)(uintptr_t)outB;
			if (trigNode)
				trigNode->TriggerGlobalScript(0x2cd, nullptr);
		}
		if (!gate(2))
			return;
	VecSeg501C:
		hChain = ParamNode(ParamNode(node, 0x14), 0x5c);
		{
			uint32_t outA = 0;
			PollWord_869E80(ParamNode(node, 0x84), 6, outA);
			uint32_t outB = 0;
			PollWord_869E80((Node*)(uintptr_t)outA, 5, outB);
			PollWords_869E80((Node*)(uintptr_t)outB, 4, hVec);
		}
		if (hChain)
			hChain->_86B4B0(3);
		SetParamFloat(hChain, 0x14, *(const float*)&hVec[0]);
		SetParamFloat(hChain, 0x18, *(const float*)&hVec[1] - 0.05f);
		SetParamFloat(hChain, 0x1c, *(const float*)&hVec[2]);
		frameWaitTail();
	}

	//  Purpose: state @0x501F10 (method 0x5FC, paired
	//  Handler_501C70): TriggerScript (0x47, 0x65,
	//  {params[0x58], Cache params[0x1FC]})
	//  (@0x86A2B0) on node; Decrease.
	static void State_501F10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[2];
		buf[0] = ParamWord(node, 0x58);
		buf[1] = ParamWord(CacheScriptNode, 0x1fc);
		if (node)
			node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: handler native @0x504D80 (thread
	//  handler, jump table @0x504EFC, states 0..8):
	//  sibling of Handler_5053C0 with
	//  params[0x10] = 3 in state 0 (marker 1, send
	//  -6 (null) to params[0x0C] node). Helper_5042A0
	//  (thread, {1}) (gate 2); params[0x14]
	//  params[0x14] == 7 -> Helper_5047D0, gate 3,
	//  frame-wait state 4; else Helper_5047D0,
	//  gate 6, state 7 sleep 0.2f. States 4/5 gate
	//  5, 7/8 gate 8 enter the Helper_5042A0
	//  segment. Pop: pop only.
	static void Handler_504D80(ScriptThread* thread)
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
		auto frameWaitTail = [&]() {
			thread->SetCurrentStackState(4);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto Sleep7Seg504D;
		}
		if (state == 4 || state == 5)
		{
			if (!gate(5))
				return;
			goto HelperSeg504D;
		}
		if (state == 7 || state == 8)
		{
			if (!gate(8))
				return;
			goto HelperSeg504D;
		}
		if (state == 0)
		{
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0x10, 3);
			SendScript_869E60(ParamNode(node, 0xc), -6, nullptr);
			if (!gate(1))
				return;
			goto HelperSeg504D;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto HelperSeg504D;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Check7Seg504D;
		}
		//  state 3
		if (!gate(3))
			return;
		frameWaitTail();
		return;
	HelperSeg504D:
		{
			uint32_t buf5042[1] = { 1 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5042A0(thread, buf5042);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(2))
			return;
	Check7Seg504D:
		if (ParamWord(ParamNode(node, 0x14), 0x14) == 7)
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5047D0(thread, 0);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!gate(3))
				return;
			frameWaitTail();
			return;
		}
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5047D0(thread, 0);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(6))
			return;
	Sleep7Seg504D:
		thread->SetCurrentStackState(7);
		thread->SetSleepTime(0.2f, false);
	}

	//  Purpose: handler native @0x501890 (thread
	//  handler, local, jump table @0x501AB0, states
	//  0..6): params[0xA4] node present ->
	//  HasPropertyId (Cache params[0xCC]) on it.
	//  Miss: GetWorldPos on it. Hit + poll prop 0
	//  clear: poll 0x13 on it, poll 0xA2A on that
	//  result, GetWorldPos on that second result.
	//  Hit + poll 0 set: GetWorldPos on it. Marker
	//  3 on the params[0x14] params[0x5C] chain
	//  node, chain params[0x14..0x1C] = world pos.
	//  Gates 1/2/3 follow the three hit/miss
	//  branches. Params[0xA4] null: send -8 {0} to
	//  the chain node (gate 4). All enter state 5
	//  sleep 0.1f. States 5/6 gate 6 -> body.
	//  Pop: pop only.
	static void Handler_501890(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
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
		Node* hChain = nullptr;
		Node* hNodeA4 = nullptr;
		Vector4f hWp;
		if (state == 5 || state == 6)
		{
			if (!gate(6))
				return;
			goto Body5018;
		}
		if (state == 1)
			goto Gate1Seg5018;
		if (state == 2)
			goto Gate2Seg5018;
		if (state == 3)
			goto Gate3Seg5018;
		if (state == 4)
			goto Gate4Seg5018;
	Body5018:
		hNodeA4 = ParamNode(node, 0xa4);
		hChain = ParamNode(ParamNode(node, 0x14), 0x5c);
		if (!hNodeA4)
		{
			uint32_t buf8[1] = { 0 };
			SendScript_869E60(hChain, -8, buf8);
			goto Gate4Seg5018;
		}
		{
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
			hNodeA4->HasPropertyId(ga);
			if (ga[0] == 0)
			{
				if (hNodeA4)
					hNodeA4->GetWorldPos(hWp);
				if (hChain)
					hChain->_86B4B0(3);
				SetParamFloat(hChain, 0x14, hWp.x);
				SetParamFloat(hChain, 0x18, hWp.y);
				SetParamFloat(hChain, 0x1c, hWp.z);
				goto Gate3Seg5018;
			}
		}
		{
			uint32_t poll0 = 0;
			PollWord_869E80(hNodeA4, 0, poll0);
			if (poll0 != 0)
			{
				if (hNodeA4)
					hNodeA4->GetWorldPos(hWp);
				if (hChain)
					hChain->_86B4B0(3);
				SetParamFloat(hChain, 0x14, hWp.x);
				SetParamFloat(hChain, 0x18, hWp.y);
				SetParamFloat(hChain, 0x1c, hWp.z);
				goto Gate2Seg5018;
			}
		}
		{
			uint32_t poll13 = 0;
			PollWord_869E80(hNodeA4, 0x13, poll13);
			uint32_t pollA2A = 0;
			PollWord_86A6A0((Node*)(uintptr_t)poll13, 0xa2a, pollA2A);
			Node* const wpNode = (Node*)(uintptr_t)pollA2A;
			if (wpNode)
				wpNode->GetWorldPos(hWp);
		}
		if (hChain)
			hChain->_86B4B0(3);
		SetParamFloat(hChain, 0x14, hWp.x);
		SetParamFloat(hChain, 0x18, hWp.y);
		SetParamFloat(hChain, 0x1c, hWp.z);
	Gate1Seg5018:
		if (!gate(1))
			return;
		goto SleepTail5018;
	Gate2Seg5018:
		if (!gate(2))
			return;
		goto SleepTail5018;
	Gate3Seg5018:
		if (!gate(3))
			return;
		goto SleepTail5018;
	Gate4Seg5018:
		if (!gate(4))
			return;
	SleepTail5018:
		thread->SetCurrentStackState(5);
		thread->SetSleepTime(0.1f, false);
	}

	//  Purpose: handler native @0x507F50 (thread
	//  handler, local, 3 stack words, jump table
	//  @0x5081A0, states 0..4): state 0 adjusts 3;
	//  chain node (params[0x14] params[0x5C]) set ->
	//  send -8 {2} to it (gate 1). Slots 0..2 =
	//  {Rand_number*10 - 5, Rand_number + 1.5, 0}
	//  (@0x484FA0 on tBuiltin). ConvertToWorldSpace
	//  (@0x88C900) of the slot vec on the params
	//  [0x14] node, marker 3 on the chain node,
	//  chain params[0x14..0x1C] = converted vec
	//  (gate 2). Rand_number < 0.02 re-rolls the
	//  slot vec. Frame-wait state 3. States 3/4
	//  gate 4 -> convert segment. Pop tail:
	//  stack -= 3, pop.
	static void Handler_507F50(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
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
		auto frameWaitTail = [&]() {
			thread->SetCurrentStackState(3);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		Node* hChain = nullptr;
		Node* hNode14 = nullptr;
		if (state == 3 || state == 4)
		{
			if (!gate(4))
				return;
			goto ConvSeg507F;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto RandCheckSeg507F;
		}
		if (state == 0)
		{
			thread->AdjustStackSize(3);
			hNode14 = ParamNode(node, 0x14);
			hChain = ParamNode(hNode14, 0x5c);
			if (hChain)
			{
				uint32_t buf8[1] = { 2 };
				SendScript_869E60(hChain, -8, buf8);
				if (!gate(1))
					return;
			}
			goto RandSeg507F;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto RandSeg507F;
		}
	RandSeg507F:
		{
			float randA = 0.0f;
			float randB = 0.0f;
			if (tBuiltin)
			{
				tBuiltin->Rand_number(&randA);
				tBuiltin->Rand_number(&randB);
			}
			slotF(0) = randA * 10.0f - 5.0f;
			slotF(1) = randB + 1.5f;
			slotF(2) = 0.0f;
		}
	ConvSeg507F:
		hNode14 = ParamNode(node, 0x14);
		hChain = ParamNode(hNode14, 0x5c);
		{
			Vector4f inVec(slotF(0), slotF(1), slotF(2), 0.0f);
			Vector4f outVec;
			if (hNode14)
				hNode14->ConvertToWorldSpace(outVec, inVec);
			if (hChain)
				hChain->_86B4B0(3);
			SetParamFloat(hChain, 0x14, outVec.x);
			SetParamFloat(hChain, 0x18, outVec.y);
			SetParamFloat(hChain, 0x1c, outVec.z);
		}
		if (!gate(2))
			return;
	RandCheckSeg507F:
		{
			float randC = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randC);
			if (randC < 0.02f)
			{
				float randD = 0.0f;
				float randE = 0.0f;
				if (tBuiltin)
				{
					tBuiltin->Rand_number(&randD);
					tBuiltin->Rand_number(&randE);
				}
				slotF(0) = randD * 10.0f - 5.0f;
				slotF(1) = randE + 1.5f;
				slotF(2) = 0.0f;
			}
		}
		frameWaitTail();
	}

	//  Purpose: handler native @0x504FD0 (thread
	//  handler, jump table @0x50514C, states 0..8):
	//  sibling of Handler_5053C0 with
	//  params[0x10] = 4 in state 0 (marker 1, send
	//  -6 (null) to params[0x0C] node). Helper_5042A0
	//  (thread, {1}) (gate 2); params[0x14]
	//  params[0x14] == 7 -> Helper_5047D0, gate 3,
	//  frame-wait state 4; else Helper_5047D0,
	//  gate 6, state 7 sleep 0.2f. States 4/5 gate
	//  5, 7/8 gate 8 enter the Helper_5042A0
	//  segment. Pop: pop only.
	static void Handler_504FD0(ScriptThread* thread)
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
		auto frameWaitTail = [&]() {
			thread->SetCurrentStackState(4);
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto Sleep7Seg504F;
		}
		if (state == 4 || state == 5)
		{
			if (!gate(5))
				return;
			goto HelperSeg504F;
		}
		if (state == 7 || state == 8)
		{
			if (!gate(8))
				return;
			goto HelperSeg504F;
		}
		if (state == 0)
		{
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0x10, 4);
			SendScript_869E60(ParamNode(node, 0xc), -6, nullptr);
			if (!gate(1))
				return;
			goto HelperSeg504F;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto HelperSeg504F;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Check7Seg504F;
		}
		//  state 3
		if (!gate(3))
			return;
		frameWaitTail();
		return;
	HelperSeg504F:
		{
			uint32_t buf5042[1] = { 1 };
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5042A0(thread, buf5042);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(2))
			return;
	Check7Seg504F:
		if (ParamWord(ParamNode(node, 0x14), 0x14) == 7)
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5047D0(thread, 0);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!gate(3))
				return;
			frameWaitTail();
			return;
		}
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5047D0(thread, 0);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
		}
		if (!gate(6))
			return;
	Sleep7Seg504F:
		thread->SetCurrentStackState(7);
		thread->SetSleepTime(0.2f, false);
	}

	//  Purpose: handler native @0x50A1E0 (thread
	//  handler, jump table @0x50A3E0, states
	//  0..12): state 0: SetScriptPriority(2)
	//  (@0x4A0C40) on node; params[0x14]
	//  params[0x14] != 7 -> marker 0 on the chain
	//  node (params[0x14] params[0x5C]), its
	//  params[8] = 1, send -14 {1} to the params
	//  [0x14] node (gate 1). Send -8 {2} to the
	//  chain node (gate 2), then dispatch on
	//  params[0xA0]: 1 -> state 3 push
	//  Handler_507DB0, 2 -> state 5 push
	//  Handler_5097A0, 3 -> state 7 push
	//  Handler_509D60, 4 -> state 9 push
	//  Handler_501890, 5 -> state 11 push
	//  Handler_501AD0 (all PushToCallStack with
	//  GSA[142]); other values pop. States 3/4,
	//  5/6, 7/8, 9/10, 11/12 gate 4/6/8/10/12
	//  then pop. Pop: pop only.
	static void Handler_50A1E0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 12)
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
		Node* hNode14 = nullptr;
		Node* hChain = nullptr;
		if (state >= 3)
		{
			int gateIndex = 12;
			if (state == 3 || state == 4)
				gateIndex = 4;
			else if (state == 5 || state == 6)
				gateIndex = 6;
			else if (state == 7 || state == 8)
				gateIndex = 8;
			else if (state == 9 || state == 10)
				gateIndex = 10;
			if (!gate(gateIndex))
				return;
			popTail();
			return;
		}
		if (state == 0)
		{
			if (node)
				node->SetScriptPriority(2);
			hNode14 = ParamNode(node, 0x14);
			hChain = ParamNode(hNode14, 0x5c);
			if (ParamWord(hNode14, 0x14) != 7)
			{
				if (hChain)
					hChain->_86B4B0(0);
				SetParamWord(hChain, 8, 1);
				uint32_t buf1[1] = { 1 };
				SendScript_869E60(hNode14, -14, buf1);
				if (!gate(1))
					return;
			}
			goto Send8Seg50A1;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Send8Seg50A1;
		}
		//  state 2
		if (!gate(2))
			return;
		goto Dispatch50A1;
	Send8Seg50A1:
		{
			hNode14 = ParamNode(node, 0x14);
			hChain = ParamNode(hNode14, 0x5c);
			uint32_t buf2[1] = { 2 };
			SendScript_869E60(hChain, -8, buf2);
		}
		if (!gate(2))
			return;
	Dispatch50A1:
		switch (ParamWord(node, 0xa0))
		{
		case 1:
			thread->SetCurrentStackState(3);
			thread->PushToCallStack(&Handler_507DB0, 0, node, (Scriptbaked*)GlobalScriptsArray[142]);
			return;
		case 2:
			thread->SetCurrentStackState(5);
			thread->PushToCallStack(&Handler_5097A0, 0, node, (Scriptbaked*)GlobalScriptsArray[142]);
			return;
		case 3:
			thread->SetCurrentStackState(7);
			thread->PushToCallStack(&Handler_509D60, 0, node, (Scriptbaked*)GlobalScriptsArray[142]);
			return;
		case 4:
			thread->SetCurrentStackState(9);
			thread->PushToCallStack(&Handler_501890, 0, node, (Scriptbaked*)GlobalScriptsArray[142]);
			return;
		case 5:
			thread->SetCurrentStackState(11);
			thread->PushToCallStack(&Handler_501AD0, 0, node, (Scriptbaked*)GlobalScriptsArray[142]);
			return;
		default:
			popTail();
			return;
		}
	}

	//  Purpose: state @0x501840 (method 0x313, paired
	//  Handler_5055B0): TriggerScript (0x47, 0x65,
	//  {params[0x70], -1}) (@0x86A2B0) on node; no
	//  saved -> clear Sleeping (bit 24) and
	//  frame-wait deadline -1 on the thread
	//  ([thread+0x34] &= 0xFEFFFFFF,
	//  [thread+0x30] = -1); Decrease.
	static void State_501840(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[2];
		buf[0] = ParamWord(node, 0x70);
		buf[1] = 0xffffffffu;
		if (node)
			node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
		if (!thread->HasSavedCallStack())
			thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x5081F0: marker 0 on the
	//  params[0x14] node params[0x5C] node, its
	//  params[8] = 0, send -14 {0} to the params
	//  [0x14] node; no saved ->
	//  StoreMethodInformation(Handler_501F90, -1,
	//  Handler_5061B0, node, GSA[142]); Decrease.
	static void State_5081F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		Node* const chainNode = ParamNode(node14, 0x5c);
		if (chainNode)
			chainNode->_86B4B0(0);
		SetParamWord(chainNode, 8, 0);
		uint32_t buf[1] = { 0 };
		SendScript_869E60(node14, -14, buf);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_501F90, -1, &Handler_5061B0, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state @0x508260: marker 0 on the
	//  params[0x14] node params[0x5C] node, its
	//  params[8] = 0, send -14 {0} to the params
	//  [0x14] node; no saved ->
	//  StoreMethodInformation(Handler_501F90, -1,
	//  Handler_507430, node, GSA[142]); Decrease.
	static void State_508260(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node14 = ParamNode(node, 0x14);
		Node* const chainNode = ParamNode(node14, 0x5c);
		if (chainNode)
			chainNode->_86B4B0(0);
		SetParamWord(chainNode, 8, 0);
		uint32_t buf[1] = { 0 };
		SendScript_869E60(node14, -14, buf);
		if (!thread->HasSavedCallStack())
			thread->StoreMethodInformation(&Handler_501F90, -1, &Handler_507430, node, (Scriptbaked*)GlobalScriptsArray[142]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: native @0x509D60 (thread handler,
	//  2 stack words, states 0..8): LOD-gated
	//  weapon draw check. State 0 adjusts 2.
	//  GetLod (@501080) < 6 -> Helper_508950
	//  (thread, &slot0). Gate 1: slot0 clear ->
	//  send -8 {0} to params[0x14] node
	//  params[0x5C] node, gate 6, state 7 sleep
	//  1.0f; set -> send -8 {2}, gate 2 arms
	//  slot1 = GetSceneTime() + 2000. Timer:
	//  scene < slot1 -> poll prop 2 vec3 on slot0
	//  node into params[0x5C] node params[0..8]
	//  (marker 3), ConvertFromWorldSpace on it,
	//  normalized dir refl: >= 0.3 -> state 4
	//  sleep 0.1f; else send -8 {0}, gate 3.
	//  States 4/5 gate 5 -> timer; 6 gate 6 ->
	//  sleep tail; 7/8 gate 8 -> LOD path.
	//  Pop tail: stack -= 2, pop.
	static void Handler_509D60(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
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
		Node* const node14 = ParamNode(node, 0x14);
		Node* const chainNode = ParamNode(node14, 0x5c);
		if (state == 0)
			thread->AdjustStackSize(2);
		if (state == 4 || state == 5)
		{
			if (!gate(5))
				return;
			goto LabTimer509;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto SleepTail509;
		}
		if (state == 7 || state == 8)
		{
			if (!gate(8))
				return;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto TimerCheck509;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			thread->CurrentLocalSlot(1) = thread->GetSceneTime() + 2000;
			goto LabTimer509;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Case1Body;
		}
		//  states 0,7,8 fall through to the LOD check
		if (node && node->GetLod() < 6)
		{
			uint32_t buf950[1] = { 0 };
			Helper_508950(thread, buf950);
			thread->CurrentLocalSlot(0) = (int)buf950[0];
		}
		if (state == 1)
			goto Case1Body;
	Case1Body:
		if (thread->CurrentLocalSlot(0) == 0)
		{
			uint32_t buf0[1] = { 0 };
			SendScript_869E60(chainNode, -8, buf0);
			if (!gate(6))
				return;
			goto SleepTail509;
		}
		{
			uint32_t buf2[1] = { 2 };
			SendScript_869E60(chainNode, -8, buf2);
		}
		if (!gate(2))
			return;
		thread->CurrentLocalSlot(1) = thread->GetSceneTime() + 2000;
	LabTimer509:
		if ((uint32_t)thread->GetSceneTime() < (uint32_t)thread->CurrentLocalSlot(1))
		{
			Node* const pollNode = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(0);
			uint32_t pollBuf[3] = {};
			PollWords_869E80(pollNode, 2, pollBuf);
			if (chainNode)
				chainNode->_86B4B0(3);
			SetParamWord(chainNode, 0, pollBuf[0]);
			SetParamWord(chainNode, 4, pollBuf[1]);
			SetParamWord(chainNode, 8, pollBuf[2]);
			Vector4f convIn(ParamFloat(chainNode, 0), ParamFloat(chainNode, 4), ParamFloat(chainNode, 8), 0.0f);
			Vector4f convBuf;
			if (chainNode)
				chainNode->ConvertFromWorldSpace(convBuf, convIn);
			float dx = convBuf.x, dy = convBuf.y, dz = convBuf.z;
			const float len2 = dx * dx + dy * dy + dz * dz;
			if (len2 != 0.0f)
			{
				const float inv = 1.0f / sqrtf(len2);
				dx *= inv;
				dy *= inv;
				dz *= inv;
			}
			if (dz >= 0.3f)
			{
				thread->SetCurrentStackState(4);
				thread->SetSleepTime(0.1f, false);
				return;
			}
			{
				uint32_t buf0[1] = { 0 };
				SendScript_869E60(chainNode, -8, buf0);
			}
			if (!gate(3))
				return;
		}
	TimerCheck509:
		(void)0;
	SleepTail509:
		thread->SetCurrentStackState(7);
		thread->SetSleepTime(1.0f, false);
	}

	//  Purpose: handler native @0x5097A0 (thread
	//  handler, 2 stack words, states 0..0xB):
	//  sibling of Handler_509D60 with rand pick.
	//  State 0 adjusts 2. GetLod (@501080) < 6 ->
	//  Helper_5082D0 (thread, &slot0 float). Gate
	//  1: slot0 clear -> send -8 {0.0f bits} to
	//  params[0x14] node params[0x5C] node, gate
	//  9, state 10 sleep 1.0f. Set -> Trigger
	//  0x602 {2} on params[0x14] node params
	//  [0x58] node, gate 2, Rand_integer (@484F80,
	//  max 3) push buf {rand+8, 1.3f, 0} send -3
	//  to node, gate 3, send -8 {2} to the chain
	//  node, gate 4, slot1 = GetSceneTime() +
	//  2000 (float bits). Timer: elapsed -> state
	//  10 sleep 1.0f; else poll 0x13 on slot0 node,
	//  poll 0xA2A on its result, GetWorldPos on
	//  node into chain params[0x14..1C]... modelled
	//  params[0..8] per asm (marker 3 on chain
	//  node), gate 5, ConvertFromWorldSpace on
	//  chain node normalized: z >= 0.3 -> state 7
	//  sleep 0.1f; else send -8 {0.0f bits},
	//  gate 6 -> sleep tail. States 4/5 gate 5 ->
	//  timer; 6 gate 6 -> sleep tail; 7/8 gate 8
	//  -> timer; 9 gate 9 -> sleep tail; 10/0xB
	//  gate 0xB -> LOD path. Pop: stack -= 2.
	static void Handler_5097A0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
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
		Node* const node14 = ParamNode(node, 0x14);
		Node* const chainNode = ParamNode(node14, 0x5c);
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto SleepTail5097;
		}
		if (state == 4 || state == 5)
		{
			if (!gate(5))
				return;
			goto TimerSeg5097;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto SleepTail5097;
		}
		if (state == 7 || state == 8)
		{
			if (!gate(8))
				return;
			goto TimerSeg5097;
		}
		if (state == 10 || state == 11)
		{
			if (!gate(0xb))
				return;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto Send8Seg5097;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto RandPick;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Case1Body5097;
		}
		//  states 0,10,11 fall through to the LOD check
		if (state == 0)
			thread->AdjustStackSize(2);
		if (node && node->GetLod() < 6)
		{
			float buf950 = 0.0f;
			Helper_5082D0(thread, &buf950);
			slotF(0) = buf950;
		}
	Case1Body5097:
		if (slotF(0) == 0.0f)
		{
			uint32_t bufF[1] = { 0 };
			SendScript_869E60(chainNode, -8, bufF);
			if (!gate(9))
				return;
			goto SleepTail5097;
		}
		{
			uint32_t buf2[1] = { 2 };
			Node* const node58 = ParamNode(node14, 0x58);
			if (node58)
				node58->TriggerGlobalScript(0x602, buf2);
		}
		if (!gate(2))
			return;
	RandPick:
		{
			int randBuf[2] = { 0, 3 };
			if (tBuiltin)
				tBuiltin->Rand_integer(randBuf);
			float bufS[3];
			bufS[0] = (float)(randBuf[0] + 8);
			bufS[1] = 1.3f;
			bufS[2] = 0.0f;
			SendScript_869E60(node, -3, bufS);
		}
		if (!gate(3))
			return;
	Send8Seg5097:
		{
			uint32_t buf2[1] = { 2 };
			SendScript_869E60(chainNode, -8, buf2);
		}
		if (!gate(4))
			return;
		thread->CurrentLocalSlot(1) = thread->GetSceneTime() + 2000;
	TimerSeg5097:
		if ((uint32_t)thread->CurrentLocalSlot(1) <= (uint32_t)thread->GetSceneTime())
			goto SleepTail5097;
		{
			Node* const pollNode = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(0);
			uint32_t poll13 = 0;
			PollWord_869E80(pollNode, 0x13, poll13);
			uint32_t pollA2a = 0;
			PollWord_86A6A0((Node*)(uintptr_t)poll13, 0xa2a, pollA2a);
			Vector4f wp;
			if (node)
				node->GetWorldPos(wp);
			if (chainNode)
				chainNode->_86B4B0(3);
			SetParamFloat(chainNode, 0, wp.x);
			SetParamFloat(chainNode, 4, wp.y);
			SetParamFloat(chainNode, 8, wp.z);
		}
		if (!gate(5))
			return;
		{
			Vector4f convIn(ParamFloat(chainNode, 0), ParamFloat(chainNode, 4), ParamFloat(chainNode, 8), 0.0f);
			Vector4f convBuf;
			if (chainNode)
				chainNode->ConvertFromWorldSpace(convBuf, convIn);
			float dx = convBuf.x, dy = convBuf.y, dz = convBuf.z;
			const float len2 = dx * dx + dy * dy + dz * dz;
			if (len2 != 0.0f)
			{
				const float inv = 1.0f / sqrtf(len2);
				dx *= inv;
				dy *= inv;
				dz *= inv;
			}
			if (dz >= 0.3f)
			{
				thread->SetCurrentStackState(7);
				thread->SetSleepTime(0.1f, false);
				return;
			}
			uint32_t bufF[1] = { 0 };
			SendScript_869E60(chainNode, -8, bufF);
		}
		if (!gate(6))
			return;
	SleepTail5097:
		thread->SetCurrentStackState(10);
		thread->SetSleepTime(1.0f, false);
	}

	//  Purpose: VM-thunk wake call @0x501050
	//  (no-op stub per Lever_Root precedent) is
	//  already modelled in wp06 part; this handler
	//  native @0x5055B0 (thread handler, no stack
	//  adjust, states 0..0xE): state 0 marker 1,
	//  params[0x10] = 5, TriggerScript 0x47/0x65
	//  {params[0x6C], Cache params[0x1FC]} on node
	//  (params[0x14] params[0x14] != 7) else
	//  TriggerScript 0x46/100 {params[0x70], -1}.
	//  Gate 1: params[0xB8] float set -> Helper_
	//  62E110 (Common current, {params[0xB8]}),
	//  gate 2, dispatch 0x45 {3, "l_hand_default",
	//  "L Hand", params[0xB8]} on params[0xB8]
	//  node params[0x50] node, gate 3. LAB57B5:
	//  player params[0x14] == Common84 + params
	//  [0x88] chain + VmCall_501050 + Suspended
	//  bit -> state 8 return. Break tail:
	//  params[0x14] != Common84 -> Rand_integer
	//  send -3 {rand+8, 4.0f, 0} on node, gate 9,
	//  state 10, sleep rand*2+2; else params
	//  [0x14] node params[0x48] node params[0x2C]
	//  set -> Trigger 0x64C on node, gate 0xC.
	//  LAB595E: state 0xD frame-wait. States 2/3
	//  enter at gates 2/3; 4 gate 4 -> state 5
	//  sleep -1.0f; 5/6 gate 6 Trigger 0x602 {5}
	//  on params[0x14] node params[0x58] node;
	//  7 gate 7 -> LAB57B5; 8 break -> tail;
	//  9 gate 9 -> state 10 sleep rand*2+2;
	//  10/0xB gate 0xB -> LAB595E; 0xC gate 0xC ->
	//  LAB595E; 0xD/0xE gate 0xE -> break tail.
	//  Pop tail: plain pop.
	static void Handler_5055B0(ScriptThread* thread)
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
		Node* const parent = ParentNode(node);
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node58 = ParamNode(node, 0x58);
		uint32_t hParamB8 = 0;
		int hRandBuf[2] = {};
		if (state == 9)
		{
			if (!gate(9))
				return;
			goto SleepRandSeg;
		}
		if (state == 10 || state == 11)
		{
			if (!gate(0xb))
				return;
			goto Lab595e;
		}
		if (state == 12)
		{
			if (!gate(0xc))
				return;
			goto Lab595e;
		}
		if (state == 13 || state == 14)
		{
			if (!gate(0xe))
				return;
			goto BreakTail5055;
		}
		if (state == 5 || state == 6)
		{
			if (!gate(6))
				return;
			goto Trigger602Seg;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto Lab57b5;
		}
		if (state == 8)
		{
			goto BreakTail5055;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto SleepNegSeg;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto Buf45Seg;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto Lab57b5;
		}
		if (state == 0)
		{
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0x10, 5);
			if ((int32_t)ParamWord(node14, 0x14) != 7)
			{
				uint32_t bufT[2];
				bufT[0] = ParamWord(node, 0x6c);
				bufT[1] = ParamWord(CacheScriptNode, 0x1fc);
				if (node)
					node->TriggerScript(0x47, 0x65, (const uint8_t*)bufT);
				if (!gate(4))
					return;
				goto SleepNegSeg;
			}
			{
				uint32_t bufT[2];
				bufT[0] = ParamWord(node, 0x70);
				bufT[1] = 0xffffffff;
				if (node)
					node->TriggerScript(0x46, 100, (const uint8_t*)bufT);
			}
		}
		//  state 1 (and fallthrough from state 0)
		if (!gate(1))
			return;
		if (ParamFloat(node, 0xb8) != 0.0f)
		{
			hParamB8 = ParamWord(node, 0xb8);
			{
				const Node* const savedNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, (int*)&hParamB8);
				ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			}
			if (!gate(2))
				return;
		Buf45Seg:
			{
				Node* const nodeB8 = (Node*)(uintptr_t)ParamWord(node, 0xb8);
				Node* const target50 = ParamNode(nodeB8, 0x50);
				uint32_t buf45[4];
				buf45[0] = 3;
				buf45[1] = (uint32_t)(uintptr_t)"l_hand_default";
				buf45[2] = (uint32_t)(uintptr_t)"L Hand";
				buf45[3] = ParamWord(node, 0xb8);
				if (target50)
					target50->_86A250(0x45, buf45);
			}
			if (!gate(3))
				return;
		}
	Lab57b5:
		if ((uint32_t)(uintptr_t)node14 == ParamWord(CommonScriptNode, 0x84))
		{
			Node* const chain88 = (Node*)(uintptr_t)ParamWord(node, 0x88);
			Node* const inner4 = chain88 ? *(Node**)((char*)chain88 + 4) : nullptr;
			if (inner4)
			{
				VmCall_501050(thread);
				if (((*reinterpret_cast<const uint32_t*>((const char*)thread + 0x34) >> 26) & 1) != 0)
				{
					thread->SetCurrentStackState(8);
					return;
				}
			}
		}
		goto BreakTail5055;
	Trigger602Seg:
		{
			uint32_t buf602[1] = { 5 };
			Node* const node58t = ParamNode(node14, 0x58);
			if (node58t)
				node58t->TriggerGlobalScript(0x602, buf602);
		}
		if (!gate(7))
			return;
		goto Lab57b5;
	SleepNegSeg:
		thread->SetCurrentStackState(5);
		thread->SetSleepTime(-1.0f, false);
		return;
	BreakTail5055:
		(void)0;
		if ((uint32_t)(uintptr_t)node14 != ParamWord(CommonScriptNode, 0x84))
		{
			hRandBuf[0] = 0;
			hRandBuf[1] = 3;
			if (tBuiltin)
				tBuiltin->Rand_integer(hRandBuf);
			uint32_t bufS[3];
			bufS[0] = (uint32_t)(hRandBuf[0] + 8);
			bufS[1] = 0x40800000;
			bufS[2] = 0;
			SendScript_869E60(node, -3, bufS);
			if (!gate(9))
				return;
		SleepRandSeg:
			{
				float randF = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&randF);
				thread->SetCurrentStackState(10);
				thread->SetSleepTime(randF * 2.0f + 2.0f, false);
			}
			return;
		}
		{
			Node* const node48 = ParamNode(node14, 0x48);
			if (ParamWord(node48, 0x2c) != 0)
			{
				if (node)
					node->TriggerGlobalScript(0x64c, nullptr);
				if (!gate(0xc))
					return;
			}
		}
	Lab595e:
		thread->SetCurrentStackState(0xd);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Purpose: handler native @0x506D60 (thread
	//  handler, 2 stack words, states 0..0xD):
	//  weapon hold/aim follow handler. State 0
	//  adjusts 2, slot0 = params[0x10] == 4,
	//  marker 1, params[0x10] = 2, send -6 (null)
	//  to params[0xC] node. Gate 1: slot0 clear ->
	//  marker 0x14, params[0x7C] = 0. Break paths
	//  run Helper_5042A0 (thread, {1}). Gate 3:
	//  params[0xC] params[0x1C] >= 0 -> byte copy
	//  into params[0xC]+0xC struct +0x8C,
	//  ActionAnimInfoListAimHighLow (@50B3F0) ->
	//  GetWorldPos on params[0x14] node params
	//  [0x50] node, slot1 = squared distance to
	//  params[0x34..3C]. Gate 4: params[0x14]
	//  params[0x14] != 7 range checks vs params
	//  [0x98]/[0x94] and params[0x88] params
	//  [0x3C] -> send -57/-54 (null) to params
	//  [0x88] node (gates 6/5); slot1 <= params
	//  [0x90] -> StoreMethodInformation(self, -1,
	//  Handler_506750, node, GSA[142]) gate 7.
	//  Params[0x14] params[0x14] != 7 ->
	//  Helper_5047D0, gate 0xB, state 0xC sleep
	//  0.2f; else Helper_5047D0 gate 8 -> state 9
	//  frame-wait. States 2/default pop; 9/10
	//  gate 10 -> Helper_5042A0 path; 0xC/0xD gate
	//  0xD -> Helper_5042A0 path. Pop tail:
	//  stack -= 2, pop.
	static void Handler_506D60(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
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
		Node* const node0c = ParamNode(node, 0xc);
		Node* const node14 = ParamNode(node, 0x14);
		Node* const node88 = ParamNode(node, 0x88);
		float hP98 = 0.0f, hP94 = 0.0f;
		float hSlot1f = 0.0f;
		uint32_t hP88flag = 0;
		const Node* hSavedNode2 = nullptr;
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		if (state == 2)
		{
			popTail();
			return;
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
			goto AfterGate5;
		}
		if (state == 6)
		{
			if (!gate(6))
				return;
			goto StoreCheck506D;
		}
		if (state == 7)
		{
			if (!gate(7))
				return;
			goto StoreCheck506D;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto FrameWait9;
		}
		if (state == 11)
		{
			if (!gate(0xb))
				return;
			thread->SetCurrentStackState(0xc);
			thread->SetSleepTime(0.2f, false);
			return;
		}
		if (state == 9 || state == 10)
		{
			if (!gate(10))
				return;
			goto Helper5042A0Seg;
		}
		if (state == 12 || state == 13)
		{
			if (!gate(0xd))
				return;
			goto Helper5042A0Seg;
		}
		if (state == 0)
		{
			thread->AdjustStackSize(2);
			thread->CurrentLocalSlot(0) = 0;
			if (ParamWord(node, 0x10) == 4)
				thread->CurrentLocalSlot(0) = 1;
			if (node)
				node->_86B4B0(1);
			SetParamWord(node, 0x10, 2);
			SendScript_869E60(node0c, -6, nullptr);
		}
		if (state == 0 || state == 1)
		{
			if (!gate(1))
				return;
			if (thread->CurrentLocalSlot(0) == 0)
			{
				if (node)
					node->_86B4B0(0x14);
				SetParamWord(node, 0x7c, 0);
			}
		}
	Helper5042A0Seg:
		{
			uint32_t buf5042[1] = { 1 };
			Helper_5042A0(thread, buf5042);
		}
		if (!gate(3))
			return;
	Case3Body:
		if ((int32_t)ParamWord(node0c, 0x1c) >= 0)
		{
			uint32_t* const innerStruct = (uint32_t*)(uintptr_t)StructWord(ParamWord(node0c, 0x18), 0xc);
			if (innerStruct)
				*(uint8_t*)((char*)innerStruct + 0x8c) = (uint8_t)ParamWord(node0c, 0x1c);
			const char* const animSlot = (const char*)(uintptr_t)StructWord(ParamWord(node0c, 0x18), 0xc);
			bool aimHighLow = false;
			if (animSlot)
			{
				const int8_t aimIdx = *(const int8_t*)(animSlot + 0x8c);
				if (aimIdx >= 0)
				{
					const uint32_t* const aimTable = *(const uint32_t* const*)(animSlot + 0x90);
					aimHighLow = aimTable && ((aimTable[aimIdx] >> 11) & 1) != 0;
				}
			}
			if (aimHighLow)
			{
				Vector4f wp;
				Node* const node1450 = ParamNode(node14, 0x50);
				if (node1450)
					node1450->GetWorldPos(wp);
				const float dx = wp.x - ParamFloat(node, 0x34);
				const float dy = wp.y - ParamFloat(node, 0x38);
				const float dz = wp.z - ParamFloat(node, 0x3c);
				thread->CurrentLocalSlot(1) = (int)(dz * dz + dy * dy + dx * dx);
			}
		}
		if (!gate(4))
			return;
	Case4Body:
		if ((int32_t)ParamWord(node14, 0x14) != 7)
		{
			hSlot1f = slotF(1);
			hP98 = ParamFloat(node, 0x98);
			hP94 = ParamFloat(node, 0x94);
			hP88flag = ParamWord(node88, 0x3c);
			if (hP98 < hSlot1f || hP98 == hSlot1f || hP88flag != 0)
			{
				if (hP94 <= hSlot1f && hSlot1f != hP94 && hP88flag != 0)
				{
					SendScript_869E60(node88, -57, nullptr);
					if (!gate(6))
						return;
				}
			}
			else
			{
				SendScript_869E60(node88, -54, nullptr);
				if (!gate(5))
					return;
			AfterGate5:
				goto StoreCheck506D;
			}
		}
	StoreCheck506D:
		if (slotF(1) <= ParamFloat(node, 0x90) && ParamFloat(node, 0x90) != slotF(1))
		{
			thread->StoreMethodInformation(&Handler_506D60, -1, &Handler_506750, node, (Scriptbaked*)GlobalScriptsArray[142]);
			if (!gate(7))
				return;
		}
		if ((int32_t)ParamWord(node14, 0x14) != 7)
		{
			const Node* const savedNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = node;
			Helper_5047D0(thread, 0);
			ScriptThread::CurrentScriptNode = const_cast<Node*>(savedNode);
			if (!gate(0xb))
				return;
			thread->SetCurrentStackState(0xc);
			thread->SetSleepTime(0.2f, false);
			return;
		}
		hSavedNode2 = ScriptThread::CurrentScriptNode;
		ScriptThread::CurrentScriptNode = node;
		Helper_5047D0(thread, 0);
		ScriptThread::CurrentScriptNode = const_cast<Node*>(hSavedNode2);
		if (!gate(8))
			return;
	FrameWait9:
		thread->SetCurrentStackState(9);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_action_ctrl", "Node", false, true);
		
		inst->AddMember(0x1516, nullptr, 0);
		inst->AddMember(0xbce, nullptr, 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0x126c, (char*)"false", 0);
		inst->AddMember(0x126d, nullptr, 0);
		inst->AddMember(0x15d7, nullptr, 0);
		inst->AddMember(0x126b, nullptr, 0);
		inst->AddMember(0x1154, nullptr, 0);
		inst->AddMember(0x169b, nullptr, 0);
		inst->AddMember(0x169c, nullptr, 0);
		inst->AddMember(0x16b5, nullptr, 0);
		inst->AddMember(0x550, nullptr, 0);
		inst->AddMember(0x551, nullptr, 0);
		inst->AddMember(0x16b6, nullptr, 0);
		inst->AddMember(0x16b7, nullptr, 0);
		inst->AddMember(0x16b8, nullptr, 0);
		inst->AddMember(0x16b9, nullptr, 0);
		inst->AddMember(0x16ba, nullptr, 0);
		inst->AddMember(0x16bb, nullptr, 0);
		inst->AddMember(0x16bc, nullptr, 0);
		inst->AddMember(0x115c, nullptr, 0);
		inst->AddMember(0x16bd, (char*)"false", 0);
		inst->AddMember(0x16be, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		inst->AddMember(0x1515, nullptr, 0);
		inst->AddMember(0x1514, nullptr, 0);
		inst->AddMember(0xaef, nullptr, 0);
		inst->AddMember(0xaf1, nullptr, 0);
		inst->AddMember(0x1236, (char*)"0.000000", 0);
		inst->AddMember(0x16bf, nullptr, 0);
		inst->AddMember(0x16c0, nullptr, 0);
		inst->AddMember(0x16c1, nullptr, 0);
		inst->AddMember(0x16c2, (char*)"false", 0);
		inst->AddMember(0x15fb, nullptr, 0);
		
		//  Native ctor 0x50a770: field_60 0x505a90, 87 methods, 37 locals (claim verified).
		inst->SetField60(&Handler_505A90);
		inst->AddMethod(0x11e, &Handler_5011E0, &State_50A640);
		inst->AddMethod(0x11e, &Handler_508F80, &State_509070);
		inst->AddMethod(0x11f, &Handler_508F80, &State_5090B0);
		inst->AddMethod(0x13a, &Handler_505A90, &State_505BC0);
		inst->AddMethod(0x13b, &Handler_505A90, &State_505F10);
		inst->AddMethod(0x13c, &Handler_505A90, &State_505B10);
		inst->AddMethod(0x189, &Handler_5092D0, &State_5095C0);
		inst->AddMethod(0x1d6, &Handler_505A90, &State_505BA0);
		inst->AddMethod(0x250, &Handler_508F80, &State_505FC0);
		inst->AddMethod(0x2be, &Handler_505A90, &State_50A600);
		inst->AddMethod(0x2fb, &Handler_508F80, &State_5090E0);
		inst->AddMethod(0x2fb, &Handler_5092D0, &State_509640);
		inst->AddMethod(0x313, &Handler_5092D0, &State_506640);
		inst->AddMethod(0x313, &Handler_504D80, &State_506D10);
		inst->AddMethod(0x313, &Handler_504FD0, &State_507320);
		inst->AddMethod(0x313, &Handler_5053C0, &State_505560);
		inst->AddMethod(0x313, &Handler_5016A0, &State_507BD0);
		inst->AddMethod(0x313, &Handler_501770, &State_507C30);
		inst->AddMethod(0x313, &Handler_5055B0, &State_501840);
		inst->AddMethod(0x313, &Handler_501C70, &State_501EF0);
		inst->AddMethod(0x410, &Handler_507430, &State_507A20);
		inst->AddMethod(0x410, &Handler_5014D0, &State_507AB0);
		inst->AddMethod(0x410, &Handler_5016A0, &State_507C00);
		inst->AddMethod(0x410, &Handler_501770, &State_507C60);
		inst->AddMethod(0x410, &Handler_5055B0, &State_507CD0);
		inst->AddMethod(0x410, &Handler_50A1E0, &State_50A420);
		inst->AddMethod(0x410, &Handler_501F90, &State_5081F0);
		inst->AddMethod(0x416, &Handler_508F80, &State_505F40);
		inst->AddMethod(0x420, &Handler_5061B0, &State_509290);
		inst->AddMethod(0x420, &Handler_5014D0, &State_507B50);
		inst->AddMethod(0x420, &Handler_50A1E0, &State_50A4C0);
		inst->AddMethod(0x420, &Handler_501F90, &State_508260);
		inst->AddMethod(0x4ea, &Handler_506750, &State_506CB0);
		inst->AddMethod(0x4ea, &Handler_504D80, &State_504FA0);
		inst->AddMethod(0x4ea, &Handler_506D60, &State_5072C0);
		inst->AddMethod(0x4ea, &Handler_504FD0, &State_5051F0);
		inst->AddMethod(0x4ea, &Handler_505220, &State_507370);
		inst->AddMethod(0x584, &Handler_507430, &State_507A50);
		inst->AddMethod(0x58d, &Handler_5092D0, &State_5065C0);
		inst->AddMethod(0x58e, &Handler_5061B0, &State_50A720);
		inst->AddMethod(0x58e, &Handler_507430, &State_509690);
		inst->AddMethod(0x58e, &Handler_5014D0, &State_5096E0);
		inst->AddMethod(0x58e, &Handler_50A1E0, &State_50A540);
		inst->AddMethod(0x58f, &Handler_508F80, &State_505FE0);
		inst->AddMethod(0x5ad, &Handler_501230, &State_5012C0);
		inst->AddMethod(0x5ad, &Handler_506750, &State_506CF0);
		inst->AddMethod(0x5ad, &Handler_504D80, &State_504F20);
		inst->AddMethod(0x5ad, &Handler_506D60, &State_507300);
		inst->AddMethod(0x5ad, &Handler_504FD0, &State_505170);
		inst->AddMethod(0x5ad, &Handler_505220, &State_501470);
		inst->AddMethod(0x5e5, &Handler_508F80, &State_50A690);
		inst->AddMethod(0x5e6, &Handler_508F80, &State_509120);
		inst->AddMethod(0x5eb, &Handler_508F80, &State_509160);
		inst->AddMethod(0x5ec, &Handler_508F80, &State_5091A0);
		inst->AddMethod(0x5ed, &Handler_5055B0, &State_507D30);
		inst->AddMethod(0x5f4, &Handler_508F80, &State_5091F0);
		inst->AddMethod(0x5f9, &Handler_501F90, &State_502120);
		inst->AddMethod(0x5fa, &Handler_501C70, &State_501F50);
		inst->AddMethod(0x5fc, &Handler_501C70, &State_501F10);
		inst->AddMethod(0x64c, &Handler_5055B0, &State_507C90);
		inst->AddMethod(0x64f, &Handler_508F80, &State_509230);
		inst->AddMethod(0x660, &Handler_508F80, &State_5060E0);
		inst->AddMethod(0x661, &Handler_501230, &State_509260);
		inst->AddMethod(0x662, &Handler_501230, &State_5012E0);
		inst->AddMethod(0x675, &Handler_507430, &State_507A70);
		inst->AddMethod(0x682, &Handler_5061B0, &State_501340);
		inst->AddMethod(0x682, &Handler_5092D0, &State_506330);
		inst->AddMethod(0x682, &Handler_506750, &State_506C70);
		inst->AddMethod(0x682, &Handler_506D60, &State_507280);
		inst->AddMethod(0x682, &Handler_505220, &State_501430);
		inst->AddMethod(0x682, &Handler_5053C0, &State_501490);
		inst->AddMethod(0x682, &Handler_5014D0, &State_5015A0);
		inst->AddMethod(0x682, &Handler_50A1E0, &State_501B70);
		inst->AddMethod(0x683, &Handler_5061B0, &State_501360);
		inst->AddMethod(0x683, &Handler_5092D0, &State_506350);
		inst->AddMethod(0x683, &Handler_507430, &State_5078A0);
		inst->AddMethod(0x683, &Handler_5014D0, &State_5015C0);
		inst->AddMethod(0x683, &Handler_50A1E0, &State_501B90);
		inst->AddMethod(0x684, &Handler_5061B0, &State_5013B0);
		inst->AddMethod(0x684, &Handler_5092D0, &State_506470);
		inst->AddMethod(0x684, &Handler_507430, &State_507910);
		inst->AddMethod(0x684, &Handler_5014D0, &State_501610);
		inst->AddMethod(0x684, &Handler_50A1E0, &State_501BE0);
		inst->AddMethod(0x686, &Handler_508F80, &State_505F60);
		inst->AddMethod(0x687, &Handler_508F80, &State_5060B0);
		inst->AddMethod(0x688, &Handler_508F80, &State_506180);
		inst->AddMethod(0x689, &Handler_501F90, &State_5081C0);
		inst->AddLocal(&Handler_505A90, nullptr);  // type None
		inst->AddLocal(&Handler_505A90, nullptr);  // type None
		inst->AddLocal(&Handler_5011E0, nullptr);  // type 0
		inst->AddLocal(&Handler_508F80, nullptr);  // type None
		inst->AddLocal(&Handler_508F80, nullptr);  // type None
		inst->AddLocal(&Handler_501230, nullptr);  // type 0
		inst->AddLocal(&Handler_5061B0, nullptr);  // type 0
		inst->AddLocal(&Handler_5092D0, nullptr);  // type None
		inst->AddLocal(&Handler_5092D0, nullptr);  // type None
		inst->AddLocal(&Handler_5092D0, nullptr);  // type None
		inst->AddLocal(&Handler_5092D0, nullptr);  // type None
		inst->AddLocal(&Handler_5092D0, nullptr);  // type None
		inst->AddLocal(&Handler_506750, nullptr);  // type None
		inst->AddLocal(&Handler_506750, nullptr);  // type None
		inst->AddLocal(&Handler_504D80, nullptr);  // type 0
		inst->AddLocal(&Handler_506D60, nullptr);  // type None
		inst->AddLocal(&Handler_506D60, nullptr);  // type None
		inst->AddLocal(&Handler_504FD0, nullptr);  // type 0
		inst->AddLocal(&Handler_505220, nullptr);  // type 0
		inst->AddLocal(&Handler_5053C0, nullptr);  // type 0
		inst->AddLocal(&Handler_5073B0, nullptr);  // type None
		inst->AddLocal(&Handler_507430, nullptr);  // type None
		inst->AddLocal(&Handler_5014D0, nullptr);  // type 0
		inst->AddLocal(&Handler_5016A0, nullptr);  // type 0
		inst->AddLocal(&Handler_501770, nullptr);  // type 0
		inst->AddLocal(&Handler_5055B0, nullptr);  // type 0
		inst->AddLocal(&Handler_507DB0, nullptr);  // type None
		inst->AddLocal(&Handler_5097A0, nullptr);  // type None
		inst->AddLocal(&Handler_5097A0, nullptr);  // type None
		inst->AddLocal(&Handler_509D60, nullptr);  // type None
		inst->AddLocal(&Handler_509D60, nullptr);  // type None
		inst->AddLocal(&Handler_501890, nullptr);  // type 0
		inst->AddLocal(&Handler_501AD0, nullptr);  // type 0
		inst->AddLocal(&Handler_50A1E0, nullptr);  // type 0
		inst->AddLocal(&Handler_501C70, nullptr);  // type 0
		inst->AddLocal(&Handler_507F50, nullptr);  // type None
		inst->AddLocal(&Handler_501F90, nullptr);  // type 0
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_action_ctrl::Create();
