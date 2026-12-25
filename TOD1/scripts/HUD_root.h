//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6FB4D0 (19 members, 10 methods, 4 locals, field_60 @0x6FAE20),
//    Handler_6FAE20 @0x6FAE20, Handler_6FA1E0 @0x6FA1E0,
//    Handler_6FA290 @0x6FA290, State_6FAED0 @0x6FAED0,
//    State_6FAEF0 @0x6FAEF0, State_6FAEC0 @0x6FAEC0,
//    State_6FA230 @0x6FA230, State_6FAA90 @0x6FAA90,
//    State_6FA670 @0x6FA670, State_6FAFE0 @0x6FAFE0,
//    State_6FA260 @0x6FA260, State_6FA2E0 @0x6FA2E0,
//    State_6FAEA0 @0x6FAEA0, Initialize @0x6FA310.
//
//  HUD root: resolves every HUD sub-controller from the authored scene on
//  initialize_local, parks the HUD thread between startup broadcasts and HUD
//  mode changes, forwards menu-mode notifications to the intermission HUD,
//  and suspends/resumes the resolved controllers when the HUD mode changes.
//  Method 0x280/0x483 are each registered twice (two thread/state pairs), so
//  both handlers run; method 0x440 is the suspend sweep and 0x284 the enable
//  sweep. StoreMethodInformation pairs install against
//  GlobalScriptsArray[383] (@0xA3BDA0). Null guards are port-side (native
//  dereferences directly).
class HUD_root : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters byteOffset
	//  (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		const uint32_t word = node->m_Parameters[byteOffset / sizeof(uint32_t)];
		if (word < 0x1000000 || (word & 3) != 0)
			return nullptr;
		return (Node*)(uintptr_t)word;
	}

	//  Purpose: read a scalar parameter word at a node's parameters
	//  byteOffset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: validate a raw parameter word as a Node* (range/alignment).
	static Node* WordNode(uint32_t word)
	{
		if (word < 0x1000000 || (word & 3) != 0)
			return nullptr;
		return (Node*)(uintptr_t)word;
	}

	//  Purpose: poll one script-entity property (@0x86A6A0) and return the
	//  node pointer it holds (property 0xB3D stores a Node*).
	static Node* GetPropertyNode(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return WordNode(word);
	}

	//  Purpose: native @0x62E110 flag helper (per-file copy): bail when
	//  Common params+0x88 is set or target null; else SetFlags(flags & 0xFFE)
	//  on the target node.
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || ParamWord(CommonScriptNode, 0x88) != 0)
			return;
		Node* const target = targetSlot ? WordNode((uint32_t)*targetSlot) : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: native @0x62E140 flag helper (per-file copy): bail when
	//  target == CurrentScriptNode params+0x84, params+0x88 is set, or
	//  target null; else SetFlags((flags & 0xFFE) | 1).
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const target = targetSlot ? WordNode((uint32_t)*targetSlot) : nullptr;
		if (!target)
			return;
		if ((uint32_t)(uintptr_t)target == ParamWord(node, 0x84))
			return;
		if (ParamWord(node, 0x88) != 0)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	//  Purpose: direct script send (@0x869E60): forwards to the target node's
	//  script _48A7E0(node, scriptId, args).
	static void Send869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: script thread attached to a node (EntityScriptData+0x4).
	static ScriptThread* NodeScriptThread(Node* node)
	{
		return (node && node->m_ScriptData) ? node->m_ScriptData->m_ScriptThread : nullptr;
	}

	//  Purpose: byte holding the thread flag bits (Suspended/MarkedForSuspend)
	//  in either ScriptThread layout (same probe as master_control.h).
	static unsigned char& OtherThreadFlagsByte(ScriptThread* other)
	{
		struct FlagsProbe : ScriptThread
		{
			static size_t FlagsOffset()
			{
				return offsetof(FlagsProbe, m_ThreadFlags);
			}
		};
		return *reinterpret_cast<unsigned char*>(
			reinterpret_cast<char*>(other) + FlagsProbe::FlagsOffset());
	}

	//  Purpose: native @0x501050 suspend-mark: set MarkedForSuspend when
	//  IsThreadExists (@0x48CC50) finds the thread, else Suspended.
	static void MarkThreadSuspend_501050(ScriptThread* thread)
	{
		if (!thread)
			return;
		unsigned char& flags = OtherThreadFlagsByte(thread);
		if (ScriptThread::IsThreadExists(thread))
			flags |= (unsigned char)0x08;
		else
			flags |= (unsigned char)0x04;
	}

	//  Purpose: mark a node's script thread for suspension (native
	//  @0x501050 call sites in State_6FAFE0).
	static void MarkThreadSuspendOfNode(Node* node)
	{
		if (ScriptThread* const thread = NodeScriptThread(node))
			MarkThreadSuspend_501050(thread);
	}

	//  Purpose: clear a node's thread Suspend/MarkedForSuspend bits (native
	//  `and [thread+0x34], 0xF3FFFFFF` in State_6FAFE0).
	static void ClearNodeSuspension(Node* node)
	{
		if (ScriptThread* const thread = NodeScriptThread(node))
			thread->ClearSuspension();
	}

	//  Purpose: park epilogue shared by Handler_6FAE20 (native tail of
	//  @0x6FAE20): state 1, Sleeping set / SleepRealTime cleared, scene time
	//  read (the bit-25 test after the flag update is dead), deadline -1.
	static void Park(ScriptThread* thread)
	{
		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: release path of Handler_6FAE20: drop its two tTRUTH locals
	//  (native `add WORD [thread+0x34], 0xFFFE`) and pop the callstack.
	static void ReleaseTwoLocals(ScriptThread* thread)
	{
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: field_60 / thread handler @0x6FAE20 (thread of methods
	//  0x13A/0x161/0x1E7/0x440/0x480, 2 locals): state 0 reserves two locals;
	//  states 1/2 gate pop(2) when a saved callstack ref exists (-1 releases,
	//  1 returns, 0 falls through); any other state releases. Then parks.
	static void Handler_6FAE20(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->CurrentStackState())
		{
		case 0:
			thread->AdjustStackSize(2);
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					ReleaseTwoLocals(thread);
					return;
				}
				if (result == 1)
					return;
			}
			break;
		default:
			ReleaseTwoLocals(thread);
			return;
		}
		Park(thread);
	}

	//  Purpose: thread handler @0x6FA1E0 (thread of methods 0x280/0x284/0x483,
	//  no locals): state 0 goes to state 1 and sleeps -1.0f; states 1/2 pop two
	//  words when a callstack ref is saved and return only on pop == 1;
	//  everything else releases via PopFromCallstack.
	static void Handler_6FA1E0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->CurrentStackState())
		{
		case 0:
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;
		case 1:
		case 2:
			if (thread->HasCallStackRef() && thread->PopFromStackAndSetCurrent(2) == 1)
				return;
			thread->PopFromCallstack();
			return;
		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: thread handler @0x6FA290 (thread of the second 0x280/0x483
	//  registrations, no locals): native body identical to @0x6FA1E0.
	static void Handler_6FA290(ScriptThread* thread)
	{
		Handler_6FA1E0(thread);
	}

	//  Purpose: initialize_local body @0x6FA310: resolve InterMission_HUD,
	//  the HUD aux controller (from the node's grandparent), and every HUD
	//  sub-controller into parameters +0x08..+0x48, journaling each lookup
	//  (0xA,0,1..8,0x10,9,0xB..0xF) and bailing on a saved callstack ref
	//  after every store. Finally journal 0x12, clear params+0x50, and set
	//  *arg2 = 1.
	static void Initialize(ScriptThread* thread, void* arg2)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		//  Find `name` under owner, journal, store the result to
		//  params+offset; returns false when the thread gained a ref.
		auto step = [&](Node* owner, const char* name, uint32_t journal, int offset) -> bool
		{
			Node* const found = owner ? owner->FindNode(name) : nullptr;
			node->_86B4B0(journal);
			params[offset / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found;
			return !thread->HasCallStackRef();
		};
		auto aux = [&]() { return WordNode(params[0x08 / sizeof(uint32_t)]); };

		if (!step(node, "InterMission_HUD", 0xA, 0x30))
			return;
		Node* const grandparent = (node->m_Parent && node->m_Parent->m_Parent)
			? node->m_Parent->m_Parent : nullptr;
		if (!step(grandparent, "HUDAuxCtrl", 0, 0x08))
			return;
		if (!step(node, "Combo_HUD", 1, 0x0C))
			return;
		if (!step(aux(), "On_Foot_HUD", 2, 0x10))
			return;
		if (!step(aux(), "Reward_HUD", 3, 0x14))
			return;
		if (!step(aux(), "Reward_PowerUp_HUD", 4, 0x18))
			return;
		if (!step(aux(), "Debug_HUD", 5, 0x1C))
			return;
		if (!step(aux(), "Mission_HUD", 6, 0x20))
			return;
		if (!step(aux(), "Objective_HUD", 7, 0x24))
			return;
		if (!step(aux(), "Pause_Statistics_HUD", 8, 0x28))
			return;
		if (!step(aux(), "Tutorial_HUD", 0x10, 0x48))
			return;
		if (!step(aux(), "Radar", 9, 0x2C))
			return;
		if (!step(aux(), "HealthBar_Watch", 0xB, 0x34))
			return;
		if (!step(aux(), "SimpleCountdown_HUD", 0xC, 0x38))
			return;
		if (!step(node, "Fade_HUD", 0xD, 0x3C))
			return;
		if (!step(aux(), "Text_Bouncer", 0xE, 0x40))
			return;
		if (!step(aux(), "Overall_Score_HUD", 0xF, 0x44))
			return;

		node->_86B4B0(0x12);
		params[0x50 / sizeof(uint32_t)] = 0;
		if (arg2)
			*(int*)arg2 = 1;
	}

	//  Purpose: paired state for method 0x13A (@0x6FAED0): run Initialize
	//  (@0x6FA310) and take the Decrease tail.
	static void State_6FAED0(ScriptThread* thread, void* args)
	{
		Initialize(thread, args);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x6FAEF0, initial frame):
	//  trigger script 0x11E on the resolved controllers params+0x0C/0x10/
	//  0x14/0x18/0x1C/0x20/0x2C/0x3C, each gated on no saved callstack ref;
	//  when clean, install the Handler_6FAE20 -> Handler_6FA290 pair in
	//  phase 0 against GlobalScriptsArray[383] (@0x48CE10); Decrease tail.
	static void InitialFrame(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		// Gameplay widgets use the Cache's logical canvas, not the physical
		// window size. Configure it before opening/layout of the HUD children.
		if (CacheScriptNode && CacheScriptNode->m_Parameters && g_GfxInternal)
		{
			const float width = *(float*)&CacheScriptNode->m_Parameters[0x80 / 4];
			const float height = *(float*)&CacheScriptNode->m_Parameters[0x84 / 4];
			const ScreenResolution screen = g_GfxInternal->GetViewportResolution();
			if (width > 0.f && height > 0.f && screen.x && screen.y)
			{
				VirtualHud::VirtualHudInstance.SetVirtualHudScreenSize(width, height, width / height, 1.f);
				VirtualHud::VirtualHudInstance.SetHudProperties(
					Vector2f((float)screen.x, (float)screen.y), (float)screen.x / screen.y, 1.f);
			}
		}
		static const int offsets[] = {0x0C, 0x10, 0x14, 0x18, 0x1C, 0x20, 0x2C, 0x3C};
		for (int i = 0; i < 8; ++i)
		{
			if (Node* const target = WordNode(params[offsets[i] / sizeof(uint32_t)]))
				target->TriggerGlobalScript(0x11E, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		thread->StoreMethodInformation(&Handler_6FAE20, 0, &Handler_6FA290,
		                               node, (Scriptbaked*)GlobalScriptsArray[383]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x6FAEC0): Decrease tail only.
	//  Verified faithful: native @0x6FAEC0 is the DecreaseStateMessageCount
	//  tail with no other body.
	static void State_6FAEC0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for the first 0x280 registration (@0x6FA230):
	//  when the HUD's params+0x50 is set, trigger script 0x482 on
	//  params+0x30 (the intermission HUD); Decrease tail.
	static void State_6FA230(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x50) != 0)
		{
			if (Node* const target = ParamNode(node, 0x30))
				target->TriggerGlobalScript(0x482, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for the second 0x280 registration (@0x6FAA90):
	//  disable the chain-resolved node and params+0x0C via Helper_62E140,
	//  trigger 0x484 on Cache+0x268 -> +0x20, adjust the Invisible flag of
	//  the chain-resolved node (+4 when clear, mirroring State_6FA670's -4
	//  when set), disable params+0x10/0x1C/0x34/0x2C/0x20/0x24/0x48/0x44/
	//  0x40, forward 0x482 to params+0x30 when params+0x50 is set, then
	//  install Handler_6FA290 -> Handler_6FA1E0 in phase -1 against
	//  GlobalScriptsArray[383]; Decrease tail.
	static void State_6FAA90(ScriptThread* thread, void*)
	{
		Node* const entryNode = ScriptThread::CurrentScriptNode;
		if (!entryNode || !entryNode->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = entryNode->m_Parameters;
		auto chain12 = [&]() { return ParamNode(ParamNode(CacheScriptNode, 0x264), 0x0C); };
		auto bailed = [&]() -> bool { return thread->HasCallStackRef(); };

		{
			Node* const a = GetPropertyNode(chain12(), 0xB3D);
			Node* const b = GetPropertyNode(a, 0xB3D);
			int target = (int)(uintptr_t)b;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
		}
		if (bailed())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (Node* const n268 = ParamNode(CacheScriptNode, 0x268))
		{
			if (Node* const target = ParamNode(n268, 0x20))
				target->TriggerGlobalScript(0x484, nullptr);
		}
		if (bailed())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			int target = (int)params[0x0C / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
		}
		if (bailed())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			Node* const a = GetPropertyNode(chain12(), 0xB3D);
			Node* const b = GetPropertyNode(a, 0xB3D);
			const bool invisible = b && (((b->m_Flags.m_Flags & 0xFFF) >> 2) & 1) != 0;
			if (!invisible)
			{
				Node* const c = GetPropertyNode(chain12(), 0xB3D);
				Node* const d = GetPropertyNode(c, 0xB3D);
				Node* const e = GetPropertyNode(chain12(), 0xB3D);
				Node* const f = GetPropertyNode(e, 0xB3D);
				if (d && f)
					d->SetFlags((int)((f->m_Flags.m_Flags & 0xFFF) + 4));
			}
		}

		static const int offsets[] = {0x10, 0x1C, 0x34, 0x2C, 0x20, 0x24, 0x48, 0x44, 0x40};
		for (int i = 0; i < 9; ++i)
		{
			int target = (int)params[offsets[i] / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (bailed())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		if (params[0x50 / sizeof(uint32_t)] != 0)
		{
			if (Node* const target = WordNode(params[0x30 / sizeof(uint32_t)]))
				target->TriggerGlobalScript(0x482, nullptr);
			if (bailed())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		thread->StoreMethodInformation(&Handler_6FA290, -1, &Handler_6FA1E0,
		                               entryNode, (Scriptbaked*)GlobalScriptsArray[383]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x284 (@0x6FA670): when the incoming
	//  word is set, trigger 0x11F on params+0x30; enable the chain-resolved
	//  node and params+0x0C via Helper_62E110; trigger 0x481 on Cache+0x268 ->
	//  +0x20; adjust the chain node's Invisible flag (-4 when set); enable
	//  params+0x10/0x1C/0x34/0x2C/0x20/0x24/0x48/0x44/0x14/0x40; poll
	//  Cache+0x264 -> +0x0C -> +0x10 property 4 and trigger 0x399 on it;
	//  trigger 0x260 {0} on params+0x44; install Handler_6FA1E0 ->
	//  Handler_6FA290 in phase -1 against GlobalScriptsArray[383]; Decrease.
	static void State_6FA670(ScriptThread* thread, void* args)
	{
		const int firstArg = args ? *(const int*)args : 0;
		Node* const entryNode = ScriptThread::CurrentScriptNode;
		if (!entryNode || !entryNode->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = entryNode->m_Parameters;
		auto chain12 = [&]() { return ParamNode(ParamNode(CacheScriptNode, 0x264), 0x0C); };
		auto bailed = [&]() -> bool { return thread->HasCallStackRef(); };

		if (firstArg != 0)
		{
			if (Node* const target = WordNode(params[0x30 / sizeof(uint32_t)]))
				target->TriggerGlobalScript(0x11F, nullptr);
			if (bailed())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		{
			Node* const a = GetPropertyNode(chain12(), 0xB3D);
			Node* const b = GetPropertyNode(a, 0xB3D);
			int target = (int)(uintptr_t)b;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &target);
		}
		if (bailed())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (Node* const n268 = ParamNode(CacheScriptNode, 0x268))
		{
			if (Node* const target = ParamNode(n268, 0x20))
				target->TriggerGlobalScript(0x481, nullptr);
		}
		if (bailed())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			int target = (int)params[0x0C / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &target);
		}
		if (bailed())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			Node* const a = GetPropertyNode(chain12(), 0xB3D);
			Node* const b = GetPropertyNode(a, 0xB3D);
			const bool invisible = b && (((b->m_Flags.m_Flags & 0xFFF) >> 2) & 1) != 0;
			if (invisible)
			{
				Node* const c = GetPropertyNode(chain12(), 0xB3D);
				Node* const d = GetPropertyNode(c, 0xB3D);
				Node* const e = GetPropertyNode(chain12(), 0xB3D);
				Node* const f = GetPropertyNode(e, 0xB3D);
				if (d && f)
					d->SetFlags((int)((f->m_Flags.m_Flags & 0xFFF) - 4));
			}
		}

		static const int offsets[] = {0x10, 0x1C, 0x34, 0x2C, 0x20, 0x24, 0x48, 0x44, 0x14, 0x40};
		for (int i = 0; i < 10; ++i)
		{
			int target = (int)params[offsets[i] / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &target);
			if (bailed())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		{
			Node* const pollTarget = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
			int polled = 0;
			if (pollTarget && pollTarget->m_ScriptEntity && pollTarget->m_ScriptEntity->Script)
				pollTarget->m_ScriptEntity->Script->_48A7E0(pollTarget, 4, &polled);
			if (Node* const target = WordNode((uint32_t)polled))
				target->TriggerGlobalScript(0x399, nullptr);
		}
		if (bailed())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			int zero = 0;
			if (Node* const target = WordNode(params[0x44 / sizeof(uint32_t)]))
				target->TriggerGlobalScript(0x260, &zero);
		}
		if (bailed())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		thread->StoreMethodInformation(&Handler_6FA1E0, -1, &Handler_6FA290,
		                               entryNode, (Scriptbaked*)GlobalScriptsArray[383]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x440 (@0x6FAFE0): send -30 to
	//  Cache+0x254, then run the suspend/resume sweep over the resolved
	//  controllers params+0x08/0x2C/0x0C/0x10/0x14/0x20/0x34/0x3C/0x44:
	//  save each IsSuspended (@0x88E430) result in the handler locals, clear
	//  the thread's Suspend bits, trigger 0x461 on the controller and, when
	//  it was suspended, mark its thread (MarkThreadSuspend_501050) --
	//  params+0x08 only saves/clears, params+0x2C saves/clears/triggers, the
	//  rest do the full cycle. A final pass re-marks params+0x44 from the
	//  params+0x2C saved word and params+0x08 from the params+0x44 saved
	//  word. Every stage bails on a saved callstack ref; Decrease tail.
	static void State_6FAFE0(ScriptThread* thread, void*)
	{
		Node* const entryNode = ScriptThread::CurrentScriptNode;
		if (!entryNode || !entryNode->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = entryNode->m_Parameters;
		auto bailed = [&]() -> bool { return thread->HasCallStackRef(); };
		auto finish = [&]()
		{
			thread->DecreaseStateMessageCount();
		};

		Send869E60(ParamNode(CacheScriptNode, 0x254), -0x1E, nullptr);
		if (bailed())
		{
			finish();
			return;
		}

		//  params+0x08: save the suspension word, then clear it only.
		{
			bool suspended = false;
			if (Node* const n = WordNode(params[0x08 / sizeof(uint32_t)]))
				n->IsSuspended(&suspended);
			thread->CurrentLocalSlot(0) = suspended ? 1 : 0;
		}
		if (bailed())
		{
			finish();
			return;
		}
		ClearNodeSuspension(WordNode(params[0x08 / sizeof(uint32_t)]));

		//  params+0x2C: save to local 1, clear, trigger 0x461, re-mark.
		{
			bool suspended = false;
			if (Node* const n = WordNode(params[0x2C / sizeof(uint32_t)]))
				n->IsSuspended(&suspended);
			thread->CurrentLocalSlot(1) = suspended ? 1 : 0;
		}
		if (bailed())
		{
			finish();
			return;
		}
		ClearNodeSuspension(WordNode(params[0x2C / sizeof(uint32_t)]));
		if (Node* const n = WordNode(params[0x2C / sizeof(uint32_t)]))
			n->TriggerGlobalScript(0x461, nullptr);
		if (bailed())
		{
			finish();
			return;
		}
		if (thread->CurrentLocalSlot(1) != 0)
			MarkThreadSuspendOfNode(WordNode(params[0x2C / sizeof(uint32_t)]));

		//  Remaining controllers: full cycle into local 0.
		static const int offsets[] = {0x0C, 0x10, 0x14, 0x20, 0x34, 0x3C, 0x44};
		for (int i = 0; i < 7; ++i)
		{
			Node* const n = WordNode(params[offsets[i] / sizeof(uint32_t)]);
			bool suspended = false;
			if (n)
				n->IsSuspended(&suspended);
			thread->CurrentLocalSlot(0) = suspended ? 1 : 0;
			if (bailed())
			{
				finish();
				return;
			}
			ClearNodeSuspension(n);
			if (n)
				n->TriggerGlobalScript(0x461, nullptr);
			if (bailed())
			{
				finish();
				return;
			}
			if (thread->CurrentLocalSlot(0) != 0)
				MarkThreadSuspendOfNode(n);
		}

		if (bailed())
		{
			finish();
			return;
		}
		if (thread->CurrentLocalSlot(1) != 0)
			MarkThreadSuspendOfNode(WordNode(params[0x44 / sizeof(uint32_t)]));
		if (thread->CurrentLocalSlot(0) != 0)
			MarkThreadSuspendOfNode(WordNode(params[0x08 / sizeof(uint32_t)]));

		finish();
	}

	//  Purpose: paired state for the first 0x483 registration (@0x6FA260):
	//  forward the incoming word as script 0x483 to Common params+0x30;
	//  Decrease tail.
	static void State_6FA260(ScriptThread* thread, void* args)
	{
		int word = args ? *(const int*)args : 0;
		if (Node* const target = ParamNode(ScriptThread::CurrentScriptNode, 0x30))
			target->TriggerGlobalScript(0x483, &word);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for the second 0x483 registration (@0x6FA2E0):
	//  native body identical to @0x6FA260.
	static void State_6FA2E0(ScriptThread* thread, void* args)
	{
		State_6FA260(thread, args);
	}

	//  Purpose: paired state for method 0x480 (@0x6FAEA0): trigger script
	//  0x480 on Common params+0x30; Decrease tail.
	static void State_6FAEA0(ScriptThread* thread, void*)
	{
		if (Node* const target = ParamNode(ScriptThread::CurrentScriptNode, 0x30))
			target->TriggerGlobalScript(0x480, nullptr);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_root", "Node", false, true);

		inst->AddMember(0xcb9, nullptr, 0);
		inst->AddMember(0x8ad, nullptr, 0);
		inst->AddMember(0x878, nullptr, 0);
		inst->AddMember(0x895, nullptr, 0);
		inst->AddMember(0x948, nullptr, 0);
		inst->AddMember(0xdca, nullptr, 0);
		inst->AddMember(0x916, nullptr, 0);
		inst->AddMember(0x7af, nullptr, 0);
		inst->AddMember(0xcb4, nullptr, 0);
		inst->AddMember(0x7d0, nullptr, 0);
		inst->AddMember(0x7d4, nullptr, 0);
		inst->AddMember(0x86d, nullptr, 0);
		inst->AddMember(0xec1, nullptr, 0);
		inst->AddMember(0x7a7, nullptr, 0);
		inst->AddMember(0xb40, nullptr, 0);
		inst->AddMember(0x8c6, nullptr, 0);
		inst->AddMember(0x7d3, nullptr, 0);
		inst->AddMember(0xec2, nullptr, 0);
		inst->AddMember(0x7d6, nullptr, 0);
		inst->SetField60(&Handler_6FAE20);
		inst->AddMethod(0x13a, &Handler_6FAE20, &State_6FAED0);
		inst->AddMethod(0x161, &Handler_6FAE20, &InitialFrame);
		inst->AddMethod(0x1e7, &Handler_6FAE20, &State_6FAEC0);
		inst->AddMethod(0x280, &Handler_6FA1E0, &State_6FA230);
		inst->AddMethod(0x280, &Handler_6FA290, &State_6FAA90);
		inst->AddMethod(0x284, &Handler_6FA1E0, &State_6FA670);
		inst->AddMethod(0x440, &Handler_6FAE20, &State_6FAFE0);
		inst->AddMethod(0x480, &Handler_6FAE20, &State_6FAEA0);
		inst->AddMethod(0x483, &Handler_6FA1E0, &State_6FA260);
		inst->AddMethod(0x483, &Handler_6FA290, &State_6FA2E0);
		inst->AddLocal(&Handler_6FAE20, tTRUTH);
		inst->AddLocal(&Handler_6FAE20, tTRUTH);
		inst->AddLocal(&Handler_6FA1E0, nullptr);
		inst->AddLocal(&Handler_6FA290, nullptr);
		inst->CalculateSize();

		return inst;
	};
};

HUD_root::Create();
