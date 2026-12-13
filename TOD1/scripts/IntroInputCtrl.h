class IntroInputCtrl : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: find a named node below a context node
	//  (FindNode_Impl @0x88EB60, camera_move_ctrl idiom). Null
	//  guards are port-side.
	static Node* FindNodeOn(Node* context, const char* name)
	{
		if (!context)
			return nullptr;
		int args[2] = {0, (int)(uintptr_t)name};
		context->FindNode_Impl(args);
		return (Node*)(uintptr_t)(uint32_t)args[0];
	}

	//  ControlSetup queries (thiscall asm shims, master_control
	//  precedent): the receiver is the params[0x04] node word cast
	//  to this class, exactly as native loads it into ecx.
	bool IsControlPressed_Impl_925370(float control)
		asm("_ZNK12ControlSetup21IsControlPressed_ImplEf");
	int GetControlId_Impl_9250E0(const char* controlname)
		asm("_ZNK12ControlSetup17GetControlId_ImplEPKc");

	//  Purpose: park thread handler @0x723210 (field_60; thread
	//  handler for method 0x13A; objdump): state 0 falls straight
	//  into the park epilogue, states 1/2 pop via @48E8F0(2) when
	//  a saved callstack ref exists, any other state pops the
	//  callstack. No AdjustStackSize and no stack-size decrement
	//  (CollisionWarning Handler_61DDE0 shape).
	static void Handler_723210(ScriptThread* thread)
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

	//  Purpose: intro input poller local @0x723280 (registered
	//  local; transition target installed by State_7233E0;
	//  objdump, jump table @0x7233C8 for states 0..5): polls the
	//  three stored control ids (current-node params +0x10/+0x14/+0x18
	//  via IsControlPressed_Impl @925370 on the params+0x04 node),
	//  triggering globals 0x452/0x451/0x453 on the IntroCommon
	//  params+0x20 node when pressed, with gate pop(1)/(2)/(3)
	//  after each send (entry states 4/5 gate pop(5) then restart
	//  at the first poll). Falls through to the frame-wait
	//  epilogue: state=4, SetFrameWait(TotalFrames+1 when scene-
	//  time synced else NewFrameNumber+1). Default pops.
	static void Local_723280(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node ? node->m_Parameters : nullptr;
		const int state = thread->GetCurrentStackElement()->m_Current;

		auto gate = [&](int popIndex) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int result = thread->PopFromStackAndSetCurrent(popIndex);
			if (result == -1)
				return -1;
			if (result == 1)
				return 1;
			return 0;
		};
		auto isPressed = [&](int paramOffset) -> bool
		{
			if (!parameters)
				return false;
			const uint32_t ctrlWord = parameters[0x04 / sizeof(uint32_t)];
			if (!ctrlWord)
				return false;
			const float control = static_cast<float>(static_cast<int32_t>(parameters[paramOffset / sizeof(uint32_t)]));
			return ((IntroInputCtrl*)(void*)(uintptr_t)ctrlWord)->IsControlPressed_Impl_925370(control);
		};
		auto sendToIntroCommon = [&](int scriptId)
		{
			Node* target = ParamNode(IntroCommonScriptNode, 0x20);
			if (target)
				target->TriggerGlobalScript(scriptId, nullptr);
		};

		if (state > 5)
		{
			thread->PopFromCallstack();
			return;
		}

		switch (state)
		{
		case 4:
		case 5:
		{
			const int g = gate(5);
			if (g < 0)
			{
				thread->PopFromCallstack();
				return;
			}
			if (g > 0)
				return;
			goto body0;
		}
		case 0:
			goto body0;
		case 1:
		{
			const int g = gate(1);
			if (g < 0)
			{
				thread->PopFromCallstack();
				return;
			}
			if (g > 0)
				return;
			goto body1;
		}
		case 2:
		{
			const int g = gate(2);
			if (g < 0)
			{
				thread->PopFromCallstack();
				return;
			}
			if (g > 0)
				return;
			goto body2;
		}
		case 3:
		{
			const int g = gate(3);
			if (g < 0)
			{
				thread->PopFromCallstack();
				return;
			}
			if (g > 0)
				return;
			goto park4;
		}
		default:
			thread->PopFromCallstack();
			return;
		}

	body0:
		if (isPressed(0x10))
		{
			sendToIntroCommon(0x452);
			const int g = gate(1);
			if (g < 0)
			{
				thread->PopFromCallstack();
				return;
			}
			if (g > 0)
				return;
		}
	body1:
		if (isPressed(0x14))
		{
			sendToIntroCommon(0x451);
			const int g = gate(2);
			if (g < 0)
			{
				thread->PopFromCallstack();
				return;
			}
			if (g > 0)
				return;
		}
	body2:
		if (isPressed(0x18))
		{
			sendToIntroCommon(0x453);
			const int g = gate(3);
			if (g < 0)
			{
				thread->PopFromCallstack();
				return;
			}
			if (g > 0)
				return;
		}
	park4:
		thread->GetCurrentStackElement()->m_Current = 4;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
	}

	//  Purpose: paired state for method 0x13A (@0x7233E0,
	//  objdump): resolves the "TwoStickSetup" node under the current
	//  node's scene (GetScene @88C570 + FindNode_Impl @88EB60; the
	//  node is CurrentScriptNode [0xA3B75C], not the Cache node),
	//  stores it at current-node params+0x04, resolves the five menu
	//  control ids by name (@9250E0 GetControlId_Impl on that node:
	//  menu_up/menu_down/menu_select/cutscene_fast_fwd/
	//  menu_freeblocks) into params+0x08..+0x18 with journal
	//  markers 0..5 (_86B4B0) interleaved and callstack-ref gates
	//  between each, then installs Handler_723210 -> Local_723280
	//  via StoreMethodInformation (@48CE10, dummy
	//  GlobalScriptsArray[330] @0xA3BCCC) and runs the
	//  DecreaseStateMessageCount tail. Null guards port-side.
	static void State_7233E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node ? node->m_Parameters : nullptr;

		Entity* scene = node ? node->GetScene() : nullptr;
		Node* twoStick = FindNodeOn((Node*)scene, "TwoStickSetup");
		// IntroCommon runs during the start walk, before the setup sibling has
		// necessarily registered its authored control names.
		if (twoStick)
			twoStick->TriggerGlobalScript(GetCommandByName("start"), nullptr);

		if (node)
			node->_86B4B0(0);
		if (parameters)
			parameters[0x04 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)twoStick;
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		auto resolveControl = [&](const char* name, int marker, int paramOffset) -> bool
		{
			const uint32_t controlId = twoStick
				? (uint32_t)((IntroInputCtrl*)(void*)twoStick)->GetControlId_Impl_9250E0(name)
				: 0;
			if (node)
				node->_86B4B0(marker);
			if (parameters)
				parameters[paramOffset / sizeof(uint32_t)] = controlId;
			return !thread->HasCallStackRef();
		};

		if (!resolveControl("menu_up", 1, 0x08) ||
		    !resolveControl("menu_down", 2, 0x0C) ||
		    !resolveControl("menu_select", 3, 0x10) ||
		    !resolveControl("cutscene_fast_fwd", 4, 0x14) ||
		    !resolveControl("menu_freeblocks", 5, 0x18))
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		thread->StoreMethodInformation(&Handler_723210, 0, &Local_723280,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[330]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("IntroInputCtrl", "Node", false, true);
		
		inst->AddMember(0x945, nullptr, 0);
		inst->AddMember(0xc55, nullptr, 0);
		inst->AddMember(0xc56, nullptr, 0);
		inst->AddMember(0xc57, nullptr, 0);
		inst->AddMember(0xc9e, nullptr, 0);
		inst->AddMember(0xe2e, nullptr, 0);

		//  Native ctor @0x723500 (objdump): field_60 = 0x723210
		//  (FUN_00723210, REA-observed); AddMethod @48A690
		//  (state 0x7233E0, thread 0x723210, id 0x13A); AddLocal
		//  @48A700 x2 (type 0: proc 0x723210, proc 0x723280).
		inst->SetField60(&Handler_723210);
		inst->AddMethod(0x13a, &Handler_723210, &State_7233E0);
		inst->AddLocal(&Handler_723210, nullptr);
		inst->AddLocal(&Local_723280, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

IntroInputCtrl::Create();
