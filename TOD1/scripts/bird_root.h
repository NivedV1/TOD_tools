class bird_root : public Scriptbaked
{
public:
	//  Native 0x869E60 thunk: node->m_ScriptEntity->Script->_48A7E0(
	//  node, scriptId, args) -- direct send, no TriggerGlobalScript
	//  fallback. Null guards are port-side (mirrors master_control).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Park thread handler @0x4A5F40 (field_60; thread handler for methods
	//  0x13A/0x13C/0x161/0x168/0x1DA/0x33A; REA observed FUN_004a5f40):
	//  identical shape to IntroMain @723BB0 (AdjustStackSize(1) on state 0,
	//  stack-size decrement on the default/pop paths, park epilogue).
	static void Handler_4A5F40(ScriptThread* thread)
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

	//  Thread handler @0x4A5D20 (methods 0xD7/0x19F/799/0x339; REA +
	//  objdump): multi-state wait machine over params[0x20]/[0x24]/[0x1C]
	//  sub-nodes with _869E60 sends (-4/-2/-2), pops 1/2/3/5 by state,
	//  ending state=4 + SetSleepTime(-1.0f, false) @48F2E0.
	static void Handler_4A5D20(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			if (parameters[0x20 / sizeof(uint32_t)] != 0)
			{
				SendScript((Node*)parameters[0x20 / sizeof(uint32_t)], -4, nullptr);
				goto CASE1;
			}
			break;

		case 1:
		CASE1:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		case 2:
			goto CASE2;

		case 3:
			goto CASE3;

		case 4:
		case 5:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(5);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			goto EPILOGUE;

		default:
			thread->PopFromCallstack();
			return;
		}

		if (parameters[0x24 / sizeof(uint32_t)] != 0)
			SendScript((Node*)parameters[0x24 / sizeof(uint32_t)], -2, nullptr);

	CASE2:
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

		SendScript((Node*)parameters[0x1C / sizeof(uint32_t)], -2, nullptr);

	CASE3:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
			{
				thread->PopFromCallstack();
				return;
			}
			if (result == 1)
				return;
		}

	EPILOGUE:
		thread->GetCurrentStackElement()->m_Current = 4;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Thread handler @0x4A5BE0 (second 0x19F registration; REA +
	//  objdump): states 1/2 pop(2), 4/5 pop(5), fallthrough sends -10 to
	//  params[0x24] node, state 3 pop(3), then state=4 + wait-frame
	//  epilogue (NewFrameNumber/TotalFrames+1 by SceneTimeSynced).
	static void Handler_4A5BE0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			goto WAITFRAME;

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
			goto CASE3;

		case 4:
		case 5:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(5);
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

		SendScript((Node*)parameters[0x24 / sizeof(uint32_t)], -10, nullptr);

	CASE3:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
			{
				thread->PopFromCallstack();
				return;
			}
			if (result == 1)
				return;
		}

		thread->GetCurrentStackElement()->m_Current = 4;

	WAITFRAME:
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
	}

	//  Paired state for method 0xD7 (@0x4A5E20, objdump): sub-node at
	//  params[0x24] gets _86B4B0(1), args[0] float stored into its
	//  params+0x0C, then _869E60 send (-12) to it; decrease count.
	static void State_4A5E20(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* subNode = (Node*)node->m_Parameters[0x24 / sizeof(uint32_t)];
		subNode->_86B4B0(1);
		*(float*)&subNode->m_Parameters[0x0C / sizeof(uint32_t)] = *(float*)args;
		SendScript(subNode, -12, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x19F, first registration (@0x4A5E70,
	//  objdump): if args[1] == 1, _86B4B0(0) on params[0x24] sub-node,
	//  store args[0] dword into its params+0x08, then
	//  StoreMethodInformation(@48CE10: field_4=0) pairing @4A5D20 ->
	//  @4A5BE0; always ends with DecreaseStateMessageCount.
	static void State_4A5E70(ScriptThread* thread, void* args)
	{
		const int* data = (const int*)args;
		if (data[1] == 1)
		{
			Node* node = ScriptThread::CurrentScriptNode;
			Node* subNode = (Node*)node->m_Parameters[0x24 / sizeof(uint32_t)];
			subNode->_86B4B0(0);
			subNode->m_Parameters[0x08 / sizeof(uint32_t)] = (uint32_t)data[0];
			thread->StoreMethodInformation(&Handler_4A5D20, 0, &Handler_4A5BE0,
			                               node,
			                               Scriptbaked::GetGlobalScriptByName("bird_root"));
		}
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x19F, second registration (@0x4A5CC0,
	//  objdump): if args[1] == 0, _86B4B0(0) on params[0x24] sub-node,
	//  store args[0] into its params+0x08, _869E60 send (-8) to it, and
	//  if no callstack ref: StoreMethodInformation(@48CDF0: field_4=-1)
	//  pairing @4A5BE0 -> null on CurrentScriptNode with null script;
	//  always ends with DecreaseStateMessageCount.
	static void State_4A5CC0(ScriptThread* thread, void* args)
	{
		const int* data = (const int*)args;
		if (data[1] == 0)
		{
			Node* node = ScriptThread::CurrentScriptNode;
			Node* subNode = (Node*)node->m_Parameters[0x24 / sizeof(uint32_t)];
			subNode->_86B4B0(0);
			subNode->m_Parameters[0x08 / sizeof(uint32_t)] = (uint32_t)data[0];
			SendScript(subNode, -8, nullptr);
			if (!thread->HasCallStackRef())
			{
				thread->StoreMethodInformation(&Handler_4A5BE0, -1, nullptr,
				                               node, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x13C (@0x4A5FC0, objdump): zero
	//  thread stack slot [CurrentParameterOffset] (native flat-stack
	//  word at [stack0.contents + CurrentParameterOffset]; the port
	//  stack is per-slot, one int per slot, so the equivalent is the
	//  contents of the slot at that offset), then decrease.
	static void State_4A5FC0(ScriptThread* thread, void*)
	{
		int* slot = thread->GetStackSlotContents((unsigned int)ScriptThread::CurrentParameterOffset);
		if (slot)
			*slot = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x161 (@0x4A5FE0, objdump):
	//  StoreMethodInformation(@48CE10: field_4=0) pairing @4A5F40 ->
	//  @4A5D20, then DecreaseStateMessageCount.
	static void State_4A5FE0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_4A5F40, 0, &Handler_4A5D20,
		                               ScriptThread::CurrentScriptNode,
		                               Scriptbaked::GetGlobalScriptByName("bird_root"));
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x168 (@0x4A6050, objdump): *(int*)args = 1,
	//  then tail DecreaseStateMessageCount.
	static void State_4A6050(ScriptThread* thread, void* args)
	{
		*(int*)args = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x1DA (@0x4A6010, objdump): _869E60 send
	//  (-4, {CurrentScriptNode}) to node at
	//  CacheScriptNode->params[0x254]->params[0x40]; then decrease.
	//  (Null guards on the chain are port-side; SendScript itself
	//  already guards node/script.)
	static void State_4A6010(ScriptThread* thread, void*)
	{
		Node* slot = ScriptThread::CurrentScriptNode;
		Node* cacheParamsNode = (Node*)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)];
		if (cacheParamsNode)
		{
			Node* target = (Node*)cacheParamsNode->m_Parameters[0x40 / sizeof(uint32_t)];
			SendScript(target, -4, &slot);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x33A (@0x4A6170, objdump): sub-node at
	//  params[0x20] gets _86B4B0(7) and its params+0x30 zeroed, then
	//  _869E60 send (-7) to node at params[0x24]; decrease count.
	static void State_4A6170(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* subNode = (Node*)parameters[0x20 / sizeof(uint32_t)];
		subNode->_86B4B0(7);
		subNode->m_Parameters[0x30 / sizeof(uint32_t)] = 0;
		SendScript((Node*)parameters[0x24 / sizeof(uint32_t)], -7, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x62E140 helper (@4A62CA call site; (thread, targetSlot)
	//  cdecl): node = CurrentScriptNode (native sets it to
	//  CommonScriptNode @A3B590 before the call); target = *targetSlot.
	//  Bail when target == node params[0x84], node params[0x88] != 0, or
	//  target == 0; else target SetFlags((flags & 0xFFE) | 1) (sets the
	//  Disable bit 0). Mirrors character_sentry_ai Helper_62E140.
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

	//  Opacity-timer local @0x4A61B0 (objdump; registered as local
	//  (tNUMBER), transition handler stored by methods 799/0x339):
	//  slot0 (AdjustStackSize(1) on state 0, params+0x14=1) accumulates
	//  Character opacity toward the endpoints: value = TimePassed
	//  (@A3DCC4) * params[0x38] rate + opacity, clamped to [0,1]
	//  (_86B4B0(13) + rate=0 on clamp), then SetOpacity (@4A5BA0).
	//  Rate 0: _86B4B0(4), params+0x14=0; params[0x34] != 0 ->
	//  StoreMethodInformation(@48CDF0: field_4=-1) pairing @4A5D20 ->
	//  @4A61B0; else _86B4B0(5), params+0x18=0, Helper_62E140 on
	//  CommonScriptNode, gate pop(1), then the same store; gate pop(2)
	//  leads to the state=3 frame-wait epilogue. States 1/2/3/4 enter
	//  at the post-helper gate / pop(2) gate / pop(4) fallthrough
	//  respectively (native jump table @4A6360); default pops.
	static void Handler_4A61B0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		int result = 0;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			node->_86B4B0(4);
			parameters[0x14 / sizeof(uint32_t)] = 1;
			break;

		case 1:
			goto POST_HELPER_GATE;

		case 2:
			goto GATE2;

		case 3:
		case 4:
			if (thread->HasCallStackRef())
			{
				result = thread->PopFromStackAndSetCurrent(4);
				if (result == -1)
					goto POP_EXIT;
				if (result == 1)
					return;
			}
			break;

		default:
			goto POP_EXIT;
		}

		{
			float* slot = (float*)&thread->CurrentLocalSlot(0);
			const float value = Scene::TimePassed
				* *(float*)&parameters[0x38 / sizeof(uint32_t)]
				+ ((Character*)node)->GetOpacity();
			*slot = value;
			if (value < 0.0f || value > 1.0f)
			{
				node->_86B4B0(13);
				*slot = (value < 0.0f) ? 0.0f : 1.0f;
				*(float*)&parameters[0x38 / sizeof(uint32_t)] = 0.0f;
			}
			((Character*)node)->SetOpacity(*slot);
			if (!(*(float*)&parameters[0x38 / sizeof(uint32_t)] == 0.0f))
				goto EPILOGUE;
			node->_86B4B0(4);
			const int flag = (int)parameters[0x34 / sizeof(uint32_t)];
			parameters[0x14 / sizeof(uint32_t)] = 0;
			if (flag != 0)
				goto STORE_INFO;
			node->_86B4B0(5);
			parameters[0x18 / sizeof(uint32_t)] = 0;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			int targetWord = (int)(uintptr_t)node;
			Helper_62E140(thread, &targetWord);
		}

	POST_HELPER_GATE:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	STORE_INFO:
		thread->StoreMethodInformation(&Handler_4A5D20, -1, &Handler_4A61B0,
		                               node,
		                               Scriptbaked::GetGlobalScriptByName("bird_root"));

	GATE2:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	EPILOGUE:
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Paired state for method 0x13A (@0x4A6070, objdump): five
	//  FindNode_Impl lookups ("MoveCtrl", "AICtrl", "Probe",
	//  "SoundEmitter", "TargetCtrl"), each followed by _86B4B0(id)
	//  (7/8/3/9/6) and storing the found node into params
	//  +0x20/+0x24/+0x10/+0x28/+0x1C, gated on thread+0x3C between
	//  steps; ends with DecreaseStateMessageCount.
	static void State_4A6070(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int found[2] = {0, 0};

		found[1] = (int)"MoveCtrl";
		node->FindNode_Impl(found);
		node->_86B4B0(7);
		parameters[0x20 / sizeof(uint32_t)] = (uint32_t)found[0];

		if (!thread->HasCallStackRef())
		{
			found[1] = (int)"AICtrl";
			node->FindNode_Impl(found);
			node->_86B4B0(8);
			parameters[0x24 / sizeof(uint32_t)] = (uint32_t)found[0];

			if (!thread->HasCallStackRef())
			{
				found[1] = (int)"Probe";
				node->FindNode_Impl(found);
				node->_86B4B0(3);
				parameters[0x10 / sizeof(uint32_t)] = (uint32_t)found[0];

				if (!thread->HasCallStackRef())
				{
					found[1] = (int)"SoundEmitter";
					node->FindNode_Impl(found);
					node->_86B4B0(9);
					parameters[0x28 / sizeof(uint32_t)] = (uint32_t)found[0];

					if (!thread->HasCallStackRef())
					{
						found[1] = (int)"TargetCtrl";
						node->FindNode_Impl(found);
						node->_86B4B0(6);
						parameters[0x1C / sizeof(uint32_t)] = (uint32_t)found[0];
					}
				}
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 799 (@0x4A6380, objdump): args[0] float
	//  > 0 -> SetOpacity(0.0f) (@4A5BA0), _86B4B0(13), params+0x38 =
	//  1.0f/args[0], StoreMethodInformation(@48CDF0: field_4=-1)
	//  pairing @4A5D20 -> @4A61B0 timer; else SetOpacity(1.0f),
	//  _86B4B0(13), params+0x38 = 0. Ends with DecreaseStateMessageCount.
	static void State_4A6380(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		const float value = *(const float*)args;
		if (value > 0.0f)
		{
			((Character*)node)->SetOpacity(0.0f);
			node->_86B4B0(13);
			*(float*)&node->m_Parameters[0x38 / sizeof(uint32_t)] = 1.0f / value;
			thread->StoreMethodInformation(&Handler_4A5D20, -1, &Handler_4A61B0,
			                               node,
			                               Scriptbaked::GetGlobalScriptByName("bird_root"));
		}
		else
		{
			((Character*)node)->SetOpacity(1.0f);
			node->_86B4B0(13);
			*(float*)&node->m_Parameters[0x38 / sizeof(uint32_t)] = 0.0f;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x339 (@0x4A5ED0, objdump): args[0] float
	//  > 0 -> SetOpacity(1.0f) (@4A5BA0), _86B4B0(13), params+0x38 =
	//  -(1.0f/args[0]); else SetOpacity(0.0f). Ends with
	//  DecreaseStateMessageCount.
	static void State_4A5ED0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		const float value = *(const float*)args;
		if (value > 0.0f)
		{
			((Character*)node)->SetOpacity(1.0f);
			node->_86B4B0(13);
			*(float*)&node->m_Parameters[0x38 / sizeof(uint32_t)] = -(1.0f / value);
		}
		else
		{
			((Character*)node)->SetOpacity(0.0f);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("bird_root", "Character", false, true);

		//  *(inst+0x60) = FUN_004A5F40 (REA @0x4A6410, observed).
		inst->SetField60(&Handler_4A5F40);

		inst->AddMember(0x373, (char*)"16", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x2a8, (char*)"7", 0);
		inst->AddMember(0x9e2, nullptr, 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x616, nullptr, 0);
		inst->AddMember(0x625, nullptr, 0);
		inst->AddMember(0xf5, nullptr, 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0x7d7, nullptr, 0);
		inst->AddMember(0x618, nullptr, 0);
		inst->AddMember(0x62a, (char*)"8", 0);
		inst->AddMember(0x62b, (char*)"0", 0);
		inst->AddMember(0x15c6, (char*)"0.000000", 0);
		inst->AddMember(0x639, nullptr, 0);

		//  Method registrations in @0x4A6410 (observed; AddMethod @48A690):
		//  0xD7 (thread @4A5D20, state @4A5E20), 0x13A (thread @4A5F40,
		//  state @4A6070), 0x13C (@4A5F40/@4A5FC0), 0x161 (@4A5F40/@4A5FE0),
		//  0x168 (@4A5F40/@4A6050), 0x19F x2 (@4A5D20/@4A5E70 and
		//  @4A5BE0/@4A5CC0), 0x1DA (@4A5F40/@4A6010), 799 (@4A5D20/@4A6380),
		//  0x339 (@4A5D20/@4A5ED0), 0x33A (@4A5F40/@4A6170).
		//  All 11 method registrations are ported here.
		inst->AddMethod(0xd7, &Handler_4A5D20, &State_4A5E20);
		inst->AddMethod(0x13a, &Handler_4A5F40, &State_4A6070);
		inst->AddMethod(0x13c, &Handler_4A5F40, &State_4A5FC0);
		inst->AddMethod(0x161, &Handler_4A5F40, &State_4A5FE0);
		inst->AddMethod(0x168, &Handler_4A5F40, &State_4A6050);
		inst->AddMethod(0x19f, &Handler_4A5D20, &State_4A5E70);
		inst->AddMethod(0x19f, &Handler_4A5BE0, &State_4A5CC0);
		inst->AddMethod(0x1da, &Handler_4A5F40, &State_4A6010);
		inst->AddMethod(799, &Handler_4A5D20, &State_4A6380);
		inst->AddMethod(0x339, &Handler_4A5D20, &State_4A5ED0);
		inst->AddMethod(0x33a, &Handler_4A5F40, &State_4A6170);

		//  Local registrations in @0x4A6410 (observed): (@4A5F40, tINTEGER),
		//  (@4A5BE0, null), (@4A5D20, null), (@4A61B0, tNUMBER).
		inst->AddLocal(&Handler_4A5F40, tINTEGER);
		inst->AddLocal(&Handler_4A5BE0, nullptr);
		inst->AddLocal(&Handler_4A5D20, nullptr);
		inst->AddLocal(&Handler_4A61B0, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

bird_root::Create();
