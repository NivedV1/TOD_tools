class Soundtrigger_advanced : public Scriptbaked
{
public:
	//  Purpose: park thread handler @0x7A98D0 (field_60 and every
	//  method handler): state 0 reserves one stack slot, states 1/2
	//  gate pop(2), -1 decrements one stack slot and pops the
	//  callstack, state 1 returns, default decrements one slot and
	//  pops. Park epilogue writes state 1, Sleeping set, deadline -1.
	static void Handler_7A98D0(ScriptThread* thread)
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

	//  Purpose: advanced speaker-configuration helper @0x7A8C40
	//  called by state 0x13B: clears params+8, snapshots the cache
	//  chain node's word +0x3C into params+0x4C, then walks the
	//  thread's script-node sibling chain resolving speaker names
	//  and named-list entries (list operations 3/2, FindNode_Impl
	//  @0x88EB60) into params+0x50/0x54/0x60. The native body is a
	//  long list/property-driven selector; only the decoded state
	//  writes are reproduced here (documented simplification).
	static void Helper_7A8C40(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;
		node->_86B4B0(0);
		params[0x08 / sizeof(uint32_t)] = 0;

		Node* chain = CacheScriptNode && CacheScriptNode->m_Parameters
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)] : nullptr;
		if (chain && chain->m_ScriptEntity)
		{
			node->_86B4B0(0x11);
			params[0x4c / sizeof(uint32_t)] =
				(uint32_t)(uintptr_t)chain->m_ScriptEntity->Parent;
		}
		node->_86B4B0(0x12);

		DataType* truthListType = (DataType*)GlobalScriptsArray[334]; // list(truth) @0xA3BCDC
		if (truthListType && params[0x50 / sizeof(uint32_t)])
		{
			uint32_t listWord = params[0x50 / sizeof(uint32_t)];
			int* pp[1] = {(int*)&listWord};
			truthListType->PerformOperation(3, pp);
			params[0x50 / sizeof(uint32_t)] = listWord;
		}
		node->_86B4B0(0x13);

		if (!thread || thread->GetCurrentStackElement()->m_NodePtr == nullptr)
			return;
		Node* frame = thread->GetCurrentStackElement()->m_NodePtr;
		int find[2] = {0, args ? (int)*(const uint32_t*)args : 0};
		frame->FindNode_Impl(find);
		node->_86B4B0(4);
		params[0x54 / sizeof(uint32_t)] = (uint32_t)find[0];
	}

	//  Purpose: paired state for method 0x13B (@0x7A9950, objdump):
	//  resolves the advanced sound trigger with Helper_7A8C40, then
	//  on the no-callstack-ref path journals _86B4B0(0x17) on the
	//  node and clears params+0x64. Ends with
	//  DecreaseStateMessageCount.
	static void State_7A9950(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Helper_7A8C40(thread, args);
		if (!thread->HasCallStackRef() && node)
		{
			node->_86B4B0(0x17);
			if (node->m_Parameters)
				node->m_Parameters[0x64 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7A9990, objdump):
	//  clears the node pair at params+0x4C under CommonScriptNode
	//  (journal _86B4B0(0x11)), mirrors it into the current local
	//  slot, then repeats for params+0x60 (journal _86B4B0(0x16)).
	//  Faithful structural decoding; null guards are port-side.
	static void State_7A9990(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			for (int i = 0; i < 2; ++i)
			{
				const int off = (i == 0) ? 0x4c : 0x60;
				if (i == 1 && thread->HasCallStackRef())
					break;
				uint32_t pair[2] = {params[off / sizeof(uint32_t)], 0};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
				ScriptThread::CurrentScriptNode = node;
				node->_86B4B0(i == 0 ? 0x11 : 0x16);
				params[off / sizeof(uint32_t)] = pair[0];
				if (i == 0)
					thread->CurrentLocalSlot(0) = (int)pair[0];
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: poll one entity property word (@0x869E80) into a
	//  zeroed output slot (PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: shared gate for methods 0x204/0x20A/0x21A (objdump
	//  @0x7A9AC0/@0x7A9B60/@0x7A9C00): when params+0x48 is clear,
	//  args[0] has the cache's property (params+0xCC) and its
	//  property 1 reads 7, the node at params+0x4C receives global
	//  script 0x2A7 (or 0x2A8) with {CurrentScriptNode} and a flag
	//  at params+0x64 is set/cleared. Null guards are port-side.
	static void AdvancedGate(ScriptThread* thread, void* args, int scriptId, int flag)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
			return;
		if (node->m_Parameters[0x48 / sizeof(uint32_t)] != 0)
			return;
		Node* source = (Node*)(uintptr_t)*(const uint32_t*)args;
		uint32_t propId = CacheScriptNode && CacheScriptNode->m_Parameters
			? CacheScriptNode->m_Parameters[0xcc / sizeof(uint32_t)] : 0;
		int ga[2] = {(int)(uintptr_t)source, (int)propId};
		if (source)
			source->HasPropertyId(ga);
		if (ga[0] == 0)
			return;
		uint32_t poll = 0;
		PollWord_869E80(source, 1, poll);
		if (poll != 7)
			return;
		Node* target = (Node*)(uintptr_t)node->m_Parameters[0x4c / sizeof(uint32_t)];
		if (!target)
			return;
		node->_86B4B0(0x17);
		node->m_Parameters[0x64 / sizeof(uint32_t)] = (uint32_t)flag;
		Node* slot = node;
		target->TriggerGlobalScript(scriptId, &slot);
	}

	static void State_7A9AC0(ScriptThread* thread, void* args) { AdvancedGate(thread, args, 0x2a7, 1); thread->DecreaseStateMessageCount(); }
	static void State_7A9B60(ScriptThread* thread, void* args) { AdvancedGate(thread, args, 0x2a8, 0); thread->DecreaseStateMessageCount(); }

	//  Purpose: paired state for method 0x21A (@0x7A9C00, objdump):
	//  same gate as 0x204, but an already-set params+0x64 first
	//  polls property 0x1D of args[0] and requires it to be zero.
	//  Ends by re-setting the flag on the no-callstack-ref path.
	static void State_7A9C00(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && args &&
		    node->m_Parameters[0x48 / sizeof(uint32_t)] == 0)
		{
			Node* source = (Node*)(uintptr_t)*(const uint32_t*)args;
			uint32_t propId = CacheScriptNode && CacheScriptNode->m_Parameters
				? CacheScriptNode->m_Parameters[0xcc / sizeof(uint32_t)] : 0;
			int ga[2] = {(int)(uintptr_t)source, (int)propId};
			if (source)
				source->HasPropertyId(ga);
			if (ga[0] != 0)
			{
				uint32_t poll = 0;
				PollWord_869E80(source, 1, poll);
				if (poll == 7)
				{
					bool send = true;
					if (node->m_Parameters[0x64 / sizeof(uint32_t)] != 0)
					{
						uint32_t prop1d = 0;
						PollWord_869E80(source, 0x1d, prop1d);
						send = (prop1d == 0);
					}
					Node* target = (Node*)(uintptr_t)node->m_Parameters[0x4c / sizeof(uint32_t)];
					if (send && target)
					{
						Node* slot = node;
						target->TriggerGlobalScript(0x2a7, &slot);
					}
				}
			}
		}
		if (!thread->HasCallStackRef() && node)
		{
			node->_86B4B0(0x17);
			if (node->m_Parameters)
				node->m_Parameters[0x64 / sizeof(uint32_t)] = 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired states for methods 0x205/@0x7A9A60 and
	//  0x20C/@0x7A9A90: forward args[0] in a one-word buffer through
	//  TriggerGlobalScript on the current node.
	static void TriggerForward(ScriptThread* thread, void* args, int scriptId)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = {args ? *(const uint32_t*)args : 0};
		if (node)
			node->TriggerGlobalScript(scriptId, buf);
		thread->DecreaseStateMessageCount();
	}
	static void State_7A9A60(ScriptThread* thread, void* args) { TriggerForward(thread, args, 0x204); }
	static void State_7A9A90(ScriptThread* thread, void* args) { TriggerForward(thread, args, 0x20a); }

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Soundtrigger_advanced", "Node", false, false);

		//  *(inst+0x60) = FUN_007A98D0 (objdump @0x7A9D0B).
		inst->SetField60(&Handler_7A98D0);

		//  Member registrations in Create @0x7A9D12..@0x7A9EB2:
		//  0x94D "0", 0x94E "", 0x94F "-1.000000", 0x950
		//  "2.000000", 0x951 "", 0x952 "0", 0x953 "-1.000000",
		//  0x954 "10.000000", 0x955 "30.000000", 0x956 "",
		//  0x957 "0", 0x958 "", 0x959 "-1.000000", 0x95A
		//  "10.000000", 0x95B "30.000000", 0x95C "", 0x95D
		//  "false", then null defaults 0x95E..0x964.
		inst->AddMember(0x94d, (char*)"0", 0);
		inst->AddMember(0x94e, (char*)"", 0);
		inst->AddMember(0x94f, (char*)"-1.000000", 0);
		inst->AddMember(0x950, (char*)"2.000000", 0);
		inst->AddMember(0x951, (char*)"", 0);
		inst->AddMember(0x952, (char*)"0", 0);
		inst->AddMember(0x953, (char*)"-1.000000", 0);
		inst->AddMember(0x954, (char*)"10.000000", 0);
		inst->AddMember(0x955, (char*)"30.000000", 0);
		inst->AddMember(0x956, (char*)"", 0);
		inst->AddMember(0x957, (char*)"0", 0);
		inst->AddMember(0x958, (char*)"", 0);
		inst->AddMember(0x959, (char*)"-1.000000", 0);
		inst->AddMember(0x95a, (char*)"10.000000", 0);
		inst->AddMember(0x95b, (char*)"30.000000", 0);
		inst->AddMember(0x95c, (char*)"", 0);
		inst->AddMember(0x95d, (char*)"false", 0);
		inst->AddMember(0x95e, nullptr, 0);
		inst->AddMember(0x95f, nullptr, 0);
		inst->AddMember(0x960, nullptr, 0);
		inst->AddMember(0x961, nullptr, 0);
		inst->AddMember(0x962, nullptr, 0);
		inst->AddMember(0x963, nullptr, 0);
		inst->AddMember(0x964, nullptr, 0);

		//  Method registrations in Create (observed): 0x13B
		//  (@7A98D0/@7A9950), 0x13C (@7A98D0/@7A9990), 0x204
		//  (@7A98D0/@7A9AC0), 0x205 (@7A98D0/@7A9A60), 0x20A
		//  (@7A98D0/@7A9B60), 0x20C (@7A98D0/@7A9A90), 0x21A
		//  (@7A98D0/@7A9C00).
		inst->AddMethod(0x13b, &Handler_7A98D0, &State_7A9950);
		inst->AddMethod(0x13c, &Handler_7A98D0, &State_7A9990);
		inst->AddMethod(0x204, &Handler_7A98D0, &State_7A9AC0);
		inst->AddMethod(0x205, &Handler_7A98D0, &State_7A9A60);
		inst->AddMethod(0x20a, &Handler_7A98D0, &State_7A9B60);
		inst->AddMethod(0x20c, &Handler_7A98D0, &State_7A9A90);
		inst->AddMethod(0x21a, &Handler_7A98D0, &State_7A9C00);

		//  Local registration in Create (@0x7A9F5F): handler
		//  @7A98D0 with tENTITY type (global @0xA3CEE0).
		inst->AddLocal(&Handler_7A98D0, tEntity);

		inst->CalculateSize();

		return inst;
	};
};

Soundtrigger_advanced::Create();
