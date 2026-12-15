//  Ported from TOD-GOG.exe (objdump).
//  Ctor @0x65B860; field_60 @0x65ABD0; 5 members, 3 methods, 3 locals,
//  5 distinct bodies (Handler_65ABD0, State_65AC40, State_65ADA0,
//  State_65B520, Local_65AE80).
//  Purpose: default_global_light registers this Light as the global
//  ambient/directional light in the Cache record (0x13A apply, 0x144
//  clear) keyed on the light type at node+0x98, and its 0x28B state
//  starts Local_65AE80, a per-frame color blender that eases the
//  light color (node+0x50) from its current value toward the target
//  vec at params+8 with the velocity vec at params+0x14.
class default_global_light : public Scriptbaked
{
public:
	//  Purpose: native @0x48CE10 phase 0: register (thread Fn,
	//  state Fn) pair for `node` with the phase 0 method-info record
	//  of the given global baked script (HUD_combo_reaction_sign
	//  InstallStatePair_48CE10 copy).
	static void InstallStatePair_48CE10(ScriptThread* const thread,
	                                    void (*threadFn)(ScriptThread*),
	                                    void (*stateFn)(ScriptThread*, void*),
	                                    Node* node, Scriptbaked* global)
	{
		thread->StoreMethodInformation(threadFn, 0, stateFn, node, global);
	}

	//  Purpose: Light color write at the native raw offsets
	//  (TOD1/Light.h layout: m_LightColor at node+0x50,
	//  m_LightProperties.m_Color at node+0x70, flags at node+0x94
	//  Enabled bit 0x20). Replicates Light::SetLightColorRGB
	//  @0x65AB20 exactly (copy the vec4, pack a*255/b*255/g*255/r*255
	//  truncated into ARGB, set Enabled) without requiring the
	//  Light type here.
	static void LightSetColorRGB(Node* node, const float* vec4)
	{
		if (!node || !vec4)
			return;
		char* const base = (char*)node;
		*(uint32_t*)(base + 0x50) = *(const uint32_t*)(vec4 + 0);
		*(uint32_t*)(base + 0x54) = *(const uint32_t*)(vec4 + 1);
		*(uint32_t*)(base + 0x58) = *(const uint32_t*)(vec4 + 2);
		*(uint32_t*)(base + 0x5C) = *(const uint32_t*)(vec4 + 3);
		const uint32_t packed =
			((uint32_t)(int)(vec4[3] * 255.0f) << 24) |
			((uint32_t)(int)(vec4[2] * 255.0f) << 16) |
			((uint32_t)(int)(vec4[1] * 255.0f) << 8) |
			(uint32_t)(int)(vec4[0] * 255.0f);
		*(uint32_t*)(base + 0x70) = packed;
		*(uint32_t*)(base + 0x94) |= 0x20;
	}

	//  Purpose: light-type test of State_65AC40/State_65ADA0
	//  (native: byte at node+0x98 & 7; Light::m_Flags.Type,
	//  DIRECTIONAL == 2). Returns true for a directional light.
	static bool IsDirectional(Node* node)
	{
		return node && (((const uint8_t*)node)[0x98] & 7) == 2;
	}

	//  Purpose: park thread handler @0x65ABD0 (field_60; thread
	//  handler for methods 0x13A/0x144/0x28B; objdump): state 0
	//  falls straight into the park epilogue, states 1/2 pop via
	//  @48E8F0(2) when a saved callstack ref exists, any other
	//  state pops the callstack. No AdjustStackSize and no
	//  stack-size decrement (HUD_mission Handler_6D8660 shape).
	static void Handler_65ABD0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x65AC40,
	//  objdump): journals _86B4B0(0x139) on the Cache node and
	//  zeroes Cache params+0x564; for a directional light
	//  (node+0x98 & 7 == 2) journals _86B4B0(0x136) on Cache,
	//  stores this node into Cache params+0x558 and copies the
	//  light color rgb (node+0x50) into params+0x2C (journal
	//  _86B4B0(4) on this node mid-copy); otherwise journals
	//  _86B4B0(0x137) on Cache, stores this node into Cache
	//  params+0x55C and copies the color into params+0x20
	//  (journal _86B4B0(3) on this node mid-copy). Ends with
	//  DecreaseStateMessageCount (@0x48CD50).
	static void State_65AC40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !CacheScriptNode || !CacheScriptNode->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;
		uint32_t* const cacheParams = CacheScriptNode->m_Parameters;
		const float* const color = (const float*)((const char*)node + 0x50);

