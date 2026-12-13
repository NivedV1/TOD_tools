// vehicle_teleport_safe_point script class. Native ctor @0x832640: Scriptbaked
// ctor 0x48A530 ("vehicle_teleport_safe_point", "Node", 0, 1),
// field_60 = 0x8321A0, 3 AddMember calls (native order),
// 4 AddMethod calls (push order state, thread, id) and
// 3 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x8321A0, state 0x832220
//   method 0x161: thread 0x8321A0, state 0x8322B0
//   method 0x203: thread 0x832150, state 0x8325F0
//   method 0x203: thread 0x8321A0, state 0x8322E0
class vehicle_teleport_safe_point : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x8321A0
	//  (field_60; thread handler for methods
	//  0x13A/0x161/0x203; AddLocal (tINTEGER) proc,
	//  objdump): states 1/2 pop-wait via @0x48E8F0(2) when
	//  a saved callstack ref exists (result 1 returns, -1
	//  decrements the stack size word and pops, other
	//  results and no-ref fall into the park epilogue;
	//  default state takes the decrement pop path); state
	//  0 adjusts the stack by 1 (@0x48E6A0) into the park
	//  epilogue (state=1, sleep flags, scene-time read,
	//  sleep-until -1).
	static void Handler_8321A0(ScriptThread* thread)
	{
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
				if (result == 1)
					return;
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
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

	//  Purpose: teleport thread handler @0x832150 (thread
	//  handler for method 0x203; AddLocal (nullptr) proc;
	//  transition target of states 0x8322B0/0x8325F0 and of
	//  Handler_832300): states 1/2 pop-wait via @0x48E8F0(2)
	//  when a saved callstack ref exists (result 1 returns;
	//  -1, other results, no-ref and the default state pop
	//  the callstack with no stack-size decrement); state 0
	//  sets state 1 and SetSleepTime(-1.0f, false)
	//  (@0x48F2E0) with no stack adjust.
	static void Handler_832150(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef() &&
			    thread->PopFromStackAndSetCurrent(2) == 1)
				return;
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: teleport timer local proc @0x832300
	//  (AddLocal (tNUMBER) proc; transition target of
	//  State_8325F0): 6-state machine on the current stack
	//  element's m_Current (jump table @0x8325D0) over
	//  thread local slot0 (float timer). State 0 adjusts
	//  by 1 (@0x48E6A0), then through the cache chain
	//  (CacheScriptNode params+0x258 -> +0x24 -> +0x48
	//  target node) journals 0x7A and copies this node's
	//  params+4 vec3 into the target's params+0x28C,
	//  journals 0x7B and copies params+0x10 vec4 into the
	//  target's params+0x298, zeroes slot0, and falls
	//  into the timer body. States 2/3 enter at the
	//  pop(3) gate. Timer body: slot0 +=
	//  Scene::TimePassed (@0xA3DCC4); slot0 <= float
	//  params+0x20 (or unordered) sleeps; a missing
	//  cache-chain params+0x24 node also sleeps.
	//  Otherwise it zeroes the target (GetZeroVector
	//  @0x487F70 vec3 into params+0x28C under journal
	//  0x7A, {0,0,0,1} vec4 into params+0x298 under
	//  journal 0x7B), stores method information pairing
	//  Handler_832300 -> Handler_832150 on this node
	//  with GlobalScriptsArray[57] (@0xA3B888) via
	//  @0x48CDF0 (field_4 = -1), then the state-1 gate
	//  pop(1). States 4/5 enter at the pop(5) gate.
	//  Sleep sets state 2 and frame-waits
	//  (TotalFrames/NewFrameNumber + 1). Gates call
	//  PopFromStackAndSetCurrent(k) (@0x48E8F0) when a
	//  saved callstack ref exists (1 returns cleanly);
	//  the pop exit decrements the stack size once and
	//  pops. Null guards are port-side.
	static void Handler_832300(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (!params)
		{
			thread->PopFromCallstack();
			return;
		}
		const int slotOffset = thread->GetCurrentStackElement()->m_ParameterOffset;

		auto slotF = [&]() -> float&
		{
			return *reinterpret_cast<float*>(&thread->StackSlotAt(slotOffset));
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto popExit = [&]()
		{
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto storeTarget = [&](Node* target, int journal, int paramsOffset,
		                       const uint32_t* words, int count)
		{
			if (!target || !target->m_Parameters)
				return;
			target->_86B4B0((uint32_t)journal);
			uint32_t* const targetParams = target->m_Parameters;
			for (int i = 0; i < count; ++i)
				targetParams[(paramsOffset / sizeof(uint32_t)) + i] = words[i];
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(1);
			Node* const target = TeleportTarget48();
			const uint32_t vec3[3] = {
				params[0x04 / sizeof(uint32_t)],
				params[0x08 / sizeof(uint32_t)],
				params[0x0C / sizeof(uint32_t)] };
			storeTarget(target, 0x7A, 0x28C, vec3, 3);
			const uint32_t vec4[4] = {
				params[0x10 / sizeof(uint32_t)],
				params[0x14 / sizeof(uint32_t)],
				params[0x18 / sizeof(uint32_t)],
				params[0x1C / sizeof(uint32_t)] };
			storeTarget(target, 0x7B, 0x298, vec4, 4);
			slotF() = 0.0f;
			goto BODY;
		}

		case 1: goto GATE1;
		case 2:
		case 3: goto GATE3;
		case 4:
		case 5: goto GATE5;
		default:
			popExit();
			return;
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	BODY:
		slotF() += Scene::TimePassed;
		{
			const float limit =
				*reinterpret_cast<const float*>(&params[0x20 / sizeof(uint32_t)]);
			if (!(slotF() > limit))
				goto SLEEP2;
		}
		{
			Node* const node258 = ParamNode(CacheScriptNode, 0x258);
			if (!node258 || ParamWord(node258, 0x24) == 0)
				goto SLEEP2;
			Node* const target = TeleportTarget48();
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			const uint32_t zero3[3] = {
				*(const uint32_t*)&zeroVec.x,
				*(const uint32_t*)&zeroVec.y,
				*(const uint32_t*)&zeroVec.z };
			storeTarget(target, 0x7A, 0x28C, zero3, 3);
			const float one = 1.0f;
			const uint32_t quat[4] = {0, 0, 0, *(const uint32_t*)&one};
			storeTarget(target, 0x7B, 0x298, quat, 4);
			thread->StoreMethodInformation(&Handler_832300, -1, &Handler_832150,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[57]);
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP2;

	GATE5:
		{
			const int r = gate(5);
			if (r == 1) return;
		}
		popExit();
		return;

	SLEEP2:
		thread->GetCurrentStackElement()->m_Current = 2;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
	}

	//  Purpose: paired state for method 0x13A (@0x832220,
	//  objdump): GetWorldPos (@0x88CA80) on this node,
	//  journal 0, copies the position vec3 into
	//  params+4; when no saved callstack ref exists on
	//  the thread, GetWorldOrient (@0x88CAE0), journal 1,
	//  copies the orientation quat into params+0x10;
	//  tail decrease (@0x48CD50).
	static void State_832220(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			Vector4f vec;
			node->GetWorldPos(vec);
			node->_86B4B0(0);
			params[0x04 / sizeof(uint32_t)] = *(const uint32_t*)&vec.x;
			params[0x08 / sizeof(uint32_t)] = *(const uint32_t*)&vec.y;
			params[0x0C / sizeof(uint32_t)] = *(const uint32_t*)&vec.z;
			if (!thread->HasCallStackRef())
			{
				int quat[4] = {0, 0, 0, 0};
				node->GetWorldOrient(quat);
				node->_86B4B0(1);
				params[0x10 / sizeof(uint32_t)] = (uint32_t)quat[0];
				params[0x14 / sizeof(uint32_t)] = (uint32_t)quat[1];
				params[0x18 / sizeof(uint32_t)] = (uint32_t)quat[2];
				params[0x1C / sizeof(uint32_t)] = (uint32_t)quat[3];
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x8322B0,
	//  objdump): stores method information pairing
	//  Handler_8321A0 -> Handler_832150 on this node with
	//  GlobalScriptsArray[57] (@0xA3B888) via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_8322B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_8321A0, 0, &Handler_832150,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[57]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x203 (@0x8325F0,
	//  objdump): when the CacheScriptNode params+0x258
	//  node's params+0x24 word is nonzero, stores method
	//  information pairing Handler_832150 ->
	//  Handler_832300 on this node with
	//  GlobalScriptsArray[57] (@0xA3B888) via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_8325F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node258 = ParamNode(CacheScriptNode, 0x258);
		if (node258 && ParamWord(node258, 0x24) != 0)
		{
			thread->StoreMethodInformation(&Handler_832150, -1, &Handler_832300,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[57]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x203 (@0x8322E0,
	//  objdump): stores 0 into thread local slot 0
	//  directly ([[thread+8]+4][CurrentLocalOffset] = 0
	//  via [0xA3B760]); tail decrease (@0x48CD50).
	static void State_8322E0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		thread->CurrentLocalSlot(0) = 0;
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

	//  Purpose: teleport target node through the cache
	//  chain CacheScriptNode params+0x258 -> params+0x24
	//  -> params+0x48 (native raw word chain; ParamNode
	//  plausibility guards are port-side). Returns nullptr
	//  when any link is missing.
	static Node* TeleportTarget48()
	{
		Node* const node258 = ParamNode(CacheScriptNode, 0x258);
		if (!node258)
			return nullptr;
		Node* const node24 = ParamNode(node258, 0x24);
		if (!node24)
			return nullptr;
		return ParamNode(node24, 0x48);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("vehicle_teleport_safe_point", "Node", false, true);

		//  *(inst+0x60) = 0x8321A0 (native ctor).
		inst->SetField60(&Handler_8321A0);

		inst->AddMember(0x7f6, nullptr, 0);
		inst->AddMember(0x73b, nullptr, 0);
		inst->AddMember(0x222, (char*)"10.000000", 0);

		inst->AddMethod(0x13a, &Handler_8321A0, &State_832220);
		inst->AddMethod(0x161, &Handler_8321A0, &State_8322B0);
		inst->AddMethod(0x203, &Handler_832150, &State_8325F0);
		inst->AddMethod(0x203, &Handler_8321A0, &State_8322E0);

		inst->AddLocal(&Handler_8321A0, tINTEGER);
		inst->AddLocal(&Handler_832150, nullptr);
		inst->AddLocal(&Handler_832300, tNUMBER);

		inst->CalculateSize();
		
		return inst;
	};
};

vehicle_teleport_safe_point::Create();
