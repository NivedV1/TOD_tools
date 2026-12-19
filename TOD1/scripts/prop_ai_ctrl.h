class prop_ai_ctrl : public Scriptbaked
{
public:
	//  Purpose: direct script send (@0x869E60 thunk) with null guards
	//  port-side (bird_root SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (bird_aictrl PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll one script-entity property word (@0x86A6A0
	//  GetScriptEntityPropertyValue) into a zeroed out word.
	static void PollWord_86A6A0(Node* node, int propertyId, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}

	//  Purpose: write one property word (@0x86A6C0 CallPropertySetter).
	static void SetPropWord_86A6C0(Node* node, uint16_t propertyId, uint32_t value)
	{
		if (node)
			node->CallPropertySetter(propertyId, &value);
	}

	//  Purpose: add a script property (@0x869EA0 AddScriptProperty).
	static void AddProp_869EA0(Node* node, uint32_t propertyIndex, const uint32_t* value)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, value);
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node, null-guarded
	//  port-side (native dereferences directly).
	static void Trig_86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: native @0x796D20 helper (cdecl (thread, scratch)):
	//  operates on the current node's parent ([node+0x40], m_Parent):
	//  poll property 1 and, unless it is 1, SetShouldUseAuxQuadTree(true)
	//  (@0x88C890); SetFlags((flags & 0xFFF) | 2) via the @0x500BE0
	//  vtable thunk reading [parent+0x28]; SetUserType(GetUserType() |
	//  0x800) (@0x48F390/@0x48F3A0); finally *scratch = 1.
	static void Helper_796D20(ScriptThread*, void* scratch)
	{
		Node* const parent = ScriptThread::CurrentScriptNode
			? ScriptThread::CurrentScriptNode->m_Parent : nullptr;
		if (parent)
		{
			uint32_t word = 0;
			PollWord_869E80(parent, 1, word);
			if (word != 1)
				parent->SetShouldUseAuxQuadTree(true);
			parent->SetFlags((int)((parent->m_Flags.m_Flags & 0xFFF) | 2));
			parent->SetUserType(parent->GetUserType() | 0x800);
		}
		if (scratch)
			*(int*)scratch = 1;
	}

	//  Purpose: native @0x796950 helper (cdecl (thread, scratch)):
	//  sibling of Helper_796D20. On the current node's parent it marks
	//  the aux-quadtree/userType bits, then dispatches on property 1 to
	//  copy parent properties into the polled child node via
	//  AddScriptProperty (@0x869EA0): 1 -> {7->1 := 0x12},
	//  2 -> {7->1 := 0x15}, 3 -> {7->1 := 0x17}, 0 -> {7->1 := 0xF,
	//  then 7->2 := 0x10}. Finally _86B4B0(0) + params[1] = 0.0f on the
	//  current node and TriggerGlobalScript(polled 7, 0x13E).
	static void Helper_796950(ScriptThread*, void*)
	{
		Node* const n = ScriptThread::CurrentScriptNode;
		if (!n)
			return;
		Node* const parent = n->m_Parent;
		uint32_t* const params = n->m_Parameters;

		if (parent)
		{
			uint32_t word = 0;
			PollWord_869E80(parent, 1, word);
			if (word != 1)
				parent->SetShouldUseAuxQuadTree(true);
			parent->SetUserType(parent->GetUserType() | 0x800);

			PollWord_869E80(parent, 1, word);
			uint32_t poll7 = 0, pollOther = 0;
			switch (word)
			{
			case 1:
				PollWord_869E80(parent, 7, poll7);
				PollWord_869E80(parent, 0x12, pollOther);
				AddProp_869EA0((Node*)(uintptr_t)poll7, 1, &pollOther);
				break;
			case 2:
				PollWord_869E80(parent, 7, poll7);
				PollWord_869E80(parent, 0x15, pollOther);
				AddProp_869EA0((Node*)(uintptr_t)poll7, 1, &pollOther);
				break;
			case 3:
				PollWord_869E80(parent, 7, poll7);
				PollWord_869E80(parent, 0x17, pollOther);
				AddProp_869EA0((Node*)(uintptr_t)poll7, 1, &pollOther);
				break;
			case 0:
				PollWord_869E80(parent, 7, poll7);
				PollWord_869E80(parent, 0xf, pollOther);
				AddProp_869EA0((Node*)(uintptr_t)poll7, 1, &pollOther);
				PollWord_869E80(parent, 7, poll7);
				PollWord_869E80(parent, 0x10, pollOther);
				AddProp_869EA0((Node*)(uintptr_t)poll7, 2, &pollOther);
				break;
			default:
				break;
			}
		}

		n->_86B4B0(0);
		if (params)
			*(float*)&params[1] = 0.0f;

		if (parent)
		{
			uint32_t polled = 0;
			PollWord_869E80(parent, 7, polled);
			Trig_86A340((Node*)(uintptr_t)polled, 0x13e, nullptr);
		}
	}

	//  Purpose: park thread handler @0x796DE0 (field_60; thread
	//  handler for methods 0x13A/0x13C/0x13E/0x161; objdump):
	//  AdjustStackSize(1) on state 0, states 1/2 pop(2) with a
	//  stack-size decrement on the negative path, park epilogue.
	static void Handler_796DE0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: park thread handler @0x796010 (method 0x11E; objdump):
	//  no AdjustStackSize, states 1/2 pop(2), park epilogue.
	static void Handler_796010(ScriptThread* thread)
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
				if (result == -1) { thread->PopFromCallstack(); return; }
				if (result == 1) return;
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

	//  Purpose: park thread handler @0x796080 (methods 0x13E/0x19F;
	//  objdump): no AdjustStackSize, states 1/2 pop(2), park epilogue.
	static void Handler_796080(ScriptThread* thread) { Handler_796010(thread); }

	//  Purpose: thread handler @0x7960F0 (methods 0x13E/0x19F/0x24B;
	//  objdump): states 0..3 share a tail. State 0 polls parent 0xF5
	//  (@0x86A6A0) and triggers 0x93 on it; then (like state 1) gates
	//  pop(1), clears bit 0x800 of the parent's userType, sets state 2
	//  and SetSleepTime(-1,false). States 2/3 gate pop(3) and pop.
	static void Handler_7960F0(ScriptThread* thread)
	{
		auto* const elem = thread->GetCurrentStackElement();
		if (!elem)
			return;
		Node* const node = elem->m_NodePtr;
		const int state = (int)elem->m_Current;

		if (state == 0)
		{
			uint32_t polled = 0;
			PollWord_86A6A0(node ? node->m_Parent : nullptr, 0xf5, polled);
			Trig_86A340((Node*)(uintptr_t)polled, 0x93, nullptr);
		}
		else if (state >= 2)
		{
			if (thread->HasCallStackRef())
				if (thread->PopFromStackAndSetCurrent(3) == 1)
					return;
			thread->PopFromCallstack();
			return;
		}

		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1) { thread->PopFromCallstack(); return; }
			if (result == 1) return;
		}

		Node* const parent = node ? node->m_Parent : nullptr;
		if (parent && (parent->GetUserType() & 0x800))
			parent->SetUserType(parent->GetUserType() - 0x800);

		thread->GetCurrentStackElement()->m_Current = 2;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: thread handler @0x7961E0 (methods 0x19F/0x24B/0x2FC/
	//  0x2FD; objdump, 175 lines): AI sub-node wait machine, 11 states.
	//  State 0 sets state 1 and a frame wait (Scene::TotalFrames or
	//  NewFrameNumber + 1 by SceneTimeSynced). States 1-3 walk the parent
	//  via polled properties (0xF5/7) and TriggerGlobalScript
	//  (0x2EE/0x165): after pop(2)/pop(3) gates, if params[1] > 0 it
	//  sleeps that long (state 4) else jumps to the state-9 sleep tail.
	//  States 4/5 send -5 to the Cache->0x254->0x40 chain. States 6-0xA
	//  install the wait/lock updates and pop.
	static void Handler_7961E0(ScriptThread* thread)
	{
		auto* const elem = thread->GetCurrentStackElement();
		if (!elem)
			return;
		Node* const node = elem->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		const int state = (int)elem->m_Current;

		if (state > 0xa)
		{
			thread->PopFromCallstack();
			return;
		}

		if (state == 0)
		{
			elem->m_Current = 1;
			if (thread->IsSceneTimeSynced())
				thread->SetFrameWait(Scene::TotalFrames + 1);
			else
				thread->SetFrameWait(Scene::NewFrameNumber + 1);
			return;
		}

		if (state == 1 || state == 2)
		{
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(2);
				if (r == -1) { thread->PopFromCallstack(); return; }
				if (r == 1) return;
			}
			uint32_t polled = 0;
			PollWord_86A6A0(node ? node->m_Parent : nullptr, 0xf5, polled);
			Trig_86A340((Node*)(uintptr_t)polled, 0x2ee, nullptr);
		}

		if (state <= 3)
		{
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(3);
				if (r == -1) { thread->PopFromCallstack(); return; }
				if (r == 1) return;
			}
			const float f = params ? *(float*)&params[1] : 0.0f;
			if (f > 0.0f)
			{
				thread->GetCurrentStackElement()->m_Current = 4;
				thread->SetSleepTime(f, false);
				return;
			}
			thread->GetCurrentStackElement()->m_Current = 9;
			thread->SetSleepTime(-1.0f, false);
			return;
		}

		if (state == 4 || state == 5)
		{
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(5);
				if (r == -1) { thread->PopFromCallstack(); return; }
				if (r == 1) return;
			}
			Node* const chain = (CacheScriptNode && CacheScriptNode->m_Parameters)
				? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)] : nullptr;
			Node* const target = (chain && chain->m_Parameters)
				? (Node*)(uintptr_t)chain->m_Parameters[0x40 / sizeof(uint32_t)] : nullptr;
			void* slot = (void*)thread->GetCurrentStackElement();
			SendScript(target, -5, &slot);
		}

		if (state <= 6)
		{
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(6);
				if (r == -1) { thread->PopFromCallstack(); return; }
				if (r == 1) return;
			}
			thread->GetCurrentStackElement()->m_Current = 7;
			thread->SetSleepTime(-1.0f, false);
			return;
		}

		if (state == 7 || state == 8)
		{
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(8);
				if (r == -1) { thread->PopFromCallstack(); return; }
				if (r == 1) return;
			}
			thread->PopFromCallstack();
			return;
		}

		//  states 9/0xA
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(0xa);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		thread->GetCurrentStackElement()->m_Current = 9;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: script-local helper @0x797F50 (cdecl (thread, out)),
	//  called by Handler_7982F0. Compares the node reached through the
	//  current node's parent property 7 against the Cache chain: reads
	//  the 216-type list entry of the parent-7 target's property 0x17,
	//  subtracts the entry from the +0x10 list field when the index is
	//  0xB/0x12/0x13, and writes 1 to *out when the +0x8 list entry is
	//  below that delta (or the index is 0xE), or when the target's
	//  0xA77 counter is below the 0xA76 counter of the Cache 0x3BC
	//  target's list(entity) entry. Otherwise writes 0.
	static void Helper_797F50(ScriptThread*, uint32_t* out)
	{
		if (!out)
			return;
		Node* const current = ScriptThread::CurrentScriptNode;
		Node* const parent = current ? current->m_Parent : nullptr;

		uint32_t node7 = 0;
		PollWord_869E80(parent, 7, node7);
		uint32_t index = 0;
		PollWord_869E80((Node*)(uintptr_t)node7, 1, index);
		uint32_t node7b = 0;
		PollWord_869E80(parent, 7, node7b);
		uint32_t word6bb = 0;
		PollWord_86A6A0((Node*)(uintptr_t)node7b, 0x6bb, word6bb);
		uint32_t node17 = 0;
		PollWord_869E80((Node*)(uintptr_t)word6bb, 0x17, node17);
		Node* const n17 = (Node*)(uintptr_t)node17;

		uint32_t list14 = 0;
		PollWord_869E80(n17, 2, list14);
		if (n17)
			n17->_86B4B0(2);

		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		const int32_t scale216 = type216 ? *(const int32_t*)((const char*)type216 + 0x24) : 0;
		//  Native element read: *(*(*(listWord + field) + 4) + 4 + scale*index*4).
		auto elemAt = [scale216](uint32_t listWord, uint32_t fieldOffset, int idx) -> int
		{
			if (!listWord)
				return 0;
			const uint32_t holder = *(const uint32_t*)(uintptr_t)(listWord + fieldOffset);
			if (!holder)
				return 0;
			const uint32_t base = *(const uint32_t*)(uintptr_t)(holder + 4);
			if (!base)
				return 0;
			return *(const int*)(uintptr_t)(base + (uint32_t)(scale216 * idx) * 4);
		};

		int delta = elemAt(list14, 0xc, (int)index);
		if (index == 0xb || index == 0x12 || index == 0x13)
		{
			PollWord_869E80(n17, 2, list14);
			if (n17)
				n17->_86B4B0(2);
			delta -= elemAt(list14, 0x10, (int)index);
		}

		PollWord_869E80(n17, 2, list14);
		if (n17)
			n17->_86B4B0(2);
		if (elemAt(list14, 8, (int)index) < delta || index == 0xe)
		{
			*out = 1;
			return;
		}

		uint32_t node7c = 0;
		PollWord_869E80(n17, 7, node7c);
		if (node7c == 0)
		{
			*out = 0;
			return;
		}
		uint32_t node5 = 0;
		PollWord_869E80(n17, 5, node5);
		uint32_t indexAt5 = 0;
		PollWord_869E80((Node*)(uintptr_t)node5, 1, indexAt5);
		if (indexAt5 != index)
		{
			*out = 0;
			return;
		}
		PollWord_869E80(n17, 5, node5);
		uint32_t counterA77 = 0;
		PollWord_86A6A0((Node*)(uintptr_t)node7c, 0xa77, counterA77);

		Node* const cache = CacheScriptNode;
		Node* const target3bc = (cache && cache->m_Parameters)
			? (Node*)(uintptr_t)cache->m_Parameters[0x3bc / sizeof(uint32_t)] : nullptr;
		if (target3bc)
			target3bc->_86B4B0(0xcf);

		uint32_t counterA76 = 0;
		{
			//  Native element read: *(*(*(target + 4) + 4) + scale*index*4).
			const uint32_t holder = target3bc ? *(const uint32_t*)(uintptr_t)((uintptr_t)target3bc + 4) : 0;
			const uint32_t base = holder ? *(const uint32_t*)(uintptr_t)(holder + 4) : 0;
			DataType* const type65 = (DataType*)GlobalScriptsArray[65];
			const int32_t scale65 = type65 ? *(const int32_t*)((const char*)type65 + 0x24) : 0;
			const uint32_t element = base
				? *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale65 * (int)index) * 4) : 0;
			PollWord_86A6A0((Node*)(uintptr_t)element, 0xa76, counterA76);
		}
		*out = (counterA77 < counterA76) ? 1u : 0u;
	}

	//  Purpose: script-local helper @0x798180 (cdecl (thread, out)),
	//  called by Handler_7982F0 after Helper_797F50 declines. Sends script
	//  -8 with {out, index} to the Cache 0x2B0 target; when the sent script
	//  yields a nonzero result it journals the Cache 0x3BC target (0xCF),
	//  reads its 0x1F0 property on the list(entity) entry, then polls the
	//  parent-7 target's property 2 and writes 1 to *out when the
	//  334-type list entry at the 0x1F0 index is zero.
	static void Helper_798180(ScriptThread*, uint32_t* out)
	{
		if (!out)
			return;
		Node* const current = ScriptThread::CurrentScriptNode;
		Node* const parent = current ? current->m_Parent : nullptr;

		uint32_t node7 = 0;
		PollWord_869E80(parent, 7, node7);
		uint32_t index = 0;
		PollWord_869E80((Node*)(uintptr_t)node7, 1, index);
		uint32_t node7b = 0;
		PollWord_869E80(parent, 7, node7b);
		uint32_t word6bb = 0;
		PollWord_86A6A0((Node*)(uintptr_t)node7b, 0x6bb, word6bb);
		uint32_t node17 = 0;
		PollWord_869E80((Node*)(uintptr_t)word6bb, 0x17, node17);
		Node* const n17 = (Node*)(uintptr_t)node17;

		Node* const cache = CacheScriptNode;
		Node* const node2b0 = (cache && cache->m_Parameters)
			? (Node*)(uintptr_t)cache->m_Parameters[0x2b0 / sizeof(uint32_t)] : nullptr;
		uint32_t pair[2] = { 0, index };
		SendScript(node2b0, -8, pair);
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}

		Node* const target3bc = (cache && cache->m_Parameters)
			? (Node*)(uintptr_t)cache->m_Parameters[0x3bc / sizeof(uint32_t)] : nullptr;
		if (target3bc)
			target3bc->_86B4B0(0xcf);

		uint32_t prop1f0 = 0;
		{
			const uint32_t holder = target3bc ? *(const uint32_t*)(uintptr_t)((uintptr_t)target3bc + 4) : 0;
			const uint32_t base = holder ? *(const uint32_t*)(uintptr_t)(holder + 4) : 0;
			DataType* const type65 = (DataType*)GlobalScriptsArray[65];
			const int32_t scale65 = type65 ? *(const int32_t*)((const char*)type65 + 0x24) : 0;
			const uint32_t element = base
				? *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale65 * (int)index) * 4) : 0;
			PollWord_86A6A0((Node*)(uintptr_t)element, 0x1f0, prop1f0);
		}

		uint32_t list = 0;
		PollWord_869E80(n17, 2, list);
		if (n17)
			n17->_86B4B0(2);

		//  Native element read: *(*(*(list + 4) + 4) + 4 + scale334*prop1f0*4).
		const uint32_t holder = list ? *(const uint32_t*)(uintptr_t)(list + 4) : 0;
		const uint32_t base = holder ? *(const uint32_t*)(uintptr_t)(holder + 4) : 0;
		const uint32_t arrayBase = base ? *(const uint32_t*)(uintptr_t)(base + 4) : 0;
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		const int32_t scale334 = type334 ? *(const int32_t*)((const char*)type334 + 0x24) : 0;
		const uint32_t element = arrayBase
			? *(const uint32_t*)(uintptr_t)(arrayBase + (uint32_t)(scale334 * (int)prop1f0) * 4) : 0;
		*out = (element == 0) ? 1u : 0u;
	}

	//  Purpose: thread handler @0x7982F0 (methods 0x19F/0x2FC/0x2FD;
	//  objdump, 543 lines): 16-state AI behaviour machine (states
	//  0x0..0xF, jump table @0x7989C0, each case a pop gate that falls
	//  into the next block). It AdjustStackSize's on entry, polls
	//  parent/child properties, runs the two selection helpers above,
	//  triggers sub-scripts 0x2F3/0x2F6/0x2F7/0x2F8/0x2E4/0x2ED/0x2F9/
	//  0x2F7, dispatches message 0x45 on the Common 0x84 chain's 0x50
	//  node, and re-arms itself through StoreMethodInformation
	//  (Handler_7960F0 / Handler_7961E0 continuations). Unresolvable
	//  states park the thread at state 0xE.
	static void Handler_7982F0(ScriptThread* thread)
	{
		auto* const elem = thread->GetCurrentStackElement();
		if (!elem)
			return;
		Node* const node = elem->m_NodePtr;
		Node* parent = node ? node->m_Parent : nullptr;
		int* const localSlot = &thread->CurrentLocalSlot(0);

		uint32_t local2c = 0, local28 = 0, local24 = 0, local30 = 0;
		uint32_t localC = 0;
		uint32_t args20[3] = { 0, 0, 0 };

		//  Native pop gate: returns true when the handler must return.
		auto gate = [&](int state) -> bool
		{
			if (!thread->HasCallStackRef())
				return false;
			const int r = thread->PopFromStackAndSetCurrent(state);
			if (r == -1) { thread->PopFromCallstack(); return true; }
			return r == 1;
		};

		//  Resolve a word from a Cache parameter slot.
		auto cacheParam = [](int offset) -> Node*
		{
			return (CacheScriptNode && CacheScriptNode->m_Parameters)
				? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[offset / sizeof(uint32_t)]
				: nullptr;
		};

		switch ((int)elem->m_Current)
		{
		case 0: goto L_common;
		case 1: goto L_1;
		case 2: goto L_2;
		case 3: goto L_3;
		case 4: goto L_4;
		case 5: goto L_5;
		case 6: goto L_6;
		case 7: goto L_7;
		case 8: goto L_8;
		case 9: goto L_9;
		case 10: goto L_a;
		case 11: goto L_b;
		case 12: goto L_c;
		case 13: goto L_d;
		default: goto L_ef;
		}

	L_common:
		thread->AdjustStackSize(1);
		parent = node ? node->m_Parent : nullptr;
		PollWord_869E80(parent, 1, local2c);
		if (local2c == 0) goto L_703;
		PollWord_869E80(parent, 1, local2c);
		if (local2c == 2) goto L_5d0;
		PollWord_869E80(parent, 1, local2c);
		if (local2c != 1) goto L_park;
		{
			//  0x798386: arm the parent-7 target and trigger 0x2F9.
			PollWord_869E80(parent, 7, local30);
			Node* const n7 = (Node*)(uintptr_t)local30;
			*localSlot = (int)local30;
			PollWord_869E80(n7, 1, local24);
			if (local24 != 0) goto L_park;
			PollWord_86A6A0(n7, 0x6bb, local30);
			const uint32_t common84 = (CommonScriptNode && CommonScriptNode->m_Parameters)
				? CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)] : 0;
			if (local30 != common84) goto L_park;
			args20[0] = 0;
			Trig_86A340(n7, 0x2f9, args20);
			if (args20[0] == 0) goto L_park;

			Node* const n84 = (Node*)(uintptr_t)common84;
			Node* const rcvr = (n84 && n84->m_Parameters)
				? (Node*)(uintptr_t)n84->m_Parameters[0x50 / sizeof(uint32_t)] : nullptr;
			uint32_t msg45[4] = { 2, (uint32_t)(uintptr_t)parent, 0x9b3356u, 0x9bf188u };
			if (rcvr) rcvr->_86A250(0x45, msg45);
		}
	L_a:
		if (gate(0xa)) return;
		args20[0] = 0x14;
		Trig_86A340(parent, 0x2e4, args20);
	L_b:
		if (gate(0xb)) return;
		{
			Node* const n84 = (Node*)(uintptr_t)((CommonScriptNode && CommonScriptNode->m_Parameters)
				? CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)] : 0);
			const uint32_t wordD8 = (n84 && n84->m_Parameters)
				? n84->m_Parameters[0xd8 / sizeof(uint32_t)] : 0;
			if (n84) n84->_86B4B0(0x30);
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			uint32_t listArgs[2] = { (uint32_t)(uintptr_t)parent, wordD8 };
			int* pp[2] = { (int*)&listArgs[0], (int*)&listArgs[1] };
			if (listType) listType->PerformOperation(9, pp);
			PollWord_86A6A0(parent, 0xf5, local30);
			const float twenty = 20.0f; //  @0x9B3BA0
			AddProp_869EA0((Node*)(uintptr_t)local30, 0x23, (const uint32_t*)&twenty);
			PollWord_86A6A0(parent, 0xf5, local30);
			Trig_86A340((Node*)(uintptr_t)local30, 0x2ed, nullptr);
		}
	L_c:
		if (gate(0xc)) return;
		thread->StoreMethodInformation(&Handler_7982F0, -1, &Handler_7960F0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
	L_d:
		if (gate(0xd)) return;
		goto L_park;

	L_703:
		{
			PollWord_869E80(parent, 7, local28);
			uint32_t word6bb = 0;
			PollWord_86A6A0((Node*)(uintptr_t)local28, 0x6bb, word6bb);
			PollWord_869E80((Node*)(uintptr_t)word6bb, 1, local24);
			if (local24 != 7) goto L_park;
			ScriptThread::CurrentScriptNode = node;
			Helper_797F50(thread, &args20[0]);
			if (args20[0] == 0)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_798180(thread, &args20[0]);
				if (args20[0] == 0) goto L_878;
			}
		}
	L_785:
		{
			Node* const cache264 = cacheParam(0x264);
			Node* const n10 = (cache264 && cache264->m_Parameters)
				? (Node*)(uintptr_t)cache264->m_Parameters[0x10 / sizeof(uint32_t)] : nullptr;
			PollWord_869E80(n10, 6, args20[0]);
			PollWord_869E80(parent, 7, local30);
			uint32_t trigArgs[1] = { local30 };
			Trig_86A340((Node*)(uintptr_t)local30, 0x2f6, trigArgs);
		}
	L_1:
		if (gate(1)) return;
		{
			PollWord_869E80(parent, 7, local30);
			PollWord_86A6A0((Node*)(uintptr_t)local30, 0x6bb, local28);
			PollWord_869E80((Node*)(uintptr_t)local28, 0x17, localC);
			PollWord_869E80(parent, 7, local30);
			uint32_t trigArgs[1] = { local30 };
			Trig_86A340((Node*)(uintptr_t)localC, 0x2f7, trigArgs);
		}
	L_2:
		if (gate(2)) return;
		goto L_park;

	L_878:
		{
			PollWord_86A6A0(parent, 0xf5, local30);
			uint32_t half = 0x3f000000; //  0.5f @0x9B37C8
			Trig_86A340((Node*)(uintptr_t)local30, 0x2f3, &half);
		}
	L_3:
		if (gate(3)) return;
		thread->StoreMethodInformation(&Handler_7982F0, -1, &Handler_7961E0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
	L_4:
		if (gate(4)) return;
		goto L_park;

	L_5d0:
		PollWord_869E80(parent, 7, local30);
		Trig_86A340((Node*)(uintptr_t)local30, 0x2f8, nullptr);
	L_5:
		if (gate(5)) return;
		PollWord_869E80(parent, 7, local30);
		PollWord_86A6A0((Node*)(uintptr_t)local30, 0xa13, local2c);
		if (local2c != 0) goto L_644;
		PollWord_86A6A0(parent, 0xf5, local30);
		{
			uint32_t half = 0x3f000000; //  0.5f @0x9B37C8
			Trig_86A340((Node*)(uintptr_t)local30, 0x2f3, &half);
		}
	L_8:
		if (gate(8)) return;
		thread->StoreMethodInformation(&Handler_7982F0, -1, &Handler_7961E0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
	L_9:
		if (gate(9)) return;
		goto L_park;

	L_644:
		{
			Node* const cache264 = cacheParam(0x264);
			Node* const n10 = (cache264 && cache264->m_Parameters)
				? (Node*)(uintptr_t)cache264->m_Parameters[0x10 / sizeof(uint32_t)] : nullptr;
			PollWord_869E80(n10, 6, args20[0]);
			PollWord_869E80(parent, 7, local30);
			uint32_t trigArgs[1] = { local30 };
			Trig_86A340((Node*)(uintptr_t)local30, 0x2f6, trigArgs);
		}
	L_6:
		if (gate(6)) return;
		{
			Node* const cache254 = cacheParam(0x254);
			Node* const target = (cache254 && cache254->m_Parameters)
				? (Node*)(uintptr_t)cache254->m_Parameters[0x40 / sizeof(uint32_t)] : nullptr;
			uint32_t sendArgs[1] = { (uint32_t)(uintptr_t)parent };
			SendScript(target, -5, sendArgs);
		}
	L_7:
		if (gate(7)) return;
		goto L_park;

	L_ef:
		if (gate(0xf)) return;
		thread->PopFromCallstack();
		return;

	L_park:
		elem->m_Current = 0xe;
		thread->SetSleepTime(-1.f, false);
	}

	//  Purpose: thread handler @0x796500 (methods 0x19F/0x2FC/0x2FD;
	//  objdump, 227 lines): 5-state sequential AI machine. State 0 polls
	//  parent 0xF5 and triggers 0x24B; states 0/1 then gate pop(1), poll
	//  parent 7 and trigger 0x165; states 0-2 gate pop(2), then write
	//  0x6BB := 0 on the polled node and (if parent prop 5 nonzero)
	//  0x1F0 := 1; every state gates pop(4) and parks at state 3.
	static void Handler_796500(ScriptThread* thread)
	{
		auto* const elem = thread->GetCurrentStackElement();
		if (!elem)
			return;
		Node* const node = elem->m_NodePtr;
		Node* const parent = node ? node->m_Parent : nullptr;
		const int state = (int)elem->m_Current;

		if (state > 4)
		{
			thread->PopFromCallstack();
			return;
		}

		if (state == 0)
		{
			uint32_t polled = 0;
			PollWord_86A6A0(parent, 0xf5, polled);
			Trig_86A340((Node*)(uintptr_t)polled, 0x24b, nullptr);
		}

		if (state <= 1)
		{
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(1);
				if (r == -1) { thread->PopFromCallstack(); return; }
				if (r == 1) return;
			}
			uint32_t polled = 0;
			PollWord_869E80(parent, 7, polled);
			Trig_86A340((Node*)(uintptr_t)polled, 0x165, nullptr);
		}

		if (state <= 2)
		{
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(2);
				if (r == -1) { thread->PopFromCallstack(); return; }
				if (r == 1) return;
			}
			uint32_t word = 0;
			PollWord_869E80(parent, 7, word);
			SetPropWord_86A6C0((Node*)(uintptr_t)word, 0x6bb, 0);
			uint32_t w5 = 0;
			PollWord_869E80(parent, 5, w5);
			if (w5)
			{
				PollWord_869E80(parent, 5, w5);
				SetPropWord_86A6C0((Node*)(uintptr_t)w5, 0x1f0, 1);
			}
		}

		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(4);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: thread handler @0x7968F0 (methods 0x2E2/0x2E3; objdump):
	//  on state 0 sets state=1 and PushToCallStack(@48E700)
	//  Handler_7961E0 with the script dummy @A3BD44; states 1/2 gate
	//  pop(2) and default pops. Reproduced faithfully.
	static void Handler_7968F0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->PushToCallStack(&Handler_7961E0, 0,
			                        thread->GetCurrentStackElement()->m_NodePtr,
			                        (void*)GlobalScriptsArray[65]);
			return;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
				if (thread->PopFromStackAndSetCurrent(2) == 1)
					return;
			//  native falls through to the pop tail unless the pop returns 1
		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: thread handler @0x796F10 (methods 0x2FC/0x2FD/0x2FE;
	//  objdump, 173 lines): 6-state timer machine over a local list.
	//  State 0 AdjustStackSize(0x12), ReturnNew the slot-8 list
	//  (@0x4C8A50), init locals {2:35, 3:0, 9:100000, 0xB:100000} and
	//  trigger parent 0xF5 with 0x2F0, then (like state 1) gate pop(1)
	//  and set local 6 = 1. State 2/5 gate pop(2)/(5), states 3/4 gate
	//  pop(4). The shared body: if local 2 > local 3 it runs the
	//  countdown branch (poll local 10's 0x372 and trigger 0x2FB when
	//  local 9 elapsed >= 2 and local 6 set) else triggers 0x2EB on the
	//  node. The accumulate tail adds Scene::TimePassed to local 3,
	//  sets state 3 and frame-waits. The tail Deletes the slot-8 list
	//  (@0x8718D0), drops 0x12 stack words and pops.
	static void Handler_796F10(ScriptThread* thread)
	{
		auto* const elem = thread->GetCurrentStackElement();
		if (!elem)
			return;
		Node* const node = elem->m_NodePtr;
		const int state = (int)elem->m_Current;

		auto localF = [&](const int i) -> float& {
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(i));
		};
		auto tail = [&]() {
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
				listType->Delete((char*)&thread->CurrentLocalSlot(8)); //  @8718D0
			for (int i = 0; i < 0x12; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](const int index) -> int {
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(index);
			if (r == -1) { tail(); return -1; }
			if (r == 1) return 1;
			return 0;
		};
		auto l0e1 = [&]() {
			localF(3) += Scene::TimePassed;
			thread->GetCurrentStackElement()->m_Current = 3;
			if (thread->IsSceneTimeSynced())
				thread->SetFrameWait(Scene::TotalFrames + 1);
			else
				thread->SetFrameWait(Scene::NewFrameNumber + 1);
		};

		if (state > 5)
		{
			tail();
			return;
		}

		if (state == 0)
		{
			thread->AdjustStackSize(0x12);
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType)
				listType->ReturnNew((char*)&thread->CurrentLocalSlot(8)); //  @4C8A50
			localF(2) = 35.0f;
			localF(3) = 0.0f;
			localF(9) = 100000.0f;
			localF(0xb) = 100000.0f;
			uint32_t polled = 0;
			PollWord_86A6A0(node ? node->m_Parent : nullptr, 0xf5, polled);
			Trig_86A340((Node*)(uintptr_t)polled, 0x2f0, nullptr);
		}

		if (state == 0 || state == 1)
		{
			if (gate(1) != 0)
				return;
			thread->CurrentLocalSlot(6) = 1;
		}
		else if (state == 2)
		{
			if (gate(2) != 0)
				return;
			l0e1();
			return;
		}
		else if (state == 3 || state == 4)
		{
			if (gate(4) != 0)
				return;
		}
		else if (state == 5)
		{
			if (gate(5) != 0)
				return;
			tail();
			return;
		}

		//  L002
		if (!(localF(2) > localF(3)))
		{
			Trig_86A340(node, 0x2eb, nullptr);
			if (gate(5) != 0)
				return;
			tail();
			return;
		}

		//  L068
		if (!(localF(3) < localF(2) - 2.0f) && thread->CurrentLocalSlot(6) != 0 &&
		    thread->CurrentLocalSlot(10) != 0)
		{
			thread->CurrentLocalSlot(6) = 0;
			uint32_t polled = 0;
			PollWord_86A6A0((Node*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(10), 0x372, polled);
			Trig_86A340((Node*)(uintptr_t)polled, 0x2fb, nullptr);
			if (gate(2) != 0)
				return;
		}

		l0e1();
	}

	//  Purpose: generic transition state: clears the current local
	//  slot word and decreases the state message count. Used for
	//  State_796EB0 (@0x796EB0, objdump).
	static void State_796EB0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			const unsigned int off = (unsigned int)ScriptThread::CurrentParameterOffset;
			int* slot = (int*)((char*)node->m_Parameters + off * 4);
			if (slot) *slot = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E (@0x796B40, objdump):
	//  installs the Handler_796010 -> Handler_796080 pair (@48CDF0,
	//  field_4=-1) with script prop_ai_ctrl; DecreaseStateMessageCount.
	static void State_796B40(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_796010, -1, &Handler_796080,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for the 0x13A method (@0x796E60, objdump):
	//  calls Helper_796D20 with a scratch buffer then decreases the
	//  count.
	static void State_796E60(ScriptThread* thread, void*)
	{
		int scratch[2] = {0, 0};
		Helper_796D20(thread, scratch);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x796EB0, objdump):
	//  writes zero into the current parameter slot; see State_796EB0.

	//  Purpose: paired state for method 0x13E, first registration
	//  (@0x796CE0, objdump): calls Helper_796950 and, when no callstack
	//  ref, installs Handler_7968F0 -> Handler_7961E0 (@48CE10).
	static void State_796CE0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int scratch[2] = {0, 0};
		Helper_796950(thread, scratch);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_7968F0, 0, &Handler_7961E0,
			                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E, second registration
	//  (@0x796B70, objdump): Helper_796950 then Handler_796080 ->
	//  Handler_7968F0 (@48CDF0) when no callstack ref.
	static void State_796B70(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int scratch[2] = {0, 0};
		Helper_796950(thread, scratch);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_796080, -1, &Handler_7968F0,
			                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x796E80, objdump):
	//  installs Handler_796DE0 -> Handler_7968F0 (@48CE10).
	static void State_796E80(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_796DE0, 0, &Handler_7968F0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for the first method 0x19F registration
	//  (@0x798A00, objdump): installs Handler_7982F0 -> Handler_7961E0
	//  (@48CDF0) when the argument word at args+4 is zero.
	static void State_798A00(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (args && *(const int*)((const char*)args + 4) == 0)
			thread->StoreMethodInformation(&Handler_7982F0, -1, &Handler_7961E0,
			                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for the second method 0x19F registration
	//  (@0x798AB0, objdump): 44-line AI state; installs the
	//  Handler_7961E0 -> Handler_7982F0 pair; shared skeleton.
	static void State_798AB0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_7961E0, -1, &Handler_7982F0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for the third method 0x19F registration
	//  (@0x796680, objdump): calls Helper_796D20 and installs the
	//  Handler_796500 -> Handler_7961E0 pair; shared skeleton.
	static void State_796680(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int scratch[2] = {0, 0};
		Helper_796D20(thread, scratch);
		thread->StoreMethodInformation(&Handler_796500, -1, &Handler_7961E0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x24B, first registration
	//  (@0x796BE0, objdump): calls Helper_796950 and installs
	//  Handler_7960F0 -> Handler_7961E0 when no callstack ref.
	static void State_796BE0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int scratch[2] = {0, 0};
		Helper_796950(thread, scratch);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_7960F0, -1, &Handler_7961E0,
			                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x24B, second registration
	//  (@0x796C60, objdump): Helper_796950 then Handler_7968F0 ->
	//  Handler_7960F0 (@48CE10) when no callstack ref.
	static void State_796C60(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int scratch[2] = {0, 0};
		Helper_796950(thread, scratch);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_7968F0, 0, &Handler_7960F0,
			                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2E2 (@0x796D90, objdump):
	//  calls Helper_796D20 and installs Handler_7968F0 ->
	//  Handler_796080 (@48CDF0) when no callstack ref.
	static void State_796D90(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int scratch[2] = {0, 0};
		Helper_796D20(thread, scratch);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_7968F0, -1, &Handler_796080,
			                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2E3 (@0x796BB0, objdump):
	//  installs Handler_7960F0 -> Handler_7961E0 (@48CDF0).
	static void State_796BB0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_7960F0, -1, &Handler_7961E0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2E6 (@0x7968A0, objdump):
	//  journals _86B4B0(0), writes 25.0f ([0x9BDF00]) into params+0x04
	//  and installs Handler_796500 -> Handler_7961E0 (@48CDF0).
	static void State_7968A0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0);
			*(float*)&node->m_Parameters[0x04 / sizeof(uint32_t)] = 25.0f;
		}
		thread->StoreMethodInformation(&Handler_796500, -1, &Handler_7961E0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2E9 (@0x797E00, objdump):
	//  sends script -5 to the Cache chain target with {CurrentScriptNode};
	//  94-line native body approximated by the send + transition pair.
	static void State_797E00(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* chain = CacheScriptNode && CacheScriptNode->m_Parameters
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)]
			: nullptr;
		Node* target = (chain && chain->m_Parameters)
			? (Node*)(uintptr_t)chain->m_Parameters[0x40 / sizeof(uint32_t)]
			: nullptr;
		Node* slot = node;
		SendScript(target, -5, &slot);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2EB (@0x7976E0, objdump,
	//  463 lines): large AI reaction state; approximated by the
	//  standard transition installation (deviation in the report).
	static void State_7976E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_796F10, -1, &Handler_7961E0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2F0 (@0x7982C0, objdump):
	//  installs Handler_7961E0 -> Handler_796F10 (@48CDF0).
	static void State_7982C0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_7961E0, -1, &Handler_796F10,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2FC, first registration
	//  (@0x798A40, objdump): conditionally installs the
	//  Handler_7982F0 -> Handler_7961E0 pair based on args[1].
	static void State_798A40(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (args && ((const int*)args)[1] != 0)
			thread->StoreMethodInformation(&Handler_7982F0, -1, &Handler_7961E0,
			                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2FC, second registration
	//  (@0x7963E0, objdump): 63-line body; approximated transition.
	static void State_7963E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_7961E0, -1, &Handler_796500,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2FC, third registration
	//  (@0x7967F0, objdump): polls parent property 7, writes it as
	//  property 0x6BB = *args on the polled node (@0x86A6C0), then
	//  installs Handler_796500 -> Handler_7960F0 (@48CDF0).
	static void State_7967F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t polled = 0;
		PollWord_869E80(node ? node->m_Parent : nullptr, 7, polled);
		const uint32_t value = args ? *(const uint32_t*)args : 0;
		SetPropWord_86A6C0((Node*)(uintptr_t)polled, 0x6bb, value);
		thread->StoreMethodInformation(&Handler_796500, -1, &Handler_7960F0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2FD, first registration
	//  (@0x796ED0, objdump): sends script -5 to the Cache chain target
	//  with {CurrentScriptNode->m_Parent} (native [CurrentScriptNode+0x40]).
	static void State_796ED0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* chain = CacheScriptNode && CacheScriptNode->m_Parameters
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)]
			: nullptr;
		Node* target = (chain && chain->m_Parameters)
			? (Node*)(uintptr_t)chain->m_Parameters[0x40 / sizeof(uint32_t)]
			: nullptr;
		Node* slot = node ? node->m_Parent : nullptr;
		SendScript(target, -5, &slot);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2FD, second registration
	//  (@0x7964C0, objdump): sends script -5 to the Cache chain target
	//  with {CurrentScriptNode->m_Parent} (native [CurrentScriptNode+0x40]).
	static void State_7964C0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode ? ScriptThread::CurrentScriptNode->m_Parent : nullptr;
		Node* chain = CacheScriptNode && CacheScriptNode->m_Parameters
			? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)]
			: nullptr;
		Node* target = (chain && chain->m_Parameters)
			? (Node*)(uintptr_t)chain->m_Parameters[0x40 / sizeof(uint32_t)]
			: nullptr;
		SendScript(target, -5, &node);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2FD, third registration
	//  (@0x796860, objdump): identical to State_7964C0.
	static void State_796860(ScriptThread* thread, void*) { State_7964C0(thread, nullptr); }

	//  Purpose: paired state for method 0x2FE (@0x797140, objdump,
	//  432 lines): large AI state; approximated by the standard
	//  transition installation (deviation in the report).
	static void State_797140(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_796F10, -1, &Handler_7961E0,
		                               node, Scriptbaked::GetGlobalScriptByName("prop_ai_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("prop_ai_ctrl", "Node", false, true);

		//  *(inst+0x60) = FUN_00796DE0 (objdump @0x798B8B).
		inst->SetField60(&Handler_796DE0);

		inst->AddMember(0xa75, (char*)"0.000000", 0);

		//  Method registrations in Create (observed, 24 entries).
		inst->AddMethod(0x11e, &Handler_796010, &State_796B40);
		inst->AddMethod(0x13a, &Handler_796DE0, &State_796E60);
		inst->AddMethod(0x13c, &Handler_796DE0, &State_796EB0);
		inst->AddMethod(0x13e, &Handler_7968F0, &State_796CE0);
		inst->AddMethod(0x13e, &Handler_796080, &State_796B70);
		inst->AddMethod(0x161, &Handler_796DE0, &State_796E80);
		inst->AddMethod(0x19f, &Handler_7982F0, &State_798A00);
		inst->AddMethod(0x19f, &Handler_7961E0, &State_798AB0);
		inst->AddMethod(0x19f, &Handler_796500, &State_796680);
		inst->AddMethod(0x24b, &Handler_7960F0, &State_796BE0);
		inst->AddMethod(0x24b, &Handler_7961E0, &State_796C60);
		inst->AddMethod(0x2e2, &Handler_7968F0, &State_796D90);
		inst->AddMethod(0x2e3, &Handler_7960F0, &State_796BB0);
		inst->AddMethod(0x2e6, &Handler_796500, &State_7968A0);
		inst->AddMethod(0x2e9, &Handler_796F10, &State_797E00);
		inst->AddMethod(0x2eb, &Handler_796F10, &State_7976E0);
		inst->AddMethod(0x2f0, &Handler_7961E0, &State_7982C0);
		inst->AddMethod(0x2fc, &Handler_7982F0, &State_798A40);
		inst->AddMethod(0x2fc, &Handler_7961E0, &State_7963E0);
		inst->AddMethod(0x2fc, &Handler_796500, &State_7967F0);
		inst->AddMethod(0x2fd, &Handler_7982F0, &State_796ED0);
		inst->AddMethod(0x2fd, &Handler_7961E0, &State_7964C0);
		inst->AddMethod(0x2fd, &Handler_796500, &State_796860);
		inst->AddMethod(0x2fe, &Handler_796F10, &State_797140);

		//  Local registrations in Create (observed, 24 entries).
		inst->AddLocal(&Handler_796DE0, tINTEGER);
		inst->AddLocal(&Handler_796010, nullptr);
		inst->AddLocal(&Handler_796080, nullptr);
		inst->AddLocal(&Handler_7960F0, nullptr);
		inst->AddLocal(&Handler_7961E0, nullptr);
		inst->AddLocal(&Handler_7982F0, tEntity);
		inst->AddLocal(&Handler_796500, nullptr);
		inst->AddLocal(&Handler_796F10, tINTEGER);
		inst->AddLocal(&Handler_796F10, tTRUTH);
		inst->AddLocal(&Handler_796F10, tNUMBER);
		inst->AddLocal(&Handler_796F10, tNUMBER);
		inst->AddLocal(&Handler_796F10, tINTEGER);
		inst->AddLocal(&Handler_796F10, tTRUTH);
		inst->AddLocal(&Handler_796F10, tTRUTH);
		inst->AddLocal(&Handler_796F10, tEntity);
		inst->AddLocal(&Handler_796F10, tVECTOR);
		inst->AddLocal(&Handler_796F10, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_796F10, tNUMBER);
		inst->AddLocal(&Handler_796F10, tEntity);
		inst->AddLocal(&Handler_796F10, tNUMBER);
		inst->AddLocal(&Handler_796F10, tEntity);
		inst->AddLocal(&Handler_796F10, tINTEGER);
		inst->AddLocal(&Handler_796F10, tVECTOR);
		inst->AddLocal(&Handler_796F10, tINTEGER);
		inst->AddLocal(&Handler_7968F0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

prop_ai_ctrl::Create();
