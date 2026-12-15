//  Ported from TOD-GOG.exe (objdump).
//  Ctor @0x7226F0; field_60 @0x7224D0; 4 members, 4 methods, 1 local,
//  5 distinct bodies (Handler_7224D0, State_722540, State_7225C0,
//  State_7226B0, State_7226D0) plus unregistered helper @0x7225F0.
//  Purpose: interest_point is a NodeSpatial marker script: its
//  0x13A/0x13E states snapshot a world position into params+0x0C
//  while raising the node's script priority and user-type bit 23,
//  its 0x1A0 state sets that bit only for arg 0x13, and its 0x340
//  state records an arg word and forwards it to the Cache-linked
//  node chain.
class interest_point : public Scriptbaked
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

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (LightFlashPlaceholder precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: park thread handler @0x7224D0 (field_60; thread
	//  handler for methods 0x13A/0x13E/0x1A0/0x340; objdump):
	//  state 0 falls straight into the park epilogue, states 1/2
	//  pop via @48E8F0(2) when a saved callstack ref exists, any
	//  other state pops the callstack. No AdjustStackSize and no
	//  stack-size decrement (HUD_mission Handler_6D8660 shape).
	static void Handler_7224D0(ScriptThread* thread)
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

	//  Purpose: snapshot helper @0x7225F0 (cdecl (thread, 0);
	//  called by State_7226B0/State_7226D0; objdump): raises the
	//  current node's script priority to 3 (@0x4A0C40) and sets
	//  user-type bit 23 (@0x48F390/@0x48F3A0 | 0x800000), then
	//  journals _86B4B0(2) and stores a vec3 into params+0x0C:
	//  the first child's world position (@0x88CA80 GetWorldPos on
	//  m_FirstChild at node+0x44) when a first child exists, else
	//  this node's ConvertToWorldSpace of (0,1,1) (@0x88C900
	//  wrapper over @0x88BDE0). Null guards are port-side.
	static void Helper_7225F0(ScriptThread*, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;

		node->SetScriptPriority(3);
		node->SetUserType((int)node->GetUserType() | 0x800000);

		Vector4f vec;
		if (node->m_FirstChild)
			node->m_FirstChild->GetWorldPos(vec);
		else
			node->ConvertToWorldSpace(vec, Vector4f(0.0f, 1.0f, 1.0f, 0.0f));

		node->_86B4B0(2);
		node->m_Parameters[0x0C / sizeof(uint32_t)] = *(const uint32_t*)&vec.x;
		node->m_Parameters[0x10 / sizeof(uint32_t)] = *(const uint32_t*)&vec.y;
		node->m_Parameters[0x14 / sizeof(uint32_t)] = *(const uint32_t*)&vec.z;
	}

	//  Purpose: paired state for method 0x340 (@0x722540,
	//  objdump): journals _86B4B0(3) on the current node, stores
	//  args[0] into params+0x18, clears user-type bit 23
	//  (GetUserType @0x48F390 & 0xFF7FFFFF -> SetUserType
	//  @0x48F3A0), then direct-sends script -6 (@0x869E60) with
	//  buffer {node, 0x13, params+0x18 float} to the node at
	//  Cache params+0x254 -> its params+0x50. Ends with
	//  DecreaseStateMessageCount (@0x48CD50).
	static void State_722540(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(3);
		const uint32_t argWord = *(const uint32_t*)args;
		params[0x18 / sizeof(uint32_t)] = argWord;

		node->SetUserType((int)node->GetUserType() & (int)~0x800000);

		uint32_t buffer[3] = {
			(uint32_t)(uintptr_t)node,
			0x13,
			params[0x18 / sizeof(uint32_t)]};
		Node* const cache254 = ParamNode(CacheScriptNode, 0x254);
		SendScript(ParamNode(cache254, 0x50), -6, buffer);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7225C0,
	//  objdump): when args[0] == 0x13, sets user-type bit 23 on
	//  the current node (GetUserType @0x48F390 | 0x800000 ->
	//  SetUserType @0x48F3A0); unconditionally ends with the
	//  DecreaseStateMessageCount tail (@0x48CD50).
	static void State_7225C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && args && *(const int*)args == 0x13)
			node->SetUserType((int)node->GetUserType() | 0x800000);

		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x7226B0,
	//  objdump): runs the snapshot Helper_7225F0(thread, 0),
	//  then the DecreaseStateMessageCount tail (@0x48CD50).
	static void State_7226B0(ScriptThread* thread, void*)
	{
		Helper_7225F0(thread, nullptr);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x7226D0,
	//  objdump): body identical to State_7226B0 (runs
	//  Helper_7225F0(thread, 0), then the Decrease tail).
	static void State_7226D0(ScriptThread* thread, void*)
	{
		Helper_7225F0(thread, nullptr);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("interest_point", "NodeSpatial", false, false);
		inst->AddMember(0x6a6, (char*)"0", 0);
		inst->AddMember(0xb1b, (char*)"2.000000", 0);
		inst->AddMember(0xb1c, nullptr, 0);
		inst->AddMember(0xb1d, (char*)"10.000000", 0);
		inst->SetField60(&Handler_7224D0);
		inst->AddMethod(0x13a, &Handler_7224D0, &State_7226B0);
		inst->AddMethod(0x13e, &Handler_7224D0, &State_7226D0);
		inst->AddMethod(0x1a0, &Handler_7224D0, &State_7225C0);
		inst->AddMethod(0x340, &Handler_7224D0, &State_722540);
		inst->AddLocal(&Handler_7224D0, nullptr);
		inst->CalculateSize();
		return inst;
	};
};

interest_point::Create();
