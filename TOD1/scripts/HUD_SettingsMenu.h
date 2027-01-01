class HUD_SettingsMenu : public Scriptbaked
{
public:
	// Stay available for calls from InterMission_HUD (@6FB770).
	static void Park(ScriptThread* thread)
	{
		thread->SetCurrentStackState(1);
		thread->SetSleepTime(-1.f, false);
	}

	// Toggle an authored HUD element and refresh its inherited flags.
	static void Show(Node* node, bool visible)
	{
		if (node)
			node->SetFlags((node->GetFlags() & 0xFFE) | (visible ? 0 : 1));
	}

	// Bind a menu label to the active language without replacing its font or style.
	static void Label(Node* node, Node* slot, int index)
	{
		if (!node || !slot || !EntityType::IsParentOf(tTextBox, node))
			return;
		auto* text = static_cast<TextBox*>(node);
		text->SetTextresMode(1);
		text->SetUseSlotIndex(false);
		int arg = (int)(uintptr_t)slot;
		text->SetTextSlot(&arg);
		text->SetTextSlotIndex(index);
		Show(node, true);
	}

	// Read a scalar from the scene's compiled script property table.
	static int Property(Node* node, int id)
	{
		int value = 0;
		if (node && node->m_Parameters && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, id, &value);
		return value;
	}

	// The nine inline words of s_TaxiZapOptions in HUD_intermission.MenuEntryList.
	struct Entry
	{
		uint32_t node, icon, showIcon;
		int text, action, detail, detailIndex, spacing, active;
	};

	// Build the game-start page (@705480 -> @704D10) on command 0x47F.
	// The parent owns the list and renders it through call_setupentries.
	static void SetupGameStartMenu(ScriptThread* thread, void*)
	{
		Node* settings = thread->CurrentCallStackNode();
		Node* hud = settings->GetParent();
		Node* scene = static_cast<Node*>(settings->GetScene());
		Node* strings = scene->FindNode("StringDict");
		Node* slot = scene->FindNode("Menu_TextSlot");
		if (hud && hud->m_Parameters && strings && slot)
		{
			auto* params = hud->m_Parameters;
			auto* entries = (std::vector<char>*)(uintptr_t)params[0x23C/4];
			if (entries)
			{
				hud->_86B4B0(127);
				entries->clear();
				auto append = [&](int text, int action, int detail = 0) {
					const Entry item = {0, 0, 0, text, action, detail, 0, 0, 1};
					const char* bytes = reinterpret_cast<const char*>(&item);
					entries->insert(entries->end(), bytes, bytes + sizeof(item));
				};
				append(Property(hud, 0xD6), 13);
				append(82, 15);
				append(Property(strings, 0x25), 9);
				int cheat[] = {0, (int)(uintptr_t)"CheatModeEnabled"};
				tBuiltin->GetSessionVariableTruth(cheat);
				if (cheat[0])
					append(78, 9, 6);
				append(34, 16);
				append(80, 14);
				if (cheat[0])
					append(77, 14);
				params[0x24C/4] = 0; // ZapMenuFocus
				// Native disables SettingsMenu params+0x1C (YellowBG) when the
				// authored narrow panel is shown; the gameplay HUD under
				// HUDAuxCtrl stays live.
				Show(hud->FindNode("YellowBG"), false);
				Show(hud->FindNode("OptionMenu"), false);
				Node* gfx = hud->FindNode("GfxFolder");
				if (gfx)
				{
					for (const char* name : {"HeaderLineTop", "HeaderBg", "HeaderLineBottom",
						"TopEdgeBg", "TopBlackBg", "BottomEdgeBg", "BottomBlackBg"})
						Show(gfx->FindNode(name), true);
					for (const char* name : {"Caption_Yellow", "Caption_Black"})
						Label(gfx->FindNode(name), slot, Property(strings, 0x36));
					// The PC version label is bound by @700B70 (state 0x468).
					// Resolve it here as well so the main page is complete
					// even when the startup page bridge is entered directly.
					Node* version = gfx->FindNode("PcVersionNum");
					if (version && EntityType::IsParentOf(tTextBox, version))
					{
						char* versionStr = nullptr;
						tBuiltin->GetVersionNumber(&versionStr);
						if (versionStr)
							static_cast<TextBox*>(version)->SetText(versionStr);
						delete[] versionStr;
						Show(version, true);
					}
					// The start page uses the authored narrow orange panel. Its
					// border is a separate group from the shared page graphics.
					Node* panel = gfx->FindNode("EffectBG");
					if (panel && EntityType::IsParentOf(tSprite, panel))
					{
						auto* sprite = static_cast<Sprite*>(panel);
						Vector4f size;
						sprite->GetSpriteSize(size);
						size.x = 264.f; // GOG narrow-panel tail @6FD989..6FDA08.
						sprite->SetSpriteSize(size);
						Show(panel, true);
					}
					Node* borders = hud->FindNode("GfxBorders");
					if (borders)
						for (Node* part = borders->m_FirstChild; part; part = part->m_NextSibling)
							if (part->GetName() && !std::strcmp(part->GetName(), "NG_border"))
								Show(part, true);
				}
				// @700E51 caches the StartMap folder. @705354 resolves the
				// artwork inside that fragment so later HUD calls can hide it.
				Node* startMap = scene->FindNode("StartMap");
				settings->_86B4B0(0x24);
				settings->m_Parameters[0xA4/4] = (uint32_t)(uintptr_t)startMap;
				settings->_86B4B0(0x25);
				settings->m_Parameters[0xA8/4] = !startMap;
				Node* background = startMap ? startMap->FindNode("menu_bg_ram") : nullptr;
				settings->_86B4B0(0x23);
				settings->m_Parameters[0xA0/4] = (uint32_t)(uintptr_t)background;
				Show(background, true);
#ifdef PLATFORM_LINUX
				if (background)
					LoadScreenInfo::WaitingForStartupMenu = false;
#endif
				hud->TriggerGlobalScript(0x465, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: read one parameter word by byte offset (settings-menu
	//  scripts run on the HUD/Common nodes; mirrors the HUD_intermission
	//  ParamWord idiom).
	static uint32_t ParamWord(Node* node, unsigned byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: node-pointer parameter word by byte offset, or null
	//  when the word is not a plausible heap node pointer.
	static Node* ParamNode(Node* node, unsigned byteOffset)
	{
		const uint32_t word = ParamWord(node, byteOffset);
		if (word < 0x1000000 || (word & 3) != 0)
			return nullptr;
		Node* const candidate = (Node*)(uintptr_t)word;
		return Node::IsLiveRegisteredNode(candidate) ? candidate : nullptr;
	}

	//  Purpose: element count of a list(entity) parameter word
	//  (Global[65] op5; native divides the list byte size at +8 by the
	//  list type's element size at @A3B8A8+0x24).
	static int ListCount(uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !listWord)
			return 0;
		int count = 0;
		int* pp[2] = { &count, (int*)&listWord };
		listType->PerformOperation(5, pp);
		return count;
	}

	//  Purpose: index-th element word of a list(entity) parameter
	//  (Global[65] op10).
	static uint32_t ListElem(uint32_t listWord, int index)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !listWord)
			return 0;
		uint32_t out = 0;
		int idx = index;
		int* pp[3] = { (int*)&out, &idx, (int*)&listWord };
		listType->PerformOperation(10, pp);
		return out;
	}

	//  Purpose: clear a list(entity) parameter word (Global[65] op3;
	//  native 0x468 tail clears params+0xC8/+0xCC..+0xD8 this way).
	static void ListClear(uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !listWord)
			return;
		int* pp[1] = { (int*)&listWord };
		listType->PerformOperation(3, pp);
	}

	//  Purpose: append one element word to a list(entity) parameter
	//  (Global[65] op9; native pushes {node, listWord}).
	static void ListPush(uint32_t listWord, uint32_t elemWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType || !listWord)
			return;
		int* pp[2] = { (int*)&elemWord, (int*)&listWord };
		listType->PerformOperation(9, pp);
	}

	//  Purpose: native @62E140 disable-flag helper (mirrors
	//  HUD_intermission's copy): unless the current node's params+0x88
	//  is set, set the target node's Disable bit, skipping the node's
	//  own params+0x84/0x88 self-references.
	static void Helper_62E140(ScriptThread*, uint32_t word)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		if (word < 0x1000000 || (word & 3) != 0)
			return;
		Node* const target = (Node*)(uintptr_t)word;
		if (!Node::IsLiveRegisteredNode(target))
			return;
		if (word == ParamWord(node, 0x84))
			return;
		if (ParamWord(node, 0x88) != 0)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	//  Purpose: disable every node in the Common params+0xC8 list
	//  (@6FDA20, helper for settings state 0x46C): journals 0x4E/0x2D
	//  on Common around a params+0x14C cursor walk, running the
	//  disable helper (@62E140) under CommonScriptNode per element.
	//  Called when the start page tears its entries down (Options /
	//  Credits confirm in Helper_6CA2D0 sends 0x46C first).
	static void Helper_6FDA20(ScriptThread* thread)
	{
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!settings || !settings->m_Parameters)
			return;
		uint32_t* const p = settings->m_Parameters;

		settings->_86B4B0(0x4E);
		p[0x14C / sizeof(uint32_t)] = 0;
		settings->_86B4B0(0x2D);

		if ((int)p[0x14C / sizeof(uint32_t)] > ListCount(p[0xC8 / sizeof(uint32_t)]) - 1)
			return;

		for (;;)
		{
			settings->_86B4B0(0x2D);
			const uint32_t elem = ListElem(p[0xC8 / sizeof(uint32_t)], (int)p[0x14C / sizeof(uint32_t)]);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, elem);
			ScriptThread::CurrentScriptNode = settings;
			if (!thread || thread->HasCallStackRef())
				return;

			settings->_86B4B0(0x4E);
			p[0x14C / sizeof(uint32_t)] += 1;
			settings->_86B4B0(0x2D);
			if ((int)p[0x14C / sizeof(uint32_t)] > ListCount(p[0xC8 / sizeof(uint32_t)]) - 1)
				return;
		}
	}

	//  Purpose: settings state for method 0x46C (@6FE800): runs the
	//  Common-list disable walk (@6FDA20) and pops the state message.
	static void State_6FE800(ScriptThread* thread, void*)
	{
		Helper_6FDA20(thread);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: native @62E110 enable-flag helper (mirrors
	//  HUD_intermission's copy): unless Common params[0x88] is set,
	//  clear the target node's Disable bit.
	static void Helper_62E110(ScriptThread*, uint32_t word)
	{
		if (!CommonScriptNode || ParamWord(CommonScriptNode, 0x88) != 0)
			return;
		if (word < 0x1000000 || (word & 3) != 0)
			return;
		Node* const target = (Node*)(uintptr_t)word;
		if (!Node::IsLiveRegisteredNode(target))
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: enable every node in the settings params+0xBC list
	//  (@6FD660, helper for settings state 0x469): journals
	//  0x4E/0x2A on the current node around a params+0x14C cursor walk
	//  (bound = count-4, native sub $4), running the enable helper
	//  (@62E110) under CommonScriptNode per element. Tail sizes
	//  the settings node's params+0x18 sprite via
	//  GetSpriteSize/SetSpriteSize ({707, height, 1, 0}).
	static void Helper_6FD660(ScriptThread* thread)
	{
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!settings || !settings->m_Parameters)
			return;
		uint32_t* const p = settings->m_Parameters;

		settings->_86B4B0(0x4E);
		p[0x14C / sizeof(uint32_t)] = 0;
		settings->_86B4B0(0x2A);

		if ((int)p[0x14C / sizeof(uint32_t)] <= ListCount(p[0xBC / sizeof(uint32_t)]) - 4)
		{
			for (;;)
			{
				settings->_86B4B0(0x2A);
				const uint32_t elem = ListElem(p[0xBC / sizeof(uint32_t)], (int)p[0x14C / sizeof(uint32_t)]);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, elem);
				ScriptThread::CurrentScriptNode = settings;
				if (!thread || thread->HasCallStackRef())
					return;

				settings->_86B4B0(0x4E);
				p[0x14C / sizeof(uint32_t)] += 1;
				settings->_86B4B0(0x2A);
				if ((int)p[0x14C / sizeof(uint32_t)] > ListCount(p[0xBC / sizeof(uint32_t)]) - 4)
					break;
			}
		}

		//  Tail (@6FD73E): size the settings params+0x18 sprite.
		Node* const spriteNode = settings && settings->m_Parameters
			? ParamNode(settings, 0x18) : nullptr;
		if (spriteNode && EntityType::IsParentOf(tSprite, spriteNode))
		{
			Vector4f size;
			static_cast<Sprite*>(spriteNode)->GetSpriteSize(size);
			static_cast<Sprite*>(spriteNode)->SetSpriteSize(Vector4f(707.0f, size.y, size.z, 0.0f));
		}
		else if (settings)
		{
			//  Port fallback (documented deviation): when the menu
			//  setup has not resolved params+0x18 (EffectBG missing
			//  or state 0x468 not run), the native tail has no target
			//  and the wide, center-anchored menu background stays
			//  visible over the loaded mission. Look it up by name
			//  under the HUD and disable it directly for this teardown.
			Node* const hud = settings->GetParent();
			Node* const background = hud ? hud->FindNode("menu_bg_ram") : nullptr;
			if (background && Node::IsLiveRegisteredNode(background))
				Show(background, false);
		}
	}

	//  Purpose: settings state for method 0x469 (@6FE7A0): runs the
	//  Common-list enable walk (@6FD660) and pops the state message.
	static void State_6FE7A0(ScriptThread* thread, void*)
	{
		Helper_6FD660(thread);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: poll one entity property word (@869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out). Out is
	//  zeroed first (Character_ctrl PollWord_869E80 precedent).
	//  Used by the 0x46D/0x46F teardown helpers below.
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: run the @62E140 disable helper on one settings
	//  params word under CommonScriptNode (native sets
	//  CurrentScriptNode = Common before each call). Returns
	//  false when the thread bailed (HasCallStackRef) and the
	//  caller must stop its series.
	static bool DisableParamWord(ScriptThread* thread, Node* settings, unsigned byteOffset)
	{
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, ParamWord(settings, byteOffset));
		ScriptThread::CurrentScriptNode = settings;
		return thread && !thread->HasCallStackRef();
	}

	//  Purpose: enable-flag counterpart of DisableParamWord
	//  (@62E110 under CommonScriptNode); same bail contract.
	static bool EnableParamWord(ScriptThread* thread, Node* settings, unsigned byteOffset)
	{
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, ParamWord(settings, byteOffset));
		ScriptThread::CurrentScriptNode = settings;
		return thread && !thread->HasCallStackRef();
	}

	//  Purpose: disable every node in the Common params+0xBC list
	//  (@6FD7D0, helper for settings state 0x46A): same cursor
	//  walk as @6FD660 (journals 0x4E/0x2A, bound count-1) but
	//  running the disable helper (@62E140) per element. Called
	//  at the end of the 0x46E teardown (@6FE030).
	static void Helper_6FD7D0(ScriptThread* thread)
	{
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!settings || !settings->m_Parameters)
			return;
		uint32_t* const p = settings->m_Parameters;

		settings->_86B4B0(0x4E);
		p[0x14C / sizeof(uint32_t)] = 0;
		settings->_86B4B0(0x2A);

		if ((int)p[0x14C / sizeof(uint32_t)] <= ListCount(p[0xBC / sizeof(uint32_t)]) - 1)
		{
			for (;;)
			{
				settings->_86B4B0(0x2A);
				const uint32_t elem = ListElem(p[0xBC / sizeof(uint32_t)], (int)p[0x14C / sizeof(uint32_t)]);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, elem);
				ScriptThread::CurrentScriptNode = settings;
				if (!thread || thread->HasCallStackRef())
					return;

				settings->_86B4B0(0x4E);
				p[0x14C / sizeof(uint32_t)] += 1;
				settings->_86B4B0(0x2A);
				if ((int)p[0x14C / sizeof(uint32_t)] > ListCount(p[0xBC / sizeof(uint32_t)]) - 1)
					break;
			}
		}
	}

	//  Purpose: settings state for method 0x46A (@6FE7C0): runs
	//  the Common-list disable walk (@6FD7D0) and pops the state
	//  message.
	static void State_6FE7C0(ScriptThread* thread, void*)
	{
		Helper_6FD7D0(thread);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: enable every node in the Common params+0xC8 list
	//  (@6FD8B0, helper for settings state 0x46B): journals
	//  0x4E/0x2D around a params+0x14C cursor walk (bound
	//  count-1) running @62E110 per element, then moves the
	//  settings params+0x18 sprite width to 264 (@5422D0 get-size /
	//  @8F3AA0 set-size, preserving height).
	static void Helper_6FD8B0(ScriptThread* thread)
	{
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!settings || !settings->m_Parameters)
			return;
		uint32_t* const p = settings->m_Parameters;

		settings->_86B4B0(0x4E);
		p[0x14C / sizeof(uint32_t)] = 0;
		settings->_86B4B0(0x2D);

		if ((int)p[0x14C / sizeof(uint32_t)] <= ListCount(p[0xC8 / sizeof(uint32_t)]) - 1)
		{
			for (;;)
			{
				settings->_86B4B0(0x2D);
				const uint32_t elem = ListElem(p[0xC8 / sizeof(uint32_t)], (int)p[0x14C / sizeof(uint32_t)]);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, elem);
				ScriptThread::CurrentScriptNode = settings;
				if (!thread || thread->HasCallStackRef())
					return;

				settings->_86B4B0(0x4E);
				p[0x14C / sizeof(uint32_t)] += 1;
				settings->_86B4B0(0x2D);
				if ((int)p[0x14C / sizeof(uint32_t)] > ListCount(p[0xC8 / sizeof(uint32_t)]) - 1)
					break;
			}
		}

		Node* const bgNode = settings->m_Parameters
			? ParamNode(settings, 0x18) : nullptr;
		if (bgNode && EntityType::IsParentOf(tSprite, bgNode))
		{
			Vector4f size;
			auto* sprite = static_cast<Sprite*>(bgNode);
			sprite->GetSpriteSize(size);
			size.x = 264.f;
			sprite->SetSpriteSize(size);
		}
		else if (settings)
		{
			//  Port fallback (documented deviation): same missing
			//  params+0x18 slot as Helper_6FD660; disable the
			//  background by name instead of moving it.
			Node* const hud = settings->GetParent();
			Node* const background = hud ? hud->FindNode("menu_bg_ram") : nullptr;
			if (background && Node::IsLiveRegisteredNode(background))
				Show(background, false);
		}
	}

	//  Purpose: settings state for method 0x46B (@6FE7E0): runs
	//  the Common-list enable walk (@6FD8B0) and pops the state
	//  message.
	static void State_6FE7E0(ScriptThread* thread, void*)
	{
		Helper_6FD8B0(thread);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: disable every node in four Common parameter
	//  lists (@6FE470): +0xCC/+0xD0/+0xD4/+0xD8 with journals
	//  0x2E/0x2F/0x30/0x31 (bound count-1), running @62E140 per
	//  element. Head of the 0x46F teardown (@6FE940) and the
	//  whole of settings state 0x475 (@6FE860).
	static void Helper_6FE470(ScriptThread* thread)
	{
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!settings || !settings->m_Parameters)
			return;
		uint32_t* const p = settings->m_Parameters;

		static const unsigned listOffsets[4] = { 0xCC, 0xD0, 0xD4, 0xD8 };
		static const unsigned journals[4] = { 0x2E, 0x2F, 0x30, 0x31 };
		for (int w = 0; w < 4; ++w)
		{
			settings->_86B4B0(0x4E);
			p[0x14C / sizeof(uint32_t)] = 0;
			settings->_86B4B0(journals[w]);

			if ((int)p[0x14C / sizeof(uint32_t)] <= ListCount(p[listOffsets[w] / sizeof(uint32_t)]) - 1)
			{
				for (;;)
				{
					settings->_86B4B0(journals[w]);
					const uint32_t elem = ListElem(p[listOffsets[w] / sizeof(uint32_t)], (int)p[0x14C / sizeof(uint32_t)]);
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, elem);
					ScriptThread::CurrentScriptNode = settings;
					if (!thread || thread->HasCallStackRef())
						return;

					settings->_86B4B0(0x4E);
					p[0x14C / sizeof(uint32_t)] += 1;
					settings->_86B4B0(journals[w]);
					if ((int)p[0x14C / sizeof(uint32_t)] > ListCount(p[listOffsets[w] / sizeof(uint32_t)]) - 1)
						break;
				}
			}
		}
	}

	//  Purpose: settings state for method 0x475 (@6FE860): runs
	//  the four-list disable walk (@6FE470) and pops the state
	//  message.
	static void State_6FE860(ScriptThread* thread, void*)
	{
		Helper_6FE470(thread);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: 0x46D page-show helper (@6FDB00): sets property
	//  0x28 to 0.75 on the settings node, branches on property
	//  0x4D (==1: C8 enable walk @6FD8B0; else enable the +0x1C
	//  node then the BC enable walk @6FD660), enables the
	//  +0xB8/+0x18/+0x20..+0x38/+0x48..+0x5C element series, and
	//  restores full-bright colors (text +0x48/+0x4C/+0x50 via
	//  @8FCFE0; sprite +0x5C/+0x60 via @8F4000..@8F4450).
	static void Helper_6FDB00(ScriptThread* thread)
	{
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!settings || !settings->m_Parameters)
			return;

		const float opacity = 0.75f;
		settings->CallPropertySetter(0x28, &opacity);

		uint32_t poll4D = 0;
		PollWord_869E80(settings, 0x4D, poll4D);
		if (poll4D == 1)
		{
			Helper_6FD8B0(thread);
		}
		else
		{
			if (!EnableParamWord(thread, settings, 0x1C))
				return;
			Helper_6FD660(thread);
		}
		if (!thread || thread->HasCallStackRef())
			return;

		static const unsigned enableOffsets[] = {
			0xB8, 0x18, 0x20, 0x24, 0x28, 0x2C, 0x30, 0x34,
			0x38, 0x48, 0x4C, 0x50, 0x54, 0x58, 0x5C
		};
		for (unsigned off : enableOffsets)
			if (!EnableParamWord(thread, settings, off))
				return;

		const ColorRGB white(1.0f, 1.0f, 1.0f, 0.0f);
		for (unsigned off : { 0x48u, 0x4Cu, 0x50u })
		{
			Node* const textNode = ParamNode(settings, off);
			if (textNode && EntityType::IsParentOf(tTextBox, textNode))
				static_cast<TextBox*>(textNode)->SetTextColor(white);
		}
		for (unsigned off : { 0x5Cu, 0x60u })
		{
			Node* const spriteNode = ParamNode(settings, off);
			if (spriteNode && EntityType::IsParentOf(tSprite, spriteNode))
			{
				auto* sprite = static_cast<Sprite*>(spriteNode);
				sprite->SetColorRGB1(white);
				sprite->SetColorRGB2(white);
				sprite->SetColorRGB3(white);
				sprite->SetColorRGB4(white);
			}
		}
	}

	//  Purpose: settings state for method 0x46D (@6FE820): runs
	//  the 0x46D page-show helper (@6FDB00) and pops the state
	//  message.
	static void State_6FE820(ScriptThread* thread, void*)
	{
		Helper_6FDB00(thread);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: 0x46E page-teardown helper (@6FE030): disables
	//  the +0x1C/+0x18/+0xB8/+0x94/+0x20..+0x38 element series
	//  and the property-0xC1A node, then the
	//  +0x3C..+0x5C/+0xB0/+0xB4 series, and finishes with the BC
	//  disable walk (@6FD7D0).
	static void Helper_6FE030(ScriptThread* thread)
	{
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!settings || !settings->m_Parameters)
			return;

		static const unsigned disableOffsets[] = {
			0x1C, 0x18, 0xB8, 0x94, 0x20, 0x24, 0x28, 0x2C, 0x30, 0x34, 0x38
		};
		for (unsigned off : disableOffsets)
			if (!DisableParamWord(thread, settings, off))
				return;

		uint32_t pollWord = 0;
		settings->GetScriptEntityPropertyValue(0xC1A, (uint8_t*)&pollWord);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, pollWord);
		ScriptThread::CurrentScriptNode = settings;
		if (!thread || thread->HasCallStackRef())
			return;

		static const unsigned disableOffsets2[] = {
			0x3C, 0x40, 0x44, 0x48, 0x4C, 0x50, 0x54, 0x58, 0x5C, 0xB0, 0xB4
		};
		for (unsigned off : disableOffsets2)
			if (!DisableParamWord(thread, settings, off))
				return;

		Helper_6FD7D0(thread);
	}

	//  Purpose: settings state for method 0x46E (@6FE840): runs
	//  the 0x46E page-teardown helper (@6FE030) and pops the
	//  state message.
	static void State_6FE840(ScriptThread* thread, void*)
	{
		Helper_6FE030(thread);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: 0x46F page-teardown helper (@6FE940): runs the
	//  four-list disable walk (@6FE470), triggers 0x466/0x467
	//  on the parent HUD node, disables the property-0x0E and
	//  property-6 nodes and the +0x90..+0x8C element series,
	//  and finally the property-7 node.
	static void Helper_6FE940(ScriptThread* thread)
	{
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!settings || !settings->m_Parameters)
			return;

		Helper_6FE470(thread);
		if (!thread || thread->HasCallStackRef())
			return;

		Node* const parent = settings->GetParent();
		if (parent)
			parent->TriggerGlobalScript(0x466, nullptr);
		if (!thread || thread->HasCallStackRef())
			return;
		if (parent)
			parent->TriggerGlobalScript(0x467, nullptr);
		if (!thread || thread->HasCallStackRef())
			return;

		uint32_t pollWord = 0;
		PollWord_869E80(settings, 0xE, pollWord);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, pollWord);
		ScriptThread::CurrentScriptNode = settings;
		if (!thread || thread->HasCallStackRef())
			return;

		PollWord_869E80(settings, 6, pollWord);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, pollWord);
		ScriptThread::CurrentScriptNode = settings;
		if (!thread || thread->HasCallStackRef())
			return;

		static const unsigned disableOffsets[] = {
			0x90, 0x98, 0x9C, 0x94, 0x64, 0x68, 0x6C, 0x70,
			0x74, 0x78, 0x7C, 0x80, 0x84, 0x88, 0x8C
		};
		for (unsigned off : disableOffsets)
			if (!DisableParamWord(thread, settings, off))
				return;

		PollWord_869E80(settings, 7, pollWord);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, pollWord);
		ScriptThread::CurrentScriptNode = settings;
	}

	//  Purpose: settings state for method 0x46F (@702030): runs
	//  the 0x46F page-teardown helper (@6FE940) and pops the
	//  state message.
	static void State_702030(ScriptThread* thread, void*)
	{
		Helper_6FE940(thread);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: 0x474 text-pair state helper (@6FECE0): copies
	//  the slot index from params+0xAC into the +0xB0 text box
	//  (@60FA50) and from there into +0xB4, sets property 0x28
	//  to 1.0 on both, then rescales both text scales' x by
	//  0.7/0.65 depending on the +0xB0 box width (@8FDCD0)
	//  against 636 (@8FD200/@8FD1C0), and enables both nodes.
	static void Helper_6FECE0(ScriptThread* thread)
	{
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!settings || !settings->m_Parameters)
			return;

		Node* const boxA = ParamNode(settings, 0xB0);
		Node* const boxB = ParamNode(settings, 0xB4);
		const bool boxAIsText = boxA && EntityType::IsParentOf(tTextBox, boxA);
		const bool boxBIsText = boxB && EntityType::IsParentOf(tTextBox, boxB);

		if (boxAIsText)
			static_cast<TextBox*>(boxA)->SetTextSlotIndex((int)ParamWord(settings, 0xAC));
		if (boxAIsText && boxBIsText)
			static_cast<TextBox*>(boxB)->SetTextSlotIndex(static_cast<TextBox*>(boxA)->GetTextSlotIndex());

		const float one = 1.0f;
		if (boxA)
			boxA->CallPropertySetter(0x28, &one);
		if (boxB)
			boxB->CallPropertySetter(0x28, &one);

		if (boxAIsText)
		{
			Vector4f boxSize;
			Vector4f* const actual = static_cast<TextBox*>(boxA)->GetActualBoxSize(boxSize);
			const float boxX = actual ? actual->x : boxSize.x;
			const float scaleX = boxX <= 636.0f ? 0.7f : 0.65f;
			for (Node* box : { boxA, boxB })
			{
				if (!box || !EntityType::IsParentOf(tTextBox, box))
					continue;
				auto* textBox = static_cast<TextBox*>(box);
				Vector4f scale;
				textBox->GetTextScale(scale);
				const float scaleArgs[4] = { scaleX, scale.y, scale.z, 0.0f };
				textBox->SetTextScale(scaleArgs);
			}
		}

		if (!EnableParamWord(thread, settings, 0xB0))
			return;
		EnableParamWord(thread, settings, 0xB4);
	}

	//  Purpose: settings state for method 0x474 (@7020D0): runs
	//  the 0x474 text-pair helper (@6FECE0) and pops the state
	//  message.
	static void State_7020D0(ScriptThread* thread, void*)
	{
		Helper_6FECE0(thread);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: set one script property word on the settings node
	//  (@869EA0 AddScriptProperty).
	static void AddPropWord(Node* node, const uint32_t propertyIndex, const uint32_t value)
	{
		if (node)
			node->AddScriptProperty(propertyIndex, &value);
	}

	//  Purpose: set the settings node's text slot index (@60FA50)
	//  when the node is a TextBox (native calls it directly on the
	//  current node, which is text-typed there).
	static void SetSlotIndexOn(Node* node, const int index)
	{
		if (node && EntityType::IsParentOf(tTextBox, node))
			static_cast<TextBox*>(node)->SetTextSlotIndex(index);
	}

	//  Purpose: move the settings node to x (preserving y/z) via
	//  GetPos/SetPos (@483620/@88D6C0 family used by the 0x470+
	//  positioning blocks).
	static void SetNodePosX(Node* node, const float x)
	{
		if (!node)
			return;
		Vector4f pos;
		node->GetPos(pos);
		node->SetPos(Vector4f(x, pos.y, pos.z, 0.0f));
	}

	//  Purpose: settings state helper for method 0x470 (@702050 ->
	//  @6FF010): slot-index writes, disable/enable element series,
	//  property words 0xAF/0xB0/0xB1/0xB2, and a positioning pass
	//  (width+1, +0x144, width+pos+5/+70, +0x144-+0x148 setpos
	//  blocks on the settings node). Bail checks follow the native
	//  nested-if cascade.
	static void Helper_6FF010(ScriptThread* thread)
	{
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!settings || !settings->m_Parameters)
			return;

		SetSlotIndexOn(settings, 0);
		if (!DisableParamWord(thread, settings, 0x4C))
			return;
		if (!DisableParamWord(thread, settings, 0x58))
			return;
		AddPropWord(settings, 0xAF, 0);
		SetSlotIndexOn(settings, (int)ParamWord(settings, 0x110));
		if (!EnableParamWord(thread, settings, 0x50))
			return;
		if (!EnableParamWord(thread, settings, 0x5C))
			return;
		AddPropWord(settings, 0xB0, 1);
		SetSlotIndexOn(settings, (int)ParamWord(settings, 0x108));
		SetSlotIndexOn(settings, 0);
		for (int i = 0; i < 3; ++i)
		{
			if (settings && EntityType::IsParentOf(tTextBox, settings))
				SetNodePosX(settings, (float)static_cast<TextBox*>(settings)->GetStringWidth() + 1.0f);
		}
		if (!DisableParamWord(thread, settings, 0x54))
			return;
		if (!DisableParamWord(thread, settings, 0x4C))
			return;
		if (!DisableParamWord(thread, settings, 0x3C))
			return;
		if (!EnableParamWord(thread, settings, 0x48))
			return;
		if (!EnableParamWord(thread, settings, 0x60))
			return;
		if (!EnableParamWord(thread, settings, 0x40))
			return;
		if (!EnableParamWord(thread, settings, 0x44))
			return;
		AddPropWord(settings, 0xB2, 0);
		AddPropWord(settings, 0xB1, 1);
		SetNodePosX(settings, *(const float*)&settings->m_Parameters[0x144 / sizeof(uint32_t)]);
		if (settings && EntityType::IsParentOf(tTextBox, settings))
		{
			Vector4f pos;
			settings->GetPos(pos);
			SetNodePosX(settings, (float)static_cast<TextBox*>(settings)->GetStringWidth() + pos.x + 5.0f);
			SetNodePosX(settings, *(const float*)&settings->m_Parameters[0x144 / sizeof(uint32_t)] -
				*(const float*)&settings->m_Parameters[0x148 / sizeof(uint32_t)]);
			SetNodePosX(settings, (float)static_cast<TextBox*>(settings)->GetStringWidth() + pos.x + 70.0f);
			SetNodePosX(settings, *(const float*)&settings->m_Parameters[0x144 / sizeof(uint32_t)]);
			SetNodePosX(settings, (float)static_cast<TextBox*>(settings)->GetStringWidth() + pos.x + 4.0f);
			SetNodePosX(settings, *(const float*)&settings->m_Parameters[0x144 / sizeof(uint32_t)] -
				*(const float*)&settings->m_Parameters[0x148 / sizeof(uint32_t)]);
		}
	}

	//  Purpose: settings state for method 0x470 (@702050): runs
	//  the 0x470 helper (@6FF010) and pops the state message.
	static void State_702050(ScriptThread* thread, void*)
	{
		Helper_6FF010(thread);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: settings state helper for method 0x471 (@702070 ->
	//  @6FF950): disable/enable element series with property-word
	//  polls (0xAF/0xB0/0xB1/0xB2), gated enables on polls 0xB0/0xB1,
	//  and positioning blocks (box +0x144+70, +0x144, +0x144-+0x148,
	//  box +0x144+5, width+1 x3) on the settings node.
	static void Helper_6FF950(ScriptThread* thread)
	{
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!settings || !settings->m_Parameters)
			return;

		if (!DisableParamWord(thread, settings, 0x4C))
			return;
		if (!DisableParamWord(thread, settings, 0x58))
			return;
		AddPropWord(settings, 0xAF, 0);
		SetSlotIndexOn(settings, 0);
		if (!DisableParamWord(thread, settings, 0x48))
			return;
		if (!DisableParamWord(thread, settings, 0x54))
			return;
		AddPropWord(settings, 0xB2, 0);
		SetSlotIndexOn(settings, (int)ParamWord(settings, 0xEC));
		if (!EnableParamWord(thread, settings, 0x50))
			return;
		if (!EnableParamWord(thread, settings, 0x5C))
			return;
		AddPropWord(settings, 0xB0, 1);
		SetSlotIndexOn(settings, (int)ParamWord(settings, 0xE8));
		if (!EnableParamWord(thread, settings, 0x4C))
			return;
		if (!EnableParamWord(thread, settings, 0x60))
			return;
		AddPropWord(settings, 0xB1, 1);

		const float param144 = *(const float*)&settings->m_Parameters[0x144 / sizeof(uint32_t)];
		const float param148 = *(const float*)&settings->m_Parameters[0x148 / sizeof(uint32_t)];
		if (settings && EntityType::IsParentOf(tTextBox, settings))
		{
			auto* textBox = static_cast<TextBox*>(settings);
			Vector4f boxSize;
			textBox->GetActualBoxSize(boxSize);
			SetNodePosX(settings, boxSize.x + param144 + 70.0f);
			SetNodePosX(settings, param144);
			SetNodePosX(settings, param144 - param148);
		}

		uint32_t pollB0 = 0;
		PollWord_869E80(settings, 0xB0, pollB0);
		if (pollB0 == 1 && !EnableParamWord(thread, settings, 0x40))
			return;
		uint32_t pollB1 = 0;
		PollWord_869E80(settings, 0xB1, pollB1);
		if (pollB1 == 1 && !EnableParamWord(thread, settings, 0x44))
			return;

		if (settings && EntityType::IsParentOf(tTextBox, settings))
		{
			auto* textBox = static_cast<TextBox*>(settings);
			SetNodePosX(settings, param144 - param148);
			SetNodePosX(settings, param144);
			Vector4f boxSize;
			textBox->GetActualBoxSize(boxSize);
			Vector4f pos;
			settings->GetPos(pos);
			SetNodePosX(settings, boxSize.x + param144 + 5.0f);
			for (int i = 0; i < 3; ++i)
				SetNodePosX(settings, (float)textBox->GetStringWidth() + 1.0f);
		}
	}

	//  Purpose: settings state for method 0x471 (@702070): runs
	//  the 0x471 helper (@6FF950) and pops the state message.
	static void State_702070(ScriptThread* thread, void*)
	{
		Helper_6FF950(thread);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: settings state helper for method 0x472 (@700510):
	//  four-word argument {w0,w1,w2,w3} drives the footer-hint slot /
	//  enable-disable branches. Property polls 0xD0 (on the parent HUD)
	//  and Cache+0x390 property 0x31 gate branch A; property words
	//  0xAF/0xB0/0xB1/0xB2 are stored on the parent HUD. The tail sizes
	//  the three footer text boxes (0x48 Scroll, 0x50 Back, 0x4C Select)
	//  to their string width + 1.
	static void Helper_700510(ScriptThread* thread, const uint32_t* buf)
	{
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!settings || !settings->m_Parameters || !buf)
			return;
		Node* const hud = settings->GetParent();
		Node* const cache390 = ParamNode(CacheScriptNode, 0x390);

		int modeA = 0;
		if (buf[0] != 0)
		{
			uint32_t pollD0 = 0, poll31 = 0;
			PollWord_869E80(hud, 0xD0, pollD0);
			PollWord_869E80(cache390, 0x31, poll31);
			if (pollD0 != 1 || buf[0] != poll31)
				modeA = 1;
		}
		if (modeA == 0)
		{
			SetSlotIndexOn(ParamNode(settings, 0x4C), 0);
			if (!DisableParamWord(thread, settings, 0x4C))
				return;
			if (!DisableParamWord(thread, settings, 0x58))
				return;
			AddPropWord(hud, 0xAF, 0);
		}
		else
		{
			SetSlotIndexOn(ParamNode(settings, 0x4C), (int)buf[0]);
			if (!EnableParamWord(thread, settings, 0x4C))
				return;
			if (!EnableParamWord(thread, settings, 0x58))
				return;
		}
		AddPropWord(hud, 0xAF, 1);

		if (buf[1] == 0)
		{
			SetSlotIndexOn(ParamNode(settings, 0x50), 0);
			if (!DisableParamWord(thread, settings, 0x50))
				return;
			if (!DisableParamWord(thread, settings, 0x5C))
				return;
			AddPropWord(hud, 0xB0, 0);
		}
		else
		{
			SetSlotIndexOn(ParamNode(settings, 0x50), (int)buf[1]);
			if (!EnableParamWord(thread, settings, 0x50))
				return;
			if (!EnableParamWord(thread, settings, 0x5C))
				return;
			AddPropWord(hud, 0xB0, 1);
		}

		uint32_t pollD0b = 0;
		PollWord_869E80(hud, 0xD0, pollD0b);
		int modeC = 0;
		if (buf[2] == 0 || (pollD0b != 0 && buf[3] == 0))
		{
			SetSlotIndexOn(ParamNode(settings, 0x48), 0);
			if (!DisableParamWord(thread, settings, 0x48))
				return;
			if (!DisableParamWord(thread, settings, 0x54))
				return;
			if (!DisableParamWord(thread, settings, 0x60))
				return;
			AddPropWord(hud, 0xB1, 0);
			modeC = 0;
		}
		else
		{
			SetSlotIndexOn(ParamNode(settings, 0x48), (int)buf[2]);
			if (!EnableParamWord(thread, settings, 0x48))
				return;
			if (buf[3] == 0)
			{
				if (!EnableParamWord(thread, settings, 0x54))
					return;
				if (!DisableParamWord(thread, settings, 0x60))
					return;
				AddPropWord(hud, 0xB1, 0);
				modeC = 1;
			}
			else
			{
				if (!EnableParamWord(thread, settings, 0x60))
					return;
				if (!DisableParamWord(thread, settings, 0x54))
					return;
				AddPropWord(hud, 0xB1, 1);
				modeC = 0;
			}
		}
		AddPropWord(hud, 0xB2, modeC);

		for (uint32_t offset : { 0x48u, 0x50u, 0x4Cu })
		{
			Node* const node = ParamNode(settings, offset);
			if (node && EntityType::IsParentOf(tTextBox, node))
			{
				auto* sprite = static_cast<Sprite*>(node);
				Vector4f size;
				sprite->GetSpriteSize(size);
				size.x = (float)static_cast<TextBox*>(node)->GetStringWidth() + 1.0f;
				size.a = 0.0f;
				sprite->SetSpriteSize(size);
			}
		}
	}

	//  Purpose: settings state for method 0x472 (@702090): copies
	//  the four argument words, runs the 0x472 helper (@700510),
	//  and pops the state message.
	static void State_702090(ScriptThread* thread, void* args)
	{
		uint32_t buf[4] = {};
		if (args)
			std::memcpy(buf, args, sizeof(buf));
		Helper_700510(thread, buf);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: owned string copy/release pair for the 0x477
	//  helper (native @488290 pool strdup / @4778D0 release;
	//  same new char[] model as master_control_load_ctrl).
	static uint32_t HudPoolStrdup(const char* src)
	{
		if (!src)
			return 0;
		char* const copy = new char[std::strlen(src) + 1];
		std::strcpy(copy, src);
		return (uint32_t)(uintptr_t)copy;
	}

	static void HudReleaseString(uint32_t& word)
	{
		if (word)
		{
			delete[] (char*)(uintptr_t)word;
			word = 0;
		}
	}

	//  Purpose: formatter for the 0x468 tail's element names (@0x485E20
	//  with a tINTEGER argument, e.g. "BorderCorner_%i"): format one int
	//  into a heap-owned string copy (HUD_Pause_Statistics
	//  FormatInt_485E20 precedent).
	static uint32_t FormatName_485E20(const char* fmt, int value)
	{
		char tmp[64] = {};
		std::snprintf(tmp, sizeof(tmp), fmt, value);
		char* const copy = new char[std::strlen(tmp) + 1];
		std::strcpy(copy, tmp);
		return (uint32_t)(uintptr_t)copy;
	}

	//  Purpose: settings state helper for method 0x473 (@6FC1B0 ->
	//  @6FB860): disables +0x3C/+0x40/+0x44, spacing from poll
	//  0xB1 (40 vs 70), positions the node at arg x (then
	//  x-+0x148) via GetPos/SetPos, with box-width follow-ups
	//  gated on the +0x4C/+0x50 slot indices and polls
	//  0xD0/0x31/0xB1.
	static void Helper_6FB860(ScriptThread* thread, const float* argX)
	{
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!settings || !settings->m_Parameters || !argX)
			return;

		if (!DisableParamWord(thread, settings, 0x3C))
			return;
		if (!DisableParamWord(thread, settings, 0x40))
			return;
		if (!DisableParamWord(thread, settings, 0x44))
			return;

		uint32_t pollB1 = 0;
		PollWord_869E80(settings, 0xB1, pollB1);
		const float spacing = pollB1 == 1 ? 40.0f : 70.0f;
		const float param148 = *(const float*)&settings->m_Parameters[0x148 / sizeof(uint32_t)];

		SetNodePosX(settings, argX[0]);
		SetNodePosX(settings, argX[0] - param148);
		float layoutX = argX[0];

		Node* const node4C = ParamNode(settings, 0x4C);
		const uint32_t d84C = node4C ? *(const uint32_t*)((const char*)node4C + 0xD8) : 0;
		if ((d84C & 0x7FF0000u) != 0)
		{
			uint32_t pollD0 = 0, poll31 = 0;
			PollWord_869E80(settings, 0xD0, pollD0);
			PollWord_869E80(settings, 0x31, poll31);
			const int slot4C = (int)((int32_t)(d84C << 5) >> 0x15);
			if (pollD0 != 1 || slot4C != (int)poll31)
			{
				if (!EnableParamWord(thread, settings, 0x3C))
					return;
				if (settings && EntityType::IsParentOf(tTextBox, settings))
				{
					auto* textBox = static_cast<TextBox*>(settings);
					Vector4f boxSize;
					textBox->GetActualBoxSize(boxSize);
					Vector4f pos;
					settings->GetPos(pos);
					SetNodePosX(settings, (float)textBox->GetStringWidth() + argX[0] + 5.0f);
					settings->GetPos(pos);
					layoutX = boxSize.x + pos.x + spacing;
				}
			}
		}

		SetNodePosX(settings, layoutX);
		SetNodePosX(settings, layoutX - param148);

		Node* const node50 = ParamNode(settings, 0x50);
		const uint32_t d850 = node50 ? *(const uint32_t*)((const char*)node50 + 0xD8) : 0;
		const int slot50 = (int)((int32_t)(d850 << 5) >> 0x15);
		if (slot50 != 0)
		{
			if (settings && EntityType::IsParentOf(tTextBox, settings))
			{
				auto* textBox = static_cast<TextBox*>(settings);
				Vector4f boxSize;
				textBox->GetActualBoxSize(boxSize);
				if (!EnableParamWord(thread, settings, 0x40))
					return;
				Vector4f pos;
				settings->GetPos(pos);
				SetNodePosX(settings, (float)textBox->GetStringWidth() + layoutX + 5.0f);
				settings->GetPos(pos);
				layoutX = boxSize.x + pos.x + spacing;
			}
		}

		SetNodePosX(settings, layoutX);
		SetNodePosX(settings, layoutX - param148);
		SetNodePosX(settings, layoutX - param148);

		uint32_t pollB1b = 0;
		PollWord_869E80(settings, 0xB1, pollB1b);
		if (pollB1b == 1)
		{
			if (!EnableParamWord(thread, settings, 0x44))
				return;
			if (settings && EntityType::IsParentOf(tTextBox, settings))
			{
				Vector4f pos;
				settings->GetPos(pos);
				SetNodePosX(settings, (float)static_cast<TextBox*>(settings)->GetStringWidth() + layoutX + 5.0f);
			}
		}
	}

	//  Purpose: settings state for method 0x473 (@6FC1B0): runs
	//  the 0x473 helper (@6FB860) on the dereferenced first
	//  argument word as float x, and pops the state message.
	static void State_6FC1B0(ScriptThread* thread, void* args)
	{
		const float* const argPtr = args ? reinterpret_cast<const float*>(args) : nullptr;
		const float argX = argPtr ? *argPtr : 0.0f;
		Helper_6FB860(thread, &argX);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: settings state helper for method 0x477 (@6FD320):
	//  reset params+0xE0/-0xE4 string to "", walk the Cache+0x3B0
	//  list (bound Common+0x2CC) for the element whose Control key
	//  string (@9249C0) equals the argument word; on match clear
	//  its key (@9247B0 ""), record the cursor in +0xE0, and store
	//  a pool copy of the argument string (or 0) in +0xE4.
	static void Helper_6FD320(ScriptThread* thread, const uint32_t* buf)
	{
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!settings || !settings->m_Parameters || !buf)
			return;
		uint32_t* const p = settings->m_Parameters;

		settings->_86B4B0(0x33);
		p[0xE0 / sizeof(uint32_t)] = 0xFFFFFFFFu;
		uint32_t currentString = HudPoolStrdup("");
		settings->_86B4B0(0x34);
		HudReleaseString(p[0xE4 / sizeof(uint32_t)]);
		p[0xE4 / sizeof(uint32_t)] = currentString;

		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		auto listElemNode = [&](const uint32_t listWord, const int index) -> Node* {
			if (!listWord || !listType || listWord < 0x1000000 || index < 0)
				return nullptr;
			const int stride = *(const int*)((const char*)listType + 0x24);
			if (stride <= 0)
				return nullptr;
			auto* list = reinterpret_cast<const std::vector<char>*>((uintptr_t)listWord);
			if (((size_t)index + 1) * (size_t)stride * 4 > list->size())
				return nullptr;
			return (Node*)(uintptr_t)*(const uint32_t*)(list->data() + (size_t)index * (size_t)stride * 4);
		};

		settings->_86B4B0(0x4E);
		p[0x14C / sizeof(uint32_t)] = 0;
		const int bound = CommonScriptNode && CommonScriptNode->m_Parameters
			? (int)CommonScriptNode->m_Parameters[0x2CC / sizeof(uint32_t)] - 1
			: -1;
		while ((int)p[0x14C / sizeof(uint32_t)] <= bound)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xCC);
			Node* const elem = listElemNode(ParamWord(CacheScriptNode, 0x3B0), (int)p[0x14C / sizeof(uint32_t)]);
			if (elem && Node::IsLiveRegisteredNode(elem))
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xCC);
				uint32_t poll1 = 0;
				PollWord_869E80(elem, 1, poll1);
				if (poll1 == 1)
				{
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0xCC);
					const char* keyStr = nullptr;
					if (EntityType::IsParentOf(tControl, elem))
						keyStr = static_cast<Control*>(elem)->GetKeyStr();
					const char* wantStr = reinterpret_cast<const char*>((uintptr_t)buf[0]);
					const bool equal = keyStr && wantStr && std::strcmp(keyStr, wantStr) == 0;
					if (equal)
					{
						//  Native @9249C0 result check folds into the
						//  string equality above (StringType op1).
						if (CacheScriptNode)
							CacheScriptNode->_86B4B0(0xCC);
						if (EntityType::IsParentOf(tControl, elem))
							static_cast<Control*>(elem)->SetKeyStr("");
						settings->_86B4B0(0x33);
						p[0xE0 / sizeof(uint32_t)] = p[0x14C / sizeof(uint32_t)];
						currentString = buf[0] ? HudPoolStrdup(wantStr) : 0;
						settings->_86B4B0(0x34);
						HudReleaseString(p[0xE4 / sizeof(uint32_t)]);
						p[0xE4 / sizeof(uint32_t)] = currentString;
					}
				}
			}
			settings->_86B4B0(0x4E);
			p[0x14C / sizeof(uint32_t)] += 1;
		}
	}

	//  Purpose: settings state for method 0x477 (@6FE8C0): copies
	//  the two argument words, runs the 0x477 helper (@6FD320),
	//  and pops the state message.
	static void State_6FE8C0(ScriptThread* thread, void* args)
	{
		uint32_t buf[2] = {};
		if (args)
			std::memcpy(buf, args, sizeof(buf));
		Helper_6FD320(thread, buf);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: settings state helper for method 0x478 (@6FD560):
	//  set the Control key string (@9247B0) from the argument word,
	//  journal 0xCC, then repeat per property-0x16 poll outcome
	//  (0/1/5 continue, others stop).
	static void Helper_6FD560(ScriptThread* thread, const uint32_t* buf)
	{
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!settings || !settings->m_Parameters || !buf)
			return;

		uint32_t poll16 = 0;
		PollWord_869E80(settings, 0x16, poll16);
		const char* const keyStr = reinterpret_cast<const char*>((uintptr_t)buf[0]);
		auto setKey = [&]() {
			if (EntityType::IsParentOf(tControl, settings))
				static_cast<Control*>(settings)->SetKeyStr(keyStr);
		};

		settings->_86B4B0(0xCC);
		setKey();
		if (poll16 == 0)
		{
			settings->_86B4B0(0xCC);
			setKey();
			return;
		}
		if (poll16 == 1 || poll16 == 5)
		{
			settings->_86B4B0(0xCC);
			setKey();
		}
	}

	//  Purpose: settings state for method 0x478 (@6FE900): copies
	//  the two argument words, runs the 0x478 helper (@6FD560),
	//  and pops the state message.
	static void State_6FE900(ScriptThread* thread, void* args)
	{
		uint32_t buf[2] = {};
		if (args)
			std::memcpy(buf, args, sizeof(buf));
		Helper_6FD560(thread, buf);
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: settings state helper for method 0x479 (@6FB7E0):
	//  index-search the Cache+0x3B8 list (Global[50] op7) for the
	//  argument word; journal 0x32 and record found/not-found in
	//  params+0xDC (1/0).
	static void Helper_6FB7E0(ScriptThread* thread, const uint32_t* buf)
	{
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!settings || !settings->m_Parameters || !buf)
			return;

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xCE);
		DataType* const type50 = (DataType*)GlobalScriptsArray[50];
		uint32_t listWord = ParamWord(CacheScriptNode, 0x3B8);
		int foundIndex = -1;
		if (type50 && listWord)
		{
			uint32_t elemWord = buf[0];
			int* pp[3] = { (int*)&foundIndex, (int*)&elemWord, (int*)&listWord };
			type50->PerformOperation(7, pp);
		}
		settings->_86B4B0(0x32);
		settings->m_Parameters[0xDC / sizeof(uint32_t)] = foundIndex >= 0 ? 1u : 0u;
	}

	//  Purpose: settings state for method 0x479 (@6FC1E0): runs
	//  the 0x479 helper (@6FB7E0) on the dereferenced first
	//  argument word, and pops the state message.
	static void State_6FC1E0(ScriptThread* thread, void* args)
	{
		const uint32_t* const argPtr = args ? reinterpret_cast<const uint32_t*>(args) : nullptr;
		const uint32_t argWord = argPtr ? *argPtr : 0;
		Helper_6FB7E0(thread, &argWord);
		if (thread)
			thread->DecreaseStateMessageCount();
	}


