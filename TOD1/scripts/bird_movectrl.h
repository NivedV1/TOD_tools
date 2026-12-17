class bird_movectrl : public Scriptbaked
{
public:
	//  Purpose: shared park epilogue for the three identical park
	//  handlers @0x4A0CA0/@0x4A0D70/@0x4A0DE0 (objdump): state 0 and
	//  states 1/2 (gate pop(2)) fall through to state=1 plus the
	//  sleep-forever park (Sleeping set, SleepRealTime clear,
	//  GetSceneTime, SetSleepUntil(-1)); pop result -1 pops the
	//  callstack, 1 returns. No AdjustStackSize on state 0 and no
	//  stack-size decrement on the pop paths (Lever_Root
	//  Handler_728D10 shape).
	//  Purpose: true when the pointer is a node currently in the
	//  asset manager's node lists. Guards Node-valued slot reads:
	//  template nodes hit by init_cache's start walk still carry
	//  serialized ids/small ints in Node slots (observed 0x10)
	//  where native holds resolved pointers; master_mission_ctrl
	//  IsRegisteredNode precedent.
	static bool IsRegisteredNode(Node* node)
	{
		if (!node || !g_AssetManager)
			return false;
		for (int b = 0; b < 6; ++b)
			for (Entity* e : g_AssetManager->m_NodesList[b])
				if ((Node*)e == node)
					return true;
		return false;
	}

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

	//  Purpose: park thread handler @0x4A0CA0 (field_60; thread
	//  handler for methods 0x13A/0x13B; objdump): parks the bird
	//  movement thread until woken. Body in ParkHandler above.
	static void Handler_4A0CA0(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: park thread handler @0x4A0D70 (thread handler for
	//  method 0x11E; objdump): identical park shape to @4A0CA0,
	//  kept as its own procedure because registrations and the
	//  @4A5850 transition pair reference it by address.
	static void Handler_4A0D70(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: park thread handler @0x4A0DE0 (thread handler for
	//  method 0x3E9; objdump): identical park shape to @4A0CA0;
	//  also the transition target paired with the main handler by
	//  State_4A5820 and by the main handler's slot-3 exit.
	static void Handler_4A0DE0(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: re-journal a vec3 parameter block (native
	//  load/_86B4B0/store-back pattern in the scalar-setter states
	//  and in the main handler's params+0x10 clamp): loads the
	//  three words at params+baseOffset, calls _86B4B0(journalId)
	//  on the node, and stores the same words back unchanged, so
	//  only the journal side effect is observable.
	static void JournalVec3(Node* node, uint32_t* parameters, int baseOffset, int journalId)
	{
		uint32_t v[3] = {parameters[baseOffset / sizeof(uint32_t)],
		                 parameters[(baseOffset + 4) / sizeof(uint32_t)],
		                 parameters[(baseOffset + 8) / sizeof(uint32_t)]};
		node->_86B4B0((uint32_t)journalId);
		parameters[baseOffset / sizeof(uint32_t)] = v[0];
		parameters[(baseOffset + 4) / sizeof(uint32_t)] = v[1];
		parameters[(baseOffset + 8) / sizeof(uint32_t)] = v[2];
	}

	//  Purpose: copy the vec4 at node+0x70 (native @0x496C60, thiscall
	//  (src, out4), ret 4). bird_aictrl's Helper_496C60 owns the same
	//  body but that header is included after this one in
	//  ScriptDatabase.cpp, so the read is repeated here.
	static void CopyVec4At70(Node* src, float* out4)
	{
		if (!src)
		{
			out4[0] = out4[1] = out4[2] = out4[3] = 0.0f;
			return;
		}
		const float* words = reinterpret_cast<const float*>((const char*)src + 0x70);
		for (int i = 0; i < 4; ++i)
			out4[i] = words[i];
	}

	//  Purpose: copy the vec4 at node+0x50 (native @0x91CC90, thiscall
	//  (src, out4), ret 4; identical-code-folded with
	//  CollisionProbe::GetResolvedPos and friends). Used as the
	//  "resolved" position of a node.
	static void CopyVec4At50(Node* src, float* out4)
	{
		if (!src)
		{
			out4[0] = out4[1] = out4[2] = out4[3] = 0.0f;
			return;
		}
		const float* words = reinterpret_cast<const float*>((const char*)src + 0x50);
		for (int i = 0; i < 4; ++i)
			out4[i] = words[i];
	}

	//  Purpose: target-search helpers @0x4A0E50 (mode 0), @0x4A1F80
	//  (mode 1) and @0x4A2AA0 (mode 2), called by the main handler
	//  with CurrentScriptNode set to this node and an out word;
	//  natively each computes a float result into *outWord. These
	//  bodies live in the bird_aictrl address range
	//  (0x4A0E50-0x4A3600, shared interleaved tails). Callers
	//  zero-initialize the out word.
	//
	//  4A0E50 and 4A2AA0 remain documented no-op stubs (Lever_Root
	//  VmCall precedent): their bodies are long interleaved x87/SSE
	//  steering blocks whose buffer words could not be verified
	//  exactly against the native code from the available evidence.
	static void Helper_4A0E50(ScriptThread*, int*)
	{
	}

	//  Purpose: mode-1 target search @0x4A1F80 (REA/Ghidra
	//  pseudocode cross-checked with objdump). Bird steering step:
	//  - lazily TriggerScript(0x44,0xAE,null) on the params+0x34 node
	//    once (params+0x4C latch), journal 0xC;
	//  - target point = old snapshot (params+0x3C..0x44) +
	//    world(params dir * 1.4) + params+0x10..0x18 * 1.4, minus
	//    0.7 on Y ([0x9B3B98]); a second convert of dir*0.3 is called
	//    but its result is discarded (native does the same);
	//  - if that point equals the old snapshot, nudge Y by -0.1
	//    ([0x9B38F4]);
	//  - probe the params+0x34 node with TriggerScript(0x47,0xB1,
	//    {x, -1, oldX, oldY, oldZ, x, y, z}); word 0 is the result;
	//  - result 0 -> *outWord = 0. Otherwise journal 0xB, params+0x48
	//    = 0.2f and read property 0x119 of the probe node:
	//    - 0.4f <= value ([0x9B74F0]): compute dot(up vec
	//      (@0x487F10 on tBuiltin), vec4@0x70 of the node). For
	//      dot >= 0.5f ([0x9B37C8]) add the resolved vec4@0x50 plus
	//      up*0.24 ([0x9BE220]) as property 4 and trigger 0x69B;
	//      otherwise add resolved@0x50 as prop 4, vec4@0x70 as prop
	//      5 and prop 0x119 as prop 6 and trigger 0x69A (all on the
	//      params+0x38 node).
	//    - value < 0.4f: when the node at params+0x34 field +0x80
	//      does not carry property CommonScriptNode params+0xAC,
	//      rotate the parent by pi ([0x9BE258] @0x88E5E0 ->
	//      RotateLocalY), journal 0xB, params+0x48 = 0.2f, add
	//      vec4@0x70 as prop 5 and prop 0x119 as prop 6, trigger
	//      0x699.
	//  Ends with *outWord = 0 (when the callstack gate is clear).
	static void Helper_4A1F80(ScriptThread* thread, int* outWord)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto f2w = [](float f) -> int { return *(int*)&f; };
		auto w2f = [](int w) -> float { return *(float*)&w; };

		Node* target = (Node*)(uintptr_t)parameters[0x34 / sizeof(uint32_t)];
		if (!IsRegisteredNode(target))
			target = nullptr;
		Node* flight = (Node*)(uintptr_t)parameters[0x38 / sizeof(uint32_t)];
		if (!IsRegisteredNode(flight))
			flight = nullptr;

		if (parameters[0x4c / sizeof(uint32_t)] == 0)
		{
			if (target)
				target->TriggerScript(0x44, 0xae, nullptr);
			if (thread->HasCallStackRef())
				return;
		}
		node->_86B4B0(0xc);
		parameters[0x4c / sizeof(uint32_t)] = 1;

		const float oldX = paramF(0x3c);
		const float oldY = paramF(0x40);
		const float oldZ = paramF(0x44);

		int conv[6] = {0, 0, 0,
		               f2w(paramF(0x04) * 1.4f),
		               f2w(paramF(0x08) * 1.4f),
		               f2w(paramF(0x0c) * 1.4f)};
		node->ConvertDirectionToWorldSpace(conv);

		float targetX = paramF(0x10) * 1.4f + w2f(conv[0]) + oldX;
		float targetY = paramF(0x14) * 1.4f + w2f(conv[1]) + oldY - 0.7f;
		float targetZ = paramF(0x18) * 1.4f + w2f(conv[2]) + oldZ;

		//  Second conversion: the native result is overwritten by the
		//  old-position snapshot right after the call (dead in native too).
		conv[3] = f2w(paramF(0x04) * 0.3f);
		conv[4] = f2w(paramF(0x08) * 0.3f);
		conv[5] = f2w(paramF(0x0c) * 0.3f);
		node->ConvertDirectionToWorldSpace(conv);

		if (targetX == oldX && targetY == oldY && targetZ == oldZ)
		{
			targetY = oldY - 0.1f;
			targetX = oldX;
			targetZ = oldZ;
		}

		int probe[8] = {f2w(targetX), -1, f2w(oldX), f2w(oldY), f2w(oldZ),
		                f2w(targetX), f2w(targetY), f2w(targetZ)};
		if (target)
			target->TriggerScript(0x47, 0xb1, (const uint8_t*)probe);

		if (probe[0] != 0)
		{
			node->_86B4B0(0xb);
			paramF(0x48) = 0.2f;
			float value = 0.0f;
			if (target)
				target->GetScriptEntityPropertyValue(0x119, (uint8_t*)&value);

			if (0.4f <= value)
			{
				float at70[4] = {0.0f, 0.0f, 0.0f, 0.0f};
				CopyVec4At70(target, at70);
				Vector4f up(0.0f, 0.0f, 0.0f, 0.0f);
				if (tBuiltin)
					tBuiltin->GetUpVector(up);
				const float* u = (const float*)&up;
				const float dot = u[0] * at70[0] + u[1] * at70[1] + u[2] * at70[2];

				float resolved[4] = {0.0f, 0.0f, 0.0f, 0.0f};
				CopyVec4At50(target, resolved);
				if (0.5f <= dot)
				{
					float sum[4] = {resolved[0] + u[0] * 0.24f,
					                resolved[1] + u[1] * 0.24f,
					                resolved[2] + u[2] * 0.24f,
					                u[3]};
					if (flight)
						flight->AddScriptProperty(4, (const uint32_t*)sum);
					if (flight)
						flight->TriggerGlobalScript(0x69b, nullptr);
				}
				else
				{
					if (flight)
						flight->AddScriptProperty(4, (const uint32_t*)resolved);
					float at70b[4] = {0.0f, 0.0f, 0.0f, 0.0f};
					CopyVec4At70(target, at70b);
					if (flight)
						flight->AddScriptProperty(5, (const uint32_t*)at70b);
					float value2 = 0.0f;
					if (target)
						target->GetScriptEntityPropertyValue(0x119, (uint8_t*)&value2);
					if (flight)
						flight->AddScriptProperty(6, (const uint32_t*)&value2);
					if (flight)
						flight->TriggerGlobalScript(0x69a, nullptr);
				}
				if (thread->HasCallStackRef())
					return;
			}
			else
			{
				Node* sub = target ? *(Node**)((char*)target + 0x80) : nullptr;
				int args[2] = {0, 0};
				if (CommonScriptNode && CommonScriptNode->m_Parameters)
					args[1] = (int)CommonScriptNode->m_Parameters[0xac / sizeof(uint32_t)];
				if (sub)
					sub->HasPropertyId(args);
				if (args[0] == 0)
				{
					if (node->m_Parent)
					{
						float pi = 3.1415927f;
						node->m_Parent->RotateY(&pi);
					}
					if (!thread->HasCallStackRef())
					{
						node->_86B4B0(0xb);
						paramF(0x48) = 0.2f;
						float at70[4] = {0.0f, 0.0f, 0.0f, 0.0f};
						CopyVec4At70(target, at70);
						if (flight)
							flight->AddScriptProperty(5, (const uint32_t*)at70);
						float value2 = 0.0f;
						if (target)
							target->GetScriptEntityPropertyValue(0x119, (uint8_t*)&value2);
						if (flight)
							flight->AddScriptProperty(6, (const uint32_t*)&value2);
						if (flight)
							flight->TriggerGlobalScript(0x699, nullptr);
						if (thread->HasCallStackRef())
							return;
					}
				}
			}
		}
		*outWord = 0;
	}

	static void Helper_4A2AA0(ScriptThread*, int*)
	{
	}

	//  Purpose: paired state for method 0x11E (@0x4A5850, objdump):
	//  StoreMethodInformation(@48CDF0: field_4=-1) pairing
	//  @4A0D70 (park) -> @4A45E0 (main) on CurrentScriptNode with
	//  script GlobalScriptsArray[233] ([0xA3BB48]); ends with
	//  DecreaseStateMessageCount.
	static void State_4A5850(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_4A0D70, -1, &Handler_4A45E0,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[233]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x3E9 (@0x4A5820, objdump):
	//  StoreMethodInformation(@48CDF0: field_4=-1) pairing
	//  @4A0DE0 (park) -> @4A45E0 (main) on CurrentScriptNode with
	//  script GlobalScriptsArray[233]; ends with
	//  DecreaseStateMessageCount.
	static void State_4A5820(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_4A0DE0, -1, &Handler_4A45E0,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[233]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x4A45B0, objdump):
	//  script initialization transition --
	//  StoreMethodInformation(@48CE10: field_4=0) pairing
	//  @4A0CA0 (park) -> @4A0D70 (park) on CurrentScriptNode with
	//  script GlobalScriptsArray[233]; ends with
	//  DecreaseStateMessageCount.
	static void State_4A45B0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_4A0CA0, 0, &Handler_4A0D70,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[233]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x4A0D10, objdump):
	//  resolves this node's targets from the parent (bird_root)
	//  node: reads parent property 0x9E2 into params+0x34
	//  (journaled _86B4B0(8) before the store) and parent
	//  property 0x372 into params+0x38 (journaled _86B4B0(9));
	//  ends with DecreaseStateMessageCount. (Parent null guard is
	//  port-side; native dereferences [node+0x40] directly.)
	static void State_4A0D10(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* parent = node->m_Parent;

		int value = 0;
		if (parent)
			parent->GetScriptEntityPropertyValue(0x9e2, (uint8_t*)&value);
		node->_86B4B0(8);
		parameters[0x34 / sizeof(uint32_t)] = (uint32_t)value;

		value = 0;
		if (parent)
			parent->GetScriptEntityPropertyValue(0x372, (uint8_t*)&value);
		node->_86B4B0(9);
		parameters[0x38 / sizeof(uint32_t)] = (uint32_t)value;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: main thread handler @0x4A45E0 (thread handler for
	//  methods 0x90/0x93/0x677/0x69C-0x69F/0x6A0-0x6A3; objdump,
	//  jump table @0x4A5498, states 0-20): per-tick bird movement
	//  driving the parent (bird_root) node. State 0
	//  AdjustStackSize(4), seeds the params+0x34 target node
	//  (property 0xF3 = 5.0f via CallPropertySetter, raw +0xF0
	//  cleared, raw +0xE8 copied from CommonScriptNode
	//  params+0xBC), TriggerScript(0x3A,0x3A,{parent}) on it,
	//  slot0 = tBuiltin Rand_number, and snapshots its world
	//  position into params+0x3C. States 1-4 are the pop(1..4)
	//  gates interleaved with that setup; states 15/16 gate
	//  pop(0x10) then SetScriptPriority(1) + params+0x48 = 0.2f,
	//  states 17/18 gate pop(0x12), states 19/20 gate pop(0x14),
	//  all re-entering the tick body. Tick body: slot1 =
	//  Scene::TimePassed (0.2f when mode params+0x30 is 0 and the
	//  params+0x04 direction vec is zero), slot1 += slot0;
	//  rotates the parent by params+0x20 (RotateLocalY),
	//  params+0x24 (RotateLocalX), params+0x28 (RotateLocalZ) and
	//  params+0x1C (RotateY), each scaled by slot1 and followed
	//  by gates 5-8; when slot0 > 1 normalizes the parent
	//  orientation and re-randomizes slot0. Slot2/slot3 are
	//  zeroed, params+0x48 += slot1, and past 0.2s (or past 0.07s
	//  in mode 0) the mode target-search helper runs (mode 0
	//  @4A0E50 / mode 1 @4A1F80 -> slot2 via gate 9/10, mode 2
	//  @4A2AA0 -> slot3 via gate 11), the target world position
	//  is re-snapshotted to params+0x3C (gate 12), and when
	//  slot2 is 0 the parent is positioned: from params+0x50
	//  directly when nonzero, else parent pos + the
	//  world-converted params+0x04 vec + params+0x10 vec, both
	//  scaled by slot1 (gate 13). A nonzero slot3 transitions
	//  pairing @4A45E0 -> @4A0DE0 (gate 14). Modes 1/2 clamp
	//  params+0x14 -= slot1*6.0, floored at -30.0. Epilogue:
	//  mode 0 with a zero params+0x04 vec sets
	//  SetScriptPriority(2), state 15 and SetSleepTime(0.2f);
	//  otherwise state 17 (mode 0 moving) or 19 (modes 1/2) plus
	//  the frame-wait tail. Pop exits decrement the stack by 4.
	//  (Null guards on parent/target/tBuiltin/CommonScriptNode
	//  are port-side; native dereferences them directly. The
	//  raw +0xE8/+0xF0 writes on the params+0x34 node are native
	//  field offsets on that node, character_sentry_ai precedent.)
	static void Handler_4A45E0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto targetNode = [&]() -> Node*
		{
			Node* target = (Node*)(uintptr_t)parameters[0x34 / sizeof(uint32_t)];
			return IsRegisteredNode(target) ? target : nullptr;
		};
		auto f2w = [](float f) -> int { return *(int*)&f; };
		auto w2f = [](int w) -> float { return *(float*)&w; };

		int helperBuf = 0;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(4);
			float fiveVal = 5.0f;
			Node* target = targetNode();
			if (target)
			{
				target->CallPropertySetter(0xf3, &fiveVal);
				*reinterpret_cast<float*>((char*)target + 0xf0) = 0.0f;
			}
			goto GATE1;
		}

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
			goto GATE7;

		case 8:
			goto GATE8;

		case 9:
			goto GATE9;

		case 10:
			goto GATE10;

		case 11:
			goto GATE11;

		case 12:
			goto GATE12;

		case 13:
			goto GATE13;

		case 14:
			goto GATE14;

		case 15:
		case 16:
			goto GATE16;

		case 17:
		case 18:
			goto GATE18;

		case 19:
		case 20:
			goto GATE20;

		default:
			goto POP_EXIT;
		}

	GATE1:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		if (CommonScriptNode && CommonScriptNode->m_Parameters)
		{
			if (Node* target = targetNode())
			{
				*reinterpret_cast<uint32_t*>((char*)target + 0xe8) =
					CommonScriptNode->m_Parameters[0xbc / sizeof(uint32_t)];
			}
		}

	GATE2:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			int buf[1] = {(int)(uintptr_t)node->m_Parent};
			if (Node* target = targetNode())
				target->TriggerScript(0x3a, 0x3a, (const uint8_t*)buf);
		}

	GATE3:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->_86B4B0(0xb);
		paramF(0x48) = 0.0f;
		{
			float randVal = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randVal);
			slotF(0) = randVal;
		}
		{
			Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* target = targetNode())
				target->GetWorldPos(worldPos);
			node->_86B4B0(0xa);
			const float* wf = (const float*)&worldPos;
			paramF(0x3c) = wf[0];
			paramF(0x40) = wf[1];
			paramF(0x44) = wf[2];
		}

	GATE4:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto MAIN_BODY;

	GATE16:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x10);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		node->SetScriptPriority(1);
		node->_86B4B0(0xb);
		paramF(0x48) = 0.2f;
		goto MAIN_BODY;

	GATE18:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x12);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto MAIN_BODY;

	GATE20:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(0x14);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	MAIN_BODY:
		slotF(1) = Scene::TimePassed;
		node->_86B4B0(0xd);
		paramF(0x50) = 0.0f;
		paramF(0x54) = 0.0f;
		paramF(0x58) = 0.0f;
		if ((int)parameters[0x30 / sizeof(uint32_t)] == 0)
		{
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			const float* zf = (const float*)&zeroVec;
			if (paramF(0x04) == zf[0] && paramF(0x08) == zf[1] &&
			    paramF(0x0c) == zf[2])
				slotF(1) = 0.2f;
		}
		slotF(1) += slotF(0);

		if (paramF(0x20) == 0.0f)
			goto PARAM_24;
		{
			const float value = paramF(0x20) * slotF(1);
			if (node->m_Parent)
				node->m_Parent->RotateLocalY(value);
		}

	GATE5:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	PARAM_24:
		if (paramF(0x24) == 0.0f)
			goto PARAM_28;
		{
			const float value = slotF(1) * paramF(0x24);
			if (node->m_Parent)
				node->m_Parent->RotateLocalX(value);
		}

	GATE6:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(6);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	PARAM_28:
		if (paramF(0x28) == 0.0f)
			goto PARAM_1C;
		{
			const float value = slotF(1) * paramF(0x28);
			if (node->m_Parent)
				node->m_Parent->RotateLocalZ(value);
		}

	GATE7:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(7);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	PARAM_1C:
		if (paramF(0x1c) == 0.0f)
			goto SLOT0_CHECK;
		{
			float value = slotF(1) * paramF(0x1c);
			if (node->m_Parent)
				node->m_Parent->RotateY(&value);
		}

	GATE8:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(8);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	SLOT0_CHECK:
		if (slotF(0) > 1.0f)
		{
			if (node->m_Parent)
			{
				Orientation orient;
				node->m_Parent->GetOrient(orient);
				float* of = (float*)&orient;
				const float o0 = of[0], o1 = of[1], o2 = of[2], o3 = of[3];
				const float inv = 1.0f / sqrtf(o0 * o0 + o2 * o2 + o1 * o1 + o3 * o3);
				of[0] = o0 * inv;
				of[1] = o1 * inv;
				of[2] = o2 * inv;
				of[3] = o3 * inv;
				node->m_Parent->SetOrient(orient);
			}
			float randVal = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randVal);
			slotF(0) = randVal;
		}

		slotF(2) = 0.0f;
		slotF(3) = 0.0f;
		node->_86B4B0(0xb);
		{
			const float elapsed = slotF(1) + paramF(0x48);
			paramF(0x48) = elapsed;
			if (elapsed > 0.2f)
				goto RESET_TIMER;
			if ((int)parameters[0x30 / sizeof(uint32_t)] != 0)
				goto SLOT2_CHECK;
			if (elapsed <= 0.07f)
				goto SLOT2_CHECK;
		}

	RESET_TIMER:
		node->_86B4B0(0xb);
		paramF(0x48) = 0.0f;
		{
			const int mode = (int)parameters[0x30 / sizeof(uint32_t)];
			if (mode == 2)
			{
				ScriptThread::CurrentScriptNode = node;
				helperBuf = 0;
				Helper_4A2AA0(thread, &helperBuf);
				slotF(3) = *(float*)&helperBuf;
				goto GATE11;
			}
			if (mode == 1)
			{
				ScriptThread::CurrentScriptNode = node;
				helperBuf = 0;
				Helper_4A1F80(thread, &helperBuf);
				slotF(2) = *(float*)&helperBuf;
				goto GATE10;
			}
			if (mode != 0)
				goto WORLD_POS;
			ScriptThread::CurrentScriptNode = node;
			helperBuf = 0;
			Helper_4A0E50(thread, &helperBuf);
			slotF(2) = *(float*)&helperBuf;
		}

	GATE9:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(9);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto WORLD_POS;

	GATE10:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(0xa);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto WORLD_POS;

	GATE11:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(0xb);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	WORLD_POS:
		{
			Vector4f worldPos(0.0f, 0.0f, 0.0f, 0.0f);
			if (Node* target = targetNode())
				target->GetWorldPos(worldPos);
			node->_86B4B0(0xa);
			const float* wf = (const float*)&worldPos;
			paramF(0x3c) = wf[0];
			paramF(0x40) = wf[1];
			paramF(0x44) = wf[2];
		}

	GATE12:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(0xc);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	SLOT2_CHECK:
		if (slotF(2) != 0.0f)
			goto SLOT3_CHECK;
		{
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			const float* zf = (const float*)&zeroVec;
			if (paramF(0x50) != zf[0] || paramF(0x54) != zf[1] ||
			    paramF(0x58) != zf[2])
			{
				if (node->m_Parent)
				{
					Vector4f pos(paramF(0x50), paramF(0x54), paramF(0x58), 0.0f);
					node->m_Parent->SetPos(pos);
				}
				goto SLOT3_CHECK;
			}
			if (node->m_Parent)
			{
				Vector4f parentPos;
				node->m_Parent->GetPos(parentPos);
				const float* pf = (const float*)&parentPos;
				int convBuf[6] = {0, 0, 0,
				                  f2w(paramF(0x04) * slotF(1)),
				                  f2w(paramF(0x08) * slotF(1)),
				                  f2w(paramF(0x0c) * slotF(1))};
				node->ConvertDirectionToWorldSpace(convBuf);
				const float c0 = w2f(convBuf[0]);
				const float c1 = w2f(convBuf[1]);
				const float c2 = w2f(convBuf[2]);
				Vector4f finalPos((pf[0] + c0) + paramF(0x10) * slotF(1),
				                  (pf[1] + c1) + paramF(0x14) * slotF(1),
				                  (pf[2] + c2) + paramF(0x18) * slotF(1), 0.0f);
				node->m_Parent->SetPos(finalPos);
			}
		}

	GATE13:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(0xd);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	SLOT3_CHECK:
		if (slotF(3) != 0.0f)
		{
			thread->StoreMethodInformation(&Handler_4A45E0, -1, &Handler_4A0DE0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[233]);
			goto GATE14;
		}
		goto CLAMP_MODE;

	GATE14:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(0xe);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	CLAMP_MODE:
		{
			const int mode = (int)parameters[0x30 / sizeof(uint32_t)];
			if (0 < mode && mode < 3)
			{
				paramF(0x14) = paramF(0x14) - slotF(1) * 6.0f;
				JournalVec3(node, parameters, 0x10, 1);
				if (paramF(0x14) < -30.0f)
				{
					paramF(0x14) = -30.0f;
					JournalVec3(node, parameters, 0x10, 1);
				}
			}
		}
		if ((int)parameters[0x30 / sizeof(uint32_t)] != 0)
			goto EPILOGUE_19;
		{
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			const float* zf = (const float*)&zeroVec;
			if (paramF(0x04) != zf[0] || paramF(0x08) != zf[1] ||
			    paramF(0x0c) != zf[2])
				goto EPILOGUE_17;
			node->SetScriptPriority(2);
			thread->GetCurrentStackElement()->m_Current = 15;
			thread->SetSleepTime(0.2f, false);
			return;
		}

	EPILOGUE_19:
		thread->GetCurrentStackElement()->m_Current = 19;
		goto FRAME_WAIT;

	EPILOGUE_17:
		thread->GetCurrentStackElement()->m_Current = 17;

	FRAME_WAIT:
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x677 (@0x4A54F0, objdump):
	//  stores args[0] into params+0x0C, then re-journals the vec3
	//  at params+0x04 under _86B4B0(0) (read-back, values
	//  unchanged); ends with DecreaseStateMessageCount.
	static void State_4A54F0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		parameters[0x0c / sizeof(uint32_t)] = (uint32_t)(*(const int*)args);
		JournalVec3(node, parameters, 0x04, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x69C (@0x4A5530, objdump):
	//  stores args[0] into params+0x08, then re-journals the vec3
	//  at params+0x04 under _86B4B0(0); ends with
	//  DecreaseStateMessageCount.
	static void State_4A5530(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		parameters[0x08 / sizeof(uint32_t)] = (uint32_t)(*(const int*)args);
		JournalVec3(node, parameters, 0x04, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x69D (@0x4A5570, objdump):
	//  stores -args[0] (float) into params+0x14, then re-journals
	//  the vec3 at params+0x10 under _86B4B0(1); ends with
	//  DecreaseStateMessageCount.
	static void State_4A5570(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		*(float*)&parameters[0x14 / sizeof(uint32_t)] = -(*(const float*)args);
		JournalVec3(node, parameters, 0x10, 1);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x69E (@0x4A55C0, objdump):
	//  stores args[0] into params+0x10, then re-journals the vec3
	//  at params+0x10 under _86B4B0(1); ends with
	//  DecreaseStateMessageCount.
	static void State_4A55C0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		parameters[0x10 / sizeof(uint32_t)] = (uint32_t)(*(const int*)args);
		JournalVec3(node, parameters, 0x10, 1);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x69F (@0x4A5600, objdump):
	//  stores args[0] into params+0x18, then re-journals the vec3
	//  at params+0x10 under _86B4B0(1); ends with
	//  DecreaseStateMessageCount.
	static void State_4A5600(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		parameters[0x18 / sizeof(uint32_t)] = (uint32_t)(*(const int*)args);
		JournalVec3(node, parameters, 0x10, 1);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x93 (@0x4A5640, objdump):
	//  zeroes both movement vec3s -- _86B4B0(0) + params+0x04 ==
	//  the zero vector ([0x9B7084..8C]), then _86B4B0(1) +
	//  params+0x10 == zero; ends with DecreaseStateMessageCount.
	static void State_4A5640(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(0);
		parameters[0x04 / sizeof(uint32_t)] = 0;
		parameters[0x08 / sizeof(uint32_t)] = 0;
		parameters[0x0c / sizeof(uint32_t)] = 0;

		node->_86B4B0(1);
		parameters[0x10 / sizeof(uint32_t)] = 0;
		parameters[0x14 / sizeof(uint32_t)] = 0;
		parameters[0x18 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x90 (@0x4A5700, objdump):
	//  _86B4B0(3), then params+0x20 = args[0] (parent RotateLocalY
	//  rate); ends with DecreaseStateMessageCount.
	static void State_4A5700(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(3);
		node->m_Parameters[0x20 / sizeof(uint32_t)] = (uint32_t)(*(const int*)args);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x6A0 (@0x4A5730, objdump):
	//  _86B4B0(4), then params+0x24 = args[0] (parent
	//  RotateLocalX rate); ends with DecreaseStateMessageCount.
	static void State_4A5730(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(4);
		node->m_Parameters[0x24 / sizeof(uint32_t)] = (uint32_t)(*(const int*)args);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x6A1 (@0x4A5760, objdump):
	//  _86B4B0(5), then params+0x28 = args[0] (parent
	//  RotateLocalZ rate); ends with DecreaseStateMessageCount.
	static void State_4A5760(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(5);
		node->m_Parameters[0x28 / sizeof(uint32_t)] = (uint32_t)(*(const int*)args);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x6A2 (@0x4A5790, objdump):
	//  zeroes all four rotation rates, each journaled before its
	//  store -- _86B4B0(3)/params+0x20, _86B4B0(4)/params+0x24,
	//  _86B4B0(5)/params+0x28, _86B4B0(2)/params+0x1C; ends with
	//  DecreaseStateMessageCount.
	static void State_4A5790(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(3);
		parameters[0x20 / sizeof(uint32_t)] = 0;
		node->_86B4B0(4);
		parameters[0x24 / sizeof(uint32_t)] = 0;
		node->_86B4B0(5);
		parameters[0x28 / sizeof(uint32_t)] = 0;
		node->_86B4B0(2);
		parameters[0x1c / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x6A3 (@0x4A57F0, objdump):
	//  _86B4B0(2), then params+0x1C = args[0] (parent RotateY
	//  rate); ends with DecreaseStateMessageCount.
	static void State_4A57F0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(2);
		node->m_Parameters[0x1c / sizeof(uint32_t)] = (uint32_t)(*(const int*)args);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("bird_movectrl", "Node", false, true);
		
		inst->AddMember(0xd4d, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x174f, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x1750, (char*)"0.000000", 0);
		inst->AddMember(0xd4f, (char*)"0.000000", 0);
		inst->AddMember(0x1751, (char*)"0.000000", 0);
		inst->AddMember(0x1752, (char*)"0.000000", 0);
		inst->AddMember(0x1753, (char*)"0.000000", 0);
		inst->AddMember(0x174d, (char*)"0", 0);
		inst->AddMember(0x1754, nullptr, 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x986, nullptr, 0);
		inst->AddMember(0x1755, nullptr, 0);
		inst->AddMember(0x75c, nullptr, 0);
		inst->AddMember(0x1756, nullptr, 0);
		//  *(inst+0x60) = FUN_004A0CA0 (@0x4A589B Create, observed).
		inst->SetField60(&Handler_4A0CA0);

		//  Method registrations in @0x4A589B (observed; AddMethod @48A690):
		//  0x90 (@4A45E0/@4A5700), 0x93 (@4A45E0/@4A5640),
		//  0x11E (@4A0D70/@4A5850), 0x13A (@4A0CA0/@4A45B0),
		//  0x13B (@4A0CA0/@4A0D10), 0x3E9 (@4A0DE0/@4A5820),
		//  0x677 (@4A45E0/@4A54F0), 0x69C (@4A45E0/@4A5530),
		//  0x69D (@4A45E0/@4A5570), 0x69E (@4A45E0/@4A55C0),
		//  0x69F (@4A45E0/@4A5600), 0x6A0 (@4A45E0/@4A5730),
		//  0x6A1 (@4A45E0/@4A5760), 0x6A2 (@4A45E0/@4A5790),
		//  0x6A3 (@4A45E0/@4A57F0).
		//  All 15 method registrations are ported here.
		inst->AddMethod(0x90, &Handler_4A45E0, &State_4A5700);
		inst->AddMethod(0x93, &Handler_4A45E0, &State_4A5640);
		inst->AddMethod(0x11e, &Handler_4A0D70, &State_4A5850);
		inst->AddMethod(0x13a, &Handler_4A0CA0, &State_4A45B0);
		inst->AddMethod(0x13b, &Handler_4A0CA0, &State_4A0D10);
		inst->AddMethod(0x3e9, &Handler_4A0DE0, &State_4A5820);
		inst->AddMethod(0x677, &Handler_4A45E0, &State_4A54F0);
		inst->AddMethod(0x69c, &Handler_4A45E0, &State_4A5530);
		inst->AddMethod(0x69d, &Handler_4A45E0, &State_4A5570);
		inst->AddMethod(0x69e, &Handler_4A45E0, &State_4A55C0);
		inst->AddMethod(0x69f, &Handler_4A45E0, &State_4A5600);
		inst->AddMethod(0x6a0, &Handler_4A45E0, &State_4A5730);
		inst->AddMethod(0x6a1, &Handler_4A45E0, &State_4A5760);
		inst->AddMethod(0x6a2, &Handler_4A45E0, &State_4A5790);
		inst->AddMethod(0x6a3, &Handler_4A45E0, &State_4A57F0);

		//  Local registrations in @0x4A589B (observed): (@4A0CA0, null),
		//  (@4A0D70, null), (@4A45E0, tNUMBER [0xA3CEC0]) x2,
		//  (@4A45E0, tTRUTH [0xA3CEC4]) x2, (@4A0DE0, null).
		inst->AddLocal(&Handler_4A0CA0, nullptr);
		inst->AddLocal(&Handler_4A0D70, nullptr);
		inst->AddLocal(&Handler_4A45E0, tNUMBER);
		inst->AddLocal(&Handler_4A45E0, tNUMBER);
		inst->AddLocal(&Handler_4A45E0, tTRUTH);
		inst->AddLocal(&Handler_4A45E0, tTRUTH);
		inst->AddLocal(&Handler_4A0DE0, nullptr);
		
		inst->CalculateSize();
		
		return inst;
	};
};

bird_movectrl::Create();