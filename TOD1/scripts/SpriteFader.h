class SpriteFader : public Scriptbaked
{
public:
	//  Purpose: park thread handler @0x7A9F70 (field_60 and the
	//  method handlers): state 0 parks, states 1/2 gate pop(2), -1
	//  pops without a stack-size decrement, state 1 returns; default
	//  pops. Park epilogue writes state 1, Sleeping set, deadline -1.
	static void Handler_7A9F70(ScriptThread* thread)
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

	//  Purpose: fade-in initialization helper @0x7A9FE0 called by state
	//  0x13A (objdump; it consumes no arguments -- the thread pushed by
	//  @0x7AA060 is ignored): node = CurrentScriptNode (@0xA3B75C),
	//  params = node+0x18. Samples the sprite's current opacity
	//  (Sprite::GetOpacity @0x664C50, byte +0x98) into params+0x34 after
	//  journalling _86B4B0(8), copies the first child (node+0x44) into
	//  params+0x20 after _86B4B0(3), zeroes that child's property 0x28
	//  (CallPropertySetter @0x86A6C0) when it exists, and finally
	//  restores full opacity (Sprite::SetOpacity(1.0f) @0x8F3FA0).
	static void Helper_7A9FE0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;
		const float opacity = ((Sprite*)node)->GetOpacity();
		node->_86B4B0(8);
		*reinterpret_cast<float*>(&params[0x34 / sizeof(uint32_t)]) = opacity;
		Node* child = node->m_FirstChild;
		node->_86B4B0(3);
		params[0x20 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)child;
		if (child)
		{
			const float zero = 0.0f;
			child->CallPropertySetter(0x28, &zero);
		}
		((Sprite*)node)->SetOpacity(1.0f);
	}

	//  Purpose: paired state for method 0x13A (@0x7AA060, objdump):
	//  runs Helper_7A9FE0 with a null buffer, then
	//  DecreaseStateMessageCount.
	static void State_7AA060(ScriptThread* thread, void*)
	{
		Helper_7A9FE0(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x7AA860, objdump):
	//  installs Handler_7A9F70 -> Local_7AA080 (@0x48CE10, field_4=0)
	//  with the current node and GlobalScriptsArray[304]
	//  (GetGlobalScriptById(203)); ends with
	//  DecreaseStateMessageCount. Null-guarded port-side.
	static void State_7AA860(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_7A9F70, 0, &Local_7AA080,
		                               node, (Scriptbaked*)GlobalScriptsArray[304]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: script-local fade state machine @0x7AA080 (quaternion,
	//  number and number locals -- 6 stack slots; installed by state
	//  0x161). Native jump table @0x7AA83C has 7 states:
	//   0 -> init: AdjustStackSize(6), SetScriptPriority(2), locals
	//        0..3 = node orientation (@483680), slot4 = 0, then UPDATE.
	//   1 -> gate pop(1) (@48E8F0), then WORLDPOS.
	//   2 -> gate pop(2), then DOT.
	//   3/4 -> gate pop(4), then UPDATE.
	//   5/6 -> gate pop(6), then UPDATE.
	//   >6 -> decrement 6 slots and PopFromCallstack (@48E470).
	//  UPDATE: when GetLodDistance(@493F70) >= 50.0f ([0x9B3968]) set
	//  state 5 and SetSleepTime(0.2f, false), else convert the constant
	//  direction {0,0,0} (the {0,0,0,-1} quaternion at 0x9B7104) to
	//  world space (@88C9C0), journal _86B4B0(1) and store the result in
	//  params+0x10..0x18, then gate pop(1).
	//  WORLDPOS: direction from CacheScriptNode params+0x260 node's
	//  world pos (@88CA80) minus this node's world pos, normalized
	//  (native always takes the normalize branch: its PF test after
	//  ucomiss is always taken), stored in params+4..0xC after
	//  _86B4B0(0), then gate pop(2).
	//  DOT: _86B4B0(2); params+0x1C = dot(params+4, params+0x10). When
	//  dot < 0 (or params+0x30 == 0 as a word): journal _86B4B0(2),
	//  params+0x1C = |dot|, slot5 = clamp((|dot|-params+0x28)/
	//  (1-params+0x28)) or |dot| when params+0x28 <= 0, rescaled by
	//  (50-lod)/(50-params+0x2C) when params+0x2C > -1 and lod >
	//  params+0x2C, then SetOpacity(params+0x24 * slot5) and, when
	//  params+0x20 is a node, its CallPropertySetter(0x28,
	//  (1-slot5)*params+0x24). Otherwise, when params+0x30 == 1,
	//  SetOpacity(0). Tail: state = 3 and SetSleepTime(CommonScriptNode
	//  params+0x48, false).
	static void Local_7AA080(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* params = node ? node->m_Parameters : nullptr;
		if (!node || !params)
			return;

		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&params[byteOffset / sizeof(uint32_t)]);
		};
		//  Native pop gate @48E8F0: 1 = yield (return), -1 = release
		//  (pop exit), 0 = keep running this handler.
		auto gate = [&](int count) -> int
		{
			return thread->HasCallStackRef() ? thread->PopFromStackAndSetCurrent(count) : 0;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(6);
			node->SetScriptPriority(2);
			Orientation orient;
			node->GetOrient(orient);
			for (int i = 0; i < 4; ++i)
				thread->CurrentLocalSlot(i) = (int)reinterpret_cast<const uint32_t*>(&orient)[i];
			slotF(4) = 0.0f;
			goto UPDATE;
		}

		case 1:
		{
			const int result = gate(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
			goto WORLDPOS;
		}

		case 2:
		{
			const int result = gate(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
			goto DOT;
		}

		case 3:
		case 4:
		{
			const int result = gate(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
			goto UPDATE;
		}

		case 5:
		case 6:
		{
			const int result = gate(6);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
			goto UPDATE;
		}

		default:
			goto POP_EXIT;
		}

	UPDATE:
		if (50.0f <= node->GetLodDistance())
			goto FINISH5;
		{
			//  Native writes the {0,0,0,-1} quaternion at 0x9B7104 into the
			//  conversion's input half, so the direction converted is {0,0,0}.
			int conv[6] = {0, 0, 0, 0, 0, 0};
			node->ConvertDirectionToWorldSpace(conv);
			node->_86B4B0(1);
			params[0x10 / sizeof(uint32_t)] = (uint32_t)conv[0];
			params[0x14 / sizeof(uint32_t)] = (uint32_t)conv[1];
			params[0x18 / sizeof(uint32_t)] = (uint32_t)conv[2];
		}
		{
			const int result = gate(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	WORLDPOS:
		{
			Vector4f cachePos(0.0f, 0.0f, 0.0f, 0.0f);
			if (CacheScriptNode && CacheScriptNode->m_Parameters)
			{
				Node* target = (Node*)(uintptr_t)
					CacheScriptNode->m_Parameters[0x260 / sizeof(uint32_t)];
				if (target)
					target->GetWorldPos(cachePos);
			}
			Vector4f nodePos(0.0f, 0.0f, 0.0f, 0.0f);
			node->GetWorldPos(nodePos);
			const float dx = cachePos.x - nodePos.x;
			const float dy = cachePos.y - nodePos.y;
			const float dz = cachePos.z - nodePos.z;
			const float len2 = dx * dx + dy * dy + dz * dz;
			const float inv = 1.0f / sqrtf(len2);
			node->_86B4B0(0);
			paramF(0x04) = dx * inv;
			paramF(0x08) = dy * inv;
			paramF(0x0C) = dz * inv;
		}
		{
			const int result = gate(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	DOT:
		{
			node->_86B4B0(2);
			const float dot = paramF(0x04) * paramF(0x10) +
				paramF(0x08) * paramF(0x14) +
				paramF(0x0C) * paramF(0x18);
			paramF(0x1C) = dot;
			if (dot < 0.0f || params[0x30 / sizeof(uint32_t)] == 0)
			{
				node->_86B4B0(2);
				const float absDot = fabsf(dot);
				paramF(0x1C) = absDot;
				const float threshold = paramF(0x28);
				float factor = (threshold > 0.0f)
					? (absDot - threshold) / (1.0f - threshold)
					: absDot;
				if (factor < 0.0f)
					factor = 0.0f;
				slotF(5) = factor;
				const float lod = node->GetLodDistance();
				const float maxDistance = paramF(0x2C);
				if (maxDistance > -1.0f && lod > maxDistance)
					slotF(5) = (50.0f - lod) * slotF(5) / (50.0f - maxDistance);
				const float baseOpacity = paramF(0x24);
				((Sprite*)node)->SetOpacity(baseOpacity * slotF(5));
				Node* target = (Node*)(uintptr_t)params[0x20 / sizeof(uint32_t)];
				if (target)
				{
					const float value = (1.0f - slotF(5)) * baseOpacity;
					target->CallPropertySetter(0x28, &value);
				}
			}
			else if (dot >= 0.0f && params[0x30 / sizeof(uint32_t)] == 1)
			{
				//  Native re-tests dot >= 0 here (comiss dot, 0 / jb), which
				//  also skips the write for an unordered (NaN) dot.
				((Sprite*)node)->SetOpacity(0.0f);
			}
		}
		thread->GetCurrentStackElement()->m_Current = 3;
		{
			float sleepTime = 0.0f;
			if (CommonScriptNode && CommonScriptNode->m_Parameters)
				sleepTime = *(const float*)&CommonScriptNode->m_Parameters[0x48 / sizeof(uint32_t)];
			thread->SetSleepTime(sleepTime, false);
		}
		return;

	FINISH5:
		thread->GetCurrentStackElement()->m_Current = 5;
		thread->SetSleepTime(0.2f, false);
		return;

	POP_EXIT:
		for (int i = 0; i < 6; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("SpriteFader", "Sprite", false, true);

		//  *(inst+0x60) = FUN_007A9F70 (objdump @0x7AA8D8).
		inst->SetField60(&Handler_7A9F70);

		//  Member registrations in Create @0x7AA8DF..@0x7AA96B:
		//  0x116C/0x116D/0x116E/0x116F null, 0x612 "1.000000",
		//  0x1170 "0.000000", 0x613 "-1.000000", 0x614 "false",
		//  0x615 null.
		inst->AddMember(0x116c, nullptr, 0);
		inst->AddMember(0x116d, nullptr, 0);
		inst->AddMember(0x116e, nullptr, 0);
		inst->AddMember(0x116f, nullptr, 0);
		inst->AddMember(0x612, (char*)"1.000000", 0);
		inst->AddMember(0x1170, (char*)"0.000000", 0);
		inst->AddMember(0x613, (char*)"-1.000000", 0);
		inst->AddMember(0x614, (char*)"false", 0);
		inst->AddMember(0x615, nullptr, 0);

		//  Method registrations in Create: 0x13A
		//  (@7A9F70/@7AA060) and 0x161 (@7A9F70/@7AA860).
		inst->AddMethod(0x13a, &Handler_7A9F70, &State_7AA060);
		inst->AddMethod(0x161, &Handler_7A9F70, &State_7AA860);

		//  Local registrations in Create: (@7A9F70, null),
		//  (@7AA080, tQUATERNION), (@7AA080, tNUMBER),
		//  (@7AA080, tNUMBER).
		inst->AddLocal(&Handler_7A9F70, nullptr);
		inst->AddLocal(&Local_7AA080, tQUATERNION);
		inst->AddLocal(&Local_7AA080, tNUMBER);
		inst->AddLocal(&Local_7AA080, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

SpriteFader::Create();
