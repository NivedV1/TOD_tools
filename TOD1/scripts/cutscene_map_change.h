//  cutscene_map_change script class.
//
//  Native ctor @0x6380B0 (field_60 = Handler_637DF0, parent
//  "Node", a3/a4 = 0/0): 1 member, 21 methods, 2 locals,
//  22 distinct bodies.
//  Purpose: cutscene map-change trigger. Handler_637DF0 parks
//  with a 2-word local grow; twenty of the twenty-one method
//  states are no-op Decrease tails, and method 0x55C
//  (State_637ED0) resolves the downtown main/sub map nodes in
//  the scene and fires global script 0x405 on the Cache
//  params+0x254 companion for each.
//
//  Ported members (decoded from TOD-GOG.exe objdump):
//    Handler_637DF0 @0x637DF0, State_637E70 @0x637E70,
//    State_637E80 @0x637E80, State_637E90 @0x637E90,
//    State_637EA0 @0x637EA0, State_637EB0 @0x637EB0,
//    State_637EC0 @0x637EC0, State_637ED0 @0x637ED0,
//    State_637FD0 @0x637FD0, State_637FE0 @0x637FE0,
//    State_637FF0 @0x637FF0, State_638000 @0x638000,
//    State_638010 @0x638010, State_638020 @0x638020,
//    State_638030 @0x638030, State_638040 @0x638040,
//    State_638050 @0x638050, State_638060 @0x638060,
//    State_638070 @0x638070, State_638080 @0x638080,
//    State_638090 @0x638090, State_6380A0 @0x6380A0.
class cutscene_map_change : public Scriptbaked
{
public:
	//  Purpose: read one raw parameter word by byte offset
	//  (0 when the node or its parameters are absent).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: node-pointer parameter word by byte offset.
	static Node* ParamNode(Node* node, int byteOffset)
	{
		const uint32_t word = ParamWord(node, byteOffset);
		return word ? (Node*)(uintptr_t)word : nullptr;
	}

