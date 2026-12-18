//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x686420, Handler_6839F0 @0x6839F0 (field_60; methods
//    0x13A/0x161/0x1E7/0x515/0x516), Handler_6860B0 @0x6860B0
//    (method 0x39B), State_685AA0 @0x685AA0 (0x13A), State_6863E0
//    @0x6863E0 (0x161), State_683A60 @0x683A60 (0x1E7), State_686390
//    @0x686390 (0x39B), State_683A70 @0x683A70 (0x515), State_683AA0
//    @0x683AA0 (0x516), Local_685B10 @0x685B10 (per-effect dispatcher
//    installed by Handler_6860B0), plus unregistered helpers
//    Helper_6857D0 @0x6857D0, Helper_683AD0 @0x683AD0, Helper_683C40
//    @0x683C40, Helper_683EE0 @0x683EE0, Helper_684200 @0x684200,
//    Helper_6842F0 @0x6842F0, Helper_684460 @0x684460 and
//    Helper_684D30 @0x684D30.
//
//  Generic object effect: a 66-member effect node. Handler_6839F0
//  is the park handler; method 0x161 installs Handler_6860B0 when
//  params+0xDC is set. Handler_6860B0 resolves the effect target
//  (params+0xE0) from params+0x44, snapshots its pos/orient into
//  params+0x10C/+0x118, pushes Local_685B10 when the target LOD is
//  below 7, else parks. Local_685B10 animates the target when
//  params+0x1C is set (journals 0x34..0x3C, resolves a successor
//  target through params+0x34/@0x629A10, sleeps params+0x24 when
//  positive), then runs the enabled sub-effects: Helper_683AD0
//  (0x28 opacity pulse, params+0x2C), Helper_683EE0 (fade mode in
//  params+0xF0, params+0x48), Helper_684200 (texture frame advance
//  property 0x2D, params+0x64), Helper_684460 (orbit offset,
//  params+0x80), Helper_6842F0 (sinusoidal x sway, params+0x70),
//  Helper_684D30 (axis-angle orientation spin, params+0x9C) and
//  Helper_683C40 (camera-distance opacity clamp, params+0xC8).
//  Null guards are port-side (native dereferences directly).
class generic_object_effect : public Scriptbaked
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

	//  Purpose: float sine polynomial (@0x465AA0; bird_aictrl
	//  Helper_465AA0 copy): sign/fold by pi, tiny-angle shortcut,
	//  else sign * r * poly(r^2).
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
	//  sine leaf above (bird_aictrl Helper_4659A0 copy).
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Purpose: native pair helper @0x629A10 (HUD_combo_reaction_sign
	//  Pair_629A10 copy): pair[0] = pair[1], or pair[1]->m_NextSibling
	//  when pair[1] is named "NodeCursor"; null input yields 0.
	static void Pair_629A10(ScriptThread*, int pair[2])
	{
		if (!pair)
			return;
		Node* const input = (Node*)(uintptr_t)(uint32_t)pair[1];
		if (!input)
		{
			pair[0] = 0;
			return;
		}
		const char* const name = input->GetName();
		if (name && std::strcmp(name, "NodeCursor") == 0)
			pair[0] = (int)(uintptr_t)input->m_NextSibling;
		else
			pair[0] = pair[1];
	}

	//  Purpose: frame-wait tail (native @0x6862BA/@0x686340 blocks):
	//  wait on Scene::TotalFrames + 1 (@A3DCE4) when the thread is
	//  scene-time synced, else Scene::NewFrameNumber + 1 (@A3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: direct-send journal (@0x869E60) with a negative
	//  synthetic property id and an optional args slot
	//  (HUD_combo_reaction_sign DirectSend_869E60 precedent).
	static void DirectSend_869E60(Node* node, const int propertyId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyId, args);
	}

	//  Purpose: rotate a 3-vector by a quaternion (Orientation
	//  w/x/y/z): v + 2*cross(q.xyz, cross(q.xyz, v) + q.w*v). Used
	//  by Helper_684460's orbit branch (the native SSE expansion of
	//  the same formula).
	static void RotateVecByQuat(const Orientation& q, float v[3])
	{
		if (!v)
			return;
		const float tx = 2.0f * (q.y * v[2] - q.z * v[1]);
		const float ty = 2.0f * (q.z * v[0] - q.x * v[2]);
		const float tz = 2.0f * (q.x * v[1] - q.y * v[0]);
		v[0] += q.w * tx + (q.y * tz - q.z * ty);
		v[1] += q.w * ty + (q.z * tx - q.x * tz);
		v[2] += q.w * tz + (q.x * ty - q.y * tx);
	}

	//  Purpose: Hamilton product of two quaternions (w/x/y/z):
	//  the composition Helper_684D30 applies when params+0xA0 is
	//  set (native SSE expansion).
	static Orientation MultiplyQuat(const Orientation& a, const Orientation& b)
	{
		Orientation r;
		r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
		r.x = a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y;
		r.y = a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x;
		r.z = a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w;
		return r;
	}

	//  Purpose: park handler @0x6839F0 (field_60; thread handler for
	//  methods 0x13A/0x161/0x1E7/0x515/0x516): state 0 falls straight
	//  into the park epilogue, states 1/2 gate
	//  PopFromStackAndSetCurrent(2) when a saved callstack ref
	//  exists, any other state pops the callstack. No
	//  AdjustStackSize and no stack-size decrement. Park epilogue:
	//  state 1, Sleeping set / SleepRealTime cleared, scene time
	//  read, sleep until -1.
	static void Handler_6839F0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x683A60, objdump):
	//  bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x683a60 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_683A60(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x515 (@0x683A70, objdump):
	//  journal 6 on the current node, params+0x2C = 0. Decrease tail.
	static void State_683A70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(6);
		node->m_Parameters[0x2C / sizeof(uint32_t)] = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x516 (@0x683AA0, objdump):
	//  journal 6 on the current node, params+0x2C = 1. Decrease tail.
	static void State_683AA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(6);
		node->m_Parameters[0x2C / sizeof(uint32_t)] = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: usability probe @0x6857D0 (called by State_685AA0
	//  with an out slot): snapshotting pos (journal 0x3E, into
	//  params+0x10C) and orient (journal 0x3F, into params+0x118),
	//  SetScriptPriority(3), SetTraverseDistance(params+0x30 +
	//  10.0f), SetFlags((flags & 0xFFD) | 2); journal 0x33 and
	//  params+0xE0 = parent when params+0x18 is set, else this node.
	//  Out = 0 unless params+0x3C > 0, params+0x34 < params+0x38,
	//  the params+0x18/params+0x2C/"opacity" and
	//  params+0x1C/params+0x64/"active_texture_set" gates pass
	//  (@0x86A0E0 HasProperty), params+0x68/+0x78/+0x88 are > 0 and
	//  params+0xCC > params+0xD0; then params+0xD8 = 1/(CC-D0)
	//  (journal 0x31), optionally jitter params+0x104 with a
	//  Rand_number (@0x484FA0, journal 0x3C), and when params+0xC0
	//  is set direct-send -4 to the Cache params+0x298 node
	//  (@0x869E60 with {node}; a callstack ref leaves out unset).
	//  Otherwise out = 1.
	static void Helper_6857D0(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		uint32_t* const params = node->m_Parameters;
		auto paramF = [&](int byteOff) -> float& { return *(float*)&params[byteOff / sizeof(uint32_t)]; };

		{
			Vector4f pos;
			node->GetPos(pos);
			node->_86B4B0(0x3E);
			params[0x10C / sizeof(uint32_t)] = *(const uint32_t*)&pos.x;
			params[0x110 / sizeof(uint32_t)] = *(const uint32_t*)&pos.y;
			params[0x114 / sizeof(uint32_t)] = *(const uint32_t*)&pos.z;
		}
		{
			Orientation orient;
			node->GetOrient(orient);
			node->_86B4B0(0x3F);
			params[0x118 / sizeof(uint32_t)] = *(const uint32_t*)&orient.w;
			params[0x11C / sizeof(uint32_t)] = *(const uint32_t*)&orient.x;
			params[0x120 / sizeof(uint32_t)] = *(const uint32_t*)&orient.y;
			params[0x124 / sizeof(uint32_t)] = *(const uint32_t*)&orient.z;
		}

		node->SetScriptPriority(3);
		node->SetTraverseDistance(paramF(0x30) + 10.0f);
		node->SetFlags((int)((node->m_Flags.m_Flags & 0xFFD) | 2));

		node->_86B4B0(0x33);
		params[0xE0 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)(params[0x18 / sizeof(uint32_t)] != 0 ? node->m_Parent : node);

		auto fail = [&]() { *out = 0; };
		if (!(paramF(0x3C) > 0.0f))
		{
			fail();
			return;
		}
		if (!(paramF(0x34) < paramF(0x38)))
		{
			fail();
			return;
		}

		Node* const target = ParamNode(node, 0xE0);
		auto hasProperty = [&](Node* owner, const char* name) -> bool
		{
			if (!owner)
				return false;
			int hasArgs[2] = {0, (int)(uintptr_t)name};
			owner->HasProperty(hasArgs);
			return hasArgs[0] != 0;
		};

		if (params[0x1C / sizeof(uint32_t)] == 0 && params[0x2C / sizeof(uint32_t)] != 0 &&
		    !hasProperty(target, "opacity"))
		{
			fail();
			return;
		}
		if (params[0x1C / sizeof(uint32_t)] == 0 && params[0x64 / sizeof(uint32_t)] != 0 &&
		    !hasProperty(target, "active_texture_set"))
		{
			fail();
			return;
		}
		if (!(paramF(0x68) > 0.0f) || !(paramF(0x78) > 0.0f) || !(paramF(0x88) > 0.0f))
		{
			fail();
			return;
		}
		if (!(paramF(0xCC) > paramF(0xD0)))
		{
			fail();
			return;
		}

		node->_86B4B0(0x31);
		paramF(0xD8) = 1.0f / (paramF(0xCC) - paramF(0xD0));

		if (paramF(0xAC) > 0.0f && paramF(0x104) != 0.0f)
		{
			float rnd = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&rnd);
			node->_86B4B0(0x3C);
			paramF(0x104) = paramF(0xB0) * rnd + paramF(0xAC);
		}

		if (params[0xC0 / sizeof(uint32_t)] != 0)
		{
			if (Node* const cached = ParamNode(CacheScriptNode, 0x298))
			{
				int slot = (int)(uintptr_t)node;
				DirectSend_869E60(cached, -4, &slot);
				if (thread && thread->HasCallStackRef())
					return;
			}
		}

		*out = 1;
	}

	//  Purpose: paired state for method 0x13A (@0x685AA0, objdump):
	//  Helper_6857D0(thread, &out); journal 0x32 on the current
	//  node; params+0xDC = (out != 0). Decrease tail.
	static void State_685AA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int out = 0;
		Helper_6857D0(thread, &out);
		if (node)
			node->_86B4B0(0x32);
		if (node && node->m_Parameters)
			node->m_Parameters[0xDC / sizeof(uint32_t)] = (out != 0) ? 1 : 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: opacity-pulse sub-effect @0x683AD0 (called by
	//  Local_685B10 when params+0x2C is set, with a null second
	//  argument): when the node's LOD distance (@0x493F70) exceeds
	//  params+0x30, set property 0x28 = params+0x38 on the
	//  params+0xE0 target and params+0xE8 = 0.5f/params+0x3C
	//  (journal 0x35). Else advance params+0xE8 by
	//  dt ([0x134] = Scene::TimePassed) * pi * params+0x3C (0 when
	//  params+0x40 is set, else clamped 0..10 by params+0x40 *
	//  LOD distance), wrap it by pi while above pi (journal 0x35),
	//  and publish params+0x34 + (params+0x38-params+0x34) *
	//  |sin(params+0xE8)| (@0x465AA0) at property 0x28.
	static void Helper_683AD0(ScriptThread*, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto paramF = [&](int byteOff) -> float& { return *(float*)&params[byteOff / sizeof(uint32_t)]; };
		Node* const target = ParamNode(node, 0xE0);

		if (node->GetLodDistance() > paramF(0x30))
		{
			if (target)
				target->CallPropertySetter(0x28, &paramF(0x38));
			node->_86B4B0(0x35);
			paramF(0xE8) = 0.5f / paramF(0x3C);
			return;
		}

		float step = paramF(0x3C);
		if (paramF(0x40) != 0.0f)
		{
			step = paramF(0x3C) + paramF(0x40) * node->GetLodDistance();
			if (step < 0.0f)
				step = 0.0f;
			if (step > 10.0f)
				step = 10.0f;
		}

		node->_86B4B0(0x35);
		paramF(0xE8) += paramF(0x134) * 3.1415927410125732f * step;
		while (paramF(0xE8) > 3.1415927410125732f)
		{
			node->_86B4B0(0x35);
			paramF(0xE8) -= 3.1415927410125732f;
		}

		float sinValue = Helper_465AA0(paramF(0xE8));
		if (sinValue < 0.0f)
			sinValue = -sinValue;
		const float value = paramF(0x34) + (paramF(0x38) - paramF(0x34)) * sinValue;
		if (target)
			target->CallPropertySetter(0x28, &value);
	}

	//  Purpose: camera-distance opacity sub-effect @0x683C40
	//  (called by Local_685B10 when params+0xC8 is set): distance
	//  between the camera's world orient (@0x88CA80) and the
	//  target's world orient (xyz); with params+0xD4 set, opacity
	//  is 0 below params+0xD0, 1 above params+0xCC, else
	//  (dist-D0)*params+0xD8; without it, 1 below D0, 0-value above
	//  CC, else 1-(dist-D0)*D8. Published at property 0x28 on the
	//  target, clamped below at 0.14f ([0x9BE5C4]). Bailouts on a
	//  saved callstack ref once the distance is computed.
	static void Helper_683C40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto paramF = [&](int byteOff) -> float& { return *(float*)&params[byteOff / sizeof(uint32_t)]; };
		Node* const target = ParamNode(node, 0xE0);
		if (!target)
			return;

		Vector4f camPos(0.0f, 0.0f, 0.0f, 0.0f);
		Vector4f targetPos(0.0f, 0.0f, 0.0f, 0.0f);
		if (Entity* const scene = node->GetScene())
		{
			//  Camera derives from Node at offset 0; read it through
			//  a Node* slot (Camera is not complete in this TU).
			Node* cameraNode = nullptr;
			((Node*)scene)->GetCurrentCamera((Camera**)&cameraNode);
			if (cameraNode)
				cameraNode->GetWorldPos(camPos);
		}
		target->GetWorldPos(targetPos);

		const float dx = camPos.x - targetPos.x;
		const float dy = camPos.y - targetPos.y;
		const float dz = camPos.z - targetPos.z;
		const float distance = sqrtf(dx * dx + dy * dy + dz * dz);
		if (thread && thread->HasCallStackRef())
			return;

		float opacity = 0.0f;
		if (params[0xD4 / sizeof(uint32_t)] != 0)
		{
			if (paramF(0xD0) > distance)
				opacity = 0.0f;
			else if (distance > paramF(0xCC))
				opacity = 1.0f;
			else
				opacity = (distance - paramF(0xD0)) * paramF(0xD8);
		}
		else
		{
			if (paramF(0xD0) > distance)
				opacity = 1.0f;
			else if (distance > paramF(0xCC))
				opacity = 0.0f;
			else
				opacity = 1.0f - (distance - paramF(0xD0)) * paramF(0xD8);
		}

		target->CallPropertySetter(0x28, &opacity);
		float readBack = opacity;
		target->GetScriptEntityPropertyValue(0x28, (uint8_t*)&readBack);
		if (readBack < 0.14f)
		{
			const float clamped = 0.14f;
			target->CallPropertySetter(0x28, &clamped);
		}
	}

	//  Purpose: fade-mode sub-effect @0x683EE0 (called by
	//  Local_685B10 when params+0x48 is set): mode params+0xF0.
	//  Mode 3/2 ease property 0x28 between params+0x34/+0x38 by
	//  params+0xEC (journals 0x36/0x37) and advance EC by
	//  dt*params+0x3C; past 1.0f they reset the mode (3->0 with
	//  EC = params+0x54*rand+params+0x50, 2->1 with EC =
	//  params+0x5C*rand+params+0x58; Rand_number @0x484FA0). Modes
	//  1/0 publish params+0x38/+0x34, decrease EC by dt and, at 0,
	//  switch mode (1->0 or 3 by params+0x4C, 0->1 or 2) with the
	//  same random EC restart (journal 0x36) or EC = 0.
	static void Helper_683EE0(ScriptThread*, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto paramF = [&](int byteOff) -> float& { return *(float*)&params[byteOff / sizeof(uint32_t)]; };
		auto paramI = [&](int byteOff) -> int& { return *(int*)&params[byteOff / sizeof(uint32_t)]; };
		Node* const target = ParamNode(node, 0xE0);
		auto publish = [&](const float value)
		{
			if (target)
				target->CallPropertySetter(0x28, &value);
		};
		auto randomRestart = [&](const float mul, const float add)
		{
			float rnd = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&rnd);
			node->_86B4B0(0x36);
			paramF(0xEC) = mul * rnd + add;
		};

		switch (paramI(0xF0))
		{
		case 3:
		{
			const float value = (1.0f - paramF(0xEC)) * paramF(0x38) + paramF(0x34) * paramF(0xEC);
			publish(value);
			node->_86B4B0(0x36);
			paramF(0xEC) += paramF(0x134) * paramF(0x3C);
			if (paramF(0xEC) <= 1.0f)
				return;
			node->_86B4B0(0x37);
			paramI(0xF0) = 0;
			randomRestart(paramF(0x54), paramF(0x50));
			return;
		}
		case 2:
		{
			const float value = (1.0f - paramF(0xEC)) * paramF(0x34) + paramF(0x38) * paramF(0xEC);
			publish(value);
			node->_86B4B0(0x36);
			paramF(0xEC) += paramF(0x134) * paramF(0x3C);
			if (paramF(0xEC) <= 1.0f)
				return;
			node->_86B4B0(0x37);
			paramI(0xF0) = 1;
			randomRestart(paramF(0x5C), paramF(0x58));
			return;
		}
		case 1:
		{
			publish(paramF(0x38));
			node->_86B4B0(0x36);
			paramF(0xEC) -= paramF(0x134);
			if (paramF(0xEC) < 0.0f)
				return;
			node->_86B4B0(0x37);
			if (params[0x4C / sizeof(uint32_t)] != 0)
			{
				paramI(0xF0) = 0;
				randomRestart(paramF(0x54), paramF(0x50));
			}
			else
			{
				paramI(0xF0) = 3;
				node->_86B4B0(0x36);
				paramF(0xEC) = 0.0f;
			}
			return;
		}
		case 0:
		{
			publish(paramF(0x34));
			node->_86B4B0(0x36);
			paramF(0xEC) -= paramF(0x134);
			if (paramF(0xEC) < 0.0f)
				return;
			node->_86B4B0(0x37);
			if (params[0x4C / sizeof(uint32_t)] != 0)
			{
				paramI(0xF0) = 1;
				randomRestart(paramF(0x5C), paramF(0x58));
			}
			else
			{
				paramI(0xF0) = 2;
				node->_86B4B0(0x36);
				paramF(0xEC) = 0.0f;
			}
			return;
		}
		default:
			return;
		}
	}

	//  Purpose: texture-frame sub-effect @0x684200 (called by
	//  Local_685B10 when params+0x64 is set): advance params+0xF4
	//  by dt*params+0x68 (journal 0x38); while it exceeds 1.0f,
	//  decrement it, read property 0x2D (current frame) and 0x2E
	//  (frame count) on the params+0xE0 target (@0x86A6A0),
	//  increment the frame wrapping at the count; write the frame
	//  back (property 0x2D) when it changed.
	static void Helper_684200(ScriptThread*, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto paramF = [&](int byteOff) -> float& { return *(float*)&params[byteOff / sizeof(uint32_t)]; };
		Node* const target = ParamNode(node, 0xE0);
		if (!target)
			return;

		node->_86B4B0(0x38);
		paramF(0xF4) += paramF(0x134) * paramF(0x68);

		int frame = 0;
		target->GetScriptEntityPropertyValue(0x2D, (uint8_t*)&frame);
		while (paramF(0xF4) > 1.0f)
		{
			node->_86B4B0(0x38);
			paramF(0xF4) -= 1.0f;
			int count = 0;
			target->GetScriptEntityPropertyValue(0x2E, (uint8_t*)&count);
			++frame;
			if (frame >= count)
				frame = 0;
		}

		int current = 0;
		target->GetScriptEntityPropertyValue(0x2D, (uint8_t*)&current);
		if (current != frame)
			target->CallPropertySetter(0x2D, &frame);
	}

	//  Purpose: sinusoidal-sway sub-effect @0x6842F0 (called by
	//  Local_685B10 when params+0x70 is set): advance params+0xF8
	//  by dt*pi*params+0x78 (journal 0x39), wrapping at 2pi
	//  ([0x9B37CC]); SetPos on the params+0xE0 target to
	//  {params+0x10C + sin(params+0xF8)*params+0x74 + pos.x,
	//  params+0x110, params+0x114 + pos.z} (@0x465AA0).
	static void Helper_6842F0(ScriptThread*, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto paramF = [&](int byteOff) -> float& { return *(float*)&params[byteOff / sizeof(uint32_t)]; };
		Node* const target = ParamNode(node, 0xE0);
		if (!target)
			return;

		node->_86B4B0(0x39);
		paramF(0xF8) += paramF(0x134) * 3.1415927410125732f * paramF(0x78);
		while (paramF(0xF8) > 6.2831854820251465f)
		{
			node->_86B4B0(0x39);
			paramF(0xF8) -= 6.2831854820251465f;
		}

		const float sway = Helper_465AA0(paramF(0xF8)) * paramF(0x74);
		Vector4f targetPos;
		target->GetPos(targetPos);
		target->SetPos(Vector4f(paramF(0x10C) + sway + targetPos.x,
		                        paramF(0x110), paramF(0x114) + targetPos.z, 0.0f));
	}

	//  Purpose: orbit sub-effect @0x684460 (called by Local_685B10
	//  when params+0x80 is set): advance params+0xFC by
	//  dt*pi*params+0x88 (journal 0x3A), wrapping at 2pi. With
	//  params+0x94 set, build v = {sin(phase)*params+0x84 (when
	//  params+0x8C clear), cos(phase)*params+0x84 (when params+0x90
	//  clear), 0} (@0x465AA0/@0x4659A0), rotate it by this node's
	//  orient, add params+0x10C and SetPos ({r, 0}) on the target.
	//  Without it, each enabled axis writes an absolute target
	//  position: x = params+0x10C + sin*params+0x84 when
	//  params+0x8C clear, y = params+0x110 + cos*params+0x84 when
	//  params+0x90 clear (other components from the target pos).
	static void Helper_684460(ScriptThread*, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto paramF = [&](int byteOff) -> float& { return *(float*)&params[byteOff / sizeof(uint32_t)]; };
		Node* const target = ParamNode(node, 0xE0);
		if (!target)
			return;

		node->_86B4B0(0x3A);
		paramF(0xFC) += paramF(0x134) * 3.1415927410125732f * paramF(0x88);
		while (paramF(0xFC) > 6.2831854820251465f)
		{
			node->_86B4B0(0x3A);
			paramF(0xFC) -= 6.2831854820251465f;
		}

		if (params[0x94 / sizeof(uint32_t)] != 0)
		{
			float vec[3] = {0.0f, 0.0f, 0.0f};
			if (params[0x8C / sizeof(uint32_t)] == 0)
				vec[0] = Helper_465AA0(paramF(0xFC)) * paramF(0x84);
			if (params[0x90 / sizeof(uint32_t)] == 0)
				vec[1] = Helper_4659A0(paramF(0xFC)) * paramF(0x84);
			Orientation orient;
			node->GetOrient(orient);
			RotateVecByQuat(orient, vec);
			target->SetPos(Vector4f(paramF(0x10C) + vec[0],
			                        paramF(0x110) + vec[1], paramF(0x114) + vec[2], 0.0f));
			return;
		}

		if (params[0x8C / sizeof(uint32_t)] == 0)
		{
			Vector4f targetPos;
			target->GetPos(targetPos);
			target->SetPos(Vector4f(paramF(0x10C) + Helper_465AA0(paramF(0xFC)) * paramF(0x84),
			                        targetPos.y, targetPos.z, 0.0f));
		}
		if (params[0x90 / sizeof(uint32_t)] == 0)
		{
			Vector4f targetPos;
			target->GetPos(targetPos);
			target->SetPos(Vector4f(targetPos.x,
			                        paramF(0x110) + Helper_4659A0(paramF(0xFC)) * paramF(0x84),
			                        targetPos.z, 0.0f));
		}
	}

	//  Purpose: orientation-spin sub-effect @0x684D30 (called by
	//  Local_685B10 when params+0x9C is set): advance/wrap the
	//  phase params+0x100 (journals 0x3B/0x3C/0x3D, randomising
	//  params+0x104 via tBuiltin Rand_number @0x484FA0 and seeding
	//  params+0x108 from params+0xB4, clearing params+0x9C at the
	//  -2pi wrap), then build q1 = axis-angle(params+0x118 axis,
	//  params+0xA8 * -0.5f) (@0x4659A0/@0x465AA0), q2 = axis-angle
	//  on the unit axis selected by params+0xB8 (0=x, 1=y, 2=z) at
	//  amplitude (sin(params+0x100)*params+0x104 when params+0x104
	//  positive, else params+0x100) * -0.5f, and SetOrient
	//  (@0x88DB20) params+0xE0 to q2*q1 when params+0xA0 is set,
	//  else q1.
	static void Helper_684D30(ScriptThread*, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto paramF = [&](int byteOff) -> float& { return *(float*)&params[byteOff / sizeof(uint32_t)]; };
		auto paramI = [&](int byteOff) -> int& { return *(int*)&params[byteOff / sizeof(uint32_t)]; };
		Node* const target = ParamNode(node, 0xE0);
		if (!target)
			return;

		if (paramF(0x108) > 0.0f)
		{
			node->_86B4B0(0x3D);
			paramF(0x108) -= paramF(0x134);
			if (paramF(0x108) < 0.0f)
			{
				node->_86B4B0(0x3D);
				paramF(0x108) = 0.0f;
			}
		}
		else
		{
			node->_86B4B0(0x3B);
			paramF(0x100) += paramF(0x134) * 3.1415927410125732f * paramF(0xA4);
			if (paramF(0x104) > 0.0f && paramF(0xB4) > 0.0f)
			{
				const float previous = paramF(0x100);
				if (previous < 1.5707963705062866f &&
				    paramF(0x100) > 1.5707963705062866f)
				{
					node->_86B4B0(0x3D);
					paramF(0x108) = paramF(0xB4);
				}
				else if (previous > 4.71238899230957f &&
				         paramF(0x100) < 4.71238899230957f)
				{
					node->_86B4B0(0x3D);
					paramF(0x108) = paramF(0xB4);
				}
			}
		}

		while (paramF(0x100) > 6.2831854820251465f)
		{
			node->_86B4B0(0x3B);
			paramF(0x100) -= 6.2831854820251465f;
			float rnd = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&rnd);
			node->_86B4B0(0x3C);
			paramF(0x104) = paramF(0xB0) * rnd + paramF(0xAC);
			if (paramF(0xB4) > 0.0f)
			{
				node->_86B4B0(0x3D);
				paramF(0x108) = paramF(0xB4);
				node->_86B4B0(0x22);
				params[0x9C / sizeof(uint32_t)] = 0;
			}
		}
		while (paramF(0x100) < -6.2831854820251465f)
		{
			node->_86B4B0(0x3B);
			paramF(0x100) += 6.2831854820251465f;
			float rnd = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&rnd);
			node->_86B4B0(0x3C);
			paramF(0x104) = paramF(0xB0) * rnd + paramF(0xAC);
			if (paramF(0xB4) > 0.0f)
			{
				node->_86B4B0(0x3D);
				paramF(0x108) = paramF(0xB4);
				node->_86B4B0(0x22);
				params[0x9C / sizeof(uint32_t)] = 0;
			}
		}

		const float halfAngle = paramF(0xA8) * -0.5f;
		const float sinHalf = Helper_465AA0(halfAngle);
		const float cosHalf = Helper_4659A0(halfAngle);
		Orientation q1;
		q1.w = cosHalf;
		q1.x = sinHalf * paramF(0x118);
		q1.y = sinHalf * paramF(0x11C);
		q1.z = sinHalf * paramF(0x120);

		const float amplitude = (paramF(0x104) > 0.0f)
			? Helper_465AA0(paramF(0x100)) * paramF(0x104)
			: paramF(0x100);
		const float halfAmplitude = amplitude * -0.5f;
		const float sinAmp = Helper_465AA0(halfAmplitude);
		const float cosAmp = Helper_4659A0(halfAmplitude);
		Orientation q2;
		switch (paramI(0xB8))
		{
		case 0:
			q2.w = cosAmp; q2.x = sinAmp; q2.y = 0.0f; q2.z = 0.0f;
			break;
		case 1:
			q2.w = cosAmp; q2.x = 0.0f; q2.y = sinAmp; q2.z = 0.0f;
			break;
		case 2:
			q2.w = cosAmp; q2.x = 0.0f; q2.y = 0.0f; q2.z = sinAmp;
			break;
		default:
			q2 = q1;
			break;
		}

		const Orientation finalOrient = (params[0xA0 / sizeof(uint32_t)] != 0)
			? MultiplyQuat(q2, q1)
			: q1;
		target->SetOrient(finalOrient);
	}

	//  Purpose: effect dispatcher @0x685B10 (pushed by
	//  Handler_6860B0; jump table states 0..11, one entity local).
	//  State 0 adjusts by 1 local; with params+0x1C clear it falls
	//  to the sub-effect chain. Else (journals 0x34..0x3C): advance
	//  params+0xE4 by dt*params+0x20; past 1.0f, snap the target
	//  pos/orient to params+0x10C/+0x118, publish property 0x28 =
	//  params+0x34 (and 0x2D = 0 when params+0x64), zero
	//  params+0xE4..+0x104 phase words, resolve the successor
	//  target from the old target's params+0x34 (@0x629A10 under
	//  Common, gate 1) or this node's params+0x44 word (gate 2),
	//  journal 0x33; sleep params+0x24 (state 3, SetSleepTime
	//  @0x48F2E0) when positive, else refresh target pos/orient
	//  (journals 0x3E/0x3F). Sub-effect chain (gates 5..11 in
	//  order): Helper_683AD0 when params+0x2C, Helper_683EE0 when
	//  params+0x48, Helper_684200 when params+0x64, Helper_684460
	//  when params+0x80, Helper_6842F0 when params+0x70,
	//  Helper_684D30 when params+0x9C, Helper_683C40 when
	//  params+0xC8. Release drops one stack word then pops.
	static void Local_685B10(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto paramF = [&](int byteOff) -> float& { return *(float*)&params[byteOff / sizeof(uint32_t)]; };
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto local = [&](int index) -> int& { return thread->StackSlotAt(localOffset + (unsigned int)index); };

		auto gate = [&](int words) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(words);
			if (r == -1)
				return -1;
			if (r == 1)
				return 1;
			return 0;
		};
		auto release = [&]()
		{
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gated = [&](int words) -> bool
		{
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

		const int state = (int)thread->GetCurrentStackElement()->m_Current;
		bool refreshed = false;
		if (state == 0)
		{
			thread->AdjustStackSize(1);
			if (params[0x1C / sizeof(uint32_t)] != 0)
			{
				node->_86B4B0(0x34);
				paramF(0xE4) = paramF(0x134) * paramF(0x20) + paramF(0xE4);
				if (paramF(0xE4) <= 1.0f)
				{
					refreshed = true;
				}
				else
				{
					Node* const target = ParamNode(node, 0xE0);
					if (target)
					{
						target->SetPos(Vector4f(paramF(0x10C), paramF(0x110), paramF(0x114), 0.0f));
						Orientation orient;
						orient.w = paramF(0x118);
						orient.x = paramF(0x11C);
						orient.y = paramF(0x120);
						orient.z = paramF(0x124);
						target->SetOrient(orient);
						target->CallPropertySetter(0x28, &paramF(0x34));
						if (params[0x64 / sizeof(uint32_t)] != 0)
						{
							const int zero = 0;
							target->CallPropertySetter(0x2D, &zero);
						}
					}
					node->_86B4B0(0x34); paramF(0xE4) = 0.0f;
					node->_86B4B0(0x35); paramF(0xE8) = 0.0f;
					node->_86B4B0(0x38); paramF(0xF4) = 0.0f;
					node->_86B4B0(0x39); paramF(0xF8) = 0.0f;
					node->_86B4B0(0x3A); paramF(0xFC) = 0.0f;
					node->_86B4B0(0x3B); paramF(0x100) = 0.0f;
					node->_86B4B0(0x3C); paramF(0x104) = 0.0f;
					{
						int pair[2] = {(int)params[0xE0 / sizeof(uint32_t)], 0};
						if (Node* const oldTarget = ParamNode(node, 0xE0))
						{
							pair[1] = oldTarget->m_Parameters ? (int)oldTarget->m_Parameters[0x34 / sizeof(uint32_t)] : 0;
						}
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Pair_629A10(thread, pair);
						local(0) = pair[0];
					}
					if (gated(1))
						return;
					if (local(0) != 0)
					{
						node->_86B4B0(0x33);
						params[0xE0 / sizeof(uint32_t)] = (uint32_t)local(0);
					}
					else
					{
						int pair[2] = {(int)ParamWord(node, 0x44), 0};
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Pair_629A10(thread, pair);
						node->_86B4B0(0x33);
						params[0xE0 / sizeof(uint32_t)] = (uint32_t)pair[0];
						if (gated(2))
							return;
					}
					if (paramF(0x24) > 0.0f)
					{
						thread->GetCurrentStackElement()->m_Current = 3;
						ScriptThread::CurrentScriptNode = node;
						thread->SetSleepTime(paramF(0x24), false);
						return;
					}
					if (gated(4))
						return;
					refreshed = true;
				}
			}
		}

		if (!refreshed && state != 3 && state != 4)
		{
			//  Native re-entry states 1/2/5..11 land on their gates
			//  and continue into the sub-effect chain below.
		}

		{
			Node* const target = ParamNode(node, 0xE0);
			if (target)
			{
				Vector4f pos;
				target->GetPos(pos);
				node->_86B4B0(0x3E);
				params[0x10C / sizeof(uint32_t)] = *(const uint32_t*)&pos.x;
				params[0x110 / sizeof(uint32_t)] = *(const uint32_t*)&pos.y;
				params[0x114 / sizeof(uint32_t)] = *(const uint32_t*)&pos.z;
				Orientation orient;
				target->GetOrient(orient);
				node->_86B4B0(0x3F);
				params[0x118 / sizeof(uint32_t)] = *(const uint32_t*)&orient.w;
				params[0x11C / sizeof(uint32_t)] = *(const uint32_t*)&orient.x;
				params[0x120 / sizeof(uint32_t)] = *(const uint32_t*)&orient.y;
				params[0x124 / sizeof(uint32_t)] = *(const uint32_t*)&orient.z;
			}
		}

		ScriptThread::CurrentScriptNode = node;
		if (params[0x2C / sizeof(uint32_t)] != 0)
		{
			Helper_683AD0(thread, nullptr);
			if (gated(5))
				return;
		}
		if (params[0x48 / sizeof(uint32_t)] != 0)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_683EE0(thread, nullptr);
			if (gated(6))
				return;
		}
		if (params[0x64 / sizeof(uint32_t)] != 0)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_684200(thread, nullptr);
			if (gated(7))
				return;
		}
		if (params[0x80 / sizeof(uint32_t)] != 0)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_684460(thread, nullptr);
			if (gated(8))
				return;
		}
		if (params[0x70 / sizeof(uint32_t)] != 0)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_6842F0(thread, nullptr);
			if (gated(9))
				return;
		}
		if (params[0x9C / sizeof(uint32_t)] != 0)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_684D30(thread, nullptr);
			if (gated(10))
				return;
		}
		if (params[0xC8 / sizeof(uint32_t)] == 0)
		{
			release();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_683C40(thread, nullptr);
		if (gated(11))
			return;
		release();
	}

	//  Purpose: target-resolution thread handler @0x6860B0 (method
	//  0x39B; jump table states 0..6, one entity local). State 0
	//  adjusts by 1 local; with params+0x1C set, resolves
	//  params+0xE0 from params+0x44 (@0x629A10 under Common, journal
	//  0x33, gate 1), snapshots the target pos/orient into
	//  params+0x10C/+0x118 (journals 0x3E/0x3F) and loops (gate 2):
	//  publish property 0x28 = params+0x34 on the target, resolve
	//  its successor from its params+0x34 (@0x629A10), repeat while
	//  non-null. Falls to journal 0x41: params+0x134 =
	//  Scene::TimePassed; when the target LOD (@0x501080) is below
	//  7, park in state 3 and PushToCallStack Local_685B10
	//  (@0x48E700, GlobalScriptsArray[241]); else park in state 5
	//  with a frame wait. Release drops one stack word then pops.
	static void Handler_6860B0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto local = [&](int index) -> int& { return thread->StackSlotAt(localOffset + (unsigned int)index); };

		auto gate = [&](int words) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(words);
			if (r == -1)
				return -1;
			if (r == 1)
				return 1;
			return 0;
		};
		auto release = [&]()
		{
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gated = [&](int words) -> bool
		{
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

		const int state = (int)thread->GetCurrentStackElement()->m_Current;
		if (state == 0)
		{
			thread->AdjustStackSize(1);
			if (params[0x1C / sizeof(uint32_t)] != 0)
			{
				int pair[2] = {(int)ParamWord(node, 0x44), 0};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Pair_629A10(thread, pair);
				node->_86B4B0(0x33);
				params[0xE0 / sizeof(uint32_t)] = (uint32_t)pair[0];
				if (gated(1))
					return;
				Node* const target = ParamNode(node, 0xE0);
				if (target)
				{
					Vector4f pos;
					target->GetPos(pos);
					node->_86B4B0(0x3E);
					params[0x10C / sizeof(uint32_t)] = *(const uint32_t*)&pos.x;
					params[0x110 / sizeof(uint32_t)] = *(const uint32_t*)&pos.y;
					params[0x114 / sizeof(uint32_t)] = *(const uint32_t*)&pos.z;
					Orientation orient;
					target->GetOrient(orient);
					node->_86B4B0(0x3F);
					params[0x118 / sizeof(uint32_t)] = *(const uint32_t*)&orient.w;
					params[0x11C / sizeof(uint32_t)] = *(const uint32_t*)&orient.x;
					params[0x120 / sizeof(uint32_t)] = *(const uint32_t*)&orient.y;
					params[0x124 / sizeof(uint32_t)] = *(const uint32_t*)&orient.z;
				}
				local(0) = (int)ParamWord(node, 0xE0);
			}
		}

		//  Native jump table @686368: states 3/4 (@68628E) gate on 4 and
		//  then park in state 5 with a frame wait; states 5/6 (@6862D5)
		//  gate on 6 and fall into the shared LOD tail. Without this
		//  dispatch every re-entry re-ran the effect loop below and spun
		//  until the invocation cap parked the thread.
		if (state == 3 || state == 4)
		{
			if (gated(4))
				return;
			thread->GetCurrentStackElement()->m_Current = 5;
			FrameWaitTail(thread);
			return;
		}
		if (state == 5 || state == 6)
		{
			if (gated(6))
				return;
		}
		else for (;;)
		{
			if (gated(2))
				return;
			if (local(0) == 0)
				break;
			Node* const target = (Node*)(uintptr_t)(uint32_t)local(0);
			//  Registry check (pointer comparisons only): the chain can hold
			//  stale node words.
			if (!Node::IsLiveRegisteredNode(target))
			{
				local(0) = 0;
				continue;
			}
			target->CallPropertySetter(0x28, &params[0x34 / sizeof(uint32_t)]);
			//  Native @686263-@68627E reads the successor from the node's
			//  sibling link ([target+0x34]); reading the target's parameter
			//  block there returned a self-reference and looped forever.
			int pair[2] = { 0, (int)(uintptr_t)target->m_NextSibling };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Pair_629A10(thread, pair);
			local(0) = pair[0];
		}

		node->_86B4B0(0x41);
		params[0x134 / sizeof(uint32_t)] = *(const uint32_t*)&Scene::TimePassed;
		{
			Node* const target = ParamNode(node, 0xE0);
			const int lod = target ? (int)target->GetLod() : 7;
			if (lod >= 7)
			{
				thread->GetCurrentStackElement()->m_Current = 5;
				FrameWaitTail(thread);
				return;
			}
		}
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->PushToCallStack(&Local_685B10, 0, node, (void*)GlobalScriptsArray[241]);
	}

	//  Purpose: paired state for method 0x39B (@0x686390, objdump):
	//  journal 0x41 on the current node, params+0x134 = *(float*)
	//  args, install the Handler_6860B0/Local_685B10 pair in phase
	//  0 (@0x48CE10) against GlobalScriptsArray[241]. Decrease tail.
	static void State_686390(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0x41);
		node->m_Parameters[0x134 / sizeof(uint32_t)] =
			args ? *(const uint32_t*)args : 0;
		thread->StoreMethodInformation(&Handler_6860B0, 0, &Local_685B10,
		                               node, (Scriptbaked*)GlobalScriptsArray[241]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x6863E0, objdump):
	//  when params+0xDC is set, install the Handler_6839F0/
	//  Handler_6860B0 pair in phase 0 (@0x48CE10) against
	//  GlobalScriptsArray[241]. Decrease tail.
	static void State_6863E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0xDC / sizeof(uint32_t)] != 0)
			thread->StoreMethodInformation(&Handler_6839F0, 0, &Handler_6860B0,
			                               node, (Scriptbaked*)GlobalScriptsArray[241]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("generic_object_effect", "Node", false, true);
		inst->AddMember(0x11f1, nullptr, 0);
		inst->AddMember(0x11f2, (char*)"false", 0);
		inst->AddMember(0x11f3, (char*)"false", 0);
		inst->AddMember(0x11f4, (char*)"1.000000", 0);
		inst->AddMember(0x11f5, (char*)"0.000000", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x11f6, (char*)"true", 0);
		inst->AddMember(0x7b5, (char*)"50.000000", 0);
		inst->AddMember(0x11f7, (char*)"0.250000", 0);
		inst->AddMember(0x11f8, (char*)"1.000000", 0);
		inst->AddMember(0x11f9, (char*)"1.000000", 0);
		inst->AddMember(0x11fa, (char*)"0.000000", 0);
		inst->AddMember(0x11fb, nullptr, 0);
		inst->AddMember(0x11fc, (char*)"false", 0);
		inst->AddMember(0x11fd, (char*)"true", 0);
		inst->AddMember(0x11fe, (char*)"0.000000", 0);
		inst->AddMember(0x11ff, (char*)"0.300000", 0);
		inst->AddMember(0x1200, (char*)"0.000000", 0);
		inst->AddMember(0x1201, (char*)"0.600000", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x1202, (char*)"false", 0);
		inst->AddMember(0x1203, (char*)"10.000000", 0);
		inst->AddMember(0x9b, nullptr, 0);
		inst->AddMember(0x1204, (char*)"false", 0);
		inst->AddMember(0x1205, (char*)"0.050000", 0);
		inst->AddMember(0x1206, (char*)"1.000000", 0);
		inst->AddMember(0xa3, nullptr, 0);
		inst->AddMember(0x1207, (char*)"false", 0);
		inst->AddMember(0x1208, (char*)"0.050000", 0);
		inst->AddMember(0x1209, (char*)"1.000000", 0);
		inst->AddMember(0x120a, (char*)"false", 0);
		inst->AddMember(0x120b, (char*)"false", 0);
		inst->AddMember(0x120c, (char*)"false", 0);
		inst->AddMember(0xab, nullptr, 0);
		inst->AddMember(0x120d, (char*)"false", 0);
		inst->AddMember(0x120e, (char*)"false", 0);
		inst->AddMember(0x120f, (char*)"0.200000", 0);
		inst->AddMember(0x1210, (char*)"0.000000", 0);
		inst->AddMember(0x1211, (char*)"0.000000", 0);
		inst->AddMember(0x1212, (char*)"0.000000", 0);
		inst->AddMember(0x1213, (char*)"0.000000", 0);
		inst->AddMember(0x1214, (char*)"0", 0);
		inst->AddMember(0x1215, nullptr, 0);
		inst->AddMember(0x1216, (char*)"false", 0);
		inst->AddMember(0x1217, nullptr, 0);
		inst->AddMember(0x1218, (char*)"false", 0);
		inst->AddMember(0x1219, (char*)"25.000000", 0);
		inst->AddMember(0x121a, (char*)"2.000000", 0);
		inst->AddMember(0x121b, (char*)"true", 0);
		inst->AddMember(0x11a3, nullptr, 0);
		inst->AddMember(0x97e, (char*)"true", 0);
		inst->AddMember(0x11a4, nullptr, 0);
		inst->AddMember(0x121c, (char*)"0.000000", 0);
		inst->AddMember(0x121d, (char*)"0.000000", 0);
		inst->AddMember(0x121e, (char*)"0.000000", 0);
		inst->AddMember(0x121f, (char*)"0", 0);
		inst->AddMember(0x1220, (char*)"0.000000", 0);
		inst->AddMember(0x1221, (char*)"0.000000", 0);
		inst->AddMember(0x1222, (char*)"0.000000", 0);
		inst->AddMember(0x1223, (char*)"0.000000", 0);
		inst->AddMember(0x1224, (char*)"0.000000", 0);
		inst->AddMember(0x1225, (char*)"0.000000", 0);
		inst->AddMember(0xa5c, nullptr, 0);
		inst->AddMember(0x7e9, nullptr, 0);
		inst->AddMember(0x1226, nullptr, 0);
		inst->AddMember(0x1227, (char*)"0.000000", 0);
		inst->SetField60(&Handler_6839F0);
		inst->AddMethod(0x13a, &Handler_6839F0, &State_685AA0);
		inst->AddMethod(0x161, &Handler_6839F0, &State_6863E0);
		inst->AddMethod(0x1e7, &Handler_6839F0, &State_683A60);
		inst->AddMethod(0x39b, &Handler_6860B0, &State_686390);
		inst->AddMethod(0x515, &Handler_6839F0, &State_683A70);
		inst->AddMethod(0x516, &Handler_6839F0, &State_683AA0);
		inst->AddLocal(&Handler_6839F0, nullptr);
		inst->AddLocal(&Handler_6860B0, tEntity);
		inst->AddLocal(&Local_685B10, tEntity);
		inst->CalculateSize();
		return inst;
	};
};

generic_object_effect::Create();
