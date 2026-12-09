class init_cache : public Scriptbaked
{
public:
	//  Thread entry @0x70EEB0 (field_60; also thread handler for methods
	//  173/0x1E7/0x509), REA pseudocode: state 0 falls through, states
	//  1/2 pop-wait on ref 2, any other state pops the callstack; then
	//  parks asleep (state 1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_70EEB0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(2);
				if (r == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (r == 1)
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

	//  Descendant walk (same shape as the @70EF30/@70EF90/@70EFF0/
	//  @70F050 family, REA pseudocode): trigger scriptId on every
	//  descendant of *sceneSlot, depth-first, re-reading the sibling
	//  link after each recursion; bail when the thread gains a ref.
	static void CacheWalk(ScriptThread* thread, int* sceneSlot, const int scriptId)
	{
		Node* scene = (Node*)(uintptr_t)*sceneSlot;
		Node* savedCurrent = ScriptThread::CurrentScriptNode;

		for (Node* child = scene ? scene->m_FirstChild : nullptr; child;)
		{
			child->TriggerGlobalScript(scriptId, nullptr);
			if (thread->HasCallStackRef())
				return;

			int32_t childSlot = (int32_t)(uintptr_t)child;
			ScriptThread::CurrentScriptNode = savedCurrent;
			CacheWalk(thread, &childSlot, scriptId);
			if (thread->HasCallStackRef())
				return;

			child = child->m_NextSibling;
		}
	}

	//  Mega-proc @0x719070 (219KB of REA pseudocode, no trigger calls):
	//  a giant node-lookup/parameter-fill routine called from
	//  @721820 case 4 and state @7217A0. Documented no-op stub until
	//  ported; it contains no script triggers, so the thread-creation
	//  chain (broadcast 173 -> @721820 -> @713440 walks) is unaffected.
	static void MegaProc719070(ScriptThread*, int*)
	{
	}

	//  Param-copy proc @0x720C80 (REA pseudocode): copies CacheScriptNode
	//  parameter ranges via list helpers @70F150/@70F360. Documented
	//  no-op stub until ported; not on the thread-creation path.
	static void MegaProc720C80(ScriptThread*, int)
	{
	}

	//  VM thunk @0x44F946 (SecuROM dispatcher stub): called with
	//  CurrentScriptNode = CommonScriptNode on a node pointer local
	//  (the UberBlackScreen node) from @721820 case 6 and @713440.
	//  Documented no-op stub like VmCall722810.
	static void VmCall44F946(ScriptThread*, int*)
	{
	}

	//  Script-parameter writes via _869E60 with negative slot indices
	//  (native @48A7E0 stack-slot addressing): the port's handlers use
	//  direct parameter reads/writes for known positive slots, but the
	//  negative-slot mapping is not recovered. Documented no-op stub.
	static void ParamWrite869E60(const int, const int*)
	{
	}

	//  Paired state handler for method 173 (@0x721B90, objdump):
	//  re-registers (thread=@70EEB0, state=@721820) on the current node
	//  with the init_cache script, then decreases the state count.
	static void State_721B90(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_70EEB0, 0, &Handler_721820,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("init_cache"));
		thread->DecreaseStateMessageCount();
	}

	//  Paired state handler for method 0x1E7 (@0x70EF20, objdump):
	//  tail-jumps to DecreaseStateMessageCount (@48CD50) only.
	static void State_70EF20(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Local proc @0x721820 (REA pseudocode): cache/scene init state
	//  machine. Case 0 resolves the scene (sleeping if absent), then
	//  MasterControl/UberBlackScreen nodes are stored into the Cache
	//  script node parameters (+0x75/+0xA5 notifies), case 4 runs the
	//  @719070 parameter fill, case 6 sets UberBlackScreen opacity
	//  properties, case 7 runs the @720C80 param copies, case 8 pushes
	//  the @713440 local handler; cases 9/10 re-register
	//  (@721820 thread / @713BF0 state) and park asleep via 0xB.
	static void Handler_721820(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;

		auto popWait = [&](const int state) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			return thread->PopFromStackAndSetCurrent(state);
		};
		auto popDefault = [&]()
		{
			thread->PopFromCallstack();
		};
		auto findNodeByName = [&](const char* nodeName) -> Node*
		{
			int findArgs[2] = {0, (int)nodeName};
			static_cast<Node*>(node->GetScene())->FindNode_Impl(findArgs);
			return (Node*)(uintptr_t)findArgs[0];
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			Entity* scene = node->GetScene();
			if (!scene)
			{
				thread->GetCurrentStackElement()->m_Current = 1;
				thread->SetSleepTime(-1.0f, false);
				return;
			}
		}
			break;

		case 1:
		case 2:
		{
			const int r = popWait(2);
			if (r == -1) { popDefault(); return; }
			if (r == 1) return;
		}
			goto MasterControlStore;

		case 3:
			goto Case3;
		case 4:
			goto Case4;
		case 5:
			goto Case5;
		case 6:
			goto Case6;
		case 7:
			goto Case7;
		case 8:
			goto Case8;
		case 9:
		case 10:
		{
			const int r = popWait(10);
			if (r == -1) { popDefault(); return; }
			if (r == 1) return;
			thread->StoreMethodInformation(&Handler_721820, 0, &Handler_713BF0, node,
			                               Scriptbaked::GetGlobalScriptByName("init_cache"));
		}
			goto CaseB;

		case 0xB:
			goto CaseB;

		case 0xC:
		case 0xD:
		{
			const int r = popWait(0xD);
			if (r == 1) return;
		}
			popDefault();
			return;

		default:
			popDefault();
			return;
		}

	MasterControlStore:
		{
			Node* masterControl = findNodeByName("MasterControl");
			node->_86B4B0(0x75);
			CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)masterControl;
		}

	Case3:
		{
			const int r3 = popWait(3);
			if (r3 == -1) { popDefault(); return; }
			if (r3 == 1) return;

			Node* uberBlackScreen = findNodeByName("UberBlackScreen");
			node->_86B4B0(0xA5);
			CacheScriptNode->m_Parameters[0x314 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)uberBlackScreen;
		}

	Case4:
		{
			const int r4 = popWait(4);
			if (r4 == -1) { popDefault(); return; }
			if (r4 == 1) return;

			Entity* scene = node->GetScene();
			int32_t sceneSlot = (int32_t)(uintptr_t)scene;
			ScriptThread::CurrentScriptNode = node;
			MegaProc719070(thread, &sceneSlot);
		}

	Case5:
		{
			const int r5 = popWait(5);
			if (r5 == -1) { popDefault(); return; }
			if (r5 == 1) return;

			ParamWrite869E60(-30, nullptr);
		}

	Case6:
		{
			const int r6 = popWait(6);
			if (r6 == -1) { popDefault(); return; }
			if (r6 == 1) return;

			Node* uberBlackScreen = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x314 / sizeof(uint32_t)];
			if (uberBlackScreen)
			{
				float one = 1.0f;
				uberBlackScreen->CallPropertySetter(0x28, &one);
				int five = 5;
				uberBlackScreen->CallPropertySetter(0x1A7, &five);

				Node* savedCurrent = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				int32_t target = (int32_t)(uintptr_t)uberBlackScreen;
				VmCall44F946(thread, &target);
				ScriptThread::CurrentScriptNode = savedCurrent;
			}
		}

	Case7:
		{
			const int r7 = popWait(7);
			if (r7 == -1) { popDefault(); return; }
			if (r7 == 1) return;

			ScriptThread::CurrentScriptNode = node;
			MegaProc720C80(thread, 0);
		}

	Case8:
		{
			const int r8 = popWait(8);
			if (r8 == -1) { popDefault(); return; }
			if (r8 == 1) return;

			thread->GetCurrentStackElement()->m_Current = 9;
			thread->PushToCallStack(&Handler_713440, 0, node,
			                        (void*)Scriptbaked::GetGlobalScriptByName("init_cache"));
			return;
		}

	CaseB:
		if (!thread->HasCallStackRef())
		{
			thread->GetCurrentStackElement()->m_Current = 0xC;
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		{
			const int rB = popWait(0xB);
			if (rB == -1) { popDefault(); return; }
			if (rB == 1) return;
		}
		thread->GetCurrentStackElement()->m_Current = 0xC;
		thread->SetSleepTime(-1.0f, false);
		return;
	}

	//  Local proc @0x713440 (REA pseudocode): cache update state machine.
	//  Case 0 marks the scene init-mode byte (+0x110) and triggers
	//  (0x4C,0x51); cases 1/2/3/5 run the descendant walks
	//  0x13A/0x13B/0x161/0x1DA (0x161 creates the IntroMain thread);
	//  cases 7-0xC resolve Probe_Update_Ctrl/StartMap and trigger
	//  sequences, clear the init-mode byte and run the UberBlackScreen
	//  VM call; case 0xE disables the load screen and parks at 0xF;
	//  cases 0xF-0x17 run property/param setup triggers.
	static void Handler_713440(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;

		auto popWait = [&](const int state) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			return thread->PopFromStackAndSetCurrent(state);
		};
		auto popDefault3 = [&]()
		{
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto frameWait = [&]()
		{
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		auto slotPtr = [&](const int i) -> int*
		{
			return thread->GetStackSlotContents((unsigned int)thread->GetCurrentStackElement()->m_LocalOffset + (unsigned int)i);
		};
		auto findNodeByName = [&](const char* nodeName) -> Node*
		{
			int findArgs[2] = {0, (int)nodeName};
			static_cast<Node*>(node->GetScene())->FindNode_Impl(findArgs);
			return (Node*)(uintptr_t)findArgs[0];
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			Entity* scene = node->GetScene();
			*(uint8_t*)((char*)scene + 0x110) = 1;
			static_cast<Node*>(scene)->TriggerScript(0x4C, 0x51, nullptr);
		}
			//  fallthrough to case 1

		case 1:
		{
			const int r = popWait(1);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			Entity* scene = node->GetScene();
			int32_t sceneSlot = (int32_t)(uintptr_t)scene;
			ScriptThread::CurrentScriptNode = node;
			CacheWalk(thread, &sceneSlot, 0x13A);
		}
			//  fallthrough to case 2

		case 2:
		{
			const int r = popWait(2);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			Entity* scene = node->GetScene();
			int32_t sceneSlot = (int32_t)(uintptr_t)scene;
			ScriptThread::CurrentScriptNode = node;
			CacheWalk(thread, &sceneSlot, 0x13B);
		}
			//  fallthrough to case 3

		case 3:
		{
			const int r = popWait(3);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			Entity* scene = node->GetScene();
			int32_t sceneSlot = (int32_t)(uintptr_t)scene;
			ScriptThread::CurrentScriptNode = node;
			CacheWalk(thread, &sceneSlot, 0x161);
		}
			//  fallthrough to case 4

		case 4:
		{
			const int r = popWait(4);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			static_cast<Node*>(node->GetScene())->TriggerScript(0x4D, 0x52, nullptr);
		}
			//  fallthrough to case 5

		case 5:
		{
			const int r = popWait(5);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			Entity* scene = node->GetScene();
			int32_t sceneSlot = (int32_t)(uintptr_t)scene;
			ScriptThread::CurrentScriptNode = node;
			CacheWalk(thread, &sceneSlot, 0x1DA);
		}
			//  fallthrough to case 6

		case 6:
		{
			const int r = popWait(6);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			ParamWrite869E60(-15, nullptr);
		}
			//  fallthrough to case 7

		case 7:
		{
			const int r = popWait(7);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			if (int* slot0 = slotPtr(0))
				*slot0 = (int)(uintptr_t)findNodeByName("Probe_Update_Ctrl");
		}
			//  fallthrough to case 8

		case 8:
		{
			const int r = popWait(8);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			int* slot0 = slotPtr(0);
			if (slot0 && *slot0)
			{
				((Node*)(uintptr_t)*slot0)->TriggerGlobalScript(0x3F8, nullptr);
				const int r9 = popWait(9);
				if (r9 == -1) { popDefault3(); return; }
				if (r9 == 1) return;
			}
		}
			//  fallthrough to case 9 tail

		{
			if (int* slot1 = slotPtr(1))
				*slot1 = (int)(uintptr_t)findNodeByName("StartMap");
		}
			//  fallthrough to case 0xA

		case 0xA:
		{
			const int r = popWait(10);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			int* slot1 = slotPtr(1);
			if (slot1 && *slot1)
			{
				//  Native reads CacheScriptNode param +0x140 through
				//  _86A130 (string property read); the REA flow then
				//  resolves an index via _87E630 and stores idx-1 in
				//  slot 2 before triggering (0x4A,0x4F). The string
				//  read/index resolution are VM-dispatch calls whose
				//  observable slot effect is preserved best-effort:
				//  slot2 = resolved index - 1 (0 when unresolved).
				int* slot2 = slotPtr(2);
				const int resolvedIndex = 0;
				if (slot2)
					*slot2 = resolvedIndex - 1;
				struct TriggerArgs { int index; int nodePtr; };
				TriggerArgs triggerArgs = {slot2 ? *slot2 : 0, *slot1};
				Node* startMap = (Node*)(uintptr_t)*slot1;
				startMap->TriggerScript(0x4A, 0x4F, (const uint8_t*)&triggerArgs);

				const int rB = popWait(0xB);
				if (rB == -1) { popDefault3(); return; }
				if (rB == 1) return;

				int32_t selfSlot = (int32_t)(uintptr_t)node;
				Entity* scene = node->GetScene();
				static_cast<Node*>(scene)->TriggerScript(0x4B, 0x50, (const uint8_t*)&selfSlot);

				const int rC = popWait(0xC);
				if (rC == -1) { popDefault3(); return; }
				if (rC == 1) return;
			}
		}
			//  fallthrough to case 0xE

		case 0xE:
		{
			const int r = popWait(0xE);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			Entity* scene = node->GetScene();
			*(uint8_t*)((char*)scene + 0x110) = 0;

			Node* uberBlackScreen = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x314 / sizeof(uint32_t)];
			{
				Node* savedCurrent = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				int32_t target = (int32_t)(uintptr_t)uberBlackScreen;
				VmCall44F946(thread, &target);
				ScriptThread::CurrentScriptNode = savedCurrent;
			}

			int dummy = 0;
			tBuiltin->DisableCurrentLoadScreen(&dummy);
			thread->GetCurrentStackElement()->m_Current = 0xF;
			frameWait();
			return;
		}

		case 0xF:
		case 0x10:
		{
			const int r = popWait(0x10);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			//  _869E80 reads are direct parameter reads (derived, same
			//  as @725980): params[10] notified, params[0x1B] read and
			//  passed to TriggerScript(0x47,0x121).
			node->_86B4B0(10);
			int triggerValue = (int)parameters[0x1B];
			node->TriggerScript(0x47, 0x121, (const uint8_t*)&triggerValue);
		}
			//  fallthrough to case 0x11

		case 0x11:
		{
			const int r = popWait(0x11);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			struct TriggerArgs { int cacheValue; int paramValue; };
			TriggerArgs triggerArgs = {(int)CacheScriptNode->m_Parameters[0x2E0 / sizeof(uint32_t)],
			                           (int)parameters[6]};
			node->TriggerScript(0x52, 0xAA, (const uint8_t*)&triggerArgs);
		}
			//  fallthrough to case 0x12

		case 0x12:
		{
			const int r = popWait(0x12);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			node->TriggerScript(0x54, 0xAC, nullptr);
		}
			//  fallthrough to case 0x13

		case 0x13:
		{
			const int r = popWait(0x13);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;

			//  IsCutsceneMaker config read via VM thunk @417CF6;
			//  documented stub returning 0 (branch taken below).
			const int isCutsceneMaker = 0;
			if (isCutsceneMaker != 1)
				goto LabA65;
		}
			goto Case16;

		case 0x14:
		case 0x15:
		{
			const int r = popWait(0x15);
			if (r == -1) { popDefault3(); return; }
			if (r == 1) return;
		}
			goto LabA65;

		case 0x16:
			goto Case16;

		case 0x17:
		{
			const int r = popWait(0x17);
			if (r == 1) return;
		}
			popDefault3();
			return;

		default:
			popDefault3();
			return;
		}

	LabA65:
		if ((int)parameters[0x1C / sizeof(uint32_t)] == 1)
		{
			thread->GetCurrentStackElement()->m_Current = 0x14;
			frameWait();
			return;
		}
		{
			Node* node264 = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x264 / sizeof(uint32_t)];
			node->_86B4B0(0x12);
			//  REA stores an uninitialized-register value here; the
			//  preceding local was set to 1, preserved as the derived
			//  observable value.
			if (node264)
				node264->m_Parameters[0x50 / sizeof(uint32_t)] = 1;
			ParamWrite869E60(-13, nullptr);
		}

	Case16:
		{
			const int r16 = popWait(0x16);
			if (r16 == -1) { popDefault3(); return; }
			if (r16 == 1) return;

			ParamWrite869E60(-7, nullptr);
		}
		//  fallthrough to case 0x17 handling
		{
			const int r17 = popWait(0x17);
			if (r17 == 1) return;
		}
		popDefault3();
		return;
	}

	//  Thread handler @0x713BF0 (methods 0x3BF/0x49C, REA pseudocode):
	//  per-frame accumulator updates on the node parameters (sinusoidal
	//  pair with rand increments, overflow resets, and a time counter
	//  wrapping at 360000), then frame-wait.
	static void Handler_713BF0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		float* parametersF = (float*)parameters;
		int* slotBase = thread->GetStackSlotContents((unsigned int)thread->GetCurrentStackElement()->m_LocalOffset);

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(2);
			node->_86B4B0(0);
			parameters[1] = 0;
			node->_86B4B0(1);
			parameters[2] = 0;
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(2);
				if (r == -1)
				{
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (r == 1)
					return;
			}
			break;

		default:
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		node->_86B4B0(3);
		parametersF[4] += Scene::TimePassed * 100.0f;
		//  thunk_012F9880 is the CRT sin(double) thunk (float10 return).
		{
			const float sine = (float)sin((double)parametersF[4]);
			slotBase[1] = *(const int*)&sine;
		}
		node->_86B4B0(3);
		parameters[1] += rand();
		node->_86B4B0(3);
		parametersF[4] -= *(const float*)&slotBase[1];
		if ((int)parameters[1] > 0x7FFFF1C0)
		{
			node->_86B4B0(0);
			parameters[1] = 0;
		}

		node->_86B4B0(4);
		parametersF[5] += Scene::RealTimePassed * 100.0f;
		{
			const float sine = (float)sin((double)parametersF[5]);
			slotBase[0] = *(const int*)&sine;
		}
		node->_86B4B0(4);
		parameters[2] += rand();
		node->_86B4B0(4);
		parametersF[5] -= *(const float*)&slotBase[0];
		if ((int)parameters[2] > 0x7FFFF1C0)
		{
			node->_86B4B0(1);
			parameters[2] = 0;
		}

		node->_86B4B0(2);
		parametersF[3] += Scene::TimePassed;
		if (parametersF[3] > 360000.0f)
		{
			node->_86B4B0(2);
			parametersF[3] = 0.0f;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	//  Shared body of state handlers @0x713EE0/@0x713E20 (REA
	//  pseudocode): one RealTimePassed accumulator step on param +0x14
	//  with the sin/rand pair, then decrease the state count.
	//  @713EE0 takes its delta from the float state argument;
	//  @713E20 uses Scene::RealTimePassed directly.
	static void TimerStateCommon(ScriptThread* thread, const float delta)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		float* parametersF = (float*)node->m_Parameters;
		uint32_t* parameters = node->m_Parameters;
		int* slotBase = thread->GetStackSlotContents(ScriptThread::CurrentParameterOffset);

		node->_86B4B0(4);
		parametersF[5] += delta * 100.0f;
		const float sine = (float)sin((double)parametersF[5]);
		slotBase[0] = *(const int*)&sine;
		node->_86B4B0(4);
		parameters[2] += rand();
		node->_86B4B0(4);
		parametersF[5] -= *(const float*)&slotBase[0];
		if ((int)parameters[2] > 0x7FFFF1C0)
		{
			node->_86B4B0(1);
			parameters[2] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	static void State_713EE0(ScriptThread* thread, void* arg)
	{
		const float delta = arg ? *(const float*)arg : Scene::RealTimePassed;
		TimerStateCommon(thread, delta);
	}

	static void State_713E20(ScriptThread* thread, void*)
	{
		TimerStateCommon(thread, Scene::RealTimePassed);
	}

	//  Paired state handler for method 0x509 (@0x7217A0, objdump):
	//  runs the @719070 fill and @720C80 param copies (both stubbed
	//  above), then the 0x13A descendant walk, each guarded by a
	//  callstack-ref check, then decreases the state count.
	static void State_7217A0(ScriptThread* thread, void*)
	{
		Node* savedNode = ScriptThread::CurrentScriptNode;

		Entity* scene = savedNode->GetScene();
		int32_t sceneSlot = (int32_t)(uintptr_t)scene;
		ScriptThread::CurrentScriptNode = savedNode;
		MegaProc719070(thread, &sceneSlot);
		if (!thread->HasCallStackRef())
		{
			MegaProc720C80(thread, 0);
			if (!thread->HasCallStackRef())
			{
				Entity* scene2 = savedNode->GetScene();
				int32_t sceneSlot2 = (int32_t)(uintptr_t)scene2;
				ScriptThread::CurrentScriptNode = savedNode;
				CacheWalk(thread, &sceneSlot2, 0x13A);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("init_cache", "Node", false, true);

		inst->AddMember(0x5a3, nullptr, 0);
		inst->AddMember(0xc54, nullptr, 0);
		inst->AddMember(0xb68, nullptr, 0);
		inst->AddMember(0x11b4, nullptr, 0);
		inst->AddMember(0x11b5, nullptr, 0);
		inst->AddMember(0xde0, (char*)"false", 0);
		inst->AddMember(0xc53, nullptr, 0);

		//  field_60 (@70EEB0) and methods/locals per native registration
		//  @721BF2-@721D69 (objdump observed).
		inst->SetField60(&Handler_70EEB0);
		inst->AddMethod(173, &Handler_70EEB0, &State_721B90);
		inst->AddMethod(0x1E7, &Handler_70EEB0, &State_70EF20);
		inst->AddMethod(0x3BF, &Handler_713BF0, &State_713EE0);
		inst->AddMethod(0x49C, &Handler_713BF0, &State_713E20);
		inst->AddMethod(0x509, &Handler_70EEB0, &State_7217A0);

		inst->AddLocal(&Handler_70EEB0, nullptr);
		inst->AddLocal(&Handler_721820, nullptr);
		inst->AddLocal(&Handler_713440, tEntity);
		inst->AddLocal(&Handler_713440, tEntity);
		inst->AddLocal(&Handler_713440, tINTEGER);
		inst->AddLocal(&Handler_713BF0, tNUMBER);
		inst->AddLocal(&Handler_713BF0, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

init_cache::Create();
