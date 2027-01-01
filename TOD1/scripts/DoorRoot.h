class DoorRoot : public Scriptbaked
{
public:
	//  Purpose: set the low flag bits of the node in pair[0] from
	//  pair[1] (@0x62E180, cdecl (thread, pair); native reads only
	//  the pair, the thread argument and CurrentScriptNode are
	//  untouched inside). Null node is a no-op (native tests it).
	//  Called by State_680A70 with CurrentScriptNode already set
	//  to CommonScriptNode, which is left as Common afterwards.
	static void Helper_62E180(ScriptThread*, const int* pair)
	{
		Node* target = pair ? (Node*)(uintptr_t)(uint32_t)pair[0] : nullptr;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xfff) | (uint32_t)pair[1]));
	}

	//  Purpose: string equality for the native tSTRING
	//  PerformOperation compares (op 1 ==, op 2 !=; native inline
	//  params {out, char* a, char* b} with the result in params[0],
	//  following the IntegerType inline convention). The repo
	//  StringType has no PerformOperation override (it inherits
	//  the no-op DataType::PerformOperation, DataType.cpp:143),
	//  so the compare is modelled directly here (deviation).
	//  Null names read as "" (port-side guard; native GetName
	//  @48C3E0 returns an empty-string fallback for unnamed
	//  nodes, the repo Node::GetName can return null).
	static bool StringEqual(const char* a, const char* b)
	{
		const char* sa = a ? a : "";
		const char* sb = b ? b : "";
		while (*sa && *sa == *sb)
		{
			++sa;
			++sb;
		}
		return *sa == *sb;
	}

	//  Purpose: poll entity property 0 of a node (@0x869E80 thunk:
	//  Script->PollPropertyWord_869E80(node, 0, &out)); out is
	//  zeroed first (native passes a stack slot that previously
	//  held the HasPropertyId id; missing properties leave zero
	//  here, camera_system PollWord_869E80 precedent).
	static int PollProp0_869E80(Node* node)
	{
		int out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, 0, &out);
		return out;
	}

	//  Purpose: recursively walk the first-child / next-sibling
	//  chain under pair[0] (@0x680980, cdecl (thread, pair))
	//  looking for a child named "MoveCtrl" to adopt as this
	//  node's params+0x4C door-move controller. Children having
	//  the Cache params+0xCC property with property 0 == 0xD are
	//  skipped outright (no name test, no recursion into them);
	//  other children are name-tested (tSTRING op 1 vs "MoveCtrl"
	//  @9BE320) and recursed into depth-first. On a match the
	//  child is journaled (_86B4B0(0x11) on CurrentScriptNode)
	//  into params+0x4C and the walk unwinds at once; the same
	//  unwind happens when the thread gains a callstack ref or
	//  params+0x4C becomes nonzero after a recursive call.
	//  CurrentScriptNode is (re)set to the entry node before
	//  each recursive call, as native does.
	static void Helper_680980(ScriptThread* thread, const int* pair)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !pair)
			return;
		uint32_t* parameters = node->m_Parameters;
		Node* root = (Node*)(uintptr_t)(uint32_t)pair[0];
		Node* child = root ? root->m_FirstChild : nullptr;

		while (child)
		{
			int ga[2] = {0, (int)CacheScriptNode->m_Parameters[0xCC / sizeof(uint32_t)]};
			child->HasPropertyId(ga);
			if (ga[0] != 0 && PollProp0_869E80(child) == 0xD)
			{
				child = child->m_NextSibling;
				continue;
			}

			if (StringEqual(child->GetName(), "MoveCtrl"))
			{
				node->_86B4B0(0x11);
				parameters[0x4C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)child;
				return;
			}

			int childPair[2] = {(int)(uintptr_t)child, 0};
			ScriptThread::CurrentScriptNode = node;
			Helper_680980(thread, childPair);
			if (thread->HasCallStackRef())
				return;
			if (parameters[0x4C / sizeof(uint32_t)] != 0)
				return;

			child = child->m_NextSibling;
		}
	}

	//  Park thread handler @0x680890 (field_60; thread handler for
	//  methods 0x13A/0x13C/0x13E): park variant with NO
	//  AdjustStackSize on state 0 and NO stack-size decrement on
	//  the pop/default paths (cf. Lever_Root Handler_728D10);
	//  states 1/2 gate pop(2) @48E8F0, park epilogue otherwise
	//  (state=1, Sleeping set, scene-time sync, sleep-until -1).
	static void Handler_680890(ScriptThread* thread)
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

	//  Paired state for method 0x13A (@0x680A70, objdump): door
	//  initialization. Zeroes params+0x44/+0x48/+0x4C (journaled
	//  _86B4B0(0xF/0x10/0x11)), flags this node via @62E180
	//  pair {node, 2} under CommonScriptNode (left as Common),
	//  resolves the node named by the char* at params+0x3C into
	//  params+0x40 (_86B4B0(0xE) after _86B4B0(0xD)), then compares
	//  this node's name (GetName @48C3E0) against "Door_Left_01"
	//  (@9BED48) with tSTRING op 2 (!=): unequal takes the
	//  "AICtrl"@9BDE40 -> params+0x44 path, zeroes +0x4C and runs
	//  the recursive Helper_680980 "MoveCtrl" search; equal takes
	//  "DoorAICtrl"@9C2494 -> +0x44 and "DoorMoveCtrl"@9C2484 ->
	//  +0x4C. Tail (gated): track mode params+0x14 selects, under
	//  CacheScriptNode params[0x340] -> "StandartTracks"@9C2474,
	//  the +0x48 track node (_86B4B0(0x10)): 0 -> "SwingTrack"
	//  @9C244C, 1/2 -> "ElevatorTrack"@9C2464, 3/4 -> "SliderTrack"
	//  @9C2458, other -> nothing. Every gate (thread+0x3C) bails
	//  to the tail DecreaseStateMessageCount (@48CD50 call).
	//  (Null guards on the cache-track chain are port-side.)
	static void State_680A70(ScriptThread* thread, void*)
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

		node->_86B4B0(0xF);
		parameters[0x44 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x10);
		parameters[0x48 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x11);
		parameters[0x4C / sizeof(uint32_t)] = 0;

		int pair[2] = {(int)(uintptr_t)node, 2};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E180(thread, pair);
		if (thread->HasCallStackRef())
			goto END;

		node->_86B4B0(0xD);
		{
			int args[2] = {0, (int)parameters[0x3C / sizeof(uint32_t)]};
			node->FindNode_Impl(args);
			node->_86B4B0(0xE);
			parameters[0x40 / sizeof(uint32_t)] = (uint32_t)args[0];
		}
		if (thread->HasCallStackRef())
			goto END;

		if (!StringEqual(node->GetName(), "Door_Left_01"))
		{
			Node* aiNode = findNode(node, "AICtrl");
			node->_86B4B0(0xF);
			parameters[0x44 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)aiNode;
			if (thread->HasCallStackRef())
				goto END;

			node->_86B4B0(0x11);
			parameters[0x4C / sizeof(uint32_t)] = 0;

			int helperPair[2] = {(int)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = node;
			Helper_680980(thread, helperPair);
		}
		else
		{
			Node* doorAiNode = findNode(node, "DoorAICtrl");
			node->_86B4B0(0xF);
			parameters[0x44 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)doorAiNode;
			if (thread->HasCallStackRef())
				goto END;

			Node* doorMoveNode = findNode(node, "DoorMoveCtrl");
			node->_86B4B0(0x11);
			parameters[0x4C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)doorMoveNode;
		}

		if (thread->HasCallStackRef())
			goto END;

		{
			Node* cacheTrackNode = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x340 / sizeof(uint32_t)];
			const int trackMode = (int)parameters[0x14 / sizeof(uint32_t)];
			const char* trackName = nullptr;
			if (trackMode == 0)
				trackName = "SwingTrack";
			else if (trackMode == 1 || trackMode == 2)
				trackName = "ElevatorTrack";
			else if (trackMode == 3 || trackMode == 4)
				trackName = "SliderTrack";

			if (trackName)
			{
				Node* stdNode = findNode(cacheTrackNode, "StandartTracks");
				Node* trackNode = findNode(stdNode, trackName);
				node->_86B4B0(0x10);
				parameters[0x48 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)trackNode;
			}
		}

	END:
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x13C (@0x680900, objdump): drop the
	//  params+0x40 node if it is tagged for unload. Builds pair
	//  {0, params+0x40 word} under CommonScriptNode, runs
	//  ScriptThread::ClearNodePairIfTaggedForUnload (@629490),
	//  journals _86B4B0(0xE) on this node and stores pair[0] back
	//  into params+0x40; ends with DecreaseStateMessageCount.
	static void State_680900(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		uint32_t pair[2] = {0, parameters[0x40 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);

		node->_86B4B0(0xE);
		parameters[0x40 / sizeof(uint32_t)] = pair[0];
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x13E (@0x680960, objdump): fires
	//  global script 0x13E with null args on the node stored at
	//  params+0x4C (TriggerGlobalScript @86A340, native
	//  dereferences it unchecked), then tails into
	//  DecreaseStateMessageCount.
	static void State_680960(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* target = (Node*)(uintptr_t)node->m_Parameters[0x4C / sizeof(uint32_t)];
		target->TriggerGlobalScript(0x13E, nullptr);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("DoorRoot", "Node", false, false);

		//  *(inst+0x60) = FUN_00680890 (native @0x680D5B, observed).
		inst->SetField60(&Handler_680890);
		
		inst->AddMember(0x373, (char*)"13", 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x9ae, nullptr, 0);
		inst->AddMember(0x9aa, nullptr, 0);
		inst->AddMember(0x9c3, nullptr, 0);
		inst->AddMember(0x9cb, (char*)"90.000000", 0);
		inst->AddMember(0x9cc, (char*)"5.000000", 0);
		inst->AddMember(0x9c8, (char*)"1.000000", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x9c2, (char*)"true", 0);
		inst->AddMember(0x9b0, (char*)"false", 0);
		inst->AddMember(0x9a9, (char*)"false", 0);
		inst->AddMember(0x9a8, (char*)"55", 0);
		inst->AddMember(0x9c4, nullptr, 0);
		inst->AddMember(0x9c5, nullptr, 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0x67c, nullptr, 0);
		inst->AddMember(0x9ca, nullptr, 0);
		//  Method registrations in @0x680D30 (observed; AddMethod @48A690):
		//  0x13A (thread @680890, state @680A70), 0x13C (@680890/@680900),
		//  0x13E (@680890/@680960).
		inst->AddMethod(0x13a, &Handler_680890, &State_680A70);
		inst->AddMethod(0x13c, &Handler_680890, &State_680900);
		inst->AddMethod(0x13e, &Handler_680890, &State_680960);

		//  Local registration in @0x680D30 (observed; AddLocal @48A700):
		//  (@680890, null).
		inst->AddLocal(&Handler_680890, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

DoorRoot::Create();