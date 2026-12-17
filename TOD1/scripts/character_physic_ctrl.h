class character_physic_ctrl : public Scriptbaked
{
public:
	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (bird_root SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: true when the pointer is a node currently in the
	//  asset manager's node lists. Guards raw param-slot targets:
	//  template nodes (e.g. EnemyResources/AICharacter1/PhysicCtrl
	//  hit by init_cache's start walk) still carry serialized ids
	//  in Node-valued slots (observed 0x102195) where native holds
	//  an already-resolved pointer; master_mission_ctrl
	//  IsRegisteredNode precedent.
	static bool IsRegisteredNode(Node* node)
	{
		if (!node || !g_AssetManager)
			return false;
		for (int b = 0; b < 6; ++b)
			for (Entity* e : g_AssetManager->m_NodesList[b])
				if ((Node*)e == node)
					return true;
		return false;
	}

	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (native passes an uninitialized stack slot; missing
	//  properties leave zero here, master_mission_ctrl precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: VM pair helper @0x62E110 (the @0x44F946 thunk body at
	//  @0x62E115; barrel_respawn_manager Helper_62E110): clear the
	//  target node's Disable bit via SetFlags(flags & 0xFFE), unless
	//  the CommonScriptNode parameter at +0x88 is set. Operates on
	//  *targetSlot as a Node*; the thread argument is unused and
	//  CurrentScriptNode has been set to CommonScriptNode by the
	//  caller (Helper_579EB0).
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		if (CommonScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: CollisionSphere::SetRadius (@0x571980, reached
	//  through the SecuROM thunk at its entry; body @0x571985):
	//  journals property 10 (tNUMBER) at the radius float (+0x64,
	//  CollisionSphere::m_Radius), assigns the incoming float,
	//  then calls the vtable+0x14 slot (Instantiate()). Modelled
	//  via the raw +0x64 offset / Node::Instantiate because
	//  CollisionSphere.h is not included in this translation unit
	//  (native semantics identical to CollisionSphere::SetRadius).
	static void SetRadius_571980(Node* target, float value)
	{
		if (!target)
			return;
		float* radius = reinterpret_cast<float*>((char*)target + 0x64);
		target->StoreProperty(10, radius, tNUMBER);
		*radius = value;
		target->Instantiate();
	}

	//  Purpose: CollisionSphere::SetCollisionFlags (@0x5719B0):
	//  journals property 12 (tINTEGER) with a copy of the current
	//  flags byte (+0x68, CollisionSphere::m_CollisionFlags),
	//  assigns the low byte of the incoming flags word, then
	//  calls Instantiate() (vtable+0x14). Modelled via the raw
	//  +0x68 offset (native semantics identical to
	//  CollisionSphere::SetCollisionFlags).
	static void SetCollisionFlags_5719B0(Node* target, int flags)
	{
		if (!target)
			return;
		uint8_t* flagByte = reinterpret_cast<uint8_t*>((char*)target + 0x68);
		uint8_t current = *flagByte;
		target->StoreProperty(12, &current, tINTEGER);
		*flagByte = (uint8_t)flags;
		target->Instantiate();
	}

	//  Purpose: AnimLayer::SetSpeedMultiplier (@0x5010A0) applied
	//  to a params-stored AnimLayer node: when the multiplier at
	//  +0x8C (AnimLayer::SpeedMultiplier) differs, journals
	//  property 31 (tNUMBER), then assigns. Modelled via the raw
	//  +0x8C offset because AnimLayer.h is not included in this
	//  translation unit (native semantics identical).
	static void SetSpeedMultiplier_5010A0(Node* animLayer, float value)
	{
		if (!animLayer)
			return;
		float* speed = reinterpret_cast<float*>((char*)animLayer + 0x8C);
		if (*speed != value)
			animLayer->StoreProperty(31, speed, tNUMBER);
		*speed = value;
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

	//  Purpose: quat -> axis-angle extraction (@0x46BA10,
	//  ECX = quat): when -1 < w < 1, angle = 2*acos(w) and
	//  axis = xyz/sqrt(1-w*w) (axis[3] = w); otherwise
	//  angle = 0 and axis = (1,0,0,0) (camera_system copy;
	//  libm acosf substituted for the native CRT leaf).
	static void Helper_46BA10(const float* quat, float* angleOut, float* axisOut)
	{
		const float w = quat[3];
		if (w < 1.0f && -1.0f < w)
		{
			*angleOut = 2.0f * acosf(w);
			const float inv = 1.0f / sqrtf(1.0f - w * w);
			axisOut[0] = quat[0] * inv;
			axisOut[1] = quat[1] * inv;
			axisOut[2] = quat[2] * inv;
			axisOut[3] = w;
		}
		else
		{
			*angleOut = 0.0f;
			axisOut[0] = 1.0f;
			axisOut[1] = 0.0f;
			axisOut[2] = 0.0f;
			axisOut[3] = 0.0f;
		}
	}

	//  Purpose: matrix-to-quaternion conversion (@0x46BB10,
	//  trace/diagonal branch selection; bird_aictrl
	//  precedent for the exact branch layout). Input is a
	//  4x4 row-major matrix (16 floats), output the
	//  quaternion (x,y,z,w) written to out4.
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

	//  Purpose: quaternion slerp (@0x46C070, ECX = out
	//  buffer, in place on q1): interpolates q0 -> q1 by
	//  t (bird_aictrl/camera_basic_ai Helper_46C070 ports,
	//  libm acosf/sinf substituted for the native CRT
	//  leaves).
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


	//  Purpose: read a node's LOD fade factor (@0x571950,
	//  thiscall returning float in ST0): byte at
	//  QuadTree+0x52 (AuxQuadTree::m_LodFade) scaled by
	//  1/255 ([0x9B38E8]); zero when the node has no quad tree.
	//  Used by the large physic helpers stubbed below.
	static float Helper_571950(Node* node)
	{
		if (!node || !node->m_QuadTree)
			return 0.0f;
		const uint8_t fade = *(const uint8_t*)((const char*)node->m_QuadTree + 0x52);
		return (float)fade * 0.0039215689f;
	}

	//  Purpose: seed the params+0x1F0 node's stored word
	//  (@0x578A00, cdecl (thread, 0); thread/arg unused, globals
	//  only): value = Common params+0xC0, plus Common
	//  params+0xD0 when this node's parent is not the node in
	//  Common params+0x84 and params+0x2B4 is set; then += Common
	//  params+0xBC. Stored at *(params+0x1F0 node)+0xE8 (raw
	//  offset; the node is the parent's params+0x78 word found
	//  by Helper_579700).
	static void Helper_578A00(ScriptThread*, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		uint32_t* cp = CommonScriptNode->m_Parameters;
		uint32_t value;
		if ((uint32_t)(uintptr_t)node->m_Parent == cp[0x84 / sizeof(uint32_t)] ||
		    node->m_Parameters[0x2B4 / sizeof(uint32_t)] == 0)
			value = cp[0xC0 / sizeof(uint32_t)];
		else
			value = cp[0xD0 / sizeof(uint32_t)] + cp[0xC0 / sizeof(uint32_t)];
		value += cp[0xBC / sizeof(uint32_t)];
		Node* target = ParamNode(node, 0x1F0);
		if (target)
			*(uint32_t*)((char*)target + 0xE8) = value;
	}

	//  Purpose: snapshot the MovementCollision node's pose into
	//  parameters (@0x576510, cdecl (thread, 0); reached through
	//  the SecuROM thunk jmp *0x12AECCC at its entry, body
	//  @0x57651B): GetPos of the params+0x20C node journaled
	//  _86B4B0(0x45) into params+0x218 vec3; GetOrient into
	//  params+0x224 vec4 (_86B4B0(0x46)); the node's extrusion
	//  float at +0x58 (CollisionSphere::m_Extrusion.z) into
	//  params+0x234 (_86B4B0(0x47) then _86B4B0(0x48) around the
	//  store); params+0x210 word into params+0x238.
	static void Helper_576510(ScriptThread*, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* target = ParamNode(node, 0x20C);

		Vector4f pos;
		target->GetPos(pos);
		node->_86B4B0(0x45);
		*(float*)&parameters[0x218 / sizeof(uint32_t)] = pos.x;
		parameters[0x21C / sizeof(uint32_t)] = *(uint32_t*)&pos.y;
		parameters[0x220 / sizeof(uint32_t)] = *(uint32_t*)&pos.z;

		Orientation orient;
		target->GetOrient(orient);
		const float* of = (const float*)&orient;
		node->_86B4B0(0x46);
		for (int i = 0; i < 4; ++i)
			parameters[(0x224 + i * 4) / sizeof(uint32_t)] = *(uint32_t*)&of[i];

		const float extrusion = *(const float*)((const char*)target + 0x58);
		node->_86B4B0(0x47);
		node->_86B4B0(0x48);
		*(float*)&parameters[0x234 / sizeof(uint32_t)] = extrusion;
		parameters[0x238 / sizeof(uint32_t)] = parameters[0x210 / sizeof(uint32_t)];
	}

	//  Purpose: character physic initialization (@0x579700,
	//  cdecl (thread, 0); called by State_579E70): journals
	//  _86B4B0(0) + params+0x24 = 0.0f; resolves the parent's
	//  params+0x78 node into params+0x1F0 (_86B4B0(0x3B)), clears
	//  its +0xEC word, seeds +0xF0 = 0.49 ([0x9BF6D0]),
	//  +0xB4 = 2.0 ([0x9B363C]), +0xB0 = -1.0 ([0x9B3364]) (raw
	//  offsets on that node); _86A250(0x3A, &parent) on it; then
	//  FindNode lookups (_86B4B0 journaled): self
	//  "MovementCollision"->+0x20C (0x42), "HeadCollision"->
	//  +0x250 (0x4C), "TorsoCollision"->+0x254 (0x4D),
	//  "LegsCollision"->+0x258 (0x4E); parent
	//  "NavigationBlockCollision"->+0x344 (0x7A), "Bip"->+0x25C
	//  (0x4F), "Neck"->+0x260 (0x50), "L Toe0"->+0x268 (0x52),
	//  "R Toe0"->+0x26C (0x53), "Head"->+0x264 (0x51); each step
	//  gated on thread+0x3C. Tail: _86B4B0(0x27), _86B4B0(0x28),
	//  params+0x138 = params+0x13C = 0.
	static void Helper_579700(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		auto findNode = [](Node* context, const char* name) -> Node*
		{
			if (!context)
				return nullptr;
			int args[2] = {0, (int)name};
			context->FindNode_Impl(args);
			return (Node*)(uintptr_t)(uint32_t)args[0];
		};

		node->_86B4B0(0);
		*(float*)&parameters[0x24 / sizeof(uint32_t)] = 0.0f;

		Node* parent = node->m_Parent;
		Node* physNode = ParamNode(parent, 0x78);
		if (!IsRegisteredNode(physNode))
			physNode = nullptr; //  unresolved serialized id (template)
		node->_86B4B0(0x3B);
		parameters[0x1F0 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)physNode;
		if (physNode)
			*(uint32_t*)((char*)physNode + 0xEC) = 0;
		if (thread->HasCallStackRef())
			return;

		if (physNode)
			*(float*)((char*)physNode + 0xF0) = 0.49f;
		if (thread->HasCallStackRef())
			return;

		if (physNode)
		{
			//  Native writes +0xB4/+0xB0 directly (Radius/Angle
			//  in the native layout); the port layout puts
			//  m_IgnoredNodes at +0xB4, so the raw writes
			//  corrupted the vector storage (crash in
			//  IgnoreNode_Impl std::find). Use the setters.
			auto* probe = static_cast<CollisionProbe*>(physNode);
			probe->SetRadius(2.0f);
			probe->SetAngle(-1.0f);
		}

		if (physNode)
		{
			int parentWord = (int)(uintptr_t)parent;
			physNode->_86A250(0x3A, &parentWord);
		}
		if (thread->HasCallStackRef())
			return;

		struct FindStep { const char* name; int paramOffset; int journal; bool onParent; };
		const FindStep steps[10] = {
			{"MovementCollision", 0x20C, 0x42, false},
			{"HeadCollision", 0x250, 0x4C, false},
			{"TorsoCollision", 0x254, 0x4D, false},
			{"LegsCollision", 0x258, 0x4E, false},
			{"NavigationBlockCollision", 0x344, 0x7A, true},
			{"Bip", 0x25C, 0x4F, true},
			{"Neck", 0x260, 0x50, true},
			{"L Toe0", 0x268, 0x52, true},
			{"R Toe0", 0x26C, 0x53, true},
			{"Head", 0x264, 0x51, true},
		};
		for (const FindStep& step : steps)
		{
			Node* found = findNode(step.onParent ? parent : node, step.name);
			node->_86B4B0(step.journal);
			parameters[step.paramOffset / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found;
			if (thread->HasCallStackRef())
				return;
		}

		node->_86B4B0(0x27);
		node->_86B4B0(0x28);
		parameters[0x138 / sizeof(uint32_t)] = 0;
		parameters[0x13C / sizeof(uint32_t)] = 0;
	}

	//  Purpose: reset/snapshot pass (@0x579EB0, cdecl
	//  (thread, 0); called by Handler_57DCF0 state 0 and by
	//  State_57E7E0): clears params+0x144/+0x1AC/+0x340/+0x140
	//  (journals 0x33/0x79/0x29 after 0x2A); snapshots the
	//  parent's GetPos into params+0x2A4 (_86B4B0(0x61)) and
	//  seeds Helper_578A00; _86A250(0x44, nullptr) on the
	//  params+0x1F0 node; copies params+0x2A4 -> +0xD0 (0x1D)
	//  -> +0xA4 (0x1A) and into parent params+0xBC (parent
	//  _86B4B0(0x2B)); parent GetOrient -> params+0xDC (0x1E)
	//  -> +0xB0 (0x1B, then 0x26); zero vec3 into
	//  params+0x12C (0x23) and +0x108; parent _86B4B0(0x29),
	//  parent params+0xB4 = 0.0f; parent _86B4B0(0x2A), parent
	//  params+0xB8 = 1, params+0x298 = 1 (_86B4B0(0x5E));
	//  _86A250(0x56) and _86A250(0x55) on the params+0x29C node
	//  with zero args words; TriggerGlobalScript(0x31E);
	//  _86B4B0(0x6F/+0x70/+0x71) + params+0x300/+0x304 = 0;
	//  zero-vector (tBuiltin GetZeroVector @487F70) vec3 into
	//  params+0x308; Rand_integer (tBuiltin @484F80, buf[1]=5)
	//  result into params+0x314 (_86B4B0(0x72)/0x75); parent
	//  SetSafePos(params+0xA4 vec3, params+0xB0 vec4) with
	//  params+0x328 = 0.0f; MovementCollision GetWorldPos ->
	//  params+0x31C (_86B4B0(0x74)); SendScript(-3) to the
	//  parent-params+0x60 node when set; Trigger(0x31E) again;
	//  SendScript(-5) to Cache params+0x280 node when parent
	//  params+0x14 == 7; Helper_62E110 on params+0x344 under
	//  CommonScriptNode; Trigger(0x5A9); SendScript(-16) to the
	//  parent. Every step gated on thread+0x3C.
	static void Helper_579EB0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto copyVec3 = [&](int dstOffset, int srcOffset)
		{
			for (int i = 0; i < 3; ++i)
				paramW(dstOffset + i * 4) = paramW(srcOffset + i * 4);
		};

		node->_86B4B0(0x2A);
		node->_86B4B0(0x33);
		paramW(0x144) = 0;
		node->_86B4B0(0x79);
		paramW(0x1AC) = 0;
		node->_86B4B0(0x29);
		paramW(0x340) = 0;
		paramW(0x140) = 0;

		Node* parent = node->m_Parent;
		Vector4f parentPos;
		parent->GetPos(parentPos);
		node->_86B4B0(0x61);
		paramW(0x2A4) = *(uint32_t*)&parentPos.x;
		paramW(0x2A8) = *(uint32_t*)&parentPos.y;
		paramW(0x2AC) = *(uint32_t*)&parentPos.z;

		Helper_578A00(thread, 0);
		if (thread->HasCallStackRef())
			return;

		Node* physNode = ParamNode(node, 0x1F0);
		if (physNode)
			physNode->_86A250(0x44, nullptr);
		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(0x1D);
		copyVec3(0xD0, 0x2A4);
		node->_86B4B0(0x1A);
		copyVec3(0xA4, 0xD0);

		parent->_86B4B0(0x2B);
		if (parent->m_Parameters)
		{
			parent->m_Parameters[0xBC / sizeof(uint32_t)] = paramW(0x2A4);
			parent->m_Parameters[0xC0 / sizeof(uint32_t)] = paramW(0x2A8);
			parent->m_Parameters[0xC4 / sizeof(uint32_t)] = paramW(0x2AC);
		}

		Orientation parentOrient;
		parent->GetOrient(parentOrient);
		const float* pof = (const float*)&parentOrient;
		node->_86B4B0(0x1E);
		for (int i = 0; i < 4; ++i)
			paramW(0xDC + i * 4) = *(uint32_t*)&pof[i];
		node->_86B4B0(0x1B);
		for (int i = 0; i < 4; ++i)
			paramW(0xB0 + i * 4) = paramW(0xDC + i * 4);
		node->_86B4B0(0x26);

		node->_86B4B0(0x23);
		paramW(0x12C) = 0;
		paramW(0x130) = 0;
		paramW(0x134) = 0;
		paramW(0x108) = 0;
		paramW(0x10C) = 0;
		paramW(0x110) = 0;

		parent->_86B4B0(0x29);
		if (parent->m_Parameters)
			parent->m_Parameters[0xB4 / sizeof(uint32_t)] = 0;

		parent->_86B4B0(0x2A);
		if (parent->m_Parameters)
			parent->m_Parameters[0xB8 / sizeof(uint32_t)] = 1;
		node->_86B4B0(0x5E);
		paramW(0x298) = 1;

		Node* node29C = ParamNode(node, 0x29C);
		if (node29C)
		{
			int zeroBuf[1] = {0};
			node29C->_86A250(0x56, zeroBuf);
		}
		if (thread->HasCallStackRef())
			return;

		if (node29C)
		{
			int zeroBuf[1] = {0};
			node29C->_86A250(0x55, zeroBuf);
		}
		if (thread->HasCallStackRef())
			return;

		node->TriggerGlobalScript(0x31E, nullptr);
		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(0x6F);
		node->_86B4B0(0x70);
		paramW(0x300) = 0;
		node->_86B4B0(0x71);
		paramW(0x304) = 0;

		Vector4f zeroVec;
		if (tBuiltin)
			tBuiltin->GetZeroVector(zeroVec);
		else
			zeroVec = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
		paramW(0x308) = *(uint32_t*)&zeroVec.x;
		paramW(0x30C) = *(uint32_t*)&zeroVec.y;
		paramW(0x310) = *(uint32_t*)&zeroVec.z;

		int randBuf[2] = {0, 5};
		if (tBuiltin)
			tBuiltin->Rand_integer(randBuf);
		node->_86B4B0(0x72);
		paramW(0x314) = (uint32_t)randBuf[0];
		node->_86B4B0(0x75);

		*(float*)&paramW(0x328) = 0.0f;
		{
			Vector4f safePos(*(float*)&paramW(0xA4), *(float*)&paramW(0xA8),
			                 *(float*)&paramW(0xAC), 0.0f);
			float orientWords[4] = {*(float*)&paramW(0xB0), *(float*)&paramW(0xB4),
			                        *(float*)&paramW(0xB8), *(float*)&paramW(0xBC)};
			parent->SetSafePos(safePos, *reinterpret_cast<Orientation*>(orientWords));
		}
		if (thread->HasCallStackRef())
			return;

		Vector4f worldPos;
		ParamNode(node, 0x20C)->GetWorldPos(worldPos);
		node->_86B4B0(0x74);
		paramW(0x31C) = *(uint32_t*)&worldPos.x;
		paramW(0x320) = *(uint32_t*)&worldPos.y;
		paramW(0x324) = *(uint32_t*)&worldPos.z;
		if (thread->HasCallStackRef())
			return;

		Node* node60 = ParamNode(parent, 0x60);
		if (node60)
		{
			SendScript(node60, -3, nullptr);
			if (thread->HasCallStackRef())
				return;
		}

		node->TriggerGlobalScript(0x31E, nullptr);
		if (thread->HasCallStackRef())
			return;

		if (parent->m_Parameters &&
		    (int)parent->m_Parameters[0x14 / sizeof(uint32_t)] == 7)
		{
			SendScript(ParamNode(CacheScriptNode, 0x280), -5, nullptr);
			if (thread->HasCallStackRef())
				return;
		}

		{
			int targetWord = (int)paramW(0x344);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &targetWord);
		}
		if (thread->HasCallStackRef())
			return;

		node->TriggerGlobalScript(0x5A9, nullptr);
		if (thread->HasCallStackRef())
			return;

		SendScript(parent, -16, nullptr);
	}






	//  Purpose: park thread handler @0x571A70 (field_60;
	//  thread handler for methods 0x13A/0x13B/0x13C/0x13D/0x1D7):
	//  no AdjustStackSize on state 0, states 1/2 gate
	//  PopFromStackAndSetCurrent(2) @48E8F0 (-1 pops the
	//  callstack, 1 returns), every other path parks:
	//  state=1, Sleeping set / SleepRealTime cleared,
	//  GetSceneTime @48CD00, sleep deadline -1. No stack-size
	//  decrement on the pop paths (Lever_Root Handler_728D10
	//  shape).
	static void Handler_571A70(ScriptThread* thread)
	{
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

	//  Purpose: thread handler @0x571DF0 (thread handler for
	//  method 0x11E; transition target stored by State_57E6A0):
	//  state 0 journals _86B4B0(0x3D) on this node and clears
	//  params+0x1F8, then parks like Handler_571A70 (states 1/2
	//  gate pop(2), default pops, state=1 + sleep epilogue).
	static void Handler_571DF0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			node->_86B4B0(0x3D);
			node->m_Parameters[0x1F8 / sizeof(uint32_t)] = 0;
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

	// Purpose: physic probe placement (@0x571E80, cdecl (thread, int* out)):
	// parks the params+0x1F0 probe node 2.55 above its GetPos
	// (probe+0xF0 = 0.2, +0xB4 saved then 1.0), seeds probe+0xE8 from
	// Common params+0xD4, runs _86A250(0x47) on it with a 38-word
	// buffer built from params+0xA4 vec3 (+/-0.5 y offsets, [1] =
	// 0xFFFFFFFF sentinel). Hit result in buf[0]: zero copies
	// params+0xA4->+0xD0 and +0xB0 vec4->+0xDC and clears the out
	// flag (buf[25], init 1); else when probe+0x8C > 0 converts the
	// tBuiltin in-vector on the probe+0x80 node
	// (ConvertDirectionToWorldSpace, journal 0x39 -> params+0x1E0),
	// folds params+0x108 vec scaled by params+0x84 into params+0xD0,
	// ConvertFromWorldSpace (@88C960 wrapper) then
	// ConvertToWorldSpace (@88C900 wrapper -> ConvertToWorldSpace)
	// of {0, 0.03, convZ} on that node, journals 0x1D/0x26 and stores
	// the residual into params+0x12C. Tail (both branches):
	// probe+0xF0 = 0.29, restore +0xB4, SetPos 2.55 below GetPos,
	// probe+0xE8 = Common params+0xC0 + +0xBC. Thread+0x3C gates
	// return early without writing *out.
	static void Helper_571E80(ScriptThread* thread, int* outFlag)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		float probe[38] = {};
		*(int*)&probe[25] = 1;
		Node* physNode = ParamNode(node, 0x1F0);
		if (!physNode)
		{
			*outFlag = *(int*)&probe[25];
			return;
		}
		probe[27] = *(float*)((char*)physNode + 0xB4);
		*(float*)((char*)physNode + 0xF0) = 0.2f;
		if (thread->HasCallStackRef())
			return;
		*(float*)((char*)physNode + 0xB4) = 1.0f;
		Vector4f physPos;
		physNode->GetPos(physPos);
		const float posX = physPos.x;
		const float posZ = physPos.z;
		physNode->GetPos(physPos);
		probe[22] = posX;
		probe[24] = posZ;
		probe[1] = physPos.y + 2.55f;
		probe[21] = 0.0f;
		probe[18] = posX;
		probe[0] = posX;
		probe[20] = posZ;
		probe[2] = posZ;
		probe[3] = 0.0f;
		probe[19] = probe[1];
		probe[23] = probe[1];
		physNode->SetPos(Vector4f(probe[0], probe[1], probe[2], probe[3]));
		*(uint32_t*)((char*)physNode + 0xE8) = (CommonScriptNode && CommonScriptNode->m_Parameters)
			? CommonScriptNode->m_Parameters[0xD4 / sizeof(uint32_t)] : 0;
		if (thread->HasCallStackRef())
			return;
		const float paramA4 = *(float*)&parameters[0xA4 / sizeof(uint32_t)];
		const float paramA8 = *(float*)&parameters[0xA8 / sizeof(uint32_t)];
		const float paramAC = *(float*)&parameters[0xAC / sizeof(uint32_t)];
		probe[2] = paramA4 + 0.0f;
		probe[3] = paramA8 + 0.5f;
		probe[4] = paramAC + 0.0f;
		probe[8] = paramA4;
		probe[9] = paramA8;
		probe[10] = paramAC;
		probe[5] = probe[8] - 0.0f;
		probe[6] = probe[9] - 0.5f;
		probe[7] = probe[10] - 0.0f;
		probe[11] = 0.0f;
		probe[15] = 0.0f;
		*(uint32_t*)&probe[1] = 0xFFFFFFFFu;
		probe[12] = probe[5];
		probe[13] = probe[6];
		probe[14] = probe[7];
		probe[28] = probe[2];
		probe[29] = probe[3];
		probe[30] = probe[4];
		probe[31] = probe[5];
		probe[32] = probe[6];
		probe[33] = probe[7];
		physNode->_86A250(0x47, probe);
		if (probe[0] == 0.0f)
		{
			node->_86B4B0(0x1D);
			parameters[0xD0 / sizeof(uint32_t)] = parameters[0xA4 / sizeof(uint32_t)];
			parameters[0xD4 / sizeof(uint32_t)] = parameters[0xA8 / sizeof(uint32_t)];
			parameters[0xD8 / sizeof(uint32_t)] = parameters[0xAC / sizeof(uint32_t)];
			node->_86B4B0(0x1E);
			parameters[0xDC / sizeof(uint32_t)] = parameters[0xB0 / sizeof(uint32_t)];
			parameters[0xE0 / sizeof(uint32_t)] = parameters[0xB4 / sizeof(uint32_t)];
			parameters[0xE4 / sizeof(uint32_t)] = parameters[0xB8 / sizeof(uint32_t)];
			parameters[0xE8 / sizeof(uint32_t)] = parameters[0xBC / sizeof(uint32_t)];
			*(int*)&probe[25] = 0;
		}
		else if (*(float*)((char*)physNode + 0x8C) > 0.0f)
		{
			const uint32_t node80Word = *(uint32_t*)((char*)physNode + 0x80);
			*(uint32_t*)&probe[34] = node80Word;
			Node* node80 = (Node*)(uintptr_t)node80Word;
			Vector4f inVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			probe[15] = inVec.x;
			probe[16] = inVec.y;
			probe[17] = inVec.z;
			if (node80)
				node80->ConvertDirectionToWorldSpace((int*)&probe[12]);
			node->_86B4B0(0x39);
			parameters[0x1E0 / sizeof(uint32_t)] = *(uint32_t*)&probe[12];
			parameters[0x1E4 / sizeof(uint32_t)] = *(uint32_t*)&probe[13];
			parameters[0x1E8 / sizeof(uint32_t)] = *(uint32_t*)&probe[14];
			if (thread->HasCallStackRef())
				return;
			node->_86B4B0(0x1D);
			const float baseA4 = *(float*)&parameters[0xA4 / sizeof(uint32_t)];
			const float baseA8 = *(float*)&parameters[0xA8 / sizeof(uint32_t)];
			const float baseAC = *(float*)&parameters[0xAC / sizeof(uint32_t)];
			const float scale84 = *(float*)&parameters[0x84 / sizeof(uint32_t)];
			probe[8] = baseA4;
			probe[9] = baseA8;
			probe[10] = baseAC;
			probe[12] = *(float*)&parameters[0x108 / sizeof(uint32_t)] * scale84;
			probe[13] = *(float*)&parameters[0x10C / sizeof(uint32_t)] * scale84;
			probe[14] = *(float*)&parameters[0x110 / sizeof(uint32_t)] * scale84;
			probe[11] = 0.0f;
			probe[15] = 0.0f;
			const float foldX = *(float*)&parameters[0x12C / sizeof(uint32_t)] + probe[12] + baseA4;
			const float foldY = *(float*)&parameters[0x130 / sizeof(uint32_t)] + probe[13] + baseA8;
			const float foldZ = *(float*)&parameters[0x134 / sizeof(uint32_t)] + probe[14] + baseAC;
			parameters[0xD0 / sizeof(uint32_t)] = *(uint32_t*)&foldX;
			parameters[0xD4 / sizeof(uint32_t)] = *(uint32_t*)&foldY;
			parameters[0xD8 / sizeof(uint32_t)] = *(uint32_t*)&foldZ;
			probe[0] = foldX;
			probe[1] = foldY;
			probe[2] = foldZ;
			probe[3] = foldX;
			probe[4] = foldY;
			probe[5] = foldZ;
			{
				Vector4f convIn(probe[3], probe[4], probe[5], 0.0f);
				Vector4f convOut;
				if (node80)
					node80->ConvertFromWorldSpace(convOut, convIn);
				probe[0] = convOut.x;
				probe[1] = convOut.y;
				probe[2] = convOut.z;
			}
			if (thread->HasCallStackRef())
				return;
			probe[35] = 0.0f;
			*(uint32_t*)&probe[36] = 0x3cf5c28f;
			probe[3] = 0.0f;
			probe[4] = 0.03f;
			probe[5] = probe[2];
			{
				Vector4f convIn(probe[3], probe[4], probe[5], 0.0f);
				Vector4f convOut;
				if (node80)
					node80->ConvertToWorldSpace(convOut, convIn);
				probe[0] = convOut.x;
				probe[1] = convOut.y;
				probe[2] = convOut.z;
			}
			node->_86B4B0(0x1D);
			parameters[0xD0 / sizeof(uint32_t)] = *(uint32_t*)&probe[0];
			parameters[0xD4 / sizeof(uint32_t)] = *(uint32_t*)&probe[1];
			parameters[0xD8 / sizeof(uint32_t)] = *(uint32_t*)&probe[2];
			if (thread->HasCallStackRef())
				return;
			node->_86B4B0(0x26);
			const float tailA4 = *(float*)&parameters[0xA4 / sizeof(uint32_t)];
			const float tailA8 = *(float*)&parameters[0xA8 / sizeof(uint32_t)];
			const float tailAC = *(float*)&parameters[0xAC / sizeof(uint32_t)];
			const float tailScale = *(float*)&parameters[0x84 / sizeof(uint32_t)];
			probe[8] = tailA4;
			probe[9] = tailA8;
			probe[10] = tailAC;
			probe[12] = *(float*)&parameters[0xD0 / sizeof(uint32_t)];
			probe[13] = *(float*)&parameters[0xD4 / sizeof(uint32_t)];
			probe[14] = *(float*)&parameters[0xD8 / sizeof(uint32_t)];
			probe[11] = 0.0f;
			probe[15] = 0.0f;
			const float residX = probe[12] - (*(float*)&parameters[0x108 / sizeof(uint32_t)] * tailScale + tailA4);
			const float residY = probe[13] - (*(float*)&parameters[0x10C / sizeof(uint32_t)] * tailScale + tailA8);
			const float residZ = probe[14] - (*(float*)&parameters[0x110 / sizeof(uint32_t)] * tailScale + tailAC);
			parameters[0x12C / sizeof(uint32_t)] = *(uint32_t*)&residX;
			parameters[0x130 / sizeof(uint32_t)] = *(uint32_t*)&residY;
			parameters[0x134 / sizeof(uint32_t)] = *(uint32_t*)&residZ;
		}
		*(float*)((char*)physNode + 0xF0) = 0.29f;
		if (thread->HasCallStackRef())
			return;
		*(float*)((char*)physNode + 0xB4) = probe[27];
		physNode->GetPos(physPos);
		probe[22] = physPos.x;
		probe[24] = physPos.z;
		physNode->GetPos(physPos);
		probe[12] = physPos.x;
		probe[13] = physPos.y;
		probe[14] = physPos.z;
		probe[1] = probe[13] - 2.55f;
		probe[15] = 0.0f;
		probe[18] = probe[22];
		probe[0] = probe[22];
		probe[20] = probe[24];
		probe[2] = probe[24];
		probe[3] = 0.0f;
		probe[19] = probe[1];
		probe[23] = probe[1];
		physNode->SetPos(Vector4f(probe[0], probe[1], probe[2], probe[3]));
		*(int*)((char*)physNode + 0xE8) = (CommonScriptNode && CommonScriptNode->m_Parameters)
			? (int)CommonScriptNode->m_Parameters[0xC0 / sizeof(uint32_t)] +
			  (int)CommonScriptNode->m_Parameters[0xBC / sizeof(uint32_t)] : 0;
		if (thread->HasCallStackRef())
			return;
		*outFlag = *(int*)&probe[25];
	}

	//  Purpose: velocity damp/redirect (@0x572B60, cdecl
	//  (thread, 0); native takes no args, operates on
	//  CurrentScriptNode params): |v| = length of the
	//  params+0x108 vec3, downDot = dot(params+0x1E0 vec3,
	//  DownVector (0,-1,0)) = -vec.y (@0x9B70F4). Journals
	//  _86B4B0(0x23) in both branches: dot(v, vec1E0) < 0 ->
	//  v = vec*downDot*20*params+0x84*params+0x1EC -
	//  vec*|v|*0.9; else v = vec*downDot*20*params+0x84*1.25*
	//  params+0x1EC + vec*|v|*0.985. Stored back to +0x108;
	//  when |v|^2 < 0.01 and |downDot| < 0.05, journals 0x23
	//  again and zeroes +0x108 vec3.
	static void Helper_572B60(ScriptThread*, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *(float*)&parameters[byteOffset / sizeof(uint32_t)];
		};

		const float speed = sqrtf(paramF(0x10C) * paramF(0x10C) +
			paramF(0x110) * paramF(0x110) + paramF(0x108) * paramF(0x108));
		const float downDot = paramF(0x1E0) * 0.0f + paramF(0x1E8) * 0.0f +
			paramF(0x1E4) * -1.0f;

		float newX, newY, newZ;
		if (paramF(0x108) * paramF(0x1E0) + paramF(0x1E8) * paramF(0x110) +
		    paramF(0x1E4) * paramF(0x10C) < 0.0f)
		{
			node->_86B4B0(0x23);
			const float scale = downDot * 20.0f;
			const float factor84 = paramF(0x84);
			const float factor1EC = paramF(0x1EC);
			newX = paramF(0x1E0) * scale * factor84 * factor1EC +
				(0.0f - paramF(0x1E0) * speed * 0.9f);
			newY = paramF(0x1E4) * scale * factor84 * factor1EC +
				(0.0f - paramF(0x1E4) * speed * 0.9f);
			newZ = paramF(0x1E8) * scale * factor84 * factor1EC +
				(0.0f - paramF(0x1E8) * speed * 0.9f);
		}
		else
		{
			node->_86B4B0(0x23);
			const float scale = downDot * 20.0f;
			const float factor84 = paramF(0x84);
			const float factor1EC = paramF(0x1EC);
			newX = paramF(0x1E0) * scale * factor84 * 1.25f * factor1EC +
				paramF(0x1E0) * speed * 0.985f;
			newY = paramF(0x1E4) * scale * factor84 * 1.25f * factor1EC +
				paramF(0x1E4) * speed * 0.985f;
			newZ = paramF(0x1E8) * scale * factor84 * 1.25f * factor1EC +
				paramF(0x1E8) * speed * 0.985f;
		}
		paramF(0x108) = newX;
		paramF(0x10C) = newY;
		paramF(0x110) = newZ;

		if (paramF(0x108) * paramF(0x108) + paramF(0x110) * paramF(0x110) +
		    paramF(0x10C) * paramF(0x10C) < 0.01f && fabsf(downDot) < 0.05f)
		{
			node->_86B4B0(0x23);
			parameters[0x108 / sizeof(uint32_t)] = 0;
			parameters[0x10C / sizeof(uint32_t)] = 0;
			parameters[0x110 / sizeof(uint32_t)] = 0;
		}
	}

	//  Purpose: physic pose/world snapshot (@0x5734A0, cdecl
	//  (thread, args); called by State_57E800 with a 2-word
	//  args copy): when params+0x144 is clear, journals
	//  _86B4B0(0x33) and clears params+0x1AC. Otherwise, when
	//  args[0] is set: if params+0x108 vec is zero,
	//  params+0x1AC == params+0x144 and the parent is not the
	//  Common params+0x84 node, journals 0x2F and copies
	//  params+0x180 vec3 to +0x174 (skipping the conversions);
	//  else advances params+0xA4/+0xD0 by the params+0x144
	//  node's world-pos delta from params+0x1B0 (journals
	//  0x1A/0x1D, only under the same 1AC/parent test), then
	//  converts params+0xA4/+0xD0 into params+0x174/+0x180 via
	//  ConvertFromWorldSpace (@88C960) on the params+0x144
	//  node (journals 0x2F/0x30). When args[1] is set, stores
	//  conj(world-orient) * params+0xB0 quat into +0x18C
	//  (journal 0x31) and conj(world-orient) * params+0xDC
	//  quat into +0x19C (0x32), world orient (@88CAE0) from
	//  the params+0x144 node. Gates return on thread+0x3C.
	static void Helper_5734A0(ScriptThread* thread, int* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		auto paramW = [&](int byteOffset) -> uint32_t& { return parameters[byteOffset / sizeof(uint32_t)]; };
		auto paramF = [&](int byteOffset) -> float& { return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]); };
		const uint32_t taggedWord = paramW(0x144);
		if (taggedWord == 0)
		{
			node->_86B4B0(0x33);
			paramW(0x1AC) = 0;
			return;
		}
		Node* taggedNode = (Node*)(uintptr_t)taggedWord;
		const uint32_t common84Word = (CommonScriptNode && CommonScriptNode->m_Parameters)
			? CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)] : 0;
		const bool parentIsCommon84 = (uint32_t)(uintptr_t)node->m_Parent == common84Word;
		bool skipConvert = false;
		if (args && args[0] != 0)
		{
			const bool vec108Zero = paramF(0x108) == 0.0f && paramF(0x10C) == 0.0f && paramF(0x110) == 0.0f;
			if (vec108Zero && paramW(0x1AC) == taggedWord && !parentIsCommon84)
			{
				node->_86B4B0(0x2F);
				paramW(0x174) = paramW(0x180);
				paramW(0x178) = paramW(0x184);
				paramW(0x17C) = paramW(0x188);
				skipConvert = true;
			}
			else if (paramW(0x1AC) == taggedWord && !parentIsCommon84)
			{
				Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
				if (taggedNode)
					taggedNode->GetWorldPos(worldPos);
				const float dx = worldPos.x - paramF(0x1B0);
				const float dy = worldPos.y - paramF(0x1B4);
				const float dz = worldPos.z - paramF(0x1B8);
				if (thread->HasCallStackRef())
					return;
				node->_86B4B0(0x1A);
				paramF(0xA4) += dx;
				paramF(0xA8) += dy;
				paramF(0xAC) += dz;
				node->_86B4B0(0x1D);
				paramF(0xD0) += dx;
				paramF(0xD4) += dy;
				paramF(0xD8) += dz;
			}
			if (!skipConvert)
			{
				Vector4f inVec(paramF(0xA4), paramF(0xA8), paramF(0xAC), 0.0f);
				Vector4f outVec(0.0f, 0.0f, 0.0f, 0.0f);
				if (taggedNode)
					taggedNode->ConvertFromWorldSpace(outVec, inVec);
				node->_86B4B0(0x2F);
				paramF(0x174) = outVec.x;
				paramF(0x178) = outVec.y;
				paramF(0x17C) = outVec.z;
				if (thread->HasCallStackRef())
					return;
				inVec = Vector4f(paramF(0xD0), paramF(0xD4), paramF(0xD8), 0.0f);
				outVec = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
				if (taggedNode)
					taggedNode->ConvertFromWorldSpace(outVec, inVec);
				node->_86B4B0(0x30);
				paramF(0x180) = outVec.x;
				paramF(0x184) = outVec.y;
				paramF(0x188) = outVec.z;
				if (thread->HasCallStackRef())
					return;
			}
		}
		if (args && args[1] != 0)
		{
			auto quatMul = [](const float* a, const float* b, float* out)
			{
				out[0] = a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1];
				out[1] = a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0];
				out[2] = a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3];
				out[3] = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];
			};
			int worldQ[4] = {0, 0, 0, 0};
			if (taggedNode)
				taggedNode->GetWorldOrient(worldQ);
			node->_86B4B0(0x31);
			{
				float stored[4];
				for (int i = 0; i < 4; ++i)
					stored[i] = paramF(0xB0 + i * 4);
				float conjQ[4] = {-*(float*)&worldQ[0], -*(float*)&worldQ[1], -*(float*)&worldQ[2], *(float*)&worldQ[3]};
				float result[4];
				quatMul(conjQ, stored, result);
				for (int i = 0; i < 4; ++i)
					paramF(0x18C + i * 4) = result[i];
			}
			if (thread->HasCallStackRef())
				return;
			if (taggedNode)
				taggedNode->GetWorldOrient(worldQ);
			node->_86B4B0(0x32);
			{
				float stored[4];
				for (int i = 0; i < 4; ++i)
					stored[i] = paramF(0xDC + i * 4);
				float conjQ[4] = {-*(float*)&worldQ[0], -*(float*)&worldQ[1], -*(float*)&worldQ[2], *(float*)&worldQ[3]};
				float result[4];
				quatMul(conjQ, stored, result);
				for (int i = 0; i < 4; ++i)
					paramF(0x19C + i * 4) = result[i];
			}
		}
	}

	//  Purpose: timed physic probe/step (@0x5740A0, cdecl
	//  (thread, outFlag); outFlag (int*) receives 1 only on
	//  the contact-store path below, else 0; callstack gates
	//  return without writing it): accumulates params+0x94
	//  by params+0x84 (journal 0x16 twice, latch reset to
	//  0.3f); needs params+0x90 set. Normalizes the
	//  params+0x29C node's params+0x78 vec, converts it to
	//  world direction on the parent (@88C9C0; in at conv
	//  words 3..5, out at 0..2); bails unless dirZ > 0.5 and
	//  dot(converted, params+0x48 vec) < -0.92. Runs probe
	//  _86A250(0x47) on the params+0x1F0 node with buf
	//  {params+0xA4 word, -1, (params+0x3C vec + dir*0.5 with
	//  y from params+0xA8+2.2), (same x/z, y=...+0.35)}; bails
	//  on zero result or phys+0x8C <= 0. HasPropertyId
	//  (@86A130, Cache params+0xCC) on the phys+0x80 node:
	//  on miss, or poll-0 (@869E80) values 6 (property 0x6ED
	//  must read 0), 0x15 (property 0x75C must read 0) or any
	//  other nonzero except 0x10, stores the phys probe's
	//  GetContactPos (@91CD80) into params+0x3C (journal 6)
	//  and flags 1 (poll 0 squeaks out with flag 0).
	//  Then phys+0xF0 = 0.2f, probe 0x47 from params+0xA4 vec
	//  + up*1.8 to that + converted dir (nonzero result
	//  clears flag); on zero, phys+0xF0 = 0.49f and probe
	//  0x46 between params+0x3C vec y+0.55/+1.7 (zero result
	//  keeps flag 1).
	static void Helper_5740A0(ScriptThread* thread, int* outFlag)
	{
		int result = 0;
		auto finish = [&]()
		{
			if (outFlag)
				*outFlag = result;
		};
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			finish();
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		auto paramW = [&](int byteOffset) -> uint32_t& { return parameters[byteOffset / sizeof(uint32_t)]; };
		auto paramF = [&](int byteOffset) -> float& { return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]); };

		node->_86B4B0(0x16);
		const float acc = paramF(0x94) + paramF(0x84);
		paramF(0x94) = acc;
		if (!(acc > 0.3f))
		{
			finish();
			return;
		}
		node->_86B4B0(0x16);
		paramF(0x94) = 0.3f;
		if (paramW(0x90) == 0)
		{
			finish();
			return;
		}

		float dirX = 0.0f, dirY = 0.0f, dirZ = 0.0f;
		if (Node* node29C = ParamNode(node, 0x29C))
		{
			if (node29C->m_Parameters)
			{
				dirX = *(float*)&node29C->m_Parameters[0x78 / sizeof(uint32_t)];
				dirY = *(float*)&node29C->m_Parameters[0x7C / sizeof(uint32_t)];
				dirZ = *(float*)&node29C->m_Parameters[0x80 / sizeof(uint32_t)];
			}
		}
		const float len2 = dirX * dirX + dirY * dirY + dirZ * dirZ;
		if (len2 != 0.0f)
		{
			const float inv = 1.0f / sqrtf(len2);
			dirX *= inv;
			dirY *= inv;
			dirZ *= inv;
		}
		int conv[6] = {0, 0, 0, *(int*)&dirX, *(int*)&dirY, *(int*)&dirZ};
		if (Node* parent = node->m_Parent)
			parent->ConvertDirectionToWorldSpace(conv);
		float convX = *(float*)&conv[0];
		float convY = *(float*)&conv[1];
		float convZ = *(float*)&conv[2];
		if (thread->HasCallStackRef())
			return;
		if (!(dirZ > 0.5f))
		{
			finish();
			return;
		}
		const float dot = convX * paramF(0x48) + convY * paramF(0x4C) + convZ * paramF(0x50);
		if (!(dot < -0.92f))
		{
			finish();
			return;
		}

		Node* physNode = ParamNode(node, 0x1F0);
		auto runProbe = [&](int index, uint32_t firstWord,
			float e1x, float e1y, float e1z, float e2x, float e2y, float e2z) -> uint32_t
		{
			uint32_t buf[8] = {firstWord, 0xffffffffu,
				*(uint32_t*)&e1x, *(uint32_t*)&e1y, *(uint32_t*)&e1z,
				*(uint32_t*)&e2x, *(uint32_t*)&e2y, *(uint32_t*)&e2z};
			if (physNode)
				physNode->_86A250(index, buf);
			return buf[0];
		};

		const float e1x = convX * 0.5f + paramF(0x3C);
		const float e1z = convZ * 0.5f + paramF(0x44);
		if (runProbe(0x47, *(uint32_t*)&paramF(0xA4),
				e1x, convY * 0.5f + paramF(0xA8) + 2.2f, e1z,
				e1x, convY * 0.5f + paramF(0xA8) + 0.35f, e1z) == 0)
		{
			finish();
			return;
		}
		if (!physNode || !(*(const float*)((const char*)physNode + 0x8C) > 0.0f))
		{
			finish();
			return;
		}

		Node* node80 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)physNode + 0x80);
		const uint32_t cacheCC = (CacheScriptNode && CacheScriptNode->m_Parameters)
			? CacheScriptNode->m_Parameters[0xCC / sizeof(uint32_t)] : 0;
		int ga[2] = {0, (int)cacheCC};
		if (node80)
			node80->HasPropertyId(ga);
		auto applyContact = [&]()
		{
			Vector4f contactPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (physNode)
				static_cast<CollisionProbe*>(physNode)->GetContactPos(contactPos);
			node->_86B4B0(6);
			paramF(0x3C) = contactPos.x;
			paramF(0x40) = contactPos.y;
			paramF(0x44) = contactPos.z;
			result = 1;
		};
		if (ga[0] == 0)
		{
			applyContact();
		}
		else
		{
			uint32_t poll = 0;
			PollWord_869E80(node80, 0, poll);
			if (poll == 0)
			{
				finish();
				return;
			}
			PollWord_869E80(node80, 0, poll);
			if (poll == 0x10)
			{
				finish();
				return;
			}
			PollWord_869E80(node80, 0, poll);
			if (poll == 6)
			{
				int propBuf[1] = {0};
				if (node80)
					node80->GetScriptEntityPropertyValue(0x6ED, (uint8_t*)propBuf);
				if (propBuf[0] != 0)
				{
					finish();
					return;
				}
				applyContact();
			}
			else
			{
				PollWord_869E80(node80, 0, poll);
				if (poll == 0x15)
				{
					int propBuf[1] = {0};
					if (node80)
						node80->GetScriptEntityPropertyValue(0x75C, (uint8_t*)propBuf);
					if (propBuf[0] != 0)
					{
						finish();
						return;
					}
				}
				applyContact();
			}
		}

		if (physNode)
			*(float*)((char*)physNode + 0xF0) = 0.2f;
		if (thread->HasCallStackRef())
			return;
		Vector4f upVec(0.0f, 0.0f, 0.0f, 0.0f);
		if (tBuiltin)
			tBuiltin->GetUpVector(upVec);
		const float p1x = paramF(0xA4) + upVec.x * 1.8f;
		const float p1y = paramF(0xA8) + upVec.y * 1.8f;
		const float p1z = paramF(0xAC) + upVec.z * 1.8f;
		if (runProbe(0x47, 0, p1x, p1y, p1z, p1x + convX, p1y + convY, p1z + convZ) != 0)
		{
			result = 0;
			finish();
			return;
		}
		if (physNode)
			*(float*)((char*)physNode + 0xF0) = 0.49f;
		if (thread->HasCallStackRef())
			return;
		result = (runProbe(0x46, 0,
			paramF(0x3C), paramF(0x40) + 0.55f, paramF(0x44),
			paramF(0x3C), paramF(0x40) + 1.7f, paramF(0x44)) == 0) ? 1 : 0;
		finish();
	}

	//  Purpose: perpendicular-component vector helper
	//  (@0x5750E0; port (thread, int* buf), native ECX = buf
	//  float[9] with the thread passed on the stack): buf[0..2]
	//  is the out vec3, A = buf[3..5], B = buf[6..8]. B zero or
	//  normalized-A . B < -0.999 ([0x9BF6D8]) -> out = 0;
	//  normalized-A . B >= 0 -> out = raw A; else out =
	//  B x (A x B) from the raw A/B components below.
	static void Helper_5750E0(ScriptThread*, int* buf)
	{
		if (!buf)
			return;
		float* p = reinterpret_cast<float*>(buf);

		if (p[6] * p[6] + p[8] * p[8] + p[7] * p[7] == 0.0f)
		{
			p[0] = 0.0f;
			p[1] = 0.0f;
			p[2] = 0.0f;
			return;
		}

		float nx = p[3], ny = p[4], nz = p[5];
		if (p[3] * p[3] + p[5] * p[5] + p[4] * p[4] != 0.0f)
		{
			const float inv = 1.0f / sqrtf(ny * ny + nz * nz + nx * nx);
			nx *= inv;
			ny *= inv;
			nz *= inv;
		}
		if (nx * p[6] + nz * p[8] + ny * p[7] < -0.999f)
		{
			p[0] = 0.0f;
			p[1] = 0.0f;
			p[2] = 0.0f;
			return;
		}

		float mx = p[3], my = p[4], mz = p[5];
		if (p[3] * p[3] + p[5] * p[5] + p[4] * p[4] != 0.0f)
		{
			const float inv = 1.0f / sqrtf(my * my + mz * mz + mx * mx);
			mx *= inv;
			my *= inv;
			mz *= inv;
		}
		if (0.0f <= mx * p[6] + mz * p[8] + my * p[7])
		{
			p[0] = p[3];
			p[1] = p[4];
			p[2] = p[5];
			return;
		}

		const float crossX = p[8] * p[4] - p[7] * p[5];
		const float crossZ = p[7] * p[3] - p[4] * p[6];
		const float crossY = p[5] * p[6] - p[8] * p[3];
		p[0] = crossZ * p[7] - crossY * p[8];
		p[1] = p[8] * crossX - crossZ * p[6];
		p[2] = crossY * p[6] - p[7] * crossX;
	}

	//  Purpose: perpendicular-component variant (@0x5758F0;
	//  port (thread, int* buf), native ECX = buf float[9],
	//  A = buf[3..5], B = buf[6..8], out buf[0..2]): when
	//  |B . (0,1,0)| > 0.999 ([0x9BF6DC]) it delegates to
	//  Helper_5750E0 on a scratch {0, A, B} buffer; else when
	//  A != (0,1,0) it applies the same B x (U x B) formula
	//  with U = normalized (Bx, 0, Bz) (native skips the
	//  cross when Bx,Bz are both zero); otherwise out = A.
	static void Helper_5758F0(ScriptThread* thread, int* buf)
	{
		if (!buf)
			return;
		float* p = reinterpret_cast<float*>(buf);

		if (0.999f < fabsf(p[6] * 0.0f + p[7] * 1.0f + p[8] * 0.0f))
		{
			float localBuf[9] = {0.0f, 0.0f, 0.0f,
				p[3], p[4], p[5], p[6], p[7], p[8]};
			Helper_5750E0(thread, reinterpret_cast<int*>(localBuf));
			p[0] = localBuf[0];
			p[1] = localBuf[1];
			p[2] = localBuf[2];
			return;
		}

		if (p[3] != 0.0f || p[4] != 1.0f || p[5] != 0.0f)
		{
			float ux = p[6], uz = p[8];
			if (uz * uz + 0.0f + ux * ux != 0.0f)
			{
				const float inv = 1.0f / sqrtf(uz * uz + ux * ux + 0.0f);
				ux *= inv;
				const float uy = inv * 0.0f;
				uz *= inv;
				const float crossX = uz * p[4] - uy * p[5];
				const float crossZ = uy * p[3] - p[4] * ux;
				const float crossY = p[5] * ux - uz * p[3];
				p[0] = crossZ * p[7] - crossY * p[8];
				p[1] = p[8] * crossX - crossZ * p[6];
				p[2] = crossY * p[6] - p[7] * crossX;
				return;
			}
		}
		p[0] = p[3];
		p[1] = p[4];
		p[2] = p[5];
	}

	// Purpose: contact-node latch (@0x575FA0, cdecl (thread, int* out);
	// out[0] = latched flag, out[1] = candidate mode): when
	// params+0x154 set and params+0x108 vec nonzero (or params+0x88
	// clear), selects a candidate (out[1]==0: params+0x54 ->
	// params+0x1DC, journal 0x38; else params+0x1F0 node +0x80 ->
	// +0x1DC, +0x84 = candidate). When |vec108|^2 > 0.1 (or
	// params+0x88 clear), candidate differs from params+0x144 and
	// params+0x1DC set: on the params+0x1DC node (flag bit 2 at
	// +0x28), HasPropertyId (Cache params+0xCC) gates PollWord
	// property-0 classification (words 1/2/0xD/0x15/0x17 bail to
	// *out = 0 when none match; 0xD/0x15 re-read property 0x9C5
	// into the candidate, 1 gates on GetWorldPos.y vs
	// params+0x2A8 - 0.5). Then SendScript(-5, {parent}) to the
	// Cache params+0x254 node's params+0x54 node, journals
	// 0x2A/0x29/0x33, params+0x144 = candidate, +0x140 = +0x1DC,
	// +0x1AC = 0, *out = 1. Flag clear: SendScript(-6) there and
	// clears +0x144/+0x1AC/+0x140 when params+0x144 set. Else *out = 0.
	static void Helper_575FA0(ScriptThread* thread, int* outBuf)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		if (parameters[0x154 / sizeof(uint32_t)] != 0)
		{
			const float vecX = *(float*)&parameters[0x108 / sizeof(uint32_t)];
			const float vecY = *(float*)&parameters[0x10C / sizeof(uint32_t)];
			const float vecZ = *(float*)&parameters[0x110 / sizeof(uint32_t)];
			uint32_t candidate = 0;
			if (vecX != 0.0f || vecY != 0.0f || vecZ != 0.0f ||
			    parameters[0x88 / sizeof(uint32_t)] == 0)
			{
				if (outBuf[1] == 0)
				{
					node->_86B4B0(0x38);
					candidate = parameters[0x54 / sizeof(uint32_t)];
					parameters[0x1DC / sizeof(uint32_t)] = parameters[0x38 / sizeof(uint32_t)];
				}
				else
				{
					Node* physNode = ParamNode(node, 0x1F0);
					const uint32_t node80Word = physNode
						? *(uint32_t*)((char*)physNode + 0x80) : 0;
					node->_86B4B0(0x38);
					parameters[0x1DC / sizeof(uint32_t)] = node80Word;
					candidate = physNode
						? *(uint32_t*)((char*)physNode + 0x84) : 0;
				}
			}
			const float velX = *(float*)&parameters[0x108 / sizeof(uint32_t)];
			const float velY = *(float*)&parameters[0x10C / sizeof(uint32_t)];
			const float velZ = *(float*)&parameters[0x110 / sizeof(uint32_t)];
			if ((0.1f < velZ * velZ + velY * velY + velX * velX ||
			     parameters[0x88 / sizeof(uint32_t)] == 0) &&
			    parameters[0x144 / sizeof(uint32_t)] != candidate &&
			    parameters[0x1DC / sizeof(uint32_t)] != 0)
			{
				Node* target = ParamNode(node, 0x1DC);
				const uint32_t targetFlags = target
					? *(uint32_t*)((char*)target + 0x28) : 0;
				if (target && (targetFlags & 2) != 0)
				{
					const uint32_t cacheCC = (CacheScriptNode && CacheScriptNode->m_Parameters)
						? CacheScriptNode->m_Parameters[0xCC / sizeof(uint32_t)] : 0;
					int ga[2] = {0, (int)cacheCC};
					target->HasPropertyId(ga);
					if (ga[0] != 0)
					{
						uint32_t poll1 = 0, poll2 = 0, pollD = 0, poll15 = 0, poll17 = 0;
						PollWord_869E80(target, 0, poll1);
						PollWord_869E80(target, 0, poll2);
						PollWord_869E80(target, 0, pollD);
						PollWord_869E80(target, 0, poll15);
						PollWord_869E80(target, 0, poll17);
						if (poll1 != 1 && poll2 != 2 && pollD != 0xD &&
						    poll15 != 0x15 && poll17 != 0x17)
						{
							*outBuf = 0;
							return;
						}
						uint32_t pollWord = 0;
						PollWord_869E80(target, 0, pollWord);
						if (pollWord == 0xD)
						{
							uint32_t prop9C5 = 0;
							target->GetScriptEntityPropertyValue(0x9C5, (uint8_t*)&prop9C5);
							if (prop9C5 != 0)
							{
								target->GetScriptEntityPropertyValue(0x9C5, (uint8_t*)&prop9C5);
								candidate = prop9C5;
							}
						}
						PollWord_869E80(target, 0, pollWord);
						if (pollWord == 1)
						{
							Vector4f worldPos;
							target->GetWorldPos(worldPos);
							const float savedY = *(float*)&parameters[0x2A8 / sizeof(uint32_t)];
							if (savedY - 0.5f < worldPos.y)
							{
								*outBuf = 0;
								return;
							}
						}
						PollWord_869E80(target, 0, pollWord);
						if (pollWord == 0x15)
						{
							const uint32_t cache1AC = (CacheScriptNode && CacheScriptNode->m_Parameters)
								? CacheScriptNode->m_Parameters[0x1AC / sizeof(uint32_t)] : 0;
							int ga2[2] = {0, (int)cache1AC};
							target->HasPropertyId(ga2);
							if (ga2[0] != 0)
							{
								uint32_t prop9C5 = 0;
								target->GetScriptEntityPropertyValue(0x9C5, (uint8_t*)&prop9C5);
								if (prop9C5 != 0)
								{
									target->GetScriptEntityPropertyValue(0x9C5, (uint8_t*)&prop9C5);
									candidate = prop9C5;
								}
							}
						}
					}
					Node* cache254 = ParamNode(CacheScriptNode, 0x254);
					Node* receiver = ParamNode(cache254, 0x54);
					int sendBuf[1] = {(int)(uintptr_t)node->m_Parent};
					SendScript(receiver, -5, sendBuf);
					if (thread->HasCallStackRef())
						return;
					node->_86B4B0(0x2A);
					parameters[0x144 / sizeof(uint32_t)] = candidate;
					node->_86B4B0(0x29);
					parameters[0x140 / sizeof(uint32_t)] = parameters[0x1DC / sizeof(uint32_t)];
					node->_86B4B0(0x33);
					parameters[0x1AC / sizeof(uint32_t)] = 0;
					*outBuf = 1;
					return;
				}
				if (parameters[0x144 / sizeof(uint32_t)] != 0)
				{
					Node* cache254 = ParamNode(CacheScriptNode, 0x254);
					Node* receiver = ParamNode(cache254, 0x54);
					int sendBuf[1] = {(int)(uintptr_t)node->m_Parent};
					SendScript(receiver, -6, sendBuf);
					if (thread->HasCallStackRef())
						return;
					node->_86B4B0(0x2A);
					parameters[0x144 / sizeof(uint32_t)] = 0;
					node->_86B4B0(0x33);
					parameters[0x1AC / sizeof(uint32_t)] = 0;
					node->_86B4B0(0x29);
					parameters[0x140 / sizeof(uint32_t)] = 0;
				}
			}
		}
		*outBuf = 0;
	}

	//  Purpose: restore the MovementCollision pose snapshot
	//  (@0x576620, cdecl (thread, 0); native takes no args):
	//  SetPos(params+0x218 vec3) and SetOrient(params+0x224
	//  vec4) on the params+0x20C node, its +0x58 word =
	//  params+0x234 then Instantiate() (vtable+0x14);
	//  _86B4B0(0x43), params+0x210 = params+0x238,
	//  _86B4B0(3), params+0x30 = 1. Pairs Helper_576510.
	static void Helper_576620(ScriptThread*, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* target = ParamNode(node, 0x20C);

		Vector4f pos(*(float*)&parameters[0x218 / sizeof(uint32_t)],
			*(float*)&parameters[0x21C / sizeof(uint32_t)],
			*(float*)&parameters[0x220 / sizeof(uint32_t)], 0.0f);
		target->SetPos(pos);

		float orientWords[4] = {*(float*)&parameters[0x224 / sizeof(uint32_t)],
			*(float*)&parameters[0x228 / sizeof(uint32_t)],
			*(float*)&parameters[0x22C / sizeof(uint32_t)],
			*(float*)&parameters[0x230 / sizeof(uint32_t)]};
		target->SetOrient(*reinterpret_cast<Orientation*>(orientWords));

		*(uint32_t*)((char*)target + 0x58) =
			parameters[0x234 / sizeof(uint32_t)];
		target->Instantiate();

		node->_86B4B0(0x43);
		parameters[0x210 / sizeof(uint32_t)] =
			parameters[0x238 / sizeof(uint32_t)];
		node->_86B4B0(3);
		parameters[0x30 / sizeof(uint32_t)] = 1;
	}

	//  Purpose: physic pose-blend helper (@0x576730, cdecl
	//  (thread, 0); called by State_57F820 and State_58CD40
	//  with second arg 0): no-op when the parent node's LOD
	//  fade (Helper_571950) is zero; idle categories (params
	//  +0x29C node's params+0x6C in {0x37,0,2,3,4,5,6,7,8,
	//  0x15,0x32} and params+0x294 != 3) rest-snap
	//  HeadCollision (params+0x250) to Head (params+0x264)
	//  world pos + (0,0.07,0.02), then (fresh, params+0x340
	//  clear) SetPos/SetOrient torso (params+0x254) and legs
	//  (params+0x258) from parent params+0x10C and the Common
	//  quats at +0x58/+0x68, storing +1.42/+1.5/+0.5-derived
	//  floats at node+0x58 (Instantiate), journals 0x79 and
	//  sets params+0x340 = 1; active path journals 0x79,
	//  clears params+0x340, snaps HeadCollision/Torso to the
	//  Bip (params+0x25C) world pose, blends Torso/Legs world
	//  orients via Helper_6294B0 on the Common quats against
	//  the Neck (params+0x260) and toe-midpoint directions
	//  (excess length over 0.3 / 0.6 stored at node+0x58).
	//  Helper_6294B0 (ported alongside, float-buffer quat math)
	//  takes buf[4..9] in and writes buf[0..3].
	static void Helper_576730(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		uint32_t* commonParams = (CommonScriptNode && CommonScriptNode->m_Parameters)
			? CommonScriptNode->m_Parameters : nullptr;
		auto commonF = [&](int byteOffset) -> float
		{
			return commonParams
				? *reinterpret_cast<const float*>(&commonParams[byteOffset / sizeof(uint32_t)])
				: 0.0f;
		};
		auto getWorldPos = [](Node* target, Vector4f& out)
		{
			out = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
			if (target)
				target->GetWorldPos(out);
		};
		auto setWorldPos = [](Node* target, float x, float y, float z)
		{
			if (target)
			{
				Vector4f pos(x, y, z, 0.0f);
				target->SetWorldPos(reinterpret_cast<int*>(&pos)); //  @88E600
			}
		};
		auto setWorldOrient = [](Node* target, float x, float y, float z, float w)
		{
			if (target)
			{
				float quat[4] = {x, y, z, w};
				target->SetWorldOrient(*reinterpret_cast<Orientation*>(quat)); //  @88E660
			}
		};
		auto storePlus58 = [](Node* target, float value)
		{
			if (target)
			{
				*(float*)((char*)target + 0x58) = value;
				target->Instantiate(); //  vtable+0x14
			}
		};

		if (Helper_571950(node->m_Parent) == 0.0f)
			return;

		Node* node29C = ParamNode(node, 0x29C);
		const int category = (node29C && node29C->m_Parameters)
			? (int)node29C->m_Parameters[0x6C / sizeof(uint32_t)] : 0;
		const bool active = (int)paramW(0x294) == 3 ||
			(category != 0x37 && category != 0 && category != 2 && category != 3 &&
			 category != 4 && category != 5 && category != 6 && category != 7 &&
			 category != 8 && category != 0x15 && category != 0x32);

		if (!active)
		{
			Vector4f headPos;
			getWorldPos(ParamNode(node, 0x264), headPos);
			setWorldPos(ParamNode(node, 0x250), headPos.x, headPos.y + 0.07f, headPos.z + 0.02f);
			if (paramW(0x340) != 0)
				return;
			if (thread->HasCallStackRef())
				return;

			Node* parent = node->m_Parent;
			const float parent10C = (parent && parent->m_Parameters)
				? *reinterpret_cast<const float*>(&parent->m_Parameters[0x10C / sizeof(uint32_t)])
				: 0.0f;
			Node* torso = ParamNode(node, 0x254);
			if (torso)
				torso->SetPos(Vector4f(0.0f, parent10C + 1.0f, 0.0f, 0.0f)); //  @88D6C0
			storePlus58(torso, parent10C + 0.42f);
			{
				float quat[4] = {commonF(0x58), commonF(0x5C), commonF(0x60), commonF(0x64)};
				if (torso)
					torso->SetOrient(*reinterpret_cast<Orientation*>(quat)); //  @88DB20
			}
			Vector4f torsoPos;
			if (torso)
				torso->GetPos(torsoPos); //  @483620
			Node* legs = ParamNode(node, 0x258);
			if (legs)
				legs->SetPos(Vector4f(torsoPos.x, torsoPos.y, torsoPos.z, 0.0f));
			{
				float quat[4] = {commonF(0x68), commonF(0x6C), commonF(0x70), commonF(0x74)};
				if (legs)
					legs->SetOrient(*reinterpret_cast<Orientation*>(quat));
			}
			float legsValue = parent10C + 0.5f;
			if (legsValue <= 0.0f)
				legsValue = 0.01f;
			storePlus58(legs, legsValue);
			node->_86B4B0(0x79);
			paramW(0x340) = 1;
			return;
		}

		node->_86B4B0(0x79);
		paramW(0x340) = 0;
		Vector4f basePos;
		getWorldPos(ParamNode(node, 0x25C), basePos);
		if (thread->HasCallStackRef())
			return;
		Vector4f headPos;
		getWorldPos(ParamNode(node, 0x264), headPos);
		setWorldPos(ParamNode(node, 0x250), headPos.x, headPos.y + 0.07f, headPos.z + 0.02f);
		if (thread->HasCallStackRef())
			return;
		setWorldPos(ParamNode(node, 0x254), basePos.x, basePos.y, basePos.z);
		if (thread->HasCallStackRef())
			return;
		Vector4f neckPos;
		getWorldPos(ParamNode(node, 0x260), neckPos);
		if (thread->HasCallStackRef())
			return;

		const float dx1 = neckPos.x - basePos.x;
		const float dy1 = neckPos.y - basePos.y;
		const float dz1 = neckPos.z - basePos.z;
		float len1 = sqrtf(dx1 * dx1 + dy1 * dy1 + dz1 * dz1);
		if (len1 < 0.001f)
			return;
		const float inv1 = 1.0f / len1;
		const float dir1x = dx1 * inv1;
		const float dir1y = inv1 * dy1;
		const float dir1z = inv1 * dz1;
		const float excess1 = (len1 <= 0.3f) ? 0.0f : len1 - 0.3f;

		const float qx = commonF(0x58), qy = commonF(0x5C), qz = commonF(0x60), qw = commonF(0x64);
		const float invQ = 1.0f / sqrtf(qx * qx + qy * qy + qz * qz + qw * qw);
		const float wn = qw * invQ;
		const float nx = 0.0f - qx * invQ;
		const float ny = 0.0f - qy * invQ;
		const float nz = 0.0f - qz * invQ;
		const float rac = nx * 0.0f;
		const float ra8 = ny * 0.0f;
		const float ra4 = nz * 0.0f;
		const float rvx = wn * 0.0f + rac + (ny * 1.0f - nz * 0.0f);
		const float rvy = wn * 0.0f - (nz * 1.0f + ny * 0.0f + nx * 0.0f);
		const float rvz = wn * 0.0f + (nz * 0.0f - nx * 1.0f) + ra8;
		const float rvw = wn * 1.0f + (nx * 0.0f - ny * 0.0f) + ra4;
		const float dot1 = rvx * qx + rvw * qz + rvz * qy;
		const float prod1x = qx * rvy + rvx * qw + (rvz * qz - rvw * qy);
		const float prod1y = rvy * qy + (qx * rvw - rvx * qz) + rvz * qw;
		const float prod1z = rvy * qz + (rvx * qy - qx * rvz) + rvw * qw;
		const float prod1w = rvy * qw - dot1;

		float pairBuf1[10] = {0.0f, 0.0f, 0.0f, 0.0f, prod1x, prod1y, prod1z, dir1x, dir1y, dir1z};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_6294B0(thread, pairBuf1);
		const float out1x = pairBuf1[0], out1y = pairBuf1[1], out1z = pairBuf1[2], out1w = pairBuf1[3];
		const float qa1x = out1x * qw + qx * out1w + (out1z * qy - qz * out1y);
		const float qa1y = out1y * qw + (out1x * qz - qx * out1z) + qy * out1w;
		const float qa1z = out1z * qw + (qx * out1y - out1x * qy) + qz * out1w;
		const float qa1w = out1w * qw - (out1z * qz + out1y * qy + out1x * qx);
		if (thread->HasCallStackRef())
			return;
		Node* torso = ParamNode(node, 0x254);
		setWorldOrient(torso, qa1x, qa1y, qa1z, qa1w);
		if (thread->HasCallStackRef())
			return;
		storePlus58(torso, excess1);

		Vector4f toeLPos, toeRPos;
		getWorldPos(ParamNode(node, 0x268), toeLPos);
		getWorldPos(ParamNode(node, 0x26C), toeRPos);
		const float midx = toeRPos.x * 0.5f + toeLPos.x * 0.5f;
		const float midy = toeRPos.y * 0.5f + toeLPos.y * 0.5f;
		const float midz = toeRPos.z * 0.5f + toeLPos.z * 0.5f;
		if (thread->HasCallStackRef())
			return;

		const float dx2 = midx - basePos.x;
		const float dy2 = midy - basePos.y;
		const float dz2 = midz - basePos.z;
		float len2 = sqrtf(dy2 * dy2 + dz2 * dz2 + dx2 * dx2);
		if (len2 < 0.001f)
			return;
		const float inv2 = 1.0f / len2;
		const float dir2x = dx2 * inv2;
		const float dir2y = inv2 * dy2;
		const float dir2z = inv2 * dz2;
		const float excess2 = (len2 <= 0.6f) ? 0.0f : len2 - 0.6f;

		const float q2x = commonF(0x68), q2y = commonF(0x6C), q2z = commonF(0x70), q2w = commonF(0x74);
		const float invQ2 = 1.0f / sqrtf(q2y * q2y + q2z * q2z + q2w * q2w + q2x * q2x);
		const float wn2 = invQ2 * q2w;
		const float nx2 = 0.0f - q2x * invQ2;
		const float ny2 = 0.0f - q2y * invQ2;
		const float nz2 = 0.0f - q2z * invQ2;
		const float ac2 = wn2 * 0.0f;
		const float a82 = wn2 * 0.0f;
		const float a42 = wn2 * 1.0f;
		const float v11 = ac2 + nx2 * 0.0f + (ny2 * 1.0f - nz2 * 0.0f);
		const float v12 = a82 + (nz2 * 0.0f - nx2 * 1.0f) + ny2 * 0.0f;
		const float vw2 = wn2 * 0.0f - (nx2 * 0.0f + nz2 * 1.0f + ny2 * 0.0f);
		const float vz2 = a42 + (nx2 * 0.0f - ny2 * 0.0f) + nz2 * 0.0f;
		const float ec2 = q2x * vw2;
		const float e82 = vw2 * q2y;
		const float e42 = vw2 * q2z;
		const float dot2 = q2x * vz2;
		const float prod2x = (v12 * q2z - vz2 * q2y) + v11 * q2w + ec2;
		const float prod2y = e82 + v12 * q2w + (dot2 - v11 * q2z);
		const float prod2z = e42 + vz2 * q2w + (v11 * q2y - q2x * v12);
		const float prod2w = vw2 * q2w - (v11 * q2x + vz2 * q2z + v12 * q2y);

		float pairBuf2[10] = {0.0f, 0.0f, 0.0f, 0.0f, prod2x, prod2y, prod2z, dir2x, dir2y, dir2z};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_6294B0(thread, pairBuf2);
		const float out2x = pairBuf2[0], out2y = pairBuf2[1], out2z = pairBuf2[2], out2w = pairBuf2[3];
		const float t1 = out2x * q2x;
		const float d8t = q2y * out2w;
		const float d4t = q2z * out2w;
		const float dct = out2w * q2x;
		const float cct = q2w * out2x;
		const float c8t = out2y * q2w;
		const float c4t = out2z * q2w;
		const float t8 = out2z * q2x;
		const float ninec = out2y * q2x;
		const float t9 = q2y * out2x;
		const float qa2x = cct + dct + (out2z * q2y - q2z * out2y);
		const float qa2y = c8t + d8t + (q2z * out2x - t8);
		const float qa2z = c4t + d4t + (ninec - t9);
		const float qa2w = out2w * q2w - (t1 + out2z * q2z + out2y * q2y);
		if (thread->HasCallStackRef())
			return;
		Node* legs = ParamNode(node, 0x258);
		setWorldPos(legs, paramF(0x2A4), paramF(0x2A8), paramF(0x2AC));
		if (thread->HasCallStackRef())
			return;
		setWorldOrient(legs, qa2x, qa2y, qa2z, qa2w);
		if (thread->HasCallStackRef())
			return;
		storePlus58(legs, excess2);
	}

	//  Purpose: physic predicate (@0x578810; port
	//  (thread, int* buf)): polls entity property 0xA7A five
	//  times on the parent params+0x58 node (native repeats
	//  the identical @0x86A6A0 call into five locals, asm
	//  verified) and sets buf[0] = 1 when the values match
	//  0x11 / 0x18 / 0x1F / 0x0F / 0x10 in order, else 0.
	static void Helper_578810(ScriptThread*, int* buf)
	{
		if (!buf)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		Node* receiver = ParamNode(node->m_Parent, 0x58);

		int value0 = 0, value1 = 0, value2 = 0, value3 = 0, value4 = 0;
		if (receiver)
		{
			receiver->GetScriptEntityPropertyValue(0xA7A, (uint8_t*)&value0);
			receiver->GetScriptEntityPropertyValue(0xA7A, (uint8_t*)&value1);
			receiver->GetScriptEntityPropertyValue(0xA7A, (uint8_t*)&value2);
			receiver->GetScriptEntityPropertyValue(0xA7A, (uint8_t*)&value3);
			receiver->GetScriptEntityPropertyValue(0xA7A, (uint8_t*)&value4);
		}
		buf[0] = (value0 == 0x11 || value1 == 0x18 || value2 == 0x1F ||
			value3 == 0x0F || value4 == 0x10) ? 1 : 0;
	}

	//  Purpose: physic predicate (@0x5788E0; port
	//  (thread, int* buf), receiver node = buf[1] word):
	//  re-polls (buf[1] node property 0xF5 node, then that
	//  node's property 0x696 int) checking 0xB, then 0x13,
	//  then 0x29; buf[0] = 0 on the first match, else 1 after
	//  all three native repetitions.
	static void Helper_5788E0(ScriptThread*, int* buf)
	{
		if (!buf)
			return;
		Node* first = (Node*)(uintptr_t)(uint32_t)buf[1];
		const int values[3] = {0xB, 0x13, 0x29};
		for (int i = 0; i < 3; ++i)
		{
			uint32_t midWord = 0;
			if (first)
				first->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&midWord);
			Node* mid = (Node*)(uintptr_t)midWord;
			int value = 0;
			if (mid)
				mid->GetScriptEntityPropertyValue(0x696, (uint8_t*)&value);
			if (value == values[i])
			{
				buf[0] = 0;
				return;
			}
		}
		buf[0] = 1;
	}

	//  Purpose: physic predicate (@0x578980; port
	//  (thread, int* buf)): buf[0] = 1 only when this node's
	//  parent differs from Common params+0x84 node, the
	//  parent params+0x24 node is set, and its entity
	//  properties 0x285 / 0x286 equal 0x17 / 0x13; else 0.
	static void Helper_578980(ScriptThread*, int* buf)
	{
		if (!buf)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		Node* parent = node->m_Parent;
		uint32_t common84 = (CommonScriptNode && CommonScriptNode->m_Parameters)
			? CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)] : 0;
		Node* receiver = ParamNode(parent, 0x24);

		int result = 0;
		if ((uint32_t)(uintptr_t)parent != common84 && receiver)
		{
			int value285 = 0, value286 = 0;
			receiver->GetScriptEntityPropertyValue(0x285, (uint8_t*)&value285);
			receiver->GetScriptEntityPropertyValue(0x286, (uint8_t*)&value286);
			if (value285 == 0x17 && value286 == 0x13)
				result = 1;
		}
		buf[0] = result;
	}

	//  Purpose: Cache-chain teleport/placement helper (@0x578A60,
	//  cdecl (thread, out); out unused natively, called by
	//  State_57E910 on its non-Trigger path): bails when poll
	//  property 0x12 of the Cache params+0x254 node's
	//  params+0x4C node is set or Cache params+0x258's
	//  params+0x140 == 0x1C; journals _86B4B0(0x25) on
	//  Cache+0x254 (params+0xA8 = 0) and _86B4B0(0x6D) here
	//  (params+0x2F8 = 1), TriggerGlobalScript(0x1B5,
	//  {0,0,0,1,0.3,1}) on Cache params+0x264 node's
	//  params+0x3C node; world pos of Cache params+0x260 plus
	//  its ConvertDirectionToWorldSpace(tBuiltin right vec)
	//  * 5 is the target; journals _86B4B0(0x84),
	//  params+0x374 = 0, GetSharedProbe; a probe is placed at
	//  the midpoint (SetPos, raw +0xF0 = 0.3f, property 0xF3 =
	//  length*0.6, raw +0xE8 = Common params+0xBC,
	//  TriggerScript 0x3A/0x3A parent and 0x44/0xAE, then
	//  0x47/0xB1 {mid.x,-1,world,target}); nonzero buffer[0]
	//  sets the Cache+0x260 camera near clip 0.125 and, by
	//  property 0x119, chooses world pos (journal 0x84,
	//  params+0x374 = 1) or the probe resolved pos, else the
	//  target stands; SetWorldPos + SetWorldOrient onto Cache
	//  params+0x258 node's params+0x114 node; when
	//  params+0x374 == 0, SendScript(-7) and (-8) to Cache
	//  params+0x260 node's params+0x14 node; finally
	//  SendScript(-5) to Cache params+0x280 and (-4,
	//  {this,12,1.2f}) to Cache params+0x254 node's
	//  params+0x50 node. Returns only via thread+0x3C gates.
	static void Helper_578A60(ScriptThread* thread, int*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		uint32_t pollWord = 0;
		PollWord_869E80(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4C), 0x12, pollWord);
		if (pollWord != 0)
			return;
		Node* cache258 = ParamNode(CacheScriptNode, 0x258);
		if (cache258 && cache258->m_Parameters &&
			cache258->m_Parameters[0x140 / sizeof(uint32_t)] == 0x1C)
			return;
		Node* cache254 = ParamNode(CacheScriptNode, 0x254);
		if (cache254)
		{
			cache254->_86B4B0(0x25);
			if (cache254->m_Parameters)
				cache254->m_Parameters[0xA8 / sizeof(uint32_t)] = 0;
		}
		node->_86B4B0(0x6D);
		parameters[0x2F8 / sizeof(uint32_t)] = 1;
		{
			float trigArgs[6] = {0.0f, 0.0f, 0.0f, 1.0f, 0.3f, 1.0f};
			Node* trigNode = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x3C);
			if (trigNode)
				trigNode->TriggerGlobalScript(0x1B5, trigArgs);
		}
		if (thread->HasCallStackRef())
			return;
		Node* cache260 = ParamNode(CacheScriptNode, 0x260);
		Vector4f worldPos;
		if (cache260)
			cache260->GetWorldPos(worldPos);
		if (thread->HasCallStackRef())
			return;
		Vector4f rightVec;
		if (tBuiltin)
			tBuiltin->GetRightVector(rightVec);
		else
			rightVec = Vector4f(1.0f, 0.0f, 0.0f, 0.0f);
		int conv[6] = {0, 0, 0,
			*(const int*)&rightVec.x, *(const int*)&rightVec.y, *(const int*)&rightVec.z};
		if (cache260)
			cache260->ConvertDirectionToWorldSpace(conv);
		float target[3] = {
			worldPos.x + *(const float*)&conv[0] * 5.0f,
			worldPos.y + *(const float*)&conv[1] * 5.0f,
			worldPos.z + *(const float*)&conv[2] * 5.0f};
		float chosen[4] = {target[0], target[1], target[2], 0.0f};
		if (thread->HasCallStackRef())
			return;
		node->_86B4B0(0x84);
		parameters[0x374 / sizeof(uint32_t)] = 0;
		CollisionProbe* probe = nullptr;
		node->GetSharedProbe(&probe);
		if (thread->HasCallStackRef())
			return;
		if (probe)
		{
			probe->TriggerGlobalScript(0xB8, nullptr);
			if (thread->HasCallStackRef())
				return;
			float delta[3] = {target[0] - worldPos.x, target[1] - worldPos.y, target[2] - worldPos.z};
			const float lenSq = delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2];
			const float len = sqrtf(lenSq);
			float dirN[3] = {delta[0], delta[1], delta[2]};
			if (lenSq != 0.0f)
			{
				const float inv = 1.0f / len;
				dirN[0] *= inv;
				dirN[1] *= inv;
				dirN[2] *= inv;
			}
			float midpoint[3];
			for (int i = 0; i < 3; ++i)
			{
				const float worldComp = (i == 0) ? worldPos.x : (i == 1) ? worldPos.y : worldPos.z;
				midpoint[i] = dirN[i] * len * 0.5f + worldComp;
			}
			probe->SetPos(Vector4f(midpoint[0], midpoint[1], midpoint[2], 0.0f));
			*(float*)((char*)probe + 0xF0) = 0.3f;
			if (thread->HasCallStackRef())
				return;
			float propF3 = len * 0.6f;
			probe->CallPropertySetter(0xF3, &propF3);
			uint32_t commonBC = (CommonScriptNode && CommonScriptNode->m_Parameters)
				? CommonScriptNode->m_Parameters[0xBC / sizeof(uint32_t)] : 0;
			*(uint32_t*)((char*)probe + 0xE8) = commonBC;
			if (thread->HasCallStackRef())
				return;
			int parentWord = (int)(uintptr_t)node->m_Parent;
			probe->TriggerScript(0x3A, 0x3A, (const uint8_t*)&parentWord);
			if (thread->HasCallStackRef())
				return;
			probe->TriggerScript(0x44, 0xAE, nullptr);
			if (thread->HasCallStackRef())
				return;
			int trig47[8];
			trig47[0] = *(const int*)&midpoint[0];
			trig47[1] = -1;
			trig47[2] = *(const int*)&worldPos.x;
			trig47[3] = *(const int*)&worldPos.y;
			trig47[4] = *(const int*)&worldPos.z;
			trig47[5] = *(const int*)&target[0];
			trig47[6] = *(const int*)&target[1];
			trig47[7] = *(const int*)&target[2];
			probe->TriggerScript(0x47, 0xB1, (const uint8_t*)trig47);
			if (trig47[0] != 0)
			{
				if (cache260)
					((Camera*)cache260)->SetNearClip(0.125f);
				float prop119 = 0.125f;
				probe->GetScriptEntityPropertyValue(0x119, (uint8_t*)&prop119);
				if (prop119 <= 0.0f)
				{
					node->_86B4B0(0x84);
					parameters[0x374 / sizeof(uint32_t)] = 1;
					chosen[0] = worldPos.x;
					chosen[1] = worldPos.y;
					chosen[2] = worldPos.z;
				}
				else
				{
					Vector4f resolvedPos;
					probe->GetResolvedPos(resolvedPos);
					chosen[0] = resolvedPos.x;
					chosen[1] = resolvedPos.y;
					chosen[2] = resolvedPos.z;
				}
			}
		}
		Node* worldNode = ParamNode(cache258, 0x114);
		if (worldNode)
			worldNode->SetWorldPos((int*)chosen);
		if (thread->HasCallStackRef())
			return;
		int orientBuf[4] = {0, 0, 0, 0};
		if (cache260)
			cache260->GetWorldOrient(orientBuf);
		int orientCopy[4];
		for (int i = 0; i < 4; ++i)
			orientCopy[i] = orientBuf[i];
		if (worldNode)
			worldNode->SetWorldOrient(*reinterpret_cast<Orientation*>(orientCopy));
		if (thread->HasCallStackRef())
			return;
		if (parameters[0x374 / sizeof(uint32_t)] == 0)
		{
			Node* node14 = ParamNode(cache260, 0x14);
			int bufSeven[4];
			bufSeven[0] = (int)(uintptr_t)ParamNode(ParamNode(CommonScriptNode, 0x84), 0x50);
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			bufSeven[1] = *(const int*)&zeroVec.x;
			bufSeven[2] = *(const int*)&zeroVec.y;
			bufSeven[3] = *(const int*)&zeroVec.z;
			SendScript(node14, -7, bufSeven);
			if (thread->HasCallStackRef())
				return;
			int bufEight[5];
			bufEight[0] = (int)(uintptr_t)worldNode;
			*(float*)&bufEight[1] = 0.0f;
			*(float*)&bufEight[2] = 0.5f;
			*(float*)&bufEight[3] = 0.5f;
			*(float*)&bufEight[4] = 1.0f;
			SendScript(node14, -8, bufEight);
			if (thread->HasCallStackRef())
				return;
		}
		SendScript(ParamNode(CacheScriptNode, 0x280), -5, nullptr);
		if (thread->HasCallStackRef())
			return;
		int bufFinal[3];
		bufFinal[0] = (int)(uintptr_t)node;
		bufFinal[1] = 12;
		*(float*)&bufFinal[2] = 1.2f;
		SendScript(ParamNode(cache254, 0x50), -4, bufFinal);
	}

	//  Purpose: probe contact echo (@0x5799F0, port
	//  (thread, 0); native single stack thread arg): gated on
	//  params+0x294 == 0, parent params+0x14 != 7 and the
	//  params+0x29C node's params+0x6C not in
	//  {0xB,0x13,0x22,0x29,0x2A}. Clears the params+0x1F0
	//  probe's +0xF0 float, takes GetWorldPos of parent
	//  params+0x50 node, sum = wp + up*0.3 (tBuiltin
	//  GetUpVector @0x487F10, gated), newPt = sum - up*
	//  (parent params+0x10C + 1.3); _86A250(0x47,
	//  {newPt, -1, sum, newPt}) on the probe (native buffer
	//  word 1 = 0xFFFFFFFF), probe +0xF0 = 0.49. When
	//  newPt.x != 0, thread+0x3C clear, probe +0x8C > 0 and
	//  Cache params+0x274 node's params+4 - params+0x370 >
	//  10: _86B4B0(0x83), stamps params+0x370, reads the
	//  probe GetContactPos (@0x91CD80) and SendScript(-19)
	//  with it to the params+0x29C node.
	static void Helper_5799F0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		if (parameters[0x294 / sizeof(uint32_t)] != 0)
			return;

		Node* parent = node->m_Parent;
		uint32_t parent14 = (parent && parent->m_Parameters)
			? parent->m_Parameters[0x14 / sizeof(uint32_t)] : 0;
		if (parent14 == 7)
			return;

		Node* node29C = ParamNode(node, 0x29C);
		uint32_t word6C = (node29C && node29C->m_Parameters)
			? node29C->m_Parameters[0x6C / sizeof(uint32_t)] : 0;
		if (word6C == 0xB || word6C == 0x13 || word6C == 0x22 ||
		    word6C == 0x29 || word6C == 0x2A)
			return;

		Node* physNode = ParamNode(node, 0x1F0);
		if (physNode)
			*(float*)((char*)physNode + 0xF0) = 0.0f;
		if (thread->HasCallStackRef())
			return;

		Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* src50 = ParamNode(parent, 0x50))
			src50->GetWorldPos(worldPos);

		Vector4f upVec(0.0f, 0.0f, 0.0f, 0.0f);
		if (tBuiltin)
			tBuiltin->GetUpVector(upVec);
		const float sumX = upVec.x * 0.3f + worldPos.x;
		const float sumY = upVec.y * 0.3f + worldPos.y;
		const float sumZ = upVec.z * 0.3f + worldPos.z;
		if (thread->HasCallStackRef())
			return;

		Vector4f upVec2(0.0f, 0.0f, 0.0f, 0.0f);
		if (tBuiltin)
			tBuiltin->GetUpVector(upVec2);
		float parent10C = 0.0f;
		if (parent && parent->m_Parameters)
			parent10C = *(float*)&parent->m_Parameters[0x10C / sizeof(uint32_t)];
		const float backOff = parent10C + 1.3f;
		const float newX = sumX - upVec2.x * backOff;
		const float newY = sumY - upVec2.y * backOff;
		const float newZ = sumZ - upVec2.z * backOff;

		int argsBuf[8];
		argsBuf[0] = *(int*)&newX;
		argsBuf[1] = -1;
		argsBuf[2] = *(int*)&sumX;
		argsBuf[3] = *(int*)&sumY;
		argsBuf[4] = *(int*)&sumZ;
		argsBuf[5] = *(int*)&newX;
		argsBuf[6] = *(int*)&newY;
		argsBuf[7] = *(int*)&newZ;
		if (physNode)
			physNode->_86A250(0x47, argsBuf);
		if (physNode)
			*(float*)((char*)physNode + 0xF0) = 0.49f;

		if (newX == 0.0f)
			return;
		if (thread->HasCallStackRef())
			return;
		if (!physNode)
			return;
		if (!(*(float*)((char*)physNode + 0x8C) > 0.0f))
			return;

		Node* cache274 = ParamNode(CacheScriptNode, 0x274);
		int cacheValue = (cache274 && cache274->m_Parameters)
			? (int)cache274->m_Parameters[0x4 / sizeof(uint32_t)] : 0;
		if (!(10 < cacheValue - (int)parameters[0x370 / sizeof(uint32_t)]))
			return;

		node->_86B4B0(0x83);
		parameters[0x370 / sizeof(uint32_t)] = (uint32_t)cacheValue;
		Vector4f contactPos(0.0f, 0.0f, 0.0f, 0.0f);
		static_cast<CollisionProbe*>(physNode)->GetContactPos(contactPos);
		Vector4f sendVec(contactPos.x, contactPos.y, contactPos.z, 0.0f);
		SendScript(node29C, -19, &sendVec);
	}

	//  Purpose: ground/velocity blend helper (@0x57A3E0,
	//  cdecl (thread, float-buf {speed, vec3} as int*): when
	//  the parent is not Common params+0x84's node, the
	//  params+0x1F0 node's raw +0x80 node has property
	//  Cache params+0xCC (@86A130 ga {0,id}) and poll
	//  property 0 clear, Helper_5788E0 zeroing the velocity
	//  params+0x108, copying parent params+0xBC.. pos to
	//  +0xA4/+0xD0, probe words to +0x38/+0x48/+0x3C
	//  (journals 0x23/0x1A/0x1D/5/7/6), then
	//  Helper_5799F0/SendScript(-55) to params+0x29C and
	//  returning; all other entries journal 0x75 and clear
	//  params+0x328. Then when speed > 0 or params+0x144:
	//  probe vec +0x70 (negated when y <= 0, (0,1,0) when its
	//  square < 0.1) is script 0x48 ({B.x,9,B.z,0,B}) on the
	//  probe (journal 0x37, params+0x1D8 = result; result
	//  1/2/3/5 flags params+0x2B8/+0x2BC/+0x2C0/+0x2C8 after
	//  journals 0x64/0x65/0x66/0x68), params+0x68/+0x1DC
	//  copy probe +0xA8/+0x80 (journals 0xB/0x38); when the
	//  probe +0x8C factor (params+0x88 == 1: -0.25) < 0.5,
	//  delta = probe +0x60 vec - params+0xA4 vec drives the
	//  (0x36) up-vector/Helper_5758F0 rewrite of params+0x108
	//  on opposing velocity, else a blend of the up vector
	//  with the input vec (long delta) or delta (coeff
	//  ((0.5-factor)*0.04)/params+0x84 + 0.01) normalized,
	//  scaled by speed into params+0x108 (journals
	//  0x23/0x36, params+0x1CC = candidate), and params+0x378
	//  flag unless params+0x88 == 1 (journal 0x85).
	static void Helper_57A3E0(ScriptThread* thread, int* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		bool fallthrough75 = true;
		uint32_t common84Word = (CommonScriptNode && CommonScriptNode->m_Parameters)
			? CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)] : 0;
		if ((uint32_t)(uintptr_t)node->m_Parent != common84Word)
		{
			Node* physNode = ParamNode(node, 0x1F0);
			uint32_t phys80Word = physNode
				? *(const uint32_t*)((const char*)physNode + 0x80) : 0;
			Node* propNode = (Node*)(uintptr_t)phys80Word;
			uint32_t cacheCC = (CacheScriptNode && CacheScriptNode->m_Parameters)
				? CacheScriptNode->m_Parameters[0xCC / sizeof(uint32_t)] : 0;
			int ga[2] = {0, (int)cacheCC};
			if (propNode)
				propNode->HasPropertyId(ga);
			uint32_t poll0 = 0;
			PollWord_869E80(propNode, 0, poll0);
			if (ga[0] != 0 && poll0 == 0)
			{
				int buf5788[2] = {ga[0], (int)phys80Word};
				ScriptThread::CurrentScriptNode = node;
				Helper_5788E0(thread, buf5788);
				if (buf5788[0] != 0)
				{
					fallthrough75 = false;
					node->_86B4B0(0x23);
					Vector4f zeroVec;
					if (tBuiltin)
						tBuiltin->GetZeroVector(zeroVec);
					parameters[0x108 / sizeof(uint32_t)] = *(const uint32_t*)&zeroVec.x;
					parameters[0x10C / sizeof(uint32_t)] = *(const uint32_t*)&zeroVec.y;
					parameters[0x110 / sizeof(uint32_t)] = *(const uint32_t*)&zeroVec.z;
					Node* parent = node->m_Parent;
					uint32_t parentPos[3] = {0, 0, 0};
					if (parent && parent->m_Parameters)
					{
						parentPos[0] = parent->m_Parameters[0xBC / sizeof(uint32_t)];
						parentPos[1] = parent->m_Parameters[0xC0 / sizeof(uint32_t)];
						parentPos[2] = parent->m_Parameters[0xC4 / sizeof(uint32_t)];
					}
					node->_86B4B0(0x1A);
					parameters[0xA4 / sizeof(uint32_t)] = parentPos[0];
					parameters[0xA8 / sizeof(uint32_t)] = parentPos[1];
					parameters[0xAC / sizeof(uint32_t)] = parentPos[2];
					node->_86B4B0(0x1D);
					parameters[0xD0 / sizeof(uint32_t)] = parentPos[0];
					parameters[0xD4 / sizeof(uint32_t)] = parentPos[1];
					parameters[0xD8 / sizeof(uint32_t)] = parentPos[2];
					uint32_t phys80Now = physNode
						? *(const uint32_t*)((const char*)physNode + 0x80) : 0;
					node->_86B4B0(5);
					parameters[0x38 / sizeof(uint32_t)] = phys80Now;
					float vec70[3] = {0.0f, 0.0f, 0.0f};
					if (physNode)
					{
						vec70[0] = *(const float*)((const char*)physNode + 0x70);
						vec70[1] = *(const float*)((const char*)physNode + 0x74);
						vec70[2] = *(const float*)((const char*)physNode + 0x78);
					}
					node->_86B4B0(7);
					parameters[0x48 / sizeof(uint32_t)] = *(const uint32_t*)&vec70[0];
					parameters[0x4C / sizeof(uint32_t)] = *(const uint32_t*)&vec70[1];
					parameters[0x50 / sizeof(uint32_t)] = *(const uint32_t*)&vec70[2];
					float vec60[3] = {0.0f, 0.0f, 0.0f};
					if (physNode)
					{
						vec60[0] = *(const float*)((const char*)physNode + 0x60);
						vec60[1] = *(const float*)((const char*)physNode + 0x64);
						vec60[2] = *(const float*)((const char*)physNode + 0x68);
					}
					node->_86B4B0(6);
					parameters[0x3C / sizeof(uint32_t)] = *(const uint32_t*)&vec60[0];
					parameters[0x40 / sizeof(uint32_t)] = *(const uint32_t*)&vec60[1];
					parameters[0x44 / sizeof(uint32_t)] = *(const uint32_t*)&vec60[2];
					ScriptThread::CurrentScriptNode = node;
					Helper_5799F0(thread, 0);
					if (!thread->HasCallStackRef())
						SendScript(ParamNode(node, 0x29C), -55, nullptr);
					return;
				}
			}
		}
		if (fallthrough75)
		{
			node->_86B4B0(0x75);
			*(float*)&parameters[0x328 / sizeof(uint32_t)] = 0.0f;
		}
		float speed = args ? *(const float*)&args[0] : 0.0f;
		if (!(speed > 0.0f) && parameters[0x144 / sizeof(uint32_t)] == 0)
			return;
		Node* physNode = ParamNode(node, 0x1F0);
		float vecA[3] = {0.0f, 0.0f, 0.0f};
		float vecB[3] = {0.0f, 0.0f, 0.0f};
		float factor = 0.0f;
		if (physNode)
		{
			vecA[0] = *(const float*)((const char*)physNode + 0x60);
			vecA[1] = *(const float*)((const char*)physNode + 0x64);
			vecA[2] = *(const float*)((const char*)physNode + 0x68);
			factor = *(const float*)((const char*)physNode + 0x8C);
			vecB[0] = *(const float*)((const char*)physNode + 0x70);
			vecB[1] = *(const float*)((const char*)physNode + 0x74);
			vecB[2] = *(const float*)((const char*)physNode + 0x78);
		}
		if (parameters[0x88 / sizeof(uint32_t)] == 1)
			factor -= 0.25f;
		float cand[3] = {vecB[0], vecB[1], vecB[2]};
		if (vecB[1] <= 0.0f)
		{
			cand[0] = -vecB[0];
			cand[1] = -vecB[1];
			cand[2] = -vecB[2];
		}
		if (cand[0] * cand[0] + cand[1] * cand[1] + cand[2] * cand[2] < 0.1f)
		{
			cand[0] = 0.0f;
			cand[1] = 1.0f;
			cand[2] = 0.0f;
		}
		int selBuf[8];
		selBuf[0] = *(const int*)&vecB[0];
		selBuf[1] = 9;
		selBuf[2] = *(const int*)&vecB[2];
		selBuf[3] = 0;
		selBuf[4] = *(const int*)&vecB[0];
		selBuf[5] = *(const int*)&vecB[1];
		selBuf[6] = *(const int*)&vecB[2];
		selBuf[7] = 0;
		if (physNode)
			physNode->_86A250(0x48, selBuf);
		node->_86B4B0(0x37);
		const int sel = selBuf[0];
		parameters[0x1D8 / sizeof(uint32_t)] = (uint32_t)sel;
		if (thread->HasCallStackRef())
			return;
		if (sel == 1)
		{
			node->_86B4B0(0x64);
			parameters[0x2B8 / sizeof(uint32_t)] = 1;
		}
		else if (sel == 2)
		{
			node->_86B4B0(0x65);
			parameters[0x2BC / sizeof(uint32_t)] = 1;
		}
		else if (sel == 3)
		{
			node->_86B4B0(0x66);
			parameters[0x2C0 / sizeof(uint32_t)] = 1;
		}
		else if (sel == 5)
		{
			node->_86B4B0(0x68);
			parameters[0x2C8 / sizeof(uint32_t)] = 1;
		}
		uint32_t physA8 = physNode ? *(const uint32_t*)((const char*)physNode + 0xA8) : 0;
		node->_86B4B0(0xB);
		parameters[0x68 / sizeof(uint32_t)] = physA8;
		uint32_t phys80Copy = physNode ? *(const uint32_t*)((const char*)physNode + 0x80) : 0;
		node->_86B4B0(0x38);
		parameters[0x1DC / sizeof(uint32_t)] = phys80Copy;
		if (!(factor < 0.5f))
			return;
		float delta[3];
		float vec108[3];
		for (int i = 0; i < 3; ++i)
		{
			const int paramVecOff = 0xA4 + i * 4;
			const int param108Off = 0x108 + i * 4;
			delta[i] = vecA[i] - *(const float*)&parameters[paramVecOff / sizeof(uint32_t)];
			vec108[i] = *(const float*)&parameters[param108Off / sizeof(uint32_t)];
		}
		const float candDot108 = cand[0] * vec108[0] + cand[1] * vec108[1] + cand[2] * vec108[2];
		if (candDot108 < 0.0f && cand[1] < 0.51f)
		{
			node->_86B4B0(0x36);
			Vector4f upVec;
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			else
				upVec = Vector4f(0.0f, 1.0f, 0.0f, 0.0f);
			parameters[0x1CC / sizeof(uint32_t)] = *(const uint32_t*)&upVec.x;
			parameters[0x1D0 / sizeof(uint32_t)] = *(const uint32_t*)&upVec.y;
			parameters[0x1D4 / sizeof(uint32_t)] = *(const uint32_t*)&upVec.z;
			int buf5758[10];
			buf5758[0] = 0;
			buf5758[1] = 0;
			buf5758[2] = 0;
			for (int i = 0; i < 3; ++i)
			{
				buf5758[3 + i] = *(const int*)&vec108[i];
				buf5758[6 + i] = *(const int*)&cand[i];
			}
			buf5758[9] = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_5758F0(thread, buf5758);
			node->_86B4B0(0x23);
			for (int i = 0; i < 3; ++i)
			{
				const int off = 0x108 + i * 4;
				parameters[off / sizeof(uint32_t)] = (uint32_t)buf5758[i];
			}
			return;
		}
		Vector4f upVec2;
		if (tBuiltin)
			tBuiltin->GetUpVector(upVec2);
		else
			upVec2 = Vector4f(0.0f, 1.0f, 0.0f, 0.0f);
		float upArr[3] = {upVec2.x, upVec2.y, upVec2.z};
		float inVec[3] = {0.0f, 0.0f, 0.0f};
		if (args)
		{
			inVec[0] = *(const float*)&args[1];
			inVec[1] = *(const float*)&args[2];
			inVec[2] = *(const float*)&args[3];
		}
		const float scale84 = *(const float*)&parameters[0x84 / sizeof(uint32_t)];
		const float inLen = sqrtf(inVec[0] * inVec[0] + inVec[1] * inVec[1] + inVec[2] * inVec[2]);
		const float deltaLen = sqrtf(delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]);
		float outVec[3];
		if (inLen * 0.15f <= deltaLen)
		{
			const float diff = 0.5f - factor;
			for (int i = 0; i < 3; ++i)
				outVec[i] = upArr[i] * diff * 0.8f + inVec[i] * speed * scale84;
		}
		else
		{
			const float coeff = ((0.5f - factor) * 0.04f) / scale84 + 0.01f;
			for (int i = 0; i < 3; ++i)
				outVec[i] = upArr[i] * coeff + delta[i];
		}
		float outSq = outVec[0] * outVec[0] + outVec[1] * outVec[1] + outVec[2] * outVec[2];
		if (outSq > 0.0f)
		{
			if (outSq != 0.0f)
			{
				const float inv = 1.0f / sqrtf(outSq);
				outVec[0] *= inv;
				outVec[1] *= inv;
				outVec[2] *= inv;
			}
			node->_86B4B0(0x23);
			float scaled[3] = {outVec[0] * speed, outVec[1] * speed, outVec[2] * speed};
			parameters[0x108 / sizeof(uint32_t)] = *(const uint32_t*)&scaled[0];
			parameters[0x10C / sizeof(uint32_t)] = *(const uint32_t*)&scaled[1];
			parameters[0x110 / sizeof(uint32_t)] = *(const uint32_t*)&scaled[2];
			node->_86B4B0(0x36);
			parameters[0x1CC / sizeof(uint32_t)] = *(const uint32_t*)&cand[0];
			parameters[0x1D0 / sizeof(uint32_t)] = *(const uint32_t*)&cand[1];
			parameters[0x1D4 / sizeof(uint32_t)] = *(const uint32_t*)&cand[2];
		}
		if (parameters[0x88 / sizeof(uint32_t)] != 1)
		{
			node->_86B4B0(0x85);
			parameters[0x378 / sizeof(uint32_t)] = 1;
		}
	}

	//  Purpose: ground-probe velocity accumulation (@0x57B4E0,
	//  cdecl (thread, 0); called from the State_59C740 dispatch):
	//  dot = -params+0x1D0 (params+0x1CC vec . DownVector). When
	//  dot <= -0.65 or params+0x1D8 == 4 or params+0x2C0 set,
	//  decay params+0x108 vec3 (journals _86B4B0 0x23/0x27/0x28;
	//  *0.85 for +0x138, zeroed for +0x13C, flags +0x138/+0x13C
	//  cleared under |v|^2 < 3, vec zeroed under |v|^2 < 0.01).
	//  Else set params+0x1F0 node's +0xF0 = 0.1, probe it with
	//  _86A250(0x47, probeBuf) (buf[0] hit word), reject when
	//  GetClosestNormal . Down <= -0.65, then steer params+0x108
	//  by the Helper_5750E0 result (args: down vec + params+0x1CC
	//  vec) scaled by ((dot-0.35)+1.4)*20*params+0x84*10, with
	//  the 0.9 damping journal pass; sets params+0x13C = 1.
	static void Helper_57B4E0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};

		const float dot = paramF(0x1CC) * 0.0f + paramF(0x1D4) * 0.0f +
		                  paramF(0x1D0) * -1.0f;
		if (dot <= -0.65f || paramW(0x1D8) == 4 || paramW(0x2C0) != 0)
		{
			if (paramW(0x138) != 0)
			{
				node->_86B4B0(0x23);
				const float vx = paramF(0x108), vy = paramF(0x10C), vz = paramF(0x110);
				paramF(0x108) = vx - vx * 0.15f;
				paramF(0x10C) = vy - vy * 0.15f;
				paramF(0x110) = vz - vz * 0.15f;
			}
			if (paramW(0x13C) != 0)
			{
				node->_86B4B0(0x23);
				paramF(0x108) = paramF(0x108) * 0.0f;
				paramF(0x10C) = paramF(0x10C) * 0.0f;
				paramF(0x110) = paramF(0x110) * 0.0f;
			}
			{
				const float vx = paramF(0x108), vy = paramF(0x10C), vz = paramF(0x110);
				if (vz * vz + vy * vy + vx * vx < 3.0f)
				{
					node->_86B4B0(0x27);
					paramW(0x138) = 0;
					node->_86B4B0(0x28);
					paramW(0x13C) = 0;
				}
			}
			{
				const float vx = paramF(0x108), vy = paramF(0x10C), vz = paramF(0x110);
				if (vz * vz + vy * vy + vx * vx < 0.01f)
				{
					node->_86B4B0(0x23);
					paramW(0x108) = 0;
					paramW(0x10C) = 0;
					paramW(0x110) = 0;
				}
			}
			return;
		}

		Node* physNode = ParamNode(node, 0x1F0);
		if (physNode)
			*(float*)((char*)physNode + 0xF0) = 0.1f;
		if (thread->HasCallStackRef())
			return;

		const float px = paramF(0x2A4), py = paramF(0x2A8), pz = paramF(0x2AC);
		int probeBuf[18] = {0};
		*(float*)&probeBuf[0] = px;
		probeBuf[1] = -1;
		*(float*)&probeBuf[2] = pz;
		*(float*)&probeBuf[3] = py + 0.2f;
		*(float*)&probeBuf[4] = pz;
		*(float*)&probeBuf[5] = px;
		*(float*)&probeBuf[6] = py - 0.2f;
		*(float*)&probeBuf[7] = pz;
		*(float*)&probeBuf[9] = dot;
		*(float*)&probeBuf[11] = pz;
		*(float*)&probeBuf[12] = py + 0.2f;
		*(float*)&probeBuf[13] = pz;
		*(float*)&probeBuf[14] = px;
		*(float*)&probeBuf[15] = py - 0.2f;
		*(float*)&probeBuf[16] = pz;
		if (physNode)
			physNode->_86A250(0x47, probeBuf);

		Vector4f downVec(0.0f, -1.0f, 0.0f, 0.0f);
		if (tBuiltin)
			tBuiltin->GetDownVector(downVec);
		if (probeBuf[0] != 0)
		{
			Vector4f closest(0.0f, 0.0f, 0.0f, 0.0f);
			if (physNode)
				static_cast<CollisionProbe*>(physNode)->GetClosestNormal(closest);
			const float ndot = downVec.y * closest.y + downVec.z * closest.z +
			                   downVec.x * closest.x;
			if (ndot <= -0.65f)
				return;
		}

		int args5750[9] = {0};
		*(float*)&args5750[3] = downVec.x;
		*(float*)&args5750[4] = downVec.y;
		*(float*)&args5750[5] = downVec.z;
		*(float*)&args5750[6] = paramF(0x1CC);
		*(float*)&args5750[7] = paramF(0x1D0);
		*(float*)&args5750[8] = paramF(0x1D4);
		ScriptThread::CurrentScriptNode = node;
		Helper_5750E0(thread, args5750);
		if (thread->HasCallStackRef())
			return;

		const float rx = *(float*)&args5750[0];
		const float ry = *(float*)&args5750[1];
		const float rz = *(float*)&args5750[2];
		if (rx * paramF(0x108) + rz * paramF(0x110) + ry * paramF(0x10C) < 0.0f)
		{
			node->_86B4B0(0x23);
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			paramF(0x108) = zeroVec.x;
			paramF(0x10C) = zeroVec.y;
			paramF(0x110) = zeroVec.z;
		}

		node->_86B4B0(0x23);
		paramF(0x108) = paramF(0x108) * 0.9f;
		paramF(0x10C) = paramF(0x10C) * 0.9f;
		paramF(0x110) = paramF(0x110) * 0.9f;

		const float scaleBase = ((dot - 0.35f) + 1.4f) * 20.0f;
		const float param84 = paramF(0x84);
		const float newX = scaleBase * rx * param84 * 10.0f + paramF(0x108);
		const float newY = scaleBase * ry * param84 * 10.0f + paramF(0x10C);
		const float newZ = scaleBase * rz * param84 * 10.0f + paramF(0x110);
		node->_86B4B0(0x23);
		paramF(0x108) = newX;
		paramF(0x10C) = newY;
		paramF(0x110) = newZ;
		node->_86B4B0(0x28);
		paramW(0x13C) = 1;
	}

	//  Purpose: yaw/snap orientation step (@0x57C220, cdecl
	//  (thread, buf); buf[0] as float is the caller-supplied
	//  time factor -- native State_57E840 seeds Scene::TimePassed
	//  at buf+0 and State_59C740 seeds params+0x84 there; called
	//  by State_57E840): gated on params+0x298. Branch A
	//  (params+0x98 == 0 and node29c params+0xA4/+0xA8 target
	//  set): target pos from GetWorldPos on the params+0xA8 node
	//  (@88CA80) or node29c params+0xAC vec; builds the basis
	//  matrix (Up x dir, Up, dir) -> Helper_46BB10 target quat,
	//  angle to params+0xDC quat via Helper_46BA10 of
	//  target*conj(current); snaps when angle <= dt-scaled
	//  threshold * 1.001, else Y-rotates current by -/+half
	//  threshold (sign from ConvertDirectionFromWorldSpace of
	//  dir, @88CA20 on the parent; journal 0x1E), then stores
	//  the target quat (journal 0x1E) and normalizes it
	//  (journal 0x1E). Branch B (params+0x98 == 0 otherwise):
	//  Y-rotates params+0xDC by params+0x24*0.017453*dt*-0.5
	//  (journal 0x1E), then normalizes (journal 0x1E). Tail
	//  (params+0x98 > 0): decrements params+0x98 by
	//  (node29c+0x8C)*dt (journal 0x17); on expiry checks
	//  params+0x5C vec against the parent-world InVector
	//  (@88C9C0): dot <= -0.75 zeroes it (journal 0xA),
	//  sets +0x284 (0x59), Helper_5799F0 + SendScript(-55) to
	//  node29c; otherwise clears +0x280 (0x58) and polls the
	//  parent's params+0x58 node property 1 (re-arms
	//  params+0x98 = 0.25 with 0x17 when != 4); sets +0x284=1.
	static void Helper_57C220(ScriptThread* thread, int* buf)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto loadParamsQuat = [&](float* q)
		{
			q[0] = paramF(0xDC);
			q[1] = paramF(0xE0);
			q[2] = paramF(0xE4);
			q[3] = paramF(0xE8);
		};
		auto storeParamsQuat = [&](const float* q)
		{
			paramF(0xDC) = q[0];
			paramF(0xE0) = q[1];
			paramF(0xE4) = q[2];
			paramF(0xE8) = q[3];
		};
		auto normalizeParamsQuat = [&]()
		{
			float q[4];
			loadParamsQuat(q);
			const float inv = 1.0f / sqrtf(q[0] * q[0] + q[1] * q[1] +
			                                 q[2] * q[2] + q[3] * q[3]);
			q[0] = q[0] * inv;
			q[1] = q[1] * inv;
			q[2] = q[2] * inv;
			q[3] = q[3] * inv;
			storeParamsQuat(q);
		};
		//  Native rotation q * axisAngle((0,1,0), angle): the
		//  axis x/z terms are literal 0.0 multipliers in the
		//  pseudocode/asm (cos/sin from @4659A0/@465AA0).
		auto rotateAboutY = [](const float* q, float cosA, float sinA, float* out)
		{
			out[0] = q[0] * cosA - q[2] * sinA;
			out[1] = q[3] * sinA + q[1] * cosA;
			out[2] = q[0] * sinA + q[2] * cosA;
			out[3] = cosA * q[3] - q[1] * sinA;
		};

		if (paramW(0x298) == 0)
			return;

		const float dt = buf ? *(float*)&buf[0] : 0.0f;
		Node* node29c = ParamNode(node, 0x29C);
		uint32_t* np = node29c && node29c->m_Parameters ? node29c->m_Parameters : nullptr;
		auto npW = [&](int byteOffset) -> uint32_t
		{
			return np ? np[byteOffset / sizeof(uint32_t)] : 0;
		};
		auto npF = [&](int byteOffset) -> float
		{
			return np ? *reinterpret_cast<float*>(&np[byteOffset / sizeof(uint32_t)]) : 0.0f;
		};
		const bool hasTarget = npW(0xA8) != 0 || npW(0xA4) != 0;
		Node* parent = node->m_Parent;

		if (paramF(0x98) == 0.0f && hasTarget)
		{
			float posX, posY, posZ;
			if (npW(0xA4) == 0)
			{
				Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
				Node* targetNode = (Node*)(uintptr_t)npW(0xA8);
				if (targetNode)
					targetNode->GetWorldPos(worldPos);
				posX = worldPos.x;
				posY = worldPos.y;
				posZ = worldPos.z;
				if (thread->HasCallStackRef())
					return;
			}
			else
			{
				posX = npF(0xAC);
				posY = npF(0xB0);
				posZ = npF(0xB4);
			}
			(void)posY;
			const float dx = posX - paramF(0x2A4);
			const float dz = posZ - paramF(0x2AC);
			float dirX, dirY, dirZ;
			if (dx * dx + dz * dz == 0.0f)
			{
				dirX = dx;
				dirY = 0.0f;
				dirZ = dz;
			}
			else
			{
				const float inv = 1.0f / sqrtf(dx * dx + dz * dz);
				dirX = dx * inv;
				dirY = inv * 0.0f;
				dirZ = dz * inv;
			}

			const float matrix[16] = {
				dirZ, 0.0f, -dirX, 0.0f,
				0.0f, 1.0f, 0.0f, 0.0f,
				dirX, dirY, dirZ, 0.0f,
				0.0f, 0.0f, 0.0f, 1.0f,
			};
			float targetQuat[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			Helper_46BB10(matrix, targetQuat);

			float curQuat[4];
			loadParamsQuat(curQuat);
			const float conjQuat[4] = {-curQuat[0], -curQuat[1], -curQuat[2], curQuat[3]};
			float relQuat[4];
			relQuat[0] = targetQuat[3] * conjQuat[0] + conjQuat[3] * targetQuat[0] +
			             targetQuat[1] * conjQuat[2] - targetQuat[2] * conjQuat[1];
			relQuat[1] = targetQuat[3] * conjQuat[1] + conjQuat[3] * targetQuat[1] +
			             targetQuat[2] * conjQuat[0] - targetQuat[0] * conjQuat[2];
			relQuat[2] = targetQuat[3] * conjQuat[2] + conjQuat[3] * targetQuat[2] +
			             targetQuat[0] * conjQuat[1] - targetQuat[1] * conjQuat[0];
			relQuat[3] = targetQuat[3] * conjQuat[3] - targetQuat[0] * conjQuat[0] -
			             targetQuat[1] * conjQuat[1] - targetQuat[2] * conjQuat[2];

			float angle = 0.0f;
			float axisOut[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			Helper_46BA10(relQuat, &angle, axisOut);
			if (angle > 3.1415927f)
				angle = 6.2831855f - angle;

			float threshold = dt * 6.2831855f;
			{
				const float vx = paramF(0x108), vy = paramF(0x10C), vz = paramF(0x110);
				if (vx * vx + vz * vz + vy * vy > 1.0f)
					threshold = dt * 10.995575f;
			}

			if (angle <= threshold * 1.001f)
			{
				node->_86B4B0(0x1E);
				storeParamsQuat(targetQuat);
			}
			else
			{
				int conv[6] = {0, 0, 0,
				               *(const int*)&dirX, *(const int*)&dirY, *(const int*)&dirZ};
				if (parent)
					parent->ConvertDirectionFromWorldSpace(conv);
				const float convX = *(float*)&conv[0];
				const float rotAngle = convX >= 0.0f ? threshold * -0.5f
				                                    : -threshold * -0.5f;
				node->_86B4B0(0x1E);
				float q[4];
				loadParamsQuat(q);
				const float cosA = Helper_4659A0(rotAngle);
				const float sinA = Helper_465AA0(rotAngle);
				float rotated[4];
				rotateAboutY(q, cosA, sinA, rotated);
				storeParamsQuat(rotated);
			}

			node->_86B4B0(0x1E);
			storeParamsQuat(targetQuat);
			node->_86B4B0(0x1E);
			normalizeParamsQuat();
		}
		else if (paramF(0x98) == 0.0f)
		{
			const float rotAngle = paramF(0x24) * 0.017453f * dt * -0.5f;
			node->_86B4B0(0x1E);
			float q[4];
			loadParamsQuat(q);
			const float cosA = Helper_4659A0(rotAngle);
			const float sinA = Helper_465AA0(rotAngle);
			float rotated[4];
			rotateAboutY(q, cosA, sinA, rotated);
			storeParamsQuat(rotated);

			node->_86B4B0(0x1E);
			normalizeParamsQuat();
		}

		if (paramF(0x98) <= 0.0f)
			return;

		const float rate = node29c ? *(const float*)((const char*)node29c + 0x8C) : 0.0f;
		node->_86B4B0(0x17);
		const float remaining = paramF(0x98) - rate * dt;
		paramF(0x98) = remaining;
		if (remaining > 0.0f)
			return;

		node->_86B4B0(0x17);
		paramF(0x98) = 0.0f;
		const float vecX = paramF(0x5C), vecY = paramF(0x60), vecZ = paramF(0x64);

		auto pollAndMaybeRearm = [&]()
		{
			uint32_t pollOut = 0;
			PollWord_869E80(ParamNode(parent, 0x58), 1, pollOut);
			if (pollOut != 4)
			{
				node->_86B4B0(0x17);
				paramF(0x98) = 0.25f;
			}
		};

		if (vecX == 0.0f && vecY == 0.0f && vecZ == 0.0f)
		{
			if (paramW(0x280) != 0)
			{
				node->_86B4B0(0x58);
				paramW(0x280) = 0;
				pollAndMaybeRearm();
			}
		}
		else
		{
			Vector4f inVec(0.0f, 0.0f, 1.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			int conv[6] = {0, 0, 0,
			               *(const int*)&inVec.x, *(const int*)&inVec.y, *(const int*)&inVec.z};
			if (parent)
				parent->ConvertDirectionToWorldSpace(conv);
			const float convX = *(float*)&conv[0];
			const float convY = *(float*)&conv[1];
			const float convZ = *(float*)&conv[2];
			const float dot = convX * vecX + convZ * vecZ + convY * vecY;
			if (dot <= -0.75f)
			{
				node->_86B4B0(0xA);
				Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				paramF(0x5C) = zeroVec.x;
				paramF(0x60) = zeroVec.y;
				paramF(0x64) = zeroVec.z;
				node->_86B4B0(0x59);
				paramW(0x284) = 1;
				ScriptThread::CurrentScriptNode = node;
				Helper_5799F0(thread, 0);
				if (!thread->HasCallStackRef())
					SendScript(node29c, -55, nullptr);
				return;
			}
			if (paramW(0x280) != 0)
			{
				node->_86B4B0(0x58);
				paramW(0x280) = 0;
				pollAndMaybeRearm();
			}
		}

		node->_86B4B0(0x59);
		paramW(0x284) = 1;
	}

	//  Purpose: collision-flag / disable-bit setter
	//  (@0x57DBD0; port (thread, int* buf)): flags =
	//  Common params+0xC0 + params+0xBC, zeroed when
	//  params+0x7C set; when the parent is not Common
	//  params+0x84 node, adds Common params+0xD0 unless the
	//  params+0x29C node's params+0x6C == 0x22, and updates
	//  the params+0x20C node's collision flags
	//  (SetCollisionFlags_5719B0) when flags differ from its
	//  +0x68 byte. Tail toggles flags bit 0 (@0x500BE0
	//  SetFlags on each node's +0x28 word, & 0xFFE): buf[0]
	//  == 0 clears it on params+0x250/+0x254/+0x258 and sets
	//  it on +0x20C; otherwise the inverse.
	static void Helper_57DBD0(ScriptThread*, int* buf)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* parent = node->m_Parent;

		uint32_t flags = 0;
		uint32_t common84 = 0;
		uint32_t commonD0 = 0;
		if (CommonScriptNode && CommonScriptNode->m_Parameters)
		{
			uint32_t* cp = CommonScriptNode->m_Parameters;
			flags = cp[0xC0 / sizeof(uint32_t)] + cp[0xBC / sizeof(uint32_t)];
			common84 = cp[0x84 / sizeof(uint32_t)];
			commonD0 = cp[0xD0 / sizeof(uint32_t)];
		}
		if (parameters[0x7C / sizeof(uint32_t)] != 0)
			flags = 0;

		if ((uint32_t)(uintptr_t)parent != common84)
		{
			Node* node29C = ParamNode(node, 0x29C);
			uint32_t word6C = (node29C && node29C->m_Parameters)
				? node29C->m_Parameters[0x6C / sizeof(uint32_t)] : 0;
			if (node29C && word6C != 0x22)
				flags += commonD0;
			Node* target20C = ParamNode(node, 0x20C);
			if (target20C &&
			    flags != (uint32_t)(*(uint8_t*)((char*)target20C + 0x68) & 0xFF))
				SetCollisionFlags_5719B0(target20C, (int)flags);
		}

		if (!buf)
			return;
		auto setFlags = [](Node* target, uint32_t value)
		{
			if (target)
				target->SetFlags((int)value);
		};
		auto nodeFlags = [](Node* target) -> uint32_t
		{
			return target ? (uint32_t)target->m_Flags.m_Flags : 0;
		};
		Node* node250 = ParamNode(node, 0x250);
		Node* node254 = ParamNode(node, 0x254);
		Node* node258 = ParamNode(node, 0x258);
		Node* node20C = ParamNode(node, 0x20C);
		if (buf[0] == 0)
		{
			setFlags(node250, nodeFlags(node250) & 0xFFE);
			setFlags(node254, nodeFlags(node254) & 0xFFE);
			setFlags(node258, nodeFlags(node258) & 0xFFE);
			setFlags(node20C, (nodeFlags(node20C) & 0xFFE) | 1);
		}
		else
		{
			setFlags(node250, (nodeFlags(node250) & 0xFFE) | 1);
			setFlags(node254, (nodeFlags(node254) & 0xFFE) | 1);
			setFlags(node258, (nodeFlags(node258) & 0xFFE) | 1);
			setFlags(node20C, nodeFlags(node20C) & 0xFFE);
		}
	}

	//  Purpose: main thread handler @0x57DCF0 (jump table
	//  @0x57DFBC; thread handler for the 0x57DCF0 methods):
	//  state 0 AdjustStackSize(0x5A), seeds five quaternion
	//  locals (0,0,0,1) at local byte offsets 0x00/0x54/0x7C/
	//  0x108/0x124, journals _86B4B0(0x5D), params+0x294 = 0,
	//  runs Helper_579EB0 (reset pass above); gate pop(1);
	//  Helper_576510 (MovementCollision snapshot); gate
	//  pop(2); _86B4B0(0x3D) + params+0x1F8 = 1. States 1/2
	//  enter at the pop(1)/pop(2) gates, 3/4 at pop(4);
	//  success epilogue state=3 + SetSleepTime(-1.0f, false)
	//  @48F2E0; pop paths decrement the stack size by 0x5A
	//  and PopFromCallstack.
	static void Handler_57DCF0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(0x5A);
			const int quatOffsets[5] = {0x00, 0x54, 0x7C, 0x108, 0x124};
			for (int g = 0; g < 5; ++g)
			{
				const int base = quatOffsets[g] / 4;
				*reinterpret_cast<float*>(&thread->CurrentLocalSlot(base + 0)) = 0.0f;
				*reinterpret_cast<float*>(&thread->CurrentLocalSlot(base + 1)) = 0.0f;
				*reinterpret_cast<float*>(&thread->CurrentLocalSlot(base + 2)) = 0.0f;
				*reinterpret_cast<float*>(&thread->CurrentLocalSlot(base + 3)) = 1.0f;
			}
			node->_86B4B0(0x5D);
			parameters[0x294 / sizeof(uint32_t)] = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_579EB0(thread, 0);
			goto GATE1;
		}

		case 1:
			goto GATE1;

		case 2:
			goto GATE2;

		case 3:
		case 4:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(4);
				if (result == -1)
					goto POP_EXIT;
				if (result == 1)
					return;
			}
			break;

		default:
			goto POP_EXIT;
		}
		goto EPILOGUE;

	GATE1:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_576510(thread, 0);

	GATE2:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(0x3D);
		parameters[0x1F8 / sizeof(uint32_t)] = 1;

	EPILOGUE:
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(-1.0f, false);
		return;

	POP_EXIT:
		for (int i = 0; i < 0x5A; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x1A0 (@0x57DFD0):
	//  args[0] == 12 gate kept from the stub; then
	//  SendScript(-5) to Cache params+0x280, poll property 4
	//  of the parent's params+0x58 node and when set
	//  TriggerGlobalScript(0x176, {1}) on it (gate), poll
	//  property 2 of Cache params+0x390, then
	//  TriggerGlobalScript(0x1C9, {poll,4.0f,Cache
	//  params+0x2E0,1,1}) on Cache params+0x264 node's
	//  params+0x24 node (gate); by params+0x374, SendScript
	//  (-8, {Common+0x84 node's params+0x50,0,1.3,0.3,2.0})
	//  or (-9, {same,0}) to Cache params+0x260 node's
	//  params+0x14 node (gate), then SendScript(-10) there;
	//  journal 0x6D, params+0x2F8 = 0, GetOrient (discarded
	//  buffer), local slot 0 quat = params+0x2E8 quat tilted
	//  by cos/sin(-pi/2) (@4659A0/@465AA0): {c*x-s*z,
	//  c*y+s*w, c*z+s*x, c*w-s*y}, copied through journals
	//  0x1C/0x1B/0x1E/0x1F into params+0xC0/+0xB0/+0xDC/+0xEC
	//  and SetOrient on the parent; SendScript(-19,
	//  params+0x2DC vec3) to params+0x29C (gate), the same
	//  slot-0 copy/SetOrient repeated, Cache params+0x254
	//  journal 0x25 with params+0xA8 = 1; tail decrease.
	static void State_57DFD0(ScriptThread* thread, void* args)
	{
		if (*(const int*)args != 12)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* parent = node->m_Parent;
		SendScript(ParamNode(CacheScriptNode, 0x280), -5, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t poll4 = 0;
		Node* parent58 = ParamNode(parent, 0x58);
		PollWord_869E80(parent58, 4, poll4);
		if (poll4 != 0)
		{
			int buf176[1] = {1};
			if (parent58)
				parent58->TriggerGlobalScript(0x176, buf176);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		uint32_t poll2 = 0;
		PollWord_869E80(ParamNode(CacheScriptNode, 0x390), 2, poll2);
		int buf1C9[5];
		buf1C9[0] = (int)poll2;
		*(float*)&buf1C9[1] = 4.0f;
		buf1C9[2] = (CacheScriptNode && CacheScriptNode->m_Parameters)
			? (int)CacheScriptNode->m_Parameters[0x2E0 / sizeof(uint32_t)] : 0;
		buf1C9[3] = 1;
		buf1C9[4] = 1;
		Node* trig1C9Node = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24);
		if (trig1C9Node)
			trig1C9Node->TriggerGlobalScript(0x1C9, buf1C9);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* node14 = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
		int common84Word = (int)(uintptr_t)ParamNode(ParamNode(CommonScriptNode, 0x84), 0x50);
		if (parameters[0x374 / sizeof(uint32_t)] == 0)
		{
			int bufSend8[5];
			bufSend8[0] = common84Word;
			bufSend8[1] = 0;
			*(float*)&bufSend8[2] = 1.3f;
			*(float*)&bufSend8[3] = 0.3f;
			*(float*)&bufSend8[4] = 2.0f;
			SendScript(node14, -8, bufSend8);
		}
		else
		{
			int bufSend9[2] = {common84Word, 0};
			SendScript(node14, -9, bufSend9);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		SendScript(node14, -10, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0x6D);
		parameters[0x2F8 / sizeof(uint32_t)] = 0;
		Orientation discardedOrient;
		node->GetOrient(discardedOrient);
		(void)discardedOrient;
		float quatIn[4];
		for (int i = 0; i < 4; ++i)
		{
			const int off = 0x2E8 + i * 4;
			quatIn[i] = *(const float*)&parameters[off / sizeof(uint32_t)];
		}
		const float tiltCos = Helper_4659A0(-1.5707963705062866f);
		const float tiltSin = Helper_465AA0(-1.5707963705062866f);
		float tilted[4] = {
			tiltCos * quatIn[0] - tiltSin * quatIn[2],
			tiltCos * quatIn[1] + tiltSin * quatIn[3],
			tiltCos * quatIn[2] + tiltSin * quatIn[0],
			tiltCos * quatIn[3] - tiltSin * quatIn[1]};
		for (int i = 0; i < 4; ++i)
			*reinterpret_cast<float*>(&thread->CurrentLocalSlot(i)) = tilted[i];
		auto copySlotQuat = [&]()
		{
			float slotQuat[4];
			for (int i = 0; i < 4; ++i)
				slotQuat[i] = *reinterpret_cast<float*>(&thread->CurrentLocalSlot(i));
			const int copyOffsets[4] = {0xC0, 0xB0, 0xDC, 0xEC};
			const int copyJournals[4] = {0x1C, 0x1B, 0x1E, 0x1F};
			for (int c = 0; c < 4; ++c)
			{
				node->_86B4B0(copyJournals[c]);
				for (int i = 0; i < 4; ++i)
				{
					const int off = copyOffsets[c] + i * 4;
					parameters[off / sizeof(uint32_t)] = *(const uint32_t*)&slotQuat[i];
				}
			}
			if (parent)
			{
				float orientWords[4];
				for (int i = 0; i < 4; ++i)
				{
					const int off = 0xDC + i * 4;
					orientWords[i] = *(const float*)&parameters[off / sizeof(uint32_t)];
				}
				parent->SetOrient(*reinterpret_cast<Orientation*>(orientWords));
			}
		};
		copySlotQuat();
		int buf2DC[3];
		for (int i = 0; i < 3; ++i)
		{
			const int off = 0x2DC + i * 4;
			buf2DC[i] = (int)parameters[off / sizeof(uint32_t)];
		}
		SendScript(ParamNode(node, 0x29C), -19, buf2DC);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		copySlotQuat();
		Node* cache254 = ParamNode(CacheScriptNode, 0x254);
		if (cache254)
		{
			cache254->_86B4B0(0x25);
			if (cache254->m_Parameters)
				cache254->m_Parameters[0xA8 / sizeof(uint32_t)] = 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x523 (@0x57EA20):
	//  contact-push scan run on the physic node when its
	//  parent's params+0x14 != 7. Resolves the parent object
	//  with the probe at params+0x1F0 (@88D0A0, {Common+0xBC,
	//  probe}), sets the parent contact filter {Common+0xBC}
	//  (@88CD10), then scans parent contacts (@88CD30/
	//  @88CED0) using the thread-local entry block at
	//  CurrentLocalOffset (+0x24 index zeroed first, +0x28
	//  contact node, +0x2C contact node's grandparent). For
	//  each contact whose grandparent HasPropertyId
	//  (@86A130) the Cache params+0x1BC word: stores the
	//  self-minus-grandparent world-pos delta (@88CA80 on
	//  this node and on the grandparent) at +0x30 with y
	//  zeroed, converts it to world space on the grandparent
	//  (@88C9C0) into +0x3C; when that x is in (-0.75, 0.75),
	//  normalizes {x,0,0} into +0x48, converts that to world
	//  space on the grandparent, pushes +0x48 =
	//  upVector*6 + dir*12 (tBuiltin @487F10), journals 0xF6
	//  on CacheScriptNode (@86B4B0), scales +0x48 by property
	//  0x191 (@86A6A0 float) of element 1 of the Cache
	//  params+0x458 list(entity), and SendScript(-2) to the
	//  parent with {5.0f, grandparent, grandparent,
	//  params+0x254, scaled dir, parent world pos + up
	//  vector, 1}. Index +0x24 increments per contact; every
	//  thread+0x3C gate bails to the tail
	//  DecreaseStateMessageCount (@48CD50 at 0x57F804).
	//  Null guards on the Cache/Common/contact chains are
	//  port-side (native dereferences them directly).
	static void State_57EA20(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		Node* parent = node->m_Parent;

		auto entryWord = [&](int byteOffset) -> int&
		{
			return thread->CurrentLocalSlot(byteOffset / sizeof(int));
		};
		auto entryFloat = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(byteOffset / sizeof(int)));
		};

		if (!parent || !parent->m_Parameters ||
		    (int)parent->m_Parameters[0x14 / sizeof(uint32_t)] == 7)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		const int commonBC = (CommonScriptNode && CommonScriptNode->m_Parameters)
			? (int)CommonScriptNode->m_Parameters[0xBC / sizeof(uint32_t)] : 0;

		{
			int probeBuf[2] = {commonBC, (int)parameters[0x1F0 / sizeof(uint32_t)]};
			parent->ResolveObjectUsingProbe(probeBuf);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			int filterBuf[1] = {commonBC};
			parent->SetContactFilter(filterBuf);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		entryWord(0x24) = 0;

		while (true)
		{
			int countBuf[1] = {0};
			parent->Contacts(countBuf);
			if (countBuf[0] <= entryWord(0x24))
				break;

			int nodeBuf[2] = {0, entryWord(0x24)};
			parent->GetContactNode(nodeBuf);
			entryWord(0x28) = nodeBuf[0];
			if (thread->HasCallStackRef())
				break;

			Node* contactNode = (Node*)(uintptr_t)(uint32_t)nodeBuf[0];
			Node* contactParent = contactNode ? contactNode->m_Parent : nullptr;
			if (contactParent)
			{
				Node* grandparent = contactParent->m_Parent;
				entryWord(0x2C) = (int)(uintptr_t)grandparent;
				if (grandparent)
				{
					int hasBuf[2] = {0, (CacheScriptNode && CacheScriptNode->m_Parameters)
						? (int)CacheScriptNode->m_Parameters[0x1BC / sizeof(uint32_t)] : 0};
					if (grandparent->m_ScriptEntity)
						grandparent->HasPropertyId(hasBuf);
					if (hasBuf[0] != 0)
					{
						Vector4f selfPos(0.0f, 0.0f, 0.0f, 0.0f);
						node->GetWorldPos(selfPos);
						Vector4f grandPos(0.0f, 0.0f, 0.0f, 0.0f);
						grandparent->GetWorldPos(grandPos);
						entryFloat(0x30) = selfPos.x - grandPos.x;
						entryFloat(0x34) = selfPos.y - grandPos.y;
						entryFloat(0x38) = selfPos.z - grandPos.z;
						if (thread->HasCallStackRef())
							break;

						entryFloat(0x34) = 0.0f;
						{
							int conv[6] = {0, 0, 0,
								*(const int*)&entryFloat(0x30),
								*(const int*)&entryFloat(0x34),
								*(const int*)&entryFloat(0x38)};
							grandparent->ConvertDirectionToWorldSpace(conv);
							entryFloat(0x3C) = *(const float*)&conv[0];
							entryFloat(0x40) = *(const float*)&conv[1];
							entryFloat(0x44) = *(const float*)&conv[2];
						}
						if (thread->HasCallStackRef())
							break;

						const float dirX = entryFloat(0x3C);
						if (dirX < 0.75f && -0.75f < dirX)
						{
							entryFloat(0x48) = dirX;
							entryFloat(0x4C) = 0.0f;
							entryFloat(0x50) = 0.0f;
							float nx = dirX, ny = 0.0f, nz = 0.0f;
							const float len2 = dirX * dirX;
							if (len2 != 0.0f)
							{
								const float invLen = 1.0f / sqrtf(len2);
								nx = dirX * invLen;
								ny = 0.0f * invLen;
								nz = 0.0f * invLen;
							}
							entryFloat(0x48) = nx;
							entryFloat(0x4C) = ny;
							entryFloat(0x50) = nz;

							{
								int conv[6] = {0, 0, 0,
									*(const int*)&nx,
									*(const int*)&ny,
									*(const int*)&nz};
								grandparent->ConvertDirectionToWorldSpace(conv);
								entryFloat(0x48) = *(const float*)&conv[0];
								entryFloat(0x4C) = *(const float*)&conv[1];
								entryFloat(0x50) = *(const float*)&conv[2];
							}
							if (thread->HasCallStackRef())
								break;

							Vector4f upVec(0.0f, 0.0f, 0.0f, 0.0f);
							if (tBuiltin)
								tBuiltin->GetUpVector(upVec);
							entryFloat(0x48) = upVec.x * 6.0f + entryFloat(0x48) * 12.0f;
							entryFloat(0x4C) = upVec.y * 6.0f + entryFloat(0x4C) * 12.0f;
							entryFloat(0x50) = upVec.z * 6.0f + entryFloat(0x50) * 12.0f;

							if (CacheScriptNode)
								CacheScriptNode->_86B4B0(0xF6);

							float prop191 = 0.0f;
							{
								const uint32_t cache458 = (CacheScriptNode && CacheScriptNode->m_Parameters)
									? CacheScriptNode->m_Parameters[0x458 / sizeof(uint32_t)] : 0;
								DataType* const list65 = (DataType*)GlobalScriptsArray[65];
								const int elemSize = list65
									? *(const int*)((const char*)list65 + 0x24) : 0;
								Node* pollNode = nullptr;
								if (cache458 >= 0x1000000 && elemSize > 0)
								{
									auto* list = (std::vector<char>*)(uintptr_t)cache458;
									if (list->size() >= static_cast<size_t>(elemSize) * 4 * 2)
										pollNode = *(Node**)(list->data() + elemSize * 4);
								}
								if (pollNode && pollNode->m_ScriptEntity)
									pollNode->GetScriptEntityPropertyValue(0x191, (uint8_t*)&prop191);
							}
							entryFloat(0x48) *= prop191;
							entryFloat(0x4C) *= prop191;
							entryFloat(0x50) *= prop191;

							Vector4f parentPos(0.0f, 0.0f, 0.0f, 0.0f);
							parent->GetWorldPos(parentPos);
							Vector4f upVec2(0.0f, 0.0f, 0.0f, 0.0f);
							if (tBuiltin)
								tBuiltin->GetUpVector(upVec2);
							const float sumX = parentPos.x + upVec2.x;
							const float sumY = parentPos.y + upVec2.y;
							const float sumZ = parentPos.z + upVec2.z;

							float five = 5.0f;
							int sendBuf[11];
							sendBuf[0] = *(const int*)&five;
							sendBuf[1] = entryWord(0x2C);
							sendBuf[2] = entryWord(0x2C);
							sendBuf[3] = (int)parameters[0x254 / sizeof(uint32_t)];
							sendBuf[4] = *(const int*)&entryFloat(0x48);
							sendBuf[5] = *(const int*)&entryFloat(0x4C);
							sendBuf[6] = *(const int*)&entryFloat(0x50);
							sendBuf[7] = *(const int*)&sumX;
							sendBuf[8] = *(const int*)&sumY;
							sendBuf[9] = *(const int*)&sumZ;
							sendBuf[10] = 1;
							SendScript(parent, -2, sendBuf);
							if (thread->HasCallStackRef())
								break;
						}
					}
				}
			}
			entryWord(0x24) = entryWord(0x24) + 1;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: ground-probe landing step (@0x57F840, cdecl
	//  (thread, args); args is pushed by callers @588390/@580FD0
	//  but never read in the body, so it is unnamed here): reads
	//  the MovementCollision probe mode via _86A250(0x48,{0,9}) on
	//  params+0x1F0 (journal 0x37 -> params+0x1D8, mode flags
	//  1/2/3/5 -> params+0x2B8/+0x2BC/+0x2C0/+0x2C8), copies the
	//  probe words (+0x80/+0x70/+0x60) into params+0x38/+0x48/
	//  +0x3C, then probes _86A250(0x47) along the segment from
	//  params+0xA4+(0,0.7,0) to the velocity-predicted point
	//  (+0.7y), probe radius (+0xF0) 0.49f then 0.3f on retry.
	//  On a double miss it resets the velocity/pos copies from
	//  the parent and gates on Helper_578810/5788E0; on a hit it
	//  re-copies the probe fields, converts the probe direction
	//  on the parent, and may tilt params+0xDC quat by
	//  acos(|convX|)*0.375+-0.25 (journals 0x1E/0x17/0x19).
	//  Both paths run Helper_5799F0 and SendScript(-55) to the
	//  params+0x29C node; the hit path also journals 0x59 and
	//  clears params+0x284 when tilted. Early exit when the
	//  params+0x29C node's params+0x6C is 0x13/0x22/0x29/0x34.
	static void Helper_57F840(ScriptThread* thread, int*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		Node* physNode = ParamNode(node, 0x1F0);
		if (!physNode)
			return;
		Node* parent = node->m_Parent;

		int modeBuf[2] = {0, 9};
		physNode->_86A250(0x48, modeBuf);
		const int mode = modeBuf[0];
		node->_86B4B0(0x37);
		paramW(0x1D8) = (uint32_t)mode;
		if (thread->HasCallStackRef())
			return;
		if (mode == 1)
		{
			node->_86B4B0(100);
			paramW(0x2B8) = 1;
		}
		else if (mode == 2)
		{
			node->_86B4B0(0x65);
			paramW(0x2BC) = 1;
		}
		else if (mode == 3)
		{
			node->_86B4B0(0x66);
			paramW(0x2C0) = 1;
		}
		else if (mode == 5)
		{
			node->_86B4B0(0x68);
			paramW(0x2C8) = 1;
		}

		auto copyPhysFields = [&]()
		{
			const uint32_t word80 = *(const uint32_t*)((const char*)physNode + 0x80);
			node->_86B4B0(5);
			paramW(0x38) = word80;
			const uint32_t vec70[3] = {
				*(const uint32_t*)((const char*)physNode + 0x70),
				*(const uint32_t*)((const char*)physNode + 0x74),
				*(const uint32_t*)((const char*)physNode + 0x78)};
			node->_86B4B0(7);
			paramW(0x48) = vec70[0];
			paramW(0x4C) = vec70[1];
			paramW(0x50) = vec70[2];
			const uint32_t vec60[3] = {
				*(const uint32_t*)((const char*)physNode + 0x60),
				*(const uint32_t*)((const char*)physNode + 0x64),
				*(const uint32_t*)((const char*)physNode + 0x68)};
			node->_86B4B0(6);
			paramW(0x3C) = vec60[0];
			paramW(0x40) = vec60[1];
			paramW(0x44) = vec60[2];
		};
		auto copyVec3 = [&](int dstOffset, int srcOffset)
		{
			for (int i = 0; i < 3; ++i)
				paramW(dstOffset + i * 4) = paramW(srcOffset + i * 4);
		};
		auto storeZeroVec = [&]()
		{
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			paramW(0x108) = *(uint32_t*)&zeroVec.x;
			paramW(0x10C) = *(uint32_t*)&zeroVec.y;
			paramW(0x110) = *(uint32_t*)&zeroVec.z;
		};
		auto cacheWordCC = [&]() -> uint32_t
		{
			return (CacheScriptNode && CacheScriptNode->m_Parameters)
				? CacheScriptNode->m_Parameters[0xCC / sizeof(uint32_t)] : 0;
		};

		copyPhysFields();

		Node* node29C = ParamNode(node, 0x29C);
		const uint32_t word6C = (node29C && node29C->m_Parameters)
			? node29C->m_Parameters[0x6C / sizeof(uint32_t)] : 0;
		if (word6C == 0x13 || word6C == 0x22 || word6C == 0x29 || word6C == 0x34)
		{
			node->_86B4B0(0x23);
			paramW(0x108) = 0;
			paramW(0x10C) = 0;
			paramW(0x110) = 0;
			node->_86B4B0(0x1D);
			copyVec3(0xD0, 0xA4);
			return;
		}

		const float invDt = 1.0f / *(float*)&paramW(0x84);
		const float startX = *(float*)&paramW(0xA4);
		const float startY = *(float*)&paramW(0xA8) + 0.7f;
		const float startZ = *(float*)&paramW(0xAC);
		const float endX = (*(float*)&paramW(0x12C) * invDt +
			*(float*)&paramW(0x108)) * 0.7f + startX;
		const float endY = (*(float*)&paramW(0x130) * invDt +
			*(float*)&paramW(0x10C)) * 0.7f + startY;
		const float endZ = (*(float*)&paramW(0x134) * invDt +
			*(float*)&paramW(0x110)) * 0.7f + startZ;
		auto runProbe47 = [&]() -> int
		{
			uint32_t buf[8];
			buf[0] = 0;
			buf[1] = 0xFFFFFFFF;
			buf[2] = *(uint32_t*)&startX;
			buf[3] = *(uint32_t*)&startY;
			buf[4] = *(uint32_t*)&startZ;
			buf[5] = *(uint32_t*)&endX;
			const float probeEndY = endY + 0.7f;
			buf[6] = *(uint32_t*)&probeEndY;
			buf[7] = *(uint32_t*)&endZ;
			physNode->_86A250(0x47, buf);
			return (int)buf[0];
		};

		*(float*)((char*)physNode + 0xF0) = 0.49f;
		if (thread->HasCallStackRef())
			return;
		int hit = runProbe47();
		if (hit == 0)
		{
			*(float*)((char*)physNode + 0xF0) = 0.3f;
			if (thread->HasCallStackRef())
				return;
			hit = runProbe47();
			if (hit == 0)
			{
				node->_86B4B0(0x23);
				storeZeroVec();
				uint32_t parentBC[3] = {0, 0, 0};
				if (parent && parent->m_Parameters)
					for (int i = 0; i < 3; ++i)
						parentBC[i] = parent->m_Parameters[(0xBC + i * 4) / sizeof(uint32_t)];
				node->_86B4B0(0x1A);
				paramW(0xA4) = parentBC[0];
				paramW(0xA8) = parentBC[1];
				paramW(0xAC) = parentBC[2];
				node->_86B4B0(0x1D);
				copyVec3(0xD0, 0xA4);

				int hasBuf[2] = {0, 0};
				ScriptThread::CurrentScriptNode = node;
				Helper_578810(thread, hasBuf);
				hasBuf[1] = (int)cacheWordCC();
				Node* node38 = (Node*)(uintptr_t)paramW(0x38);
				if (node38)
					node38->HasPropertyId(hasBuf);
				else
					hasBuf[0] = 0;
				if (hasBuf[0] != 0)
				{
					uint32_t poll0 = 0;
					PollWord_869E80(node38, 0, poll0);
					if (poll0 == 0)
					{
						Helper_5788E0(thread, hasBuf);
						if (hasBuf[0] != 0)
						{
							node->_86B4B0(0x23);
							storeZeroVec();
							node->_86B4B0(0x1D);
							copyVec3(0xD0, 0xA4);
							node->_86B4B0(0x1E);
							for (int i = 0; i < 4; ++i)
								paramW(0xDC + i * 4) = paramW(0xB0 + i * 4);
							node->_86B4B0(0x17);
							paramW(0x98) = 0;
						}
					}
				}
				ScriptThread::CurrentScriptNode = node;
				Helper_5799F0(thread, 0);
				if (thread->HasCallStackRef())
					return;
				SendScript(node29C, -55, nullptr);
				return;
			}
		}

		copyPhysFields();
		node->_86B4B0(0x23);
		storeZeroVec();
		{
			uint32_t parentBC[3] = {0, 0, 0};
			if (parent && parent->m_Parameters)
				for (int i = 0; i < 3; ++i)
					parentBC[i] = parent->m_Parameters[(0xBC + i * 4) / sizeof(uint32_t)];
			node->_86B4B0(0x1A);
			paramW(0xA4) = parentBC[0];
			paramW(0xA8) = parentBC[1];
			paramW(0xAC) = parentBC[2];
		}
		node->_86B4B0(0x1D);
		copyVec3(0xD0, 0xA4);

		const float physY = *(float*)&paramW(0x4C);
		const float physAngle8C = *(const float*)((const char*)physNode + 0x8C);
		bool tiltDone = false;
		int out810[1] = {0};
		ScriptThread::CurrentScriptNode = node;
		Helper_578810(thread, out810);
		if (!((0.5f <= fabsf(physY)) || (physAngle8C < 0.0f) ||
		      (paramW(0x284) == 0 || out810[0] == 0)))
		{
			node->_86B4B0(10);
			paramW(0x5C) = paramW(0x48);
			paramW(0x60) = paramW(0x4C);
			paramW(0x64) = paramW(0x50);
			float conv[6] = {0.0f, 0.0f, 0.0f,
				*(float*)&paramW(0x48), *(float*)&paramW(0x4C), *(float*)&paramW(0x50)};
			if (parent)
				parent->ConvertDirectionFromWorldSpace((int*)conv);
			if (thread->HasCallStackRef())
				return;
			float convX = conv[0];
			float convY = conv[1];
			float convZ = conv[2];
			if (convX != 0.0f || convY != 0.0f || convZ != 0.0f)
			{
				const float len2 = convX * convX + convY * convY + convZ * convZ;
				if (len2 != 0.0f)
				{
					const float invLen = 1.0f / sqrtf(len2);
					convX *= invLen;
					convY *= invLen;
					convZ *= invLen;
				}
			}
			int tiltFlag = 1;
			if (paramW(0x9C) != 0 && 0.0f <= convX && paramW(0xA0) == 0)
				tiltFlag = 0;

			bool listFour = false;
			bool gotoTilt = false;
			const uint32_t parent14 = (parent && parent->m_Parameters)
				? parent->m_Parameters[0x14 / sizeof(uint32_t)] : 0;
			if (parent14 == 7)
			{
				gotoTilt = true;
			}
			else
			{
				uint32_t poll22 = 0;
				PollWord_869E80(ParamNode(parent, 0x58), 0x22, poll22);
				if (poll22 == 0)
				{
					gotoTilt = true;
				}
				else
				{
					int hasBuf[2] = {out810[0], (int)cacheWordCC()};
					Node* node38 = (Node*)(uintptr_t)paramW(0x38);
					if (node38)
						node38->HasPropertyId(hasBuf);
					else
						hasBuf[0] = 0;
					bool toTilt = false;
					if (hasBuf[0] == 0)
					{
						toTilt = true;
					}
					else
					{
						uint32_t poll0 = 0;
						PollWord_869E80(node38, 0, poll0);
						if (poll0 != 0)
						{
							toTilt = true;
						}
						else
						{
							Node* cache278Node = ParamNode(CacheScriptNode, 0x278);
							Node* cache278_20 = ParamNode(cache278Node, 0x20);
							uint32_t pollCache = 0;
							PollWord_869E80(cache278_20, 0, pollCache);
							if (cache278_20)
								cache278_20->_86B4B0(0);
							int prop2A8 = 0;
							if (node38)
								node38->GetScriptEntityPropertyValue(0x2A8, (uint8_t*)&prop2A8);
							const int parent18Word = (parent && parent->m_Parameters)
								? (int)parent->m_Parameters[0x18 / sizeof(uint32_t)] : 0;
							int listVal = -1;
							if (GlobalScriptsArray[58] && GlobalScriptsArray[216] &&
							    pollCache != 0)
							{
								const int stride58 = *(const int*)((const char*)(const void*)GlobalScriptsArray[58] + 0x24);
								const int stride216 = *(const int*)((const char*)(const void*)GlobalScriptsArray[216] + 0x24);
								char* listA = *(char**)(uintptr_t)(pollCache + 4);
								char* listB = listA ? *(char**)(listA + 4) : nullptr;
								char* listC = listB ? *(char**)(listB + stride58 * parent18Word * 4) : nullptr;
								char* listD = listC ? *(char**)(listC + 4) : nullptr;
								char* listE = listD ? *(char**)(listD + 4) : nullptr;
								if (listE)
									listVal = *(const int*)(listE + stride216 * prop2A8 * 4);
							}
							if (listVal == 4)
								listFour = true;
							else
								toTilt = true;
						}
					}
					if (toTilt)
						gotoTilt = true;
				}
			}

			if (listFour)
			{
				tiltDone = true;
			}
			else if (gotoTilt)
			{
				if (tiltFlag != 0)
				{
					const bool positive = (0.0f <= convX);
					const float angle = positive
						? (-0.25f - acosf(convX) * 0.75f * 0.5f)
						: (acosf(-convX) * 0.75f * 0.5f + 0.25f);
					node->_86B4B0(0x1E);
					const float qx = *(float*)&paramW(0xB0);
					const float qy = *(float*)&paramW(0xB4);
					const float qz = *(float*)&paramW(0xB8);
					const float qw = *(float*)&paramW(0xBC);
					const float cosA = Helper_4659A0(angle);
					const float sinA = Helper_465AA0(angle);
					const float axisTerm = qw * 0.0f;
					*(float*)&paramW(0xDC) = axisTerm + qx * cosA + (qy * 0.0f - qz * sinA);
					*(float*)&paramW(0xE0) = qw * sinA + (qz * 0.0f - qx * 0.0f) + cosA * qy;
					*(float*)&paramW(0xE4) = axisTerm + (qx * sinA - qy * 0.0f) + cosA * qz;
					*(float*)&paramW(0xE8) = cosA * qw - (qy * sinA + qx * 0.0f + qz * 0.0f);
					node->_86B4B0(0x17);
					paramW(0x98) = 0x3D4CCCCD;
					node->_86B4B0(0x19);
					paramW(0xA0) = positive ? 1 : 0;
					tiltDone = true;
				}
				else
				{
					tiltDone = true;
				}
			}
		}

		{
			int hasBuf[2] = {0, (int)cacheWordCC()};
			Node* node38 = (Node*)(uintptr_t)paramW(0x38);
			if (node38)
				node38->HasPropertyId(hasBuf);
			else
				hasBuf[0] = 0;
			if (hasBuf[0] != 0)
			{
				uint32_t poll0 = 0;
				PollWord_869E80(node38, 0, poll0);
				if (poll0 == 0)
					Helper_5788E0(thread, hasBuf);
			}
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_5799F0(thread, 0);
		if (thread->HasCallStackRef())
			return;
		SendScript(node29C, -55, nullptr);
		if (thread->HasCallStackRef())
			return;
		if (tiltDone)
		{
			node->_86B4B0(0x59);
			paramW(0x284) = 0;
		}
		node->_86B4B0(0x1D);
		copyVec3(0xD0, 0xA4);
	}

	//  Purpose: probe-and-normal step (@0x580FD0, cdecl
	//  (thread, args)): args float buffer is {outFlag, speed,
	//  dirX, dirY, dirZ} (words 2..4 read on entry, word 0
	//  written 1 on a hit / 0 when attempts run out). Decrements
	//  params+0x27C (clamped at 0, journal 0x57), builds the
	//  probe segment from params+0xA4 along dir (distance
	//  params+0x84*max(speed,2) and lift+0.66 when
	//  params+0x88==1, else 0.2) to that point minus (0,0.11,0),
	//  and probes _86A250(0x47,{0,1,start,end}) on the probe
	//  (params+0x1F0) with one attempt, or two when the
	//  params+0x300/+0x2C4/Common-chain gates pass and the
	//  params+0x314 counter reaches 7 (second hit must also
	//  agree with the params+0x308 normal, dot>=0.95, or it
	//  retries as attempt 1). On a hit it flips the probe
	//  normal (+0x70) upward, falls back to (0,1,0) when short
	//  or near-flat, journals the mode from _86A250(0x48,{0,9})
	//  like @57F840, stores the normal to
	//  params+0x1CC (and +0x308 on attempt 1), converts it on
	//  the parent, then dispatches on the probe angle (+0x8C):
	//  Helper_57F840 when zero, Helper_57A3E0 when small and
	//  positive, else blends dir*0.25 with the up vector into
	//  params+0x108*speed. Tail journals 0x7B, saves the start
	//  to params+0x348, and clears the probe scratch words.
	static void Helper_580FD0(ScriptThread* thread, int* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
			return;
		uint32_t* parameters = node->m_Parameters;
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		float* argF = (float*)args;
		Node* physNode = ParamNode(node, 0x1F0);
		if (!physNode)
			return;
		Node* parent = node->m_Parent;

		const float inVecX = argF[2];
		const float inVecY = argF[3];
		const float inVecZ = argF[4];
		int outFlag = 1;

		node->_86B4B0(0x57);
		{
			const int decremented = (int)paramW(0x27C) - 1;
			paramW(0x27C) = (uint32_t)decremented;
			if (decremented < 0)
			{
				node->_86B4B0(0x57);
				paramW(0x27C) = 0;
			}
		}

		float distance = 0.2f;
		float lift = 0.0f;
		if (paramW(0x88) == 1)
		{
			lift = 0.5f;
			distance = (argF[1] >= 2.0f)
				? *(float*)&paramW(0x84) * argF[1]
				: *(float*)&paramW(0x84) * 2.0f;
		}
		const float liftPlus = lift + 0.66f;
		const float posX = *(float*)&paramW(0xA4);
		const float posY = *(float*)&paramW(0xA8);
		const float posZ = *(float*)&paramW(0xAC);
		const float startX = liftPlus * 0.0f + inVecX * distance + posX;
		const float startY = liftPlus * 1.0f + inVecY * distance + posY;
		const float startZ = liftPlus * 0.0f + inVecZ * distance + posZ;
		const float endX = inVecX * distance + posX - 0.0f;
		const float endY = inVecY * distance + posY - 0.11f;
		const float endZ = inVecZ * distance + posZ - 0.0f;

		*(uint32_t*)((char*)physNode + 0x118) = paramW(0x300);
		*(uint32_t*)((char*)physNode + 0x11C) = paramW(0x304);

		int attempt = 1;
		node->_86B4B0(0x72);
		const int attemptCounter = (int)paramW(0x314) + 1;
		paramW(0x314) = (uint32_t)attemptCounter;
		bool secondAttempt = false;
		if (paramW(0x300) != 0 && paramW(0x2C4) == 0 &&
		    parent != ParamNode(CommonScriptNode, 0x84))
		{
			Node* parent4C = ParamNode(parent, 0x4C);
			const uint32_t word10 = (parent4C && parent4C->m_Parameters)
				? parent4C->m_Parameters[0x10 / sizeof(uint32_t)] : 0;
			if (word10 == 0 && attemptCounter >= 7)
				secondAttempt = true;
		}
		if (secondAttempt)
		{
			node->_86B4B0(0x72);
			paramW(0x314) = 0;
			attempt = 2;
		}

		float normalX = 0.0f;
		float normalY = 0.0f;
		float normalZ = 0.0f;
		bool hit = false;
		int attemptsLeft = 1;
		while (true)
		{
			if (secondAttempt)
			{
				*(uint8_t*)((char*)physNode + 0x120) = 0;
				attemptsLeft = attempt;
			}
			while (true)
			{
				uint32_t probeBuf[8];
				probeBuf[0] = 0;
				probeBuf[1] = 1;
				probeBuf[2] = *(uint32_t*)&startX;
				probeBuf[3] = *(uint32_t*)&startY;
				probeBuf[4] = *(uint32_t*)&startZ;
				probeBuf[5] = *(uint32_t*)&endX;
				probeBuf[6] = *(uint32_t*)&endY;
				probeBuf[7] = *(uint32_t*)&endZ;
				physNode->_86A250(0x47, probeBuf);
				if (probeBuf[0] != 0)
				{
					hit = true;
					break;
				}
				attemptsLeft -= 1;
				attempt = attemptsLeft;
				node->_86B4B0(0x6F);
				paramW(0x300) = 0;
				node->_86B4B0(0x70);
				paramW(0x304) = 0;
				*(uint32_t*)((char*)physNode + 0x118) = paramW(0x300);
				*(uint32_t*)((char*)physNode + 0x11C) = paramW(0x304);
				*(uint8_t*)((char*)physNode + 0x120) = 0;
				if (attemptsLeft < 1)
					break;
			}
			if (!hit)
				break;
			const float probeNX = *(const float*)((const char*)physNode + 0x70);
			const float probeNY = *(const float*)((const char*)physNode + 0x74);
			const float probeNZ = *(const float*)((const char*)physNode + 0x78);
			normalX = probeNX;
			normalY = probeNY;
			normalZ = probeNZ;
			if (normalY <= 0.0f)
			{
				normalX = 0.0f - probeNX;
				normalY = 0.0f - probeNY;
				normalZ = 0.0f - probeNZ;
			}
			if (normalX * normalX + normalZ * normalZ + normalY * normalY < 0.1f)
			{
				normalX = 0.0f;
				normalY = 1.0f;
				normalZ = 0.0f;
			}
			if (!secondAttempt || attemptsLeft != 2)
				break;
			const float prevNX = *(float*)&paramW(0x308);
			const float prevNY = *(float*)&paramW(0x30C);
			const float prevNZ = *(float*)&paramW(0x310);
			if (0.95f <= normalX * prevNX + prevNZ * normalZ + prevNY * normalY)
				break;
			attempt = 1;
			attemptsLeft = 1;
			node->_86B4B0(0x6F);
			paramW(0x300) = 0;
			node->_86B4B0(0x70);
			paramW(0x304) = 0;
			*(uint32_t*)((char*)physNode + 0x118) = paramW(0x300);
			*(uint32_t*)((char*)physNode + 0x11C) = paramW(0x304);
		}

		if (hit)
		{
			const uint32_t phys84 = *(const uint32_t*)((const char*)physNode + 0x84);
			node->_86B4B0(0x6F);
			paramW(0x300) = phys84;
			const uint32_t phys88 = *(const uint32_t*)((const char*)physNode + 0x88);
			node->_86B4B0(0x70);
			paramW(0x304) = phys88;

			int modeBuf[2] = {0, 9};
			physNode->_86A250(0x48, modeBuf);
			node->_86B4B0(0x37);
			const int mode = modeBuf[0];
			paramW(0x1D8) = (uint32_t)mode;
			if (thread->HasCallStackRef())
				return;
			if (mode == 1)
			{
				node->_86B4B0(100);
				paramW(0x2B8) = 1;
			}
			else if (mode == 2)
			{
				node->_86B4B0(0x65);
				paramW(0x2BC) = 1;
			}
			else if (mode == 3)
			{
				node->_86B4B0(0x66);
				paramW(0x2C0) = 1;
			}
			else if (mode == 5)
			{
				node->_86B4B0(0x68);
				paramW(0x2C8) = 1;
			}
			else if (mode == 6)
			{
				node->_86B4B0(0x67);
				paramW(0x2C4) = 1;
			}
			else if (mode != 4)
			{
				node->_86B4B0(0x67);
				paramW(0x2C4) = 0;
			}

			const uint32_t physA8 = *(const uint32_t*)((const char*)physNode + 0xA8);
			node->_86B4B0(0x0B);
			paramW(0x68) = physA8;
			const float threshold = lift + 0.15f;
			const float physAngle8C0 = *(const float*)((const char*)physNode + 0x8C);
			if (normalY < 0.51f && physAngle8C0 < threshold)
			{
				normalX = 0.0f;
				normalY = 1.0f;
				normalZ = 0.0f;
			}
			node->_86B4B0(0x36);
			paramW(0x1CC) = *(uint32_t*)&normalX;
			paramW(0x1D0) = *(uint32_t*)&normalY;
			paramW(0x1D4) = *(uint32_t*)&normalZ;
			if (attempt == 1)
			{
				node->_86B4B0(0x71);
				paramW(0x308) = paramW(0x1CC);
				paramW(0x30C) = paramW(0x1D0);
				paramW(0x310) = paramW(0x1D4);
			}
			float convBuf[6] = {0.0f, 0.0f, 0.0f, normalX, normalY, normalZ};
			if (parent)
				parent->ConvertDirectionFromWorldSpace((int*)convBuf);
			if (thread->HasCallStackRef())
				return;

			const float physAngle8C = *(const float*)((const char*)physNode + 0x8C);
			if (physAngle8C <= threshold)
			{
				if (paramW(0x88) == 1)
				{
					if (!(physAngle8C != 0.0f))
					{
						int threshBuf[1] = {(int)*(const uint32_t*)&threshold};
						ScriptThread::CurrentScriptNode = node;
						Helper_57F840(thread, threshBuf);
						if (thread->HasCallStackRef())
							return;
					}
					else if (physAngle8C <= 0.0f)
					{
					}
					else
					{
						const uint32_t phys80 = *(const uint32_t*)((const char*)physNode + 0x80);
						node->_86B4B0(0x38);
						paramW(0x1DC) = phys80;
						node->_86B4B0(10);
						Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
						if (tBuiltin)
							tBuiltin->GetZeroVector(zeroVec);
						paramW(0x5C) = *(uint32_t*)&zeroVec.x;
						paramW(0x60) = *(uint32_t*)&zeroVec.y;
						paramW(0x64) = *(uint32_t*)&zeroVec.z;
						float buf57A3[4] = {argF[1], inVecX, inVecY, inVecZ};
						ScriptThread::CurrentScriptNode = node;
						Helper_57A3E0(thread, (int*)buf57A3);
						if (thread->HasCallStackRef())
							return;
					}
				}
			}
			else
			{
				const uint32_t phys80 = *(const uint32_t*)((const char*)physNode + 0x80);
				node->_86B4B0(0x38);
				paramW(0x1DC) = phys80;
				node->_86B4B0(0x75);
				paramW(0x328) = 0;
				if (paramW(0x2C0) == 0)
				{
					node->_86B4B0(0x62);
					paramW(0x2B0) = 0;
				}
				if (argF[1] > 0.0f)
				{
					float blendX = 0.0f;
					float blendY = 0.0f;
					float blendZ = 0.0f;
					if (threshold < physAngle8C)
					{
						const float scale = (0.0f - (((physAngle8C - 0.15f) - lift) * 0.04f) /
							*(float*)&paramW(0x84)) + 0.01f;
						Vector4f upVec(0.0f, 1.0f, 0.0f, 0.0f);
						if (tBuiltin)
							tBuiltin->GetUpVector(upVec);
						blendX = upVec.x * scale + inVecX * 0.25f;
						blendY = upVec.y * scale + inVecY * 0.25f;
						blendZ = upVec.z * scale + inVecZ * 0.25f;
					}
					Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
					if (tBuiltin)
						tBuiltin->GetZeroVector(zeroVec);
					if (blendX != zeroVec.x || blendY != zeroVec.y || blendZ != zeroVec.z)
					{
						float dirX = blendX;
						float dirY = blendY;
						float dirZ = blendZ;
						const float len2 = blendX * blendX + blendZ * blendZ + blendY * blendY;
						if (len2 != 0.0f)
						{
							const float invLen = 1.0f / sqrtf(len2);
							dirX = blendX * invLen;
							dirY = blendY * invLen;
							dirZ = blendZ * invLen;
						}
						node->_86B4B0(0x23);
						const float speed = argF[1];
						*(float*)&paramW(0x108) = dirX * speed;
						*(float*)&paramW(0x10C) = dirY * speed;
						*(float*)&paramW(0x110) = dirZ * speed;
					}
				}
			}
		}

		const int tailAttempt = hit ? attempt : 0;
		node->_86B4B0(0x7B);
		paramW(0x348) = *(uint32_t*)&startX;
		paramW(0x34C) = *(uint32_t*)&startY;
		paramW(0x350) = *(uint32_t*)&startZ;
		if (tailAttempt == 0)
		{
			node->_86B4B0(0x6F);
			paramW(0x300) = 0;
			node->_86B4B0(0x70);
			paramW(0x304) = 0;
			node->_86B4B0(0x71);
			paramW(0x308) = 0;
			paramW(0x30C) = 0;
			paramW(0x310) = 0;
			outFlag = 0;
		}
		*(uint32_t*)((char*)physNode + 0x118) = 0;
		*(uint32_t*)((char*)physNode + 0x11C) = 0;
		*(uint8_t*)((char*)physNode + 0x120) = 0;
		args[0] = outFlag;
	}

	//  Purpose: falling-direction probe fixup (@0x582530,
	//  cdecl (thread, buf); buf is a float view: input dir
	//  at words 3..5, output dir written to words 0..2;
	//  callstack gates return without writing): only when
	//  params+0x294 == 1, params+0x10C > 0 and input dirY < 0,
	//  takes the shared probe (@88C790) on this node:
	//  TriggerGlobalScript(0xB8) on it, SetPos to
	//  (params+0x2A4, params+0x2A8+0.25, params+0x2AC),
	//  probe+0xF0 = params+0x210 - 0.01, CallPropertySetter
	//  (0xF3, 1.5f) on it, probe+0xE8 = Common params+0xBC,
	//  TriggerScript(0x3A,0x3A,{parent}) on it (parent =
	//  node+0x40) with journal 0x30 on the parent around a
	//  loop over the parent's params+0xD8 list(entity)
	//  (GlobalScriptsArray[65] scale at +0x24, elements via
	//  [[list+4]+4 + scale*i*4]) triggering (0x3A,0x3A,{elem})
	//  on the probe for each nonzero element; then poll-4
	//  (@869E80) of the parent's params+0x58 node is
	//  re-dispatched as _86A250(0x3A) on the params+0x1F0 node
	//  when set; TriggerScript(0x44,0xAE,null) on the probe;
	//  TriggerScript(0x47,0xB1,{0,-1,probe world pos,
	//  world pos + up*1.5}) on the probe (@88CA80). On a zero
	//  result word the output Y is zeroed and the XZ input
	//  renormalized when |XZ|^2 >= 0.05, else params+0x10C
	//  is cleared (journal 0x23, params+0x108 vec rewritten).
	//  All other paths echo the input dir to the output.
	static void Helper_582530(ScriptThread* thread, int* buf)
	{
		if (!buf)
			return;
		float* bufF = reinterpret_cast<float*>(buf);
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		auto paramW = [&](int byteOffset) -> uint32_t& { return parameters[byteOffset / sizeof(uint32_t)]; };
		auto paramF = [&](int byteOffset) -> float& { return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]); };
		const float inX = bufF[3];
		const float inY = bufF[4];
		const float inZ = bufF[5];
		float outX = inX, outY = inY, outZ = inZ;

		if (paramW(0x294) == 1 && paramF(0x10C) > 0.0f && inY < 0.0f)
		{
			uint32_t probeWord = 0;
			node->GetSharedProbe((CollisionProbe**)&probeWord);
			Node* probe = (Node*)(uintptr_t)probeWord;
			if (thread->HasCallStackRef())
				return;
			if (probe)
			{
				probe->TriggerGlobalScript(0xB8, nullptr);
				if (thread->HasCallStackRef())
					return;
				probe->SetPos(Vector4f(paramF(0x2A4), paramF(0x2A8) + 0.25f, paramF(0x2AC), 0.0f));
				*(float*)((char*)probe + 0xF0) = paramF(0x210) - 0.01f;
				if (thread->HasCallStackRef())
					return;
				float setterValue = 1.5f;
				probe->CallPropertySetter(0xF3, &setterValue);
				const uint32_t commonBC = (CommonScriptNode && CommonScriptNode->m_Parameters)
					? CommonScriptNode->m_Parameters[0xBC / sizeof(uint32_t)] : 0;
				*(uint32_t*)((char*)probe + 0xE8) = commonBC;
				if (thread->HasCallStackRef())
					return;
				{
					int trigWord = (int)(uintptr_t)node->m_Parent;
					probe->TriggerScript(0x3A, 0x3A, (const uint8_t*)&trigWord);
				}
				if (thread->HasCallStackRef())
					return;

				Node* parent = node->m_Parent;
				if (parent)
				{
					auto listScale = []() -> int
					{
						DataType* listType = (DataType*)GlobalScriptsArray[65];
						return listType ? *(const int32_t*)((const char*)listType + 0x24) : 0;
					};
					auto listWordNow = [&]() -> uint32_t
					{
						return parent->m_Parameters ? parent->m_Parameters[0xD8 / sizeof(uint32_t)] : 0;
					};
					auto listCountMinus1 = [&]() -> int
					{
						const uint32_t listWord = listWordNow();
						const int scale = listScale();
						if (!listWord || scale == 0)
							return -1;
						return *(const int32_t*)(uintptr_t)(listWord + 8) / scale - 1;
					};
					auto listElemAt = [&](int index) -> uint32_t
					{
						const uint32_t listWord = listWordNow();
						const int scale = listScale();
						if (!listWord || scale == 0)
							return 0;
						const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
						if (!mid)
							return 0;
						const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
						if (!base)
							return 0;
						return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
					};
					parent->_86B4B0(0x30);
					int elemIndex = 0;
					if (listCountMinus1() >= 0)
					{
						do
						{
							parent->_86B4B0(0x30);
							if (listElemAt(elemIndex) != 0)
							{
								parent->_86B4B0(0x30);
								int elemWord = (int)listElemAt(elemIndex);
								probe->TriggerScript(0x3A, 0x3A, (const uint8_t*)&elemWord);
								if (thread->HasCallStackRef())
									return;
							}
							++elemIndex;
							parent->_86B4B0(0x30);
						} while (elemIndex <= listCountMinus1());
					}

					Node* node58 = ParamNode(parent, 0x58);
					uint32_t poll = 0;
					PollWord_869E80(node58, 4, poll);
					if (poll != 0)
					{
						PollWord_869E80(node58, 4, poll);
						int pollInt = (int)poll;
						if (Node* physNode = ParamNode(node, 0x1F0))
							physNode->_86A250(0x3A, &pollInt);
						if (thread->HasCallStackRef())
							return;
					}
				}

				probe->TriggerScript(0x44, 0xAE, nullptr);
				if (thread->HasCallStackRef())
					return;
				Vector4f upVec(0.0f, 0.0f, 0.0f, 0.0f);
				if (tBuiltin)
					tBuiltin->GetUpVector(upVec);
				Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
				probe->GetWorldPos(worldPos);
				if (thread->HasCallStackRef())
					return;
				const float endX = upVec.x * 1.5f + worldPos.x;
				const float endY = upVec.y * 1.5f + worldPos.y;
				const float endZ = upVec.z * 1.5f + worldPos.z;
				uint32_t trigBuf[8] = {0, 0xffffffffu,
					*(uint32_t*)&worldPos.x, *(uint32_t*)&worldPos.y, *(uint32_t*)&worldPos.z,
					*(uint32_t*)&endX, *(uint32_t*)&endY, *(uint32_t*)&endZ};
				probe->TriggerScript(0x47, 0xB1, (const uint8_t*)trigBuf);
				if (trigBuf[0] == 0)
				{
					outY = 0.0f;
					const float len2 = inX * inX + inZ * inZ;
					if (!(len2 < 0.05f))
					{
						if (len2 != 0.0f)
						{
							const float inv = 1.0f / sqrtf(len2);
							outX = inX * inv;
							outZ = inZ * inv;
						}
					}
					else
					{
						paramW(0x10C) = 0;
						const uint32_t w108 = paramW(0x108);
						const uint32_t w10C = paramW(0x10C);
						const uint32_t w110 = paramW(0x110);
						node->_86B4B0(0x23);
						paramW(0x108) = w108;
						paramW(0x10C) = w10C;
						paramW(0x110) = w110;
					}
				}
			}
		}
		bufF[0] = outX;
		bufF[1] = outY;
		bufF[2] = outZ;
	}

	//  Purpose: contact-list scan / velocity adjust helper
	//  (@0x582DF0, cdecl (thread, int* out); non-contiguous
	//  body 0x582DF0/0x582E90-0x58425C): scans the float-vec
	//  list at params+0x1F4 (raw +8 total words / list380
	//  (@A3BD94) +0x24 stride = entry count; entry base via
	//  raw +4 -> +4, stride-strided vec3s), journaling
	//  _86B4B0(0x3C) at scan starts/ends and 0x7D per entry
	//  (params+0x358++). Zero params+0x108 velocity goes
	//  straight to adjust; otherwise params+0x294 == 0
	//  compares xz-normalized velocity/entry (dot <= 0.2 or
	//  entry.y >= 0.5 adjusts), else full-normalized dot
	//  <= 0 adjusts; a hit sets out = 1 (journal 0x7C,
	//  params+0x354++) and advances. Adjust runs
	//  Helper_5750E0 (params+0x294 or entry.y >= 0.51) or
	//  Helper_5758F0 on {out3, velocity, entry[,0]} buffers
	//  (journal 0x23 into params+0x108; thread+0x3C gate
	//  returns without writing out); nonzero adjusted
	//  velocity sets out = 1 and re-scans for an opposing
	//  entry (dot < -0.001 clears out to 0 and advances,
	//  clean scan returns at once), zero velocity returns
	//  with the current out. Entry count < 1 writes out = 0.
	static void Helper_582DF0(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int result = 0;
		auto listStride = [&]() -> int
		{
			DataType* list380 = (DataType*)GlobalScriptsArray[380];
			return list380 ? *(const int*)((const char*)list380 + 0x24) : 0;
		};
		auto listCount = [&]() -> int
		{
			Node* listObj = ParamNode(node, 0x1F4);
			if (!listObj)
				return 0;
			const int strideNow = listStride();
			if (strideNow == 0)
				return 0;
			const int total = *(const int*)((const char*)listObj + 8);
			return total / strideNow;
		};
		auto loadEntry = [&](int index, float entry[3])
		{
			entry[0] = 0.0f;
			entry[1] = 0.0f;
			entry[2] = 0.0f;
			Node* listObj = ParamNode(node, 0x1F4);
			if (!listObj)
				return;
			const char* inner = *(const char* const*)((const char*)listObj + 4);
			if (!inner)
				return;
			const float* base = *(const float* const*)(inner + 4);
			if (!base)
				return;
			const int strideNow = listStride();
			const float* e = base + strideNow * index;
			entry[0] = e[0];
			entry[1] = e[1];
			entry[2] = e[2];
		};
		auto normalizeXZ = [](const float inVec[3], float outVec[3])
		{
			const float sum = inVec[0] * inVec[0] + inVec[2] * inVec[2];
			outVec[0] = inVec[0];
			outVec[1] = 0.0f;
			outVec[2] = inVec[2];
			if (sum != 0.0f)
			{
				const float inv = 1.0f / sqrtf(sum);
				outVec[0] *= inv;
				outVec[2] *= inv;
			}
		};
		auto normalizeFull = [](const float inVec[3], float outVec[3])
		{
			const float sum = inVec[0] * inVec[0] + inVec[1] * inVec[1] + inVec[2] * inVec[2];
			outVec[0] = inVec[0];
			outVec[1] = inVec[1];
			outVec[2] = inVec[2];
			if (sum != 0.0f)
			{
				const float inv = 1.0f / sqrtf(sum);
				outVec[0] *= inv;
				outVec[1] *= inv;
				outVec[2] *= inv;
			}
		};
		node->_86B4B0(0x3C);
		if (listCount() < 1)
		{
			if (out)
				*out = 0;
			return;
		}
		int index = 0;
		while (true)
		{
			if (listCount() <= index)
				break;
			float entry[3];
			loadEntry(index, entry);
			node->_86B4B0(0x7D);
			parameters[0x358 / sizeof(uint32_t)] += 1;
			float vec108[3];
			for (int i = 0; i < 3; ++i)
			{
				const int off = 0x108 + i * 4;
				vec108[i] = *(const float*)&parameters[off / sizeof(uint32_t)];
			}
			const float vecSq = vec108[0] * vec108[0] + vec108[1] * vec108[1] + vec108[2] * vec108[2];
			bool adjust = false;
			if (vecSq > 0.0f)
			{
				if (parameters[0x294 / sizeof(uint32_t)] == 0)
				{
					float normVel[3];
					float normEntry[3];
					normalizeXZ(vec108, normVel);
					normalizeXZ(entry, normEntry);
					const float dotXZ = normVel[0] * normEntry[0] + normVel[1] * normEntry[1] + normVel[2] * normEntry[2];
					if (dotXZ <= 0.2f)
						adjust = true;
					else if (entry[1] >= 0.5f)
						adjust = true;
				}
				else
				{
					float normVel[3];
					normalizeFull(vec108, normVel);
					const float dotFull = entry[0] * normVel[0] + entry[1] * normVel[1] + entry[2] * normVel[2];
					if (dotFull <= 0.0f)
						adjust = true;
				}
			}
			else
			{
				adjust = true;
			}
			if (!adjust)
			{
				result = 1;
				node->_86B4B0(0x7C);
				parameters[0x354 / sizeof(uint32_t)] += 1;
				node->_86B4B0(0x3C);
				++index;
				continue;
			}
			ScriptThread::CurrentScriptNode = node;
			if (parameters[0x294 / sizeof(uint32_t)] != 0 || entry[1] >= 0.51f)
			{
				int buf5750[9];
				buf5750[0] = 0;
				buf5750[1] = 0;
				buf5750[2] = 0;
				for (int i = 0; i < 3; ++i)
				{
					buf5750[3 + i] = *(const int*)&vec108[i];
					buf5750[6 + i] = *(const int*)&entry[i];
				}
				Helper_5750E0(thread, buf5750);
				node->_86B4B0(0x23);
				for (int i = 0; i < 3; ++i)
				{
					const int off = 0x108 + i * 4;
					parameters[off / sizeof(uint32_t)] = (uint32_t)buf5750[i];
				}
			}
			else
			{
				int buf5758[10];
				buf5758[0] = 0;
				buf5758[1] = 0;
				buf5758[2] = 0;
				for (int i = 0; i < 3; ++i)
				{
					buf5758[3 + i] = *(const int*)&vec108[i];
					buf5758[6 + i] = *(const int*)&entry[i];
				}
				buf5758[9] = 0;
				Helper_5758F0(thread, buf5758);
				node->_86B4B0(0x23);
				for (int i = 0; i < 3; ++i)
				{
					const int off = 0x108 + i * 4;
					parameters[off / sizeof(uint32_t)] = (uint32_t)buf5758[i];
				}
			}
			if (thread->HasCallStackRef())
				return;
			for (int i = 0; i < 3; ++i)
			{
				const int off = 0x108 + i * 4;
				vec108[i] = *(const float*)&parameters[off / sizeof(uint32_t)];
			}
			const float adjSq = vec108[0] * vec108[0] + vec108[1] * vec108[1] + vec108[2] * vec108[2];
			if (adjSq == 0.0f)
			{
				if (out)
					*out = result;
				return;
			}
			result = 1;
			node->_86B4B0(0x3C);
			bool opposed = false;
			int scanIndex = 0;
			while (true)
			{
				if (listCount() <= scanIndex)
					break;
				float entry2[3];
				loadEntry(scanIndex, entry2);
				if (entry2[0] != entry[0] || entry2[1] != entry[1] || entry2[2] != entry[2])
				{
					float normVel[3];
					normalizeFull(vec108, normVel);
					const float dot2 = normVel[0] * entry2[0] + normVel[1] * entry2[1] + normVel[2] * entry2[2];
					if (dot2 < -0.001f)
					{
						opposed = true;
						break;
					}
				}
				node->_86B4B0(0x3C);
				++scanIndex;
				if (listCount() <= scanIndex)
					break;
			}
			if (!opposed)
			{
				if (out)
					*out = result;
				return;
			}
			result = 0;
			node->_86B4B0(0x3C);
			++index;
		}
		if (out)
			*out = result;
	}

	//  Purpose: physic contact-slack step (@0x584260, cdecl
	//  (thread, args); float view: args[0..2] input dir,
	//  args[3] contact index word): picks a candidate dir
	//  (params+0x330 vec, or the input when it opposes it;
	//  negated with the input when that dirY < 0 and
	//  params+0x294 == 1), runs Helper_582530 on
	//  {candidate, input, index} and gates on thread+0x3C.
	//  When the result dirY <= -0.51 (incl. NaN), forces
	//  params+0x10C = -1.0f (journal 0x23, params+0x108 vec
	//  rewritten). Else takes a contact point: parent's
	//  GetPeerContactPoint (@88CE30, index at buf[3]) when
	//  params+0x200 == 0 (gate after), else element
	//  args[3] of the params+0x6C list380 (GlobalScriptsArray
	//  [380] scale at +0x24, journal 0x0C). Stores
	//  normalized(result dir) * slack into
	//  params+0x12C vec3 (journal 0x26) when slack =
	//  params+0x210 + (params+0x294 == 3 ? 0.1 : 0.02) -
	//  |params+0xA4 vec - contact| is positive.
	static void Helper_584260(ScriptThread* thread, int* args)
	{
		if (!args)
			return;
		float* argsF = reinterpret_cast<float*>(args);
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		auto paramW = [&](int byteOffset) -> uint32_t& { return parameters[byteOffset / sizeof(uint32_t)]; };
		auto paramF = [&](int byteOffset) -> float& { return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]); };

		float inX = argsF[0], inY = argsF[1], inZ = argsF[2];
		const int contactIndex = args[3];
		float candX = paramF(0x330), candY = paramF(0x334), candZ = paramF(0x338);
		if (inX * candX + inY * candY + inZ * candZ < 0.0f)
		{
			candX = inX;
			candY = inY;
			candZ = inZ;
			if (inY < 0.0f && paramW(0x294) == 1)
			{
				inX = -inX;
				inY = -inY;
				inZ = -inZ;
				candX = inX;
				candY = inY;
				candZ = inZ;
			}
		}
		int buf[7] = {*(int*)&candX, *(int*)&candY, *(int*)&candZ,
			*(int*)&inX, *(int*)&inY, *(int*)&inZ, contactIndex};
		Helper_582530(thread, buf);
		if (thread->HasCallStackRef())
			return;
		float* bufF = reinterpret_cast<float*>(buf);
		const float dirX = bufF[0], dirY = bufF[1], dirZ = bufF[2];

		if (!(dirY > -0.51f))
		{
			paramF(0x10C) = -1.0f;
			const uint32_t w108 = paramW(0x108);
			const uint32_t w10C = paramW(0x10C);
			const uint32_t w110 = paramW(0x110);
			node->_86B4B0(0x23);
			paramW(0x108) = w108;
			paramW(0x10C) = w10C;
			paramW(0x110) = w110;
			return;
		}

		float contactX = 0.0f, contactY = 0.0f, contactZ = 0.0f;
		if (paramW(0x200) == 0)
		{
			int peerBuf[4] = {*(int*)&dirX, *(int*)&dirY, *(int*)&dirZ, contactIndex};
			if (Node* parent = node->m_Parent)
				parent->GetPeerContactPoint(peerBuf);
			contactX = *(float*)&peerBuf[0];
			contactY = *(float*)&peerBuf[1];
			contactZ = *(float*)&peerBuf[2];
			if (thread->HasCallStackRef())
				return;
		}
		else
		{
			node->_86B4B0(0x0C);
			const uint32_t listWord = paramW(0x6C);
			DataType* list380 = (DataType*)GlobalScriptsArray[380];
			if (list380 && listWord)
			{
				const int scale = *(const int32_t*)((const char*)list380 + 0x24);
				const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
				const uint32_t base = mid ? *(const uint32_t*)(uintptr_t)(mid + 4) : 0;
				if (base)
				{
					const float* elem = (const float*)(uintptr_t)(base + (uint32_t)(scale * contactIndex) * 4);
					contactX = elem[0];
					contactY = elem[1];
					contactZ = elem[2];
				}
			}
		}

		const float dx = paramF(0xA4) - contactX;
		const float dy = paramF(0xA8) - contactY;
		const float dz = paramF(0xAC) - contactZ;
		const float dist = sqrtf(dx * dx + dy * dy + dz * dz);
		const float slack = paramF(0x210) + (paramW(0x294) == 3 ? 0.1f : 0.02f) - dist;
		if (!(slack > 0.0f))
			return;
		float normX = dirX, normY = dirY, normZ = dirZ;
		const float len2 = dirX * dirX + dirY * dirY + dirZ * dirZ;
		if (len2 != 0.0f)
		{
			const float inv = 1.0f / sqrtf(len2);
			normX *= inv;
			normY *= inv;
			normZ *= inv;
		}
		node->_86B4B0(0x26);
		paramF(0x12C) = normX * slack;
		paramF(0x130) = normY * slack;
		paramF(0x134) = normZ * slack;
	}

	//  Purpose: physic ground-probe / safe-pos correction
	//  @0x584AF0 (cdecl (thread, 0); called by Helper_586CE0
	//  on its non-SetContactFilter path): clears
	//  params+0x368/+0x36C/+0x354/+0x358 (journals
	//  0x81/0x82/0x7C/0x7D); early-outs through the parent's
	//  SetContactFilter(Common+0xB8) when params+0x7C is set.
	//  Otherwise builds targetPos = params+0x12C vec3 +
	//  (params+0x108 vec3 * params+0x84) + params+0xA4 vec3,
	//  SetPosFast's it onto the parent, triggers 0x41 on
	//  parent/this/MovementCollision, stores it at
	//  params+0x2A4, rotates the tBuiltin in-vector by the
	//  MovementCollision world orient (scaled by its +0x58
	//  extrusion) and adds the world pos to get point P.
	//  Clears the params+0x6C/+0x70 (list[380]) and
	//  +0x74/+0x78 (list[65]) lists (journals 0xC-0xF),
	//  sends 0x3C then 0x3A (params+0x318 / parent word /
	//  each parent-params+0xD8 list element, journal 0x30
	//  on the parent) to the params+0x1F0 probe node, polls
	//  property 4 twice on the parent's params+0x58 node
	//  (second poll sent as 0x3A when set), clears
	//  params+0x380 via 0x44 (journal 0x87), seeds probe
	//  +0xF0 = 0.5, SetContactFilter(Common+0xBC) on the
	//  parent, then sends 0x46 {resultOut, 1, worldPos, P}
	//  to the probe. Result 0: journal 0x74, stores the
	//  MovementCollision world pos at params+0x31C,
	//  SetContactFilter
	//  (Common+0xB8). Non-zero: SetContactFilter(filter)/
	//  ResolveObjectUsingProbe/SetContactFilter/Contacts
	//  probe sequence on the parent (zero contact normal
	//  only): steps 0.4 along the normalized
	//  params+0x31C-worldPos2 delta and SetSafePos's the
	//  parent, re-probes; a zero step then adds the up
	//  vector *0.1 (full/-up by params+0x10C sign at mode
	//  1) for a second SetSafePos, and a zero second step
	//  sets params+0x368/+0x36C and advances params+0x2C
	//  toward 0.4 at mode 0. Tail (all paths): Contacts
	//  again; when in contact, the parent is Common's
	//  params+0x84 node and the delta is non-zero, adds
	//  the delta (zero past length^2 9) to targetPos;
	//  probe +0xF0 = 0.49, FastSetPos onto the parent,
	//  0x41 trigger trio, journal 0x61, stores the final
	//  vec at params+0x2A4. Every step gated on
	//  thread+0x3C. The 0x46 / contact-normal buffers are
	//  the shared native stack buffer (asm-verified
	//  layout {out, 1, worldPos, P} / {parent, 1, worldX,
	//  worldY, 0}); SetSafePos orient is that buffer's
	//  MovementCollision world-orient words.
	static void Helper_584AF0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* parent = node->m_Parent;
		Node* moveNode = ParamNode(node, 0x20C);
		Node* physNode = ParamNode(node, 0x1F0);
		uint32_t* commonParams = (CommonScriptNode && CommonScriptNode->m_Parameters)
			? CommonScriptNode->m_Parameters : nullptr;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto commonWord = [&](int byteOffset) -> uint32_t
		{
			return commonParams ? commonParams[byteOffset / sizeof(uint32_t)] : 0;
		};

		node->_86B4B0(0x81);
		parameters[0x368 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x82);
		parameters[0x36C / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x7C);
		parameters[0x354 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x7D);
		parameters[0x358 / sizeof(uint32_t)] = 0;
		if (parameters[0x7C / sizeof(uint32_t)] != 0)
		{
			int filterBuf[2] = {(int)commonWord(0xB8), 0};
			if (parent)
				parent->SetContactFilter(filterBuf);
			return;
		}

		node->_86B4B0(0x3F);
		parameters[0x200 / sizeof(uint32_t)] = 0;
		const float scale84 = paramF(0x84);
		const float midVec[3] = {
			paramF(0x108) * scale84 + paramF(0xA4),
			paramF(0x10C) * scale84 + paramF(0xA8),
			paramF(0x110) * scale84 + paramF(0xAC)};
		const float targetPos[3] = {
			paramF(0x12C) + midVec[0],
			paramF(0x130) + midVec[1],
			paramF(0x134) + midVec[2]};

		Vector4f scratchPos;
		if (moveNode)
			moveNode->GetWorldPos(scratchPos);
		if (thread->HasCallStackRef())
			return;
		int scratchOrient[4] = {0, 0, 0, 0};
		if (moveNode)
			moveNode->GetWorldOrient(scratchOrient);
		if (thread->HasCallStackRef())
			return;

		Vector4f parentPos;
		if (parent)
			parent->GetPos(parentPos);
		Orientation parentOrient;
		if (parent)
			parent->GetOrient(parentOrient);
		(void)parentOrient;
		if (parent)
			parent->SetPosFast_Impl(Vector4f(targetPos[0], targetPos[1], targetPos[2], 0.0f));
		if (thread->HasCallStackRef())
			return;
		if (parent)
			parent->_86A250(0x41, nullptr);
		if (thread->HasCallStackRef())
			return;
		node->TriggerScript(0x41, 0x41, (const uint8_t*)nullptr);
		if (thread->HasCallStackRef())
			return;
		if (moveNode)
			moveNode->_86A250(0x41, nullptr);
		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(0x61);
		parameters[0x2A4 / sizeof(uint32_t)] = *(uint32_t*)&targetPos[0];
		parameters[0x2A8 / sizeof(uint32_t)] = *(uint32_t*)&targetPos[1];
		parameters[0x2AC / sizeof(uint32_t)] = *(uint32_t*)&targetPos[2];

		Vector4f worldPos;
		if (moveNode)
			moveNode->GetWorldPos(worldPos);
		const float worldX = worldPos.x, worldY = worldPos.y, worldZ = worldPos.z;
		if (thread->HasCallStackRef())
			return;
		int worldOrientBuf[4] = {0, 0, 0, 0};
		if (moveNode)
			moveNode->GetWorldOrient(worldOrientBuf);
		float worldOrient[4];
		for (int i = 0; i < 4; ++i)
			worldOrient[i] = *(float*)&worldOrientBuf[i];

		const float extrusion = moveNode
			? *(const float*)((const char*)moveNode + 0x58) : 0.0f;
		Vector4f inVec(0.0f, 0.0f, 1.0f, 0.0f);
		if (tBuiltin)
			tBuiltin->GetInVector(inVec);
		const float f13 = inVec.x * extrusion;
		const float f14 = inVec.y * extrusion;
		float f13c = inVec.z * extrusion;
		const float invLen = 1.0f / sqrtf(worldOrient[1] * worldOrient[1] +
			worldOrient[2] * worldOrient[2] + worldOrient[3] * worldOrient[3] +
			worldOrient[0] * worldOrient[0]);
		const float f8 = 0.0f - worldOrient[0] * invLen;
		const float f9 = 0.0f - worldOrient[1] * invLen;
		const float f12 = invLen * worldOrient[3];
		const float f10 = 0.0f - worldOrient[2] * invLen;
		const float rotVec[3] = {
			f13 * f12 + f8 * 0.0f + (f13c * f9 - f10 * f14),
			f14 * f12 + (f13 * f10 - f8 * f13c) + f9 * 0.0f,
			f13c * f12 + (f8 * f14 - f13 * f9) + f10 * 0.0f};
		const float rotW = f12 * 0.0f - (f13c * f10 + f14 * f9 + f13 * f8);
		f13c = rotVec[2] * worldOrient[2] + rotVec[1] * worldOrient[1] +
			rotVec[0] * worldOrient[0];
		const float quatResW = rotW * worldOrient[3] - f13c;
		const float quatRes[3] = {
			worldOrient[0] * quatResW + rotVec[0] * worldOrient[3] +
				(rotVec[1] * worldOrient[2] - rotVec[2] * worldOrient[1]),
			rotW * worldOrient[1] +
				(worldOrient[0] * rotVec[2] - rotVec[0] * worldOrient[2]) +
				rotVec[1] * worldOrient[3],
			rotW * worldOrient[2] +
				(rotVec[0] * worldOrient[1] - worldOrient[0] * rotVec[1]) +
				rotVec[2] * worldOrient[3]};
		const float pointP[3] = {
			quatRes[0] + worldX, quatRes[1] + worldY, quatRes[2] + worldZ};
		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(0xC);
		{
			DataType* const list380 = (DataType*)GlobalScriptsArray[380];
			uint32_t word = parameters[0x6C / sizeof(uint32_t)];
			int* pp[1] = {(int*)&word};
			if (list380)
				list380->PerformOperation(3, pp);
		}
		node->_86B4B0(0xD);
		{
			DataType* const list380 = (DataType*)GlobalScriptsArray[380];
			uint32_t word = parameters[0x70 / sizeof(uint32_t)];
			int* pp[1] = {(int*)&word};
			if (list380)
				list380->PerformOperation(3, pp);
		}
		node->_86B4B0(0xE);
		{
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			uint32_t word = parameters[0x74 / sizeof(uint32_t)];
			int* pp[1] = {(int*)&word};
			if (list65)
				list65->PerformOperation(3, pp);
		}
		node->_86B4B0(0xF);
		{
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			uint32_t word = parameters[0x78 / sizeof(uint32_t)];
			int* pp[1] = {(int*)&word};
			if (list65)
				list65->PerformOperation(3, pp);
		}
		if (physNode)
			physNode->_86A250(0x3C, nullptr);
		if (thread->HasCallStackRef())
			return;

		if (parameters[0x318 / sizeof(uint32_t)] != 0)
		{
			int argWord = (int)parameters[0x318 / sizeof(uint32_t)];
			if (physNode)
				physNode->_86A250(0x3A, &argWord);
			if (thread->HasCallStackRef())
				return;
		}
		{
			int parentWord = (int)(uintptr_t)parent;
			if (physNode)
				physNode->_86A250(0x3A, &parentWord);
			if (thread->HasCallStackRef())
				return;

			if (parent)
				parent->_86B4B0(0x30);
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			const int elemSize = list65
				? *(const int*)((const char*)list65 + 0x24) : 0;
			const uint32_t storageWord = (parent && parent->m_Parameters)
				? parent->m_Parameters[0xD8 / sizeof(uint32_t)] : 0;
			if (storageWord && elemSize != 0)
			{
				const char* storage = (const char*)(uintptr_t)storageWord;
				const int count = *(const int*)(storage + 8) / elemSize - 1;
				if (count >= 0)
				{
					for (int idx = 0; idx <= count; ++idx)
					{
						if (parent)
							parent->_86B4B0(0x30);
						const char* inner = *(const char* const*)(storage + 4);
						const uint32_t* data = inner
							? *(const uint32_t* const*)(inner + 4) : nullptr;
						const uint32_t elemWord = data ? data[idx * elemSize] : 0;
						if (elemWord != 0)
						{
							if (parent)
								parent->_86B4B0(0x30);
							int elemArg = (int)elemWord;
							if (physNode)
								physNode->_86A250(0x3A, &elemArg);
							if (thread->HasCallStackRef())
								return;
						}
						if (parent)
							parent->_86B4B0(0x30);
					}
				}
			}

			Node* node58 = ParamNode(parent, 0x58);
			uint32_t pollWord = 0;
			PollWord_869E80(node58, 4, pollWord);
			if (pollWord != 0)
			{
				uint32_t pollWord2 = 0;
				PollWord_869E80(node58, 4, pollWord2);
				int pollArg = (int)pollWord2;
				if (physNode)
					physNode->_86A250(0x3A, &pollArg);
				if (thread->HasCallStackRef())
					return;
			}

			if (parameters[0x380 / sizeof(uint32_t)] != 0)
			{
				if (physNode)
					physNode->_86A250(0x44, nullptr);
				if (thread->HasCallStackRef())
					return;
				node->_86B4B0(0x87);
				parameters[0x380 / sizeof(uint32_t)] = 0;
			}
		}

		if (physNode)
			*(float*)((char*)physNode + 0xF0) = 0.5f;
		if (thread->HasCallStackRef())
			return;
		{
			int filterBuf[2] = {(int)commonWord(0xBC), 0};
			if (parent)
				parent->SetContactFilter(filterBuf);
		}
		if (thread->HasCallStackRef())
			return;

		float buf46[8] = {quatRes[0], 1.0f, worldX, worldY, worldZ,
			pointP[0], pointP[1], pointP[2]};
		if (physNode)
			physNode->_86A250(0x46, buf46);
		if (thread->HasCallStackRef())
			return;

		uint32_t filter = commonWord(0xBC);
		Node* node29C = ParamNode(node, 0x29C);
		const uint32_t word6C = (node29C && node29C->m_Parameters)
			? node29C->m_Parameters[0x6C / sizeof(uint32_t)] : 0;
		if ((uint32_t)(uintptr_t)parent != commonWord(0x84) &&
		    word6C != 0x28 && word6C != 0x22)
			filter = commonWord(0xD0) + commonWord(0xBC);

		float tailDiff[3] = {worldX, worldY, worldZ};
		const int result46 = *(const int*)&buf46[0];
		if (result46 == 0)
		{
			node->_86B4B0(0x74);
			parameters[0x31C / sizeof(uint32_t)] = *(uint32_t*)&worldX;
			parameters[0x320 / sizeof(uint32_t)] = *(uint32_t*)&worldY;
			parameters[0x324 / sizeof(uint32_t)] = *(uint32_t*)&worldZ;
			int filterBuf[2] = {(int)commonWord(0xB8), 0};
			if (parent)
				parent->SetContactFilter(filterBuf);
			if (thread->HasCallStackRef())
				return;
		}
		else
		{
			{
				int filterBuf[2] = {(int)filter, 0};
				if (parent)
					parent->SetContactFilter(filterBuf);
			}
			if (thread->HasCallStackRef())
				return;
			{
				int probeBuf[2] = {(int)filter, (int)(uintptr_t)physNode};
				if (parent)
					parent->ResolveObjectUsingProbe(probeBuf);
			}
			if (thread->HasCallStackRef())
				return;
			{
				int filterBuf[2] = {(int)filter, 0};
				if (parent)
					parent->SetContactFilter(filterBuf);
			}
			if (thread->HasCallStackRef())
				return;
			int contactBuf[2] = {(int)filter, (int)(uintptr_t)physNode};
			if (parent)
				parent->Contacts(contactBuf);
			if (contactBuf[0] > 0)
			{
				node->_86B4B0(9);
				parameters[0x58 / sizeof(uint32_t)] = 1;
				int normalBuf[5] = {(int)(uintptr_t)parent, 1,
					*(int*)&worldX, *(int*)&worldY, 0};
				if (parent)
					parent->GetContactNormal(normalBuf);
				const float* normal = reinterpret_cast<const float*>(normalBuf);
				Vector4f zeroVec;
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				if (normal[0] == zeroVec.x && normal[1] == zeroVec.y &&
				    normal[2] == zeroVec.z)
				{
					Vector4f worldPos2;
					if (moveNode)
						moveNode->GetWorldPos(worldPos2);
					if (thread->HasCallStackRef())
						return;
					const float stored31C[3] = {paramF(0x31C), paramF(0x320), paramF(0x324)};
					float diff[3] = {stored31C[0] - worldPos2.x,
						stored31C[1] - worldPos2.y, stored31C[2] - worldPos2.z};
					for (int i = 0; i < 3; ++i)
						tailDiff[i] = diff[i];
					float unit[3];
					if (diff[0] * diff[0] + diff[1] * diff[1] + diff[2] * diff[2] == 0.0f)
					{
						for (int i = 0; i < 3; ++i)
							unit[i] = diff[i];
					}
					else
					{
						const float inv = 1.0f / sqrtf(diff[0] * diff[0] +
							diff[1] * diff[1] + diff[2] * diff[2]);
						for (int i = 0; i < 3; ++i)
							unit[i] = diff[i] * inv;
					}
					const float step1[3] = {stored31C[0] + unit[0] * 0.4f,
						stored31C[1] + unit[1] * 0.4f, stored31C[2] + unit[2] * 0.4f};
					if (parent)
						parent->SetSafePos(
							Vector4f(step1[0], step1[1], step1[2], 0.0f),
							*reinterpret_cast<Orientation*>(worldOrient));
					if (thread->HasCallStackRef())
						return;
					{
						int probeBuf[2] = {(int)commonWord(0xBC), (int)(uintptr_t)physNode};
						if (parent)
							parent->ResolveObjectUsingProbe(probeBuf);
					}
					if (thread->HasCallStackRef())
						return;
					int contactBuf2[2] = {(int)commonWord(0xBC), (int)(uintptr_t)physNode};
					if (parent)
						parent->Contacts(contactBuf2);
					if (contactBuf2[0] > 0)
					{
						int normalBuf2[5] = {(int)(uintptr_t)parent, 0, 0, 0, 0};
						if (parent)
							parent->GetContactNormal(normalBuf2);
						const float* normal2 = reinterpret_cast<const float*>(normalBuf2);
						if (step1[0] == zeroVec.x && step1[1] == zeroVec.y &&
						    step1[2] == zeroVec.z)
						{
							(void)normal2;
							Vector4f upVec;
							if (tBuiltin)
								tBuiltin->GetUpVector(upVec);
							float addVec[3] = {upVec.x * 0.1f, upVec.y * 0.1f, upVec.z * 0.1f};
							if (parameters[0x294 / sizeof(uint32_t)] == 1)
							{
								if (paramF(0x10C) < -2.0f)
								{
									addVec[0] = upVec.x;
									addVec[1] = upVec.y;
									addVec[2] = upVec.z;
								}
								else if (paramF(0x10C) > 0.0f)
								{
									addVec[0] = -upVec.x;
									addVec[1] = -upVec.y;
									addVec[2] = -upVec.z;
								}
							}
							const float step2[3] = {step1[0] + addVec[0],
								step1[1] + addVec[1], step1[2] + addVec[2]};
							node->_86B4B0(0x81);
							parameters[0x368 / sizeof(uint32_t)] = 1;
							if (parent)
								parent->SetSafePos(
									Vector4f(step2[0], step2[1], step2[2], 0.0f),
									*reinterpret_cast<Orientation*>(worldOrient));
							if (thread->HasCallStackRef())
								return;
							{
								int probeBuf[2] = {(int)commonWord(0xBC), (int)(uintptr_t)physNode};
								if (parent)
									parent->ResolveObjectUsingProbe(probeBuf);
							}
							if (thread->HasCallStackRef())
								return;
							int contactBuf3[2] = {(int)commonWord(0xBC), (int)(uintptr_t)physNode};
							if (parent)
								parent->Contacts(contactBuf3);
							if (contactBuf3[0] > 0)
							{
								int normalBuf3[5] = {(int)(uintptr_t)parent, 0, 0, 0, 0};
								if (parent)
									parent->GetContactNormal(normalBuf3);
								const float* normal3 = reinterpret_cast<const float*>(normalBuf3);
								if (step2[0] == zeroVec.x && step2[1] == zeroVec.y &&
								    step2[2] == zeroVec.z)
								{
									(void)normal3;
									node->_86B4B0(0x82);
									parameters[0x36C / sizeof(uint32_t)] = 1;
									if (parameters[0x294 / sizeof(uint32_t)] == 0)
									{
										node->_86B4B0(0x57);
										parameters[0x27C / sizeof(uint32_t)] = 0xF;
										node->_86B4B0(2);
										const float advanced = paramF(0x2C) + 0.1f;
										paramF(0x2C) = advanced;
										if (advanced > 0.4f)
										{
											node->_86B4B0(2);
											paramF(0x2C) = 0.4f;
										}
									}
								}
							}
						}
					}
				}
			}
		}

		int tailBuf[2] = {(int)filter, (int)(uintptr_t)physNode};
		if (parent)
			parent->Contacts(tailBuf);
		float finalVec[3] = {targetPos[0], targetPos[1], targetPos[2]};
		{
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			if (tailBuf[0] > 0 &&
			    (uint32_t)(uintptr_t)parent == commonWord(0x84) &&
			    !(tailDiff[0] == zeroVec.x && tailDiff[1] == zeroVec.y &&
			      tailDiff[2] == zeroVec.z))
			{
				float addVec[3] = {0.0f, 0.0f, 0.0f};
				if (tailDiff[0] * tailDiff[0] + tailDiff[1] * tailDiff[1] + 0.0f <= 9.0f)
				{
					for (int i = 0; i < 3; ++i)
						addVec[i] = tailDiff[i];
				}
				for (int i = 0; i < 3; ++i)
					finalVec[i] = targetPos[i] + addVec[i];
			}
		}
		if (physNode)
			*(float*)((char*)physNode + 0xF0) = 0.49f;
		if (!thread->HasCallStackRef())
		{
			float fastBuf[4] = {finalVec[0], finalVec[1], finalVec[2], 0.0f};
			if (parent)
				parent->FastSetPos(reinterpret_cast<int*>(fastBuf));
			if (thread->HasCallStackRef())
				return;
			if (parent)
				parent->_86A250(0x41, nullptr);
			if (thread->HasCallStackRef())
				return;
			node->TriggerScript(0x41, 0x41, (const uint8_t*)nullptr);
			if (thread->HasCallStackRef())
				return;
			if (moveNode)
				moveNode->_86A250(0x41, nullptr);
			if (thread->HasCallStackRef())
				return;
			node->_86B4B0(0x61);
			parameters[0x2A4 / sizeof(uint32_t)] = *(uint32_t*)&finalVec[0];
			parameters[0x2A8 / sizeof(uint32_t)] = *(uint32_t*)&finalVec[1];
			parameters[0x2AC / sizeof(uint32_t)] = *(uint32_t*)&finalVec[2];
		}
	}

	//  Purpose: foot-plant / orientation step @0x586CE0
	//  (cdecl (thread, 0); called by Helper_58ABA0): when
	//  params+0x30 is set, returns. Snapshots via
	//  Helper_576510, then reads world pos of Neck
	//  (params+0x260), Bip (+0x25C), L Toe0 (+0x268) and
	//  R Toe0 (+0x26C): floorY = min(toeY)+0.2, +0.1 at
	//  mode 0 else +0.6; raises Neck to at least 0.8 above
	//  Bip (and -0.3 at mode 2 / when the params+0x29C
	//  node's +0x6C == 1); normalizes dir = Bip-Neck and
	//  SetWorldPos's the MovementCollision node to Neck.
	//  Rotates the selected vec (Bip, or dir when Bip is
	//  above floorY, with dir.y<0 swapping back and
	//  setting the floor adjust) by the parent orient
	//  (native expands q*v*q_conj; modelled as the
	//  standard quat rotation), then under
	//  CommonScriptNode runs Helper_6294B0 (float-buffer
	//  quat-from-two-vectors, ported alongside).
	//  on MovementCollision, re-reads/normalizes its
	//  orient and SetOrient's it. Sets the +0x58
	//  extrusion to |Neck-Bip|+adjust (Instantiate each
	//  store), then -0.4 at mode 0 clamped to >= 0.02,
	//  or clamped down to params+0x1FC (then params+0x1FC
	//  = extrusion, journal 0x3E) in other modes. Mode 0
	//  with params+0x29C-node +0xF4 set, or mode 2:
	//  parent SetContactFilter(Common+0xB8); else
	//  Helper_584AF0. Tail: parent Contacts; in contact
	//  Helper_576620 and return, else Helper_576510.
	//  Every step gated on thread+0x3C.
	static void Helper_586CE0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* parent = node->m_Parent;
		Node* moveNode = ParamNode(node, 0x20C);

		if (parameters[0x30 / sizeof(uint32_t)] != 0)
			return;
		Helper_576510(thread, 0);
		if (thread->HasCallStackRef())
			return;

		Vector4f neckPos;
		Node* neckNode = ParamNode(node, 0x260);
		if (neckNode)
			neckNode->GetWorldPos(neckPos);
		if (thread->HasCallStackRef())
			return;
		Vector4f bipPos;
		Node* bipNode = ParamNode(node, 0x25C);
		if (bipNode)
			bipNode->GetWorldPos(bipPos);
		if (thread->HasCallStackRef())
			return;
		Vector4f lToePos;
		Node* lToeNode = ParamNode(node, 0x268);
		if (lToeNode)
			lToeNode->GetWorldPos(lToePos);
		float floorY = lToePos.y + 0.2f;
		if (thread->HasCallStackRef())
			return;
		Vector4f rToePos;
		Node* rToeNode = ParamNode(node, 0x26C);
		if (rToeNode)
			rToeNode->GetWorldPos(rToePos);
		if (thread->HasCallStackRef())
			return;

		if (rToePos.y + 0.2f < floorY)
			floorY = rToePos.y + 0.2f;
		if (parameters[0x294 / sizeof(uint32_t)] == 0)
			floorY += 0.1f;
		else
			floorY += 0.6f;
		if (neckPos.y - bipPos.y < 0.8f)
			neckPos.y = (0.8f - (neckPos.y - bipPos.y)) + neckPos.y;
		if (parameters[0x294 / sizeof(uint32_t)] == 2)
			neckPos.y -= 0.3f;

		float dirVec[3] = {bipPos.x - neckPos.x, bipPos.y - neckPos.y,
			bipPos.z - neckPos.z};
		const float dirLen2 = dirVec[0] * dirVec[0] + dirVec[1] * dirVec[1] +
			dirVec[2] * dirVec[2];
		if (dirLen2 != 0.0f)
		{
			const float inv = 1.0f / sqrtf(dirLen2);
			for (int i = 0; i < 3; ++i)
				dirVec[i] *= inv;
		}
		{
			Node* node29C = ParamNode(node, 0x29C);
			const uint32_t word6C = (node29C && node29C->m_Parameters)
				? node29C->m_Parameters[0x6C / sizeof(uint32_t)] : 0;
			if (word6C == 1)
				neckPos.y -= 0.3f;
		}
		{
			int neckBuf[4];
			float neckWords[4] = {neckPos.x, neckPos.y, neckPos.z, 0.0f};
			for (int i = 0; i < 4; ++i)
				neckBuf[i] = *(int*)&neckWords[i];
			if (moveNode)
				moveNode->SetWorldPos(neckBuf);
		}
		if (thread->HasCallStackRef())
			return;

		float floorAdjust = 0.0f;
		float selVec[3] = {bipPos.x, bipPos.y, bipPos.z};
		if (bipPos.y < floorY && dirVec[1] > 0.0f)
			floorAdjust = floorY - bipPos.y;
		if (floorY < bipPos.y)
		{
			selVec[0] = dirVec[0];
			selVec[1] = dirVec[1];
			selVec[2] = dirVec[2];
			if (dirVec[1] < 0.0f)
			{
				selVec[0] = bipPos.x;
				selVec[1] = bipPos.y;
				selVec[2] = bipPos.z;
				floorAdjust = bipPos.y - floorY;
			}
		}

		Orientation parentOrient;
		if (parent)
			parent->GetOrient(parentOrient);
		float pq[4];
		for (int i = 0; i < 4; ++i)
			pq[i] = ((const float*)&parentOrient)[i];
		const float pqInv = 1.0f / sqrtf(pq[0] * pq[0] + pq[1] * pq[1] +
			pq[2] * pq[2] + pq[3] * pq[3]);
		const float qx = pq[0] * pqInv, qy = pq[1] * pqInv;
		const float qz = pq[2] * pqInv, qw = pq[3] * pqInv;
		const float tx = 2.0f * (qy * selVec[2] - qz * selVec[1]);
		const float ty = 2.0f * (qz * selVec[0] - qx * selVec[2]);
		const float tz = 2.0f * (qx * selVec[1] - qy * selVec[0]);
		const float rotVec[3] = {
			selVec[0] + qw * tx + (qy * tz - qz * ty),
			selVec[1] + qw * ty + (qz * tx - qx * tz),
			selVec[2] + qw * tz + (qx * ty - qy * tx)};

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		float buf6294[10] = {0.0f, 0.0f, 0.0f, 0.0f,
			rotVec[0], rotVec[1], rotVec[2], dirVec[0], dirVec[1], dirVec[2]};
		Helper_6294B0(thread, buf6294);
		const float resultQuat[4] = {
			buf6294[0] * pq[3] + pq[0] * buf6294[3] +
				(buf6294[2] * pq[1] - pq[2] * buf6294[1]),
			buf6294[1] * pq[3] +
				(buf6294[0] * pq[2] - pq[0] * buf6294[2]) + pq[1] * buf6294[3],
			buf6294[2] * pq[3] +
				(pq[0] * buf6294[1] - buf6294[0] * pq[1]) + pq[2] * buf6294[3],
			buf6294[3] * pq[3] -
				(buf6294[0] * pq[0] + buf6294[2] * pq[2] + buf6294[1] * pq[1])};
		if (thread->HasCallStackRef())
			return;
		if (moveNode)
			moveNode->SetWorldOrient(*reinterpret_cast<const Orientation*>(resultQuat));
		if (thread->HasCallStackRef())
			return;
		Orientation moveOrient;
		if (moveNode)
			moveNode->GetOrient(moveOrient);
		{
			float* mf = reinterpret_cast<float*>(&moveOrient);
			const float inv = 1.0f / sqrtf(mf[0] * mf[0] + mf[1] * mf[1] +
				mf[2] * mf[2] + mf[3] * mf[3]);
			for (int i = 0; i < 4; ++i)
				mf[i] *= inv;
		}
		if (moveNode)
			moveNode->SetOrient(moveOrient);

		if (moveNode)
		{
			float* extrusion = reinterpret_cast<float*>((char*)moveNode + 0x58);
			const float dist = sqrtf(
				(neckPos.y - bipPos.y) * (neckPos.y - bipPos.y) +
				(neckPos.z - bipPos.z) * (neckPos.z - bipPos.z) +
				(neckPos.x - bipPos.x) * (neckPos.x - bipPos.x));
			*extrusion = dist + floorAdjust;
			moveNode->Instantiate();
			float radius58 = *extrusion;
			if (parameters[0x294 / sizeof(uint32_t)] == 0)
			{
				*extrusion = radius58 - 0.4f;
				moveNode->Instantiate();
				radius58 = *extrusion;
				if (radius58 <= 0.02f)
				{
					*extrusion = 0.02f;
					moveNode->Instantiate();
				}
			}
			else
			{
				float& stored1FC = *reinterpret_cast<float*>(
					&parameters[0x1FC / sizeof(uint32_t)]);
				if (radius58 > stored1FC)
				{
					*extrusion = stored1FC;
					moveNode->Instantiate();
				}
				radius58 = *extrusion;
				if (radius58 <= 0.02f)
				{
					*extrusion = 0.02f;
					moveNode->Instantiate();
				}
				node->_86B4B0(0x3E);
				stored1FC = *extrusion;
			}
		}

		const bool modeFilter =
			(parameters[0x294 / sizeof(uint32_t)] == 0 &&
			 (ParamNode(node, 0x29C) && ParamNode(node, 0x29C)->m_Parameters &&
			  ParamNode(node, 0x29C)->m_Parameters[0xF4 / sizeof(uint32_t)] != 0)) ||
			parameters[0x294 / sizeof(uint32_t)] == 2;
		if (modeFilter)
		{
			int filterBuf[2] = {CommonScriptNode && CommonScriptNode->m_Parameters
				? (int)CommonScriptNode->m_Parameters[0xB8 / sizeof(uint32_t)] : 0, 0};
			if (parent)
				parent->SetContactFilter(filterBuf);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_584AF0(thread, 0);
		}
		if (thread->HasCallStackRef())
			return;
		int countBuf[1] = {CommonScriptNode && CommonScriptNode->m_Parameters
			? (int)CommonScriptNode->m_Parameters[0xB8 / sizeof(uint32_t)] : 0};
		if (parent)
			parent->Contacts(countBuf);
		ScriptThread::CurrentScriptNode = node;
		if (countBuf[0] > 0)
		{
			Helper_576620(thread, 0);
			return;
		}
		Helper_576510(thread, 0);
	}

	//  Purpose: paired state for method 0x11E (@0x588360,
	//  objdump): StoreMethodInformation (@48CDF0: field_4=-1)
	//  pairing @571DF0 -> @57DCF0 on CurrentScriptNode with
	//  this script (GlobalScriptsArray[399] @[0xA3BDE0]);
	//  tail DecreaseStateMessageCount.
	static void State_588360(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_571DF0, -1, &Handler_57DCF0,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("character_physic_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11F (@0x57E6A0,
	//  objdump): StoreMethodInformation (@48CDF0: field_4=-1)
	//  pairing @57DCF0 -> @571DF0 on CurrentScriptNode with
	//  this script (GlobalScriptsArray[399]); tail decrease.
	static void State_57E6A0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_57DCF0, -1, &Handler_571DF0,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("character_physic_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x579E70,
	//  objdump): runs Helper_579700 (collision-node resolution
	//  above); when no callstack ref: StoreMethodInformation
	//  (@48CE10: field_4=0) pairing @571A70 -> @571DF0 on
	//  CurrentScriptNode with this script; tail decrease.
	static void State_579E70(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Helper_579700(thread, 0);
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_571A70, 0, &Handler_571DF0,
			                               node,
			                               Scriptbaked::GetGlobalScriptByName("character_physic_ctrl"));
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x571C80,
	//  objdump): _86B4B0(0x6F) + params+0x300 = 0;
	//  _86B4B0(0x70) + params+0x304 = 0; _86B4B0(0x71) + zero
	//  vec3 into params+0x308..0x310 (constants
	//  [0x9B7084..8C]); Rand_integer (tBuiltin @484F80,
	//  buf[1]=5) result into params+0x314 (_86B4B0(0x72));
	//  _86B4B0(0x5F) + params+0x29C =
	//  parent-params+0x48 word; _86B4B0(0x60) + params+0x2A0 =
	//  grandparent node (parent+0x40); tail decrease.
	static void State_571C80(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(0x6F);
		parameters[0x300 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x70);
		parameters[0x304 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x71);
		parameters[0x308 / sizeof(uint32_t)] = 0;
		parameters[0x30C / sizeof(uint32_t)] = 0;
		parameters[0x310 / sizeof(uint32_t)] = 0;

		int randBuf[4] = {0, 5, 0, 0};
		if (tBuiltin)
			tBuiltin->Rand_integer(randBuf);
		node->_86B4B0(0x72);
		parameters[0x314 / sizeof(uint32_t)] = (uint32_t)randBuf[0];

		Node* parent = node->m_Parent;
		node->_86B4B0(0x5F);
		parameters[0x29C / sizeof(uint32_t)] = ParamNode(parent, 0x48)
			? (uint32_t)(uintptr_t)ParamNode(parent, 0x48) : 0;
		node->_86B4B0(0x60);
		parameters[0x2A0 / sizeof(uint32_t)] = parent
			? (uint32_t)(uintptr_t)parent->m_Parent : 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x571AE0,
	//  objdump): three ClearNodePairIfTaggedForUnload steps
	//  (@629490 under CommonScriptNode, journaled _86B4B0(5)/
	//  (8)/(0x38)) refreshing params+0x38/+0x54/+0x1DC, each
	//  gated on thread+0x3C; then _86B4B0(0x6F) +
	//  params+0x300 = 0; when params+0x144 is set and tagged
	//  for unload (@88D490): SendScript(-6, &parentWord) to
	//  Cache params+0x254 node's params+0x54 node, gate, then
	//  _86B4B0(0x2A) + params+0x144 = 0, _86B4B0(0x33) +
	//  params+0x1AC = 0, _86B4B0(0x29) + params+0x140 = 0;
	//  common tail _86B4B0(0x2C) + params+0x154 = 1; decrease.
	static void State_571AE0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		const int pairOffsets[3] = {0x38, 0x54, 0x1DC};
		const int pairJournals[3] = {5, 8, 0x38};
		for (int step = 0; step < 3; ++step)
		{
			uint32_t pair[2] = {0, parameters[pairOffsets[step] / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(pairJournals[step]);
			parameters[pairOffsets[step] / sizeof(uint32_t)] = pair[0];
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		node->_86B4B0(0x6F);
		parameters[0x300 / sizeof(uint32_t)] = 0;

		Node* taggedNode = ParamNode(node, 0x144);
		bool tagged = false;
		if (taggedNode)
			tagged = taggedNode->GetIsTaggedForUnload();
		if (tagged)
		{
			int parentWord = (int)(uintptr_t)node->m_Parent;
			Node* cacheNode = ParamNode(CacheScriptNode, 0x254);
			SendScript(ParamNode(cacheNode, 0x54), -6, &parentWord);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			node->_86B4B0(0x2A);
			parameters[0x144 / sizeof(uint32_t)] = 0;
			node->_86B4B0(0x33);
			parameters[0x1AC / sizeof(uint32_t)] = 0;
			node->_86B4B0(0x29);
			parameters[0x140 / sizeof(uint32_t)] = 0;
		}

		node->_86B4B0(0x2C);
		parameters[0x154 / sizeof(uint32_t)] = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13D (@0x571C50,
	//  objdump): _86B4B0(0x6F) on CurrentScriptNode,
	//  params+0x300 = 0; tail DecreaseStateMessageCount.
	static void State_571C50(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(0x6F);
		node->m_Parameters[0x300 / sizeof(uint32_t)] = 0;
		thread->DecreaseStateMessageCount();
	}


	//  Purpose: paired state for method 0x1D7 (@0x571D70,
	//  objdump): SendScript(-5, {CurrentScriptNode, 12}) to
	//  Cache params+0x254 node's params+0x50 node; gate; then
	//  AnimLayer::SetSpeedMultiplier(0.95f) (@5010A0) on the
	//  parent's params+0x48 and params+0x4C words; tail decrease.
	static void State_571D70(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int sendBuf[2] = {(int)(uintptr_t)node, 12};
		Node* cacheNode = ParamNode(CacheScriptNode, 0x254);
		SendScript(ParamNode(cacheNode, 0x50), -5, sendBuf);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* parent = node->m_Parent;
		SetSpeedMultiplier_5010A0(ParamNode(parent, 0x48), 0.95f);
		SetSpeedMultiplier_5010A0(ParamNode(parent, 0x4C), 0.95f);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x24F (@0x57E910,
	//  objdump): when params+0x2F8 nonzero, only decrease.
	//  Else SendScript(-5) to Cache params+0x280 node; poll
	//  property 4 of the parent's params+0x58 node into local
	//  slot 7; flag slot 8 = (Cache params+0x258 node's
	//  params+0x24 word set, and Common params+0x84 node's
	//  params+0x48 node's params+0x6C != 0x18); when flagged,
	//  TriggerGlobalScript(0x1DB, {0}) on the slot-7 node's
	//  property-0xF5 node; else Helper_578A60.
	//  Tail decrease.
	static void State_57E910(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		if (parameters[0x2F8 / sizeof(uint32_t)] != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		SendScript(ParamNode(CacheScriptNode, 0x280), -5, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* parent = node->m_Parent;
		uint32_t pollWord = 0;
		PollWord_869E80(ParamNode(parent, 0x58), 4, pollWord);
		thread->CurrentLocalSlot(7) = (int)pollWord;

		int flag = 0;
		Node* cache258 = ParamNode(CacheScriptNode, 0x258);
		uint32_t word24 = cache258 && cache258->m_Parameters
			? cache258->m_Parameters[0x24 / sizeof(uint32_t)] : 0;
		if (word24 != 0)
		{
			Node* common84 = ParamNode(CommonScriptNode, 0x84);
			Node* node48 = ParamNode(common84, 0x48);
			uint32_t word6C = node48 && node48->m_Parameters
				? node48->m_Parameters[0x6C / sizeof(uint32_t)] : 0;
			if (word6C != 0x18)
				flag = 1;
		}
		thread->CurrentLocalSlot(8) = flag;

		if (flag != 0)
		{
			Node* slot7Node = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(7);
			uint32_t propWord = 0;
			if (slot7Node)
				slot7Node->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propWord);
			int zeroArg[1] = {0};
			Node* propNode = (Node*)(uintptr_t)propWord;
			if (propNode)
				propNode->TriggerGlobalScript(0x1DB, zeroArg);
		}
		else
		{
			int outBuf[1] = {0};
			Helper_578A60(thread, outBuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x31E (@0x57E710,
	//  objdump): _86B4B0(0x10), params+0x7C = 0; then
	//  CollisionSphere::SetCollisionFlags (@5719B0) on the
	//  params+0x20C node with Common params+0xD8 + +0xC0 +
	//  +0xBC; tail decrease.
	static void State_57E710(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		node->_86B4B0(0x10);
		parameters[0x7C / sizeof(uint32_t)] = 0;
		uint32_t flags = 0;
		if (CommonScriptNode && CommonScriptNode->m_Parameters)
		{
			uint32_t* cp = CommonScriptNode->m_Parameters;
			flags = cp[0xD8 / sizeof(uint32_t)] + cp[0xC0 / sizeof(uint32_t)] +
			        cp[0xBC / sizeof(uint32_t)];
		}
		SetCollisionFlags_5719B0(ParamNode(node, 0x20C), (int)flags);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x334 (@0x57F820,
	//  objdump): runs Helper_576730, then tail
	//  DecreaseStateMessageCount.
	static void State_57F820(ScriptThread* thread, void*)
	{
		Helper_576730(thread, 0);
		thread->DecreaseStateMessageCount();
	}



	//  Purpose: paired state for method 0x5A9 (@0x57E7A0,
	//  objdump): CollisionSphere::SetRadius(0.3f) (@571980)
	//  on the params+0x258 node, then on params+0x254; tail
	//  DecreaseStateMessageCount.
	static void State_57E7A0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		SetRadius_571980(ParamNode(node, 0x258), 0.3f);
		SetRadius_571980(ParamNode(node, 0x254), 0.3f);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x5AB (@0x57E760,
	//  objdump): CollisionSphere::SetRadius(0.15f) (@571980)
	//  on the params+0x254 node, then on params+0x258; tail
	//  DecreaseStateMessageCount. The native pushes
	//  0x3E19999A twice (0.15f).
	static void State_57E760(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		SetRadius_571980(ParamNode(node, 0x254), 0.15f);
		SetRadius_571980(ParamNode(node, 0x258), 0.15f);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x5AC (@0x57E6D0,
	//  objdump): _86B4B0(0x10), params+0x7C = 1; then
	//  CollisionSphere::SetCollisionFlags (@5719B0) on the
	//  params+0x20C node with Common params+0xD8; tail decrease.
	static void State_57E6D0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		node->_86B4B0(0x10);
		parameters[0x7C / sizeof(uint32_t)] = 1;
		uint32_t flags = (CommonScriptNode && CommonScriptNode->m_Parameters)
			? CommonScriptNode->m_Parameters[0xD8 / sizeof(uint32_t)] : 0;
		SetCollisionFlags_5719B0(ParamNode(node, 0x20C), (int)flags);
		thread->DecreaseStateMessageCount();
	}


	//  Purpose: paired state for method 0x5F1 (@0x57E840,
	//  objdump): runs Helper_57C220 with a buffer seeded
	//  with Scene::TimePassed (@A3DCC4) at word 0 (asm
	//  @57E85B: lea buf,[esp+0xC] before the two pushes, so
	//  the movss at [esp+0x14] lands at buf+0);
	//  gate thread+0x3C; _86B4B0(0x1B) + copy params+0xDC vec4
	//  into params+0xB0; parent SetOrient (@88DB20) with the
	//  params+0xDC vec4; tail decrease.
	static void State_57E840(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int buf[4] = {*(int*)&Scene::TimePassed, 0, 0, 0};
		Helper_57C220(thread, buf);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0x1B);
		for (int i = 0; i < 4; ++i)
			parameters[(0xB0 + i * 4) / sizeof(uint32_t)] =
				parameters[(0xDC + i * 4) / sizeof(uint32_t)];

		float orientWords[4];
		for (int i = 0; i < 4; ++i)
			orientWords[i] = *(float*)&parameters[(0xDC + i * 4) / sizeof(uint32_t)];
		if (node->m_Parent)
			node->m_Parent->SetOrient(*reinterpret_cast<Orientation*>(orientWords));
		thread->DecreaseStateMessageCount();
	}


	//  Purpose: physic ground/movement probe step (@0x588390,
	//  cdecl (thread, out); called from the State_59C740
	//  dispatch, method 0x60E): saves params+0x2B8/+0x2BC/
	//  +0x2C0, clears +0x2B0's companions (+0x2B8/+0x2BC/
	//  +0x2C8/+0x378); when the params+0x2C timer is running,
	//  casts the params+0x1F0 probe between the Movement-
	//  Collision (+0x20C) world pose and its orient-rotated
	//  offset (quat product with the 0.5-scaled inverted
	//  orient), clears the params+0x6C/70/74/78 lists, sets
	//  probe+0xF0 = 0.5, parent SetContactFilter({Common
	//  params+0xBC, 0}), and clamps the timer by the cast
	//  clearance (probe+0x8C - 0.05, min 0.1; default 0.5).
	//  Probe+0xF0 = 0.49 next. With a nonzero velocity
	//  (params+0x108 vec3, or params+0x88 == 0): seeds the
	//  probe via Helper_578A00, _86A250(0x3C)/0x3A over
	//  params+0x318, the parent word, the parent params+0xD8
	//  list and polls (property 4, params+0x58 node), clears
	//  params+0x380 via _86A250(0x44); builds the horizontal
	//  candidate dir (vel + accel(+0x12C vec3)/params+0x84,
	//  y = 0) and speed, calls Helper_580FD0({dirX, speed,
	//  dirX, dirY, dirZ}) whose buf[0] becomes *out; with
	//  params+0x88 != 1 and +0x2B0 == 1 casts the probe from
	//  base(+0xA4) + dir*speed*+0x84 + up to -0.1*up: on hit
	//  stores the (y-negated, degenerate->up) closest normal
	//  into params+0x1CC, then branches on probe+0x8C:
	//  == 0 with +0x88 == 1 -> Helper_57F840(original
	//  normal); <= 0 -> up into +0x1CC twice, scaled point
	//  (base + 0.3*up), contact-pos cast extrapolated 1.5x,
	//  probe+0xF0 = 0, second cast -> normal, list380
	//  clear/push of params+0x1F4, Helper_582DF0(normal2);
	//  > 0 -> _86A250(0x48, {normal.x, 9, normal.z, 580FD0
	//  result}) into params+0x1D8, Helper_57A3E0({speed,
	//  dir}) and *out = 1 (native's 0.51/result==4 arm is
	//  identical). Tail: zero-velocity reset (+0x108 = 0,
	//  +0xD0 = +0xA4, +0x2C0 = 1) when out == 0 and the saved
	//  +0x2C0 was set; saved +0x2B8 == 0 -> SendScript(-20)
	//  to the parent params+0x70 node, else SendScript(-19,
	//  {saved+0x2B8 == 0}) unless the velocity/+0x24/+0x24C
	//  are all zero, then (saved +0x2BC == 2 and parent ==
	//  Common params+0x84 node) the Cache triggers 0x23A
	//  (poll 10 of Cache+0x264 node's +0x14 node, 0.8/0.8/
	//  1/1/2/1/1/+0x2E0 word/0 on the +0x2E0 node), 0x127
	//  ({10} on +0x268 node's +0x20) and 0x1C9 (poll 3 of
	//  +0x264 node's +0x24 node, 5.0/+0x2E0/1/1). Every
	//  thread+0x3C gate returns without writing *out.
	//  DEVIATION: the list380 (GlobalScriptsArray[380],
	//  list(vector)) op9 push of the normal is skipped
	//  (barrel_respawn_manager precedent: repo case 9 reads
	//  the handle from p[1], losing multi-dword elements);
	//  journals and Helper_582DF0 are preserved.
	static void Helper_588390(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* parameters = node->m_Parameters;
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto floatBits = [](float value) -> int
		{
			return (int)*(uint32_t*)&value;
		};
		DataType* const list380 = (DataType*)GlobalScriptsArray[380];
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		auto clearList = [&](DataType* type, uint32_t word)
		{
			if (type && word)
			{
				int* pp[1] = {(int*)&word};
				type->PerformOperation(3, pp);
			}
		};
		auto physNodeNow = [&]() -> Node*
		{
			return ParamNode(node, 0x1F0);
		};

		int outWord = 1;
		uint32_t saved2B8 = paramW(0x2B8);
		node->_86B4B0(0x62);
		paramW(0x2B0) = 1;
		node->_86B4B0(0x64);
		uint32_t saved2BC = paramW(0x2BC);
		paramW(0x2B8) = 0;
		node->_86B4B0(0x65);
		paramW(0x2BC) = 0;
		node->_86B4B0(0x68);
		uint32_t saved2C0 = paramW(0x2C0);
		paramW(0x2C8) = 0;
		node->_86B4B0(0x85);
		paramW(0x378) = 0;

		if (0.0f < paramF(0x2C))
		{
			const float savedTimer = paramF(0x2C);
			Node* moveNode = ParamNode(node, 0x20C);
			Vector4f worldPos;
			if (moveNode)
				moveNode->GetWorldPos(worldPos);
			const float wx = worldPos.x, wy = worldPos.y, wz = worldPos.z;
			if (thread->HasCallStackRef())
				return;

			float orientBuf[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			if (moveNode)
				moveNode->GetWorldOrient((int*)orientBuf);
			const float q0 = orientBuf[0], q1 = orientBuf[1];
			const float q2 = orientBuf[2], q3 = orientBuf[3];
			const float invLen = 1.0f / sqrtf(q0 * q0 + q1 * q1 + q2 * q2 + q3 * q3);
			const float a = -q0 * invLen, b = -q1 * invLen;
			const float c = q3 * invLen, d = -q2 * invLen;
			const float t0 = b * 0.5f, t1 = -a * 0.5f;
			const float t2 = c * 0.5f, t3 = -d * 0.5f;
			const float dx = q0 * t3 + t0 * q3 + (t1 * q2 - t2 * q1);
			const float dy = t3 * q1 + (q0 * t2 - t0 * q2) + t1 * q3;
			const float dz = t3 * q2 + (t0 * q1 - q0 * t1) + t2 * q3;
			float lowX = wx, lowY = wy, lowZ = wz;
			float highX = dx + wx, highY = dy + wy, highZ = dz + wz;
			if (highY < wy)
			{
				highX = wx; highY = wy; highZ = wz;
				lowX = dx + wx; lowY = dy + wy; lowZ = dz + wz;
			}
			if (thread->HasCallStackRef())
				return;

			node->_86B4B0(0xC);
			clearList(list380, paramW(0x6C));
			node->_86B4B0(0xD);
			clearList(list380, paramW(0x70));
			node->_86B4B0(0xE);
			clearList(list65, paramW(0x74));
			node->_86B4B0(0xF);
			clearList(list65, paramW(0x78));
			Node* physNode = physNodeNow();
			if (physNode)
				*(float*)((char*)physNode + 0xF0) = 0.5f;
			if (thread->HasCallStackRef())
				return;

			Node* parent = node->m_Parent;
			if (parent)
			{
				const uint32_t commonBC = (CommonScriptNode && CommonScriptNode->m_Parameters)
					? CommonScriptNode->m_Parameters[0xBC / sizeof(uint32_t)] : 0;
				int filterBuf[2] = {(int)commonBC, 0};
				parent->SetContactFilter(filterBuf);
			}
			if (thread->HasCallStackRef())
				return;

			int castBuf[8] = {0, -1, floatBits(lowX), floatBits(lowY),
			                  floatBits(lowZ), floatBits(highX),
			                  floatBits(highY), floatBits(highZ)};
			if (physNode)
				physNode->_86A250(0x47, castBuf);
			float clearance = 0.5f;
			if (castBuf[0] != 0 && physNode)
			{
				clearance = *(const float*)((const char*)physNode + 0x8C) - 0.05f;
				if (clearance < 0.1f)
					clearance = 0.1f;
			}
			node->_86B4B0(2);
			paramF(0x2C) = 0.5f - clearance;
			if (0.5f - clearance < 0.0f)
			{
				node->_86B4B0(2);
				paramW(0x2C) = 0;
			}
			if (savedTimer < paramF(0x2C))
			{
				node->_86B4B0(2);
				paramF(0x2C) = savedTimer;
			}
		}

		{
			Node* physNode = physNodeNow();
			if (physNode)
			{
				*(float*)((char*)physNode + 0xF0) = 0.49f;
				if (thread->HasCallStackRef())
					return;
			}
		}

		const float velX0 = paramF(0x108), velY0 = paramF(0x10C), velZ0 = paramF(0x110);
		const bool velZero = (velX0 == 0.0f && velY0 == 0.0f && velZ0 == 0.0f);
		if (!(velZero && paramW(0x88) != 0))
		{
			node->_86B4B0(0x66);
			paramW(0x2C0) = 0;
			Node* parent = node->m_Parent;
			Node* physNode = physNodeNow();
			if (physNode)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_578A00(thread, 0);
				if (thread->HasCallStackRef())
					return;
				physNode->_86A250(0x3C, nullptr);
				if (thread->HasCallStackRef())
					return;
				if (paramW(0x318) != 0)
				{
					int word318 = (int)paramW(0x318);
					physNode->_86A250(0x3A, &word318);
					if (thread->HasCallStackRef())
						return;
				}
				{
					int parentWord = (int)(uintptr_t)parent;
					physNode->_86A250(0x3A, &parentWord);
				}
				if (thread->HasCallStackRef())
					return;

				auto parentListWord = [&]() -> uint32_t
				{
					Node* p = node->m_Parent;
					return (p && p->m_Parameters)
						? p->m_Parameters[0xD8 / sizeof(uint32_t)] : 0;
				};
				auto list65Count = [&](uint32_t word) -> int
				{
					if (!list65 || word < 0x1000000)
						return 0;
					const int elemSize = *(const int*)((const char*)list65 + 0x24);
					if (elemSize <= 0)
						return 0;
					return (int)(((const std::vector<char>*)(uintptr_t)word)->size()
					             / ((size_t)elemSize * 4));
				};
				auto list65Elem = [&](uint32_t word, int index) -> uint32_t
				{
					if (!list65 || word < 0x1000000)
						return 0;
					const int elemSize = *(const int*)((const char*)list65 + 0x24);
					if (elemSize <= 0)
						return 0;
					const char* data = ((const std::vector<char>*)(uintptr_t)word)->data();
					return *(const uint32_t*)(data + (size_t)index * elemSize * 4);
				};
				int listIndex = 0;
				node->_86B4B0(0x30);
				if (list65Count(parentListWord()) > 0)
				{
					do
					{
						node->_86B4B0(0x30);
						const uint32_t elemWord = list65Elem(parentListWord(), listIndex);
						if (elemWord != 0)
						{
							node->_86B4B0(0x30);
							int elemBuf[1] = {(int)elemWord};
							physNode->_86A250(0x3A, elemBuf);
							if (thread->HasCallStackRef())
								return;
						}
						++listIndex;
						node->_86B4B0(0x30);
					} while (listIndex <= list65Count(parentListWord()) - 1);
				}

				uint32_t pollWord = 0;
				PollWord_869E80(ParamNode(parent, 0x58), 4, pollWord);
				if (pollWord != 0)
				{
					uint32_t pollWord2 = 0;
					PollWord_869E80(ParamNode(parent, 0x58), 4, pollWord2);
					int pollBuf = (int)pollWord2;
					physNode->_86A250(0x3A, &pollBuf);
					if (thread->HasCallStackRef())
						return;
				}
				if (paramW(0x380) != 0)
				{
					physNode->_86A250(0x44, nullptr);
					if (thread->HasCallStackRef())
						return;
					node->_86B4B0(0x87);
					paramW(0x380) = 0;
				}
			}

			float speed = 0.0f;
			{
				const float vx = paramF(0x108), vy = paramF(0x10C), vz = paramF(0x110);
				if (!(vx == 0.0f && vy == 0.0f && vz == 0.0f))
					speed = sqrtf(vx * vx + vy * vy + vz * vz);
			}
			const float invDiv = 1.0f / paramF(0x84);
			const float candX = paramF(0x12C) * invDiv + paramF(0x108);
			const float candZ = paramF(0x134) * invDiv + paramF(0x110);
			float dirX = candX, dirY = 0.0f, dirZ = candZ;
			if (candX * candX + candZ * candZ != 0.0f)
			{
				const float invLen = 1.0f / sqrtf(candX * candX + candZ * candZ);
				dirX = candX * invLen;
				dirZ = candZ * invLen;
			}
			int buf580[8] = {0, 0, 0, 0, 0, 0, 0, 0};
			buf580[0] = floatBits(dirX);
			buf580[1] = floatBits(speed);
			buf580[2] = floatBits(dirX);
			buf580[3] = floatBits(dirY);
			buf580[4] = floatBits(dirZ);
			ScriptThread::CurrentScriptNode = node;
			Helper_580FD0(thread, buf580);
			outWord = buf580[0];
			if (thread->HasCallStackRef())
				return;

			if (paramW(0x88) != 1 && paramW(0x2B0) == 1)
			{
				const float baseX = paramF(0xA4), baseY = paramF(0xA8), baseZ = paramF(0xAC);
				const float dt84 = paramF(0x84);
				Vector4f upVec;
				if (tBuiltin)
					tBuiltin->GetUpVector(upVec);
				const float fromX = baseX + dirX * speed * dt84 + upVec.x;
				const float fromY = baseY + dirY * speed * dt84 + upVec.y;
				const float fromZ = baseZ + dirZ * speed * dt84 + upVec.z;
				Vector4f upVec2;
				if (tBuiltin)
					tBuiltin->GetUpVector(upVec2);
				const float toX = baseX + dirX * speed * dt84 - upVec2.x * 0.1f;
				const float toY = baseY + dirY * speed * dt84 - upVec2.y * 0.1f;
				const float toZ = baseZ + dirZ * speed * dt84 - upVec2.z * 0.1f;
				const bool speedGate = (0.001f < speed) || paramW(0x144) != 0;
				int castBuf[8] = {0, 0, floatBits(fromX), floatBits(fromY),
				                  floatBits(fromZ), floatBits(toX),
				                  floatBits(toY), floatBits(toZ)};
				Node* groundProbe = physNodeNow();
				if (groundProbe)
					groundProbe->_86A250(0x47, castBuf);
				if (speedGate && castBuf[0] != 0 && groundProbe)
				{
					Vector4f normal;
					static_cast<CollisionProbe*>(groundProbe)->GetClosestNormal(normal);
					Vector4f normalPrime = normal;
					if (normalPrime.y <= 0.0f)
					{
						normalPrime.x = -normalPrime.x;
						normalPrime.y = -normalPrime.y;
						normalPrime.z = -normalPrime.z;
					}
					if (normalPrime.x * normalPrime.x + normalPrime.y * normalPrime.y
					    + normalPrime.z * normalPrime.z < 0.1f)
					{
						if (tBuiltin)
							tBuiltin->GetUpVector(normalPrime);
					}
					node->_86B4B0(0x36);
					paramF(0x1CC) = normalPrime.x;
					paramF(0x1D0) = normalPrime.y;
					paramF(0x1D4) = normalPrime.z;
					const float probe8C = *(const float*)((const char*)groundProbe + 0x8C);
					if (probe8C == 0.0f && paramW(0x88) == 1)
					{
						int normBuf[4] = {floatBits(normal.x), floatBits(normal.y),
						                  floatBits(normal.z), 0};
						ScriptThread::CurrentScriptNode = node;
						Helper_57F840(thread, normBuf);
						if (thread->HasCallStackRef())
							return;
					}
					else if (probe8C <= 0.0f)
					{
						for (int rep = 0; rep < 2; ++rep)
						{
							node->_86B4B0(0x36);
							Vector4f upRep;
							if (tBuiltin)
								tBuiltin->GetUpVector(upRep);
							paramF(0x1CC) = upRep.x;
							paramF(0x1D0) = upRep.y;
							paramF(0x1D4) = upRep.z;
						}
						Vector4f upScaled;
						if (tBuiltin)
							tBuiltin->GetUpVector(upScaled);
						const float scaledX = baseX + upScaled.x * 0.3f;
						const float scaledY = baseY + upScaled.y * 0.3f;
						const float scaledZ = baseZ + upScaled.z * 0.3f;
						Vector4f contact;
						static_cast<CollisionProbe*>(groundProbe)->GetContactPos(contact);
						const float to2X = (contact.x - scaledX) * 1.5f + scaledX;
						const float to2Z = (contact.z - scaledZ) * 1.5f + scaledZ;
						*(float*)((char*)groundProbe + 0xF0) = 0.0f;
						if (thread->HasCallStackRef())
							return;
						int castBuf2[8] = {0, -1, floatBits(scaledX), floatBits(scaledY),
						                   floatBits(scaledZ), floatBits(to2X),
						                   floatBits(baseY), floatBits(to2Z)};
						groundProbe->_86A250(0x47, castBuf2);
						if (castBuf2[0] != 0)
						{
							Vector4f normal2;
							static_cast<CollisionProbe*>(groundProbe)->GetClosestNormal(normal2);
							node->_86B4B0(0x3C);
							clearList(list380, paramW(0x1F4));
							node->_86B4B0(0x3C);
							int normBuf2[4] = {floatBits(normal2.x), floatBits(normal2.y),
							                   floatBits(normal2.z), 0};
							ScriptThread::CurrentScriptNode = node;
							Helper_582DF0(thread, normBuf2);
							if (thread->HasCallStackRef())
								return;
						}
					}
					else
					{
						int buf48[4] = {floatBits(normal.x), 9,
						                floatBits(normal.z), outWord};
						groundProbe->_86A250(0x48, buf48);
						node->_86B4B0(0x37);
						paramF(0x1D8) = *(float*)&buf48[0];
						if (thread->HasCallStackRef())
							return;
						int buf57A[4] = {floatBits(speed), floatBits(dirX),
						                 floatBits(dirY), floatBits(dirZ)};
						ScriptThread::CurrentScriptNode = node;
						Helper_57A3E0(thread, buf57A);
						if (thread->HasCallStackRef())
							return;
						outWord = 1;
					}
				}
			}
		}

		if (paramW(0x2C0) == 0 && saved2C0 != 0 && outWord == 0)
		{
			outWord = 1;
			node->_86B4B0(0x23);
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			paramF(0x108) = zeroVec.x;
			paramF(0x10C) = zeroVec.y;
			paramF(0x110) = zeroVec.z;
			node->_86B4B0(0x1D);
			paramW(0xD0) = paramW(0xA4);
			paramW(0xD4) = paramW(0xA8);
			paramW(0xD8) = paramW(0xAC);
			node->_86B4B0(0x66);
			paramW(0x2C0) = 1;
		}

		if (paramW(0x2B8) == 0)
		{
			if (saved2B8 == 0)
				goto writeOut;
			SendScript(ParamNode(node->m_Parent, 0x70), -20, nullptr);
			if (thread->HasCallStackRef())
				return;
			goto writeOut;
		}
		else
		{
			const bool tailZero = (paramF(0x108) == 0.0f && paramF(0x10C) == 0.0f
			                    && paramF(0x110) == 0.0f && paramF(0x24) == 0.0f
			                    && paramW(0x24C) == 0);
			if (!tailZero)
			{
				float sendFlag = (saved2B8 == 0) ? 1.0f : 0.0f;
				SendScript(ParamNode(node->m_Parent, 0x70), -19, &sendFlag);
				if (thread->HasCallStackRef())
					return;
			}
			if ((int)saved2BC != 2)
				goto writeOut;
			{
				const uint32_t common84 = (CommonScriptNode && CommonScriptNode->m_Parameters)
					? CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)] : 0;
				if ((uint32_t)(uintptr_t)node->m_Parent != common84)
					goto writeOut;
			}
			Node* cache264 = ParamNode(CacheScriptNode, 0x264);
			uint32_t poll10 = 0;
			PollWord_869E80(ParamNode(cache264, 0x14), 10, poll10);
			{
				const uint32_t node2E0Word = ParamNode(CacheScriptNode, 0x2E0)
					? (uint32_t)(uintptr_t)ParamNode(CacheScriptNode, 0x2E0) : 0;
				int trigBuf[10] = {(int)poll10, floatBits(0.8f), floatBits(0.8f),
				                   floatBits(1.0f), floatBits(1.0f), floatBits(2.0f),
				                   1, 1, (int)node2E0Word, 0};
				Node* recv = ParamNode(CacheScriptNode, 0x2E0);
				if (recv)
					recv->TriggerGlobalScript(0x23A, trigBuf);
			}
			if (thread->HasCallStackRef())
				return;
			{
				int trigBuf2[1] = {10};
				Node* recv2 = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
				if (recv2)
					recv2->TriggerGlobalScript(0x127, trigBuf2);
			}
			if (thread->HasCallStackRef())
				return;
			uint32_t poll3 = 0;
			PollWord_869E80(ParamNode(cache264, 0x24), 3, poll3);
			{
				const uint32_t node2E0Word = ParamNode(CacheScriptNode, 0x2E0)
					? (uint32_t)(uintptr_t)ParamNode(CacheScriptNode, 0x2E0) : 0;
				int trigBuf3[5] = {(int)poll3, floatBits(5.0f),
				                   (int)node2E0Word, 1, 1};
				Node* recv = ParamNode(CacheScriptNode, 0x2E0);
				if (recv)
					recv->TriggerGlobalScript(0x1C9, trigBuf3);
			}
		}
		if (thread->HasCallStackRef())
			return;

	writeOut:
		*out = outWord;
	}

	//  Purpose: recursive physic pose step @0x58ABA0 (cdecl
	//  (thread, buf); buf[0] = mode, forced to 0 when
	//  params+0x35C is set): journals 0x3 and clears
	//  params+0x30 when params+0x28 is clear, then dispatches
	//  on mode 0..3 to place the MovementCollision node
	//  (params+0x20C) with ConvertFromWorldSpace (@0x88C960
	//  on the parent, [out3,in3] wrapper modelled with
	//  separate vectors) + SetPos (@0x88D6C0) and an
	//  orientation quat = conj(params+0xDC quat) *
	//  Common params+0x58 quat via SetOrient (@0x88DB20);
	//  the +0x58 word of the MovementCollision node is set
	//  from the mode radius (0.5/0.8 - params+0x2C clamped
	//  to >= 0.02, 0.4, 0.9) and Instantiate() called
	//  (vtable+0x14, SetRadius_571980 precedent). Mode 0
	//  with params+0x28 set instead counts params+0x33C
	//  (journals 0x78), falling back to Helper_586CE0
	//  (@0x586CE0, other batch) unless the params+0x29C
	//  node's params+0x6C is 1 and the count reaches 5;
	//  modes 1/2 take their main path only when
	//  params+0x28 is clear or Helper_571950(parent) is
	//  0, otherwise the same Helper_586CE0 epilogue.
	//  Mode 1 then probe-resolves on the parent
	//  (@0x88D0A0/@0x88CD10/@0x88CD30 with Common
	//  params+0xBC and the params+0x1F0 node) and, on
	//  contact, journals 0x7E, sets params+0x35C = 1 and
	//  recurses on Helper_58ABA0 with params+0x294. Mode 2
	//  SetPoses (0,-0.4,0) and SetOrients from Common
	//  params+0x68, journals 0x43 and copies
	//  params+0x214 -> +0x210. Mode 0 journals 0x2 and
	//  zeroes params+0x2C when the parent is not the
	//  Common params+0x84 node. Thread+0x3C gates return.
	static void Helper_58ABA0(ScriptThread* thread, int* buf)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* savedNode = node;
		uint32_t* parameters = node->m_Parameters;
		Node* parent = node->m_Parent;
		Node* moveNode = ParamNode(node, 0x20C);
		uint32_t* commonParameters = CommonScriptNode->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto commonF = [&](int byteOffset) -> float
		{
			return *reinterpret_cast<float*>(&commonParameters[byteOffset / sizeof(uint32_t)]);
		};
		auto applyOrient = [&]()
		{
			const float s = paramF(0xE8);
			const float a = -paramF(0xDC);
			const float b = -paramF(0xE0);
			const float c = -paramF(0xE4);
			const float qx = commonF(0x58), qy = commonF(0x5C);
			const float qz = commonF(0x60), qw = commonF(0x64);
			float quat[4];
			quat[0] = qw * a + s * qx + (c * qy - qz * b);
			quat[1] = b * qw + qy * s + (qz * a - c * qx);
			quat[2] = c * qw + qz * s + (b * qx - qy * a);
			quat[3] = s * qw - (a * qx + c * qz + b * qy);
			moveNode->SetOrient(*reinterpret_cast<Orientation*>(quat));
		};
		auto setMoveRadius = [&](float radius)
		{
			*(float*)((char*)moveNode + 0x58) = radius;
			moveNode->Instantiate();
		};

		int mode = buf ? buf[0] : 0;
		if (parameters[0x35C / sizeof(uint32_t)] != 0)
			mode = 0;
		if (parameters[0x28 / sizeof(uint32_t)] == 0)
		{
			node->_86B4B0(3);
			parameters[0x30 / sizeof(uint32_t)] = 0;
		}

		if (mode == 0)
		{
			if (parameters[0x28 / sizeof(uint32_t)] != 0)
			{
				node->_86B4B0(0x78);
				const int count = (int)parameters[0x33C / sizeof(uint32_t)] + 1;
				parameters[0x33C / sizeof(uint32_t)] = (uint32_t)count;
				const int node29CMode =
					(int)ParamNode(node, 0x29C)->m_Parameters[0x6C / sizeof(uint32_t)];
				if (node29CMode != 1 || count < 5)
				{
					ScriptThread::CurrentScriptNode = savedNode;
					Helper_586CE0(thread, 0);
					if (thread->HasCallStackRef())
						return;
				}
				if (count <= 5)
					return;
				node->_86B4B0(0x78);
				parameters[0x33C / sizeof(uint32_t)] = 5;
				return;
			}
			float radius = 0.5f - paramF(0x2C);
			Vector4f inPos(paramF(0x2A4),
				(parameters[0x35C / sizeof(uint32_t)] != 0)
					? paramF(0x2A8) : paramF(0x2A8) + 1.0f,
				paramF(0x2AC), 0.0f);
			Vector4f outPos;
			parent->ConvertFromWorldSpace(outPos, inPos);
			moveNode->SetPos(Vector4f(outPos.x, outPos.y, outPos.z, 0.0f));
			if (thread->HasCallStackRef())
				return;
			applyOrient();
			if ((uint32_t)(uintptr_t)parent != commonParameters[0x84 / sizeof(uint32_t)])
			{
				node->_86B4B0(2);
				paramF(0x2C) = 0.0f;
			}
			if (radius <= 0.02f)
				radius = 0.02f;
			setMoveRadius(radius);
			return;
		}

		if (mode == 1)
		{
			if (parameters[0x28 / sizeof(uint32_t)] != 0 &&
			    Helper_571950(parent) != 0.0f)
			{
				ScriptThread::CurrentScriptNode = savedNode;
				Helper_586CE0(thread, 0);
				return;
			}
			Vector4f worldPos;
			node->GetWorldPos(worldPos);
			Vector4f inPos(worldPos.x, worldPos.y - 0.4f, worldPos.z, 0.0f);
			if (thread->HasCallStackRef())
				return;
			Vector4f outPos;
			parent->ConvertFromWorldSpace(outPos, inPos);
			moveNode->SetPos(Vector4f(outPos.x, outPos.y, outPos.z, 0.0f));
			if (thread->HasCallStackRef())
				return;
			applyOrient();
			float radius = 0.8f - paramF(0x2C);
			if (radius <= 0.02f)
				radius = 0.02f;
			setMoveRadius(radius);
			if (parameters[0x360 / sizeof(uint32_t)] == 0)
				return;
			int probeBuf[2] = {(int)commonParameters[0xBC / sizeof(uint32_t)],
				(int)(uintptr_t)ParamNode(node, 0x1F0)};
			parent->ResolveObjectUsingProbe(probeBuf);
			if (thread->HasCallStackRef())
				return;
			probeBuf[0] = (int)commonParameters[0xBC / sizeof(uint32_t)];
			parent->SetContactFilter(probeBuf);
			if (thread->HasCallStackRef())
				return;
			parent->Contacts(probeBuf);
			if (probeBuf[0] < 1)
				return;
			node->_86B4B0(0x7E);
			int nextMode = (int)parameters[0x294 / sizeof(uint32_t)];
			parameters[0x35C / sizeof(uint32_t)] = 1;
			ScriptThread::CurrentScriptNode = savedNode;
			Helper_58ABA0(thread, &nextMode);
			return;
		}

		if (mode == 2)
		{
			if (parameters[0x28 / sizeof(uint32_t)] != 0 &&
			    Helper_571950(parent) != 0.0f)
			{
				ScriptThread::CurrentScriptNode = savedNode;
				Helper_586CE0(thread, 0);
				return;
			}
			moveNode->SetPos(Vector4f(0.0f, -0.4f, 0.0f, 0.0f));
			setMoveRadius(0.4f);
			float quat[4] = {commonF(0x68), commonF(0x6C), commonF(0x70), commonF(0x74)};
			moveNode->SetOrient(*reinterpret_cast<Orientation*>(quat));
			node->_86B4B0(0x43);
			parameters[0x210 / sizeof(uint32_t)] = parameters[0x214 / sizeof(uint32_t)];
			return;
		}

		if (mode == 3)
		{
			Vector4f inPos(paramF(0x2A4), paramF(0x2A8) - 0.15f, paramF(0x2AC), 0.0f);
			Vector4f outPos;
			parent->ConvertFromWorldSpace(outPos, inPos);
			moveNode->SetPos(Vector4f(outPos.x, outPos.y, outPos.z, 0.0f));
			if (thread->HasCallStackRef())
				return;
			applyOrient();
			setMoveRadius(0.9f);
			return;
		}
	}

	//  Purpose: physic yaw-snap helper @0x58BD20 (cdecl
	//  (thread, buf)): buf[1..4] is a quat, buf[0] the
	//  result word (cleared on every non-taken path, set
	//  to 1 after the tail Helper_58ABA0 call when no
	//  callstack ref is pending). Gated on params+0x298
	//  and on the negated-normalized quat's Y-basis dot
	//  with the input quat being < 0.99 ([0x9B3BE4]); the
	//  expanded 0/1-basis products below are the native
	//  constant-vector rotations. On the taken path it
	//  quat-multiplies the input quat by the rotated
	//  basis, normalizes the result's XZ pair, builds
	//  the Y-rotation matrix from that pair, converts it
	//  with Helper_46BB10 (@0x46BB10) into params+0xDC
	//  (journals 0x1E/0x20/0x1B around the stores and the
	//  params+0xDC -> +0xB0 copy, params+0xFC = 0),
	//  SetOrients the parent (@0x88DB20), then copies the
	//  parent's GetOrient (@0x483680) into the
	//  params+0x29C MotionLayer node's world start/end
	//  orients (@0x523070/@0x543B80), journals 0x43,
	//  copies params+0x214 -> +0x210 and runs
	//  Helper_58ABA0 with params+0x294.
	static void Helper_58BD20(ScriptThread* thread, int* buf)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* savedNode = node;
		uint32_t* parameters = node->m_Parameters;
		Node* parent = node->m_Parent;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};

		if (parameters[0x298 / sizeof(uint32_t)] == 0)
		{
			buf[0] = 0;
			return;
		}
		const float qx = *reinterpret_cast<float*>(&buf[1]);
		const float qy = *reinterpret_cast<float*>(&buf[2]);
		const float qz = *reinterpret_cast<float*>(&buf[3]);
		const float qw = *reinterpret_cast<float*>(&buf[4]);
		const float invLen =
			1.0f / sqrtf(qx * qx + qy * qy + qz * qz + qw * qw);
		const float nx = -qx * invLen, ny = -qy * invLen;
		const float nz = -qz * invLen, nw = qw * invLen;
		const float gate =
			(nw * 0.0f - (nz * 0.0f + ny * 1.0f + nx * 0.0f)) * qy +
			(nw * 1.0f + ny * 0.0f + (nz * 0.0f - nx * 0.0f)) * qw +
			((nw * 0.0f + nz * 0.0f + (nx * 1.0f - ny * 0.0f)) * qx -
			 qz * (nw * 0.0f + nx * 0.0f + (ny * 0.0f - nz * 1.0f)));
		if (!(gate < 0.99f))
		{
			buf[0] = 0;
			return;
		}

		const float r13 = nw * 0.0f + nx * 0.0f + (ny * 1.0f - nz * 0.0f);
		const float r10 = nw * 0.0f + ny * 0.0f + (nz * 0.0f - nx * 1.0f);
		const float r5 = nw * 1.0f + nz * 0.0f + (nx * 0.0f - ny * 0.0f);
		const float r8 = nw * 0.0f - (nx * 0.0f + nz * 1.0f + ny * 0.0f);
		const float t50 = r8 * qx, t4c = r8 * qy, t48 = r8 * qz;
		const float t54 = r5 * qx - qz * r13;
		const float t58 = qy * r13;
		float rot[4];
		rot[0] = t50 + qw * r13 + (r10 * qz - r5 * qy);
		rot[1] = t4c + r10 * qw + t54;
		rot[2] = t48 + r5 * qw + (t58 - r10 * qx);
		rot[3] = r8 * qw - (r13 * qx + r5 * qz + r10 * qy);

		float vx, vy, vz;
		if (rot[0] * rot[0] + rot[2] * rot[2] + 0.0f == 0.0f)
		{
			vx = rot[0];
			vy = 0.0f;
			vz = rot[2];
		}
		else
		{
			const float inv = 1.0f / sqrtf(rot[2] * rot[2] + rot[0] * rot[0] + 0.0f);
			vx = rot[0] * inv;
			vy = inv * 0.0f;
			vz = rot[2] * inv;
		}
		const float m98 = vz * 1.0f - vy * 0.0f;
		const float m94 = vx * 0.0f - vz * 0.0f;
		const float m90 = vy * 0.0f - vx * 1.0f;
		float matrix[16] = {
			m98, m94, m90, 0.0f,
			0.0f, 1.0f, 0.0f, 0.0f,
			vx, vy, vz, 0.0f,
			0.0f, 0.0f, 0.0f, 1.0f,
		};
		node->_86B4B0(0x1E);
		float quat[4];
		Helper_46BB10(matrix, quat);
		paramF(0xDC) = quat[0];
		paramF(0xE0) = quat[1];
		paramF(0xE4) = quat[2];
		paramF(0xE8) = quat[3];

		node->_86B4B0(0x20);
		parameters[0xFC / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x1B);
		for (int i = 0; i < 4; ++i)
			parameters[(0xB0 + i * 4) / sizeof(uint32_t)] =
				parameters[(0xDC + i * 4) / sizeof(uint32_t)];

		float orientWords[4] = {paramF(0xDC), paramF(0xE0), paramF(0xE4), paramF(0xE8)};
		parent->SetOrient(*reinterpret_cast<Orientation*>(orientWords));
		Orientation orient;
		parent->GetOrient(orient);
		auto* motionNode = static_cast<MotionLayer*>(ParamNode(node, 0x29C));
		motionNode->SetWorldStartOrient(orient);
		parent->GetOrient(orient);
		motionNode->SetWorldEndOrient(orient);

		node->_86B4B0(0x43);
		int nextMode = (int)parameters[0x294 / sizeof(uint32_t)];
		parameters[0x210 / sizeof(uint32_t)] = parameters[0x214 / sizeof(uint32_t)];
		ScriptThread::CurrentScriptNode = savedNode;
		Helper_58ABA0(thread, &nextMode);
		if (!thread->HasCallStackRef())
			buf[0] = 1;
	}

	//  Purpose: paired state for method 0x610 (@0x58CD40,
	//  objdump): _86B4B0(3) on this node, params+0x30 = 0;
	//  Helper_58ABA0 with buf[0] =
	//  params+0x294 under CurrentScriptNode; when no callstack
	//  ref, Helper_576730; tail decrease.
	static void State_58CD40(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(3);
		uint32_t word294 = node->m_Parameters[0x294 / sizeof(uint32_t)];
		node->m_Parameters[0x30 / sizeof(uint32_t)] = 0;
		int buf[1] = {(int)word294};
		Helper_58ABA0(thread, buf);
		if (!thread->HasCallStackRef())
			Helper_576730(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x63E (@0x57E7E0,
	//  objdump): runs Helper_579EB0 (reset pass) with
	//  CurrentScriptNode set, then tail
	//  DecreaseStateMessageCount.
	static void State_57E7E0(ScriptThread* thread, void*)
	{
		Helper_579EB0(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x63F (@0x57E800,
	//  objdump): copies args[0..1] into a 2-word buffer, runs
	//  Helper_5734A0 on it, tail decrease.
	static void State_57E800(ScriptThread* thread, void* args)
	{
		const int* data = (const int*)args;
		int buf[2] = {data[0], data[1]};
		Helper_5734A0(thread, buf);
		thread->DecreaseStateMessageCount();
	}


	//  Purpose: paired state for method 0x640 (@0x58CDB0):
	//  snaps the params+0xDC quat to a yaw-only quat.
	//  Copies the params+0xDC vec4, negates/normalizes it
	//  and rotates the (0,1,0) basis quat by it
	//  (expanded 0/1 products as in native); only the Y
	//  component of that product gates the body (< 0.999,
	//  [0x9BF6DC]; the rest of the product buffer is
	//  overwritten below). Converts direction (0,0,1)
	//  with ConvertDirectionToWorldSpace (@0x88C9C0
	//  [out3,in3] buffer) on the parent into thread
	//  local slots 4..6, zeroes the Y slot, normalizes
	//  (skipped at zero length) and journals 0x1E;
	//  stores the identity quat (0,0,0,1) to params+0xDC
	//  (native constant-direction conversion) with a
	//  second 0x1E, then builds the quat from the
	//  normalized direction about Y: identity at
	//  |z| >= 0.999999, (0,sin,0,cos) of -pi/2 at
	//  z <= -0.999999, else axis-sign * sin/cos of
	//  -0.5*acosf(z) (Helper_4659A0/@465AA0 leaves,
	//  components below 1.1920929e-07 zeroed), stores it
	//  to params+0xDC, journals 0x20 (params+0xFC = 0)
	//  and 0x1B around the params+0xDC -> +0xB0 copy,
	//  SetOrients the parent (@0x88DB20), copies the
	//  parent GetOrient (@0x483680) into the
	//  params+0x29C node's world start/end orients
	//  (@0x523070/@0x543B80), journals 0x43, copies
	//  params+0x214 -> +0x210, restores
	//  CurrentScriptNode and runs Helper_58ABA0 with
	//  params+0x294; tail DecreaseStateMessageCount
	//  (@0x48CD50) on every path.
	static void State_58CDB0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* savedNode = node;
		uint32_t* parameters = node->m_Parameters;
		Node* parent = node->m_Parent;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};

		const float qx = paramF(0xDC), qy = paramF(0xE0);
		const float qz = paramF(0xE4), qw = paramF(0xE8);
		const float invLen =
			1.0f / sqrtf(qx * qx + qy * qy + qz * qz + qw * qw);
		const float a = -qx * invLen, b = -qy * invLen;
		const float c = -qz * invLen, d = qw * invLen;
		const float r58 = d * 0.0f + a * 0.0f + (b * 0.0f - c * 1.0f);
		const float r54 = d * 1.0f + b * 0.0f + (c * 0.0f - a * 0.0f);
		const float r50 = d * 0.0f + c * 0.0f + (a * 1.0f - b * 0.0f);
		const float r4c = d * 0.0f - (c * 0.0f + b * 1.0f + a * 0.0f);
		const float gateY = r4c * qy + r54 * qw + (r50 * qx - qz * r58);

		if (gateY < 0.999f)
		{
			int conv[6] = {0, 0, 0, 0, 0, 0x3f800000};
			parent->ConvertDirectionToWorldSpace(conv);
			(void)thread->CurrentLocalSlot(6);	//  ensure slots 4..6 capacity
			float* slotVec = reinterpret_cast<float*>(&thread->CurrentLocalSlot(4));
			slotVec[0] = *reinterpret_cast<float*>(&conv[0]);
			slotVec[1] = *reinterpret_cast<float*>(&conv[1]);
			slotVec[2] = *reinterpret_cast<float*>(&conv[2]);
			if (!thread->HasCallStackRef())
			{
				slotVec[1] = 0.0f;
				const float len2 =
					slotVec[0] * slotVec[0] + slotVec[2] * slotVec[2] +
					slotVec[1] * slotVec[1];
				if (len2 != 0.0f)
				{
					const float inv =
						1.0f / sqrtf(slotVec[1] * slotVec[1] +
							slotVec[2] * slotVec[2] + slotVec[0] * slotVec[0]);
					slotVec[0] *= inv;
					slotVec[1] *= inv;
					slotVec[2] *= inv;
				}
				float dirX = slotVec[0], dirY = slotVec[1], dirZ = slotVec[2];

				node->_86B4B0(0x1E);
				paramF(0xDC) = 0.0f;
				paramF(0xE0) = 0.0f;
				paramF(0xE4) = 0.0f;
				paramF(0xE8) = 1.0f;
				node->_86B4B0(0x1E);

				float nx = dirX, ny = dirY, nz = dirZ;
				const float inv2 = 1.0f / sqrtf(ny * ny + nz * nz + nx * nx);
				nx *= inv2;
				ny *= inv2;
				nz *= inv2;
				float outQuat[4];
				if (0.999999f <= nz)
				{
					outQuat[0] = 0.0f;
					outQuat[1] = 0.0f;
					outQuat[2] = 0.0f;
					outQuat[3] = 1.0f;
				}
				else if (nz <= -0.999999f)
				{
					const float cosHalf = Helper_4659A0(-1.5707963705062866f);
					const float sinHalf = Helper_465AA0(-1.5707963705062866f);
					outQuat[0] = 0.0f;
					outQuat[1] = sinHalf;
					outQuat[2] = 0.0f;
					outQuat[3] = cosHalf;
				}
				else
				{
					const float negNy = -ny;
					const float invAxis = 1.0f / sqrtf(nx * nx + negNy * negNy);
					const float axisY = invAxis * nx;
					const float axisX = negNy * invAxis;
					const float axisZ = invAxis * 0.0f;
					const float half = acosf(nz) * -0.5f;
					const float cosHalf = Helper_4659A0(half);
					const float sinHalf = Helper_465AA0(half);
					outQuat[3] = (1.1920929e-07f <= fabsf(cosHalf)) ? cosHalf : 0.0f;
					const float sinGated =
						(1.1920929e-07f <= fabsf(sinHalf)) ? sinHalf : 0.0f;
					outQuat[0] = sinGated * axisX;
					outQuat[1] = axisY * sinGated;
					outQuat[2] = axisZ * sinGated;
				}
				paramF(0xDC) = outQuat[0];
				paramF(0xE0) = outQuat[1];
				paramF(0xE4) = outQuat[2];
				paramF(0xE8) = outQuat[3];

				node->_86B4B0(0x20);
				parameters[0xFC / sizeof(uint32_t)] = 0;
				node->_86B4B0(0x1B);
				for (int i = 0; i < 4; ++i)
					parameters[(0xB0 + i * 4) / sizeof(uint32_t)] =
						parameters[(0xDC + i * 4) / sizeof(uint32_t)];

				float orientWords[4] = {paramF(0xDC), paramF(0xE0), paramF(0xE4), paramF(0xE8)};
				parent->SetOrient(*reinterpret_cast<Orientation*>(orientWords));
				Orientation orient;
				parent->GetOrient(orient);
				auto* motionNode = static_cast<MotionLayer*>(ParamNode(node, 0x29C));
				motionNode->SetWorldStartOrient(orient);
				parent->GetOrient(orient);
				motionNode->SetWorldEndOrient(orient);

				node->_86B4B0(0x43);
				int nextMode = (int)parameters[0x294 / sizeof(uint32_t)];
				parameters[0x210 / sizeof(uint32_t)] = parameters[0x214 / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = savedNode;
				Helper_58ABA0(thread, &nextMode);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x5B7 (@0x58DAD0,
	//  flow to the ret at @0x58EA5F; the next function at
	//  @0x58EA60 is excluded): per-call physic pose update
	//  on CurrentScriptNode. Snapshots the params+0x144
	//  node's world pos/orient into params+0x1B0/+0x1BC
	//  (journals 0x33/0x34/0x35), copies args[3..6] into
	//  the local quat at byte offset 0x54, tracks the
	//  params+0x2A4 anchor against params+0x2D0 (journals
	//  0x82/0x69/0x6B/0x6A/0x6C, Helper_578A60 on the
	//  Cache-chain conditions), then either copies
	//  params+0x210 from +0x214 (journal 0x43, with
	//  Helper_58BD20 possibly restoring the local quat
	//  from params+0xDC) or, while params+0xFC is set,
	//  advances the clamped params+0x104/+0x100 factor
	//  (journal 0x22), slerps params+0xEC quat -> params
	//  +0xC0 quat into params+0xDC (Helper_46C070,
	//  journals 0x1E x2, 0x20 when the factor exceeds
	//  0.999) and runs Helper_58ABA0. Tail dispatch on
	//  the local flags at 0x64/0x6C: with 0x64 clear it
	//  snaps the parent to its pose (Helper_57DBD0,
	//  FastSetPos/FastSetOrient/TouchPivot, probe and
	//  contact resolution @88D0A0/@88CD10/@88CD30/
	//  @88CED0/@88CE30/@88CD50/@88CF00, journals
	//  0x61/0x5/0x6/0x7/0x8/0x2A/0x33/0x29, then
	//  Helper_5799F0+SendScript(-55) or the contact
	//  point journals 0x49/0x4A+SendScript(-56), and
	//  Helper_57DBD0 again); otherwise SetPosFast_Impl
	//  on the parent with args xyz, FastSetOrient with
	//  the local quat, TouchPivot, and the 0x61 anchor
	//  store. Every script call is gated on the thread
	//  callstack ref and falls into the common
	//  DecreaseStateMessageCount tail. Locals are the
	//  flat stack words at CurrentLocalOffset + the
	//  byte offsets below (slots 0x54..0x88).
	static void State_58DAD0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const float* argPos = (const float*)args;
		Node* parent = node->m_Parent;
		Node* common84 = ParamNode(CommonScriptNode, 0x84);
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto localF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(byteOffset / sizeof(uint32_t)));
		};
		auto wordOf = [](Node* n, int byteOffset) -> uint32_t
		{
			return (n && n->m_Parameters) ? n->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
		};

		if (paramW(0x144) != 0)
		{
			node->_86B4B0(0x33);
			paramW(0x1AC) = paramW(0x144);
			Vector4f worldPos;
			ParamNode(node, 0x144)->GetWorldPos(worldPos);
			node->_86B4B0(0x34);
			paramW(0x1B0) = *(uint32_t*)&worldPos.x;
			paramW(0x1B4) = *(uint32_t*)&worldPos.y;
			paramW(0x1B8) = *(uint32_t*)&worldPos.z;
			if (thread->HasCallStackRef())
				goto EXIT;
			int worldOrient[4] = {0, 0, 0, 0};
			ParamNode(node, 0x144)->GetWorldOrient(worldOrient);
			node->_86B4B0(0x35);
			for (int i = 0; i < 4; ++i)
				paramW(0x1BC + i * 4) = (uint32_t)worldOrient[i];
			if (thread->HasCallStackRef())
				goto EXIT;
		}

		if (paramW(0x36C) != 0 && paramW(0x294) == 0)
		{
			node->_86B4B0(0x82);
			paramW(0x36C) = 0;
		}

		localF(0x54) = argPos[3];
		localF(0x58) = argPos[4];
		localF(0x5C) = argPos[5];
		localF(0x60) = argPos[6];

		if (parent == common84 && paramW(0x294) == 0)
		{
			if (paramW(0x2C8) == 0)
			{
				const int ticks = (int)wordOf(ParamNode(CacheScriptNode, 0x274), 0x04);
				if (paramW(0x2F8) == 0)
				{
					if (300 < ticks - (int)paramW(0x2CC))
					{
						const float dx = *(float*)&paramW(0x2A4) - *(float*)&paramW(0x2D0);
						const float dy = *(float*)&paramW(0x2A8) - *(float*)&paramW(0x2D4);
						const float dz = *(float*)&paramW(0x2AC) - *(float*)&paramW(0x2D8);
						if (4.0f < dz * dz + dy * dy + dx * dx)
						{
							node->_86B4B0(0x6B);
							paramW(0x2DC) = paramW(0x2D0);
							paramW(0x2E0) = paramW(0x2D4);
							paramW(0x2E4) = paramW(0x2D8);
							node->_86B4B0(0x6A);
							paramW(0x2D0) = paramW(0x2A4);
							paramW(0x2D4) = paramW(0x2A8);
							paramW(0x2D8) = paramW(0x2AC);
							node->_86B4B0(0x6C);
							paramW(0x2E8) = *(uint32_t*)&localF(0x54);
							paramW(0x2EC) = *(uint32_t*)&localF(0x58);
							paramW(0x2F0) = *(uint32_t*)&localF(0x5C);
							paramW(0x2F4) = *(uint32_t*)&localF(0x60);
						}
					}
				}
				else
				{
					node->_86B4B0(0x69);
					paramW(0x2CC) = (uint32_t)ticks;
				}
			}
			else if (paramW(0x2F8) == 0 &&
			         wordOf(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x30), 0xD4) == 0)
			{
				int outBuf[1] = {0};
				ScriptThread::CurrentScriptNode = node;
				Helper_578A60(thread, outBuf);
				if (thread->HasCallStackRef())
					goto EXIT;
			}
		}

		if (parent == common84)
		{
			const uint32_t cache594Word = wordOf(CacheScriptNode, 0x594);
			const float cache594 = *(const float*)&cache594Word;
			if (argPos[1] < cache594 && paramW(0x2F8) == 0)
			{
				int outBuf[1] = {0};
				ScriptThread::CurrentScriptNode = node;
				Helper_578A60(thread, outBuf);
				if (thread->HasCallStackRef())
					goto EXIT;
			}
		}

		thread->CurrentLocalSlot(0x64 / sizeof(uint32_t)) = 1;

		if (paramW(0xFC) == 0)
		{
			if (paramW(0x294) != 3 && wordOf(ParamNode(parent, 0x48), 0x6C) != 0x2B)
			{
				int buf[5];
				buf[0] = 0;
				buf[1] = *(int*)&localF(0x54);
				buf[2] = *(int*)&localF(0x58);
				buf[3] = *(int*)&localF(0x5C);
				buf[4] = *(int*)&localF(0x60);
				ScriptThread::CurrentScriptNode = node;
				Helper_58BD20(thread, buf);
				if (*(float*)&buf[0] != 0.0f)
				{
					localF(0x54) = *(float*)&paramW(0xDC);
					localF(0x58) = *(float*)&paramW(0xE0);
					localF(0x5C) = *(float*)&paramW(0xE4);
					localF(0x60) = *(float*)&paramW(0xE8);
				}
			}
			node->_86B4B0(0x43);
			paramW(0x210) = paramW(0x214);
		}
		else
		{
			node->_86B4B0(0x22);
			const float elapsed = *(float*)&paramW(0x104) + Scene::TimePassed;
			*(float*)&paramW(0x104) = elapsed;
			float t = elapsed / *(float*)&paramW(0x100);
			localF(0x68) = t;
			if (t < 0.0f)
				t = 0.0f;
			else if (1.0f < t)
				t = 1.0f;
			localF(0x68) = t;

			float q0[4] = {*(float*)&paramW(0xC0), *(float*)&paramW(0xC4),
			               *(float*)&paramW(0xC8), *(float*)&paramW(0xCC)};
			float q1[4] = {*(float*)&paramW(0xEC), *(float*)&paramW(0xF0),
			               *(float*)&paramW(0xF4), *(float*)&paramW(0xF8)};
			Helper_46C070(q0, q1, t);
			node->_86B4B0(0x1E);
			paramW(0xDC) = *(uint32_t*)&q1[0];
			paramW(0xE0) = *(uint32_t*)&q1[1];
			paramW(0xE4) = *(uint32_t*)&q1[2];
			paramW(0xE8) = *(uint32_t*)&q1[3];
			node->_86B4B0(0x1E);
			const float inv = 1.0f / sqrtf(q1[0] * q1[0] + q1[1] * q1[1] + q1[2] * q1[2] + q1[3] * q1[3]);
			const float nx = q1[0] * inv;
			const float ny = q1[1] * inv;
			const float nz = q1[2] * inv;
			const float nw = q1[3] * inv;
			paramW(0xDC) = *(uint32_t*)&nx;
			paramW(0xE0) = *(uint32_t*)&ny;
			paramW(0xE4) = *(uint32_t*)&nz;
			paramW(0xE8) = *(uint32_t*)&nw;

			if (0.999f < localF(0x68))
			{
				node->_86B4B0(0x20);
				paramW(0xFC) = 0;
				node->_86B4B0(0x43);
				paramW(0x210) = paramW(0x214);
			}
			int buf[1] = {(int)paramW(0x294)};
			ScriptThread::CurrentScriptNode = node;
			Helper_58ABA0(thread, buf);
			if (thread->HasCallStackRef())
				goto EXIT;
		}

		thread->CurrentLocalSlot(0x6C / sizeof(uint32_t)) = 1;
		if (paramW(0x294) == 3 && paramW(0x58) != 0)
			thread->CurrentLocalSlot(0x6C / sizeof(uint32_t)) = 0;
		if (paramW(0x294) == 0 && paramW(0x88) == 1)
			thread->CurrentLocalSlot(0x64 / sizeof(uint32_t)) = 1;

		if (thread->CurrentLocalSlot(0x6C / sizeof(uint32_t)) != 0)
		{
			if (thread->CurrentLocalSlot(0x64 / sizeof(uint32_t)) == 0)
			{
				int flagBuf[1] = {1};
				ScriptThread::CurrentScriptNode = node;
				Helper_57DBD0(thread, flagBuf);
				if (thread->HasCallStackRef())
					goto EXIT;

				Vector4f parentPos;
				parent->GetPos(parentPos);
				localF(0x70) = parentPos.x;
				localF(0x74) = parentPos.y;
				localF(0x78) = parentPos.z;

				Orientation parentOrient;
				parent->GetOrient(parentOrient);
				const float* po = (const float*)&parentOrient;
				localF(0x7C) = po[0];
				localF(0x80) = po[1];
				localF(0x84) = po[2];
				localF(0x88) = po[3];

				int fastBuf[3] = {*(const int*)&argPos[0], *(const int*)&argPos[1], *(const int*)&argPos[2]};
				parent->FastSetPos(fastBuf);
				if (thread->HasCallStackRef())
					goto EXIT;

				float orientBuf[4] = {localF(0x54), localF(0x58), localF(0x5C), localF(0x60)};
				parent->FastSetOrient(*reinterpret_cast<Orientation*>(orientBuf));
				if (thread->HasCallStackRef())
					goto EXIT;

				parent->TouchPivot(0);
				if (thread->HasCallStackRef())
					goto EXIT;

				node->_86B4B0(0x61);
				paramW(0x2A4) = *(const uint32_t*)&argPos[0];
				paramW(0x2A8) = *(const uint32_t*)&argPos[1];
				paramW(0x2AC) = *(const uint32_t*)&argPos[2];

				int probeBuf[2] = {(int)wordOf(CommonScriptNode, 0xBC),
				                   (int)(uintptr_t)ParamNode(node, 0x1F0)};
				parent->ResolveObjectUsingProbe(probeBuf);
				if (thread->HasCallStackRef())
					goto EXIT;

				int contactBuf[1] = {(int)wordOf(CommonScriptNode, 0xBC)};
				parent->SetContactFilter(contactBuf);
				if (thread->HasCallStackRef())
					goto EXIT;

				parent->Contacts(contactBuf);
				if ((int)contactBuf[0] < 1)
				{
					int fallbackBuf[1] = {(int)wordOf(CommonScriptNode, 0xB8)};
					parent->SetContactFilter(fallbackBuf);
				}
				else
				{
					Vector4f localPos(localF(0x70), localF(0x74), localF(0x78), 0.0f);
					parent->SetPos(localPos);
					node->_86B4B0(0x61);
					paramW(0x2A4) = *(uint32_t*)&localF(0x70);
					paramW(0x2A8) = *(uint32_t*)&localF(0x74);
					paramW(0x2AC) = *(uint32_t*)&localF(0x78);

					float orientBuf2[4] = {localF(0x7C), localF(0x80), localF(0x84), localF(0x88)};
					parent->SetOrient(*reinterpret_cast<Orientation*>(orientBuf2));

					int contactNodeBuf[2] = {0, 0};
					parent->GetContactNode(contactNodeBuf);
					node->_86B4B0(5);
					paramW(0x38) = (uint32_t)contactNodeBuf[0];
					if (thread->HasCallStackRef())
						goto EXIT;

					int peerBuf[4] = {0, 0, 0, 0};
					parent->GetPeerContactPoint(peerBuf);
					node->_86B4B0(6);
					paramW(0x3C) = (uint32_t)peerBuf[0];
					paramW(0x40) = (uint32_t)peerBuf[1];
					paramW(0x44) = (uint32_t)peerBuf[2];
					if (thread->HasCallStackRef())
						goto EXIT;

					int normalBuf[4] = {0, 0, 0, 0};
					parent->GetContactNormal(normalBuf);
					node->_86B4B0(7);
					const float negX = -*(float*)&normalBuf[0];
					const float negY = -*(float*)&normalBuf[1];
					const float negZ = -*(float*)&normalBuf[2];
					paramW(0x48) = *(uint32_t*)&negX;
					paramW(0x4C) = *(uint32_t*)&negY;
					paramW(0x50) = *(uint32_t*)&negZ;
					if (thread->HasCallStackRef())
						goto EXIT;

					int realBuf[3] = {0, 0, 0};
					parent->GetRealNode(realBuf);
					node->_86B4B0(8);
					paramW(0x54) = (uint32_t)realBuf[0];
					if (thread->HasCallStackRef())
						goto EXIT;

					node->_86B4B0(0x2A);
					paramW(0x144) = 0;
					node->_86B4B0(0x33);
					paramW(0x1AC) = 0;
					node->_86B4B0(0x29);
					paramW(0x140) = 0;

					int normalBuf2[4] = {0, 0, 0, 0};
					parent->GetContactNormal(normalBuf2);
					if (-*(float*)&normalBuf2[1] <= 0.51f)
					{
						ScriptThread::CurrentScriptNode = node;
						Helper_5799F0(thread, 0);
						if (thread->HasCallStackRef())
							goto EXIT;
						SendScript(ParamNode(node, 0x29C), -55, nullptr);
					}
					else
					{
						node->_86B4B0(0x49);
						paramW(0x23C) = paramW(0x3C);
						paramW(0x240) = paramW(0x40);
						paramW(0x244) = paramW(0x44);
						node->_86B4B0(0x4A);
						paramW(0x248) = 1;
						SendScript(ParamNode(node, 0x29C), -56, nullptr);
					}
				}

				if (!thread->HasCallStackRef())
				{
					int flagBuf2[1] = {0};
					ScriptThread::CurrentScriptNode = node;
					Helper_57DBD0(thread, flagBuf2);
				}
			}
			else
			{
				Vector4f fastPos(argPos[0], argPos[1], argPos[2], 0.0f);
				parent->SetPosFast_Impl(fastPos);
				if (thread->HasCallStackRef())
					goto EXIT;

				float orientBuf[4] = {localF(0x54), localF(0x58), localF(0x5C), localF(0x60)};
				parent->FastSetOrient(*reinterpret_cast<Orientation*>(orientBuf));
				if (thread->HasCallStackRef())
					goto EXIT;

				parent->TouchPivot(0);
				if (thread->HasCallStackRef())
					goto EXIT;

				node->_86B4B0(0x61);
				paramW(0x2A4) = *(const uint32_t*)&argPos[0];
				paramW(0x2A8) = *(const uint32_t*)&argPos[1];
				paramW(0x2AC) = *(const uint32_t*)&argPos[2];
			}
		}

	EXIT:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: contact/step resolution pass (@0x58EA60, cdecl
	//  (thread, buf); buf[1] = contact index in, buf[0] = result
	//  out, 0 = handled early, 1 = step completed; called by
	//  Helper_592860): seeds the negated contact normal + peer
	//  contact point (live GetContactNormal/GetPeerContactPoint
	//  on the parent node, or baked list380 vectors from
	//  params+0x70/+0x6C), falls back to (0,1,0) / toe world pos,
	//  probes the params+0x1F0 CollisionProbe via _86A250(0x47),
	//  writes the contact snapshot into
	//  params+0x38/+0x3C/+0x48/+0x54, slides along steep normals,
	//  then finishes the step (Helper_575FA0/582DF0/58ABA0/
	//  584AF0, parent SetPos round-trip, contacts check, slope
	//  factor from Cache params+0x2BC node + script -2 sends).
	//  Every external call is gated on thread+0x3C. Probe fields
	//  +0x80/+0x84/+0x8C/+0xF0 are raw (ClosestNode/RealNode/
	//  MinDistance/LineThickness in the native layout, cf.
	//  Helper_579700's raw +0xF0 write).
	static void Helper_58EA60(ScriptThread* thread, int* buf)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* parent = node->m_Parent;
		Node* physNode = ParamNode(node, 0x1F0);
		auto* probe = physNode ? static_cast<CollisionProbe*>(physNode) : nullptr;
		const int contactIndex = buf ? buf[1] : 0;

		auto paramF = [&](int off) -> float& {
			return *reinterpret_cast<float*>(&parameters[off / sizeof(uint32_t)]);
		};
		auto paramW = [&](int off) -> uint32_t& {
			return parameters[off / sizeof(uint32_t)];
		};
		auto probeWord = [&](int off) -> uint32_t {
			return physNode ? *(const uint32_t*)((const char*)physNode + off) : 0;
		};
		auto setProbeF0 = [&](float v) {
			if (physNode)
				*(float*)((char*)physNode + 0xF0) = v;
		};
		auto listElemPtr = [&](uint32_t listWord, int typeIndex, int index) -> const uint32_t* {
			if (!listWord)
				return nullptr;
			DataType* const listType = (DataType*)GlobalScriptsArray[typeIndex];
			if (!listType)
				return nullptr;
			const int scale = *(const int32_t*)((const char*)listType + 0x24);
			const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
			if (!mid)
				return nullptr;
			const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
			if (!base)
				return nullptr;
			return (const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
		};

		float normal[3] = {0.0f, 0.0f, 0.0f};
		float contactPoint[3] = {0.0f, 0.0f, 0.0f};
		float worldPos[3] = {0.0f, 0.0f, 0.0f};
		int result = 0;

		if (paramW(0x200) == 0)
		{
			int normalBuf[4] = {0, 0, 0, contactIndex};
			if (parent)
				parent->GetContactNormal(normalBuf);
			normal[0] = *(const float*)&normalBuf[0];
			normal[1] = *(const float*)&normalBuf[1];
			normal[2] = *(const float*)&normalBuf[2];
			normal[0] = -normal[0];
			normal[1] = -normal[1];
			normal[2] = -normal[2];
			if (thread->HasCallStackRef())
				return;

			int pointBuf[4] = {*(const int*)&normal[0], *(const int*)&normal[1],
			                   *(const int*)&normal[2], contactIndex};
			if (parent)
				parent->GetPeerContactPoint(pointBuf);
			contactPoint[0] = *(const float*)&pointBuf[0];
			contactPoint[1] = *(const float*)&pointBuf[1];
			contactPoint[2] = *(const float*)&pointBuf[2];
			if (thread->HasCallStackRef())
				return;
		}
		else
		{
			node->_86B4B0(0xD);
			const uint32_t* negVec = listElemPtr(paramW(0x70), 380, contactIndex);
			if (negVec)
			{
				normal[0] = -*(const float*)&negVec[0];
				normal[1] = -*(const float*)&negVec[1];
				normal[2] = -*(const float*)&negVec[2];
			}
			node->_86B4B0(0xC);
			const uint32_t* pointVec = listElemPtr(paramW(0x6C), 380, contactIndex);
			if (pointVec)
			{
				contactPoint[0] = *(const float*)&pointVec[0];
				contactPoint[1] = *(const float*)&pointVec[1];
				contactPoint[2] = *(const float*)&pointVec[2];
			}
		}

		if (paramW(0x36C) == 0)
		{
			if (normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2] < 0.1f)
			{
				if (0.1f < contactPoint[0] * contactPoint[0] + contactPoint[1] * contactPoint[1] +
				                  contactPoint[2] * contactPoint[2])
				{
					normal[0] = 0.0f;
					normal[1] = 1.0f;
					normal[2] = 0.0f;
				}
			}
		}
		else
		{
			normal[0] = 0.0f;
			normal[1] = 1.0f;
			normal[2] = 0.0f;
			if (contactPoint[0] * contactPoint[0] + contactPoint[1] * contactPoint[1] +
			    contactPoint[2] * contactPoint[2] < 0.1f)
			{
				Vector4f toePos;
				Node* toeNode = ParamNode(node, 0x268);
				if (toeNode)
					toeNode->GetWorldPos(toePos);
				contactPoint[0] = toePos.x;
				contactPoint[1] = toePos.y;
				contactPoint[2] = toePos.z;
				if (thread->HasCallStackRef())
					return;
			}
		}

		float probeX = contactPoint[0];
		if (paramW(0x80) != 0)
		{
			const float trigSum[3] = {normal[0] + contactPoint[0],
			                          normal[1] + contactPoint[1],
			                          normal[2] + contactPoint[2]};
			int trigBuf[8] = {*(const int*)&contactPoint[0], *(const int*)&contactPoint[1],
			                  *(const int*)&contactPoint[2], *(const int*)&trigSum[0],
			                  *(const int*)&trigSum[1], *(const int*)&trigSum[2],
			                  10000, 0xB};
			node->TriggerScript(0x31, 0x31, (const uint8_t*)trigBuf);
			if (thread->HasCallStackRef())
				return;
		}

		{
			Vector4f wp;
			Node* moveNode = ParamNode(node, 0x20C);
			if (moveNode)
				moveNode->GetWorldPos(wp);
			worldPos[0] = wp.x;
			worldPos[1] = wp.y;
			worldPos[2] = wp.z;
		}
		if (thread->HasCallStackRef())
			return;

		float& velX = paramF(0x108);
		float& velY = paramF(0x10C);
		float& velZ = paramF(0x110);
		auto applyVel = [&]() {
			if (velY <= 0.0f)
			{
				node->_86B4B0(0x23);
				velX += normal[0];
				velY += normal[1];
				velZ += normal[2];
			}
			if (buf)
				buf[0] = result;
		};
		const float pointPred[3] = {velX * Scene::TimePassed + worldPos[0],
		                            velY * Scene::TimePassed + worldPos[1],
		                            velZ * Scene::TimePassed + worldPos[2]};
		setProbeF0(0.4f);
		if (thread->HasCallStackRef())
			return;

		int probeBuf47[8] = {*(const int*)&pointPred[0], 1,
		                     *(const int*)&worldPos[0], *(const int*)&worldPos[1],
		                     *(const int*)&worldPos[2], *(const int*)&pointPred[0],
		                     *(const int*)&pointPred[1], *(const int*)&pointPred[2]};
		if (physNode)
			physNode->_86A250(0x47, probeBuf47);
		const bool probeHit = probeBuf47[0] != 0 &&
		                      physNode && *(const float*)((const char*)physNode + 0x8C) > 0.0f;
		if (probeHit)
		{
			Vector4f contactPos;
			if (probe)
				probe->GetContactPos(contactPos);
			probeX = contactPos.x;
			contactPoint[0] = contactPos.x;
			contactPoint[1] = contactPos.y;
			contactPoint[2] = contactPos.z;
			Vector4f closestNormal;
			if (probe)
				probe->GetClosestNormal(closestNormal);
			normal[0] = closestNormal.x;
			normal[1] = closestNormal.y;
			normal[2] = closestNormal.z;
			if (paramW(0x80) != 0)
			{
				const float sum[3] = {normal[0] + contactPoint[0],
				                      normal[1] + contactPoint[1],
				                      normal[2] + contactPoint[2]};
				int trigBuf[8] = {*(const int*)&contactPoint[0], *(const int*)&contactPoint[1],
				                  *(const int*)&contactPoint[2], *(const int*)&sum[0],
				                  *(const int*)&sum[1], *(const int*)&sum[2], 10000, 10};
				node->TriggerScript(0x31, 0x31, (const uint8_t*)trigBuf);
				if (thread->HasCallStackRef())
					return;
			}
		}

		if (normal[1] <= 0.51f || velY >= 0.0f)
		{
			applyVel();
			return;
		}
		{
			const bool lowContact = contactPoint[1] < paramF(0x2A8) || paramW(0x368) == 1;
			if (!lowContact)
			{
				node->_86B4B0(0x40);
				paramW(0x204) = 0;
				node->_86B4B0(0x41);
				paramW(0x208) = 0;
				applyVel();
				return;
			}
			if (normal[1] < 0.8f)
			{
				setProbeF0(0.5f);
				if (thread->HasCallStackRef())
					return;
				const float raisedY = contactPoint[1] + 1.0f;
				const float raisedY5 = raisedY + 0.5f;
				int probeBuf46[8] = {*(const int*)&probeX, -1, *(const int*)&probeX,
				                     *(const int*)&raisedY, *(const int*)&contactPoint[2],
				                     *(const int*)&probeX, *(const int*)&raisedY5,
				                     *(const int*)&contactPoint[2]};
				if (physNode)
					physNode->_86A250(0x46, probeBuf46);
				if (probeBuf46[0] != 0)
				{
					applyVel();
					return;
				}
			}

			const float savedPos[3] = {paramF(0x2A4), paramF(0x2A8), paramF(0x2AC)};
			const float delta[3] = {savedPos[0] - worldPos[0], 0.0f,
			                        savedPos[2] - worldPos[2]};
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			float stepA[3];
			float stepB[3];
			if (delta[0] == zeroVec.x && delta[1] == zeroVec.y && delta[2] == zeroVec.z)
			{
				float r1 = 0.0f, r2 = 0.0f, r3 = 0.0f, r4 = 0.0f;
				if (tBuiltin)
				{
					tBuiltin->Rand_number(&r1);
					tBuiltin->Rand_number(&r2);
				}
				stepA[0] = contactPoint[0] + r1 * 0.05f;
				stepA[1] = contactPoint[1] + 0.5f;
				stepA[2] = contactPoint[2] + r2 * 0.05f;
				if (tBuiltin)
				{
					tBuiltin->Rand_number(&r3);
					tBuiltin->Rand_number(&r4);
				}
				stepB[0] = contactPoint[0] - r3 * 0.05f;
				stepB[1] = contactPoint[1];
				stepB[2] = contactPoint[2] - r4 * 0.05f;
			}
			else
			{
				float r1 = 0.0f, r2 = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&r1);
				const float f1 = r1 * 0.1f + 0.01f;
				stepA[0] = contactPoint[0] + f1 * delta[0];
				stepA[1] = contactPoint[1] + f1 * delta[1] + 0.5f;
				stepA[2] = contactPoint[2] + f1 * delta[2];
				if (tBuiltin)
					tBuiltin->Rand_number(&r2);
				const float f2 = r2 * 0.1f + 0.005f;
				stepB[0] = contactPoint[0] + f2 * delta[0];
				stepB[1] = contactPoint[1] + f2 * delta[1];
				stepB[2] = contactPoint[2] + f2 * delta[2];
			}
			stepB[1] -= 0.5f;
			setProbeF0(0.0f);
			if (thread->HasCallStackRef())
				return;

			int stepBuf47[8] = {*(const int*)&stepB[0], -1, *(const int*)&stepA[0],
			                    *(const int*)&stepA[1], *(const int*)&stepA[2],
			                    *(const int*)&stepB[0], *(const int*)&stepB[1],
			                    *(const int*)&stepB[2]};
			if (physNode)
				physNode->_86A250(0x47, stepBuf47);
			bool storeSnapshot = stepBuf47[0] == 0;
			if (!storeSnapshot)
			{
				const uint32_t closestWord = probeWord(0x80);
				int contactNodeBuf[2] = {0, contactIndex};
				if (parent)
					parent->GetContactNode(contactNodeBuf);
				if ((int)closestWord != contactNodeBuf[0])
				{
					storeSnapshot = true;
				}
				else
				{
					Vector4f probeNormal;
					if (probe)
						probe->GetClosestNormal(probeNormal);
					normal[0] = probeNormal.x;
					normal[1] = probeNormal.y;
					normal[2] = probeNormal.z;
					node->_86B4B0(5);
					paramW(0x38) = closestWord;
					Vector4f probePos;
					if (probe)
						probe->GetContactPos(probePos);
					node->_86B4B0(6);
					paramF(0x3C) = probePos.x;
					paramF(0x40) = probePos.y;
					paramF(0x44) = probePos.z;
					node->_86B4B0(7);
					paramF(0x48) = normal[0];
					paramF(0x4C) = normal[1];
					paramF(0x50) = normal[2];
					node->_86B4B0(8);
					paramW(0x54) = probeWord(0x84);
				}
			}
			if (storeSnapshot && paramW(0x200) == 0)
			{
				int nodeBuf[2] = {0, contactIndex};
				if (parent)
					parent->GetContactNode(nodeBuf);
				node->_86B4B0(5);
				paramW(0x38) = (uint32_t)nodeBuf[0];
				if (thread->HasCallStackRef())
					return;
				node->_86B4B0(6);
				paramF(0x3C) = probeX;
				paramF(0x40) = contactPoint[1];
				paramF(0x44) = contactPoint[2];
				node->_86B4B0(7);
				paramF(0x48) = normal[0];
				paramF(0x4C) = normal[1];
				paramF(0x50) = normal[2];
				int realBuf[2] = {0, contactIndex};
				if (parent)
					parent->GetRealNode(realBuf);
				node->_86B4B0(8);
				paramW(0x54) = (uint32_t)realBuf[0];
				if (thread->HasCallStackRef())
					return;
			}
			else if (storeSnapshot)
			{
				node->_86B4B0(0xF);
				node->_86B4B0(5);
				const uint32_t* elem38 = listElemPtr(paramW(0x78), 65, contactIndex);
				paramW(0x38) = elem38 ? elem38[0] : 0;
				node->_86B4B0(6);
				paramF(0x3C) = probeX;
				paramF(0x40) = contactPoint[1];
				paramF(0x44) = contactPoint[2];
				node->_86B4B0(7);
				paramF(0x48) = normal[0];
				paramF(0x4C) = normal[1];
				paramF(0x50) = normal[2];
				node->_86B4B0(0xE);
				node->_86B4B0(8);
				const uint32_t* elem54 = listElemPtr(paramW(0x74), 65, contactIndex);
				paramW(0x54) = elem54 ? elem54[0] : 0;
			}
			if (normal[1] < 0.51f)
			{
				if (buf)
					buf[0] = 0;
				return;
			}
			{
				Vector4f upVec;
				if (tBuiltin)
					tBuiltin->GetUpVector(upVec);
				const float basePos[3] = {paramF(0x3C), paramF(0x40), paramF(0x44)};
				const float point1[3] = {basePos[0] + upVec.x * 0.25f,
				                         basePos[1] + upVec.y * 0.25f,
				                         basePos[2] + upVec.z * 0.25f};
				Vector4f upVec2;
				if (tBuiltin)
					tBuiltin->GetUpVector(upVec2);
				const float point2[3] = {point1[0] + upVec2.x * 1.75f,
				                         point1[1] + upVec2.y * 1.75f,
				                         point1[2] + upVec2.z * 1.75f};
				int joinBuf47[8] = {*(const int*)&point2[0], -1, *(const int*)&point1[0],
				                    *(const int*)&point1[1], *(const int*)&point1[2],
				                    *(const int*)&point2[0], *(const int*)&point2[1],
				                    *(const int*)&point2[2]};
				if (physNode)
					physNode->_86A250(0x47, joinBuf47);
				if (joinBuf47[0] != 0)
				{
					Vector4f probeNormal2;
					if (probe)
						probe->GetClosestNormal(probeNormal2);
					if (probeNormal2.y > 0.0f)
					{
						node->_86B4B0(5);
						paramW(0x38) = probeWord(0x80);
						Vector4f probePos2;
						if (probe)
							probe->GetContactPos(probePos2);
						node->_86B4B0(6);
						paramF(0x3C) = probePos2.x;
						paramF(0x40) = probePos2.y;
						paramF(0x44) = probePos2.z;
						node->_86B4B0(7);
						paramF(0x48) = probeNormal2.x;
						paramF(0x4C) = probeNormal2.y;
						paramF(0x50) = probeNormal2.z;
						node->_86B4B0(8);
						paramW(0x54) = probeWord(0x84);
						node->_86B4B0(0x23);
						velX += probeNormal2.x;
						velY += 0.0f;
						velZ += probeNormal2.z;
						if (buf)
							buf[0] = 0;
						return;
					}
					const float dirX = -(paramF(0x3C) - paramF(0x2DC));
					const float dirZ = -(paramF(0x44) - paramF(0x2E4));
					float slide[3];
					if (dirX * dirX + dirZ * dirZ + 0.0f == 0.0f)
					{
						slide[0] = dirX;
						slide[1] = 0.0f;
						slide[2] = dirZ;
					}
					else
					{
						const float inv = 1.0f / sqrtf(dirZ * dirZ + dirX * dirX + 0.0f);
						slide[0] = dirX * inv;
						slide[1] = inv * 0.0f;
						slide[2] = dirZ * inv;
					}
					node->_86B4B0(0x23);
					velX = slide[0] * 2.0f;
					velY = 1.0f;
					velZ = slide[2] * 2.0f;
					node->_86B4B0(0x86);
					paramW(0x37C) = 1;
					if (buf)
						buf[0] = 0;
					return;
				}
			}
		}

		node->_86B4B0(0x40);
		paramW(0x204) = 0;
		node->_86B4B0(0x41);
		paramW(0x208) = 0;
		node->_86B4B0(0x36);
		paramF(0x1CC) = normal[0];
		paramF(0x1D0) = normal[1];
		paramF(0x1D4) = normal[2];
		node->_86B4B0(0x38);
		paramW(0x1DC) = paramW(0x38);
		node->_86B4B0(0x49);
		paramF(0x23C) = paramF(0x3C);
		paramF(0x240) = paramF(0x40);
		paramF(0x244) = paramF(0x44);
		node->_86B4B0(0x4A);
		paramW(0x248) = 1;

		const float absVelY = (paramF(0x10C) < 0.0f) ? -paramF(0x10C) : paramF(0x10C);
		int velGateBuf[2] = {0, 0};
		ScriptThread::CurrentScriptNode = node;
		Helper_575FA0(thread, velGateBuf);
		if (thread->HasCallStackRef())
			return;
		ScriptThread::CurrentScriptNode = node;
		Helper_582DF0(thread, velGateBuf);
		if (thread->HasCallStackRef())
			return;

		const uint32_t saved294 = paramW(0x294);
		node->_86B4B0(0x5D);
		paramW(0x294) = 0;
		Vector4f savedParentPos;
		if (parent)
			parent->GetPos(savedParentPos);
		Vector4f parentPos2;
		if (parent)
			parent->GetPos(parentPos2);
		if (parent)
			parent->SetPos(Vector4f(parentPos2.x, paramF(0x240), parentPos2.z, 0.0f));
		paramF(0x2A8) = paramF(0x240);
		node->_86B4B0(0x61);
		paramF(0x2A4) = parentPos2.x;
		paramF(0x2A8) = paramF(0x240);
		paramF(0x2AC) = parentPos2.z;
		{
			int buf294[1] = {(int)paramW(0x294)};
			ScriptThread::CurrentScriptNode = node;
			Helper_58ABA0(thread, buf294);
		}
		if (thread->HasCallStackRef())
			return;
		ScriptThread::CurrentScriptNode = node;
		Helper_584AF0(thread, 0);
		if (thread->HasCallStackRef())
			return;
		node->_86B4B0(0x5D);
		paramW(0x294) = saved294;
		if (parent)
			parent->SetPos(Vector4f(savedParentPos.x, savedParentPos.y,
			                        savedParentPos.z, 0.0f));
		node->_86B4B0(0x61);
		paramF(0x2A4) = savedParentPos.x;
		paramF(0x2A8) = savedParentPos.y;
		paramF(0x2AC) = savedParentPos.z;
		int contactCount[1] = {0};
		if (parent)
			parent->Contacts(contactCount);
		if (contactCount[0] > 0)
		{
			node->_86B4B0(0x23);
			Vector4f zeroVec2;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec2);
			paramF(0x108) = zeroVec2.x;
			paramF(0x10C) = zeroVec2.y;
			paramF(0x110) = zeroVec2.z;
			node->_86B4B0(0x1D);
			paramF(0xD0) = paramF(0xA4);
			paramF(0xD4) = paramF(0xA8);
			paramF(0xD8) = paramF(0xAC);
			const float saved23C = paramF(0x23C);
			paramF(0x240) += 0.1f;
			node->_86B4B0(0x49);
			paramF(0x23C) = saved23C;
		}

		Node* cache2BC = ParamNode(CacheScriptNode, 0x2BC);
		auto cache2BCF = [&](int off) -> float {
			return (cache2BC && cache2BC->m_Parameters)
				? *reinterpret_cast<float*>(&cache2BC->m_Parameters[off / sizeof(uint32_t)])
				: 0.0f;
		};
		if (absVelY > cache2BCF(0x10))
		{
			float slope = cache2BCF(0x18) * absVelY * absVelY * absVelY - cache2BCF(0x1C);
			if (cache2BCF(0x14) < absVelY)
			{
				Node* parent58 = ParamNode(parent, 0x58);
				float propVal = 0.0f;
				if (parent58)
					parent58->GetScriptEntityPropertyValue(0x619, (uint8_t*)&propVal);
				slope = propVal;
			}
			if (slope < 0.0f)
				slope = 0.0f;
			const float common114 = (CommonScriptNode && CommonScriptNode->m_Parameters)
				? *reinterpret_cast<float*>(&CommonScriptNode->m_Parameters[0x114 / sizeof(uint32_t)])
				: 0.0f;
			const float slopeLimit = common114 - 1.0f;
			if (slopeLimit < slope)
				slope = slopeLimit;

			int flag40 = 0;
			const uint32_t parent14 = (parent && parent->m_Parameters)
				? parent->m_Parameters[0x14 / sizeof(uint32_t)] : 0;
			if (parent14 == 7)
			{
				Node* parent58 = ParamNode(parent, 0x58);
				uint32_t zeroWord = 0;
				if (parent58)
					parent58->AddScriptProperty(0x2E, &zeroWord);
				Node* parent88 = ParamNode(parent, 0x88);
				const uint32_t word8 = (parent88 && parent88->m_Parameters)
					? parent88->m_Parameters[0x8 / sizeof(uint32_t)] : 0;
				if (word8 == 0)
				{
					Node* cache254 = ParamNode(CacheScriptNode, 0x254);
					const uint32_t word118 = (cache254 && cache254->m_Parameters)
						? cache254->m_Parameters[0x118 / sizeof(uint32_t)] : 0;
					if (word118 != 0)
						flag40 = 1;
				}
				else
				{
					flag40 = 1;
				}
			}

			const bool sendSlope = (paramW(0x2FC) == 0 && flag40 == 0) ||
			                       (common114 < slope && paramW(0x2FC) == 0);
			if (sendSlope)
			{
				Node* common84 = ParamNode(CommonScriptNode, 0x84);
				if (parent == common84 && cache2BCF(0x14) * 0.7f < slope)
				{
					const float sendA = 0.3f;
					const float sendB = 0.15f;
					int sendBuf1[3] = {5, *(const int*)&sendA, *(const int*)&sendB};
					SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x64),
					           -2, sendBuf1);
					if (thread->HasCallStackRef())
						return;
				}
				Vector4f zeroVec3;
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec3);
				int sendBuf[68] = {0};
				sendBuf[0] = *(const int*)&slope;
				sendBuf[1] = (int)(uintptr_t)parent;
				sendBuf[2] = (int)(uintptr_t)parent;
				sendBuf[3] = (int)paramW(0x254);
				sendBuf[4] = *(const int*)&zeroVec3.x;
				sendBuf[5] = *(const int*)&zeroVec3.y;
				sendBuf[6] = *(const int*)&zeroVec3.z;
				sendBuf[7] = *(const int*)&paramF(0x2A4);
				sendBuf[8] = *(const int*)&paramF(0x2A8);
				sendBuf[9] = *(const int*)&paramF(0x2AC);
				sendBuf[11] = *(const int*)&zeroVec3.x;
				sendBuf[12] = *(const int*)&zeroVec3.y;
				sendBuf[13] = *(const int*)&zeroVec3.z;
				const float cacheParam20 = cache2BCF(0x20);
				sendBuf[32] = *(const int*)&cacheParam20;
				sendBuf[65] = *(const int*)&zeroVec3.x;
				sendBuf[66] = *(const int*)&zeroVec3.y;
				sendBuf[67] = *(const int*)&zeroVec3.z;
				SendScript(parent, -2, sendBuf);
				if (thread->HasCallStackRef())
					return;
			}
		}

		node->_86B4B0(0x6E);
		paramW(0x2FC) = 0;
		SendScript(ParamNode(node, 0x29C), -56, nullptr);
		if (!thread->HasCallStackRef() && buf)
			buf[0] = 1;
	}

	// Purpose: velocity boost + contact push (@0x591D00, cdecl
	// (thread, 0)): when the params+0x29C node's params vec at
	// +0x44 is nonzero and sqrt(vec108.x^2 + vec108.z^2) is below
	// 1.5x that vec's length, journals 0x23 and adds the
	// params+0xDC-quat-rotated (normalized conjugate) vec scaled
	// by params+0x84 into params+0x108. Then Helper_584AF0 setup
	// and, per parent Contacts() entry (re-queried each iteration),
	// Helper_58EA60(thread, {quatDC, contactIndex, ...}) filters;
	// surviving contacts Helper_584260(thread, {-normal, 0}) with
	// the negated parent GetContactNormal, or the negated vec at
	// the params+0x70 -> +4 -> +4 chain (journal 0xD) when
	// params+0x200 is set. Thread+0x3C gates return whole-function.
	static void Helper_591D00(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const float vecX = *(float*)&parameters[0x108 / sizeof(uint32_t)];
		const float vecY = *(float*)&parameters[0x10C / sizeof(uint32_t)];
		const float vecZ = *(float*)&parameters[0x110 / sizeof(uint32_t)];
		Node* node29C = ParamNode(node, 0x29C);
		uint32_t* params29C = node29C ? node29C->m_Parameters : nullptr;
		const float otherX = params29C ? *(float*)&params29C[0x44 / sizeof(uint32_t)] : 0.0f;
		const float otherY = params29C ? *(float*)&params29C[0x48 / sizeof(uint32_t)] : 0.0f;
		const float otherZ = params29C ? *(float*)&params29C[0x4C / sizeof(uint32_t)] : 0.0f;
		const float qx = *(float*)&parameters[0xDC / sizeof(uint32_t)];
		const float qy = *(float*)&parameters[0xE0 / sizeof(uint32_t)];
		const float qz = *(float*)&parameters[0xE4 / sizeof(uint32_t)];
		const float qw = *(float*)&parameters[0xE8 / sizeof(uint32_t)];
		const bool boost = otherX * otherX + otherZ * otherZ + otherY * otherY > 0.0f &&
		    sqrtf(vecZ * vecZ + vecX * vecX + 0.0f) <
		    sqrtf(otherY * otherY + otherZ * otherZ + otherX * otherX) * 1.5f;
		if (boost)
		{
			node->_86B4B0(0x23);
			const float inv = 1.0f / sqrtf(qy * qy + qz * qz + qw * qw + qx * qx);
			const float qwN = qw * inv;
			const float nx = -qx * inv;
			const float ny = -qy * inv;
			const float nz = -qz * inv;
			const float tx = qwN * otherX + nx * 0.0f + (otherZ * ny - nz * otherY);
			const float ty = otherY * qwN + ny * 0.0f + (nz * otherX - otherZ * nx);
			const float tz = otherZ * qwN + nz * 0.0f + (otherY * nx - otherX * ny);
			const float s = qwN * 0.0f - (otherX * nx + otherZ * nz + otherY * ny);
			const float sx = s * qx;
			const float sy = s * qy;
			const float sz = s * qz;
			const float cz = qy * tx;
			const float scale = *(float*)&parameters[0x84 / sizeof(uint32_t)];
			*(float*)&parameters[0x108 / sizeof(uint32_t)] =
				(sx + qw * tx + (ty * qz - tz * qy)) * scale + vecX;
			*(float*)&parameters[0x10C / sizeof(uint32_t)] =
				(sy + ty * qw + (tz * qx - qz * tx)) * scale + vecY;
			*(float*)&parameters[0x110 / sizeof(uint32_t)] =
				(sz + tz * qw + (cz - ty * qx)) * scale + vecZ;
		}
		if (!boost)
			return;
		float quatBuf[4] = {qx, qy, qz, qw};
		ScriptThread::CurrentScriptNode = node;
		Helper_584AF0(thread, 0);
		Node* parent = node->m_Parent;
		if (thread->HasCallStackRef() || !parent)
			return;
		int countBuf[1] = {0};
		parent->Contacts(countBuf);
		if (countBuf[0] <= 0)
			return;
		int contactIndex = 0;
		while (true)
		{
			parent->Contacts(countBuf);
			if (contactIndex > countBuf[0] - 1)
				break;
			*(int*)&quatBuf[1] = contactIndex;
			ScriptThread::CurrentScriptNode = node;
			Helper_58EA60(thread, (int*)quatBuf);
			if (quatBuf[0] == 0.0f)
			{
				float pushVec[4] = {0.0f, 0.0f, 0.0f, 0.0f};
				if (parameters[0x200 / sizeof(uint32_t)] == 0)
				{
					int normalBuf[4] = {0, 0, 0, 0};
					parent->GetContactNormal(normalBuf);
					pushVec[0] = -*(float*)&normalBuf[0];
					pushVec[1] = -*(float*)&normalBuf[1];
					pushVec[2] = -*(float*)&normalBuf[2];
					pushVec[3] = 0.0f;
					if (thread->HasCallStackRef())
						return;
				}
				else
				{
					node->_86B4B0(0xD);
					Node* node70 = ParamNode(node, 0x70);
					const float* chainVec = nullptr;
					if (node70)
					{
						void* chain1 = *(void**)((char*)node70 + 4);
						if (chain1)
							chainVec = *(const float**)((const char*)chain1 + 4);
					}
					pushVec[0] = chainVec ? -chainVec[0] : 0.0f;
					pushVec[1] = chainVec ? -chainVec[1] : 0.0f;
					pushVec[2] = chainVec ? -chainVec[2] : 0.0f;
					pushVec[3] = 0.0f;
				}
				ScriptThread::CurrentScriptNode = node;
				Helper_584260(thread, (int*)pushVec);
				if (thread->HasCallStackRef())
					return;
			}
			++contactIndex;
		}
	}

	//  Purpose: physic contact/normal step (@0x592860, cdecl
	//  (thread, 0); called by the per-frame states @0x595F90/
	//  @0x59C740 with CurrentScriptNode set to this node):
	//  clears the params+0x1F4 list380 normal list (op3),
	//  refreshes via Helper_584AF0, then either the idle
	//  snapshot (params+0x36C==1 && params+0x294==0: zero
	//  velocity params+0x108/+0x12C, copy params+0xA4->
	//  +0xD0, world-pos snapshot into +0xA4/+0xD0/+0x2A4)
	//  or the contact loop (count from parent Contacts
	//  @88CD30 when params+0x200==0, else the params+0x6C
	//  list380 count): one contact negates its contact
	//  normal (@88CD50, or the params+0x70 list element in
	//  list mode); two contacts average the two normals
	//  (peer points @88CE30 with body Y substituted, list
	//  points/normals in list mode), pick the closer point
	//  (selIndex/selFlag), and in mode 1 with falling
	//  velocity probe the physNode via _86A250(0x47,
	//  {flag,-1,point,point+5*velNorm}) replacing the
	//  normal from physNode+0x70 when flagged. The normal
	//  is sign-flipped against params+0x330 in mode 1,
	//  XZ-projected when standing on the common node in
	//  mode 0 (velocity negated when pointing down past
	//  -0.95), stored to params+0x330 and pushed to
	//  list380 (op9 push, see below). Mode 1
	//  probes candidates with Helper_58EA60; both modes
	//  record contact node (@88CED0)/peer point (@88CE30)/
	//  real node (@88CF00) -- or the params+0x78/+0x6C/
	//  +0x74 list elements in list mode -- into
	//  params+0x38/+0x3C/+0x54 and the normal into
	//  params+0x48; mode 3 lifts the pose +0.2 (parent
	//  SetPos, AnimLayer params+0x29C start/end pos,
	//  params+0xA8/+0xD4/+0x240 Y) and sends -56 to the
	//  params+0x29C node, then decays. Tail per iteration:
	//  params+0x108 -> +0x114, Helper_582530 transforms
	//  the normal, list380 op4 erases the last entry, op9
	//  pushes the transformed normal,
	//  then Helper_582DF0/584260/584AF0 routing to the
	//  LAB_595A60 velocity restore (zero +0x108/+0x110,
	//  params+0x27C counter, saved-velocity restore) or
	//  LAB_595EE0 end sends (Helper_5799F0 + SendScript
	//  -55, or Helper_5740A0-gated SendScript -91/-55).
	//  Every step gated on thread+0x3C as in pseudocode.
	static void Helper_592860(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* parent = node->m_Parent;
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto floatBits = [](float v) -> uint32_t
		{
			return *reinterpret_cast<const uint32_t*>(&v);
		};

		DataType* list380 = (DataType*)GlobalScriptsArray[380];
		DataType* list65 = (DataType*)GlobalScriptsArray[65];
		const int elem380 = list380 ? *(const int*)((const char*)list380 + 0x24) : 0;
		const int elem65 = list65 ? *(const int*)((const char*)list65 + 0x24) : 0;
		auto listBase = [](uint32_t listWord) -> uint32_t
		{
			if (!listWord)
				return 0;
			const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
			return mid ? *(const uint32_t*)(uintptr_t)(mid + 4) : 0;
		};
		auto listCount = [](uint32_t listWord, int elemSize) -> int
		{
			if (!listWord || elemSize == 0)
				return 0;
			return (int)(*(const int*)(uintptr_t)(listWord + 8)) / elemSize;
		};
		auto listElemWord = [&](uint32_t listWord, int index, int elemSize) -> uint32_t
		{
			const uint32_t base = listBase(listWord);
			return base ? *(const uint32_t*)(uintptr_t)(base + (uint32_t)(elemSize * index) * 4) : 0;
		};
		auto listElemVec = [&](uint32_t listWord, int index, int elemSize, float outVec[3])
		{
			const uint32_t base = listBase(listWord);
			outVec[0] = outVec[1] = outVec[2] = 0.0f;
			if (base)
			{
				const float* p = (const float*)(uintptr_t)(base + (uint32_t)(elemSize * index) * 4);
				outVec[0] = p[0];
				outVec[1] = p[1];
				outVec[2] = p[2];
			}
		};

		int contacts = 0;
		int selIndex = 0;
		int selFlag = 0;
		int found79c = 0;
		int flag794 = 0;
		float normalX = 0.0f, normalY = 0.0f, normalZ = 0.0f;
		float point0X = 0.0f, point0Y = 0.0f, point0Z = 0.0f;
		float point1X = 0.0f, point1Y = 0.0f, point1Z = 0.0f;
		float savedVelY = 0.0f;

		node->_86B4B0(0x86);
		paramW(0x37C) = 0;
		node->_86B4B0(0x3C);
		{
			int* pp3[1] = {(int*)&paramW(0x1F4)};
			if (list380)
				list380->PerformOperation(3, pp3);
		}
		savedVelY = paramF(0x10C);
		ScriptThread::CurrentScriptNode = node;
		Helper_584AF0(thread, 0);
		if (thread->HasCallStackRef())
			return;

		if ((int)paramW(0x36C) == 1 && (int)paramW(0x294) == 0)
		{
			node->_86B4B0(0x23);
			paramW(0x108) = 0;
			paramW(0x10C) = 0;
			paramW(0x110) = 0;
			node->_86B4B0(0x26);
			paramW(0x12C) = 0;
			paramW(0x130) = 0;
			paramW(0x134) = 0;
			node->_86B4B0(0x1D);
			for (int i = 0; i < 3; ++i)
				paramW(0xD0 + i * 4) = paramW(0xA4 + i * 4);
			Vector4f worldPos;
			node->GetWorldPos(worldPos);
			node->_86B4B0(0x1A);
			paramW(0xA4) = floatBits(worldPos.x);
			paramW(0xA8) = floatBits(worldPos.y);
			paramW(0xAC) = floatBits(worldPos.z);
			if (!thread->HasCallStackRef())
			{
				node->_86B4B0(0x1D);
				for (int i = 0; i < 3; ++i)
					paramW(0xD0 + i * 4) = paramW(0xA4 + i * 4);
				node->_86B4B0(0x61);
				for (int i = 0; i < 3; ++i)
					paramW(0x2A4 + i * 4) = paramW(0xA4 + i * 4);
			}
			return;
		}

		if (paramW(0x200) == 0)
		{
			int contactsBuf[2] = {0, 0};
			parent->Contacts(contactsBuf);
			contacts = contactsBuf[0];
			if (thread->HasCallStackRef())
				return;
		}
		else
		{
			node->_86B4B0(0xC);
			contacts = listCount(paramW(0x6C), elem380);
		}

		if (contacts > 0)
		{
			do
			{
				node->_86B4B0(9);
				selIndex = 0;
				paramW(0x58) = 1;
				selFlag = 0;

				if (contacts < 2)
				{
					if (paramW(0x200) == 0)
					{
						int nbuf[4] = {0, 0, 0, 0};
						parent->GetContactNormal(nbuf);
						normalX = -*(const float*)&nbuf[0];
						normalY = -*(const float*)&nbuf[1];
						normalZ = -*(const float*)&nbuf[2];
						if (thread->HasCallStackRef())
							return;
					}
					else
					{
						node->_86B4B0(0xD);
						float nvec[3];
						listElemVec(paramW(0x70), 0, elem380, nvec);
						normalX = -nvec[0];
						normalY = -nvec[1];
						normalZ = -nvec[2];
					}
				}
				else if (paramW(0x200) == 0)
				{
					int pbuf0[4] = {0, 0, 0, 0};
					parent->GetPeerContactPoint(pbuf0);
					point0X = *(const float*)&pbuf0[0];
					point0Z = *(const float*)&pbuf0[2];
					if (thread->HasCallStackRef())
						return;
					point0Y = paramF(0xA8);

					int pbuf1[4] = {0, 0, 0, 1};
					parent->GetPeerContactPoint(pbuf1);
					point1X = *(const float*)&pbuf1[0];
					point1Z = *(const float*)&pbuf1[2];
					if (thread->HasCallStackRef())
						return;
					point1Y = paramF(0xA8);

					int nbuf0[4] = {0, 0, 0, 0};
					parent->GetContactNormal(nbuf0);
					int nbuf1[4] = {0, 0, 0, 1};
					parent->GetContactNormal(nbuf1);
					normalX = -(*(const float*)&nbuf0[0] + *(const float*)&nbuf1[0]) * 0.5f;
					normalY = -(*(const float*)&nbuf0[1] + *(const float*)&nbuf1[1]) * 0.5f;
					normalZ = -(*(const float*)&nbuf0[2] + *(const float*)&nbuf1[2]) * 0.5f;

					if (thread->HasCallStackRef())
						return;

					if (paramF(0x10C) < 0.0f && (int)paramW(0x294) == 1)
					{
						Node* physNode = ParamNode(node, 0x1F0);
						if (physNode)
							*(uint32_t*)((char*)physNode + 0xF0) = 0;
						if (thread->HasCallStackRef())
							return;

						const float cpX = point0X;
						const float cpY = point0Y + 0.1f;
						const float cpZ = point0Z;
						const float vx = paramF(0x108);
						const float vy = paramF(0x10C);
						const float vz = paramF(0x110);
						float vnX = vx, vnY = vy, vnZ = vz;
						if (vx * vx + vy * vy + vz * vz != 0.0f)
						{
							const float invLen = 1.0f / sqrtf(vx * vx + vy * vy + vz * vz);
							vnX = vx * invLen;
							vnY = vy * invLen;
							vnZ = vz * invLen;
						}
						int scrBuf[8] = {0, -1,
						                 (int)floatBits(cpX), (int)floatBits(cpY), (int)floatBits(cpZ),
						                 (int)floatBits(cpX + vnX * 5.0f), (int)floatBits(cpY + vnY * 5.0f),
						                 (int)floatBits(cpZ + vnZ * 5.0f)};
						if (physNode)
							physNode->_86A250(0x47, scrBuf);
						if (scrBuf[0] != 0 && physNode)
						{
							normalX = *(const float*)((const char*)physNode + 0x70);
							normalY = *(const float*)((const char*)physNode + 0x74);
							normalZ = *(const float*)((const char*)physNode + 0x78);
						}
					}
				}
				else
				{
					node->_86B4B0(0xC);
					{
						float pvec[3];
						listElemVec(paramW(0x6C), 0, elem380, pvec);
						point0X = pvec[0];
						point0Z = pvec[2];
					}
					point0Y = paramF(0xA8);
					node->_86B4B0(0xC);
					{
						float pvec[3];
						listElemVec(paramW(0x6C), 1, elem380, pvec);
						point1X = pvec[0];
						point1Z = pvec[2];
					}
					point1Y = paramF(0xA8);
					node->_86B4B0(0xD);
					node->_86B4B0(0xD);
					{
						float nvec0[3], nvec1[3];
						listElemVec(paramW(0x70), 0, elem380, nvec0);
						listElemVec(paramW(0x70), 1, elem380, nvec1);
						normalX = -(nvec0[0] + nvec1[0]) * 0.5f;
						normalY = -(nvec0[1] + nvec1[1]) * 0.5f;
						normalZ = -(nvec0[2] + nvec1[2]) * 0.5f;
					}
				}

				{
					const float d0x = point0X - paramF(0xA4);
					const float d0y = point0Y - paramF(0xA8);
					const float d0z = point0Z - paramF(0xAC);
					const float d1x = point1X - paramF(0xA4);
					const float d1y = point1Y - paramF(0xA8);
					const float d1z = point1Z - paramF(0xAC);
					if (d1x * d1x + d1y * d1y + d1z * d1z <
					    d0x * d0x + d0y * d0y + d0z * d0z)
					{
						selIndex = 1;
						selFlag = 1;
					}
				}

				if (normalX * paramF(0x330) + normalY * paramF(0x334) +
				        normalZ * paramF(0x338) < 0.0f &&
				    normalY < 0.0f && (int)paramW(0x294) == 1)
				{
					normalX = -normalX;
					normalY = -normalY;
					normalZ = -normalZ;
				}

				{
					bool onCommonNode = false;
					if (parent && CommonScriptNode && CommonScriptNode->m_Parameters &&
					    (uint32_t)(uintptr_t)parent ==
					        CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)])
						onCommonNode = true;
					if (onCommonNode && (int)paramW(0x294) == 0)
					{
						if (normalY >= -0.95f)
						{
							if (normalY < 0.0f)
							{
								const float xzLenSq = normalX * normalX + normalZ * normalZ;
								if (xzLenSq != 0.0f)
								{
									const float invLen = 1.0f / sqrtf(xzLenSq);
									normalX *= invLen;
									normalZ *= invLen;
								}
								normalY = 0.0f;
							}
						}
						else
						{
							node->_86B4B0(0x23);
							paramF(0x108) = -paramF(0x108);
							paramF(0x10C) = -paramF(0x10C);
							paramF(0x110) = -paramF(0x110);
						}
					}
				}

				node->_86B4B0(0x77);
				paramF(0x330) = normalX;
				paramF(0x334) = normalY;
				paramF(0x338) = normalZ;
				node->_86B4B0(0x3C);
				{
					//  Native list380 op9 push {normal.x/y/z,
					//  &params+0x1F4} (repo case 9 reads the handle
					//  word at p[1]).
					int buf380[4] = {(int)floatBits(normalX), (int)&paramW(0x1F4),
					                 (int)floatBits(normalY), (int)floatBits(normalZ)};
					if (list380)
						list380->PerformOperation(9, buf380);
				}

				if ((int)paramW(0x294) == 1)
				{
					const int remaining = contacts - 1;
					int counter = 0;
					if (remaining >= 0)
					{
						do
						{
							if (flag794 == 0)
							{
								int eaBuf[2] = {0, counter};
								ScriptThread::CurrentScriptNode = node;
								Helper_58EA60(thread, eaBuf);
								if (eaBuf[0] != 0)
									goto LAB_594C11;
								flag794 = 0;
							}
							else
							{
LAB_594C11:
								flag794 = 1;
							}
							if (thread->HasCallStackRef())
								return;
							if (flag794 != 0)
							{
								if (found79c != 0)
									goto LAB_595EE0;
								goto LAB_595A0C;
							}
							++counter;
							flag794 = 0;
						} while (counter <= remaining);
					}

					if (paramW(0x200) == 0)
					{
						int cnBuf[2] = {0, selIndex};
						parent->GetContactNode(cnBuf);
						node->_86B4B0(5);
						paramW(0x38) = (uint32_t)cnBuf[0];
						if (thread->HasCallStackRef())
							return;
						int ppBuf[4] = {0, 0, 0, selIndex};
						parent->GetPeerContactPoint(ppBuf);
						node->_86B4B0(6);
						paramW(0x3C) = (uint32_t)ppBuf[0];
						paramW(0x40) = (uint32_t)ppBuf[1];
						paramW(0x44) = (uint32_t)ppBuf[2];
						if (thread->HasCallStackRef())
							return;
						int rnBuf[2] = {0, selIndex};
						parent->GetRealNode(rnBuf);
						node->_86B4B0(8);
						paramW(0x54) = (uint32_t)rnBuf[0];
						if (thread->HasCallStackRef())
							return;
					}
					else
					{
						node->_86B4B0(0xF);
						node->_86B4B0(5);
						paramW(0x38) = listElemWord(paramW(0x78), selIndex, elem65);
						node->_86B4B0(0xC);
						node->_86B4B0(6);
						{
							float pvec[3];
							listElemVec(paramW(0x6C), selIndex, elem380, pvec);
							paramW(0x3C) = floatBits(pvec[0]);
							paramW(0x40) = floatBits(pvec[1]);
							paramW(0x44) = floatBits(pvec[2]);
						}
						node->_86B4B0(0xE);
						node->_86B4B0(8);
						paramW(0x54) = listElemWord(paramW(0x74), selIndex, elem65);
					}
					found79c = 1;
					node->_86B4B0(7);
					paramF(0x48) = normalX;
					paramF(0x4C) = normalY;
					paramF(0x50) = normalZ;
				}
				else
				{
					if (paramW(0x200) == 0)
					{
						int cnBuf[2] = {0, selIndex};
						parent->GetContactNode(cnBuf);
						node->_86B4B0(5);
						paramW(0x38) = (uint32_t)cnBuf[0];
						if (thread->HasCallStackRef())
							return;
						int ppBuf[4] = {0, 0, 0, selIndex};
						parent->GetPeerContactPoint(ppBuf);
						node->_86B4B0(6);
						paramW(0x3C) = (uint32_t)ppBuf[0];
						paramW(0x40) = (uint32_t)ppBuf[1];
						paramW(0x44) = (uint32_t)ppBuf[2];
						if (thread->HasCallStackRef())
							return;
						int rnBuf[2] = {0, selIndex};
						parent->GetRealNode(rnBuf);
						node->_86B4B0(8);
						paramW(0x54) = (uint32_t)rnBuf[0];
						if (thread->HasCallStackRef())
							return;
					}
					else
					{
						node->_86B4B0(0xF);
						node->_86B4B0(5);
						paramW(0x38) = listElemWord(paramW(0x78), selIndex, elem65);
						node->_86B4B0(0xC);
						node->_86B4B0(6);
						{
							float pvec[3];
							listElemVec(paramW(0x6C), selIndex, elem380, pvec);
							paramW(0x3C) = floatBits(pvec[0]);
							paramW(0x40) = floatBits(pvec[1]);
							paramW(0x44) = floatBits(pvec[2]);
						}
						node->_86B4B0(0xE);
						node->_86B4B0(8);
						paramW(0x54) = listElemWord(paramW(0x74), selIndex, elem65);
					}
					node->_86B4B0(7);
					paramF(0x48) = normalX;
					paramF(0x4C) = normalY;
					paramF(0x50) = normalZ;
					found79c = 1;

					if ((int)paramW(0x294) == 3)
					{
						if (0.51f < -paramF(0x4C))
						{
							node->_86B4B0(0x49);
							for (int i = 0; i < 3; ++i)
								paramW(0x23C + i * 4) = paramW(0x3C + i * 4);
							node->_86B4B0(0x4A);
							paramW(0x248) = 1;
							if (paramF(0x2A8) < paramF(0x240) + 1.1f)
							{
								{
									Vector4f parentPos;
									parent->GetPos(parentPos);
									parent->SetPos(Vector4f(parentPos.x, parentPos.y + 0.2f,
									                        parentPos.z, 0.0f));
								}
								paramF(0x2A8) = paramF(0x2A8) + 0.2f;
								node->_86B4B0(0x61);
								{
									Node* node29c = ParamNode(node, 0x29C);
									auto* motion29c = static_cast<MotionLayer*>(node29c);
									if (motion29c)
									{
										const float* raw144 =
										    reinterpret_cast<const float*>((const char*)node29c + 0x144);
										motion29c->SetWorldStartPos(Vector4f(raw144[0],
										    raw144[1] + 0.2f, raw144[2], 0.0f));
										const float* raw164 =
										    reinterpret_cast<const float*>((const char*)node29c + 0x164);
										motion29c->SetWorldEndPos(Vector4f(raw164[0],
										    raw164[1] + 0.2f, raw164[2], 0.0f));
									}
								}
								paramF(0xA8) = paramF(0xA8) + 0.2f;
								node->_86B4B0(0x1A);
								paramF(0xD4) = paramF(0xD4) + 0.2f;
								node->_86B4B0(0x1D);
								paramF(0x240) = paramF(0x240) + 0.2f;
								node->_86B4B0(0x49);
								{
									Node* parent50 = ParamNode(parent, 0x50);
									if (parent50)
									{
										Vector4f p50Pos;
										parent50->GetPos(p50Pos);
										parent50->SetPos(Vector4f(p50Pos.x, p50Pos.y + 0.2f,
										                        p50Pos.z, 0.0f));
									}
								}
							}
							SendScript(ParamNode(node, 0x29C), -56, nullptr);
							if (thread->HasCallStackRef())
								return;
							goto LAB_595A0C;
						}
					}
				}

				node->_86B4B0(0x24);
				paramW(0x114) = paramW(0x108);
				paramW(0x118) = paramW(0x10C);
				paramW(0x11C) = paramW(0x110);
				int trBuf[7] = {0, 0, 0,
				                (int)floatBits(normalX), (int)floatBits(normalY),
				                (int)floatBits(normalZ), selFlag};
				ScriptThread::CurrentScriptNode = node;
				Helper_582530(thread, trBuf);
				normalX = *(const float*)&trBuf[0];
				normalY = *(const float*)&trBuf[1];
				normalZ = *(const float*)&trBuf[2];
				if (thread->HasCallStackRef())
					return;

				node->_86B4B0(0x3C);
				node->_86B4B0(0x3C);
				{
					int eraseIdx = listCount(paramW(0x1F4), elem380) - 1;
					int* pp4[2] = {&eraseIdx, (int*)&paramW(0x1F4)};
					if (list380)
						list380->PerformOperation(4, pp4);
				}
				node->_86B4B0(0x3C);
				{
					//  Native list380 op9 push of the transformed
					//  normal {trBuf[0..2], &params+0x1F4}.
					int buf380b[4] = {trBuf[0], (int)&paramW(0x1F4), trBuf[1], trBuf[2]};
					if (list380)
						list380->PerformOperation(9, buf380b);
				}

				if (paramW(0x36C) != 0)
					goto LAB_595A60;
				int dfBuf[2] = {0, 0};
				ScriptThread::CurrentScriptNode = node;
				Helper_582DF0(thread, dfBuf);
				if (dfBuf[0] == 0)
					goto LAB_595A60;

				node->_86B4B0(0x26);
				paramW(0x12C) = 0;
				paramW(0x130) = 0;
				paramW(0x134) = 0;
				node->_86B4B0(0x3C);
				if (listCount(paramW(0x1F4), elem380) > 2)
				{
					if (paramW(0x294) != 0 ||
					    (int)paramW(0x354) < (int)paramW(0x358))
					{
						if (paramW(0x37C) == 0)
						{
							if (savedVelY <= 0.0f)
							{
								node->_86B4B0(0x23);
								paramF(0x10C) = savedVelY;
							}
							else
							{
								node->_86B4B0(0x23);
								paramW(0x10C) = 0;
							}
							paramW(0x108) = 0;
							paramW(0x110) = 0;
						}
						node->_86B4B0(0x2A);
						if (parent && parent->m_Parameters)
							parent->m_Parameters[0xB8 / sizeof(uint32_t)] = 1;
					}
					goto LAB_595EE0;
				}

				int cfBuf[4] = {(int)floatBits(normalX), (int)floatBits(normalY),
				                (int)floatBits(normalZ), selFlag};
				ScriptThread::CurrentScriptNode = node;
				Helper_584260(thread, cfBuf);
				if (thread->HasCallStackRef())
					return;
				ScriptThread::CurrentScriptNode = node;
				Helper_584AF0(thread, 0);
				if (thread->HasCallStackRef())
					return;

				if (paramW(0x200) == 0)
				{
					int contactsBuf[2] = {0, 0};
					parent->Contacts(contactsBuf);
					contacts = contactsBuf[0];
					if (thread->HasCallStackRef())
						return;
				}
				else
				{
					node->_86B4B0(0xC);
					contacts = listCount(paramW(0x6C), elem380);
				}
				if (contacts < 1)
					goto LAB_595EE0;
			} while (true);
		}

LAB_595A0C:
		node->_86B4B0(0x16);
		paramF(0x94) = paramF(0x94) - paramF(0x84) * 0.9f;
		if (paramF(0x94) < 0.0f)
		{
			node->_86B4B0(0x16);
			paramW(0x94) = 0;
		}
		return;

LAB_595A60:
		paramW(0x108) = 0;
		node->_86B4B0(0x23);
		paramW(0x110) = 0;
		node->_86B4B0(0x23);
		if ((int)paramW(0x294) == 0)
		{
			float parentVelX = 0.0f;
			if (parent && parent->m_Parameters)
				parentVelX = *(const float*)&parent->m_Parameters[0x108 / sizeof(uint32_t)];
			if (parentVelX <= 0.0f)
			{
				node->_86B4B0(0x57);
				paramW(0x27C) = paramW(0x27C) + 1;
				if ((int)paramW(0x27C) > 0xF)
				{
					node->_86B4B0(0x57);
					paramW(0x27C) = 0xF;
					const float v2c = paramF(0x2C);
					if (v2c <= 0.4f && v2c != 0.4f)
					{
						node->_86B4B0(2);
						paramF(0x2C) = Scene::TimePassed * 1.5f + v2c;
					}
				}
			}
		}
		if (normalY <= -0.1f)
			goto LAB_595EE0;
		{
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			if (paramF(0x3C) == zeroVec.x && paramF(0x40) == zeroVec.y &&
			    paramF(0x44) == zeroVec.z)
			{
				paramF(0x10C) = savedVelY;
				node->_86B4B0(0x23);
				goto LAB_595EE0;
			}
		}
		if (paramF(0x2A8) + 0.8f < paramF(0x40))
		{
			if (paramF(0x10C) > 0.0f)
			{
				paramW(0x10C) = 0;
				node->_86B4B0(0x23);
				goto LAB_595EE0;
			}
		}
		paramF(0x10C) = savedVelY;
		node->_86B4B0(0x23);
		goto LAB_595EE0;

LAB_595EE0:
		if (paramW(0x294) != 0)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_5799F0(thread, 0);
			if (!thread->HasCallStackRef())
				SendScript(ParamNode(node, 0x29C), -55, nullptr);
			return;
		}
		{
			int outBuf[2] = {0, 0};
			ScriptThread::CurrentScriptNode = node;
			Helper_5740A0(thread, outBuf);
			if (outBuf[0] != 0)
			{
				SendScript(ParamNode(node, 0x29C), -91, nullptr);
				return;
			}
			ScriptThread::CurrentScriptNode = node;
			Helper_5799F0(thread, 0);
			if (!thread->HasCallStackRef())
				SendScript(ParamNode(node, 0x29C), -55, nullptr);
			return;
		}
	}

	//  Purpose: per-frame physic update state for method 0x5A2
	//  (@0x595F90, entry to the shared epilogue ret @0x59BC65,
	//  with the mode-other early ret @0x598C62 modelled as a
	//  jump to the same epilogue; Helper_592860 ends just
	//  before this entry at 0x595F89 and is only called):
	//  runs every frame for the physic controller's handler
	//  @57DCF0. Entry journals 0x26/0x77 and zeroes the
	//  params+0x12C/+0x330 vec3s; when params+0x294 == 3 and
	//  args[0] != 3 it re-aims the parent from its params+0xDC
	//  quat (journals 0x79/0x1F/0x1C/0x22/0x20, Helper_57DBD0,
	//  ConvertDirectionToWorldSpace on the parent, axis-angle
	//  quats from the up vector and the local direction copied
	//  to params+0xEC) and, when params+0x34/+0x58 are set,
	//  integrates params+0xD0, SetPos on the parent,
	//  Helper_58ABA0 and the contact probe
	//  (ResolveObjectUsingProbe/SetContactFilter/Contacts on
	//  the parent, ConvertFromWorldSpace on params+0x2A0).
	//  Then dispatches on args[0]: modes 0/2 seed the
	//  params+0x23C target and run the large Helper_58ABA0
	//  locomotion block (journals 0x76/0x80/0x7E/0x73/0x3E/
	//  0x12/0x49/0x39/0x5D/0x5E/0x1/0x2/0x24/0x54/0x2B...,
	//  Helper_57DBD0/578980, the -6 SendScript, SetPos/
	//  TriggerScript(0x46,0x61) on the target anim node,
	//  _86A250(0x5B/0x56/0x55/0x57/0x5D) on params+0x29C,
	//  TriggerGlobalScript(0x5B7), Helper_576730/58ABA0,
	//  contacts on the parent, CommitCollision); mode 3
	//  re-seeds from the parent/params+0x50/0x7C poses
	//  (journals 0x2/0x5D/0x5E/0x4/0x43/0x20/0x1B/0x1E,
	//  Helper_576730, ConvertDirectionToWorldSpace,
	//  axis-angle quats to params+0xEC/+0xDC, parent
	//  SetOrient, motion-layer world start/end orient on
	//  params+0x29C, Helper_58ABA0, exit); mode 1 (the
	//  long tail, journals 0x1/0x64/0x12/0x5C/0x56/0x58/
	//  0x5B/0x55/0x57/0x5D/0x2A/0x29, SendScript -28/-6,
	//  Helper_57DBD0/578980/576730/58ABA0/592860,
	//  SetRadius on params+0x20C in the contact-scan exit,
	//  CommitCollision) falls into the shared tail
	//  (journals 0x5D/0x5E/0x2A/0x33/0x29, SendScript -6)
	//  and the final Helper_576510 snapshot. Every
	//  thread+0x3C gate jumps to the epilogue
	//  (DecreaseStateMessageCount). The inlined SIMD/x87
	//  quat products are modelled with the Hamilton product
	//  (bird_aictrl QuatMul order) and the axis-angle
	//  builders follow the camera_basic_ai QuatFromDir
	//  precedent (the up-vector builder yields the identity
	//  quat on both >= and <= 0.999999, per asm @596A19/
	//  @596A42 both loading the identity Orient constant);
	//  48F290/48F2C0 are 16-byte buffer copies and
	//  484EA0/484ED0 are vec3 copies, modelled as the
	//  component assignments the pseudocode spells out.
	//  Receivers verified in asm: _86B4B0 on this node,
	//  ConvertDirectionToWorldSpace/SetPos/probe/
	//  CommitCollision on the parent, ConvertFromWorldSpace
	//  on params+0x2A0, GetWorldPos on params+0x20C (and on
	//  parent params+0x50 in mode 0 seeding), TriggerScript
	//  on the GetTargetAnimNode/GetBlendOutAnimNode result,
	//  _86A250 on params+0x29C, SendScript(-6) to
	//  Cache params+0x254 node's params+0x58 (mode 0/2) resp.
	//  params+0x54 (modes 1/3), SendScript(-28) to parent
	//  params+0x48, PollWord on Cache params+0x398,
	//  GetScriptEntityPropertyValue on parent params+0x58.
	static void State_595F90(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const int* argData = (const int*)args;
		const int mode = argData[0];
		Node* parent = node->m_Parent;

		auto paramW = [&](int off) -> uint32_t& {
			return parameters[off / sizeof(uint32_t)];
		};
		auto paramF = [&](int off) -> float& {
			return *reinterpret_cast<float*>(&paramW(off));
		};
		auto localW = [&](int off) -> int& {
			return thread->CurrentLocalSlot(off / sizeof(int));
		};
		auto localF = [&](int off) -> float& {
			return *reinterpret_cast<float*>(&localW(off));
		};
		auto nodeParamF = [](Node* n, int off) -> float {
			return (n && n->m_Parameters)
				? *reinterpret_cast<float*>(&n->m_Parameters[off / sizeof(uint32_t)]) : 0.0f;
		};
		auto setNodeParamF = [](Node* n, int off, float v) {
			if (n && n->m_Parameters)
				*reinterpret_cast<float*>(&n->m_Parameters[off / sizeof(uint32_t)]) = v;
		};
		auto setNodeParamW = [](Node* n, int off, uint32_t v) {
			if (n && n->m_Parameters)
				n->m_Parameters[off / sizeof(uint32_t)] = v;
		};
		auto bitsOf = [](float v) -> int {
			return *(const int*)&v;
		};
		//  Hamilton product out = a (x) b, x/y/z/w order
		//  (bird_aictrl QuatMul precedent).
		auto quatMul = [](const float* a, const float* b, float* out) {
			const float a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3];
			const float b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3];
			out[0] = a3 * b0 + b3 * a0 + (b2 * a1 - a2 * b1);
			out[1] = b1 * a3 + a1 * b3 + (a2 * b0 - b2 * a0);
			out[2] = a2 * b3 + b2 * a3 + (b1 * a0 - a1 * b0);
			out[3] = a3 * b3 - (a0 * b0 + a2 * b2 + a1 * b1);
		};
		auto snapEps = [](float v) -> float {
			return (1.1920929e-07f > fabsf(v)) ? 0.0f : v;
		};
		auto conjNormQuat = [](const float* q, float* out) {
			const float inv = 1.0f / sqrtf(q[1] * q[1] + q[2] * q[2] + q[3] * q[3] + q[0] * q[0]);
			out[0] = -q[0] * inv;
			out[1] = -q[1] * inv;
			out[2] = -q[2] * inv;
			out[3] = q[3] * inv;
		};
		auto getUpVec = [](float* out4) {
			out4[0] = 0.0f; out4[1] = 1.0f; out4[2] = 0.0f; out4[3] = 0.0f;
			if (tBuiltin)
				tBuiltin->GetUpVector(*reinterpret_cast<Vector4f*>(out4));
		};
		//  Axis-angle quat from a direction whose Y component
		//  is the threshold (Block A lines 170-220 shape):
		//  identity on both extremes, else
		//  (S*z*invXZ, 0, -S*x*invXZ, snapC).
		auto quatFromUp = [&](const float* vRaw, float* qOut) {
			float vx = vRaw[0], vy = vRaw[1], vz = vRaw[2];
			const float invLen = 1.0f / sqrtf(vz * vz + vy * vy + vx * vx);
			vx *= invLen; vy *= invLen; vz *= invLen;
			if (vy >= 0.999999f || vy <= -0.999999f)
			{
				qOut[0] = 0.0f; qOut[1] = 0.0f; qOut[2] = 0.0f; qOut[3] = 1.0f;
				return;
			}
			const float nx = -vx;
			const float invXZ = 1.0f / sqrtf(vz * vz + nx * nx);
			const float half = acosf(vy) * -0.5f;
			const float sn = snapEps(Helper_465AA0(half));
			qOut[0] = sn * (invXZ * vz);
			qOut[1] = sn * 0.0f;
			qOut[2] = sn * (invXZ * nx);
			qOut[3] = snapEps(Helper_4659A0(half));
		};
		//  Axis-angle quat from a direction whose Z component
		//  is the threshold (lines 225-274 / 1065-1115 shape):
		//  identity at +1, (0, sin(-pi/2), 0, cos(-pi/2)) at
		//  -1, else (-S*y*invXY, S*x*invXY, 0, snapC).
		auto quatFromZ = [&](const float* vRaw, float* qOut) {
			float vx = vRaw[0], vy = vRaw[1], vz = vRaw[2];
			const float invLen = 1.0f / sqrtf(vy * vy + vz * vz + vx * vx);
			vx *= invLen; vy *= invLen; vz *= invLen;
			if (vz >= 0.999999f)
			{
				qOut[0] = 0.0f; qOut[1] = 0.0f; qOut[2] = 0.0f; qOut[3] = 1.0f;
				return;
			}
			if (vz <= -0.999999f)
			{
				qOut[0] = 0.0f;
				qOut[1] = Helper_465AA0(-1.5707963705062866f);
				qOut[2] = 0.0f;
				qOut[3] = Helper_4659A0(-1.5707963705062866f);
				return;
			}
			const float ny = -vy;
			const float invXY = 1.0f / sqrtf(vx * vx + ny * ny);
			const float half = acosf(vz) * -0.5f;
			const float sn = snapEps(Helper_465AA0(half));
			qOut[0] = sn * (invXY * ny);
			qOut[1] = sn * (invXY * vx);
			qOut[2] = sn * 0.0f;
			qOut[3] = snapEps(Helper_4659A0(half));
		};
		//  Rotate the up vector by quatIn: qc (x) up (x) quatIn
		//  (the expanded blocks at lines 526-565, 922-962 and
		//  1615-1649 share this shape).
		auto rotateUpByQuat = [&](const float* quatIn, float* out4) {
			float up[4];
			getUpVec(up);
			up[3] = 0.0f;
			float qc[4];
			conjNormQuat(quatIn, qc);
			float p[4];
			quatMul(qc, up, p);
			quatMul(p, quatIn, out4);
		};

		//  Persistent C-stack vec4 buffers (pseudo stack
		//  slots fStack_d0/cc/c8/c4, _b0/ac/a8/a4,
		//  _7c/78/74/70, _64/60/5c/58, _a0/9c/98/84).
		float bufD0[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		float bufB0[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		float buf7C[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		float buf64[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		float bufA0[4] = {0.0f, 0.0f, 0.0f, 0.0f};

		node->_86B4B0(0x26);
		paramW(0x12C) = 0;
		paramW(0x130) = 0;
		paramW(0x134) = 0;
		node->_86B4B0(0x77);
		paramW(0x330) = 0;
		paramW(0x334) = 0;
		paramW(0x338) = 0;

		if ((int)paramW(0x294) == 3 && mode != 3)
		{
			node->_86B4B0(0x79);
			paramW(0x340) = 0;
			{
				int flagBuf[1] = {1};
				ScriptThread::CurrentScriptNode = node;
				Helper_57DBD0(thread, flagBuf);
			}
			if (thread->HasCallStackRef())
				goto EPILOGUE;

			{
				const float qIn[4] = {paramF(0xDC), paramF(0xE0), paramF(0xE4), paramF(0xE8)};
				float qc[4];
				conjNormQuat(qIn, qc);
				const float yVec[4] = {0.0f, 1.0f, 0.0f, 0.0f};
				float p[4];
				quatMul(qc, yVec, p);
				float rotY[4];
				quatMul(p, qIn, rotY);
				buf64[0] = rotY[0]; buf64[1] = rotY[1];
				buf64[2] = rotY[2]; buf64[3] = rotY[3];

				if (rotY[1] < 0.999f)
				{
					float inVec[4] = {0.0f, 0.0f, 0.0f, 0.0f};
					if (tBuiltin)
						tBuiltin->GetInVector(*reinterpret_cast<Vector4f*>(inVec));
					int convBuf[6] = {0, 0, 0, bitsOf(inVec[0]), bitsOf(inVec[1]), bitsOf(inVec[2])};
					if (parent)
						parent->ConvertDirectionToWorldSpace(convBuf);
					localF(0x10) = *(float*)&convBuf[0];
					localF(0x14) = *(float*)&convBuf[1];
					localF(0x18) = *(float*)&convBuf[2];
					if (thread->HasCallStackRef())
						goto EPILOGUE;
					localF(0x14) = 0.0f;
					float e8 = localF(0x10), e4 = localF(0x14), e0 = localF(0x18);
					if (e8 * e8 + e0 * e0 + e4 * e4 != 0.0f)
					{
						const float inv = 1.0f / sqrtf(e8 * e8 + e4 * e4 + e0 * e0);
						e8 *= inv; e4 *= inv; e0 *= inv;
					}
					localF(0x10) = e8;
					localF(0x14) = e4;
					localF(0x18) = e0;

					node->_86B4B0(0x1F);
					paramF(0xEC) = paramF(0xDC);
					paramF(0xF0) = paramF(0xE0);
					paramF(0xF4) = paramF(0xE4);
					paramF(0xF8) = paramF(0xE8);
					node->_86B4B0(0x1F);
					{
						float up[4];
						getUpVec(up);
						float q1[4];
						quatFromUp(up, q1);
						for (int i = 0; i < 4; ++i)
							paramW(0xEC + i * 4) = (uint32_t)bitsOf(q1[i]);
					}
					node->_86B4B0(0x1F);
					{
						const float dirVec[3] = {localF(0x10), localF(0x14), localF(0x18)};
						float q2[4];
						quatFromZ(dirVec, q2);
						for (int i = 0; i < 4; ++i)
							paramW(0xEC + i * 4) = (uint32_t)bitsOf(q2[i]);
					}
					node->_86B4B0(0x1C);
					paramF(0xC0) = paramF(0xDC);
					paramF(0xC4) = paramF(0xE0);
					paramF(0xC8) = paramF(0xE4);
					paramF(0xCC) = paramF(0xE8);
					node->_86B4B0(0x22);
					paramW(0x104) = 0;
					node->_86B4B0(0x20);
					paramW(0xFC) = 1;
				}
			}

			if (paramW(0x34) != 0 && paramW(0x58) != 0)
			{
				node->_86B4B0(0x1D);
				const float dt84 = paramF(0x84);
				paramF(0xD0) = paramF(0x12C) + paramF(0x108) * dt84 + paramF(0xA4);
				paramF(0xD4) = paramF(0x130) + dt84 * paramF(0x10C) + paramF(0xA8);
				paramF(0xD8) = paramF(0x134) + dt84 * paramF(0x110) + paramF(0xAC);
				const float dX = paramF(0xD0) - paramF(0xA4);
				const float dY = paramF(0xD4) - paramF(0xA8);
				const float dZ = paramF(0xD8) - paramF(0xAC);
				localF(0x8C) = dX;
				localF(0x90) = dY;
				localF(0x94) = dZ;
				node->_86B4B0(0x1D);
				paramF(0xD0) = paramF(0xA4);
				paramF(0xD4) = paramF(0xA8);
				paramF(0xD8) = paramF(0xAC);
				bufD0[0] = paramF(0xA4); bufD0[1] = paramF(0xA8);
				bufD0[2] = paramF(0xAC); bufD0[3] = 0.0f;
				if (parent)
					parent->SetPos(Vector4f(bufD0[0], bufD0[1], bufD0[2], bufD0[3]));
				node->_86B4B0(0x61);
				paramF(0x2A4) = bufD0[0];
				paramW(0x2A8) = paramW(0xA8);
				paramW(0x2AC) = paramW(0xAC);

				{
					int buf294[1] = {(int)paramW(0x294)};
					ScriptThread::CurrentScriptNode = node;
					Helper_58ABA0(thread, buf294);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;

				int probeBuf[2];
				probeBuf[0] = CommonScriptNode && CommonScriptNode->m_Parameters
					? (int)CommonScriptNode->m_Parameters[0xBC / sizeof(uint32_t)] : 0;
				probeBuf[1] = (int)paramW(0x1F0);
				if (parent)
					parent->ResolveObjectUsingProbe(probeBuf);
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				probeBuf[0] = CommonScriptNode && CommonScriptNode->m_Parameters
					? (int)CommonScriptNode->m_Parameters[0xBC / sizeof(uint32_t)] : 0;
				if (parent)
					parent->SetContactFilter(probeBuf);
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				if (parent)
					parent->Contacts(probeBuf);
				if (probeBuf[0] > 0)
				{
					node->_86B4B0(0x1D);
					bufD0[0] = paramF(0xD0) - localF(0x8C);
					bufD0[1] = paramF(0xD4) - localF(0x90);
					bufD0[2] = paramF(0xD8) - localF(0x94);
					bufD0[3] = 0.0f;
					node->_86B4B0(0x1A);
					paramF(0xA4) = paramF(0xD0);
					paramF(0xA8) = paramF(0xD4);
					paramF(0xAC) = paramF(0xD8);
					{
						Vector4f convOut;
						Node* node2A0 = ParamNode(node, 0x2A0);
						if (node2A0)
							node2A0->ConvertFromWorldSpace(convOut,
								Vector4f(paramF(0xD0), paramF(0xD4), paramF(0xD8), 0.0f));
						bufD0[0] = convOut.x; bufD0[1] = convOut.y;
						bufD0[2] = convOut.z; bufD0[3] = 0.0f;
					}
					if (parent)
						parent->SetPos(Vector4f(bufD0[0], bufD0[1], bufD0[2], bufD0[3]));
					if (thread->HasCallStackRef())
						goto EPILOGUE;
					node->_86B4B0(0x61);
					paramW(0x2A4) = paramW(0xD0);
					paramW(0x2A8) = paramW(0xD4);
					paramW(0x2AC) = paramW(0xD8);
				}
			}
			{
				int flagBuf[1] = {0};
				ScriptThread::CurrentScriptNode = node;
				Helper_57DBD0(thread, flagBuf);
			}
			if (thread->HasCallStackRef())
				goto EPILOGUE;
		}

		if (mode == 0 || mode == 2)
		{
			node->TriggerGlobalScript(0x31E, nullptr);
			if (thread->HasCallStackRef())
				goto EPILOGUE;
			node->_86B4B0(0x76);
			paramW(0x32C) = 0;
			node->_86B4B0(0x80);
			paramW(0x364) = 0;
			node->_86B4B0(0x7E);
			paramW(0x35C) = 0;
			node->_86B4B0(0x73);
			paramW(0x318) = 0;
			node->_86B4B0(0x3E);
			paramF(0x1FC) = 100.0f;
			node->_86B4B0(0x12);
			paramW(0x84) = (paramW(0x88) == 1) ? 0x3DA3D70Au : 0x3D23D70Au;

			if (mode == 2)
			{
				node->_86B4B0(0x49);
				paramF(0x23C) = paramF(0x2A4);
				paramF(0x240) = paramF(0x2A8);
				paramF(0x244) = paramF(0x2AC);
				bufD0[0] = paramF(0x23C);
				bufD0[1] = paramF(0x240);
				bufD0[2] = paramF(0x244);
				bufD0[3] = 0.0f;
				paramF(0x240) = bufD0[1] + 1.233651f;
				const float s0 = bufD0[0], s1 = paramF(0x240), s2 = bufD0[2];
				node->_86B4B0(0x49);
				paramF(0x23C) = s0;
				paramF(0x240) = s1;
				paramF(0x244) = s2;
				goto LAB_5977FB;
			}
			else if (mode == 0 && paramW(0x248) == 0)
			{
				Vector4f wpos;
				Node* parent50 = ParamNode(parent, 0x50);
				if (parent50)
					parent50->GetWorldPos(wpos);
				bufB0[0] = wpos.x; bufB0[1] = wpos.y; bufB0[2] = wpos.z;
				node->_86B4B0(0x49);
				paramF(0x23C) = wpos.x;
				paramF(0x240) = wpos.y;
				paramF(0x244) = wpos.z;
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					Node* animNode = nullptr;
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						animNode = static_cast<AnimLayer*>(n29c)->GetTargetAnimNode();
					if (animNode)
						animNode->TriggerScript(0x46, 0x61, (const uint8_t*)bufD0);
				}
				paramF(0x240) = paramF(0x240) - (nodeParamF(parent, 0x10C) + bufD0[1]);
				{
					const float s0 = paramF(0x23C), s1 = paramF(0x240), s2 = paramF(0x244);
					node->_86B4B0(0x49);
					paramF(0x23C) = s0;
					paramF(0x240) = s1;
					paramF(0x244) = s2;
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					const float w10c = nodeParamF(parent, 0x10C);
					node->_86B4B0(0x39);
					setNodeParamF(parent, 0x110, w10c);
				}
				goto LAB_5977FB;
			}

		LAB_5977FB:
			if ((int)paramW(0x294) == 1 || (int)paramW(0x294) == 3)
			{
				{
					int flagBuf[1] = {1};
					ScriptThread::CurrentScriptNode = node;
					Helper_57DBD0(thread, flagBuf);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				uint32_t pollWord = 0;
				PollWord_869E80(ParamNode(CacheScriptNode, 0x398), 0, pollWord);
				int flagBuf2[1] = {1};
				ScriptThread::CurrentScriptNode = node;
				Helper_578980(thread, flagBuf2);
				if ((int)pollWord > 1 && flagBuf2[0] == 0)
				{
					float v618 = 0.0f, v619 = 0.0f;
					Node* parent58 = ParamNode(parent, 0x58);
					if (parent58)
					{
						parent58->GetScriptEntityPropertyValue(0x618, (uint8_t*)&v618);
						parent58->GetScriptEntityPropertyValue(0x619, (uint8_t*)&v619);
					}
					float ratio = v618 / v619;
					localF(0x98) = ratio;
					if (ratio > 0.75f)
					{
						if (ratio > 2.0f)
							localF(0x98) = 2.0f;
						float upVec[4];
						getUpVec(upVec);
						float zeroVec[4] = {0.0f, 0.0f, 0.0f, 0.0f};
						if (tBuiltin)
							tBuiltin->GetZeroVector(*reinterpret_cast<Vector4f*>(zeroVec));
						const float scaled = (localF(0x98) - 0.75f) * 4.0f;
						int sendBuf[13] = {
							(int)paramW(0x23C), (int)paramW(0x240), (int)paramW(0x244),
							bitsOf(upVec[0]), bitsOf(upVec[1]), bitsOf(upVec[2]),
							bitsOf(zeroVec[0]), bitsOf(zeroVec[1]), bitsOf(zeroVec[2]),
							bitsOf(scaled), 5, (int)paramW(0x1F0), 0
						};
						SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x58), -6, sendBuf);
						if (thread->HasCallStackRef())
							goto EPILOGUE;
					}
				}

				Vector4f wpos20c;
				{
					Node* moveNode = ParamNode(node, 0x20C);
					if (moveNode)
						moveNode->GetWorldPos(wpos20c);
				}
				bufB0[0] = wpos20c.x; bufB0[1] = wpos20c.y; bufB0[2] = wpos20c.z;
				bufA0[0] = wpos20c.x; bufA0[1] = wpos20c.y; bufA0[2] = wpos20c.z;
				bufD0[0] = wpos20c.x; bufD0[1] = wpos20c.y; bufD0[2] = wpos20c.z; bufD0[3] = 0.0f;
				localF(0x9C) = wpos20c.y;
				if (thread->HasCallStackRef())
					goto EPILOGUE;

				bufD0[0] = paramF(0xA4); bufD0[1] = paramF(0xA8);
				bufD0[2] = paramF(0xAC); bufD0[3] = 0.0f;
				buf7C[0] = paramF(0x23C); buf7C[1] = paramF(0x240);
				buf7C[2] = paramF(0x244); buf7C[3] = 0.0f;
				localF(0xAC) = (bufD0[1] - buf7C[1]) - nodeParamF(parent, 0x10C);
				localF(0xB0) = 0.0f;
				if (mode == 0)
				{
					const float dcQ[4] = {paramF(0xDC), paramF(0xE0), paramF(0xE4), paramF(0xE8)};
					float res[4];
					rotateUpByQuat(dcQ, res);
					localF(0xB0) = (res[1] < 0.999f) ? 1.0f : 0.0f;
					bufD0[0] = res[0]; bufD0[1] = res[1]; bufD0[2] = res[2]; bufD0[3] = res[3];
				}

				if (localF(0xB0) == 0.0f)
				{
					bufD0[0] = paramF(0x23C); bufD0[1] = paramF(0x240);
					bufD0[2] = paramF(0x244); bufD0[3] = 0.0f;
					paramF(0xA8) = bufD0[1];
					{
						const float s0 = paramF(0xA4), s1 = paramF(0xA8), s2 = paramF(0xAC);
						node->_86B4B0(0x1A);
						paramF(0xA4) = s0; paramF(0xA8) = s1; paramF(0xAC) = s2;
					}
					bufD0[0] = paramF(0x23C); bufD0[1] = paramF(0x240);
					bufD0[2] = paramF(0x244); bufD0[3] = 0.0f;
					paramF(0xD4) = bufD0[1];
					{
						const float s0 = paramF(0xD0), s1 = paramF(0xD4), s2 = paramF(0xD8);
						node->_86B4B0(0x1D);
						paramF(0xD0) = s0; paramF(0xD4) = s1; paramF(0xD8) = s2;
					}
					paramW(0x10C) = 0;
					{
						const float s0 = paramF(0x108), s1 = paramF(0x10C), s2 = paramF(0x110);
						node->_86B4B0(0x23);
						paramF(0x108) = s0; paramF(0x10C) = s1; paramF(0x110) = s2;
					}
				}
				else
				{
					node->_86B4B0(0x1A);
					paramF(0xA4) = paramF(0x23C);
					paramF(0xA8) = paramF(0x240);
					paramF(0xAC) = paramF(0x244);
					node->_86B4B0(0x1D);
					paramF(0xD0) = paramF(0x23C);
					paramF(0xD4) = paramF(0x240);
					paramF(0xD8) = paramF(0x244);
					paramW(0x10C) = 0;
					{
						const float s0 = paramF(0x108), s1 = paramF(0x10C), s2 = paramF(0x110);
						node->_86B4B0(0x23);
						paramF(0x108) = s0; paramF(0x10C) = s1; paramF(0x110) = s2;
					}
				}

				{
					Vector4f convOut;
					Node* node2A0 = ParamNode(node, 0x2A0);
					if (node2A0)
						node2A0->ConvertFromWorldSpace(convOut,
							Vector4f(paramF(0xD0), paramF(0xD4), paramF(0xD8), 0.0f));
					bufD0[0] = convOut.x; bufD0[1] = convOut.y;
					bufD0[2] = convOut.z; bufD0[3] = 0.0f;
				}
				if (parent)
					parent->SetPos(Vector4f(bufD0[0], bufD0[1], bufD0[2], bufD0[3]));
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				node->_86B4B0(0x61);
				paramW(0x2A4) = paramW(0xD0);
				paramW(0x2A8) = paramW(0xD4);
				paramW(0x2AC) = paramW(0xD8);

				{
					Node* parent50 = ParamNode(parent, 0x50);
					Vector4f tpos;
					if (parent50)
						parent50->GetPos(tpos);
					buf64[0] = tpos.x; buf64[1] = tpos.y; buf64[2] = tpos.z; buf64[3] = tpos.a;
					if (parent50)
						parent50->GetPos(tpos);
					bufD0[0] = tpos.x;
					bufD0[1] = localF(0xAC) + wpos20c.y;
					bufD0[2] = tpos.z;
					bufD0[3] = 0.0f;
					if (parent50)
						parent50->SetPos(Vector4f(bufD0[0], bufD0[1], bufD0[2], bufD0[3]));
				}
				{
					Node* animNode = nullptr;
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						animNode = static_cast<AnimLayer*>(n29c)->GetTargetAnimNode();
					if (animNode)
						animNode->TriggerScript(0x46, 0x61, (const uint8_t*)bufD0);
				}

				localF(0xB4) = bufD0[1];
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					const float f12 = bufD0[1] - localF(0xAC);
					localF(0xB8) = f12;
					if (f12 >= 0.25f || f12 <= -0.25f)
						localF(0xA4) = (f12 >= 0.0f) ? (bufD0[1] - 0.25f) : (bufD0[1] + 0.25f);
					else
						localF(0xA4) = localF(0xAC);
				}
				{
					float vecA0[3] = {localF(0xA0), localF(0xA4), localF(0xA8)};
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						n29c->_86A250(0x5B, vecA0);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					int zeroBuf[1] = {0};
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						n29c->_86A250(0x56, zeroBuf);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					int oneBuf[1] = {1};
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						n29c->_86A250(0x55, oneBuf);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					int oneBuf[1] = {1};
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						n29c->_86A250(0x57, oneBuf);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						n29c->_86A250(0x5D, nullptr);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;

				if (parent)
					parent->_86B4B0(0x2A);
				setNodeParamW(parent, 0xB8, 1);
				node->_86B4B0(0x24);
				paramW(0x114) = paramW(0x108);
				paramW(0x118) = paramW(0x10C);
				paramW(0x11C) = paramW(0x110);
				if ((int)paramW(0x294) == 1)
				{
					node->_86B4B0(0x54);
					paramW(0x270) = 0;
				}
				node->_86B4B0(0x1D);
				paramF(0xD0) = paramF(0xA4);
				paramF(0xD4) = paramF(0xA8);
				paramF(0xD8) = paramF(0xAC);
				node->_86B4B0(0x1A);
				{
					const float dt84 = paramF(0x84);
					bufD0[0] = paramF(0xA4) - paramF(0x108) * dt84;
					bufD0[1] = paramF(0xA8) - paramF(0x10C) * dt84;
					bufD0[2] = paramF(0xAC) - paramF(0x110) * dt84;
					bufD0[3] = 0.0f;
				}
				node->_86B4B0(0x2B);
				setNodeParamF(parent, 0xBC, paramF(0xA4));
				setNodeParamF(parent, 0xC0, paramF(0xA8));
				setNodeParamF(parent, 0xC4, paramF(0xAC));
				{
					int trigBuf[8] = {
						(int)paramW(0xD0), (int)paramW(0xD4), (int)paramW(0xD8),
						(int)paramW(0xDC), (int)paramW(0xE0), (int)paramW(0xE4),
						(int)paramW(0xE8), 1
					};
					node->TriggerGlobalScript(0x5B7, trigBuf);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				node->_86B4B0(0x5D);
				paramW(0x294) = 0;
				ScriptThread::CurrentScriptNode = node;
				Helper_576730(thread, 0);
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				node->_86B4B0(1);
				{
					int buf294[1] = {(int)paramW(0x294)};
					ScriptThread::CurrentScriptNode = node;
					Helper_58ABA0(thread, buf294);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;

				if (paramW(0x7C) == 0)
				{
					int probeBuf[2];
					probeBuf[0] = CommonScriptNode && CommonScriptNode->m_Parameters
						? (int)CommonScriptNode->m_Parameters[0xBC / sizeof(uint32_t)] : 0;
					probeBuf[1] = (int)paramW(0x1F0);
					if (parent)
						parent->ResolveObjectUsingProbe(probeBuf);
					if (thread->HasCallStackRef())
						goto EPILOGUE;
					probeBuf[0] = CommonScriptNode && CommonScriptNode->m_Parameters
						? (int)CommonScriptNode->m_Parameters[0xBC / sizeof(uint32_t)] : 0;
					if (parent)
						parent->SetContactFilter(probeBuf);
					if (thread->HasCallStackRef())
						goto EPILOGUE;
					if (parent)
						parent->Contacts(probeBuf);
					if (probeBuf[0] < 1)
					{
						localW(0xBC) = 2;
					}
					else
					{
						Vector4f wpos;
						Node* moveNode = ParamNode(node, 0x20C);
						if (moveNode)
							moveNode->GetWorldPos(wpos);
						bufB0[0] = wpos.x; bufB0[1] = wpos.y; bufB0[2] = wpos.z;
						node->_86B4B0(2);
						float f12 = (0.9f - (localF(0x9C) - wpos.y)) + 0.05f;
						paramF(0x2C) = f12;
						if (thread->HasCallStackRef())
							goto EPILOGUE;
						if (f12 > 0.5f)
						{
							node->_86B4B0(2);
							paramW(0x2C) = 0x3F000000u;
						}
						if (paramF(0x2C) <= 0.0f && paramF(0x2C) != 0.0f)
						{
							node->_86B4B0(2);
							paramW(0x2C) = 0;
						}
						{
							int buf294[1] = {(int)paramW(0x294)};
							ScriptThread::CurrentScriptNode = node;
							Helper_58ABA0(thread, buf294);
						}
						if (thread->HasCallStackRef())
							goto EPILOGUE;
						localW(0xBC) = 2;
					}
				}
				if (parent)
					parent->CommitCollision();
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					int flagBuf[1] = {0};
					ScriptThread::CurrentScriptNode = node;
					Helper_57DBD0(thread, flagBuf);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
			}

			node->_86B4B0(0x5D);
			paramW(0x294) = (uint32_t)mode;
			if (mode == 0)
			{
				node->_86B4B0(0x5E);
				paramW(0x298) = 1;
			}
			else
			{
				node->_86B4B0(0x5E);
				paramW(0x298) = 0;
				node->_86B4B0(1);
				paramW(0x28) = 1;
				node->_86B4B0(2);
				paramW(0x2C) = 0;
			}
			goto FINAL_576510;
		}
		else if (mode == 3)
		{
			node->_86B4B0(0x76);
			paramW(0x32C) = 0;
			node->_86B4B0(0x7E);
			paramW(0x35C) = 0;
			node->_86B4B0(0x3E);
			paramF(0x1FC) = 100.0f;
			node->_86B4B0(0x73);
			paramW(0x318) = 0;
			if (mode != (int)paramW(0x294))
			{
				if (paramW(0x154) != 0)
				{
					node->_86B4B0(0x2A);
					paramW(0x144) = 0;
					node->_86B4B0(0x33);
					paramW(0x1AC) = 0;
					node->_86B4B0(0x29);
					paramW(0x140) = 0;
				}
				{
					int parentWord = (int)(uintptr_t)parent;
					SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x54), -6, &parentWord);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					Node* parent7C = ParamNode(parent, 0x7C);
					Node* parent50 = ParamNode(parent, 0x50);
					Vector4f v;
					if (parent7C)
						parent7C->GetPos(v);
					bufD0[0] = v.x; bufD0[1] = v.y; bufD0[2] = v.z; bufD0[3] = v.a;
					buf7C[0] = v.x; buf7C[1] = v.y; buf7C[2] = v.z; buf7C[3] = v.a;
					localF(0xF4) = v.y;
					if (parent)
						parent->GetPos(v);
					bufD0[0] = v.x; bufD0[1] = v.y; bufD0[2] = v.z; bufD0[3] = v.a;
					buf7C[0] = v.x; buf7C[1] = v.y; buf7C[2] = v.z; buf7C[3] = v.a;
					bufA0[1] = v.y + localF(0xF4);
					if (parent)
						parent->GetPos(v);
					bufD0[0] = v.x; bufD0[1] = v.y; bufD0[2] = v.z; bufD0[3] = v.a;
					if (parent)
						parent->SetPos(Vector4f(bufD0[0], bufD0[1], bufD0[2], bufD0[3]));
					buf7C[0] = bufD0[0]; buf7C[1] = bufD0[1]; buf7C[2] = bufD0[2]; buf7C[3] = bufD0[3];
					paramF(0x2A8) = bufD0[1] + localF(0xF4);
					node->_86B4B0(0x61);
					paramF(0x2A4) = paramF(0x2A4);
					paramF(0x2A8) = paramF(0x2A8);
					paramF(0x2AC) = paramF(0x2AC);
					if (parent50)
						parent50->GetPos(v);
					bufD0[0] = v.x; bufD0[1] = v.y; bufD0[2] = v.z; bufD0[3] = v.a;
					if (parent50)
						parent50->SetPos(Vector4f(bufD0[0], bufD0[1], bufD0[2], bufD0[3]));
					if (parent7C)
						parent7C->GetPos(v);
					bufD0[0] = v.x; bufD0[1] = v.y; bufD0[2] = v.z; bufD0[3] = v.a;
					if (parent7C)
						parent7C->SetPos(Vector4f(bufD0[0], bufD0[1], bufD0[2], bufD0[3]));
				}
				node->_86B4B0(2);
				paramW(0x2C) = 0;
				{
					int zeroBuf[1] = {0};
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						n29c->_86A250(0x56, zeroBuf);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					int zeroBuf[1] = {0};
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						n29c->_86A250(0x55, zeroBuf);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				node->_86B4B0(0x5D);
				paramW(0x294) = 3;
				node->_86B4B0(0x5E);
				paramW(0x298) = 0;
				node->_86B4B0(4);
				paramW(0x34) = 0;
				node->_86B4B0(0x43);
				paramW(0x210) = paramW(0x214);
				ScriptThread::CurrentScriptNode = node;
				Helper_576730(thread, 0);
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					const float dcQ[4] = {paramF(0xDC), paramF(0xE0), paramF(0xE4), paramF(0xE8)};
					float res[4];
					rotateUpByQuat(dcQ, res);
					buf64[0] = res[0]; buf64[1] = res[1]; buf64[2] = res[2]; buf64[3] = res[3];
					if (res[1] < 0.999f)
					{
						float inVec[4] = {0.0f, 0.0f, 0.0f, 0.0f};
						if (tBuiltin)
							tBuiltin->GetInVector(*reinterpret_cast<Vector4f*>(inVec));
						int convBuf[6] = {0, 0, 0, bitsOf(inVec[0]), bitsOf(inVec[1]), bitsOf(inVec[2])};
						if (parent)
							parent->ConvertDirectionToWorldSpace(convBuf);
						localF(0x10) = *(float*)&convBuf[0];
						localF(0x14) = *(float*)&convBuf[1];
						localF(0x18) = *(float*)&convBuf[2];
						if (thread->HasCallStackRef())
							goto EPILOGUE;
						localF(0x14) = 0.0f;
						buf7C[0] = res[0]; buf7C[1] = res[1]; buf7C[2] = res[2]; buf7C[3] = res[3];
						float upVec[4];
						getUpVec(upVec);
						node->_86B4B0(0x1E);
						{
							float q1[4];
							quatFromUp(upVec, q1);
							for (int i = 0; i < 4; ++i)
								paramW(0xEC + i * 4) = (uint32_t)bitsOf(q1[i]);
						}
						node->_86B4B0(0x1E);
						{
							float q2[4];
							quatFromZ(upVec, q2);
							for (int i = 0; i < 4; ++i)
								paramW(0xDC + i * 4) = (uint32_t)bitsOf(q2[i]);
						}
						node->_86B4B0(0x20);
						paramW(0xFC) = 0;
						node->_86B4B0(0x1B);
						paramW(0xB0) = paramW(0xDC);
						paramW(0xB4) = paramW(0xE0);
						paramW(0xB8) = paramW(0xE4);
						paramW(0xBC) = paramW(0xE8);
						{
							float dcQ2[4] = {paramF(0xDC), paramF(0xE0), paramF(0xE4), paramF(0xE8)};
							if (parent)
								parent->SetOrient(*reinterpret_cast<Orientation*>(dcQ2));
							float parentQ[4] = {0.0f, 0.0f, 0.0f, 0.0f};
							if (parent)
								parent->GetOrient(*reinterpret_cast<Orientation*>(parentQ));
							Node* n29c = ParamNode(node, 0x29C);
							if (n29c)
							{
								auto* motion = static_cast<MotionLayer*>(n29c);
								motion->SetWorldStartOrient(*reinterpret_cast<Orientation*>(parentQ));
								float wsQ[4] = {0.0f, 0.0f, 0.0f, 0.0f};
								motion->GetWorldStartOrient(*reinterpret_cast<Orientation*>(wsQ));
								motion->SetWorldEndOrient(*reinterpret_cast<Orientation*>(wsQ));
							}
						}
					}
				}
			}
			{
				int buf294[1] = {(int)paramW(0x294)};
				ScriptThread::CurrentScriptNode = node;
				Helper_58ABA0(thread, buf294);
			}
			goto EPILOGUE;
		}
		else if (mode == 1)
		{
			localF(0xC0) = paramF(0x28);
			SendScript(ParamNode(parent, 0x48), -28, nullptr);
			if (thread->HasCallStackRef())
				goto EPILOGUE;
			node->_86B4B0(1);
			paramF(0x28) = localF(0xC0);
			if (paramW(0x32C) != 0)
			{
				node->_86B4B0(1);
				paramW(0x28) = 0;
			}
			node->_86B4B0(100);
			paramW(0x2B8) = 0;
			localW(0xC4) = 0;
			if (paramW(0x88) == 1)
			{
				node->_86B4B0(0x12);
				paramW(0x84) = 0x3D23D70Au;
			}

			if ((int)paramW(0x294) == 1)
			{
				float zeroVec[4] = {0.0f, 0.0f, 0.0f, 0.0f};
				if (tBuiltin)
					tBuiltin->GetZeroVector(*reinterpret_cast<Vector4f*>(zeroVec));
				localF(0xCC) = zeroVec[0];
				localF(0xD0) = zeroVec[1];
				localF(0xD4) = zeroVec[2];
				{
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						n29c->_86A250(0x5C, bufB0);
				}
				if (tBuiltin)
					tBuiltin->GetZeroVector(*reinterpret_cast<Vector4f*>(zeroVec));
				localF(0xCC) = zeroVec[0];
				localF(0xD0) = zeroVec[1];
				localF(0xD4) = zeroVec[2];
				{
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						n29c->_86A250(0x5B, bufB0);
				}
				{
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						n29c->_86A250(0x5D, nullptr);
				}
			}
			else
			{
				{
					int flagBuf[1] = {1};
					ScriptThread::CurrentScriptNode = node;
					Helper_57DBD0(thread, flagBuf);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					Vector4f wpos;
					Node* moveNode = ParamNode(node, 0x20C);
					if (moveNode)
						moveNode->GetWorldPos(wpos);
					bufB0[0] = wpos.x; bufB0[1] = wpos.y; bufB0[2] = wpos.z;
					bufA0[0] = wpos.x; bufA0[1] = wpos.y; bufA0[2] = wpos.z;
					bufD0[0] = wpos.x; bufD0[1] = wpos.y; bufD0[2] = wpos.z; bufD0[3] = 0.0f;
					{
						Node* moveNode2 = ParamNode(node, 0x20C);
						const float extr = moveNode2
							? *(const float*)((const char*)moveNode2 + 0x58) : 0.0f;
						localF(0x9C) = extr + wpos.y + paramF(0x2C);
					}
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				node->_86B4B0(2);
				paramW(0x2C) = 0;
				node->_86B4B0(0x56);
				paramW(0x278) = 0;
				node->_86B4B0(0x55);
				bufD0[0] = paramF(0x2A4); bufD0[1] = paramF(0x2A8);
				bufD0[2] = paramF(0x2AC); bufD0[3] = 0.0f;
				paramF(0x274) = bufD0[1];
				localW(0xC8) = 0;
				{
					float zeroVec[4] = {0.0f, 0.0f, 0.0f, 0.0f};
					if (tBuiltin)
						tBuiltin->GetZeroVector(*reinterpret_cast<Vector4f*>(zeroVec));
					localF(0xCC) = zeroVec[0];
					localF(0xD0) = zeroVec[1];
					localF(0xD4) = zeroVec[2];
				}
				{
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						n29c->_86A250(0x5D, nullptr);
				}

				if ((int)paramW(0x294) != 3)
				{
					Vector4f v;
					{
						Node* parent50 = ParamNode(parent, 0x50);
						if (parent50)
							parent50->GetPos(v);
						bufD0[0] = v.x; bufD0[1] = v.y; bufD0[2] = v.z; bufD0[3] = v.a;
						localF(0xD8) = bufA0[0];
						localF(0xDC) = bufA0[1];
						localF(0xE0) = bufA0[2];
						localF(0xB4) = localF(0xDC);
						localF(0xC8) = 0.0f;
					}
					{
						float zeroVec[4] = {0.0f, 0.0f, 0.0f, 0.0f};
						if (tBuiltin)
							tBuiltin->GetZeroVector(*reinterpret_cast<Vector4f*>(zeroVec));
						bufD0[0] = zeroVec[0]; bufD0[1] = zeroVec[1];
						bufD0[2] = zeroVec[2]; bufD0[3] = zeroVec[3];
						localF(0xCC) = zeroVec[0];
						localF(0xD0) = zeroVec[1];
						localF(0xD4) = zeroVec[2];
					}
					{
						Node* blendNode = nullptr;
						Node* n29c = ParamNode(node, 0x29C);
						if (n29c)
							blendNode = static_cast<AnimLayer*>(n29c)->GetBlendOutAnimNode();
						if (blendNode)
						{
							Node* blendNode2 = nullptr;
							if (n29c)
								blendNode2 = static_cast<AnimLayer*>(n29c)->GetBlendOutAnimNode();
							float trigBuf[4] = {buf7C[0], buf7C[1], buf7C[2], 1.0f};
							if (blendNode2)
								blendNode2->TriggerScript(0x46, 0x61, (const uint8_t*)trigBuf);
							buf64[0] = buf7C[0]; buf64[1] = buf7C[1]; buf64[2] = buf7C[2];
							localF(0xCC) = buf7C[0] - localF(0xD8);
							localF(0xD0) = buf7C[1] - localF(0xDC);
							localF(0xD4) = buf7C[2] - localF(0xE0);
							if (thread->HasCallStackRef())
								goto EPILOGUE;
						}
					}
					node->_86B4B0(0x1A);
					paramF(0xA4) = paramF(0x2A4);
					paramF(0xA8) = paramF(0x2A8);
					paramF(0xAC) = paramF(0x2AC);
					bufD0[0] = paramF(0xA4); bufD0[1] = paramF(0xA8);
					bufD0[2] = paramF(0xAC); bufD0[3] = 0.0f;
					paramF(0xA8) = bufD0[1] + localF(0xB4);
					{
						const float s0 = paramF(0xA4), s1 = paramF(0xA8), s2 = paramF(0xAC);
						node->_86B4B0(0x1A);
						paramF(0xA4) = s0; paramF(0xA8) = s1; paramF(0xAC) = s2;
					}
					bufD0[0] = paramF(0xD0); bufD0[1] = paramF(0xD4);
					bufD0[2] = paramF(0xD8); bufD0[3] = 0.0f;
					paramF(0xD4) = bufD0[1] + localF(0xB4);
					{
						const float s0 = paramF(0xD0), s1 = paramF(0xD4), s2 = paramF(0xD8);
						node->_86B4B0(0x1D);
						paramF(0xD0) = s0; paramF(0xD4) = s1; paramF(0xD8) = s2;
					}
					{
						Node* moveNode = ParamNode(node, 0x20C);
						if (moveNode)
							moveNode->GetPos(v);
						bufD0[0] = v.x; bufD0[1] = v.y; bufD0[2] = v.z; bufD0[3] = v.a;
						buf64[0] = v.x; buf64[1] = v.y; buf64[2] = v.z; buf64[3] = v.a;
						if (moveNode)
							moveNode->GetPos(v);
						bufD0[0] = v.x; bufD0[1] = v.y; bufD0[2] = v.z; bufD0[3] = v.a;
						buf64[0] = v.x; buf64[1] = v.y; buf64[2] = v.z; buf64[3] = v.a;
					}
					{
						const float ccy = bufB0[1] - localF(0xB4);
						bufD0[0] = buf64[0];
						bufD0[1] = ccy;
						bufD0[2] = buf64[2];
						bufD0[3] = 0.0f;
						Node* moveNode = ParamNode(node, 0x20C);
						if (moveNode)
							moveNode->SetPos(Vector4f(bufD0[0], bufD0[1], bufD0[2], bufD0[3]));
						paramF(0x218) = bufD0[0];
						paramF(0x21C) = bufD0[1];
						paramF(0x220) = bufD0[2];
						paramF(0x224) = 0.0f;
						paramF(0x21C) = ccy - localF(0xB4);
						{
							const float s0 = paramF(0x218), s1 = paramF(0x21C), s2 = paramF(0x220);
							node->_86B4B0(0x45);
							paramF(0x218) = s0; paramF(0x21C) = s1; paramF(0x220) = s2;
						}
					}
					localF(0xE4) = paramF(0x2A4);
					localF(0xE8) = paramF(0x2A8);
					localF(0xEC) = paramF(0x2AC);
					localF(0xE8) = bufD0[1] + localF(0xB4);
					{
						Vector4f convOut;
						Node* node2A0 = ParamNode(node, 0x2A0);
						if (node2A0)
							node2A0->ConvertFromWorldSpace(convOut,
								Vector4f(localF(0xE4), localF(0xE8), localF(0xEC), 0.0f));
						localF(0xE4) = convOut.x;
						localF(0xE8) = convOut.y;
						localF(0xEC) = convOut.z;
					}
					bufD0[0] = localF(0xE4); bufD0[1] = localF(0xE8);
					bufD0[2] = localF(0xEC); bufD0[3] = 0.0f;
					{
						Node* parent50 = ParamNode(parent, 0x50);
						if (parent50)
							parent50->SetPos(Vector4f(bufD0[0], bufD0[1], bufD0[2], bufD0[3]));
					}
					if (thread->HasCallStackRef())
						goto EPILOGUE;
					node->_86B4B0(0x61);
					paramW(0x2A4) = localW(0xE4);
					paramW(0x2A8) = localW(0xE8);
					paramW(0x2AC) = localW(0xEC);
					{
						Node* parent50 = ParamNode(parent, 0x50);
						if (parent50)
							parent50->GetPos(v);
						buf64[0] = v.x; buf64[1] = v.y; buf64[2] = v.z; buf64[3] = v.a;
						if (parent50)
							parent50->GetPos(v);
						buf64[0] = v.x; buf64[1] = v.y; buf64[2] = v.z; buf64[3] = v.a;
						bufD0[0] = buf64[0];
						bufD0[1] = bufB0[1] - localF(0xB4);
						bufD0[2] = buf64[2];
						bufD0[3] = 0.0f;
						if (parent50)
							parent50->SetPos(Vector4f(bufD0[0], bufD0[1], bufD0[2], bufD0[3]));
					}
					{
						Node* parent7C = ParamNode(parent, 0x7C);
						if (parent7C)
							parent7C->GetPos(v);
						buf64[0] = v.x; buf64[1] = v.y; buf64[2] = v.z; buf64[3] = v.a;
						if (parent7C)
							parent7C->GetPos(v);
						buf64[0] = v.x; buf64[1] = v.y; buf64[2] = v.z; buf64[3] = v.a;
						bufD0[0] = buf64[0];
						bufD0[1] = bufB0[1] - localF(0xB4);
						bufD0[2] = buf64[2];
						bufD0[3] = 0.0f;
						if (parent7C)
							parent7C->SetPos(Vector4f(bufD0[0], bufD0[1], bufD0[2], bufD0[3]));
					}
					node->_86B4B0(0x1D);
					paramF(0xD0) = paramF(0xA4);
					paramF(0xD4) = paramF(0xA8);
					paramF(0xD8) = paramF(0xAC);
					node->_86B4B0(0x1A);
					paramF(0x108) = bufD0[0];
					paramF(0x10C) = bufD0[1];
					paramF(0x110) = bufD0[2];
					paramF(0x114) = 0.0f;
					paramF(0xA4) = bufD0[0];
					paramF(0xA8) = bufD0[1];
					paramF(0xAC) = bufD0[2];
					{
						const float dt84 = paramF(0x84);
						const float nx = bufD0[0] - bufD0[0] * dt84;
						const float ny = bufD0[1] - bufD0[1] * dt84;
						const float nz = bufD0[2] - bufD0[2] * dt84;
						paramF(0xA4) = nx;
						paramF(0xA8) = ny;
						paramF(0xAC) = nz;
					}
				}
				bufD0[0] = 0.0f; bufD0[1] = 0.0f; bufD0[2] = 0.0f; bufD0[3] = 0.0f;
				localF(0xCC) = 0.0f;
				localF(0xD0) = 0.0f;
				localF(0xD4) = 0.0f;
				bufB0[0] = localF(0xA0);
				bufB0[1] = localF(0xA4);
				bufB0[2] = localF(0xA8);
				{
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						n29c->_86A250(0x5C, bufB0);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					int oneBuf[1] = {1};
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						n29c->_86A250(0x56, oneBuf);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					int zeroBuf[1] = {0};
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						n29c->_86A250(0x58, zeroBuf);
				}
				localF(0xA4) = -localF(0xC8);
				{
					const float s0 = localF(0xA0), s1 = localF(0xA4), s2 = localF(0xA8);
					bufB0[0] = s0; bufB0[1] = s1; bufB0[2] = s2;
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						n29c->_86A250(0x5B, bufB0);
					localF(0xA0) = s0; localF(0xA4) = s1; localF(0xA8) = s2;
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					int oneBuf[1] = {1};
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						n29c->_86A250(0x55, oneBuf);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					int zeroBuf[1] = {0};
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						n29c->_86A250(0x57, zeroBuf);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					Node* n29c = ParamNode(node, 0x29C);
					if (n29c)
						n29c->_86A250(0x5D, nullptr);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;

				if (parent)
					parent->_86B4B0(0x2A);
				setNodeParamW(parent, 0xB8, 1);
				if (parent && parent->m_Parameters)
				{
					parent->_86B4B0(0x29);
					*reinterpret_cast<float*>(&parent->m_Parameters[0xB4 / sizeof(uint32_t)]) += Scene::TimePassed;
				}
				node->_86B4B0(0x5D);
				paramW(0x294) = 1;
				ScriptThread::CurrentScriptNode = node;
				Helper_576730(thread, 0);
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					int buf294[1] = {(int)paramW(0x294)};
					ScriptThread::CurrentScriptNode = node;
					Helper_58ABA0(thread, buf294);
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;

				{
					int probeBuf[2];
					probeBuf[0] = CommonScriptNode && CommonScriptNode->m_Parameters
						? (int)CommonScriptNode->m_Parameters[0xBC / sizeof(uint32_t)] : 0;
					probeBuf[1] = (int)paramW(0x1F0);
					if (parent)
						parent->ResolveObjectUsingProbe(probeBuf);
					if (thread->HasCallStackRef())
						goto EPILOGUE;
					probeBuf[0] = CommonScriptNode && CommonScriptNode->m_Parameters
						? (int)CommonScriptNode->m_Parameters[0xBC / sizeof(uint32_t)] : 0;
					if (parent)
						parent->SetContactFilter(probeBuf);
					if (thread->HasCallStackRef())
						goto EPILOGUE;
					if (parent)
						parent->Contacts(probeBuf);
					if (probeBuf[0] < 1)
					{
						node->_86B4B0(2);
						paramW(0x2C) = 0;
						int buf294[1] = {(int)paramW(0x294)};
						ScriptThread::CurrentScriptNode = node;
						Helper_58ABA0(thread, buf294);
					}
					else if (paramW(0x32C) == 0)
					{
						Vector4f wpos;
						Node* moveNode = ParamNode(node, 0x20C);
						if (moveNode)
							moveNode->GetWorldPos(wpos);
						float extr = 0.0f;
						if (moveNode)
							extr = *(const float*)((const char*)moveNode + 0x58);
						node->_86B4B0(2);
						float f12 = ((wpos.y + extr) - localF(0x9C)) + 0.1f;
						paramF(0x2C) = f12;
						if (thread->HasCallStackRef())
							goto EPILOGUE;
						if (f12 < 0.0f)
						{
							node->_86B4B0(2);
							paramW(0x2C) = 0;
						}
						{
							int buf294[1] = {(int)paramW(0x294)};
							ScriptThread::CurrentScriptNode = node;
							Helper_58ABA0(thread, buf294);
						}
					}
					else
					{
						localW(0xF0) = 0;
						while (true)
						{
							int countBuf[2];
							countBuf[0] = CommonScriptNode && CommonScriptNode->m_Parameters
								? (int)CommonScriptNode->m_Parameters[0xBC / sizeof(uint32_t)] : 0;
							countBuf[1] = (int)paramW(0x1F0);
							if (parent)
								parent->Contacts(countBuf);
							if (countBuf[0] - 1 < localW(0xF0))
								break;
							int nodeBuf[3] = {0, localW(0xF0), 0};
							if (parent)
								parent->GetContactNode(nodeBuf);
							if (*(const float*)&nodeBuf[0] != paramF(0x318))
							{
								paramF(0x108) = bufD0[0];
								paramF(0x10C) = bufD0[1];
								paramF(0x110) = bufD0[2];
								paramF(0x114) = 0.0f;
								buf7C[0] = bufD0[0]; buf7C[1] = bufD0[1]; buf7C[2] = bufD0[2];
								paramF(0x108) = -bufD0[0] * 0.5f;
								{
									const float s0 = paramF(0x108), s1 = paramF(0x10C), s2 = paramF(0x110);
									node->_86B4B0(0x23);
									paramF(0x108) = s0; paramF(0x10C) = s1; paramF(0x110) = s2;
								}
								buf7C[0] = bufD0[0]; buf7C[1] = bufD0[1]; buf7C[2] = bufD0[2];
								paramF(0x110) = -bufD0[2] * 0.5f;
								{
									const float s0 = paramF(0x108), s1 = paramF(0x10C), s2 = paramF(0x110);
									node->_86B4B0(0x23);
									paramF(0x108) = s0; paramF(0x10C) = s1; paramF(0x110) = s2;
								}
								if (12.0f < sqrtf(bufD0[1] * bufD0[1] + bufD0[2] * bufD0[2] + bufD0[0] * bufD0[0]))
								{
									bufD0[0] = buf7C[0]; bufD0[1] = buf7C[1];
									bufD0[2] = buf7C[2]; bufD0[3] = buf7C[3];
									{
										const float len2 = buf7C[0] * buf7C[0] + buf7C[1] * buf7C[1] + buf7C[2] * buf7C[2];
										if (len2 != 0.0f)
										{
											const float inv = 1.0f / sqrtf(bufD0[0] * bufD0[0] + bufD0[1] * bufD0[1] + bufD0[2] * bufD0[2]);
											bufD0[0] *= inv; bufD0[1] *= inv; bufD0[2] *= inv;
										}
										buf64[0] = bufD0[0]; buf64[1] = bufD0[1]; buf64[2] = bufD0[2];
									}
									node->_86B4B0(0x23);
									bufD0[0] = buf64[0] * 12.0f;
									bufD0[1] = buf64[1] * 12.0f;
									bufD0[2] = buf64[2] * 12.0f;
									bufD0[3] = 0.0f;
									paramF(0x108) = bufD0[0];
									paramF(0x10C) = bufD0[1];
									paramF(0x110) = bufD0[2];
								}
								buf7C[0] = bufD0[0]; buf7C[1] = bufD0[1];
								buf7C[2] = bufD0[2]; buf7C[3] = bufD0[3];
								if (bufD0[1] < 1.5f)
								{
									paramW(0x10C) = 0x3FC00000u;
									const float s0 = paramF(0x108), s1 = paramF(0x10C), s2 = paramF(0x110);
									node->_86B4B0(0x23);
									paramF(0x108) = s0; paramF(0x10C) = s1; paramF(0x110) = s2;
								}
								bufD0[0] = buf7C[0]; bufD0[1] = buf7C[1];
								bufD0[2] = buf7C[2]; bufD0[3] = buf7C[3];
								{
									const float len2 = bufD0[0] * bufD0[0] + bufD0[1] * bufD0[1] + bufD0[2] * bufD0[2];
									if (len2 != 0.0f)
									{
										const float inv = 1.0f / sqrtf(len2);
										bufD0[0] *= inv; bufD0[1] *= inv; bufD0[2] *= inv;
									}
								}
								node->_86B4B0(0x1A);
								paramF(0xA4) = bufB0[0] * 1.2f + bufD0[0];
								paramF(0xA8) = bufB0[1] * 1.2f + bufD0[1];
								paramF(0xAC) = bufB0[2] * 1.2f + bufD0[2];
								node->_86B4B0(0x61);
								paramW(0x2A4) = paramW(0xA4);
								paramW(0x2A8) = paramW(0xA8);
								paramW(0x2AC) = paramW(0xAC);
								node->_86B4B0(0x1D);
								paramW(0xD0) = paramW(0xA4);
								paramW(0xD4) = paramW(0xA8);
								paramW(0xD8) = paramW(0xAC);
								{
									int buf294[1] = {(int)paramW(0x294)};
									ScriptThread::CurrentScriptNode = node;
									Helper_58ABA0(thread, buf294);
								}
								if (thread->HasCallStackRef())
									goto EPILOGUE;
								ScriptThread::CurrentScriptNode = node;
								Helper_576510(thread, 0);
								if (thread->HasCallStackRef())
									goto EPILOGUE;
								break;
							}
							localW(0xF0)++;
						}
					}
				}
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				if (parent)
					parent->CommitCollision();
				if (thread->HasCallStackRef())
					goto EPILOGUE;
				{
					const float dcQ[4] = {paramF(0xDC), paramF(0xE0), paramF(0xE4), paramF(0xE8)};
					float res[4];
					rotateUpByQuat(dcQ, res);
					bufD0[0] = res[0]; bufD0[1] = res[1]; bufD0[2] = res[2]; bufD0[3] = res[3];
					if (res[1] < 0.999f)
					{
						node->_86B4B0(0x5D);
						paramW(0x294) = 1;
						SetRadius_571980(ParamNode(node, 0x20C), paramF(0x214));
						node->_86B4B0(0x43);
						paramW(0x210) = paramW(0x214);
						{
							int buf294[1] = {(int)paramW(0x294)};
							ScriptThread::CurrentScriptNode = node;
							Helper_58ABA0(thread, buf294);
						}
						if (thread->HasCallStackRef())
							goto EPILOGUE;
						ScriptThread::CurrentScriptNode = node;
						Helper_592860(thread, 0);
						if (thread->HasCallStackRef())
							goto EPILOGUE;
					}
				}
				{
					int flagBuf[1] = {0};
					ScriptThread::CurrentScriptNode = node;
					Helper_57DBD0(thread, flagBuf);
				}
			} // end mode 1, params+0x294 != 1

			if (thread->HasCallStackRef())
				goto EPILOGUE;
			node->_86B4B0(0x5D);
			paramW(0x294) = 1;
			node->_86B4B0(0x5E);
			paramW(0x298) = 0;
			node->_86B4B0(0x2A);
			paramW(0x144) = 0;
			node->_86B4B0(0x33);
			paramW(0x1AC) = 0;
			node->_86B4B0(0x29);
			paramW(0x140) = 0;
			{
				int parentWord = (int)(uintptr_t)parent;
				SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x54), -6, &parentWord);
			}
			if (thread->HasCallStackRef())
				goto EPILOGUE;
			goto FINAL_576510;
		}
		else
		{
			node->_86B4B0(0x5D);
			paramW(0x294) = 1;
			node->_86B4B0(0x5E);
			paramW(0x298) = 0;
			goto EPILOGUE;
		}

	FINAL_576510:
		ScriptThread::CurrentScriptNode = node;
		Helper_576510(thread, 0);

	EPILOGUE:
		thread->DecreaseStateMessageCount();
		return;
	}

	// Purpose: velocity damping + ground probe (@0x59BC70, cdecl
	// (thread, 0)): journals 0x23, damps params+0x108 vec toward
	// zero by normalized*0.001*|vec|^2 (zero vec kept), then adds
	// Common vec (+0x3C..0x44).y * params+0x290 * params+0x84 to
	// params+0x10C, journals 0x23 again. When vec.y > 0: scales
	// the vec by params+0x84, GetWorldPos on this node, builds the
	// _86A250(0x47) probe buffer on the params+0x1F0 node
	// ({scaled*1.2+world, 0xFFFFFFFF sentinel, world+(0,0.8,0),
	// repeats}; clears probe+0xF0) and, on a nonzero hit with
	// probe+0x74 < -0.5, zeroes params+0x10C (journal 0x23).
	// Tail: Helper_591D00(thread, 0) when params+0x2C == 0.0f.
	// Thread+0x3C gates return before the tail call.
	static void Helper_59BC70(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *(float*)&parameters[byteOffset / sizeof(uint32_t)];
		};
		float vecX = paramF(0x108);
		float vecY = paramF(0x10C);
		float vecZ = paramF(0x110);
		const float magSq = vecX * vecX + vecZ * vecZ + vecY * vecY;
		float unitX, unitY, unitZ;
		if (magSq == 0.0f)
		{
			unitX = vecX;
			unitY = vecY;
			unitZ = vecZ;
		}
		else
		{
			const float inv = 1.0f / sqrtf(vecY * vecY + vecZ * vecZ + vecX * vecX);
			unitX = vecX * inv;
			unitY = vecY * inv;
			unitZ = vecZ * inv;
		}
		node->_86B4B0(0x23);
		const float dampX = unitX * 0.001f;
		const float dampY = unitY * 0.001f;
		const float dampZ = unitZ * 0.001f;
		vecX = vecX - dampX * magSq;
		vecY = vecY - dampY * magSq;
		vecZ = vecZ - dampZ * magSq;
		paramF(0x108) = vecX;
		paramF(0x10C) = vecY;
		paramF(0x110) = vecZ;
		const float commonY = (CommonScriptNode && CommonScriptNode->m_Parameters)
			? *(float*)&CommonScriptNode->m_Parameters[0x40 / sizeof(uint32_t)] : 0.0f;
		const float biasedY = paramF(0x290) * commonY * paramF(0x84) + vecY;
		paramF(0x10C) = biasedY;
		vecY = biasedY;
		node->_86B4B0(0x23);
		paramF(0x108) = vecX;
		paramF(0x10C) = vecY;
		paramF(0x110) = vecZ;
		if (vecY > 0.0f)
		{
			const float scale = paramF(0x84);
			const float scaledX = vecX * scale;
			const float scaledY = vecY * scale;
			const float scaledZ = vecZ * scale;
			Vector4f worldPos;
			node->GetWorldPos(worldPos);
			const float worldX = worldPos.x + 0.0f;
			const float worldY = worldPos.y + 0.8f;
			const float worldZ = worldPos.z + 0.0f;
			if (thread->HasCallStackRef())
				return;
			const float probeX = scaledX * 1.2f + worldX;
			const float probeY = scaledY * 1.2f + worldY;
			const float probeZ = scaledZ * 1.2f + worldZ;
			Node* physNode = ParamNode(node, 0x1F0);
			if (physNode)
				*(float*)((char*)physNode + 0xF0) = 0.0f;
			if (thread->HasCallStackRef())
				return;
			float probeBuf[21] = {};
			*(uint32_t*)&probeBuf[1] = 0xFFFFFFFFu;
			probeBuf[0] = probeX;
			probeBuf[2] = worldX;
			probeBuf[3] = worldY;
			probeBuf[4] = worldZ;
			probeBuf[5] = probeX;
			probeBuf[6] = probeY;
			probeBuf[7] = probeZ;
			probeBuf[8] = worldX;
			probeBuf[9] = worldY;
			probeBuf[10] = worldZ;
			probeBuf[15] = worldX;
			probeBuf[16] = worldY;
			probeBuf[17] = worldZ;
			probeBuf[18] = probeX;
			probeBuf[19] = probeY;
			probeBuf[20] = probeZ;
			if (physNode)
				physNode->_86A250(0x47, probeBuf);
			if (probeBuf[0] != 0.0f)
			{
				const float probeY70 = physNode
					? *(float*)((char*)physNode + 0x74) : 0.0f;
				if (probeY70 < -0.5f)
				{
					paramF(0x10C) = 0.0f;
					node->_86B4B0(0x23);
					paramF(0x108) = vecX;
					paramF(0x10C) = 0.0f;
					paramF(0x110) = vecZ;
				}
			}
		}
		if (paramF(0x2C) == 0.0f)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_591D00(thread, 0);
		}
	}

	//  Purpose: paired state for method 0x60E (@0x59C740,
	//  on-the-fly entry to the DecreaseStateMessageCount tail
	//  at @0x5A07D4, ret @0x5A07E5; preceding entry ends
	//  @0x59C733 and the next begins @0x5A07F0, so no shared
	//  tail is included): per-frame physic step. Journals
	//  0x9/0x4B/0x4A/0x26, zeroes params+0x12C, runs
	//  Helper_57DBD0(1); when params+0x364 is clear and the
	//  params+0x20C node radius (+0x64) is < 0.5 it caches the
	//  radius in local slot 0xF8, SetRadius(0.5), then parent
	//  ResolveObjectUsingProbe/SetContactFilter/Contacts with
	//  {Common params+0xBC, params+0x1F0 node} (contacts < 1
	//  journals 0x44 + params+0x214 = 0.5f, else restores the
	//  cached radius). params+0x294 == 3: token-node
	//  (params+0x144, mode node params+0x29C params+0x6C !=
	//  0x2B) ConvertToWorldSpace of params+0x158 onto the
	//  params+0x29C MotionLayer (SetWorldEndPos), its
	//  GetWorldOrient quat-mul with params+0x164 quat
	//  (SetWorldEndOrient), SetRadius(params+0x214),
	//  journal 0x43, slot 0x134 = params+0x2A4 vec3; then by
	//  node params+0x29C params+0x34 == 0 two _86A250
	//  quat/vector reconstruction blocks (0x4F/0x45/0x50/0x51
	//  + GetWorldEndOrient, resp. fields +0x144/+0x154 +
	//  0x50/0x44/0x51 + GetWorldStartOrient) into
	//  params+0xD0/+0xDC, journal 0x1A copy to +0xA4,
	//  scaled-diff (<= 100000) via Helper_484ED0 to
	//  params+0x108, zero to +0x12C (journal 0x26), and
	//  params+0x34-gated Helper_592860/Helper_58ABA0, then
	//  journals 0x1A/0x1B copies. Other modes: SetRadius,
	//  journal 0x43, token ConvertToWorldSpace of
	//  params+0x180 + GetWorldOrient quat-mul with
	//  params+0x19C quat into params+0xDC, journals
	//  0x25/0x1A/0x1B/0x26, Helper_57C220(params+0x84),
	//  Helper_58ABA0(params+0x294), then mode dispatch:
	//  0 = big ground-align case (SendScript -58 to
	//  params+0x29C, ConvertDirectionToWorldSpace of its
	//  params+0x78 into params+0x108, optional normalize,
	//  dot<0 snap-block with ConvertDirectionFromWorldSpace
	//  on the parent, slot 0x150/0x154/0x160 flags, Cache
	//  params+0x278/0x20 poll + @4938F0 list chain
	//  (type 58 index parent params+0x18, type 216 index
	//  prop 0x2A8) + prop 0x372/0x618/0x619 compare,
	//  acos/sin/cos tilt into params+0xDC, journals
	//  0x17/0x19/0x59, Helper_57B4E0, speed clamp,
	//  Helper_588390/575FA0/5734A0, journal 0x54 +
	//  params+0x270++); 1 = Helper_59BC70 + Helper_592860;
	//  2 = Helper_572B60 + Helper_571E80 (slot 0xBC = 2 on
	//  zero result). Common tail: params+0x108 scaled by
	//  params+0x84 added to params+0x12C + params+0xA4 via
	//  Helper_484ED0 into params+0xD0 (journal 0x1D,
	//  journal 0xA zeroing params+0x5C when moving), mode 0
	//  Helper_5734A0({1,1}); finally Helper_57DBD0(0) and,
	//  ungated, Helper_576730. Every native [thread+0x3C]
	//  test bails to the tail DecreaseStateMessageCount.
	//  Scratch float arrays vE/vD/vC/vB/vA/v9/v8/v7/v6 mirror
	//  the Ghidra stack groups (f_e8.., f_d8.., f_c8..,
	//  f_b8.., f_a8.., f_98.., f_88.., f_74.., f_64..) in
	//  memory order; local-slot byte offsets are via
	//  CurrentLocalSlot(off/4). MotionLayer orient buffers
	//  are native (x,y,z,w) words mapped to the port
	//  Orientation fields (root precedent).
	static void State_59C740(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* parent = node->m_Parent;
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto slotF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(byteOffset / sizeof(int)));
		};
		auto slotW = [&](int byteOffset) -> int&
		{
			return thread->CurrentLocalSlot(byteOffset / sizeof(int));
		};
		auto copyVec3 = [&](int dstOffset, const float* src)
		{
			paramF(dstOffset + 0) = src[0];
			paramF(dstOffset + 4) = src[1];
			paramF(dstOffset + 8) = src[2];
		};
		auto copyVec4 = [&](int dstOffset, const float* src)
		{
			for (int i = 0; i < 4; ++i)
				paramF(dstOffset + i * 4) = src[i];
		};
		auto loadVec3 = [&](int srcOffset, float* dst)
		{
			dst[0] = paramF(srcOffset + 0);
			dst[1] = paramF(srcOffset + 4);
			dst[2] = paramF(srcOffset + 8);
		};
		auto fillZero = [&](float* dst)
		{
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			const float* zf = reinterpret_cast<const float*>(&zeroVec);
			dst[0] = zf[0];
			dst[1] = zf[1];
			dst[2] = zf[2];
			dst[3] = zf[3];
		};
		auto convertToWorld = [&](Node* owner, const float* in3, float* out3)
		{
			Vector4f inVec(in3[0], in3[1], in3[2], 0.0f);
			Vector4f outVec = inVec;
			if (owner && IsRegisteredNode(owner))
				owner->ConvertToWorldSpace(outVec, inVec);
			const float* of = reinterpret_cast<const float*>(&outVec);
			out3[0] = of[0];
			out3[1] = of[1];
			out3[2] = of[2];
		};
		auto getWorldOrient = [&](Node* owner, float* out4)
		{
			int wo[4] = {0, 0, 0, 0};
			if (owner && IsRegisteredNode(owner))
				owner->GetWorldOrient(wo);
			for (int i = 0; i < 4; ++i)
				out4[i] = *reinterpret_cast<float*>(&wo[i]);
		};
		auto rawNodeF = [](Node* n, int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>((char*)n + byteOffset);
		};
		Node* node29C = ParamNode(node, 0x29C);
		Node* tokenNode = ParamNode(node, 0x144);
		auto* motion29C = static_cast<MotionLayer*>(node29C);

		float vE[4] = {};
		float vD[4] = {};
		float vC[4] = {};
		float vB[4] = {};
		float vA[4] = {};
		float v9[4] = {};
		float v8[4] = {};
		float v7[4] = {};
		float v6[6] = {};
		float f78 = 0.0f;
		float f48 = 0.0f;
		float f44 = 0.0f;

		node->_86B4B0(9);
		paramW(0x58) = 0;
		node->_86B4B0(0x4B);
		paramW(0x24C) = paramW(0x248);
		node->_86B4B0(0x4A);
		paramW(0x248) = 0;
		node->_86B4B0(0x26);
		paramW(0x12C) = 0;
		paramW(0x130) = 0;
		paramW(0x134) = 0;
		vE[0] = 0.0f;
		vE[1] = 0.0f;
		vE[2] = 0.0f;
		vE[3] = 0.0f;
		{
			int flagBuf[1] = {1};
			ScriptThread::CurrentScriptNode = node;
			Helper_57DBD0(thread, flagBuf);
		}
		if (thread->HasCallStackRef())
			goto TAIL;
		{
			Node* node20C = ParamNode(node, 0x20C);
			const float radius20C = node20C
				? *reinterpret_cast<const float*>((const char*)node20C + 0x64) : 0.0f;
			if (paramW(0x364) == 0 && radius20C < 0.5f)
			{
				slotF(0xF8) = radius20C;
				SetRadius_571980(node20C, 0.5f);
				const uint32_t commonBC = (CommonScriptNode && CommonScriptNode->m_Parameters)
					? CommonScriptNode->m_Parameters[0xBC / sizeof(uint32_t)] : 0;
				int probeBuf[2] = {(int)commonBC, (int)(uintptr_t)ParamNode(node, 0x1F0)};
				if (parent)
					parent->ResolveObjectUsingProbe(probeBuf);
				if (thread->HasCallStackRef())
					goto TAIL;
				probeBuf[0] = (int)commonBC;
				if (parent)
					parent->SetContactFilter(probeBuf);
				if (thread->HasCallStackRef())
					goto TAIL;
				if (parent)
					parent->Contacts(probeBuf);
				if (probeBuf[0] < 1)
				{
					node->_86B4B0(0x44);
					paramF(0x214) = 0.5f;
				}
				else
				{
					SetRadius_571980(node20C, slotF(0xF8));
				}
			}
		}

		if ((int)paramW(0x294) == 3)
		{
			const int tokenMode = (node29C && node29C->m_Parameters)
				? (int)node29C->m_Parameters[0x6C / sizeof(uint32_t)] : 0;
			if (tokenNode && tokenMode != 0x2B)
			{
				float convIn[3];
				loadVec3(0x158, convIn);
				float convOut[3] = {};
				convertToWorld(tokenNode, convIn, convOut);
				v9[0] = convOut[0];
				v9[1] = convOut[1];
				v9[2] = convOut[2];
				vE[0] = convOut[0];
				vE[1] = convOut[1];
				vE[2] = convOut[2];
				vE[3] = 0.0f;
				if (motion29C)
					motion29C->SetWorldEndPos(Vector4f(vE[0], vE[1], vE[2], 0.0f));
				if (thread->HasCallStackRef())
					goto TAIL;
				float wo[4];
				getWorldOrient(tokenNode, wo);
				vD[0] = wo[0];
				vD[1] = wo[1];
				vD[2] = wo[2];
				vD[3] = wo[3];
				slotF(0x124) = vD[0];
				slotF(0x128) = vD[1];
				slotF(0x12C) = vD[2];
				slotF(0x130) = vD[3];
				if (thread->HasCallStackRef())
					goto TAIL;
				vE[1] = vD[1];
				vE[2] = vD[2];
				vE[3] = vD[3];
				v9[0] = slotF(0x124);
				v9[1] = slotF(0x128);
				v9[2] = slotF(0x12C);
				vD[3] = slotF(0x130);
				{
					const float t11 = paramF(0x164);
					const float t12 = paramF(0x168);
					const float t9 = paramF(0x16C);
					const float t10 = paramF(0x170);
					vD[0] = v9[0] * t10;
					vD[1] = v9[1] * t10;
					vD[2] = v9[2] * t10;
					vE[0] = vD[0] + t11 * vD[3] + (v9[2] * t12 - t9 * v9[1]);
					vE[1] = vD[1] + (v9[0] * t9 - t11 * v9[2]) + t12 * vD[3];
					vE[3] = vD[3] * t10 - (v9[2] * t9 + v9[1] * t12 + v9[0] * t11);
					vE[2] = vD[2] + (t11 * v9[1] - v9[0] * t12) + t9 * vD[3];
					vC[0] = vE[0];
					vC[1] = vE[1];
					vC[2] = vE[2];
					vC[3] = vE[3];
					vA[0] = vE[0];
					vA[1] = vE[1];
					vA[2] = vE[2];
					vA[3] = vE[3];
					v9[3] = vD[3];
				}
				if (motion29C)
				{
					Orientation orient(vE[3], vE[0], vE[1], vE[2]);
					motion29C->SetWorldEndOrient(orient);
				}
			}
			SetRadius_571980(ParamNode(node, 0x20C), paramF(0x214));
			node->_86B4B0(0x43);
			paramW(0x210) = paramW(0x214);
			slotF(0x134) = paramF(0x2A4);
			slotF(0x138) = paramF(0x2A8);
			slotF(0x13C) = paramF(0x2AC);
			f44 = (node29C && node29C->m_Parameters)
				? *reinterpret_cast<const float*>(&node29C->m_Parameters[0x34 / sizeof(uint32_t)]) : 0.0f;
			if (f44 == 0.0f)
			{
				if (node29C)
				{
					vE[0] = rawNodeF(node29C, 0x164);
					vE[1] = rawNodeF(node29C, 0x168);
					vE[2] = rawNodeF(node29C, 0x16C);
					vE[3] = rawNodeF(node29C, 0x170);
					node29C->_86A250(0x4F, vD);
					vC[0] = vD[0];
					vC[1] = vD[1];
					vC[3] = vD[3];
					vC[2] = vD[2];
					vB[0] = rawNodeF(node29C, 0x174);
					vB[1] = rawNodeF(node29C, 0x178);
					vB[2] = rawNodeF(node29C, 0x17C);
					vB[3] = rawNodeF(node29C, 0x180);
					node29C->_86A250(0x45, v9);
					v8[0] = v9[0];
					v8[1] = v9[1];
					v8[2] = v9[2];
					node29C->_86A250(0x50, v7);
					v9[2] = v7[2];
					v9[0] = v7[0];
					v9[1] = v7[1];
				}
				node->_86B4B0(0x1D);
				v7[1] = v9[1];
				v7[2] = v9[2];
				v7[3] = 0.0f;
				v8[0] = v8[0] - v9[0];
				v8[1] = v8[1] - v9[1];
				v8[2] = v8[2] - v9[2];
				vC[0] = 0.0f - vC[0];
				vC[1] = 0.0f - vC[1];
				vC[2] = 0.0f - vC[2];
				v9[0] = vB[0] * vC[3] + vC[0] * vB[3] + (vB[2] * vC[1] - vC[2] * vB[1]);
				v9[1] = vB[1] * vC[3] + (vB[0] * vC[2] - vC[0] * vB[2]) + vC[1] * vB[3];
				vA[3] = vB[3] * vC[3] - (vB[0] * vC[0] + vB[2] * vC[2] + vB[1] * vC[1]);
				v9[2] = vB[2] * vC[3] + (vC[0] * vB[1] - vB[0] * vC[1]) + vC[2] * vB[3];
				{
					float t11 = 1.0f / sqrtf(v9[1] * v9[1] + v9[2] * v9[2] + vA[3] * vA[3] + v9[0] * v9[0]);
					float t9 = 0.0f - v9[0] * t11;
					float t10 = 0.0f - v9[1] * t11;
					float t12 = t11 * vA[3];
					t11 = 0.0f - v9[2] * t11;
					vC[0] = t12 * v8[0] + t9 * 0.0f + (v8[2] * t10 - t11 * v8[1]);
					vC[1] = v8[1] * t12 + t10 * 0.0f + (t11 * v8[0] - v8[2] * t9);
					vC[2] = v8[2] * t12 + t11 * 0.0f + (v8[0] * t10 - t9 * v8[1]);
					vC[3] = t12 * 0.0f - (v8[2] * t11 + v8[1] * t10 + v8[0] * t9);
					vA[0] = v9[0] * vC[3];
					vA[1] = vC[3] * v9[1];
					vA[2] = vC[3] * v9[2];
					v7[0] = v9[0] * vC[2] - v9[2] * vC[0];
					vB[0] = vA[0] + vA[3] * vC[0] + (vC[1] * v9[2] - vC[2] * v9[1]);
					vB[1] = vA[1] + vC[1] * vA[3] + v7[0];
					vB[2] = vA[2] + vC[2] * vA[3] + (v9[1] * vC[0] - v9[0] * vC[1]);
					vB[3] = vC[3] * vA[3] - (vC[2] * v9[2] + vC[1] * v9[1] + v9[0] * vC[0]);
				}
				vE[0] = vE[0] - vB[0];
				vE[1] = vE[1] - vB[1];
				vE[2] = vE[2] - vB[2];
				vD[3] = 0.0f;
				paramF(0xD0) = vE[0];
				paramF(0xD4) = vE[1];
				paramF(0xD8) = vE[2];
				vE[3] = 0.0f;
				vD[0] = vE[0];
				vD[1] = vE[1];
				vD[2] = vE[2];
				v9[3] = vA[3];
				v8[0] = vB[0];
				v8[1] = vB[1];
				v8[2] = vB[2];
				v8[3] = vB[3];
				if (thread->HasCallStackRef())
					goto TAIL;
				if (node29C)
				{
					node29C->_86A250(0x51, vE);
					v9[0] = vE[0];
					v9[1] = vE[1];
					v9[3] = vE[3];
					v9[2] = vE[2];
					node29C->_86A250(0x4F, v6);
					vB[0] = v6[0];
					vB[1] = v6[1];
					vB[3] = v6[3];
					vB[2] = v6[2];
					if (motion29C)
					{
						Orientation endOrient{};
						motion29C->GetWorldEndOrient(endOrient);
						vE[0] = endOrient.x;
						vE[1] = endOrient.y;
						vE[2] = endOrient.z;
						vE[3] = endOrient.w;
					}
				}
				node->_86B4B0(0x1E);
				v8[0] = vE[0];
				v8[1] = vE[1];
				v8[2] = vE[2];
				v8[3] = vE[3];
				vB[0] = 0.0f - vB[0];
				vB[2] = 0.0f - vB[2];
				vB[1] = 0.0f - vB[1];
				{
					const float bw = vB[3];
					vA[0] = bw * vE[0];
					vA[1] = vE[1] * bw;
					vA[2] = vE[2] * bw;
					vA[3] = vE[3];
					vB[3] = vE[3] * bw - (vE[2] * vB[2] + vE[1] * vB[1] + vE[0] * vB[0]);
					const float t9 = vA[0] + vE[3] * vB[0] + (vE[2] * vB[1] - vB[2] * vE[1]);
					const float t12 = vA[1] + vB[1] * vE[3] + (vB[2] * vE[0] - vE[2] * vB[0]);
					const float t11 = vA[2] + vB[2] * vE[3] + (vE[1] * vB[0] - vB[1] * vE[0]);
					vD[1] = v9[1] * vB[3];
					vD[2] = v9[2] * vB[3];
					vD[0] = vB[3] * v9[0];
					vB[0] = v9[3] * t9;
					vB[1] = t12 * v9[3];
					vD[3] = v9[3];
					vB[2] = t11 * v9[3];
					f78 = t12 * v9[0];
					vC[0] = vB[0] + vD[0] + (t11 * v9[1] - v9[2] * t9);
					vC[1] = vB[1] + vD[1] + (v9[2] * t9 - t11 * v9[0]);
					vC[2] = vB[2] + vD[2] + (f78 - v9[1] * t9);
					vC[3] = vB[3] * v9[3] - (t11 * v9[2] + t12 * v9[1] + t9 * v9[0]);
					v9[0] = t9;
					v9[1] = t12;
					v9[2] = t11;
					v9[3] = vB[3];
				}
			}
			else
			{
				if (node29C)
				{
					vA[0] = rawNodeF(node29C, 0x144);
					vA[1] = rawNodeF(node29C, 0x148);
					vA[2] = rawNodeF(node29C, 0x14C);
					vA[3] = rawNodeF(node29C, 0x150);
					vD[0] = rawNodeF(node29C, 0x154);
					vD[1] = rawNodeF(node29C, 0x158);
					vD[2] = rawNodeF(node29C, 0x15C);
					vD[3] = rawNodeF(node29C, 0x160);
					node29C->_86A250(0x50, v9);
					v8[0] = v9[0];
					v8[1] = v9[1];
					v8[2] = v9[2];
					node29C->_86A250(0x44, v7);
					v9[0] = v7[0];
					v9[1] = v7[1];
					v9[2] = v7[2];
				}
				node->_86B4B0(0x1D);
				vC[0] = vD[0];
				vC[3] = vD[3];
				vC[2] = vD[2];
				vC[1] = vD[1];
				v8[0] = v8[0] - v9[0];
				v8[1] = v8[1] - v9[1];
				v8[2] = v8[2] - v9[2];
				{
					float t11 = 1.0f / sqrtf(vD[1] * vD[1] + vD[2] * vD[2] + vD[3] * vD[3] + vD[0] * vD[0]);
					float t9 = 0.0f - vD[0] * t11;
					float t10 = 0.0f - vD[1] * t11;
					float t12 = t11 * vD[3];
					t11 = 0.0f - vD[2] * t11;
					v9[0] = v8[0] * t12 + t9 * 0.0f + (v8[2] * t10 - t11 * v8[1]);
					v9[1] = v8[1] * t12 + (v8[0] * t11 - t9 * v8[2]) + t10 * 0.0f;
					v9[3] = t12 * 0.0f - (v8[0] * t9 + v8[2] * t11 + v8[1] * t10);
					v9[2] = v8[2] * t12 + (t9 * v8[1] - t11 * v8[0]) + t10 * 0.0f;
					v7[0] = v9[0] * vD[0] + v9[2] * vD[2] + v9[1] * vD[1];
					const float u11 = vD[0] * v9[3];
					const float u12 = v9[3] * vD[1];
					const float u9 = v9[3] * vD[2];
					vA[3] = vD[3];
					vB[3] = v9[3] * vD[3] - v7[0];
					vB[0] = u11 + v9[0] * vD[3] + (v9[1] * vD[2] - v9[2] * vD[1]);
					vB[1] = u12 + (vD[0] * v9[2] - v9[0] * vD[2]) + v9[1] * vD[3];
					vE[0] = vB[0] + vA[0];
					vE[1] = vB[1] + vA[1];
					vB[2] = u9 + (v9[0] * vD[1] - vD[0] * v9[1]) + v9[2] * vD[3];
					vE[2] = vB[2] + vA[2];
					vE[3] = 0.0f;
					paramF(0xD0) = vE[0];
					paramF(0xD4) = vE[1];
					paramF(0xD8) = vE[2];
					vD[0] = vE[0];
					vD[1] = vE[1];
					vD[2] = vE[2];
					vD[3] = 0.0f;
					vA[0] = u11;
					vA[1] = u12;
					vA[2] = u9;
				}
				v8[0] = vB[0];
				v8[1] = vB[1];
				v8[2] = vB[2];
				v8[3] = vB[3];
				if (thread->HasCallStackRef())
					goto TAIL;
				if (node29C)
				{
					node29C->_86A250(0x51, v8);
					v9[1] = v8[1];
					v9[0] = v8[0];
					v9[2] = v8[2];
					v9[3] = v8[3];
					if (motion29C)
					{
						Orientation startOrient{};
						motion29C->GetWorldStartOrient(startOrient);
						vC[0] = startOrient.x;
						vC[1] = startOrient.y;
						vC[2] = startOrient.z;
						vC[3] = startOrient.w;
					}
				}
				node->_86B4B0(0x1E);
				vA[0] = vC[0];
				vA[1] = vC[1];
				vA[3] = vC[3];
				vA[2] = vC[2];
				{
					const float t14 = vC[0] * v9[0];
					const float t11 = vC[2] * v9[2];
					const float t12 = vC[1] * v9[1];
					vD[0] = v9[0] * vC[3];
					vD[1] = v9[1] * vC[3];
					vD[2] = v9[2] * vC[3];
					vB[0] = vC[0] * v9[3];
					vB[1] = vC[1] * v9[3];
					vB[2] = vC[2] * v9[3];
					const float t9 = v9[0] * vC[1];
					const float t10 = vC[0] * v9[2];
					const float t13 = vC[0] * v9[1];
					const float oldC0 = vC[0];
					const float oldC1 = vC[1];
					const float oldC2 = vC[2];
					const float oldC3 = vC[3];
					vC[0] = vB[0] + vD[0] + (oldC2 * v9[1] - v9[2] * oldC1);
					vD[3] = v9[3];
					vC[1] = vB[1] + (t10 - v9[0] * oldC2) + vD[1];
					vC[2] = vB[2] + (t9 - t13) + vD[2];
					vB[3] = oldC3;
					vC[3] = oldC3 * v9[3] - (t14 + t11 + t12);
					(void)oldC0;
				}
			}
			paramF(0xDC) = vC[0];
			paramF(0xE0) = vC[1];
			paramF(0xE4) = vC[2];
			paramF(0xE8) = vC[3];
			vE[0] = vC[0];
			vE[1] = vC[1];
			vE[2] = vC[2];
			vE[3] = vC[3];
			if (thread->HasCallStackRef())
				goto TAIL;
			node->_86B4B0(0x1A);
			paramF(0xA4) = paramF(0x2A4);
			paramW(0xA8) = paramW(0x2A8);
			paramW(0xAC) = paramW(0x2AC);
			vB[0] = paramF(0xA4);
			vB[1] = paramF(0xA8);
			vB[2] = paramF(0xAC);
			{
				const float ty = paramF(0xD4);
				const float tz = paramF(0xD8);
				slotF(0x140) = paramF(0xD0) - vB[0];
				slotF(0x144) = ty - vB[1];
				slotF(0x148) = tz - vB[2];
			}
			vE[0] = slotF(0x140);
			vE[1] = slotF(0x144);
			vE[2] = slotF(0x148);
			vE[3] = 0.0f;
			vD[3] = 0.0f;
			vD[0] = vE[0];
			vD[1] = vE[1];
			vD[2] = vE[2];
			if (vE[0] * vE[0] + vE[2] * vE[2] + vE[1] * vE[1] <= 100000.0f)
			{
				node->_86B4B0(0x23);
				vB[0] = paramF(0xA4);
				vB[1] = paramF(0xA8);
				vB[2] = paramF(0xAC);
				vD[0] = paramF(0xD0) - vB[0];
				vD[1] = paramF(0xD4) - vB[1];
				vA[3] = 0.0f;
				vD[2] = paramF(0xD8) - vB[2];
				const float inv = 1.0f / paramF(0x84);
				vE[0] = vD[0] * inv;
				vE[2] = inv * vD[2];
				vE[1] = inv * vD[1];
				vD[3] = 0.0f;
				vE[3] = 0.0f;
				vA[3] = 0.0f;
				v6[0] = vE[0];
				v6[1] = vE[1];
				v6[2] = vE[2];
			}
			else
			{
				node->_86B4B0(0x23);
				fillZero(v6);
			}
			paramF(0x108) = v6[0];
			paramF(0x10C) = v6[1];
			paramF(0x110) = v6[2];
			node->_86B4B0(0x26);
			fillZero(v6);
			paramF(0x12C) = v6[0];
			paramF(0x130) = v6[1];
			paramF(0x134) = v6[2];
			if (paramW(0x34) != 0)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_592860(thread, 0);
				if (thread->HasCallStackRef())
					goto TAIL;
				int buf58[1] = {(int)paramW(0x294)};
				ScriptThread::CurrentScriptNode = node;
				Helper_58ABA0(thread, buf58);
				if (thread->HasCallStackRef())
					goto TAIL;
			}
			node->_86B4B0(0x1A);
			paramW(0xA4) = paramW(0xD0);
			paramW(0xA8) = paramW(0xD4);
			paramW(0xAC) = paramW(0xD8);
			node->_86B4B0(0x1B);
			paramW(0xB0) = paramW(0xDC);
			paramW(0xB4) = paramW(0xE0);
			paramW(0xB8) = paramW(0xE4);
			paramW(0xBC) = paramW(0xE8);
		}
		else
		{
			SetRadius_571980(ParamNode(node, 0x20C), paramF(0x214));
			node->_86B4B0(0x43);
			paramW(0x210) = paramW(0x214);
			if (tokenNode)
			{
				float convIn[3];
				loadVec3(0x180, convIn);
				float convOut[3] = {};
				convertToWorld(tokenNode, convIn, convOut);
				node->_86B4B0(0x1D);
				paramF(0xD0) = convOut[0];
				paramF(0xD4) = convOut[1];
				paramF(0xD8) = convOut[2];
				if (thread->HasCallStackRef())
					goto TAIL;
				float wo[4];
				getWorldOrient(tokenNode, wo);
				v6[0] = wo[0];
				v6[1] = wo[1];
				v6[2] = wo[2];
				v6[3] = wo[3];
				vC[0] = v6[0];
				vC[2] = v6[2];
				vC[1] = v6[1];
				vC[3] = v6[3];
				node->_86B4B0(0x1E);
				{
					const float t11 = paramF(0x19C);
					const float t12 = paramF(0x1A0);
					const float t9 = paramF(0x1A4);
					vD[3] = paramF(0x1A8);
					vA[0] = vC[0];
					vA[2] = vC[2];
					vA[1] = vC[1];
					vA[3] = vC[3];
					const float t10 = vC[1] * t12;
					vD[1] = t12 * vC[3];
					vD[2] = t9 * vC[3];
					vD[0] = t11 * vC[3];
					vE[0] = vC[0] * vD[3];
					vE[1] = vC[1] * vD[3];
					vE[2] = vC[2] * vD[3];
					const float t13 = t11 * vC[1];
					v6[0] = vE[0] + vD[0] + (vC[2] * t12 - t9 * vC[1]);
					vE[3] = vC[3];
					vC[1] = vE[1] + (vC[0] * t9 - t11 * vC[2]) + vD[1];
					v6[3] = vC[3] * vD[3] - (vC[2] * t9 + t10 + vC[0] * t11);
					vC[2] = vE[2] + (t13 - vC[0] * t12) + vD[2];
					vB[3] = vC[3];
					vC[0] = v6[0];
					vC[3] = v6[3];
					vB[0] = vE[0];
					vB[1] = vE[1];
					vB[2] = vE[2];
					v6[1] = vC[1];
					v6[2] = vC[2];
				}
				paramF(0xDC) = v6[0];
				paramF(0xE0) = v6[1];
				paramF(0xE4) = v6[2];
				paramF(0xE8) = v6[3];
				if (thread->HasCallStackRef())
					goto TAIL;
			}
			node->_86B4B0(0x25);
			paramW(0x120) = paramW(0x108);
			paramW(0x124) = paramW(0x10C);
			paramW(0x128) = paramW(0x110);
			node->_86B4B0(0x1A);
			paramW(0xA4) = paramW(0xD0);
			paramW(0xA8) = paramW(0xD4);
			paramW(0xAC) = paramW(0xD8);
			node->_86B4B0(0x1B);
			paramW(0xB0) = paramW(0xDC);
			paramW(0xB4) = paramW(0xE0);
			paramW(0xB8) = paramW(0xE4);
			paramW(0xBC) = paramW(0xE8);
			node->_86B4B0(0x26);
			fillZero(v6);
			paramF(0x12C) = v6[0];
			paramF(0x130) = v6[1];
			paramF(0x134) = v6[2];
			{
				int buf57[1] = {(int)paramW(0x84)};
				ScriptThread::CurrentScriptNode = node;
				Helper_57C220(thread, buf57);
			}
			if (thread->HasCallStackRef())
				goto TAIL;
			{
				int buf58[1] = {(int)paramW(0x294)};
				ScriptThread::CurrentScriptNode = node;
				Helper_58ABA0(thread, buf58);
			}
			if (thread->HasCallStackRef())
				goto TAIL;
			const int mode = (int)paramW(0x294);
			if (mode == 0)
			{
				SendScript(node29C, -58, nullptr);
				if (thread->HasCallStackRef())
					goto TAIL;
				{
					float in3[3] = {0.0f, 0.0f, 0.0f};
					if (node29C && node29C->m_Parameters)
					{
						in3[0] = *reinterpret_cast<const float*>(&node29C->m_Parameters[0x78 / sizeof(uint32_t)]);
						in3[1] = *reinterpret_cast<const float*>(&node29C->m_Parameters[0x7C / sizeof(uint32_t)]);
						in3[2] = *reinterpret_cast<const float*>(&node29C->m_Parameters[0x80 / sizeof(uint32_t)]);
					}
					int dirBuf[6] = {0, 0, 0, *(int*)&in3[0], *(int*)&in3[1], *(int*)&in3[2]};
					node->ConvertDirectionToWorldSpace(dirBuf);
					node->_86B4B0(0x23);
					paramF(0x108) = *reinterpret_cast<float*>(&dirBuf[0]);
					paramF(0x10C) = *reinterpret_cast<float*>(&dirBuf[1]);
					paramF(0x110) = *reinterpret_cast<float*>(&dirBuf[2]);
				}
				if (thread->HasCallStackRef())
					goto TAIL;
				{
					const Node* common84 = (CommonScriptNode && CommonScriptNode->m_Parameters)
						? (Node*)(uintptr_t)CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)] : nullptr;
					const int node29CMode = (node29C && node29C->m_Parameters)
						? (int)node29C->m_Parameters[0x6C / sizeof(uint32_t)] : 0;
					if (parent != common84 && node29CMode != 2)
					{
						loadVec3(0x108, vE);
						vE[3] = 0.0f;
						v9[3] = 0.0f;
						f48 = sqrtf(vE[0] * vE[0] + vE[1] * vE[1] + vE[2] * vE[2]);
						slotF(0x14C) = f48;
						vA[0] = vE[0];
						vA[1] = vE[1];
						vA[2] = vE[2];
						if (f48 < 1.5f && 0.0f < f48)
						{
							node->_86B4B0(0x23);
							const float inv = 1.0f / slotF(0x14C);
							vD[0] = paramF(0x108) * inv;
							vD[1] = inv * paramF(0x10C);
							vD[2] = inv * paramF(0x110);
							vE[0] = vD[0] * 1.5f;
							vE[1] = vD[1] * 1.5f;
							vE[2] = vD[2] * 1.5f;
							vE[3] = 0.0f;
							vD[3] = 0.0f;
							v6[3] = 0.0f;
							v6[0] = vE[0];
							v6[1] = vE[1];
							v6[2] = vE[2];
							paramF(0x108) = v6[0];
							paramF(0x10C) = v6[1];
							paramF(0x110) = v6[2];
						}
					}
				}
				if (paramW(0x280) == 0)
				{
					loadVec3(0x5C, vE);
					vE[3] = 0.0f;
					vD[3] = 0.0f;
					vD[0] = vE[0];
					vD[1] = vE[1];
					vD[2] = vE[2];
					fillZero(v6);
					if (vD[0] != v6[0] || vD[1] != v6[1] || vD[2] != v6[2])
					{
						vD[0] = paramF(0x108);
						vD[1] = paramF(0x10C);
						vD[2] = paramF(0x110);
						vB[0] = vE[0];
						vB[1] = vE[1];
						vB[2] = vE[2];
						vA[3] = 0.0f;
						if (0.0f <= vE[0] * vD[0] + vD[2] * vE[2] + vD[1] * vE[1])
						{
							if (paramW(0x284) != 0)
							{
								node->_86B4B0(10);
								fillZero(v6);
								paramF(0x5C) = v6[0];
								paramF(0x60) = v6[1];
								paramF(0x64) = v6[2];
							}
						}
						else
						{
							node->_86B4B0(0x23);
							fillZero(v6);
							paramF(0x108) = v6[0];
							paramF(0x10C) = v6[1];
							paramF(0x110) = v6[2];
							float bcVec[3] = {0.0f, 0.0f, 0.0f};
							if (parent && parent->m_Parameters)
							{
								bcVec[0] = *reinterpret_cast<const float*>(&parent->m_Parameters[0xBC / sizeof(uint32_t)]);
								bcVec[1] = *reinterpret_cast<const float*>(&parent->m_Parameters[0xC0 / sizeof(uint32_t)]);
								bcVec[2] = *reinterpret_cast<const float*>(&parent->m_Parameters[0xC4 / sizeof(uint32_t)]);
							}
							node->_86B4B0(0x1A);
							paramF(0xA4) = bcVec[0];
							paramF(0xA8) = bcVec[1];
							paramF(0xAC) = bcVec[2];
							node->_86B4B0(0x1D);
							paramW(0xD0) = paramW(0xA4);
							paramW(0xD4) = paramW(0xA8);
							paramW(0xD8) = paramW(0xAC);
							node->_86B4B0(0x58);
							paramW(0x280) = 1;
							slotW(0x150) = 0;
							{
								int convBuf[6] = {0, 0, 0, (int)paramW(0x5C), (int)paramW(0x60), (int)paramW(0x64)};
								if (parent)
									parent->ConvertDirectionFromWorldSpace(convBuf);
								slotF(0x154) = *reinterpret_cast<float*>(&convBuf[0]);
								slotF(0x158) = *reinterpret_cast<float*>(&convBuf[1]);
								slotF(0x15C) = *reinterpret_cast<float*>(&convBuf[2]);
							}
							if (thread->HasCallStackRef())
								goto TAIL;
							vE[0] = slotF(0x154);
							vE[1] = slotF(0x158);
							vE[2] = slotF(0x15C);
							vE[3] = 0.0f;
							v6[3] = 0.0f;
							if (0.0f <= vE[0])
								slotW(0x150) = 1;
							slotW(0x160) = 1;
							if (paramW(0x9C) != 0 && slotW(0x150) != 0 && paramW(0xA0) == 0)
								slotW(0x160) = 0;
							{
								const int parent14 = (parent && parent->m_Parameters)
									? (int)parent->m_Parameters[0x14 / sizeof(uint32_t)] : 0;
								if (parent14 != 7)
								{
									uint32_t poll22 = 0;
									PollWord_869E80(parent ? ParamNode(parent, 0x58) : nullptr, 0x22, poll22);
									if (poll22 != 0 && paramW(0x38) != 0)
									{
										Node* node38 = ParamNode(node, 0x38);
										const uint32_t cacheCC = (CacheScriptNode && CacheScriptNode->m_Parameters)
											? CacheScriptNode->m_Parameters[0xCC / sizeof(uint32_t)] : 0;
										int ga[2] = {0, (int)cacheCC};
										if (node38)
											node38->HasPropertyId(ga);
										if (ga[0] != 0)
										{
											uint32_t poll0a = 0;
											PollWord_869E80(node38, 0, poll0a);
											if (poll0a == 0)
											{
												Node* cache278 = ParamNode(CacheScriptNode, 0x278);
												Node* cache278_20 = ParamNode(cache278, 0x20);
												uint32_t poll0b = 0;
												PollWord_869E80(cache278_20, 0, poll0b);
												if (cache278_20)
													cache278_20->_86B4B0(0);
												const int parent18Word = (parent && parent->m_Parameters)
													? (int)parent->m_Parameters[0x18 / sizeof(uint32_t)] : 0;
												int prop2A8 = 0;
												if (node38)
													node38->GetScriptEntityPropertyValue(0x2A8, (uint8_t*)&prop2A8);
												auto listElemWord = [](int typeIndex, uint32_t listWord, int index) -> uint32_t
												{
													if (!listWord)
														return 0;
													void* typeObj = GlobalScriptsArray[typeIndex];
													if (!typeObj)
														return 0;
													const int32_t scale = *(const int32_t*)((const char*)typeObj + 0x24);
													const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
													if (!mid)
														return 0;
													const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
													if (!base)
														return 0;
													return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
												};
												const uint32_t innerList = listElemWord(58, poll0b, parent18Word);
												const uint32_t firstInt = listElemWord(216, innerList, prop2A8);
												if ((int)firstInt == 4)
												{
													int prop372a = 0;
													if (node38)
														node38->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372a);
													int prop618 = 0;
													Node* node372a = (Node*)(uintptr_t)(uint32_t)prop372a;
													if (node372a)
														node372a->GetScriptEntityPropertyValue(0x618, (uint8_t*)&prop618);
													int prop372b = 0;
													if (node38)
														node38->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372b);
													int prop619 = 0;
													Node* node372b = (Node*)(uintptr_t)(uint32_t)prop372b;
													if (node372b)
														node372b->GetScriptEntityPropertyValue(0x619, (uint8_t*)&prop619);
													const float f618 = *reinterpret_cast<const float*>(&prop618);
													const float f619 = *reinterpret_cast<const float*>(&prop619);
													if (f618 < f619)
													{
														slotW(0x160) = 0;
														node->_86B4B0(5);
														paramW(0x38) = 0;
													}
												}
											}
										}
									}
								}
							}
							if (slotW(0x160) != 0)
							{
								vD[0] = slotF(0x154);
								vD[1] = slotF(0x158);
								vD[2] = slotF(0x15C);
								const float t11 = vD[0];
								const float t12 = vD[1];
								const float t9 = vD[2];
								vD[3] = 0.0f;
								vE[0] = t11;
								vE[1] = t12;
								vE[2] = t9;
								if (vD[0] * vD[0] + vD[2] * vD[2] + vD[1] * vD[1] != 0.0f)
								{
									vB[3] = 0.0f;
									const float inv = 1.0f / sqrtf(t12 * t12 + t9 * t9 + t11 * t11);
									vE[0] = t11 * inv;
									vE[1] = t12 * inv;
									vE[2] = inv * t9;
									vC[0] = t11;
									vC[1] = t12;
									vC[2] = t9;
								}
								vE[3] = 0.0f;
								slotF(0x154) = vE[0];
								slotF(0x158) = vE[1];
								slotF(0x15C) = vE[2];
								vE[0] = slotF(0x154);
								vE[1] = slotF(0x158);
								vE[2] = slotF(0x15C);
								if (slotW(0x150) == 0)
								{
									const float ang = acosf(-vE[0]);
									node->_86B4B0(0x1E);
									const float qx = paramF(0xB0);
									const float qy = paramF(0xB4);
									const float qz = paramF(0xB8);
									const float qw = paramF(0xBC);
									const float t = ang * 0.75f * 0.5f + 0.25f;
									const float cosT = Helper_4659A0(t);
									const float sinT = Helper_465AA0(t);
									vD[0] = qx * cosT;
									vD[1] = qy * cosT;
									vD[2] = qz * cosT;
									vB[0] = qw * 0.0f;
									const float bc0 = qw * cosT;
									vB[1] = qw * sinT;
									vC[0] = vB[0] + vD[0] + (qy * 0.0f - qz * sinT);
									vC[1] = vB[1] + vD[1] + (qz * 0.0f - qx * 0.0f);
									vC[2] = vB[0] + vD[2] + (sinT * qx - qy * 0.0f);
									vC[3] = bc0 - (qy * sinT + qx * 0.0f + qz * 0.0f);
									paramF(0xDC) = vC[0];
									paramF(0xE0) = vC[1];
									paramF(0xE4) = vC[2];
									paramF(0xE8) = vC[3];
									node->_86B4B0(0x17);
									paramW(0x98) = 0x3D4CCCCD;
									node->_86B4B0(0x19);
									paramW(0xA0) = 0;
								}
								else
								{
									const float ang = acosf(vE[0]);
									node->_86B4B0(0x1E);
									const float qx = paramF(0xB0);
									const float qy = paramF(0xB4);
									const float qz = paramF(0xB8);
									const float qw = paramF(0xBC);
									const float t = -0.25f - ang * 0.75f * 0.5f;
									const float cosT = Helper_4659A0(t);
									const float sinT = Helper_465AA0(t);
									vD[0] = qx * cosT;
									vD[1] = qy * cosT;
									vD[2] = qz * cosT;
									vB[0] = qw * 0.0f;
									const float bc0 = cosT * qw;
									vB[1] = qw * sinT;
									vC[0] = (qy * 0.0f - qz * sinT) + vD[0] + vB[0];
									vC[1] = vB[1] + (qz * 0.0f - qx * 0.0f) + vD[1];
									vC[2] = vB[0] + vD[2] + (qx * sinT - qy * 0.0f);
									vC[3] = cosT * qw - (qy * sinT + qz * 0.0f + qx * 0.0f);
									paramF(0xDC) = vC[0];
									paramF(0xE0) = vC[1];
									paramF(0xE4) = vC[2];
									paramF(0xE8) = vC[3];
									node->_86B4B0(0x17);
									paramW(0x98) = 0x3D4CCCCD;
									node->_86B4B0(0x19);
									paramW(0xA0) = 1;
								}
							}
							node->_86B4B0(0x59);
							paramW(0x284) = 0;
						}
					}
				}
				else
				{
					node->_86B4B0(0x23);
					fillZero(v6);
					paramF(0x108) = v6[0];
					paramF(0x10C) = v6[1];
					paramF(0x110) = v6[2];
					float bcVec[3] = {0.0f, 0.0f, 0.0f};
					if (parent && parent->m_Parameters)
					{
						bcVec[0] = *reinterpret_cast<const float*>(&parent->m_Parameters[0xBC / sizeof(uint32_t)]);
						bcVec[1] = *reinterpret_cast<const float*>(&parent->m_Parameters[0xC0 / sizeof(uint32_t)]);
						bcVec[2] = *reinterpret_cast<const float*>(&parent->m_Parameters[0xC4 / sizeof(uint32_t)]);
					}
					node->_86B4B0(0x1A);
					paramF(0xA4) = bcVec[0];
					paramF(0xA8) = bcVec[1];
					paramF(0xAC) = bcVec[2];
					node->_86B4B0(0x1D);
					paramW(0xD0) = paramW(0xA4);
					paramW(0xD4) = paramW(0xA8);
					paramW(0xD8) = paramW(0xAC);
				}
				ScriptThread::CurrentScriptNode = node;
				Helper_57B4E0(thread, 0);
				if (thread->HasCallStackRef())
					goto TAIL;
				if (paramW(0x138) == 0)
				{
					node->_86B4B0(0x25);
					paramW(0x120) = paramW(0x108);
					paramW(0x124) = paramW(0x10C);
					paramW(0x128) = paramW(0x110);
				}
				else
				{
					slotW(0xBC) = 2;
				}
				if ((int)paramW(0x270) < 5 && paramW(0x138) == 0)
				{
					loadVec3(0x114, vE);
					vE[3] = 0.0f;
					v9[3] = 0.0f;
					const float len = sqrtf(vE[0] * vE[0] + vE[1] * vE[1] + vE[2] * vE[2]);
					slotF(0x14C) = len;
					vA[0] = vE[0];
					vA[1] = vE[1];
					vA[2] = vE[2];
					if (1.75f < len)
					{
						node->_86B4B0(0x23);
						vB[0] = paramF(0x108);
						vB[1] = paramF(0x10C);
						vB[2] = paramF(0x110);
						const float inv = 1.0f / slotF(0x14C);
						vD[0] = paramF(0x114) * inv * 2.0f;
						vA[3] = 0.0f;
						vD[1] = paramF(0x118) * inv * 2.0f;
						vD[2] = paramF(0x11C) * inv * 2.0f;
						vE[0] = vD[0] + vB[0];
						vE[1] = vD[1] + vB[1];
						vD[3] = 0.0f;
						vE[2] = vD[2] + vB[2];
						vE[3] = 0.0f;
						v6[3] = 0.0f;
						v6[0] = vE[0];
						v6[1] = vE[1];
						v6[2] = vE[2];
						paramF(0x108) = v6[0];
						paramF(0x10C) = v6[1];
						paramF(0x110) = v6[2];
					}
				}
				if (paramW(0x88) == 0)
				{
					int buf58[1] = {(int)paramW(0x294)};
					ScriptThread::CurrentScriptNode = node;
					Helper_58ABA0(thread, buf58);
					if (thread->HasCallStackRef())
						goto TAIL;
					ScriptThread::CurrentScriptNode = node;
					Helper_592860(thread, 0);
					if (thread->HasCallStackRef())
						goto TAIL;
				}
				if ((int)paramW(0x294) == 0)
				{
					if (paramW(0x36C) == 0)
					{
						int buf588[1] = {(int)paramW(0x294)};
						ScriptThread::CurrentScriptNode = node;
						Helper_588390(thread, buf588);
						slotW(0x164) = buf588[0];
						if (thread->HasCallStackRef())
							goto TAIL;
						if (paramW(0x378) != 0)
						{
							ScriptThread::CurrentScriptNode = node;
							Helper_592860(thread, 0);
							if (thread->HasCallStackRef())
								goto TAIL;
						}
						if (slotW(0x164) == 0)
						{
							SendScript(node29C, -57, nullptr);
						}
						else
						{
							int buf575[2] = {1, 1};
							ScriptThread::CurrentScriptNode = node;
							Helper_575FA0(thread, buf575);
						}
						if (thread->HasCallStackRef())
							goto TAIL;
						{
							int buf573[2] = {1, 1};
							ScriptThread::CurrentScriptNode = node;
							Helper_5734A0(thread, buf573);
						}
						if (thread->HasCallStackRef())
							goto TAIL;
					}
					else
					{
						slotW(0xBC) = 2;
					}
				}
				node->_86B4B0(0x54);
				paramW(0x270) = paramW(0x270) + 1;
			}
			else if (mode == 1)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_59BC70(thread, 0);
				if (thread->HasCallStackRef())
					goto TAIL;
				node->_86B4B0(0x25);
				paramW(0x120) = paramW(0x108);
				paramW(0x124) = paramW(0x10C);
				paramW(0x128) = paramW(0x110);
				ScriptThread::CurrentScriptNode = node;
				Helper_592860(thread, 0);
				if (thread->HasCallStackRef())
					goto TAIL;
			}
			else if (mode == 2)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_572B60(thread, 0);
				if (thread->HasCallStackRef())
					goto TAIL;
				node->_86B4B0(0x25);
				paramW(0x120) = paramW(0x108);
				paramW(0x124) = paramW(0x10C);
				paramW(0x128) = paramW(0x110);
				int buf571[1] = {(int)paramW(0x294)};
				ScriptThread::CurrentScriptNode = node;
				Helper_571E80(thread, buf571);
				if (buf571[0] == 0)
					slotW(0xBC) = 2;
			}
			loadVec3(0x108, vE);
			vE[3] = 0.0f;
			vD[3] = 0.0f;
			vD[0] = vE[0];
			vD[1] = vE[1];
			vD[2] = vE[2];
			if (0.0f < vE[2] * vE[2] + vE[1] * vE[1] + vE[0] * vE[0])
			{
				node->_86B4B0(10);
				fillZero(v6);
				paramF(0x5C) = v6[0];
				paramF(0x60) = v6[1];
				paramF(0x64) = v6[2];
			}
			node->_86B4B0(0x1D);
			vA[0] = paramF(0x12C);
			vA[1] = paramF(0x130);
			vA[2] = paramF(0x134);
			vB[0] = paramF(0xA4);
			vB[1] = paramF(0xA8);
			vB[2] = paramF(0xAC);
			{
				const float scale84 = paramF(0x84);
				vD[0] = paramF(0x108) * scale84 + vB[0];
				vA[3] = 0.0f;
				vD[1] = paramF(0x10C) * scale84 + vB[1];
				vD[2] = paramF(0x110) * scale84 + vB[2];
				vE[0] = vA[0] + vD[0];
				vE[1] = vA[1] + vD[1];
				vE[2] = vA[2] + vD[2];
				vE[3] = 0.0f;
				vD[3] = 0.0f;
				v6[3] = 0.0f;
				v6[0] = vE[0];
				v6[1] = vE[1];
				v6[2] = vE[2];
				paramF(0xD0) = v6[0];
				paramF(0xD4) = v6[1];
				paramF(0xD8) = v6[2];
			}
			if ((int)paramW(0x294) == 0)
			{
				int buf573[2] = {1, 1};
				ScriptThread::CurrentScriptNode = node;
				Helper_5734A0(thread, buf573);
				if (thread->HasCallStackRef())
					goto TAIL;
			}
		}
		{
			int flagBuf[1] = {0};
			ScriptThread::CurrentScriptNode = node;
			Helper_57DBD0(thread, flagBuf);
		}
		if (!thread->HasCallStackRef())
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_576730(thread, 0);
		}
	TAIL:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: quat-from-two-vectors helper @0x6294B0 (cdecl
	//  (thread, float buf[10]); thread unused natively): builds
	//  the rotation quaternion taking buf[4..6] to buf[7..9] —
	//  cross = a x b, angle = asin(|cross| clamped to [-1,1])
	//  flipped to pi-angle when the dot product is negative
	//  (@0x465C90 CRT asin leaf, libm asinf substituted per the
	//  Helper_465C90 precedent), half-angle via the sin/cos
	//  leaves (@0x465AA0/@0x4659A0), result stored to buf[0..3]
	//  (identity (0,0,0,1) when |cross| < 0.0001). Called by
	//  Helper_576730 (torso/legs orient blends under
	//  CommonScriptNode) and Helper_586CE0 (Bip/dir align).
	static void Helper_6294B0(ScriptThread*, float* buf)
	{
		if (!buf)
			return;
		const float cx = buf[5] * buf[9] - buf[6] * buf[8];
		const float cz = buf[4] * buf[8] - buf[5] * buf[7];
		const float cy = buf[6] * buf[7] - buf[4] * buf[9];
		const float len = sqrtf(cx * cx + cy * cy + cz * cz);
		if (len < 0.0001f)
		{
			buf[0] = 0.0f;
			buf[1] = 0.0f;
			buf[2] = 0.0f;
			buf[3] = 1.0f;
			return;
		}
		float clamped = len;
		if (clamped > 1.0f)
			clamped = 1.0f;
		else if (clamped < -1.0f)
			clamped = -1.0f;
		float angle = asinf(clamped);
		if (buf[4] * buf[7] + buf[5] * buf[8] + buf[6] * buf[9] < 0.0f)
			angle = 3.1415927f - angle;
		const float half = angle * -0.5f;
		float c = Helper_4659A0(half);
		if (!(1.1920929e-07f <= (c < 0.0f ? -c : c)))
			c = 0.0f;
		float s = Helper_465AA0(half);
		if (!(1.1920929e-07f <= (s < 0.0f ? -s : s)))
			s = 0.0f;
		const float invLen = 1.0f / len;
		buf[0] = s * cx * invLen;
		buf[1] = cy * invLen * s;
		buf[2] = cz * invLen * s;
		buf[3] = c;
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_physic_ctrl", "Node", false, true);
		
		inst->AddMember(0xd51, nullptr, 0);
		inst->AddMember(0x1549, nullptr, 0);
		inst->AddMember(0x1601, (char*)"0.000000", 0);
		inst->AddMember(0x1602, nullptr, 0);
		inst->AddMember(0x156d, (char*)"false", 0);
		inst->AddMember(0x1543, nullptr, 0);
		inst->AddMember(0x1545, nullptr, 0);
		inst->AddMember(0x1548, nullptr, 0);
		inst->AddMember(0x1546, nullptr, 0);
		inst->AddMember(0x1603, nullptr, 0);
		inst->AddMember(0x1604, nullptr, 0);
		inst->AddMember(0x157b, nullptr, 0);
		inst->AddMember(0x1605, nullptr, 0);
		inst->AddMember(0x1606, nullptr, 0);
		inst->AddMember(0x1607, nullptr, 0);
		inst->AddMember(0x1608, nullptr, 0);
		inst->AddMember(0x1609, (char*)"false", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0xa64, (char*)"0.040000", 0);
		inst->AddMember(0xadc, (char*)"0", 0);
		inst->AddMember(0x15b7, (char*)"false", 0);
		inst->AddMember(0x15f7, (char*)"false", 0);
		inst->AddMember(0x160a, (char*)"0.000000", 0);
		inst->AddMember(0x15bd, (char*)"0.000000", 0);
		inst->AddMember(0x15bf, (char*)"false", 0);
		inst->AddMember(0x160b, (char*)"false", 0);
		inst->AddMember(0xadf, nullptr, 0);
		inst->AddMember(0xae3, nullptr, 0);
		inst->AddMember(0xbee, nullptr, 0);
		inst->AddMember(0xae1, nullptr, 0);
		inst->AddMember(0xae5, nullptr, 0);
		inst->AddMember(0x160c, nullptr, 0);
		inst->AddMember(0x160d, (char*)"false", 0);
		inst->AddMember(0x160e, (char*)"0.300000", 0);
		inst->AddMember(0x160f, (char*)"0.000000", 0);
		inst->AddMember(0x69c, nullptr, 0);
		inst->AddMember(0x1547, nullptr, 0);
		inst->AddMember(0x1544, nullptr, 0);
		inst->AddMember(0x1565, nullptr, 0);
		inst->AddMember(0x1610, nullptr, 0);
		inst->AddMember(0x1611, nullptr, 0);
		inst->AddMember(0x69a, nullptr, 0);
		inst->AddMember(0x699, nullptr, 0);
		inst->AddMember(0x1612, nullptr, 0);
		inst->AddMember(0xade, (char*)"true", 0);
		inst->AddMember(0x15da, nullptr, 0);
		inst->AddMember(0x15db, nullptr, 0);
		inst->AddMember(0xae0, nullptr, 0);
		inst->AddMember(0xae2, nullptr, 0);
		inst->AddMember(0xae4, nullptr, 0);
		inst->AddMember(0xae6, nullptr, 0);
		inst->AddMember(0xadd, nullptr, 0);
		inst->AddMember(0x1613, nullptr, 0);
		inst->AddMember(0x1614, nullptr, 0);
		inst->AddMember(0x154b, nullptr, 0);
		inst->AddMember(0x1615, nullptr, 0);
		inst->AddMember(0x1553, nullptr, 0);
		inst->AddMember(0x156a, nullptr, 0);
		inst->AddMember(0x8bb, nullptr, 0);
		inst->AddMember(0x69b, nullptr, 0);
		inst->AddMember(0x1616, nullptr, 0);
		inst->AddMember(0x15d6, (char*)"false", 0);
		inst->AddMember(0x1617, (char*)"100.000000", 0);
		inst->AddMember(0x1618, (char*)"false", 0);
		inst->AddMember(0x1619, nullptr, 0);
		inst->AddMember(0x161a, (char*)"0", 0);
		inst->AddMember(0x161b, nullptr, 0);
		inst->AddMember(0x161c, (char*)"0.500000", 0);
		inst->AddMember(0x161d, (char*)"0.500000", 0);
		inst->AddMember(0x161e, nullptr, 0);
		inst->AddMember(0x161f, nullptr, 0);
		inst->AddMember(0x1620, nullptr, 0);
		inst->AddMember(0x1621, nullptr, 0);
		inst->AddMember(0x1622, nullptr, 0);
		inst->AddMember(0x1623, (char*)"false", 0);
		inst->AddMember(0x1624, (char*)"false", 0);
		inst->AddMember(0x7eb, nullptr, 0);
		inst->AddMember(0x69d, nullptr, 0);
		inst->AddMember(0xaf4, nullptr, 0);
		inst->AddMember(0x1625, nullptr, 0);
		inst->AddMember(0x1626, nullptr, 0);
		inst->AddMember(0xa2a, nullptr, 0);
		inst->AddMember(0x1627, nullptr, 0);
		inst->AddMember(0x1628, nullptr, 0);
		inst->AddMember(0x1629, (char*)"5", 0);
		inst->AddMember(0x162a, (char*)"0.000000", 0);
		inst->AddMember(0x162b, (char*)"2", 0);
		inst->AddMember(0x162c, (char*)"0", 0);
		inst->AddMember(0x15c0, (char*)"false", 0);
		inst->AddMember(0x15be, (char*)"true", 0);
		inst->AddMember(0x162d, (char*)"false", 0);
		inst->AddMember(0x162e, (char*)"false", 0);
		inst->AddMember(0xbd2, (char*)"2.000000", 0);
		inst->AddMember(0xaf6, (char*)"0", 0);
		inst->AddMember(0x1552, (char*)"true", 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0x162f, nullptr, 0);
		inst->AddMember(0x11ac, nullptr, 0);
		inst->AddMember(0x1630, nullptr, 0);
		inst->AddMember(0x1542, (char*)"true", 0);
		inst->AddMember(0xcdb, (char*)"false", 0);
		inst->AddMember(0x1631, (char*)"0", 0);
		inst->AddMember(0x1632, (char*)"false", 0);
		inst->AddMember(0x1633, (char*)"false", 0);
		inst->AddMember(0x144, (char*)"false", 0);
		inst->AddMember(0x798, nullptr, 0);
		inst->AddMember(0x799, nullptr, 0);
		inst->AddMember(0x79a, nullptr, 0);
		inst->AddMember(0x79b, nullptr, 0);
		inst->AddMember(0x79d, (char*)"false", 0);
		inst->AddMember(0x1566, (char*)"false", 0);
		inst->AddMember(0x1634, nullptr, 0);
		inst->AddMember(0x1635, nullptr, 0);
		inst->AddMember(0x1636, nullptr, 0);
		inst->AddMember(0x1637, (char*)"0", 0);
		inst->AddMember(0x9ab, nullptr, 0);
		inst->AddMember(0x1638, nullptr, 0);
		inst->AddMember(0x15d9, nullptr, 0);
		inst->AddMember(0x1541, (char*)"false", 0);
		inst->AddMember(0x1639, nullptr, 0);
		inst->AddMember(0x163a, (char*)"5", 0);
		inst->AddMember(0x163b, (char*)"false", 0);
		inst->AddMember(0x154c, nullptr, 0);
		inst->AddMember(0x163c, nullptr, 0);
		inst->AddMember(0x163d, (char*)"0", 0);
		inst->AddMember(0x163e, (char*)"0", 0);
		inst->AddMember(0x163f, (char*)"false", 0);
		inst->AddMember(0x1640, (char*)"false", 0);
		inst->AddMember(0x1641, (char*)"false", 0);
		inst->AddMember(0x1642, (char*)"false", 0);
		inst->AddMember(0x1643, nullptr, 0);
		inst->AddMember(0x1644, (char*)"0", 0);
		inst->AddMember(0x7a6, (char*)"false", 0);
		inst->AddMember(0x1645, (char*)"false", 0);
		inst->AddMember(0x1646, (char*)"false", 0);
		inst->AddMember(0xaea, (char*)"false", 0);
		//  *(inst+0x60) = FUN_00571A70 (field_60, objdump @0x5A0838:
		//  movl $0x571a70,0x60(%esi) interleaved with the first AddMember).
		inst->SetField60(&Handler_571A70);

		//  Method registrations in @0x5A07F0 (objdump; AddMethod @48A690):
		//  0x11E (@571DF0/@588360), 0x11F (@57DCF0/@57E6A0),
		//  0x13A (@571A70/@579E70), 0x13B (@571A70/@571C80),
		//  0x13C (@571A70/@571AE0), 0x13D (@571A70/@571C50),
		//  0x1A0 (@57DCF0/@57DFD0), 0x1D7 (@571A70/@571D70),
		//  0x24F (@57DCF0/@57E910), 0x31E (@57DCF0/@57E710),
		//  0x334 (@57DCF0/@57F820), 0x523 (@57DCF0/@57EA20),
		//  0x5A2 (@57DCF0/@595F90), 0x5A9 (@57DCF0/@57E7A0),
		//  0x5AB (@57DCF0/@57E760), 0x5AC (@57DCF0/@57E6D0),
		//  0x5B7 (@57DCF0/@58DAD0), 0x5F1 (@57DCF0/@57E840),
		//  0x60E (@57DCF0/@59C740), 0x610 (@57DCF0/@58CD40),
		//  0x63E (@57DCF0/@57E7E0), 0x63F (@57DCF0/@57E800),
		//  0x640 (@57DCF0/@58CDB0). All 23 method registrations
		//  are ported here (large states @57DFD0/@57EA20/@595F90/
		//  @58DAD0/@59C740/@58CDB0 ported alongside their helper
		//  closure; see the DEVIATION notes on Helper_588390 /
		//  Helper_592860 for the list380 op9 skips).
		inst->AddMethod(0x11e, &Handler_571DF0, &State_588360);
		inst->AddMethod(0x11f, &Handler_57DCF0, &State_57E6A0);
		inst->AddMethod(0x13a, &Handler_571A70, &State_579E70);
		inst->AddMethod(0x13b, &Handler_571A70, &State_571C80);
		inst->AddMethod(0x13c, &Handler_571A70, &State_571AE0);
		inst->AddMethod(0x13d, &Handler_571A70, &State_571C50);
		inst->AddMethod(0x1a0, &Handler_57DCF0, &State_57DFD0);
		inst->AddMethod(0x1d7, &Handler_571A70, &State_571D70);
		inst->AddMethod(0x24f, &Handler_57DCF0, &State_57E910);
		inst->AddMethod(0x31e, &Handler_57DCF0, &State_57E710);
		inst->AddMethod(0x334, &Handler_57DCF0, &State_57F820);
		inst->AddMethod(0x523, &Handler_57DCF0, &State_57EA20);
		inst->AddMethod(0x5a2, &Handler_57DCF0, &State_595F90);
		inst->AddMethod(0x5a9, &Handler_57DCF0, &State_57E7A0);
		inst->AddMethod(0x5ab, &Handler_57DCF0, &State_57E760);
		inst->AddMethod(0x5ac, &Handler_57DCF0, &State_57E6D0);
		inst->AddMethod(0x5b7, &Handler_57DCF0, &State_58DAD0);
		inst->AddMethod(0x5f1, &Handler_57DCF0, &State_57E840);
		inst->AddMethod(0x60e, &Handler_57DCF0, &State_59C740);
		inst->AddMethod(0x610, &Handler_57DCF0, &State_58CD40);
		inst->AddMethod(0x63e, &Handler_57DCF0, &State_57E7E0);
		inst->AddMethod(0x63f, &Handler_57DCF0, &State_57E800);
		inst->AddMethod(0x640, &Handler_57DCF0, &State_58CDB0);

		//  Local registrations in @0x5A07F0 (objdump; AddLocal
		//  @48A700, 47 pushes after the last AddMethod):
		//  (@571A70, null), (@571DF0, null), then 45 typed
		//  @57DCF0 locals in push order: tQUATERNION
		//  (A3CE98), tVECTOR (A3CEB4), tEntity (A3CEE0),
		//  tTRUTH (A3CEC4), tINTEGER (A3CEB8), tEntity,
		//  tEntity, tVECTOR x3, tQUATERNION, tTRUTH,
		//  tNUMBER, tTRUTH, tVECTOR, tQUATERNION, tVECTOR,
		//  tNUMBER x2, tVECTOR, tNUMBER, tTRUTH, tNUMBER
		//  x2, tINTEGER, tTRUTH x2, tNUMBER, tVECTOR x3,
		//  tINTEGER, tNUMBER x2, tVECTOR, tQUATERNION,
		//  tVECTOR, tQUATERNION, tVECTOR x2, tNUMBER,
		//  tTRUTH, tVECTOR, tTRUTH x2.
		inst->AddLocal(&Handler_571A70, nullptr);
		inst->AddLocal(&Handler_571DF0, nullptr);
		inst->AddLocal(&Handler_57DCF0, tQUATERNION);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tEntity);
		inst->AddLocal(&Handler_57DCF0, tTRUTH);
		inst->AddLocal(&Handler_57DCF0, tINTEGER);
		inst->AddLocal(&Handler_57DCF0, tEntity);
		inst->AddLocal(&Handler_57DCF0, tEntity);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tQUATERNION);
		inst->AddLocal(&Handler_57DCF0, tTRUTH);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tTRUTH);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tQUATERNION);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tTRUTH);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tINTEGER);
		inst->AddLocal(&Handler_57DCF0, tTRUTH);
		inst->AddLocal(&Handler_57DCF0, tTRUTH);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tINTEGER);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tQUATERNION);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tQUATERNION);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tNUMBER);
		inst->AddLocal(&Handler_57DCF0, tTRUTH);
		inst->AddLocal(&Handler_57DCF0, tVECTOR);
		inst->AddLocal(&Handler_57DCF0, tTRUTH);
		inst->AddLocal(&Handler_57DCF0, tTRUTH);
		
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_physic_ctrl::Create();