	//  Purpose: field_60 thread handler @0x637DF0 (thread handler
	//  for all 21 methods and both tEntity locals; objdump):
	//  state 0 grows the stack by 2 (AdjustStackSize(2) @48E6A0)
	//  then parks; states 1/2 pop via PopFromStackAndSetCurrent(2)
	//  @48E8F0 when a saved callstack ref ([thread+0x3C]) exists
	//  (-1 -> drop 2 stack words + PopFromCallstack @48E470,
	//  1 -> plain return, otherwise park); any other state drops
	//  2 stack words and pops the callstack. Park: state = 1,
	//  Sleeping set / SleepRealTime cleared, scene time read
	//  (@48CD00), sleep deadline -1.
	static void Handler_637DF0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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
					goto RELEASE;
				if (result == 1)
					return;
			}
			break;

		default:
			goto RELEASE;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
		return;

	RELEASE:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13C (@0x637E70, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x637e70 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_637E70(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x557 (@0x637E80, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x637e80 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_637E80(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x558 (@0x637E90, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x637e90 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_637E90(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x559 (@0x637EA0, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x637ea0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_637EA0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x55A (@0x637EB0, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x637eb0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_637EB0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x55B (@0x637EC0, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x637ec0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_637EC0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x55C (@0x637ED0, objdump):
	//  resolves "MAINMAP_Map02_LosToros_Downtown" (@0x9C075C) and
	//  "SUBMAP04_Map02_LosToros_Downtown" (@0x9C0738) in the
	//  current node's scene (GetScene @88C570) with
	//  FindNode_Impl @88EB60, stores them in local slots 0/1
	//  (native CurrentLocalOffset-indexed flat stack), then for
	//  each found node fires TriggerGlobalScript(0x405, &node)
	//  @86A340 on the CacheScriptNode params+0x254 node's
	//  params+0x4C companion (the native Cache+0x254 -> +0x4C
	//  chain via A3B58C). Saved-callstack-ref ([thread+0x3C])
	//  bails go to the DecreaseStateMessageCount tail, as native.
	//  Tail: DecreaseStateMessageCount.
	static void State_637ED0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !thread)
			return;

		Entity* const sceneEnt1 = node->GetScene();
		Node* const scene1 = sceneEnt1 ? (Node*)sceneEnt1 : nullptr;
		uint32_t mainMap = 0;
		if (scene1)
		{
			int findArgs[2] = {0, (int)(uintptr_t)"MAINMAP_Map02_LosToros_Downtown"};
			scene1->FindNode_Impl(findArgs);
			mainMap = (uint32_t)findArgs[0];
		}
		thread->CurrentLocalSlot(0) = (int)mainMap;
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Entity* const sceneEnt2 = node->GetScene();
		Node* const scene2 = sceneEnt2 ? (Node*)sceneEnt2 : nullptr;
		uint32_t subMap = 0;
		if (scene2)
		{
			int findArgs[2] = {0, (int)(uintptr_t)"SUBMAP04_Map02_LosToros_Downtown"};
			scene2->FindNode_Impl(findArgs);
			subMap = (uint32_t)findArgs[0];
		}
		thread->CurrentLocalSlot(1) = (int)subMap;
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4C);

		if (mainMap != 0)
		{
			uint32_t argWord = mainMap;
			if (target)
				target->TriggerGlobalScript(0x405, &argWord);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		if (subMap != 0 && target)
		{
			uint32_t argWord = subMap;
			target->TriggerGlobalScript(0x405, &argWord);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x55D (@0x637FD0, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x637fd0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_637FD0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x55E (@0x637FE0, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x637fe0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_637FE0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x55F (@0x637FF0, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x637ff0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_637FF0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x560 (@0x638000, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x638000 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_638000(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x561 (@0x638010, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x638010 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_638010(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x562 (@0x638020, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x638020 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_638020(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x563 (@0x638030, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x638030 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_638030(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x564 (@0x638040, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x638040 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_638040(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x565 (@0x638050, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x638050 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_638050(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x566 (@0x638060, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x638060 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_638060(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x567 (@0x638070, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x638070 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_638070(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x568 (@0x638080, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x638080 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_638080(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x569 (@0x638090, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x638090 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_638090(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x56A (@0x6380A0, objdump):
	//  no-op state, tail-jmps to DecreaseStateMessageCount @48CD50.
	//  Verified faithful: native @0x6380a0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_6380A0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("cutscene_map_change", "Node", false, false);
		inst->AddMember(0x14c5, nullptr, 0);
		inst->SetField60(&Handler_637DF0);
		inst->AddMethod(0x13c, &Handler_637DF0, &State_637E70);
		inst->AddMethod(0x557, &Handler_637DF0, &State_637E80);
		inst->AddMethod(0x558, &Handler_637DF0, &State_637E90);
		inst->AddMethod(0x559, &Handler_637DF0, &State_637EA0);
		inst->AddMethod(0x55a, &Handler_637DF0, &State_637EB0);
		inst->AddMethod(0x55b, &Handler_637DF0, &State_637EC0);
		inst->AddMethod(0x55c, &Handler_637DF0, &State_637ED0);
		inst->AddMethod(0x55d, &Handler_637DF0, &State_637FD0);
		inst->AddMethod(0x55e, &Handler_637DF0, &State_637FE0);
		inst->AddMethod(0x55f, &Handler_637DF0, &State_637FF0);
		inst->AddMethod(0x560, &Handler_637DF0, &State_638000);
		inst->AddMethod(0x561, &Handler_637DF0, &State_638010);
		inst->AddMethod(0x562, &Handler_637DF0, &State_638020);
		inst->AddMethod(0x563, &Handler_637DF0, &State_638030);
		inst->AddMethod(0x564, &Handler_637DF0, &State_638040);
		inst->AddMethod(0x565, &Handler_637DF0, &State_638050);
		inst->AddMethod(0x566, &Handler_637DF0, &State_638060);
		inst->AddMethod(0x567, &Handler_637DF0, &State_638070);
		inst->AddMethod(0x568, &Handler_637DF0, &State_638080);
		inst->AddMethod(0x569, &Handler_637DF0, &State_638090);
		inst->AddMethod(0x56a, &Handler_637DF0, &State_6380A0);
		inst->AddLocal(&Handler_637DF0, tEntity);
		inst->AddLocal(&Handler_637DF0, tEntity);
		inst->CalculateSize();
		return inst;
	};
};

cutscene_map_change::Create();
