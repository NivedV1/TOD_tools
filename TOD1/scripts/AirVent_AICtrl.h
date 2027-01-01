//  AirVent_AICtrl — ported from TOD-GOG.exe (native ctor @0x494BB0,
//  parent "Node", 12 members, 6 methods, 6 locals, 9 distinct bodies).
//
//  Twin-vent fan controller: State_494010 resolves the fan and paper
//  strip nodes under the parent (Fan03/PaperStrip05/PaperStrip04 for
//  mode 1, Fan02/PaperStrip03 otherwise) and seeds the oscillating
//  velocity/angle params; Handler_494280 is the LOD gate that swaps
//  the thread into the swing handler Handler_494380 when the parent
//  is near; Handler_494380 then drives the fan angle (params+0x24)
//  with an exponentially smoothed spin, rotating the fan
//  (SetRotationZ) and tilting the paper strips (SetRotationX).
//  Handler_493FA0 is the shared park handler (field_60 and the locals).
class AirVent_AICtrl : public Scriptbaked
{
public:
	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out). Out is zeroed
	//  first (HUD_mission PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: native @0x62B2D0 angle-smoothing helper (objdump):
	//  trio[0] = trio[1] - trio[2] * atan(trio[1] / trio[2])
	//  (CRT atan @0x951150 on the double ratio). Called by
	//  Handler_494380 with trio[2] = 2*pi (@0x9B37CC) to decay the
	//  fan spin angle toward a whole turn. The native CommonScriptNode
	//  `this` is ignored by the helper.
	static void Helper_62B2D0(float trio[3])
	{
		if (!trio)
			return;
		trio[0] = trio[1] - trio[2] * atanf(trio[1] / trio[2]);
	}

	//  Purpose: field_60 / shared park handler @0x493FA0 (objdump):
	//  state 0 parks; states 1/2 pop(2) when a saved callstack ref
	//  exists (-1 releases, 1 returns, else parks); any other state
	//  releases. Park: current = 1, Sleeping set / SleepRealTime
	//  cleared, scene time read (the bit-25 guard is dead after the
	//  mask), sleep deadline -1 (HUD_mission Handler_6D8660 shape).
	static void Handler_493FA0(ScriptThread* thread)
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

		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: swing handler @0x494380 (methods 0x11F/0x19F thread
	//  handler; objdump, 17-state jump table @0x494A78): state 0
	//  adjusts by 4 locals (tINTEGER deadline + three tNUMBER) and
	//  seeds the deadline from a Rand_number (@0x484FA0 on tBuiltin)
	//  interpolated over params+0x0C..0x10; the body then runs the
	//  deadline/velocity integrator (params+0x14 velocity toward
	//  params+0x2C target, params+0x24 angle advanced by
	//  TimePassed and re-wrapped by Helper_62B2D0), applies
	//  SetRotationZ (@0x88E550) to the params+0x18 fan and
	//  SetRotationX (@0x88E530) to the params+0x1C/+0x20 strips
	//  clamped to <= 0, gates pop(1..16) at every native checkpoint,
	//  and re-checks the parent LOD distance (GetLodDistance
	//  @0x493F70 > params+0x30) before parking at state 15 with a
	//  frame wait. Release drops four stack words then pops.
	//  CurrentScriptNode assignments (node / CommonScriptNode) are
	//  preserved exactly as native.
	static void Handler_494380(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (!node || !params)
			return;

		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef() ? thread->PopFromStackAndSetCurrent(k) : 0;
		};
		auto popExit = [&]()
		{
			for (int i = 0; i < 4; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto slotI = [&](int i) -> int& { return thread->CurrentLocalSlot(i); };
		auto slotF = [&](int i) -> float& { return *(float*)&thread->CurrentLocalSlot(i); };
		auto paramF = [&](int byteOffset) -> float& { return *(float*)&params[byteOffset / sizeof(uint32_t)]; };
		auto paramNode = [&](int byteOffset) -> Node* { return (Node*)(uintptr_t)params[byteOffset / sizeof(uint32_t)]; };

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0: goto STATE0;
		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4: goto GATE4;
		case 5:
		case 6: goto GATE6;
		case 7:
		case 8: goto GATE8;
		case 9: goto GATE9;
		case 10: goto GATE10;
		case 11: goto GATE11;
		case 12: goto GATE12;
		case 13: goto GATE13;
		case 14: goto GATE14;
		case 15:
		case 16: goto GATE16;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(4);
		goto BODY;

	GATE16:
		{
			const int r = gate(16);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto BODY;

	BODY:
		//  Native 0x494490: act on params+0x14 vs params+0x2C.
		if (paramF(0x14) < paramF(0x2C))
			goto NEGATIVE;
		{
			node->_86B4B0(4);
			params[0x14 / sizeof(uint32_t)] = params[0x2C / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = node;
			float rnd = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&rnd);
			const float start = paramF(0x0C) + (paramF(0x10) - paramF(0x0C)) * rnd;
			slotI(0) = thread->GetSceneTime() - (int)(start * -1000.0f);
		}
		goto DEADLINE;

	DEADLINE:
		//  Native 0x494507: scene time vs the slot-0 deadline.
		if ((unsigned int)thread->GetSceneTime() > (unsigned int)slotI(0))
			goto HOLD;
		{
			node->_86B4B0(9);
			params[0x28 / sizeof(uint32_t)] = 0;
			node->_86B4B0(4);
			paramF(0x14) = paramF(0x2C) - 0.01f;
		}
		goto TAIL_LOD;

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto DEADLINE;

	HOLD:
		//  Native 0x494542: spinning branch.
		node->_86B4B0(8);
		paramF(0x24) += paramF(0x14) * Scene::TimePassed;
		{
			float trio[3] = { 0.0f, paramF(0x24), 6.2831854820251465f };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62B2D0(trio);
			paramF(0x24) = trio[0];
		}
		node->_86B4B0(8);
		goto GATE1;

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (Node* const fan = paramNode(0x18))
			fan->SetRotationZ(paramF(0x24));
		goto GATE2;

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(1) = paramF(0x14) * paramF(0x14) * paramF(0x14);
		slotF(2) = (paramF(0x14) * paramF(0x14) * paramF(0x14))
			/ (paramF(0x2C) * paramF(0x2C) * paramF(0x2C)) * -1.5707963705062866f;
		goto STRIP1;

	STRIP1:
		if (Node* const strip = paramNode(0x1C))
		{
			float rnd = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&rnd);
			const float cand = slotF(2) + rnd * 0.1f;
			slotF(2) = cand > 0.0f ? 0.0f : cand;
			strip->SetRotationX(slotF(2));
		}
		goto GATE3;

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto STRIP2;

	STRIP2:
		if (Node* const strip = paramNode(0x20))
		{
			float rnd = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&rnd);
			const float cand = slotF(2) + rnd * 0.1f;
			slotF(2) = cand > 0.0f ? 0.0f : cand;
			strip->SetRotationX(slotF(2));
		}
		goto GATE4;

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->SetCurrentStackState(5);
		goto FRAMEWAIT;

	NEGATIVE:
		//  Native 0x49474D: params+0x14 < params+0x2C.
		if (!(0.0f < paramF(0x14)))
		{
			thread->SetCurrentStackState(7);
			ScriptThread::CurrentScriptNode = node;
			float rnd = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&rnd);
			const float secs = paramF(0x0C) + (paramF(0x10) - paramF(0x0C)) * rnd;
			thread->SetSleepTime(secs, false);
			return;
		}
		slotF(3) = paramF(0x08) * Scene::TimePassed;
		if (params[0x28 / sizeof(uint32_t)] == 1)
		{
			node->_86B4B0(4);
			paramF(0x14) = slotF(3) + paramF(0x14);
		}
		else
		{
			node->_86B4B0(4);
			paramF(0x14) = paramF(0x14) - slotF(3);
		}
		node->_86B4B0(8);
		paramF(0x24) += paramF(0x14) * Scene::TimePassed;
		{
			float trio[3] = { 0.0f, paramF(0x24), 6.2831854820251465f };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62B2D0(trio);
			paramF(0x24) = trio[0];
		}
		node->_86B4B0(8);
		goto GATE10;

	GATE10:
		{
			const int r = gate(10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (Node* const fan = paramNode(0x18))
			fan->SetRotationZ(paramF(0x24));
		goto GATE11;

	GATE11:
		{
			const int r = gate(11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(1) = paramF(0x14) * paramF(0x14) * paramF(0x14);
		slotF(2) = (paramF(0x14) * paramF(0x14) * paramF(0x14))
			/ (paramF(0x2C) * paramF(0x2C) * paramF(0x2C)) * -1.5707963705062866f;
		goto STRIP1NEG;

	STRIP1NEG:
		if (Node* const strip = paramNode(0x1C))
		{
			float rnd = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&rnd);
			const float cand = slotF(2) + rnd * 0.1f;
			slotF(2) = cand > 0.0f ? 0.0f : cand;
			strip->SetRotationX(slotF(2));
		}
		goto GATE12;

	GATE12:
		{
			const int r = gate(12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto STRIP2NEG;

	STRIP2NEG:
		if (Node* const strip = paramNode(0x20))
		{
			float rnd = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&rnd);
			const float cand = slotF(2) + rnd * 0.1f;
			slotF(2) = cand > 0.0f ? 0.0f : cand;
			strip->SetRotationX(slotF(2));
		}
		goto GATE13;

	GATE13:
		{
			const int r = gate(13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto TAIL_LOD;

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto GATE9;

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(9);
		params[0x28 / sizeof(uint32_t)] = 1;
		node->_86B4B0(4);
		paramF(0x14) = 0.1f;
		goto TAIL_LOD;

	TAIL_LOD:
		//  Native 0x4949E4: parent LOD gate, then frame-wait park.
		if (node->m_Parent && node->m_Parent->GetLodDistance() > paramF(0x30))
		{
			thread->StoreMethodInformation(&Handler_494380, -1, &Handler_494280,
			                               node, (Scriptbaked*)GlobalScriptsArray[181]);
			const int r = gate(14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->SetCurrentStackState(15);
		goto FRAMEWAIT;

	GATE14:
		{
			const int r = gate(14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->SetCurrentStackState(15);
		goto FRAMEWAIT;

	FRAMEWAIT:
		//  Native 0x494A34: frame wait on TotalFrames/NewFrameNumber.
		thread->SetFrameWait(thread->IsSceneTimeSynced() ? Scene::TotalFrames + 1 : Scene::NewFrameNumber + 1);
	}

	//  Purpose: LOD-gate thread handler @0x494280 (methods
	//  0x11E/0x19F; objdump, jump table @0x494328): state 0/main
	//  reads the parent's GetLodDistance (@0x493F70) against
	//  params+0x30; when the parent is near it stores the
	//  Handler_494380 -> Handler_494280 pair (@0x48CDF0, slot
	//  GlobalScriptsArray[181] @0xA3BA78), gates pop(1), then sleeps
	//  0.5s at state 2. States 2/3 gate pop(3) (-1 release, 1
	//  returns) into the main body; state 1 enters at the post-store
	//  gate; other states release.
	static void Handler_494280(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (!node || !params)
			return;

		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef() ? thread->PopFromStackAndSetCurrent(k) : 0;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			goto MAIN;
		case 1:
			goto GATE1;
		case 2:
		case 3:
			goto GATE3;
		default:
			thread->PopFromCallstack();
			return;
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		goto MAIN;

	MAIN:
		{
			const float lod = node->m_Parent ? node->m_Parent->GetLodDistance() : 0.0f;
			if (!(*(const float*)&params[0x30 / sizeof(uint32_t)] < lod))
			{
				thread->StoreMethodInformation(&Handler_494280, -1, &Handler_494380,
				                               node, (Scriptbaked*)GlobalScriptsArray[181]);
				goto GATE1;
			}
		}
		goto SLEEP;

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		goto SLEEP;

	SLEEP:
		thread->SetCurrentStackState(2);
		thread->SetSleepTime(0.5f, false);
	}

	//  Purpose: paired state for method 0x13A (@0x494010, objdump):
	//  mode 1 (params+0x04 == 1) polls the parent's properties
	//  1/3/4 into params+0x08/0x0C/0x10 and resolves
	//  Fan03/PaperStrip05/PaperStrip04 under the parent
	//  (FindNode_Impl @0x88EB60, journals 5/6/7); otherwise it polls
	//  2/5/6 and resolves Fan02/PaperStrip03 (params+0x20 = 0).
	//  Common tail journals 4/8, zeroes params+0x14/0x24, sets
	//  params+0x28 = 1, polls parent property 0x105
	//  (GetScriptEntityPropertyValue @0x86A6A0) into params+0x2C,
	//  journals 10/11 and sets params+0x30 = 25.0f. A set thread
	//  callstack ref after any FindNode segment jumps straight to
	//  the Decrease tail (@0x48CD50).
	static void State_494010(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		Node* const parent = node->m_Parent;

		auto findUnderParent = [&](const char* name) -> uint32_t
		{
			int findArgs[2] = { 0, (int)(uintptr_t)name };
			if (parent)
				parent->FindNode_Impl(findArgs);
			return (uint32_t)findArgs[0];
		};

		if (params[0x04 / sizeof(uint32_t)] == 1)
		{
			uint32_t polled = 0;
			PollWord_869E80(parent, 1, polled);
			node->_86B4B0(1);
			params[0x08 / sizeof(uint32_t)] = polled;

			PollWord_869E80(parent, 3, polled);
			node->_86B4B0(2);
			params[0x0C / sizeof(uint32_t)] = polled;

			PollWord_869E80(parent, 4, polled);
			params[0x10 / sizeof(uint32_t)] = polled;

			params[0x18 / sizeof(uint32_t)] = findUnderParent("ADD_TwinVent_AmericanStyle_Fan03");
			node->_86B4B0(5);
			if (thread->HasCallStackRef())
				goto DECREASE;

			params[0x1C / sizeof(uint32_t)] = findUnderParent("ADD_TwinVent_AmericanStyle_PaperStrip05");
			node->_86B4B0(6);
			if (thread->HasCallStackRef())
				goto DECREASE;

			params[0x20 / sizeof(uint32_t)] = findUnderParent("ADD_TwinVent_AmericanStyle_PaperStrip04");
			node->_86B4B0(7);
			if (thread->HasCallStackRef())
				goto DECREASE;
		}
		else
		{
			uint32_t polled = 0;
			PollWord_869E80(parent, 2, polled);
			node->_86B4B0(1);
			params[0x08 / sizeof(uint32_t)] = polled;

			PollWord_869E80(parent, 5, polled);
			node->_86B4B0(2);
			params[0x0C / sizeof(uint32_t)] = polled;

			PollWord_869E80(parent, 6, polled);
			node->_86B4B0(3);
			params[0x10 / sizeof(uint32_t)] = polled;

			params[0x18 / sizeof(uint32_t)] = findUnderParent("ADD_TwinVent_AmericanStyle_Fan02");
			node->_86B4B0(5);
			if (thread->HasCallStackRef())
				goto DECREASE;

			params[0x1C / sizeof(uint32_t)] = findUnderParent("ADD_TwinVent_AmericanStyle_PaperStrip03");
			node->_86B4B0(6);
			if (thread->HasCallStackRef())
				goto DECREASE;

			node->_86B4B0(7);
			params[0x20 / sizeof(uint32_t)] = 0;
		}

		node->_86B4B0(4);
		node->_86B4B0(8);
		*(float*)&params[0x14 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(9);
		*(float*)&params[0x24 / sizeof(uint32_t)] = 0.0f;
		params[0x28 / sizeof(uint32_t)] = 1;
		{
			uint32_t out105 = 0;
			if (parent)
				parent->GetScriptEntityPropertyValue(0x105, (uint8_t*)&out105);
			node->_86B4B0(10);
			params[0x2C / sizeof(uint32_t)] = out105;
		}
		node->_86B4B0(11);
		*(float*)&params[0x30 / sizeof(uint32_t)] = 25.0f;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11F (@0x494AC0, objdump):
	//  store the Handler_494380 -> Handler_494280 pair
	//  (@0x48CDF0, field_4 = -1) on the current node with
	//  GlobalScriptsArray[181] (@0xA3BA78), then
	//  DecreaseStateMessageCount (@0x48CD50 tail).
	static void State_494AC0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_494380, -1, &Handler_494280,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[181]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19F (@0x494AF0, objdump;
	//  byte-identical to State_494AC0): store the Handler_494380 ->
	//  Handler_494280 pair (@0x48CDF0) on the current node, then
	//  DecreaseStateMessageCount.
	static void State_494AF0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_494380, -1, &Handler_494280,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[181]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x494B20, objdump):
	//  store the Handler_493FA0 -> Handler_494380 pair (@0x48CE10,
	//  field_4 = 0) on the current node with
	//  GlobalScriptsArray[181], then DecreaseStateMessageCount.
	static void State_494B20(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_493FA0, 0, &Handler_494380,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[181]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E (@0x494B50, objdump):
	//  store the Handler_494280 -> Handler_494380 pair
	//  (@0x48CDF0, field_4 = -1) on the current node with
	//  GlobalScriptsArray[181], then DecreaseStateMessageCount.
	static void State_494B50(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_494280, -1, &Handler_494380,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[181]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19F (@0x494B80, objdump;
	//  byte-identical to State_494B50): store the Handler_494280 ->
	//  Handler_494380 pair (@0x48CDF0) on the current node, then
	//  DecreaseStateMessageCount.
	static void State_494B80(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_494280, -1, &Handler_494380,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[181]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("AirVent_AICtrl", "Node", false, true);
		inst->AddMember(0x9cd, (char*)"1", 0);
		inst->AddMember(0x9ce, nullptr, 0);
		inst->AddMember(0x9cf, nullptr, 0);
		inst->AddMember(0x9d0, nullptr, 0);
		inst->AddMember(0x78, nullptr, 0);
		inst->AddMember(0x9d1, nullptr, 0);
		inst->AddMember(0x9d2, nullptr, 0);
		inst->AddMember(0x9d3, nullptr, 0);
		inst->AddMember(0x10e, nullptr, 0);
		inst->AddMember(0x9d4, nullptr, 0);
		inst->AddMember(0x105, nullptr, 0);
		inst->AddMember(0x9d5, nullptr, 0);
		inst->SetField60(&Handler_493FA0);
		inst->AddMethod(0x11e, &Handler_494280, &State_494B50);
		inst->AddMethod(0x11f, &Handler_494380, &State_494AC0);
		inst->AddMethod(0x13a, &Handler_493FA0, &State_494010);
		inst->AddMethod(0x161, &Handler_493FA0, &State_494B20);
		inst->AddMethod(0x19f, &Handler_494380, &State_494AF0);
		inst->AddMethod(0x19f, &Handler_494280, &State_494B80);
		inst->AddLocal(&Handler_493FA0, nullptr);
		inst->AddLocal(&Handler_494280, nullptr);
		inst->AddLocal(&Handler_494380, tINTEGER);
		inst->AddLocal(&Handler_494380, tNUMBER);
		inst->AddLocal(&Handler_494380, tNUMBER);
		inst->AddLocal(&Handler_494380, tNUMBER);
		inst->CalculateSize();
		return inst;
	};
};

AirVent_AICtrl::Create();
