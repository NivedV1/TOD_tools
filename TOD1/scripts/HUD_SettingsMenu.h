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
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, id, &value);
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
				// Gameplay overlays share a separate parent from the realtime menu.
				Show(scene->FindNode("HUDAuxCtrl"), false);
				Show(hud->FindNode("OptionMenu"), false);
				Node* gfx = hud->FindNode("GfxFolder");
				if (gfx)
				{
					for (const char* name : {"HeaderLineTop", "HeaderBg", "HeaderLineBottom",
						"TopEdgeBg", "TopBlackBg", "BottomEdgeBg", "BottomBlackBg"})
						Show(gfx->FindNode(name), true);
					for (const char* name : {"Caption_Yellow", "Caption_Black"})
						Label(gfx->FindNode(name), slot, Property(strings, 0x36));
					Label(gfx->FindNode("Scroll_Tb"), slot, Property(strings, 0x30));
					Node* select = gfx->FindNode("Select_Tb");
					Node* enter = gfx->FindNode("Enter_KEY_Tb");
					Label(select, slot, Property(strings, 0x31));
					Label(enter, slot, 354);
					// @6FBB01 positions the PC key after the localized Select label.
					if (select && enter && EntityType::IsParentOf(tTextBox, select))
					{
						Vector4f pos, anchor;
						enter->GetPos(pos);
						select->GetPos(anchor);
						pos.x = anchor.x + static_cast<TextBox*>(select)->GetStringWidth() + 5.f;
						enter->SetPos(pos);
					}
					Show(gfx->FindNode("scroll_pc_spr"), true);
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
		Node* const common = CommonScriptNode;
		if (!common || !common->m_Parameters)
			return;
		uint32_t* const p = common->m_Parameters;
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;

		common->_86B4B0(0x4E);
		p[0x14C / sizeof(uint32_t)] = 0;
		common->_86B4B0(0x2D);

		if ((int)p[0x14C / sizeof(uint32_t)] > ListCount(p[0xC8 / sizeof(uint32_t)]) - 1)
			return;

		for (;;)
		{
			common->_86B4B0(0x2D);
			const uint32_t elem = ListElem(p[0xC8 / sizeof(uint32_t)], (int)p[0x14C / sizeof(uint32_t)]);
			ScriptThread::CurrentScriptNode = common;
			Helper_62E140(thread, elem);
			ScriptThread::CurrentScriptNode = settings;
			if (!thread || thread->HasCallStackRef())
				return;

			common->_86B4B0(0x4E);
			p[0x14C / sizeof(uint32_t)] += 1;
			common->_86B4B0(0x2D);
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

	//  Purpose: enable every node in the Common params+0xBC list
	//  (@6FD660, helper for settings state 0x469): journals
	//  0x4E/0x2A on Common around a params+0x14C cursor walk
	//  (bound = count-4, native sub $4), running the enable helper
	//  (@62E110) under CommonScriptNode per element. Tail sizes
	//  the settings node's params+0x18 sprite via
	//  GetSpriteSize/SetSpriteSize ({707, height, 1, 0}).
	static void Helper_6FD660(ScriptThread* thread)
	{
		Node* const common = CommonScriptNode;
		if (!common || !common->m_Parameters)
			return;
		uint32_t* const p = common->m_Parameters;
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;

		common->_86B4B0(0x4E);
		p[0x14C / sizeof(uint32_t)] = 0;
		common->_86B4B0(0x2A);

		if ((int)p[0x14C / sizeof(uint32_t)] <= ListCount(p[0xBC / sizeof(uint32_t)]) - 4)
		{
			for (;;)
			{
				common->_86B4B0(0x2A);
				const uint32_t elem = ListElem(p[0xBC / sizeof(uint32_t)], (int)p[0x14C / sizeof(uint32_t)]);
				ScriptThread::CurrentScriptNode = common;
				Helper_62E110(thread, elem);
				ScriptThread::CurrentScriptNode = settings;
				if (!thread || thread->HasCallStackRef())
					return;

				common->_86B4B0(0x4E);
				p[0x14C / sizeof(uint32_t)] += 1;
				common->_86B4B0(0x2A);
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
			//  Port fallback (documented deviation): the VM menu
			//  setup that writes params+0x18 is unported, so the
			//  native tail has no target and the wide, center-
			//  anchored menu background stays visible over the
			//  loaded mission. Look it up by name under the HUD
			//  and disable it directly for this teardown.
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
	//  Script->GetEntityPropertyValue(node, id, &out). Out is
	//  zeroed first (Character_ctrl PollWord_869E80 precedent).
	//  Used by the 0x46D/0x46F teardown helpers below.
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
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
		Node* const common = CommonScriptNode;
		if (!common || !common->m_Parameters)
			return;
		uint32_t* const p = common->m_Parameters;
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;

		common->_86B4B0(0x4E);
		p[0x14C / sizeof(uint32_t)] = 0;
		common->_86B4B0(0x2A);

		if ((int)p[0x14C / sizeof(uint32_t)] <= ListCount(p[0xBC / sizeof(uint32_t)]) - 1)
		{
			for (;;)
			{
				common->_86B4B0(0x2A);
				const uint32_t elem = ListElem(p[0xBC / sizeof(uint32_t)], (int)p[0x14C / sizeof(uint32_t)]);
				ScriptThread::CurrentScriptNode = common;
				Helper_62E140(thread, elem);
				ScriptThread::CurrentScriptNode = settings;
				if (!thread || thread->HasCallStackRef())
					return;

				common->_86B4B0(0x4E);
				p[0x14C / sizeof(uint32_t)] += 1;
				common->_86B4B0(0x2A);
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
	//  settings params+0x18 node to x=264 (@5422D0 get-pos /
	//  @8F3AA0 set-pos, preserving y/z).
	static void Helper_6FD8B0(ScriptThread* thread)
	{
		Node* const common = CommonScriptNode;
		if (!common || !common->m_Parameters)
			return;
		uint32_t* const p = common->m_Parameters;
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;

		common->_86B4B0(0x4E);
		p[0x14C / sizeof(uint32_t)] = 0;
		common->_86B4B0(0x2D);

		if ((int)p[0x14C / sizeof(uint32_t)] <= ListCount(p[0xC8 / sizeof(uint32_t)]) - 1)
		{
			for (;;)
			{
				common->_86B4B0(0x2D);
				const uint32_t elem = ListElem(p[0xC8 / sizeof(uint32_t)], (int)p[0x14C / sizeof(uint32_t)]);
				ScriptThread::CurrentScriptNode = common;
				Helper_62E110(thread, elem);
				ScriptThread::CurrentScriptNode = settings;
				if (!thread || thread->HasCallStackRef())
					return;

				common->_86B4B0(0x4E);
				p[0x14C / sizeof(uint32_t)] += 1;
				common->_86B4B0(0x2D);
				if ((int)p[0x14C / sizeof(uint32_t)] > ListCount(p[0xC8 / sizeof(uint32_t)]) - 1)
					break;
			}
		}

		Node* const bgNode = settings && settings->m_Parameters
			? ParamNode(settings, 0x18) : nullptr;
		if (bgNode)
		{
			Vector4f pos;
			bgNode->GetPos(pos);
			bgNode->SetPos(Vector4f(264.0f, pos.y, pos.z, 0.0f));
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
		Node* const common = CommonScriptNode;
		if (!common || !common->m_Parameters)
			return;
		uint32_t* const p = common->m_Parameters;
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;

		static const unsigned listOffsets[4] = { 0xCC, 0xD0, 0xD4, 0xD8 };
		static const unsigned journals[4] = { 0x2E, 0x2F, 0x30, 0x31 };
		for (int w = 0; w < 4; ++w)
		{
			common->_86B4B0(0x4E);
			p[0x14C / sizeof(uint32_t)] = 0;
			common->_86B4B0(journals[w]);

			if ((int)p[0x14C / sizeof(uint32_t)] <= ListCount(p[listOffsets[w] / sizeof(uint32_t)]) - 1)
			{
				for (;;)
				{
					common->_86B4B0(journals[w]);
					const uint32_t elem = ListElem(p[listOffsets[w] / sizeof(uint32_t)], (int)p[0x14C / sizeof(uint32_t)]);
					ScriptThread::CurrentScriptNode = common;
					Helper_62E140(thread, elem);
					ScriptThread::CurrentScriptNode = settings;
					if (!thread || thread->HasCallStackRef())
						return;

					common->_86B4B0(0x4E);
					p[0x14C / sizeof(uint32_t)] += 1;
					common->_86B4B0(journals[w]);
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
	//  four-word argument {w0,w1,w2,w3} drives three slot-index /
	//  enable-disable branches (property polls 0xD0/0x31 gate the
	//  first), property words 0xAF/0xB0/0xB1/0xB2 record the
	//  branch outcomes, and the tail repositions the node to
	//  string-width+1 three times.
	static void Helper_700510(ScriptThread* thread, const uint32_t* buf)
	{
		Node* const settings = thread ? thread->CurrentCallStackNode() : nullptr;
		if (!settings || !settings->m_Parameters || !buf)
			return;

		bool firstBranch = false;
		if (buf[0] != 0)
		{
			uint32_t pollD0 = 0, poll31 = 0;
			PollWord_869E80(settings, 0xD0, pollD0);
			PollWord_869E80(settings, 0x31, poll31);
			if (pollD0 != 1 || buf[0] != poll31)
			{
				SetSlotIndexOn(settings, (int)buf[0]);
				if (!EnableParamWord(thread, settings, 0x4C))
					return;
				if (!EnableParamWord(thread, settings, 0x58))
					return;
				firstBranch = true;
			}
		}
		if (!firstBranch)
		{
			SetSlotIndexOn(settings, 0);
			if (!DisableParamWord(thread, settings, 0x4C))
				return;
			if (!DisableParamWord(thread, settings, 0x58))
				return;
			AddPropWord(settings, 0xAF, 0);
		}
		AddPropWord(settings, 0xAF, 1);

		uint32_t branchWord = 0;
		if (buf[1] == 0)
		{
			SetSlotIndexOn(settings, 0);
			if (!DisableParamWord(thread, settings, 0x50))
				return;
			if (!DisableParamWord(thread, settings, 0x5C))
				return;
			branchWord = 0;
		}
		else
		{
			SetSlotIndexOn(settings, (int)buf[1]);
			if (!EnableParamWord(thread, settings, 0x50))
				return;
			if (!EnableParamWord(thread, settings, 0x5C))
				return;
			branchWord = 1;
		}
		AddPropWord(settings, 0xB0, branchWord);

		uint32_t pollD0b = 0;
		PollWord_869E80(settings, 0xD0, pollD0b);
		if (buf[2] == 0 || (pollD0b != 0 && buf[3] == 0))
		{
			SetSlotIndexOn(settings, 0);
			if (!DisableParamWord(thread, settings, 0x48))
				return;
			if (!DisableParamWord(thread, settings, 0x54))
				return;
			if (!DisableParamWord(thread, settings, 0x60))
				return;
			AddPropWord(settings, 0xB1, 0);
			branchWord = 0;
		}
		else
		{
			SetSlotIndexOn(settings, (int)buf[2]);
			if (!EnableParamWord(thread, settings, 0x48))
				return;
			if (buf[3] == 0)
			{
				if (!EnableParamWord(thread, settings, 0x54))
					return;
				if (!DisableParamWord(thread, settings, 0x60))
					return;
				AddPropWord(settings, 0xB1, 0);
				branchWord = 1;
			}
			else
			{
				if (!EnableParamWord(thread, settings, 0x60))
					return;
				if (!DisableParamWord(thread, settings, 0x54))
					return;
				AddPropWord(settings, 0xB1, 1);
				branchWord = 0;
			}
		}
		AddPropWord(settings, 0xB2, branchWord);

		if (settings && EntityType::IsParentOf(tTextBox, settings))
			for (int i = 0; i < 3; ++i)
				SetNodePosX(settings, (float)static_cast<TextBox*>(settings)->GetStringWidth() + 1.0f);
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
		//  walk in _48A7E0 depends on it). Still unported: 0x468
		//  (@700B70 params-init table), 0x476 (@6FC210), 0x47A
		//  (@7020F0), 0x47B (@702A70).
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
		inst->AddMethod(0x477, &Park, &State_6FE8C0);
		inst->AddMethod(0x478, &Park, &State_6FE900);
		inst->AddMethod(0x479, &Park, &State_6FC1E0);
		inst->AddMethod(0x47f, &Park, &SetupGameStartMenu);
		inst->AddLocal(&Park, nullptr);
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_SettingsMenu::Create();