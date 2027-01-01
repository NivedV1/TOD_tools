class character_Misc_Move_ctrl : public Scriptbaked
{
public:
	static bool IsRegisteredNode(Node* node)
	{
		if (!node)
			return false;
		for (int b = 0; b < 6; ++b)
			for (Entity* e : g_AssetManager->m_NodesList[b])
				if ((Node*)e == node)
					return true;
		return false;
	}
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / 4];
		return IsRegisteredNode(result) ? result : nullptr;
	}
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}
	static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	static void PollEntityProp_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	// Port-side convenience (native inlines the +0x40 chain
	// at each site): the node's parent's parent's parent
	// (node+0x40 = m_Parent).
	static Node* TripleParentNode(Node* node)
	{
		Node* const parent = node ? node->m_Parent : nullptr;
		Node* const grandparent = parent ? parent->m_Parent : nullptr;
		return grandparent ? grandparent->m_Parent : nullptr;
	}

	// Port-side convenience (native inlines both calls):
	// poll property 0x698 on source (@0x86A6A0) and
	// TriggerGlobalScript (@0x86A340) on the poll-result
	// node word with a null argument buffer.
	static void Poll698Trigger(Node* source, const int triggerId)
	{
		uint32_t buf = 0;
		if (source)
			source->GetScriptEntityPropertyValue(0x698, (uint8_t*)&buf);
		Node* const bufNode = (Node*)(uintptr_t)buf;
		if (bufNode)
			bufNode->TriggerGlobalScript(triggerId, nullptr);
	}

	// Native ctor @0x55A350 (name-string push @0x55A37B).
	// Purpose: field_60 park thread for this script. State 0
	// falls straight to the park tail; states 1/2 gate on 2
	// (result 1 = stay); other states pop (@0x48E470, no
	// stack-size decrement: no AdjustStackSize in this body).
	// Park tail: state 1, SetSleepFlags(true,false), scene-time
	// read (@0x48CD00), sleep deadline -1.
	static void Handler_559AA0(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->PopFromCallstack();
		};
		if (state == 0)
		{
		}
		else if (state == 1 || state == 2)
		{
			if (thread->HasSavedCallStack())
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
		}
		else
		{
			popTail();
			return;
		}
		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	// Purpose: misc-move thread driver @0x559BA0 (4 locals:
	// slot0 tINTEGER, slot1 tEntity, slots2/3 tNUMBER;
	// AdjustStackSize(4) @0x48E6A0 in state 0; jump table
	// @0x55A0DC states 0..8, states 7/8 share the gate-8
	// entry). State 0: slot0 = 1, slot1 = triple-parent
	// node, send -12 to the Cache params[0x260] node's
	// params[0xC] node. Gates 1/2 poll property 0x698 on
	// slot1 and TriggerGlobalScript 0x11F / 0x5AC on the
	// result. Gate 3 (CurrentScriptNode = this node) polls
	// 0x698 on the triple parent and AddScriptProperty
	// (@0x869EA0) 0 = 0.0f on the result. Gate 4 / Lab
	// polls 0xD4F on the parent node and RotateY
	// (@0x88E570) on slot1 by TimePassed*poll*0.03f
	// ([0x9BE5AC]). Gate 5 normalizes slot1's orient
	// (@0x483680) and SetOrient (@0x88DB20) back on slot1,
	// zeroes slots2/3, polls 0xD4D on the parent: slot0 <= 0
	// -> slot3 = poll[2]*6.0f ([0x9B6B84]), else slot2 =
	// poll[2]*2.0f ([0x9B363C]); polls 0xD4D again and
	// MoveLocal (@0x88E4B0) on slot1 by
	// {poll[0]*TimePassed*4.0f, slot2*3.0f*TimePassed,
	// slot3*TimePassed, 0}. Gate 6 tails: state 7, frame
	// wait (SceneTimeSynced ? TotalFrames : NewFrameNumber)
	// + 1. Any gate -1 pops the 4-word frame.
	static void Handler_559BA0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto slot1Node = [&]() -> Node* {
			return (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1);
		};
		auto popTail = [&]() {
			for (int i = 0; i < 4; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!thread->HasSavedCallStack())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		switch (state)
		{
		case 0:
			thread->AdjustStackSize(4);
			thread->CurrentLocalSlot(0) = 1;
			thread->CurrentLocalSlot(1) = (int)(uintptr_t)TripleParentNode(node);
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x260), 0xC), -12, nullptr);
			goto Gate1;
		case 1:
			goto Gate1;
		case 2:
			goto Gate2;
		case 3:
			goto Gate3;
		case 4:
			goto Gate4;
		case 5:
			goto Gate5;
		case 6:
			goto Gate6;
		case 7:
		case 8:
			goto Gate8State;
		default:
			popTail();
			return;
		}
	Gate1:
		if (!gate(1))
			return;
		Poll698Trigger(slot1Node(), 0x11F);
	Gate2:
		if (!gate(2))
			return;
		Poll698Trigger(slot1Node(), 0x5AC);
	Gate3:
		if (!gate(3))
			return;
		ScriptThread::CurrentScriptNode = node;
		{
			uint32_t buf = 0;
			Node* const triple = TripleParentNode(node);
			if (triple)
				triple->GetScriptEntityPropertyValue(0x698, (uint8_t*)&buf);
			Node* const bufNode = (Node*)(uintptr_t)buf;
			const float zero = 0.0f;
			if (bufNode)
				bufNode->AddScriptProperty(0, reinterpret_cast<const uint32_t*>(&zero));
		}
	Gate4:
		if (!gate(4))
			return;
		goto Lab;
	Gate8State:
		if (!gate(8))
			return;
	Lab:
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			float pollFloat = 0.0f;
			if (parent)
				parent->GetScriptEntityPropertyValue(0xD4F, (uint8_t*)&pollFloat);
			float rot = Scene::TimePassed * pollFloat * 0.03f;
			if (Node* const target1 = slot1Node())
				target1->RotateY(&rot);
		}
	Gate5:
		if (!gate(5))
			return;
		{
			Node* const target1 = slot1Node();
			if (target1)
			{
				Orientation orient{};
				target1->GetOrient(orient);
				float q[4];
				std::memcpy(q, &orient, sizeof(q));
				const float inv = 1.0f / sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
				q[0] *= inv;
				q[1] *= inv;
				q[2] *= inv;
				q[3] *= inv;
				Orientation normalized{};
				std::memcpy(&normalized, q, sizeof(q));
				target1->SetOrient(normalized);
			}
		}
		slotF(2) = 0.0f;
		slotF(3) = 0.0f;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			float pollVec[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			if (parent)
				parent->GetScriptEntityPropertyValue(0xD4D, (uint8_t*)pollVec);
			if (thread->CurrentLocalSlot(0) <= 0)
				slotF(3) = pollVec[2] * 6.0f;
			else
				slotF(2) = pollVec[2] * 2.0f;
			float pollVec2[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			if (parent)
				parent->GetScriptEntityPropertyValue(0xD4D, (uint8_t*)pollVec2);
			float moveBuf[4] = {
				pollVec2[0] * Scene::TimePassed * 4.0f,
				slotF(2) * 3.0f * Scene::TimePassed,
				slotF(3) * Scene::TimePassed,
				0.0f,
			};
			if (Node* const target1 = slot1Node())
				target1->MoveLocal(*reinterpret_cast<Vector4f*>(moveBuf));
		}
	Gate6:
		if (!gate(6))
			return;
		thread->SetCurrentStackState(7);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	}

	// Purpose: paired state for method 0x59C (@0x559B10,
	// objdump). Marker 2 (@0x86B4B0) on this node,
	// params[0xC] = 0; when params[8] == 0x21, marker 2
	// again and params[0xC] = 1. Decrease tail.
	static void State_559B10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(2);
		SetParamWord(node, 0xC, 0);
		if (ParamWord(node, 8) == 0x21)
		{
			if (node)
				node->_86B4B0(2);
			SetParamWord(node, 0xC, 1);
		}
		thread->DecreaseStateMessageCount();
	}

	// Purpose: paired state for method 0x59D (@0x55A310,
	// objdump). When params[8] == 0x21, StoreMethod-
	// Information (@0x48CE10, a2 = 0) from Handler_559AA0
	// to Handler_559BA0 on this node with
	// GlobalScriptsArray[346] ([0xA3BD0C]). Decrease tail.
	static void State_55A310(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 8) == 0x21)
		{
			thread->StoreMethodInformation(&Handler_559AA0, 0, &Handler_559BA0,
				node,
				(Scriptbaked*)GlobalScriptsArray[346]);
		}
		thread->DecreaseStateMessageCount();
	}

	// Purpose: paired state for method 0x59D (@0x55A1C0,
	// objdump). Poll property 0x698 on the triple parent
	// and TriggerGlobalScript 0x31E on the result; then,
	// when no saved callstack and params[8] == 0x21,
	// StoreMethodInformation (@0x48CDF0, a2 = -1) from
	// Handler_559BA0 to Handler_559BA0 on this node with
	// GlobalScriptsArray[346]. Decrease tail either way.
	static void State_55A1C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Poll698Trigger(TripleParentNode(node), 0x31E);
		if (!thread->HasSavedCallStack() && ParamWord(node, 8) == 0x21)
		{
			thread->StoreMethodInformation(&Handler_559BA0, -1, &Handler_559BA0,
				node,
				(Scriptbaked*)GlobalScriptsArray[346]);
		}
		thread->DecreaseStateMessageCount();
	}

	// Purpose: paired state for method 0x59E (@0x55A100,
	// objdump). Poll 0x698 on the triple parent, Trigger-
	// GlobalScript 0x31E on the result; when no saved
	// callstack: poll 0x698 on the slot1 node, trigger
	// 0x11E; when still unsaved: poll 0x372 on slot1,
	// trigger 0x3E9; when still unsaved: StoreMethod-
	// Information (@0x48CDF0, a2 = -1) from Handler_559BA0
	// to a null target on this node with a null script.
	// Decrease tail either way (saved bail at each step).
	static void State_55A100(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Poll698Trigger(TripleParentNode(node), 0x31E);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Poll698Trigger((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1), 0x11E);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			Node* const slot1 = (Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1);
			uint32_t buf = 0;
			if (slot1)
				slot1->GetScriptEntityPropertyValue(0x372, (uint8_t*)&buf);
			Node* const bufNode = (Node*)(uintptr_t)buf;
			if (bufNode)
				bufNode->TriggerGlobalScript(0x3E9, nullptr);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->StoreMethodInformation(&Handler_559BA0, -1, nullptr,
			node,
			nullptr);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: paired state for method 0x436 (@0x55A230,
	// objdump). TriggerGlobalScript 0x323 on the parent
	// node with args {0, 9}; when no saved callstack, poll
	// 0x698 on the triple parent and TriggerGlobalScript
	// 0x31E on the result. Decrease tail.
	static void State_55A230(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const parent = node ? node->m_Parent : nullptr;
		{
			uint32_t buf[2] = { 0, 9 };
			if (parent)
				parent->TriggerGlobalScript(0x323, buf);
		}
		if (!thread->HasSavedCallStack())
			Poll698Trigger(TripleParentNode(node), 0x31E);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: paired state for method 0x40F (@0x55A2B0,
	// objdump). Poll 0x698 on the triple parent,
	// TriggerGlobalScript 0x31E on the result; when no
	// saved callstack, negate local slot 0 (@0xA3B760
	// slotbase+off*4). Decrease tail.
	static void State_55A2B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Poll698Trigger(TripleParentNode(node), 0x31E);
		if (!thread->HasSavedCallStack())
			thread->CurrentLocalSlot(0) = -thread->CurrentLocalSlot(0);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_Misc_Move_ctrl", "Node", false, true);
		
		inst->AddMember(0x151e, (char*)"6", 0);
		inst->AddMember(0x151f, (char*)"-1", 0);
		inst->AddMember(0x1520, (char*)"false", 0);
		//  field_60 = Handler_559AA0 (native ctor store @0x55A39B).
		inst->SetField60(&Handler_559AA0);

		//  Method registration extracted from native ctor
		//  @0x55A350 (6 methods in native order; AddLocal
		//  types from the DataType globals the ctor loads:
		//  [0xA3CEB8] = tINTEGER, [0xA3CEC0] = tNUMBER,
		//  [0xA3CEE0] = tEntity).
		inst->AddMethod(0x40F, &Handler_559BA0, &State_55A2B0);
		inst->AddMethod(0x436, &Handler_559BA0, &State_55A230);
		inst->AddMethod(0x59C, &Handler_559AA0, &State_559B10);
		inst->AddMethod(0x59D, &Handler_559AA0, &State_55A310);
		inst->AddMethod(0x59D, &Handler_559BA0, &State_55A1C0);
		inst->AddMethod(0x59E, &Handler_559BA0, &State_55A100);

		//  Local registration (5 locals in native order).
		inst->AddLocal(&Handler_559AA0, nullptr);
		inst->AddLocal(&Handler_559BA0, tINTEGER);
		inst->AddLocal(&Handler_559BA0, tEntity);
		inst->AddLocal(&Handler_559BA0, tNUMBER);
		inst->AddLocal(&Handler_559BA0, tNUMBER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_Misc_Move_ctrl::Create();
