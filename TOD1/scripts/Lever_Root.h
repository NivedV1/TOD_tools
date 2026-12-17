class Lever_Root : public Scriptbaked
{
public:
	//  Native 0x62E140 helper (same as bird_root Helper_62E140):
	//  node = CurrentScriptNode; bail when target == node params[0x84],
	//  node params[0x88] != 0, or target == 0; else target
	//  SetFlags((flags & 0xFFE) | 1) (sets the Disable bit 0).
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

	//  Thread flags byte holding native [thread+0x34] bits 24..31
	//  (bit 2 = Suspended, bit 3 = MarkedForSuspend); the port object
	//  layout differs from the native offsets, hence the offsetof probe
	//  (same device as master_control's OtherThreadFlagsByte).
	static unsigned char& ThreadFlagsByte(ScriptThread* thread)
	{
		struct FlagsProbe : ScriptThread
		{
			static size_t FlagsOffset()
			{
				return offsetof(FlagsProbe, m_ThreadFlags);
			}
		};
		return *reinterpret_cast<unsigned char*>(
			reinterpret_cast<char*>(thread) + FlagsProbe::FlagsOffset());
	}

	//  Purpose: native @0x501050 suspend-mark helper (GOG has the real
	//  body at this VA; the old dump's @13126A0 SecuROM dispatch does
	//  not exist in GOG): ecx = script thread; calls IsThreadExists
	//  @48CC50 and sets MarkedForSuspend (bit 27, 0x08000000) in the
	//  flag word at +0x34 when the thread is still registered, else
	//  Suspended (bit 26, 0x04000000). Invoked on a child node's script
	//  thread (m_ScriptData->m_ScriptThread).
	static void WakeThread_501050(ScriptThread* thread)
	{
		if (!thread)
			return;
		unsigned char& flags = ThreadFlagsByte(thread);
		if (ScriptThread::IsThreadExists(thread))
			flags |= (unsigned char)0x08;
		else
			flags |= (unsigned char)0x04;
	}

	//  Park thread handler @0x728D10 (field_60; thread handler for method
	//  0x13A; REA observed FUN_00728d10): like the other park handlers but
	//  with NO AdjustStackSize on state 0 and NO stack-size decrement on
	//  the pop paths (states 1/2 pop via @48E8F0(2), default pops).
	static void Handler_728D10(ScriptThread* thread)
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

	//  Paired state handler for method 0x13A (@0x728D80, objdump): when
	//  the node's DisabledOnCutscene flag bit 28 (node+0x28 >> 28) is set
	//  and it has a first child: HasProperty("AllowActivate") on the
	//  child (@86A0E0); on hit, CallPropertySetter(0x5B3, &zero)
	//  (@86A6C0; native zeroes the result word first), then
	//  Helper_62E140(thread, &firstChild) under CommonScriptNode
	//  (@A3B590, left set as native). If no callstack ref: suspend-mark
	//  (@501050, WakeThread_501050 above) the first child's script
	//  thread, then the first grandchild's. Always ends with
	//  DecreaseStateMessageCount @48CD50. (Null guards on the
	//  script-data chain are port-side; native dereferences directly.)
	static void State_728D80(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;

		if (((node->m_Flags.m_Flags >> 28) & 1) != 0 && node->m_FirstChild)
		{
			Node* firstChild = node->m_FirstChild;
			int ga[2] = {0, (int)"AllowActivate"};
			firstChild->HasProperty(ga);
			if (ga[0] != 0)
			{
				int zero = 0;
				firstChild->CallPropertySetter(0x5B3, &zero);

				ScriptThread::CurrentScriptNode = CommonScriptNode;
				int targetWord = (int)(uintptr_t)firstChild;
				Helper_62E140(thread, &targetWord);

				if (!thread->HasCallStackRef())
				{
					if (firstChild->m_ScriptData && firstChild->m_ScriptData->m_ScriptThread)
						WakeThread_501050(firstChild->m_ScriptData->m_ScriptThread);

					Node* grandChild = firstChild->m_FirstChild;
					if (grandChild && grandChild->m_ScriptData && grandChild->m_ScriptData->m_ScriptThread)
						WakeThread_501050(grandChild->m_ScriptData->m_ScriptThread);
				}
			}
		}

		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Lever_Root", "Node", false, false);

		//  *(inst+0x60) = FUN_00728D10 (REA @0x728E60, observed).
		inst->SetField60(&Handler_728D10);

		inst->AddMember(0x11b1, (char*)"1", 0);
		inst->AddMember(0x11b2, (char*)"0", 0);
		inst->AddMember(0x11b3, (char*)"50", 0);

		//  Method registration in @0x728E60 (observed): 0x13A (thread
		//  @728D10, state @728D80).
		inst->AddMethod(0x13a, &Handler_728D10, &State_728D80);

		//  Local registration in @0x728E60 (observed): (@728D10, null).
		inst->AddLocal(&Handler_728D10, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

Lever_Root::Create();
