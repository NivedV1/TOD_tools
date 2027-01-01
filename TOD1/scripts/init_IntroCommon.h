class init_IntroCommon : public Scriptbaked
{
public:
	//  Entry handler @0x721D70 (field_60 + method 173 thread handler),
	//  ported from observed pseudocode (FUN_00721d70, unpacked EXE).
	//  Same prologue shape as IntroMain @723BB0 without the stack-size
	//  decrement on the default path. This is the handler the
	//  Scene::Start broadcast (command "start", id 173) dispatches to:
	//  without this registration no script thread is ever created for
	//  the intro flow (verified by gdb trace: broadcast fired with
	//  startCommandId=173 but _48A1B0/Handler_723BB0 never hit).
	static void Handler_721D70(ScriptThread* thread)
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

	//  Local procs @0x722320/@0x7221D0 (AddLocal registrations): medium
	//  state handlers, ported below from disassembly (@7221D0 shows
	//  GetScene byte writes and @721DE0/@721E40 subcalls).
	//  Recursive descendant walks (@721DE0/@721E40/@721EA0/@721F00,
	//  objdump observed): each takes (thread, &localScenePtr) with
	//  CurrentScriptNode preset to the script node, triggers a global
	//  script id (@86A340 Node::TriggerGlobalScript) on every
	//  descendant of the scene node, depth-first, restoring
	//  CurrentScriptNode before recursing into each child and
	//  re-reading the sibling link after the recursion returns
	//  (mov 0x34(%esi),%esi). Bails out whenever the thread gains a
	//  callstack ref (thread+0x3C check after each trigger/recursion).
	//  The four bodies are identical apart from the pushed id
	//  (0x13A/0x13B/0x161/0x1DA), so they share one implementation;
	//  @721EA0's id 0x161 is the IntroMain method-161 dispatch that
	//  creates its thread. @721F60 (screen-size param init) is ported
	//  separately below.
	static void IntroCommonWalk(ScriptThread* thread, int* sceneSlot, const int scriptId)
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
			IntroCommonWalk(thread, &childSlot, scriptId);
			if (thread->HasCallStackRef())
				return;

			child = child->m_NextSibling;
		}
	}

	static void IntroCommonStep721DE0(ScriptThread* thread, int* sceneSlot) { IntroCommonWalk(thread, sceneSlot, 0x13A); }
	static void IntroCommonStep721E40(ScriptThread* thread, int* sceneSlot) { IntroCommonWalk(thread, sceneSlot, 0x13B); }
	static void IntroCommonStep721EA0(ScriptThread* thread, int* sceneSlot) { IntroCommonWalk(thread, sceneSlot, 0x161); }
	static void IntroCommonStep721F00(ScriptThread* thread, int* sceneSlot) { IntroCommonWalk(thread, sceneSlot, 0x1DA); }
	//  @721F60 IntroCommon parameter init (objdump @721F60-7221C0,
	//  observed): resets the scene time multiplier, measures the
	//  screen size, and fills IntroCommon params[1..8] (width, height,
	//  half-width, half-height, 0.05, truncated 5% products, and the
	//  MainCtrl node), each preceded by its _86B4B0 notification on
	//  the IntroCommon node. Bails out when the thread has gained a
	//  callstack ref after measuring.
	static void IntroCommonParamInit721F60(ScriptThread* thread, int* sceneSlot)
	{
		Node* scriptNode = ScriptThread::CurrentScriptNode;
		Entity* sceneEntity = scriptNode->GetScene();
		static_cast<Scene*>(sceneEntity)->SetTimeMultiplier(1.0f);

		Node* scene = (Node*)(uintptr_t)*sceneSlot;
		Vector3f screenSize = {};
		scene->GetScreenSize(screenSize);

		if (thread->HasCallStackRef())
			return;

		Node* introCommon = IntroCommonScriptNode;
		//  Port guard: when the common-node lookup found nothing (see the
		//  SCRIPTCENSUSCOMMON line in Scriptbaked::AssignCommonNodes) the
		//  global is null and native's unchecked params store would fault.
		if (!introCommon)
			return;
		float* icParams = (float*)introCommon->m_Parameters;

		introCommon->_86B4B0(0);
		icParams[1] = screenSize.x;

		introCommon->_86B4B0(1);
		icParams[2] = screenSize.y;

		introCommon->_86B4B0(2);
		icParams[3] = icParams[1] * 0.5f;

		introCommon->_86B4B0(3);
		icParams[4] = icParams[2] * 0.5f;

		introCommon->_86B4B0(4);
		icParams[5] = 0.05f;

		introCommon->_86B4B0(5);
		icParams[6] = (float)(int)(icParams[5] * icParams[1] * 0.5f);

		introCommon->_86B4B0(6);
		icParams[7] = (float)(int)(icParams[5] * icParams[2] * 0.5f);

		int findArgs[2] = {0, (int)"MainCtrl"};
		scene->FindNode_Impl(findArgs);

		introCommon->_86B4B0(7);
		introCommon->m_Parameters[8] = (uint32_t)findArgs[0];
	}

	//  Local proc @0x722320 (objdump @722320-7223F4, jump table
	//  [72233E, 72235D, 72239A, 72239A, 7223CF, 7223CF]): case 0 runs the
	//  parameter init, then pushes @7221D0 and returns; cases 2/3 park
	//  via state=4 + SetSleepTime(-1); cases 4/5 fall to PopFromCallstack.
	static void Handler_722320(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			Entity* scene = node->GetScene();
			int32_t localScene = (int32_t)scene;
			ScriptThread::CurrentScriptNode = node;
			IntroCommonParamInit721F60(thread, &localScene);
		}
			//  fallthrough to case 1

		case 1:
			if (thread->HasCallStackRef())
			{
				const int r1 = thread->PopFromStackAndSetCurrent(1);
				if (r1 == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (r1 == 1)
					return;
			}
			thread->GetCurrentStackElement()->m_Current = 2;
			thread->PushToCallStack(&Handler_7221D0, 0, node,
			                        (void*)Scriptbaked::GetGlobalScriptByName("init_IntroCommon"));
			return;

		case 2:
		case 3:
			if (thread->HasCallStackRef())
			{
				const int r3 = thread->PopFromStackAndSetCurrent(3);
				if (r3 == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (r3 == 1)
					return;
			}
			thread->GetCurrentStackElement()->m_Current = 4;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 4:
		case 5:
			if (thread->HasCallStackRef())
			{
				const int r5 = thread->PopFromStackAndSetCurrent(5);
				if (r5 == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (r5 == 1)
					return;
			}
			//  fallthrough to default

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Local proc @0x7221D0 (objdump @7221D0-722310, jump table
	//  [7221EE, 72221B, 72225C, 72229D, 7222D6]): four IntroCommon
	//  init steps (@721DE0/@721E40/@721EA0/@721F00, ported above as
	//  IntroCommonWalk), each preceded by GetScene and separated by
	//  Pop(1..4) waits. The scene byte writes at native Scene+0x110
	//  (movb $1 in case 0 @7221F7, movb $0 in case 4 @7222F7) target
	//  m_InitMode: native +0x110 is the byte behind the annotated
	//  GetInitMode @892C90 / SetInitMode @70EEA0 accessors and the
	//  "initmode" script property, so the writes go through the setter.
	static void Handler_7221D0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;

		auto runStep = [&](void (*step)(ScriptThread*, int*))
		{
			Entity* scene = node->GetScene();
			int32_t localScene = (int32_t)scene;
			ScriptThread::CurrentScriptNode = node;
			step(thread, &localScene);
		};
		auto popWait = [&](const int state) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			return thread->PopFromStackAndSetCurrent(state);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			static_cast<Scene*>(node->GetScene())->SetInitMode(1); //  @7221F7
			runStep(&IntroCommonStep721DE0);
			//  fallthrough to case 1

		case 1:
		{
			const int r1 = popWait(1);
			if (r1 == -1) { thread->PopFromCallstack(); return; }
			if (r1 == 1) return;
		}
			runStep(&IntroCommonStep721E40);
			//  fallthrough to case 2

		case 2:
		{
			const int r2 = popWait(2);
			if (r2 == -1) { thread->PopFromCallstack(); return; }
			if (r2 == 1) return;
		}
			runStep(&IntroCommonStep721EA0);
			//  fallthrough to case 3

		case 3:
		{
			const int r3 = popWait(3);
			if (r3 == -1) { thread->PopFromCallstack(); return; }
			if (r3 == 1) return;
		}
			runStep(&IntroCommonStep721F00);
			//  fallthrough to case 4

		case 4:
		{
			const int r4 = popWait(4);
			if (r4 == -1) { thread->PopFromCallstack(); return; }
			if (r4 == 1) return;
		}
			static_cast<Scene*>(node->GetScene())->SetInitMode(0); //  @7222F7
			//  fallthrough to default

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Paired state handler for method 173 (@0x722410, objdump):
	//  StoreMethodInformation(@721D70, 0, @722320, CurrentScriptNode,
	//  init_IntroCommon script via [A3B8E0], resolved here by name),
	//  then DecreaseStateMessageCount.
	static void State_722410(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_721D70, 0, &Handler_722320,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("init_IntroCommon"));
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("init_IntroCommon", "Node", false, true);

		//  *(inst+0x60) = @721D70, first registration in the ctor
		//  (@722440, objdump observed).
		inst->SetField60(&Handler_721D70);

		inst->AddMethod(173, &Handler_721D70, &State_722410);
		inst->AddLocal(&Handler_721D70, nullptr);
		inst->AddLocal(&Handler_722320, nullptr);
		inst->AddLocal(&Handler_7221D0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

init_IntroCommon::Create();
