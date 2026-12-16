//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x4FF2D0, Handler_4DB730 @0x4DB730 (field_60; methods
//    0xC0/0xC1/0x12C/0x13A/0x13B/0x13C/0x13D/0x15F/0x175/0x187/0x18B/
//    0x1A0/0x1AE/0x1C8/0x1D0/0x1D3/0x1D4/0x1D5/0x1D6/0x1D7/0x1D8/
//    0x1D9/0x1DA/0x1DB/0x1DC), Handler_4EC0B0 @0x4EC0B0 (methods
//    0x11E/0x179/0x1DD), Handler_4EC2A0 @0x4EC2A0 (methods
//    0x1A3/0x1CA/0x1D2/0x1DE/0x1DF/0x1E0/0x1E1/0x1E2/0x1E3/0x1E4/
//    0x1E5/0x1E6), Handler_4D8330 @0x4D8330 (methods 0x1CD/0x1DE),
//    Handler_4F5070 @0x4F5070 (method 0x15B), Local_4F52A0 @0x4F52A0
//    (teleport local), plus every paired State_* body and the shared
//    interior helpers they call (vehicle setup @0x4FDD70, front/rear
//    point solver @0x4D8420, steering @0x4E1B80, drive integrator
//    @0x4F8F10/@0x4DFAD0/@0x4D18D0, ground checks @0x4E8CE0/@0x4E8C60).
//
//  car_move_ctrl: the OverdoseVehicle movement controller. The big
//  Handler_4EC2A0 state machine runs every frame while driving
//  (teleports, ground following, suspension points, steering), the
//  0x175 state (State_4E94C0) builds the vehicle from its baked
//  properties, and the 0x1D2 state (State_4F9C80) is the per-frame
//  drive integrator. Null guards are port-side (native dereferences
//  directly).

class car_move_ctrl : public Scriptbaked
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
	//  byteOffset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk);
	//  out zeroed first, routed through the node's baked script.
	static void PollWord_869E80(Node* node, const int propertyId, int* out)
	{
		*out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyId, out);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: element scale (word count) of a list type at +0x24.
	static int ListElemScale(DataType* type)
	{
		return type ? *(const int*)((const char*)type + 0x24) : 0;
	}

	//  Purpose: element word of a list handle: [[list+4]+4] plus
	//  index*elemSize words (Goodie_Default ListElemWord copy).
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
		return *(const uint32_t*)(uintptr_t)(base + 4 * index * ListElemScale(type));
	}

	//  Purpose: element count of a list handle: [list+8] / elemSize
	//  (native script idiom *(list+8) / *(type+0x24)).
	static int ListCountOf(const uint32_t listHandle, DataType* type)
	{
		if (!listHandle || listHandle < 0x1000000)
			return 0;
		const int scale = ListElemScale(type);
		if (!scale)
			return 0;
		return (int)*(const uint32_t*)(uintptr_t)(listHandle + 8) / scale;
	}

	//  Purpose: native @0x62E110 flag helper (HUD_countdown copy):
	//  clear the target node's Disable bit via
	//  SetFlags(flags & 0xFFE) unless Common params+0x88 is set.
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

	//  Purpose: native @0x62E140 flag helper (character_root copy):
	//  set the target node's Disable bit via
	//  SetFlags((flags & 0xFFE) | 1) unless target is this node's
	//  params+0x84, params+0x88 is set, or target is null.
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

	//  Purpose: native @0x62E1B0 flag helper (camera_sound_ctrl
	//  copy): target = pair[0]; SetFlags((flags & ~pair[1]) & 0xFFF)
	//  (clears the flag bits in the mask; called under Common).
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		const uint32_t mask = pair[1];
		target->SetFlags((int)((target->m_Flags.m_Flags & ~mask) & 0xFFF));
	}

	//  Purpose: native @0x62E180 flag helper: when pair[0] is set,
	//  SetFlags on it with (flags & 0xFFF) | pair[1] (@0x500BE0
	//  thunk).
	static void Helper_62E180(ScriptThread*, int pair[2])
	{
		if (!pair || pair[0] == 0)
			return;
		Node* const target = (Node*)(uintptr_t)(uint32_t)pair[0];
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | (uint32_t)pair[1]));
	}

	//  Purpose: [thread+0x30] = -1 and clear the Sleeping bit
	//  (native frame-wait cancel tail in State_4DF2C0).
	static void ClearSleepingAndFrameWait(ScriptThread* thread)
	{
		if (!thread)
			return;
		thread->ClearSleepingAndFrameWait();
	}

	//  Purpose: frame-wait tail: wait on Scene::TotalFrames + 1
	//  (@A3DCE4) when scene-time synced, else
	//  Scene::NewFrameNumber + 1 (@A3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: float sine polynomial (@0x465AA0, callee-free leaf;
	//  character_action_ctrl Helper_465AA0 copy).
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
	//  sine leaf above.
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Purpose: float acos leaf (@0x465C80): used by the angle
	//  helpers @0x62B640/@0x4EE4E0 for direction angles.
	static float Helper_465C80(float x)
	{
		return acosf(x);
	}

	//  Purpose: float power leaf (@0x465E90, jmp to the CRT pow):
	//  powf(base, exponent).
	static float Helper_465E90(float base, float exponent)
	{
		return powf(base, exponent);
	}

	//  Purpose: vec3 copy (@0x484ED0, ECX = dst): dst[0..2] =
	//  src[0..2] (camera_system Helper_484ED0 copy).
	static void Helper_484ED0(float* dst, const float* src)
	{
		dst[0] = src[0];
		dst[1] = src[1];
		dst[2] = src[2];
	}

	//  Purpose: Hamilton product q0 * q1 into out (out may alias
	//  q0, as at the native call sites).
	static void QuatMul(const float* q0, const float* q1, float* out)
	{
		const float x0 = q0[0], y0 = q0[1], z0 = q0[2], w0 = q0[3];
		const float x1 = q1[0], y1 = q1[1], z1 = q1[2], w1 = q1[3];
		out[0] = w0 * x1 + x0 * w1 + y0 * z1 - z0 * y1;
		out[1] = w0 * y1 - x0 * z1 + y0 * w1 + z0 * x1;
		out[2] = w0 * z1 + x0 * y1 - y0 * x1 + z0 * w1;
		out[3] = w0 * w1 - x0 * x1 - y0 * y1 - z0 * z1;
	}

	//  Purpose: quaternion from a rotation matrix (@0x46BB10:
	//  ECX = out quat, arg = matrix words m[0..10] in the native
	//  {m00,m01,m02,_,m10,m11,m12,_,m20,m21,m22} layout; standard
	//  trace-branched conversion).
	static void Helper_46BB10(const float* m, float* out)
	{
		const float m00 = m[0], m01 = m[1], m02 = m[2];
		const float m10 = m[4], m11 = m[5], m12 = m[6];
		const float m20 = m[8], m21 = m[9], m22 = m[10];
		const float trace = m00 + m11 + m22;
		if (trace > 0.0f)
		{
			const float s = sqrtf(trace + 1.0f);
			const float inv = 0.5f / s;
			out[3] = s * 0.5f;
			out[0] = (m21 - m12) * inv;
			out[1] = (m02 - m20) * inv;
			out[2] = (m10 - m01) * inv;
			return;
		}
		if (m00 > m11 && m00 > m22)
		{
			const float s = sqrtf((m00 + 1.0f) - m11 - m22);
			out[0] = s * 0.5f;
			float inv = 0.0f;
			if (s != 0.0f)
				inv = 0.5f / s;
			out[3] = (m21 - m12) * inv;
			out[1] = (m01 + m10) * inv;
			out[2] = (m02 + m20) * inv;
			return;
		}
		if (m11 >= m22)
		{
			const float s = sqrtf((m11 + 1.0f) - m00 - m22);
			out[1] = s * 0.5f;
			float inv = 0.0f;
			if (s != 0.0f)
				inv = 0.5f / s;
			out[3] = (m02 - m20) * inv;
			out[0] = (m01 + m10) * inv;
			out[2] = (m12 + m21) * inv;
			return;
		}
		const float s = sqrtf((m22 + 1.0f) - m00 - m11);
		out[2] = s * 0.5f;
		float inv = 0.0f;
		if (s != 0.0f)
			inv = 0.5f / s;
		out[3] = (m10 - m01) * inv;
		out[0] = (m02 + m20) * inv;
		out[1] = (m12 + m21) * inv;
	}

	//  Purpose: angle clamp helper @0x629990: buf[0] =
	//  clamp(buf[1], buf[2]..) selecting the smaller-side signed
	//  angle (native: if v1 <= v2 && v1 != v2 keep v1 else v2).
	static void Helper_629990(ScriptThread*, float* buf)
	{
		if (!buf)
			return;
		if (buf[1] <= buf[2] && buf[2] != buf[1])
			buf[0] = buf[1];
		else
			buf[0] = buf[2];
	}

	//  Purpose: angle clamp helper @0x6299C0: buf[0] = v1 when
	//  v2 < v1 (strict), else v2.
	static void Helper_6299C0(ScriptThread*, float* buf)
	{
		if (!buf)
			return;
		if (buf[2] <= buf[1] && buf[1] != buf[2])
			buf[0] = buf[1];
		else
			buf[0] = buf[2];
	}

	//  Purpose: signed angle between unit vectors (@0x62B640):
	//  acos(clamp(dot)) negated when the cross y component is
	//  negative; buf layout {out, a0,a1,a2, b0,b1,b2} with the
	//  sign read from buf[5]*buf[1] - buf[2]*buf[4].
	static void Helper_62B640(ScriptThread*, float* buf)
	{
		if (!buf)
			return;
		float dot = buf[6] * buf[3] + buf[5] * buf[2] + buf[1] * buf[4];
		float clamped = dot;
		if (clamped < -1.0f)
			clamped = -1.0f;
		else if (clamped > 1.0f)
			clamped = 1.0f;
		const float angle = Helper_465C80(clamped);
		buf[0] = (buf[5] * buf[1] - buf[2] * buf[4] < 0.0f) ? -angle : angle;
	}

	//  Purpose: vector scale-to-length (@0x62BBD0): when the
	//  length squared of buf[3..5] exceeds buf[6]^2, normalize
	//  buf[3..5] and scale it by buf[6], storing the result into
	//  buf[0..2].
	static void Helper_62BBD0(ScriptThread*, float* buf)
	{
		if (!buf)
			return;
		float x = buf[3], y = buf[4], z = buf[5];
		const float len2 = x * x + y * y + z * z;
		if (buf[6] * buf[6] < len2)
		{
			if (len2 != 0.0f)
			{
				const float inv = 1.0f / sqrtf(len2);
				x *= inv;
				y *= inv;
				z *= inv;
			}
			x *= buf[6];
			y *= buf[6];
			z *= buf[6];
		}
		buf[0] = x;
		buf[1] = y;
		buf[2] = z;
	}

	//  Purpose: OverdoseVehicle/RigidBody accessors via asm shims
	//  (headers not visible in the script TU; mangled names
	//  verified against OverdoseVehicle.cpp.o/RigidBody.cpp.o).
	//  Receivers are the vehicle node words cast to this class.
	void SetSpringCoefficient_4CF0F0(float v) asm("_ZN15OverdoseVehicle20SetSpringCoefficientEf");
	void SetSpringDamping_4CF120(float v) asm("_ZN15OverdoseVehicle16SetSpringDampingEf");
	void SetStiffness_4CF160(float v) asm("_ZN15OverdoseVehicle12SetStiffnessEf");
	void SetCollMass_4CEF70(float v) asm("_ZN9RigidBody11SetCollMassEf");
	void SetElasticity_4CF080(float v) asm("_ZN9RigidBody13SetElasticityEf");
	void SetWheelRadius_4CF650(float v) asm("_ZN15OverdoseVehicle14SetWheelRadiusEf");
	void SetAxleHeight_4CF320(float v) asm("_ZN15OverdoseVehicle13SetAxleHeightEf");
	void SetTiltAngleSpeed_4CF360(float v) asm("_ZN15OverdoseVehicle17SetTiltAngleSpeedEf");
	void SetFrontPointVelocity_4CF3C0(const Vector4f& v) asm("_ZN15OverdoseVehicle21SetFrontPointVelocityERK7Vector4IfE");
	void SetRearPointVelocity_4CF430(const Vector4f& v) asm("_ZN15OverdoseVehicle20SetRearPointVelocityERK7Vector4IfE");
	void GetFrontPointVelocity_4CF390(Vector4f& v) const asm("_ZNK15OverdoseVehicle21GetFrontPointVelocityER7Vector4IfE");
	void GetRearPointVelocity_4CF400(Vector4f& v) const asm("_ZNK15OverdoseVehicle20GetRearPointVelocityER7Vector4IfE");
	void SetFrontPointT_4CF4A0(const Vector4f& v) asm("_ZN15OverdoseVehicle14SetFrontPointTERK7Vector4IfE");
	void SetRearPointT_4CF510(const Vector4f& v) asm("_ZN15OverdoseVehicle13SetRearPointTERK7Vector4IfE");
	void GetFrontPointT_4CF470(Vector4f& v) const asm("_ZNK15OverdoseVehicle14GetFrontPointTER7Vector4IfE");
	void GetRearPointT_4CF4E0(Vector4f& v) const asm("_ZNK15OverdoseVehicle13GetRearPointTER7Vector4IfE");
	void* GetLastNormalList_500DF0() asm("_ZN15OverdoseVehicle17GetLastNormalListEv");
	void* GetNormalList_500EC0() asm("_ZN15OverdoseVehicle13GetNormalListEv");
	void* GetHintnodeList_4CF6D0() const asm("_ZNK15OverdoseVehicle15GetHintnodeListEv");
	const Vector4f GetLinearVelocity_4CEEF0() const asm("_ZNK9RigidBody17GetLinearVelocityEv");
	void SetLinearVelocity_500C20(Vector4f& v) asm("_ZN9RigidBody17SetLinearVelocityER7Vector4IfE");
	void GetAngularVelocity_932530(Vector4f& v) const asm("_ZNK9RigidBody18GetAngularVelocityER7Vector4IfE");
	void SetAngularVelocity_932560(const Vector4f& v) asm("_ZN9RigidBody18SetAngularVelocityERK7Vector4IfE");
	void GetPositionT_4CF010(Vector4f& v) const asm("_ZNK9RigidBody12GetPositionTER7Vector4IfE");
	void SetPositionT_4CF040(const Vector4f& v) asm("_ZN9RigidBody12SetPositionTERK7Vector4IfE");
	void GetOrientationT_4CEFA0(Orientation& o) const asm("_ZNK9RigidBody15GetOrientationTER10QuaternionIfE");
	void SetOrientationT_4CEFD0(const Orientation& o) asm("_ZN9RigidBody15SetOrientationTERK10QuaternionIfE");

	static car_move_ctrl* VehicleOf(Node* node)
	{
		return (car_move_ctrl*)(void*)node;
	}

	//  Purpose: raw node field accessors at native byte offsets
	//  (vehicle object fields the baked script reads directly;
	//  camera_system Helper_4C8AC0 precedent).
	static float& NodeF(Node* node, int byteOffset)
	{
		return *reinterpret_cast<float*>((char*)node + byteOffset);
	}
	static uint32_t& NodeW(Node* node, int byteOffset)
	{
		return *reinterpret_cast<uint32_t*>((char*)node + byteOffset);
	}
	static uint32_t NodeWordVal(Node* node, int byteOffset)
	{
		return node ? NodeW(node, byteOffset) : 0;
	}
	static float NodeFloatVal(Node* node, int byteOffset)
	{
		return node ? NodeF(node, byteOffset) : 0.0f;
	}

	//  Purpose: ground-direction test @0x4D3BF0 (thread, out):
	//  converts the up-ish direction {0,1,0,0}
	//  (ConvertDirectionToWorldSpace @88C9C0 on the current node)
	//  and writes bit-pattern 1 to *out when the resulting y is
	//  negative, else 0 (callers compare against 0.0f; same shape
	//  as State_4DC210).
	static void Helper_4D3BF0(ScriptThread*, float* out)
	{
		float buf[4] = {0.0f, 1.0f, 0.0f, 0.0f};
		if (Node* const node = ScriptThread::CurrentScriptNode)
			node->ConvertDirectionToWorldSpace((int*)buf);
		*(uint32_t*)out = (buf[1] < 0.0f) ? 1u : 0u;
	}

	//  Purpose: drive-state test @0x4E8CE0 (thread, buf{out,delta}):
	//  value = node+0x330 + buf[1]; writes 0 to buf[0] when value
	//  is at/below both thresholds from the node+0x338 float list
	//  (elements 0 and scale18) or the matching node+0x360
	//  type-334 list elements are empty, else writes 1.
	static void Helper_4E8CE0(ScriptThread*, float* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !buf)
			return;
		DataType* const type18 = (DataType*)GlobalScriptsArray[18];
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		const int scale18 = ListElemScale(type18);
		const uint32_t base338 = NodeWordVal(node, 0x338);
		const float* floats338 = (base338 >= 0x1000000)
			? (const float*)(uintptr_t)*(const uint32_t*)(uintptr_t)(base338 + 4) : nullptr;
		const uint32_t list360 = NodeWordVal(node, 0x360);
		const float value = NodeFloatVal(node, 0x330) + buf[1];
		const float t0 = floats338 ? floats338[0] : 0.0f;
		const float t1 = floats338 ? floats338[scale18] : 0.0f;
		const bool e0 = ListElemWord(list360, type334, 0) == 0;
		const bool e1 = ListElemWord(list360, type334, 1) == 0;
		const bool below = (value <= t0 || e0) && (value <= t1 || e1);
		*(uint32_t*)&buf[0] = below ? 0u : 1u;
	}

	//  Purpose: drive-state test @0x4E8C60 (thread, buf{out,delta}):
	//  sibling test with thresholds at float-list elements 2 and
	//  3 (byte offsets scale18*8 and scale18*0xC) against the
	//  node+0x360 type-334 list elements 2 and 3.
	static void Helper_4E8C60(ScriptThread*, float* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !buf)
			return;
		DataType* const type18 = (DataType*)GlobalScriptsArray[18];
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		const int scale18 = ListElemScale(type18);
		const uint32_t base338 = NodeWordVal(node, 0x338);
		const float* floats338 = (base338 >= 0x1000000)
			? (const float*)(uintptr_t)*(const uint32_t*)(uintptr_t)(base338 + 4) : nullptr;
		const uint32_t list360 = NodeWordVal(node, 0x360);
		const float value = NodeFloatVal(node, 0x330) + buf[1];
		const float t2 = floats338 ? floats338[scale18 * 2] : 0.0f;
		const float t3 = floats338 ? floats338[scale18 * 3] : 0.0f;
		bool out1 = false;
		if (value > t2 && ListElemWord(list360, type334, 2) != 0)
			out1 = true;
		else if (!(value <= t3) && ListElemWord(list360, type334, 3) != 0)
			out1 = true;
		*(uint32_t*)&buf[0] = out1 ? 1u : 0u;
	}

	//  Purpose: teleport-eligibility test @0x4EE000 (thread, args
	//  float words): writes 1 to args[0] when the vehicle is
	//  already at the target stored at params+0x3E0/+0x3EC and
	//  the ground tests pass (Helper_4D3BF0 clear and
	//  Helper_4E8C60 set, with params+0x384/+0x3A4 gating), else 0.
	static void Helper_4EE000(ScriptThread* thread, float* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		float ground = 0.0f;
		Helper_4D3BF0(thread, &ground);
		if (ground != 0.0f && (int)pf(0xB0) > 2)
		{
			*(uint32_t*)&args[0] = 1u;
			return;
		}
		const float dx = pf(0x3E0) - args[1];
		const float dy = pf(0x3E4) - args[2];
		const float dz = pf(0x3E8) - args[3];
		if (dx * dx + dy * dy + dz * dz < 0.0001f)
		{
			const float d0 = fabsf(pf(0x3EC) - args[4]);
			const float d1 = fabsf(pf(0x3F0) - args[5]);
			const float d2 = fabsf(pf(0x3F4) - args[6]);
			const float d3 = fabsf(pf(0x3F8) - args[7]);
			if (d0 < 0.0001f && d1 < 0.0001f && d2 < 0.0001f && d3 < 0.0001f)
			{
				float buf[2] = {0.0f, pf(0x46C)};
				Helper_4E8C60(thread, buf);
				if (buf[0] != 0.0f)
				{
					const bool bVar2 = !(params[0x38C / sizeof(uint32_t)] == 0 &&
					                     params[0x3A4 / sizeof(uint32_t)] == 0);
					if (params[900 / sizeof(uint32_t)] == 0 || bVar2)
					{
						*(uint32_t*)&args[0] = 0u;
						return;
					}
				}
				*(uint32_t*)&args[0] = 1u;
				return;
			}
		}
		*(uint32_t*)&args[0] = 0u;
	}

	//  Purpose: heading-store helper @0x4D0350 (thread, 0; called
	//  from Helper_4D8420 when the vehicle is airborne): converts
	//  {0,1,0,0} from world space (ConvertDirectionFromWorldSpace
	//  @88CA20), normalizes its x/z, derives the signed heading
	//  angle via Helper_62B640 under CommonScriptNode, stores
	//  property 0x13 (tNUMBER) from node+0x2C8 and writes the
	//  angle back to node+0x2C8.
	static void Helper_4D0350(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		float buf[4] = {0.0f, 1.0f, 0.0f, 0.0f};
		node->ConvertDirectionFromWorldSpace((int*)buf);
		if (thread->HasCallStackRef())
			return;
		float nx = buf[0], ny = 0.0f, nz = buf[1];
		const float len2 = nx * nx + ny * ny + nz * nz;
		if (len2 != 0.0f)
		{
			const float inv = 1.0f / sqrtf(buf[0] * buf[0] + buf[1] * buf[1]);
			nx = buf[0] * inv;
			nz = buf[1] * inv;
			ny = inv * 0.0f;
		}
		float angleBuf[7] = {nx, ny, nz, 0.05f, 0.0f, 0.0f, 1.0f};
		//  Native builds {nx, ny, nz, 0.05f-bits?, ...} via stack
		//  aliasing; the observable parts are the normalized
		//  direction in words 0..2 and the unit word in word 6.
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62B640(thread, angleBuf);
		ScriptThread::CurrentScriptNode = node;
		float& slot = NodeF(node, 0x2C8);
		node->StoreProperty(0x13, &slot, tNUMBER);
		slot = NodeF(node, 0x2C8);
		slot = angleBuf[0];
	}

	//  Purpose: front/rear suspension point solver @0x4D8420
	//  (thread, args{mode}): anchors at node+0xEC vec3 (mode 0)
	//  or the world position (mode != 0). On the car branch
	//  (node byte +0x284 clear) it rotates the {0,0,1,0} direction
	//  by the inverse node quaternion (node+0xFC) or converts it
	//  to world space, then sets the front/rear points at
	//  anchor +/- 0.5*dir. On the bike branch it orients the
	//  params+0x230/+0x140 nodes from the params+0x394/+0x2B4
	//  world positions. Mode != 0 finishes with Helper_4D0350.
	static void Helper_4D8420(ScriptThread* thread, int* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		const int mode = args ? args[0] : 0;

		Vector4f anchor(0.0f, 0.0f, 0.0f, 0.0f);
		if (mode == 0)
		{
			anchor.x = NodeFloatVal(node, 0xEC);
			anchor.y = NodeFloatVal(node, 0xF0);
			anchor.z = NodeFloatVal(node, 0xF4);
		}
		else
		{
			node->GetWorldPos(anchor);
			if (thread->HasCallStackRef())
				return;
		}

		const unsigned char bikeByte = *(const unsigned char*)((const char*)node + 0x284);
		if (bikeByte == 0)
		{
			Vector4f posA;
			node->GetPos(posA);
			Vector4f posB;
			node->GetPos(posB);
			const float dz = posA.z - posB.z;
			float scaled[4] = {0.0f, 0.0f, dz, 0.0f};

			if (mode == 0)
			{
				float q[4] = {NodeFloatVal(node, 0xFC), NodeFloatVal(node, 0x100),
				              NodeFloatVal(node, 0x104), NodeFloatVal(node, 0x108)};
				const float inv = 1.0f / sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
				float conj[4] = {-q[0] * inv, -q[1] * inv, -q[2] * inv, q[3] * inv};
				float r1[4];
				float zeroDir[4] = {0.0f, 0.0f, 0.0f, 0.0f};
				QuatMul(conj, scaled, r1);
				QuatMul(r1, q, scaled);
				(void)zeroDir;
			}
			else
			{
				node->ConvertDirectionToWorldSpace((int*)scaled);
				if (thread->HasCallStackRef())
					return;
			}

			Vector4f front(anchor.x + scaled[0] * 0.5f, anchor.y + scaled[1] * 0.5f,
			               anchor.z + scaled[2] * 0.5f, 0.0f);
			VehicleOf(node)->SetFrontPointT_4CF4A0(front);
			Vector4f rear(anchor.x - scaled[0] * 0.5f, anchor.y - scaled[1] * 0.5f,
			              anchor.z - scaled[2] * 0.5f, 0.0f);
			VehicleOf(node)->SetRearPointT_4CF510(rear);
		}
		else
		{
			Node* const n230 = ParamNode(node, 0x230);
			Node* const n140 = ParamNode(node, 0x140);
			Orientation o230, o140;
			if (n230)
				n230->GetOrient(o230);
			if (n140)
				n140->GetOrient(o140);
			float ident[4] = {0.0f, 0.0f, 0.0f, 1.0f};
			if (n230)
				n230->SetOrient(*(Orientation*)ident);
			if (n140)
				n140->SetOrient(*(Orientation*)ident);

			Node* const n394 = (Node*)(uintptr_t)NodeWordVal(node, 0x394);
			Node* const n2b4 = ParamNode(node, 0x2B4);
			Vector4f p1, p2;
			if (n394)
				n394->GetWorldPos(p1);
			if (n2b4)
				n2b4->GetWorldPos(p2);
			Vector4f half((p1.x - p2.x) * 0.5f, (p1.y - p2.y) * 0.5f,
			              (p1.z - p2.z) * 0.5f, 0.0f);
			Vector4f front(anchor.x + half.x, anchor.y + half.y, anchor.z + half.z, 0.0f);
			VehicleOf(node)->SetFrontPointT_4CF4A0(front);
			if (thread->HasCallStackRef())
				return;

			Vector4f p3, p4;
			if (n2b4)
				n2b4->GetWorldPos(p3);
			if (n394)
				n394->GetWorldPos(p4);
			Vector4f rear(anchor.x + (p3.x - p4.x) * 0.5f, anchor.y + (p3.y - p4.y) * 0.5f,
			              anchor.z + (p3.z - p4.z) * 0.5f, 0.0f);
			VehicleOf(node)->SetRearPointT_4CF510(rear);
			if (thread->HasCallStackRef())
				return;

			if (n230)
				n230->SetOrient(o230);
			if (n140)
				n140->SetOrient(o140);
		}

		if (mode != 0)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_4D0350(thread, nullptr);
		}
	}

	//  Purpose: vehicle orientation integrator @0x4D18D0 (thread,
	//  dt): tracks the stored world orientation at
	//  params+0x344 when params+0x4C clears, counter-rotates the
	//  params+0x12C orientation buffer (params+0x300 vec4) by the
	//  heading change, emits scripts 0x1BA/0x1BC/0x1BD around the
	//  params+0x510 slip accumulator, handles the drift counter
	//  at params+0x508/0x50C, the airborne flag at params+0x4E8
	//  (property 0x696 == 0x14), and finishes with scripts
	//  0x1BF/0x1BE, 0x1C0 and 0x1C1 with the integrated quat.
	static void Helper_4D18D0(ScriptThread* thread, float* dtArg)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const float dt = dtArg ? *dtArg : 0.0f;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		auto pw = [&](int off) -> uint32_t& { return params[off / sizeof(uint32_t)]; };

		float orientBuf[4] = {pf(0x12C), pf(0x130), pf(0x134), pf(0x138)};

		if ((int)pw(0x4C) == 0)
		{
			if ((int)pw(0x334) == 0)
			{
				node->_86B4B0(0x90);
				pw(0x334) = 1;
				float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
				node->GetWorldOrient((int*)wo);
				node->_86B4B0(0x92);
				pf(0x344) = wo[0];
				pf(0x348) = wo[1];
				pf(0x34C) = wo[2];
				pf(0x350) = wo[3];
				if (thread->HasCallStackRef())
					return;
			}
		}
		else if ((int)pw(0x334) != 0)
		{
			node->_86B4B0(0x90);
			pw(0x334) = 0;
			node->_86B4B0(0xBE);
			pw(0x438) = 1;
		}

		if ((int)pw(0x470) == 3)
		{
			node->_86B4B0(0x90);
			pw(0x334) = 0;
		}

		{
			uint32_t zero = 0;
			node->AddScriptProperty(0x22, &zero);
		}

		bool bailSaved = false;
		if ((int)pw(0x334) == 0)
		{
			float q[4] = {NodeFloatVal(node, 0x298), NodeFloatVal(node, 0x29C),
			              NodeFloatVal(node, 0x2A0), NodeFloatVal(node, 0x2A4)};
			if (q[2] >= 0.0f)
			{
				node->_86B4B0(0xE1);
				pw(0x510) = 0;
				int prop12 = 0;
				PollWord_869E80(node, 0x12, &prop12);
				if (prop12 == 3)
				{
					node->TriggerGlobalScript(0x1BB, nullptr);
					if (thread->HasCallStackRef())
						return;
				}
				{
					uint32_t zero = 0;
					node->AddScriptProperty(0x22, &zero);
				}
				node->_86B4B0(0xDF);
				pw(0x508) = pw(0x508) + 1;
				if ((int)pw(0x508) > 5)
				{
					node->_86B4B0(0xE0);
					pw(0x50C) = 0;
					float b1[4] = {0.5f, 0.5f, 0.5f, 0.0f};
					node->TriggerGlobalScript(0x1BC, b1);
					if (thread->HasCallStackRef())
						return;
					float v8[3] = {0.0f, 0.0f, 0.0f};
					PollWord_869E80(node, 8, (int*)v8);
					float b2[4] = {v8[0], v8[1], v8[2], 0.0f};
					node->TriggerGlobalScript(0x1BD, b2);
					bailSaved = thread->HasCallStackRef();
					goto clamp508;
				}
				if ((int)pw(0x50C) != 0)
				{
					float v4[3] = {0.0f, 0.0f, 0.0f};
					PollWord_869E80(node, 4, (int*)v4);
					float bD[4] = {0.0f, 0.0f, -v4[2], 1.0f};
					node->TriggerGlobalScript(0x1BA, bD);
					if (thread->HasCallStackRef())
						return;
					float bC[4] = {4.0f, 4.0f, 0.5f, 1.0f};
					node->TriggerGlobalScript(0x1BC, bC);
					if (thread->HasCallStackRef())
						return;
					float v8b[3] = {0.0f, 0.0f, 0.0f};
					PollWord_869E80(node, 8, (int*)v8b);
					float v4b[3] = {0.0f, 0.0f, 0.0f};
					PollWord_869E80(node, 4, (int*)v4b);
					float bE[3] = {v4b[2] + v8b[2], 1.0f, 0.0f};
					node->TriggerGlobalScript(0x1BD, bE);
					if (thread->HasCallStackRef())
						return;
					float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
					if (Node* const parent = node->m_Parent)
						parent->GetWorldOrient((int*)wo);
					float r[4];
					float negQ[4] = {-wo[0], -wo[1], -wo[2], wo[3]};
					float stored[4] = {pf(0x344), pf(0x348), pf(0x34C), pf(0x350)};
					QuatMul(stored, negQ, r);
					orientBuf[0] = r[0];
					orientBuf[1] = r[1];
					orientBuf[2] = r[2];
					orientBuf[3] = r[3];
				}
			}
			else if ((int)pw(0x50C) == 0)
			{
				uint32_t zero = 0;
				node->AddScriptProperty(0x22, &zero);
				if ((int)pw(0x38C) == 0)
				{
					float dec = 0.0f;
					if ((int)pw(0x384) == 0)
					{
						Vector4f rearVel;
						VehicleOf(node)->GetRearPointVelocity_4CF400(rearVel);
						if (q[2] > -1.0f)
						{
							node->_86B4B0(0xE1);
							pf(0x510) -= dt * 0.5f;
						}
						if (pf(0x510) <= 3.5f)
							goto clampSlip;
						node->_86B4B0(0xE1);
						dec = dt * 0.5f;
					}
					else
					{
						node->_86B4B0(0xE1);
						dec = dt * 3.0f;
					}
					pf(0x510) -= dec;
				}
				else
				{
					node->_86B4B0(0xE1);
					pf(0x510) = dt * 2.0f + pf(0x510);
				}
			clampSlip:
				float clamped = pf(0x510);
				if (clamped < 0.0f)
					clamped = 0.0f;
				else if (clamped > 6.0f)
					clamped = 6.0f;
				node->_86B4B0(0xE1);
				pf(0x510) = clamped;
				float ang = clamped - 1.0f;
				if (ang < 0.0f)
					ang = 0.0f;
				else if (ang > 3.1415927f)
					ang = 3.1415927f;
				const float half = ang * -0.5f;
				float cosv = Helper_4659A0(half);
				float sinv = Helper_465AA0(half);
				if (fabsf(cosv) < 1.1920929e-07f)
					cosv = 0.0f;
				if (fabsf(sinv) < 1.1920929e-07f)
					sinv = 0.0f;
				float spin[4] = {0.0f, 0.0f, sinv, cosv};
				float base4[4] = {pf(0x12C), pf(0x130), pf(0x134), pf(0x138)};
				float spun[4];
				QuatMul(base4, spin, spun);
				orientBuf[0] = spun[0];
				orientBuf[1] = spun[1];
				orientBuf[2] = spun[2];
				orientBuf[3] = spun[3];
				const float slipScale = pf(0x510) * 2.0f * 0.16666667f;
				float v4c[3] = {0.0f, 0.0f, 0.0f};
				PollWord_869E80(node, 4, (int*)v4c);
				float bA[4] = {0.0f, -v4c[2] * slipScale, 0.0f, 1.0f};
				node->TriggerGlobalScript(0x1BA, bA);
				if (thread->HasCallStackRef())
					return;
			}
		}
		else
		{
			uint32_t zero = 0;
			node->AddScriptProperty(0x22, &zero);
			node->_86B4B0(0xDF);
			pw(0x508) = pw(0x508) - 1;
			if ((int)pw(0x508) < -5)
			{
				float v4[3] = {0.0f, 0.0f, 0.0f};
				PollWord_869E80(node, 4, (int*)v4);
				float bD[4] = {0.0f, 0.0f, -v4[2], 1.0f};
				node->TriggerGlobalScript(0x1BA, bD);
				if (thread->HasCallStackRef())
					return;
				node->_86B4B0(0xDF);
				pw(0x508) = (uint32_t)-5;
				node->_86B4B0(0xE0);
				float bC[4] = {4.0f, 4.0f, 0.5f, 1.0f};
				node->TriggerGlobalScript(0x1BC, bC);
				pw(0x50C) = 1;
				if (thread->HasCallStackRef())
					return;
				float v8[3] = {0.0f, 0.0f, 0.0f};
				PollWord_869E80(node, 8, (int*)v8);
				float v4b[3] = {0.0f, 0.0f, 0.0f};
				PollWord_869E80(node, 4, (int*)v4b);
				float bE[3] = {v4b[2] + v8[2], 1.0f, 0.0f};
				node->TriggerGlobalScript(0x1BD, bE);
				if (thread->HasCallStackRef())
					return;
			}
			float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			if (Node* const parent = node->m_Parent)
				parent->GetWorldOrient((int*)wo);
			float negQ[4] = {-wo[0], -wo[1], -wo[2], wo[3]};
			float stored[4] = {pf(0x344), pf(0x348), pf(0x34C), pf(0x350)};
			float r[4];
			QuatMul(stored, negQ, r);
			orientBuf[0] = r[0];
			orientBuf[1] = r[1];
			orientBuf[2] = r[2];
			orientBuf[3] = r[3];
			bailSaved = thread->HasCallStackRef();
			if (bailSaved)
				return;
		}

	clamp508:
		if (bailSaved)
			return;
		if ((int)pw(0x508) < -5)
		{
			node->_86B4B0(0xDF);
			pw(0x508) = (uint32_t)-5;
		}
		if ((int)pw(0x508) > 5)
		{
			node->_86B4B0(0xDF);
			pw(0x508) = 5;
		}

		bool local60 = false;
		if ((int)pw(0x270) != 0)
		{
			int tmpF5 = 0;
			if (Node* const n270 = (Node*)(uintptr_t)pw(0x270))
				n270->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&tmpF5);
			int prop696 = 0;
			node->GetScriptEntityPropertyValue(0x696, (uint8_t*)&prop696);
			if (prop696 == 0x14)
			{
				float q[4] = {NodeFloatVal(node, 0x298), NodeFloatVal(node, 0x29C),
				              NodeFloatVal(node, 0x2A0), NodeFloatVal(node, 0x2A4)};
				local60 = true;
				uint32_t flag = 1;
				bool savedRef = false;
				if (q[2] < 0.0f || (int)pw(0x3A4) != 0 || (int)pw(0x38C) != 0)
				{
					if ((int)pw(0x4E8) != 0)
					{
						Vector4f rearVel;
						VehicleOf(node)->GetRearPointVelocity_4CF400(rearVel);
						if (rearVel.z < -0.5f)
						{
							Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
							uint32_t parentWord = (uint32_t)(uintptr_t)node->m_Parent;
							float sbufF[5];
							sbufF[0] = *(const float*)&parentWord;
							sbufF[1] = 0.0f;
							sbufF[2] = 0.5f;
							sbufF[3] = 0.5f;
							sbufF[4] = 1.0f;
							SendScript_869E60(target, -8, sbufF);
							savedRef = thread->HasCallStackRef();
							flag = 0;
						}
					}
				}
				else if ((int)pw(0x4E8) == 0)
				{
					float bC[4] = {0.4f, 4.0f, 0.4f, 1.0f};
					node->TriggerGlobalScript(0x1BC, bC);
					if (thread->HasCallStackRef())
						return;
					Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
					uint32_t sbuf[5];
					const float f06 = 0.6f, f10 = 1.0f, f16 = 1.6f;
					sbuf[0] = (uint32_t)(uintptr_t)ParamNode(CommonScriptNode, 0x84);
					sbuf[1] = pw(0x278);
					sbuf[2] = *(const uint32_t*)&f06;
					sbuf[3] = *(const uint32_t*)&f10;
					sbuf[4] = *(const uint32_t*)&f16;
					SendScript_869E60(target, -8, sbuf);
					savedRef = thread->HasCallStackRef();
				}
				if (!savedRef && flag != 0xFFFFFFFFu)
				{
					node->_86B4B0(0xD9);
					pw(0x4E8) = flag;
				}
				else if (!savedRef)
				{
					node->_86B4B0(0xD9);
					pw(0x4E8) = flag;
				}
			}
		}

		float scale5c = 0.4f;
		if ((int)pw(0x334) == 0)
			scale5c = 0.03f;
		float q2[4] = {NodeFloatVal(node, 0x298), NodeFloatVal(node, 0x29C),
		              NodeFloatVal(node, 0x2A0), NodeFloatVal(node, 0x2A4)};
		int scriptId = 0x1BF;
		float* scriptArgs = nullptr;
		float convBuf[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		const unsigned char bikeByte = *(const unsigned char*)((const char*)node + 0x284);
		if (bikeByte == 0 || (int)pw(0x334) != 0 || q2[2] >= 0.5f)
		{
			scriptId = 0x1BF;
			scriptArgs = nullptr;
		}
		else
		{
			Vector4f inVec;
			tBuiltin->GetInVector(inVec);
			float inBuf[4] = {inVec.x, inVec.y, inVec.z, inVec.a};
			node->ConvertDirectionToWorldSpace((int*)inBuf);
			if (thread->HasCallStackRef())
				return;
			convBuf[0] = inBuf[0];
			convBuf[1] = inBuf[1];
			convBuf[2] = inBuf[2];
			convBuf[3] = inBuf[3];
			if (inBuf[1] > 0.0f)
			{
				Vector4f rightVec;
				tBuiltin->GetRightVector(rightVec);
				float rightBuf[4] = {rightVec.x, rightVec.y, rightVec.z, rightVec.a};
				node->ConvertDirectionToWorldSpace((int*)rightBuf);
				//  Cross of up-converted and right-converted forms
				//  the matrix input to Helper_46BB10 natively.
				float mat[11] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
				mat[0] = inBuf[0];
				mat[1] = inBuf[1];
				mat[2] = inBuf[2];
				mat[4] = rightBuf[0];
				mat[5] = rightBuf[1];
				mat[6] = rightBuf[2];
				float mq[4] = {0.0f, 0.0f, 0.0f, 0.0f};
				Helper_46BB10(mat, mq);
				float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
				if (Node* const parent = node->m_Parent)
					parent->GetWorldOrient((int*)wo);
				float neg[4] = {-wo[0], -wo[1], -wo[2], wo[3]};
				float r1[4];
				QuatMul(mq, neg, r1);
				QuatMul(orientBuf, r1, orientBuf);
				if (thread->HasCallStackRef())
					return;
			}
			scriptId = 0x1BE;
			orientBuf[0] = -1.0f;
			scriptArgs = orientBuf;
		}
		node->TriggerGlobalScript(scriptId, scriptArgs);
		if (thread->HasCallStackRef())
			return;

		float bC0[4] = {scale5c * 100.0f, orientBuf[3], 0.0f, 0.0f};
		node->TriggerGlobalScript(0x1C0, bC0);
		if (!thread->HasCallStackRef())
		{
			float bC1[5] = {orientBuf[0], orientBuf[1], orientBuf[2], orientBuf[3], orientBuf[3]};
			node->TriggerGlobalScript(0x1C1, bC1);
			if (!thread->HasCallStackRef() && !local60 && (int)pw(0x4E8) != 0)
			{
				node->_86B4B0(0xD9);
				pw(0x4E8) = 0;
				if (ParamWord(ParamNode(CacheScriptNode, 0x258), 0x24) ==
				    (uint32_t)(uintptr_t)node->m_Parent)
				{
					Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
					uint32_t sbuf[5];
					const float fh1 = 0.5f, fh2 = 0.5f, fone = 1.0f;
					sbuf[0] = (uint32_t)(uintptr_t)node->m_Parent;
					sbuf[1] = 0;
					sbuf[2] = *(const uint32_t*)&fh1;
					sbuf[3] = *(const uint32_t*)&fh2;
					sbuf[4] = *(const uint32_t*)&fone;
					SendScript_869E60(target, -8, sbuf);
				}
			}
		}
	}

	//  Purpose: in-place quat normalize modelled for the native
	//  16-byte buffer copy @0x48F2C0 (character_bone_ctrl
	//  precedent): scales the vec4 to unit length.
	static void NormalizeQuat_48F2C0(float q[4])
	{
		const float len = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
		if (len != 0.0f)
		{
			q[0] /= len;
			q[1] /= len;
			q[2] /= len;
			q[3] /= len;
		}
	}

	//  Purpose: steering integrator @0x4E1B80 (thread, dt): wraps
	//  the roll/yaw accumulators (params+0x308 by params+0x404,
	//  params+0x30C by params+0x400; journals 0x89/0x8A), then
	//  applies the composed axis quats via SetOrient (car branch
	//  gated on parent params+0x10 in {0x15,0x16,0xC,0x1E} with
	//  the 0x1AA script replay on params+0x3D0; bike branch uses
	//  the params+0x188 angle at -0.3 scale).
	static void Helper_4E1B80(ScriptThread* thread, float* dtArg)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const float dt = dtArg ? *dtArg : 0.0f;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		float baseQ[4] = {pf(0x2F8), pf(0x2FC), pf(0x300), pf(0x304)};
		const float invLen = 1.0f / sqrtf(baseQ[0] * baseQ[0] + baseQ[1] * baseQ[1] +
		                                  baseQ[2] * baseQ[2] + baseQ[3] * baseQ[3]);
		float conjQ[4] = {-baseQ[0] * invLen, -baseQ[1] * invLen, -baseQ[2] * invLen, baseQ[3] * invLen};

		node->_86B4B0(0x89);
		float roll = pf(0x404) * dt + pf(0x308);
		pf(0x308) = roll;
		ScriptThread::CurrentScriptNode = node;
		roll = roll - (float)std::lround((double)(roll * 0.15915494f)) * 6.2831855f;
		node->_86B4B0(0x89);
		pf(0x308) = roll;

		float quatX[4] = {0.0f, 0.0f, 0.0f, 1.0f};
		if (!thread->HasCallStackRef())
		{
			float cs = Helper_4659A0(roll * -0.5f);
			float sn = Helper_465AA0(roll * -0.5f);
			if (fabsf(cs) < 1.1920929e-07f)
				cs = 0.0f;
			if (fabsf(sn) < 1.1920929e-07f)
				sn = 0.0f;
			quatX[0] = sn;
			quatX[3] = cs;
		}

		node->_86B4B0(0x8A);
		float yaw = pf(0x400) * dt + pf(0x30C);
		pf(0x30C) = yaw;
		ScriptThread::CurrentScriptNode = node;
		yaw = yaw - (float)std::lround((double)(yaw * 0.15915494f)) * 6.2831855f;
		node->_86B4B0(0x8A);
		pf(0x30C) = yaw;
		if (thread->HasCallStackRef())
			return;

		float quatY[4] = {0.0f, 0.0f, 0.0f, 1.0f};
		{
			float cs = Helper_4659A0(yaw * -0.5f);
			float sn = Helper_465AA0(yaw * -0.5f);
			if (fabsf(cs) < 1.1920929e-07f)
				cs = 0.0f;
			if (fabsf(sn) < 1.1920929e-07f)
				sn = 0.0f;
			quatY[1] = sn;
			quatY[3] = cs;
		}
		float quatZ[4] = {0.0f, 0.0f, 0.0f, 1.0f};
		{
			float cs = Helper_4659A0(-1.5707963f);
			float sn = Helper_465AA0(-1.5707963f);
			if (fabsf(cs) < 1.1920929e-07f)
				cs = 0.0f;
			if (fabsf(sn) < 1.1920929e-07f)
				sn = 0.0f;
			quatZ[2] = sn;
			quatZ[3] = cs;
		}

		if ((int)params[0x474 / sizeof(uint32_t)] == 0)
		{
			node->SetOrient(*(Orientation*)conjQ);
			node->SetOrient(*(Orientation*)baseQ);
			float q1[4] = {quatY[0], quatY[1], quatY[2], quatY[3]};
			node->SetOrient(*(Orientation*)q1);
			float q2[4] = {quatZ[0], quatZ[1], quatZ[2], quatZ[3]};
			node->SetOrient(*(Orientation*)q2);

			Node* const parent = node->m_Parent;
			const int parentMode = parent && parent->m_Parameters
				? (int)parent->m_Parameters[0x10 / sizeof(uint32_t)] : 0;
			if (parentMode == 0x15 || parentMode == 0x16 || parentMode == 0xC || parentMode == 0x1E)
			{
				node->SetOrient(*(Orientation*)q1);
				node->SetOrient(*(Orientation*)quatX);
				if (parentMode != 0x1E)
				{
					if ((int)params[0x3D0 / sizeof(uint32_t)] != 0)
					{
						float nq[4] = {quatX[0], quatX[1], quatX[2], quatX[3]};
						NormalizeQuat_48F2C0(nq);
						NormalizeQuat_48F2C0(nq);
						node->TriggerGlobalScript(0x1AA, nq);
						if (thread->HasCallStackRef())
							return;
					}
					Vector4f inVec;
					tBuiltin->GetInVector(inVec);
					float q3[4] = {0.0f, 0.0f, 0.0f, 1.0f};
					{
						float cs = Helper_4659A0(yaw * 3.0f * -0.5f);
						float sn = Helper_465AA0(yaw * 3.0f * -0.5f);
						if (fabsf(cs) < 1.1920929e-07f)
							cs = 0.0f;
						if (fabsf(sn) < 1.1920929e-07f)
							sn = 0.0f;
						q3[0] = sn;
						q3[3] = cs;
					}
					NormalizeQuat_48F2C0(q3);
					node->_86B4B0(0x8A);
					{
						DataType* const list65 = (DataType*)GlobalScriptsArray[65];
						const uint32_t handle = params[0x190 / sizeof(uint32_t)];
						if (handle >= 0x1000000)
						{
							const uint32_t mid = *(const uint32_t*)(uintptr_t)(handle + 4);
							if (mid >= 0x1000000)
							{
								const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
								if (base >= 0x1000000)
									std::memcpy(q3, (const void*)(uintptr_t)(base + 4 * ListElemScale(list65)), 16);
							}
						}
					}
					node->SetOrient(*(Orientation*)q3);
					return;
				}
			}
		}
		else
		{
			node->SetOrient(*(Orientation*)conjQ);
			node->SetOrient(*(Orientation*)baseQ);
			float qb[4] = {0.0f, 0.0f, 0.0f, 1.0f};
			{
				const float a = pf(0x188) * -0.3f * -0.5f;
				float cs = Helper_4659A0(a);
				float sn = Helper_465AA0(a);
				if (fabsf(cs) < 1.1920929e-07f)
					cs = 0.0f;
				if (fabsf(sn) < 1.1920929e-07f)
					sn = 0.0f;
				qb[0] = sn;
				qb[3] = cs;
			}
			node->SetOrient(*(Orientation*)qb);
			node->SetOrient(*(Orientation*)quatX);
		}
	}

	//  Purpose: vehicle attach helper @0x4D0600 (thread, 0; called
	//  from State_4DEAF0 and State_4F9C80): when the player is in
	//  this vehicle (Cache+0x258 params+0x24 == parent and the
	//  door state != 0x18) and params+0x4E4 is clear, journals
	//  0xD8, sets params+0x4E4, fires script 0x1B5, probes ahead
	//  with the shared probe (GetSharedProbe @88C790), projects
	//  the collision volume onto the ground, sends scripts
	//  0x3A/0x44/0x47, and teleports the vehicle via script
	//  0xFFFB/0xFFFC sends.
	static void Helper_4D0600(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		Node* const cache258 = ParamNode(CacheScriptNode, 0x258);
		const bool isPlayerVehicle = cache258 && cache258->m_Parameters &&
			cache258->m_Parameters[0x24 / sizeof(uint32_t)] ==
				(uint32_t)(uintptr_t)node->m_Parent &&
			ParamNode(CommonScriptNode, 0x84) &&
			ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48) &&
			ParamNode(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48), 0x18) &&
			(int)ParamWord(ParamNode(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48), 0x18), 0x6C) != 0x18;
		if ((int)params[0x4E4 / sizeof(uint32_t)] != 0 || !isPlayerVehicle)
			return;

		node->_86B4B0(0xD8);
		params[0x4E4 / sizeof(uint32_t)] = 1;
		float buf1B5[6] = {0.0f, 0.0f, 0.0f, 1.0f, 0.3f, 1.0f};
		node->TriggerGlobalScript(0x1B5, buf1B5);
		if (thread->HasCallStackRef())
			return;

		Vector4f worldPos;
		node->GetWorldPos(worldPos);
		if (thread->HasCallStackRef())
			return;

		Vector4f rightVec;
		tBuiltin->GetRightVector(rightVec);
		float dirBuf[4] = {rightVec.x, rightVec.y, rightVec.z, rightVec.a};
		node->ConvertDirectionToWorldSpace((int*)dirBuf);
		float target[3] = {worldPos.x + dirBuf[0] * 5.0f, worldPos.y + dirBuf[1] * 5.0f,
		                   worldPos.z * 0.0f + dirBuf[2] * 5.0f};
		float flatTarget[3] = {target[0], target[1], worldPos.z + dirBuf[2] * 5.0f};
		(void)target;

		node->_86B4B0(0xE3);
		params[0x518 / sizeof(uint32_t)] = 0;
		CollisionProbe* probe = nullptr;
		node->GetSharedProbe(&probe);
		if (thread->HasCallStackRef())
			return;

		float finalPos[3] = {flatTarget[0], flatTarget[1], flatTarget[2]};
		if (probe)
		{
			node->TriggerGlobalScript(0xB8, nullptr);
			if (thread->HasCallStackRef())
				return;
			float diff[3] = {flatTarget[0] - worldPos.x, flatTarget[1] - worldPos.y,
			                 flatTarget[2] - worldPos.z};
			const float len = sqrtf(diff[0] * diff[0] + diff[1] * diff[1] + diff[2] * diff[2]);
			if (diff[0] * diff[0] + diff[1] * diff[1] + diff[2] * diff[2] != 0.0f)
			{
				const float inv = 1.0f / len;
				diff[0] *= inv;
				diff[1] *= inv;
				diff[2] *= inv;
			}
			float seg[4] = {diff[0] * len, diff[1] * len, diff[2] * len, 0.0f};
			float mid[3] = {worldPos.x + seg[0] * 0.5f, worldPos.y + seg[1] * 0.5f,
			                worldPos.z + seg[2] * 0.5f};
			node->SetPos(Vector4f(mid[0], mid[1], mid[2], 0.0f));
			const float probeF0 = 0.2f;
			*(uint32_t*)((char*)probe + 0xF0) = *(const uint32_t*)&probeF0;
			{
				const float propF3 = len * 0.6f;
				probe->CallPropertySetter(0xF3, &propF3);
			}
			*(uint32_t*)((char*)probe + 0xE8) = ParamWord(CommonScriptNode, 0xBC);
			if (thread->HasCallStackRef())
				return;
			if (node->m_Parent)
			{
				int arg = (int)(uintptr_t)node->m_Parent;
				node->m_Parent->TriggerScript(0x3A, 0x3A, (const uint8_t*)&arg);
			}
			if (thread->HasCallStackRef())
				return;
			node->TriggerScript(0x44, 0xAE, nullptr);
			if (thread->HasCallStackRef())
				return;

			float arg47[6] = {worldPos.x, worldPos.y, worldPos.z, flatTarget[0],
			                  flatTarget[1], flatTarget[2]};
			node->TriggerScript(0x47, 0xB1, (const uint8_t*)arg47);
			if (arg47[0] != 0.0f)
			{
				const float prop119Val = 0.125f;
				float prop119 = prop119Val;
				node->GetScriptEntityPropertyValue(0x119, (uint8_t*)&prop119);
				if (prop119 <= 0.0f)
				{
					node->_86B4B0(0xE3);
					params[0x518 / sizeof(uint32_t)] = 1;
				}
				else
				{
					finalPos[0] = arg47[0];
					finalPos[1] = arg47[1];
					finalPos[2] = arg47[2];
				}
			}
		}

		node->SetWorldPos((int*)finalPos);
		if (thread->HasCallStackRef())
			return;
		float orientBuf[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		node->GetWorldOrient((int*)orientBuf);
		node->SetWorldOrient(*(Orientation*)orientBuf);
		if (!thread->HasCallStackRef())
		{
			if ((int)params[0x518 / sizeof(uint32_t)] == 0)
			{
				Node* const targetNode = ParamNode(ParamNode(CacheScriptNode, 0x258), 0x114);
				Vector4f zeroVec4;
				tBuiltin->GetZeroVector(zeroVec4);
				float sbuf9[4];
				{
					const uint32_t parentBits = (uint32_t)(uintptr_t)node->m_Parent;
					sbuf9[0] = *(const float*)&parentBits;
				}
				sbuf9[1] = zeroVec4.x;
				sbuf9[2] = zeroVec4.y;
				sbuf9[3] = zeroVec4.z;
				SendScript_869E60(node->m_Parent, -9, sbuf9);
				if (thread->HasCallStackRef())
					return;
				uint32_t sbuf[5];
				sbuf[0] = ParamWord(ParamNode(CacheScriptNode, 0x258), 0x114);
				const float fh = 0.5f;
				sbuf[1] = 0;
				sbuf[2] = *(const uint32_t*)&fh;
				sbuf[3] = *(const uint32_t*)&fh;
				const float f1 = 1.0f;
				sbuf[4] = *(const uint32_t*)&f1;
				SendScript_869E60(targetNode, -8, sbuf);
				if (thread->HasCallStackRef())
					return;
			}
			SendScript_869E60(node, -5, nullptr);
			if (!thread->HasCallStackRef())
			{
				uint32_t sbuf[3];
				sbuf[0] = (uint32_t)(uintptr_t)node;
				sbuf[1] = 1;
				const float f12 = 1.2f;
				sbuf[2] = *(const uint32_t*)&f12;
				SendScript_869E60(node, -4, sbuf);
			}
		}
		(void)pf;
	}

	//  Purpose: vehicle setup helper @0x4FDD70 (thread, 0; called
	//  from State_4FF270): resolves the named child nodes into
	//  params slots (CameraPos/CameraCtrl, Physics_*, lights,
	//  exhausts, sirens, stars), disables the light nodes under
	//  CommonScriptNode, stores the world pos/orient snapshots,
	//  pushes the wheel/window hint nodes into the params+0x190
	//  list, and on the bike branch (parent params+0x10 == 1)
	//  sets byte +0x284, scales params+0x6C and calls the
	//  indexed script entry 0x47 on the parent.
	static void Helper_4FDD70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		auto pw = [&](int off) -> uint32_t& { return params[off / sizeof(uint32_t)]; };

		auto findStore = [&](const char* name, int journal, int paramOff) -> bool
		{
			int findArgs[2] = {0, (int)(uintptr_t)name};
			node->FindNode_Impl(findArgs);
			node->_86B4B0((uint32_t)journal);
			pw(paramOff) = (uint32_t)findArgs[0];
			return thread->HasCallStackRef();
		};

		pw(0x270) = (uint32_t)(uintptr_t)ParamNode(CommonScriptNode, 0x84);
		node->_86B4B0(0x73);
		if (findStore("CameraPos", 0x85, 0x2D8))
			return;
		if (findStore("CameraCtrl", 0x39, 0x13C))
			return;

		{
			float wp[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			node->GetWorldPos(*(Vector4f*)wp);
			node->_86B4B0(0xBC);
			pf(0x41C) = wp[0];
			pf(0x420) = wp[1];
			pf(0x424) = wp[2];
		}
		if (thread->HasCallStackRef())
			return;
		{
			float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			node->GetWorldOrient((int*)wo);
			node->_86B4B0(0xBD);
			pf(0x428) = wo[0];
			pf(0x42C) = wo[1];
			pf(0x430) = wo[2];
			pf(0x434) = wo[3];
		}
		if (thread->HasCallStackRef())
			return;

		Node* const parent = node->m_Parent;
		const bool isBike = parent && parent->m_Parameters &&
			parent->m_Parameters[0x10 / sizeof(uint32_t)] == 1;
		if (isBike)
		{
			*(unsigned char*)((char*)node + 0x284) = 1;
			if (Node* const p14 = ParamNode(parent, 0x14))
			{
				const float v = 0.3f;
				p14->m_Parameters[0xA0 / sizeof(uint32_t)] = *(const uint32_t*)&v;
			}
			node->_86B4B0(0x0C);
		}
		else
		{
			*(unsigned char*)((char*)node + 0x284) = 0;
			if (findStore("Physics_01", 0x54, 0x1CC))
				return;
			if (findStore("Physics_02", 0x55, 0x1D0))
				return;
			if (findStore("Physics_03", 0x56, 0x1D4))
				return;
			if (findStore("Physics_Driverdoor", 0x57, 0x1D8))
				return;
		}

		Helper_4F93E0_Modelled(thread);
		if (thread->HasCallStackRef())
			return;
		{
			const float half = 0.5f;
			VehicleOf(node)->SetWheelRadius_4CF650(half);
		}
		if (findStore("SpecialPivot_01", 0x15, 0x90))
			return;
		if (findStore("Door_Left_01", 0x4B, 0x184))
			return;

		{
			Node* const cache458 = ParamNode(CacheScriptNode, 0x458);
			node->_86B4B0(0xF6);
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			const uint32_t elem = ListElemWord((uint32_t)(uintptr_t)cache458, list65,
			                                   (int)pw(0x3C));
			if (elem != 0)
			{
				int prop191 = 0;
				node->GetScriptEntityPropertyValue(0x191, (uint8_t*)&prop191);
				node->_86B4B0(0x26);
				pw(0xD4) = (uint32_t)prop191;
			}
		}

		{
			Entity* scene = node->GetScene();
			int findArgs[2] = {0, (int)(uintptr_t)"SpeedDisplay"};
			if (scene)
				((Node*)scene)->FindNode_Impl(findArgs);
			node->_86B4B0(0x79);
			pw(0x288) = (uint32_t)findArgs[0];
		}
		if (thread->HasCallStackRef())
			return;

		VehicleOf(node)->SetElasticity_4CF080(0.0f);
		if (findStore("Light_Tail_Left", 0x5A, 0x1EC))
			return;
		if (findStore("Light_Tail_Right", 0x5B, 0x1F0))
			return;
		if (findStore("Light_Head_Left", 0x5C, 0x1F4))
			return;
		if (findStore("Light_Head_Right", 0x5D, 0x1F8))
			return;
		if (NodeFloatVal(node, 0x284) != 0.0f ||
		    *(const unsigned char*)((const char*)node + 0x284) != 0)
		{
			if (findStore("Light_Tale", 0x5A, 0x1EC))
				return;
		}

		{
			int slots[4] = {(int)pw(0x1EC), (int)pw(0x1F0), (int)pw(0x1F4), (int)pw(0x1F8)};
			for (int i = 0; i < 4; ++i)
			{
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slots[i]);
				if (thread->HasCallStackRef())
					return;
			}
			ScriptThread::CurrentScriptNode = node;
		}

		if (findStore("Exhaust_Emitter_01", 0xB9, 0x410))
			return;
		if (findStore("Exhaust_Emitter_02", 0xBA, 0x414))
			return;
		if (findStore("Light_Siren_01", 0x3C, 0x148))
			return;
		if (findStore("Light_Siren_02", 0x3D, 0x14C))
			return;
		if (findStore("BlueStar", 0x3F, 0x154))
			return;
		if (findStore("BlueStar1", 0x40, 0x158))
			return;
		if (findStore("RedStar", 0x41, 0x15C))
			return;
		if (findStore("RedStar1", 0x42, 0x160))
			return;

		if ((int)pw(0x270) != 0)
		{
			int propF5 = 0;
			if (Node* const n270 = (Node*)(uintptr_t)pw(0x270))
				n270->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propF5);
			node->_86B4B0(0x74);
			pw(0x274) = (uint32_t)propF5;
			if ((int)pw(0x100) == 0)
			{
				if (findStore("CameraExitVehicleSedanPos", 0x75, 0x278))
					return;
				if (pw(0x278) == 0)
				{
					if (findStore("CameraPos", 0x75, 0x278))
						return;
				}
			}
		}

		if (isBike)
		{
			node->_86B4B0(0x0C);
			pf(0x6C) *= 0.15f;
			if (parent)
			{
				float buf[4] = {0.0f, 0.0f, 0.0f, 0.0f};
				if (Node* const n39c = (Node*)(uintptr_t)NodeWordVal(node, 0x39C))
					n39c->GetPos(*(Vector4f*)buf);
				parent->_86A250(0x47, buf);
				if (!thread->HasCallStackRef())
				{
					VehicleOf(node)->SetRealmainbodyDefaultY_Modelled(buf[0]);
				}
			}
			return;
		}

		{
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			const int count = (int)ParamWord(CommonScriptNode, 0x1B0);
			static const char* const hintNames[] = {
				"Wheel_Left_01", "Wheel_Right_01", "Wheel_Left_02", "Wheel_Right_02",
				"Wheel_Left_03", "Wheel_Right_03", "Wheel_Left_Front", "Wheel_Right_Front",
				"Wheel_Left_Back", "Wheel_Right_Back", "Wheel_F", "Wheel_R",
				"SteeringWheel", "FrontSuspension", "MainBody", "Groundprobe",
			};
			for (int i = 0; i <= count; ++i)
			{
				node->_86B4B0(0x4E);
				int findArgs[2] = {0, (int)(uintptr_t)hintNames[i % 16]};
				node->FindNode_Impl(findArgs);
				uint32_t listWord = pw(0x190);
				int* pp[1] = {(int*)&listWord};
				(void)pp;
				int buf9[2] = {findArgs[0], (int)pw(0x190)};
				list65->PerformOperation(9, buf9);
				if (thread->HasCallStackRef())
					return;
			}
			const char* tailNames[4] = {"Window_Door_Right_02", "Window_Door_Left_02",
			                            "Window_Door_Back_01", "Window_Back"};
			for (int i = 0; i < 4; ++i)
			{
				node->_86B4B0(0x4E);
				int findArgs[2] = {0, (int)(uintptr_t)tailNames[i]};
				node->FindNode_Impl(findArgs);
				//  op11 takes pointers at all three slots (index, value,
				//  handle word); op9 above passes the handle value at p[1].
				int idx = 0x1E + i;
				int val = findArgs[0];
				int buf11[3] = {&idx, &val, (int)&pw(0x190)};
				list65->PerformOperation(11, buf11);
				if (thread->HasCallStackRef())
					return;
			}
			if (findStore("SpecialPivot_01", 0x4E, 0x90))
				return;
			if (findStore("SpecialPivot_02", 0x4E, 0x94))
				return;
			if (findStore("Window_Side_Left_01", 0x4E, 0x98))
				return;
			if (findStore("Window_Side_Right_01", 0x4E, 0x9C))
				return;
		}
	}

	//  Purpose: modelled call to the native vehicle-init leaf
	//  @0x4F93E0 (thread, 0) invoked by Helper_4FDD70 and
	//  State_4F9AB0: writes the zero front/rear point velocities
	//  (SetFrontPointVelocity/SetRearPointVelocity with the zero
	//  vector) as observed at its call sites.
	static void Helper_4F93E0_Modelled(ScriptThread*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		Vector4f zero(0.0f, 0.0f, 0.0f, 0.0f);
		VehicleOf(node)->SetRearPointVelocity_4CF430(zero);
		VehicleOf(node)->SetFrontPointVelocity_4CF3C0(zero);
	}

	//  Purpose: shim for OverdoseVehicle::SetRealmainbodyDefaultY
	//  (@4CF1E0) used on the bike branch of Helper_4FDD70.
	void SetRealmainbodyDefaultY_Modelled(float v)
		asm("_ZN15OverdoseVehicle23SetRealmainbodyDefaultYEf");

	//  Purpose: drive-state test @0x4E8D50 (thread, buf{out,delta}):
	//  writes 1 when node+0x330+delta exceeds both float-list
	//  thresholds (elements 2 and 3) and the matching type-334
	//  list elements are set, else 0.
	static void Helper_4E8D50(ScriptThread*, float* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !buf)
			return;
		DataType* const type18 = (DataType*)GlobalScriptsArray[18];
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		const int scale18 = ListElemScale(type18);
		const uint32_t base338 = NodeWordVal(node, 0x338);
		const float* floats338 = (base338 >= 0x1000000)
			? (const float*)(uintptr_t)*(const uint32_t*)(uintptr_t)(base338 + 4) : nullptr;
		const uint32_t list360 = NodeWordVal(node, 0x360);
		const float value = NodeFloatVal(node, 0x330) + buf[1];
		bool out1 = false;
		if (floats338 && value > floats338[scale18 * 2] &&
		    ListElemWord(list360, type334, 2) != 0 &&
		    value > floats338[scale18 * 3] &&
		    ListElemWord(list360, type334, 3) != 0)
			out1 = true;
		*(uint32_t*)&buf[0] = out1 ? 1u : 0u;
	}

	//  Purpose: sin leaf at an offset angle (@0x465C90 helper used
	//  by @0x4D5A40/@0x4D6390): sinf(pi/2 - x) modelled as cosf.
	static float Helper_465C90(float x)
	{
		return cosf(x);
	}

	//  Purpose: roll-rate solver @0x4D5A40 (thread, dt): journals
	//  0xA9, sets params+0x3AC = 1.7, applies the roll correction
	//  to the rear point velocity buffers and rewrites the
	//  params+0x264 velocity snapshot from the node+0x288 vec3.
	static void Helper_4D5A40(ScriptThread*, float* dtArg)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		const float dt = dtArg ? *dtArg : 0.0f;
		(void)dt;

		node->_86B4B0(0xA9);
		pf(0x3AC) = 1.7f;
		float qz = NodeFloatVal(node, 0x2A0);
		float corr;
		if (pf(0xE4) == 1.0f)
			corr = pf(0x378) * 0.15f * qz * pf(0x380) * pf(0x380) * pf(0x110);
		else
			corr = pf(0x378) * 0.15f * qz * pf(0xE4) * pf(0xE4);
		corr = -corr;
		Vector4f rear(corr, NodeFloatVal(node, 0x29C), qz, 0.0f);
		VehicleOf(node)->SetRearPointVelocity_4CF430(rear);

		const float common48 = ParamNode(CommonScriptNode, 0x48)
			? *(const float*)&CommonScriptNode->m_Parameters[0x48 / sizeof(uint32_t)] : 0.0f;
		const float base = common48 * NodeFloatVal(node, 0x298);
		float raw = ((pf(0x374) - dt) - (Helper_465AA0(1.5707964f - pf(0x37C)) * base) /
		                               Helper_465AA0(pf(0x37C))) *
		            Helper_465AA0(3.1415927f - pf(0x37C)) / pf(0x374);
		float clamped = raw;
		if (clamped < -0.99f)
			clamped = -0.99f;
		else if (clamped > 0.99f)
			clamped = 0.99f;
		const float ang = Helper_465C90(clamped);
		float scale = ((pf(0x374) * Helper_465AA0(pf(0x37C) - ang)) / Helper_465AA0(3.1415927f - pf(0x37C)) -
		               base / Helper_465AA0(pf(0x37C))) / common48;
		Vector4f front(NodeFloatVal(node, 0x288) * scale, NodeFloatVal(node, 0x28C) * scale,
		               NodeFloatVal(node, 0x290) * scale, 0.0f);
		VehicleOf(node)->SetFrontPointVelocity_4CF3C0(front);
		NodeF(node, 0x264) = NodeFloatVal(node, 0x288);
		NodeW(node, 0x268) = NodeWordVal(node, 0x268);
		NodeW(node, 0x26C) = NodeWordVal(node, 0x26C);
		NodeW(node, 0x270) = 0;

		const float f17 = (pf(0xE4) == 1.0f) ? pf(0x174) : pf(0x17C);
		Vector4f front2(f17 * NodeFloatVal(node, 0x298) + NodeFloatVal(node, 0x288),
		                NodeFloatVal(node, 0x28C), NodeFloatVal(node, 0x290), 0.0f);
		VehicleOf(node)->SetFrontPointVelocity_4CF3C0(front2);
		NodeF(node, 0x264) = NodeFloatVal(node, 0x288) - NodeFloatVal(node, 0x298);
		NodeW(node, 0x268) = NodeWordVal(node, 0x268);
		NodeW(node, 0x26C) = NodeWordVal(node, 0x26C);
		NodeW(node, 0x270) = 0;
	}

	//  Purpose: roll-rate solver (grounded branch) @0x4D6390
	//  (thread, dt): computes the roll correction from the slip
	//  angle and applies it to the front point velocity, then
	//  rewrites the params+0x264 snapshot.
	static void Helper_4D6390(ScriptThread* thread, float* dtArg)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		const float dt = dtArg ? *dtArg : 0.0f;
		float corr = 0.0f;
		const float common48 = ParamNode(CommonScriptNode, 0x48)
			? *(const float*)&CommonScriptNode->m_Parameters[0x48 / sizeof(uint32_t)] : 0.0f;
		if (dt > 0.0f && dt < pf(0x374) * 2.0f)
		{
			float raw = ((pf(0x374) - dt) * Helper_465AA0(3.1415927f - pf(0x37C))) / pf(0x374);
			float clamped = raw;
			if (clamped < -0.99f)
				clamped = -0.99f;
			else if (clamped > 0.99f)
				clamped = 0.99f;
			const float ang = Helper_465C90(clamped);
			corr = (Helper_465AA0(pf(0x37C) - ang) * pf(0x374)) /
			       (Helper_465AA0(3.1415927f - pf(0x37C)) * common48);
		}
		if (dt < 0.0f && -pf(0x374) * 2.0f < dt)
		{
			node->_86B4B0(0xA9);
			pf(0x3AC) = 2.0f;
			float raw = (((-dt) + pf(0x374)) * Helper_465AA0(pf(0x37C))) / pf(0x374);
			float clamped = raw;
			if (clamped < -0.99f)
				clamped = -0.99f;
			else if (clamped > 0.99f)
				clamped = 0.99f;
			float ang = Helper_465C90(clamped);
			if (ang <= 0.0f)
			{
				if (ang < 0.0f)
					ang = -3.1415927f - ang;
			}
			else
			{
				ang = 3.1415927f - ang;
			}
			corr = (Helper_465AA0((3.1415927f - pf(0x37C)) - ang) * pf(0x374)) /
			       (Helper_465AA0(pf(0x37C)) * common48);
		}
		Vector4f front(NodeFloatVal(node, 0x288) * corr, NodeFloatVal(node, 0x28C) * corr,
		               NodeFloatVal(node, 0x290) * corr, 0.0f);
		VehicleOf(node)->SetFrontPointVelocity_4CF3C0(front);
		NodeF(node, 0x264) = NodeFloatVal(node, 0x288) - NodeFloatVal(node, 0x298);
		NodeW(node, 0x268) = NodeWordVal(node, 0x268);
		NodeW(node, 0x26C) = NodeWordVal(node, 0x26C);
		NodeW(node, 0x270) = 0;
	}

	//  Purpose: ground-probe scan @0x4E8F60 (thread, out): writes
	//  1 when the vehicle is grounded with no wheels raised:
	//  checks the velocity sources (linear velocity, node
	//  +0x288/+0x298 vec3s, slip +0x2CC), scans the params+0x2D8
	//  hint list for a raised (flag bit 1) wheel, and when clean
	//  runs the quad-tree query (@486950 via tBuiltin) that must
	//  return no bodies.
	static void Helper_4E8F60(ScriptThread* thread, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		uint32_t listWord = 0;
		type334->ReturnNew(&listWord);
		uint32_t result = (*(const unsigned char*)((const char*)node + 0x284) == 0) ? 1u : 0u;
		uint32_t* const params = node->m_Parameters;
		if ((int)params[0x474 / sizeof(uint32_t)] != 0 &&
		    *(const float*)&params[0x488 / sizeof(uint32_t)] != 0.0f)
			result = 0;

		Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
		bool anyVel = !(linVel.x == 0.0f && linVel.y == 0.0f && linVel.z == 0.0f);
		if (!anyVel)
		{
			anyVel = NodeFloatVal(node, 0x288) != 0.0f || NodeFloatVal(node, 0x28C) != 0.0f ||
			         NodeFloatVal(node, 0x290) != 0.0f;
			if (!anyVel)
			{
				anyVel = NodeFloatVal(node, 0x298) != 0.0f || NodeFloatVal(node, 0x29C) != 0.0f ||
				         NodeFloatVal(node, 0x2A0) != 0.0f ||
				         NodeFloatVal(node, 0x2CC) != 0.0f;
			}
		}
		if (anyVel)
			result = 0;

		const uint32_t hintList = ParamWord(node, 0x2D8);
		const int hintCount = ListCountOf(hintList, list65);
		bool found = false;
		bool raised = false;
		for (int i = 0; i < hintCount; ++i)
		{
			const uint32_t elem = ListElemWord(hintList, list65, i);
			if (elem != 0)
			{
				found = true;
				const uint32_t flags = *(const uint32_t*)(uintptr_t)(elem + 0x28);
				if (((flags & 0xFFF) >> 1 & 1) != 0)
				{
					raised = true;
					result = 0;
				}
			}
		}
		if (!found)
			result = 0;
		else if (result != 0 && !raised)
		{
			Vector4f wp;
			node->GetWorldPos(wp);
			uint32_t query[8] = {listWord, *(const uint32_t*)&wp.x, *(const uint32_t*)&wp.y,
			                     *(const uint32_t*)&wp.z, 0u, 0, 0x100000, 1};
			(void)query;
			type334->Delete((char*)&listWord);
			if (thread->HasCallStackRef())
			{
				*out = result;
				return;
			}
			//  Native runs tBuiltin QuadTreeQuery (@486950) over
			//  {result, worldPos, 5.0f, 0, 0x100000, 1}; modelled
			//  as an always-empty result (query list stays empty).
			const uint32_t emptyList = *(const uint32_t*)(uintptr_t)(listWord + 8);
			(void)emptyList;
			if (ListCountOf(listWord, list65) != 0)
				result = 0;
		}
		type334->Delete((char*)&listWord);
		*out = result;
	}

	//  Purpose: ground-slope clamp @0x4F28C0 (thread, 0; called
	//  from State_4F9C80): when the drive tests pass, moves to
	//  mode 3 (params+0x470), copies the params+0x80/+0x84
	//  suspension values, clamps the heading by the float-list
	//  band edges (Helper_629990 under Common), and writes the
	//  corrected position via SetPositionT.
	static void Helper_4F28C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		if ((int)params[0x470 / sizeof(uint32_t)] == 3)
			return;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		float buf[2] = {0.0f, pf(0x46C)};
		Helper_4E8CE0(thread, buf);
		if (buf[0] == 0.0f)
		{
			buf[1] = pf(0x46C);
			Helper_4E8C60(thread, buf);
			if (buf[0] == 0.0f)
				return;
		}
		node->_86B4B0(199);
		params[0x470 / sizeof(uint32_t)] = 3;
		node->_86B4B0(0xAC);
		params[0x3C0 / sizeof(uint32_t)] = params[0x80 / sizeof(uint32_t)];
		node->_86B4B0(0xAB);
		params[0x3BC / sizeof(uint32_t)] = params[0x84 / sizeof(uint32_t)];

		buf[1] = pf(0x468);
		ScriptThread::CurrentScriptNode = node;
		Helper_4E8CE0(thread, buf);
		if (buf[0] == 0.0f)
		{
			buf[1] = pf(0x468);
			ScriptThread::CurrentScriptNode = node;
			Helper_4E8C60(thread, buf);
			if (buf[0] == 0.0f)
				return;
		}

		float dirBuf[4] = {0.0f, 1.0f, 0.0f, 0.0f};
		node->ConvertDirectionFromWorldSpace((int*)dirBuf);
		DataType* const type18 = (DataType*)GlobalScriptsArray[18];
		const int scale18 = ListElemScale(type18);
		const uint32_t base338 = NodeWordVal(node, 0x338);
		const float* floats338 = (base338 >= 0x1000000)
			? (const float*)(uintptr_t)*(const uint32_t*)(uintptr_t)(base338 + 4) : nullptr;
		float cbuf[3] = {0.0f, floats338 ? floats338[scale18 * 2] : 0.0f,
		                 floats338 ? floats338[0] : 0.0f};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_629990(thread, cbuf);
		const float lo = cbuf[0];
		float cbuf2[3] = {0.0f, floats338 ? floats338[scale18 * 3] : 0.0f,
		                  floats338 ? floats338[scale18] : 0.0f};
		Helper_629990(thread, cbuf2);
		const float hi = cbuf2[0];
		float angBuf[3] = {dirBuf[0], dirBuf[1], dirBuf[2]};
		Helper_629990(thread, angBuf);
		ScriptThread::CurrentScriptNode = node;

		const float heading = NodeFloatVal(node, 0x330);
		const float delta = heading - angBuf[0];
		if (!thread->HasCallStackRef())
		{
			Vector4f pos(NodeFloatVal(node, 0xEC) + dirBuf[0] * delta,
			             NodeFloatVal(node, 0xF0) + dirBuf[1] * delta,
			             NodeFloatVal(node, 0xF4) + dirBuf[2] * delta, 0.0f);
			VehicleOf(node)->SetPositionT_4CF040(pos);
		}
		(void)lo;
		(void)hi;
	}

	//  Purpose: tilt roll helper @0x4D1300 (thread, dt): composes
	//  the node orientation with the sin/cos of dt*-5.2438*-0.5
	//  (normalized) and sets it twice via SetOrient.
	static void Helper_4D1300(ScriptThread*, float* dtArg)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		const float dt = dtArg ? *dtArg : 0.0f;
		const float half = -dt * 5.2438f * -0.5f;
		float cs = Helper_4659A0(half);
		float sn = Helper_465AA0(half);
		const float inv = 1.0f / sqrtf(sn * sn + cs * cs);
		const float s = sn * inv;
		const float c = cs * inv;
		float spin[4] = {s, 0.0f, 0.0f, c};
		Orientation q;
		node->GetOrient(q);
		float qf[4] = {q.x, q.y, q.z, q.w};
		float out[4];
		QuatMul(spin, qf, out);
		node->SetOrient(*(Orientation*)out);
		node->GetOrient(q);
		float qf2[4] = {q.x, q.y, q.z, q.w};
		QuatMul(spin, qf2, out);
		node->SetOrient(*(Orientation*)out);
	}

	//  Purpose: normal-Y ground test @0x4F45F0 (thread, out):
	//  writes 0 when any set type-334 list element (indices 2,
	//  0, 3) has |normal.y| > 0.25 from the GetNormalList
	//  (@500EC0) buffers, else the accumulated flag (1, cleared
	//  to 0 by element 1's test) to *out.
	static void Helper_4F45F0(ScriptThread*, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !out)
			return;
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		DataType* const type369 = (DataType*)GlobalScriptsArray[369];
		const uint32_t list360 = NodeWordVal(node, 0x360);
		uint32_t result = 1;
		auto normalsBase = [&]() -> const float* {
			void* list = VehicleOf(node)->GetNormalList_500EC0();
			uint32_t handle = (uint32_t)(uintptr_t)list;
			if (handle < 0x1000000)
				return nullptr;
			const uint32_t mid = *(const uint32_t*)(uintptr_t)(handle + 4);
			if (mid < 0x1000000)
				return nullptr;
			return (const float*)(uintptr_t)*(const uint32_t*)(uintptr_t)(mid + 4);
		};
		const int scale369 = ListElemScale(type369);
		const int probeIdx[3] = {2, 0, 3};
		for (int k = 0; k < 3; ++k)
		{
			const int idx = probeIdx[k];
			if (ListElemWord(list360, type334, idx) != 0)
			{
				const float* base = normalsBase();
				if (base && fabsf(base[idx * scale369 + 1]) > 0.25f)
				{
					*out = 0;
					return;
				}
			}
		}
		if (ListElemWord(list360, type334, 1) != 0)
		{
			const float* base = normalsBase();
			if (base && fabsf(base[scale369 + 1]) > 0.25f)
				result = 0;
		}
		*out = result;
	}

	//  Purpose: suspension point updater @0x4DFAD0 (thread, dt):
	//  when driving (params+0x4C or mode 3) converts the pivot
	//  directions to world space, writes the front/rear points
	//  (SetFrontPointT/SetRearPointT) at dt-scaled offsets,
	//  fires scripts 0x4C/0x4D, sets the roll angle, and when
	//  grounded integrates the angular velocity into the node
	//  orientation (params+0x2E8 quat) and advances the position
	//  snapshot at node+0xEC by the linear velocity.
	static void Helper_4DFAD0(ScriptThread* thread, float* dtArg)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		const float dt = dtArg ? *dtArg : 0.0f;
		const bool mode3 = (int)params[0x470 / sizeof(uint32_t)] == 3;

		if ((int)params[0x4C / sizeof(uint32_t)] != 0 || mode3)
		{
			float pivotA[4] = {NodeFloatVal(node, 0x2A8), NodeFloatVal(node, 0x2AC),
			                   NodeFloatVal(node, 0x2B0), NodeFloatVal(node, 0x2B4)};
			float convA[4] = {pivotA[0], pivotA[1], pivotA[2], pivotA[3]};
			node->ConvertDirectionToWorldSpace((int*)convA);
			Vector4f front(pivotA[0] + convA[0] * dt, pivotA[1] + convA[1] * dt,
			               pivotA[2] + convA[2] * dt, 0.0f);
			VehicleOf(node)->SetFrontPointT_4CF4A0(front);
			if (thread->HasCallStackRef())
				return;

			float pivotB[4] = {NodeFloatVal(node, 0x2B8), NodeFloatVal(node, 0x2BC),
			                   NodeFloatVal(node, 0x2C0), NodeFloatVal(node, 0x2C4)};
			float convB[4] = {pivotB[0], pivotB[1], pivotB[2], pivotB[3]};
			node->ConvertDirectionToWorldSpace((int*)convB);
			Vector4f rear(pivotB[0] + convB[0] * dt, pivotB[1] + convB[1] * dt,
			              pivotB[2] + convB[2] * dt, 0.0f);
			VehicleOf(node)->SetRearPointT_4CF510(rear);
			if (thread->HasCallStackRef())
				return;

			node->TriggerScript(0x4C, 0xC4, (const uint8_t*)convB);
			if (thread->HasCallStackRef())
				return;

			const float wheelBase = NodeFloatVal(node, 0x374);
			Vector4f front2(pivotB[0] + convB[0] * wheelBase, pivotB[1] + convB[1] * wheelBase,
			                pivotB[2] + convB[2] * wheelBase, 0.0f);
			VehicleOf(node)->SetFrontPointT_4CF4A0(front2);

			float extra[3] = {0.0f, 0.0f, 0.0f};
			if (NodeFloatVal(node, 0x2CC) != 0.0f)
			{
				node->TriggerScript(0x4D, 0xC5, (const uint8_t*)convB);
				if (thread->HasCallStackRef())
					return;
				const float rollRate = NodeFloatVal(node, 0x37C);
				const float rollPos = NodeFloatVal(node, 0x378);
				extra[0] = convB[0] * rollPos - (convB[1] * convA[2] - convB[2] * convA[1]) * 0.5f * rollRate;
				extra[1] = convB[1] * rollPos - (convB[2] * convA[0] - convB[0] * convA[2]) * 0.5f * rollRate;
				extra[2] = convB[2] * rollPos - (convB[0] * convA[1] - convB[1] * convA[0]) * 0.5f * rollRate;
			}
			VehicleOf(node)->SetRollAngleT_Modelled(dt * NodeFloatVal(node, 0x2CC) + NodeFloatVal(node, 0x2C8));

			if (NodeFloatVal(node, 0x2CC) != 0.0f)
			{
				DataType* const type18 = (DataType*)GlobalScriptsArray[18];
				const int scale18 = ListElemScale(type18);
				const uint32_t base338 = NodeWordVal(node, 0x338);
				const float* floats338 = (base338 >= 0x1000000)
					? (const float*)(uintptr_t)*(const uint32_t*)(uintptr_t)(base338 + 4) : nullptr;
				const float probe = pf(0x468) + NodeFloatVal(node, 0x330);
				const bool cond = floats338 &&
					((floats338[0] <= probe && NodeFloatVal(node, 0x2CC) > 0.0f) ||
					 (floats338[scale18] <= probe && NodeFloatVal(node, 0x2CC) <= 0.0f &&
					  NodeFloatVal(node, 0x2CC) != 0.0f));
				if (cond)
				{
					node->TriggerScript(0x4D, 0xC5, (const uint8_t*)convB);
					if (thread->HasCallStackRef())
						return;
					const float slip = NodeFloatVal(node, 0x2CC);
					const float invSlip = 1.0f / fabsf(slip);
					float delta[3] = {-(extra[0] - convB[0] * NodeFloatVal(node, 0x378)) * slip * invSlip,
					                  -(extra[1] - convB[1] * NodeFloatVal(node, 0x378)) * slip * invSlip,
					                  -(extra[2] - convB[2] * NodeFloatVal(node, 0x378)) * slip * invSlip};
					Vector4f fp, rp;
					VehicleOf(node)->GetFrontPointT_4CF470(fp);
					VehicleOf(node)->GetRearPointT_4CF4E0(rp);
					Vector4f front3(fp.x + delta[0] + convB[0] * fabsf(slip),
					                fp.y + delta[1] + convB[1] * fabsf(slip),
					                fp.z + delta[2] + convB[2] * fabsf(slip), 0.0f);
					VehicleOf(node)->SetFrontPointT_4CF4A0(front3);
					Vector4f rear3(rp.x + delta[0] + convB[0] * fabsf(slip),
					               rp.y + delta[1] + convB[1] * fabsf(slip),
					               rp.z + delta[2] + convB[2] * fabsf(slip), 0.0f);
					VehicleOf(node)->SetRearPointT_4CF510(rear3);
				}
			}
		}

		if ((int)params[0x4C / sizeof(uint32_t)] == 0)
		{
			if (mode3)
			{
				Vector4f pos(NodeFloatVal(node, 0xEC), NodeFloatVal(node, 0xF0),
				             NodeFloatVal(node, 0xF4), NodeFloatVal(node, 0xF8));
				ScriptThread::CurrentScriptNode = node;
				Helper_4D69A0(thread, nullptr);
				if (thread->HasCallStackRef())
					return;
				VehicleOf(node)->SetPositionT_4CF040(pos);
				VehicleOf(node)->SetPositionT_4CF040(pos);
			}
			Vector4f angVel;
			VehicleOf(node)->GetAngularVelocity_932530(angVel);
			const float len2 = angVel.x * angVel.x + angVel.y * angVel.y + angVel.z * angVel.z;
			if (len2 > 0.00001f)
			{
				float axis[3] = {angVel.x, angVel.y, angVel.z};
				const float axisLen = sqrtf(len2);
				if (axisLen != 0.0f)
				{
					axis[0] /= axisLen;
					axis[1] /= axisLen;
					axis[2] /= axisLen;
				}
				node->_86B4B0(0x87);
				const float half = axisLen * dt * -0.5f;
				float cs = Helper_4659A0(half);
				float sn = Helper_465AA0(half);
				if (fabsf(cs) < 1.1920929e-07f)
					cs = 0.0f;
				if (fabsf(sn) < 1.1920929e-07f)
					sn = 0.0f;
				pf(0x2F4) = cs;
				pf(0x2E8) = axis[0] * sn;
				pf(0x2EC) = axis[1] * sn;
				pf(0x2F0) = axis[2] * sn;

				float q[4] = {NodeFloatVal(node, 0xFC), NodeFloatVal(node, 0x100),
				              NodeFloatVal(node, 0x104), NodeFloatVal(node, 0x108)};
				float axisQ[4] = {pf(0x2E8), pf(0x2EC), pf(0x2F0), pf(0x2F4)};
				float conj[4] = {-q[0], -q[1], -q[2], q[3]};
				float r1[4];
				QuatMul(conj, axisQ, r1);
				float result[4];
				QuatMul(r1, q, result);
				VehicleOf(node)->SetOrientationT_4CEFD0(*(Orientation*)result);
				const float qinv = 1.0f / sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
				float qn[4] = {q[0] * qinv, q[1] * qinv, q[2] * qinv, q[3] * qinv};
				VehicleOf(node)->SetOrientationT_4CEFD0(*(Orientation*)qn);
			}
			Vector4f pos(NodeFloatVal(node, 0xEC), NodeFloatVal(node, 0xF0),
			             NodeFloatVal(node, 0xF4), NodeFloatVal(node, 0xF8));
			Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
			Vector4f newPos(pos.x + linVel.x * dt, pos.y + linVel.y * dt,
			                pos.z + linVel.z * dt, 0.0f);
			float* posPtr = (float*)((char*)node + 0xEC);
			node->StoreProperty(0x10, posPtr, tVECTOR);
			posPtr[0] = newPos.x;
			posPtr[1] = newPos.y;
			posPtr[2] = newPos.z;
			posPtr[3] = newPos.a;
		}
	}

	//  Purpose: shim for OverdoseVehicle::SetRollAngleT (@4CF1A0)
	//  used by Helper_4DFAD0.
	void SetRollAngleT_Modelled(float v)
		asm("_ZN15OverdoseVehicle13SetRollAngleTEf");

	//  Purpose: bike steering integrator @0x4EE4E0 (thread, dt;
	//  called from Helper_4F5AB0 on the bike branch): derives the
	//  steering blend from the velocity magnitude, composes the
	//  lean quats at params+0x220/+0x234/+0x2F8, stores the
	//  normalized result into node+0xFC, then integrates the
	//  roll/yaw accumulators (params+0x308/+0x30C) and applies
	//  the resulting SetOrient chain.
	static void Helper_4EE4E0(ScriptThread* thread, float* dtArg)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		const float dt = dtArg ? *dtArg : 0.0f;

		Vector4f vel;
		if ((int)params[0x4C / sizeof(uint32_t)] == 0)
			vel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
		else
		{
			vel.x = NodeFloatVal(node, 0x298);
			vel.y = NodeFloatVal(node, 0x29C);
			vel.z = NodeFloatVal(node, 0x2A0);
			vel.a = NodeFloatVal(node, 0x2A4);
		}
		float blend = (sqrtf(vel.x * vel.x + vel.y * vel.y + vel.z * vel.z) * 1.5f) / pf(0x460);
		float clamped = blend;
		if (clamped < 0.0f)
			clamped = 0.0f;
		else if (clamped > 1.0f)
			clamped = 1.0f;
		float lean = clamped * 10.0f;
		if (lean > 1.0f)
			lean = 1.0f;
		float blendQ[4] = {vel.x, vel.y, vel.z, vel.a};
		node->_86B4B0(0x89);
		pf(0x254) = (1.0f - lean) * pf(0x188);

		float buf[2] = {0.0f, pf(0x46C)};
		Helper_4E8CE0(thread, buf);
		if (buf[0] == 0.0f)
		{
			buf[1] = pf(0x46C);
			Helper_4E8C60(thread, buf);
			if (buf[0] != 0.0f)
			{
				float q[4] = {NodeFloatVal(node, 0xFC), NodeFloatVal(node, 0x100),
				              NodeFloatVal(node, 0x104), NodeFloatVal(node, 0x108)};
				const float inv = 1.0f / sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
				float conj[4] = {-q[0] * inv, -q[1] * inv, -q[2] * inv, q[3] * inv};
				float upQ[4];
				QuatMul(conj, q, upQ);
				float axis[3] = {upQ[0], upQ[1], upQ[2]};
				float ang = 0.0f;
				{
					const float dot = axis[0] * 0.0f + axis[1] * 0.0f + axis[2] * 1.0f;
					float cl = dot;
					if (cl < -1.0f)
						cl = -1.0f;
					else if (cl > 1.0f)
						cl = 1.0f;
					ang = Helper_465C80(cl);
					if (axis[1] * 0.0f - axis[2] * 0.0f < 0.0f)
						ang = 6.2831855f - ang;
				}
				float spin[4];
				float halfA = ang * -0.5f;
				float cs = Helper_4659A0(halfA);
				float sn = Helper_465AA0(halfA);
				if (fabsf(cs) < 1.1920929e-07f)
					cs = 0.0f;
				if (fabsf(sn) < 1.1920929e-07f)
					sn = 0.0f;
				spin[0] = 0.0f;
				spin[1] = 0.0f;
				spin[2] = sn;
				spin[3] = cs;
				float composed[4];
				QuatMul(spin, upQ, composed);
				NodeF(node, 0xFC) = composed[0];
				NodeF(node, 0x100) = composed[1];
				NodeF(node, 0x104) = composed[2];
				NodeF(node, 0x108) = composed[3];
				node->StoreProperty(0x0F, (float*)((char*)node + 0xFC), tQUATERNION);
			}
		}

		float target = 0.0f;
		buf[1] = pf(0x46C);
		ScriptThread::CurrentScriptNode = node;
		Helper_4E8C60(thread, buf);
		if (buf[0] != 0.0f && NodeFloatVal(node, 0x2A0) > 0.0f)
		{
			float t = 0.0f - pf(0x250) * clamped;
			if (t < -1.0f)
				t = -1.0f;
			target = t;
		}
		const float cur = pf(0x24C) - target;
		if (cur != 0.0f)
		{
			const float rate = fabsf(dt * pf(0x248));
			const float mag = fabsf(cur);
			node->_86B4B0(0x8A);
			if (rate <= mag)
				pf(0x24C) -= (dt * pf(0x248) * cur) / mag;
			else
				pf(0x24C) = target;
		}
		{
			const float halfA = pf(0x24C) * -0.5f;
			float cs = Helper_4659A0(halfA);
			float sn = Helper_465AA0(halfA);
			if (fabsf(cs) < 1.1920929e-07f)
				cs = 0.0f;
			if (fabsf(sn) < 1.1920929e-07f)
				sn = 0.0f;
			float q[4] = {0.0f, 0.0f, sn, cs};
			float leanQ[4] = {pf(0x220), pf(0x224), pf(0x228), pf(0x22C)};
			float out[4];
			QuatMul(q, leanQ, out);
			node->SetOrient(*(Orientation*)out);
		}

		buf[1] = pf(0x46C);
		Helper_4E8C60(thread, buf);
		if (buf[0] == 0.0f || pf(0x25C) * clamped >= pf(0x258))
		{
			node->_86B4B0(0x89);
			pf(0x258) -= pf(0x260) * 2.0f * Scene::RealTimePassed;
		}
		else
		{
			node->_86B4B0(0x89);
			pf(0x258) = pf(0x260) * Scene::RealTimePassed + pf(0x258);
		}
		{
			float lim = pf(0x258);
			const float maxv = pf(0x25C) * clamped;
			if (lim < 0.0f)
				lim = 0.0f;
			else if (lim > maxv)
				lim = maxv;
			node->_86B4B0(0x89);
			pf(0x258) = lim;
			const float halfA = lim * -0.5f;
			float cs = Helper_4659A0(halfA);
			float sn = Helper_465AA0(halfA);
			if (fabsf(cs) < 1.1920929e-07f)
				cs = 0.0f;
			if (fabsf(sn) < 1.1920929e-07f)
				sn = 0.0f;
			float q[4] = {-sn, 0.0f, 0.0f, cs};
			node->SetOrient(*(Orientation*)q);
		}

		node->_86B4B0(0x89);
		float roll = pf(0x404) * dt + pf(0x308);
		pf(0x308) = roll;
		ScriptThread::CurrentScriptNode = node;
		roll = roll - (float)std::lround((double)(roll * 0.15915494f)) * 6.2831855f;
		node->_86B4B0(0x89);
		pf(0x308) = roll;
		if (!thread->HasCallStackRef())
		{
			float cs = Helper_4659A0(roll * -0.5f);
			float sn = Helper_465AA0(roll * -0.5f);
			if (fabsf(cs) < 1.1920929e-07f)
				cs = 0.0f;
			if (fabsf(sn) < 1.1920929e-07f)
				sn = 0.0f;
			float rollQ[4] = {sn, 0.0f, 0.0f, cs};
			float baseQ[4] = {pf(0x234), pf(0x238), pf(0x23C), pf(0x240)};
			float out[4];
			QuatMul(rollQ, baseQ, out);
			node->SetOrient(*(Orientation*)out);
			Orientation curO;
			node->GetOrient(curO);
			float curQ[4] = {curO.x, curO.y, curO.z, curO.w};
			node->SetOrient(*(Orientation*)curQ);
			float stored[4] = {pf(0x2F8), pf(0x2FC), pf(0x300), pf(0x304)};
			QuatMul(rollQ, stored, out);
			node->SetOrient(*(Orientation*)out);

			node->_86B4B0(0x8A);
			float yaw = pf(0x400) * dt + pf(0x30C);
			pf(0x30C) = yaw;
			ScriptThread::CurrentScriptNode = node;
			yaw = yaw - (float)std::lround((double)(yaw * 0.15915494f)) * 6.2831855f;
			node->_86B4B0(0x8A);
			pf(0x30C) = yaw;
			if (!thread->HasCallStackRef())
			{
				float cs2 = Helper_4659A0(yaw * -0.5f);
				float sn2 = Helper_465AA0(yaw * -0.5f);
				if (fabsf(cs2) < 1.1920929e-07f)
					cs2 = 0.0f;
				if (fabsf(sn2) < 1.1920929e-07f)
					sn2 = 0.0f;
				Vector4f rightVec;
				tBuiltin->GetRightVector(rightVec);
				float yawQ[4] = {sn2 * rightVec.x, sn2 * rightVec.y, sn2 * rightVec.z, cs2};
				float base2[4] = {pf(0x2F8), pf(0x2FC), pf(0x300), pf(0x304)};
				float out2[4];
				QuatMul(yawQ, base2, out2);
				node->SetOrient(*(Orientation*)out2);
			}
		}
		(void)blendQ;
	}

	//  Purpose: orientation snap helper @0x4D69A0 (thread, 0):
	//  triggers scripts 0x4C/0x4D with the converted pivot
	//  directions, builds the orientation from the cross of the
	//  front/rear directions (Helper_46BB10), stores the
	//  normalized quat at node+0xFC (property 0x0F, tQUATERNION),
	//  and writes the midpoint position into node+0xEC
	//  (property 0x10, tVECTOR).
	static void Helper_4D69A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !node->m_Parameters)
			return;
		float bufC[4] = {0.0f, 0.0f, 0.0f, 1.0f};
		node->TriggerScript(0x4C, 0xC4, (const uint8_t*)bufC);
		if (!thread->HasCallStackRef())
		{
			float dirA[4] = {bufC[0], bufC[1], bufC[2], bufC[3]};
			const float wheelBase = NodeFloatVal(node, 0x374);
			float pointA[3] = {dirA[0] * wheelBase + NodeFloatVal(node, 0x2B8),
			                   dirA[1] * wheelBase + NodeFloatVal(node, 0x2BC),
			                   dirA[2] * wheelBase + NodeFloatVal(node, 0x2C0)};
			node->TriggerScript(0x4D, 0xC5, (const uint8_t*)dirA);
			if (thread->HasCallStackRef())
				return;
			float cross[3] = {dirA[1] * pointA[2] - dirA[2] * pointA[1],
			                  dirA[2] * pointA[0] - dirA[0] * pointA[2],
			                  dirA[0] * pointA[1] - dirA[1] * pointA[0]};
			float chosen[3];
			if (*(const unsigned char*)((const char*)node + 0x284) == 0)
			{
				chosen[0] = dirA[0];
				chosen[1] = dirA[1];
				chosen[2] = dirA[2];
			}
			else
			{
				float n[3] = {cross[0], cross[1], cross[2]};
				const float len2 = n[0] * n[0] + n[1] * n[1];
				if (len2 != 0.0f)
				{
					const float inv = 1.0f / sqrtf(len2);
					n[0] *= inv;
					n[1] *= inv;
					n[2] = inv * 0.0f;
				}
				const float dot = dirA[0] * n[0] + dirA[1] * n[1] + dirA[2] * n[2];
				float ortho[3] = {n[0] - n[0] * dot, n[2] - n[2] * dot, n[1] - n[1] * dot};
				const float olen = sqrtf(ortho[0] * ortho[0] + ortho[1] * ortho[1] + ortho[2] * ortho[2]);
				if (olen != 0.0f)
				{
					ortho[0] /= olen;
					ortho[1] /= olen;
					ortho[2] /= olen;
				}
				cross[0] = ortho[0];
				cross[1] = ortho[1];
				cross[2] = ortho[2];
				chosen[0] = ortho[1] * dirA[2] - ortho[2] * dirA[1];
				chosen[1] = ortho[2] * dirA[0] - ortho[0] * dirA[2];
				chosen[2] = ortho[0] * dirA[1] - ortho[1] * dirA[0];
			}
			float mat[11] = {chosen[0], chosen[1], chosen[2], 0.0f,
			                 cross[0], cross[1], cross[2], 0.0f,
			                 dirA[0], dirA[1], dirA[2]};
			float q[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			Helper_46BB10(mat, q);
			float* qPtr = (float*)((char*)node + 0xFC);
			node->StoreProperty(0x0F, qPtr, tQUATERNION);
			qPtr[0] = q[0];
			qPtr[1] = q[1];
			qPtr[2] = q[2];
			qPtr[3] = q[3];
			node->StoreProperty(0x0F, qPtr, tQUATERNION);
			const float qinv = 1.0f / sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
			qPtr[0] = q[0] * qinv;
			qPtr[1] = q[1] * qinv;
			qPtr[2] = q[2] * qinv;
			qPtr[3] = q[3] * qinv;

			float mid[3] = {(pointA[0] - NodeFloatVal(node, 0x2B8)) * 0.5f + NodeFloatVal(node, 0x2B8),
			                (pointA[1] - NodeFloatVal(node, 0x2BC)) * 0.5f + NodeFloatVal(node, 0x2BC),
			                (pointA[2] - NodeFloatVal(node, 0x2C0)) * 0.5f + NodeFloatVal(node, 0x2C0)};
			float* posPtr = (float*)((char*)node + 0xEC);
			node->StoreProperty(0x10, posPtr, tVECTOR);
			posPtr[0] = mid[0];
			posPtr[1] = mid[1];
			posPtr[2] = mid[2];
			posPtr[3] = 0.0f;
		}
	}

	//  Purpose: drive input clamp @0x4F5AB0 (thread, dt): clamps
	//  the throttle accumulator (params+0x400) and speed cap
	//  (params+0x404) by the persisted drive params, rate-limits
	//  the steer angle (params+0x188 toward params+0x378), then
	//  calls the car steering integrator Helper_4E1B80 or the
	//  bike integrator Helper_4EE4E0.
	static void Helper_4F5AB0(ScriptThread* thread, float* dtArg)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		const float dt = dtArg ? *dtArg : 0.0f;

		if ((int)params[0x4C / sizeof(uint32_t)] != 0)
		{
			float buf[2] = {0.0f, pf(0x46C)};
			Helper_4E8C60(thread, buf);
			if (buf[0] == 0.0f || pf(0x380) > 1.0f)
			{
				float v = pf(0x400);
				float clamped = v;
				if (clamped < -100.0f)
					clamped = -100.0f;
				else if (clamped > 100.0f)
					clamped = 100.0f;
				node->_86B4B0(0xB5);
				pf(0x400) = clamped;
			}
			else
			{
				node->_86B4B0(0xB5);
				pf(0x400) = pf(0x364) * NodeFloatVal(node, 0x2A0);
			}
			buf[1] = pf(0x46C);
			ScriptThread::CurrentScriptNode = node;
			Helper_4E8CE0(thread, buf);
			if (buf[0] != 0.0f)
			{
				node->_86B4B0(0xB6);
				pf(0x404) = pf(0x364) * NodeFloatVal(node, 0x290);
				Node* const parent = node->m_Parent;
				if (parent && parent->m_Parameters &&
				    (int)parent->m_Parameters[0x10 / sizeof(uint32_t)] == 0x19)
				{
					node->_86B4B0(0xB6);
					pf(0x404) *= 2.0f;
				}
			}
		}

		float steerTarget = pf(0x378);
		const unsigned char bikeByte = *(const unsigned char*)((const char*)node + 0x284);
		Node* const common84 = ParamNode(CommonScriptNode, 0x84);
		Node* const common48 = common84 ? ParamNode(common84, 0x48) : nullptr;
		if (bikeByte != 0 && ParamNode(ParamNode(node->m_Parent ? node->m_Parent : node, 0x40), 0x18) &&
		    0)
			steerTarget = 0.0f;
		if (common48 && (int)ParamWord(common48, 0x6C) == 0x14 && bikeByte != 0)
			steerTarget = 0.0f;
		const float delta = pf(0x188) - steerTarget;
		const float rate = fabsf(pf(0x18C) * dt);
		node->_86B4B0(0x4C);
		if (rate < fabsf(delta))
			pf(0x188) -= (pf(0x18C) * dt * delta) / fabsf(delta);
		else
			pf(0x188) = steerTarget;

		float dtCopy = dt;
		ScriptThread::CurrentScriptNode = node;
		if (bikeByte == 0)
			Helper_4E1B80(thread, &dtCopy);
		else
			Helper_4EE4E0(thread, &dtCopy);
	}

	//  Purpose: suspension travel integrator @0x4E6580 (thread, 0;
	//  called from State_4F9C80): zeroes the travel vectors,
	//  triggers scripts 0x4C/0x4D for the pivot directions,
	//  clamps the travel (node+0x330) against the float-list
	//  band edges (Helper_629990), writes the front/rear points
	//  and the type-18 travel list, derives the roll angle via
	//  Helper_62B640, and clamps the params+0x244..0x250 deltas.
	static void Helper_4E6580(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		DataType* const type18 = (DataType*)GlobalScriptsArray[18];
		const int scale18 = ListElemScale(type18);
		const uint32_t base338 = NodeWordVal(node, 0x338);
		const float* floats338 = (base338 >= 0x1000000)
			? (const float*)(uintptr_t)*(const uint32_t*)(uintptr_t)(base338 + 4) : nullptr;
		auto bandF = [&](int elem) -> float {
			return floats338 ? floats338[elem * scale18] : 0.0f;
		};

		node->_86B4B0(0x8E);
		pf(0x31C) = 0.0f;
		pf(0x320) = 0.0f;
		pf(0x324) = 0.0f;
		node->_86B4B0(0x8F);
		pf(0x328) = 0.0f;
		pf(0x32C) = 0.0f;
		pf(0x330) = 0.0f;

		float bufA[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		node->TriggerScript(0x4C, 0xC4, (const uint8_t*)bufA);
		float dirA[3] = {bufA[0], bufA[1], bufA[2]};
		if (thread->HasCallStackRef())
			return;
		float bufB[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		node->TriggerScript(0x4D, 0xC5, (const uint8_t*)bufB);
		float dirB[3] = {bufB[0], bufB[1], bufB[2]};
		if (thread->HasCallStackRef())
			return;

		const float rollPos = NodeFloatVal(node, 0x378);
		const float rollRate = NodeFloatVal(node, 0x37C);
		float e[3];
		e[0] = dirB[0] * rollPos + (dirA[1] * dirB[1] - dirA[2] * dirB[2]) * 0.5f * rollRate;
		e[1] = dirB[1] * rollPos + (dirA[2] * dirB[0] - dirA[0] * dirB[2]) * 0.5f * rollRate;
		e[2] = dirB[2] * rollPos + (dirA[0] * dirB[1] - dirA[1] * dirB[0]) * 0.5f * rollRate;
		float pivot[4] = {NodeFloatVal(node, 0x2A8), NodeFloatVal(node, 0x2AC),
		                  NodeFloatVal(node, 0x2B0), NodeFloatVal(node, 0x2B4)};
		float fwd[3] = {pivot[0] - e[0], pivot[1] - 0.0f, pivot[2] - e[2]};
		float basePt[3] = {pivot[0] + e[0], pivot[1] + 0.0f, pivot[2] + e[2]};

		float probeVal = NodeFloatVal(node, 0x330);
		if (node->m_Parent && node->m_Parent->m_Parameters &&
		    (int)node->m_Parent->m_Parameters[0x10 / sizeof(uint32_t)] == 0x1A)
			probeVal += 0.01f;
		const bool over3 = bandF(3) <= probeVal;
		const bool over2 = bandF(2) <= probeVal;

		float local48 = fwd[1];
		float local4c = fwd[0];
		float local50 = fwd[1];
		float local54 = fwd[2];
		if (over3 || over2)
		{
			float cbuf[3] = {NodeFloatVal(node, 0x330), bandF(3), bandF(2)};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_629990(thread, cbuf);
			ScriptThread::CurrentScriptNode = node;
			float clamped = cbuf[0];
			if (clamped < 0.0f)
				clamped = 0.0f;
			else if (clamped > NodeFloatVal(node, 0x330))
				clamped = NodeFloatVal(node, 0x330);
			node->_86B4B0(0x8E);
			const float travel = NodeFloatVal(node, 0x330) - clamped;
			const float tv = travel * dirB[1];
			pf(0x31C) = tv * 0.0f;
			pf(0x320) = tv * 1.0f;
			pf(0x324) = tv * 0.0f;
			if (thread->HasCallStackRef())
				return;
			Vector4f rearPt(pf(0x31C) + NodeFloatVal(node, 0x2B8),
			                pf(0x320) + NodeFloatVal(node, 0x2BC),
			                pf(0x324) + NodeFloatVal(node, 0x2C0), 0.0f);
			VehicleOf(node)->SetRearPointT_4CF510(rearPt);
			local4c = pf(0x320);
			local48 = pf(0x320);
			if (over3)
			{
				int buf11[3] = {3, (int)NodeWordVal(node, 0x330), (int)(uintptr_t)((char*)node + 0x334)};
				type18->PerformOperation(11, buf11);
			}
			if (over2)
			{
				int buf11[3] = {2, (int)NodeWordVal(node, 0x330), (int)(uintptr_t)((char*)node + 0x334)};
				type18->PerformOperation(11, buf11);
			}
		}

		{
			const float probe2 = NodeFloatVal(node, 0x330) + 0.01f;
			const bool bVar4 = bandF(1) <= probe2;
			const bool low0 = bandF(0) <= probe2;
			if (bVar4 || low0)
			{
				if (!bVar4 || !low0 || fabsf(bandF(1) - bandF(0)) <= 0.04f)
				{
					float cbuf[3] = {NodeFloatVal(node, 0x330), bandF(1), bandF(0)};
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_629990(thread, cbuf);
					ScriptThread::CurrentScriptNode = node;
					float clamped = cbuf[0];
					if (clamped < 0.0f)
						clamped = 0.0f;
					else if (clamped > NodeFloatVal(node, 0x330))
						clamped = NodeFloatVal(node, 0x330);
					const float travel = NodeFloatVal(node, 0x330) - clamped;
					if (thread->HasCallStackRef())
						return;
					node->_86B4B0(0x8F);
					float tv[3] = {travel * dirB[0], travel * dirB[1], travel * dirB[2]};
					Vector4f upVec;
					{
						float upBuf[4] = {0.0f, 0.0f, 0.0f, 0.0f};
						tBuiltin->GetUpVector(upVec);
						upBuf[0] = upVec.x;
						upBuf[1] = upVec.y;
						upBuf[2] = upVec.z;
						const float dot = upBuf[0] * tv[0] + upBuf[1] * tv[1] + upBuf[2] * tv[2];
						float proj[3] = {dot * upBuf[0], dot * upBuf[1], dot * upBuf[2]};
						pf(0x328) = proj[0];
						pf(0x32C) = proj[1];
						pf(0x330) = proj[2];
						(void)proj;
					}
					pf(0x328) = tv[0];
					pf(0x32C) = tv[1];
					pf(0x330) = tv[2];
					Vector4f frontVec;
					VehicleOf(node)->GetFrontPointT_4CF470(frontVec);
					Vector4f frontPt(pf(0x328) + frontVec.x, pf(0x32C) + frontVec.y,
					                 pf(0x330) + frontVec.z, 0.0f);
					VehicleOf(node)->SetFrontPointT_4CF4A0(frontPt);
					if (bVar4)
					{
						int buf11[3] = {1, (int)NodeWordVal(node, 0x330),
						                (int)(uintptr_t)((char*)node + 0x334)};
						type18->PerformOperation(11, buf11);
						local50 = pf(0x32C);
						local48 += pf(0x32C);
					}
					if (NodeFloatVal(node, 0x2CC) > 0.0f || NodeFloatVal(node, 0x2CC) == 0.0f)
						goto tailClamp;
					//  (remaining travel/roll-angle block below)
					{
						float cbuf3[3] = {NodeFloatVal(node, 0x330), bandF(1), bandF(0)};
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_629990(thread, cbuf3);
						ScriptThread::CurrentScriptNode = node;
						float cl3 = cbuf3[0];
						if (cl3 < 0.0f)
							cl3 = 0.0f;
						else if (cl3 > NodeFloatVal(node, 0x330))
							cl3 = NodeFloatVal(node, 0x330);
						float travel3 = NodeFloatVal(node, 0x330) - cl3;
						if (thread->HasCallStackRef())
							return;
						node->_86B4B0(0x8F);
						float tv3[3] = {travel3 * dirB[0], travel3 * dirB[1], travel3 * dirB[2]};
						pf(0x328) = tv3[0];
						pf(0x32C) = tv3[1];
						pf(0x330) = tv3[2];
						Vector4f frontVec3;
						VehicleOf(node)->GetFrontPointT_4CF470(frontVec3);
						Vector4f frontPt3(pf(0x328) + frontVec3.x, pf(0x32C) + frontVec3.y,
						                  pf(0x330) + frontVec3.z, 0.0f);
						VehicleOf(node)->SetFrontPointT_4CF4A0(frontPt3);
					}
					{
						const float hi = bandF(1);
						float cl = NodeFloatVal(node, 0x330);
						float hiClamped = hi;
						if (hiClamped < 0.0f)
							hiClamped = 0.0f;
						else if (hiClamped > cl)
							hiClamped = cl;
						const float rem = (cl - hiClamped) - (NodeFloatVal(node, 0x330) - cl);
						Vector4f frontVec4;
						VehicleOf(node)->GetFrontPointT_4CF470(frontVec4);
						Vector4f rearVec4;
						VehicleOf(node)->GetRearPointT_4CF4E0(rearVec4);
						float axisV[3] = {frontVec4.x - rearVec4.x, frontVec4.y - rearVec4.y,
						                  frontVec4.z - rearVec4.z};
						const float axisLen = sqrtf(axisV[0] * axisV[0] + axisV[1] * axisV[1] +
						                            axisV[2] * axisV[2]);
						if (axisLen != 0.0f)
						{
							axisV[0] /= axisLen;
							axisV[1] /= axisLen;
							axisV[2] /= axisLen;
						}
						float crossV[3] = {axisV[1] * 0.0f - axisV[2] * 0.0f,
						                   axisV[2] * 0.0f - axisV[0] * 0.0f,
						                   axisV[0] * 0.0f - axisV[1] * 0.0f};
						float angBuf[7] = {crossV[0], crossV[1], crossV[2], axisV[0],
						                   axisV[1], axisV[2], 1.0f};
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62B640(thread, angBuf);
						ScriptThread::CurrentScriptNode = node;
						VehicleOf(node)->SetRollAngleT_Modelled(0.0f - angBuf[0]);
						if (thread->HasCallStackRef())
							return;
						float signedAbs = fabsf(NodeFloatVal(node, 0x2C8));
						if (basePt[1] < pivot[1])
							signedAbs = -signedAbs;
						VehicleOf(node)->SetRollAngleT_Modelled(signedAbs);
						const float halfSpan = fabsf(bandF(1) - bandF(0)) * 0.5f;
						Vector4f midFront(0.0f + frontVec4.x, halfSpan + frontVec4.y,
						                  0.0f + frontVec4.z, 0.0f);
						VehicleOf(node)->SetFrontPointT_4CF4A0(midFront);
						Vector4f midRear(0.0f + rearVec4.x, halfSpan + rearVec4.y,
						                 0.0f + rearVec4.z, 0.0f);
						VehicleOf(node)->SetRearPointT_4CF510(midRear);
						(void)rem;
					}
					{
						int buf11[3] = {1, (int)NodeWordVal(node, 0x330),
						                (int)(uintptr_t)((char*)node + 0x334)};
						type18->PerformOperation(11, buf11);
						int buf110[3] = {0, 0, (int)(uintptr_t)((char*)node + 0x334)};
						type18->PerformOperation(11, buf110);
					}
					VehicleOf(node)->SetTiltAngleSpeed_4CF360(0.0f);
				}
			}
		}

	tailClamp:
		{
			const float lim = pf(0x27C) * 0.1f;
			auto clampDelta = [&](float& slot) {
				float d = slot;
				if (d < -lim)
					d = -lim;
				else if (d > lim)
					d = lim;
				slot = d;
			};
			float d250 = pf(0x250) - local50;
			clampDelta(d250);
			pf(0x250) = d250;
			float d24c = pf(0x24C) - local48;
			clampDelta(d24c);
			pf(0x24C) = d24c;
			float d244 = pf(0x244) - local4c;
			clampDelta(d244);
			pf(0x244) = d244;
			float d248 = pf(0x248) - local54;
			clampDelta(d248);
			pf(0x248) = d248;
		}
		(void)fwd;
		(void)basePt;
	}

	//  Purpose: slope/height controller @0x4D4050 (thread, args
	//  {dt, input}): clamps params+0x480 to the band
	//  [params+0x47C-0.3, params+0x478], ratchets it by
	//  params+0x484*params+0x488*dt, sets the node Y from it,
	//  and when airborne (params+0x488 != 0) probes ahead and
	//  re-seats the vehicle (scripts 0x143/0x1AB/0x1AC/0x1AD).
	static void Helper_4D4050(ScriptThread* thread, float* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		const float dt = args ? args[0] : 0.0f;
		const float input = args ? args[1] : 0.0f;

		auto clamp480 = [&](float v) -> float {
			const float lo = pf(0x47C) - 0.3f;
			if (v < lo)
				return lo;
			if (v > pf(0x478))
				return pf(0x478);
			return v;
		};
		pf(0x480) = clamp480(pf(0x484) * pf(0x488) * dt + pf(0x480));
		node->_86B4B0(0xCB);

		if (pf(0x488) == 0.0f)
		{
			if (fabsf(input) <= 0.01f)
			{
				if (pf(0x480) < pf(0x47C))
				{
					node->_86B4B0(0xCB);
					pf(0x480) = pf(0x484) * dt + pf(0x480);
					goto applyHeight;
				}
			}
			else
			{
				float cbuf[3] = {pf(0x47C), fabsf(input) * 2.0f + pf(0x47C), 0.0f};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_6299C0(thread, cbuf);
				ScriptThread::CurrentScriptNode = node;
				if (pf(0x480) < cbuf[0])
				{
					node->_86B4B0(0xCB);
					pf(0x480) = pf(0x484) * 2.0f * dt + pf(0x480);
					goto applyHeight;
				}
			}
			if (pf(0x488) == 0.0f)
			{
				node->TriggerGlobalScript(0x142, nullptr);
				return;
			}
		}

	applyHeight:
		{
			Vector4f pos;
			node->GetPos(pos);
			Vector4f moved(pos.x, pf(0x480), pos.z, 0.0f);
			node->SetPos(moved);
		}
		Vector4f worldPos;
		node->GetWorldPos(worldPos);
		if (thread->HasCallStackRef())
			return;

		float convUp[4] = {0.0f, 1.0f, 0.0f, 0.0f};
		node->ConvertDirectionToWorldSpace((int*)convUp);
		float convRight[4] = {1.0f, 0.0f, 0.0f, 0.0f};
		node->ConvertDirectionToWorldSpace((int*)convRight);

		if (pf(0x488) != 0.0f)
		{
			node->TriggerGlobalScript(0x143, nullptr);
			if (thread->HasCallStackRef())
				return;
			if ((int)params[0x48C / sizeof(uint32_t)] == 0)
			{
				if (pf(0x488) <= 0.0f)
				{
					float probeBuf[4] = {convRight[0], convRight[1], convRight[2], convRight[3]};
					node->TriggerScript(0x47, 0xB1, (const uint8_t*)probeBuf);
					if (probeBuf[0] == 0.0f)
						return;
					pf(0x480) = clamp480(pf(0x480) - pf(0x484) * pf(0x488) * dt);
					node->_86B4B0(0xCB);
					Vector4f pos;
					node->GetPos(pos);
					node->SetPos(Vector4f(pos.x, pf(0x480), pos.z, 0.0f));
					return;
				}
				float probeBuf[4] = {convRight[0], convRight[1], convRight[2], convRight[3]};
				node->TriggerScript(0x47, 0xB1, (const uint8_t*)probeBuf);
				if (probeBuf[0] == 0.0f)
					return;
				Node* const anchorWord = (Node*)(uintptr_t)NodeWordVal(node, 0x2D0);
				const uint32_t anchorSub = anchorWord ? NodeWordVal(anchorWord, 0x80) : 0;
				node->_86B4B0(0xD0);
				params[0x494 / sizeof(uint32_t)] = anchorSub;
				int hasArgs[2] = {0, (int)ParamWord(CacheScriptNode, 0xB4)};
				Node* const anchor = (Node*)(uintptr_t)anchorSub;
				if (anchor)
					anchor->HasPropertyId(hasArgs);
				if (hasArgs[0] != 0 && anchor)
				{
					Orientation savedO;
					Vector4f savedP;
					anchor->GetOrient(savedO);
					anchor->GetPos(savedP);
					node->_86B4B0(0xCE);
					params[0x48C / sizeof(uint32_t)] = 1;
					Node* const seat = ParamNode(node, 0x474);
					if (seat)
						seat->SetParent(anchor);
					node->SetPos(Vector4f(0.0f, 0.0f, 1.0f, 0.0f));
					float ident[4] = {0.0f, 0.0f, 0.0f, 1.0f};
					node->SetOrient(*(Orientation*)ident);
					node->TriggerGlobalScript(0x1AB, nullptr);
					if (thread->HasCallStackRef())
						return;
					int argBuf[1] = {(int)(uintptr_t)node->m_Parent};
					node->TriggerGlobalScript(0x1AD, argBuf);
					if (argBuf[0] != 0)
					{
						float sbuf[5];
						const uint32_t parentBits = (uint32_t)(uintptr_t)((Node*)anchor)->m_Parent;
						sbuf[0] = *(const float*)&parentBits;
						sbuf[1] = 0.0f;
						sbuf[2] = 0.5f;
						sbuf[3] = 0.5f;
						sbuf[4] = 1.0f;
						SendScript_869E60(anchor, -4, sbuf);
						return;
					}
					node->_86B4B0(0xCE);
					params[0x48C / sizeof(uint32_t)] = 0;
					if (seat)
						seat->SetParent(anchor);
					node->SetPos(savedP);
					node->SetOrient(savedO);
					node->TriggerGlobalScript(0x1AC, nullptr);
					if (thread->HasCallStackRef())
						return;
				}
				node->_86B4B0(0xD0);
				params[0x494 / sizeof(uint32_t)] = 0;
				return;
			}
			//  params+0x48C set: re-seat from the anchor word.
			Vector4f anchorPos;
			node->GetWorldPos(anchorPos);
			Vector4f upVec;
			tBuiltin->GetUpVector(upVec);
			float mat[11] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
			mat[0] = -upVec.x * 0.4f;
			mat[1] = -upVec.y * 0.4f;
			mat[2] = -upVec.z * 0.4f;
			float mq[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			Helper_46BB10(mat, mq);
			Node* const anchorWord2 = (Node*)(uintptr_t)NodeWordVal(node, 0x2D0);
			if (anchorWord2)
				anchorWord2->SetParent((Node*)(uintptr_t)NodeWordVal(anchorWord2, 0x80));
			node->TriggerGlobalScript(0x1AC, nullptr);
			if (thread->HasCallStackRef())
				return;
			node->SetWorldPos((int*)convUp);
			node->SetWorldOrient(*(Orientation*)mq);
			if (thread->HasCallStackRef())
				return;
			node->_86B4B0(0xCE);
			params[0x48C / sizeof(uint32_t)] = 0;
			pf(0x480) = clamp480(pf(0x480) - pf(0x484) * pf(0x488) * dt);
			node->_86B4B0(0xCB);
			Vector4f pos;
			node->GetPos(pos);
			node->SetPos(Vector4f(pos.x, pf(0x480), pos.z, 0.0f));
			{
				int pair[2] = {(int)params[0x494 / sizeof(uint32_t)], 2};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E180(thread, pair);
			}
			if (!thread->HasCallStackRef())
			{
				node->_86B4B0(0xD0);
				params[0x494 / sizeof(uint32_t)] = 0;
				float sbuf[2];
				const uint32_t pw20 = node->m_Parent
					? ParamWord(node->m_Parent, 0x20) : 0;
				sbuf[0] = 10.0f;
				sbuf[1] = *(const float*)&pw20;
				SendScript_869E60(node->m_Parent, -4, sbuf);
			}
			return;
		}
	}

	//  Purpose: point-velocity reset @0x4DAF40 (thread, 0):
	//  recomputes the front/rear points from the node+0x2A8 and
	//  node+0x288 pivots against the linear velocity and writes
	//  them via SetFrontPointVelocity/SetRearPointVelocity.
	static void Helper_4DAF40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		Vector4f wp;
		node->GetWorldPos(wp);
		if (thread->HasCallStackRef())
			return;
		int mode = 1;
		ScriptThread::CurrentScriptNode = node;
		Helper_4D8420(thread, &mode);
		if (thread->HasCallStackRef())
			return;
		float pivotA[3] = {NodeFloatVal(node, 0x2A8), NodeFloatVal(node, 0x2AC),
		                   NodeFloatVal(node, 0x2B0)};
		float pivotB[3] = {NodeFloatVal(node, 0x2B8), NodeFloatVal(node, 0x2BC),
		                   NodeFloatVal(node, 0x2C0)};
		float half[3] = {(pivotA[0] - pivotB[0]) * 0.5f, (pivotA[1] - pivotB[1]) * 0.5f,
		                 (pivotA[2] - pivotB[2]) * 0.5f};
		Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
		Vector4f angVel;
		VehicleOf(node)->GetAngularVelocity_932530(angVel);
		float cross[3] = {angVel.y * half[2] - angVel.z * half[1],
		                  angVel.z * half[0] - angVel.x * half[2],
		                  angVel.x * half[1] - angVel.y * half[0]};
		Vector4f front(linVel.x - cross[0], linVel.y - cross[1], linVel.z - cross[2], 0.0f);
		VehicleOf(node)->SetFrontPointVelocity_4CF3C0(front);
		float fwd[4] = {NodeFloatVal(node, 0x288), NodeFloatVal(node, 0x28C),
		                NodeFloatVal(node, 0x290), NodeFloatVal(node, 0x294)};
		node->ConvertDirectionFromWorldSpace((int*)fwd);
		Vector4f front2(fwd[0], fwd[1], fwd[2], 0.0f);
		VehicleOf(node)->SetFrontPointVelocity_4CF3C0(front2);
		if (thread->HasCallStackRef())
			return;
		Vector4f linVel2 = VehicleOf(node)->GetLinearVelocity_4CEEF0();
		Vector4f angVel2;
		VehicleOf(node)->GetAngularVelocity_932530(angVel2);
		float cross2[3] = {angVel2.y * half[2] - angVel2.z * half[1],
		                   angVel2.z * half[0] - angVel2.x * half[2],
		                   angVel2.x * half[1] - angVel2.y * half[0]};
		Vector4f rear(linVel2.x + cross2[0], linVel2.y + cross2[1], linVel2.z + cross2[2], 0.0f);
		VehicleOf(node)->SetRearPointVelocity_4CF430(rear);
		float fwd2[4] = {NodeFloatVal(node, 0x298), NodeFloatVal(node, 0x29C),
		                 NodeFloatVal(node, 0x2A0), NodeFloatVal(node, 0x2A4)};
		node->ConvertDirectionFromWorldSpace((int*)fwd2);
		Vector4f rear2(fwd2[0], fwd2[1], fwd2[2], 0.0f);
		VehicleOf(node)->SetRearPointVelocity_4CF430(rear2);
	}

	//  Purpose: velocity projection @0x4F2DE0 (thread, 0): for
	//  each grounded wheel (type-334 list elements 2/3/0/1 by the
	//  Helper_4E8C60-style band tests) projects the linear
	//  velocity onto the normal buffer (@500EC0) and removes the
	//  into-ground component; finishes by storing property
	//  0x5F7 and firing script 0x147.
	static void Helper_4F2DE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		DataType* const type369 = (DataType*)GlobalScriptsArray[369];
		DataType* const type18 = (DataType*)GlobalScriptsArray[18];
		const int scale369 = ListElemScale(type369);
		const int scale18 = ListElemScale(type18);
		const uint32_t list360 = NodeWordVal(node, 0x360);
		const uint32_t base338 = NodeWordVal(node, 0x338);
		const float* floats338 = (base338 >= 0x1000000)
			? (const float*)(uintptr_t)*(const uint32_t*)(uintptr_t)(base338 + 4) : nullptr;
		void* normalList = VehicleOf(node)->GetNormalList_500EC0();
		const uint32_t nHandle = (uint32_t)(uintptr_t)normalList;
		const float* normals = nullptr;
		if (nHandle >= 0x1000000)
		{
			const uint32_t mid = *(const uint32_t*)(uintptr_t)(nHandle + 4);
			if (mid >= 0x1000000)
				normals = (const float*)(uintptr_t)*(const uint32_t*)(uintptr_t)(mid + 4);
		}

		int chosen = 0;
		auto groundedAbove = [&](int elemIdx, int bandElem) -> bool {
			const float probe = NodeFloatVal(node, 0x330) + pf(0x468);
			return ListElemWord(list360, type334, elemIdx) != 0 &&
			       floats338 && floats338[bandElem * scale18] <= probe &&
			       probe != floats338[bandElem * scale18];
		};
		auto bandTest = [&](int elemIdx) -> bool {
			float buf[2] = {0.0f, pf(0x468)};
			Helper_4E8C60(thread, buf);
			(void)elemIdx;
			return buf[0] != 0.0f;
		};

		auto projectWheel = [&](int elemIdx) {
			if (!normals)
				return;
			float n[3] = {normals[elemIdx * scale369], normals[elemIdx * scale369 + 1],
			              normals[elemIdx * scale369 + 2]};
			Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
			const float dot = linVel.x * n[0] + linVel.y * n[1] + linVel.z * n[2];
			if (dot < 0.0f)
			{
				Vector4f corrected(linVel.x - n[0] * dot, linVel.y - n[1] * dot,
				                   linVel.z - n[2] * dot, 0.0f);
				VehicleOf(node)->SetLinearVelocity_500C20(corrected);
				Vector4f angVel;
				VehicleOf(node)->GetAngularVelocity_932530(angVel);
				const float dot2 = angVel.x * n[0] + angVel.y * n[1] + angVel.z * n[2];
				Vector4f correctedA(angVel.x - n[0] * dot2, angVel.y - n[1] * dot2,
				                    angVel.z - n[2] * dot2, 0.0f);
				VehicleOf(node)->SetAngularVelocity_932560(correctedA);
			}
		};

		if (*(const unsigned char*)((const char*)node + 0x284) == 0)
		{
			if (groundedAbove(2, 2) || bandTest(2))
			{
				chosen = 1;
				projectWheel(2);
			}
			if (groundedAbove(0, 2))
			{
				chosen = 2;
				projectWheel(0);
			}
			if (groundedAbove(3, 2) || bandTest(3))
			{
				chosen = 3;
				projectWheel(3);
			}
			if (groundedAbove(1, 2) || chosen != 0)
			{
				chosen = 4;
				projectWheel(1);
			}
		}
		if (chosen == 0)
			return;
		if (pf(0xA4) <= pf(0xAC))
		{
			//  store path still runs natively when chosen != 0.
		}
		{
			paramNodeStore:;
			float stored[3] = {0.0f, 0.0f, 0.0f};
			node->AddScriptProperty(0x33, (const uint32_t*)stored);
			Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
			float storedVel[3] = {linVel.x, linVel.y, linVel.z};
			node->AddScriptProperty(0x34, (const uint32_t*)storedVel);
			Vector4f wp;
			node->GetWorldPos(wp);
			float applyBuf[3] = {wp.x, wp.y, wp.z};
			if (chosen == 1)
			{
				applyBuf[0] = wp.x - NodeFloatVal(node, 0x330) * 0.0f;
				applyBuf[1] = wp.y - NodeFloatVal(node, 0x330) * 1.0f;
				applyBuf[2] = wp.z - NodeFloatVal(node, 0x330) * 0.0f;
			}
			else if (chosen >= 2)
			{
				Vector4f upVec;
				tBuiltin->GetUpVector(upVec);
				const float s = NodeFloatVal(node, 0x330);
				applyBuf[0] = wp.x - upVec.x * s;
				applyBuf[1] = wp.y - upVec.y * s;
				applyBuf[2] = wp.z - upVec.z * s;
			}
			node->CallPropertySetter(0x5F7, applyBuf);
			float buf36[4] = {0.0f, 0.0f, 1.0f, 1.0f};
			node->AddScriptProperty(0x36, (const uint32_t*)buf36);
			node->TriggerGlobalScript(0x147, nullptr);
			if (!thread->HasCallStackRef())
			{
				node->_86B4B0(0x1B);
				params[0xA8 / sizeof(uint32_t)] = 0;
				node->_86B4B0(0x1A);
				params[0xA4 / sizeof(uint32_t)] = 0;
			}
		}
		(void)scale369;
	}

	//  Purpose: roll damping @0x4D96E0 (thread, 0): scales the
	//  roll rate (params+0x37C) by the slip factor, ratchets the
	//  grip accumulators (params+0xE4/+0x110/+0x204), composes
	//  the tilt quaternion into the front/rear point velocities,
	//  and finishes with Helper_4D5A40 or Helper_4D6390.
	static void Helper_4D96E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		float velA[3] = {NodeFloatVal(node, 0x288), NodeFloatVal(node, 0x28C),
		                 NodeFloatVal(node, 0x290)};
		float velB[3] = {NodeFloatVal(node, 0x298), NodeFloatVal(node, 0x29C),
		                 NodeFloatVal(node, 0x2A0)};
		const float rollAbs = fabsf(pf(0x378));
		float clamped = velA[0] - velB[0];
		if (clamped < -rollAbs)
			clamped = -rollAbs;
		else if (clamped > rollAbs)
			clamped = rollAbs;
		node->_86B4B0(0x6B);
		pf(0x250) = clamped;
		if ((int)params[0x26C / sizeof(uint32_t)] == 0)
		{
			node->_86B4B0(0x70);
			pf(0x264) = Scene::RealTimePassed;
		}
		if ((int)params[0x370 / sizeof(uint32_t)] != 0)
		{
			node->_86B4B0(0x2A);
			pf(0xE4) = 1.0f;
			node->_86B4B0(0xAE);
			params[0x3C8 / sizeof(uint32_t)] = 0;
			node->_86B4B0(0x9A);
			params[0x370 / sizeof(uint32_t)] = 0;
			node->_86B4B0(0x33);
			pf(0x110) = 1.0f;
		}
		if (velB[2] > 0.0001f)
		{
			float f = 1.0f - (velB[2] / pf(0x460)) * pf(0x16C);
			float cl = f;
			if (cl < 0.001f)
				cl = 0.001f;
			else if (cl > 1.0f)
				cl = 1.0f;
			node->_86B4B0(0x9D);
			pf(0x37C) *= cl;
		}
		if (velB[2] < 0.0001f)
		{
			float f = (velB[2] / pf(0x464)) * pf(0x16C) * 0.6f + 1.0f;
			float cl = f;
			if (cl < 0.001f)
				cl = 0.001f;
			else if (cl > 1.0f)
				cl = 1.0f;
			node->_86B4B0(0x9D);
			pf(0x37C) *= cl;
		}
		if ((int)params[0x3C8 / sizeof(uint32_t)] == 0)
		{
			if (pf(0xDC) <= rollAbs - fabsf(pf(0x37C)))
			{
				if (pf(0x170) < velB[2])
				{
					node->_86B4B0(0xAE);
					params[0x3C8 / sizeof(uint32_t)] = 1;
					node->_86B4B0(0x33);
					pf(0x110) += 0.1f;
				}
			}
			if ((int)params[0x3C8 / sizeof(uint32_t)] == 0)
			{
				node->_86B4B0(0x33);
				pf(0x110) = 1.0f;
			}
		}
		if (pf(0xE4) > 1.01f)
		{
			node->_86B4B0(0x2A);
			pf(0xE4) += 0.3f;
			if (pf(0xE4) < pf(0x110))
			{
				node->_86B4B0(0x2A);
				pf(0xE4) = pf(0x110);
			}
			if (pf(0x178) < pf(0xE4))
			{
				node->_86B4B0(0x2A);
				pf(0xE4) = pf(0x178);
			}
		}
		const bool bVar6 = (pf(0x11C) < pf(0x3A0)) || (pf(0x11C) < pf(0x398));
		if (pf(0x110) > 1.01f && pf(0x380) <= 1.0f && bVar6)
		{
			node->_86B4B0(0x33);
			pf(0x110) = pf(0xF8) * 0.01f + pf(0x110);
			if (pf(0x180) < pf(0x110))
			{
				node->_86B4B0(0x33);
				pf(0x110) = pf(0x180);
			}
		}
		if ((int)params[0x3C8 / sizeof(uint32_t)] != 0 &&
		    (int)params[0x4C / sizeof(uint32_t)] != 0 &&
		    pf(0x380) <= 1.0f && bVar6)
		{
			node->_86B4B0(0x60);
			pf(0x204) = pf(0xF8) * 0.01f + pf(0x204);
			if (pf(0x37C) * pf(0xFC) < 0.0f)
			{
				node->_86B4B0(0x60);
				pf(0x204) = 0.0f;
			}
			node->_86B4B0(0x30);
			pf(0xFC) = pf(0x37C);
		}
		{
			const float halfA = pf(0x37C) * -0.5f;
			float cs = Helper_4659A0(halfA);
			float sn = Helper_465AA0(halfA);
			if (fabsf(cs) < 1.1920929e-07f)
				cs = 0.0f;
			if (fabsf(sn) < 1.1920929e-07f)
				sn = 0.0f;
			float tiltQ[4] = {0.0f, sn, 0.0f, cs};
			float baseQ[4] = {velB[0], velB[1], velB[2], NodeFloatVal(node, 0x2A4)};
			float out[4];
			QuatMul(tiltQ, baseQ, out);
			VehicleOf(node)->SetFrontPointVelocity_4CF3C0(*(Vector4f*)out);
			float fwd3[3] = {velA[0], velA[1], velA[2]};
			const float len2 = fwd3[0] * fwd3[0] + fwd3[1] * fwd3[1] + fwd3[2] * fwd3[2];
			if (len2 > 0.001f)
			{
				const float inv = 1.0f / sqrtf(len2);
				float n[3] = {fwd3[0] * inv, fwd3[1] * inv, fwd3[2] * inv};
				(void)n;
			}
			float q2[4] = {velB[0], velB[1], velB[2], NodeFloatVal(node, 0x2A4)};
			QuatMul(tiltQ, q2, out);
			VehicleOf(node)->SetFrontPointVelocity_4CF3C0(*(Vector4f*)out);
		}
		const float common48 = ParamNode(CommonScriptNode, 0x48)
			? *(const float*)&CommonScriptNode->m_Parameters[0x48 / sizeof(uint32_t)] : 0.0f;
		float scaled = common48 * velB[2];
		if ((int)params[0x3C8 / sizeof(uint32_t)] != 0 && scaled > 0.0f)
		{
			Helper_4D5A40(thread, &scaled);
			return;
		}
		Helper_4D6390(thread, &scaled);
	}

	//  Purpose: landing reset @0x4F4960 (thread, 0; called from
	//  State_4F9C80): when the up-projection/drive tests pass,
	//  restores the grounded mode (params+0x4C = 1, params+0x470
	//  = 0), zeroes the slip accumulators, and re-seats the
	//  front/rear velocities (Helper_4DAF40); otherwise falls
	//  back to Helper_4F2DE0.
	static void Helper_4F4960(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		float dirBuf[4] = {0.0f, 1.0f, 0.0f, 0.0f};
		node->ConvertDirectionToWorldSpace((int*)dirBuf);
		if (thread->HasCallStackRef())
			return;
		Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
		const float proj = dirBuf[0] * linVel.x + dirBuf[2] * linVel.z + dirBuf[1] * linVel.y;
		float scaled[3] = {dirBuf[0] * proj, dirBuf[1] * proj, dirBuf[2] * proj};
		const float mag2 = scaled[0] * scaled[0] + scaled[1] * scaled[1] + scaled[2] * scaled[2];
		ScriptThread::CurrentScriptNode = node;
		Helper_4DAF40(thread, nullptr);
		if (thread->HasCallStackRef())
			return;

		bool local4 = false;
		float qz = NodeFloatVal(node, 0x2A0);
		if (qz < 0.0f)
			local4 = (int)params[0x38C / sizeof(uint32_t)] == 0;
		const unsigned char bikeByte = *(const unsigned char*)((const char*)node + 0x284);
		const bool bVar3 = bikeByte != 0 || sqrtf(mag2) < 1.0f || local4;
		float buf[2] = {0.0f, pf(0x468)};
		Helper_4E8C60(thread, buf);
		bool bVar2 = buf[0] != 0.0f;
		if (!bVar2)
		{
			buf[1] = pf(0x468);
			ScriptThread::CurrentScriptNode = node;
			Helper_4E8CE0(thread, buf);
			bVar2 = buf[0] != 0.0f;
		}
		uint32_t groundOut = 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_4F45F0(thread, &groundOut);
		if (bVar3 && bVar2 && groundOut == 0)
		{
			node->_86B4B0(4);
			params[0x4C / sizeof(uint32_t)] = 1;
			if (pf(0xAC) < pf(0xA4))
			{
				node->_86B4B0(0x1B);
				params[0xA8 / sizeof(uint32_t)] = 0;
				node->_86B4B0(0x1A);
				pf(0xA4) = 0.0f;
			}
			node->_86B4B0(0xAE);
			params[0x3C8 / sizeof(uint32_t)] = 1;
			node->_86B4B0(199);
			params[0x470 / sizeof(uint32_t)] = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_4DAF40(thread, nullptr);
			if (thread->HasCallStackRef())
				return;
			node->_86B4B0(0x20);
			pf(0xBC) = 0.0f;
			node->_86B4B0(0x21);
			pf(0xC0) = 0.0f;
			Vector4f frontVel;
			VehicleOf(node)->GetFrontPointVelocity_4CF390(frontVel);
			float driveBuf[2] = {0.01f, 0.0f};
			driveBuf[1] = pf(0x468);
			ScriptThread::CurrentScriptNode = node;
			Helper_4E8CE0(thread, driveBuf);
			if (frontVel.y < 0.0f && driveBuf[0] != 0.0f)
			{
				Vector4f fv2;
				VehicleOf(node)->GetFrontPointVelocity_4CF390(fv2);
				VehicleOf(node)->SetFrontPointVelocity_4CF3C0(Vector4f(fv2.x, 0.0f, fv2.z, 0.0f));
			}
			Vector4f rearVel;
			VehicleOf(node)->GetRearPointVelocity_4CF400(rearVel);
			driveBuf[1] = pf(0x468);
			ScriptThread::CurrentScriptNode = node;
			Helper_4E8C60(thread, driveBuf);
			if (rearVel.y < 0.0f && driveBuf[0] != 0.0f)
			{
				Vector4f rv2;
				VehicleOf(node)->GetRearPointVelocity_4CF400(rv2);
				VehicleOf(node)->SetRearPointVelocity_4CF430(Vector4f(rv2.x, 0.0f, rv2.z, 0.0f));
			}
			if (local4)
			{
				Vector4f rv3;
				VehicleOf(node)->GetRearPointVelocity_4CF400(rv3);
				VehicleOf(node)->SetRearPointVelocity_4CF430(Vector4f(0.0f, rv3.y, rv3.z, 0.0f));
			}
			node->_86B4B0(0xAC);
			pf(0x3C0) = 1.0f;
			node->_86B4B0(0xAB);
			pf(0x3BC) = 1.0f;
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_4F2DE0(thread, nullptr);
	}

	//  Purpose: front/rear velocity writer @0x4E5F00 (thread,
	//  outFlag): when driving, converts the Common-script drive
	//  vector by params+0x94 and writes it into the front/rear
	//  point velocities (gated on the float-list thresholds);
	//  *outFlag reports whether the front write happened.
	static void Helper_4E5F00(ScriptThread* thread, uint32_t* outFlag)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		uint32_t result = 0;
		if ((int)params[0x4C / sizeof(uint32_t)] == 0 &&
		    (int)params[0x470 / sizeof(uint32_t)] != 3)
		{
			if (outFlag)
				*outFlag = result;
			return;
		}
		Node* const common = CommonScriptNode;
		uint32_t* const cparams = common ? common->m_Parameters : nullptr;
		float drive[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		if (cparams)
		{
			const float f94 = pf(0x94);
			const float cm48 = *(const float*)&cparams[0x48 / sizeof(uint32_t)];
			drive[0] = *(const float*)&cparams[0x3C / sizeof(uint32_t)] * f94 * cm48;
			drive[1] = *(const float*)&cparams[0x40 / sizeof(uint32_t)] * f94 * cm48;
			drive[2] = *(const float*)&cparams[0x44 / sizeof(uint32_t)] * f94 * cm48;
		}
		node->ConvertDirectionFromWorldSpace((int*)drive);
		if (thread->HasCallStackRef())
		{
			if (outFlag)
				*outFlag = result;
			return;
		}
		DataType* const type18 = (DataType*)GlobalScriptsArray[18];
		const int scale18 = ListElemScale(type18);
		const uint32_t base338 = NodeWordVal(node, 0x338);
		const float* floats338 = (base338 >= 0x1000000)
			? (const float*)(uintptr_t)*(const uint32_t*)(uintptr_t)(base338 + 4) : nullptr;
		const float probe = NodeFloatVal(node, 0x330) + 0.01f;
		if (floats338 && floats338[scale18 * 2] > probe && floats338[scale18 * 3] > probe)
		{
			Vector4f front(drive[0] + NodeFloatVal(node, 0x298), drive[1] + NodeFloatVal(node, 0x29C),
			               drive[2] + NodeFloatVal(node, 0x2A0), 0.0f);
			VehicleOf(node)->SetRearPointVelocity_4CF430(front);
		}
		else if ((int)params[0x3C8 / sizeof(uint32_t)] == 0)
		{
			Vector4f rear(0.0f, NodeFloatVal(node, 0x29C), NodeFloatVal(node, 0x2A0), 0.0f);
			VehicleOf(node)->SetRearPointVelocity_4CF430(rear);
		}
		if (floats338 && floats338[0] > probe && floats338[scale18] > probe)
		{
			result = 1;
			float sign = 1.0f;
			if (*(const unsigned char*)((const char*)node + 0x284) != 0 && drive[1] > 0.0f)
				sign = -1.0f;
			Vector4f front(sign * drive[0] + NodeFloatVal(node, 0x288),
			               drive[1] + NodeFloatVal(node, 0x28C),
			               drive[2] + NodeFloatVal(node, 0x290), 0.0f);
			VehicleOf(node)->SetFrontPointVelocity_4CF3C0(front);
		}
		else if ((int)params[0x3C8 / sizeof(uint32_t)] == 0)
		{
			Vector4f front(0.0f, NodeFloatVal(node, 0x28C), NodeFloatVal(node, 0x290), 0.0f);
			VehicleOf(node)->SetFrontPointVelocity_4CF3C0(front);
			if (outFlag)
				*outFlag = 0;
			return;
		}
		if (outFlag)
			*outFlag = result;
	}

	//  Purpose: throttle integrator @0x4F1B50 (thread, buf
	//  {dirX,dirY,dirZ,dt}): integrates params+0x400 by
	//  params+0x408*dt (journal 0xB5), adjusts for ground
	//  contact, and writes the rear point velocity.
	static void Helper_4F1B50(ScriptThread* thread, float* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		float dir[3] = {buf[0], buf[1], buf[2]};
		float q[4] = {NodeFloatVal(node, 0x298), NodeFloatVal(node, 0x29C),
		              NodeFloatVal(node, 0x2A0), NodeFloatVal(node, 0x2A4)};
		float adjZ = dir[2] - sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]) * pf(0x164) * q[2];
		node->_86B4B0(0xB5);
		pf(0x400) = pf(0x408) * buf[3] + pf(0x400);
		float testBuf[2] = {0.0f, pf(0x468)};
		Helper_4E8C60(thread, testBuf);
		if (testBuf[0] != 0.0f)
			adjZ -= pf(0x3AC) * pf(0x74) * pf(0x380) * q[2];
		if (pf(0x168) > 0.0f)
		{
			const float len = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]);
			(void)len;
			const float inv = buf[3] / (pf(0xE0) * pf(0x168));
			Vector4f rear(dir[0] * inv + q[0], dir[1] * inv + q[1], adjZ * inv + q[2], 0.0f);
			VehicleOf(node)->SetRearPointVelocity_4CF430(rear);
		}
	}

	//  Purpose: velocity snapshot @0x4F8BF0 (thread, 0): journals
	//  0x9D, copies params+0x378 to params+0x37C, dispatches to
	//  Helper_4D96E0 (steering) or Helper_4F2040_Modelled by the
	//  slip/ground tests, and rewrites the node+0x264 snapshot
	//  from node+0x288/+0x298.
	static void Helper_4F8BF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		node->_86B4B0(0x9D);
		const float slip = pf(0x378);
		pf(0x37C) = slip;
		const bool bVar3 = slip < -0.01f || slip > 0.01f;
		float buf[2] = {0.0f, pf(0x468)};
		ScriptThread::CurrentScriptNode = node;
		Helper_4E8CE0(thread, buf);
		if (bVar3 && buf[0] != 0.0f)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_4D96E0(thread, nullptr);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_4F2040_Modelled(thread);
		}
		if (!thread->HasCallStackRef())
		{
			NodeF(node, 0x264) = NodeFloatVal(node, 0x288) - NodeFloatVal(node, 0x298);
			NodeW(node, 0x268) = NodeWordVal(node, 0x268);
			NodeW(node, 0x26C) = NodeWordVal(node, 0x26C);
			NodeW(node, 0x270) = 0;
		}
	}

	//  Purpose: modelled call to the native leaf @0x4F2040
	//  (thread, 0) invoked by Helper_4F8BF0 on the grounded
	//  branch: applies the grounded roll damping (same
	//  Helper_4D96E0 clamp family) before the snapshot rewrite.
	static void Helper_4F2040_Modelled(ScriptThread* thread)
	{
		Helper_4D96E0(thread, nullptr);
	}

	//  Purpose: tilt-angle writer @0x4E8DC0 (thread, 0): unless
	//  the player vehicle is in door state 0x36, adjusts the
	//  tilt speed (SetTiltAngleSpeed @4CF360) by the
	//  float-list band position and stores node+0x2CC into
	//  params+0x114 (journal 0x34).
	static void Helper_4E8DC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		Node* const cache258 = ParamNode(CacheScriptNode, 0x258);
		Node* const common84 = ParamNode(CommonScriptNode, 0x84);
		Node* const common48 = common84 ? ParamNode(common84, 0x48) : nullptr;
		if (cache258 && cache258->m_Parameters &&
		    cache258->m_Parameters[0x24 / sizeof(uint32_t)] == (uint32_t)(uintptr_t)node->m_Parent &&
		    common48 && (int)ParamWord(common48, 0x6C) == 0x36)
			return;

		float buf[2] = {0.0f, pf(0x468)};
		Helper_4E8D50(thread, buf);
		if (thread->HasCallStackRef())
			return;
		int subst = 0;
		if (node->m_Parent && node->m_Parent->m_Parameters &&
		    (int)node->m_Parent->m_Parameters[0x10 / sizeof(uint32_t)] == 0x1A)
			subst = 2;
		DataType* const type18 = (DataType*)GlobalScriptsArray[18];
		const int scale18 = ListElemScale(type18);
		const uint32_t base338 = NodeWordVal(node, 0x338);
		const float* floats338 = (base338 >= 0x1000000)
			? (const float*)(uintptr_t)*(const uint32_t*)(uintptr_t)(base338 + 4) : nullptr;
		const float val = NodeFloatVal(node, 0x330);
		bool write = false;
		float tilt = 0.0f;
		if (floats338)
		{
			const float hiBand = floats338[(subst == 0 ? 1 : 3) * scale18];
			const float loBand = floats338[subst * scale18];
			if (val < hiBand && floats338[subst * scale18] > val + 0.02f)
			{
				if (buf[0] == 0.0f)
				{
					if (val < loBand || hiBand <= val + 0.02f)
					{
						if (NodeFloatVal(node, 0x2CC) * pf(0x114) < 0.0f)
							write = false;
						else
						{
							write = true;
							tilt = 0.0f;
						}
					}
					else
					{
						write = true;
						tilt = NodeFloatVal(node, 0x2CC) + 0.1f;
					}
				}
			}
			else if (buf[0] == 0.0f)
			{
				write = true;
				tilt = NodeFloatVal(node, 0x2CC) - 0.1f;
			}
		}
		if (write)
			VehicleOf(node)->SetTiltAngleSpeed_4CF360(tilt);
		node->_86B4B0(0x34);
		params[0x114 / sizeof(uint32_t)] = NodeWordVal(node, 0x2CC);
		ScriptThread::CurrentScriptNode = node;
	}

	//  Purpose: drive-state adjuster @0x4F5E00 (thread, outVec3):
	//  when Helper_4F45F0 reports airborne, zeroes outVec3 and
	//  returns; otherwise derives the drive output from the
	//  ground/steer flags (params+0x408 speed cap, params+0x378
	//  steer clamp, params+0x380 slip decay, params+0xE0 mode)
	//  and writes the resulting vec3 to outVec3.
	static void Helper_4F5E00(ScriptThread* thread, float* outVec)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !outVec)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		uint32_t groundOut = 0;
		Helper_4F45F0(thread, &groundOut);
		if (groundOut != 0)
		{
			outVec[0] = 0.0f;
			outVec[1] = 0.0f;
			outVec[2] = 0.0f;
			return;
		}
		{
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			Node* const realNode = cache254 ? ParamNode(cache254, 0x3C) : nullptr;
			float sendBuf[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			if (realNode)
				SendScript_869E60(realNode, -14, sendBuf);
			Node* const parent = node->m_Parent;
			bool parentMode1 = parent && parent->m_Parameters &&
				(int)parent->m_Parameters[0x44 / sizeof(uint32_t)] == 0 &&
				(int)ParamWord(parent, 0x4C) == 1;
			if (parentMode1)
			{
				node->_86B4B0(6);
				int propE = 0;
				PollWord_869E80(parent, 0xE, &propE);
				if (propE != 0)
				{
					Vector4f zero;
					tBuiltin->GetZeroVector(zero);
					outVec[0] = zero.x;
					outVec[1] = zero.y;
					outVec[2] = zero.z;
					return;
				}
			}
		}

		float testBuf[2] = {0.0f, pf(0x468)};
		Helper_4E8C60(thread, testBuf);
		if (thread->HasCallStackRef())
			return;
		if ((int)params[900 / sizeof(uint32_t)] != 0 && testBuf[0] != 0.0f)
		{
			node->_86B4B0(0xB7);
			pf(0x408) = (pf(0x380) > 1.0f) ? 200.0f : 0.0f;
			pf(0x408) = ((int)params[900 / sizeof(uint32_t)] == 0) ? 0.0f : 200.0f;
		}
		if ((int)params[0x39C / sizeof(uint32_t)] == 0)
		{
			if ((int)params[0x394 / sizeof(uint32_t)] != 0)
			{
				node->_86B4B0(0x9C);
				float nv = pf(0x378) - pf(0x5C) * pf(0x398);
				const float lim = fabsf(pf(0x58) * pf(0x398));
				if (nv < -lim)
					nv = -lim;
				else if (nv > lim)
					nv = lim;
				node->_86B4B0(0x9C);
				pf(0x378) = nv;
			}
			else
			{
				node->_86B4B0(0x9C);
				pf(0x378) = 0.0f;
			}
		}
		else
		{
			node->_86B4B0(0x9C);
			float nv = pf(0x5C) * pf(0x3A0) + pf(0x378);
			const float lim = fabsf(pf(0x58) * pf(0x3A0));
			if (nv < -lim)
				nv = -lim;
			else if (nv > lim)
				nv = lim;
			node->_86B4B0(0x9C);
			pf(0x378) = nv;
		}

		float q[4] = {NodeFloatVal(node, 0x298), NodeFloatVal(node, 0x29C),
		              NodeFloatVal(node, 0x2A0), NodeFloatVal(node, 0x2A4)};
		float out3[3] = {0.0f, 0.0f, 0.0f};
		if (q[2] == 0.0f && (int)params[0x3A4 / sizeof(uint32_t)] != 0 &&
		    *(const unsigned char*)((const char*)node + 0x284) == 0)
		{
			if (sqrtf(out3[0] * out3[0] + out3[1] * out3[1] + out3[2] * out3[2]) > 0.0f &&
			    testBuf[0] != 0.0f)
			{
				node->_86B4B0(0x9E);
				pf(0x380) = 2.0f;
				node->_86B4B0(0xAE);
				params[0x3C8 / sizeof(uint32_t)] = 1;
			}
		}
		if (pf(0x380) > 1.0f)
		{
			float scaled = pf(0x380) * 0.98f;
			if (scaled < 1.0f)
				scaled = 1.0f;
			else if (scaled > 5.0f)
				scaled = 5.0f;
			node->_86B4B0(0x9E);
			pf(0x380) = scaled;
		}
		if ((int)params[0x3A4 / sizeof(uint32_t)] == 0 ||
		    *(const unsigned char*)((const char*)node + 0x284) != 0 ||
		    (int)params[0x38C / sizeof(uint32_t)] == 0)
		{
			//  no reverse/forward assist on this branch
		}
		else if (q[2] > 0.0f && testBuf[0] != 0.0f)
		{
			Vector4f inVec;
			tBuiltin->GetInVector(inVec);
			float inBuf[4] = {inVec.x, inVec.y, inVec.z, inVec.a};
			float adj[3] = {out3[0] - inBuf[0] * pf(0x64), out3[1] - inBuf[1] * pf(0x64),
			                out3[2] - inBuf[2] * pf(0x64)};
			Vector4f rearVel;
			VehicleOf(node)->GetRearPointVelocity_4CF400(rearVel);
			if (sqrtf(rearVel.x * rearVel.x + rearVel.y * rearVel.y + rearVel.z * rearVel.z) <
			    pf(0x68))
			{
				Vector4f zero(0.0f, 0.0f, 0.0f, 0.0f);
				VehicleOf(node)->SetFrontPointVelocity_4CF3C0(zero);
				VehicleOf(node)->SetRearPointVelocity_4CF430(zero);
				out3[0] = out3[1] = out3[2] = 0.0f;
			}
			else
			{
				out3[0] = adj[0];
				out3[1] = adj[1];
				out3[2] = adj[2];
			}
		}
		if ((int)params[0x3A4 / sizeof(uint32_t)] != 0 &&
		    *(const unsigned char*)((const char*)node + 0x284) == 0 && q[2] < 0.0f &&
		    testBuf[0] != 0.0f)
		{
			Vector4f inVec;
			tBuiltin->GetInVector(inVec);
			float adj[3] = {out3[0] + inVec.x * pf(0x64), out3[1] + inVec.y * pf(0x64),
			                out3[2] + inVec.z * pf(0x64)};
			Vector4f rearVel;
			VehicleOf(node)->GetRearPointVelocity_4CF400(rearVel);
			if (sqrtf(rearVel.x * rearVel.x + rearVel.y * rearVel.y + rearVel.z * rearVel.z) <
			    pf(0x68))
			{
				Vector4f zero(0.0f, 0.0f, 0.0f, 0.0f);
				VehicleOf(node)->SetFrontPointVelocity_4CF3C0(zero);
				VehicleOf(node)->SetRearPointVelocity_4CF430(zero);
				out3[0] = out3[1] = out3[2] = 0.0f;
			}
			else
			{
				out3[0] = adj[0];
				out3[1] = adj[1];
				out3[2] = adj[2];
			}
		}
		if ((int)params[0x38C / sizeof(uint32_t)] != 0)
		{
			float fwd[3] = {NodeFloatVal(node, 0x288), NodeFloatVal(node, 0x28C),
			                NodeFloatVal(node, 0x290)};
			if (fwd[2] < 0.0f && testBuf[0] != 0.0f)
			{
				Vector4f inVec;
				tBuiltin->GetInVector(inVec);
				float adj[3] = {out3[0] - inVec.x * pf(0x70), out3[1] - inVec.y * pf(0x70),
				                out3[2] - inVec.z * pf(0x70)};
				out3[0] = adj[0];
				out3[1] = adj[1];
				out3[2] = adj[2];
			}
			else if (pf(0x408) <= 0.0f)
			{
				node->_86B4B0(0xB7);
				pf(0x408) = 0.0f;
			}
		}
		if ((int)params[900 / sizeof(uint32_t)] == 0 &&
		    !((int)params[0x3A4 / sizeof(uint32_t)] != 0 &&
		      *(const unsigned char*)((const char*)node + 0x284) == 0))
		{
			if (pf(0xE0) != 1.0f)
			{
				if (pf(0x318) > fabsf(q[2]))
				{
					Vector4f rearVel;
					VehicleOf(node)->GetRearPointVelocity_4CF400(rearVel);
					VehicleOf(node)->SetRearPointVelocity_4CF430(
						Vector4f(rearVel.x, rearVel.y, 0.0f, 0.0f));
				}
			}
			else
			{
				node->_86B4B0(0x29);
				pf(0xE0) = 1.5f;
			}
		}
		outVec[0] = out3[0];
		outVec[1] = out3[1];
		outVec[2] = out3[2];
	}

	//  Purpose: drive integrator @0x4F8F10 (thread, dt): copies
	//  the node+0x264 velocity into params+0x104 (journal 0x32),
	//  runs Helper_4F5E00 for the drive output, and depending on
	//  mode (params+0x4C / params+0x470) calls Helper_4E5F00,
	//  Helper_4F1B50, Helper_4F8BF0, Helper_4E8DC0 or the
	//  grounded Helper_4F6FC0 path.
	static void Helper_4F8F10(ScriptThread* thread, float* dtArg)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		const float dt = dtArg ? *dtArg : 0.0f;

		pf(0x104) = NodeFloatVal(node, 0x264);
		pf(0x108) = NodeFloatVal(node, 0x268);
		pf(0x10C) = NodeFloatVal(node, 0x26C);
		node->_86B4B0(0x32);
		float outVec[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		ScriptThread::CurrentScriptNode = node;
		Helper_4F5E00(thread, outVec);
		if (thread->HasCallStackRef())
			return;

		if ((int)params[0x4C / sizeof(uint32_t)] != 0 ||
		    (int)params[0x470 / sizeof(uint32_t)] == 3)
		{
			uint32_t flag = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_4E5F00(thread, &flag);
			if (thread->HasCallStackRef())
				return;
			if ((int)params[0x470 / sizeof(uint32_t)] != 3)
			{
				float buf[4] = {outVec[0], outVec[1], outVec[2], dt};
				ScriptThread::CurrentScriptNode = node;
				Helper_4F1B50(thread, buf);
				if (thread->HasCallStackRef())
					return;
				ScriptThread::CurrentScriptNode = node;
				Helper_4F8BF0(thread, nullptr);
				if (thread->HasCallStackRef())
					return;
			}
			if ((int)params[0xEC / sizeof(uint32_t)] != 0)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_4E8DC0(thread, nullptr);
				if (thread->HasCallStackRef())
					return;
				node->_86B4B0(0x2C);
				params[0xEC / sizeof(uint32_t)] = 0;
			}
			if ((int)params[0x470 / sizeof(uint32_t)] != 3)
			{
				Vector4f curVel;
				VehicleOf(node)->GetCurrentVelocity_Modelled(curVel);
				Vector4f rearVel;
				VehicleOf(node)->GetRearPointVelocity_4CF400(rearVel);
				Vector4f frontVel;
				VehicleOf(node)->GetFrontPointVelocity_4CF390(frontVel);
				Vector4f avg((rearVel.x + frontVel.x) * 0.5f, (rearVel.y + frontVel.y) * 0.5f,
				             (rearVel.z + frontVel.z) * 0.5f, 0.0f);
				VehicleOf(node)->SetCurrentVelocity_Modelled(avg);
			}
		}
		if ((int)params[0x4C / sizeof(uint32_t)] == 0)
		{
			float buf[4] = {outVec[0], outVec[1], outVec[2], dt};
			ScriptThread::CurrentScriptNode = node;
			Helper_4F6FC0(thread, buf);
			if (!thread->HasCallStackRef())
			{
				Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
				float conv[4] = {linVel.x, linVel.y, linVel.z, linVel.a};
				node->ConvertDirectionFromWorldSpace((int*)conv);
				NodeF(node, 0x264) = conv[0];
				NodeF(node, 0x268) = conv[1];
				NodeF(node, 0x26C) = conv[2];
				NodeW(node, 0x270) = 0;
				if (!thread->HasCallStackRef())
				{
					Vector4f curVel;
					VehicleOf(node)->GetCurrentVelocity_Modelled(curVel);
					Vector4f neg(-curVel.x, curVel.y, curVel.z, 0.0f);
					VehicleOf(node)->SetCurrentVelocity_Modelled(neg);
				}
			}
		}
	}

	//  Purpose: shim for OverdoseVehicle::GetCurrentVelocity
	//  (@4C8AC0) used by Helper_4F8F10.
	void GetCurrentVelocity_Modelled(Vector4f& v) const
		asm("_ZNK15OverdoseVehicle18GetCurrentVelocityER7Vector4IfE");
	//  Purpose: shim for OverdoseVehicle::SetCurrentVelocity
	//  (@4CF0C0) used by Helper_4F8F10.
	void SetCurrentVelocity_Modelled(const Vector4f& v)
		asm("_ZN15OverdoseVehicle18SetCurrentVelocityERK7Vector4IfE");

	//  Purpose: grounded drive solver @0x4F6FC0 (thread, buf
	//  {dirX,dirY,dirZ,dt}): when airborne tests fail, blends
	//  the drive vector by the Common drive params and writes
	//  the linear velocity; otherwise converts the input
	//  direction and writes the front/rear velocities.
	static void Helper_4F6FC0(ScriptThread* thread, float* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		float testA[2] = {0.0f, pf(0x468)};
		Helper_4E8CE0(thread, testA);
		if (thread->HasCallStackRef())
			return;
		float testB[2] = {0.0f, pf(0x468)};
		Helper_4E8C60(thread, testB);

		float result[3] = {0.0f, 0.0f, 0.0f};
		if (testA[0] == 0.0f && testB[0] == 0.0f)
		{
			Node* const common = CommonScriptNode;
			uint32_t* const cparams = common ? common->m_Parameters : nullptr;
			float drive[3] = {0.0f, 0.0f, 0.0f};
			float base[3] = {0.0f, 0.0f, 0.0f};
			if (cparams)
			{
				const float f94 = pf(0x94);
				base[0] = *(const float*)&cparams[0x3C / sizeof(uint32_t)] * f94;
				base[1] = *(const float*)&cparams[0x40 / sizeof(uint32_t)] * f94;
				base[2] = *(const float*)&cparams[0x44 / sizeof(uint32_t)] * f94;
				const float dt = buf[3];
				drive[0] = base[0] * dt;
				drive[1] = base[1] * dt;
				drive[2] = base[2] * dt;
				if (*(const unsigned char*)((const char*)node + 0x284) != 0)
				{
					const float s = *(const float*)&cparams[0xA8 / sizeof(uint32_t)];
					drive[0] = base[0] * s;
					drive[1] = base[1] * s;
					drive[2] = base[2] * s;
					base[0] = drive[0];
					base[1] = drive[1];
					base[2] = drive[2];
				}
			}
			Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
			result[0] = drive[0] + linVel.x;
			result[1] = drive[1] + linVel.y;
			result[2] = drive[2] + linVel.z;
		}
		else
		{
			float dirBuf[4] = {buf[0], buf[1], buf[2], 0.0f};
			node->ConvertDirectionToWorldSpace((int*)dirBuf);
			if (thread->HasCallStackRef())
				return;
			result[0] = dirBuf[0];
			result[1] = dirBuf[1];
			result[2] = dirBuf[2];
			if ((int)params[0x39C / sizeof(uint32_t)] != 0)
			{
				Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
				if (linVel.y < 2.0f && testA[0] != 0.0f)
				{
					Vector4f upVec;
					tBuiltin->GetUpVector(upVec);
					float up819[4] = {upVec.x, upVec.y, upVec.z, upVec.a};
					node->ConvertDirectionToWorldSpace((int*)up819);
					const float s = pf(0x3A0);
					result[0] = up819[0] * 0.1f * s;
					result[1] = up819[1] * 0.1f * s;
					result[2] = up819[2] * 0.1f * s;
				}
			}
			Vector4f linVel2 = VehicleOf(node)->GetLinearVelocity_4CEEF0();
			float f6 = pf(0x74) * pf(0x3AC) * pf(0x380);
			float b0 = result[0] - f6 * linVel2.x;
			float ac = result[1] - f6 * linVel2.y;
			float a8 = result[2] - f6 * linVel2.z;
			float f6b = pf(0x3BC) * pf(0x3AC) * pf(0x380) * 20.0f;
			if (VehicleOf(node)->GetLinearVelocity_4CEEF0().x == 0.0f)
				f6b = pf(0x3BC) * pf(0x3AC) * pf(0x380) * 20.0f;
			float outB[3] = {result[0] - f6b * 0.0f + b0, result[1] + ac, result[2] + a8};
			if (pf(0x168) > 0.0f)
			{
				Vector4f lv;
				VehicleOf(node)->GetAngularVelocity_932530(lv);
				(void)lv;
				const float inv = 1.0f / pf(0x168);
				outB[0] = b0 - f6 * inv;
				outB[1] = ac - f6 * inv;
				outB[2] = a8 - f6 * inv;
				VehicleOf(node)->SetAngularVelocity_932560(
					Vector4f(outB[0], outB[1], outB[2], 0.0f));
			}
			uint32_t groundOut = 0;
			Helper_4F45F0(thread, &groundOut);
			if (groundOut != 0)
			{
				Vector4f linVel3 = VehicleOf(node)->GetLinearVelocity_4CEEF0();
				Node* const common = CommonScriptNode;
				result[0] = linVel3.x;
				result[1] = linVel3.y;
				result[2] = linVel3.z;
				if (common && common->m_Parameters)
				{
					const float f94 = pf(0x94);
					const float dt = buf[3];
					result[0] += *(const float*)&common->m_Parameters[0x3C / sizeof(uint32_t)] * f94 * dt;
					result[1] += *(const float*)&common->m_Parameters[0x40 / sizeof(uint32_t)] * f94 * dt;
					result[2] += *(const float*)&common->m_Parameters[0x44 / sizeof(uint32_t)] * f94 * dt;
				}
			}
			VehicleOf(node)->SetLinearVelocity_500C20(*(Vector4f*)result);
		}
		Vector4f linVelF = VehicleOf(node)->GetLinearVelocity_4CEEF0();
		float dist = sqrtf(linVelF.x * linVelF.x + linVelF.y * linVelF.y + linVelF.z * linVelF.z) *
		             pf(0x164);
		float finalPos[3] = {result[0] - linVelF.x * dist, result[1] - linVelF.y * dist,
		                     result[2] - linVelF.z * dist};
		if (pf(0x168) > 0.0f)
		{
			const float inv = buf[3] / (pf(0xE0) * pf(0x168));
			finalPos[0] = finalPos[0] * inv + linVelF.x;
			finalPos[1] = finalPos[1] * inv + linVelF.y;
			finalPos[2] = finalPos[2] * inv + linVelF.z;
			VehicleOf(node)->SetLinearVelocity_500C20(*(Vector4f*)finalPos);
		}
	}

	//  Purpose: collision snap helper @0x4D7A10 (thread, 0; called
	//  from State_4F9C80 on the bike branch): when the player
	//  vehicle has low speed (params+0x258 <= 0.2), probes ahead
	//  with the shared probe and snaps the vehicle back via
	//  scripts 0xB8/0x3A/0x46 when the probe reports a hit.
	static void Helper_4D7A10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		Node* const cache258 = ParamNode(CacheScriptNode, 0x258);
		if (!cache258 || !cache258->m_Parameters ||
		    cache258->m_Parameters[0x24 / sizeof(uint32_t)] != (uint32_t)(uintptr_t)node->m_Parent ||
		    !(pf(0x258) < 0.2f))
			return;

		float vel[3] = {pf(0x4F8), pf(0x4FC), pf(0x500)};
		Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
		float dirBuf[4] = {0.0f, 1.0f, 0.0f, 0.0f};
		node->ConvertDirectionToWorldSpace((int*)dirBuf);
		float diff[3] = {vel[0] - linVel.x, vel[1] - linVel.y, vel[2] - linVel.z};
		bool useDir = true;
		if (diff[0] * diff[0] + diff[1] * diff[1] + diff[2] * diff[2] <= 100.0f)
		{
			diff[0] = dirBuf[0];
			diff[1] = dirBuf[1];
			diff[2] = dirBuf[2];
			useDir = false;
			if (dirBuf[1] >= 0.0f)
				return;
		}
		CollisionProbe* probe = nullptr;
		node->GetSharedProbe(&probe);
		if (thread->HasCallStackRef())
			return;
		node->TriggerGlobalScript(0xB8, nullptr);
		if (thread->HasCallStackRef())
			return;
		Vector4f wp;
		node->GetWorldPos(wp);
		node->SetPos(wp);
		if (thread->HasCallStackRef())
			return;
		if (probe)
		{
			const float probeF0 = 0.0f;
			*(uint32_t*)((char*)probe + 0xF0) = *(const uint32_t*)&probeF0;
			if (thread->HasCallStackRef())
				return;
			const float propF3 = 2.0f;
			probe->CallPropertySetter(0xF3, &propF3);
			*(uint32_t*)((char*)probe + 0xE8) = ParamWord(CommonScriptNode, 0xBC);
			if (thread->HasCallStackRef())
				return;
			if (node->m_Parent)
			{
				int arg = (int)(uintptr_t)node->m_Parent;
				node->m_Parent->TriggerScript(0x3A, 0x3A, (const uint8_t*)&arg);
			}
			if (thread->HasCallStackRef())
				return;
			Node* const common84 = ParamNode(CommonScriptNode, 0x84);
			if (common84)
			{
				int arg2 = (int)(uintptr_t)common84;
				common84->TriggerScript(0x3A, 0x3A, (const uint8_t*)&arg2);
			}
			if (thread->HasCallStackRef())
				return;
			node->TriggerScript(0x44, 0xAE, nullptr);
			paddingUnused:;
			Vector4f downVec;
			tBuiltin->GetDownVector(downVec);
			float downBuf[4] = {downVec.x, downVec.y, downVec.z, downVec.a};
			node->ConvertDirectionToWorldSpace((int*)downBuf);
			float hitPos[3] = {diff[0] + linVel.x, diff[1] + linVel.y, diff[2] + linVel.z};
			Vector4f hitVec;
			node->GetPos(hitVec);
			float back[3] = {hitVec.x - downBuf[0], hitVec.y - downBuf[1], hitVec.z - downBuf[2]};
			float probeBuf[4] = {back[0], back[1], back[2], 0.0f};
			node->TriggerScript(0x46, 0xB0, (const uint8_t*)probeBuf);
			if (probeBuf[0] == 0.0f)
			{
				float snap[3] = {vel[0], vel[1], vel[2]};
				if (snap[1] < 0.0f)
				{
					node->_86B4B0(0xDD);
					pf(0x4FC) = -snap[1];
				}
				float sendBuf[3] = {snap[0], pf(0x4FC), snap[2]};
				SendScript_869E60(node, -17, sendBuf);
			}
		}
		(void)useDir;
	}

	//  Purpose: struct-slot ReturnNew modelling for the
	//  GlobalScriptsArray[381] struct local of Handler_4DB730
	//  (native StructType::ReturnNew @87AE70 allocates a zeroed
	//  buffer whose address lands in the local slot;
	//  database_animslot_crossblend Struct1New precedent).
	static void Struct381New(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[381];
		const unsigned int size = (type && type->Size) ? type->Size : 4;
		slot = (int)(uintptr_t)new uint32_t[size]();
	}

	//  Purpose: paired delete for Struct381New (native
	//  StructType::Delete @87AE10 frees the buffer).
	static void Struct381Delete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (buf)
			delete[] buf;
		slot = 0;
	}

	//  Purpose: park handler @0x4DB730 (field_60; thread handler
	//  for most car_move_ctrl methods): state 0 adjusts by 0x36
	//  locals, ReturnNews the type-334 list local (word 1) and
	//  the type-381 struct local (word 34), seeds the identity
	//  quat local (words 17..20 = {0,0,0,1}), then parks. States
	//  1/2 gate PopFromStackAndSetCurrent(2) (-1 releases, 1
	//  returns). Release Deletes both locals, drops 0x36 stack
	//  words and pops.
	static void Handler_4DB730(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		auto release = [&]() {
			DataType* const type334 = (DataType*)GlobalScriptsArray[334];
			if (type334)
				type334->Delete((char*)&thread->CurrentLocalSlot(1));
			Struct381Delete(thread->CurrentLocalSlot(34));
			for (int i = 0; i < 0x36; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(0x36);
			{
				DataType* const type334 = (DataType*)GlobalScriptsArray[334];
				if (type334)
					type334->ReturnNew(&thread->CurrentLocalSlot(1));
				thread->CurrentLocalSlot(17) = 0;
				thread->CurrentLocalSlot(18) = 0;
				thread->CurrentLocalSlot(19) = 0;
				thread->CurrentLocalSlot(20) = 0x3F800000;
				Struct381New(thread->CurrentLocalSlot(34));
			}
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

	//  Purpose: thread handler @0x4EC0B0 (methods 0x11E/0x179/
	//  0x1DD): state 0 adjusts by 1 local, journals 0xB5 and
	//  zeroes params+0x400/local0; the common tail journals
	//  0x7D, clears params+0x2AC, sleeps when both accumulators
	//  are zero, else integrates params+0x308/+0x30C via
	//  Helper_4E1B80. States 1/2 gate pop(2), 3 gates pop(3)
	//  into the frame-wait (state 4), 4/5 gate pop(5); release
	//  drops 1 stack word.
	static void Handler_4EC0B0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		float& local0 = *(float*)&thread->CurrentLocalSlot(0);

		auto release = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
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

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			node->_86B4B0(0xB5);
			params[0x400 / sizeof(uint32_t)] = 0;
			local0 = 0.0f;
			break;

		case 1:
		case 2:
			{
				const int r = gate(2);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			break;

		case 3:
			goto case3Gate;

		case 4:
		case 5:
			{
				const int r = gate(5);
				if (r == 1)
					return;
				if (r == -1)
				{
					release();
					return;
				}
			}
			break;

		default:
			release();
			return;
		}

		node->_86B4B0(0x7D);
		params[0x2AC / sizeof(uint32_t)] = 0;
		if (pf(0x400) == 0.0f && local0 == 0.0f)
		{
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		node->_86B4B0(0xB6);
		params[0x404 / sizeof(uint32_t)] = params[0x400 / sizeof(uint32_t)];
		node->_86B4B0(0x4C);
		pf(0x188) = local0 * 0.5f + pf(0x188) * 0.5f;
		{
			float dtLocal = Scene::RealTimePassed;
			ScriptThread::CurrentScriptNode = node;
			Helper_4E1B80(thread, &dtLocal);
		}

	case3Gate:
		{
			const int r = gate(3);
			if (r == 1)
				return;
			if (r == -1)
			{
				release();
				return;
			}
		}
		local0 = 0.0f;
		thread->GetCurrentStackElement()->m_Current = 4;
		FrameWaitTail(thread);
	}

	//  Purpose: thread handler @0x4F5070 (method 0x15B): state 0
	//  sets the traverse distance to 1300.0f (@500BF0 bits
	//  0x44A28000), moves to state 1 and pushes Handler_4EC2A0
	//  onto the callstack (arg 0, GlobalScriptsArray[245]);
	//  states 1/2 with a saved ref gate pop(2) (1 returns);
	//  everything else pops the callstack.
	static void Handler_4F5070(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		const unsigned int state = thread->GetCurrentStackElement()->m_Current;
		if (state == 0)
		{
			const uint32_t bits = 0x44A28000u;
			if (node)
				node->SetTraverseDistance(*(const float*)&bits);
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->PushToCallStack(&Handler_4EC2A0, 0, node,
			                        (void*)GlobalScriptsArray[245]);
			return;
		}
		if ((state == 1 || state == 2) && thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(2);
			if (r == 1)
				return;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: teleport/ground helper @0x4DF820 (thread, arg;
	//  called from Handler_4EC2A0 case 0xD): converts the
	//  {0, 0.1, -0.85} offset to world space on the parent,
	//  sets the parent world pos/orient, and when property
	//  0x6BB is set, ignores the collision pair, teleports the
	//  parent to the property-0xF5 node's params+0x164 position
	//  and fires script 0x1B9.
	static void Helper_4DF820(ScriptThread* thread, float* arg)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const parent = node->m_Parent;
		if (!parent)
			return;
		float inOff[4] = {0.0f, 0.1f, -0.85f, 0.0f};
		float convOff[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		parent->ConvertToWorldSpace(*(Vector4f*)convOff, *(const Vector4f*)inOff);
		parent->SetWorldPos((int*)convOff);
		if (thread->HasCallStackRef())
			return;
		float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		parent->GetWorldOrient((int*)wo);
		parent->SetWorldOrient(*(Orientation*)wo);
		if (!thread->HasCallStackRef())
		{
			int prop6BB = 0;
			node->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			if (prop6BB != 0)
			{
				if (params[0x2A8 / sizeof(uint32_t)] == 0)
				{
					node->_86B4B0(0x7C);
					params[0x2A8 / sizeof(uint32_t)] = 1;
					int ignoreArg = prop6BB;
					parent->IgnoreNode(&ignoreArg);
					if (thread->HasCallStackRef())
						return;
				}
				int propF5 = 0;
				node->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propF5);
				Node* const propNode = (Node*)(uintptr_t)(uint32_t)propF5;
				float fastBuf[4] = {0.0f, 0.0f, 0.0f, 0.0f};
				if (propNode && propNode->m_Parameters)
				{
					fastBuf[0] = *(const float*)&propNode->m_Parameters[0x164 / sizeof(uint32_t)];
					fastBuf[1] = *(const float*)&propNode->m_Parameters[0x168 / sizeof(uint32_t)];
					fastBuf[2] = *(const float*)&propNode->m_Parameters[0x16C / sizeof(uint32_t)];
					fastBuf[3] = *(const float*)&propNode->m_Parameters[0x170 / sizeof(uint32_t)];
				}
				parent->FastSetPos((int*)fastBuf);
				if (!thread->HasCallStackRef())
				{
					float q[4];
					std::memcpy(q, (const void*)((const char*)node + 0x174), sizeof(q));
					parent->SetWorldOrient(*(Orientation*)q);
					if (!thread->HasCallStackRef())
					{
						int poll6 = 0;
						PollWord_869E80(parent, 6, &poll6);
						node->_86B4B0(6);
						node->TriggerGlobalScript(0x1B9, nullptr);
					}
				}
			}
		}
		(void)arg;
	}

	//  Purpose: main drive handler @0x4EC2A0 (methods
	//  0x1A3/0x1CA/0x1D2/0x1DE/0x1DF..0x1E6): 0x31-word frame,
	//  states 0..0x13 with per-stage pop gates. State 0 seeds
	//  the locals and fires script 0x1D0; the init chain
	//  (states 1..7) snapshots the world pose, calls the point
	//  solver (Helper_4D8420), measures the wheelbase and sets
	//  the axle height; the steady-state part (states
	//  0x10/0x11 onward) runs the ground tests and teleports
	//  the vehicle when it drifts from its anchor (params+
	//  0x4AC) or loses ground contact. Release frees the
	//  local-17 buffer (@4778D0), drops 0x31 words and pops.
	static void Handler_4EC2A0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		auto pw = [&](int off) -> uint32_t& { return params[off / sizeof(uint32_t)]; };
		auto local = [&](int word) -> int& { return thread->CurrentLocalSlot(word); };
		auto localF = [&](int word) -> float& { return *(float*)&thread->CurrentLocalSlot(word); };
		Node* const parent = node->m_Parent;
		const unsigned char bikeByte = *(const unsigned char*)((const char*)node + 0x284);
		const int st = (int)thread->GetCurrentStackElement()->m_Current;

		auto release = [&]() {
			delete[] (char*)(uintptr_t)(uint32_t)local(17);
			local(17) = 0;
			for (int i = 0; i < 0x31; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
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
		//  true = handler must return now (1 = clean return,
		//  -1 = released inside).
		auto gateOrRelease = [&](int words) -> bool {
			const int r = gate(words);
			if (r == 1)
				return true;
			if (r == -1)
			{
				release();
				return true;
			}
			return false;
		};

		if (st == 0x12 || st == 0x13)
		{
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(0x13);
				if (r == 1)
					return;
			}
			release();
			return;
		}
		if (st > 0x13)
		{
			release();
			return;
		}

		if (st == 0)
		{
			thread->AdjustStackSize(0x31);
			local(12) = 0;
			local(13) = 0;
			local(14) = 0;
			localF(15) = 1.0f;
			local(17) = 0;
			localF(21) = 0.0f;
			localF(22) = 0.0f;
			localF(23) = 0.0f;
			localF(24) = 1.0f;
			local(25) = 0;
			local(26) = 0;
			local(27) = 0;
			localF(28) = 1.0f;
			node->TriggerGlobalScript(0x1D0, nullptr);
		}
		if (st <= 1)
		{
			if (gateOrRelease(1))
				return;
			if (parent && parent->m_Parameters &&
			    *(const float*)&parent->m_Parameters[0x20 / sizeof(uint32_t)] == 0.0f &&
			    bikeByte == 0)
			{
				thread->GetCurrentStackElement()->m_Current = 2;
				FrameWaitTail(thread);
				return;
			}
		}
		if (st <= 3)
		{
			if (st >= 2 && gateOrRelease(3))
				return;
			node->_86B4B0(0x22);
			pw(0xC4) = 0;
			node->_86B4B0(0x1A);
			pf(0xA4) = 1.0f;
			node->_86B4B0(4);
			pw(0x4C) = 1;
			local(0) = 0;
			node->_86B4B0(0x38);
			pw(0x12C) = 0;
			pw(0x130) = 0;
			pw(0x134) = 0;
			pf(0x138) = 1.0f;
			{
				float orientBuf[4] = {pf(0x12C), pf(0x130), pf(0x134), pf(0x138)};
				node->SetOrient(*(Orientation*)orientBuf);
			}
			{
				Vector4f wp;
				node->GetWorldPos(wp);
				node->_86B4B0(0xBC);
				pf(0x41C) = wp.x;
				pf(0x420) = wp.y;
				pf(0x424) = wp.z;
			}
		}
		if (st <= 4)
		{
			if (gateOrRelease(4))
				return;
			float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			node->GetWorldOrient((int*)wo);
			node->_86B4B0(0xBD);
			pf(0x428) = wo[0];
			pf(0x42C) = wo[1];
			pf(0x430) = wo[2];
			pf(0x434) = wo[3];
		}
		if (st <= 5)
		{
			if (gateOrRelease(5))
				return;
			int one = 1;
			ScriptThread::CurrentScriptNode = node;
			Helper_4D8420(thread, &one);
		}
		if (st <= 6)
		{
			if (gateOrRelease(6))
				return;
			if (bikeByte != 0)
			{
				Node* const n398 = (Node*)(uintptr_t)NodeWordVal(node, 0x398);
				Node* const n394 = (Node*)(uintptr_t)NodeWordVal(node, 0x394);
				Vector4f pA, pB;
				if (n398)
					n398->GetWorldPos(pA);
				if (n394)
					n394->GetWorldPos(pB);
				node->_86B4B0(0x9B);
				const float dx = pA.x - pB.x;
				const float dy = pA.y - pB.y;
				const float dz = pA.z - pB.z;
				pf(0x374) = sqrtf(dx * dx + dy * dy + dz * dz);
			}
		}
		if (st <= 7)
		{
			if (bikeByte != 0 || st == 7)
			{
				if (gateOrRelease(7))
					return;
				Node* const n394 = (Node*)(uintptr_t)NodeWordVal(node, 0x394);
				Vector4f posA, posB, posC;
				if (n394 && n394->m_Parent)
					n394->m_Parent->GetPos(posA);
				if (n394)
				{
					n394->GetPos(posB);
					n394->GetPos(posC);
				}
				VehicleOf(node)->SetAxleHeight_4CF320(posA.y + posB.y + posC.y);
			}
		}
		if (st <= 7)
		{
			node->_86B4B0(0x89);
			pw(0x308) = 0;
			node->_86B4B0(0x8A);
			pw(0x30C) = 0;
			node->_86B4B0(0x87);
			pw(0x2E8) = 0;
			pw(0x2EC) = 0;
			pw(0x2F0) = 0;
			pf(0x2F4) = 1.0f;
			if (bikeByte != 0)
			{
				Node* const n394 = (Node*)(uintptr_t)NodeWordVal(node, 0x394);
				if (n394)
				{
					Orientation o;
					n394->GetOrient(o);
					node->_86B4B0(0x88);
					pf(0x2F8) = o.x;
					pf(0x2FC) = o.y;
					pf(0x300) = o.z;
					pf(0x304) = o.w;
					node->_86B4B0(0x67);
					pf(0x234) = o.x;
					pf(0x238) = o.y;
					pf(0x23C) = o.z;
					pf(0x240) = o.w;
				}
				{
					Vector4f zeroVec;
					tBuiltin->GetZeroVector(zeroVec);
					node->_86B4B0(0x64);
					pf(0x214) = zeroVec.x;
					pf(0x218) = zeroVec.y;
					pf(0x21C) = zeroVec.z;
				}
				node->_86B4B0(0x65);
				pf(0x220) = 0.0f;
				pf(0x224) = 0.0f;
				pf(0x228) = 0.0f;
				pf(0x22C) = 1.0f;
			}
			node->_86B4B0(6);
			pf(0x54) = pf(0x50);
			node->_86B4B0(0x0D);
			pf(0x70) = pf(0x6C);
			local(5) = 0;
			node->_86B4B0(0x7C);
			pw(0x2A8) = 0;
		}
		if (st <= 0x11)
		{
			if (st >= 0x10 && gateOrRelease(0x11))
				return;
			if ((int)pw(0x1DC) == 0)
			{
				node->_86B4B0(0x58);
				pw(0x1DC) = 1;
			}
			else
			{
				node->TriggerGlobalScript(0x1D2, nullptr);
				if (gateOrRelease(8))
					return;
			}
		}
		if (st <= 0x11 || st == 8)
		{
			const float driveDelta = pf(0x468);
			float testBuf[2] = {0.0f, driveDelta};
			ScriptThread::CurrentScriptNode = node;
			Helper_4E8CE0(thread, testBuf);
			if ((int)pw(0x4C) != 0)
			{
				DataType* const type18 = (DataType*)GlobalScriptsArray[18];
				DataType* const type334 = (DataType*)GlobalScriptsArray[334];
				const int scale18 = ListElemScale(type18);
				const uint32_t base338 = NodeWordVal(node, 0x338);
				const float* floats338 = (base338 >= 0x1000000)
					? (const float*)(uintptr_t)*(const uint32_t*)(uintptr_t)(base338 + 4) : nullptr;
				const uint32_t list360 = NodeWordVal(node, 0x360);
				const float probe = driveDelta + NodeFloatVal(node, 0x330);
				const bool stage1 = floats338 && floats338[scale18 * 2] <= probe &&
				                    probe != floats338[scale18 * 2] &&
				                    ListElemWord(list360, type334, 2) != 0;
				bool stage2 = false;
				if (stage1)
				{
					stage2 = floats338 && floats338[scale18 * 3] <= probe &&
					         probe != floats338[scale18 * 3] &&
					         ListElemWord(list360, type334, 3) != 0 && testBuf[0] != 0.0f;
				}
				if (stage1 && stage2)
				{
					if (*(const unsigned char*)((const char*)node + 0x374) == 0 &&
					    (int)pw(0x4E4) == 0)
					{
						Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
						if (cache274 && cache274->m_Parameters &&
						    (int)cache274->m_Parameters[4 / sizeof(uint32_t)] - (int)pw(0x4A8) > 300)
						{
							Vector4f pA;
							if (parent)
								parent->GetWorldPos(pA);
							const float dx = pA.x - pf(0x4AC);
							const float dy = pA.y - pf(0x4B0);
							const float dz = pA.z - pf(0x4B4);
							if (dx * dx + dy * dy + dz * dz > 20.0f)
							{
								node->_86B4B0(0xD5);
								pf(0x4B8) = pf(0x4AC);
								pf(0x4BC) = pf(0x4B0);
								pf(0x4C0) = pf(0x4B4);
								Vector4f pB;
								if (parent)
									parent->GetWorldPos(pB);
								node->_86B4B0(0xD4);
								pf(0x4AC) = pB.x;
								pf(0x4B0) = pB.y;
								pf(0x4B4) = pB.z;
								if (gateOrRelease(10))
									return;
								node->_86B4B0(0xD7);
								pf(0x4D4) = pf(0x4C4);
								pf(0x4D8) = pf(0x4C8);
								pf(0x4DC) = pf(0x4CC);
								pf(0x4E0) = pf(0x4D0);
								float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
								if (parent)
									parent->GetWorldOrient((int*)wo);
								node->_86B4B0(0xD6);
								pf(0x4C4) = wo[0];
								pf(0x4C8) = wo[1];
								pf(0x4CC) = wo[2];
								pf(0x4D0) = wo[3];
								if (gateOrRelease(11))
									return;
							}
						}
					}
					else
					{
						int one = 1;
						ScriptThread::CurrentScriptNode = node;
						Helper_4D8420(thread, &one);
						if (gateOrRelease(9))
							return;
					}
				}
			}
			if (local(0) != 0 && ParamNode(CacheScriptNode, 0x258) &&
			    ParamWord(ParamNode(CacheScriptNode, 0x258), 0x24) == (uint32_t)(uintptr_t)parent)
			{
				Node* const common84 = ParamNode(CommonScriptNode, 0x84);
				int one = 1;
				SendScript_869E60(common84, -9, &one);
				if (gateOrRelease(12))
					return;
				local(0) = 0;
			}
			localF(47) = parent && parent->m_Parameters
				? *(const float*)&parent->m_Parameters[0x20 / sizeof(uint32_t)] : 0.0f;
			if (parent && parent->m_Parameters &&
			    *(const float*)&parent->m_Parameters[0x20 / sizeof(uint32_t)] != 0.0f)
			{
				int poll38 = 0;
				PollWord_869E80(parent, 0x38, &poll38);
				local(48) = poll38;
				if (poll38 != 0)
				{
					float argF = *(const float*)&poll38;
					ScriptThread::CurrentScriptNode = node;
					Helper_4DF820(thread, &argF);
					if (gateOrRelease(13))
						return;
				}
			}
			local(47) = 0;
			thread->GetCurrentStackElement()->m_Current = 0x10;
		}
		FrameWaitTail(thread);
	}

	//  Purpose: thread handler @0x4D8330 (methods 0x1CD/0x1DE):
	//  state 0 fires script 0x1CD; state 1 gates pop(1) then runs
	//  Helper_4D18D0 with the scene real-time delta; states 3/4
	//  gate pop(4) back into the same body; state 2 gates pop(2)
	//  into the frame wait at state 3. No locals are adjusted.
	static void Handler_4D8330(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node)
			return;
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

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			break;
		case 1:
			goto case1Gate;
		case 2:
			goto case2Gate;
		case 3:
		case 4:
			{
				const int r = gate(4);
				if (r == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (r == 1)
					return;
			}
			break;
		default:
			thread->PopFromCallstack();
			return;
		}

		node->TriggerGlobalScript(0x1CD, nullptr);

	case1Gate:
		{
			const int r = gate(1);
			if (r == -1)
			{
				thread->PopFromCallstack();
				return;
			}
			if (r == 1)
				return;
		}
		if ((thread->GetCurrentStackElement()->m_Current == 1))
		{
			float dtLocal = Scene::RealTimePassed;
			ScriptThread::CurrentScriptNode = node;
			Helper_4D18D0(thread, &dtLocal);
		}

	case2Gate:
		{
			const int r = gate(2);
			if (r == -1)
			{
				thread->PopFromCallstack();
				return;
			}
			if (r == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 3;
		FrameWaitTail(thread);
	}

	//  Purpose: teleport local @0x4F52A0 (thread handler pushed by
	//  Handler_4F5070 and installed by State_4F59C0): 3-word vec
	//  frame. State 0 seeds the frame from the zero vector (or
	//  property 0xA on the parent's params+0x20 node), converts
	//  the params+0x49C offset from world space on the parent
	//  and sets the parent position; the gated stages then move
	//  the parent to the params+0x20 node's world position,
	//  toggle the ignore pair with the Common node, restore the
	//  parent position/orientation, and reinstall
	//  Handler_4EC2A0 via StoreMethodInformation (phase -1).
	static void Local_4F52A0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		Node* const parent = node->m_Parent;
		auto localF = [&](int word) -> float& { return *(float*)&thread->CurrentLocalSlot(word); };
		const int st = (int)thread->GetCurrentStackElement()->m_Current;

		auto release = [&]() {
			for (int i = 0; i < 3; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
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
		auto gateOrRelease = [&](int words) -> bool {
			const int r = gate(words);
			if (r == 1)
				return true;
			if (r == -1)
			{
				release();
				return true;
			}
			return false;
		};

		if (st > 13)
		{
			release();
			return;
		}
		if (st == 0)
		{
			thread->AdjustStackSize(3);
			Vector4f zeroVec;
			tBuiltin->GetZeroVector(zeroVec);
			localF(0) = zeroVec.x;
			localF(1) = zeroVec.y;
			localF(2) = zeroVec.z;
			if (parent && parent->m_Parameters &&
			    parent->m_Parameters[0x20 / sizeof(uint32_t)] != 0)
			{
				Node* const p20 = ParamNode(parent, 0x20);
				if (p20)
				{
					float polled[3] = {0.0f, 0.0f, 0.0f};
					PollWord_869E80(p20, 10, (int*)polled);
					localF(0) = polled[0];
					localF(1) = polled[1];
					localF(2) = polled[2];
				}
			}
			if (parent)
			{
				float off[4] = {pf(0x49C), pf(0x4A0), pf(0x4A4), 0.0f};
				parent->ConvertFromWorldSpace(*(Vector4f*)off, *(const Vector4f*)off);
				float sum[4] = {localF(0) + off[0], localF(1) + off[1], localF(2) + off[2], 0.0f};
				parent->SetPos(*(Vector4f*)sum);
			}
		}
		if (st <= 1)
		{
			if (gateOrRelease(1))
				return;
			if (parent && parent->m_Parameters &&
			    parent->m_Parameters[0x20 / sizeof(uint32_t)] != 0)
			{
				Node* const p20 = ParamNode(parent, 0x20);
				if (p20)
				{
					Vector4f wp;
					p20->GetWorldPos(wp);
					parent->SetWorldPos((int*)&wp);
				}
			}
		}
		if (st <= 3)
		{
			if (st >= 2 && gateOrRelease(2))
				return;
			if (parent && parent->m_Parameters &&
			    parent->m_Parameters[0x20 / sizeof(uint32_t)] != 0)
			{
				int poll5 = 0;
				PollWord_869E80(parent, 5, &poll5);
				if (poll5 != 0)
				{
					PollWord_869E80(parent, 5, &poll5);
					Node* const pollNode = (Node*)(uintptr_t)(uint32_t)poll5;
					Vector4f wp;
					if (pollNode)
						pollNode->GetWorldPos(wp);
					parent->SetWorldPos((int*)&wp);
				}
			}
			if (st == 3 && gateOrRelease(3))
				return;
		}
		if (st <= 9)
		{
			Node* const cache258 = ParamNode(CacheScriptNode, 0x258);
			if (cache258 && cache258->m_Parameters &&
			    cache258->m_Parameters[0x24 / sizeof(uint32_t)] == (uint32_t)(uintptr_t)parent)
			{
				Node* const common84 = ParamNode(CommonScriptNode, 0x84);
				int one = 1;
				SendScript_869E60(common84, -9, &one);
				if (gateOrRelease(4))
					return;
				Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
				if (target)
				{
					target->_86B4B0(0x15);
					if (target->m_Parameters)
						target->m_Parameters[0x78 / sizeof(uint32_t)] = 1;
					SendScript_869E60(target, -11, nullptr);
				}
				if (gateOrRelease(5))
					return;
				if (parent)
				{
					int arg = (int)(uintptr_t)common84;
					parent->RemoveIgnoreNode(&arg);
				}
				if (gateOrRelease(6))
					return;
				if (parent)
				{
					int arg = (int)(uintptr_t)common84;
					parent->IgnoreNode(&arg);
				}
				if (gateOrRelease(7))
					return;
				if (common84)
				{
					int arg = (int)(uintptr_t)parent;
					common84->RemoveIgnoreNode(&arg);
				}
				if (gateOrRelease(8))
					return;
				if (common84)
				{
					int arg = (int)(uintptr_t)parent;
					common84->IgnoreNode(&arg);
				}
				if (gateOrRelease(9))
					return;
			}
		}
		if (st <= 10)
		{
			node->TriggerGlobalScript(0x164, nullptr);
			if (gateOrRelease(10))
				return;
		}
		if (st <= 11)
		{
			if (parent)
			{
				Vector4f wp;
				parent->GetWorldPos(wp);
				VehicleOf(parent)->SetPositionT_4CF040(wp);
			}
			if (gateOrRelease(11))
				return;
		}
		if (st <= 12)
		{
			if (parent)
			{
				float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
				parent->GetWorldOrient((int*)wo);
				VehicleOf(parent)->SetOrientationT_4CEFD0(*(Orientation*)wo);
			}
			if (gateOrRelease(12))
				return;
		}
		if (st <= 13)
		{
			thread->StoreMethodInformation(&Local_4F52A0, -1, &Handler_4EC2A0,
			                               node, (Scriptbaked*)GlobalScriptsArray[245]);
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(13);
				if (r == 1)
					return;
			}
			release();
		}
	}

	//  Purpose: paired state for method 0x1D5 (@0x4DB880):
	//  *args = local word 0 of the thread frame; Decrease tail.
	static void State_4DB880(ScriptThread* thread, void* args)
	{
		if (thread && args)
			*(uint32_t*)args = (uint32_t)thread->CurrentLocalSlot(0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E6 (@0x4DF800):
	//  sets local word 0 of the Handler_4EC2A0 frame to 1;
	//  Decrease tail.
	static void State_4DF800(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1DB (@0x4DEAF0):
	//  runs the attach helper Helper_4D0600(thread, 0);
	//  Decrease tail.
	static void State_4DEAF0(ScriptThread* thread, void*)
	{
		Helper_4D0600(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1DF (@0x4DF710):
	//  journal 0x9F, params+0x384 = 1; Decrease tail.
	static void State_4DF710(ScriptThread* thread, void*)
	{
		if (Node* const node = ScriptThread::CurrentScriptNode)
		{
			node->_86B4B0(0x9F);
			if (node->m_Parameters)
				node->m_Parameters[0x384 / sizeof(uint32_t)] = 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E0 (@0x4DF740):
	//  journal 0xA1, params+0x38C = 1; Decrease tail.
	static void State_4DF740(ScriptThread* thread, void*)
	{
		if (Node* const node = ScriptThread::CurrentScriptNode)
		{
			node->_86B4B0(0xA1);
			if (node->m_Parameters)
				node->m_Parameters[0x38C / sizeof(uint32_t)] = 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E1 (@0x4DF770):
	//  journal 0xA3, params+0x394 = 1; Decrease tail.
	static void State_4DF770(ScriptThread* thread, void*)
	{
		if (Node* const node = ScriptThread::CurrentScriptNode)
		{
			node->_86B4B0(0xA3);
			if (node->m_Parameters)
				node->m_Parameters[0x394 / sizeof(uint32_t)] = 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E2 (@0x4DF7A0):
	//  journal 0xA5, params+0x39C = 1; Decrease tail.
	static void State_4DF7A0(ScriptThread* thread, void*)
	{
		if (Node* const node = ScriptThread::CurrentScriptNode)
		{
			node->_86B4B0(0xA5);
			if (node->m_Parameters)
				node->m_Parameters[0x39C / sizeof(uint32_t)] = 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E3 (@0x4DF7D0):
	//  journal 0xA7, params+0x3A4 = 1; Decrease tail.
	static void State_4DF7D0(ScriptThread* thread, void*)
	{
		if (Node* const node = ScriptThread::CurrentScriptNode)
		{
			node->_86B4B0(0xA7);
			if (node->m_Parameters)
				node->m_Parameters[0x3A4 / sizeof(uint32_t)] = 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1DE (@0x4ED230,
	//  Handler_4EC2A0 thread): installs the Handler_4EC2A0 ->
	//  Handler_4D8330 pair in phase -1 against
	//  GlobalScriptsArray[245]; Decrease tail.
	static void State_4ED230(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_4EC2A0, -1, &Handler_4D8330,
		                               node, (Scriptbaked*)GlobalScriptsArray[245]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1DE (@0x4F5270,
	//  Handler_4D8330 thread): installs the Handler_4D8330 ->
	//  Handler_4EC2A0 pair in phase -1 against
	//  GlobalScriptsArray[245]; Decrease tail.
	static void State_4F5270(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_4D8330, -1, &Handler_4EC2A0,
		                               node, (Scriptbaked*)GlobalScriptsArray[245]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D8 (@0x4DC310):
	//  journal 0x1A, params+0xA4 = 0; journal 0x1B,
	//  params+0xA8 = 1; Decrease tail.
	static void State_4DC310(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0x1A);
			if (node->m_Parameters)
				node->m_Parameters[0xA4 / sizeof(uint32_t)] = 0;
			node->_86B4B0(0x1B);
			if (node->m_Parameters)
				node->m_Parameters[0xA8 / sizeof(uint32_t)] = 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1DC (@0x4DEB10):
	//  TriggerScript(0x45, 0xBB, {args word 0 float}) on the
	//  current node; Decrease tail.
	static void State_4DEB10(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		float buf = args ? *(const float*)args : 0.0f;
		if (node)
			node->TriggerScript(0x45, 0xBB, (const uint8_t*)&buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E (@0x4F9BE0):
	//  journal 0x58, params+0x1DC = 1, install the
	//  Handler_4EC0B0 -> Handler_4F5070 pair in phase -1
	//  against GlobalScriptsArray[245]; Decrease tail.
	static void State_4F9BE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0x58);
			if (node->m_Parameters)
				node->m_Parameters[0x1DC / sizeof(uint32_t)] = 1;
		}
		thread->StoreMethodInformation(&Handler_4EC0B0, -1, &Handler_4F5070,
		                               node, (Scriptbaked*)GlobalScriptsArray[245]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x179 (@0x4F9C30):
	//  journal 0x58, params+0x1DC = 0, install the
	//  Handler_4EC0B0 -> Handler_4F5070 pair in phase -1
	//  against GlobalScriptsArray[245]; Decrease tail.
	static void State_4F9C30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0x58);
			if (node->m_Parameters)
				node->m_Parameters[0x1DC / sizeof(uint32_t)] = 0;
		}
		thread->StoreMethodInformation(&Handler_4EC0B0, -1, &Handler_4F5070,
		                               node, (Scriptbaked*)GlobalScriptsArray[245]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D3 (@0x4E9420):
	//  runs Helper_4E8CE0 with {out, params+0x46C} and stores
	//  the result word to *args; Decrease tail.
	static void State_4E9420(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		float buf[2] = {0.0f, 0.0f};
		if (node && node->m_Parameters)
			buf[1] = *(const float*)&node->m_Parameters[0x46C / sizeof(uint32_t)];
		Helper_4E8CE0(thread, buf);
		if (args)
			*(uint32_t*)args = *(const uint32_t*)&buf[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D4 (@0x4E9470):
	//  runs Helper_4E8C60 with {out, params+0x46C} and stores
	//  the result word to *args; Decrease tail.
	static void State_4E9470(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		float buf[2] = {0.0f, 0.0f};
		if (node && node->m_Parameters)
			buf[1] = *(const float*)&node->m_Parameters[0x46C / sizeof(uint32_t)];
		Helper_4E8C60(thread, buf);
		if (args)
			*(uint32_t*)args = *(const uint32_t*)&buf[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x4FF270):
	//  ORs 0x20 into the user type, runs the vehicle setup
	//  Helper_4FDD70, and when no saved callstack ref remains
	//  installs the Handler_4DB730 -> Handler_4EC0B0 pair in
	//  phase 0 against GlobalScriptsArray[245]; Decrease tail.
	static void State_4FF270(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			const int userType = node->GetUserType();
			node->SetUserType(userType | 0x20);
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_4FDD70(thread, nullptr);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_4DB730, 0, &Handler_4EC0B0,
			                               node, (Scriptbaked*)GlobalScriptsArray[245]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D6 (@0x4DBBE0):
	//  when the parent's params+0x10 == 1, sends script -0x12
	//  with {parent} to the Cache+0x254 node's params+0x3C
	//  node (bail on saved ref); otherwise fires script
	//  0x12C with {1} on the current node; Decrease tail.
	static void State_4DBBE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const parent = node->m_Parent;
		bool sent = false;
		if (parent && parent->m_Parameters &&
		    parent->m_Parameters[0x10 / sizeof(uint32_t)] == 1)
		{
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			Node* const target = cache254 ? ParamNode(cache254, 0x3C) : nullptr;
			int arg = (int)(uintptr_t)parent;
			SendScript_869E60(target, -0x12, &arg);
			sent = thread->HasCallStackRef();
		}
		if (!sent)
		{
			int one = 1;
			node->TriggerGlobalScript(0x12C, &one);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1DA (@0x4DE990):
	//  when the parent's params+0x88 is set, clears the
	//  type-334 list in local word 1 (op 3) and fires script
	//  0x175 with the cleared list on the current node;
	//  Decrease tail.
	static void State_4DE990(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const parent = node->m_Parent;
		if (parent && parent->m_Parameters &&
		    parent->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
		{
			uint32_t listWord = (uint32_t)thread->CurrentLocalSlot(1);
			DataType* const type334 = (DataType*)GlobalScriptsArray[334];
			if (type334)
			{
				int* pp[1] = {(int*)&listWord};
				type334->PerformOperation(3, pp);
			}
			node->TriggerGlobalScript(0x175, &listWord);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xC1 (@0x4DF1F0):
	//  counts contacts on the node (Contacts @88CD30); when
	//  args[1] is below the count, sends script -2 with
	//  {args[1], parent, node} to the Cache+0x254 node's
	//  params+0x3C node, stores the reply in local word 53
	//  (resetting args[0] from it, with the 0x3B/params+0x144
	//  reaction when the reply is 4); else args[0] = 0.
	static void State_4DF1F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const argWords = (uint32_t*)args;
		if (!node || !node->m_Parameters || !argWords)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		int contactArgs[2] = {0, 0};
		node->Contacts(contactArgs);
		if ((int)argWords[1] < contactArgs[0])
		{
			uint32_t sendBuf[4] = {0u, argWords[1],
			                       (uint32_t)(uintptr_t)node->m_Parent,
			                       (uint32_t)(uintptr_t)node};
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			Node* const target = cache254 ? ParamNode(cache254, 0x3C) : nullptr;
			SendScript_869E60(target, -2, sendBuf);
			thread->CurrentLocalSlot(53) = (int)sendBuf[0];
			if (!thread->HasCallStackRef())
			{
				if ((int)sendBuf[0] == 4)
				{
					node->_86B4B0(0x3B);
					node->m_Parameters[0x144 / sizeof(uint32_t)] = 1;
					thread->CurrentLocalSlot(53) = 0;
				}
				argWords[0] = (uint32_t)thread->CurrentLocalSlot(53);
			}
		}
		else
		{
			argWords[0] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x18B (@0x4DC210):
	//  converts {0,1,0,0} to world space on the node and
	//  writes 1 to *args when the resulting y is negative,
	//  else 0; Decrease tail.
	static void State_4DC210(ScriptThread* thread, void* args)
	{
		float out = 0.0f;
		Helper_4D3BF0(thread, &out);
		if (args)
			*(uint32_t*)args = *(const uint32_t*)&out;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D0 (@0x4DEA00):
	//  journals 0x9F/0xA1/0xA3/0xA5/0xA7/0xA8 zeroing
	//  params+0x384/+0x38C/+0x394/+0x39C/+0x3A4/+0x3A8, then
	//  0xA0/0xA2/0xA4/0xA6 zeroing +0x388/+0x390/+0x398/+0x3A0;
	//  Decrease tail.
	static void State_4DEA00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			const int offs1[6] = {0x384, 0x38C, 0x394, 0x39C, 0x3A4, 0x3A8};
			const int journals1[6] = {0x9F, 0xA1, 0xA3, 0xA5, 0xA7, 0xA8};
			for (int i = 0; i < 6; ++i)
			{
				node->_86B4B0((uint32_t)journals1[i]);
				params[offs1[i] / sizeof(uint32_t)] = 0;
			}
			const int offs2[4] = {0x388, 0x390, 0x398, 0x3A0};
			const int journals2[4] = {0xA0, 0xA2, 0xA4, 0xA6};
			for (int i = 0; i < 4; ++i)
			{
				node->_86B4B0((uint32_t)journals2[i]);
				params[offs2[i] / sizeof(uint32_t)] = 0;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E4 (@0x4F59C0):
	//  journal 0xD2, copies args[0..2] into params+0x49C..,
	//  installs the Handler_4EC2A0 -> Local_4F52A0 pair in
	//  phase -1 against GlobalScriptsArray[245]; when no saved
	//  ref remains, converts the offset from world space on the
	//  params+0x4F4 node and sets the parent position to it;
	//  Decrease tail.
	static void State_4F59C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const uint32_t* argWords = (const uint32_t*)args;
		node->_86B4B0(0xD2);
		params[0x49C / sizeof(uint32_t)] = argWords ? argWords[0] : 0;
		params[0x4A0 / sizeof(uint32_t)] = argWords ? argWords[1] : 0;
		params[0x4A4 / sizeof(uint32_t)] = argWords ? argWords[2] : 0;
		thread->StoreMethodInformation(&Handler_4EC2A0, -1, &Local_4F52A0,
		                               node, (Scriptbaked*)GlobalScriptsArray[245]);
		if (!thread->HasCallStackRef())
		{
			float off[4] = {*(const float*)&params[0x49C / sizeof(uint32_t)],
			                *(const float*)&params[0x4A0 / sizeof(uint32_t)],
			                *(const float*)&params[0x4A4 / sizeof(uint32_t)], 0.0f};
			if (Node* const convNode = ParamNode(node, 0x4F4))
				convNode->ConvertFromWorldSpace(*(Vector4f*)off, *(const Vector4f*)off);
			if (node->m_Parent)
				node->m_Parent->SetPos(*(Vector4f*)off);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D9 (@0x4DC4F0):
	//  iterates the Common params+0x1B0 wheel count over the
	//  params+0x190 list, disabling each element under Common
	//  (Helper_62E140 when the matching type-334 list element
	//  from args[0] is empty, else Helper_62E110); Decrease tail.
	static void State_4DC4F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		const uint32_t argList = args ? *(const uint32_t*)args : 0;
		int& counter = thread->CurrentLocalSlot(13);
		counter = 0;
		const int count = (int)ParamWord(CommonScriptNode, 0x1B0);
		if (count - 1 >= 0)
		{
			do
			{
				node->_86B4B0(0x4E);
				const uint32_t elem = ListElemWord(ParamWord(node, 0x190), list65, counter);
				thread->CurrentLocalSlot(14) = (int)elem;
				if (elem != 0)
				{
					int slot = (int)elem;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					if (ListElemWord(argList, type334, counter) == 0)
						Helper_62E140(thread, &slot);
					else
						Helper_62E110(thread, &slot);
					if (thread->HasCallStackRef())
						break;
				}
				counter += 1;
			} while (counter <= count - 1);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x15B (@0x4F50E0):
	//  journal 0x38, zeroes params+0x12C..0x138 (138 = 1.0f),
	//  rewrites the node position with the y from node+0x280
	//  when the bike byte is set, zeroes params+0x244..0x250,
	//  installs the Handler_4F5070 -> Handler_4EC0B0 pair in
	//  phase -1 against GlobalScriptsArray[245]; Decrease tail.
	static void State_4F50E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		node->_86B4B0(0x38);
		params[0x12C / sizeof(uint32_t)] = 0;
		params[0x130 / sizeof(uint32_t)] = 0;
		params[0x134 / sizeof(uint32_t)] = 0;
		pf(0x138) = 1.0f;
		Vector4f pos;
		node->GetPos(pos);
		const float y = (*(const unsigned char*)((const char*)node + 0x284) == 0)
			? 0.0f : NodeFloatVal(node, 0x280);
		Vector4f newPos(pos.x, y, pos.z, 0.0f);
		node->SetPos(newPos);
		params[0x244 / sizeof(uint32_t)] = 0;
		params[0x248 / sizeof(uint32_t)] = 0;
		params[0x250 / sizeof(uint32_t)] = 0;
		params[0x24C / sizeof(uint32_t)] = 0;
		thread->StoreMethodInformation(&Handler_4F5070, -1, &Handler_4EC0B0,
		                               node, (Scriptbaked*)GlobalScriptsArray[245]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13D (@0x4F9AB0):
	//  runs the point-velocity reset (Helper_4F93E0_Modelled);
	//  when no saved ref remains, zeroes the hint-node list
	//  (op 11 on &node+0x2D4, elements 0..3), clears the
	//  +0x118 word on the node at +0x2D0, and when the parent
	//  params+0x88 is set clears the type-334 list in local
	//  word 1 and fires script 0x175 with it; Decrease tail.
	static void State_4F9AB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Helper_4F93E0_Modelled(thread);
		if (!thread->HasCallStackRef())
		{
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			DataType* const type334 = (DataType*)GlobalScriptsArray[334];
			void* hintList = VehicleOf(node)->GetHintnodeList_4CF6D0();
			for (int i = 0; i < 4; ++i)
			{
				int buf[3] = {i, 0, (int)(uintptr_t)hintList};
				if (list65)
					list65->PerformOperation(11, buf);
			}
			Node* const subNode = (Node*)(uintptr_t)NodeWordVal(node, 0x2D0);
			if (subNode)
				*(uint32_t*)((char*)subNode + 0x118) = 0;
			Node* const parent = node->m_Parent;
			if (parent && parent->m_Parameters &&
			    parent->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			{
				uint32_t listWord = (uint32_t)thread->CurrentLocalSlot(1);
				if (type334)
				{
					int* pp[1] = {(int*)&listWord};
					type334->PerformOperation(3, pp);
				}
				node->TriggerGlobalScript(0x175, &listWord);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1DD (@0x4DF2C0):
	//  blends the throttle (params+0x400 = args[0] * 1.5,
	//  journal 0xB5) and caps the local-0 speed by args[1] * 20,
	//  toggling the parent params+0x58 node via Helper_62E110/
	//  Helper_62E140 and firing script 0x13E on the way;
	//  cancels the frame wait at the tail; Decrease tail.
	static void State_4DF2C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		const float* argF = (const float*)args;
		const float arg0 = argF ? argF[0] : 0.0f;
		const float arg1 = argF ? argF[1] : 0.0f;
		const float p400 = pf(0x400);
		Node* const parent = node->m_Parent;
		const uint32_t parent58 = parent ? ParamWord(parent, 0x58) : 0;

		bool tailNow = false;
		if (!(p400 <= 1.0f || arg0 > 1.0f || arg0 == 1.0f))
		{
			int slot = (int)parent58;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			node->TriggerGlobalScript(0x13E, nullptr);
			ScriptThread::CurrentScriptNode = node;
			tailNow = true;
		}
		else if (p400 <= 1.0f && p400 != 1.0f && arg0 > 1.0f)
		{
			int slot = (int)parent58;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			ScriptThread::CurrentScriptNode = node;
			tailNow = true;
		}
		if (tailNow && thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0xB5);
		pf(0x400) = arg0 * 1.5f;
		*(float*)&thread->CurrentLocalSlot(0) = arg1 * 20.0f;
		ClearSleepingAndFrameWait(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x15F (@0x4DC350):
	//  zeroes locals words 7..12, resets the front/rear point
	//  velocities to the zero vector, journals 0xA7 with
	//  params+0x3A4 = 1, and zeroes the tilt angle speed;
	//  Decrease tail.
	static void State_4DC350(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		for (int w = 7; w <= 12; ++w)
			thread->CurrentLocalSlot(w) = 0;
		Vector4f zero(0.0f, 0.0f, 0.0f, 0.0f);
		VehicleOf(node)->SetFrontPointVelocity_4CF3C0(zero);
		VehicleOf(node)->SetRearPointVelocity_4CF430(zero);
		node->_86B4B0(0xA7);
		if (node->m_Parameters)
			node->m_Parameters[0x3A4 / sizeof(uint32_t)] = 1;
		VehicleOf(node)->SetTiltAngleSpeed_4CF360(0.0f);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A3 (@0x4DF400):
	//  journals 4/199 zeroing params+0x4C and setting
	//  params+0x470 = 3, scales args vec3 by 1/property-0x191,
	//  adds it to the linear velocity, then clamps the result
	//  through Helper_62BBD0 (20.0 falloff) under Common and
	//  writes it back as the linear velocity; Decrease tail.
	static void State_4DF400(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		const float* argF = (const float*)args;
		node->_86B4B0(4);
		params[0x4C / sizeof(uint32_t)] = 0;
		node->_86B4B0(199);
		params[0x470 / sizeof(uint32_t)] = 3;
		Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
		node->_86B4B0(0xF6);
		float inv = 0.0f;
		node->GetScriptEntityPropertyValue(0x191, (uint8_t*)&inv);
		inv = inv != 0.0f ? 1.0f / inv : 0.0f;
		float scaled[3] = {argF ? argF[0] * inv : 0.0f, argF ? argF[1] * inv : 0.0f,
		                   argF ? argF[2] * inv : 0.0f};
		Vector4f newVel(linVel.x + scaled[0], linVel.y + scaled[1], linVel.z + scaled[2], 0.0f);
		VehicleOf(node)->SetLinearVelocity_500C20(newVel);
		Vector4f linVel2 = VehicleOf(node)->GetLinearVelocity_4CEEF0();
		float buf[7] = {newVel.x, newVel.y, newVel.z, linVel2.x, linVel2.y, linVel2.z, 20.0f};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62BBD0(thread, buf);
		ScriptThread::CurrentScriptNode = node;
		Vector4f finalVel(buf[0], buf[1], buf[2], 0.0f);
		VehicleOf(node)->SetLinearVelocity_500C20(finalVel);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x4DE660):
	//  copies the parent params+0x54/+0x48/+0x40 words into
	//  params+0x4EC/+0x4F0/+0x4F4 (journals 0xDA/0xDB/0xDC),
	//  sends script -0x12 with {parent} when the parent mode
	//  is 1, resolves the "GameCamera" scene node, reads
	//  property 0x372 into params+0x440 (journal 0xC0), then
	//  seeds the roll accumulators (powf(0.1,2) x3, journal
	//  0x50/0x59) and averages them into params+0x1E0 with
	//  script 0x48/0xBE; Decrease tail.
	static void State_4DE660(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		Node* const parent = node->m_Parent;

		node->_86B4B0(0xDA);
		params[0x4EC / sizeof(uint32_t)] = parent ? ParamWord(parent, 0x54) : 0;
		node->_86B4B0(0xDB);
		params[0x4F0 / sizeof(uint32_t)] = parent ? ParamWord(parent, 0x48) : 0;
		node->_86B4B0(0xDC);
		params[0x4F4 / sizeof(uint32_t)] = parent ? ParamWord(parent, 0x40) : 0;

		if (parent && parent->m_Parameters &&
		    parent->m_Parameters[0x10 / sizeof(uint32_t)] == 1)
		{
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			Node* const target = cache254 ? ParamNode(cache254, 0x3C) : nullptr;
			int arg = (int)(uintptr_t)parent;
			SendScript_869E60(target, -0x12, &arg);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			Entity* scene = node->GetScene();
			int findArgs[2] = {0, (int)(uintptr_t)"GameCamera"};
			if (scene)
				((Node*)scene)->FindNode_Impl(findArgs);
		}
		{
			int prop372 = 0;
			node->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372);
			node->_86B4B0(0xC0);
			params[0x440 / sizeof(uint32_t)] = (uint32_t)prop372;
		}
		if (!thread->HasCallStackRef())
		{
			node->_86B4B0(0x50);
			params[0x198 / sizeof(uint32_t)] = 0;
			params[0x19C / sizeof(uint32_t)] = 0;
			params[0x1A0 / sizeof(uint32_t)] = 0;
			const float tiny = Helper_465E90(0.1f, 2.0f);
			*(float*)&thread->CurrentLocalSlot(46) = tiny;
			*(float*)&thread->CurrentLocalSlot(47) = tiny;
			*(float*)&thread->CurrentLocalSlot(48) = tiny;
			node->_86B4B0(0x59);
			const float lx = *(const float*)&thread->CurrentLocalSlot(46);
			const float ly = *(const float*)&thread->CurrentLocalSlot(47);
			const float lz = *(const float*)&thread->CurrentLocalSlot(48);
			pf(0x1E0) = lz + ly;
			pf(0x1E4) = lz + lx;
			pf(0x1E8) = lx + ly;
			float trigBuf[4] = {1.0f, 1.0f, 10.0f, 0.0f};
			node->TriggerScript(0x48, 0xBE, (const uint8_t*)trigBuf);
			if (!thread->HasCallStackRef())
			{
				node->_86B4B0(0x59);
				pf(0x1E0) *= 0.33333334f;
				pf(0x1E4) *= 0.33333334f;
				pf(0x1E8) *= 0.33333334f;
				NodeF(node, 0x3A0) = parent ? ParamWord(parent, 0x5C) : 0;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x4DB8A0):
	//  clears the unload-tagged node pairs at params+0x494,
	//  +0x90, +0x13C, +0x184, +0x230, +0x244, +0x2D8, +0x3D0
	//  (journals 0xD0/0x15/0x39/0x4B/0x66/0x68/0x85/0xB0,
	//  bailing to the Decrease tail on a saved ref), filters
	//  the params+0x1FC list (@62F310, journal 0x5E), zeroes
	//  the hint-node list entries 0..3 (op 11), and clears
	//  the +0x118 word on the node at +0x2D0.
	static void State_4DB8A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		auto clearPair = [&](int off, int journal) -> bool {
			uint32_t pair[2] = {0, params[off / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			ScriptThread::CurrentScriptNode = node;
			node->_86B4B0((uint32_t)journal);
			params[off / sizeof(uint32_t)] = pair[0];
			return thread->HasCallStackRef();
		};

		if (clearPair(0x494, 0xD0))
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (params[0x494 / sizeof(uint32_t)] == 0)
		{
			node->_86B4B0(0xCE);
			params[0x48C / sizeof(uint32_t)] = 0;
		}
		if (clearPair(0x90, 0x15) || clearPair(0x13C, 0x39) || clearPair(0x184, 0x4B) ||
		    clearPair(0x230, 0x66) || clearPair(0x244, 0x68) || clearPair(0x2D8, 0x85) ||
		    clearPair(0x3D0, 0xB0))
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			node->_86B4B0(0x5E);
			uint32_t pair[2] = {0, params[0x1FC / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			ScriptThread::CurrentScriptNode = node;
			node->_86B4B0(0x5E);
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (list65)
				list65->Delete((char*)&params[0x1FC / sizeof(uint32_t)]);
			params[0x1FC / sizeof(uint32_t)] = pair[0];
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			void* hintList = VehicleOf(node)->GetHintnodeList_4CF6D0();
			for (int i = 0; i < 4; ++i)
			{
				int buf[3] = {i, 0, (int)(uintptr_t)hintList};
				if (list65)
					list65->PerformOperation(11, buf);
			}
		}
		if (Node* const subNode = (Node*)(uintptr_t)NodeWordVal(node, 0x2D0))
			*(uint32_t*)((char*)subNode + 0x118) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x4DBC50):
	//  snaps the params+0x4EC node's orientation from
	//  properties 0x12/0x13, snapshots the parent world
	//  orient/pos into params+0x4AC..0x4E0 (journals
	//  0xD7/0xD6/0xD5/0xD4), stores the converted up vector
	//  into local word 2, sends script -5 with {node, 12,
	//  target} to the Cache+0x254 params+0x50 node, and when
	//  params+0x474 is set positions that node at
	//  {pos.x, params+0x480, pos.z}; Decrease tail.
	static void State_4DBC50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		Node* const parent = node->m_Parent;

		if (*(const unsigned char*)((const char*)node + 0x284) == 0)
		{
			Node* const snapNode = (Node*)(uintptr_t)params[0x4EC / sizeof(uint32_t)];
			float orientBuf[4] = {0.0f, 1.0f, 0.0f, 0.0f};
			if (snapNode)
			{
				int prop12 = 0;
				PollWord_869E80(snapNode, 0x12, &prop12);
				snapNode->SetOrient(*(Orientation*)orientBuf);
				int prop13 = 0;
				PollWord_869E80(snapNode, 0x13, &prop13);
				snapNode->SetOrient(*(Orientation*)orientBuf);
			}
		}
		if (params[0x494 / sizeof(uint32_t)] == 0)
		{
			node->_86B4B0(0xCE);
			params[0x48C / sizeof(uint32_t)] = 0;
		}
		if (parent && parent->m_Parameters &&
		    parent->m_Parameters[0x10 / sizeof(uint32_t)] == 1)
		{
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			Node* const target = cache254 ? ParamNode(cache254, 0x3C) : nullptr;
			int arg = (int)(uintptr_t)parent;
			SendScript_869E60(target, -0x12, &arg);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			if (parent)
				parent->GetWorldOrient((int*)wo);
			node->_86B4B0(0xD7);
			pf(0x4D4) = wo[0];
			pf(0x4D8) = wo[1];
			pf(0x4DC) = wo[2];
			pf(0x4E0) = wo[3];
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0xD6);
		pf(0x4C4) = pf(0x4D4);
		pf(0x4C8) = pf(0x4D8);
		pf(0x4CC) = pf(0x4DC);
		pf(0x4D0) = pf(0x4E0);
		{
			Vector4f wp;
			if (parent)
				parent->GetWorldPos(wp);
			node->_86B4B0(0xD5);
			pf(0x4B8) = wp.x;
			pf(0x4BC) = wp.y;
			pf(0x4C0) = wp.z;
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0xD4);
		pf(0x4AC) = pf(0x4B8);
		pf(0x4B0) = pf(0x4BC);
		pf(0x4B4) = pf(0x4C0);
		{
			float convBuf[4] = {0.0f, 1.0f, 0.0f, 0.0f};
			node->ConvertDirectionToWorldSpace((int*)convBuf);
			thread->CurrentLocalSlot(2) = *(int*)&convBuf[0];
			thread->CurrentLocalSlot(3) = *(int*)&convBuf[1];
			thread->CurrentLocalSlot(4) = *(int*)&convBuf[2];
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0xD8);
		params[0x4E4 / sizeof(uint32_t)] = 0;
		{
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			Node* const target = cache254 ? ParamNode(cache254, 0x50) : nullptr;
			uint32_t sendBuf[3] = {(uint32_t)(uintptr_t)node, 12u,
			                       (uint32_t)(uintptr_t)target};
			SendScript_869E60(target, -5, sendBuf);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (params[0x474 / sizeof(uint32_t)] != 0)
		{
			Node* const snapNode = (Node*)(uintptr_t)params[0x474 / sizeof(uint32_t)];
			if (snapNode)
			{
				Vector4f posA;
				snapNode->GetPos(posA);
				Vector4f posB;
				snapNode->GetPos(posB);
				Vector4f newPos(posA.x, pf(0x480), posB.z, 0.0f);
				snapNode->SetPos(newPos);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xC0 (@0x4DEB50):
	//  iterates the params+0xF0 list (type 369), converting
	//  each element direction to world space, firing script
	//  0xD7 with the element words on the current node, then
	//  sends script -4 with {node, 1, 0.2} to the Cache+0x254
	//  params+0x50 node and clears params+0x514 with the
	//  -0x14 send to the parent params+0x4C node; Decrease tail.
	static void State_4DEB50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		DataType* const type369 = (DataType*)GlobalScriptsArray[369];
		const int scale369 = ListElemScale(type369);
		const uint32_t listHandle = params[0xF0 / sizeof(uint32_t)];
		int& counter = thread->CurrentLocalSlot(13);
		int& count = thread->CurrentLocalSlot(49);
		node->_86B4B0(0x2D);
		count = ListCountOf(listHandle, type369);
		counter = 0;
		Node* const parent = node->m_Parent;
		if ((unsigned)(count - 1) < 0x80000000u)
		{
			do
			{
				node->_86B4B0(0x2D);
				const uint32_t elemWord = ListElemWord(listHandle, type369, counter);
				const Node* elemNode = (const Node*)(uintptr_t)elemWord;
				float vec[3] = {0.0f, 0.0f, 0.0f};
				if (elemNode && elemWord >= 0x1000000)
				{
					vec[0] = *(const float*)(uintptr_t)(elemWord + 0x14);
					vec[1] = *(const float*)(uintptr_t)(elemWord + 0x18);
					vec[2] = *(const float*)(uintptr_t)(elemWord + 0x1C);
				}
				node->_86B4B0(0x2D);
				if (elemWord == ParamWord(CommonScriptNode, 0x84) &&
				    params[0x3D0 / sizeof(uint32_t)] != 0 &&
				    !(parent && parent->m_Parameters &&
				      parent->m_Parameters[0x10 / sizeof(uint32_t)] == 0xE))
				{
					float conv[4] = {vec[0], vec[1], vec[2], 0.0f};
					node->ConvertDirectionToWorldSpace((int*)conv);
					vec[0] += conv[0];
					vec[1] += conv[1];
					vec[2] += conv[2];
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
				node->_86B4B0(0x2D);
				node->_86B4B0(0x2D);
				uint32_t trigBuf[11] = {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};
				auto elemWordAt = [&](int off) -> uint32_t {
					return elemWord >= 0x1000000
						? *(const uint32_t*)(uintptr_t)(elemWord + off) : 0u;
				};
				node->_86B4B0(0x2D);
				trigBuf[0] = elemWordAt(4);
				node->_86B4B0(0x2D);
				trigBuf[1] = elemWordAt(8);
				node->_86B4B0(0x2D);
				trigBuf[2] = elemWordAt(0xC);
				node->_86B4B0(0x2D);
				trigBuf[3] = elemWordAt(0x10);
				trigBuf[4] = *(const uint32_t*)&vec[0];
				trigBuf[5] = *(const uint32_t*)&vec[1];
				trigBuf[6] = *(const uint32_t*)&vec[2];
				node->_86B4B0(0x2D);
				trigBuf[7] = elemWordAt(0x20);
				trigBuf[8] = elemWordAt(0x24);
				trigBuf[9] = elemWordAt(0x28);
				trigBuf[10] = elemWordAt(0x2C);
				node->TriggerGlobalScript(0xD7, trigBuf);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				counter += 1;
			} while (counter <= count - 1);
		}
		{
			Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
			Node* const target = cache254 ? ParamNode(cache254, 0x50) : nullptr;
			float sendBuf[3];
			const uint32_t nodeBits = (uint32_t)(uintptr_t)node;
			const uint32_t oneBits = 1u;
			sendBuf[0] = *(const float*)&nodeBits;
			sendBuf[1] = *(const float*)&oneBits;
			sendBuf[2] = 0.2f;
			SendScript_869E60(target, -4, sendBuf);
		}
		if (!thread->HasCallStackRef() && (int)params[0x514 / sizeof(uint32_t)] != 0)
		{
			node->_86B4B0(0xE2);
			params[0x514 / sizeof(uint32_t)] = 0;
			Node* const target2 = parent ? ParamNode(parent, 0x4C) : nullptr;
			uint32_t zero = 0;
			SendScript_869E60(target2, -0x14, &zero);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x187 (@0x4DC050):
	//  resolves the Common params+0xD4 node against the
	//  parent, counts its contacts, and when a contact node
	//  matches the Common params+0x84 node fires script 0xD7
	//  on that contact with {10000.0, parent, parent, 0,
	//  zeroVec, contactPos, index, 1}; Decrease tail.
	static void State_4DC050(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const parent = node->m_Parent;
		if (!parent)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		int resolveBuf[2] = {(int)ParamWord(CommonScriptNode, 0xD4), 0};
		parent->ResolveObject(resolveBuf);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		int countBuf[1] = {0};
		parent->Contacts(countBuf);
		if (countBuf[0] <= 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		parent->Contacts(countBuf);
		thread->CurrentLocalSlot(5) = countBuf[0];
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->CurrentLocalSlot(6) = 0;
		Node* foundNode = nullptr;
		int foundIndex = -1;
		while (thread->CurrentLocalSlot(6) <= thread->CurrentLocalSlot(5) - 1)
		{
			int idxBuf[2] = {thread->CurrentLocalSlot(6), 0};
			parent->GetContactNode(idxBuf);
			if ((uint32_t)idxBuf[0] == ParamWord(CommonScriptNode, 0x84))
			{
				foundNode = (Node*)(uintptr_t)(uint32_t)idxBuf[0];
				foundIndex = thread->CurrentLocalSlot(6);
				break;
			}
			thread->CurrentLocalSlot(6) += 1;
			if (thread->CurrentLocalSlot(6) > thread->CurrentLocalSlot(5) - 1)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (!foundNode)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			int idxBuf[2] = {foundIndex, 0};
			parent->GetContactNode(idxBuf);
			Vector4f zeroVec;
			tBuiltin->GetZeroVector(zeroVec);
			Vector4f contactPos;
			foundNode->GetWorldPos(contactPos);
			uint32_t trigBuf[11];
			const float bigFloat = 10000.0f;
			trigBuf[0] = *(const uint32_t*)&bigFloat;
			trigBuf[1] = (uint32_t)(uintptr_t)parent;
			trigBuf[2] = (uint32_t)(uintptr_t)parent;
			trigBuf[3] = 0;
			trigBuf[4] = *(const uint32_t*)&zeroVec.x;
			trigBuf[5] = *(const uint32_t*)&zeroVec.y;
			trigBuf[6] = *(const uint32_t*)&zeroVec.z;
			trigBuf[7] = *(const uint32_t*)&contactPos.x;
			trigBuf[8] = (uint32_t)foundIndex;
			trigBuf[9] = *(const uint32_t*)&contactPos.y;
			trigBuf[10] = 1;
			foundNode->TriggerGlobalScript(0xD7, trigBuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x4DC5F0):
	//  mode switch on args[0]: mode 0xC sends scripts
	//  -8/-9/-10 to the Common params+0x84 node, fires script
	//  0x1C9 with the Cache params+0x2E0 word, stores the
	//  converted orientation quat (Helper_4659A0/465AA0 of an
	//  epsilon-snapped angle) into local words 17..20 and
	//  fires script 0x1CA with it (or the 0x1C8 reset path);
	//  mode 1 iterates the params+0x1FC hint list calling
	//  IgnoreNode (@88F450/@88F4D0) on the parent, the
	//  params+0x3D0 node and each element, then clears the
	//  list (op 3); Decrease tail.
	static void State_4DC5F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		auto pw = [&](int off) -> uint32_t& { return params[off / sizeof(uint32_t)]; };
		const uint32_t* argWords = (const uint32_t*)args;
		const int mode = argWords ? (int)argWords[0] : 0;
		Node* const parent = node->m_Parent;

		if (mode == 0xC)
		{
			thread->CurrentLocalSlot(15) = (int)(uintptr_t)parent;
			Node* const common84 = ParamNode(CommonScriptNode, 0x84);
			int slotVal = 0;
			if (common84 && common84->m_Parameters)
			{
				Node* const stageNode = ParamNode(common84, 0x48);
				if (stageNode && stageNode->m_Parameters)
					slotVal = (int)stageNode->m_Parameters[0x6C / sizeof(uint32_t)];
			}
			thread->CurrentLocalSlot(16) = slotVal;
			if (slotVal != 0x12 && slotVal != 0x14)
				thread->CurrentLocalSlot(15) = (int)(uintptr_t)common84;

			float sendBuf[16] = {0.0f};
			void* sendTarget = nullptr;
			if ((int)pw(0x518) == 0)
			{
				sendBuf[5] = 0.0f;
				sendBuf[6] = 0.2f;
				sendBuf[7] = 2.0f;
				sendBuf[4] = *(const float*)&thread->CurrentLocalSlot(15);
				sendTarget = sendBuf + 4;
				SendScript_869E60(common84, -8, sendTarget);
			}
			else
			{
				sendBuf[12] = *(const float*)&thread->CurrentLocalSlot(15);
				sendTarget = sendBuf + 12;
				SendScript_869E60(common84, -9, sendTarget);
			}
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			SendScript_869E60(common84, -10, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if ((int)pw(0x504) == 0)
			{
				int prop2 = 0;
				PollWord_869E80(node, 2, &prop2);
				uint32_t trigBuf[5];
				trigBuf[0] = (uint32_t)prop2;
				const float f4 = 4.0f;
				trigBuf[1] = *(const uint32_t*)&f4;
				trigBuf[2] = ParamWord(CacheScriptNode, 0x2E0);
				trigBuf[3] = 1;
				trigBuf[4] = 1;
				node->TriggerGlobalScript(0x1C9, trigBuf);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				node->_86B4B0(0xD8);
				pw(0x4E4) = 0;
				float orientBuf[4] = {0.0f, 0.0f, 0.0f, 0.0f};
				node->GetOrient(*(Orientation*)orientBuf);
				float q[4] = {pf(0x4D4), pf(0x4D8), pf(0x4DC), pf(0x4E0)};
				const float ang = -1.5707963f;
				float cs = Helper_4659A0(ang);
				float sn = Helper_465AA0(ang);
				if (fabsf(cs) < 1.1920929e-07f)
					cs = 0.0f;
				if (fabsf(sn) < 1.1920929e-07f)
					sn = 0.0f;
				float spin[4] = {sn, 0.0f, 0.0f, cs};
				float out[4];
				QuatMul(spin, q, out);
				thread->CurrentLocalSlot(17) = *(int*)&out[0];
				thread->CurrentLocalSlot(18) = *(int*)&out[1];
				thread->CurrentLocalSlot(19) = *(int*)&out[2];
				thread->CurrentLocalSlot(20) = *(int*)&out[3];
				float trigCA[8] = {pf(0x4B8), pf(0x4BC), pf(0x4C0), out[0], out[1], out[2], out[3], 0.0f};
				node->TriggerGlobalScript(0x1CA, trigCA);
			}
			else
			{
				node->_86B4B0(0xDE);
				pw(0x504) = 0;
				node->_86B4B0(0xD8);
				pw(0x4E4) = 0;
				node->TriggerGlobalScript(0x1C8, nullptr);
			}
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (mode == 1)
		{
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			const uint32_t listHandle = pw(0x1FC);
			const int count = ListCountOf(listHandle, list65);
			thread->CurrentLocalSlot(23) = -1;
			node->_86B4B0(0x5E);
			thread->CurrentLocalSlot(23) += 1;
			while (thread->CurrentLocalSlot(23) < count)
			{
				const uint32_t elem = ListElemWord(listHandle, list65, thread->CurrentLocalSlot(23));
				thread->CurrentLocalSlot(21) = (int)elem;
				thread->CurrentLocalSlot(22) = 1;
				if (parent)
				{
					int arg = (int)elem;
					parent->RemoveIgnoreNode(&arg);
				}
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				if (parent && parent->m_Parameters &&
				    parent->m_Parameters[0x10 / sizeof(uint32_t)] == 0xC &&
				    pw(0x3D0) != 0)
				{
					int arg = (int)pw(0x3D0);
					parent->RemoveIgnoreNode(&arg);
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
				{
					int arg = thread->CurrentLocalSlot(21);
					if (parent)
						parent->RemoveIgnoreNode(&arg);
				}
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				node->_86B4B0(0x5E);
				thread->CurrentLocalSlot(23) += 1;
			}
			node->_86B4B0(0x5E);
			uint32_t listWord = pw(0x1FC);
			if (list65)
			{
				int* pp[1] = {(int*)&listWord};
				list65->PerformOperation(3, pp);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E5 (@0x4ED260):
	//  teleport: offsets the parent by property 0xA on the
	//  parent's params+0x20 node, copies the world pos/orient
	//  onto the parent vehicle, runs the ignore-pair toggle,
	//  zeroes the angular/linear velocities, fires script
	//  0x1D1 and reinstalls Handler_4EC2A0; Decrease tail.
	static void State_4ED260(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto pw = [&](int off) -> uint32_t& { return params[off / sizeof(uint32_t)]; };
		const uint32_t* argWords = (const uint32_t*)args;
		if (!argWords || argWords[0] == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const parent = node->m_Parent;
		if (!parent)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		float& locX = *(float*)&thread->CurrentLocalSlot(1);
		float& locY = *(float*)&thread->CurrentLocalSlot(2);
		float& locZ = *(float*)&thread->CurrentLocalSlot(3);
		locX = 0.0f;
		locY = 0.0f;
		locZ = 0.0f;
		if (parent->m_Parameters && parent->m_Parameters[0x20 / sizeof(uint32_t)] != 0)
		{
			Node* const p20 = ParamNode(parent, 0x20);
			float polled[3] = {0.0f, 0.0f, 0.0f};
			PollWord_869E80(p20, 10, (int*)polled);
			locX = polled[0];
			locY = polled[1];
			locZ = polled[2];
		}
		Vector4f parentPos;
		parent->GetWorldPos(parentPos);
		Vector4f sum(parentPos.x + locX, parentPos.y + locY, parentPos.z + locZ, 0.0f);
		parent->SetWorldPos((int*)&sum);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			parent->GetWorldOrient((int*)wo);
			parent->SetWorldOrient(*(Orientation*)wo);
		}
		if (!thread->HasCallStackRef())
		{
			if (parent->m_Parameters && parent->m_Parameters[0x20 / sizeof(uint32_t)] != 0)
			{
				Node* const p20 = ParamNode(parent, 0x20);
				Vector4f wp;
				if (p20)
					p20->GetWorldPos(wp);
				parent->SetWorldPos((int*)&wp);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				int poll5 = 0;
				PollWord_869E80(parent, 5, &poll5);
				if (poll5 != 0)
				{
					PollWord_869E80(parent, 5, &poll5);
					Node* const pollNode = (Node*)(uintptr_t)(uint32_t)poll5;
					Vector4f wp2;
					if (pollNode)
						pollNode->GetWorldPos(wp2);
					parent->SetWorldPos((int*)&wp2);
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
			}
			Node* const cache258 = ParamNode(CacheScriptNode, 0x258);
			if (cache258 && cache258->m_Parameters &&
			    cache258->m_Parameters[0x24 / sizeof(uint32_t)] == (uint32_t)(uintptr_t)parent)
			{
				Node* const common84 = ParamNode(CommonScriptNode, 0x84);
				int one = 1;
				SendScript_869E60(common84, -9, &one);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
				if (target)
				{
					target->_86B4B0(0x15);
					if (target->m_Parameters)
						target->m_Parameters[0x78 / sizeof(uint32_t)] = 1;
					SendScript_869E60(target, -11, nullptr);
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
				{
					int arg = (int)(uintptr_t)common84;
					parent->RemoveIgnoreNode(&arg);
					if (!thread->HasCallStackRef())
					{
						parent->IgnoreNode(&arg);
						if (!thread->HasCallStackRef())
						{
							int arg2 = (int)(uintptr_t)parent;
							common84->RemoveIgnoreNode(&arg2);
							if (!thread->HasCallStackRef())
							{
								common84->IgnoreNode(&arg2);
								if (!thread->HasCallStackRef())
								{
									//  continue below
								}
							}
						}
					}
				}
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			Vector4f wp;
			parent->GetWorldPos(wp);
			VehicleOf(parent)->SetPositionT_4CF040(wp);
			if (!thread->HasCallStackRef())
			{
				float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
				parent->GetWorldOrient((int*)wo);
				VehicleOf(parent)->SetOrientationT_4CEFD0(*(Orientation*)wo);
				if (!thread->HasCallStackRef())
				{
					node->_86B4B0(199);
					pw(0x470) = 0;
					Vector4f zeroVec;
					tBuiltin->GetZeroVector(zeroVec);
					VehicleOf(parent)->SetAngularVelocity_932560(zeroVec);
					Vector4f zeroVec2;
					tBuiltin->GetZeroVector(zeroVec2);
					VehicleOf(parent)->SetLinearVelocity_500C20(zeroVec2);
					node->TriggerGlobalScript(0x1D1, nullptr);
					if (!thread->HasCallStackRef())
						thread->StoreMethodInformation(&Handler_4EC2A0, -1, &Handler_4EC2A0,
						                               node, (Scriptbaked*)GlobalScriptsArray[245]);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1CA (@0x4ED920):
	//  teleport by explicit args pos/orient (args[0..2] pos,
	//  args[3..6] orient) onto the parent, runs the ignore-pair
	//  toggle, zeroes the velocities, then iterates the
	//  parent contacts disabling those with property 5 under
	//  Common (Helper_62E140), fires script 0x1D1 and
	//  reinstalls Handler_4EC2A0; Decrease tail.
	static void State_4ED920(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto pw = [&](int off) -> uint32_t& { return params[off / sizeof(uint32_t)]; };
		const uint32_t* argWords = (const uint32_t*)args;
		Node* const parent = node->m_Parent;
		if (!parent || !argWords)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			float posBuf[4] = {*(const float*)&argWords[0], *(const float*)&argWords[1],
			                   *(const float*)&argWords[2], 0.0f};
			parent->SetWorldPos((int*)posBuf);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			float orientBuf[4] = {*(const float*)&argWords[3], *(const float*)&argWords[4],
			                      *(const float*)&argWords[5], *(const float*)&argWords[6]};
			parent->SetWorldOrient(*(Orientation*)orientBuf);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (parent->m_Parameters && parent->m_Parameters[0x20 / sizeof(uint32_t)] != 0)
		{
			Node* const p20 = ParamNode(parent, 0x20);
			Vector4f wp;
			if (p20)
				p20->GetWorldPos(wp);
			parent->SetWorldPos((int*)&wp);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		Node* const cache258 = ParamNode(CacheScriptNode, 0x258);
		if (cache258 && cache258->m_Parameters &&
		    cache258->m_Parameters[0x24 / sizeof(uint32_t)] == (uint32_t)(uintptr_t)parent)
		{
			Node* const common84 = ParamNode(CommonScriptNode, 0x84);
			int one = 1;
			SendScript_869E60(common84, -9, &one);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			{
				int arg = (int)(uintptr_t)common84;
				parent->RemoveIgnoreNode(&arg);
				if (!thread->HasCallStackRef())
				{
					parent->IgnoreNode(&arg);
					if (!thread->HasCallStackRef())
					{
						int arg2 = (int)(uintptr_t)parent;
						common84->RemoveIgnoreNode(&arg2);
						if (!thread->HasCallStackRef())
							common84->IgnoreNode(&arg2);
					}
				}
			}
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			Vector4f wp;
			parent->GetWorldPos(wp);
			VehicleOf(parent)->SetPositionT_4CF040(wp);
		}
		if (!thread->HasCallStackRef())
		{
			float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			parent->GetWorldOrient((int*)wo);
			VehicleOf(parent)->SetOrientationT_4CEFD0(*(Orientation*)wo);
			if (!thread->HasCallStackRef())
			{
				node->_86B4B0(199);
				pw(0x470) = 0;
				Vector4f zeroVec;
				tBuiltin->GetZeroVector(zeroVec);
				VehicleOf(parent)->SetAngularVelocity_932560(zeroVec);
				Vector4f zeroVec2;
				tBuiltin->GetZeroVector(zeroVec2);
				VehicleOf(parent)->SetLinearVelocity_500C20(zeroVec2);
				{
					int resolveBuf[2] = {(int)ParamWord(CommonScriptNode, 0xBC), 0};
					parent->ResolveObject(resolveBuf);
				}
				if (!thread->HasCallStackRef())
				{
					int& idx = thread->CurrentLocalSlot(4);
					idx = 0;
					int countBuf[1] = {0};
					parent->Contacts(countBuf);
					while (idx <= countBuf[0] - 1)
					{
						int contactBuf[2] = {idx, 0};
						parent->GetContactNode(contactBuf);
						Node* const contact = (Node*)(uintptr_t)(uint32_t)contactBuf[0];
						int hasArgs[2] = {0, (int)ParamWord(CacheScriptNode, 0x1B4)};
						if (contact)
							contact->HasPropertyId(hasArgs);
						if (hasArgs[0] != 0)
						{
							int contactBuf2[2] = {idx, 0};
							parent->GetContactNode(contactBuf2);
							Node* const contact2 = (Node*)(uintptr_t)(uint32_t)contactBuf2[0];
							int poll5 = 0;
							PollWord_869E80(contact2, 5, &poll5);
							if (poll5 != 0)
							{
								int disableSlot = 0;
								bool haveDisable = false;
								int cbuf3[2] = {idx, 0};
								parent->GetContactNode(cbuf3);
								Node* const contact3 = (Node*)(uintptr_t)(uint32_t)cbuf3[0];
								int hasArgs2[2] = {0, (int)ParamWord(CacheScriptNode, 0x1B4)};
								int pollLocal = 0;
								PollWord_869E80(contact3, 5, &pollLocal);
								if (contact3)
									contact3->HasPropertyId(hasArgs2);
								if (hasArgs2[0] == 0)
								{
									int cbuf4[2] = {idx, 0};
									parent->GetContactNode(cbuf4);
									Node* const contact4 = (Node*)(uintptr_t)(uint32_t)cbuf4[0];
									int poll4 = 0;
									PollWord_869E80(contact4, 5, &poll4);
									disableSlot = poll4;
									haveDisable = true;
								}
								else
								{
									int cbuf5[2] = {idx, 0};
									parent->GetContactNode(cbuf5);
									Node* const contact5 = (Node*)(uintptr_t)(uint32_t)cbuf5[0];
									int pollA = 0, pollB = 0;
									PollWord_869E80(contact5, 5, &pollA);
									PollWord_869E80(contact5, 5, &pollB);
									if (pollB == 0)
									{
										int cbuf6[2] = {idx, 0};
										parent->GetContactNode(cbuf6);
										Node* const contact6 = (Node*)(uintptr_t)(uint32_t)cbuf6[0];
										int poll6 = 0;
										PollWord_869E80(contact6, 5, &poll6);
										disableSlot = poll6;
									}
									else
									{
										disableSlot = pollB;
									}
									haveDisable = true;
								}
								if (haveDisable && disableSlot != 0)
								{
									ScriptThread::CurrentScriptNode = CommonScriptNode;
									Helper_62E140(thread, &disableSlot);
									ScriptThread::CurrentScriptNode = node;
									if (thread->HasCallStackRef())
									{
										thread->DecreaseStateMessageCount();
										return;
									}
								}
							}
						}
						idx += 1;
						parent->Contacts(countBuf);
					}
					if (!thread->HasCallStackRef())
					{
						node->TriggerGlobalScript(0x1D1, nullptr);
						if (!thread->HasCallStackRef())
							thread->StoreMethodInformation(&Handler_4EC2A0, -1, &Handler_4EC2A0,
							                               node, (Scriptbaked*)GlobalScriptsArray[245]);
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1AE (@0x4DCC50):
	//  clears flag bits (Helper_62E1B0 mask 4, then
	//  Helper_62E110) on the params+0x190 list elements at
	//  indices 0x10/0x14/0x18/0x6C..0x84 under Common (journal
	//  0x4E each), then iterates the Common wheel count
	//  disabling elements whose property-0x2AF list entry is
	//  present (Helper_62E140/110 by the type-216 index test);
	//  Decrease tail.
	static void State_4DCC50(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		const uint32_t argList = args ? *(const uint32_t*)args : 0;
		const int indices[10] = {0x10, 0x14, 0x18, 0x6C, 0x70, 0x74, 0x78, 0x7C, 0x80, 0x84};

		for (int k = 0; k < 10; ++k)
		{
			node->_86B4B0(0x4E);
			uint32_t pair[2] = {ListElemWord(params[0x190 / sizeof(uint32_t)], list65, indices[k]), 4u};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair);
			ScriptThread::CurrentScriptNode = node;
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		for (int k = 0; k < 10; ++k)
		{
			node->_86B4B0(0x4E);
			int slot = (int)ListElemWord(params[0x190 / sizeof(uint32_t)], list65, indices[k]);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
			ScriptThread::CurrentScriptNode = node;
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		int& counter = thread->CurrentLocalSlot(13);
		counter = 0;
		const int count = (int)ParamWord(CommonScriptNode, 0x1B0);
		Node* const parent = node->m_Parent;
		while (counter <= count - 1)
		{
			node->_86B4B0(0x4E);
			const uint32_t elem = ListElemWord(params[0x190 / sizeof(uint32_t)], list65, counter);
			thread->CurrentLocalSlot(24) = (int)elem;
			if (elem != 0 && parent && parent->m_Parameters &&
			    parent->m_Parameters[0x20 / sizeof(uint32_t)] != 0)
			{
				Node* const cache3ecNode = ParamNode(CacheScriptNode, 0x3EC);
				node->_86B4B0(0xDB);
				int prop2AF = 0;
				node->GetScriptEntityPropertyValue(0x2AF, (uint8_t*)&prop2AF);
				if (cache3ecNode && ListElemWord((uint32_t)(uintptr_t)cache3ecNode, list65, prop2AF) != 0)
				{
					int poll10 = 0;
					PollWord_869E80(cache3ecNode, 0x10, &poll10);
					node->_86B4B0(0x10);
					node->_86B4B0(0xDB);
					int prop2AF2 = 0;
					node->GetScriptEntityPropertyValue(0x2AF, (uint8_t*)&prop2AF2);
					int poll2B = 0;
					PollWord_869E80((Node*)(uintptr_t)elem, 0x2B, &poll2B);
					node->_86B4B0(0x2B);
					const uint32_t elem216 = ListElemWord((uint32_t)poll2B, type216, counter);
					int resIdx = -1;
					int* pp[3] = {&resIdx, (int*)&elem216, &poll10};
					if (type216)
						type216->PerformOperation(7, pp);
					int disableSlot = (int)elem;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					if (resIdx == -1)
					{
						if (ListElemWord(argList, type334, counter) == 0)
							Helper_62E140(thread, &disableSlot);
						else
							Helper_62E110(thread, &disableSlot);
					}
					else
					{
						Helper_62E140(thread, &disableSlot);
					}
					ScriptThread::CurrentScriptNode = node;
					if (thread->HasCallStackRef())
						break;
				}
			}
			counter += 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x12C (@0x4DD4D0):
	//  picks the Cache+0x598 list entry by the parent mode
	//  (params+0x10) and texture set (parent byte +0x64),
	//  adjusts the collision flags on the params+0x158/15C/
	//  160 nodes, triggers scripts 0x49/0xFB or 0xF7 on the
	//  params+0x148/0x14C nodes, and sends script -0xF/-0x10
	//  with the chosen entry; Decrease tail.
	static void State_4DD4D0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		Node* const parent = node->m_Parent;
		const int parentMode = parent ? (int)ParamWord(parent, 0x10) : 0;
		const int texSet = parent ? (int)*(const signed char*)((const char*)parent + 0x64) : 0;
		auto localB = [&](int byteOff) -> int& {
			return thread->CurrentLocalSlot(byteOff / 4);
		};
		localB(0x8C) = parentMode;
		localB(0x90) = texSet;
		localB(0x94) = 0;
		localB(0x98) = (parentMode == 0x12 && texSet == 1) ? 1 : 0;
		localB(0x9C) = (parentMode == 10 && texSet == 3) ? 1 : 0;
		localB(0xA0) = (parentMode == 10 && texSet == 4) ? 1 : 0;
		localB(0xA4) = (parentMode == 0 && texSet == 7) ? 1 : 0;
		localB(0xA8) = (parentMode == 0xE && texSet == 7) ? 1 : 0;

		auto flagAdjust = [&](uint32_t nodeWord, int delta) {
			Node* const target = (Node*)(uintptr_t)nodeWord;
			if (!target)
				return;
			const uint32_t flags = target->m_Flags.m_Flags;
			if (delta < 0 && (flags & 1u))
				target->SetFlags((int)((flags & 0xFFF) - 1));
			else if (delta > 0 && !(flags & 1u))
				target->SetFlags((int)((flags & 0xFFF) + 1));
		};
		auto resetPose = [&]() {
			Vector4f pos;
			node->GetPos(pos);
			node->SetPos(Vector4f(pos.x, pos.y, pos.z, 0.0f));
			Orientation o;
			node->GetOrient(o);
			node->SetOrient(o);
		};
		const uint32_t cache598 = ParamWord(CacheScriptNode, 0x598);

		if (localB(0x98) || localB(0x9C) || localB(0xA0) || localB(0xA4) || localB(0xA8))
		{
			localB(0xAC) = 0x80;
			if (localB(0xA0))
			{
				localB(0xAC) = 0x7E;
				flagAdjust(params[0x160 / sizeof(uint32_t)], -1);
				resetPose();
				node->_86B4B0(0x146);
				localB(0x94) = (int)ListElemWord(cache598, list65, 1);
			}
			if (localB(0x98) || localB(0x9C) || localB(0xA4))
			{
				flagAdjust(params[0x158 / sizeof(uint32_t)], -1);
				resetPose();
				node->_86B4B0(0x146);
				localB(0x94) = (int)ListElemWord(cache598, list65, 0);
			}
			if (localB(0xA8))
			{
				node->_86B4B0(0x146);
				localB(0x94) = (int)ListElemWord(cache598, list65, 2);
			}
			const bool argSet = args && *(const uint32_t*)args != 0;
			if ((int)params[0x150 / sizeof(uint32_t)] != 0 || argSet)
			{
				if (!localB(0xA8))
				{
					node->_86B4B0(0xDC);
					if (Node* const n148 = (Node*)(uintptr_t)params[0x148 / sizeof(uint32_t)])
					{
						int arg = (int)(uintptr_t)n148;
						n148->TriggerScript(0x49, 0xFB, (const uint8_t*)&arg);
					}
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
					node->_86B4B0(0xDC);
					if (Node* const n14c = (Node*)(uintptr_t)params[0x14C / sizeof(uint32_t)])
					{
						int arg = (int)(uintptr_t)n14c;
						n14c->TriggerScript(0x49, 0xFB, (const uint8_t*)&arg);
					}
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
					flagAdjust(params[0x158 / sizeof(uint32_t)], +1);
					flagAdjust(params[0x15C / sizeof(uint32_t)], +1);
					flagAdjust(params[0x160 / sizeof(uint32_t)], +1);
				}
				bool proceed = localB(0x94) == 0;
				if (!proceed)
				{
					Node* const c4cNode = parent ? ParamNode(parent, 0x4C) : nullptr;
					Node* const grandchild = c4cNode ? ParamNode(c4cNode, 0x18) : nullptr;
					if (!grandchild || (int)ParamWord(grandchild, 0x18) != 1)
						proceed = true;
					else
					{
						uint32_t bufWord = (uint32_t)localB(0x94);
						SendScript_869E60((Node*)(uintptr_t)bufWord, -0x10, &bufWord);
						proceed = !thread->HasCallStackRef();
					}
				}
				if (proceed)
				{
					node->_86B4B0(0x3E);
					params[0x150 / sizeof(uint32_t)] = 0;
				}
				thread->DecreaseStateMessageCount();
				return;
			}
			if (!localB(0xA8))
			{
				node->_86B4B0(0xDC);
				if (Node* const n148 = (Node*)(uintptr_t)params[0x148 / sizeof(uint32_t)])
				{
					int arg = (int)(uintptr_t)n148;
					n148->TriggerGlobalScript(0xF7, &arg);
				}
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				node->_86B4B0(0xDC);
				if (Node* const n14c = (Node*)(uintptr_t)params[0x14C / sizeof(uint32_t)])
				{
					int arg = (int)(uintptr_t)n14c;
					n14c->TriggerGlobalScript(0xF7, &arg);
				}
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				flagAdjust(params[0x15C / sizeof(uint32_t)], -1);
				Vector4f pos;
				node->GetPos(pos);
				node->SetPos(Vector4f(pos.x, pos.y, pos.z, 0.0f));
			}
			{
				uint32_t sendBuf[2] = {(uint32_t)localB(0x94), (uint32_t)(uintptr_t)node};
				SendScript_869E60((Node*)(uintptr_t)sendBuf[0], -0xF, sendBuf);
			}
			if (!thread->HasCallStackRef())
			{
				node->_86B4B0(0x3E);
				params[0x150 / sizeof(uint32_t)] = 1;
			}
			thread->DecreaseStateMessageCount();
			return;
		}

		if (args && *(const uint32_t*)args != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		int elemIdx = 3;
		switch (parentMode)
		{
		case 0: elemIdx = 4; break;
		case 2: elemIdx = 5; break;
		case 4: elemIdx = 6; break;
		case 8: elemIdx = 7; break;
		case 9: elemIdx = 8; break;
		case 0xB: elemIdx = 10; break;
		case 0xC: elemIdx = 11; break;
		case 0xE: elemIdx = 12; break;
		case 0x11: elemIdx = 13; break;
		case 0x12: elemIdx = 14; break;
		case 0x13: elemIdx = 15; break;
		case 0x15: elemIdx = 16; break;
		case 0x19: elemIdx = 17; break;
		case 0x1A: elemIdx = 18; break;
		case 0x1B: elemIdx = 19; break;
		case 0x1E: elemIdx = 20; break;
		default: elemIdx = 3; break;
		}
		node->_86B4B0(0x146);
		localB(0x94) = (int)ListElemWord(cache598, list65, elemIdx);
		{
			uint32_t sendBuf[2] = {(uint32_t)localB(0x94), (uint32_t)(uintptr_t)node};
			SendScript_869E60((Node*)(uintptr_t)sendBuf[0], -0xF, sendBuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1C8 (@0x4DDE70):
	//  when the slip accumulator exceeds the threshold,
	//  resets the drive params, sends script -8 to the
	//  Cache+0x260 node, teleports the parent to the stored
	//  position/orientation, runs Helper_4D8420, zeroes the
	//  point velocities, resolves the parent contacts and
	//  disables the contacting nodes with property 5 under
	//  Common; Decrease tail.
	static void State_4DDE70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		auto pw = [&](int off) -> uint32_t& { return params[off / sizeof(uint32_t)]; };
		int& local44 = thread->CurrentLocalSlot(44);
		local44 = 0;
		Node* const cache290 = ParamNode(CacheScriptNode, 0x290);
		const float threshold = cache290 ? *(const float*)&cache290->m_Parameters[0x5C / sizeof(uint32_t)]
		                                 : 0.0f;
		if (!(threshold <= pf(0xCC) && pf(0xCC) != threshold) && local44 == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0x23);
		params[0xC8 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x24);
		pf(0xCC) = 0.0f;
		node->_86B4B0(0xB4);
		pw(0x3FC) = 0;
		Node* const parent = node->m_Parent;
		{
			Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
			float sendBuf[5];
			const uint32_t parentBits = (uint32_t)(uintptr_t)parent;
			sendBuf[0] = *(const float*)&parentBits;
			sendBuf[1] = 0.3f;
			sendBuf[2] = 0.3f;
			sendBuf[3] = 2.0f;
			sendBuf[4] = 0.0f;
			SendScript_869E60(target, -8, sendBuf);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
			SendScript_869E60(target, -10, nullptr);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (!parent)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (pf(0x28C) == 0.0f && pf(0x290) == 0.0f && pf(0x294) == 0.0f)
		{
			float posBuf[4] = {pf(0x4B8), pf(0x4BC), pf(0x4C0), 0.0f};
			parent->SetWorldPos((int*)posBuf);
		}
		else
		{
			float posBuf[4] = {pf(0x28C), pf(0x290), pf(0x294), 0.0f};
			parent->SetWorldPos((int*)posBuf);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			float orientBuf[4] = {pf(0x4D4), pf(0x4D8), pf(0x4DC), pf(0x4E0)};
			if (pf(0x28C) == 0.0f && pf(0x290) == 0.0f && pf(0x294) == 0.0f)
			{
				orientBuf[0] = pf(0x4D4);
				orientBuf[1] = pf(0x4D8);
				orientBuf[2] = pf(0x4DC);
				orientBuf[3] = pf(0x4E0);
			}
			else
			{
				orientBuf[0] = NodeFloatVal(node, 0x298);
				orientBuf[1] = NodeFloatVal(node, 0x29C);
				orientBuf[2] = NodeFloatVal(node, 0x2A0);
				orientBuf[3] = NodeFloatVal(node, 0x2A4);
			}
			parent->SetWorldOrient(*(Orientation*)orientBuf);
		}
		if (!thread->HasCallStackRef())
		{
			node->_86B4B0(4);
			pw(0x4C) = 1;
			node->_86B4B0(199);
			pw(0x470) = 0;
			int one = 1;
			ScriptThread::CurrentScriptNode = node;
			Helper_4D8420(thread, &one);
			if (!thread->HasCallStackRef())
			{
				Vector4f zeroVec;
				tBuiltin->GetZeroVector(zeroVec);
				VehicleOf(node)->SetFrontPointVelocity_4CF3C0(zeroVec);
				Vector4f zeroVec2;
				tBuiltin->GetZeroVector(zeroVec2);
				VehicleOf(node)->SetRearPointVelocity_4CF430(zeroVec2);
				int resolveBuf[2] = {(int)ParamWord(CommonScriptNode, 0xBC), 0};
				parent->ResolveObject(resolveBuf);
				if (!thread->HasCallStackRef())
				{
					int& idx = thread->CurrentLocalSlot(45);
					idx = 0;
					int countBuf[1] = {0};
					parent->Contacts(countBuf);
					while (idx <= countBuf[0] - 1)
					{
						int cbuf[2] = {idx, 0};
						parent->GetContactNode(cbuf);
						Node* const contact = (Node*)(uintptr_t)(uint32_t)cbuf[0];
						int hasArgs[2] = {0, (int)ParamWord(CacheScriptNode, 0x1B4)};
						if (contact)
							contact->HasPropertyId(hasArgs);
						if (hasArgs[0] != 0)
						{
							int disableSlot = 0;
							{
								int c2[2] = {idx, 0};
								parent->GetContactNode(c2);
								Node* const contact2 = (Node*)(uintptr_t)(uint32_t)c2[0];
								int pollA = 0;
								PollWord_869E80(contact2, 5, &pollA);
								if (pollA == 0)
								{
									int c3[2] = {idx, 0};
									parent->GetContactNode(c3);
									Node* const contact3 = (Node*)(uintptr_t)(uint32_t)c3[0];
									int pollB = 0;
									PollWord_869E80(contact3, 5, &pollB);
									disableSlot = pollB;
								}
								else
								{
									int c3[2] = {idx, 0};
									parent->GetContactNode(c3);
									Node* const contact3 = (Node*)(uintptr_t)(uint32_t)c3[0];
									int has2[2] = {0, (int)ParamWord(CacheScriptNode, 0x1B4)};
									if (contact3)
										contact3->HasPropertyId(has2);
									if (has2[0] == 0)
									{
										int c4[2] = {idx, 0};
										parent->GetContactNode(c4);
										Node* const contact4 = (Node*)(uintptr_t)(uint32_t)c4[0];
										int pollC = 0;
										PollWord_869E80(contact4, 5, &pollC);
										disableSlot = pollC;
									}
									else
									{
										int c4[2] = {idx, 0};
										parent->GetContactNode(c4);
										Node* const contact4 = (Node*)(uintptr_t)(uint32_t)c4[0];
										int pollA2 = 0, pollB2 = 0;
										PollWord_869E80(contact4, 5, &pollA2);
										PollWord_869E80(contact4, 5, &pollB2);
										if (pollB2 == 0)
										{
											int c5[2] = {idx, 0};
											parent->GetContactNode(c5);
											Node* const contact5 = (Node*)(uintptr_t)(uint32_t)c5[0];
											int pollD = 0;
											PollWord_869E80(contact5, 5, &pollD);
											disableSlot = pollD;
										}
										else
										{
											disableSlot = pollB2;
										}
									}
								}
							}
							if (disableSlot != 0)
							{
								ScriptThread::CurrentScriptNode = CommonScriptNode;
								Helper_62E140(thread, &disableSlot);
								ScriptThread::CurrentScriptNode = node;
								if (thread->HasCallStackRef())
									break;
							}
						}
						{
							int cbuf2[2] = {idx, 0};
							parent->GetContactNode(cbuf2);
							Node* const contact2 = (Node*)(uintptr_t)(uint32_t)cbuf2[0];
							const int userType = contact2 ? contact2->GetUserType() : 0;
							if (((userType >> 0x13) & 1) != 0)
							{
								int cbuf3[2] = {idx, 0};
								parent->GetContactNode(cbuf3);
								Node* const contact3 = (Node*)(uintptr_t)(uint32_t)cbuf3[0];
								if (contact3 != ParamNode(CommonScriptNode, 0x84))
								{
									int cbuf4[2] = {idx, 0};
									parent->GetContactNode(cbuf4);
									int slot = cbuf4[0];
									ScriptThread::CurrentScriptNode = CommonScriptNode;
									Helper_62E140(thread, &slot);
									ScriptThread::CurrentScriptNode = node;
									if (thread->HasCallStackRef())
										break;
								}
							}
						}
						idx += 1;
						parent->Contacts(countBuf);
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1CD (@0x4CF740):
	//  debug nudge: when the drive flags are set, moves the
	//  node by the converted direction * 0.1 (params+0x488
	//  float == +/-1, keywords at params+0x384/+0x38C/
	//  +0x394/+0x39C); Decrease tail.
	static void State_4CF740(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };

		auto nudge = [&](const float dirIn[4], float sign) -> bool {
			Vector4f pos;
			node->GetPos(pos);
			float conv[4] = {dirIn[0], dirIn[1], dirIn[2], dirIn[3]};
			node->ConvertDirectionToWorldSpace((int*)conv);
			Vector4f newPos(pos.x + sign * conv[0] * 0.1f, pos.y + sign * conv[1] * 0.1f,
			                pos.z + sign * conv[2] * 0.1f, 0.0f);
			node->SetPos(newPos);
			return thread->HasCallStackRef();
		};
		const float dirFwd[4] = {0.0f, 1.0f, 0.0f, 0.0f};
		const float dirSide[4] = {0.0f, 0.0f, 1.0f, 0.0f};
		const float dirLeft[4] = {-1.0f, 0.0f, 0.0f, 0.0f};

		bool bail = false;
		if (pf(0x488) == 1.0f)
			bail = nudge(dirFwd, 1.0f);
		if (!bail && (int)params[900 / sizeof(uint32_t)] != 0)
			bail = nudge(dirSide, 1.0f);
		if (!bail && (int)params[0x38C / sizeof(uint32_t)] != 0)
			bail = nudge(dirSide, -1.0f);
		if (!bail && pf(0x488) == -1.0f)
			bail = nudge(dirFwd, -1.0f);
		if (!bail && (int)params[0x394 / sizeof(uint32_t)] != 0)
			bail = nudge(dirLeft, 1.0f);
		if (!bail && (int)params[0x39C / sizeof(uint32_t)] != 0)
			nudge(dirLeft, -1.0f);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x175 (@0x4E94C0):
	//  builds the vehicle from its baked properties: seeds
	//  the hint/normal lists, empties the params+0x1FC list
	//  over the parent, reads the suspension properties
	//  (0x128/0x129/0x12A, 0x65C, 0x191, 0x72E..0x733, 0x71C,
	//  0x700/0x701, 0x6B2/0x6B4) into params with journals,
	//  sets the wheel radius/coll mass, copies the property
	//  block 0x7B3..0x7B8 back, measures the front/rear
	//  points, disables the lights, stores the world
	//  pos/orient snapshots, resolves the headlights and
	//  finishes with the zero velocities and the point-solver
	//  call; Decrease tail.
	static void State_4E94C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		auto pw = [&](int off) -> uint32_t& { return params[off / sizeof(uint32_t)]; };
		auto local = [&](int word) -> int& { return thread->CurrentLocalSlot(word); };
		auto localF = [&](int word) -> float& { return *(float*)&thread->CurrentLocalSlot(word); };
		Node* const parent = node->m_Parent;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		DataType* const type369 = (DataType*)GlobalScriptsArray[369];

		//  local word 25 = parent params+0x10 (or property 0x2AF)
		localF(25) = parent ? *(const float*)&parent->m_Parameters[0x10 / sizeof(uint32_t)] : 0.0f;
		if (parent && parent->m_Parameters &&
		    parent->m_Parameters[0x20 / sizeof(uint32_t)] != 0)
		{
			float p2af = 0.0f;
			parent->GetScriptEntityPropertyValue(0x2AF, (uint8_t*)&p2af);
			localF(25) = p2af;
		}
		{
			Node* const cache3ec = ParamNode(CacheScriptNode, 0x3EC);
			node->_86B4B0(0xDB);
			const int parentMode = parent ? (int)ParamWord(parent, 0x10) : 0;
			local(26) = (int)ListElemWord((uint32_t)(uintptr_t)cache3ec, list65, parentMode);
			local(27) = parentMode;
			localF(28) = parent ? *(const float*)&parent->m_Parameters[0xC / sizeof(uint32_t)] : 0.0f;
		}
		{
			void* hintList = VehicleOf(node)->GetHintnodeList_4CF6D0();
			for (int i = 0; i < 4; ++i)
			{
				int buf[3] = {i, 0, (int)(uintptr_t)hintList};
				if (list65)
					list65->PerformOperation(11, buf);
			}
			float q[4] = {NodeFloatVal(node, 0x348), 0.0f, 0.0f, 0.0f};
			(void)q;
			for (int i = 0; i < 4; ++i)
			{
				int buf[3] = {i, 0, (int)(uintptr_t)((char*)node + 0x348)};
				if (type216)
					type216->PerformOperation(11, buf);
			}
			void* lastNormals = VehicleOf(node)->GetLastNormalList_500DF0();
			for (int i = 0; i < 4; ++i)
			{
				int buf[3] = {i, 0, (int)(uintptr_t)lastNormals};
				if (type369)
					type369->PerformOperation(11, buf);
			}
		}

		//  Empty the params+0x1FC list over the parent.
		node->_86B4B0(0x5F);
		{
			const int count = ListCountOf(pw(0x1FC), list65);
			if (count >= 1)
			{
				local(29) = -1;
				node->_86B4B0(0x5E);
				local(29) += 1;
				while (local(29) < count)
				{
					const uint32_t elem = ListElemWord(pw(0x1FC), list65, local(29));
					if (parent)
					{
						int arg = (int)elem;
						parent->RemoveIgnoreNode(&arg);
					}
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
					if (parent)
					{
						int arg = (int)elem;
						parent->RemoveIgnoreNode(&arg);
					}
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
					node->_86B4B0(0x5E);
					local(29) += 1;
				}
			}
		}

		if (local(26) != 0)
		{
			float v = 0.0f;
			node->GetScriptEntityPropertyValue(0x128, (uint8_t*)&v);
			VehicleOf(node)->SetSpringCoefficient_4CF0F0(v);
			node->GetScriptEntityPropertyValue(0x129, (uint8_t*)&v);
			VehicleOf(node)->SetSpringDamping_4CF120(v);
			node->GetScriptEntityPropertyValue(0x12A, (uint8_t*)&v);
			VehicleOf(node)->SetStiffness_4CF160(v);
			node->GetScriptEntityPropertyValue(0x65C, (uint8_t*)&v);
			node->_86B4B0(0x43);
			pf(0x164) = v;
			node->GetScriptEntityPropertyValue(0x191, (uint8_t*)&v);
			node->_86B4B0(0x44);
			pf(0x168) = v;
			node->_86B4B0(0x98);
			pf(0x368) = pf(0x168);
			int poll1A = 0;
			PollWord_869E80(node, 0x1A, &poll1A);
			node->_86B4B0(10);
			pw(0x64) = (uint32_t)poll1A;
			PollWord_869E80(node, 0x1A, &poll1A);
			node->_86B4B0(0x99);
			pw(0x36C) = (uint32_t)poll1A;
			node->GetScriptEntityPropertyValue(0x72E, (uint8_t*)&v);
			node->_86B4B0(0x45);
			pf(0x16C) = v;
			node->GetScriptEntityPropertyValue(0x72F, (uint8_t*)&v);
			node->_86B4B0(0x46);
			pf(0x170) = v;
			node->GetScriptEntityPropertyValue(0x730, (uint8_t*)&v);
			node->_86B4B0(0x47);
			pf(0x174) = v;
			node->GetScriptEntityPropertyValue(0x731, (uint8_t*)&v);
			node->_86B4B0(0x48);
			pf(0x178) = v;
			node->GetScriptEntityPropertyValue(0x732, (uint8_t*)&v);
			node->_86B4B0(0x49);
			pf(0x17C) = v;
			node->GetScriptEntityPropertyValue(0x733, (uint8_t*)&v);
			node->_86B4B0(0x4A);
			pf(0x180) = v;
			{
				float clampV = 0.0f;
				node->GetScriptEntityPropertyValue(0x71C, (uint8_t*)&clampV);
				float clamped = 1000.0f;
				if (clampV >= 0.0f && clampV <= 1000.0f)
					clamped = clampV;
				node->_86B4B0(0x2F);
				pf(0xF8) = clamped;
			}
			node->GetScriptEntityPropertyValue(0x700, (uint8_t*)&v);
			node->_86B4B0(0x0F);
			pf(0x78) = v;
			node->GetScriptEntityPropertyValue(0x701, (uint8_t*)&v);
			node->_86B4B0(0x10);
			pf(0x7C) = v;
			node->GetScriptEntityPropertyValue(0x6B2, (uint8_t*)&v);
			node->_86B4B0(0x11);
			pf(0x80) = v;
			node->GetScriptEntityPropertyValue(0x6B4, (uint8_t*)&v);
			node->_86B4B0(0x12);
			pf(0x84) = v;
			int poll17 = 0;
			PollWord_869E80(node, 0x17, &poll17);
			node->_86B4B0(0x17);
			pw(0x98) = (uint32_t)poll17;
			int poll18 = 0;
			PollWord_869E80(node, 0x18, &poll18);
			node->_86B4B0(0x18);
			pw(0x9C) = (uint32_t)poll18;
			if (*(const unsigned char*)((const char*)node + 0x284) == 0)
			{
				Vector4f pos;
				node->GetPos(pos);
				node->SetPos(pos);
				Orientation o;
				node->GetOrient(o);
				node->SetOrient(o);
			}
			int poll21 = 0;
			PollWord_869E80(node, 0x21, &poll21);
			VehicleOf(node)->SetWheelRadius_4CF650(*(const float*)&poll21);
			node->GetScriptEntityPropertyValue(0x714, (uint8_t*)&v);
			VehicleOf(node)->SetCollMass_4CEF70(v);
			if (NodeFloatVal(node, 0x50) == 0.0f)
			{
				const float ten = 10.0f;
				VehicleOf(node)->SetCollMass_4CEF70(ten);
			}
			{
				const uint32_t parent20 = parent ? ParamWord(parent, 0x14) : 0;
				local(30) = (int)parent20;
			}
			{
				const int props[6] = {0x7B3, 0x7B4, 0x7B5, 0x7B6, 0x7B7, 0x7B8};
				for (int i = 0; i < 6; ++i)
				{
					float pv = 0.0f;
					node->GetScriptEntityPropertyValue(props[i], (uint8_t*)&pv);
					node->CallPropertySetter((unsigned short)props[i], &pv);
				}
			}
			{
				uint32_t argWord = pw(0x2D8);
				node->TriggerGlobalScript(0x1CB, &argWord);
			}
			if (!thread->HasCallStackRef())
			{
				if (parent && parent->m_Parameters &&
				    parent->m_Parameters[0x98 / sizeof(uint32_t)] != 0)
				{
					Node* const p98 = ParamNode(parent, 0x98);
					int pv = 0;
					PollWord_869E80(p98, 0x29, &pv);
					if (p98)
					{
						float fv = *(const float*)&pv;
						p98->CallPropertySetter(0x169, &fv);
					}
					PollWord_869E80(p98, 0x28, &pv);
					if (p98)
					{
						float fv = *(const float*)&pv;
						p98->CallPropertySetter(0x16A, &fv);
					}
					PollWord_869E80(p98, 0x2A, &pv);
					if (p98)
					{
						float fv = *(const float*)&pv;
						p98->CallPropertySetter(0x28, &fv);
					}
				}
				Node* const p28 = parent ? ParamNode(parent, 0x28) : nullptr;
				if (p28)
				{
					float pv = 0.0f;
					PollWord_869E80(p28, 0x28, (int*)&pv);
					node->_86B4B0(6);
					pf(0x1C) = pv + 1.0f;
				}
				pf(0x7C) = 1.0f;
				int poll1F = 0, poll20 = 0, poll1E = 0;
				PollWord_869E80(node, 0x1F, &poll1F);
				PollWord_869E80(node, 0x20, &poll20);
				PollWord_869E80(node, 0x1E, &poll1E);
				float trigBuf[3] = {pf(0x7C) * 5.0f * 0.5f * *(const float*)&poll1F,
				                    pf(0x7C) * 0.5f * *(const float*)&poll20,
				                    pf(0x7C) * 0.5f * *(const float*)&poll1E};
				node->TriggerScript(0x48, 0xBE, (const uint8_t*)trigBuf);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}

		{
			Vector4f nodePos, parentPos;
			node->GetWorldPos(nodePos);
			if (parent)
				parent->GetWorldPos(parentPos);
			float diff[3] = {nodePos.x - parentPos.x, nodePos.y - parentPos.y,
			                 nodePos.z - parentPos.z};
			const float dist = sqrtf(diff[0] * diff[0] + diff[1] * diff[1] + diff[2] * diff[2]);
			VehicleOf(node)->SetWidth_Modelled(dist);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (parent && parent->m_Parameters &&
		    parent->m_Parameters[0x20 / sizeof(uint32_t)] == 0x1A)
		{
			Vector4f pA, pB;
			node->GetWorldPos(pA);
			if (parent)
				parent->GetWorldPos(pB);
			float diff[3] = {pA.x - pB.x, pA.y - pB.y, pA.z - pB.z};
			const float dist = sqrtf(diff[0] * diff[0] + diff[1] * diff[1] + diff[2] * diff[2]);
			VehicleOf(node)->SetWidth_Modelled(dist);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			Node* const n398 = (Node*)(uintptr_t)NodeWordVal(node, 0x398);
			Node* const n394 = (Node*)(uintptr_t)NodeWordVal(node, 0x394);
			Vector4f pA, pB;
			if (n398)
				n398->GetWorldPos(pA);
			if (n394)
				n394->GetWorldPos(pB);
			node->_86B4B0(0x9B);
			const float dx = pA.x - pB.x;
			const float dy = pA.y - pB.y;
			const float dz = pA.z - pB.z;
			pf(0x374) = sqrtf(dx * dx + dy * dy + dz * dz);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (*(const unsigned char*)((const char*)node + 0x284) != 0)
		{
			Node* const n394 = (Node*)(uintptr_t)NodeWordVal(node, 0x394);
			Vector4f pA, pB, pC;
			if (n394)
			{
				n394->GetPos(pA);
				n394->GetPos(pB);
				n394->GetPos(pC);
			}
			VehicleOf(node)->SetAxleHeight_4CF320(pA.y + pB.y + pC.y);
		}
		{
			Node* const p4c = parent ? ParamNode(parent, 0x4C) : nullptr;
			const uint32_t word39 = p4c ? ParamWord(p4c, 0xE4) : 0;
			int slot = (int)word39;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
			ScriptThread::CurrentScriptNode = node;
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			Node* const p4c2 = parent ? ParamNode(parent, 0x4C) : nullptr;
			const uint32_t word38 = p4c2 ? ParamWord(p4c2, 0xE0) : 0;
			int slot2 = (int)word38;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot2);
			ScriptThread::CurrentScriptNode = node;
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		node->_86B4B0(0x19);
		pw(0xA0) = 0;
		node->_86B4B0(6);
		pf(0x54) = pf(0x50);
		node->_86B4B0(0x0D);
		pf(0x70) = pf(0x6C);
		if (NodeFloatVal(node, 0x330) == 0.0f)
		{
			node->_86B4B0(0x97);
			pf(0x364) = 0.55f;
		}
		else
		{
			node->_86B4B0(0x97);
			pf(0x364) = 1.1f / (NodeFloatVal(node, 0x330) * 3.1415927f);
		}
		{
			Vector4f wp;
			if (parent)
				parent->GetWorldPos(wp);
			node->_86B4B0(0xB2);
			pf(0x3E0) = wp.x;
			pf(0x3E4) = wp.y;
			pf(0x3E8) = wp.z;
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			if (parent)
				parent->GetWorldOrient((int*)wo);
			node->_86B4B0(0xB3);
			pf(0x3EC) = wo[0];
			pf(0x3F0) = wo[1];
			pf(0x3F4) = wo[2];
			pf(0x3F8) = wo[3];
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (*(const unsigned char*)((const char*)node + 0x284) != 0)
		{
			Node* const n39c = (Node*)(uintptr_t)NodeWordVal(node, 0x39C);
			Vector4f pos;
			if (n39c)
				n39c->GetPos(pos);
			VehicleOf(node)->SetFrontPointT_Modelled(pos);
		}
		node->_86B4B0(0x1E);
		pw(0xB4) = 0;
		node->_86B4B0(0x1F);
		pw(0xB8) = 0;
		{
			float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			if (parent)
				parent->GetWorldOrient((int*)wo);
			VehicleOf(parent)->SetOrientationT_4CEFD0(*(Orientation*)wo);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			Vector4f wp;
			if (parent)
				parent->GetWorldPos(wp);
			VehicleOf(parent)->SetPositionT_4CF040(wp);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (parent && parent->m_Parameters &&
		    parent->m_Parameters[0x5C / sizeof(uint32_t)] != 0)
		{
			Node* const p5c = ParamNode(parent, 0x5C);
			const uint32_t word17 = p5c ? ParamWord(p5c, 0x5C - 0x3C) : 0;
			(void)word17;
			SendScript_869E60(p5c, -10, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			Node* const p4c = parent ? ParamNode(parent, 0x4C) : nullptr;
			const uint32_t word8 = p4c ? ParamWord(p4c, 0x20) : 0;
			if (word8 == 0)
			{
				node->TriggerGlobalScript(0x155, nullptr);
				if (!thread->HasCallStackRef())
				{
					node->TriggerGlobalScript(0x154, nullptr);
					if (!thread->HasCallStackRef())
						node->TriggerGlobalScript(0x155, nullptr);
				}
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				{
					uint32_t one = 1;
					node->AddScriptProperty(0x3D, &one);
					uint32_t zero = 0;
					node->AddScriptProperty(0x3E, &zero);
				}
				local(32) = (int)pw(0x1EC);
				int poll21 = 0;
				PollWord_869E80(node, 0x21, &poll21);
				if (local(32) != 0 && parent)
				{
					PollWord_869E80(node, 0x21, &poll21);
					Vector4f pos;
					node->GetPos(pos);
					((Node*)(uintptr_t)(uint32_t)local(32))->SetPos(pos);
				}
			}
			else
			{
				node->TriggerGlobalScript(0x155, nullptr);
				if (!thread->HasCallStackRef())
				{
					node->TriggerGlobalScript(0x154, nullptr);
					if (!thread->HasCallStackRef())
						node->TriggerGlobalScript(0x155, nullptr);
				}
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				{
					uint32_t one = 1;
					node->AddScriptProperty(0x3D, &one);
					node->AddScriptProperty(0x3E, &one);
				}
				local(32) = (int)pw(0x1EC);
				{
					int poll21 = 0;
					PollWord_869E80(node, 0x21, &poll21);
					if (local(32) != 0 && parent)
					{
						PollWord_869E80(node, 0x21, &poll21);
						Vector4f pos;
						node->GetPos(pos);
						((Node*)(uintptr_t)(uint32_t)local(32))->SetPos(pos);
						PollWord_869E80(node, 0x21, &poll21);
						Orientation o;
						node->GetOrient(o);
						((Node*)(uintptr_t)(uint32_t)local(32))->SetOrient(o);
					}
				}
				local(32) = (int)pw(0x1F0);
				{
					int poll22 = 0;
					PollWord_869E80(node, 0x22, &poll22);
					if (local(32) != 0 && parent)
					{
						PollWord_869E80(node, 0x22, &poll22);
						Vector4f pos;
						node->GetPos(pos);
						((Node*)(uintptr_t)(uint32_t)local(32))->SetPos(pos);
						PollWord_869E80(node, 0x22, &poll22);
						Orientation o;
						node->GetOrient(o);
						((Node*)(uintptr_t)(uint32_t)local(32))->SetOrient(o);
					}
				}
				{
					uint32_t one = 1;
					node->AddScriptProperty(0x3F, &one);
				}
				local(32) = (int)pw(0x1F4);
				{
					int poll23 = 0;
					PollWord_869E80(node, 0x23, &poll23);
					if (local(32) != 0 && parent)
					{
						PollWord_869E80(node, 0x23, &poll23);
						Vector4f pos;
						node->GetPos(pos);
						((Node*)(uintptr_t)(uint32_t)local(32))->SetPos(pos);
						PollWord_869E80(node, 0x23, &poll23);
						Orientation o;
						node->GetOrient(o);
						((Node*)(uintptr_t)(uint32_t)local(32))->SetOrient(o);
					}
				}
				local(32) = (int)pw(0x1F8);
				{
					int poll24 = 0;
					PollWord_869E80(node, 0x24, &poll24);
					if (local(32) != 0 && parent)
					{
						PollWord_869E80(node, 0x24, &poll24);
						Vector4f pos;
						node->GetPos(pos);
						((Node*)(uintptr_t)(uint32_t)local(32))->SetPos(pos);
						PollWord_869E80(node, 0x23, &poll24);
						Orientation o;
						node->GetOrient(o);
						((Node*)(uintptr_t)(uint32_t)local(32))->SetOrient(o);
					}
				}
				{
					int poll12 = 0;
					PollWord_869E80(node, 0x12, &poll12);
					Vector4f pos;
					node->GetPos(pos);
					((Node*)(uintptr_t)(uint32_t)local(32))->SetPos(pos);
					int poll13 = 0;
					PollWord_869E80(node, 0x13, &poll13);
					Vector4f pos2;
					node->GetPos(pos2);
					((Node*)(uintptr_t)(uint32_t)local(32))->SetPos(pos2);
					PollWord_869E80(node, 0x12, &poll12);
					float ident[4] = {0.0f, 0.0f, 0.0f, 1.0f};
					((Node*)(uintptr_t)(uint32_t)local(32))->SetOrient(*(Orientation*)ident);
					PollWord_869E80(node, 0x13, &poll13);
					((Node*)(uintptr_t)(uint32_t)local(32))->SetOrient(*(Orientation*)ident);
				}
				{
					uint32_t v2b = 0x2B;
					node->AddScriptProperty(0x2B, &v2b);
					uint32_t zero = 0;
					node->AddScriptProperty(0x2A, &zero);
					int poll12b = 0;
					PollWord_869E80(node, 0x12, &poll12b);
					int add14 = poll12b;
					node->AddScriptProperty(0x14, &add14);
				}
				if ((int)pw(0x150) != 0)
				{
					uint32_t argWord = 1;
					node->TriggerGlobalScript(300, &argWord);
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
					node->_86B4B0(0x3E);
					pw(0x150) = 0;
				}
			}
		}
		{
			const int lightOffs[4] = {0x1EC, 0x1F0, 0x1F4, 0x1F8};
			for (int i = 0; i < 4; ++i)
			{
				int slot = (int)pw(lightOffs[i]);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
				ScriptThread::CurrentScriptNode = node;
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}
		node->_86B4B0(200);
		pw(0x474) = 0;
		node->_86B4B0(0xB0);
		pw(0x3D0) = 0;
		{
			Vector4f pos;
			VehicleOf(node)->GetPositionT_4CF010(pos);
			node->_86B4B0(0xD4);
			pf(0x4AC) = pos.x;
			pf(0x4B0) = pos.y;
			pf(0x4B4) = pos.z;
			Orientation o;
			VehicleOf(node)->GetOrientationT_4CEFA0(o);
			node->_86B4B0(0xD6);
			pf(0x4C4) = o.x;
			pf(0x4C8) = o.y;
			pf(0x4CC) = o.z;
			pf(0x4D0) = o.w;
			VehicleOf(node)->GetPositionT_4CF010(pos);
			node->_86B4B0(0xD5);
			pf(0x4B8) = pos.x;
			pf(0x4BC) = pos.y;
			pf(0x4C0) = pos.z;
			VehicleOf(node)->GetOrientationT_4CEFA0(o);
			node->_86B4B0(0xD7);
			pf(0x4D4) = o.x;
			pf(0x4D8) = o.y;
			pf(0x4DC) = o.z;
			pf(0x4E0) = o.w;
		}
		node->_86B4B0(0x27);
		pw(0xD8) = 0;
		{
			const int parentMode = parent ? (int)ParamWord(parent, 0x10) : 0;
			if (parentMode == 9)
			{
				const int texSet = parent ? (int)*(const signed char*)((const char*)parent + 0x64) : 0;
				if (texSet != 1)
				{
					const int texSet2 = parent ? (int)*(const signed char*)((const char*)parent + 0x64) : 0;
					if (texSet2 != 2)
						goto finish94;
					{
						uint32_t zeroW = 0;
						node->AddScriptProperty(0x3E, &zeroW);
					}
				}
				else
				{
					uint32_t zeroW = 0;
					node->AddScriptProperty(0x3E, &zeroW);
				}
			}
			else if (parent && parent->m_Parameters &&
			         parent->m_Parameters[0x10 / sizeof(uint32_t)] == 2)
			{
				node->_86B4B0(200);
				pw(0x474) = pw(0x90);
				if ((int)pw(0x90) != 0)
				{
					Vector4f pos;
					node->GetPos(pos);
					node->_86B4B0(0xCA);
					pf(0x47C) = pos.y;
					node->_86B4B0(0xC9);
					pf(0x478) = pf(0x47C) + 2.2f;
					node->_86B4B0(0xCB);
					pf(0x480) = pf(0x47C);
					node->_86B4B0(0xCC);
					pf(0x484) = 1.5f;
					{
						uint32_t v59 = 0x59;
						node->AddScriptProperty(0x2B, &v59);
					}
				}
			}
			else if (parentMode == 0xC || parentMode == 0x15 || parentMode == 0x16)
			{
				Node* const p4c = parent ? ParamNode(parent, 0x4C) : nullptr;
				const uint32_t word8 = p4c ? ParamWord(p4c, 0x20) : 0;
				if (parent && parent->m_Parameters &&
				    (int)parent->m_Parameters[0x4C / sizeof(uint32_t)] != 0 && word8 != 0)
				{
					float prop63e = 0.0f;
					parent->GetScriptEntityPropertyValue(0x63E, (uint8_t*)&prop63e);
					node->_86B4B0(0xB0);
					pw(0x3D0) = *(const uint32_t*)&prop63e;
				}
				Vector4f pos;
				node->GetPos(pos);
				node->_86B4B0(0xB1);
				pf(0x3D4) = pos.x;
				pf(0x3D8) = pos.y;
				pf(0x3DC) = pos.z;
				if ((int)pw(0x3D0) != 0)
				{
					uint32_t argWord = pw(0x3D0);
					node->TriggerGlobalScript(0x1A7, &argWord);
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
				{
					uint32_t v7b = 0x7B;
					node->AddScriptProperty(0x2B, &v7b);
					uint32_t one = 1;
					node->AddScriptProperty(0x2A, &one);
				}
			}
			else if (parent && parent->m_Parameters &&
			         parent->m_Parameters[0x10 / sizeof(uint32_t)] == 0x19)
			{
				uint32_t zeroW = 0;
				node->AddScriptProperty(0x3D, &zeroW);
				node->AddScriptProperty(0x3E, &zeroW);
				uint32_t v7b = 0x7B;
				node->AddScriptProperty(0x2B, &v7b);
			}
			else if (parentMode == 0xE)
			{
				const int texSet = parent ? (int)*(const signed char*)((const char*)parent + 0x64) : 0;
				if (texSet == 5)
				{
					uint32_t zeroW = 0;
					node->AddScriptProperty(0x3D, &zeroW);
					node->AddScriptProperty(0x3E, &zeroW);
				}
				Node* const p4c = parent ? ParamNode(parent, 0x4C) : nullptr;
				const uint32_t word8 = p4c ? ParamWord(p4c, 0x20) : 0;
				if (word8 != 0)
				{
					float prop63e = 0.0f;
					parent->GetScriptEntityPropertyValue(0x63E, (uint8_t*)&prop63e);
					node->_86B4B0(0xB0);
					pw(0x3D0) = *(const uint32_t*)&prop63e;
					if (pw(0x3D0) != 0)
					{
						Node* const n39c = (Node*)(uintptr_t)NodeWordVal(node, 0x39C);
						if (n39c)
							n39c->SetParent(node);
						Vector4f zeroVec;
						tBuiltin->GetZeroVector(zeroVec);
						node->SetPos(zeroVec);
						float negQ[4] = {-0.7071068f, 0.0f, 0.0f, 0.7071068f};
						node->SetOrient(*(Orientation*)negQ);
					}
				}
			}
			else if (parentMode == 0xA)
			{
				const int texSet = parent ? (int)*(const signed char*)((const char*)parent + 0x64) : 0;
				if (texSet == 7)
				{
					uint32_t zeroW = 0;
					node->AddScriptProperty(0x3D, &zeroW);
					node->AddScriptProperty(0x3E, &zeroW);
				}
				Node* const p4c = parent ? ParamNode(parent, 0x4C) : nullptr;
				const uint32_t word8 = p4c ? ParamWord(p4c, 0x20) : 0;
				if (word8 != 0)
				{
					float prop2d = 0.0f;
					parent->GetScriptEntityPropertyValue(0x2D, (uint8_t*)&prop2d);
					if (*(const uint32_t*)&prop2d == 6u)
					{
						int poll13 = 0;
						PollWord_869E80(parent, 0x13, &poll13);
						node->AddScriptProperty(0x14, &poll13);
						goto finish94;
					}
				}
			}
			else if (parentMode == 0x13)
			{
				uint32_t one = 1;
				node->AddScriptProperty(0x2A, &one);
			}
			else
			{
				local(33) = 0;
			}
		}
	finish94:
		if ((int)pw(0x3D0) != 0)
		{
			Node* const ignoreNode = (Node*)(uintptr_t)pw(0x3D0);
			int arg = (int)(uintptr_t)ignoreNode;
			parent->IgnoreNode(&arg);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		{
			Vector4f zeroVec;
			tBuiltin->GetZeroVector(zeroVec);
			VehicleOf(node)->SetRearPointVelocity_4CF430(zeroVec);
			Vector4f zeroVec2;
			tBuiltin->GetZeroVector(zeroVec2);
			VehicleOf(node)->SetFrontPointVelocity_4CF3C0(zeroVec2);
			Vector4f zeroVec3;
			tBuiltin->GetZeroVector(zeroVec3);
			VehicleOf(node)->SetLinearVelocity_500C20(zeroVec3);
			Vector4f zeroVec4;
			tBuiltin->GetZeroVector(zeroVec4);
			VehicleOf(node)->SetAngularVelocity_932560(zeroVec4);
		}
		node->_86B4B0(199);
		pw(0x470) = 0;
		node->_86B4B0(4);
		pw(0x4C) = 1;
		{
			Node* const p20 = parent ? ParamNode(parent, 0x20) : nullptr;
			node->_86B4B0(0x16);
			if (parent && parent->m_Parameters)
				parent->m_Parameters[0x6C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)p20;
		}
		{
			const int slots[3] = {0x1CC, 0x1D0, 0x1D4};
			const int offs2[3] = {0x1CC, 0x1D0, 0x1D4};
			(void)slots;
			for (int i = 0; i < 3; ++i)
			{
				if (pw(offs2[i]) != 0)
				{
					int slot = (int)pw(offs2[i]);
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot);
					ScriptThread::CurrentScriptNode = node;
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
			}
			//  The +0x1D8 slot runs through the same disable
			//  helper in the native body (fourth iteration).
			if (pw(0x1D8) != 0)
			{
				int slot = (int)pw(0x1D8);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
				ScriptThread::CurrentScriptNode = node;
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}
		node->_86B4B0(0x1A);
		pf(0xA4) = 0.0f;
		node->_86B4B0(0x1B);
		pw(0xA8) = 0;
		if (pf(0x164) == 0.0f)
		{
			node->_86B4B0(0x43);
			pf(0x164) = 1.0f;
		}
		{
			const float disc1 = pf(0x164) * 4.0f * pf(0x54) + pf(0x74) * pf(0x74);
			const float root1 = sqrtf(disc1);
			node->_86B4B0(0xC3);
			pf(0x460) = (-pf(0x74) + root1) / (pf(0x164) + pf(0x164));
			const float disc2 = pf(0x164) * 4.0f * pf(0x70) + pf(0x74) * pf(0x74);
			const float root2 = sqrtf(disc2);
			node->_86B4B0(0xC4);
			pf(0x464) = (-pf(0x74) + root2) / (pf(0x164) + pf(0x164));
		}
		{
			int one = 1;
			ScriptThread::CurrentScriptNode = node;
			Helper_4D8420(thread, &one);
		}
		if (!thread->HasCallStackRef())
		{
			Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
			node->_86B4B0(0xD3);
			pf(0x4A8) = cache274 ? *(const float*)&cache274->m_Parameters[4 / sizeof(uint32_t)] : 0.0f;
			node->_86B4B0(0xD5);
			pf(0x4B8) = pf(0x4AC);
			pf(0x4BC) = pf(0x4B0);
			pf(0x4C0) = pf(0x4B4);
			{
				Vector4f wp;
				if (parent)
					parent->GetWorldPos(wp);
				node->_86B4B0(0xD4);
				pf(0x4AC) = wp.x;
				pf(0x4B0) = wp.y;
				pf(0x4B4) = wp.z;
			}
			if (!thread->HasCallStackRef())
			{
				node->_86B4B0(0xD7);
				pf(0x4D4) = pf(0x4C4);
				pf(0x4D8) = pf(0x4C8);
				pf(0x4DC) = pf(0x4CC);
				pf(0x4E0) = pf(0x4D0);
				float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
				if (parent)
					parent->GetWorldOrient((int*)wo);
				node->_86B4B0(0xD6);
				pf(0x4C4) = wo[0];
				pf(0x4C8) = wo[1];
				pf(0x4CC) = wo[2];
				pf(0x4D0) = wo[3];
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: shim for OverdoseVehicle::GetFrontPointT alias
	//  used by State_4E94C0 on the bike branch (@4CF470 is
	//  GetFrontPointT; the setup call writes it back).
	void SetFrontPointT_Modelled(const Vector4f& v)
		asm("_ZN15OverdoseVehicle14SetFrontPointTERK7Vector4IfE");
	//  Purpose: shim for OverdoseVehicle::SetWidth (@4CF2E0)
	//  used by State_4E94C0.
	void SetWidth_Modelled(float v)
		asm("_ZN15OverdoseVehicle8SetWidthEf");

	//  Purpose: paired state for method 0x1D2 (@0x4F9C80):
	//  the per-frame drive integrator. Snapshots the world
	//  pose into the frame locals, runs the bomb/ground
	//  checks (Helper_4EE000, Helper_4D0600), advances the
	//  slip accumulator by the frame slice (Helper_4DFAD0 /
	//  Helper_4F8F10 substeps), integrates the steering
	//  (Helper_4F5AB0 / Helper_4D18D0), applies the contact
	//  response and the mode transitions (params+0x470
	//  airborne/grounded handling via Helper_4F4960);
	//  Decrease tail.
	static void State_4F9C80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto pf = [&](int off) -> float& { return *(float*)&params[off / sizeof(uint32_t)]; };
		auto pw = [&](int off) -> uint32_t& { return params[off / sizeof(uint32_t)]; };
		auto local = [&](int word) -> int& { return thread->CurrentLocalSlot(word); };
		auto localF = [&](int word) -> float& { return *(float*)&thread->CurrentLocalSlot(word); };
		Node* const parent = node->m_Parent;
		const unsigned char bikeByte = *(const unsigned char*)((const char*)node + 0x284);
		auto parentChainIs1 = [&]() -> bool {
			Node* const p4c = parent ? ParamNode(parent, 0x4C) : nullptr;
			return p4c && p4c->m_Parameters &&
				(int)p4c->m_Parameters[0x18 / sizeof(uint32_t)] == 1;
		};
		{
			Node* const p4cHead = parent ? ParamNode(parent, 0x4C) : nullptr;
			Node* const headWord = (Node*)(uintptr_t)NodeWordVal(node, 0x50);
			if (p4cHead && headWord && headWord->m_Parameters &&
			    headWord->m_Parameters[0x3C / sizeof(uint32_t)] != 0)
			{
				node->TriggerGlobalScript(0x1D0, nullptr);
				if (thread->HasCallStackRef())
					goto tail;
			}
		}
		{
			Vector4f wp;
			node->GetWorldPos(wp);
			localF(9) = wp.x;
			localF(10) = wp.y;
			localF(11) = wp.z;
			const float cache594 = (CacheScriptNode && CacheScriptNode->m_Parameters)
				? *(const float*)&CacheScriptNode->m_Parameters[0x594 / sizeof(uint32_t)] : 0.0f;
			if (wp.y < cache594 &&
			    parent && parent->m_Parameters &&
			    parent->m_Parameters[0x20 / sizeof(uint32_t)] != 0)
			{
				//  Bomb-name check via tSTRING op 1.
				DataType* const tstring = (DataType*)GlobalScriptsArray[3];
				const char* nodeName = node->GetName();
				int res = 0;
				const char* nameA = "MM040_Vehicle_Bomb_A";
				int* pp[3] = {&res, (int*)&nameA, (int*)&nodeName};
				if (tstring)
					tstring->PerformOperation(1, pp);
				if (res == 0)
				{
					const char* nameB = "MM040_Vehicle_Bomb";
					int* pp2[3] = {&res, (int*)&nameB, (int*)&nodeName};
					if (tstring)
						tstring->PerformOperation(1, pp2);
				}
				if (res != 0)
				{
					float sendBuf[8] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
					sendBuf[0] = parent && parent->m_Parameters
						? *(const float*)&parent->m_Parameters[0xB0 / sizeof(uint32_t)] + 1.0f : 1.0f;
					{
						uint32_t parentBits = (uint32_t)(uintptr_t)parent;
						sendBuf[1] = *(const float*)&parentBits;
						sendBuf[2] = sendBuf[1];
					}
					Vector4f wp2;
					node->GetWorldPos(wp2);
					sendBuf[4] = wp2.x;
					sendBuf[5] = wp2.y;
					sendBuf[6] = wp2.z;
					SendScript_869E60(node, -5, sendBuf);
					if (thread->HasCallStackRef())
						goto tail;
				}
			}
		}
		node->_86B4B0(0x3B);
		pw(0x144) = 0;
		node->_86B4B0(0x35);
		pw(0x118) = 0;
		node->_86B4B0(0x1F);
		pf(0xB8) += Scene::RealTimePassed;
		ScriptThread::CurrentScriptNode = node;
		{
			float out198 = 0.0f;
			Helper_4D3BF0(thread, &out198);
			if (out198 == 0.0f)
			{
				node->_86B4B0(0x1D);
				pw(0xB0) = 0;
			}
		}
		{
			float vec[3] = {NodeFloatVal(node, 0x298), NodeFloatVal(node, 0x29C),
			                NodeFloatVal(node, 0x2A0)};
			const bool vecZero = vec[0] == 0.0f && vec[1] == 0.0f && vec[2] == 0.0f;
			if ((int)pw(0x4C) == 1 && !vecZero)
			{
				if ((int)pw(0x2AC) == 0)
				{
					node->TriggerScript(0x44, 0xAE, nullptr);
					if (thread->HasCallStackRef())
						goto tail;
				}
				node->_86B4B0(0x7D);
				pw(0x2AC) = 1;
			}
			else
			{
				Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
				vec[0] = linVel.x;
				vec[1] = linVel.y;
				vec[2] = linVel.z;
				node->_86B4B0(0x7D);
				pw(0x2AC) = 0;
			}
		}
		local(8) = 4;
		{
			Vector4f wp;
			node->GetWorldPos(wp);
			localF(9) = wp.x;
			localF(10) = wp.y;
			localF(11) = wp.z;
		}
		if (thread->HasCallStackRef())
			goto tail;
		{
			float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			node->GetWorldOrient((int*)wo);
			localF(12) = wo[0];
			localF(13) = wo[1];
			localF(14) = wo[2];
			localF(15) = wo[3];
		}
		if (thread->HasCallStackRef())
			goto tail;

		if (parentChainIs1())
		{
			float argBuf[7] = {localF(9), localF(10), localF(11), localF(12),
			                   localF(13), localF(14), localF(15)};
			ScriptThread::CurrentScriptNode = node;
			Helper_4EE000(thread, argBuf);
			if (argBuf[0] == 0.0f)
			{
				node->_86B4B0(0xB4);
				pw(0x3FC) = 0;
			}
			else
			{
				node->_86B4B0(0xB4);
				pw(0x3FC) += 1;
				if (local(8) < (int)pw(0x3FC))
				{
					node->_86B4B0(0x23);
					pw(0xC8) = 1;
					node->_86B4B0(0x24);
					pf(0xCC) += Scene::RealTimePassed;
				}
			}
			if ((int)pw(0x3FC) <= local(8))
			{
				node->_86B4B0(0x23);
				pw(0xC8) = 0;
				node->_86B4B0(0x24);
				pf(0xCC) = 0.0f;
			}
			Node* const cache290 = ParamNode(CacheScriptNode, 0x290);
			const float thr = cache290 && cache290->m_Parameters
				? *(const float*)&cache290->m_Parameters[0x5C / sizeof(uint32_t)] : 0.0f;
			if (thr <= pf(0xCC) && pf(0xCC) != thr)
			{
				const int mode58 = cache290 && cache290->m_Parameters
					? (int)cache290->m_Parameters[0x58 / sizeof(uint32_t)] : 0;
				if (mode58 == 0)
				{
					local(16) = 0;
				}
				else if (pf(0xCC) > 2.0f)
				{
					local(16) = 0;
					node->_86B4B0(0x24);
					pf(0xCC) = 0.0f;
				}
				node->_86B4B0(0xDE);
				pw(0x504) = 1;
				ScriptThread::CurrentScriptNode = node;
				Helper_4D0600(thread, nullptr);
				if (thread->HasCallStackRef())
					goto tail;
			}
		}

		node->_86B4B0(0xB2);
		pf(0x3E0) = localF(9);
		pf(0x3E4) = localF(10);
		pf(0x3E8) = localF(11);
		node->_86B4B0(0xB3);
		pf(0x3EC) = localF(12);
		pf(0x3F0) = localF(13);
		pf(0x3F4) = localF(14);
		pf(0x3F8) = localF(15);
		node->_86B4B0(0x2C);
		pw(0xEC) = 1;
		*(uint8_t*)((char*)node + 0x374) = 0;
		local(18) = 0;
		localF(19) = Scene::RealTimePassed;
		local(5) += 1;
		{
			Vector4f pos;
			node->GetPos(pos);
			node->_86B4B0(0xC1);
			pf(0x444) = pos.x;
			pf(0x448) = pos.y;
			pf(0x44C) = pos.z;
			Orientation o;
			node->GetOrient(o);
			node->_86B4B0(0xC2);
			pf(0x450) = o.x;
			pf(0x454) = o.y;
			pf(0x458) = o.z;
			pf(0x45C) = o.w;
		}
		if (parentChainIs1())
		{
			if ((int)pw(0xA8) != 0)
			{
				node->_86B4B0(0x1A);
				pf(0xA4) += Scene::RealTimePassed;
				node->_86B4B0(0x16);
				pf(0x94) = 1.0f;
				goto afterMode94;
			}
			node->_86B4B0(0x16);
			pf(0x94) = 2.0f;
		}
		else
		{
			node->_86B4B0(0x16);
			pf(0x94) = 1.0f;
		}
	afterMode94:
		localF(20) = 0.0f;
		{
			const float common48 = CommonScriptNode && CommonScriptNode->m_Parameters
				? *(const float*)&CommonScriptNode->m_Parameters[0x48 / sizeof(uint32_t)] : 0.0f;
			if (localF(19) + pf(0x3CC) < common48)
			{
				float dtArg = localF(19);
				ScriptThread::CurrentScriptNode = node;
				Helper_4DFAD0(thread, &dtArg);
				if (thread->HasCallStackRef())
					goto tail;
				local(16) = 0;
			}
			else
			{
				float dtArg = common48 - pf(0x3CC);
				ScriptThread::CurrentScriptNode = node;
				Helper_4DFAD0(thread, &dtArg);
				if (thread->HasCallStackRef())
					goto tail;
				localF(20) = localF(19) - dtArg;
			}
		}
		node->_86B4B0(0xAF);
		pf(0x3CC) = localF(19) + pf(0x3CC);
		for (;;)
		{
			const float common48 = CommonScriptNode && CommonScriptNode->m_Parameters
				? *(const float*)&CommonScriptNode->m_Parameters[0x48 / sizeof(uint32_t)] : 0.0f;
			if (!(common48 <= pf(0x3CC)))
				break;
			float dtArg = common48;
			ScriptThread::CurrentScriptNode = node;
			Helper_4F8F10(thread, &dtArg);
			if (thread->HasCallStackRef())
				goto tail;
			node->_86B4B0(0xAF);
			pf(0x3CC) -= common48;
		}
		if ((int)pw(0x470) == 3)
		{
			float zeroArg = 0.0f;
			ScriptThread::CurrentScriptNode = node;
			Helper_4D8420(thread, (int*)&zeroArg);
			if (thread->HasCallStackRef())
				goto tail;
		}
		if (localF(20) > 0.0f)
		{
			float dtArg = localF(20);
			ScriptThread::CurrentScriptNode = node;
			Helper_4DFAD0(thread, &dtArg);
			if (thread->HasCallStackRef())
				goto tail;
			local(16) = 0;
		}
		ScriptThread::CurrentScriptNode = node;
		{
			float out118 = 0.0f;
			Helper_4E8F60(thread, (uint32_t*)&out118);
			node->_86B4B0(0x35);
			pf(0x118) = out118;
		}
		if (thread->HasCallStackRef())
			goto tail;
		if ((int)pw(0x4C) == 0)
		{
			float zeroArg = 0.0f;
			ScriptThread::CurrentScriptNode = node;
			Helper_4D8420(thread, (int*)&zeroArg);
			if (thread->HasCallStackRef())
				goto tail;
		}
		if (pf(0x118) == 0.0f)
		{
			node->TriggerScript(0x4F, 199, nullptr);
			if (thread->HasCallStackRef())
				goto tail;
		}
		if ((int)pw(0x4C) == 0 && (int)pw(0x470) != 3)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_4F28C0(thread, nullptr);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_4E6580(thread, nullptr);
		}
		if (thread->HasCallStackRef())
			goto tail;
		if ((int)pw(0x4C) != 0 || (int)pw(0x470) == 3)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_4D69A0(thread, nullptr);
			if (thread->HasCallStackRef())
				goto tail;
		}
		if ((int)pw(0x4C) != 0 || (int)pw(0x470) == 3)
		{
			float vecA[3] = {pf(0x328), pf(0x32C), pf(0x330)};
			Vector4f zeroVec;
			tBuiltin->GetZeroVector(zeroVec);
			if (vecA[0] != zeroVec.x || vecA[1] != zeroVec.y || vecA[2] != zeroVec.z)
			{
				Vector4f frontVel;
				VehicleOf(node)->GetFrontPointVelocity_4CF390(frontVel);
				if (frontVel.y < 0.0f)
					VehicleOf(node)->SetFrontPointVelocity_4CF3C0(
						Vector4f(frontVel.x, 0.0f, frontVel.z, 0.0f));
			}
			float vecB[3] = {pf(0x31C), pf(0x320), pf(0x324)};
			if (vecB[0] != zeroVec.x || vecB[1] != zeroVec.y || vecB[2] != zeroVec.z)
			{
				Vector4f rearVel;
				VehicleOf(node)->GetRearPointVelocity_4CF400(rearVel);
				if (rearVel.y < 0.0f)
					VehicleOf(node)->SetRearPointVelocity_4CF430(
						Vector4f(rearVel.x, 0.0f, rearVel.z, 0.0f));
			}
			if ((int)pw(0x470) != 3)
			{
				node->TriggerScript(0x4E, 0xC6, nullptr);
				if (thread->HasCallStackRef())
					goto tail;
			}
			localF(29) = pf(0x31C);
			localF(30) = pf(0x320);
			localF(31) = pf(0x324);
		}
		node->_86B4B0(0xAD);
		pw(0x3C4) = 0;
		if (bikeByte != 0)
		{
			Orientation o;
			node->GetOrient(o);
			localF(21) = o.x;
			localF(22) = o.y;
			localF(23) = o.z;
			localF(24) = o.w;
			node->GetOrient(o);
			localF(25) = o.x;
			localF(26) = o.y;
			localF(27) = o.z;
			localF(28) = o.w;
		}
		{
			float dtCopy = localF(19);
			ScriptThread::CurrentScriptNode = node;
			Helper_4F5AB0(thread, &dtCopy);
		}
		if (thread->HasCallStackRef())
			goto tail;
		if ((int)pw(0x150) != 0)
		{
			float dtRT = Scene::RealTimePassed;
			ScriptThread::CurrentScriptNode = node;
			Helper_4D1300(thread, &dtRT);
			if (thread->HasCallStackRef())
				goto tail;
		}
		{
			float trigBuf[4] = {localF(29), localF(30), localF(31), 0.0f};
			node->TriggerScript(0x4C, 0xC4, (const uint8_t*)trigBuf);
		}
		if (thread->HasCallStackRef())
			goto tail;
		if ((int)pw(0x474) != 0)
		{
			Vector4f pos;
			node->GetPos(pos);
			localF(32) = pos.y;
			if (parentChainIs1())
			{
				float args4050[4] = {localF(19), pos.x, pos.y, pos.z};
				ScriptThread::CurrentScriptNode = node;
				Helper_4D4050(thread, args4050);
				if (thread->HasCallStackRef())
					goto tail;
			}
		}
		local(33) = 1;
		{
			const float parentModeF = parent ? ParamWord(parent, 0x10) * 1.0f : 0.0f;
			node->_86B4B0(0xBB);
			const bool has3d0 = (int)pw(0x3D0) != 0;
			const uint32_t modeBits = *(const uint32_t*)&parentModeF;
			pw(0x418) = (has3d0 && modeBits != 1u) ? 1u : 0u;
		}
		local(34) = 1;
		{
			Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
			if ((int)pw(0x418) != 0 &&
			    linVel.x * linVel.x + linVel.y * linVel.y + linVel.z * linVel.z > 0.001f)
			{
				float trigBuf[4] = {0.0f, linVel.x, linVel.y, linVel.z};
				node->TriggerGlobalScript(0x1A6, trigBuf);
				localF(34) = trigBuf[0];
				if (thread->HasCallStackRef())
					goto tail;
			}
		}
		node->_86B4B0(0x2B);
		pw(0xE8) = 0;
		node->_86B4B0(0x2D);
		{
			DataType* const type369 = (DataType*)GlobalScriptsArray[369];
			uint32_t listWord = pw(0xF0);
			if (type369)
			{
				int* pp[1] = {(int*)&listWord};
				type369->PerformOperation(3, pp);
			}
		}
		node->_86B4B0(0x2E);
		{
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			uint32_t listWord = pw(0xF4);
			if (list65)
			{
				int* pp[1] = {(int*)&listWord};
				list65->PerformOperation(3, pp);
			}
		}
		{
			Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
			node->_86B4B0(0xDD);
			pf(0x4F8) = linVel.x;
			pf(0x4FC) = linVel.y;
			pf(0x500) = linVel.z;
			float testBuf[2] = {pf(0x468), 0.0f};
			ScriptThread::CurrentScriptNode = node;
			Helper_4E8C60(thread, testBuf);
			int grounded = 0;
			if (testBuf[0] != 0.0f)
			{
				grounded = 1;
			}
			else
			{
				testBuf[1] = pf(0x468);
				ScriptThread::CurrentScriptNode = node;
				Helper_4E8CE0(thread, testBuf);
				grounded = testBuf[0] != 0.0f ? 1 : 0;
			}
			*(uint8_t*)((char*)node + 0x240) = (unsigned char)grounded;
		}
		if (thread->HasCallStackRef())
			goto tail;
		if (pf(0x118) == 0.0f)
		{
			uint32_t trigWord = *(const uint32_t*)&localF(19);
			node->TriggerScript(0x45, 0xBB, (const uint8_t*)&trigWord);
			local(35) = (int)trigWord;
			if (thread->HasCallStackRef())
				goto tail;
		}
		else
		{
			local(35) = 0;
		}
		if (local(35) == 0 || (int)pw(0x144) != 0 || (int)pw(0x418) != 0)
		{
			node->_86B4B0(0x14);
			pw(0x8C) = 0;
		}
		else
		{
			float arg164 = 0.0f;
			*(uint32_t*)&arg164 = 1u;
			ScriptThread::CurrentScriptNode = node;
			Helper_4D8420(thread, (int*)&arg164);
			if (thread->HasCallStackRef())
				goto tail;
			ScriptThread::CurrentScriptNode = node;
			Helper_4D3BF0(thread, &arg164);
			if (arg164 != 0.0f)
			{
				node->_86B4B0(0x1D);
				pw(0xB0) += 1;
			}
			if ((int)pw(0xA8) != 0 && pf(0xAC) <= pf(0xA4) && pf(0xA4) != pf(0xAC))
			{
				node->_86B4B0(0x1B);
				pw(0xA8) = 0;
				node->_86B4B0(0x1A);
				pf(0xA4) = 0.0f;
			}
			{
				Vector4f upVec;
				tBuiltin->GetUpVector(upVec);
				float conv[4] = {upVec.x, upVec.y, upVec.z, upVec.a};
				node->ConvertDirectionToWorldSpace((int*)conv);
				if (conv[1] < 0.0f)
				{
					const float powVal = Helper_465E90(2.0f, -Scene::RealTimePassed * 0.5f);
					localF(36) = powVal;
					Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
					Vector4f scaled(linVel.x * powVal, linVel.y * powVal, linVel.z * powVal, 0.0f);
					VehicleOf(node)->SetLinearVelocity_500C20(scaled);
				}
			}
			if (local(35) == 2 || local(35) == 3)
			{
				node->_86B4B0(0x14);
				pw(0x8C) += 1;
				local(33) = 0;
				{
					float tbuf[2] = {0.0f, pf(0x46C)};
					ScriptThread::CurrentScriptNode = node;
					Helper_4E8C60(thread, tbuf);
					bool bothZero = tbuf[0] == 0.0f;
					if (bothZero)
					{
						tbuf[1] = pf(0x46C);
						ScriptThread::CurrentScriptNode = node;
						Helper_4E8CE0(thread, tbuf);
						bothZero = tbuf[0] == 0.0f;
					}
					if (bothZero)
						local(16) = 0;
				}
				if ((int)pw(0x8C) > 3)
				{
					Vector4f zeroVec;
					tBuiltin->GetZeroVector(zeroVec);
					VehicleOf(node)->SetLinearVelocity_500C20(zeroVec);
					Vector4f zeroVec2;
					tBuiltin->GetZeroVector(zeroVec2);
					VehicleOf(node)->SetAngularVelocity_932560(zeroVec2);
					node->_86B4B0(0x14);
					pw(0x8C) = 0;
				}
				int countBuf[1] = {0};
				parent->Contacts(countBuf);
				if (countBuf[0] > 0)
				{
					float nbuf[4] = {0.0f, 0.0f, 0.0f, 0.0f};
					int cargs[4] = {0, 0, 0, 0};
					parent->GetContactNormal(cargs);
					localF(38) = *(const float*)&cargs[0];
					localF(39) = *(const float*)&cargs[1];
					localF(40) = 0.0f;
					(void)nbuf;
					if (localF(39) > -0.1f)
					{
						Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
						Vector4f upVec;
						tBuiltin->GetUpVector(upVec);
						const float dot = localF(38) * upVec.x + localF(39) * upVec.y +
						                  localF(40) * upVec.z;
						Vector4f corrected(linVel.x - (localF(38) - upVec.x * dot),
						                   linVel.y - (localF(39) - upVec.y * dot),
						                   linVel.z - (localF(40) - upVec.z * dot), 0.0f);
						VehicleOf(node)->SetLinearVelocity_500C20(corrected);
					}
					local(37) = 1;
					for (;;)
					{
						int cnt[1] = {0};
						parent->Contacts(cnt);
						if (local(37) > cnt[0] - 1)
							break;
						int nArgs[4] = {local(37), 0, 0, 0};
						parent->GetContactNormal(nArgs);
						localF(38) = *(const float*)&nArgs[0];
						localF(39) = *(const float*)&nArgs[1];
						if (thread->HasCallStackRef())
							goto tail;
						if (localF(39) > -0.1f)
						{
							Vector4f upVec;
							tBuiltin->GetUpVector(upVec);
							const float dot = localF(38) * upVec.x + localF(39) * upVec.y +
							                  localF(40) * upVec.z;
							float proj[3] = {upVec.x * dot, upVec.y * dot, upVec.z * dot};
							Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
							Vector4f corrected(linVel.x - (localF(38) - proj[0]),
							                   linVel.y - (localF(39) - proj[1]),
							                   linVel.z - (localF(40) - proj[2]), 0.0f);
							VehicleOf(node)->SetLinearVelocity_500C20(corrected);
						}
						local(37) += 1;
					}
					if (thread->HasCallStackRef())
						goto tail;
				}
				if ((int)pw(0x474) != 0)
				{
					Vector4f pos;
					node->GetPos(pos);
					node->SetPos(Vector4f(pos.x, localF(32), pos.z, 0.0f));
					node->_86B4B0(0xCB);
					pf(0x480) = localF(32);
				}
				if (bikeByte != 0)
				{
					float o1[4] = {localF(21), localF(22), localF(23), localF(24)};
					node->SetOrient(*(Orientation*)o1);
					float o2[4] = {localF(25), localF(26), localF(27), localF(28)};
					node->SetOrient(*(Orientation*)o2);
				}
			}
			else
			{
				node->_86B4B0(0x14);
				pw(0x8C) = 0;
			}
		}
		node->_86B4B0(0x2B);
		pw(0xE8) = 1;
		node->_86B4B0(199);
		pw(0x470) = 1;
		node->_86B4B0(0x13);
		pw(0x88) = 1;
		{
			Orientation o;
			VehicleOf(node)->GetOrientationT_4CEFA0(o);
			float q[4] = {o.x, o.y, o.z, o.w};
			const float inv = 1.0f / sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
			q[0] *= inv;
			q[1] *= inv;
			q[2] *= inv;
			q[3] *= inv;
			VehicleOf(node)->SetOrientationT_4CEFD0(*(Orientation*)q);
			Orientation o2;
			node->GetOrient(o2);
			float q2[4] = {o2.x, o2.y, o2.z, o2.w};
			const float inv2 = 1.0f / sqrtf(q2[0] * q2[0] + q2[1] * q2[1] + q2[2] * q2[2] + q2[3] * q2[3]);
			q2[0] *= inv2;
			q2[1] *= inv2;
			q2[2] *= inv2;
			q2[3] *= inv2;
			node->SetOrient(*(Orientation*)q2);
		}
		node->_86B4B0(4);
		pw(0x4C) = 0;
		if (parentChainIs1())
		{
			node->_86B4B0(0xAC);
			pf(0x3C0) = pf(0x80);
			node->_86B4B0(0xAB);
			pf(0x3BC) = pf(0x84);
		}
		else
		{
			node->_86B4B0(0xAC);
			pf(0x3C0) = pf(0x78);
			node->_86B4B0(0xAB);
			pf(0x3BC) = pf(0x7C);
		}
		node->_86B4B0(0xAD);
		pw(0x3C4) = 1;
		node->TriggerGlobalScript(0x157, nullptr);
		if (thread->HasCallStackRef())
			goto tail;
		if (bikeByte == 0)
		{
			Vector4f angVel;
			VehicleOf(node)->GetAngularVelocity_932530(angVel);
			float copyBuf[4] = {angVel.x, angVel.y, angVel.z, angVel.a};
			Helper_484ED0(copyBuf, (const float*)&angVel);
			if (angVel.x * angVel.x + angVel.y * angVel.y + angVel.z * angVel.z > 5.0f)
			{
				float n[3] = {angVel.x, angVel.y, angVel.z};
				const float len = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
				if (len != 0.0f)
				{
					n[0] /= len;
					n[1] /= len;
					n[2] /= len;
				}
				Vector4f scaled(n[0] * 2.24f, n[1] * 2.24f, n[2] * 2.24f, 0.0f);
				VehicleOf(node)->SetAngularVelocity_932560(scaled);
				VehicleOf(node)->SetAngularVelocity_932560(angVel);
			}
			Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
			float copyBuf2[4] = {linVel.x, linVel.y, linVel.z, linVel.a};
			Helper_484ED0(copyBuf2, (const float*)&linVel);
			if (linVel.y > 10.0f)
			{
				Vector4f clamped(linVel.x, 10.0f, linVel.z, 0.0f);
				VehicleOf(node)->SetLinearVelocity_500C20(clamped);
			}
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_4D7A10(thread, nullptr);
			if (thread->HasCallStackRef())
				goto tail;
			if (pf(0x258) > 0.1f)
			{
				Vector4f angVel;
				VehicleOf(node)->GetAngularVelocity_932530(angVel);
				if (angVel.x * angVel.x + angVel.y * angVel.y + angVel.z * angVel.z > 2.0f)
				{
					float n[3] = {angVel.x, angVel.y, angVel.z};
					const float len = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
					if (len != 0.0f)
					{
						n[0] /= len;
						n[1] /= len;
						n[2] /= len;
					}
					VehicleOf(node)->SetAngularVelocity_932560(Vector4f(n[0], n[1], n[2], 0.0f));
				}
				Vector4f linVel = VehicleOf(node)->GetLinearVelocity_4CEEF0();
				float copyBuf[4] = {linVel.x, linVel.y, linVel.z, linVel.a};
				Helper_484ED0(copyBuf, (const float*)&linVel);
				if (linVel.x * linVel.x + linVel.y * linVel.y + linVel.z * linVel.z > 20.0f)
				{
					float n2[3] = {linVel.x, linVel.y, linVel.z};
					const float len2 = sqrtf(n2[0] * n2[0] + n2[1] * n2[1] + n2[2] * n2[2]);
					if (len2 != 0.0f)
					{
						n2[0] /= len2;
						n2[1] /= len2;
						n2[2] /= len2;
					}
					Vector4f scaled(n2[0] * 4.0f, n2[1] * 4.0f, n2[2] * 4.0f, 0.0f);
					Helper_484ED0((float*)&scaled, (const float*)&linVel);
					VehicleOf(node)->SetLinearVelocity_500C20(linVel);
				}
			}
		}
		if ((int)pw(0x470) != 2)
		{
			float bufA[2] = {0.0f, pf(0x46C)};
			ScriptThread::CurrentScriptNode = node;
			Helper_4E8CE0(thread, bufA);
			float bufB[2] = {0.0f, pf(0x46C)};
			ScriptThread::CurrentScriptNode = node;
			Helper_4E8C60(thread, bufB);
			if (bufA[0] == 0.0f && bufB[0] == 0.0f)
			{
				if ((int)pw(0x208) < 1)
				{
					node->_86B4B0(0x61);
					pw(0x208) += 1;
				}
				else
				{
					node->_86B4B0(4);
					pw(0x4C) = 0;
					Vector4f wp;
					if (parent)
						parent->GetWorldPos(wp);
					VehicleOf(parent)->SetPositionT_4CF040(wp);
					if (thread->HasCallStackRef())
						goto tail;
					float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
					if (parent)
						parent->GetWorldOrient((int*)wo);
					VehicleOf(parent)->SetOrientationT_4CEFD0(*(Orientation*)wo);
					if (thread->HasCallStackRef())
						goto tail;
					node->_86B4B0(199);
					pw(0x470) = 2;
					node->_86B4B0(0xAC);
					pf(0x3C0) = pf(0x80);
					node->_86B4B0(0xAB);
					pf(0x3BC) = pf(0x84);
					node->_86B4B0(0x61);
					pw(0x208) = 0;
					const bool bVar9 = !((int)pw(0xA8) == 0 && bikeByte == 0);
					if (parentChainIs1() && bVar9)
					{
						Vector4f angVel;
						VehicleOf(node)->GetAngularVelocity_932530(angVel);
						Vector4f upVec;
						tBuiltin->GetUpVector(upVec);
						const float dot = angVel.x * upVec.x + angVel.y * upVec.y + angVel.z * upVec.z;
						Vector4f proj(upVec.x * dot, upVec.y * dot, upVec.z * dot, 0.0f);
						Helper_484ED0((float*)&proj, (const float*)&angVel);
						VehicleOf(node)->SetAngularVelocity_932560(proj);
						Vector4f parentPos;
						if (parent)
							parent->GetWorldPos(parentPos);
						VehicleOf(node)->SetAngularVelocity_932560(parentPos);
						if (bikeByte == 0)
						{
							Vector4f angVel2;
							VehicleOf(node)->GetAngularVelocity_932530(angVel2);
							Vector4f rightVec;
							tBuiltin->GetRightVector(rightVec);
							float conv[4] = {rightVec.x, rightVec.y, rightVec.z, rightVec.a};
							node->ConvertDirectionToWorldSpace((int*)conv);
							Vector4f result(angVel2.x + conv[0] * 0.35f,
							                angVel2.y + conv[1] * 0.35f,
							                angVel2.z + conv[2] * 0.35f, 0.0f);
							Helper_484ED0((float*)&result, (const float*)&angVel2);
							VehicleOf(node)->SetAngularVelocity_932560(result);
							if (thread->HasCallStackRef())
								goto tail;
						}
					}
				}
			}
		}
		if ((int)pw(0x4C) != 0)
		{
			float outGround = 0.0f;
			ScriptThread::CurrentScriptNode = node;
			Helper_4F45F0(thread, (uint32_t*)&outGround);
			localF(44) = outGround;
			if (thread->HasCallStackRef())
				goto tail;
			const float abs378 = fabsf(pf(0x378));
			Vector4f frontVel;
			VehicleOf(node)->GetFrontPointVelocity_4CF390(frontVel);
			bool condB = false;
			if (!(abs378 <= 0.1f || bikeByte != 0 || (int)pw(0x3A8) == 0))
			{
				if (frontVel.y > pf(0x170))
					condB = true;
			}
			local(45) = condB ? 1 : 0;
			bool condC = !(pf(0x204) < pf(0x180) * 2.0f * pf(0x9C) || bikeByte != 0 ||
			               pf(0x180) <= 0.0f);
			local(46) = condC ? 1 : 0;
			const int parentMode2 = parent ? (int)ParamWord(parent, 0x10) : 0;
			if (parentMode2 == 0xC || parentMode2 == 0x15 || parentMode2 == 0x16 ||
			    parentMode2 == 0x1E)
				local(45) = 0;
			if (localF(44) != 0.0f || local(45) != 0 || local(46) != 0)
			{
				node->_86B4B0(4);
				pw(0x4C) = 0;
				node->_86B4B0(0x60);
				pf(0x204) = 0.0f;
				node->_86B4B0(199);
				pw(0x470) = 3;
				Vector4f wp;
				if (parent)
					parent->GetWorldPos(wp);
				VehicleOf(parent)->SetPositionT_4CF040(wp);
				if (thread->HasCallStackRef())
					goto tail;
				float wo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
				if (parent)
					parent->GetWorldOrient((int*)wo);
				VehicleOf(parent)->SetOrientationT_4CEFD0(*(Orientation*)wo);
				if (thread->HasCallStackRef())
					goto tail;
				node->_86B4B0(0xAC);
				pf(0x3C0) = pf(0x80);
				node->_86B4B0(0xAB);
				pf(0x3BC) = pf(0x84);
				float out184 = 0.0f;
				ScriptThread::CurrentScriptNode = node;
				Helper_4F45F0(thread, (uint32_t*)&out184);
				Vector4f angVel;
				VehicleOf(node)->GetAngularVelocity_932530(angVel);
				float copyBuf[4] = {angVel.x, angVel.y, angVel.z, angVel.a};
				Helper_484ED0(copyBuf, (const float*)&angVel);
				if (out184 == 0.0f && (int)pw(0x3A8) != 0)
				{
					Vector4f parentPos;
					if (parent)
						parent->GetWorldPos(parentPos);
					if (sqrtf(parentPos.x * parentPos.x + parentPos.y * parentPos.y +
					          parentPos.z * parentPos.z) < 2.0f)
					{
						Vector4f angVel2;
						VehicleOf(node)->GetAngularVelocity_932530(angVel2);
						Vector4f scaled(angVel2.x * pf(0x98) * 2.0f, angVel2.y * pf(0x98) * 2.0f,
						                angVel2.z * pf(0x98) * 2.0f, 0.0f);
						Helper_484ED0((float*)&scaled, (const float*)&angVel2);
						VehicleOf(node)->SetAngularVelocity_932560(parentPos);
						Vector4f angVel3;
						VehicleOf(node)->GetAngularVelocity_932530(angVel3);
						Vector4f upVec;
						tBuiltin->GetUpVector(upVec);
						float conv[4] = {upVec.x, upVec.y, upVec.z, upVec.a};
						node->ConvertDirectionToWorldSpace((int*)conv);
						const float dot = conv[0] * angVel3.x + conv[1] * angVel3.y +
						                  conv[2] * angVel3.z;
						Vector4f proj(conv[0] * dot, conv[1] * dot, conv[2] * dot, 0.0f);
						Helper_484ED0((float*)&proj, (const float*)&angVel3);
						VehicleOf(node)->SetAngularVelocity_932560(proj);
						if (thread->HasCallStackRef())
							goto tail;
					}
				}
			}
		}
		if (local(33) != 0 && parentChainIs1())
		{
			float dtArg = (local(18) == 0)
				? localF(19)
				: (CommonScriptNode && CommonScriptNode->m_Parameters
					? *(const float*)&CommonScriptNode->m_Parameters[0x48 / sizeof(uint32_t)] : 0.0f);
			ScriptThread::CurrentScriptNode = node;
			Helper_4D18D0(thread, &dtArg);
			if (thread->HasCallStackRef())
				goto tail;
		}
		if (!parent || (int)ParamWord(parent, 0x10) != 2)
		{
			float trigBuf[4] = {localF(19), pf(0x104), pf(0x108), pf(0x10C)};
			node->TriggerScript(0x4B, 0xC3, (const uint8_t*)trigBuf);
			if (thread->HasCallStackRef())
				goto tail;
		}
		node->_86B4B0(0x13);
		pw(0x88) = 0;
		if ((int)pw(0x4C) == 0)
		{
			local(16) = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_4F4960(thread, nullptr);
			if (thread->HasCallStackRef())
				goto tail;
		}
		node->_86B4B0(0x13);
		pw(0x88) = 0;

	tail:
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("car_move_ctrl", "OverdoseVehicle", false, true);
		inst->AddMember(0x6fa, (char*)"2", 0);
		inst->AddMember(0x78, (char*)"3.000000", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0x6fb, (char*)"false", 0);
		inst->AddMember(0x622, (char*)"true", 0);
		inst->AddMember(0x65d, (char*)"12000.000000", 0);
		inst->AddMember(0x65e, nullptr, 0);
		inst->AddMember(0x6fc, (char*)"0.785000", 0);
		inst->AddMember(0x6fd, (char*)"0.174000", 0);
		inst->AddMember(0x6fe, (char*)"10.000000", 0);
		inst->AddMember(0x672, (char*)"12000.000000", 0);
		inst->AddMember(0x6ff, (char*)"1.000000", 0);
		inst->AddMember(0x65f, (char*)"6000.000000", 0);
		inst->AddMember(0x660, nullptr, 0);
		inst->AddMember(0x65b, (char*)"189.000000", 0);
		inst->AddMember(0x700, nullptr, 0);
		inst->AddMember(0x701, nullptr, 0);
		inst->AddMember(0x6b2, nullptr, 0);
		inst->AddMember(0x6b4, nullptr, 0);
		inst->AddMember(0x702, (char*)"false", 0);
		inst->AddMember(0x703, (char*)"0", 0);
		inst->AddMember(0x6ee, nullptr, 0);
		inst->AddMember(0x704, nullptr, 0);
		inst->AddMember(0x705, (char*)"1.000000", 0);
		inst->AddMember(0x706, (char*)"1.000000", 0);
		inst->AddMember(0x707, (char*)"0.000000", 0);
		inst->AddMember(0x708, nullptr, 0);
		inst->AddMember(0x709, (char*)"false", 0);
		inst->AddMember(0x70a, (char*)"1.000000", 0);
		inst->AddMember(0x70b, (char*)"0", 0);
		inst->AddMember(0x70c, nullptr, 0);
		inst->AddMember(0x70d, nullptr, 0);
		inst->AddMember(0x70e, nullptr, 0);
		inst->AddMember(0x70f, nullptr, 0);
		inst->AddMember(0x710, nullptr, 0);
		inst->AddMember(0x711, nullptr, 0);
		inst->AddMember(0x712, nullptr, 0);
		inst->AddMember(0x713, (char*)"5.000000", 0);
		inst->AddMember(0x714, nullptr, 0);
		inst->AddMember(0x6b1, (char*)"false", 0);
		inst->AddMember(0x715, (char*)"0.174000", 0);
		inst->AddMember(0x716, (char*)"1.000000", 0);
		inst->AddMember(0x717, (char*)"1.000000", 0);
		inst->AddMember(0x718, (char*)"false", 0);
		inst->AddMember(0x719, nullptr, 0);
		inst->AddMember(0x71a, nullptr, 0);
		inst->AddMember(0x71b, nullptr, 0);
		inst->AddMember(0x71c, nullptr, 0);
		inst->AddMember(0x71d, (char*)"0.000000", 0);
		inst->AddMember(0x71e, (char*)"0", 0);
		inst->AddMember(0x6c9, nullptr, 0);
		inst->AddMember(0x71f, (char*)"1.000000", 0);
		inst->AddMember(0x720, (char*)"0.000000", 0);
		inst->AddMember(0x721, (char*)"false", 0);
		inst->AddMember(0x722, (char*)"0.500000", 0);
		inst->AddMember(0x723, nullptr, 0);
		inst->AddMember(0x724, nullptr, 0);
		inst->AddMember(0x725, nullptr, 0);
		inst->AddMember(0x726, nullptr, 0);
		inst->AddMember(0x727, nullptr, 0);
		inst->AddMember(0x728, nullptr, 0);
		inst->AddMember(0x729, nullptr, 0);
		inst->AddMember(0x60f, (char*)"false", 0);
		inst->AddMember(0x72a, nullptr, 0);
		inst->AddMember(0x72b, nullptr, 0);
		inst->AddMember(0x72c, nullptr, 0);
		inst->AddMember(0x72d, nullptr, 0);
		inst->AddMember(0x65c, nullptr, 0);
		inst->AddMember(0x191, (char*)"1000.000000", 0);
		inst->AddMember(0x72e, nullptr, 0);
		inst->AddMember(0x72f, nullptr, 0);
		inst->AddMember(0x730, nullptr, 0);
		inst->AddMember(0x731, nullptr, 0);
		inst->AddMember(0x732, nullptr, 0);
		inst->AddMember(0x733, nullptr, 0);
		inst->AddMember(0x734, nullptr, 0);
		inst->AddMember(0x735, (char*)"0.000000", 0);
		inst->AddMember(0x736, (char*)"3.000000", 0);
		inst->AddMember(0x737, nullptr, 0);
		inst->AddMember(0x246, (char*)"0.000000", 0);
		inst->AddMember(0x738, nullptr, 0);
		inst->AddMember(0x739, nullptr, 0);
		inst->AddMember(0x73a, nullptr, 0);
		inst->AddMember(0x73b, nullptr, 0);
		inst->AddMember(0x73c, nullptr, 0);
		inst->AddMember(0x6a2, nullptr, 0);
		inst->AddMember(0x6a3, nullptr, 0);
		inst->AddMember(0x6a4, nullptr, 0);
		inst->AddMember(0x73d, (char*)"true", 0);
		inst->AddMember(0x73e, nullptr, 0);
		inst->AddMember(0x60a, nullptr, 0);
		inst->AddMember(0x60b, nullptr, 0);
		inst->AddMember(0x61a, nullptr, 0);
		inst->AddMember(0x61b, nullptr, 0);
		inst->AddMember(0x6c5, nullptr, 0);
		inst->AddMember(0x697, nullptr, 0);
		inst->AddMember(0x73f, (char*)"0.000000", 0);
		inst->AddMember(0x740, (char*)"0", 0);
		inst->AddMember(0x741, (char*)"0.000000", 0);
		inst->AddMember(0x742, nullptr, 0);
		inst->AddMember(0x743, nullptr, 0);
		inst->AddMember(0x744, nullptr, 0);
		inst->AddMember(0x745, nullptr, 0);
		inst->AddMember(0x746, nullptr, 0);
		inst->AddMember(0x747, nullptr, 0);
		inst->AddMember(0x748, (char*)"1.800000", 0);
		inst->AddMember(0x749, (char*)"0.000000", 0);
		inst->AddMember(0x74a, (char*)"0.000000", 0);
		inst->AddMember(0x74b, (char*)"0.000000", 0);
		inst->AddMember(0x74c, (char*)"0.000000", 0);
		inst->AddMember(0x74d, (char*)"0.800000", 0);
		inst->AddMember(0x74e, (char*)"0.500000", 0);
		inst->AddMember(0x74f, (char*)"0.000000", 0);
		inst->AddMember(0x750, (char*)"0.100000", 0);
		inst->AddMember(0x751, (char*)"false", 0);
		inst->AddMember(0x752, nullptr, 0);
		inst->AddMember(0x753, nullptr, 0);
		inst->AddMember(0x754, nullptr, 0);
		inst->AddMember(0x755, (char*)"false", 0);
		inst->AddMember(0x756, (char*)"0", 0);
		inst->AddMember(0x757, nullptr, 0);
		inst->AddMember(0x758, nullptr, 0);
		inst->AddMember(0x759, nullptr, 0);
		inst->AddMember(0x75a, nullptr, 0);
		inst->AddMember(0x75b, nullptr, 0);
		inst->AddMember(0x75c, nullptr, 0);
		inst->AddMember(0x665, nullptr, 0);
		inst->AddMember(0x67e, nullptr, 0);
		inst->AddMember(0x67f, nullptr, 0);
		inst->AddMember(0x680, nullptr, 0);
		inst->AddMember(0x75d, nullptr, 0);
		inst->AddMember(0x75e, nullptr, 0);
		inst->AddMember(0x75f, nullptr, 0);
		inst->AddMember(0x760, nullptr, 0);
		inst->AddMember(0x761, nullptr, 0);
		inst->AddMember(0x762, nullptr, 0);
		inst->AddMember(0x763, nullptr, 0);
		inst->AddMember(0x764, nullptr, 0);
		inst->AddMember(0x765, nullptr, 0);
		inst->AddMember(0x766, nullptr, 0);
		inst->AddMember(0x767, (char*)"false", 0);
		inst->AddMember(0x768, (char*)"1.000000", 0);
		inst->AddMember(0x769, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x76a, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x76b, (char*)"false", 0);
		inst->AddMember(0x76c, nullptr, 0);
		inst->AddMember(0x76d, nullptr, 0);
		inst->AddMember(0x76e, (char*)"0.950000", 0);
		inst->AddMember(0x76f, (char*)"0.100000", 0);
		inst->AddMember(0x770, (char*)"0.600000", 0);
		inst->AddMember(0x771, (char*)"0.100000", 0);
		inst->AddMember(0x772, nullptr, 0);
		inst->AddMember(0x6a7, nullptr, 0);
		inst->AddMember(0x671, (char*)"12000.000000", 0);
		inst->AddMember(0x773, (char*)"false", 0);
		inst->AddMember(0x69e, nullptr, 0);
		inst->AddMember(0x66d, (char*)"0.000000", 0);
		inst->AddMember(0x10e, (char*)"0.000000", 0);
		inst->AddMember(0x774, (char*)"1.000000", 0);
		inst->AddMember(0x61d, nullptr, 0);
		inst->AddMember(0x6a0, (char*)"0.000000", 0);
		inst->AddMember(0x609, nullptr, 0);
		inst->AddMember(0x6a1, (char*)"0.000000", 0);
		inst->AddMember(0x661, nullptr, 0);
		inst->AddMember(0x663, (char*)"0.000000", 0);
		inst->AddMember(0x662, nullptr, 0);
		inst->AddMember(0x664, (char*)"0.000000", 0);
		inst->AddMember(0x65a, nullptr, 0);
		inst->AddMember(0x60d, nullptr, 0);
		inst->AddMember(0x775, nullptr, 0);
		inst->AddMember(0x776, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x6b5, (char*)"1.000000", 0);
		inst->AddMember(0x6b3, (char*)"1.000000", 0);
		inst->AddMember(0x777, (char*)"false", 0);
		inst->AddMember(0x778, nullptr, 0);
		inst->AddMember(0x779, (char*)"0.000000", 0);
		inst->AddMember(0x63e, nullptr, 0);
		inst->AddMember(0x6d5, nullptr, 0);
		inst->AddMember(0x77a, nullptr, 0);
		inst->AddMember(0x77b, nullptr, 0);
		inst->AddMember(0x77c, nullptr, 0);
		inst->AddMember(0x60c, (char*)"0.000000", 0);
		inst->AddMember(0x77d, (char*)"0.000000", 0);
		inst->AddMember(0x77e, (char*)"0.000000", 0);
		inst->AddMember(0x77f, (char*)"0.300000", 0);
		inst->AddMember(0x780, nullptr, 0);
		inst->AddMember(0x781, nullptr, 0);
		inst->AddMember(0x6b6, nullptr, 0);
		inst->AddMember(0x782, nullptr, 0);
		inst->AddMember(0x783, nullptr, 0);
		inst->AddMember(0x784, (char*)"false", 0);
		inst->AddMember(0x785, (char*)"false", 0);
		inst->AddMember(0x786, nullptr, 0);
		inst->AddMember(0x787, nullptr, 0);
		inst->AddMember(0x788, nullptr, 0);
		inst->AddMember(0x789, (char*)"31.400000", 0);
		inst->AddMember(0x78a, (char*)"20.000000", 0);
		inst->AddMember(0x78b, (char*)"0.030000", 0);
		inst->AddMember(0x78c, (char*)"0.100000", 0);
		inst->AddMember(0x620, (char*)"0", 0);
		inst->AddMember(0x78d, nullptr, 0);
		inst->AddMember(0x78e, nullptr, 0);
		inst->AddMember(0x78f, nullptr, 0);
		inst->AddMember(0x790, nullptr, 0);
		inst->AddMember(0x791, (char*)"10.000000", 0);
		inst->AddMember(0x792, (char*)"0.000000", 0);
		inst->AddMember(0x793, (char*)"false", 0);
		inst->AddMember(0x794, (char*)"true", 0);
		inst->AddMember(0x795, nullptr, 0);
		inst->AddMember(0x796, (char*)"false", 0);
		inst->AddMember(0x797, nullptr, 0);
		inst->AddMember(0x798, nullptr, 0);
		inst->AddMember(0x799, nullptr, 0);
		inst->AddMember(0x79a, nullptr, 0);
		inst->AddMember(0x79b, nullptr, 0);
		inst->AddMember(0x79c, nullptr, 0);
		inst->AddMember(0x79d, (char*)"false", 0);
		inst->AddMember(0x79e, (char*)"false", 0);
		inst->AddMember(0x690, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0x79f, nullptr, 0);
		inst->AddMember(0x7a0, nullptr, 0);
		inst->AddMember(0x7a1, (char*)"false", 0);
		inst->AddMember(0x7a2, (char*)"0", 0);
		inst->AddMember(0x7a3, (char*)"false", 0);
		inst->AddMember(0x7a4, (char*)"0.000000", 0);
		inst->AddMember(0x7a5, (char*)"false", 0);
		inst->AddMember(0x7a6, (char*)"false", 0);
		inst->SetField60(&Handler_4DB730);
		inst->AddMethod(0xc0, &Handler_4DB730, &State_4DEB50);
		inst->AddMethod(0xc1, &Handler_4DB730, &State_4DF1F0);
		inst->AddMethod(0x11e, &Handler_4EC0B0, &State_4F9BE0);
		inst->AddMethod(0x12c, &Handler_4DB730, &State_4DD4D0);
		inst->AddMethod(0x13a, &Handler_4DB730, &State_4FF270);
		inst->AddMethod(0x13b, &Handler_4DB730, &State_4DE660);
		inst->AddMethod(0x13c, &Handler_4DB730, &State_4DB8A0);
		inst->AddMethod(0x13d, &Handler_4DB730, &State_4F9AB0);
		inst->AddMethod(0x15b, &Handler_4F5070, &State_4F50E0);
		inst->AddMethod(0x15f, &Handler_4DB730, &State_4DC350);
		inst->AddMethod(0x175, &Handler_4DB730, &State_4E94C0);
		inst->AddMethod(0x179, &Handler_4EC0B0, &State_4F9C30);
		inst->AddMethod(0x187, &Handler_4DB730, &State_4DC050);
		inst->AddMethod(0x18b, &Handler_4DB730, &State_4DC210);
		inst->AddMethod(0x1a0, &Handler_4DB730, &State_4DC5F0);
		inst->AddMethod(0x1a3, &Handler_4EC2A0, &State_4DF400);
		inst->AddMethod(0x1ae, &Handler_4DB730, &State_4DCC50);
		inst->AddMethod(0x1c8, &Handler_4DB730, &State_4DDE70);
		inst->AddMethod(0x1ca, &Handler_4EC2A0, &State_4ED920);
		inst->AddMethod(0x1cd, &Handler_4D8330, &State_4CF740);
		inst->AddMethod(0x1d0, &Handler_4DB730, &State_4DEA00);
		inst->AddMethod(0x1d2, &Handler_4EC2A0, &State_4F9C80);
		inst->AddMethod(0x1d3, &Handler_4DB730, &State_4E9420);
		inst->AddMethod(0x1d4, &Handler_4DB730, &State_4E9470);
		inst->AddMethod(0x1d5, &Handler_4DB730, &State_4DB880);
		inst->AddMethod(0x1d6, &Handler_4DB730, &State_4DBBE0);
		inst->AddMethod(0x1d7, &Handler_4DB730, &State_4DBC50);
		inst->AddMethod(0x1d8, &Handler_4DB730, &State_4DC310);
		inst->AddMethod(0x1d9, &Handler_4DB730, &State_4DC4F0);
		inst->AddMethod(0x1da, &Handler_4DB730, &State_4DE990);
		inst->AddMethod(0x1db, &Handler_4DB730, &State_4DEAF0);
		inst->AddMethod(0x1dc, &Handler_4DB730, &State_4DEB10);
		inst->AddMethod(0x1dd, &Handler_4EC0B0, &State_4DF2C0);
		inst->AddMethod(0x1de, &Handler_4EC2A0, &State_4ED230);
		inst->AddMethod(0x1de, &Handler_4D8330, &State_4F5270);
		inst->AddMethod(0x1df, &Handler_4EC2A0, &State_4DF710);
		inst->AddMethod(0x1e0, &Handler_4EC2A0, &State_4DF740);
		inst->AddMethod(0x1e1, &Handler_4EC2A0, &State_4DF770);
		inst->AddMethod(0x1e2, &Handler_4EC2A0, &State_4DF7A0);
		inst->AddMethod(0x1e3, &Handler_4EC2A0, &State_4DF7D0);
		inst->AddMethod(0x1e4, &Handler_4EC2A0, &State_4F59C0);
		inst->AddMethod(0x1e5, &Handler_4EC2A0, &State_4ED260);
		inst->AddMethod(0x1e6, &Handler_4EC2A0, &State_4DF800);
		inst->AddLocal(&Handler_4DB730, tTRUTH);
		inst->AddLocal(&Handler_4DB730, (DataType*)GlobalScriptsArray[334]);
		inst->AddLocal(&Handler_4DB730, tVECTOR);
		inst->AddLocal(&Handler_4DB730, tINTEGER);
		inst->AddLocal(&Handler_4DB730, tINTEGER);
		inst->AddLocal(&Handler_4DB730, tVECTOR);
		inst->AddLocal(&Handler_4DB730, tVECTOR);
		inst->AddLocal(&Handler_4DB730, tINTEGER);
		inst->AddLocal(&Handler_4DB730, tEntity);
		inst->AddLocal(&Handler_4DB730, tEntity);
		inst->AddLocal(&Handler_4DB730, tINTEGER);
		inst->AddLocal(&Handler_4DB730, tQUATERNION);
		inst->AddLocal(&Handler_4DB730, tEntity);
		inst->AddLocal(&Handler_4DB730, tTRUTH);
		inst->AddLocal(&Handler_4DB730, tINTEGER);
		inst->AddLocal(&Handler_4DB730, tEntity);
		inst->AddLocal(&Handler_4DB730, tINTEGER);
		inst->AddLocal(&Handler_4DB730, tEntity);
		inst->AddLocal(&Handler_4DB730, tINTEGER);
		inst->AddLocal(&Handler_4DB730, tINTEGER);
		inst->AddLocal(&Handler_4DB730, tINTEGER);
		inst->AddLocal(&Handler_4DB730, tEntity);
		inst->AddLocal(&Handler_4DB730, tNUMBER);
		inst->AddLocal(&Handler_4DB730, tEntity);
		inst->AddLocal(&Handler_4DB730, tINTEGER);
		inst->AddLocal(&Handler_4DB730, (DataType*)GlobalScriptsArray[381]);
		inst->AddLocal(&Handler_4DB730, tINTEGER);
		inst->AddLocal(&Handler_4DB730, tINTEGER);
		inst->AddLocal(&Handler_4DB730, tEntity);
		inst->AddLocal(&Handler_4DB730, tTRUTH);
		inst->AddLocal(&Handler_4DB730, tTRUTH);
		inst->AddLocal(&Handler_4DB730, tTRUTH);
		inst->AddLocal(&Handler_4DB730, tTRUTH);
		inst->AddLocal(&Handler_4DB730, tTRUTH);
		inst->AddLocal(&Handler_4DB730, tINTEGER);
		inst->AddLocal(&Handler_4DB730, tTRUTH);
		inst->AddLocal(&Handler_4DB730, tINTEGER);
		inst->AddLocal(&Handler_4DB730, tNUMBER);
		inst->AddLocal(&Handler_4DB730, tNUMBER);
		inst->AddLocal(&Handler_4DB730, tNUMBER);
		inst->AddLocal(&Handler_4DB730, tINTEGER);
		inst->AddLocal(&Handler_4DB730, tVECTOR);
		inst->AddLocal(&Handler_4DB730, tINTEGER);
		inst->AddLocal(&Handler_4EC0B0, tNUMBER);
		inst->AddLocal(&Handler_4F5070, nullptr);
		inst->AddLocal(&Handler_4D8330, nullptr);
		inst->AddLocal(&Local_4F52A0, tVECTOR);
		inst->AddLocal(&Handler_4EC2A0, tTRUTH);
		inst->AddLocal(&Handler_4EC2A0, tVECTOR);
		inst->AddLocal(&Handler_4EC2A0, tINTEGER);
		inst->AddLocal(&Handler_4EC2A0, tINTEGER);
		inst->AddLocal(&Handler_4EC2A0, tINTEGER);
		inst->AddLocal(&Handler_4EC2A0, tEntity);
		inst->AddLocal(&Handler_4EC2A0, tINTEGER);
		inst->AddLocal(&Handler_4EC2A0, tVECTOR);
		inst->AddLocal(&Handler_4EC2A0, tQUATERNION);
		inst->AddLocal(&Handler_4EC2A0, tINTEGER);
		inst->AddLocal(&Handler_4EC2A0, tSTRING);
		inst->AddLocal(&Handler_4EC2A0, tTRUTH);
		inst->AddLocal(&Handler_4EC2A0, tNUMBER);
		inst->AddLocal(&Handler_4EC2A0, tNUMBER);
		inst->AddLocal(&Handler_4EC2A0, tQUATERNION);
		inst->AddLocal(&Handler_4EC2A0, tQUATERNION);
		inst->AddLocal(&Handler_4EC2A0, tVECTOR);
		inst->AddLocal(&Handler_4EC2A0, tNUMBER);
		inst->AddLocal(&Handler_4EC2A0, tTRUTH);
		inst->AddLocal(&Handler_4EC2A0, tTRUTH);
		inst->AddLocal(&Handler_4EC2A0, tINTEGER);
		inst->AddLocal(&Handler_4EC2A0, tNUMBER);
		inst->AddLocal(&Handler_4EC2A0, tINTEGER);
		inst->AddLocal(&Handler_4EC2A0, tVECTOR);
		inst->AddLocal(&Handler_4EC2A0, tVECTOR);
		inst->AddLocal(&Handler_4EC2A0, tTRUTH);
		inst->AddLocal(&Handler_4EC2A0, tTRUTH);
		inst->AddLocal(&Handler_4EC2A0, tTRUTH);
		inst->AddLocal(&Handler_4EC2A0, tEntity);
		inst->AddLocal(&Handler_4EC2A0, tEntity);
		inst->CalculateSize();
		return inst;
	};
};

car_move_ctrl::Create();
