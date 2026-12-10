class GateRoot : public Scriptbaked
{
public:
	//  Park thread handler @0x683530 (field_60; thread handler for method
	//  0x13A; REA observed FUN_00683530): AdjustStackSize(2) on state 0,
	//  states 1/2 pop via @48E8F0(2), stack size decremented by 2 on the
	//  default/pop paths, park epilogue (state=1, Sleeping set,
	//  scene-time sync, sleep-until -1).
	static void Handler_683530(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(2);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Paired state handler for method 0x13A (@0x6835B0, objdump):
	//  pair {node, 2} passed to @62E180 with CurrentScriptNode set to
	//  CommonScriptNode (@A3B590), i.e. node SetFlags((flags & 0xFFF) | 2)
	//  (left as CommonScriptNode afterwards, as native). Then
	//  _86B4B0(15/16/17) with params+0x44/+0x48/+0x4C zeroed, local slots
	//  0/1 zeroed, FindNode("AICtrl") -> params+0x44. params+0x10 selects
	//  the track pair resolved under CacheScriptNode params[0x340]:
	//  0 -> "StandartTracks"/"SwingTrack" (the swing node into both
	//  +0x48 and +0x4C); 1 -> "StandartTracks"/"SliderTrack" (slider into
	//  both); other -> slider into +0x48, then a fresh
	//  "StandartTracks"/"SwingTrack" pair with the swing node into +0x4C.
	//  Tail: FindNode("MoveCtrl_A") -> params+0x50 (_86B4B0(18)),
	//  FindNode("MoveCtrl_B") -> params+0x54 (_86B4B0(19)), each gated on
	//  thread+0x3C; ends with DecreaseStateMessageCount @48CD50.
	//  (Null guards on the cache-track chain are port-side.)
	static void State_6835B0(ScriptThread* thread, void*)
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

		//  @62E180({node, 2}) under CommonScriptNode.
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		if (node)
			node->SetFlags((int)((node->m_Flags.m_Flags & 0xfff) | 2));

		if (!thread->HasCallStackRef())
		{
			node->_86B4B0(15);
			parameters[0x44 / sizeof(uint32_t)] = 0;
			node->_86B4B0(16);
			parameters[0x48 / sizeof(uint32_t)] = 0;
			node->_86B4B0(17);
			parameters[0x4C / sizeof(uint32_t)] = 0;

			thread->CurrentLocalSlot(0) = 0;
			thread->CurrentLocalSlot(1) = 0;

			Node* aiNode = findNode(node, "AICtrl");
			node->_86B4B0(15);
			parameters[0x44 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)aiNode;

			if (!thread->HasCallStackRef())
			{
				Node* cacheTrackNode = (Node*)CacheScriptNode->m_Parameters[0x340 / sizeof(uint32_t)];
				const uint32_t trackMode = parameters[0x10 / sizeof(uint32_t)];

				if (trackMode == 0)
				{
					Node* stdNode = findNode(cacheTrackNode, "StandartTracks");
					Node* swingNode = findNode(stdNode, "SwingTrack");
					node->_86B4B0(16);
					parameters[0x48 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)swingNode;

					if (!thread->HasCallStackRef())
					{
						node->_86B4B0(17);
						parameters[0x4C / sizeof(uint32_t)] = parameters[0x48 / sizeof(uint32_t)];
						goto TAIL;
					}
				}
				else if (trackMode == 1)
				{
					Node* stdNode = findNode(cacheTrackNode, "StandartTracks");
					Node* sliderNode = findNode(stdNode, "SliderTrack");
					node->_86B4B0(16);
					parameters[0x48 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)sliderNode;

					if (!thread->HasCallStackRef())
					{
						node->_86B4B0(17);
						parameters[0x4C / sizeof(uint32_t)] = parameters[0x48 / sizeof(uint32_t)];
						goto TAIL;
					}
				}
				else
				{
					Node* stdNode = findNode(cacheTrackNode, "StandartTracks");
					Node* sliderNode = findNode(stdNode, "SliderTrack");
					node->_86B4B0(16);
					parameters[0x48 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)sliderNode;

					if (!thread->HasCallStackRef())
					{
						Node* stdNode2 = findNode(cacheTrackNode, "StandartTracks");
						Node* swingNode = findNode(stdNode2, "SwingTrack");
						node->_86B4B0(17);
						parameters[0x4C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)swingNode;

						if (!thread->HasCallStackRef())
							goto TAIL;
					}
				}
			}
		}

		goto END;

	TAIL:
		{
			Node* moveA = findNode(node, "MoveCtrl_A");
			node->_86B4B0(18);
			parameters[0x50 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)moveA;

			if (!thread->HasCallStackRef())
			{
				Node* moveB = findNode(node, "MoveCtrl_B");
				node->_86B4B0(19);
				parameters[0x54 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)moveB;
			}
		}

	END:
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("GateRoot", "Node", false, false);

		//  *(inst+0x60) = FUN_00683530 (REA @0x683800, observed).
		inst->SetField60(&Handler_683530);

		inst->AddMember(0x373, (char*)"22", 0);
		inst->AddMember(0x9ae, nullptr, 0);
		inst->AddMember(0x9ad, nullptr, 0);
		inst->AddMember(0x9c3, nullptr, 0);
		inst->AddMember(0x9be, (char*)"90.000000", 0);
		inst->AddMember(0x9bf, (char*)"90.000000", 0);
		inst->AddMember(0x9c0, (char*)"5.000000", 0);
		inst->AddMember(0x9c1, (char*)"5.000000", 0);
		inst->AddMember(0x9b7, (char*)"1.000000", 0);
		inst->AddMember(0x9b8, (char*)"1.000000", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x9c2, (char*)"true", 0);
		inst->AddMember(0x9b0, (char*)"false", 0);
		inst->AddMember(0x9a8, (char*)"55", 0);
		inst->AddMember(0x9ac, (char*)"false", 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0x9ba, nullptr, 0);
		inst->AddMember(0x9bb, nullptr, 0);
		inst->AddMember(0x9bc, nullptr, 0);
		inst->AddMember(0x9bd, nullptr, 0);

		//  Method registration in @0x683800 (observed): 0x13A (thread
		//  @683530, state @6835B0).
		inst->AddMethod(0x13a, &Handler_683530, &State_6835B0);

		//  Local registrations in @0x683800 (observed): (@683530, tEntity) x2
		//  (DAT_00A3CEE0 = tEntity).
		inst->AddLocal(&Handler_683530, tEntity);
		inst->AddLocal(&Handler_683530, tEntity);

		inst->CalculateSize();

		return inst;
	};
};

GateRoot::Create();
