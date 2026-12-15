//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x659380, Handler_659170 @0x659170, State_6591E0 @0x6591E0,
//    State_6591F0 @0x6591F0, State_659200 @0x659200, State_659210 @0x659210,
//    State_659220 @0x659220, State_659230 @0x659230, State_659240 @0x659240,
//    State_659250 @0x659250, State_6592B0 @0x6592B0, State_6592C0 @0x6592C0,
//    State_6592D0 @0x6592D0, State_6592E0 @0x6592E0, State_6592F0 @0x6592F0,
//    State_659300 @0x659300, State_659310 @0x659310, State_659320 @0x659320,
//    State_659330 @0x659330, State_659340 @0x659340, State_659350 @0x659350,
//    State_659360 @0x659360, State_659370 @0x659370.
//
//  Default cutscene node: a Node subclass with one member
//  (0x14C5) and 21 methods (0xAD/0x13C/0x161, 0x545-0x556) sharing the
//  single park Handler_659170. All states are bare
//  DecreaseStateMessageCount (@48CD50) tails except method 0x549
//  (State_659250), which tests Cache params+0x104 against the
//  params+0x04 node's property id and sets property 0x2D to 2 when
//  present. The one registered local reuses the same handler, so
//  there is no sleeping/ticking local body to port.
class default_cutscene : public Scriptbaked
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

	//  Purpose: read one parameters word at a byte offset
	//  (null-guarded; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: park thread handler @0x659170 (field_60; thread
	//  handler for all 21 methods and the registered local,
	//  objdump): state 0 falls straight into the park epilogue,
	//  states 1/2 pop via @48E8F0(2) when a saved callstack ref
	//  exists (-1 -> release @48E470, 1 -> plain return, anything
	//  else -> park), any other state pops the callstack. No
	//  AdjustStackSize and no stack-size decrement
	//  (HUD_mission Handler_6D8660 shape).
	static void Handler_659170(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13C (@0x6591E0,
	//  objdump): bare DecreaseStateMessageCount tail
	//  (jmp @48CD50 with this = thread).
	//  Verified faithful: native @0x6591e0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_6591E0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x6591F0,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x6591f0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_6591F0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xAD (@0x659200,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x659200 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_659200(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x545 (@0x659210,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x659210 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_659210(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x546 (@0x659220,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x659220 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_659220(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x547 (@0x659230,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x659230 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_659230(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x548 (@0x659240,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x659240 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_659240(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x549 (@0x659250,
	//  objdump): tests property id = CacheScriptNode
	//  params+0x104 on the params+0x04 node via HasPropertyId
	//  (@86A130, pair {0, cacheWord}); when present, sets
	//  property 0x2D to 2 on that node via CallPropertySetter
	//  (@86A6C0, value word 2). CurrentScriptNode is left
	//  untouched, as native. Tail DecreaseStateMessageCount.
	static void State_659250(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* target = ParamNode(node, 0x04);
		if (target)
		{
			int ga[2] = {0, (int)ParamWord(CacheScriptNode, 0x104)};
			target->HasPropertyId(ga);
			if (ga[0] != 0)
			{
				int two = 2;
				target->CallPropertySetter(0x2d, &two);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x54A (@0x6592B0,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x6592b0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_6592B0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x54B (@0x6592C0,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x6592c0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_6592C0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x54C (@0x6592D0,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x6592d0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_6592D0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x54D (@0x6592E0,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x6592e0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_6592E0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x54E (@0x6592F0,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x6592f0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_6592F0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x54F (@0x659300,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x659300 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_659300(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x550 (@0x659310,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x659310 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_659310(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x551 (@0x659320,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x659320 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_659320(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x552 (@0x659330,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x659330 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_659330(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x553 (@0x659340,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x659340 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_659340(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x554 (@0x659350,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x659350 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_659350(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x555 (@0x659360,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x659360 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_659360(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x556 (@0x659370,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x659370 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_659370(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("default_cutscene", "Node", false, false);
		inst->AddMember(0x14c5, nullptr, 0);
		inst->SetField60(&Handler_659170);
		inst->AddMethod(0xad, &Handler_659170, &State_659200);
		inst->AddMethod(0x13c, &Handler_659170, &State_6591E0);
		inst->AddMethod(0x161, &Handler_659170, &State_6591F0);
		inst->AddMethod(0x545, &Handler_659170, &State_659210);
		inst->AddMethod(0x546, &Handler_659170, &State_659220);
		inst->AddMethod(0x547, &Handler_659170, &State_659230);
		inst->AddMethod(0x548, &Handler_659170, &State_659240);
		inst->AddMethod(0x549, &Handler_659170, &State_659250);
		inst->AddMethod(0x54a, &Handler_659170, &State_6592B0);
		inst->AddMethod(0x54b, &Handler_659170, &State_6592C0);
		inst->AddMethod(0x54c, &Handler_659170, &State_6592D0);
		inst->AddMethod(0x54d, &Handler_659170, &State_6592E0);
		inst->AddMethod(0x54e, &Handler_659170, &State_6592F0);
		inst->AddMethod(0x54f, &Handler_659170, &State_659300);
		inst->AddMethod(0x550, &Handler_659170, &State_659310);
		inst->AddMethod(0x551, &Handler_659170, &State_659320);
		inst->AddMethod(0x552, &Handler_659170, &State_659330);
		inst->AddMethod(0x553, &Handler_659170, &State_659340);
		inst->AddMethod(0x554, &Handler_659170, &State_659350);
		inst->AddMethod(0x555, &Handler_659170, &State_659360);
		inst->AddMethod(0x556, &Handler_659170, &State_659370);
		inst->AddLocal(&Handler_659170, nullptr);
		inst->CalculateSize();
		return inst;
	};
};

default_cutscene::Create();
