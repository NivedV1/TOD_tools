class Trig_disabler : public Scriptbaked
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

	//  Purpose: read one parameters word at a byte offset
	//  (null-guarded; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (native passes a stack slot it then tests).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: test HasPropertyId (@0x86A130) for a property id
	//  word on a node, returning ga[0] (0 for a null node,
	//  port-side guard).
	static int HasPropId_86A130(Node* node, uint32_t propertyId)
	{
		int ga[2] = {0, (int)propertyId};
		if (node)
			node->HasPropertyId(ga);
		return ga[0];
	}

	//  Purpose: native 0x62E140 disable helper (bird_root
	//  Helper_62E140 precedent): node = CurrentScriptNode; bail
	//  when target == node params[0x84], node params[0x88] != 0,
	//  or target == 0; else target SetFlags((flags & 0xFFE) | 1),
	//  setting the Disable bit 0.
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

	//  Purpose: park thread handler @0x7DAC50 (field_60 and the
	//  method 0x1F4 thread handler, objdump): state 0 does
	//  AdjustStackSize(1); states 1/2 gate pop(2) -- a result of
	//  -1 decrements the stack size by one and pops the
	//  callstack, a result of 1 returns quietly, anything else
	//  falls into the park epilogue; any other state decrements
	//  by one and pops. Park epilogue writes state 1, Sleeping
	//  set / SleepRealTime clear, GetSceneTime and deadline -1.
	static void Handler_7DAC50(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1F4 (@0x7DACD0,
	//  objdump): scan this node's contacts and disable the
	//  trigger-chain nodes found through them. ResolveObject
	//  (@88D080) is seeded with {this node, Common params+0xBC};
	//  a set saved callstack ref then bails to the
	//  DecreaseStateMessageCount tail. Slot 0 (the single
	//  tINTEGER local) starts at 0 and Contacts (@88CD30) gives
	//  the count; the loop runs while slot0 <= count-1. Per
	//  contact at slot0 (GetContactNode @88CED0 buffer
	//  {out, index, 0}): when the contact HasPropertyId
	//  (Cache params+0x1B4), poll property 5 on it -- a zero
	//  poll advances; otherwise poll property 5 again and test
	//  HasPropertyId on that node: clear -> disable
	//  poll5(contact) via Helper_62E140 under Common. Set ->
	//  poll property 5 twice more (contact, then that node):
	//  a zero second poll disables poll5(contact), a nonzero
	//  one disables poll5(poll5(contact)). Each disable bails
	//  to the Decrease tail on a set saved callstack ref after
	//  the helper; the tail increments slot0, recounts with
	//  Contacts and loops. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences directly).
	static void State_7DACD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread)
			return;
		if (!node)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		int resolveBuf[2] = {(int)(uintptr_t)node,
		                     (int)ParamWord(CommonScriptNode, 0xBC)};
		node->ResolveObject(resolveBuf);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		auto contactAt = [&]() -> Node* {
			int buf[3] = {0, thread->CurrentLocalSlot(0), 0};
			node->GetContactNode(buf);
			return (Node*)(uintptr_t)(uint32_t)buf[0];
		};
		auto poll5 = [&](Node* target) -> uint32_t {
			uint32_t out = 0;
			PollWord_869E80(target, 5, out);
			return out;
		};
		auto hasCacheProp = [&](Node* target) -> bool {
			return HasPropId_86A130(target, ParamWord(CacheScriptNode, 0x1B4)) != 0;
		};

		thread->CurrentLocalSlot(0) = 0;
		int countBuf[1] = {0};
		node->Contacts(countBuf);
		while (thread->CurrentLocalSlot(0) <= countBuf[0] - 1)
		{
			uint32_t targetWord = 0;
			bool disable = false;

			Node* const contact = contactAt();
			if (hasCacheProp(contact))
			{
				Node* const first = contactAt();
				if (poll5(first) != 0)
				{
					Node* const second = (Node*)(uintptr_t)poll5(first);
					if (!hasCacheProp(second))
					{
						targetWord = poll5(contactAt());
						disable = true;
					}
					else
					{
						Node* const chain1 = (Node*)(uintptr_t)poll5(contactAt());
						Node* const chain2 = (Node*)(uintptr_t)poll5(chain1);
						if (chain2 == nullptr)
						{
							targetWord = poll5(contactAt());
						}
						else
						{
							//  Native re-polls contact then that
							//  node here; the deterministic second
							//  poll is exactly chain2.
							targetWord = (uint32_t)(uintptr_t)chain2;
						}
						disable = true;
					}
				}
			}

			if (disable)
			{
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				int slot = (int)targetWord;
				Helper_62E140(thread, &slot);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}

			thread->CurrentLocalSlot(0) += 1;
			countBuf[0] = 0;
			node->Contacts(countBuf);
		}
		thread->DecreaseStateMessageCount();
		(void)ParamNode;
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trig_disabler", "Node", false, false);

		//  *(inst+0x60) = @0x7DAC50 (Create @0x7DAFA0, objdump).
		//  No members are registered in this Create.
		inst->SetField60(&Handler_7DAC50);

		//  Method registration in Create @0x7DAFA0: 0x1F4
		//  (thread @7DAC50, state @7DACD0).
		inst->AddMethod(0x1f4, &Handler_7DAC50, &State_7DACD0);

		//  Local registration in Create: (@7DAC50, tINTEGER).
		inst->AddLocal(&Handler_7DAC50, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trig_disabler::Create();
