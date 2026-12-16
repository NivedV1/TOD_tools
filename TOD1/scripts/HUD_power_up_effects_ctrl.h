//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6EE800, Handler_6ED980 @0x6ED980, State_6ED9F0 @0x6ED9F0,
//    Handler_6EDAE0 @0x6EDAE0, State_6EE450 @0x6EE450, Handler_6EE4A0 @0x6EE4A0,
//    State_6EE670 @0x6EE670, State_6EE6B0 @0x6EE6B0, State_6EE6F0 @0x6EE6F0,
//    State_6EE730 @0x6EE730, State_6EE7A0 @0x6EE7A0,
//    Helper_6EDB30 @0x6EDB30, Helper_6EDC30 @0x6EDC30, Helper_6EE170 @0x6EE170,
//    Helper_6EE320 @0x6EE320.
//
//  HUD power-up effects controller: stretches the PowerUpOverlay sprite
//  (params+0x0C) over the virtual screen, drives the Cache29C effect
//  node (direct sends -10/-14/-15/-9 plus noise texture/intensity on
//  mode 4) and runs the V1..V4 sprite fade on the effects sprite.
//  The class registers 3 members (0xEEB..0xEED), 7 methods (0x13A
//  overlay resolve, 0x22E start effect, 0x22F reset, 0x28D mode set,
//  0x29D hold, 0x461 screen fit, 0x48C mode/arg set) and 7 locals (the
//  two null Handler locals plus the five Handler_6EE4A0 words).
//  Null guards here are port-side; native dereferences directly.
class HUD_power_up_effects_ctrl : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters byteOffset
	//  (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}
	static float ParamFloat(Node* node, int byteOffset)
	{
		const uint32_t bits = ParamWord(node, byteOffset);
		return *reinterpret_cast<const float*>(&bits);
	}

	//  Purpose: raw float field of a native object at a byte offset
	//  (the Sprite V1..V4 backing fields at +0x54/+0x5C/+0x64/+0x6C
	//  that Handler_6EE4A0 swaps through its setters).
	static float RawFloat(Node* node, int byteOffset)
	{
		return node ? *(const float*)((const char*)node + byteOffset) : 0.0f;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args)
	//  (character_powerup_ctrl SendScript precedent).
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: native @0x62E110 flag helper (per-file copy): bail when
	//  CurrentScriptNode params[0x88] is set or target null; else
	//  SetFlags((flags & 0xFFE)) on the target. *targetSlot holds a
	//  node word.
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: native @0x62E140 flag helper (per-file copy): bail when
	//  target equals CurrentScriptNode params+0x84, params+0x88 != 0,
	//  or target null; else SetFlags((flags & 0xFFE) | 1) on the target.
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

	//  Purpose: GFXEffect texture setter on the target node (asm shim
	//  to GFXEffect::SetNoiseTexture, mangled name from
	//  GFXEffect.cpp.o; GFXEffect.h is not included in this TU;
	//  default_GFX precedent). Native calls it with the Cache29C
	//  node as GFXEffect this.
	static void GfxSetNoiseTexture_8E3140(Node* target, const char* texturepath)
	{
		((HUD_power_up_effects_ctrl*)(void*)target)->SetNoiseTexture_8E3140(texturepath);
	}
	void SetNoiseTexture_8E3140(const char* texturepath)
		asm("_ZN9GFXEffect15SetNoiseTextureEPKc");

	//  Purpose: GFXEffect::SetNoiseIntensity (@0x659EF0, objdump):
	//  or's 8 into the byte at [this+0x14] and stores the float at
	//  +0x90. Inlined here as the same raw store on the target
	//  node, which is the object native passes as GFXEffect this.
	static void GfxSetNoiseIntensity_659EF0(Node* target, const float intensity)
	{
		if (!target)
			return;
		((uint8_t*)target)[0x14] |= 8;
		*(float*)((char*)target + 0x90) = intensity;
	}

	//  Purpose: the CacheScriptNode params+0x29C effect node that
	//  Helper_6EDB30/6EDC30/6EE170 send scripts -10/-14/-15/-9 to
	//  and journal 0x1F/0x20.. on.
	static Node* Cache29CNode()
	{
		return ParamNode(CacheScriptNode, 0x29C);
	}

	//  Purpose: frame-wait tail (native @0x6EE601/@0x6EE622 blocks):
	//  wait on Scene::TotalFrames + 1 (@A3DCE4) when scene-time
	//  synced, else Scene::NewFrameNumber + 1 (@A3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: field_60 thread handler @0x6ED980 (also thread handler
	//  for methods 0x13A/0x461; objdump): state 0 parks, states 1/2
	//  gate PopFromStackAndSetCurrent(2) when a saved callstack ref
	//  exists (-1 releases via PopFromCallstack @0x48E470, 1 returns,
	//  otherwise parks), any other state pops the callstack. Park
	//  tail: state 1, Sleeping set / SleepRealTime cleared, the
	//  GetSceneTime read is unconditional (dead bit-25 guard), sleep
	//  deadline -1. No AdjustStackSize (HUD_mission shape).
	static void Handler_6ED980(ScriptThread* thread)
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
		thread->GetSceneTime();
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: sleep thread handler @0x6EDAE0 (thread handler for
	//  methods 0x22E/0x48C; objdump): state 0 sets state 1 and
	//  SetSleepTime(-1.0f, false) (@0x48F2E0) then returns; states
	//  1/2 gate(2) and release unless the gate returns 1 (plain
	//  return); with no saved callstack ref they release at once;
	//  any other state releases via PopFromCallstack.
	static void Handler_6EDAE0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			break;
		default:
			break;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: effects fade local @0x6EE4A0 (the five locals installed
	//  by State_6EE670/6EE730/6EE7A0; objdump, jump table @0x6EE658
	//  states 0..5 -> init, gate2, gate2, gate3, gate5, gate5).
	//  Locals: slot0 = delay (0.1f), slot1 = hold timer, slot2 =
	//  life timer, slot3 = swap scratch, slot4 = hold flag. State 0
	//  AdjustStackSize(5) and seeds slot0/slot1/slot2/slot4, then
	//  falls into the common tail. Common tail: when slot4 is set,
	//  frame-park at state 1; else when slot1 >= slot0, zero slot1
	//  and swap the params+0x0C sprite's V1..V4 backing fields
	//  (+0x54/+0x5C/+0x64/+0x6C) through SetV1V (@0x8F3DE0),
	//  SetV2V (@0x8F3E60), SetV4V (@0x8F3F60), SetV3V (@0x8F3EE0).
	//  Both timers advance by Scene::RealTimePassed; when slot2
	//  exceeds params+0x08 it triggers global script 0x22F on the
	//  node (@0x86A340) gated by gate 3, then frame-parks at state 4.
	//  Release (gate -1) drops all 5 stack words + PopFromCallstack.
	static void Handler_6EE4A0(ScriptThread* thread)
	{
		Node* const node = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!thread || !node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const int state = thread->CurrentStackState();

		auto slotF = [&](const int idx) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(idx));
		};
		auto releaseTail = [&]() {
			for (int i = 0; i < 5; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](const int index) -> bool {
			if (!thread->HasCallStackRef())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(index);
			if (result == -1)
			{
				releaseTail();
				return false;
			}
			return result != 1;
		};
		auto park = [&](const int parkState) {
			thread->SetCurrentStackState(parkState);
			FrameWaitTail(thread);
		};
		auto commonTail = [&]() {
			if (thread->CurrentLocalSlot(4) != 0)
			{
				park(1);
				return;
			}
			if (!(slotF(1) < slotF(0)))
			{
				slotF(1) = 0.0f;
				if (Node* spriteNode = (Node*)(uintptr_t)parameters[0x0C / sizeof(uint32_t)])
				{
					Sprite* const sprite = (Sprite*)spriteNode;
					slotF(3) = RawFloat(spriteNode, 0x54);
					sprite->SetV1V(RawFloat(spriteNode, 0x5C));
					sprite->SetV2V(slotF(3));
					slotF(3) = RawFloat(spriteNode, 0x6C);
					sprite->SetV4V(RawFloat(spriteNode, 0x64));
					sprite->SetV3V(slotF(3));
				}
			}
			slotF(1) = slotF(1) + Scene::RealTimePassed;
			slotF(2) = slotF(2) + Scene::RealTimePassed;
			const float duration = ParamFloat(node, 0x08);
			if (slotF(2) > duration)
			{
				node->TriggerGlobalScript(0x22F, nullptr);
				if (!gate(3))
					return;
			}
			park(4);
		};

		switch (state)
		{
		case 0:
			thread->AdjustStackSize(5);
			slotF(0) = 0.1f;
			thread->CurrentLocalSlot(4) = 0;
			slotF(1) = 0.0f;
			slotF(2) = 0.0f;
			commonTail();
			return;
		case 1:
		case 2:
			if (!gate(2))
				return;
			commonTail();
			return;
		case 3:
			if (!gate(3))
				return;
			park(4);
			return;
		case 4:
		case 5:
			if (!gate(5))
				return;
			commonTail();
			return;
		default:
			releaseTail();
			return;
		}
	}

	//  Purpose: effect reset helper @0x6EDB30 (called by
	//  State_6EE670/6EE6B0 as (thread, nullptr); objdump): journals
	//  0x1F on the Cache29C node, zeroes its params+0x94, direct-sends
	//  -9 {1.0f, -1.0f, 0.0f, -1.0f} (@0x869E60) to it and -13 (null
	//  args), each gated on the thread callstack ref, disables the
	//  params+0x0C sprite via Helper_62E140 under CommonScriptNode,
	//  then resets its V1..V4 to {0, 1, 1, 0} via SetV1V/SetV2V/
	//  SetV3V/SetV4V. CurrentScriptNode is left at CommonScriptNode.
	static void Helper_6EDB30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const cacheNode = Cache29CNode();
		if (!cacheNode)
			return;
		cacheNode->_86B4B0(0x1F);
		if (cacheNode->m_Parameters)
			cacheNode->m_Parameters[0x94 / sizeof(uint32_t)] = 0;

		float buf4[4] = {1.0f, -1.0f, 0.0f, -1.0f};
		SendScript_869E60(cacheNode, -9, buf4);
		if (thread && thread->HasCallStackRef())
			return;
		SendScript_869E60(cacheNode, -13, nullptr);
		if (thread && thread->HasCallStackRef())
			return;

		if (node && node->m_Parameters)
		{
			int slot = (int)node->m_Parameters[0x0C / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
		if (thread && thread->HasCallStackRef())
			return;

		if (node)
		{
			if (Node* spriteNode = ParamNode(node, 0x0C))
			{
				Sprite* const sprite = (Sprite*)spriteNode;
				sprite->SetV1V(0.0f);
				sprite->SetV2V(1.0f);
				sprite->SetV3V(1.0f);
				sprite->SetV4V(0.0f);
			}
		}
	}

	//  Purpose: effect mode helper @0x6EDC30 (called by
	//  State_6EE6F0/6EE730 as (thread, nullptr); objdump): zeroes six
	//  Cache29C params floats (+0x98/+0x9C/+0xAC/+0xB0/+0xC0/+0xC4,
	//  journals 0x20/0x21/0x25/0x26/0x2A/0x2B on that node), then by
	//  params+0x04 mode: 10 -> send -10 {0.7,0.2,1.0}, 9 -> -10
	//  {0,0,0}, 6 -> -10 {1,1,1}, 2 -> -10 {1,1,0.5}, 3 -> -10
	//  {0,0.5,1}, 4 -> the full first phase (-10 {1,1,0}, -14
	//  {4.16f}, -15 {0.24f}, -9 {1,-1,0.58,-1}, property 0x46
	//  read (@0x86A6A0) and written back (@0x86BB80) on the
	//  Cache29C params+0xD8 node, SetNoiseTexture (@0x8E3140) and
	//  SetNoiseIntensity(0.48f) (@0x659EF0) on Cache29C, journal
	//  0x1F + params+0x94 = 1), other modes skip the -10 send. The
	//  second phase (skipped for mode 4, which jumps to the tail)
	//  sends -14 {2.0f}, -15 {0.32f}, -9 {1,-1,0.5,-1}, journals
	//  0x1F and sets Cache29C params+0x94 = 1. Tail (all modes):
	//  journal 0x32 on Cache29C, zero its params+0xE0, setters
	//  0x16E = 1 and 0x28 = 0.3f on the params+0x0C node, enable it
	//  via Helper_62E110 under CommonScriptNode. Every direct send
	//  (@0x869E60) is gated on the thread callstack ref.
	static void Helper_6EDC30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const cacheNode = Cache29CNode();
		if (!node || !node->m_Parameters || !cacheNode || !cacheNode->m_Parameters)
			return;
		uint32_t* const cacheParams = cacheNode->m_Parameters;
		const struct { uint32_t journal; int offset; } zeroes[6] = {
			{0x20, 0x98}, {0x21, 0x9C}, {0x25, 0xAC}, {0x26, 0xB0}, {0x2A, 0xC0}, {0x2B, 0xC4}};
		for (int i = 0; i < 6; ++i)
		{
			cacheNode->_86B4B0(zeroes[i].journal);
			cacheParams[zeroes[i].offset / sizeof(uint32_t)] = 0;
		}

		const int32_t mode = (int32_t)ParamWord(node, 0x04);
		auto gatedSend = [&](int scriptId, void* args) -> bool {
			SendScript_869E60(cacheNode, scriptId, args);
			return !(thread && thread->HasCallStackRef());
		};

		bool skipSecondPhase = false;
		if (mode == 4)
		{
			float buf3[3] = {1.0f, 1.0f, 0.0f};
			if (!gatedSend(-10, buf3))
				return;
			float buf1[1] = {4.16f};
			if (!gatedSend(-14, buf1))
				return;
			float buf15 = 0.24f;
			if (!gatedSend(-15, &buf15))
				return;
			float buf4[4] = {1.0f, -1.0f, 0.58f, -1.0f};
			if (!gatedSend(-9, buf4))
				return;
			if (Node* noiseNode = ParamNode(cacheNode, 0xD8))
			{
				uint32_t propWord = 0;
				noiseNode->GetScriptEntityPropertyValue(0x46, (uint8_t*)&propWord);
				noiseNode->_86BB80(0x46, &propWord);
				GfxSetNoiseTexture_8E3140(cacheNode, (const char*)(uintptr_t)propWord);
			}
			GfxSetNoiseIntensity_659EF0(cacheNode, 0.48f);
			cacheNode->_86B4B0(0x1F);
			cacheParams[0x94 / sizeof(uint32_t)] = 1;
			skipSecondPhase = true;
		}
		else if (mode == 2 || mode == 3 || mode == 6 || mode == 9 || mode == 10)
		{
			float buf3[3] = {0.0f, 0.0f, 0.0f};
			if (mode == 10) { buf3[0] = 0.7f; buf3[1] = 0.2f; buf3[2] = 1.0f; }
			else if (mode == 6) { buf3[0] = 1.0f; buf3[1] = 1.0f; buf3[2] = 1.0f; }
			else if (mode == 2) { buf3[0] = 1.0f; buf3[1] = 1.0f; buf3[2] = 0.5f; }
			else if (mode == 3) { buf3[0] = 0.0f; buf3[1] = 0.5f; buf3[2] = 1.0f; }
			if (!gatedSend(-10, buf3))
				return;
		}

		if (!skipSecondPhase)
		{
			float buf14 = 2.0f;
			if (!gatedSend(-14, &buf14))
				return;
			float buf15 = 0.32f;
			if (!gatedSend(-15, &buf15))
				return;
			float buf4[4] = {1.0f, -1.0f, 0.5f, -1.0f};
			if (!gatedSend(-9, buf4))
				return;
			cacheNode->_86B4B0(0x1F);
			cacheParams[0x94 / sizeof(uint32_t)] = 1;
		}

		cacheNode->_86B4B0(0x32);
		cacheParams[0xE0 / sizeof(uint32_t)] = 0;
		if (Node* spriteNode = ParamNode(node, 0x0C))
		{
			const int one = 1;
			spriteNode->CallPropertySetter(0x16E, &one);
			const float opacity = 0.3f;
			spriteNode->CallPropertySetter(0x28, &opacity);
			int slot = (int)ParamWord(node, 0x0C);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
		}
	}

	//  Purpose: effect start helper @0x6EE170 (called by State_6EE7A0
	//  as (thread, nullptr); objdump): direct-sends -10 {0.8,0.15,0},
	//  -14 {2.0f}, -15 {0.32f}, -9 {1,-1,0.5,-1} (@0x869E60) to the
	//  Cache29C node, each gated on the thread callstack ref, then
	//  journals 0x1F on Cache29C, sets its params+0x94 = 1, fires
	//  setters 0x16E = 1 and 0x28 = 0.3f on the params+0x0C node and
	//  enables it via Helper_62E110 under CommonScriptNode.
	static void Helper_6EE170(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const cacheNode = Cache29CNode();
		if (!node || !node->m_Parameters || !cacheNode)
			return;
		auto gatedSend = [&](int scriptId, void* args) -> bool {
			SendScript_869E60(cacheNode, scriptId, args);
			return !(thread && thread->HasCallStackRef());
		};
		float buf10[3] = {0.8f, 0.15f, 0.0f};
		if (!gatedSend(-10, buf10))
			return;
		float buf14 = 2.0f;
		if (!gatedSend(-14, &buf14))
			return;
		float buf15 = 0.32f;
		if (!gatedSend(-15, &buf15))
			return;
		float buf4[4] = {1.0f, -1.0f, 0.5f, -1.0f};
		if (!gatedSend(-9, buf4))
			return;

		cacheNode->_86B4B0(0x1F);
		if (cacheNode->m_Parameters)
			cacheNode->m_Parameters[0x94 / sizeof(uint32_t)] = 1;
		if (Node* spriteNode = ParamNode(node, 0x0C))
		{
			const int one = 1;
			spriteNode->CallPropertySetter(0x16E, &one);
			const float opacity = 0.3f;
			spriteNode->CallPropertySetter(0x28, &opacity);
			int slot = (int)ParamWord(node, 0x0C);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot);
		}
	}

	//  Purpose: overlay resolve helper @0x6EE320 (called by
	//  State_6EE450 as (thread, &outFlag); objdump): FindNode
	//  "PowerUpOverlay" (@0x88EB60) under the current node, journal 2,
	//  store it at params+0x0C; gated on the thread callstack ref.
	//  Positions it at {GetScreenLeft (@0x485540 on tBuiltin
	//  @0xA3B578), GetScreenTop (@0x485500), 0, 0} via SetPos
	//  (@0x88D6C0), then sizes it to {right-left, bottom-top, 0, 0}
	//  from GetScreenRight (@0x485560) / GetScreenBottom (@0x485520)
	//  / the repeated left/top reads via SetSpriteSize (@0x8F3AA0),
	//  and sets *outFlag = 1.
	static void Helper_6EE320(ScriptThread* thread, int* outFlag)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		int findArgs[2] = {0, (int)(uintptr_t)"PowerUpOverlay"};
		node->FindNode_Impl(findArgs);
		node->_86B4B0(2);
		node->m_Parameters[0x0C / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread && thread->HasCallStackRef())
			return;
		Node* const overlay = ParamNode(node, 0x0C);
		if (!overlay || !tBuiltin)
			return;
		float left = 0.0f, top = 0.0f;
		tBuiltin->GetScreenLeftInVirtualUnits(&left);
		tBuiltin->GetScreenTopInVirtualUnits(&top);
		overlay->SetPos(Vector4f(left, top, 0.0f, 0.0f));

		float right = 0.0f, bottom = 0.0f, left2 = 0.0f, top2 = 0.0f;
		tBuiltin->GetScreenRightInVirtualUnits(&right);
		tBuiltin->GetScreenLeftInVirtualUnits(&left2);
		tBuiltin->GetScreenBottomInVirtualUnits(&bottom);
		tBuiltin->GetScreenTopInVirtualUnits(&top2);
		((Sprite*)overlay)->SetSpriteSize(Vector4f(right - left2, bottom - top2, 0.0f, 0.0f));
		if (outFlag)
			*outFlag = 1;
	}

	//  Purpose: paired state for method 0x13A (@0x6EE450, objdump):
	//  runs Helper_6EE320 (thread, &outFlag); when the flag is set
	//  and no callstack ref is saved, pairs Handler_6ED980 with
	//  Handler_6EDAE0 via StoreMethodInformation phase 0 (@0x48CE10,
	//  GlobalScriptsArray[379] @0xA3BD90); tail decrease.
	static void State_6EE450(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int outFlag = 0;
		Helper_6EE320(thread, &outFlag);
		if (outFlag != 0 && !thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_6ED980, 0, &Handler_6EDAE0,
			                               node, (Scriptbaked*)GlobalScriptsArray[379]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x461 (@0x6ED9F0, objdump):
	//  fits the params+0x0C sprite to the virtual screen: positions
	//  it at {GetScreenLeft, GetScreenTop (@0x485540/@0x485500 on
	//  tBuiltin @0xA3B578), 0, 0} via SetPos (@0x88D6C0), then sizes
	//  it to {right-left, bottom-top, 0, 0} via SetSpriteSize
	//  (@0x8F3AA0); tail decrease.
	static void State_6ED9F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !tBuiltin)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		float left = 0.0f, top = 0.0f;
		tBuiltin->GetScreenLeftInVirtualUnits(&left);
		tBuiltin->GetScreenTopInVirtualUnits(&top);
		if (Node* spriteNode = ParamNode(node, 0x0C))
		{
			spriteNode->SetPos(Vector4f(left, top, 0.0f, 0.0f));
			float right = 0.0f, bottom = 0.0f, left2 = 0.0f, top2 = 0.0f;
			tBuiltin->GetScreenRightInVirtualUnits(&right);
			tBuiltin->GetScreenLeftInVirtualUnits(&left2);
			tBuiltin->GetScreenBottomInVirtualUnits(&bottom);
			tBuiltin->GetScreenTopInVirtualUnits(&top2);
			((Sprite*)spriteNode)->SetSpriteSize(Vector4f(right - left2, bottom - top2, 0.0f, 0.0f));
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x22E (@0x6EE7A0, objdump):
	//  journals 1 on the node, stores args[0] to params+0x08, runs
	//  Helper_6EE170(thread, nullptr) under this node; when no
	//  callstack ref is saved, pairs Handler_6EDAE0 with
	//  Handler_6EE4A0 via StoreMethodInformation phase -1
	//  (@0x48CDF0, GlobalScriptsArray[379]); tail decrease.
	static void State_6EE7A0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(1);
		if (args)
			node->m_Parameters[0x08 / sizeof(uint32_t)] = *reinterpret_cast<const uint32_t*>(args);
		ScriptThread::CurrentScriptNode = node;
		Helper_6EE170(thread, nullptr);
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_6EDAE0, -1, &Handler_6EE4A0,
			                               node, (Scriptbaked*)GlobalScriptsArray[379]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x48C (@0x6EE730, objdump):
	//  journals 0 then 1 on the node, stores args[0]/args[1] to
	//  params+0x04/+0x08, runs Helper_6EDC30(thread, nullptr) under
	//  this node; when no callstack ref is saved, pairs
	//  Handler_6EDAE0 with Handler_6EE4A0 via StoreMethodInformation
	//  phase -1 (@0x48CDF0, GlobalScriptsArray[379]); tail decrease.
	static void State_6EE730(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0);
		const uint32_t* argWords = args ? reinterpret_cast<const uint32_t*>(args) : nullptr;
		node->_86B4B0(1);
		if (argWords)
		{
			node->m_Parameters[0x04 / sizeof(uint32_t)] = argWords[0];
			node->m_Parameters[0x08 / sizeof(uint32_t)] = argWords[1];
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_6EDC30(thread, nullptr);
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_6EDAE0, -1, &Handler_6EE4A0,
			                               node, (Scriptbaked*)GlobalScriptsArray[379]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x22F (@0x6EE670, objdump):
	//  runs Helper_6EDB30(thread, nullptr); when no callstack ref is
	//  saved, pairs Handler_6EE4A0 with Handler_6EDAE0 via
	//  StoreMethodInformation phase -1 (@0x48CDF0,
	//  GlobalScriptsArray[379]); tail decrease.
	static void State_6EE670(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_6EDB30(thread, nullptr);
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_6EE4A0, -1, &Handler_6EDAE0,
			                               node, (Scriptbaked*)GlobalScriptsArray[379]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x29D (@0x6EE6B0, objdump):
	//  runs Helper_6EDB30(thread, nullptr); when no callstack ref is
	//  saved, sets the fade local slot 4 (hold flag, at
	//  CurrentLocalOffset +4 words) to 1; tail decrease.
	static void State_6EE6B0(ScriptThread* thread, void*)
	{
		Helper_6EDB30(thread, nullptr);
		if (!thread->HasCallStackRef())
			thread->CurrentLocalSlot(4) = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x28D (@0x6EE6F0, objdump):
	//  runs Helper_6EDC30(thread, nullptr); when no callstack ref is
	//  saved, clears the fade local slot 4 (hold flag) to 0; tail
	//  decrease.
	static void State_6EE6F0(ScriptThread* thread, void*)
	{
		Helper_6EDC30(thread, nullptr);
		if (!thread->HasCallStackRef())
			thread->CurrentLocalSlot(4) = 0;
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_power_up_effects_ctrl", "Node", false, true);
		inst->AddMember(0xeeb, nullptr, 0);
		inst->AddMember(0xeec, nullptr, 0);
		inst->AddMember(0xeed, nullptr, 0);
		inst->SetField60(&Handler_6ED980);
		inst->AddMethod(0x13a, &Handler_6ED980, &State_6EE450);
		inst->AddMethod(0x22e, &Handler_6EDAE0, &State_6EE7A0);
		inst->AddMethod(0x22f, &Handler_6EE4A0, &State_6EE670);
		inst->AddMethod(0x28d, &Handler_6EE4A0, &State_6EE6F0);
		inst->AddMethod(0x29d, &Handler_6EE4A0, &State_6EE6B0);
		inst->AddMethod(0x461, &Handler_6ED980, &State_6ED9F0);
		inst->AddMethod(0x48c, &Handler_6EDAE0, &State_6EE730);
		inst->AddLocal(&Handler_6ED980, nullptr);
		inst->AddLocal(&Handler_6EDAE0, nullptr);
		inst->AddLocal(&Handler_6EE4A0, tNUMBER);
		inst->AddLocal(&Handler_6EE4A0, tNUMBER);
		inst->AddLocal(&Handler_6EE4A0, tNUMBER);
		inst->AddLocal(&Handler_6EE4A0, tNUMBER);
		inst->AddLocal(&Handler_6EE4A0, tTRUTH);
		inst->CalculateSize();
		return inst;
	};
};

HUD_power_up_effects_ctrl::Create();
