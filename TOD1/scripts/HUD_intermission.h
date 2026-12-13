class HUD_intermission : public Scriptbaked
{
public:
	// Retain the base handler for setup calls while the page thread runs.
	static void Park(ScriptThread* thread)
	{
		thread->SetCurrentStackState(1);
		thread->SetSleepTime(-1.f, false);
	}

	// Resolve the intermission menu's authored children on initial_frame (@6C0BA0).
	static void Initialize(ScriptThread* thread, void*)
	{
		Node* hud = thread->CurrentCallStackNode();
		auto* params = hud->m_Parameters;
		params[0x80/4] = (uint32_t)(uintptr_t)hud->FindNode("SettingsMenu");
		params[0x7C/4] = (uint32_t)(uintptr_t)hud->FindNode("MenuActive");
		params[0x70/4] = (uint32_t)(uintptr_t)hud->FindNode("SelectionSpr");
		thread->DecreaseStateMessageCount();
	}

	// command_do_menu (@6D62D0) requests the start page on the next HUD tick.
	static void Open(ScriptThread* thread, void*)
	{
		Node* hud = thread->CurrentCallStackNode();
		auto* params = hud->m_Parameters;
		params[0x174/4] = hud->GetParent()->m_Parameters[0x50/4]; // CurrentMenuType
		if (params[0x174/4] == 1 && thread->CallStackDepth() == 1)
		{
			// The start page uses screen coordinates. Its parent carries a
			// scene translation that would shift every border and label
			// relative to the separately loaded StartMap artwork.
			Vector4f origin;
			hud->GetPos(origin);
			origin.x = origin.y = 0.f;
			hud->SetPos(origin);
			params[0x254/4] = 1;
			thread->PushToCallStack(&Update, 0, hud, nullptr);
			thread->SetSleepFlags(false, false);
		}
		thread->DecreaseStateMessageCount();
	}

	// Return menu row nodes in authored order. Fragment loading prepends siblings.
	static std::vector<Node*> Rows(Node* hud)
	{
		std::vector<Node*> rows;
		Node* folder = (Node*)(uintptr_t)hud->m_Parameters[0x7C/4];
		if (Node::IsLiveRegisteredNode(folder))
			for (Node* row = folder->m_FirstChild; row; row = row->m_NextSibling)
				if (row->GetName() && !std::strcmp(row->GetName(), "MenuEntry"))
					rows.push_back(row);
		std::reverse(rows.begin(), rows.end());
		return rows;
	}

	// Align SelectionSpr with the focused entry without changing its authored X.
	static void Focus(Node* hud, Node* row)
	{
		Node* selection = (Node*)(uintptr_t)hud->m_Parameters[0x70/4];
		if (!Node::IsLiveRegisteredNode(selection))
			return;
		Vector4f pos, label;
		selection->GetPos(pos);
		row->GetPos(label);
		pos.y = label.y;
		selection->SetPos(pos);
		HUD_SettingsMenu::Show(selection, true);
		// The selection strip needs dark lettering on the focused row.
		auto* list = (std::vector<char>*)(uintptr_t)hud->m_Parameters[0x240/4];
		if (!list)
			return;
		for (size_t i = 0; i + sizeof(Node*) <= list->size(); i += sizeof(Node*))
		{
			Node* item;
			std::memcpy(&item, list->data() + i, sizeof(item));
			if (Node::IsLiveRegisteredNode(item) && EntityType::IsParentOf(tTextBox, item))
				static_cast<TextBox*>(item)->SetTextColor(item == row
					? ColorRGB(0.f, 0.f, 0.f, 1.f) : ColorRGB(1.f, 1.f, 1.f, 1.f));
		}
	}

	// Bind each s_TaxiZapOptions record to its own textbox (@6B3FF0).
	static void SetupEntries(ScriptThread* thread, void*)
	{
		Node* hud = thread->CurrentCallStackNode();
		auto* params = hud->m_Parameters;
		auto* entries = (std::vector<char>*)(uintptr_t)params[0x23C/4];
		auto rows = Rows(hud);
		Node* slot = static_cast<Node*>(hud->GetScene())->FindNode("Menu_TextSlot");
		using Entry = HUD_SettingsMenu::Entry;
		if (entries && slot)
		{
			size_t count = std::min(rows.size(), entries->size() / sizeof(Entry));
			auto* list = (std::vector<char>*)(uintptr_t)params[0x240/4]; // EntryList
			if (list)
			{
				hud->_86B4B0(128);
				list->resize(count * sizeof(Node*));
				if (count)
					std::memcpy(list->data(), rows.data(), list->size());
			}
			for (size_t i = 0; i < rows.size(); ++i)
			{
				if (i >= count)
				{
					HUD_SettingsMenu::Show(rows[i], false);
					continue;
				}
				Entry item;
				char* record = entries->data() + i * sizeof(item);
				std::memcpy(&item, record, sizeof(item));
				item.node = (uint32_t)(uintptr_t)rows[i];
				std::memcpy(record, &item, sizeof(item));
				HUD_SettingsMenu::Label(rows[i], slot, item.text);
			}
			const unsigned focus = params[0x24C/4];
			if (focus < count)
				Focus(hud, rows[focus]);
		}
		thread->DecreaseStateMessageCount();
	}

	// The up/down branches of command_navigate_menu (@6CE3C0) wrap
	// ZapMenuFocus at both ends and refresh the selection on a change.
	static void Navigate(ScriptThread* thread, void* args)
	{
		Node* hud = thread->CurrentCallStackNode();
		auto* params = hud->m_Parameters;
		const int direction = args ? *static_cast<int*>(args) : -1;
		auto* list = (std::vector<char>*)(uintptr_t)params[0x240/4];
		const int count = list ? list->size() / sizeof(Node*) : 0;
		if (params[0x258/4] && count > 0 && (direction == 0 || direction == 1))
		{
			const unsigned next = (params[0x24C/4] + count + (direction ? 1 : -1)) % count;
			Node* row;
			std::memcpy(&row, list->data() + next * sizeof(row), sizeof(row));
			if (Node::IsLiveRegisteredNode(row))
			{
				hud->_86B4B0(0x83);
				params[0x24C/4] = next;
				Focus(hud, row);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	// Resolve a node-valued parameter word (native params store node
	// pointers as u32; validate alignment before casting).
	static Node* ParamNode(Node* node, const unsigned byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		const uint32_t word = node->m_Parameters[byteOffset / sizeof(uint32_t)];
		return (word >= 0x1000000 && (word & 3) == 0) ? (Node*)(uintptr_t)word : nullptr;
	}

	// Confirm the focused row (Enter). Native flow: the realtime input
	// controller sets the params+0x2C0 one-shot and @6CECE0 dispatches
	// @6CA2D0, which reads the focused entry (@6CA2DD) and, per action,
	// sends to master_control_load_ctrl. That controller is unported,
	// so poll the Enter edge here (same bridge as Navigate) and dispatch
	// on the entry action from @704D10 (13=New Game, 15=Load, 9=Options,
	// 16=Credits, 14=Quit).
	static void Confirm(Node* hud)
	{
		auto* params = hud->m_Parameters;
		auto* entries = (std::vector<char>*)(uintptr_t)params[0x23C/4];
		if (!entries || !params[0x258/4])
			return;
		using Entry = HUD_SettingsMenu::Entry;
		const unsigned focus = params[0x24C/4];
		if (focus >= entries->size() / sizeof(Entry))
			return;
		Entry item;
		std::memcpy(&item, entries->data() + focus * sizeof(Entry), sizeof(item));

		hud->_86B4B0(0xA1);
		params[0x29C/4] = item.action; // confirm-pending action slot (@6CA2D0)
		params[0x2C0/4] = 1;           // @6CA2D0 one-shot (@6CECE0 case 0)

		switch (item.action)
		{
		case 13: // New Game: master_control_load_ctrl method 0x403
			// (@6CA723 / @6CE1CA send {0} to the receiver at
			// Cache params+0x254 -> params+0x4C).
			if (Node* receiver = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4C))
			{
				uint32_t args[1] = {0};
				receiver->TriggerGlobalScript(0x403, args);
			}
			break;
		default:
			// Load/Options/Credits/Quit page dispatch (@6CA2D0 branches
			// per action) is not ported yet; keep the menu responsive.
			hud->_86B4B0(0x83);
			break;
		}
	}

	// Run the startup branch of the menu thread (@6CECE0, call site @6CF37D).
	static void Update(ScriptThread* thread)
	{
		Node* hud = thread->CurrentCallStackNode();
		auto* params = hud->m_Parameters;
		Node* settings = (Node*)(uintptr_t)params[0x80/4];
		if (params[0x254/4] && Node::IsLiveRegisteredNode(settings))
		{
			params[0x254/4] = 0;
			params[0x258/4] = 1;
			settings->TriggerGlobalScript(0x47F, nullptr);
		}
		else if (params[0x258/4] && g_InputKeyboard && g_InputKeyboard->m_Acquired)
		{
			// PC arrow press edges until RealTimeInputCtrl populates the
			// ControlDict bindings. Keep navigation on the script command.
			const auto* keys = g_InputKeyboard->m_ButtonStates;
			if ((keys[0xC8] | keys[0xD0]) & 1)
			{
				int direction = (keys[0xD0] & 1) ? 1 : 0;
				hud->TriggerGlobalScript(0x3C2, &direction);
			}
			if (keys[0x1C] & 1) // DIK_RETURN confirm edge
				Confirm(hud);
		}
		thread->SetCurrentStackState(1);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_intermission", "Node", false, true);
		
		inst->AddMember(0xf6d, nullptr, 0);
		inst->AddMember(0xf6e, nullptr, 0);
		inst->AddMember(0xf6f, nullptr, 0);
		inst->AddMember(0xf70, nullptr, 0);
		inst->AddMember(0xf71, nullptr, 0);
		inst->AddMember(0xf72, nullptr, 0);
		inst->AddMember(0xeb8, nullptr, 0);
		inst->AddMember(0xeb9, nullptr, 0);
		inst->AddMember(0xf73, nullptr, 0);
		inst->AddMember(0xf74, nullptr, 0);
		inst->AddMember(0xf75, (char*)"-300.000000", 0);
		inst->AddMember(0xf76, (char*)"false", 0);
		inst->AddMember(0xc1a, nullptr, 0);
		inst->AddMember(0xf77, nullptr, 0);
		inst->AddMember(0xeb7, nullptr, 0);
		inst->AddMember(0xf78, nullptr, 0);
		inst->AddMember(0xf79, nullptr, 0);
		inst->AddMember(0xf7a, nullptr, 0);
		inst->AddMember(0xf7b, nullptr, 0);
		inst->AddMember(0xf7c, nullptr, 0);
		inst->AddMember(0xf7d, nullptr, 0);
		inst->AddMember(0xf7e, nullptr, 0);
		inst->AddMember(0xf7f, nullptr, 0);
		inst->AddMember(0xf80, nullptr, 0);
		inst->AddMember(0xf81, nullptr, 0);
		inst->AddMember(0xf82, nullptr, 0);
		inst->AddMember(0xf83, nullptr, 0);
		inst->AddMember(0xf84, nullptr, 0);
		inst->AddMember(0xf85, nullptr, 0);
		inst->AddMember(0xf86, nullptr, 0);
		inst->AddMember(0xf87, nullptr, 0);
		inst->AddMember(0xf88, nullptr, 0);
		inst->AddMember(0xf89, nullptr, 0);
		inst->AddMember(0xf8a, (char*)"0", 0);
		inst->AddMember(0xf8b, (char*)"11", 0);
		inst->AddMember(0xf8c, (char*)"0", 0);
		inst->AddMember(0xf8d, (char*)"0", 0);
		inst->AddMember(0xf8e, (char*)"0", 0);
		inst->AddMember(0xf8f, (char*)"false", 0);
		inst->AddMember(0xf90, (char*)"0", 0);
		inst->AddMember(0xf91, (char*)"0", 0);
		inst->AddMember(0xf92, (char*)"0", 0);
		inst->AddMember(0xf93, (char*)"1", 0);
		inst->AddMember(0xf94, (char*)"2", 0);
		inst->AddMember(0xf95, (char*)"-1", 0);
		inst->AddMember(0xb60, (char*)"false", 0);
		inst->AddMember(0xf96, nullptr, 0);
		inst->AddMember(0xf97, nullptr, 0);
		inst->AddMember(0xf98, (char*)"0", 0);
		inst->AddMember(0xf99, (char*)"0", 0);
		inst->AddMember(0xf9a, (char*)"false", 0);
		inst->AddMember(0xf9b, (char*)"0.000000", 0);
		inst->AddMember(0xf9c, (char*)"0.000000", 0);
		inst->AddMember(0xf9d, (char*)"0.000000", 0);
		inst->AddMember(0xf9e, (char*)"0.000000", 0);
		inst->AddMember(0xf9f, (char*)"1", 0);
		inst->AddMember(0xfa0, (char*)"1", 0);
		inst->AddMember(0xfa1, (char*)"0.000000", 0);
		inst->AddMember(0xfa2, (char*)"false", 0);
		inst->AddMember(0xfa3, (char*)"false", 0);
		inst->AddMember(0xfa4, nullptr, 0);
		inst->AddMember(0xfa5, nullptr, 0);
		inst->AddMember(0xfa6, (char*)"false", 0);
		inst->AddMember(0xeab, nullptr, 0);
		inst->AddMember(0xfa7, nullptr, 0);
		inst->AddMember(0xfa8, nullptr, 0);
		inst->AddMember(0xfa9, nullptr, 0);
		inst->AddMember(0xfaa, (char*)"-1", 0);
		inst->AddMember(0xeb1, (char*)"-1", 0);
		inst->AddMember(0xeaa, nullptr, 0);
		inst->AddMember(0x7d5, (char*)"0", 0);
		inst->AddMember(0xb5c, (char*)"false", 0);
		inst->AddMember(0xfab, nullptr, 0);
		inst->AddMember(0xfac, nullptr, 0);
		inst->AddMember(0xfad, (char*)"0", 0);
		inst->AddMember(0x7fc, (char*)"0", 0);
		inst->AddMember(0x7fb, nullptr, 0);
		inst->AddMember(0xc01, (char*)"0", 0);
		inst->AddMember(0xfae, nullptr, 0);
		inst->AddMember(0xc05, nullptr, 0);
		inst->AddMember(0xfaf, nullptr, 0);
		inst->AddMember(0xc1e, nullptr, 0);
		inst->AddMember(0xc1d, (char*)"15", 0);
		inst->AddMember(0xc1c, (char*)"0", 0);
		inst->AddMember(0x820, (char*)"-1", 0);
		inst->AddMember(0xfb0, nullptr, 0);
		inst->AddMember(0xfb1, (char*)"0", 0);
		inst->AddMember(0xfb2, (char*)"0", 0);
		inst->AddMember(0xfb3, (char*)"false", 0);
		inst->AddMember(0xfb4, (char*)"false", 0);
		inst->AddMember(0xfb5, (char*)"0.000000", 0);
		inst->AddMember(0xfb6, nullptr, 0);
		inst->AddMember(0xfb7, nullptr, 0);
		inst->AddMember(0xfb8, (char*)"0", 0);
		inst->AddMember(0xfb9, (char*)"0", 0);
		inst->AddMember(0xfba, (char*)"0", 0);
		inst->AddMember(0xfbb, (char*)"false", 0);
		inst->AddMember(0xfbc, (char*)"false", 0);
		inst->AddMember(0xfbd, (char*)"false", 0);
		inst->AddMember(0xfbe, (char*)"1", 0);
		inst->AddMember(0xfbf, nullptr, 0);
		inst->AddMember(0xfc0, nullptr, 0);
		inst->AddMember(0xfc1, nullptr, 0);
		inst->AddMember(0xfc2, nullptr, 0);
		inst->AddMember(0xfc3, nullptr, 0);
		inst->AddMember(0xfc4, nullptr, 0);
		inst->AddMember(0xfc5, nullptr, 0);
		inst->AddMember(0xfc6, nullptr, 0);
		inst->AddMember(0xfc7, nullptr, 0);
		inst->AddMember(0xfc8, nullptr, 0);
		inst->AddMember(0xfc9, (char*)"0", 0);
		inst->AddMember(0xfca, (char*)"0", 0);
		inst->AddMember(0xfcb, (char*)"0", 0);
		inst->AddMember(0xfcc, nullptr, 0);
		inst->AddMember(0xa5e, nullptr, 0);
		inst->AddMember(0xfcd, nullptr, 0);
		inst->AddMember(0xa5f, nullptr, 0);
		inst->AddMember(0xfce, nullptr, 0);
		inst->AddMember(0xfcf, nullptr, 0);
		inst->AddMember(0xfd0, nullptr, 0);
		inst->AddMember(0xfd1, nullptr, 0);
		inst->AddMember(0xfd2, nullptr, 0);
		inst->AddMember(0xf20, nullptr, 0);
		inst->AddMember(0xfd3, nullptr, 0);
		inst->AddMember(0xfd4, nullptr, 0);
		inst->AddMember(0xfd5, nullptr, 0);
		inst->AddMember(0xfd6, nullptr, 0);
		inst->AddMember(0xe9e, nullptr, 0);
		inst->AddMember(0xfd7, nullptr, 0);
		inst->AddMember(0xfd8, (char*)"6", 0);
		inst->AddMember(0xfd9, (char*)"2", 0);
		inst->AddMember(0xea4, (char*)"0", 0);
		inst->AddMember(0xfda, (char*)"0", 0);
		inst->AddMember(0xfdb, (char*)"false", 0);
		inst->AddMember(0xfdc, (char*)"false", 0);
		inst->AddMember(0xfdd, (char*)"false", 0);
		inst->AddMember(0xfde, (char*)"false", 0);
		inst->AddMember(0xfdf, (char*)"false", 0);
		inst->AddMember(0xfe0, (char*)"false", 0);
		inst->AddMember(0xfe1, (char*)"false", 0);
		inst->AddMember(0xfe2, (char*)"false", 0);
		inst->AddMember(0xfe3, (char*)"false", 0);
		inst->AddMember(0xfe4, (char*)"false", 0);
		inst->AddMember(0xfe5, (char*)"false", 0);
		inst->AddMember(0xfe6, (char*)"false", 0);
		inst->AddMember(0xfe7, (char*)"false", 0);
		inst->AddMember(0xfe8, (char*)"false", 0);
		inst->AddMember(0xfe9, (char*)"false", 0);
		inst->AddMember(0xfea, (char*)"false", 0);
		inst->AddMember(0xfeb, (char*)"false", 0);
		inst->AddMember(0xfec, (char*)"false", 0);
		inst->AddMember(0xfed, (char*)"false", 0);
		inst->AddMember(0xfee, (char*)"false", 0);
		inst->AddMember(0xfef, (char*)"false", 0);
		inst->AddMember(0xff0, (char*)"false", 0);
		inst->AddMember(0xff1, (char*)"true", 0);
		inst->AddMember(0xff2, (char*)"false", 0);
		inst->AddMember(0xff3, (char*)"false", 0);
		inst->AddMember(0xff4, (char*)"false", 0);
		inst->AddMember(0xff5, (char*)"false", 0);
		inst->AddMember(0xff6, (char*)"false", 0);
		inst->AddMember(0xff7, (char*)"false", 0);
		inst->AddMember(0xff8, (char*)"false", 0);
		inst->AddMember(0xff9, (char*)"false", 0);
		inst->AddMember(0xffa, (char*)"false", 0);
		inst->AddMember(0xffb, (char*)"false", 0);
		inst->AddMember(0xffc, nullptr, 0);
		inst->AddMember(0xffd, nullptr, 0);
		inst->AddMember(0xffe, (char*)"false", 0);
		inst->AddMember(0xfff, (char*)"true", 0);
		inst->AddMember(0x1000, (char*)"false", 0);
		inst->AddMember(0x1001, (char*)"false", 0);
		inst->AddMember(0xcb8, (char*)"true", 0);
		inst->AddMember(0x1002, (char*)"false", 0);
		inst->AddMember(0x1003, (char*)"true", 0);
		inst->AddMember(0xeba, (char*)"false", 0);
		inst->AddMember(0xebb, (char*)"false", 0);
		inst->AddMember(0xebd, (char*)"false", 0);
		inst->AddMember(0xebc, (char*)"false", 0);
		inst->AddMember(0x1004, (char*)"false", 0);
		inst->AddMember(0x1005, (char*)"1", 0);
		inst->AddMember(0xea5, (char*)"false", 0);
		inst->AddMember(0x1006, (char*)"0.000000", 0);
		inst->AddMember(0x1007, nullptr, 0);
		inst->AddMember(0x1008, nullptr, 0);
		inst->AddMember(0x1009, nullptr, 0);
		inst->AddMember(0x100a, (char*)"true", 0);
		inst->AddMember(0x100b, (char*)"false", 0);
		inst->AddMember(0x100c, nullptr, 0);
		inst->AddMember(0x100d, nullptr, 0);
		inst->AddMember(0x100e, (char*)"0.680000 0.680000 1.000000", 0);
		inst->AddMember(0x100f, (char*)"0.700000 0.700000 1.000000", 0);
		inst->AddMember(0x1010, (char*)"0.100000", 0);
		inst->AddMember(0x1011, (char*)"true", 0);
		inst->AddMember(0x1012, (char*)"false", 0);
		inst->AddMember(0x1013, (char*)"0.000000", 0);
		inst->AddMember(0x1014, (char*)"0.000000", 0);
		inst->AddMember(0x1015, (char*)"0.000000", 0);
		inst->AddMember(0xd15, nullptr, 0);
		inst->AddMember(0xd16, nullptr, 0);
		inst->AddMember(0x1016, (char*)"0.000000", 0);
		inst->AddMember(0x1017, (char*)"0.000000", 0);
		inst->AddMember(0x1018, (char*)"-1", 0);
		inst->AddMember(0xc4a, (char*)"-1", 0);
		inst->AddMember(0xc48, (char*)"false", 0);
		inst->AddMember(0xc49, (char*)"0", 0);
		inst->AddMember(0x1019, nullptr, 0);
		inst->AddMember(0x101a, nullptr, 0);
		inst->AddMember(0xebe, (char*)"false", 0);
		inst->AddMember(0xead, (char*)"0", 0);
		inst->AddMember(0xeaf, (char*)"0", 0);
		inst->AddMember(0xeae, (char*)"0", 0);
		inst->AddMember(0x101b, (char*)"0", 0);
		inst->AddMember(0x101c, (char*)"0", 0);
		inst->AddMember(0xeb6, (char*)"81", 0);
		inst->AddMember(0x101d, (char*)"310", 0);
		inst->AddMember(0x101e, (char*)"309", 0);
		inst->AddMember(0x101f, (char*)"49", 0);
		inst->AddMember(0x1020, (char*)"50", 0);
		inst->AddMember(0x1021, (char*)"146", 0);
		inst->AddMember(0x1022, (char*)"147", 0);
		inst->AddMember(0x1023, (char*)"148", 0);
		inst->AddMember(0xea8, (char*)"286", 0);
		inst->AddMember(0x1024, (char*)"183", 0);
		inst->AddMember(0x1025, (char*)"184", 0);
		inst->AddMember(0x1026, (char*)"102", 0);
		inst->AddMember(0x1027, (char*)"103", 0);
		inst->AddMember(0x1028, (char*)"7", 0);
		inst->AddMember(0x1029, (char*)"311", 0);
		inst->AddMember(0x102a, (char*)"0", 0);
		inst->AddMember(0x102b, (char*)"0", 0);
		inst->AddMember(0x102c, (char*)"0.320000 0.300000 1.000000", 0);
		inst->AddMember(0x102d, (char*)"0.400000 0.300000 1.000000", 0);
		inst->AddMember(0x102e, nullptr, 0);
		inst->AddMember(0xe74, nullptr, 0);
		inst->AddMember(0x102f, (char*)"false", 0);
		inst->AddMember(0x1030, (char*)"false", 0);
		inst->AddMember(0x1031, (char*)"false", 0);
		inst->AddMember(0x1032, (char*)"false", 0);
		inst->AddMember(0x1033, (char*)"false", 0);
		inst->AddMember(0x1034, (char*)"false", 0);
		inst->AddMember(0x1035, (char*)"false", 0);
		inst->AddMember(0x1036, (char*)"-1", 0);
		inst->AddMember(0x1037, (char*)"-1", 0);
		inst->AddMember(0x1038, (char*)"true", 0);
		inst->AddMember(0x84d, (char*)"0", 0);
		inst->AddMember(0x1039, (char*)"false", 0);
		inst->AddMember(0x103a, (char*)"0", 0);
		inst->SetField60(&Park);
		inst->AddMethod(0x161, &Park, &Initialize);
		inst->AddMethod(0x3c2, &Update, &Navigate);
		inst->AddMethod(0x465, &Park, &SetupEntries);
		inst->AddMethod(0x482, &Park, &Open);
		inst->AddLocal(&Park, nullptr);
		inst->AddLocal(&Update, nullptr);
		// Remaining non-startup handlers are still unported.
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_intermission::Create();