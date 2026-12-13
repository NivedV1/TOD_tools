class HUD_root : public Scriptbaked
{
public:
	// Park the HUD root between startup broadcasts and HUD mode changes.
	static void Park(ScriptThread* thread)
	{
		thread->SetCurrentStackState(1);
		thread->SetSleepTime(-1.f, false);
	}

	// Resolve the authored intermission controller during initialize_local (@6FA310).
	static void Initialize(ScriptThread* thread, void*)
	{
		Node* root = thread->CurrentCallStackNode();
		root->m_Parameters[0x30/4] = (uint32_t)(uintptr_t)root->FindNode("InterMission_HUD");
		thread->DecreaseStateMessageCount();
	}

	// Initial-frame broadcasts precede init_cache's MenuType assignment.
	// Keep the HUD thread alive until the start menu request arrives.
	static void InitialFrame(ScriptThread* thread, void*)
	{
		if (thread->CallStackDepth() == 1)
		{
			thread->PushToCallStack(&WaitForMenu, 0, thread->CurrentCallStackNode(), nullptr);
			thread->SetSleepFlags(false, false);
		}
		thread->DecreaseStateMessageCount();
	}

	// Dispatch command_do_menu to InterMission_HUD (native HUD sends
	// @6FA244/@6FADDB). The realtime-input mode transition is unported,
	// so observe the mode written by init_cache instead of its notification.
	static void WaitForMenu(ScriptThread* thread)
	{
		auto* params = thread->CurrentCallStackNode()->m_Parameters;
		Node* target = (Node*)(uintptr_t)params[0x30/4];
		if (params[0x50/4] == 1 && Node::IsLiveRegisteredNode(target))
		{
			target->TriggerGlobalScript(0x482, nullptr);
			thread->SetSleepTime(-1.f, false);
			return;
		}
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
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
		inst->SetField60(&Park);
		inst->AddMethod(0x13a, &Park, &Initialize);
		inst->AddMethod(0x161, &Park, &InitialFrame);
		inst->AddLocal(&Park, nullptr);
		inst->AddLocal(&WaitForMenu, nullptr);
		// Remaining non-startup handlers are still unported.
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_root::Create();