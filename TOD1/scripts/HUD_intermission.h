class HUD_intermission : public Scriptbaked
{
public:
	// Retain the base handler for setup calls while the page thread runs.
	static void Park(ScriptThread* thread)
	{
		// Dispatch queued menu states before parking the base handler.
		if (thread->HasCallStackRef())
		{
			const int gate = thread->PopFromStackAndSetCurrent(1);
			if (gate < 0)
				thread->PopFromCallstack();
			if (gate != 0)
				return;
		}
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
#ifdef PLATFORM_LINUX
		StartupLoadSettings(hud);
#endif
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
		// Selected row lettering is dark red on the highlight strip; the
		// remaining rows use black (native menu text colours).
		auto* list = (std::vector<char>*)(uintptr_t)hud->m_Parameters[0x240/4];
		if (!list)
			return;
		for (size_t i = 0; i + sizeof(Node*) <= list->size(); i += sizeof(Node*))
		{
			Node* item;
			std::memcpy(&item, list->data() + i, sizeof(item));
			if (Node::IsLiveRegisteredNode(item) && EntityType::IsParentOf(tTextBox, item))
				static_cast<TextBox*>(item)->SetTextColor(item == row
					? ColorRGB(0.8f, 0.14f, 0.f, 0.f) : ColorRGB(0.f, 0.f, 0.f, 0.f));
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

#ifdef PLATFORM_LINUX
#include "HUD_startup_pages.inc"
#endif

	// Purpose: native NavigateCore (@6CE3C0) confirm transition for the
	// +0x180 == 4 control word (@6CE735). The realtime input controller
	// (master_control_realtime_input_ctrl, ported) forwards menu control
	// presses as 0x3C2; the 0x3C2 state stores the word in +0x180 and
	// calls NavigateCore. This branch guards +0x2FC == 1, sends the
	// cursor click -19 to Cache254->0x3C, then runs @6CA2D0 when
	// +0x330/+0x29C is set, else Trig(0x4A0) when the +0x11C/+0x120 page
	// pair differs, else Trig(0x4A1). Tails journal 0x51 and copies
	// +0x180 to +0x184 (@6CECC1). Update bridges the keyboard Enter edge
	// to the same 0x3C2 {4} word the controller sends.
	static void NavigateConfirm(ScriptThread* thread)
	{
		Node* const hud = thread->CurrentCallStackNode();
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
#ifdef PLATFORM_LINUX
		// Port startup-page bridge (same pre-check the Enter edge used
		// before it was routed through 0x3C2).
		{
			auto* entries = (std::vector<char>*)(uintptr_t)p[0x23C / 4];
			using Entry = HUD_SettingsMenu::Entry;
			const unsigned focus = p[0x24C / 4];
			if (entries && p[0x258 / 4] && focus < entries->size() / sizeof(Entry))
			{
				Entry entry;
				std::memcpy(&entry, entries->data() + focus * sizeof(Entry), sizeof(entry));
				if (StartupOpen(hud, entry.action))
					return;
			}
		}
#endif
		auto tail = [&]() {
			hud->_86B4B0(0x51);
			p[0x184 / 4] = p[0x180 / 4];
		};
		if (p[0x1A0 / 4] != 0)
		{
			tail();
			return;
		}
		p[0x180 / 4] = 4;
		if (p[0x2FC / 4] != 1)
		{
			tail();
			return;
		}
		uint32_t buf[2] = { 0x5A, 0x3F800000 }; // {0x5A, 1.0f}
		Send869E60(Cache254Child(0x3C), -19, buf);
		if (thread->HasCallStackRef())
			return;
		if (p[0x330 / 4] == 1 || p[0x29C / 4] == 1)
		{
			ScriptThread::CurrentScriptNode = hud;
			Helper_6CA2D0(thread);
		}
		else if (p[0x414 / 4] == 1)
		{
			if (p[0x11C / 4] != p[0x120 / 4])
				Trig86A340(hud, 0x4A0, nullptr);
		}
		else if (p[0x2A4 / 4] == 0)
		{
			Trig86A340(hud, 0x4A1, nullptr);
		}
		if (thread->HasCallStackRef())
			return;
		tail();
	}

	// The up/down branches of command_navigate_menu (@6CE3C0) wrap
	// ZapMenuFocus at both ends and refresh the selection on a change.
	// Purpose: move the menu focus by one row (direction 0 = up,
	// 1 = down) with wraparound, journal 0x83 on a successful move,
	// and reposition the SelectionSpr strip via Focus. Called by the
	// 0x3C2 state handlers (Update-hack bridge and native @6D3190).
	static void NavigateCore(ScriptThread* thread, const int direction)
	{
		if (direction == 4)
		{
			NavigateConfirm(thread);
			return;
		}
		Node* hud = thread->CurrentCallStackNode();
		auto* params = hud->m_Parameters;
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
	}

	static void Navigate(ScriptThread* thread, void* args)
	{
		const int direction = args ? *static_cast<int*>(args) : -1;
		NavigateCore(thread, direction);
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

	// Run the startup branch of the menu thread (@6CECE0, call site @6CF37D).
	static void Update(ScriptThread* thread)
	{
		// Calls paired with the base handler must unwind this page frame
		// so Park can consume the request instead of spinning forever.
		if (thread->HasCallStackRef())
		{
			const int gate = thread->PopFromStackAndSetCurrent(1);
			if (gate < 0)
				thread->PopFromCallstack();
			if (gate != 0)
				return;
		}
		Node* hud = thread->CurrentCallStackNode();
		if (!hud || !hud->m_Parameters) return;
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
			// Native @6CECE0 case-0 one-shots, raised by Confirm (and by
			// the helpers' own arm phase): journal, clear, dispatch.
			if (params[0x2C0/4])
			{
				hud->_86B4B0(0xA0);
				params[0x2C0/4] = 0;
				Helper_6CA2D0(thread);
			}
			else if (params[0x2C4/4])
			{
				hud->_86B4B0(0xA1);
				params[0x2C4/4] = 0;
				Helper_6CD890(thread);
			}
			else if (params[0x2C8/4])
			{
				hud->_86B4B0(0xA2);
				params[0x2C8/4] = 0;
				Helper_6C5CE0(thread);
			}

			// Nested sends can resume this handler again before Platform clears
			// keyboard edges. Consume input once per rendered frame.
			static Node* inputHud = nullptr;
			static unsigned inputFrame = ~0u;
			if (inputHud != hud || inputFrame != (unsigned)Scene::TotalFrames)
			{
				inputHud = hud;
				inputFrame = (unsigned)Scene::TotalFrames;
				// PC arrow press edges until RealTimeInputCtrl populates the
				// ControlDict bindings. Keep navigation on the script command.
				const auto* keys = g_InputKeyboard->m_ButtonStates;
#ifdef PLATFORM_LINUX
				if (StartupInput(hud, keys))
				{
					thread->SetCurrentStackState(1);
					thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
					return;
				}
#endif
				if ((keys[0xC8] | keys[0xD0]) & 1)
				{
					int direction = (keys[0xD0] & 1) ? 1 : 0;
					hud->TriggerGlobalScript(0x3C2, &direction);
				}
				if (keys[0x1C] & 1) // DIK_RETURN confirm edge
				{
					// Same 0x3C2 control word the realtime input
					// controller forwards; NavigateCore handles 4.
					int confirm = 4;
					hud->TriggerGlobalScript(0x3C2, &confirm);
				}
			}
		}
		thread->SetCurrentStackState(1);
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}

	// ------------------------------------------------------------------
	// Remaining HUD_intermission handlers ported from the GOG image
	// (same VAs as retail; see MENU_DUMP_CHECKLIST.md). Native helpers
	// take (thread, ...) with CurrentScriptNode (DAT_00A3B75C) as the
	// HUD node and [node+0x18] as its parameters block.
	// ------------------------------------------------------------------

	// Purpose: read one parameters word (byte offset); zero when the
	// node or its parameters are missing (port guard).
	static uint32_t ParamWord(Node* node, unsigned byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	// Purpose: reinterpret a parameters word as a node pointer,
	// returning nullptr unless it is a live registered node.
	static Node* WordNode(uint32_t word)
	{
		if (word < 0x1000000 || (word & 3) != 0)
			return nullptr;
		Node* node = (Node*)(uintptr_t)word;
		return Node::IsLiveRegisteredNode(node) ? node : nullptr;
	}

	// Purpose: read one dword field of an inline menu record list.
	// DEVIATION (documented): the native lists store pointers to
	// records (record = *(base + elemSize*index*4)) and read fields
	// off the record; the port's lists store the records inline
	// (same model as the params+0x178 page list in Helper_6CA2D0),
	// so the field is read at data + index*stride + byteOffset.
	// Stride stays a caller argument because the native element size
	// lives in the list type global (+0x24 dwords), unresolved here.
	static uint32_t RecordWord(std::vector<char>* list, unsigned index, unsigned byteOffset, unsigned stride = 16)
	{
		if (!list || (index + 1) * stride > list->size())
			return 0;
		uint32_t word = 0;
		std::memcpy(&word, list->data() + index * stride + byteOffset, sizeof(word));
		return word;
	}

	// Purpose: write one dword field of an inline menu record list
	// (same inline-record model as RecordWord).
	static void SetRecordWord(std::vector<char>* list, unsigned index, unsigned byteOffset,
	                          uint32_t value, unsigned stride = 16)
	{
		if (!list || (index + 1) * stride > list->size())
			return;
		std::memcpy(list->data() + index * stride + byteOffset, &value, sizeof(value));
	}

	// Purpose: read element `index` of a node-pointer list word
	// (std::vector<void*> model used by the port for script lists).
	static uint32_t ListNodeWord(std::vector<char>* list, unsigned index)
	{
		return RecordWord(list, index, 0, sizeof(Node*));
	}

	// Purpose: reinterpret a float parameter word as its bit pattern
	// (native parameters store numbers and float fields in the same
	// dword slots).
	static uint32_t FloatWord(float f)
	{
		uint32_t word;
		std::memcpy(&word, &f, sizeof(word));
		return word;
	}

	// Purpose: generic native list count/element through a baked list
	// type's vtable (PerformOperation 5/10), the same idiom as
	// Trigger_Root_Menu. Global index 65 is list(entity), 50
	// list(string).
	static int ListCount(const int globalIndex, uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !listWord)
			return 0;
		int count = 0;
		int* pp[2] = { &count, (int*)&listWord };
		listType->PerformOperation(5, pp);
		return count;
	}
	static uint32_t ListElem(const int globalIndex, uint32_t listWord, int index)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !listWord)
			return 0;
		uint32_t out = 0;
		int idx = index;
		int* pp[3] = { (int*)&out, &idx, (int*)&listWord };
		listType->PerformOperation(10, pp);
		return out;
	}
	static int ListCount65(uint32_t listWord) { return ListCount(65, listWord); }
	static uint32_t ListElem65(uint32_t listWord, int index) { return ListElem(65, listWord, index); }
	static uint32_t ListElem50(uint32_t listWord, int index) { return ListElem(50, listWord, index); }

	// Purpose: poll one entity property word (@0x869E80 thunk):
	// Script->GetEntityPropertyValue(node, id, &out), out zeroed first.
	static void PollWord869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	// Purpose: poll one script-entity property (@0x86A6A0):
	// node->GetScriptEntityPropertyValue(id, &out), out zeroed first.
	static void PollSelf86A6A0(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && Node::IsLiveRegisteredNode(node))
			node->GetScriptEntityPropertyValue((int)propertyIndex, (uint8_t*)&out);
	}

	// Purpose: AddScriptProperty (@0x869EA0) storing one dword
	// property on the target node, with null guards.
	static void AddProp869EA0(Node* node, uint32_t propertyIndex, uint32_t value)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, &value);
	}

	// Purpose: direct script send (@0x869E60 thunk): forwards to the
	// target node's script _48A7E0(node, scriptId, args).
	static void Send869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	// Purpose: TriggerGlobalScript (@0x86A340) on a node.
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	// Purpose: CacheScriptNode parameters word / node-slot accessors
	// (native DAT_00A3B58C chains used throughout the helpers).
	static uint32_t CacheWord(unsigned byteOffset) { return ParamWord(CacheScriptNode, byteOffset); }
	static Node* Cache254Node() { return ParamNode(CacheScriptNode, 0x254); }
	static Node* Cache25CNode() { return ParamNode(CacheScriptNode, 0x25C); }
	static Node* Cache264Node() { return ParamNode(CacheScriptNode, 0x264); }
	static Node* Cache398Node() { return ParamNode(CacheScriptNode, 0x398); }
	static Node* Cache254Child(unsigned byteOffset) { return ParamNode(Cache254Node(), byteOffset); }

	// Purpose: native 0x62E140 disable-flag helper ((thread,
	// targetSlot); thread unused): node = CurrentScriptNode; bail
	// when target == node params[0x84], node params[0x88] != 0, or
	// target == 0; else target SetFlags((flags & 0xFFE) | 1).
	// Mirrors master_control_load_ctrl Helper_62E140.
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

	// Purpose: native 0x62E110 enable-flag helper (0x44F946 thunk
	// body at 0x62E115): unless CommonScriptNode params[0x88] is
	// set, clear the target node's Disable bit via
	// SetFlags(flags & 0xFFE). Mirrors master_control_load_ctrl.
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || ParamWord(CommonScriptNode, 0x88) != 0)
			return;
		Node* const target = targetSlot ? WordNode((uint32_t)*targetSlot) : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	// Purpose: disable the node word under CommonScriptNode (native
	// DAT_00A3B75C = DAT_00A3B590 around @6CA2D0/@6CD890/@6D5800
	// Helper_62E140 calls), restoring CurrentScriptNode afterwards.
	static void DisableWord(ScriptThread* thread, Node* hud, uint32_t word)
	{
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, (int*)&word);
		ScriptThread::CurrentScriptNode = hud;
	}

	// Purpose: enable the node word under CommonScriptNode (native
	// @62E110 call sites), restoring CurrentScriptNode afterwards.
	static void EnableWord(ScriptThread* thread, Node* hud, uint32_t word)
	{
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, (int*)&word);
		ScriptThread::CurrentScriptNode = hud;
	}

	// Purpose: dword field at byte offset `byteOffset` of element `index`
	// of a baked list, read in place from the port list storage
	// (ListType::ReadElementAddress). Native raw element read:
	// (*(uint32_t*)([[handle+4]+4] + stride*index*4 + byteOffset)).
	static uint32_t ListElemField(const int globalIndex, uint32_t listHandle, int index, unsigned byteOffset)
	{
		auto* const listType = static_cast<ListType*>(GlobalScriptsArray[globalIndex]);
		if (!listType || !listHandle)
			return 0;
		const char* const elem = static_cast<const char*>(listType->ReadElementAddress(listHandle, index));
		if (!elem)
			return 0;
		uint32_t word = 0;
		std::memcpy(&word, elem + byteOffset, sizeof(word));
		return word;
	}


	// Purpose: element `index` of a list(vector) (GlobalScriptsArray[380]
	// @0xA3BD94) as a position; components x/y/z at element +0/+4/+8.
	static Vector4f ListVec380(uint32_t listWord, int index)
	{
		Vector4f v(0.f, 0.f, 0.f, 0.f);
		auto* const listType = static_cast<ListType*>(GlobalScriptsArray[380]);
		if (!listType || !listWord)
			return v;
		const float* const e = static_cast<const float*>(listType->ReadElementAddress(listWord, index));
		if (e)
		{
			v.x = e[0];
			v.y = e[1];
			v.z = e[2];
		}
		return v;
	}

	// Purpose: set list[index] = value through a baked list type's
	// vtable (PerformOperation 0xB), the op11 neighbour of ListCount.
	static void ListSet(const int globalIndex, uint32_t listWord, int index, int value)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[globalIndex];
		if (!listType || !listWord)
			return;
		int handle = (int)listWord;
		int* pp[3] = { &index, &value, &handle };
		listType->PerformOperation(0xB, pp);
	}

	// Purpose: poll one script-entity property as a signed word
	// (@0x86A6A0 into an int slot; native callers test == 0 / < 0).
	static int PollSelfInt(Node* node, uint32_t propertyIndex)
	{
		uint32_t out = 0;
		PollSelf86A6A0(node, propertyIndex, out);
		return (int)out;
	}

	// Purpose: TriggerScript pair (@0x86A2B0 thunk): (a, b, buf) on a
	// node, with live-node guards (port-side).
	static void TrigScript86A2B0(Node* node, uint16_t a, uint16_t b, const uint8_t* buf)
	{
		if (node && Node::IsLiveRegisteredNode(node))
			node->TriggerScript(a, b, buf);
	}

	// Purpose: set one script-entity property (@0x86A6C0
	// CallPropertySetter) on a node, with live-node guards.
	static void SetProp86A6C0(Node* node, uint32_t propertyIndex, const void* value)
	{
		if (node && Node::IsLiveRegisteredNode(node) && value)
			node->CallPropertySetter((unsigned short)propertyIndex, value);
	}

	// Purpose: set a menu box's text color (@8FCFE0 SetTextColor) when the
	// word resolves to a live TextBox; a:b:c:d are the ColorRGB components.
	static void SetBoxTextColor(Node* node, float r, float g, float b, float a)
	{
		if (node && EntityType::IsParentOf(tTextBox, node))
			static_cast<TextBox*>(node)->SetTextColor(ColorRGB(r, g, b, a));
	}

	// Purpose: release a FormatIntName_485E20 owned string through the
	// @0x4014B0 ReleaseMemory wrapper (HUD_combo_root precedent).
	static void ReleaseFormatted_4014B0(uint32_t word)
	{
		if (word)
			delete[] (char*)(uintptr_t)word;
	}

	// Purpose: @6AF5E0: highlight/offset pass over the intermission entry
	// boxes, called at the tail of @6B6230 with the page node. It walks the
	// nine params+0x1E8 list(vector) records, positioning params+0x1D4 and
	// params+0x1D8 entries and setting their prop 0x28 alpha (1.0 when the
	// stride flag is set, else 0.5), then places the three params+0x1F0
	// records twice (plain and +2/+2) and sets the 1D4/1D8 alphas.
	static void Helper_6AF5E0(ScriptThread*, int* arg)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters || !arg)
			return;
		uint32_t* const p = hud->m_Parameters;
		const auto elem = [&](unsigned listOffset, int index) -> uint32_t {
			return ListElem65(p[listOffset / 4], index);
		};
		const auto journal = [&](uint32_t id) { hud->_86B4B0(id); };
		const auto setPos = [&](uint32_t nodeWord, const Vector4f& v) {
			if (Node* const node = WordNode(nodeWord))
				node->SetPos(v);
		};
		const auto setAlpha = [&](uint32_t nodeWord, float alpha) {
			SetProp86A6C0(WordNode(nodeWord), 0x28, &alpha);
		};

		uint32_t strideFlag = 0;
		{
			Node* const cache25C = Cache25CNode();
			if (cache25C)
				cache25C->_86B4B0(4);
			uint32_t index = 0;
			PollSelf86A6A0(WordNode((uint32_t)*arg), 0xB43, index);
			strideFlag = ListElemField(290, ParamWord(cache25C, 0x1C), (int)index, 0x18);
		}
		if (p[0xF4 / 4] == 1)
			strideFlag = 1;

		journal(0xF5);
		p[0x43C / 4] = 0;
		do
		{
			const int i = (int)p[0x43C / 4];
			journal(0x65);
			journal(0x6A);
			const Vector4f rec = ListVec380(p[0x1E8 / 4], i);
			setPos(elem(0x1D4, i), Vector4f(rec.x, rec.y, rec.z, 0.f));
			journal(0x66);
			journal(0x6A);
			journal(0x6A);
			const Vector4f rec2 = ListVec380(p[0x1E8 / 4], i);
			setPos(elem(0x1D8, i), Vector4f(rec2.x + 2.f, rec2.y + 2.f, 1.f, 0.f));
			journal(0x65);
			const float alpha = (strideFlag == 1) ? 1.f : 0.5f;
			setAlpha(elem(0x1D4, i), alpha);
			journal(0x66);
			setAlpha(elem(0x1D8, i), alpha);
			journal(0xF5);
			p[0x43C / 4] += 1;
		} while ((int)p[0x43C / 4] < 9);

		uint32_t propD = 0;
		PollWord869E80(WordNode((uint32_t)*arg), 0xD, propD);
		if ((int32_t)propD == 0x1D)
		{
			// @6AF96F: the tenth entry reuses record 3 of params+0x1E8.
			journal(0x65);
			journal(0x6A);
			const Vector4f rec = ListVec380(p[0x1E8 / 4], 3);
			setPos(elem(0x1D4, 0), Vector4f(rec.x, rec.y, rec.z, 0.f));
			journal(0x66);
			journal(0x6A);
			journal(0x6A);
			const Vector4f rec2 = ListVec380(p[0x1E8 / 4], 3);
			setPos(elem(0x1D8, 0), Vector4f(rec2.x + 2.f, rec2.y + 2.f, 1.f, 0.f));
		}

		// @6AFB0F: place the three params+0x1F0 records.
		for (int k = 0; k < 3; ++k)
		{
			journal(0x67);
			journal(0x6C);
			const Vector4f v = ListVec380(p[0x1F0 / 4], k);
			setPos(elem(0x1F0, k), Vector4f(v.x, v.y, v.z, 0.f));
		}
		for (int k = 0; k < 3; ++k)
		{
			journal(0x68);
			journal(0x6C);
			journal(0x6C);
			const Vector4f v = ListVec380(p[0x1F0 / 4], k);
			setPos(elem(0x1F0, k), Vector4f(v.x + 2.f, v.y + 2.f, 1.f, 0.f));
		}

		// @6AFFEF: alpha pass over the 1D4/1D8 entries (the journal sits
		// after each setter on the low path, before it on the high path).
		journal(0x67);
		if (strideFlag == 1)
		{
			setAlpha(elem(0x1D4, 0), 1.f);
			journal(0x67);
			setAlpha(elem(0x1D4, 1), 1.f);
			journal(0x67);
			setAlpha(elem(0x1D4, 2), 1.f);
			journal(0x68);
			setAlpha(elem(0x1D8, 0), 1.f);
			journal(0x68);
			setAlpha(elem(0x1D8, 1), 1.f);
			journal(0x68);
			setAlpha(elem(0x1D8, 2), 1.f);
			return;
		}
		setAlpha(elem(0x1D4, 0), 0.5f);
		journal(0x67);
		setAlpha(elem(0x1D4, 1), 0.5f);
		journal(0x67);
		setAlpha(elem(0x1D4, 2), 0.5f);
		journal(0x68);
		setAlpha(elem(0x1D8, 0), 0.5f);
		journal(0x68);
		setAlpha(elem(0x1D8, 1), 0.5f);
		journal(0x68);
		setAlpha(elem(0x1D8, 2), 0.5f);
	}


	// Purpose: @6B6230: layout/refresh pass for the open intermission
	// page. Polls the page node (*arg) properties, refreshes the three
	// column counts (params+0x1F8/0x1FC/0x200), styles the page captions
	// and toggles the per-column entry nodes through
	// Helper_62E110/Helper_62E140. Journals go to the HUD, while the
	// list/count journals go to the Cache node (native DAT_00A3B58C).
	static void Helper_6B6230(ScriptThread* thread, int* arg)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters || !arg)
			return;
		uint32_t* const p = hud->m_Parameters;
		Node* const pageNode = WordNode((uint32_t)*arg);
		Node* const settings = WordNode(p[0x80 / 4]);
		Node* const cache25C = Cache25CNode();

		// Element `index` of a params list of entity/node words.
		const auto elem = [&](unsigned listOffset, int index) -> uint32_t {
			return ListElem65(p[listOffset / 4], index);
		};
		// Journal on the Cache node (native DAT_00A3B58C receiver).
		const auto journalCache = [&](uint32_t id) {
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(id);
		};
		// Cache+0x25C params+0x1C list(s_mission_data) element field,
		// selected by the page node's prop 0xB43 (@6B6230/@6B6401).
		const auto pageField = [&](unsigned byteOffset) -> uint32_t {
			uint32_t index = 0;
			PollSelf86A6A0(pageNode, 0xB43, index);
			return ListElemField(290, ParamWord(cache25C, 0x1C), (int)index, byteOffset);
		};

		// @6B6230: journal 4 on Cache+0x25C, then the page index.
		if (cache25C)
			cache25C->_86B4B0(4);
		const int32_t fieldC = (int32_t)pageField(0xC);

		// @6B62B9..@6B6375: journal 0xF7 on the Cache node, poll the page
		// prop and index the Cache+0x45C list(entity); the element is
		// discarded (the native keeps only the poll side effect).
		for (const uint32_t prop : { 0xDu, 0x11u, 0x14u })
		{
			journalCache(0xF7);
			uint32_t value = 0;
			PollWord869E80(pageNode, prop, value);
			(void)ListElem65(CacheWord(0x45C), (int)value);
		}

		// @6B6388: column counts stored into the HUD parameters.
		uint32_t count = 0;
		PollWord869E80(pageNode, 0xE, count);
		hud->_86B4B0(0x6E);
		p[0x1F8 / 4] = count;
		PollWord869E80(pageNode, 0x12, count);
		hud->_86B4B0(0x6F);
		p[0x1FC / 4] = count;
		PollWord869E80(pageNode, 0x15, count);
		hud->_86B4B0(0x70);
		p[0x200 / 4] = count;

		// @6B6401: stride/highlight flag (element field +0x18; forced 1
		// when params+0xF4 is 1).
		if (cache25C)
			cache25C->_86B4B0(4);
		uint32_t strideFlag = pageField(0x18);
		if (p[0xF4 / 4] == 1)
			strideFlag = 1;

		// @6B6440: per-column entry pass for pages 0..4.
		uint32_t propD = 0;
		PollWord869E80(pageNode, 0xD, propD);
		if (propD != 0 && fieldC < 5)
		{
			uint32_t prop1 = 0;
			PollWord869E80(pageNode, 1, prop1);
			if (prop1 == 0)
			{
				uint32_t propD2 = 0;
				PollWord869E80(pageNode, 0xD, propD2);
				if ((int32_t)propD2 == 0x1D)
				{
					// @6B6630: locked page - enable entry 0, disable 1/2.
					hud->_86B4B0(0x65);
					EnableWord(thread, hud, elem(0x1D4, 0));
					if (thread->HasCallStackRef()) return;
					hud->_86B4B0(0x66);
					EnableWord(thread, hud, elem(0x1D8, 0));
					if (thread->HasCallStackRef()) return;
					hud->_86B4B0(0x65);
					DisableWord(thread, hud, elem(0x1D4, 1));
					if (thread->HasCallStackRef()) return;
					hud->_86B4B0(0x66);
					DisableWord(thread, hud, elem(0x1D8, 1));
					if (thread->HasCallStackRef()) return;
					hud->_86B4B0(0x65);
					DisableWord(thread, hud, elem(0x1D4, 2));
					if (thread->HasCallStackRef()) return;
					hud->_86B4B0(0x66);
					DisableWord(thread, hud, elem(0x1D8, 2));
					if (thread->HasCallStackRef()) return;
					hud->_86B4B0(0x65);
					uint32_t trig = p[0x1D0 / 4];
					Trig86A340(WordNode(elem(0x1D4, 0)), 0xD0, &trig);
					if (thread->HasCallStackRef()) return;
					hud->_86B4B0(0x66);
					trig = p[0x1D0 / 4];
					Trig86A340(WordNode(elem(0x1D8, 0)), 0xD0, &trig);
					if (thread->HasCallStackRef()) return;
				}
				else
				{
					// @6B6987: live page - wire every row of column 0.
					uint32_t cursor = 0;
					PollWord869E80(pageNode, 3, cursor);
					for (int i = 0; i <= (int32_t)p[0x1F8 / 4] - 1; ++i)
					{
						hud->_86B4B0(0x65);
						uint32_t list = CacheWord(0x57C);
						journalCache(0x13F);
						uint32_t trig = ListElem65(list, (int)cursor);
						Trig86A340(WordNode(elem(0x1D4, i * 3)), 0xD0, &trig);
						if (thread->HasCallStackRef()) return;
						hud->_86B4B0(0x66);
						list = CacheWord(0x57C);
						journalCache(0x13F);
						trig = ListElem65(list, (int)cursor);
						Trig86A340(WordNode(elem(0x1D8, i * 3)), 0xD0, &trig);
						if (thread->HasCallStackRef()) return;
						hud->_86B4B0(0x65);
						EnableWord(thread, hud, elem(0x1D4, i * 3));
						if (thread->HasCallStackRef()) return;
						hud->_86B4B0(0x66);
						EnableWord(thread, hud, elem(0x1D8, i * 3));
						if (thread->HasCallStackRef()) return;
					}
				}
				// @6B6B4C: shared tail of both prop-1 paths.
				hud->_86B4B0(0x71);
				ListSet(334, p[0x204 / 4], 0, 0);
				hud->_86B4B0(0x67);
				DisableWord(thread, hud, elem(0x1DC, 0));
				if (thread->HasCallStackRef()) return;
				hud->_86B4B0(0x68);
				DisableWord(thread, hud, elem(0x1E0, 0));
				if (thread->HasCallStackRef()) return;
			}
			else
			{
				// @6B772B: column 0 has a selection - wire the focused row.
				hud->_86B4B0(0x71);
				ListSet(334, p[0x204 / 4], 1, 1);
				const int idx86F = PollSelfInt(pageNode, 0x86F);
				(void)CacheWord(0x3BC);	// native reads it, value unused
				journalCache(0xCF);
				uint32_t list = CacheWord(0x56C);
				journalCache(0x13B);
				if (idx86F < ListCount65(list))
				{
					hud->_86B4B0(0x67);
					list = CacheWord(0x56C);
					journalCache(0x13B);
					uint32_t trig = ListElem65(list, idx86F);
					Trig86A340(WordNode(elem(0x1DC, 1)), 0xD0, &trig);
					if (thread->HasCallStackRef()) return;
					hud->_86B4B0(0x68);
					list = CacheWord(0x56C);
					journalCache(0x13B);
					trig = ListElem65(list, idx86F);
					Trig86A340(WordNode(elem(0x1E0, 1)), 0xD0, &trig);
					if (thread->HasCallStackRef()) return;
				}
				hud->_86B4B0(0x6F);
				p[0x1FC / 4] = 1;
				hud->_86B4B0(0x67);
				EnableWord(thread, hud, elem(0x1DC, 1));
				if (thread->HasCallStackRef()) return;
				hud->_86B4B0(0x68);
				EnableWord(thread, hud, elem(0x1E0, 1));
				if (thread->HasCallStackRef()) return;
				for (int k = 0; k < 3; ++k)
				{
					hud->_86B4B0(0x65);
					DisableWord(thread, hud, elem(0x1D4, k * 3 + 1));
					if (thread->HasCallStackRef()) return;
					hud->_86B4B0(0x66);
					DisableWord(thread, hud, elem(0x1D8, k * 3 + 1));
					if (thread->HasCallStackRef()) return;
				}
			}
		}

		// @6B6C04: the 0x19/0x1C caption boxes take the locked or live slot.
		uint32_t propD3 = 0;
		PollWord869E80(pageNode, 0xD, propD3);
		const int slotIndex = ((int32_t)propD3 == 0x1D) ? 0x9A : 0x111;
		const auto setBoxSlot = [&](uint32_t prop) {
			uint32_t node = 0;
			PollWord869E80(settings, prop, node);
			Node* const box = WordNode(node);
			if (box && EntityType::IsParentOf(tTextBox, box))
				static_cast<TextBox*>(box)->SetTextSlotIndex(slotIndex);
		};
		setBoxSlot(0x19);
		setBoxSlot(0x1C);

		// Place and enable one caption box: poll prop, SetPos, poll again,
		// enable under CommonScriptNode.
		const auto placeBox = [&](uint32_t prop, float x, float y) -> bool {
			uint32_t node = 0;
			PollWord869E80(settings, prop, node);
			if (Node* const box = WordNode(node))
				box->SetPos(Vector4f(x, y, 0.f, 0.f));
			PollWord869E80(settings, prop, node);
			EnableWord(thread, hud, node);
			return !thread->HasCallStackRef();
		};

		// Caption: text "{0,"%i"} from the page prop, setter 0x28 alpha
		// (0.5 or 1.0 by the stride flag), then enable the box.
		const auto columnCaption = [&](uint32_t boxProp, uint32_t valueProp, bool release4014) -> bool {
			uint32_t boxWord = 0;
			PollWord869E80(settings, boxProp, boxWord);
			uint32_t value = 0;
			PollWord869E80(pageNode, valueProp, value);
			uint32_t buf[2] = { 0, FormatIntName_485E20("%i", (int)value) };
			TrigScript86A2B0(WordNode(boxWord), 0x46, 0xD1, (const uint8_t*)buf);
			if (release4014)
				ReleaseFormatted_4014B0(buf[1]);
			else
				ReleaseFormatted_4778D0(buf[1]);
			if (thread->HasCallStackRef())
				return false;
			float alpha = (strideFlag == 0) ? 0.5f : 1.0f;
			uint32_t target = 0;
			PollWord869E80(settings, boxProp, target);
			SetProp86A6C0(WordNode(target), 0x28, &alpha);
			PollWord869E80(settings, boxProp, target);
			EnableWord(thread, hud, target);
			return true;
		};

		// @6B6CA9: 0x19/0x1C boxes are laid out only for page 5+.
		if (fieldC >= 5)
		{
			if (!placeBox(0x19, 562.f, 327.f)) return;
			if (!placeBox(0x1C, 565.f, 330.f)) return;
		}
		if (!columnCaption(0x16, 0xF, false) || thread->HasCallStackRef()) return;

		// @6B76CA: column 1 (0x1A/0x1D box and 0x17 caption).
		uint32_t prop1B = 0;
		PollWord869E80(pageNode, 0x1B, prop1B);
		if (prop1B == 0)
		{
			uint32_t prop11 = 0;
			PollWord869E80(pageNode, 0x11, prop11);
			if (prop11 != 0 && fieldC < 4)
			{
				uint32_t prop1 = 0;
				PollWord869E80(pageNode, 1, prop1);
				if (prop1 == 0)
				{
					hud->_86B4B0(0x71);
					ListSet(334, p[0x204 / 4], 1, 0);
					uint32_t cursor = 0;
					PollWord869E80(pageNode, 3, cursor);
					for (int i = 0; i <= (int32_t)p[0x1FC / 4] - 1; ++i)
					{
						hud->_86B4B0(0x65);
						uint32_t list = CacheWord(0x57C);
						journalCache(0x13F);
						uint32_t trig = ListElem65(list, (int)cursor);
						Trig86A340(WordNode(elem(0x1D4, i * 3 + 1)), 0xD0, &trig);
						if (thread->HasCallStackRef()) return;
						hud->_86B4B0(0x66);
						list = CacheWord(0x57C);
						journalCache(0x13F);
						trig = ListElem65(list, (int)cursor);
						Trig86A340(WordNode(elem(0x1D8, i * 3 + 1)), 0xD0, &trig);
						if (thread->HasCallStackRef()) return;
						hud->_86B4B0(0x65);
						EnableWord(thread, hud, elem(0x1D4, i * 3 + 1));
						if (thread->HasCallStackRef()) return;
						hud->_86B4B0(0x66);
						EnableWord(thread, hud, elem(0x1D8, i * 3 + 1));
						if (thread->HasCallStackRef()) return;
					}
					hud->_86B4B0(0x67);
					DisableWord(thread, hud, elem(0x1DC, 1));
					if (thread->HasCallStackRef()) return;
					hud->_86B4B0(0x68);
					DisableWord(thread, hud, elem(0x1E0, 1));
					if (thread->HasCallStackRef()) return;
				}
				else
				{
					hud->_86B4B0(0x71);
					ListSet(334, p[0x204 / 4], 1, 1);
					const int idx86F = PollSelfInt(pageNode, 0x86F);
					(void)CacheWord(0x3BC);	// native reads it, value unused
					journalCache(0xCF);
					uint32_t list = CacheWord(0x56C);
					journalCache(0x13B);
					if (idx86F < ListCount65(list))
					{
						hud->_86B4B0(0x67);
						list = CacheWord(0x56C);
						journalCache(0x13B);
						uint32_t trig = ListElem65(list, idx86F);
						Trig86A340(WordNode(elem(0x1DC, 1)), 0xD0, &trig);
						if (thread->HasCallStackRef()) return;
						hud->_86B4B0(0x68);
						list = CacheWord(0x56C);
						journalCache(0x13B);
						trig = ListElem65(list, idx86F);
						Trig86A340(WordNode(elem(0x1E0, 1)), 0xD0, &trig);
						if (thread->HasCallStackRef()) return;
					}
					hud->_86B4B0(0x6F);
					p[0x1FC / 4] = 1;
					hud->_86B4B0(0x67);
					EnableWord(thread, hud, elem(0x1DC, 1));
					if (thread->HasCallStackRef()) return;
					hud->_86B4B0(0x68);
					EnableWord(thread, hud, elem(0x1E0, 1));
					if (thread->HasCallStackRef()) return;
					for (int k = 0; k < 3; ++k)
					{
						hud->_86B4B0(0x65);
						DisableWord(thread, hud, elem(0x1D4, k * 3 + 1));
						if (thread->HasCallStackRef()) return;
						hud->_86B4B0(0x66);
						DisableWord(thread, hud, elem(0x1D8, k * 3 + 1));
						if (thread->HasCallStackRef()) return;
					}
				}
			}
			// @6B74A1/@6B74AC: box 0x1A/0x1D only for page index 4+.
			if (fieldC >= 4)
			{
				if (!placeBox(0x1A, 562.f, 388.f)) return;
				if (!placeBox(0x1D, 565.f, 391.f)) return;
			}
			if (!columnCaption(0x17, 0x13, true) || thread->HasCallStackRef()) return;
		}

		// @6B7C74: the page node is re-polled before column 2; a non-zero
		// prop 0x1B at either check skips the remaining layout.
		bool runColumn2 = false;
		PollWord869E80(pageNode, 0x1B, prop1B);
		if (prop1B == 0)
			runColumn2 = true;
		if (runColumn2)
		{
			// @6B7C92: column 2 (0x1B/0x1E box and 0x18 caption).
			uint32_t prop14 = 0;
			PollWord869E80(pageNode, 0x14, prop14);
			if (prop14 != 0 && fieldC < 3)
			{
				uint32_t prop1 = 0;
				PollWord869E80(pageNode, 1, prop1);
				if (prop1 == 0)
				{
					hud->_86B4B0(0x71);
					ListSet(334, p[0x204 / 4], 2, 0);
					uint32_t cursor = 0;
					PollWord869E80(pageNode, 3, cursor);
					for (int i = 0; i <= (int32_t)p[0x200 / 4] - 1; ++i)
					{
						hud->_86B4B0(0x65);
						uint32_t list = CacheWord(0x57C);
						journalCache(0x13F);
						uint32_t trig = ListElem65(list, (int)cursor);
						Trig86A340(WordNode(elem(0x1D4, i * 3 + 2)), 0xD0, &trig);
						if (thread->HasCallStackRef()) return;
						hud->_86B4B0(0x66);
						list = CacheWord(0x57C);
						journalCache(0x13F);
						trig = ListElem65(list, (int)cursor);
						Trig86A340(WordNode(elem(0x1D8, i * 3 + 2)), 0xD0, &trig);
						if (thread->HasCallStackRef()) return;
						hud->_86B4B0(0x65);
						EnableWord(thread, hud, elem(0x1D4, i * 3 + 2));
						if (thread->HasCallStackRef()) return;
						hud->_86B4B0(0x66);
						EnableWord(thread, hud, elem(0x1D8, i * 3 + 2));
						if (thread->HasCallStackRef()) return;
					}
					hud->_86B4B0(0x67);
					DisableWord(thread, hud, elem(0x1DC, 2));
					if (thread->HasCallStackRef()) return;
					hud->_86B4B0(0x68);
					DisableWord(thread, hud, elem(0x1E0, 2));
					if (thread->HasCallStackRef()) return;
				}
				else
				{
					hud->_86B4B0(0x71);
					ListSet(334, p[0x204 / 4], 2, 1);
					const int idx86F = PollSelfInt(pageNode, 0x86F);
					(void)CacheWord(0x3BC);	// native reads it, value unused
					journalCache(0xCF);
					uint32_t list = CacheWord(0x56C);
					journalCache(0x13B);
					if (idx86F < ListCount65(list))
					{
						hud->_86B4B0(0x67);
						list = CacheWord(0x56C);
						journalCache(0x13B);
						uint32_t trig = ListElem65(list, idx86F);
						Trig86A340(WordNode(elem(0x1DC, 2)), 0xD0, &trig);
						if (thread->HasCallStackRef()) return;
						hud->_86B4B0(0x68);
						list = CacheWord(0x56C);
						journalCache(0x13B);
						trig = ListElem65(list, idx86F);
						Trig86A340(WordNode(elem(0x1E0, 2)), 0xD0, &trig);
						if (thread->HasCallStackRef()) return;
					}
					hud->_86B4B0(0x70);
					p[0x200 / 4] = 1;
					hud->_86B4B0(0x67);
					EnableWord(thread, hud, elem(0x1DC, 2));
					if (thread->HasCallStackRef()) return;
					hud->_86B4B0(0x68);
					EnableWord(thread, hud, elem(0x1E0, 2));
					if (thread->HasCallStackRef()) return;
					for (int k = 0; k < 3; ++k)
					{
						hud->_86B4B0(0x65);
						DisableWord(thread, hud, elem(0x1D4, k * 3 + 2));
						if (thread->HasCallStackRef()) return;
						hud->_86B4B0(0x66);
						DisableWord(thread, hud, elem(0x1D8, k * 3 + 2));
						if (thread->HasCallStackRef()) return;
					}
				}
			}
			// @6B7C87/@6B7C92: box 0x1B/0x1E only for page index 3+.
			if (fieldC >= 3)
			{
				if (!placeBox(0x1B, 562.f, 445.f)) return;
				if (!placeBox(0x1E, 565.f, 448.f)) return;
			}
			if (!columnCaption(0x18, 0x16, true) || thread->HasCallStackRef()) return;
		}

		// @6B7EB2: common tail - restore the HUD node, run the record
		// pass, then enable params+0x1AC/0x1B0 and the settings 0x2A list
		// entries 9..11.
		ScriptThread::CurrentScriptNode = hud;
		int argValue = *arg;
		Helper_6AF5E0(thread, &argValue);
		if (thread->HasCallStackRef()) return;
		EnableWord(thread, hud, p[0x1AC / 4]);
		if (thread->HasCallStackRef()) return;
		EnableWord(thread, hud, p[0x1B0 / 4]);
		if (thread->HasCallStackRef()) return;
		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 0;
		do
		{
			uint32_t handle = 0;
			PollWord869E80(settings, 0x2A, handle);
			if (settings)
				settings->_86B4B0(0x2A);
			EnableWord(thread, hud, ListElem65(handle, (int)p[0x43C / 4] + 9));
			if (thread->HasCallStackRef()) return;
			hud->_86B4B0(0xF5);
			p[0x43C / 4] += 1;
		} while ((int32_t)p[0x43C / 4] < 3);
	}

	// Purpose: @6C5780: resolution-apply pass, called with (thread) when
	// params+0x360 == 1 (a resolution change is pending). Scans the
	// params+0xB4 list for the entry whose prop 6 == 0x14 (journal 0x1D
	// per entry, 0xF5 per step); when found journals 0x37, copies
	// params+0x120 to params+0x11C, journals 0x1D, adds prop 0x11 =
	// params+0x120 to that entry, then runs @6BAC70 with the HUD current.
	static void Helper_6C5780(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		if (p[0x360 / 4] != 1)
			return;
		int32_t found = -1;
		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 0;
		hud->_86B4B0(0x1D);
		while ((int32_t)p[0x43C / 4] <= ListCount65(p[0xB4 / 4]) - 1)
		{
			hud->_86B4B0(0x1D);
			Node* const elem = WordNode(ListElem65(p[0xB4 / 4], (int)p[0x43C / 4]));
			uint32_t prop6 = 0;
			PollWord869E80(elem, 6, prop6);
			if ((int32_t)prop6 == 0x14)
			{
				found = (int32_t)p[0x43C / 4];
				break;
			}
			hud->_86B4B0(0xF5);
			p[0x43C / 4] += 1;
			hud->_86B4B0(0x1D);
		}
		hud->_86B4B0(0x1D);
		if (found > -1 && found < ListCount65(p[0xB4 / 4]))
		{
			hud->_86B4B0(0x37);
			p[0x11C / 4] = p[0x120 / 4];
			hud->_86B4B0(0x1D);
			Node* const elem = WordNode(ListElem65(p[0xB4 / 4], found));
			AddProp869EA0(elem, 0x11, p[0x120 / 4]);
			ScriptThread::CurrentScriptNode = hud;
			Helper_6BAC70(thread, nullptr);
		}
	}

	// Purpose: @6C5FE0: the intermission page-body pass, the main
	// per-frame refresh of the page currently shown (extent 0x6C5FE0-
	// 0x6C7596; the second argument is unused). Two top-level modes:
	//  - list page (params+0x28C set and the params+0xB4 entry list
	//    non-empty): colours/sizes the params+0xB0 row boxes against the
	//    params+0xB4 entries, styles the params+0x70 selection sprite,
	//    runs the params+0x250==6 confirm arm/execute pair, reconciles
	//    the params+0xA0..0xAC arrow widgets, refreshes the body
	//    (@6C3A10), then positions the params+0x80 sub-list boxes
	//    (params+0xD4 picks the 0x2E/+2 vs 0x2F/-2 variant);
	//  - page list (no list page): styles the params+0x178 page records
	//    and, on menu type 7, fills the params+0x78 box; otherwise draws
	//    the params+0x240 entry boxes against params+0x23C entries and
	//    refreshes the body.
	// Journals go to the HUD node (native DAT_00A3B75C); params+0x43C is
	// the shared loop index. Every @62E110/@62E140 call runs with
	// CommonScriptNode current and bails out when the thread has a saved
	// callstack ref ([thread+0x3C]).
	static void Helper_6C5FE0(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		const auto journal = [&](uint32_t id) { hud->_86B4B0(id); };
		const auto elem65 = [&](unsigned listOffset, int index) -> uint32_t {
			return ListElem65(p[listOffset / 4], index);
		};
		const auto elemNode65 = [&](unsigned listOffset, int index) -> Node* {
			return WordNode(elem65(listOffset, index));
		};
		// params+0x178 page records (list(s_menuoption) @A3B7C4, stride model
		// of RecordWord; field +4 = the page's text node).
		const auto pageRecord = [&](unsigned index, unsigned field) -> uint32_t {
			return RecordWord((std::vector<char>*)(uintptr_t)p[0x178 / 4], index, field);
		};
		const auto pageRecordNode = [&](unsigned index) -> Node* {
			return WordNode(pageRecord(index, 4));
		};
		const auto setScale = [&](Node* box, unsigned offset) {
			if (box && EntityType::IsParentOf(tTextBox, box))
				static_cast<TextBox*>(box)->SetTextScale(reinterpret_cast<const float*>(&p[offset / 4]));
		};
		Node* const settings80 = WordNode(p[0x80 / 4]);
		Node* const selection = WordNode(p[0x70 / 4]);

		journal(0x1D);

		if (p[0x28C / 4] != 0 && ListCount65(p[0xB4 / 4]) >= 1)
		{
			// @6C6027: row loop over the params+0xB0 boxes.
			journal(0xF5);
			p[0x43C / 4] = 0;
			while ((int32_t)p[0x43C / 4] <= (int32_t)p[0xC8 / 4] - 1)
			{
				journal(0x1C);
				Node* const rowBox = elemNode65(0xB0, (int)p[0x43C / 4]);
				journal(0x1D);
				const int count = ListCount65(p[0xB4 / 4]);
				if ((int32_t)(p[0xD0 / 4] + p[0x43C / 4]) < count)
				{
					Node* const entry = elemNode65(0xB4, (int)(p[0xD0 / 4] + p[0x43C / 4]));
					uint32_t prop = 0;
					if ((int32_t)p[0x43C / 4] == (int32_t)p[0xCC / 4])
					{
						// Focused row: warm colour, offset the selection sprite.
						journal(0x1D);
						PollSelf86A6A0(entry, 0x7C9, prop);
						if (prop == 0)
						{
							PollWord869E80(entry, 4, prop);
							if (prop == 0)
								SetBoxTextColor(rowBox, 0.48f, 0.28f, 0.16f, 0.f);
							else
								SetBoxTextColor(rowBox, 0.8f, 0.14f, 0.f, 0.f);
						}
						else
							SetBoxTextColor(rowBox, 0.8f, 0.14f, 0.f, 0.f);
						Vector4f pos;
						if (rowBox)
							rowBox->GetPos(pos);
						if (selection)
							selection->SetPos(Vector4f(49.f, pos.y, 0.f, 0.f));
					}
					else if ((int32_t)p[0x43C / 4] < (int32_t)p[0xC4 / 4])
					{
						journal(0x1D);
						PollSelf86A6A0(entry, 0x7C9, prop);
						if (prop == 0)
						{
							PollWord869E80(entry, 4, prop);
							if (prop == 0)
								SetBoxTextColor(rowBox, 0.f, 0.f, 0.f, 0.f);
							else
								SetBoxTextColor(rowBox, 0.8f, 0.14f, 0.f, 0.f);
						}
						else
							SetBoxTextColor(rowBox, 0.48f, 0.28f, 0.16f, 0.f);
					}
				}

				// @6C63C8: common row tail (size/scale/caption).
				Vector4f rowSize;
				if (rowBox)
					static_cast<Sprite*>(rowBox)->GetSpriteSize(rowSize);
				if (rowBox)
					static_cast<Sprite*>(rowBox)->SetSpriteSize(Vector4f(600.f, rowSize.y, rowSize.z, 0.f));
				setScale(rowBox, 0x400);
				uint32_t handle = 0;
				PollWord869E80(settings80, 0x2A, handle);
				if (settings80)
					settings80->_86B4B0(0x2A);
				bool disabled = false;
				Node* const captionNode = WordNode(ListElem65(handle, 8));
				if (captionNode)
					captionNode->IsDisabled(&disabled);
				if (!disabled)
				{
					Vector4f boxSize;
					if (rowBox && EntityType::IsParentOf(tTextBox, rowBox))
						static_cast<TextBox*>(rowBox)->GetActualBoxSize(boxSize);
					if (!(boxSize.x > 252.f))
						setScale(rowBox, 0x400);
					else
						setScale(rowBox, 0x3F4);
				}
				else
					setScale(rowBox, 0x400);
				Vector4f innerSize;
				if (rowBox)
					static_cast<Sprite*>(rowBox)->GetSpriteSize(innerSize);
				Vector4f selSize;
				if (selection)
					static_cast<Sprite*>(selection)->GetSpriteSize(selSize);
				if (rowBox)
					static_cast<Sprite*>(rowBox)->SetSpriteSize(Vector4f(selSize.x + 10.f, innerSize.y, innerSize.z, 0.f));

				journal(0xF5);
				p[0x43C / 4] += 1;
			}

			// @6C674A: menu type 6 confirm arm/execute pair.
			if (p[0x250 / 4] == 6)
			{
				journal(0x1D);
				uint32_t word = 0;
				PollWord869E80(elemNode65(0xB4, (int)p[0xCC / 4]), 6, word);
				if (word == 0x14)
				{
					PollSelf86A6A0(settings80, 0xE74, word);
					EnableWord(thread, hud, word);
					if (thread->HasCallStackRef()) return;
					journal(0xAF);
					p[0x2FC / 4] = 1;
					journal(0xEB);
					p[0x414 / 4] = 1;
				}
				else if (p[0x414 / 4] == 1)
				{
					PollSelf86A6A0(settings80, 0xE74, word);
					DisableWord(thread, hud, word);
					if (thread->HasCallStackRef()) return;
					ScriptThread::CurrentScriptNode = hud;
					Helper_6C5780(thread, nullptr);
					if (thread->HasCallStackRef()) return;
					journal(0xC2);
					p[0x360 / 4] = 0;
					journal(0xAF);
					p[0x2FC / 4] = 0;
					journal(0xEB);
					p[0x414 / 4] = 0;
				}
			}

			// @6C68B4: page-arrow enable/disable against the scroll window.
			journal(0x1D);
			{
				const int count = ListCount65(p[0xB4 / 4]);
				bool bodyNext = false;
				if (count > (int32_t)p[0xC8 / 4])
				{
					EnableWord(thread, hud, p[0xA8 / 4]);
					if (thread->HasCallStackRef()) return;
					EnableWord(thread, hud, p[0xAC / 4]);
					if (thread->HasCallStackRef()) return;
					if ((int32_t)p[0xD0 / 4] < 1)
					{
						DisableWord(thread, hud, p[0xA0 / 4]);
						if (thread->HasCallStackRef()) return;
						DisableWord(thread, hud, p[0xA4 / 4]);
					}
					else
					{
						EnableWord(thread, hud, p[0xA0 / 4]);
						if (thread->HasCallStackRef()) return;
						EnableWord(thread, hud, p[0xA4 / 4]);
					}
					if (thread->HasCallStackRef()) return;
					journal(0x1D);
					bodyNext = (int32_t)p[0xD0 / 4] <= count - (int32_t)p[0xC8 / 4] - 1;
				}
				else
				{
					DisableWord(thread, hud, p[0xA0 / 4]);
					if (thread->HasCallStackRef()) return;
					DisableWord(thread, hud, p[0xA4 / 4]);
					if (thread->HasCallStackRef()) return;
				}
				if (!bodyNext)
				{
					DisableWord(thread, hud, p[0xA8 / 4]);
					if (thread->HasCallStackRef()) return;
					DisableWord(thread, hud, p[0xAC / 4]);
					if (thread->HasCallStackRef()) return;
				}
			}

			// @6C6AAA: body refresh, then the params+0x80 box pass.
			ScriptThread::CurrentScriptNode = hud;
			Helper_6C3A10(thread, nullptr);
			if (thread->HasCallStackRef()) return;
			if (p[0xD4 / 4] == 0 || p[0xD4 / 4] == 1)
			{
				const bool down = p[0xD4 / 4] == 1;
				const uint32_t propId = down ? 0x2F : 0x2E;
				const float baseX = down ? 56.f : 58.f;
				const float deltaY = down ? -2.f : 2.f;
				journal(0xF5);
				p[0x43C / 4] = 0;
				while ((int32_t)p[0x43C / 4] <= (int32_t)p[0xC8 / 4] - 1)
				{
					journal(0x1C);
					Node* const rowBox = elemNode65(0xB0, (int)p[0x43C / 4]);
					journal(0x1D);
					Node* const entry = elemNode65(0xB4, (int)(p[0xD0 / 4] + p[0x43C / 4]));
					bool active = p[0xF4 / 4] != 0;
					uint32_t prop = 0;
					if (!active)
					{
						PollSelf86A6A0(entry, 0x7C9, prop);
						active = prop != 0;
					}
					if (!active)
					{
						prop = 0;
						PollWord869E80(entry, 4, prop);
						active = prop != 0;
					}
					if (active)
					{
						uint32_t handle = 0;
						PollWord869E80(settings80, propId, handle);
						if (settings80)
							settings80->_86B4B0(propId);
						Vector4f pos;
						if (rowBox)
							rowBox->GetPos(pos);
						Node* const target = WordNode(ListElem65(handle, (int)p[0x43C / 4]));
						if (target)
							target->SetPos(Vector4f(baseX, pos.y + deltaY, 0.f, 0.f));
					}
					journal(0xF5);
					p[0x43C / 4] += 1;
				}
				return;
			}
			return;
		}

		// @6C6E88: page-list mode.
		if (p[0x330 / 4] != 0 || p[0x280 / 4] != 0 || p[0x284 / 4] != 0)
		{
			// @6C6EAD: style the params+0x178 page records.
			journal(0xF5);
			p[0x43C / 4] = 0;
			while ((int32_t)p[0x43C / 4] <= (int32_t)p[0x248 / 4] - 1)
			{
				if ((int32_t)p[0x43C / 4] == (int32_t)p[0x17C / 4])
				{
					journal(0x4E);
					SetBoxTextColor(pageRecordNode((unsigned)p[0x43C / 4]), 0.8f, 0.14f, 0.f, 0.f);
					journal(0x4E);
					Vector4f pos;
					if (Node* const rec = pageRecordNode((unsigned)p[0x43C / 4]))
						rec->GetPos(pos);
					if (selection)
						selection->SetPos(Vector4f(49.f, pos.y, 0.f, 0.f));
				}
				else
				{
					journal(0x4E);
					SetBoxTextColor(pageRecordNode((unsigned)p[0x43C / 4]), 0.f, 0.f, 0.f, 0.f);
				}
				journal(0xF5);
				p[0x43C / 4] += 1;
			}

			// @6C70AC: menu type 7 page box.
			Node* const cache25C = Cache25CNode();
			if (p[0x174 / 4] != 7) return;
			if (p[0x280 / 4] != 1) return;
			if (cache25C && ParamWord(cache25C, 0x88) != 0) return;
			Node* const menu78 = WordNode(p[0x78 / 4]);
			if (p[0x17C / 4] != 0)
			{
				journal(0x4E);
				SetBoxTextColor(pageRecordNode(0), 0.48f, 0.28f, 0.16f, 0.f);
				DisableWord(thread, hud, p[0x78 / 4]);
				return;
			}
			journal(0x4E);
			SetBoxTextColor(pageRecordNode(0), 0.48f, 0.28f, 0.16f, 0.f);
			const uint32_t cacheWord = CacheWord(0x2D4);
			TrigScript86A2B0(menu78, 0x48, 0xD3, (const uint8_t*)&cacheWord);
			if (thread->HasCallStackRef()) return;
			if (menu78)
			{
				menu78->SetPos(Vector4f(336.f, 184.f, 0.f, 0.f));
				static_cast<Sprite*>(menu78)->SetSpriteSize(Vector4f(400.f, 380.f, 1.f, 0.f));
				uint32_t text[2] = { 0, (uint32_t)(uintptr_t)"" };
				menu78->TriggerScript(0x46, 0xD1, (const uint8_t*)text);
			}
			if (thread->HasCallStackRef()) return;
			if (menu78 && EntityType::IsParentOf(tTextBox, menu78))
				static_cast<TextBox*>(menu78)->SetTextSlotIndex(0x8B);
			EnableWord(thread, hud, p[0x78 / 4]);
			return;
		}

		// @6C7000: entry-box pass over the params+0x240 list.
		if (!(p[0x294 / 4] == 0 || p[0x2A4 / 4] == 0) && p[0x29C / 4] != 0)
			return;
		journal(0xF5);
		p[0x43C / 4] = 0;
		while ((int32_t)p[0x43C / 4] <= (int32_t)p[0x244 / 4] - 1)
		{
			journal(0x80);
			Node* const row = elemNode65(0x240, (int)p[0x43C / 4]);
			journal(0x7F);
			const uint32_t active = ListElemField(47, p[0x23C / 4], (int)p[0x43C / 4], 0x20);
			if ((int32_t)p[0x43C / 4] == (int32_t)p[0x24C / 4])
			{
				if (active != 0)
					SetBoxTextColor(row, 0.8f, 0.14f, 0.f, 0.f);
				else
					SetBoxTextColor(row, 0.48f, 0.28f, 0.16f, 0.f);
				Vector4f pos;
				if (row)
					row->GetPos(pos);
				if (selection)
					selection->SetPos(Vector4f(49.f, pos.y, 0.f, 0.f));
			}
			else
			{
				if (active != 0)
					SetBoxTextColor(row, 0.48f, 0.28f, 0.16f, 0.f);
				else
					SetBoxTextColor(row, 0.f, 0.f, 0.f, 0.f);
			}
			journal(0xF5);
			p[0x43C / 4] += 1;
		}
		if (p[0x174 / 4] == 6) return;
		ScriptThread::CurrentScriptNode = hud;
		Helper_6C3A10(thread, nullptr);
	}

	// DEVIATION (documented stub, Lever_Root precedent): script-local
	// sub-helpers of HUD_intermission that are not yet ported. Each
	// is a no-op leaving the thread state untouched, so callers'
	// HasCallStackRef gates fall through; the surrounding journals,
	// parameter stores and sends in the ported helpers are preserved.
	// Purpose: @6C1BD0: page title/objective setup. It tears down the
	// entry list (@6B4B80), disables params+0x70 under Common, journals
	// 0x95 and sets params+0x294. When the page type is 2 (or the index
	// is negative) it runs the Objective1 block: find "Objective1" under
	// params+0x70, enable it, trigger (0x48,0xD3) on params+0x90 with
	// Cache+0x2E4, send (0x46,0xD1) {0,""}, size/position the
	// params+0x90 box at {87,184} and enable params+0x58. Otherwise it
	// rebuilds the page (@6B4CB0), enables params+0x58/0x78 and does the
	// same box setup from the polled text slot. Both paths then send
	// Trig(0x472/0x473) on params+0x98 and, when no callstack ref
	// remains, AddProp 0x26 + Trig(0x474) and disable the params+0x2A
	// list element 0x20 before clearing params+0x314.
	static void Helper_6C1BD0(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		Node* const n90 = WordNode(p[0x90 / 4]);
		Node* const n98 = WordNode(p[0x98 / 4]);
		Node* const finder = WordNode(p[0x70 / 4]);
		auto findNode = [&](const char* name) -> Node* {
			return (finder && name) ? finder->FindNode(name) : nullptr;
		};

		Helper_6B4B80(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		{
			uint32_t target = p[0x70 / 4];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, (int*)&target);
		}
		if (thread->HasCallStackRef())
			return;
		hud->_86B4B0(0x95);
		p[0x294 / 4] = 1;
		ScriptThread::CurrentScriptNode = hud;

		if (p[0x154 / 4] == 2 || (int32_t)p[0x150 / 4] < 0)
		{
			Helper_6B9960(thread, nullptr);
			if (thread->HasCallStackRef())
				return;
			Node* const objective1 = findNode("Objective1");
			if (objective1)
			{
				uint32_t target = (uint32_t)(uintptr_t)objective1;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, (int*)&target);
				if (thread->HasCallStackRef())
					return;
				uint32_t cacheWord = CacheWord(0x2E4);
				TrigScript86A2B0(n90, 0x48, 0xD3, (const uint8_t*)&cacheWord);
				if (thread->HasCallStackRef())
					return;
				uint32_t sendArgs[2] = { 0, (uint32_t)(uintptr_t)"" };
				TrigScript86A2B0(n90, 0x46, 0xD1, (const uint8_t*)sendArgs);
				if (thread->HasCallStackRef())
					return;
				if (n90 && EntityType::IsParentOf(tTextBox, n90))
					static_cast<TextBox*>(n90)->SetTextSlotIndex((int)p[0x3D0 / 4]);
				if (n90)
					n90->SetPos(Vector4f(87.f, 184.f, 0.f, 0.f)); // 0x42AE0000/0x43380000
				SetBoxTextColor(n90, 0.f, 0.f, 0.f, 0.f);
				uint32_t enable = p[0x58 / 4];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, (int*)&enable);
				if (thread->HasCallStackRef())
					return;
			}
			uint32_t a = 0, b = 0, c = 0;
			PollWord869E80(n98, 0x42, a);
			PollWord869E80(n98, 0x43, b);
			PollWord869E80(n98, 0x39, c);
			uint32_t trigArgs[4] = { a, b, c, p[0x2F8 / 4] };
			Trig86A340(n98, 0x472, trigArgs);
			if (thread->HasCallStackRef())
				return;
			uint32_t wordC4B = 0;
			PollSelf86A6A0(n98, 0xC4B, wordC4B);
			Trig86A340(n98, 0x473, &wordC4B);
		}
		else
		{
			Helper_6B4CB0(thread, nullptr);
			if (thread->HasCallStackRef())
				return;
			uint32_t target = p[0x58 / 4];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, (int*)&target);
			if (thread->HasCallStackRef())
				return;
			target = p[0x78 / 4];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, (int*)&target);
			if (thread->HasCallStackRef())
				return;
			uint32_t cacheWord = CacheWord(0x2E4);
			TrigScript86A2B0(n90, 0x48, 0xD3, (const uint8_t*)&cacheWord);
			if (thread->HasCallStackRef())
				return;
			if (n90)
				n90->SetPos(Vector4f(87.f, 184.f, 0.f, 0.f));
			if (n90)
				static_cast<Sprite*>(n90)->SetSpriteSize(Vector4f(400.f, 380.f, 1.f, 0.f));
			uint32_t sendArgs[2] = { 0, (uint32_t)(uintptr_t)"" };
			TrigScript86A2B0(n90, 0x46, 0xD1, (const uint8_t*)sendArgs);
			if (thread->HasCallStackRef())
				return;
			uint32_t slot = 0;
			if (p[0x154 / 4] == 1)
				PollWord869E80(n90, 3, slot);
			else
				PollWord869E80(n90, 4, slot);
			if (n90 && EntityType::IsParentOf(tTextBox, n90))
				static_cast<TextBox*>(n90)->SetTextSlotIndex((int)slot);
			uint32_t local18 = 0;
			PollWord869E80(n90, 0x1B, local18);
			uint32_t a = 0, b = 0;
			PollWord869E80(n98, 0x42, a);
			PollWord869E80(n98, 0x43, b);
			if (p[0x154 / 4] == 1 && local18 == 0)
			{
				uint32_t d = 0;
				PollWord869E80(n98, 0x4A, d);
				uint32_t trigArgs[4] = { a, b, d, p[0x2F8 / 4] };
				Trig86A340(n98, 0x472, trigArgs);
			}
			else
			{
				uint32_t trigArgs[4] = { a, b, 0, 0 };
				Trig86A340(n98, 0x472, trigArgs);
			}
			if (thread->HasCallStackRef())
				return;
			uint32_t wordC4B = 0;
			PollSelf86A6A0(n98, 0xC4B, wordC4B);
			Trig86A340(n98, 0x473, &wordC4B);
		}
		if (thread->HasCallStackRef())
			return;
		{
			uint32_t prop = 0;
			PollWord869E80(n98, 0x1D, prop);
			AddProp869EA0(n98, 0x26, prop);
			Trig86A340(n98, 0x474, nullptr);
			if (thread->HasCallStackRef())
				return;
			uint32_t listWord = 0;
			PollWord869E80(n98, 0x2A, listWord);
			n98->_86B4B0(0x2A);
			uint32_t target = ListElem65(listWord, 0x20);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, (int*)&target);
			if (!thread->HasCallStackRef())
			{
				n98->_86B4B0(0xB5);
				p[0x314 / 4] = 0;
			}
		}
	}
	// Purpose: @6B02A0: positions and fades the intermission entry boxes.
	// It walks the nine params+0x1EC list(vector) records, placing the
	// params+0x1D4 and params+0x1D8 node-list entries (plain and +2/+2
	// with z=1) and setting both lists' prop 0x28 alpha to 1.0. When poll
	// 0xD on the params+0x13C node is 0x1D it re-places entry 0 from record
	// 3. It then places the three params+0x1F4 records onto params+0x1DC
	// and params+0x1E0 the same way and fades those six nodes.
	static void Helper_6B02A0(ScriptThread*, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		const auto elem = [&](unsigned listOffset, int index) -> uint32_t {
			return ListElem65(p[listOffset / 4], index);
		};
		const auto journal = [&](uint32_t id) { hud->_86B4B0(id); };
		const auto setPos = [&](uint32_t nodeWord, const Vector4f& v) {
			if (Node* const node = WordNode(nodeWord))
				node->SetPos(v);
		};
		const auto setAlpha = [&](uint32_t nodeWord) {
			const float one = 1.f;
			SetProp86A6C0(WordNode(nodeWord), 0x28, &one);
		};

		journal(0xF5);
		p[0x43C / 4] = 0;
		do
		{
			const int i = (int)p[0x43C / 4];
			journal(0x65);
			journal(0x6B);
			const Vector4f rec = ListVec380(p[0x1EC / 4], i);
			setPos(elem(0x1D4, i), Vector4f(rec.x, rec.y, rec.z, 0.f));
			journal(0x66);
			journal(0x6B);
			journal(0x6B);
			const Vector4f rec2 = ListVec380(p[0x1EC / 4], i);
			setPos(elem(0x1D8, i), Vector4f(rec2.x + 2.f, rec2.y + 2.f, 1.f, 0.f));
			journal(0x65);
			setAlpha(elem(0x1D4, i));
			journal(0x66);
			setAlpha(elem(0x1D8, i));
			journal(0xF5);
			p[0x43C / 4] += 1;
		} while ((int)p[0x43C / 4] < 9);

		uint32_t propD = 0;
		PollWord869E80(WordNode(p[0x13C / 4]), 0xD, propD);
		if ((int32_t)propD == 0x1D)
		{
			journal(0x65);
			journal(0x6B);
			const Vector4f rec = ListVec380(p[0x1EC / 4], 3);
			setPos(elem(0x1D4, 0), Vector4f(rec.x, rec.y, rec.z, 0.f));
			journal(0x66);
			journal(0x6B);
			journal(0x6B);
			const Vector4f rec2 = ListVec380(p[0x1EC / 4], 3);
			setPos(elem(0x1D8, 0), Vector4f(rec2.x + 2.f, rec2.y + 2.f, 1.f, 0.f));
		}

		for (int k = 0; k < 3; ++k)
		{
			journal(0x67);
			journal(0x6D);
			const Vector4f v = ListVec380(p[0x1F4 / 4], k);
			setPos(elem(0x1DC, k), Vector4f(v.x, v.y, v.z, 0.f));
		}
		for (int k = 0; k < 3; ++k)
		{
			journal(0x68);
			journal(0x6D);
			journal(0x6D);
			const Vector4f v = ListVec380(p[0x1F4 / 4], k);
			setPos(elem(0x1E0, k), Vector4f(v.x + 2.f, v.y + 2.f, 1.f, 0.f));
		}

		journal(0x67);
		setAlpha(elem(0x1DC, 0));
		journal(0x67);
		setAlpha(elem(0x1DC, 1));
		journal(0x67);
		setAlpha(elem(0x1DC, 2));
		journal(0x68);
		setAlpha(elem(0x1E0, 0));
		journal(0x68);
		setAlpha(elem(0x1E0, 1));
		journal(0x68);
		setAlpha(elem(0x1E0, 2));
	}
	// Purpose: @6B1820: enables the intermission entry boxes. When
	// params+0x14C is set it enables the +0x48/+0x4C/+0x50/+0x44 nodes,
	// enables every params+0x194 record's +4/+0xC node, then for records
	// 8/4/0 either enables the polled +0x80 props or walks the record's
	// +0x24/+0x28 node lists. It finally disables +0x48/+0x4C/+0x50
	// when polls 0xD/0x11/0x14 are zero, enables +0x1AC/+0x1B0, and
	// always disables +0x54. Every step bails on a callstack ref.
	static void Helper_6B1820(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		auto* recs = (std::vector<char>*)(uintptr_t)p[0x194 / 4];
		auto rec = [&](unsigned index, unsigned offset) {
			return RecordWord(recs, index, offset);
		};
		auto enable = [&](uint32_t word) {
			EnableWord(thread, hud, word);
			return !thread->HasCallStackRef();
		};
		auto disable = [&](uint32_t word) {
			DisableWord(thread, hud, word);
			return !thread->HasCallStackRef();
		};
		auto journal = [&](uint32_t id) { hud->_86B4B0(id); };
		auto recordBlock = [&](unsigned index, unsigned latchOffset, uint32_t propA, uint32_t propB) {
			journal(0x55);
			if (rec(index, 0) == 1 || p[latchOffset / 4] == 1)
			{
				uint32_t value = 0;
				PollWord869E80(hud, propA, value);
				if (!enable(value))
					return false;
				PollWord869E80(hud, propB, value);
				if (!enable(value))
					return false;
			}
			else
			{
				journal(0xF5);
				p[0x43C / 4] = 0;
				journal(0x55);
				while ((int32_t)p[0x43C / 4] <= (int32_t)rec(index, 0x2C) - 1)
				{
					journal(0x55);
					if (!enable(ListElem65(rec(index, 0x24), (int)p[0x43C / 4])))
						return false;
					journal(0x55);
					if (!enable(ListElem65(rec(index, 0x28), (int)p[0x43C / 4])))
						return false;
					journal(0xF5);
					p[0x43C / 4] += 1;
					journal(0x55);
				}
			}
			return true;
		};

		if ((int32_t)p[0x14C / 4] > 0)
		{
			if (!enable(p[0x48 / 4])) return;
			if (!enable(p[0x4C / 4])) return;
			if (!enable(p[0x50 / 4])) return;
			if (!enable(p[0x44 / 4])) return;
			journal(0xF5);
			p[0x43C / 4] = 0;
			const int32_t commonCount = (int32_t)ParamWord(CommonScriptNode, 0x2AC);
			while ((int32_t)p[0x43C / 4] <= commonCount - 1)
			{
				journal(0x55);
				if (!enable(rec(p[0x43C / 4], 4))) return;
				journal(0x55);
				if (!enable(rec(p[0x43C / 4], 0xC))) return;
				journal(0xF5);
				p[0x43C / 4] += 1;
			}
			if (!recordBlock(8, 0x1C8, 0x1B, 0x1E)) return;
			if (!recordBlock(4, 0x1C4, 0x1A, 0x1D)) return;
			if (!recordBlock(0, 0x1C0, 0x19, 0x1C)) return;

			uint32_t value = 0;
			PollWord869E80(hud, 0xD, value);
			if (value == 0 && !disable(p[0x48 / 4])) return;
			PollWord869E80(hud, 0x11, value);
			if (value == 0 && !disable(p[0x4C / 4])) return;
			PollWord869E80(hud, 0x14, value);
			if (value == 0 && !disable(p[0x50 / 4])) return;
			if (!enable(p[0x1AC / 4])) return;
			if (!enable(p[0x1B0 / 4])) return;
		}
		DisableWord(thread, hud, p[0x54 / 4]);
	}
	// Purpose: @6C9B20: page-change dispatch keyed on params+0x250.
	// Modes 1/2 clear the active page latches and either run the special
	// 0x174==7 Objective1 restart or re-arm the page and trigger
	// 0x472/0x473. Modes 3/4 switch to the page list, modes 5/6/7 to the
	// menu list (re-running @6C75A0/@6B1260 and the autosave gate), and
	// modes 8..0xB clear the params+0xB0 text slots. All paths finish by
	// disabling the polled continuation node and refreshing the trig
	// pair on params+0x98.
	static void Helper_6C9B20(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		Node* const menu98 = WordNode(p[0x98 / 4]);
		Node* const menu78 = WordNode(p[0x78 / 4]);
		Node* const selection = WordNode(p[0x70 / 4]);
		const uint32_t mode = p[0x250 / 4];
		uint32_t continuation = 0;

		auto trigPair = [&]() {
			uint32_t a = 0, b = 0, c = 0;
			PollWord869E80(menu98, 0x31, a);
			PollWord869E80(menu98, 0x3F, b);
			PollWord869E80(menu98, 0x30, c);
			uint32_t args[4] = { a, b, c, 0 };
			Trig86A340(menu98, 0x472, args);
			if (thread->HasCallStackRef())
				return;
			uint32_t word = 0;
			PollSelf86A6A0(menu98, 0xC4B, word);
			Trig86A340(menu98, 0x473, &word);
		};
		auto disablePolled = [&](uint32_t property) {
			uint32_t word = 0;
			PollWord869E80(menu98, property, word);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, (int*)&word);
		};

		if (mode == 1 || mode == 2)
		{
			hud->_86B4B0(0x84);
			p[0x250 / 4] = 0;
			hud->_86B4B0(0x90);
			p[0x280 / 4] = 0;
			hud->_86B4B0(0x91);
			p[0x284 / 4] = 0;
			hud->_86B4B0(0x4F);
			p[0x17C / 4] = 0;
			ScriptThread::CurrentScriptNode = hud;
			Helper_6B1260(thread, nullptr);
			if (thread->HasCallStackRef())
				return;
			if (p[0x174 / 4] == 7)
			{
				if (p[0x2B4 / 4] == 1)
				{
					hud->_86B4B0(0x9D);
					p[0x2B4 / 4] = 0;
					hud->_86B4B0(0x95);
					p[0x294 / 4] = 1;
					ScriptThread::CurrentScriptNode = hud;
					Helper_6C1BD0(thread, nullptr);
					return;
				}
				hud->_86B4B0(0x89);
				p[0x264 / 4] = 1;
				return;
			}
			hud->_86B4B0(0x4F);
			p[0x17C / 4] = 0;
			hud->_86B4B0(0x85);
			p[0x254 / 4] = 1;
			trigPair();
			return;
		}
		if (mode == 3 || mode == 4)
		{
			hud->_86B4B0(0x84);
			p[0x250 / 4] = 2;
			hud->_86B4B0(0x93);
			p[0x28C / 4] = 0;
			hud->_86B4B0(0x23);
			p[0xCC / 4] = 0;
			ScriptThread::CurrentScriptNode = hud;
			Helper_6C75A0(thread, nullptr);
			if (thread->HasCallStackRef())
				return;
			ScriptThread::CurrentScriptNode = hud;
			Helper_6B1260(thread, nullptr);
			if (thread->HasCallStackRef())
				return;
			Trig86A340(menu98, 0x475, nullptr);
			if (thread->HasCallStackRef())
				return;
			ScriptThread::CurrentScriptNode = hud;
			Helper_6B9B00(thread, nullptr);
			if (thread->HasCallStackRef())
				return;
			AddProp869EA0(menu98, 0x26, 0x34);
			Trig86A340(menu98, 0x474, nullptr);
			if (thread->HasCallStackRef())
				return;
			if (menu78)
				SetBoxTextColor(menu78, 0.f, 0.f, 0.f, 0.f);
			continuation = 0x15;
		}
		else if (mode == 5 || mode == 6 || mode == 7)
		{
			hud->_86B4B0(0x84);
			p[0x250 / 4] = 1;
			hud->_86B4B0(0x93);
			p[0x28C / 4] = 0;
			hud->_86B4B0(0xEB);
			p[0x414 / 4] = 0;
			hud->_86B4B0(0xC2);
			p[0x360 / 4] = 0;
			hud->_86B4B0(0x23);
			p[0xCC / 4] = 0;
			hud->_86B4B0(0x4F);
			p[0x17C / 4] = 0;
			ScriptThread::CurrentScriptNode = hud;
			Helper_6C75A0(thread, nullptr);
			if (thread->HasCallStackRef())
				return;
			ScriptThread::CurrentScriptNode = hud;
			Helper_6B1260(thread, nullptr);
			if (thread->HasCallStackRef())
				return;
			uint32_t word = 0;
			PollSelf86A6A0(menu98, 0xE74, word);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, (int*)&word);
			if (thread->HasCallStackRef())
				return;
			uint32_t truth = 0;
			uint32_t sessionArgs[2] = { 0, (uint32_t)(uintptr_t)"session_no_autosave" };
			if (tBuiltin)
				tBuiltin->GetSessionVariableTruth((int*)sessionArgs);
			truth = sessionArgs[0];
			if (truth == 0 && p[0x2AC / 4] == 0)
			{
				hud->_86B4B0(0x91);
				p[0x284 / 4] = 0;
				hud->_86B4B0(0x96);
				p[0x298 / 4] = 1;
				hud->_86B4B0(0xE5);
				p[0x3EC / 4] = p[0x3E8 / 4];
				hud->_86B4B0(0xEE);
				p[0x420 / 4] = 1;
				uint32_t target = p[0x84 / 4];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, (int*)&target);
				if (thread->HasCallStackRef())
					return;
			}
			else
			{
				hud->_86B4B0(0x8E);
				p[0x278 / 4] = 1;
			}
			if (selection)
				static_cast<Sprite*>(selection)->SetSpriteSize(Vector4f(260.f, 26.f, 1.f, 0.f));
			continuation = 0x21;
		}
		else if (mode >= 8 && mode <= 0xB)
		{
			hud->_86B4B0(0x84);
			p[0x250 / 4] = 5;
			hud->_86B4B0(0x93);
			p[0x28C / 4] = 0;
			hud->_86B4B0(0xF5);
			p[0x43C / 4] = 0;
			hud->_86B4B0(0x1C);
			while ((int32_t)p[0x43C / 4] <= ListCount65(p[0xB0 / 4]) - 1)
			{
				hud->_86B4B0(0x1C);
				Node* const element = WordNode(ListElem65(p[0xB0 / 4], (int)p[0x43C / 4]));
				if (element && EntityType::IsParentOf(tTextBox, element))
					static_cast<TextBox*>(element)->SetTextSlotIndex(0);
				hud->_86B4B0(0xF5);
				p[0x43C / 4] += 1;
				hud->_86B4B0(0x1C);
			}
			uint32_t target = p[0x84 / 4];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, (int*)&target);
			if (thread->HasCallStackRef())
				return;
			hud->_86B4B0(0x8F);
			if (selection)
				static_cast<Sprite*>(selection)->SetSpriteSize(Vector4f(260.f, 26.f, 1.f, 0.f));
			p[0x27C / 4] = 1;
			hud->_86B4B0(0x3C);
			p[0x130 / 4] = 0xFFFFFFFF;
			return;
		}
		else
		{
			return;
		}

		disablePolled(continuation);
		if (!thread->HasCallStackRef())
			trigPair();
	}
	// Purpose: @6C58F0: refreshes the params+0xB4 page rows. For each
	// row (journal 0x1D) polls prop 6; unless it is 0x14, copies prop
	// 0x12 into prop 0x11 and, depending on prop 0x10, either installs
	// the row's prop-0x14 list text into the params+0xBC text box or
	// formats prop 0x11 as "%i" into the params+0x88 text box (journals
	// 0x1F/0x14 or 0x20 on the HUD). Then re-polls props 6/0x11 and runs
	// @6BA420 with them. Finally refreshes the list page (@6BAC70) and
	// clears params+0x2AC (journal 0x9B) when no callstack ref remains.
	static void Helper_6C58F0(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 0;
		hud->_86B4B0(0x1D);
		while ((int32_t)p[0x43C / 4] <= ListCount65(p[0xB4 / 4]) - 1)
		{
			hud->_86B4B0(0x1D);
			Node* const row = WordNode(ListElem65(p[0xB4 / 4], (int)p[0x43C / 4]));
			uint32_t prop6 = 0;
			PollWord869E80(row, 6, prop6);
			if (prop6 != 0x14)
			{
				uint32_t prop12 = 0;
				hud->_86B4B0(0x1D);
				hud->_86B4B0(0x1D);
				PollWord869E80(row, 0x12, prop12);
				AddProp869EA0(row, 0x11, prop12);
				hud->_86B4B0(0x1D);
				uint32_t prop10 = 0;
				PollWord869E80(row, 0x10, prop10);
				if (prop10 == 0)
				{
					hud->_86B4B0(0x1F);
					hud->_86B4B0(0x1D);
					uint32_t listWord = 0;
					PollWord869E80(row, 0x14, listWord);
					row->_86B4B0(0x14);
					hud->_86B4B0(0x1D);
					uint32_t index = 0;
					PollWord869E80(row, 0x11, index);
					const uint32_t text = ListElem65(listWord, (int)index);
					Node* const box = WordNode(ListElem65(p[0xBC / 4], (int)p[0x43C / 4]));
					if (box && EntityType::IsParentOf(tTextBox, box))
						static_cast<TextBox*>(box)->SetTextSlotIndex((int)text);
				}
				else
				{
					hud->_86B4B0(0x20);
					hud->_86B4B0(0x1D);
					uint32_t prop11 = 0;
					PollWord869E80(row, 0x11, prop11);
					const uint32_t formatted = FormatIntName_485E20("%i", (int)prop11);
					Node* const box88 = WordNode(p[0x88 / 4]);
					if (box88 && EntityType::IsParentOf(tTextBox, box88))
						static_cast<TextBox*>(box88)->SetText((const char*)(uintptr_t)formatted);
					ReleaseFormatted_4778D0(formatted);
				}
				hud->_86B4B0(0x1D);
				uint32_t word6 = 0;
				PollWord869E80(row, 6, word6);
				hud->_86B4B0(0x1D);
				uint32_t word11 = 0;
				PollWord869E80(row, 0x11, word11);
				int args[2] = { (int)word6, (int)word11 };
				ScriptThread::CurrentScriptNode = hud;
				Helper_6BA420(thread, args);
				if (thread->HasCallStackRef())
					return;
			}
			hud->_86B4B0(0xF5);
			p[0x43C / 4] += 1;
			hud->_86B4B0(0x1D);
		}
		ScriptThread::CurrentScriptNode = hud;
		Helper_6BAC70(thread, nullptr);
		if (!thread->HasCallStackRef())
		{
			hud->_86B4B0(0x9B);
			p[0x2AC / 4] = 0;
		}
	}
	static void Helper_6B2610(ScriptThread*, int*) {}
	// Purpose: @6C43E0: page-open setup. It runs the latch reset
	// (@6B0F80), sets the Cache+0x264 params+0x50 menu type to 2
	// (journal 0x12 on that node), clears/arms the HUD latches with
	// journals 0xB9/0xA8/0xA5/0xAB/0xAC/0x59/0xA9, stores the menu
	// type in params+0x174 and runs the page setup (@6BC580). When no
	// callstack ref results it disables params+0x64 under
	// CommonScriptNode (@62E140) and Trig(0x469) on params+0x80.
	static void Helper_6C43E0(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		Node* const cache264 = Cache264Node();
		Helper_6B0F80(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		if (cache264)
		{
			cache264->_86B4B0(0x12);
			if (cache264->m_Parameters)
				cache264->m_Parameters[0x50 / 4] = 2;
		}
		hud->_86B4B0(0xB9);
		p[0x32C / 4] = 0;
		hud->_86B4B0(0xA8);
		p[0x2E0 / 4] = 0;
		hud->_86B4B0(0xA5);
		p[0x2D4 / 4] = 1;
		hud->_86B4B0(0xAB);
		p[0x2EC / 4] = 1;
		hud->_86B4B0(0xAC);
		p[0x2F0 / 4] = 0;
		hud->_86B4B0(0x59);
		p[0x1A4 / 4] = 0;
		hud->_86B4B0(0xA9);
		p[0x2E4 / 4] = 1;
		hud->_86B4B0(0x4D);
		p[0x174 / 4] = ParamWord(cache264, 0x50);
		ScriptThread::CurrentScriptNode = hud;
		Helper_6BC580(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		uint32_t target = p[0x64 / 4];
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, (int*)&target);
		if (thread->HasCallStackRef())
			return;
		Trig86A340(WordNode(p[0x80 / 4]), 0x469, nullptr);
	}
	// Purpose: @6C0C50: page-open layout. After tearing down the entry
	// list and page records (@6B4B80/@6B1260) it selects the page set
	// from params+0x280/+0x284: either the 0x3CC/0x3C4 pages (records
	// 0..2 tagged 7/8/9) or the polled 0xC/0x35 pages (records 0..1
	// tagged 5/6). It positions params+0x19C from the params+0x31C
	// position list, sets params+0x248, sends prop 0x26 + Trig(0x474),
	// then Trig(0x472/0x473), disables params+0x20 and the params+0x2A
	// list element 0x20, and runs @6B9B00.
	static void Helper_6C0C50(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		auto* pages = (std::vector<char>*)(uintptr_t)p[0x178 / 4];
		auto* positions = (std::vector<char>*)(uintptr_t)p[0x31C / 4];
		Node* const menu19C = WordNode(p[0x19C / 4]);
		Node* const menu98 = WordNode(p[0x98 / 4]);
		Node* const cache3A8 = ParamNode(CacheScriptNode, 0x3A8);
		auto journal = [&](uint32_t id) { hud->_86B4B0(id); };
		auto textSlot = [&](int slot) {
			if (menu19C && EntityType::IsParentOf(tTextBox, menu19C))
				static_cast<TextBox*>(menu19C)->SetTextSlotIndex(slot);
		};
		auto setMenuY = [&](unsigned record) {
			if (!menu19C)
				return;
			Vector4f pos;
			menu19C->GetPos(pos);
			const uint32_t yBits = RecordWord(positions, record, 0);
			float y;
			std::memcpy(&y, &yBits, sizeof(y));
			menu19C->SetPos(Vector4f(pos.x, y, pos.z, 0.f));
		};

		Helper_6B4B80(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		ScriptThread::CurrentScriptNode = hud;
		Helper_6B1260(thread, nullptr);
		if (thread->HasCallStackRef())
			return;

		uint32_t menuArg = 0;
		if (p[0x280 / 4] == 0)
		{
			if (p[0x284 / 4] == 0)
				goto common_tail;
			journal(0x84);
			p[0x250 / 4] = 1;
			journal(0x4E);
			textSlot((int)p[0x3CC / 4]);
			journal(0x4E);
			journal(0x4E);
			journal(0xB7);
			setMenuY(0);
			journal(0x4E);
			SetRecordWord(pages, 0, 0xC, 7);
			journal(0x4E);
			textSlot((int)p[0x3C4 / 4]);
			journal(0x4E);
			journal(0x4E);
			journal(0xB7);
			setMenuY(1);
			journal(0x4E);
			SetRecordWord(pages, 1, 0xC, 8);
			journal(0x82);
			p[0x248 / 4] = 2;
			journal(0x4E);
			textSlot(0x156);
			journal(0x4E);
			journal(0x4E);
			journal(0xB7);
			setMenuY(2);
			journal(0x4E);
			SetRecordWord(pages, 2, 0xC, 9);
			journal(0x82);
			p[0x248 / 4] = 3;
			PollWord869E80(cache3A8, 0x25, menuArg);
		}
		else
		{
			journal(0x84);
			p[0x250 / 4] = 2;
			journal(0x4E);
			PollWord869E80(cache3A8, 0xC, menuArg);
			textSlot((int)menuArg);
			journal(0x4E);
			journal(0x4E);
			journal(0xB7);
			setMenuY(0);
			journal(0x4E);
			SetRecordWord(pages, 0, 0xC, 5);
			journal(0x4E);
			PollWord869E80(cache3A8, 0x35, menuArg);
			textSlot((int)menuArg);
			journal(0x4E);
			journal(0x4E);
			journal(0xB7);
			setMenuY(1);
			journal(0x4E);
			SetRecordWord(pages, 1, 0xC, 6);
			journal(0x82);
			p[0x248 / 4] = 2;
			menuArg = 0x34;
		}
		AddProp869EA0(menu98, 0x26, menuArg);
		Trig86A340(menu98, 0x474, nullptr);
		if (thread->HasCallStackRef())
			return;

	common_tail:
		{
			uint32_t a = 0, b = 0, c = 0;
			PollWord869E80(cache3A8, 0x31, a);
			PollWord869E80(cache3A8, 0x3F, b);
			PollWord869E80(cache3A8, 0x30, c);
			uint32_t args[4] = { a, b, c, 0 };
			Trig86A340(menu98, 0x472, args);
		}
		if (thread->HasCallStackRef())
			return;
		uint32_t wordC4B = 0;
		PollSelf86A6A0(menu98, 0xC4B, wordC4B);
		Trig86A340(menu98, 0x473, &wordC4B);
		if (thread->HasCallStackRef())
			return;
		uint32_t target = 0;
		PollWord869E80(menu98, 0x20, target);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, (int*)&target);
		if (thread->HasCallStackRef())
			return;
		uint32_t listWord = 0;
		PollWord869E80(menu98, 0x2A, listWord);
		menu98->_86B4B0(0x2A);
		target = ListElem65(listWord, 0x20);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E110(thread, (int*)&target);
		if (thread->HasCallStackRef())
			return;
		ScriptThread::CurrentScriptNode = hud;
		Helper_6B9B00(thread, nullptr);
	}
	// Purpose: @6C4530: focused-row layout for the intermission menu.
	// It picks the entry at params+0xB4[params+0xCC+params+0xD0] and
	// polls prop 0x10. For a text entry it prints prop 0x11 into the
	// params+0xC0 box and, when the text is non-empty, styles and
	// positions the params+0x90..0x9C arrows around it. For a slot
	// entry it resolves the text slot from the params+0x194 record and
	// styles the params+0xBC box when the slot is non-zero, otherwise
	// disabling the arrows. It finally clears the colour of every
	// non-focused box in the active list.
	static void Helper_6C4530(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		auto journal = [&](uint32_t id) { hud->_86B4B0(id); };
		auto elemNode = [&](unsigned listOffset, int index) {
			return WordNode(ListElem65(p[listOffset / 4], index));
		};
		Node* const row = elemNode(0xB4, (int)p[0xCC / 4] + (int)p[0xD0 / 4]);
		Node* const textBox = elemNode(0xC0, (int)p[0xCC / 4]);
		Node* const slotBox = elemNode(0xBC, (int)p[0xCC / 4]);
		Node* const n90 = WordNode(p[0x90 / 4]);
		Node* const n94 = WordNode(p[0x94 / 4]);
		Node* const n98 = WordNode(p[0x98 / 4]);
		Node* const n9C = WordNode(p[0x9C / 4]);

		auto disableArrows = [&]() -> bool {
			DisableWord(thread, hud, p[0x90 / 4]);
			if (thread->HasCallStackRef()) return false;
			DisableWord(thread, hud, p[0x94 / 4]);
			if (thread->HasCallStackRef()) return false;
			DisableWord(thread, hud, p[0x98 / 4]);
			if (thread->HasCallStackRef()) return false;
			DisableWord(thread, hud, p[0x9C / 4]);
			return !thread->HasCallStackRef();
		};
		auto toggleArrows = [&](uint32_t prop11) -> bool {
			if ((int32_t)prop11 > 0)
			{
				EnableWord(thread, hud, p[0x90 / 4]);
				if (thread->HasCallStackRef()) return false;
				EnableWord(thread, hud, p[0x94 / 4]);
			}
			else
			{
				DisableWord(thread, hud, p[0x90 / 4]);
				if (thread->HasCallStackRef()) return false;
				DisableWord(thread, hud, p[0x94 / 4]);
			}
			return !thread->HasCallStackRef();
		};
		auto toggleSlotArrow = [&](uint32_t prop11, int limit) -> bool {
			if ((int32_t)prop11 < limit)
			{
				EnableWord(thread, hud, p[0x98 / 4]);
				if (thread->HasCallStackRef()) return false;
				EnableWord(thread, hud, p[0x9C / 4]);
			}
			else
			{
				DisableWord(thread, hud, p[0x98 / 4]);
				if (thread->HasCallStackRef()) return false;
				DisableWord(thread, hud, p[0x9C / 4]);
			}
			return !thread->HasCallStackRef();
		};
		auto layout = [&](Node* box, uint32_t journalCode, bool textStyle) -> bool {
			Vector4f vA, vB, vC, vD, v90b, v98pre, v98a, v98b;
			journal(journalCode);
			SetBoxTextColor(box, 0.8f, 0.14f, 0.f, 0.f);
			if (n90) n90->GetPos(vA);
			journal(journalCode);
			if (box) box->GetPos(vB);
			if (n90) n90->SetPos(Vector4f(vA.x, vB.y - 1.f, vA.z, 0.f));
			if (n94) n94->GetPos(vC);
			if (n90) n90->GetPos(v90b);
			if (n94) n94->SetPos(Vector4f(vC.x, v90b.y + 2.f, vC.z, 0.f));
			journal(journalCode);
			if (box) box->GetPos(vD);
			journal(journalCode);
			const int width = (box && EntityType::IsParentOf(tTextBox, box))
				? static_cast<TextBox*>(box)->GetStringWidth() : 0;
			journal(journalCode);
			if (!textStyle && n98) n98->GetPos(v98pre);
			if (textStyle)
			{
				if (n98) n98->SetPos(Vector4f(vD.x + (float)width + 6.f, vD.y - 1.f, 1.f, 0.f));
			}
			else
			{
				if (n98) n98->SetPos(Vector4f(vA.x + (float)width, v98pre.y, 0.f, 0.f));
			}
			if (n98) n98->GetPos(v98a);
			if (n98) n98->GetPos(v98b);
			if (n9C) n9C->SetPos(Vector4f(v98a.x + 2.f, v98b.y + 2.f, 1.f, 0.f));
			if (!row)
				return true;
			uint32_t prop6 = 0, prop11 = 0;
			PollWord869E80(row, 6, prop6);
			PollWord869E80(row, 0x11, prop11);
			ScriptThread::CurrentScriptNode = hud;
			int args[2] = { (int)prop6, (int)prop11 };
			Helper_6BA420(thread, args);
			if (thread->HasCallStackRef())
				return false;
			PollWord869E80(row, 0x11, prop11);
			if (!toggleArrows(prop11))
				return false;
			PollWord869E80(row, 0x11, prop11);
			if (textStyle)
			{
				if (!toggleSlotArrow(prop11, 10))
					return false;
			}
			else
			{
				uint32_t listWord = 0;
				PollWord869E80(row, 0x14, listWord);
				row->_86B4B0(0x14);
				if (!toggleSlotArrow(prop11, ListCount(216, listWord) - 1))
					return false;
			}
			return !thread->HasCallStackRef();
		};
		auto clearColors = [&](unsigned listOffset, uint32_t journalCode) {
			journal(0xF5);
			p[0x43C / 4] = 0;
			journal(journalCode);
			while ((int32_t)p[0x43C / 4] <= ListCount65(p[listOffset / 4]) - 1)
			{
				if ((int32_t)p[0x43C / 4] != (int32_t)p[0xCC / 4])
				{
					journal(journalCode);
					SetBoxTextColor(elemNode(listOffset, (int)p[0x43C / 4]), 0.f, 0.f, 0.f, 0.f);
				}
				journal(0xF5);
				p[0x43C / 4] += 1;
				journal(journalCode);
			}
		};

		uint32_t prop10 = 0;
		journal(0x1D);
		if (row)
			PollWord869E80(row, 0x10, prop10);
		if (prop10 != 0)
		{
			journal(0x20);
			uint32_t prop11 = 0;
			if (row)
				PollWord869E80(row, 0x11, prop11);
			const uint32_t formatted = FormatIntName_485E20("%i", (int)prop11);
			if (textBox && EntityType::IsParentOf(tTextBox, textBox))
				static_cast<TextBox*>(textBox)->SetText((const char*)(uintptr_t)formatted);
			ReleaseFormatted_4778D0(formatted);
			journal(0x20);
			const char* text = (textBox && EntityType::IsParentOf(tTextBox, textBox))
				? static_cast<TextBox*>(textBox)->GetText() : "";
			const char* empty = "";
			int notEmpty = 0;
			int* strArgs[3] = { &notEmpty, (int*)&text, (int*)&empty };
			if (tSTRING)
				tSTRING->PerformOperation(2, strArgs);
			if (notEmpty == 0)
			{
				if (!disableArrows())
					return;
			}
			else if (!layout(textBox, 0x20, true))
			{
				return;
			}
			clearColors(0xC0, 0x20);
		}
		else
		{
			journal(0x1F);
			uint32_t listWord = 0;
			if (row)
				PollWord869E80(row, 0x14, listWord);
			if (row)
				row->_86B4B0(0x14);
			uint32_t slotIndex = 0;
			if (row)
				PollWord869E80(row, 0x11, slotIndex);
			const uint32_t textSlot = ListElem(216, listWord, (int)slotIndex);
			if (slotBox && EntityType::IsParentOf(tTextBox, slotBox))
				static_cast<TextBox*>(slotBox)->SetTextSlotIndex((int)textSlot);
			journal(0x1F);
			const int slot = (slotBox && EntityType::IsParentOf(tTextBox, slotBox))
				? static_cast<TextBox*>(slotBox)->GetTextSlotIndex() : 0;
			if (slot == 0)
			{
				if (!disableArrows())
					return;
			}
			else if (!layout(slotBox, 0x1F, false))
			{
				return;
			}
			clearColors(0xBC, 0x1F);
		}
	}
	// Purpose: @6C14F0: page-close position pass. After tearing down the
	// entry list (@6B4B80) and the params+0x178 page records (@6B1260),
	// it assigns text slots 0x13A..0x139 to four page boxes, repositions
	// each box (and the params+0x19C menu) using the params+0x31C
	// position list, and tags page records 0..3 with +0xC = 0xD/0xE/0xF/
	// 0xC. It then re-arms the params+0x98 menu: prop 0x26 = 0x156,
	// Trig(0x472) with props 0x31/0x3F/0x30, Trig(0x473) with prop
	// 0xC4B, disables the prop-0x2A list element 0x20, resizes the
	// params+0x19C sprite and runs the page-sprite pass (@6B9B00)
	// before Trig(0x474).
	static void Helper_6C14F0(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		auto* pages = (std::vector<char>*)(uintptr_t)p[0x178 / 4];
		auto* positions = (std::vector<char>*)(uintptr_t)p[0x31C / 4];
		Node* const menu19C = WordNode(p[0x19C / 4]);
		Node* const menu98 = WordNode(p[0x98 / 4]);
		auto setPosYFromList = [&](Node* node, unsigned record) {
			if (!node)
				return;
			Vector4f pos;
			node->GetPos(pos);
			const uint32_t yBits = RecordWord(positions, record, 0);
			float y;
			std::memcpy(&y, &yBits, sizeof(y));
			node->SetPos(Vector4f(pos.x, y, pos.z, 0.f));
		};
		auto textSlot = [&](Node* node, int slot) {
			if (node && EntityType::IsParentOf(tTextBox, node))
				static_cast<TextBox*>(node)->SetTextSlotIndex(slot);
		};

		Helper_6B4B80(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		ScriptThread::CurrentScriptNode = hud;
		Helper_6B1260(thread, nullptr);
		if (thread->HasCallStackRef())
			return;

		hud->_86B4B0(0x4E);
		textSlot(menu19C, 0x13A);
		hud->_86B4B0(0x4E);
		hud->_86B4B0(0x4E);
		hud->_86B4B0(0xB7);
		setPosYFromList(menu19C, 0);
		hud->_86B4B0(0x4E);
		SetRecordWord(pages, 0, 0xC, 0xD);

		hud->_86B4B0(0x4E);
		Node* const page0 = WordNode(RecordWord(pages, 0, 4));
		textSlot(page0, 0x13B);
		hud->_86B4B0(0x4E);
		hud->_86B4B0(0x4E);
		hud->_86B4B0(0xB7);
		setPosYFromList(page0, 1);
		hud->_86B4B0(0x4E);
		SetRecordWord(pages, 1, 0xC, 0xE);

		hud->_86B4B0(0x4E);
		Node* const page1 = WordNode(RecordWord(pages, 1, 4));
		textSlot(page1, 0x13C);
		hud->_86B4B0(0x4E);
		hud->_86B4B0(0x4E);
		hud->_86B4B0(0xB7);
		setPosYFromList(page1, 2);
		hud->_86B4B0(0x4E);
		SetRecordWord(pages, 2, 0xC, 0xF);

		hud->_86B4B0(0x4E);
		Node* const page2 = WordNode(RecordWord(pages, 2, 4));
		textSlot(page2, 0x139);
		hud->_86B4B0(0x4E);
		hud->_86B4B0(0x4E);
		hud->_86B4B0(0xB7);
		setPosYFromList(page2, 3);
		hud->_86B4B0(0x4E);
		SetRecordWord(pages, 3, 0xC, 0xC);

		hud->_86B4B0(0x82);
		p[0x248 / 4] = 4;
		hud->_86B4B0(0x4F);
		p[0x17C / 4] = 0;
		uint32_t word31 = 0, word3F = 0, word30 = 0;
		PollWord869E80(menu98, 0x31, word31);
		PollWord869E80(menu98, 0x3F, word3F);
		PollWord869E80(menu98, 0x30, word30);
		uint32_t trigArgs[4] = { word31, word3F, word30, 0 };
		Trig86A340(menu98, 0x472, trigArgs);
		if (thread->HasCallStackRef())
			return;
		uint32_t wordC4B = 0;
		PollSelf86A6A0(menu98, 0xC4B, wordC4B);
		Trig86A340(menu98, 0x473, &wordC4B);
		if (thread->HasCallStackRef())
			return;
		uint32_t listWord = 0;
		PollWord869E80(menu98, 0x2A, listWord);
		hud->_86B4B0(0x2A);
		uint32_t target = ListElem65(listWord, 0x20);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, (int*)&target);
		if (thread->HasCallStackRef())
			return;
		if (menu19C)
			static_cast<Sprite*>(menu19C)->SetSpriteSize(Vector4f(176.f, 26.f, 1.f, 0.f));
		ScriptThread::CurrentScriptNode = hud;
		Helper_6B9B00(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		AddProp869EA0(menu98, 0x26, 0x156);
		Trig86A340(menu98, 0x474, nullptr);
	}
	// Purpose: @6C75A0: page teardown. It disables the params+0xA0/A4/
	// A8/AC nodes under CommonScriptNode (journals 0x1C around the
	// params+0xB0 list), clears each params+0xB0 element's text slot and
	// disables it, then runs @6B1320, disables params+0x78 (and +0x8C
	// when params+0x284 is set), journals 0x32, clears params+0x108 and
	// re-runs @6C5FE0. Every step bails on a callstack ref.
	static void Helper_6C75A0(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		auto disable = [&](uint32_t word) -> bool {
			DisableWord(thread, hud, word);
			return !thread->HasCallStackRef();
		};
		if (!disable(p[0xA0 / 4])) return;
		if (!disable(p[0xA4 / 4])) return;
		if (!disable(p[0xA8 / 4])) return;
		if (!disable(p[0xAC / 4])) return;

		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 0;
		hud->_86B4B0(0x1C);
		while ((int32_t)p[0x43C / 4] <= ListCount65(p[0xB0 / 4]) - 1)
		{
			hud->_86B4B0(0x1C);
			Node* const element = WordNode(ListElem65(p[0xB0 / 4], (int)p[0x43C / 4]));
			if (element && EntityType::IsParentOf(tTextBox, element))
				static_cast<TextBox*>(element)->SetTextSlotIndex(0);
			hud->_86B4B0(0x1C);
			if (!disable(ListElem65(p[0xB0 / 4], (int)p[0x43C / 4]))) return;
			hud->_86B4B0(0xF5);
			p[0x43C / 4] += 1;
			hud->_86B4B0(0x1C);
		}
		ScriptThread::CurrentScriptNode = hud;
		Helper_6B1320(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		if (!disable(p[0x78 / 4])) return;
		if (p[0x284 / 4] != 0)
		{
			if (!disable(p[0x8C / 4])) return;
		}
		hud->_86B4B0(0x32);
		p[0x108 / 4] = 0;
		ScriptThread::CurrentScriptNode = hud;
		Helper_6C5FE0(thread, nullptr);
	}

	// Purpose: @6BAC70: refresh pass for the intermission list page. It
	// resets the params+0xBC/0xC0 entry boxes, refills the params+0xB4 rows
	// from their prop 0x10/0x11/0x14 fields, lays out and colors the focused
	// row's caption boxes (params+0x90/0x94/0x98/0x9C), and finally
	// reconciles the enable state of every row. Journals go to the HUD
	// (edi); the per-row polls stay on the row node.
	static void Helper_6BAC70(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;

		const auto elem = [&](unsigned listOffset, int index) -> uint32_t {
			return ListElem65(p[listOffset / 4], index);
		};
		const auto elemNode = [&](unsigned listOffset, int index) -> Node* {
			return WordNode(elem(listOffset, index));
		};
		const auto journal = [&](uint32_t id) { hud->_86B4B0(id); };

		// @6BAC87: clear the params+0xBC text-slot boxes.
		journal(0xF5);
		p[0x43C / 4] = 0;
		journal(0x1F);
		while ((int32_t)p[0x43C / 4] <= ListCount65(p[0xBC / 4]) - 1)
		{
			journal(0x1F);
			Node* const box = elemNode(0xBC, (int)p[0x43C / 4]);
			if (box && EntityType::IsParentOf(tTextBox, box))
				static_cast<TextBox*>(box)->SetTextSlotIndex(0);
			journal(0xF5);
			p[0x43C / 4] += 1;
			journal(0x1F);
		}

		// @6BAD39: clear the params+0xC0 entry texts.
		journal(0xF5);
		p[0x43C / 4] = 0;
		journal(0x20);
		while ((int32_t)p[0x43C / 4] <= ListCount65(p[0xC0 / 4]) - 1)
		{
			journal(0x20);
			Node* const box = elemNode(0xC0, (int)p[0x43C / 4]);
			if (box && EntityType::IsParentOf(tTextBox, box))
				static_cast<TextBox*>(box)->SetText("");
			journal(0xF5);
			p[0x43C / 4] += 1;
			journal(0x20);
		}

		// @6BAE4C: refill each params+0xB4 row from its prop fields.
		journal(0xF5);
		p[0x43C / 4] = 0;
		journal(0x1D);
		while ((int32_t)p[0x43C / 4] <= ListCount65(p[0xB4 / 4]) - 1)
		{
			journal(0x20);
			if ((int32_t)p[0x43C / 4] < ListCount65(p[0xC0 / 4]))
			{
				Node* const row = elemNode(0xB4, (int)p[0x43C / 4]);
				uint32_t prop10 = 0;
				journal(0x1D);
				PollWord869E80(row, 0x10, prop10);
				if (prop10 == 0)
				{
					uint32_t prop11 = 0;
					if (row)
						row->_86B4B0(0x1D);
					PollWord869E80(row, 0x11, prop11);
					uint32_t list14 = 0;
					journal(0x1D);
					PollWord869E80(row, 0x14, list14);
					if (row)
						row->_86B4B0(0x14);
					if ((int32_t)prop11 < ListCount(216, list14))
					{
						journal(0x1F);
						journal(0x1D);
						uint32_t list14b = 0;
						PollWord869E80(row, 0x14, list14b);
						if (row)
							row->_86B4B0(0x14);
						uint32_t prop11b = 0;
						journal(0x1D);
						PollWord869E80(row, 0x11, prop11b);
						const uint32_t slot = ListElem(216, list14b, (int)prop11b);
						Node* const box = elemNode(0xBC, (int)p[0x43C / 4]);
						if (box && EntityType::IsParentOf(tTextBox, box))
							static_cast<TextBox*>(box)->SetTextSlotIndex((int)slot);
					}
				}
				else
				{
					uint32_t prop11 = 0;
					journal(0x20);
					journal(0x1D);
					PollWord869E80(row, 0x11, prop11);
					const uint32_t formatted = FormatIntName_485E20("%i", (int)prop11);
					Node* const box = elemNode(0xC0, (int)p[0x43C / 4]);
					if (box && EntityType::IsParentOf(tTextBox, box))
						static_cast<TextBox*>(box)->SetText((const char*)(uintptr_t)formatted);
					ReleaseFormatted_4778D0(formatted);
				}
			}
			journal(0xF5);
			p[0x43C / 4] += 1;
			journal(0x1D);
		}

		// @6BB0E3: reset the params+0xC0 entry colors.
		journal(0xF5);
		p[0x43C / 4] = 0;
		journal(0x20);
		while ((int32_t)p[0x43C / 4] <= ListCount65(p[0xC0 / 4]) - 1)
		{
			journal(0x20);
			SetBoxTextColor(elemNode(0xC0, (int)p[0x43C / 4]), 0.f, 0.f, 0.f, 0.f);
			journal(0xF5);
			p[0x43C / 4] += 1;
			journal(0x20);
		}

		// @6BB173: reset the params+0xBC slot-box colors.
		journal(0xF5);
		p[0x43C / 4] = 0;
		journal(0x1F);
		while ((int32_t)p[0x43C / 4] <= ListCount65(p[0xBC / 4]) - 1)
		{
			journal(0x1F);
			SetBoxTextColor(elemNode(0xBC, (int)p[0x43C / 4]), 0.f, 0.f, 0.f, 0.f);
			journal(0xF5);
			p[0x43C / 4] += 1;
			journal(0x1F);
		}

		// @6BB1E2: focused row layout.
		const int32_t focused = (int32_t)p[0xCC / 4];
		journal(0x1D);
		if (focused < ListCount65(p[0xB4 / 4]))
		{
			Node* const row = elemNode(0xB4, focused);
			Node* const slotBox = elemNode(0xBC, focused);
			Node* const textBox = elemNode(0xC0, focused);
			Node* const n90 = WordNode(p[0x90 / 4]);
			Node* const n94 = WordNode(p[0x94 / 4]);
			Node* const n98 = WordNode(p[0x98 / 4]);
			Node* const n9C = WordNode(p[0x9C / 4]);
			uint32_t prop10 = 0;
			journal(0x1D);
			PollWord869E80(row, 0x10, prop10);
			const auto toggleArrows = [&](uint32_t prop11) {
				if ((int32_t)prop11 < 1)
				{
					DisableWord(thread, hud, p[0x90 / 4]);
					if (thread->HasCallStackRef()) return false;
					DisableWord(thread, hud, p[0x94 / 4]);
				}
				else
				{
					EnableWord(thread, hud, p[0x90 / 4]);
					if (thread->HasCallStackRef()) return false;
					EnableWord(thread, hud, p[0x94 / 4]);
				}
				return !thread->HasCallStackRef();
			};
			const auto toggleSlotArrow = [&](uint32_t prop11, uint32_t list14) {
				if ((int32_t)prop11 < ListCount(216, list14) - 1)
				{
					EnableWord(thread, hud, p[0x98 / 4]);
					if (thread->HasCallStackRef()) return false;
					EnableWord(thread, hud, p[0x9C / 4]);
				}
				else
				{
					DisableWord(thread, hud, p[0x98 / 4]);
					if (thread->HasCallStackRef()) return false;
					DisableWord(thread, hud, p[0x9C / 4]);
				}
				return !thread->HasCallStackRef();
			};
			if (prop10 == 0)
			{
				const int slot = (slotBox && EntityType::IsParentOf(tTextBox, slotBox))
					? static_cast<TextBox*>(slotBox)->GetTextSlotIndex() : 0;
				journal(0x1F);
				if (slot != 0)
				{
					Vector4f vA, vB, vC, vD, vE, vF, vG;
					journal(0x1F);
					SetBoxTextColor(slotBox, 0.8f, 0.14f, 0.f, 0.f);
					if (n90) n90->GetPos(vA);
					journal(0x1F);
					if (slotBox) slotBox->GetPos(vB);
					if (n90) n90->SetPos(Vector4f(vA.x, vB.y - 1.f, vA.z, 0.f));
					if (n94) n94->GetPos(vC);
					if (n94) n94->SetPos(Vector4f(vA.x, vC.y + 2.f, vA.z, 0.f));
					journal(0x1F);
					if (slotBox) slotBox->GetPos(vD);
					journal(0x1F);
					const int width = (slotBox && EntityType::IsParentOf(tTextBox, slotBox))
						? static_cast<TextBox*>(slotBox)->GetStringWidth() : 0;
					journal(0x1F);
					if (n90) n90->GetPos(vE);
					if (n98) n98->SetPos(Vector4f(vD.x + (float)width, vE.y, 0.f, 0.f));
					if (n98) n98->GetPos(vF);
					if (n98) n98->GetPos(vG);
					if (n9C) n9C->SetPos(Vector4f(vF.x + 2.f, vG.y + 2.f, 1.f, 0.f));
					uint32_t prop11 = 0;
					journal(0x1D);
					PollWord869E80(row, 0x11, prop11);
					if (!toggleArrows(prop11)) return;
					uint32_t list14 = 0;
					journal(0x1D);
					PollWord869E80(row, 0x11, prop11);
					journal(0x1D);
					PollWord869E80(row, 0x14, list14);
					journal(0x14);
					if (!toggleSlotArrow(prop11, list14)) return;
				}
				else
				{
					DisableWord(thread, hud, p[0x90 / 4]);
					if (thread->HasCallStackRef()) return;
					DisableWord(thread, hud, p[0x94 / 4]);
					if (thread->HasCallStackRef()) return;
					DisableWord(thread, hud, p[0x98 / 4]);
					if (thread->HasCallStackRef()) return;
					DisableWord(thread, hud, p[0x9C / 4]);
					if (thread->HasCallStackRef()) return;
				}
			}
			else
			{
				// Text line: compare the focused box text with "" through
				// the string type's not-equal op (native vtable +0x44 op 2).
				journal(0x20);
				const char* text = (textBox && EntityType::IsParentOf(tTextBox, textBox))
					? static_cast<TextBox*>(textBox)->GetText() : "";
				const char* empty = "";
				int notEmpty = 0;
				int* strArgs[3] = { &notEmpty, (int*)&text, (int*)&empty };
				if (tSTRING)
					tSTRING->PerformOperation(2, strArgs);
				if (notEmpty == 0)
				{
					DisableWord(thread, hud, p[0x90 / 4]);
					if (thread->HasCallStackRef()) return;
					DisableWord(thread, hud, p[0x94 / 4]);
					if (thread->HasCallStackRef()) return;
					DisableWord(thread, hud, p[0x98 / 4]);
					if (thread->HasCallStackRef()) return;
					DisableWord(thread, hud, p[0x9C / 4]);
					if (thread->HasCallStackRef()) return;
				}
				else
				{
					Vector4f vA, vB, vC, vD, vE, vF, vG;
					journal(0x20);
					SetBoxTextColor(textBox, 0.8f, 0.14f, 0.f, 0.f);
					if (n90) n90->GetPos(vA);
					journal(0x20);
					if (textBox) textBox->GetPos(vB);
					if (n90) n90->SetPos(Vector4f(vA.x, vB.y - 1.f, vA.z, 0.f));
					if (n94) n94->GetPos(vC);
					if (n94) n94->SetPos(Vector4f(vA.x, vC.y + 2.f, vA.z, 0.f));
					journal(0x20);
					if (textBox) textBox->GetPos(vD);
					journal(0x20);
					const int width = (textBox && EntityType::IsParentOf(tTextBox, textBox))
						? static_cast<TextBox*>(textBox)->GetStringWidth() : 0;
					journal(0x20);
					if (textBox) textBox->GetPos(vE);
					if (n98) n98->SetPos(Vector4f(vD.x + (float)width + 6.f, vE.y - 1.f, 1.f, 0.f));
					if (n98) n98->GetPos(vF);
					if (n98) n98->GetPos(vG);
					if (n9C) n9C->SetPos(Vector4f(vF.x + 2.f, vG.y + 2.f, 1.f, 0.f));
					uint32_t prop11 = 0;
					journal(0x1D);
					PollWord869E80(row, 0x11, prop11);
					if (!toggleArrows(prop11)) return;
					uint32_t list14 = 0;
					journal(0x1D);
					PollWord869E80(row, 0x11, prop11);
					journal(0x1D);
					PollWord869E80(row, 0x14, list14);
					journal(0x14);
					if (!toggleSlotArrow(prop11, list14)) return;
				}
			}
		}

		// @6BC233: reconcile each row's pair of entry boxes.
		journal(0xF5);
		p[0x43C / 4] = 0;
		journal(0x1D);
		while ((int32_t)p[0x43C / 4] <= ListCount65(p[0xB4 / 4]) - 1)
		{
			journal(0x20);
			if ((int32_t)p[0x43C / 4] < ListCount65(p[0xC0 / 4]))
			{
				Node* const row = elemNode(0xB4, (int)p[0x43C / 4]);
				uint32_t prop10 = 0;
				journal(0x1D);
				PollWord869E80(row, 0x10, prop10);
				if (prop10 == 0)
				{
					journal(0x1F);
					EnableWord(thread, hud, elem(0xBC, (int)p[0x43C / 4]));
					if (thread->HasCallStackRef()) return;
					journal(0x20);
					DisableWord(thread, hud, elem(0xC0, (int)p[0x43C / 4]));
				}
				else
				{
					journal(0x1F);
					DisableWord(thread, hud, elem(0xBC, (int)p[0x43C / 4]));
					if (thread->HasCallStackRef()) return;
					journal(0x20);
					EnableWord(thread, hud, elem(0xC0, (int)p[0x43C / 4]));
				}
				if (thread->HasCallStackRef()) return;
			}
			journal(0xF5);
			p[0x43C / 4] += 1;
			journal(0x1D);
		}
		int32_t start = (int32_t)p[0x43C / 4];
		journal(0x1F);
		for (int i = start; i <= ListCount65(p[0xBC / 4]) - 1; ++i)
		{
			journal(0x1F);
			DisableWord(thread, hud, elem(0xBC, i));
			if (thread->HasCallStackRef()) return;
		}
		start = (int32_t)p[0x43C / 4];
		journal(0x20);
		for (int i = start; i <= ListCount65(p[0xC0 / 4]) - 1; ++i)
		{
			journal(0x20);
			DisableWord(thread, hud, elem(0xC0, i));
			if (thread->HasCallStackRef()) return;
		}
	}

	// Purpose: @6C3A10: page-body refresh for the intermission menu.
	// Selects the page word from params+0x28C/0x294/0x280/0x284 (or the
	// params+0x23C list(s_taxizapoptions) element at params+0x24C), runs
	// the @6B1320 teardown for menu types 2/7, then dispatches the page:
	// 0/6 disable params+0x58/0x78; 4/7/8 position and fill the params+0x78
	// box; 5 re-runs @6BAC70; 9 re-runs @6BA120.  Page 2 drives the box from
	// the page node and re-runs @6B6230.  The colour/flag tail styles the
	// params+0x80 caption pair.
	static void Helper_6C3A10(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		Node* const menu78 = WordNode(p[0x78 / 4]);
		Node* const settings = WordNode(p[0x80 / 4]);

		// @6C3A1F: page word, page node and page text slot.
		int pageWord = 0;
		uint32_t pageTextSlot = 0;
		int pageNodeWord = 0;
		if (p[0x28C / 4] == 0)
		{
			if (p[0x294 / 4] == 0)
			{
				hud->_86B4B0(0x7F);
				pageNodeWord = (int)ListElemField(47, p[0x23C / 4], (int)p[0x24C / 4], 0);
				hud->_86B4B0(0x7F);
				pageWord = (int)ListElemField(47, p[0x23C / 4], (int)p[0x24C / 4], 0x14);
				hud->_86B4B0(0x7F);
				pageTextSlot = ListElemField(47, p[0x23C / 4], (int)p[0x24C / 4], 0x18);
			}
			else
			{
				pageWord = -1;
			}
		}
		else if (p[0x280 / 4] == 0)
		{
			pageWord = (p[0x284 / 4] == 0) ? 0 : (((int)p[0x130 / 4] > 2 ? 4 : 0) + 5);
		}
		else
		{
			pageWord = 2;
			hud->_86B4B0(0x1D);
			// @6C3A64: prop 0x81C is polled on the params+0xB4 list entry
			// at index params+0xD0 + params+0xCC, not on the HUD.
			Node* const entry = WordNode(ListElem65(p[0xB4 / 4], (int)(p[0xD0 / 4] + p[0xCC / 4])));
			uint32_t word = 0;
			PollSelf86A6A0(entry, 0x81C, word);
			pageNodeWord = (int)word;
		}
		Node* const pageNode = WordNode((uint32_t)pageNodeWord);

		// @6C3B55: menu-type teardown.
		if (p[0x174 / 4] == 2 || p[0x174 / 4] == 7)
		{
			ScriptThread::CurrentScriptNode = hud;
			Helper_6B1320(thread, nullptr);
			if (thread->HasCallStackRef())
				return;
		}

		// @6C3BD0: empty pages.
		if (pageWord == 0 || pageWord == 6)
		{
			DisableWord(thread, hud, p[0x58 / 4]);
			if (thread->HasCallStackRef())
				return;
			DisableWord(thread, hud, p[0x78 / 4]);
			return;
		}

		if (pageWord != 2)
		{
			if (pageWord == 3)
				return;
			if (pageWord == 4)
			{
				// @6C3C8C: objectives page.
				const uint32_t cacheWord = CacheWord(0x2E4);
				TrigScript86A2B0(menu78, 0x48, 0xD3, (const uint8_t*)&cacheWord);
				if (thread->HasCallStackRef())
					return;
				if (menu78)
				{
					menu78->SetPos(Vector4f(336.f, 184.f, 0.f, 0.f));
					((Sprite*)menu78)->SetSpriteSize(Vector4f(669.f, 380.f, 1.f, 0.f));
					uint32_t text[2] = { 0, (uint32_t)(uintptr_t)"" };
					menu78->TriggerScript(0x46, 0xD1, (const uint8_t*)text);
				}
				if (thread->HasCallStackRef())
					return;
				if (menu78 && EntityType::IsParentOf(tTextBox, menu78))
					static_cast<TextBox*>(menu78)->SetTextSlotIndex(0x11E);
				EnableWord(thread, hud, p[0x78 / 4]);
				return;
			}
			if (pageWord == 5)
			{
				ScriptThread::CurrentScriptNode = hud;
				Helper_6BAC70(thread, nullptr);
				return;
			}
			int slotValue = 0;
			if (pageWord == 7)
			{
				// @6C3D6B: stats page.
				const uint32_t cacheWord = CacheWord(0x2EC);
				TrigScript86A2B0(menu78, 0x48, 0xD3, (const uint8_t*)&cacheWord);
				if (thread->HasCallStackRef())
					return;
				if (menu78)
				{
					menu78->SetPos(Vector4f(336.f, 184.f, 0.f, 0.f));
					((Sprite*)menu78)->SetSpriteSize(Vector4f(400.f, 380.f, 1.f, 0.f));
					uint32_t text[2] = { 0, (uint32_t)(uintptr_t)"" };
					menu78->TriggerScript(0x46, 0xD1, (const uint8_t*)text);
				}
				if (thread->HasCallStackRef())
					return;
				uint32_t word = 0;
				PollWord869E80(pageNode, 2, word);
				slotValue = (int)word;
			}
			else if (pageWord == 8)
			{
				// @6C3E7A: mission page.
				hud->_86B4B0(0x7F);
				const uint32_t cacheWord = (ListElemField(47, p[0x23C / 4], (int)p[0x24C / 4], 0x10) == 3)
					? CacheWord(0x2E4) : CacheWord(0x2D4);
				TrigScript86A2B0(menu78, 0x48, 0xD3, (const uint8_t*)&cacheWord);
				if (thread->HasCallStackRef())
					return;
				if (menu78)
				{
					menu78->SetPos(Vector4f(336.f, 184.f, 0.f, 0.f));
					((Sprite*)menu78)->SetSpriteSize(Vector4f(400.f, 380.f, 1.f, 0.f));
					uint32_t text[2] = { 0, (uint32_t)(uintptr_t)"" };
					menu78->TriggerScript(0x46, 0xD1, (const uint8_t*)text);
				}
				if (thread->HasCallStackRef())
					return;
				slotValue = (int)pageTextSlot;
			}
			else if (pageWord == 9)
			{
				ScriptThread::CurrentScriptNode = hud;
				Helper_6BA120(thread, nullptr);
				return;
			}
			else
			{
				return;
			}
			// @6C3F4C: shared 7/8 tail.
			if (menu78 && EntityType::IsParentOf(tTextBox, menu78))
				static_cast<TextBox*>(menu78)->SetTextSlotIndex(slotValue);
			EnableWord(thread, hud, p[0x78 / 4]);
			return;
		}

		// @6C3F7C: page 2 - the selected entry drives the box.
		if (pageNodeWord == 0)
			return;
		{
			const uint32_t cacheWord = CacheWord(0x2E4);
			TrigScript86A2B0(menu78, 0x48, 0xD3, (const uint8_t*)&cacheWord);
		}
		if (thread->HasCallStackRef())
			return;
		if (menu78)
		{
			menu78->SetPos(Vector4f(336.f, 184.f, 0.f, 0.f));
			((Sprite*)menu78)->SetSpriteSize(Vector4f(400.f, 380.f, 1.f, 0.f));
		}
		uint32_t prop8 = 0;
		PollWord869E80(pageNode, 8, prop8);
		if (prop8 == 0 || (PollWord869E80(pageNode, 8, prop8), prop8 == 2))
		{
			uint32_t text[2] = { 0, (uint32_t)(uintptr_t)"" };
			TrigScript86A2B0(menu78, 0x46, 0xD1, (const uint8_t*)text);
			if (thread->HasCallStackRef())
				return;
			uint32_t prop5 = 0;
			PollWord869E80(pageNode, 5, prop5);
			if (menu78 && EntityType::IsParentOf(tTextBox, menu78))
				static_cast<TextBox*>(menu78)->SetTextSlotIndex((int)prop5);
		}
		else
		{
			uint32_t prop16 = 0;
			PollWord869E80(pageNode, 0x16, prop16);
			uint32_t text[2] = { 0, FormatIntName_485E20("%i", (int)prop16) };
			TrigScript86A2B0(menu78, 0x46, 0xD1, (const uint8_t*)text);
			ReleaseFormatted_4014B0(text[1]);
			if (thread->HasCallStackRef())
				return;
			uint32_t prop6 = 0;
			PollWord869E80(pageNode, 6, prop6);
			if (menu78 && EntityType::IsParentOf(tTextBox, menu78))
				static_cast<TextBox*>(menu78)->SetTextSlotIndex((int)prop6);
			ScriptThread::CurrentScriptNode = hud;
			int pageArg = pageNodeWord;
			Helper_6B6230(thread, &pageArg);
			if (thread->HasCallStackRef())
				return;
		}

		// @6C4159: caption colour/flag tail (params+0xF4 == 0 only).
		const auto enableCaption = [&]() {
			EnableWord(thread, hud, p[0x78 / 4]);
		};
		if (p[0xF4 / 4] == 0)
		{
			Node* const cache25C = Cache25CNode();
			if (cache25C)
				cache25C->_86B4B0(4);
			uint32_t index = 0;
			PollSelf86A6A0(pageNode, 0xB43, index);
			if (ListElemField(290, ParamWord(cache25C, 0x1C), (int)index, 0x14) == 0)
			{
				if (cache25C)
					cache25C->_86B4B0(4);
				uint32_t index2 = 0;
				PollSelf86A6A0(pageNode, 0xB43, index2);
				if (ListElemField(290, ParamWord(cache25C, 0x1C), (int)index2, 0x18) == 0)
				{
					SetBoxTextColor(menu78, 0.48f, 0.28f, 0.16f, 0.f);
					uint32_t word14 = 0;
					PollWord869E80(settings, 0x14, word14);
					EnableWord(thread, hud, word14);
					if (thread->HasCallStackRef())
						return;
					uint32_t word15 = 0;
					PollWord869E80(settings, 0x15, word15);
					EnableWord(thread, hud, word15);
					enableCaption();
					return;
				}
			}
		}
		SetBoxTextColor(menu78, 0.f, 0.f, 0.f, 0.f);
		{
			uint32_t word14 = 0;
			PollWord869E80(settings, 0x14, word14);
			DisableWord(thread, hud, word14);
			if (thread->HasCallStackRef())
				return;
			uint32_t word15 = 0;
			PollWord869E80(settings, 0x15, word15);
			DisableWord(thread, hud, word15);
		}
		enableCaption();
	}

	// Purpose: ControlSetup::GetControlPos_Impl @0x925170 thiscall
	// shim (the ControlSetup header cannot be included inside
	// LoadScripts(); same precedent as master_control_save_ctrl).
	int GetControlPos_Impl_925170(int control) asm("_ZNK12ControlSetup18GetControlPos_ImplEi");

	// Purpose: @6AE870: debug cursor read. It fetches the ControlSetup
	// object at Cache params+0x354 and the x/y control ids from the
	// Cache+0x254 params+0x2C node, stores both control positions in
	// params+0x370/0x374 (journals 0xC6/0xC7), prints them through the
	// debug console text box, then caches them in params+0x378/0x37C
	// (journals 0xC8/0xC9).
	static void Helper_6AE870(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		Node* const setupNode = ParamNode(Cache254Node(), 0x2C);
		const uint32_t setupWord = CacheWord(0x354);
		const int xid = (int)ParamWord(setupNode, 0xC4);
		const int yid = (int)ParamWord(setupNode, 0xC8);
		const float mx = setupWord
			? (float)((HUD_intermission*)(uintptr_t)setupWord)->GetControlPos_Impl_925170(xid) : 0.f;
		p[0x370 / 4] = FloatWord(mx);
		hud->_86B4B0(0xC6);
		if (thread->HasCallStackRef())
			return;
		const float my = setupWord
			? (float)((HUD_intermission*)(uintptr_t)setupWord)->GetControlPos_Impl_925170(yid) : 0.f;
		p[0x374 / 4] = FloatWord(my);
		hud->_86B4B0(0xC7);
		if (thread->HasCallStackRef())
			return;
		uint32_t boxBuf[6] = { 0, 0x14, 0x14, 0x1E, 2, 0xC };
		if (tBuiltin)
			tBuiltin->DebugConsoleTextBox((int*)boxBuf);
		char tmp[256] = {};
		std::snprintf(tmp, sizeof(tmp),
			"MouseDeltaX: %f\nMouseDeltaY: %f\nx_id: %i\ny_id: %i\n",
			(double)mx, (double)my, xid, yid);
		char* const copy = new char[std::strlen(tmp) + 1];
		std::strcpy(copy, tmp);
		uint32_t formatted = (uint32_t)(uintptr_t)copy;
		uint32_t printArgs[2] = { 0, formatted };
		if (tBuiltin)
			tBuiltin->DebugConsolePrint((int*)printArgs);
		ReleaseFormatted_4778D0(formatted);
		hud->_86B4B0(0xC8);
		p[0x378 / 4] = p[0x370 / 4];
		hud->_86B4B0(0xC9);
		p[0x37C / 4] = p[0x374 / 4];
	}

	// Purpose: @6AEBA0: debug cursor placement. Sends -5 to the
	// Cache+0x274 node, runs @6AE870, positions the menu prop-0xC3C
	// node at params+0x378/0x37C, and when the menu is in its captured
	// state toggles the cursor scale/position between the params+0x34C
	// and params+0x340 sets (timed by params+0x358/0x35C, journals
	// 0xC0/0xC1), decrementing the timer by Scene::RealTimePassed.
	static void Helper_6AEBA0(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		Node* const menu98 = WordNode(p[0x98 / 4]);
		Send869E60(WordNode(CacheWord(0x274)), -5, nullptr);
		if (thread->HasCallStackRef())
			return;
		ScriptThread::CurrentScriptNode = hud;
		Helper_6AE870(thread, nullptr);
		if (thread->HasCallStackRef())
			return;

		uint32_t cursorWord = 0;
		PollSelf86A6A0(menu98, 0xC3C, cursorWord);
		Node* const cursor = WordNode(cursorWord);
		if (cursor)
			cursor->SetPos(Vector4f(*(const float*)&p[0x378 / 4], *(const float*)&p[0x37C / 4], 0.f, 0.f));

		if (p[0x414 / 4] == 1 && p[0x360 / 4] == 1 && p[0x11C / 4] != p[0x120 / 4])
		{
			float& timer = *(float*)&p[0x358 / 4];
			uint32_t dummy = 0;
			if (p[0x35C / 4] == 1)
			{
				if (!(0.f < timer))
				{
					PollSelf86A6A0(menu98, 0xE74, dummy);
					Vector4f scale(*(const float*)&p[0x340 / 4], *(const float*)&p[0x344 / 4],
					               *(const float*)&p[0x348 / 4], 0.f);
					if (cursor && EntityType::IsParentOf(tTextBox, cursor))
						static_cast<TextBox*>(cursor)->SetTextScale((const float*)&scale);
					PollSelf86A6A0(menu98, 0xE74, dummy);
					if (cursor)
						cursor->SetPos(Vector4f(88.f, 451.f, 0.f, 0.f)); // 0x42B00000/0x43E18000
					hud->_86B4B0(0xC0);
					timer = 0.2f; // 0x3E4CCCCD
					hud->_86B4B0(0xC1);
					p[0x35C / 4] = 0;
				}
			}
			else if (timer <= 0.f && timer != 0.f)
			{
				PollSelf86A6A0(menu98, 0xE74, dummy);
				Vector4f scale(*(const float*)&p[0x34C / 4], *(const float*)&p[0x350 / 4],
				               *(const float*)&p[0x354 / 4], 0.f);
				if (cursor && EntityType::IsParentOf(tTextBox, cursor))
					static_cast<TextBox*>(cursor)->SetTextScale((const float*)&scale);
				PollSelf86A6A0(menu98, 0xE74, dummy);
				if (cursor)
					cursor->SetPos(Vector4f(87.f, 450.f, 0.f, 0.f)); // 0x42AE0000/0x43E10000
				hud->_86B4B0(0xC0);
				timer = 0.2f; // 0x3E4CCCCD
				hud->_86B4B0(0xC1);
				p[0x35C / 4] = 1;
			}
			hud->_86B4B0(0xC0);
			timer -= Scene::RealTimePassed;
		}
	}
	// Purpose: @6CC920: menu selection/colour updater driven by
	// params+0x380. Modes 4/5 re-colour the selected node (from the
	// second argument word) through the text_color property or the
	// sprite RGB slots; mode 2 reselects the active page/list index and
	// sends -0x13 to the Cache+0x254 params+0x3C node. Every path ends
	// by clearing params+0x388 when params+0x384 is a valid index.
	static void Helper_6CC920(ScriptThread* thread, int* arg)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters || !arg)
			return;
		uint32_t* const p = hud->m_Parameters;
		if (p[0x398 / 4] == 0)
			return;
		const uint32_t mode = p[0x380 / 4];
		if (mode == 0 || mode == 1)
			return;
		if (mode == 3)
		{
			hud->_86B4B0(0xCB);
			p[0x384 / 4] = 0xFFFFFFFF;
			return;
		}

		Node* const selected = WordNode((uint32_t)*arg);
		auto pollVec = [&](Node* node, uint32_t property, Vector4f& out) {
			out = Vector4f();
			if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
			    node->m_ScriptEntity && node->m_ScriptEntity->Script)
				node->m_ScriptEntity->Script->GetEntityPropertyValue(node, property, (int*)&out);
		};
		auto hasTextColor = [&](Node* node) -> bool {
			uint32_t args[2] = { 0, (uint32_t)(uintptr_t)"text_color" };
			if (node)
				node->HasProperty((int*)args);
			return args[0] != 0;
		};
		auto applyColor = [&](uint32_t property) {
			if (!selected)
				return;
			Vector4f color;
			pollVec(selected, property, color);
			if (hasTextColor(selected))
			{
				auto* const sprite = static_cast<Sprite*>(selected);
				sprite->SetColorRGB1(ColorRGB(color.x, color.y, color.z, color.a));
				sprite->SetColorRGB2(ColorRGB(color.x, color.y, color.z, color.a));
				sprite->SetColorRGB3(ColorRGB(color.x, color.y, color.z, color.a));
				sprite->SetColorRGB4(ColorRGB(color.x, color.y, color.z, color.a));
			}
			else
			{
				static_cast<TextBox*>(selected)->SetTextColor(
					ColorRGB(color.x, color.y, color.z, color.a));
			}
		};
		auto listIndex65 = [&](uint32_t listWord, uint32_t value) -> int {
			DataType* const type = (DataType*)GlobalScriptsArray[65];
			if (!type || !listWord)
				return -1;
			int out = -1;
			int* pp[3] = { &out, (int*)&value, (int*)&listWord };
			type->PerformOperation(7, pp);
			return out;
		};
		auto sendClose = [&](uint32_t nodeWord, uint32_t code, float value) {
			uint32_t buf[2] = { code, FloatWord(value) };
			Send869E60(WordNode(nodeWord), -0x13, buf);
		};

		if (mode == 4)
		{
			hud->_86B4B0(0xCB);
			p[0x384 / 4] = 0xFFFFFFFF;
			hud->_86B4B0(0xCE);
			p[0x390 / 4] = (uint32_t)*arg;
			uint32_t polled = 0;
			PollWord869E80(selected, 3, polled);
			hud->_86B4B0(0xCD);
			p[0x38C / 4] = polled;
			sendClose(ParamWord(Cache254Node(), 0x3C), 0x5A, 0.5f);
			if (thread->HasCallStackRef())
				return;
			applyColor(4);
			uint32_t prop6 = 0;
			PollWord869E80(selected, 6, prop6);
			if (prop6 != 0)
				applyColor(6);
			hud->_86B4B0(0xCC);
			p[0x388 / 4] = 1;
			return;
		}

		if (mode == 5)
		{
			if (p[0x390 / 4] != 0 && (uint32_t)*arg == p[0x390 / 4])
			{
				hud->_86B4B0(0xCB);
				p[0x384 / 4] = 0xFFFFFFFF;
				hud->_86B4B0(0xCD);
				p[0x38C / 4] = 0;
				hud->_86B4B0(0xCC);
				p[0x388 / 4] = 0;
			}
			applyColor(5);
			uint32_t prop6 = 0;
			PollWord869E80(selected, 6, prop6);
			if (prop6 != 0)
				applyColor(6);
			return;
		}

		if (mode != 2)
			return;

		hud->_86B4B0(0xCB);
		int resultIndex = -1;
		p[0x384 / 4] = 0xFFFFFFFF;
		if ((p[0x280 / 4] == 0 && p[0x284 / 4] == 0) || p[0x28C / 4] == 0)
		{
			if (p[0x280 / 4] == 0 && p[0x284 / 4] == 0)
			{
				if (p[0x330 / 4] != 0 || p[0x294 / 4] != 0 ||
				    p[0x29C / 4] != 0 || p[0x2A4 / 4] != 0)
					goto mode2_done;
				hud->_86B4B0(0x80);
				resultIndex = listIndex65(p[0x240 / 4], (uint32_t)*arg);
				hud->_86B4B0(0x80);
				if (resultIndex < 0 || resultIndex >= ListCount65(p[0x240 / 4]))
					goto mode2_done;
				hud->_86B4B0(0x83);
				p[0x24C / 4] = resultIndex;
			}
			else
			{
				hud->_86B4B0(0xF5);
				p[0x43C / 4] = 0;
				hud->_86B4B0(0x4E);
				auto* const pages = (std::vector<char>*)(uintptr_t)p[0x178 / 4];
				const int pageCount = pages ? (int)(pages->size() / 16) : 0;
				while ((int32_t)p[0x43C / 4] <= pageCount - 1)
				{
					hud->_86B4B0(0x4E);
					if ((uint32_t)*arg == RecordWord(pages, p[0x43C / 4], 4))
						resultIndex = (int)p[0x43C / 4];
					hud->_86B4B0(0xF5);
					p[0x43C / 4] += 1;
					hud->_86B4B0(0x4E);
				}
				hud->_86B4B0(0x4E);
				if (resultIndex < 0 || resultIndex >= pageCount)
					goto mode2_done;
				hud->_86B4B0(0x4F);
				p[0x17C / 4] = resultIndex;
			}
			ScriptThread::CurrentScriptNode = hud;
			Helper_6C5FE0(thread, nullptr);
			if (thread->HasCallStackRef())
				return;
			if (p[0x280 / 4] == 0)
			{
				sendClose(ParamWord(Cache254Node(), 0x3C), 0x5A, 0.5f);
			}
			else
			{
				sendClose(ParamWord(Cache254Node(), 0x3C), 0x60, 1.0f);
			}
			hud->_86B4B0(0xCB);
			p[0x384 / 4] = (uint32_t)resultIndex;
		}
		else
		{
			hud->_86B4B0(0x1C);
			resultIndex = listIndex65(p[0xB0 / 4], (uint32_t)*arg);
			hud->_86B4B0(0x1C);
			if (resultIndex < 0 || resultIndex >= ListCount65(p[0xB0 / 4]))
				goto mode2_done;
			hud->_86B4B0(0x23);
			p[0xCC / 4] = resultIndex;
			if ((int32_t)p[0xC8 / 4] <= resultIndex)
			{
				hud->_86B4B0(0x23);
				p[0xCC / 4] = p[0xC8 / 4] - 1;
			}
			ScriptThread::CurrentScriptNode = hud;
			Helper_6C5FE0(thread, nullptr);
			if (thread->HasCallStackRef())
				return;
			if (p[0x280 / 4] == 0)
				sendClose(ParamWord(Cache254Node(), 0x3C), 0x5A, 1.0f);
			else
				sendClose(ParamWord(Cache254Node(), 0x3C), 0x60, -1.0f);
			hud->_86B4B0(0xCB);
			p[0x384 / 4] = (uint32_t)resultIndex;
		}

	mode2_done:
		if ((int32_t)p[0x384 / 4] > -1)
		{
			hud->_86B4B0(0xCC);
			p[0x388 / 4] = 0;
		}
	}

	// Purpose: @6B9DA0: one pass over the params+0xB0 script list
	// (called by Helper_6C5CE0 while a page is open). For every element
	// journal 0x1D, trigger 0x212 {1} on it, journal 0x12, poll its prop
	// 0x19 and use it as the text slot of the matching params+0x88
	// list element; then poll prop 0x17, resolve that index in the
	// params+0x3B8 list(string) and trigger 0x476 {text, element, 0}
	// and 0x478 {text, element} on params+0x80. Ends with journal 0x9B
	// and params+0x2AC = 0.
	static void Helper_6B9DA0(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 0;
		hud->_86B4B0(0x1D);
		int count = ListCount65(p[0xB0 / 4]);
		while ((int32_t)p[0x43C / 4] <= count - 1)
		{
			hud->_86B4B0(0x1D);
			Node* const element =
				(Node*)(uintptr_t)ListElem65(p[0xB0 / 4], (int)p[0x43C / 4]);
			uint32_t one = 1;
			Trig86A340(element, 0x212, &one);
			if (thread->HasCallStackRef())
				return;
			hud->_86B4B0(0x12);
			uint32_t slot = 0;
			PollWord869E80(element, 0x19, slot);
			Node* const box =
				(Node*)(uintptr_t)ListElem65(p[0x88 / 4], (int)p[0x43C / 4]);
			if (box && EntityType::IsParentOf(tTextBox, box))
				static_cast<TextBox*>(box)->SetTextSlotIndex((int)slot);

			uint32_t entry = 0;
			PollWord869E80(element, 0x17, entry);
			uint32_t buf3[3] = { ListElem50(p[0x3B8 / 4], (int)entry),
				(uint32_t)(uintptr_t)element, 0 };
			Trig86A340(WordNode(p[0x80 / 4]), 0x476, buf3);
			if (thread->HasCallStackRef())
				return;

			entry = 0;
			PollWord869E80(element, 0x17, entry);
			uint32_t buf2[2] = { ListElem50(p[0x3B8 / 4], (int)entry),
				(uint32_t)(uintptr_t)element };
			Trig86A340(WordNode(p[0x80 / 4]), 0x478, buf2);
			if (thread->HasCallStackRef())
				return;

			hud->_86B4B0(0xF5);
			p[0x43C / 4] += 1;
			hud->_86B4B0(0x1D);
			count = ListCount65(p[0xB0 / 4]);
		}
		hud->_86B4B0(0x9B);
		p[0x2AC / 4] = 0;
	}

	// Purpose: @6C2670: menu page-teardown/setup pass, called with
	// (thread). Tears the entry list down (@6B4B80), disables params+0x70
	// and enables params+0x64 under CommonScriptNode, journals 0xA, sets
	// params+0x68 = -330 and scrolls the params+0x74 text box to -330.
	// It then journals 0xB, stores params+0x6C = 1, and disables element 8
	// of the params+0x80 prop 0x2A list(entity) (journalling 0x2A on the
	// settings node) before journal 0xB5 and params+0x314 = 0. Depending
	// on params+0x174 == 3 it triggers either 0x472 {value,0,0,0} or
	// 0x472 {0,value,0,0} on params+0x80 (value polled from prop 0x3B or
	// 0x3F), then 0x473 {height}; for menu type 3 it also sends -20
	// {entry,0,hud} to Cache254+0x3C from Cache params+0x3D8 element 0x61.
	// It finally disables params+0x80 prop 0x20 under CommonScriptNode,
	// copies Cache params+0x390 prop 0x36 into settings prop 0x26 and
	// triggers 0x474.
	static void Helper_6C2670(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		Node* const settings = WordNode(p[0x80 / 4]);
		Helper_6B4B80(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		DisableWord(thread, hud, p[0x70 / 4]);
		if (thread->HasCallStackRef())
			return;
		EnableWord(thread, hud, p[0x64 / 4]);
		if (thread->HasCallStackRef())
			return;

		hud->_86B4B0(0xA);
		float scroll = -330.0f;
		p[0x68 / 4] = FloatWord(scroll);
		Node* const scrollBox = ParamNode(hud, 0x74);
		if (scrollBox && EntityType::IsParentOf(tTextBox, scrollBox))
			static_cast<TextBox*>(scrollBox)->SetVerticalScroll(scroll);

		hud->_86B4B0(0xB);
		uint32_t handle = 0;
		PollWord869E80(settings, 0x2A, handle);
		p[0x6C / 4] = 1;
		if (settings)
			settings->_86B4B0(0x2A);
		{
			uint32_t entry = ListElem65(handle, 8);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, (int*)&entry);
			if (thread->HasCallStackRef())
				return;
		}

		hud->_86B4B0(0xB5);
		p[0x314 / 4] = 0;
		uint32_t value = 0;
		if (p[0x174 / 4] == 3)
		{
			PollWord869E80(settings, 0x3B, value);
			uint32_t buf[4] = { value, 0, 0, 0 };
			Trig86A340(settings, 0x472, buf);
			if (thread->HasCallStackRef())
				return;
			uint32_t height = 0;
			PollSelf86A6A0(settings, 0xC4B, height);
			Trig86A340(settings, 0x473, &height);
			if (thread->HasCallStackRef())
				return;

			uint32_t entry = 0;
			const uint32_t pageList = CacheWord(0x3D8);
			hud->_86B4B0(0xD6);
			entry = ListElem65(pageList, 0x61);
			if (entry != 0)
			{
				uint32_t send[3] = { entry, 0, (uint32_t)(uintptr_t)hud };
				Send869E60(WordNode(ParamWord(Cache254Node(), 0x3C)), -20, send);
			}
		}
		else
		{
			PollWord869E80(settings, 0x3F, value);
			uint32_t buf[4] = { 0, value, 0, 0 };
			Trig86A340(settings, 0x472, buf);
			if (thread->HasCallStackRef())
				return;
			uint32_t height = 0;
			PollSelf86A6A0(settings, 0xC4B, height);
			Trig86A340(settings, 0x473, &height);
		}
		if (thread->HasCallStackRef())
			return;

		{
			uint32_t target = 0;
			PollWord869E80(settings, 0x20, target);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, (int*)&target);
			if (thread->HasCallStackRef())
				return;
		}

		uint32_t slot = 0;
		PollWord869E80(WordNode(CacheWord(0x390)), 0x36, slot);
		AddProp869EA0(settings, 0x26, slot);
		Trig86A340(settings, 0x474, nullptr);
	}

	// Purpose: @6C2210: menu page teardown/setup pass, called with
	// (thread). Tears down the entry list (@6B4B80), disables params+0x70
	// and enables params+0x78 under CommonScriptNode, then styles the
	// params+0x78 node: TriggerScript(0x48,0xD3,{Cache+0x2D4}),
	// SetPos(87,184,0,0), SetSpriteSize(400,380,1,0), TriggerScript
	// (0x46,0xD1,{0,""}) and SetTextSlotIndex from prop 3/4 of
	// params+0x13C (prop 3 when params+0x154==1). It re-enables
	// params+0x78, sets its text slot from params+0x3EC, then either
	// (params+0x42C==1 and params+0x430!=0xC) triggers 0x472
	// {settings+0x4B, settings+0x37, 0, 0}, or for params+0x30C==0
	// triggers 0x472 {settings+0x35, settings+0x36, 0, 1} (else 0x471
	// and journal 0xB3, clearing params+0x30C); when params+0x430==0xC
	// journals 0xF0 and sets params+0x428. It always triggers 0x473
	// {height}, then disables element 8 of the settings prop 0x2A list
	// and the prop 0x20 node, and when params+0x12C==1 sets the prop 0x21
	// text box slot to 0x150 and re-enables that node.
	static void Helper_6C2210(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		Node* const settings = WordNode(p[0x80 / 4]);
		Node* const node78 = ParamNode(hud, 0x78);

		Helper_6B4B80(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		DisableWord(thread, hud, p[0x70 / 4]);
		if (thread->HasCallStackRef())
			return;
		EnableWord(thread, hud, p[0x78 / 4]);
		if (thread->HasCallStackRef())
			return;

		uint32_t cacheWord = CacheWord(0x2D4);
		if (node78)
			node78->TriggerScript(0x48, 0xD3, (const uint8_t*)&cacheWord);
		if (thread->HasCallStackRef())
			return;
		if (node78)
		{
			node78->SetPos(Vector4f(87.0f, 184.0f, 0.0f, 0.0f));
			((Sprite*)node78)->SetSpriteSize(Vector4f(400.0f, 380.0f, 1.0f, 0.0f));
			uint32_t text[2] = { 0, (uint32_t)(uintptr_t)"" };
			node78->TriggerScript(0x46, 0xD1, (const uint8_t*)text);
		}
		if (thread->HasCallStackRef())
			return;

		Node* const node13C = WordNode(p[0x13C / 4]);
		uint32_t slot = 0;
		PollWord869E80(node13C, p[0x154 / 4] == 1 ? 3 : 4, slot);
		if (node78 && EntityType::IsParentOf(tTextBox, node78))
			static_cast<TextBox*>(node78)->SetTextSlotIndex((int)slot);

		uint32_t entry = p[0x3EC / 4];
		if (node78 && EntityType::IsParentOf(tTextBox, node78))
			static_cast<TextBox*>(node78)->SetTextSlotIndex((int)entry);
		EnableWord(thread, hud, p[0x78 / 4]);
		if (thread->HasCallStackRef())
			return;

		if (p[0x42C / 4] == 1 && p[0x430 / 4] != 0xC)
		{
			uint32_t v4b = 0, v37 = 0;
			PollWord869E80(settings, 0x4B, v4b);
			PollWord869E80(settings, 0x37, v37);
			uint32_t buf[4] = { v4b, v37, 0, 0 };
			Trig86A340(settings, 0x472, buf);
			if (thread->HasCallStackRef())
				return;
			uint32_t height = 0;
			PollSelf86A6A0(settings, 0xC4B, height);
			Trig86A340(settings, 0x473, &height);
			if (thread->HasCallStackRef())
				return;
		}
		else
		{
			if (p[0x30C / 4] == 0)
			{
				uint32_t v35 = 0, v36 = 0;
				PollWord869E80(settings, 0x35, v35);
				PollWord869E80(settings, 0x36, v36);
				uint32_t buf[4] = { v35, v36, 0, 1 };
				Trig86A340(settings, 0x472, buf);
				if (thread->HasCallStackRef())
					return;
				uint32_t height = 0;
				PollSelf86A6A0(settings, 0xC4B, height);
				Trig86A340(settings, 0x473, &height);
				if (thread->HasCallStackRef())
					return;
			}
			else
			{
				Trig86A340(settings, 0x471, nullptr);
				if (thread->HasCallStackRef())
					return;
				hud->_86B4B0(0xB3);
				p[0x30C / 4] = 0;
			}
			if (p[0x430 / 4] == 0xC)
			{
				hud->_86B4B0(0xF0);
				p[0x428 / 4] = 1;
			}
		}

		uint32_t handle = 0;
		PollWord869E80(settings, 0x2A, handle);
		if (settings)
			settings->_86B4B0(0x2A);
		{
			uint32_t elem = ListElem65(handle, 8);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, (int*)&elem);
			if (thread->HasCallStackRef())
				return;
		}

		hud->_86B4B0(0xB5);
		p[0x314 / 4] = 0;
		uint32_t target = 0;
		PollWord869E80(settings, 0x20, target);
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, (int*)&target);
			if (thread->HasCallStackRef())
				return;
		}

		if (p[0x12C / 4] == 1)
		{
			uint32_t box = 0;
			PollWord869E80(settings, 0x21, box);
			Node* const boxNode = WordNode(box);
			if (boxNode && EntityType::IsParentOf(tTextBox, boxNode))
				static_cast<TextBox*>(boxNode)->SetTextSlotIndex(0x150);
			uint32_t enable = 0;
			PollWord869E80(settings, 0x21, enable);
			{
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, (int*)&enable);
			}
		}
	}

	// Purpose: @6B1320: re-toggles the three-entry params+0x1DC/0x1E0
	// and (8-entry) params+0x1D4/0x1D8 node lists under CommonScriptNode
	// with journals 0x67/0x68 and 0x65/0x66. After the second list is
	// exhausted it disables the params+0x80 props 0x16..0x1E, then walks
	// the params+0x80 prop 0x2A list (journal 0x2A) and disables elements
	// 9..11. Every step bails out when the thread gains a callstack ref.
	static void Helper_6B1320(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		Node* const settings = WordNode(p[0x80 / 4]);

		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 0;
		do
		{
			hud->_86B4B0(0x67);
			if (ListElem65(p[0x1DC / 4], (int)p[0x43C / 4]) != 0)
			{
				hud->_86B4B0(0x67);
				uint32_t target = ListElem65(p[0x1DC / 4], (int)p[0x43C / 4]);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, (int*)&target);
				if (thread->HasCallStackRef())
					return;
				hud->_86B4B0(0x68);
				target = ListElem65(p[0x1E0 / 4], (int)p[0x43C / 4]);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, (int*)&target);
				if (thread->HasCallStackRef())
					return;
			}
			hud->_86B4B0(0xF5);
			p[0x43C / 4] += 1;
		} while ((int32_t)p[0x43C / 4] < 3);

		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 0;
		do
		{
			hud->_86B4B0(0x65);
			if (ListElem65(p[0x1D4 / 4], (int)p[0x43C / 4]) != 0)
			{
				hud->_86B4B0(0x65);
				uint32_t target = ListElem65(p[0x1D4 / 4], (int)p[0x43C / 4]);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, (int*)&target);
				if (thread->HasCallStackRef())
					return;
				hud->_86B4B0(0x66);
				target = ListElem65(p[0x1D8 / 4], (int)p[0x43C / 4]);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, (int*)&target);
				if (thread->HasCallStackRef())
					return;
			}
			hud->_86B4B0(0xF5);
			p[0x43C / 4] += 1;
			if ((int32_t)p[0x43C / 4] <= 8)
				continue;

			for (uint32_t prop = 0x16; prop <= 0x1E; ++prop)
			{
				uint32_t target = 0;
				PollWord869E80(settings, prop, target);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, (int*)&target);
				if (thread->HasCallStackRef())
					return;
			}
			hud->_86B4B0(0xF5);
			p[0x43C / 4] = 0;
			do
			{
				uint32_t handle = 0;
				PollWord869E80(settings, 0x2A, handle);
				if (settings)
					settings->_86B4B0(0x2A);
				uint32_t target = ListElem65(handle, (int)p[0x43C / 4] + 9);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, (int*)&target);
				if (thread->HasCallStackRef())
					return;
				hud->_86B4B0(0xF5);
				p[0x43C / 4] += 1;
			} while ((int32_t)p[0x43C / 4] < 3);
			return;
		} while (true);
	}

	// Purpose: @6BA120: first disables every params+0x88 node (journal
	// 0x12 around each) under CommonScriptNode, then walks params+0xB4:
	// journals 0x12/0x1D, sets the params+0x88 text slot from the
	// params+0xB4 element's prop 0x19, journals 0x12/0x1C, repositions the
	// params+0x88 node to {470, params+0xB0 element y + 6, 0, 0}, journals
	// 0x12 and enables the params+0x88 node. Bails whenever the thread
	// gains a callstack ref.
	static void Helper_6BA120(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 0;
		hud->_86B4B0(0x12);
		int count = ListCount65(p[0x88 / 4]);
		while ((int32_t)p[0x43C / 4] <= count - 1)
		{
			hud->_86B4B0(0x12);
			uint32_t target = ListElem65(p[0x88 / 4], (int)p[0x43C / 4]);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, (int*)&target);
			if (thread->HasCallStackRef())
				return;
			hud->_86B4B0(0xF5);
			p[0x43C / 4] += 1;
			hud->_86B4B0(0x12);
			count = ListCount65(p[0x88 / 4]);
		}

		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 0;
		hud->_86B4B0(0x1D);
		count = ListCount65(p[0xB4 / 4]);
		while ((int32_t)p[0x43C / 4] <= count - 1)
		{
			hud->_86B4B0(0x12);
			hud->_86B4B0(0x1D);
			Node* const elemB4 =
				(Node*)(uintptr_t)ListElem65(p[0xB4 / 4], (int)p[0x43C / 4]);
			uint32_t slot = 0;
			PollWord869E80(elemB4, 0x19, slot);
			Node* const elem88 =
				(Node*)(uintptr_t)ListElem65(p[0x88 / 4], (int)p[0x43C / 4]);
			if (elem88 && EntityType::IsParentOf(tTextBox, elem88))
				static_cast<TextBox*>(elem88)->SetTextSlotIndex((int)slot);
			hud->_86B4B0(0x12);
			hud->_86B4B0(0x1C);
			Vector4f pos;
			Node* const elemB0 =
				(Node*)(uintptr_t)ListElem65(p[0xB0 / 4], (int)p[0x43C / 4]);
			if (elemB0)
				elemB0->GetPos(pos);
			const Vector4f dest(470.0f, pos.y + 6.0f, 0.0f, 0.0f);
			if (elem88)
				elem88->SetPos(dest);
			hud->_86B4B0(0x12);
			uint32_t target = ListElem65(p[0x88 / 4], (int)p[0x43C / 4]);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, (int*)&target);
			if (thread->HasCallStackRef())
				return;
			hud->_86B4B0(0xF5);
			p[0x43C / 4] += 1;
			hud->_86B4B0(0x1D);
			count = ListCount65(p[0xB4 / 4]);
		}
	}

	// Purpose: @6B2130: disables the entry nodes of the params+0x194
	// record list (fields +4 and +0xC of every record) through the
	// @62E140 flag helper under CommonScriptNode, then params+0x1AC/
	// +0x1B0 and the six polled property nodes 0x19..0x1E of
	// params+0x80. The native body is duplicated for the
	// params+0x174==2 && params+0x14C!=0 case, but both copies run the
	// same disable sequence in the same order, so one loop serves.
	static void Helper_6B2130(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		auto* list = (std::vector<char>*)(uintptr_t)p[0x194 / 4];
		const int32_t count = (int32_t)ParamWord(CommonScriptNode, 0x2AC);
		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 0;
		if (count >= 1)
		{
			do
			{
				hud->_86B4B0(0x55);
				DisableWord(thread, hud, RecordWord(list, p[0x43C / 4], 4));
				if (thread->HasCallStackRef())
					return;
				hud->_86B4B0(0x55);
				DisableWord(thread, hud, RecordWord(list, p[0x43C / 4], 0xC));
				if (thread->HasCallStackRef())
					return;
				hud->_86B4B0(0xF5);
				p[0x43C / 4] += 1;
			} while ((int32_t)p[0x43C / 4] <= count - 1);
		}
		DisableWord(thread, hud, p[0x1AC / 4]);
		if (thread->HasCallStackRef())
			return;
		DisableWord(thread, hud, p[0x1B0 / 4]);
		if (thread->HasCallStackRef())
			return;
		for (uint32_t property = 0x19; property <= 0x1E; ++property)
		{
			uint32_t poll = 0;
			PollWord869E80(ParamNode(hud, 0x80), property, poll);
			DisableWord(thread, hud, poll);
			if (thread->HasCallStackRef())
				return;
		}
	}

	// Purpose: @6B1260: disables the +4 node of every params+0x178
	// page record, one per CommonScriptNode params+0x2A4 entry
	// (journal 0x4E around each), under CommonScriptNode.
	static void Helper_6B1260(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		auto* list = (std::vector<char>*)(uintptr_t)p[0x178 / 4];
		const int32_t count = (int32_t)ParamWord(CommonScriptNode, 0x2A4);
		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 0;
		if (count >= 1)
		{
			do
			{
				hud->_86B4B0(0x4E);
				DisableWord(thread, hud, RecordWord(list, p[0x43C / 4], 4));
				if (thread->HasCallStackRef())
					return;
				hud->_86B4B0(0xF5);
				p[0x43C / 4] += 1;
			} while ((int32_t)p[0x43C / 4] <= count - 1);
		}
	}

	// Purpose: @6B2530: disables every node of the params+0xB0 script
	// list (journal 0x1C around each), under CommonScriptNode.
	// The loop bound is the list size; native divides the vector end
	// (+8) by the element size instead.
	static void Helper_6B2530(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		auto* list = (std::vector<char>*)(uintptr_t)p[0xB0 / 4];
		const int32_t count = list ? (int32_t)(list->size() / sizeof(Node*)) : 0;
		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 0;
		hud->_86B4B0(0x1C);
		while ((int32_t)p[0x43C / 4] <= count - 1)
		{
			hud->_86B4B0(0x1C);
			DisableWord(thread, hud, ListNodeWord(list, p[0x43C / 4]));
			if (thread->HasCallStackRef())
				return;
			hud->_86B4B0(0xF5);
			p[0x43C / 4] += 1;
			hud->_86B4B0(0x1C);
		}
	}

	// Purpose: @6B4B80: tears down the params+0x240 entry list: for
	// every element journal 0x80, clear the HUD text slot
	// (SetTextSlotIndex(0) @60FA50) and disable the element node under
	// CommonScriptNode.
	static void Helper_6B4B80(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		auto* list = (std::vector<char>*)(uintptr_t)p[0x240 / 4];
		const int32_t count = list ? (int32_t)(list->size() / sizeof(Node*)) : 0;
		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 0;
		hud->_86B4B0(0x80);
		while ((int32_t)p[0x43C / 4] <= count - 1)
		{
			hud->_86B4B0(0x80);
			if (EntityType::IsParentOf(tTextBox, hud))
				static_cast<TextBox*>(hud)->SetTextSlotIndex(0);
			hud->_86B4B0(0x80);
			DisableWord(thread, hud, ListNodeWord(list, p[0x43C / 4]));
			if (thread->HasCallStackRef())
				return;
			hud->_86B4B0(0xF5);
			p[0x43C / 4] += 1;
			hud->_86B4B0(0x80);
		}
	}

	// Purpose: @6B4CB0: rebuilds the Objective/tic page rows. It walks
	// the page list at Cache+0x25C params+0x1C (element polled with
	// 0xB43, field +0x40), and for each page with a tic it resolves the
	// "tic%i"/"Objective%i" children under params+0x58, toggles them,
	// fills the Objective text slot from the page and lays the row out
	// on the params+0x270 cursor (advancing by the box height + 15),
	// positioning the tic node when the page prop 0x280 is 2. Stages 2
	// and 3 repeat the block for the next index and for the trailing
	// rows; the remainder is cleared by an Objective/tic sweep.
	static void Helper_6B4CB0(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		Node* const finder = WordNode(p[0x58 / 4]);
		Node* const cache25C = Cache25CNode();
		uint32_t pageIndex = 0;
		PollWord869E80(cache25C, 0xB43, pageIndex);
		const uint32_t sourceElem = ListElem(290, ParamWord(cache25C, 0x1C), (int)pageIndex);
		const uint32_t pageList = sourceElem
			? *(const uint32_t*)((const char*)(uintptr_t)sourceElem + 0x40) : 0;
		Vector4f cursor(87.f, 220.f, 0.f, 0.f);
		Node* lastPage = nullptr;

		auto findNode = [&](const char* name) -> Node* {
			return (finder && name) ? finder->FindNode(name) : nullptr;
		};
		auto layout = [&](Node* box, Node* tic) -> bool {
			if (!box)
				return true;
			box->SetPos(cursor);
			SetBoxTextColor(box, 0.f, 0.f, 0.f, 0.f);
			Vector4f size;
			static_cast<TextBox*>(box)->GetActualBoxSize(size);
			cursor.y += size.y + 15.f;
			uint32_t prop = 0;
			PollSelf86A6A0(box, 0x280, prop);
			if (prop == 2 && tic)
			{
				Vector4f a, b;
				tic->GetPos(a);
				tic->GetPos(b);
				tic->SetPos(Vector4f(a.x - 18.f, b.y - 2.f, 1.f, 0.f));
				EnableWord(thread, hud, (uint32_t)(uintptr_t)tic);
				if (thread->HasCallStackRef())
					return false;
			}
			return true;
		};

		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 1;
		for (int pageSlot = 0; pageSlot < ListCount65(pageList); ++pageSlot)
		{
			Node* const page = WordNode(ListElem65(pageList, pageSlot));
			lastPage = page;
			uint32_t hasTic = 0;
			PollWord869E80(page, 0xF6, hasTic);
			if (hasTic == 0 && p[0x2F4 / 4] == 0)
				continue;

			const int index = (int)p[0x43C / 4];
			uint32_t name = FormatIntName_485E20("tic%i", index);
			Node* tic = findNode((const char*)(uintptr_t)name);
			ReleaseFormatted_4778D0(name);
			if (tic)
			{
				DisableWord(thread, hud, (uint32_t)(uintptr_t)tic);
				if (thread->HasCallStackRef())
					return;
			}
			name = FormatIntName_485E20("Objective%i", index);
			Node* objective = findNode((const char*)(uintptr_t)name);
			ReleaseFormatted_4778D0(name);
			if (objective)
			{
				EnableWord(thread, hud, (uint32_t)(uintptr_t)objective);
				if (thread->HasCallStackRef())
					return;
				uint32_t cacheWord = CacheWord(0x2F0);
				TrigScript86A2B0(tic, 0x48, 0xD3, (const uint8_t*)&cacheWord);
				if (thread->HasCallStackRef())
					return;
				uint32_t slot = 0;
				PollWord869E80(page, 0, slot);
				if (EntityType::IsParentOf(tTextBox, objective))
					static_cast<TextBox*>(objective)->SetTextSlotIndex((int)slot);
				if (!layout(objective, tic))
					return;
			}

			p[0x43C / 4] += 1;
			uint32_t pageProp2 = 0, objectiveProp = 0;
			PollWord869E80(page, 2, pageProp2);
			PollSelf86A6A0(objective, 0x280, objectiveProp);
			if (pageProp2 != 0 && objectiveProp != 2)
			{
				const int next = (int)p[0x43C / 4];
				name = FormatIntName_485E20("tic%i", next);
				tic = findNode((const char*)(uintptr_t)name);
				ReleaseFormatted_4778D0(name);
				if (tic)
				{
					DisableWord(thread, hud, (uint32_t)(uintptr_t)tic);
					if (thread->HasCallStackRef())
						return;
				}
				name = FormatIntName_485E20("Objective%i", next);
				objective = findNode((const char*)(uintptr_t)name);
				ReleaseFormatted_4778D0(name);
				if (objective)
				{
					EnableWord(thread, hud, (uint32_t)(uintptr_t)objective);
					if (thread->HasCallStackRef())
						return;
					uint32_t cacheWord = CacheWord(0x2F0);
					TrigScript86A2B0(tic, 0x48, 0xD3, (const uint8_t*)&cacheWord);
					if (thread->HasCallStackRef())
						return;
					uint32_t value = 0;
					PollWord869E80(page, 6, value);
					uint32_t formatted = FormatIntName_485E20("%i", (int)value);
					uint32_t sendArgs[2] = { 0, formatted };
					TrigScript86A2B0(tic, 0x46, 0xD1, (const uint8_t*)sendArgs);
					ReleaseFormatted_4778D0(formatted);
					PollWord869E80(page, 7, value);
					formatted = FormatIntName_485E20("%i", (int)value);
					sendArgs[0] = 1;
					sendArgs[1] = formatted;
					TrigScript86A2B0(tic, 0x46, 0xD1, (const uint8_t*)sendArgs);
					ReleaseFormatted_4778D0(formatted);
					uint32_t slot = 0;
					PollWord869E80(page, 4, slot);
					if (EntityType::IsParentOf(tTextBox, objective))
						static_cast<TextBox*>(objective)->SetTextSlotIndex((int)slot);
					if (!layout(objective, tic))
						return;
				}
			}
		}

		uint32_t prop8 = 0, prop1B = 0;
		PollWord869E80(lastPage, 8, prop8);
		PollWord869E80(lastPage, 0x1B, prop1B);
		if ((int32_t)p[0x43C / 4] < 9 && prop8 == 1 && prop1B == 0)
		{
			const int index = (int)p[0x43C / 4];
			uint32_t name = FormatIntName_485E20("tic%i", index);
			Node* tic = findNode((const char*)(uintptr_t)name);
			ReleaseFormatted_4778D0(name);
			if (tic)
			{
				DisableWord(thread, hud, (uint32_t)(uintptr_t)tic);
				if (thread->HasCallStackRef())
					return;
			}
			name = FormatIntName_485E20("Objective%i", index);
			Node* objective = findNode((const char*)(uintptr_t)name);
			ReleaseFormatted_4778D0(name);
			if (objective)
			{
				EnableWord(thread, hud, (uint32_t)(uintptr_t)objective);
				if (thread->HasCallStackRef())
					return;
				uint32_t cacheWord = CacheWord(0x2F0);
				TrigScript86A2B0(tic, 0x48, 0xD3, (const uint8_t*)&cacheWord);
				if (thread->HasCallStackRef())
					return;
				uint32_t value = 0;
				PollWord869E80(lastPage, 0x16, value);
				const uint32_t formatted = FormatIntName_485E20("%i", (int)value);
				uint32_t sendArgs[2] = { 0, formatted };
				TrigScript86A2B0(tic, 0x46, 0xD1, (const uint8_t*)sendArgs);
				ReleaseFormatted_4778D0(formatted);
				uint32_t slot = 0;
				PollWord869E80(lastPage, 0x3C, slot);
				if (EntityType::IsParentOf(tTextBox, objective))
					static_cast<TextBox*>(objective)->SetTextSlotIndex((int)slot);
				if (!layout(objective, tic))
					return;
			}
		}

		for (int i = (int)p[0x43C / 4]; i < 9; ++i)
		{
			uint32_t name = FormatIntName_485E20("Objective%i", i);
			if (Node* const objective = findNode((const char*)(uintptr_t)name))
			{
				uint32_t empty[2] = { 0, (uint32_t)(uintptr_t)"" };
				TrigScript86A2B0(objective, 0x46, 0xD1, (const uint8_t*)empty);
				if (thread->HasCallStackRef())
					return;
				empty[0] = 1;
				TrigScript86A2B0(objective, 0x46, 0xD1, (const uint8_t*)empty);
				if (thread->HasCallStackRef())
					return;
				if (EntityType::IsParentOf(tTextBox, objective))
					static_cast<TextBox*>(objective)->SetTextSlotIndex(0);
			}
			ReleaseFormatted_4778D0(name);
			name = FormatIntName_485E20("tic%i", i);
			if (Node* const ticNode = findNode((const char*)(uintptr_t)name))
			{
				DisableWord(thread, hud, (uint32_t)(uintptr_t)ticNode);
				if (thread->HasCallStackRef())
					return;
			}
			ReleaseFormatted_4778D0(name);
		}
	}

	// Purpose: @6B9B00: sizes the params+0x178 page sprites. For each
	// page record (journal 0x4E) it takes the record's sprite size and
	// the params+0x70 selection size, then sets the sprite to
	// {selection.x - 10, sprite.y, sprite.z, 0} and enables it under
	// CommonScriptNode; finally tears down the params+0xB0 script list
	// (@6B2530).
	static void Helper_6B9B00(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		auto* pages = (std::vector<char>*)(uintptr_t)p[0x178 / 4];
		Node* const selection = WordNode(p[0x70 / 4]);
		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 0;
		while ((int32_t)p[0x43C / 4] <= (int32_t)p[0x248 / 4] - 1)
		{
			hud->_86B4B0(0x4E);
			hud->_86B4B0(0x4E);
			Node* const sprite = WordNode(RecordWord(pages, p[0x43C / 4], 4));
			Vector4f spriteSize, selectionSize;
			if (sprite)
				static_cast<Sprite*>(sprite)->GetSpriteSize(spriteSize);
			if (selection)
				static_cast<Sprite*>(selection)->GetSpriteSize(selectionSize);
			if (sprite)
				static_cast<Sprite*>(sprite)->SetSpriteSize(
					Vector4f(selectionSize.x - 10.f, spriteSize.y, spriteSize.z, 0.f));
			hud->_86B4B0(0x4E);
			uint32_t target = RecordWord(pages, p[0x43C / 4], 4);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, (int*)&target);
			if (thread->HasCallStackRef())
				return;
			hud->_86B4B0(0xF5);
			p[0x43C / 4] += 1;
		}
		ScriptThread::CurrentScriptNode = hud;
		Helper_6B2530(thread, nullptr);
	}

	// Purpose: @6B9D00: clears the text slot of every params+0x178
	// page record's +4 text box (SetTextSlotIndex(0)), journal 0x4E
	// around each, for CommonScriptNode params+0x2A4 entries.
	static void Helper_6B9D00(ScriptThread*, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		auto* pages = (std::vector<char>*)(uintptr_t)p[0x178 / 4];
		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 0;
		const int32_t count = (int32_t)ParamWord(CommonScriptNode, 0x2A4);
		while ((int32_t)p[0x43C / 4] <= count - 1)
		{
			hud->_86B4B0(0x4E);
			Node* const box = WordNode(RecordWord(pages, p[0x43C / 4], 4));
			if (box && EntityType::IsParentOf(tTextBox, box))
				static_cast<TextBox*>(box)->SetTextSlotIndex(0);
			hud->_86B4B0(0xF5);
			p[0x43C / 4] += 1;
		}
	}

	// Purpose: @6BC580: page setup shared by @6C43E0/@6D3A30. It reads
	// the Cache+0x25C index (params+0x38), resolves that params+0x1C
	// record's +0x10 node, polls its prop 8 into params+0x154, and
	// either clears params+0x14C or copies the +0x48 word when the
	// polled control ids say the page is active. It then fills
	// params+0x140/0x144/0x148 from the Cache+0x45C list at props
	// 0xD/0x11/0x14 and runs the page teardown/refresh chain
	// (@6B4B80, @6B9960, @6B1260, @6B9D00, @6B1320, @6B2130,
	// @6B2530) with Trig(0x472/0x473/0x474/0x475) around it.
	static void Helper_6BC580(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		Node* const cache25C = Cache25CNode();
		Node* const menu98 = WordNode(p[0x98 / 4]);
		Node* const menu80 = WordNode(p[0x80 / 4]);
		auto elem290 = [&](uint32_t listWord, int index) -> uint32_t {
			DataType* const type = (DataType*)GlobalScriptsArray[290];
			if (!listWord || !type)
				return 0;
			const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
			if (!mid)
				return 0;
			const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
			if (!base)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)type + 0x24);
			return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
		};

		hud->_86B4B0(0x44);
		p[0x150 / 4] = ParamWord(cache25C, 0x38);
		if ((int32_t)p[0x150 / 4] >= 0)
		{
			const uint32_t list25C = ParamWord(cache25C, 0x1C);
			cache25C->_86B4B0(4);
			hud->_86B4B0(0x3F);
			const uint32_t record = elem290(list25C, (int)p[0x150 / 4]);
			p[0x13C / 4] = record ? *(const uint32_t*)((const char*)(uintptr_t)record + 0x10) : 0;
			if (p[0x174 / 4] == 5)
				cache25C->_86B4B0(4);
			Node* const entry = WordNode(p[0x13C / 4]);
			uint32_t value = 0;
			PollWord869E80(entry, 8, value);
			hud->_86B4B0(0x45);
			p[0x154 / 4] = value;
			PollWord869E80(entry, 8, value);
			bool active = false;
			if (value == 2)
			{
				active = true;
			}
			else
			{
				Node* const common84 = WordNode(ParamWord(CommonScriptNode, 0x84));
				Node* const box58 = ParamNode(common84, 0x58);
				uint32_t prop = 0;
				PollSelf86A6A0(box58, 0xA7A, prop);
				if (prop == 0x1C)
				{
					active = true;
				}
				else if (ParamWord(ParamNode(common84, 0x48), 0x6C) == 0x13)
				{
					active = true;
				}
				else
				{
					uint32_t scaleA = 0, scaleB = 0;
					PollSelf86A6A0(box58, 0x618, scaleA);
					PollSelf86A6A0(box58, 0x619, scaleB);
					if (*(const float*)&scaleB <= *(const float*)&scaleA)
						active = true;
				}
			}
			hud->_86B4B0(0x43);
			p[0x14C / 4] = active ? 0 : ParamWord(cache25C, 0x48);

			CacheScriptNode->_86B4B0(0xF7);
			uint32_t index = 0;
			PollWord869E80(entry, 0xD, index);
			hud->_86B4B0(0x40);
			p[0x140 / 4] = ListElem65(CacheWord(0x45C), (int)index);
			CacheScriptNode->_86B4B0(0xF7);
			PollWord869E80(entry, 0x11, index);
			hud->_86B4B0(0x41);
			p[0x144 / 4] = ListElem65(CacheWord(0x45C), (int)index);
			CacheScriptNode->_86B4B0(0xF7);
			PollWord869E80(entry, 0x14, index);
			hud->_86B4B0(0x42);
			p[0x148 / 4] = ListElem65(CacheWord(0x45C), (int)index);
		}

		uint32_t pollWord = 0;
		PollWord869E80(menu80, 0x27, pollWord);
		uint32_t cacheWord = CacheWord(0x2D4);
		TrigScript86A2B0(WordNode(CacheWord(0x274)), 0x48, 0xD3, (const uint8_t*)&cacheWord);
		if (thread->HasCallStackRef())
			return;
		PollWord869E80(menu80, 0x28, pollWord);
		cacheWord = CacheWord(0x2D4);
		TrigScript86A2B0(WordNode(CacheWord(0x274)), 0x48, 0xD3, (const uint8_t*)&cacheWord);
		if (thread->HasCallStackRef())
			return;
		AddProp869EA0(menu80, 0x26, 0);
		Trig86A340(menu80, 0x474, nullptr);
		if (thread->HasCallStackRef())
			return;
		ScriptThread::CurrentScriptNode = hud;
		Helper_6B4B80(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		Trig86A340(menu80, 0x46A, nullptr);
		if (thread->HasCallStackRef())
			return;
		Trig86A340(menu80, 0x46C, nullptr);
		if (thread->HasCallStackRef())
			return;
		ScriptThread::CurrentScriptNode = hud;
		Helper_6B9960(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		ScriptThread::CurrentScriptNode = hud;
		Helper_6B1260(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		ScriptThread::CurrentScriptNode = hud;
		Helper_6B9D00(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		Trig86A340(menu80, 0x475, nullptr);
		if (thread->HasCallStackRef())
			return;
		ScriptThread::CurrentScriptNode = hud;
		Helper_6B1320(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		ScriptThread::CurrentScriptNode = hud;
		Helper_6B2130(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		ScriptThread::CurrentScriptNode = hud;
		Helper_6B2530(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		uint32_t zero[4] = { 0, 0, 0, 0 };
		Trig86A340(menu80, 0x472, zero);
		if (thread->HasCallStackRef())
			return;
		uint32_t neg = 0xC2C80000; // -100.0f
		Trig86A340(menu80, 0x473, &neg);
	}

	// Purpose: @6B0F80: clears the whole HUD menu latch/journal set
	// (one journal per word), blanks the text of the params+0x194
	// entry [3] text box, then AddProp 0x26 = 0 and Trig(0x474).
	static void Helper_6B0F80(ScriptThread*, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		auto clear = [&](uint32_t journal, unsigned byteOffset, uint32_t value = 0) {
			hud->_86B4B0(journal);
			p[byteOffset / 4] = value;
		};
		clear(0x83, 0x24C);
		clear(0x8B, 0x26C);
		clear(0x88, 0x260);
		clear(0x87, 0x25C);
		clear(0x89, 0x264);
		clear(0x8A, 0x268);
		clear(0x85, 0x254);
		clear(0x86, 0x258);
		clear(0x96, 0x298);
		clear(0x97, 0x29C);
		clear(0x98, 0x2A0);
		clear(0x99, 0x2A4);
		clear(0x0B, 0x6C);
		clear(0x93, 0x28C);
		clear(0x90, 0x280);
		clear(0x91, 0x284);
		clear(0x92, 0x288);
		clear(0xA0, 0x2C0);
		clear(0xA1, 0x2C4);
		clear(0xA2, 0x2C8);
		clear(0x47, 0x15C);
		clear(0x95, 0x294);
		clear(0xA4, 0x2D0);
		clear(0xAA, 0x2E8);
		clear(0xEE, 0x420);
		clear(0xEF, 0x424);
		clear(0xF0, 0x428);
		clear(0xF1, 0x42C);
		clear(0x9A, 0x2A8);
		clear(0x9D, 0x2B4);
		clear(0x3B, 0x12C);
		clear(0xF2, 0x430, 0xFFFFFFFF);
		clear(0x23, 0xCC);
		clear(0x53, 0x18C);
		clear(0x84, 0x250);
		hud->_86B4B0(0x55);
		{
			auto* list = (std::vector<char>*)(uintptr_t)p[0x194 / 4];
			Node* const box = WordNode(RecordWord(list, 3, 0xC));
			if (box && EntityType::IsParentOf(tTextBox, box))
				static_cast<TextBox*>(box)->SetText("");
		}
		AddProp869EA0(hud, 0x26, 0);
		Trig86A340(hud, 0x474, nullptr);
	}

	// Purpose: "%i"-style formatter (@0x485E20): snprintf into an
	// owned new char[] copy, released with ReleaseFormatted_4778D0.
	static uint32_t FormatIntName_485E20(const char* fmt, int value)
	{
		char tmp[64] = {};
		std::snprintf(tmp, sizeof(tmp), fmt, value);
		char* const copy = new char[std::strlen(tmp) + 1];
		std::strcpy(copy, tmp);
		return (uint32_t)(uintptr_t)copy;
	}

	// Purpose: release a FormatIntName_485E20 owned string (native
	// @0x4778D0 ReleaseMemory call).
	static void ReleaseFormatted_4778D0(uint32_t word)
	{
		if (word)
			delete[] (char*)(uintptr_t)word;
	}

	// Purpose: @6B9960: walks definition slots 1..8. For each
	// "Objective%i" child found under the HUD it sends (0x46,0xD1)
	// with {0,""} then {1,""} and clears the HUD text slot; for each
	// "tic%i" child found it disables that node under
	// CommonScriptNode. Both formatted names are owned strings freed
	// at the end of their step.
	static void Helper_6B9960(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		uint32_t objectiveName = 0;
		uint32_t ticName = 0;
		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 1;
		do
		{
			ReleaseFormatted_4778D0(objectiveName);
			objectiveName = FormatIntName_485E20("Objective%i", (int)p[0x43C / 4]);
			Node* const objective = hud->FindNode((const char*)(uintptr_t)objectiveName);
			if (thread->HasCallStackRef())
				break;
			if (objective)
			{
				uint32_t buf[2] = { 0, (uint32_t)(uintptr_t)"" };
				hud->TriggerScript(0x46, 0xD1, (const uint8_t*)buf);
				if (thread->HasCallStackRef())
					break;
				uint32_t buf2[2] = { 1, (uint32_t)(uintptr_t)"" };
				hud->TriggerScript(0x46, 0xD1, (const uint8_t*)buf2);
				if (thread->HasCallStackRef())
					break;
				if (EntityType::IsParentOf(tTextBox, hud))
					static_cast<TextBox*>(hud)->SetTextSlotIndex(0);
			}
			ReleaseFormatted_4778D0(ticName);
			ticName = FormatIntName_485E20("tic%i", (int)p[0x43C / 4]);
			Node* const tic = hud->FindNode((const char*)(uintptr_t)ticName);
			if (thread->HasCallStackRef())
				break;
			if (tic)
			{
				uint32_t word = (uint32_t)(uintptr_t)tic;
				DisableWord(thread, hud, word);
				if (thread->HasCallStackRef())
					break;
			}
			hud->_86B4B0(0xF5);
			p[0x43C / 4] += 1;
		} while ((int32_t)p[0x43C / 4] < 9);
		ReleaseFormatted_4778D0(objectiveName);
		ReleaseFormatted_4778D0(ticName);
	}

	// Purpose: @6B9FD0: one pass over the params+0xB4 script list:
	// journal 0x1D, send 0x212, poll prop 0x19 and set it as the HUD
	// text slot, then advance the params+0x43C cursor.
	static void Helper_6B9FD0(ScriptThread* thread, int*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		auto* list = (std::vector<char>*)(uintptr_t)p[0xB4 / 4];
		const int32_t count = list ? (int32_t)(list->size() / sizeof(Node*)) : 0;
		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 0;
		hud->_86B4B0(0x1D);
		while ((int32_t)p[0x43C / 4] <= count - 1)
		{
			hud->_86B4B0(0x1D);
			uint32_t zero = 0;
			Trig86A340(hud, 0x212, &zero);
			if (thread->HasCallStackRef())
				return;
			hud->_86B4B0(0x12);
			hud->_86B4B0(0x1D);
			uint32_t slot = 0;
			PollWord869E80(hud, 0x19, slot);
			if (EntityType::IsParentOf(tTextBox, hud))
				static_cast<TextBox*>(hud)->SetTextSlotIndex((int)slot);
			hud->_86B4B0(0xF5);
			p[0x43C / 4] += 1;
			hud->_86B4B0(0x1D);
		}
	}

	// Purpose: @6C8D00: page setup/resolver for the intermission menu
	// (extent 0x6C8D00-0x6C9B16). The second argument is a two-word
	// in/out buffer {result, mode}: `mode` selects which page is shown
	// (negative and out-of-range modes are rejected), `result` is set to
	// 1 on success and 0 on every early bail.
	// Flow: disable every params+0xB0 row box; per mode clear the
	// params+0x80 prop 0x2E/0x2F sub-list and enable its elements (other
	// modes send 0x48/0xD3 to every row with the params+0x2D4 word), then
	// re-send 0x48/0xD3 with params+0x2E4 for modes 0/1; clear
	// params+0xB4 and walk the params+0xB8 page node's children
	// (m_FirstChild/m_NextSibling), accepting up to params+0xDC/0xE0
	// (else 0x3E7) of them by property id params+0xD4 (cache), prop
	// 1 == 1, the params+0x398 filtered props 0x1D/0x1E and prop 6 (0x13
	// rows need the "session_no_autosave" session variable unset). Each
	// accepted row is pushed into params+0xB4, its prop 3 becomes the row
	// box text slot and the box is enabled. Finally it refills
	// params+0xC4/0xCC/0xD0/0xD8, styles the params+0x70 box and page
	// arrows (0x472/0x473 sends), re-slots the rows, sets params+0xD4 =
	// mode and params+0x28C = 1, and re-runs @6C5FE0.
	static void Helper_6C8D00(ScriptThread* thread, int* out)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters || !out)
			return;
		uint32_t* const p = hud->m_Parameters;
		Node* const settings80 = WordNode(p[0x80 / 4]);
		Node* const selection = WordNode(p[0x70 / 4]);
		const auto journal = [&](uint32_t id) { hud->_86B4B0(id); };
		const auto elem65 = [&](unsigned listOffset, int index) -> uint32_t {
			return ListElem65(p[listOffset / 4], index);
		};
		const auto elemNode65 = [&](unsigned listOffset, int index) -> Node* {
			return WordNode(elem65(listOffset, index));
		};
		const auto poll80 = [&](uint32_t propId, uint32_t& word) {
			PollWord869E80(settings80, propId, word);
			if (settings80)
				settings80->_86B4B0(propId);
		};
		const auto listClear = [&](unsigned listOffset) {
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (!listType)
				return;
			int* pp[1] = { (int*)&p[listOffset / 4] };
			listType->PerformOperation(3, pp);
		};
		const auto listPushBack = [&](unsigned listOffset, uint32_t value) {
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (!listType)
				return;
			// Port op9 convention: element words inline at p[0], the
			// handle word pointer at p[1] (ListType.cpp case 9).
			int* pp[2] = { (int*)(uintptr_t)value, (int*)&p[listOffset / 4] };
			listType->PerformOperation(9, pp);
		};
		const auto disableListElement = [&](unsigned listOffset, int index) {
			DisableWord(thread, hud, elem65(listOffset, index));
		};
		const auto enableListElement = [&](unsigned listOffset, int index) {
			EnableWord(thread, hud, elem65(listOffset, index));
		};

		uint32_t count = 0;

		// @6C8D15: disable every params+0xB0 row box.
		journal(0xF5);
		p[0x43C / 4] = 0;
		journal(0x1C);
		while ((int32_t)p[0x43C / 4] <= ListCount65(p[0xB0 / 4]) - 1)
		{
			journal(0x1C);
			disableListElement(0xB0, (int)p[0x43C / 4]);
			if (thread->HasCallStackRef())
				return;
			journal(0xF5);
			p[0x43C / 4] += 1;
			journal(0x1C);
		}

		// @6C8DEC: mode-specific entry-list pass (limits params+0xDC/0xE0).
		uint32_t limit = 0;
		if (out[1] == 0 || out[1] == 1)
		{
			const uint32_t propId = out[1] == 0 ? 0x2E : 0x2F;
			limit = out[1] == 0 ? p[0xDC / 4] : p[0xE0 / 4];
			journal(0xF5);
			p[0x43C / 4] = 0;
			uint32_t handle = 0;
			poll80(propId, handle);
			while ((int32_t)p[0x43C / 4] <= ListCount65(handle) - 1)
			{
				poll80(propId, handle);
				EnableWord(thread, hud, ListElem65(handle, (int)p[0x43C / 4]));
				if (thread->HasCallStackRef())
					return;
				journal(0xF5);
				p[0x43C / 4] += 1;
				poll80(propId, handle);
			}
		}
		else
		{
			limit = 0x3E7;
			journal(0xF5);
			p[0x43C / 4] = 0;
			journal(0x1C);
			while ((int32_t)p[0x43C / 4] <= ListCount65(p[0xB0 / 4]) - 1)
			{
				journal(0x1C);
				uint32_t word = CacheWord(0x2D4);
				TrigScript86A2B0(elemNode65(0xB0, (int)p[0x43C / 4]), 0x48, 0xD3, (const uint8_t*)&word);
				if (thread->HasCallStackRef())
					return;
				journal(0xF5);
				p[0x43C / 4] += 1;
				journal(0x1C);
			}
		}

		// @6C8F15: modes 0/1 re-send 0x48/0xD3 with the params+0x2E4 word.
		if (out[1] == 0 || out[1] == 1)
		{
			journal(0xF5);
			p[0x43C / 4] = 0;
			journal(0x1C);
			while ((int32_t)p[0x43C / 4] <= ListCount65(p[0xB0 / 4]) - 1)
			{
				journal(0x1C);
				uint32_t word = CacheWord(0x2E4);
				TrigScript86A2B0(elemNode65(0xB0, (int)p[0x43C / 4]), 0x48, 0xD3, (const uint8_t*)&word);
				if (thread->HasCallStackRef())
					return;
				journal(0xF5);
				p[0x43C / 4] += 1;
				journal(0x1C);
			}
		}

		// @6C91E1: page child walk.
		journal(0x1E);
		if (out[1] < 0 || ListCount65(p[0xB8 / 4]) <= out[1])
		{
			out[0] = 0;
			return;
		}
		journal(0x1D);
		listClear(0xB4);
		journal(0x1E);
		Node* const pageNode = elemNode65(0xB8, out[1]);
		Node* child = pageNode ? pageNode->m_FirstChild : nullptr;   // native [page+0x44]
		while (child != nullptr && (int32_t)count < (int32_t)limit)
		{
			uint32_t hasProperty = 0;
			{
				int args[2] = { 0, (int)CacheWord(0xD4) };
				child->HasPropertyId(args);
				hasProperty = (uint32_t)args[0];
			}
			if (hasProperty)
			{
				uint32_t prop = 0;
				bool accept = false;
				PollWord869E80(child, 1, prop);
				if (prop == 1)
				{
					bool skip = false;
					PollWord869E80(child, 0x1D, prop);
					if (p[0x398 / 4] == 0 && prop == 1)
						skip = true;
					if (!skip)
					{
						PollWord869E80(child, 0x1E, prop);
						if (p[0x398 / 4] == 1 && prop == 1)
							skip = true;
					}
					if (!skip)
					{
						PollWord869E80(child, 6, prop);
						if (prop == 0x13)
						{
							int args[2] = { 0, (int)(uintptr_t)"session_no_autosave" };
							if (tBuiltin)
								tBuiltin->GetSessionVariableTruth(args);
							accept = args[0] != 1;
						}
						else
							accept = true;
					}
				}
				if (accept)
				{
					journal(0x1D);
					listPushBack(0xB4, (uint32_t)(uintptr_t)child);
					if ((int32_t)count < (int32_t)p[0xC8 / 4])
					{
						uint32_t slot = 0;
						journal(0x1C);
						PollWord869E80(child, 3, slot);
						Node* const box = elemNode65(0xB0, (int)count);
						if (box && EntityType::IsParentOf(tTextBox, box))
							static_cast<TextBox*>(box)->SetTextSlotIndex((int)slot);
						journal(0x1C);
						enableListElement(0xB0, (int)count);
						if (thread->HasCallStackRef())
							return;
					}
					count += 1;
				}
			}
			child = child->m_NextSibling;   // native [child+0x34]
		}

		// @6C94EA: refill the page window state.
		journal(0x1D);
		if (ListCount65(p[0xB4 / 4]) < 1)
		{
			out[0] = 0;
			return;
		}
		journal(0x21);
		p[0xC4 / 4] = count;
		journal(0x23);
		p[0xCC / 4] = 0;
		journal(0x24);
		p[0xD0 / 4] = 0;
		if ((int32_t)p[0xC8 / 4] < (int32_t)p[0xC4 / 4])
		{
			journal(0x26);
			p[0xD8 / 4] = 1;
		}
		else
		{
			journal(0x26);
			p[0xD8 / 4] = 0;
		}

		Node* const cache390 = ParamNode(CacheScriptNode, 0x390);
		if (p[0x284 / 4] == 0)
		{
			// @6C97CB: plain page.
			uint32_t a = 0, b = 0, c = 0;
			PollWord869E80(cache390, 0x31, a);
			PollWord869E80(settings80, 0x3F, b);
			PollWord869E80(cache390, 0x30, c);
			uint32_t vec[4] = { a, b, c, 0 };
			Trig86A340(settings80, 0x472, vec);
			if (thread->HasCallStackRef())
				return;
			uint32_t word = 0;
			PollSelf86A6A0(settings80, 0xC4B, word);
			Trig86A340(settings80, 0x473, &word);
			if (thread->HasCallStackRef())
				return;
			journal(0x32);
			if (selection)
				static_cast<Sprite*>(selection)->SetSpriteSize(Vector4f(260.f, 26.f, 1.f, 0.f));
			p[0x108 / 4] = 0;
		}
		else
		{
			// @6C9583: page with a sub-page; rebuilds the entry list.
			if ((int32_t)p[0x130 / 4] < 3)
			{
				Trig86A340(settings80, 0x470, nullptr);
			}
			else
			{
				uint32_t a = 0, b = 0, c = 0;
				PollWord869E80(cache390, 0x31, a);
				PollWord869E80(settings80, 0x3F, b);
				PollWord869E80(settings80, 0x3D, c);
				uint32_t vec[4] = { a, b, c, 1 };
				Trig86A340(settings80, 0x472, vec);
				if (thread->HasCallStackRef())
					return;
				uint32_t word = 0;
				PollSelf86A6A0(settings80, 0xC4B, word);
				Trig86A340(settings80, 0x473, &word);
			}
			if (thread->HasCallStackRef())
				return;
			journal(0x32);
			p[0x108 / 4] = 1;
			journal(0xF5);
			p[0x43C / 4] = 0;
			journal(0x1D);
			while ((int32_t)p[0x43C / 4] <= ListCount65(p[0xB4 / 4]) - 1)
			{
				journal(0x1D);
				Trig86A340(elemNode65(0xB4, (int)p[0x43C / 4]), 0x213, nullptr);
				if (thread->HasCallStackRef())
					return;
				journal(0xF5);
				p[0x43C / 4] += 1;
				journal(0x1D);
			}
			if (selection)
				static_cast<Sprite*>(selection)->SetSpriteSize(Vector4f(704.f, 26.f, 1.f, 0.f));
			uint32_t handle = 0;
			poll80(0x2A, handle);
			DisableWord(thread, hud, ListElem65(handle, 8));
			if (thread->HasCallStackRef())
				return;
		}

		// @6C98DB: re-size the row boxes against the selection sprite.
		journal(0xF5);
		p[0x43C / 4] = 0;
		journal(0x1C);
		while ((int32_t)p[0x43C / 4] <= ListCount65(p[0xB0 / 4]) - 1)
		{
			journal(0x1C);
			journal(0x1C);
			Node* const rowBox = elemNode65(0xB0, (int)p[0x43C / 4]);
			Vector4f rowSize;
			if (rowBox)
				static_cast<Sprite*>(rowBox)->GetSpriteSize(rowSize);
			Vector4f selSize;
			if (selection)
				static_cast<Sprite*>(selection)->GetSpriteSize(selSize);
			if (rowBox)
				static_cast<Sprite*>(rowBox)->SetSpriteSize(Vector4f(selSize.x - 10.f, rowSize.y, rowSize.z, 0.f));
			journal(0xF5);
			p[0x43C / 4] += 1;
			journal(0x1C);
		}

		// @6C9A93: publish the page and refresh the body.
		journal(0x25);
		p[0xD4 / 4] = (uint32_t)out[1];
		journal(0x93);
		p[0x28C / 4] = 1;
		ScriptThread::CurrentScriptNode = hud;
		Helper_6C5FE0(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		journal(0xB5);
		p[0x314 / 4] = 0;
		out[0] = 1;
	}

	// Purpose: @629A60 proportional map used by the @6BA420 command 0xE:
	// given v = {out, lo0, hi0, lo1, hi1, t}, measure the two spans
	// |hi0-lo0| and |hi1-lo1|. A degenerate first span yields out=lo0,
	// a degenerate second span yields out=lo1, otherwise out is the
	// second span's low end plus t/span0*span1 (0.01f counts as
	// degenerate; only called from the dispatcher).
	static void MapProportional_629A60(float* v)
	{
		const float w = std::fabs(v[1] - v[2]);
		const float h = std::fabs(v[3] - v[4]);
		if (w < 0.01f) { v[0] = v[1]; return; }
		if (h < 0.01f) { v[0] = v[3]; return; }
		v[0] = v[3] + (v[5] / w) * h;
	}

	// Purpose: @6BA420 menu-page command dispatcher (body
	// 0x6BA420-0x6BAC66), called with buf = {command, argument}.
	// It first refreshes the four slider words from the Cache
	// params+0x398 node: prop 0xB -> params+0x10C (journal 0x33),
	// 0xC -> +0x110 (0x34), 0xD -> +0x114 (0x35), 0xE -> +0x118 (0x36).
	// Then per command: -1/0x16/unknown do nothing; 0 and 3 store the
	// argument at Cache398 props 0 and 1; 6/8/0x13/0xA/0xC store the
	// inverted truth at props 2/3/4/5/6; 0x17 stores it at prop 7;
	// 0xF..0x12 clamp argument*0.1f into the matching slider word
	// [0,1], write it back to props 0xB..0xE and send all four words
	// to the Cache254 params+0x3C node as script -57; 0xE derives
	// prop 0xA through @629A60 under CommonScriptNode; 0x15 stores
	// argument*0.1f+1 at prop 9 and applies it as the LOD factor;
	// 0x18 stores the argument at prop 0xF and retargets the
	// SettingsMenu text box (prop 0x21) slot from the params+0x40C
	// list(integer) element indexed by Cache398 prop 0xF (journal
	// 0xE9/0x3B); 0x14 journals 0xC2/0x37 and latches
	// params+0x360 = 1 and params+0x11C = argument.
	static void Helper_6BA420(ScriptThread*, int* buf)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters || !buf)
			return;
		uint32_t* const p = hud->m_Parameters;
		Node* const cache398 = Cache398Node();

		auto asWord = [](float f) {
			uint32_t word;
			std::memcpy(&word, &f, sizeof(word));
			return word;
		};

		uint32_t word = 0;
		PollWord869E80(cache398, 0xB, word);
		hud->_86B4B0(0x33);
		p[0x10C / 4] = word;
		PollWord869E80(cache398, 0xC, word);
		hud->_86B4B0(0x34);
		p[0x110 / 4] = word;
		PollWord869E80(cache398, 0xD, word);
		hud->_86B4B0(0x35);
		p[0x114 / 4] = word;
		PollWord869E80(cache398, 0xE, word);
		hud->_86B4B0(0x36);
		p[0x118 / 4] = word;

		const int arg = buf[1];
		const uint32_t truth = arg == 0 ? 1u : 0u;

		// Clamp the argument into one slider word, store it back and
		// hand all four slider words to the Cache254 +0x3C node.
		auto slider = [&](unsigned offset, int journal, uint32_t prop) {
			hud->_86B4B0(journal);
			float value = (float)arg * 0.1f;
			// Native stores the unclamped word before testing, so the
			// clamp journal observes it; the clamped word overwrites it.
			p[offset / 4] = asWord(value);
			if (value > 1.0f)
			{
				hud->_86B4B0(journal);
				value = 1.0f;
				p[offset / 4] = asWord(value);
			}
			else if (value < 0.0f)
			{
				hud->_86B4B0(journal);
				value = 0.0f;
				p[offset / 4] = asWord(value);
			}
			AddProp869EA0(cache398, prop, p[offset / 4]);
			// Native buffer order is {+0x114, +0x118, +0x10C, +0x110}.
			uint32_t args[4] = { p[0x114 / 4], p[0x118 / 4],
				p[0x10C / 4], p[0x110 / 4] };
			Send869E60(Cache254Child(0x3C), -57, args);
		};

		switch (buf[0])
		{
		case -1: case 0x16: default:
			return;
		case 0:
			AddProp869EA0(cache398, 0, (uint32_t)arg);
			return;
		case 3:
			AddProp869EA0(cache398, 1, (uint32_t)arg);
			return;
		case 6:
			AddProp869EA0(cache398, 2, truth);
			return;
		case 8:
			AddProp869EA0(cache398, 3, truth);
			return;
		case 0x13:
			AddProp869EA0(cache398, 4, truth);
			return;
		case 0xA:
			AddProp869EA0(cache398, 5, truth);
			return;
		case 0xC:
			AddProp869EA0(cache398, 6, truth);
			return;
		case 0x17:
			AddProp869EA0(cache398, 7, truth);
			return;
		case 0xF:
			slider(0x10C, 0x33, 0xB);
			return;
		case 0x10:
			slider(0x110, 0x34, 0xC);
			return;
		case 0x11:
			slider(0x114, 0x35, 0xD);
			return;
		case 0x12:
			slider(0x118, 0x36, 0xE);
			return;
		case 0xE:
		{
			float v[6] = { 0.f, 0.f, 2.1f, 1.f, 2.1f, (float)arg };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			MapProportional_629A60(v);
			AddProp869EA0(cache398, 0xA, asWord(v[0]));
			return;
		}
		case 0x15:
		{
			hud->_86B4B0(0x3A);
			p[0x128 / 4] = 1;
			float value = (float)arg * 0.1f + 1.0f;
			AddProp869EA0(cache398, 9, asWord(value));
			if (tBuiltin)
				tBuiltin->SetLodFactor(&value);
			return;
		}
		case 0x18:
		{
			AddProp869EA0(cache398, 0xF, (uint32_t)arg);
			uint32_t textBox = 0;
			PollWord869E80(WordNode(p[0x80 / 4]), 0x21, textBox);
			hud->_86B4B0(0xE9);
			uint32_t index = 0;
			PollWord869E80(cache398, 0xF, index);
			// list(integer): element word at [[handle+4]+4]
			// plus index*elementSize(type+0x24) dwords.
			uint32_t element = 0;
			const uint32_t handle = p[0x40C / 4];
			auto* const listType = (DataType*)GlobalScriptsArray[216];
			if (handle >= 0x1000000 && listType)
			{
				const int scale = *(const int*)((const char*)listType + 0x24);
				const uint32_t mid = *(const uint32_t*)(uintptr_t)(handle + 4);
				const uint32_t base = mid ? *(const uint32_t*)(uintptr_t)(mid + 4) : 0;
				if (base && scale)
					element = *(const uint32_t*)(uintptr_t)(base + 4 * index * scale);
			}
			Node* const box = WordNode(textBox);
			if (box && EntityType::IsParentOf(tTextBox, box))
				static_cast<TextBox*>(box)->SetTextSlotIndex((int)element);
			hud->_86B4B0(0x3B);
			p[0x12C / 4] = 1;
			return;
		}
		case 0x14:
			hud->_86B4B0(0xC2);
			p[0x360 / 4] = 1;
			hud->_86B4B0(0x37);
			p[0x11C / 4] = (uint32_t)arg;
			return;
		}
	}

	// Purpose: @4AB940 screen-resolution setter (mode word *buf:
	// 0=640x480, 1=800x600, 2=1024x768, 3=1280x1024, 4=1600x1200)
	// through tBuiltin SetScreenResolution @0x4853F0; other modes do
	// nothing. Called under Cache as CurrentScriptNode with a
	// parameters-word copy (mirrors master_control_save_ctrl).
	static void Helper_4AB940(ScriptThread*, int* buf)
	{
		const int mode = buf ? *buf : 0;
		int pair[2] = { 0, 0 };
		switch (mode)
		{
		case 0: pair[0] = 640; pair[1] = 480; break;
		case 1: pair[0] = 800; pair[1] = 600; break;
		case 2: pair[0] = 1024; pair[1] = 768; break;
		case 3: pair[0] = 1280; pair[1] = 1024; break;
		case 4: pair[0] = 1600; pair[1] = 1200; break;
		default: return;
		}
		if (tBuiltin)
			tBuiltin->SetScreenResolution(pair);
	}

	// Purpose: builtin @485110 (SoundSlot::StopGlobalStreamedSound
	// @89CF50): the returned truth, its low byte, out through *out.
	static void Helper_485110(int* out)
	{
		if (out)
			tBuiltin->StopGlobalStreamedSound(out);
	}

	// Purpose: builtin @4850E0 (SoundSlot::DeallocateGlobalStreamedSound
	// @89CEB0); takes no data.
	static void Helper_4850E0(int)
	{
		tBuiltin->DeallocateGlobalStreamedSound(nullptr);
	}

	// Purpose: builtin @484FE0: log the selected sound mode and map
	// it onto the sound renderer through RememberSoundRenderer
	// (@43D210): 0 -> DirectSound, 1 -> DieselPower, 2 -> AutoSelect,
	// anything else -> 0 (native passes 0, not SOUND_SYSTEM_UNDEFINED).
	static void Helper_484FE0(int* selected)
	{
		if (!selected)
			return;
		const int mode = *selected;
		LogDump::LogA((char*)"@@@@@@@@@ selected_sound: %d\n", mode);
		SoundSystemType renderer = (SoundSystemType)0;
		switch (mode)
		{
		case 0: renderer = SOUND_SYSTEM_DSOUND; break;
		case 1: renderer = SOUND_SYSTEM_DIESELPOWER; break;
		case 2: renderer = SOUND_SYSTEM_AUTOSELECT; break;
		default: break;
		}
		StreamedSoundBuffers::RememberSoundRenderer(renderer);
	}

	// Purpose: one-shot helper @6C5CE0 (thread case-0 +0x2C8 slot):
	// page-consume logic. params+0x28C selects the @6C58F0/@6B9DA0
	// sub-helpers; menu-type-1 (+0x154==1) polls prop 0x1B on the
	// params+0x13C node and either closes the page (journal
	// 0x95/0x96/0xE5, +0x3EC=0x138) or arms (+0x32C) and on the
	// second pass sends -19 {0x5F,1.0f} to Cache254->0x3C, -5
	// {params+0x150,0} to Cache+0x25C and Trig(0x11F); the
	// type-7 (+0x154==2, +0x174==7) branch disables params+0x58
	// and enables params+0x70 via the @62E pair. Every exit tails
	// Trig(0x49D) on the HUD unless the thread gained a callstack
	// ref (native [thread+0x3C] checks).
	static void Helper_6C5CE0(ScriptThread* thread)
	{
		Node* const hud = thread->CurrentCallStackNode();
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		ScriptThread::CurrentScriptNode = hud;

		auto tail = [&]() { Trig86A340(hud, 0x49D, nullptr); };
		auto bailed = [&]() { return thread->HasCallStackRef(); };

		if (p[0x28C / 4] != 0)
		{
			if ((int32_t)p[0x130 / 4] < 3)
				Helper_6C58F0(thread, nullptr);
			else
				Helper_6B9DA0(thread, nullptr);
			if (bailed())
				return;
			tail();
			return;
		}

		if (p[0x154 / 4] == 1)
		{
			uint32_t poll = 0;
			PollWord869E80(WordNode(p[0x13C / 4]), 0x1B, poll);
			if (poll != 0)
			{
				tail();
				return;
			}
			if (p[0x294 / 4] == 1)
			{
				hud->_86B4B0(0x95);
				p[0x294 / 4] = 0;
				hud->_86B4B0(0x9A);
				p[0x2A8 / 4] = 1;
				ScriptThread::CurrentScriptNode = hud;
				Helper_6B9960(thread, nullptr);
				if (bailed())
					return;
				hud->_86B4B0(0x96);
				p[0x298 / 4] = 1;
				hud->_86B4B0(0xE5);
				p[0x3EC / 4] = 0x138;
				tail();
				return;
			}
			if (p[0x330 / 4] != 1 || p[0x26C / 4] != 1)
			{
				tail();
				return;
			}
			if (p[0x32C / 4] == 0)
			{
				hud->_86B4B0(0xAC);
				p[0x2F0 / 4] = 0;
				hud->_86B4B0(0xB9);
				p[0x32C / 4] = 1;
				hud->_86B4B0(0xA2);
				p[0x2C8 / 4] = 1;
				Trig86A340(hud, 0x29A, nullptr);
			}
			else
			{
				uint32_t buf[2] = { 0x5F, 0 };
				*(float*)&buf[1] = 1.0f; // @0x9B33EC
				Send869E60(Cache254Child(0x3C), -19, buf);
				if (bailed())
					return;
				uint32_t buf2[2] = { p[0x150 / 4], 0 };
				Send869E60(Cache25CNode(), -5, buf2);
				if (bailed())
					return;
				Trig86A340(hud, 0x11F, nullptr);
			}
			if (bailed())
				return;
			tail();
			return;
		}

		// params+0x154 == 2 && +0x174 == 7 && +0x294 == 1 branch.
		if (p[0x154 / 4] != 2 || p[0x174 / 4] != 7 || p[0x294 / 4] != 1)
		{
			tail();
			return;
		}
		hud->_86B4B0(0x95);
		{
			const uint32_t word = p[0x58 / 4];
			p[0x294 / 4] = 0;
			DisableWord(thread, hud, word);
		}
		if (bailed())
			return;
		if (ParamWord(Cache25CNode(), 0x88) == 0)
		{
			hud->_86B4B0(0x88);
			p[0x260 / 4] = 1;
			tail();
			return;
		}
		hud->_86B4B0(0x8D);
		p[0x274 / 4] = 1;
		hud->_86B4B0(0x9D);
		{
			const uint32_t word = p[0x70 / 4];
			p[0x2B4 / 4] = 1;
			EnableWord(thread, hud, word);
		}
		if (bailed())
			return;
		tail();
	}

	// Purpose: one-shot helper @6CD890 (thread case-0 +0x2C4 slot):
	// per-menu-type page-consume dispatch on params+0x174. Type 2
	// sub-dispatches on params+0x2DC (10 = Trig(0x403) load,
	// 0xB/3/2 = close sends + Trig(0x11F), arming via journals
	// 0xAC/0xB9/0xA1 + Trig(0x29A) while params+0x32C is clear) and
	// closes params+0x5C/params+0x60 with Trig(0x472/0x473); types
	// 5/6/9 arm or send -20/-9; types 7/1 handle the params+0x29C
	// confirm-pending slot (journals 0x97/0x4F, @62E pair on
	// params+0x78/params+0x70). Tails Trig(0x49D) unless bailed.
	static void Helper_6CD890(ScriptThread* thread)
	{
		Node* const hud = thread->CurrentCallStackNode();
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		ScriptThread::CurrentScriptNode = hud;

		auto tail = [&]() { Trig86A340(hud, 0x49D, nullptr); };
		auto bailed = [&]() { return thread->HasCallStackRef(); };
		auto arm = [&](uint32_t f0Value) {
			hud->_86B4B0(0xAC);
			p[0x2F0 / 4] = f0Value;
			hud->_86B4B0(0xB9);
			p[0x32C / 4] = 1;
			hud->_86B4B0(0xA1);
			p[0x2C4 / 4] = 1;
			Trig86A340(hud, 0x29A, nullptr);
		};

		const int32_t menuType = (int32_t)p[0x174 / 4];
		if (menuType == 2)
		{
			if (p[0x330 / 4] != 0 && p[0x26C / 4] == 0)
			{
				const int32_t sub = (int32_t)p[0x2DC / 4];
				if (sub == 10)
				{
					if (p[0x32C / 4] != 0)
					{
						Trig86A340(Cache254Child(0x4C), 0x403, nullptr);
						if (bailed())
							return;
						Trig86A340(hud, 0x11F, nullptr);
					}
					else
					{
						hud->_86B4B0(0xA9);
						p[0x2E4 / 4] = 0;
						hud->_86B4B0(0xAC);
						p[0x2F0 / 4] = 0;
						hud->_86B4B0(0xB9);
						p[0x32C / 4] = 1;
						hud->_86B4B0(0xA1);
						p[0x2C4 / 4] = 1;
						Trig86A340(hud, 0x29A, nullptr);
					}
				}
				else if (sub == 0xB)
				{
					if (p[0x32C / 4] == 0)
					{
						hud->_86B4B0(0xAC);
						p[0x2F0 / 4] = 0;
						hud->_86B4B0(0xB9);
						p[0x32C / 4] = 1;
						hud->_86B4B0(0xA1);
						p[0x2C4 / 4] = 1;
						Trig86A340(hud, 0x29A, nullptr);
					}
					else
					{
						Node* const page = Cache254Child(0x5C);
						uint32_t one = 1;
						AddProp869EA0(ParamNode(page, 0x48), 0x16, one);
						Send869E60(page, -18, nullptr);
						if (bailed())
							return;
						Trig86A340(hud, 0x11F, nullptr);
					}
				}
				else if (sub == 3)
				{
					if (p[0x32C / 4] == 0)
					{
						hud->_86B4B0(0xAC);
						p[0x2F0 / 4] = 0;
						hud->_86B4B0(0xB9);
						p[0x32C / 4] = 1;
						hud->_86B4B0(0xA1);
						p[0x2C4 / 4] = 1;
						Trig86A340(hud, 0x29A, nullptr);
					}
					else
					{
						uint32_t buf[2] = { 0x5F, 0 };
						*(float*)&buf[1] = 1.0f;
						Send869E60(Cache254Child(0x3C), -19, buf);
						if (bailed())
							return;
						uint32_t buf2[2] = { p[0x150 / 4], 0 };
						Send869E60(Cache25CNode(), -5, buf2);
						if (bailed())
							return;
						Trig86A340(hud, 0x11F, nullptr);
					}
				}
				else if (sub == 2)
				{
					if (p[0x32C / 4] != 0)
					{
						Send869E60(Cache25CNode(), -23, nullptr);
						if (bailed())
							return;
						Send869E60(Cache25CNode(), -24, nullptr);
						if (bailed())
							return;
						Trig86A340(hud, 0x11F, nullptr);
					}
					else
					{
						hud->_86B4B0(0xAC);
						p[0x2F0 / 4] = 0;
						hud->_86B4B0(0xA1);
						p[0x2C4 / 4] = 1;
						hud->_86B4B0(0xB9);
						p[0x32C / 4] = 1;
						Trig86A340(hud, 0x29A, nullptr);
					}
				}
				if (bailed())
					return;
			}
			if ((int32_t)p[0x14C / 4] >= 1 && p[0x26C / 4] != 0)
			{
				hud->_86B4B0(0x8B);
				{
					const uint32_t word = p[0x5C / 4];
					p[0x26C / 4] = 0;
					DisableWord(thread, hud, word);
				}
				if (bailed())
					return;
				ScriptThread::CurrentScriptNode = hud;
				Helper_6B02A0(thread, nullptr);
				if (bailed())
					return;
				ScriptThread::CurrentScriptNode = hud;
				Helper_6B1820(thread, nullptr);
				if (bailed())
					return;
				EnableWord(thread, hud, p[0x60 / 4]);
				if (bailed())
					return;
				uint32_t poll = 0;
				PollWord869E80(hud, 0x3B, poll);
				uint32_t buf[4] = { poll, 0, 0, 0 };
				Trig86A340(ParamNode(hud, 0x80), 0x472, buf);
				if (bailed())
					return;
				uint32_t prop = 0;
				PollSelf86A6A0(hud, 0xC4B, prop);
				Trig86A340(ParamNode(hud, 0x80), 0x473, &prop);
				if (bailed())
					return;
				ScriptThread::CurrentScriptNode = hud;
				Helper_6C5FE0(thread, nullptr);
			}
			if (bailed())
				return;
			tail();
			return;
		}

		if (menuType == 5)
		{
			if (p[0x32C / 4] == 0)
				arm(1);
			else
				Send869E60(Cache25CNode(), -20, nullptr);
			if (bailed())
				return;
			tail();
			return;
		}
		if (menuType == 6)
		{
			if (p[0x32C / 4] == 0)
				arm(1);
			else
			{
				Trig86A340(ParamNode(hud, 0x80), 0x475, nullptr);
				if (bailed())
					return;
				uint32_t zero = 0;
				Send869E60(ParamNode(CacheScriptNode, 0x294), -9, &zero);
			}
			if (bailed())
				return;
			tail();
			return;
		}
		if (menuType == 9)
		{
			if (p[0x32C / 4] == 0)
				arm(1);
			if (bailed())
				return;
			tail();
			return;
		}
		if (menuType == 7)
		{
			if (p[0x29C / 4] == 0)
			{
				if (p[0x250 / 4] != 0)
				{
					Helper_6C9B20(thread, nullptr);
				}
				else if (p[0x268 / 4] == 0)
				{
					if (p[0x25C / 4] == 0)
					{
						if (p[0x32C / 4] != 0)
						{
							tail();
							return;
						}
						arm(1);
					}
					else
					{
						hud->_86B4B0(0x87);
						p[0x25C / 4] = 0;
						hud->_86B4B0(0x95);
						{
							const uint32_t word = p[0x78 / 4];
							p[0x294 / 4] = 1;
							DisableWord(thread, hud, word);
						}
						if (bailed())
							return;
						ScriptThread::CurrentScriptNode = hud;
						Helper_6B1320(thread, nullptr);
						if (bailed())
							return;
						Trig86A340(ParamNode(hud, 0x80), 0x475, nullptr);
						if (bailed())
							return;
						ScriptThread::CurrentScriptNode = hud;
						Helper_6C1BD0(thread, nullptr);
					}
				}
				else
				{
					hud->_86B4B0(0x8A);
					p[0x268 / 4] = 0;
					hud->_86B4B0(0x95);
					{
						const uint32_t word = p[0x78 / 4];
						p[0x294 / 4] = 1;
						DisableWord(thread, hud, word);
					}
					if (bailed())
						return;
					ScriptThread::CurrentScriptNode = hud;
					Helper_6C1BD0(thread, nullptr);
				}
			}
			else
			{
				if (p[300 / 4] == 1)
				{
					uint32_t poll = 0;
					PollWord869E80(hud, 0x21, poll);
					DisableWord(thread, hud, poll);
					if (bailed())
						return;
				}
				hud->_86B4B0(0x97);
				p[0x29C / 4] = 0;
				hud->_86B4B0(0x4F);
				{
					const uint32_t word = p[0x78 / 4];
					p[0x17C / 4] = 0;
					DisableWord(thread, hud, word);
				}
				if (bailed())
					return;
				if (p[0x420 / 4] == 1)
				{
					hud->_86B4B0(0xEE);
					p[0x420 / 4] = 0;
					hud->_86B4B0(0x8E);
					{
						const uint32_t word = p[0x78 / 4];
						p[0x278 / 4] = 1;
						DisableWord(thread, hud, word);
					}
					if (bailed())
						return;
					EnableWord(thread, hud, p[0x70 / 4]);
				}
				else if (p[0x2A8 / 4] == 0)
				{
					hud->_86B4B0(0x89);
					p[0x264 / 4] = 1;
					if (bailed())
						return;
					tail();
					return;
				}
				else
				{
					hud->_86B4B0(0x8A);
					p[0x268 / 4] = 0;
					hud->_86B4B0(0x95);
					p[0x294 / 4] = 1;
					ScriptThread::CurrentScriptNode = hud;
					Helper_6C1BD0(thread, nullptr);
				}
			}
			if (bailed())
				return;
			tail();
			return;
		}
		if (menuType == 1)
		{
			if (p[0x29C / 4] == 0)
			{
				if (p[0x250 / 4] != 0)
				{
					Helper_6C9B20(thread, nullptr);
				}
				else if (p[0x2A4 / 4] != 0)
				{
					hud->_86B4B0(0x99);
					p[0x2A4 / 4] = 0;
					hud->_86B4B0(0x4F);
					p[0x17C / 4] = 0;
					hud->_86B4B0(0x85);
					{
						const uint32_t word = p[0x64 / 4];
						p[0x254 / 4] = 1;
						DisableWord(thread, hud, word);
					}
				}
			}
			else
			{
				if (p[300 / 4] == 1)
				{
					uint32_t poll = 0;
					PollWord869E80(hud, 0x21, poll);
					DisableWord(thread, hud, poll);
					if (bailed())
						return;
				}
				hud->_86B4B0(0x97);
				p[0x29C / 4] = 0;
				hud->_86B4B0(0x4F);
				{
					const uint32_t word = p[0x78 / 4];
					p[0x17C / 4] = 0;
					DisableWord(thread, hud, word);
				}
				if (bailed())
					return;
				if (p[0x420 / 4] == 1)
				{
					hud->_86B4B0(0xEE);
					p[0x420 / 4] = 0;
					hud->_86B4B0(0x8E);
					{
						const uint32_t word = p[0x78 / 4];
						p[0x278 / 4] = 1;
						DisableWord(thread, hud, word);
					}
					if (bailed())
						return;
					EnableWord(thread, hud, p[0x70 / 4]);
				}
				else
				{
					hud->_86B4B0(0x85);
					p[0x254 / 4] = 1;
					uint32_t v31 = 0, v3f = 0, v30 = 0;
					PollWord869E80(hud, 0x31, v31);
					PollWord869E80(hud, 0x3F, v3f);
					PollWord869E80(hud, 0x30, v30);
					uint32_t buf[4] = { v31, v3f, v30, 0 };
					Trig86A340(ParamNode(hud, 0x80), 0x472, buf);
					if (bailed())
						return;
					uint32_t prop = 0;
					PollSelf86A6A0(hud, 0xC4B, prop);
					Trig86A340(ParamNode(hud, 0x80), 0x473, &prop);
				}
			}
			if (bailed())
				return;
			tail();
			return;
		}
		tail();
	}

	// Purpose: confirm/page dispatch helper @6CA2D0 (thread case-0
	// +0x2C0 slot). Journals 0x4E, then branches on the
	// confirm-pending slot params+0x29C, the page slots
	// +0x280/+0x284, the arm slot +0x32C and the focused
	// s_TaxiZapOptions entry action (@6CA2DD: entry+0x10, detail
	// +0x14, active +0x20, node +0x0): 1/2/3 arm-then-send close
	// sequences, 4/7/8/9/16/20 page journals and @62E pair ops,
	// 0xB (Load) Trig(0x406) to Cache254->0x4C, 0xC Trig(499) to
	// Cache+0x310, 0xD (New Game) Trig(0x46C/0x469) + close sends,
	// 0xE/0xF property sends + Trig(0x474/0x11F), 0 back-navigation.
	// The params+0x2D8 sub-switch (10/0xB load paths) and the
	// params+0x29C!=0 second-press path are preserved; the
	// params+0x28C==0 page dispatch on the params+0x178 list word
	// sets +0x250/+0x130 page slots. Tails Trig(0x49D). Action 0xD
	// follows the native delegation exactly: @6CBEBE polls 0xB62/
	// 0xB61 on Cache254->0x5C->0x48, sends @86A2B0(0x4A,0x10C) to
	// the 0xB62 node, then the -5 page send to Cache+0x25C (a
	// HUD_SettingsMenu page: -5 maps to method index 3 = 0x46B,
	// ported as State_6FE7E0) and the -19 cursor send to
	// Cache254->0x3C.
	static void Helper_6CA2D0(ScriptThread* thread)
	{
		Node* const hud = thread->CurrentCallStackNode();
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		ScriptThread::CurrentScriptNode = hud;

		auto tail = [&]() { Trig86A340(hud, 0x49D, nullptr); };
		auto bailed = [&]() { return thread->HasCallStackRef(); };

		hud->_86B4B0(0x4E);

		// Top entry word: params+0x178 list record[index] field +0xC
		// (native DAT_00A3B7C4 elem-size stride; guarded best effort).
		int32_t pageId = 0;
		{
			auto* pageList = (std::vector<char>*)(uintptr_t)p[0x178 / 4];
			const int stride = 16;
			const unsigned index = p[0x17C / 4];
			if (pageList && index * (unsigned)stride + 0x10 <= pageList->size())
			{
				uint32_t word = 0;
				std::memcpy(&word, pageList->data() + index * stride + 0xC, sizeof(word));
				pageId = (int32_t)word;
			}
		}

		using Entry = HUD_SettingsMenu::Entry;
		auto* entries = (std::vector<char>*)(uintptr_t)p[0x23C / 4];
		Entry entry{};
		const unsigned focus = p[0x24C / 4];
		bool haveEntry = false;
		if (entries && focus < entries->size() / sizeof(Entry))
		{
			std::memcpy(&entry, entries->data() + focus * sizeof(Entry), sizeof(entry));
			haveEntry = true;
		}

		auto armCg = [&](uint32_t f0Value) {
			// Shared arm tail: journals 0xAC/0xB9, sets +0x32C/+0x2C0,
			// re-raises the +0x2C0 one-shot and Trig(0x29A).
			hud->_86B4B0(0xAC);
			p[0x2F0 / 4] = f0Value;
			hud->_86B4B0(0xB9);
			p[0x32C / 4] = 1;
			hud->_86B4B0(0xA0);
			p[0x2C0 / 4] = 1;
			Trig86A340(hud, 0x29A, nullptr);
		};

		if (p[0x29C / 4] == 0)
		{
			if (p[0x280 / 4] == 0 && p[0x284 / 4] == 0)
			{
				if (p[0x294 / 4] == 0)
				{
					// @6CB18E: +0x330 == 0 runs the entry-action
					// dispatch below; otherwise +0x2D8 (filled by
					// @6C7810 from Thread_6CECE0 case 0) selects the
					// page sub-action 1/3/0xA/0xB and 0 tails.
					const int32_t subWord = (int32_t)p[0x2D8 / 4];
					if (p[0x330 / 4] == 0)
					{
						if (p[0x174 / 4] == 5)
						{
							hud->_86B4B0(0xAC);
							p[0x2F0 / 4] = 0;
							if (p[0x32C / 4] == 0)
							{
								hud->_86B4B0(0xAC);
								p[0x2F0 / 4] = 0;
								hud->_86B4B0(0xB9);
								p[0x32C / 4] = 1;
								hud->_86B4B0(0xA0);
								p[0x2C0 / 4] = 1;
								Trig86A340(hud, 0x29A, nullptr);
							}
							else
							{
								Send869E60(Cache25CNode(), -19, nullptr);
							}
							if (bailed())
								return;
							tail();
							return;
						}
						if (p[0x174 / 4] == 3)
						{
							ScriptThread::CurrentScriptNode = hud;
							Helper_6C43E0(thread, nullptr);
							if (bailed())
								return;
							Trig86A340(hud, 0x49F, nullptr);
							if (bailed())
								return;
							tail();
							return;
						}

						// Focused-entry action dispatch.
						if (!haveEntry || entry.active == 0)
						{
							tail();
							return;
						}
						hud->_86B4B0(0x7F);
						switch (entry.action)
						{
						case 1:
							if (p[0x32C / 4] == 0)
							{
								armCg(1);
							}
							else
							{
								Trig86A340(ParamNode(hud, 0x80), 0x475, nullptr);
								if (bailed())
									return;
								uint32_t buf = entry.node;
								Send869E60(ParamNode(CacheScriptNode, 0x294), -9, &buf);
							}
							break;
						case 2:
							if (p[0x32C / 4] == 0)
							{
								armCg(0);
							}
							else
							{
								hud->_86B4B0(0xA9);
								p[0x2E4 / 4] = 0;
								uint32_t buf[2] = { 0x5F, 0 };
								*(float*)&buf[1] = 1.0f;
								Send869E60(Cache254Child(0x3C), -19, buf);
								if (bailed())
									return;
								uint32_t one = 1;
								Send869E60(Cache25CNode(), -10, &one);
								if (bailed())
									return;
								uint32_t prop = 0;
								PollSelf86A6A0(hud, 0xB43, prop);
								uint32_t buf2[2] = { prop, 0 };
								Send869E60(Cache25CNode(), -5, buf2);
								if (bailed())
									return;
								Trig86A340(hud, 0x11F, nullptr);
							}
							break;
						case 3:
							if (p[0x32C / 4] != 0)
							{
								Send869E60(Cache25CNode(), -24, nullptr);
							}
							else
							{
								armCg(1);
							}
							break;
						case 4:
							hud->_86B4B0(0x88);
							p[0x260 / 4] = 1;
							hud->_86B4B0(0x8A);
							p[0x268 / 4] = 0;
							break;
						case 7:
							hud->_86B4B0(0xAC);
							p[0x2F0 / 4] = 0;
							hud->_86B4B0(0xB9);
							p[0x32C / 4] = 1;
							Trig86A340(ParamNode(hud, 0x80), 0x475, nullptr);
							if (bailed())
								return;
							{
								uint32_t zero = 0;
								Send869E60(Cache25CNode(), -10, &zero);
							}
							if (bailed())
								return;
							Send869E60(Cache25CNode(), -23, nullptr);
							if (bailed())
								return;
							Send869E60(Cache25CNode(), -24, nullptr);
							break;
						case 8:
						{
							hud->_86B4B0(0xAC);
							p[0x2F0 / 4] = 0;
							hud->_86B4B0(0xB9);
							p[0x32C / 4] = 1;
							Node* const holder = Cache254Child(0x5C);
							uint32_t zero = 0;
							AddProp869EA0(ParamNode(holder, 0x48), 0x16, zero);
							Send869E60(holder, -7, nullptr);
							break;
						}
						case 9:
							if (p[0x174 / 4] == 1)
							{
								uint32_t poll = 0;
								PollWord869E80(hud, 2, poll);
								EnableWord(thread, hud, poll);
								if (bailed())
									return;
								Trig86A340(ParamNode(hud, 0x80), 0x46C, nullptr);
								if (bailed())
									return;
								Trig86A340(ParamNode(hud, 0x80), 0x469, nullptr);
								if (bailed())
									return;
								if (entry.detail == 6)
								{
									Trig86A340(hud, 0x3D8, nullptr);
									if (bailed())
										return;
								}
							}
							if (entry.detail == 6)
							{
								hud->_86B4B0(0x8D);
								p[0x274 / 4] = 1;
							}
							else
							{
								hud->_86B4B0(0x8E);
								p[0x278 / 4] = 1;
							}
							break;
						case 0x10:
							if (p[0x174 / 4] == 1)
							{
								uint32_t poll = 0;
								PollWord869E80(hud, 2, poll);
								EnableWord(thread, hud, poll);
								if (bailed())
									return;
								Trig86A340(ParamNode(hud, 0x80), 0x46C, nullptr);
								if (bailed())
									return;
								Trig86A340(ParamNode(hud, 0x80), 0x469, nullptr);
								if (bailed())
									return;
							}
							hud->_86B4B0(0x98);
							p[0x2A0 / 4] = 1;
							hud->_86B4B0(0x86);
							p[600 / 4] = 0; // params+0x258 = 0 (menu input off)
							break;
						case 0x14:
							DisableWord(thread, hud, p[0x54 / 4]);
							if (bailed())
								return;
							hud->_86B4B0(0x9E);
							p[0x2B8 / 4] = 1;
							hud->_86B4B0(0xAC);
							p[0x2F0 / 4] = 1;
							hud->_86B4B0(0xB9);
							p[0x32C / 4] = 1;
							break;
						case 0xB:
							if (p[0x32C / 4] == 0)
							{
								hud->_86B4B0(0xAC);
								p[0x2F0 / 4] = 1;
								hud->_86B4B0(0xB9);
								p[0x32C / 4] = 1;
								hud->_86B4B0(0xA0);
								p[0x2C0 / 4] = 1;
								Trig86A340(hud, 0x29A, nullptr);
							}
							else
							{
								Node* const c254 = Cache254Node();
								if (c254 && c254->m_Parameters)
								{
									c254->_86B4B0(0x3F);
									c254->m_Parameters[0x110 / 4] = 1;
								}
								uint32_t buf = entry.node;
								Trig86A340(ParamNode(c254, 0x4C), 0x406, &buf);
								if (bailed())
									return;
								DisableWord(thread, hud, p[0x78 / 4]);
								if (bailed())
									return;
								DisableWord(thread, hud, p[0x58 / 4]);
							}
							break;
						case 0xC:
							if (p[0x32C / 4] == 0)
							{
								armCg(1);
							}
							else
							{
								Trig86A340(ParamNode(hud, 0x80), 0x475, nullptr);
								if (bailed())
									return;
								uint32_t buf = entry.node;
								hud->_86B4B0(0x7F);
								Trig86A340(ParamNode(CacheScriptNode, 0x310), 499, &buf);
							}
							break;
						case 0xD:
						{
							uint32_t poll = 0;
							PollWord869E80(hud, 2, poll);
							EnableWord(thread, hud, poll);
							if (bailed())
								return;
							Trig86A340(ParamNode(hud, 0x80), 0x46C, nullptr);
							if (bailed())
								return;
							Trig86A340(ParamNode(hud, 0x80), 0x469, nullptr);
							if (bailed())
								return;
							// @6CBEBE: the 0xB62/0xB61 property source is the
							// page node Cache254->0x5C->0x48 (not the HUD), and
							// @86A2B0(0x4A, 0x10C) is sent to the 0xB62 value
							// with buf = {menu prop 2 poll, 0xB61 word, 0}
							// (@6CBE67/@6CBF26).
							Node* const pageNode = Cache254Child(0x5C);
							Node* const propNode = ParamNode(pageNode, 0x48);
							uint32_t v62 = 0, v61 = 0;
							PollSelf86A6A0(propNode, 0xB62, v62);
							PollSelf86A6A0(propNode, 0xB61, v61);
							uint32_t sbuf[3] = { poll, v61, 0 };
							TrigScript86A2B0(WordNode(v62), 0x4A, 0x10C, (const uint8_t*)sbuf);
							if (bailed())
								return;
							bool loaded = false;
							if (sbuf[0] != 0)
							{
								uint32_t v4 = 0;
								PollWord869E80(Cache398Node(), 4, v4);
								if (v4 != 0)
								{
									hud->_86B4B0(0x96);
									p[0x298 / 4] = 1;
									hud->_86B4B0(0xE5);
									p[0x3EC / 4] = p[0x3E4 / 4];
									AddProp869EA0(hud, 0x26, p[0x3B0 / 4]);
									Trig86A340(ParamNode(hud, 0x80), 0x474, nullptr);
									loaded = true;
								}
							}
							if (!loaded)
							{
								if (p[0x32C / 4] != 0)
								{
									uint32_t buf[2] = { 0x5F, 0 };
									*(float*)&buf[1] = 1.0f;
									Send869E60(Cache254Child(0x3C), -19, buf);
									if (bailed())
										return;
									uint32_t zbuf[2] = { 0, 0 };
									Send869E60(Cache25CNode(), -5, zbuf);
									if (bailed())
										return;
								}
								else
								{
									hud->_86B4B0(0xAC);
									p[0x2F0 / 4] = 0;
									hud->_86B4B0(0xB9);
									p[0x32C / 4] = 1;
									hud->_86B4B0(0xA0);
									p[0x2C0 / 4] = 1;
									Trig86A340(hud, 0x29A, nullptr);
									if (bailed())
										return;
									break;
								}
							}
							break;
						}
						case 0xE:
							if (p[0x174 / 4] != 1)
							{
								hud->_86B4B0(0xB3);
								p[0x30C / 4] = 0;
								hud->_86B4B0(0x96);
								p[0x298 / 4] = 1;
								hud->_86B4B0(0x8A);
								p[0x268 / 4] = 0;
								hud->_86B4B0(0xE5);
								p[0x3EC / 4] = 0x84;
								AddProp869EA0(hud, 0x26, 0x50);
								Trig86A340(ParamNode(hud, 0x80), 0x474, nullptr);
							}
							else if (p[0x398 / 4] == 1 && (int32_t)entry.text == 0x50)
							{
								// @485660 QuitGame builtin (@43B930 sets the
								// platform quit flag at +0x2E).
								if (tBuiltin)
									tBuiltin->QuitGame(nullptr);
							}
							else if (p[0x32C / 4] == 0)
							{
								hud->_86B4B0(0xA9);
								p[0x2E4 / 4] = 0;
								hud->_86B4B0(0xAC);
								p[0x2F0 / 4] = 1;
								hud->_86B4B0(0xB9);
								p[0x32C / 4] = 1;
								hud->_86B4B0(0xA0);
								p[0x2C0 / 4] = 1;
								Trig86A340(hud, 0x29A, nullptr);
							}
							break;
						case 0xF:
							if (p[0x32C / 4] == 0)
							{
								hud->_86B4B0(0xAC);
								p[0x2F0 / 4] = 0;
								hud->_86B4B0(0xB9);
								p[0x32C / 4] = 1;
								hud->_86B4B0(0xA0);
								p[0x2C0 / 4] = 1;
								Trig86A340(hud, 0x29A, nullptr);
							}
							else
							{
								Node* const holder = Cache254Child(0x5C);
								uint32_t one = 1;
								AddProp869EA0(ParamNode(holder, 0x48), 0x16, one);
								Send869E60(holder, -18, nullptr);
								if (bailed())
									return;
								Trig86A340(hud, 0x11F, nullptr);
							}
							break;
						case 0:
							if (p[0x174 / 4] == 5)
							{
								if (p[0x32C / 4] == 0)
								{
									hud->_86B4B0(0xAC);
									p[0x2F0 / 4] = 1;
									hud->_86B4B0(0xB9);
									p[0x32C / 4] = 1;
									hud->_86B4B0(0xA0);
									p[0x2C0 / 4] = 1;
									Trig86A340(hud, 0x29A, nullptr);
								}
								else
								{
									Send869E60(Cache25CNode(), -20, nullptr);
								}
								if (bailed())
									return;
							}
							if (p[0x174 / 4] != 6 && p[0x174 / 4] != 9)
							{
								tail();
								return;
							}
							if (p[0x32C / 4] != 0)
							{
								tail();
								return;
							}
							hud->_86B4B0(0xAC);
							p[0x2F0 / 4] = 1;
							hud->_86B4B0(0xB9);
							p[0x32C / 4] = 1;
							hud->_86B4B0(0xA0);
							p[0x2C0 / 4] = 1;
							Trig86A340(hud, 0x29A, nullptr);
							break;
						default:
							break;
						}
						if (bailed())
							return;
						tail();
						return;
					}

					// params+0x294 == 0 && params+0x330 != 0: +0x2D8 switch.
					// @6CB1A2: a zero sub-action tails (@6CC905).
					const int32_t sub = subWord;
					if (sub == 0)
					{
						tail();
						return;
					}
					if (sub == 1)
					{
						if (p[0x26C / 4] == 0)
						{
							hud->_86B4B0(0xBA);
							p[0x330 / 4] = 1;
							hud->_86B4B0(0x8B);
							p[0x26C / 4] = 1;
							hud->_86B4B0(0x8C);
							p[0x270 / 4] = 1;
							ScriptThread::CurrentScriptNode = hud;
							Helper_6B2130(thread, nullptr);
							if (bailed())
								return;
							DisableWord(thread, hud, p[0x60 / 4]);
							if (bailed())
								return;
							uint32_t v3b = 0, v3f = 0;
							PollWord869E80(hud, 0x3B, v3b);
							PollWord869E80(hud, 0x3F, v3f);
							uint32_t buf[4] = { v3b, v3f, 0, 0 };
							if (p[0x154 / 4] == 1)
							{
								uint32_t v40 = 0;
								PollWord869E80(hud, 0x40, v40);
								buf[2] = v40;
								buf[3] = p[0x2F8 / 4];
							}
							Trig86A340(ParamNode(hud, 0x80), 0x472, buf);
							if (bailed())
								return;
							uint32_t prop = 0;
							PollSelf86A6A0(hud, 0xC4B, prop);
							Trig86A340(ParamNode(hud, 0x80), 0x473, &prop);
						}
						else if (p[0x32C / 4] == 0)
						{
							uint32_t v4 = 0;
							PollWord869E80(Cache398Node(), 4, v4);
							if (v4 != 0)
							{
								Send869E60(Cache25CNode(), -21, nullptr);
								if (bailed())
									return;
							}
							hud->_86B4B0(0xAC);
							p[0x2F0 / 4] = 0;
							hud->_86B4B0(0xB9);
							p[0x32C / 4] = 1;
							hud->_86B4B0(0xA0);
							p[0x2C0 / 4] = 1;
							Trig86A340(hud, 0x29A, nullptr);
						}
						else
						{
							uint32_t v4 = 0;
							PollWord869E80(Cache398Node(), 4, v4);
							if (v4 == 0)
							{
								Send869E60(Cache25CNode(), -21, nullptr);
								if (bailed())
									return;
							}
							Send869E60(Cache25CNode(), -24, nullptr);
							if (bailed())
								return;
							Trig86A340(hud, 0x11F, nullptr);
						}
						if (bailed())
							return;
						DisableWord(thread, hud, p[0x5C / 4]);
						if (bailed())
							return;
						tail();
						return;
					}
					if (sub == 3)
					{
						if (p[0x32C / 4] == 0)
						{
							armCg(0);
						}
						else
						{
							Node* const c25 = Cache25CNode();
							Node* const c254 = Cache254Node();
							if (ParamWord(c25, 0x38) == 0)
							{
								uint32_t one = 1;
								AddProp869EA0(ParamNode(c254, 0x4C), 0x24, one);
								Trig86A340(ParamNode(c254, 0x4C), 0x403, nullptr);
								if (bailed())
									return;
								hud->_86B4B0(0x9F);
								p[700 / 4] = 1;
								tail();
								return;
							}
							uint32_t buf[2] = { 0x5F, 0 };
							*(float*)&buf[1] = 1.0f;
							Send869E60(ParamNode(c254, 0x3C), -19, buf);
							if (bailed())
								return;
							hud->_86B4B0(0xA9);
							p[0x2E4 / 4] = 0;
							uint32_t buf2[2] = { p[0x150 / 4], 0 };
							Send869E60(Cache25CNode(), -5, buf2);
							if (bailed())
								return;
							Trig86A340(hud, 0x11F, nullptr);
						}
						if (bailed())
							return;
						tail();
						return;
					}
					if (sub == 10)
					{
						if (p[0x32C / 4] == 0)
						{
							armCg(0);
						}
						else
						{
							Trig86A340(ParamNode(Cache254Node(), 0x4C), 0x403, nullptr);
							if (bailed())
								return;
							Trig86A340(hud, 0x11F, nullptr);
						}
						if (bailed())
							return;
						tail();
						return;
					}
					if (sub == 0xB)
					{
						if (p[0x32C / 4] == 0)
						{
							hud->_86B4B0(0xAC);
							p[0x2F0 / 4] = 0;
							hud->_86B4B0(0xB9);
							p[0x32C / 4] = 1;
							hud->_86B4B0(0xA0);
							p[0x2C0 / 4] = 1;
							hud->_86B4B0(0xA9);
							p[0x2E4 / 4] = 0;
							Trig86A340(hud, 0x29A, nullptr);
						}
						else
						{
							Node* const holder = Cache254Child(0x5C);
							uint32_t one = 1;
							AddProp869EA0(ParamNode(holder, 0x48), 0x16, one);
							Send869E60(holder, -18, nullptr);
							if (bailed())
								return;
							Trig86A340(hud, 0x11F, nullptr);
						}
						if (bailed())
							return;
						tail();
						return;
					}
					tail();
					return;
				}

				// params+0x294 != 0 branch.
				hud->_86B4B0(0x95);
				p[0x294 / 4] = 0;
				hud->_86B4B0(0x8A);
				{
					const uint32_t word = p[0x70 / 4];
					p[0x268 / 4] = 1;
					EnableWord(thread, hud, word);
				}
				if (bailed())
					return;
				DisableWord(thread, hud, p[0x58 / 4]);
				if (bailed())
					return;
				uint32_t v31 = 0, v3f = 0, v30 = 0;
				PollWord869E80(hud, 0x31, v31);
				PollWord869E80(hud, 0x3F, v3f);
				PollWord869E80(hud, 0x30, v30);
				uint32_t buf[4] = { v31, v3f, v30, 0 };
				Trig86A340(ParamNode(hud, 0x80), 0x472, buf);
				if (bailed())
					return;
				uint32_t prop = 0;
				PollSelf86A6A0(hud, 0xC4B, prop);
				Trig86A340(ParamNode(hud, 0x80), 0x473, &prop);
				if (bailed())
					return;
				Trig86A340(ParamNode(hud, 0x80), 0x47C, nullptr);
				if (bailed())
					return;
				ScriptThread::CurrentScriptNode = hud;
				Helper_6C5FE0(thread, nullptr);
				if (bailed())
					return;
				tail();
				return;
			}

			// params+0x280/+0x284 page slots set.
			if (p[0x28C / 4] == 0)
			{
				if (p[0x174 / 4] == 7 && p[0x280 / 4] == 1 &&
				    ParamWord(Cache25CNode(), 0x88) == 0 && p[0x17C / 4] == 0)
				{
					tail();
					return;
				}
				auto pageSetup = [&](uint32_t page250, uint32_t page130) {
					hud->_86B4B0(0x84);
					p[0x250 / 4] = page250;
					hud->_86B4B0(0x3C);
					p[0x130 / 4] = page130;
				};
				bool dispatched = true;
				switch (pageId)
				{
				case 5:
					pageSetup(4, 0);
					ScriptThread::CurrentScriptNode = hud;
					Helper_6B2610(thread, nullptr);
					if (bailed())
						return;
					{
						// {result, mode}: @6C8D00 reads the page mode and
						// writes the resolver result; native copies the
						// result into the value slot, then overwrites it
						// with the polled word.
						int pageBuffer[2] = { 0, 0 };
						Helper_6C8D00(thread, pageBuffer);
						uint32_t poll = (uint32_t)pageBuffer[0];
						PollWord869E80(hud, 0xC, poll);
						AddProp869EA0(hud, 0x26, poll);
					}
					Trig86A340(ParamNode(hud, 0x80), 0x474, nullptr);
					break;
				case 6:
					pageSetup(3, 0);
					ScriptThread::CurrentScriptNode = hud;
					Helper_6B2610(thread, nullptr);
					if (bailed())
						return;
					{
						// {result, mode}: the native page selector here is the
						// thread pointer (ebp at @6CAFFC, not a page index),
						// so @6C8D00 takes its empty-page bail path.
						int pageBuffer[2] = { 0, (int)(uintptr_t)thread };
						Helper_6C8D00(thread, pageBuffer);
						uint32_t poll = (uint32_t)pageBuffer[0];
						PollWord869E80(hud, 0xD, poll);
						AddProp869EA0(hud, 0x26, poll);
					}
					Trig86A340(ParamNode(hud, 0x80), 0x474, nullptr);
					break;
				case 7:
					pageSetup(6, 1);
					{
						int pageBuffer[2] = { 0, 2 }; // {result, mode}
						ScriptThread::CurrentScriptNode = hud;
						Helper_6C8D00(thread, pageBuffer);
					}
					if (bailed())
						return;
					AddProp869EA0(hud, 0x26, 0x94);
					Trig86A340(ParamNode(hud, 0x80), 0x474, nullptr);
					if (bailed())
						return;
					hud->_86B4B0(0x9B);
					p[0x2AC / 4] = 1;
					{
						uint32_t poll = 0;
						PollWord869E80(Cache398Node(), 8, poll);
						hud->_86B4B0(0x38);
						p[0x120 / 4] = poll;
						hud->_86B4B0(0x37);
						p[0x11C / 4] = p[0x120 / 4];
					}
					break;
				case 8:
					pageSetup(7, 2);
					{
						int pageBuffer[2] = { 0, 3 }; // {result, mode}
						ScriptThread::CurrentScriptNode = hud;
						Helper_6C8D00(thread, pageBuffer);
					}
					if (bailed())
						return;
					AddProp869EA0(hud, 0x26, 0x92);
					Trig86A340(ParamNode(hud, 0x80), 0x474, nullptr);
					if (bailed())
						return;
					hud->_86B4B0(0x9B);
					p[0x2AC / 4] = 1;
					{
						uint32_t poll21 = 0, pollF = 0;
						PollWord869E80(hud, 0x21, poll21);
						hud->_86B4B0(0xE9);
						PollWord869E80(hud, 0xF, pollF);
						if (hud && EntityType::IsParentOf(tTextBox, hud))
							static_cast<TextBox*>(hud)->SetTextSlotIndex((int)pollF);
						PollWord869E80(hud, 0x21, poll21);
						EnableWord(thread, hud, poll21);
					}
					break;
				case 9:
					hud->_86B4B0(0x84);
					p[0x250 / 4] = 5;
					hud->_86B4B0(0x8F);
					p[0x27C / 4] = 1;
					hud->_86B4B0(0x9B);
					p[0x2AC / 4] = 1;
					hud->_86B4B0(0x3C);
					p[0x130 / 4] = (uint32_t)-1;
					break;
				case 0xD:
					pageSetup(0xB, 3);
					{
						int pageBuffer[2] = { 0, 4 }; // {result, mode}
						ScriptThread::CurrentScriptNode = hud;
						Helper_6C8D00(thread, pageBuffer);
					}
					if (bailed())
						return;
					ScriptThread::CurrentScriptNode = hud;
					Helper_6B9FD0(thread, nullptr);
					if (bailed())
						return;
					AddProp869EA0(hud, 0x26, 0x13A);
					Trig86A340(ParamNode(hud, 0x80), 0x474, nullptr);
					break;
				case 0xC:
					pageSetup(8, 4);
					{
						int pageBuffer[2] = { 0, 5 }; // {result, mode}
						ScriptThread::CurrentScriptNode = hud;
						Helper_6C8D00(thread, pageBuffer);
					}
					if (bailed())
						return;
					ScriptThread::CurrentScriptNode = hud;
					Helper_6B9FD0(thread, nullptr);
					if (bailed())
						return;
					AddProp869EA0(hud, 0x26, 0x139);
					Trig86A340(ParamNode(hud, 0x80), 0x474, nullptr);
					break;
				case 0xE:
					pageSetup(9, 5);
					{
						int pageBuffer[2] = { 0, 6 }; // {result, mode}
						ScriptThread::CurrentScriptNode = hud;
						Helper_6C8D00(thread, pageBuffer);
					}
					if (bailed())
						return;
					ScriptThread::CurrentScriptNode = hud;
					Helper_6B9FD0(thread, nullptr);
					if (bailed())
						return;
					AddProp869EA0(hud, 0x26, 0x13B);
					Trig86A340(ParamNode(hud, 0x80), 0x474, nullptr);
					break;
				case 0xF:
					pageSetup(10, 6);
					{
						int pageBuffer[2] = { 0, 7 }; // {result, mode}
						ScriptThread::CurrentScriptNode = hud;
						Helper_6C8D00(thread, pageBuffer);
					}
					if (bailed())
						return;
					ScriptThread::CurrentScriptNode = hud;
					Helper_6B9FD0(thread, nullptr);
					if (bailed())
						return;
					AddProp869EA0(hud, 0x26, 0x13C);
					Trig86A340(ParamNode(hud, 0x80), 0x474, nullptr);
					break;
				default:
					dispatched = false;
					break;
				}
				(void)dispatched;
				if (bailed())
					return;
				// LAB_006cb0e2 tail.
				if ((int32_t)p[0x130 / 4] == 1 || (int32_t)p[0x130 / 4] == 2)
				{
					EnableWord(thread, hud, p[0x8C / 4]);
					if (bailed())
						return;
				}
				if ((int32_t)p[0x130 / 4] > 2)
				{
					EnableWord(thread, hud, p[0x84 / 4]);
					if (bailed())
						return;
				}
				if ((int32_t)p[0x130 / 4] == -1)
				{
					tail();
					return;
				}
				ScriptThread::CurrentScriptNode = hud;
				Helper_6B1260(thread, nullptr);
				if (bailed())
					return;
				tail();
				return;
			}
			if (p[0x284 / 4] == 0)
			{
				hud->_86B4B0(0xA9);
				p[0x2E4 / 4] = 0;
				hud->_86B4B0(0x1D);
				Trig86A340(hud, 0x214, nullptr);
				if (bailed())
					return;
				tail();
				return;
			}
			hud->_86B4B0(0x9B);
			p[0x2AC / 4] = 0;
			if ((int32_t)p[0x130 / 4] < 3)
			{
				if (p[0x180 / 4] != 2 && p[0x180 / 4] != 3)
				{
					tail();
					return;
				}
				hud->_86B4B0(0x1D);
				Trig86A340(hud, 0x214, nullptr);
			}
			else
			{
				hud->_86B4B0(0x1D);
				uint32_t prop = 0;
				PollSelf86A6A0(hud, 0x5B7, prop);
				if ((int32_t)prop != 4)
				{
					tail();
					return;
				}
				Trig86A340(hud, 0x49E, nullptr);
			}
			if (bailed())
				return;
			tail();
			return;
		}

		// params+0x29C != 0 path.
		if (p[300 / 4] == 1)
		{
			uint32_t poll = 0;
			PollWord869E80(Cache398Node(), 0xF, poll);
			uint32_t word = poll;
			Helper_484FE0((int*)&word);
			PollWord869E80(hud, 0x21, poll);
			DisableWord(thread, hud, poll);
			if (bailed())
				return;
		}
		if (p[0x420 / 4] == 1)
		{
			uint32_t word = (uint32_t)(uintptr_t)hud;
			Send869E60(Cache254Child(0x5C), -21, &word);
			if (bailed())
				return;
			hud->_86B4B0(0xAC);
			p[0x2F0 / 4] = 0;
			hud->_86B4B0(0xB9);
			p[0x32C / 4] = 1;
			hud->_86B4B0(0xA9);
			p[0x2E4 / 4] = 0;
			tail();
			return;
		}
		if (p[0x42C / 4] == 1)
		{
			DisableWord(thread, hud, p[0x78 / 4]);
			if (bailed())
				return;
			hud->_86B4B0(0x97);
			p[0x29C / 4] = 0;
			hud->_86B4B0(0x8E);
			p[0x278 / 4] = 1;
			hud->_86B4B0(0x4F);
			{
				const uint32_t word = p[0x70 / 4];
				p[0x17C / 4] = 0;
				EnableWord(thread, hud, word);
			}
			if (bailed())
				return;
			hud->_86B4B0(0xEE);
			p[0x420 / 4] = 0;
			hud->_86B4B0(0xF1);
			p[0x42C / 4] = 0;
			tail();
			return;
		}
		if (p[0x2A8 / 4] == 0)
		{
			if (p[0x32C / 4] == 0)
			{
				hud->_86B4B0(0xA9);
				p[0x2E4 / 4] = 0;
				hud->_86B4B0(0xAC);
				p[0x2F0 / 4] = 0;
				hud->_86B4B0(0xB9);
				p[0x32C / 4] = 1;
				hud->_86B4B0(0xA0);
				p[0x2C0 / 4] = 1;
				Trig86A340(hud, 0x29A, nullptr);
			}
			else if (p[0x174 / 4] == 1)
			{
				uint32_t buf[2] = { 0x5F, 0 };
				*(float*)&buf[1] = 1.0f;
				Send869E60(Cache254Child(0x3C), -19, buf);
				if (bailed())
					return;
				uint32_t v62 = 0, v61 = 0;
				PollSelf86A6A0(hud, 0xB62, v62);
				PollSelf86A6A0(hud, 0xB61, v61);
				uint32_t sbuf[3] = { 0, v61, 0 };
				hud->TriggerScript(0x5B, 0x11D, (const uint8_t*)sbuf);
				if (bailed())
					return;
				uint32_t zbuf[2] = { 0, 0 };
				Send869E60(Cache25CNode(), -5, zbuf);
			}
			else
			{
				Trig86A340(ParamNode(Cache254Node(), 0x4C), 0x403, nullptr);
			}
			if (bailed())
				return;
			tail();
			return;
		}
		if (p[0x32C / 4] == 0)
		{
			hud->_86B4B0(0xAC);
			p[0x2F0 / 4] = 0;
			hud->_86B4B0(0xB9);
			p[0x32C / 4] = 1;
			hud->_86B4B0(0xA0);
			p[0x2C0 / 4] = 1;
			Trig86A340(hud, 0x29A, nullptr);
			if (bailed())
				return;
			tail();
			return;
		}
		hud->_86B4B0(0x9A);
		p[0x2A8 / 4] = 0;
		Trig86A340(ParamNode(hud, 0x80), 0x475, nullptr);
		if (bailed())
			return;
		{
			Node* const c25 = Cache25CNode();
			if (c25 && c25->m_Parameters)
			{
				hud->_86B4B0(0x22);
				c25->m_Parameters[0x94 / 4] = 1;
			}
		}
		{
			uint32_t zero = 0;
			Send869E60(Cache25CNode(), -10, &zero);
		}
		if (bailed())
			return;
		Send869E60(Cache25CNode(), -23, nullptr);
		if (bailed())
			return;
		Send869E60(Cache25CNode(), -24, nullptr);
		if (bailed())
			return;
		tail();
	}

	// Purpose: shared gate for the @6CECE0/@6D5800/@6D55B0/@6AE540
	// state machines (native @48E8F0): -1 pop-exit, 1 return,
	// otherwise continue (0/other). No callstack ref means the send
	// completed synchronously and execution continues inline.
	enum class GateResult { Pop, Ret, Next };
	static GateResult Gate(ScriptThread* thread, int gateIndex)
	{
		if (!thread->HasCallStackRef())
			return GateResult::Next;
		const int result = thread->PopFromStackAndSetCurrent(gateIndex);
		if (result == -1)
			return GateResult::Pop;
		if (result == 1)
			return GateResult::Ret;
		return GateResult::Next;
	}
	static void PopExit(ScriptThread* thread)
	{
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}
	static bool GateNext(ScriptThread* thread, int gateIndex)
	{
		const GateResult result = Gate(thread, gateIndex);
		if (result == GateResult::Pop)
			PopExit(thread);
		return result == GateResult::Next;
	}
	static void FrameWaitNext(ScriptThread* thread)
	{
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
	}
	static Scriptbaked* Script263() { return (Scriptbaked*)GlobalScriptsArray[263]; } // DAT_00A3BBC0

	// Purpose: StoreMethodInformation install pairing old=Thread_6CECE0
	// (native states @6D3290/@6D6600/@6D6AC0/@6D6AF0/@6D3260/@6D6B20/
	// @6D6A90, @48CE10 field 0 / @48CDF0 field -1) -> newFunc on hud.
	// DEVIATION (documented): when dispatched through the port's
	// &Update mirror registrations the @6CECE0 element does not
	// exist and installing would leave a stale callstack ref that
	// poisons HasCallStackRef gates in the synchronous tick loop;
	// skip the install then (the installed stub/return threads are
	// not driven in the port's Update loop anyway).
	static void StoreInstall(ScriptThread* thread, int field4, void (*newFunc)(ScriptThread*), Node* hud)
	{
		auto* elem = thread->GetCurrentStackElement();
		if (elem && elem->m_FuncPtr == &Thread_6CECE0)
			thread->StoreMethodInformation(&Thread_6CECE0, field4, newFunc, hud, Script263());
	}

	// Purpose: thread handler @6AE490 (idea/state thread for methods
	// 0x464/0x4A5/0x4A6): states 1/2 pop-wait via gate 2 (-1
	// pop-exit, 1 return), other states pop; tail parks (state 1,
	// Sleeping, scene-time read, sleep-until -1).
	static void Thread_6AE490(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		if (state != 0)
		{
			if (state != 1 && state != 2)
			{
				thread->PopFromCallstack();
				return;
			}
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
		}
		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	// Purpose: thread handler @6D3860 (installed by state 0x29A):
	// page fade-in / frame-wait chain that re-stores @6CECE0.
	// State 0 runs the fade when the Cache+0x314 node exists
	// (prop 0x28 = 1.0f, send -4 {node, 0.3f} to Cache254+0x60),
	// then state 1 sleeps 0.3s; 2/3 gate 3 then frame-wait at 4;
	// 4/5 gate 5 then frame-wait at 6; 6/7 gate 7 then re-store
	// @6CECE0 (@48CDF0); 8 gates once more and pops.
	static void Thread_6D3860(ScriptThread* thread)
	{
		Node* const hud = thread->CurrentCallStackNode();
		if (!hud)
			return;
		switch (thread->CurrentStackState())
		{
		case 0:
			break;
		case 1:
			goto case_1;
		case 2:
		case 3:
			if (thread->HasCallStackRef())
			{
				const GateResult g = Gate(thread, 3);
				if (g == GateResult::Pop) { PopExit(thread); return; }
				if (g == GateResult::Ret) return;
			}
			thread->SetCurrentStackState(4);
			FrameWaitNext(thread);
			return;
		case 4:
		case 5:
			if (thread->HasCallStackRef())
			{
				const GateResult g = Gate(thread, 5);
				if (g == GateResult::Pop) { PopExit(thread); return; }
				if (g == GateResult::Ret) return;
			}
			thread->SetCurrentStackState(6);
			FrameWaitNext(thread);
			return;
		case 6:
		case 7:
			if (thread->HasCallStackRef())
			{
				const GateResult g = Gate(thread, 7);
				if (g == GateResult::Pop) { PopExit(thread); return; }
				if (g == GateResult::Ret) return;
			}
			ScriptThread::CurrentScriptNode = hud;
			thread->StoreMethodInformation(&Thread_6D3860, -1, &Thread_6CECE0, hud, Script263());
			[[fallthrough]];
		case 8:
			if (thread->HasCallStackRef() && Gate(thread, 8) == GateResult::Ret)
				return;
			PopExit(thread);
			return;
		default:
			PopExit(thread);
			return;
		}
		{
			Node* const c314 = ParamNode(CacheScriptNode, 0x314);
			if (!c314)
			{
				thread->SetCurrentStackState(6);
				FrameWaitNext(thread);
				return;
			}
			float one = 1.0f;
			c314->CallPropertySetter(0x28, &one);
			uint32_t buf[2] = { (uint32_t)(uintptr_t)c314, 0x3E99999A };
			Send869E60(Cache254Child(0x60), -4, buf);
		}
	case_1:
		if (!thread->HasCallStackRef())
		{
			thread->SetCurrentStackState(2);
			thread->SetSleepTime(0.3f, true); // 0x3E99999A
			return;
		}
		{
			const GateResult g = Gate(thread, 1);
			if (g == GateResult::Pop) { PopExit(thread); return; }
			if (g == GateResult::Ret) return;
			thread->SetCurrentStackState(2);
			thread->SetSleepTime(0.3f, true);
		}
	}

	// Purpose: thread handler @6D32E0 (installed by state 0x4A1).
	// State 0 selects the focused entry (params+0x240 list at
	// params+0x24C, or the params+0xB0 list at params+0xCC when the
	// +0x28C latch is set), then offsets its text box: scale by 0.95
	// and nudge X then Y by +2 (journal 0x80/0x1C), then sleeps 0.1s
	// at state 1. States 1/2 gate 2 and write the saved scale/pos
	// back to the box; state 3 gates 3. Every other exit journals
	// 0xA0, arms the params+0x2C0 one-shot, re-stores @6CECE0, drops
	// ten stack words and pops.
	static void Thread_6D32E0(ScriptThread* thread)
	{
		Node* const hud = thread->CurrentCallStackNode();
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		auto dropAndPop = [&]() {
			for (int i = 0; i < 10; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int index) -> int {
			if (!thread->HasCallStackRef())
				return 0; // no pending call: continue inline
			return thread->PopFromStackAndSetCurrent(index);
		};
		switch (thread->CurrentStackState())
		{
		case 0:
		{
			thread->AdjustStackSize(10);
			int& slot0 = thread->CurrentLocalSlot(0);
			if (p[0x280 / 4] == 0 && p[0x284 / 4] == 0)
			{
				hud->_86B4B0(0x80);
				slot0 = (int)ListNodeWord((std::vector<char>*)(uintptr_t)p[0x240 / 4], (unsigned)p[0x24C / 4]);
			}
			else if (p[0x28C / 4] != 0)
			{
				hud->_86B4B0(0x1C);
				slot0 = (int)ListNodeWord((std::vector<char>*)(uintptr_t)p[0xB0 / 4], (unsigned)p[0xCC / 4]);
			}
			Node* const target = WordNode((uint32_t)slot0);
			if (target)
			{
				Vector4f v;
				static_cast<TextBox*>(target)->GetTextScale(v);
				*(float*)&thread->CurrentLocalSlot(1) = v.x;
				*(float*)&thread->CurrentLocalSlot(2) = v.y;
				*(float*)&thread->CurrentLocalSlot(3) = v.z;
				target->GetPos(v);
				*(float*)&thread->CurrentLocalSlot(4) = v.x;
				*(float*)&thread->CurrentLocalSlot(5) = v.y;
				*(float*)&thread->CurrentLocalSlot(6) = v.z;
				target->GetPos(v);
				*(float*)&thread->CurrentLocalSlot(7) = v.x;
				*(float*)&thread->CurrentLocalSlot(8) = v.y;
				*(float*)&thread->CurrentLocalSlot(9) = v.z;
				Vector4f scale;
				scale.x = (*(float*)&thread->CurrentLocalSlot(1)) * 0.95f;
				scale.y = (*(float*)&thread->CurrentLocalSlot(2)) * 0.95f;
				scale.z = (*(float*)&thread->CurrentLocalSlot(3)) * 0.95f;
				scale.a = 0.f;
				static_cast<TextBox*>(target)->SetTextScale((const float*)&scale);
				target->GetPos(v);
				target->SetPos(Vector4f(v.x + 2.0f, v.y, v.z, 0.f));
				target->GetPos(v);
				target->SetPos(Vector4f(v.x, v.y + 2.0f, v.z, 0.f));
				thread->SetCurrentStackState(1);
				thread->SetSleepTime(0.1f, true); // 0x3DCCCCCD
				return;
			}
			break;
		}
		case 1:
		case 2:
		{
			const int r = gate(2);
			if (r == 1)
				return;
			if (r == -1)
			{
				dropAndPop();
				return;
			}
			Node* const target = WordNode((uint32_t)thread->CurrentLocalSlot(0));
			if (target)
			{
				Vector4f v;
				v.x = *(float*)&thread->CurrentLocalSlot(1);
				v.y = *(float*)&thread->CurrentLocalSlot(2);
				v.z = *(float*)&thread->CurrentLocalSlot(3);
				v.a = 0.f;
				static_cast<TextBox*>(target)->SetTextScale((const float*)&v);
				v.x = *(float*)&thread->CurrentLocalSlot(4);
				v.y = *(float*)&thread->CurrentLocalSlot(5);
				v.z = *(float*)&thread->CurrentLocalSlot(6);
				v.a = 0.f;
				target->SetPos(v);
			}
			break;
		}
		case 3:
			if (!thread->HasCallStackRef())
			{
				dropAndPop();
				return;
			}
			if (thread->PopFromStackAndSetCurrent(3) == 1)
				return;
			dropAndPop();
			return;
		default:
			dropAndPop();
			return;
		}
		hud->_86B4B0(0xA0);
		p[0x2C0 / 4] = 1;
		StoreInstall(thread, -1, &Thread_6CECE0, hud);
		if (!thread->HasCallStackRef())
		{
			dropAndPop();
			return;
		}
		if (thread->PopFromStackAndSetCurrent(3) == 1)
			return;
		dropAndPop();
	}

	// Purpose: thread handler @6D3A30 (installed by state 0x49D): the
	// page-close state machine. State 0 resets the fade/latch set; 1
	// sleeps 0.3s; 2/3, 4/5, 6/7 gate then frame-wait or send; 8
	// resolves the page entry and arms -10; 9..0x10 update the menu
	// type and trigger the close scripts; 0x11..0x13 clear the latches,
	// run @6BC580 and trigger 0x46D; 0x14..0x17 send -0x13/-5 and set
	// params+0x2E0. Every state ends by re-storing @6CECE0 and popping
	// two stack words.
	static void Thread_6D3A30(ScriptThread* thread)
	{
		Node* const hud = thread->CurrentCallStackNode();
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		Node* const menu80 = WordNode(p[0x80 / 4]);
		enum Step { Next, Ret, Done };
		auto fail = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gateStep = [&](int index) -> Step {
			if (!thread->HasCallStackRef())
				return Next;
			const int r = thread->PopFromStackAndSetCurrent(index);
			if (r == 1)
				return Ret;
			if (r == -1)
			{
				fail();
				return Done;
			}
			return Next;
		};
		auto tailInstall = [&]() {
			StoreInstall(thread, -1, &Thread_6CECE0, hud);
			if (thread->HasCallStackRef() && thread->PopFromStackAndSetCurrent(0x18) == 1)
				return;
			fail();
		};
		auto elem290 = [&](uint32_t listWord, int index) -> uint32_t {
			DataType* const type = (DataType*)GlobalScriptsArray[290];
			if (!listWord || !type)
				return 0;
			const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
			if (!mid)
				return 0;
			const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
			if (!base)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)type + 0x24);
			return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
		};

		switch (thread->CurrentStackState())
		{
		case 0:
			thread->AdjustStackSize(2);
			if (p[0x2B8 / 4] != 0)
			{
				hud->_86B4B0(0x9E);
				p[0x2B8 / 4] = 0;
				hud->_86B4B0(0xA9);
				p[0x2E4 / 4] = 0;
				float one = 1.0f;
				SetProp86A6C0(WordNode(CacheWord(0x32C)), 0x28, &one);
				uint32_t buf[2] = { CacheWord(0x314), 0x3E99999A };
				Send869E60(WordNode(CacheWord(0x2E4)), -4, buf);
			}
			else if (p[0x2BC / 4] == 1)
			{
				hud->_86B4B0(0x9F);
				p[0x2BC / 4] = 0;
				thread->SetCurrentStackState(0x14);
				FrameWaitNext(thread);
				return;
			}
			else
			{
				tailInstall();
				return;
			}
			[[fallthrough]];
		case 1:
			if (!thread->HasCallStackRef())
			{
				thread->SetCurrentStackState(2);
				thread->SetSleepTime(0.3f, true); // 0x3E99999A
				return;
			}
			{
				const int r = thread->PopFromStackAndSetCurrent(1);
				if (r == 1)
					return;
				if (r == -1)
				{
					fail();
					return;
				}
				thread->SetCurrentStackState(2);
				thread->SetSleepTime(0.3f, true); // 0x3E99999A
				return;
			}
		case 2:
		case 3:
			{
				const Step s = gateStep(3);
				if (s == Ret) return;
				if (s == Done) return;
			}
			thread->SetCurrentStackState(4);
			FrameWaitNext(thread);
			return;
		case 4:
		case 5:
			{
				const Step s = gateStep(5);
				if (s == Ret) return;
				if (s == Done) return;
			}
			thread->SetCurrentStackState(6);
			FrameWaitNext(thread);
			return;
		case 6:
		case 7:
			{
				const Step s = gateStep(7);
				if (s == Ret) return;
				if (s == Done) return;
			}
			hud->_86B4B0(0xAC);
			p[0x2F0 / 4] = 0;
			Send869E60(Cache25CNode(), -0x12, nullptr);
			[[fallthrough]];
		case 8:
			{
				const Step s = gateStep(8);
				if (s == Ret) return;
				if (s == Done) return;
			}
			{
				Node* const cache25C = Cache25CNode();
				cache25C->_86B4B0(0x1A);
				if (cache25C->m_Parameters)
					cache25C->m_Parameters[0x74 / 4] = 1;
				cache25C->_86B4B0(4);
				const uint32_t record = elem290(ParamWord(cache25C, 0x1C), (int)ParamWord(cache25C, 0x38));
				Node* const entry = WordNode(record
					? *(const uint32_t*)((const char*)(uintptr_t)record + 0x10) : 0);
				uint32_t value = 0;
				PollWord869E80(entry, 0x17, value);
				thread->CurrentLocalSlot(0) = (int)value;
				uint32_t one = 1;
				Send869E60(cache25C, -0xA, &one);
			}
			[[fallthrough]];
		case 9:
			{
				const Step s = gateStep(9);
				if (s == Ret) return;
				if (s == Done) return;
			}
			p[0x174 / 4] = ParamWord(Cache264Node(), 0x50);
			hud->_86B4B0(0x4D);
			ScriptThread::CurrentScriptNode = hud;
			Helper_6B0F80(thread, nullptr);
			[[fallthrough]];
		case 0xA:
			{
				const Step s = gateStep(0xA);
				if (s == Ret) return;
				if (s == Done) return;
			}
			Trig86A340(menu80, 0x475, nullptr);
			[[fallthrough]];
		case 0xB:
			{
				const Step s = gateStep(0xB);
				if (s == Ret) return;
				if (s == Done) return;
			}
			Trig86A340(menu80, 0x46E, nullptr);
			[[fallthrough]];
		case 0xC:
			{
				const Step s = gateStep(0xC);
				if (s == Ret) return;
				if (s == Done) return;
			}
			Trig86A340(menu80, 0x46F, nullptr);
			[[fallthrough]];
		case 0xD:
			{
				const Step s = gateStep(0xD);
				if (s == Ret) return;
				if (s == Done) return;
			}
			hud->_86B4B0(0x32);
			p[0x108 / 4] = 0;
			{
				uint32_t target = p[0xA0 / 4];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, (int*)&target);
			}
			[[fallthrough]];
		case 0xE:
			{
				const Step s = gateStep(0xE);
				if (s == Ret) return;
				if (s == Done) return;
			}
			{
				uint32_t target = p[0xA4 / 4];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, (int*)&target);
			}
			[[fallthrough]];
		case 0xF:
			{
				const Step s = gateStep(0xF);
				if (s == Ret) return;
				if (s == Done) return;
			}
			{
				uint32_t target = p[0xA8 / 4];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, (int*)&target);
			}
			[[fallthrough]];
		case 0x10:
			{
				const Step s = gateStep(0x10);
				if (s == Ret) return;
				if (s == Done) return;
			}
			{
				uint32_t target = p[0xAC / 4];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, (int*)&target);
			}
			[[fallthrough]];
		case 0x11:
			{
				const Step s = gateStep(0x11);
				if (s == Ret) return;
				if (s == Done) return;
			}
			if (thread->CurrentLocalSlot(0) != 0)
			{
				hud->_86B4B0(0xA8);
				p[0x2E0 / 4] = 1;
				tailInstall();
				return;
			}
			hud->_86B4B0(0xB9);
			p[0x32C / 4] = 0;
			hud->_86B4B0(0xA8);
			p[0x2E0 / 4] = 0;
			hud->_86B4B0(0xA5);
			p[0x2D4 / 4] = 1;
			hud->_86B4B0(0xAB);
			p[0x2EC / 4] = 1;
			hud->_86B4B0(0xAC);
			p[0x2F0 / 4] = 0;
			hud->_86B4B0(0x59);
			p[0x1A4 / 4] = 0;
			hud->_86B4B0(0xA9);
			p[0x2E4 / 4] = 1;
			thread->CurrentLocalSlot(1) =
				(int)ParamWord(ParamNode(Cache254Node(), 0x5C), 0x4C);
			ScriptThread::CurrentScriptNode = hud;
			Helper_6BC580(thread, nullptr);
			[[fallthrough]];
		case 0x12:
			{
				const Step s = gateStep(0x12);
				if (s == Ret) return;
				if (s == Done) return;
			}
			Trig86A340(menu80, 0x46D, nullptr);
			[[fallthrough]];
		case 0x13:
			{
				const Step s = gateStep(0x13);
				if (s == Ret) return;
				if (s == Done) return;
			}
			tailInstall();
			return;
		case 0x14:
		case 0x15:
			{
				const Step s = gateStep(0x15);
				if (s == Ret) return;
				if (s == Done) return;
			}
			hud->_86B4B0(0xA9);
			p[0x2E4 / 4] = 0;
			{
				uint32_t buf[2] = { 0x5F, 0x3F800000 };
				Send869E60(Cache254Child(0x3C), -0x13, buf);
			}
			[[fallthrough]];
		case 0x16:
			{
				const Step s = gateStep(0x16);
				if (s == Ret) return;
				if (s == Done) return;
			}
			{
				uint32_t zeros[2] = { 0, 0 };
				Send869E60(Cache25CNode(), -5, zeros);
			}
			[[fallthrough]];
		case 0x17:
			{
				const Step s = gateStep(0x17);
				if (s == Ret) return;
				if (s == Done) return;
			}
			hud->_86B4B0(0xA8);
			p[0x2E0 / 4] = 1;
			tailInstall();
			return;
		case 0x18:
			if (thread->HasCallStackRef() && thread->PopFromStackAndSetCurrent(0x18) == 1)
				return;
			fail();
			return;
		default:
			fail();
			return;
		}
	}

	// DEVIATION (documented stub): thread handler @6D4270 is
	// installed by state 0x49E but its body is not yet ported. The
	// park body preserves method dispatch (state handlers are
	// selected by matching this thread pointer in the callstack).
	static void Thread_6D4270(ScriptThread* thread) { Park(thread); }

	// Purpose: @6C7810 head: resolve the current page's sub-action
	// (params+0x2D8) and detail word (params+0x2DC) from the
	// Cache254->0x5C page node, the Common+0x84 nodes and the menu
	// type (params+0x154), journaling 0xA6/0xA7 around the writes.
	// Values: 3 (page has a 0x38 record), 0xA (normal page), 0xB
	// (menu-type 0 with a page word), 1 (+0x14C set). Called from
	// Thread_6CECE0 case 0 after +0x330 is set and Helper_6B02A0
	// runs (@6CFA4E..@6CFA92). The remainder of @6C7810 (@6C7B96
	// onward: page text/position passes, including the @6B34E0 text
	// pass in this helper's +0x14C branch) is a documented stub
	// outside the +0x2D8 scope.
	static void Helper_6C7810_PageSub(ScriptThread* thread)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		auto bailed = [&]() { return thread->HasCallStackRef(); };
		auto pollSelf = [&](Node* node, uint32_t prop, uint32_t& out) {
			PollSelf86A6A0(node, prop, out);
		};
		auto pollMenu = [&](uint32_t prop, uint32_t& out) {
			PollWord869E80(ParamNode(hud, 0x80), prop, out);
		};

		Helper_6B1260(thread, nullptr);
		if (bailed())
			return;
		Node* const pageNode = Cache254Child(0x5C);
		Send869E60(pageNode, -10, nullptr);
		if (bailed())
			return;
		const uint32_t pageWord = ParamWord(pageNode, 0x4C);

		// Shared tails of the @6C7972..@6C7B03 decision tree.
		auto tailA7 = [&]() {
			hud->_86B4B0(0xA6);
			p[0x2D8 / 4] = 0xA;
			hud->_86B4B0(0xA7);
			p[0x2DC / 4] = 0;
		};
		auto tailB03 = [&]() {
			uint32_t v = 0;
			pollMenu(0x48, v);
			hud->_86B4B0(0xA7);
			p[0x2DC / 4] = 0xA;
		};
		auto tailA19 = [&]() {
			uint32_t v = 0;
			pollMenu(0x48, v);
			tailA7();
		};
		auto tailAD9 = [&]() {
			uint32_t v = 0;
			pollMenu(0x49, v);
			hud->_86B4B0(0xA6);
			p[0x2D8 / 4] = 0xB;
			tailB03();
		};
		auto l7972 = [&]() {
			if (pageWord != 0)
			{
				tailA19();
				return;
			}
			if (ParamWord(Cache25CNode(), 0x38) != 0)
			{
				tailAD9();
				return;
			}
			uint32_t v = 0;
			pollMenu(0x3C, v);
			hud->_86B4B0(0xA6);
			p[0x2D8 / 4] = 3;
			tailB03();
		};
		auto menuSwitch = [&]() {
			const uint32_t menuType = p[0x154 / 4];
			if (menuType == 2)
			{
				uint32_t v = 0;
				pollMenu(0x48, v);
				tailA7();
			}
			else if (menuType == 1)
			{
				uint32_t v = 0;
				pollMenu(0x40, v);
				hud->_86B4B0(0xA6);
				pollMenu(0x47, v);
				p[0x2D8 / 4] = 3;
				hud->_86B4B0(0xA7);
				p[0x2DC / 4] = 2;
			}
			else if (menuType == 0)
			{
				if (pageWord != 0)
					tailA19();
				else
					tailAD9();
			}
		};

		if (p[0x14C / 4] != 0)
		{
			uint32_t v = 0;
			pollMenu(0x3B, v);
			hud->_86B4B0(0xA6);
			p[0x2D8 / 4] = 1;
			hud->_86B4B0(0xA7);
			p[0x2DC / 4] = 0;
			// @6B34E0 page text pass: documented stub (separate body).
			return;
		}

		Node* const common84 = ParamNode(CommonScriptNode, 0x84);
		Node* const propNode = ParamNode(common84, 0x58);
		bool skipCompare = false;
		uint32_t polled = 0;
		pollSelf(propNode, 0xA7A, polled);
		if (polled == 0x1C)
			skipCompare = true;
		else if (ParamWord(ParamNode(common84, 0x48), 0x6C) == 0x13)
			skipCompare = true;
		if (!skipCompare)
		{
			uint32_t f0 = 0, f1 = 0;
			pollSelf(propNode, 0x618, f0);
			pollSelf(propNode, 0x619, f1);
			const float x0 = *reinterpret_cast<const float*>(&f0);
			const float x1 = *reinterpret_cast<const float*>(&f1);
			if (x0 < x1)
			{
				menuSwitch();
				return;
			}
		}
		l7972();
	}

	// Purpose: menu thread handler @6CECE0 (the HUD_intermission
	// main thread; locals x11). Case 0 adjusts the stack by 15,
	// zeroes locals 0/14, journals 0x40 on Cache+0x254 (clearing
	// its +0x114), consumes the +0x418/+0x41C slots (the latter
	// re-sends 0x3C2 with params+0x434), Trig(0x49D) when +0x2E0
	// is set, then the one-shots +0x2C0/+0x2C4/+0x2C8 gated 3/4/5,
	// the Cache+0x314 fade-in (prop 0x28 = 1.0f, send -5 to
	// Cache254->0x60) and the +0x2EC close branch. The close branch
	// then runs the @6CFA4E page activation (Helper_6B02A0) and the
	// @6C7810 +0x2D8/+0x2DC page sub-action head
	// (Helper_6C7810_PageSub). The rest of the case-0 body (float
	// setup + menu-type dispatch, natives @6CEDxx onward) and cases
	// 1..0x5C continuations are documented stubs: they gate and park
	// (Update drives the tick loop).
	static void Thread_6CECE0(ScriptThread* thread)
	{
		Node* const hud = thread->CurrentCallStackNode();
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		const int state = thread->CurrentStackState();
		if (state != 0)
		{
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(state);
				if (result == -1)
				{
					PopExit(thread);
					return;
				}
				if (result == 1)
					return;
			}
			thread->SetCurrentStackState(1);
			thread->SetSleepFlags(true, false);
			thread->GetSceneTime();
			thread->SetSleepUntil(-1);
			return;
		}

		thread->AdjustStackSize(0xF);
		thread->CurrentLocalSlot(0xE) = 0;
		thread->CurrentLocalSlot(0) = 0;
		ScriptThread::CurrentScriptNode = hud;

		Node* const c254 = Cache254Node();
		if (c254)
			c254->_86B4B0(0x40);
		if (c254 && c254->m_Parameters)
			c254->m_Parameters[0x114 / 4] = 0;
		if (p[0x418 / 4] == 1)
		{
			hud->_86B4B0(0xEC);
			p[0x418 / 4] = 0;
		}
		if (p[0x41C / 4] == 1)
		{
			hud->_86B4B0(0xED);
			uint32_t buf = p[0x434 / 4];
			p[0x41C / 4] = 0;
			hud->TriggerGlobalScript(0x3C2, &buf);
			if (!GateNext(thread, 1))
				return;
		}
		if (p[0x2E0 / 4] != 0)
		{
			Trig86A340(hud, 0x49D, nullptr);
			if (!GateNext(thread, 2))
				return;
		}
		if (p[0x2C0 / 4] != 0)
		{
			hud->_86B4B0(0xA0);
			p[0x2C0 / 4] = 0;
			Helper_6CA2D0(thread);
			if (!GateNext(thread, 3))
				return;
		}
		else if (p[0x2C4 / 4] != 0)
		{
			hud->_86B4B0(0xA1);
			p[0x2C4 / 4] = 0;
			Helper_6CD890(thread);
			if (!GateNext(thread, 4))
				return;
		}
		else if (p[0x2C8 / 4] != 0)
		{
			hud->_86B4B0(0xA2);
			p[0x2C8 / 4] = 0;
			Helper_6C5CE0(thread);
			if (!GateNext(thread, 5))
				return;
		}
		{
			Node* const c314 = ParamNode(CacheScriptNode, 0x314);
			if (c314)
			{
				bool disabled = false;
				c314->IsDisabled(&disabled);
				uint32_t fbits = 0;
				PollSelf86A6A0(c314, 0x28, fbits);
				if (!disabled && *(const float*)&fbits > 0.f)
				{
					float one = 1.0f;
					c314->CallPropertySetter(0x28, &one);
					uint32_t buf[2] = { (uint32_t)(uintptr_t)c314, 0x3E99999A };
					Send869E60(Cache254Child(0x60), -5, buf);
					if (!GateNext(thread, 6))
						return;
				}
			}
		}
		if (p[0x2EC / 4] != 0)
		{
			hud->_86B4B0(0xAB);
			p[0x2EC / 4] = 0;
			DisableWord(thread, hud, CacheWord(0x29C));
			if (!GateNext(thread, 7))
				return;
			uint32_t prop = 0;
			PollSelf86A6A0(hud, 0xC3C, prop);
			DisableWord(thread, hud, prop);
			if (!GateNext(thread, 8))
				return;
			hud->_86B4B0(0xBA);
			// @6CFA4E..@6CFA92: mark the page active, place the entry
			// boxes and fill the +0x2D8/+0x2DC page sub-action.
			p[0x330 / 4] = 1;
			Helper_6B02A0(thread, nullptr);
			if (thread->HasCallStackRef())
				return;
			Helper_6C7810_PageSub(thread);
			if (thread->HasCallStackRef())
				return;
			// The remaining case-0 body is a documented stub (see header).
		}
		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	// Purpose: close machine @6D5800 (thread for 0x3C2/0x3C3 first
	// registrations; locals truth + number). Case 0 disables the
	// +0x7C/+0x8C/+0x70 nodes and prop 0xE74, TrigScript
	// (0x48,0xD3) with Cache+0x2D4, positions the countdown sprite
	// (SetPos {87,184}, SetSpriteSize {669,380,1}), formats the
	// 15-second countdown into TrigScript(0x46,0xD1), Trig(0x472/
	// 0x473) value sends, AddProp 0x26 + Trig(0x474), and the
	// LAB_006d5dfa decrement loop (slot1 -= RealTimePassed per
	// tick, gate 0x11 frame-waits at state 0x12); the tail
	// re-enables the page nodes, Trig(0x470), AddProp 0x26=0x94 +
	// Trig(0x474), Helper_6C5FE0, and re-stores @6CECE0.
	static void Machine_6D5800(ScriptThread* thread)
	{
		Node* const hud = thread->CurrentCallStackNode();
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		ScriptThread::CurrentScriptNode = hud;
		int& slot0 = thread->CurrentLocalSlot(0);
		float& slot1 = *(float*)&thread->CurrentLocalSlot(1);
		const int state = thread->CurrentStackState();
		char textBuf[32] = {};

		switch (state)
		{
		case 0:
			thread->AdjustStackSize(2);
			slot0 = 0;
			slot1 = 15.0f; // 0x41700000
			DisableWord(thread, hud, p[0x7C / 4]);
			[[fallthrough]];
		case 1:
			if (!GateNext(thread, 1))
				return;
			DisableWord(thread, hud, p[0x8C / 4]);
			[[fallthrough]];
		case 2:
			if (!GateNext(thread, 2))
				return;
			DisableWord(thread, hud, p[0x70 / 4]);
			[[fallthrough]];
		case 3:
			if (!GateNext(thread, 3))
				return;
			{
				uint32_t prop = 0;
				PollSelf86A6A0(hud, 0xE74, prop);
				DisableWord(thread, hud, prop);
			}
			[[fallthrough]];
		case 4:
			if (!GateNext(thread, 4))
				return;
			{
				uint32_t buf = CacheWord(0x2D4);
				hud->TriggerScript(0x48, 0xD3, (const uint8_t*)&buf);
			}
			[[fallthrough]];
		case 5:
			if (!GateNext(thread, 5))
				return;
			hud->SetPos(Vector4f(87.f, 184.f, 0.f, 0.f));
			static_cast<Sprite*>(hud)->SetSpriteSize(Vector4f(669.f, 380.f, 1.f, 0.f));
			std::snprintf(textBuf, sizeof(textBuf), "%d", (int)slot1);
			{
				uint32_t buf[2] = { 0, (uint32_t)(uintptr_t)textBuf };
				hud->TriggerScript(0x46, 0xD1, (const uint8_t*)buf);
			}
			[[fallthrough]];
		case 6:
			if (!GateNext(thread, 6))
				return;
			if (EntityType::IsParentOf(tTextBox, hud))
				static_cast<TextBox*>(hud)->SetTextSlotIndex(0x160);
			EnableWord(thread, hud, p[0x78 / 4]);
			[[fallthrough]];
		case 7:
			if (!GateNext(thread, 7))
				return;
			{
				uint32_t buf[4] = { 0, 0, 0, 0 };
				Trig86A340(ParamNode(hud, 0x80), 0x472, buf);
			}
			[[fallthrough]];
		case 8:
			if (!GateNext(thread, 8))
				return;
			{
				uint32_t buf = 0xC2C80000; // -100.0f
				Trig86A340(ParamNode(hud, 0x80), 0x473, &buf);
			}
			[[fallthrough]];
		case 9:
			if (!GateNext(thread, 9))
				return;
			{
				uint32_t v35 = 0, v36 = 0;
				PollWord869E80(hud, 0x35, v35);
				PollWord869E80(hud, 0x36, v36);
				uint32_t buf[4] = { v35, v36, 0, 1 };
				Trig86A340(ParamNode(hud, 0x80), 0x472, buf);
			}
			[[fallthrough]];
		case 10:
			if (!GateNext(thread, 10))
				return;
			{
				uint32_t prop = 0;
				PollSelf86A6A0(hud, 0xC4B, prop);
				Trig86A340(ParamNode(hud, 0x80), 0x473, &prop);
			}
			[[fallthrough]];
		case 11:
			if (!GateNext(thread, 11))
				return;
			AddProp869EA0(hud, 0x26, 0xCD);
			Trig86A340(ParamNode(hud, 0x80), 0x474, nullptr);
			[[fallthrough]];
		case 12:
			if (!GateNext(thread, 12))
				return;
			{
				uint32_t word = p[0x11C / 4];
				ScriptThread::CurrentScriptNode = CacheScriptNode;
				Helper_4AB940(thread, (int*)&word);
				ScriptThread::CurrentScriptNode = hud;
			}
			[[fallthrough]];
		case 13:
			if (!GateNext(thread, 13))
				return;
			{
				uint32_t poll = 0;
				PollWord869E80(hud, 0x20, poll);
				DisableWord(thread, hud, poll);
			}
			[[fallthrough]];
		case 14:
			if (!GateNext(thread, 14))
				return;
			if (p[300 / 4] == 1)
			{
				uint32_t poll = 0;
				PollWord869E80(hud, 0x21, poll);
				if (EntityType::IsParentOf(tTextBox, hud))
					static_cast<TextBox*>(hud)->SetTextSlotIndex(0x150);
				PollWord869E80(hud, 0x21, poll);
				EnableWord(thread, hud, poll);
			}
			[[fallthrough]];
		case 15:
			if (!GateNext(thread, 15))
				return;
			goto lab_dfa;
		case 0x12:
		case 0x13:
			if (!GateNext(thread, 0x13))
				return;
			goto lab_dfa;
		case 0x14:
			if (!GateNext(thread, 0x14))
				return;
			{
				uint32_t word = p[0x120 / 4];
				ScriptThread::CurrentScriptNode = CacheScriptNode;
				Helper_4AB940(thread, (int*)&word);
				ScriptThread::CurrentScriptNode = hud;
			}
			[[fallthrough]];
		case 0x15:
			if (!GateNext(thread, 0x15))
				return;
			goto lab_dfa_addprops;
		case 0x16:
			if (!GateNext(thread, 0x16))
				return;
			goto gate16_block;
		case 0x17:
			if (!GateNext(thread, 0x17))
				return;
			goto gate17_block;
		case 0x18:
			if (!GateNext(thread, 0x18))
				return;
			goto gate18_block;
		case 0x19:
			if (!GateNext(thread, 0x19))
				return;
			goto gate19_block;
		case 0x1A:
			if (!GateNext(thread, 0x1A))
				return;
			goto gate1a_block;
		case 0x1B:
			if (!GateNext(thread, 0x1B))
				return;
			goto gate1b_block;
		case 0x1C:
			if (!GateNext(thread, 0x1C))
				return;
			goto gate1c_block;
		case 0x1D:
			if (!GateNext(thread, 0x1D))
				return;
			goto gate1d_block;
		case 0x1E:
			if (thread->HasCallStackRef() && thread->PopFromStackAndSetCurrent(0x1E) == 1)
				return;
			PopExit(thread);
			return;
		default:
			PopExit(thread);
			return;
		}

	lab_dfa:
		if (slot1 > 0.f)
		{
			slot1 -= Scene::RealTimePassed;
			std::snprintf(textBuf, sizeof(textBuf), "%d", (int)slot1);
			{
				uint32_t buf[2] = { 0, (uint32_t)(uintptr_t)textBuf };
				hud->TriggerScript(0x46, 0xD1, (const uint8_t*)buf);
			}
			if (!GateNext(thread, 0x10))
				return;
			if (EntityType::IsParentOf(tTextBox, hud))
				static_cast<TextBox*>(hud)->SetTextSlotIndex(0x160);
			ScriptThread::CurrentScriptNode = hud;
			Helper_6AEBA0(thread, nullptr);
			if (!GateNext(thread, 0x11))
				return;
			thread->SetCurrentStackState(0x12);
			FrameWaitNext(thread);
			return;
		}
		if (slot0 == 1)
		{
			hud->_86B4B0(0x38);
			p[0x120 / 4] = p[0x11C / 4];
		}
		else
		{
			uint32_t local10[2] = { 0x14, p[0x120 / 4] };
			ScriptThread::CurrentScriptNode = hud;
			Helper_6BA420(thread, (int*)local10);
			if (!GateNext(thread, 0x14))
				return;
			{
				uint32_t word = p[0x120 / 4];
				ScriptThread::CurrentScriptNode = CacheScriptNode;
				Helper_4AB940(thread, (int*)&word);
				ScriptThread::CurrentScriptNode = hud;
			}
			if (!GateNext(thread, 0x15))
				return;
		}

	lab_dfa_addprops:
		AddProp869EA0(Cache398Node(), 8, p[0x120 / 4]);
		hud->_86B4B0(0x1D);
		AddProp869EA0(Cache398Node(), 0x11, p[0x120 / 4]);
		ScriptThread::CurrentScriptNode = hud;
		Helper_6BAC70(thread, nullptr);
		if (!GateNext(thread, 0x16))
			return;

	gate16_block:
		hud->_86B4B0(0xC2);
		{
			const uint32_t word = p[0x7C / 4];
			p[0x360 / 4] = 0;
			EnableWord(thread, hud, word);
		}
		if (!GateNext(thread, 0x17))
			return;

	gate17_block:
		EnableWord(thread, hud, p[0x8C / 4]);
		if (!GateNext(thread, 0x18))
			return;

	gate18_block:
		EnableWord(thread, hud, p[0x70 / 4]);
		if (!GateNext(thread, 0x19))
			return;

	gate19_block:
		DisableWord(thread, hud, p[0x78 / 4]);
		if (!GateNext(thread, 0x1A))
			return;

	gate1a_block:
		hud->_86B4B0(0x23);
		p[0xCC / 4] = 0;
		Trig86A340(hud, 0x470, nullptr);
		if (!GateNext(thread, 0x1B))
			return;

	gate1b_block:
		AddProp869EA0(hud, 0x26, 0x94);
		Trig86A340(ParamNode(hud, 0x80), 0x474, nullptr);
		if (!GateNext(thread, 0x1C))
			return;

	gate1c_block:
		ScriptThread::CurrentScriptNode = hud;
		Helper_6C5FE0(thread, nullptr);
		if (!GateNext(thread, 0x1D))
			return;

	gate1d_block:
		thread->StoreMethodInformation(&Machine_6D5800, -1, &Thread_6CECE0, hud, Script263());
		if (thread->HasCallStackRef() && thread->PopFromStackAndSetCurrent(0x1E) == 1)
			return;
		PopExit(thread);
	}

	// Purpose: fade thread @6D55B0 (installed by state 0x20F;
	// locals truth + number). Case 0 zeroes slot0, sets slot1 =
	// -1.0f, SetTextSlotIndex(0x12) and enables params+0x78, then
	// sleeps 3s (state 2); the wake path sends -21 to the HUD and
	// loops on slot0/slot1 (frame-wait at state 5, timed sleep at
	// state 7) before re-storing @6CECE0 (gate 9).
	static void Thread_6D55B0(ScriptThread* thread)
	{
		Node* const hud = thread->CurrentCallStackNode();
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		ScriptThread::CurrentScriptNode = hud;
		int& slot0 = thread->CurrentLocalSlot(0);
		float& slot1 = *(float*)&thread->CurrentLocalSlot(1);
		const int state = thread->CurrentStackState();

		switch (state)
		{
		case 0:
			thread->AdjustStackSize(2);
			slot0 = 0;
			slot1 = -1.0f; // 0xBF800000
			if (EntityType::IsParentOf(tTextBox, hud))
				static_cast<TextBox*>(hud)->SetTextSlotIndex(0x12);
			EnableWord(thread, hud, p[0x78 / 4]);
			[[fallthrough]];
		case 1:
			if (!GateNext(thread, 1))
				return;
			thread->SetCurrentStackState(2);
			thread->SetSleepTime(3.0f, true); // 0x40400000
			return;
		case 2:
		case 3:
			if (!GateNext(thread, 3))
				return;
			{
				uint32_t word = (uint32_t)(uintptr_t)hud;
				Send869E60(hud, -21, &word);
			}
			[[fallthrough]];
		case 4:
			if (!GateNext(thread, 4))
				return;
			goto lab_loop;
		case 5:
		case 6:
			if (!GateNext(thread, 6))
				return;
			goto lab_loop;
		case 7:
		case 8:
			if (!GateNext(thread, 8))
				return;
			goto lab_restore;
		case 9:
			if (thread->HasCallStackRef() && thread->PopFromStackAndSetCurrent(9) == 1)
				return;
			PopExit(thread);
			return;
		default:
			PopExit(thread);
			return;
		}

	lab_loop:
		if (slot0 == 0)
		{
			thread->SetCurrentStackState(5);
			FrameWaitNext(thread);
			return;
		}
		if (slot1 > 0.f)
		{
			thread->SetCurrentStackState(7);
			thread->SetSleepTime(slot1, true);
			return;
		}

	lab_restore:
		thread->StoreMethodInformation(&Thread_6D55B0, -1, &Thread_6CECE0, hud, Script263());
		if (thread->HasCallStackRef() && thread->PopFromStackAndSetCurrent(9) == 1)
			return;
		PopExit(thread);
	}

	// Purpose: return thread @6AE540 (installed by state 0x20E;
	// one null local). Case 0 sets prop 0x28 = 1.0f on Cache+0x314
	// and sends -4 {Cache314, 0.3f} to Cache254->0x60, sleeps 0.3s
	// (state 2), frame-waits through states 4/6, then sends
	// -10 {1} and -5 {params+0x444,0} to Cache+0x25C and
	// Trig(0x11F) before pop-exit (gate 10).
	static void Thread_6AE540(ScriptThread* thread)
	{
		Node* const hud = thread->CurrentCallStackNode();
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		ScriptThread::CurrentScriptNode = hud;
		const int state = thread->CurrentStackState();

		switch (state)
		{
		case 0:
		{
			Node* const c314 = ParamNode(CacheScriptNode, 0x314);
			if (c314)
			{
				float one = 1.0f;
				c314->CallPropertySetter(0x28, &one);
			}
			uint32_t buf[2] = { (uint32_t)(uintptr_t)c314, 0x3E99999A };
			Send869E60(Cache254Child(0x60), -4, buf);
			[[fallthrough]];
		}
		case 1:
			if (!GateNext(thread, 1))
				return;
			thread->SetCurrentStackState(2);
			thread->SetSleepTime(0.3f, true); // 0x3E99999A
			return;
		case 2:
		case 3:
			if (!GateNext(thread, 3))
				return;
			thread->SetCurrentStackState(4);
			FrameWaitNext(thread);
			return;
		case 4:
		case 5:
			if (!GateNext(thread, 5))
				return;
			thread->SetCurrentStackState(6);
			FrameWaitNext(thread);
			return;
		case 6:
		case 7:
			if (!GateNext(thread, 7))
				return;
			{
				uint32_t one = 1;
				Send869E60(Cache25CNode(), -10, &one);
			}
			[[fallthrough]];
		case 8:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(8);
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			goto lab_send5;
		case 9:
			if (!GateNext(thread, 9))
				return;
			Trig86A340(hud, 0x11F, nullptr);
			[[fallthrough]];
		case 10:
			if (thread->HasCallStackRef() && thread->PopFromStackAndSetCurrent(10) == 1)
				return;
			thread->PopFromCallstack();
			return;
		default:
			thread->PopFromCallstack();
			return;
		}

	lab_send5:
		{
			uint32_t buf[2] = { p[0x444 / 4], 0 };
			Send869E60(Cache25CNode(), -5, buf);
		}
		if (!GateNext(thread, 9))
			return;
		Trig86A340(hud, 0x11F, nullptr);
		if (thread->HasCallStackRef() && thread->PopFromStackAndSetCurrent(10) == 1)
			return;
		thread->PopFromCallstack();
	}

	static uint32_t ArgWord(void* args) { return args ? *(const uint32_t*)args : 0; }

	// Purpose: state for method 0x20E (@6D3290): journals 0xF7,
	// stores the arg word at params+0x444, re-stores
	// Thread_6CECE0 (@48CE10, field 0) -> Thread_6AE540.
	static void State_20E(ScriptThread* thread, void* args)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		hud->_86B4B0(0xF7);
		hud->m_Parameters[0x444 / 4] = ArgWord(args);
		StoreInstall(thread, 0, &Thread_6AE540, hud);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x20F (@6D6600): re-stores
	// Thread_6CECE0 (@48CDF0, field -1) -> Thread_6D55B0.
	static void State_20F(ScriptThread* thread, void*)
	{
		StoreInstall(thread, -1, &Thread_6D55B0, ScriptThread::CurrentScriptNode);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x210 (@6C5CA0): runs helper
	// @6C4530 (stub), then the Decrease tail.
	static void State_210(ScriptThread* thread, void*)
	{
		Helper_6C4530(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x211 (@6C5CC0): runs helper
	// @6C58F0, then the Decrease tail.
	static void State_211(ScriptThread* thread, void*)
	{
		Helper_6C58F0(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x11F (@6D2B30): close-page handler.
	// Enables the Cache+0x29C node, Trig(0x475), disables
	// params+0x8C/+0x84 by +0x130 phase, finds "menu_bg_ram" on a
	// type-1 menu (prop 0x24 node), helper @6B0F80,
	// Trig(0x46E/0x46F), disables params+0xA0/+0xA4/+0xA8/+0xAC,
	// walks the params+0xB0 list (journal 0x1C/0xF5,
	// SetTextSlotIndex(0)), clears Cache+0x264 params+0x50,
	// sends -39/-45 by +0x440/+0x2E4 phase, re-enables prop 0 on
	// Cache264->0x40, Trig(0x3BB/0x3BA/0x457) to Cache264 children,
	// Helper_62E140 on the HUD, send -10 to Cache254->0x38, the
	// +0x2F0 close sends, send -9 to Common+0x84->0x74, and
	// re-stores @6AEEB0 (@48CDF0). Each step bails to the Decrease
	// tail on a gained callstack ref.
	static void State_11F(ScriptThread* thread, void*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		//  Entry probe (2026-12-13): menu_bg_ram hide path.
		{
			static bool probed11F = false;
			if (!probed11F)
			{
				probed11F = true;
				LogDump::LogA((char*)"STATE11F probe: hud=%p name=%s p174=%u\n",
				              (void*)hud, hud && hud->GetName() ? hud->GetName() : "(null)",
				              hud && hud->m_Parameters ? hud->m_Parameters[0x174 / 4] : 0);
			}
		}
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		auto done = [&]() { thread->DecreaseStateMessageCount(); };
		auto bailed = [&]() { return thread->HasCallStackRef(); };

		EnableWord(thread, hud, CacheWord(0x29C));
		if (bailed())
		{
			done();
			return;
		}
		Trig86A340(ParamNode(hud, 0x80), 0x475, nullptr);
		if (bailed())
		{
			done();
			return;
		}
		if (p[0x28C / 4] == 1)
		{
			const uint32_t word = ((int32_t)p[0x130 / 4] < 3) ? p[0x8C / 4] : p[0x84 / 4];
			DisableWord(thread, hud, word);
			if (bailed())
			{
				done();
				return;
			}
		}
		uint32_t v25 = 0;
		PollWord869E80(hud, 0x25, v25);
		if (p[0x174 / 4] == 1 && v25 == 0)
		{
			uint32_t v24 = 0;
			PollWord869E80(hud, 0x24, v24);
			Node* const base = WordNode(v24);
			Node* found = nullptr;
			if (base)
				found = base->FindNode("menu_bg_ram");
			LogDump::LogA((char*)"STATE11F probe: v25=%u v24=%u base=%p found=%p\n",
			              v25, v24, (void*)base, (void*)found);
			const uint32_t foundWord = found ? (uint32_t)(uintptr_t)found : 0;
			thread->CurrentLocalSlot(1) = (int)foundWord;
			if (bailed())
			{
				done();
				return;
			}
			if (foundWord)
			{
				DisableWord(thread, hud, foundWord);
				if (bailed())
				{
					done();
					return;
				}
			}
		}
		ScriptThread::CurrentScriptNode = hud;
		Helper_6B0F80(thread, nullptr);
		if (bailed())
		{
			done();
			return;
		}
		Trig86A340(ParamNode(hud, 0x80), 0x46E, nullptr);
		if (bailed())
		{
			done();
			return;
		}
		Trig86A340(ParamNode(hud, 0x80), 0x46F, nullptr);
		if (bailed())
		{
			done();
			return;
		}
		hud->_86B4B0(0x32);
		{
			const uint32_t word = p[0xA0 / 4];
			p[0x108 / 4] = 0;
			DisableWord(thread, hud, word);
		}
		if (bailed())
		{
			done();
			return;
		}
		DisableWord(thread, hud, p[0xA4 / 4]);
		if (bailed())
		{
			done();
			return;
		}
		DisableWord(thread, hud, p[0xA8 / 4]);
		if (bailed())
		{
			done();
			return;
		}
		DisableWord(thread, hud, p[0xAC / 4]);
		if (bailed())
		{
			done();
			return;
		}

		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 0;
		hud->_86B4B0(0x1C);
		{
			const int count = ListCount65(p[0xB0 / 4]);
			for (int i = 0; (int32_t)p[0x43C / 4] <= count - 1; ++i)
			{
				hud->_86B4B0(0x1C);
				if (EntityType::IsParentOf(tTextBox, hud))
					static_cast<TextBox*>(hud)->SetTextSlotIndex(0);
				hud->_86B4B0(0xF5);
				p[0x43C / 4] += 1;
				hud->_86B4B0(0x1C);
				if (i > 4096)
					break; // port guard (native list is finite)
			}
		}
		{
			Node* const c264 = Cache264Node();
			const uint32_t word = ParamWord(CacheScriptNode, 0x264);
			hud->_86B4B0(0x12);
			if (c264 && c264->m_Parameters)
				c264->m_Parameters[0x50 / 4] = 0;
			(void)word;
		}
		{
			int local4 = 0;
			Helper_485110(&local4);
			Helper_4850E0(0);
		}
		if (p[0x440 / 4] != 0)
		{
			Send869E60(Cache254Child(0x3C), -39, nullptr);
			if (bailed())
			{
				done();
				return;
			}
			hud->_86B4B0(0xF6);
			p[0x440 / 4] = 0;
		}
		if (p[0x2E4 / 4] == 1)
		{
			Send869E60(Cache254Child(0x3C), -45, nullptr);
			if (bailed())
			{
				done();
				return;
			}
		}
		{
			uint32_t poll = 0;
			PollWord869E80(ParamNode(Cache264Node(), 0x40), 0, poll);
			EnableWord(thread, hud, poll);
		}
		if (!bailed())
		{
			Trig86A340(ParamNode(Cache264Node(), 0x14), 0x3BB, nullptr);
			if (!bailed())
			{
				Trig86A340(ParamNode(Cache264Node(), 0x18), 0x3BA, nullptr);
				if (!bailed())
				{
					Trig86A340(ParamNode(Cache264Node(), 0x20), 0x457, nullptr);
					if (!bailed())
					{
						Trig86A340(ParamNode(Cache264Node(), 0x24), 0x457, nullptr);
						if (!bailed())
						{
							DisableWord(thread, hud, (uint32_t)(uintptr_t)hud);
							if (!bailed())
							{
								Send869E60(Cache254Child(0x38), -10, nullptr);
								if (!bailed())
								{
									if (p[0x2F0 / 4] != 0)
									{
										uint32_t zero = 0;
										Send869E60(Cache264Node(), -7, &zero);
										if (!bailed())
										{
											Node* const c25 = Cache25CNode();
											hud->_86B4B0(0x1D);
											if (c25 && c25->m_Parameters)
												c25->m_Parameters[0x80 / 4] = 1;
											Send869E60(Cache254Node(), -15, nullptr);
											if (!bailed())
											{
												Node* scene = static_cast<Node*>(hud->GetScene());
												uint32_t z = 0;
												if (scene)
												{
													scene->TriggerScript(0x46, 0x4B, (const uint8_t*)&z);
													if (!bailed())
														scene->TriggerScript(0x45, 0x4A, (const uint8_t*)&z);
												}
											}
										}
									}
									if (!bailed())
									{
										Node* const n74 = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x74);
										Send869E60(n74, -9, nullptr);
										if (!bailed())
											StoreInstall(thread, -1, &Park, hud);
									}
								}
							}
						}
					}
				}
			}
		}
		done();
	}

	// Purpose: state for method 0x403 (@6AEF90): writes 2 into
	// thread local slot 1, then the Decrease tail.
	static void State_403(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(1) = 2;
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x29A (@6D6AC0): re-stores
	// Thread_6CECE0 (@48CDF0) -> Thread_6D3860 (page fade thread).
	static void State_29A(ScriptThread* thread, void*)
	{
		StoreInstall(thread, -1, &Thread_6D3860, ScriptThread::CurrentScriptNode);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x34E (@6B3280): journals 0x3E,
	// clears params+0x138, runs helper @6B2530, then
	// Trig(0x46E) on the HUD when no callstack ref resulted.
	static void State_34E(ScriptThread* thread, void*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		hud->_86B4B0(0x3E);
		hud->m_Parameters[0x138 / 4] = 0;
		ScriptThread::CurrentScriptNode = hud;
		Helper_6B2530(thread, nullptr);
		if (!thread->HasCallStackRef())
			Trig86A340(ParamNode(hud, 0x80), 0x46E, nullptr);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x3D8 (@6B3240): journals 0x2D,
	// sets params+0xF4 = 1, runs helper @6B2610 (stub).
	static void State_3D8(ScriptThread* thread, void*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		hud->_86B4B0(0x2D);
		hud->m_Parameters[0xF4 / 4] = 1;
		ScriptThread::CurrentScriptNode = hud;
		Helper_6B2610(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x3FE (@6AEF60): journals 0xCF,
	// stores the arg word at params+0x394.
	static void State_3FE(ScriptThread* thread, void* args)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		hud->_86B4B0(0xCF);
		hud->m_Parameters[0x394 / 4] = ArgWord(args);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x464 (@6C0C10): runs helper
	// @6B4B80, then the Decrease tail.
	static void State_464(ScriptThread* thread, void*)
	{
		Helper_6B4B80(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x466 (@6B32E0): runs helper
	// @6B1260, then the Decrease tail.
	static void State_466(ScriptThread* thread, void*)
	{
		Helper_6B1260(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x467 (@6B3300): runs helper
	// @6B2130, then the Decrease tail.
	static void State_467(ScriptThread* thread, void*)
	{
		Helper_6B2130(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x49D (@6D6630): consumes the
	// page-close latches in order (+0x260/+0x264 Trig(0x47B/0x47C)
	// + Helper_6C5FE0, +0x270 enables params+0x5C, +0x274/
	// +0x278 Helper_6C0C50, +0x27C Helper_6C14F0,
	// +0x254 Trig(0x47F/0x46B/0x46A), +0x298 Helper_6C2210,
	// +0x2A0 Helper_6C2670) and, when armed (+0x32C), either
	// re-stores @6D3A30 (stub) for the load latches or sends -9
	// for menu type 6 before Trig(0x11F). Bails to Decrease on
	// any gained callstack ref.
	static void State_49D(ScriptThread* thread, void*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		auto bailed = [&]() { return thread->HasCallStackRef(); };
		auto done = [&]() { thread->DecreaseStateMessageCount(); };

		if (p[0x260 / 4] != 0)
		{
			hud->_86B4B0(0x88);
			p[0x260 / 4] = 0;
			hud->_86B4B0(0x87);
			p[0x25C / 4] = 1;
			Trig86A340(hud, 0x47B, nullptr);
			if (bailed()) { done(); return; }
			ScriptThread::CurrentScriptNode = hud;
			Helper_6C5FE0(thread, nullptr);
			if (bailed()) { done(); return; }
		}
		if (p[0x264 / 4] != 0)
		{
			hud->_86B4B0(0x89);
			p[0x264 / 4] = 0;
			hud->_86B4B0(0x8A);
			p[0x268 / 4] = 1;
			Trig86A340(ParamNode(hud, 0x80), 0x47C, nullptr);
			if (bailed()) { done(); return; }
			ScriptThread::CurrentScriptNode = hud;
			Helper_6C5FE0(thread, nullptr);
			if (bailed()) { done(); return; }
		}
		if (p[0x270 / 4] != 0)
		{
			hud->_86B4B0(0x8C);
			p[0x270 / 4] = 0;
			hud->_86B4B0(0x8B);
			{
				const uint32_t word = p[0x5C / 4];
				p[0x26C / 4] = 1;
				EnableWord(thread, hud, word);
			}
			if (bailed()) { done(); return; }
			ScriptThread::CurrentScriptNode = hud;
			Helper_6C5FE0(thread, nullptr);
			if (bailed()) { done(); return; }
		}
		if (p[0x274 / 4] != 0)
		{
			hud->_86B4B0(0x8D);
			p[0x274 / 4] = 0;
			hud->_86B4B0(0x90);
			p[0x280 / 4] = 1;
			ScriptThread::CurrentScriptNode = hud;
			Helper_6C0C50(thread, nullptr);
			if (bailed()) { done(); return; }
			ScriptThread::CurrentScriptNode = hud;
			Helper_6C5FE0(thread, nullptr);
			if (bailed()) { done(); return; }
		}
		if (p[0x278 / 4] != 0)
		{
			hud->_86B4B0(0x8E);
			p[0x278 / 4] = 0;
			hud->_86B4B0(0x91);
			p[0x284 / 4] = 1;
			ScriptThread::CurrentScriptNode = hud;
			Helper_6C0C50(thread, nullptr);
			if (bailed()) { done(); return; }
			ScriptThread::CurrentScriptNode = hud;
			Helper_6C5FE0(thread, nullptr);
			if (bailed()) { done(); return; }
		}
		if (p[0x27C / 4] != 0)
		{
			hud->_86B4B0(0x8F);
			p[0x27C / 4] = 0;
			hud->_86B4B0(0x92);
			p[0x288 / 4] = 1;
			ScriptThread::CurrentScriptNode = hud;
			Helper_6C14F0(thread, nullptr);
			if (bailed()) { done(); return; }
			ScriptThread::CurrentScriptNode = hud;
			Helper_6C5FE0(thread, nullptr);
			if (bailed()) { done(); return; }
		}
		if (p[0x254 / 4] != 0)
		{
			hud->_86B4B0(0x85);
			p[0x254 / 4] = 0;
			hud->_86B4B0(0x86);
			p[600 / 4] = 1; // params+0x258 = 1
			Trig86A340(hud, 0x47F, nullptr);
			if (bailed()) { done(); return; }
			Trig86A340(ParamNode(hud, 0x80), 0x46B, nullptr);
			if (bailed()) { done(); return; }
			Trig86A340(ParamNode(hud, 0x80), 0x46A, nullptr);
			if (bailed()) { done(); return; }
			ScriptThread::CurrentScriptNode = hud;
			Helper_6C5FE0(thread, nullptr);
			if (bailed()) { done(); return; }
		}
		if (p[0x298 / 4] != 0)
		{
			hud->_86B4B0(0x96);
			p[0x298 / 4] = 0;
			hud->_86B4B0(0x97);
			p[0x29C / 4] = 1;
			ScriptThread::CurrentScriptNode = hud;
			Helper_6C2210(thread, nullptr);
			if (bailed()) { done(); return; }
		}
		if (p[0x2A0 / 4] != 0)
		{
			hud->_86B4B0(0x98);
			p[0x2A0 / 4] = 0;
			hud->_86B4B0(0x99);
			p[0x2A4 / 4] = 1;
			ScriptThread::CurrentScriptNode = hud;
			Helper_6C2670(thread, nullptr);
			if (bailed()) { done(); return; }
		}
		if (p[0x32C / 4] != 0)
		{
			if (p[0x330 / 4] == 1 || p[0x2B8 / 4] == 1 || p[700 / 4] == 1)
			{
				if (p[0x2E0 / 4] == 0)
				{
					StoreInstall(thread, -1, &Thread_6D3A30, hud);
					done();
					return;
				}
			}
			else if (p[0x174 / 4] == 6)
			{
				uint32_t zero = 0;
				Send869E60(Cache25CNode(), -9, &zero);
				if (bailed()) { done(); return; }
			}
			Trig86A340(hud, 0x11F, nullptr);
		}
		done();
	}

	// Purpose: state for method 0x49E (@6D6AF0): re-stores
	// Thread_6CECE0 (@48CDF0) -> Thread_6D4270 (stub park).
	static void State_49E(ScriptThread* thread, void*)
	{
		StoreInstall(thread, -1, &Thread_6D4270, ScriptThread::CurrentScriptNode);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x49F (@6D3260): re-stores
	// Thread_6CECE0 (@48CDF0) -> Thread_6CECE0.
	static void State_49F(ScriptThread* thread, void*)
	{
		StoreInstall(thread, -1, &Thread_6CECE0, ScriptThread::CurrentScriptNode);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x4A0 (@6D6B20): re-stores
	// Thread_6CECE0 (@48CDF0) -> Machine_6D5800.
	static void State_4A0(ScriptThread* thread, void*)
	{
		StoreInstall(thread, -1, &Machine_6D5800, ScriptThread::CurrentScriptNode);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x4A1 (@6D6A90): re-stores
	// Thread_6CECE0 (@48CDF0) -> Thread_6D32E0.
	static void State_4A1(ScriptThread* thread, void*)
	{
		StoreInstall(thread, -1, &Thread_6D32E0, ScriptThread::CurrentScriptNode);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x4A5 (@6AE500): journals 0xAD,
	// sets params+0x2F4 = 1.
	static void State_4A5(ScriptThread* thread, void*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		hud->_86B4B0(0xAD);
		hud->m_Parameters[0x2F4 / 4] = 1;
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x4A6 (@6AE530): bare Decrease tail.
	// Verified faithful: native @0x6AE530 is only the tail
	// (mov arg,%ecx; jmp @0x48CD50).
	static void State_4A6(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x4A7 (@6AEFB0): journals 0x9C,
	// sets params+0x2B0 = 1.
	static void State_4A7(ScriptThread* thread, void*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		hud->_86B4B0(0x9C);
		hud->m_Parameters[0x2B0 / 4] = 1;
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x4A8 (@6AEFE0): writes 1 into
	// thread local slot 0, frame-wait -1 ([thread+0x30]), clears
	// the Sleeping bit ([thread+0x34] &= ~bit24).
	static void State_4A8(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 1;
		thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x4A9 (@6AF010): journals 0xAA,
	// sets params+0x2E8 = 1.
	static void State_4A9(ScriptThread* thread, void*)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		hud->_86B4B0(0xAA);
		hud->m_Parameters[0x2E8 / 4] = 1;
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x4AA (@6AF040): walks the
	// params+0xB4 list(entity) (Global[65] op5 count / op10
	// elements), formatting each through args[1] (native tSTRING
	// op 0x44; modelled as a nonzero test) and keeping the last
	// match in thread local slot 8, returned via *args.
	// Journals 0xF5/0x1D around the params+0x43C cursor.
	static void State_4AA(ScriptThread* thread, void* args)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		hud->_86B4B0(0xF5);
		p[0x43C / 4] = 0;
		hud->_86B4B0(0x1D);
		const int count = ListCount65(p[0xB4 / 4]);
		const bool formatted = args && ((const int*)args)[1] != 0;
		for (int index = 0; index <= count - 1; ++index)
		{
			if (formatted)
			{
				hud->_86B4B0(0x1D);
				thread->CurrentLocalSlot(8) = (int)ListElem65(p[0xB4 / 4], index);
			}
			hud->_86B4B0(0xF5);
			p[0x43C / 4] += 1;
			hud->_86B4B0(0x1D);
		}
		if (args)
			*(uint32_t*)args = (uint32_t)thread->CurrentLocalSlot(8);
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x4AB (@6B3320): journals 0xF2,
	// stores the arg word at params+0x430, maps 0xE/0xC/0x13/0x17
	// to SetTextSlotIndex 0x12E/0xB/0x130/0x13 (0x17 also writes
	// 1.5f into local slot 1), then local slot 0 = 1.
	static void State_4AB(ScriptThread* thread, void* args)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		hud->_86B4B0(0xF2);
		const uint32_t value = ArgWord(args);
		hud->m_Parameters[0x430 / 4] = value;
		uint32_t index = 0;
		bool apply = true;
		switch (value)
		{
		case 0xE: index = 0x12E; break;
		case 0xC: index = 0xB; break;
		case 0x13: index = 0x130; break;
		case 0x17:
			thread->CurrentLocalSlot(1) = 0x3FC00000; // 1.5f
			index = 0x13;
			break;
		default: apply = false; break;
		}
		if (apply && EntityType::IsParentOf(tTextBox, hud))
			static_cast<TextBox*>(hud)->SetTextSlotIndex((int)index);
		thread->CurrentLocalSlot(0) = 1;
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x3C2 first registration (@6AF160,
	// thread @6D5800): cursor-sound state. Arg 4/6 sends -19
	// {0x5A,1.0f} to Cache254->0x3C; arg 8 branches on
	// params+0x38C (6: -19 {0x5A,1.0f} + slot0=1; 5: -19
	// {0x5A,0.5f} + slot0=0; 0/other: tail). Local slot 1 = 0.
	static void State_3C2Machine(ScriptThread* thread, void* args)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		const uint32_t value = ArgWord(args);
		Node* const sink = Cache254Child(0x3C);
		auto send19 = [&](uint32_t bits) {
			uint32_t buf[2] = { 0x5A, bits };
			Send869E60(sink, -19, buf);
		};
		if (value == 4)
		{
			send19(0x3F800000);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			thread->CurrentLocalSlot(0) = 1;
		}
		else if (value == 8)
		{
			const uint32_t mode = hud->m_Parameters[0x38C / 4];
			if (mode == 0)
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (mode == 6)
			{
				send19(0x3F800000);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				thread->CurrentLocalSlot(0) = 1;
			}
			else if (mode == 5)
			{
				send19(0x3F000000);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				thread->CurrentLocalSlot(0) = 0;
			}
			else
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		else if (value == 6)
		{
			send19(0x3F800000);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			thread->CurrentLocalSlot(0) = 0;
		}
		else
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->CurrentLocalSlot(1) = 0;
		thread->DecreaseStateMessageCount();
	}

	// Purpose: state for method 0x3C2 second registration (@6D3190,
	// thread @6CECE0): when params+0x2D4 is clear, journals 0x50,
	// stores the arg word at params+0x180 (arg 8 with
	// params+0x384 > -1 and +0x388 clear remaps to 4), runs the
	// navigate helper @6CE3C0 (NavigateCore on the +0x180 word
	// 0/1), then the +0x1A0/+0x184==4 tail stores.
	static void State_3C2Thread(ScriptThread* thread, void* args)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters)
			return;
		uint32_t* const p = hud->m_Parameters;
		if (p[0x2D4 / 4] == 0)
		{
			hud->_86B4B0(0x50);
			const uint32_t value = ArgWord(args);
			p[0x180 / 4] = value;
			if (value == 8 && (int32_t)p[900 / 4] > -1 && p[0x388 / 4] == 0)
			{
				hud->_86B4B0(0x50);
				p[0x180 / 4] = 4;
			}
			ScriptThread::CurrentScriptNode = hud;
			NavigateCore(thread, (int)p[0x180 / 4]);
			if (!thread->HasCallStackRef() && p[0x1A0 / 4] != 0 && p[0x184 / 4] == 4)
			{
				hud->_86B4B0(0x59);
				p[0x1A4 / 4] = 1;
				hud->_86B4B0(0x5A);
				p[0x1A8 / 4] = 0;
				hud->_86B4B0(0x57);
				p[0x19C / 4] = p[0x198 / 4];
			}
		}
		thread->DecreaseStateMessageCount();
	}

	// Purpose: states for method 0x3C3 (@6CD840 / @6CD7F0,
	// byte-identical): journals 0xCA, stores args[1] at
	// params+0x380, runs helper @6CC920 (stub) on args[0].
	static void State_3C3(ScriptThread* thread, void* args)
	{
		Node* const hud = ScriptThread::CurrentScriptNode;
		if (!hud || !hud->m_Parameters || !args)
			return;
		const uint32_t* const words = (const uint32_t*)args;
		hud->_86B4B0(0xCA);
		hud->m_Parameters[0x380 / 4] = words[1];
		int word = (int)words[0];
		ScriptThread::CurrentScriptNode = hud;
		Helper_6CC920(thread, &word);
		thread->DecreaseStateMessageCount();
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
		// Native ctor @6D7D05..@6D7FAF registrations (ascending id;
		// dispatch groups consecutive duplicates by thread pointer).
		// The 0x161/0x465/0x482 pairs and the 0x3C2 Update/Navigate
		// bridge pair keep the parallel session's thread pointers.
		// DEVIATION: HUD self-sends (0x11F/0x29A/0x49D tails, 0x20E-0x211
		// from Trigger_Root_Menu) dispatch by matching the thread
		// pointer in the callstack; the live menu element is the
		// port's &Update tick loop (native pushes @6CECE0 instead),
		// so mirror those states on &Update as well.
		inst->AddMethod(0x11f, &Thread_6CECE0, &State_11F);
		inst->AddMethod(0x11f, &Update, &State_11F);
		inst->AddMethod(0x161, &Park, &Initialize);
		inst->AddMethod(0x20e, &Thread_6CECE0, &State_20E);
		inst->AddMethod(0x20e, &Update, &State_20E);
		inst->AddMethod(0x20f, &Thread_6CECE0, &State_20F);
		inst->AddMethod(0x20f, &Update, &State_20F);
		inst->AddMethod(0x210, &Thread_6CECE0, &State_210);
		inst->AddMethod(0x210, &Update, &State_210);
		inst->AddMethod(0x211, &Thread_6CECE0, &State_211);
		inst->AddMethod(0x211, &Update, &State_211);
		inst->AddMethod(0x29a, &Thread_6CECE0, &State_29A);
		inst->AddMethod(0x29a, &Update, &State_29A);
		inst->AddMethod(0x34e, &Thread_6CECE0, &State_34E);
		inst->AddMethod(0x3c2, &Update, &Navigate);
		inst->AddMethod(0x3c2, &Machine_6D5800, &State_3C2Machine);
		inst->AddMethod(0x3c2, &Thread_6CECE0, &State_3C2Thread);
		inst->AddMethod(0x3c3, &Machine_6D5800, &State_3C3);
		inst->AddMethod(0x3c3, &Thread_6CECE0, &State_3C3);
		inst->AddMethod(0x3d8, &Thread_6CECE0, &State_3D8);
		inst->AddMethod(0x3d8, &Update, &State_3D8);
		inst->AddMethod(0x3fe, &Thread_6CECE0, &State_3FE);
		inst->AddMethod(0x403, &Thread_6CECE0, &State_403);
		inst->AddMethod(0x403, &Update, &State_403);
		inst->AddMethod(0x464, &Thread_6AE490, &State_464);
		inst->AddMethod(0x465, &Park, &SetupEntries);
		inst->AddMethod(0x466, &Thread_6CECE0, &State_466);
		inst->AddMethod(0x467, &Thread_6CECE0, &State_467);
		inst->AddMethod(0x482, &Park, &Open);
		inst->AddMethod(0x49d, &Thread_6CECE0, &State_49D);
		inst->AddMethod(0x49d, &Update, &State_49D);
		inst->AddMethod(0x49e, &Thread_6CECE0, &State_49E);
		inst->AddMethod(0x49f, &Thread_6CECE0, &State_49F);
		inst->AddMethod(0x49f, &Update, &State_49F);
		inst->AddMethod(0x4a0, &Thread_6CECE0, &State_4A0);
		inst->AddMethod(0x4a1, &Thread_6CECE0, &State_4A1);
		inst->AddMethod(0x4a5, &Thread_6AE490, &State_4A5);
		inst->AddMethod(0x4a6, &Thread_6AE490, &State_4A6);
		inst->AddMethod(0x4a7, &Thread_6CECE0, &State_4A7);
		inst->AddMethod(0x4a8, &Thread_6CECE0, &State_4A8);
		inst->AddMethod(0x4a9, &Thread_6CECE0, &State_4A9);
		inst->AddMethod(0x4aa, &Thread_6D4270, &State_4AA);
		inst->AddMethod(0x4ab, &Thread_6D55B0, &State_4AB);
		// Native ctor @6D7FBD..@6D81E4 locals (31, native order;
		// @6AEEB0 maps to the port's Park thread, @6D32E0/@6D3860/
		// @6D3A30/@6D4270 to their stub park threads).
		inst->AddLocal(&Thread_6AE490, nullptr);
		inst->AddLocal(&Park, tINTEGER);
		inst->AddLocal(&Thread_6CECE0, tTRUTH);
		inst->AddLocal(&Thread_6CECE0, tEntity);
		inst->AddLocal(&Thread_6CECE0, tINTEGER);
		inst->AddLocal(&Thread_6CECE0, tEntity);
		inst->AddLocal(&Thread_6CECE0, tNUMBER);
		inst->AddLocal(&Thread_6CECE0, tNUMBER);
		inst->AddLocal(&Thread_6CECE0, tVECTOR);
		inst->AddLocal(&Thread_6CECE0, tVECTOR);
		inst->AddLocal(&Thread_6CECE0, tNUMBER);
		inst->AddLocal(&Thread_6CECE0, tEntity);
		inst->AddLocal(&Thread_6CECE0, tSTRING);
		inst->AddLocal(&Thread_6D32E0, tEntity);
		inst->AddLocal(&Thread_6D32E0, tVECTOR);
		inst->AddLocal(&Thread_6D32E0, tVECTOR);
		inst->AddLocal(&Thread_6D32E0, tVECTOR);
		inst->AddLocal(&Thread_6D3860, nullptr);
		inst->AddLocal(&Thread_6AE540, nullptr);
		inst->AddLocal(&Thread_6D3A30, tTRUTH);
		inst->AddLocal(&Thread_6D3A30, tINTEGER);
		inst->AddLocal(&Thread_6D4270, tTRUTH);
		inst->AddLocal(&Thread_6D4270, tSTRING);
		inst->AddLocal(&Thread_6D4270, tVECTOR);
		inst->AddLocal(&Thread_6D4270, tVECTOR);
		inst->AddLocal(&Thread_6D4270, tEntity);
		inst->AddLocal(&Thread_6D4270, tEntity);
		inst->AddLocal(&Thread_6D55B0, tTRUTH);
		inst->AddLocal(&Thread_6D55B0, tNUMBER);
		inst->AddLocal(&Machine_6D5800, tTRUTH);
		inst->AddLocal(&Machine_6D5800, tNUMBER);
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_intermission::Create();