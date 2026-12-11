class target_system_probe : public Scriptbaked
{
public:
	//  Purpose: no-Adjust park thread handler @0x7B8EC0
	//  (field_60; thread handler for methods 0x13A/0x13C):
	//  state 0 parks directly; states 1/2 gate pop(2); -1
	//  pops the callstack with no stack-size decrement; gate
	//  result 1 returns; otherwise parks; default pops
	//  (target_system_database Handler_7B5DA0 shape, objdump
	//  @0x7B8EC0-@0x7B8F24).
	static void Handler_7B8EC0(ScriptThread* thread)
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

	//  Purpose: sleep thread handler @0x7B8FA0 (thread handler
	//  for method 0x11E): state 0 writes state 1 and sleeps
	//  -1.0 s (SetSleepTime @48F2E0); states 1/2 gate pop(2) --
	//  only a result of 1 returns quietly, every other path
	//  (including no saved ref) pops the callstack with no
	//  stack-size decrement (target_system_database
	//  Handler_7B5F70 shape, objdump @0x7B8FA0-@0x7B8FEE).
	static void Handler_7B8FA0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				if (thread->PopFromStackAndSetCurrent(2) == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: sleep thread handler @0x7B8FF0 (thread handler
	//  for method 0x2BD): identical sleep shape to
	//  Handler_7B8FA0 (objdump @0x7B8FF0-@0x7B903E).
	static void Handler_7B8FF0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				if (thread->PopFromStackAndSetCurrent(2) == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: dispatcher thread handler @0x7B90E0 (thread
	//  handler for method 0x11F): state 0 writes state 1 and
	//  PushToCallStack (@48E700) Handler_7B8FF0 with argument
	//  count 0 on the current element's node and dummy
	//  GlobalScriptsArray[405] ([0xA3BDF8]); states 1/2 gate
	//  pop(2) -- only a result of 1 returns, every other path
	//  pops the callstack with no stack-size decrement;
	//  default pops (objdump @0x7B90E0-@0x7B9137).
	static void Handler_7B90E0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->PushToCallStack(&Handler_7B8FF0, 0,
			                        thread->GetCurrentStackElement()->m_NodePtr,
			                        (void*)GlobalScriptsArray[405]);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				if (thread->PopFromStackAndSetCurrent(2) == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: paired state for method 0x13C (@0x7B8F30,
	//  objdump): refreshes the params+0x04 node word through
	//  ClearNodePairIfTaggedForUnload (@629490) under the
	//  Common node, journals 0 on the current node and stores
	//  the cleared word into params+0x04; when no saved
	//  callstack ref is set and the cleared word is null, it
	//  journals 0 again and stores the current node itself
	//  into params+0x04. Ends with DecreaseStateMessageCount.
	static void State_7B8F30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			uint32_t pair[2] = {0, params[0x04 / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(0);
			params[0x04 / sizeof(uint32_t)] = pair[0];
			if (!thread->HasCallStackRef() && pair[0] == 0)
			{
				node->_86B4B0(0);
				params[0x04 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)node;
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2BD (@0x7B9040,
	//  objdump): installs the Handler_7B8FF0 -> Handler_7B8FF0
	//  transition pair (@0x48CDF0, field_4=-1) on the current
	//  node with dummy GlobalScriptsArray[405] ([0xA3BDF8]).
	//  Ends with DecreaseStateMessageCount.
	static void State_7B9040(ScriptThread* thread, void*)
	{
		if (thread)
			thread->StoreMethodInformation(&Handler_7B8FF0, -1, &Handler_7B8FF0,
			                               ScriptThread::CurrentScriptNode,
			                               (Scriptbaked*)GlobalScriptsArray[405]);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x7B9070,
	//  objdump): looks up "GameCamera" (string @0x9BE910)
	//  via FindNode_Impl (@88EB60) on the scene node from
	//  GetScene (@88C570) on the current node, journals 0 and
	//  stores the found node into params+0x04; when no saved
	//  callstack ref is set, installs the Handler_7B8EC0 ->
	//  Handler_7B8FA0 transition pair (@0x48CE10, field_4=0)
	//  on the current node with dummy GlobalScriptsArray[405].
	//  Ends with DecreaseStateMessageCount.
	static void State_7B9070(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			int found[2] = {0, (int)(uintptr_t)"GameCamera"};
			Node* const scene = (Node*)node->GetScene();
			if (scene)
				scene->FindNode_Impl(found);
			node->_86B4B0(0);
			params[0x04 / sizeof(uint32_t)] = (uint32_t)found[0];
			if (!thread->HasCallStackRef())
			{
				thread->StoreMethodInformation(&Handler_7B8EC0, 0, &Handler_7B8FA0,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[405]);
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11F (@0x7B9140,
	//  objdump): installs the Handler_7B90E0 -> Handler_7B8FA0
	//  transition pair (@0x48CDF0, field_4=-1) on the current
	//  node with dummy GlobalScriptsArray[405]. Ends with
	//  DecreaseStateMessageCount.
	static void State_7B9140(ScriptThread* thread, void*)
	{
		if (thread)
			thread->StoreMethodInformation(&Handler_7B90E0, -1, &Handler_7B8FA0,
			                               ScriptThread::CurrentScriptNode,
			                               (Scriptbaked*)GlobalScriptsArray[405]);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E (@0x7B9170,
	//  objdump): installs the Handler_7B8FA0 -> Handler_7B90E0
	//  transition pair (@0x48CDF0, field_4=-1) on the current
	//  node with dummy GlobalScriptsArray[405]. Ends with
	//  DecreaseStateMessageCount.
	static void State_7B9170(ScriptThread* thread, void*)
	{
		if (thread)
			thread->StoreMethodInformation(&Handler_7B8FA0, -1, &Handler_7B90E0,
			                               ScriptThread::CurrentScriptNode,
			                               (Scriptbaked*)GlobalScriptsArray[405]);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("target_system_probe", "Node", false, true);

		//  *(inst+0x60) = @0x7B8EC0 (verified registration,
		//  written before the first member in the binary
		//  Create @0x7B91A0).
		inst->SetField60(&Handler_7B8EC0);
		inst->AddMember(0x9e5, nullptr, 0);

		//  Method registrations in Create @0x7B91A0
		//  (verified): 0x11E (thread @7B8FA0, state
		//  @7B9170), 0x11F (@7B90E0/@7B9140), 0x13A
		//  (@7B8EC0/@7B9070), 0x13C (@7B8EC0/@7B8F30), 0x2BD
		//  (@7B8FF0/@7B9040).
		inst->AddMethod(0x11e, &Handler_7B8FA0, &State_7B9170);
		inst->AddMethod(0x11f, &Handler_7B90E0, &State_7B9140);
		inst->AddMethod(0x13a, &Handler_7B8EC0, &State_7B9070);
		inst->AddMethod(0x13c, &Handler_7B8EC0, &State_7B8F30);
		inst->AddMethod(0x2bd, &Handler_7B8FF0, &State_7B9040);

		//  Local registrations in Create @0x7B91A0
		//  (verified, all null): (@7B8EC0), (@7B8FA0),
		//  (@7B90E0), (@7B8FF0).
		inst->AddLocal(&Handler_7B8EC0, nullptr);
		inst->AddLocal(&Handler_7B8FA0, nullptr);
		inst->AddLocal(&Handler_7B90E0, nullptr);
		inst->AddLocal(&Handler_7B8FF0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

target_system_probe::Create();
