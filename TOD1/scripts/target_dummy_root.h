class target_dummy_root : public Scriptbaked
{
public:
	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset (Common/Cache walks in the states below).
	//  Null guards are port-side (native dereferences unchecked).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: read one word at a node's parameters byteOffset
	//  (the Common params+0x84 word copied into the 0xD7 state's
	//  send buffer). Null guards are port-side.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args)
	//  (bird_root SendScript precedent). Null guards are
	//  port-side.
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, index, &out); out
	//  zeroed first (Trigger_Activate_Color precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: pair-flag helper @0x62E180 (per-file copy, see
	//  destructable_object_placeholder Helper_62E180): when
	//  pair[0] is non-null, SetFlags((flags & 0xFFF) | pair[1]).
	static void Helper_62E180(uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: advance a {result, node} pair over a child list
	//  (@0x629A10, tutorial_ctrl AdvancePair_629A10 precedent):
	//  result = node, or node->m_NextSibling when the node's name
	//  equals "NodeCursor"; a null node yields 0.
	static void AdvancePair_629A10(uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const input = (Node*)(uintptr_t)pair[1];
		if (!input)
		{
			pair[0] = 0;
			return;
		}
		const char* const name = input->GetName();
		if (name && std::strcmp(name, "NodeCursor") == 0)
			pair[0] = (uint32_t)(uintptr_t)input->m_NextSibling;
		else
			pair[0] = pair[1];
	}

	//  Purpose: state helper @0x7B49F0 (called first by the 0xD7
	//  state with buf = {result, args[3], args[0]}; the thread
	//  argument is unused): polls property 0x7EB of the node at
	//  Current params+0x1C, journals 0xD on the current node, then
	//  writes buf[0] = params+0x44 and params+0x3C = 0 when buf[1]
	//  equals the polled word, else buf[0] = params+0x48 and
	//  params+0x3C = 1. The caller bails to
	//  DecreaseStateMessageCount when buf[0] stays zero. Null
	//  guards are port-side.
	static void VmCall_7B49F0(ScriptThread*, uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const params = node->m_Parameters;
		uint32_t polled = 0;
		Node* const pollNode = (Node*)(uintptr_t)params[0x1c / sizeof(uint32_t)];
		if (pollNode)
			pollNode->GetScriptEntityPropertyValue(0x7eb, (uint8_t*)&polled);
		node->_86B4B0(0xd);
		if (buf[1] == polled)
		{
			params[0x3c / sizeof(uint32_t)] = 0;
			buf[0] = params[0x44 / sizeof(uint32_t)];
		}
		else
		{
			params[0x3c / sizeof(uint32_t)] = 1;
			buf[0] = params[0x48 / sizeof(uint32_t)];
		}
	}

	//  Purpose: state helper @0x7B4A50 (called second by the 0xD7
	//  state after the current node is restored, with
	//  buf = {result, args[10], args[2]}; thread unused):
	//  dispatches on buf[1] after checking whether buf[2] has the
	//  Cache params+0xCC property (HasPropertyId). Each case polls
	//  property 0 of buf[2] and selects a params word:
	//    0: 0xE or 0x14 -> params+0x5C, else params+0x58
	//       (no property -> params+0x58)
	//    1: 8 -> params+0x58, else params+0x5C
	//       (no property -> params+0x60)
	//    2: 3 -> params+0x54, else params+0x50
	//       (no property -> params+0x60)
	//    default -> params+0x60
	//  Null guards are port-side.
	static void VmCall_7B4A50(ScriptThread*, uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const target = (Node*)(uintptr_t)buf[2];
		int hasArgs[2] = {0, (int)ParamWord(CacheScriptNode, 0xcc)};
		if (target)
			target->HasPropertyId(hasArgs);
		const bool hasProperty = hasArgs[0] != 0;
		uint32_t value = 0;
		switch (buf[1])
		{
		case 0:
			if (!hasProperty)
			{
				buf[0] = params[0x58 / sizeof(uint32_t)];
				return;
			}
			PollWord_869E80(target, 0, value);
			if (value == 0xe)
			{
				buf[0] = params[0x5c / sizeof(uint32_t)];
				return;
			}
			PollWord_869E80(target, 0, value);
			buf[0] = (value == 0x14)
				? params[0x5c / sizeof(uint32_t)]
				: params[0x58 / sizeof(uint32_t)];
			return;

		case 1:
			if (!hasProperty)
			{
				buf[0] = params[0x60 / sizeof(uint32_t)];
				return;
			}
			PollWord_869E80(target, 0, value);
			buf[0] = (value == 8)
				? params[0x58 / sizeof(uint32_t)]
				: params[0x5c / sizeof(uint32_t)];
			return;

		case 2:
			if (!hasProperty)
			{
				buf[0] = params[0x60 / sizeof(uint32_t)];
				return;
			}
			PollWord_869E80(target, 0, value);
			buf[0] = (value == 3)
				? params[0x54 / sizeof(uint32_t)]
				: params[0x50 / sizeof(uint32_t)];
			return;

		default:
			buf[0] = params[0x60 / sizeof(uint32_t)];
			return;
		}
	}

	//  Purpose: state helper @0x7B4BA0 (called by the 0x13A state
	//  with (thread, &tmp), tmp seeded 0): copies the current
	//  node's world orientation into params+0x78..0x84, resolves
	//  child nodes by name into params (TargetCtrl +0x20, AICtrl
	//  +0x14, MoveCtrl +0x18, PhysicCtrl +0x1C, Body +0x30,
	//  Head +0x28, Torso +0x2C and, when params+0x0C is clear,
	//  SoundEmitter +0x24), each with its journal id; applies
	//  pair-flag {node, 2} under CommonScriptNode and sets
	//  user-type bit 0x40; then walks the "Combo Move" child's
	//  sibling list under the parent, OR-ing property 0 into
	//  params+0x38. On the list end sets params+0x34 = 1 and
	//  *tmp = 1 (params+0x34 = 0 when "Combo Move" is missing;
	//  *tmp is only written on the parent path). Every step bails
	//  out while a saved callstack ref exists. Null guards are
	//  port-side.
	static void VmCall_7B4BA0(ScriptThread* thread, uint32_t* result)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		int orient[4] = {0, 0, 0, 0};
		node->GetWorldOrient(orient);
		node->_86B4B0(0x1c);
		for (int i = 0; i < 4; ++i)
			params[(0x78 + 4 * i) / sizeof(uint32_t)] = (uint32_t)orient[i];
		if (thread->HasCallStackRef())
			return;

		static const struct
		{
			const char* name;
			int offset;
			uint32_t journal;
		} lookups[] = {
			{"TargetCtrl", 0x20, 6},
			{"AICtrl", 0x14, 3},
			{"MoveCtrl", 0x18, 4},
			{"PhysicCtrl", 0x1c, 5},
			{"Body", 0x30, 0xa},
			{"Head", 0x28, 8},
			{"Torso", 0x2c, 9},
		};
		for (unsigned i = 0; i < sizeof(lookups) / sizeof(lookups[0]); ++i)
		{
			int findArgs[2] = {0, (int)(uintptr_t)lookups[i].name};
			node->FindNode_Impl(findArgs);
			node->_86B4B0(lookups[i].journal);
			params[lookups[i].offset / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
				return;
		}

		if (params[0x0c / sizeof(uint32_t)] == 0)
		{
			int findArgs[2] = {0, (int)(uintptr_t)"SoundEmitter"};
			node->FindNode_Impl(findArgs);
			node->_86B4B0(7);
			params[0x24 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
				return;
		}

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 2};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E180(pair);
		if (thread->HasCallStackRef())
			return;

		node->SetUserType(node->GetUserType() | 0x40);
		node->_86B4B0(0xc);
		params[0x38 / sizeof(uint32_t)] = 0;

		Node* const parent = node->m_Parent;
		if (!parent)
		{
			if (result)
				*result = 1;
			return;
		}

		int findArgs[2] = {0, (int)(uintptr_t)"Combo Move"};
		parent->FindNode_Impl(findArgs);
		if (thread->HasCallStackRef())
			return;
		Node* const combo = (Node*)(uintptr_t)findArgs[0];
		if (!combo)
		{
			node->_86B4B0(0xb);
			params[0x34 / sizeof(uint32_t)] = 0;
			if (result)
				*result = 1;
			return;
		}

		pair[0] = (uint32_t)(uintptr_t)combo;
		pair[1] = (uint32_t)(uintptr_t)combo->m_FirstChild;
		AdvancePair_629A10(pair);
		for (;;)
		{
			if (thread->HasCallStackRef())
				return;
			Node* const current = (Node*)(uintptr_t)pair[0];
			if (!current)
				break;
			uint32_t property = 0;
			PollWord_869E80(current, 0, property);
			const uint32_t combined = params[0x38 / sizeof(uint32_t)] | property;
			node->_86B4B0(0xc);
			params[0x38 / sizeof(uint32_t)] = combined;
			pair[0] = 0;
			pair[1] = (uint32_t)(uintptr_t)current->m_NextSibling;
			AdvancePair_629A10(pair);
		}
		node->_86B4B0(0xb);
		params[0x34 / sizeof(uint32_t)] = 1;
		if (result)
			*result = 1;
	}

	//  Purpose: float sine polynomial (@0x465AA0, callee-free
	//  leaf; native computes sinf(x) in ST0): sign/fold by pi,
	//  tiny-angle shortcut, else sign * r * poly(r^2)
	//  (camera_system / bird_aictrl Helper_465AA0 precedent).
	//  Used by the local handler's pi/4 axis-angle quat build.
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
	//  the sine leaf above (camera_system Helper_4659A0
	//  precedent). Used for the local handler's pi/4 quat.
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Purpose: snap a sin/cos term to zero when |v| < epsilon
	//  ([0x9C914C] = 1.1920929e-07): the local handler's
	//  axis-angle quat build @0x7B53B9-@0x7B53EC compares
	//  |cos|/|sin| of pi/4 against the epsilon (fabs / fcomip /
	//  ja keeping the zeroed register) before multiplying the
	//  converted right-vector axis (bird_aictrl SnapEps
	//  precedent, same epsilon word).
	static float SnapEps(float v)
	{
		return (1.1920929e-07f > fabsf(v)) ? 0.0f : v;
	}

	//  Purpose: Hamilton quaternion product (camera_system
	//  Helper_4C8AF0 term order): out = a (x) b, x/y/z/w
	//  order. In the local handler this is the expanded SSE
	//  block @0x7B548F-@0x7B56FA computed slot-quat0 (x)
	//  slot-quat1 back into slot-quat1 (symbolically decoded
	//  from the SSE mulss/addss/subss chain).
	static void QuatMul(const float* a, const float* b, float* out)
	{
		const float a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3];
		const float b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3];
		out[0] = a3 * b0 + b3 * a0 + (b2 * a1 - a2 * b1);
		out[1] = b1 * a3 + a1 * b3 + (a2 * b0 - b2 * a0);
		out[2] = a2 * b3 + b2 * a3 + (b1 * a0 - a1 * b0);
		out[3] = a3 * b3 - (a0 * b0 + a2 * b2 + a1 * b1);
	}

	//  Purpose: quaternion slerp (@0x46C070, ECX = out buffer
	//  in native; here the result overwrites q1): interpolates
	//  q0 -> q1 by t, flipping q1's sign on a negative dot
	//  product (camera_system Helper_46C070 port, libm
	//  acosf/sinf substituted for the native CRT leaves).
	//  Used by the local handler's @0x7B57E5 block with
	//  q0 = slot quat0, q1 = slot quat1, t = clamped
	//  slot9/slot10, the result then SetWorldOrient-ed.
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

	//  Purpose: clamp a smoothing factor to [0,1] with the
	//  native branch pattern (negative/NaN -> 0, >1 -> 1):
	//  camera_system Clamp01 precedent, matching the local
	//  handler's @0x7B57EF-@0x7B5801 clamp of slot9/slot10.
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

	//  Purpose: no-Adjust park thread handler @0x7B47D0
	//  (field_60; thread handler for methods
	//  0x13A/0x161/0x1F4/0x1F5): state 0 parks directly;
	//  states 1/2 gate pop(2), with -1 popping the callstack
	//  with no stack-size decrement and result 1 returning
	//  quietly; every other path parks (state=1, Sleeping
	//  set / SleepRealTime clear, GetSceneTime, deadline -1;
	//  Handler_7AC850 precedent in target_ctrl.h).
	static void Handler_7B47D0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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

	//  Purpose: no-Adjust park thread handler @0x7B4950
	//  (thread handler for methods 0xD7 and 0x1FC): identical
	//  shape to Handler_7B47D0 (state 0 parks, states 1/2 gate
	//  pop(2) with no stack-size decrement on the pop paths,
	//  park epilogue), as a separate native body at @0x7B4950.
	static void Handler_7B4950(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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

	//  Purpose: sleep thread handler @0x7B4900 (thread handler
	//  for method 0x1FB): state 0 writes state 1 and sleeps
	//  -1.0 s (SetSleepTime @48F2E0, float bits 0xBF800000);
	//  states 1/2 gate pop(2) -- only a result of 1 returns
	//  quietly, every other path (including no saved ref)
	//  pops the callstack with no decrement; default pops
	//  (Handler_7ACA20 precedent in target_ctrl.h).
	static void Handler_7B4900(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				if (thread->PopFromStackAndSetCurrent(2) == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: paired state for method 0x161 (@0x7B4840,
	//  objdump): when params+0x88 is set, SendScript(-4,
	//  {current node}) to the Cache params+0x27C node; then,
	//  while no saved callstack ref appears, SendScript(-6,
	//  {current node}) to the Cache params+0x26C node and
	//  SendScript(-2, null) to the params+0x20 node.
	//  Ends with DecreaseStateMessageCount.
	static void State_7B4840(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			if (params[0x88 / sizeof(uint32_t)] != 0)
			{
				uint32_t buf[1] = {(uint32_t)(uintptr_t)node};
				SendScript(ParamNode(CacheScriptNode, 0x27c), -4, buf);
				if (!thread->HasCallStackRef())
				{
					SendScript(ParamNode(CacheScriptNode, 0x26c), -6, buf);
					if (!thread->HasCallStackRef())
						SendScript(ParamNode(node, 0x20), -2, nullptr);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1F4 (@0x7B48C0,
	//  objdump): SendScript(-7, null) to the Cache
	//  params+0x26C node. Ends with DecreaseStateMessageCount.
	static void State_7B48C0(ScriptThread* thread, void*)
	{
		SendScript(ParamNode(CacheScriptNode, 0x26c), -7, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1F5 (@0x7B48E0,
	//  objdump): byte-identical body to the 0x1F4 state --
	//  SendScript(-7, null) to the Cache params+0x26C node.
	//  Ends with DecreaseStateMessageCount.
	static void State_7B48E0(ScriptThread* thread, void*)
	{
		SendScript(ParamNode(CacheScriptNode, 0x26c), -7, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x7B4EE0,
	//  objdump): runs the VmCall_7B4BA0 helper
	//  on a zero-seeded tmp word, journals 0x1D on the current
	//  node, and either sets params+0x88 = 1 and installs the
	//  Handler_7B47D0 -> Handler_7B4950 transition pair
	//  (@0x48CE10, field_4=0) with dummy GlobalScriptsArray[318]
	//  ([0xA3BC9C]) when tmp is non-zero, or params+0x88 = 0.
	//  Ends with DecreaseStateMessageCount.
	static void State_7B4EE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t tmp = 0;
			VmCall_7B4BA0(thread, &tmp);
			node->_86B4B0(0x1d);
			if (tmp != 0)
			{
				node->m_Parameters[0x88 / sizeof(uint32_t)] = 1;
				thread->StoreMethodInformation(&Handler_7B47D0, 0, &Handler_7B4950,
					node, (Scriptbaked*)GlobalScriptsArray[318]);
			}
			else
			{
				node->m_Parameters[0x88 / sizeof(uint32_t)] = 0;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7B4F60,
	//  objdump): installs the Handler_7B4900 -> Handler_7B4950
	//  transition pair (@0x48CDF0, field_4=-1) on the current
	//  node with dummy GlobalScriptsArray[318] ([0xA3BC9C]).
	//  Ends with DecreaseStateMessageCount.
	static void State_7B4F60(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7B4900, -1, &Handler_7B4950,
			ScriptThread::CurrentScriptNode,
			(Scriptbaked*)GlobalScriptsArray[318]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FC (@0x7B49C0,
	//  objdump): installs the Handler_7B4950 -> Handler_7B4900
	//  transition pair (@0x48CDF0, field_4=-1) on the current
	//  node with dummy GlobalScriptsArray[318] ([0xA3BC9C]).
	//  Ends with DecreaseStateMessageCount.
	static void State_7B49C0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7B4950, -1, &Handler_7B4900,
			ScriptThread::CurrentScriptNode,
			(Scriptbaked*)GlobalScriptsArray[318]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xD7 (@0x7B4F90,
	//  objdump): runs the VmCall_7B49F0 / VmCall_7B4A50
	//  helpers on a reused {result, in1, in2}
	//  buffer ({0,args[3],args[0]} then {args[10],args[2]},
	//  current node restored before the second call), bailing
	//  to DecreaseStateMessageCount whenever the result word
	//  stays zero. When params+0x34 is set: snapshot the
	//  current world position (@88CA80 GetWorldPos, xyz) and
	//  TriggerGlobalScript(0x1F9, bufA) on the Cache
	//  params+0x268 node's params+0x20 node, where bufA is
	//  {0, params+0x38, 0, node, args[2], args[1], pos.x,
	//  pos.y, pos.z, params+0x3C, params+0x6C}; bail when
	//  bufA[0] stays zero after the trigger. When
	//  params+0x68 is clear: SendScript(-7, {6,
	//  Common params+0x84, params+0x38}) to the Cache
	//  params+0x254 node's params+0x1C node, bailing on a
	//  saved callstack ref. Final section (also entered
	//  directly when params+0x34 is clear):
	//  TriggerGlobalScript(0xD7, args[0..10] copy) on the
	//  params+0x14 node; bail on a saved ref, then, when
	//  params+0x70 is set, SendScript(-4, {0x16, args[1]})
	//  to the Cache params+0x254 node's params+0x1C node.
	//  Ends with DecreaseStateMessageCount on every path.
	static void State_7B4F90(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread && args)
		{
			uint32_t* const params = node->m_Parameters;
			const uint32_t* const argWords = (const uint32_t*)args;

			uint32_t buf[3] = {0, argWords[3], argWords[0]};
			VmCall_7B49F0(thread, buf);
			if (buf[0] == 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			buf[1] = argWords[10];
			buf[2] = argWords[2];
			ScriptThread::CurrentScriptNode = node;
			VmCall_7B4A50(thread, buf);
			if (buf[0] == 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			if (params[0x34 / sizeof(uint32_t)] != 0)
			{
				Node* const triggerTarget =
					ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
				Vector4f worldPos;
				node->GetWorldPos(worldPos);

				uint32_t bufA[11] = {0};
				bufA[1] = params[0x38 / sizeof(uint32_t)];
				bufA[2] = 0;
				bufA[3] = (uint32_t)(uintptr_t)node;
				bufA[4] = argWords[2];
				bufA[5] = argWords[1];
				bufA[6] = *(const uint32_t*)&worldPos.x;
				bufA[7] = *(const uint32_t*)&worldPos.y;
				bufA[8] = *(const uint32_t*)&worldPos.z;
				bufA[9] = params[0x3c / sizeof(uint32_t)];
				bufA[10] = params[0x6c / sizeof(uint32_t)];
				if (triggerTarget)
					triggerTarget->TriggerGlobalScript(0x1f9, bufA);
				if (bufA[0] == 0)
				{
					thread->DecreaseStateMessageCount();
					return;
				}

				if (params[0x68 / sizeof(uint32_t)] == 0)
				{
					uint32_t sendBuf[3] = {
						6,
						ParamWord(CommonScriptNode, 0x84),
						params[0x38 / sizeof(uint32_t)],
					};
					SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1c),
						-7, sendBuf);
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
			}

			uint32_t bufB[11];
			for (int i = 0; i < 11; ++i)
				bufB[i] = argWords[i];
			Node* const finalTarget = ParamNode(node, 0x14);
			if (finalTarget)
				finalTarget->TriggerGlobalScript(0xd7, bufB);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (params[0x70 / sizeof(uint32_t)] == 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			uint32_t bufC[2] = {0x16, argWords[1]};
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1c),
				-4, bufC);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: orientation-blend local handler @0x7B51A0
	//  (registered with two tQUATERNION and four tNUMBER
	//  locals = 12 stack slots; transition target installed
	//  by the block at @0x7B573C). Jump-table dispatch on
	//  state 0..7 (table @0x7B59E4), default = pop-exit
	//  (stack size -12, PopFromCallstack @48E470). State 0:
	//  AdjustStackSize(12), quat0 = node world orientation
	//  (GetWorldOrient @88CAE0, over an identity seed), quat1
	//  = identity, slot8 = slot9 = 0.0f, slot10 = 0.25f
	//  ([0x9B6AE0]; slot11 reserved, never touched natively),
	//  then the state-1 gate. State 1 (gate pop(1)): when
	//  params+0x74 is set, quat1 = axis-angle quat of the
	//  node's converted right vector (tBuiltin GetRightVector
	//  @487EB0 -> ConvertDirectionToWorldSpace @88C9C0 with
	//  the {0,0,0,right} buffer) at pi/4 (sin/cos @465AA0/
	//  @4659A0 of 0x3F490FDB, epsilon-snapped), else quat1 =
	//  the params+0x78 quat (@0x7B56FC copy, straight to the
	//  transition block). State 2 enters at gate pop(2);
	//  states 1/2 then run the expanded SSE Hamilton product
	//  @0x7B548F-@0x7B56FA, slot quat0 (x) slot quat1 back
	//  into slot quat1 (QuatMul above). Transition block
	//  @0x7B573C: while slot8 != 1.0f, go to the slerp block
	//  (slot8 = clamp01(slot9/slot10), slerp quat0 -> quat1 by
	//  slot8 @46C070, SetWorldOrient @88E660 the result, then
	//  gate pop(3)); at slot8 == 1.0f install
	//  @0x7B51A0 -> Handler_7B4900 (@48CDF0, field_4=-1,
	//  dummy GlobalScriptsArray[318]) when params+0x74 is
	//  set, else @0x7B51A0 -> Handler_7B4950, bailing through
	//  gate pop(6) / pop(7) respectively (only result 1
	//  returns quietly, everything else pop-exits). States
	//  4/5 enter at gate pop(5) into the transition block.
	//  State 3 (gate pop(3)), and the slerp fallthrough:
	//  slot9 += Scene::TimePassed ([0xA3DCC4]), state = 4,
	//  frame-wait deadline TotalFrames+1 when SceneTimeSynced
	//  ([0xA3DCE4]) else NewFrameNumber+1 ([0xA3DCE0]).
	//  The full dispatch/gate/math structure is decoded
	//  above; null guards are port-side.
	static void Handler_7B51A0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params =
			(node && node->m_Parameters) ? node->m_Parameters : nullptr;
		auto slotF = [&](int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		int result = 0;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(12);
			int orient[4] = {0, 0, 0, 0};
			if (node)
				node->GetWorldOrient(orient);
			for (int i = 0; i < 4; ++i)
				thread->CurrentLocalSlot(i) = orient[i];
			slotF(4) = 0.0f;
			slotF(5) = 0.0f;
			slotF(6) = 0.0f;
			slotF(7) = 1.0f;
			slotF(8) = 0.0f;
			slotF(9) = 0.0f;
			slotF(10) = 0.25f;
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

		case 6:
			goto GATE6;

		case 7:
			goto GATE7;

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

		if (params && params[0x74 / sizeof(uint32_t)] != 0)
		{
			Vector4f rightVec{};
			if (tBuiltin)
				tBuiltin->GetRightVector(rightVec);
			int conv[6] = {
				0, 0, 0,
				*(const int*)&rightVec.x,
				*(const int*)&rightVec.y,
				*(const int*)&rightVec.z,
			};
			if (node)
				node->ConvertDirectionToWorldSpace(conv);
			const float axis[3] = {
				*(const float*)&conv[0],
				*(const float*)&conv[1],
				*(const float*)&conv[2],
			};
			const float sinSnap = SnapEps(Helper_465AA0(0.7853981853f));
			const float cosSnap = SnapEps(Helper_4659A0(0.7853981853f));
			slotF(4) = axis[0] * sinSnap;
			slotF(5) = axis[1] * sinSnap;
			slotF(6) = axis[2] * sinSnap;
			slotF(7) = cosSnap;
		}
		else
		{
			if (params)
			{
				for (int i = 0; i < 4; ++i)
					slotF(4 + i) = *(const float*)&params[(0x78 + i * 4) / sizeof(uint32_t)];
			}
			goto TRANSITION;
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
			float q0[4], q1[4], product[4];
			for (int i = 0; i < 4; ++i)
			{
				q0[i] = slotF(i);
				q1[i] = slotF(4 + i);
			}
			QuatMul(q0, q1, product);
			for (int i = 0; i < 4; ++i)
				slotF(4 + i) = product[i];
		}

	TRANSITION:
		if (slotF(8) != 1.0f)
			goto SLERP;
		if (params && params[0x74 / sizeof(uint32_t)] != 0)
		{
			thread->StoreMethodInformation(&Handler_7B51A0, -1, &Handler_7B4900,
				node, (Scriptbaked*)GlobalScriptsArray[318]);
			goto GATE6;
		}
		thread->StoreMethodInformation(&Handler_7B51A0, -1, &Handler_7B4950,
			node, (Scriptbaked*)GlobalScriptsArray[318]);
		goto GATE7;

	SLERP:
		slotF(8) = Clamp01(slotF(9) / slotF(10));
		{
			float q0[4], q1[4];
			for (int i = 0; i < 4; ++i)
			{
				q0[i] = slotF(i);
				q1[i] = slotF(4 + i);
			}
			Helper_46C070(q0, q1, slotF(8));
			if (node)
				node->SetWorldOrient(*reinterpret_cast<Orientation*>(q1));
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

		slotF(9) += Scene::TimePassed;
		thread->GetCurrentStackElement()->m_Current = 4;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	GATE5:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto TRANSITION;

	GATE6:
		if (!thread->HasCallStackRef())
			goto POP_EXIT;
		result = thread->PopFromStackAndSetCurrent(6);
		if (result != 1)
			goto POP_EXIT;
		return;

	GATE7:
		if (!thread->HasCallStackRef())
			goto POP_EXIT;
		result = thread->PopFromStackAndSetCurrent(7);
		if (result == 1)
			return;

	POP_EXIT:
		for (int i = 0; i < 12; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("target_dummy_root", "Node", false, true);

		//  *(inst+0x60) = @0x7B47D0 (objdump in Create @0x7B5A5B).
		inst->SetField60(&Handler_7B47D0);

		inst->AddMember(0x373, (char*)"19", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x2a8, (char*)"9", 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0xf5, nullptr, 0);
		inst->AddMember(0x698, nullptr, 0);
		inst->AddMember(0x625, nullptr, 0);
		inst->AddMember(0x7d7, nullptr, 0);
		inst->AddMember(0x7d8, nullptr, 0);
		inst->AddMember(0x7d9, nullptr, 0);
		inst->AddMember(0x7da, nullptr, 0);
		inst->AddMember(0x7db, nullptr, 0);
		inst->AddMember(0x7dc, nullptr, 0);
		inst->AddMember(0x7dd, nullptr, 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x7de, (char*)"true", 0);
		inst->AddMember(0x7df, (char*)"true", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x7e0, (char*)"true", 0);
		inst->AddMember(0x7e1, (char*)"true", 0);
		inst->AddMember(0x7e2, (char*)"true", 0);
		inst->AddMember(0x7e3, (char*)"true", 0);
		inst->AddMember(0x7e4, (char*)"true", 0);
		inst->AddMember(0x9b, nullptr, 0);
		inst->AddMember(0x7e5, (char*)"true", 0);
		inst->AddMember(0x7e6, (char*)"true", 0);
		inst->AddMember(0x7e7, (char*)"true", 0);
		inst->AddMember(0x7e8, nullptr, 0);
		inst->AddMember(0x7e9, nullptr, 0);
		inst->AddMember(0x7ea, nullptr, 0);

		//  Method registrations in Create (objdump): 0xD7
		//  (thread @7B4950, state @7B4F90), 0x13A (@7B47D0/
		//  @7B4EE0), 0x161 (@7B47D0/@7B4840), 0x1F4 (@7B47D0/
		//  @7B48C0), 0x1F5 (@7B47D0/@7B48E0), 0x1FB (@7B4900/
		//  @7B4F60), 0x1FC (@7B4950/@7B49C0).
		inst->AddMethod(0xd7, &Handler_7B4950, &State_7B4F90);
		inst->AddMethod(0x13a, &Handler_7B47D0, &State_7B4EE0);
		inst->AddMethod(0x161, &Handler_7B47D0, &State_7B4840);
		inst->AddMethod(0x1f4, &Handler_7B47D0, &State_7B48C0);
		inst->AddMethod(0x1f5, &Handler_7B47D0, &State_7B48E0);
		inst->AddMethod(0x1fb, &Handler_7B4900, &State_7B4F60);
		inst->AddMethod(0x1fc, &Handler_7B4950, &State_7B49C0);

		//  Local registrations in Create (objdump):
		//  (@7B47D0, null), (@7B4900, null), (@7B4950, null),
		//  (@7B51A0, tQUATERNION [0xA3CE98]) x2,
		//  (@7B51A0, tNUMBER [0xA3CEC0]) x4.
		inst->AddLocal(&Handler_7B47D0, nullptr);
		inst->AddLocal(&Handler_7B4900, nullptr);
		inst->AddLocal(&Handler_7B4950, nullptr);
		inst->AddLocal(&Handler_7B51A0, tQUATERNION);
		inst->AddLocal(&Handler_7B51A0, tQUATERNION);
		inst->AddLocal(&Handler_7B51A0, tNUMBER);
		inst->AddLocal(&Handler_7B51A0, tNUMBER);
		inst->AddLocal(&Handler_7B51A0, tNUMBER);
		inst->AddLocal(&Handler_7B51A0, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

target_dummy_root::Create();
