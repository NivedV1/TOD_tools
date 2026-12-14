class character_Normal_Move_ctrl : public Scriptbaked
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
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Thread handlers for character_Normal_Move_ctrl (native addresses in names).
	//  Park-shaped ports (character_root Handler_5C3060 precedent):
	//  state 0 AdjustStackSize(native Adjust) + push a second
	//  frame for this handler so the thread stays live for
	//  later dispatch; states 1/2 gate(2); other states pop
	//  (StackSize -= Adjust, PopFromCallstack); park tail
	//  state=1, sleep flags, deadline -1. The full native
	//  per-frame bodies past the park tail are NOT yet
	//  ported (see TODO census in Create()); registration
	//  + dispatch shape + thread lifetime match native.
	//  Handler native @0X55B6D0: 0 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_55B6D0(ScriptThread* thread)
	{
		const int adjustCount = 1;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_55B6D0, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X55CB50: 8 method(s), 1 local(s), AdjustStackSize(1).
	//  Purpose: field_60 idle thread for this script. State 0
	//  adjusts the 1-word frame; states 1/2 gate on 2
	//  (result 1 = stay); the shared tail sets state 1,
	//  sleep flags (bit 24 set / bit 25 clear =
	//  SetSleepFlags(true,false) @0x48CD00-clock read),
	//  reads the scene time and sets the sleep deadline
	//  -1. Other states drop the frame and pop
	//  (@0x48E470). No self-push in the native body.
	static void Handler_55CB50(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state == 0)
		{
			thread->AdjustStackSize(1);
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

	//  Handler native @0X55D760: 3 method(s), 5 local(s), AdjustStackSize(7).
	static void Handler_55D760(ScriptThread* thread)
	{
		const int adjustCount = 7;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_55D760, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X55DF70: 0 method(s), 6 local(s), AdjustStackSize(6).
	static void Handler_55DF70(ScriptThread* thread)
	{
		const int adjustCount = 6;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_55DF70, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X55F040: 2 method(s), 2 local(s), AdjustStackSize(2).
	static void Handler_55F040(ScriptThread* thread)
	{
		const int adjustCount = 2;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_55F040, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X561370: 1 method(s), 2 local(s), AdjustStackSize(4).
	static void Handler_561370(ScriptThread* thread)
	{
		const int adjustCount = 4;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_561370, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X563400: 3 method(s), 4 local(s), AdjustStackSize(8).
	static void Handler_563400(ScriptThread* thread)
	{
		const int adjustCount = 8;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_563400, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X563B10: 5 method(s), 2 local(s), AdjustStackSize(4).
	static void Handler_563B10(ScriptThread* thread)
	{
		const int adjustCount = 4;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_563B10, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X565360: 1 method(s), 4 local(s), AdjustStackSize(6).
	static void Handler_565360(ScriptThread* thread)
	{
		const int adjustCount = 6;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_565360, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X5667E0: 5 method(s), 10 local(s), AdjustStackSize(26).
	static void Handler_5667E0(ScriptThread* thread)
	{
		const int adjustCount = 26;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5667E0, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X567270: 9 method(s), 6 local(s), AdjustStackSize(9).
	static void Handler_567270(ScriptThread* thread)
	{
		const int adjustCount = 9;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_567270, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X5685F0: 7 method(s), 4 local(s), AdjustStackSize(6).
	static void Handler_5685F0(ScriptThread* thread)
	{
		const int adjustCount = 6;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5685F0, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X568960: 2 method(s), 9 local(s), AdjustStackSize(15).
	static void Handler_568960(ScriptThread* thread)
	{
		const int adjustCount = 15;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_568960, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X569D80: 6 method(s), 2 local(s), AdjustStackSize(4).
	static void Handler_569D80(ScriptThread* thread)
	{
		const int adjustCount = 4;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_569D80, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X56A170: 29 method(s), 16 local(s), AdjustStackSize(33).
	//  Purpose: Normal_Move locomotion driver. State 0
	//  allocates the slot-7 list(entity) local (ReturnNew on
	//  Global[65] list(entity) @0x4C8A50), zeroes locals
	//  19/20/21, sets local 22 = 1.0f, journals marker 0x63
	//  on the params[0x24] node, sets that node's
	//  params[0x2B4] = 1 and sends it -11 (null). The gate-1
	//  section (state 1) then: when the parent node's
	//  params[0xF4] is set, journals marker 3 on this node
	//  and sets this node's params[0x14] = 1; local 32 =
	//  (parent params[0x6C] == 0x12); journals marker 0xF on
	//  the parent and stores 0x2D into its params[0x6C];
	//  when the params[0x30] node's params[0x48] is set,
	//  sends -29 (null) to it and gates on 2; when local 32
	//  is set, sends -18 (null) to the params[0x30] node and
	//  gates on 3. Finally, when the parent params velocity
	//  (floats at +0x44/+0x48/+0x4C) is non-zero and this
	//  node's params[0x14] == 0 it sets state 4 and pushes
	//  Handler_569D80, else state 6 and Handler_5685F0
	//  (native PushToCallStack @0x48E700 with this script
	//  [0xA3B8AC] = GlobalScriptsArray[43]). States 4/5
	//  gate on 5 and 6/7 on 7 (result 1 = stay). The shared
	//  tail Deletes the slot-7 list (@0x8718D0), drops the
	//  33-word frame and pops the callstack (@0x48E470).
	//  Receivers verified from objdump (@0x56A170-0x56A4xx):
	//  node+0x40 = parent (m_Parent, cf. State_56B550).
	static void Handler_56A170(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto paramFloat = [&](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto popTail = [&]() {
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
				listType->Delete((char*)&thread->CurrentLocalSlot(7)); //  @8718D0
			for (int i = 0; i < 0x21; ++i)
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
		auto gateTail = [&](const int gateIndex) {
			if (!thread->HasSavedCallStack())
			{
				popTail();
				return;
			}
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == 1)
				return;
			popTail();
		};
		auto finish = [&]() {
			Node* const parent = node ? node->m_Parent : nullptr;
			const float vx = paramFloat(parent, 0x44);
			const float vy = paramFloat(parent, 0x48);
			const float vz = paramFloat(parent, 0x4c);
			if ((0.0f < vx * vx + vy * vy + vz * vz) && ParamWord(node, 0x14) == 0)
			{
				thread->SetCurrentStackState(4);
				thread->PushToCallStack(&Handler_569D80, 0, node, nullptr);
				return;
			}
			thread->SetCurrentStackState(6);
			thread->PushToCallStack(&Handler_5685F0, 0, node, nullptr);
		};
		if (state < 0 || state > 7)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 2:
			goto Gate2;
		case 3:
			goto Gate3;
		case 4:
		case 5:
			gateTail(5);
			return;
		case 6:
		case 7:
			gateTail(7);
			return;
		case 1:
			goto Gate1;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(0x21);
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
				listType->ReturnNew((char*)&thread->CurrentLocalSlot(7)); //  @4C8A50
		}
		thread->CurrentLocalSlot(19) = 0;
		thread->CurrentLocalSlot(20) = 0;
		thread->CurrentLocalSlot(21) = 0;
		*reinterpret_cast<float*>(&thread->CurrentLocalSlot(22)) = 1.0f;
		if (Node* const target24 = ParamNode(node, 0x24))
		{
			target24->_86B4B0(0x63);
			SetParamWord(target24, 0x2b4, 1);
		}
		SendScript(ParamNode(node, 0x24), -11, nullptr);
	Gate1:
		if (!gate(1))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (ParamWord(parent, 0xf4) != 0)
			{
				if (node)
					node->_86B4B0(3);
				SetParamWord(node, 0x14, 1);
			}
			thread->CurrentLocalSlot(32) = 0;
			if (ParamWord(parent, 0x6c) == 0x12)
				thread->CurrentLocalSlot(32) = 1;
			if (parent)
				parent->_86B4B0(0xf);
			SetParamWord(parent, 0x6c, 0x2d);
			if (ParamWord(ParamNode(node, 0x30), 0x48) != 0)
			{
				SendScript(ParamNode(node, 0x30), -29, nullptr);
				goto Gate2Entry;
			}
		}
		goto LabAfterGate2;
	Gate2:
		if (!gate(2))
			return;
		goto LabAfterGate2;
	Gate2Entry:
		if (!gate(2))
			return;
	LabAfterGate2:
		if (thread->CurrentLocalSlot(32) != 0)
		{
			SendScript(ParamNode(node, 0x30), -18, nullptr);
			goto Gate3Entry;
		}
		finish();
		return;
	Gate3:
		if (!gate(3))
			return;
		finish();
		return;
	Gate3Entry:
		if (!gate(3))
			return;
		finish();
		return;
	}

	//  Handler native @0X56B620: 2 method(s), 5 local(s), AdjustStackSize(5).
	static void Handler_56B620(ScriptThread* thread)
	{
		const int adjustCount = 5;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_56B620, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X56BE20: 8 method(s), 5 local(s), AdjustStackSize(13).
	static void Handler_56BE20(ScriptThread* thread)
	{
		const int adjustCount = 13;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_56BE20, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X56C0A0: 4 method(s), 12 local(s), AdjustStackSize(30).
	static void Handler_56C0A0(ScriptThread* thread)
	{
		const int adjustCount = 30;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_56C0A0, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X56DB10: 2 method(s), 11 local(s), AdjustStackSize(25).
	static void Handler_56DB10(ScriptThread* thread)
	{
		const int adjustCount = 25;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_56DB10, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0X56EE80: 2 method(s), 11 local(s), AdjustStackSize(25).
	static void Handler_56EE80(ScriptThread* thread)
	{
		const int adjustCount = 25;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_56EE80, 0, ScriptThread::CurrentScriptNode, nullptr);
			break;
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
		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Paired method states (native addresses in names) are
	//  DecreaseStateMessageCount stubs preserving dispatch;
	//  bodies not yet ported (see TODO census in Create()).
	static void State_55CD30(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55CBD0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55CCD0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_565C90(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_562890(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55CE00(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56A670(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_566790(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55E890(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_562CD0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55DF50(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5683F0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5703E0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56D9A0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55CF70(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55D710(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55DF00(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55CF20(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_562940(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5628E0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56B2B0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56B400(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56AFC0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56B160(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55FAD0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55FBD0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55EA20(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_568480(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_568390(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5683C0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5623E0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5629D0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55CEC0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56DA00(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_570260(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_570320(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_570500(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56D860(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_570000(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_563AD0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_563DD0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56C040(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56D910(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56A4F0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55FB90(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_562360(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55E860(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55F630(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5659E0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_565210(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5624D0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5652A0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5658A0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55FB50(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_562380(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56D950(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55E600(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55FC80(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_561C60(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_563E20(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5701F0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55F670(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_561EA0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_565CC0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55FBB0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5688C0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_562D90(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_570180(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_570110(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_568350(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_562300(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56AE50(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56ED20(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56ED70(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56FF60(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_568440(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56A110(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56DAC0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56C070(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56ADE0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_562B00(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55CE80(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_561E50(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56FFB0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56AEE0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_562470(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_56AD70(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5705B0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55CF90(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_55D370(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	// Native 0x56EDC0 (method id 0x64C, thread Handler_55D760),
	// 0x56EDC0-0x56EE70 ret (objdump). Purpose: send -3 with
	// buf {1, 0.1f ([0x9B38F4]), 0} to the params[0x40] node's
	// params[0x9C] node (saved bail -> Decrease); when
	// params[0x40] node's params[0x24] word != 0: Trigger
	// 0x337 on that node (saved bail); when params[0x3C] word
	// != 0: send -132 (null) to params[0x3C] node (saved
	// bail); StoreMethodInformation via 0x48CDF0
	// (Handler_55D760, -1, Handler_569D80, node,
	// GlobalScriptsArray[43] [0xA3B8AC]). Decrease tail.
	static void State_56EDC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		{
			const float tenth = 0.1f;
			uint32_t buf[3] = { 1, *reinterpret_cast<const uint32_t*>(&tenth), 0 };
			SendScript(ParamNode(ParamNode(node, 0x40), 0x9c), -3, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (ParamWord(ParamNode(node, 0x40), 0x24) != 0)
		{
			if (Node* const target = ParamNode(ParamNode(node, 0x40), 0x24))
				target->TriggerGlobalScript(0x337, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (ParamWord(node, 0x3c) != 0)
		{
			SendScript(ParamNode(node, 0x3c), -132, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		thread->StoreMethodInformation(&Handler_55D760, -1, &Handler_569D80,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[43]);
		thread->DecreaseStateMessageCount();
	}

	// Native 0x56B550 (method id 0x313, thread Handler_563400),
	// 0x56B550-0x56B613 ret (objdump). Purpose: send -11
	// (null) to params[0x24] node (saved bail); marker(0x4A)
	// on it; its params[0x248]=1; MotionLayer::
	// SetUpdateAbsolute(false) (@0x5230B0) on the parent node
	// (dynamic_cast guard: native writes the parent's +0x184
	// bool; the port parent is the Character node, not a
	// MotionLayer, so the call is skipped unless it is one);
	// _86A250(0x5E, {Cache params[0x6DC] word, -1}) on the
	// parent node (saved bail); send -14 {0} to params[0x24]
	// node (saved bail); StoreMethodInformation via
	// 0x48CDF0 (Handler_563400, -1, Handler_56A170, node,
	// GlobalScriptsArray[43]). Decrease tail.
	static void State_56B550(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript(ParamNode(node, 0x24), -11, nullptr);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (Node* const target = ParamNode(node, 0x24))
		{
			target->_86B4B0(0x4a);
			SetParamWord(target, 0x248, 1);
		}
		Node* const parent = node ? node->m_Parent : nullptr;
		if (parent)
		{
			if (auto* const motion = dynamic_cast<MotionLayer*>(parent))
				motion->SetUpdateAbsolute(false);
		}
		{
			uint32_t buf[2] = { ParamWord(CacheScriptNode, 0x6dc), 0xffffffff };
			if (parent)
				parent->_86A250(0x5e, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[1] = { 0 };
			SendScript(ParamNode(node, 0x24), -14, buf);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->StoreMethodInformation(&Handler_563400, -1, &Handler_56A170,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[43]);
		thread->DecreaseStateMessageCount();
	}

	static void State_562A30(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_562BA0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_562C10(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_562C70(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_562D30(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5650F0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5659C0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_Normal_Move_ctrl", "Node", false, true);
		
		inst->AddMember(0x151e, (char*)"0", 0);
		inst->AddMember(0x151f, (char*)"-1", 0);
		inst->AddMember(0x1520, (char*)"false", 0);
		inst->AddMember(0x1648, (char*)"false", 0);
		inst->AddMember(0x1649, (char*)"false", 0);
		inst->AddMember(0x164a, (char*)"false", 0);
		inst->AddMember(0x164b, (char*)"0", 0);
		inst->AddMember(0x1532, nullptr, 0);
		inst->AddMember(0x1557, nullptr, 0);
		inst->AddMember(0x164c, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x164d, nullptr, 0);
		inst->AddMember(0x164e, nullptr, 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0x164f, (char*)"false", 0);
		inst->AddMember(0x1650, (char*)"false", 0);
		inst->AddMember(0x1651, nullptr, 0);
		inst->AddMember(0x1652, (char*)"false", 0);
		inst->AddMember(0x1653, nullptr, 0);
		inst->AddMember(0x1654, nullptr, 0);
		inst->AddMember(0x13cb, (char*)"70.000000", 0);
		inst->AddMember(0x13cc, (char*)"25.000000", 0);
		inst->AddMember(0x13cd, (char*)"45.000000", 0);
		inst->AddMember(0x1655, nullptr, 0);
		inst->AddMember(0x1656, nullptr, 0);
		inst->AddMember(0x1657, nullptr, 0);
		inst->AddMember(0x1658, nullptr, 0);
		inst->AddMember(0x1659, (char*)"false", 0);
		//  field_60 = Handler_55CB50 (native ctor store).
		inst->SetField60(&Handler_55CB50);

		//  Method registration extracted from native ctor
		//  (99 methods; park handlers + stub states above).
		inst->AddMethod(0x11E, &Handler_55CB50, &State_55CD30);
		inst->AddMethod(0x13A, &Handler_55CB50, &State_55CBD0);
		inst->AddMethod(0x13C, &Handler_55CB50, &State_55CCD0);
		inst->AddMethod(0x218, &Handler_56BE20, &State_565C90);
		inst->AddMethod(0x218, &Handler_56A170, &State_562890);
		inst->AddMethod(0x21B, &Handler_55CB50, &State_55CE00);
		inst->AddMethod(0x250, &Handler_56A170, &State_56A670);
		inst->AddMethod(0x2E5, &Handler_55CB50, &State_566790);
		inst->AddMethod(0x2ED, &Handler_567270, &State_55E890);
		inst->AddMethod(0x2F0, &Handler_56A170, &State_562CD0);
		inst->AddMethod(0x313, &Handler_56EE80, &State_55DF50);
		inst->AddMethod(0x313, &Handler_567270, &State_5683F0);
		inst->AddMethod(0x313, &Handler_563400, &State_56B550);
		inst->AddMethod(0x313, &Handler_563B10, &State_5703E0);
		inst->AddMethod(0x313, &Handler_56C0A0, &State_56D9A0);
		inst->AddMethod(0x313, &Handler_5667E0, &State_55CF70);
		inst->AddMethod(0x3EF, &Handler_56DB10, &State_55D710);
		inst->AddMethod(0x3EF, &Handler_55D760, &State_55DF00);
		inst->AddMethod(0x3EF, &Handler_5667E0, &State_55CF20);
		inst->AddMethod(0x409, &Handler_56A170, &State_562940);
		inst->AddMethod(0x40A, &Handler_56A170, &State_5628E0);
		inst->AddMethod(0x40B, &Handler_56A170, &State_56B2B0);
		inst->AddMethod(0x40C, &Handler_56A170, &State_56B400);
		inst->AddMethod(0x40D, &Handler_56A170, &State_56AFC0);
		inst->AddMethod(0x40E, &Handler_56A170, &State_56B160);
		inst->AddMethod(0x413, &Handler_5685F0, &State_55FAD0);
		inst->AddMethod(0x413, &Handler_568960, &State_55FBD0);
		inst->AddMethod(0x41D, &Handler_567270, &State_55EA20);
		inst->AddMethod(0x41E, &Handler_55F040, &State_568480);
		inst->AddMethod(0x583, &Handler_567270, &State_568390);
		inst->AddMethod(0x586, &Handler_567270, &State_5683C0);
		inst->AddMethod(0x588, &Handler_56A170, &State_5623E0);
		inst->AddMethod(0x58A, &Handler_56A170, &State_5629D0);
		inst->AddMethod(0x59C, &Handler_55CB50, &State_55CEC0);
		inst->AddMethod(0x59D, &Handler_55CB50, &State_56DA00);
		inst->AddMethod(0x59D, &Handler_563400, &State_570260);
		inst->AddMethod(0x59D, &Handler_563B10, &State_570320);
		inst->AddMethod(0x59D, &Handler_56BE20, &State_570500);
		inst->AddMethod(0x59D, &Handler_56C0A0, &State_56D860);
		inst->AddMethod(0x59D, &Handler_56A170, &State_570000);
		inst->AddMethod(0x59E, &Handler_563400, &State_563AD0);
		inst->AddMethod(0x59E, &Handler_563B10, &State_563DD0);
		inst->AddMethod(0x59E, &Handler_56BE20, &State_56C040);
		inst->AddMethod(0x59E, &Handler_56C0A0, &State_56D910);
		inst->AddMethod(0x59E, &Handler_56A170, &State_56A4F0);
		inst->AddMethod(0x5AA, &Handler_5685F0, &State_55FB90);
		inst->AddMethod(0x5AA, &Handler_569D80, &State_562360);
		inst->AddMethod(0x5AD, &Handler_567270, &State_55E860);
		inst->AddMethod(0x5AD, &Handler_55F040, &State_55F630);
		inst->AddMethod(0x5AE, &Handler_56BE20, &State_5659E0);
		inst->AddMethod(0x5AE, &Handler_56B620, &State_565210);
		inst->AddMethod(0x5AE, &Handler_56A170, &State_5624D0);
		inst->AddMethod(0x5AF, &Handler_56B620, &State_5652A0);
		inst->AddMethod(0x5AF, &Handler_565360, &State_5658A0);
		inst->AddMethod(0x5B0, &Handler_5685F0, &State_55FB50);
		inst->AddMethod(0x5B0, &Handler_569D80, &State_562380);
		inst->AddMethod(0x5B0, &Handler_56C0A0, &State_56D950);
		inst->AddMethod(0x5B1, &Handler_567270, &State_55E600);
		inst->AddMethod(0x5B1, &Handler_568960, &State_55FC80);
		inst->AddMethod(0x5B1, &Handler_561370, &State_561C60);
		inst->AddMethod(0x5B1, &Handler_563B10, &State_563E20);
		inst->AddMethod(0x5B6, &Handler_56A170, &State_5701F0);
		inst->AddMethod(0x5BD, &Handler_5685F0, &State_55F670);
		inst->AddMethod(0x5BD, &Handler_569D80, &State_561EA0);
		inst->AddMethod(0x5BD, &Handler_56BE20, &State_565CC0);
		inst->AddMethod(0x5DB, &Handler_5685F0, &State_55FBB0);
		inst->AddMethod(0x5DD, &Handler_5685F0, &State_5688C0);
		inst->AddMethod(0x5DF, &Handler_56A170, &State_562D90);
		inst->AddMethod(0x5E0, &Handler_56A170, &State_570180);
		inst->AddMethod(0x5E3, &Handler_56A170, &State_570110);
		inst->AddMethod(0x5EA, &Handler_567270, &State_568350);
		inst->AddMethod(0x5EA, &Handler_569D80, &State_562300);
		inst->AddMethod(0x5EF, &Handler_56A170, &State_56AE50);
		inst->AddMethod(0x5F7, &Handler_56DB10, &State_56ED20);
		inst->AddMethod(0x5F7, &Handler_55D760, &State_56ED70);
		inst->AddMethod(0x5F7, &Handler_56EE80, &State_56FF60);
		inst->AddMethod(0x5F7, &Handler_567270, &State_568440);
		inst->AddMethod(0x5F7, &Handler_569D80, &State_56A110);
		inst->AddMethod(0x5F7, &Handler_5667E0, &State_56DAC0);
		inst->AddMethod(0x60F, &Handler_56BE20, &State_56C070);
		inst->AddMethod(0x60F, &Handler_56A170, &State_56ADE0);
		inst->AddMethod(0x612, &Handler_56A170, &State_562B00);
		inst->AddMethod(0x624, &Handler_55CB50, &State_55CE80);
		inst->AddMethod(0x63D, &Handler_569D80, &State_561E50);
		inst->AddMethod(0x642, &Handler_5685F0, &State_56FFB0);
		inst->AddMethod(0x644, &Handler_56A170, &State_56AEE0);
		inst->AddMethod(0x645, &Handler_56A170, &State_562470);
		inst->AddMethod(0x647, &Handler_56A170, &State_56AD70);
		inst->AddMethod(0x649, &Handler_56BE20, &State_5705B0);
		inst->AddMethod(0x64A, &Handler_5667E0, &State_55CF90);
		inst->AddMethod(0x64B, &Handler_5667E0, &State_55D370);
		inst->AddMethod(0x64C, &Handler_55D760, &State_56EDC0);
		inst->AddMethod(0x64D, &Handler_56A170, &State_562A30);
		inst->AddMethod(0x64E, &Handler_56A170, &State_562BA0);
		inst->AddMethod(0x64F, &Handler_56A170, &State_562C10);
		inst->AddMethod(0x650, &Handler_56A170, &State_562C70);
		inst->AddMethod(0x651, &Handler_56A170, &State_562D30);
		inst->AddMethod(0x652, &Handler_563B10, &State_5650F0);
		inst->AddMethod(0x653, &Handler_56BE20, &State_5659C0);

		//  Local registration (118 locals in native order).
		inst->AddLocal(&Handler_55CB50, tINTEGER);
		inst->AddLocal(&Handler_5667E0, tTRUTH);
		inst->AddLocal(&Handler_5667E0, tEntity);
		inst->AddLocal(&Handler_5667E0, tVECTOR);
		inst->AddLocal(&Handler_5667E0, tQUATERNION);
		inst->AddLocal(&Handler_5667E0, tNUMBER);
		inst->AddLocal(&Handler_5667E0, tQUATERNION);
		inst->AddLocal(&Handler_5667E0, tVECTOR);
		inst->AddLocal(&Handler_5667E0, tVECTOR);
		inst->AddLocal(&Handler_5667E0, tVECTOR);
		inst->AddLocal(&Handler_5667E0, tVECTOR);
		inst->AddLocal(&Handler_56DB10, tVECTOR);
		inst->AddLocal(&Handler_56DB10, tVECTOR);
		inst->AddLocal(&Handler_56DB10, tQUATERNION);
		inst->AddLocal(&Handler_56DB10, tINTEGER);
		inst->AddLocal(&Handler_56DB10, tINTEGER);
		inst->AddLocal(&Handler_56DB10, tINTEGER);
		inst->AddLocal(&Handler_56DB10, tNUMBER);
		inst->AddLocal(&Handler_56DB10, tQUATERNION);
		inst->AddLocal(&Handler_56DB10, tVECTOR);
		inst->AddLocal(&Handler_56DB10, tVECTOR);
		inst->AddLocal(&Handler_56DB10, tNUMBER);
		inst->AddLocal(&Handler_55D760, tINTEGER);
		inst->AddLocal(&Handler_55D760, tEntity);
		inst->AddLocal(&Handler_55D760, tVECTOR);
		inst->AddLocal(&Handler_55D760, tTRUTH);
		inst->AddLocal(&Handler_55D760, tNUMBER);
		inst->AddLocal(&Handler_56EE80, tVECTOR);
		inst->AddLocal(&Handler_56EE80, tEntity);
		inst->AddLocal(&Handler_56EE80, tINTEGER);
		inst->AddLocal(&Handler_56EE80, tINTEGER);
		inst->AddLocal(&Handler_56EE80, tINTEGER);
		inst->AddLocal(&Handler_56EE80, tINTEGER);
		inst->AddLocal(&Handler_56EE80, tQUATERNION);
		inst->AddLocal(&Handler_56EE80, tVECTOR);
		inst->AddLocal(&Handler_56EE80, tVECTOR);
		inst->AddLocal(&Handler_56EE80, tVECTOR);
		inst->AddLocal(&Handler_56EE80, tQUATERNION);
		inst->AddLocal(&Handler_55B6D0, nullptr);
		inst->AddLocal(&Handler_55DF70, tINTEGER);
		inst->AddLocal(&Handler_55DF70, tINTEGER);
		inst->AddLocal(&Handler_55DF70, tINTEGER);
		inst->AddLocal(&Handler_55DF70, tTRUTH);
		inst->AddLocal(&Handler_55DF70, tTRUTH);
		inst->AddLocal(&Handler_55DF70, tINTEGER);
		inst->AddLocal(&Handler_567270, tQUATERNION);
		inst->AddLocal(&Handler_567270, tINTEGER);
		inst->AddLocal(&Handler_567270, tINTEGER);
		inst->AddLocal(&Handler_567270, tTRUTH);
		inst->AddLocal(&Handler_567270, tINTEGER);
		inst->AddLocal(&Handler_567270, tINTEGER);
		inst->AddLocal(&Handler_55F040, tNUMBER);
		inst->AddLocal(&Handler_55F040, tINTEGER);
		inst->AddLocal(&Handler_5685F0, tVECTOR);
		inst->AddLocal(&Handler_5685F0, tINTEGER);
		inst->AddLocal(&Handler_5685F0, tTRUTH);
		inst->AddLocal(&Handler_5685F0, tINTEGER);
		inst->AddLocal(&Handler_568960, tVECTOR);
		inst->AddLocal(&Handler_568960, tINTEGER);
		inst->AddLocal(&Handler_568960, tNUMBER);
		inst->AddLocal(&Handler_568960, tTRUTH);
		inst->AddLocal(&Handler_568960, tNUMBER);
		inst->AddLocal(&Handler_568960, tTRUTH);
		inst->AddLocal(&Handler_568960, tVECTOR);
		inst->AddLocal(&Handler_568960, tVECTOR);
		inst->AddLocal(&Handler_568960, tTRUTH);
		inst->AddLocal(&Handler_561370, tTRUTH);
		inst->AddLocal(&Handler_561370, tVECTOR);
		inst->AddLocal(&Handler_569D80, tVECTOR);
		inst->AddLocal(&Handler_569D80, tTRUTH);
		inst->AddLocal(&Handler_56A170, tINTEGER);
		inst->AddLocal(&Handler_56A170, tVECTOR);
		inst->AddLocal(&Handler_56A170, tVECTOR);
		inst->AddLocal(&Handler_56A170, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_56A170, tEntity);
		inst->AddLocal(&Handler_56A170, tEntity);
		inst->AddLocal(&Handler_56A170, tINTEGER);
		inst->AddLocal(&Handler_56A170, tTRUTH);
		inst->AddLocal(&Handler_56A170, tVECTOR);
		inst->AddLocal(&Handler_56A170, tVECTOR);
		inst->AddLocal(&Handler_56A170, tINTEGER);
		inst->AddLocal(&Handler_56A170, tQUATERNION);
		inst->AddLocal(&Handler_56A170, tVECTOR);
		inst->AddLocal(&Handler_56A170, tVECTOR);
		inst->AddLocal(&Handler_56A170, tVECTOR);
		inst->AddLocal(&Handler_56A170, tTRUTH);
		inst->AddLocal(&Handler_563400, tEntity);
		inst->AddLocal(&Handler_563400, tVECTOR);
		inst->AddLocal(&Handler_563400, tVECTOR);
		inst->AddLocal(&Handler_563400, tNUMBER);
		inst->AddLocal(&Handler_563B10, tVECTOR);
		inst->AddLocal(&Handler_563B10, tEntity);
		inst->AddLocal(&Handler_56B620, tINTEGER);
		inst->AddLocal(&Handler_56B620, tEntity);
		inst->AddLocal(&Handler_56B620, tNUMBER);
		inst->AddLocal(&Handler_56B620, tNUMBER);
		inst->AddLocal(&Handler_56B620, tEntity);
		inst->AddLocal(&Handler_565360, tVECTOR);
		inst->AddLocal(&Handler_565360, tEntity);
		inst->AddLocal(&Handler_565360, tNUMBER);
		inst->AddLocal(&Handler_565360, tEntity);
		inst->AddLocal(&Handler_56BE20, tVECTOR);
		inst->AddLocal(&Handler_56BE20, tVECTOR);
		inst->AddLocal(&Handler_56BE20, tEntity);
		inst->AddLocal(&Handler_56BE20, tVECTOR);
		inst->AddLocal(&Handler_56BE20, tVECTOR);
		inst->AddLocal(&Handler_56C0A0, tTRUTH);
		inst->AddLocal(&Handler_56C0A0, tTRUTH);
		inst->AddLocal(&Handler_56C0A0, tEntity);
		inst->AddLocal(&Handler_56C0A0, tTRUTH);
		inst->AddLocal(&Handler_56C0A0, tEntity);
		inst->AddLocal(&Handler_56C0A0, tQUATERNION);
		inst->AddLocal(&Handler_56C0A0, tQUATERNION);
		inst->AddLocal(&Handler_56C0A0, tQUATERNION);
		inst->AddLocal(&Handler_56C0A0, tQUATERNION);
		inst->AddLocal(&Handler_56C0A0, tQUATERNION);
		inst->AddLocal(&Handler_56C0A0, tQUATERNION);
		inst->AddLocal(&Handler_56C0A0, tNUMBER);
		//  TODO: port 20 thread-handler bodies and 99 paired
		//  states (native addresses in the Handler_/State_ names
		//  above; AdjustStackSize values are the native state-0
		//  pushes where recorded in the comments). Registration
		//  landed first (character_root precedent): dispatch and
		//  thread lifetime now match native; bodies are the
		//  remaining work (all plaintext-portable per census).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_Normal_Move_ctrl::Create();