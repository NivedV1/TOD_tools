class IntroMain : public Scriptbaked
{
public:
	//  Entry handler @0x723BB0 (field_60), ported from observed pseudocode
	//  (FUN_00723bb0, unpacked EXE). State is m_CurrentStackElement->m_Current
	//  (native *(thread+0x40)+8); +0x3C is m_CallStackRef, the flags word at
	//  +0x34 low half is m_StackSize, +0x2C is the sleep deadline.
	static void Handler_723BB0(ScriptThread* thread)
	{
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
			thread->PopFromCallstack();
			return;
		}

		//  Epilogue (re-reads the current element: PopFromStackAndSetCurrent
		//  may have moved it): state = 1, Sleeping set / SleepRealTime
		//  cleared (flags & ~0x2000000 | 0x1000000), scene-time sync, park.
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Thread handler @0x7235F0 (ids 0x285/0x451), ported from observed
	//  pseudocode + assembly (ev_31de8fac...). No VM-thunk calls. State 0
	//  parks one frame on the scene/game frame counter selected by the
	//  SceneTimeSynced flag (@A3DCE4=TotalFrames, @A3DCE0=NewFrameNumber,
	//  thread+0x30=m_WaitForFrame); states 1/2 resolve the SCIIntro node
	//  through the scene and store it in this node's parameter slot at
	//  byte +0x60 (after the @86B4B0(0x15) rewind notification); state 3
	//  triggers global script 0x282 on SCIIntro with this node as the
	//  argument. Method registration still waits on the paired state
	//  handlers (@723B50/@723750 are dispatch-table-only entries with no
	//  Ghidra procedure), so only the AddLocal below is registered.
	static void Handler_7235F0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;

		case 5:
		case 6:
			if (thread->HasCallStackRef())
			{
				const int result6 = thread->PopFromStackAndSetCurrent(6);
				if (result6 == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result6 == 1)
					return;
			}
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result2 = thread->PopFromStackAndSetCurrent(2);
				if (result2 == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result2 == 1)
					return;
			}

			{
				int findArgs[2] = {0, (int)"SCIIntro"};
				static_cast<Node*>(node->GetScene())->FindNode_Impl(findArgs);

				node->_86B4B0(0x15);
				parameters[0x60 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			}
			//  fallthrough to case 3

		case 3:
			if (thread->HasCallStackRef())
			{
				const int result3 = thread->PopFromStackAndSetCurrent(3);
				if (result3 == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result3 == 1)
					return;
			}

			{
				Node* sciIntro = (Node*)parameters[0x60 / sizeof(uint32_t)];
				Node* thisNode = node;
				sciIntro->TriggerGlobalScript(0x282, &thisNode);
			}
			//  fallthrough to case 4

		case 4:
			if (thread->HasCallStackRef())
			{
				const int result4 = thread->PopFromStackAndSetCurrent(4);
				if (result4 == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result4 == 1)
					return;
			}
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 5;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Thread handler @0x723770, ported from objdump disassembly (no
	//  Ghidra procedure exists; jump table at 0x723858 =
	//  [723795, 7237C0, 7237F0, 723811, 723811]). Mirrors @7235F0's shape:
	//  state 0 resolves "DeadlineIntro" into parameter byte +0x60, state 1
	//  waits via PopFromStackAndSetCurrent(1) then triggers 0x282 on it,
	//  states 2/3/4 wait via Pop(2)/Pop(4); epilogue sets state 3 and
	//  SetSleepTime(-1, false).
	static void Handler_723770(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			{
				int findArgs[2] = {0, (int)"DeadlineIntro"};
				static_cast<Node*>(node->GetScene())->FindNode_Impl(findArgs);

				node->_86B4B0(0x15);
				parameters[0x60 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			}
			//  fallthrough to case 1

		case 1:
			if (thread->HasCallStackRef())
			{
				const int result1 = thread->PopFromStackAndSetCurrent(1);
				if (result1 == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result1 == 1)
					return;
			}

			{
				Node* deadlineIntro = (Node*)parameters[0x60 / sizeof(uint32_t)];
				Node* thisNode = node;
				deadlineIntro->TriggerGlobalScript(0x282, &thisNode);
			}
			//  fallthrough to case 2

		case 2:
			if (thread->HasCallStackRef())
			{
				const int result2 = thread->PopFromStackAndSetCurrent(2);
				if (result2 == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result2 == 1)
					return;
			}
			break;

		case 3:
		case 4:
			if (thread->HasCallStackRef())
			{
				const int result4 = thread->PopFromStackAndSetCurrent(4);
				if (result4 == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result4 == 1)
					return;
			}
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Paired state handler for method 0x285 (@0x723B50, objdump): installs
	//  thread handler @7235F0 with state handler @723770 via
	//  StoreMethodInformation (@48CDF0 thunk passes -1 as field_4), on the
	//  current script node with this script (DAT_A3BD88, resolved here by
	//  name), then DecreaseStateMessageCount.
	static void State_723B50(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7235F0, -1, &Handler_723770,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("IntroMain"));
		thread->DecreaseStateMessageCount();
	}

	//  Paired state handler for method 0x451 (@0x723750, objdump): triggers
	//  global script 0x3D9 on the node stored at current-node parameter
	//  byte +0x60, then DecreaseStateMessageCount.
	static void State_723750(ScriptThread* thread, void*)
	{
		Node* storedNode = (Node*)ScriptThread::CurrentScriptNode->m_Parameters[0x60 / sizeof(uint32_t)];
		storedNode->TriggerGlobalScript(0x3D9, nullptr);
		thread->DecreaseStateMessageCount();
	}

//  Thread handler @0x723890 (objdump, jump table at 0x723978 =
	//  [7238B5, 7238E0, 723910, 723931, 723931]): identical shape to
	//  @723770, resolving "GameIntro" (0x9C5F88) instead of DeadlineIntro.
	static void Handler_723890(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			{
				int findArgs[2] = {0, (int)"GameIntro"};
				static_cast<Node*>(node->GetScene())->FindNode_Impl(findArgs);

				node->_86B4B0(0x15);
				parameters[0x60 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			}
			//  fallthrough to case 1

		case 1:
			if (thread->HasCallStackRef())
			{
				const int result1 = thread->PopFromStackAndSetCurrent(1);
				if (result1 == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result1 == 1)
					return;
			}

			{
				Node* gameIntro = (Node*)parameters[0x60 / sizeof(uint32_t)];
				Node* thisNode = node;
				gameIntro->TriggerGlobalScript(0x282, &thisNode);
			}
			//  fallthrough to case 2

		case 2:
			if (thread->HasCallStackRef())
			{
				const int result2 = thread->PopFromStackAndSetCurrent(2);
				if (result2 == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result2 == 1)
					return;
			}
			break;

		case 3:
		case 4:
			if (thread->HasCallStackRef())
			{
				const int result4 = thread->PopFromStackAndSetCurrent(4);
				if (result4 == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result4 == 1)
					return;
			}
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Paired state handler @0x723B80 (objdump): transition to thread
	//  handler @723770 with state handler @723890, then
	//  DecreaseStateMessageCount. Same shape as State_723B50.
	static void State_723B80(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_723770, -1, &Handler_723890,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("IntroMain"));
		thread->DecreaseStateMessageCount();
	}

	//  Paired state handlers @0x723870/@0x723990 (objdump): identical
	//  bodies to State_723750 (trigger 0x3D9 on the params+0x60 node,
	//  then DecreaseStateMessageCount) for the @723770/@723890 threads.
	static void State_723870(ScriptThread* thread, void*)
	{
		Node* storedNode = (Node*)ScriptThread::CurrentScriptNode->m_Parameters[0x60 / sizeof(uint32_t)];
		storedNode->TriggerGlobalScript(0x3D9, nullptr);
		thread->DecreaseStateMessageCount();
	}

	static void State_723990(ScriptThread* thread, void*)
	{
		Node* storedNode = (Node*)ScriptThread::CurrentScriptNode->m_Parameters[0x60 / sizeof(uint32_t)];
		storedNode->TriggerGlobalScript(0x3D9, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Thread handler @0x725980: defined below (StartScreen handler).

	//  Thread handler @0x7239B0, ported from objdump disassembly (jump
	//  table at 0x723AF8 = [7239D5, 723A08, 723A60, 723A90, 723AB1,
	//  723AB1]). State 0 resolves "Attractmovie" (0x9C5F94) into parameter
	//  byte +0x60; state 1 waits via Pop(1), then if parameter dword 42
	//  (byte +0xA8) is set, reads its property 0x945 via
	//  CallPropertySetter and calls TriggerScript(0x53, 0xAB, {0, found})
	//  on the returned node, waits via Pop(2); then triggers 0x282 on the
	//  Attractmovie node; states 2/3 wait via Pop(2)/Pop(3), states 4/5
	//  via Pop(5); epilogue sets state 4 and SetSleepTime(-1, false).
	//  The TriggerScript parameter word order ({0, foundNode}) is derived
	//  from stack-slot tracking of the assembly (the buffer's first word
	//  is zeroed at 0x723A53, the second holds the FindNode result saved
	//  at 0x7239F8).
	static void Handler_7239B0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			{
				int findArgs[2] = {0, (int)"Attractmovie"};
				static_cast<Node*>(node->GetScene())->FindNode_Impl(findArgs);

				node->_86B4B0(0x15);
				parameters[0x60 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			}
			//  fallthrough to case 1
			[[fallthrough]];

		case 1:
			if (thread->HasCallStackRef())
			{
				const int result1 = thread->PopFromStackAndSetCurrent(1);
				if (result1 == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result1 == 1)
					return;
			}

			if (parameters[0xA8 / sizeof(uint32_t)] != 0)
			{
				Node* controlNode = (Node*)parameters[0xA8 / sizeof(uint32_t)];
				int32_t propertyValue = 0;
				controlNode->CallPropertySetter(0x945, &propertyValue);

				Node* valueNode = (Node*)propertyValue;
				const uint32_t triggerParams[2] = {0, parameters[0x60 / sizeof(uint32_t)]};
				valueNode->TriggerScript(0x53, 0xAB, (const uint8_t*)triggerParams);

				if (thread->HasCallStackRef())
				{
					const int result2 = thread->PopFromStackAndSetCurrent(2);
					if (result2 == -1)
					{
						thread->PopFromCallstack();
						return;
					}
					if (result2 == 1)
						return;
				}
			}
			goto Trigger282;

		case 2:
			if (thread->HasCallStackRef())
			{
				const int result2 = thread->PopFromStackAndSetCurrent(2);
				if (result2 == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result2 == 1)
					return;
			}
			goto Trigger282;

		case 3:
			goto Pop3;

		case 4:
		case 5:
			if (thread->HasCallStackRef())
			{
				const int result5 = thread->PopFromStackAndSetCurrent(5);
				if (result5 == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result5 == 1)
					return;
			}
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		goto Epilogue;

	Trigger282:
		{
			Node* attractMovie = (Node*)parameters[0x60 / sizeof(uint32_t)];
			Node* thisNode = node;
			attractMovie->TriggerGlobalScript(0x282, &thisNode);
		}

	Pop3:
		if (thread->HasCallStackRef())
		{
			const int result3 = thread->PopFromStackAndSetCurrent(3);
			if (result3 == -1)
			{
				thread->PopFromCallstack();
				return;
			}
			if (result3 == 1)
				return;
		}

	Epilogue:
		thread->GetCurrentStackElement()->m_Current = 4;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Paired state handler @0x726410 (objdump): transition to thread
	//  handler @7239B0 with state handler @725980 (defined below), then
	//  DecreaseStateMessageCount. Same shape as State_723B50.
	static void State_726410(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7239B0, -1, &Handler_725980,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("IntroMain"));
		thread->DecreaseStateMessageCount();
	}

	//  Paired state handler @0x723B10 (objdump): identical trigger stub
	//  to State_723750 for the @7239B0 thread.
	static void State_723B10(ScriptThread* thread, void*)
	{
		Node* storedNode = (Node*)ScriptThread::CurrentScriptNode->m_Parameters[0x60 / sizeof(uint32_t)];
		storedNode->TriggerGlobalScript(0x3D9, nullptr);
		thread->DecreaseStateMessageCount();
	}

//  Paired state handler @0x727260 (objdump): transition to thread
	//  handler @723890 with state handler @725980 (defined below), then
	//  DecreaseStateMessageCount. Same shape as State_723B50.
	static void State_727260(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_723890, -1, &Handler_725980,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("IntroMain"));
		thread->DecreaseStateMessageCount();
	}

//  Menu builder FUN_00723E70 (objdump @723E70-72586F, observed):
	//  prologue (system language -> +0x48, +0x28=-1, InputCtrl -> +0xA8),
	//  Textboxes walk (@723F30), language entries/matching/per-entry setup
	//  (@723FC8-724FA9), FlagSelectionSprite (@724FA9), LangArt/LanguageTB/
	//  Vinette lookups (@725089), vignette/LanguageTB sizing, children-list
	//  fills + TriggerScript setups (@72534F), final Textbox lookup
	//  (@725830) -> *outResult=1. Every HasCallStackRef check bails to the
	//  single epilogue @72586F (string cleanup + ret; *outResult stays 0).
	//  The @722810/@7227F0 flag helpers below are ported from their
	//  recovered runtime bodies. The native float-init slice (@724CCE-724D6E: IntroCommon[1]=
	//  800, [2]=600, params+0x40=[2]*0.07, params+0x44=[1]*0.1, each store
	//  preceded by its _86B4B0 notification) is now ported between the
	//  matching loop and the per-entry setup loop below, together with
	//  the preceding @724C9A GetScene/GetScreenSize probe (@88C570/@88C7B0;
	//  its result lands in stack locals the native code never reads) and
	//  the HasCallStackRef bail that separates the probe from the stores,
	//  so the per-entry/FlagSelectionSprite vectors read the freshly
	//  written +0x40/+0x44 values. Immediately after the float-init
	//  slice, the pre-loop locals slice (@724D73-724DD1: esp+0x68 =
	//  IntroCommon[1]*0.35, esp+0x6C = IntroCommon[2]*0.3, esp+0x70 =
	//  IntroCommon[2]*0.09, then _86B4B0(0x28) / params+0xAC=0 /
	//  _86B4B0(0x11)) is likewise ported at its native position: the
	//  esp+0x68/+0x6C locals are the per-entry flag/textbox position
	//  addends (the esp+0x70 local only accumulates += esp+0x6C per
	//  entry and is never observably read). The leading _87AE70 call on the
	//  [A3BB80] global (String-shaped local) has no observable effect and
	//  is omitted.
	//  Purpose: disable-node VM helper @722810 (jmp *[0x12AF6AC]).
	//  Native body @0x418750, recovered from a runtime memory dump of
	//  the original game: on first call SecuROM routes the slot
	//  through its .securom stub (push 0x1319C0A; push 0x40477C;
	//  push 0xCC68C0; pushf; sub [esp+4],0xE1F0; popf; ret - the
	//  arithmetic target 0xCC68C0-0xE1F0 is the CB86D0 VM dispatcher)
	//  and patches [0x12AF6AC] to 0x418750, where the plaintext body
	//  always sat in the static image. The body ignores both
	//  arguments except the slot: it loads *slot, returns when null,
	//  else tail-calls SetFlags (@500BE0, vtable slot +0x10) with
	//  (flags & [0x12B0C4C]) | 1 - the mask global reads 0xFFE at
	//  runtime, so this sets the node's Disable flag (bit 0).
	//  Callees: SetFlags only. The thread argument is unused, so
	//  the callers' HasCallStackRef bail after this call never fires
	//  from here. Every call site saves/restores
	//  CurrentScriptNode around the preset+call pair; the preset is
	//  inert for this helper (leaving it in place originally leaked
	//  IntroCommonScriptNode into later captures and corrupted the
	//  heap via @723C30's parameters[0xAC] write).
	static void VmCall722810(ScriptThread*, Node** slot)
	{
		if (!slot)
			return;

		Node* target = *slot;
		if (!target)
			return;

		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	static void MenuBuilder_723E70(ScriptThread* thread, int* outResult)
	{
		Node* scriptNode = ScriptThread::CurrentScriptNode;
		DataType* listEntityType = DataType::LoadScript("list(entity)");
		uint32_t* parameters = scriptNode->m_Parameters;

		int languageId = 0;
		tBuiltin->GetSystemLanguage(&languageId); // @4855D0 via [A3B578]

		scriptNode->_86B4B0(0x15);
		parameters[0x48 / sizeof(uint32_t)] = (uint32_t)languageId;

		scriptNode->_86B4B0(7);
		parameters[0x28 / sizeof(uint32_t)] = (uint32_t)-1;

		int findArgs[2] = {0, (int)"InputCtrl"};
		static_cast<Node*>(scriptNode->GetScene())->FindNode_Impl(findArgs);

		scriptNode->_86B4B0(0x27);
		parameters[0xA8 / sizeof(uint32_t)] = (uint32_t)findArgs[0];

		//  Textboxes children walk (objdump @723F30-723FC8, observed):
		//  clear the params +0x50 list, resolve "Textboxes", then call
		//  the @722810 VM helper on each child (with CurrentScriptNode
		//  preset to IntroCommonScriptNode), bailing out when the
		//  thread gains a callstack ref. The helper disables each
		//  child (see VmCall722810); this walk does not fill the
		//  list - the per-language entry fills that populate it are in
		//  the language-entries block immediately below.
		//  Entries are kept in a builder-local heap vector whose pointer
		//  is stored in the params +0x50 slot (shared with @723C30): the
		//  slot does not hold a valid repo ListStorage* in this build
		//  (member offsets vs native shift by an earlier member size),
		//  and repo list(s_language) round-trips truncate entry fields.
		//  Documented deviation preserving the native sharing contract.
		auto* languageEntries = new std::vector<std::vector<uint32_t>>();
		parameters[0x50 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)languageEntries;
		{
			scriptNode->_86B4B0(0x11);
			languageEntries->clear();

			int textboxesArgs[2] = {0, (int)"Textboxes"};
			static_cast<Node*>(scriptNode->GetScene())->FindNode_Impl(textboxesArgs);
			if (thread->HasCallStackRef())
				return;

			//  Native reads the lookup result's +0x44 without a null check
			//  (objdump @723F81), so reaching here with no "Textboxes" node
			//  means the scene in view is not the one this menu builder was
			//  written for -- report which scene/owner the thread carries and
			//  which node names the tree actually has, then skip the walk
			//  instead of faulting (a native run cannot reach this state, so
			//  the fault would be a port artefact, not original behaviour).
			if (!textboxesArgs[0])
			{
				Node* const scene = static_cast<Node*>(scriptNode->GetScene());
				LogDump::LogA((char*)"INTROMAINNOTEXTBOXES scriptNode=%p name=%s type=%s scene=%p instance=%p inputctrl=%p sameScene=%d\n",
				              (void*)scriptNode,
				              scriptNode->m_Name ? scriptNode->m_Name : "(null)",
				              (scriptNode->m_ScriptEntity && scriptNode->m_ScriptEntity->TypeName.m_Str) ? scriptNode->m_ScriptEntity->TypeName.m_Str : "(null)",
				              (void*)scene, (void*)Scene::SceneInstance,
				              (void*)findArgs[0],
				              (scene && (Node*)Scene::SceneInstance == scene) ? 1 : 0);
				int visited = 0, hits = 0;
				for (Node* walk = scene ? scene->m_FirstChild : nullptr; walk; walk = walk->m_NextSibling)
				{
					//  Direct children only: Textboxes is a child of the menu
					//  root in the frontend, so its absence there is the answer.
					++visited;
					if (walk->m_Name && hits < 10 &&
					    (strstr(walk->m_Name, "TextBox") || strstr(walk->m_Name, "Textbox") ||
					     strstr(walk->m_Name, "Input") || strstr(walk->m_Name, "Ctrl")))
					{
						++hits;
						LogDump::LogA((char*)"INTROMAINNOTEXTBOXESCHILD name=%s type=%s node=%p\n",
						              walk->m_Name,
						              (walk->m_ScriptEntity && walk->m_ScriptEntity->TypeName.m_Str) ? walk->m_ScriptEntity->TypeName.m_Str : "(null)",
						              (void*)walk);
					}
				}
				LogDump::LogA((char*)"INTROMAINNOTEXTBOXESSCAN sceneChildren=%d hits=%d\n", visited, hits);
				*outResult = 0;
				return;
			}

			for (Node* child = ((Node*)textboxesArgs[0])->m_FirstChild; child; child = child->m_NextSibling)
			{
				Node* savedVmCallerNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = IntroCommonScriptNode;
				Node* childSlot = child;
				VmCall722810(thread, &childSlot);
				ScriptThread::CurrentScriptNode = savedVmCallerNode;
				if (thread->HasCallStackRef())
					return;
			}
		}

		std::string lastTextboxName;

		//  Language entries + matching/counter loops (objdump
		//  @723FC8-724FA9, observed), run BEFORE FlagSelectionSprite to
		//  match native order (loop exit @724DEC jge @724FA9 falls
		//  through to FlagSel; every bail -> epilogue @72586F). All six
		//  languages ported: English written out below, French/Italien/
		//  German/Spanish/Danish via the table loop (identical gated
		//  pattern). Native stores entry POINTERS via list(entity)
		//  ([A3B8A8]) while reading back through list(s_language)
		//  ([A3B8E8]) stride (count = size / [+0x24]) - dual-type quirk:
		//  port keeps builder-local vector copies (below) shared via
		//  +0x50 with @723C30 because repo list round-trips truncate;
		//  whether pointer-vs-value is observable beyond truncation is
		//  unknown (documented deviation).
		{
			DataType* langEntryType = DataType::LoadScript("s_language");
				//  StructType's DataType::Size is TYPE_STRUCT_SIZE (1); the
			//  builder's entry layout is 5 dwords from disassembly
			//  (name, index, flagNode, textboxNode, code/textboxName).
			(void)langEntryType;
			const unsigned int entryDwords = 5;

			//  Builder-local entry copies: the repo ListType element size
			//  for StructType elements truncates entries to the
			//  TYPE_STRUCT_SIZE dword on op9/op10 round-trips (native
			//  stores entry pointers instead), which lost flag/textbox
			//  fields and crashed the counter loop on null nodes. The
			//  op9 pushes below still happen for native parity; reads
			//  come from these local copies (documented deviation).
			auto listCount = [&]() -> int
			{
				return (int)languageEntries->size();
			};
			auto getEntry = [&](const int index, uint32_t* outWords)
			{
				if (index >= 0 && (size_t)index < languageEntries->size())
					std::memcpy(outWords, (*languageEntries)[index].data(),
					            (*languageEntries)[index].size() * sizeof(uint32_t));
			};

			//  Language entries (@723FC8-724C00, objdump observed): each
			//  language is gated on a parameter dword; when set, an entry
			//  {name, index, flagNode, textboxNode, codeOrTextboxName} is
			//  built (flag + formatted Textbox%i lookups, each guarded by
			//  a callstack-ref early-exit) and pushed to the +0x50 list
			//  with the textbox counter incremented afterwards; when
			//  clear, only the flag/textbox lookups and @722810 setups run.
			//  English is written out (its +0x10 field holds the formatted
			//  textbox name); French/German/Danish store their code
			//  literal ("fr"/"de"/"dk") there instead (observed stores),
			//  Italien/Spanish keep the formatted name like English.
			int textboxCounter = 0;
			auto findNodeByName = [&](const char* nodeName) -> Node*
			{
				int findArgs[2] = {0, (int)nodeName};
				static_cast<Node*>(scriptNode->GetScene())->FindNode_Impl(findArgs);
				return (Node*)(uintptr_t)findArgs[0];
			};
			auto formatTextboxName = [&](char* buffer, const size_t size)
			{
				std::snprintf(buffer, size, "Textbox%i", textboxCounter);
				lastTextboxName = buffer;
			};

			//  English entry (gate params +0x0C, @723FC8 / zero @7240F9).
			if (parameters[0x0C / sizeof(uint32_t)] != 0)
			{
				std::vector<uint32_t> entry(entryDwords, 0);
				entry[0] = (uint32_t)(uintptr_t)"English";
				entry[1] = 0;

				entry[2] = (uint32_t)(uintptr_t)findNodeByName("FlagEnglish");
				if (thread->HasCallStackRef())
					return;

				char textboxName[32] = {};
				formatTextboxName(textboxName, sizeof(textboxName));
				entry[4] = (uint32_t)(uintptr_t)_strdup(textboxName);
				entry[3] = (uint32_t)(uintptr_t)findNodeByName(textboxName);
				if (thread->HasCallStackRef())
					return;

				++textboxCounter;
				scriptNode->_86B4B0(0x11);
					languageEntries->push_back(entry);
			}
			else
			{
				Node* flagNode = findNodeByName("FlagEnglish");
				if (thread->HasCallStackRef())
					return;
				{
					Node* savedVmCallerNode = ScriptThread::CurrentScriptNode;
					ScriptThread::CurrentScriptNode = IntroCommonScriptNode;
					VmCall722810(thread, &flagNode);
					ScriptThread::CurrentScriptNode = savedVmCallerNode;
				}
				if (thread->HasCallStackRef())
					return;

				char textboxName[32] = {};
				formatTextboxName(textboxName, sizeof(textboxName));
				Node* textboxNode = findNodeByName(textboxName);
				if (thread->HasCallStackRef())
					return;
				{
					Node* savedVmCallerNode = ScriptThread::CurrentScriptNode;
					ScriptThread::CurrentScriptNode = IntroCommonScriptNode;
					VmCall722810(thread, &textboxNode);
					ScriptThread::CurrentScriptNode = savedVmCallerNode;
				}
				if (thread->HasCallStackRef())
					return;
			}

			//  Remaining languages (identical unrolled pattern, gates at
			//  params +0x10/+0x14/+0x18/+0x1C/+0x20, objdump observed):
			struct LanguageSpec { unsigned int gateByteOffset; const char* name; const char* flagName; int32_t index; const char* code; };
			const LanguageSpec languages[] = {
				{0x10, "French", "FlagFrench", 1, "fr"},
				{0x14, "Italien", "FlagItalian", 2, nullptr},
				{0x18, "German", "FlagGerman", 3, "de"},
				{0x1C, "Spanish", "FlagSpanish", 4, nullptr},
				{0x20, "Danish", "FlagDanish", 5, "dk"},
			};
			for (const LanguageSpec& lang : languages)
			{
				if (parameters[lang.gateByteOffset / sizeof(uint32_t)] != 0)
				{
					std::vector<uint32_t> entry(entryDwords, 0);
					entry[0] = (uint32_t)(uintptr_t)lang.name;
					entry[1] = (uint32_t)lang.index;

					entry[2] = (uint32_t)(uintptr_t)findNodeByName(lang.flagName);
					if (thread->HasCallStackRef())
						return;

					char textboxName[32] = {};
					formatTextboxName(textboxName, sizeof(textboxName));
					entry[3] = (uint32_t)(uintptr_t)findNodeByName(textboxName);
					if (thread->HasCallStackRef())
						return;

					entry[4] = (uint32_t)(uintptr_t)(lang.code ? lang.code : _strdup(textboxName));
					++textboxCounter;

					scriptNode->_86B4B0(0x11);
					languageEntries->push_back(entry);
				}
				else
				{
					Node* flagNode = findNodeByName(lang.flagName);
					if (thread->HasCallStackRef())
						return;
					{
						Node* savedVmCallerNode = ScriptThread::CurrentScriptNode;
						ScriptThread::CurrentScriptNode = IntroCommonScriptNode;
						VmCall722810(thread, &flagNode);
						ScriptThread::CurrentScriptNode = savedVmCallerNode;
					}
					if (thread->HasCallStackRef())
						return;

					char textboxName[32] = {};
					formatTextboxName(textboxName, sizeof(textboxName));
					Node* textboxNode = findNodeByName(textboxName);
					if (thread->HasCallStackRef())
						return;
					{
						Node* savedVmCallerNode = ScriptThread::CurrentScriptNode;
						ScriptThread::CurrentScriptNode = IntroCommonScriptNode;
						VmCall722810(thread, &textboxNode);
						ScriptThread::CurrentScriptNode = savedVmCallerNode;
					}
					if (thread->HasCallStackRef())
						return;
				}
			}

			//  Matching loop (@724DF2 head reaches back to ~724C00 in
			//  pseudocode): find the entry whose index field equals the
			//  system language id (params +0x48); default params +0x28 = 0
			//  when unmatched (native initialises it to -1 in the
			//  prologue, then resets to 0 here if no match).
			{
				const int32_t languageId = (int32_t)parameters[0x48 / sizeof(uint32_t)];
				int32_t matchedIndex = -1;
				const int count = listCount();
				std::vector<uint32_t> entry(entryDwords, 0);
				for (int i = 0; i < count; ++i)
				{
					getEntry(i, entry.data());
					if ((int32_t)entry[1] == languageId)
					{
						matchedIndex = i;
						break;
					}
				}
				parameters[0x28 / sizeof(uint32_t)] = (uint32_t)(matchedIndex >= 0 ? matchedIndex : 0);
			}

			//  Screen-size probe + float-init slice (@724C9A-724D6E,
			//  objdump observed; .rdata @9B6B4C=800.0, @9B6B44=600.0,
			//  @9BE2AC=0.07, @9B38F4=0.1), run after the matching loop
			//  above and before the per-entry setup loop below (native
			//  order). The @88C570 GetScene result feeds @88C7B0
			//  Node::GetScreenSize; native copies the returned Vector3f
			//  to stack locals (@esp+0x5C) that are never read again,
			//  and bails to the epilogue when the thread has gained a
			//  callstack ref, before any store below. Each store is
			//  preceded by its _86B4B0 notification (IntroCommon slots
			//  0/1, builder slots 0xD/0xE), with the IntroCommon value
			//  staged across the builder notification exactly as the
			//  native stack stores do.
			{
				Vector3f screenSize = {};
				static_cast<Node*>(scriptNode->GetScene())->GetScreenSize(screenSize);

				if (thread->HasCallStackRef())
					return;

				Node* introCommon = IntroCommonScriptNode;
				float* introCommonParams = (float*)introCommon->m_Parameters;

				introCommon->_86B4B0(0);
				introCommonParams[1] = 800.0f;

				introCommon->_86B4B0(1);
				introCommonParams[2] = 600.0f;

				const float introCommonHeight = introCommonParams[2];
				scriptNode->_86B4B0(0xD);
				((float*)parameters)[0x40 / sizeof(uint32_t)] = introCommonHeight * 0.07f;

				const float introCommonWidth = introCommonParams[1];
				scriptNode->_86B4B0(0xE);
				((float*)parameters)[0x44 / sizeof(uint32_t)] = introCommonWidth * 0.1f;
			}

			//  Pre-loop locals slice (@724D73-724DD1, objdump observed;
			//  .rdata @9BE2A0=0.35, @9B74EC=0.3, @9C6080=0.09), run
			//  immediately after the float-init slice above and before
			//  the per-entry loop head (@724DD6): esp+0x68 =
			//  IntroCommon[1]*0.35, esp+0x6C = IntroCommon[2]*0.3,
			//  esp+0x70 = IntroCommon[2]*0.09 (stored under the
			//  pending push $0x28 at @724DB8 as esp+0x74), then
			//  _86B4B0(0x28), params+0xAC=0, _86B4B0(0x11). The
			//  esp+0x68/+0x6C locals are consumed per entry below
			//  (flag SetPos @724E59/@724E6B, textbox SetPos addends
			//  @724EC7/@724EDF); the esp+0x70 local is only
			//  accumulated (+= esp+0x6C @724F5C-724F6C) and never
			//  observably read (FlagSelectionSprite below recomputes
			//  its own 0.35/0.3 products inline @724FE7-725084).
			//  Plain C++ locals match this builder's existing idiom
			//  (no GetStackSlotContents use in MenuBuilder_723E70).
			const float* preLoopIntroCommonParams = (const float*)IntroCommonScriptNode->m_Parameters;
			const float flagPosX = preLoopIntroCommonParams[1] * 0.35f;
			const float flagPosY = preLoopIntroCommonParams[2] * 0.3f;
			float posY09Accum = preLoopIntroCommonParams[2] * 0.09f;

			scriptNode->_86B4B0(0x28);
			parameters[0xAC / sizeof(uint32_t)] = 0;
			scriptNode->_86B4B0(0x11);

			//  Per-entry setup loop (@724DF2-724FA9, observed): flag sprite
			//  size from this script's float params (+0x44/+0x40), flag
			//  sprite pos from the pre-loop locals above
			//  (IntroCommon[1]*0.35 / IntroCommon[2]*0.3), textbox pos
			//  offset by IntroCommon[1]*0.12 + esp+0x68 /
			//  params[0x40]*0.2 + esp+0x6C, textbox text = entry name.
			//  Counter in params +0xAC (zeroed by the pre-loop slice
			//  above, incremented at the end of each entry).
			{
				const float* introCommonParams = (const float*)IntroCommonScriptNode->m_Parameters;
				const float posX = ((const float*)parameters)[0x44 / sizeof(uint32_t)];
				const float posY = ((const float*)parameters)[0x40 / sizeof(uint32_t)];
				const int count = listCount();
				std::vector<uint32_t> entry(entryDwords, 0);

				for (int i = 0; i < count; ++i)
				{
					getEntry(i, entry.data());
					Node* flagNode = (Node*)(uintptr_t)entry[2];
					Node* textboxNode = (Node*)(uintptr_t)entry[3];

					scriptNode->_86B4B0(0x11);
					if (flagNode)
						static_cast<Sprite*>(flagNode)->SetSpriteSize(Vector4f(posX, posY, 1.0f, 0.0f));

					scriptNode->_86B4B0(0x11);
					if (flagNode)
						flagNode->SetPos(Vector4f(flagPosX, flagPosY, 0.0f, 0.0f));

					scriptNode->_86B4B0(0x11);
					if (textboxNode)
						textboxNode->SetPos(Vector4f(introCommonParams[1] * 0.12f + flagPosX,
						                             posY * 0.2f + flagPosY, 0.0f, 0.0f));

					scriptNode->_86B4B0(0x11);
					scriptNode->_86B4B0(0x11);
					if (textboxNode)
						static_cast<TextBox*>(textboxNode)->SetText((const char*)(uintptr_t)entry[0]);

					//  Native esp+0x70 accumulator (@724F5C-724F6C:
					//  xmm0 = esp+0x70 + esp+0x6C, stored back before
					//  the _86B4B0(0x28) counter notification); never
					//  observably read again.
					posY09Accum += flagPosY;

					scriptNode->_86B4B0(0x28);
					parameters[0xAC / sizeof(uint32_t)] = (uint32_t)(i + 1);
					scriptNode->_86B4B0(0x11);
				}
			}
		}

		//  FlagSelectionSprite lookup/SetPos (objdump @724FA9-725084,
		//  observed; constants 0.3/0.35/1.0/10.0/5.0 from .rdata
		//  @9B74EC/@9BE2A0/@9B33EC/@9B3BA8/@9BBEC8): resolve
		//  "FlagSelectionSprite" into params +0x2C, size it via
		//  Sprite::SetSpriteSize {IntroCommon[1]*0.3, 1, params[0x40]+10, 0}
		//  and position it via SetPos {IntroCommon[1]*0.35-5,
		//  IntroCommon[2]*0.3-5, 0, 0}, with the native early-exit when
		//  the thread gains a callstack ref. Native runs this AFTER the
		//  language loop above (order now matches) and recomputes the
		//  0.3/0.35 products inline here (@724FE7-725084) rather than
		//  reusing the per-entry pre-loop locals; only the size z reads
		//  params+0x40 as set by the float-init slice ported above
		//  (@724CCE: IntroCommon[2]*0.07 / [1]*0.1, incl. the 800/600
		//  writes to IntroCommon).
		{
			int flagArgs[2] = {0, (int)"FlagSelectionSprite"};
			static_cast<Node*>(scriptNode->GetScene())->FindNode_Impl(flagArgs);

			scriptNode->_86B4B0(8);
			parameters[0x2C / sizeof(uint32_t)] = (uint32_t)flagArgs[0];

			if (!thread->HasCallStackRef())
			{
				const float* introCommonParams = (const float*)IntroCommonScriptNode->m_Parameters;
				Node* flagSprite = (Node*)flagArgs[0];

				const Vector4f spriteSize(introCommonParams[1] * 0.3f, 1.0f,
				                          ((const float*)parameters)[0x40 / sizeof(uint32_t)] + 10.0f, 0.0f);
				static_cast<Sprite*>(flagSprite)->SetSpriteSize(spriteSize);

				const Vector4f spritePos(introCommonParams[1] * 0.35f - 5.0f,
				                         introCommonParams[2] * 0.3f - 5.0f, 0.0f, 0.0f);
				flagSprite->SetPos(spritePos);
			}
			else
				return;
		}

		//  The four lookups after it are ported from objdump
		//  (@725089-725140, observed): each
		//  resolves a scene node into a parameter slot (with its
		//  _86B4B0(slot) notification first) and returns from the builder
		//  early when the thread has gained a callstack ref.
		auto findNodeStore = [&](const char* name, const uint32_t slotProperty,
		                         const unsigned int byteOffset) -> bool
		{
			int nodeArgs[2] = {0, (int)name};
			static_cast<Node*>(scriptNode->GetScene())->FindNode_Impl(nodeArgs);

			scriptNode->_86B4B0(slotProperty);
			parameters[byteOffset / sizeof(uint32_t)] = (uint32_t)nodeArgs[0];
			return thread->HasCallStackRef();
		};

		if (findNodeStore("LangArt", 9, 0x30))
			return;
		if (findNodeStore("LanguageTB", 10, 0x34))
			return;
		if (findNodeStore("Vinette1", 11, 0x38))
			return;
		if (findNodeStore("Vinette2", 12, 0x3C))
			return;

		//  Vignette sprite position/size setups (objdump @725161-725286,
		//  observed; constants 0.1/0.15/0.2/0.8 from .rdata): Vinette1 and
		//  Vinette2 each get SetPos then SetSpriteSize from the
		//  IntroCommon parameter floats.
		{
			const float* introCommonParams = (const float*)IntroCommonScriptNode->m_Parameters;
			Node* vinette1 = (Node*)parameters[0x38 / sizeof(uint32_t)];
			Node* vinette2 = (Node*)parameters[0x3C / sizeof(uint32_t)];

			vinette1->SetPos(Vector4f(introCommonParams[1] * 0.1f, introCommonParams[2] * 0.15f, 0.0f, 0.0f));
			static_cast<Sprite*>(vinette1)->SetSpriteSize(
				Vector4f(introCommonParams[1] * 0.1f, introCommonParams[2] * 0.2f, 0.0f, 0.0f));

			vinette2->SetPos(Vector4f(introCommonParams[1] * 0.8f, introCommonParams[2] * 0.15f, 0.0f, 0.0f));
			static_cast<Sprite*>(vinette2)->SetSpriteSize(
				Vector4f(introCommonParams[1] * 0.1f, introCommonParams[2] * 0.2f, 0.0f, 0.0f));
		}

		//  LanguageTB centring (objdump @72528B-72534A, observed): measure
		//  the LanguageTB sprite, then centre it horizontally:
		//  x = (IntroCommon[1] - size.x) * 0.5, y = IntroCommon[2] * 0.2.
		{
			const float* introCommonParams = (const float*)IntroCommonScriptNode->m_Parameters;
			Node* languageTB = (Node*)parameters[0x34 / sizeof(uint32_t)];

			Vector4f languageSize(introCommonParams[1], 0.0f, 0.0f, 0.0f);
			static_cast<Sprite*>(languageTB)->GetSpriteSize(languageSize);

			languageTB->SetPos(Vector4f((introCommonParams[1] - languageSize.x) * 0.5f,
			                            introCommonParams[2] * 0.2f, 0.0f, 0.0f));
		}

		//  Children-list fills and remaining lookups (objdump
		//  @72534F-725830, observed): LangArt children into the
		//  params +0x58 list, ControllerTB/TwoStickSetup lookups, the
		//  LoadScreen children into params +0x4C, MemoryCardNode and
		//  StringDB children into params +0x54, then IntroTextSlot /
		//  NoMemoryTB1-3 / Xbox_A/B/Continue/FreeBlocks lookups and five
		//  TriggerScript(0x48, 0xD3) calls on the NoMemory/Xbox nodes
		//  with IntroTextSlot as the argument. The list operations go
		//  through DataType::LoadScript("list(entity)") (the native
		//  [A3B8A8] global) with the repo PerformOperation params
		//  convention (pointers to values). The language-list loop
		//  (ported above, before FlagSelectionSprite) and the @722810
		//  calls in its gated-off branches (VmCall722810 implements the
		//  recovered disable body) are complete as call sites.
		{

			auto clearList = [&](const unsigned int listByteOffset)
			{
				void* listValue = (void*)(uintptr_t)parameters[listByteOffset / sizeof(uint32_t)];
				int* params3[1] = {(int*)&listValue};
				listEntityType->PerformOperation(3, params3);
			};
			auto pushBackChild = [&](Node* child, const unsigned int listByteOffset)
			{
				void* listValue = (void*)(uintptr_t)parameters[listByteOffset / sizeof(uint32_t)];
				int* params9[2] = {(int*)(intptr_t)child, (int*)&listValue};
				listEntityType->PerformOperation(9, params9);
			};
			auto fillChildren = [&](Node* parentNode, const unsigned int listByteOffset,
			                        const uint32_t notifySlot)
			{
				scriptNode->_86B4B0(notifySlot);
				clearList(listByteOffset);
				for (Node* child = parentNode->m_FirstChild; child; child = child->m_NextSibling)
				{
					scriptNode->_86B4B0(notifySlot);
					pushBackChild(child, listByteOffset);
				}
			};

			Node* langArt = (Node*)parameters[0x30 / sizeof(uint32_t)];
			fillChildren(langArt, 0x58, 0x13);

			if (findNodeStore("ControllerTB", 0x16, 0x64))
				return;
			if (findNodeStore("TwoStickSetup", 0x17, 0x68))
				return;

			{
				scriptNode->_86B4B0(0x10);
				clearList(0x4C);

				int loadArgs[2] = {0, (int)"LoadScreen"};
				static_cast<Node*>(scriptNode->GetScene())->FindNode_Impl(loadArgs);
				if (thread->HasCallStackRef())
					return;
				Node* loadScreenNode = (Node*)loadArgs[0];
				if (loadScreenNode && loadScreenNode->m_FirstChild)
				{
					for (Node* child = loadScreenNode->m_FirstChild; child; child = child->m_NextSibling)
					{
						scriptNode->_86B4B0(0x10);
						pushBackChild(child, 0x4C);
					}
				}
			}

			if (findNodeStore("MemoryCardNode", 0x1B, 0x78))
				return;

			{
				scriptNode->_86B4B0(0x12);
				clearList(0x54);

				int stringDbArgs[2] = {0, (int)"StringDB"};
				static_cast<Node*>(scriptNode->GetScene())->FindNode_Impl(stringDbArgs);
				if (thread->HasCallStackRef())
					return;
				Node* stringDbNode = (Node*)stringDbArgs[0];
				if (stringDbNode)
				{
					// Fragment insertion prepends siblings. Restore authored
					// order so language zero addresses StringDB_UK.
					std::vector<Node*> databases;
					for (Node* child = stringDbNode->m_FirstChild; child; child = child->m_NextSibling)
						databases.push_back(child);
					for (auto it = databases.rbegin(); it != databases.rend(); ++it)
					{
						Node* child = *it;
						scriptNode->_86B4B0(0x12);
						pushBackChild(child, 0x54);
					}
				}
			}

			if (findNodeStore("IntroTextSlot", 0x24, 0x9C))
				return;
			if (findNodeStore("NoMemoryTB1", 0x1D, 0x80))
				return;
			if (findNodeStore("NoMemoryTB2", 0x1E, 0x84))
				return;
			if (findNodeStore("NoMemoryTB3", 0x1F, 0x88))
				return;
			if (findNodeStore("Xbox_A", 0x20, 0x8C))
				return;
			if (findNodeStore("Xbox_B", 0x21, 0x90))
				return;
			if (findNodeStore("Xbox_Continue", 0x22, 0x94))
				return;
			if (findNodeStore("Xbox_FreeBlocks", 0x23, 0x98))
				return;

			{
				Node* introTextSlot = (Node*)parameters[0x9C / sizeof(uint32_t)];
				Node* targets[5] = {
					(Node*)parameters[0x80 / sizeof(uint32_t)],
					(Node*)parameters[0x84 / sizeof(uint32_t)],
					(Node*)parameters[0x88 / sizeof(uint32_t)],
					(Node*)parameters[0x94 / sizeof(uint32_t)],
					(Node*)parameters[0x98 / sizeof(uint32_t)],
				};
				for (Node* target : targets)
				{
					uint32_t triggerArg = (uint32_t)introTextSlot;
					target->TriggerScript(0x48, 0xD3, (const uint8_t*)&triggerArg);
					if (thread->HasCallStackRef())
						return;
				}
			}
		}

		//  Final lookup (@725830-72586F, objdump observed): resolve the
		//  last formatted Textbox name into params +0xA0 (slot 0x25),
		//  then set *outResult = 1 unless the thread gained a callstack
		//  ref. This is the builder epilogue (string cleanup + ret).
		if (findNodeStore(lastTextboxName.c_str(), 0x25, 0xA0))
			return;

		*outResult = 1;
	}

	//  Proc @0x723C30, ported from objdump (@723C30-723E34, observed):
	//  country-code matching loop over the params +0x50 language list.
	//  Case 0 adjusts the stack by 2, zeroes slot 1 and the +0xAC
	//  counter, then per entry: reads the current country code
	//  (@42E500), stores it into the entry's code field (String assign
	//  via the @5145F0-family vcall - observable effect only), and when
	//  the assigned string is non-empty records the entry index into
	//  params +0x5C and sets slot 1. After the loop, if no entry
	//  matched, defaults the country code to "uk" (@42E530 @9B3C14),
	//  then transitions to (@723C30, @7235F0) via @48CDF0 and waits on
	//  Pop(3). Other states pop the callstack (stack size -2). List
	//  entry reads/writes go through list(s_language) ops 10/11 (repo
	//  by-value model; native holds entry pointers).
	static void Handler_723C30(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		auto slotGet = [&](const int i) -> int
		{
			int* slot = thread->GetStackSlotContents((unsigned int)thread->GetCurrentStackElement()->m_LocalOffset + (unsigned int)i);
			return slot ? *slot : 0;
		};
		auto slotSet = [&](const int i, const int value)
		{
			int* slot = thread->GetStackSlotContents((unsigned int)thread->GetCurrentStackElement()->m_LocalOffset + (unsigned int)i);
			if (slot)
				*slot = value;
		};
		auto popDefault = [&]()
		{
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		const int state = (int)thread->GetCurrentStackElement()->m_Current;
		if (state == 3)
		{
			if (!thread->HasCallStackRef())
			{
				popDefault();
				return;
			}
			const int r3 = thread->PopFromStackAndSetCurrent(3);
			if (r3 == 1)
				return;
			popDefault();
			return;
		}
		if (state != 0)
		{
			popDefault();
			return;
		}

		thread->AdjustStackSize(2);
		slotSet(1, 0);

		node->_86B4B0(0x28);
		parameters[0xAC / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x11);

		//  Entries live in the builder's heap vector referenced from
		//  the params +0x50 slot (see MenuBuilder_723E70). Before the
		//  builder first runs, the slot still holds the fragment
		//  default (a small integer such as 2): native always has a
		//  valid, possibly empty, list object here, so a sub-heap-page
		//  value reads as the empty list instead of being dereferenced.
		auto* languageEntries = (std::vector<std::vector<uint32_t>>*)(uintptr_t)parameters[0x50 / sizeof(uint32_t)];
		if ((uintptr_t)languageEntries < 0x10000)
			languageEntries = nullptr;
		auto listCount = [&]() -> int
		{
			return languageEntries ? (int)languageEntries->size() : 0;
		};

		int32_t counter = 0;
		while (counter < listCount())
		{
			// The language ID indexes both CountryCodes and the StringDB list.
			// A non-null country string alone would select the last flag every time.
			const auto& entry = (*languageEntries)[counter];
			if (entry[1] == Script::LanguageStringsOffset)
			{
				node->_86B4B0(0x14);
				parameters[0x5C / sizeof(uint32_t)] = entry[1];
				slotSet(1, 1);
			}

			node->_86B4B0(0x28);
			++counter;
			parameters[0xAC / sizeof(uint32_t)] = (uint32_t)counter;
			node->_86B4B0(0x11);
		}

		if (slotGet(1) == 0)
			Script::SetCountryCode("uk");

		thread->StoreMethodInformation(&Handler_723C30, -1, &Handler_7235F0, node,
		                               Scriptbaked::GetGlobalScriptByName("IntroMain"));

		if (!thread->HasCallStackRef())
		{
			popDefault();
			return;
		}
		const int r3 = thread->PopFromStackAndSetCurrent(3);
		if (r3 == 1)
			return;
		popDefault();
	}

	//  State handler @0x725920 (objdump), paired with field_60 @723BB0:
	//  state 0 sets state=1 and PushToCallStack(@723C30 stub); states
	//  1/2 wait via PopFromStackAndSetCurrent(2) then PopFromCallstack;
	//  default pops the callstack.
	static void Handler_725920(ScriptThread* thread, void*)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->PushToCallStack(&Handler_723C30, 0, node,
			                        (void*)Scriptbaked::GetGlobalScriptByName("IntroMain"));
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			//  fallthrough to PopFromCallstack below

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Paired state handler for method 0x161 (@0x727210, objdump): runs
	//  the menu builder; if it reports a result, installs
	//  StoreMethodInformation(@723BB0, 0, @725920, CurrentScriptNode,
	//  IntroMain) via the @48CE10 wrapper (a2=0); always ends with
	//  DecreaseStateMessageCount.
	static void State_727210(ScriptThread* thread, void*)
	{
		int outResult = 0;
		MenuBuilder_723E70(thread, &outResult);

		if (outResult != 0)
		{
			thread->StoreMethodInformation(&Handler_723BB0, 0, &Handler_725920,
			                               ScriptThread::CurrentScriptNode,
			                               Scriptbaked::GetGlobalScriptByName("IntroMain"));
		}
		thread->DecreaseStateMessageCount();
	}

//  Paired state handler for method 0x1E7 (@0x7258A0, objdump): builds
	//  the String "UpdateSprite", runs MenuBuilder_723E70 when it is
	//  non-empty, stores the builder result into the current parameter
	//  slot (stack contents base + CurrentParameterOffset*4 in native
	//  layout; mapped onto the repo m_Stack model below), then
	//  DecreaseStateMessageCount. The native StringType vcall at +0x44
	//  (ParseOperationString in the repo vtable order) is called with a
	//  literal 1 as its first argument, which does not fit the repo
	//  signature - the gate it feeds (local string first dword != 0) is
	//  reproduced directly on the constructed string instead; the vcall
	//  itself is derived/omitted and flagged here.
	static void State_7258A0(ScriptThread* thread, void* args)
	{
		(void)args;
		String updateSprite;
		updateSprite.m_Str = (char*)"UpdateSprite";

		if (updateSprite.m_Str != nullptr)
		{
			int outResult = 0;
			MenuBuilder_723E70(thread, &outResult);

			if (ScriptThread::CurrentParameterOffset >= 0)
			{
				int* slot = thread->GetStackSlotContents((unsigned int)ScriptThread::CurrentParameterOffset);
				if (slot)
					*slot = outResult;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	// Read an authored entity from the intro's language or loading-screen list.
	static Node* IntroEntry(uint32_t list, int index)
	{
		if (!list || index < 0)
			return nullptr;
		Node* result = nullptr;
		int* args[] = { (int*)&result, &index, (int*)&list };
		DataType::LoadScript("list(entity)")->PerformOperation(10, args);
		return Node::IsLiveRegisteredNode(result) ? result : nullptr;
	}

	// Bind a title or loading label to the selected language's StringDB entry.
	static void BindIntroText(Node* target, uint32_t* params, int property)
	{
		if (!target || !EntityType::IsParentOf(tTextBox, target))
			return;
		Node* db = IntroEntry(params[0x54/4], params[0x5C/4]);
		if (!db || !db->m_ScriptEntity || !db->m_ScriptEntity->Script)
			return;
		int index = 0;
		db->m_ScriptEntity->Script->PollPropertyWord_869E80(db, property, &index);
		int slot = params[0x9C/4];
		auto* text = static_cast<TextBox*>(target);
		// Title and loading labels use top-left screen coordinates. A flipped
		// basis moves the pen to the opposite corner of the text box.
		text->SetOrient(Orientation{1.f, 0.f, 0.f, 0.f});
		text->SetTextSlot(&slot);
		text->SetTextSlotIndex(index);
	}

	//  Thread handler @0x726E80 (installed as the state half of the
	//  @725980/@726E80 and @7273E0/@726E80 transitions; AddLocal
	//  tEntity x1), ported from assembly (@726E80-7271DD, jump table
	//  @7271E0 = [726EB3, 726F36, 726F8D, 726FDC, 727056, 7270B4,
	//  727107, 72715F, 72715F, 7271B1, 7271B1]). Purpose: prepare
	//  the selected load screen after title confirmation - pick a
	//  random entry of the params+0x4C list (rand stored at
	//  params+0xAC), notify the InputCtrl node reached via property
	//  0x945 (TriggerScript 0x53/0xAB with {0, rand}), bind the
	//  LoadingTB label (TriggerScript 0x48/0xD3 with params+0x9C,
	//  then the property-0xF poll into SetTextSlotIndex plus enable
	//  via VmCall7227F0), trigger the screen node (0x46/0x120 with
	//  the label, then global 0x11E), wait one frame, then load the
	//  overdose scene and park asleep. Each step pop-waits on the
	//  callstack ref like the sibling handlers; the default pops
	//  the single local slot. Slot 0 holds the LoadingTB node.
	static void Handler_726E80(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		auto slotGet = [&](const int i) -> int
		{
			int* slot = thread->GetStackSlotContents((unsigned int)thread->GetCurrentStackElement()->m_LocalOffset + (unsigned int)i);
			return slot ? *slot : 0;
		};
		auto slotSet = [&](const int i, const int value)
		{
			int* slot = thread->GetStackSlotContents((unsigned int)thread->GetCurrentStackElement()->m_LocalOffset + (unsigned int)i);
			if (slot)
				*slot = value;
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
		auto findNodeByName = [&](const char* nodeName) -> Node*
		{
			int findArgs[2] = {0, (int)nodeName};
			static_cast<Node*>(node->GetScene())->FindNode_Impl(findArgs);
			return (Node*)(uintptr_t)findArgs[0];
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0: break;
		case 1: goto Case1;
		case 2: goto Case2;
		case 3: goto Case3;
		case 4: goto Case4;
		case 5: goto Case5;
		case 6: goto Case6;
		case 7:
		case 8: goto Case78;
		case 9:
		case 10:
		{
			const int r = popWait(10);
			if (r == 1) return;
		}
			popDefault();
			return;
		default:
			popDefault();
			return;
		}

		//  Case 0 body.
		{
		thread->AdjustStackSize(1);

		node->_86B4B0(0x10);
		int randomArgs[2] = {};
		int* countArgs[] = { &randomArgs[1], (int*)&parameters[0x4C / sizeof(uint32_t)] };
		DataType::LoadScript("list(entity)")->PerformOperation(5, countArgs);
		if (randomArgs[1] > 0)
			tBuiltin->Rand_integer(randomArgs);

		node->_86B4B0(0x28);
		parameters[0xAC / sizeof(uint32_t)] = (uint32_t)randomArgs[0];
		{
			int32_t currentCtrl = 0;
			Node* inputCtrl = (Node*)(uintptr_t)parameters[0xA8 / sizeof(uint32_t)];
			if (inputCtrl)
				inputCtrl->CallPropertySetter(0x945, &currentCtrl);
			uint32_t triggerArgs[2] = {0, (uint32_t)randomArgs[0]};
			if (Node* ctrlNode = (Node*)(uintptr_t)currentCtrl)
				ctrlNode->TriggerScript(0x53, 0xAB, (const uint8_t*)triggerArgs);
		}
		}

	Case1:
		{
			const int r1 = popWait(1);
			if (r1 == -1) { popDefault(); return; }
			if (r1 == 1) return;

			slotSet(0, (int)(uintptr_t)findNodeByName("LoadingTB"));
		}
		//  fallthrough to case 2

	Case2:
		{
			const int r2 = popWait(2);
			if (r2 == -1) { popDefault(); return; }
			if (r2 == 1) return;

			// Bind the slot and language index together after the next wait.
		}
		//  fallthrough to case 3

	Case3:
		{
			const int r3 = popWait(3);
			if (r3 == -1) { popDefault(); return; }
			if (r3 == 1) return;

			node->_86B4B0(0x12);
			Node* label = (Node*)(uintptr_t)slotGet(0);
			BindIntroText(label, parameters, 0xF);
			uint32_t labelValue = (uint32_t)(uintptr_t)label;
			{
				Node* savedVmCallerNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = IntroCommonScriptNode;
				VmCall7227F0(thread, &labelValue);
				ScriptThread::CurrentScriptNode = savedVmCallerNode;
			}
		}
		//  fallthrough to case 4

	Case4:
		{
			const int r4 = popWait(4);
			if (r4 == -1) { popDefault(); return; }
			if (r4 == 1) return;

			node->_86B4B0(0x10);
			Node* label = (Node*)(uintptr_t)slotGet(0);
			Node* screen = IntroEntry(parameters[0x4C / sizeof(uint32_t)],
			                          (int)parameters[0xAC / sizeof(uint32_t)]);
			// The native command takes an entity slot. The C++ setter takes
			// the node itself, and the port's command table has different ranks.
			if (screen && EntityType::IsParentOf(tLoadScreenNode, screen))
				static_cast<LoadScreenNode*>(screen)->SetRenderOnTopNode(label);
		}
		//  fallthrough to case 5

	Case5:
		{
			const int r5 = popWait(5);
			if (r5 == -1) { popDefault(); return; }
			if (r5 == 1) return;

			node->_86B4B0(0x10);
			Node* screen = IntroEntry(parameters[0x4C / sizeof(uint32_t)],
			                          (int)parameters[0xAC / sizeof(uint32_t)]);
			if (screen)
				screen->TriggerGlobalScript(0x11E, nullptr);
		}
		//  fallthrough to case 6

	Case6:
		{
			const int r6 = popWait(6);
			if (r6 == -1) { popDefault(); return; }
			if (r6 == 1) return;
		}
		thread->GetCurrentStackElement()->m_Current = 7;
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;

	Case78:
		{
			const int r78 = popWait(8);
			if (r78 == -1) { popDefault(); return; }
			if (r78 == 1) return;
		}
		{
			char* path = (char*)"/data/overdose_the_game/overdose.scene";
			tBuiltin->LoadScene(&path);
		}
		thread->GetCurrentStackElement()->m_Current = 9;
		thread->SetSleepTime(-1.0f, false);
		return;
	}

	//  Thread handler @0x7273E0 (ids 0x452/0x453), ported from observed
	//  pseudocode (FUN_007273e0, 6095 chars). Local slots go through
	//  GetStackSlotContents(m_LocalOffset + i) (repo m_Stack model; native
	//  is a flat contents array). The "%i" formatter @485E20 is a VM thunk
	//  - snprintf with the observed format is the derived replacement.
	//  @869E80 reads are reproduced as direct parameter reads (dword 19 /
	//  the SetTextSlotIndex argument slot) - derived, flagged here.
	//  Purpose: enable-node VM helper @7227F0 (jmp *[0x12B0910]).
	//  Native body @0x859500, recovered from a runtime memory dump
	//  like @722810 above: the .securom stub (push 0x13172AA;
	//  push 0x400DF4; push 0xCCDE0C; pushf; sub [esp+4],0x1573C;
	//  popf; ret; 0xCCDE0C-0x1573C is again the CB86D0 dispatcher)
	//  patches [0x12B0910] to 0x859500 on first call. The body
	//  loads *slot, returns when null, else tail-calls SetFlags
	//  (@500BE0) with flags & [0x12B160C] (0xFFE at runtime) -
	//  clearing the node's Disable flag, the mirror of @722810.
	//  The tail reaches SetFlags through an obfuscated register
	//  computation ([0x12AE2C8] - dword@[0x47B0BD] - 1 = 0x500BE0,
	//  verified arithmetic). The thread argument is unused.
	//  Called as (thread, &value) with CurrentScriptNode preset
	//  to IntroCommonScriptNode by callers; callers pass a copy
	//  and discard it - the effect is on the node, not the slot.
	static void VmCall7227F0(ScriptThread*, uint32_t* slot)
	{
		if (!slot)
			return;

		Node* target = (Node*)(uintptr_t)*slot;
		if (!target)
			return;

		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	static void Handler_7273E0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		int32_t local30 = 0;
		int32_t local34 = 0;
		int32_t local2c = 0;
		int32_t currentCtrl = 0;
		auto slotBase = [&]() -> int*
		{
			return thread->GetStackSlotContents((unsigned int)thread->GetCurrentStackElement()->m_LocalOffset);
		};
		auto slotGet = [&](const int i) -> int
		{
			int* slot = thread->GetStackSlotContents((unsigned int)thread->GetCurrentStackElement()->m_LocalOffset + (unsigned int)i);
			return slot ? *slot : 0;
		};
		auto slotSet = [&](const int i, const int value)
		{
			int* slot = thread->GetStackSlotContents((unsigned int)thread->GetCurrentStackElement()->m_LocalOffset + (unsigned int)i);
			if (slot)
				*slot = value;
		};
		auto popWait = [&](const int state) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			return thread->PopFromStackAndSetCurrent(state);
		};
		auto popDefault = [&]()
		{
			for (int k = 0; k < 4; ++k)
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
			goto Case2;

		case 3:
			goto Case3;

		case 4:
			goto Case4;

		case 5:
			goto Case5;

		case 6:
			goto Case6;

		case 7:
		case 8:
		{
			if (!thread->HasCallStackRef())
			{
				popDefault();
				return;
			}
			const int r = thread->PopFromStackAndSetCurrent(8);
			if (r == 1)
				return;
			popDefault();
			return;
		}

		case 9:
		{
			const int r = popWait(9);
			if (r == -1) { popDefault(); return; }
			if (r == 1) return;
			popDefault();
			return;
		}

		case 10:
		{
			const int r = popWait(10);
			if (r == -1) { popDefault(); return; }
			if (r == 1) return;
			popDefault();
			return;
		}

		default:
			for (int k = 0; k < 4; ++k)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		//  Case 0 body.
		thread->AdjustStackSize(4);

		node->CallPropertySetter(0x945, &currentCtrl);
		local34 = (int32_t)parameters[0x9C / sizeof(uint32_t)];

		node->_86B4B0(0x12);
		local34 = (int32_t)parameters[0x13 * sizeof(uint32_t) / sizeof(uint32_t)];

		{
			uint32_t triggerArg = (uint32_t)currentCtrl;
			node->TriggerScript(0x52, 0xAA, (const uint8_t*)&triggerArg);
		}

	Case1:
		{
			const int r1 = popWait(1);
			if (r1 == -1) { popDefault(); return; }
			if (r1 == 1) return;

			int32_t currentCtrl2 = 0;
			node->CallPropertySetter(0x945, &currentCtrl2);
			int32_t one = 1;
			node->TriggerScript(0x53, 0xAB, (const uint8_t*)&one);
		}

	Case2:
		{
			const int r2 = popWait(2);
			if (r2 == -1) { popDefault(); return; }
			if (r2 == 1) return;

			slotSet(0, 8);
			local30 = 8;
			node->TriggerScript(0x51, 0x113, (const uint8_t*)&local30);

			if ((local30 < 0xF0000) || (parameters[0x24 / sizeof(uint32_t)] != 0))
			{
				slotSet(1, 1);
				node->_86B4B0(0x28);
				parameters[0xAC / sizeof(uint32_t)] = 1;

				int32_t counter = 1;
				while (counter < 0xB)
				{
					slotSet(2, 0x3C0);

					uint32_t triggerValues[3] = {(uint32_t)counter, 0, 0};
					node->TriggerScript(0x4A, 0x10C, (const uint8_t*)triggerValues);
					if (triggerValues[0] != 0)
						slotSet(2, slotGet(2) - 0x1E0);

					uint32_t triggerValues2[4] = {0, 0, 0, 0};
					node->TriggerScript(0x4A, 0x10C, (const uint8_t*)triggerValues2);
					if (triggerValues2[0] != 0)
						slotSet(2, slotGet(2) - 0x1E0);

					uint32_t triggerValues3[2] = {0, 0xB};
					node->TriggerScript(0x4A, 0x10C, (const uint8_t*)triggerValues3);
					if (triggerValues3[1] != 0)
						slotSet(2, slotGet(2) - 0x50);

					local2c = slotGet(0);
					node->TriggerScript(0x51, 0x113, (const uint8_t*)&local2c);

					if ((slotGet(2) * 0x400 < local30) && (parameters[0x24 / sizeof(uint32_t)] == 0))
					{
						slotSet(1, 1);
						break;
					}

					node->_86B4B0(0x28);
					++counter;
					parameters[0xAC / sizeof(uint32_t)] = (uint32_t)counter;
					node->_86B4B0(0x11);
				}
			}
			else
			{
				thread->StoreMethodInformation(&Handler_7273E0, -1, &Handler_726E80,
				                               (Node*)(uintptr_t)currentCtrl,
				                               Scriptbaked::GetGlobalScriptByName("IntroMain"));
				goto Case10Path;
			}
		}

		if (slotGet(1) == 1)
		{
	Case3:
			{
				const int r3 = popWait(3);
				if (r3 == -1) { popDefault(); return; }
				if (r3 == 1) return;

				int32_t local2c = slotGet(0);
				node->TriggerScript(0x51, 0x113, (const uint8_t*)&local2c);
				slotSet(3, (int)(((float)(0xF0000 - local2c) + 0.5f) * 6.1035156e-05f));
			}

	Case4:
			{
				const int r4 = popWait(4);
				if (r4 == -1) { popDefault(); return; }
				if (r4 == 1) return;

				local34 = 0;
				char formatted[32] = {};
				std::snprintf(formatted, sizeof(formatted), "%i", slotGet(3));
				local30 = (int32_t)(uintptr_t)formatted;
				node->TriggerScript(0x46, 0xD1, (const uint8_t*)&local34);
			}

	Case5:
			{
				const int r5 = popWait(5);
				if (r5 == -1) { popDefault(); return; }
				if (r5 == 1) return;

				node->_86B4B0(0x12);
				const int32_t textSlotIndex = (int32_t)parameters[10];
				static_cast<TextBox*>(node)->SetTextSlotIndex(textSlotIndex);

				uint32_t localValue = parameters[0x80 / sizeof(uint32_t)];
				{
					Node* savedVmCallerNode = ScriptThread::CurrentScriptNode;
					ScriptThread::CurrentScriptNode = IntroCommonScriptNode;
					VmCall7227F0(thread, &localValue);
					ScriptThread::CurrentScriptNode = savedVmCallerNode;
				}
			}

	Case6:
			{
				const int r6 = popWait(6);
				if (r6 == -1) { popDefault(); return; }
				if (r6 == 1) return;
			}
			thread->GetCurrentStackElement()->m_Current = 7;
			thread->SetSleepTime(-1.0f, false);
			return;
		}

	Case10Path:
		{
			const int r10 = popWait(10);
			if (r10 == 1)
				return;
		}
		popDefault();
	}

	//  Paired state handler for method 0x452 (@0x727930, objdump): VM
	//  setups on the NoMemory/Xbox nodes (params +0x80..+0x98), then
	//  session_no_autosave=1 and transition to (@7273E0, @726E80).
	static void State_727930(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		const unsigned int setupSlots[] = {0x80, 0x84, 0x88, 0x8C, 0x90, 0x94, 0x98};
		for (unsigned int slotByteOffset : setupSlots)
		{
			uint32_t localValue = parameters[slotByteOffset / sizeof(uint32_t)];
			{
				Node* savedVmCallerNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = IntroCommonScriptNode;
				VmCall722810(thread, (Node**)&localValue);
				ScriptThread::CurrentScriptNode = savedVmCallerNode;
			}
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		{
			int sessionArgs[2] = {(int)(uintptr_t)"session_no_autosave", 1};
			tBuiltin->SetSessionVariableTruth(sessionArgs);
		}

		thread->StoreMethodInformation(&Handler_7273E0, -1, &Handler_726E80, node,
		                               Scriptbaked::GetGlobalScriptByName("IntroMain"));
		thread->DecreaseStateMessageCount();
	}

	//  Paired state handler for method 0x453 (@0x723E40, objdump):
	//  tBuiltin StartCleanupDashboard with a 60-valued local, then
	//  DecreaseStateMessageCount. The @4853E0 argument packing is
	//  derived from the call site (this=tBuiltin, arg=&{60}).
	static void State_723E40(ScriptThread* thread, void*)
	{
		int cleanupArg = 0x3C;
		tBuiltin->StartCleanupDashboard(&cleanupArg);
		thread->DecreaseStateMessageCount();
	}

//  Thread handler @0x725980 (method 0x451 third registration), ported
	//  from observed pseudocode (FUN_00725980, 14230 chars). Start-screen
	//  setup: resolves StartScreen/StartScreenSound/StartScreenTB_BG/
	//  StartLicenseTB(_BG) into local slots 1-3, triggers 0x48/0xD3 on
	//  IntroTextSlot, sets text slot indexes, enables each textbox
	//  and the StartScreen via VmCall7227F0, then a fade timer in
	//  params +0x74 stepping by Scene::TimePassed (@A3DCC4)
	//  controlling property 0x28 opacity ramps (0.06/frame toward
	//  1.0 or 0.2, flipping params +0xA4). The two string calls in
	//  case 2 (thunk_1319a40/thunk_1312880) remain omitted - see the
	//  case 2 comment for their recovered identities;
	//  _869E80 reads are direct parameter reads (derived, same as
	//  @7273E0). Slot access via GetStackSlotContents (repo model).
	static void Handler_725980(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		float* parametersF = (float*)parameters;

		auto slotGet = [&](const int i) -> int
		{
			int* slot = thread->GetStackSlotContents((unsigned int)thread->GetCurrentStackElement()->m_LocalOffset + (unsigned int)i);
			return slot ? *slot : 0;
		};
		auto slotSet = [&](const int i, const int value)
		{
			int* slot = thread->GetStackSlotContents((unsigned int)thread->GetCurrentStackElement()->m_LocalOffset + (unsigned int)i);
			if (slot)
				*slot = value;
		};
		auto slotGetF = [&](const int i) -> float
		{
			//  Bit-reinterpret the slot's int value as float (mirror
			//  of slotSetF). The previous form dereferenced the value
			//  as an address (SEGV at FadeCheck in trace47).
			const int bits = slotGet(i);
			return *(const float*)&bits;
		};
		auto slotSetF = [&](const int i, const float value)
		{
			slotSet(i, (int)*(const int*)&value);
		};
		auto findNodeByName = [&](const char* nodeName) -> Node*
		{
			int findArgs[2] = {0, (int)nodeName};
			static_cast<Node*>(node->GetScene())->FindNode_Impl(findArgs);
			return (Node*)(uintptr_t)findArgs[0];
		};
		auto popWait = [&](const int state) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			return thread->PopFromStackAndSetCurrent(state);
		};
		auto popDefault = [&]()
		{
			for (int k = 0; k < 7; ++k)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0: break;
		case 1: goto Case1;
		case 2: goto Case2;
		case 3: goto Case3;
		case 4: goto Case4;
		case 5: goto Case5;
		case 6: goto Case6;
		case 7: goto Case7;
		case 8: goto Case8;
		case 9: goto Case9;
		case 10: goto Case10;
		case 0xB: goto CaseB;
		case 0xC: goto CaseC;
		case 0xD: goto CaseD;
		case 0xE: goto CaseE;
		case 0xF: goto CaseF;
		case 0x10:
		case 0x11:
		{
			const int r = popWait(0x11);
			if (r == -1) { popDefault(); return; }
			if (r == 1) return;
			slotSetF(6, slotGetF(6) - Scene::TimePassed);
			goto FadeCheck;
		}
		case 0x12: goto Case12;
		case 0x13:
		case 0x14:
		{
			const int r = popWait(0x14);
			if (r == -1) { popDefault(); return; }
			if (r == 1) return;
		}
			goto FadeLogic;
		default:
			for (int k = 0; k < 7; ++k)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		//  Case 0 body.
		thread->AdjustStackSize(7);
		slotSet(5, 0);

		parameters[0x6C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)findNodeByName("StartScreen");

	Case1:
		{
			const int r1 = popWait(1);
			if (r1 == -1) { popDefault(); return; }
			if (r1 == 1) return;

			Node* soundNode = findNodeByName("StartScreenSound");
			parameters[0x70 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)soundNode;
		}
		//  fallthrough to case 2

	Case2:
		{
			const int r2 = popWait(2);
			if (r2 == -1) { popDefault(); return; }
			if (r2 == 1) return;

			//  Native @725A8B builds the local string slot 5 here:
			//  thiscall @6D8220 (thunk_1319a40, slot [0x12B0264]
			//  runtime-patched to the .securom island @0x12CC1E0)
			//  on the StartScreenSound node (params+0x70), storing
			//  a word derived from [node+0x78] into a stack string
			//  buffer; then tSTRING @5145F0 (thunk_1312880, slot
			//  [0x12AFA4C] -> @0x4426F0, tail @488290 alloc-copy)
			//  copies that string in place, the old slot word is
			//  freed (@4014B0) and replaced, and a tail thunk
			//  ([0x12AE9AC] -> @725AC8) runs the streamed-sound
			//  volume setup (@4850B0/@485130/@4850F0). Slot 5 is
			//  never read again in this handler and the fade tail
			//  drives sound volume, so the string build stays
			//  omitted (cosmetic) and the node word is kept in
			//  slot 5 as a placeholder. Native falls through to
			//  case 3 (@725B31); returning here left m_Current at
			//  0 and spun the case 0 body (trace46: 257k hits).
			slotSet(5, (int)(uintptr_t)(Node*)(uintptr_t)parameters[0x70 / sizeof(uint32_t)]);
		}
		//  fallthrough to case 3

	Case3:
		{
			const int r3 = popWait(3);
			if (r3 == -1) { popDefault(); return; }
			if (r3 == 1) return;

			slotSet(0, (int)(uintptr_t)findNodeByName("StartScreenTB"));
			slotSet(1, (int)(uintptr_t)findNodeByName("StartScreenTB_BG"));
		}
		//  fallthrough to case 4

	Case4:
		{
			const int r4 = popWait(4);
			if (r4 == -1) { popDefault(); return; }
			if (r4 == 1) return;

			slotSet(2, (int)(uintptr_t)findNodeByName("StartLicenseTB"));
		}
		//  fallthrough to case 5

	Case5:
		{
			const int r5 = popWait(5);
			if (r5 == -1) { popDefault(); return; }
			if (r5 == 1) return;

			slotSet(3, (int)(uintptr_t)findNodeByName("StartLicenseTB_BG"));
		}
		//  fallthrough to case 6

	Case6:
	Case7:
	Case8:
	Case9:
	Case10:
		{
			const int r10 = popWait(10);
			if (r10 == -1) { popDefault(); return; }
			if (r10 == 1) return;

			// @725C80..725EA4 binds the four TextBoxes, in local-slot order.
			// (Enabling happens per label in cases B-F below via
			// VmCall7227F0; native has no direct SetFlags call here.)
			for (int i = 0; i < 4; ++i)
			{
				Node* label = (Node*)(uintptr_t)slotGet(i);
				BindIntroText(label, parameters, i < 2 ? 8 : 0x14);
			}

			uint32_t slot2Value = (uint32_t)slotGet(2);
			{
				Node* savedVmCallerNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = IntroCommonScriptNode;
				VmCall7227F0(thread, &slot2Value);
				ScriptThread::CurrentScriptNode = savedVmCallerNode;
			}
		}
		//  fallthrough to case B

	CaseB:
		{
			const int rB = popWait(0xB);
			if (rB == -1) { popDefault(); return; }
			if (rB == 1) return;

			uint32_t slot3Value = (uint32_t)slotGet(3);
			{
				Node* savedVmCallerNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = IntroCommonScriptNode;
				VmCall7227F0(thread, &slot3Value);
				ScriptThread::CurrentScriptNode = savedVmCallerNode;
			}
		}
		//  fallthrough to case C

	CaseC:
		{
			const int rC = popWait(0xC);
			if (rC == -1) { popDefault(); return; }
			if (rC == 1) return;

			uint32_t slot0Value = (uint32_t)slotGet(0);
			{
				Node* savedVmCallerNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = IntroCommonScriptNode;
				VmCall7227F0(thread, &slot0Value);
				ScriptThread::CurrentScriptNode = savedVmCallerNode;
			}
		}
		//  fallthrough to case D

	CaseD:
		{
			const int rD = popWait(0xD);
			if (rD == -1) { popDefault(); return; }
			if (rD == 1) return;

			uint32_t slot1Value = (uint32_t)slotGet(1);
			{
				Node* savedVmCallerNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = IntroCommonScriptNode;
				VmCall7227F0(thread, &slot1Value);
				ScriptThread::CurrentScriptNode = savedVmCallerNode;
			}
		}
		//  fallthrough to case E

	CaseE:
		{
			const int rE = popWait(0xE);
			if (rE == -1) { popDefault(); return; }
			if (rE == 1) return;

			//  Native @725FC7/@725FE3 sets property 0x28 (opacity) to 1.0 on
			//  local slot 0 (StartScreenTB) and slot 1 (StartScreenTB_BG),
			//  the "press enter" text and its backing.
			float one = 1.0f;
			Node* const pressText = (Node*)(uintptr_t)slotGet(0);
			Node* const pressTextBg = (Node*)(uintptr_t)slotGet(1);
			if (pressText) pressText->CallPropertySetter(0x28, &one);
			if (pressTextBg) pressTextBg->CallPropertySetter(0x28, &one);

			uint32_t startScreen = parameters[0x6C / sizeof(uint32_t)];
			// Display the title artwork upright at its authored screen position.
			Node* artwork = (Node*)(uintptr_t)startScreen;
			if (artwork && EntityType::IsParentOf(tSprite, artwork))
				artwork->SetOrient(Orientation{1.f, 0.f, 0.f, 0.f});
			parameters[0xA4 / sizeof(uint32_t)] = 0;
			{
				Node* savedVmCallerNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = IntroCommonScriptNode;
				VmCall7227F0(thread, &startScreen);
				ScriptThread::CurrentScriptNode = savedVmCallerNode;
			}
		}
		//  fallthrough to case F

	CaseF:
		{
			const int rF = popWait(0xF);
			if (rF == -1) { popDefault(); return; }
			if (rF == 1) return;

			parametersF[0x74 / sizeof(uint32_t)] = 90.0f;
		}

	FadeTick:
		node->_86B4B0(0x1A);
		parametersF[0x74 / sizeof(uint32_t)] -= Scene::TimePassed;
		if (parametersF[0x74 / sizeof(uint32_t)] > 0.0f)
			goto SetState13;

		slotSetF(6, 1.0f);
		slotSetF(6, 1.0f - Scene::TimePassed);

	FadeCheck:
		if (slotGetF(6) > 0.0f)
		{
			//  Native @72635C: SetVolumePitchGlobalStreamedSound
			//  (@485130, tBuiltin) with (fadeValue, 1.0f) each frame
			//  while the sound fade-in tail runs, then state 0x10.
			SoundSlot::SetVolumePitchGlobalStreamedSound(slotGetF(6), 1.0f);
			thread->GetCurrentStackElement()->m_Current = 0x10;
			goto FrameWait;
		}

		//  Native @7262E5: StopGlobalStreamedSound (@485110) then
		//  DeallocateGlobalStreamedSound (@4850E0), then re-register
		//  this handler pair via StoreMethodInformation (@726318).
		//  (An earlier port comment mislabeled the stop call as an
		//  input-poll/scene-load VM thunk; the disassembly shows the
		//  sound calls only - no input poll or scene load here.)
		SoundSlot::StopGlobalStreamedSound();
		SoundSlot::DeallocateGlobalStreamedSound();

		thread->StoreMethodInformation(&Handler_725980, -1, nullptr, node,
		                               Scriptbaked::GetGlobalScriptByName("IntroMain"));

	Case12:
		{
			const int r12 = popWait(0x12);
			if (r12 == -1) { popDefault(); return; }
			if (r12 == 1) return;
		}

	SetState13:
		thread->GetCurrentStackElement()->m_Current = 0x13;

	FrameWait:
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;

	FadeLogic:
		{
			//  Native @7260CC..@72628A: pulse property 0x28 (opacity) on local
			//  slot 0 (StartScreenTB, the "press enter" text) and slot 1
			//  (StartScreenTB_BG), 0.06 per frame between 0.2 and 1.0. Reads
			//  go through the property getter (@86A6A0), writes through the
			//  setter (@86A6C0); params+0xA4 selects the direction.
			Node* const pressText = (Node*)(uintptr_t)slotGet(0);
			Node* const pressTextBg = (Node*)(uintptr_t)slotGet(1);
			auto getOpacity = [](Node* target) -> float {
				float value = 0.0f;
				if (target)
					target->GetScriptEntityPropertyValue(0x28, (uint8_t*)&value);
				return value;
			};
			auto setOpacity = [](Node* target, const float value) {
				if (target)
					target->CallPropertySetter(0x28, &value);
			};
			if (parameters[0xA4 / sizeof(uint32_t)] == 1)
			{
				float value = getOpacity(pressText);
				if (value > 0.94f)
				{
					setOpacity(pressText, 1.0f);
					setOpacity(pressTextBg, 1.0f);
				}
				else
				{
					setOpacity(pressText, getOpacity(pressText) + 0.06f);
					setOpacity(pressTextBg, getOpacity(pressTextBg) + 0.06f);
				}
				if (getOpacity(pressText) == 1.0f)
				{
					node->_86B4B0(0x26);
					parameters[0xA4 / sizeof(uint32_t)] = 0;
				}
			}
			else
			{
				float value = getOpacity(pressText);
				if (value < 0.26f)
				{
					setOpacity(pressText, 0.2f);
					setOpacity(pressTextBg, 0.2f);
				}
				else
				{
					setOpacity(pressText, getOpacity(pressText) - 0.06f);
					setOpacity(pressTextBg, getOpacity(pressTextBg) - 0.06f);
				}
				if (getOpacity(pressText) <= 0.21f)
				{
					node->_86B4B0(0x26);
					parameters[0xA4 / sizeof(uint32_t)] = 1;
				}
			}
		}
		goto FadeTick;
	}

//  Paired state handler for method 0x451 (@0x727290, objdump/REA
	//  pseudocode + assembly): resolves "StartScreenClick" into
	//  local slot 4 (parameter base +4), triggers
	//  TriggerScript(0x45,0x7C) on it gated on no callstack ref,
	//  then disables slot 0 (StartScreenTB), the params+0x6C
	//  StartScreen node, slot 2 (StartLicenseTB) and slot 3
	//  (StartLicenseTB_BG) via VmCall722810 under
	//  IntroCommonScriptNode - each gated on no callstack ref -
	//  then transitions to (@725980, @726E80) at @7273B5 and runs
	//  DecreaseStateMessageCount. (Slot 1 is deliberately not
	//  disabled; VmCall722810's null guard covers empty slots.)
	static void State_727290(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* click = static_cast<Node*>(node->GetScene())->FindNode("StartScreenClick");
		thread->CurrentLocalSlot(4) = (int)(uintptr_t)click;

		auto disableNode = [&](Node* target)
		{
			if (thread->HasCallStackRef())
				return;
			uint32_t slotValue = (uint32_t)(uintptr_t)target;
			Node* savedVmCallerNode = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = IntroCommonScriptNode;
			VmCall722810(thread, (Node**)&slotValue);
			ScriptThread::CurrentScriptNode = savedVmCallerNode;
		};

		if (!thread->HasCallStackRef() && click)
			click->TriggerScript(0x45, 0x7C, nullptr);
		disableNode((Node*)(uintptr_t)thread->CurrentLocalSlot(0));
		disableNode((Node*)(uintptr_t)parameters[0x6C / sizeof(uint32_t)]);
		disableNode((Node*)(uintptr_t)thread->CurrentLocalSlot(2));
		disableNode((Node*)(uintptr_t)thread->CurrentLocalSlot(3));

		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_725980, -1, &Handler_726E80, node,
			                               Scriptbaked::GetGlobalScriptByName("IntroMain"));
		thread->DecreaseStateMessageCount();
	}

//  Thread handler @0x726440 (method 0x452 second registration),
	//  ported from observed pseudocode (FUN_00726440, 9546 chars).
	//  Region/textbox setup loop gated on TriggerScript(0x44,0x106) /
	//  (0x4E,0x110) results, node enable/disable setups via
	//  VmCall722810/VmCall7227F0 (documented at their definitions),
	//  textbox slot writes
	//  from params dwords 0/1/2 (derived _869E80 reads), and the
	//  0x51/0x113 timing checks. Pop waits follow the standard
	//  -1 -> default / 1 -> return pattern; default pops 1 stack slot
	//  (AdjustStackSize(1) in case 0).
	static void Handler_726440(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		auto slotGet = [&](const int i) -> int
		{
			int* slot = thread->GetStackSlotContents((unsigned int)thread->GetCurrentStackElement()->m_LocalOffset + (unsigned int)i);
			return slot ? *slot : 0;
		};
		auto slotSet = [&](const int i, const int value)
		{
			int* slot = thread->GetStackSlotContents((unsigned int)thread->GetCurrentStackElement()->m_LocalOffset + (unsigned int)i);
			if (slot)
				*slot = value;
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
		auto vmSetup = [&](const unsigned int paramByteOffset)
		{
			uint32_t localValue = parameters[paramByteOffset / sizeof(uint32_t)];
			{
				Node* savedVmCallerNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = IntroCommonScriptNode;
				VmCall722810(thread, (Node**)&localValue);
				ScriptThread::CurrentScriptNode = savedVmCallerNode;
			}
		};
		auto vmSetup27290 = [&](const unsigned int paramByteOffset)
		{
			uint32_t localValue = parameters[paramByteOffset / sizeof(uint32_t)];
			{
				Node* savedVmCallerNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = IntroCommonScriptNode;
				VmCall7227F0(thread, &localValue);
				ScriptThread::CurrentScriptNode = savedVmCallerNode;
			}
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0: break;
		case 1: goto Case1;
		case 2: goto Case2;
		case 3: goto Case3;
		case 4:
		case 5: goto Case45;
		case 6: goto Case6;
		case 7: goto Case7;
		case 8: goto Case8;
		case 9: goto Case9;
		case 10: goto Case10;
		case 0xB: goto CaseB;
		case 0xC: goto CaseC;
		case 0xD: goto CaseD;
		case 0xE: goto CaseE;
		case 0xF:
		case 0x10:
		{
			const int r = popWait(0x10);
			if (r == -1) { popDefault(); return; }
			if (r == 1) return;
		}
			goto Lab26C17;
		case 0x11: goto Case11;
		case 0x12: goto Case12;
		case 0x13: goto Case13;
		case 0x14: goto Case14;
		case 0x15:
		case 0x16:
		{
			const int r = popWait(0x16);
			if (r == -1) { popDefault(); return; }
			if (r == 1) return;
		}
			goto Lab26CB8;
		default:
			popDefault();
			return;
		}

		//  Case 0 body.
		thread->AdjustStackSize(1);
		{
			//  tBuiltin GetRegion (@485620, jmp *[0x12AF518]): native
			//  call site @72647A passes (this=[0xA3B578], &local20);
			//  the .securom stub's runtime body @0x412AB0 tail-calls
			//  AssetManager::GetRegion (@875440) on [0xA3D7C4], so
			//  the result selects the 0x15/0x12 parameter read below.
			int32_t local20 = 0;
			tBuiltin->GetRegion(&local20);
			int32_t currentCtrl = 0;
			node->CallPropertySetter(0x945, &currentCtrl);
			int32_t localValue = (int32_t)parameters[0x9C / sizeof(uint32_t)];

			node->_86B4B0(0x12);
			localValue = (int32_t)parameters[local20 != 0 ? 0x15 : 0x12];
			uint32_t triggerArgs[2] = {(uint32_t)currentCtrl, (uint32_t)localValue};
			node->TriggerScript(0x52, 0xAA, (const uint8_t*)triggerArgs);
		}

	Case1:
		{
			const int r1 = popWait(1);
			if (r1 == -1) { popDefault(); return; }
			if (r1 == 1) return;
		}
		goto Lab265AE;

	Case2:
		{
			const int r2 = popWait(2);
			if (r2 == -1) { popDefault(); return; }
			if (r2 == 1) return;
		}
		goto Lab265AE;

	Lab265AE:
		{
			int32_t currentCtrl = 0;
			node->CallPropertySetter(0x945, &currentCtrl);
			int32_t one = 1;
			node->TriggerScript(0x53, 0xAB, (const uint8_t*)&one);
		}

	Case3:
		{
			const int r3 = popWait(3);
			if (r3 == -1) { popDefault(); return; }
			if (r3 == 1) return;
		}
		thread->GetCurrentStackElement()->m_Current = 4;
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;

	Case45:
		{
			const int r5 = popWait(5);
			if (r5 == -1) { popDefault(); return; }
			if (r5 == 1) return;

			uint32_t outValues[3] = {0, 0, 0};
			node->TriggerScript(0x44, 0x106, (const uint8_t*)outValues);
			if (outValues[0] != 0)
			{
				slotSet(0, 1);
				uint32_t outValues2[3] = {0, 0, 0};
				node->TriggerScript(0x4E, 0x110, (const uint8_t*)outValues2);
				if (outValues2[0] != 0)
					goto Case6;
				goto Lab266D8Tail;
			}

			node->_86B4B0(0x12);
			static_cast<TextBox*>(node)->SetTextSlotIndex((int)parameters[0]);
			node->_86B4B0(0x12);
			static_cast<TextBox*>(node)->SetTextSlotIndex((int)parameters[1]);
			node->_86B4B0(0x12);
			static_cast<TextBox*>(node)->SetTextSlotIndex((int)parameters[2]);

			vmSetup27290(0x80);
			goto Case11;
		}

	Case6:
		{
			const int r6 = popWait(6);
			if (r6 == -1) { popDefault(); return; }
			if (r6 == 1) return;

			uint32_t outValues[3] = {0, 0, 0};
			node->TriggerScript(0x51, 0x113, (const uint8_t*)outValues);

			if (!((int32_t)parameters[0x7C / sizeof(uint32_t)] * 0x400 < (int32_t)outValues[2] &&
			      parameters[0x24 / sizeof(uint32_t)] == 0))
			{
				node->_86B4B0(0x28);
				parameters[0xAC / sizeof(uint32_t)] = 0;
				int32_t counter = 0;
				do
				{
					uint32_t triggerOut = 0;
					uint32_t triggerArgs[2] = {(uint32_t)counter, 0};
					node->TriggerScript(0x4A, 0x10C, (const uint8_t*)triggerArgs);
					triggerOut = triggerArgs[0];
					if (triggerOut != 0)
						goto Lab266D8Check;
					node->_86B4B0(0x28);
					parameters[0xAC / sizeof(uint32_t)] = (uint32_t)(counter + 1);
					counter = (int32_t)parameters[0xAC / sizeof(uint32_t)];
				} while (counter < 0xC);
			}

		Lab266D8Check:
			slotSet(0, 0);
		}
	Lab266D8Tail:
		slotSet(0, 0);
		if (slotGet(0) != 0)
		{
			node->_86B4B0(0x12);
			static_cast<TextBox*>(node)->SetTextSlotIndex((int)parameters[3]);
			node->_86B4B0(0x12);
			static_cast<TextBox*>(node)->SetTextSlotIndex((int)parameters[4]);
			node->_86B4B0(0x12);
			static_cast<TextBox*>(node)->SetTextSlotIndex((int)parameters[5]);

			vmSetup27290(0x80);
			goto CaseB;
		}
		vmSetup(0x80);
		//  fallthrough to case 7

	Case7:
		{
			const int r7 = popWait(7);
			if (r7 == -1) { popDefault(); return; }
			if (r7 == 1) return;

			vmSetup(0x84);
		}
		//  fallthrough to case 8

	Case8:
		{
			const int r8 = popWait(8);
			if (r8 == -1) { popDefault(); return; }
			if (r8 == 1) return;

			vmSetup(0x88);
		}
		//  fallthrough to case 9

	Case9:
		{
			const int r9 = popWait(9);
			if (r9 == -1) { popDefault(); return; }
			if (r9 == 1) return;

			thread->StoreMethodInformation(&Handler_726440, -1, &Handler_725980, node,
			                               Scriptbaked::GetGlobalScriptByName("IntroMain"));
		}
		//  fallthrough to case 10

	Case10:
		{
			const int r10 = popWait(10);
			if (r10 == 1)
				return;
		}
		popDefault();
		return;

	CaseB:
		{
			const int rB = popWait(0xB);
			if (rB == -1) { popDefault(); return; }
			if (rB == 1) return;

			vmSetup27290(0x84);
		}
		//  fallthrough to case C

	CaseC:
		{
			const int rC = popWait(0xC);
			if (rC == -1) { popDefault(); return; }
			if (rC == 1) return;

			vmSetup27290(0x88);
		}
		//  fallthrough to case D

	CaseD:
		{
			const int rD = popWait(0xD);
			if (rD == -1) { popDefault(); return; }
			if (rD == 1) return;
		}
		goto Lab26C17;

	Case11:
		{
			const int r11 = popWait(0x11);
			if (r11 == -1) { popDefault(); return; }
			if (r11 == 1) return;

			vmSetup27290(0x84);
		}
		//  fallthrough to case 12

	Case12:
		{
			const int r12 = popWait(0x12);
			if (r12 == -1) { popDefault(); return; }
			if (r12 == 1) return;

			vmSetup27290(0x88);
		}
		//  fallthrough to case 13

	Case13:
		{
			const int r13 = popWait(0x13);
			if (r13 == -1) { popDefault(); return; }
			if (r13 == 1) return;
		}
		goto Lab26CB8;

	Case14:
		{
			if (!thread->HasCallStackRef())
				goto Lab26D1B;
			const int r14 = thread->PopFromStackAndSetCurrent(0x14);
			if (r14 == 1)
				return;
			if (r14 == -1)
			{
				popDefault();
				return;
			}
		}
		goto Lab26D1B;

	Lab26C17:
		{
			uint32_t outValues[3] = {0, 0, 0};
			node->TriggerScript(0x44, 0x106, (const uint8_t*)outValues);
			if (outValues[2] != 0)
				goto Lab26C76;

			thread->StoreMethodInformation(&Handler_726440, -1, &Handler_726440, node,
			                               Scriptbaked::GetGlobalScriptByName("IntroMain"));
		}
		//  fallthrough to case E

	CaseE:
		{
			if (!thread->HasCallStackRef())
				goto Lab26C76;
			const int rE = thread->PopFromStackAndSetCurrent(0xE);
			if (rE == -1) { popDefault(); return; }
			if (rE == 1) return;
		}
		goto Lab26C76;

	Lab26C76:
		thread->GetCurrentStackElement()->m_Current = 0xF;
		thread->SetSleepTime(0.2f, false);
		return;

	Lab26CB8:
		{
			uint32_t outValues[3] = {0, 0, 0};
			node->TriggerScript(0x44, 0x106, (const uint8_t*)outValues);
			if (outValues[2] == 0)
				goto Lab26D1B;

			thread->StoreMethodInformation(&Handler_726440, -1, &Handler_726440, node,
			                               Scriptbaked::GetGlobalScriptByName("IntroMain"));
		}
		//  fallthrough to case 14

	Lab26D1B:
		thread->GetCurrentStackElement()->m_Current = 0x15;
		thread->SetSleepTime(0.2f, false);
		return;
	}

	//  Paired state handler for method 0x452 (@0x726DA0, objdump): VM
	//  setups on NoMemoryTB1-3 (params +0x80/+0x84/+0x88), then
	//  session_no_autosave + transition to (@726440, @725980).
	static void State_726DA0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		const unsigned int setupSlots[] = {0x80, 0x84, 0x88};
		for (unsigned int slotByteOffset : setupSlots)
		{
			uint32_t localValue = parameters[slotByteOffset / sizeof(uint32_t)];
			{
				Node* savedVmCallerNode = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = IntroCommonScriptNode;
				VmCall722810(thread, (Node**)&localValue);
				ScriptThread::CurrentScriptNode = savedVmCallerNode;
			}
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		{
			int sessionArgs[2] = {(int)(uintptr_t)"session_no_autosave", 1};
			tBuiltin->SetSessionVariableTruth(sessionArgs);
		}

		thread->StoreMethodInformation(&Handler_726440, -1, &Handler_725980, node,
		                               Scriptbaked::GetGlobalScriptByName("IntroMain"));
		thread->DecreaseStateMessageCount();
	}

	//  Paired state handler @0x723B30 (objdump): identical trigger stub
	//  to State_723750 for the @7239B0 thread registration of 0x452.
	static void State_723B30(ScriptThread* thread, void*)
	{
		Node* storedNode = (Node*)(uintptr_t)ScriptThread::CurrentScriptNode->m_Parameters[0x60 / sizeof(uint32_t)];
		storedNode->TriggerGlobalScript(0x3D9, nullptr);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("IntroMain", "Node", false, true);

		//  *(inst+0x60) = FUN_00723BB0, first registration in @0x727AD0.
		inst->SetField60(&Handler_723BB0);
		
		inst->AddMember(0xe0a, nullptr, 0);
		inst->AddMember(0xe0b, nullptr, 0);
		inst->AddMember(0xe0c, nullptr, 0);
		inst->AddMember(0xe0d, nullptr, 0);
		inst->AddMember(0xe0e, nullptr, 0);
		inst->AddMember(0xe0f, nullptr, 0);
		inst->AddMember(0xbfb, nullptr, 0);
		inst->AddMember(0xe10, nullptr, 0);
		inst->AddMember(0xe11, nullptr, 0);
		inst->AddMember(0xe12, nullptr, 0);
		inst->AddMember(0xe13, nullptr, 0);
		inst->AddMember(0xe14, nullptr, 0);
		inst->AddMember(0xe15, nullptr, 0);
		inst->AddMember(0xe16, nullptr, 0);
		inst->AddMember(0xe17, nullptr, 0);
		inst->AddMember(0xe18, nullptr, 0);
		inst->AddMember(0xe19, nullptr, 0);
		inst->AddMember(0xe1a, nullptr, 0);
		inst->AddMember(0xe1b, nullptr, 0);
		inst->AddMember(0xe1c, nullptr, 0);
		inst->AddMember(0xe1d, nullptr, 0);
		inst->AddMember(0xe1e, nullptr, 0);
		inst->AddMember(0xdd5, nullptr, 0);
		inst->AddMember(0xe1f, nullptr, 0);
		inst->AddMember(0xe20, nullptr, 0);
		inst->AddMember(0xe21, nullptr, 0);
		inst->AddMember(0xe22, nullptr, 0);
		inst->AddMember(0xe23, nullptr, 0);
		inst->AddMember(0xbf2, (char*)"720", 0);
		inst->AddMember(0xe24, nullptr, 0);
		inst->AddMember(0xe25, nullptr, 0);
		inst->AddMember(0xe26, nullptr, 0);
		inst->AddMember(0xe27, nullptr, 0);
		inst->AddMember(0xe28, nullptr, 0);
		inst->AddMember(0xe29, nullptr, 0);
		inst->AddMember(0xe2a, nullptr, 0);
		inst->AddMember(0xe2b, nullptr, 0);
		inst->AddMember(0xe2c, nullptr, 0);
		inst->AddMember(0xe2d, nullptr, 0);
		inst->AddMember(0x6c2, nullptr, 0);
		inst->AddMember(0x84d, nullptr, 0);
		//  REA evidence @0x727AD0 (observed): Scriptbaked("IntroMain", "Node", 0, 1) via
		//  @48A530, then *(inst+0x60) = FUN_00723BB0 (field_60 entry handler), then the 41
		//  AddMember calls above in this exact order (only 0xBF2 has a default value:
		//  DAT_009C61F0 = "720"). Member types are not passed to AddMember: @48AF10 resolves
		//  the type from the GlobalProperty by id (ScriptDatabase.cpp:2518). The member list
		//  above matches @0x727AD0 exactly (observed, REA ctor pseudocode).
		//
		//  Method registrations in @0x727AD0 (observed; AddMethod @48A690 =
		//  (id, threadHandler, stateHandler), ScriptDatabase.h:171). All
		//  fifteen methods below are ported and registered (see the
		//  registrations-complete note further down). Addresses are VAs in
		//  the unpacked image (base
		//  0x400000):
		//    id 0x161: thread 0x723BB0 -> state 0x727210
		//    id 0x1E7: thread 0x723BB0 -> state 0x7258A0
		//    id 0x285: thread 0x7235F0 -> state 0x723B50
		//    id 0x285: thread 0x7239B0 -> state 0x726410
		//    id 0x285: thread 0x723770 -> state 0x723B80
		//    id 0x285: thread 0x723890 -> state 0x727260
		//    id 0x451: thread 0x7235F0 -> state 0x723750
		//    id 0x451: thread 0x7239B0 -> state 0x723B10
		//    id 0x451: thread 0x723770 -> state 0x723870
		//    id 0x451: thread 0x723890 -> state 0x723990
		//    id 0x451: thread 0x725980 -> state 0x727290
		//    id 0x452: thread 0x7273E0 -> state 0x727930
		//    id 0x452: thread 0x7239B0 -> state 0x723B30
		//    id 0x452: thread 0x726440 -> state 0x726DA0
		//    id 0x453: thread 0x7273E0 -> state 0x723E40
		//
		//  Local registrations in @0x727AD0 (observed; AddLocal @48A700(proc, type),
		//  ScriptDatabase.h:172). Type-global mapping derived from DataType.h:120-126 and
		//  Entity.h:74: A3CEC4=tTRUTH, A3CEB8=tINTEGER, A3CEC0=tNUMBER, A3CEB0=tSTRING,
		//  A3CEE0=tEntity, 0=nullptr:
		//    0x723BB0:tTRUTH  0x725920:null  0x723C30:tTRUTH,tTRUTH  0x7235F0:null
		//    0x723770:null  0x723890:null  0x725980:tEntity x5,tSTRING,tNUMBER
		//    0x7239B0:null  0x7273E0:tINTEGER,tTRUTH,tINTEGER,tINTEGER
		//    0x726440:tTRUTH  0x726E80:tEntity
		//
		//  Registrations complete: all 15 methods and all 21 locals from
		//  @0x727AD0 are registered below. Ported: field_60 (@723BB0),
		//  thread handlers @7235F0/@723770/@723890/@7239B0/@725980/
		//  @7273E0/@726440, paired states @723B50/@723750/@723870/
		//  @723990/@723B10/@723B80/@726410/@727260/@727210/@7258A0/
		//  @725920/@727290/@727930/@726DA0/@723E40/@723B30,
		//  MenuBuilder_723E70 (all slices ported, including the
		//  @722810 disable / @7227F0 enable flag helpers recovered
		//  from a runtime dump - see their definitions; block order
		//  matches native: language loop before FlagSelectionSprite
		//  - see MenuBuilder comment).
		//  Registered: 0x161, 0x1E7, 0x285 (x4),
		//  0x451 (x5), 0x452 (x3), 0x453.
		//  Remaining gaps (exact):
		//  - Entry/field_60 handler @0x723BB0 (REA observed): switch on
		//    *(thread+0x40)+8; 0 -> AdjustStackSize(1) @48E6A0; 1/2 -> if
		//    *(thread+0x3C)!=0 { r=PopFromStackAndSetCurrent(2) @48E8F0; r==-1 ->
		//    word(thread+0x34)-- then PopFromCallstack @48E470; r==1 -> return; };
		//    default -> word(thread+0x34)--, PopFromCallstack, return. Epilogue:
		//    *(thread+0x40)+8 = 1, flags dword(thread+0x34) = (flags & ~0x2000000)
		//    | 0x1000000, call @48CD00 (GetSceneTime; REA thunk_FUN_012F85D0),
		//    *(thread+0x2C) = -1. Ported above as Handler_723BB0 via the
		//    port-side ScriptThread accessors (GetCurrentStackElement,
		//    HasCallStackRef, DecrementStackSize, SetSleepFlags,
		//    SetSleepUntil) and Scriptbaked::SetField60; word at +0x34 is
		//    the StackSize half of the flags union (mapping derived from
		//    the ported helpers @48E470/@48E6A0/@48E8F0/@48F2E0).
		//  - @0x7273E0 (thread handler for ids 0x452/0x453; REA observed switch
		//    dispatcher): calls formatter @0x485E20 (call site 0x7277F4; format
		//    "%i" at DAT_009C10AC; call observed in REA, result freed via
		//    @4778D0 after a TriggerScript @86A2B0(0x46, 0xD1, ...) call) and VM
		//    @0x7227F0 (call site 0x7278A4). REA resolves @0x485E20 to a thunk
		//    via LAB_012F9260 (.securom) and @0x7227F0 to thunk_FUN_01317290
		//    (.securom 0x1317290); a runtime dump patches the latter
		//    slot to the plaintext enable body @0x859500 (see
		//    VmCall7227F0). The handler itself is ported; the
		//    formatter stays replaced by snprintf (its runtime slot
		//    target @0x754A4E is only used to print the counter).
		//  - @0x726440 (thread handler for id 0x452; REA observed): calls
		//    @0x7227F0 (6 sites) and @0x722810 (3 sites; REA thunk_FUN_01319BF0,
		//    jumptable unrecovered) and Builtin @0x485620 (GetRegion,
		//    BuiltinType.h:177) in its state-0 case.
		//  - @0x725980 (thread handler for id 0x451; REA observed): calls
		//    @0x7227F0 five times (REA cases B-F; call sites 0x725EC2, 0x725F05,
		//    0x725F47, 0x725F8A, 0x726017 in disassembly).
		//  - Paired states @0x727930/@0x726DA0/@0x727290 (REA observed): while
		//    *(thread+0x3C)==0, sequences of @0x722810 calls (thread, &value)
		//    after setting CurrentScriptNode (@A3B75C) =
		//    IntroCommonScriptNode (@A3B59C), reading node fields at +0x80,
		//    +0x84, ... from *(CurrentScriptNode+0x18); @0x727930/@0x726DA0 then
		//    SetSessionVariableTruth("session_no_autosave") @4853B0 (REA name
		//    thunk_FUN_01318DA0) and finish with an @48CDF0 transition +
		//    DecreaseStateMessageCount @48CD50. Ported with
		//    VmCall722810 implementing the recovered disable body
		//    (@0x418750); remaining gap = the DAT_A3BD88 a5 mapping.
		//  - Label-merged paired states (e.g. @0x723B50 for id 0x285): the
		//    @0x723B50 body (observed in disassembly) is a StoreMethodInformation
		//    transition via @0x48CDF0 (@48CD70 with field_4=-1, REA observed)
		//    plus DecreaseStateMessageCount. Ported and registered
		//    below with the @7235F0/@723770/@723890/@7239B0 thread
		//    bodies.
		//  - DAT_A3BD88 is passed as the a5 argument of every @48CDF0
		//    transition (REA observed) but has no symbol in this repo;
		//    the port passes GetGlobalScriptByName("IntroMain") as a5
		//    (inferred to be this script's Scriptbaked* instance,
		//    in use at every transition below; unverified).
		//  - All of the above handlers also read/write protected ScriptThread
		//    offsets +0x3C/+0x40/+8/+0x34 directly (REA observed; e.g.
		//    *(param_1+0x3C) in @0x7273E0/@0x726440): resolved via the
		//    port-side ScriptThread accessors (ScriptThread.h), same
		//    mapping as the entry handler.
		//  - @0x7235F0 (thread handler for ids 0x285/0x451; REA batch
		//    decompile ev_d86575ce..., observed): 7-state switch on
		//    *(thread+0x40)+8 with NO VM-thunk calls - only
		//    PopFromStackAndSetCurrent @48E8F0(n) per state,
		//    PopFromCallstack @48E470 on the -1 path, and in states 1/2:
		//    GetScene @88C570, FindNode_Impl @88EB60("SCIIntro"), member
		//    space @86B4B0(0x15) and *(node+0x18)+0x60 write (decompiler
		//    shows unaff_EBX - ambiguous register, needs assembly check);
		//    state 3: TriggerGlobalScript @86A340(0x282, &element);
		//    fallthrough epilogue: state=5, SetSleepTime @48F2E0(-1.0f, 0).
		//    State 0 writes *(thread+0x30) = DAT_00a3dce0/dce4 + 1 selected
		//    by flags bit 0x10000000; ported via the SetFrameWait +
		//    IsSceneTimeSynced accessors (Scene::TotalFrames /
		//    Scene::NewFrameNumber).
		//  - @0x723770/@0x723890/@0x7239B0 and paired states @0x723B10/
		//    @0x723B30/@0x723B50/@0x723B80: dispatch-table-only entries
		//    (not in any Ghidra procedure); ported from objdump
		//    disassembly and registered below.
		
		//  All 21 locals from @0x727AD0, in native registration order
		//  (GetMethodParams/GetParameterProcedureIndex scan this list;
		//  per-proc runs must stay consecutive). Handler_725920 is a
		//  state handler (2-arg port convention, cf. AddMethod).
		inst->AddLocal(&Handler_723BB0, tTRUTH);
		inst->AddLocal(&Handler_725920, nullptr);
		inst->AddLocal(&Handler_723C30, tTRUTH);
		inst->AddLocal(&Handler_723C30, tTRUTH);
		inst->AddLocal(&Handler_7235F0, nullptr);
		inst->AddLocal(&Handler_723770, nullptr);
		inst->AddLocal(&Handler_723890, nullptr);
		inst->AddLocal(&Handler_725980, tEntity);
		inst->AddLocal(&Handler_725980, tEntity);
		inst->AddLocal(&Handler_725980, tEntity);
		inst->AddLocal(&Handler_725980, tEntity);
		inst->AddLocal(&Handler_725980, tEntity);
		inst->AddLocal(&Handler_725980, tSTRING);
		inst->AddLocal(&Handler_725980, tNUMBER);
		inst->AddLocal(&Handler_7239B0, nullptr);
		inst->AddLocal(&Handler_7273E0, tINTEGER);
		inst->AddLocal(&Handler_7273E0, tTRUTH);
		inst->AddLocal(&Handler_7273E0, tINTEGER);
		inst->AddLocal(&Handler_7273E0, tINTEGER);
		inst->AddLocal(&Handler_726440, tTRUTH);
		inst->AddLocal(&Handler_726E80, tEntity);

		//  All 15 method registrations from @0x727AD0: 0x161 via
		//  @723BB0/@727210, 0x1E7 via @723BB0/@7258A0, 0x285 via
		//  @7235F0/@723B50, @7239B0/@726410, @723770/@723B80 and
		//  @723890/@727260; 0x451 via @7235F0/@723750, @723770/@723870,
		//  @7239B0/@723B10, @723890/@723990 and @725980/@727290; 0x452 via
		//  @7273E0/@727930, @7239B0/@723B30 and @726440/@726DA0; 0x453 via
		//  @7273E0/@723E40. The @725980/@7273E0/@726440 bodies and the
		//  paired states are ported with VmCall722810 (disable) and
		//  VmCall7227F0 (enable) implementing their recovered bodies.

		inst->AddMethod(0x161, &Handler_723BB0, &State_727210);
		inst->AddMethod(0x1E7, &Handler_723BB0, &State_7258A0);
		inst->AddMethod(0x285, &Handler_7235F0, &State_723B50);
		inst->AddMethod(0x285, &Handler_7239B0, &State_726410);
		inst->AddMethod(0x285, &Handler_723770, &State_723B80);
		inst->AddMethod(0x285, &Handler_723890, &State_727260);
		inst->AddMethod(0x451, &Handler_7235F0, &State_723750);
		inst->AddMethod(0x451, &Handler_723770, &State_723870);
		inst->AddMethod(0x451, &Handler_7239B0, &State_723B10);
		inst->AddMethod(0x451, &Handler_723890, &State_723990);
		inst->AddMethod(0x451, &Handler_725980, &State_727290);
		inst->AddMethod(0x452, &Handler_7273E0, &State_727930);
		inst->AddMethod(0x453, &Handler_7273E0, &State_723E40);
		inst->AddMethod(0x452, &Handler_7239B0, &State_723B30);
		inst->AddMethod(0x452, &Handler_726440, &State_726DA0);

		inst->CalculateSize();

		return inst;
	};
};

IntroMain::Create();
