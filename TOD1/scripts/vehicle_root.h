// vehicle_root script class. Native ctor @0x825CC0: Scriptbaked
// ctor 0x48A530 ("vehicle_root", "Model", 0, 1),
// field_60 = 0x824A70, 37 AddMember calls (native order),
// 17 AddMethod calls (push order state, thread, id) and
// 6 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0xc0: thread 0x824A70, state 0x8255F0
//   method 0xc1: thread 0x824A70, state 0x825610
//   method 0xca: thread 0x824A70, state 0x825C40
//   method 0xd7: thread 0x824A70, state 0x825840
//   method 0x13a: thread 0x824A70, state 0x824B80
//   method 0x13b: thread 0x824A70, state 0x824F90
//   method 0x13c: thread 0x824A70, state 0x824AF0
//   method 0x15f: thread 0x824A70, state 0x825790
//   method 0x161: thread 0x824A70, state 0x8250D0
//   method 0x162: thread 0x824A70, state 0x825210
//   method 0x163: thread 0x824A70, state 0x825650
//   method 0x164: thread 0x824A70, state 0x825750
//   method 0x165: thread 0x824A70, state 0x8257B0
//   method 0x166: thread 0x824A70, state 0x8257D0
//   method 0x167: thread 0x824A70, state 0x825BE0
//   method 0x168: thread 0x824A70, state 0x825C80
//   method 0x169: thread 0x8246C0, state 0x824730
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x8246C0, 0x824650.
class vehicle_root : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x824A70 when park-shaped,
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

	//  Purpose: park-variant thread handler @0x824A70
	//  (field_60; thread handler for methods
	//  0xC0/0xC1/0xCA/0xD7/0x13A-0x13C/0x15F/0x161-0x168,
	//  objdump): states 1/2 pop-wait via @0x48E8F0(2) when
	//  a saved callstack ref exists (result 1 returns, -1
	//  decrements the stack size word by 4 and pops, other
	//  results and no-ref fall into the park epilogue;
	//  default state takes the decrement-by-4 pop path);
	//  state 0 adjusts the stack by 4 (@0x48E6A0) into the
	//  park epilogue (state=1, sleep flags, scene-time
	//  read, sleep-until -1).
	static void Handler_824A70(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(4);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
			}
			break;

		default:
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: park thread handler and local proc @0x8246C0 (methods 0x169). Native body is the shared park shape; body in ParkHandler.
	static void Handler_8246C0(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: park local proc @0x824650. Native body is the shared park shape; body in ParkHandler.
	static void Handler_824650(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: paired state for method 0xC0 (@0x8255F0,
	//  objdump): direct-sends (@0x869E60) script -2 (null
	//  args) to the params+0x48 node; tail decrease
	//  (@0x48CD50).
	static void State_8255F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript869E60(
			node ? (Node*)(uintptr_t)ParamWord(node, 0x48) : nullptr,
			-2, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xC1 (@0x825610,
	//  objdump): direct-sends (@0x869E60) script -3 to the
	//  params+0x48 node with {0, args word 1} (leading
	//  buffer word is the native aliased out slot), then
	//  stores buffer word 0 back into args word 0; tail
	//  decrease (@0x48CD50).
	static void State_825610(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int sendBuf[2] = {0, args ? (int)((const uint32_t*)args)[1] : 0};
		SendScript869E60(
			node ? (Node*)(uintptr_t)ParamWord(node, 0x48) : nullptr,
			-3, sendBuf);
		if (args)
			((uint32_t*)args)[0] = (uint32_t)sendBuf[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xCA (@0x825C40,
	//  objdump): writes args word 0 = (CurrentScriptNode
	//  == the CacheScriptNode params+0x258 node's
	//  params+0x24 word node) as 1/0; tail decrease
	//  (@0x48CD50).
	static void State_825C40(ScriptThread* thread, void* args)
	{
		Node* const node258 = ParamNode(CacheScriptNode, 0x258);
		const uint32_t word24 = ParamWord(node258, 0x24);
		if (args)
			*(uint32_t*)args =
				(uint32_t)(uintptr_t)ScriptThread::CurrentScriptNode == word24 ? 1 : 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xD7 (@0x825840,
	//  objdump): when params+0x4C is nonzero, computes a
	//  float scale from args (args[0] float times a
	//  property-2 poll result through the Cache
	//  params+0x46C list chain: HasPropertyId (Cache
	//  params+0xCC) on the args word 2 node gates poll
	//  property 0 on it; result 0xD indexes element 0,
	//  otherwise the poll value indexes the chain and a
	//  zero element word or a failed HasPropertyId
	//  falls back to plain float args[0]); journals 5 on
	//  the params+0x4C node and stores the float into
	//  its params+0x24. Then journals 6/7/8 copying args
	//  words 1/2/3 into its params+0x28/+0x2C/+0x30.
	//  Journals 0xF6 on CacheScriptNode; property 0x191
	//  (@0x86A6A0) on the Cache params+0x458 list chain
	//  element 0 divides args floats 4/5/6 (1.0 / prop,
	//  each component scaled); journal 9 and the scaled
	//  vec3 goes to its params+0x34; journal 0xA and args
	//  words 7/8/9 go to its params+0x40; journal 0xB and
	//  args word 10 to its params+0x4C; direct-send
	//  (@0x869E60) script -0x14 to the params+0x4C node
	//  with the scaled vec3 buffer (native buffer is
	//  stack-aliased; third word overwritten with 1
	//  before the call here); tail decrease
	//  (@0x48CD50). Null guards are port-side.
	static void State_825840(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		if (params[0x4C / sizeof(uint32_t)] == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t* const argWords = (const uint32_t*)args;
		auto argWord = [&](int index) -> uint32_t
		{
			return argWords ? argWords[index] : 0;
		};
		auto argFloat = [&](int index) -> float
		{
			const uint32_t w = argWord(index);
			return *reinterpret_cast<const float*>(&w);
		};
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		Node* const node4C = (Node*)(uintptr_t)params[0x4C / sizeof(uint32_t)];

		float scale = argFloat(0);
		if (argWord(2) != 0)
		{
			Node* const arg2Node = (Node*)(uintptr_t)argWord(2);
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			if (arg2Node)
				((Entity*)arg2Node)->HasPropertyId(hasBuf);
			if (hasBuf[0] != 0)
			{
				uint32_t poll0 = 0;
				PollWord_869E80(arg2Node, 0, poll0);
				Node* const elem46C = (poll0 == 0xD)
					? ElemAt(ParamWord(CacheScriptNode, 0x46C), 0, list65)
					: nullptr;
				float prop2 = 0.0f;
				bool haveProp2 = poll0 == 0xD;
				if (poll0 == 0xD)
				{
					if (elem46C)
						elem46C->GetScriptEntityPropertyValue(2, (uint8_t*)&prop2);
				}
				else
				{
					Node* const elemIdx = ElemAt(
						ParamWord(CacheScriptNode, 0x46C), (int)poll0, list65);
					if (elemIdx)
					{
						CacheScriptNode->_86B4B0(0xFB);
						uint32_t poll0b = 0;
						PollWord_869E80(arg2Node, 0, poll0b);
						Node* const elemIdx2 = ElemAt(
							ParamWord(CacheScriptNode, 0x46C), (int)poll0b, list65);
						if (elemIdx2)
						{
							elemIdx2->GetScriptEntityPropertyValue(2, (uint8_t*)&prop2);
							haveProp2 = true;
						}
					}
				}
				if (haveProp2)
					scale = argFloat(0) * prop2;
			}
		}
		if (node4C)
		{
			node4C->_86B4B0(5);
			if (node4C->m_Parameters)
				*reinterpret_cast<float*>(&node4C->m_Parameters[0x24 / sizeof(uint32_t)]) = scale;
		}

		if (node4C)
		{
			node4C->_86B4B0(6);
			if (node4C->m_Parameters)
				node4C->m_Parameters[0x28 / sizeof(uint32_t)] = argWord(1);
			node4C->_86B4B0(7);
			if (node4C->m_Parameters)
				node4C->m_Parameters[0x2C / sizeof(uint32_t)] = argWord(2);
			node4C->_86B4B0(8);
			if (node4C->m_Parameters)
				node4C->m_Parameters[0x30 / sizeof(uint32_t)] = argWord(3);
		}

		CacheScriptNode->_86B4B0(0xF6);
		float prop191 = 0.0f;
		{
			Node* const elem458 = ElemAt(ParamWord(CacheScriptNode, 0x458), 0, list65);
			if (elem458)
				elem458->GetScriptEntityPropertyValue(0x191, (uint8_t*)&prop191);
		}
		const float inv = prop191 != 0.0f ? 1.0f / prop191 : 0.0f;
		const float scaled3[3] = { argFloat(4) * inv, argFloat(5) * inv,
		                           argFloat(6) * inv };
		const float zeroComponent = 0.0f;
		(void)zeroComponent;
		if (node4C)
		{
			node4C->_86B4B0(9);
			if (node4C->m_Parameters)
			{
				node4C->m_Parameters[0x34 / sizeof(uint32_t)] =
					*(const uint32_t*)&scaled3[0];
				node4C->m_Parameters[0x38 / sizeof(uint32_t)] =
					*(const uint32_t*)&scaled3[1];
				node4C->m_Parameters[0x3C / sizeof(uint32_t)] =
					*(const uint32_t*)&scaled3[2];
			}
			node4C->_86B4B0(0xA);
			if (node4C->m_Parameters)
			{
				node4C->m_Parameters[0x40 / sizeof(uint32_t)] = argWord(7);
				node4C->m_Parameters[0x44 / sizeof(uint32_t)] = argWord(8);
				node4C->m_Parameters[0x48 / sizeof(uint32_t)] = argWord(9);
			}
			node4C->_86B4B0(0xB);
			if (node4C->m_Parameters)
				node4C->m_Parameters[0x4C / sizeof(uint32_t)] = argWord(10);
		}
		int sendBuf[3] = { (int)*(const uint32_t*)&scaled3[0],
		                   (int)*(const uint32_t*)&scaled3[1], 1 };
		SendScript869E60(node4C, -0x14, sendBuf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x824B80,
	//  objdump): resolves this vehicle's controller nodes
	//  by name with FindNode_Impl (@0x88EB60) on this node
	//  ({0, name} buffers; a third native buffer word
	//  holds the current-local-offset value and is
	//  dropped here), journaling after each find and
	//  storing the result word: "MoveCtrl" 0xD ->
	//  params+0x48, "Navigator" 0xF -> +0x50, "Sound
	//  Controller" 0x10 -> +0x54, "AICtrl" 0xE -> +0x4C,
	//  "Door_Left_01" 3 -> +0x18, "TargetCtrl" 6 -> +0x24,
	//  "CameraCtrl" 2 -> +0x14, "DamageCtrl" 0x12 ->
	//  +0x5C, "CollisionWarning" 0x18 -> +0x74,
	//  "Window_Front" 0x17 -> +0x70,
	//  "UseVehicleTrigger" 0x13 -> +0x60, "TrafficData"
	//  7 -> +0x28, "Shadow_back" 0x21 -> +0x98. A nonzero
	//  Shadow_back result gets TriggerScript (0x3A, 0x3A,
	//  {this node}) (@0x86A2B0). "Physics_01_ForPlaceholder"
	//  is stored into thread local slot 0 (no journal);
	//  a nonzero result is flagged via Helper_62E140
	//  under CommonScriptNode. Then "Civil_driving" 0x24
	//  -> params+0xAC, "TrafficCollisionProbe" 8 ->
	//  +0x2C, "InterestPoint" 0x11 -> +0x58, Helper_62E180
	//  on pair {params+0x58 word, 2} under
	//  CommonScriptNode, Helper_62E140 on {params+0x58
	//  word} under CommonScriptNode, and finally
	//  SetUserType(GetUserType() | 0x200000)
	//  (@0x48F390/@0x48F3A0) on this node. A saved
	//  callstack ref after any step bails straight to
	//  the tail decrease (@0x48CD50), skipping the rest
	//  including the user-type tail.
	static void State_824B80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		auto findStep = [&](const char* name, int journal, int paramsOffset) -> bool
		{
			int findArgs[2] = {0, (int)(uintptr_t)name};
			node->FindNode_Impl(findArgs);
			node->_86B4B0((uint32_t)journal);
			params[paramsOffset / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			return !thread->HasCallStackRef();
		};

		if (!findStep("MoveCtrl", 0xD, 0x48)) goto TAIL;
		if (!findStep("Navigator", 0xF, 0x50)) goto TAIL;
		if (!findStep("Sound Controller", 0x10, 0x54)) goto TAIL;
		if (!findStep("AICtrl", 0xE, 0x4C)) goto TAIL;
		if (!findStep("Door_Left_01", 3, 0x18)) goto TAIL;
		if (!findStep("TargetCtrl", 6, 0x24)) goto TAIL;
		if (!findStep("CameraCtrl", 2, 0x14)) goto TAIL;
		if (!findStep("DamageCtrl", 0x12, 0x5C)) goto TAIL;
		if (!findStep("CollisionWarning", 0x18, 0x74)) goto TAIL;
		if (!findStep("Window_Front", 0x17, 0x70)) goto TAIL;
		if (!findStep("UseVehicleTrigger", 0x13, 0x60)) goto TAIL;
		if (!findStep("TrafficData", 7, 0x28)) goto TAIL;
		if (!findStep("Shadow_back", 0x21, 0x98)) goto TAIL;
		if (params[0x98 / sizeof(uint32_t)] != 0)
		{
			Node* const shadowNode =
				(Node*)(uintptr_t)params[0x98 / sizeof(uint32_t)];
			int trigBuf[1] = { (int)(uintptr_t)node };
			shadowNode->TriggerScript(0x3A, 0x3A, (const uint8_t*)trigBuf);
			if (thread->HasCallStackRef()) goto TAIL;
		}
		{
			int findArgs[2] = {0, (int)(uintptr_t)"Physics_01_ForPlaceholder"};
			node->FindNode_Impl(findArgs);
			thread->CurrentLocalSlot(0) = findArgs[0];
			if (thread->HasCallStackRef()) goto TAIL;
			if (findArgs[0] != 0)
			{
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				int target = findArgs[0];
				Helper_62E140(thread, &target);
				if (thread->HasCallStackRef()) goto TAIL;
			}
		}
		if (!findStep("Civil_driving", 0x24, 0xAC)) goto TAIL;
		if (!findStep("TrafficCollisionProbe", 8, 0x2C)) goto TAIL;
		if (!findStep("InterestPoint", 0x11, 0x58)) goto TAIL;
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			int pair180[2] = { (int)params[0x58 / sizeof(uint32_t)], 2 };
			Helper_62E180(thread, pair180);
			if (thread->HasCallStackRef()) goto TAIL;
			int target = (int)params[0x58 / sizeof(uint32_t)];
			Helper_62E140(thread, &target);
			if (thread->HasCallStackRef()) goto TAIL;
		}
		node->SetUserType(node->GetUserType() | 0x200000);

	TAIL:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x824F90,
	//  objdump): reads the params+0x48 node's params byte
	//  at +0x284; zero sets this node's LOD threshold
	//  (@0x5406A0) to 0.11f and fade threshold
	//  (@0x540730) to 0.08f twice, nonzero sets LOD to
	//  0.01f. When params+0x2C is nonzero: its params
	//  +0xC8 word = 1, property 0xF3 = 15.0f
	//  (CallPropertySetter @0x86A6C0), its params+0xE8
	//  word = CommonScriptNode params+0xD4 word; a saved
	//  callstack ref then bails to the tail, otherwise
	//  TriggerScript (0x3A, 0x3A, {this node})
	//  (@0x86A2B0) on it; another saved ref bails,
	//  otherwise global script 0x15C (@0x86A340) on the
	//  CacheScriptNode params+0x254 node's params+0x70
	//  node with {this node}; tail decrease
	//  (@0x48CD50).
	static void State_824F90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		Node* const node48 = (Node*)(uintptr_t)params[0x48 / sizeof(uint32_t)];
		bool flag284 = false;
		if (node48 && node48->m_Parameters)
			flag284 = *(const uint8_t*)((const char*)node48->m_Parameters + 0x284) != 0;
		if (!flag284)
		{
			node->SetLodThreshold(0.11f);
			node->SetFadeThreshold(0.08f);
			node->SetFadeThreshold(0.08f);
		}
		else
		{
			node->SetLodThreshold(0.01f);
		}

		Node* const node2C = (Node*)(uintptr_t)params[0x2C / sizeof(uint32_t)];
		if (node2C)
		{
			if (node2C->m_Parameters)
			{
				node2C->m_Parameters[0xC8 / sizeof(uint32_t)] = 1;
				const float f15 = 15.0f;
				node2C->CallPropertySetter(0xF3, &f15);
				node2C->m_Parameters[0xE8 / sizeof(uint32_t)] =
					ParamWord(CommonScriptNode, 0xD4);
			}
			if (!thread->HasCallStackRef())
			{
				int trigBuf[1] = { (int)(uintptr_t)node };
				node2C->TriggerScript(0x3A, 0x3A, (const uint8_t*)trigBuf);
				if (!thread->HasCallStackRef())
				{
					int buf15C[1] = { (int)(uintptr_t)node };
					Trig86A340(
						(Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x70),
						0x15C, buf15C);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x824AF0,
	//  objdump): clears params+0x6C through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (journal 0x16, writing pair[0]
	//  back); when no saved callstack ref exists on the
	//  thread, clears params+0x7C the same way (journal
	//  0x1A); tail decrease (@0x48CD50).
	static void State_824AF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		auto clearStep = [&](int byteOffset, int journal)
		{
			uint32_t pair[2] = {0, params[byteOffset / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0((uint32_t)journal);
			params[byteOffset / sizeof(uint32_t)] = pair[0];
		};

		clearStep(0x6C, 0x16);
		if (!thread->HasCallStackRef())
			clearStep(0x7C, 0x1A);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x15F (@0x825790,
	//  objdump): direct-sends (@0x869E60) script -0xB
	//  (null args) to the params+0x48 node; tail decrease
	//  (@0x48CD50).
	static void State_825790(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript869E60(
			node ? (Node*)(uintptr_t)ParamWord(node, 0x48) : nullptr,
			-0xB, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x8250D0,
	//  objdump): direct-sends (@0x869E60, null args) to
	//  the params+0x54 node (script -2), +0x50 (-4),
	//  +0x4C (-2), +0x5C (-3) and +0x24 (-2) nodes in
	//  turn, each only when its word is nonzero and each
	//  followed by a saved-callstack-ref bail to the
	//  tail; when params+0x84 is nonzero, script -4 with
	//  {this node} to the CacheScriptNode params+0x254
	//  node's params+0x40 node (saved ref bails). Then
	//  FindNode_Impl (@0x88EB60) "Mainbody" on this node
	//  and "Roof_grab_position" on the Mainbody result,
	//  journal 0x1A, params+0x7C = second result; a saved
	//  ref bails, otherwise stores method information
	//  pairing Handler_824A70 -> Handler_824650 on this
	//  node with GlobalScriptsArray[239] (@0xA3BB60) via
	//  @0x48CE10 (field_4 = 0); tail decrease
	//  (@0x48CD50).
	static void State_8250D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		auto sendStep = [&](int paramsOffset, int scriptId) -> bool
		{
			if (params[paramsOffset / sizeof(uint32_t)] == 0)
				return true;
			SendScript869E60(
				(Node*)(uintptr_t)params[paramsOffset / sizeof(uint32_t)],
				scriptId, nullptr);
			return !thread->HasCallStackRef();
		};

		if (!sendStep(0x54, -2)) goto TAIL;
		if (!sendStep(0x50, -4)) goto TAIL;
		if (!sendStep(0x4C, -2)) goto TAIL;
		if (!sendStep(0x5C, -3)) goto TAIL;
		if (!sendStep(0x24, -2)) goto TAIL;
		if (params[0x84 / sizeof(uint32_t)] != 0)
		{
			int sendBuf[1] = { (int)(uintptr_t)node };
			SendScript869E60(
				(Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x40),
				-4, sendBuf);
			if (thread->HasCallStackRef()) goto TAIL;
		}
		{
			int findMain[2] = {0, (int)(uintptr_t)"Mainbody"};
			node->FindNode_Impl(findMain);
			Node* const mainNode = (Node*)(uintptr_t)findMain[0];
			int findRoof[2] = {0, (int)(uintptr_t)"Roof_grab_position"};
			if (mainNode)
				mainNode->FindNode_Impl(findRoof);
			node->_86B4B0(0x1A);
			params[0x7C / sizeof(uint32_t)] =
				mainNode ? (uint32_t)findRoof[0] : 0;
		}
		if (thread->HasCallStackRef()) goto TAIL;
		thread->StoreMethodInformation(&Handler_824A70, 0, &Handler_824650,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[239]);

	TAIL:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x162 (@0x825210,
	//  objdump): zeroes thread local slot 1 float,
	//  journals 1, stores args word 0 into params+0x10,
	//  journals 0xC on the params+0x14 node and sets its
	//  params+0xA0 float by args word 0 (2 -> 0.2f,
	//  0x19 -> 0.5f, 0x1A -> 0.6f, else 1.0f).
	//  Direct-sends (@0x869E60) script -0x13 to the
	//  params+0x4C node with {args words 1..5}; a saved
	//  callstack ref bails to the tail. Then script
	//  -0x13 (null args) to the params+0x54 node when
	//  nonzero (saved ref bails), and global script
	//  0x13E (@0x86A340, null args) on the params+0x18
	//  node when nonzero (saved ref bails). Finally the
	//  params+0x5C node drives two list sweeps: journal
	//  7 / list380 (@0xA3BD94) op3 over {its params+0x20
	//  word}, journal 8 / list25 (@0xA3B808) op3 over
	//  {its params+0x24 word}; per index i in
	//  [0, params+0x28 count): journal 7, journal 3,
	//  GetPos (@0x483620) of its params+0x10 list chain
	//  element i, list380 op9 push {pos vec3, params+0x20
	//  word}; journal 8, journal 3, GetOrient
	//  (@0x483680) of the same element, list25 op9 push
	//  {orient vec4, params+0x24 word}. Afterwards:
	//  journal 0xDB on CacheScriptNode, the Cache
	//  params+0x3EC list chain element at params+0x10
	//  index goes to thread local slot 4; when nonzero,
	//  poll property 6 (@0x869E80) times 100.0f journals
	//  0x28 on the params+0x4C node and stores the int
	//  into its params+0xD4; journal 0x28 again and
	//  params+0xD4 = 0x1F4; stores method information
	//  pairing Handler_824A70 -> Handler_824650 on this
	//  node with GlobalScriptsArray[239] (@0xA3BB60) via
	//  @0x48CE10 (field_4 = 0); tail decrease
	//  (@0x48CD50). Null guards are port-side.
	static void State_825210(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const uint32_t* const argWords = (const uint32_t*)args;
		auto argWord = [&](int index) -> uint32_t
		{
			return argWords ? argWords[index] : 0;
		};

		*reinterpret_cast<float*>(&thread->CurrentLocalSlot(1)) = 0.0f;
		node->_86B4B0(1);
		params[0x10 / sizeof(uint32_t)] = argWord(0);
		{
			Node* const node14 = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
			float valueA0 = 1.0f;
			if (argWord(0) == 2)
				valueA0 = 0.2f;
			else if (argWord(0) == 0x19)
				valueA0 = 0.5f;
			else if (argWord(0) == 0x1A)
				valueA0 = 0.6f;
			if (node14)
			{
				node14->_86B4B0(0xC);
				if (node14->m_Parameters)
					*reinterpret_cast<float*>(&node14->m_Parameters[0xA0 / sizeof(uint32_t)]) = valueA0;
			}
		}
		{
			int sendBuf[5] = { (int)argWord(1), (int)argWord(2), (int)argWord(3),
			                   (int)argWord(4), (int)argWord(5) };
			SendScript869E60((Node*)(uintptr_t)params[0x4C / sizeof(uint32_t)],
			                 -0x13, sendBuf);
		}
		if (thread->HasCallStackRef()) goto TAIL;
		if (params[0x54 / sizeof(uint32_t)] != 0)
		{
			SendScript869E60((Node*)(uintptr_t)params[0x54 / sizeof(uint32_t)],
			                 -0x13, nullptr);
			if (thread->HasCallStackRef()) goto TAIL;
		}
		if (params[0x18 / sizeof(uint32_t)] != 0)
		{
			Trig86A340((Node*)(uintptr_t)params[0x18 / sizeof(uint32_t)],
			           0x13E, nullptr);
			if (thread->HasCallStackRef()) goto TAIL;
		}
		{
			Node* const node5C = (Node*)(uintptr_t)params[0x5C / sizeof(uint32_t)];
			DataType* const list380 = (DataType*)GlobalScriptsArray[380];
			DataType* const list25 = (DataType*)GlobalScriptsArray[25];
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (node5C && node5C->m_Parameters)
			{
				uint32_t* const params5C = node5C->m_Parameters;
				node5C->_86B4B0(7);
				{
					int buf[2] = {0, (int)params5C[0x20 / sizeof(uint32_t)]};
					if (list380)
						list380->PerformOperation(3, buf);
				}
				node5C->_86B4B0(8);
				{
					int buf[2] = {0, (int)params5C[0x24 / sizeof(uint32_t)]};
					if (list25)
						list25->PerformOperation(3, buf);
				}
				thread->CurrentLocalSlot(3) = 0;
				const int32_t count = (int32_t)params5C[0x28 / sizeof(uint32_t)];
				for (int i = 0; i < count; ++i)
				{
					Node* const elem = ElemAt(params5C[0x10 / sizeof(uint32_t)], i, list65);
					node5C->_86B4B0(7);
					node5C->_86B4B0(3);
					{
						Vector4f pos;
						if (elem)
							elem->GetPos(pos);
						int buf9[4] = { (int)*(const uint32_t*)&pos.x,
						                (int)&params5C[0x20 / sizeof(uint32_t)],
						                (int)*(const uint32_t*)&pos.y,
						                (int)*(const uint32_t*)&pos.z };
						if (list380)
							list380->PerformOperation(9, buf9);
					}
					node5C->_86B4B0(8);
					node5C->_86B4B0(3);
					{
						float orient[4] = {0.0f, 0.0f, 0.0f, 0.0f};
						if (elem)
							elem->GetOrient(*reinterpret_cast<Orientation*>(orient));
						int buf9[5] = { (int)*(const uint32_t*)&orient[0],
						                (int)&params5C[0x24 / sizeof(uint32_t)],
						                (int)*(const uint32_t*)&orient[1],
						                (int)*(const uint32_t*)&orient[2],
						                (int)*(const uint32_t*)&orient[3] };
						if (list25)
							list25->PerformOperation(9, buf9);
					}
					thread->CurrentLocalSlot(3) = i + 1;
				}
			}
		}
		{
			CacheScriptNode->_86B4B0(0xDB);
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			Node* const elem3EC = ElemAt(ParamWord(CacheScriptNode, 0x3EC),
			                             (int)params[0x10 / sizeof(uint32_t)], list65);
			thread->CurrentLocalSlot(4) = (int)(uintptr_t)elem3EC;
			Node* const node4C = (Node*)(uintptr_t)params[0x4C / sizeof(uint32_t)];
			if (elem3EC)
			{
				uint32_t poll6 = 0;
				PollWord_869E80(elem3EC, 6, poll6);
				const float scaled =
					*reinterpret_cast<const float*>(&poll6) * 100.0f;
				if (node4C)
				{
					node4C->_86B4B0(0x28);
					if (node4C->m_Parameters)
						node4C->m_Parameters[0xD4 / sizeof(uint32_t)] =
							(uint32_t)(int)scaled;
				}
			}
			if (node4C)
			{
				node4C->_86B4B0(0x28);
				if (node4C->m_Parameters)
					node4C->m_Parameters[0xD4 / sizeof(uint32_t)] = 0x1F4;
			}
		}
		thread->StoreMethodInformation(&Handler_824A70, 0, &Handler_824650,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[239]);

	TAIL:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x163 (@0x825650,
	//  objdump): journals 0x28 on the params+0x4C node
	//  and zeroes its params+0xD4 word; builds the
	//  0xD7 trigger buffer {params+0x4C-node params+0xB0
	//  float + 10.0f, CommonScriptNode params+0x84 word,
	//  CommonScriptNode params+0x84 word, 0, this node's
	//  worldpos x/y/z (GetWorldPos @0x88CA80 overwrites
	//  the native constant-pool vec4 buffer), 1} and
	//  triggers global script 0xD7 (@0x86A340) on this
	//  node; tail decrease (@0x48CD50). The buffer layout
	//  is reconstructed from the native aliased stores.
	static void State_825650(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		Node* const node4C = (Node*)(uintptr_t)params[0x4C / sizeof(uint32_t)];
		float sumB0 = 0.0f;
		if (node4C)
		{
			node4C->_86B4B0(0x28);
			if (node4C->m_Parameters)
			{
				node4C->m_Parameters[0xD4 / sizeof(uint32_t)] = 0;
				sumB0 = *reinterpret_cast<const float*>(
					&node4C->m_Parameters[0xB0 / sizeof(uint32_t)]) + 10.0f;
			}
		}
		Vector4f vec;
		node->GetWorldPos(vec);
		int bufD7[8] = {
			(int)*(const uint32_t*)&sumB0,
			(int)ParamWord(CommonScriptNode, 0x84),
			(int)ParamWord(CommonScriptNode, 0x84),
			0,
			(int)*(const uint32_t*)&vec.x,
			(int)*(const uint32_t*)&vec.y,
			(int)*(const uint32_t*)&vec.z,
			1
		};
		Trig86A340(node, 0xD7, bufD7);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x164 (@0x825750,
	//  objdump): runs Helper_824A10(thread); when no
	//  saved callstack ref exists on the thread afterwards,
	//  stores method information pairing
	//  Handler_824A70 -> Handler_824650 on this node with
	//  GlobalScriptsArray[239] (@0xA3BB60) via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_825750(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_824A10(thread);
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_824A70, 0, &Handler_824650,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[239]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x165 (@0x8257B0,
	//  objdump): direct-sends (@0x869E60) script -0x18
	//  (null args) to the params+0x54 node; tail decrease
	//  (@0x48CD50).
	static void State_8257B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript869E60(
			node ? (Node*)(uintptr_t)ParamWord(node, 0x54) : nullptr,
			-0x18, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x166 (@0x8257D0,
	//  objdump): when (CacheScriptNode params+0x274
	//  node's params+4 word - params+0x30 word) > 0x1F4,
	//  or params+0x28 node's params+0x18 word != 1 (when
	//  the diff is within range): journals 9 on this
	//  node, params+0x30 = diff base word - 0x32C (300),
	//  and when params+0x28 is nonzero journals 5 on it
	//  and sets its params+0x18 word = 2; tail decrease
	//  (@0x48CD50).
	static void State_8257D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
		const int32_t base = cache274 ? (int32_t)ParamWord(cache274, 0x04) : 0;
		const int32_t diff = base - (int32_t)params[0x30 / sizeof(uint32_t)];
		bool apply = diff > 0x1F4;
		if (!apply)
		{
			Node* const node28 = (Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)];
			if (!node28 || ParamWord(node28, 0x18) != 1)
				apply = true;
		}
		if (apply)
		{
			node->_86B4B0(9);
			params[0x30 / sizeof(uint32_t)] = (uint32_t)(base - 300);
			Node* const node28 = (Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)];
			if (node28)
			{
				node28->_86B4B0(5);
				if (node28->m_Parameters)
					node28->m_Parameters[0x18 / sizeof(uint32_t)] = 2;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x167 (@0x825BE0,
	//  objdump): journals 4, stores args word 0 into
	//  params+0x1C; when that word, params+0x44 and
	//  params+0x88 are all zero, flags this node via
	//  Helper_62E140 under CommonScriptNode with target
	//  slot {this node}; tail decrease (@0x48CD50).
	static void State_825BE0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(4);
			const uint32_t arg0 = args ? *(const uint32_t*)args : 0;
			params[0x1C / sizeof(uint32_t)] = arg0;
			if (arg0 == 0 &&
			    params[0x44 / sizeof(uint32_t)] == 0 &&
			    params[0x88 / sizeof(uint32_t)] == 0)
			{
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				int target = (int)(uintptr_t)node;
				Helper_62E140(thread, &target);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x168 (@0x825C80,
	//  objdump): runs Helper_824760(thread, &buf{0, args
	//  word 1}) and stores buf word 0 into args word 0;
	//  tail decrease (@0x48CD50).
	static void State_825C80(ScriptThread* thread, void* args)
	{
		uint32_t outSlot[2] = {0, args ? ((const uint32_t*)args)[1] : 0};
		Helper_824760(thread, outSlot);
		if (args)
			((uint32_t*)args)[0] = outSlot[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x169 (@0x824730,
	//  objdump): stores method information pairing
	//  Handler_8246C0 -> null on this node with a null
	//  baked dummy (field_4 = -1, @0x48CDF0); tail
	//  decrease (@0x48CD50).
	static void State_824730(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_8246C0, -1, nullptr,
		                               node, nullptr);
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

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (camera_basic_ai PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies (see Node.cpp).
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	// Resolve a cached entity by index through the port's list storage API.
	// Native segmented-list offsets do not describe the C++ vector handle.
	static Node* ElemAt(uint32_t listWord, int index, DataType* listType)
	{
		//  Port lists are ListType::ListStorage (std::vector<char>), not the
		//  native list header; use the checked ListType accessor.
		if (!listWord || !listType || listType->TypeId != DataType::TYPE_LIST)
			return nullptr;
		return (Node*)(uintptr_t)static_cast<ListType*>(listType)->ReadElementWord(listWord, index);
	}

	//  Purpose: element-size word of a list type ([type+0x24],
	//  signed); zero when the type is missing (port guard).
	static int32_t ListElemSize(DataType* listType)
	{
		return listType ? *(const int32_t*)((const char*)listType + 0x24) : 0;
	}

	//  Purpose: pair-flag helper @0x62E140 (cdecl (thread,
	//  &targetSlot); bird_root Helper_62E140 precedent): the
	//  caller sets CurrentScriptNode to CommonScriptNode
	//  before the call; bails when the target word equals
	//  the common node's params+0x84 word, when its
	//  params+0x88 word is nonzero, or when the target is
	//  null; otherwise sets the target node's Disable flag
	//  bit ((flags & 0xFFE) | 1).
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xffe) | 1));
	}

	//  Purpose: pair-flag helper @0x62E180 (cdecl (thread,
	//  pair); DoorRoot Helper_62E180 precedent): sets the
	//  low flag bits of pair[0]'s node from pair[1]
	//  ((flags & 0xFFF) | pair[1]); null node is a no-op.
	static void Helper_62E180(ScriptThread*, const int* pair)
	{
		Node* target = pair ? (Node*)(uintptr_t)(uint32_t)pair[0] : nullptr;
		if (!target)
			return;
		//  Port guard: pair[0] comes from a param slot (raw pointer in the
		//  port, resolved fresh in native), so it can name a node that was
		//  destroyed since; SetFlags is virtual and a recycled chunk's vtable
		//  faults before the callee's own liveness check.
		if (!Node::IsIntactNode(target))
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xfff) | (uint32_t)pair[1]));
	}

	//  Purpose: vehicle settle helper @0x824A10 (cdecl
	//  (thread, 0); called by State_825750): journals 5,
	//  zeroes params+0x20, direct-sends (@0x869E60) script
	//  -10 (null args) to the params+0x48 node; a saved
	//  callstack ref returns; then script -4 to the
	//  params+0x4C node (saved ref returns); then script
	//  -6 to the params+0x50 node.
	static void Helper_824A10(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		node->_86B4B0(5);
		params[0x20 / sizeof(uint32_t)] = 0;
		SendScript869E60((Node*)(uintptr_t)params[0x48 / sizeof(uint32_t)], -10, nullptr);
		if (thread && thread->HasCallStackRef())
			return;
		SendScript869E60((Node*)(uintptr_t)params[0x4C / sizeof(uint32_t)], -4, nullptr);
		if (thread && thread->HasCallStackRef())
			return;
		SendScript869E60((Node*)(uintptr_t)params[0x50 / sizeof(uint32_t)], -6, nullptr);
	}

	//  Purpose: vehicle probe-snap helper @0x824760 (cdecl
	//  (thread, &buf{out, nodeWord}); called by State_825C80;
	//  character_root Helper_5C2DD0 sibling shape):
	//  GetSharedProbe (@0x88C790) on this node -> probe;
	//  bail on saved callstack ref between steps.
	//  TriggerGlobalScript 0xB8 (null args) on the probe;
	//  GetWorldPos (@0x88CA80) on the buf node word,
	//  SetPos (@0x88D6C0, w = 0) of that vec3 on the probe;
	//  probe raw +0xF0 float = 1.5f, property 0xF3 = 3.0f
	//  (CallPropertySetter @0x86A6C0) on the probe, probe
	//  raw +0xC8 = 1, probe raw +0xE8 = CommonScriptNode
	//  params+0xBC word; TriggerScript (0x3A, 0x3A,
	//  {this node word}) and (0x3A, 0x3A, {buf node word})
	//  (@0x86A2B0) on the probe; when property 0x63E
	//  (@0x86A6A0) on the buf node word is nonzero,
	//  TriggerScript (0x3A, 0x3A, {that word}) on the
	//  probe; TriggerScript (0x44, 0xAE, null) on the
	//  probe; ConvertVecToWorld (@0x88C900 wrapper) on
	//  the buf node for {0,0,2.0} and {0,0,-2.0};
	//  TriggerScript (0x46, 0xB0, {0, -1, conv1, conv2})
	//  on the probe with an 8-word buffer reconstructed
	//  from the native aliased stores (sibling precedent):
	//  a nonzero result word writes buf[0] = 0, otherwise
	//  buf[0] = 1 (native success store reads a
	//  stack-aliased word; sibling Helper_5C2DD0 writes 1).
	static void Helper_824760(ScriptThread* thread, uint32_t* outSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !outSlot)
			return;
		CollisionProbe* probe = nullptr;
		node->GetSharedProbe(&probe);
		Node* const probeNode = reinterpret_cast<Node*>(probe);
		auto bail = [&]() { return thread && thread->HasCallStackRef(); };
		if (bail())
			return;
		Trig86A340(probeNode, 0xB8, nullptr);
		if (bail())
			return;
		Node* const argNode = (Node*)(uintptr_t)outSlot[1];
		Vector4f pos;
		if (argNode)
			argNode->GetWorldPos(pos);
		{
			Vector4f setPos = pos;
			setPos.a = 0.0f;
			if (probeNode)
				probeNode->SetPos(setPos);
		}
		if (bail())
			return;
		if (probe)
			*reinterpret_cast<float*>(reinterpret_cast<char*>(probe) + 0xF0) = 1.5f;
		if (bail())
			return;
		{
			const float f3 = 3.0f;
			if (probeNode)
				probeNode->CallPropertySetter(0xF3, &f3);
		}
		if (probe)
		{
			*reinterpret_cast<uint32_t*>(reinterpret_cast<char*>(probe) + 0xC8) = 1;
			*reinterpret_cast<uint32_t*>(reinterpret_cast<char*>(probe) + 0xE8) =
				ParamWord(CommonScriptNode, 0xBC);
		}
		if (bail())
			return;
		{
			int buf[1] = { (int)(uintptr_t)node };
			if (probeNode)
				probeNode->TriggerScript(0x3A, 0x3A, (const uint8_t*)buf);
		}
		if (bail())
			return;
		{
			int buf[1] = { (int)outSlot[1] };
			if (probeNode)
				probeNode->TriggerScript(0x3A, 0x3A, (const uint8_t*)buf);
		}
		if (bail())
			return;
		{
			uint32_t prop63E = 0;
			if (argNode)
				argNode->GetScriptEntityPropertyValue(0x63E, (uint8_t*)&prop63E);
			if (prop63E != 0)
			{
				if (argNode)
					argNode->GetScriptEntityPropertyValue(0x63E, (uint8_t*)&prop63E);
				int buf[1] = { (int)prop63E };
				if (probeNode)
					probeNode->TriggerScript(0x3A, 0x3A, (const uint8_t*)buf);
				if (bail())
					return;
			}
		}
		if (probeNode)
			probeNode->TriggerScript(0x44, 0xAE, nullptr);
		if (bail())
			return;
		auto convertToWorld = [&](float inZ, float* out3)
		{
			Vector4f inVec(0.0f, 0.0f, inZ, 0.0f);
			Vector4f outVec = inVec;
			if (argNode)
				argNode->ConvertToWorldSpace(outVec, inVec);
			const float* of = reinterpret_cast<const float*>(&outVec);
			out3[0] = of[0];
			out3[1] = of[1];
			out3[2] = of[2];
		};
		float conv1[3] = {};
		convertToWorld(2.0f, conv1);
		if (bail())
			return;
		float conv2[3] = {};
		convertToWorld(-2.0f, conv2);
		if (bail())
			return;
		int buf[8] = { 0, -1,
		               (int)*(const uint32_t*)&conv1[0],
		               (int)*(const uint32_t*)&conv1[1],
		               (int)*(const uint32_t*)&conv1[2],
		               (int)*(const uint32_t*)&conv2[0],
		               (int)*(const uint32_t*)&conv2[1],
		               (int)*(const uint32_t*)&conv2[2] };
		if (probeNode)
			probeNode->TriggerScript(0x46, 0xB0, (const uint8_t*)buf);
		outSlot[0] = buf[0] != 0 ? 0 : 1;
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("vehicle_root", "Model", false, true);

		//  *(inst+0x60) = 0x824A70 (native ctor).
		inst->SetField60(&Handler_824A70);

		inst->AddMember(0x373, (char*)"1", 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x623, nullptr, 0);
		inst->AddMember(0x624, nullptr, 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x616, nullptr, 0);
		inst->AddMember(0x625, nullptr, 0);
		inst->AddMember(0x626, nullptr, 0);
		inst->AddMember(0x627, nullptr, 0);
		inst->AddMember(0x628, (char*)"-10000", 0);
		inst->AddMember(0x629, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x62a, (char*)"6", 0);
		inst->AddMember(0x62b, (char*)"0", 0);
		inst->AddMember(0xf5, nullptr, 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0x62c, nullptr, 0);
		inst->AddMember(0x62d, nullptr, 0);
		inst->AddMember(0x62e, nullptr, 0);
		inst->AddMember(0x13a, nullptr, 0);
		inst->AddMember(0x62f, nullptr, 0);
		inst->AddMember(0x630, nullptr, 0);
		inst->AddMember(0x2a8, (char*)"2", 0);
		inst->AddMember(0x631, nullptr, 0);
		inst->AddMember(0x632, nullptr, 0);
		inst->AddMember(0x633, nullptr, 0);
		inst->AddMember(0x2ab, nullptr, 0);
		inst->AddMember(0x634, nullptr, 0);
		inst->AddMember(0x635, (char*)"false", 0);
		inst->AddMember(0x636, (char*)"false", 0);
		inst->AddMember(0x637, (char*)"false", 0);
		inst->AddMember(0x638, (char*)"1", 0);
		inst->AddMember(0x639, (char*)"true", 0);
		inst->AddMember(0x63a, nullptr, 0);
		inst->AddMember(0x63b, nullptr, 0);
		inst->AddMember(0x63c, nullptr, 0);
		inst->AddMember(0x63d, (char*)"1.000000", 0);
		inst->AddMember(0x374, nullptr, 0);

		inst->AddMethod(0xc0, &Handler_824A70, &State_8255F0);
		inst->AddMethod(0xc1, &Handler_824A70, &State_825610);
		inst->AddMethod(0xca, &Handler_824A70, &State_825C40);
		inst->AddMethod(0xd7, &Handler_824A70, &State_825840);
		inst->AddMethod(0x13a, &Handler_824A70, &State_824B80);
		inst->AddMethod(0x13b, &Handler_824A70, &State_824F90);
		inst->AddMethod(0x13c, &Handler_824A70, &State_824AF0);
		inst->AddMethod(0x15f, &Handler_824A70, &State_825790);
		inst->AddMethod(0x161, &Handler_824A70, &State_8250D0);
		inst->AddMethod(0x162, &Handler_824A70, &State_825210);
		inst->AddMethod(0x163, &Handler_824A70, &State_825650);
		inst->AddMethod(0x164, &Handler_824A70, &State_825750);
		inst->AddMethod(0x165, &Handler_824A70, &State_8257B0);
		inst->AddMethod(0x166, &Handler_824A70, &State_8257D0);
		inst->AddMethod(0x167, &Handler_824A70, &State_825BE0);
		inst->AddMethod(0x168, &Handler_824A70, &State_825C80);
		inst->AddMethod(0x169, &Handler_8246C0, &State_824730);

		inst->AddLocal(&Handler_824A70, nullptr);
		inst->AddLocal(&Handler_824A70, tNUMBER);
		inst->AddLocal(&Handler_824A70, tINTEGER);
		inst->AddLocal(&Handler_824A70, nullptr);
		inst->AddLocal(&Handler_824650, nullptr);
		inst->AddLocal(&Handler_8246C0, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

vehicle_root::Create();
