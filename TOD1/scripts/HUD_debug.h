//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6A31B0, Handler_6A2B80 @0x6A2B80 (field_60), Handler_6A2BF0
//    @0x6A2BF0, Handler_6A2E60 @0x6A2E60, State_6A2E00 @0x6A2E00,
//    State_6A2FA0 @0x6A2FA0, State_6A2FF0 @0x6A2FF0, State_6A30A0 @0x6A30A0,
//    State_6A3180 @0x6A3180, Helper_6A2C40 @0x6A2C40.
//
//  HUD_debug is the developer overlay ("HUD_debug", Node): it keeps the
//  cheat toggles (god mode / unlimited ammo), rewrites the Cheats_TB and
//  Camera_TB text children when they change, and displays camera speed /
//  distance while the debug HUD is enabled.
class HUD_debug : public Scriptbaked
{
public:
	//  Purpose: per-frame guard shared by most handlers (native inline
	//  @0x6A2B80..0x6A2BD5): park the thread for one frame when the
	//  script has no saved callstack reference; a frame already booked
	//  (SleepRealTime) skips the scene-time read.
	static void ParkTail(ScriptThread* thread)
	{
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: native @0x4778D0 ReleaseMemory on an owned string word
	//  (master_control_load_ctrl / character_animation_ctrl copy): free
	//  the pool-strdup copy and zero the slot. Handler_6A2E60's release
	//  tail frees both of its baked string locals this way.
	static void ReleaseStringWord_4778D0(uint32_t& word)
	{
		if (word)
		{
			delete[] (char*)(uintptr_t)word;
			word = 0;
		}
	}

	//  Purpose: native @0x6A2B80 (objdump) — field_60 / method 0x13A
	//  thread handler: state 0 parks one frame (Handler_6A2BF0's shape
	//  without a state write); states 1/2 pop with -1 and either keep
	//  the word (result 1) or release it; other states release.
	static void Handler_6A2B80(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			ParkTail(thread);
			return;
		}

		if (state == 1 || state == 2)
		{
			if (!thread->HasCallStackRef())
			{
				thread->PopFromCallstack();
				return;
			}

			const int result = thread->PopFromStackAndSetCurrent(-1);

			if (result == 1)
				return;

			thread->PopFromCallstack();
			return;
		}

		thread->PopFromCallstack();
	}

	//  Purpose: native @0x6A2BF0 (objdump) — method 0x11E thread
	//  handler: state 0 sets state 1 and sleeps indefinitely
	//  (SetSleepTime(-1, false)); states 1/2 pop with 2 and keep a
	//  pending word (result 1), otherwise release.
	static void Handler_6A2BF0(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;
		}

		if (state == 1 || state == 2)
		{
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);

