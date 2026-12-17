class CollisionWarning : public Scriptbaked
{
public:
	//  Purpose: node word at a byte offset in the Cache node's
	//  parameter block as a Node* (params+0x274 walk in
	//  Local_61DF00 state 0). Null guards are port-side.
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: empty list(entity) (GlobalScriptsArray[65])
	//  ReturnNew (@0x4C8A50) / Delete (@0x8718D0) modelling for
	//  Local_61DF00's slot 21 (Pedestriansystem precedent).
	static void EntityListReturnNew(int& word)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
			listType->ReturnNew(&word);
	}

	static void EntityListDeleteWord(int& word)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
			listType->Delete((char*)&word);
	}

	//  Purpose: no-Adjust park thread handler @0x61DDE0
	//  (field_60; thread handler for methods 0x1DA/0x1E7): state
	//  0 parks directly; states 1/2 gate pop(2); -1/default pops
	//  the callstack with no stack-size decrement; gate result
	//  1 returns; otherwise parks (state 1, Sleeping set /
	//  SleepRealTime clear, scene time read, deadline -1).
	static void Handler_61DDE0(ScriptThread* thread)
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

	//  Purpose: no-Adjust park thread handler @0x61DE60 (thread
	//  handler for method 0x11E; transition target of 0x1DA and
	//  0x11F): identical shape to Handler_61DDE0.
	static void Handler_61DE60(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1DA (@0x61DED0,
	//  objdump): installs the Handler_61DDE0 -> Handler_61DE60
	//  transition pair (@0x48CE10, field_4=0) on the current
	//  node with dummy GlobalScriptsArray[2] ([0xA3B7AC]); ends
	//  with DecreaseStateMessageCount.
	static void State_61DED0(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_61DDE0, 0, &Handler_61DE60,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[2]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x61DE50,
	//  objdump): DecreaseStateMessageCount only (native is the
	//  tail-jmp stub).
	//  Verified faithful: native @0x61de50 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_61DE50(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E (@0x61EE50,
	//  objdump): installs the Handler_61DE60 -> Local_61DF00
	//  transition pair (@0x48CDF0, field_4=-1) on the current
	//  node with dummy GlobalScriptsArray[2]; ends with
	//  DecreaseStateMessageCount.
	static void State_61EE50(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_61DE60, -1, &Local_61DF00,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[2]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11F (@0x61EE20,
	//  objdump): installs the Local_61DF00 -> Handler_61DE60
	//  transition pair (@0x48CDF0, field_4=-1) on the current
	//  node with dummy GlobalScriptsArray[2]; ends with
	//  DecreaseStateMessageCount.
	static void State_61EE20(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Local_61DF00, -1, &Handler_61DE60,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[2]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: element-size word of a list type ([type+0x24],
	//  signed); zero when the type is missing (port guard).
	static int32_t ListElemSize(DataType* listType)
	{
		return listType ? *(const int32_t*)((const char*)listType + 0x24) : 0;
	}

	//  Purpose: element count of a list65 handle word
	//  ([obj+8] / elemSize, signed; zero when the handle or the
	//  element size is zero - port guard, native divides
	//  directly).
	static int32_t List65Count(DataType* listType, uint32_t listWord)
	{
		if (!listType || !listWord)
			return 0;
		const int32_t elemSize = ListElemSize(listType);
		if (elemSize == 0)
			return 0;
		return (int32_t)*(const uint32_t*)(uintptr_t)(listWord + 8) / elemSize;
	}

	//  Purpose: indexed element of a list65 chain (base =
	//  *(*(listWord+4)+4), element = *(base + elemSize*index*4)).
	//  Null chain links return nullptr (port guard; native
	//  dereferences directly).
	static Node* ElemAt(uint32_t listWord, int index, DataType* listType)
	{
		if (!listWord || !listType)
			return nullptr;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid)
			return nullptr;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base)
			return nullptr;
		const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
		return (Node*)(uintptr_t)(*(const uint32_t*)(uintptr_t)(
			base + (uint32_t)(scale * index) * 4));
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (camera_basic_ai PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: float bits of a value (for int-shaped script buffers).
	static uint32_t FBits(const float value)
	{
		return *(const uint32_t*)&value;
	}

	//  Purpose: collision-warning local @0x61DF00 (22 registered
	//  locals over a 34-dword frame; jump table @0x61EDEC states
	//  0..10 = 61DF42, 61DFDE, 61E00B x2, 61E06E, 61E7FA,
	//  61E8FD, 61EA3A, 61EB80, 61EC0D, 61E513). State 0
	//  adjusts 34, ReturnNews the slot-21 entity list, journals 3
	//  (SetScriptPriority @0x4A0C40), zeroes slot0, seeds slot1 =
	//  params+0x04 float x 0.05 and slot2 = Cache params+0x274
	//  node's params+0x04, snapshots the node world pos into
	//  slots 3-5, then gate 1. State 2/3 gates pop(3), stores the
	//  node world pos in slots 6-8 and falls into state 4: gates
	//  pop(4), derives the per-frame rate (slot10, floor 0.01) and
	//  the world-pos delta (slots 11-13), rolls slots 3-5/2
	//  forward, and when the delta is nonzero extrapolates a query
	//  centre (slots 16-18, scaled by a clamped slot15) and does a
	//  tBuiltin QuadTreeQuery (@0x486950) into slot21, then walks
	//  its elements:
	//    - skips the element equal to node+0x40 object's 0x40
	//      object's 0x40 word;
	//    - HasPropertyId (Cache params+0xD4) and two polls
	//      (property 0) gate the body;
	//    - element world pos minus slots 6-8 -> slots 22-24,
	//      gate pop(5), ConvertDirectionFromWorldSpace
	//      (@0x88CA20 on this node) -> slot25;
	//    - gate pop(6), poll again: near branch (poll 0,
	//      |slot25| < 3) computes slot26 and triggers global
	//      script 0x524 on the elem's 0x372 property node with
	//      {node, slot26, slot25}, gate pop(7); far branch
	//      (|slot25| < 2, slot26 < 5) converts GetInVector to
	//      world space for elem (slots 27-29) and node (30-32),
	//      gates pop(8)/pop(9), and when their dot product is
	//      positive direct-sends script -0x10 to Cache params
	//      +0x290 with {node+0x40->0x40->0x40}, gate pop(10).
	//  Exhaustion runs list65 op 3 on slot21 then the sleep
	//  epilogue (state 2, SetSleepTime(slot1, false) @61EDA8);
	//  pop exits Delete slot21, drop 34 stack words and
	//  PopFromCallstack (@61EDC6). Null guards are port-side.
	static void Local_61DF00(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		auto slot = [&](int index) -> int&
		{
			return thread->CurrentLocalSlot(index);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto popExit = [&]()
		{
			EntityListDeleteWord(slot(21));
			for (int i = 0; i < 34; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto sleepTail = [&]()
		{
			thread->GetCurrentStackElement()->m_Current = 2;
			thread->SetSleepTime(slotF(1), false);
		};
		//  Native gate shape: no saved ref -> continue. Otherwise
		//  pop(k): -1 -> pop exit, 1 -> plain return, else continue.
		//  Returns false when the caller must return.
		auto gate = [&](int index) -> bool
		{
			if (!thread->HasCallStackRef())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(index);
			if (result == -1)
			{
				popExit();
				return false;
			}
			if (result == 1)
				return false;
			return true;
		};

		Node* elem = nullptr;
		Node* node372 = nullptr;
		Node* cache290 = nullptr;
		uint32_t poll = 0;
		uint32_t prop = 0;
		uint32_t target = 0;
		int conv[6] = {0, 0, 0, 0, 0, 0};
		int triggerArgs[3] = {0, 0, 0};
		Vector4f vec;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(34);
			EntityListReturnNew(slot(21));
			if (node && node->m_Parameters)
			{
				node->SetScriptPriority(3);
				slot(0) = 0;
				slotF(1) = *(const float*)&node->m_Parameters[0x04 / sizeof(uint32_t)] * 0.05f;
				Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
				slot(2) = (cache274 && cache274->m_Parameters)
					? (int)cache274->m_Parameters[0x04 / sizeof(uint32_t)] : 0;
				node->GetWorldPos(vec);
				slotF(3) = vec.x;
				slotF(4) = vec.y;
				slotF(5) = vec.z;
			}
			//  Falls through to the state-1 gate.
		case 1:
			if (!gate(1))
				return;
			sleepTail();
			return;

		case 2:
		case 3:
			if (!gate(3))
				return;
			if (node)
			{
				node->GetWorldPos(vec);
				slotF(6) = vec.x;
				slotF(7) = vec.y;
				slotF(8) = vec.z;
			}
			//  Falls through to the state-4 body.

		case 4:
		{
			if (!gate(4))
				return;
			Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
			const int param274 = (cache274 && cache274->m_Parameters)
				? (int)cache274->m_Parameters[0x04 / sizeof(uint32_t)] : 0;
			slot(9) = param274;
			const float rate = (float)(param274 - slot(2)) * 0.01f;
			slotF(10) = rate;
			if (rate < 0.01f)
				slotF(10) = 0.01f;
			slotF(11) = slotF(6) - slotF(3);
			slotF(12) = slotF(7) - slotF(4);
			slotF(13) = slotF(8) - slotF(5);
			slot(3) = slot(6);
			slot(4) = slot(7);
			slot(5) = slot(8);
			slot(2) = slot(9);

			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			if (slotF(11) != zeroVec.x || slotF(12) != zeroVec.y ||
			    slotF(13) != zeroVec.z)
			{
				slotF(14) = std::sqrt(slotF(11) * slotF(11) +
				                     slotF(12) * slotF(12) +
				                     slotF(13) * slotF(13));
				const float paramScale = params
					? *(const float*)&params[0x04 / sizeof(uint32_t)] : 0.0f;
				float scale = (paramScale * 0.5f) / slotF(10);
				if (50.0f < scale)
					scale = 50.0f;
				slotF(15) = scale;
				slotF(16) = slotF(11) * scale + slotF(6);
				slotF(17) = slotF(12) * scale + slotF(7);
				slotF(18) = slotF(13) * scale + slotF(8);
				slot(19) = 0x40;
				const float radius = slotF(14) * scale;
				int query[7] = {0, slot(16), slot(17), slot(18),
				                (int)FBits(radius), 0x40, 1};
				if (tBuiltin)
					tBuiltin->QuadTreeQuery(query);
				EntityListDeleteWord(slot(21));
				slot(21) = query[0];
				slot(33) = -1;
				goto LOOP_TOP;
			}
			goto SLEEP;
		}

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

		default:
			popExit();
			return;
		}

	LOOP_TOP:
		slot(33) = slot(33) + 1;
		if (List65Count(list65, (uint32_t)slot(21)) <= slot(33))
		{
			int buf[1] = {slot(21)};
			if (list65)
				list65->PerformOperation(3, buf);
			slot(20) = 0;
			goto SLEEP;
		}
		elem = ElemAt((uint32_t)slot(21), slot(33), list65);
		slot(20) = (int)(uintptr_t)elem;
		{
			const uint32_t n40 = node
				? *(const uint32_t*)((const char*)node + 0x40) : 0;
			const uint32_t n4040 = n40
				? *(const uint32_t*)(uintptr_t)(n40 + 0x40) : 0;
			const uint32_t skip = n4040
				? *(const uint32_t*)(uintptr_t)(n4040 + 0x40) : 0;
			if ((uint32_t)(uintptr_t)elem == skip)
				goto LOOP_TOP;
		}
		{
			const uint32_t cacheProp = (CacheScriptNode && CacheScriptNode->m_Parameters)
				? CacheScriptNode->m_Parameters[0xD4 / sizeof(uint32_t)] : 0;
			int propArgs[2] = {0, (int)cacheProp};
			if (elem)
				elem->HasPropertyId(propArgs);
			if (propArgs[0] == 0)
				goto LOOP_TOP;
			PollWord_869E80(elem, 0, poll);
			if (poll != 0)
			{
				PollWord_869E80(elem, 0, poll);
				if (poll != 1)
					goto LOOP_TOP;
			}
			if (elem)
				elem->GetWorldPos(vec);
			slotF(22) = vec.x - slotF(6);
			slotF(23) = vec.y - slotF(7);
			slotF(24) = vec.z - slotF(8);
		}

	GATE5:
		if (!gate(5))
			return;
		conv[0] = 0;
		conv[1] = 0;
		conv[2] = 0;
		conv[3] = slot(22);
		conv[4] = slot(23);
		conv[5] = slot(24);
		if (node)
			node->ConvertDirectionFromWorldSpace(conv);
		slotF(25) = *(const float*)&conv[0];

	GATE6:
		if (!gate(6))
			return;
		//  Reload the current element: a resumed thread enters here
		//  directly and the C++ local does not survive the call.
		elem = (Node*)(uintptr_t)slot(20);
		PollWord_869E80(elem, 0, poll);
		if (poll == 0)
		{
			if (slotF(25) <= -3.0f || 3.0f <= slotF(25))
				goto LOOP_TOP;
			slotF(26) = (std::sqrt(slotF(22) * slotF(22) +
			                      slotF(23) * slotF(23) +
			                      slotF(24) * slotF(24)) /
			             slotF(14)) * slotF(10);
			prop = 0;
			if (elem)
				elem->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop);
			node372 = (Node*)(uintptr_t)prop;
			triggerArgs[0] = (int)(uintptr_t)node;
			triggerArgs[1] = slot(26);
			triggerArgs[2] = slot(25);
			if (node372)
				node372->TriggerGlobalScript(0x524, triggerArgs);
	GATE7:
			if (!gate(7))
				return;
			goto LOOP_TOP;
		}
		else
		{
			if (slotF(25) <= -2.0f || 2.0f <= slotF(25))
				goto LOOP_TOP;
			slotF(26) = (std::sqrt(slotF(22) * slotF(22) +
			                      slotF(23) * slotF(23) +
			                      slotF(24) * slotF(24)) /
			             slotF(14)) * slotF(10);
			if (5.0f <= slotF(26))
				goto LOOP_TOP;
			if (tBuiltin)
				tBuiltin->GetInVector(vec);
			conv[0] = 0;
			conv[1] = 0;
			conv[2] = 0;
			conv[3] = (int)FBits(vec.x);
			conv[4] = (int)FBits(vec.y);
			conv[5] = (int)FBits(vec.z);
			if (elem)
				elem->ConvertDirectionToWorldSpace(conv);
			slot(27) = conv[0];
			slot(28) = conv[1];
			slot(29) = conv[2];
	GATE8:
			if (!gate(8))
				return;
			if (tBuiltin)
				tBuiltin->GetInVector(vec);
			conv[0] = 0;
			conv[1] = 0;
			conv[2] = 0;
			conv[3] = (int)FBits(vec.x);
			conv[4] = (int)FBits(vec.y);
			conv[5] = (int)FBits(vec.z);
			if (node)
				node->ConvertDirectionToWorldSpace(conv);
			slot(30) = conv[0];
			slot(31) = conv[1];
			slot(32) = conv[2];
	GATE9:
			if (!gate(9))
				return;
			if (slotF(27) * slotF(30) + slotF(28) * slotF(31) +
			    slotF(29) * slotF(32) <= 0.0f)
				goto LOOP_TOP;
			cache290 = ParamNode(CacheScriptNode, 0x290);
			{
				const uint32_t n40 = node
					? *(const uint32_t*)((const char*)node + 0x40) : 0;
				const uint32_t n4040 = n40
					? *(const uint32_t*)(uintptr_t)(n40 + 0x40) : 0;
				target = n4040
					? *(const uint32_t*)(uintptr_t)(n4040 + 0x40) : 0;
			}
			SendScript869E60(cache290, -0x10, &target);
	GATE10:
			if (!gate(10))
				return;
			goto LOOP_TOP;
		}

	SLEEP:
		sleepTail();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("CollisionWarning", "Node", false, true);

		inst->AddMember(0x12d6, (char*)"3.000000", 0);
		//  *(inst+0x60) = @0x61DDE0 (objdump @0x61EECB).
		inst->SetField60(&Handler_61DDE0);

		//  Method registrations in Create @0x61EEE8-0x61EF2A
		//  (objdump): 0x11E (thread @61DE60, state @61EE50), 0x11F
		//  (@61DF00/@61EE20), 0x1DA (@61DDE0/@61DED0), 0x1E7
		//  (@61DDE0/@61DE50).
		inst->AddMethod(0x11e, &Handler_61DE60, &State_61EE50);
		inst->AddMethod(0x11f, &Local_61DF00, &State_61EE20);
		inst->AddMethod(0x1da, &Handler_61DDE0, &State_61DED0);
		inst->AddMethod(0x1e7, &Handler_61DDE0, &State_61DE50);

		//  Local registrations in Create (objdump): (@61DDE0,
		//  null), (@61DE60, null), then 22 (@61DF00, ...) slots:
		//  tTRUTH [0xA3CEC4], tNUMBER [0xA3CEC0], tINTEGER
		//  [0xA3CEB8], tVECTOR [0xA3CEB4] x2, tINTEGER, tNUMBER,
		//  tVECTOR, tNUMBER x2, tVECTOR, tINTEGER, tVECTOR,
		//  tINTEGER, tEntity [0xA3CEE0], GlobalScriptsArray[65]
		//  list(entity) [0xA3B8A8], tVECTOR, tNUMBER x2, tVECTOR
		//  x2, tINTEGER.
		inst->AddLocal(&Handler_61DDE0, nullptr);
		inst->AddLocal(&Handler_61DE60, nullptr);
		inst->AddLocal(&Local_61DF00, tTRUTH);
		inst->AddLocal(&Local_61DF00, tNUMBER);
		inst->AddLocal(&Local_61DF00, tINTEGER);
		inst->AddLocal(&Local_61DF00, tVECTOR);
		inst->AddLocal(&Local_61DF00, tVECTOR);
		inst->AddLocal(&Local_61DF00, tINTEGER);
		inst->AddLocal(&Local_61DF00, tNUMBER);
		inst->AddLocal(&Local_61DF00, tVECTOR);
		inst->AddLocal(&Local_61DF00, tNUMBER);
		inst->AddLocal(&Local_61DF00, tNUMBER);
		inst->AddLocal(&Local_61DF00, tVECTOR);
		inst->AddLocal(&Local_61DF00, tINTEGER);
		inst->AddLocal(&Local_61DF00, tVECTOR);
		inst->AddLocal(&Local_61DF00, tINTEGER);
		inst->AddLocal(&Local_61DF00, tEntity);
		inst->AddLocal(&Local_61DF00, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Local_61DF00, tVECTOR);
		inst->AddLocal(&Local_61DF00, tNUMBER);
		inst->AddLocal(&Local_61DF00, tNUMBER);
		inst->AddLocal(&Local_61DF00, tVECTOR);
		inst->AddLocal(&Local_61DF00, tVECTOR);
		inst->AddLocal(&Local_61DF00, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

CollisionWarning::Create();
