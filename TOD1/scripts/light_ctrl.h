//  Ported from TOD-GOG.exe (objdump).
//  Ctor @0x7292A0; field_60 @0x728F60; 3 members, 4 methods, 4 locals,
//  6 distinct bodies (Handler_728F60, Handler_728FD0, State_729130,
//  State_729180, State_7291E0, State_729240).
//  Purpose: light_ctrl flickers a Light's brightness: Handler_728FD0
//  (method 0x508 driver, locals slot0=timer, slot1=target brightness,
//  slot2=per-frame step) draws a new random target around params+4/+8
//  when its timer expires and eases the light brightness toward it
//  via Light::SetBrightness (@0x728F10); methods 0x161/0x507/0x19F
//  install/uninstall that ticker, and 0x508 stops it.
class light_ctrl : public Scriptbaked
{
public:
	//  Purpose: read a float parameter word at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static float ParamFloat(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? *(const float*)&node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0.0f;
	}

	//  Purpose: native @0x62E110 flag helper (HUD_countdown copy):
	//  bail when Common params[0x88] is set or target null; else
	//  SetFlags on the target node with (flags & 0xFFE).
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

	//  Purpose: native @0x62E140 flag helper (HUD_countdown copy):
	//  bail when target equals CurrentScriptNode params+0x84,
	//  params+0x88 != 0, or target null; else
	//  SetFlags((flags & 0xFFE) | 1) on the target.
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

	//  Purpose: native @0x48CDF0 phase -1: register (state, thread)
	//  pair with the phase -1 method-info record (HUD_combo_reaction_sign
	//  InstallStatePair_48CDF0 copy: StoreMethodInformation with
	//  field_4 = -1).
	static void InstallStatePair_48CDF0(ScriptThread* const thread,
	                                    void (*threadFn)(ScriptThread*),
	                                    void (*stateFn)(ScriptThread*, void*),
	                                    Node* node, Scriptbaked* global)
	{
		thread->StoreMethodInformation(threadFn, -1, stateFn, node, global);
	}

	//  Purpose: native @0x48CE10 phase 0 variant of the same install
	//  (HUD_combo_reaction_sign InstallStatePair_48CE10 copy).
	static void InstallStatePair_48CE10(ScriptThread* const thread,
	                                    void (*threadFn)(ScriptThread*),
	                                    void (*stateFn)(ScriptThread*, void*),
	                                    Node* node, Scriptbaked* global)
	{
		thread->StoreMethodInformation(threadFn, 0, stateFn, node, global);
	}

	//  Purpose: Light brightness read/write at the native raw
	//  offsets (TOD1/Light.h layout: m_LightProperties at node+0x70,
	//  m_Brightness at node+0x90, flags at node+0x94 with Enabled bit
	//  0x20). LightSetBrightness replicates Light::SetBrightness
	//  @0x728F10 exactly (clamp to [0,2], set the Enabled flag and
	//  store only on change) without requiring the Light type here.
	static float LightBrightness(const Node* node)
	{
		return node ? *(const float*)((const char*)node + 0x90) : 0.0f;
	}

	static void LightSetBrightness(Node* node, float brightness)
	{
		if (!node)
			return;
		if (brightness < 0.0f)
			brightness = 0.0f;
		else if (brightness > 2.0f)
			brightness = 2.0f;
		float* const slot = (float*)((char*)node + 0x90);
		if (*slot != brightness)
		{
			uint32_t* const flags = (uint32_t*)((char*)node + 0x94);
			*flags |= 0x20;
			*slot = brightness;
		}
	}

	//  Purpose: park thread handler @0x728F60 (field_60; thread
	//  handler for methods 0x161/0x19F/0x507; objdump): state 0
	//  falls straight into the park epilogue, states 1/2 pop via
	//  @48E8F0(2) when a saved callstack ref exists, any other
	//  state pops the callstack. No AdjustStackSize and no
	//  stack-size decrement (HUD_mission Handler_6D8660 shape).
	static void Handler_728F60(ScriptThread* thread)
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

	//  Purpose: flicker ticker/local @0x728FD0 (thread handler for
	//  method 0x508; 3 tNUMBER locals: slot0 timer, slot1 target
	//  brightness, slot2 per-frame step; objdump): state 0 adjusts
	//  the stack by 3, zeroes slot0, sets slot1 = params+8 float and
	//  applies it via Light::SetBrightness (@0x728F10); states 1/2
	//  gate pop(2) (-1 -> release dropping 3 stack words, 1 ->
	//  plain return), other states release likewise. Common body:
	//  when slot0 > 0.1f ([0x9B38F4]) draw Rand_number (@0x484FA0 on
	//  tBuiltin) and set slot1 = rand*2*params+4 - params+4 +
	//  params+8, slot0 = 0; slot2 = (slot1 - brightness) * 15 *
	//  Scene::TimePassed (@0xA3DCC4) ([0x9BEE9C] = 15); apply
	//  brightness + slot2 clamped via SetBrightness; slot0 +=
	//  Scene::TimePassed; state = 1; frame-wait tail (TotalFrames+1
	//  @0xA3DCE4 when scene-time synced, else NewFrameNumber+1
	//  @0xA3DCE0). The node is the current stack element's node.
	static void Handler_728FD0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		auto release = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(3);
			//  Slot references are taken after AdjustStackSize
			//  (it may grow the flat stack storage).
			*(float*)&thread->CurrentLocalSlot(0) = 0.0f;
			*(float*)&thread->CurrentLocalSlot(1) =
				*(const float*)&params[0x08 / sizeof(uint32_t)];
			LightSetBrightness(node, *(float*)&thread->CurrentLocalSlot(1));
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

		float& slot0 = *(float*)&thread->CurrentLocalSlot(0);
		float& slot1 = *(float*)&thread->CurrentLocalSlot(1);
		float& slot2 = *(float*)&thread->CurrentLocalSlot(2);

		if (slot0 > 0.1f)
		{
			float randBuf = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randBuf);
			const float amp = *(const float*)&params[0x04 / sizeof(uint32_t)];
			const float base = *(const float*)&params[0x08 / sizeof(uint32_t)];
			slot1 = randBuf * 2.0f * amp - amp + base;
			slot0 = 0.0f;
		}

		slot2 = (slot1 - LightBrightness(node)) * 15.0f * Scene::TimePassed;
		LightSetBrightness(node, LightBrightness(node) + slot2);
		slot0 += Scene::TimePassed;

		thread->GetCurrentStackElement()->m_Current = 1;
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: paired state for method 0x508 (@0x729130,
	//  objdump): runs Helper_62E140 on the current node under
	//  CommonScriptNode (left set as native); when the thread has
	//  no saved callstack ref, installs the (Handler_728FD0, null)
	//  pair via @0x48CDF0 (node, no global script). Ends with
	//  DecreaseStateMessageCount (@0x48CD50).
	static void State_729130(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !thread)
			return;

		int slot = (int)(uintptr_t)node;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, &slot);

		if (!thread->HasCallStackRef())
			InstallStatePair_48CDF0(thread, &Handler_728FD0, nullptr, node, nullptr);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x729180,
	//  objdump): when params+0x0C word is non-zero, installs the
	//  (Handler_728F60, Handler_728FD0) pair via @0x48CE10 (node,
	//  GlobalScriptsArray[26] @0xA3B80C) and decreases; otherwise
	//  runs Helper_62E140 on the node under CommonScriptNode and
	//  decreases.
	static void State_729180(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;

		if (node->m_Parameters[0x0C / sizeof(uint32_t)] != 0)
		{
			InstallStatePair_48CE10(thread, &Handler_728F60, &Handler_728FD0, node,
			                        (Scriptbaked*)GlobalScriptsArray[26]);
		}
		else
		{
			int slot = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x507 (@0x7291E0,
	//  objdump): runs Helper_62E110 on the current node under
	//  CommonScriptNode (left set as native); when the thread has
	//  no saved callstack ref, installs the (Handler_728F60,
	//  Handler_728FD0) pair via @0x48CE10 (node, Global[26]).
	//  Ends with DecreaseStateMessageCount.
	static void State_7291E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !thread)
			return;

		int slot = (int)(uintptr_t)node;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, &slot);

		if (!thread->HasCallStackRef())
			InstallStatePair_48CE10(thread, &Handler_728F60, &Handler_728FD0, node,
			                        (Scriptbaked*)GlobalScriptsArray[26]);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19F (@0x729240,
	//  objdump): body identical to State_7291E0 (Helper_62E110
	//  under CommonScriptNode, gated @0x48CE10 pair install,
	//  Decrease tail).
	static void State_729240(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !thread)
			return;

		int slot = (int)(uintptr_t)node;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, &slot);

		if (!thread->HasCallStackRef())
			InstallStatePair_48CE10(thread, &Handler_728F60, &Handler_728FD0, node,
			                        (Scriptbaked*)GlobalScriptsArray[26]);

		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("light_ctrl", "Light", false, true);
		inst->AddMember(0x11ae, (char*)"0.500000", 0);
		inst->AddMember(0x11af, (char*)"1.000000", 0);
		inst->AddMember(0x11b0, (char*)"false", 0);
		inst->SetField60(&Handler_728F60);
		inst->AddMethod(0x161, &Handler_728F60, &State_729180);
		inst->AddMethod(0x19f, &Handler_728F60, &State_729240);
		inst->AddMethod(0x507, &Handler_728F60, &State_7291E0);
		inst->AddMethod(0x508, &Handler_728FD0, &State_729130);
		inst->AddLocal(&Handler_728F60, nullptr);
		inst->AddLocal(&Handler_728FD0, tNUMBER);
		inst->AddLocal(&Handler_728FD0, tNUMBER);
		inst->AddLocal(&Handler_728FD0, tNUMBER);
		inst->CalculateSize();
		return inst;
	};
};

light_ctrl::Create();
