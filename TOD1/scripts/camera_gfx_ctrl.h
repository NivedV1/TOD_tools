class camera_gfx_ctrl : public Scriptbaked
{
public:
	//  Purpose: sun-flare resolver @0x4B2CA0 (cdecl (thread, int* out);
	//  invoked by State_4B3D70 as a script-start probe): finds "Sun"
	//  (@0x9BE540) under the current node's scene (GetScene @88C570,
	//  FindNode_Impl @88EB60), journals _86B4B0(0xA) and stores it into
	//  params+0x34. When the thread's saved callstack ([thread+0x3C])
	//  is clear and the Sun node exists, repeats the find for
	//  "Sun_Flare" (@0x9BE534) under the Sun node with the same
	//  journal/store. Finally writes 1 to *out on a finished path
	//  (including the Sun-not-found case); *out is left untouched when
	//  the saved callstack is set.
	static void ResolveSunFlare_4B2CA0(ScriptThread* thread, int* out)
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

		Entity* scene = node->GetScene();
		Node* sun = findNode(scene ? (Node*)scene : nullptr, "Sun");
		node->_86B4B0(0xA);
		parameters[0x34 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)sun;
		if (thread->HasCallStackRef())
			return;
		if (!sun)
		{
			*out = 1;
			return;
		}
		Node* flare = findNode(sun, "Sun_Flare");
		node->_86B4B0(0xA);
		parameters[0x34 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)flare;
		if (thread->HasCallStackRef())
			return;
		*out = 1;
	}

	//  Purpose: park thread handler @0x4B29B0 (field_60; thread handler
	//  for methods 0x13A/0x13B/0x13C/0x1D7): like Lever_Root's
	//  Handler_728D10, with NO AdjustStackSize on state 0 and NO
	//  stack-size decrement on the pop paths. States 1/2 gate
	//  PopFromStackAndSetCurrent(2) @48E8F0 (-1 pops the callstack,
	//  1 returns); every other path parks: state=1, Sleeping set /
	//  SleepRealTime cleared, GetSceneTime, sleep deadline -1.
	static void Handler_4B29B0(ScriptThread* thread)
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

	//  Purpose: park thread handler @0x4B2B50 (thread handler for
	//  method 0x691; also pushed by the dispatcher local @4B2BC0):
	//  byte-identical park variant of Handler_4B29B0 (objdump: same
	//  dispatch, same gate pop(2), same park epilogue, no stack-size
	//  decrement).
	static void Handler_4B2B50(ScriptThread* thread)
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

	//  Purpose: dispatcher local @0x4B2BC0 (thread handler for method
	//  0x692; jump table @0x4B2C50): state 0 sets state=1 and
	//  PushToCallStack (@48E700) Handler_4B2B50 with argNumber 0, the
	//  current element's node and dummy = GlobalScriptsArray[193]
	//  ([0xA3BAA8]). States 1/2 gate pop(2), states 3/4 gate pop(4)
	//  (-1 pops the callstack, 1 is a plain return); both fall
	//  through to the epilogue @0x4B2C2D: state=3 and
	//  SetSleepTime(-1.0f, false) (@48F2E0, imm 0xBF800000).
	//  Default/state > 4 pops the callstack.
	static void Handler_4B2BC0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->PushToCallStack(&Handler_4B2B50, 0,
			                        thread->GetCurrentStackElement()->m_NodePtr,
			                        (void*)GlobalScriptsArray[193]);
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

	//  Purpose: paired state handler for method 0x13B (@0x4B2A20,
	//  objdump): reads property 0x372 (@86A6A0
	//  GetScriptEntityPropertyValue) on the node's parent
	//  ([node+0x40]), journals _86B4B0(0) on the node, stores the
	//  property word into params+0x04, then Decreases the state
	//  message count (@48CD50, ecx = thread reloaded). Runs when the
	//  0x13B message arrives on the node.
	static void State_4B2A20(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		int out = 0;
		if (node->m_Parent)
			node->m_Parent->GetScriptEntityPropertyValue(0x372, (uint8_t*)&out);
		node->_86B4B0(0);
		parameters[0x04 / sizeof(uint32_t)] = (uint32_t)out;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x13C (@0x4B2A60,
	//  objdump): builds pair = {0, params+0x34 word} under
	//  CommonScriptNode ([0xA3B590], CurrentScriptNode left set as
	//  native), clears pair[0] if the pair[1] node is tagged for
	//  unload (ScriptThread::ClearNodePairIfTaggedForUnload @629490),
	//  journals _86B4B0(0xA) on the node, stores pair[0] back to
	//  params+0x34, then Decreases. Runs when the 0x13C message
	//  arrives on the node.
	static void State_4B2A60(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		uint32_t pair[2] = {0, parameters[0x34 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(0xA);
		parameters[0x34 / sizeof(uint32_t)] = pair[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x1D7 (@0x4B2AC0,
	//  objdump): resolves the sun-flare node for this node --
	//  journals _86B4B0(0xA), clears params+0x34, calls GetScene
	//  (@88C570) on the node, FindNode_Impl (@88EB60) for "Sun"
	//  (@0x9BE540) on the scene, journals _86B4B0(0xA) into
	//  params+0x34; gated on thread+0x3C and on a non-null find,
	//  FindNode_Impl for "Sun_Flare" (@0x9BE534) on the Sun node,
	//  journals _86B4B0(0xA) into params+0x34. Always ends with
	//  DecreaseStateMessageCount.
	static void State_4B2AC0(ScriptThread* thread, void*)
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

		node->_86B4B0(0xA);
		parameters[0x34 / sizeof(uint32_t)] = 0;
		Entity* scene = node->GetScene();
		Node* found1 = findNode(scene ? (Node*)scene : nullptr, "Sun");
		node->_86B4B0(0xA);
		parameters[0x34 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found1;
		if (thread->HasCallStackRef() || !found1)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* found2 = findNode(found1, "Sun_Flare");
		node->_86B4B0(0xA);
		parameters[0x34 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found2;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x692 (@0x4B2C70,
	//  objdump): journals _86B4B0(8) on the current node, zeroes the
	//  float at params+0x24, then tail-Decreases the state message
	//  count (@48CD50). Runs when the 0x692 message arrives on the
	//  node (thread handler is the dispatcher local @4B2BC0).
	static void State_4B2C70(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(8);
		*(float*)&parameters[0x24 / sizeof(uint32_t)] = 0.0f;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x13A (@0x4B3D70,
	//  objdump): script-start probe -- calls ResolveSunFlare_4B2CA0
	//  (thread, &out); when out != 0, pairs this node's park handler
	//  @4B29B0 with the dispatcher local @4B2BC0 via
	//  StoreMethodInformation (@48CE10: field_4=0) on the node with
	//  this script (native pushes the script global [0xA3BAA8],
	//  resolved here by name as in camera_system). Always ends with
	//  DecreaseStateMessageCount. `out` is zero-initialized port-side;
	//  the native caller reads an uninitialized slot when the resolver
	//  bails on a set saved callstack.
	static void State_4B3D70(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;

		int out = 0;
		ResolveSunFlare_4B2CA0(thread, &out);
		if (out != 0)
		{
			thread->StoreMethodInformation(&Handler_4B29B0, 0, &Handler_4B2BC0,
			                               node,
			                               Scriptbaked::GetGlobalScriptByName("camera_gfx_ctrl"));
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: poll one entity property word as a float (@0x869E80
	//  thunk): forwards to Script->PollPropertyWord_869E80(node, id,
	//  &out); out zeroed first (camera_system PollWord_869E80
	//  precedent; native passes an uninitialized stack slot).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, float& out)
	{
		out = 0.0f;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (camera_system SendScript precedent).
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: quaternion multiply in (x,y,z,w) order (the expanded
	//  SSE sequence in Helper_4B2D30): out = a * b, Hamilton product.
	//  Pure math leaf used by RotateVec_4B2D30.
	static void MulQuat4(const float a[4], const float b[4], float out[4])
	{
		out[0] = a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1];
		out[1] = a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0];
		out[2] = a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3];
		out[3] = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];
	}

	//  Purpose: rotate the constant vector (0,0,1,0) by a world
	//  quaternion, exactly as the two expanded blocks in
	//  Helper_4B2D30 compute it (objdump/symbolic decode): normalize
	//  the raw quat q (x87 length order qx^2+qw^2+qz^2+qy^2,
	//  1.0f/len), tmp = vec * qn, res = tmp * qraw; out3 =
	//  res.xyz. Called twice per Helper_4B2D30 run (flare-parent
	//  world orient, then camera world orient).
	static void RotateVec_4B2D30(const float raw[4], float out3[3])
	{
		float len2 = raw[0] * raw[0] + raw[3] * raw[3];
		len2 += raw[2] * raw[2];
		len2 += raw[1] * raw[1];
		const float inv = 1.0f / sqrtf(len2);
		float qn[4];
		for (int i = 0; i < 4; ++i)
			qn[i] = raw[i] * inv;
		const float vec[4] = {0.0f, 0.0f, 1.0f, 0.0f};
		float tmp[4];
		MulQuat4(vec, qn, tmp);
		float res[4];
		MulQuat4(tmp, raw, res);
		out3[0] = res[0];
		out3[1] = res[1];
		out3[2] = res[2];
	}

	//  Purpose: per-frame sun/camera graphics update @0x4B2D30
	//  (cdecl (thread, float* delta); called by State_4B3DC0):
	//  entry snapshots the CacheScriptNode params[0x29C] node's
	//  params+0x10/+0x14 floats. Mode (params+0x08 int) moves the
	//  params+0x0C/+0x10 pair toward its target with journaled
	//  _86B4B0(2)/(3) stores: mode 2 toward (-0.1, 0.2), mode 0
	//  toward (0, 0), mode 1 seeds (0.075, -0.15) then blends by
	//  params+0x24; other modes only accumulate. Tail journals
	//  _86B4B0(8) and adds *delta to params+0x24. When the
	//  params+0x34 flare node's +0xA0 float exceeds 0.0001: rotates
	//  (0,0,1) by the flare parent's world orient into
	//  params+0x28..0x30 (_86B4B0(9)); gated on thread+0x3C,
	//  rotates by the current camera's world orient and dots the
	//  two vectors; the dot S is gated against parent-node
	//  properties 10/13 (skipping to the sends unchanged), rescaled
	//  by two more property-13 polls, then scaled by parent
	//  properties 11/12 into the two send values. Finally, each
	//  send value that differs from its cached params pair
	//  (params+0x14/0x18, params+0x1C/0x20) is sent to the
	//  Cache params[0x29C] node as script -16/-8 (@0x869E60) with
	//  args {0.5f, 1.0f, value + cache snapshot + params pair,
	//  0.0f}, gated on thread+0x3C, then journaled back
	//  (_86B4B0(4)/(5) and (6)/(7)).
	static void Helper_4B2D30(ScriptThread* thread, float* arg)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !arg)
			return;
		uint32_t* parameters = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};

		Node* cacheTarget = ParamNode(CacheScriptNode, 0x29C);
		float cache10 = 0.0f, cache14 = 0.0f;
		if (cacheTarget && cacheTarget->m_Parameters)
		{
			cache10 = *reinterpret_cast<float*>(&cacheTarget->m_Parameters[0x10 / sizeof(uint32_t)]);
			cache14 = *reinterpret_cast<float*>(&cacheTarget->m_Parameters[0x14 / sizeof(uint32_t)]);
		}

		const float delta = *arg;
		const int mode = (int)parameters[0x08 / sizeof(uint32_t)];
		if (mode == 2)
		{
			if (paramF(0x0C) < -0.1f)
			{
				node->_86B4B0(2);
				float r = paramF(0x0C) + delta * 0.1f;
				paramF(0x0C) = r;
				if (r > -0.1f)
				{
					node->_86B4B0(2);
					paramF(0x0C) = -0.1f;
				}
			}
			else
			{
				node->_86B4B0(2);
				float r = paramF(0x0C) - delta * 0.1f;
				paramF(0x0C) = r;
				if (r < -0.1f)
				{
					node->_86B4B0(2);
					paramF(0x0C) = -0.1f;
				}
			}

			if (paramF(0x10) < 0.2f)
			{
				node->_86B4B0(3);
				float r = paramF(0x10) + delta * 0.1f;
				paramF(0x10) = r;
				if (r > 0.2f)
				{
					node->_86B4B0(3);
					paramF(0x10) = 0.2f;
				}
			}
			else
			{
				node->_86B4B0(3);
				float r = paramF(0x10) - delta * 0.1f;
				paramF(0x10) = r;
				if (r < 0.2f)
				{
					node->_86B4B0(3);
					paramF(0x10) = 0.2f;
				}
			}
		}
		else if (mode == 1)
		{
			node->_86B4B0(2);
			paramF(0x0C) = 0.075f;
			node->_86B4B0(3);
			paramF(0x10) = -0.15f;
			if (paramF(0x24) < 3.5f)
			{
				node->_86B4B0(2);
				paramF(0x0C) = ((paramF(0x24) - 0.5f) * 0.2f) * 0.25f - 0.075f;
				node->_86B4B0(3);
				paramF(0x10) = -(((paramF(0x24) - 0.5f) * 0.15f) * 0.25f);
			}
			if (paramF(0x24) < 0.5f)
			{
				node->_86B4B0(2);
				paramF(0x0C) = -(0.075f - (0.5f - paramF(0x24)) * 0.075f);
				node->_86B4B0(3);
				paramF(0x10) = 0.0f;
			}
		}
		else if (mode == 0)
		{
			if (paramF(0x0C) < 0.0f)
			{
				node->_86B4B0(2);
				float r = paramF(0x0C) + delta * 0.1f;
				paramF(0x0C) = r;
				if (r > 0.0f)
				{
					node->_86B4B0(2);
					paramF(0x0C) = 0.0f;
				}
			}
			else
			{
				node->_86B4B0(2);
				float r = paramF(0x0C) - delta * 0.1f;
				paramF(0x0C) = r;
				if (r < 0.0f)
				{
					node->_86B4B0(2);
					paramF(0x0C) = 0.0f;
				}
			}

			if (paramF(0x10) < 0.0f)
			{
				node->_86B4B0(3);
				float r = paramF(0x10) + delta * 0.1f;
				paramF(0x10) = r;
				if (r > 0.0f)
				{
					node->_86B4B0(3);
					paramF(0x10) = 0.0f;
				}
			}
			else
			{
				node->_86B4B0(3);
				float r = paramF(0x10) - delta * 0.1f;
				paramF(0x10) = r;
				if (r < 0.0f)
				{
					node->_86B4B0(3);
					paramF(0x10) = 0.0f;
				}
			}
		}

		node->_86B4B0(8);
		paramF(0x24) = paramF(0x24) + delta;

		float local8C = 0.0f, local90 = 0.0f;
		Node* flare = ParamNode(node, 0x34);
		const float flareField = flare
			? *reinterpret_cast<const float*>((const char*)flare + 0xA0) : 0.0f;
		if (flare && flareField > 0.0001f)
		{
			int quat1[4] = {0, 0, 0, 0};
			if (flare->m_Parent)
				flare->m_Parent->GetWorldOrient(quat1);
			node->_86B4B0(9);
			float res1[3];
			RotateVec_4B2D30(reinterpret_cast<const float*>(quat1), res1);
			paramF(0x28) = res1[0];
			paramF(0x2C) = res1[1];
			paramF(0x30) = res1[2];

			if (thread->HasCallStackRef())
				return;

			Camera* cam = nullptr;
			node->GetCurrentCamera(&cam);
			int quat2[4] = {0, 0, 0, 0};
			if (cam)
				cam->GetWorldOrient(quat2);
			float res2[3];
			RotateVec_4B2D30(reinterpret_cast<const float*>(quat2), res2);

			if (thread->HasCallStackRef())
				return;

			float dotS = paramF(0x28) * res2[0] + paramF(0x2C) * res2[1] + paramF(0x30) * res2[2];
			Node* parent = node->m_Parent;
			float poll = 0.0f;
			PollWord_869E80(parent, 10, poll);
			if (!(dotS < poll))
			{
				PollWord_869E80(parent, 13, poll);
				if (!(dotS < poll))
				{
					float f13a = 0.0f, f13b = 0.0f;
					PollWord_869E80(parent, 13, f13a);
					PollWord_869E80(parent, 13, f13b);
					dotS = (dotS - f13a) / (1.0f - f13b);
					PollWord_869E80(parent, 11, poll);
					local90 = poll * dotS;
					PollWord_869E80(parent, 12, poll);
					local8C = poll * dotS;
				}
			}
		}

		if (paramF(0x14) != local8C || paramF(0x18) != paramF(0x10))
		{
			float buf[4] = {0.5f, 1.0f, local8C + cache14 + paramF(0x10), 0.0f};
			SendScript_869E60(ParamNode(CacheScriptNode, 0x29C), -16, buf);
			if (thread->HasCallStackRef())
				return;
			node->_86B4B0(4);
			paramF(0x14) = local8C;
			node->_86B4B0(5);
			paramF(0x18) = paramF(0x10);
		}

		if (paramF(0x1C) != local90 || paramF(0x20) != paramF(0x0C))
		{
			float buf[4] = {0.5f, 1.0f, local90 + cache10 + paramF(0x0C), 0.0f};
			SendScript_869E60(ParamNode(CacheScriptNode, 0x29C), -8, buf);
			if (thread->HasCallStackRef())
				return;
			node->_86B4B0(6);
			paramF(0x1C) = local90;
			node->_86B4B0(7);
			paramF(0x20) = paramF(0x0C);
		}
	}

	//  Purpose: paired state handler for method 0x691 (@0x4B3DC0,
	//  objdump): copies the incoming float argument into a stack
	//  buffer, runs Helper_4B2D30(thread, &buf) (the per-frame
	//  sun/camera update), then tail-Decreases the state message
	//  count (@48CD50). Runs when the 0x691 message arrives on the
	//  node (thread handler @4B2B50).
	static void State_4B3DC0(ScriptThread* thread, void* args)
	{
		float buf = args ? *(const float*)args : 0.0f;
		Helper_4B2D30(thread, &buf);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("camera_gfx_ctrl", "Node", false, true);
		
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x1735, (char*)"0", 0);
		inst->AddMember(0x1736, (char*)"0.000000", 0);
		inst->AddMember(0x1737, (char*)"0.000000", 0);
		inst->AddMember(0x1738, nullptr, 0);
		inst->AddMember(0x1739, nullptr, 0);
		inst->AddMember(0x173a, nullptr, 0);
		inst->AddMember(0x173b, nullptr, 0);
		inst->AddMember(0x173c, (char*)"0.000000", 0);
		inst->AddMember(0x173d, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x173e, nullptr, 0);
		//  Method/local registration in @0x4B3E10 (objdump-verified:
		//  *(inst+0x60) = @4B29B0; AddMethod pushes state/thread/id;
		//  AddLocal pushes (@4B29B0/@4B2B50/@4B2BC0, null)).
		inst->SetField60(&Handler_4B29B0);
		inst->AddMethod(0x13a, &Handler_4B29B0, &State_4B3D70);
		inst->AddMethod(0x13b, &Handler_4B29B0, &State_4B2A20);
		inst->AddMethod(0x13c, &Handler_4B29B0, &State_4B2A60);
		inst->AddMethod(0x1d7, &Handler_4B29B0, &State_4B2AC0);
		inst->AddMethod(0x691, &Handler_4B2B50, &State_4B3DC0);
		inst->AddMethod(0x692, &Handler_4B2BC0, &State_4B2C70);
		inst->AddLocal(&Handler_4B29B0, nullptr);
		inst->AddLocal(&Handler_4B2B50, nullptr);
		inst->AddLocal(&Handler_4B2BC0, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

camera_gfx_ctrl::Create();