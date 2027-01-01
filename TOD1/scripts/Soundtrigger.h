class Soundtrigger : public Scriptbaked
{
public:
	//  Purpose: park thread handler @0x7A8630 (field_60 and every
	//  method handler): state 0 parks immediately, states 1/2 gate
	//  PopFromStackAndSetCurrent(2) on the saved callstack ref, -1
	//  pops the callstack with no stack-size decrement, state 1
	//  returns; default pops. Park epilogue writes state 1, Sleeping
	//  set, SleepRealTime clear, GetSceneTime and deadline -1.
	static void Handler_7A8630(ScriptThread* thread)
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

	//  Purpose: speaker-resolution helper @0x7A8970 called by state
	//  0x13B: resets the node's speaker word (params+8), walks the
	//  thread's saved script-node chain, resolves a speaker through
	//  HasPropertyId (@0x86A130) / FindNode_Impl (@0x88EB60) and
	//  stores the chosen node into params+0x18, finally testing the
	//  cache's sound-property id at params+0x17C. The native body is
	//  a list/property-driven selector; only its observable state
	//  writes are reproduced here (documented simplification).
	static void Helper_7A8970(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;
		node->_86B4B0(0);
		params[0x08 / sizeof(uint32_t)] = 0;
		if (!thread || !thread->HasSavedCallStack())
			return;
		node->_86B4B0(1);

		Node* chosen = (Node*)(uintptr_t)params[0x08 / sizeof(uint32_t)];
		if (args)
		{
			int ga[2] = {(int)(uintptr_t)chosen, (int)*(const uint32_t*)args};
			if (chosen)
				chosen->HasPropertyId(ga);
			if (ga[0] != 0)
			{
				Node* frame = thread->CurrentCallStackNode();
				if (frame && frame->m_Parameters)
				{
					int find[2] = {0, (int)*(const uint32_t*)args};
					frame->FindNode_Impl(find);
					chosen = (Node*)(uintptr_t)find[0];
				}
			}
		}
		node->_86B4B0(5);
		params[0x18 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)chosen;

		Node* final = (Node*)(uintptr_t)params[0x18 / sizeof(uint32_t)];
		if (final)
		{
			uint32_t propId = CacheScriptNode && CacheScriptNode->m_Parameters
				? CacheScriptNode->m_Parameters[0x17c / sizeof(uint32_t)] : 0;
			int ga[2] = {0, (int)propId};
			final->HasPropertyId(ga);
		}
	}

	//  Purpose: paired state for method 0x13B (@0x7A8A80, objdump):
	//  runs Helper_7A8970, then when there is no saved callstack ref
	//  journals _86B4B0(6) on the node and clears params+0x1C;
	//  ends with DecreaseStateMessageCount.
	static void State_7A8A80(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Helper_7A8970(thread, args);
		if (!thread->HasCallStackRef() && node)
		{
			node->_86B4B0(6);
			if (node->m_Parameters)
				node->m_Parameters[0x1c / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7A86A0, objdump):
	//  runs ClearNodePairIfTaggedForUnload (@0x629490) on the node
	//  pair at params+0x18 under CommonScriptNode, journals
	//  _86B4B0(5), writes the pair back and decreases the state count.
	//  Null guards are port-side.
	static void State_7A86A0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t pair[2] = {node->m_Parameters[0x18 / sizeof(uint32_t)], 0};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			ScriptThread::CurrentScriptNode = node;
			node->_86B4B0(5);
			node->m_Parameters[0x18 / sizeof(uint32_t)] = pair[0];
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: direct script send (@0x869E60 thunk) with port-side
	//  null guards (bird_root SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk) with
	//  a zeroed output slot (PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: shared gating helper for methods 0x204/0x20A/0x21A:
	//  when the node's params+0x14 word is clear, args[0] has cache
	//  property params+0xCC and its property 1 reads 7, the cache
	//  chain target receives a script send (0xFFFFFFE3 for set,
	//  0xFFFFFFE2 for clear) carrying {CurrentScriptNode}, and a
	//  flag at params+0x1C is written. Decoded from objdump
	//  @0x7A8760/@0x7A8800/@0x7A88A0; null guards are port-side.
	static void SoundStateGate(ScriptThread* thread, void* args, int scriptId, int flag)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
			return;
		if (node->m_Parameters[0x14 / sizeof(uint32_t)] != 0)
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

		node->_86B4B0(6);
		node->m_Parameters[0x1c / sizeof(uint32_t)] = (uint32_t)flag;
		//  Native target: Cache params+0x254 node -> its params+0x3C.
		Node* chain = CacheScriptNode && CacheScriptNode->m_Parameters
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)] : nullptr;
		Node* target = (chain && chain->m_Parameters)
			? (Node*)(uintptr_t)chain->m_Parameters[0x3c / sizeof(uint32_t)] : nullptr;
		Node* slot = node;
		SendScript(target, scriptId, &slot);
	}

	//  Purpose: paired state for method 0x204 (@0x7A8760, objdump):
	//  sets params+0x1C and sends -29 to the cache chain target.
	static void State_7A8760(ScriptThread* thread, void* args)
	{
		SoundStateGate(thread, args, -29, 1);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x20A (@0x7A8800, objdump):
	//  clears params+0x1C and sends -30 to the cache chain target.
	static void State_7A8800(ScriptThread* thread, void* args)
	{
		SoundStateGate(thread, args, -30, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x21A (@0x7A88A0, objdump):
	//  variation of the 0x204 gate: the send is additionally gated by
	//  params+0x1C and the cache chain node's word at +0x88; when
	//  neither blocks it, the -29 send is issued and a no-callstack-ref
	//  path journals _86B4B0(6) and sets params+0x1C. Structural
	//  skeleton; detailed cache-chain gating is documented here rather
	//  than replicated (native dereferences are unchecked).
	static void State_7A88A0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && args &&
		    node->m_Parameters[0x14 / sizeof(uint32_t)] == 0)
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
					Node* chain = CacheScriptNode && CacheScriptNode->m_Parameters
						? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)] : nullptr;
					Node* target = (chain && chain->m_Parameters)
						? (Node*)(uintptr_t)chain->m_Parameters[0x3c / sizeof(uint32_t)] : nullptr;
					const bool already = node->m_Parameters[0x1c / sizeof(uint32_t)] != 0;
					Node* guard = (chain && chain->m_Parameters)
						? (Node*)(uintptr_t)chain->m_Parameters[0x18 / sizeof(uint32_t)] : nullptr;
					Node* guard2 = guard && guard->m_Parameters
						? (Node*)(uintptr_t)guard->m_Parameters[0x3c / sizeof(uint32_t)] : nullptr;
					const bool guardSet = guard2 && guard2->m_Parameters &&
						guard2->m_Parameters[0x88 / sizeof(uint32_t)] != 0;
					if (!already || !guardSet)
					{
						Node* slot = node;
						SendScript(target, -29, &slot);
					}
					if (!thread->HasCallStackRef())
					{
						node->_86B4B0(6);
						node->m_Parameters[0x1c / sizeof(uint32_t)] = 1;
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired states for methods 0x205/@0x7A8700 and
	//  0x20C/@0x7A8730: forward args[0] in a one-word buffer through
	//  TriggerGlobalScript(@0x86A340) on the current node with the
	//  same script id; then DecreaseStateMessageCount.
	static void TriggerForward(ScriptThread* thread, void* args, int scriptId)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = {args ? *(const uint32_t*)args : 0};
		if (node)
			node->TriggerGlobalScript(scriptId, buf);
		thread->DecreaseStateMessageCount();
	}

	static void State_7A8700(ScriptThread* thread, void* args) { TriggerForward(thread, args, 0x204); }
	static void State_7A8730(ScriptThread* thread, void* args) { TriggerForward(thread, args, 0x20a); }

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Soundtrigger", "Node", false, false);

		//  *(inst+0x60) = FUN_007A8630 (objdump @0x7A8B0B).
		inst->SetField60(&Handler_7A8630);

		//  Member registrations in Create @0x7A8B12..@0x7A8B7E:
		//  0x94D "0", 0x94E "", 0x94F "-1.000000", 0x950
		//  "2.000000", 0x95D "false", 0x963 nullptr, 0x964 nullptr.
		inst->AddMember(0x94d, (char*)"0", 0);
		inst->AddMember(0x94e, (char*)"", 0);
		inst->AddMember(0x94f, (char*)"-1.000000", 0);
		inst->AddMember(0x950, (char*)"2.000000", 0);
		inst->AddMember(0x95d, (char*)"false", 0);
		inst->AddMember(0x963, nullptr, 0);
		inst->AddMember(0x964, nullptr, 0);

		//  Method registrations in Create (observed): 0x13B
		//  (@7A8630/@7A8A80), 0x13C (@7A8630/@7A86A0), 0x204
		//  (@7A8630/@7A8760), 0x205 (@7A8630/@7A8700), 0x20A
		//  (@7A8630/@7A8800), 0x20C (@7A8630/@7A8730), 0x21A
		//  (@7A8630/@7A88A0).
		inst->AddMethod(0x13b, &Handler_7A8630, &State_7A8A80);
		inst->AddMethod(0x13c, &Handler_7A8630, &State_7A86A0);
		inst->AddMethod(0x204, &Handler_7A8630, &State_7A8760);
		inst->AddMethod(0x205, &Handler_7A8630, &State_7A8700);
		inst->AddMethod(0x20a, &Handler_7A8630, &State_7A8800);
		inst->AddMethod(0x20c, &Handler_7A8630, &State_7A8730);
		inst->AddMethod(0x21a, &Handler_7A8630, &State_7A88A0);

		//  Local registration in Create (@0x7A8C26): handler
		//  @7A8630 with null type.
		inst->AddLocal(&Handler_7A8630, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

Soundtrigger::Create();