		CacheScriptNode->_86B4B0(0x139);
		cacheParams[0x564 / sizeof(uint32_t)] = 0;

		if (IsDirectional(node))
		{
			CacheScriptNode->_86B4B0(0x136);
			cacheParams[0x558 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)node;
			float r = color[0], g = color[1], b = color[2];
			node->_86B4B0(4);
			params[0x2C / sizeof(uint32_t)] = *(const uint32_t*)&r;
			params[0x30 / sizeof(uint32_t)] = *(const uint32_t*)&g;
			params[0x34 / sizeof(uint32_t)] = *(const uint32_t*)&b;
		}
		else
		{
			CacheScriptNode->_86B4B0(0x137);
			cacheParams[0x55C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)node;
			float r = color[0], g = color[1], b = color[2];
			node->_86B4B0(3);
			params[0x20 / sizeof(uint32_t)] = *(const uint32_t*)&r;
			params[0x24 / sizeof(uint32_t)] = *(const uint32_t*)&g;
			params[0x28 / sizeof(uint32_t)] = *(const uint32_t*)&b;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x65ADA0,
	//  objdump): journals _86B4B0(0x139) on the Cache node and
	//  zeroes Cache params+0x564; for a directional light
	//  journals _86B4B0(0x136) on Cache and zeroes Cache
	//  params+0x558, otherwise journals _86B4B0(0x137) on Cache
	//  and zeroes Cache params+0x55C. Ends with the
	//  DecreaseStateMessageCount tail (@0x48CD50).
	static void State_65ADA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !CacheScriptNode || !CacheScriptNode->m_Parameters || !thread)
			return;
		uint32_t* const cacheParams = CacheScriptNode->m_Parameters;

		CacheScriptNode->_86B4B0(0x139);
		cacheParams[0x564 / sizeof(uint32_t)] = 0;

