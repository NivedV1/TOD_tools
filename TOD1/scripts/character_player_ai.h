class character_player_ai : public Scriptbaked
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
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Thread handlers for character_player_ai (native addresses in names).
	//  Park-shaped ports (character_root Handler_5C3060 precedent):
	//  state 0 AdjustStackSize(native Adjust) + push a second
	//  frame for this handler so the thread stays live for
	//  later dispatch; states 1/2 gate(2); other states pop
	//  (StackSize -= Adjust, PopFromCallstack); park tail
	//  state=1, sleep flags, deadline -1. The full native
	//  per-frame bodies past the park tail are NOT yet
	//  ported (see TODO census in Create()); registration
	//  + dispatch shape + thread lifetime match native.
	//  Handler native @0X5AB0E0: 1 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5AB0E0(ScriptThread* thread)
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
			thread->PushToCallStack(&Handler_5AB0E0, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Handler native @0X5AB130: 1 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5AB130(ScriptThread* thread)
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
			thread->PushToCallStack(&Handler_5AB130, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Handler native @0X5AB1A0: 3 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5AB1A0(ScriptThread* thread)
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
			thread->PushToCallStack(&Handler_5AB1A0, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Handler native @0X5ABFB0: 2 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5ABFB0(ScriptThread* thread)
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
			thread->PushToCallStack(&Handler_5ABFB0, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Handler native @0X5AC8D0: 0 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5AC8D0(ScriptThread* thread)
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
			thread->PushToCallStack(&Handler_5AC8D0, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Handler native @0X5ACE10: 10 method(s), 1 local(s), AdjustStackSize(1).
	//  Purpose: field_60 idle thread for this script. State 0
	//  adjusts the 1-word frame; states 1/2 gate on 2
	//  (result 1 = stay); the shared tail sets state 1,
	//  sleep flags (bit 24 set / bit 25 clear =
	//  SetSleepFlags(true,false) @0x48CD00-clock read),
	//  reads the scene time and sets the sleep deadline
	//  -1. Other states drop the frame and pop
	//  (@0x48E470). No self-push in the native body.
	static void Handler_5ACE10(ScriptThread* thread)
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

	//  Handler native @0X5AD2D0: 1 method(s), 1 local(s), AdjustStackSize(1).
	static void Handler_5AD2D0(ScriptThread* thread)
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
			thread->PushToCallStack(&Handler_5AD2D0, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Handler native @0X5ADF40: 5 method(s), 1 local(s), AdjustStackSize(1).
	static void Handler_5ADF40(ScriptThread* thread)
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
			thread->PushToCallStack(&Handler_5ADF40, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Handler native @0X5AE260: 9 method(s), 13 local(s), AdjustStackSize(33).
	static void Handler_5AE260(ScriptThread* thread)
	{
		const int adjustCount = 33;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5AE260, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Handler native @0X5B0010: 7 method(s), 4 local(s), AdjustStackSize(4).
	static void Handler_5B0010(ScriptThread* thread)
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
			thread->PushToCallStack(&Handler_5B0010, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Handler native @0X5B03A0: 3 method(s), 3 local(s), AdjustStackSize(5).
	static void Handler_5B03A0(ScriptThread* thread)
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
			thread->PushToCallStack(&Handler_5B03A0, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Handler native @0X5B1060: 4 method(s), 2 local(s), AdjustStackSize(4).
	static void Handler_5B1060(ScriptThread* thread)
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
			thread->PushToCallStack(&Handler_5B1060, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Handler native @0X5B1C30: 9 method(s), 6 local(s), AdjustStackSize(6).
	static void Handler_5B1C30(ScriptThread* thread)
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
			thread->PushToCallStack(&Handler_5B1C30, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Handler native @0X5B27F0: 0 method(s), 1 local(s), AdjustStackSize(1).
	static void Handler_5B27F0(ScriptThread* thread)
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
			thread->PushToCallStack(&Handler_5B27F0, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Handler native @0X5B2DB0: 4 method(s), 1 local(s), AdjustStackSize(3).
	static void Handler_5B2DB0(ScriptThread* thread)
	{
		const int adjustCount = 3;
		auto popTail = [&]() {
			for (int i = 0; i < adjustCount; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(adjustCount);
			thread->PushToCallStack(&Handler_5B2DB0, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Purpose: VM pair helper @0x62E110: clear the target
	//  node's Disable bit via SetFlags(flags & 0xFFE)
	//  unless the CommonScriptNode parameter at +0x88 is
	//  set (master_control_load_ctrl Helper_62E110 copy).
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || ParamWord(CommonScriptNode, 0x88) != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target || !IsRegisteredNode(target))
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: float sine polynomial (@0x465AA0, callee-free
	//  leaf; bird_aictrl/camera_system copies).
	static float Helper_465AA0(float x)
	{
		int sign = (x < 0.0f) ? -1 : 1;
		const float ax = (x < 0.0f) ? -x : x;
		if (ax > 210828720.0f)
			return 0.0f;
		const float scaled = ax * 0.31830987334251404f + 0.5f;
		const int q = (scaled == scaled) ? (int)scaled : (-2147483647 - 1);
		if (q & 1)
			sign = -sign;
		const float r = ax - (float)q * 3.1415927410125732f;
		if (r > -0.0001726334885461256f && r < 0.0001726334885461256f)
			return (float)sign * r;
		const float r2 = r * r;
		float p = r2 * 2.6019031338364584e-06f;
		p = p - 0.00019807417993433774f;
		p = p * r2;
		p = p + 0.008333025500178337f;
		p = p * r2;
		p = p - 0.16666656732559204f;
		p = p * r2;
		p = p + 1.0f;
		p = p * r;
		return (float)sign * p;
	}

	//  Purpose: float cosine (@0x4659A0): sinf(x + pi/2)
	//  via the sine leaf above.
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Handler native @0X5B3690: 4 method(s), 16 local(s), AdjustStackSize(19).
	//  Purpose: player_ai character setup chain (states
	//  0..0x13). State 0 inits locals (8/9/10 = 0, 11 =
	//  1.0f, 4 = 25.0f bits, 5 = Cache274 params+4 word,
	//  0/1/2/3/7/13/14 = 0), journals marker 0x3F on this
	//  node, stores 0x1C to params[0x140], sends -67
	//  {parent word} to the Cache254 params[0x3C] node.
	//  Gates 1..0x11 then step the chain: -8/-9 to the
	//  parent params[0x70] node; -36 {1,0x22} to
	//  params[0x118]; -3 {7,20.0f,0} to the parent
	//  params[0x9C] node; poll prop 2 on the Cache264
	//  params[0x20] node, TriggerGlobalScript(0x288) on a
	//  non-zero result (re-poll first); -36 to
	//  params[0x12C]; -5 to the Cache264 node; Cache =
	//  Common node + Helper_62E110 on the Cache264
	//  params[0x24] word; marker 2 + params[0x18] = 0xB on
	//  the parent; -5 to params[0x128]; -6 {2.0f,10.0f,
	//  1.0f,2} to params[0x128]; -17 {params128 +0x70/74/
	//  78 floats, 2} to params[0x128]; -10 {5.0f,2} to
	//  params[0x128]; -11 {params128 +0x10..1C words,2}
	//  to params[0x128]. Gate 0x10 computes slot 12 =
	//  params128[0x78] - 2.0 and rotates the params128
	//  +0x10 quat by cos/sin(-0.25) into locals 8-11,
	//  journals marker 0x1F9 on the Common node, clears
	//  Common params[0x864] and sends -37 to the Cache254
	//  node. Gate 0x11 pass (or states 0x12/0x13) sets
	//  state 0x12 and sleeps -1 (@0x48F2E0). Any gate
	//  result -1 drops the 19-word frame and pops
	//  (@0x48E470). Receivers verified from objdump
	//  (@0x5B3690-0x5B3Fxx); node+0x40 = parent.
	static void Handler_5B3690(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto slotF = [&](const int index) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto paramFloat = [&](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto popTail = [&]() {
			for (int i = 0; i < 0x13; ++i)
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
		auto pollProp2 = [&]() -> uint32_t {
			uint32_t word = 0;
			PollEntityProp_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x20), 2, word);
			return word;
		};
		if (state < 0 || state > 0x13)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1: goto Gate1;
		case 4: goto Gate4;
		case 5: goto Gate5;
		case 6: goto Gate6;
		case 7: goto Gate7;
		case 8: goto Gate8;
		case 9: goto Gate9;
		case 0xa: goto Gate10;
		case 0xb: goto Gate11;
		case 0xc: goto Gate12;
		case 0xd: goto Gate13;
		case 0xe: goto Gate14;
		case 0xf: goto Gate15;
		case 0x10: goto Gate16;
		case 0x11: goto Gate17;
		case 0x12:
		case 0x13:
			if (!gate(0x13))
				return;
			goto TailSleep;
		case 0:
			break;
		default:
			popTail();
			return;
		}
		// State 0 body.
		thread->AdjustStackSize(0x13);
		thread->CurrentLocalSlot(8) = 0;
		thread->CurrentLocalSlot(9) = 0;
		thread->CurrentLocalSlot(10) = 0;
		slotF(11) = 1.0f;
		if (node)
			node->_86B4B0(0x3f);
		SetParamWord(node, 0x140, 0x1c);
		thread->CurrentLocalSlot(0) = 0;
		thread->CurrentLocalSlot(4) = (int)0x41c80000; //  25.0f bits
		thread->CurrentLocalSlot(1) = 0;
		thread->CurrentLocalSlot(2) = 0;
		thread->CurrentLocalSlot(3) = 0;
		thread->CurrentLocalSlot(5) = (int)ParamWord(ParamNode(CacheScriptNode, 0x274), 4);
		thread->CurrentLocalSlot(7) = 0;
		thread->CurrentLocalSlot(13) = 0;
		thread->CurrentLocalSlot(14) = 0;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			uint32_t buf[1] = { (uint32_t)(uintptr_t)parent };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -67, buf);
		}
	Gate1:
		if (!gate(1))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			SendScript(ParamNode(parent, 0x70), -8, nullptr);
		}
	Gate4:
		if (!gate(4))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			SendScript(ParamNode(parent, 0x70), -9, nullptr);
		}
	Gate5:
		if (!gate(5))
			return;
		{
			uint32_t buf[2] = { 1, 0x22 };
			SendScript(ParamNode(node, 0x118), -36, buf);
		}
	Gate6:
		if (!gate(6))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			const float twenty = 20.0f;
			uint32_t buf[3] = { 7, *reinterpret_cast<const uint32_t*>(&twenty), 0 };
			SendScript(ParamNode(parent, 0x9c), -3, buf);
		}
	Gate7:
		if (!gate(7))
			return;
		if (pollProp2() != 0)
		{
			const uint32_t word = pollProp2();
			Node* const target = (Node*)(uintptr_t)word;
			if (target && IsRegisteredNode(target))
				target->TriggerGlobalScript(0x288, nullptr);
			goto Gate8Entry;
		}
		goto LabSend36;
	Gate8:
		goto Gate8Entry;
	Gate8Entry:
		if (!gate(8))
			return;
	LabSend36:
		SendScript(ParamNode(node, 0x12c), -36, nullptr);
	Gate9:
		if (!gate(9))
			return;
		SendScript(ParamNode(CacheScriptNode, 0x264), -5, nullptr);
	Gate10:
		if (!gate(10))
			return;
		{
			int slotWord = (int)ParamWord(ParamNode(CacheScriptNode, 0x264), 0x24);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slotWord);
		}
	Gate11:
		if (!gate(11))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			if (parent)
				parent->_86B4B0(2);
			SetParamWord(parent, 0x18, 0xb);
		}
		SendScript(ParamNode(node, 0x128), -5, nullptr);
	Gate12:
		if (!gate(12))
			return;
		{
			const float two = 2.0f;
			const float ten = 10.0f;
			const float one = 1.0f;
			uint32_t buf[4] = {
				*reinterpret_cast<const uint32_t*>(&two),
				*reinterpret_cast<const uint32_t*>(&ten),
				*reinterpret_cast<const uint32_t*>(&one),
				2,
			};
			SendScript(ParamNode(node, 0x128), -6, buf);
		}
	Gate13:
		if (!gate(13))
			return;
		{
			Node* const target128 = ParamNode(node, 0x128);
			uint32_t buf[4] = {
				ParamWord(target128, 0x70),
				ParamWord(target128, 0x74),
				ParamWord(target128, 0x78),
				2,
			};
			SendScript(target128, -17, buf);
		}
	Gate14:
		if (!gate(14))
			return;
		{
			const float five = 5.0f;
			uint32_t buf[2] = { *reinterpret_cast<const uint32_t*>(&five), 2 };
			SendScript(ParamNode(node, 0x128), -10, buf);
		}
	Gate15:
		if (!gate(15))
			return;
		{
			Node* const target128 = ParamNode(node, 0x128);
			uint32_t buf[5] = {
				ParamWord(target128, 0x10),
				ParamWord(target128, 0x14),
				ParamWord(target128, 0x18),
				ParamWord(target128, 0x1c),
				2,
			};
			SendScript(target128, -11, buf);
		}
	Gate16:
		if (!gate(16))
			return;
		{
			Node* const target128 = ParamNode(node, 0x128);
			const float a = paramFloat(target128, 0x10);
			const float b = paramFloat(target128, 0x14);
			const float c = paramFloat(target128, 0x18);
			const float d = paramFloat(target128, 0x1c);
			slotF(12) = paramFloat(target128, 0x78) - 2.0f;
			const float cosT = Helper_4659A0(-0.25f);
			const float sinT = Helper_465AA0(-0.25f);
			slotF(8) = cosT * a + d * sinT;
			slotF(9) = cosT * b - c * sinT;
			slotF(10) = cosT * c + b * sinT;
			slotF(11) = cosT * d - a * sinT;
		}
		if (CommonScriptNode)
			CommonScriptNode->_86B4B0(0x1f9);
		SetParamWord(CommonScriptNode, 0x864, 0);
		SendScript(ParamNode(CacheScriptNode, 0x254), -37, nullptr);
	Gate17:
		if (!gate(17))
			return;
	TailSleep:
		thread->SetCurrentStackState(0x12);
		thread->SetSleepTime(-1.0f, false);
		return;
	}

	//  Handler native @0X5B46B0: 2 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5B46B0(ScriptThread* thread)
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
			thread->PushToCallStack(&Handler_5B46B0, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Handler native @0X5B4D10: 1 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5B4D10(ScriptThread* thread)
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
			thread->PushToCallStack(&Handler_5B4D10, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Handler native @0X5B5230: 5 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5B5230(ScriptThread* thread)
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
			thread->PushToCallStack(&Handler_5B5230, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Handler native @0X5B54A0: 1 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5B54A0(ScriptThread* thread)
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
			thread->PushToCallStack(&Handler_5B54A0, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Handler native @0X5B5950: 7 method(s), 1 local(s), AdjustStackSize(1).
	static void Handler_5B5950(ScriptThread* thread)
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
			thread->PushToCallStack(&Handler_5B5950, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	//  Handler native @0X5B6E10: 12 method(s), 16 local(s), AdjustStackSize(18).
	//  Purpose: player_ai stance/move setup driver. State 0
	//  adjusts the 18-word frame, zeroes locals 0/1 and sends
	//  -13 (null) to the parent node's params[0x74] node
	//  (native node+0x40 = parent, m_Parent). Gate 1 then
	//  journals marker 0xB on the params[0x120] node and
	//  clears its params[0x44], journals marker 0x11 on the
	//  params[0x118] node and clears its params[0x74], and
	//  sends -19 {0} to the params[0x128] node. Gate 2 sends
	//  -14 {1} to the parent node. Gate 3 journals marker 1
	//  on the parent params[0x28] node, sets its
	//  params[0xC] = 1, sets state 4 and pushes
	//  Handler_5B5950 (native script [0xA3B890] =
	//  GlobalScriptsArray[59]). States 4/5 gate on 5, then
	//  set state 6 and sleep -1 (@0x48F2E0); states 6/7
	//  gate on 7 (result 1 = stay). Shared tail drops the
	//  18-word frame and pops (@0x48E470). Receivers
	//  verified from objdump (@0x5B6E10-0x5B6Fxx).
	static void Handler_5B6E10(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			for (int i = 0; i < 0x12; ++i)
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
		if (state < 0 || state > 7)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1:
			goto Gate1;
		case 2:
			goto Gate2;
		case 3:
			goto Gate3;
		case 4:
		case 5:
			if (!thread->HasSavedCallStack())
			{
				thread->SetCurrentStackState(6);
				thread->SetSleepTime(-1.0f, false);
				return;
			}
			{
				const int result = thread->PopFromStackAndSetCurrent(5);
				if (result == 1)
					return;
				if (result == -1)
				{
					popTail();
					return;
				}
			}
			thread->SetCurrentStackState(6);
			thread->SetSleepTime(-1.0f, false);
			return;
		case 6:
		case 7:
			gateTail(7);
			return;
		case 0:
			break;
		}
		// State 0 body.
		thread->AdjustStackSize(0x12);
		thread->CurrentLocalSlot(0) = 0;
		thread->CurrentLocalSlot(1) = 0;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			SendScript(ParamNode(parent, 0x74), -13, nullptr);
		}
	Gate1:
		if (!gate(1))
			return;
		if (Node* const target120 = ParamNode(node, 0x120))
		{
			target120->_86B4B0(0xb);
			SetParamWord(target120, 0x44, 0);
		}
		if (Node* const target118 = ParamNode(node, 0x118))
		{
			target118->_86B4B0(0x11);
			SetParamWord(target118, 0x74, 0);
		}
		{
			uint32_t buf = 0;
			SendScript(ParamNode(node, 0x128), -19, &buf);
		}
	Gate2:
		if (!gate(2))
			return;
		{
			uint32_t buf = 1;
			Node* const parent = node ? node->m_Parent : nullptr;
			SendScript(parent, -14, &buf);
		}
	Gate3:
		if (!gate(3))
			return;
		{
			Node* const parent = node ? node->m_Parent : nullptr;
			Node* const parent28 = ParamNode(parent, 0x28);
			if (parent28)
				parent28->_86B4B0(1);
			SetParamWord(parent28, 0xc, 1);
		}
		thread->SetCurrentStackState(4);
		thread->PushToCallStack(&Handler_5B5950, 0, node, nullptr);
		return;
	}

	//  Handler native @0X5B89A0: 1 method(s), 1 local(s), AdjustStackSize(1) (local-count fallback; native Adjust deeper in body).
	static void Handler_5B89A0(ScriptThread* thread)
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
			thread->PushToCallStack(&Handler_5B89A0, 0, ScriptThread::CurrentScriptNode, nullptr);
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
	static void State_5B8C50(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B8A50(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B4CD0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5ACE90(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AD100(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B6900(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B6670(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B5B10(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B2F10(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AD1E0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AD070(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B34F0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AE1C0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B0280(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B8820(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AE220(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B2080(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B5750(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B1B40(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AD120(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B8920(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B4690(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B2F30(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B2FA0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B4020(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B8860(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B8960(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B2EF0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B2E90(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B8AB0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AC110(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5ABF60(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AFF60(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B67A0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B1BE0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AB180(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AE150(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AFFD0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B1040(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B1BC0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B2120(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B2210(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B2230(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B22A0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AE1A0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B0220(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B6B50(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B30F0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B70B0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B5820(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AD2A0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AC200(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AFFF0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B7050(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B5C10(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5AC300-0x5AC38B ret (helper called from
	// State_5B53E0 with (thread, &out); REA pseudocode +
	// objdump). Purpose: report whether the params[0x120]
	// node's params[0x8] target is in a ready stance:
	// target word 0 -> *out=0. HasPropertyId(Cache[0xCC]) on
	// target absent -> 0. Poll prop 0 on target: 0 -> 1;
	// nonzero -> re-poll, 0x13 -> 1, else 0.
	static void Helper_5AC300(ScriptThread*, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (out)
			*out = 0;
		if (!out || !node || !node->m_Parameters)
			return;
		Node* const target = ParamNode(ParamNode(node, 0x120), 0x8);
		if (ParamWord(ParamNode(node, 0x120), 0x8) == 0 || !target)
			return;
		int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
		if (target->m_ScriptEntity)
			target->HasPropertyId(ga);
		if (ga[0] == 0)
			return;
		uint32_t poll = 0;
		PollEntityProp_869E80(target, 0, poll);
		if (poll == 0)
		{
			*out = 1;
			return;
		}
		PollEntityProp_869E80(target, 0, poll);
		if (poll == 0x13)
			*out = 1;
	}

	// Native 0x5B53E0 (method id 0x608, thread Handler_5B5230),
	// 0x5B53E0-0x5B5492 ret (objdump). Purpose: when Cache
	// params[0xA8] == 2, gate on Helper_5AC300 (out==0 ->
	// Decrease tail); then params[0x120] node's params[0x8]
	// == 0 -> tail; params[0x12C] node's params[0x28] != 0
	// -> marker(0x1F) on this node, params[0xB8]=0,
	// StoreMethodInformation via 0x48CDF0 (Handler_5B5230,
	// -1, Handler_5ADF40, node, GlobalScriptsArray[59]
	// [0xA3B890]), Decrease. Else marker(0) on the
	// params[0x120] node, its params[0x8]=0, Decrease tail.
	static void State_5B53E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(CacheScriptNode, 0xa8) == 2)
		{
			uint32_t out = 0;
			Helper_5AC300(thread, &out);
			if (out == 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (ParamWord(ParamNode(node, 0x120), 0x8) != 0)
		{
			if (ParamWord(ParamNode(node, 0x12c), 0x28) != 0)
			{
				if (node)
					node->_86B4B0(0x1f);
				SetParamWord(node, 0xb8, 0);
				thread->StoreMethodInformation(&Handler_5B5230, -1, &Handler_5ADF40,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[59]);
			}
			else if (Node* const target120 = ParamNode(node, 0x120))
			{
				target120->_86B4B0(0);
				SetParamWord(target120, 0x8, 0);
			}
		}
		thread->DecreaseStateMessageCount();
	}
	static void State_5B6710(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	// Native 0x5ABEF0 (method id 0x60B, thread Handler_5AB1A0),
	// 0x5ABEF0-0x5ABF53 ret (objdump). Purpose: fire
	// TriggerGlobalScript(0x498, {0}) on the Cache264 node's
	// params[0x10] node; when no saved callstack,
	// StoreMethodInformation via 0x48CDF0 (Handler_5AB1A0,
	// -1, Handler_5AB1A0, node, GlobalScriptsArray[59]
	// [0xA3B890]). Decrease tail.
	// Native 0x5B6840 (method id 0x19B, thread Handler_5B1C30),
	// 0x5B6840-0x5B68F3 ret (objdump). Purpose: when
	// params[0x24] node word is set, send -4 with buf
	// {8, word20-or-nodeword} to Cache254 params[0x1C] node
	// (word20 = that node's params[0x20] word; saved bail ->
	// Decrease). Then marker(4) on this node, params[0x24]=0,
	// StoreMethodInformation via 0x48CDF0 (Handler_5B1C30,
	// -1, Handler_5B5950, node, GlobalScriptsArray[59]).
	// Decrease tail.
	static void State_5B6840(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x24) != 0)
		{
			Node* const node24 = ParamNode(node, 0x24);
			const uint32_t word20 = ParamWord(node24, 0x20);
			uint32_t buf[2] = { 8, word20 != 0 ? word20 : ParamWord(node, 0x24) };
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1c), -4, buf);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (node)
			node->_86B4B0(4);
		SetParamWord(node, 0x24, 0);
		thread->StoreMethodInformation(&Handler_5B1C30, -1, &Handler_5B5950,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[59]);
		thread->DecreaseStateMessageCount();
	}

	// Native 0x5ABEA0 (method id 0x60D, thread Handler_5AB1A0),
	// 0x5ABEA0-0x5ABEE1 (tail jmp) (objdump). Purpose: when
	// the params[0x12C] node's params[0x54] word is 0, fire
	// TriggerGlobalScript(0x497, nullptr) on the Cache264
	// node's params[0x10] node. Decrease tail either way.
	// (No StoreMethodInformation in this body.)
	static void State_5ABEA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(ParamNode(node, 0x12c), 0x54) == 0)
		{
			if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
				target->TriggerGlobalScript(0x497, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	static void State_5ABEF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[1] = { 0 };
		if (Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10))
			target->TriggerGlobalScript(0x498, buf);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_5AB1A0, -1, &Handler_5AB1A0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[59]);
		}
		thread->DecreaseStateMessageCount();
	}
	static void State_5AFF10(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B0310(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AFEF0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B5350(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B50B0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B50E0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B57C0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B7080(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B01C0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B2040(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AD240(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AD260(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AD280(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B8A80(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B5380(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B5700(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AE170(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B5AE0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B5BE0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AF1A0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B5C60(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AF7F0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5AF8C0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B02F0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B0380(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B1B90(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B2060(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B2DE0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B2E30(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B2E60(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B6FF0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static void State_5B3050(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_player_ai", "Node", false, true);
		
		inst->AddMember(0x373, nullptr, 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x619, nullptr, 0);
		inst->AddMember(0x618, nullptr, 0);
		inst->AddMember(0x610, nullptr, 0);
		inst->AddMember(0x151d, nullptr, 0);
		inst->AddMember(0x1582, nullptr, 0);
		inst->AddMember(0x1583, (char*)"75.000000", 0);
		inst->AddMember(0xa2b, (char*)"0.000000", 0);
		inst->AddMember(0x107b, (char*)"1000.000000", 0);
		inst->AddMember(0x107a, (char*)"0.000000", 0);
		inst->AddMember(0x15e5, nullptr, 0);
		inst->AddMember(0x15e6, nullptr, 0);
		inst->AddMember(0x151c, nullptr, 0);
		inst->AddMember(0x1442, nullptr, 0);
		inst->AddMember(0xdec, nullptr, 0);
		inst->AddMember(0x675, (char*)"true", 0);
		inst->AddMember(0x15e7, (char*)"true", 0);
		inst->AddMember(0xd3f, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x15e8, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0xd52, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x15e9, (char*)"false", 0);
		inst->AddMember(0x64a, nullptr, 0);
		inst->AddMember(0x64b, nullptr, 0);
		inst->AddMember(0x64c, nullptr, 0);
		inst->AddMember(0x64d, nullptr, 0);
		inst->AddMember(0x64e, nullptr, 0);
		inst->AddMember(0x64f, nullptr, 0);
		inst->AddMember(0x650, nullptr, 0);
		inst->AddMember(0x285, (char*)"20", 0);
		inst->AddMember(0x1443, (char*)"0", 0);
		inst->AddMember(0x15ea, nullptr, 0);
		inst->AddMember(0xca5, nullptr, 0);
		inst->AddMember(0x15eb, nullptr, 0);
		inst->AddMember(0x15ec, nullptr, 0);
		inst->AddMember(0x15ed, (char*)"false", 0);
		inst->AddMember(0x15a5, nullptr, 0);
		inst->AddMember(0x15ee, nullptr, 0);
		inst->AddMember(0x15ef, (char*)"0", 0);
		inst->AddMember(0x15f0, nullptr, 0);
		inst->AddMember(0x15f1, nullptr, 0);
		inst->AddMember(0x2a4, (char*)"1.000000", 0);
		inst->AddMember(0x2a6, (char*)"1", 0);
		inst->AddMember(0x2a7, (char*)"0", 0);
		inst->AddMember(0x1519, (char*)"1", 0);
		inst->AddMember(0x15f2, (char*)"false", 0);
		inst->AddMember(0x83c, (char*)"false", 0);
		inst->AddMember(0x1293, (char*)"false", 0);
		inst->AddMember(0x145b, (char*)"true", 0);
		inst->AddMember(0xa7b, nullptr, 0);
		inst->AddMember(0x15e2, nullptr, 0);
		inst->AddMember(0x15e3, nullptr, 0);
		inst->AddMember(0x7a8, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0x690, nullptr, 0);
		inst->AddMember(0x15f3, nullptr, 0);
		inst->AddMember(0x15f4, nullptr, 0);
		inst->AddMember(0x1557, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		inst->AddMember(0x1533, nullptr, 0);
		inst->AddMember(0x1540, nullptr, 0);
		inst->AddMember(0x15f5, nullptr, 0);
		inst->AddMember(0x15f6, nullptr, 0);
		inst->AddMember(0xa7a, nullptr, 0);
		inst->AddMember(0x154e, (char*)"0.000000", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		//  field_60 = Handler_5ACE10 (native ctor store).
		inst->SetField60(&Handler_5ACE10);

		//  Method registration extracted from native ctor
		//  (92 methods; park handlers + stub states above).
		inst->AddMethod(0x11E, &Handler_5AB0E0, &State_5B8C50);
		inst->AddMethod(0x11F, &Handler_5B89A0, &State_5B8A50);
		inst->AddMethod(0x13B, &Handler_5ACE10, &State_5B4CD0);
		inst->AddMethod(0x13C, &Handler_5ACE10, &State_5ACE90);
		inst->AddMethod(0x13D, &Handler_5ACE10, &State_5AD100);
		inst->AddMethod(0x176, &Handler_5B1C30, &State_5B6900);
		inst->AddMethod(0x183, &Handler_5B0010, &State_5B6670);
		inst->AddMethod(0x18E, &Handler_5B5950, &State_5B5B10);
		inst->AddMethod(0x19A, &Handler_5B6E10, &State_5B2F10);
		inst->AddMethod(0x19B, &Handler_5B1C30, &State_5B6840);
		inst->AddMethod(0x1D6, &Handler_5ACE10, &State_5AD1E0);
		inst->AddMethod(0x1D7, &Handler_5ACE10, &State_5AD070);
		inst->AddMethod(0x21E, &Handler_5B6E10, &State_5B34F0);
		inst->AddMethod(0x250, &Handler_5B5950, &State_5AE1C0);
		inst->AddMethod(0x250, &Handler_5B0010, &State_5B0280);
		inst->AddMethod(0x250, &Handler_5B3690, &State_5B8820);
		inst->AddMethod(0x253, &Handler_5B5950, &State_5AE220);
		inst->AddMethod(0x253, &Handler_5B1C30, &State_5B2080);
		inst->AddMethod(0x27B, &Handler_5ADF40, &State_5B5750);
		inst->AddMethod(0x27B, &Handler_5B1060, &State_5B1B40);
		inst->AddMethod(0x2BE, &Handler_5ACE10, &State_5AD120);
		inst->AddMethod(0x35F, &Handler_5B46B0, &State_5B8920);
		inst->AddMethod(0x372, &Handler_5B3690, &State_5B4690);
		inst->AddMethod(0x372, &Handler_5B6E10, &State_5B2F30);
		inst->AddMethod(0x373, &Handler_5B6E10, &State_5B2FA0);
		inst->AddMethod(0x3E8, &Handler_5B3690, &State_5B4020);
		inst->AddMethod(0x3E9, &Handler_5B3690, &State_5B8860);
		inst->AddMethod(0x3E9, &Handler_5B46B0, &State_5B8960);
		inst->AddMethod(0x3EB, &Handler_5B6E10, &State_5B2EF0);
		inst->AddMethod(0x3EC, &Handler_5B6E10, &State_5B2E90);
		inst->AddMethod(0x414, &Handler_5B5230, &State_5B8AB0);
		inst->AddMethod(0x414, &Handler_5ABFB0, &State_5AC110);
		inst->AddMethod(0x414, &Handler_5AB1A0, &State_5ABF60);
		inst->AddMethod(0x414, &Handler_5AE260, &State_5AFF60);
		inst->AddMethod(0x414, &Handler_5B03A0, &State_5B67A0);
		inst->AddMethod(0x414, &Handler_5B1060, &State_5B1BE0);
		inst->AddMethod(0x415, &Handler_5B5230, &State_5AB180);
		inst->AddMethod(0x415, &Handler_5ADF40, &State_5AE150);
		inst->AddMethod(0x415, &Handler_5AE260, &State_5AFFD0);
		inst->AddMethod(0x415, &Handler_5B03A0, &State_5B1040);
		inst->AddMethod(0x415, &Handler_5B1060, &State_5B1BC0);
		inst->AddMethod(0x421, &Handler_5B1C30, &State_5B2120);
		inst->AddMethod(0x422, &Handler_5B1C30, &State_5B2210);
		inst->AddMethod(0x423, &Handler_5B1C30, &State_5B2230);
		inst->AddMethod(0x425, &Handler_5B1C30, &State_5B22A0);
		inst->AddMethod(0x435, &Handler_5B5950, &State_5AE1A0);
		inst->AddMethod(0x435, &Handler_5B0010, &State_5B0220);
		inst->AddMethod(0x51C, &Handler_5B2DB0, &State_5B6B50);
		inst->AddMethod(0x524, &Handler_5B6E10, &State_5B30F0);
		inst->AddMethod(0x534, &Handler_5B6E10, &State_5B70B0);
		inst->AddMethod(0x57E, &Handler_5ADF40, &State_5B5820);
		inst->AddMethod(0x57F, &Handler_5ACE10, &State_5AD2A0);
		inst->AddMethod(0x58D, &Handler_5ABFB0, &State_5AC200);
		inst->AddMethod(0x58D, &Handler_5AE260, &State_5AFFF0);
		inst->AddMethod(0x5BB, &Handler_5B6E10, &State_5B7050);
		inst->AddMethod(0x600, &Handler_5B5950, &State_5B5C10);
		inst->AddMethod(0x608, &Handler_5B5230, &State_5B53E0);
		inst->AddMethod(0x608, &Handler_5B03A0, &State_5B6710);
		inst->AddMethod(0x60B, &Handler_5AB1A0, &State_5ABEF0);
		inst->AddMethod(0x60B, &Handler_5AE260, &State_5AFF10);
		inst->AddMethod(0x60B, &Handler_5B0010, &State_5B0310);
		inst->AddMethod(0x60D, &Handler_5AB1A0, &State_5ABEA0);
		inst->AddMethod(0x60D, &Handler_5AE260, &State_5AFEF0);
		inst->AddMethod(0x61A, &Handler_5B5230, &State_5B5350);
		inst->AddMethod(0x61B, &Handler_5B4D10, &State_5B50B0);
		inst->AddMethod(0x61B, &Handler_5AD2D0, &State_5B50E0);
		inst->AddMethod(0x61C, &Handler_5ADF40, &State_5B57C0);
		inst->AddMethod(0x620, &Handler_5B6E10, &State_5B7080);
		inst->AddMethod(0x625, &Handler_5B0010, &State_5B01C0);
		inst->AddMethod(0x625, &Handler_5B1C30, &State_5B2040);
		inst->AddMethod(0x628, &Handler_5ACE10, &State_5AD240);
		inst->AddMethod(0x629, &Handler_5ACE10, &State_5AD260);
		inst->AddMethod(0x62A, &Handler_5ACE10, &State_5AD280);
		inst->AddMethod(0x62B, &Handler_5AB130, &State_5B8A80);
		inst->AddMethod(0x62C, &Handler_5B5230, &State_5B5380);
		inst->AddMethod(0x62D, &Handler_5B54A0, &State_5B5700);
		inst->AddMethod(0x62E, &Handler_5ADF40, &State_5AE170);
		inst->AddMethod(0x62F, &Handler_5B5950, &State_5B5AE0);
		inst->AddMethod(0x630, &Handler_5B5950, &State_5B5BE0);
		inst->AddMethod(0x631, &Handler_5AE260, &State_5AF1A0);
		inst->AddMethod(0x632, &Handler_5AE260, &State_5B5C60);
		inst->AddMethod(0x633, &Handler_5AE260, &State_5AF7F0);
		inst->AddMethod(0x634, &Handler_5AE260, &State_5AF8C0);
		inst->AddMethod(0x635, &Handler_5B0010, &State_5B02F0);
		inst->AddMethod(0x636, &Handler_5B0010, &State_5B0380);
		inst->AddMethod(0x636, &Handler_5B1060, &State_5B1B90);
		inst->AddMethod(0x637, &Handler_5B1C30, &State_5B2060);
		inst->AddMethod(0x638, &Handler_5B2DB0, &State_5B2DE0);
		inst->AddMethod(0x639, &Handler_5B2DB0, &State_5B2E30);
		inst->AddMethod(0x63A, &Handler_5B2DB0, &State_5B2E60);
		inst->AddMethod(0x63B, &Handler_5B6E10, &State_5B6FF0);
		inst->AddMethod(0x63C, &Handler_5B6E10, &State_5B3050);

		//  Local registration (76 locals in native order).
		inst->AddLocal(&Handler_5ACE10, tINTEGER);
		inst->AddLocal(&Handler_5AB0E0, nullptr);
		inst->AddLocal(&Handler_5B89A0, nullptr);
		inst->AddLocal(&Handler_5AB130, nullptr);
		inst->AddLocal(&Handler_5B4D10, nullptr);
		inst->AddLocal(&Handler_5AD2D0, tTRUTH);
		inst->AddLocal(&Handler_5B5230, nullptr);
		inst->AddLocal(&Handler_5B54A0, nullptr);
		inst->AddLocal(&Handler_5AB1A0, nullptr);
		inst->AddLocal(&Handler_5ABFB0, nullptr);
		inst->AddLocal(&Handler_5ADF40, tINTEGER);
		inst->AddLocal(&Handler_5B5950, tTRUTH);
		inst->AddLocal(&Handler_5AE260, tQUATERNION);
		inst->AddLocal(&Handler_5AE260, tTRUTH);
		inst->AddLocal(&Handler_5AE260, tTRUTH);
		inst->AddLocal(&Handler_5AE260, tTRUTH);
		inst->AddLocal(&Handler_5AE260, tQUATERNION);
		inst->AddLocal(&Handler_5AE260, tQUATERNION);
		inst->AddLocal(&Handler_5AE260, tNUMBER);
		inst->AddLocal(&Handler_5AE260, tVECTOR);
		inst->AddLocal(&Handler_5AE260, tVECTOR);
		inst->AddLocal(&Handler_5AE260, tVECTOR);
		inst->AddLocal(&Handler_5AE260, tVECTOR);
		inst->AddLocal(&Handler_5AE260, tINTEGER);
		inst->AddLocal(&Handler_5AE260, tQUATERNION);
		inst->AddLocal(&Handler_5B0010, tNUMBER);
		inst->AddLocal(&Handler_5B0010, tNUMBER);
		inst->AddLocal(&Handler_5B0010, tINTEGER);
		inst->AddLocal(&Handler_5B0010, tINTEGER);
		inst->AddLocal(&Handler_5B03A0, tTRUTH);
		inst->AddLocal(&Handler_5B03A0, tEntity);
		inst->AddLocal(&Handler_5B03A0, tVECTOR);
		inst->AddLocal(&Handler_5B1060, tEntity);
		inst->AddLocal(&Handler_5B1060, tVECTOR);
		inst->AddLocal(&Handler_5B1C30, tINTEGER);
		inst->AddLocal(&Handler_5B1C30, tTRUTH);
		inst->AddLocal(&Handler_5B1C30, tTRUTH);
		inst->AddLocal(&Handler_5B1C30, tTRUTH);
		inst->AddLocal(&Handler_5B1C30, tEntity);
		inst->AddLocal(&Handler_5B1C30, tINTEGER);
		inst->AddLocal(&Handler_5AC8D0, nullptr);
		inst->AddLocal(&Handler_5B27F0, tNUMBER);
		inst->AddLocal(&Handler_5B2DB0, tVECTOR);
		inst->AddLocal(&Handler_5B6E10, tTRUTH);
		inst->AddLocal(&Handler_5B6E10, tTRUTH);
		inst->AddLocal(&Handler_5B6E10, tINTEGER);
		inst->AddLocal(&Handler_5B6E10, tTRUTH);
		inst->AddLocal(&Handler_5B6E10, tEntity);
		inst->AddLocal(&Handler_5B6E10, tINTEGER);
		inst->AddLocal(&Handler_5B6E10, tEntity);
		inst->AddLocal(&Handler_5B6E10, tINTEGER);
		inst->AddLocal(&Handler_5B6E10, tNUMBER);
		inst->AddLocal(&Handler_5B6E10, tINTEGER);
		inst->AddLocal(&Handler_5B6E10, tTRUTH);
		inst->AddLocal(&Handler_5B6E10, tTRUTH);
		inst->AddLocal(&Handler_5B6E10, tNUMBER);
		inst->AddLocal(&Handler_5B6E10, tVECTOR);
		inst->AddLocal(&Handler_5B6E10, tINTEGER);
		inst->AddLocal(&Handler_5B6E10, tINTEGER);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B3690, tTRUTH);
		inst->AddLocal(&Handler_5B3690, tTRUTH);
		inst->AddLocal(&Handler_5B3690, tTRUTH);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B3690, tINTEGER);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B3690, tQUATERNION);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B3690, tTRUTH);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B3690, tNUMBER);
		inst->AddLocal(&Handler_5B46B0, nullptr);
		//  TODO: port 23 thread-handler bodies and 92 paired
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

character_player_ai::Create();