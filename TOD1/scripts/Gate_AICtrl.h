class Gate_AICtrl : public Scriptbaked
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

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (native passes a reused stack slot; camera_system
	//  PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll one property word (@0x86A6A0
	//  GetScriptEntityPropertyValue); out zeroed first (native
	//  passes a reused stack slot).
	static void PollWord_86A6A0(Node* node, int propertyId, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}

	//  Purpose: park thread handler @0x682730 (field_60; thread
	//  handler for methods 0x13A/0x13C/0x161): like Lever_Root's
	//  Handler_728D10 park variant, with NO AdjustStackSize on
	//  state 0 and NO stack-size decrement on the pop paths
	//  (states 1/2 gate PopFromStackAndSetCurrent(2) @48E8F0 on
	//  [thread+0x3C], -1 pops, 1 returns plain). Park epilogue
	//  (state=1, sleep flags, GetSceneTime @48CD00 discarded,
	//  deadline -1) shared by states 0 and the passing gates.
	static void Handler_682730(ScriptThread* thread)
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

	//  Purpose: dispatcher thread handler @0x683260 (thread handler
	//  for method 0x19F; jump table @0x683300 read from the exe:
	//  [0]=@0x68327D, [1]=[2]=@0x6832A7, [3]=[4]=@0x6832C3;
	//  state >4 pops). State 0: word at params+0x10 of the frame
	//  node; when non-zero, state=1 and
	//  PushToCallStack(@48E700, Local_682A70, 0, node,
	//  dummy=*(void**)0xA3B9E0) then return (no m_Parent test in
	//  the native code -- disasm @0x68327D-@0x683286 tests only
	//  the word). Dummy index is (0xA3B9E0-0xA3B7A4)/4 = 143
	//  against the GlobalScriptsArray base @A3B7A4. States 1/2
	//  gate pop(2), states 3/4 gate pop(4): -1 pops
	//  (PopFromCallstack @48E470, no decrement), 1 returns plain,
	//  otherwise (or no callstack ref) the epilogue runs:
	//  state=3 + SetSleepTime(-1.0f, false) @48F2E0 (imm BF800000).
	static void Handler_683260(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			Node* node = thread->GetCurrentStackElement()->m_NodePtr;
			const uint32_t word = (node && node->m_Parameters)
				? node->m_Parameters[0x10 / sizeof(uint32_t)]
				: 0;
			if (word)
			{
				thread->GetCurrentStackElement()->m_Current = 1;
				thread->PushToCallStack(&Local_682A70, 0, node,
				                        (void*)GlobalScriptsArray[143]);
				return;
			}
			break;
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

		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: tVECTOR local @0x682A70 (18-state machine; jump
	//  table @0x683218 read from the exe: [0]=@0x682AA6,
	//  [1]=@0x682B34 gate1, [2]=@0x682BF7 gate2, [3]=@0x682C60
	//  gate3, [4]=@0x683135 gate4, [5]=@0x683196 gate5,
	//  [6]=@0x682CE9 gate6, [7]=@0x682D42 gate7, [8]=@0x682D7D
	//  gate8, [9]=@0x682DD6 gate9, [10]=@0x682E4B gate10,
	//  [11]=@0x682EA4 gate11, [12]=@0x682EF5 gate12,
	//  [13]=@0x682F4E gate13, [14]=@0x682FB4 gate14,
	//  [15]=@0x68300D gate15, [16]=@0x683082 gate16,
	//  [17]=@0x6830D3 gate17; state >0x11 -> pop-exit).
	//  State 0: AdjustStackSize(3) @48E6A0, then dispatch on
	//  mode = params+0x2C (int) and f = params+0x34 (float;
	//  ucomiss/lahf idiom vs 0.0f [0x9B3490]: !=0 incl. NaN):
	//  mode 0/f==0 (path A): slots 0..2 = ConvertFromWorldSpace
	//  (@88C960 -> @88BC90, on the params+0x14 node, in = world
	//  pos @88CA80 of the CommonScriptNode params+0x84 node);
	//  gate1; _86B4B0(0xB); params+0x30 = 0; slot2 > 0
	//  (comiss/jbe: <=0 or NaN -> A2) selects A1/A2 below.
	//  Mode 0/f!=0 (path B, @0x682C8D; params+0x30 = 1 first):
	//  f > 0 (comiss) -> B1 else B2. Mode 1 (@0x682DE8; ebx=1):
	//  f==0 -> C1 (params+0x30 = 0), f!=0 -> C2 (params+0x30 = 1).
	//  Other modes (@0x682F60): f==0 -> D1 (params+0x30 = 0),
	//  f!=0 -> D2 (params+0x30 = 1). Every path journals
	//  _86B4B0(0xB) on the frame node before its first trigger.
	//  Triggers are TriggerGlobalScript (@86A340) pairs: first on
	//  the params+0x14 node with {params+0x08, X, params+0x24,
	//  flag} (X = params+0x1C, except C2's first trigger which
	//  natively reuses params+0x20 -- @0x682EBB), second on the
	//  params+0x18 node with {params+0x0C, params+0x20, Y, flag}
	//  (Y = params+0x24 in A1/A2, else params+0x28). Ids/flags:
	//  A1: (0x2B8,+1) then (0x2BB,-1), gates 2/3 -> epilogue-zero.
	//  A2: (0x2BB,-1) then (0x2B8,+1), gates 4/5 -> epilogue-zero.
	//  B1: (0x2B8,-1) then (0x2BB,+1), gates 6/7 -> epilogue-zero.
	//  B2: (0x2BB,+1) then (0x2B8,-1), gates 8/9 -> epilogue-zero.
	//  C1: (0x2B8,+1) then (0x2BB,-1), gates 10/11 -> epilogue-one.
	//  C2: (0x2B8,-1) then (0x2BB,+1), gates 12/13 -> epilogue-zero.
	//  D1: (0x2BB,-1) then (0x2B8,+1), gates 14/15 -> epilogue-one.
	//  D2: (0x2BB,+1) then (0x2B8,-1), gates 16/17 -> epilogue-zero.
	//  Epilogue-zero (@0x6830ED/@0x6831B8): _86B4B0(0xC),
	//  params+0x34 = 0.0f. Epilogue-one (@0x68302F): _86B4B0(0xC),
	//  params+0x34 = 1.0f ([0x9B33EC]). Both fall into the
	//  pop-exit @0x683100 (stack size -= 3 + PopFromCallstack);
	//  no state=3/sleep epilogue exists in this local. Gates:
	//  -1 -> pop-exit, 1 -> plain return, else continue.
	static void Local_682A70(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto gate = [&](int gateIndex) -> bool
		{
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(gateIndex);
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return false;
				}
				if (result == 1)
					return false;
			}
			return true;
		};
		auto trigA = [&](int scriptId, int secondOffset, int flag)
		{
			uint32_t buf[4] = {paramW(0x08), paramW(secondOffset),
			                   paramW(0x24), (uint32_t)flag};
			if (Node* target = ParamNode(node, 0x14))
				target->TriggerGlobalScript(scriptId, buf);
		};
		auto trigB = [&](int scriptId, int thirdOffset, int flag)
		{
			uint32_t buf[4] = {paramW(0x0C), paramW(0x20),
			                   paramW(thirdOffset), (uint32_t)flag};
			if (Node* target = ParamNode(node, 0x18))
				target->TriggerGlobalScript(scriptId, buf);
		};

		const int state = (int)thread->GetCurrentStackElement()->m_Current;
		int mode = 0;
		float f34 = 0.0f;
		if (state == 0)
		{
			thread->AdjustStackSize(3);
			mode = (int)paramW(0x2C);
			f34 = paramF(0x34);
			if (mode == 0 && !(f34 != 0.0f))
				goto PATH_A;
			if (mode == 0)
				goto PATH_B;
			if (mode == 1)
			{
				if (f34 != 0.0f)
					goto PATH_C2;
				goto PATH_C1;
			}
			if (f34 != 0.0f)
				goto PATH_D2;
			goto PATH_D1;
		}
		switch (state)
		{
		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4: goto GATE4;
		case 5: goto GATE5;
		case 6: goto GATE6;
		case 7: goto GATE7;
		case 8: goto GATE8;
		case 9: goto GATE9;
		case 10: goto GATE10;
		case 11: goto GATE11;
		case 12: goto GATE12;
		case 13: goto GATE13;
		case 14: goto GATE14;
		case 15: goto GATE15;
		case 16: goto GATE16;
		case 17: goto GATE17;
		default: goto POP_EXIT;
		}

	PATH_A:
		{
			Vector4f wp(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* common84 = ParamNode(CommonScriptNode, 0x84))
				common84->GetWorldPos(wp);
			Vector4f outPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* p14 = ParamNode(node, 0x14))
				p14->ConvertFromWorldSpace(outPos, wp);
			slotF(0) = outPos.x;
			slotF(1) = outPos.y;
			slotF(2) = outPos.z;
		}
	GATE1:
		if (!gate(1))
			return;
		node->_86B4B0(0xB);
		paramW(0x30) = 0;
		if (slotF(2) > 0.0f)
			goto A1;
		goto A2;
	A1:
		trigA(0x2B8, 0x1C, 1);
	GATE2:
		if (!gate(2))
			return;
		trigB(0x2BB, 0x24, -1);
	GATE3:
		if (!gate(3))
			return;
		goto EPI_ZERO;
	A2:
		trigA(0x2BB, 0x1C, -1);
	GATE4:
		if (!gate(4))
			return;
		trigB(0x2B8, 0x24, 1);
	GATE5:
		if (!gate(5))
			return;
		goto EPI_ZERO;

	PATH_B:
		node->_86B4B0(0xB);
		paramW(0x30) = 1;
		if (f34 > 0.0f)
			goto B1;
	B2:
		trigA(0x2BB, 0x1C, 1);
	GATE8:
		if (!gate(8))
			return;
		trigB(0x2B8, 0x28, -1);
	GATE9:
		if (!gate(9))
			return;
		goto EPI_ZERO;
	B1:
		trigA(0x2B8, 0x1C, -1);
	GATE6:
		if (!gate(6))
			return;
		trigB(0x2BB, 0x28, 1);
	GATE7:
		if (!gate(7))
			return;
		goto EPI_ZERO;

	PATH_C1:
		node->_86B4B0(0xB);
		paramW(0x30) = 0;
		trigA(0x2B8, 0x1C, 1);
	GATE10:
		if (!gate(10))
			return;
		trigB(0x2BB, 0x28, -1);
	GATE11:
		if (!gate(11))
			return;
		goto EPI_ONE;

	PATH_C2:
		node->_86B4B0(0xB);
		paramW(0x30) = 1;
		trigA(0x2B8, 0x20, -1);
	GATE12:
		if (!gate(12))
			return;
		trigB(0x2BB, 0x28, 1);
	GATE13:
		if (!gate(13))
			return;
		goto EPI_ZERO;

	PATH_D1:
		node->_86B4B0(0xB);
		paramW(0x30) = 0;
		trigA(0x2BB, 0x1C, -1);
	GATE14:
		if (!gate(14))
			return;
		trigB(0x2B8, 0x28, 1);
	GATE15:
		if (!gate(15))
			return;
		goto EPI_ONE;

	PATH_D2:
		node->_86B4B0(0xB);
		paramW(0x30) = 1;
		trigA(0x2BB, 0x1C, 1);
	GATE16:
		if (!gate(16))
			return;
		trigB(0x2B8, 0x28, -1);
	GATE17:
		if (!gate(17))
			return;
		goto EPI_ZERO;

	EPI_ZERO:
		node->_86B4B0(0xC);
		paramF(0x34) = 0.0f;
		goto POP_EXIT;
	EPI_ONE:
		node->_86B4B0(0xC);
		paramF(0x34) = 1.0f;
	POP_EXIT:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13A (@0x682830, objdump):
	//  polls the parent node ([node+0x40]) properties into this
	//  node's parameters, journaling _86B4B0 before each store:
	//  0x10 (@869E80) -> params+0x08 (J1), 0x11 (@869E80) ->
	//  params+0x0C (J2), 0x9B0 (@86A6A0) -> params+0x10 (J3),
	//  0x12 (@869E80) -> params+0x14 (J4), 0x13 (@869E80) ->
	//  params+0x18 (J5), 0x9AD (@86A6A0) -> params+0x2C (J0xA).
	//  Tail decoded from @0x68292A-@0x682A70: on the 0x9AD value
	//  eax, float polls (@869E80, each journaled) fill
	//  params+0x1C/+0x20: eax==0 -> poll4 (J6) * K1 ([0x9BF974],
	//  0.00555555569f) and poll5 (J7) * K1; eax==1 -> poll6 (J6)
	//  * K2 ([0x9B342C], 0.01f) and poll7 (J7) * K2; other ->
	//  poll6 (J6) * K2 and poll5 (J7) * K1. Then poll8 (J8) ->
	//  params+0x24, poll9 (J9) -> params+0x28, poll 0x9C2
	//  (@86A6A0): if != 1, J0xA again and params+0x2C = 1.
	//  Ends with DecreaseStateMessageCount (@48CD50).
	static void State_682830(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		Node* parent = node->m_Parent;
		const float k1 = 0.00555555569f;
		const float k2 = 0.01f;
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto pollF = [&](uint32_t propertyIndex) -> float
		{
			uint32_t word = 0;
			PollWord_869E80(parent, propertyIndex, word);
			return *reinterpret_cast<float*>(&word);
		};

		uint32_t word = 0;
		PollWord_869E80(parent, 0x10, word);
		node->_86B4B0(1);
		paramW(0x08) = word;

		PollWord_869E80(parent, 0x11, word);
		node->_86B4B0(2);
		paramW(0x0C) = word;

		PollWord_86A6A0(parent, 0x9B0, word);
		node->_86B4B0(3);
		paramW(0x10) = word;

		PollWord_869E80(parent, 0x12, word);
		node->_86B4B0(4);
		paramW(0x14) = word;

		PollWord_869E80(parent, 0x13, word);
		node->_86B4B0(5);
		paramW(0x18) = word;

		PollWord_86A6A0(parent, 0x9AD, word);
		node->_86B4B0(0xA);
		paramW(0x2C) = word;
		const uint32_t mode = word;

		if (mode == 0)
		{
			const float f4 = pollF(4);
			node->_86B4B0(6);
			paramF(0x1C) = f4 * k1;
			const float f5 = pollF(5);
			node->_86B4B0(7);
			paramF(0x20) = f5 * k1;
		}
		else if (mode == 1)
		{
			const float f6 = pollF(6);
			node->_86B4B0(6);
			paramF(0x1C) = f6 * k2;
			const float f7 = pollF(7);
			node->_86B4B0(7);
			paramF(0x20) = f7 * k2;
		}
		else
		{
			const float f6 = pollF(6);
			node->_86B4B0(6);
			paramF(0x1C) = f6 * k2;
			const float f5 = pollF(5);
			node->_86B4B0(7);
			paramF(0x20) = f5 * k1;
		}

		{
			const float f8 = pollF(8);
			node->_86B4B0(8);
			paramF(0x24) = f8;
		}
		{
			const float f9 = pollF(9);
			node->_86B4B0(9);
			paramF(0x28) = f9;
		}

		PollWord_86A6A0(parent, 0x9C2, word);
		if (word != 1)
		{
			node->_86B4B0(0xA);
			paramW(0x2C) = 1;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x6827A0, objdump):
	//  under CommonScriptNode (left set), clears any tagged-for-
	//  unload node in the pair {params+0x08 word}
	//  (ClearNodePairIfTaggedForUnload @629490), journals
	//  _86B4B0(1) on this node and stores pair[0] back; if no
	//  callstack ref, repeats for {params+0x0C word} with
	//  _86B4B0(2). Ends with DecreaseStateMessageCount (@48CD50).
	static void State_6827A0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		uint32_t pair[2] = {0, parameters[0x08 / sizeof(uint32_t)]};
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(1);
		parameters[0x08 / sizeof(uint32_t)] = pair[0];

		if (!thread->HasCallStackRef())
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair2[2] = {0, parameters[0x0C / sizeof(uint32_t)]};
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair2);
			node->_86B4B0(2);
			parameters[0x0C / sizeof(uint32_t)] = pair2[0];
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x683350, objdump):
	//  StoreMethodInformation(@48CE10 field_4=0) pairing the
	//  @682730 handler -> @683260 handler on this node with the
	//  [0xA3B9E0] global script resolved via
	//  GetGlobalScriptByName("Gate_AICtrl") (bird_root precedent);
	//  DecreaseStateMessageCount tail.
	static void State_683350(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_682730, 0, &Handler_683260,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("Gate_AICtrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19F (@0x683320, objdump):
	//  StoreMethodInformation(@48CE10 field_4=0) pairing the
	//  @683260 handler -> @682A70 local on this node with the
	//  [0xA3B9E0] global script resolved via
	//  GetGlobalScriptByName("Gate_AICtrl"); Decrease tail.
	static void State_683320(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_683260, 0, &Local_682A70,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("Gate_AICtrl"));
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Gate_AICtrl", "Node", false, true);
		
		inst->AddMember(0x995, (char*)"1", 0);
		inst->AddMember(0x9b1, nullptr, 0);
		inst->AddMember(0x9b2, nullptr, 0);
		inst->AddMember(0x9b0, nullptr, 0);
		inst->AddMember(0x9b3, nullptr, 0);
		inst->AddMember(0x9b4, nullptr, 0);
		inst->AddMember(0x9b5, nullptr, 0);
		inst->AddMember(0x9b6, nullptr, 0);
		inst->AddMember(0x9b7, nullptr, 0);
		inst->AddMember(0x9b8, nullptr, 0);
		inst->AddMember(0x9ad, nullptr, 0);
		inst->AddMember(0x90f, (char*)"true", 0);
		inst->AddMember(0x9b9, (char*)"0.000000", 0);
		//  field_60 handler @0x682730 (store @0x6833CB in Create
		//  @0x6833A2; name VA 0x9C2538, parent "Node" flags 0,1).
		inst->SetField60(&Handler_682730);

		//  Method registrations in @0x6833A2 (observed): 0x13A
		//  (thread @682730, state @682830), 0x13C (thread @682730,
		//  state @6827A0), 0x161 (thread @682730, state @683350),
		//  0x19F (thread @683260, state @683320).
		inst->AddMethod(0x13a, &Handler_682730, &State_682830);
		inst->AddMethod(0x13c, &Handler_682730, &State_6827A0);
		inst->AddMethod(0x161, &Handler_682730, &State_683350);
		inst->AddMethod(0x19f, &Handler_683260, &State_683320);

		//  Local registrations in @0x6833A2 (observed):
		//  (@682730, null), (@683260, null), (@682A70, tVECTOR
		//  [0xA3CEB4]).
		inst->AddLocal(&Handler_682730, nullptr);
		inst->AddLocal(&Handler_683260, nullptr);
		inst->AddLocal(&Local_682A70, tVECTOR);
		
		inst->CalculateSize();
		
		return inst;
	};
};

Gate_AICtrl::Create();