class Particle_on_Hit : public Scriptbaked
{
public:
	//  Purpose: read a Node parameter word at byteOffset (port-side
	//  guard; native dereferences node->m_Parameters directly).
	static uint32_t ParamWord(Node* node, const int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: element word of a script list handle: [[listWord+4]+4]
	//  plus typeScale*imm (AA_chain_gun ListWordByScaleImm shape; the
	//  native call sites imul the GlobalScriptsArray[65] +0x24 stride).
	static uint32_t ListWordByScaleImm(const uint32_t listWord, DataType* type, const int imm)
	{
		if (!listWord || listWord < 0x1000000 || !type)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid || mid < 0x1000000)
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base || base < 0x1000000)
			return 0;
		const int scale = *(const int*)((const char*)type + 0x24);
		return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * imm));
	}

	//  Result of the shared pop gate (@48E8F0) used by the two state
	//  machines below: continue with the next native block, return from
	//  the handler, or release the local frame (tail @0x794E01 /
	//  0x7956CF).
	enum GateAction { GATE_CONTINUE, GATE_RETURN, GATE_RELEASE };

	//  Purpose: one gated pop. Native shapes differ only in what a pop
	//  result of 0 does: continue-shaped gates (1/2/3/6) fall through to
	//  the next block, release-shaped gates go to the frame-release tail.
	static GateAction RunGate(ScriptThread* thread, const int words, const bool releaseOnZero)
	{
		if (!thread->HasCallStackRef())
			return releaseOnZero ? GATE_RELEASE : GATE_CONTINUE;
		const int result = thread->PopFromStackAndSetCurrent(words);
		if (result == 1)
			return GATE_RETURN;
		if (result == -1)
			return GATE_RELEASE;
		return releaseOnZero ? GATE_RELEASE : GATE_CONTINUE;
	}

	//  Purpose: @0x794B20 helper invoked by State_794B90 (method 0x13A):
	//  FindNode("Sound") (@88EB60) under CurrentScriptNode, journal
	//  _86B4B0(9), store it into params+0x28; when no saved callstack
	//  ref appeared, FindNode("TargetCtrl") and, if still none, set
	//  *out = 1.
	static void Helper_794B20(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		int found[2] = {0, (int)(uintptr_t)"Sound"};
		node->FindNode_Impl(found);
		node->_86B4B0(9);
		node->m_Parameters[0x28 / sizeof(uint32_t)] = (uint32_t)found[0];

		if (thread && thread->HasCallStackRef())
			return;
		int target[2] = {0, (int)(uintptr_t)"TargetCtrl"};
		node->FindNode_Impl(target);
		if (thread && thread->HasCallStackRef())
			return;
		if (out)
			*out = 1;
	}

	//  Purpose: park thread handler @0x794A50 (field_60; thread
	//  handler for methods 0x13A/0x13C/0x161; objdump): no
	//  AdjustStackSize on state 0, states 1/2 pop(2) with no stack
	//  decrement, park epilogue (Lever_Root Handler_728D10 pattern).
	static void Handler_794A50(ScriptThread* thread)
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

	//  Purpose: script-local hit reaction state machine @0x795520
	//  (tENTITY local; installed by State_D7/State_19F/State_161): a
	//  10-state jump-table machine (native table @0x7956E0). State 0
	//  reserves one stack slot; params+0x10 selects the delay branch,
	//  params+0x18 installs the Handler_795520 -> Handler_794BB0 pair
	//  (@48CDF0) against script Particle_on_Hit or pushes the
	//  Handler_794BB0 frame (@48E700). States 4/5 re-push that pair;
	//  6/7 skip the delay check and frame-wait; 8/9 fall into it.
	//  params+0x14 > 0 draws a Rand_number (@484FA0) delay scaled by it
	//  and sleeps (@48F2E0); otherwise state 8 waits one frame
	//  (Scene::TotalFrames / NewFrameNumber + 1). Invalid states drop
	//  one stack word and pop the callstack.
	static void Handler_795520(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		auto* const element = thread->GetCurrentStackElement();
		Node* const node = element->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const unsigned int state = element->m_Current;
		const unsigned int localOffset = (unsigned int)element->m_LocalOffset;

		if (state > 9)
		{
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}
		if (state == 0)
			thread->AdjustStackSize(1);

		auto release = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto checkDelay = [&]() {
			const float delay = *(float*)&parameters[0x14 / sizeof(uint32_t)];
			if (delay > 0.0f)
			{
				float r = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&r);
				float& local0 = *(float*)&thread->StackSlotAt(localOffset);
				local0 = r * delay;
				element->m_Current = 4;
				thread->SetSleepTime(local0, false);
				return;
			}
			element->m_Current = 8;
			if (thread->IsSceneTimeSynced())
				thread->SetFrameWait(Scene::TotalFrames + 1);
			else
				thread->SetFrameWait(Scene::NewFrameNumber + 1);
		};
		auto pushParticle = [&]() {
			thread->PushToCallStack(&Handler_794BB0, 0, node,
			                        Scriptbaked::GetGlobalScriptByName("Particle_on_Hit"));
		};

		switch (state)
		{
		case 0:
			if (parameters[0x10 / sizeof(uint32_t)] == 0)
				break;
			if (parameters[0x18 / sizeof(uint32_t)] != 0)
			{
				thread->StoreMethodInformation(&Handler_795520, -1, &Handler_794BB0,
				                               node, Scriptbaked::GetGlobalScriptByName("Particle_on_Hit"));
				if (!thread->HasCallStackRef())
					break;
				const GateAction action = RunGate(thread, 3, false);
				if (action == GATE_RETURN)
					return;
				if (action == GATE_RELEASE)
				{
					release();
					return;
				}
				break;
			}
			element->m_Current = 1;
			pushParticle();
			return;

		case 1:
		case 2:
			{
				const GateAction action = RunGate(thread, 2, false);
				if (action == GATE_RETURN)
					return;
				if (action == GATE_RELEASE)
				{
					release();
					return;
				}
			}
			break;

		case 3:
			{
				const GateAction action = RunGate(thread, 3, false);
				if (action == GATE_RETURN)
					return;
				if (action == GATE_RELEASE)
				{
					release();
					return;
				}
			}
			break;

		case 4:
		case 5:
			{
				const GateAction action = RunGate(thread, 5, false);
				if (action == GATE_RETURN)
					return;
				if (action == GATE_RELEASE)
				{
					release();
					return;
				}
			}
			element->m_Current = 6;
			pushParticle();
			return;

		case 6:
		case 7:
			{
				const GateAction action = RunGate(thread, 7, false);
				if (action == GATE_RETURN)
					return;
				if (action == GATE_RELEASE)
				{
					release();
					return;
				}
			}
			element->m_Current = 8;
			if (thread->IsSceneTimeSynced())
				thread->SetFrameWait(Scene::TotalFrames + 1);
			else
				thread->SetFrameWait(Scene::NewFrameNumber + 1);
			return;

		case 8:
		case 9:
			{
				const GateAction action = RunGate(thread, 9, false);
				if (action == GATE_RETURN)
					return;
				if (action == GATE_RELEASE)
				{
					release();
					return;
				}
			}
			break;
		}

		checkDelay();
	}

	//  Purpose: script-local particle-hit transition handler
	//  @0x794BB0 (three typed slots; installed by State_D7/0x19F): a
	//  16-state jump-table machine (native table @0x7954DC). State 0
	//  reserves 8 stack words, seeds local[3..6] with the identity
	//  quaternion, gets the node's world position (@88CA80) and world
	//  orientation (@88CAE0), then dispatches on params+0x0C. Each
	//  selector reads a Cache params+0x3F0 list65 element at a fixed
	//  scaled offset (journal 0xDC), sends it TriggerGlobalScript(0xF6,
	//  {local[0..6]}), gates, and selectors 0/2 additionally send
	//  params+0x28's node a Cache params+0x3D8 list element via
	//  TriggerGlobalScript(0xE6, {element, -1}). Gates continue for
	//  states 1/2/3/6 and release otherwise; the release tail drops 8
	//  stack words and pops the callstack.
	static void Handler_794BB0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		auto* const element = thread->GetCurrentStackElement();
		Node* const node = element->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		const unsigned int state = element->m_Current;
		const unsigned int localOffset = (unsigned int)element->m_LocalOffset;

		auto slot = [&](const int index) -> int& {
			return thread->StackSlotAt(localOffset + (unsigned int)index);
		};
		auto slotF = [&](const int index) -> float& {
			return *(float*)&thread->StackSlotAt(localOffset + (unsigned int)index);
		};
		auto release = [&]() {
			for (int i = 0; i < 8; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		//  Returns false when the caller must stop (return or release).
		auto gateContinue = [&](const int words) -> bool {
			const GateAction action = RunGate(thread, words, false);
			if (action == GATE_RELEASE)
				release();
			return action == GATE_CONTINUE;
		};
		auto gateRelease = [&](const int words) {
			const GateAction action = RunGate(thread, words, true);
			if (action == GATE_RELEASE)
				release();
		};
		auto secondBlock = [&](const int imm, const int gateWords) {
			if (!ParamWord(node, 0x28))
			{
				release();
				return;
			}
			//  Native captures the list word before journalling
			//  (@79547A/@7952DE read Cache+0x3D8, then push 0xD6),
			//  and re-reads params+0x28 for the send (@7954B3).
			const uint32_t listWord = ParamWord(CacheScriptNode, 0x3d8);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xd6);
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			const uint32_t elem = ListWordByScaleImm(listWord, list65, imm);
			int args[2] = {(int)elem, -1};
			if (Node* const target = (Node*)(uintptr_t)ParamWord(node, 0x28))
				target->TriggerGlobalScript(0xe6, args);
			gateRelease(gateWords);
		};
		auto firstBlock = [&](const int imm, const int gateWords,
		                      const bool hasSecond, const int secondImm, const int secondGateWords) {
			//  Native captures the list word before journalling
			//  (@794D6A etc. read Cache+0x3F0, then push 0xDC).
			const uint32_t listWord = ParamWord(CacheScriptNode, 0x3f0);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xdc);
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			const uint32_t elem = ListWordByScaleImm(listWord, list65, imm);
			slot(7) = (int)elem;
			if (!elem)
			{
				release();
				return;
			}
			int args[8] = {0};
			for (int i = 0; i < 7; ++i)
				args[i] = slot(i);
			((Node*)(uintptr_t)elem)->TriggerGlobalScript(0xf6, args);
			if (!gateContinue(gateWords))
				return;
			if (hasSecond)
				secondBlock(secondImm, secondGateWords);
		};

		switch (state)
		{
		case 0:
			thread->AdjustStackSize(8);
			slotF(3) = 0.0f;
			slotF(4) = 0.0f;
			slotF(5) = 0.0f;
			slotF(6) = 1.0f;
			{
				Vector4f worldPos;
				node->GetWorldPos(worldPos);
				slotF(0) = worldPos.x;
				slotF(1) = worldPos.y;
				slotF(2) = worldPos.z;
			}
			//  fallthrough
		case 1:
			if (!gateContinue(1))
				return;
			{
				//  Native writes the quaternion to a CPU-stack temp and
				//  copies it over script locals 3..6 (@794CD3), leaving
				//  the world position in locals 0..2.
				int orient[4] = {0, 0, 0, 0};
				node->GetWorldOrient(orient);
				slot(3) = orient[0];
				slot(4) = orient[1];
				slot(5) = orient[2];
				slot(6) = orient[3];
			}
			//  fallthrough
		case 2:
			if (!gateContinue(2))
				return;
			switch ((int)ParamWord(node, 0xc))
			{
			case 0: firstBlock(0xbc, 3, true, 0xec, 4); return;
			case 1: firstBlock(0xc0, 5, false, 0, 0); return;
			case 2: firstBlock(0xc4, 6, true, 0xf4, 7); return;
			case 3: firstBlock(0xc8, 8, false, 0, 0); return;
			case 4: firstBlock(0xcc, 9, false, 0, 0); return;
			case 5: firstBlock(0xf0, 0xa, false, 0, 0); return;
			case 6: firstBlock(0xf4, 0xb, false, 0, 0); return;
			case 7: firstBlock(0xf8, 0xc, false, 0, 0); return;
			case 8: firstBlock(0xfc, 0xd, false, 0, 0); return;
			case 9: firstBlock(0x100, 0xe, false, 0, 0); return;
			case 0xa: firstBlock(0x104, 0xf, false, 0, 0); return;
			}
			release();
			return;

		case 3:
			if (!gateContinue(3))
				return;
			secondBlock(0xec, 4);
			return;

		case 4:
			gateRelease(4);
			return;

		case 5:
			gateRelease(5);
			return;

		case 6:
			if (!gateContinue(6))
				return;
			secondBlock(0xf4, 7);
			return;

		case 7:
			gateRelease(7);
			return;

		case 8:
			gateRelease(8);
			return;

		case 9:
			gateRelease(9);
			return;

		case 0xa:
			gateRelease(0xa);
			return;

		case 0xb:
			gateRelease(0xb);
			return;

		case 0xc:
			gateRelease(0xc);
			return;

		case 0xd:
			gateRelease(0xd);
			return;

		case 0xe:
			gateRelease(0xe);
			return;

		case 0xf:
			gateRelease(0xf);
			return;

		default:
			release();
			return;
		}
	}

	//  Purpose: paired state for method 0x13A (@0x794B90, objdump):
	//  invokes Helper_794B20 with a one-word scratch buffer, then
	//  DecreaseStateMessageCount.
	static void State_794B90(ScriptThread* thread, void*)
	{
		int scratch = 0;
		Helper_794B20(thread, &scratch);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x794AC0, objdump):
	//  runs ClearNodePairIfTaggedForUnload (@629490) on the pair
	//  {0, params+0x2C} under CommonScriptNode (native leaves
	//  CurrentScriptNode pointing at Common), journals _86B4B0(0xA)
	//  on the original node and stores pair[0] back into params+0x2C;
	//  ends with DecreaseStateMessageCount.
	static void State_794AC0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t pair[2] = {0, node->m_Parameters[0x2c / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(0xa);
			node->m_Parameters[0x2c / sizeof(uint32_t)] = pair[0];
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x7957D0, objdump):
	//  installs the Handler_794A50 -> Handler_795520 pair
	//  (@48CE10, field_4=0) with the Particle_on_Hit script; ends
	//  with DecreaseStateMessageCount.
	static void State_7957D0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Scriptbaked* script = Scriptbaked::GetGlobalScriptByName("Particle_on_Hit");
		thread->StoreMethodInformation(&Handler_794A50, 0, &Handler_795520,
		                               node, script);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xD7 (@0x795710, objdump):
	//  installs the Handler_795520 -> Handler_794BB0 pair against the
	//  Particle_on_Hit script; uses @48CE10 (field_4=0) when the
	//  node's params[0x18] sub-node is null and @48CDF0 (field_4=-1)
	//  otherwise. Ends with DecreaseStateMessageCount.
	static void State_795710(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Scriptbaked* script = Scriptbaked::GetGlobalScriptByName("Particle_on_Hit");
		const bool hasSub = node && node->m_Parameters &&
			node->m_Parameters[0x18 / sizeof(uint32_t)] != 0;
		thread->StoreMethodInformation(&Handler_795520, hasSub ? -1 : 0,
		                               &Handler_794BB0, node, script);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19F (@0x795770, objdump):
	//  identical to State_D7 -- installs the Handler_795520 ->
	//  Handler_794BB0 pair with field_4 chosen by params[0x18].
	static void State_795770(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Scriptbaked* script = Scriptbaked::GetGlobalScriptByName("Particle_on_Hit");
		const bool hasSub = node && node->m_Parameters &&
			node->m_Parameters[0x18 / sizeof(uint32_t)] != 0;
		thread->StoreMethodInformation(&Handler_795520, hasSub ? -1 : 0,
		                               &Handler_794BB0, node, script);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Particle_on_Hit", "Node", false, true);

		//  *(inst+0x60) = FUN_00794A50 (objdump @0x79586B).
		inst->SetField60(&Handler_794A50);

		inst->AddMember(0x373, (char*)"6", 0);
		inst->AddMember(0x36e, (char*)"6", 0);
		inst->AddMember(0x12d9, nullptr, 0);
		inst->AddMember(0x9b0, nullptr, 0);
		inst->AddMember(0x12da, nullptr, 0);
		inst->AddMember(0x12db, (char*)"true", 0);
		inst->AddMember(0x12dc, (char*)"true", 0);
		inst->AddMember(0x618, nullptr, 0);
		inst->AddMember(0x619, nullptr, 0);
		inst->AddMember(0x62d, nullptr, 0);
		inst->AddMember(0x12dd, nullptr, 0);
		inst->AddMember(0x62a, (char*)"7", 0);
		inst->AddMember(0x2a8, (char*)"2", 0);
		inst->AddMember(0x12de, (char*)"false", 0);
		inst->AddMember(0x6ed, (char*)"false", 0);

		//  Method registrations in Create (observed): 0xD7
		//  (@795520/@795710), 0x13A (@794A50/@794B90), 0x13C
		//  (@794A50/@794AC0), 0x161 (@794A50/@7957D0), 0x19F
		//  (@795520/@795770).
		inst->AddMethod(0xd7, &Handler_795520, &State_795710);
		inst->AddMethod(0x13a, &Handler_794A50, &State_794B90);
		inst->AddMethod(0x13c, &Handler_794A50, &State_794AC0);
		inst->AddMethod(0x161, &Handler_794A50, &State_7957D0);
		inst->AddMethod(0x19f, &Handler_795520, &State_795770);

		//  Local registrations in Create (@0x7959BA..@0x795A0E):
		//  (@794A50, null), (@795520, tNUMBER @A3CEC0), then three
		//  (@794BB0, typed) slots: tVECTOR @A3CEB4,
		//  tQUATERNION @A3CE98 and tEntity @A3CEE0.
		inst->AddLocal(&Handler_794A50, nullptr);
		inst->AddLocal(&Handler_795520, tNUMBER);
		inst->AddLocal(&Handler_794BB0, tVECTOR);
		inst->AddLocal(&Handler_794BB0, tQUATERNION);
		inst->AddLocal(&Handler_794BB0, tEntity);

		inst->CalculateSize();

		return inst;
	};
};

Particle_on_Hit::Create();