//  Purpose: settings state helper for method 0x476 (@6FC210):
//  index-searches the Cache params+0x3B8 list (Global[50]
//  list(string) op7, journal 0xCE on Cache) for buf[0] and
//  records the result index (or -1) as property 0x17 on the
//  buf[1] node. It then maps a mode word (buf[2]==1 ?
//  settings params+0xE0 : property-0x16 poll of buf[1]) through
//  the 51-row table below: on a mapped mode it repeats the
//  search (journal 0xCE on Cache again) and writes the index as
//  the mapped property 0x10..0x42 on the Cache params+0x398
//  node; unmapped modes skip that store. The tail always runs:
//  poll property 0x17 back off buf[1], take that element of
//  the Cache+0x3B8 list, look it up in the Cache+0x3B4 dict
//  (Global[218] op7), and store the result as property 0x19 on
//  buf[1]. Runs when a baked settings script invokes 0x476
//  with {searched word, target node, mode selector}.
static void Helper_6FC210(ScriptThread* thread, const uint32_t* buf)
{
	Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
	if (!settings || !settings->m_Parameters || !buf)
		return;

	//  Native ECX for the head/tail property calls and both
	//  polls is [buf+4] (assembly), not the settings node.
	Node* argNode = (Node*)(uintptr_t)buf[1];
	//  Port guard: buf[1] is a caller-supplied node word;
	//  only use it when it is a live registered node.
	if (argNode && !Node::IsLiveRegisteredNode(argNode))
		argNode = nullptr;
	DataType* const type50 = (DataType*)GlobalScriptsArray[50]; // @A3B86C list(string)
	DataType* const type218 = (DataType*)GlobalScriptsArray[218]; // @A3BB0C dict(integer)

	//  Purpose: element word of the Cache params+0x3B8 list at
	//  index (Global[50] stride at type+0x24). Native reads the
	//  three-level [[listWord+4]+4] buffer unchecked; the port's
	//  list(string) storage is a std::vector<char>* directly
	//  (ListStorageElemWord / character_trigger_ctrl listElem50
	//  precedent), so decode that and bounds-check instead.
	auto listElem50 = [&](const uint32_t listWord, const int index) -> uint32_t {
		if (!listWord || !type50 || listWord < 0x1000000 || index < 0)
			return 0;
		const int stride = *(const int*)((const char*)type50 + 0x24);
		if (stride <= 0)
			return 0;
		auto* list = reinterpret_cast<const std::vector<char>*>((uintptr_t)listWord);
		if (((size_t)index + 1) * (size_t)stride * 4 > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * (size_t)stride * 4);
	};

	//  Head search: list word is loaded before the journal.
	const uint32_t headListWord = ParamWord(CacheScriptNode, 0x3B8);
	if (CacheScriptNode)
		CacheScriptNode->_86B4B0(0xCE);
	int headFoundIndex = -1;
	if (type50 && headListWord)
	{
		uint32_t elemWord = buf[0];
		uint32_t listWord = headListWord;
		int* pp[3] = { (int*)&headFoundIndex, (int*)&elemWord, (int*)&listWord };
		type50->PerformOperation(7, pp);
	}
	AddPropWord(argNode, 0x17, (uint32_t)headFoundIndex);

	//  Mode word: params+0xE0 when buf[2]==1, else the buf[1]
	//  node's property 0x16.
	uint32_t modeWord = 0;
	if (buf[2] == 1)
		modeWord = ParamWord(settings, 0xE0);
	else
		PollWord_869E80(argNode, 0x16, modeWord);

	//  Native compare-chain (@6FC28F..@6FC44F, common AddProp at
	//  @6FD272): 51 duplicated blocks differing only in the
	//  property index. Collapsed to a row table as in
	//  Trigger_Root_Menu's Helper_7FECB0. Row order below keeps
	//  the native chain's anomalies: 0x34->0x26 sits after
	//  0x15, 0x30->0x3B between 0x29/0x2A, 0x31->0x3F, the
	//  crossed 0x2E->0x40 / 0x2F->0x41 pair, and 0x32->0x42
	//  last. Modes 0x2D and 0x33 (and anything outside the
	//  table) match no row and jump straight to the tail.
	struct ModeRow { uint32_t mode; uint32_t propertyIndex; };
	static const ModeRow modeRows[] = {
		{0x00, 0x10}, {0x01, 0x11}, {0x02, 0x12}, {0x03, 0x13},
		{0x04, 0x14}, {0x05, 0x15}, {0x06, 0x16}, {0x07, 0x17},
		{0x08, 0x18}, {0x09, 0x19}, {0x0a, 0x1a}, {0x0b, 0x1b},
		{0x0c, 0x1c}, {0x0d, 0x1d}, {0x0e, 0x1e}, {0x0f, 0x1f},
		{0x10, 0x20}, {0x11, 0x21}, {0x12, 0x22}, {0x13, 0x23},
		{0x14, 0x24}, {0x15, 0x25}, {0x34, 0x26}, {0x16, 0x27},
		{0x17, 0x28}, {0x18, 0x29}, {0x19, 0x2a}, {0x1a, 0x2b},
		{0x1b, 0x2c}, {0x1c, 0x2d}, {0x1d, 0x2e}, {0x1e, 0x2f},
		{0x1f, 0x30}, {0x20, 0x31}, {0x21, 0x32}, {0x22, 0x33},
		{0x23, 0x34}, {0x24, 0x35}, {0x25, 0x36}, {0x26, 0x37},
		{0x27, 0x38}, {0x28, 0x39}, {0x29, 0x3a}, {0x30, 0x3b},
		{0x2a, 0x3c}, {0x2b, 0x3d}, {0x2c, 0x3e}, {0x31, 0x3f},
		{0x2f, 0x41}, {0x2e, 0x40}, {0x32, 0x42},
	};
	for (const ModeRow& row : modeRows)
	{
		if (row.mode != modeWord)
			continue;
		//  Per-case loads (EDI=+0x398 node, EBX=+0x3B8 list)
		//  happen before the repeated journal/search.
		Node* const cache398Node = ParamNode(CacheScriptNode, 0x398);
		const uint32_t caseListWord = ParamWord(CacheScriptNode, 0x3B8);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xCE);
		int caseFoundIndex = -1;
		if (type50 && caseListWord)
		{
			uint32_t elemWord = buf[0];
			uint32_t listWord = caseListWord;
			int* pp[3] = { (int*)&caseFoundIndex, (int*)&elemWord, (int*)&listWord };
			type50->PerformOperation(7, pp);
		}
		AddPropWord(cache398Node, row.propertyIndex, (uint32_t)caseFoundIndex);
		break;
	}

	//  Tail (@6FD281, reached on both paths): journal 0xCD
	//  (Cache+0x3B4 word loaded first), journal 0xCE
	//  (Cache+0x3B8 list reloaded first), poll buf[1] property
	//  0x17 as a list index, read that element, run Global[218]
	//  op7 over it against the +0x3B4 dict, and store the result
	//  as buf[1] property 0x19. Same Cache pattern as
	//  character_trigger_ctrl's Helper_60C990 cacheBlock.
	const uint32_t cache3B4Word = ParamWord(CacheScriptNode, 0x3B4);
	if (CacheScriptNode)
		CacheScriptNode->_86B4B0(0xCD);
	const uint32_t cache3B8Word = ParamWord(CacheScriptNode, 0x3B8);
	if (CacheScriptNode)
		CacheScriptNode->_86B4B0(0xCE);
	uint32_t poll17 = 0;
	PollWord_869E80(argNode, 0x17, poll17);
	const uint32_t tailElemWord = listElem50(cache3B8Word, (int)poll17);
	uint32_t tailOutWord = 0;
	{
		uint32_t elemWord = tailElemWord;
		uint32_t dictWord = cache3B4Word;
		int* pp[3] = { (int*)&tailOutWord, (int*)&elemWord, (int*)&dictWord };
		if (type218)
			type218->PerformOperation(7, pp);
	}
	AddPropWord(argNode, 0x19, tailOutWord);
}

