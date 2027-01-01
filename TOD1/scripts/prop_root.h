class prop_root : public Scriptbaked
{
public:
	//  Purpose: pair-flag helper (@0x62E140): disables the target node
	//  (SetFlags((flags & 0xFFE) | 1)) unless it is the node stored at
	//  params+0x84, params+0x88 is set, or the target is null. Called
	//  from State_13E with CommonScriptNode as the current node.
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

	//  Purpose: script-local helper @0x7A0E40 (invoked by State_13A):
	//  maps params+0x0C (0/1/2) onto params+0x34 (3/4/5) with journal
	//  0xB, then resolves the "PropCtrl"/"MoveCtrl"/"AICtrl"/
	//  "Fake_Collision"/"GroundMarker_Round" children via
	//  FindNode_Impl (@88EB60, pair {0, name}), journalling
	//  7/8/9/6/2 and storing each into params+0x24/0x28/0x2C/0x20/0x10,
	//  stopping at the first saved callstack ref; finally, with no ref
	//  and a GroundMarker_Round node, runs Helper_62E140 on it under
	//  CommonScriptNode and writes 1 to the caller output word. Null
	//  guards here are port-side.
	static void Local_7A0E40(ScriptThread* thread, void* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;

		switch (params[0x0c / sizeof(uint32_t)])
		{
		case 0:
			node->_86B4B0(0xb);
			params[0x34 / sizeof(uint32_t)] = 3;
			break;
		case 1:
			node->_86B4B0(0xb);
			params[0x34 / sizeof(uint32_t)] = 4;
			break;
		case 2:
			node->_86B4B0(0xb);
			params[0x34 / sizeof(uint32_t)] = 5;
			break;
		default:
			break;
		}

		int found[2] = {0, 0};
		auto resolve = [&](const char* name, uint32_t paramOffset, uint32_t journalId) -> bool
		{
			found[0] = 0;
			found[1] = (int)(uintptr_t)name;
			node->FindNode_Impl(found);
			node->_86B4B0(journalId);
			params[paramOffset / sizeof(uint32_t)] = (uint32_t)found[0];
			return thread->HasCallStackRef();
		};

		if (!resolve("PropCtrl", 0x24, 7) &&
		    !resolve("MoveCtrl", 0x28, 8) &&
		    !resolve("AICtrl", 0x2c, 9) &&
		    !resolve("Fake_Collision", 0x20, 6) &&
		    !resolve("GroundMarker_Round", 0x10, 2))
		{
			if (found[0])
			{
				int slot = found[0];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot);
			}
			if (!thread->HasCallStackRef() && out)
				*(int*)out = 1;
		}
	}

	//  Purpose: direct script send (@0x869E60 thunk) with null guards
	//  port-side (bird_root SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk) into a
	//  zeroed out slot (missing properties leave zero; PollWord_869E80
	//  precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: park thread handler @0x7A0D20 (field_60; thread handler
	//  for methods 0x13A/0x13C/0x13E/0x161/0x164/0x167/0x168/0x1DA/
	//  0x2E4; objdump): no AdjustStackSize on state 0, states 1/2 pop
	//  via @48E8F0(2), no decrement on pops, park epilogue (identical
	//  shape to Lever_Root Handler_728D10).
	static void Handler_7A0D20(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x161 (@0x7A0D90, objdump):
	//  triggers global script 0x11E on the sub-node at params+0x28,
	//  and (when no callstack ref) on params+0x2C; then decreases the
	//  state message count. Null-guarded port-side (native dereferences).
	static void State_7A0D90(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			Node* first = (Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)];
			if (first)
				first->TriggerGlobalScript(0x11e, nullptr);
			if (!thread->HasCallStackRef())
			{
				Node* second = (Node*)(uintptr_t)params[0x2c / sizeof(uint32_t)];
				if (second)
					second->TriggerGlobalScript(0x11e, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7A0DD0, objdump):
	//  when the node at params+0x1C is tagged for unload, sends script
	//  -10 to the Cache chain target (Cache params+0x254 -> params+0x40)
	//  with {CurrentScriptNode}, and on no callstack ref journals
	//  _86B4B0(5) and clears params+0x1C. Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7A0DD0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			Node* tagged = (Node*)(uintptr_t)params[0x1c / sizeof(uint32_t)];
			if (tagged && tagged->GetIsTaggedForUnload())
			{
				Node* chain = CacheScriptNode && CacheScriptNode->m_Parameters
					? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)]
					: nullptr;
				Node* target = (chain && chain->m_Parameters)
					? (Node*)(uintptr_t)chain->m_Parameters[0x40 / sizeof(uint32_t)]
					: nullptr;
				Node* slot = node;
				SendScript(target, -10, &slot);
				if (!thread->HasCallStackRef())
				{
					node->_86B4B0(5);
					params[0x1c / sizeof(uint32_t)] = 0;
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x7A1070, objdump):
	//  runs the script-local helper @7A0E40 with a scratch output
	//  word, then DecreaseStateMessageCount.
	static void State_7A1070(ScriptThread* thread, void*)
	{
		int scratch = 0;
		Local_7A0E40(thread, &scratch);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1DA (@0x7A1090, objdump):
	//  sends script -4 with {CurrentScriptNode} to the Cache chain
	//  target (Cache params+0x254 -> params+0x40), then (gated on
	//  thread+0x3C) triggers 0x93 on params+0x28, 0x2E2 on params+0x2C
	//  and 0x2E3 on params+0x24 of the current node; ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7A1090(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* chain = CacheScriptNode && CacheScriptNode->m_Parameters
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)]
			: nullptr;
		Node* target = (chain && chain->m_Parameters)
			? (Node*)(uintptr_t)chain->m_Parameters[0x40 / sizeof(uint32_t)]
			: nullptr;
		Node* slot = node;
		SendScript(target, -4, &slot);

		if (!thread->HasCallStackRef() && node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			Node* n28 = (Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)];
			if (n28) n28->TriggerGlobalScript(0x93, nullptr);
			if (!thread->HasCallStackRef())
			{
				Node* n2c = (Node*)(uintptr_t)params[0x2c / sizeof(uint32_t)];
				if (n2c) n2c->TriggerGlobalScript(0x2e2, nullptr);
				if (!thread->HasCallStackRef())
				{
					Node* n24 = (Node*)(uintptr_t)params[0x24 / sizeof(uint32_t)];
					if (n24) n24->TriggerGlobalScript(0x2e3, nullptr);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x164 (@0x7A1120, objdump):
	//  triggers 0x93 on params+0x28, then (gated on thread+0x3C)
	//  0x2E2 on params+0x2C, 0x2E3 on params+0x24, and 0x164 on
	//  params+0x24; ends with DecreaseStateMessageCount.
	static void State_7A1120(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			Node* n28 = (Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)];
			if (n28) n28->TriggerGlobalScript(0x93, nullptr);
			if (!thread->HasCallStackRef())
			{
				Node* n2c = (Node*)(uintptr_t)params[0x2c / sizeof(uint32_t)];
				if (n2c) n2c->TriggerGlobalScript(0x2e2, nullptr);
				if (!thread->HasCallStackRef())
				{
					Node* n24 = (Node*)(uintptr_t)params[0x24 / sizeof(uint32_t)];
					if (n24) n24->TriggerGlobalScript(0x2e3, nullptr);
					if (!thread->HasCallStackRef() && n24)
						n24->TriggerGlobalScript(0x164, nullptr);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x7A1190, objdump):
	//  when params+0x20 holds a node, invokes Helper_62E140 on it
	//  under CommonScriptNode, then (gated on thread+0x3C) triggers
	//  script 0x13E on params+0x2C; ends with
	//  DecreaseStateMessageCount.
	static void State_7A1190(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			Node* target = (Node*)(uintptr_t)params[0x20 / sizeof(uint32_t)];
			if (target)
			{
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				int targetWord = (int)(uintptr_t)target;
				Helper_62E140(thread, &targetWord);
				ScriptThread::CurrentScriptNode = node;
			}
			if (!thread->HasCallStackRef())
			{
				Node* n2c = (Node*)(uintptr_t)params[0x2c / sizeof(uint32_t)];
				if (n2c) n2c->TriggerGlobalScript(0x13e, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x167 (@0x7A11F0, objdump):
	//  journals _86B4B0(4), stores args[0] into params+0x18, and when
	//  that value and params+0x38 are both zero, triggers 0x93 on
	//  params+0x28, 0x2E2 on params+0x2C, 0x2E3 on params+0x24
	//  (each gated on thread+0x3C) and invokes Helper_62E140 on the
	//  output buffer under CommonScriptNode; ends with
	//  DecreaseStateMessageCount.
	static void State_7A11F0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			node->_86B4B0(4);
			const uint32_t value = args ? *(const uint32_t*)args : 0;
			params[0x18 / sizeof(uint32_t)] = value;
			if (value == 0 && params[0x38 / sizeof(uint32_t)] == 0)
			{
				Node* n28 = (Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)];
				if (n28) n28->TriggerGlobalScript(0x93, nullptr);
				if (!thread->HasCallStackRef())
				{
					Node* n2c = (Node*)(uintptr_t)params[0x2c / sizeof(uint32_t)];
					if (n2c) n2c->TriggerGlobalScript(0x2e2, nullptr);
					if (!thread->HasCallStackRef())
					{
						Node* n24 = (Node*)(uintptr_t)params[0x24 / sizeof(uint32_t)];
						if (n24) n24->TriggerGlobalScript(0x2e3, nullptr);
						if (!thread->HasCallStackRef())
						{
							ScriptThread::CurrentScriptNode = CommonScriptNode;
							int targetWord = (int)(uintptr_t)node;
							Helper_62E140(thread, &targetWord);
							ScriptThread::CurrentScriptNode = node;
						}
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x168 (@0x7A1290, objdump):
	//  writes 1 into the first argument word (an output flag), then
	//  DecreaseStateMessageCount.
	static void State_7A1290(ScriptThread* thread, void* args)
	{
		if (args)
			*(int*)args = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2E4 (@0x7A14A0, objdump):
	//  journals _86B4B0(3), copies the first argument word into
	//  params+0x14, and installs the Handler_7A0D20 -> Local_7A12B0
	//  method-information pair on this node (phase 0 via @48CE10,
	//  script GlobalScriptsArray[117] @A3B978); ends with
	//  DecreaseStateMessageCount.
	static void State_7A14A0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(3);
			if (args)
				node->m_Parameters[0x14 / sizeof(uint32_t)] = (uint32_t)*(const int*)args;
		}
		thread->StoreMethodInformation(&Handler_7A0D20, 0, &Local_7A12B0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[117]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: script-local transition handler @0x7A12B0 (tENTITY
	//  local; installed by State_2E4): on state 0 it reserves one
	//  stack slot (AdjustStackSize(1)) and, when params+0x0C == 1,
	//  snapshots the Cache list(entity) element selected by
	//  params+0x14 into the local slot (raw [[list+4]+4] indexing
	//  scaled by [Global[65]+0x24] @0x7A1418-7A142A; modelled with
	//  PerformOperation 10 in the repo pointer-array convention --
	//  the previous PerformOperation(11, (int*)&word) form passed a
	//  single word where op11 expects {&index, src, &list} and wrote
	//  through stack garbage, corrupting the heap), validates both
	//  nodes via prop 5 / 0x2B polls, then frame-waits in state 1
	//  (counter selected by thread flag bit 28 @0x7A1473). States
	//  1/2 gate pop(2) and snapshot the source node's
	//  position/orientation onto the params+0x24 target (polls
	//  discarded as native). All failure paths take the pop tail
	//  (stack decrement + PopFromCallstack @0x7A13CD). Null guards
	//  here are port-side.
	static void Local_7A12B0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node ? node->m_Parameters : nullptr;
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(1);
			if (!parameters || parameters[0x0c / sizeof(uint32_t)] != 1)
			{
				popTail();
				return;
			}
			if (!CacheScriptNode || !CacheScriptNode->m_Parameters)
			{
				popTail();
				return;
			}
			node->_86B4B0(0xfc);
			uint32_t listWord = CacheScriptNode->m_Parameters[0x470 / sizeof(uint32_t)];
			uint32_t elem = 0;
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (list65 && listWord)
			{
				int idx = (int)parameters[0x14 / sizeof(uint32_t)];
				int* pp[3] = { (int*)&elem, &idx, (int*)&listWord };
				list65->PerformOperation(10, pp);
			}
			thread->CurrentLocalSlot(0) = (int)elem;
			if (elem == 0)
			{
				popTail();
				return;
			}
			Node* const dstNode = (Node*)(uintptr_t)parameters[0x24 / sizeof(uint32_t)];
			Node* const srcNode = (Node*)(uintptr_t)elem;
			uint32_t pollOut = 0;
			PollWord_869E80(dstNode, 5, pollOut);
			if (pollOut == 0)
			{
				popTail();
				return;
			}
			PollWord_869E80(srcNode, 0x2b, pollOut);
			if (pollOut == 0)
			{
				popTail();
				return;
			}
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
			return;
		}

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			popTail();
			return;
		}

		{
			Node* const srcNode = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(0);
			Node* const dstNode = parameters
				? (Node*)(uintptr_t)parameters[0x24 / sizeof(uint32_t)]
				: nullptr;
			if (srcNode && dstNode)
			{
				uint32_t poll = 0;
				PollWord_869E80(dstNode, 5, poll);
				PollWord_869E80(srcNode, 0x2b, poll);
				Vector4f pos;
				srcNode->GetPos(pos);
				dstNode->SetPos(pos);
				PollWord_869E80(dstNode, 5, poll);
				PollWord_869E80(srcNode, 0x2b, poll);
				Orientation orient;
				srcNode->GetOrient(orient);
				dstNode->SetOrient(orient);
			}
		}
		popTail();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("prop_root", "Node", false, true);

		//  *(inst+0x60) = FUN_007A0D20 (objdump @0x7A153B).
		inst->SetField60(&Handler_7A0D20);

		inst->AddMember(0x373, (char*)"10", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0xa41, nullptr, 0);
		inst->AddMember(0xa42, (char*)"0", 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x616, nullptr, 0);
		inst->AddMember(0xa43, nullptr, 0);
		inst->AddMember(0xa44, nullptr, 0);
		inst->AddMember(0xf5, nullptr, 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0xa45, nullptr, 0);
		inst->AddMember(0x62a, (char*)"0", 0);
		inst->AddMember(0x62b, (char*)"0", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0xa46, (char*)"0", 0);
		inst->AddMember(0xa47, (char*)"0", 0);
		inst->AddMember(0x9b, nullptr, 0);
		inst->AddMember(0xa48, (char*)"0", 0);
		inst->AddMember(0xa49, (char*)"0", 0);
		inst->AddMember(0xa3, nullptr, 0);
		inst->AddMember(0xa4a, (char*)"0", 0);
		inst->AddMember(0xab, nullptr, 0);
		inst->AddMember(0xa4b, (char*)"0", 0);

		//  Method registrations in Create @0x7A14XX (observed): 0x13A
		//  (@7A0D20/@7A1070), 0x13C (@7A0D20/@7A0DD0), 0x13E
		//  (@7A0D20/@7A1190), 0x161 (@7A0D20/@7A0D90), 0x164
		//  (@7A0D20/@7A1120), 0x167 (@7A0D20), 0x168 (@7A0D20/@7A1290),
		//  0x1DA (@7A0D20/@7A1090), 0x2E4 (@7A0D20/@7A14A0).
		inst->AddMethod(0x13a, &Handler_7A0D20, &State_7A1070);
		inst->AddMethod(0x13c, &Handler_7A0D20, &State_7A0DD0);
		inst->AddMethod(0x13e, &Handler_7A0D20, &State_7A1190);
		inst->AddMethod(0x161, &Handler_7A0D20, &State_7A0D90);
		inst->AddMethod(0x164, &Handler_7A0D20, &State_7A1120);
		inst->AddMethod(0x167, &Handler_7A0D20, &State_7A11F0);
		inst->AddMethod(0x168, &Handler_7A0D20, &State_7A1290);
		inst->AddMethod(0x1da, &Handler_7A0D20, &State_7A1090);
		inst->AddMethod(0x2e4, &Handler_7A0D20, &State_7A14A0);

		//  Local registrations in Create (observed): (@7A0D20, null),
		//  (@7A12B0, tENTITY @A3CEE0).
		inst->AddLocal(&Handler_7A0D20, nullptr);
		inst->AddLocal(&Local_7A12B0, tEntity);

		inst->CalculateSize();

		return inst;
	};
};

prop_root::Create();
