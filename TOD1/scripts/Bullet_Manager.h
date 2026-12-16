//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x4AAAF40, Handler_4A6A30 @0x4A6A30 (field_60; methods
//    0xD8/0x13A/0x13C/0x370/0x371), State_4A92F0 @0x4A92F0 (0xD8),
//    State_4A6B90 @0x4A6B90 (0x13A), State_4A6BB0 @0x4A6BB0 (0x13C),
//    State_4A6CC0 @0x4A6CC0 (0x370), State_4A6C80 @0x4A6C80 (0x371),
//    and the shared impact helpers Local_4A66F0 @0x4A66F0,
//    Local_4A77C0 @0x4A77C0, Local_4A8AD0 @0x4A8AD0,
//    Local_4A9180 @0x4A9180, Local_4A6D00 @0x4A6D00,
//    Local_4A7070 @0x4A7070, Local_4A7210 @0x4A7210,
//    Local_4A7620 @0x4A7620 and Local_4A8150 @0x4A8150.
//
//  Bullet manager (parent Bullet): thirteen members (0x373,
//  0x36E, 0x1288..0x1292 with 0x128E default "0") and a
//  seventeen-word frame (slot 5 a GlobalScriptsArray[56] struct,
//  slots 7-9 a vector, slots 10-13 a quaternion, slots 15-16
//  GlobalScriptsArray[68] structs). Method 0xD8 is the bullet
//  impact driver: it remaps the impact type, picks particle /
//  sound / decal entries from the Cache lists, runs the per-type
//  impact helpers, converts the impact point into the sound and
//  particle nodes' spaces, and pushes the traffic-style decal
//  sections. Null guards are port-side (native dereferences
//  directly).
class Bullet_Manager : public Scriptbaked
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
	//  byteOffset (0 when the node has no parameters).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out), out zeroed first.
	static void PollWord_869E80(Node* node, const int propertyId, int& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyId, &out);
	}

	//  Purpose: element word of a list handle: [[list+4]+4] plus
	//  index*elemSize words (Goodie_Default ListElemWord shape).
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
		const int scale = type ? *(const int*)((const char*)type + 0x24) : 0;
		return *(const uint32_t*)(uintptr_t)(base + 4 * index * scale);
	}

	//  Purpose: element count of a list handle: [list+8] / elemSize.
	static int ListCountRaw(const uint32_t listHandle, DataType* type)
	{
		if (!listHandle || listHandle < 0x1000000 || !type)
			return 0;
		const int scale = *(const int*)((const char*)type + 0x24);
		if (scale == 0)
			return 0;
		return (int)*(const int*)(uintptr_t)(listHandle + 8) / scale;
	}

	//  Purpose: profile begin/end pair (@0x484F50/@0x484F60 on
	//  tBuiltin) with the native {name, 2} buffer shape used
	//  throughout State_4A92F0 and Local_4A77C0.
	static void ProfileBegin(const char* name)
	{
		int buf[2] = {(int)(uintptr_t)name, 2};
		if (tBuiltin)
			tBuiltin->ProfileBegin(buf);
	}
	static void ProfileEnd(const char* name)
	{
		int buf[2] = {(int)(uintptr_t)name, 2};
		if (tBuiltin)
			tBuiltin->ProfileEnd(buf);
	}

	//  Purpose: bounded random integer (@0x484F80 Rand_integer on
	//  tBuiltin): buf = {out, max}; returns the out word.
	static int RandInteger(const int maxValue)
	{
		int buf[2] = {0, maxValue};
		if (tBuiltin)
			tBuiltin->Rand_integer(buf);
		return buf[0];
	}

	//  Purpose: impact-type remap @0x62BED0 (cdecl (thread, buf)):
	//  buf[1] is the raw impact type, buf[0] receives the remapped
	//  shelf: 1/8 -> 1, 3 -> 10, 2/10/0 -> 11, 5 -> 4, 6 -> 2,
	//  4 -> 3, 7/9 -> 12, 13 -> 5, 14 -> 6, 15 -> 7, 16 -> 8,
	//  0x11 -> 9, anything else -> 0.
	static void Helper_62BED0(ScriptThread*, int* buf)
	{
		if (!buf)
			return;
		int result = 0;
		switch (buf[1])
		{
		case 1: case 8: result = 1; break;
		case 3: result = 10; break;
		case 2: case 10: case 0: result = 11; break;
		case 5: result = 4; break;
		case 6: result = 2; break;
		case 4: result = 3; break;
		case 7: case 9: result = 12; break;
		case 13: result = 5; break;
		case 14: result = 6; break;
		case 15: result = 7; break;
		case 16: result = 8; break;
		case 0x11: result = 9; break;
		default: result = 0; break;
		}
		buf[0] = result;
	}

	//  Purpose: quaternion-from-direction helper @0x629AD0
	//  (database_decal Helper_629AD0 copy): direction at buf[4..6],
	//  orthonormal basis (Right x dir, Up fallback), matrix rows
	//  (n2, n1, dir) to quaternion at buf[0..3].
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

	//  Purpose: native @0x62E140 flag helper (character_root copy):
	//  set the target node's Disable bit unless target is this
	//  node's params+0x84, params+0x88 is set, or target is null.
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

	//  Purpose: native @0x62E180 flag helper (car_move_ctrl copy):
	//  when pair[0] is set, SetFlags on it with
	//  (flags & 0xFFF) | pair[1].
	static void Helper_62E180(ScriptThread*, int pair[2])
	{
		if (!pair || pair[0] == 0)
			return;
		Node* const target = (Node*)(uintptr_t)(uint32_t)pair[0];
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | (uint32_t)pair[1]));
	}

	//  Purpose: quat normalize (@0x62A550's leaf step,
	//  camera_basic_ai NormalizeQuat copy).
	static void NormalizeQuat(float* q)
	{
		const float inv = 1.0f / sqrtf(q[3] * q[3] + q[2] * q[2] + q[1] * q[1] + q[0] * q[0]);
		q[0] *= inv;
		q[1] *= inv;
		q[2] *= inv;
		q[3] *= inv;
	}

	//  Purpose: quat convention transform + normalize (@0x62A550,
	//  camera_basic_ai Helper_62A550 copy): component permutation
	//  selected by CommonScriptNode params+0x54 (callers set
	//  CurrentScriptNode to Common first, as native does).
	static void Helper_62A550(float* quat)
	{
		const uint32_t flag = ParamWord(CommonScriptNode, 0x54);
		const float q0 = quat[0], q1 = quat[1], q2 = quat[2], q3 = quat[3];
		float out[4];
		if (flag != 0)
		{
			out[0] = q1;
			out[1] = q2;
			out[2] = q3;
			out[3] = q0;
		}
		else
		{
			out[0] = q1;
			out[1] = q0;
			out[2] = q3;
			out[3] = q2;
		}
		NormalizeQuat(out);
		for (int i = 0; i < 4; ++i)
			quat[i] = out[i];
	}

	//  Purpose: vec4 copy from a probe object at +0x70
	//  (@0x496C60, bird_aictrl Helper_496C60 copy).
	static void CopyVec70(const void* src, float* out4)
	{
		if (!src)
		{
			out4[0] = out4[1] = out4[2] = out4[3] = 0.0f;
			return;
		}
		const float* words = reinterpret_cast<const float*>((const char*)src + 0x70);
		for (int i = 0; i < 4; ++i)
			out4[i] = words[i];
	}

	//  Purpose: vec4 copy from a probe object at +0x60
	//  (@0x91CD80 GetContactPos shape).
	static void CopyVec60(const void* src, float* out4)
	{
		if (!src)
		{
			out4[0] = out4[1] = out4[2] = out4[3] = 0.0f;
			return;
		}
		const float* words = reinterpret_cast<const float*>((const char*)src + 0x60);
		for (int i = 0; i < 4; ++i)
			out4[i] = words[i];
	}

	//  Purpose: centred struct buffer allocation for the frame's
	//  GlobalScriptsArray struct locals (native StructType::
	//  ReturnNew @0x87AE70): zeroed heap words, pointer in slot.
	static void StructSlotNew(int& slot, const int globalIndex)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[globalIndex];
		const unsigned int size = (type && type->Size) ? type->Size : 8;
		uint32_t* const buf = new uint32_t[size]();
		slot = (int)(uintptr_t)buf;
	}

	//  Purpose: paired struct slot delete (native StructType::
	//  Delete @0x87AE10): frees the buffer, zeroes the slot.
	static void StructSlotDelete(int& slot)
	{
		delete[] (uint32_t*)(uintptr_t)(uint32_t)slot;
		slot = 0;
	}

	//  Purpose: park handler @0x4A6A30 (field_60; thread handler
	//  for all five methods): state 0 adjusts by 17 words,
	//  ReturnNews slot 5 (GlobalScriptsArray[56]) and slots 15/16
	//  (GlobalScriptsArray[68]), seeds slots 10-13 with the
	//  Builtin Orient words, then parks; states 1/2 gate
	//  PopFromStackAndSetCurrent(2) when a saved callstack ref
	//  exists (-1 releases, 1 returns); any other state releases.
	//  Release Deletes the three struct buffers, drops seventeen
	//  stack words and pops the callstack. Park epilogue: state =
	//  1, Sleeping set / SleepRealTime cleared, scene time read,
	//  sleep until -1.
	static void Handler_4A6A30(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;

		auto release = [&]()
		{
			StructSlotDelete(thread->StackSlotAt(localOffset + 5));
			StructSlotDelete(thread->StackSlotAt(localOffset + 15));
			StructSlotDelete(thread->StackSlotAt(localOffset + 16));
			for (int i = 0; i < 17; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(17);
			StructSlotNew(thread->StackSlotAt(localOffset + 5), 56);
			{
				static const float orientWords[4] = {0.0f, 0.0f, 0.0f, 1.0f};
				for (int i = 0; i < 4; ++i)
					thread->StackSlotAt(localOffset + 10 + (unsigned int)i) =
						(int)*(const uint32_t*)&orientWords[i];
			}
			StructSlotNew(thread->StackSlotAt(localOffset + 15), 68);
			StructSlotNew(thread->StackSlotAt(localOffset + 16), 68);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					release();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			release();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x13C (@0x4A6BB0, objdump):
	//  clears the params+0x14/+0x18/+0x1C node pairs when each node
	//  is tagged for unload (CurrentScriptNode = CommonScriptNode,
	//  ClearNodePairIfTaggedForUnload @0x629490), journalling
	//  4/5/0xA/6 on the current node around them and zeroing
	//  params+0x34 before the last clear; bails to the Decrease
	//  tail on any saved callstack ref.
	static void State_4A6BB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		uint32_t pair[2] = {0, params[0x14 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(4);
		params[0x14 / sizeof(uint32_t)] = pair[0];
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		pair[0] = 0;
		pair[1] = params[0x18 / sizeof(uint32_t)];
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(5);
		params[0x18 / sizeof(uint32_t)] = pair[0];
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0xA);
		params[0x34 / sizeof(uint32_t)] = 0;
		pair[0] = 0;
		pair[1] = params[0x1C / sizeof(uint32_t)];
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(6);
		params[0x1C / sizeof(uint32_t)] = pair[0];

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x370 (@0x4A6CC0, objdump):
	//  when params+0x38 != 0xE, fires script 0x46 on the Cache
	//  params+0x83C node with {that node}; Decrease tail.
	static void State_4A6CC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && node->m_Parameters[0x38 / sizeof(uint32_t)] != 0xE)
		{
			Node* const target = ParamNode(CacheScriptNode, 0x83C);
			int arg = (int)(uintptr_t)target;
			if (target)
				target->TriggerGlobalScript(0x46, &arg);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x371 (@0x4A6C80, objdump):
	//  when params+0x38 != 0xE, fires script 0x46 on the Cache
	//  params+0x840 node with {that node}; Decrease tail.
	static void State_4A6C80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && node->m_Parameters[0x38 / sizeof(uint32_t)] != 0xE)
		{
			Node* const target = ParamNode(CacheScriptNode, 0x840);
			int arg = (int)(uintptr_t)target;
			if (target)
				target->TriggerGlobalScript(0x46, &arg);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: bullet setup helper @0x4A66F0 (cdecl (thread, out);
	//  called by State_4A6B90; objdump + REA): caches properties
	//  0x78/0x1D9 into the raw node words at +0x100/+0x108, seeds
	//  params+0x04 = 8 and params+0x08 from Common params+0x184
	//  (journals 0/1), resolves "BulletSoundEmitter01"/"02" under
	//  this node into params+0x0C/+0x10 (journals 2/3; a missing
	//  emitter or a saved callstack ref returns with *out
	//  untouched / 0), then classifies this node by
	//  HasPropertyId(Cache params+0x12C) and property 0xA9F polls
	//  into params+0x38 (0xD for values {1,2,3,8,9,10,15,16} or no
	//  property, 0xE for {4,5}, else 2; journal 0xB throughout)
	//  and fires script 0x46 on the Cache params+0x83C node.
	static void Local_4A66F0(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		uint32_t prop78 = 0;
		node->GetScriptEntityPropertyValue(0x78, (uint8_t*)&prop78);
		*(uint32_t*)((char*)node + 0x100) = prop78;
		int prop1D9 = 0;
		node->GetScriptEntityPropertyValue(0x1D9, (uint8_t*)&prop1D9);
		*(int*)((char*)node + 0x108) = prop1D9;

		node->_86B4B0(0);
		params[0x04 / sizeof(uint32_t)] = 8;
		const uint32_t common184 = ParamWord(CommonScriptNode, 0x184);
		node->_86B4B0(1);
		params[0x08 / sizeof(uint32_t)] = common184;

		int findArgs[2] = {0, (int)(uintptr_t)"BulletSoundEmitter01"};
		node->FindNode_Impl(findArgs);
		node->_86B4B0(2);
		params[0x0C / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread && thread->HasCallStackRef())
			return;
		if (findArgs[0] == 0)
		{
			if (out)
				*out = 0;
			return;
		}

		findArgs[0] = 0;
		findArgs[1] = (int)(uintptr_t)"BulletSoundEmitter02";
		node->FindNode_Impl(findArgs);
		node->_86B4B0(3);
		params[0x10 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread && thread->HasCallStackRef())
			return;
		if (findArgs[0] == 0)
		{
			if (out)
				*out = 0;
			return;
		}

		int ga[2] = {0, (int)ParamWord(CacheScriptNode, 0x12C)};
		node->HasPropertyId(ga);
		if (ga[0] == 0)
		{
			node->_86B4B0(0xB);
			params[0x38 / sizeof(uint32_t)] = 0xD;
			if (out)
				*out = 1;
			return;
		}

		auto pollA9F = [&]() {
			int v = 0;
			node->GetScriptEntityPropertyValue(0xA9F, (uint8_t*)&v);
			return v;
		};
		const int v1 = pollA9F();
		const bool shelfD = (v1 == 1 || v1 == 2 || v1 == 3 || v1 == 8 || v1 == 9 ||
		                     v1 == 10 || v1 == 15 || v1 == 16);
		if (!shelfD)
		{
			const int v2 = pollA9F();
			if (v2 == 4 || v2 == 5)
			{
				node->_86B4B0(0xB);
				params[0x38 / sizeof(uint32_t)] = 0xE;
				if (out)
					*out = 1;
				return;
			}
			const int v3 = pollA9F();
			if (v3 != 0 && v3 != 6 && v3 != 7)
			{
				node->_86B4B0(0xB);
				params[0x38 / sizeof(uint32_t)] = 2;
				if (out)
					*out = 1;
				return;
			}
			node->_86B4B0(0xB);
			params[0x38 / sizeof(uint32_t)] = 2;
		}
		else
		{
			node->_86B4B0(0xB);
			params[0x38 / sizeof(uint32_t)] = 0xD;
		}

		{
			Node* const target = ParamNode(CacheScriptNode, 0x83C);
			int arg = (int)(uintptr_t)target;
			if (target)
				target->TriggerGlobalScript(0x46, &arg);
		}
		if (thread && !thread->HasCallStackRef() && out)
			*out = 1;
	}

	//  Purpose: paired state for method 0x13A (@0x4A6B90, objdump):
	//  runs Local_4A66F0(thread, &out) with the out word discarded
	//  (native writes it over the thread argument slot); Decrease
	//  tail.
	static void State_4A6B90(ScriptThread* thread, void*)
	{
		int out = 0;
		Local_4A66F0(thread, &out);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: impact-type helper @0x4A7620 (cdecl (thread, buf);
	//  called by State_4A92F0 for poll-0x13 impacts; objdump +
	//  REA): polls property 1 on buf[0]; on 0 selects the
	//  Cache+0x3F0 list element 9 into params+0x14 (journals
	//  0xDC on Cache, 4 on this node) and a Rand(5) + 18 element
	//  from Cache+0x3FC into params+0x1C (journals 0xDF/6); on 1
	//  selects elements 8 (params+0x14) and 3 (params+0x18) and a
	//  Rand(3) + 6 element; any other poll returns early (with a
	//  repoll before the check).
	static void Local_4A7620(ScriptThread*, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		Node* const target = (Node*)(uintptr_t)(uint32_t)buf[0];

		int poll = 0;
		PollWord_869E80(target, 1, poll);
		int index;
		if (poll == 0)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			node->_86B4B0(4);
			params[0x14 / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 9);
			index = RandInteger(5) + 0x12;
		}
		else
		{
			PollWord_869E80(target, 1, poll);
			if (poll != 1)
				return;
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			node->_86B4B0(4);
			params[0x14 / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 8);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			node->_86B4B0(5);
			params[0x18 / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 3);
			index = RandInteger(3) + 6;
		}
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xDF);
		node->_86B4B0(6);
		params[0x1C / sizeof(uint32_t)] =
			ListElemWord(ParamWord(CacheScriptNode, 0x3FC), list65, index);
	}

	//  Purpose: impact-type helper @0x4A7070 (cdecl (thread, buf);
	//  called by State_4A92F0 for poll-6 impacts; objdump + REA):
	//  polls property 1 on buf[0] (6 returns immediately); a repoll
	//  of 3 selects Cache+0x3F0 element 28 into params+0x18
	//  (journals 0xDC on Cache, 5 on this node); always selects
	//  element 6 into params+0x14 (journals 0xDC/4); when
	//  HasPropertyId(Cache+0x12C) misses on buf[0] or property
	//  0xA9F polls 0x10, selects element 163 into params+0x18;
	//  finally Rand(5) + 18 from Cache+0x3FC into params+0x1C
	//  (journals 0xDF/6).
	static void Local_4A7070(ScriptThread*, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		Node* const target = (Node*)(uintptr_t)(uint32_t)buf[0];

		int poll = 0;
		PollWord_869E80(target, 1, poll);
		if (poll == 6)
			return;
		PollWord_869E80(node, 1, poll);
		if (poll == 3)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			node->_86B4B0(5);
			params[0x18 / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 28);
		}
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xDC);
		node->_86B4B0(4);
		params[0x14 / sizeof(uint32_t)] =
			ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 6);

		int ga[2] = {0, (int)ParamWord(CacheScriptNode, 0x12C)};
		if (target)
			target->HasPropertyId(ga);
		int pollA9F = 0;
		if (target)
			target->GetScriptEntityPropertyValue(0xA9F, (uint8_t*)&pollA9F);
		if (ga[0] == 0 || pollA9F == 0x10)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			node->_86B4B0(5);
			params[0x18 / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 163);
		}
		const int index = RandInteger(5) + 0x12;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xDF);
		node->_86B4B0(6);
		params[0x1C / sizeof(uint32_t)] =
			ListElemWord(ParamWord(CacheScriptNode, 0x3FC), list65, index);
	}

	//  Purpose: impact-type helper @0x4A7210 (cdecl (thread, buf);
	//  called by State_4A92F0 for poll-0xA impacts; objdump +
	//  REA): gates on HasPropertyId(Cache+0x128) and property 0x12
	//  == 3 on buf[0]. The miss path selects Rand(6) from
	//  Cache+0x3FC and Cache+0x3F0 elements 2/3 (journals
	//  0xDF/6, 0xDC/4, 0xDC/5), with the 0x12C/0xA9F==0x10 pair
	//  reselecting elements 163/164. The hit path selects element
	//  9 (params+0x14, the 0x12C pair reselecting element 163 into
	//  params+0x18), then property 0x13 == 0x14 picks Rand(2) + 24
	//  from Cache+0x3FC, else Rand(2) == 1 picks Rand(9), else
	//  Rand(5) + 18; each sets params+0x2C = 1 (journal 8).
	static void Local_4A7210(ScriptThread*, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		Node* const target = (Node*)(uintptr_t)(uint32_t)buf[0];

		auto hasCacheWord = [&](Node* n, const uint32_t cacheOff) {
			int ga[2] = {0, (int)ParamWord(CacheScriptNode, cacheOff)};
			if (n)
				n->HasPropertyId(ga);
			return ga[0] != 0;
		};
		auto pollA9F16 = [&]() {
			int v = 0;
			if (target)
				target->GetScriptEntityPropertyValue(0xA9F, (uint8_t*)&v);
			return v == 0x10;
		};

		const bool has128 = hasCacheWord(target, 0x128);
		int poll12 = 0;
		if (has128)
			PollWord_869E80(target, 0x12, poll12);

		if (!has128 || poll12 != 3)
		{
			const int index = RandInteger(6);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDF);
			node->_86B4B0(6);
			params[0x1C / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3FC), list65, index);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			node->_86B4B0(4);
			params[0x14 / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 2);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			node->_86B4B0(5);
			params[0x18 / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 3);
			if (!hasCacheWord(target, 0x12C) || pollA9F16())
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xDC);
				node->_86B4B0(4);
				params[0x14 / sizeof(uint32_t)] =
					ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 163);
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xDC);
				node->_86B4B0(5);
				params[0x18 / sizeof(uint32_t)] =
					ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 164);
			}
			return;
		}

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xDC);
		node->_86B4B0(4);
		params[0x14 / sizeof(uint32_t)] =
			ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 9);
		if (!hasCacheWord(target, 0x12C) || pollA9F16())
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			node->_86B4B0(5);
			params[0x18 / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 163);
		}

		int poll13 = 0;
		PollWord_869E80(target, 0x13, poll13);
		if (poll13 == 0x14)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDF);
			const int index = RandInteger(2) + 0x18;
			node->_86B4B0(6);
			params[0x1C / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3FC), list65, index);
			node->_86B4B0(8);
			params[0x2C / sizeof(uint32_t)] = 1;
			return;
		}
		if (RandInteger(2) == 1)
		{
			const int index = RandInteger(9);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDF);
			node->_86B4B0(6);
			params[0x1C / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3FC), list65, index);
			node->_86B4B0(8);
			params[0x2C / sizeof(uint32_t)] = 1;
			return;
		}
		{
			const int index = RandInteger(5) + 0x12;
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDF);
			node->_86B4B0(6);
			params[0x1C / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3FC), list65, index);
			node->_86B4B0(8);
			params[0x2C / sizeof(uint32_t)] = 1;
		}
	}

	//  Purpose: impact-type helper @0x4A6D00 (cdecl (thread, buf);
	//  called by State_4A92F0 for poll-1 impacts; objdump + REA):
	//  when buf[0] (remapped type) is 6, the buf[2] node is not
	//  disabled (@0x88C8D0) and its flag word bit 2 is clear, it
	//  Helper_62E140s and Helper_62E180s ({node, 4}) that node
	//  under Common, runs Helper_62A550 on the params+0x3C
	//  quaternion (journal 0xC), ForceLodCalculations it twice,
	//  then selects Cache+0x3F0 element 191 into params+0x14
	//  (journals 0xDC/4) and the nested Cache+0x408 list word into
	//  params+0x1C (journals 0xE2/6). Otherwise it selects
	//  element 9 into params+0x14, the 0x12C/0xA9F==0x10 pair
	//  reselects element 163 into params+0x18, and Rand(2) picks
	//  Rand(5) + 18 (result 1) or Rand(6) from Cache+0x3FC into
	//  params+0x1C. Saved-ref bails return between segments.
	static void Local_4A6D00(ScriptThread* thread, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		Node* const target = (Node*)(uintptr_t)(uint32_t)buf[2];

		bool disabled = false;
		if (target)
			target->IsDisabled(&disabled);
		uint32_t flagWord = 0;
		if (target)
			flagWord = *(const uint32_t*)((const char*)target + 0x28);

		if (buf[0] != 6 || disabled || ((flagWord >> 2) & 1) != 0)
		{
			const int firstRand = RandInteger(2);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			node->_86B4B0(4);
			params[0x14 / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 9);
			int ga[2] = {0, (int)ParamWord(CacheScriptNode, 0x12C)};
			if (target)
				target->HasPropertyId(ga);
			int pollA9F = 0;
			if (target)
				target->GetScriptEntityPropertyValue(0xA9F, (uint8_t*)&pollA9F);
			if (ga[0] == 0 || pollA9F == 0x10)
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xDC);
				node->_86B4B0(5);
				params[0x18 / sizeof(uint32_t)] =
					ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 163);
			}
			int index;
			if (firstRand == 1)
				index = RandInteger(5) + 0x12;
			else
				index = RandInteger(6);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDF);
			node->_86B4B0(6);
			params[0x1C / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3FC), list65, index);
			return;
		}

		{
			int pair[2] = {buf[2], 0};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, pair);
		}
		if (thread && thread->HasCallStackRef())
			return;
		{
			int pair[2] = {buf[2], 4};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(thread, pair);
		}
		if (thread && thread->HasCallStackRef())
			return;
		{
			float quat[4] = {*(const float*)&params[0x3C / sizeof(uint32_t)],
			                 *(const float*)&params[0x40 / sizeof(uint32_t)],
			                 *(const float*)&params[0x44 / sizeof(uint32_t)],
			                 *(const float*)&params[0x48 / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62A550(quat);
			node->_86B4B0(0xC);
			params[0x3C / sizeof(uint32_t)] = *(const uint32_t*)&quat[0];
			params[0x40 / sizeof(uint32_t)] = *(const uint32_t*)&quat[1];
			params[0x44 / sizeof(uint32_t)] = *(const uint32_t*)&quat[2];
			params[0x48 / sizeof(uint32_t)] = *(const uint32_t*)&quat[3];
		}
		if (thread && thread->HasCallStackRef())
			return;
		node->ForceLodCalculation();
		if (thread && thread->HasCallStackRef())
			return;
		node->ForceLodCalculation();
		if (thread && thread->HasCallStackRef())
			return;

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xDC);
		node->_86B4B0(4);
		params[0x14 / sizeof(uint32_t)] =
			ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 191);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xE2);
		node->_86B4B0(6);
		{
			const uint32_t list408 = ParamWord(CacheScriptNode, 0x408);
			const uint32_t mid = list408 ? *(const uint32_t*)(uintptr_t)(list408 + 4) : 0;
			const uint32_t base = mid ? *(const uint32_t*)(uintptr_t)(mid + 4) : 0;
			DataType* const type203 = (DataType*)GlobalScriptsArray[203];
			const int scale203 = type203 ? *(const int*)((const char*)type203 + 0x24) : 0;
			const uint32_t inner = base ? *(const uint32_t*)(uintptr_t)(base + scale203 * 0x34) : 0;
			const uint32_t innerMid = inner ? *(const uint32_t*)(uintptr_t)(inner + 4) : 0;
			params[0x1C / sizeof(uint32_t)] = ListElemWord(innerMid, list65, 2);
		}
	}

	//  Purpose: shared probe-impact helper @0x4A8150 (cdecl
	//  (thread, buf); called by Local_4A9180 and Local_4A8AD0;
	//  objdump + REA): allocates an s_traffic_section buffer on
	//  GlobalScriptsArray[152] (always Deleted on exit). Resolves
	//  the probe object from buf[7], params+0x34, or a fresh
	//  GetSharedProbe (@0x88C790) on this node (firing 0xB8,
	//  SetPos to buf[1..3] + buf[4..6]*2, clearing probe+0xF0,
	//  property 0xF3 = 2.0, and TriggerScript 0x3A/0x3A then
	//  0x44/0xAE on this node). Stamps probe+0xE8 from Common
	//  params+0xBC, probes with TriggerScript 0x47/0xB1 from
	//  buf[1..3] to buf[1..3] + buf[4..6]*4; on a nonzero result
	//  word it journals 9, bumps params+0x30, and when the probe
	//  words at +0xA8 are not 0x12/8 and the flag-bit-1 words at
	//  probe+0x80/+0x84 are clear, sends script -6 with the probe
	//  vec4s (+0x60/+0x70 copies) and fires the decal selection
	//  (TriggerGlobalScript 0x42B < 3 decals, else the
	//  GlobalScriptsArray[146] op-9 push with the 4-cap trim).
	static void Local_4A8150(ScriptThread* thread, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		int structSlot = 0;
		StructSlotNew(structSlot, 152);
		uint32_t* const section = (uint32_t*)(uintptr_t)(uint32_t)structSlot;
		auto bail = [&]() { StructSlotDelete(structSlot); };

		int flag = buf[8];
		void* probe = nullptr;
		if (buf[7] == 0)
		{
			if (params[0x34 / sizeof(uint32_t)] == 0)
			{
				CollisionProbe* probePtr = nullptr;
				node->GetSharedProbe(&probePtr);
				probe = probePtr;
				if (thread && thread->HasCallStackRef())
				{
					bail();
					return;
				}
				node->TriggerGlobalScript(0xB8, nullptr);
				if (thread && thread->HasCallStackRef())
				{
					bail();
					return;
				}
				Vector4f pos(*(const float*)&buf[1] + *(const float*)&buf[4] * 2.0f,
				             *(const float*)&buf[2] + *(const float*)&buf[5] * 2.0f,
				             *(const float*)&buf[3] + *(const float*)&buf[6] * 2.0f, 0.0f);
				node->SetPos(pos);
				if (probe)
					*(uint32_t*)((char*)probe + 0xF0) = 0;
				if (thread && thread->HasCallStackRef())
				{
					bail();
					return;
				}
				{
					const float two = 2.0f;
					node->CallPropertySetter(0xF3, &two);
				}
				{
					int arg = buf[0];
					node->TriggerScript(0x3A, 0x3A, (const uint8_t*)&arg);
				}
				if (thread && thread->HasCallStackRef())
				{
					bail();
					return;
				}
				node->TriggerScript(0x44, 0xAE, nullptr);
				if (thread && thread->HasCallStackRef())
				{
					bail();
					return;
				}
			}
			else
			{
				probe = (void*)(uintptr_t)params[0x34 / sizeof(uint32_t)];
			}
		}
		else
		{
			probe = (void*)(uintptr_t)(uint32_t)buf[7];
		}
		if (!probe)
		{
			bail();
			return;
		}

		*(uint32_t*)((char*)probe + 0xE8) = ParamWord(CommonScriptNode, 0xBC);

		int probeResult = 0;
		if (!thread || !thread->HasCallStackRef())
		{
			int trigBuf[7];
			trigBuf[0] = buf[1];
			trigBuf[1] = buf[2];
			trigBuf[2] = buf[3];
			trigBuf[3] = (int)(*(const float*)&buf[1] + *(const float*)&buf[4] * 4.0f);
			trigBuf[4] = (int)(*(const float*)&buf[2] + *(const float*)&buf[5] * 4.0f);
			trigBuf[5] = (int)(*(const float*)&buf[3] + *(const float*)&buf[6] * 4.0f);
			trigBuf[6] = (int)0xFFC00000;
			node->TriggerScript(0x47, 0xB1, (const uint8_t*)trigBuf);
			probeResult = trigBuf[0];

			if (probeResult != 0)
			{
				node->_86B4B0(9);
				params[0x30 / sizeof(uint32_t)] =
					params[0x30 / sizeof(uint32_t)] + 1;
				const uint32_t wordA8 = *(const uint32_t*)((const char*)probe + 0xA8);
				void* const probeNodeA = (void*)(uintptr_t)*(const uint32_t*)((const char*)probe + 0x80);
				void* const probeNodeB = (void*)(uintptr_t)*(const uint32_t*)((const char*)probe + 0x84);
				const uint32_t flagA = probeNodeA ? *(const uint32_t*)((const char*)probeNodeA + 0x28) : 0;
				const uint32_t flagB = probeNodeB ? *(const uint32_t*)((const char*)probeNodeB + 0x28) : 0;
				if (wordA8 != 0x12 && wordA8 != 8 && ((flagA >> 1) & 1) == 0 && ((flagB >> 1) & 1) == 0)
				{
					float vecNormal[4] = {0.0f, 0.0f, 0.0f, 0.0f};
					float vecPos[4] = {0.0f, 0.0f, 0.0f, 0.0f};
					CopyVec70(probe, vecNormal);
					CopyVec60(probe, vecPos);
					if (vecNormal[1] > 0.5f)
						flag = 5;
					float vecPos2[4] = {0.0f, 0.0f, 0.0f, 0.0f};
					CopyVec60(probe, vecPos2);
					{
						int sendBuf[10];
						sendBuf[0] = *(const int*)&vecPos2[0];
						sendBuf[1] = *(const int*)&vecPos2[1];
						sendBuf[2] = *(const int*)&vecPos2[2];
						sendBuf[3] = *(const int*)&vecNormal[0];
						sendBuf[4] = *(const int*)&vecNormal[1];
						sendBuf[5] = *(const int*)&vecNormal[2];
						sendBuf[6] = flag;
						sendBuf[7] = 0x3F333333;
						sendBuf[8] = (int)(uintptr_t)probe;
						sendBuf[9] = 0;
						Node* const sendTarget = (Node*)(uintptr_t)params[0x3C / sizeof(uint32_t)];
						if (sendTarget && sendTarget->m_ScriptEntity && sendTarget->m_ScriptEntity->Script)
							sendTarget->m_ScriptEntity->Script->_48A7E0(sendTarget, -6, sendBuf);
					}
					if (!thread || !thread->HasCallStackRef())
					{
						if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0xC0) < 3)
						{
							Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
							if (cache254)
								cache254->_86B4B0(0x2B);
							if (cache254 && cache254->m_Parameters)
								cache254->m_Parameters[0xC0 / sizeof(uint32_t)]++;
							if (Node* const list3F4 = ParamNode(CacheScriptNode, 0x3F4))
							{
								list3F4->_86B4B0(0xDD);
								if (ListElemWord((uint32_t)(uintptr_t)list3F4, list65,
								                 (int)params[0x38 / sizeof(uint32_t)]) != 0)
								{
									list3F4->_86B4B0(0xDD);
									float trigBuf2[7] = {vecPos[0], vecPos[1], vecPos[2],
									                     vecNormal[0], vecNormal[1], vecNormal[2], 1.0f};
									node->TriggerGlobalScript(0x42B, trigBuf2);
								}
							}
						}
						else if (section)
						{
							section[0] = *(const uint32_t*)&vecPos[0];
							section[1] = *(const uint32_t*)&vecPos[1];
							section[2] = *(const uint32_t*)&vecPos[2];
							section[3] = *(const uint32_t*)&vecNormal[0];
							section[4] = *(const uint32_t*)&vecNormal[1];
							section[5] = *(const uint32_t*)&vecNormal[2];
							section[6] = params[0x38 / sizeof(uint32_t)];
							Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
							Node* const listC4 = cache254 ? ParamNode(cache254, 0xC4) : nullptr;
							if (listC4)
								listC4->_86B4B0(0x2C);
							{
								int pushBuf[2] = {(int)(uintptr_t)section,
								                  (int)(uintptr_t)listC4};
								DataType* const type146 = (DataType*)GlobalScriptsArray[146];
								if (type146)
									type146->PerformOperation(9, pushBuf);
							}
							if (listC4)
								listC4->_86B4B0(0x2C);
							if (listC4 && ListCountRaw((uint32_t)(uintptr_t)listC4,
							                           (DataType*)GlobalScriptsArray[146]) > 4)
							{
								listC4->_86B4B0(0x2C);
								int clearBuf[2] = {0, (int)(uintptr_t)listC4};
								DataType* const type146 = (DataType*)GlobalScriptsArray[146];
								if (type146)
									type146->PerformOperation(4, clearBuf);
							}
						}
					}
				}
			}
		}
		bail();
	}

	//  Purpose: impact-type helper @0x4A9180 (cdecl (thread, buf);
	//  called by State_4A92F0 for poll-0x10 impacts; objdump +
	//  REA): selects Rand(9) + 9 from Cache+0x3FC into params+0x1C
	//  (journals 0xDF on Cache, 6 on this node); when the
	//  Cache+0x398 node's property 0 polls positive, selects
	//  Cache+0x3F0 element 15 into params+0x14 (journals
	//  0xDC/4), repolls, and when still positive and < 3 with
	//  params+0x30 < 3, reads property 0x9E2 on this node and
	//  runs Local_4A8150 with {buf[0..6], propWord, 5}.
	static void Local_4A9180(ScriptThread* thread, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		const int index = RandInteger(9) + 9;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xDF);
		node->_86B4B0(6);
		params[0x1C / sizeof(uint32_t)] =
			ListElemWord(ParamWord(CacheScriptNode, 0x3FC), list65, index);

		int poll = 0;
		PollWord_869E80(ParamNode(CacheScriptNode, 0x398), 0, poll);
		if (poll > 0)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			node->_86B4B0(4);
			params[0x14 / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 15);
			PollWord_869E80(ParamNode(CacheScriptNode, 0x398), 0, poll);
			if (poll > 1 && (int)params[0x30 / sizeof(uint32_t)] < 3)
			{
				int subBuf[9];
				for (int i = 0; i < 7; ++i)
					subBuf[i] = buf[i];
				int prop9E2 = 0;
				node->GetScriptEntityPropertyValue(0x9E2, (uint8_t*)&prop9E2);
				subBuf[7] = prop9E2;
				subBuf[8] = 5;
				ScriptThread::CurrentScriptNode = node;
				Local_4A8150(thread, subBuf);
			}
		}
	}

	//  Purpose: impact-type helper @0x4A8AD0 (cdecl (thread, buf);
	//  called by State_4A92F0 for poll-0 impacts; objdump + REA):
	//  early-outs when buf[0] is not the Common params+0x84 node,
	//  property 5 polls nonzero, and properties 0x285/0x286 poll
	//  0x17/0x13. Otherwise, when the Cache+0x398 property-0 poll
	//  is positive, it selects the Cache+0x3F0 particle by the
	//  property-1 poll (7 -> element 13, 8 -> keep, else the
	//  0x618/0x619 float compare picks elements 14/15), reselects
	//  element 15 into params+0x18 on the 0x12C/parent-0xA9F pair,
	//  then computes the params+0x20 offset vector from the
	//  property-0x61 poll minus buf[1..3], journals 7 twice, and
	//  on property 0x1293 == 1 selects elements 9/6 and Rand(6)
	//  (params+0x2C = 2 for non-Common buf[0]); else Rand(9) + 9
	//  (params+0x2C = 1) and, when the Cache+0x398 poll exceeds 1
	//  and params+0x30 < 3, runs Local_4A8150 with the
	//  0x698/0x69B property words.
	static void Local_4A8AD0(ScriptThread* thread, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		const uint32_t common84 = ParamWord(CommonScriptNode, 0x84);
		int kind = 0;

		if ((uint32_t)buf[0] != common84)
		{
			int poll5 = 0;
			PollWord_869E80((Node*)(uintptr_t)(uint32_t)buf[0], 5, poll5);
			if (poll5 != 0)
			{
				int prop285 = 0;
				int prop286 = 0;
				((Node*)(uintptr_t)(uint32_t)buf[0])->GetScriptEntityPropertyValue(0x285, (uint8_t*)&prop285);
				((Node*)(uintptr_t)(uint32_t)buf[0])->GetScriptEntityPropertyValue(0x286, (uint8_t*)&prop286);
				if (prop285 == 0x17 && prop286 == 0x13)
					return;
			}
		}

		int poll0 = 0;
		PollWord_869E80(ParamNode(CacheScriptNode, 0x398), 0, poll0);
		if (poll0 >= 1)
		{
			kind = 5;
			float f618 = 0.0f;
			float f619 = 0.0f;
			int dummy = 0;
			node->GetScriptEntityPropertyValue(0x372, (uint8_t*)&dummy);
			node->GetScriptEntityPropertyValue(0x618, (uint8_t*)&f618);
			node->GetScriptEntityPropertyValue(0x372, (uint8_t*)&dummy);
			node->GetScriptEntityPropertyValue(0x619, (uint8_t*)&f619);
			if (f618 < f619 * 0.5f)
				kind = 0xC;

			int poll1 = 0;
			PollWord_869E80((Node*)(uintptr_t)(uint32_t)buf[0], 1, poll1);
			if (poll1 == 7)
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xDC);
				node->_86B4B0(4);
				params[0x14 / sizeof(uint32_t)] =
					ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 13);
			}
			else
			{
				PollWord_869E80((Node*)(uintptr_t)(uint32_t)buf[0], 1, poll1);
				if (poll1 != 8)
				{
					float f618b = 0.0f;
					float f619b = 0.0f;
					node->GetScriptEntityPropertyValue(0x372, (uint8_t*)&dummy);
					node->GetScriptEntityPropertyValue(0x618, (uint8_t*)&f618b);
					node->GetScriptEntityPropertyValue(0x372, (uint8_t*)&dummy);
					node->GetScriptEntityPropertyValue(0x619, (uint8_t*)&f619b);
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0xDC);
					node->_86B4B0(4);
					params[0x14 / sizeof(uint32_t)] = ListElemWord(
						ParamWord(CacheScriptNode, 0x3F0), list65, (f618b < f619b) ? 14 : 15);
				}
			}

			int ga[2] = {0, (int)ParamWord(CacheScriptNode, 0x12C)};
			if (node->m_Parent)
				node->m_Parent->HasPropertyId(ga);
			bool reselect = (ga[0] == 0.0f);
			if (!reselect && node->m_Parent)
			{
				int pollA9F = 0;
				node->m_Parent->GetScriptEntityPropertyValue(0xA9F, (uint8_t*)&pollA9F);
				reselect = (pollA9F == 0x10);
			}
			if (reselect)
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xDC);
				node->_86B4B0(5);
				params[0x18 / sizeof(uint32_t)] =
					ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 15);
			}
		}

		{
			float vec698[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			Node* const buf0Node = (Node*)(uintptr_t)(uint32_t)buf[0];
			if (buf0Node)
				buf0Node->GetScriptEntityPropertyValue(0x698, (uint8_t*)vec698);
			float pollVec[3] = {0.0f, 0.0f, 0.0f};
			{
				Node* const pollNode = (Node*)(uintptr_t)(uint32_t)(*(const uint32_t*)&vec698[0]);
				if (pollNode && pollNode->m_ScriptEntity && pollNode->m_ScriptEntity->Script)
					pollNode->m_ScriptEntity->Script->GetEntityPropertyValue(
						pollNode, 0x61, (int*)pollVec);
			}
			node->_86B4B0(7);
			const float dx = pollVec[0] - *(const float*)&buf[1];
			const float dy = pollVec[1] - *(const float*)&buf[2];
			const float dz = pollVec[2] - *(const float*)&buf[3];
			params[0x20 / sizeof(uint32_t)] = *(const uint32_t*)&dx;
			params[0x24 / sizeof(uint32_t)] = *(const uint32_t*)&dy;
			params[0x28 / sizeof(uint32_t)] = *(const uint32_t*)&dz;
			params[0x24 / sizeof(uint32_t)] = 0;
			node->_86B4B0(7);
		}

		int prop1293 = 0;
		node->GetScriptEntityPropertyValue(0x1293, (uint8_t*)&prop1293);
		if (prop1293 == 1)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			node->_86B4B0(4);
			params[0x14 / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 9);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			node->_86B4B0(5);
			params[0x18 / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, 6);
			const int index = RandInteger(6);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDF);
			node->_86B4B0(6);
			params[0x1C / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3FC), list65, index);
			if ((uint32_t)buf[0] != common84)
			{
				node->_86B4B0(8);
				params[0x2C / sizeof(uint32_t)] = 2;
				return;
			}
		}
		else
		{
			const int index = RandInteger(9) + 9;
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDF);
			node->_86B4B0(6);
			params[0x1C / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3FC), list65, index);
			if ((uint32_t)buf[0] != common84)
			{
				node->_86B4B0(8);
				params[0x2C / sizeof(uint32_t)] = 1;
			}
			int pollAgain = 0;
			PollWord_869E80(ParamNode(CacheScriptNode, 0x398), 0, pollAgain);
			if (pollAgain > 1 && (int)params[0x30 / sizeof(uint32_t)] < 3)
			{
				int subBuf[9];
				subBuf[0] = buf[1];
				subBuf[1] = buf[0];
				subBuf[2] = buf[2];
				subBuf[3] = buf[3];
				subBuf[4] = buf[4];
				subBuf[5] = buf[5];
				subBuf[6] = buf[6];
				int prop698 = 0;
				int prop69B = 0;
				node->GetScriptEntityPropertyValue(0x698, (uint8_t*)&prop698);
				node->GetScriptEntityPropertyValue(0x69B, (uint8_t*)&prop69B);
				subBuf[7] = prop69B;
				subBuf[8] = kind;
				ScriptThread::CurrentScriptNode = node;
				Local_4A8150(thread, subBuf);
			}
		}
	}

	//  Purpose: impact-type helper @0x4A77C0 (cdecl (thread, buf);
	//  called by State_4A92F0 when the args[0] node lacks the
	//  Cache+0xCC property; objdump + REA): profiles
	//  "bullet_impact_unknown", remaps buf[1] via Helper_62BED0
	//  (saved-ref bail returns with *out untouched), and dispatch
	//  on the remapped type: {2,6,7,8,9} run Helper_62A550 on the
	//  params+0x3C quaternion (journal 0xC), conditionally
	//  Helper_62E140/62E180 + double ForceLodCalculation on buf[3]
	//  and SetPos above the GetPos point, select Cache+0x410
	//  element 2 into params+0x1C (journals 0xE4/6) and the
	//  per-type Cache+0x3F0 element into params+0x14; 5 selects
	//  element 9 and Rand(6); 1 selects element 9 and Rand(5) + 18;
	//  0xC selects element 194, 3 selects element 193, both with
	//  element 0 into params+0x18 and Rand(5) + 13; 0xA selects
	//  elements 8/3 and Rand(3) + 6; the rest select elements 2/3
	//  (0x12C pair reselecting 163/164) and Rand(9)/Rand(2)/Rand(5)
	//  +18 by type. Writes *out = 1 (0 in the fired sub-branch)
	//  and ends the profile.
	static void Local_4A77C0(ScriptThread* thread, int* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		int outFlag = 1;

		ProfileBegin("bullet_impact_unknown");
		int remapBuf[2] = {0, buf[1]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62BED0(thread, remapBuf);
		if (thread && thread->HasCallStackRef())
			return;
		const int type = remapBuf[0];
		ScriptThread::CurrentScriptNode = node;

		auto select14 = [&](int index) {
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			node->_86B4B0(4);
			params[0x14 / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, index);
		};
		auto select18 = [&](int index) {
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			node->_86B4B0(5);
			params[0x18 / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3F0), list65, index);
		};
		auto select1C = [&](int index) {
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDF);
			node->_86B4B0(6);
			params[0x1C / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x3FC), list65, index);
		};
		auto has12COrPoll16 = [&]() {
			Node* const target = (Node*)(uintptr_t)(uint32_t)buf[3];
			int ga[2] = {0, (int)ParamWord(CacheScriptNode, 0x12C)};
			if (target)
				target->HasPropertyId(ga);
			int pollA9F = 0;
			if (target)
				target->GetScriptEntityPropertyValue(0xA9F, (uint8_t*)&pollA9F);
			return ga[0] == 0 || pollA9F == 0x10;
		};

		if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0xBC) <=
		    ParamWord(ParamNode(CacheScriptNode, 0x254), 0xB8))
		{
			ProfileEnd("bullet_impact_unknown");
			buf[0] = outFlag;
			return;
		}

		if (type == 2 || type == 6 || type == 7 || type == 8 || type == 9)
		{
			float quat[4] = {*(const float*)&params[0x3C / sizeof(uint32_t)],
			                 *(const float*)&params[0x40 / sizeof(uint32_t)],
			                 *(const float*)&params[0x44 / sizeof(uint32_t)],
			                 *(const float*)&params[0x48 / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62A550(quat);
			node->_86B4B0(0xC);
			params[0x3C / sizeof(uint32_t)] = *(const uint32_t*)&quat[0];
			params[0x40 / sizeof(uint32_t)] = *(const uint32_t*)&quat[1];
			params[0x44 / sizeof(uint32_t)] = *(const uint32_t*)&quat[2];
			params[0x48 / sizeof(uint32_t)] = *(const uint32_t*)&quat[3];
			if (thread && thread->HasCallStackRef())
			{
				ProfileEnd("bullet_impact_unknown");
				buf[0] = outFlag;
				return;
			}
			{
				int ga[2] = {0, (int)ParamWord(CacheScriptNode, 0x19C)};
				Node* const target = (Node*)(uintptr_t)(uint32_t)buf[3];
				if (target)
					target->HasPropertyId(ga);
				if (ga[0] == 0)
				{
					outFlag = 0;
					int pair0[2] = {buf[3], 0};
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, pair0);
					if (thread && thread->HasCallStackRef())
					{
						ProfileEnd("bullet_impact_unknown");
						buf[0] = outFlag;
						return;
					}
					int pair1[2] = {buf[3], 5};
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E180(thread, pair1);
					if (thread && thread->HasCallStackRef())
					{
						ProfileEnd("bullet_impact_unknown");
						buf[0] = outFlag;
						return;
					}
					node->ForceLodCalculation();
					if (thread && thread->HasCallStackRef())
					{
						ProfileEnd("bullet_impact_unknown");
						buf[0] = outFlag;
						return;
					}
					node->ForceLodCalculation();
					if (thread && thread->HasCallStackRef())
					{
						ProfileEnd("bullet_impact_unknown");
						buf[0] = outFlag;
						return;
					}
					Vector4f pos;
					node->GetPos(pos);
					Vector4f raised(pos.x, pos.y + 1.0f, pos.z, 0.0f);
					node->SetPos(raised);
				}
			}
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xE4);
			node->_86B4B0(6);
			params[0x1C / sizeof(uint32_t)] =
				ListElemWord(ParamWord(CacheScriptNode, 0x410), list65, 2);
			if (type == 2)
				select14(191);
			else if (type == 6)
				select14(184);
			else if (type == 7)
				select14(185);
			else if (type == 8)
				select14(187);
			else if (type == 9)
				select14(186);
			ProfileEnd("bullet_impact_unknown");
			buf[0] = outFlag;
			return;
		}

		if (type == 5)
		{
			select14(9);
			select1C(RandInteger(6));
			ProfileEnd("bullet_impact_unknown");
			buf[0] = outFlag;
			return;
		}
		if (type == 1)
		{
			select14(9);
			select1C(RandInteger(5) + 0x12);
			ProfileEnd("bullet_impact_unknown");
			buf[0] = outFlag;
			return;
		}
		if (type == 0xC)
		{
			select14(194);
			select18(0);
			select1C(RandInteger(5) + 0xD);
			ProfileEnd("bullet_impact_unknown");
			buf[0] = outFlag;
			return;
		}
		if (type == 3)
		{
			select14(193);
			select18(0);
			select1C(RandInteger(5) + 0xD);
			ProfileEnd("bullet_impact_unknown");
			buf[0] = outFlag;
			return;
		}
		if (type == 0xA)
		{
			select14(8);
			select18(3);
			select1C(RandInteger(3) + 6);
			ProfileEnd("bullet_impact_unknown");
			buf[0] = outFlag;
			return;
		}

		select14(2);
		select18(3);
		if (has12COrPoll16())
		{
			select14(163);
			select18(164);
		}
		if (type == 0xB || type == 4)
		{
			select1C(RandInteger(9));
		}
		else if (RandInteger(2) == 1)
		{
			select1C(RandInteger(9));
		}
		else
		{
			select1C(RandInteger(5) + 0x12);
		}
		ProfileEnd("bullet_impact_unknown");
		buf[0] = outFlag;
	}

	//  Purpose: quaternion-vector rotation for the particle
	//  sections of State_4A92F0 (objdump @0x4AA3E6/@0x4AAA51):
	//  out = vec*q.w + q.xyz*vec.x + cross(q.xyz, -orient) +
	//  (-orient)*q.w terms collapsed to the native word-order
	//  formulas in State_4A92F0; this helper computes
	//  cross(q.xyz, v) + v*q.w + u*q.xyz where u = vec.x is the
	//  native first-word term. See State_4A92F0 for the exact
	//  per-component schedule.
	static void QuatRotateWords(const float vec[3], const float quat[4],
	                            const float negOrient[3], float out[4])
	{
		const float qx = quat[0], qy = quat[1], qz = quat[2], qw = quat[3];
		const float dx = negOrient[0], dy = negOrient[1], dz = negOrient[2];
		out[0] = qx * vec[0] + dx * qw + (qy * dz - qz * dy);
		out[1] = qy * vec[1] + dy * qw + (qz * dx - qx * dz);
		out[2] = qz * vec[2] + dz * qw + (qx * dy - qy * dx);
		out[3] = qw * vec[0] - (dx * qx + dy * qy + dz * qz);
	}

	//  Purpose: paired state for method 0xD8 (@0x4A92F0, objdump +
	//  REA pseudocode): the bullet impact driver. Profiles
	//  "bullet_impact", stores args word 12 into params+0x34 as a
	//  float, sets slot 0 from property 0x119 (1 when the word is
	//  zero or the property reads 0.0), clears the sound/particle
	//  params, builds the params+0x3C quaternion from the impact
	//  direction (Helper_629AD0 under "Get_Particle_Orient"), then
	//  dispatches on the marked node: unknown-type decals
	//  (Local_4A77C0 / the Cache+0xC0 counter shelves with
	//  TriggerGlobalScript 0x42B or the GlobalScriptsArray[146]
	//  op-9 push) or base-type impacts (property-0 polls
	//  0/0x10/1/6/0xA/0x13 selecting Local_4A8AD0 / Local_4A9180 /
	//  Local_4A6D00 / Local_4A7070 / Local_4A7210 / Local_4A7620,
	//  defaulting to the Cache+0x3FC/0x3F0 element picks). It then
	//  triggers the impact sounds (property 0x1F2 branch setting
	//  properties 0x1DC/0x1DD/0x1E6/0x1E2 and TriggerScript
	//  0x49/0xE7, else TriggerGlobalScript 0xE6), and finally the
	//  particle sections for params+0x14/+0x18 (ConvertFromWorld
	//  Space + GetWorldOrient + quaternion rotation into slots
	//  7-13, TriggerGlobalScript 0xF8 or the
	//  GlobalScriptsArray[242] op-9 push), clearing
	//  params+0x14/+0x18 and incrementing the Cache+0x254
	//  params+0xB8 counter. Decrease tail.
	static void State_4A92F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const int* const argWords = (const int*)args;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto slot = [&](int index) -> int& { return thread->StackSlotAt(localOffset + (unsigned int)index); };
		auto slotF = [&](int index) -> float& { return *(float*)&thread->StackSlotAt(localOffset + (unsigned int)index); };
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		auto saved = [&]() { return thread->HasCallStackRef(); };

		node->_86B4B0(10);
		params[0x34 / sizeof(uint32_t)] = (uint32_t)argWords[12];
		if (argWords[12] == 0)
		{
			slot(0) = 1;
		}
		else
		{
			float prop119 = 0.0f;
			node->GetScriptEntityPropertyValue(0x119, (uint8_t*)&prop119);
			slot(0) = (prop119 == 0.0f) ? 1 : 0;
		}

		ProfileBegin("bullet_impact");
		if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0xB8) == 0)
		{
			node->_86B4B0(9);
			params[0x30 / sizeof(uint32_t)] = 0;
		}

		int remapBuf[2] = {1, argWords[8]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62BED0(thread, remapBuf);
		slot(1) = remapBuf[0];
		if (saved())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		ScriptThread::CurrentScriptNode = node;

		node->_86B4B0(6);
		params[0x1C / sizeof(uint32_t)] = 0;
		node->_86B4B0(8);
		params[0x2C / sizeof(uint32_t)] = 0;
		node->_86B4B0(7);
		params[0x20 / sizeof(uint32_t)] = 0;
		params[0x24 / sizeof(uint32_t)] = 0;
		params[0x28 / sizeof(uint32_t)] = 0;
		node->_86B4B0(4);
		params[0x14 / sizeof(uint32_t)] = 0;
		node->_86B4B0(5);
		params[0x18 / sizeof(uint32_t)] = 0;

		ProfileBegin("Get_Particle_Orient");
		{
			float qbuf[7] = {0.0f, 0.0f, 0.0f, 0.0f,
			                 *(const float*)&argWords[6],
			                 *(const float*)&argWords[7],
			                 *(const float*)&argWords[8]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629AD0(thread, qbuf);
			node->_86B4B0(0xC);
			params[0x3C / sizeof(uint32_t)] = *(const uint32_t*)&qbuf[0];
			params[0x40 / sizeof(uint32_t)] = *(const uint32_t*)&qbuf[1];
			params[0x44 / sizeof(uint32_t)] = *(const uint32_t*)&qbuf[2];
			params[0x48 / sizeof(uint32_t)] = *(const uint32_t*)&qbuf[3];
		}
		if (saved())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		ProfileEnd("Get_Particle_Orient");

		if (argWords[0] != 0)
		{
			int ga[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			Node* const arg0Node = (Node*)(uintptr_t)(uint32_t)argWords[0];
			if (arg0Node)
				arg0Node->HasPropertyId(ga);

			if (ga[0] == 0)
			{
				int buf[4] = {0, argWords[8], argWords[0], argWords[1]};
				ScriptThread::CurrentScriptNode = node;
				Local_4A77C0(thread, buf);
				if (buf[0] == 0)
					goto sounds;
			}
			else
			{
				ProfileBegin("bullet_impact_unknown - set decals");
				const uint32_t arg8Word = (uint32_t)argWords[8];
				bool skipDecals = (arg8Word == 0x12 || arg8Word == 8 || slot(0) != 0);
				uint32_t flagBits = 0;
				if (!skipDecals && arg0Node)
				{
					const uint32_t w0 = *(const uint32_t*)((const char*)arg0Node + 0x28);
					if (((w0 >> 1) & 1) != 0)
						skipDecals = true;
				}
				if (!skipDecals)
				{
					Node* const arg1Node = (Node*)(uintptr_t)(uint32_t)argWords[1];
					if (arg1Node)
					{
						const uint32_t w1 = *(const uint32_t*)((const char*)arg1Node + 0x28);
						if (((w1 >> 1) & 1) != 0)
							skipDecals = true;
					}
				}
				if (!skipDecals)
				{
					flagBits = ParamWord(CommonScriptNode, 0xC0) & (uint32_t)argWords[13];
					if (flagBits == 0)
						skipDecals = true;
				}
				if (!skipDecals)
				{
					Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
					if (cache254 && cache254->m_Parameters &&
					    (int)cache254->m_Parameters[0xC0 / sizeof(uint32_t)] < 3)
					{
						node->_86B4B0(0x2B);
						cache254->m_Parameters[0xC0 / sizeof(uint32_t)]++;
						int remap2[2] = {0, argWords[8]};
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62BED0(thread, remap2);
						slot(3) = remap2[0];
						ScriptThread::CurrentScriptNode = node;
						if (saved())
						{
							thread->DecreaseStateMessageCount();
							return;
						}
						int decalIndex = (int)params[0x38 / sizeof(uint32_t)];
						slot(4) = decalIndex;
						if (slot(3) == 1)
						{
							if (decalIndex == 2)
								slot(4) = 0x10;
							if (slot(4) == 0xD)
								slot(4) = 0x15;
						}
						else if (slot(3) == 5)
						{
							slot(4) = 0x12;
						}
						Node* const list3F4 = ParamNode(CacheScriptNode, 0x3F4);
						if (list3F4)
						{
							list3F4->_86B4B0(0xDD);
							if (ListElemWord((uint32_t)(uintptr_t)list3F4, list65, slot(4)) != 0)
							{
								list3F4->_86B4B0(0xDD);
								int trigBuf[7] = {argWords[3], argWords[4], argWords[5],
								                  argWords[6], argWords[7], argWords[8], 0x3F800000};
								list3F4->TriggerGlobalScript(0x42B, trigBuf);
							}
						}
						if (saved())
						{
							thread->DecreaseStateMessageCount();
							return;
						}
					}
					else if (cache254)
					{
						uint32_t* const section = (uint32_t*)(uintptr_t)(uint32_t)slot(5);
						if (section)
						{
							section[0] = (uint32_t)argWords[3];
							section[1] = (uint32_t)argWords[4];
							section[2] = (uint32_t)argWords[5];
							section[3] = (uint32_t)argWords[6];
							section[4] = (uint32_t)argWords[7];
							section[5] = (uint32_t)argWords[8];
						}
						int remap2[2] = {0, argWords[8]};
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62BED0(thread, remap2);
						slot(3) = remap2[0];
						ScriptThread::CurrentScriptNode = node;
						if (saved())
						{
							thread->DecreaseStateMessageCount();
							return;
						}
						int decalIndex = (int)params[0x38 / sizeof(uint32_t)];
						slot(4) = decalIndex;
						if (slot(3) == 1)
						{
							if (decalIndex == 2)
								slot(4) = 0x10;
							if (slot(4) == 0xD)
								slot(4) = 0x15;
						}
						else if (slot(3) == 5)
						{
							slot(4) = 0x12;
						}
						if (section)
							section[6] = (uint32_t)slot(4);
						Node* const listC4 = ParamNode(cache254, 0xC4);
						if (listC4)
							listC4->_86B4B0(0x2C);
						{
							int pushBuf[2] = {slot(5), (int)(uintptr_t)listC4};
							DataType* const type146 = (DataType*)GlobalScriptsArray[146];
							if (type146)
								type146->PerformOperation(9, pushBuf);
						}
						if (listC4)
							listC4->_86B4B0(0x2C);
						if (listC4 && ListCountRaw((uint32_t)(uintptr_t)listC4,
						                           (DataType*)GlobalScriptsArray[146]) > 4)
						{
							listC4->_86B4B0(0x2C);
							int clearBuf[2] = {0, (int)(uintptr_t)listC4};
							DataType* const type146 = (DataType*)GlobalScriptsArray[146];
							if (type146)
								type146->PerformOperation(4, clearBuf);
						}
					}
				}
				ProfileEnd("bullet_impact_unknown - set decals");
			}
		}
		else
		{
			ProfileBegin("bullet_impact_base_type");
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			const int counterB8 = cache254 ? (int)ParamWord(cache254, 0xB8) : 0;
			const int counterBC = cache254 ? (int)ParamWord(cache254, 0xBC) : 0;
			if (counterB8 < counterBC + 2)
			{
				Node* const arg0Node = (Node*)(uintptr_t)(uint32_t)argWords[0];
				int poll = 0;
				PollWord_869E80(arg0Node, 0, poll);
				int buf8[7] = {argWords[0], argWords[3], argWords[4], argWords[5],
				               argWords[9], argWords[10], argWords[11]};
				if (poll == 0)
				{
					ScriptThread::CurrentScriptNode = node;
					Local_4A8AD0(thread, buf8);
				}
				else
				{
					PollWord_869E80(arg0Node, 0, poll);
					if (poll == 0x10)
					{
						ScriptThread::CurrentScriptNode = node;
						Local_4A9180(thread, buf8);
					}
					else
					{
						PollWord_869E80(arg0Node, 0, poll);
						if (poll == 1)
						{
							int buf3[3] = {argWords[8], argWords[1], argWords[0]};
							ScriptThread::CurrentScriptNode = node;
							Local_4A6D00(thread, buf3);
						}
						else
						{
							PollWord_869E80(arg0Node, 0, poll);
							if (poll == 6)
							{
								int buf1[1] = {argWords[0]};
								ScriptThread::CurrentScriptNode = node;
								Local_4A7070(thread, buf1);
							}
							else
							{
								PollWord_869E80(arg0Node, 0, poll);
								if (poll == 0xA)
								{
									int buf1[1] = {argWords[0]};
									ScriptThread::CurrentScriptNode = node;
									Local_4A7210(thread, buf1);
								}
								else
								{
									PollWord_869E80(arg0Node, 0, poll);
									if (poll != 0x13)
									{
										slot(2) = RandInteger(2);
										if (CacheScriptNode)
											CacheScriptNode->_86B4B0(0xDF);
										node->_86B4B0(6);
										params[0x1C / sizeof(uint32_t)] = ListElemWord(
											ParamWord(CacheScriptNode, 0x3FC), list65, slot(2));
										if (CacheScriptNode)
											CacheScriptNode->_86B4B0(0xDC);
										node->_86B4B0(4);
										params[0x14 / sizeof(uint32_t)] = ListElemWord(
											ParamWord(CacheScriptNode, 0x3F0), list65, 2);
										if (CacheScriptNode)
											CacheScriptNode->_86B4B0(0xDC);
										node->_86B4B0(5);
										params[0x18 / sizeof(uint32_t)] = ListElemWord(
											ParamWord(CacheScriptNode, 0x3F0), list65, 3);
										ProfileEnd("bullet_impact_base_type");
										goto sounds;
									}
									int buf1[1] = {argWords[0]};
									ScriptThread::CurrentScriptNode = node;
									Local_4A7620(thread, buf1);
								}
							}
						}
					}
				}
				if (saved())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			ProfileEnd("bullet_impact_base_type");
		}

	sounds:
		ProfileBegin("Bullet_impact_trigger_sounds");
		{
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			const int counterB8 = cache254 ? (int)ParamWord(cache254, 0xB8) : 0;
			const int counterBC = cache254 ? (int)ParamWord(cache254, 0xBC) : 0;
			if (counterB8 < counterBC && params[0x1C / sizeof(uint32_t)] != 0)
			{
				int prop1F2 = 0;
				Node* const nodeC = ParamNode(node, 0x0C);
				if (nodeC)
					nodeC->GetScriptEntityPropertyValue(0x1F2, (uint8_t*)&prop1F2);
				Node* const receiver = (prop1F2 == 0) ? ParamNode(node, 0x10) : nodeC;
				if (receiver)
				{
					Vector4f inVec(*(const float*)&argWords[3],
					               *(const float*)&argWords[4],
					               *(const float*)&argWords[5], 0.0f);
					Vector4f outVec;
					receiver->ConvertFromWorldSpace(outVec, inVec);
					Vector4f pos(outVec.x, outVec.y, outVec.z, 0.0f);
					receiver->SetPos(pos);
				}
				if (saved())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				if (receiver)
				{
					const int mode2C = (int)params[0x2C / sizeof(uint32_t)];
					if (mode2C == 0)
					{
						int buf[2] = {(int)params[0x1C / sizeof(uint32_t)], -1};
						receiver->TriggerGlobalScript(0xE6, buf);
						if (!saved())
							slot(6) = 2;
					}
					else
					{
						float v1 = (mode2C == 1) ? 10.0f : 20.0f;
						receiver->CallPropertySetter(0x1DC, &v1);
						float v100 = 100.0f;
						receiver->CallPropertySetter(0x1DD, &v100);
						float prop1E6 = 0.0f;
						receiver->GetScriptEntityPropertyValue(0x1E6, (uint8_t*)&prop1E6);
						receiver->CallPropertySetter(0x1E6, &prop1E6);
						float v2 = (mode2C == 1) ? 0.8f : 2.0f;
						receiver->CallPropertySetter(0x1E2, &v2);
						int buf[2] = {(int)params[0x1C / sizeof(uint32_t)], -1};
						receiver->TriggerScript(0x49, 0xE7, (const uint8_t*)buf);
					}
				}
				if (saved())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}
		node->_86B4B0(6);
		params[0x1C / sizeof(uint32_t)] = 0;
		ProfileEnd("Bullet_impact_trigger_sounds");

		if (argWords[0] != 0)
		{
			Node* const arg0Node = (Node*)(uintptr_t)(uint32_t)argWords[0];
			const uint32_t w0 = arg0Node ? *(const uint32_t*)((const char*)arg0Node + 0x28) : 0;
			if (((w0 >> 1) & 1) != 0 &&
			    ((ParamWord(CommonScriptNode, 0xC0) & (uint32_t)argWords[13]) == 0))
			{
				node->_86B4B0(4);
				params[0x14 / sizeof(uint32_t)] = 0;
				node->_86B4B0(5);
				params[0x18 / sizeof(uint32_t)] = 0;
			}
		}

		ProfileBegin("Bullet_impact_trigger_particles");
		slot(14) = 0;

		auto runParticle = [&](const int paramOffset, const int structSlot) {
			Vector4f vec(*(const float*)&params[0x20 / sizeof(uint32_t)] + *(const float*)&argWords[3],
			             *(const float*)&params[0x24 / sizeof(uint32_t)] + *(const float*)&argWords[4],
			             *(const float*)&params[0x28 / sizeof(uint32_t)] + *(const float*)&argWords[5], 0.0f);
			Vector4f converted;
			Node* const arg0Node = (Node*)(uintptr_t)(uint32_t)argWords[0];
			if (arg0Node)
				arg0Node->ConvertFromWorldSpace(converted, vec);
			slotF(7) = converted.x;
			slotF(8) = converted.y;
			slotF(9) = converted.z;
			if (saved())
				return;
			uint32_t orientWords[4] = {0, 0, 0, 0};
			if (arg0Node)
				arg0Node->GetWorldOrient((int*)orientWords);
			const float negOrient[3] = {-*(const float*)&orientWords[0],
			                            -*(const float*)&orientWords[1],
			                            -*(const float*)&orientWords[2]};
			const float quat[4] = {*(const float*)&params[0x3C / sizeof(uint32_t)],
			                       *(const float*)&params[0x40 / sizeof(uint32_t)],
			                       *(const float*)&params[0x44 / sizeof(uint32_t)],
			                       *(const float*)&params[0x48 / sizeof(uint32_t)]};
			const float vecArr[3] = {converted.x, converted.y, converted.z};
			float out[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			QuatRotateWords(vecArr, quat, negOrient, out);
			slotF(10) = out[0];
			slotF(11) = out[1];
			slotF(12) = out[2];
			slotF(13) = out[3];
			slot(14) = 1;
			Node* const cache254Node = ParamNode(CacheScriptNode, 0x254);
			const int counterC0 = cache254Node ? (int)ParamWord(cache254Node, 0xC0) : 0;
			if (counterC0 < 3)
			{
				int trigBuf[8];
				trigBuf[0] = argWords[0];
				trigBuf[1] = slot(7);
				trigBuf[2] = slot(8);
				trigBuf[3] = slot(9);
				trigBuf[4] = slot(10);
				trigBuf[5] = slot(11);
				trigBuf[6] = slot(12);
				trigBuf[7] = slot(13);
				node->TriggerGlobalScript(0xF8, trigBuf);
			}
			else
			{
				uint32_t* const section = (uint32_t*)(uintptr_t)(uint32_t)slot(structSlot);
				if (section)
				{
					section[0] = params[paramOffset / sizeof(uint32_t)];
					section[1] = (uint32_t)argWords[0];
					section[2] = (uint32_t)slot(7);
					section[3] = (uint32_t)slot(8);
					section[4] = (uint32_t)slot(9);
					section[5] = (uint32_t)slot(10);
					section[6] = (uint32_t)slot(11);
					section[7] = (uint32_t)slot(12);
					section[8] = (uint32_t)slot(13);
				}
				Node* const listC8 = cache254Node ? ParamNode(cache254Node, 0xC8) : nullptr;
				if (listC8)
					listC8->_86B4B0(0x2D);
				{
					int pushBuf[2] = {slot(structSlot), (int)(uintptr_t)listC8};
					DataType* const type242 = (DataType*)GlobalScriptsArray[242];
					if (type242)
						type242->PerformOperation(9, pushBuf);
				}
				if (listC8)
					listC8->_86B4B0(0x2D);
				if (listC8 && ListCountRaw((uint32_t)(uintptr_t)listC8,
				                           (DataType*)GlobalScriptsArray[242]) > 8)
				{
					listC8->_86B4B0(0x2D);
					int clearBuf[2] = {0, (int)(uintptr_t)listC8};
					DataType* const type242 = (DataType*)GlobalScriptsArray[242];
					if (type242)
						type242->PerformOperation(4, clearBuf);
				}
			}
		};

		if (params[0x14 / sizeof(uint32_t)] != 0)
		{
			runParticle(0x14, 15);
			if (saved())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (params[0x18 / sizeof(uint32_t)] != 0 && slot(14) == 0)
		{
			runParticle(0x18, 16);
			if (saved())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		node->_86B4B0(4);
		params[0x14 / sizeof(uint32_t)] = 0;
		node->_86B4B0(5);
		params[0x18 / sizeof(uint32_t)] = 0;
		{
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			if (cache254)
				cache254->_86B4B0(0x29);
			if (cache254 && cache254->m_Parameters)
				cache254->m_Parameters[0xB8 / sizeof(uint32_t)]++;
		}
		ProfileEnd("Bullet_impact_trigger_particles");
		ProfileEnd("bullet_impact");

		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Bullet_Manager", "Bullet", false, false);
		inst->AddMember(0x373, nullptr, 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x1288, nullptr, 0);
		inst->AddMember(0x1289, nullptr, 0);
		inst->AddMember(0x128a, nullptr, 0);
		inst->AddMember(0x128b, nullptr, 0);
		inst->AddMember(0x128c, nullptr, 0);
		inst->AddMember(0x128d, nullptr, 0);
		inst->AddMember(0x128e, (char*)"0", 0);
		inst->AddMember(0x128f, nullptr, 0);
		inst->AddMember(0x1290, nullptr, 0);
		inst->AddMember(0x1291, nullptr, 0);
		inst->AddMember(0x1292, nullptr, 0);
		inst->SetField60(&Handler_4A6A30);
		inst->AddMethod(0xd8, &Handler_4A6A30, &State_4A92F0);
		inst->AddMethod(0x13a, &Handler_4A6A30, &State_4A6B90);
		inst->AddMethod(0x13c, &Handler_4A6A30, &State_4A6BB0);
		inst->AddMethod(0x370, &Handler_4A6A30, &State_4A6CC0);
		inst->AddMethod(0x371, &Handler_4A6A30, &State_4A6C80);
		inst->AddLocal(&Handler_4A6A30, tTRUTH);
		inst->AddLocal(&Handler_4A6A30, tINTEGER);
		inst->AddLocal(&Handler_4A6A30, tINTEGER);
		inst->AddLocal(&Handler_4A6A30, tINTEGER);
		inst->AddLocal(&Handler_4A6A30, tINTEGER);
		inst->AddLocal(&Handler_4A6A30, (DataType*)GlobalScriptsArray[56]);
		inst->AddLocal(&Handler_4A6A30, tINTEGER);
		inst->AddLocal(&Handler_4A6A30, tVECTOR);
		inst->AddLocal(&Handler_4A6A30, tQUATERNION);
		inst->AddLocal(&Handler_4A6A30, tTRUTH);
		inst->AddLocal(&Handler_4A6A30, (DataType*)GlobalScriptsArray[68]);
		inst->AddLocal(&Handler_4A6A30, (DataType*)GlobalScriptsArray[68]);
		inst->CalculateSize();
		return inst;
	};
};

Bullet_Manager::Create();
