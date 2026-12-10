class Default_Shutter : public Scriptbaked
{
public:
	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (bird_root SendScript precedent).
	//  Used by State_665400 to notify the Cache params+0x29C node.
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: native 0x62E140 helper (@665427 call site; (thread,
	//  pair) cdecl, pair[0] = target slot): node = CurrentScriptNode
	//  (native sets it to CommonScriptNode @A3B590 before the call);
	//  bails when target == node params[0x84], node params[0x88] != 0,
	//  or target == 0; else target SetFlags((flags & 0xFFE) | 1)
	//  (sets the Disable bit 0). Mirrors bird_root Helper_62E140.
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

	//  Park thread handler @0x664C70 (field_60; thread handler for
	//  method 0x293): park variant with NO AdjustStackSize on
	//  state 0 and NO stack-size decrement on the pop/default
	//  paths; states 1/2 gate pop(2) @48E8F0, park epilogue
	//  otherwise (state=1, Sleeping set, scene-time sync,
	//  sleep-until -1). Identical shape to DoorRoot @680890.
	static void Handler_664C70(ScriptThread* thread)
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

	//  Purpose: slide this shutter sprite vertically toward its
	//  target height params+0x0C, fading opacity as it moves.
	//  Thread handler @0x664CE0 (method 0x292; jump table
	//  @6653EC = [state0 @664D13, states1/2 @664EC0, states3/4
	//  @665148]; locals slot0..2 are tNUMBER floats addressed as
	//  CurrentLocalSlot(i), native recomputes the slot pointer
	//  from thread stack + LocalOffset after AdjustStackSize(3)
	//  on state 0):
	//   state0: AdjustStackSize(3), _86B4B0(3), params+0x10 = 1;
	//   mode params+0x08 == 0 -> slot0 = pos.y (GetPos @483620),
	//   GetSpriteSize (@5422D0) y, _86B4B0(2), params+0x0C =
	//   -spriteSize.y (mul by -1.0 [0x9B3364]), then the
	//   states1/2 body; mode == 1 -> slot0 = pos.y, _86B4B0(2),
	//   params+0x0C = 600.0f ([0x9B6B44]), then the states3/4
	//   body; other modes settle immediately.
	//   states1/2 body (@664EE2): gate pop(2); if pos.y <=
	//   params+0x0C settle; else slot1 = pos.y + (params+0x0C
	//   - slot0) * (RealTimePassed [0xA3DCC0] / params+0x04),
	//   slot2 = GetOpacity (@664C50 x87) - RealTimePassed /
	//   params+0x04, SetPos {pos.x, clamped slot1 (overshoot
	//   below params+0x0C clamps to params+0x0C), pos.z, 0}
	//   (@88D6C0), SetOpacity(slot2 > 0 ? slot2 : 0) (@8F3FA0),
	//   state=1 frame-wait epilogue.
	//   states3/4 body (@665162): gate pop(4); if params+0x0C <=
	//   pos.y settle; else the same slot1/slot2 computation,
	//   SetPos with slot1 clamped down to params+0x0C on
	//   overshoot, SetOpacity as above, state=3 frame-wait
	//   epilogue.
	//   settle (@6651C3): _86B4B0(3), params+0x10 = 0, then the
	//   pop exit (stack size -= 3, PopFromCallstack @48E470);
	//   default state (>4) also takes the pop exit.
	//  The native re-reads GetPos between the test, the slot1
	//  computation and the SetPos build; those reads are kept.
	static void Handler_664CE0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(3);
			node->_86B4B0(3);
			const uint32_t mode = parameters[0x08 / sizeof(uint32_t)];
			parameters[0x10 / sizeof(uint32_t)] = 1;
			if (mode == 0)
				goto MODE0;
			if (mode != 1)
				goto SETTLE;

			Vector4f pos;
			node->GetPos(pos);
			slotF(0) = pos.y;
			node->_86B4B0(2);
			paramF(0x0C) = 600.0f;
			goto UP_BODY;
		}

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
					goto POP_EXIT;
				if (result == 1)
					return;
			}
			goto DOWN_BODY;

		case 3:
		case 4:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(4);
				if (result == -1)
					goto POP_EXIT;
				if (result == 1)
					return;
			}
			goto UP_BODY;

		default:
			goto POP_EXIT;
		}

	MODE0:
		{
			Vector4f pos;
			node->GetPos(pos);
			slotF(0) = pos.y;
			Vector4f spriteSize;
			((Sprite*)node)->GetSpriteSize(spriteSize);
			node->_86B4B0(2);
			paramF(0x0C) = -spriteSize.y;
			goto DOWN_BODY;
		}

	DOWN_BODY:
		{
			Vector4f pos;
			node->GetPos(pos);
			if (pos.y <= paramF(0x0C))
				goto SETTLE;

			node->GetPos(pos);
			slotF(1) = pos.y + (paramF(0x0C) - slotF(0)) *
				(Scene::RealTimePassed / paramF(0x04));
			slotF(2) = ((Sprite*)node)->GetOpacity() -
				Scene::RealTimePassed / paramF(0x04);

			const float targetY = (slotF(1) < paramF(0x0C))
				? paramF(0x0C) : slotF(1);
			Vector4f pos2;
			node->GetPos(pos2);
			node->SetPos(Vector4f(pos2.x, targetY, pos2.z, 0.0f));
			((Sprite*)node)->SetOpacity(slotF(2) > 0.0f ? slotF(2) : 0.0f);

			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetFrameWait(thread->IsSceneTimeSynced()
				? Scene::TotalFrames + 1
				: Scene::NewFrameNumber + 1);
			return;
		}

	UP_BODY:
		{
			Vector4f pos;
			node->GetPos(pos);
			if (paramF(0x0C) <= pos.y)
				goto SETTLE;

			node->GetPos(pos);
			slotF(1) = pos.y + (paramF(0x0C) - slotF(0)) *
				(Scene::RealTimePassed / paramF(0x04));
			slotF(2) = ((Sprite*)node)->GetOpacity() -
				Scene::RealTimePassed / paramF(0x04);

			const float targetY = (paramF(0x0C) < slotF(1))
				? paramF(0x0C) : slotF(1);
			Vector4f pos2;
			node->GetPos(pos2);
			node->SetPos(Vector4f(pos2.x, targetY, pos2.z, 0.0f));
			((Sprite*)node)->SetOpacity(slotF(2) > 0.0f ? slotF(2) : 0.0f);

			thread->GetCurrentStackElement()->m_Current = 3;
			thread->SetFrameWait(thread->IsSceneTimeSynced()
				? Scene::TotalFrames + 1
				: Scene::NewFrameNumber + 1);
			return;
		}

	SETTLE:
		node->_86B4B0(3);
		parameters[0x10 / sizeof(uint32_t)] = 0;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Paired state for method 0x292 (@0x665400, objdump): flags
	//  this node via @62E140 pair {node, ...} under
	//  CommonScriptNode (sets Disable bit 1 unless Common's
	//  params+0x84/+0x88 bail it), then -- gated on thread+0x3C
	//  after each step -- restores full opacity
	//  (SetOpacity(1.0f) @8F3FA0), journals _86B4B0(3) with
	//  params+0x10 = 0, sends script -6 (@869E60) to the node at
	//  CacheScriptNode params[0x29C] with args {float at
	//  Cache params[0x254]->params[0x44]->params+0x04, -1.0f}
	//  (native first stores 0.1f [0x9B38F4] into args[0], then
	//  overwrites it with that chain float), and stores method
	//  information (@48CDF0: field_4=-1) pairing @664CE0 -> null
	//  on this node with a null script. Ends with
	//  DecreaseStateMessageCount. (Null guards on the cache
	//  chain are port-side.)
	static void State_665400(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		int pair[2] = {(int)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, pair);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		((Sprite*)node)->SetOpacity(1.0f);
		node->_86B4B0(3);
		parameters[0x10 / sizeof(uint32_t)] = 0;

		float args[2] = {0.1f, -1.0f};
		{
			Node* mid1 = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)];
			Node* mid2 = mid1
				? (Node*)(uintptr_t)mid1->m_Parameters[0x44 / sizeof(uint32_t)] : nullptr;
			if (mid2 && mid2->m_Parameters)
				args[0] = *(float*)&mid2->m_Parameters[0x04 / sizeof(uint32_t)];

			Node* target = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x29C / sizeof(uint32_t)];
			SendScript(target, -6, args);
		}

		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_664CE0, -1, nullptr,
			                               node, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Paired state for method 0x293 (@0x6654E0, objdump): when
	//  params+0x10 == 0, stores method information (@48CE10:
	//  field_4=0) pairing @664C70 -> @664CE0 on this node with
	//  this script (native pushes the script global at
	//  [0xA3BA98], resolved here by name as in bird_root);
	//  always ends with DecreaseStateMessageCount.
	static void State_6654E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node->m_Parameters[0x10 / sizeof(uint32_t)] == 0)
		{
			thread->StoreMethodInformation(&Handler_664C70, 0, &Handler_664CE0,
			                               node,
			                               Scriptbaked::GetGlobalScriptByName("Default_Shutter"));
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Default_Shutter", "Sprite", false, true);

		//  *(inst+0x60) = FUN_00664C70 (native @0x66556B, observed).
		inst->SetField60(&Handler_664C70);
		
		inst->AddMember(0x125b, (char*)"1.000000", 0);
		inst->AddMember(0x125c, (char*)"0", 0);
		inst->AddMember(0x125d, nullptr, 0);
		inst->AddMember(0x125e, (char*)"false", 0);
		//  Method registrations in @0x665540 (observed; AddMethod @48A690):
		//  0x292 (thread @664CE0, state @665400), 0x293 (@664C70/@6654E0).
		inst->AddMethod(0x292, &Handler_664CE0, &State_665400);
		inst->AddMethod(0x293, &Handler_664C70, &State_6654E0);

		//  Local registrations in @0x665540 (observed; AddLocal @48A700):
		//  (@664C70, null), (@664CE0, tNUMBER) x3.
		inst->AddLocal(&Handler_664C70, nullptr);
		inst->AddLocal(&Handler_664CE0, tNUMBER);
		inst->AddLocal(&Handler_664CE0, tNUMBER);
		inst->AddLocal(&Handler_664CE0, tNUMBER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

Default_Shutter::Create();