		if (IsDirectional(node))
		{
			CacheScriptNode->_86B4B0(0x136);
			cacheParams[0x558 / sizeof(uint32_t)] = 0;
		}
		else
		{
			CacheScriptNode->_86B4B0(0x137);
			cacheParams[0x55C / sizeof(uint32_t)] = 0;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: release/gate helpers of Local_65AE80 (objdump):
	//  native exit @0x65B4F2 drops 4 stack words (addw $-4 to the
	//  stack-size word) and pops the callstack (@0x48E470); the
	//  internal gates pop via @48E8F0(n): -1 -> that release,
	//  1 -> plain return, no saved ref (or 0) -> fall through.
	static void LocalRelease(ScriptThread* thread)
	{
		for (int i = 0; i < 4; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	static bool LocalGate(ScriptThread* thread, const int words)
	{
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(words);
			if (result == -1)
			{
				LocalRelease(thread);
				return false;
			}
			if (result == 1)
				return false;
		}
		return true;
	}

	//  Purpose: one component of Local_65AE80's move-towards step
	//  (native blocks @0x65AF00/@0x65B088/@0x65B1FE, objdump):
	//  speed > 100.0f ([0x9B39C0]) snaps to target; otherwise
	//  result = cur + speed * Scene::TimePassed (@0xA3DCC4),
	//  kept only while it stays between cur and target (the
	//  native comiss chain), else target.
	static float MoveTowardsComponent(const float cur, const float target,
	                                  const float speed)
	{
		if (speed > 100.0f)
			return target;
		const float result = cur + speed * Scene::TimePassed;
		if (cur <= target)
			return (result >= cur && result <= target) ? result : target;
		return (result <= cur && result >= target) ? result : target;
	}

	//  Purpose: color blender local @0x65AE80 (registered tTRUTH +
	//  tVECTOR locals: slot0 truth flag, slot1..3 vec3 result;
	//  objdump, jump table @0x65B508): state 0 AdjustStackSize(4)
	//  @48E6A0, slot0 = 1, then the X block. Each component block
	//  (X @0x65AF00, Y @0x65B088, Z @0x65B1FE) bails to the release
	//  when slot0 == 0 (X only, which also clears slot0), computes
	//  its slot via MoveTowardsComponent(current light color at
	//  node+0x50, target params+8 vec, speed params+0x14 vec), and
	//  is followed by a gated pop(1)/pop(2)/pop(3) (-1 release,
	//  1 plain return). States 1/2/3 enter at their gate then
	//  continue at Y/Z/final; states 4/5 gate pop(5) then X.
	//  Final block @0x65B374 applies the vec via
	//  Light::SetLightColorRGB (@0x65AB20, w = 0); when it still
	//  differs from the target it sets slot0 = 1, otherwise it
	//  journals _86B4B0(2) on the node and zeroes the speed vec
	//  params+0x14 from GetZeroVector @0x487F70 on tBuiltin.
	//  Tail: state 4, frame wait (TotalFrames+1 @0xA3DCE4 when
	//  scene-time synced, else NewFrameNumber+1 @0xA3DCE0).
	//  CurrentScriptNode is (re)set to the node by the native
	//  component blocks and preserved here.
	static void Local_65AE80(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		//  Slot accessors re-resolve after AdjustStackSize in
		//  the state-0 arm below (it may grow the flat stack).
		auto slot0Ref = [&]() -> int& { return thread->CurrentLocalSlot(0); };
		const float* const color = (const float*)((const char*)node + 0x50);
		const float* const target = (const float*)&params[0x08 / sizeof(uint32_t)];
		const float* const speed = (const float*)&params[0x14 / sizeof(uint32_t)];
		const int state = thread->GetCurrentStackElement()->m_Current;

		auto computeX = [&]() -> bool {
			if (slot0Ref() == 0)
				return false;
			slot0Ref() = 0;
			ScriptThread::CurrentScriptNode = node;
			*(float*)&thread->CurrentLocalSlot(1) =
				MoveTowardsComponent(color[0], target[0], speed[0]);
			return true;
		};
		auto computeY = [&]() {
			ScriptThread::CurrentScriptNode = node;
			*(float*)&thread->CurrentLocalSlot(2) =
				MoveTowardsComponent(color[1], target[1], speed[1]);
		};
		auto computeZ = [&]() {
			ScriptThread::CurrentScriptNode = node;
			*(float*)&thread->CurrentLocalSlot(3) =
				MoveTowardsComponent(color[2], target[2], speed[2]);
		};

		switch (state)
		{
		case 0:
			thread->AdjustStackSize(4);
			slot0Ref() = 1;
			if (!computeX())
			{
				LocalRelease(thread);
				return;
			}
			if (!LocalGate(thread, 1))
				return;
			computeY();
			if (!LocalGate(thread, 2))
				return;
			computeZ();
			if (!LocalGate(thread, 3))
				return;
			break;

		case 1:
			if (!LocalGate(thread, 1))
				return;
			computeY();
			if (!LocalGate(thread, 2))
				return;
			computeZ();
			if (!LocalGate(thread, 3))
				return;
			break;

		case 2:
			if (!LocalGate(thread, 2))
				return;
			computeZ();
			if (!LocalGate(thread, 3))
				return;
			break;

		case 3:
			if (!LocalGate(thread, 3))
				return;
			break;

		case 4:
		case 5:
			if (!LocalGate(thread, 5))
				return;
			if (!computeX())
			{
				LocalRelease(thread);
				return;
			}
			if (!LocalGate(thread, 1))
				return;
			computeY();
			if (!LocalGate(thread, 2))
				return;
			computeZ();
			if (!LocalGate(thread, 3))
				return;
			break;

		default:
			LocalRelease(thread);
			return;
		}

		//  Final block (@0x65B374).
		{
			const float slot1 = *(const float*)&thread->CurrentLocalSlot(1);
			const float slot2 = *(const float*)&thread->CurrentLocalSlot(2);
			const float slot3 = *(const float*)&thread->CurrentLocalSlot(3);
			const float vec4[4] = {slot1, slot2, slot3, 0.0f};
			LightSetColorRGB(node, vec4);
			const bool differs = slot1 != target[0] || slot2 != target[1] || slot3 != target[2];
			if (differs)
			{
				slot0Ref() = 1;
			}
			else
			{
				node->_86B4B0(2);
				float* speedOut = (float*)&params[0x14 / sizeof(uint32_t)];
				if (tBuiltin)
				{
					Vector4f zeroVec;
					tBuiltin->GetZeroVector(zeroVec);
					speedOut[0] = zeroVec.x;
					speedOut[1] = zeroVec.y;
					speedOut[2] = zeroVec.z;
				}
				else
				{
					speedOut[0] = speedOut[1] = speedOut[2] = 0.0f;
				}
			}
		}

		thread->GetCurrentStackElement()->m_Current = 4;
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: paired state for method 0x28B (@0x65B520,
	//  objdump; args = {vec3 target, float duration} at
	//  ebx=[args]): journals _86B4B0(0) on the node; params+4 =
	//  1.0/duration ([0x9B33EC] / duration) when duration > 0,
	//  else 10000.0f ([0x9B4C64]). Unless all three target
	//  components equal -1.0f ([0x9B3364]): journals _86B4B0(1),
	//  stores the target into params+8, journals _86B4B0(2), and
	//  sets the speed vec params+0x14 = (target - current light
	//  color at node+0x50) * params+4. When all components are
	//  -1.0f: journals _86B4B0(1), stores the current color into
	//  params+8, journals _86B4B0(2), and zeroes params+0x14
	//  (zero vec [0x9B7084]). Finally installs the
	//  (Handler_65ABD0, Local_65AE80) pair via @0x48CE10 (node,
	//  GlobalScriptsArray[344] @0xA3BD04) and decreases.
	static void State_65B520(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args || !thread)
			return;
		uint32_t* const params = node->m_Parameters;
		const float* const argVec = (const float*)args;
		const float duration = argVec[3];

		node->_86B4B0(0);
		const float scale = (duration > 0.0f) ? (1.0f / duration) : 10000.0f;
		*(float*)&params[0x04 / sizeof(uint32_t)] = scale;

		float* const targetOut = (float*)&params[0x08 / sizeof(uint32_t)];
		float* const speedOut = (float*)&params[0x14 / sizeof(uint32_t)];
		const float* const color = (const float*)((const char*)node + 0x50);

		if (argVec[0] == -1.0f && argVec[1] == -1.0f && argVec[2] == -1.0f)
		{
			node->_86B4B0(1);
			targetOut[0] = color[0];
			targetOut[1] = color[1];
			targetOut[2] = color[2];
			node->_86B4B0(2);
			speedOut[0] = speedOut[1] = speedOut[2] = 0.0f;
		}
		else
		{
			node->_86B4B0(1);
			targetOut[0] = argVec[0];
			targetOut[1] = argVec[1];
			targetOut[2] = argVec[2];
			node->_86B4B0(2);
			speedOut[0] = (argVec[0] - color[0]) * scale;
			speedOut[1] = (argVec[1] - color[1]) * scale;
			speedOut[2] = (argVec[2] - color[2]) * scale;
		}

		InstallStatePair_48CE10(thread, &Handler_65ABD0, &Local_65AE80, node,
		                        (Scriptbaked*)GlobalScriptsArray[344]);

		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("default_global_light", "Light", false, true);
		inst->AddMember(0x1350, nullptr, 0);
		inst->AddMember(0x1351, nullptr, 0);
		inst->AddMember(0x122c, nullptr, 0);
		inst->AddMember(0x924, nullptr, 0);
		inst->AddMember(0x925, nullptr, 0);
		inst->SetField60(&Handler_65ABD0);
		inst->AddMethod(0x13a, &Handler_65ABD0, &State_65AC40);
		inst->AddMethod(0x144, &Handler_65ABD0, &State_65ADA0);
		inst->AddMethod(0x28b, &Handler_65ABD0, &State_65B520);
		inst->AddLocal(&Handler_65ABD0, nullptr);
		inst->AddLocal(&Local_65AE80, tTRUTH);
		inst->AddLocal(&Local_65AE80, tVECTOR);
		inst->CalculateSize();
		return inst;
	};
};

default_global_light::Create();
