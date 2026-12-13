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
	}

	//  Purpose: settings state for method 0x469 (@6FE7A0): runs the
	//  Common-list enable walk (@6FD660) and pops the state message.
	static void State_6FE7A0(ScriptThread* thread, void*)
	{
		Helper_6FD660(thread);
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
		inst->AddMethod(0x47f, &Park, &SetupGameStartMenu);
		inst->AddMethod(0x46c, &Park, &State_6FE800);
		inst->AddMethod(0x469, &Park, &State_6FE7A0);
		inst->AddLocal(&Park, nullptr);
		// Remaining non-startup handlers are still unported (0x468
		// @700B70 Common table, 0x46A/0x46B walks, 0x474 @6FECE0).
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_SettingsMenu::Create();