// Trigger_Condition_Mission script class. Native ctor @0x7F8FC0: Scriptbaked
// ctor 0x48A530 ("Trigger_Condition_Mission", "Node", 0, 1),
// field_60 = 0x7F8D10, 7 AddMember calls (native order),
// 5 AddMethod calls (push order state, thread, id) and
// 2 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x7F8D10, state 0x7F8F10
//   method 0x13c: thread 0x7F8D10, state 0x7F8D80
//   method 0x13e: thread 0x7F8D10, state 0x7F8DF0
//   method 0x1e7: thread 0x7F8D10, state 0x7F8DE0
//   method 0x216: thread 0x7F8D10, state 0x7F8F70
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x7F8D10.
class Trigger_Condition_Mission : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x7F8D10 when park-shaped,
	//  plus any byte-identical siblings): state 0 falls through,
	//  states 1/2 pop-wait via @48E8F0(2) (-1 pops the callstack,
	//  1 returns), any other state pops the callstack; park
	//  epilogue state=1, sleep flags, scene-time read, sleep-until
	//  -1 (HUD_menues Handler_6D8360 shape, same as
	//  Trigger_Root_Menu::ParkHandler).
	static void ParkHandler(ScriptThread* thread)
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

	//  Purpose: park field_60 and thread handler and local proc @0x7F8D10 (methods 0x13b, 0x13c, 0x13e, 0x1e7, 0x216). Native body is the shared park shape; body in ParkHandler.
	static void Handler_7F8D10(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: mission local proc @0x7F8E20 (AddLocal proc;
	//  transition target of State_7F8F70): 2-state machine.
	//  State 0 journals 4, sets params+0x14 = 1, triggers
	//  global script 0x219 (@0x86A340) on the node+0x40 object
	//  with {this node, 0}, then falls into the state-1 gate.
	//  State 1 gates pop(1) (PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists; -1 and any
	//  other result pop the callstack, 1 returns cleanly).
	static void Handler_7F8E20(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			if (!node || !node->m_Parameters)
			{
				thread->PopFromCallstack();
				return;
			}
			node->_86B4B0(4);
			node->m_Parameters[0x14 / sizeof(uint32_t)] = 1;
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			int buf[2] = { (int)(uintptr_t)node, 0 };
			Trig86A340(node40, 0x219, buf);
			break;
		}

		case 1:
			break;

		default:
			thread->PopFromCallstack();
			return;
		}
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(1);
			if (result == 1)
				return;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13B (@0x7F8F10,
	//  objdump): journals 4, zeroes params+0x14 (journal 5),
	//  copies params+0x10 into params+0x18, journals 6,
	//  stores the CacheScriptNode params+0x25C word into
	//  params+0x1C; tail decrease (@0x48CD50).
	static void State_7F8F10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(4);
			params[0x14 / sizeof(uint32_t)] = 0;
			node->_86B4B0(5);
			params[0x18 / sizeof(uint32_t)] = params[0x10 / sizeof(uint32_t)];
			node->_86B4B0(6);
			params[0x1C / sizeof(uint32_t)] = ParamWord(CacheScriptNode, 0x25C);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7F8D80,
	//  objdump): clears params+0x1C through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (journal 6), writing pair[0] back;
	//  tail decrease (@0x48CD50).
	static void State_7F8D80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		uint32_t pair[2] = {0, params[0x1C / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(6);
		params[0x1C / sizeof(uint32_t)] = pair[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x7F8DF0,
	//  objdump): journals 4 on this node, zeroes
	//  params+0x14; tail decrease (@0x48CD50).
	static void State_7F8DF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(4);
			node->m_Parameters[0x14 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7F8DE0,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	//  Verified faithful: native @0x7f8de0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7F8DE0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x216 (@0x7F8F70,
	//  objdump): when ArgWord(args) == CacheScriptNode
	//  params+0x25C word and args word 1 == params+0x10 word,
	//  stores method information pairing Handler_7F8D10 ->
	//  Handler_7F8E20 on this node with
	//  GlobalScriptsArray[167] (@0xA3BA40) via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7F8F70(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && args &&
		    ArgWord(args) == ParamWord(CacheScriptNode, 0x25C) &&
		    ((const uint32_t*)args)[1] == node->m_Parameters[0x10 / sizeof(uint32_t)])
		{
			thread->StoreMethodInformation(&Handler_7F8D10, 0, &Handler_7F8E20,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[167]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: read one parameters word (byte offset) of a node;
	//  zero when the node or its parameters are missing (port
	//  guard; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset; nullptr when the slot holds no plausible node
	//  pointer (template slots can still hold serialized ids;
	//  Node::TriggerGlobalScript guard precedent).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		Node* result = (Node*)(uintptr_t)ParamWord(node, byteOffset);
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: first args word of a method call (zero for null
	//  args; native dereferences directly).
	static uint32_t ArgWord(void* args) { return args ? *(const uint32_t*)args : 0; }

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies (see Node.cpp).
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: mission pair helper @0x7F8E20 is referenced by
	//  State_7F8F70's transition store; its body is the
	//  Handler_7F8E20 stub replacement in this file.

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Condition_Mission", "Node", false, true);

		//  *(inst+0x60) = 0x7F8D10 (native ctor).
		inst->SetField60(&Handler_7F8D10);

		inst->AddMember(0x373, (char*)"12", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0x85d, nullptr, 0);
		inst->AddMember(0x835, (char*)"7", 0);
		inst->AddMember(0x833, nullptr, 0);
		inst->AddMember(0x834, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);

		inst->AddMethod(0x13b, &Handler_7F8D10, &State_7F8F10);
		inst->AddMethod(0x13c, &Handler_7F8D10, &State_7F8D80);
		inst->AddMethod(0x13e, &Handler_7F8D10, &State_7F8DF0);
		inst->AddMethod(0x1e7, &Handler_7F8D10, &State_7F8DE0);
		inst->AddMethod(0x216, &Handler_7F8D10, &State_7F8F70);

		inst->AddLocal(&Handler_7F8D10, nullptr);
		inst->AddLocal(&Handler_7F8E20, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Condition_Mission::Create();
