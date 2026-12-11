class pallet : public Scriptbaked
{
public:
	//  Purpose: string equality for Helper_793550's tSTRING
	//  PerformOperation(1) name compares (repo StringType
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

	//  Purpose: native @0x62E140 helper ((thread, targetSlot)
	//  cdecl): unless the current node's params+0x88 word is
	//  set or the target is the params+0x84 word, set the
	//  target's Disable bit via SetFlags((flags & 0xFFE) | 1)
	//  (bird_root Helper_62E140 precedent, copied).
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	//  Purpose: native @0x62E110 helper ((thread, targetSlot)):
	//  unless CommonScriptNode params+0x88 is set, clear the
	//  target's Disable bit via SetFlags(flags & 0xFFE)
	//  (master_control_load_ctrl Helper_62E110 precedent).
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || !CommonScriptNode->m_Parameters ||
			CommonScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: native @0x62E180 helper (pair form): OR the
	//  pair mask word into the target's low flag bits,
	//  SetFlags((flags & 0xFFF) | pair[1])
	//  (Fake_Elevator_Root Helper_62E180 precedent).
	static void Helper_62E180(uint32_t pair[2])
	{
		Node* target = (Node*)(uintptr_t)pair[0];
		if (target)
			target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: native @0x62E1B0 helper (pair form): clear the
	//  pair mask bits from the target's low flag bits,
	//  SetFlags((flags & ~mask) & 0xFFF)
	//  (Door_AICtrl Helper_62E1B0 precedent).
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

	//  Purpose: child scan helper @0x793550 (called by the 0x13A
	//  state): walks the current node's first-child/sibling
	//  chain ([node+0x44] then [child+0x34]); phase 1 stores the
	//  child named "ham" (@0x9C7534) into params+0x08 (journal
	//  1) and the child named "cheese" (@0x9C7538) into
	//  params+0x0C (journal 2) on tSTRING name compares
	//  (@48C3E0 GetName); phase 2 re-walks and Helper_62E140-
	//  disables every ham/cheese child that is not the stored
	//  one, under a temporary Common-node current swap,
	//  bailing when a saved callstack ref appears.
	static void Helper_793550(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		for (Node* child = node->m_FirstChild; child; child = child->GetNextSibling())
		{
			const char* const name = child->GetName();
			if (StringEqual(name, "ham"))
			{
				node->_86B4B0(1);
				params[0x08 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)child;
			}
			if (StringEqual(name, "cheese"))
			{
				node->_86B4B0(2);
				params[0x0c / sizeof(uint32_t)] = (uint32_t)(uintptr_t)child;
			}
		}

		Node* const savedCurrent = ScriptThread::CurrentScriptNode;
		for (Node* child = node->m_FirstChild; child; child = child->GetNextSibling())
		{
			const char* const name = child->GetName();
			int slot = (int)(uintptr_t)child;
			if (StringEqual(name, "ham") &&
				(uint32_t)(uintptr_t)child != params[0x08 / sizeof(uint32_t)])
			{
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
				ScriptThread::CurrentScriptNode = savedCurrent;
			}
			if (StringEqual(name, "cheese") &&
				(uint32_t)(uintptr_t)child != params[0x0c / sizeof(uint32_t)])
			{
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
				ScriptThread::CurrentScriptNode = savedCurrent;
				if (thread && thread->HasCallStackRef())
					break;
			}
		}
	}

	//  Purpose: Adjust(1) park thread handler @0x7936B0
	//  (field_60; thread handler for methods
	//  0x13A/0x1AB/0x1AC/0x1AD): state 0 adjusts 1 then parks;
	//  states 1/2 gate pop(2) with a one-slot decrement on the
	//  pop paths; park epilogue as in Handler_7AC850
	//  (target_ctrl.h precedent).
	static void Handler_7936B0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13A (@0x793730,
	//  objdump): sets user-type bit 0x80000 on the current node
	//  (GetUserType @48F390 | 0x80000 -> SetUserType @48F3A0),
	//  runs the child scan Helper_793550, then, when no saved
	//  callstack ref is set, Helper_62E140-disables the
	//  params+0x08 node under a Common-node current swap.
	//  Ends with DecreaseStateMessageCount.
	static void State_793730(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			node->SetUserType(node->GetUserType() | 0x80000);
			Helper_793550(thread);
			if (!thread->HasCallStackRef())
			{
				int slot = (int)node->m_Parameters[0x08 / sizeof(uint32_t)];
				Node* const savedCurrent = ScriptThread::CurrentScriptNode;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
				ScriptThread::CurrentScriptNode = savedCurrent;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1AB (@0x7937A0,
	//  objdump): Helper_62E110-enables the params+0x08 node
	//  under a Common-node current swap; when no saved
	//  callstack ref is set, Helper_62E140-disables the
	//  params+0x0C node the same way. Ends with
	//  DecreaseStateMessageCount.
	static void State_7937A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			Node* const savedCurrent = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			int slot8 = (int)params[0x08 / sizeof(uint32_t)];
			Helper_62E110(thread, &slot8);
			if (!thread->HasCallStackRef())
			{
				int slotC = (int)params[0x0c / sizeof(uint32_t)];
				Helper_62E140(thread, &slotC);
			}
			ScriptThread::CurrentScriptNode = savedCurrent;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1AC (@0x793810,
	//  objdump): mirror of the 0x1AB state — Helper_62E110-
	//  enables the params+0x0C node, then (no saved ref)
	//  Helper_62E140-disables the params+0x08 node, both under
	//  a Common-node current swap. Ends with
	//  DecreaseStateMessageCount.
	static void State_793810(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			Node* const savedCurrent = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			int slotC = (int)params[0x0c / sizeof(uint32_t)];
			Helper_62E110(thread, &slotC);
			if (!thread->HasCallStackRef())
			{
				int slot8 = (int)params[0x08 / sizeof(uint32_t)];
				Helper_62E140(thread, &slot8);
			}
			ScriptThread::CurrentScriptNode = savedCurrent;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1AD (@0x793880,
	//  objdump): sets slot0 = 1, triggers script (0x3A, 0x3A)
	//  with args[1] on the current node; then, while no saved
	//  callstack ref appears: Helper_62E180({node, 2}) under
	//  Common, ResolveObject (@88D080) seeded with the Common
	//  params+0xBC word, Contacts (@88CD30) count — a positive
	//  count clears slot0 — and Helper_62E1B0({node, 2}).
	//  Writes slot0 to args[0]. Ends with
	//  DecreaseStateMessageCount.
	static void State_793880(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			(void)params;
			thread->CurrentLocalSlot(0) = 1;

			const uint32_t* const argWords = (const uint32_t*)args;
			uint32_t buf[1] = {args ? argWords[1] : 0};
			node->TriggerScript(0x3a, 0x3a, (const uint8_t*)buf);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			Node* const savedCurrent = ScriptThread::CurrentScriptNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 2};
			Helper_62E180(pair);
			ScriptThread::CurrentScriptNode = savedCurrent;
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			int resolveArgs[2] = {0, 0};
			if (CommonScriptNode && CommonScriptNode->m_Parameters)
				resolveArgs[1] = (int)CommonScriptNode->m_Parameters[0xbc / sizeof(uint32_t)];
			node->ResolveObject(resolveArgs);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			int contactCount = 0;
			node->Contacts(&contactCount);
			if (contactCount > 0)
				thread->CurrentLocalSlot(0) = 0;
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair);
			ScriptThread::CurrentScriptNode = savedCurrent;
			if (!thread->HasCallStackRef() && args)
				*(uint32_t*)args = (uint32_t)thread->CurrentLocalSlot(0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("pallet", "Node", false, false);

		inst->AddMember(0x6ef, nullptr, 0);
		inst->AddMember(0x6f0, nullptr, 0);
		inst->AddMember(0x6f1, nullptr, 0);
		//  *(inst+0x60) = @0x7936B0 (objdump in Create @0x7939xx).
		inst->SetField60(&Handler_7936B0);

		//  Method registrations in Create (objdump): 0x13A
		//  (thread @7936B0, state @793730), 0x1AB (@7936B0/
		//  @7937A0), 0x1AC (@7936B0/@793810), 0x1AD (@7936B0/
		//  @793880).
		inst->AddMethod(0x13a, &Handler_7936B0, &State_793730);
		inst->AddMethod(0x1ab, &Handler_7936B0, &State_7937A0);
		inst->AddMethod(0x1ac, &Handler_7936B0, &State_793810);
		inst->AddMethod(0x1ad, &Handler_7936B0, &State_793880);

		//  Local registrations in Create (objdump): (@7936B0,
		//  tTRUTH [0xA3CEC4]).
		inst->AddLocal(&Handler_7936B0, tTRUTH);

		inst->CalculateSize();

		return inst;
	};
};

pallet::Create();
