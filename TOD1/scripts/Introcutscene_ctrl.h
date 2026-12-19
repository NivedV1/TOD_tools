class Introcutscene_ctrl : public Scriptbaked
{
public:
	//  Entry handler @0x722900 (field_60), ported from observed pseudocode
	//  (FUN_00722900, unpacked EXE). Same prologue shape as IntroMain's
	//  @723BB0 except state 0 adjusts nothing and the default path does
	//  not decrement the stack size before PopFromCallstack.
	static void Handler_722900(ScriptThread* thread)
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

//  Thread handler @0x722970, ported from observed pseudocode
	//  (FUN_00722970, unpacked EXE; states 0..14, case 1's tail at
	//  LAB_00722A44 triggers script 0x45/0x4A on the scene node and gates
	//  on the call-stack ref). Drives the intro
	//  cutscene: resolves "<name>_Sound" into params +0x10, tracks the
	//  allocate/finished flags (+0x18/+0x1C) with TriggerScript calls
	//  0x4D/0x4A(/0xF2) and the "video_allocate_finished" /
	//  "cutscene_finished" session strings on CacheScriptNode, then
	//  triggers global 0xDF (twice, gated on +0x10) and 0x285 on the
	//  way out. The "%s_Sound" formatter @485E20 is a VM thunk with no
	//  static body; snprintf with the observed format is the derived
	//  replacement (same assumption as Textbox%i in IntroMain).
	static void Handler_722970(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		auto localSlot = [&]() -> int*
		{
			return thread->GetStackSlotContents((unsigned int)thread->GetCurrentStackElement()->m_LocalOffset);
		};
		auto popWait = [&](const int state) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			return thread->PopFromStackAndSetCurrent(state);
		};
		auto popDefault = [&]()
		{
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			break;

		case 1:
			goto Case1;

		case 2:
		Case2Body:
		{
			const int r2 = popWait(2);
			if (r2 == -1) { popDefault(); return; }
			if (r2 == 1) return;

			node->_86B4B0(5);
			parameters[0x18 / sizeof(uint32_t)] = 0;
			node->_86B4B0(6);
			parameters[0x1C / sizeof(uint32_t)] = 0;

			if (parameters[0x10 / sizeof(uint32_t)] != 0)
			{
				// @722A9C sends allocate_stream to the companion sound slot.
				int args[2] = { (int)(uintptr_t)node, 1 };
				((Node*)(uintptr_t)parameters[4])->TriggerGlobalScript(0xDE, args);
				goto Case3;
			}

			node->_86B4B0(5);
			parameters[0x18 / sizeof(uint32_t)] = 1;
			goto VideoFinished;
		}

		case 3:
		Case3:
		{
			const int r3 = popWait(3);
			if (r3 == -1) { popDefault(); return; }
			if (r3 == 1) return;
		}
	VideoFinished:
			{
				//  Native @722AE9-722B00-ish (observed): resolve the
				//  "video_allocate_finished" command id, cache it in
				//  CacheScriptNode slot 0x74 (+0x250), mirror it into
				//  the thread local, then dispatch
				//  allocate_stream(cmdId) on this node.
				const int videoFinishedCommand = GetCommandByName("video_allocate_finished");
				CacheScriptNode->_86B4B0(0x74);
				CacheScriptNode->m_Parameters[0x250 / sizeof(uint32_t)] = (uint32_t)videoFinishedCommand;
				// The command argument is separate from the completion boolean.
				int command = videoFinishedCommand;
				node->TriggerGlobalScript(0xF2, &command);
			}
			//  fallthrough to case 4
			[[fallthrough]];

		case 4:
			if (!thread->HasCallStackRef())
			{
				if (parameters[0x18 / sizeof(uint32_t)] == 0 || parameters[0x1C / sizeof(uint32_t)] == 0)
				{
					node->_86B4B0(8);
					parameters[0x24 / sizeof(uint32_t)] = 1;
					thread->GetCurrentStackElement()->m_Current = 5;
					thread->SetSleepTime(-1.0f, false);
					return;
				}
			}
			else
			{
				const int r4 = popWait(4);
				if (r4 == -1) { popDefault(); return; }
				if (r4 == 1) return;
				if (parameters[0x18 / sizeof(uint32_t)] == 0 || parameters[0x1C / sizeof(uint32_t)] == 0)
				{
					node->_86B4B0(8);
					parameters[0x24 / sizeof(uint32_t)] = 1;
					thread->GetCurrentStackElement()->m_Current = 5;
					thread->SetSleepTime(-1.0f, false);
					return;
				}
			}
			goto CutsceneFinished;

		case 5:
		case 6:
		{
			const int r6 = popWait(6);
			if (r6 == -1) { popDefault(); return; }
			if (r6 == 1) return;

			node->_86B4B0(8);
			parameters[0x24 / sizeof(uint32_t)] = 0;
		}
	CutsceneFinished:
			node->_86B4B0(4);
			parameters[0x14 / sizeof(uint32_t)] = 1;
			{
				//  Native @722BE9-722C07-ish (observed): resolve the
				//  "cutscene_finished" command id, cache it in
				//  CacheScriptNode slot 0x73 (+0x24C), then dispatch
				//  playwithstopevent_allocated(cmdId) on this node.
				int cutsceneFinishedCommand = GetCommandByName("cutscene_finished");
				CacheScriptNode->_86B4B0(0x73);
				CacheScriptNode->m_Parameters[0x24C / sizeof(uint32_t)] = (uint32_t)cutsceneFinishedCommand;
				node->TriggerGlobalScript(0xF1, &cutsceneFinishedCommand);
			}
			//  fallthrough to case 7
			[[fallthrough]];

		case 7:
		{
			const int r7 = popWait(7);
			if (r7 == -1) { popDefault(); return; }
			if (r7 == 1) return;

			if (parameters[0x10 / sizeof(uint32_t)] != 0)
			{
				((Node*)(uintptr_t)parameters[4])->TriggerGlobalScript(0x7C, nullptr);
				//  fallthrough to case 8 check below
				const int r8 = popWait(8);
				if (r8 == -1) { popDefault(); return; }
				if (r8 == 1) return;
			}
		}
			if (localSlot() && *localSlot() == 0)
			{
				thread->GetCurrentStackElement()->m_Current = 9;
				thread->SetSleepTime(-1.0f, false);
				return;
			}
			goto AfterSound;

		case 8:
		{
			const int r8 = popWait(8);
			if (r8 == -1) { popDefault(); return; }
			if (r8 == 1) return;
		}
			if (localSlot() && *localSlot() == 0)
			{
				thread->GetCurrentStackElement()->m_Current = 9;
				thread->SetSleepTime(-1.0f, false);
				return;
			}
			goto AfterSound;

		case 9:
		case 10:
		{
			const int r10 = popWait(10);
			if (r10 == -1) { popDefault(); return; }
			if (r10 == 1) return;
		}
	AfterSound:
			node->_86B4B0(4);
			parameters[0x14 / sizeof(uint32_t)] = 0;
			node->TriggerGlobalScript(0xDF, nullptr);
			//  fallthrough to case B
			[[fallthrough]];

		case 0xB:
		{
			const int rB = popWait(0xB);
			if (rB == -1) { popDefault(); return; }
			if (rB == 1) return;

			if (parameters[0x10 / sizeof(uint32_t)] != 0)
			{
				//  Native @722D3E: receiver is params[0x10] (the sound
				//  node), not this handler's node.
				((Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)])->TriggerGlobalScript(0xDF, nullptr);
				const int rC = popWait(0xC);
				if (rC == -1) { popDefault(); return; }
				if (rC == 1) return;
			}
		}
			goto Trigger285;

		case 0xC:
		{
			const int rC = popWait(0xC);
			if (rC == -1) { popDefault(); return; }
			if (rC == 1) return;
		}
	Trigger285:
			//  Native @722D6B: receiver is params[0x0C] (the stored
			//  IntroMain node), not this handler's node.
			if (Node* introMainNode = (Node*)(uintptr_t)parameters[0x0C / sizeof(uint32_t)])
				introMainNode->TriggerGlobalScript(0x285, nullptr);
			//  fallthrough to case D
			[[fallthrough]];

		case 0xD:
		{
			const int rD = popWait(0xD);
			if (rD == -1) { popDefault(); return; }
			if (rD == 1) return;

			node->_86B4B0(2);
			parameters[0x0C / sizeof(uint32_t)] = 0;
			//  Native @722DA4-722DB8: ecx = GetScene(), and the argument
			//  word is ebp (= 0, xor'd at @722D7D), so this is
			//  TriggerScript(0x45, 0x4A, {0}) on the SCENE, not on this
			//  node and not the local slot. Same send as cutscene_ctrl
			//  Stage26 (@636967 region).
			if (Entity* const sceneEntity = node->GetScene())
			{
				uint32_t zero = 0;
				((Node*)sceneEntity)->TriggerScript(0x45, 0x4A, (const uint8_t*)&zero);
			}
		}
			[[fallthrough]];

		case 0xE:
		{
			const int rE = popWait(0xE);
			if (rE == -1) { popDefault(); return; }
			if (rE == 1) return;
		}
			//  Completion: pop the stack element (native epilogue
			//  @722DD7). A bare return here re-entered case 6 forever
			//  because popWait without a ref never advances m_Current
			//  (observed spin: thousands of cur=6 + TriggerScript
			//  (0x49) cycles after EOS in trace43).
			popDefault();
			return;

		default:
			popDefault();
			return;
		}

		//  Case 0 body (switch fallthrough target in the binary).
		thread->AdjustStackSize(1);
		// The playback flag must start false for both allocation callbacks.
		// The Linux fragment loader can leave stale high bytes in truth slots.
		node->_86B4B0(4);
		parameters[0x14 / sizeof(uint32_t)] = 0;
		if (int* slot = localSlot())
			*slot = 0;

		node->_86B4B0(8);
		parameters[0x24 / sizeof(uint32_t)] = 0;

		{
			char soundName[128] = {};
			std::snprintf(soundName, sizeof(soundName), "%s_Sound", node->GetName());

			int findArgs[2] = {0, (int)soundName};
			static_cast<Node*>(node->GetScene())->FindNode_Impl(findArgs);

			node->_86B4B0(3);
			parameters[0x10 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		}

	Case1:
		if (thread->HasCallStackRef())
		{
			const int r1 = thread->PopFromStackAndSetCurrent(1);
			if (r1 == -1)
			{
				popDefault();
				return;
			}
			if (r1 == 1)
				return;
			//  r1 == 0: fall through to the VM yield below (native).
		}
		//  Native LAB_00722A44 (@722A44): trigger script 0x45, method
		//  0x4A on the scene node with parameter {1} (@86A2B0), then
		//  gate pop(2) on the resulting call-stack ref.
		if (Node* const scene = node ? (Node*)node->GetScene() : nullptr)
		{
			uint32_t arg = 1;
			scene->TriggerScript(0x45, 0x4a, (const uint8_t*)&arg);
		}
		if (thread->HasCallStackRef())
		{
			const int r2 = thread->PopFromStackAndSetCurrent(2);
			if (r2 == -1)
			{
				popDefault();
				return;
			}
			if (r2 == 1)
				return;
		}
		goto Case2Body;
	}

	//  Paired state handlers (objdump @722E30-72302E, observed).
	//  Verified faithful: native @0x722e30 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_722E30(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	static void State_722E40(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(5);
		const bool wasZero = parameters[0x14 / sizeof(uint32_t)] == 0;
		parameters[0x18 / sizeof(uint32_t)] = 1;
		if (wasZero && parameters[0x1C / sizeof(uint32_t)] != 0)
		{
			thread->SetSleepFlags(false, thread->IsSleepRealTime());
			thread->SetFrameWait(-1);
		}
		thread->DecreaseStateMessageCount();
	}

	static void State_722E90(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(6);
		const bool wasZero = parameters[0x14 / sizeof(uint32_t)] == 0;
		parameters[0x1C / sizeof(uint32_t)] = 1;
		if (wasZero && parameters[0x18 / sizeof(uint32_t)] != 0)
		{
			thread->SetSleepFlags(false, thread->IsSleepRealTime());
			thread->SetFrameWait(-1);
		}
		thread->DecreaseStateMessageCount();
	}

	static void State_722EE0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		if (parameters[0x14 / sizeof(uint32_t)] == 1)
		{
			if (ScriptThread::CurrentParameterOffset >= 0)
			{
				if (int* slot = thread->GetStackSlotContents((unsigned int)ScriptThread::CurrentParameterOffset))
					*slot = 1;
			}
			thread->SetSleepFlags(false, thread->IsSleepRealTime());
			thread->SetFrameWait(-1);
		}
		thread->DecreaseStateMessageCount();
	}

	static void State_722F20(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		if (parameters[0x24 / sizeof(uint32_t)] != 0)
		{
			thread->SetSleepFlags(false, thread->IsSleepRealTime());
			thread->SetFrameWait(-1);
			thread->DecreaseStateMessageCount();
			return;
		}

		node->TriggerGlobalScript(0x67, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(4);
		parameters[0x14 / sizeof(uint32_t)] = 0;
		node->TriggerGlobalScript(0xDF, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (parameters[0x10 / sizeof(uint32_t)] != 0)
		{
			Node* sound = (Node*)(uintptr_t)parameters[4];
			sound->TriggerGlobalScript(0x67, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			sound->TriggerGlobalScript(0xDF, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		((Node*)(uintptr_t)parameters[0x0C / sizeof(uint32_t)])->TriggerGlobalScript(0x285, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		thread->StoreMethodInformation(&Handler_722970, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	static void State_722FF0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(2);
		parameters[0x0C / sizeof(uint32_t)] = args ? *(uint32_t*)args : 0;

		thread->StoreMethodInformation(&Handler_722900, 0, &Handler_722970, node,
						               Scriptbaked::GetGlobalScriptByName("Introcutscene_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Introcutscene_ctrl", "Node", false, true);

		//  *(inst+0x60) = FUN_00722900, first registration in @0x723040.
		inst->SetField60(&Handler_722900);
		
		inst->AddMember(0xe2f, (char*)"false", 0);
		inst->AddMember(0xe30, nullptr, 0);
		inst->AddMember(0xe31, nullptr, 0);
		inst->AddMember(0xe32, nullptr, 0);
		inst->AddMember(0xe33, (char*)"false", 0);
		inst->AddMember(0xe34, nullptr, 0);
		inst->AddMember(0xe35, nullptr, 0);
		inst->AddMember(0xe36, nullptr, 0);
		inst->AddMember(0xe37, (char*)"false", 0);
		//  REA evidence @0x723040 (observed): Scriptbaked("Introcutscene_ctrl", "Node", 0, 1),
		//  *(inst+0x60) = FUN_00722900 (field_60), members above verified in order (defaults
		//  "false" on 0xE2F/0xE33/0xE37). Methods (observed; AddMethod @48A690 =
		//  (id, thread, state)): 0xE4:722970->722E30, 0xE5:722970->722E40,
		//  0x282:722900->722FF0, 0x3D9:722970->722F20, 0x454:722970->722E90,
		//  0x455:722970->722EE0. Locals (observed; AddLocal @48A700):
		//  722900:null, 722970:tTRUTH (DAT_A3CEC4, DataType.h:122). All
		//  handlers above are ported and registered below. Remaining
		//  approximations: the @722970 case-1 VM yield (the inline scene
		//  VM script for TriggerScript(0x45,0x4A) is not executed; the
		//  synchronous completion is emulated) and the "%s_Sound"
		//  formatter @485E20 (a VM thunk; snprintf is the documented
		//  derived replacement). Command sends use TriggerGlobalScript(id)
		//  rather than the native TriggerScript(index,key); both dispatch
		//  the same baked command and the id form is the runtime-validated
		//  one that restored intro playback.
		
		//  AddLocal(@722900, nullptr) and AddLocal(@722970, tTRUTH) from
		//  @0x723040 (@7231A1 / @7231AF; [0xA3CEC4] is the truth type).
		inst->AddLocal(&Handler_722900, nullptr);
		inst->AddLocal(&Handler_722970, tTRUTH);

		inst->AddMethod(0xE4, &Handler_722970, &State_722E30);
		inst->AddMethod(0xE5, &Handler_722970, &State_722E40);
		inst->AddMethod(0x282, &Handler_722900, &State_722FF0);
		inst->AddMethod(0x3D9, &Handler_722970, &State_722F20);
		inst->AddMethod(0x454, &Handler_722970, &State_722E90);
		inst->AddMethod(0x455, &Handler_722970, &State_722EE0);

		inst->CalculateSize();
		
		return inst;
	};
};

Introcutscene_ctrl::Create();