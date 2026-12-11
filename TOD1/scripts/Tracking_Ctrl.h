class Tracking_Ctrl : public Scriptbaked
{
public:
	//  Purpose: string equality for State_7BCAE0's tSTRING
	//  PerformOperation(2) (!=) name compare (repo StringType
	//  inherits the no-op DataType::PerformOperation, so the
	//  compare is modelled locally; Fake_Elevator_Root
	//  StringEqual precedent). Null never equals.
	static bool StringEqual(const char* a, const char* b)
	{
		if (!a || !b)
			return false;
		while (*a && *a == *b)
		{
			++a;
			++b;
		}
		return *a == *b;
	}

	//  Purpose: park thread handler @0x7BC9E0 (field_60; thread
	//  handler for methods 0x13A/0x13C/0x161; objdump verified):
	//  no AdjustStackSize on state 0, states 1/2 gate pop(2)
	//  (result -1 pops the callstack with no stack-size
	//  decrement, result 1 returns), default pops; park
	//  epilogue writes state 1, Sleeping set / SleepRealTime
	//  clear, GetSceneTime (the native test of the just-cleared
	//  SleepRealTime bit always falls through to the call) and
	//  sleep deadline -1. Null guards are port-side.
	static void Handler_7BC9E0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x7BCAE0,
	//  objdump): resets the tracking parameters (journal
	//  _86B4B0(6)/params+0x1C=0, (0xC)/+0x34=0.0f, (7)/+0x20=0.0f,
	//  (8)/+0x24=1, (9)/+0x28=0.0f, (0xA)/+0x2C=0, (0xB)/+0x30=0,
	//  (1)); then, when the params+0x08 name string is not
	//  equal to "" (tSTRING PerformOperation(2) != against the
	//  empty string at [0x9B3356], modelled by StringEqual as
	//  the repo StringType PerformOperation is a no-op),
	//  resolves that name from the scene (GetScene @88C570 +
	//  FindNode_Impl @88EB60, journaled _86B4B0(1)) into
	//  params+0x2C (_86B4B0(0xA)). Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7BCAE0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* parameters = node->m_Parameters;
			node->_86B4B0(6);
			parameters[0x1C / sizeof(uint32_t)] = 0;
			node->_86B4B0(0xC);
			*(float*)&parameters[0x34 / sizeof(uint32_t)] = 0.0f;
			node->_86B4B0(7);
			*(float*)&parameters[0x20 / sizeof(uint32_t)] = 0.0f;
			node->_86B4B0(8);
			parameters[0x24 / sizeof(uint32_t)] = 1;
			node->_86B4B0(9);
			*(float*)&parameters[0x28 / sizeof(uint32_t)] = 0.0f;
			node->_86B4B0(0xA);
			parameters[0x2C / sizeof(uint32_t)] = 0;
			node->_86B4B0(0xB);
			parameters[0x30 / sizeof(uint32_t)] = 0;
			node->_86B4B0(1);

			const char* name = (const char*)(uintptr_t)parameters[0x08 / sizeof(uint32_t)];
			if (!StringEqual("", name))
			{
				Node* sceneNode = static_cast<Node*>(node->GetScene());
				node->_86B4B0(1);
				int found[2] = {0, (int)parameters[0x08 / sizeof(uint32_t)]};
				if (sceneNode)
					sceneNode->FindNode_Impl(found);
				node->_86B4B0(0xA);
				parameters[0x2C / sizeof(uint32_t)] = (uint32_t)found[0];
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7BCA50,
	//  objdump): refreshes the params+0x2C and params+0x1C node
	//  words through ClearNodePairIfTaggedForUnload (@629490
	//  under CommonScriptNode, left set as native), journaled
	//  _86B4B0(0xA) / _86B4B0(6); the second refresh is skipped
	//  when the thread has a saved callstack ref ([thread+0x3C]).
	//  Ends with DecreaseStateMessageCount. Null guards are
	//  port-side.
	static void State_7BCA50(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* parameters = node->m_Parameters;
			uint32_t pair[2] = {0, parameters[0x2C / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(0xA);
			parameters[0x2C / sizeof(uint32_t)] = pair[0];

			if (!thread->HasCallStackRef())
			{
				pair[0] = 0;
				pair[1] = parameters[0x1C / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
				node->_86B4B0(6);
				parameters[0x1C / sizeof(uint32_t)] = pair[0];
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: sleep thread handler @0x7BCBD0 (thread handler
	//  for the second 0x19F registration; objdump): state 0
	//  sets state 1 and sleeps -1.0 s (SetSleepTime @48F2E0);
	//  states 1/2 gate pop(2) and then pop the callstack
	//  (result 1 is the only plain-return path); default pops.
	//  No stack-size adjustments. Null guards are port-side.
	static void Handler_7BCBD0(ScriptThread* thread)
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
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: gate thread handler @0x7BD460 (thread handler
	//  for the first 0x19F registration; jump table @0x7BD4F4
	//  read from the exe: [0]=@0x7BD479, [1]=@0x7BD49C (the
	//  post-store gate-1 block), [2]=[3]=@0x7BD4D0 gate-3,
	//  >3 pop-exit). State 0: when params+0x14 != 0, installs
	//  the Handler_7BD460 -> Local_7BD380 transition pair
	//  (StoreMethodInformation @48CDF0, field_4=-1) with this
	//  node and GlobalScriptsArray[301] ([0xA3BC58]), then
	//  falls into the gate-1 block; states 0/1 set state 2 and
	//  sleep -1.0 s unless gate 1 pops/returns; states 2/3
	//  gate pop(3) and pop (result 1 returns plainly). Null
	//  guards are port-side.
	static void Handler_7BD460(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = (node && node->m_Parameters) ? node->m_Parameters : nullptr;
		auto gate1 = [&]() -> bool
		{
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return false;
				}
				if (result == 1)
					return false;
			}
			return true;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			if (parameters && (int)parameters[0x14 / sizeof(uint32_t)] != 0)
			{
				thread->StoreMethodInformation(&Handler_7BD460, -1, &Local_7BD380,
				                               node, (Scriptbaked*)GlobalScriptsArray[301]);
				if (!gate1())
					return;
			}
			thread->GetCurrentStackElement()->m_Current = 2;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
			if (!gate1())
				return;
			thread->GetCurrentStackElement()->m_Current = 2;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 2:
		case 3:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(3);
				if (result == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: script-local Handler_7BCC20 starter @0x7BD380
	//  (local (null); transition target stored by State_7BD510
	//  and Handler_7BD460): state 0 pops when params+0x2C == 0,
	//  else journals _86B4B0(6), zeroes params+0x1C
	//  (_86B4B0(0xC)) and params+0x34, copies the
	//  CommonScriptNode params+0x48 float into params+0x28
	//  (_86B4B0(9)), sets params+0x24=1 (_86B4B0(8)), state 1,
	//  and PushToCallStack (@48E700) @7BCC20 with this node and
	//  GlobalScriptsArray[301]. States 1/2 gate pop(2): result
	//  1 returns plainly, anything else pops; default pops.
	//  Null guards are port-side.
	static void Local_7BD380(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			if ((int)parameters[0x2C / sizeof(uint32_t)] == 0)
			{
				thread->PopFromCallstack();
				return;
			}
			node->_86B4B0(6);
			node->_86B4B0(0xC);
			parameters[0x1C / sizeof(uint32_t)] = 0;
			*(float*)&parameters[0x34 / sizeof(uint32_t)] = 0.0f;
			float common48 = 0.0f;
			if (CommonScriptNode && CommonScriptNode->m_Parameters)
				common48 = *(float*)&CommonScriptNode->m_Parameters[0x48 / sizeof(uint32_t)];
			node->_86B4B0(9);
			*(float*)&parameters[0x28 / sizeof(uint32_t)] = common48;
			node->_86B4B0(8);
			parameters[0x24 / sizeof(uint32_t)] = 1;
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->PushToCallStack(&Handler_7BCC20, 0, node, (void*)GlobalScriptsArray[301]);
			return;
		}

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: main tracking thread handler @0x7BCC20 (thread
	//  handler for the third 0x19F registration; jump table
	//  @0x7BD320 read from the exe: [0]=@0x7BCCB1 main flow,
	//  [1]=@0x7BCCFD gate1, [2]=@0x7BCD47 gate2, [3]=@0x7BCD8D
	//  gate3, [4]=@0x7BCE44 gate4, [5]=@0x7BD1AA gate5,
	//  [6]=@0x7BD270 gate6, [7]=[8]=@0x7BCC46 gate8 entry,
	//  [9]=[10]=@0x7BCC79 gate10 entry, >10 pop-exit; gates:
	//  -1 pop-exit, 1 plain return, else continue; no
	//  AdjustStackSize anywhere). States 7/8 preset
	//  params+0x28 = params+0x20 (_86B4B0(9)); states 9/10
	//  preset params+0x28 = Scene::TimePassed (@A3DCC4,
	//  _86B4B0(9)). Main flow polls the params+0x2C node's
	//  scripts via TriggerScript (@86A2B0): (0x44,0x95) with
	//  {unused, params+0x1C, params+0x34, params+0x24,
	//  params+0x28} -> params+0x20 (_86B4B0(7)); (0x48,0x99)
	//  -> params+0x34 (_86B4B0(0xC)); (0x47,0x98) ->
	//  params+0x1C (_86B4B0(6)); (0x45,0x96) world pos,
	//  converted from world space on the grandparent
	//  (ConvertFromWorldSpace wrapper @88C960 -> @88BC90;
	//  port body Node::ConvertFromWorldSpace) and SetPos
	//  (@88D6C0, w=0) on the parent (node+0x40). Then
	//  (0x46,0x97) quaternion A is multiplied by the
	//  conjugate of the grandparent's world orientation
	//  (GetWorldOrient @88CAE0) as the Hamilton product
	//  P = A (x) conj(B) (native SSE block @0x7BCFCC-0x7BD148,
	//  indices [x,y,z,w], C=conj(B)=(-Bx,-By,-Bz,Bw):
	//  Px=Aw*Cx+Ax*Cw+Ay*Cz-Az*Cy, Py=Aw*Cy+Ay*Cw+Az*Cx-Ax*Cz,
	//  Pz=Aw*Cz+Az*Cw+Ax*Cy-Ay*Cx, Pw=Aw*Cw-(Ax*Cx+Ay*Cy+Az*Cz))
	//  and SetOrient (@88DB20) applied to the parent.
	//  Decision (@0x7BD1CE): params+0x20 <= 0.0f ([0x9B3490],
	//  comiss/jbe, NaN included) -> state 9 frame-wait
	//  epilogue. Else when limit params+0x0C >= 1: counter
	//  params+0x30++ (_86B4B0(0xB), signed); on counter >=
	//  limit (second _86B4B0(0xB)): counter=0 (_86B4B0(0xC)),
	//  params+0x34=0.0f (_86B4B0(9)), params+0x28=params+0x20,
	//  direction flip params+0x24=-params+0x24 (_86B4B0(8))
	//  when params+0x10 != 0 else params+0x1C=0
	//  (_86B4B0(6)), installs Handler_7BCC20 -> Handler_7BCBD0
	//  (StoreMethodInformation @48CDF0, field_4=-1, node,
	//  GlobalScriptsArray[301]) and falls into gate 6; the
	//  gate-6 tail (also entered directly from state 6 and
	//  from the non-expired paths) repeats the flip when
	//  params+0x10 != 0, zeroes params+0x1C (_86B4B0(6)) when
	//  params+0x24 == 1, zeroes params+0x34 (_86B4B0(0xC)),
	//  sets state 7, and takes the frame-wait epilogue
	//  (SceneTimeSynced ([thread+0x34] bit 28):
	//  TotalFrames+1 (@A3DCE4), else NewFrameNumber+1
	//  (@A3DCE0); stored to [thread+0x30]). Null guards are
	//  port-side (parent/grandparent/target dereferences are
	//  unchecked natively); TriggerScript output buffers are
	//  zero-initialised here (native output slots are
	//  uninitialised stack scratch).
	static void Handler_7BCC20(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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
		auto gate = [&](int gateIndex) -> bool
		{
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(gateIndex);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return false;
				}
				if (result == 1)
					return false;
			}
			return true;
		};

		int trigBuf[5] = {0, 0, 0, 0, 0};
		float scrub = 0.0f;
		int wordOut = 0;
		float worldPos[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		float quatA[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		int worldQuat[4] = {0, 0, 0, 0};
		Node* parent = nullptr;
		Node* grandparent = nullptr;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			goto MAIN;

		case 1:
			goto GATE1;

		case 2:
			goto GATE2;

		case 3:
			goto GATE3;

		case 4:
			goto GATE4;

		case 5:
			goto GATE5;

		case 6:
			goto GATE6;

		case 7:
		case 8:
			if (!gate(8))
				return;
			node->_86B4B0(9);
			paramW(0x28) = paramW(0x20);
			goto MAIN;

		case 9:
		case 10:
			if (!gate(10))
				return;
			node->_86B4B0(9);
			paramF(0x28) = Scene::TimePassed;
			goto MAIN;

		default:
			thread->PopFromCallstack();
			return;
		}

	MAIN:
		trigBuf[1] = (int)paramW(0x1C);
		trigBuf[2] = (int)paramW(0x34);
		trigBuf[3] = (int)paramW(0x24);
		trigBuf[4] = (int)paramW(0x28);
		if (Node* target = (Node*)(uintptr_t)paramW(0x2C))
			target->TriggerScript(0x44, 0x95, (const uint8_t*)trigBuf);
		node->_86B4B0(7);
		paramF(0x20) = *(float*)&trigBuf[0];

	GATE1:
		if (!gate(1))
			return;
		if (Node* target = (Node*)(uintptr_t)paramW(0x2C))
			target->TriggerScript(0x48, 0x99, (const uint8_t*)&scrub);
		node->_86B4B0(0xC);
		paramF(0x34) = scrub;

	GATE2:
		if (!gate(2))
			return;
		if (Node* target = (Node*)(uintptr_t)paramW(0x2C))
			target->TriggerScript(0x47, 0x98, (const uint8_t*)&wordOut);
		node->_86B4B0(6);
		paramW(0x1C) = (uint32_t)wordOut;

	GATE3:
		if (!gate(3))
			return;
		parent = node->m_Parent;
		grandparent = parent ? parent->m_Parent : nullptr;
		if (Node* target = (Node*)(uintptr_t)paramW(0x2C))
			target->TriggerScript(0x45, 0x96, (const uint8_t*)worldPos);
		if (grandparent && parent)
		{
			Vector4f inPos(worldPos[0], worldPos[1], worldPos[2], 0.0f);
			Vector4f outPos(0.0f, 0.0f, 0.0f, 0.0f);
			grandparent->ConvertFromWorldSpace(outPos, inPos);
			parent->SetPos(Vector4f(outPos.x, outPos.y, outPos.z, 0.0f));
		}

	GATE4:
		if (!gate(4))
			return;
		if (Node* target = (Node*)(uintptr_t)paramW(0x2C))
			target->TriggerScript(0x46, 0x97, (const uint8_t*)quatA);
		parent = node->m_Parent;
		grandparent = parent ? parent->m_Parent : nullptr;
		if (grandparent)
			grandparent->GetWorldOrient(worldQuat);
		{
			float b[4];
			for (int i = 0; i < 4; ++i)
				b[i] = *(float*)&worldQuat[i];
			const float c0 = -b[0], c1 = -b[1], c2 = -b[2], c3 = b[3];
			float p[4];
			p[0] = quatA[3] * c0 + quatA[0] * c3 + quatA[1] * c2 - quatA[2] * c1;
			p[1] = quatA[3] * c1 + quatA[1] * c3 + quatA[2] * c0 - quatA[0] * c2;
			p[2] = quatA[3] * c2 + quatA[2] * c3 + quatA[0] * c1 - quatA[1] * c0;
			p[3] = quatA[3] * c3 - (quatA[0] * c0 + quatA[1] * c1 + quatA[2] * c2);
			if (parent)
				parent->SetOrient(*reinterpret_cast<Orientation*>(p));
		}

	GATE5:
		if (!gate(5))
			return;
		if (!(paramF(0x20) > 0.0f))
		{
			thread->GetCurrentStackElement()->m_Current = 9;
			goto FRAMEWAIT;
		}
		if ((int)paramW(0x0C) >= 1)
		{
			node->_86B4B0(0xB);
			const int counter = (int)paramW(0x30) + 1;
			paramW(0x30) = (uint32_t)counter;
			if (!(counter < (int)paramW(0x0C)))
			{
				node->_86B4B0(0xB);
				node->_86B4B0(0xC);
				paramW(0x30) = 0;
				node->_86B4B0(9);
				paramF(0x34) = 0.0f;
				paramW(0x28) = paramW(0x20);
				if ((int)paramW(0x10) != 0)
				{
					node->_86B4B0(8);
					paramW(0x24) = 0u - paramW(0x24);
				}
				else
				{
					node->_86B4B0(6);
					paramW(0x1C) = 0;
				}
				thread->StoreMethodInformation(&Handler_7BCC20, -1, &Handler_7BCBD0,
				                               node, (Scriptbaked*)GlobalScriptsArray[301]);
				goto GATE6;
			}
		}
		goto TAIL;

	GATE6:
		if (!gate(6))
			return;

	TAIL:
		if ((int)paramW(0x10) != 0)
		{
			node->_86B4B0(8);
			paramW(0x24) = 0u - paramW(0x24);
		}
		if ((int)paramW(0x24) == 1)
		{
			node->_86B4B0(6);
			paramW(0x1C) = 0;
		}
		node->_86B4B0(0xC);
		paramF(0x34) = 0.0f;
		thread->GetCurrentStackElement()->m_Current = 7;

	FRAMEWAIT:
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
	}

	//  Purpose: paired state for method 0x161 (@0x7BD570,
	//  objdump): copies params+0x18 (float bits) into the
	//  traverse distance (SetTraverseDistance @500BF0) of both
	//  the parent node ([node+0x40], first call) and this node;
	//  when params+0x2C != 0, installs the Handler_7BC9E0 ->
	//  Handler_7BD460 transition pair (StoreMethodInformation
	//  @48CE10, field_4=0) with this node and
	//  GlobalScriptsArray[301] ([0xA3BC58]). Ends with
	//  DecreaseStateMessageCount. The parent dereference is
	//  guarded port-side (native dereferences unchecked).
	static void State_7BD570(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* parameters = node->m_Parameters;
			const float distance = *(float*)&parameters[0x18 / sizeof(uint32_t)];
			if (node->m_Parent)
				node->m_Parent->SetTraverseDistance(distance);
			node->SetTraverseDistance(distance);
			if ((int)parameters[0x2C / sizeof(uint32_t)] != 0 && thread)
			{
				thread->StoreMethodInformation(&Handler_7BC9E0, 0, &Handler_7BD460,
				                               node, (Scriptbaked*)GlobalScriptsArray[301]);
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19F, first
	//  registration (@0x7BD510, objdump): installs the
	//  Handler_7BD460 -> Local_7BD380 transition pair
	//  (StoreMethodInformation @48CDF0, field_4=-1) on the
	//  current script node with GlobalScriptsArray[301]
	//  ([0xA3BC58]), then DecreaseStateMessageCount.
	static void State_7BD510(ScriptThread* thread, void*)
	{
		if (thread)
		{
			thread->StoreMethodInformation(&Handler_7BD460, -1, &Local_7BD380,
			                               ScriptThread::CurrentScriptNode,
			                               (Scriptbaked*)GlobalScriptsArray[301]);
			thread->DecreaseStateMessageCount();
		}
	}

	//  Purpose: paired state for method 0x19F, second
	//  registration (@0x7BD540, objdump): installs the
	//  Handler_7BCBD0 -> Handler_7BCC20 transition pair
	//  (StoreMethodInformation @48CDF0, field_4=-1) on the
	//  current script node with GlobalScriptsArray[301]
	//  ([0xA3BC58]), then DecreaseStateMessageCount.
	static void State_7BD540(ScriptThread* thread, void*)
	{
		if (thread)
		{
			thread->StoreMethodInformation(&Handler_7BCBD0, -1, &Handler_7BCC20,
			                               ScriptThread::CurrentScriptNode,
			                               (Scriptbaked*)GlobalScriptsArray[301]);
			thread->DecreaseStateMessageCount();
		}
	}

	//  Purpose: paired state for method 0x19F, third
	//  registration (@0x7BD350, objdump): installs the
	//  Handler_7BCC20 -> Handler_7BCBD0 transition pair
	//  (StoreMethodInformation @48CDF0, field_4=-1) on the
	//  current script node with GlobalScriptsArray[301]
	//  ([0xA3BC58]), then DecreaseStateMessageCount.
	static void State_7BD350(ScriptThread* thread, void*)
	{
		if (thread)
		{
			thread->StoreMethodInformation(&Handler_7BCC20, -1, &Handler_7BCBD0,
			                               ScriptThread::CurrentScriptNode,
			                               (Scriptbaked*)GlobalScriptsArray[301]);
			thread->DecreaseStateMessageCount();
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Tracking_Ctrl", "Node", false, true);

		//  *(inst+0x60) = @0x7BC9E0 (objdump Create @0x7BD608).
		inst->SetField60(&Handler_7BC9E0);

		//  Member registrations in Create @0x7BD5FD-0x7BD6E4
		//  (order matters): 0x9AE null, 0x9AF "", 0x99B "1",
		//  0x992 "false", 0x9B0 "true", 0x7B5 "50.000000",
		//  0x67B null, 0x993 null, 0x995 "1", 0x996 null,
		//  0x67C null, 0x998 null, 0x99A "0.000000".
		inst->AddMember(0x9ae, nullptr, 0);
		inst->AddMember(0x9af, (char*)"", 0);
		inst->AddMember(0x99b, (char*)"1", 0);
		inst->AddMember(0x992, (char*)"false", 0);
		inst->AddMember(0x9b0, (char*)"true", 0);
		inst->AddMember(0x7b5, (char*)"50.000000", 0);
		inst->AddMember(0x67b, nullptr, 0);
		inst->AddMember(0x993, nullptr, 0);
		inst->AddMember(0x995, (char*)"1", 0);
		inst->AddMember(0x996, nullptr, 0);
		inst->AddMember(0x67c, nullptr, 0);
		inst->AddMember(0x998, nullptr, 0);
		inst->AddMember(0x99a, (char*)"0.000000", 0);

		//  Method registrations in Create @0x7BD6E9-0x7BD768:
		//  0x13A (thread @7BC9E0, state @7BCAE0), 0x13C
		//  (@7BC9E0/@7BCA50), 0x161 (@7BC9E0/@7BD570),
		//  0x19F (@7BD460/@7BD510), 0x19F (@7BCBD0/@7BD540),
		//  0x19F (@7BCC20/@7BD350).
		inst->AddMethod(0x13a, &Handler_7BC9E0, &State_7BCAE0);
		inst->AddMethod(0x13c, &Handler_7BC9E0, &State_7BCA50);
		inst->AddMethod(0x161, &Handler_7BC9E0, &State_7BD570);
		inst->AddMethod(0x19f, &Handler_7BD460, &State_7BD510);
		inst->AddMethod(0x19f, &Handler_7BCBD0, &State_7BD540);
		inst->AddMethod(0x19f, &Handler_7BCC20, &State_7BD350);

		//  Local registrations in Create @0x7BD76D-0x7BD7AE
		//  (all null type): (@7BC9E0,null), (@7BD460,null),
		//  (@7BCBD0,null), (@7BCC20,null), (@7BD380,null).
		inst->AddLocal(&Handler_7BC9E0, nullptr);
		inst->AddLocal(&Handler_7BD460, nullptr);
		inst->AddLocal(&Handler_7BCBD0, nullptr);
		inst->AddLocal(&Handler_7BCC20, nullptr);
		inst->AddLocal(&Local_7BD380, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

Tracking_Ctrl::Create();
