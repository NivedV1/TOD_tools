//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x6A5B20, Handler_6A3320 @0x6A3320 (field_60, method 0x13B),
//    Handler_6A3390 @0x6A3390 (methods 0x4B1/0x4B2/0x4B3/0x4B4),
//    State_6A59E0 @0x6A59E0, State_6A5A30 @0x6A5A30, State_6A5AC0 @0x6A5AC0,
//    State_6A37F0 @0x6A37F0, State_6A5AF0 @0x6A5AF0,
//    Local_6A3810 @0x6A3810, Local_6A3DB0 @0x6A3DB0,
//    Helper_6A33E0 @0x6A33E0, Helper_6A3570 @0x6A3570,
//    Helper_6A409E @0x6A40B0 (old-dump thunk 0x6A409E),
//    Helper_6A4320 @0x6A4320.
//
//  The D-pad selector is the four-way cursor the HUD draws over the
//  combo grid: Local_6A3810 stages the selector's own overlay thread
//  (resolve the four direction widgets, fade them in, then re-install a
//  child thread that keeps their alpha in sync while the selector is
//  up), and Local_6A3DB0 runs that child thread's per-frame fade. The
//  four widget handles every helper walks live in the baked parameters
//  node ([node+0x18] + 0x04 .. 0x24); property 0x28 is each widget's
//  alpha as a float.
//
//  Stage messages: every gated block follows the repo idiom — test
//  thread+0x3C (a callstack ref came back), PopFromStackAndSetCurrent(n)
//  and treat -1 as "run the tail", 1 as "return to the caller".

