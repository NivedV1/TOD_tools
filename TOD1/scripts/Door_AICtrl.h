class Door_AICtrl : public Scriptbaked
{
public:
	//  Purpose: native @0x62E1B0 flag helper (cdecl (thread, pair)
	//  with pair={nodeWord, maskWord}): when pair[0] is non-null,
	//  node SetFlags((flags & ~mask) & 0xFFF) via @0x500BE0
	//  (Node::SetFlags thunk; bird_root Helper_62E140 sibling,
	//  camera_sound_ctrl Helper_62E1B0 precedent). Called by
	//  State_67FD10 on this node with mask 2 under CommonScriptNode.
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		const uint32_t mask = pair[1];
		target->SetFlags((int)((target->m_Flags.m_Flags & ~mask) & 0xFFF));
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (passenger/missing properties leave zero; camera_system
	//  PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: park thread handler @0x67FCA0 (field_60; thread
	//  handler for methods 0x13B/0x13C/0x161): park variant with NO
	//  AdjustStackSize on state 0, states 1/2 gate
	//  PopFromStackAndSetCurrent(2) @48E8F0 on thread+0x3C, NO
	//  stack-size decrement on any pop path, and the park epilogue
	//  (state=1, Sleeping set / SleepRealTime cleared, GetSceneTime
	//  @48CD00, sleep deadline -1) of Lever_Root Handler_728D10.
	//  Gate -1 / default pops the callstack (@48E470); gate 1 plain.
	static void Handler_67FCA0(ScriptThread* thread)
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

	//  Purpose: thread handler @0x680590 (local handler thread for
	//  method 0x19F): state 0 with params+0x0C == 0 parks in the
	//  state=3 / SetSleepTime(-1.0f, false) epilogue; otherwise it
	//  journals _86B4B0(9), latches CommonScriptNode params[0x84]
	//  into params+0x28, sets state=1 and PushToCallStack(@48E700)
	//  @0x680030 with arg0=0, node=thisNode and dummy
	//  *(void**)0xA3B864 (GlobalScriptsArray[48], resolved native-
	//  style at the push site). States 1/2 gate pop(2), states 3/4
	//  gate pop(4); gate -1/default pops the callstack (@48E470, no
	//  decrement), gate 1 plain-returns, every other gate result
	//  falls into the epilogue above.
	static void Handler2_680590(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			if (parameters[0x0C / sizeof(uint32_t)] == 0)
				goto EPILOGUE;
			{
				const uint32_t common84 = CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)];
				node->_86B4B0(9);
				parameters[0x28 / sizeof(uint32_t)] = common84;
				thread->GetCurrentStackElement()->m_Current = 1;
				thread->PushToCallStack(&Local_680030, 0, node,
				                        (void*)GlobalScriptsArray[48]);
				return;
			}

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

		case 3:
		case 4:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(4);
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

	EPILOGUE:
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: door-check local @0x680030 (registered as tTRUTH
	//  [A3CEC4] and tVECTOR [A3CEB4]): 10-state machine (jump table
	//  @0x680564) that validates the params+0x10 node's parent,
	//  latches params+0x28, then either converts the params+0x28
	//  node's world position into the params+0x10 parent's local
	//  space (@88C960 ConvertFromWorldSpace wrapper on the parent,
	//  slots 1..3) and triggers global 0x2B8/0x2BB by the sign of
	//  slot 3, or (path B / params+0x1C switch) triggers the same
	//  globals with variants selected by params+0x1C (1|3 vs other),
	//  params+0x20 set 0/1 and the unordered (NaN) test on
	//  params+0x24. Each entry state 1..9 re-enters at its mid-body
	//  gate; gates pop(1..9), gate -1 pops out through the shared
	//  exit (stack size -= 4, PopFromCallstack @48E470), gate 1
	//  plain-returns, and the tails journal _86B4B0(8) and store
	//  params+0x24 = 1.0f (@0x680436) or 0.0f (@0x6804A3/@0x680505)
	//  before that exit. Trigger arg buffers are
	//  {params+0x08, params+0x14f, params+0x18f, ...} on the
	//  params+0x10 node (@86A340); the path-A buffer appends
	//  {0, finalFlag} (slots 1..3 are stored into it natively and
	//  then overwritten, slot 3 surviving only as the compare).
	//  Null guards on the latched/params+0x10 nodes are port-side
	//  (native dereferences them unchecked once slot 0 passes).
	static void Local_680030(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		const float param24 = *(float*)&parameters[0x24 / sizeof(uint32_t)];
		const int state = thread->GetCurrentStackElement()->m_Current;
		const bool unordered = (param24 != param24);

		if (state < 0 || state > 9)
			goto POP_EXIT;
		switch (state)
		{
		case 0: goto STATE0;
		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4: goto GATE4;
		case 5: goto GATE5;
		case 6: goto GATE6;
		case 7: goto GATE7;
		case 8: goto GATE8;
		case 9: goto GATE9;
		default: goto POP_EXIT;
		}

	STATE0:
		thread->AdjustStackSize(4);
		thread->CurrentLocalSlot(0) = 1;
		{
			Node* param10Node = (Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)];
			if (!param10Node || !param10Node->m_Parent)
				thread->CurrentLocalSlot(0) = 0;
		}
		if (parameters[0x28 / sizeof(uint32_t)] == 0)
		{
			node->_86B4B0(9);
			parameters[0x28 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)node;
		}
		if (thread->CurrentLocalSlot(0) == 0)
			goto POP_EXIT;
		if (parameters[0x1C / sizeof(uint32_t)] != 0)
			goto SWITCH_1C;
		if (unordered)
			goto PATH_B;
		{
			//  Ordered path A: world pos of the params+0x28 node
			//  (@88CA80) converted from world space on the
			//  params+0x10 node's parent (@88C960 wrapper ->
			//  ConvertFromWorldSpace) into slots 1..3.
			Node* latchNode = (Node*)(uintptr_t)parameters[0x28 / sizeof(uint32_t)];
			Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (latchNode)
				latchNode->GetWorldPos(worldPos);
			Node* param10Node = (Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)];
			Vector4f converted(0.0f, 0.0f, 0.0f, 0.0f);
			if (param10Node && param10Node->m_Parent)
				param10Node->m_Parent->ConvertFromWorldSpace(converted, worldPos);
			*(float*)&thread->CurrentLocalSlot(1) = converted.x;
			*(float*)&thread->CurrentLocalSlot(2) = converted.y;
			*(float*)&thread->CurrentLocalSlot(3) = converted.z;
		}

	GATE1:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(7);
		parameters[0x20 / sizeof(uint32_t)] = 0;
		if (!(*(float*)&thread->CurrentLocalSlot(3) > 0.0f))
			goto TRIG_A_2BB;
		goto TRIG_A_2B8;

	TRIG_A_2B8:
		{
			int buf[5] = {(int)parameters[0x08 / sizeof(uint32_t)],
			              (int)parameters[0x14 / sizeof(uint32_t)],
			              (int)parameters[0x18 / sizeof(uint32_t)], 0, 1};
			Node* trigNode = (Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)];
			if (trigNode)
				trigNode->TriggerGlobalScript(0x2b8, buf);
		}
		goto GATE2;

	TRIG_A_2BB:
		{
			int buf[5] = {(int)parameters[0x08 / sizeof(uint32_t)],
			              (int)parameters[0x14 / sizeof(uint32_t)],
			              (int)parameters[0x18 / sizeof(uint32_t)], 0, -1};
			Node* trigNode = (Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)];
			if (trigNode)
				trigNode->TriggerGlobalScript(0x2bb, buf);
		}
		goto GATE3;

	GATE2:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto TAIL_ZERO;

	GATE3:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto TAIL_ZERO;

	PATH_B:
		node->_86B4B0(7);
		parameters[0x20 / sizeof(uint32_t)] = 1;
		if (!(param24 > 0.0f))
			goto PATH_B_2BB;
		goto PATH_B_2B8;

	PATH_B_2B8:
		{
			int buf[4] = {(int)parameters[0x08 / sizeof(uint32_t)],
			              (int)parameters[0x14 / sizeof(uint32_t)],
			              (int)parameters[0x18 / sizeof(uint32_t)], -1};
			Node* trigNode = (Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)];
			if (trigNode)
				trigNode->TriggerGlobalScript(0x2b8, buf);
		}
		goto GATE4;

	PATH_B_2BB:
		{
			int buf[4] = {(int)parameters[0x08 / sizeof(uint32_t)],
			              (int)parameters[0x14 / sizeof(uint32_t)],
			              (int)parameters[0x18 / sizeof(uint32_t)], 1};
			Node* trigNode = (Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)];
			if (trigNode)
				trigNode->TriggerGlobalScript(0x2bb, buf);
		}
		goto GATE5;

	GATE4:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto TAIL_ZERO;

	GATE5:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto TAIL_ZERO;

	SWITCH_1C:
		if ((int)parameters[0x1C / sizeof(uint32_t)] == 1 ||
		    (int)parameters[0x1C / sizeof(uint32_t)] == 3)
			goto BR_13;
		goto BR_OTHER;

	BR_13:
		if (unordered)
			goto BR13_UNORD;
		goto BR13_ORD;

	BR13_ORD:
		node->_86B4B0(7);
		parameters[0x20 / sizeof(uint32_t)] = 0;
		{
			int buf[4] = {(int)parameters[0x08 / sizeof(uint32_t)],
			              (int)parameters[0x14 / sizeof(uint32_t)],
			              (int)parameters[0x18 / sizeof(uint32_t)], 1};
			Node* trigNode = (Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)];
			if (trigNode)
				trigNode->TriggerGlobalScript(0x2b8, buf);
		}
		goto GATE6;

	BR13_UNORD:
		node->_86B4B0(7);
		parameters[0x20 / sizeof(uint32_t)] = 1;
		{
			int buf[4] = {(int)parameters[0x08 / sizeof(uint32_t)],
			              (int)parameters[0x14 / sizeof(uint32_t)],
			              (int)parameters[0x18 / sizeof(uint32_t)], -1};
			Node* trigNode = (Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)];
			if (trigNode)
				trigNode->TriggerGlobalScript(0x2b8, buf);
		}
		goto GATE7;

	GATE6:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(6);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto TAIL_ONE;

	GATE7:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(7);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto TAIL_ZERO;

	BR_OTHER:
		if (unordered)
			goto OTHER_UNORD;
		goto OTHER_ORD;

	OTHER_ORD:
		node->_86B4B0(7);
		parameters[0x20 / sizeof(uint32_t)] = 0;
		{
			int buf[4] = {(int)parameters[0x08 / sizeof(uint32_t)],
			              (int)parameters[0x14 / sizeof(uint32_t)],
			              (int)parameters[0x18 / sizeof(uint32_t)], -1};
			Node* trigNode = (Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)];
			if (trigNode)
				trigNode->TriggerGlobalScript(0x2bb, buf);
		}
		goto GATE8;

	OTHER_UNORD:
		node->_86B4B0(7);
		parameters[0x20 / sizeof(uint32_t)] = 1;
		{
			int buf[4] = {(int)parameters[0x08 / sizeof(uint32_t)],
			              (int)parameters[0x14 / sizeof(uint32_t)],
			              (int)parameters[0x18 / sizeof(uint32_t)], 1};
			Node* trigNode = (Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)];
			if (trigNode)
				trigNode->TriggerGlobalScript(0x2bb, buf);
		}
		goto GATE9;

	GATE8:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(8);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto TAIL_ONE;

	GATE9:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(9);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto TAIL_ZERO;

	TAIL_ONE:
		node->_86B4B0(8);
		*(float*)&parameters[0x24 / sizeof(uint32_t)] = 1.0f;
		goto POP_EXIT;

	TAIL_ZERO:
		//  @0x6804A3 (and the @0x680505 journal-8 tail, whose slot
		//  buffer stores are dead natively): params+0x24 = 0.0f.
		node->_86B4B0(8);
		*(float*)&parameters[0x24 / sizeof(uint32_t)] = 0.0f;
		goto POP_EXIT;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13B (@0x67FD10): journals
	//  _86B4B0(9), zeroes params+0x28, then polls the parent node
	//  ([node+0x40]) in journal order: prop 0x67C (@86A6A0) -> (1)
	//  params+0x08; prop 0x9B0 -> (2) params+0x0C; prop 0x11
	//  (@869E80) -> (3) params+0x10; prop 0x9AA -> (6) params+0x1C.
	//  If that last poll is 0: prop 5 (@869E80) -> (4) params+0x14 =
	//  outFloat * 0.0055555556900799274f ([0x9BF974]); a negative
	//  product re-journals (4), negates it by -1.0f ([0x9B3364]),
	//  journals (0) and sets params+0x04 = -1. Else prop 6 ->
	//  (4) params+0x14 = outFloat * 0.01f ([0x9B342C]). Tail: prop
	//  0x9C8 -> (5) params+0x18 (float); prop 0x9C2 != 1 -> (6)
	//  params+0x1C = 1; SetPos (@88D6C0) zero vec4 ([0x9B7084..90]
	//  all-zero constants) on this node, SetOrient (@88DB20) with
	//  Common params+0x2C vec4 on this node, Helper_62E1B0
	//  ({node, 2}) under CommonScriptNode, then Decrease regular
	//  call. (Null guard on the parent is port-side; native polls
	//  it unchecked.)
	static void State_67FD10(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* parent = node->m_Parent;
		uint32_t out = 0;

		node->_86B4B0(9);
		parameters[0x28 / sizeof(uint32_t)] = 0;

		out = 0;
		if (parent)
			parent->GetScriptEntityPropertyValue(0x67c, (uint8_t*)&out);
		node->_86B4B0(1);
		parameters[0x08 / sizeof(uint32_t)] = out;

		out = 0;
		if (parent)
			parent->GetScriptEntityPropertyValue(0x9b0, (uint8_t*)&out);
		node->_86B4B0(2);
		parameters[0x0C / sizeof(uint32_t)] = out;

		PollWord_869E80(parent, 0x11, out);
		node->_86B4B0(3);
		parameters[0x10 / sizeof(uint32_t)] = out;

		out = 0;
		if (parent)
			parent->GetScriptEntityPropertyValue(0x9aa, (uint8_t*)&out);
		node->_86B4B0(6);
		parameters[0x1C / sizeof(uint32_t)] = out;

		if (out == 0)
		{
			PollWord_869E80(parent, 5, out);
			node->_86B4B0(4);
			const float product = *(float*)&out * 0.0055555556900799274f;
			*(float*)&parameters[0x14 / sizeof(uint32_t)] = product;
			if (product < 0.0f)
			{
				node->_86B4B0(4);
				*(float*)&parameters[0x14 / sizeof(uint32_t)] =
					*(float*)&parameters[0x14 / sizeof(uint32_t)] * -1.0f;
				node->_86B4B0(0);
				parameters[0x04 / sizeof(uint32_t)] = (uint32_t)-1;
			}
		}
		else
		{
			PollWord_869E80(parent, 6, out);
			node->_86B4B0(4);
			*(float*)&parameters[0x14 / sizeof(uint32_t)] =
				*(float*)&out * 0.01f;
		}

		out = 0;
		if (parent)
			parent->GetScriptEntityPropertyValue(0x9c8, (uint8_t*)&out);
		node->_86B4B0(5);
		*(float*)&parameters[0x18 / sizeof(uint32_t)] = *(float*)&out;

		out = 0;
		if (parent)
			parent->GetScriptEntityPropertyValue(0x9c2, (uint8_t*)&out);
		if (out != 1)
		{
			node->_86B4B0(6);
			parameters[0x1C / sizeof(uint32_t)] = 1;
		}

		{
			Vector4f zeroPos(0.0f, 0.0f, 0.0f, 0.0f);
			node->SetPos(zeroPos);
		}
		{
			uint32_t orientWords[4] = {0, 0, 0, 0};
			if (CommonScriptNode && CommonScriptNode->m_Parameters)
				for (int i = 0; i < 4; ++i)
					orientWords[i] = CommonScriptNode->m_Parameters[(0x2C / sizeof(uint32_t)) + i];
			node->SetOrient(*reinterpret_cast<Orientation*>(orientWords));
		}

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 2};
		Helper_62E1B0(thread, pair);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x67FFA0): clears
	//  params+0x28 through ClearNodePairIfTaggedForUnload (@629490,
	//  pair {slot, params+0x28}) under CommonScriptNode, journals
	//  _86B4B0(9) and stores the cleared word back; unless the
	//  thread gained a callstack ref meanwhile (thread+0x3C), the
	//  same pair treatment on params+0x08 with journal (1). Ends
	//  with DecreaseStateMessageCount (regular call).
	static void State_67FFA0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		uint32_t pair[2] = {0, parameters[0x28 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(9);
		parameters[0x28 / sizeof(uint32_t)] = pair[0];

		if (!thread->HasCallStackRef())
		{
			pair[0] = 0;
			pair[1] = parameters[0x08 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(1);
			parameters[0x08 / sizeof(uint32_t)] = pair[0];
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x6806C0):
	//  StoreMethodInformation(@48CE10 field_4=0) pairing @0x67FCA0
	//  -> @0x680590 on the current node, a5 = *(void**)0xA3B864
	//  (GlobalScriptsArray[48]) resolved via GetGlobalScriptByName
	//  (bird_root precedent); Decrease tail call.
	static void State_6806C0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_67FCA0, 0, &Handler2_680590,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("Door_AICtrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19F (@0x680670, thread
	//  @0x680590): journals _86B4B0(9) on the current node, stores
	//  *(int*)args into params+0x28, then
	//  StoreMethodInformation(@48CE10 field_4=0) pairing @0x680590
	//  -> @0x680030 on the current node with a5 = *(void**)0xA3B864
	//  (GlobalScriptsArray[48]) via GetGlobalScriptByName; Decrease
	//  tail call.
	static void State_680670(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(9);
		parameters[0x28 / sizeof(uint32_t)] = (uint32_t)*(const int*)args;
		thread->StoreMethodInformation(&Handler2_680590, 0, &Local_680030,
		                               node,
		                               Scriptbaked::GetGlobalScriptByName("Door_AICtrl"));
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Door_AICtrl", "Node", false, true);
		
		inst->AddMember(0x995, (char*)"1", 0);
		inst->AddMember(0x67c, nullptr, 0);
		inst->AddMember(0x9b0, nullptr, 0);
		inst->AddMember(0xf5, nullptr, 0);
		inst->AddMember(0x9c7, nullptr, 0);
		inst->AddMember(0x9c8, nullptr, 0);
		inst->AddMember(0x9aa, nullptr, 0);
		inst->AddMember(0x90f, (char*)"true", 0);
		inst->AddMember(0x9b9, (char*)"0.000000", 0);
		inst->AddMember(0x9c9, nullptr, 0);
		//  *(inst+0x60) = @0x67FCA0 (store @0x68073B).
		inst->SetField60(&Handler_67FCA0);

		//  Method registrations in @0x6807DD (AddMethod @48A690):
		//  0x13B (thread @67FCA0, state @67FD10), 0x13C (thread
		//  @67FCA0, state @67FFA0), 0x161 (thread @67FCA0, state
		//  @6806C0), 0x19F (thread @680590, state @680670).
		//  All 4 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_67FCA0, &State_67FD10);
		inst->AddMethod(0x13c, &Handler_67FCA0, &State_67FFA0);
		inst->AddMethod(0x161, &Handler_67FCA0, &State_6806C0);
		inst->AddMethod(0x19f, &Handler2_680590, &State_680670);

		//  Local registrations in @0x68083E..876 (AddLocal @48A700):
		//  (@67FCA0, null), (@680590, null), (@680030, tTRUTH
		//  [A3CEC4]), (@680030, tVECTOR [A3CEB4]).
		inst->AddLocal(&Handler_67FCA0, nullptr);
		inst->AddLocal(&Handler2_680590, nullptr);
		inst->AddLocal(&Local_680030, tTRUTH);
		inst->AddLocal(&Local_680030, tVECTOR);
		
		inst->CalculateSize();
		
		return inst;
	};
};

Door_AICtrl::Create();