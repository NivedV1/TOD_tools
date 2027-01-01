
	// Startup pages reuse the authored row textboxes and engine settings APIs.
	// The native HUD page builders at 6C0C50/6C14F0/6C2670 are still stubs;
	// this bridge gives their PC startup actions concrete pages and Back paths.
	enum StartupPage { START_MAIN, START_OPTIONS, START_AUDIO, START_VIDEO,
		START_CONTROLS, START_LOAD, START_CREDITS, START_QUIT };
	struct StartupChoice { std::string label; int action; int value; };
	struct StartupState
	{
		Node* hud = nullptr;
		StartupPage page = START_MAIN;
		unsigned focus = 0, controlOffset = 0;
		Control* capture = nullptr;
		std::vector<std::string> creditsLines;
		float creditsScroll = 0.f;
		int creditsTop = -1;
		std::vector<Control*> controls;
		std::vector<StartupChoice> choices;
	};
	static StartupState& Startup(Node* hud)
	{
		static StartupState state;
		if (state.hud != hud) { state = StartupState{}; state.hud = hud; }
		return state;
	}

	// Use raw text for generated values while retaining the authored font.
	static void StartupText(Node* node, const char* label)
	{
		if (!node || !EntityType::IsParentOf(tTextBox, node)) return;
		auto* text = static_cast<TextBox*>(node);
		text->SetTextresMode(0);
		text->SetUseSlotIndex(false);
		text->SetText(label);
		HUD_SettingsMenu::Show(node, true);
	}

	// Capture keyboard Control nodes so rebinding updates the actual bindings.
	// The walk covers the whole scene tree, which the port can link into a
	// cycle (a node's child chain reaching an ancestor); native's tree is
	// always acyclic. Cap the depth so a cycle cannot recurse until the
	// stack runs out (observed stack-overflow SIGSEGV inside
	// IsLiveRegisteredNode on the MM010 menu bridge).
	static void StartupControls(Node* node, std::vector<Control*>& out, int depth = 0)
	{
		if (!Node::IsLiveRegisteredNode(node) || depth > 64) return;
		if (EntityType::IsParentOf(tControl, node))
		{
			auto* control = static_cast<Control*>(node);
			if (control->GetName() && control->GetKeyStr()) out.push_back(control);
		}
		for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
			StartupControls(child, out, depth + 1);
	}

	// Preserve chosen volumes and keyboard bindings between sessions.
	static std::string StartupSettingsPath()
	{
		const char* config = std::getenv("XDG_CONFIG_HOME");
		const char* home = std::getenv("HOME");
		std::filesystem::path path = config && *config ? config :
			(std::filesystem::path(home ? home : ".") / ".config");
		return (path / "total-overdose" / "menu-settings.cfg").string();
	}
	static void StartupSaveSettings(Node* hud)
	{
		const std::filesystem::path path(StartupSettingsPath());
		std::error_code error;
		std::filesystem::create_directories(path.parent_path(), error);
		std::ofstream file(path);
		file << "volumes " << StreamedSoundBuffers::GetDefaultMusicVolume() << ' '
			<< StreamedSoundBuffers::GetDefaultFxVolume() << ' '
			<< StreamedSoundBuffers::GetDefaultAmbienceVolume() << ' '
			<< StreamedSoundBuffers::GetDefaultSpeaksVolume() << '\n';
		for (Control* control : Startup(hud).controls)
			if (Node::IsLiveRegisteredNode(control) && control->GetKeyStr())
				file << "key " << std::quoted(control->GetName()) << ' '
					<< std::quoted(control->GetKeyStr()) << '\n';
		if (!file) LogDump::LogA("Could not write startup menu settings\n");
	}
	static void StartupLoadSettings(Node* hud)
	{
		auto& state = Startup(hud);
		state.controls.clear();
		Node* const scene = static_cast<Node*>(hud->GetScene());
		Node* const dictionary = scene ? scene->FindNode("ControlDict") : nullptr;
		StartupControls(dictionary ? dictionary->FindNode("PC") : nullptr, state.controls);
		std::ifstream file(StartupSettingsPath());
		std::string kind;
		while (file >> kind)
		{
			if (kind == "volumes")
			{
				float music, fx, ambience, speech;
				if (!(file >> music >> fx >> ambience >> speech)) break;
				StreamedSoundBuffers::SetDefaultMusicVolume(std::clamp(music, 0.f, 1.f));
				StreamedSoundBuffers::SetDefaultFxVolume(std::clamp(fx, 0.f, 1.f));
				StreamedSoundBuffers::SetDefaultAmbienceVolume(std::clamp(ambience, 0.f, 1.f));
				StreamedSoundBuffers::SetDefaultSpeaksVolume(std::clamp(speech, 0.f, 1.f));
			}
			else if (kind == "key")
			{
				std::string name, key;
				if (!(file >> std::quoted(name) >> std::quoted(key))) break;
				// Older files saved controller entries under the same action names.
				// The startup page captures keyboard keys, so restore only those entries.
				bool keyboardKey = false;
				for (int i = 0; i < 255 && !keyboardKey; ++i)
				{
					const char* const label = Input::Keyboard::KeyboardButtonToStr(i);
					keyboardKey = label && key == label;
				}
				if (keyboardKey)
					for (Control* control : state.controls)
						if (name == control->GetName()) control->SetKeyStr(key.c_str());
			}
			else { std::string ignored; std::getline(file, ignored); }
		}
	}

	// Load the PC credits text into state.creditsLines: every entry of the
	// Credits_pc_TextSlot asset, one string per line. The authored Credits
	// textbox asks for all slot indices at once, and the port's view-all
	// path produces no visible glyphs, so the roll feeds a text window
	// through the ordinary textbox text path instead.
	static void LoadCreditsLines(Node* hud)
	{
		auto& state = Startup(hud);
		if (!state.creditsLines.empty())
			return;
		Node* const slotNode = static_cast<Node*>(hud->GetScene())->FindNode("Credits_pc_TextSlot");
		if (!slotNode || !EntityType::IsParentOf(tTextSlot, slotNode))
			return;
		auto* slot = static_cast<TextSlot*>(slotNode);
		const int count = slot->GetNumberOfTextIndicies();
		for (int i = 0; i < count; ++i)
		{
			unsigned short raw[1024] = {};
			slot->GetTextByIndex(i, raw, 1024);
			std::string line;
			for (int j = 0; j < 1024 && raw[j]; ++j)
				line += raw[j] < 256 ? (char)raw[j] : '?';
			state.creditsLines.push_back(line);
		}
	}

	// Feed the credits textbox a rolling window of the credits text. The
	// window is short enough for TextBox's fixed conversion buffer, and the
	// box's own height clips it to the visible lines.
	static void UpdateCreditsRoll(Node* hud)
	{
		auto& state = Startup(hud);
		if (state.creditsTop < 0)
			return;
		Node* const box = hud->FindNode("EndCredits") ? hud->FindNode("EndCredits")->FindNode("Credits") : nullptr;
		if (!box || !EntityType::IsParentOf(tTextBox, box))
			return;
		auto* text = static_cast<TextBox*>(box);
		if (text->UseSlotIndex() || text->GetTextSlot())
		{
			// Detach the (never bound) slot and view-all mode so the plain
			// text path draws the window.
			int zero = 0;
			text->SetTextSlot(&zero);
			text->SetUseSlotIndex(false);
		}
		std::string window;
		for (int i = state.creditsTop; i < state.creditsTop + 20 && i < (int)state.creditsLines.size(); ++i)
		{
			window += state.creditsLines[i];
			window += '\n';
		}
		text->SetTextresMode(0);
		const float scale[2] = { 0.7f, 0.7f };
		text->SetTextScale(scale);
		text->SetText(window.c_str());
		HUD_SettingsMenu::Show(text, true);
	}

	// Build a page from live state, including empty save slots rather than
	// dispatching to the unimplemented platform-specific page builders.
	static void StartupShowPage(Node* hud, StartupPage page, bool reset = true)
	{
		auto& state = Startup(hud);
		state.page = page;
		if (reset) state.focus = 0;
		state.choices.clear();
		auto add = [&](const std::string& text, int action, int value = 0) {
			state.choices.push_back({text, action, value});
		};
		const char* title = "TOTAL OVERDOSE";
		if (page == START_OPTIONS)
		{
			title = "OPTIONS";
			add("AUDIO", START_AUDIO); add("VIDEO", START_VIDEO);
			add("CONTROLS", START_CONTROLS); add("BACK", START_MAIN);
		}
		else if (page == START_AUDIO)
		{
			title = "AUDIO";
			const char* names[] = {"MUSIC", "SOUND EFFECTS", "AMBIENCE", "SPEECH"};
			const float values[] = {StreamedSoundBuffers::GetDefaultMusicVolume(),
				StreamedSoundBuffers::GetDefaultFxVolume(), StreamedSoundBuffers::GetDefaultAmbienceVolume(),
				StreamedSoundBuffers::GetDefaultSpeaksVolume()};
			for (int i = 0; i < 4; ++i)
				add(std::string(names[i]) + "  < " + std::to_string((int)std::lround(values[i] * 100)) + "% >", 100, i);
			add("BACK", START_OPTIONS);
		}
		else if (page == START_VIDEO)
		{
			title = "VIDEO";
			ScreenResolution resolution; g_GfxInternal->GetScreenResolution(resolution);
			add("RESOLUTION  < " + std::to_string(resolution.x) + " X " + std::to_string(resolution.y) + " >", 101);
			auto* window = reinterpret_cast<SDL_Window*>(g_Platform->m_WindowHandle);
			const bool fullscreen = window && (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN);
			add(std::string("FULLSCREEN  < ") + (fullscreen ? "ON" : "OFF") + " >", 102);
			add("BACK", START_OPTIONS);
		}
		else if (page == START_CONTROLS)
		{
			title = state.capture ? "PRESS A KEY (ESC TO CANCEL)" : "CONTROLS";
			for (size_t i = state.controlOffset; i < state.controls.size() && i < state.controlOffset + 7; ++i)
			{
				Control* control = state.controls[i];
				if (Node::IsLiveRegisteredNode(control))
					add(std::string(control->GetName()) + " : " + (control->GetKeyStr() ? control->GetKeyStr() : "UNBOUND"), 103, (int)i);
			}
			if (state.controlOffset) add("PREVIOUS", 104, -7);
			if (state.controlOffset + 7 < state.controls.size()) add("NEXT", 104, 7);
			add("BACK", START_OPTIONS);
		}
		else if (page == START_LOAD)
		{
			title = "LOAD GAME";
			MemoryCard* card = MemoryCardInfo[SAVE_SLOT_8];
			for (int i = 0; card && i < 10; ++i)
			{
				char slot[16]; std::snprintf(slot, sizeof(slot), "Slot%02d", i);
				if (card->IsSavePointFileExists("savegames", slot)) add("SAVE " + std::to_string(i + 1), 105, i);
			}
			if (state.choices.empty()) add("NO SAVED GAMES", -1);
			add("BACK", START_MAIN);
		}
		else if (page == START_CREDITS) { title = "CREDITS"; add("BACK", START_MAIN); }
		else if (page == START_QUIT)
		{
			title = "QUIT GAME?"; add("NO", START_MAIN); add("YES", 106);
		}
		if (page == START_MAIN)
		{
			Node* settings = (Node*)(uintptr_t)hud->m_Parameters[0x80/4];
			for (Node* row : Rows(hud))
				if (EntityType::IsParentOf(tTextBox, row))
				{
					static_cast<TextBox*>(row)->SetTextresMode(1);
					static_cast<TextBox*>(row)->SetUseSlotIndex(false);
				}
			Node* selection = (Node*)(uintptr_t)hud->m_Parameters[0x70/4];
			if (selection && EntityType::IsParentOf(tSprite, selection))
			{
				Vector4f size; static_cast<Sprite*>(selection)->GetSpriteSize(size);
				size.x = 263.f; static_cast<Sprite*>(selection)->SetSpriteSize(size);
			}
			HUD_SettingsMenu::Show(hud->FindNode("EndCredits"), false);
			auto mainRows = Rows(hud);
			for (size_t i = 0; i < mainRows.size(); ++i)
			{
				Vector4f position; mainRows[i]->GetPos(position);
				position.y = 180.f + 25.f * i; mainRows[i]->SetPos(position);
			}
			if (settings) settings->TriggerGlobalScript(0x47F, nullptr);
			return;
		}
		Node* gfx = hud->FindNode("GfxFolder");
		if (gfx)
		{
			StartupText(gfx->FindNode("Caption_Yellow"), title);
			StartupText(gfx->FindNode("Caption_Black"), title);
			Node* panel = gfx->FindNode("EffectBG");
			if (panel && EntityType::IsParentOf(tSprite, panel))
			{
				Vector4f size; static_cast<Sprite*>(panel)->GetSpriteSize(size);
				size.x = 707.f; static_cast<Sprite*>(panel)->SetSpriteSize(size);
			}
		}
		Node* borders = hud->FindNode("GfxBorders");
		if (borders)
			for (Node* part = borders->m_FirstChild; part; part = part->m_NextSibling)
			{
				const char* name = part->GetName();
				if (!name) continue;
				const bool edge = !std::strncmp(name, "BorderCorner_", 13) ||
					(!std::strncmp(name, "BorderLine_", 11) && std::atoi(name + 11) <= 4);
				HUD_SettingsMenu::Show(part, edge);
			}
		HUD_SettingsMenu::Show(hud->FindNode("EndCredits"), page == START_CREDITS);
		auto rows = Rows(hud);
		auto* focusedRows = (std::vector<char>*)(uintptr_t)hud->m_Parameters[0x240/4];
		if (focusedRows)
		{
			const size_t count = std::min(rows.size(), state.choices.size());
			focusedRows->resize(count * sizeof(Node*));
			if (count) std::memcpy(focusedRows->data(), rows.data(), focusedRows->size());
		}
		Node* selection = (Node*)(uintptr_t)hud->m_Parameters[0x70/4];
		if (selection && EntityType::IsParentOf(tSprite, selection))
		{
			Vector4f size; static_cast<Sprite*>(selection)->GetSpriteSize(size);
			size.x = 707.f; static_cast<Sprite*>(selection)->SetSpriteSize(size);
		}
		for (size_t i = 0; i < rows.size(); ++i)
		{
			HUD_SettingsMenu::Show(rows[i], i < state.choices.size());
			Vector4f position; rows[i]->GetPos(position);
			position.y = page == START_CREDITS ? 510.f : 180.f + 25.f * i;
			rows[i]->SetPos(position);
			if (i < state.choices.size()) StartupText(rows[i], state.choices[i].label.c_str());
		}
		if (!state.choices.empty())
		{
			state.focus = std::min(state.focus, (unsigned)state.choices.size() - 1);
			Focus(hud, rows[state.focus]);
		}
		if (page == START_CREDITS)
		{
			LoadCreditsLines(hud);
			state.creditsScroll = 0.f;
			state.creditsTop = 0;
			UpdateCreditsRoll(hud);
		}
	}

	// Route main-page actions whose native page bodies are not reconstructed.
	static bool StartupOpen(Node* hud, int action)
	{
		// New Game hands the confirmed start-page selection to the Linux
		// mission loader. Its existing stage-7 transition closes this menu.
		if (action == 13) Scene::NewGameRequested = true;
		else if (action == 9) StartupShowPage(hud, START_OPTIONS);
		else if (action == 15) StartupShowPage(hud, START_LOAD);
		else if (action == 16) StartupShowPage(hud, START_CREDITS);
		else if (action == 14) StartupShowPage(hud, START_QUIT);
		else return false;
		return true;
	}

	// Apply menu edits to engine state, not only to the displayed labels.
	static void StartupActivate(Node* hud, int direction)
	{
		auto& state = Startup(hud);
		if (state.focus >= state.choices.size()) return;
		const auto choice = state.choices[state.focus];
		if (choice.action >= 0 && choice.action < 100)
			StartupShowPage(hud, (StartupPage)choice.action);
		else if (choice.action == 100)
		{
			float values[] = {StreamedSoundBuffers::GetDefaultMusicVolume(), StreamedSoundBuffers::GetDefaultFxVolume(),
				StreamedSoundBuffers::GetDefaultAmbienceVolume(), StreamedSoundBuffers::GetDefaultSpeaksVolume()};
			float value = std::clamp(values[choice.value] + direction * .1f, 0.f, 1.f);
			if (choice.value == 0) StreamedSoundBuffers::SetDefaultMusicVolume(value);
			if (choice.value == 1) StreamedSoundBuffers::SetDefaultFxVolume(value);
			if (choice.value == 2) StreamedSoundBuffers::SetDefaultAmbienceVolume(value);
			if (choice.value == 3) StreamedSoundBuffers::SetDefaultSpeaksVolume(value);
			StartupSaveSettings(hud); StartupShowPage(hud, state.page, false);
		}
		else if (choice.action == 101)
		{
			const int sizes[][2] = {{800,600},{1024,768},{1280,720},{1280,960},{1920,1080}};
			ScreenResolution resolution; g_GfxInternal->GetScreenResolution(resolution);
			int selected = 0;
			for (int i = 0; i < 5; ++i) if (sizes[i][0] == resolution.x && sizes[i][1] == resolution.y) selected = i;
			selected = (selected + 5 + direction) % 5;
			int args[] = {sizes[selected][0], sizes[selected][1]}; tBuiltin->SetScreenResolution(args);
			StartupShowPage(hud, state.page, false);
		}
		else if (choice.action == 102)
		{
			auto* window = reinterpret_cast<SDL_Window*>(g_Platform->m_WindowHandle);
			if (window) SDL_SetWindowFullscreen(window,
				(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
			StartupShowPage(hud, state.page, false);
		}
		else if (choice.action == 103)
		{
			state.capture = state.controls[choice.value]; StartupShowPage(hud, state.page, false);
		}
		else if (choice.action == 104)
		{
			state.controlOffset += choice.value; StartupShowPage(hud, START_CONTROLS);
		}
		else if (choice.action == 105)
		{
			auto* scene = static_cast<Scene*>(hud->GetScene());
			Node* cards = scene->FindNode("MemoryCards");
			Node* summary = ParamNode(CacheScriptNode, 0x310);
			if (cards && summary && EntityType::IsParentOf(tMemoryCards, cards))
				scene->RestoreSavePoint(SAVE_SLOT_8, choice.value, "savegames", summary, static_cast<MemoryCards*>(cards));
		}
		else if (choice.action == 106 && g_Platform) g_Platform->QuitGame();
	}

	// Consume submenu keys once per engine frame; Escape cancels captures or
	// returns to the parent page instead of exiting the whole application.
	static bool StartupInput(Node* hud, const unsigned char* keys)
	{
		auto& state = Startup(hud);
		if (state.page == START_MAIN) return false;
		if (state.capture)
		{
			if (keys[1] & 1) state.capture = nullptr;
			else for (int i = 2; i < 256; ++i)
				if (keys[i] & 1)
				{
					const char* name = Input::Keyboard::KeyboardButtonToStr(i);
					if (name) { state.capture->SetKeyStr(name); state.capture = nullptr; StartupSaveSettings(hud); break; }
				}
			StartupShowPage(hud, state.page, false); return true;
		}
		if (state.page == START_CREDITS)
		{
			// Roll the credits at a readable pace and refresh the text
			// window only when the top line changes.
			state.creditsScroll += Scene::RealTimePassed * 3.f;
			const int top = (int)state.creditsScroll;
			if (top != state.creditsTop)
			{
				state.creditsTop = top;
				UpdateCreditsRoll(hud);
			}
		}
		if (keys[1] & 1)
		{
			const auto parent = state.page == START_AUDIO || state.page == START_VIDEO || state.page == START_CONTROLS ? START_OPTIONS : START_MAIN;
			StartupShowPage(hud, parent); return true;
		}
		if ((keys[0xC8] | keys[0xD0]) & 1)
		{
			state.focus = (state.focus + state.choices.size() + ((keys[0xD0] & 1) ? 1 : -1)) % state.choices.size();
			StartupShowPage(hud, state.page, false);
		}
		if (keys[0xCB] & 1) StartupActivate(hud, -1);
		else if ((keys[0xCD] | keys[0x1C]) & 1) StartupActivate(hud, 1);
		return true;
	}
