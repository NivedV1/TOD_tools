class camera_system : public Scriptbaked
{
public:
	//  Purpose: float sine polynomial (@0x465AA0, callee-free leaf;
	//  native computes sinf(x) in ST0): sign/fold by pi, tiny-angle
	//  shortcut, else sign * r * poly(r^2). Used by the camera
	//  vertigo tilt in Helper_4C9DE0.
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
	//  sine leaf above; pairs with Helper_465AA0 for the vertigo
	//  half-angle rotation in Helper_4C9DE0.
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Purpose: quaternion slerp (@0x46C070, ECX = out buffer):
	//  interpolates q0 -> q1 by t (out[i] = q0[i]*f0 + q1[i]*f1,
	//  stored over the q1 buffer here), flipping q1's sign when the
	//  dot product is negative. Native uses CRT acos/sin
	//  polynomials (@0x465C80 and the @0x951640-range blocks);
	//  libm acosf/sinf substituted (documented deviation).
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

	//  Purpose: quat -> axis-angle extraction (@0x46BA10, ECX =
	//  quat): when -1 < w < 1, angle = 2*acos(w) and axis =
	//  xyz/sqrt(1-w*w) (axis[3] = w); otherwise angle = 0 and axis
	//  = (1,0,0,0). Native acos (@0x465C80) replaced by libm acosf
	//  (same deviation as Helper_46C070).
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

	//  Purpose: vec3 copy (@0x484ED0, ECX = dst): dst[0..2] =
	//  src[0..2] (fourth word untouched). Used for the
	//  converted-direction buffers in Helper_4C9DE0.
	static void Helper_484ED0(float* dst, const float* src)
	{
		dst[0] = src[0];
		dst[1] = src[1];
		dst[2] = src[2];
	}

	//  Purpose: read a vehicle's current velocity (@0x4C8AC0, ECX =
	//  vehicle node): copies the vec4 at vehicle+0x264
	//  (OverdoseVehicle::m_CurrentVelocity) into out4. Raw-offset
	//  copy because the polled node is typed Node* here; null
	//  vehicle zero-fills out4 (port-side guard, native dereferences).
	static void Helper_4C8AC0(Node* vehicle, float* out4)
	{
		if (!vehicle)
		{
			out4[0] = out4[1] = out4[2] = out4[3] = 0.0f;
			return;
		}
		const float* src = reinterpret_cast<const float*>((const char*)vehicle + 0x264);
		out4[0] = src[0];
		out4[1] = src[1];
		out4[2] = src[2];
		out4[3] = src[3];
	}

	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (bird_root SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (native passes an uninitialized stack slot; missing
	//  properties leave zero here, master_mission_ctrl precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll a vec3 property (@0x869E80 with a 3-word
	//  buffer): same getter as PollWord_869E80 into a zeroed float[3].
	static void PollVec3_869E80(Node* node, uint32_t propertyIndex, float* out3)
	{
		out3[0] = out3[1] = out3[2] = 0.0f;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)out3);
	}

	//  Purpose: poll a Node*-valued property (@0x86A6A0
	//  GetScriptEntityPropertyValue) and return it as a Node*.
	static Node* PollPropNode_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return (Node*)(uintptr_t)word;
	}

	//  Purpose: clamp a smoothing factor to [0,1] with the native
	//  branch pattern (negative/NaN -> 0, >1 -> 1): used for the
	//  RealTimePassed-scaled blends in Helper_4C8AF0/Helper_4C9DE0.
	static float Clamp01(float v)
	{
		if (0.0f <= v)
		{
			float r = 1.0f;
			if (v <= 1.0f)
				r = v;
			return r;
		}
		return 0.0f;
	}

	//  Script-local helper @0x4C99A0 (cdecl (thread, vec4); called by
	//  State_4CE000): _86B4B0(3), params+0x30..0x3C = vec[0..3]; local copy
	//  -> SetOrient (@88DB20); GetWorldOrient (@88CAE0) overwrites the
	//  local; _86B4B0(0x1F) (disasm-verified: all four params+0x10C..0x118
	//  words come from the GetWorldOrient output).
	static void Helper_4C99A0(ScriptThread*, const int* vec4)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(3);
		for (int i = 0; i < 4; ++i)
			parameters[(0x30 + i * 4) / sizeof(uint32_t)] = (uint32_t)vec4[i];

		int local[4] = {vec4[0], vec4[1], vec4[2], vec4[3]};
		node->SetOrient(*reinterpret_cast<Orientation*>(local));

		int quat[4] = {0, 0, 0, 0};
		node->GetWorldOrient(quat);

		node->_86B4B0(0x1F);
		for (int i = 0; i < 4; ++i)
			parameters[(0x10C + i * 4) / sizeof(uint32_t)] = (uint32_t)quat[i];
	}

	//  Script-local helper @0x4C9A70 (cdecl (thread, vec4); called by
	//  State_4CE040, objdump): local copy -> SetWorldOrient (@88E660
	//  wrapper copies vec to a stack temp, calls @87F240); bails when
	//  thread+0x3C set. Then GetOrient (@483680), normalize the quat
	//  (x87 length order w|z|y|x, 1.0f/len), SetOrient (@88DB20),
	//  _86B4B0(0x1F) + params+0x10C..0x118 = input vec[0..3], second
	//  GetOrient, _86B4B0(3) + params+0x30..0x3C = that orientation.
	static void Helper_4C9A70(ScriptThread* thread, const int* vec4)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		int buf[4] = {vec4[0], vec4[1], vec4[2], vec4[3]};
		node->SetWorldOrient(*reinterpret_cast<Orientation*>(buf));

		if (thread->HasCallStackRef())
			return;

		Orientation orient;
		node->GetOrient(orient);
		const float* of = (const float*)&orient;
		const float o0 = of[0], o1 = of[1], o2 = of[2], o3 = of[3];
		const float length = sqrtf(o3 * o3 + o2 * o2 + o1 * o1 + o0 * o0);
		const float inv = 1.0f / length;
		const float n0 = o0 * inv, n1 = o1 * inv, n2 = o2 * inv, n3 = o3 * inv;
		buf[0] = *(int*)&n0;
		buf[1] = *(int*)&n1;
		buf[2] = *(int*)&n2;
		buf[3] = *(int*)&n3;

		node->SetOrient(*reinterpret_cast<Orientation*>(buf));

		node->_86B4B0(0x1F);
		for (int i = 0; i < 4; ++i)
			parameters[(0x10C + i * 4) / sizeof(uint32_t)] = (uint32_t)vec4[i];

		Orientation orient2;
		node->GetOrient(orient2);
		node->_86B4B0(3);
		const float* of2 = (const float*)&orient2;
		for (int i = 0; i < 4; ++i)
			parameters[(0x30 + i * 4) / sizeof(uint32_t)] = *(uint32_t*)&of2[i];
	}

	//  Script-local helper @0x4C9C50 (cdecl (thread, buf); buf[0] = target
	//  node; called by State_4CE080, objdump): copies target GetPos
	//  (@483620) into the camera node at params+0xFC via SetPos
	//  (@88D6C0, w zeroed) and target GetOrient (@483680) via SetOrient
	//  (@88DB20); then three times re-reads target GetPos and stores it
	//  journaled into vec3 slots params+0x70 (_86B4B0(8)), params+0x94
	//  (_86B4B0(0xB)), params+0x7C (_86B4B0(9)).
	static void Helper_4C9C50(ScriptThread*, const int* buf)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* target = (Node*)(uintptr_t)(uint32_t)buf[0];
		Node* camera = (Node*)(uintptr_t)parameters[0xFC / sizeof(uint32_t)];

		Vector4f outPos;
		target->GetPos(outPos);
		Vector4f pos = outPos;
		((float*)&pos)[3] = 0.0f;
		camera->SetPos(pos);

		Orientation orient;
		target->GetOrient(orient);
		camera->SetOrient(orient);

		const int journals[3] = {8, 0xB, 9};
		const int offsets[3] = {0x70, 0x94, 0x7C};
		for (int k = 0; k < 3; ++k)
		{
			Vector4f p;
			target->GetPos(p);
			node->_86B4B0(journals[k]);
			const float* pf = (const float*)&p;
			for (int i = 0; i < 3; ++i)
				parameters[(offsets[k] + i * 4) / sizeof(uint32_t)] = *(uint32_t*)&pf[i];
		}
	}

	//  Script-local helper @0x4CE0B0 (cdecl (thread, buf); buf[0] =
	//  index; called by State_4CE2F0, objdump): list node =
	//  CacheScriptNode params[0x3E4]; CacheScriptNode->_86B4B0(0xD9);
	//  count = *(int*)(list+8) / *(int*)(GlobalScriptsArray[65]+0x24)
	//  (signed idiv); index >= count -> return. Element node =
	//  *(*(int**)(*(char**)(list+4)+4) + elemSize*index*4 bytes) after a
	//  second _86B4B0(0xD9); null -> return. Then reads float properties
	//  0x7B3..0x7B8 (@86A6A0 GetScriptEntityPropertyValue) off the element
	//  into params+0x140..0x154, each journaled _86B4B0(0x24..0x29) before
	//  its store; params+0x14C additionally gets _86B4B0(0x27) twice and
	//  is overwritten with 0.3f ([0x9B74EC]) after the 0x7B6 value.
	static void Helper_4CE0B0(ScriptThread*, const int* buf)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const int index = buf[0];

		char* type65 = (char*)GlobalScriptsArray[65];
		const int elemSize = *(int*)(type65 + 0x24);

		Node* listNode = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x3E4 / sizeof(uint32_t)];
		CacheScriptNode->_86B4B0(0xD9);
		if ((uintptr_t)listNode < 0x1000000 || elemSize == 0 || index < 0)
			return;
		auto* list = (std::vector<char>*)(uintptr_t)listNode;
		const int count = (int)(list->size() / ((size_t)elemSize * 4));
		if (index >= count)
			return;

		CacheScriptNode->_86B4B0(0xD9);
		Node* element = *(Node**)(list->data() + (size_t)elemSize * (size_t)index * 4);
		if (!element)
			return;

		float value = 0.0f;
		element->GetScriptEntityPropertyValue(0x7B3, (uint8_t*)&value);

		node->_86B4B0(0x24);
		*(float*)&parameters[0x140 / sizeof(uint32_t)] = value;
		element->GetScriptEntityPropertyValue(0x7B4, (uint8_t*)&value);

		node->_86B4B0(0x25);
		*(float*)&parameters[0x144 / sizeof(uint32_t)] = value;
		element->GetScriptEntityPropertyValue(0x7B5, (uint8_t*)&value);

		node->_86B4B0(0x26);
		*(float*)&parameters[0x148 / sizeof(uint32_t)] = value;
		element->GetScriptEntityPropertyValue(0x7B6, (uint8_t*)&value);

		node->_86B4B0(0x27);
		*(float*)&parameters[0x14C / sizeof(uint32_t)] = value;
		node->_86B4B0(0x27);
		*(float*)&parameters[0x14C / sizeof(uint32_t)] = 0.3f;
		element->GetScriptEntityPropertyValue(0x7B7, (uint8_t*)&value);

		node->_86B4B0(0x28);
		*(float*)&parameters[0x150 / sizeof(uint32_t)] = value;
		element->GetScriptEntityPropertyValue(0x7B8, (uint8_t*)&value);

		node->_86B4B0(0x29);
		*(float*)&parameters[0x154 / sizeof(uint32_t)] = value;
	}

	//  Purpose: reset the camera node to the pose stored in parameters
	//  (orientation params+0x10, position params+0x40) and re-snapshot
	//  world state back into parameters. Script-local helper @0x4C9770
	//  (cdecl (thread, 0); called by State_4CDFB0, objdump): SetOrient
	//  (@88DB20) from params+0x10 vec4; SetPos (@88D6C0, w=0) from
	//  params+0x40 vec3; GetWorldOrient (@88CAE0) -> params+0x10C
	//  (_86B4B0(0x1F)); gate thread+0x3C -> return; GetWorldPos
	//  (@88CA80) -> params+0x12C (_86B4B0(0x21)); gate -> return;
	//  _86B4B0(3) params+0x30 = params+0x10 vec4; _86B4B0(2)
	//  params+0x20 = params+0x10 vec4; _86B4B0(9) params+0x7C =
	//  params+0x70 vec3; _86B4B0(0xA) params+0x88 = params+0x40 vec3;
	//  _86B4B0(0x16) params+0xD8..0xE0 = (0,0,0) ([0x9B7084..8C]; the
	//  fourth zero at [0x9B7090] is loaded but never stored natively).
	static void Helper_4C9770(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		int orient[4] = {(int)parameters[0x10 / sizeof(uint32_t)],
		                 (int)parameters[0x14 / sizeof(uint32_t)],
		                 (int)parameters[0x18 / sizeof(uint32_t)],
		                 (int)parameters[0x1C / sizeof(uint32_t)]};
		node->SetOrient(*reinterpret_cast<Orientation*>(orient));

		uint32_t posWords[4] = {parameters[0x40 / sizeof(uint32_t)],
		                        parameters[0x44 / sizeof(uint32_t)],
		                        parameters[0x48 / sizeof(uint32_t)], 0};
		node->SetPos(*reinterpret_cast<Vector4f*>(posWords));

		int quat[4] = {0, 0, 0, 0};
		node->GetWorldOrient(quat);
		node->_86B4B0(0x1F);
		for (int i = 0; i < 4; ++i)
			parameters[(0x10C + i * 4) / sizeof(uint32_t)] = (uint32_t)quat[i];

		if (thread->HasCallStackRef())
			return;

		Vector4f wp;
		node->GetWorldPos(wp);
		node->_86B4B0(0x21);
		const float* wf = (const float*)&wp;
		for (int i = 0; i < 3; ++i)
			parameters[(0x12C + i * 4) / sizeof(uint32_t)] = *(uint32_t*)&wf[i];

		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(3);
		for (int i = 0; i < 4; ++i)
			parameters[(0x30 + i * 4) / sizeof(uint32_t)] = parameters[(0x10 + i * 4) / sizeof(uint32_t)];

		node->_86B4B0(2);
		for (int i = 0; i < 4; ++i)
			parameters[(0x20 + i * 4) / sizeof(uint32_t)] = parameters[(0x10 + i * 4) / sizeof(uint32_t)];

		node->_86B4B0(9);
		for (int i = 0; i < 3; ++i)
			parameters[(0x7C + i * 4) / sizeof(uint32_t)] = parameters[(0x70 + i * 4) / sizeof(uint32_t)];

		node->_86B4B0(0xA);
		for (int i = 0; i < 3; ++i)
			parameters[(0x88 + i * 4) / sizeof(uint32_t)] = parameters[(0x40 + i * 4) / sizeof(uint32_t)];

		node->_86B4B0(0x16);
		parameters[0xD8 / sizeof(uint32_t)] = 0;
		parameters[0xDC / sizeof(uint32_t)] = 0;
		parameters[0xE0 / sizeof(uint32_t)] = 0;
	}

	//  Purpose: smooth this node's orientation toward its target
	//  (params+0x20) and its smoothed position params+0x94 toward
	//  params+0x7C. Script-local helper @0x4C8AF0 (cdecl (thread, 0);
	//  called mid-flow by Helper_4C9DE0, REA + objdump): when mode
	//  params+0xEC == 1 and params+0xC8 < 2, halves the parent-world
	//  vs snapshot (params+0x168) orientation error via two quat
	//  products and a 0.5 slerp, SetWorldOrient (@88E660) the result,
	//  and snapshots GetOrient (@483680) into params+0x30
	//  (_86B4B0(3)). Always: slerps params+0x30 toward params+0x20 by
	//  clamp(params+0xB0 * RealTimePassed) into params+0x30
	//  (_86B4B0(3)), then blends params+0x94 vec3 toward params+0x7C
	//  by clamp(params+0xB8 * RealTimePassed) (_86B4B0(0xB)).
	static void Helper_4C8AF0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		const float paramB0 = paramF(0xB0);

		if ((int)paramW(0xEC) == 1 && (int)paramW(0xC8) < 2)
		{
			//  Parent world orientation (qw) and the snapshot quat
			//  at params+0x168; P = conj(snapshot) (x) qw (Hamilton
			//  product, REA term order preserved below).
			float qw[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			if (Node* parent = node->m_Parent)
			{
				int qwInt[4] = {0, 0, 0, 0};
				parent->GetWorldOrient(qwInt);
				for (int i = 0; i < 4; ++i)
					qw[i] = *(float*)&qwInt[i];
			}
			if (thread->HasCallStackRef())
				return;

			const float cs0 = -paramF(0x168), cs1 = -paramF(0x16C);
			const float cs2 = -paramF(0x170), cs3 = paramF(0x174);
			float rel[4];
			rel[0] = cs3 * qw[0] + qw[3] * cs0 + (qw[2] * cs1 - cs2 * qw[1]);
			rel[1] = qw[1] * cs3 + cs1 * qw[3] + (cs2 * qw[0] - qw[2] * cs0);
			rel[2] = qw[2] * cs3 + cs2 * qw[3] + (qw[1] * cs0 - cs1 * qw[0]);
			rel[3] = qw[3] * cs3 - (qw[0] * cs0 + qw[2] * cs2 + qw[1] * cs1);

			//  Halfway quat H = slerp(identity, rel, 0.5); the
			//  applied correction is R = qw (x) conj(H).
			const float ident[4] = {0.0f, 0.0f, 0.0f, 1.0f};
			Helper_46C070(ident, rel, 0.5f);
			const float ch0 = -rel[0], ch1 = -rel[1], ch2 = -rel[2], ch3 = rel[3];
			float result[4];
			result[0] = qw[3] * ch0 + ch3 * qw[0] + (ch2 * qw[1] - qw[2] * ch1);
			result[1] = ch1 * qw[3] + qw[1] * ch3 + (qw[2] * ch0 - ch2 * qw[0]);
			result[2] = ch2 * qw[3] + qw[2] * ch3 + (ch1 * qw[0] - qw[1] * ch0);
			result[3] = ch3 * qw[3] - (qw[0] * ch0 + qw[2] * ch2 + qw[1] * ch1);

			node->SetWorldOrient(*reinterpret_cast<Orientation*>(result));
			if (thread->HasCallStackRef())
				return;

			Orientation orient;
			node->GetOrient(orient);
			const float* of = (const float*)&orient;
			node->_86B4B0(3);
			paramF(0x30) = of[0];
			paramF(0x34) = of[1];
			paramF(0x38) = of[2];
			paramF(0x3C) = of[3];
		}

		const float factor1 = Clamp01(paramB0 * Scene::RealTimePassed);
		float cur30[4] = {paramF(0x30), paramF(0x34), paramF(0x38), paramF(0x3C)};
		float tgt20[4] = {paramF(0x20), paramF(0x24), paramF(0x28), paramF(0x2C)};
		Helper_46C070(cur30, tgt20, factor1);
		node->_86B4B0(3);
		paramF(0x30) = tgt20[0];
		paramF(0x34) = tgt20[1];
		paramF(0x38) = tgt20[2];
		paramF(0x3C) = tgt20[3];

		const float factor2 = Clamp01(paramF(0xB8) * Scene::RealTimePassed);
		node->_86B4B0(0xB);
		paramF(0x94) = paramF(0x7C) * factor2 + paramF(0x94) * (1.0f - factor2);
		paramF(0x98) = paramF(0x80) * factor2 + paramF(0x98) * (1.0f - factor2);
		paramF(0x9C) = paramF(0x84) * factor2 + paramF(0x9C) * (1.0f - factor2);
	}

	//  Purpose: per-frame camera update (orientation chase, vertigo
	//  tilt, velocity/offset smoothing, final node placement).
	//  Script-local helper @0x4C9DE0 (cdecl (thread, 0); called by
	//  State_4CDFD0 when params+0x158 != 0, REA + objdump): polls
	//  the suspended/send-target node (Cache params+0x254 ->
	//  params+0x2C) with IsSuspended (@88E430) and SendScript -10
	//  (@869E60), feeding the suspended flag tested below; the
	//  vertigo block (mode params+0xEC) blends the vertigo vec
	//  params+0x15C toward property 0x36 of the params+0xE8 node
	//  and tilts params+0x20 by the converted z component; then
	//  Helper_4C8AF0 smoothing; then the orientation chase
	//  (SetWorldOrient snapshot / slerps toward params+0x30),
	//  normalized orient + world-orient snapshot (params+0x168);
	//  finally the mode-dependent offset update (params+0x88,
	//  journaled _86B4B0(10) rotations/clamps) and node/camera
	//  placement from params+0x58/+0x88 and params+0x94.
	static void Helper_4C9DE0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto f2w = [](float f) -> int { return *(int*)&f; };
		auto w2f = [](int w) -> float { return *(float*)&w; };

		//  Suspended check + send on the cache-chain target node;
		//  the send may rewrite the shared word buffer, which
		//  becomes the suspended flag (ebp in the native code).
		int suspendedFlag = 1;
		{
			Node* targetNode = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2C);
			int suspBuf[1] = {0};
			if (targetNode)
				targetNode->IsSuspended(reinterpret_cast<bool*>(suspBuf));
			if (suspBuf[0] == 0)
			{
				Node* sendNode = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2C);
				SendScript(sendNode, -10, suspBuf);
				suspendedFlag = suspBuf[0];
				if (thread->HasCallStackRef())
					return;
			}
		}

		//  Vertigo block (mode params+0xEC == 0): property 0x23 of
		//  the params+0xE8 node seeds params+0xF0 vec3 (journaled
		//  _86B4B0(0x1A) after the poll); a nonzero mode or
		//  params+0xC8 > 0 falls to the up-vector reset instead.
		bool vertigoReset = false;
		if ((int)paramW(0xEC) != 0)
		{
			vertigoReset = true;
		}
		else
		{
			Node* propNode = ParamNode(node, 0xE8);
			float poll23[3] = {0.0f, 0.0f, 0.0f};
			PollVec3_869E80(propNode, 0x23, poll23);
			node->_86B4B0(0x1A);
			paramF(0xF0) = poll23[0];
			paramF(0xF4) = poll23[1];
			paramF(0xF8) = poll23[2];

			if ((int)paramW(0xEC) != 0 || 0 < (int)paramW(0xC8))
			{
				vertigoReset = true;
			}
			else
			{
				uint32_t poll5D = 0;
				PollWord_869E80(propNode, 0x5D, poll5D);
				if (suspendedFlag != 0 && poll5D == 0)
				{
					float poll36[3] = {0.0f, 0.0f, 0.0f};
					PollVec3_869E80(propNode, 0x36, poll36);
					if (poll36[0] != paramF(0x15C) || poll36[1] != paramF(0x160) ||
					    poll36[2] != paramF(0x164))
					{
						const float f0v[3] = {paramF(0xF0), paramF(0xF4), paramF(0xF8)};
						Vector4f zeroVec;
						if (tBuiltin)
							tBuiltin->GetZeroVector(zeroVec);
						else
							zeroVec = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
						const float* zf = (const float*)&zeroVec;
						if (f0v[0] != zf[0] || f0v[1] != zf[1] || f0v[2] != zf[2])
						{
							node->_86B4B0(0xE);
							paramF(0xB0) = 1.0f;

							const float lenF0 = sqrtf(f0v[2] * f0v[2] + f0v[1] * f0v[1] +
							                          f0v[0] * f0v[0]);
							float tVert = lenF0 * Scene::RealTimePassed;
							if (!(tVert > 0.0f))
								tVert = 0.0f;

							float poll36b[3] = {0.0f, 0.0f, 0.0f};
							PollVec3_869E80(propNode, 0x36, poll36b);
							node->_86B4B0(0x2B);
							const float invT = 1.0f - tVert;
							paramF(0x15C) = poll36b[0] * tVert + paramF(0x15C) * invT;
							paramF(0x160) = poll36b[1] * tVert + paramF(0x160) * invT;
							paramF(0x164) = poll36b[2] * tVert + paramF(0x164) * invT;

							const float len2 = paramF(0x164) * paramF(0x164) +
							                   paramF(0x160) * paramF(0x160) +
							                   paramF(0x15C) * paramF(0x15C);
							if (len2 < 0.0001f)
							{
								node->_86B4B0(0x2B);
								Vector4f upVec;
								if (tBuiltin)
									tBuiltin->GetUpVector(upVec);
								else
									upVec = Vector4f(0.0f, 1.0f, 0.0f, 0.0f);
								const float* uf = (const float*)&upVec;
								paramF(0x15C) = uf[0];
								paramF(0x160) = uf[1];
								paramF(0x164) = uf[2];
							}

							//  Convert the vertigo vec into the
							//  params+0xE4 node's local space
							//  (buffer layout [out3, in3]).
							Node* ownerNode = ParamNode(node, 0xE4);
							int convBuf[6] = {0, 0, 0, f2w(paramF(0x15C)), f2w(paramF(0x160)),
							                  f2w(paramF(0x164))};
							if (ownerNode)
								ownerNode->ConvertDirectionFromWorldSpace(convBuf);
							const float conv0 = w2f(convBuf[0]);
							const float conv1 = w2f(convBuf[1]);
							const float conv2 = w2f(convBuf[2]);
							(void)conv0;
							(void)conv1;
							if (thread->HasCallStackRef())
								return;

							//  Native GetOrient here writes a temp
							//  the tilt multiply below does not read
							//  (it multiplies params+0x10 instead);
							//  the call is kept for fidelity.
							{
								Orientation deadOrient;
								node->GetOrient(deadOrient);
							}
							node->_86B4B0(2);

							//  Tilt params+0x10 by r = (sin(h), 0, 0,
							//  cos(h)) with h = convZ * 0.55 * -0.5
							//  (objdump: the 0.55 factor REA drops
							//  into a side slot), Hamilton q (x) r.
							const float half = conv2 * 0.55f * -0.5f;
							const float cosH = Helper_4659A0(half);
							const float sinH = Helper_465AA0(half);
							const float q0 = paramF(0x10), q1 = paramF(0x14);
							const float q2 = paramF(0x18), q3 = paramF(0x1C);
							paramF(0x20) = q3 * sinH + q0 * cosH;
							paramF(0x24) = q1 * cosH + q2 * sinH;
							paramF(0x28) = q2 * cosH - q1 * sinH;
							paramF(0x2C) = q3 * cosH - q0 * sinH;
						}
					}
				}
			}
		}
		if (vertigoReset)
		{
			node->_86B4B0(0x2B);
			paramF(0x15C) = 0.0f;
			paramF(0x160) = 1.0f;
			paramF(0x164) = 0.0f;
		}

		ScriptThread::CurrentScriptNode = node;
		Helper_4C8AF0(thread, 0);
		if (thread->HasCallStackRef())
			return;

		//  Orientation chase: when not suspended-flagged and the
		//  chain target's params+0x16C is zero, snap orient to
		//  params+0x30 (unless frozen by params+0x13C); otherwise
		//  SetWorldOrient the snapshot and slerp toward
		//  params+0x30 under params+0x138/0x140/0x144 control.
		bool snapToTarget = false;
		if (suspendedFlag == 0)
		{
			Node* chainNode = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2C);
			const int chain16C = (chainNode && chainNode->m_Parameters)
				? (int)chainNode->m_Parameters[0x16C / sizeof(uint32_t)]
				: 0;
			if (chain16C == 0)
			{
				snapToTarget = true;
				if ((int)paramW(0x13C) == 0)
				{
					float buf[4] = {paramF(0x30), paramF(0x34), paramF(0x38), paramF(0x3C)};
					node->SetOrient(*reinterpret_cast<Orientation*>(buf));
				}
			}
		}
		if (!snapToTarget)
		{
			float snap[4] = {paramF(0x10C), paramF(0x110), paramF(0x114), paramF(0x118)};
			node->SetWorldOrient(*reinterpret_cast<Orientation*>(snap));
			if (thread->HasCallStackRef())
				return;

			if ((int)paramW(0x13C) == 0)
			{
				if ((int)paramW(0x138) == 0)
				{
					Orientation curOrient;
					node->GetOrient(curOrient);
					const float* cf = (const float*)&curOrient;
					float cur[4] = {cf[0], cf[1], cf[2], cf[3]};
					float tgt[4] = {paramF(0x30), paramF(0x34), paramF(0x38), paramF(0x3C)};
					Helper_46C070(cur, tgt,
					              paramF(0x144) * 2.0f * Scene::RealTimePassed);
					node->SetOrient(*reinterpret_cast<Orientation*>(tgt));
				}
				else
				{
					Orientation curOrient;
					node->GetOrient(curOrient);
					const float* cf = (const float*)&curOrient;
					const float cur0 = cf[0], cur1 = cf[1], cur2 = cf[2], cur3 = cf[3];
					const float ct0 = -paramF(0x30), ct1 = -paramF(0x34);
					const float ct2 = -paramF(0x38), ct3 = paramF(0x3C);
					float rel[4];
					rel[0] = cur3 * ct0 + ct3 * cur0 + (ct2 * cur1 - cur2 * ct1);
					rel[1] = cur1 * ct3 + (cur2 * ct0 - ct2 * cur0) + ct1 * cur3;
					rel[2] = (ct1 * cur0 - cur1 * ct0) + cur2 * ct3 + ct2 * cur3;
					rel[3] = ct3 * cur3 - (ct2 * cur2 + ct1 * cur1 + ct0 * cur0);

					float angle = 0.0f;
					float axis[4] = {0.0f, 0.0f, 0.0f, 0.0f};
					Helper_46BA10(rel, &angle, axis);
					float effAngle = angle;
					if (3.1415927f < angle)
						effAngle = 6.2831855f - angle;

					if (effAngle <= paramF(0x140) * 3.1415927f * 1.001f)
					{
						Orientation curOrient2;
						node->GetOrient(curOrient2);
						const float* cf2 = (const float*)&curOrient2;
						float cur[4] = {cf2[0], cf2[1], cf2[2], cf2[3]};
						float tgt[4] = {paramF(0x30), paramF(0x34), paramF(0x38),
						                paramF(0x3C)};
						Helper_46C070(cur, tgt, paramF(0x144) * Scene::RealTimePassed);
						node->SetOrient(*reinterpret_cast<Orientation*>(tgt));
					}
					else
					{
						Orientation curOrient3;
						node->GetOrient(curOrient3);
						const float* cf3 = (const float*)&curOrient3;
						float cur[4] = {cf3[0], cf3[1], cf3[2], cf3[3]};
						float tgt[4] = {paramF(0x30), paramF(0x34), paramF(0x38),
						                paramF(0x3C)};
						Helper_46C070(cur, tgt,
						              1.0f - (paramF(0x140) * 3.1415927f) / effAngle);
						node->SetOrient(*reinterpret_cast<Orientation*>(tgt));
					}
				}
			}
		}

		//  Normalize the local orient in place, then snapshot the
		//  world orient into params+0x168 (_86B4B0(0x2C)).
		{
			Orientation orient;
			node->GetOrient(orient);
			const float* of = (const float*)&orient;
			const float inv = 1.0f / sqrtf(of[1] * of[1] + of[2] * of[2] + of[3] * of[3] +
			                               of[0] * of[0]);
			float normed[4] = {of[0] * inv, of[1] * inv, of[2] * inv, inv * of[3]};
			node->SetOrient(*reinterpret_cast<Orientation*>(normed));

			int worldQuat[4] = {0, 0, 0, 0};
			node->GetWorldOrient(worldQuat);
			node->_86B4B0(0x2C);
			paramW(0x168) = (uint32_t)worldQuat[0];
			paramW(0x16C) = (uint32_t)worldQuat[1];
			paramW(0x170) = (uint32_t)worldQuat[2];
			paramW(0x174) = (uint32_t)worldQuat[3];
		}
		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(0x16);
		paramW(0xD8) = 0;
		paramW(0xDC) = 0;
		paramW(0xE0) = 0;

		//  Native also loads Cache params+0x260 node's params+0xC
		//  float into a stack slot here; both mode branches below
		//  overwrite that slot before any read, so the load is dead
		//  and omitted.

		auto journalVec88 = [&]()
		{
			const float v0 = paramF(0x88), v1 = paramF(0x8C), v2 = paramF(0x90);
			node->_86B4B0(10);
			paramF(0x88) = v0;
			paramF(0x8C) = v1;
			paramF(0x90) = v2;
		};

		//  Mode 0: decay the offset params+0x88 against the
		//  converted params+0xF0 direction (parent-space), clamp
		//  z/y, zero x, then blend toward params+0x40; the
		//  params+0xD8 vec3 then takes params+0xA4.
		if ((int)paramW(0xEC) == 0)
		{
			const float f0v[3] = {paramF(0xF0), paramF(0xF4), paramF(0xF8)};
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			else
				zeroVec = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
			const float* zf = (const float*)&zeroVec;
			if (f0v[0] != zf[0] || f0v[1] != zf[1] || f0v[2] != zf[2])
			{
				Node* parent = node->m_Parent;
				int convBuf[6] = {0, 0, 0, f2w(f0v[0]), f2w(f0v[1]), f2w(f0v[2])};
				if (parent)
					parent->ConvertDirectionFromWorldSpace(convBuf);
				float dir[3] = {w2f(convBuf[0]), w2f(convBuf[1]), w2f(convBuf[2])};
				if (thread->HasCallStackRef())
					return;

				const float len2 = dir[0] * dir[0] + dir[2] * dir[2] + dir[1] * dir[1];
				if (len2 != 0.0f)
				{
					const float inv = 1.0f / sqrtf(dir[1] * dir[1] + dir[2] * dir[2] +
					                               dir[0] * dir[0]);
					dir[0] = dir[0] * inv;
					dir[1] = dir[1] * inv;
					dir[2] = inv * dir[2];
				}

				const float old88 = paramF(0x88), old8C = paramF(0x8C), old90 = paramF(0x90);
				const float coef = paramF(0x14C);
				node->_86B4B0(10);
				paramF(0x88) = (0.0f - dir[0] * coef * Scene::RealTimePassed) + old88;
				paramF(0x8C) = (0.0f - coef * dir[1] * Scene::RealTimePassed) + old8C;
				paramF(0x90) = (0.0f - coef * dir[2] * Scene::RealTimePassed) + old90;

				float bound = paramF(0x154) * paramF(0x148);
				float cz = paramF(0x90);
				if (0.0f - bound <= cz)
				{
					if (cz <= bound)
						bound = cz;
				}
				else
				{
					bound = 0.0f - bound;
				}
				paramF(0x90) = bound;

				journalVec88();
				paramF(0x88) = 0.0f;
				journalVec88();

				float cy = paramF(0x8C);
				float boundY = -0.2f;
				if ((cy < -0.2f) || (boundY = 0.2f, 0.2f < cy))
					cy = boundY;
				paramF(0x8C) = cy;

				journalVec88();
			}

			if (paramF(0x88) != paramF(0x40) || paramF(0x8C) != paramF(0x44) ||
			    paramF(0x90) != paramF(0x48))
			{
				const float f = Clamp01(paramF(0x150) * Scene::RealTimePassed);
				const float old88 = paramF(0x88), old8C = paramF(0x8C), old90 = paramF(0x90);
				node->_86B4B0(10);
				paramF(0x88) = paramF(0x40) * f + old88 * (1.0f - f);
				paramF(0x8C) = f * paramF(0x44) + (1.0f - f) * old8C;
				paramF(0x90) = f * paramF(0x48) + (1.0f - f) * old90;
			}

			node->_86B4B0(0x16);
			paramF(0xD8) = paramF(0xA4);
			paramF(0xDC) = paramF(0xA8);
			paramF(0xE0) = paramF(0xAC);
		}

		//  Mode 1: poll the vehicle node's input properties
		//  (0x9F/0xA1/0xA3/0xA5/0xA7 via property 0xF5 of the
		//  params+0xE4 node) into a target vec seeded from
		//  params+0x40, drive params+0x88 by the normalized delta,
		//  clamp x/z around params+0x40, blend x/z toward
		//  params+0x4C/+0x54 when the delta axis is zero, and store
		//  the negated world-space in-vector into params+0xD8.
		if ((int)paramW(0xEC) == 1)
		{
			Node* ownerNode = ParamNode(node, 0xE4);
			float target[3] = {paramF(0x40), paramF(0x44), paramF(0x48)};

			uint32_t pollVal = 0;
			Node* vehicle = PollPropNode_86A6A0(ownerNode, 0xF5);
			PollWord_869E80(vehicle, 0x9F, pollVal);
			if (pollVal != 0)
				target[2] = -1.0f;

			vehicle = PollPropNode_86A6A0(ownerNode, 0xF5);
			PollWord_869E80(vehicle, 0xA1, pollVal);
			if (pollVal != 0)
				target[2] = target[2] + 1.0f;

			vehicle = PollPropNode_86A6A0(ownerNode, 0xF5);
			PollWord_869E80(vehicle, 0xA3, pollVal);
			if (pollVal != 0)
			{
				vehicle = PollPropNode_86A6A0(ownerNode, 0xF5);
				float vel[4] = {0.0f, 0.0f, 0.0f, 0.0f};
				Helper_4C8AC0(vehicle, vel);
				Vector4f zeroVec;
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				else
					zeroVec = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
				const float* zf = (const float*)&zeroVec;
				if (vel[0] != zf[0] || vel[1] != zf[1] || vel[2] != zf[2])
					target[0] = target[0] - 1.0f;
			}

			vehicle = PollPropNode_86A6A0(ownerNode, 0xF5);
			PollWord_869E80(vehicle, 0xA5, pollVal);
			if (pollVal != 0)
			{
				vehicle = PollPropNode_86A6A0(ownerNode, 0xF5);
				float vel[4] = {0.0f, 0.0f, 0.0f, 0.0f};
				Helper_4C8AC0(vehicle, vel);
				Vector4f zeroVec;
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				else
					zeroVec = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
				const float* zf = (const float*)&zeroVec;
				if (vel[0] != zf[0] || vel[1] != zf[1] || vel[2] != zf[2])
					target[0] = target[0] + 1.0f;
			}

			vehicle = PollPropNode_86A6A0(ownerNode, 0xF5);
			PollWord_869E80(vehicle, 0xA7, pollVal);
			if (pollVal != 0)
				target[2] = target[2] + 1.0f;

			const float base40[3] = {paramF(0x40), paramF(0x44), paramF(0x48)};
			const float delta[3] = {target[0] - base40[0], target[1] - base40[1],
			                        target[2] - base40[2]};

			if (target[0] != base40[0] || target[1] != base40[1] ||
			    target[2] != base40[2])
			{
				float dir[3];
				const float dot = delta[0] * delta[0] + delta[2] * delta[2] +
				                  delta[1] * delta[1];
				if (dot == 0.0f)
				{
					dir[0] = delta[0];
					dir[1] = delta[1];
					dir[2] = delta[2];
				}
				else
				{
					const float inv = 1.0f / sqrtf(delta[1] * delta[1] +
					                               delta[2] * delta[2] +
					                               delta[0] * delta[0]);
					dir[0] = delta[0] * inv;
					dir[1] = delta[1] * inv;
					dir[2] = inv * delta[2];
				}

				const float old88 = paramF(0x88), old8C = paramF(0x8C), old90 = paramF(0x90);
				const float coef = paramF(0x14C);
				node->_86B4B0(10);
				paramF(0x88) = dir[0] * coef * Scene::RealTimePassed + old88;
				paramF(0x8C) = coef * dir[1] * Scene::RealTimePassed + old8C;
				paramF(0x90) = coef * dir[2] * Scene::RealTimePassed + old90;

				const float boundZ = paramF(0x154) * paramF(0x148);
				const float loZ = paramF(0x48) - boundZ;
				float hiZ = paramF(0x48) + boundZ;
				float cz = paramF(0x90);
				if (loZ <= cz)
				{
					if (cz <= hiZ)
						hiZ = cz;
				}
				else
				{
					hiZ = loZ;
				}
				paramF(0x90) = hiZ;

				journalVec88();

				const float loX = paramF(0x40) - paramF(0x148);
				float hiX = paramF(0x40) + paramF(0x148);
				float cx = paramF(0x88);
				float clampedX = loX;
				if ((clampedX <= cx) && (clampedX = hiX, cx <= hiX))
					clampedX = cx;
				paramF(0x88) = clampedX;

				journalVec88();
				journalVec88();
			}

			if (delta[0] == 0.0f && 0.2f < fabsf(paramF(0x88) - paramF(0x4C)))
			{
				const float f = Clamp01(paramF(0x150) * Scene::RealTimePassed);
				const float oldX = paramF(0x88);
				paramF(0x88) = (1.0f - f) * oldX + paramF(0x4C) * f;
				journalVec88();
			}

			if (delta[1] == 0.0f && 0.02f < fabsf(paramF(0x90) - paramF(0x54)))
			{
				const float f = Clamp01(paramF(0x150) * Scene::RealTimePassed);
				const float oldZ = paramF(0x90);
				paramF(0x90) = (1.0f - f) * oldZ + paramF(0x54) * f;
				journalVec88();
			}

			{
				Vector4f inVec;
				if (tBuiltin)
					tBuiltin->GetInVector(inVec);
				else
					inVec = Vector4f(0.0f, 0.0f, 1.0f, 0.0f);
				const float* inf = (const float*)&inVec;
				int convBuf[6] = {0, 0, 0, f2w(inf[0]), f2w(inf[1]), f2w(inf[2])};
				if (Node* parent = node->m_Parent)
					parent->ConvertDirectionToWorldSpace(convBuf);
				float neg[3] = {0.0f - w2f(convBuf[0]), 0.0f - w2f(convBuf[1]),
				                0.0f - w2f(convBuf[2])};
				node->_86B4B0(0x16);
				Helper_484ED0(&paramF(0xD8), neg);
			}
			if (thread->HasCallStackRef())
				return;
		}

		//  Final placement: this node at a0*(params+0x58 vec +
		//  params+0x88 vec), the CameraPos node (params+0xFC) at
		//  params+0x94 vec, then world orient/pos snapshots.
		{
			const float a0f = paramF(0xA0);
			Vector4f pos(paramF(0x58) * a0f + paramF(0x88) * a0f,
			             a0f * paramF(0x5C) + a0f * paramF(0x8C),
			             a0f * paramF(0x60) + a0f * paramF(0x90), 0.0f);
			node->SetPos(pos);

			Node* cameraNode = ParamNode(node, 0xFC);
			Vector4f camPos(paramF(0x94), paramF(0x98), paramF(0x9C), 0.0f);
			if (cameraNode)
				cameraNode->SetPos(camPos);

			int worldQuat[4] = {0, 0, 0, 0};
			node->GetWorldOrient(worldQuat);
			node->_86B4B0(0x1F);
			paramW(0x10C) = (uint32_t)worldQuat[0];
			paramW(0x110) = (uint32_t)worldQuat[1];
			paramW(0x114) = (uint32_t)worldQuat[2];
			paramW(0x118) = (uint32_t)worldQuat[3];

			if (!thread->HasCallStackRef())
			{
				Vector4f worldPos;
				node->GetWorldPos(worldPos);
				node->_86B4B0(0x21);
				const float* wf = (const float*)&worldPos;
				paramF(0x12C) = wf[0];
				paramF(0x130) = wf[1];
				paramF(0x134) = wf[2];
			}
		}
	}

	//  Park thread handler @0x4CD2E0 (field_60; thread handler for method
	//  0x13A; REA observed FUN_004cd2e0): AdjustStackSize(3) on state 0,
	//  states 1/2 pop via @48E8F0(2), stack size decremented by 3 on the
	//  pop paths, park epilogue.
	static void Handler_4CD2E0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(3);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->DecrementStackSize();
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
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Main thread handler @0x4CD360 (20 methods; REA + objdump):
	//  state 0 AdjustStackSize(5), snapshots world orientation into
	//  params+0x10C..0x118 (_86B4B0(0x1F), GetWorldOrient @88CAE0) and
	//  world position into params+0x12C..0x134 (_86B4B0(0x21),
	//  GetWorldPos @88CA80), gated pop(1)/pop(2) into the state=3
	//  frame-wait epilogue. States 3/4 (gate pop(4)): chases position
	//  params+0x58..0x60 toward target params+0x64..0x6C at
	//  Scene::TimePassed (@A3DCC4) * 5.0 ([0x9BBEC8])/frame -- normalized
	//  step while step <= distance (slots 1..3 delta, slot 4 length),
	//  snap otherwise; slot 0 zeroed, _86B4B0(6) journaled. Default:
	//  stack size -= 5 + pop.
	static void Handler_4CD360(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(5);
			int quat[4] = {0, 0, 0, 0};
			node->GetWorldOrient(quat);
			node->_86B4B0(0x1F);
			for (int i = 0; i < 4; ++i)
				parameters[(0x10C + i * 4) / sizeof(uint32_t)] = (uint32_t)quat[i];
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

		{
			slotF(0) = 0.0f;
			const float cur0 = paramF(0x58), cur1 = paramF(0x5C), cur2 = paramF(0x60);
			const float tgt0 = paramF(0x64), tgt1 = paramF(0x68), tgt2 = paramF(0x6C);
			if (cur0 != tgt0 || cur1 != tgt1 || cur2 != tgt2)
			{
				slotF(1) = tgt0 - cur0;
				slotF(2) = tgt1 - cur1;
				slotF(3) = tgt2 - cur2;
				const float length = sqrtf(slotF(1) * slotF(1) + slotF(2) * slotF(2) + slotF(3) * slotF(3));
				slotF(4) = length;
				const float step = Scene::TimePassed * 5.0f;
				if (step <= length)
				{
					const float inv = 1.0f / length;
					slotF(1) *= inv;
					slotF(2) *= inv;
					slotF(3) *= inv;
					node->_86B4B0(6);
					paramF(0x58) = cur0 + slotF(1) * step;
					paramF(0x5C) = cur1 + slotF(2) * step;
					paramF(0x60) = cur2 + slotF(3) * step;
				}
				else
				{
					node->_86B4B0(6);
					paramF(0x58) = tgt0;
					paramF(0x5C) = tgt1;
					paramF(0x60) = tgt2;
				}
			}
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
		{
			Vector4f wp;
			node->GetWorldPos(wp);
			node->_86B4B0(0x21);
			const float* wf = (const float*)&wp;
			parameters[0x12C / sizeof(uint32_t)] = *(uint32_t*)&wf[0];
			parameters[0x130 / sizeof(uint32_t)] = *(uint32_t*)&wf[1];
			parameters[0x134 / sizeof(uint32_t)] = *(uint32_t*)&wf[2];
		}

	GATE2:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	EPILOGUE:
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Dispatcher local @0x4CE240 (null local; REA + objdump): state 0
	//  sets state=1 and PushToCallStack(@48E700) @4CD360 with dummy
	//  [0xA3BC80] (GlobalScriptsArray[311]); states 1/2 gate pop(2),
	//  3/4 gate pop(4), default pops; epilogue state=3 +
	//  SetSleepTime(-1.0f, false) @48F2E0 (imm 0xBF800000).
	static void Local_4CE240(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->PushToCallStack(&Handler_4CD360, 0,
			                        thread->GetCurrentStackElement()->m_NodePtr,
			                        (void*)GlobalScriptsArray[311]);
			return;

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

		case 3:
		case 4:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(4);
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

		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Shared A-template (objdump): args = {value, timestamp} vs
	//  params+0xCC (signed): greater -> _86B4B0(0x13) + params+0xCC =
	//  timestamp, then the equal-path body; equal -> body only; less ->
	//  nothing. Body: optional scalar store params[scalarByteOffset] =
	//  args[0] (else params[vecByteOffset] = args[0]), then an identity
	//  vec3 read-back at vecByteOffset journaled by _86B4B0(vecJournalId)
	//  between read and store (rewind journaling, values unchanged).
	//  Ends with DecreaseStateMessageCount.
	static void ApplyTimestampVecA(ScriptThread* thread, const int* args,
	                               int vecByteOffset, int scalarByteOffset, int vecJournalId)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const int timestamp = (int)parameters[0xCC / sizeof(uint32_t)];

		if (args[1] > timestamp)
		{
			node->_86B4B0(0x13);
			parameters[0xCC / sizeof(uint32_t)] = (uint32_t)args[1];
		}
		if (args[1] >= timestamp)
		{
			if (scalarByteOffset >= 0)
				parameters[scalarByteOffset / sizeof(uint32_t)] = (uint32_t)args[0];
			else
				parameters[vecByteOffset / sizeof(uint32_t)] = (uint32_t)args[0];

			uint32_t v[3] = {parameters[vecByteOffset / sizeof(uint32_t)],
			                 parameters[(vecByteOffset + 4) / sizeof(uint32_t)],
			                 parameters[(vecByteOffset + 8) / sizeof(uint32_t)]};
			node->_86B4B0(vecJournalId);
			parameters[vecByteOffset / sizeof(uint32_t)] = v[0];
			parameters[(vecByteOffset + 4) / sizeof(uint32_t)] = v[1];
			parameters[(vecByteOffset + 8) / sizeof(uint32_t)] = v[2];
		}
		thread->DecreaseStateMessageCount();
	}

	//  Shared B-template (objdump): args = {vec[0..words-1], timestamp}
	//  vs params[tsByteOffset] (signed): greater -> _86B4B0(tsJournalId)
	//  + store timestamp, then vec store; equal -> vec store only; less
	//  -> nothing. Vec store is journaled by _86B4B0(vecJournalId) first.
	//  Ends with DecreaseStateMessageCount.
	static void ApplyTimestampVecB(ScriptThread* thread, const int* args,
	                               int vecByteOffset, int vecWords, int vecJournalId,
	                               int tsByteOffset, int tsJournalId)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const int timestamp = (int)parameters[tsByteOffset / sizeof(uint32_t)];

		if (args[vecWords] < timestamp)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (args[vecWords] > timestamp)
		{
			node->_86B4B0(tsJournalId);
			parameters[tsByteOffset / sizeof(uint32_t)] = (uint32_t)args[vecWords];
		}
		node->_86B4B0(vecJournalId);
		for (int i = 0; i < vecWords; ++i)
			parameters[(vecByteOffset + i * 4) / sizeof(uint32_t)] = (uint32_t)args[i];
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x5B8 (@0x4CD970, objdump): A-template,
	//  vec at params+0x7C (word0 = args[0]), journal _86B4B0(9).
	static void State_4CD970(ScriptThread* thread, void* args)
	{
		ApplyTimestampVecA(thread, (const int*)args, 0x7C, -1, 9);
	}

	//  Paired state for method 0x627 (@0x4CDA20, objdump): A-template,
	//  scalar params+0x80 = args[0], identity vec at params+0x7C.
	static void State_4CDA20(ScriptThread* thread, void* args)
	{
		ApplyTimestampVecA(thread, (const int*)args, 0x7C, 0x80, 9);
	}

	//  Paired state for method 0x1BD (@0x4CDAE0, objdump): A-template,
	//  scalar params+0x84 = args[0], identity vec at params+0x7C.
	static void State_4CDAE0(ScriptThread* thread, void* args)
	{
		ApplyTimestampVecA(thread, (const int*)args, 0x7C, 0x84, 9);
	}

	//  Paired state for method 0x1BE (@0x4CDC40, objdump): A-template,
	//  scalar params+0x54 = args[0], identity vec at params+0x4C,
	//  journal _86B4B0(5).
	static void State_4CDC40(ScriptThread* thread, void* args)
	{
		ApplyTimestampVecA(thread, (const int*)args, 0x4C, 0x54, 5);
	}

	//  Paired state for method 0x1BF (@0x4CDBA0, objdump): _86B4B0(5),
	//  then vec3 at params+0x4C = vec3 at params+0x40.
	static void State_4CDBA0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		node->_86B4B0(5);
		for (int i = 0; i < 3; ++i)
			parameters[(0x4C + i * 4) / sizeof(uint32_t)] =
				parameters[(0x40 + i * 4) / sizeof(uint32_t)];
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x1BA (@0x4CDBE0, objdump): B-template,
	//  vec3 at params+0x64, journal _86B4B0(7).
	static void State_4CDBE0(ScriptThread* thread, void* args)
	{
		ApplyTimestampVecB(thread, (const int*)args, 0x64, 3, 7, 0xCC, 0x13);
	}

	//  Paired state for method 0x617 (@0x4CDCF0, objdump): B-template,
	//  vec3 at params+0x7C, journal _86B4B0(9).
	static void State_4CDCF0(ScriptThread* thread, void* args)
	{
		ApplyTimestampVecB(thread, (const int*)args, 0x7C, 3, 9, 0xCC, 0x13);
	}

	//  Paired state for method 0x643 (@0x4CDD50, objdump): B-template,
	//  vec3 at params+0xA4, journal _86B4B0(13).
	static void State_4CDD50(ScriptThread* thread, void* args)
	{
		ApplyTimestampVecB(thread, (const int*)args, 0xA4, 3, 13, 0xCC, 0x13);
	}

	//  Paired state for method 0x1BC (@0x4CDE40, objdump): B-template,
	//  vec3 at params+0xB4, journal _86B4B0(15).
	static void State_4CDE40(ScriptThread* thread, void* args)
	{
		ApplyTimestampVecB(thread, (const int*)args, 0xB4, 3, 15, 0xCC, 0x13);
	}

	//  Paired state for method 0x1C1 (@0x4CDDB0, objdump): B-template
	//  with vec4 at params+0x20, timestamp params+0xC8 (args[4]),
	//  journals _86B4B0(2) (vec) / _86B4B0(0x12) (timestamp).
	static void State_4CDDB0(ScriptThread* thread, void* args)
	{
		ApplyTimestampVecB(thread, (const int*)args, 0x20, 4, 2, 0xC8, 0x12);
	}

	//  Paired state for method 0x1C0 (@0x4CDEA0, objdump): scalar
	//  B-template: args = {value, timestamp} vs params+0xC8 (signed):
	//  greater -> _86B4B0(0x12) + params+0xC8 = timestamp; then (greater
	//  or equal) _86B4B0(0x0E) + params+0xB0 = args[0].
	static void State_4CDEA0(ScriptThread* thread, void* args)
	{
		const int* data = (const int*)args;
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const int timestamp = (int)parameters[0xC8 / sizeof(uint32_t)];

		if (data[1] > timestamp)
		{
			node->_86B4B0(0x12);
			parameters[0xC8 / sizeof(uint32_t)] = (uint32_t)data[1];
		}
		if (data[1] >= timestamp)
		{
			node->_86B4B0(0x0E);
			parameters[0xB0 / sizeof(uint32_t)] = (uint32_t)data[0];
		}
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x68A (@0x4CDF10, objdump): _86B4B0(0x13),
	//  params+0xCC = 0xFFFFFFFF (timestamp invalidation).
	static void State_4CDF10(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(0x13);
		node->m_Parameters[0xCC / sizeof(uint32_t)] = 0xFFFFFFFF;
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x5B4 (@0x4CDF40, objdump): _86B4B0(0x12),
	//  params+0xC8 = 0xFFFFFFFF.
	static void State_4CDF40(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(0x12);
		node->m_Parameters[0xC8 / sizeof(uint32_t)] = 0xFFFFFFFF;
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x1BB (@0x4CDF70, objdump): _86B4B0(0x13) +
	//  params+0xCC = -1, _86B4B0(0x12) + params+0xC8 = -1 (both
	//  timestamps invalidated).
	static void State_4CDF70(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		node->_86B4B0(0x13);
		parameters[0xCC / sizeof(uint32_t)] = 0xFFFFFFFF;
		node->_86B4B0(0x12);
		parameters[0xC8 / sizeof(uint32_t)] = 0xFFFFFFFF;
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x39A (@0x4CE000, objdump): copies args
	//  vec4 to a stack buffer, calls Helper_4C99A0(thread, &buf), then
	//  DecreaseStateMessageCount.
	static void State_4CE000(ScriptThread* thread, void* args)
	{
		const int* data = (const int*)args;
		int buf[4] = {data[0], data[1], data[2], data[3]};
		Helper_4C99A0(thread, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x61F (@0x4CE040, objdump): copies args
	//  vec4 to a stack buffer, calls Helper_4C9A70(thread, &buf), then
	//  DecreaseStateMessageCount.
	static void State_4CE040(ScriptThread* thread, void* args)
	{
		const int* data = (const int*)args;
		int buf[4] = {data[0], data[1], data[2], data[3]};
		Helper_4C9A70(thread, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x1CB (@0x4CE080, objdump): buf =
	//  {args[0]}; calls Helper_4C9C50(thread, &buf), then tail
	//  DecreaseStateMessageCount.
	static void State_4CE080(ScriptThread* thread, void* args)
	{
		int buf[1] = {*(const int*)args};
		Helper_4C9C50(thread, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x626 (@0x4CE2F0, objdump): buf =
	//  {args[0]}; calls Helper_4CE0B0(thread, &buf), then tail
	//  DecreaseStateMessageCount.
	static void State_4CE2F0(ScriptThread* thread, void* args)
	{
		int buf[1] = {*(const int*)args};
		Helper_4CE0B0(thread, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x164 (@0x4CDFB0, objdump):
	//  calls Helper_4C9770(thread, 0) (camera reset, see above), then
	//  tail DecreaseStateMessageCount.
	static void State_4CDFB0(ScriptThread* thread, void*)
	{
		Helper_4C9770(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x395 (@0x4CDFD0, objdump) --
	//  when the enable word params+0x158 is nonzero, run the
	//  per-frame camera update Helper_4C9DE0(thread, 0); always
	//  ends with tail DecreaseStateMessageCount.
	static void State_4CDFD0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x158 / sizeof(uint32_t)] != 0)
			Helper_4C9DE0(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x4CE320, objdump) --
	//  camera_system initialization: resolves the CameraPos /
	//  AdjustedPivot / CollisionAdjustedPivot / VertigoPivot child
	//  nodes, snapshots this node's orientation/position (and
	//  CameraPos's position) into parameters, seeds tuning constants,
	//  finds the owning player/vehicle ancestor (params+0xE4) plus its
	//  property 0 / 0x698 values, snapshots world orientation, and
	//  transitions into the dispatcher local @4CE240 via
	//  StoreMethodInformation (@48CE10). Runs once on script start.
	static void State_4CE320(ScriptThread* thread, void*)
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
		auto paramWords = [&](int byteOffset, const float* values, int count)
		{
			for (int i = 0; i < count; ++i)
				parameters[(byteOffset + i * 4) / sizeof(uint32_t)] = *(uint32_t*)&values[i];
		};

		Node* cameraPos = findNode(node, "CameraPos");
		node->_86B4B0(0x1B);
		parameters[0xFC / sizeof(uint32_t)] = (uint32_t)(uintptr_t)cameraPos;

		if (!thread->HasCallStackRef())
		{
			Node* adjustedPivot = findNode(node, "AdjustedPivot");
			node->_86B4B0(0x1C);
			parameters[0x100 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)adjustedPivot;

			if (!thread->HasCallStackRef())
			{
				if (adjustedPivot)
				{
					Node* collisionPivot = findNode(adjustedPivot, "CollisionAdjustedPivot");
					node->_86B4B0(0x1D);
					parameters[0x104 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)collisionPivot;

					if (thread->HasCallStackRef())
						goto END;
				}

				Node* vertigoPivot = findNode(node, "VertigoPivot");
				node->_86B4B0(0x1E);
				parameters[0x108 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)vertigoPivot;

				if (!thread->HasCallStackRef())
				{
					node->_86B4B0(0x14);
					parameters[0xD0 / sizeof(uint32_t)] = parameters[0xFC / sizeof(uint32_t)];

					Orientation orient;
					node->GetOrient(orient);
					const float* of = (const float*)&orient;
					node->_86B4B0(1);
					paramWords(0x10, of, 4);
					node->_86B4B0(3);
					paramWords(0x30, of, 4);
					node->_86B4B0(2);
					paramWords(0x20, of, 4);

					Vector4f pos;
					node->GetPos(pos);
					node->_86B4B0(4);
					paramWords(0x40, (const float*)&pos, 3);

					Vector4f camPos;
					((Node*)(uintptr_t)parameters[0xD0 / sizeof(uint32_t)])->GetPos(camPos);
					node->_86B4B0(8);
					paramWords(0x70, (const float*)&camPos, 3);

					node->_86B4B0(0xB);
					for (int i = 0; i < 3; ++i)
						parameters[(0x94 + i * 4) / sizeof(uint32_t)] =
							parameters[(0x70 + i * 4) / sizeof(uint32_t)];

					node->_86B4B0(9);
					for (int i = 0; i < 3; ++i)
						parameters[(0x7C + i * 4) / sizeof(uint32_t)] =
							parameters[(0x70 + i * 4) / sizeof(uint32_t)];

					node->_86B4B0(0xA);
					for (int i = 0; i < 3; ++i)
						parameters[(0x88 + i * 4) / sizeof(uint32_t)] =
							parameters[(0x40 + i * 4) / sizeof(uint32_t)];

					node->_86B4B0(5);
					for (int i = 0; i < 3; ++i)
						parameters[(0x4C + i * 4) / sizeof(uint32_t)] =
							parameters[(0x40 + i * 4) / sizeof(uint32_t)];

					node->_86B4B0(0xE);
					*(float*)&parameters[0xB0 / sizeof(uint32_t)] = 5.0f;
					node->_86B4B0(0xF);
					*(float*)&parameters[0xB4 / sizeof(uint32_t)] = 2.0f;
					*(float*)&parameters[0xB8 / sizeof(uint32_t)] = 10.0f;
					*(float*)&parameters[0xBC / sizeof(uint32_t)] = 1.0f;

					node->_86B4B0(0x23);
					parameters[0x13C / sizeof(uint32_t)] = 0;

					//  Native also materializes the (0,1,0,0) constant
					//  vec4 ([0x9B70B4..C0]) into a dead stack buffer
					//  through a pointer here; only the parameter
					//  stores below are observable.
					node->_86B4B0(0x2B);
					*(float*)&parameters[0x15C / sizeof(uint32_t)] = 0.0f;
					*(float*)&parameters[0x160 / sizeof(uint32_t)] = 1.0f;
					*(float*)&parameters[0x164 / sizeof(uint32_t)] = 0.0f;

					//  Ancestor search: first parent (up to 3 levels)
					//  passing HasPropertyId(Cache params[0xCC]), else
					//  this node; journaled _86B4B0(0x17) into +0xE4.
					Node* ancestor = node;
					Node* cursor = node->m_Parent;
					for (int depth = 0; depth < 3 && cursor; ++depth)
					{
						int ga[2] = {0, (int)CacheScriptNode->m_Parameters[0xCC / sizeof(uint32_t)]};
						cursor->HasPropertyId(ga);
						if (ga[0] != 0)
						{
							ancestor = cursor;
							break;
						}
						cursor = cursor->m_Parent;
					}
					node->_86B4B0(0x17);
					parameters[0xE4 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)ancestor;

					int prop0 = 0;
					if (ancestor->m_ScriptEntity && ancestor->m_ScriptEntity->Script)
						ancestor->m_ScriptEntity->Script->PollPropertyWord_869E80(ancestor, 0, &prop0);
					node->_86B4B0(0x19);
					parameters[0xEC / sizeof(uint32_t)] = (uint32_t)prop0;

					if (prop0 == 0)
					{
						int prop698 = 0;
						ancestor->GetScriptEntityPropertyValue(0x698, (uint8_t*)&prop698);
						node->_86B4B0(0x18);
						parameters[0xE8 / sizeof(uint32_t)] = (uint32_t)prop698;
					}

					int quat[4] = {0, 0, 0, 0};
					node->GetWorldOrient(quat);
					node->_86B4B0(0x2C);
					for (int i = 0; i < 4; ++i)
						parameters[(0x168 + i * 4) / sizeof(uint32_t)] = (uint32_t)quat[i];

					if (!thread->HasCallStackRef())
					{
						thread->StoreMethodInformation(&Handler_4CD2E0, 0, &Local_4CE240,
						                               node,
						                               Scriptbaked::GetGlobalScriptByName("camera_system"));
					}
				}
			}
		}

	END:
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("camera_system", "Node", false, true);

		//  *(inst+0x60) = FUN_004CD2E0 (REA @0x4CE8C0, observed).
		inst->SetField60(&Handler_4CD2E0);

		inst->AddMember(0x373, (char*)"15", 0);
		inst->AddMember(0xbee, nullptr, 0);
		inst->AddMember(0xbeb, nullptr, 0);
		inst->AddMember(0x16c3, nullptr, 0);
		inst->AddMember(0x7aa, nullptr, 0);
		inst->AddMember(0x16c4, nullptr, 0);
		inst->AddMember(0x16c5, nullptr, 0);
		inst->AddMember(0x16c6, nullptr, 0);
		inst->AddMember(0x7ac, nullptr, 0);
		inst->AddMember(0x15fc, nullptr, 0);
		inst->AddMember(0x16c7, nullptr, 0);
		inst->AddMember(0x16c8, nullptr, 0);
		inst->AddMember(0x641, (char*)"1.000000", 0);
		inst->AddMember(0x16c9, nullptr, 0);
		inst->AddMember(0x1567, nullptr, 0);
		inst->AddMember(0x1685, nullptr, 0);
		inst->AddMember(0x785, (char*)"false", 0);
		inst->AddMember(0x16ca, (char*)"false", 0);
		inst->AddMember(0x7ab, (char*)"0", 0);
		inst->AddMember(0x15fd, (char*)"0", 0);
		inst->AddMember(0x15f9, nullptr, 0);
		inst->AddMember(0x786, nullptr, 0);
		inst->AddMember(0x16cb, nullptr, 0);
		inst->AddMember(0x16cc, nullptr, 0);
		inst->AddMember(0x16cd, nullptr, 0);
		inst->AddMember(0x16ce, nullptr, 0);
		inst->AddMember(0x16cf, nullptr, 0);
		inst->AddMember(0xbea, nullptr, 0);
		inst->AddMember(0x16d0, nullptr, 0);
		inst->AddMember(0x16d1, nullptr, 0);
		inst->AddMember(0x94a, nullptr, 0);
		inst->AddMember(0x16d2, nullptr, 0);
		inst->AddMember(0x16d3, nullptr, 0);
		inst->AddMember(0x16d4, nullptr, 0);
		inst->AddMember(0x7a9, (char*)"true", 0);
		inst->AddMember(0x15f8, (char*)"false", 0);
		inst->AddMember(0x7b3, (char*)"0.100000", 0);
		inst->AddMember(0x7b4, (char*)"7.500000", 0);
		inst->AddMember(0x7b5, (char*)"0.150000", 0);
		inst->AddMember(0x7b6, (char*)"4.000000", 0);
		inst->AddMember(0x7b7, (char*)"4.000000", 0);
		inst->AddMember(0x7b8, (char*)"0.200000", 0);
		inst->AddMember(0x16d5, (char*)"true", 0);
		inst->AddMember(0x16d6, nullptr, 0);
		inst->AddMember(0x16d7, nullptr, 0);
		inst->AddMember(0x16d8, (char*)"false", 0);

		//  Method registrations in @0x4CE8C0 (observed; AddMethod @48A690):
		//  0x13A (@4CD2E0/@4CE320), 0x164 (@4CD360/@4CDFB0),
		//  0x1BA (@4CD360/@4CDBE0), 0x1BB (@4CD360/@4CDF70),
		//  0x1BC (@4CD360/@4CDE40), 0x1BD (@4CD360/@4CDAE0),
		//  0x1BE (@4CD360/@4CDC40), 0x1BF (@4CD360/@4CDBA0),
		//  0x1C0 (@4CD360/@4CDEA0), 0x1C1 (@4CD360/@4CDDB0),
		//  0x1CB (@4CD360/@4CE080), 0x395 (@4CD360/@4CDFD0),
		//  0x39A (@4CD360/@4CE000), 0x5B4 (@4CD360/@4CDF40),
		//  0x5B8 (@4CD360/@4CD970), 0x617 (@4CD360/@4CDCF0),
		//  0x61F (@4CD360/@4CE040), 0x626 (@4CD360/@4CE2F0),
		//  0x627 (@4CD360/@4CDA20), 0x643 (@4CD360/@4CDD50),
		//  0x68A (@4CD360/@4CDF10).
		//  Registered here (21 of 21): 0x13A, 0x164, 0x1BA, 0x1BB, 0x1BC, 0x1BD, 0x1BE, 0x1BF,
		//  0x1C0, 0x1C1, 0x1CB, 0x395, 0x39A, 0x5B4, 0x5B8, 0x617, 0x61F, 0x626, 0x627, 0x643, 0x68A.
		inst->AddMethod(0x13a, &Handler_4CD2E0, &State_4CE320);
		inst->AddMethod(0x164, &Handler_4CD360, &State_4CDFB0);
		inst->AddMethod(0x1ba, &Handler_4CD360, &State_4CDBE0);
		inst->AddMethod(0x1bb, &Handler_4CD360, &State_4CDF70);
		inst->AddMethod(0x1bc, &Handler_4CD360, &State_4CDE40);
		inst->AddMethod(0x1bd, &Handler_4CD360, &State_4CDAE0);
		inst->AddMethod(0x1be, &Handler_4CD360, &State_4CDC40);
		inst->AddMethod(0x1bf, &Handler_4CD360, &State_4CDBA0);
		inst->AddMethod(0x1c0, &Handler_4CD360, &State_4CDEA0);
		inst->AddMethod(0x1c1, &Handler_4CD360, &State_4CDDB0);
		inst->AddMethod(0x1cb, &Handler_4CD360, &State_4CE080);
		inst->AddMethod(0x395, &Handler_4CD360, &State_4CDFD0);
		inst->AddMethod(0x39a, &Handler_4CD360, &State_4CE000);
		inst->AddMethod(0x5b4, &Handler_4CD360, &State_4CDF40);
		inst->AddMethod(0x5b8, &Handler_4CD360, &State_4CD970);
		inst->AddMethod(0x617, &Handler_4CD360, &State_4CDCF0);
		inst->AddMethod(0x61f, &Handler_4CD360, &State_4CE040);
		inst->AddMethod(0x626, &Handler_4CD360, &State_4CE2F0);
		inst->AddMethod(0x627, &Handler_4CD360, &State_4CDA20);
		inst->AddMethod(0x643, &Handler_4CD360, &State_4CDD50);
		inst->AddMethod(0x68a, &Handler_4CD360, &State_4CDF10);

		//  Local registrations in @0x4CE8C0 (observed): (@4CD2E0, tVECTOR)
		//  (DAT_00A3CEB4), (@4CE240, null), (@4CD360, tTRUTH)
		//  (DAT_00A3CEC4), (@4CD360, tVECTOR), (@4CD360, tNUMBER)
		//  (DAT_00A3CEC0).
		inst->AddLocal(&Handler_4CD2E0, tVECTOR);
		inst->AddLocal(&Local_4CE240, nullptr);
		inst->AddLocal(&Handler_4CD360, tTRUTH);
		inst->AddLocal(&Handler_4CD360, tVECTOR);
		inst->AddLocal(&Handler_4CD360, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

camera_system::Create();
