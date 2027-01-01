class character_Victim_Move_ctrl : public Scriptbaked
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

	// Native ctor @0x60FEB0 (name-string push @0x60FEDB).
	// Purpose: field_60 park thread for this script. State 0
	// falls straight to the park tail; states 1/2 gate on 2
	// (result 1 = stay); other states pop (@0x48E470, no
	// stack-size decrement: no AdjustStackSize in this body).
	// Park tail: state 1, SetSleepFlags(true,false), scene-time
	// read (@0x48CD00), sleep deadline -1.
	static void Handler_60FC00(ScriptThread* thread)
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

	// Purpose: victim-move thread @0x60FD00 (2 locals,
	// AdjustStackSize(2) @0x48E6A0). State 0 zeroes local 0,
	// sets state 1 and SetSleepTime(-1.0f, false)
	// (@0x48F2E0). States 1/2: gate on 2 when a callstack is
	// saved (result 1 = stay); any other outcome (no saved
	// callstack, gate -1, or gate proceed) pops the 2-word
	// frame (@0x48E470). Other states pop too.
	static void Handler_60FD00(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 2; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state == 0)
		{
			thread->AdjustStackSize(2);
			thread->CurrentLocalSlot(0) = 0;
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		if (state == 1 || state == 2)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
		}
		popTail();
	}

	// Purpose: paired state for method 0x59C (@0x60FC70,
	// objdump). Marker 2 (@0x86B4B0) on this node,
	// params[0xC] = 0; when params[8] == 0x16, marker 2
	// again and params[0xC] = 1. Decrease tail.
	static void State_60FC70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(2);
		SetParamWord(node, 0xC, 0);
		if (ParamWord(node, 8) == 0x16)
		{
			if (node)
				node->_86B4B0(2);
			SetParamWord(node, 0xC, 1);
		}
		thread->DecreaseStateMessageCount();
	}

	// Purpose: paired state for method 0x59D (@0x60FE70,
	// objdump). When params[8] == 0x16, StoreMethod-
	// Information (@0x48CE10, a2 = 0) from Handler_60FC00
	// to Handler_60FD00 on this node with
	// GlobalScriptsArray[210] ([0xA3BAEC]). Decrease tail.
	static void State_60FE70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 8) == 0x16)
		{
			thread->StoreMethodInformation(&Handler_60FC00, 0, &Handler_60FD00,
				node,
				(Scriptbaked*)GlobalScriptsArray[210]);
		}
		thread->DecreaseStateMessageCount();
	}

	// Purpose: paired state for method 0x59D (@0x60FDB0,
	// objdump). When params[8] == 0x16, StoreMethod-
	// Information (@0x48CDF0, a2 = -1) from Handler_60FD00
	// to Handler_60FD00 on this node with
	// GlobalScriptsArray[210]. Decrease tail.
	static void State_60FDB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 8) == 0x16)
		{
			thread->StoreMethodInformation(&Handler_60FD00, -1, &Handler_60FD00,
				node,
				(Scriptbaked*)GlobalScriptsArray[210]);
		}
		thread->DecreaseStateMessageCount();
	}

	// Purpose: paired state for method 0x59E (@0x60FD80,
	// objdump). StoreMethodInformation (@0x48CDF0,
	// a2 = -1) from Handler_60FD00 to a null target on
	// this node with a null script. Decrease tail.
	static void State_60FD80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_60FD00, -1, nullptr,
			node,
			nullptr);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: paired state for method 0x218 (@0x60FDF0,
	// objdump). Local slot 0 (@0xA3B760 slotbase+off*4) = 1.
	// Decrease tail (jmp).
	static void State_60FDF0(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 1;
		thread->DecreaseStateMessageCount();
	}

	// Purpose: paired state for method 0x313 (@0x60FE10,
	// objdump). When local slot 0 is non-zero: local slot 1
	// = 2 and Decrease. Otherwise TriggerGlobalScript
	// (@0x86A340) 0x323 on the parent node with args
	// {0, 0}, then Decrease.
	static void State_60FE10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (thread->CurrentLocalSlot(0) != 0)
		{
			thread->CurrentLocalSlot(1) = 2;
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const parent = node ? node->m_Parent : nullptr;
		uint32_t buf[2] = { 0, 0 };
		if (parent)
			parent->TriggerGlobalScript(0x323, buf);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_Victim_Move_ctrl", "Node", false, true);
		
		inst->AddMember(0x151e, (char*)"3", 0);
		inst->AddMember(0x151f, (char*)"-1", 0);
		inst->AddMember(0x1520, (char*)"false", 0);
		inst->AddMember(0x1521, nullptr, 0);
		//  field_60 = Handler_60FC00 (native ctor store @0x60FFFB).
		inst->SetField60(&Handler_60FC00);

		//  Method registration extracted from native ctor
		//  @0x60FEB0 (6 methods in native order; AddLocal
		//  types from the DataType globals the ctor loads:
		//  [0xA3CEB8] = tINTEGER, [0xA3CEC4] = tTRUTH).
		inst->AddMethod(0x218, &Handler_60FD00, &State_60FDF0);
		inst->AddMethod(0x313, &Handler_60FD00, &State_60FE10);
		inst->AddMethod(0x59C, &Handler_60FC00, &State_60FC70);
		inst->AddMethod(0x59D, &Handler_60FC00, &State_60FE70);
		inst->AddMethod(0x59D, &Handler_60FD00, &State_60FDB0);
		inst->AddMethod(0x59E, &Handler_60FD00, &State_60FD80);

		//  Local registration (3 locals in native order).
		inst->AddLocal(&Handler_60FC00, nullptr);
		inst->AddLocal(&Handler_60FD00, tTRUTH);
		inst->AddLocal(&Handler_60FD00, tINTEGER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_Victim_Move_ctrl::Create();
