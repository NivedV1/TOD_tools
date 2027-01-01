// Trigger_Root_ZAP script class. Native ctor @0x8007B0: Scriptbaked
// ctor 0x48A530 ("Trigger_Root_ZAP", "Node", 0, 0),
// field_60 = 0x800650, 2 AddMember calls (native order),
// 2 AddMethod calls (push order state, thread, id) and
// 1 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x204: thread 0x800650, state 0x800770
//   method 0x205: thread 0x800650, state 0x800790
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x800650.
class Trigger_Root_ZAP : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x800650 when park-shaped,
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

	//  Purpose: park field_60 and thread handler and local proc @0x800650 (methods 0x204, 0x205). Native body is the shared park shape; body in ParkHandler.
	static void Handler_800650(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: paired state for method 0x204 (@0x800770, objdump):
	//  runs Helper_8006C0(thread, 0), then tail decrease
	//  (@0x48CD50).
	static void State_800770(ScriptThread* thread, void*)
	{
		Helper_8006C0(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x205 (@0x800790, objdump):
	//  byte-identical to State_800770: runs Helper_8006C0(thread,
	//  0), then tail decrease (@0x48CD50).
	static void State_800790(ScriptThread* thread, void*)
	{
		Helper_8006C0(thread);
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

	//  Purpose: AddScriptProperty (@0x869EA0) with null guards;
	//  stores one dword property on the target node.
	static void AddProp869EA0(Node* node, uint32_t propertyIndex, int value)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptPropertyWord(propertyIndex, (const uint32_t)value);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: ZAP helper @0x8006C0 (cdecl (thread, 0); called by
	//  states 0x800770/0x800790): resolves the CacheScriptNode
	//  params+0x264 node, journals _86B4B0(1) on the current node,
	//  mirrors current params+0x08/+0x04 onto that node's
	//  params+0x30 object as script properties 0x4C/0x4B
	//  (AddScriptProperty @0x869EA0), journals _86B4B0(0x12) on it
	//  and stores 8 into its params+0x50, then sends script -13
	//  (@0x869E60) to the CacheScriptNode params+0x254 node. Null
	//  guards are port-side (native dereferences directly).
	static void Helper_8006C0(ScriptThread*)
	{
		Node* const current = ScriptThread::CurrentScriptNode;
		Node* const target = ParamNode(CacheScriptNode, 0x264);
		Node* const target30 = ParamNode(target, 0x30);
		if (current)
			current->_86B4B0(1);
		AddProp869EA0(target30, 0x4C, (int)ParamWord(current, 0x08));
		AddProp869EA0(target30, 0x4B, (int)ParamWord(current, 0x04));
		if (target)
		{
			target->_86B4B0(0x12);
			if (target->m_Parameters)
				target->m_Parameters[0x50 / sizeof(uint32_t)] = 8;
		}
		SendScript869E60(ParamNode(CacheScriptNode, 0x254), -13, nullptr);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Root_ZAP", "Node", false, false);

		//  *(inst+0x60) = 0x800650 (native ctor).
		inst->SetField60(&Handler_800650);

		inst->AddMember(0x7f7, (char*)"0", 0);
		inst->AddMember(0x7f8, nullptr, 0);

		inst->AddMethod(0x204, &Handler_800650, &State_800770);
		inst->AddMethod(0x205, &Handler_800650, &State_800790);

		inst->AddLocal(&Handler_800650, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Root_ZAP::Create();
