//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6DDF90, Handler_6DB0E0 @0x6DB0E0 (field_60), Handler_6DB290
//    @0x6DB290, Handler_6DB2E0 @0x6DB2E0, Handler_6DDC90 @0x6DDC90,
//    State_6DB150 @0x6DB150, State_6DB250 @0x6DB250, State_6DB350 @0x6DB350,
//    State_6DB410 @0x6DB410, State_6DB430 @0x6DB430, State_6DC040 @0x6DC040,
//    State_6DC090 @0x6DC090, State_6DC150 @0x6DC150, State_6DC1E0 @0x6DC1E0,
//    State_6DC240 @0x6DC240, State_6DDD10 @0x6DDD10, State_6DDDB0 @0x6DDDB0,
//    State_6DDE30 @0x6DDE30, State_6DDF10 @0x6DDF10, State_6DDF30 @0x6DDF30,
//    plus unregistered helpers Helper_6DB450, Helper_6DB600,
//    Helper_6DBA40, Helper_6DBBD0, Helper_6DBC60, Helper_6DDbc0 (6DDB C0),
//    Helper_6DC260 and the sin/cos leaves @0x4659A0/@0x465AA0.
//
//  HUD on-foot root: resolves the bars/crosshairs/brackets, lays out
//  the crosshair sprites, and tracks the two bracket marker nodes
//  (params+0x44/+0x48) with Helper_6DC260 driving their world
//  placement, opacity ramp and 0x491/0x492/0x493 marker scripts.
//  StoreMethodInformation pairs install against
//  GlobalScriptsArray[257] (@0xA3BBA8). Null guards are port-side
//  (native dereferences directly).
class HUD_on_foot_root : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters byteOffset
	//  (null-guarded; native dereferences directly).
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

	//  Purpose: read a float parameter at a node's parameters byteOffset.
	static float ParamFloat(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0.0f;
		return *(const float*)&node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: native @0x62E110 flag helper (per-file copy): bail
	//  when Common params+0x88 is set or target null; else
	//  SetFlags(flags & 0xFFE) on the target node.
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

	//  Purpose: native @0x62E140 flag helper (per-file copy): bail
	//  when target == CurrentScriptNode params+0x84, params+0x88 is
	//  set, or target null; else SetFlags((flags & 0xFFE) | 1).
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

	//  Purpose: park epilogue shared by Handler_6DB0E0/Handler_6DB2E0/
	//  Handler_6DDC90 (native park blocks): state 1, Sleeping set /
	//  SleepRealTime cleared, scene time read (the bit-25 test after
	//  the flag update is dead), sleep deadline -1.
	static void ParkTail(ScriptThread* thread)
	{
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: poll one entity property word (@0x869E80, this =
	//  node->m_ScriptEntity->Script; HUD_mission PollWord precedent).
	static void PollWord_869E80(Node* node, const int propertyId, int* out)
	{
		*out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyId, out);
	}

	//  Purpose: poll a vec3 entity property (@0x869E80 with a Vector4f
	//  out buffer; used for property 4 in Helper_6DC260).
	static Vector4f PollVec_869E80(Node* node, const int propertyId)
	{
		Vector4f out(0.0f, 0.0f, 0.0f, 0.0f);
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyId, (int*)&out);
		return out;
	}

	//  Purpose: float sine polynomial (@0x465AA0, callee-free leaf;
	//  bird_aictrl Helper_465AA0 copy): sign/fold by pi, tiny-angle
	//  shortcut, else sign * r * poly(r^2).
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

	//  Purpose: float cosine (@0x4659A0): sinf(x + pi/2) via the sine
	//  leaf above (bird_aictrl Helper_4659A0 precedent).
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Purpose: Hamilton quaternion product (camera_system
	//  Helper_4C8AF0 term order, (x,y,z,w) order): out = a (x) b.
	static void QuatMul(const float* a, const float* b, float* out)
	{
		const float a0 = a[0], a1 = a[1], a2 = a[2], a3 = a[3];
		const float b0 = b[0], b1 = b[1], b2 = b[2], b3 = b[3];
		out[0] = a3 * b0 + b3 * a0 + (b2 * a1 - a2 * b1);
		out[1] = b1 * a3 + a1 * b3 + (a2 * b0 - b2 * a0);
		out[2] = a2 * b3 + b2 * a3 + (b1 * a0 - a1 * b0);
		out[3] = a3 * b3 - (a0 * b0 + a2 * b2 + a1 * b1);
	}

	//  Purpose: native @0x62BB80 angle helper (objdump): buf[0] =
	//  buf[1] * 2.0 * pi * (1/360) — degrees to radians.
	static void Helper_62BB80(ScriptThread*, float* buf)
	{
		if (!buf)
			return;
		buf[0] = buf[1] * 2.0f * 3.1415927410125732f * 0.0027777778450399637f;
	}

	//  Purpose: convert a vec3 (buffer words +0xC..) from local to
	//  world space through an owner node (native @0x88C900 wrapper ->
	//  @0x88BDE0 ConvertToWorldSpace; camera_basic_ai precedent).
	//  Null owner copies the input through (port guard).
	static Vector4f ConvertVecToWorld(Node* owner, const Vector4f& inVec)
	{
		Vector4f outVec = inVec;
		outVec.a = 0.0f;
		if (owner)
			owner->ConvertToWorldSpace(outVec, inVec);
		return outVec;
	}

	//  Purpose: bracket-distance helper @0x6DB450 (called from
	//  Helper_6DC260 with {dist2, markerBits}): when the Common
	//  +0x84 -> +0x6C chain node's +0x28 word is set, compare
	//  (chain node +0x20/+0x24 node's params+0x84)^2 against dist2.
	//  For the +0x20 branch (markerBits != 0): trigger script 0x494
	//  with arg 0/1 on params+0x30, journal 0x1C, params+0x78 =
	//  1.0 (near) / 0.4 (far). For the +0x24 branch (markerBits == 0,
	//  only when that node's +0x24 word is set): trigger 0x494 with
	//  arg 0 on params+0x30 (near, params+0x7C = 1.0, journal 0x1D) or
	//  arg 1 on params+0x34 (far, params+0x7C = 0.4). Each trigger is
	//  gated on no saved callstack ref for the journal/store.
	static void Helper_6DB450(ScriptThread* thread, float* arg2)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !arg2)
			return;
		Node* const chain6C = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x6C);
		if (!chain6C || ParamWord(chain6C, 0x28) == 0)
			return;
		const float dist2 = arg2[0];
		if (arg2[1] != 0.0f)
		{
			const float f = ParamFloat(ParamNode(chain6C, 0x20), 0x84);
			int trigArg = (f * f < dist2) ? 0 : 1;
			if (Node* const target = ParamNode(node, 0x30))
				target->TriggerGlobalScript(0x494, &trigArg);
			if (!thread->HasCallStackRef())
			{
				node->_86B4B0(0x1C);
				const float v = (trigArg == 0) ? 1.0f : 0.4f;
				*(float*)&node->m_Parameters[0x78 / sizeof(uint32_t)] = v;
			}
		}
		else
		{
			if (ParamWord(chain6C, 0x24) == 0)
				return;
			const float f = ParamFloat(ParamNode(chain6C, 0x24), 0x84);
			if (f * f < dist2)
			{
				int trigArg = 0;
				if (Node* const target = ParamNode(node, 0x30))
					target->TriggerGlobalScript(0x494, &trigArg);
				if (!thread->HasCallStackRef())
				{
					node->_86B4B0(0x1D);
					*(float*)&node->m_Parameters[0x7C / sizeof(uint32_t)] = 1.0f;
				}
			}
			else
			{
				int trigArg = 1;
				if (Node* const target = ParamNode(node, 0x34))
					target->TriggerGlobalScript(0x494, &trigArg);
				if (!thread->HasCallStackRef())
				{
					node->_86B4B0(0x1D);
					*(float*)&node->m_Parameters[0x7C / sizeof(uint32_t)] = 0.4f;
				}
			}
		}
	}

	//  Purpose: crosshair layout helper @0x6DB600 (called by
	//  State_6DC090 and Helper_6DBC60): copy the params+0x24 sprite
	//  size onto params+0x28 and params+0x2C, stamp opacity 0.75 on
	//  both and 0.45 on params+0x24; position params+0x24 at
	//  {330 or 437 (wide-screen @0x485640 on tBuiltin), 176}; size
	//  params+0x28/+0x2C to {32,32} and offset each by {-12,-12}
	//  (params+0x2C is first placed at the params+0x24 position);
	//  finally Helper_62E110 on params+0x24 under CommonScriptNode.
	static void Helper_6DB600(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;

		Vector4f size24(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const n24 = ParamNode(node, 0x24))
			((Sprite*)n24)->GetSpriteSize(size24);
		if (Node* const n28 = ParamNode(node, 0x28))
		{
			((Sprite*)n28)->SetSpriteSize(Vector4f(size24.x, size24.y, size24.z, 0.0f));
			const float opacity = 0.75f;
			n28->CallPropertySetter(0x28, &opacity);
		}
		if (Node* const n24 = ParamNode(node, 0x24))
			((Sprite*)n24)->GetSpriteSize(size24);
		if (Node* const n2c = ParamNode(node, 0x2C))
		{
			((Sprite*)n2c)->SetSpriteSize(Vector4f(size24.x, size24.y, size24.z, 0.0f));
			const float opacity = 0.75f;
			n2c->CallPropertySetter(0x28, &opacity);
		}
		if (Node* const n24 = ParamNode(node, 0x24))
		{
			const float opacity = 0.45f;
			n24->CallPropertySetter(0x28, &opacity);
		}

		int wide = 0;
		if (tBuiltin)
			tBuiltin->IsWideScreen(&wide);
		const float x = (wide == 0) ? 330.0f : 437.0f;
		if (Node* const n24 = ParamNode(node, 0x24))
			n24->SetPos(Vector4f(x, 176.0f, 0.0f, 0.0f));

		Vector4f pos24(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const n24 = ParamNode(node, 0x24))
			n24->GetPos(pos24);
		if (Node* const n28 = ParamNode(node, 0x28))
			((Sprite*)n28)->SetSpriteSize(Vector4f(32.0f, 32.0f, 0.0f, 0.0f));
		if (Node* const n2c = ParamNode(node, 0x2C))
			n2c->SetPos(Vector4f(pos24.x, pos24.y, pos24.z, 0.0f));
		if (Node* const n2c = ParamNode(node, 0x2C))
			((Sprite*)n2c)->SetSpriteSize(Vector4f(32.0f, 32.0f, 0.0f, 0.0f));

		Vector4f pos28(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const n28 = ParamNode(node, 0x28))
			n28->GetPos(pos28);
		if (Node* const n28 = ParamNode(node, 0x28))
			n28->SetPos(Vector4f(pos28.x - 12.0f, pos28.y - 12.0f, pos28.z, 0.0f));

		Vector4f pos2c(0.0f, 0.0f, 0.0f, 0.0f);
		if (Node* const n2c = ParamNode(node, 0x2C))
			n2c->GetPos(pos2c);
		if (Node* const n2c = ParamNode(node, 0x2C))
			n2c->SetPos(Vector4f(pos2c.x - 12.0f, pos2c.y - 12.0f, pos2c.z, 0.0f));

		int target = (int)ParamWord(node, 0x24);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, &target);
	}

	//  Purpose: bracket disable sweep @0x6DBBD0 (called by
	//  State_6DC1E0/State_6DC240): Helper_62E140 under
	//  CommonScriptNode on params+0x24/+0x28/+0x2C, bailing on a
	//  saved callstack ref after each word but the last.
	static void Helper_6DBBD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		static const int offs[] = {0x24, 0x28, 0x2C};
		for (int i = 0; i < 3; ++i)
		{
			int target = (int)node->m_Parameters[offs[i] / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (i != 2 && thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: bracket enable/disable mix @0x6DBA40 (called by
	//  State_6DC1E0): reads the chain mode word (Common +0x84 ->
	//  +0x6C -> +0x20 node's params+0x14). Mode 0xD: Helper_62E110
	//  params+0x2C, Helper_62E140 params+0x28, Helper_62E140
	//  params+0x24. Mode 0x10 with both Cache+0x2B0 floats
	//  (+0x1A8/+0x1AC) zero: Helper_62E110 params+0x28, then
	//  Helper_62E140 params+0x2C and params+0x24. Otherwise:
	//  Helper_62E110 params+0x24, Helper_62E140 params+0x28,
	//  Helper_62E140 params+0x2C. All under CommonScriptNode,
	//  bailing on a saved callstack ref between words.
	static void Helper_6DBA40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const int mode = (int)ParamWord(ParamNode(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x6C), 0x20), 0x14);
		auto sweep = [&](int offset, bool enable)
		{
			int target = (int)params[offset / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			if (enable)
				Helper_62E110(thread, &target);
			else
				Helper_62E140(thread, &target);
		};
		if (mode == 0xD)
		{
			sweep(0x2C, true);
			if (thread->HasCallStackRef())
				return;
			sweep(0x28, false);
			if (!thread->HasCallStackRef())
				sweep(0x24, false);
			return;
		}
		Node* const cache2B0 = ParamNode(CacheScriptNode, 0x2B0);
		const bool special10 = (mode == 0x10) && cache2B0 &&
			ParamFloat(cache2B0, 0x1A8) == 0.0f && ParamFloat(cache2B0, 0x1AC) == 0.0f;
		if (special10)
		{
			sweep(0x28, true);
			if (thread->HasCallStackRef())
				return;
			sweep(0x2C, false);
			if (!thread->HasCallStackRef())
				sweep(0x24, false);
			return;
		}
		sweep(0x24, true);
		if (thread->HasCallStackRef())
			return;
		sweep(0x28, false);
		if (!thread->HasCallStackRef())
			sweep(0x2C, false);
	}

	//  Purpose: on-foot build helper @0x6DBC60 (called by
	//  State_6DC040 with an out-int slot): resolve Ammo_Bar/Health_Bar/
	//  Stamina_Bar/Skill_Counter/PowerUp_Bar/PowerUp_Effects_Ctrl/
	//  Pickup_Effects_Ctrl/Prim_Bracket/Sec_Bracket/
	//  Thrown_weapon_power_indicator/Target_Sprite/
	//  Mariachi_Crosshair_Sprite/Rocket_Crosshair_Sprite into
	//  params+0x08..+0x38 (journals 0..10,0xB,0xC,7,8,9 in resolve
	//  order, bailing on a saved ref after each); trigger
	//  (0x4C,0xFF,null) and (0x4F,0x102,{1.0f}) on params+0x38;
	//  disable it under Common; seed params+0x58=0 (journal 0x14),
	//  params+0x54 = 0/0.4 by Cache params+0xA8 == 2 (journal 0x13),
	//  params+0x40 = 6.2831855 (journal 0xE), params+0x60 = 1.0
	//  (journal 0x16), params+0x64/+0x68/+0x6C = 1 (journals
	//  0x17/0x18/0x19), params+0x70/+0x74 = 0 (journals 0x1A/0x1B);
	//  restore CurrentScriptNode and run Helper_6DB600; set *out = 1
	//  when no callstack ref remains.
	static void Helper_6DBC60(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		struct ResolveStep { const char* name; int offset; int journal; };
		static const ResolveStep steps[] = {
			{"Ammo_Bar", 0x08, 0}, {"Health_Bar", 0x0C, 1},
			{"Stamina_Bar", 0x10, 2}, {"Skill_Counter", 0x14, 3},
			{"PowerUp_Bar", 0x18, 4}, {"PowerUp_Effects_Ctrl", 0x1C, 5},
			{"Pickup_Effects_Ctrl", 0x20, 6}, {"Prim_Bracket", 0x30, 10},
			{"Sec_Bracket", 0x34, 0xB}, {"Thrown_weapon_power_indicator", 0x38, 0xC},
			{"Target_Sprite", 0x24, 7}, {"Mariachi_Crosshair_Sprite", 0x28, 8},
			{"Rocket_Crosshair_Sprite", 0x2C, 9},
		};
		for (int i = 0; i < 13; ++i)
		{
			int findArgs[2] = {0, (int)(uintptr_t)steps[i].name};
			node->FindNode_Impl(findArgs);
			node->_86B4B0(steps[i].journal);
			params[steps[i].offset / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
				return;
		}

		if (Node* const thrown = ParamNode(node, 0x38))
			thrown->TriggerScript(0x4C, 0xFF, nullptr);
		if (thread->HasCallStackRef())
			return;
		{
			int oneBits = 0x3F800000;
			if (Node* const thrown = ParamNode(node, 0x38))
				thrown->TriggerScript(0x4F, 0x102, (const uint8_t*)&oneBits);
		}
		if (thread->HasCallStackRef())
			return;
		{
			int target = (int)params[0x38 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (thread->HasCallStackRef())
				return;
		}

		node->_86B4B0(0x14);
		params[0x58 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x13);
		*(float*)&params[0x54 / sizeof(uint32_t)] =
			(ParamWord(CacheScriptNode, 0xA8) == 2) ? 0.0f : 0.4f;
		node->_86B4B0(0xE);
		*(float*)&params[0x40 / sizeof(uint32_t)] = 6.2831855f;
		node->_86B4B0(0x16);
		*(float*)&params[0x60 / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(0x17);
		params[0x64 / sizeof(uint32_t)] = 1;
		node->_86B4B0(0x18);
		params[0x68 / sizeof(uint32_t)] = 1;
		node->_86B4B0(0x19);
		params[0x6C / sizeof(uint32_t)] = 1;
		node->_86B4B0(0x1A);
		params[0x70 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x1B);
		params[0x74 / sizeof(uint32_t)] = 0;

		ScriptThread::CurrentScriptNode = node;
		Helper_6DB600(thread, nullptr);
		if (!thread->HasCallStackRef() && out)
			*out = 1;
	}

	//  Purpose: marker tick helper @0x6DDbc0 (0x6DDBC0, called by
	//  State_6DDF10): advance params+0x58 by Scene::RealTimePassed
	//  (journal 0x14), decrement params+0x3C by the same (journal
	//  0xD), run Helper_6DC260 on params+0x44; when no callstack ref
	//  remains, run Helper_6DC260 on params+0x48 (or trigger script
	//  0x48D on the current node when that word is 0); when the
	//  Common params+0x48 float is below params+0x58 (and differs),
	//  journal 0x14 and reset params+0x58 to 0.
	static void Helper_6DDBC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		node->_86B4B0(0x14);
		*(float*)&params[0x58 / sizeof(uint32_t)] =
			*(const float*)&params[0x58 / sizeof(uint32_t)] + Scene::RealTimePassed;
		node->_86B4B0(0xD);
		int arg44 = (int)params[0x44 / sizeof(uint32_t)];
		*(float*)&params[0x3C / sizeof(uint32_t)] =
			*(const float*)&params[0x3C / sizeof(uint32_t)] - Scene::RealTimePassed;
		ScriptThread::CurrentScriptNode = node;
		Helper_6DC260(thread, &arg44);
		if (thread->HasCallStackRef())
			return;
		if (params[0x48 / sizeof(uint32_t)] == 0)
		{
			node->TriggerGlobalScript(0x48D, nullptr);
		}
		else
		{
			int arg48 = (int)params[0x48 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = node;
			Helper_6DC260(thread, &arg48);
		}
		if (!thread->HasCallStackRef())
		{
			const float common48 = ParamFloat(CommonScriptNode, 0x48);
			const float p58 = *(const float*)&params[0x58 / sizeof(uint32_t)];
			if (common48 <= p58 && p58 != common48)
			{
				node->_86B4B0(0x14);
				params[0x58 / sizeof(uint32_t)] = 0;
			}
		}
	}

	//  Purpose: bracket marker placement @0x6DC260 (called by
	//  State_6DDE30/Helper_6DDBC0 with a target-node word slot):
	//  resolve the target world position (property 0x16F +
	//  TriggerGlobalScript 0x2CD + property 4 poll for a live
	//  target; the Cache+0x254 -> +0x168/+0x260 chain converted
	//  through the Common +0x84 zone word for a null target) and the
	//  params+0x4C counterpart; build the marker direction
	//  (normalized target-owner delta, or zero for a null target);
	//  run the timer/opacity state machine on params+0x3C/+0x40/
	//  +0x54/+0x60/+0x64 (journals 0xD/0xE/0x16/0x17/0x18/0x19/0x1A/
	//  0x1B, mode 1 = settled ramp, mode 2 = lerping through
	//  Helper_62BB80 with two 0x491 sends); finally position the
	//  Common +0x84 marker node at target - dir*dist (SetWorldPos),
	//  orient it from its world orient composed with a Z-axis angle
	//  of -local38*0.5 (sin/cos @0x465AA0/@0x4659A0, SetOrient),
	//  fire 0x492 {params+0x5C, dist2, mode} and 0x493 {params+0x60}
	//  on the matched bracket node, clear its pending word
	//  (params+0x70/+0x74, journals 0x1A/0x1B) and fire the final
	//  0x491 send. Saved-callstack-ref bails return early throughout.
	//  The quaternion shuffle follows the native @0x6DC260 tail
	//  (Hamilton product in (x,y,z,w) buffer order).
	static void Helper_6DC260(ScriptThread* thread, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !targetSlot)
			return;
		uint32_t* const params = node->m_Parameters;
		const uint32_t targetWord = (uint32_t)*targetSlot;
		Node* const target = (targetWord && targetWord >= 0x1000000)
			? (Node*)(uintptr_t)targetWord : nullptr;

		auto cacheChainNode = [&]() -> Node* {
			return ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2C);
		};
		auto zoneWord48 = [&]() -> int {
			return (int)ParamWord(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48), 0x6C);
		};
		auto modeWord20 = [&]() -> int {
			return (int)ParamWord(ParamNode(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x6C), 0x20), 0x14);
		};

		//  Target position (VectorA) and its 0x16F scale blend (f18).
		Vector4f vecA(0.0f, 0.0f, 0.0f, 0.0f);
		float scale18 = 0.0f;
		if (target)
		{
			float f16f = 0.0f;
			target->GetScriptEntityPropertyValue(0x16F, (uint8_t*)&f16f);
			scale18 = f16f;
			target->TriggerGlobalScript(0x2CD, nullptr);
			if (thread->HasCallStackRef())
				return;
			vecA = PollVec_869E80(target, 4);
		}
		else
		{
			uint32_t chainWord = ParamWord(cacheChainNode(), 0x168);
			Vector4f inVec(0.0f, 0.0f, 0.0f, 0.0f);
			Node* owner = nullptr;
			if (zoneWord48() == 0x2B && chainWord != 0)
			{
				int polled = (int)chainWord;
				PollWord_869E80((Node*)(uintptr_t)chainWord, 0xD, &polled);
				chainWord = (uint32_t)polled;
				owner = (Node*)(uintptr_t)chainWord;
				inVec = Vector4f(0.0f, 0.0f, 3.0f, 0.0f);
			}
			else if (ParamWord(cacheChainNode(), 0x3C) == 0)
			{
				owner = ParamNode(CacheScriptNode, 0x260);
				const int mode = modeWord20();
				if (mode == 0xB || mode == 0x13)
					inVec = Vector4f(0.0f, 1.0f, 5.5f, 0.0f);
				else
					inVec = Vector4f(0.15f, 0.65f, 5.5f, 0.0f);
			}
			else
			{
				owner = ParamNode(CacheScriptNode, 0x260);
				const int prop10 = (int)ParamWord(ParamNode(cacheChainNode(), 0x3C), 0x10);
				if (prop10 == 1)
					inVec = Vector4f(0.0f, -0.2f, 5.5f, 0.0f);
				else if (prop10 == 0x19)
					inVec = Vector4f(0.15f, 0.65f, 7.5f, 0.0f);
				else
					inVec = Vector4f(0.15f, 0.65f, 5.5f, 0.0f);
			}
			vecA = ConvertVecToWorld(owner, inVec);
			if (thread->HasCallStackRef())
				return;
		}

		//  Counterpart position (VectorB) from params+0x4C.
		Vector4f vecB(0.0f, 0.0f, 0.0f, 0.0f);
		float scale14 = 0.0f;
		if (params[0x4C / sizeof(uint32_t)] == 0)
		{
			uint32_t chainWord = ParamWord(cacheChainNode(), 0x168);
			Vector4f inVec(0.0f, 0.0f, 3.0f, 0.0f);
			Node* owner = nullptr;
			if (zoneWord48() == 0x2B && chainWord != 0)
			{
				int polled = (int)chainWord;
				PollWord_869E80((Node*)(uintptr_t)chainWord, 0xD, &polled);
				chainWord = (uint32_t)polled;
				owner = (Node*)(uintptr_t)chainWord;
			}
			else
			{
				owner = ParamNode(CacheScriptNode, 0x260);
				inVec = Vector4f(0.15f, 0.65f, 5.5f, 0.0f);
			}
			vecB = ConvertVecToWorld(owner, inVec);
			if (thread->HasCallStackRef())
				return;
		}
		else
		{
			Node* const other = ParamNode(node, 0x4C);
			if (other)
			{
				float f16f = 0.0f;
				other->GetScriptEntityPropertyValue(0x16F, (uint8_t*)&f16f);
				scale14 = f16f;
				other->TriggerGlobalScript(0x2CD, nullptr);
				if (thread->HasCallStackRef())
					return;
				vecB = PollVec_869E80(other, 4);
			}
		}

		//  Marker direction.
		Vector4f dir(0.0f, 0.0f, 0.0f, 0.0f);
		if (target)
		{
			Vector4f ownerPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* const owner260 = ParamNode(CacheScriptNode, 0x260))
				owner260->GetWorldPos(ownerPos);
			const float dx = vecA.x - ownerPos.x;
			const float dy = vecA.y - ownerPos.y;
			const float dz = vecA.z - ownerPos.z;
			const float len2 = dx * dx + dy * dy + dz * dz;
			if (len2 == 0.0f)
			{
				dir = Vector4f(dx, dy, dz, 0.0f);
			}
			else
			{
				const float inv = 1.0f / sqrtf(len2);
				dir = Vector4f(dx * inv, dy * inv, dz * inv, 0.0f);
			}
			if (thread->HasCallStackRef())
				return;
		}

		int mode = 0;
		float angle38 = dir.x;
		float& timer3C = *(float*)&params[0x3C / sizeof(uint32_t)];
		if (timer3C <= 0.0f)
		{
			node->_86B4B0(0xD);
			timer3C = 0.0f;
			angle38 = dir.x;
			if (!target)
			{
				angle38 = 0.0f;
				node->_86B4B0(0x16);
				*(float*)&params[0x60 / sizeof(uint32_t)] = 1.0f;
				if (targetWord == params[0x44 / sizeof(uint32_t)])
				{
					node->_86B4B0(0x18);
					params[0x68 / sizeof(uint32_t)] = 1;
				}
				else if (targetWord == params[0x48 / sizeof(uint32_t)])
				{
					node->_86B4B0(0x19);
					params[0x6C / sizeof(uint32_t)] = 1;
				}
			}
			else
			{
				node->_86B4B0(0xE);
				float& angle40 = *(float*)&params[0x40 / sizeof(uint32_t)];
				angle40 = angle40 - Scene::RealTimePassed * 1.5707964f;
				if (angle40 <= 0.0f)
				{
					node->_86B4B0(0xE);
					angle40 = angle40 + 6.2831855f;
				}
				angle38 = angle40;
				float& opacity60 = *(float*)&params[0x60 / sizeof(uint32_t)];
				if (params[0x64 / sizeof(uint32_t)] == 0)
				{
					node->_86B4B0(0x16);
					opacity60 = opacity60 + Scene::RealTimePassed;
					if (opacity60 >= 1.0f)
					{
						node->_86B4B0(0x16);
						opacity60 = 1.0f;
						node->_86B4B0(0x17);
						params[0x64 / sizeof(uint32_t)] = 1;
					}
				}
				else
				{
					node->_86B4B0(0x16);
					opacity60 = opacity60 - Scene::RealTimePassed;
					if (opacity60 <= 0.5f)
					{
						node->_86B4B0(0x16);
						opacity60 = 0.5f;
						node->_86B4B0(0x17);
						params[0x64 / sizeof(uint32_t)] = 0;
					}
				}
				mode = 1;
				if (targetWord == params[0x44 / sizeof(uint32_t)])
				{
					if (params[0x68 / sizeof(uint32_t)] != 0)
					{
						node->_86B4B0(0x18);
						params[0x68 / sizeof(uint32_t)] = 0;
						node->_86B4B0(0x1A);
						params[0x70 / sizeof(uint32_t)] = 1;
					}
				}
				else if (targetWord == params[0x48 / sizeof(uint32_t)] &&
				         params[0x6C / sizeof(uint32_t)] != 0)
				{
					node->_86B4B0(0x19);
					params[0x6C / sizeof(uint32_t)] = 0;
					node->_86B4B0(0x1B);
					params[0x74 / sizeof(uint32_t)] = 1;
				}
			}
		}
		else
		{
			const float frac = timer3C / *(const float*)&params[0x54 / sizeof(uint32_t)];
			const float invFrac = 1.0f - frac;
			float angleBuf[4] = {vecB.x, frac * 360.0f, vecB.z, 0.0f};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62BB80(thread, angleBuf);
			angle38 = angleBuf[0];
			if (thread->HasCallStackRef())
				return;
			mode = 2;
			node->_86B4B0(0x16);
			*(float*)&params[0x60 / sizeof(uint32_t)] = 0.5f;
			if (targetWord == params[0x44 / sizeof(uint32_t)])
			{
				node->_86B4B0(0x18);
				params[0x68 / sizeof(uint32_t)] = 1;
			}
			else if (targetWord == params[0x48 / sizeof(uint32_t)])
			{
				node->_86B4B0(0x19);
				params[0x6C / sizeof(uint32_t)] = 1;
			}
			scale18 = frac * scale14 + invFrac * scale18;
			vecA = Vector4f(vecA.x * invFrac + vecB.x * frac,
			                vecA.y * invFrac + vecB.y * frac,
			                vecA.z * invFrac + vecB.z * frac, 0.0f);
			for (int i = 0; i < 2; ++i)
			{
				int poll2 = 0;
				Node* const sender260 = ParamNode(CacheScriptNode, 0x260);
				PollWord_869E80(sender260, 2, &poll2);
				const float zero = 0.0f;
				if (sender260)
					sender260->TriggerGlobalScript(0x491, (void*)&zero);
				if (thread->HasCallStackRef())
					return;
			}
		}

		//  Marker placement.
		Node* const marker = ParamNode(CommonScriptNode, 0x84);
		Vector4f markerPos(0.0f, 0.0f, 0.0f, 0.0f);
		if (marker)
			marker->GetWorldPos(markerPos);
		const float mdx = markerPos.x - vecA.x;
		const float mdy = markerPos.y - vecA.y;
		const float mdz = markerPos.z - vecA.z;
		const float dist2 = mdx * mdx + mdy * mdy + mdz * mdz;
		if (thread->HasCallStackRef())
			return;

		const float param5C = ParamFloat(node, 0x5C);
		if (target)
		{
			Node* chain = target;
			if (chain && chain->m_Parent)
				chain = chain->m_Parent;
			if (chain)
			{
				uint32_t* const words = (uint32_t*)(void*)chain;
				const uint32_t nextWord = words ? *(const uint32_t*)((const char*)chain + 0x40) : 0;
				if (nextWord && nextWord >= 0x1000000)
				{
					int propArgs[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
					((Node*)(uintptr_t)nextWord)->HasPropertyId(propArgs);
					(void)propArgs;
				}
			}
		}

		const bool is44 = targetWord == params[0x44 / sizeof(uint32_t)];
		const bool is48 = !is44 && targetWord == params[0x48 / sizeof(uint32_t)];
		if (!is44 && !is48)
			return;
		Node* const bracket = ParamNode(node, is44 ? 0x44 : 0x48);

		{
			const float common48 = ParamFloat(CommonScriptNode, 0x48);
			const float p58 = ParamFloat(node, 0x58);
			if (common48 <= p58 && p58 != common48)
			{
				float distBuf[2] = {dist2, 0.0f};
				*(uint32_t*)&distBuf[1] = is44 ? 1u : 0u;
				ScriptThread::CurrentScriptNode = node;
				Helper_6DB450(thread, distBuf);
				if (thread->HasCallStackRef())
					return;
			}
		}

		{
			float buf492[3] = {param5C, dist2, (float)mode};
			if (bracket)
				bracket->TriggerGlobalScript(0x492, buf492);
		}
		if (thread->HasCallStackRef())
			return;

		const Vector4f placed(vecA.x - dir.x * scale18,
		                      vecA.y - dir.y * scale18,
		                      vecA.z - dir.z * scale18, 0.0f);
		if (marker)
		{
			int posWords[4] = {(int)*(const uint32_t*)&placed.x,
			                   (int)*(const uint32_t*)&placed.y,
			                   (int)*(const uint32_t*)&placed.z,
			                   (int)*(const uint32_t*)&placed.a};
			marker->SetWorldPos(posWords);

			int quatWords[4] = {0, 0, 0, 0};
			marker->GetWorldOrient(quatWords);
			marker->SetWorldOrient(*reinterpret_cast<Orientation*>(quatWords));

			Orientation orient;
			marker->GetOrient(orient);
			float q1[4] = {orient.x, orient.y, orient.z, orient.w};
			const float halfAngle = angle38 * -0.5f;
			const float axisQuat[4] = {0.0f, 0.0f, Helper_465AA0(halfAngle), Helper_4659A0(halfAngle)};
			float outQuat[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			QuatMul(axisQuat, q1, outQuat);
			Orientation composed(outQuat[3], outQuat[0], outQuat[1], outQuat[2]);
			marker->SetOrient(composed);
		}
		if (thread->HasCallStackRef())
			return;

		{
			float opacity60 = ParamFloat(node, 0x60);
			if (bracket)
				bracket->TriggerGlobalScript(0x493, &opacity60);
		}
		if (thread->HasCallStackRef())
			return;

		float finalArg = 0.0f;
		if (is44)
		{
			if (params[0x70 / sizeof(uint32_t)] == 0)
				return;
			node->_86B4B0(0x1A);
			params[0x70 / sizeof(uint32_t)] = 0;
			int poll2 = 0;
			PollWord_869E80(ParamNode(CacheScriptNode, 0x260), 2, &poll2);
			finalArg = ParamFloat(node, 0x78);
		}
		else
		{
			if (params[0x74 / sizeof(uint32_t)] == 0)
				return;
			node->_86B4B0(0x1B);
			params[0x74 / sizeof(uint32_t)] = 0;
			int poll2 = 0;
			PollWord_869E80(ParamNode(CacheScriptNode, 0x260), 2, &poll2);
			finalArg = ParamFloat(node, 0x7C);
		}
		if (Node* const sender260 = ParamNode(CacheScriptNode, 0x260))
			sender260->TriggerGlobalScript(0x491, &finalArg);
	}

	//  Purpose: park handler @0x6DB0E0 (field_60; thread handler of
	//  methods 0x13A/0x13C/0x13D/0x461): state 0 parks; states 1/2 gate
	//  PopFromStackAndSetCurrent(2) when a saved callstack ref exists
	//  (-1 releases, 1 returns); any other state releases.
	static void Handler_6DB0E0(ScriptThread* thread)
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
		ParkTail(thread);
	}

	//  Purpose: sleep handler @0x6DB290 (thread handler of method
	//  0x11E): state 0 goes to state 1 and sleeps -1.0f (no stack
	//  reservation); states 1/2 pop two words when a callstack ref is
	//  saved and return only on pop == 1; everything else releases
	//  via PopFromCallstack.
	static void Handler_6DB290(ScriptThread* thread)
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
			if (thread->HasCallStackRef() && thread->PopFromStackAndSetCurrent(2) == 1)
				return;
			thread->PopFromCallstack();
			return;
		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: park handler @0x6DB2E0 (thread handler of methods
	//  0x11F/0x295/0x297/0x3C4/0x496/0x497): identical shape to
	//  Handler_6DB0E0 (state 0 parks, states 1/2 gate pop(2),
	//  default releases).
	static void Handler_6DB2E0(ScriptThread* thread)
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
		ParkTail(thread);
	}

	//  Purpose: park handler @0x6DDC90 (thread handler of methods
	//  0x3E4/0x498/0x499/0x49A, 1 local): state 0 adjusts by 1 then
	//  parks; states 1/2 gate pop(2) (-1 releases with the local
	//  dropped, 1 returns); any other state releases with the local
	//  dropped. Park epilogue: state 1, Sleeping set / SleepRealTime
	//  cleared, scene time read, sleep deadline -1.
	static void Handler_6DDC90(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		auto release = [&]()
		{
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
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
		ParkTail(thread);
	}

	//  Purpose: paired state for method 0x13C (@0x6DB150, objdump):
	//  clear params+0x44/+0x48/+0x4C/+0x50 node pairs when tagged for
	//  unload (@0x629490 under CommonScriptNode), journaling
	//  0xF/0x10/0x11/0x12 after each, gated on no saved callstack ref
	//  between pairs; Decrease tail.
	static void State_6DB150(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		static const int offs[] = {0x44, 0x48, 0x4C, 0x50};
		static const int journals[] = {0xF, 0x10, 0x11, 0x12};
		for (int i = 0; i < 4; ++i)
		{
			uint32_t pair[2] = {0, params[offs[i] / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(journals[i]);
			params[offs[i] / sizeof(uint32_t)] = pair[0];
			if (i != 3 && thread->HasCallStackRef())
				break;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired states for methods 0x13D (@0x6DB250) and
	//  0x3C4/0x496 below share the 0x22D trigger shape; this state
	//  (@0x6DB250) hides the child HUD nodes at params+0x0C/+0x10,
	//  yielding between calls when a child schedules a continuation.
	static void State_6DB250(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* target = ParamNode(node, 0x0C))
			target->TriggerGlobalScript(0x22D, nullptr);
		if (!thread->HasCallStackRef())
			if (Node* target = ParamNode(node, 0x10))
				target->TriggerGlobalScript(0x22D, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11F (@0x6DB350, objdump):
	//  trigger 0x3E4 on the current node once; when no callstack ref
	//  remains, hide the HUD children at params+0x08/+0x0C/+0x10;
	//  Helper_62E140 on params+0x24 under CommonScriptNode; when no
	//  ref remains, install the Handler_6DB2E0 -> Handler_6DB290 pair
	//  in phase -1 against GlobalScriptsArray[257]; Decrease tail.
	static void State_6DB350(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->TriggerGlobalScript(0x3E4, nullptr);
		if (!thread->HasCallStackRef())
		{
			if (Node* target = ParamNode(node, 0x08))
				target->TriggerGlobalScript(0x11F, nullptr);
			if (!thread->HasCallStackRef())
			{
				if (Node* target = ParamNode(node, 0x0C))
					target->TriggerGlobalScript(0x11F, nullptr);
				if (!thread->HasCallStackRef())
				{
					if (Node* target = ParamNode(node, 0x10))
						target->TriggerGlobalScript(0x11F, nullptr);
					if (!thread->HasCallStackRef())
					{
						int target = (int)node->m_Parameters[0x24 / sizeof(uint32_t)];
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E140(thread, &target);
						if (!thread->HasCallStackRef())
							thread->StoreMethodInformation(&Handler_6DB2E0, -1, &Handler_6DB290,
							                               node, (Scriptbaked*)GlobalScriptsArray[257]);
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3C4 (@0x6DB410, objdump):
	//  trigger script 0x22D on the params+0x0C node (@0x86A340);
	//  Decrease tail.
	static void State_6DB410(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			if (Node* const target = ParamNode(node, 0x0C))
				target->TriggerGlobalScript(0x22D, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x496 (@0x6DB430, objdump):
	//  trigger script 0x22D on the params+0x10 node (@0x86A340);
	//  Decrease tail.
	static void State_6DB430(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			if (Node* const target = ParamNode(node, 0x10))
				target->TriggerGlobalScript(0x22D, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x6DC040, objdump):
	//  run Helper_6DBC60(thread, &out); when out is set, install the
	//  Handler_6DB0E0 -> Handler_6DB290 pair in phase 0 against
	//  GlobalScriptsArray[257] on the current node; Decrease tail.
	static void State_6DC040(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int out = 0;
		Helper_6DBC60(thread, &out);
		if (out != 0)
			thread->StoreMethodInformation(&Handler_6DB0E0, 0, &Handler_6DB290,
			                               node, (Scriptbaked*)GlobalScriptsArray[257]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x461 (@0x6DC090, objdump):
	//  run Helper_6DB600(thread, nullptr); then trigger script 0x461
	//  on the seven child HUD nodes at params+0x08..+0x20,
	//  yielding when a child schedules a continuation.
	static void State_6DC090(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_6DB600(thread, nullptr);
		for (int i = 0; i < 7; ++i)
		{
			if (thread->HasCallStackRef() || !node)
				break;
			if (Node* target = ParamNode(node, 0x08 + i * 4))
				target->TriggerGlobalScript(0x461, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E (@0x6DC150, objdump):
	//  initialize the HUD children at params+0x08/+0x0C/+0x10/+0x18
	//  through script 0x11E, yielding between children; then install the
	//  Handler_6DB290 -> Handler_6DB2E0 pair in phase -1 against
	//  GlobalScriptsArray[257] on the current node; Decrease tail.
	static void State_6DC150(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		static const int offsets[] = {0x08, 0x0C, 0x10, 0x18};
		for (int offset : offsets)
		{
			if (thread->HasCallStackRef() || !node)
				break;
			if (Node* target = ParamNode(node, offset))
				target->TriggerGlobalScript(0x11E, nullptr);
		}
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_6DB290, -1, &Handler_6DB2E0,
			                               node, (Scriptbaked*)GlobalScriptsArray[257]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x295 (@0x6DC1E0, objdump):
	//  read the Common +0x84 -> +0x6C chain node's params+0x28 and
	//  its +0x20 node's params+0x14; when the first is 0 or the
	//  second is 0xE, run Helper_6DBBD0 (disable sweep), else run
	//  Helper_6DBA40 (mixed sweep); Decrease tail.
	static void State_6DC1E0(ScriptThread* thread, void*)
	{
		Node* const chain6C = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x6C);
		const bool useDisable = !chain6C || ParamWord(chain6C, 0x28) == 0 ||
			(int)ParamWord(ParamNode(chain6C, 0x20), 0x14) == 0xE;
		if (useDisable)
			Helper_6DBBD0(thread, nullptr);
		else
			Helper_6DBA40(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x297 (@0x6DC240, objdump):
	//  run Helper_6DBBD0(thread, nullptr); Decrease tail.
	static void State_6DC240(ScriptThread* thread, void*)
	{
		Helper_6DBBD0(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3E4 (@0x6DDD10, objdump):
	//  reset both bracket sprites (params+0x30/+0x34); journal 0xF
	//  and zero params+0x44, journal 0x11 and copy it to
	//  params+0x4C, journal 0x10 and zero params+0x48, journal 0x12
	//  and zero params+0x50; install Handler_6DDC90 with a null
	//  second handler in phase -1 (null script) on the current node;
	//  Decrease tail.
	static void State_6DDD10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		if (Node* target = ParamNode(node, 0x30))
			target->TriggerGlobalScript(0x48D, nullptr);
		if (!thread->HasCallStackRef())
		{
			if (Node* target = ParamNode(node, 0x34))
				target->TriggerGlobalScript(0x48D, nullptr);
			if (!thread->HasCallStackRef())
			{
				node->_86B4B0(0xF);
				params[0x44 / sizeof(uint32_t)] = 0;
				node->_86B4B0(0x11);
				params[0x4C / sizeof(uint32_t)] = params[0x44 / sizeof(uint32_t)];
				node->_86B4B0(0x10);
				params[0x48 / sizeof(uint32_t)] = 0;
				node->_86B4B0(0x12);
				params[0x50 / sizeof(uint32_t)] = 0;
				thread->StoreMethodInformation(&Handler_6DDC90, -1, nullptr, node, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x498 (@0x6DDDB0, objdump):
	//  when *args != params+0x44: journal 0xD, set
	//  params+0x3C = params+0x54 - params+0x54*0.15, journal 0x11,
	//  params+0x4C = params+0x44, journal 0xF, params+0x44 = *args,
	//  and when the new value equals params+0x48 trigger script
	//  0x48D on the secondary bracket sprite; Decrease tail.
	static void State_6DDDB0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const int argWord = *(const int*)args;
		if (argWord != (int)params[0x44 / sizeof(uint32_t)])
		{
			node->_86B4B0(0xD);
			const float base = *(const float*)&params[0x54 / sizeof(uint32_t)];
			*(float*)&params[0x3C / sizeof(uint32_t)] = base - base * 0.15f;
			node->_86B4B0(0x11);
			params[0x4C / sizeof(uint32_t)] = params[0x44 / sizeof(uint32_t)];
			node->_86B4B0(0xF);
			params[0x44 / sizeof(uint32_t)] = (uint32_t)argWord;
			if (argWord == (int)params[0x48 / sizeof(uint32_t)])
				if (Node* target = ParamNode(node, 0x34))
					target->TriggerGlobalScript(0x48D, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x499 (@0x6DDE30, objdump):
	//  bracket-target update from *args (thread local 0 gates the
	//  placement helper): when *args equals params+0x44 or
	//  params+0x34, trigger 0x48D on that bracket sprite (bail to
	//  Decrease on a saved ref). When *args == params+0x48: a
	//  non-zero word decreases immediately, zero falls through to
	//  the 0x48D trigger. Otherwise journal 0x10, store *args to
	//  params+0x48; a null or params+0x34 word triggers 0x48D, else
	//  (local 0 clear) Helper_6DC260 places the marker and 0x495
	//  fires; Decrease tail.
	static void State_6DDE30(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const int argWord = *(const int*)args;
		int scriptId = 0x48D;
		if (argWord == (int)params[0x44 / sizeof(uint32_t)] ||
		    argWord == (int)params[0x34 / sizeof(uint32_t)])
		{
			if (Node* target = ParamNode(node, 0x34))
				target->TriggerGlobalScript(0x48D, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (argWord == (int)params[0x48 / sizeof(uint32_t)])
		{
			if (argWord != 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		else
		{
			node->_86B4B0(0x10);
			params[0x48 / sizeof(uint32_t)] = (uint32_t)argWord;
			if (argWord == 0 || argWord == (int)params[0x34 / sizeof(uint32_t)])
			{
				scriptId = 0x48D;
			}
			else
			{
				if (thread->CurrentLocalSlot(0) == 0)
				{
					int targetCopy = argWord;
					ScriptThread::CurrentScriptNode = node;
					Helper_6DC260(thread, &targetCopy);
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
				scriptId = 0x495;
			}
		}
		if (Node* target = ParamNode(node, 0x34))
			target->TriggerGlobalScript(scriptId, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x49A (@0x6DDF10, objdump):
	//  run Helper_6DDBC0(thread, nullptr) (the bracket marker tick);
	//  Decrease tail.
	static void State_6DDF10(ScriptThread* thread, void*)
	{
		Helper_6DDBC0(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x497 (@0x6DDF30, objdump):
	//  show both bracket sprites through script 0x495 (gated on no
	//  saved callstack ref); when clean, install the Handler_6DB2E0
	//  -> Handler_6DDC90 pair in phase 0 against
	//  GlobalScriptsArray[257] on the current node; Decrease tail.
	static void State_6DDF30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* target = ParamNode(node, 0x30))
			target->TriggerGlobalScript(0x495, nullptr);
		if (!thread->HasCallStackRef())
		{
			if (Node* target = ParamNode(node, 0x34))
				target->TriggerGlobalScript(0x495, nullptr);
			if (!thread->HasCallStackRef())
				thread->StoreMethodInformation(&Handler_6DB2E0, 0, &Handler_6DDC90,
				                               node, (Scriptbaked*)GlobalScriptsArray[257]);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_on_foot_root", "Node", false, true);
		inst->AddMember(0x879, nullptr, 0);
		inst->AddMember(0xb4c, nullptr, 0);
		inst->AddMember(0xe51, nullptr, 0);
		inst->AddMember(0xcbf, nullptr, 0);
		inst->AddMember(0xbed, nullptr, 0);
		inst->AddMember(0x87b, nullptr, 0);
		inst->AddMember(0xa79, nullptr, 0);
		inst->AddMember(0xf45, nullptr, 0);
		inst->AddMember(0xf46, nullptr, 0);
		inst->AddMember(0xf47, nullptr, 0);
		inst->AddMember(0xf48, nullptr, 0);
		inst->AddMember(0xf49, nullptr, 0);
		inst->AddMember(0xb3f, nullptr, 0);
		inst->AddMember(0xf4a, nullptr, 0);
		inst->AddMember(0xf4b, nullptr, 0);
		inst->AddMember(0xf4c, nullptr, 0);
		inst->AddMember(0xf4d, nullptr, 0);
		inst->AddMember(0xf4e, nullptr, 0);
		inst->AddMember(0xf4f, nullptr, 0);
		inst->AddMember(0xf50, nullptr, 0);
		inst->AddMember(0xf51, nullptr, 0);
		inst->AddMember(0xf52, nullptr, 0);
		inst->AddMember(0xf53, nullptr, 0);
		inst->AddMember(0xf54, nullptr, 0);
		inst->AddMember(0xf55, nullptr, 0);
		inst->AddMember(0xf56, nullptr, 0);
		inst->AddMember(0xf57, nullptr, 0);
		inst->AddMember(0xf58, nullptr, 0);
		inst->AddMember(0xf59, nullptr, 0);
		inst->AddMember(0xf5a, nullptr, 0);
		inst->SetField60(&Handler_6DB0E0);
		inst->AddMethod(0x11e, &Handler_6DB290, &State_6DC150);
		inst->AddMethod(0x11f, &Handler_6DB2E0, &State_6DB350);
		inst->AddMethod(0x13a, &Handler_6DB0E0, &State_6DC040);
		inst->AddMethod(0x13c, &Handler_6DB0E0, &State_6DB150);
		inst->AddMethod(0x13d, &Handler_6DB0E0, &State_6DB250);
		inst->AddMethod(0x295, &Handler_6DB2E0, &State_6DC1E0);
		inst->AddMethod(0x297, &Handler_6DB2E0, &State_6DC240);
		inst->AddMethod(0x3c4, &Handler_6DB2E0, &State_6DB410);
		inst->AddMethod(0x3e4, &Handler_6DDC90, &State_6DDD10);
		inst->AddMethod(0x461, &Handler_6DB0E0, &State_6DC090);
		inst->AddMethod(0x496, &Handler_6DB2E0, &State_6DB430);
		inst->AddMethod(0x497, &Handler_6DB2E0, &State_6DDF30);
		inst->AddMethod(0x498, &Handler_6DDC90, &State_6DDDB0);
		inst->AddMethod(0x499, &Handler_6DDC90, &State_6DDE30);
		inst->AddMethod(0x49a, &Handler_6DDC90, &State_6DDF10);
		inst->AddLocal(&Handler_6DB0E0, nullptr);
		inst->AddLocal(&Handler_6DB290, nullptr);
		inst->AddLocal(&Handler_6DB2E0, nullptr);
		inst->AddLocal(&Handler_6DDC90, tEntity);
		inst->CalculateSize();
		return inst;
	};
};

HUD_on_foot_root::Create();