//  Purpose: settings state for method 0x476 (@6FE880): copies
//  the three argument words, runs the 0x476 helper (@6FC210),
//  and pops the state message.
static void State_6FE880(ScriptThread* thread, void* args)
{
	uint32_t buf[3] = {};
	if (args)
		std::memcpy(buf, args, sizeof(buf));
	Helper_6FC210(thread, buf);
	if (thread)
		thread->DecreaseStateMessageCount();
}


//  Purpose: settings state helper for method 0x468 (@700B70, called
//  by @702010): seeds the settings node's script-slot table
//  (params+0xE8..+0x144 slot indices, +0x148/+0x144 layout floats),
//  then resolves every settings-menu element node by name into its
//  params slot -- GfxFolder artwork (TopBlackBg/YellowBG/EffectBG/
//  edges/headers), StartMap under the scene, MenuCursor, the
//  mission-locked/teaser/won text boxes, PC key hints, scroll/select/
//  back captions and sprites -- so the 0x469..0x475 page states can
//  show, hide and relabel them. Each resolved element also gets
//  TriggerScript(0x48, 0xD3, {Cache params+0x2D4 word}) and a text
//  slot index (polls 0x1C/0x30/0x31/0x32 on the Cache params+0x390
//  node, constants 0x15F/0x78/0x111/0x162..0x164 elsewhere), and the
//  PcVersionNum box receives the builtin version string. Bail
//  checks follow the native nested-if cascade on the thread's
//  call-stack ref (flattened to early returns, file idiom).
//  The tail builds the border/icon lists: two name walks over the
//  GfxBorders children ("BorderCorner_%i" bound params+0xC0,
//  "BorderLine_%i" bound params+0xC4) pushing found nodes into
//  params+0xBC, a child walk collecting the "NG_border" children
//  into params+0xC8, and a MissionIcons child walk splitting
//  "misicon"/"submisicon"/"taxiicon"/"completeicon" into
//  params+0xCC/+0xD0/+0xD4/+0xD8. The second argument is the
//  native out flag (@702010 passes &local), set to 1 when the tail
//  finishes.
static void Helper_700B70(ScriptThread* thread, int* tailDone)
{
	Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
	if (!settings || !settings->m_Parameters)
		return;
	uint32_t* const p = settings->m_Parameters;
	Node* const hud = settings->GetParent();
	Node* foundNode = nullptr;
	Node* gfxFolder = nullptr;

	settings->_86B4B0(0x35);
	settings->_86B4B0(0x36);
	settings->m_Parameters[0xE8 / sizeof(uint32_t)] = 0x18;
	settings->_86B4B0(0x37);
	settings->m_Parameters[0xEC / sizeof(uint32_t)] = 0x19;
	settings->_86B4B0(0x38);
	settings->m_Parameters[0xF0 / sizeof(uint32_t)] = 0x1A;
	settings->_86B4B0(0x39);
	settings->m_Parameters[0xF4 / sizeof(uint32_t)] = 0x25;
	settings->_86B4B0(0x3A);
	settings->m_Parameters[0xF8 / sizeof(uint32_t)] = 0x2B;
	settings->_86B4B0(0x3B);
	settings->m_Parameters[0xFC / sizeof(uint32_t)] = 0x2C;
	settings->_86B4B0(0x3C);
	settings->m_Parameters[0x100 / sizeof(uint32_t)] = 0x2D;
	settings->_86B4B0(0x3D);
	settings->m_Parameters[0x104 / sizeof(uint32_t)] = 0x31;
	settings->_86B4B0(0x3E);
	settings->m_Parameters[0x108 / sizeof(uint32_t)] = 0x41;
	settings->_86B4B0(0x3F);
	settings->m_Parameters[0x10C / sizeof(uint32_t)] = 0x42;
	settings->_86B4B0(0x40);
	settings->m_Parameters[0x110 / sizeof(uint32_t)] = 0x64;
	settings->_86B4B0(0x41);
	settings->m_Parameters[0x114 / sizeof(uint32_t)] = 0x67;
	settings->_86B4B0(0x42);
	settings->m_Parameters[0x118 / sizeof(uint32_t)] = 0x8A;
	settings->_86B4B0(0x43);
	settings->m_Parameters[0x11C / sizeof(uint32_t)] = 0xB7;
	settings->_86B4B0(0x44);
	settings->m_Parameters[0x120 / sizeof(uint32_t)] = 0xB8;
	settings->_86B4B0(0x45);
	settings->m_Parameters[0x124 / sizeof(uint32_t)] = 0xB9;
	settings->_86B4B0(0x46);
	settings->m_Parameters[0x128 / sizeof(uint32_t)] = 0xBA;
	settings->_86B4B0(0x47);
	settings->m_Parameters[0x12C / sizeof(uint32_t)] = 0xBB;
	settings->_86B4B0(0x48);
	settings->m_Parameters[0x130 / sizeof(uint32_t)] = 0x134;
	settings->_86B4B0(0x49);
	settings->m_Parameters[0x134 / sizeof(uint32_t)] = 0x135;
	settings->_86B4B0(0x4A);
	settings->m_Parameters[0x138 / sizeof(uint32_t)] = 0x136;
	settings->_86B4B0(0x4B);
	settings->m_Parameters[0x13C / sizeof(uint32_t)] = 0x35;
	settings->_86B4B0(0x4C);
	settings->m_Parameters[0x140 / sizeof(uint32_t)] = 0x15;
	settings->_86B4B0(0x4D);
	settings->m_Parameters[0x144 / sizeof(uint32_t)] = 0x42F80000;
	settings->_86B4B0(0x4C);
	settings->m_Parameters[0x148 / sizeof(uint32_t)] = 0x42000000;
	settings->_86B4B0(0x4D);
	settings->m_Parameters[0x144 / sizeof(uint32_t)] = 0x42E40000;
	//  Native stores params+0x148 = 0x41B00000 here with no paired
	//  journal, immediately before the GfxFolder find (asm @700D97).
	settings->m_Parameters[0x148 / sizeof(uint32_t)] = 0x41B00000;

	foundNode = hud ? hud->FindNode("GfxFolder") : nullptr;
	gfxFolder = foundNode;
	settings->_86B4B0(0x0);
	settings->m_Parameters[0x14 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("TopBlackBg") : nullptr;
	settings->_86B4B0(0x3);
	settings->m_Parameters[0x20 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("YellowBG") : nullptr;
	settings->_86B4B0(0x2);
	settings->m_Parameters[0x1C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	{
		Node* const scene = static_cast<Node*>(settings->GetScene());
		Node* const startMap = scene ? scene->FindNode("StartMap") : nullptr;
		settings->_86B4B0(0x24);
		settings->m_Parameters[0xA4 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)startMap;
		if (!thread || thread->HasCallStackRef())
			return;
		if (!startMap)
		{
			settings->_86B4B0(0x25);
			settings->m_Parameters[0xA8 / sizeof(uint32_t)] = 1;
		}
	}

	foundNode = hud ? hud->FindNode("MenuCursor") : nullptr;
	settings->_86B4B0(0x29);
	settings->m_Parameters[0xB8 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("EffectBG") : nullptr;
	settings->_86B4B0(0x1);
	settings->m_Parameters[0x18 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("BottomBlackBg") : nullptr;
	settings->_86B4B0(0x4);
	settings->m_Parameters[0x24 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("TopEdgeBg") : nullptr;
	settings->_86B4B0(0x5);
	settings->m_Parameters[0x28 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("BottomEdgeBg") : nullptr;
	settings->_86B4B0(0x6);
	settings->m_Parameters[0x2C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("HeaderLineTop") : nullptr;
	settings->_86B4B0(0x7);
	settings->m_Parameters[0x30 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("HeaderBg") : nullptr;
	settings->_86B4B0(0x8);
	settings->m_Parameters[0x34 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("HeaderLineBottom") : nullptr;
	settings->_86B4B0(0x9);
	settings->m_Parameters[0x38 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("MisLockedTb") : nullptr;
	settings->_86B4B0(0x14);
	settings->m_Parameters[0x64 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("MisLockedTbBg") : nullptr;
	settings->_86B4B0(0x15);
	settings->m_Parameters[0x68 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	//  Purpose: native TriggerScript @86A2B0 (0x48, 0xD3, &word)
	//  on the node in the given settings params slot, word reloaded
	//  from Cache params+0x2D4 on every call (asm push order verified
	//  for all 21 sites; ECX targets listed in the ambiguity block).
	auto triggerOnParam = [&](unsigned byteOffset) {
		Node* const target = ParamNode(settings, byteOffset);
		if (target)
		{
			uint32_t word = ParamWord(CacheScriptNode, 0x2D4);
			target->TriggerScript(0x48, 0xD3, (const uint8_t*)&word);
		}
	};
	triggerOnParam(0x64);
	if (!thread || thread->HasCallStackRef())
		return;
	triggerOnParam(0x68);
	if (!thread || thread->HasCallStackRef())
		return;

	Node* const cache390 = ParamNode(CacheScriptNode, 0x390);
	uint32_t pollWord = 0;
	PollWord_869E80(cache390, 0x1C, pollWord);
	SetSlotIndexOn(ParamNode(settings, 0x64), (int)pollWord);
	PollWord_869E80(cache390, 0x1C, pollWord);
	SetSlotIndexOn(ParamNode(settings, 0x68), (int)pollWord);

	foundNode = gfxFolder ? gfxFolder->FindNode("FailedTextTb") : nullptr;
	settings->_86B4B0(0x1F);
	settings->m_Parameters[0x90 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("AudioSysDetailTextTB") : nullptr;
	settings->_86B4B0(0x21);
	settings->m_Parameters[0x98 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	triggerOnParam(0x98);
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("ScreenResDetailTextTB") : nullptr;
	settings->_86B4B0(0x22);
	settings->m_Parameters[0x9C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	triggerOnParam(0x9C);
	if (!thread || thread->HasCallStackRef())
		return;
	SetSlotIndexOn(ParamNode(settings, 0x9C), 0x15F);

	foundNode = gfxFolder ? gfxFolder->FindNode("PcVersionNum") : nullptr;
	settings->_86B4B0(0x20);
	settings->m_Parameters[0x94 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	{
		char* versionStr = nullptr;
		tBuiltin->GetVersionNumber(&versionStr);
		Node* const versionNode = ParamNode(settings, 0x94);
		if (versionNode && versionStr && EntityType::IsParentOf(tTextBox, versionNode))
			static_cast<TextBox*>(versionNode)->SetText(versionStr);
		delete[] versionStr;
	}

	foundNode = gfxFolder ? gfxFolder->FindNode("GoldTeaserTb") : nullptr;
	settings->_86B4B0(0x16);
	settings->m_Parameters[0x6C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("SilverTeaserTb") : nullptr;
	settings->_86B4B0(0x17);
	settings->m_Parameters[0x70 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("BronzeTeaserTb") : nullptr;
	settings->_86B4B0(0x18);
	settings->m_Parameters[0x74 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("GoldWonTb") : nullptr;
	settings->_86B4B0(0x19);
	settings->m_Parameters[0x78 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("SilverWonTb") : nullptr;
	settings->_86B4B0(0x1A);
	settings->m_Parameters[0x7C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("BronzeWonTb") : nullptr;
	settings->_86B4B0(0x1B);
	settings->m_Parameters[0x80 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("GoldWonTbBg") : nullptr;
	settings->_86B4B0(0x1C);
	settings->m_Parameters[0x84 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("SilverWonTbBg") : nullptr;
	settings->_86B4B0(0x1D);
	settings->m_Parameters[0x88 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("BronzeWonTbBg") : nullptr;
	settings->_86B4B0(0x1E);
	settings->m_Parameters[0x8C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	triggerOnParam(0x6C);
	if (!thread || thread->HasCallStackRef())
		return;
	SetSlotIndexOn(ParamNode(settings, 0x6C), 0x78);
	triggerOnParam(0x70);
	if (!thread || thread->HasCallStackRef())
		return;
	SetSlotIndexOn(ParamNode(settings, 0x70), 0x78);
	triggerOnParam(0x74);
	if (!thread || thread->HasCallStackRef())
		return;
	SetSlotIndexOn(ParamNode(settings, 0x74), 0x78);
	triggerOnParam(0x78);
	if (!thread || thread->HasCallStackRef())
		return;
	SetSlotIndexOn(ParamNode(settings, 0x78), 0x111);
	triggerOnParam(0x7C);
	if (!thread || thread->HasCallStackRef())
		return;
	SetSlotIndexOn(ParamNode(settings, 0x7C), 0x111);
	triggerOnParam(0x80);
	if (!thread || thread->HasCallStackRef())
		return;
	SetSlotIndexOn(ParamNode(settings, 0x80), 0x111);
	triggerOnParam(0x84);
	if (!thread || thread->HasCallStackRef())
		return;
	SetSlotIndexOn(ParamNode(settings, 0x84), 0x111);
	triggerOnParam(0x88);
	if (!thread || thread->HasCallStackRef())
		return;
	SetSlotIndexOn(ParamNode(settings, 0x88), 0x111);
	triggerOnParam(0x8C);
	if (!thread || thread->HasCallStackRef())
		return;
	SetSlotIndexOn(ParamNode(settings, 0x8C), 0x111);

	foundNode = gfxFolder ? gfxFolder->FindNode("Enter_KEY_Tb") : nullptr;
	settings->_86B4B0(0xA);
	settings->m_Parameters[0x3C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("Esc_KEY_Tb") : nullptr;
	settings->_86B4B0(0xB);
	settings->m_Parameters[0x40 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("A_KEY_Tb") : nullptr;
	settings->_86B4B0(0xC);
	settings->m_Parameters[0x44 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	triggerOnParam(0x3C);
	if (!thread || thread->HasCallStackRef())
		return;
	triggerOnParam(0x40);
	if (!thread || thread->HasCallStackRef())
		return;
	triggerOnParam(0x44);
	if (!thread || thread->HasCallStackRef())
		return;
	SetSlotIndexOn(ParamNode(settings, 0x3C), 0x162);
	SetSlotIndexOn(ParamNode(settings, 0x40), 0x163);
	SetSlotIndexOn(ParamNode(settings, 0x44), 0x164);

	foundNode = gfxFolder ? gfxFolder->FindNode("Scroll_Tb") : nullptr;
	settings->_86B4B0(0xD);
	settings->m_Parameters[0x48 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("Select_Tb") : nullptr;
	settings->_86B4B0(0xE);
	settings->m_Parameters[0x4C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("Back_Tb") : nullptr;
	settings->_86B4B0(0xF);
	settings->m_Parameters[0x50 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	//  Native AddScriptProperty @869EA0 runs on the parent HUD node
	//  (asm ECX = [EDI+0x40]), property 0xD0 = 1.
	AddPropWord(hud, 0xD0, 1);

	foundNode = gfxFolder ? gfxFolder->FindNode("scroll_pc_spr") : nullptr;
	settings->_86B4B0(0x10);
	settings->m_Parameters[0x54 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("select_pc_spr") : nullptr;
	settings->_86B4B0(0x11);
	settings->m_Parameters[0x58 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("back_pc_spr") : nullptr;
	settings->_86B4B0(0x12);
	settings->m_Parameters[0x5C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("delete_pc_spr") : nullptr;
	settings->_86B4B0(0x13);
	settings->m_Parameters[0x60 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("Caption_Yellow") : nullptr;
	settings->_86B4B0(0x27);
	settings->m_Parameters[0xB0 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	foundNode = gfxFolder ? gfxFolder->FindNode("Caption_Black") : nullptr;
	settings->_86B4B0(0x28);
	settings->m_Parameters[0xB4 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)foundNode;
	if (!thread || thread->HasCallStackRef())
		return;

	triggerOnParam(0xB0);
	if (!thread || thread->HasCallStackRef())
		return;
	triggerOnParam(0xB4);
	if (!thread || thread->HasCallStackRef())
		return;
	triggerOnParam(0x48);
	if (!thread || thread->HasCallStackRef())
		return;
	triggerOnParam(0x4C);
	if (!thread || thread->HasCallStackRef())
		return;
	triggerOnParam(0x50);
	if (!thread || thread->HasCallStackRef())
		return;

	PollWord_869E80(cache390, 0x30, pollWord);
	SetSlotIndexOn(ParamNode(settings, 0x48), (int)pollWord);
	PollWord_869E80(cache390, 0x31, pollWord);
	SetSlotIndexOn(ParamNode(settings, 0x4C), (int)pollWord);
	PollWord_869E80(cache390, 0x32, pollWord);
	SetSlotIndexOn(ParamNode(settings, 0x50), (int)pollWord);

	settings->_86B4B0(0x2A);
	{
		//  Native clears the params+0xBC list here (vtable op 3 on
		//  GlobalScriptsArray[65] @A3B8A8, arg &word; pseudocode
		//  stack arg 0x3 before the indirect call).
		uint32_t listWord = ParamWord(settings, 0xBC);
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType && listWord)
		{
			int* pp[1] = { (int*)&listWord };
			listType->PerformOperation(3, pp);
		}
	}

	Node* const gfxBorders = hud ? hud->FindNode("GfxBorders") : nullptr;
	if (!thread || thread->HasCallStackRef())
		return;

	//  @701B5A: owned copy of the empty string (@5145F0 self-assign
	//  Clone of the literal at @0x9B3356) held as the last formatted
	//  element name; the following ReleaseMemory(0) (@4014B0) is a
	//  no-op. Freed at the epilogue (@4778D0) or before each rename.
	uint32_t prevName = HudPoolStrdup("");

	//  Native reuses the loop register as the second walk's start
	//  index: it is 0 in the prologue and set to 1 (@701C4F) after the
	//  BorderCorner walk, so the BorderLine walk starts at 1 whenever
	//  the first walk ran (and at 0 when params+0xC0 < 0 skipped it).
	int nextCursor = 0;
	if (gfxBorders)
	{
		settings->_86B4B0(0x4E);
		p[0x14C / sizeof(uint32_t)] = 0;
		if ((int)p[0xC0 / sizeof(uint32_t)] >= 0)
		{
			do
			{
				const int index = (int)p[0x14C / sizeof(uint32_t)];
				const uint32_t formatted = FormatName_485E20("BorderCorner_%i", index);
				HudReleaseString(prevName);
				prevName = formatted;
				Node* const found = gfxBorders->FindNode((const char*)(uintptr_t)prevName);
				if (!thread || thread->HasCallStackRef())
				{
					HudReleaseString(prevName);
					return;
				}
				if (found)
				{
					settings->_86B4B0(0x2A);
					ListPush(p[0xBC / sizeof(uint32_t)], (uint32_t)(uintptr_t)found);
				}
				settings->_86B4B0(0x4E);
				p[0x14C / sizeof(uint32_t)] += 1;
			} while ((int)p[0x14C / sizeof(uint32_t)] <= (int)p[0xC0 / sizeof(uint32_t)]);
			nextCursor = 1;
		}

		settings->_86B4B0(0x4E);
		p[0x14C / sizeof(uint32_t)] = nextCursor;
		if ((int)p[0xC4 / sizeof(uint32_t)] >= nextCursor)
		{
			do
			{
				const int index = (int)p[0x14C / sizeof(uint32_t)];
				const uint32_t formatted = FormatName_485E20("BorderLine_%i", index);
				HudReleaseString(prevName);
				prevName = formatted;
				Node* const found = gfxBorders->FindNode((const char*)(uintptr_t)prevName);
				if (!thread || thread->HasCallStackRef())
				{
					HudReleaseString(prevName);
					return;
				}
				if (found)
				{
					settings->_86B4B0(0x2A);
					ListPush(p[0xBC / sizeof(uint32_t)], (uint32_t)(uintptr_t)found);
				}
				settings->_86B4B0(0x4E);
				p[0x14C / sizeof(uint32_t)] += 1;
			} while ((int)p[0x14C / sizeof(uint32_t)] <= (int)p[0xC4 / sizeof(uint32_t)]);
		}

		//  @701D0F: clear params+0xC8, then push every GfxBorders
		//  child whose name is "NG_border".
		settings->_86B4B0(0x2D);
		ListClear(p[0xC8 / sizeof(uint32_t)]);
		for (Node* child = gfxBorders->m_FirstChild; child; child = child->m_NextSibling)
		{
			const char* const name = child->GetName();
			if (name && std::strcmp(name, "NG_border") == 0)
			{
				settings->_86B4B0(0x2D);
				ListPush(p[0xC8 / sizeof(uint32_t)], (uint32_t)(uintptr_t)child);
			}
		}
	}

	//  @701DA1: clear the four icon lists, then split the MissionIcons
	//  children by name into params+0xCC/+0xD0/+0xD4/+0xD8.
	settings->_86B4B0(0x2E);
	ListClear(p[0xCC / sizeof(uint32_t)]);
	settings->_86B4B0(0x2F);
	ListClear(p[0xD0 / sizeof(uint32_t)]);
	settings->_86B4B0(0x30);
	ListClear(p[0xD4 / sizeof(uint32_t)]);
	settings->_86B4B0(0x31);
	ListClear(p[0xD8 / sizeof(uint32_t)]);

	//  Native reads the result's child head before checking the thread
	//  ref (assumes MissionIcons exists); the port guards the null.
	Node* const missionIcons = hud ? hud->FindNode("MissionIcons") : nullptr;
	if (!thread || thread->HasCallStackRef())
	{
		HudReleaseString(prevName);
		return;
	}
	for (Node* child = missionIcons ? missionIcons->m_FirstChild : nullptr;
		child; child = child->m_NextSibling)
	{
		const char* const name = child->GetName();
		if (!name)
			continue;
		if (std::strcmp(name, "misicon") == 0)
		{
			settings->_86B4B0(0x2E);
			ListPush(p[0xCC / sizeof(uint32_t)], (uint32_t)(uintptr_t)child);
		}
		if (std::strcmp(name, "submisicon") == 0)
		{
			settings->_86B4B0(0x2F);
			ListPush(p[0xD0 / sizeof(uint32_t)], (uint32_t)(uintptr_t)child);
		}
		if (std::strcmp(name, "taxiicon") == 0)
		{
			settings->_86B4B0(0x30);
			ListPush(p[0xD4 / sizeof(uint32_t)], (uint32_t)(uintptr_t)child);
		}
		if (std::strcmp(name, "completeicon") == 0)
		{
			settings->_86B4B0(0x31);
			ListPush(p[0xD8 / sizeof(uint32_t)], (uint32_t)(uintptr_t)child);
		}
	}

	if (tailDone)
		*tailDone = 1;
	HudReleaseString(prevName);
}

//  Purpose: settings state for method 0x468 (@702010): runs the
//  0x468 params-init helper (@700B70) and pops the state message.
//  Native pushes the address of a stack flag as the helper's second
//  argument (@702016) and discards it.
static void State_702010(ScriptThread* thread, void*)
{
	int tailDone = 0;
	Helper_700B70(thread, &tailDone);
	if (thread)
		thread->DecreaseStateMessageCount();
}


//  Purpose: settings state helper for method 0x47A (@7020F0, wrapper
//  @7053E0): rebuilds the parent HUD node's s_TaxiZapOptions entry
//  list (parent property 0x7F, Global[47]) from the Cache
//  params+0x294 node's params+0x04 list (Global[65] clone). Each
//  list element node that polls property 10 == 1 on itself becomes
//  the selected entry in a first walk (journal 0x30 on settings per
//  emitted entry, icon from the settings params+0xD4 list with a
//  wrapping cursor, detail index from poll 2 on the element node
//  indexing the Cache params+0x264->params+0x2C node's property-0x11
//  list (Global[216]), script 0xD0 on the icon node with the
//  property-0x10 list element as argument, icon enabled under
//  Common); a second walk emits every remaining element with
//  spacing 1 on the first entry after the selected one. Falls back
//  to a single {0,0,0,0x29,0,0,0,1,1} entry when the built list is
//  empty, records Cache params+0x390 node's property 0x13 in
//  settings params+0xAC (journal 0x26), then runs the shared
//  0x474/0x472/0x473 tail (Helper_6FECE0/700510/6FB860 on
//  settings+0xF4 and polls 0x31/0x30 of the Cache+0x390 node),
//  disables the settings params+0xBC list element 8 under Common
//  (journal 0x2A first), triggers 0x465 on the parent, and sets
//  property 0x83/0xB5 to 0 on the parent. Head triggers 0x464 on
//  the parent and journals 0 on the Cache+0x294 node.
static void Helper_7020F0(ScriptThread* thread)
{
	Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
	if (!settings || !settings->m_Parameters)
		return;
	uint32_t* const p = settings->m_Parameters;
	Node* const parent = settings->GetParent();
	Node* const cache294Node = ParamNode(CacheScriptNode, 0x294);
	Node* const cache390Node = ParamNode(CacheScriptNode, 0x390);
	Node* const cache264_2CNode = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x2C);

	DataType* const entryListType = (DataType*)GlobalScriptsArray[47];
	DataType* const list216Type = (DataType*)GlobalScriptsArray[216];

	//  @87AE70 s_TaxiZapOptions local (stack Entry; @87AE10 release
	//  is a no-op in the port). Native @4C8A50/@8717D0 clone of the
	//  Cache+0x294 list local is aliased below (reads only).
	Entry entry = {};

	auto entryListCount = [&](const uint32_t listWord) -> int {
		int count = 0;
		if (entryListType && listWord)
		{
			uint32_t word = listWord;
			int* pp[2] = { &count, (int*)&word };
			entryListType->PerformOperation(5, pp);
		}
		return count;
	};
	auto elem216At = [&](const uint32_t listWord, const int index) -> uint32_t {
		if (!list216Type || !listWord || listWord < 0x1000000 || index < 0)
			return 0;
		const int stride = *(const int*)((const char*)list216Type + 0x24);
		if (stride <= 0)
			return 0;
		auto* list = reinterpret_cast<const std::vector<char>*>((uintptr_t)listWord);
		const size_t elemBytes = (size_t)stride * sizeof(uint32_t);
		if (((size_t)index + 1) * elemBytes > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * elemBytes);
	};
	auto pushEntry = [&]() {
		uint32_t listWord = 0;
		PollWord_869E80(parent, 0x7F, listWord);
		if (parent)
			parent->_86B4B0(0x7F);
		if (entryListType && listWord >= 0x1000000)
		{
			//  Manual insert (SetupGameStartMenu precedent): port
			//  ListType op9's Clone source convention does not
			//  reliably copy the multi-word Entry struct.
			auto* entries = reinterpret_cast<std::vector<char>*>((uintptr_t)listWord);
			const char* const entryBytes = reinterpret_cast<const char*>(&entry);
			entries->insert(entries->end(), entryBytes, entryBytes + sizeof(entry));
		}
	};

	if (parent)
		parent->TriggerGlobalScript(0x464, nullptr);
	if (!thread || thread->HasCallStackRef())
		return;

	if (cache294Node)
		cache294Node->_86B4B0(0);
	const uint32_t sourceList = ParamWord(cache294Node, 0x04);

	{
		uint32_t listWord = 0;
		PollWord_869E80(parent, 0x7F, listWord);
		if (parent)
			parent->_86B4B0(0x7F);
		if (entryListType && listWord)
		{
			int* pp[1] = { (int*)&listWord };
			entryListType->PerformOperation(3, pp);
		}
	}

	int selectedFlag = 0; // native local_18
	int selectedIndex = -1; // native local_14
	int d4Cursor = 0; // native local_10 (settings params+0xD4)

	settings->_86B4B0(0x4E);
	p[0x14C / sizeof(uint32_t)] = 0;
	if (ListCount(sourceList) - 1 >= 0)
	{
		do
		{
			const uint32_t elemWord = ListElem(sourceList, (int)p[0x14C / sizeof(uint32_t)]);
			Node* const elemNode = (Node*)(uintptr_t)elemWord;
			uint32_t poll10 = 0;
			PollWord_869E80(elemNode, 10, poll10);
			if (poll10 == 1)
			{
				entry.node = elemWord;
				settings->_86B4B0(0x30);
				entry.icon = ListElem(p[0xD4 / sizeof(uint32_t)], d4Cursor);

				uint32_t list11Word = 0;
				PollWord_869E80(cache264_2CNode, 0x11, list11Word);
				if (cache264_2CNode)
					cache264_2CNode->_86B4B0(0x11);
				uint32_t poll2 = 0;
				PollWord_869E80(elemNode, 2, poll2);
				const int detailIndex = (int)elem216At(list11Word, (int)poll2);

				uint32_t list10Word = 0;
				PollWord_869E80(cache264_2CNode, 0x10, list10Word);
				if (cache264_2CNode)
					cache264_2CNode->_86B4B0(0x10);
				uint32_t trigArg = ListElem(list10Word, detailIndex);
				Node* const iconNode = (Node*)(uintptr_t)entry.icon;
				if (iconNode)
					iconNode->TriggerGlobalScript(0xD0, &trigArg);
				if (!thread || thread->HasCallStackRef())
					return;

				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, entry.icon);
				ScriptThread::CurrentScriptNode = settings;
				if (!thread || thread->HasCallStackRef())
					return;

				d4Cursor += 1;
				settings->_86B4B0(0x30);
				if (d4Cursor > ListCount(p[0xD4 / sizeof(uint32_t)]) - 1)
					d4Cursor = 0;

				entry.showIcon = 1;
				uint32_t poll0 = 0;
				PollWord_869E80(elemNode, 0, poll0);
				if ((int)poll0 < 0)
				{
					entry.text = 0;
				}
				else
				{
					uint32_t poll0b = 0;
					PollWord_869E80(elemNode, 0, poll0b);
					entry.text = (int)poll0b;
				}
				entry.action = 1;
				entry.detail = 0;
				entry.detailIndex = 0;
				entry.spacing = 0;
				entry.active = 1;
				pushEntry();

				selectedFlag = 1;
				selectedIndex = (int)p[0x14C / sizeof(uint32_t)];
			}

			settings->_86B4B0(0x4E);
			p[0x14C / sizeof(uint32_t)] += 1;
		} while ((int)p[0x14C / sizeof(uint32_t)] <= ListCount(sourceList) - 1);
	}

	settings->_86B4B0(0x4E);
	p[0x14C / sizeof(uint32_t)] = 0;
	if (ListCount(sourceList) - 1 >= 0)
	{
		do
		{
			if ((int)p[0x14C / sizeof(uint32_t)] != selectedIndex)
			{
				const uint32_t elemWord = ListElem(sourceList, (int)p[0x14C / sizeof(uint32_t)]);
				Node* const elemNode = (Node*)(uintptr_t)elemWord;
				entry.node = elemWord;
				settings->_86B4B0(0x30);
				entry.icon = ListElem(p[0xD4 / sizeof(uint32_t)], d4Cursor);

				uint32_t list11Word = 0;
				PollWord_869E80(cache264_2CNode, 0x11, list11Word);
				if (cache264_2CNode)
					cache264_2CNode->_86B4B0(0x11);
				uint32_t poll2 = 0;
				PollWord_869E80(elemNode, 2, poll2);
				const int detailIndex = (int)elem216At(list11Word, (int)poll2);

				uint32_t list10Word = 0;
				PollWord_869E80(cache264_2CNode, 0x10, list10Word);
				if (cache264_2CNode)
					cache264_2CNode->_86B4B0(0x10);

				if (detailIndex < ListCount(list10Word) && detailIndex >= 0 && entry.icon != 0)
				{
					list10Word = 0;
					PollWord_869E80(cache264_2CNode, 0x10, list10Word);
					if (cache264_2CNode)
						cache264_2CNode->_86B4B0(0x10);
					uint32_t trigArg = ListElem(list10Word, detailIndex);
					Node* const iconNode = (Node*)(uintptr_t)entry.icon;
					if (iconNode)
						iconNode->TriggerGlobalScript(0xD0, &trigArg);
					if (!thread || thread->HasCallStackRef())
						return;

					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E110(thread, entry.icon);
					ScriptThread::CurrentScriptNode = settings;
					if (!thread || thread->HasCallStackRef())
						return;
				}

				d4Cursor += 1;
				settings->_86B4B0(0x30);
				if (d4Cursor > ListCount(p[0xD4 / sizeof(uint32_t)]) - 1)
					d4Cursor = 0;

				entry.showIcon = 1;
				uint32_t poll0 = 0;
				PollWord_869E80(elemNode, 0, poll0);
				if ((int)poll0 < 0)
				{
					entry.text = 0;
				}
				else
				{
					uint32_t poll0b = 0;
					PollWord_869E80(elemNode, 0, poll0b);
					entry.text = (int)poll0b;
				}
				entry.action = 1;
				entry.detail = 0;
				entry.detailIndex = 0;
				if (selectedFlag == 0)
				{
					entry.spacing = 0;
				}
				else
				{
					selectedFlag = 0;
					entry.spacing = 1;
				}
				entry.active = 1;
				pushEntry();
			}

			settings->_86B4B0(0x4E);
			p[0x14C / sizeof(uint32_t)] += 1;
		} while ((int)p[0x14C / sizeof(uint32_t)] <= ListCount(sourceList) - 1);
	}

	{
		uint32_t listWord = 0;
		PollWord_869E80(parent, 0x7F, listWord);
		if (parent)
			parent->_86B4B0(0x7F);
		if (entryListCount(listWord) < 1)
		{
			entry = { 0, 0, 0, 0x29, 0, 0, 0, 1, 1 };
			pushEntry();
		}
	}

	uint32_t poll13 = 0;
	PollWord_869E80(cache390Node, 0x13, poll13);
	settings->_86B4B0(0x26);
	p[0xAC / sizeof(uint32_t)] = poll13;

	Helper_6FECE0(thread);
	if (!thread || thread->HasCallStackRef())
		return;

	AddPropWord(parent, 0x83, 0);
	uint32_t poll31 = 0, poll30 = 0;
	PollWord_869E80(cache390Node, 0x31, poll31);
	const uint32_t paramF4 = p[0xF4 / sizeof(uint32_t)];
	PollWord_869E80(cache390Node, 0x30, poll30);
	uint32_t buf[4] = { poll31, paramF4, poll30, 0 };
	Helper_700510(thread, buf);
	if (!thread || thread->HasCallStackRef())
		return;

	const float argX = *(const float*)&p[0x144 / sizeof(uint32_t)];
	Helper_6FB860(thread, &argX);
	if (!thread || thread->HasCallStackRef())
		return;

	settings->_86B4B0(0x2A);
	{
		const uint32_t bcElem = ListElem(p[0xBC / sizeof(uint32_t)], 8);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, bcElem);
		ScriptThread::CurrentScriptNode = settings;
	}
	if (!thread || thread->HasCallStackRef())
		return;

	if (parent)
		parent->TriggerGlobalScript(0x465, nullptr);
	if (!thread || thread->HasCallStackRef())
		return;

	AddPropWord(parent, 0xB5, 0);
}

//  Purpose: settings state for method 0x47A (@7053E0): runs the
//  0x47A helper (@7020F0) and pops the state message.
static void State_7053E0(ScriptThread* thread, void*)
{
	Helper_7020F0(thread);
	if (thread)
		thread->DecreaseStateMessageCount();
}

//  Purpose: settings state helper for method 0x47B (@702A70, wrapper
//  @705400): rebuilds the parent HUD node's s_TaxiZapOptions entry
//  list (parent property 0x7F, Global[47]) from the Cache
//  params+0x25C node's params+0x1C list (Global[290] struct elements
//  with the node word at +0x10 and flag words at +0x14/+0x18;
//  journal 4 on the 0x25C node per re-read). Elements whose +0x10
//  node polls property 8 == 0, +0x18 == 1 and +0x14 != 1 emit
//  entries (icon from the settings params+0xCC list with a wrapping
//  cursor, enabled under Common); elements polling 8 == 1 and
//  0x1B == 0 with the same flags become candidates in a fresh
//  Global[65] list, which a selection pass (smallest property-2
//  poll first, initial best 200, skipping nodes already selected:
//  Global[65] op7 membership test) orders into a second list.
//  Winners emit entries (icon from params+0xD0, spacing 1 on the
//  first entry when the parent list was already non-empty), with a
//  {0,0,0,poll14,3,8,pollDE,0,1} fallback entry when the parent
//  list stays empty (polls 0x14 on the Cache+0x390 node and 0xDE
//  on the parent). Tail mirrors 0x47A: property 0x15 of the
//  Cache+0x390 node into params+0xAC (journal 0x26), the shared
//  0x474/0x472/0x473 tail (Helper_6FECE0/700510 with polls
//  0x31/0x30 of the Cache+0x390 node gated on parent property
//  0x45 == 2 / Helper_6FB860), enable of the params+0xBC list
//  element 8 under Common (journal 0x2A first), trigger 0x465 on
//  the parent, and property 0x83/0xB5 = 0 on the parent. Head
//  journals 0 on the Cache+0x294 node and triggers 0x464 on the
//  parent; the @8717D0 clone of the Cache+0x294 list is unused in
//  the native body (fresh 0x25C reads drive both walks).
static void Helper_702A70(ScriptThread* thread)
{
	Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
	if (!settings || !settings->m_Parameters)
		return;
	uint32_t* const p = settings->m_Parameters;
	Node* const parent = settings->GetParent();
	Node* const cache390Node = ParamNode(CacheScriptNode, 0x390);
	Node* const cache25CNode = ParamNode(CacheScriptNode, 0x25C);

	DataType* const entryListType = (DataType*)GlobalScriptsArray[47];
	DataType* const list65Type = (DataType*)GlobalScriptsArray[65];
	DataType* const list290Type = (DataType*)GlobalScriptsArray[290];

	Entry entry = {};
	uint32_t candidates = 0; // native local_20 (@4C8A50)
	uint32_t winners = 0; // native local_14 (@4C8A50)
	if (list65Type)
	{
		list65Type->ReturnNew(&candidates);
		list65Type->ReturnNew(&winners);
	}
	auto releaseLists = [&]() {
		if (list65Type)
		{
			list65Type->Delete((char*)&candidates);
			list65Type->Delete((char*)&winners);
		}
	};

	auto entryListCount = [&](const uint32_t listWord) -> int {
		int count = 0;
		if (entryListType && listWord)
		{
			uint32_t word = listWord;
			int* pp[2] = { &count, (int*)&word };
			entryListType->PerformOperation(5, pp);
		}
		return count;
	};
	auto pushEntry = [&]() {
		uint32_t listWord = 0;
		PollWord_869E80(parent, 0x7F, listWord);
		if (parent)
			parent->_86B4B0(0x7F);
		if (entryListType && listWord >= 0x1000000)
		{
			//  Manual insert (SetupGameStartMenu precedent): port
			//  ListType op9's Clone source convention does not
			//  reliably copy the multi-word Entry struct.
			auto* entries = reinterpret_cast<std::vector<char>*>((uintptr_t)listWord);
			const char* const entryBytes = reinterpret_cast<const char*>(&entry);
			entries->insert(entries->end(), entryBytes, entryBytes + sizeof(entry));
		}
	};
	auto word25C = [&]() -> uint32_t {
		if (cache25CNode)
			cache25CNode->_86B4B0(4);
		return ParamWord(cache25CNode, 0x1C);
	};
	auto count290 = [&](const uint32_t listWord) -> int {
		if (!list290Type || !listWord || listWord < 0x1000000)
			return 0;
		const int stride = *(const int*)((const char*)list290Type + 0x24);
		if (stride <= 0)
			return 0;
		auto* list = reinterpret_cast<const std::vector<char>*>((uintptr_t)listWord);
		return (int)(list->size() / ((size_t)stride * sizeof(uint32_t)));
	};
	auto elem290Field = [&](const uint32_t listWord, const int index, const unsigned byteOffset) -> uint32_t {
		if (!list290Type || !listWord || listWord < 0x1000000 || index < 0)
			return 0;
		const int stride = *(const int*)((const char*)list290Type + 0x24);
		if (stride <= 0 || byteOffset + sizeof(uint32_t) > (size_t)stride * sizeof(uint32_t))
			return 0;
		auto* list = reinterpret_cast<const std::vector<char>*>((uintptr_t)listWord);
		const size_t elemBytes = (size_t)stride * sizeof(uint32_t);
		if (((size_t)index + 1) * elemBytes > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * elemBytes + byteOffset);
	};

	if (Node* const cache294Node = ParamNode(CacheScriptNode, 0x294))
		cache294Node->_86B4B0(0);
	if (parent)
		parent->TriggerGlobalScript(0x464, nullptr);
	if (!thread || thread->HasCallStackRef())
	{
		releaseLists();
		return;
	}

	{
		uint32_t listWord = 0;
		PollWord_869E80(parent, 0x7F, listWord);
		if (parent)
			parent->_86B4B0(0x7F);
		if (entryListType && listWord)
		{
			int* pp[1] = { (int*)&listWord };
			entryListType->PerformOperation(3, pp);
		}
	}

	int idx290 = -1;
	int ccCursor = 0;
	uint32_t list290 = 0;
	if (idx290 < count290(word25C()) - 1)
	{
		do
		{
			idx290 += 1;
			list290 = word25C();
			const uint32_t field10 = elem290Field(list290, idx290, 0x10);
			if (field10 != 0)
			{
				list290 = word25C();
				Node* const field10Node = (Node*)(uintptr_t)field10;
				uint32_t poll8 = 0;
				PollWord_869E80(field10Node, 8, poll8);
				if (poll8 == 0)
				{
					list290 = word25C();
					const uint32_t field10Copy = elem290Field(list290, idx290, 0x10);
					list290 = word25C();
					if (elem290Field(list290, idx290, 0x18) == 1)
					{
						list290 = word25C();
						if (elem290Field(list290, idx290, 0x14) != 1)
						{
							entry.node = field10Copy;
							settings->_86B4B0(0x2E);
							entry.icon = ListElem(p[0xCC / sizeof(uint32_t)], ccCursor);

							ScriptThread::CurrentScriptNode = CommonScriptNode;
							Helper_62E110(thread, entry.icon);
							ScriptThread::CurrentScriptNode = settings;
							if (!thread || thread->HasCallStackRef())
							{
								releaseLists();
								return;
							}

							ccCursor += 1;
							settings->_86B4B0(0x2E);
							if (ccCursor > ListCount(p[0xCC / sizeof(uint32_t)]) - 1)
								ccCursor = 0;

							entry.showIcon = 1;
							uint32_t poll4 = 0;
							PollWord_869E80(field10Node, 4, poll4);
							entry.text = (int)poll4;
							entry.action = 2;
							entry.detail = 2;
							entry.detailIndex = 0;
							entry.spacing = 0;
							entry.active = 1;
							pushEntry();
						}
					}
				}
			}
			list290 = word25C();
		} while (idx290 < count290(list290) - 1);
	}

	if (list65Type)
	{
		int* pp[1] = { (int*)&candidates };
		list65Type->PerformOperation(3, pp);
	}

	int idx290b = -1;
	if (idx290b < count290(word25C()) - 1)
	{
		do
		{
			idx290b += 1;
			list290 = word25C();
			const uint32_t field10 = elem290Field(list290, idx290b, 0x10);
			if (field10 != 0)
			{
				list290 = word25C();
				Node* const field10Node = (Node*)(uintptr_t)field10;
				uint32_t poll8 = 0;
				PollWord_869E80(field10Node, 8, poll8);
				if (poll8 == 1)
				{
					list290 = word25C();
					uint32_t poll1B = 0;
					PollWord_869E80(field10Node, 0x1B, poll1B);
					if (poll1B == 0)
					{
						list290 = word25C();
						const uint32_t field10Copy = elem290Field(list290, idx290b, 0x10);
						list290 = word25C();
						if (elem290Field(list290, idx290b, 0x18) == 1)
						{
							list290 = word25C();
							if (elem290Field(list290, idx290b, 0x14) != 1 && list65Type)
							{
								uint32_t elemWord = field10Copy;
								uint32_t listWord = candidates;
								int* pp[2] = { (int*)(uintptr_t)elemWord, (int*)&listWord };
								list65Type->PerformOperation(9, pp);
							}
						}
					}
				}
			}
			list290 = word25C();
		} while (idx290b < count290(list290) - 1);
	}

	if (list65Type)
	{
		int* pp[1] = { (int*)&winners };
		list65Type->PerformOperation(3, pp);
	}

	int appended = 0;
	if (appended < ListCount(candidates))
	{
		do
		{
			bool found = false;
			uint32_t winnerWord = 0;
			int minValue = 200;
			settings->_86B4B0(0x4E);
			p[0x14C / sizeof(uint32_t)] = 0;
			if (ListCount(candidates) - 1 >= 0)
			{
				do
				{
					const uint32_t candWord = ListElem(candidates, (int)p[0x14C / sizeof(uint32_t)]);
					int foundIndex = -1;
					if (list65Type)
					{
						uint32_t elemWord = candWord;
						uint32_t listWord = winners;
						int* pp[3] = { &foundIndex, (int*)&elemWord, (int*)&listWord };
						list65Type->PerformOperation(7, pp);
					}
					Node* const candNode = (Node*)(uintptr_t)candWord;
					uint32_t poll2 = 0;
					PollWord_869E80(candNode, 2, poll2);
					if (foundIndex < 0 && (int)poll2 < minValue)
					{
						winnerWord = candWord;
						uint32_t poll2b = 0;
						PollWord_869E80(candNode, 2, poll2b);
						minValue = (int)poll2b;
						found = true;
					}
					settings->_86B4B0(0x4E);
					p[0x14C / sizeof(uint32_t)] += 1;
				} while ((int)p[0x14C / sizeof(uint32_t)] <= ListCount(candidates) - 1);
			}
			if (found && list65Type)
			{
				uint32_t elemWord = winnerWord;
				uint32_t listWord = winners;
				int* pp[2] = { (int*)(uintptr_t)elemWord, (int*)&listWord };
				list65Type->PerformOperation(9, pp);
				appended += 1;
			}
		} while (appended < ListCount(candidates));
	}

	int idx65 = -1;
	int d0Cursor = 0;
	uint32_t firstFlag = 0;
	{
		uint32_t listWord = 0;
		PollWord_869E80(parent, 0x7F, listWord);
		if (parent)
			parent->_86B4B0(0x7F);
		firstFlag = entryListCount(listWord) > 0 ? 1u : 0u;
	}
	if (idx65 < ListCount(winners) - 1)
	{
		do
		{
			idx65 += 1;
			entry.node = ListElem(winners, idx65);
			settings->_86B4B0(0x2F);
			entry.icon = ListElem(p[0xD0 / sizeof(uint32_t)], d0Cursor);

			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, entry.icon);
			ScriptThread::CurrentScriptNode = settings;
			if (!thread || thread->HasCallStackRef())
			{
				releaseLists();
				return;
			}

			d0Cursor += 1;
			settings->_86B4B0(0x2F);
			if (d0Cursor > ListCount(p[0xD0 / sizeof(uint32_t)]) - 1)
				d0Cursor = 0;

			entry.showIcon = 1;
			uint32_t poll4 = 0;
			PollWord_869E80((Node*)(uintptr_t)entry.node, 4, poll4);
			entry.text = (int)poll4;
			entry.action = 2;
			if (firstFlag == 0)
			{
				entry.spacing = 0;
			}
			else
			{
				entry.spacing = 1;
				firstFlag = 0;
			}
			entry.detail = 2;
			entry.detailIndex = 0;
			entry.active = 1;
			pushEntry();
		} while (idx65 < ListCount(winners) - 1);
	}

	{
		uint32_t listWord = 0;
		PollWord_869E80(parent, 0x7F, listWord);
		if (parent)
			parent->_86B4B0(0x7F);
		if (entryListCount(listWord) == 0)
		{
			entry = {};
			entry.active = 1;
			uint32_t poll14 = 0;
			PollWord_869E80(cache390Node, 0x14, poll14);
			entry.text = (int)poll14;
			entry.action = 3;
			entry.detail = 8;
			uint32_t pollDE = 0;
			PollWord_869E80(parent, 0xDE, pollDE);
			entry.detailIndex = (int)pollDE;
			pushEntry();
		}
	}

	uint32_t poll15 = 0;
	PollWord_869E80(cache390Node, 0x15, poll15);
	settings->_86B4B0(0x26);
	p[0xAC / sizeof(uint32_t)] = poll15;

	Helper_6FECE0(thread);
	if (!thread || thread->HasCallStackRef())
	{
		releaseLists();
		return;
	}

	AddPropWord(parent, 0x83, 0);
	uint32_t poll45 = 0;
	PollWord_869E80(parent, 0x45, poll45);
	uint32_t buf[4] = { 0, 0, 0, 0 };
	if (poll45 == 2)
	{
		uint32_t poll31 = 0;
		PollWord_869E80(cache390Node, 0x31, poll31);
		buf[0] = poll31;
		buf[1] = p[0x110 / sizeof(uint32_t)];
		buf[2] = 0;
		buf[3] = 1;
	}
	else
	{
		uint32_t poll31 = 0, poll30 = 0;
		PollWord_869E80(cache390Node, 0x31, poll31);
		buf[0] = poll31;
		buf[1] = p[0x110 / sizeof(uint32_t)];
		PollWord_869E80(cache390Node, 0x30, poll30);
		buf[2] = poll30;
		buf[3] = 0;
	}
	Helper_700510(thread, buf);
	if (!thread || thread->HasCallStackRef())
	{
		releaseLists();
		return;
	}

	const float argX = *(const float*)&p[0x144 / sizeof(uint32_t)];
	Helper_6FB860(thread, &argX);
	if (!thread || thread->HasCallStackRef())
	{
		releaseLists();
		return;
	}

	settings->_86B4B0(0x2A);
	{
		const uint32_t bcElem = ListElem(p[0xBC / sizeof(uint32_t)], 8);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, bcElem);
		ScriptThread::CurrentScriptNode = settings;
	}
	if (!thread || thread->HasCallStackRef())
	{
		releaseLists();
		return;
	}

	if (parent)
		parent->TriggerGlobalScript(0x465, nullptr);
	if (!thread || thread->HasCallStackRef())
	{
		releaseLists();
		return;
	}

	AddPropWord(parent, 0xB5, 0);
	releaseLists();
}

//  Purpose: settings state for method 0x47B (@705400): runs the
//  0x47B helper (@702A70) and pops the state message.
static void State_705400(ScriptThread* thread, void*)
{
	Helper_702A70(thread);
	if (thread)
		thread->DecreaseStateMessageCount();
}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_SettingsMenu", "Node", false, false);
		
		inst->AddMember(0xe59, nullptr, 0);
		inst->AddMember(0xe5a, nullptr, 0);
		inst->AddMember(0xe5b, nullptr, 0);
		inst->AddMember(0xe5c, nullptr, 0);
		inst->AddMember(0xe5d, nullptr, 0);
		inst->AddMember(0xe5e, nullptr, 0);
		inst->AddMember(0xe5f, nullptr, 0);
		inst->AddMember(0xc39, nullptr, 0);
		inst->AddMember(0xe60, nullptr, 0);
		inst->AddMember(0xc3b, nullptr, 0);
		inst->AddMember(0xe61, nullptr, 0);
		inst->AddMember(0xe62, nullptr, 0);
		inst->AddMember(0xe63, nullptr, 0);
		inst->AddMember(0xc30, nullptr, 0);
		inst->AddMember(0xc31, nullptr, 0);
		inst->AddMember(0xc32, nullptr, 0);
		inst->AddMember(0xc2c, nullptr, 0);
		inst->AddMember(0xc2d, nullptr, 0);
		inst->AddMember(0xe64, nullptr, 0);
		inst->AddMember(0xe65, nullptr, 0);
		inst->AddMember(0xe66, nullptr, 0);
		inst->AddMember(0xe67, nullptr, 0);
		inst->AddMember(0xe68, nullptr, 0);
		inst->AddMember(0xe69, nullptr, 0);
		inst->AddMember(0xe6a, nullptr, 0);
		inst->AddMember(0xe6b, nullptr, 0);
		inst->AddMember(0xe6c, nullptr, 0);
		inst->AddMember(0xe6d, nullptr, 0);
		inst->AddMember(0xe6e, nullptr, 0);
		inst->AddMember(0xe6f, nullptr, 0);
		inst->AddMember(0xe70, nullptr, 0);
		inst->AddMember(0xe71, nullptr, 0);
		inst->AddMember(0xe72, nullptr, 0);
		inst->AddMember(0xe73, nullptr, 0);
		inst->AddMember(0xe74, nullptr, 0);
		inst->AddMember(0xe75, nullptr, 0);
		inst->AddMember(0xe76, nullptr, 0);
		inst->AddMember(0xe77, (char*)"false", 0);
		inst->AddMember(0xe78, (char*)"28", 0);
		inst->AddMember(0xe79, nullptr, 0);
		inst->AddMember(0xe7a, nullptr, 0);
		inst->AddMember(0xc3c, nullptr, 0);
		inst->AddMember(0xe7b, nullptr, 0);
		inst->AddMember(0xe7c, (char*)"4", 0);
		inst->AddMember(0xe7d, (char*)"8", 0);
		inst->AddMember(0xe7e, nullptr, 0);
		inst->AddMember(0xe7f, nullptr, 0);
		inst->AddMember(0xe80, nullptr, 0);
		inst->AddMember(0xe81, nullptr, 0);
		inst->AddMember(0xe82, nullptr, 0);
		inst->AddMember(0xe83, (char*)"false", 0);
		inst->AddMember(0xe84, (char*)"-1", 0);
		inst->AddMember(0xe85, nullptr, 0);
		inst->AddMember(0xe86, (char*)"0", 0);
		inst->AddMember(0xe87, (char*)"0", 0);
		inst->AddMember(0xe88, (char*)"0", 0);
		inst->AddMember(0xe89, (char*)"0", 0);
		inst->AddMember(0xe8a, (char*)"0", 0);
		inst->AddMember(0xe8b, (char*)"0", 0);
		inst->AddMember(0xe8c, (char*)"0", 0);
		inst->AddMember(0xe8d, (char*)"0", 0);
		inst->AddMember(0xe8e, (char*)"0", 0);
		inst->AddMember(0xe8f, (char*)"0", 0);
		inst->AddMember(0xe90, (char*)"0", 0);
		inst->AddMember(0xe91, (char*)"0", 0);
		inst->AddMember(0xe92, (char*)"0", 0);
		inst->AddMember(0xe93, (char*)"0", 0);
		inst->AddMember(0xe94, (char*)"0", 0);
		inst->AddMember(0xe95, (char*)"0", 0);
		inst->AddMember(0xe96, (char*)"0", 0);
		inst->AddMember(0xe97, (char*)"0", 0);
		inst->AddMember(0xe98, (char*)"0", 0);
		inst->AddMember(0xe99, (char*)"0", 0);
		inst->AddMember(0xe9a, (char*)"0", 0);
		inst->AddMember(0xe9b, (char*)"0", 0);
		inst->AddMember(0xe9c, (char*)"0", 0);
		inst->AddMember(0xc4b, (char*)"114.000000", 0);
		inst->AddMember(0xc4d, (char*)"27.000000", 0);
		inst->AddMember(0x84d, nullptr, 0);
		inst->SetField60(&Park);
		//  Native census (@7054A0, thread @6FB770 for all): ids
		//  0x468-0x47B + 0x47F in ascending order (the ascending
		//  walk in _48A7E0 depends on it). All census states are
		//  ported, including 0x468's border/icon list-building tail
		//  (Helper_700B70).
		inst->AddMethod(0x468, &Park, &State_702010);
		inst->AddMethod(0x469, &Park, &State_6FE7A0);
		inst->AddMethod(0x46a, &Park, &State_6FE7C0);
		inst->AddMethod(0x46b, &Park, &State_6FE7E0);
		inst->AddMethod(0x46c, &Park, &State_6FE800);
		inst->AddMethod(0x46d, &Park, &State_6FE820);
		inst->AddMethod(0x46e, &Park, &State_6FE840);
		inst->AddMethod(0x46f, &Park, &State_702030);
		inst->AddMethod(0x470, &Park, &State_702050);
		inst->AddMethod(0x471, &Park, &State_702070);
		inst->AddMethod(0x472, &Park, &State_702090);
		inst->AddMethod(0x473, &Park, &State_6FC1B0);
		inst->AddMethod(0x474, &Park, &State_7020D0);
		inst->AddMethod(0x475, &Park, &State_6FE860);
		inst->AddMethod(0x476, &Park, &State_6FE880);
		inst->AddMethod(0x477, &Park, &State_6FE8C0);
		inst->AddMethod(0x478, &Park, &State_6FE900);
		inst->AddMethod(0x479, &Park, &State_6FC1E0);
		inst->AddMethod(0x47a, &Park, &State_7053E0);
		inst->AddMethod(0x47b, &Park, &State_705400);
		inst->AddMethod(0x47f, &Park, &SetupGameStartMenu);
		inst->AddLocal(&Park, nullptr);
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_SettingsMenu::Create();
