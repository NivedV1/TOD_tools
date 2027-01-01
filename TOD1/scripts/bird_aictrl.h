class bird_aictrl : public Scriptbaked
{
public:
	//  Purpose: direct script send (@0x869E60 thunk shape used by
	//  bird_root SendScript): forwards to the target node's script
	//  _48A7E0(node, scriptId, args); null/invalid-target guards are
	//  port-side (target slots on template nodes can still hold
	//  serialized ids; see Node::TriggerGlobalScript guard).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node, null-guarded
	//  port-side (native dereferences directly). Used for the
	//  0x93/0x677/0x69d-0x6a3/0x90 sends to the params+0x70 node.
	static void Trig(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: AddScriptProperty (@0x869EA0) on a node, null-guarded
	//  port-side; the native inline dereferences the script chain.
	static void AddProp(Node* node, uint32_t propertyIndex, int* value)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, (const uint32_t*)value);
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (camera_system PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll a vec3 property (@0x869E80 with a 3-word
	//  buffer): same getter into a zeroed float[3].
	static void PollVec3_869E80(Node* node, uint32_t propertyIndex, float* out3)
	{
		out3[0] = out3[1] = out3[2] = 0.0f;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)out3);
	}

	//  Purpose: bit-cast a float literal to its int word (for the
	//  appended-slot stores of 4.0f/5.0f/10.0f etc.).
	static int FloatWord(float v)
	{
		union { float f; int i; } u;
		u.f = v;
		return u.i;
	}

	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: float sine polynomial (@0x465AA0, callee-free leaf;
	//  native computes sinf(x) in ST0). Copied from camera_system
	//  Helper_465AA0: sign/fold by pi, tiny-angle shortcut, else
	//  sign * r * poly(r^2).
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
	//  sine leaf above (camera_system Helper_4659A0 precedent).
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Purpose: snap a sin/cos term to zero when |v| < epsilon
	//  ([0x9BE0D0] = 1.1920929e-07): the axis-angle quat builders
	//  in State_49E1A0/State_49F470 compare |sin|/|cos| against
	//  eps (fcomip eps,|v|; ja keeps 0.0f) before multiplying.
	static float SnapEps(float v)
	{
		return (1.1920929e-07f > fabsf(v)) ? 0.0f : v;
	}

	//  Purpose: Hamilton quaternion product (camera_system
	//  Helper_4C8AF0 term order): out = a (x) b, x/y/z/w order.
	static void QuatMul(const float* a, const float* b, float* out)
	{
		const float a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3];
		const float b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3];
		out[0] = a3 * b0 + b3 * a0 + (b2 * a1 - a2 * b1);
		out[1] = b1 * a3 + a1 * b3 + (a2 * b0 - b2 * a0);
		out[2] = a2 * b3 + b2 * a3 + (b1 * a0 - a1 * b0);
		out[3] = a3 * b3 - (a0 * b0 + a2 * b2 + a1 * b1);
	}

	//  Purpose: element node of a GlobalScriptsArray[65]-typed
	//  list (@0x62F310-family access used by the element sends):
	//  buffer = *(list+8's pointee), elemSize =
	//  *(GlobalScriptsArray[65]+0x24); element =
	//  *(buffer + elemSize*index*4). Null-guarded port-side.
	static Node* ListElement65(Node* listNode, int index)
	{
		if (!listNode || (uintptr_t)listNode < 0x1000000 || index < 0 || !GlobalScriptsArray[65])
			return nullptr;
		const int elemSize = *(int*)((char*)GlobalScriptsArray[65] + 0x24);
		if (elemSize == 0)
			return nullptr;
		//  Port ListType storage is a std::vector<char>* (listNode
		//  carries the list word); native [[word+4]+4] does not exist.
		auto* list = (std::vector<char>*)(uintptr_t)listNode;
		const size_t stride = (size_t)elemSize * 4;
		if (((size_t)index + 1) * stride > list->size())
			return nullptr;
		return *(Node**)(list->data() + (size_t)index * stride);
	}

	//  Purpose: direction conversion helper @0x496D00 (cdecl
	//  (thread, buf6)): buf[3..5] is the input vec3, converted to
	//  world space on the current node's parent
	//  (ConvertDirectionToWorldSpace @88C9C0, buffer layout
	//  [out3, in3]); the result's Y component is then zeroed and
	//  the vec normalized (1/sqrt(len2) when len2 > 0, x87
	//  fdivr 1.0 path @496EB8) and stored to buf[0..2]. Returns
	//  without storing when thread+0x3C is set (native gate
	//  @496D47 after the conversion call).
	static void Helper_496D00(ScriptThread* thread, float* buf)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int conv[6] = {0, 0, 0, *(int*)&buf[3], *(int*)&buf[4], *(int*)&buf[5]};
		if (node && node->m_Parent)
			node->m_Parent->ConvertDirectionToWorldSpace(conv);
		if (thread->HasCallStackRef())
			return;
		float out[3] = {*(float*)&conv[0], 0.0f, *(float*)&conv[2]};
		const float len2 = out[0] * out[0] + out[1] * out[1] + out[2] * out[2];
		if (len2 != 0.0f)
		{
			const float inv = 1.0f / sqrtf(len2);
			out[0] *= inv;
			out[1] *= inv;
			out[2] *= inv;
		}
		buf[0] = out[0];
		buf[1] = out[1];
		buf[2] = out[2];
	}

	//  Purpose: copy the vec4 stored at src+0x70 (@0x496C60,
	//  thiscall (src, out4), ret 4): copies four dwords from
	//  src+0x70..0x7C to out4. Called in Handler_49CA80 on the
	//  node obtained from the parent's property 0x9E2.
	static void Helper_496C60(Node* src, float* out4)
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

	// Bind the chicken controller's pose and movement slots at startup,
	// in script parameter order (GOG @496FA0).
	static void VmCall_496FA0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* dict = (Node*)(uintptr_t)CommonScriptNode->m_Parameters[0x9C / 4];
		Node* animals = dict ? dict->FindNode("AnimalAnimDict") : nullptr;
		Node* chicken = animals ? animals->FindNode("Chicken") : nullptr;
		const char* const clips[] = {
			"chicken_deathpose01", "chicken_deathpose02", "chicken_deathpose03",
			"chicken_lying", "chicken_shake", "chicken_single_peck", "chicken_double_peck",
			"chicken_walk", "chicken_run", "chicken_run_flap", "chicken_flying"
		};
		for (unsigned i = 0; i < sizeof(clips) / sizeof(clips[0]); ++i)
		{
			Node* slot = chicken ? chicken->FindNode(clips[i]) : nullptr;
			node->_86B4B0(8 + i);
			node->m_Parameters[0x38 / 4 + i] = (uint32_t)(uintptr_t)slot;
			if (thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: matrix-to-quaternion conversion (@0x46BB10,
	//  trace/diagonal branch selection in the native body):
	//  implemented here as the standard trace-based conversion
	//  (database_decal precedent for @46BB10's exact branch
	//  layout). Input is a 4x4 row-major matrix (16 floats),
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

	//  Purpose: quaternion slerp (@0x46C070, ECX = out buffer):
	//  interpolates q0 -> q1 by t into q1 (camera_system
	//  Helper_46C070 port, libm acosf/sinf substituted for the
	//  native CRT leaves).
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

	//  Purpose: rotate vec3 v by quaternion q (normalized by the
	//  caller when needed): v' = v + 2*cross(q.xyz,
	//  cross(q.xyz, v) + q.w*v) -- the expanded form of the
	//  q * (v,0) * conj(q) products in State_49E1A0/State_49F470.
	static void RotateVecByQuat(const float* q, const float* v, float* out)
	{
		const float cx = q[1] * v[2] - q[2] * v[1] + q[3] * v[0];
		const float cy = q[2] * v[0] - q[0] * v[2] + q[3] * v[1];
		const float cz = q[0] * v[1] - q[1] * v[0] + q[3] * v[2];
		out[0] = v[0] + 2.0f * (q[1] * cz - q[2] * cy);
		out[1] = v[1] + 2.0f * (q[2] * cx - q[0] * cz);
		out[2] = v[2] + 2.0f * (q[0] * cy - q[1] * cx);
	}

	//  Purpose: build the axis-angle quat Q = {axis*snapSin,
	//  snapCos} for angle theta = -pi/2 with epsilon-snapped
	//  sin/cos (State_49E1A0/State_49F470 head @49E1E1/@49F4B7:
	//  cos/sin via @4659A0/@465AA0 of push 0xBFC90FDB, snapped
	//  against [0x9BE0D0]), then normalize Q (1/sqrt(len2)
	//  when len2 > 0) for the rotation products that follow.
	static void AxisAngleQuatNeg90(const float* axis, float* qOut)
	{
		const float c = SnapEps(Helper_4659A0(-1.5707963705062866f));
		const float s = SnapEps(Helper_465AA0(-1.5707963705062866f));
		float q[4] = {axis[0] * s, axis[1] * s, axis[2] * s, c};
		const float len2 = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3];
		if (len2 != 0.0f)
		{
			const float inv = 1.0f / sqrtf(len2);
			q[0] *= inv;
			q[1] *= inv;
			q[2] *= inv;
			q[3] *= inv;
		}
		qOut[0] = q[0];
		qOut[1] = q[1];
		qOut[2] = q[2];
		qOut[3] = q[3];
	}

	//  Purpose: park thread handler @0x497280 (field_60; thread
	//  handler for methods 0x13A/0x13B/0x13C/0x19F/0x694/0x697):
	//  AdjustStackSize(2) on state 0, states 1/2 pop via
	//  PopFromStackAndSetCurrent(2), stack size decremented by 2
	//  on the pop paths (add word [thread+0x34],0xFFFE
	//  @4972B2), park epilogue (state=1, Sleeping set /
	//  SleepRealTime cleared, GetSceneTime when SleepRealTime was
	//  clear, sleep deadline -1).
	static void Handler_497280(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(2);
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
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: park thread handler @0x496C90 (thread handler for
	//  method 0x11E; transition target of local @4971F0): like
	//  Handler_497280 but with NO AdjustStackSize on state 0 and
	//  NO stack-size decrement on the pop paths (states 1/2 pop
	//  via @48E8F0(2), default pops); park epilogue.
	static void Handler_496C90(ScriptThread* thread)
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

	//  Purpose: one-shot local proc @0x4971F0 (registered as a null
	//  local; transition target stored by State_497340):
	//  state 0 seeds params+0x14 with a Rand_number (@484FA0 on
	//  tBuiltin) journaled by _86B4B0(3), then registers the
	//  @4971F0 -> @496C90 transition via StoreMethodInformation
	//  (@48CDF0: field_4=-1) on this node with
	//  GlobalScriptsArray[125] (@A3B998); states 1 and the
	//  fall-through gate pop(1) (no ref / -1 / 0 all pop the
	//  callstack, 1 returns), default pops.
	static void Handler_4971F0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			float randValue = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randValue);
			node->_86B4B0(3);
			*(float*)&node->m_Parameters[0x14 / sizeof(uint32_t)] = randValue;
			thread->StoreMethodInformation(&Handler_4971F0, -1, &Handler_496C90,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[125]);
			break;
		}

		case 1:
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(1);
			if (result == 1)
				return;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13C (@0x497300, objdump):
	//  if the node stored at params+0x08 is tagged for unload
	//  (GetIsTaggedForUnload @88D490), journal _86B4B0(0) and
	//  clear params+0x08; then DecreaseStateMessageCount.
	static void State_497300(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* stored = (Node*)(uintptr_t)parameters[0x08 / sizeof(uint32_t)];
		if (stored && stored->GetIsTaggedForUnload())
		{
			node->_86B4B0(0);
			parameters[0x08 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x497340, objdump):
	//  bind animation slots via VmCall_496FA0(thread, 0); gated on thread+0x3C between steps. Sets
	//  script priority 2 (SetScriptPriority @4A0C40), then two
	//  FindNode_Impl lookups on the parent node ("Eeg_EmitterrPoint"
	//  -> params+0x68 journaled _86B4B0(0x14),
	//  "Feather_EmitterrPoint" -> params+0x6C journaled
	//  _86B4B0(0x15); names keep the native double-r spelling),
	//  then StoreMethodInformation(@48CE10: field_4=0) pairing
	//  @497280 -> @4971F0; ends with DecreaseStateMessageCount.
	static void State_497340(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* parent = node->m_Parent;

		VmCall_496FA0(thread, 0);
		if (!thread->HasCallStackRef())
		{
			node->SetScriptPriority(2);

			int found[2] = {0, (int)"Eeg_EmitterrPoint"};
			if (parent)
				parent->FindNode_Impl(found);
			node->_86B4B0(0x14);
			parameters[0x68 / sizeof(uint32_t)] = (uint32_t)found[0];

			if (!thread->HasCallStackRef())
			{
				int found2[2] = {0, (int)"Feather_EmitterrPoint"};
				if (parent)
					parent->FindNode_Impl(found2);
				node->_86B4B0(0x15);
				parameters[0x6C / sizeof(uint32_t)] = (uint32_t)found2[0];

				if (!thread->HasCallStackRef())
				{
					thread->StoreMethodInformation(&Handler_497280, 0, &Handler_4971F0,
					                               node,
					                               (Scriptbaked*)GlobalScriptsArray[125]);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x4973F0, objdump):
	//  reads property 0xF5 of the parent node
	//  (GetScriptEntityPropertyValue @86A6A0) journaled by
	//  _86B4B0(0x16) into params+0x70; ends with
	//  DecreaseStateMessageCount.
	static void State_4973F0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* parent = node->m_Parent;
		uint32_t value = 0;
		if (parent)
			parent->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&value);
		node->_86B4B0(0x16);
		node->m_Parameters[0x70 / sizeof(uint32_t)] = value;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19F (@0x497430, objdump):
	//  forwards args {a0, a1} via TriggerGlobalScript(0x19F,
	//  &{a0, a1}) (@86A340) on the parent node; ends with
	//  DecreaseStateMessageCount.
	static void State_497430(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		const int* data = (const int*)args;
		int buf[2] = {data[0], data[1]};
		Trig(node->m_Parent, 0x19F, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: random-target local proc @0x497470 (registered as
	//  a tINTEGER local; transition target stored by
	//  State_498680): state 0 AdjustStackSize(1), slot0 =
	//  Rand_integer bound 3 ({result, 3} buffer). By slot0 the
	//  candidate param (params+0x38 / +0x3C / +0x40) replaces
	//  params+0x64 when different: TriggerScript(0x47, 0x65,
	//  {candidate, -1}) (@86A2B0) on this node, gate pop(1/2/3),
	//  _86B4B0(0x13), params+0x64 = candidate. Then
	//  CallPropertySetter(0x2D, &{6}) on the parent (@86A6C0;
	//  native buffer base is the reused arg-area slot, word0 = 6),
	//  TriggerGlobalScript(0x6A2, null) on params+0x70, gate4,
	//  AddScriptProperty(7, &{2}) on params+0x70 (@869EA0),
	//  TriggerGlobalScript(0x3E9, null), gate5, then three
	//  Rand_number sends TriggerGlobalScript(0x90 / 0x6A0 / 0x6A1,
	//  &{(rand-0.5)*8}) on params+0x70 with gates 6/7/8. Then the
	//  vec3 at prop 0xD4D of params+0x70 is converted to world
	//  space on this node (ConvertDirectionToWorldSpace
	//  @88C9C0), the vec3 prop 1 is polled (@869E80, 3-word
	//  buffer), the two vec3s are added componentwise and stored
	//  via AddScriptProperty(1, &sum) on params+0x70; gate9,
	//  GetZeroVector (@487F70) is copied to a vec3 and set via
	//  CallPropertySetter(0xD4D, &vec) on params+0x70, then
	//  state=10 + SetSleepTime(-1.0f, false). States 10/11 enter
	//  at gate pop(11) (no ref / -1 / 0 all pop, 1 returns);
	//  default pops: DecrementStackSize once (Adjust was 1).
	static void Handler_497470(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		Node* targetNode = ParamNode(node, 0x70);
		int result = 0;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(1);
			int riBuf[2] = {0, 3};
			if (tBuiltin)
				tBuiltin->Rand_integer(riBuf);
			const int pick = riBuf[0];
			thread->CurrentLocalSlot(0) = pick;
			const uint32_t current = parameters[0x64 / sizeof(uint32_t)];

			if (pick == 0)
			{
				const uint32_t candidate = parameters[0x38 / sizeof(uint32_t)];
				if (current != candidate)
				{
					int buf[2] = {(int)candidate, -1};
					node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
					goto GATE1;
				}
				goto AFTER_PICK;
			}
			if (pick == 1)
			{
				const uint32_t candidate = parameters[0x3C / sizeof(uint32_t)];
				if (current != candidate)
				{
					int buf[2] = {(int)candidate, -1};
					node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
					goto GATE2;
				}
				goto AFTER_PICK;
			}
			{
				const uint32_t candidate = parameters[0x40 / sizeof(uint32_t)];
				if (current != candidate)
				{
					int buf[2] = {(int)candidate, -1};
					node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
					goto GATE3;
				}
				goto AFTER_PICK;
			}
		}

		case 1:
		GATE1:
			if (thread->HasCallStackRef())
			{
				result = thread->PopFromStackAndSetCurrent(1);
				if (result == -1)
					goto POP_EXIT;
				if (result == 1)
					return;
			}
			node->_86B4B0(0x13);
			parameters[0x64 / sizeof(uint32_t)] = parameters[0x38 / sizeof(uint32_t)];
			goto AFTER_PICK;

		case 2:
		GATE2:
			if (thread->HasCallStackRef())
			{
				result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
					goto POP_EXIT;
				if (result == 1)
					return;
			}
			node->_86B4B0(0x13);
			parameters[0x64 / sizeof(uint32_t)] = parameters[0x3C / sizeof(uint32_t)];
			goto AFTER_PICK;

		case 3:
		GATE3:
			if (thread->HasCallStackRef())
			{
				result = thread->PopFromStackAndSetCurrent(3);
				if (result == -1)
					goto POP_EXIT;
				if (result == 1)
					return;
			}
			node->_86B4B0(0x13);
			parameters[0x64 / sizeof(uint32_t)] = parameters[0x40 / sizeof(uint32_t)];
			goto AFTER_PICK;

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
		case 11:
			goto GATE11;

		default:
			goto POP_EXIT;
		}

	AFTER_PICK:
		if (node->m_Parent)
		{
			int setterWord = 6;
			node->m_Parent->CallPropertySetter(0x2D, &setterWord);
		}
		Trig(targetNode, 0x6A2, nullptr);

	GATE4:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			int two = 2;
			AddProp(targetNode, 7, &two);
		}
		Trig(targetNode, 0x3E9, nullptr);

	GATE5:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float r = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			float v = (r - 0.5f) * 8.0f;
			Trig(targetNode, 0x90, &v);
		}

	GATE6:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(6);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float r = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			float v = (r - 0.5f) * 8.0f;
			Trig(targetNode, 0x6A0, &v);
		}

	GATE7:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(7);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float r = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			float v = (r - 0.5f) * 8.0f;
			Trig(targetNode, 0x6A1, &v);
		}

	GATE8:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(8);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float inVec[3] = {0.0f, 0.0f, 0.0f};
			if (targetNode)
				targetNode->GetScriptEntityPropertyValue(0xD4D, (uint8_t*)inVec);
			int convBuf[6] = {0, 0, 0, *(int*)&inVec[0], *(int*)&inVec[1], *(int*)&inVec[2]};
			node->ConvertDirectionToWorldSpace(convBuf);
			float pollVec[3] = {0.0f, 0.0f, 0.0f};
			PollVec3_869E80(targetNode, 1, pollVec);
			float sum[3];
			for (int i = 0; i < 3; ++i)
				sum[i] = *(float*)&convBuf[i] + pollVec[i];
			AddProp(targetNode, 1, (int*)sum);
		}

	GATE9:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(9);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			float vec[3] = {((float*)&zeroVec)[0], ((float*)&zeroVec)[1],
			                ((float*)&zeroVec)[2]};
			if (targetNode)
				targetNode->CallPropertySetter(0xD4D, vec);
		}
		thread->GetCurrentStackElement()->m_Current = 10;
		thread->SetSleepTime(-1.0f, false);
		return;

	GATE11:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(11);
			if (result == 1)
				return;
		}

	POP_EXIT:
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: orientation-chase local proc @0x497A10 (registered
	//  with locals tNUMBER, tQUATERNION x2, tVECTOR x2, tNUMBER x2,
	//  tQUATERNION; pushed via PushToCallStack by the flight
	//  handlers): state 0 AdjustStackSize(20); slots 0-3, 4-7 and
	//  16-19 := identity quat {0,0,0,1} ([0x9B70D4]); slots 4-7 :=
	//  parent world orient (GetWorldOrient @88CAE0 on
	//  node->m_Parent). Gate pop(1), then Helper_496D00 converts
	//  the InVector {0,0,1} ([0x9B70C4]) to world direction (Y
	//  zeroed, normalized) into the VECTOR slots 8-10. Gate pop(2),
	//  then slot11-13 := UpVector {0,1,0} ([0x9B70B4]) and a basis
	//  matrix (converted vec, up vec and their cross product,
	//  identity last row) is converted with the
	//  matrix-to-quaternion helper @46BB10 into slots 0-3
	//  (port uses the standard trace conversion, see
	//  Helper_46BB10). Slot14 := param0 > 0 ? 1/param0 : 0 and
	//  slot15 := 0, where param0 is the parameter-stack slot at
	//  CurrentParameterOffset; states 4/5 enter at gate pop(5)
	//  with the same clamp setup. Clamp: slot15 :=
	//  clamp01(slot15 + slot14) (compares against 1.0f/0.0f), and
	//  slot15 <= 0 at the entry check pops the callstack
	//  (comiss 1.0, slot15; jbe pop-exit). Slerp: Helper_46C070
	//  (@46C070) from the slots 0-3 quat toward the parent world
	//  quat by slot15 into slots 16-19. Two
	//  GetWorldOrient calls on the grandparent (parent->m_Parent,
	//  @88CAE0, the second overwriting the first buffer) feed the
	//  two quaternion products @4981DD/@4983CA (conj(grandparent)
	//  products with the slerp result, Hamilton order as in
	//  QuatMul); the final quat is SetOrient (@88DB20) on the
	//  parent node. Gate pop(3), then the frame-wait epilogue:
	//  state=4, SetFrameWait(IsSceneTimeSynced ? TotalFrames+1 :
	//  NewFrameNumber+1) ([0xA3DCE4]/[0xA3DCE0] inline). Pop-exit
	//  decrements the stack size by 20 then pops.
	static void Handler_497A10(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(20);
			const float ident[4] = {0.0f, 0.0f, 0.0f, 1.0f};
			for (int base = 0; base <= 16; base += 4)
			{
				if (base == 8 || base == 12)
					continue;
				for (int i = 0; i < 4; ++i)
					slotF(base + i) = ident[i];
			}
			if (node->m_Parent)
			{
				int quat[4] = {0, 0, 0, 0};
				node->m_Parent->GetWorldOrient(quat);
				for (int i = 0; i < 4; ++i)
					slotF(4 + i) = *(float*)&quat[i];
			}
			goto GATE1;
		}

		case 1:
			goto GATE1;

		case 2:
			goto GATE2;

		case 3:
			goto GATE3;

		case 4:
		case 5:
			goto GATE5;

		default:
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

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
			float buf[6] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
			ScriptThread::CurrentScriptNode = node;
			Helper_496D00(thread, buf);
			slotF(8) = buf[0];
			slotF(9) = buf[1];
			slotF(10) = buf[2];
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
		{
			slotF(11) = 0.0f;
			slotF(12) = 1.0f;
			slotF(13) = 0.0f;
			const float vx = slotF(8), vy = slotF(9), vz = slotF(10);
			const float ux = slotF(11), uy = slotF(12), uz = slotF(13);
			float cx = vy * uz - vz * uy;
			float cy = vz * ux - vx * uz;
			float cz = vx * uy - vy * ux;
			float matrix[16] = {0.0f};
			matrix[0] = cx;  matrix[1] = vx;  matrix[2] = ux;
			matrix[4] = cy;  matrix[5] = vy;  matrix[6] = uy;
			matrix[8] = cz;  matrix[9] = vz;  matrix[10] = uz;
			matrix[15] = 1.0f;
			float quat[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			Helper_46BB10(matrix, quat);
			slotF(0) = quat[0];
			slotF(1) = quat[1];
			slotF(2) = quat[2];
			slotF(3) = quat[3];

			const float param0 = *(float*)&thread->StackSlotAt(
				(unsigned int)ScriptThread::CurrentParameterOffset);
			if (param0 > 0.0f)
			{
				slotF(14) = 1.0f / param0;
				slotF(15) = 0.0f;
			}
			else
			{
				slotF(15) = 0.0f;
			}
		}
		goto CLAMP;

	GATE5:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	CLAMP:
		if (1.0f <= slotF(15))
			goto POP_EXIT;
		slotF(15) = slotF(15) + slotF(14);
		if (slotF(15) < 0.0f)
			slotF(15) = 0.0f;
		else if (slotF(15) > 1.0f)
			slotF(15) = 1.0f;
		{
			float quatA[4] = {slotF(0), slotF(1), slotF(2), slotF(3)};
			float quatB[4] = {slotF(4), slotF(5), slotF(6), slotF(7)};
			Helper_46C070(quatA, quatB, slotF(15));
			slotF(16) = quatB[0];
			slotF(17) = quatB[1];
			slotF(18) = quatB[2];
			slotF(19) = quatB[3];

			Node* parent = node->m_Parent;
			float gp1[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			float gp2[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			if (parent && parent->m_Parent)
			{
				int tmp[4] = {0, 0, 0, 0};
				parent->m_Parent->GetWorldOrient(tmp);
				for (int i = 0; i < 4; ++i)
					gp1[i] = *(float*)&tmp[i];
				int tmp2[4] = {0, 0, 0, 0};
				parent->m_Parent->GetWorldOrient(tmp2);
				for (int i = 0; i < 4; ++i)
					gp2[i] = *(float*)&tmp2[i];
			}
			const float slerpQ[4] = {slotF(16), slotF(17), slotF(18), slotF(19)};
			const float conjGp2[4] = {-gp2[0], -gp2[1], -gp2[2], gp2[3]};
			float rel[4];
			QuatMul(conjGp2, slerpQ, rel);
			const float conjRel[4] = {-rel[0], -rel[1], -rel[2], rel[3]};
			float resultQuat[4];
			QuatMul(gp1, conjRel, resultQuat);

			(void)gp1;
			if (parent)
			{
				Orientation orient;
				float* of = (float*)&orient;
				for (int i = 0; i < 4; ++i)
					of[i] = resultQuat[i];
				parent->SetOrient(orient);
			}
		}

	GATE3:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 4;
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
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x697 (@0x498680, objdump):
	//  randomizes the vec3 property 1 of the params+0x70 node
	//  componentwise: poll vec3 prop1, replace Y with
	//  Rand_number+3.0 and AddScriptProperty(1); poll again,
	//  replace Z with Rand_number*6-3 and AddScriptProperty(1);
	//  poll again, replace X with Rand_number*6-3 and
	//  AddScriptProperty(1) (each via PollVec3_869E80 /
	//  AddProp on params+0x70). Then slot0 := 1 when the parent
	//  node's prop 0x2D (re-polled per check) is 2, 3 or 5
	//  (GetScriptEntityPropertyValue @86A6A0), else 0 (slot0 was
	//  zeroed first). Three times: slot1 := Rand_integer(bound
	//  4)+0x45 (if slot0 != 0 and the roll is 0x45, slot1 := 0x47
	//  instead -- the @49886D correction in the first roll, the
	//  later rolls re-roll slot1 the same way), journal
	//  CacheScriptNode _86B4B0(0xDC), and
	//  TriggerGlobalScript(0xF7, &{params+0x6C}) on element
	//  slot1 of the Cache params+0x3F0 list (ListElement65),
	//  gated on thread+0x3C between rolls. Then poll prop 7 of
	//  params+0x70: when < 2, read parent prop 0x7D7 (re-polled);
	//  when nonzero, journal Cache _86B4B0(0xD6) and
	//  TriggerGlobalScript(0xE6, &{element72 of the Cache
	//  params+0x3D8 list, -1}) on the prop-0x7D7 node, gated.
	//  Finally StoreMethodInformation(@48CE10: field_4=0)
	//  pairing @497280 -> @497470; ends with
	//  DecreaseStateMessageCount (early outs when a gate is set).
	static void State_498680(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* targetNode = ParamNode(node, 0x70);
		Node* parent = node->m_Parent;
		auto slotI = [&](int index) -> int&
		{
			return thread->CurrentLocalSlot(index);
		};

		//  Componentwise randomization of vec3 prop 1.
		{
			float vec[3] = {0.0f, 0.0f, 0.0f};
			PollVec3_869E80(targetNode, 1, vec);
			float r = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			vec[1] = r + 3.0f;
			AddProp(targetNode, 1, (int*)vec);
		}
		{
			float vec[3] = {0.0f, 0.0f, 0.0f};
			PollVec3_869E80(targetNode, 1, vec);
			float r = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			vec[2] = r * 6.0f - 3.0f;
			AddProp(targetNode, 1, (int*)vec);
		}
		{
			float vec[3] = {0.0f, 0.0f, 0.0f};
			PollVec3_869E80(targetNode, 1, vec);
			float r = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			vec[0] = r * 6.0f - 3.0f;
			AddProp(targetNode, 1, (int*)vec);
		}

		slotI(0) = 0;
		uint32_t prop2d = 0;
		if (parent)
			parent->GetScriptEntityPropertyValue(0x2D, (uint8_t*)&prop2d);
		if (prop2d == 2)
		{
			slotI(0) = 1;
		}
		else
		{
			uint32_t again = 0;
			if (parent)
				parent->GetScriptEntityPropertyValue(0x2D, (uint8_t*)&again);
			if (again == 3)
			{
				slotI(0) = 1;
			}
			else
			{
				uint32_t third = 0;
				if (parent)
					parent->GetScriptEntityPropertyValue(0x2D, (uint8_t*)&third);
				if (third == 5)
					slotI(0) = 1;
			}
		}

		for (int roll = 0; roll < 3; ++roll)
		{
			int riBuf[2] = {0, 4};
			if (tBuiltin)
				tBuiltin->Rand_integer(riBuf);
			int index = riBuf[0] + 0x45;
			slotI(1) = index;
			if (slotI(0) != 0 && index == 0x45)
				slotI(1) = 0x47;

			Node* listNode = ParamNode(CacheScriptNode, 0x3F0);
			CacheScriptNode->_86B4B0(0xDC);
			Node* element = ListElement65(listNode, slotI(1));
			int buf[1] = {(int)parameters[0x6C / sizeof(uint32_t)]};
			Trig(element, 0xF7, buf);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		uint32_t poll7 = 0;
		PollWord_869E80(targetNode, 7, poll7);
		if ((int)poll7 < 2)
		{
			uint32_t prop7d7 = 0;
			if (parent)
				parent->GetScriptEntityPropertyValue(0x7D7, (uint8_t*)&prop7d7);
			if (prop7d7 != 0)
			{
				uint32_t prop7d7b = 0;
				if (parent)
					parent->GetScriptEntityPropertyValue(0x7D7, (uint8_t*)&prop7d7b);
				Node* listNode = ParamNode(CacheScriptNode, 0x3D8);
				CacheScriptNode->_86B4B0(0xD6);
				Node* element = ListElement65(listNode, 72);
				int buf[2] = {(int)(uintptr_t)element, -1};
				Trig((Node*)(uintptr_t)prop7d7b, 0xE6, buf);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}

		thread->StoreMethodInformation(&Handler_497280, 0, &Handler_497470,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[125]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x696, second registration
	//  (@0x49B780, objdump): when params+0x08 is set, checks
	//  HasPropertyId(Cache params+0xDC) on it (@86A130,
	//  ga = {0, CacheParamDC}); reads prop 0xF5 of it (a node);
	//  reads that node's prop 0x696: outside [0, 2] (re-polled
	//  per check, negative or > 2) transitions via
	//  StoreMethodInformation(@48CDF0: field_4=-1) pairing
	//  @49A1B0 -> @4997C0. Inside the range, computes the squared
	//  distance between the parent node's world position and the
	//  params+0x08 node's world position into slot0, and when
	//  thread+0x3C is clear and dist2 < params+0x10^2 (comiss
	//  threshold^2 vs dist2, jbe exits) performs the same
	//  transition; ends with DecreaseStateMessageCount.
	static void State_49B780(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* stored = ParamNode(node, 0x08);
		if (!stored)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		int ga[2] = {0, 0};
		if (CacheScriptNode && CacheScriptNode->m_Parameters)
			ga[1] = (int)CacheScriptNode->m_Parameters[0xDC / sizeof(uint32_t)];
		stored->HasPropertyId(ga);
		if (ga[0] == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		uint32_t propF5 = 0;
		stored->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propF5);
		if (propF5 == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		uint32_t prop696 = 0;
		uint32_t propF5b = 0, prop696b = 0;
		if (propF5)
			((Node*)(uintptr_t)propF5)->GetScriptEntityPropertyValue(0x696, (uint8_t*)&prop696);
		if ((int)prop696 < 0)
			goto TRANSITION;

		propF5b = 0;
		stored->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propF5b);
		prop696b = 0;
		if (propF5b)
			((Node*)(uintptr_t)propF5b)->GetScriptEntityPropertyValue(0x696, (uint8_t*)&prop696b);
		if ((int)prop696b > 2)
			goto TRANSITION;

		{
			Vector4f parentPos(0.0f, 0.0f, 0.0f, 0.0f);
			Vector4f storedPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (node->m_Parent)
				node->m_Parent->GetWorldPos(parentPos);
			stored->GetWorldPos(storedPos);
			const float* pf = (const float*)&parentPos;
			const float* sf = (const float*)&storedPos;
			const float d0 = pf[0] - sf[0];
			const float d1 = pf[1] - sf[1];
			const float d2 = pf[2] - sf[2];
			const float dist2 = d0 * d0 + d1 * d1 + d2 * d2;
			thread->CurrentLocalSlot(0) = *(int*)&dist2;
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			const float threshold = *(float*)&parameters[0x10 / sizeof(uint32_t)];
			if (!(threshold * threshold <= dist2))
				goto TRANSITION;
		}
		thread->DecreaseStateMessageCount();
		return;

	TRANSITION:
		thread->StoreMethodInformation(&Handler_49A1B0, -1, &Handler_4997C0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[125]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x696, first registration
	//  (@0x4A01C0, objdump): when params+0x08 is set, checks
	//  HasPropertyId(Cache params+0xCC) on it; polls its prop 0
	//  (@869E80) -- nonzero exits. Reads prop 0x696 of the node
	//  at its prop 0xF5 (re-polled per check): 0 sets slot0 = 2
	//  and exits; < 1 or > 2 transitions via
	//  StoreMethodInformation(@48CDF0: field_4=-1) pairing
	//  @498AC0 -> @49EA50. In range [1, 2], computes the squared
	//  distance between the F5 node's parent's world position
	//  and the params+0x08 node's world position into slot1,
	//  and when thread+0x3C is clear and dist2 <
	//  params+0x10^2 (comiss threshold^2 vs dist2, jbe exits)
	//  performs the same transition; ends with
	//  DecreaseStateMessageCount.
	static void State_4A01C0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* stored = ParamNode(node, 0x08);
		if (!stored)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		int ga[2] = {0, 0};
		if (CacheScriptNode && CacheScriptNode->m_Parameters)
			ga[1] = (int)CacheScriptNode->m_Parameters[0xCC / sizeof(uint32_t)];
		stored->HasPropertyId(ga);
		if (ga[0] == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		uint32_t poll0 = 0;
		PollWord_869E80(stored, 0, poll0);
		if (poll0 != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		uint32_t propF5 = 0;
		stored->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propF5);
		uint32_t prop696 = 0;
		uint32_t propF5b = 0, prop696b = 0, propF5c = 0, prop696c = 0;
		if (propF5)
			((Node*)(uintptr_t)propF5)->GetScriptEntityPropertyValue(0x696, (uint8_t*)&prop696);
		if (prop696 == 0)
		{
			thread->CurrentLocalSlot(0) = 2;
			thread->DecreaseStateMessageCount();
			return;
		}

		propF5b = 0;
		stored->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propF5b);
		prop696b = 0;
		if (propF5b)
			((Node*)(uintptr_t)propF5b)->GetScriptEntityPropertyValue(0x696, (uint8_t*)&prop696b);
		if ((int)prop696b < 1)
			goto TRANSITION;

		propF5c = 0;
		stored->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propF5c);
		prop696c = 0;
		if (propF5c)
			((Node*)(uintptr_t)propF5c)->GetScriptEntityPropertyValue(0x696, (uint8_t*)&prop696c);
		if ((int)prop696c > 2)
			goto TRANSITION;

		{
			Node* f5Node = (Node*)(uintptr_t)propF5c;
			Node* f5Parent = f5Node ? f5Node->m_Parent : nullptr;
			Vector4f parentPos(0.0f, 0.0f, 0.0f, 0.0f);
			Vector4f storedPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (f5Parent)
				f5Parent->GetWorldPos(parentPos);
			stored->GetWorldPos(storedPos);
			const float* pf = (const float*)&parentPos;
			const float* sf = (const float*)&storedPos;
			const float d0 = pf[0] - sf[0];
			const float d1 = pf[1] - sf[1];
			const float d2 = pf[2] - sf[2];
			const float dist2 = d0 * d0 + d1 * d1 + d2 * d2;
			thread->CurrentLocalSlot(1) = *(int*)&dist2;
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			const float threshold = *(float*)&parameters[0x10 / sizeof(uint32_t)];
			if (!(threshold * threshold <= dist2))
				goto TRANSITION;
		}
		thread->DecreaseStateMessageCount();
		return;

	TRANSITION:
		thread->StoreMethodInformation(&Handler_498AC0, -1, &Handler_49EA50,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[125]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: spin-up thread handler @0x49E070 (thread handler
	//  for methods 0x699/0x69B; transition target of
	//  State_49E9F0): state 0 AdjustStackSize(4), slots 0-3 :=
	//  identity quat {0,0,0,1} ([0x9B70D4]), then
	//  TriggerGlobalScript(0x3E9, null) (@86A340) on
	//  params+0x70. Gate pop(1); states 2/3 enter at gate pop(3).
	//  Epilogue: state=2, PushToCallStack(@48E700)
	//  Handler_498AC0 with arg 0 on this node (dummy
	//  GlobalScriptsArray[125]); return. Pop-exit decrements the
	//  stack size by 4 then pops.
	static void Handler_49E070(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(4);
			const float zeroF = 0.0f, oneF = 1.0f;
			thread->CurrentLocalSlot(0) = *(int*)&zeroF;
			thread->CurrentLocalSlot(1) = *(int*)&zeroF;
			thread->CurrentLocalSlot(2) = *(int*)&zeroF;
			thread->CurrentLocalSlot(3) = *(int*)&oneF;
			Node* targetNode = ParamNode(node, 0x70);
			Trig(targetNode, 0x3E9, nullptr);
			goto GATE1;
		}

		case 1:
			goto GATE1;

		case 2:
		case 3:
			goto GATE3;

		default:
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

	GATE1:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto EPILOGUE;

	GATE3:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	EPILOGUE:
		thread->GetCurrentStackElement()->m_Current = 2;
		thread->PushToCallStack(&Handler_498AC0, 0, node,
		                        (void*)GlobalScriptsArray[125]);
		return;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x11E (@0x49E9F0, objdump):
	//  StoreMethodInformation(@48CDF0: field_4=-1) pairing
	//  @496C90 -> @49E070 on the current node with
	//  GlobalScriptsArray[125]; then DecreaseStateMessageCount.
	static void State_49E9F0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_496C90, -1, &Handler_49E070,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[125]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x694 (@0x49E9C0, objdump):
	//  StoreMethodInformation(@48CE10: field_4=0) pairing
	//  @497280 -> @49E070; then DecreaseStateMessageCount.
	static void State_49E9C0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_497280, 0, &Handler_49E070,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[125]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x698, first registration
	//  (@0x49EA20, objdump): StoreMethodInformation(@48CDF0:
	//  field_4=-1) pairing @498AC0 -> @49A1B0; then decrease.
	static void State_49EA20(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_498AC0, -1, &Handler_49A1B0,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[125]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x69B, first registration
	//  (@0x49E990, objdump): StoreMethodInformation(@48CE10:
	//  field_4=0) pairing @49E070 -> @49BA10; then decrease.
	static void State_49E990(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_49E070, 0, &Handler_49BA10,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[125]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x69B, third registration
	//  (@0x49E010, objdump): StoreMethodInformation(@48CDF0:
	//  field_4=-1) pairing @49DA40 -> @49BA10; then decrease.
	static void State_49E010(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_49DA40, -1, &Handler_49BA10,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[125]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x698, second registration
	//  (@0x49F340, objdump): StoreMethodInformation(@48CDF0:
	//  field_4=-1) pairing @49EA50 -> @49A1B0; then decrease.
	static void State_49F340(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_49EA50, -1, &Handler_49A1B0,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[125]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x69A, second registration
	//  (@0x49F3E0, objdump): StoreMethodInformation(@48CDF0:
	//  field_4=-1) pairing @4997C0 -> @49CA80; then decrease.
	static void State_49F3E0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_4997C0, -1, &Handler_49CA80,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[125]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x69B, second registration
	//  (@0x49F410, objdump): StoreMethodInformation(@48CDF0:
	//  field_4=-1) pairing @49A1B0 -> @49BA10; then decrease.
	static void State_49F410(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_49A1B0, -1, &Handler_49BA10,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[125]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x69A, third registration
	//  (@0x49F440, objdump): StoreMethodInformation(@48CDF0:
	//  field_4=-1) pairing @49A1B0 -> @49CA80; then decrease.
	static void State_49F440(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_49A1B0, -1, &Handler_49CA80,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[125]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x69A, fourth registration
	//  (@0x49E040, objdump): StoreMethodInformation(@48CDF0:
	//  field_4=-1) pairing @49DA40 -> @49CA80; then decrease.
	static void State_49E040(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_49DA40, -1, &Handler_49CA80,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[125]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x695, first registration
	//  (@0x49F270, objdump): TriggerGlobalScript(0x69D, &{0.0f})
	//  (@86A340) on the params+0x70 node; gated on thread+0x3C;
	//  polls prop 7 of that node (@869E80): == 1 transitions via
	//  StoreMethodInformation(@48CDF0: field_4=-1) pairing
	//  @49EA50 -> @49A1B0, otherwise @49EA50 -> @498AC0; ends
	//  with DecreaseStateMessageCount.
	static void State_49F270(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* targetNode = ParamNode(node, 0x70);
		float zero = 0.0f;
		Trig(targetNode, 0x69D, &zero);
		if (!thread->HasCallStackRef())
		{
			uint32_t poll7 = 0;
			PollWord_869E80(targetNode, 7, poll7);
			if (poll7 == 1)
			{
				thread->StoreMethodInformation(&Handler_49EA50, -1, &Handler_49A1B0,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[125]);
			}
			else
			{
				thread->StoreMethodInformation(&Handler_49EA50, -1, &Handler_498AC0,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[125]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x69A, first registration
	//  (@0x49F2F0, objdump): polls prop 7 of the params+0x70 node
	//  (@869E80); when == 1, StoreMethodInformation(@48CDF0:
	//  field_4=-1) pairing @49EA50 -> @49CA80; ends with
	//  DecreaseStateMessageCount.
	static void State_49F2F0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* targetNode = ParamNode(node, 0x70);
		uint32_t poll7 = 0;
		PollWord_869E80(targetNode, 7, poll7);
		if (poll7 == 1)
		{
			thread->StoreMethodInformation(&Handler_49EA50, -1, &Handler_49CA80,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[125]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x695, second registration
	//  (@0x49F370, objdump): TriggerGlobalScript(0x69D, &{0.0f})
	//  on params+0x70; gated; TriggerGlobalScript(0x6A2, null);
	//  gated; StoreMethodInformation(@48CDF0: field_4=-1)
	//  pairing @4997C0 -> @49A1B0; ends with
	//  DecreaseStateMessageCount.
	static void State_49F370(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* targetNode = ParamNode(node, 0x70);
		float zero = 0.0f;
		Trig(targetNode, 0x69D, &zero);
		if (!thread->HasCallStackRef())
		{
			Trig(targetNode, 0x6A2, nullptr);
			if (!thread->HasCallStackRef())
			{
				thread->StoreMethodInformation(&Handler_4997C0, -1, &Handler_49A1B0,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[125]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: spin/flight thread handler @0x49DA40 (thread
	//  handler for methods 0x69A/0x69B; transition target of
	//  State_49E1A0/State_49F470): NO AdjustStackSize on state 0.
	//  Sequential gates pop(1..5,7,8,10,11,12,14,15) interleaved
	//  with: TriggerGlobalScript(0x6A2, null) on params+0x70,
	//  AddScriptProperty(7, &{3}), TriggerGlobalScript(0x90,
	//  &{2*pi [0x9B37CC]}), two Rand_number sends
	//  TriggerGlobalScript(0x6A0/0x6A1, &{(rand-0.5)*pi
	//  [0x9BE0CC]}), the vec3 prop 0xD4D conversion + prop-1 poll
	//  sum stored via AddScriptProperty(1) (same shape as
	//  Handler_497470's tail, ConvertDirectionToWorldSpace on
	//  this node), GetZeroVector vec set via
	//  CallPropertySetter(0xD4D) on params+0x70, then state=6 +
	//  SetSleepTime(0.5f, false) (@48F2E0, push 0x3F000000).
	//  States 6/7 enter at gate pop(7): TriggerGlobalScript
	//  (0x6A2), gate pop(8), then AdjustStackSize(1) appending
	//  slot = 4.0f ([0x9B355C], stored at the pre-adjust stack
	//  size index), state=9, PushToCallStack Handler_497A10
	//  arg 1. State 9 enters with DecrementStackSize, gate
	//  pop(10): AddScriptProperty(7, &{1}), TriggerGlobalScript
	//  (0x6A2), gate pop(11):
	//  TriggerGlobalScript(0x677, &{params+0x14+5.0f}) on this
	//  node, gate pop(12), then AdjustStackSize(1) appending
	//  slot = 5.0f ([0x9BBEC8]), state=13, PushToCallStack
	//  Handler_497A10 arg 1. State 13 enters with
	//  DecrementStackSize, gate pop(14): StoreMethodInformation
	//  (@48CDF0: field_4=-1) pairing @49DA40 -> @49A1B0, gate
	//  pop(15) (no ref / fall-through pops). Pop-exit pops the
	//  callstack with no stack-size decrement (the two
	//  Adjust(1) pushes are balanced by the state 9/13-entry
	//  decrements).
	static void Handler_49DA40(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		Node* targetNode = ParamNode(node, 0x70);
		int result = 0;
		auto appendSlot = [&]() -> int&
		{
			unsigned int idx = 0;
			while (thread->GetStackSlotContents(idx) != nullptr)
				++idx;
			return thread->StackSlotAt(idx ? idx - 1 : 0);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			Trig(targetNode, 0x6A2, nullptr);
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
		case 7:
			goto GATE7;

		case 8:
			goto GATE8;

		case 9:
			thread->DecrementStackSize();
			goto GATE10;

		case 10:
			goto GATE10;

		case 11:
			goto GATE11;

		case 12:
			goto GATE12;

		case 13:
			thread->DecrementStackSize();
			goto GATE14;

		case 14:
			goto GATE14;

		case 15:
			goto GATE15;

		default:
			goto POP_EXIT;
		}

	GATE1:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			int three = 3;
			AddProp(targetNode, 7, &three);
		}
		{
			float twoPi = 6.2831854820251465f;
			Trig(targetNode, 0x90, &twoPi);
		}

	GATE2:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float r = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			float v = (r - 0.5f) * 3.1415927410125732f;
			Trig(targetNode, 0x6A0, &v);
		}

	GATE3:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float r = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			float v = (r - 0.5f) * 3.1415927410125732f;
			Trig(targetNode, 0x6A1, &v);
		}

	GATE4:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float inVec[3] = {0.0f, 0.0f, 0.0f};
			if (targetNode)
				targetNode->GetScriptEntityPropertyValue(0xD4D, (uint8_t*)inVec);
			int convBuf[6] = {0, 0, 0, *(int*)&inVec[0], *(int*)&inVec[1], *(int*)&inVec[2]};
			node->ConvertDirectionToWorldSpace(convBuf);
			float pollVec[3] = {0.0f, 0.0f, 0.0f};
			PollVec3_869E80(targetNode, 1, pollVec);
			float sum[3];
			for (int i = 0; i < 3; ++i)
				sum[i] = *(float*)&convBuf[i] + pollVec[i];
			AddProp(targetNode, 1, (int*)sum);
		}

	GATE5:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			float vec[3] = {((float*)&zeroVec)[0], ((float*)&zeroVec)[1],
			                ((float*)&zeroVec)[2]};
			if (targetNode)
				targetNode->CallPropertySetter(0xD4D, vec);
		}
		thread->GetCurrentStackElement()->m_Current = 6;
		thread->SetSleepTime(0.5f, false);
		return;

	GATE7:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(7);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		Trig(targetNode, 0x6A2, nullptr);

	GATE8:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(8);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			//  Native appends one slot at the pre-adjust stack
			//  size index ([thread+0x34] & 0xFFFF) with 4.0f; it
			//  becomes the parameter (argNumber 1) of the pushed
			//  Handler_497A10 call.
			thread->AdjustStackSize(1);
			appendSlot() = FloatWord(4.0f);
		}
		thread->GetCurrentStackElement()->m_Current = 9;
		thread->PushToCallStack(&Handler_497A10, 1, node,
		                        (void*)GlobalScriptsArray[125]);
		return;

	GATE10:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(10);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			int one = 1;
			AddProp(targetNode, 7, &one);
		}
		Trig(targetNode, 0x6A2, nullptr);

	GATE11:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(11);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = *(float*)&parameters[0x14 / sizeof(uint32_t)] + 5.0f;
			Trig(node, 0x677, &v);
		}

	GATE12:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(12);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->AdjustStackSize(1);
		appendSlot() = FloatWord(5.0f);
		thread->GetCurrentStackElement()->m_Current = 13;
		thread->PushToCallStack(&Handler_497A10, 1, node,
		                        (void*)GlobalScriptsArray[125]);
		return;

	GATE14:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(14);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->StoreMethodInformation(&Handler_49DA40, -1, &Handler_49A1B0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[125]);

	GATE15:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(15);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	POP_EXIT:
		thread->PopFromCallstack();
	}

	//  Purpose: flight thread handler @0x49EA50 (thread handler
	//  for methods 0x695/0x698/0x69A; transition target of
	//  State_49F270/State_49F2F0): state 0 AdjustStackSize(7).
	//  TriggerGlobalScript(0x6A2, null) on params+0x70, gate1;
	//  TriggerGlobalScript(0x93, null), gate2; Rand_number R,
	//  _86B4B0(3) on this node, params+0x14 := R,
	//  TriggerGlobalScript(0x677, &{R+5.0f}) on params+0x70;
	//  gate3. Slot0 := 0; when params+0x64 != params+0x5C,
	//  TriggerScript(0x47, 0x65, {params+0x5C, -1}) on this node,
	//  gate4, _86B4B0(0x13), params+0x64 := params+0x5C.
	//  Slot1 := 0, then 1 when the parent's prop 0x2D (re-polled
	//  per check @86A6A0) is 2, 3 or 5. Rand_integer(bound 4) ->
	//  slot2 := roll+0x45 (if slot1 != 0 and slot2 == 0x45,
	//  slot2 += 2); Cache _86B4B0(0xDC);
	//  TriggerGlobalScript(0xF7, &{params+0x6C}) on element
	//  slot2 of the Cache params+0x3F0 list; gate5. Rand_number
	//  < 0.2f ([0x9B3B90]): Cache _86B4B0(0xDC),
	//  TriggerGlobalScript(0xF7, &{params+0x68}) on element73
	//  (offset elemSize*0x124) of the same list; gate6.
	//  Parent prop 0x7D7 (re-polled): when nonzero, Cache
	//  _86B4B0(0xD6), TriggerGlobalScript(0xE6,
	//  &{element72 of Cache params+0x3D8 list, -1}) on the
	//  prop-0x7D7 node, gate pop(7) (shared tail @49EF0E).
	//  Loop head @49EFAB: slot0 := 0 on the gate-15 entry path;
	//  Rand_integer(bound 0x1C2) -> slot3, Rand_number -> slot4
	//  (float), Rand_number -> slot5 (float). Slot3 dispatch:
	//  [0,449] -> block A @49F0CB, [450,599] -> block B
	//  @49F030, else slot6 := 2 and loop. Block A:
	//  TriggerGlobalScript(0x677, &{params+0x14+5.0f}) on
	//  params+0x70, gate8; when slot0 == 0,
	//  TriggerGlobalScript(0x6A0, &{-(slot5*0.8f)
	//  [0x9B3B80]}) on params+0x70, gate9; then
	//  AddScriptProperty(7, &{1}) on params+0x70,
	//  TriggerGlobalScript(0x69D, &{-3.0f [0x9B4A44]}), gate10,
	//  state=11, SetSleepTime(slot4, false); return.
	//  Block B: TriggerGlobalScript(0x677, &{params+0x14+5.0f}),
	//  gate17 (pop 0x11), AdjustStackSize(1) appending slot =
	//  10.0f ([0x9B3BA8]), state=18 (0x12), PushToCallStack
	//  Handler_497A10 arg 1; return.
	//  States 11/12 enter at gate pop(12):
	//  TriggerGlobalScript(0x6A0, &{0.0f}) on params+0x70,
	//  gate13, state=14, then SetSleepTime(slot4*2.0f
	//  ([0x9B363C]), false) @49EF5F; return.
	//  States 14/15 enter at gate pop(15):
	//  StoreMethodInformation(@48CDF0: field_4=-1) pairing
	//  @49EA50 -> @4997C0, gate pop(16) (shared @49EF0E tail;
	//  non-1 results fall through to the loop head), then the
	//  loop head above.
	//  States 18/19 enter with DecrementStackSize, gate pop(19)
	//  (0x13), state=20, then the SetSleepTime(slot4*2) tail.
	//  States 20/21 enter at gate pop(21) (0x15), slot0 := 0,
	//  then the loop head. Pop-exit decrements by 7 then pops.
	static void Handler_49EA50(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		Node* targetNode = ParamNode(node, 0x70);
		Node* parent = node->m_Parent;
		int result = 0;
		auto slotI = [&](int index) -> int&
		{
			return thread->CurrentLocalSlot(index);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto appendSlot = [&]() -> int&
		{
			unsigned int idx = 0;
			while (thread->GetStackSlotContents(idx) != nullptr)
				++idx;
			return thread->StackSlotAt(idx ? idx - 1 : 0);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(7);
			Trig(targetNode, 0x6A2, nullptr);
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
		case 12:
			goto GATE12;

		case 13:
			goto GATE13;

		case 14:
		case 15:
			goto GATE15;

		case 16:
			goto GATE16;

		case 17:
			goto GATE17;

		case 18:
		case 19:
			thread->DecrementStackSize();
			goto GATE19;

		case 20:
		case 21:
			goto GATE21;

		default:
			goto POP_EXIT;
		}

	GATE1:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		Trig(targetNode, 0x93, nullptr);

	GATE2:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float r = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			node->_86B4B0(3);
			*(float*)&parameters[0x14 / sizeof(uint32_t)] = r;
			float v = r + 5.0f;
			Trig(targetNode, 0x677, &v);
		}

	GATE3:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		slotI(0) = 0;
		if (parameters[0x64 / sizeof(uint32_t)] != parameters[0x5C / sizeof(uint32_t)])
		{
			int buf[2] = {(int)parameters[0x5C / sizeof(uint32_t)], -1};
			node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
			goto GATE4;
		}
		goto PROP2D;

	GATE4:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(0x13);
		parameters[0x64 / sizeof(uint32_t)] = parameters[0x5C / sizeof(uint32_t)];

	PROP2D:
		slotI(1) = 0;
		{
			uint32_t v = 0;
			if (parent)
				parent->GetScriptEntityPropertyValue(0x2D, (uint8_t*)&v);
			if (v == 2)
			{
				slotI(1) = 1;
			}
			else
			{
				uint32_t v2 = 0;
				if (parent)
					parent->GetScriptEntityPropertyValue(0x2D, (uint8_t*)&v2);
				if (v2 == 3)
				{
					slotI(1) = 1;
				}
				else
				{
					uint32_t v3 = 0;
					if (parent)
						parent->GetScriptEntityPropertyValue(0x2D, (uint8_t*)&v3);
					if (v3 == 5)
						slotI(1) = 1;
				}
			}
		}
		{
			int riBuf[2] = {0, 4};
			if (tBuiltin)
				tBuiltin->Rand_integer(riBuf);
			slotI(2) = riBuf[0] + 0x45;
		}
		{
			Node* listNode = ParamNode(CacheScriptNode, 0x3F0);
			CacheScriptNode->_86B4B0(0xDC);
			Node* element = ListElement65(listNode, slotI(2));
			int buf[1] = {(int)parameters[0x6C / sizeof(uint32_t)]};
			Trig(element, 0xF7, buf);
		}

	GATE5:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		if (slotI(1) != 0 && slotI(2) == 0x45)
			slotI(2) += 2;
		{
			float r = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			if (r < 0.2f)
			{
				Node* listNode = ParamNode(CacheScriptNode, 0x3F0);
				CacheScriptNode->_86B4B0(0xDC);
				Node* element = ListElement65(listNode, 73);
				int buf[1] = {(int)parameters[0x68 / sizeof(uint32_t)]};
				Trig(element, 0xF7, buf);
				goto GATE6;
			}
		}

	GATE6:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(6);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	AFTER_GATE6:
		{
			uint32_t prop7d7 = 0;
			if (parent)
				parent->GetScriptEntityPropertyValue(0x7D7, (uint8_t*)&prop7d7);
			if (prop7d7 == 0)
				goto LOOP_HEAD;
			uint32_t prop7d7b = 0;
			if (parent)
				parent->GetScriptEntityPropertyValue(0x7D7, (uint8_t*)&prop7d7b);
			Node* listNode = ParamNode(CacheScriptNode, 0x3D8);
			CacheScriptNode->_86B4B0(0xD6);
			Node* element = ListElement65(listNode, 72);
			int buf[2] = {(int)(uintptr_t)element, -1};
			Trig((Node*)(uintptr_t)prop7d7b, 0xE6, buf);
		}

	GATE7:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(7);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto LOOP_HEAD;

	GATE12:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(12);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float zero = 0.0f;
			Trig(targetNode, 0x6A0, &zero);
		}

	GATE13:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(13);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 14;
		goto SLEEP2;

	GATE15:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(15);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->StoreMethodInformation(&Handler_49EA50, -1, &Handler_4997C0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[125]);

	GATE16:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(16);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	LOOP_HEAD:
		{
			int riBuf[2] = {0, 0x1C2};
			if (tBuiltin)
				tBuiltin->Rand_integer(riBuf);
			slotI(3) = riBuf[0];
			float r1 = 0.0f, r2 = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&r1);
			slotF(4) = r1;
			if (tBuiltin)
				tBuiltin->Rand_number(&r2);
			slotF(5) = r2;
		}
		if (slotI(3) < 0)
		{
			if (slotI(3) < 0x1C2 && slotI(3) > 0x257)
			{
				//  unreachable in native signed chain; kept for shape
			}
			if (slotI(3) >= 0x1C2 && slotI(3) <= 0x257)
				goto BLOCK_B;
			slotI(6) = 2;
			goto LOOP_HEAD;
		}
		if (slotI(3) <= 0x1C1)
			goto BLOCK_A;
		if (slotI(3) >= 0x1C2 && slotI(3) <= 0x257)
			goto BLOCK_B;
		slotI(6) = 2;
		goto LOOP_HEAD;

	BLOCK_B:
		{
			float v = *(float*)&parameters[0x14 / sizeof(uint32_t)] + 5.0f;
			Trig(targetNode, 0x677, &v);
		}

	GATE17:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(17);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->AdjustStackSize(1);
		appendSlot() = FloatWord(10.0f);
		thread->GetCurrentStackElement()->m_Current = 18;
		thread->PushToCallStack(&Handler_497A10, 1, node,
		                        (void*)GlobalScriptsArray[125]);
		return;

	BLOCK_A:
		{
			float v = *(float*)&parameters[0x14 / sizeof(uint32_t)] + 5.0f;
			Trig(targetNode, 0x677, &v);
		}

	GATE8:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(8);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		if (slotI(0) == 0)
		{
			float v = -(slotF(5) * 0.8f);
			Trig(targetNode, 0x6A0, &v);
			goto GATE9;
		}
		goto AFTER_BLOCK_A_SEND;

	GATE9:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(9);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	AFTER_BLOCK_A_SEND:
		{
			int one = 1;
			AddProp(targetNode, 7, &one);
		}
		{
			float neg3 = -3.0f;
			Trig(targetNode, 0x69D, &neg3);
		}

	GATE10:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(10);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 11;
		thread->SetSleepTime(slotF(4), false);
		return;

	GATE19:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(19);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 20;

	SLEEP2:
		thread->SetSleepTime(slotF(4) * 2.0f, false);
		return;

	GATE21:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(21);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		slotI(0) = 0;
		goto LOOP_HEAD;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: flight thread handler @0x498AC0 (thread handler
	//  for methods 0x696/0x698): state 0 AdjustStackSize(6),
	//  TriggerGlobalScript(0x6A2, null) on params+0x70, gate1,
	//  TriggerGlobalScript(0x93, null), gate2, then
	//  AdjustStackSize(1) appending a slot set to 3.0f
	//  ([0x9B3798], at the pre-adjust stack-size index), state=3,
	//  PushToCallStack Handler_497A10 arg 1; return.
	//  State 3 enters with DecrementStackSize, gate pop(4):
	//  TriggerScript(0x47, 0x65, {params+0x44, -1}) on this node
	//  (unconditional), gate pop(5) (no-ref/0 fall through to the
	//  rand setup @498CEA -- params+0x64 is NOT updated on this
	//  path), then the rand setup: Rand_integer(bound 0x3B6) ->
	//  slot2, Rand_number -> slot3 (float), Rand_number -> slot4
	//  (float), _86B4B0(3) + Rand_number -> params+0x14,
	//  Rand_number < 0.2f ([0x9B3B90]) takes the prop-0x7D7 detour
	//  (parent prop re-polled, Cache _86B4B0(0xD6),
	//  TriggerGlobalScript(0xE6, &{element71 of Cache
	//  params+0x3D8, -1}) on the prop node, gate pop(6)).
	//  Dispatch on slot2 (@498E38 signed chain):
	//    <0 or [0,199] -> restart block @499507 (below);
	//    [200,399] -> @49942C: Trig(0x677, &{params+0x14*0.2f})
	//      on params+0x70, gate14, candidate params+0x50
	//      (TriggerScript/_86B4B0(0x13)/params+0x64, gate15),
	//      state=16, SetSleepTime(slot3, false); return;
	//    [400,599] -> @499253: Rand_integer(bound 5) -> slot5;
	//      slot5==0: Trig(0x677, &{params+0x14*3.0f}), gate18,
	//        candidate params+0x58 (gate19) then sleep tail;
	//      else: Trig(0x677, &{params+0x14*0.5f+0.3f
	//        ([0x9B74EC])}), gate20, candidate params+0x54
	//        (gate21) then sleep tail; tail @4993FE:
	//        state=22 (0x16), SetSleepTime(slot3*3.0f, false);
	//    [600,649] -> @4991DE: Trig(0x90, &{slot4}), gate24,
	//      fall through to the frame-wait epilogue @49921D;
	//    [650,699] -> @4991AB: Trig(0x90, &{slot4*2.0f}), gate25
	//      (shared @498CA7: non-1 -> epilogue);
	//    [700,749] -> @49917D: Trig(0x90, &{-slot4}), gate26 shared;
	//    [750,799] -> @49913F: Trig(0x90, &{-(slot4*2.0f)}),
	//      gate27 shared;
	//    [800,899] -> @498FCB: Rand_integer(bound 2) -> slot5;
	//      slot5==0: candidate params+0x4C (gate28), else
	//        candidate params+0x50 (gate29); Trig(0x6A2),
	//        gate30; Trig(0x93), gate31; state=32 (0x20),
	//        SetSleepTime(slot3*5.0f ([0x9BBEC8]), false); return;
	//    [900,949] -> @498EE1: candidate params+0x54 trigger
	//      (gate34), _86B4B0(0x13) then params+0x64 :=
	//      params+0x4C (native stores 0x4C here, kept);
	//      Trig(0x90, &{slot4*pi [0x9BE0CC]}), gate35,
	//      state=36 (0x24), SetSleepTime(slot3*4.0f
	//      ([0x9B355C]), false); return;
	//    else: slot0 := 2, epilogue.
	//  Restart block @499507: Trig(0x6A2), gate7; Trig(0x93),
	//  gate8; Rand_integer(bound 6) -> slot5; candidate by slot5
	//  (0 -> params+0x48 gate9, 1 -> params+0x44 gate10,
	//  else -> params+0x4C gate11) with the usual
	//  TriggerScript/_86B4B0(0x13)/params+0x64 store (skipped
	//  when params+0x64 already equals the candidate); tail:
	//  state=12 (0xC), SetSleepTime(slot3*2.0f, false); return.
	//  Shared gate tail @498CA7 (pop(pushed): -1 pop-exit, 1
	//  return, else frame-wait epilogue) serves states
	//  12/13 (pop 0xD), 16/17 (pop 0x11), 22/23 (pop 0x17),
	//  32/33 (pop 0x21) and the gate-38 tail at @498C9A
	//  (states 36/37 first gate pop(0x25) @498C69 with the
	//  Trig(0x6A2) between). Epilogue @49921D: state=39 (0x27),
	//  SetFrameWait(IsSceneTimeSynced ? TotalFrames+1 :
	//  NewFrameNumber+1) ([0xA3DCE4] when the sync bit is set,
	//  else [0xA3DCE0]). States 39/40 enter at gate pop(0x28)
	//  @498CC8, falling through to the rand setup. Pop-exit
	//  decrements the stack size by 6 then pops.
	static void Handler_498AC0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		Node* targetNode = ParamNode(node, 0x70);
		Node* parent = node->m_Parent;
		int result = 0;
		auto slotI = [&](int index) -> int&
		{
			return thread->CurrentLocalSlot(index);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto appendSlot = [&]() -> int&
		{
			unsigned int idx = 0;
			while (thread->GetStackSlotContents(idx) != nullptr)
				++idx;
			return thread->StackSlotAt(idx ? idx - 1 : 0);
		};
		auto candidatePick = [&](uint32_t candidate, int gate) -> bool
		{
			if (parameters[0x64 / sizeof(uint32_t)] == candidate)
				return true;
			int buf[2] = {(int)candidate, -1};
			node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
			if (thread->HasCallStackRef())
			{
				result = thread->PopFromStackAndSetCurrent(gate);
				if (result == -1)
					return false;
				if (result == 1)
					return false;
			}
			node->_86B4B0(0x13);
			parameters[0x64 / sizeof(uint32_t)] = candidate;
			return true;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(6);
			Trig(targetNode, 0x6A2, nullptr);
			goto GATE1;

		case 1:
			goto GATE1;

		case 2:
			goto GATE2;

		case 3:
			thread->DecrementStackSize();
			goto GATE4;

		case 4:
			goto GATE4;

		case 5:
			goto GATE5;

		case 6:
			goto GATE6_OR_DISPATCH;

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
		case 13:
			goto GATE_SHARED_13;

		case 14:
			goto GATE14;

		case 15:
			goto GATE15;

		case 16:
		case 17:
			goto GATE_SHARED_17;

		case 18:
			goto GATE18_ENTRY;

		case 19:
			goto GATE19_ENTRY;

		case 20:
			goto GATE20;

		case 21:
			goto GATE21;

		case 22:
		case 23:
			goto GATE_SHARED_23;

		case 24:
			goto GATE24;

		case 25:
			goto GATE25;

		case 26:
			goto GATE26;

		case 27:
			goto GATE27;

		case 28:
			goto GATE28;

		case 29:
			goto GATE29;

		case 30:
			goto GATE30;

		case 31:
			goto GATE31;

		case 32:
		case 33:
			goto GATE_SHARED_33;

		case 34:
			goto GATE34;

		case 35:
			goto GATE35;

		case 36:
		case 37:
			goto GATE37;

		case 38:
			goto GATE38;

		case 39:
		case 40:
			goto GATE40;

		default:
			goto POP_EXIT;
		}

	GATE1:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		Trig(targetNode, 0x93, nullptr);

	GATE2:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->AdjustStackSize(1);
		appendSlot() = FloatWord(3.0f);
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->PushToCallStack(&Handler_497A10, 1, node,
		                        (void*)GlobalScriptsArray[125]);
		return;

	GATE4:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			int buf[2] = {(int)parameters[0x44 / sizeof(uint32_t)], -1};
			node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
		}

	GATE5:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto RAND_SETUP;

	GATE37:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(0x25);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		Trig(targetNode, 0x6A2, nullptr);

	GATE38:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(0x26);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto EPILOGUE;

	GATE40:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(0x28);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	RAND_SETUP:
		{
			int riBuf[2] = {0, 0x3B6};
			if (tBuiltin)
				tBuiltin->Rand_integer(riBuf);
			slotI(2) = riBuf[0];
			float r = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			slotF(3) = r;
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			slotF(4) = r;
			node->_86B4B0(3);
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			*(float*)&parameters[0x14 / sizeof(uint32_t)] = r;
			float r4 = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&r4);
			if (r4 < 0.2f)
			{
				uint32_t prop7d7 = 0;
				if (parent)
					parent->GetScriptEntityPropertyValue(0x7D7, (uint8_t*)&prop7d7);
				if (prop7d7 != 0)
				{
					uint32_t prop7d7b = 0;
					if (parent)
						parent->GetScriptEntityPropertyValue(0x7D7, (uint8_t*)&prop7d7b);
					Node* listNode = ParamNode(CacheScriptNode, 0x3D8);
					CacheScriptNode->_86B4B0(0xD6);
					Node* element = ListElement65(listNode, 71);
					int buf[2] = {(int)(uintptr_t)element, -1};
					Trig((Node*)(uintptr_t)prop7d7b, 0xE6, buf);
					goto GATE6_OR_DISPATCH;
				}
			}
		}
		goto DISPATCH;

	GATE6_OR_DISPATCH:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(6);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	DISPATCH:
		if (slotI(2) < 0 || slotI(2) <= 199)
			goto BLOCK_RESTART;
		if (slotI(2) >= 200 && slotI(2) <= 399)
			goto BLOCK_200;
		if (slotI(2) >= 400 && slotI(2) <= 599)
			goto BLOCK_400;
		if (slotI(2) >= 600 && slotI(2) <= 649)
			goto BLOCK_600;
		if (slotI(2) >= 650 && slotI(2) <= 699)
			goto BLOCK_650;
		if (slotI(2) >= 700 && slotI(2) <= 749)
			goto BLOCK_700;
		if (slotI(2) >= 750 && slotI(2) <= 799)
			goto BLOCK_750;
		if (slotI(2) >= 800 && slotI(2) <= 899)
			goto BLOCK_800;
		if (slotI(2) >= 900 && slotI(2) <= 949)
			goto BLOCK_900;
		slotI(0) = 2;
		goto EPILOGUE;

	BLOCK_900:
		if (parameters[0x64 / sizeof(uint32_t)] != parameters[0x54 / sizeof(uint32_t)])
		{
			int buf[2] = {(int)parameters[0x54 / sizeof(uint32_t)], -1};
			node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
			goto GATE34;
		}
		goto BLOCK_900_SEND;

	GATE34:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(34);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(0x13);
		parameters[0x64 / sizeof(uint32_t)] = parameters[0x4C / sizeof(uint32_t)];

	BLOCK_900_SEND:
		{
			float v = slotF(4) * 3.1415927410125732f;
			Trig(targetNode, 0x90, &v);
		}

	GATE35:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(35);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 36;
		thread->SetSleepTime(slotF(3) * 4.0f, false);
		return;

	BLOCK_800:
		{
			int riBuf[2] = {0, 2};
			if (tBuiltin)
				tBuiltin->Rand_integer(riBuf);
			slotI(5) = riBuf[0];
		}
		if (slotI(5) == 0)
		{
			if (!candidatePick(parameters[0x4C / sizeof(uint32_t)], 28))
				goto POP_OR_RETURN;
		}
		else
		{
			if (!candidatePick(parameters[0x50 / sizeof(uint32_t)], 29))
				goto POP_OR_RETURN;
		}
		Trig(targetNode, 0x6A2, nullptr);
		goto GATE30;

	GATE30:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(30);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		Trig(targetNode, 0x93, nullptr);

	GATE31:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(31);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 32;
		thread->SetSleepTime(slotF(3) * 5.0f, false);
		return;

	BLOCK_750:
		{
			float v = -(slotF(4) * 2.0f);
			Trig(targetNode, 0x90, &v);
		}
		goto GATE27;

	BLOCK_700:
		{
			float v = -slotF(4);
			Trig(targetNode, 0x90, &v);
		}
		goto GATE26;

	BLOCK_650:
		{
			float v = slotF(4) * 2.0f;
			Trig(targetNode, 0x90, &v);
		}
		goto GATE25;

	BLOCK_600:
		{
			float v = slotF(4);
			Trig(targetNode, 0x90, &v);
		}
		goto GATE24;

	GATE24:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(24);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto EPILOGUE;

	GATE25:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(25);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto EPILOGUE;

	GATE26:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(26);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto EPILOGUE;

	GATE27:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(27);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto EPILOGUE;

	BLOCK_400:
		{
			int riBuf[2] = {0, 5};
			if (tBuiltin)
				tBuiltin->Rand_integer(riBuf);
			slotI(5) = riBuf[0];
		}
		if (slotI(5) == 0)
		{
			float v = *(float*)&parameters[0x14 / sizeof(uint32_t)] * 3.0f;
			Trig(targetNode, 0x677, &v);
			goto GATE18_ENTRY;
		}
		{
			float v = *(float*)&parameters[0x14 / sizeof(uint32_t)] * 0.5f + 0.3f;
			Trig(targetNode, 0x677, &v);
		}
		goto GATE20;

	GATE18_ENTRY:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(18);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		if (!candidatePick(parameters[0x58 / sizeof(uint32_t)], 19))
			goto POP_OR_RETURN;
		goto SLEEP_TAIL_400;

	GATE19_ENTRY:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(19);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(0x13);
		parameters[0x64 / sizeof(uint32_t)] = parameters[0x58 / sizeof(uint32_t)];
		goto SLEEP_TAIL_400;

	GATE20:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(20);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		if (!candidatePick(parameters[0x54 / sizeof(uint32_t)], 21))
			goto POP_OR_RETURN;

	SLEEP_TAIL_400:
		thread->GetCurrentStackElement()->m_Current = 22;
		thread->SetSleepTime(slotF(3) * 3.0f, false);
		return;

	BLOCK_200:
		{
			float v = *(float*)&parameters[0x14 / sizeof(uint32_t)] * 0.2f;
			Trig(targetNode, 0x677, &v);
		}

	GATE14:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(14);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		if (!candidatePick(parameters[0x50 / sizeof(uint32_t)], 15))
			goto POP_OR_RETURN;
		thread->GetCurrentStackElement()->m_Current = 16;
		thread->SetSleepTime(slotF(3), false);
		return;

	BLOCK_RESTART:
		Trig(targetNode, 0x6A2, nullptr);

	GATE7:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(7);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		Trig(targetNode, 0x93, nullptr);

	GATE8:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(8);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			int riBuf[2] = {0, 6};
			if (tBuiltin)
				tBuiltin->Rand_integer(riBuf);
			slotI(5) = riBuf[0];
		}
		if (slotI(5) == 0)
		{
			if (!candidatePick(parameters[0x48 / sizeof(uint32_t)], 9))
				goto POP_OR_RETURN;
		}
		else if (slotI(5) == 1)
		{
			if (!candidatePick(parameters[0x44 / sizeof(uint32_t)], 10))
				goto POP_OR_RETURN;
		}
		else
		{
			if (!candidatePick(parameters[0x4C / sizeof(uint32_t)], 11))
				goto POP_OR_RETURN;
		}
		thread->GetCurrentStackElement()->m_Current = 12;
		thread->SetSleepTime(slotF(3) * 2.0f, false);
		return;

	GATE9:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(9);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(0x13);
		parameters[0x64 / sizeof(uint32_t)] = parameters[0x48 / sizeof(uint32_t)];
		goto SLEEP_TAIL_RESTART;

	GATE10:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(10);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(0x13);
		parameters[0x64 / sizeof(uint32_t)] = parameters[0x44 / sizeof(uint32_t)];
		goto SLEEP_TAIL_RESTART;

	GATE11:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(11);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(0x13);
		parameters[0x64 / sizeof(uint32_t)] = parameters[0x4C / sizeof(uint32_t)];

	SLEEP_TAIL_RESTART:
		thread->GetCurrentStackElement()->m_Current = 12;
		thread->SetSleepTime(slotF(3) * 2.0f, false);
		return;

	GATE15:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(15);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(0x13);
		parameters[0x64 / sizeof(uint32_t)] = parameters[0x50 / sizeof(uint32_t)];
		thread->GetCurrentStackElement()->m_Current = 16;
		thread->SetSleepTime(slotF(3), false);
		return;

	GATE21:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(21);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(0x13);
		parameters[0x64 / sizeof(uint32_t)] = parameters[0x54 / sizeof(uint32_t)];
		goto SLEEP_TAIL_400;

	GATE28:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(28);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(0x13);
		parameters[0x64 / sizeof(uint32_t)] = parameters[0x4C / sizeof(uint32_t)];
		goto GATE30;

	GATE29:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(29);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(0x13);
		parameters[0x64 / sizeof(uint32_t)] = parameters[0x50 / sizeof(uint32_t)];
		goto GATE30;

	GATE_SHARED_13:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(13);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto EPILOGUE;

	GATE_SHARED_17:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(17);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto EPILOGUE;

	GATE_SHARED_23:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(23);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto EPILOGUE;

	GATE_SHARED_33:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(33);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto EPILOGUE;

	EPILOGUE:
		thread->GetCurrentStackElement()->m_Current = 39;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	POP_OR_RETURN:
		if (result == -1)
			goto POP_EXIT;
		return;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: shared tail @0x499A2B (GOG has the real body where
	//  the old dump had a SecuROM thunk jmp *[0x12AE8D4]): slot0
	//  ([edi]) := 0, then jump to the epilogue @0x499EFC (state=40,
	//  frame-wait). Reached after the shared pop gates of states
	//  13/14/18/19/28/29/38/39 in Handler_4997C0 (and directly on
	//  the no-ref paths of states 18/19/29/39); states 10/11 take
	//  the slot0 := 1 variant @0x4999C9 straight to the epilogue.
	static void VmTail_499A2B(ScriptThread* thread)
	{
		thread->CurrentLocalSlot(0) = 0;
		thread->GetCurrentStackElement()->m_Current = 40;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
	}

	//  Purpose: flight thread handler @0x4997C0 (thread handler
	//  for methods 0x695/0x69A; transition target of
	//  State_49B780 and of State_49EA50's gate-15 store):
	//  state 0 AdjustStackSize(5), Trig(0x6A2) gate1, Trig(0x93)
	//  gate2, Trig(0x677, &{params+0x14+5.0f}) gate3, slot0 := 0,
	//  candidate params+0x60 (TriggerScript gate4, _86B4B0(0x13),
	//  params+0x64 := params+0x60), then the rand head @499E4A:
	//  Rand_integer(bound 0x3B6) -> slot1, Rand_number -> slot2
	//  (float), Rand_number -> slot3 (float). Dispatch on slot1:
	//    [0,399] -> @49A074: when slot0 == 0, Trig(0x6A0,
	//      &{-(slot3*0.75f) ([0x9B397C])}) on params+0x70, gate5
	//      (state 5 also enters here); tail: state=6,
	//      SetSleepTime(slot2, false); return;
	//    [400,599] -> @49A03A: AdjustStackSize(1) appending
	//      10.0f, state=11 (0xB), PushToCallStack Handler_497A10
	//      arg 1 (shared push tail @499DF4); return;
	//    [600,699] -> @49A006: append 10.0f, state=15 (0xF), same
	//      push tail; return;
	//    [700,899] -> @499F9C: Trig(0x6A1, &{(slot3-0.5)*3.0f}),
	//      gate20 (0x14, state 20 enters here), state=21 (0x15),
	//      SetSleepTime(0.5f, false); return;
	//    [900,949] -> @499F32: Trig(0x6A1, &{(slot3-0.5)*4.5f
	//      ([0x9BE20C])}), gate30 (0x1E, state 30 enters here),
	//      state=31 (0x1F), SetSleepTime(0.5f, false); return;
	//    else: slot4 ([edi+0x10]) := 2, epilogue.
	//  Epilogue @499EFC: state=40 (0x28), frame-wait
	//  (IsSceneTimeSynced ? TotalFrames+1 : NewFrameNumber+1).
	//  Sleep tail @499D4E: SetSleepTime(slot2*2.0f, false); return.
	//  Push tail @499DF4: PushToCallStack Handler_497A10 arg 1.
	//  States 6/7 enter gate pop(7) @499929: Trig(0x6A0, &{0.0f}),
	//  gate8 (@499976), state=9, sleep tail. States 9/10 gate
	//  pop(10) @4999A7: slot0 := 1, epilogue. State 11 decrements,
	//  gate pop(12) @4999D8, state=13, sleep tail. States 13/14
	//  gate pop(14) via the shared tail @499A12, then the shared
	//  tail @499A2B (VmTail_499A2B: slot0 := 0, epilogue). State 12 gates
	//  pop(12) into the same sleep tail. State 15 decrements,
	//  gate pop(16): Trig(0x69D, &{0.25f ([0x9B6AE0])}), gate17,
	//  state=18, sleep tail. States 18/19 shared gate pop(19) ->
	//  @499A2B tail. States 21/22 gate pop(22) @499ACF:
	//  Trig(0x6A1, &{0.0f}), gate23, Trig(0x6A3,
	//  &{-((slot3-0.5)*3.0f)}), gate24 (@499B82), state=25,
	//  SetSleepTime(slot2*3.0f, false); return.
	//  States 25/26 gate pop(26) @499BD2: Trig(0x6A2), gate27,
	//  append 10.0f, state=28 (0x1C), push tail.
	//  State 28 decrements and states 28/29 share gate pop(29)
	//  via @499A12 -> @499A2B tail. States 31/32 gate pop(32)
	//  @499C6F: Trig(0x6A1, &{0.0f}), gate33, Trig(0x6A3,
	//  &{-((slot3-0.5)*5.0f)}), gate34, state=35, sleep tail.
	//  States 35/36 gate pop(36) @499D72: Trig(0x6A2), gate37
	//  (@499DA3), append 10.0f, state=38 (0x26), push tail.
	//  State 38 decrements; states 38/39 share gate pop(39) ->
	//  @499A2B tail. States 40/41 gate pop(41) @499E28, then the
	//  rand head. Pop-exit decrements by 5 then pops.
	static void Handler_4997C0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		Node* targetNode = ParamNode(node, 0x70);
		int result = 0;
		auto slotI = [&](int index) -> int&
		{
			return thread->CurrentLocalSlot(index);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto appendSlot = [&]() -> int&
		{
			unsigned int idx = 0;
			while (thread->GetStackSlotContents(idx) != nullptr)
				++idx;
			return thread->StackSlotAt(idx ? idx - 1 : 0);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(5);
			Trig(targetNode, 0x6A2, nullptr);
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
		case 7:
			goto GATE7;

		case 8:
			goto GATE8;

		case 9:
		case 10:
			goto GATE10;

		case 11:
			thread->DecrementStackSize();
			goto GATE12;

		case 12:
			goto GATE12;

		case 13:
		case 14:
			goto GATE14_SHARED;

		case 15:
			thread->DecrementStackSize();
			goto GATE16;

		case 16:
			goto GATE16;

		case 17:
			goto GATE17;

		case 18:
		case 19:
			goto GATE19_SHARED;

		case 20:
			goto GATE20;

		case 21:
		case 22:
			goto GATE22;

		case 23:
			goto GATE23;

		case 24:
			goto GATE24;

		case 25:
		case 26:
			goto GATE26;

		case 27:
			goto GATE27;

		case 28:
			thread->DecrementStackSize();
			goto GATE29_SHARED;

		case 29:
			goto GATE29_SHARED;

		case 30:
			goto GATE30;

		case 31:
		case 32:
			goto GATE32;

		case 33:
			goto GATE33;

		case 34:
			goto GATE34;

		case 35:
		case 36:
			goto GATE36;

		case 37:
			goto GATE37;

		case 38:
			thread->DecrementStackSize();
			goto GATE39_SHARED;

		case 39:
			goto GATE39_SHARED;

		case 40:
		case 41:
			goto GATE41;

		default:
			goto POP_EXIT;
		}

	GATE1:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		Trig(targetNode, 0x93, nullptr);

	GATE2:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = *(float*)&parameters[0x14 / sizeof(uint32_t)] + 5.0f;
			Trig(targetNode, 0x677, &v);
		}

	GATE3:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		slotI(0) = 0;
		if (parameters[0x64 / sizeof(uint32_t)] != parameters[0x60 / sizeof(uint32_t)])
		{
			int buf[2] = {(int)parameters[0x60 / sizeof(uint32_t)], -1};
			node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
			goto GATE4;
		}
		goto RAND_HEAD;

	GATE4:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(0x13);
		parameters[0x64 / sizeof(uint32_t)] = parameters[0x60 / sizeof(uint32_t)];

	RAND_HEAD:
		{
			int riBuf[2] = {0, 0x3B6};
			if (tBuiltin)
				tBuiltin->Rand_integer(riBuf);
			slotI(1) = riBuf[0];
			float r = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			slotF(2) = r;
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			slotF(3) = r;
		}
		if (slotI(1) < 0)
			goto DISPATCH_CHAIN;
		if (slotI(1) <= 399)
			goto BLOCK_0_399;
		goto DISPATCH_CHAIN;

	DISPATCH_CHAIN:
		if (slotI(1) >= 400 && slotI(1) <= 599)
			goto BLOCK_400_599;
		if (slotI(1) >= 600 && slotI(1) <= 699)
			goto BLOCK_600_699;
		if (slotI(1) >= 700 && slotI(1) <= 899)
			goto BLOCK_700_899;
		if (slotI(1) >= 900 && slotI(1) <= 949)
			goto BLOCK_900_949;
		if (slotI(1) < 0)
			goto BLOCK_0_399;
		slotI(4) = 2;
		goto EPILOGUE;

	BLOCK_0_399:
		if (slotI(0) == 0)
		{
			float v = -(slotF(3) * 0.75f);
			Trig(targetNode, 0x6A0, &v);
			goto GATE5;
		}
		goto SLEEP_0_399;

	GATE5:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	SLEEP_0_399:
		thread->GetCurrentStackElement()->m_Current = 6;
		thread->SetSleepTime(slotF(2), false);
		return;

	BLOCK_400_599:
		thread->AdjustStackSize(1);
		appendSlot() = FloatWord(10.0f);
		thread->GetCurrentStackElement()->m_Current = 11;
		goto PUSH_TAIL;

	BLOCK_600_699:
		thread->AdjustStackSize(1);
		appendSlot() = FloatWord(10.0f);
		thread->GetCurrentStackElement()->m_Current = 15;
		goto PUSH_TAIL;

	BLOCK_700_899:
		{
			float v = (slotF(3) - 0.5f) * 3.0f;
			Trig(targetNode, 0x6A1, &v);
		}
		goto GATE20;

	GATE20:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(20);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 21;
		thread->SetSleepTime(0.5f, false);
		return;

	BLOCK_900_949:
		{
			float v = (slotF(3) - 0.5f) * 4.5f;
			Trig(targetNode, 0x6A1, &v);
		}
		goto GATE30;

	GATE30:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(30);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 31;
		thread->SetSleepTime(0.5f, false);
		return;

	GATE7:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(7);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float zero = 0.0f;
			Trig(targetNode, 0x6A0, &zero);
		}

	GATE8:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(8);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 9;
		goto SLEEP_TAIL;

	GATE10:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(10);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		slotI(0) = 1;
		goto EPILOGUE;

	GATE12:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(12);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 13;
		goto SLEEP_TAIL;

	GATE14_SHARED:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(14);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		VmTail_499A2B(thread);
		return;

	GATE16:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(16);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = 0.25f;
			Trig(targetNode, 0x69D, &v);
		}

	GATE17:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(17);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 18;
		goto SLEEP_TAIL;

	GATE19_SHARED:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(19);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		VmTail_499A2B(thread);
		return;

	GATE22:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(22);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float zero = 0.0f;
			Trig(targetNode, 0x6A1, &zero);
		}

	GATE23:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(23);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = -((slotF(3) - 0.5f) * 3.0f);
			Trig(targetNode, 0x6A3, &v);
		}

	GATE24:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(24);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 25;
		thread->SetSleepTime(slotF(2) * 3.0f, false);
		return;

	GATE26:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(26);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		Trig(targetNode, 0x6A2, nullptr);

	GATE27:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(27);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->AdjustStackSize(1);
		appendSlot() = FloatWord(10.0f);
		thread->GetCurrentStackElement()->m_Current = 28;
		goto PUSH_TAIL;

	GATE29_SHARED:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(29);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		VmTail_499A2B(thread);
		return;

	GATE32:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(32);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float zero = 0.0f;
			Trig(targetNode, 0x6A1, &zero);
		}

	GATE33:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(33);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = -((slotF(3) - 0.5f) * 5.0f);
			Trig(targetNode, 0x6A3, &v);
		}

	GATE34:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(34);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 35;
		goto SLEEP_TAIL;

	GATE36:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(36);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		Trig(targetNode, 0x6A2, nullptr);

	GATE37:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(37);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->AdjustStackSize(1);
		appendSlot() = FloatWord(10.0f);
		thread->GetCurrentStackElement()->m_Current = 38;
		goto PUSH_TAIL;

	GATE39_SHARED:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(39);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		VmTail_499A2B(thread);
		return;

	GATE41:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(41);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto RAND_HEAD;

	SLEEP_TAIL:
		thread->SetSleepTime(slotF(2) * 2.0f, false);
		return;

	PUSH_TAIL:
		thread->PushToCallStack(&Handler_497A10, 1, node,
		                        (void*)GlobalScriptsArray[125]);
		return;

	EPILOGUE:
		thread->GetCurrentStackElement()->m_Current = 40;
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

	//  Purpose: shared tail @0x49A48A (GOG has the real body where
	//  the old dump had a SecuROM thunk jmp *[0x12AE940]): slot1
	//  ([edi+4]) := 0, then continue at the rand head @0x49B147.
	//  Reached after the shared pop gates of states
	//  13/14/43/44/53/54/63/64/73/74/83/84 in Handler_49A1B0 and
	//  on their no-ref paths.
	static void VmTail_49A48A(ScriptThread* thread)
	{
		thread->CurrentLocalSlot(1) = 0;
	}

	//  Purpose: rand-head prologue @0x49B14C (GOG has the real
	//  body where the old dump had a SecuROM thunk
	//  jmp *[0x12AE950]): stores the bound 1000 (ebx, set once at
	//  handler entry @0x49A1E0) into the second arg word and calls
	//  tBuiltin->Rand_integer(buf) (@0x484F80). The native code
	//  then stores the roll to slot2 ([edi+8]) and proceeds with
	//  the two Rand_number calls.
	static void VmCall_49B14C(ScriptThread*, int* buf)
	{
		buf[1] = 1000;
		if (tBuiltin)
			tBuiltin->Rand_integer(buf);
	}

	//  Purpose: main flight timeline handler @0x49A1B0 (thread
	//  handler for methods 0x696/0x698/0x69A/0x69B; transition
	//  target of State_49EA20/State_49F340/State_49B780 and of
	//  Handler_49DA40's gate-14 store): state 0
	//  AdjustStackSize(6) (ebx := 1000 for the rand head bound);
	//  candidate params+0x60 (TriggerScript(0x47,0x65,
	//  {params+0x60,-1}) when params+0x64 differs, gate1,
	//  _86B4B0(0x13), params+0x64 := params+0x60);
	//  AddScriptProperty(7, &{1}) on params+0x70; Trig(0x6A2)
	//  gate2; Trig(0x93) gate3; slot1 ([edi+4]) := 0;
	//  Trig(0x677, &{params+0x14+5.0f}) on params+0x70; gate4
	//  (shared @49A3C0: non-1 -> rand head @49B147).
	//  Rand head: VmCall_49B14C (bound 1000 + Rand_integer)
	//  -> slot2 ([edi+8]), Rand_number -> slot3 ([edi+0xC]),
	//  Rand_number -> slot4 ([edi+0x10], kept in xmm0 for the
	//  dispatch sends). Dispatch on slot2 (signed chain):
	//    [0,49] -> append10.0f slot, state=5, PushToCallStack
	//      Handler_497A10 arg1, return (@49B58F);
	//    [50,99] -> append, state=10 (0xA), push, return (@49B536);
	//    [100,199] -> @49B475: slot1==0 ? Trig(0x6A0,
	//      &{-(slot4*0.75f) ([0x9B397C])}) gate15 : skip;
	//      Trig(0x69D, &{0.1f}) gate16, state=17,
	//      SetSleepTime(slot3, false); return;
	//    [200,249] -> append, state=22 (0x16), push (@49B41C);
	//    [250,399] -> Trig(0x6A1, &{(slot4-0.5)*4.5f
	//      ([0x9BE20C])}), gate45 (0x2D @49B3DA), state=46 (0x2E),
	//      SetSleepTime(0.5f, false); return;
	//    [400,499] -> Trig(0x6A1, &{(slot4-0.5)*3.0f}), gate55
	//      (0x37 @49B370), state=56 (0x38), sleep 0.5f;
	//    [500,599] -> Trig(0x6A1, &{(slot4-0.5)*4.5f}), gate65
	//      (0x41 @49B306), state=66 (0x42), sleep 0.5f;
	//    [600,849] -> Trig(0x6A1, &{(slot4-0.5)*6.0f
	//      ([0x9B6B84])}), gate75 (0x4B @49B29C), state=76 (0x4C),
	//      SetSleepTime(0.3f (0x3E99999A), false); return;
	//    [850,999] -> Trig(0x69D, &{slot3*0.3f ([0x9B74EC])}),
	//      then gate85 (@49B125) loops to the rand head;
	//    else slot5 ([edi+0x14]) := 2 and re-roll at the head.
	//  Sleep tail @49B040: SetSleepTime(slot3*2.0f, false)
	//  (the pushed ecx arg slot is overwritten with xmm0
	//  @49B052 in native).
	//  Timeline blocks (each: gate(s) -> Trig sends -> sleep ->
	//  return; wake states enter at their gate):
	//    B1 (states 5/6, dec on 5): gate6, Trig(0x69D,&{0.1f
	//      ([0x9B38F4])}), gate7, slot1:=0, state=8, sleep tail;
	//    B2 (8/9): gate9 shared -> rand head;
	//    B3 (10 dec/11): gate11, Trig(0x69D,&{0.4f ([0x9B74F0])}),
	//      gate12, state=13, sleep tail;
	//    B4 (13/14): gate14 shared @49A471 -> shared tail
	//      VmTail_49A48A (slot1 := 0) -> rand head;
	//    B5 (17/18): gate18, Trig(0x6A0,&{0.0f}), gate19,
	//      state=20, SetSleepTime(slot3*1.5f ([0x9B74F4]),false);
	//    B6 (20/21): gate21 (@49A533), slot1:=1, rand head;
	//    B7 (22 dec/23): gate23, Trig(0x69D,&{0.1f}), gate24,
	//      Trig(0x6A0,&{slot4*2.5f ([0x9B3794])}), gate25,
	//      Trig(0x677,&{params+0x14+7.0f ([0x9B3B9C])}), gate26,
	//      state=27, SetSleepTime(0.6f (0x3F19999A),false);
	//    B8 (27/28): gate28, Trig(0x6A0,&{0.0f}), gate29,
	//      Trig(0x6A1,&{(slot4-0.5)*10.0f ([0x9B3BA8])}), gate30,
	//      Trig(0x677,&{params+0x14+10.0f}), gate31, state=32,
	//      SetSleepTime(slot3,false);
	//    B9 (32/33): gate33, Trig(0x6A1,&{0.0f}), gate34,
	//      Trig(0x6A0,&{-(slot4*2.75f ([0x9BE210]))}), gate35,
	//      Trig(0x677,&{params+0x14+7.0f}), gate36, state=37,
	//      SetSleepTime(0.8f (0x3F4CCCCD),false);
	//    B10 (37/38): gate38, Trig(0x677,&{params+0x14+5.0f}),
	//      gate39, Trig(0x6A0,&{0.0f}), gate40, state=41,
	//      sleep tail;
	//    B11 (41/42): gate42, append 10.0f, state=43 (0x2B),
	//      PushToCallStack Handler_497A10 arg1; return;
	//    B12 (43 dec/44): shared gate pop(44) -> slot1:=0 tail, rand head;
	//    B13 (46/47): gate47, Trig(0x6A1,&{0.0f}), gate48,
	//      Trig(0x6A3,&{-((slot4-0.5)*5.0f)}), gate49,
	//      state=50, SetSleepTime(slot3*6.0f ([0x9B6B84]),false);
	//    B14 (50/51): gate51, Trig(0x6A2), gate52, append 10.0f,
	//      state=53 (0x35), push; return;
	//    wake 53/54: shared gate pop(54) -> slot1:=0 tail, rand head;
	//    B15 (56/57): gate57, Trig(0x6A1,&{0.0f}), gate58,
	//      Trig(0x6A3,&{-((slot4-0.5)*4.0f ([0x9B355C]))}),
	//      gate59, state=60, SetSleepTime(slot3*3.0f,false);
	//    B16 (60/61): gate61, Trig(0x6A2), gate62, append,
	//      state=63, push; return;
	//    wake 63/64: shared gate pop(64) -> slot1:=0 tail, rand head;
	//    B17 (66/67): gate67, Trig(0x6A1,&{0.0f}), gate68,
	//      Trig(0x6A3,&{-((slot4-0.5)*7.0f)}), gate69, state=70,
	//      sleep tail;
	//    B18 (70/71): gate71, Trig(0x6A2), gate72, append,
	//      state=73, push; return;
	//    wake 73/74: shared gate pop(74) -> slot1:=0 tail, rand head;
	//    B19 (76/77): gate77, Trig(0x6A1,&{0.0f}), gate78,
	//      Trig(0x6A3,&{-((slot4-0.5)*7.0f)}), gate79, state=80,
	//      sleep tail;
	//    B20 (80/81): gate81, Trig(0x6A2), gate82, append,
	//      state=83 (0x53), push; return;
	//    wake 83 (dec)/84: shared gate pop(84) -> slot1:=0 tail, rand head;
	//    B21 (85/86): gate85 (@49B125; no-ref/-1 pop, 1 return,
	//      else rand head); state 86 enters at gate pop(86)
	//      (@49B5E7: no-ref/-1/0 -> pop-exit, 1 return).
	//  Pop-exit (@49B601) decrements the stack size by 6 then pops.
	static void Handler_49A1B0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		Node* targetNode = ParamNode(node, 0x70);
		int result = 0;
		auto slotI = [&](int index) -> int&
		{
			return thread->CurrentLocalSlot(index);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto appendSlot = [&]() -> int&
		{
			unsigned int idx = 0;
			while (thread->GetStackSlotContents(idx) != nullptr)
				++idx;
			return thread->StackSlotAt(idx ? idx - 1 : 0);
		};
		auto append10Push = [&]() -> void
		{
			thread->AdjustStackSize(1);
			const float tenF = 10.0f;
			appendSlot() = *(int*)&tenF;
			thread->PushToCallStack(&Handler_497A10, 1, node,
			                        (void*)GlobalScriptsArray[125]);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(6);
			if (parameters[0x64 / sizeof(uint32_t)] != parameters[0x60 / sizeof(uint32_t)])
			{
				int buf[2] = {(int)parameters[0x60 / sizeof(uint32_t)], -1};
				node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
				goto GATE1;
			}
			goto ADD_PROP7;

		case 1:
			goto GATE1;

		case 2:
			goto GATE2;

		case 3:
			goto GATE3;

		case 4:
			goto GATE4;

		case 5:
			thread->DecrementStackSize();
			goto GATE6;

		case 6:
			goto GATE6;

		case 7:
			goto GATE7;

		case 8:
		case 9:
			goto GATE9_SHARED;

		case 10:
			thread->DecrementStackSize();
			goto GATE11;

		case 11:
			goto GATE11;

		case 12:
			goto GATE12;

		case 13:
		case 14:
			goto GATE14_SHARED;

		case 15:
			goto GATE15_RAND;

		case 16:
			goto GATE16_RAND;

		case 17:
		case 18:
			goto GATE18;

		case 19:
			goto GATE19;

		case 20:
		case 21:
			goto GATE21;

		case 22:
			thread->DecrementStackSize();
			goto GATE23;

		case 23:
			goto GATE23;

		case 24:
			goto GATE24;

		case 25:
			goto GATE25;

		case 26:
			goto GATE26;

		case 27:
		case 28:
			goto GATE28;

		case 29:
			goto GATE29;

		case 30:
			goto GATE30;

		case 31:
			goto GATE31;

		case 32:
		case 33:
			goto GATE33;

		case 34:
			goto GATE34;

		case 35:
			goto GATE35;

		case 36:
			goto GATE36;

		case 37:
		case 38:
			goto GATE38;

		case 39:
			goto GATE39;

		case 40:
			goto GATE40;

		case 41:
		case 42:
			goto GATE42;

		case 43:
			thread->DecrementStackSize();
			goto GATE44_SHARED;

		case 44:
			goto GATE44_SHARED;

		case 45:
			goto GATE45_RAND;

		case 46:
		case 47:
			goto GATE47;

		case 48:
			goto GATE48;

		case 49:
			goto GATE49;

		case 50:
		case 51:
			goto GATE51;

		case 52:
			goto GATE52;

		case 53:
		case 54:
			goto GATE54_SHARED;

		case 55:
			goto GATE55_RAND;

		case 56:
		case 57:
			goto GATE57;

		case 58:
			goto GATE58;

		case 59:
			goto GATE59;

		case 60:
		case 61:
			goto GATE61;

		case 62:
			goto GATE62;

		case 63:
		case 64:
			goto GATE64_SHARED;

		case 65:
			goto GATE65_RAND;

		case 66:
		case 67:
			goto GATE67;

		case 68:
			goto GATE68;

		case 69:
			goto GATE69;

		case 70:
		case 71:
			goto GATE71;

		case 72:
			goto GATE72;

		case 73:
		case 74:
			goto GATE74_SHARED;

		case 75:
			goto GATE75_RAND;

		case 76:
		case 77:
			goto GATE77;

		case 78:
			goto GATE78;

		case 79:
			goto GATE79;

		case 80:
		case 81:
			goto GATE81;

		case 82:
			goto GATE82;

		case 83:
			thread->DecrementStackSize();
			goto GATE84_SHARED;

		case 84:
			goto GATE84_SHARED;

		case 85:
			goto GATE85;

		case 86:
			goto GATE86;

		default:
			goto POP_EXIT;
		}

	GATE1:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(0x13);
		parameters[0x64 / sizeof(uint32_t)] = parameters[0x60 / sizeof(uint32_t)];

	ADD_PROP7:
		{
			int one = 1;
			AddProp(targetNode, 7, &one);
		}
		Trig(targetNode, 0x6A2, nullptr);

	GATE2:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		Trig(targetNode, 0x93, nullptr);

	GATE3:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		slotI(1) = 0;
		{
			float v = *(float*)&parameters[0x14 / sizeof(uint32_t)] + 5.0f;
			Trig(targetNode, 0x677, &v);
		}

	GATE4:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto RAND_HEAD;

	GATE6:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(6);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = 0.1f;
			Trig(targetNode, 0x69D, &v);
		}

	GATE7:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(7);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		slotI(1) = 0;
		thread->GetCurrentStackElement()->m_Current = 8;
		goto SLEEP_TAIL;

	GATE9_SHARED:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(9);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto RAND_HEAD;

	GATE11:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(11);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = 0.4f;
			Trig(targetNode, 0x69D, &v);
		}

	GATE12:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(12);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 13;
		goto SLEEP_TAIL;

	GATE14_SHARED:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(14);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		VmTail_49A48A(thread);
		goto RAND_HEAD;

	GATE18:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(18);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float zero = 0.0f;
			Trig(targetNode, 0x6A0, &zero);
		}

	GATE19:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(19);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 20;
		thread->SetSleepTime(slotF(3) * 1.5f, false);
		return;

	GATE21:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(21);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		slotI(1) = 1;
		goto RAND_HEAD;

	GATE23:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(23);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = 0.1f;
			Trig(targetNode, 0x69D, &v);
		}

	GATE24:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(24);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = slotF(4) * 2.5f;
			Trig(targetNode, 0x6A0, &v);
		}

	GATE25:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(25);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = *(float*)&parameters[0x14 / sizeof(uint32_t)] + 7.0f;
			Trig(targetNode, 0x677, &v);
		}

	GATE26:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(26);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 27;
		thread->SetSleepTime(0.6f, false);
		return;

	GATE28:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(28);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float zero = 0.0f;
			Trig(targetNode, 0x6A0, &zero);
		}

	GATE29:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(29);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = (slotF(4) - 0.5f) * 10.0f;
			Trig(targetNode, 0x6A1, &v);
		}

	GATE30:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(30);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = *(float*)&parameters[0x14 / sizeof(uint32_t)] + 10.0f;
			Trig(targetNode, 0x677, &v);
		}

	GATE31:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(31);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 32;
		thread->SetSleepTime(slotF(3), false);
		return;

	GATE33:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(33);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float zero = 0.0f;
			Trig(targetNode, 0x6A1, &zero);
		}

	GATE34:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(34);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = -(slotF(4) * 2.75f);
			Trig(targetNode, 0x6A0, &v);
		}

	GATE35:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(35);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = *(float*)&parameters[0x14 / sizeof(uint32_t)] + 7.0f;
			Trig(targetNode, 0x677, &v);
		}

	GATE36:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(36);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 37;
		thread->SetSleepTime(0.8f, false);
		return;

	GATE38:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(38);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = *(float*)&parameters[0x14 / sizeof(uint32_t)] + 5.0f;
			Trig(targetNode, 0x677, &v);
		}

	GATE39:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(39);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float zero = 0.0f;
			Trig(targetNode, 0x6A0, &zero);
		}

	GATE40:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(40);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 41;
		goto SLEEP_TAIL;

	GATE42:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(42);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 43;
		append10Push();
		return;

	GATE44_SHARED:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(44);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		VmTail_49A48A(thread);
		goto RAND_HEAD;

	GATE47:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(47);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float zero = 0.0f;
			Trig(targetNode, 0x6A1, &zero);
		}

	GATE48:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(48);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = -((slotF(4) - 0.5f) * 5.0f);
			Trig(targetNode, 0x6A3, &v);
		}

	GATE49:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(49);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 50;
		thread->SetSleepTime(slotF(3) * 6.0f, false);
		return;

	GATE51:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(51);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		Trig(targetNode, 0x6A2, nullptr);

	GATE52:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(52);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 53;
		append10Push();
		return;

	GATE54_SHARED:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(54);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		VmTail_49A48A(thread);
		goto RAND_HEAD;

	GATE57:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(57);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float zero = 0.0f;
			Trig(targetNode, 0x6A1, &zero);
		}

	GATE58:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(58);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = -((slotF(4) - 0.5f) * 4.0f);
			Trig(targetNode, 0x6A3, &v);
		}

	GATE59:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(59);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 60;
		thread->SetSleepTime(slotF(3) * 3.0f, false);
		return;

	GATE61:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(61);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		Trig(targetNode, 0x6A2, nullptr);

	GATE62:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(62);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 63;
		append10Push();
		return;

	GATE64_SHARED:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(64);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		VmTail_49A48A(thread);
		goto RAND_HEAD;

	GATE67:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(67);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float zero = 0.0f;
			Trig(targetNode, 0x6A1, &zero);
		}

	GATE68:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(68);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = -((slotF(4) - 0.5f) * 7.0f);
			Trig(targetNode, 0x6A3, &v);
		}

	GATE69:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(69);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 70;
		goto SLEEP_TAIL;

	GATE71:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(71);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		Trig(targetNode, 0x6A2, nullptr);

	GATE72:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(72);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 73;
		append10Push();
		return;

	GATE74_SHARED:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(74);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		VmTail_49A48A(thread);
		goto RAND_HEAD;

	GATE77:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(77);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float zero = 0.0f;
			Trig(targetNode, 0x6A1, &zero);
		}

	GATE78:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(78);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = -((slotF(4) - 0.5f) * 7.0f);
			Trig(targetNode, 0x6A3, &v);
		}

	GATE79:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(79);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 80;
		goto SLEEP_TAIL;

	GATE81:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(81);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		Trig(targetNode, 0x6A2, nullptr);

	GATE82:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(82);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 83;
		append10Push();
		return;

	GATE84_SHARED:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(84);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		VmTail_49A48A(thread);
		goto RAND_HEAD;

	GATE85:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(85);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto RAND_HEAD;

	GATE86:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(86);
			if (result == 1)
				return;
		}
		goto POP_EXIT;

	RAND_HEAD:
		{
			int riBuf[2] = {0, 0};
			VmCall_49B14C(thread, riBuf);
			slotI(2) = riBuf[0];
			float r = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			slotF(3) = r;
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			slotF(4) = r;
		}
		if (slotI(2) >= 0 && slotI(2) <= 49)
		{
			thread->GetCurrentStackElement()->m_Current = 5;
			append10Push();
			return;
		}
		if (slotI(2) >= 50 && slotI(2) <= 99)
		{
			thread->GetCurrentStackElement()->m_Current = 10;
			append10Push();
			return;
		}
		if (slotI(2) >= 100 && slotI(2) <= 199)
			goto RAND_100_199;
		if (slotI(2) >= 200 && slotI(2) <= 249)
		{
			thread->GetCurrentStackElement()->m_Current = 22;
			append10Push();
			return;
		}
		if (slotI(2) >= 250 && slotI(2) <= 399)
			goto RAND_250_399;
		if (slotI(2) >= 400 && slotI(2) <= 499)
			goto RAND_400_499;
		if (slotI(2) >= 500 && slotI(2) <= 599)
			goto RAND_500_599;
		if (slotI(2) >= 600 && slotI(2) <= 849)
			goto RAND_600_849;
		if (slotI(2) >= 850 && slotI(2) <= 999)
		{
			float v = slotF(3) * 0.3f;
			Trig(targetNode, 0x69D, &v);
			goto GATE85;
		}
		slotI(5) = 2;
		goto RAND_HEAD;

	RAND_100_199:
		if (slotI(1) == 0)
		{
			float v = -(slotF(4) * 0.75f);
			Trig(targetNode, 0x6A0, &v);
			goto GATE15_RAND;
		}
		goto RAND_100_SEND;

	GATE15_RAND:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(15);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	RAND_100_SEND:
		{
			float v = 0.1f;
			Trig(targetNode, 0x69D, &v);
		}

	GATE16_RAND:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(16);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 17;
		thread->SetSleepTime(slotF(3), false);
		return;

	RAND_250_399:
		{
			float v = (slotF(4) - 0.5f) * 4.5f;
			Trig(targetNode, 0x6A1, &v);
		}

	GATE45_RAND:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(45);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 46;
		thread->SetSleepTime(0.5f, false);
		return;

	RAND_400_499:
		{
			float v = (slotF(4) - 0.5f) * 3.0f;
			Trig(targetNode, 0x6A1, &v);
		}

	GATE55_RAND:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(55);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 56;
		thread->SetSleepTime(0.5f, false);
		return;

	RAND_500_599:
		{
			float v = (slotF(4) - 0.5f) * 4.5f;
			Trig(targetNode, 0x6A1, &v);
		}

	GATE65_RAND:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(65);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 66;
		thread->SetSleepTime(0.5f, false);
		return;

	RAND_600_849:
		{
			float v = (slotF(4) - 0.5f) * 6.0f;
			Trig(targetNode, 0x6A1, &v);
		}

	GATE75_RAND:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(75);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 76;
		thread->SetSleepTime(0.3f, false);
		return;

	SLEEP_TAIL:
		thread->SetSleepTime(slotF(3) * 2.0f, false);
		return;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: steering local proc @0x49BA10 (registered with
	//  locals tVECTOR, tNUMBER x3, tVECTOR, tQUATERNION,
	//  tNUMBER x3, tVECTOR; transition target stored by
	//  State_49E990/State_49E010/State_49F410): state 0
	//  AdjustStackSize(9), AddScriptProperty(7, &{3}) on
	//  params+0x70, then slot0-2 (VECTOR) := params+0x18 vec -
	//  (parent world pos + {0, 0.24f, 0} [0x9BE220] on Y). Gate1:
	//  slot3 := |slotVec|, slot4 := slot3*0.25f, slot5 :=
	//  slot4*25.0f ([0x9BDF00]); Trig(0x6A2) on params+0x70.
	//  Gate2: Trig(0x93). Gate3: slot6-8 := slotVec*0.8f
	//  [0x9B3B80] * (1/slot4); candidate params+0x5C
	//  (TriggerScript gate4, _86B4B0(0x13), params+0x64 store).
	//  When slot5 < 12.0f ([0x9BE21C], comiss jb @49BED3):
	//  append slot = 3.0f, state=14, PushToCallStack
	//  Handler_497A10 arg1 (shared push tail @49C66D); return.
	//  Else Trig(0x69D, &{-slot7}) gate5, Trig(0x69E, &{slot6})
	//  gate6, Trig(0x69F, &{slot8}) gate7, append slot = 8.0f
	//  ([0x9B5D9C]), state=8, push tail; return.
	//  States 8 (dec)/9: gate pop(9) @49C10F: Trig(0x6A0,
	//  &{-2.0f ([0x9B68CC])}), gate10, state=11,
	//  SetSleepTime(0.16f (0x3E23D70A), false); return.
	//  States 11/12 enter gate pop(12) @49C193: Trig(0x6A0,
	//  &{0.0f}), gate13 (@49C1E0 pop13), xmm0 := slot5-12.0f,
	//  fall through to the clamp @49C244. States 14 (dec)/15:
	//  gate pop(15) @49C215, xmm0 := slot5-3.0f, clamp:
	//  slot5 := xmm0; xmm0 <= 0 (comiss vs [0x9B3490]=0.0, jbe)
	//  -> third cycle @49C6F3; else state=16,
	//  SetSleepTime(slot5*0.04f ([0x9BE218]), false); return.
	//  States 16/17 enter gate pop(17) @49C284: second cycle --
	//  slot0-2 := (params+0x18 vec - parent world pos) *
	//  1.6666667f ([0x9BE214]); gate18 (@49C45A pop18);
	//  Trig(0x69D, &{-slot1}), gate19; Trig(0x69E, &{slot0}),
	//  gate20; Trig(0x69F, &{slot2}), gate21; append slot =
	//  6.0f ([0x9B6B84]), state=22 (0x16), push tail; return.
	//  States 22 (dec)/23: gate pop(23) @49C68F, state=24,
	//  SetSleepTime(0.36f (0x3EB851EC), false); return.
	//  States 24/25/26 enter gate pop(25) @49C6D1, then third
	//  cycle @49C6F3: slot0-2 := params vec - parent world pos;
	//  gate26 (@49C83E pop26); slot3 := |slotVec|;
	//  AddScriptProperty(7, &{0}) on params+0x70; Trig(0x93),
	//  gate27 (@49C8F0 pop27); Trig(0x6A2), gate28; append
	//  slot = 5.0f, state=29 (0x1D), push tail; return.
	//  States 29 (dec)/30: gate pop(30) @49C99C:
	//  StoreMethodInformation(@48CDF0: field_4=-1) pairing
	//  @49BA10 -> @498AC0; gate pop(31) @49C9CF (no-ref/-1/0 ->
	//  pop-exit, 1 return). Pop-exit decrements by 9 then pops.
	static void Handler_49BA10(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		Node* targetNode = ParamNode(node, 0x70);
		Node* parent = node->m_Parent;
		int result = 0;
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto appendSlot = [&]() -> int&
		{
			unsigned int idx = 0;
			while (thread->GetStackSlotContents(idx) != nullptr)
				++idx;
			return thread->StackSlotAt(idx ? idx - 1 : 0);
		};
		auto computeSlotVec = [&](bool addY24, float scale)
		{
			Vector4f wp(0.0f, 0.0f, 0.0f, 0.0f);
			if (parent)
				parent->GetWorldPos(wp);
			const float* wf = (const float*)&wp;
			float wy = wf[1] + (addY24 ? 0.24f : 0.0f);
			slotF(0) = (*(float*)&parameters[0x18 / sizeof(uint32_t)] - wf[0]) * scale;
			slotF(1) = (*(float*)&parameters[0x1C / sizeof(uint32_t)] - wy) * scale;
			slotF(2) = (*(float*)&parameters[0x20 / sizeof(uint32_t)] - wf[2]) * scale;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(9);
			{
				int three = 3;
				AddProp(targetNode, 7, &three);
			}
			computeSlotVec(true, 1.0f);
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
			thread->DecrementStackSize();
			goto GATE9;

		case 9:
			goto GATE9;

		case 10:
			goto GATE10;

		case 11:
		case 12:
			goto GATE12;

		case 13:
			goto GATE13;

		case 14:
			thread->DecrementStackSize();
			goto GATE15;

		case 15:
			goto GATE15;

		case 16:
		case 17:
			goto GATE17;

		case 18:
			goto GATE18;

		case 19:
			goto GATE19;

		case 20:
			goto GATE20;

		case 21:
			goto GATE21;

		case 22:
			thread->DecrementStackSize();
			goto GATE23;

		case 23:
			goto GATE23;

		case 24:
		case 25:
			goto GATE25;

		case 26:
			goto GATE26;

		case 27:
			goto GATE27;

		case 28:
			goto GATE28;

		case 29:
			thread->DecrementStackSize();
			goto GATE30;

		case 30:
			goto GATE30;

		case 31:
			goto GATE31;

		default:
			goto POP_EXIT;
		}

	GATE1:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			const float len = sqrtf(slotF(0) * slotF(0) + slotF(1) * slotF(1) +
			                        slotF(2) * slotF(2));
			slotF(3) = len;
			slotF(4) = len * 0.25f;
			slotF(5) = slotF(4) * 25.0f;
		}
		Trig(targetNode, 0x6A2, nullptr);

	GATE2:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		Trig(targetNode, 0x93, nullptr);

	GATE3:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			const float inv = 1.0f / slotF(4);
			slotF(6) = slotF(0) * 0.8f * inv;
			slotF(7) = slotF(1) * 0.8f * inv;
			slotF(8) = slotF(2) * 0.8f * inv;
		}
		if (parameters[0x64 / sizeof(uint32_t)] != parameters[0x5C / sizeof(uint32_t)])
		{
			int buf[2] = {(int)parameters[0x5C / sizeof(uint32_t)], -1};
			node->TriggerScript(0x47, 0x65, (const uint8_t*)buf);
			goto GATE4;
		}
		goto AFTER_CANDIDATE;

	GATE4:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(0x13);
		parameters[0x64 / sizeof(uint32_t)] = parameters[0x5C / sizeof(uint32_t)];

	AFTER_CANDIDATE:
		if (slotF(5) < 12.0f)
		{
			thread->AdjustStackSize(1);
			const float threeF = 3.0f;
			appendSlot() = *(int*)&threeF;
			thread->GetCurrentStackElement()->m_Current = 14;
			goto PUSH_TAIL;
		}
		{
			float v = -slotF(7);
			Trig(targetNode, 0x69D, &v);
		}

	GATE5:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = slotF(6);
			Trig(targetNode, 0x69E, &v);
		}

	GATE6:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(6);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = slotF(8);
			Trig(targetNode, 0x69F, &v);
		}

	GATE7:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(7);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->AdjustStackSize(1);
		appendSlot() = FloatWord(8.0f);
		thread->GetCurrentStackElement()->m_Current = 8;
		goto PUSH_TAIL;

	GATE9:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(9);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = -2.0f;
			Trig(targetNode, 0x6A0, &v);
		}

	GATE10:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(10);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 11;
		thread->SetSleepTime(0.16f, false);
		return;

	GATE12:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(12);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float zero = 0.0f;
			Trig(targetNode, 0x6A0, &zero);
		}

	GATE13:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(13);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		slotF(5) = slotF(5) - 12.0f;
		goto CLAMP;

	GATE15:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(15);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		slotF(5) = slotF(5) - 3.0f;

	CLAMP:
		if (slotF(5) <= 0.0f)
			goto THIRD_CYCLE;
		thread->GetCurrentStackElement()->m_Current = 16;
		thread->SetSleepTime(slotF(5) * 0.04f, false);
		return;

	GATE17:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(17);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		computeSlotVec(false, 1.6666666f);

	GATE18:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(18);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = -slotF(1);
			Trig(targetNode, 0x69D, &v);
		}

	GATE19:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(19);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = slotF(0);
			Trig(targetNode, 0x69E, &v);
		}

	GATE20:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(20);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = slotF(2);
			Trig(targetNode, 0x69F, &v);
		}

	GATE21:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(21);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->AdjustStackSize(1);
		appendSlot() = FloatWord(6.0f);
		thread->GetCurrentStackElement()->m_Current = 22;
		goto PUSH_TAIL;

	GATE23:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(23);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 24;
		thread->SetSleepTime(0.36f, false);
		return;

	GATE25:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(25);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	THIRD_CYCLE:
		computeSlotVec(false, 1.0f);

	GATE26:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(26);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		slotF(3) = sqrtf(slotF(0) * slotF(0) + slotF(1) * slotF(1) +
		                 slotF(2) * slotF(2));
		{
			int zero = 0;
			AddProp(targetNode, 7, &zero);
		}
		Trig(targetNode, 0x93, nullptr);

	GATE27:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(27);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		Trig(targetNode, 0x6A2, nullptr);

	GATE28:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(28);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->AdjustStackSize(1);
		appendSlot() = FloatWord(5.0f);
		thread->GetCurrentStackElement()->m_Current = 29;

	PUSH_TAIL:
		thread->PushToCallStack(&Handler_497A10, 1, node,
		                        (void*)GlobalScriptsArray[125]);
		return;

	GATE30:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(30);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->StoreMethodInformation(&Handler_49BA10, -1, &Handler_498AC0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[125]);

	GATE31:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(31);
			if (result == 1)
				return;
		}

	POP_EXIT:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: steering thread handler @0x49CA80 (thread
	//  handler for method 0x699 (second registration) and
	//  0x69A; transition target of State_49F2F0/State_49F3E0/
	//  State_49F440/State_49E040): state 0 AdjustStackSize(14),
	//  slots 0-3 := identity quat, Trig(0x6A2) gate1, Trig(0x93)
	//  gate2, Trig(0x677, &{5.4f ([0x9BE230])}) gate3,
	//  Rand_number -> slot4 ([edi+0x10]), parent world pos W and
	//  slot5-7 := W - params+0x18 vec (recomputed from
	//  [edi+0x14..0x1C] in native), slot8 := |slot5-7|.
	//  Gate4: V4 = Helper_496C60(prop 0x9E2 node of the parent);
	//  angle1 = acos(V4 . DownVector (@487F40, {0,-1,0,0})) ->
	//  slot9 ([edi+0x24]; native acos leaf @465C80 replaced by
	//  libm acosf). When angle1 < 0.8f ([0x9B3B80], comiss
	//  0.8/angle jbe at @49CE7A): angle2 = acos((params+0x24 vec
	//  . slot5-7)/slot8) -> slot9; Trig(0x6A0, &{(angle2+slot4)
	//  *3.125f ([0x9BE22C])}) on params+0x70, gate5, state=6,
	//  SetSleepTime(0.32f (0x3EA3D70A), false); return.
	//  Else (@49CFA5): slot10 ([edi+0x28]) := -1.0f ([0x9B3364]);
	//  V4 again; slot9 := acos((V4 . slot5-7)/|slot5-7|);
	//  slot11-13 ([edi+0x2C..]) := slot5-7 x params+0x24 vec;
	//  slot1 cross component > 0 (comiss @49D280) sets
	//  slot10 := 1.0f. Branches on slot9 vs 0.7f ([0x9B3B98])
	//  and slot8 vs 2.0f ([0x9B363C]), with base value
	//  v = (slot4 + pi) * slot10:
	//    angle<0.7, slot8>=2: Trig(0x6A3,&{v*1.7f ([0x9BE224])})
	//      gate15, Trig(0x6A1,&{-v}) gate16 (state 17),
	//      SetSleepTime(0.32f,false) (@49D39D);
	//    angle<0.7, slot8<2: Trig(0x6A3,&{v*3.5f ([0x9BE228])})
	//      gate8, Trig(0x6A1,&{-(v*2.0f)}) gate9, state=10,
	//      SetSleepTime(0.16f (0x3E23D70A),false) (@49D2D0);
	//    angle>=0.7, slot8<2: Trig(0x6A3,&{v*1.7f}) gate22,
	//      Trig(0x6A1,&{-(v*1.3f ([0x9B4A84]))}) gate23, state=24,
	//      sleep 0.16f (@49D47E);
	//    angle>=0.7, slot8>=2: Trig(0x6A3,&{v*0.8f}) gate29,
	//      Trig(0x6A1,&{-v}) gate30, state=31, sleep 0.32f
	//      (@49D54B).
	//  Wake gates: states 10/11 gate pop(11): Trig(0x6A1,&{0.0f}),
	//  gate12, append 4.0f, state=13, push Handler_497A10;
	//  states 17/18 gate pop(18): Trig(0x6A1,&{0.0f}), gate19,
	//  append 5.0f, state=20, push; states 24/25 gate pop(25):
	//  Trig(0x6A1,&{0.0f}), gate26, append 4.0f, state=27, push;
	//  states 31/32 gate pop(32): Trig(0x6A1,&{0.0f}), gate33,
	//  append 5.0f, state=34 (0x22), push.
	//  Shared wake tail @49D849 (pop(pushed): -1 pop-exit, 1
	//  return, else tail @49D934) serves states 6/7 (pop 7),
	//  13/14 (dec, pop 14), 20/21 (dec, pop 21), 27/28 (dec,
	//  pop 28), 34/35 (dec, gate pop(35) inline @49D91A falls
	//  through). Tail @49D934: Trig(0x6A2), gate36,
	//  StoreMethodInformation(@48CDF0: field_4=-1) pairing
	//  @49CA80 -> @49A1B0, gate pop(37) (@49D976: no-ref/-1 ->
	//  pop-exit, 1 return, else pop-exit).
	//  Pop-exit decrements the stack size by 14 then pops.
	static void Handler_49CA80(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		Node* targetNode = ParamNode(node, 0x70);
		Node* parent = node->m_Parent;
		int result = 0;
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto appendSlot = [&]() -> int&
		{
			unsigned int idx = 0;
			while (thread->GetStackSlotContents(idx) != nullptr)
				++idx;
			return thread->StackSlotAt(idx ? idx - 1 : 0);
		};
		auto appendPush = [&](float v)
		{
			thread->AdjustStackSize(1);
			appendSlot() = *(int*)&v;
			thread->PushToCallStack(&Handler_497A10, 1, node,
			                        (void*)GlobalScriptsArray[125]);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(14);
			{
				const float zeroF = 0.0f, oneF = 1.0f;
				thread->CurrentLocalSlot(0) = *(int*)&zeroF;
				thread->CurrentLocalSlot(1) = *(int*)&zeroF;
				thread->CurrentLocalSlot(2) = *(int*)&zeroF;
				thread->CurrentLocalSlot(3) = *(int*)&oneF;
			}
			Trig(targetNode, 0x6A2, nullptr);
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
		case 7:
			goto GATE_SHARED_7;

		case 8:
			goto GATE8;

		case 9:
			goto GATE9;

		case 10:
		case 11:
			goto GATE11;

		case 12:
			goto GATE12;

		case 13:
			thread->DecrementStackSize();
			goto GATE_SHARED_14;

		case 14:
			goto GATE_SHARED_14;

		case 15:
			goto GATE15;

		case 16:
			goto GATE16;

		case 17:
		case 18:
			goto GATE18;

		case 19:
			goto GATE19;

		case 20:
			thread->DecrementStackSize();
			goto GATE_SHARED_21;

		case 21:
			goto GATE_SHARED_21;

		case 22:
			goto GATE22;

		case 23:
			goto GATE23;

		case 24:
		case 25:
			goto GATE25;

		case 26:
			goto GATE26;

		case 27:
			thread->DecrementStackSize();
			goto GATE_SHARED_28;

		case 28:
			goto GATE_SHARED_28;

		case 29:
			goto GATE29;

		case 30:
			goto GATE30;

		case 31:
		case 32:
			goto GATE32;

		case 33:
			goto GATE33;

		case 34:
		case 35:
			thread->DecrementStackSize();
			goto GATE35;

		case 36:
			goto GATE36;

		case 37:
			goto GATE37;

		default:
			goto POP_EXIT;
		}

	GATE1:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		Trig(targetNode, 0x93, nullptr);

	GATE2:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = 5.4f;
			Trig(targetNode, 0x677, &v);
		}

	GATE3:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float r = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&r);
			slotF(4) = r;
			Vector4f wp(0.0f, 0.0f, 0.0f, 0.0f);
			if (parent)
				parent->GetWorldPos(wp);
			const float* wf = (const float*)&wp;
			slotF(5) = wf[0] - *(float*)&parameters[0x18 / sizeof(uint32_t)];
			slotF(6) = wf[1] - *(float*)&parameters[0x1C / sizeof(uint32_t)];
			slotF(7) = wf[2] - *(float*)&parameters[0x20 / sizeof(uint32_t)];
			slotF(8) = sqrtf(slotF(5) * slotF(5) + slotF(6) * slotF(6) +
			                 slotF(7) * slotF(7));
		}

	GATE4:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v4[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			uint32_t prop9e2 = 0;
			if (parent)
				parent->GetScriptEntityPropertyValue(0x9E2, (uint8_t*)&prop9e2);
			Helper_496C60((Node*)(uintptr_t)prop9e2, v4);
			Vector4f downVec(0.0f, -1.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetDownVector(downVec);
			const float* df = (const float*)&downVec;
			const float dot = v4[0] * df[0] + v4[1] * df[1] + v4[2] * df[2];
			slotF(9) = acosf(dot);
		}
		if (0.8f <= slotF(9))
			goto SECOND_ANGLE;
		{
			const float p0 = *(float*)&parameters[0x24 / sizeof(uint32_t)];
			const float p1 = *(float*)&parameters[0x28 / sizeof(uint32_t)];
			const float p2 = *(float*)&parameters[0x2C / sizeof(uint32_t)];
			const float dot = p0 * slotF(5) + p1 * slotF(6) + p2 * slotF(7);
			slotF(9) = acosf(dot / slotF(8));
			float v = (slotF(9) + slotF(4)) * 3.125f;
			Trig(targetNode, 0x6A0, &v);
		}

	GATE5:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 6;
		thread->SetSleepTime(0.32f, false);
		return;

	SECOND_ANGLE:
		slotF(10) = -1.0f;
		{
			float v4[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			uint32_t prop9e2 = 0;
			if (parent)
				parent->GetScriptEntityPropertyValue(0x9E2, (uint8_t*)&prop9e2);
			Helper_496C60((Node*)(uintptr_t)prop9e2, v4);
			const float dot = v4[0] * slotF(5) + v4[1] * slotF(6) + v4[2] * slotF(7);
			const float len = sqrtf(slotF(5) * slotF(5) + slotF(6) * slotF(6) +
			                        slotF(7) * slotF(7));
			slotF(9) = acosf(dot / len);
			const float p0 = *(float*)&parameters[0x24 / sizeof(uint32_t)];
			const float p1 = *(float*)&parameters[0x28 / sizeof(uint32_t)];
			const float p2 = *(float*)&parameters[0x2C / sizeof(uint32_t)];
			slotF(11) = slotF(6) * p2 - slotF(7) * p1;
			slotF(12) = slotF(7) * p0 - slotF(5) * p2;
			slotF(13) = slotF(5) * p1 - slotF(6) * p0;
			if (slotF(12) > 0.0f)
				slotF(10) = 1.0f;
		}
		if (0.7f <= slotF(9))
		{
			if (2.0f <= slotF(8))
				goto BLOCK_GE_54B;
			goto BLOCK_GE_47E;
		}
		if (2.0f <= slotF(8))
			goto BLOCK_LT_39D;
		{
			float v = (slotF(4) + 3.1415927410125732f) * slotF(10) * 3.5f;
			Trig(targetNode, 0x6A3, &v);
		}

	GATE8:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(8);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = -((slotF(4) + 3.1415927410125732f) * slotF(10) * 2.0f);
			Trig(targetNode, 0x6A1, &v);
		}

	GATE9:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(9);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 10;
		thread->SetSleepTime(0.16f, false);
		return;

	BLOCK_LT_39D:
		{
			float v = (slotF(4) + 3.1415927410125732f) * slotF(10) * 1.7f;
			Trig(targetNode, 0x6A3, &v);
		}

	GATE15:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(15);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = -((slotF(4) + 3.1415927410125732f) * slotF(10));
			Trig(targetNode, 0x6A1, &v);
		}

	GATE16:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(16);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 17;
		thread->SetSleepTime(0.32f, false);
		return;

	BLOCK_GE_47E:
		{
			float v = (slotF(4) + 3.1415927410125732f) * slotF(10) * 1.7f;
			Trig(targetNode, 0x6A3, &v);
		}

	GATE22:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(22);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = -((slotF(4) + 3.1415927410125732f) * slotF(10) * 1.3f);
			Trig(targetNode, 0x6A1, &v);
		}

	GATE23:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(23);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 24;
		thread->SetSleepTime(0.16f, false);
		return;

	BLOCK_GE_54B:
		{
			float v = (slotF(4) + 3.1415927410125732f) * slotF(10) * 0.8f;
			Trig(targetNode, 0x6A3, &v);
		}

	GATE29:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(29);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float v = -((slotF(4) + 3.1415927410125732f) * slotF(10));
			Trig(targetNode, 0x6A1, &v);
		}

	GATE30:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(30);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 31;
		thread->SetSleepTime(0.32f, false);
		return;

	GATE11:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(11);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float zero = 0.0f;
			Trig(targetNode, 0x6A1, &zero);
		}

	GATE12:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(12);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 13;
		appendPush(4.0f);
		return;

	GATE18:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(18);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float zero = 0.0f;
			Trig(targetNode, 0x6A1, &zero);
		}

	GATE19:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(19);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 20;
		appendPush(5.0f);
		return;

	GATE25:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(25);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float zero = 0.0f;
			Trig(targetNode, 0x6A1, &zero);
		}

	GATE26:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(26);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 27;
		appendPush(4.0f);
		return;

	GATE32:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(32);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			float zero = 0.0f;
			Trig(targetNode, 0x6A1, &zero);
		}

	GATE33:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(33);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 34;
		appendPush(5.0f);
		return;

	GATE_SHARED_7:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(7);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto TAIL_934;

	GATE_SHARED_14:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(14);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto TAIL_934;

	GATE_SHARED_21:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(21);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto TAIL_934;

	GATE_SHARED_28:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(28);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto TAIL_934;

	GATE35:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(35);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	TAIL_934:
		Trig(targetNode, 0x6A2, nullptr);

	GATE36:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(36);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->StoreMethodInformation(&Handler_49CA80, -1, &Handler_49A1B0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[125]);

	GATE37:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(37);
			if (result == 1)
				return;
		}

	POP_EXIT:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x699, first registration
	//  (@0x49E1A0, objdump): builds the axis-angle quat Q from
	//  the params+0x24 vec at angle -pi/2 with epsilon-snapped
	//  sin/cos (AxisAngleQuatNeg90; slots 0-3 := Q), polls the
	//  vec3 prop 1 of params+0x70, rotates it by Q
	//  (RotateVecByQuat -- the expanded @49E3CA quaternion
	//  products), blends with 2*axis and the 0.4f ([0x9B74F0])
	//  factor at the tail (@49E7E0: scaled rotated components
	//  subtracted from the axis terms and added back), stores
	//  the result via AddScriptProperty(1) on params+0x70, then
	//  StoreMethodInformation(@48CE10: field_4=0) pairing
	//  @49E070 -> @49DA40; ends with DecreaseStateMessageCount.
	//  The exact blend order of the native product chain is
	//  reconstructed as 2*axis + 0.4*rotated (documented
	//  deviation; the call order and stores are native).
	static void State_49E1A0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* targetNode = ParamNode(node, 0x70);
		float axis[3] = {*(float*)&parameters[0x24 / sizeof(uint32_t)],
		                 *(float*)&parameters[0x28 / sizeof(uint32_t)],
		                 *(float*)&parameters[0x2C / sizeof(uint32_t)]};
		float quat[4];
		AxisAngleQuatNeg90(axis, quat);
		float pollVec[3] = {0.0f, 0.0f, 0.0f};
		PollVec3_869E80(targetNode, 1, pollVec);
		float rotated[3];
		RotateVecByQuat(quat, pollVec, rotated);
		float result[3];
		for (int i = 0; i < 3; ++i)
			result[i] = axis[i] * 2.0f + rotated[i] * 0.4f;
		AddProp(targetNode, 1, (int*)result);
		thread->StoreMethodInformation(&Handler_49E070, 0, &Handler_49DA40,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[125]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x699, second registration
	//  (@0x49F470, objdump): same axis-angle quat Q as
	//  State_49E1A0 (slots 0-3 := Q); reads the vec3 prop 0xD4D
	//  of params+0x70 (@86A6A0), rotates it by Q, blends with the
	//  0.4f factor and stores it back via
	//  CallPropertySetter(0xD4D, &vec) (@86A6C0) on params+0x70;
	//  then polls vec3 prop 1, rotates by Q, blends (second
	//  0.4f stage @4A004F) and stores via AddScriptProperty(1)
	//  on params+0x70; StoreMethodInformation(@48CDF0:
	//  field_4=-1) pairing @49CA80 -> @49DA40; ends with
	//  DecreaseStateMessageCount. Blend reconstruction as in
	//  State_49E1A0 (documented deviation).
	static void State_49F470(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* targetNode = ParamNode(node, 0x70);
		float axis[3] = {*(float*)&parameters[0x24 / sizeof(uint32_t)],
		                 *(float*)&parameters[0x28 / sizeof(uint32_t)],
		                 *(float*)&parameters[0x2C / sizeof(uint32_t)]};
		float quat[4];
		AxisAngleQuatNeg90(axis, quat);

		float inVec[3] = {0.0f, 0.0f, 0.0f};
		if (targetNode)
			targetNode->GetScriptEntityPropertyValue(0xD4D, (uint8_t*)inVec);
		float rotated[3];
		RotateVecByQuat(quat, inVec, rotated);
		float blended[3];
		for (int i = 0; i < 3; ++i)
			blended[i] = rotated[i] * 0.4f;
		if (targetNode)
			targetNode->CallPropertySetter(0xD4D, blended);

		float pollVec[3] = {0.0f, 0.0f, 0.0f};
		PollVec3_869E80(targetNode, 1, pollVec);
		float rotated2[3];
		RotateVecByQuat(quat, pollVec, rotated2);
		float result[3];
		for (int i = 0; i < 3; ++i)
			result[i] = rotated2[i] * 0.4f;
		AddProp(targetNode, 1, (int*)result);

		thread->StoreMethodInformation(&Handler_49CA80, -1, &Handler_49DA40,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[125]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("bird_aictrl", "Node", false, true);
		
		inst->AddMember(0x174e, nullptr, 0);
		inst->AddMember(0x64a, nullptr, 0);
		inst->AddMember(0x175a, (char*)"2.000000", 0);
		inst->AddMember(0x175b, nullptr, 0);
		inst->AddMember(0x1759, nullptr, 0);
		inst->AddMember(0x1757, nullptr, 0);
		inst->AddMember(0x1758, nullptr, 0);
		inst->AddMember(0xdec, nullptr, 0);
		inst->AddMember(0x175c, nullptr, 0);
		inst->AddMember(0x175d, nullptr, 0);
		inst->AddMember(0x175e, nullptr, 0);
		inst->AddMember(0x175f, nullptr, 0);
		inst->AddMember(0x1760, nullptr, 0);
		inst->AddMember(0x1761, nullptr, 0);
		inst->AddMember(0x1762, nullptr, 0);
		inst->AddMember(0x1763, nullptr, 0);
		inst->AddMember(0x1764, nullptr, 0);
		inst->AddMember(0x1765, nullptr, 0);
		inst->AddMember(0x1766, nullptr, 0);
		inst->AddMember(0x1767, nullptr, 0);
		inst->AddMember(0x1768, nullptr, 0);
		inst->AddMember(0x1769, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0x619, (char*)"1.000000", 0);
		inst->AddMember(0x618, (char*)"0.000000", 0);
		//  *(inst+0x60) = @0x497280 (Create @0x4A04EB).
		inst->SetField60(&Handler_497280);

		//  Method registrations in Create @0x4A04EB (@48A690), in
		//  native order (id: threadHandler -> stateHandler):
		//  0x11E: @496C90 -> @49E9F0; 0x13A: @497280 -> @497340;
		//  0x13B: @497280 -> @4973F0; 0x13C: @497280 -> @497300;
		//  0x19F: @497280 -> @497430; 0x694: @497280 -> @49E9C0;
		//  0x695: @49EA50 -> @49F270 and @4997C0 -> @49F370;
		//  0x696: @498AC0 -> @4A01C0 and @49A1B0 -> @49B780;
		//  0x697: @497280 -> @498680; 0x698: @498AC0 -> @49EA20
		//  and @49EA50 -> @49F340; 0x699: @49E070 -> @49E1A0 and
		//  @49CA80 -> @49F470; 0x69A: @49EA50 -> @49F2F0,
		//  @4997C0 -> @49F3E0, @49A1B0 -> @49F440 and
		//  @49DA40 -> @49E040; 0x69B: @49E070 -> @49E990,
		//  @49A1B0 -> @49F410 and @49DA40 -> @49E010.
		//  All 22 method registrations are ported here.
		inst->AddMethod(0x11e, &Handler_496C90, &State_49E9F0);
		inst->AddMethod(0x13a, &Handler_497280, &State_497340);
		inst->AddMethod(0x13b, &Handler_497280, &State_4973F0);
		inst->AddMethod(0x13c, &Handler_497280, &State_497300);
		inst->AddMethod(0x19f, &Handler_497280, &State_497430);
		inst->AddMethod(0x694, &Handler_497280, &State_49E9C0);
		inst->AddMethod(0x695, &Handler_49EA50, &State_49F270);
		inst->AddMethod(0x695, &Handler_4997C0, &State_49F370);
		inst->AddMethod(0x696, &Handler_498AC0, &State_4A01C0);
		inst->AddMethod(0x696, &Handler_49A1B0, &State_49B780);
		inst->AddMethod(0x697, &Handler_497280, &State_498680);
		inst->AddMethod(0x698, &Handler_498AC0, &State_49EA20);
		inst->AddMethod(0x698, &Handler_49EA50, &State_49F340);
		inst->AddMethod(0x699, &Handler_49E070, &State_49E1A0);
		inst->AddMethod(0x699, &Handler_49CA80, &State_49F470);
		inst->AddMethod(0x69a, &Handler_49EA50, &State_49F2F0);
		inst->AddMethod(0x69a, &Handler_4997C0, &State_49F3E0);
		inst->AddMethod(0x69a, &Handler_49A1B0, &State_49F440);
		inst->AddMethod(0x69a, &Handler_49DA40, &State_49E040);
		inst->AddMethod(0x69b, &Handler_49E070, &State_49E990);
		inst->AddMethod(0x69b, &Handler_49A1B0, &State_49F410);
		inst->AddMethod(0x69b, &Handler_49DA40, &State_49E010);

		//  Local registrations in Create @0x4A04EB tail
		//  (@0x4A088F-0x4A0C2D, @48A700), in native order; types
		//  from globals (A3CEB8=tINTEGER, A3CEC0=tNUMBER,
		//  A3CEB4=tVECTOR, A3CEC4=tTRUTH, A3CE98=tQUATERNION,
		//  verified in TOD1/DataType.h). All 51 locals verified:
		//  @497280(tTRUTH), @497280(tINTEGER), @4971F0(null),
		//  @496C90(null), @498AC0 x6 (INTEGER,NUMBER,INTEGER,
		//  NUMBER,NUMBER,INTEGER), @49EA50 x7 (TRUTH,TRUTH,
		//  INTEGER,INTEGER,NUMBER,NUMBER,INTEGER), @4997C0 x5
		//  (TRUTH,INTEGER,NUMBER,NUMBER,INTEGER), @49A1B0 x6
		//  (NUMBER,TRUTH,INTEGER,NUMBER,NUMBER,INTEGER),
		//  @49BA10 x5 (VECTOR,NUMBER,NUMBER,NUMBER,VECTOR),
		//  @49CA80 x7 (QUATERNION,NUMBER,VECTOR,NUMBER,NUMBER,
		//  NUMBER,VECTOR), @497470(tINTEGER), @49DA40(null),
		//  @49E070(tQUATERNION), @497A10 x8 (NUMBER,QUATERNION,
		//  QUATERNION,VECTOR,VECTOR,NUMBER,NUMBER,QUATERNION).
		inst->AddLocal(&Handler_497280, tTRUTH);
		inst->AddLocal(&Handler_497280, tINTEGER);
		inst->AddLocal(&Handler_4971F0, nullptr);
		inst->AddLocal(&Handler_496C90, nullptr);
		inst->AddLocal(&Handler_498AC0, tINTEGER);
		inst->AddLocal(&Handler_498AC0, tNUMBER);
		inst->AddLocal(&Handler_498AC0, tINTEGER);
		inst->AddLocal(&Handler_498AC0, tNUMBER);
		inst->AddLocal(&Handler_498AC0, tNUMBER);
		inst->AddLocal(&Handler_498AC0, tINTEGER);
		inst->AddLocal(&Handler_49EA50, tTRUTH);
		inst->AddLocal(&Handler_49EA50, tTRUTH);
		inst->AddLocal(&Handler_49EA50, tINTEGER);
		inst->AddLocal(&Handler_49EA50, tINTEGER);
		inst->AddLocal(&Handler_49EA50, tNUMBER);
		inst->AddLocal(&Handler_49EA50, tNUMBER);
		inst->AddLocal(&Handler_49EA50, tINTEGER);
		inst->AddLocal(&Handler_4997C0, tTRUTH);
		inst->AddLocal(&Handler_4997C0, tINTEGER);
		inst->AddLocal(&Handler_4997C0, tNUMBER);
		inst->AddLocal(&Handler_4997C0, tNUMBER);
		inst->AddLocal(&Handler_4997C0, tINTEGER);
		inst->AddLocal(&Handler_49A1B0, tNUMBER);
		inst->AddLocal(&Handler_49A1B0, tTRUTH);
		inst->AddLocal(&Handler_49A1B0, tINTEGER);
		inst->AddLocal(&Handler_49A1B0, tNUMBER);
		inst->AddLocal(&Handler_49A1B0, tNUMBER);
		inst->AddLocal(&Handler_49A1B0, tINTEGER);
		inst->AddLocal(&Handler_49BA10, tVECTOR);
		inst->AddLocal(&Handler_49BA10, tNUMBER);
		inst->AddLocal(&Handler_49BA10, tNUMBER);
		inst->AddLocal(&Handler_49BA10, tNUMBER);
		inst->AddLocal(&Handler_49BA10, tVECTOR);
		inst->AddLocal(&Handler_49CA80, tQUATERNION);
		inst->AddLocal(&Handler_49CA80, tNUMBER);
		inst->AddLocal(&Handler_49CA80, tVECTOR);
		inst->AddLocal(&Handler_49CA80, tNUMBER);
		inst->AddLocal(&Handler_49CA80, tNUMBER);
		inst->AddLocal(&Handler_49CA80, tNUMBER);
		inst->AddLocal(&Handler_49CA80, tVECTOR);
		inst->AddLocal(&Handler_497470, tINTEGER);
		inst->AddLocal(&Handler_49DA40, nullptr);
		inst->AddLocal(&Handler_49E070, tQUATERNION);
		inst->AddLocal(&Handler_497A10, tNUMBER);
		inst->AddLocal(&Handler_497A10, tQUATERNION);
		inst->AddLocal(&Handler_497A10, tQUATERNION);
		inst->AddLocal(&Handler_497A10, tVECTOR);
		inst->AddLocal(&Handler_497A10, tVECTOR);
		inst->AddLocal(&Handler_497A10, tNUMBER);
		inst->AddLocal(&Handler_497A10, tNUMBER);
		inst->AddLocal(&Handler_497A10, tQUATERNION);
		
		inst->CalculateSize();
		
		return inst;
	};
};

bird_aictrl::Create();