class camera_basic_ai : public Scriptbaked
{
public:
	//  Purpose: float sine polynomial (@0x465AA0, same leaf as
	//  camera_system): sign/fold by pi, tiny-angle shortcut, else
	//  sign * r * poly(r^2) in ST0. Used for the half-angle terms in
	//  the direction-quat states 0x35C (@0x4AE9C0/@0x4B0300).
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
	//  sine leaf above; pairs with Helper_465AA0 for half-angles.
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Purpose: quaternion slerp (@0x46C070; same helper as
	//  camera_system): interpolates q0 -> q1 by t, stored over q1,
	//  flipping q1's sign on negative dot. Native acos/sin leaves
	//  replaced by libm acosf/sinf (documented deviation there too).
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

	//  Purpose: read one parameters word (byte offset) of a node;
	//  zero when the node or its parameters are missing (port guard,
	//  native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	//  Purpose: true when the pointer is a node currently in the
	//  asset manager's node lists. Guards Node-valued slot reads:
	//  template nodes hit by init_cache's start walk still carry
	//  serialized ids/small ints in Node slots (observed 0x60,
	//  0x102195) where native holds resolved pointers;
	//  master_mission_ctrl IsRegisteredNode precedent.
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

	static Node* ParamNode(Node* node, int byteOffset)
	{
		Node* result = (Node*)(uintptr_t)ParamWord(node, byteOffset);
		return IsRegisteredNode(result) ? result : nullptr;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (camera_system PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (IsRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll a Node*-valued property (@0x86A6A0
	//  GetScriptEntityPropertyValue) and return it as a Node*.
	static Node* PollPropNode_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (IsRegisteredNode(node))
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		Node* result = (Node*)(uintptr_t)word;
		return IsRegisteredNode(result) ? result : nullptr;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (camera_system SendScript).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (IsRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: AddScriptProperty (@0x869EA0) with the null guards
	//  the inline Node::AddScriptProperty lacks (port-side);
	//  stores one word property on the target node.
	static void AddProp869EA0(Node* node, int propertyIndex, uint32_t value)
	{
		if (node && node->m_ScriptEntity)
			node->AddScriptPropertyWord(propertyIndex, (const uint32_t)value);
	}

	//  Purpose: quat normalize in place (x87 length + 1/len scale
	//  used throughout the direction/orientation snapshots here):
	//  q[i] *= 1/sqrt(q0^2+q1^2+q2^2+q3^2).
	static void NormalizeQuat(float* q)
	{
		const float inv = 1.0f / sqrtf(q[3] * q[3] + q[2] * q[2] + q[1] * q[1] + q[0] * q[0]);
		q[0] *= inv;
		q[1] *= inv;
		q[2] *= inv;
		q[3] *= inv;
	}

	//  Purpose: convert a vec3 from local to world space through
	//  an owner node (@0x88C900 wrapper -> @0x88BDE0
	//  ConvertToWorldSpace, w forced 0 in the native wrapper):
	//  out3 = owner->ConvertToWorldSpace(in3). Null owner copies
	//  the input through (port guard, native dereferences).
	static void ConvertVecToWorld(Node* owner, const float* in3, float* out3)
	{
		Vector4f inVec(in3[0], in3[1], in3[2], 0.0f);
		Vector4f outVec = inVec;
		if (owner)
			owner->ConvertToWorldSpace(outVec, inVec);
		const float* of = (const float*)&outVec;
		out3[0] = of[0];
		out3[1] = of[1];
		out3[2] = of[2];
	}

	//  Purpose: quat convention transform + normalize (@0x62A550,
	//  cdecl (thread, quat4)): normalizes the quat in place with a
	//  component permutation selected by CommonScriptNode
	//  params+0x54 (callers set CurrentScriptNode to Common first,
	//  as native does): nonzero -> cyclic [q1,q2,q3,q0]; zero ->
	//  [q1,q0,q3,q2] (the native negated-quat x (0,0,1,0) product,
	//  collapsed to the resulting signed permutation). Runs when
	//  a facing quat is applied in states 0x35C.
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

	//  Purpose: build the facing quat for a direction diff
	//  (states 0x35C @0x4AE9C0 tail / @0x4B0300 tail, SSE+x87 in
	//  native): diff is normalized when its length squared is
	//  nonzero; dz >= 0.999999 ([0x9BE4CC]) yields the identity
	//  quat, dz <= -0.999999 ([0x9BE4C8]) yields the native literal
	//  (cos(-pi/2), dy, 0, dy); otherwise half = acosf(dz) * -0.5
	//  ([0x9B3B50]), C/S are the native cos/sin leaves, and the
	//  quat is the Z->dir axis-angle quat
	//  (-dy*invXZ*S, dx*invXZ*S, 0, C) with invXZ over the
	//  normalized dx,dy (zeroed when that length is at the native
	//  epsilon [0x9BE4B8]). The native component shuffles are
	//  collapsed to this equivalent vector form (deviation).
	static void QuatFromDir(const float* diff, float* quat)
	{
		const float lenSq = diff[0] * diff[0] + diff[1] * diff[1] + diff[2] * diff[2];
		if (lenSq == 0.0f)
		{
			quat[0] = 0.0f;
			quat[1] = 0.0f;
			quat[2] = 0.0f;
			quat[3] = 1.0f;
			return;
		}
		const float invLen = 1.0f / sqrtf(lenSq);
		const float dx = diff[0] * invLen;
		const float dy = diff[1] * invLen;
		const float dz = diff[2] * invLen;
		if (dz >= 0.999999f)
		{
			quat[0] = 0.0f;
			quat[1] = 0.0f;
			quat[2] = 0.0f;
			quat[3] = 1.0f;
			return;
		}
		if (dz <= -0.999999f)
		{
			quat[0] = Helper_4659A0(-1.5707964f);
			quat[1] = dy;
			quat[2] = 0.0f;
			quat[3] = dy;
			return;
		}
		const float half = acosf(dz) * -0.5f;
		const float cosH = Helper_4659A0(half);
		const float sinH = Helper_465AA0(half);
		const float lenXZ = sqrtf(dx * dx + dy * dy);
		const float invXZ = (lenXZ <= 1.1920929e-07f) ? 0.0f : 1.0f / lenXZ;
		quat[0] = -dy * invXZ * sinH;
		quat[1] = dx * invXZ * sinH;
		quat[2] = 0.0f;
		quat[3] = cosH;
	}

	//  Purpose: pick this frame's delta time (helper @0x4ADE30,
	//  also inlined in handlers C/D): RealTimePassed when
	//  params+0x24 is nonzero, else TimePassed, written to *out.
	static void Helper_4ADE30(float* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		const bool realTime = node && node->m_Parameters &&
			node->m_Parameters[0x24 / sizeof(uint32_t)] != 0;
		*out = realTime ? Scene::RealTimePassed : Scene::TimePassed;
	}

	//  Purpose: store one script property of a camera node
	//  (@0x4ADB10, reached through the SecuROM thunk at
	//  0x47A1B6 -> body @0x4ADB15): journals property 0xB via
	//  StoreProperty (@0x86A3C0, tNUMBER) then assigns the node's
	//  +0xB4 float (Camera::m_Fov, camera_root precedent). Runs
	//  when handler D applies the computed FOV in its 0x70 stage.
	static void Helper_4ADB10(Node* cameraNode, float value)
	{
		if (!cameraNode)
			return;
		cameraNode->StoreProperty(0xB, &reinterpret_cast<Camera*>(cameraNode)->m_Fov, tNUMBER);
		reinterpret_cast<Camera*>(cameraNode)->m_Fov = value;
	}

	//  Purpose: helper @0x4ADDC0 (real body in GOG; the old dump
	//  only had the SecuROM thunk jmp *0x12B07CC): clears params+0x08
	//  (_86B4B0(0)) and params+0x10 (_86B4B0(2)), resolves the
	//  parent's child named "DummyCamCtrl" ([0x9BE4D0]) with
	//  FindNode_Impl (@0x88EB60) into params+0x18 (_86B4B0(4)), then
	//  sets *out = 1 unless the thread holds a saved callstack ref
	//  ([thread+0x3C]). Invoked by State_4B2470 (method 0x13A); a
	//  nonzero *out pairs Handler_4ADB50 -> Handler_4B22E0 via
	//  StoreMethodInformation.
	static void Helper_4ADDC0(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(0);
		parameters[0x08 / sizeof(uint32_t)] = 0;
		node->_86B4B0(2);
		parameters[0x10 / sizeof(uint32_t)] = 0;

		int findArgs[2] = {0, (int)(uintptr_t)"DummyCamCtrl"};
		if (node->m_Parent)
			node->m_Parent->FindNode_Impl(findArgs);

		node->_86B4B0(4);
		parameters[0x18 / sizeof(uint32_t)] = (uint32_t)findArgs[0];

		if (thread->HasCallStackRef())
			return;
		*out = 1;
	}

	//  Purpose: angle between the parent node's world position
	//  and this node's converted params+0x60 offset (helper
	//  @0x4AE7B0, cdecl (thread, outFloat)): owner =
	//  params+0x5C node, conv = owner ConvertToWorldSpace of
	//  params+0x60 vec3 (@0x88C900), wp = parent (@+0x40)
	//  GetWorldPos, diff = wp - conv, out = acosf(L/sqrt(L*L+1))
	//  with L = |diff| (native acos leaf @0x465C80 replaced by
	//  libm acosf). When thread+0x3C is set it returns without
	//  storing (native gate after the length computation).
	static void Helper_4AE7B0(ScriptThread* thread, float* outAngle)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};

		Vector4f wp(0.0f, 0.0f, 0.0f, 0.0f);
		if (node->m_Parent)
			node->m_Parent->GetWorldPos(wp);
		const float* wf = (const float*)&wp;

		const float in3[3] = {paramF(0x60), paramF(0x64), paramF(0x68)};
		float conv[3] = {0.0f, 0.0f, 0.0f};
		ConvertVecToWorld(ParamNode(node, 0x5C), in3, conv);

		const float d0 = wf[0] - conv[0];
		const float d1 = wf[1] - conv[1];
		const float d2 = wf[2] - conv[2];
		const float len = sqrtf(d2 * d2 + d1 * d1 + d0 * d0);

		if (thread->HasCallStackRef())
			return;
		*outAngle = acosf(len / sqrtf(len * len + 1.0f));
	}

	//  Purpose: resolve/link this camera node's rig nodes and
	//  copy the pose between the linked nodes (helper @0x4ADE70,
	//  cdecl (thread, buf3)): buf = {outFlag, primaryNodeWord,
	//  secondaryNodeWord} (callers C/D/init and state 0x35B pass
	//  {pack, params+0x80, params+0x84}). Sets params+0x08 to
	//  buf[1] or Common params+0x84 (_86B4B0(0)), polls params+0x0C
	//  prop 0x1D into the saved ebp node, then branches on whether
	//  params+0x08 HasPropertyId(Cache params+0x154) and its prop
	//  0x623 is nonzero: linked path stores prop 0x623 into
	//  params+0x0C (_86B4B0(1)) and reparents params+0x18 to Cache
	//  params+0x260; fallback path reparents params+0x18 to
	//  params+0x08, zeroes its pos, sets Common params+0x2C orient,
	//  copies pos/orient through the nodes polled by props
	//  0x1B/0x1D of params+0x18, AddScriptProperty 0x2A=0 and sets
	//  params+0x0C = params+0x18 node. Both paths then trigger
	//  0x164 on params+0x0C when params+0x08 changed (gate return).
	//  Then params+0x10 = buf[2] (or params+0x0C prop 0x1B poll
	//  when buf[2]==0 and params+0x0C HasPropertyId(Cache
	//  params+0x158), else *buf=0/return); when the
	//  params+0x0C prop 0x16D0 node differs from params+0x14 it
	//  pose-syncs (world pos/orient from parent or params+0x14,
	//  then local pos/orient from the ebp node or the zero vector
	//  + Common orient), journals _86B4B0(3), stores the 0x16D0
	//  node into params+0x14 and applies its normalized orient.
	//  Tail: AddScriptProperty 0/1/2 + CallPropertySetter 0x16D0
	//  mirror params+0x08/0x0C/0x10/0x14 onto params+0x18, trigger
	//  0x690 then 0x43B (x2, original params+0x08 second) on
	//  params+0x18 with gates between, and set *buf=1.
	static void Helper_4ADE70(ScriptThread* thread, uint32_t* buf)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return ParamNode(node, byteOffset);
		};
		auto getSEProp = [&](Node* target, int propertyId) -> uint32_t
		{
			uint32_t out = 0;
			if (target)
				target->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
			return out;
		};
		auto hasProperty = [&](Node* target, uint32_t propertyId) -> uint32_t
		{
			//  HasPropertyId(int* args) takes {out, propertyId}: two words.
			int args[2] = { 0, (int)propertyId };
			if (target)
				target->HasPropertyId(args);
			return (uint32_t)args[0];
		};
		auto commonOrient = [&]() -> float*
		{
			static float commonVec[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			Node* common = CommonScriptNode;
			for (int i = 0; i < 4; ++i)
				commonVec[i] = common && common->m_Parameters
					? *(float*)&common->m_Parameters[(0x2C + i * 4) / sizeof(uint32_t)]
					: 0.0f;
			return commonVec;
		};
		auto setPosZero = [&](Node* target)
		{
			if (target)
			{
				Vector4f zero(0.0f, 0.0f, 0.0f, 0.0f);
				target->SetPos(zero);
			}
		};
		auto setOrientCommon = [&](Node* target)
		{
			if (target)
				target->SetOrient(*reinterpret_cast<Orientation*>(commonOrient()));
		};

		const uint32_t origParams8 = paramW(0x8);

		//  params+0x08 = buf[1] or Common params+0x84 (_86B4B0(0)).
		node->_86B4B0(0);
		paramW(0x8) = buf[1] ? buf[1] : ParamWord(CommonScriptNode, 0x84);

		//  ebp node: params+0x0C prop 0x1D poll (0 when unset).
		Node* ebpNode = nullptr;
		if (paramW(0xC) != 0)
		{
			uint32_t polled = 0;
			PollWord_869E80(paramNode(0xC), 0x1D, polled);
			ebpNode = (Node*)(uintptr_t)polled;
		}

		const uint32_t has154 = hasProperty(paramNode(0x8), ParamWord(CacheScriptNode, 0x154));
		uint32_t prop623 = (has154 != 0) ? getSEProp(paramNode(0x8), 0x623) : 0;

		if (has154 != 0 && prop623 != 0)
		{
			prop623 = getSEProp(paramNode(0x8), 0x623);
			node->_86B4B0(1);
			paramW(0xC) = prop623;
			Node* params18 = paramNode(0x18);
			if (params18)
				params18->SetParent(ParamNode(CacheScriptNode, 0x260));
		}
		else
		{
			//  Fallback: reparent params+0x18 to params+0x08 and
			//  reset/copy its pose through the polled link nodes.
			Node* params18 = paramNode(0x18);
			Node* params8 = paramNode(0x8);
			if (params18)
				params18->SetParent(params8);
			setPosZero(params18);
			setOrientCommon(params18);

			uint32_t polled = 0;
			PollWord_869E80(params18, 0x1B, polled);
			setPosZero((Node*)(uintptr_t)polled);
			PollWord_869E80(params18, 0x1B, polled);
			setOrientCommon((Node*)(uintptr_t)polled);
			PollWord_869E80(params18, 0x1D, polled);
			setPosZero((Node*)(uintptr_t)polled);
			PollWord_869E80(params18, 0x1D, polled);
			setOrientCommon((Node*)(uintptr_t)polled);

			uint32_t zeroWord = 0;
			AddProp869EA0(params18, 0x2A, zeroWord);
			node->_86B4B0(1);
			paramW(0xC) = (uint32_t)(uintptr_t)params18;
		}

		if (paramW(0x8) != origParams8)
		{
			Node* paramsC = paramNode(0xC);
			if (paramsC)
				paramsC->TriggerGlobalScript(0x164, nullptr);
			if (thread->HasCallStackRef())
				return;
		}

		uint32_t params10Value;
		if (buf[2] != 0)
		{
			node->_86B4B0(2);
			params10Value = buf[2];
		}
		else
		{
			const uint32_t has158 = hasProperty(paramNode(0xC), ParamWord(CacheScriptNode, 0x158));
			if (has158 == 0)
			{
				buf[0] = 0;
				return;
			}
			uint32_t polled = 0;
			PollWord_869E80(paramNode(0xC), 0x1B, polled);
			node->_86B4B0(2);
			params10Value = polled;
		}
		paramW(0x10) = params10Value;

		const uint32_t prop16D0 = getSEProp(paramNode(0xC), 0x16D0);
		if (paramW(0x14) != prop16D0)
		{
			Node* linkNode = (Node*)(uintptr_t)prop16D0;
			if (paramW(0x14) != 0)
			{
				//  params+0x14 present: sync pose from it.
				Node* fromNode = paramNode(0x14);
				Vector4f wp;
				if (fromNode)
					fromNode->GetWorldPos(wp);
				else
					wp = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
				if (linkNode)
				{
					int wpWords[4];
					const float* wf = (const float*)&wp;
					for (int i = 0; i < 4; ++i)
						wpWords[i] = *(int*)&wf[i];
					linkNode->SetWorldPos(wpWords);
				}
				if (thread->HasCallStackRef())
					return;

				linkNode = (Node*)(uintptr_t)getSEProp(paramNode(0xC), 0x16D0);
				int woWords[4] = {0, 0, 0, 0};
				if (fromNode)
					fromNode->GetWorldOrient(woWords);
				if (linkNode)
					linkNode->SetWorldOrient(*reinterpret_cast<Orientation*>(woWords));
				if (thread->HasCallStackRef())
					return;

				if (ebpNode)
				{
					uint32_t polled = 0;
					PollWord_869E80(paramNode(0xC), 0x1D, polled);
					Vector4f pos;
					ebpNode->GetPos(pos);
					if (polled)
						((Node*)(uintptr_t)polled)->SetPos(pos);
					PollWord_869E80(paramNode(0xC), 0x1D, polled);
					Orientation orient;
					ebpNode->GetOrient(orient);
					if (polled)
						((Node*)(uintptr_t)polled)->SetOrient(orient);
				}
				else
				{
					uint32_t polled = 0;
					PollWord_869E80(paramNode(0xC), 0x1D, polled);
					Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
					if (tBuiltin)
						tBuiltin->GetZeroVector(zeroVec);
					if (polled)
						((Node*)(uintptr_t)polled)->SetPos(zeroVec);
					PollWord_869E80(paramNode(0xC), 0x1D, polled);
					setOrientCommon((Node*)(uintptr_t)polled);
				}
			}
			else
			{
				//  params+0x14 absent: sync pose from the parent.
				linkNode = (Node*)(uintptr_t)getSEProp(paramNode(0xC), 0x16D0);
				Vector4f wp;
				if (node->m_Parent)
					node->m_Parent->GetWorldPos(wp);
				else
					wp = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
				if (linkNode)
				{
					int wpWords[4];
					const float* wf = (const float*)&wp;
					for (int i = 0; i < 4; ++i)
						wpWords[i] = *(int*)&wf[i];
					linkNode->SetWorldPos(wpWords);
				}
				if (thread->HasCallStackRef())
					return;

				linkNode = (Node*)(uintptr_t)getSEProp(paramNode(0xC), 0x16D0);
				int woWords[4] = {0, 0, 0, 0};
				if (node->m_Parent)
					node->m_Parent->GetWorldOrient(woWords);
				if (linkNode)
					linkNode->SetWorldOrient(*reinterpret_cast<Orientation*>(woWords));
				if (thread->HasCallStackRef())
					return;

				uint32_t polled = 0;
				PollWord_869E80(paramNode(0xC), 0x1D, polled);
				Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				if (polled)
					((Node*)(uintptr_t)polled)->SetPos(zeroVec);
				PollWord_869E80(paramNode(0xC), 0x1D, polled);
				setOrientCommon((Node*)(uintptr_t)polled);
			}

			const uint32_t linkWord = getSEProp(paramNode(0xC), 0x16D0);
			node->_86B4B0(3);
			paramW(0x14) = linkWord;

			Node* linkNode2 = (Node*)(uintptr_t)linkWord;
			Orientation orient;
			if (linkNode2)
				linkNode2->GetOrient(orient);
			else
				orient = Orientation(0.0f, 0.0f, 0.0f, 0.0f);
			float* of = (float*)&orient;
			float normed[4] = {of[0], of[1], of[2], of[3]};
			NormalizeQuat(normed);
			Node* params14 = paramNode(0x14);
			if (params14)
				params14->SetOrient(*reinterpret_cast<Orientation*>(normed));
		}

		//  Tail: mirror the resolved words onto params+0x18.
		Node* params18Node = paramNode(0x18);
		AddProp869EA0(params18Node, 0, paramW(0x8));
		AddProp869EA0(params18Node, 1, paramW(0xC));
		AddProp869EA0(params18Node, 2, paramW(0x10));
		if (params18Node)
		{
			uint32_t value14 = paramW(0x14);
			params18Node->CallPropertySetter(0x16D0, &value14);
			params18Node->TriggerGlobalScript(0x690, nullptr);
		}
		if (thread->HasCallStackRef())
			return;
		if (params18Node)
		{
			uint32_t value8 = paramW(0x8);
			params18Node->TriggerGlobalScript(0x43B, &value8);
		}
		if (thread->HasCallStackRef())
			return;
		if (params18Node)
		{
			uint32_t valueOrig = origParams8;
			params18Node->TriggerGlobalScript(0x43B, &valueOrig);
		}
		if (thread->HasCallStackRef())
			return;
		buf[0] = 1;
	}

	//  Purpose: park thread handler @0x4ADB50 (field_60; thread
	//  handler for method 0x13A): no AdjustStackSize on state 0,
	//  states 1/2 gate pop(2), default pops the callstack; park
	//  epilogue (state=1, sleep flags, scene time, deadline -1).
	//  Runs as this script's background thread between messages.
	static void Handler_4ADB50(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x4B2470, objdump):
	//  asks helper @0x4ADDC0 (thread, &out); when
	//  out is nonzero, StoreMethodInformation (@0x48CE10, phase 0)
	//  pairs Handler_4ADB50 -> Handler_4B22E0 on this node with
	//  GlobalScriptsArray[300] ([0xA3BC54]); always ends with
	//  DecreaseStateMessageCount. Runs once on script start.
	static void State_4B2470(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int out = 0;
		Helper_4ADDC0(thread, &out);
		if (out != 0)
		{
			thread->StoreMethodInformation(&Handler_4ADB50, 0, &Handler_4B22E0,
			                               node,
			                               reinterpret_cast<Scriptbaked*>(GlobalScriptsArray[300]));
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x4ADBC0, objdump):
	//  polls the parent's prop 0xF5 node into params+0x1C
	//  (_86B4B0(5)), then that node's prop 3 word into params+0x20
	//  (_86B4B0(6)); ends with DecreaseStateMessageCount.
	static void State_4ADBC0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		Node* parentF5 = PollPropNode_86A6A0(node->m_Parent, 0xF5);
		node->_86B4B0(5);
		parameters[0x1C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)parentF5;

		uint32_t value = 0;
		PollWord_869E80(parentF5, 3, value);
		node->_86B4B0(6);
		parameters[0x20 / sizeof(uint32_t)] = value;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x4ADC20, objdump):
	//  clears params+0x08/0x0C/0x10/0x14 node words whose node is
	//  tagged for unload (ClearNodePairIfTaggedForUnload @0x629490
	//  under CommonScriptNode, left set as native; journals
	//  _86B4B0(0..3), bailing to the Decrease tail on thread+0x3C
	//  after each), reparents the params+0x18 node to Cache
	//  params+0x260 when its parent is tagged for unload
	//  (GetIsTaggedForUnload @0x88D490), and triggers script 0x4E3
	//  on this node when params+0x08 or params+0x10 is null.
	static void State_4ADC20(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const int offsets[4] = {0x8, 0xC, 0x10, 0x14};

		for (int i = 0; i < 4; ++i)
		{
			uint32_t pair[2] = {0, parameters[offsets[i] / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0((uint32_t)i);
			parameters[offsets[i] / sizeof(uint32_t)] = pair[0];
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		Node* params18 = (Node*)(uintptr_t)parameters[0x18 / sizeof(uint32_t)];
		Node* params18Parent = params18 ? params18->m_Parent : nullptr;
		bool tagged = false;
		if (params18Parent)
			tagged = params18Parent->GetIsTaggedForUnload();
		if (tagged)
		{
			ScriptThread::CurrentScriptNode = node;
			params18->SetParent(ParamNode(CacheScriptNode, 0x260));
		}

		if (parameters[0x8 / sizeof(uint32_t)] == 0 ||
		    parameters[0x10 / sizeof(uint32_t)] == 0)
			node->TriggerGlobalScript(0x4E3, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13D (@0x4ADD70, objdump):
	//  triggers script 0x690 (args null) on the params+0x1C node,
	//  then, when thread+0x3C is clear, triggers 0x43B on the same
	//  node with a buffer holding the params+0x08 word; tail
	//  DecreaseStateMessageCount via jmp.
	static void State_4ADD70(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* target = (Node*)(uintptr_t)parameters[0x1C / sizeof(uint32_t)];

		if (target)
			target->TriggerGlobalScript(0x690, nullptr);
		if (!thread->HasCallStackRef())
		{
			uint32_t buf[1] = {parameters[0x8 / sizeof(uint32_t)]};
			if (target)
				target->TriggerGlobalScript(0x43B, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: thread-B dispatcher handler @0x4B22E0 (methods
	//  0x181/0x1B6/0x1B7/0x1C6/0x1C7/0x1CF/0x2A0/0x2A2/0x390/0x391/
	//  0x4E3/0x56D/0x56F/0x693): state 0 AdjustStackSize(1), stores
	//  the parent node into params+0x14 (_86B4B0(3)), sets state=1
	//  and PushToCallStack (@0x48E700) the local @0x4B21C0 with
	//  GlobalScriptsArray[300]; states 1/2 gate pop(2), 3/4 gate
	//  pop(4), epilogue state=3 + SetSleepTime(-1.0f, false);
	//  pop-exit decrements the stack size by 1.
	static void Handler_4B22E0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			node->_86B4B0(3);
			parameters[0x14 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)node->m_Parent;
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->PushToCallStack(&Local_4B21C0, 0, node,
			                        (void*)GlobalScriptsArray[300]);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		case 3:
		case 4:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(4);
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: dispatcher local @0x4B21C0 (null-typed local of
	//  handler B; jump table @0x4B22C4): state 0 journals
	//  _86B4B0(0x19) and clears params+0x88, then the body selects
	//  the active offset handler by StoreMethodInformation
	//  (@0x48CDF0, phase -1): params+0x7C -> Handler_4AF220 (gate
	//  pop(1) entry state 1), else params+0x78 -> Handler_4B1B40
	//  (gate pop(2) entry state 2); states 3/4 gate pop(4) into the
	//  body. Epilogue state=3 + frame wait (TotalFrames /
	//  NewFrameNumber + 1 by scene-time sync); pop-exit pops.
	static void Local_4B21C0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		auto gate = [&](int gateIndex) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				thread->PopFromCallstack();
				return -1;
			}
			return result;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			node->_86B4B0(0x19);
			parameters[0x88 / sizeof(uint32_t)] = 0;
			break;

		case 1:
		{
			const int result = gate(1);
			if (result != 0)
				return;
			break;
		}

		case 2:
		{
			const int result = gate(2);
			if (result != 0)
				return;
			break;
		}

		case 3:
		case 4:
		{
			const int result = gate(4);
			if (result != 0)
				return;
			break;
		}

		default:
			thread->PopFromCallstack();
			return;
		}

		if (parameters[0x7C / sizeof(uint32_t)] != 0)
		{
			thread->StoreMethodInformation(&Local_4B21C0, -1, &Handler_4AF220,
			                               node,
			                               reinterpret_cast<Scriptbaked*>(GlobalScriptsArray[300]));
			const int result = thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(1)
				: 0;
			if (result == -1)
			{
				thread->PopFromCallstack();
				return;
			}
			if (result == 1)
				return;
		}
		if (parameters[0x78 / sizeof(uint32_t)] != 0)
		{
			thread->StoreMethodInformation(&Local_4B21C0, -1, &Handler_4B1B40,
			                               node,
			                               reinterpret_cast<Scriptbaked*>(GlobalScriptsArray[300]));
			const int result = thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(2)
				: 0;
			if (result == -1)
			{
				thread->PopFromCallstack();
				return;
			}
			if (result == 1)
				return;
		}

		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
	}

	//  Purpose: paired state for method 0x181 (@0x4B1670, objdump):
	//  triggers script 0x68F on the params+0x1C node with a buffer
	//  holding args[0..2]; tail DecreaseStateMessageCount.
	static void State_4B1670(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const int* data = (const int*)args;
		int buf[3] = {data[0], data[1], data[2]};
		Node* target = (Node*)(uintptr_t)parameters[0x1C / sizeof(uint32_t)];
		if (target)
			target->TriggerGlobalScript(0x68F, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1B6 (@0x4B16C0, objdump):
	//  stores args[0] into params+0x5C (_86B4B0(0x10)) and
	//  args[1..3] into params+0x60..0x68 (_86B4B0(0x11)); tail
	//  DecreaseStateMessageCount.
	static void State_4B16C0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const uint32_t* data = (const uint32_t*)args;

		node->_86B4B0(0x10);
		parameters[0x5C / sizeof(uint32_t)] = data[0];
		node->_86B4B0(0x11);
		parameters[0x60 / sizeof(uint32_t)] = data[1];
		parameters[0x64 / sizeof(uint32_t)] = data[2];
		parameters[0x68 / sizeof(uint32_t)] = data[3];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1C7 (@0x4B1710, objdump):
	//  clears params+0x5C (_86B4B0(0x10)); tail
	//  DecreaseStateMessageCount.
	static void State_4B1710(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(0x10);
		node->m_Parameters[0x5C / sizeof(uint32_t)] = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x56F (@0x4B1600, objdump):
	//  CallPropertySetter (@0x86A6C0) property 0x176 = 0.0f on the
	//  params+0x1C node; tail DecreaseStateMessageCount.
	static void State_4B1600(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		float value = 0.0f;
		Node* target = (Node*)(uintptr_t)parameters[0x1C / sizeof(uint32_t)];
		if (target)
			target->CallPropertySetter(0x176, &value);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x56D (@0x4B1630, objdump):
	//  polls prop 6 (@0x869E80) of the params+0x1C node and writes
	//  it back through CallPropertySetter (@0x86A6C0) property
	//  0x176 on the same node; tail DecreaseStateMessageCount.
	static void State_4B1630(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* target = (Node*)(uintptr_t)parameters[0x1C / sizeof(uint32_t)];

		uint32_t value = 0;
		PollWord_869E80(target, 6, value);
		if (target)
			target->CallPropertySetter(0x176, &value);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x693 (@0x4B1A40, objdump):
	//  sets params+0x6C = 1 (_86B4B0(0x12)); tail
	//  DecreaseStateMessageCount.
	static void State_4B1A40(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(0x12);
		node->m_Parameters[0x6C / sizeof(uint32_t)] = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x390 (@0x4B1AE0, objdump):
	//  sets params+0x24 = 1 (_86B4B0(7)); tail
	//  DecreaseStateMessageCount.
	static void State_4B1AE0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(7);
		node->m_Parameters[0x24 / sizeof(uint32_t)] = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x391 (@0x4B1B10, objdump):
	//  sets params+0x24 = 0 (_86B4B0(7)); tail
	//  DecreaseStateMessageCount.
	static void State_4B1B10(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(7);
		node->m_Parameters[0x24 / sizeof(uint32_t)] = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2A0 (@0x4B1740, objdump):
	//  sends -20 with a {0.15f} buffer (@0x869E60) to the Cache
	//  params+0x29C node, then (thread+0x3C clear) sends -6 with
	//  {0.01f, 0.1f, args[0], args[1]} to the same node; tail
	//  DecreaseStateMessageCount (regular call).
	static void State_4B1740(ScriptThread* thread, void* args)
	{
		const float* data = (const float*)args;
		Node* target = ParamNode(CacheScriptNode, 0x29C);

		float buf1[1] = {0.15f};
		SendScript(target, -20, buf1);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		float buf2[4] = {0.01f, 0.1f, data[0], data[1]};
		SendScript(target, -6, buf2);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1C6 (@0x4B17E0, objdump):
	//  when Cache params+0x2CC is nonzero, triggers 0x517 (args
	//  null) on it (gate return); sends -71 (args null) to the
	//  Cache params+0x254 node's params+0x3C node (gate return);
	//  when args[0]==0, calls tBuiltin PrintStack/GenericCall
	//  (@0x4852B0/@0x485300, both bare ret 4 stubs in this build)
	//  with a buffer holding this node; journals _86B4B0(0x17) /
	//  (0x18) storing args[0]/args[1] into params+0x80/0x84, then
	//  _86B4B0(0x15) setting params+0x78 = 1; tail
	//  DecreaseStateMessageCount.
	static void State_4B17E0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const uint32_t* data = (const uint32_t*)args;

		Node* cache2CC = ParamNode(CacheScriptNode, 0x2CC);
		if (cache2CC)
		{
			cache2CC->TriggerGlobalScript(0x517, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		Node* sendTarget = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C);
		SendScript(sendTarget, -71, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (data[0] == 0)
		{
			int buf[1] = {(int)(uintptr_t)node};
			if (tBuiltin)
				tBuiltin->PrintStack(buf);
			if (tBuiltin)
				tBuiltin->GenericCall(buf);
		}

		node->_86B4B0(0x17);
		parameters[0x80 / sizeof(uint32_t)] = data[0];
		node->_86B4B0(0x18);
		parameters[0x84 / sizeof(uint32_t)] = data[1];
		node->_86B4B0(0x15);
		parameters[0x78 / sizeof(uint32_t)] = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1B7 (@0x4B18B0, objdump):
	//  sets local slot0 (tNUMBER) to args[4] raised to
	//  args[2]+args[3] when that sum is greater; clears
	//  params+0x6C/0x70 (_86B4B0(0x12)/(0x13)), stores args[0]/[1]
	//  into params+0x80/0x84 (_86B4B0(0x17)/(0x18)), and stores the
	//  reciprocals params+0x2C/0x30 = (arg>0 ? 1/arg : 0)
	//  (_86B4B0(9)/(0xA)), params+0x34/0x38 = args[2]/[3] / slot0
	//  (_86B4B0(0xB)/(0xC)), params+0x28 = (slot0 == args[2]+args[3]
	//  ? 0 : 1/(slot0-sum)) (_86B4B0(8)), then params+0x7C = 1
	//  (_86B4B0(0x16)); tail DecreaseStateMessageCount.
	static void State_4B18B0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const float* data = (const float*)args;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};

		slotF(0) = data[4];
		if (data[2] + data[3] > data[4])
			slotF(0) = data[2] + data[3];

		node->_86B4B0(0x12);
		paramF(0x6C) = 0.0f;
		node->_86B4B0(0x13);
		paramF(0x70) = 0.0f;
		node->_86B4B0(0x17);
		parameters[0x80 / sizeof(uint32_t)] = *(const uint32_t*)&data[0];
		node->_86B4B0(0x18);
		parameters[0x84 / sizeof(uint32_t)] = *(const uint32_t*)&data[1];

		node->_86B4B0(9);
		paramF(0x2C) = (data[2] > 0.0f) ? 1.0f / data[2] : 0.0f;
		node->_86B4B0(0xA);
		paramF(0x30) = (data[3] > 0.0f) ? 1.0f / data[3] : 0.0f;
		node->_86B4B0(0xB);
		paramF(0x34) = data[2] / slotF(0);
		node->_86B4B0(0xC);
		paramF(0x38) = data[3] / slotF(0);
		node->_86B4B0(8);
		{
			const float sum = data[2] + data[3];
			paramF(0x28) = (slotF(0) == sum) ? 0.0f : 1.0f / (slotF(0) - sum);
		}
		node->_86B4B0(0x16);
		parameters[0x7C / sizeof(uint32_t)] = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2A2 (@0x4B1A70, objdump):
	//  sets params+0x70 = 1 (_86B4B0(0x13)), runs Helper_4AE7B0
	//  (thread, &tmp) under this node, then stores
	//  tmp / parent(+0x40).field+0xB4 float into params+0x74
	//  (_86B4B0(0x14), raw-offset read of the parent camera's
	//  field, camera_root m_Fov precedent); tail
	//  DecreaseStateMessageCount.
	static void State_4B1A70(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};

		node->_86B4B0(0x13);
		parameters[0x70 / sizeof(uint32_t)] = 1;

		float angle = 0.0f;
		ScriptThread::CurrentScriptNode = node;
		Helper_4AE7B0(thread, &angle);

		float parentField = 0.0f;
		if (node->m_Parent)
			parentField = *(const float*)((const char*)node->m_Parent + 0xB4);
		node->_86B4B0(0x14);
		paramF(0x74) = angle / parentField;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1CF (@0x4B23C0, objdump):
	//  selects the offset handler for thread B by
	//  StoreMethodInformation (@0x48CE10, phase 0) with
	//  GlobalScriptsArray[300]: params+0x7C nonzero ->
	//  Handler_4AF220, else params+0x78 nonzero -> Handler_4B1B40;
	//  tail DecreaseStateMessageCount.
	static void State_4B23C0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		if (parameters[0x7C / sizeof(uint32_t)] != 0)
		{
			thread->StoreMethodInformation(&Handler_4B22E0, 0, &Handler_4AF220,
			                               node,
			                               reinterpret_cast<Scriptbaked*>(GlobalScriptsArray[300]));
		}
		else if (parameters[0x78 / sizeof(uint32_t)] != 0)
		{
			thread->StoreMethodInformation(&Handler_4B22E0, 0, &Handler_4B1B40,
			                               node,
			                               reinterpret_cast<Scriptbaked*>(GlobalScriptsArray[300]));
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4E3 (@0x4B2420, objdump):
	//  clears params+0x7C (_86B4B0(0x16)) and params+0x78
	//  (_86B4B0(0x15)), then StoreMethodInformation (@0x48CE10,
	//  phase 0) pairs Handler_4B22E0 -> Local_4B21C0 on this node
	//  with GlobalScriptsArray[300]; tail
	//  DecreaseStateMessageCount.
	static void State_4B2420(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(0x16);
		parameters[0x7C / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x15);
		parameters[0x78 / sizeof(uint32_t)] = 0;
		thread->StoreMethodInformation(&Handler_4B22E0, 0, &Local_4B21C0,
		                               node,
		                               reinterpret_cast<Scriptbaked*>(GlobalScriptsArray[300]));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x35B, handler C
	//  (@0x4AE980, objdump): runs Helper_4ADE70 with
	//  buf = {out, params+0x80, params+0x84}; tail
	//  DecreaseStateMessageCount. (Native caller stores appear
	//  shifted by one stack word; modelled as the intended
	//  {out, primary, secondary} buffer used by the C/D inits.)
	static void State_4AE980(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		uint32_t buf[3] = {0, parameters[0x80 / sizeof(uint32_t)],
		                   parameters[0x84 / sizeof(uint32_t)]};
		Helper_4ADE70(thread, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x35C, handler C
	//  (@0x4AE9C0, objdump): copies params+0x10 node's position
	//  onto the params+0x14 node (GetPos/SetPos). When
	//  params+0x5C is null: copies params+0x10 orient onto
	//  params+0x14 (GetOrient/SetOrient), snapshots its world
	//  orient, runs Helper_62A550 on the copy under
	//  CommonScriptNode (left set), SetWorldOrient the result,
	//  then (gated) renormalizes its local orient. Otherwise:
	//  converts params+0x60 vec3 to world via params+0x5C,
	//  diffs it against params+0x10 world pos, builds the facing
	//  quat (QuatFromDir) into local slots 1..4 (the tQUATERNION
	//  local), then (gated) Helper_62A550 + SetWorldOrient on
	//  params+0x14. Always ends DecreaseStateMessageCount.
	static void State_4AE9C0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		Node* node10 = ParamNode(node, 0x10);
		Node* node14 = ParamNode(node, 0x14);

		{
			Vector4f pos(0.0f, 0.0f, 0.0f, 0.0f);
			if (node10)
				node10->GetPos(pos);
			((float*)&pos)[3] = 0.0f;
			if (node14)
				node14->SetPos(pos);
		}

		if (ParamWord(node, 0x5C) == 0)
		{
			Orientation orient;
			if (node10)
				node10->GetOrient(orient);
			else
				orient = Orientation();
			if (node14)
				node14->SetOrient(orient);

			int woWords[4] = {0, 0, 0, 0};
			if (node14)
				node14->GetWorldOrient(woWords);
			float buf[4];
			for (int i = 0; i < 4; ++i)
				buf[i] = *(float*)&woWords[i];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62A550(buf);
			if (node14)
				node14->SetWorldOrient(*reinterpret_cast<Orientation*>(buf));

			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			Orientation localOrient;
			if (node14)
				node14->GetOrient(localOrient);
			else
				localOrient = Orientation();
			float* lf = (float*)&localOrient;
			float normed[4] = {lf[0], lf[1], lf[2], lf[3]};
			NormalizeQuat(normed);
			if (node14)
				node14->SetOrient(*reinterpret_cast<Orientation*>(normed));
			thread->DecreaseStateMessageCount();
			return;
		}

		const float in3[3] = {paramF(0x60), paramF(0x64), paramF(0x68)};
		float conv[3] = {0.0f, 0.0f, 0.0f};
		ConvertVecToWorld(ParamNode(node, 0x5C), in3, conv);

		Vector4f wp(0.0f, 0.0f, 0.0f, 0.0f);
		if (node10)
			node10->GetWorldPos(wp);
		const float* wf = (const float*)&wp;
		const float diff[3] = {conv[0] - wf[0], conv[1] - wf[1], conv[2] - wf[2]};

		float quat[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		QuatFromDir(diff, quat);
		for (int i = 0; i < 4; ++i)
			thread->CurrentLocalSlot(1 + i) = *(int*)&quat[i];

		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		float buf[4] = {quat[0], quat[1], quat[2], quat[3]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62A550(buf);
		if (node14)
			node14->SetWorldOrient(*reinterpret_cast<Orientation*>(buf));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x35C, handler D
	//  (@0x4B0300, objdump; duplicate-id second registration):
	//  vertigo blend state machine over the handler-D locals
	//  (slot12 = accumulated phase, slot21 = smoothstep factor).
	//  Mode params+0x58: 2 advances by params+0x2C*args[0]
	//  (slot21 = sin(phase*pi*0.5), or 1 + slot0=1 past 1);
	//  1 advances by params+0x28*args[0] (slot21 = phase, or on
	//  overflow with params+0x2C nonzero snapshots vector2/quat3
	//  into vector1/quat1, copies params+0x10 pose into
	//  vector2/quat3, _86B4B0(0xF), mode=2, phase-=1,
	//  slot21 = sin(phase*pi*0.5)); 0 advances by
	//  params+0x30*args[0] (slot21 = 1-cos(phase*pi*0.5), or on
	//  overflow snapshots and either copies params+0x10 pose
	//  (mode=2, params+0x28==0) or blends vector1->params+0x10
	//  pose by params+0x34 (mode=1), phase-=1, slot21 = phase).
	//  Then slot21 is clamped to [0,1], vector2 is blended
	//  vector1*(1-f)+vector2*f onto params+0x14 (SetPos), and the
	//  facing tail runs as in State_4AE9C0 except the quat goes
	//  to local slots 8..11 and the params+0x5C-null path slerps
	//  quat3/quat1 by slot21 before SetOrient. Ends with
	//  DecreaseStateMessageCount. (Native also computes a
	//  component-wise quat blend into a stack temp that is
	//  overwritten before use; omitted as dead.)
	static void State_4B0300(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const float* data = (const float*)args;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto vec1 = [&]() -> float* { return &slotF(1); };
		auto vec2 = [&]() -> float* { return &slotF(13); };
		auto quat1 = [&]() -> float* { return &slotF(4); };
		auto quat3 = [&]() -> float* { return &slotF(16); };
		Node* node10 = ParamNode(node, 0x10);
		Node* node14 = ParamNode(node, 0x14);

		auto copyVec2ToVec1 = [&]()
		{
			for (int i = 0; i < 3; ++i)
				vec1()[i] = vec2()[i];
			for (int i = 0; i < 4; ++i)
				quat1()[i] = quat3()[i];
		};
		auto copyNode10PoseToVec2Quat3 = [&]()
		{
			Vector4f pos;
			if (node10)
				node10->GetPos(pos);
			else
				pos = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
			const float* pf = (const float*)&pos;
			for (int i = 0; i < 3; ++i)
				vec2()[i] = pf[i];
			Orientation orient;
			if (node10)
				node10->GetOrient(orient);
			else
				orient = Orientation();
			const float* of = (const float*)&orient;
			for (int i = 0; i < 4; ++i)
				quat3()[i] = of[i];
		};
		auto blendNode10Pose = [&]()
		{
			Vector4f pos;
			if (node10)
				node10->GetPos(pos);
			else
				pos = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
			const float* pf = (const float*)&pos;
			const float f = paramF(0x34);
			for (int i = 0; i < 3; ++i)
				vec2()[i] = vec1()[i] * (1.0f - f) + pf[i] * f;
			Orientation orient;
			if (node10)
				node10->GetOrient(orient);
			else
				orient = Orientation();
			float q0[4] = {quat1()[0], quat1()[1], quat1()[2], quat1()[3]};
			float q1[4];
			const float* of = (const float*)&orient;
			for (int i = 0; i < 4; ++i)
				q1[i] = of[i];
			Helper_46C070(q0, q1, 1.0f - f);
			NormalizeQuat(q1);
			for (int i = 0; i < 4; ++i)
				quat3()[i] = q1[i];
		};

		switch ((int)parameters[0x58 / sizeof(uint32_t)])
		{
		case 2:
			slotF(12) += paramF(0x2C) * data[0];
			if (slotF(12) > 1.0f)
			{
				slotF(21) = 1.0f;
				slotF(0) = 1.0f;
			}
			else
			{
				slotF(21) = Helper_465AA0(slotF(12) * 3.1415927f * 0.5f);
			}
			break;

		case 1:
			slotF(12) += paramF(0x28) * data[0];
			if (slotF(12) > 1.0f)
			{
				if (paramF(0x2C) == 0.0f)
				{
					slotF(21) = 1.0f;
					slotF(0) = 1.0f;
				}
				else
				{
					copyVec2ToVec1();
					copyNode10PoseToVec2Quat3();
					node->_86B4B0(0xF);
					parameters[0x58 / sizeof(uint32_t)] = 2;
					slotF(12) -= 1.0f;
					slotF(21) = Helper_465AA0(slotF(12) * 3.1415927f * 0.5f);
				}
			}
			else
			{
				slotF(21) = slotF(12);
			}
			break;

		case 0:
			slotF(12) += paramF(0x30) * data[0];
			if (slotF(12) > 1.0f)
			{
				copyVec2ToVec1();
				if (paramF(0x28) == 0.0f)
				{
					node->_86B4B0(0xF);
					parameters[0x58 / sizeof(uint32_t)] = 2;
					copyNode10PoseToVec2Quat3();
				}
				else
				{
					node->_86B4B0(0xF);
					parameters[0x58 / sizeof(uint32_t)] = 1;
					blendNode10Pose();
				}
				slotF(12) -= 1.0f;
				slotF(21) = slotF(12);
			}
			else
			{
				slotF(21) = 1.0f - Helper_4659A0(slotF(12) * 3.1415927f * 0.5f);
			}
			break;

		default:
			break;
		}

		{
			float f = slotF(21);
			if (f < 0.0f)
				f = 0.0f;
			if (f > 1.0f)
				f = 1.0f;
			slotF(21) = f;
		}

		{
			Vector4f pos(vec1()[0] * (1.0f - slotF(21)) + vec2()[0] * slotF(21),
			             vec1()[1] * (1.0f - slotF(21)) + vec2()[1] * slotF(21),
			             vec1()[2] * (1.0f - slotF(21)) + vec2()[2] * slotF(21),
			             0.0f);
			if (node14)
				node14->SetPos(pos);
		}

		if (ParamWord(node, 0x5C) == 0)
		{
			float q0[4] = {quat1()[0], quat1()[1], quat1()[2], quat1()[3]};
			float q1[4] = {quat3()[0], quat3()[1], quat3()[2], quat3()[3]};
			Helper_46C070(q0, q1, slotF(21));
			if (node14)
				node14->SetOrient(*reinterpret_cast<Orientation*>(q1));

			int woWords[4] = {0, 0, 0, 0};
			if (node14)
				node14->GetWorldOrient(woWords);
			float buf[4];
			for (int i = 0; i < 4; ++i)
				buf[i] = *(float*)&woWords[i];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62A550(buf);
			if (node14)
				node14->SetWorldOrient(*reinterpret_cast<Orientation*>(buf));

			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			Orientation orient;
			if (node14)
				node14->GetOrient(orient);
			else
				orient = Orientation();
			float* of = (float*)&orient;
			float normed[4] = {of[0], of[1], of[2], of[3]};
			NormalizeQuat(normed);
			if (node14)
				node14->SetOrient(*reinterpret_cast<Orientation*>(normed));
			thread->DecreaseStateMessageCount();
			return;
		}

		const float in3[3] = {paramF(0x60), paramF(0x64), paramF(0x68)};
		float conv[3] = {0.0f, 0.0f, 0.0f};
		ConvertVecToWorld(ParamNode(node, 0x5C), in3, conv);

		Vector4f wp(0.0f, 0.0f, 0.0f, 0.0f);
		if (node10)
			node10->GetWorldPos(wp);
		const float* wf = (const float*)&wp;
		const float diff[3] = {conv[0] - wf[0], conv[1] - wf[1], conv[2] - wf[2]};

		float quat[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		QuatFromDir(diff, quat);
		for (int i = 0; i < 4; ++i)
			thread->CurrentLocalSlot(8 + i) = *(int*)&quat[i];

		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		float buf[4] = {quat[0], quat[1], quat[2], quat[3]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62A550(buf);
		if (node14)
			node14->SetWorldOrient(*reinterpret_cast<Orientation*>(buf));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: handler C @0x4B1B40 (methods 0x35B/0x35C; locals
	//  tNUMBER + tQUATERNION, AdjustStackSize(5)): gated pipeline
	//  (jump table @0x4B217C, states 0..15; 14/15 enter gate 15).
	//  State 0 seeds slots 0..3 with the identity quat
	//  (0,0,0,1) ([0x9B70D4]), journals _86B4B0(0x19), clears
	//  params+0x88, and runs Helper_4ADE70 with
	//  buf={pack, params+0x80, params+0x84} under this node.
	//  Then, each stage gated by PopFromStackAndSetCurrent(n)
	//  (-1 -> pop exit with stack size -5, 1 -> return): syncs
	//  params+0x10 world pos/orient onto the parent; if
	//  params+0x80 is set, polls its props (HasPropertyId of Cache
	//  params+0xCC, prop 0; on 0 or 1) to AddScriptProperty 0x1B=1
	//  and 0x17=3.0f ([0x9B3798]) on the parent's prop-0xF5 nodes;
	//  journals _86B4B0(0x15), clears params+0x78; selects
	//  Handler_4AF220 when params+0x7C (gate 4 entry) or itself
	//  when params+0x78 (gate 5) via StoreMethodInformation
	//  (@0x48CDF0, phase -1); when params+0x08 is null sends -15
	//  to Cache params+0x254, journals _86B4B0(3) storing the
	//  parent into params+0x14 and selects Local_4B21C0 (gates
	//  6/7); stores the frame delta (Helper_4ADE30) to slot0
	//  (gate 8); triggers 0x395 on params+0x0C, 0x35C with slot0
	//  on this node and on params+0x1C, 0x691 with slot0 on
	//  params+0x20, and 0x49A on Cache params+0x264's
	//  params+0x10 node (gates 9..13). Epilogue state=14 +
	//  frame wait. Runs per frame while the camera rig is live.
	static void Handler_4B1B40(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto gate = [&](int gateIndex) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
				return -1;
			return result;
		};
		const int state = (int)thread->GetCurrentStackElement()->m_Current;
		if (state > 15)
			goto POP_EXIT;

		switch (state)
		{
		case 0:
			thread->AdjustStackSize(5);
			slotF(0) = 0.0f;
			slotF(1) = 0.0f;
			slotF(2) = 0.0f;
			slotF(3) = 1.0f;
			node->_86B4B0(0x19);
			paramW(0x88) = 0;
			{
				uint32_t buf[3] = {0, paramW(0x80), paramW(0x84)};
				ScriptThread::CurrentScriptNode = node;
				Helper_4ADE70(thread, buf);
			}
			goto GATE1;
		case 1:
			goto GATE1;
		case 2:
			goto GATE2;
		case 3:
			goto GATE3;
		case 4:
			goto GATE4;
		case 5:
			goto GATE5;
		case 6:
			goto GATE6;
		case 7:
			goto GATE7;
		case 8:
			goto GATE8;
		case 9:
			goto GATE9;
		case 10:
			goto GATE10;
		case 11:
			goto GATE11;
		case 12:
			goto GATE12;
		case 13:
			goto GATE13;
		case 14:
		case 15:
			goto GATE15;
		default:
			goto POP_EXIT;
		}

	GATE1:
		{
			const int result = gate(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			Node* node10 = ParamNode(node, 0x10);
			Vector4f wp(0.0f, 0.0f, 0.0f, 0.0f);
			if (node10)
				node10->GetWorldPos(wp);
			if (node->m_Parent)
			{
				int wpWords[4];
				const float* wf = (const float*)&wp;
				for (int i = 0; i < 4; ++i)
					wpWords[i] = *(int*)&wf[i];
				node->m_Parent->SetWorldPos(wpWords);
			}
		}

	GATE2:
		{
			const int result = gate(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			Node* node10 = ParamNode(node, 0x10);
			int woWords[4] = {0, 0, 0, 0};
			if (node10)
				node10->GetWorldOrient(woWords);
			if (node->m_Parent)
				node->m_Parent->SetWorldOrient(*reinterpret_cast<Orientation*>(woWords));
		}

	GATE3:
		{
			const int result = gate(3);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			Node* parentF5 = PollPropNode_86A6A0(node->m_Parent, 0xF5);
			uint32_t oneWord = 1;
			AddProp869EA0(parentF5, 0x1B, oneWord);

			if (paramW(0x80) != 0)
			{
				Node* node80 = ParamNode(node, 0x80);
				//  HasPropertyId(int* args) takes {out, propertyId}: two words.
				int hasArgs[2] = { 0, (int)ParamWord(CacheScriptNode, 0xCC) };
				if (node80)
					node80->HasPropertyId(hasArgs);
				const int hasOut = hasArgs[0];
				if (hasOut != 0)
				{
					uint32_t prop0 = 0;
					PollWord_869E80(node80, 0, prop0);
					bool setProps = (prop0 == 0);
					if (!setProps)
					{
						PollWord_869E80(node80, 0, prop0);
						setProps = (prop0 == 1);
					}
					if (setProps)
					{
						Node* f5a = PollPropNode_86A6A0(node->m_Parent, 0xF5);
						AddProp869EA0(f5a, 0x1B, oneWord);
						Node* f5b = PollPropNode_86A6A0(node->m_Parent, 0xF5);
						float threeFloat = 3.0f;
						AddProp869EA0(f5b, 0x17, *(uint32_t*)&threeFloat);
					}
				}
			}
			node->_86B4B0(0x15);
			paramW(0x78) = 0;
		}
		goto CHUNK7C_C;

	GATE15:
		{
			const int result = gate(15);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
	CHUNK7C_C:
		if (paramW(0x7C) != 0)
		{
			thread->StoreMethodInformation(&Handler_4B1B40, -1, &Handler_4AF220,
			                               node,
			                               reinterpret_cast<Scriptbaked*>(GlobalScriptsArray[300]));
		}
		else
		{
			goto CHUNK78_C;
		}

	GATE4:
		{
			const int result = gate(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	CHUNK78_C:
		if (paramW(0x78) != 0)
		{
			thread->StoreMethodInformation(&Handler_4B1B40, -1, &Handler_4B1B40,
			                               node,
			                               reinterpret_cast<Scriptbaked*>(GlobalScriptsArray[300]));
		}
		else
		{
			goto CHUNK8_C;
		}

	GATE5:
		{
			const int result = gate(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	CHUNK8_C:
		if (paramW(0x8) != 0)
			goto DT_C;
		SendScript(ParamNode(CacheScriptNode, 0x254), -15, nullptr);

	GATE6:
		{
			const int result = gate(6);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(3);
		paramW(0x14) = (uint32_t)(uintptr_t)node->m_Parent;
		thread->StoreMethodInformation(&Handler_4B1B40, -1, &Local_4B21C0,
		                               node,
		                               reinterpret_cast<Scriptbaked*>(GlobalScriptsArray[300]));

	GATE7:
		{
			const int result = gate(7);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	DT_C:
		ScriptThread::CurrentScriptNode = node;
		Helper_4ADE30(&slotF(0));

	GATE8:
		{
			const int result = gate(8);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		if (Node* nodeC = ParamNode(node, 0xC))
			nodeC->TriggerGlobalScript(0x395, nullptr);

	GATE9:
		{
			const int result = gate(9);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float buf[1] = {slotF(0)};
			node->TriggerGlobalScript(0x35C, buf);
		}

	GATE10:
		{
			const int result = gate(10);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		if (Node* node1C = ParamNode(node, 0x1C))
		{
			float buf[1] = {slotF(0)};
			node1C->TriggerGlobalScript(0x35C, buf);
		}

	GATE11:
		{
			const int result = gate(11);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		if (Node* node20 = ParamNode(node, 0x20))
		{
			float buf[1] = {slotF(0)};
			node20->TriggerGlobalScript(0x691, buf);
		}

	GATE12:
		{
			const int result = gate(12);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		if (Node* cacheNode = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
			cacheNode->TriggerGlobalScript(0x49A, nullptr);

	GATE13:
		{
			const int result = gate(13);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

		thread->GetCurrentStackElement()->m_Current = 14;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	POP_EXIT:
		for (int i = 0; i < 5; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: handler D @0x4AF220 (method 0x35C duplicate;
	//  locals tTRUTH, tVECTOR, tQUATERNION x2, tNUMBER, tVECTOR,
	//  tQUATERNION, tNUMBER x2 = 22 words, AdjustStackSize(0x16)):
	//  gated pipeline (jump table @0x4B02B8, states 0..16; 15/16
	//  enter gate 16). State 0 seeds the three quat locals with
	//  the identity quat, journals _86B4B0(0x19), sets
	//  params+0x88 = 1, AddScriptProperty 0x1B=1 on the parent's
	//  prop-0xF5 node, and runs Helper_4ADE70. Stage after gate 1:
	//  _86B4B0(0x16)/(0xF), params+0x7C/0x58 and slot0 cleared;
	//  snapshots params+0x14 pose into vector1/quat1, blends
	//  vector2 by params+0x38 and slerps quat3 (normalized) from
	//  params+0x10 orient; when params+0x30==0 it either copies
	//  params+0x10 pose (params+0x28==0: _86B4B0(0xF), mode 2) or
	//  blends by params+0x34 (mode 1) into vector2/quat3.
	//  Then: slot0 truth set sends {0.2f,-1,0.15f,-1} script -6 to
	//  Cache params+0x29C and selects Handler_4B1B40 (gates 2/3);
	//  params+0x78 selects Handler_4B1B40 (gate 4); params+0x7C
	//  selects Handler_4AF220 (gate 5); params+0x08 null sends -15
	//  to Cache params+0x254, stores parent into params+0x14
	//  (_86B4B0(3)) and selects Local_4B21C0 (gates 6/7); frame
	//  delta (Helper_4ADE30) to slot20 (gate 8); triggers 0x395 /
	//  0x35C x2 / 0x691 / 0x49A as handler C (gates 9..13); when
	//  params+0x70 is set applies Helper_4AE7B0's angle divided by
	//  params+0x74 to the parent camera's FOV via Helper_4ADB10
	//  (gate 14). Epilogue state=15 + frame wait; pop-exit
	//  decrements the stack size by 22.
	static void Handler_4AF220(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto gate = [&](int gateIndex) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
				return -1;
			return result;
		};
		const int state = (int)thread->GetCurrentStackElement()->m_Current;
		if (state > 16)
			goto POP_EXIT_D;

		switch (state)
		{
		case 0:
			thread->AdjustStackSize(0x16);
			for (int i = 0; i < 4; ++i)
			{
				slotF(4 + i) = (i == 3) ? 1.0f : 0.0f;
				slotF(8 + i) = (i == 3) ? 1.0f : 0.0f;
				slotF(16 + i) = (i == 3) ? 1.0f : 0.0f;
			}
			node->_86B4B0(0x19);
			paramW(0x88) = 1;
			{
				Node* parentF5 = PollPropNode_86A6A0(node->m_Parent, 0xF5);
				AddProp869EA0(parentF5, 0x1B, 1);
				uint32_t buf[3] = {0, paramW(0x80), paramW(0x84)};
				ScriptThread::CurrentScriptNode = node;
				Helper_4ADE70(thread, buf);
			}
			goto GATE1_D;
		case 1:
			goto GATE1_D;
		case 2:
			goto GATE2_D;
		case 3:
			goto GATE3_D;
		case 4:
			goto GATE4_D;
		case 5:
			goto GATE5_D;
		case 6:
			goto GATE6_D;
		case 7:
			goto GATE7_D;
		case 8:
			goto GATE8_D;
		case 9:
			goto GATE9_D;
		case 10:
			goto GATE10_D;
		case 11:
			goto GATE11_D;
		case 12:
			goto GATE12_D;
		case 13:
			goto GATE13_D;
		case 14:
			goto GATE14_D;
		case 15:
		case 16:
			goto GATE16_D;
		default:
			goto POP_EXIT_D;
		}

	GATE1_D:
		{
			const int result = gate(1);
			if (result == -1)
				goto POP_EXIT_D;
			if (result == 1)
				return;
		}
		{
			node->_86B4B0(0x16);
			paramW(0x7C) = 0;
			node->_86B4B0(0xF);
			slotF(0) = 0.0f;
			paramW(0x58) = 0;

			Node* node14 = ParamNode(node, 0x14);
			Node* node10 = ParamNode(node, 0x10);

			Vector4f pos14;
			if (node14)
				node14->GetPos(pos14);
			else
				pos14 = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
			const float* pf14 = (const float*)&pos14;
			for (int i = 0; i < 3; ++i)
				slotF(1 + i) = pf14[i];

			Orientation orient14;
			if (node14)
				node14->GetOrient(orient14);
			else
				orient14 = Orientation();
			const float* of14 = (const float*)&orient14;
			for (int i = 0; i < 4; ++i)
				slotF(4 + i) = of14[i];

			Vector4f pos10;
			if (node10)
				node10->GetPos(pos10);
			else
				pos10 = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
			const float* pf10 = (const float*)&pos10;
			const float f38 = paramF(0x38);
			for (int i = 0; i < 3; ++i)
				slotF(13 + i) = slotF(1 + i) * (1.0f - f38) + pf10[i] * f38;

			Orientation orient10;
			if (node10)
				node10->GetOrient(orient10);
			else
				orient10 = Orientation();
			float q0[4] = {slotF(4), slotF(5), slotF(6), slotF(7)};
			float q1[4];
			const float* of10 = (const float*)&orient10;
			for (int i = 0; i < 4; ++i)
				q1[i] = of10[i];
			Helper_46C070(q0, q1, f38);
			NormalizeQuat(q1);
			for (int i = 0; i < 4; ++i)
				slotF(16 + i) = q1[i];

			if (paramF(0x30) == 0.0f)
			{
				if (paramF(0x28) == 0.0f)
				{
					node->_86B4B0(0xF);
					paramW(0x58) = 2;
					Vector4f p10;
					if (node10)
						node10->GetPos(p10);
					else
						p10 = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
					const float* pp = (const float*)&p10;
					for (int i = 0; i < 3; ++i)
						slotF(13 + i) = pp[i];
					Orientation o10;
					if (node10)
						node10->GetOrient(o10);
					else
						o10 = Orientation();
					const float* oo = (const float*)&o10;
					for (int i = 0; i < 4; ++i)
						slotF(16 + i) = oo[i];
				}
				else
				{
					node->_86B4B0(0xF);
					paramW(0x58) = 1;
					Vector4f p10;
					if (node10)
						node10->GetPos(p10);
					else
						p10 = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
					const float* pp = (const float*)&p10;
					const float f34 = paramF(0x34);
					for (int i = 0; i < 3; ++i)
						slotF(13 + i) = slotF(1 + i) * (1.0f - f34) + pp[i] * f34;
					Orientation o10;
					if (node10)
						node10->GetOrient(o10);
					else
						o10 = Orientation();
					float qq0[4] = {slotF(4), slotF(5), slotF(6), slotF(7)};
					float qq1[4];
					const float* oo = (const float*)&o10;
					for (int i = 0; i < 4; ++i)
						qq1[i] = oo[i];
					Helper_46C070(qq0, qq1, 1.0f - f34);
					NormalizeQuat(qq1);
					for (int i = 0; i < 4; ++i)
						slotF(16 + i) = qq1[i];
				}
			}
		}

		goto SLOT0_D;

	GATE16_D:
		{
			const int result = gate(16);
			if (result == -1)
				goto POP_EXIT_D;
			if (result == 1)
				return;
		}
	SLOT0_D:
		if (slotF(0) == 0.0f)
			goto CHUNK78_D;
		{
			float buf[4] = {0.2f, -1.0f, 0.15f, -1.0f};
			SendScript(ParamNode(CacheScriptNode, 0x29C), -6, buf);
		}

	GATE2_D:
		{
			const int result = gate(2);
			if (result == -1)
				goto POP_EXIT_D;
			if (result == 1)
				return;
		}
		thread->StoreMethodInformation(&Handler_4AF220, -1, &Handler_4B1B40,
		                               node,
		                               reinterpret_cast<Scriptbaked*>(GlobalScriptsArray[300]));

	GATE3_D:
		{
			const int result = gate(3);
			if (result == -1)
				goto POP_EXIT_D;
			if (result == 1)
				return;
		}

	CHUNK78_D:
		if (paramW(0x78) == 0)
			goto CHUNK7C_D;
		thread->StoreMethodInformation(&Handler_4AF220, -1, &Handler_4B1B40,
		                               node,
		                               reinterpret_cast<Scriptbaked*>(GlobalScriptsArray[300]));

	GATE4_D:
		{
			const int result = gate(4);
			if (result == -1)
				goto POP_EXIT_D;
			if (result == 1)
				return;
		}

	CHUNK7C_D:
		if (paramW(0x7C) == 0)
			goto CHUNK8_D;
		thread->StoreMethodInformation(&Handler_4AF220, -1, &Handler_4AF220,
		                               node,
		                               reinterpret_cast<Scriptbaked*>(GlobalScriptsArray[300]));

	GATE5_D:
		{
			const int result = gate(5);
			if (result == -1)
				goto POP_EXIT_D;
			if (result == 1)
				return;
		}

	CHUNK8_D:
		if (paramW(0x8) != 0)
			goto DT_D;
		SendScript(ParamNode(CacheScriptNode, 0x254), -15, nullptr);

	GATE6_D:
		{
			const int result = gate(6);
			if (result == -1)
				goto POP_EXIT_D;
			if (result == 1)
				return;
		}
		node->_86B4B0(3);
		paramW(0x14) = (uint32_t)(uintptr_t)node->m_Parent;
		thread->StoreMethodInformation(&Handler_4AF220, -1, &Local_4B21C0,
		                               node,
		                               reinterpret_cast<Scriptbaked*>(GlobalScriptsArray[300]));

	GATE7_D:
		{
			const int result = gate(7);
			if (result == -1)
				goto POP_EXIT_D;
			if (result == 1)
				return;
		}

	DT_D:
		ScriptThread::CurrentScriptNode = node;
		Helper_4ADE30(&slotF(20));

	GATE8_D:
		{
			const int result = gate(8);
			if (result == -1)
				goto POP_EXIT_D;
			if (result == 1)
				return;
		}
		if (Node* nodeC = ParamNode(node, 0xC))
			nodeC->TriggerGlobalScript(0x395, nullptr);

	GATE9_D:
		{
			const int result = gate(9);
			if (result == -1)
				goto POP_EXIT_D;
			if (result == 1)
				return;
		}
		{
			float buf[1] = {slotF(20)};
			node->TriggerGlobalScript(0x35C, buf);
		}

	GATE10_D:
		{
			const int result = gate(10);
			if (result == -1)
				goto POP_EXIT_D;
			if (result == 1)
				return;
		}
		if (Node* node1C = ParamNode(node, 0x1C))
		{
			float buf[1] = {slotF(20)};
			node1C->TriggerGlobalScript(0x35C, buf);
		}

	GATE11_D:
		{
			const int result = gate(11);
			if (result == -1)
				goto POP_EXIT_D;
			if (result == 1)
				return;
		}
		if (Node* node20 = ParamNode(node, 0x20))
		{
			float buf[1] = {slotF(20)};
			node20->TriggerGlobalScript(0x691, buf);
		}

	GATE12_D:
		{
			const int result = gate(12);
			if (result == -1)
				goto POP_EXIT_D;
			if (result == 1)
				return;
		}
		if (Node* cacheNode = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
			cacheNode->TriggerGlobalScript(0x49A, nullptr);

	GATE13_D:
		{
			const int result = gate(13);
			if (result == -1)
				goto POP_EXIT_D;
			if (result == 1)
				return;
		}
		if (paramW(0x70) != 0)
		{
			float angle = 0.0f;
			ScriptThread::CurrentScriptNode = node;
			Helper_4AE7B0(thread, &angle);
			Helper_4ADB10(node->m_Parent, angle / paramF(0x74));
		}
		else
		{
			goto EPILOGUE_D;
		}

	GATE14_D:
		{
			const int result = gate(14);
			if (result == -1)
				goto POP_EXIT_D;
			if (result == 1)
				return;
		}

	EPILOGUE_D:
		thread->GetCurrentStackElement()->m_Current = 15;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	POP_EXIT_D:
		for (int i = 0; i < 22; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("camera_basic_ai", "Node", false, true);
		
		inst->AddMember(0xbe9, nullptr, 0);
		inst->AddMember(0x949, nullptr, 0);
		inst->AddMember(0xbe8, nullptr, 0);
		inst->AddMember(0x16d0, nullptr, 0);
		inst->AddMember(0x989, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0x173f, nullptr, 0);
		inst->AddMember(0x217, (char*)"false", 0);
		inst->AddMember(0x1740, (char*)"2.000000", 0);
		inst->AddMember(0x1741, (char*)"2.000000", 0);
		inst->AddMember(0x1742, (char*)"2.000000", 0);
		inst->AddMember(0x1743, (char*)"0.300000", 0);
		inst->AddMember(0x1744, (char*)"0.300000", 0);
		inst->AddMember(0x1745, nullptr, 0);
		inst->AddMember(0x1746, nullptr, 0);
		inst->AddMember(0x1747, (char*)"0", 0);
		inst->AddMember(0x92a, nullptr, 0);
		inst->AddMember(0x92b, nullptr, 0);
		inst->AddMember(0x1748, (char*)"false", 0);
		inst->AddMember(0x1749, (char*)"false", 0);
		inst->AddMember(0x174a, (char*)"0.000000", 0);
		inst->AddMember(0x7c1, (char*)"false", 0);
		inst->AddMember(0x174b, (char*)"false", 0);
		inst->AddMember(0x98f, nullptr, 0);
		inst->AddMember(0x174c, nullptr, 0);
		inst->AddMember(0xdf3, (char*)"false", 0);
		//  *(inst+0x60) = Handler_4ADB50 (native sets it at creation,
		//  @0x4B2508; registered here with the method/local block).
		inst->SetField60(&Handler_4ADB50);

		//  Method registrations in Create @0x4B24C0 (push name
		//  "camera_basic_ai" @0x4B24EB, parent "Node" @0x9BDE64):
		//  thread A @0x4ADB50: 0x13A (@0x4B2470), 0x13B (@0x4ADBC0),
		//  0x13C (@0x4ADC20), 0x13D (@0x4ADD70); thread B @0x4B22E0:
		//  0x181 (@0x4B1670), 0x1B6 (@0x4B16C0), 0x1B7 (@0x4B18B0),
		//  0x1C6 (@0x4B17E0), 0x1C7 (@0x4B1710), 0x1CF (@0x4B23C0),
		//  0x2A0 (@0x4B1740), 0x2A2 (@0x4B1A70), 0x390 (@0x4B1AE0),
		//  0x391 (@0x4B1B10), 0x4E3 (@0x4B2420), 0x56D (@0x4B1630),
		//  0x56F (@0x4B1600), 0x693 (@0x4B1A40); thread C @0x4B1B40:
		//  0x35B (@0x4AE980), 0x35C (@0x4AE9C0); thread D @0x4AF220:
		//  0x35C (@0x4B0300, duplicate id, second registration).
		inst->AddMethod(0x13a, &Handler_4ADB50, &State_4B2470);
		inst->AddMethod(0x13b, &Handler_4ADB50, &State_4ADBC0);
		inst->AddMethod(0x13c, &Handler_4ADB50, &State_4ADC20);
		inst->AddMethod(0x13d, &Handler_4ADB50, &State_4ADD70);
		inst->AddMethod(0x181, &Handler_4B22E0, &State_4B1670);
		inst->AddMethod(0x1b6, &Handler_4B22E0, &State_4B16C0);
		inst->AddMethod(0x1b7, &Handler_4B22E0, &State_4B18B0);
		inst->AddMethod(0x1c6, &Handler_4B22E0, &State_4B17E0);
		inst->AddMethod(0x1c7, &Handler_4B22E0, &State_4B1710);
		inst->AddMethod(0x1cf, &Handler_4B22E0, &State_4B23C0);
		inst->AddMethod(0x2a0, &Handler_4B22E0, &State_4B1740);
		inst->AddMethod(0x2a2, &Handler_4B22E0, &State_4B1A70);
		inst->AddMethod(0x35b, &Handler_4B1B40, &State_4AE980);
		inst->AddMethod(0x35c, &Handler_4B1B40, &State_4AE9C0);
		inst->AddMethod(0x35c, &Handler_4AF220, &State_4B0300);
		inst->AddMethod(0x390, &Handler_4B22E0, &State_4B1AE0);
		inst->AddMethod(0x391, &Handler_4B22E0, &State_4B1B10);
		inst->AddMethod(0x4e3, &Handler_4B22E0, &State_4B2420);
		inst->AddMethod(0x56d, &Handler_4B22E0, &State_4B1630);
		inst->AddMethod(0x56f, &Handler_4B22E0, &State_4B1600);
		inst->AddMethod(0x693, &Handler_4B22E0, &State_4B1A40);

		//  Local registrations in Create @0x4B24C0, in native order
		//  (AddLocal @0x48A700; types verified from the pushes:
		//  0xA3CEC0=tNUMBER, 0xA3CE98=tQUATERNION, 0xA3CEC4=tTRUTH,
		//  0xA3CEB4=tVECTOR): (@0x4ADB50,null), (@0x4B21C0,null),
		//  (@0x4B1B40,tNUMBER), (@0x4B1B40,tQUATERNION),
		//  (@0x4AF220,tTRUTH), (@0x4AF220,tVECTOR),
		//  (@0x4AF220,tQUATERNION) x2, (@0x4AF220,tNUMBER),
		//  (@0x4AF220,tVECTOR), (@0x4AF220,tQUATERNION),
		//  (@0x4AF220,tNUMBER) x2, (@0x4B22E0,tNUMBER).
		inst->AddLocal(&Handler_4ADB50, nullptr);
		inst->AddLocal(&Local_4B21C0, nullptr);
		inst->AddLocal(&Handler_4B1B40, tNUMBER);
		inst->AddLocal(&Handler_4B1B40, tQUATERNION);
		inst->AddLocal(&Handler_4AF220, tTRUTH);
		inst->AddLocal(&Handler_4AF220, tVECTOR);
		inst->AddLocal(&Handler_4AF220, tQUATERNION);
		inst->AddLocal(&Handler_4AF220, tQUATERNION);
		inst->AddLocal(&Handler_4AF220, tNUMBER);
		inst->AddLocal(&Handler_4AF220, tVECTOR);
		inst->AddLocal(&Handler_4AF220, tQUATERNION);
		inst->AddLocal(&Handler_4AF220, tNUMBER);
		inst->AddLocal(&Handler_4AF220, tNUMBER);
		inst->AddLocal(&Handler_4B22E0, tNUMBER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

camera_basic_ai::Create();