				if (result == 1)
					return;
			}
		}

		thread->PopFromCallstack();
	}

	//  Purpose: native @0x6A2E60 (objdump) — thread handler for
	//  methods 0x11F/0x437/0x4B5 (baked with two string locals): jump
	//  table @0x6A2F90 over the stack state. State 0 resizes by two,
	//  clears the pair, signals method 0x437 on the frame node with the
	//  camera speed/distance pair taken from the CacheScriptNode chain
	//  ([0xA3B58C] params[0x254] -> params[0x28] -> params[0x24/0x28]),
	//  then state 2 + sleep -1. State 1 pops with 1 and goes to state 2
	//  + sleep; states 2/3 pop with 3 and keep a pending word, falling
	//  through to the release tail (frees both string words, drops two
	//  message counts, PopFromCallstack).
	static void Handler_6A2E60(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			thread->AdjustStackSize(2);

			int* const words = (int*)(uintptr_t)thread->CurrentLocalSlot(0);
			words[0] = 0;
			words[1] = 0;

			Node* const cache = CacheScriptNode;
			int args[2];
			args[0] = 0;
			args[1] = 0;

			if (cache)
			{
				Node* const avatar = (Node*)(uintptr_t)cache->m_Parameters[0x254 / sizeof(uint32_t)];

				if (avatar)
				{
					Node* const rig = (Node*)(uintptr_t)avatar->m_Parameters[0x28 / sizeof(uint32_t)];

					if (rig)
						args[0] = (int)rig->m_Parameters[0x24 / sizeof(uint32_t)];
				}
			}

			if (cache)
			{
				Node* const avatar = (Node*)(uintptr_t)cache->m_Parameters[0x254 / sizeof(uint32_t)];

				if (avatar)
				{
					Node* const rig = (Node*)(uintptr_t)avatar->m_Parameters[0x28 / sizeof(uint32_t)];

					if (rig)
						args[0] = (int)rig->m_Parameters[0x24 / sizeof(uint32_t)];
				}
			}

			//  Native sends the pair on the frame node ([thread+0x40])->[0].
			if (ScriptThread* const self = thread)
			{
				Node* const frameNode = (Node*)(uintptr_t)self->StackSlotAt(0);

				if (frameNode)
					frameNode->TriggerGlobalScript(0x437, args);
			}

			//  State 1's body is the fall-through target of state 0.
			if (!thread->HasCallStackRef())
			{
				if (ScriptThread* const self = thread)
				{
					if (Node* const frameNode = (Node*)(uintptr_t)self->StackSlotAt(0))
						(void)frameNode;
				}
				thread->SetCurrentStackState(2);
				thread->SetSleepTime(-1.0f, false);
				return;
			}

			const int result = thread->PopFromStackAndSetCurrent(1);

			if (result == 1)
				return;

			if (result != -1)
			{
				thread->SetCurrentStackState(2);
				thread->SetSleepTime(-1.0f, false);
				return;
			}
		}
		else if (state == 1)
		{
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(3);

				if (result == 1)
					return;

				if (result != -1)
				{
					thread->SetCurrentStackState(2);
					thread->SetSleepTime(-1.0f, false);
					return;
				}
			}
			else
			{
				thread->SetCurrentStackState(2);
				thread->SetSleepTime(-1.0f, false);
				return;
			}
		}
		else if (state <= 3)
		{
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(3);

				if (result == 1)
					return;
			}
		}

		//  Release tail @0x6A2F60.
		{
			int* const words = (int*)(uintptr_t)thread->CurrentLocalSlot(0);
			ReleaseStringWord_4778D0(reinterpret_cast<uint32_t&>(words[0]));
			ReleaseStringWord_4778D0(reinterpret_cast<uint32_t&>(words[1]));
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		}
	}

	//  Purpose: native @0x6A2E00 (objdump) — state function for method
	//  0x13A: pulls a node out of the caller's local slot (Helper_6A2C40
	//  on the first parameter when it is null), then binds this state to
	//  Handler_6A2BF0 (thread) / Handler_6A2B80 (local) for the node and
	//  the "HUD_debug" global script ([410-slot registry slot 116]),
	//  then DecreaseStateMessageCount.
	static void State_6A2E00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;

		Node* target = (Node*)(uintptr_t)node->m_Parameters[0x04 / sizeof(uint32_t)];

		if (!target)
		{
			int slot = 0;
			Helper_6A2C40(thread, &slot);
			target = (Node*)(uintptr_t)slot;
		}

		if (!target)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		thread->StoreMethodInformation(&Handler_6A2BF0, 0, &Handler_6A2B80,
		                               target,
		                               (Scriptbaked*)GlobalScriptsArray[116]);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: native @0x6A2FA0 (objdump) — state function for method
	//  0x11F: clears both text children (SetText("") @0x8FD8F0 on
	//  params[4] and params[6]), then re-binds this state's thread to
	//  Handler_6A2E60 with Handler_6A2BF0 as the continuation and the
	//  "HUD_debug" global script, then DecreaseStateMessageCount.
	static void State_6A2FA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;

		if (Node* const first = (Node*)(uintptr_t)node->m_Parameters[0x10 / sizeof(uint32_t)])
			((TextBox*)first)->SetText("");

		if (Node* const second = (Node*)(uintptr_t)node->m_Parameters[0x18 / sizeof(uint32_t)])
			((TextBox*)second)->SetText("");

		thread->StoreMethodInformation(&Handler_6A2BF0, 0, &Handler_6A2E60,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[116]);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: native @0x6A2FF0 (objdump) — state function for method
	//  0x4B5: rebuilds the Cheats_TB line ("God mode: %s (F5)\nUnlimited
	//  ammo: %s (F6)" @0x9C2CDC with "ON"/"ON" defaults @0x9C2D0C) into
	//  the text box found at params[8], clearing both flags words
	//  afterwards; the per-cheat strings are chosen from params[0]/[1].
	static void State_6A2FF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;

		const char* const god = node->m_Parameters[0x00 / sizeof(uint32_t)] ? "ON" : "OFF";
		const char* const ammo = node->m_Parameters[0x04 / sizeof(uint32_t)] ? "ON" : "OFF";

		char text[128];
		snprintf(text, sizeof(text), "God mode: %s (F5)\nUnlimited ammo: %s (F6)", god, ammo);

		if (Node* const target = (Node*)(uintptr_t)node->m_Parameters[0x08 / sizeof(uint32_t)])
			((TextBox*)target)->SetText(text);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: native @0x6A30A0 (objdump) — state function for method
	//  0x437: writes the camera speed / distance readout
	//  ("Camera speed: %.2n km/h\nDistance: %.2n m" @0x9C2CB0) into the
	//  Camera_TB text box at params[8], formatted from the two words the
	//  caller parked in this thread's local slot pair, then
	//  DecreaseStateMessageCount.
	static void State_6A30A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;

		int* const words = (int*)(uintptr_t)thread->CurrentLocalSlot(0);
		const int speed = words[0];
		const int distance = words[1];

		char text[128];
		snprintf(text, sizeof(text), "Camera speed: %.2n km/h\nDistance: %.2n m",
		         (double)speed, (double)distance);

		if (Node* const target = (Node*)(uintptr_t)node->m_Parameters[0x08 / sizeof(uint32_t)])
			((TextBox*)target)->SetText(text);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: native @0x6A3180 (objdump) — state function for method
	//  0x11E: initial binding. Stores Handler_6A2BF0 as thread handler
	//  with Handler_6A2E60 as the local continuation for the current
	//  node and the "HUD_debug" global script, then
	//  DecreaseStateMessageCount.
	static void State_6A3180(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_6A2BF0, 0, &Handler_6A2E60,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[116]);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: native @0x6A2C40 (objdump) — caller-slot node resolver
	//  used by State_6A2E00 when the baked parameter is null: locates
	//  the "Camera_TB"/"Cheats_TB" children under the node named by the
	//  caller's local slot and hands the target node back through the
	//  out slot.
	static void Helper_6A2C40(ScriptThread* thread, int* outNode)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;

		if (Node* const camera = node->FindNode("Camera_TB"))
		{
			*outNode = (int)camera;
			return;
		}

		if (Node* const cheats = node->FindNode("Cheats_TB"))
			*outNode = (int)cheats;
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_debug", "Node", false, true);

		inst->SetField60(&Handler_6A2B80);

		inst->AddMember(0x1087, (char*)"true", 0);
		inst->AddMember(0x1088, (char*)"true", 0);
		inst->AddMember(0x1089, (char*)"true", 0);
		inst->AddMember(0x108a, nullptr, 0);
		inst->AddMember(0x108b, nullptr, 0);
		inst->AddMember(0x108c, nullptr, 0);

		inst->AddMethod(0x11E, &Handler_6A2BF0, &State_6A3180);
		inst->AddMethod(0x11F, &Handler_6A2E60, &State_6A2FA0);
		inst->AddMethod(0x13A, &Handler_6A2B80, &State_6A2E00);
		inst->AddMethod(0x437, &Handler_6A2E60, &State_6A30A0);
		inst->AddMethod(0x4B5, &Handler_6A2E60, &State_6A2FF0);

		inst->AddLocal(&Handler_6A2B80, nullptr);
		inst->AddLocal(&Handler_6A2BF0, nullptr);
		inst->AddLocal(&Handler_6A2E60, tSTRING);
		inst->AddLocal(&Handler_6A2E60, tSTRING);

		inst->CalculateSize();

		return inst;
	};
};

HUD_debug::Create();
