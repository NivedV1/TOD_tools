//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x4933D0, field_60 Handler_48F3E0, methods 0xD7 (x3 pairs),
//    0x13A, 0x161, 0x218 (x3), 0x266 (x2), 0x267; locals Handler_48F3E0,
//    Handler_48F450, Handler_490520 (tTRUTH), Handler_490BC0 (x9:
//    6 tNUMBER + 3 tVECTOR), Local_492450 (tEntity); callees
//    Local_48F530, Local_48F7C0, Local_4928D0.
//  Purpose: the anti-aircraft chain gun: aims its horizontal/vertical
//  joints at a target (Handler_490BC0 fire cycle, Handler_490520
//  recoil/aim cycle), resolves its sub-node hierarchy at init
//  (Local_4928D0 via State_493250), fires shells through the 0xE6/
//  0xF6/0xFE-sends, and relays the AI controller's 0x522 timer ticks
//  to the parent (the three 0xD7 paired states).
class AA_chain_gun : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters byte
	//  offset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}
	static float& ParamFloat(uint32_t* parameters, int byteOffset)
	{
		return *(float*)&parameters[byteOffset / sizeof(uint32_t)];
	}
	static float ParamFloat(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? *(float*)&node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0.0f;
	}

	//  Purpose: raw list-element word read ([[listWord+4]+4][byteOffset],
	//  element index scaled by the type's +0x24 field where the native
	//  imul is by a literal). Null guards are port-side.
	static uint32_t ListWordAt(const uint32_t listWord, const uint32_t byteOffset)
	{
		if (!listWord || listWord < 0x1000000)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid || mid < 0x1000000)
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base || base < 0x1000000)
			return 0;
		return *(const uint32_t*)(uintptr_t)(base + byteOffset);
	}
	static int ListElemScale(DataType* type)
	{
		return type ? *(const int*)((const char*)type + 0x24) : 0;
	}
	//  Word at [[listWord+4]+4] + scale*imm (the native imul $imm,%ecx
	//  on the type scale form), guarded.
	static uint32_t ListWordByScaleImm(const uint32_t listWord, DataType* type, const int imm)
	{
		return ListWordAt(listWord, (uint32_t)(ListElemScale(type) * imm));
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to the
	//  target node's script _48A7E0(node, scriptId, args); null guards
	//  are port-side (camera_system SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: native @0x62E110 flag helper (HUD_countdown copy):
	//  bail when Common params[0x88] is set or target null; else
	//  SetFlags((flags & 0xFFE)) on the target node.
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

	//  Purpose: native @0x62E140 flag helper (HUD_countdown copy):
	//  bail when target equals CurrentScriptNode params+0x84,
	//  params+0x88 != 0, or target null; else
	//  SetFlags((flags & 0xFFE) | 1) on the target. Callers set
	//  CurrentScriptNode = CommonScriptNode first, as native.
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

	//  Purpose: float sine polynomial (@0x465AA0; character_combat_ctrl
	//  copy) and cosine (@0x4659A0 = sin(x + pi/2)) used by the aim
	//  pitch computation in Local_48F7C0.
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
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}
	//  Purpose: float arcsine (@0x465C90; character_player_ai copy,
	//  libm asinf substituted for the native CRT leaf).
	static float Helper_465C90(float x)
	{
		return asinf(x);
	}

	//  Purpose: matrix-to-quaternion conversion (@0x46BB10; bird_aictrl
	//  copy): trace/diagonal branch selection, input 4x4 row-major
	//  matrix, output (x,y,z,w) in out4.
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

	//  Purpose: quaternion slerp (@0x46C070; character_combat_ctrl
	//  copy): interpolates q0 -> q1 by t in place in q1.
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

	//  Purpose: park thread handler @0x48F3E0 (field_60; thread
	//  handler for methods 0x13A/0x161 and a registered local;
	//  objdump): state 0 falls straight into the park epilogue,
	//  states 1/2 pop via PopFromStackAndSetCurrent(2) @48E8F0 when
	//  a saved callstack ref exists (-1 releases via
	//  PopFromCallstack, 1 returns plain), any other state releases.
	//  Park epilogue: state=1, Sleeping set, scene-time sync,
	//  sleep-until -1. No AdjustStackSize, no stack decrement.
	static void Handler_48F3E0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch ((int)thread->GetCurrentStackElement()->m_Current)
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

	//  Purpose: wait-forever thread proc @0x48F450 (thread handler
	//  for methods 0xD7/0x218/0x266-second-pair and a registered
	//  local; installed by State_48F700 and Handler_490520's
	//  phase -1 store; objdump): state 0 sets state=1 and sleeps
	//  forever via SetSleepTime(-1.0f, false) @48F2E0; states 1/2
	//  try PopFromStackAndSetCurrent(2) @48E8F0 and only result 1
	//  returns plain (stays parked), every other path (no saved
	//  ref, result -1/other, default) releases via PopFromCallstack.
	static void Handler_48F450(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch ((int)thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			thread->PopFromCallstack();
			return;
		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: joint snapshot helper @0x48F530 (cdecl (thread, 0);
	//  called by Local_4928D0 and Local_48F7C0 under the gun node;
	//  objdump): snapshots Joint_Horisontal (params+0x30) world pos
	//  into params+0xC8 (journal 0x1D), its world orient into
	//  params+0x5C (journal 0x14), Joint_Vertical (params+0x34)
	//  orient into params+0x6C (journals 0x15/0x1E), then copies
	//  params+0xC8 into params+0xD4 with +0xD8 zeroed (journals
	//  0x1E/0x1F) and into params+0xE0 with its first word zeroed
	//  (journal 0x1F). A set saved callstack ref bails after the
	//  first two snapshots exactly as native.
	static void Local_48F530(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return ParamFloat(params, off); };

		Vector4f wp;
		if (Node* jh = ParamNode(node, 0x30))
			jh->GetWorldPos(wp);
		node->_86B4B0(0x1D);
		pf(0xC8) = wp.x;
		pf(0xCC) = wp.y;
		pf(0xD0) = wp.z;
		if (thread && thread->HasCallStackRef())
			return;

		int wq[4] = {0, 0, 0, 0};
		if (Node* jh = ParamNode(node, 0x30))
			jh->GetWorldOrient(wq);
		node->_86B4B0(0x14);
		for (int i = 0; i < 4; ++i)
			params[(0x5C + i * 4) / sizeof(uint32_t)] = (uint32_t)wq[i];
		if (thread && thread->HasCallStackRef())
			return;

		Orientation orient(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* jv = ParamNode(node, 0x34))
			jv->GetOrient(orient);
		node->_86B4B0(0x15);
		{
			const float* of = (const float*)&orient;
			for (int i = 0; i < 4; ++i)
				params[(0x6C + i * 4) / sizeof(uint32_t)] = *(const uint32_t*)&of[i];
		}
		node->_86B4B0(0x1E);

		pf(0xD4) = pf(0xC8);
		pf(0xD8) = pf(0xCC);
		pf(0xDC) = pf(0xD0);
		pf(0xD8) = 0.0f;
		node->_86B4B0(0x1E);
		pf(0xD4) = pf(0xD4);
		pf(0xD8) = pf(0xD8);
		pf(0xDC) = pf(0xDC);
		node->_86B4B0(0x1F);

		pf(0xE0) = pf(0xC8);
		pf(0xE4) = pf(0xCC);
		pf(0xE8) = pf(0xD0);
		pf(0xE0) = 0.0f;
		node->_86B4B0(0x1F);
		pf(0xE0) = pf(0xE0);
		pf(0xE4) = pf(0xE4);
		pf(0xE8) = pf(0xE8);
	}

	//  Purpose: sub-node resolution + joint snapshot @0x4928D0
	//  (cdecl (thread, outSlot); called by State_493250; objdump):
	//  FindNode_Impl resolves AICtrl/TargetCtrl/Joint_Horisontal/
	//  Joint_Vertical (params+0x28/+0x24/+0x30/+0x34), then the
	//  barrels/flashes/shells/sound emitter/muzzles under them
	//  (params+0x38..0x58), journals 7,6,9,0xA,0xB,0xC,0xD,0xE,0x11,
	//  0x12,0x13,0xF,0x10 on the current node, bailing with
	//  *outSlot = 0 when a required node is missing (native je
	//  chains to the shared zero-store ret) or a saved callstack
	//  ref appears (native ret at 0x493245, *outSlot untouched;
	//  port zeroes it up front). Runs Local_48F530, repeats its
	//  snapshot inline with journals 0x18/0x19 and params+0x9C/
	//  +0xA0 = 0.5, then polls the params+0xF4 node (list65[1] of
	//  the Cache params+0x3C0 list) properties 0x112C/0x1256/
	//  0x1259/0x1134/0x1D9/0x111F into params+0xF8..0x110 (0x1256/
	//  0x1259 divided into the 60.0 constant @0x9BDD9C), snapshots
	//  the params+0x3C/+0x38 node positions into params+0x118/
	//  +0x11C (+0x120 = 1.0), resolves Cache params+0x344 ->
	//  Weapons -> LargeAAChainGun -> Fire into params+0x114
	//  (journal 0x2A), sends 0xF7 to the Cache params+0x3F0 list
	//  element from params+0x50/+0x54/+0x48/+0x4C (offsets
	//  0x94/0x94/0x9C/0x9C times the list65 scale), and sets
	//  *outSlot = 1 on completion.
	static void Local_4928D0(ScriptThread* thread, int* outSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (outSlot)
			*outSlot = 0;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pw = [&](int off) -> uint32_t& { return params[off / sizeof(uint32_t)]; };
		auto pf = [&](int off) -> float& { return ParamFloat(params, off); };
		auto bail = [&]() -> bool { return thread && thread->HasCallStackRef(); };
		auto findStore = [&](Node* from, const char* name, int journal, int off) -> uint32_t {
			int buf[2] = {0, (int)(uintptr_t)name};
			uint32_t found = 0;
			if (from)
			{
				from->FindNode_Impl(buf);
				found = (uint32_t)buf[0];
			}
			node->_86B4B0((uint32_t)journal);
			pw(off) = found;
			return found;
		};

		if (findStore(node, "AICtrl", 7, 0x28) == 0)
			return;
		if (bail())
			return;
		if (findStore(node, "TargetCtrl", 6, 0x24) == 0)
			return;
		if (bail())
			return;
		if (findStore(node, "Joint_Horisontal", 9, 0x30) == 0)
			return;
		if (bail())
			return;
		if (findStore(node, "Joint_Vertical", 0xA, 0x34) == 0)
			return;
		if (bail())
			return;
		if (findStore(ParamNode(node, 0x34), "Left_Barrel", 0xB, 0x38) == 0)
			return;
		if (bail())
			return;
		if (findStore(ParamNode(node, 0x34), "Right_Barrel", 0xC, 0x3C) == 0)
			return;
		if (bail())
			return;
		if (findStore(ParamNode(node, 0x38), "Left_Flash", 0xD, 0x40) == 0)
			return;
		if (bail())
			return;
		if (findStore(ParamNode(node, 0x3C), "Right_Flash", 0xE, 0x44) == 0)
			return;
		if (bail())
			return;
		if (findStore(ParamNode(node, 0x34), "Shell01", 0x11, 0x50) == 0)
			return;
		if (bail())
			return;
		if (findStore(ParamNode(node, 0x34), "Shell02", 0x12, 0x54) == 0)
			return;
		if (bail())
			return;
		if (findStore(ParamNode(node, 0x34), "SoundEmitter", 0x13, 0x58) == 0)
			return;
		if (bail())
			return;
		if (findStore(ParamNode(node, 0x38), "Left_Muzzle", 0xF, 0x48) == 0)
			return;
		if (bail())
			return;
		findStore(ParamNode(node, 0x3C), "Right_Muzzle", 0x10, 0x4C);
		if (bail())
			return;

		ScriptThread::CurrentScriptNode = node;
		Local_48F530(thread, 0);
		if (bail())
			return;

		//  Inline repeat of the snapshot with the 0.5 factors.
		{
			Vector4f wp;
			if (Node* jh = ParamNode(node, 0x30))
				jh->GetWorldPos(wp);
			node->_86B4B0(0x1D);
			pf(0xC8) = wp.x;
			pf(0xCC) = wp.y;
			pf(0xD0) = wp.z;
			if (bail())
				return;
			int wq[4] = {0, 0, 0, 0};
			if (Node* jh = ParamNode(node, 0x30))
				jh->GetWorldOrient(wq);
			node->_86B4B0(0x14);
			for (int i = 0; i < 4; ++i)
				params[(0x5C + i * 4) / sizeof(uint32_t)] = (uint32_t)wq[i];
			if (bail())
				return;
			Orientation orient(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* jv = ParamNode(node, 0x34))
				jv->GetOrient(orient);
			node->_86B4B0(0x15);
			{
				const float* of = (const float*)&orient;
				for (int i = 0; i < 4; ++i)
					params[(0x6C + i * 4) / sizeof(uint32_t)] = *(const uint32_t*)&of[i];
			}
			node->_86B4B0(0x18);
			pf(0x9C) = 0.5f;
			node->_86B4B0(0x19);
			pf(0xA0) = 0.5f;
			node->_86B4B0(0x1E);
			pf(0xD4) = pf(0xC8);
			pf(0xD8) = pf(0xCC);
			pf(0xDC) = pf(0xD0);
			pf(0xD8) = 0.0f;
			node->_86B4B0(0x1E);
			pf(0xE0) = pf(0xC8);
			pf(0xE4) = pf(0xCC);
			pf(0xE8) = pf(0xD0);
			pf(0xE0) = 0.0f;
			node->_86B4B0(0x1F);
		}
		if (bail())
			return;

		//  Cache-list polls into the aim limits.
		{
			uint32_t listHandle = ParamWord(CacheScriptNode, 0x3C0);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xD0);
			node->_86B4B0(0x22);
			DataType* list65 = (DataType*)GlobalScriptsArray[65];
			uint32_t elem = ListWordByScaleImm(listHandle, list65, 1);
			pw(0xF4) = elem;
			Node* target3F0 = ParamNode(CacheScriptNode, 0x3F0);
			//  Native TriggerGlobalScript(0xF7, {params+X}) on the
			//  list65 element at scale*0x94/0x9C of the Cache
			//  params+0x3F0 list for params+0x50/+0x54/+0x48/+0x4C,
			//  each preceded by a Cache journal 0xDC.
			auto sendList = [&](int paramOff, uint32_t imm, Node* listNode) {
				(void)listNode;
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xDC);
				DataType* lt = (DataType*)GlobalScriptsArray[65];
				uint32_t argWord = pw(paramOff);
				uint32_t tgt = ListWordByScaleImm(ParamWord(CacheScriptNode, 0x3F0), lt, (int)imm);
				if (tgt)
					((Node*)(uintptr_t)tgt)->TriggerGlobalScript(0xF7, &argWord);
			};
			sendList(0x50, 0x94, target3F0);
			if (bail())
				return;
			sendList(0x54, 0x94, target3F0);
			if (bail())
				return;
			sendList(0x48, 0x9C, target3F0);
			if (bail())
				return;
			sendList(0x4C, 0x9C, target3F0);
			if (bail())
				return;
		}

		Node* f4 = ParamNode(node, 0xF4);
		auto pollF = [&](int prop) -> uint32_t {
			uint32_t out = 0;
			if (f4)
				f4->GetScriptEntityPropertyValue(prop, (uint8_t*)&out);
			return out;
		};
		{
			uint32_t raw = pollF(0x112C);
			pf(0xF8) = *(const float*)&raw;
		}
		node->_86B4B0(0x23);
		{
			uint32_t raw = pollF(0x1256);
			pf(0xFC) = 60.0f / *(const float*)&raw;
		}
		node->_86B4B0(0x24);
		{
			uint32_t raw = pollF(0x1259);
			pf(0x100) = 60.0f / *(const float*)&raw;
		}
		node->_86B4B0(0x25);
		pw(0x104) = 0;
		pw(0x108) = pollF(0x1134);
		node->_86B4B0(0x26);
		{
			uint32_t raw = pollF(0x1D9);
			pw(0x10C) = raw;
			(void)raw;
		}
		node->_86B4B0(0x27);
		{
			uint32_t raw = pollF(0x111F);
			pf(0x110) = *(const float*)&raw;
		}
		node->_86B4B0(0x28);

		Vector4f pos3C, pos38;
		if (Node* n = ParamNode(node, 0x3C))
			n->GetPos(pos3C);
		node->_86B4B0(0x2B);
		pf(0x118) = pos3C.z;
		if (Node* n = ParamNode(node, 0x38))
			n->GetPos(pos38);
		node->_86B4B0(0x2C);
		pf(0x11C) = pos38.z;
		node->_86B4B0(0x2D);
		pf(0x120) = 1.0f;

		{
			Node* weapons = nullptr;
			if (Node* c344 = ParamNode(CacheScriptNode, 0x344))
			{
				int buf[2] = {0, (int)(uintptr_t)"Weapons"};
				c344->FindNode_Impl(buf);
				weapons = (Node*)(uintptr_t)buf[0];
			}
			Node* fireNode = nullptr;
			if (weapons)
			{
				int buf2[2] = {0, (int)(uintptr_t)"LargeAAChainGun"};
				weapons->FindNode_Impl(buf2);
				Node* laa = (Node*)(uintptr_t)buf2[0];
				if (laa)
				{
					int buf3[2] = {0, (int)(uintptr_t)"Fire"};
					laa->FindNode_Impl(buf3);
					fireNode = (Node*)(uintptr_t)buf3[0];
				}
			}
			node->_86B4B0(0x2A);
			pw(0x114) = (uint32_t)(uintptr_t)fireNode;
		}
		if (bail())
			return;
		if (outSlot)
			*outSlot = 1;
	}

	//  Purpose: aim recompute @0x48F7C0 (cdecl (thread, outSlot);
	//  called from Handler_490BC0 when its slot1 timer expires;
	//  objdump): reads the params+0x2C node's world pos; when it
	//  matches the params+0xC8 snapshot (and the zeroed scratch)
	//  sets *outSlot = 0 and returns. Otherwise runs
	//  Local_48F530, builds the aim direction (target minus
	//  params+0xD4), normalizes it, makes the direction quat
	//  (Helper_46BB10), transforms the params+0x34-node world
	//  position difference into its parent space, normalizes,
	//  takes asin(-y) clamped to [-1.099557, 0.628319], stores
	//  sin(-0.5*angle) to params+0xA4, cos to params+0xB0 with
	//  params+0xA8/+0xAC = 0, params+0xC4 = 0, journals
	//  0x1B/0x1A/0x1C, and sets *outSlot = 1. The native float
	//  soup is ported semantically; the two direction branches
	//  (D4 vs scratch) collapse to the same normalize.
	static void Local_48F7C0(ScriptThread* thread, int* outSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return ParamFloat(params, off); };

		Vector4f targetPos;
		if (Node* tn = ParamNode(node, 0x2C))
			tn->GetWorldPos(targetPos);
		if (thread && thread->HasCallStackRef())
		{
			if (outSlot)
				*outSlot = 0;
			return;
		}
		const float moved = targetPos.x - pf(0xC8);
		const float movedY = targetPos.y - pf(0xCC);
		const float movedZ = targetPos.z - pf(0xD0);
		if (moved == 0.0f && movedY == 0.0f && movedZ == 0.0f)
		{
			if (outSlot)
				*outSlot = 0;
			return;
		}

		Local_48F530(thread, 0);
		if (thread && thread->HasCallStackRef())
		{
			if (outSlot)
				*outSlot = 0;
			return;
		}

		float dir[3] = {targetPos.x - pf(0xD4), targetPos.y - pf(0xD8), targetPos.z - pf(0xDC)};
		node->_86B4B0(0x1B);
		{
			//  Rotation matrix with rows (n2, n1, dir) over the
			//  identity basis constants @0x9B70B4..C0, then
			//  Helper_46BB10 into params+0xB4..0xC0 (native zeroes
			//  those words after the conversion).
			float len2 = dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2];
			if (len2 != 0.0f)
			{
				const float inv = 1.0f / sqrtf(len2);
				dir[0] *= inv;
				dir[1] *= inv;
				dir[2] *= inv;
			}
			float cx = 0.0f, cy = -dir[2], cz = dir[1];
			float cl2 = cx * cx + cy * cy + cz * cz;
			if (cl2 < 0.9f)
			{
				cx = dir[2];
				cy = 0.0f;
				cz = -dir[0];
				cl2 = cx * cx + cy * cy + cz * cz;
			}
			if (cl2 != 0.0f)
			{
				const float inv = 1.0f / sqrtf(cl2);
				cx *= inv;
				cy *= inv;
				cz *= inv;
			}
			const float nx = cy * dir[2] - cz * dir[1];
			const float ny = cz * dir[0] - cx * dir[2];
			const float nz = cx * dir[1] - cy * dir[0];
			const float m[16] = {
				nx, ny, nz, 0.0f,
				cx, cy, cz, 0.0f,
				dir[0], dir[1], dir[2], 0.0f,
				0.0f, 0.0f, 0.0f, 1.0f};
			float quat[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			Helper_46BB10(m, quat);
			pf(0xB4) = 0.0f;
			pf(0xB8) = 0.0f;
			pf(0xBC) = 0.0f;
			pf(0xC0) = 0.0f;
		}

		Vector4f jvWorld;
		if (Node* jv = ParamNode(node, 0x34))
			jv->GetWorldPos(jvWorld);
		float ldir[4] = {targetPos.x - jvWorld.x, targetPos.y - jvWorld.y, targetPos.z - jvWorld.z, 0.0f};
		if (Node* jv = ParamNode(node, 0x34))
		{
			if (Node* parent = jv->m_Parent)
				parent->ConvertDirectionFromWorldSpace((int*)ldir);
		}
		if (thread && thread->HasCallStackRef())
		{
			if (outSlot)
				*outSlot = 0;
			return;
		}
		{
			const float l2 = ldir[0] * ldir[0] + ldir[1] * ldir[1] + ldir[2] * ldir[2];
			if (l2 != 0.0f)
			{
				const float inv = 1.0f / sqrtf(l2);
				ldir[0] *= inv;
				ldir[1] *= inv;
				ldir[2] *= inv;
			}
		}
		float angle = Helper_465C90(-ldir[1]);
		if (angle < -1.0995573997497559f)
			angle = -1.0995573997497559f;
		if (angle > 0.6283185482025146f)
			angle = 0.6283185482025146f;
		node->_86B4B0(0x1A);
		{
			const float scaled = angle * -0.5f;
			pf(0xA4) = Helper_465AA0(scaled);
			pf(0xA8) = 0.0f;
			pf(0xAC) = 0.0f;
			pf(0xB0) = Helper_4659A0(scaled);
		}
		node->_86B4B0(0x1C);
		pf(0xC4) = 0.0f;
		if (outSlot)
			*outSlot = 1;
	}

	//  Purpose: paired state for method 0xD7 (@0x48F4A0; also the
	//  identical bodies @0x490B30/@0x492390 for the other two 0xD7
	//  pairs, kept distinct as registered): copies the 0x2C-byte
	//  args block and re-triggers global script 0x522 on the
	//  params+0x28 node (the AI controller link), then
	//  DecreaseStateMessageCount.
	static void Relay522(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[11] = {0};
		if (args)
			for (int i = 0; i < 11; ++i)
				buf[i] = ((const uint32_t*)args)[i];
		if (Node* target = ParamNode(node, 0x28))
			target->TriggerGlobalScript(0x522, buf);
		thread->DecreaseStateMessageCount();
	}
	static void State_48F4A0(ScriptThread* thread, void* args) { Relay522(thread, args); }
	static void State_490B30(ScriptThread* thread, void* args) { Relay522(thread, args); }
	static void State_492390(ScriptThread* thread, void* args) { Relay522(thread, args); }

	//  Purpose: paired state for method 0x161 (@0x48F700, objdump):
	//  sends -4 {node} to the Cache params+0x27C node and -6 {node}
	//  to the Cache params+0x26C node (@0x869E60), triggers 0x11E on
	//  the params+0x24/+0x28 nodes (@0x86A340), each gated on no
	//  saved callstack ref; when clear installs
	//  Handler_48F3E0 -> Handler_48F450 via StoreMethodInformation
	//  phase 0 (@48CE10, GlobalScriptsArray[88] @0xA3B904), then
	//  DecreaseStateMessageCount. Skips everything when the node's
	//  script entity params+0x20 word is zero.
	static void State_48F700(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if ((int)ParamWord(node, 0x20) != 0)
		{
			auto gate = [&]() -> bool { return thread && thread->HasCallStackRef(); };
			uint32_t bufWord = (uint32_t)(uintptr_t)node;
			SendScript(ParamNode(CacheScriptNode, 0x27C), -4, &bufWord);
			if (!gate())
			{
				bufWord = (uint32_t)(uintptr_t)node;
				SendScript(ParamNode(CacheScriptNode, 0x26C), -6, &bufWord);
				if (!gate())
				{
					if (Node* n = ParamNode(node, 0x24))
						n->TriggerGlobalScript(0x11E, nullptr);
					if (!gate())
					{
						if (Node* n = ParamNode(node, 0x28))
							n->TriggerGlobalScript(0x11E, nullptr);
						if (!gate())
							thread->StoreMethodInformation(&Handler_48F3E0, 0, &Handler_48F450,
							                               node, (Scriptbaked*)GlobalScriptsArray[88]);
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: aim/recoil thread handler @0x490520 (thread handler
	//  for methods 0xD7-third-pair/0x218-third-pair/0x266-second-pair
	//  and the tTRUTH local; objdump, jump table @0x490B0C): switch
	//  on current state 0..7 (>7 releases). State 0 adjusts 1 word,
	//  fires Helper_62E140 on params+0x40/+0x44 under Common with
	//  gated pops 1/2, snapshots Joint_Horisontal world orient into
	//  params+0x7C (journal 0x16) and Joint_Vertical orient into
	//  params+0x8C (journal 0x17), journals 0x1C, zeroes the
	//  params+0xC4 timer; states 1-3 are those gated pop entries;
	//  states 5/6 gate-pop 6 into the main tail. Main tail: when
	//  params+0xEC or +0xF0 equals 1.0 the state-7 block installs
	//  Handler_490520 -> Handler_48F450 via phase -1 (@48CDF0,
	//  GlobalScriptsArray[88]) gated on pop 7; otherwise advances
	//  params+0xC4 by Scene::TimePassed, clamps C4/params+0x9C into
	//  params+0xEC (journal 0x20) and slerps params+0x5C->+0x7C
	//  onto the params+0x30 node (@88E660), gated pop 4, clamps
	//  C4/params+0xA0 into params+0xF0 (journal 0x21) and slerps
	//  params+0x6C->+0x8C onto the params+0x34 node (@88DB20),
	//  sets state 5 and frame-waits. Release drops one stack word
	//  (DecrementStackSize) then PopFromCallstack.
	static void Handler_490520(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return ParamFloat(params, off); };
		auto gate = [&](int words) -> int {
			//  0 = continue, 1 = plain return, -1 = release.
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(words);
			if (r == -1)
				return -1;
			if (r == 1)
				return 1;
			return 0;
		};
		auto release = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto frameWaitTail = [&]() {
			thread->GetCurrentStackElement()->m_Current = 5;
			if (thread->IsSceneTimeSynced())
				thread->SetFrameWait(Scene::TotalFrames + 1);
			else
				thread->SetFrameWait(Scene::NewFrameNumber + 1);
		};
		auto slerpTo = [&](int nodeOff, int q0Off, int q1Off, float t) {
			float qbuf[4] = {0.0f, 0.0f, 0.0f, 1.0f};
			float a[4], b[4];
			for (int i = 0; i < 4; ++i)
			{
				a[i] = *(float*)&params[(q0Off + i * 4) / sizeof(uint32_t)];
				b[i] = *(float*)&params[(q1Off + i * 4) / sizeof(uint32_t)];
			}
			Helper_46C070(a, b, t);
			qbuf[0] = b[0];
			qbuf[1] = b[1];
			qbuf[2] = b[2];
			qbuf[3] = b[3];
			if (Node* tn = ParamNode(node, nodeOff))
			{
				if (nodeOff == 0x30)
					tn->SetWorldOrient(*reinterpret_cast<Orientation*>(qbuf));
				else
					tn->SetOrient(*reinterpret_cast<Orientation*>(qbuf));
			}
		};
		auto mainTail = [&]() {
			if (pf(0xEC) == 1.0f || pf(0xF0) == 1.0f)
			{
				thread->StoreMethodInformation(&Handler_490520, -1, &Handler_48F450,
				                               node, (Scriptbaked*)GlobalScriptsArray[88]);
				const int g = gate(7);
				if (g == 0)
					release();
				return;
			}
			node->_86B4B0(0x1C);
			pf(0xC4) += Scene::TimePassed;
			{
				float t = pf(0xC4) / pf(0x9C);
				if (t < 0.0f)
					t = 0.0f;
				if (t > 1.0f)
					t = 1.0f;
				node->_86B4B0(0x20);
				pf(0xEC) = t;
			}
			slerpTo(0x30, 0x5C, 0x7C, pf(0xEC));
			{
				const int g = gate(4);
				if (g < 0)
				{
					release();
					return;
				}
				if (g > 0)
					return;
			}
			{
				float t = pf(0xC4) / pf(0xA0);
				if (t < 0.0f)
					t = 0.0f;
				if (t > 1.0f)
					t = 1.0f;
				node->_86B4B0(0x21);
				pf(0xF0) = t;
			}
			slerpTo(0x34, 0x6C, 0x8C, pf(0xF0));
			frameWaitTail();
		};

		const int state = (int)thread->GetCurrentStackElement()->m_Current;
		if (state > 7)
		{
			release();
			return;
		}
		switch (state)
		{
		case 0:
		{
			thread->AdjustStackSize(1);
			int slot = (int)ParamWord(node, 0x40);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			{
				const int g = gate(1);
				if (g < 0) { release(); return; }
				if (g > 0) return;
			}
			//  fall through to state 1 entry
		}
		// fallthrough
		case 1:
		{
			int slot = (int)ParamWord(node, 0x44);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			{
				const int g = gate(2);
				if (g < 0) { release(); return; }
				if (g > 0) return;
			}
			//  fall through to state 2 entry
		}
		// fallthrough
		case 2:
		{
			int wq[4] = {0, 0, 0, 0};
			if (Node* jh = ParamNode(node, 0x30))
				jh->GetWorldOrient(wq);
			node->_86B4B0(0x16);
			for (int i = 0; i < 4; ++i)
				params[(0x7C + i * 4) / sizeof(uint32_t)] = (uint32_t)wq[i];
			{
				const int g = gate(3);
				if (g < 0) { release(); return; }
				if (g > 0) return;
			}
			//  fall through to state 3 entry
		}
		// fallthrough
		case 3:
		{
			Orientation orient(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* jv = ParamNode(node, 0x34))
				jv->GetOrient(orient);
			node->_86B4B0(0x17);
			{
				const float* of = (const float*)&orient;
				for (int i = 0; i < 4; ++i)
					params[(0x8C + i * 4) / sizeof(uint32_t)] = *(const uint32_t*)&of[i];
			}
			node->_86B4B0(0x1C);
			pf(0xC4) = 0.0f;
			mainTail();
			return;
		}
		case 4:
		{
			const int g = gate(4);
			if (g < 0) { release(); return; }
			if (g > 0) return;
			{
				float t = pf(0xC4) / pf(0xA0);
				if (t < 0.0f)
					t = 0.0f;
				if (t > 1.0f)
					t = 1.0f;
				node->_86B4B0(0x21);
				pf(0xF0) = t;
			}
			slerpTo(0x34, 0x6C, 0x8C, pf(0xF0));
			frameWaitTail();
			return;
		}
		case 5:
		case 6:
		{
			const int g = gate(6);
			if (g < 0) { release(); return; }
			if (g > 0) return;
			mainTail();
			return;
		}
		case 7:
		{
			thread->StoreMethodInformation(&Handler_490520, -1, &Handler_48F450,
			                               node, (Scriptbaked*)GlobalScriptsArray[88]);
			const int g = gate(7);
			if (g == 0)
				release();
			return;
		}
		default:
			release();
			return;
		}
	}

	//  Purpose: shell-fire thread handler @0x490BC0 (thread handler
	//  for methods 0xD7-first-pair/0x218-first-pair/0x267 and nine
	//  locals: slots 0-5 tNUMBER, slots 6-8 tVECTOR; objdump, jump
	//  table @0x492338 states 0..19): state 0 adjusts 15 words,
	//  seeds slot0/slot1 = 0.25, copies params+0x5C->+0x7C and
	//  +0x6C->+0x8C (journals 0x16/0x17), zeroes slots 2/3, sets
	//  slot4 = params+0xFC*0.5, slot5 = 0, fires Helper_62E110 on
	//  params+0x40/+0x44 under Common with gated pops 1/2. Main:
	//  when params+0x2C is zero triggers 0x267 (gated pop 3); the
	//  slot1 timer advances by Scene::TimePassed and on expiry
	//  resets, runs Local_48F7C0 and on its success snapshots the
	//  joint orients (gated pop 4); advances params+0xC4, clamps
	//  into params+0xEC (journal 0x20) slerping +0x5C->+0x7C onto
	//  the params+0x30 node, gated pop 5, clamps C4/params+0xA0
	//  into params+0xF0 (journal 0x21) slerping +0x6C->+0x8C onto
	//  the params+0x34 node (@88DB20); slots 3/2 timers +=
	//  TimePassed, and slot2 expiry (>= params+0xFC) steps the
	//  params+0x38/+0x40/+0x3C nodes to their snapshot z values,
	//  snapshots the params+0x40 world pos into slot8, gated
	//  pop 6; slot7 = slot6 + 2*ConvertDirectionToWorldSpace
	//  (tBuiltin GetInVector) on the params+0x40 node, gated
	//  pop 7; polls property 0xBCD on the params+0xF4 node and
	//  TriggerScript(0x48, 0xD6, 16-word msg) with {slot6, slot7-
	//  slot6, node, params+0x104, 1, 1.0, params+0x108, +0x10C,
	//  +0x110, 0, 1.0, 0}, gated pop 8; fires 0x42B-style
	//  TriggerScript(0x4A, 0xFC, {params+0x50, 1}) and {params+
	//  0x48, 5} on the Cache params+0x3F0 list65 elements at
	//  scale*0x94/0x9C (journal 0xDC on Cache), gated pops 9/a;
	//  Rand_integer{0,7} into the params+0x40 node's property
	//  0x2D, sets property 0x28 = 1.0, zeroes slot3, triggers
	//  0xE6 {params+0x114, -1} on params+0x58, gated pop b; fades
	//  property 0x28 by clamp01(1 - slot3/params+0xF8) when
	//  nonzero; slot4 expiry repeats the z-step with the 0x118/
	//  0x11C snapshots onto params+0x3C/+0x44/+0x38 and the
	//  params+0x44 world pos into slot8, gated pop c; slot7 =
	//  slot8 + 2*dir gated pop d; the 0xD6 msg with slot8/gated
	//  pop e; the two 0xFC sends with params+0x54/+0x4C gated
	//  pops f/10; Rand/property 0x2D+0x28 on the params+0x44 node,
	//  slot5 = 0, 0xE6 trigger gated pop 11; fade on the
	//  params+0x44 node; sets state 0x12 and frame-waits. States
	//  18/19 gate-pop 0x13 into the main block. Release drops the
	//  15-word frame (StackSize -= 15) then PopFromCallstack.
	static void Handler_490BC0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return ParamFloat(params, off); };
		auto pw = [&](int off) -> uint32_t& { return params[off / sizeof(uint32_t)]; };
		auto slotF = [&](int idx) -> float& { return *(float*)&thread->CurrentLocalSlot(idx); };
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
		auto release = [&]() {
			for (int i = 0; i < 0xF; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto frameWaitTail = [&]() {
			thread->GetCurrentStackElement()->m_Current = 0x12;
			if (thread->IsSceneTimeSynced())
				thread->SetFrameWait(Scene::TotalFrames + 1);
			else
				thread->SetFrameWait(Scene::NewFrameNumber + 1);
		};
		auto clamp01 = [](float v) -> float {
			if (v < 0.0f)
				return 0.0f;
			if (v > 1.0f)
				return 1.0f;
			return v;
		};
		auto slerpSet = [&](int nodeOff, int q0Off, int q1Off, float t, bool world) {
			float a[4], b[4];
			for (int i = 0; i < 4; ++i)
			{
				a[i] = *(float*)&params[(q0Off + i * 4) / sizeof(uint32_t)];
				b[i] = *(float*)&params[(q1Off + i * 4) / sizeof(uint32_t)];
			}
			Helper_46C070(a, b, t);
			float qb[4] = {b[0], b[1], b[2], b[3]};
			if (Node* tn = ParamNode(node, nodeOff))
			{
				if (world)
					tn->SetWorldOrient(*reinterpret_cast<Orientation*>(qb));
				else
					tn->SetOrient(*reinterpret_cast<Orientation*>(qb));
			}
		};
		//  Local slot word offsets: numbers 0..5, vec slots at
		//  word 6 (3w), word 9 (3w), word 12 (3w).
		auto vec3 = [&](int wordOff, int comp) -> float& {
			return *(float*)&thread->CurrentLocalSlot(wordOff + comp);
		};

		const int state = (int)thread->GetCurrentStackElement()->m_Current;
		if (state > 0x13)
		{
			release();
			return;
		}

		auto doMsg48 = [&](int srcVecWord) {
			const float oneF = 1.0f;
			Node* target = nullptr;
			{
				uint32_t out = 0;
				if (Node* pn = ParamNode(node, 0xF4))
					pn->GetScriptEntityPropertyValue(0xBCD, (uint8_t*)&out);
				target = (Node*)(uintptr_t)out;
			}
			uint32_t msg[16] = {0};
			msg[0] = *(uint32_t*)&vec3(srcVecWord, 0);
			msg[1] = *(uint32_t*)&vec3(srcVecWord, 1);
			msg[2] = *(uint32_t*)&vec3(srcVecWord, 2);
			//  native computes slot7-slot6 into msg[3..5]
			{
				float dx = vec3(9, 0) - vec3(srcVecWord, 0);
				float dy = vec3(9, 1) - vec3(srcVecWord, 1);
				float dz = vec3(9, 2) - vec3(srcVecWord, 2);
				msg[3] = *(const uint32_t*)&dx;
				msg[4] = *(const uint32_t*)&dy;
				msg[5] = *(const uint32_t*)&dz;
			}
			msg[6] = (uint32_t)(uintptr_t)node;
			msg[7] = pw(0x104);
			msg[8] = 1;
			msg[9] = *(const uint32_t*)&oneF;
			msg[10] = pw(0x108);
			msg[11] = pw(0x10C);
			msg[12] = pw(0x110);
			msg[13] = 0;
			msg[14] = *(const uint32_t*)&oneF;
			msg[15] = 0;
			if (target)
				target->TriggerScript(0x48, 0xD6, (const uint8_t*)msg);
		};
		auto doSendFC = [&](int paramOff, uint32_t word1, uint32_t imm) {
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			uint32_t pair[2] = {pw(paramOff), word1};
			DataType* lt = (DataType*)GlobalScriptsArray[65];
			uint32_t tgt = ListWordByScaleImm(ParamWord(CacheScriptNode, 0x3F0), lt, (int)imm);
			if (tgt)
				((Node*)(uintptr_t)tgt)->TriggerScript(0x4A, 0xFC, (const uint8_t*)pair);
		};
		auto doRandProps = [&](int nodeOff, int slotIdx) {
			int riBuf[2] = {0, 7};
			if (tBuiltin)
				tBuiltin->Rand_integer(riBuf);
			if (Node* tn = ParamNode(node, nodeOff))
			{
				tn->CallPropertySetter(0x2D, &riBuf[0]);
				const float one = 1.0f;
				tn->CallPropertySetter(0x28, &one);
			}
			slotF(slotIdx) = 0.0f;
			uint32_t pair[2] = {pw(0x114), (uint32_t)-1};
			if (Node* tn = ParamNode(node, 0x58))
				tn->TriggerGlobalScript(0xE6, pair);
		};
		auto doFade = [&](int nodeOff, int slotIdx) {
			float polled = 0.0f;
			if (Node* tn = ParamNode(node, nodeOff))
				tn->GetScriptEntityPropertyValue(0x28, (uint8_t*)&polled);
			if (polled != 0.0f)
			{
				float v = clamp01(1.0f - slotF(slotIdx) / pf(0xF8));
				if (Node* tn = ParamNode(node, nodeOff))
					tn->CallPropertySetter(0x28, &v);
			}
		};
		auto zStep = [&](int nodeOffA, float zA, int nodeOffB, float zB, int nodeOffC, float zC, int slotVecWord) {
			auto stepOne = [&](int nodeOff, float z) {
				Vector4f p;
				Node* tn = ParamNode(node, nodeOff);
				if (!tn)
					return;
				tn->GetPos(p);
				p.z = z;
				p.a = 0.0f;
				tn->SetPos(p);
			};
			stepOne(nodeOffA, zA);
			stepOne(nodeOffB, zB);
			stepOne(nodeOffC, zC);
			Vector4f wp;
			if (Node* tn = ParamNode(node, nodeOffB))
				tn->GetWorldPos(wp);
			vec3(slotVecWord, 0) = wp.x;
			vec3(slotVecWord, 1) = wp.y;
			vec3(slotVecWord, 2) = wp.z;
		};

		//  States 18/19 enter at the pop-0x13 gate then main.
		auto mainEntry = [&]() -> bool {
			//  returns false when the handler must return now.
			if (ParamWord(node, 0x2C) == 0)
			{
				node->TriggerGlobalScript(0x267, nullptr);
				const int g = gate(3);
				if (g < 0) { release(); return false; }
				if (g > 0) return false;
			}
			if (slotF(1) < slotF(0))
			{
				slotF(1) += Scene::TimePassed;
			}
			else
			{
				slotF(1) = 0.0f;
				int outFlag = 0;
				ScriptThread::CurrentScriptNode = node;
				Local_48F7C0(thread, &outFlag);
				if (outFlag != 0)
				{
					int wq[4] = {0, 0, 0, 0};
					if (Node* jh = ParamNode(node, 0x30))
						jh->GetWorldOrient(wq);
					node->_86B4B0(0x16);
					for (int i = 0; i < 4; ++i)
						params[(0x7C + i * 4) / sizeof(uint32_t)] = (uint32_t)wq[i];
					{
						const int g = gate(4);
						if (g < 0) { release(); return false; }
						if (g > 0) return false;
					}
					Orientation orient(0.0f, 0.0f, 0.0f, 0.0f);
					if (Node* jv = ParamNode(node, 0x34))
						jv->GetOrient(orient);
					node->_86B4B0(0x17);
					{
						const float* of = (const float*)&orient;
						for (int i = 0; i < 4; ++i)
							params[(0x8C + i * 4) / sizeof(uint32_t)] = *(const uint32_t*)&of[i];
					}
				}
			}
			return true;
		};
		auto mainMid = [&]() {
			node->_86B4B0(0x1C);
			pf(0xC4) += Scene::TimePassed;
			pf(0xEC) = clamp01(pf(0xC4) / pf(0x9C));
			node->_86B4B0(0x20);
			pf(0xEC) = pf(0xEC);
			slerpSet(0x30, 0x5C, 0x7C, pf(0xEC), true);
		};
		auto mainMid2 = [&]() {
			pf(0xF0) = clamp01(pf(0xC4) / pf(0xA0));
			node->_86B4B0(0x21);
			pf(0xF0) = pf(0xF0);
			slerpSet(0x34, 0x6C, 0x8C, pf(0xF0), false);
		};

		switch (state)
		{
		case 0:
		{
			thread->AdjustStackSize(0xF);
			slotF(0) = 0.25f;
			slotF(1) = 0.25f;
			node->_86B4B0(0x16);
			for (int i = 0; i < 4; ++i)
				pw(0x7C + i * 4) = pw(0x5C + i * 4);
			node->_86B4B0(0x17);
			for (int i = 0; i < 4; ++i)
				pw(0x8C + i * 4) = pw(0x6C + i * 4);
			slotF(2) = 0.0f;
			slotF(3) = 0.0f;
			slotF(4) = pf(0xFC) * 0.5f;
			slotF(5) = 0.0f;
			int slot = (int)pw(0x40);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
			{
				const int g = gate(1);
				if (g < 0) { release(); return; }
				if (g > 0) return;
			}
			//  fallthrough state 1
		}
		// fallthrough
		case 1:
		{
			int slot = (int)pw(0x44);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
			{
				const int g = gate(2);
				if (g < 0) { release(); return; }
				if (g > 0) return;
			}
			if (!mainEntry())
				return;
			break;
		}
		case 2:
		{
			const int g = gate(2);
			if (g < 0) { release(); return; }
			if (g > 0) return;
			if (!mainEntry())
				return;
			break;
		}
		case 3:
		{
			const int g = gate(3);
			if (g < 0) { release(); return; }
			if (g > 0) return;
			if (slotF(1) < slotF(0))
				slotF(1) += Scene::TimePassed;
			else
			{
				slotF(1) = 0.0f;
				int outFlag = 0;
				ScriptThread::CurrentScriptNode = node;
				Local_48F7C0(thread, &outFlag);
				if (outFlag != 0)
				{
					int wq[4] = {0, 0, 0, 0};
					if (Node* jh = ParamNode(node, 0x30))
						jh->GetWorldOrient(wq);
					node->_86B4B0(0x16);
					for (int i = 0; i < 4; ++i)
						params[(0x7C + i * 4) / sizeof(uint32_t)] = (uint32_t)wq[i];
					const int g2 = gate(4);
					if (g2 < 0) { release(); return; }
					if (g2 > 0) return;
					Orientation orient(0.0f, 0.0f, 0.0f, 0.0f);
					if (Node* jv = ParamNode(node, 0x34))
						jv->GetOrient(orient);
					node->_86B4B0(0x17);
					{
						const float* of = (const float*)&orient;
						for (int i = 0; i < 4; ++i)
							params[(0x8C + i * 4) / sizeof(uint32_t)] = *(const uint32_t*)&of[i];
					}
				}
			}
			break;
		}
		case 4:
		{
			const int g = gate(4);
			if (g < 0) { release(); return; }
			if (g > 0) return;
			break;
		}
		case 5:
		{
			const int g = gate(5);
			if (g < 0) { release(); return; }
			if (g > 0) return;
			break;
		}
		case 6:
		case 7:
		case 8:
		case 9:
		case 10:
		case 0xB:
		case 0xC:
		case 0xD:
		case 0xE:
		case 0xF:
		case 0x10:
		case 0x11:
		{
			const int g = gate(state);
			if (g < 0) { release(); return; }
			if (g > 0) return;
			break;
		}
		case 0x12:
		{
			//  native state 18 gate is pop(0x13) at 0x490D28.
		}
		// fallthrough
		case 0x13:
		default:
		{
			const int g = gate(0x13);
			if (g < 0) { release(); return; }
			if (g > 0) return;
			if (!mainEntry())
				return;
			break;
		}
		}

		//  Converged main flow (states >= 1 fallthrough in native
		//  order): timer clamp/slerp pair, slot timers, z-steps,
		//  messages and fades in native sequence.
		mainMid();
		{
			const int g = gate(5);
			if (g < 0) { release(); return; }
			if (g > 0) return;
		}
		mainMid2();
		slotF(2) += Scene::TimePassed;
		slotF(3) += Scene::TimePassed;
		slotF(4) += Scene::TimePassed;
		slotF(5) += Scene::TimePassed;
		bool stepped = false;
		if (slotF(2) >= pf(0xFC))
		{
			stepped = true;
			slotF(2) -= pf(0xFC);
			zStep(0x38, pf(0x11C) - pf(0x120), 0x40, pf(0x11C), 0x3C, pf(0x118), 12);
		}
		node->_86B4B0(0x1C);
		{
			const int g = gate(6);
			if (g < 0) { release(); return; }
			if (g > 0) return;
		}
		{
			Vector4f dirVec;
			if (tBuiltin)
				tBuiltin->GetInVector(dirVec);
			if (Node* tn = ParamNode(node, 0x40))
				tn->ConvertDirectionToWorldSpace((int*)&dirVec);
			vec3(9, 0) = dirVec.x + vec3(6, 0) * 2.0f;
			vec3(9, 1) = dirVec.y + vec3(6, 1) * 2.0f;
			vec3(9, 2) = dirVec.z + vec3(6, 2) * 2.0f;
		}
		{
			const int g = gate(7);
			if (g < 0) { release(); return; }
			if (g > 0) return;
		}
		doMsg48(6);
		{
			const int g = gate(8);
			if (g < 0) { release(); return; }
			if (g > 0) return;
		}
		doSendFC(0x50, 1, 0x94);
		{
			const int g = gate(9);
			if (g < 0) { release(); return; }
			if (g > 0) return;
		}
		doSendFC(0x48, 5, 0x9C);
		{
			const int g = gate(0xA);
			if (g < 0) { release(); return; }
			if (g > 0) return;
		}
		doRandProps(0x40, 3);
		{
			const int g = gate(0xB);
			if (g < 0) { release(); return; }
			if (g > 0) return;
		}
		if (!stepped)
		{
			//  native jb at the slot2 test skips to the fade tail.
		}
		doFade(0x40, 3);
		if (slotF(4) >= pf(0xFC))
		{
			slotF(4) -= pf(0xFC);
			zStep(0x3C, pf(0x118) - pf(0x120), 0x44, pf(0x118), 0x38, pf(0x11C), 12);
			{
				const int g = gate(0xC);
				if (g < 0) { release(); return; }
				if (g > 0) return;
			}
			{
				Vector4f dirVec;
				if (tBuiltin)
					tBuiltin->GetInVector(dirVec);
				if (Node* tn = ParamNode(node, 0x44))
					tn->ConvertDirectionToWorldSpace((int*)&dirVec);
				vec3(9, 0) = vec3(12, 0) + dirVec.x * 2.0f;
				vec3(9, 1) = vec3(12, 1) + dirVec.y * 2.0f;
				vec3(9, 2) = vec3(12, 2) + dirVec.z * 2.0f;
			}
			{
				const int g = gate(0xD);
				if (g < 0) { release(); return; }
				if (g > 0) return;
			}
			doMsg48(12);
			{
				const int g = gate(0xE);
				if (g < 0) { release(); return; }
				if (g > 0) return;
			}
			doSendFC(0x54, 1, 0x94);
			{
				const int g = gate(0xF);
				if (g < 0) { release(); return; }
				if (g > 0) return;
			}
			doSendFC(0x4C, 5, 0x9C);
			{
				const int g = gate(0x10);
				if (g < 0) { release(); return; }
				if (g > 0) return;
			}
			doRandProps(0x44, 5);
			{
				const int g = gate(0x11);
				if (g < 0) { release(); return; }
				if (g > 0) return;
			}
			doFade(0x44, 5);
		}
		frameWaitTail();
	}

	//  Purpose: shell-cycle local @0x492450 (registered tEntity
	//  local; thread handler pair for methods 0x218/0xD7 via the
	//  phase -1 stores; objdump, jump table @0x49289C states
	//  0..9): state 0 adjusts 1 word, fires Helper_62E140 on
	//  params+0x40/+0x44 under Common (gated pops 1/2); state 2
	//  reads the Cache params+0x408/Global[203] element at
	//  scale*5 into params+0x114, triggers 0xE6 {elem, -1} on the
	//  params+0x58 node (gated pop 3); state 3/4 attempt the
	//  Cache params+0x3F0/Global65 list elements at scale*0x6C
	//  then scale*0x2C into slot0, each (when nonzero) triggering
	//  0xF6 with {GetWorldPos(params+0x34 node), GetWorldOrient
	//  (Common params+0x84 node)} (gated pops 4/5); sends -3
	//  {node, slot0, node, 0, 2.0, 0, -1.0} to the Cache params+
	//  0x254 node's params+0x18 node (gated pop 6); sets the user
	//  type to GetUserType()-64 (@48F390/@48F3A0), sends -8 {node}
	//  to the Cache params+0x254 node's params+0x26C node (gated
	//  pop 7); sets state 8 and sleeps forever. State 9 gate-pops
	//  9 into the release tail (drop 1 stack word, PopFromCallstack).
	static void Local_492450(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pw = [&](int off) -> uint32_t& { return params[off / sizeof(uint32_t)]; };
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
		auto release = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto& slot0 = thread->CurrentLocalSlot(0);

		const int state = (int)thread->GetCurrentStackElement()->m_Current;
		if (state > 9)
		{
			release();
			return;
		}
		if (state == 8)
		{
			thread->GetCurrentStackElement()->m_Current = 8;
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		if (state == 9)
		{
			const int g = gate(9);
			if (g == 0)
				release();
			return;
		}
		switch (state)
		{
		case 0:
		{
			thread->AdjustStackSize(1);
			int slot = (int)pw(0x40);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			{
				const int g = gate(1);
				if (g < 0) { release(); return; }
				if (g > 0) return;
			}
		}
		// fallthrough
		case 1:
		{
			int slot = (int)pw(0x44);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			{
				const int g = gate(2);
				if (g < 0) { release(); return; }
				if (g > 0) return;
			}
		}
		// fallthrough
		case 2:
		{
			Node* listNode = ParamNode(CacheScriptNode, 0x408);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xE2);
			node->_86B4B0(0x2A);
			uint32_t elem = 0;
			{
				DataType* lt = (DataType*)GlobalScriptsArray[203];
				const uint32_t lw = (uint32_t)(uintptr_t)listNode;
				const uint32_t base0 = ListWordAt(lw, (uint32_t)(ListElemScale(lt) * 5));
				if (base0 && base0 >= 0x1000000)
				{
					const uint32_t m1 = *(const uint32_t*)(uintptr_t)(base0 + 4);
					if (m1 && m1 >= 0x1000000)
					{
						const uint32_t m2 = *(const uint32_t*)(uintptr_t)(m1 + 4);
						if (m2 && m2 >= 0x1000000)
							elem = *(const uint32_t*)(uintptr_t)m2;
					}
				}
			}
			pw(0x114) = elem;
			{
				uint32_t pair[2] = {elem, (uint32_t)-1};
				if (Node* tn = ParamNode(node, 0x58))
					tn->TriggerGlobalScript(0xE6, pair);
			}
			{
				const int g = gate(3);
				if (g < 0) { release(); return; }
				if (g > 0) return;
			}
		}
		// fallthrough
		case 3:
		case 4:
		case 5:
		case 6:
		case 7:
		case 8:
		case 9:
		default:
			break;
		}

		//  The two list-element attempts (states 3 and the
		//  scale*0x2C retry at 0x492692), gated pops 4/5.
		auto attempt = [&](uint32_t imm) -> int {
			Node* listNodeWord = ParamNode(CacheScriptNode, 0x3F0);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			DataType* lt = (DataType*)GlobalScriptsArray[65];
			const uint32_t lw = (uint32_t)(uintptr_t)listNodeWord;
			slot0 = (int)ListWordByScaleImm(lw, lt, (int)imm);
			if (slot0 != 0)
			{
				Vector4f wp;
				if (Node* tn = ParamNode(node, 0x34))
					tn->GetWorldPos(wp);
				int wq[4] = {0, 0, 0, 0};
				if (Node* cn = ParamNode(CommonScriptNode, 0x84))
					cn->GetWorldOrient(wq);
				float msg[8] = {wp.x, wp.y, wp.z, wp.a,
					(float)wq[0], (float)wq[1], (float)wq[2], (float)wq[3]};
				//  native stores wq as raw words; reinterpret.
				uint32_t* mw = (uint32_t*)msg;
				mw[3] = 0;
				mw[4] = (uint32_t)wq[0];
				mw[5] = (uint32_t)wq[1];
				mw[6] = (uint32_t)wq[2];
				mw[7] = (uint32_t)wq[3];
				((Node*)(uintptr_t)(uint32_t)slot0)->TriggerGlobalScript(0xF6, msg);
			}
			return 0;
		};
		attempt(0x6C);
		{
			const int g = gate(4);
			if (g < 0) { release(); return; }
			if (g > 0) return;
		}
		attempt(0x2C);
		if (slot0 != 0)
		{
			{
				const int g = gate(5);
				if (g < 0) { release(); return; }
				if (g > 0) return;
			}
			Node* cache254ParamsNode = nullptr;
			if (Node* c254 = ParamNode(CacheScriptNode, 0x254))
				cache254ParamsNode = ParamNode(c254, 0x18);
			const float twoF = 2.0f;
			const float negOneF = -1.0f;
			uint32_t buf[7] = {0};
			buf[0] = (uint32_t)(uintptr_t)node;
			buf[1] = (uint32_t)slot0;
			buf[2] = (uint32_t)(uintptr_t)node;
			buf[3] = 0;
			buf[4] = *(const uint32_t*)&twoF;
			buf[5] = 0;
			buf[6] = *(const uint32_t*)&negOneF;
			SendScript(cache254ParamsNode, -3, buf);
			{
				const int g = gate(6);
				if (g < 0) { release(); return; }
				if (g > 0) return;
			}
		}
		node->SetUserType((int)node->GetUserType() - 0x40);
		{
			Node* c254 = ParamNode(CacheScriptNode, 0x254);
			uint32_t bufWord = (uint32_t)(uintptr_t)node;
			SendScript(ParamNode(c254, 0x26C), -8, &bufWord);
			{
				const int g = gate(7);
				if (g < 0) { release(); return; }
				if (g > 0) return;
			}
		}
		thread->GetCurrentStackElement()->m_Current = 8;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: paired state for method 0x13A (@0x493250, objdump):
	//  runs Local_4928D0 (sub-node resolution); when it reports
	//  failure (*outSlot == 0) journals 5 on the current node and
	//  zeroes params+0x20, then DecreaseStateMessageCount.
	static void State_493250(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int outFlag = 0;
		Local_4928D0(thread, &outFlag);
		if (outFlag == 0 && node && node->m_Parameters)
		{
			node->_86B4B0(5);
			node->m_Parameters[0x20 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state installing Handler_48F450 ->
	//  Local_492450 (method 0x218 second pair, @0x4932A0; objdump):
	//  StoreMethodInformation phase -1 (@48CDF0) with
	//  GlobalScriptsArray[88], then the DecreaseStateMessageCount tail.
	static void State_4932A0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_48F450, -1, &Local_492450,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[88]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x266 first pair
	//  (@0x4932D0, objdump): journals 8 on the current node, stores
	//  args[0] into params+0x2C, installs Handler_48F450 ->
	//  Handler_490BC0 via phase -1 (@48CDF0, GlobalScriptsArray[88]),
	//  then the DecreaseStateMessageCount tail.
	static void State_4932D0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(8);
			if (node->m_Parameters && args)
				node->m_Parameters[0x2C / sizeof(uint32_t)] = *(const uint32_t*)args;
		}
		thread->StoreMethodInformation(&Handler_48F450, -1, &Handler_490BC0,
		                               node, (Scriptbaked*)GlobalScriptsArray[88]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state installing Handler_490520 ->
	//  Local_492450 (method 0x218 third pair, @0x493320; objdump):
	//  StoreMethodInformation phase -1 (@48CDF0) with
	//  GlobalScriptsArray[88], then DecreaseStateMessageCount.
	static void State_493320(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_490520, -1, &Local_492450,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[88]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x266 second pair
	//  (@0x493350, objdump): journals 8, stores args[0] into
	//  params+0x2C, installs Handler_490520 -> Handler_490BC0 via
	//  phase -1 (@48CDF0, GlobalScriptsArray[88]), then
	//  DecreaseStateMessageCount.
	static void State_493350(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(8);
			if (node->m_Parameters && args)
				node->m_Parameters[0x2C / sizeof(uint32_t)] = *(const uint32_t*)args;
		}
		thread->StoreMethodInformation(&Handler_490520, -1, &Handler_490BC0,
		                               node, (Scriptbaked*)GlobalScriptsArray[88]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state installing Handler_490BC0 ->
	//  Local_492450 (method 0x218 first pair, @0x4933A0; objdump):
	//  StoreMethodInformation phase -1 (@48CDF0) with
	//  GlobalScriptsArray[88], then DecreaseStateMessageCount.
	static void State_4933A0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_490BC0, -1, &Local_492450,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[88]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state installing Handler_490BC0 ->
	//  Handler_490520 (method 0x267, @0x492420; objdump):
	//  StoreMethodInformation phase -1 (@48CDF0) with
	//  GlobalScriptsArray[88], then the DecreaseStateMessageCount tail.
	static void State_492420(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_490BC0, -1, &Handler_490520,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[88]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("AA_chain_gun", "Node", false, true);
		inst->AddMember(0x373, (char*)"4", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0x2a8, (char*)"2", 0);
		inst->AddMember(0x1294, (char*)"false", 0);
		inst->AddMember(0x1295, (char*)"100.000000", 0);
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x625, nullptr, 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0xbd1, nullptr, 0);
		inst->AddMember(0x1296, nullptr, 0);
		inst->AddMember(0x1297, nullptr, 0);
		inst->AddMember(0x1298, nullptr, 0);
		inst->AddMember(0x1299, nullptr, 0);
		inst->AddMember(0x129a, nullptr, 0);
		inst->AddMember(0x129b, nullptr, 0);
		inst->AddMember(0x129c, nullptr, 0);
		inst->AddMember(0x129d, nullptr, 0);
		inst->AddMember(0x129e, nullptr, 0);
		inst->AddMember(0x129f, nullptr, 0);
		inst->AddMember(0x7d7, nullptr, 0);
		inst->AddMember(0x12a0, nullptr, 0);
		inst->AddMember(0x12a1, nullptr, 0);
		inst->AddMember(0x12a2, nullptr, 0);
		inst->AddMember(0x12a3, nullptr, 0);
		inst->AddMember(0x12a4, nullptr, 0);
		inst->AddMember(0x12a5, nullptr, 0);
		inst->AddMember(0x12a6, nullptr, 0);
		inst->AddMember(0x12a7, nullptr, 0);
		inst->AddMember(0x12a8, nullptr, 0);
		inst->AddMember(0xa5c, nullptr, 0);
		inst->AddMember(0x12a9, nullptr, 0);
		inst->AddMember(0x12aa, nullptr, 0);
		inst->AddMember(0x12ab, nullptr, 0);
		inst->AddMember(0x12ac, nullptr, 0);
		inst->AddMember(0x12ad, nullptr, 0);
		inst->AddMember(0xe4d, nullptr, 0);
		inst->AddMember(0x12ae, nullptr, 0);
		inst->AddMember(0x1132, nullptr, 0);
		inst->AddMember(0x1155, nullptr, 0);
		inst->AddMember(0x1134, nullptr, 0);
		inst->AddMember(0x1d9, nullptr, 0);
		inst->AddMember(0x1138, nullptr, 0);
		inst->AddMember(0x1156, nullptr, 0);
		inst->AddMember(0x12af, nullptr, 0);
		inst->AddMember(0x12b0, nullptr, 0);
		inst->AddMember(0x12b1, nullptr, 0);
		inst->SetField60(&Handler_48F3E0);
		inst->AddMethod(0xd7, &Handler_490BC0, &State_492390);
		inst->AddMethod(0xd7, &Handler_48F450, &State_48F4A0);
		inst->AddMethod(0xd7, &Handler_490520, &State_490B30);
		inst->AddMethod(0x13a, &Handler_48F3E0, &State_493250);
		inst->AddMethod(0x161, &Handler_48F3E0, &State_48F700);
		inst->AddMethod(0x218, &Handler_490BC0, &State_4933A0);
		inst->AddMethod(0x218, &Handler_48F450, &State_4932A0);
		inst->AddMethod(0x218, &Handler_490520, &State_493320);
		inst->AddMethod(0x266, &Handler_48F450, &State_4932D0);
		inst->AddMethod(0x266, &Handler_490520, &State_493350);
		inst->AddMethod(0x267, &Handler_490BC0, &State_492420);
		inst->AddLocal(&Handler_48F3E0, nullptr);
		inst->AddLocal(&Handler_48F450, nullptr);
		inst->AddLocal(&Handler_490520, tTRUTH);
		inst->AddLocal(&Handler_490BC0, tNUMBER);
		inst->AddLocal(&Handler_490BC0, tNUMBER);
		inst->AddLocal(&Handler_490BC0, tNUMBER);
		inst->AddLocal(&Handler_490BC0, tNUMBER);
		inst->AddLocal(&Handler_490BC0, tNUMBER);
		inst->AddLocal(&Handler_490BC0, tNUMBER);
		inst->AddLocal(&Handler_490BC0, tVECTOR);
		inst->AddLocal(&Handler_490BC0, tVECTOR);
		inst->AddLocal(&Handler_490BC0, tVECTOR);
		inst->AddLocal(&Local_492450, tEntity);
		inst->CalculateSize();
		return inst;
	};
};

AA_chain_gun::Create();
