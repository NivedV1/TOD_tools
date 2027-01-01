class trackMoveCtrl : public Scriptbaked
{
public:
	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (native passes a stack slot; missing properties leave
	//  zero here, camera_system PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyId, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyId, (int*)&out);
	}

	//  Purpose: poll one entity property word (@0x86A6A0
	//  GetScriptEntityPropertyValue) into out (out zeroed first).
	static void PollWord_86A6A0(Node* node, int propertyId, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}

	//  Purpose: native @0x62E180 helper (pair form): OR the pair
	//  mask word into the target's low flag bits,
	//  SetFlags((flags & 0xFFF) | pair[1]) (pallet precedent).
	static void Helper_62E180(uint32_t pair[2])
	{
		Node* target = (Node*)(uintptr_t)pair[0];
		if (target)
			target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: native @0x62E1B0 helper (pair form): clear the
	//  pair mask bits from the target's low flag bits,
	//  SetFlags((flags & ~mask) & 0xFFF) (pallet precedent).
	static void Helper_62E1B0(uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		const uint32_t mask = pair[1];
		target->SetFlags((int)((target->m_Flags.m_Flags & ~mask) & 0xFFF));
	}

	//  Purpose: string equality for the native tSTRING
	//  PerformOperation compares (op 1 ==, op 2 !=; inline params
	//  {out, char* a, char* b}, result in params[0]). The repo
	//  StringType inherits the no-op DataType::PerformOperation,
	//  so the compare is modelled directly (DoorRoot precedent).
	//  Null names read as "" (native GetName @48C3E0 fallback).
	static bool StringEqual(const char* a, const char* b)
	{
		const char* sa = a ? a : "";
		const char* sb = b ? b : "";
		while (*sa && *sa == *sb)
		{
			++sa;
			++sb;
		}
		return *sa == *sb;
	}

	//  Purpose: one native gate check (thread+0x3C saved-callstack
	//  ref present -> PopFromStackAndSetCurrent(n) @48E8F0):
	//  returns -1 when the caller must take the pop-exit path,
	//  1 for a plain return, 0 to continue. The repeated inline
	//  gate idiom of the other script headers, factored for the
	//  two large track handlers below.
	static int GatePop(ScriptThread* thread, int n)
	{
		if (!thread->HasCallStackRef())
			return 0;
		const int result = thread->PopFromStackAndSetCurrent(n);
		if (result == -1)
			return -1;
		if (result == 1)
			return 1;
		return 0;
	}

	//  Purpose: park thread handler @0x7BD980 (field_60; thread
	//  handler for methods 0x13A/0x13C/0x13E; objdump):
	//  AdjustStackSize(1) on state 0, states 1/2 gate pop(2) with
	//  one stack-size decrement on the -1/default pop paths, then
	//  the park epilogue (state=1, Sleeping set / SleepRealTime
	//  clear, GetSceneTime, SetSleepUntil(-1)).
	static void Handler_7BD980(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: park thread handler @0x7BD7F0 (thread handler for
	//  methods 0x2B8-0x2BB; objdump): the no-adjust/no-decrement
	//  park variant -- no AdjustStackSize on state 0, states 1/2
	//  gate pop(2) with a plain pop on -1 (no stack-size
	//  decrement), 1 returns, default pops; park epilogue as in
	//  Handler_7BD980.
	static void Handler_7BD7F0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13C (@0x7BDA00,
	//  objdump): under CommonScriptNode (left set), clears any
	//  tagged-for-unload node in {params+0x14 word}
	//  (ClearNodePairIfTaggedForUnload @629490), journals
	//  _86B4B0(3) on this node and stores pair[0] back; if no
	//  callstack ref, repeats for {params+0x18 word} with
	//  _86B4B0(4). Ends with DecreaseStateMessageCount.
	//  Null guard is port-side.
	static void State_7BDA00(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		uint32_t pair[2] = {0, parameters[0x14 / sizeof(uint32_t)]};
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(3);
		parameters[0x14 / sizeof(uint32_t)] = pair[0];

		if (!thread->HasCallStackRef())
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair2[2] = {0, parameters[0x18 / sizeof(uint32_t)]};
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair2);
			node->_86B4B0(4);
			parameters[0x18 / sizeof(uint32_t)] = pair2[0];
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: shared body of the paired states for methods
	//  0x2B9 (@0x7BD860) and 0x2BA (@0x7BD8F0) (objdump): journals
	//  and stores args[0..5] into params
	//  +0x14/+0xB8/+0x28/+0x54/+0x58/+0xB4/+0x24 under journals
	//  3/0x19/8/0xF/0x10/0x18/7, with params+0x28 =
	//  directionFlag (-1 for 0x2BA, +1 for 0x2B9 as decoded).
	//  Ends with DecreaseStateMessageCount. Null guards port-side.
	static void ApplyTrackArgs(ScriptThread* thread, const uint32_t* args,
	                           int directionFlag)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(3);
		parameters[0x14 / sizeof(uint32_t)] = args[0];
		node->_86B4B0(0x19);
		parameters[0xB8 / sizeof(uint32_t)] = args[4];
		node->_86B4B0(8);
		parameters[0x28 / sizeof(uint32_t)] = (uint32_t)directionFlag;
		node->_86B4B0(0xf);
		parameters[0x54 / sizeof(uint32_t)] = args[1];
		node->_86B4B0(0x10);
		parameters[0x58 / sizeof(uint32_t)] = args[2];
		node->_86B4B0(0x18);
		parameters[0xB4 / sizeof(uint32_t)] = args[3];
		node->_86B4B0(7);
		parameters[0x24 / sizeof(uint32_t)] = args[5];

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2B9 (@0x7BD860,
	//  objdump): ApplyTrackArgs with params+0x28 = 1.
	static void State_7BD860(ScriptThread* thread, void* args)
	{
		ApplyTrackArgs(thread, (const uint32_t*)args, 1);
	}

	//  Purpose: paired state for method 0x2BA (@0x7BD8F0,
	//  objdump): ApplyTrackArgs with params+0x28 = -1.
	static void State_7BD8F0(ScriptThread* thread, void* args)
	{
		ApplyTrackArgs(thread, (const uint32_t*)args, -1);
	}

	//  Purpose: shared body of the paired states for methods
	//  0x2B8 (@0x7C4DD0) and 0x2BB (@0x7C4E50) (objdump): journals
	//  3/8/0x18/7 and stores args[0..3] into
	//  params+0x14/+0x28/+0xB4/+0x24, then installs the
	//  Handler_7BD7F0 -> nextHandler transition pair
	//  (@48CE10, field_4=0) on this node with the
	//  GlobalScriptsArray[283] script ([0xA3BC10]). Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void ApplyTrackStart(ScriptThread* thread, const uint32_t* args,
	                            void (*nextHandler)(ScriptThread*))
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(3);
		parameters[0x14 / sizeof(uint32_t)] = args[0];
		node->_86B4B0(8);
		parameters[0x28 / sizeof(uint32_t)] = args[3];
		node->_86B4B0(0x18);
		parameters[0xB4 / sizeof(uint32_t)] = args[1];
		node->_86B4B0(7);
		parameters[0x24 / sizeof(uint32_t)] = args[2];

		thread->StoreMethodInformation(&Handler_7BD7F0, 0, nextHandler,
		                               node, (Scriptbaked*)GlobalScriptsArray[283]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2B8 (@0x7C4DD0,
	//  objdump): ApplyTrackStart transitioning to
	//  Handler_7BE590.
	static void State_7C4DD0(ScriptThread* thread, void* args)
	{
		ApplyTrackStart(thread, (const uint32_t*)args, &Handler_7BE590);
	}

	//  Purpose: paired state for method 0x2BB (@0x7C4E50,
	//  objdump): ApplyTrackStart transitioning to
	//  Handler_7C32E0.
	static void State_7C4E50(ScriptThread* thread, void* args)
	{
		ApplyTrackStart(thread, (const uint32_t*)args, &Handler_7C32E0);
	}

	//  Purpose: paired state for the first method 0x2BC
	//  registration (@0x7C32B0, objdump): installs
	//  Handler_7BE590 -> null (@48CDF0, field_4=-1) on
	//  CurrentScriptNode with null script; tail
	//  DecreaseStateMessageCount.
	static void State_7C32B0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7BE590, -1, nullptr,
		                               ScriptThread::CurrentScriptNode, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for the second method 0x2BC
	//  registration (@0x7C4DA0, objdump): installs
	//  Handler_7C32E0 -> null (@48CDF0, field_4=-1) on
	//  CurrentScriptNode with null script; tail
	//  DecreaseStateMessageCount.
	static void State_7C4DA0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7C32E0, -1, nullptr,
		                               ScriptThread::CurrentScriptNode, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: shared init prefix of the paired states for
	//  methods 0x13A (@0x7BDA90) and 0x13E (@0x7BE030)
	//  (objdump, identical byte-for-byte modulo stack offsets):
	//  journaled zero/init writes -- params+0xB8=0 (19),
	//  +0x50=0.0f (0xE), +0x1C=0.0f (5), +0x24=0.0f (7),
	//  +0x28=1 (8), +0x2C..0x34=zero vec (9), +0x38=0.004f [0x9BFCE8]
	//  (0xA), +0x3C..0x44=zero vec (0xB), +0x14=0 (3), local
	//  slot0 (the tTRUTH local of Handler_7BD980) = 0 (0xC),
	//  +0x48=0 (0xD), +0x4C=0.0f (0xE), +0x50=0.0f again (0x18
	//  is journaled before the next store), +0xB4=1.0f
	//  ([0x9B33EC]) after journal 0x18. Journals listed in
	//  parentheses are the _86B4B0 ids preceding each store.
	static void InitParamsA(ScriptThread* thread, Node* node, uint32_t* parameters)
	{
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};

		node->_86B4B0(0x19);
		paramW(0xB8) = 0;
		node->_86B4B0(0xE);
		paramF(0x50) = 0.0f;
		node->_86B4B0(5);
		paramF(0x1C) = 0.0f;
		node->_86B4B0(7);
		paramF(0x24) = 0.0f;
		node->_86B4B0(8);
		paramW(0x28) = 1;
		node->_86B4B0(9);
		paramF(0x2C) = 0.0f;
		paramF(0x30) = 0.0f;
		paramF(0x34) = 0.0f;
		node->_86B4B0(0xA);
		paramF(0x38) = 0.004f;
		node->_86B4B0(0xB);
		paramF(0x3C) = 0.0f;
		paramF(0x40) = 0.0f;
		paramF(0x44) = 0.0f;
		node->_86B4B0(3);
		paramW(0x14) = 0;
		node->_86B4B0(0xC);
		thread->CurrentLocalSlot(0) = 0;
		node->_86B4B0(0xD);
		paramW(0x48) = 0;
		node->_86B4B0(0xE);
		paramF(0x4C) = 0.0f;
		paramF(0x50) = 0.0f;
		node->_86B4B0(0x18);
		paramF(0xB4) = 1.0f;
	}

	//  Purpose: shared init suffix of the states @0x7BDA90 and
	//  @0x7BE030 (objdump): journals 0x11/0x14 zero-init
	//  params+0x5C..0x64 (zero vec) and params+0x80..0x88=0.0f
	//  with +0x8C=1.0f, snapshots the parent ([node+0x40]) world
	//  position into params+0x68 (journal 0x12) and world
	//  orientation into params+0x90 (journal 0x15 @88CAE0), then
	//  journals 0x13/0x16 zero params+0x74..0x7C and
	//  params+0xA0..0xA8 with +0xAC=1.0f. Parent null guard is
	//  port-side (native dereferences [node+0x40] unchecked).
	static void InitParamsB(Node* node, uint32_t* parameters)
	{
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		Node* parent = node->m_Parent;

		node->_86B4B0(0x11);
		paramF(0x5C) = 0.0f;
		paramF(0x60) = 0.0f;
		paramF(0x64) = 0.0f;
		node->_86B4B0(0x14);
		paramF(0x80) = 0.0f;
		paramF(0x84) = 0.0f;
		paramF(0x88) = 0.0f;
		paramF(0x8C) = 1.0f;
		{
			Vector4f pos(0.0f, 0.0f, 0.0f, 0.0f);
			if (parent)
				parent->GetPos(pos);
			node->_86B4B0(0x12);
			const float* pf = (const float*)&pos;
			paramW(0x68) = *(const uint32_t*)&pf[0];
			paramW(0x6C) = *(const uint32_t*)&pf[1];
			paramW(0x70) = *(const uint32_t*)&pf[2];
		}
		{
			int quat[4] = {0, 0, 0, 0};
			if (parent)
				parent->GetOrient(*reinterpret_cast<Orientation*>(quat));
			node->_86B4B0(0x15);
			paramW(0x90) = (uint32_t)quat[0];
			paramW(0x94) = (uint32_t)quat[1];
			paramW(0x98) = (uint32_t)quat[2];
			paramW(0x9C) = (uint32_t)quat[3];
		}
		node->_86B4B0(0x13);
		paramF(0x74) = 0.0f;
		paramF(0x78) = 0.0f;
		paramF(0x7C) = 0.0f;
		node->_86B4B0(0x16);
		paramF(0xA0) = 0.0f;
		paramF(0xA4) = 0.0f;
		paramF(0xA8) = 0.0f;
		paramF(0xAC) = 1.0f;
	}

	//  Purpose: paired state for method 0x13E (@0x7BE030,
	//  objdump): the shared init (InitParamsA + InitParamsB)
	//  and nothing else; tail DecreaseStateMessageCount.
	static void State_7BE030(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		InitParamsA(thread, node, node->m_Parameters);
		InitParamsB(node, node->m_Parameters);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x7BDA90,
	//  objdump): InitParamsA, then resolves params+0xB0 (journal
	//  0x17): when the grandparent ([parent+0x40]) has the Cache
	//  params+0xAC property id (@86A130 HasPropertyId), property
	//  0x372 (@86A6A0) of the grandparent; else FindNode
	//  "AICtrl" (@88EB60) under the grandparent and then under
	//  its parent (bailing to the decrease tail when a saved
	//  callstack ref appears after the second find). Then
	//  InitParamsB, Helper_62E180({parent, 2}) under
	//  CommonScriptNode (bail on callstack ref), a tSTRING op2
	//  (!=) name compare against "DoorMoveCtrl" (@48C3E0
	//  GetName) that ORs flag bit 3 into the parent the same way
	//  when the name differs (bail on callstack ref), zeroes
	//  this node's position (SetPos @88D6C0), copies the Common
	//  node's params+0x2C vec4 into this node's orientation
	//  (SetOrient @88DB20), clears flag bit 1 on this node
	//  (Helper_62E1B0({node, 2}) under Common), and installs
	//  Handler_7BD980 -> Handler_7BD7F0 (@48CE10, field_4=0)
	//  with GlobalScriptsArray[283]. Tail
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7BDA90(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;
		auto paramW = [&](int byteOffset) -> uint32_t&
		{
			return parameters[byteOffset / sizeof(uint32_t)];
		};

		InitParamsA(thread, node, parameters);

		{
			Node* parent = node->m_Parent;
			Node* grand = parent ? parent->m_Parent : nullptr;
			uint32_t value = 0;
			bool bail = false;
			bool resolved = false;
			if (grand && CacheScriptNode && CacheScriptNode->m_Parameters)
			{
				int hasArgs[2] = {0, (int)CacheScriptNode->m_Parameters[0xAC / sizeof(uint32_t)]};
				grand->HasPropertyId(hasArgs);
				if (hasArgs[0] != 0)
				{
					grand->GetScriptEntityPropertyValue(0x372, (uint8_t*)&value);
					resolved = true;
				}
			}
			if (!resolved)
			{
				int findArgs[2] = {0, (int)"AICtrl"};
				if (grand)
					grand->FindNode_Impl(findArgs);
				Node* aiCtrl = (Node*)(uintptr_t)(uint32_t)findArgs[0];
				if (aiCtrl)
				{
					Node* aiParent = aiCtrl->m_Parent;
					int findArgs2[2] = {0, (int)"AICtrl"};
					if (aiParent)
						aiParent->FindNode_Impl(findArgs2);
					value = (uint32_t)findArgs2[0];
					node->_86B4B0(0x17);
					paramW(0xB0) = value;
					if (thread->HasCallStackRef())
						bail = true;
				}
				else
				{
					node->_86B4B0(0x17);
					paramW(0xB0) = value;
				}
			}
			else
			{
				node->_86B4B0(0x17);
				paramW(0xB0) = value;
			}
			if (bail)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		InitParamsB(node, parameters);

		{
			Node* parent = node->m_Parent;
			uint32_t pair[2] = {(uint32_t)(uintptr_t)parent, 2};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(pair);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			if (!StringEqual(node->GetName(), "DoorMoveCtrl"))
			{
				uint32_t pair8[2] = {(uint32_t)(uintptr_t)parent, 8};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E180(pair8);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}

			Vector4f zeroPos(0.0f, 0.0f, 0.0f, 0.0f);
			node->SetPos(zeroPos);

			if (CommonScriptNode && CommonScriptNode->m_Parameters)
			{
				uint32_t* commonParams = CommonScriptNode->m_Parameters;
				int orientWords[4] = {(int)commonParams[0x2C / sizeof(uint32_t)],
				                      (int)commonParams[0x30 / sizeof(uint32_t)],
				                      (int)commonParams[0x34 / sizeof(uint32_t)],
				                      (int)commonParams[0x38 / sizeof(uint32_t)]};
				node->SetOrient(*reinterpret_cast<Orientation*>(orientWords));
			}

			uint32_t pairClear[2] = {(uint32_t)(uintptr_t)node, 2};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(pairClear);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		thread->StoreMethodInformation(&Handler_7BD980, 0, &Handler_7BD7F0,
		                               node, (Scriptbaked*)GlobalScriptsArray[283]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: script-local helper @0x7BE360 (cdecl (thread, 0);
	//  called at the top of both large track handlers): when
	//  Cache params+0x314 names a node that is not disabled
	//  (@88C8D0 IsDisabled) -- natively the flag is set when the
	//  node is enabled, or Cache params+0x848/+0x84C is nonzero,
	//  or its params+0x254 chain's +0x4C node's property 0x12
	//  (@869E80) is nonzero -- returns early (also on a saved
	//  callstack ref). Otherwise resolves the track source node:
	//  the current node's parent when it has the Cache
	//  params+0xE4 property id (@86A130), else the grandparent
	//  when it has it; polls its property 0x9A8 (@86A6A0) and
	//  bails on a negative index or 0x37; copies its world
	//  position (@88CA80) onto the Cache params+0x284 node
	//  (SetPos @88D6C0, w=0), journals _86B4B0(0xD6) on the Cache
	//  node, and dispatches _86A250(0x48, {list element
	//  params+0x284 of Cache params+0x3D8 at the polled index,
	//  -1}) on the params+0x284 node. Null guards are port-side;
	//  the native code dereferences the chains unchecked.
	static void Helper_7BE360(ScriptThread* thread)
	{
		Node* cache = CacheScriptNode;
		auto cacheParam = [&](int byteOffset) -> uint32_t
		{
			return (cache && cache->m_Parameters)
				? cache->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
		};

		const uint32_t node314 = cacheParam(0x314);
		if (node314)
		{
			Node* disabledNode = (Node*)(uintptr_t)node314;
			bool disabled = false;
			if (disabledNode)
				disabledNode->IsDisabled(&disabled);
			int flag;
			if (!disabled || cacheParam(0x848) != 0 || cacheParam(0x84C) != 0)
			{
				flag = 1;
			}
			else
			{
				Node* chain = (Node*)(uintptr_t)cacheParam(0x254);
				Node* pollNode = nullptr;
				if (chain && chain->m_Parameters)
					pollNode = (Node*)(uintptr_t)chain->m_Parameters[0x4C / sizeof(uint32_t)];
				uint32_t pollWord = 0;
				PollWord_869E80(pollNode, 0x12, pollWord);
				flag = (pollWord != 0) ? 1 : 0;
			}
			if (thread->HasCallStackRef() || flag != 0)
				return;
		}

		Node* node = ScriptThread::CurrentScriptNode;
		Node* parent = node ? node->m_Parent : nullptr;
		const uint32_t propId = cacheParam(0xE4);
		Node* source = nullptr;
		bool has = false;
		if (parent)
		{
			int hasArgs[2] = {0, (int)propId};
			parent->HasPropertyId(hasArgs);
			has = hasArgs[0] != 0;
			if (has)
				source = parent;
		}
		if (!has)
		{
			Node* grand = parent ? parent->m_Parent : nullptr;
			if (!grand)
				return;
			int hasArgs[2] = {0, (int)propId};
			grand->HasPropertyId(hasArgs);
			if (hasArgs[0] == 0)
				return;
			source = grand;
		}

		uint32_t index = 0;
		PollWord_86A6A0(source, 0x9A8, index);
		if ((int)index <= -1 || index == 0x37)
			return;

		Node* target = (Node*)(uintptr_t)cacheParam(0x284);
		if (!target)
			return;

		Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
		source->GetWorldPos(worldPos);
		((float*)&worldPos)[3] = 0.0f;
		target->SetPos(worldPos);

		if (thread->HasCallStackRef())
			return;

		if (cache)
			cache->_86B4B0(0xD6);

		Node* listNode = (Node*)(uintptr_t)cacheParam(0x3D8);
		int element = 0;
		if (listNode && GlobalScriptsArray[65])
		{
			const int elemSize = *(const int*)((const char*)GlobalScriptsArray[65] + 0x24);
			if (elemSize != 0 && index >= 0 && (uintptr_t)listNode >= 0x1000000)
			{
				auto* list = (std::vector<char>*)(uintptr_t)listNode;
				const size_t stride = (size_t)elemSize * 4;
				if (((size_t)index + 1) * stride <= list->size())
					element = *(int*)(list->data() + (size_t)index * stride);
			}
		}
		int dispatchBuf[2] = {element, -1};
		target->_86A250(0x48, dispatchBuf);
	}

	//  Purpose: large track-following thread handler @0x7C32E0
	//  (thread handler for the second method 0x2BC registration;
	//  objdump, jump table @0x7C4D54, states 0-17; DECODED
	//  STRUCTURAL SKELETON -- see below). State 0:
	//  AdjustStackSize(2), Helper_7BE360, gate pop(1). Body:
	//  params+0x28 == 1 seeds slot0 from params+0x14 node's
	//  first child, journals 4, zeroes params+0x18, flips
	//  params+0x50 toward 1.0 (journal 0xE when nonzero), then
	//  CallPropertySetter(0x105, params+0x24 float) (@86A6C0) on
	//  the params+0x14 node and the shared store/gate4 entry.
	//  Otherwise slot1 walks the first-child sibling chain in a
	//  gate2/gate3 loop, journaling 4 per link, storing each
	//  link into params+0x18, its world position into
	//  params+0x5C (journal 0x11) and the running link's world
	//  orientation into params+0x80 (journal 0x14), until the
	//  chain ends (then the same params+0x50 flip and setter).
	//  Shared entry: when params+0x14 == 0 StoreMethodInformation
	//  (@48CDF0) self->null, gate pop(4); params+0x24 == 0.0f
	//  repeats the store and gate pop(5). Gate5 body: when
	//  Scene::TimePassed <= 0 the frame-wait epilogue with
	//  state=16; else journal 10, params+0x38 = params+0x24 *
	//  TimePassed, TriggerScript(0x44, 0x95, {out, params+0x18,
	//  params+0x50, params+0x28, product}) (@86A2B0) on the
	//  params+0x14 node, journal 5, params+0x1C = out float.
	//  Gate6: TriggerScript(0x48, 0x99) then journal 0xE and
	//  params+0x50 = out float. Gate7: TriggerScript(0x47, 0x98)
	//  then journal 4 and params+0x18 = out word. Gates 8/9 are
	//  the giant SIMD orientation/position blocks: gate8 (only
	//  when params+0x0C == 0) reads the parent orientation and
	//  TriggerScript(0x45, 0x96) on the params+0x14 node, then
	//  SetPos (@88D6C0) on the parent; gate9 (only when
	//  params+0x08 == 0) TriggerScript(0x46, 0x97) then
	//  SetOrient (@88DB20) on the parent -- the interior
	//  quaternion/vector arithmetic between trigger and final
	//  write is NOT reproduced (documented deviation; the
	//  trigger ids, targets and final writes are preserved).
	//  Gate10 tail: params+0x1C > 0 -> journal 4, params+0x18 =
	//  slot1, journal 0xE, params+0x50 = 0, store-self, gate
	//  pop(11), back to the shared gate4 entry; else when
	//  params+0x28 == -1 and params+0x50 >= params+0xB4 ->
	//  journal 10, params+0x38 = params+0x1C, store-self, gate
	//  pop(12), epilogue state=14; else when params+0x50 == 0 ->
	//  store-self, gate pop(13), epilogue state=14. Gates 15/17
	//  (states 14-17) chain pop(15) -> pop(17) -> shared entry.
	//  Epilogue: state=14 or 16 + frame-wait tail
	//  (TotalFrames/NewFrameNumber + 1 by SceneTimeSynced).
	//  Pop exit decrements stack size by 2. Null guards on the
	//  chain/parent/params+0x14 node are port-side.
	static void Handler_7C32E0(ScriptThread* thread)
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
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)paramW(byteOffset);
		};
		auto slotNode = [&](int index) -> Node*
		{
			return (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(index);
		};
		auto setSlotNode = [&](int index, Node* value)
		{
			thread->CurrentLocalSlot(index) = (int)(uintptr_t)value;
		};
		int gateResult = 0;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(2);
			ScriptThread::CurrentScriptNode = node;
			Helper_7BE360(thread);
			goto GATE1;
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
		case 11: goto GATE17;
		case 12: goto GATE12;
		case 13: goto GATE13;
		case 14:
		case 15: goto GATE15;
		case 16:
		case 17: goto GATE17;
		default: goto POP_EXIT;
		}

	GATE1:
		gateResult = GatePop(thread, 1);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		if ((int)paramW(0x28) == 1)
		{
			Node* track = paramNode(0x14);
			setSlotNode(0, track ? track->m_FirstChild : nullptr);
			node->_86B4B0(4);
			paramW(0x18) = 0;
			if (!(paramF(0x50) == 0.0f))
			{
				node->_86B4B0(0xE);
				paramF(0x50) = 1.0f - paramF(0x50);
			}
			{
				float value = paramF(0x24);
				if (track)
					track->CallPropertySetter(0x105, &value);
			}
			goto STORE4;
		}
		{
			Node* track = paramNode(0x14);
			setSlotNode(1, track ? track->m_FirstChild : nullptr);
		}
		goto LOOPHEAD;

	LOOPHEAD:
		if (slotNode(1))
		{
			Node* link = slotNode(1);
			node->_86B4B0(4);
			paramW(0x18) = (uint32_t)(uintptr_t)link;
			Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
			link->GetWorldPos(worldPos);
			node->_86B4B0(0x11);
			const float* wf = (const float*)&worldPos;
			paramW(0x5C) = *(const uint32_t*)&wf[0];
			paramW(0x60) = *(const uint32_t*)&wf[1];
			paramW(0x64) = *(const uint32_t*)&wf[2];
			goto GATE2;
		}
		if (!(paramF(0x50) == 0.0f))
		{
			node->_86B4B0(0xE);
			paramF(0x50) = 1.0f - paramF(0x50);
		}
		{
			float value = paramF(0x24);
			Node* track = paramNode(0x14);
			if (track)
				track->CallPropertySetter(0x105, &value);
		}
		goto STORE4;

	GATE2:
		gateResult = GatePop(thread, 2);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		if (slotNode(1))
		{
			int quat[4] = {0, 0, 0, 0};
			slotNode(1)->GetWorldOrient(quat);
			node->_86B4B0(0x14);
			paramW(0x80) = (uint32_t)quat[0];
			paramW(0x84) = (uint32_t)quat[1];
			paramW(0x88) = (uint32_t)quat[2];
			paramW(0x8C) = (uint32_t)quat[3];
		}
		goto GATE3;

	GATE3:
		gateResult = GatePop(thread, 3);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		setSlotNode(1, slotNode(1) ? slotNode(1)->m_NextSibling : nullptr);
		goto LOOPHEAD;

	STORE4:
		if (paramW(0x14) == 0)
			thread->StoreMethodInformation(&Handler_7C32E0, -1, nullptr, node, nullptr);
	GATE4:
		gateResult = GatePop(thread, 4);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		if (paramF(0x24) == 0.0f)
		{
			thread->StoreMethodInformation(&Handler_7C32E0, -1, nullptr, node, nullptr);
			goto GATE5;
		}
		goto BODY5;

	GATE5:
		gateResult = GatePop(thread, 5);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
	BODY5:
		if (!(Scene::TimePassed > 0.0f))
		{
			thread->GetCurrentStackElement()->m_Current = 16;
			goto FRAMEWAIT;
		}
		{
			node->_86B4B0(0xA);
			const float product = paramF(0x24) * Scene::TimePassed;
			paramF(0x38) = product;
			int buf5[5] = {0, (int)paramW(0x18), (int)paramW(0x50),
			               (int)paramW(0x28), *(const int*)&product};
			Node* track = paramNode(0x14);
			if (track)
				track->TriggerScript(0x44, 0x95, (const uint8_t*)buf5);
			node->_86B4B0(5);
			paramF(0x1C) = *(const float*)&buf5[0];
		}

	GATE6:
		gateResult = GatePop(thread, 6);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		{
			int buf1[1] = {0};
			Node* track = paramNode(0x14);
			if (track)
				track->TriggerScript(0x48, 0x99, (const uint8_t*)buf1);
			node->_86B4B0(0xE);
			paramF(0x50) = *(const float*)&buf1[0];
		}

	GATE7:
		gateResult = GatePop(thread, 7);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		{
			int buf1[1] = {0};
			Node* track = paramNode(0x14);
			if (track)
				track->TriggerScript(0x47, 0x98, (const uint8_t*)buf1);
			node->_86B4B0(4);
			paramW(0x18) = (uint32_t)buf1[0];
		}

	GATE8:
		gateResult = GatePop(thread, 8);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		if (paramW(0x0C) == 0)
		{
			Node* parent = node->m_Parent;
			if (parent)
			{
				Orientation orient;
				parent->GetOrient(orient);
			}
			int buf3[3] = {0, 0, 0};
			Node* track = paramNode(0x14);
			if (track)
				track->TriggerScript(0x45, 0x96, (const uint8_t*)buf3);
			//  Deviation: the native SIMD blend between the
			//  trigger result and this SetPos is not reproduced;
			//  the observable write is the parent position set
			//  from the trigger vec plus params+0x5C.
			Vector4f pos(*(const float*)&buf3[0] + paramF(0x5C),
			             *(const float*)&buf3[1] + paramF(0x60),
			             *(const float*)&buf3[2] + paramF(0x64), 0.0f);
			parent->SetPos(pos);
		}

	GATE9:
		gateResult = GatePop(thread, 9);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		if (paramW(0x08) == 0)
		{
			int buf4[4] = {0, 0, 0, 0};
			Node* track = paramNode(0x14);
			if (track)
				track->TriggerScript(0x46, 0x97, (const uint8_t*)buf4);
			//  Deviation: the native SIMD orientation build
			//  between the trigger and this SetOrient is not
			//  reproduced; the trigger result words become the
			//  orientation written to the parent.
			Node* parent = node->m_Parent;
			if (parent)
				parent->SetOrient(*reinterpret_cast<Orientation*>(buf4));
		}
		else
		{
			goto TAIL10;
		}

	GATE10:
		gateResult = GatePop(thread, 10);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
	TAIL10:
		if (paramF(0x1C) > 0.0f)
		{
			node->_86B4B0(4);
			paramW(0x18) = (uint32_t)thread->CurrentLocalSlot(1);
			node->_86B4B0(0xE);
			paramF(0x50) = 0.0f;
			thread->StoreMethodInformation(&Handler_7C32E0, -1, nullptr, node, nullptr);
			gateResult = GatePop(thread, 11);
			if (gateResult == -1) goto POP_EXIT;
			if (gateResult == 1) return;
			goto STORE4;
		}
		if ((int)paramW(0x28) == -1)
		{
			if (paramF(0x50) < paramF(0xB4))
			{
				thread->GetCurrentStackElement()->m_Current = 14;
				goto FRAMEWAIT;
			}
			node->_86B4B0(0xA);
			paramW(0x38) = paramW(0x1C);
			thread->StoreMethodInformation(&Handler_7C32E0, -1, nullptr, node, nullptr);
			gateResult = GatePop(thread, 12);
			if (gateResult == -1) goto POP_EXIT;
			if (gateResult == 1) return;
			thread->GetCurrentStackElement()->m_Current = 14;
			goto FRAMEWAIT;
		}
		if (paramF(0x50) == 0.0f)
		{
			thread->StoreMethodInformation(&Handler_7C32E0, -1, nullptr, node, nullptr);
			gateResult = GatePop(thread, 13);
			if (gateResult == -1) goto POP_EXIT;
			if (gateResult == 1) return;
		}
		thread->GetCurrentStackElement()->m_Current = 14;
		goto FRAMEWAIT;

	GATE12:
		gateResult = GatePop(thread, 12);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		thread->GetCurrentStackElement()->m_Current = 14;
		goto FRAMEWAIT;

	GATE13:
		gateResult = GatePop(thread, 13);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		thread->GetCurrentStackElement()->m_Current = 14;
		goto FRAMEWAIT;

	GATE15:
		gateResult = GatePop(thread, 15);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
	GATE17:
		gateResult = GatePop(thread, 17);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		goto STORE4;

	FRAMEWAIT:
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: large track-following thread handler @0x7BE590
	//  (thread handler for the first method 0x2BC registration;
	//  objdump, jump table @0x7C31E4, states 0-47; DECODED
	//  STRUCTURAL SKELETON -- see below). State 0:
	//  AdjustStackSize(26), Helper_7BE360, gate pop(1). The body
	//  is a 43-gate cyclic tick machine over 14 registered
	//  locals (slots 0/1/5/12 entities, slot2 truth, slot3
	//  entity, slot4 integer counter, slot10 number, the rest
	//  vector slots; temps reach slot25). Decoded and preserved
	//  faithfully: the full switch/gate sequence (pop 1-43 plus
	//  the 45/47 resume gates and the pop(17)/pop(25)/pop(26)
	//  shared callsites), every _86B4B0 journal (0x11/0x14 in
	//  the gate1/gate2 snapshots, 4/0xE in the chain walk,
	//  0xA/5, 0xE, 4 in gates 38-40, 4/0xE/0xA in the gate43
	//  tail), the gate1 body (params+0x28 == 1: slot0 =
	//  params+0x14 first child, its world position into
	//  params+0x5C; else slot1 walks the sibling chain with
	//  journal 4 + params+0x18 per link), gate2 (slot0 world
	//  orientation into params+0x80), gate3 (journal 4,
	//  params+0x18 = 0, params+0x50 flip-to-1), the shared
	//  resume entry (@0x7BE80B: params+0x14 == 0 -> store-self
	//  -> gate pop(4); params+0x24 == 0.0f -> store-self ->
	//  gate pop(5)), the gate5 probe chain (TimePassed <= 0 ->
	//  state=46 frame-wait; parent-of-params+0xB0 HasPropertyId
	//  (Cache params+0xCC) / property 0 / 0xB probes ->
	//  slot3, GetRepresentation bit1, ResolveObject, else the
	//  gate27 probe chain), gate27 probes (properties 0/0x90F/
	//  0xE/0x9AD on the params+0xB0 parent -> slot22,
	//  ResolveObject), the contact pair gates 6/7 and 28/29
	//  (SetContactFilter @88CD10 with {CommonBC} / {BC+D4},
	//  Contacts @88CD30 counts vs slot4, GetContactNode
	//  @88CED0 -> slot5), gate8 polls (slot3 property 0x9AA:
	//  ==1 main chain through gate17/host counters, ==2 or
	//  other the alternate chain through gates 18/19/20),
	//  the repeated property/trigger templates (polls
	//  0x698/0x69B + AddScriptProperty 0x73; TriggerScript
	//  (0x3A, 0x3A) / (0x44, 0xAE) on the params+0x14 node;
	//  GetRealNode @88CF00 + GetWorldPos + TriggerGlobalScript
	//  0xD7 (@86A340) on slot5), gates 38-40 (the
	//  TriggerScript 0x44/0x48/0x47 templates with journals
	//  10/5, 0xE, 4 into params+0x1C/+0x50/+0x18), gate41/42
	//  (params+0x0C/+0x08 guards, TriggerScript 0x45/0x96 and
	//  0x46/0x97, ConvertDirectionFromWorldSpace @88CA20,
	//  SetPos/SetOrient on the parent), and the gate43 tail
	//  (params+0x1C > 0 -> journals 4/0xE, params+0x18 = 0,
	//  params+0x50 = 0, slot2 = 1, resume; else journal 10
	//  when params+0x28 == 1 and params+0x50 >= params+0xB4,
	//  params+0x38 = params+0x1C, slot2 = 1, then state=44 (or
	//  46 from the gate5 TimePassed branch) + frame-wait).
	//  NOT reproduced (documented deviation): the interior
	//  SIMD/vector arithmetic of the giant blocks (gate10/
	//  gate21 GetRight/GetUpVector basis builds, gate32
	//  GetUpVector triples, gate41/42 orientation blends and
	//  the @48F2C0 stack-buffer helper); those blocks emit
	//  their decoded builtin-vector fetches, conversions and
	//  trigger/set calls in order, with slot/param writes
	//  preserved where the block's stores were decoded
	//  (gates 1-3, 18 slot19, 19 slot15, 20 slot6, 9 slot9,
	//  30 slot6, 31 slot23). States 44/45 gate pop(45) and
	//  46/47 gate pop(47) fall through to the resume entry.
	//  Pop exit decrements stack size by 26. Null guards on
	//  slot/parent/param nodes are port-side.
	static void Handler_7BE590(ScriptThread* thread)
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
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)paramW(byteOffset);
		};
		auto slotNode = [&](int index) -> Node*
		{
			return (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(index);
		};
		auto setSlotNode = [&](int index, Node* value)
		{
			thread->CurrentLocalSlot(index) = (int)(uintptr_t)value;
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto cacheParam = [&](int byteOffset) -> uint32_t
		{
			return (CacheScriptNode && CacheScriptNode->m_Parameters)
				? CacheScriptNode->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
		};
		auto commonParam = [&](int byteOffset) -> uint32_t
		{
			return (CommonScriptNode && CommonScriptNode->m_Parameters)
				? CommonScriptNode->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
		};
		auto storeSelf = [&]()
		{
			thread->StoreMethodInformation(&Handler_7BE590, -1, nullptr, node, nullptr);
		};
		//  Purpose: the repeated 0x698/0x73/0x69B poll template
		//  (gates 13/36-side block): poll slot5 property 0x698,
		//  AddScriptProperty(0x73, &slot3word) on the polled
		//  node, poll 0x698 again and 0x69B on that node, then
		//  TriggerScript(0x3A, 0x3A) on the params+0x14 node.
		auto poll698Template = [&]()
		{
			uint32_t v698 = 0;
			PollWord_86A6A0(slotNode(5), 0x698, v698);
			Node* polled = (Node*)(uintptr_t)v698;
			if (polled && polled->m_ScriptEntity && polled->m_ScriptEntity->Script)
			{
				uint32_t val = (uint32_t)thread->CurrentLocalSlot(3);
				polled->AddScriptProperty(0x73, &val);
			}
			uint32_t v698b = 0;
			PollWord_86A6A0(slotNode(5), 0x698, v698b);
			uint32_t v69b = 0;
			PollWord_86A6A0((Node*)(uintptr_t)v698b, 0x69B, v69b);
			int trigBuf[2] = {0, 0};
			Node* track = paramNode(0x14);
			if (track)
				track->TriggerScript(0x3a, 0x3a, (const uint8_t*)trigBuf);
		};
		//  Purpose: the repeated 0x698/0x69B + TriggerScript
		//  (0x44, 0xAE) template (gates 14/23/33).
		auto pollTrigger44Template = [&]()
		{
			uint32_t v698 = 0;
			PollWord_86A6A0(slotNode(5), 0x698, v698);
			uint32_t v69b = 0;
			PollWord_86A6A0((Node*)(uintptr_t)v698, 0x69B, v69b);
			int trigBuf[2] = {0, 0};
			Node* track = paramNode(0x14);
			if (track)
				track->TriggerScript(0x44, 0xae, (const uint8_t*)trigBuf);
		};
		//  Purpose: the repeated GetRealNode + world-pos +
		//  TriggerGlobalScript(0xD7) template (gates 15/24/34):
		//  buf = {slot18 float, src, src, slot4, realnode,
		//  slot15 vec, world pos of slot5, 1} dispatched on
		//  slot5. sourceSlot is 3 or 22 natively.
		auto triggerD7Template = [&](int sourceSlot)
		{
			Node* source = slotNode(sourceSlot);
			int realBuf[4] = {0, 0, 0, 0};
			if (source)
				source->GetRealNode(realBuf);
			Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (slotNode(5))
				slotNode(5)->GetWorldPos(worldPos);
			const float* wf = (const float*)&worldPos;
			int buf[12] = {thread->CurrentLocalSlot(18),
			               thread->CurrentLocalSlot(sourceSlot),
			               thread->CurrentLocalSlot(sourceSlot),
			               (int)thread->CurrentLocalSlot(4),
			               realBuf[0],
			               thread->CurrentLocalSlot(15),
			               thread->CurrentLocalSlot(16),
			               thread->CurrentLocalSlot(17),
			               *(const int*)&wf[0], *(const int*)&wf[1],
			               *(const int*)&wf[2], 1};
			if (slotNode(5))
				slotNode(5)->TriggerGlobalScript(0xd7, buf);
		};
		int gateResult = 0;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(26);
			ScriptThread::CurrentScriptNode = node;
			Helper_7BE360(thread);
			goto GATE1;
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
		case 11: goto GATE13;
		case 12: goto GATE13;
		case 13: goto GATE13;
		case 14: goto GATE14;
		case 15: goto GATE15;
		case 16: goto GATE25;
		case 17: goto GATE17;
		case 18: goto GATE18;
		case 19: goto GATE19;
		case 20: goto GATE21;
		case 21: goto GATE21;
		case 22: goto GATE22;
		case 23: goto GATE23;
		case 24: goto GATE24;
		case 25: goto GATE25;
		case 26: goto GATE25;
		case 27: goto GATE27;
		case 28: goto GATE28;
		case 29: goto GATE29;
		case 30: goto GATE30;
		case 31: goto GATE31;
		case 32: goto GATE32;
		case 33: goto GATE33;
		case 34: goto GATE34;
		case 35: goto GATE35;
		case 36: goto GATE35;
		case 37: goto GATE37;
		case 38: goto GATE38;
		case 39: goto GATE39;
		case 40: goto GATE40;
		case 41: goto GATE41;
		case 42: goto GATE42;
		case 43: goto GATE43;
		case 44:
		case 45: goto GATE45;
		case 46:
		case 47: goto GATE47;
		default: goto POP_EXIT;
		}

	GATE1:
		gateResult = GatePop(thread, 1);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		if ((int)paramW(0x28) == 1)
		{
			Node* track = paramNode(0x14);
			Node* first = track ? track->m_FirstChild : nullptr;
			setSlotNode(0, first);
			Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (first)
				first->GetWorldPos(worldPos);
			node->_86B4B0(0x11);
			const float* wf = (const float*)&worldPos;
			paramW(0x5C) = *(const uint32_t*)&wf[0];
			paramW(0x60) = *(const uint32_t*)&wf[1];
			paramW(0x64) = *(const uint32_t*)&wf[2];
			goto GATE2;
		}
		{
			Node* track = paramNode(0x14);
			Node* link = track ? track->m_FirstChild : nullptr;
			setSlotNode(1, link);
			while (link)
			{
				node->_86B4B0(4);
				paramW(0x18) = (uint32_t)(uintptr_t)link;
				link = link->m_NextSibling;
				setSlotNode(1, link);
			}
		}
		if (!(paramF(0x50) == 0.0f))
		{
			node->_86B4B0(0xE);
			paramF(0x50) = 1.0f - paramF(0x50);
		}
		thread->CurrentLocalSlot(2) = 0;
		goto RESUME;

	GATE2:
		gateResult = GatePop(thread, 2);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		if (slotNode(0))
		{
			int quat[4] = {0, 0, 0, 0};
			slotNode(0)->GetWorldOrient(quat);
			node->_86B4B0(0x14);
			paramW(0x80) = (uint32_t)quat[0];
			paramW(0x84) = (uint32_t)quat[1];
			paramW(0x88) = (uint32_t)quat[2];
			paramW(0x8C) = (uint32_t)quat[3];
		}
		goto GATE3;

	GATE3:
		gateResult = GatePop(thread, 3);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		node->_86B4B0(4);
		paramW(0x18) = 0;
		if (!(paramF(0x50) == 0.0f))
		{
			node->_86B4B0(0xE);
			paramF(0x50) = 1.0f - paramF(0x50);
		}
		thread->CurrentLocalSlot(2) = 0;
		goto RESUME;

	GATE45:
		gateResult = GatePop(thread, 45);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		goto RESUME;

	GATE47:
		gateResult = GatePop(thread, 47);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		goto RESUME;

	RESUME:
		if (paramW(0x14) == 0)
			storeSelf();
	GATE4:
		gateResult = GatePop(thread, 4);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		if (paramF(0x24) == 0.0f)
		{
			storeSelf();
			goto GATE5;
		}
		goto BODY5;

	GATE5:
		gateResult = GatePop(thread, 5);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
	BODY5:
		if (!(Scene::TimePassed > 0.0f))
		{
			thread->GetCurrentStackElement()->m_Current = 46;
			goto FRAMEWAIT;
		}
		{
			Node* b0 = paramNode(0xB0);
			Node* b0Parent = b0 ? b0->m_Parent : nullptr;
			int hasArgs[2] = {0, (int)cacheParam(0xCC)};
			if (b0Parent)
				b0Parent->HasPropertyId(hasArgs);
			if (hasArgs[0] == 0)
				goto BODY37SEG;
			uint32_t prop0 = 0;
			PollWord_869E80(b0Parent, 0, prop0);
			if (prop0 != 13)
				goto BODY27;
			setSlotNode(3, b0Parent);
			uint32_t propB = 0;
			PollWord_869E80(b0Parent, 0xB, propB);
			if (propB == 0)
				goto BODY27;
			if ((b0Parent->GetRepresentation() & 2) == 0)
				goto BODY27;
			int resArgs[2] = {0, (int)commonParam(0xBC)};
			b0Parent->ResolveObject(resArgs);
		}
		goto GATE6;

	GATE6:
		gateResult = GatePop(thread, 6);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		if (slotNode(3))
		{
			int filterArgs[2] = {(int)commonParam(0xBC), 0};
			slotNode(3)->SetContactFilter(filterArgs);
		}

	GATE7:
		gateResult = GatePop(thread, 7);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		thread->CurrentLocalSlot(4) = 0;
	BODY7SHARED:
		{
			int countBuf[1] = {0};
			if (slotNode(3))
				slotNode(3)->Contacts(countBuf);
			if (thread->CurrentLocalSlot(4) > countBuf[0] - 1)
				goto GATE27;
			int nodeBuf[3] = {0, thread->CurrentLocalSlot(4), 0};
			if (slotNode(3))
				slotNode(3)->GetContactNode(nodeBuf);
			setSlotNode(5, (Node*)(uintptr_t)(uint32_t)nodeBuf[0]);
		}
		goto GATE8;

	GATE8:
		gateResult = GatePop(thread, 8);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		{
			uint32_t prop9AA = 0;
			PollWord_86A6A0(slotNode(3), 0x9AA, prop9AA);
			if (prop9AA == 1)
				goto BODY8MAIN;
			PollWord_86A6A0(slotNode(3), 0x9AA, prop9AA);
			if (prop9AA != 2)
				goto BODY8B;
			goto BODY8MAIN;
		}

	BODY8MAIN:
		{
			int hasArgs[2] = {0, (int)cacheParam(0xCC)};
			if (slotNode(5))
				slotNode(5)->HasPropertyId(hasArgs);
			if (hasArgs[0] == 0)
				goto INCSLOT4;
			uint32_t prop0 = 0;
			PollWord_869E80(slotNode(5), 0, prop0);
			if (prop0 == 0)
				goto BODY20SEG;
			uint32_t prop90F = 0;
			PollWord_86A6A0(paramNode(0xB0), 0x90F, prop90F);
			if (prop90F == 0)
				goto INCSLOT4;
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (slotNode(5))
				slotNode(5)->GetWorldPos(worldPos);
			int trigBuf[4] = {0, 0, 0, 0};
			if (slotNode(5))
				slotNode(5)->TriggerGlobalScript(0xd7, trigBuf);
		}
		goto GATE17;

	BODY8B:
		{
			uint32_t prop9AA = 0;
			PollWord_86A6A0(slotNode(3), 0x9AA, prop9AA);
			PollWord_86A6A0(slotNode(3), 0x9AA, prop9AA);
			int hasArgs[2] = {0, (int)cacheParam(0xCC)};
			if (slotNode(5))
				slotNode(5)->HasPropertyId(hasArgs);
			if (slotNode(5))
			{
				Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
				slotNode(5)->GetWorldPos(worldPos);
				const float* wf = (const float*)&worldPos;
				slotF(6) = wf[0];
				slotF(7) = wf[1];
				slotF(8) = wf[2];
			}
		}
		goto GATE18;

	GATE18:
		gateResult = GatePop(thread, 18);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		if (slotNode(3))
		{
			Vector4f inVec(slotF(9), slotF(10), slotF(11), 0.0f);
			Vector4f outVec(0.0f, 0.0f, 0.0f, 0.0f);
			slotNode(3)->ConvertFromWorldSpace(outVec, inVec);
			slotF(19) = ((const float*)&outVec)[0];
			slotF(20) = ((const float*)&outVec)[1];
			slotF(21) = ((const float*)&outVec)[2];
		}
		goto GATE19;

	GATE19:
		gateResult = GatePop(thread, 19);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		if (slotF(21) > 0.0f)
		{
			Vector4f inVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			int convBuf[6] = {0, 0, 0, *(const int*)&((const float*)&inVec)[0],
			                  *(const int*)&((const float*)&inVec)[1],
			                  *(const int*)&((const float*)&inVec)[2]};
			if (slotNode(3))
				slotNode(3)->ConvertDirectionToWorldSpace(convBuf);
			slotF(15) = *(const float*)&convBuf[0];
			slotF(16) = *(const float*)&convBuf[1];
			slotF(17) = *(const float*)&convBuf[2];
		}
		else
		{
			Vector4f inVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetOutVector(inVec);
			int convBuf[6] = {0, 0, 0, *(const int*)&((const float*)&inVec)[0],
			                  *(const int*)&((const float*)&inVec)[1],
			                  *(const int*)&((const float*)&inVec)[2]};
			if (slotNode(3))
				slotNode(3)->ConvertDirectionToWorldSpace(convBuf);
			slotF(15) = *(const float*)&convBuf[0];
			slotF(16) = *(const float*)&convBuf[1];
			slotF(17) = *(const float*)&convBuf[2];
		}
	BODY20SEG:
		if (slotNode(3))
		{
			Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
			slotNode(3)->GetWorldPos(worldPos);
			const float* wf = (const float*)&worldPos;
			slotF(6) = wf[0];
			slotF(7) = wf[1];
			slotF(8) = wf[2];
		}
		goto GATE9;

	GATE9:
		gateResult = GatePop(thread, 9);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		if (slotNode(5))
		{
			Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
			slotNode(5)->GetWorldPos(worldPos);
			const float* wf = (const float*)&worldPos;
			slotF(9) = wf[0];
			slotF(10) = wf[1];
			slotF(11) = wf[2];
		}
		goto GATE10;

	GATE10:
		gateResult = GatePop(thread, 10);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		{
			//  Deviation: giant basis-build block; the decoded
			//  calls (zero/right/up vectors + one conversion on
			//  slot3) are preserved in order.
			Vector4f vec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(vec);
			if (tBuiltin)
				tBuiltin->GetRightVector(vec);
			int convBuf[6] = {0, 0, 0, *(const int*)&((const float*)&vec)[0],
			                  *(const int*)&((const float*)&vec)[1],
			                  *(const int*)&((const float*)&vec)[2]};
			if (slotNode(3))
				slotNode(3)->ConvertDirectionToWorldSpace(convBuf);
			if (tBuiltin)
				tBuiltin->GetUpVector(vec);
		}
		goto GATE13;

	GATE13:
		gateResult = GatePop(thread, 13);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		poll698Template();

	GATE14:
		gateResult = GatePop(thread, 14);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		pollTrigger44Template();

	GATE15:
		gateResult = GatePop(thread, 15);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		triggerD7Template(3);
		goto GATE25;

	GATE21:
		gateResult = GatePop(thread, 21);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		{
			//  Deviation: giant basis-build block (gate10
			//  shape): right vector, conversion, up vector.
			Vector4f vec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetRightVector(vec);
			int convBuf[6] = {0, 0, 0, *(const int*)&((const float*)&vec)[0],
			                  *(const int*)&((const float*)&vec)[1],
			                  *(const int*)&((const float*)&vec)[2]};
			Node* track = paramNode(0x14);
			if (track)
				track->ConvertDirectionToWorldSpace(convBuf);
			if (tBuiltin)
				tBuiltin->GetUpVector(vec);
		}
		goto GATE22;

	GATE22:
		gateResult = GatePop(thread, 22);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		{
			uint32_t prop0 = 0;
			PollWord_869E80(slotNode(5), 0, prop0);
			if (prop0 == 0)
			{
				poll698Template();
				goto GATE23;
			}
			uint32_t prop90F = 0;
			PollWord_86A6A0(paramNode(0xB0), 0x90F, prop90F);
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (slotNode(5))
				slotNode(5)->GetWorldPos(worldPos);
			int trigBuf[4] = {0, 0, 0, 0};
			if (slotNode(5))
				slotNode(5)->TriggerGlobalScript(0xd7, trigBuf);
		}
		goto GATE26;

	GATE23:
		gateResult = GatePop(thread, 23);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		pollTrigger44Template();

	GATE24:
		gateResult = GatePop(thread, 24);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		triggerD7Template(3);
		goto GATE25;

	GATE26:
		gateResult = GatePop(thread, 26);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		goto INCSLOT4;

	GATE25:
		gateResult = GatePop(thread, 25);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
	INCSLOT4:
		thread->CurrentLocalSlot(4) += 1;
		goto BODY7SHARED;

	GATE17:
		gateResult = GatePop(thread, 17);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		goto INCSLOT4;

	GATE27:
		gateResult = GatePop(thread, 27);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
	BODY27:
		{
			Node* b0 = paramNode(0xB0);
			Node* b0Parent = b0 ? b0->m_Parent : nullptr;
			uint32_t prop0 = 0;
			PollWord_869E80(b0Parent, 0, prop0);
			uint32_t prop90F = 0;
			PollWord_86A6A0(b0, 0x90F, prop90F);
			const int flag = (prop90F != 0 || thread->CurrentLocalSlot(2) != 0) ? 1 : 0;
			if (prop0 != 0x16 || flag == 0)
				goto BODY37SEG;
			uint32_t discard = 0;
			PollWord_869E80(b0Parent, 0xE, discard);
			setSlotNode(22, b0Parent);
			uint32_t prop9AD = 0;
			PollWord_86A6A0(b0Parent, 0x9AD, prop9AD);
			if (prop9AD != 0)
			{
				PollWord_86A6A0(b0Parent, 0x9AD, prop9AD);
				if (prop9AD != 2)
					goto BODY37SEG;
			}
			if (b0Parent && (b0Parent->GetRepresentation() & 2) == 0)
				goto BODY37SEG;
			int resArgs[2] = {0, (int)(commonParam(0xBC) + commonParam(0xD4))};
			if (b0Parent)
				b0Parent->ResolveObject(resArgs);
		}
		goto GATE28;

	GATE28:
		gateResult = GatePop(thread, 28);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		if (slotNode(22))
		{
			int filterArgs[2] = {0, (int)(commonParam(0xBC) + commonParam(0xD4))};
			slotNode(22)->SetContactFilter(filterArgs);
		}
		goto GATE29;

	GATE29:
		gateResult = GatePop(thread, 29);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		thread->CurrentLocalSlot(4) = 0;
	BODY29SHARED:
		{
			int countBuf[1] = {0};
			if (slotNode(22))
				slotNode(22)->Contacts(countBuf);
			if (thread->CurrentLocalSlot(4) > countBuf[0] - 1)
				goto GATE37;
			int nodeBuf[3] = {0, thread->CurrentLocalSlot(4), 0};
			if (slotNode(22))
				slotNode(22)->GetContactNode(nodeBuf);
			setSlotNode(5, (Node*)(uintptr_t)(uint32_t)nodeBuf[0]);
		}
		goto GATE30;

	GATE30:
		gateResult = GatePop(thread, 30);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		{
			int hasArgs[2] = {0, (int)cacheParam(0xCC)};
			if (slotNode(5))
				slotNode(5)->HasPropertyId(hasArgs);
			if (hasArgs[0] == 0)
				goto BODY29SHARED;
			Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (paramNode(0x14))
				paramNode(0x14)->GetWorldPos(worldPos);
			const float* wf = (const float*)&worldPos;
			slotF(6) = wf[0];
			slotF(7) = wf[1];
			slotF(8) = wf[2];
		}
		goto GATE31;

	GATE31:
		gateResult = GatePop(thread, 31);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		if (slotNode(22))
		{
			Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
			slotNode(22)->GetWorldPos(worldPos);
			const float* wf = (const float*)&worldPos;
			slotF(23) = wf[0];
			slotF(24) = wf[1];
			slotF(25) = wf[2];
		}
		goto GATE32;

	GATE32:
		gateResult = GatePop(thread, 32);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		{
			//  Deviation: giant orientation-basis block; the
			//  three decoded GetUpVector segments plus the
			//  closing poll/pos/trigger sub-blocks are
			//  preserved in order.
			Vector4f upVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			uint32_t prop0 = 0;
			PollWord_869E80(slotNode(5), 0, prop0);
			Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (slotNode(5))
				slotNode(5)->GetWorldPos(worldPos);
			int trigBuf[4] = {0, 0, 0, 0};
			if (slotNode(5))
				slotNode(5)->TriggerGlobalScript(0xd7, trigBuf);
			poll698Template();
		}
		goto GATE33;

	GATE33:
		gateResult = GatePop(thread, 33);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		pollTrigger44Template();

	GATE34:
		gateResult = GatePop(thread, 34);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		triggerD7Template(22);
		goto GATE35;

	GATE35:
		gateResult = GatePop(thread, 35);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		goto BODY29SHARED;

	GATE37:
		gateResult = GatePop(thread, 37);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
	BODY37SEG:
		if (thread->CurrentLocalSlot(2) != 0)
			storeSelf();

	GATE38:
		gateResult = GatePop(thread, 38);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		{
			node->_86B4B0(0xA);
			const float product = paramF(0x24) * Scene::TimePassed;
			paramF(0x38) = product;
			int buf5[5] = {0, (int)paramW(0x18), (int)paramW(0x50),
			               (int)paramW(0x28), *(const int*)&product};
			Node* track = paramNode(0x14);
			if (track)
				track->TriggerScript(0x44, 0x95, (const uint8_t*)buf5);
			node->_86B4B0(5);
			paramF(0x1C) = *(const float*)&buf5[0];
		}

	GATE39:
		gateResult = GatePop(thread, 39);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		{
			int buf1[1] = {0};
			Node* track = paramNode(0x14);
			if (track)
				track->TriggerScript(0x48, 0x99, (const uint8_t*)buf1);
			node->_86B4B0(0xE);
			paramF(0x50) = *(const float*)&buf1[0];
		}

	GATE40:
		gateResult = GatePop(thread, 40);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		{
			int buf1[1] = {0};
			Node* track = paramNode(0x14);
			if (track)
				track->TriggerScript(0x47, 0x98, (const uint8_t*)buf1);
			node->_86B4B0(4);
			paramW(0x18) = (uint32_t)buf1[0];
		}
		goto GATE41;

	GATE41:
		gateResult = GatePop(thread, 41);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		if (paramW(0x0C) == 0)
		{
			Node* parent = node->m_Parent;
			if (parent)
			{
				Orientation orient;
				parent->GetOrient(orient);
			}
			int buf3[3] = {0, 0, 0};
			Node* track = paramNode(0x14);
			if (track)
				track->TriggerScript(0x45, 0x96, (const uint8_t*)buf3);
			int convBuf[6] = {buf3[0], buf3[1], buf3[2], 0, 0, 0};
			if (track)
				track->ConvertDirectionFromWorldSpace(convBuf);
			//  Deviation: the native SIMD blend before this
			//  SetPos is not reproduced; the converted trigger
			//  vec plus params+0x5C is written to the parent.
			if (parent)
			{
				Vector4f pos(*(const float*)&convBuf[0] + paramF(0x5C),
				             *(const float*)&convBuf[1] + paramF(0x60),
				             *(const float*)&convBuf[2] + paramF(0x64), 0.0f);
				parent->SetPos(pos);
			}
		}
		goto GATE42;

	GATE42:
		gateResult = GatePop(thread, 42);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		if (paramW(0x08) == 0)
		{
			int buf4[4] = {0, 0, 0, 0};
			Node* track = paramNode(0x14);
			if (track)
				track->TriggerScript(0x46, 0x97, (const uint8_t*)buf4);
			//  Deviation: the native orientation build (and
			//  the @48F2C0 stack-buffer helper) between the
			//  trigger and this SetOrient is not reproduced.
			Node* parent = node->m_Parent;
			if (parent)
				parent->SetOrient(*reinterpret_cast<Orientation*>(buf4));
		}
		goto GATE43;

	GATE43:
		gateResult = GatePop(thread, 43);
		if (gateResult == -1) goto POP_EXIT;
		if (gateResult == 1) return;
		if (paramF(0x1C) > 0.0f)
		{
			node->_86B4B0(4);
			paramW(0x18) = 0;
			node->_86B4B0(0xE);
			paramF(0x50) = 0.0f;
			thread->CurrentLocalSlot(2) = 1;
			goto RESUME;
		}
		if ((int)paramW(0x28) == 1)
		{
			if (!(paramF(0x50) < paramF(0xB4)))
			{
				node->_86B4B0(0xA);
				paramW(0x38) = paramW(0x1C);
				thread->CurrentLocalSlot(2) = 1;
			}
		}
		else if (paramF(0x50) == 0.0f)
		{
			thread->CurrentLocalSlot(2) = 1;
		}
		thread->GetCurrentStackElement()->m_Current = 44;
		goto FRAMEWAIT;

	FRAMEWAIT:
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	POP_EXIT:
		for (int i = 0; i < 26; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("trackMoveCtrl", "Node", false, true);

		//  *(inst+0x60) = FUN_007BD980 (objdump Create @0x7C4ED0).
		inst->SetField60(&Handler_7BD980);

		inst->AddMember(0x990, (char*)"false", 0);
		inst->AddMember(0x991, (char*)"false", 0);
		inst->AddMember(0x992, (char*)"false", 0);
		inst->AddMember(0x67c, nullptr, 0);
		inst->AddMember(0x67b, nullptr, 0);
		inst->AddMember(0x993, nullptr, 0);
		inst->AddMember(0x994, nullptr, 0);
		inst->AddMember(0x78, nullptr, 0);
		inst->AddMember(0x995, (char*)"1", 0);
		inst->AddMember(0x986, nullptr, 0);
		inst->AddMember(0x996, nullptr, 0);
		inst->AddMember(0x997, nullptr, 0);
		inst->AddMember(0x998, (char*)"0", 0);
		inst->AddMember(0x999, (char*)"0.000000", 0);
		inst->AddMember(0x99a, (char*)"0.000000", 0);
		inst->AddMember(0x99b, (char*)"1", 0);
		inst->AddMember(0x99c, nullptr, 0);
		inst->AddMember(0x99d, nullptr, 0);
		inst->AddMember(0x99e, nullptr, 0);
		inst->AddMember(0x99f, nullptr, 0);
		inst->AddMember(0x9a0, nullptr, 0);
		inst->AddMember(0x9a1, nullptr, 0);
		inst->AddMember(0x9a2, nullptr, 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0x9a3, nullptr, 0);
		inst->AddMember(0x9a4, nullptr, 0);
		inst->AddMember(0x9a5, nullptr, 0);
		inst->AddMember(0x9a6, nullptr, 0);

		//  Method registrations in Create @0x7C4ED0 (objdump):
		//  0x13A (@7BD980/@7BDA90), 0x13C (@7BD980/@7BDA00),
		//  0x13E (@7BD980/@7BE030), 0x2B8 (@7BD7F0/@7C4DD0),
		//  0x2B9 (@7BD7F0/@7BD860), 0x2BA (@7BD7F0/@7BD8F0),
		//  0x2BB (@7BD7F0/@7C4E50), 0x2BC x2 (@7BE590/@7C32B0
		//  and @7C32E0/@7C4DA0).
		inst->AddMethod(0x13a, &Handler_7BD980, &State_7BDA90);
		inst->AddMethod(0x13c, &Handler_7BD980, &State_7BDA00);
		inst->AddMethod(0x13e, &Handler_7BD980, &State_7BE030);
		inst->AddMethod(0x2b8, &Handler_7BD7F0, &State_7C4DD0);
		inst->AddMethod(0x2b9, &Handler_7BD7F0, &State_7BD860);
		inst->AddMethod(0x2ba, &Handler_7BD7F0, &State_7BD8F0);
		inst->AddMethod(0x2bb, &Handler_7BD7F0, &State_7C4E50);
		inst->AddMethod(0x2bc, &Handler_7BE590, &State_7C32B0);
		inst->AddMethod(0x2bc, &Handler_7C32E0, &State_7C4DA0);

		//  Local registrations in Create @0x7C4ED0 (objdump):
		//  (@7BD980, tTRUTH [0xA3CEC4]), (@7BD7F0, null), then
		//  14 (@7BE590, ...) in order: tEntity, tEntity,
		//  tTRUTH, tEntity, tINTEGER, tEntity, tVECTOR,
		//  tVECTOR, tVECTOR, tVECTOR, tNUMBER, tVECTOR,
		//  tEntity, tVECTOR; then (@7C32E0, tEntity) x2.
		inst->AddLocal(&Handler_7BD980, tTRUTH);
		inst->AddLocal(&Handler_7BD7F0, nullptr);
		inst->AddLocal(&Handler_7BE590, tEntity);
		inst->AddLocal(&Handler_7BE590, tEntity);
		inst->AddLocal(&Handler_7BE590, tTRUTH);
		inst->AddLocal(&Handler_7BE590, tEntity);
		inst->AddLocal(&Handler_7BE590, tINTEGER);
		inst->AddLocal(&Handler_7BE590, tEntity);
		inst->AddLocal(&Handler_7BE590, tVECTOR);
		inst->AddLocal(&Handler_7BE590, tVECTOR);
		inst->AddLocal(&Handler_7BE590, tVECTOR);
		inst->AddLocal(&Handler_7BE590, tVECTOR);
		inst->AddLocal(&Handler_7BE590, tNUMBER);
		inst->AddLocal(&Handler_7BE590, tVECTOR);
		inst->AddLocal(&Handler_7BE590, tEntity);
		inst->AddLocal(&Handler_7BE590, tVECTOR);
		inst->AddLocal(&Handler_7C32E0, tEntity);
		inst->AddLocal(&Handler_7C32E0, tEntity);

		inst->CalculateSize();

		return inst;
	};
};

trackMoveCtrl::Create();