class HUD_DPad_selector_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_DPad_selector_ctrl", "Node", false, true);

		inst->AddMember(0x1080, nullptr, 0);
		inst->AddMember(0x1081, nullptr, 0);
		inst->AddMember(0x1082, nullptr, 0);
		inst->AddMember(0x1083, nullptr, 0);
		inst->AddMember(0x1084, nullptr, 0);
		inst->AddMember(0x1085, nullptr, 0);
		inst->AddMember(0x1086, nullptr, 0);
		inst->AddMember(0xEE6, nullptr, 0);
		inst->AddMember(0xEE7, nullptr, 0);
		inst->AddMember(0x1077, nullptr, 0);

		inst->SetField60(&Handler_6A3320);

		inst->AddMethod(0x13B, &Handler_6A3320, &State_6A59E0);
		inst->AddMethod(0x4B1, &Handler_6A3390, &State_6A5A30);
		inst->AddMethod(0x4B2, &Handler_6A3390, &State_6A5AC0);
		inst->AddMethod(0x4B3, &Handler_6A3390, &State_6A37F0);
		inst->AddMethod(0x4B4, &Handler_6A3390, &State_6A5AF0);

		inst->AddLocal(&Handler_6A3320, nullptr);
		inst->AddLocal(&Handler_6A3390, nullptr);
		inst->AddLocal(&Local_6A3810, tTRUTH);
		inst->AddLocal(&Local_6A3810, tTRUTH);
		inst->AddLocal(&Local_6A3810, tNUMBER);
		inst->AddLocal(&Local_6A3DB0, tNUMBER);

		inst->CalculateSize();

		return inst;
	}

	//  Purpose: park the selector thread — drop one message count and
	//  unwind the callstack, the shared tail of every staged entry point.
	static void ParkTail(ScriptThread* thread)
	{
		thread->DecreaseStateMessageCount();
		thread->PopFromCallstack();
	}

	//  Purpose: clamp a fade value into [0,1] the way the native does
	//  (two comiss checks against 0.0 and 1.0, taking 1.0 when the value
	//  falls outside the unit range).
	static float ClampUnit(float value)
	{
		if (value < 0.0f || value > 1.0f)
			return 1.0f;

		return value;
	}

	//  Purpose: read a Node* stored at a node's parameters byteOffset;
	//  nullptr when the slot holds no plausible node pointer
	//  (character_placeholder ParamNode copy).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;

		return (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: property poll wrapper (native 0x869E80, this =
	//  node->[0x40] script entity): reads property `propertyIndex` of
	//  the node's script entity into `out`. Shared helper, copied per
	//  file (HUD_countdown idiom).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyIndex, (int*)&out);
	}

	//  Purpose: direct-send journal (@0x869E60) with a negative
	//  synthetic property id — pushes the word `out` through the
	//  node's script entity poll pair and hands back what the entity
	//  wrote (HUD_combo_reaction_sign idiom, three-arg variant).
	static void DirectSend_869E60(Node* node, const int propertyId, uint32_t& out)
	{
		if (node && Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyId, (int*)&out);
	}

	//  Purpose: read one float property (native @0x86A6A0, property 0x28
	//  on a baked widget handle). Missing handles read back as zero, the
	//  same default the native getter leaves in the out slot.
	static float GetWidgetAlpha(Node* widget)
	{
		float value = 0.0f;

		if (Node::IsLiveRegisteredNode(widget) && widget->m_ScriptEntity && widget->m_ScriptEntity->Script)
		{
			uint8_t bytes[sizeof(float)];
			memset(bytes, 0, sizeof(bytes));
			widget->GetScriptEntityPropertyValue(0x28, bytes);
			memcpy(&value, bytes, sizeof(value));
		}

		return value;
	}

	//  Purpose: write one float property (native @0x86A6C0, property 0x28)
	//  onto a baked widget handle.
	static void SetWidgetAlpha(Node* widget, float value)
	{
		if (Node::IsLiveRegisteredNode(widget) && widget->m_ScriptEntity && widget->m_ScriptEntity->Script)
			widget->CallPropertySetter(0x28, &value);
	}

	//  Purpose: element struct of a GlobalScriptsArray[118]
	//  (list(s_powerupsprite) @0xA3B97C) list value. The port stores a
	//  list as std::vector<char>*, so the element is data() +
	//  index * (type->+0x24 dwords) * 4; nullptr when the type, the
	//  list word or the index is out of range (native dereferences the
	//  complete {field0, P, sizeWords} chain unchecked).
	static uint32_t* List118Element(uint32_t listWord, int index)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[118];

		if (!listWord || listWord < 0x1000000 || !listType || index < 0)
			return nullptr;

		const size_t stride = (size_t)*(const int*)((const char*)listType + 0x24) * sizeof(uint32_t);

		if (!stride)
			return nullptr;

		std::vector<char>* const list = (std::vector<char>*)(uintptr_t)listWord;

		if (((size_t)index + 1) * stride > list->size())
			return nullptr;

		return (uint32_t*)(list->data() + (size_t)index * stride);
	}

	//  Purpose: the widget-tree seeding half of the selector (native
	//  @0x6A40B0, the body an old-dump 0x6A409E thunk reached). Sets the
	//  direction widgets params[1]/[4]/[5] to alpha 1.0, then, when the
	//  LocoMove icon list element is reported disabled, raises the
	//  LocoMove pair params[2]/[3] to 1.0 (0.0 when it is enabled).
	//  Finally it queries the selector record twice (-0x13 with 1 and 5)
	//  and sets the icon/background pairs params[8]/[9] and params[6]/[7]
	//  to 1.0 on a hit or 0.5 on a miss. Both arguments (thread, flag)
	//  are unused in the native body; the chain is read from
	//  CommonScriptNode, and the list/parent walks run under
	//  CurrentScriptNode.
	static void Helper_6A409E(ScriptThread*, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;

		if (!node || !node->m_Parameters)
			return;

		uint32_t* const parameters = node->m_Parameters;

		SetWidgetAlpha((Node*)(uintptr_t)parameters[0x04 / sizeof(uint32_t)], 1.0f); //  @0x9B33EC
		SetWidgetAlpha((Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)], 1.0f);
		SetWidgetAlpha((Node*)(uintptr_t)parameters[0x14 / sizeof(uint32_t)], 1.0f);

		Node* source = nullptr;

		if (CommonScriptNode && CommonScriptNode->m_Parameters)
			if (Node* const icon = (Node*)(uintptr_t)CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)])
				if (icon->m_Parameters)
					source = (Node*)(uintptr_t)icon->m_Parameters[0x8C / sizeof(uint32_t)];

		bool disabled = false;

		if (source && source->m_Parameters && source->m_Parameters[0x1C / sizeof(uint32_t)] != 0)
		{
			Node* const parent = node->m_Parent;
			uint32_t listWord = 0;

			if (parent)
			{
				PollWord_869E80(parent, 4, listWord);
				parent->_86B4B0(4);

				if (uint32_t* const element = List118Element(listWord, 1))
				{
					Node* const sub = (Node*)(uintptr_t)element[0x04 / sizeof(uint32_t)];

					if (Node::IsLiveRegisteredNode(sub))
						sub->IsDisabled(&disabled);
				}
			}
		}

		if (disabled)
		{
			SetWidgetAlpha((Node*)(uintptr_t)parameters[0x08 / sizeof(uint32_t)], 1.0f);
			SetWidgetAlpha((Node*)(uintptr_t)parameters[0x0C / sizeof(uint32_t)], 1.0f);
		}
		else
		{
			SetWidgetAlpha((Node*)(uintptr_t)parameters[0x08 / sizeof(uint32_t)], 0.0f);
			SetWidgetAlpha((Node*)(uintptr_t)parameters[0x0C / sizeof(uint32_t)], 0.0f);
		}

		uint32_t first = 1;
		DirectSend_869E60(source, -0x13, first);

		if (first)
		{
			SetWidgetAlpha((Node*)(uintptr_t)parameters[0x20 / sizeof(uint32_t)], 1.0f);
			SetWidgetAlpha((Node*)(uintptr_t)parameters[0x24 / sizeof(uint32_t)], 1.0f);
		}
		else
		{
			SetWidgetAlpha((Node*)(uintptr_t)parameters[0x20 / sizeof(uint32_t)], 0.5f); //  @0x9B37C8
			SetWidgetAlpha((Node*)(uintptr_t)parameters[0x24 / sizeof(uint32_t)], 0.5f);
		}

		uint32_t second = 5;
		DirectSend_869E60(source, -0x13, second);

		if (second)
		{
			SetWidgetAlpha((Node*)(uintptr_t)parameters[0x18 / sizeof(uint32_t)], 1.0f);
			SetWidgetAlpha((Node*)(uintptr_t)parameters[0x1C / sizeof(uint32_t)], 1.0f);
		}
		else
		{
			SetWidgetAlpha((Node*)(uintptr_t)parameters[0x18 / sizeof(uint32_t)], 0.5f);
			SetWidgetAlpha((Node*)(uintptr_t)parameters[0x1C / sizeof(uint32_t)], 0.5f);
		}
	}

	//  Purpose: walk the four direction-widget handles an overlay thread
	//  was baked with (params words 0x04..0x24, native @0x6A33E0). The
	//  walk bails as soon as the thread's callstack-ref flag at +0x3C
	//  goes up, matching the native's early return.
	static void ResolveWidgets(ScriptThread* thread, Node* node)
	{
		if (!node || !node->m_Parameters)
			return;

		for (int offset = 0x04; offset <= 0x24; offset += 4)
		{
			if (!thread || thread->HasCallStackRef())
				return;

			Node* const widget = ParamNode(node, offset);

			if (widget)
				(void)GetWidgetAlpha(widget);
		}
	}

	//  Purpose: fade the widget pairs out to zero (native @0x6A3570) —
	//  walks the same slots and writes 0.0 into each handle's alpha when
	//  the selector is dismissed.
	static void ClearWidgets(ScriptThread* thread, Node* node)
	{
		if (!node || !node->m_Parameters)
			return;

		static const int kSlots[] = { 0x04, 0x08, 0x0C, 0x10, 0x14, 0x18, 0x1C, 0x20, 0x24 };

		for (size_t i = 0; i < sizeof(kSlots) / sizeof(kSlots[0]); ++i)
		{
			if (!thread || thread->HasCallStackRef())
				return;

			Node* const widget = ParamNode(node, kSlots[i]);

			if (widget)
				SetWidgetAlpha(widget, 0.0f);

			(void)GetWidgetAlpha(widget);
		}
	}

	//  Purpose: the selector's attach handler (field_60 / method 0x13B).
	//  Runs the gated prologue once, then marks the node's overlay state
	//  1, folds 0x02000000 out of the flags with 0x01000000 folded in and
	//  — when that left the 0x02000000 bit clear — drops one message
	//  count before parking on the -1 sleep deadline (native @0x48CD50).
	static void Handler_6A3320(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state != 0 && state != 1)
		{
			if (!thread->HasCallStackRef())
			{
				thread->PopFromCallstack();
				return;
			}

			const int resumed = thread->PopFromStackAndSetCurrent(2);

			if (resumed == -1)
			{
				thread->PopFromCallstack();
				return;
			}

			if (resumed == 1)
				return;
		}

		//  Native tail (0x6A3380 block): overlay state word -> 1, then
		//  park — clear SleepRealTime (bit 25), set Sleeping (bit 24),
		//  sleep deadline -1. The following DecreaseStateMessageCount
		//  guard is dead in the native (the or'ing always cleared the
		//  tested bit), so the count drop is unconditional here.
		if (ScriptThread::CurrentScriptNode && thread->GetCurrentStackElement())
			thread->GetCurrentStackElement()->m_Current = 1;

		thread->DecreaseStateMessageCount();
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: the selector's begin handler (methods 0x4B1..0x4B4). The
	//  gated prologue runs once, then the node's overlay state goes to 1
	//  and the thread parks on an infinite real-time-off sleep — the
	//  native passes -1.0f to SetSleepTime(@0x48F2E0).
	static void Handler_6A3390(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state != 0)
		{
			if (!thread->HasCallStackRef())
			{
				thread->PopFromCallstack();
				return;
			}

			const int resumed = thread->PopFromStackAndSetCurrent(1);

			if (resumed == -1)
			{
				thread->PopFromCallstack();
				return;
			}

			if (resumed == 1)
				return;
		}

		if (ScriptThread::CurrentScriptNode && thread->GetCurrentStackElement())
			thread->GetCurrentStackElement()->m_Current = 1;

		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: build and lay out the D-pad selector's widget tree (native
	//  @0x6A4320, the walk State_6A59E0 runs before installing the fade
	//  thread). Resolves the nine HUD sprites by name into params 1..9,
	//  then re-polls the selector list property (4) on the current node's
	//  parent and sizes/positions each sprite from the list elements'
	//  sprite bounds, zeroing every widget alpha it touches and finishing
	//  with marker 9 and params[10] = 4.0. *outFlag is 1 on success and 0
	//  when a name lookup comes back empty; a pending callstack ref aborts
	//  the walk silently. Element indices 0/1/2 and field offsets follow
	//  the native list accesses (GlobalScriptsArray[118] stride).
	static void Helper_6A4320(ScriptThread* thread, int* outFlag)
	{
		if (!outFlag)
			return;

		Node* const node = ScriptThread::CurrentScriptNode;

		if (!node || !node->m_Parameters)
			return;

		uint32_t* const parameters = node->m_Parameters;

		auto hasRef = [&]() { return thread && thread->HasCallStackRef(); };
		auto findNode = [&](const char* name) -> Node* {
			int args[2] = { 0, (int)(uintptr_t)name };
			node->FindNode_Impl(args);
			return (Node*)(uintptr_t)args[0];
		};
		//  Polls property 4 on CurrentScriptNode's parent and journals the
		//  slot, the pair every list read below is preceded by.
		auto pollParent = [&](uint32_t& out) {
			out = 0;
			Node* const parent = node->m_Parent;
			if (parent)
			{
				PollWord_869E80(parent, 4, out);
				parent->_86B4B0(4);
			}
		};
		auto listElemNode = [&](uint32_t listWord, int index, int fieldOffset) -> Node* {
			uint32_t* const element = List118Element(listWord, index);
			return element ? (Node*)(uintptr_t)*(const uint32_t*)((const char*)element + fieldOffset) : nullptr;
		};
		auto vec = [](const float* v) -> Vector4f& { return *(Vector4f*)const_cast<float*>(v); };
		auto getPos = [&](Node* n, float* v) {
			if (n)
				n->GetPos(vec(v));
			else
				v[0] = v[1] = v[2] = v[3] = 0.0f;
		};
		auto getSize = [&](Node* n, float* v) {
			if (n)
				((Sprite*)n)->GetSpriteSize(vec(v));
			else
				v[0] = v[1] = v[2] = v[3] = 0.0f;
		};
		auto setPos = [&](Node* n, const float* v) { if (n) n->SetPos(vec(v)); };
		auto setSize = [&](Node* n, const float* v) { if (n) ((Sprite*)n)->SetSpriteSize(vec(v)); };

		Node* found = findNode("DPad_Sprite");
		node->_86B4B0(0);
		parameters[0x04 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found;
		if (hasRef())
			return;
		if (!found)
		{
			*outFlag = 0;
			return;
		}

		found = findNode("Pause_Icon");
		node->_86B4B0(3);
		parameters[0x10 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found;
		if (hasRef())
			return;
		if (!found)
		{
			*outFlag = 0;
			return;
		}

		found = findNode("Pause_Icon_BG");
		node->_86B4B0(4);
		parameters[0x14 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found;
		if (hasRef())
			return;
		if (!found)
		{
			*outFlag = 0;
			return;
		}

		found = findNode("Medkit_Icon");
		node->_86B4B0(5);
		parameters[0x18 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found;
		if (hasRef())
			return;
		if (!found)
		{
			*outFlag = 0;
			return;
		}

		found = findNode("Medkit_Icon_BG");
		node->_86B4B0(6);
		parameters[0x1C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found;
		if (hasRef())
			return;
		if (!found)
		{
			*outFlag = 0;
			return;
		}

		found = findNode("Rewind_Icon");
		node->_86B4B0(7);
		parameters[0x20 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found;
		if (hasRef())
			return;
		if (!found)
		{
			*outFlag = 0;
			return;
		}

		found = findNode("Rewind_Icon_BG");
		node->_86B4B0(8);
		parameters[0x24 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found;
		if (hasRef())
			return;
		if (!found)
		{
			*outFlag = 0;
			return;
		}

		found = findNode("LocoMove_Icon");
		node->_86B4B0(1);
		parameters[0x08 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found;
		if (hasRef())
			return;
		if (!found)
		{
			*outFlag = 0;
			return;
		}

		found = findNode("LocoMove_Icon_BG");
		node->_86B4B0(2);
		parameters[0x0C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found;
		if (hasRef())
			return;
		if (!found)
		{
			*outFlag = 0;
			return;
		}

		float vA[4], vB[4], vC[4], vD[4], vE[4], vF[4], vG[4], vH[4];
		uint32_t pollOut = 0;

		pollParent(pollOut);
		getPos(listElemNode(pollOut, 1, 4), vA);
		vC[0] = vA[0]; vC[1] = vA[1]; vC[2] = vA[2];

		pollParent(pollOut);
		getPos(listElemNode(pollOut, 1, 8), vA);
		vF[0] = vC[0];
		vG[0] = vC[0] - vA[0];
		vF[1] = vC[1];
		vG[1] = vC[1] - vA[1];
		vF[2] = vC[2];
		vF[3] = 0.0f;
		vG[2] = vC[2] - vA[2];
		vH[3] = 0.0f;
		vG[3] = 0.0f;
		vH[0] = vG[0]; vH[1] = vG[1]; vH[2] = vG[2];

		pollParent(pollOut);
		getPos(listElemNode(pollOut, 1, 4), vA);
		vC[0] = vA[0]; vC[1] = vA[1]; vC[2] = vA[2];

		pollParent(pollOut);
		getSize(listElemNode(pollOut, 1, 4), vA);
		vH[0] = vA[0]; vH[1] = vA[1]; vH[2] = vA[2];

		getSize((Node*)(uintptr_t)parameters[0x04 / sizeof(uint32_t)], vA);
		vF[0] = vA[0]; vF[1] = vA[1]; vF[2] = vA[2];

		pollParent(pollOut);
		getSize(listElemNode(pollOut, 1, 4), vA);
		vC[3] = vA[0];
		vD[0] = vA[1];
		vD[1] = vA[2];
		vD[2] = 0.0f;
		vE[0] = vC[0];
		vB[0] = vC[0] + (vH[0] - vF[0]) * 0.5f;
		vE[1] = vC[1];
		vE[2] = vC[2];
		vE[3] = 0.0f;
		vB[1] = vC[1] + vD[0] + 3.0f;
		vF[2] = vC[2];
		vF[3] = 0.0f;
		vB[2] = vC[2];
		vB[3] = 0.0f;
		vF[0] = vB[0];
		vF[1] = vB[1];
		setPos((Node*)(uintptr_t)parameters[0x04 / sizeof(uint32_t)], vB);

		pollParent(pollOut);
		getPos(listElemNode(pollOut, 1, 4), vA);
		vB[0] = vA[0]; vB[1] = vA[1]; vB[2] = vA[2]; vB[3] = 0.0f;
		setPos((Node*)(uintptr_t)parameters[0x08 / sizeof(uint32_t)], vB);

		pollParent(pollOut);
		getSize(listElemNode(pollOut, 1, 4), vA);
		vB[0] = vA[0]; vB[1] = vA[1]; vB[2] = vA[2]; vB[3] = 0.0f;
		setSize((Node*)(uintptr_t)parameters[0x08 / sizeof(uint32_t)], vB);
		SetWidgetAlpha((Node*)(uintptr_t)parameters[0x08 / sizeof(uint32_t)], 0.0f);

		pollParent(pollOut);
		getPos(listElemNode(pollOut, 1, 8), vA);
		vB[0] = vA[0]; vB[1] = vA[1]; vB[2] = vA[2]; vB[3] = 0.0f;
		setPos((Node*)(uintptr_t)parameters[0x0C / sizeof(uint32_t)], vB);

		pollParent(pollOut);
		getSize(listElemNode(pollOut, 1, 8), vA);
		vB[0] = vA[0]; vB[1] = vA[1]; vB[2] = vA[2]; vB[3] = 0.0f;
		setSize((Node*)(uintptr_t)parameters[0x0C / sizeof(uint32_t)], vB);
		SetWidgetAlpha((Node*)(uintptr_t)parameters[0x0C / sizeof(uint32_t)], 0.0f);

		pollParent(pollOut);
		getSize(listElemNode(pollOut, 2, 4), vA);
		vB[0] = vA[0]; vB[1] = vA[1]; vB[2] = vA[2]; vB[3] = 0.0f;
		setSize((Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)], vB);

		getPos((Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)], vA);
		vC[1] = vA[1];
		vC[2] = vA[2];

		pollParent(pollOut);
		getPos(listElemNode(pollOut, 2, 4), vA);
		vB[0] = vA[0];
		vF[1] = vA[1];
		vF[2] = vA[2];
		vF[3] = 0.0f;
		vE[1] = vC[1];
		vE[2] = vC[2];
		vB[1] = vC[1];
		vB[2] = vC[2];
		vB[3] = 0.0f;
		vC[0] = vB[0];
		vE[0] = vB[0];
		vF[0] = vB[0];
		setPos((Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)], vB);

		getPos((Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)], vA);
		vC[0] = vA[0];
		vC[2] = vA[2];

		getPos((Node*)(uintptr_t)parameters[0x04 / sizeof(uint32_t)], vA);
		vF[0] = vA[0]; vF[1] = vA[1]; vF[2] = vA[2];

		getSize((Node*)(uintptr_t)parameters[0x04 / sizeof(uint32_t)], vA);
		vH[0] = vA[0]; vH[1] = vA[1]; vH[2] = vA[2];

		getSize((Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)], vA);
		vD[0] = vA[0]; vD[1] = vA[1]; vD[2] = vA[2];

		vB[0] = vH[0]; vB[1] = vH[1]; vB[2] = vH[2]; vB[3] = 0.0f;
		vA[1] = (vH[1] - vD[1]) * 0.5f + vF[1];
		vD[2] = 0.0f;
		vE[0] = vC[0];
		vA[0] = vC[0];
		vE[2] = vC[2];
		vA[2] = vC[2];
		vA[3] = 0.0f;
		vC[1] = vA[1];
		vE[1] = vA[1];
		setPos((Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)], vA);
		SetWidgetAlpha((Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)], 0.0f);

		pollParent(pollOut);
		getSize(listElemNode(pollOut, 2, 8), vB);
		vA[0] = vB[0]; vA[1] = vB[1]; vA[2] = vB[2];
		vA[3] = 0.0f;
		setSize((Node*)(uintptr_t)parameters[0x14 / sizeof(uint32_t)], vA);

		getPos((Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)], vA);
		vA[0] = vA[0] - vG[0];
		vA[1] = vA[1] - vG[1];
		vA[2] = vA[2] - vG[2];
		vD[2] = 0.0f;
		vB[3] = 0.0f;
		vA[3] = 0.0f;
		vB[0] = vA[0];
		vB[1] = vA[1];
		vB[2] = vA[2];
		vC[3] = vA[0];
		vD[0] = vA[1];
		vD[1] = vA[2];
		setPos((Node*)(uintptr_t)parameters[0x14 / sizeof(uint32_t)], vA);
		SetWidgetAlpha((Node*)(uintptr_t)parameters[0x14 / sizeof(uint32_t)], 0.0f);

		getSize((Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)], vB);
		vA[0] = vB[0]; vA[1] = vB[1]; vA[2] = vB[2];
		vA[3] = 0.0f;
		setSize((Node*)(uintptr_t)parameters[0x18 / sizeof(uint32_t)], vA);

		getPos((Node*)(uintptr_t)parameters[0x18 / sizeof(uint32_t)], vA);
		vC[1] = vA[1];
		vC[2] = vA[2];

		pollParent(pollOut);
		getPos(listElemNode(pollOut, 0, 4), vA);
		vE[1] = vC[1];
		vE[2] = vC[2];
		vA[1] = vC[1];
		vA[2] = vC[2];
		vA[3] = 0.0f;
		vC[0] = vA[0];
		vE[0] = vA[0];
		setPos((Node*)(uintptr_t)parameters[0x18 / sizeof(uint32_t)], vA);

		getPos((Node*)(uintptr_t)parameters[0x18 / sizeof(uint32_t)], vA);
		vC[0] = vA[0];
		vC[2] = vA[2];

		getPos((Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)], vA);
		vE[0] = vC[0];
		vA[0] = vC[0];
		vE[2] = vC[2];
		vA[2] = vC[2];
		vA[3] = 0.0f;
		vC[1] = vA[1];
		vE[1] = vA[1];
		setPos((Node*)(uintptr_t)parameters[0x18 / sizeof(uint32_t)], vA);
		SetWidgetAlpha((Node*)(uintptr_t)parameters[0x18 / sizeof(uint32_t)], 0.0f);

		getSize((Node*)(uintptr_t)parameters[0x14 / sizeof(uint32_t)], vB);
		vA[0] = vB[0]; vA[1] = vB[1]; vA[2] = vB[2];
		vA[3] = 0.0f;
		setSize((Node*)(uintptr_t)parameters[0x1C / sizeof(uint32_t)], vA);

		getPos((Node*)(uintptr_t)parameters[0x18 / sizeof(uint32_t)], vA);
		vC[3] = vA[0];
		vD[0] = vA[1];
		vD[1] = vA[2];
		vD[2] = 0.0f;
		vA[0] = vC[3] - vG[0];
		vA[1] = vD[0] - vG[1];
		vA[2] = vD[1] - vG[2];
		vB[3] = 0.0f;
		vA[3] = 0.0f;
		vB[0] = vA[0];
		vB[1] = vA[1];
		vB[2] = vA[2];
		setPos((Node*)(uintptr_t)parameters[0x1C / sizeof(uint32_t)], vA);
		SetWidgetAlpha((Node*)(uintptr_t)parameters[0x1C / sizeof(uint32_t)], 0.0f);

		getSize((Node*)(uintptr_t)parameters[0x10 / sizeof(uint32_t)], vB);
		vA[0] = vB[0]; vA[1] = vB[1]; vA[2] = vB[2];
		vA[3] = 0.0f;
		setSize((Node*)(uintptr_t)parameters[0x20 / sizeof(uint32_t)], vA);

		pollParent(pollOut);
		getPos(listElemNode(pollOut, 1, 4), vB);
		vA[0] = vB[0]; vA[1] = vB[1]; vA[2] = vB[2];
		vA[3] = 0.0f;
		setPos((Node*)(uintptr_t)parameters[0x20 / sizeof(uint32_t)], vA);

		getPos((Node*)(uintptr_t)parameters[0x20 / sizeof(uint32_t)], vA);
		vC[0] = vA[0];
		vC[2] = vA[2];

		getPos((Node*)(uintptr_t)parameters[0x20 / sizeof(uint32_t)], vA);
		vF[0] = vA[0]; vF[1] = vA[1]; vF[2] = vA[2];

		getSize((Node*)(uintptr_t)parameters[0x20 / sizeof(uint32_t)], vA);
		vH[0] = vA[0]; vH[1] = vA[1]; vH[2] = vA[2];

		getSize((Node*)(uintptr_t)parameters[0x04 / sizeof(uint32_t)], vA);
		vC[3] = vF[0];
		vD[0] = vF[1];
		vD[1] = vF[2];
		vD[2] = 0.0f;
		vB[0] = vH[0]; vB[1] = vH[1]; vB[2] = vH[2]; vB[3] = 0.0f;
		vA[1] = vA[1] + vH[1] + 6.0f + vF[1];
		vE[0] = vC[0];
		vA[0] = vC[0];
		vE[2] = vC[2];
		vA[2] = vC[2];
		vA[3] = 0.0f;
		vC[1] = vA[1];
		vE[1] = vA[1];
		setPos((Node*)(uintptr_t)parameters[0x20 / sizeof(uint32_t)], vA);
		SetWidgetAlpha((Node*)(uintptr_t)parameters[0x20 / sizeof(uint32_t)], 0.0f);

		getSize((Node*)(uintptr_t)parameters[0x14 / sizeof(uint32_t)], vB);
		vA[0] = vB[0]; vA[1] = vB[1]; vA[2] = vB[2];
		vA[3] = 0.0f;
		setSize((Node*)(uintptr_t)parameters[0x24 / sizeof(uint32_t)], vA);

		getPos((Node*)(uintptr_t)parameters[0x20 / sizeof(uint32_t)], vA);
		vC[3] = vA[0];
		vD[0] = vA[1];
		vD[1] = vA[2];
		vD[2] = 0.0f;
		vA[0] = vC[3] - vG[0];
		vA[1] = vD[0] - vG[1];
		vA[2] = vD[1] - vG[2];
		vB[3] = 0.0f;
		vA[3] = 0.0f;
		vB[0] = vA[0];
		vB[1] = vA[1];
		vB[2] = vA[2];
		setPos((Node*)(uintptr_t)parameters[0x24 / sizeof(uint32_t)], vA);
		SetWidgetAlpha((Node*)(uintptr_t)parameters[0x24 / sizeof(uint32_t)], 0.0f);

		node->_86B4B0(9);
		parameters[0x28 / sizeof(uint32_t)] = 0x40800000; // 4.0f
		*outFlag = 1;

		//  The native also fills the E-0x40 stack vector on the way through
		//  but never reads it back; keep the writes above, mark it used.
		(void)vE;
	}

	//  Purpose: first resume point of method 0x13B. Runs the widget-tree
	//  builder (Helper_6A4320) against the current node; when it reports
	//  success, records the selector's two handlers on the callstack
	//  (0x48CE10 -> StoreMethodInformation with field_4 = 0 and the
	//  GlobalScriptsArray[60] script), then parks by dropping one message
	//  count.
	static void State_6A59E0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int flag = 0;

		Helper_6A4320(thread, &flag);

		if (flag)
			thread->StoreMethodInformation(&Handler_6A3320, 0, &Handler_6A3390,
			                                node, (Scriptbaked*)GlobalScriptsArray[60]);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: rebuild the selector overlay thread (method 0x4B1). Polls
	//  property 0 on the selector record node (Cache params[0x264] ->
	//  params[0x18] -> params[0x10]), polls property 0xD on the node that
	//  returned, and when that node does not report itself disabled runs
	//  the widget seeding (Helper_6A409E) and then the widget walk, each
	//  under the saved CurrentScriptNode. Always drops one message count
	//  (native @0x48CD50).
	static void State_6A5A30(ScriptThread* thread)
	{
		Node* const saved = ScriptThread::CurrentScriptNode;
		Node* const cache = CacheScriptNode;

		uint32_t word = 0;
		uint32_t disabledWord = 0;

		if (cache && cache->m_Parameters)
			if (Node* const record = (Node*)(uintptr_t)cache->m_Parameters[0x264 / sizeof(uint32_t)])
				if (Node* const holder = (Node*)(uintptr_t)record->m_Parameters[0x18 / sizeof(uint32_t)])
					if (Node* const flag = (Node*)(uintptr_t)holder->m_Parameters[0x10 / sizeof(uint32_t)])
					{
						PollWord_869E80(flag, 0x0, word);

						if (Node* const polled = (Node*)(uintptr_t)word)
							PollWord_869E80(polled, 0xD, disabledWord);
					}

		bool isDisabled = false;

		if (Node* const flag = (Node*)(uintptr_t)disabledWord)
			if (Node::IsLiveRegisteredNode(flag))
				flag->IsDisabled(&isDisabled);

		if (!isDisabled)
		{
			ScriptThread::CurrentScriptNode = saved;
			Helper_6A409E(thread, 0);

			if (!thread->HasCallStackRef())
			{
				ScriptThread::CurrentScriptNode = saved;
				ResolveWidgets(thread, saved);
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x4B2 — install the selector thread on the cached
	//  node exactly as 0x4B1 does, without the disable gate (the native
	//  runs the widget walk and re-records the method with phase -1 on
	//  the class's own global-script slot).
	static void State_6A5AC0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;

		if (!node)
			return;

		ResolveWidgets(thread, node);

		thread->StoreMethodInformation(&Local_6A3810, -1, &Handler_6A3390,
		                               node, (Scriptbaked*)GlobalScriptsArray[116]);
	}

	//  Purpose: method 0x4B3 — run the staged setup directly on the
	//  cached selector node: hand it to Local_6A3810 once, then to
	//  Local_6A3DB0 so both the fade-in and the per-frame fade are armed
	//  in the same call.
	static void State_6A37F0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;

		if (!node)
			return;

		thread->StoreMethodInformation(&Local_6A3810, -1, &Handler_6A3390,
		                               node, (Scriptbaked*)GlobalScriptsArray[116]);

		thread->StoreMethodInformation(&Local_6A3DB0, -1, &Handler_6A3390,
		                               node, (Scriptbaked*)GlobalScriptsArray[116]);
	}

	//  Purpose: method 0x4B4 — tear the selector down: clear the widget
	//  alphas and pop, leaving the overlay node's state alone.
	static void State_6A5AF0(ScriptThread* thread)
	{
		if (Node* const node = ScriptThread::CurrentScriptNode)
			ClearWidgets(thread, node);

		thread->PopFromCallstack();
	}

	//  Purpose: the selector overlay's own thread. Stages (jump table at
	//  @0x6A3D8C): 0 resolves the four direction widgets and sends the
	//  selector record's word 1 / word 5 down the cached node's poll pair
	//  into locals[0]/locals[1]; 1 mirrors locals[0] back into member
	//  0x1080 (the down-edge of that word is what re-arms the overlay);
	//  2..5 run the fade — while the base channel is below 1.0 every
	//  channel steps by rate * real time and the thread re-arms itself on
	//  state 4, once it converges the alphas are republished at 1.0,
	//  Local_6A3DB0 is installed as the steady-state child, and the
	//  thread parks on state 6.
	static void Local_6A3810(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		Node* const node = ScriptThread::CurrentScriptNode;

		int* const locals = (int*)(uintptr_t)thread->CurrentLocalSlot(0);

		if (state == 0)
		{
			thread->SetCurrentStackState(3);

			Node* const record = CacheScriptNode;

			Node* const a = record ? (Node*)(uintptr_t)record->m_Parameters[0x18 / sizeof(uint32_t)] : nullptr;
			Node* const b = a ? (Node*)(uintptr_t)a->m_Parameters[0x84 / sizeof(uint32_t)] : nullptr;
			Node* const c = b ? (Node*)(uintptr_t)b->m_Parameters[0x18 / sizeof(uint32_t)] : nullptr;
			Node* const source = c ? (Node*)(uintptr_t)c->m_Parameters[0x8C / sizeof(uint32_t)] : nullptr;

			uint32_t first = 1;
			DirectSend_869E60(source, -0x13, first);
			locals[0] = (int)first;

			if (thread->HasCallStackRef())
			{
				const int resumed = thread->PopFromStackAndSetCurrent(1);

				if (resumed == -1)
					return ParkTail(thread);

				if (resumed == 1)
					return;
			}

			uint32_t second = 5;
			DirectSend_869E60(source, -0x13, second);
			locals[1] = (int)second;

			if (thread->HasCallStackRef())
			{
				const int resumed = thread->PopFromStackAndSetCurrent(2);

				if (resumed == -1)
					return ParkTail(thread);

				if (resumed == 1)
					return;
			}

			if (node)
				ResolveWidgets(thread, node);

			if (thread->HasCallStackRef())
			{
				const int resumed = thread->PopFromStackAndSetCurrent(3);

				if (resumed == -1)
					return ParkTail(thread);

				if (resumed == 1)
					return;
			}
		}

		if (state == 1)
		{
			if (node && node->m_Parameters)
				node->m_Parameters[0x1080 / sizeof(uint32_t)] = (uint32_t)locals[0];

			if (thread->HasCallStackRef())
			{
				const int resumed = thread->PopFromStackAndSetCurrent(2);

				if (resumed == -1)
					return ParkTail(thread);

				if (resumed == 1)
					return;
			}
		}

		if (state == 2 || state == 3 || state == 4 || state == 5)
		{
			if (thread->HasCallStackRef())
			{
				const int resumed = thread->PopFromStackAndSetCurrent(5);

				if (resumed == -1)
					return ParkTail(thread);

				if (resumed == 1)
					return;
			}

			Node* const params = node && node->m_Parameters
			                   ? (Node*)(uintptr_t)node->m_Parameters[0x18 / sizeof(uint32_t)]
			                   : nullptr;

			if (!params)
				return ParkTail(thread);

			Node* const base   = (Node*)(uintptr_t)params->m_Parameters[0x04 / sizeof(uint32_t)];
			Node* const alpha  = (Node*)(uintptr_t)params->m_Parameters[0x10 / sizeof(uint32_t)];
			Node* const alpha2 = (Node*)(uintptr_t)params->m_Parameters[0x14 / sizeof(uint32_t)];
			Node* const next   = (Node*)(uintptr_t)params->m_Parameters[0x20 / sizeof(uint32_t)];
			Node* const next2  = (Node*)(uintptr_t)params->m_Parameters[0x24 / sizeof(uint32_t)];
			Node* const prev   = (Node*)(uintptr_t)params->m_Parameters[0x18 / sizeof(uint32_t)];
			Node* const prev2  = (Node*)(uintptr_t)params->m_Parameters[0x1C / sizeof(uint32_t)];
			Node* const tail   = (Node*)(uintptr_t)params->m_Parameters[0x08 / sizeof(uint32_t)];
			Node* const tail2  = (Node*)(uintptr_t)params->m_Parameters[0x0C / sizeof(uint32_t)];

			const float current = GetWidgetAlpha(base);

			if (current >= 1.0f)
			{
				//  Converged: republish all four widget pairs at alpha 1.
				SetWidgetAlpha(alpha, 1.0f);
				SetWidgetAlpha(alpha2, 1.0f);

				const float copy = GetWidgetAlpha(alpha);
				SetWidgetAlpha(alpha2, copy);

				float nextAlpha = next ? GetWidgetAlpha(next) : 0.0f;
				SetWidgetAlpha(next, nextAlpha * 1.0f);
				nextAlpha = GetWidgetAlpha(next);
				SetWidgetAlpha(next2, nextAlpha);

				float prevAlpha = prev ? GetWidgetAlpha(prev) : 0.0f;
				SetWidgetAlpha(prev, prevAlpha * 1.0f);
				prevAlpha = GetWidgetAlpha(prev);
				SetWidgetAlpha(prev2, prevAlpha);

				SetWidgetAlpha(tail, 1.0f);
				const float tailAlpha = GetWidgetAlpha(tail);
				SetWidgetAlpha(tail2, tailAlpha);

				thread->StoreMethodInformation(&Local_6A3810, -1, &Handler_6A3390,
				                               node, (Scriptbaked*)GlobalScriptsArray[116]);

				if (thread->HasCallStackRef())
				{
					const int resumed = thread->PopFromStackAndSetCurrent(6);

					if (resumed == -1)
					{
						thread->DecreaseStateMessageCount();
						thread->PopFromCallstack();
					}
				}

				return;
			}

			//  Still fading in: step every channel by rate * real time.
			const float step = GetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x28 / sizeof(uint32_t)])
			                 * Scene::RealTimePassed;

			float value = ClampUnit(GetWidgetAlpha(base) + step);
			SetWidgetAlpha(base, value);

			value = ClampUnit(GetWidgetAlpha(alpha) - step);
			SetWidgetAlpha(alpha, value);
			SetWidgetAlpha(alpha2, GetWidgetAlpha(alpha));

			value = ClampUnit(GetWidgetAlpha(next) - step);
			SetWidgetAlpha(next, value);
			SetWidgetAlpha(next2, GetWidgetAlpha(next));

			value = ClampUnit(GetWidgetAlpha(prev) - step);
			SetWidgetAlpha(prev, value);
			SetWidgetAlpha(prev2, GetWidgetAlpha(prev));

			if (node && thread->GetCurrentStackElement())
				thread->GetCurrentStackElement()->m_Current = 4;

			if (thread->IsSceneTimeSynced())
				thread->SetFrameWait(Scene::TotalFrames + 1);
			else
				thread->SetFrameWait(Scene::NewFrameNumber + 1);
		}
	}

	//  Purpose: keep the four selector widget pairs' alphas in sync while
	//  the selector stays up (the steady-state child Local_6A3810 installs
	//  on state 6). The base channel steps toward its target by rate *
	//  real time, its pair follows it, and the other three channels step
	//  the same way; the thread re-arms one frame at a time.
	static void Local_6A3DB0(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state > 4)
		{
			ParkTail(thread);
			return;
		}

		if (state == 0)
		{
			//  First entry: consume one message and fall into the walk.
			thread->SetCurrentStackState(1);
		}
		else if (state == 3 || state == 4)
		{
			if (thread->HasCallStackRef())
			{
				const int resumed = thread->PopFromStackAndSetCurrent(state == 3 ? 3 : 4);

				if (resumed == -1)
				{
					ParkTail(thread);
					return;
				}

				if (resumed == 1)
					return;
			}
		}

		Node* const node = ScriptThread::CurrentScriptNode;

		if (!node || !node->m_Parameters)
			return;

		Node* const params = (Node*)(uintptr_t)node->m_Parameters[0x18 / sizeof(uint32_t)];

		if (!params)
			return;

		const float alpha = GetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x04 / sizeof(uint32_t)]);

		if (alpha > 0.0f)
		{
			const float step = GetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x28 / sizeof(uint32_t)])
			                 * Scene::RealTimePassed;

			int* const locals = (int*)(uintptr_t)thread->CurrentLocalSlot(0);

			//  Channel 0: [0x04] steps, [0x10] and [0x14] follow it.
			float value = ClampUnit(GetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x04 / sizeof(uint32_t)]) - step);
			SetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x04 / sizeof(uint32_t)], value);
			SetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x10 / sizeof(uint32_t)], GetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x04 / sizeof(uint32_t)]));
			SetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x14 / sizeof(uint32_t)], GetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x10 / sizeof(uint32_t)]));

			//  Channel 1: [0x08] then [0x0C].
			value = ClampUnit(GetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x08 / sizeof(uint32_t)]) - step);
			SetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x08 / sizeof(uint32_t)], value);
			SetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x0C / sizeof(uint32_t)], GetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x08 / sizeof(uint32_t)]));

			//  Channel 2: [0x20] then [0x24].
			value = ClampUnit(GetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x20 / sizeof(uint32_t)]) - step);
			SetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x20 / sizeof(uint32_t)], value);
			SetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x24 / sizeof(uint32_t)], GetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x20 / sizeof(uint32_t)]));

			//  Channel 3: [0x18] then [0x1C].
			value = ClampUnit(GetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x18 / sizeof(uint32_t)]) - step);
			SetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x18 / sizeof(uint32_t)], value);
			SetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x1C / sizeof(uint32_t)], GetWidgetAlpha((Node*)(uintptr_t)params->m_Parameters[0x18 / sizeof(uint32_t)]));

			locals[0] = (int)(uintptr_t)params;
		}

		if (thread->GetCurrentStackElement())
			thread->GetCurrentStackElement()->m_Current = 1;

		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Helper_6A409E (@0x6A40B0) and Helper_6A4320 (@0x6A4320) are the
	//  widget seeding/tree walk the selector runs from State_6A5A30 and
	//  State_6A59E0 before the fade thread is installed; both are ported
	//  above against the native list accesses (GlobalScriptsArray[118]).
};

HUD_DPad_selector_ctrl::Create();
