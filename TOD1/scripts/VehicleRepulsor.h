// VehicleRepulsor script class. Native ctor @0x833240: Scriptbaked
// ctor 0x48A530 ("VehicleRepulsor", "Node", 0, 1),
// field_60 = 0x832750, 1 AddMember calls (native order),
// 1 AddMethod calls (push order state, thread, id) and
// 7 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x832750, state 0x833210
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x832750.
class VehicleRepulsor : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x832750 when park-shaped,
	//  plus any byte-identical siblings): state 0 falls through,
	//  states 1/2 pop-wait via @48E8F0(2) (-1 pops the callstack,
	//  1 returns), any other state pops the callstack; park
	//  epilogue state=1, sleep flags, scene-time read, sleep-until
	//  -1 (HUD_menues Handler_6D8360 shape, same as
	//  Trigger_Root_Menu::ParkHandler).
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

	//  Purpose: park field_60 and thread handler and local proc @0x832750 (methods 0x13a). Native body is the shared park shape; body in ParkHandler.
	static void Handler_832750(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: repulsor sweep local proc @0x8327C0
	//  (AddLocal (nullptr)/(tINTEGER)/(tVECTOR) procs;
	//  transition target of State_833210): 9-state machine
	//  on the current stack element's m_Current (jump table
	//  @0x8331E0) over thread local slots (slot0 list word,
	//  slot1 query flags 0x200000, slot2 current element,
	//  slot3-5 repulse vector floats, slot6 property word,
	//  slot7 element index). State 0 adjusts by 8
	//  (@0x48E6A0), ReturnNews slot0 (GlobalScriptsArray[65]
	//  @0x4C8A50), sets slot1 = 0x200000, then the shared
	//  query body (also entered from states 7/8 at the
	//  pop(8) gate): list65 op3 over {slot0} (discarded),
	//  GetWorldPos (@0x88CA80) on this node, tBuiltin
	//  QuadTreeQuery (@0x486950) over {result, worldPos
	//  x/y/z bits, 2.2f bits, 0, slot1, 1} (native buffer
	//  slot 5 is stack-aliased; zero here), Delete slot0,
	//  slot0 = query result. State 1 gates pop(1), then
	//  slot7 = -1 and the element loop runs: slot7++,
	//  slot7 >= slot0 count sleeps (state 7 + frame wait
	//  TotalFrames/NewFrameNumber + 1); slot2 = list65
	//  chain element at slot7; property 0x372 on it gives
	//  a node word whose 0x618/0x619 floats gate the
	//  body (0x618 <= 0x619 skips to the next element;
	//  the 0x372 read is repeated natively before 0x619).
	//  Body: worldpos diff (element minus the node+0x40
	//  object) into slots 3-5; state 2 gates pop(2); slot4
	//  = 1.0f, the vector is normalized when its squared
	//  length is nonzero, scaled by float params+4 and
	//  TriggerScript (0x3A, 0x3A) (@0x86A2B0) is sent to
	//  the element with {node+0x40 word} (remaining
	//  buffer words are stack-aliased; zero here).
	//  State 3 gates pop(3): slot6 = property 0xF5 on the
	//  element, global script 0x11E (@0x86A340, null args)
	//  on the slot6 node. State 4 gates pop(4): global
	//  script 0x1A3 on the slot6 node with the slot3-5
	//  vector. State 5 gates pop(5): poll property 0x5E
	//  (@0x869E80) on the slot6 node, _86B4B0(0x5E) on it,
	//  list65 op9 push {node+0x40 word, poll}, direct send
	//  (@0x869E60) script -4 to the CacheScriptNode
	//  params+0x254 node's params+0x50 node with
	//  {0, 0, slot6, 1, 8.0f bits} (leading buffer words
	//  are stack-aliased; zero here). State 6 gates pop(6)
	//  back into the element loop. Gates call
	//  PopFromStackAndSetCurrent(k) (@0x48E8F0) when a
	//  saved callstack ref exists (1 returns cleanly);
	//  the pop exit Deletes slot0, decrements the stack
	//  size ×8 and pops. Null guards are port-side.
	static void Handler_8327C0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (!params)
		{
			thread->PopFromCallstack();
			return;
		}
		const int slotOffset = thread->GetCurrentStackElement()->m_ParameterOffset;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		auto slotAt = [&](int index) -> int&
		{
			return thread->StackSlotAt(index);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&slotAt(index));
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto popExit = [&]()
		{
			if (list65)
				list65->Delete((char*)&slotAt(slotOffset));
			for (int i = 0; i < 8; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(8);
			if (list65)
				list65->ReturnNew(&slotAt(slotOffset));
			slotAt(slotOffset + 1) = 0x200000;
			goto BODY;

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4: goto GATE4;
		case 5: goto GATE5;
		case 6: goto GATE6;
		case 7:
		case 8: goto GATE8;
		default:
			popExit();
			return;
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	BODY:
		{
			int buf[1] = { slotAt(slotOffset) };
			if (list65)
				list65->PerformOperation(3, buf);
		}
		{
			Vector4f vec;
			node->GetWorldPos(vec);
			const float radius22 = 2.2f;
			int query[8] = {
				0,
				(int)*(const uint32_t*)&vec.x,
				(int)*(const uint32_t*)&vec.y,
				(int)*(const uint32_t*)&vec.z,
				(int)*(const uint32_t*)&radius22,
				0,
				slotAt(slotOffset + 1),
				1
			};
			if (tBuiltin)
				tBuiltin->QuadTreeQuery(query);
			if (list65)
				list65->Delete((char*)&slotAt(slotOffset));
			slotAt(slotOffset) = query[0];
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotAt(slotOffset + 7) = -1;

	ELEM_LOOP:
		++slotAt(slotOffset + 7);
		if (slotAt(slotOffset + 7) >=
		    List65Count(list65, (uint32_t)slotAt(slotOffset)))
			goto SLEEP7;
		{
			Node* const elem = ElemAt((uint32_t)slotAt(slotOffset),
			                          slotAt(slotOffset + 7), list65);
			slotAt(slotOffset + 2) = (int)(uintptr_t)elem;
			uint32_t prop372 = 0;
			if (elem)
				elem->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372);
			Node* const node372 = (Node*)(uintptr_t)prop372;
			float f618 = 0.0f;
			if (node372)
				node372->GetScriptEntityPropertyValue(0x618, (uint8_t*)&f618);
			if (elem)
				elem->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372);
			Node* const node372b = (Node*)(uintptr_t)prop372;
			float f619 = 0.0f;
			if (node372b)
				node372b->GetScriptEntityPropertyValue(0x619, (uint8_t*)&f619);
			if (!(f618 > f619))
				goto ELEM_LOOP;

			Vector4f vecE, vecN;
			if (elem)
				elem->GetWorldPos(vecE);
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			if (node40)
				node40->GetWorldPos(vecN);
			slotF(slotOffset + 3) = vecE.x - vecN.x;
			slotF(slotOffset + 4) = vecE.y - vecN.y;
			slotF(slotOffset + 5) = vecE.z - vecN.z;
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(slotOffset + 4) = 1.0f;
		{
			const float len2 = slotF(slotOffset + 3) * slotF(slotOffset + 3) +
			                   slotF(slotOffset + 4) * slotF(slotOffset + 4) +
			                   slotF(slotOffset + 5) * slotF(slotOffset + 5);
			if (len2 != 0.0f)
			{
				const float scale = 1.0f / std::sqrt(len2);
				slotF(slotOffset + 3) *= scale;
				slotF(slotOffset + 4) *= scale;
				slotF(slotOffset + 5) *= scale;
			}
			const float paramScale =
				*reinterpret_cast<const float*>(&params[0x04 / sizeof(uint32_t)]);
			slotF(slotOffset + 3) *= paramScale;
			slotF(slotOffset + 4) *= paramScale;
			slotF(slotOffset + 5) *= paramScale;
			Node* const elem = (Node*)(uintptr_t)slotAt(slotOffset + 2);
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			int trigBuf[1] = { (int)(uintptr_t)node40 };
			if (elem)
				elem->TriggerScript(0x3A, 0x3A, (const uint8_t*)trigBuf);
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const elem = (Node*)(uintptr_t)slotAt(slotOffset + 2);
			uint32_t propF5 = 0;
			if (elem)
				elem->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propF5);
			slotAt(slotOffset + 6) = (int)propF5;
			Trig86A340((Node*)(uintptr_t)propF5, 0x11E, nullptr);
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const slot6Node = (Node*)(uintptr_t)slotAt(slotOffset + 6);
			int vecBuf[3] = { slotAt(slotOffset + 3),
			                  slotAt(slotOffset + 4),
			                  slotAt(slotOffset + 5) };
			Trig86A340(slot6Node, 0x1A3, vecBuf);
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const slot6Node = (Node*)(uintptr_t)slotAt(slotOffset + 6);
			uint32_t poll5E = 0;
			PollWord_869E80(slot6Node, 0x5E, poll5E);
			if (slot6Node)
				slot6Node->_86B4B0(0x5E);
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			int buf9[2] = { (int)(uintptr_t)node40, (int)poll5E };
			if (list65)
				list65->PerformOperation(9, buf9);
			const float eight = 8.0f;
			int sendBuf[5] = { 0, 0, slotAt(slotOffset + 6), 1,
			                   (int)*(const uint32_t*)&eight };
			SendScript869E60(
				(Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x50),
				-4, sendBuf);
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto ELEM_LOOP;

	SLEEP7:
		thread->GetCurrentStackElement()->m_Current = 7;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
	}

	//  Purpose: paired state for method 0x13A (@0x833210,
	//  objdump): stores method information pairing
	//  Handler_832750 -> Handler_8327C0 on this node with
	//  GlobalScriptsArray[291] (@0xA3BC30) via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_833210(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_832750, 0, &Handler_8327C0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[291]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: read one parameters word (byte offset) of a node;
	//  zero when the node or its parameters are missing (port
	//  guard; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset; nullptr when the slot holds no plausible node
	//  pointer (template slots can still hold serialized ids;
	//  Node::TriggerGlobalScript guard precedent).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		Node* result = (Node*)(uintptr_t)ParamWord(node, byteOffset);
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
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

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies (see Node.cpp).
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: indexed element of a params list chain (native
	//  idiom shared by the Root helpers): base = *(*(listWord+4)+4),
	//  element = *(base + (*(int32*)(listType+0x24) * index) * 4).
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

	//  Purpose: element-size word of a list type ([type+0x24],
	//  signed); zero when the type is missing (port guard).
	static int32_t ListElemSize(DataType* listType)
	{
		return listType ? *(const int32_t*)((const char*)listType + 0x24) : 0;
	}

	//  Purpose: element count of a list65 handle word
	//  ([obj+8] / elemSize65, signed; zero when the handle
	//  or elem size is zero — port guard, native divides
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

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("VehicleRepulsor", "Node", false, true);

		//  *(inst+0x60) = 0x832750 (native ctor).
		inst->SetField60(&Handler_832750);

		inst->AddMember(0x6d1, (char*)"5000.000000", 0);

		inst->AddMethod(0x13a, &Handler_832750, &State_833210);

		inst->AddLocal(&Handler_832750, nullptr);
		inst->AddLocal(&Handler_8327C0, nullptr);
		inst->AddLocal(&Handler_8327C0, tINTEGER);
		inst->AddLocal(&Handler_8327C0, nullptr);
		inst->AddLocal(&Handler_8327C0, tVECTOR);
		inst->AddLocal(&Handler_8327C0, nullptr);
		inst->AddLocal(&Handler_8327C0, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

VehicleRepulsor::Create();
