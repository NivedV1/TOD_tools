class database_subtarget : public Scriptbaked
{
public:
	//  Purpose: read one parameter word by byte offset from a
	//  node's m_Parameters (native dereferences unchecked; the
	//  null guards here are port-side).
	static uint32_t ParamWord(Node* node, unsigned byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: node-pointer parameter word by byte offset.
	static Node* ParamNode(Node* node, unsigned byteOffset)
	{
		return (Node*)(uintptr_t)ParamWord(node, byteOffset);
	}

	//  Purpose: park thread handler for the database_subtarget
	//  data script (subtarget record: a target-mode word at
	//  params+0x04 selects the subtarget node stored at
	//  params+0x10, and methods 0x2CD/0x2E1 compute a world-space
	//  offset from it). Handler @0x6520F0 (field_60; thread
	//  handler for methods 0x13A/0x13C/0x2CD/0x2E1; objdump):
	//  state 0 parks straight away (no AdjustStackSize), states
	//  1/2 gate PopFromStackAndSetCurrent(2) @48E8F0 when a saved
	//  callstack ref exists (-1 -> release via PopFromCallstack
	//  @48E470 with no stack-size decrement, 1 -> plain return),
	//  any other state releases the same way. Park epilogue:
	//  state=1, Sleeping set / SleepRealTime cleared, scene time
	//  read @48CD00, sleep until -1 (HUD_mission Handler_6D8660
	//  shape).
	static void Handler_6520F0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13C (@0x652160,
	//  objdump): builds pair = {0, params+0x10 word} under
	//  CommonScriptNode (CurrentScriptNode left set to Common,
	//  as native), clears pair[0] when the pair[1] node is
	//  tagged for unload (ClearNodePairIfTaggedForUnload
	//  @629490), journals _86B4B0(3) on the current node and
	//  stores pair[0] back to params+0x10; when the thread has
	//  no saved callstack ref and the result is null, journals
	//  3 again and stores the current node itself into
	//  params+0x10. Tail: DecreaseStateMessageCount @48CD50.
	static void State_652160(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		uint32_t pair[2] = {0, parameters[0x10 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(3);
		parameters[0x10 / sizeof(uint32_t)] = pair[0];

		if (!thread->HasCallStackRef() && pair[0] == 0)
		{
			node->_86B4B0(3);
			parameters[0x10 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)node;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x6521D0,
	//  objdump): selects the subtarget node by the mode word
	//  at params+0x04 into params+0x10, journaling _86B4B0(3)
	//  on the current node in every branch: mode 0 stores the
	//  current node itself; mode 1 stores its parent
	//  (node+0x40); modes 2/3 run FindNode_Impl @88EB60 on the
	//  grandparent (parent's parent) for "Spine2"/"Head" and
	//  store the result (bailing to the Decrease tail when the
	//  thread gained a saved callstack ref). Common epilogue:
	//  a null params+0x10 is replaced by the current node
	//  (journal 3 again), then DecreaseStateMessageCount.
	//  The grandparent null guard is port-side (native
	//  dereferences directly).
	static void State_6521D0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		const uint32_t mode = parameters[0x04 / sizeof(uint32_t)];

		if (mode == 0)
		{
			node->_86B4B0(3);
			parameters[0x10 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)node;
		}
		else if (mode == 1)
		{
			Node* parent = node->m_Parent;
			node->_86B4B0(3);
			parameters[0x10 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)parent;
		}
		else if (mode == 2 || mode == 3)
		{
			const char* name = (mode == 2) ? "Spine2" : "Head";
			Node* grandparent = node->m_Parent ? node->m_Parent->m_Parent : nullptr;
			int findArgs[2] = {0, (int)(uintptr_t)name};
			if (grandparent)
				grandparent->FindNode_Impl(findArgs);
			node->_86B4B0(3);
			parameters[0x10 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		if (parameters[0x10 / sizeof(uint32_t)] == 0)
		{
			node->_86B4B0(3);
			parameters[0x10 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)node;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: shared world-offset computation of methods
	//  0x2E1/0x2CD (objdump blocks @0x652280/@0x652480): vecA =
	//  GetWorldPos @88CA80 on the params+0x10 target node,
	//  vecB = GetPos @483620 on the current node, conv =
	//  ConvertDirectionToWorldSpace @88C9C0 of vecB on the
	//  current node's parent (node+0x40); returns vecA + conv
	//  (xyz). Null guards are port-side (native dereferences
	//  the target and parent directly); the conv argument
	//  layout {out xyz, in xyz} follows the
	//  character_action_ctrl precedent (float bits carried in
	//  int words).
	static void SubtargetWorldOffset(Node* node, float outSum[3])
	{
		outSum[0] = outSum[1] = outSum[2] = 0.0f;
		Vector4f vecA;
		if (Node* target = ParamNode(node, 0x10))
			target->GetWorldPos(vecA);
		Vector4f vecB;
		node->GetPos(vecB);
		int conv[6] = {0, 0, 0,
		               *(const int*)&vecB.x, *(const int*)&vecB.y, *(const int*)&vecB.z};
		if (node->m_Parent)
			node->m_Parent->ConvertDirectionToWorldSpace(conv);
		outSum[0] = vecA.x + *(const float*)&conv[0];
		outSum[1] = vecA.y + *(const float*)&conv[1];
		outSum[2] = vecA.z + *(const float*)&conv[2];
	}

	//  Purpose: paired state for method 0x2E1 (@0x652280,
	//  objdump): computes SubtargetWorldOffset, then fires
	//  TriggerScript(0x32, 0x32, buf) @86A2B0 on the current
	//  node with buf = {sum.x, sum.y, sum.z, params+0x08 float
	//  word, 1, 10} (float bits carried in words, as native
	//  stacks them). Tail: DecreaseStateMessageCount.
	static void State_652280(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		float sum[3];
		SubtargetWorldOffset(node, sum);
		uint32_t buf[6] = {
			*(const uint32_t*)&sum[0], *(const uint32_t*)&sum[1],
			*(const uint32_t*)&sum[2], node->m_Parameters[0x08 / sizeof(uint32_t)], 1, 10};
		node->TriggerScript(0x32, 0x32, (const uint8_t*)buf);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2CD (@0x652480,
	//  objdump): computes SubtargetWorldOffset, journals
	//  _86B4B0(4) on the current node, stores the sum xyz as
	//  floats into params+0x14/+0x18/+0x1C; then, when the
	//  thread has no saved callstack ref, journals _86B4B0(5)
	//  and sets params+0x20 = 1 (the valid flag). Tail:
	//  DecreaseStateMessageCount.
	static void State_652480(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		float sum[3];
		SubtargetWorldOffset(node, sum);
		node->_86B4B0(4);
		parameters[0x14 / sizeof(uint32_t)] = *(const uint32_t*)&sum[0];
		parameters[0x18 / sizeof(uint32_t)] = *(const uint32_t*)&sum[1];
		parameters[0x1C / sizeof(uint32_t)] = *(const uint32_t*)&sum[2];

		if (!thread->HasCallStackRef())
		{
			node->_86B4B0(5);
			parameters[0x20 / sizeof(uint32_t)] = 1;
		}

		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_subtarget", "Node", false, false);
		inst->AddMember(0xa3f, (char*)"0", 0);
		inst->AddMember(0x16f, (char*)"1.000000", 0);
		inst->AddMember(0xa26, (char*)"false", 0);
		inst->AddMember(0xa40, nullptr, 0);
		inst->AddMember(0xa25, nullptr, 0);
		inst->AddMember(0xa2d, (char*)"false", 0);
		inst->SetField60(&Handler_6520F0);
		inst->AddMethod(0x13a, &Handler_6520F0, &State_6521D0);
		inst->AddMethod(0x13c, &Handler_6520F0, &State_652160);
		inst->AddMethod(0x2cd, &Handler_6520F0, &State_652480);
		inst->AddMethod(0x2e1, &Handler_6520F0, &State_652280);
		inst->AddLocal(&Handler_6520F0, nullptr);
		inst->CalculateSize();
		return inst;
	};
};

database_subtarget::Create();
