//  HUD_ammo_bar — ported from TOD-GOG.exe (script class ctor @0x695DF0).
//
//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x695DF0 — 38 AddMember entries, SetField60(&Handler_68C480),
//    17 AddMethod entries and 12 AddLocal entries.
//    Handler_68C480 @0x68C480 — field_60 default handler shared by
//    methods 0x13A/0x13B/0x13D/0x2BE/0x344/0x461/0x4B7: staged park /
//    gated pop(2) / release idiom.
//    Handler_68C4F0 @0x68C4F0 — handler for method 0x11E (idle tick):
//    state 0 marks the stage consumed and sleeps one real-time frame;
//    states 1/2 gate pop(2); other states release.
//    Handler_68D100 @0x68D100 — handler for methods 0x11F/0x22D/0x48D/
//    0x4D4/0x4D5/0x4D6/0x4D7: state 0 grows the stack (AdjustStackSize(1))
//    then parks; states 1/2 gate pop(2) and decrement the flag-word
//    stack counter on release; other states release.
//    States (one per method id):
//      State_6919B0 (0x11E), State_695490 (0x11F), State_6954E0
//      (0x22D/0x2BE), State_68CC60 (0x13B), State_695590 (0x13D),
//      State_6919E0 (0x392), State_68D1C0 (0x48D), State_695CC0
//      (0x4D4), State_695D40 (0x4D5), State_695DC0 (0x4D6),
//      State_68D1E0 (0x4D7).
//    Handler_68D220 @0x68D220, Handler_68EE90 @0x68EE90 and
//    Handler_6955B0 @0x6955B0 are ported below (REA pseudocode
//    cross-checked with objdump).
//    Local_692B90 @0x692B90 (widget resolution + first layout),
//    Local_691A10 @0x691A10 (visibility/alpha refresh + relayout
//    dispatch), Local_695640 @0x695640 (weapon-select text refresh)
//    and their inventory/ammo helpers Helper_68C800 @0x68C800,
//    Helper_68FF80 @0x68FF80, Helper_68FC60 @0x68FC60,
//    Helper_68FDE0 @0x68FDE0, Helper_692510 @0x692510,
//    Helper_692860 @0x692860, Helper_68F0D0 @0x68F0D0 are ported
//    below (REA pseudocode cross-checked with objdump).
//    State_68D450 @0x68D450 and Local_690020 @0x690020 are below.
//    Native @0x695500 (byte-identical to State_695590) is referenced
//    by no method or local in the ctor table and is not registered.
//
//  Globals referenced by the native code:
//    ScriptThread::CurrentScriptNode   @0xA3B75C
//    GlobalScriptsArray[44]            @0xA3B854 — the HUD_ammo_bar
//    Scriptbaked* slot inside GlobalScriptsArray (base 0xA3B7A4).
class HUD_ammo_bar : public Scriptbaked
{
public:
	//  Set while the opening HUD fallback is presenting the authored ammo
	//  widgets without a live weapon inventory.
	static bool& OpeningAmmoFallbackActive()
	{
		static bool active = false;
		return active;
	}
	//  Purpose: staged tail (per-file copy of the HUD_countdown /
	//  HUD_combo_meter helper). Park the thread without touching the
	//  callstack — read the scene time, SetCurrentStackState(1), flip
	//  the thread flag word to sleeping (clear bit 25, set bit 24)
	//  and set the sleep deadline to -1. The native inlines exactly
	//  this in the park branches of Handler_68C480 / Handler_68D100.
	static void ParkThreadStage(ScriptThread* thread)
	{
		thread->GetSceneTime();
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: gated PopFromStackAndSetCurrent (per-file copy of the
	//  HUD_combo_meter helper). Without a saved callstack ref the gate
	//  passes; otherwise pop(stackIndex): -1 decrements the flag-word
	//  stack counter and releases the callstack, 1 resumes the caller,
	//  anything else keeps the thread parked on the gate.
	static bool GatePop(ScriptThread* thread, const int stackIndex)
	{
		if (!thread->HasCallStackRef())
			return true;

		const int result = thread->PopFromStackAndSetCurrent(stackIndex);

		if (result == -1)
		{
			thread->PopFromCallstack();
			return false;
		}

		if (result == 1)
			return false;

		return true;
	}

	//  Purpose: native @0x62E140 flag helper (HUD_countdown copy):
	//  bail when target equals the current node's params+0x84,
	//  params+0x88 is set, or target is null; else SetFlags with
	//  (flags & 0xFFE) | 1.
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	//  Purpose: native @0x62E110 flag helper (HUD_countdown copy):
	//  bail when Common params[0x88] is set or target is null; else
	//  SetFlags(flags & 0xFFE) on the target.
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		if (CommonScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: read a parameter word/float by byte offset.
	static uint32_t& ParamWord(Node* node, const int byteOffset)
	{
		return node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	static float& ParamFloat(Node* node, const int byteOffset)
	{
		return *(float*)&node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	static Node* ParamNode(Node* node, const int byteOffset)
	{
		return node && node->m_Parameters
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: property setter/getter shims over the engine's
	//  @0x86A6C0 / @0x86A6A0 thiscalls (Node methods).
	static void SetPropFloat(Node* node, const uint16_t propertyId, const float value)
	{
		if (node)
			node->CallPropertySetter(propertyId, &value);
	}

	static void GetPropWord(Node* node, const int propertyId, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}

	static void GetPropFloat(Node* node, const int propertyId, float& out)
	{
		out = 0.0f;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}

	//  Purpose: @0x869E80 property poll (HUD_countdown idiom): read
	//  property `propertyIndex` of the node's script entity into out.
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: one-frame wait tail (@0x48F...): wait on
	//  Scene::TotalFrames + 1 when the thread is scene-time synced,
	//  otherwise on Scene::NewFrameNumber + 1.
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Native 0x68C480 (objdump). Purpose: field_60 default handler,
	//  shared by methods 0x13A/0x13B/0x13D/0x2BE/0x344/0x461/0x4B7.
	//  State 0 parks the stage (ParkThreadStage); states 1/2 gate
	//  pop(2) — 1 resumes the caller, -1 or an empty gate falls
	//  through to the park, otherwise the gate parks the tail; any
	//  other state releases the callstack.
	static void Handler_68C480(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			ParkThreadStage(thread);
			return;
		}

		if (state == 1 || state == 2)
		{
			if (!thread->HasCallStackRef())
			{
				ParkThreadStage(thread);
				return;
			}

			const int result = thread->PopFromStackAndSetCurrent(2);

			if (result == -1)
			{
				thread->PopFromCallstack();
				return;
			}

			if (result == 1)
				return;
		}
		else
		{
			//  State > 2 (native 0x68C4E1): release.
			thread->PopFromCallstack();
			return;
		}

		ParkThreadStage(thread);
	}

	//  Native 0x68C4F0 (objdump). Purpose: handler for method 0x11E —
	//  the ammo bar's idle tick. State 0 marks the stage consumed
	//  (SetCurrentStackState(1)) then puts the thread to sleep for one
	//  real-time frame (SetSleepTime(-1.0f), the 0xBF800000 push).
	//  States 1/2 gate pop(2): -1 releases, 1 resumes the caller,
	//  otherwise the gate falls through to the release; other states
	//  release.
	static void Handler_68C4F0(ScriptThread* thread)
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
			if (!GatePop(thread, 2))
				return;
		}

		//  Native 0x68C520: release.
		thread->PopFromCallstack();
	}

	//  Native 0x68D100 (objdump). Purpose: shared staged handler for
	//  methods 0x11F/0x22D/0x48D/0x4D4/0x4D5/0x4D6/0x4D7. State 0
	//  grows the stack by one (AdjustStackSize(1)) then parks the
	//  stage; states 1/2 gate pop(2) — -1 decrements the flag-word
	//  stack counter (WORD [thread+0x34]) and releases, 1 resumes the
	//  caller, otherwise the gate parks the tail; other states
	//  decrement the stack counter and release.
	static void Handler_68D100(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();

		if (state == 0)
		{
			thread->AdjustStackSize(1);
			ParkThreadStage(thread);
			return;
		}

		if (state == 1 || state == 2)
		{
			if (!thread->HasCallStackRef())
			{
				ParkThreadStage(thread);
				return;
			}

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
		else
		{
			//  State > 2 (native 0x68D132): drop one stack level
			//  (the flag-word low half is the stack size) and release.
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		ParkThreadStage(thread);
	}

	// Read HUD entity, integer and truth lists through the port's ListType
	// API. Their handles use C++ vector storage, not native list headers.
	static uint32_t ListWordAt(const uint32_t listWord, const int typeIndex, const int index)
	{
		ListType* const type = (ListType*)GlobalScriptsArray[typeIndex];
		return type ? type->ReadElementWord(listWord, index) : 0;
	}

	// Count the bullet-row entities when rebuilding the ammo HUD layout.
	static int EntityListCount(const uint32_t listWord)
	{
		int count = 0;
		uint32_t handle = listWord;
		int* args[2] = {&count, (int*)&handle};
		if (GlobalScriptsArray[65])
			((ListType*)GlobalScriptsArray[65])->PerformOperation(5, args);
		return count;
	}

	//  Purpose: Common+0x16C inventory capacity minus one (the scan
	//  bound of Helper_692510 / Helper_692860 / Helper_68FF80 /
	//  Helper_68C800; native reads the word directly per iteration).
	static int InventoryLastIndex(Node* commonParams)
	{
		return commonParams && commonParams->m_Parameters
			? (int)commonParams->m_Parameters[0x16C / sizeof(uint32_t)] - 1 : -1;
	}

	//  Purpose: the Common inventory holder word (Common
	//  params+0x84 -> +0x6C -> +0x14): a raw struct pointer whose
	//  own word (+0) is the list(truth) occupancy row and whose
	//  +8/+0x10/+0x14 words are the list(integer) ammo rows
	//  (GlobalScriptsArray[216] stride). The native reads these
	//  words directly off the holder pointer.
	static uint32_t InventoryWord(Node* commonParams)
	{
		Node* const holder6c = ParamNode(ParamNode(commonParams, 0x84), 0x6C);
		return holder6c && holder6c->m_Parameters
			? holder6c->m_Parameters[0x14 / sizeof(uint32_t)] : 0;
	}

	static uint32_t InventoryListWord(Node* commonParams, const int holderOffset)
	{
		const uint32_t holder = InventoryWord(commonParams);
		return holder ? *(const uint32_t*)((const char*)(uintptr_t)holder + holderOffset) : 0;
	}

	//  Purpose: native @0x68C800 (objdump + REA). Purpose: build the
	//  current node's params+0xAC list(integer) (the ammo table):
	//  push_back one zero per inventory slot (journal 0x1C, op 9),
	//  then assign fixed entries through op 0xB ({index, value,
	//  list} pointer array on GlobalScriptsArray[216]): [0xE]=0,
	//  [0]=1, [1]=1, [2]=3, [3]=3, [4]=2, [5]=2, [6]=1, [7]=1,
	//  [8]=3, [9]=3, [0xA]=4, [0xB]=11, [0x11]=11, [0x12]=7,
	//  [0x13]=8, [0xC]=5, [0xD]=6, [0xF]=9, [0x10]=0xA. Runs during
	//  Local_692B90's first-layout pass; the native journals 0x1C
	//  before every op call and never reads the callstack gate.
	static void Helper_68C800(ScriptThread* thread, void*)
	{
		Node* const cur = ScriptThread::CurrentScriptNode;
		if (!cur || !cur->m_Parameters)
			return;

		DataType* const listType = (DataType*)GlobalScriptsArray[216];
		uint32_t* const P = cur->m_Parameters;
		const uint32_t listWord = P[0xAC / sizeof(uint32_t)];

		const int lastIndex = InventoryLastIndex(CommonScriptNode);
		for (int i = 0; i <= lastIndex; ++i)
		{
			cur->_86B4B0(0x1C);
			if (listType)
			{
				uint32_t zero = 0;
				static_cast<ListType*>(listType)->AppendElementWords(listWord, (const int*)&zero);
			}
		}

		static const int assignPairs[20][2] = {
			{ 0xE, 0 }, { 0, 1 }, { 1, 1 }, { 2, 3 }, { 3, 3 },
			{ 4, 2 }, { 5, 2 }, { 6, 1 }, { 7, 1 }, { 8, 3 },
			{ 9, 3 }, { 0xA, 4 }, { 0xB, 0xB }, { 0x11, 0xB },
			{ 0x12, 7 }, { 0x13, 8 }, { 0xC, 5 }, { 0xD, 6 },
			{ 0xF, 9 }, { 0x10, 0xA },
		};
		for (const auto& pair : assignPairs)
		{
			cur->_86B4B0(0x1C);
			if (listType)
			{
				int idx = pair[0];
				int val = pair[1];
				int* pp[3] = { &idx, &val, (int*)&listWord };
				listType->PerformOperation(0xB, pp);
			}
		}
	}

	//  Purpose: native @0x68FF80 (objdump + REA). Purpose: resolve
	//  an inventory index to its row: pair[1] is the wanted
	//  index; scan 0..Common+0x16C-1 journalling 0xCF and polling
	//  property 0x1F0 on the Cache params+0x3BC node; the first
	//  slot whose poll equals pair[1] stores its index into
	//  pair[0]. Falls back to 0 when no slot matches or the
	//  capacity is empty.
	static void Helper_68FF80(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;

		Node* const source = ParamNode(CacheScriptNode, 0x3BC);
		const int lastIndex = InventoryLastIndex(CommonScriptNode);
		for (int i = 0; i <= lastIndex; ++i)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xCF);
			uint32_t polled = 0;
			if (source)
				source->GetScriptEntityPropertyValue(0x1F0, (uint8_t*)&polled);
			if (polled == pair[1])
			{
				pair[0] = (uint32_t)i;
				return;
			}
		}

		pair[0] = 0;
	}

	//  Purpose: native @0x68FC60 (objdump + REA). Purpose: map a
	//  weapon/inventory index (pair[1]) to the Cache+0x2B0 holder's
	//  per-weapon text-property word: journals 0xCF on the Cache
	//  node, polls property 0x1F0 on its params+0x3BC node, then
	//  only when the GlobalScriptsArray[334] list(truth) occupancy
	//  row of the Common inventory holder ([+0x14] -> [0]) is set
	//  for that slot, writes the +0x190/+0x194/+0x19C/+0x1A0/+0x198
	//  word (index 0/1/5-or-4/3/6) of Cache+0x2B0's params into
	//  pair[0]; otherwise (or for other indices) writes 0.
	static void Helper_68FC60(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;

		pair[0] = 0;

		Node* const source = CacheScriptNode ? ParamNode(CacheScriptNode, 0x3BC) : nullptr;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xCF);

		uint32_t polled = 0;
		if (source)
			source->GetScriptEntityPropertyValue(0x1F0, (uint8_t*)&polled);

		const uint32_t truthListType = 334;
		const uint32_t truthList = InventoryListWord(CommonScriptNode, 0);
		if (!truthList || ListWordAt(truthList, truthListType, (int)polled) == 0)
			return;

		Node* const cache2B0 = ParamNode(CacheScriptNode, 0x2B0);
		uint32_t* const cacheParams = cache2B0 ? cache2B0->m_Parameters : nullptr;
		if (!cacheParams)
			return;

		switch ((int)pair[1])
		{
		case 0: pair[0] = cacheParams[0x190 / sizeof(uint32_t)]; break;
		case 1: pair[0] = cacheParams[0x194 / sizeof(uint32_t)]; break;
		case 3: pair[0] = cacheParams[0x1A0 / sizeof(uint32_t)]; break;
		case 5: pair[0] = cacheParams[0x19C / sizeof(uint32_t)]; break;
		case 4: pair[0] = cacheParams[0x19C / sizeof(uint32_t)]; break;
		case 6: pair[0] = cacheParams[0x198 / sizeof(uint32_t)]; break;
		default: break;
		}
	}

	//  Purpose: native @0x68FDE0 (objdump + REA). Purpose: resolve
	//  whether the current weapon slot is "available" for the
	//  ammo-bar refresh: poll property 4 on the Common+0x58 node;
	//  zero yields 1, and a pair[1] of -1 yields 0. Otherwise poll
	//  property 1 on the same node up to three times (the native
	//  tests 1, then 2, then 0x19): 1 selects Cache property 0xD5B,
	//  2 or 0x19 selects 0xD5A, anything else property 0x10FA;
	//  journal 0xCF on the Cache node and poll the selected
	//  property on its params+0x3BC node with the
	//  GlobalScriptsArray[65] element indexed by pair[1], storing
	//  (word != 0) into pair[0].
	static void Helper_68FDE0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;

		Node* const holder84 = ParamNode(CommonScriptNode, 0x84);
		Node* const source = ParamNode(holder84, 0x58);

		uint32_t word = 0;
		PollWord_869E80(source, 4, word);
		if (word == 0)
		{
			pair[0] = 1;
			return;
		}

		if (pair[1] == 0xFFFFFFFFu)
		{
			pair[0] = 0;
			return;
		}

		uint32_t property = 0x10FA;
		for (int attempt = 0; attempt < 3; ++attempt)
		{
			PollWord_869E80(source, 4, word);
			uint32_t mode = 0;
			PollWord_869E80(source, 1, mode);
			if (mode == 1)
			{
				property = 0xD5B;
				break;
			}
			if (mode == 2 || mode == 0x19)
			{
				property = 0xD5A;
				break;
			}
		}

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xCF);

		uint32_t result = 0;
		Node* const listNode = ParamNode(CacheScriptNode, 0x3BC);
		const uint32_t listWord = listNode && listNode->m_Parameters
			? listNode->m_Parameters[0] : 0;
		const uint32_t element = ListWordAt(listWord, 65, (int)pair[1]);
		if (element)
			((Node*)(uintptr_t)element)->GetScriptEntityPropertyValue((int)property, (uint8_t*)&result);

		pair[0] = result != 0 ? 1 : 0;
	}

	//  Purpose: native @0x692510 (objdump + REA). Purpose: forward
	//  weapon scan: starting from Cache property 0x1F0 (polled on
	//  the Cache params+0x3BC node after journalling 0xCF), walk
	//  inventory slots current+1..capacity-1; for each slot whose
	//  GlobalScriptsArray[334] occupancy word is set, resolve it
	//  through Helper_68FF80 and accept the first whose
	//  GlobalScriptsArray[216] ammo rows (+8/+0x10/+0x14 of the
	//  Common inventory holder) read > 0. When none qualify, scan
	//  backwards 0..current-1 the same way; otherwise fall back to
	//  the current node's params+0xBC word. Bails (leaving *out
	//  untouched) when a step leaves a saved callstack ref.
	static void Helper_692510(ScriptThread* thread, uint32_t* outIndex)
	{
		Node* const cur = ScriptThread::CurrentScriptNode;
		if (!cur || !cur->m_Parameters || !outIndex)
			return;

		Node* const source = ParamNode(CacheScriptNode, 0x3BC);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xCF);
		uint32_t current = 0;
		if (source)
			source->GetScriptEntityPropertyValue(0x1F0, (uint8_t*)&current);

		const uint32_t truthListType = 334;
		const uint32_t intListType = 216;
		const int lastIndex = InventoryLastIndex(CommonScriptNode);

		auto trySlot = [&](const int slot, uint32_t& resolved) -> bool
		{
			if (CommonScriptNode)
				CommonScriptNode->_86B4B0(2);
			const uint32_t truthList = InventoryListWord(CommonScriptNode, 0);
			if (ListWordAt(truthList, truthListType, slot) == 0)
				return false;

			ScriptThread::CurrentScriptNode = cur;
			uint32_t pair[2] = { 0, (uint32_t)slot };
			Helper_68FF80(thread, pair);
			resolved = pair[0];
			if (thread->HasCallStackRef())
				return true;

			if (CommonScriptNode)
				CommonScriptNode->_86B4B0(2);
			if ((int)ListWordAt(InventoryListWord(CommonScriptNode, 0x08), intListType, (int)resolved) > 0)
				return true;
			if (CommonScriptNode)
				CommonScriptNode->_86B4B0(2);
			if ((int)ListWordAt(InventoryListWord(CommonScriptNode, 0x10), intListType, (int)resolved) > 0)
				return true;
			if (CommonScriptNode)
				CommonScriptNode->_86B4B0(2);
			if ((int)ListWordAt(InventoryListWord(CommonScriptNode, 0x14), intListType, (int)resolved) > 0)
				return true;
			return false;
		};

		for (int slot = (int)current + 1; slot <= lastIndex; ++slot)
		{
			uint32_t resolved = 0;
			if (trySlot(slot, resolved))
			{
				if (!thread->HasCallStackRef())
					*outIndex = resolved;
				return;
			}
		}

		for (int slot = 0; slot <= (int)current - 1; ++slot)
		{
			uint32_t resolved = 0;
			if (trySlot(slot, resolved))
			{
				if (!thread->HasCallStackRef())
					*outIndex = resolved;
				return;
			}
		}

		*outIndex = cur->m_Parameters[0xBC / sizeof(uint32_t)];
	}

	//  Purpose: native @0x692860 (objdump + REA). Purpose: reverse
	//  weapon scan, the mirror of Helper_692510: starting from
	//  Cache property 0x1F0, walk slots current-1 down to 0, then
	//  capacity-1 down to current+1, accepting the first occupied
	//  slot (Helper_68FF80-resolved) whose GlobalScriptsArray[216]
	//  ammo rows read > 0; otherwise fall back to the current
	//  node's params+0xBC word. Bails (leaving *out untouched) when
	//  a step leaves a saved callstack ref.
	static void Helper_692860(ScriptThread* thread, uint32_t* outIndex)
	{
		Node* const cur = ScriptThread::CurrentScriptNode;
		if (!cur || !cur->m_Parameters || !outIndex)
			return;

		Node* const source = ParamNode(CacheScriptNode, 0x3BC);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xCF);
		uint32_t current = 0;
		if (source)
			source->GetScriptEntityPropertyValue(0x1F0, (uint8_t*)&current);

		const uint32_t truthListType = 334;
		const uint32_t intListType = 216;
		const int lastIndex = InventoryLastIndex(CommonScriptNode);

		auto trySlot = [&](const int slot, uint32_t& resolved) -> bool
		{
			if (CommonScriptNode)
				CommonScriptNode->_86B4B0(2);
			const uint32_t truthList = InventoryListWord(CommonScriptNode, 0);
			if (ListWordAt(truthList, truthListType, slot) == 0)
				return false;

			ScriptThread::CurrentScriptNode = cur;
			uint32_t pair[2] = { 0, (uint32_t)slot };
			Helper_68FF80(thread, pair);
			resolved = pair[0];
			if (thread->HasCallStackRef())
				return true;

			if (CommonScriptNode)
				CommonScriptNode->_86B4B0(2);
			if ((int)ListWordAt(InventoryListWord(CommonScriptNode, 0x08), intListType, (int)resolved) > 0)
				return true;
			if (CommonScriptNode)
				CommonScriptNode->_86B4B0(2);
			if ((int)ListWordAt(InventoryListWord(CommonScriptNode, 0x10), intListType, (int)resolved) > 0)
				return true;
			if (CommonScriptNode)
				CommonScriptNode->_86B4B0(2);
			if ((int)ListWordAt(InventoryListWord(CommonScriptNode, 0x14), intListType, (int)resolved) > 0)
				return true;
			return false;
		};

		for (int slot = (int)current - 1; slot >= 0; --slot)
		{
			uint32_t resolved = 0;
			if (trySlot(slot, resolved))
			{
				if (!thread->HasCallStackRef())
					*outIndex = resolved;
				return;
			}
		}

		for (int slot = lastIndex; slot > (int)current; --slot)
		{
			uint32_t resolved = 0;
			if (trySlot(slot, resolved))
			{
				if (!thread->HasCallStackRef())
					*outIndex = resolved;
				return;
			}
		}

		*outIndex = cur->m_Parameters[0xBC / sizeof(uint32_t)];
	}

	//  Purpose: native @0x68F0D0 (objdump + REA). Purpose: bullet-row
	//  visibility/alpha refresh tail run by Local_691A10: when the
	//  Common+0x20 node's property 1 is < 0xB (or == 0xF) it resets
	//  the params+0x34 bullet row to alpha 1.0 (journal 0xA,
	//  property 0x28) over the property-0xA76 counted range,
	//  starting the walk at property 0xA77, clearing each entry's
	//  flag through Helper_62E110; entries from the 0xA77 start on
	//  get alpha 0.25. The params+0x38 row repeats this (journal
	//  0xB) only when Common+0x24's flags bit 0 is clear. Then,
	//  per the Cache+0x2B0 property-0x50 slot's list(truth)
	//  occupancy for the current weapon (property 1 of the
	//  Common inventory holder's +0x14 node): when the
	//  list(integer) ammo count there is < 1 and the slot is
	//  unoccupied it flags params+0x24/0x28/0x2C/0x30 on; when
	//  occupied it flags only 0x2C/0x30 on; otherwise it flags
	//  0x24/0x28 on, formats the ammo count ("%i", @0x9C27E4)
	//  into the params+0x24 text box, re-anchors 0x24/0x28 by the
	//  last bullet row entry (x - size.x - 5, then x + 1),
	//  copies the 0x24 text into 0x28, and flags 0x24/0x28 off.
	//  Any step leaving a saved callstack ref returns early.
	static void Helper_68F0D0(ScriptThread* thread, void*)
	{
		const ScriptExecutionContext callerContext;
		Node* const cur = ScriptThread::CurrentScriptNode;
		if (!cur || !cur->m_Parameters)
			return;
		uint32_t* const P = cur->m_Parameters;

		auto listNode = [&](const int listOff, const int idx) -> Node*
		{
			return (Node*)(uintptr_t)ListWordAt(P[listOff / sizeof(uint32_t)], 65, idx);
		};
		auto flagClear = [&](const int off) -> bool
		{
			int target = (int)P[off / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &target);
			return thread->HasCallStackRef();
		};
		auto flagSet = [&](const int off) -> bool
		{
			int target = (int)P[off / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			return thread->HasCallStackRef();
		};
		auto getPosOf = [](Node* n, Vector4f& v) { v = Vector4f(); if (n) n->GetPos(v); };
		auto getSizeOf = [](Node* n, Vector4f& v) { v = Vector4f(); if (n) ((Sprite*)n)->GetSpriteSize(v); };

		Node* const common20 = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x6C);
		Node* const commonPoint = common20 ? ParamNode(common20, 0x20) : nullptr;
		Node* const slot24 = ParamNode(common20, 0x24);

		uint32_t mode = 0;
		PollWord_869E80(commonPoint, 1, mode);
		bool active = (int)mode < 0xB;
		if (!active)
		{
			PollWord_869E80(commonPoint, 1, mode);
			active = mode == 0xF;
		}

		if (active)
		{
			uint32_t count = 0;
			PollWord_86A6A0(commonPoint, 0xA76, count);
			for (int i = 0; i < (int)count; ++i)
			{
				cur->_86B4B0(0xA);
				SetPropFloat(listNode(0x34, i), 0x28, 1.0f);
				cur->_86B4B0(0xA);
				int target = (int)(uintptr_t)listNode(0x34, i);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, &target);
				if (thread->HasCallStackRef())
					return;
			}

			uint32_t start = 0;
			PollWord_86A6A0(commonPoint, 0xA77, start);
			for (int i = (int)start; i < (int)count; ++i)
			{
				cur->_86B4B0(0xA);
				SetPropFloat(listNode(0x34, i), 0x28, 0.25f);
			}
		}

		const bool secondRow = !slot24 || !slot24->m_Flags.Disable;
		if (secondRow)
		{
			uint32_t count = 0;
			PollWord_86A6A0(commonPoint, 0xA76, count);
			for (int i = 0; i < (int)count; ++i)
			{
				cur->_86B4B0(0xB);
				SetPropFloat(listNode(0x38, i), 0x28, 1.0f);
				cur->_86B4B0(0xB);
				int target = (int)(uintptr_t)listNode(0x38, i);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, &target);
				if (thread->HasCallStackRef())
					return;
			}

			uint32_t start = 0;
			PollWord_86A6A0(commonPoint, 0xA77, start);
			for (int i = (int)start; i < (int)count; ++i)
			{
				cur->_86B4B0(0xB);
				SetPropFloat(listNode(0x38, i), 0x28, 0.25f);
			}
		}

		Node* const cache2B0 = ParamNode(CacheScriptNode, 0x2B0);
		const uint32_t truthList = cache2B0 && cache2B0->m_Parameters
			? cache2B0->m_Parameters[0x50 / sizeof(uint32_t)] : 0;

		Node* const holder14Node = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x6C);
		const uint32_t holderWord = holder14Node && holder14Node->m_Parameters
			? holder14Node->m_Parameters[0x14 / sizeof(uint32_t)] : 0;
		const uint32_t ammoList = holderWord
			? *(const uint32_t*)((const char*)(uintptr_t)holderWord + 0x08) : 0;

		uint32_t ammoIndex = 0;
		PollWord_869E80(commonPoint, 1, ammoIndex);
		const int ammoCount = (int)ListWordAt(ammoList, 216, (int)ammoIndex);
		const bool occupied = ListWordAt(truthList, 334, (int)ammoIndex) != 0;

		if (ammoCount < 1 && !occupied)
		{
			if (flagSet(0x24))
				return;
			if (flagSet(0x28))
				return;
			if (flagSet(0x2C))
				return;
			flagSet(0x30);
			return;
		}

		if (occupied)
		{
			if (flagSet(0x2C))
				return;
			if (flagSet(0x30))
				return;
			return;
		}

		if (flagSet(0x24))
			return;
		if (flagSet(0x28))
			return;

		Node* const box24 = (Node*)(uintptr_t)P[0x24 / sizeof(uint32_t)];
		Node* const box28 = (Node*)(uintptr_t)P[0x28 / sizeof(uint32_t)];

		if (box24)
		{
			char buffer[32];
			std::snprintf(buffer, sizeof(buffer), "%i", ammoCount);
			((TextBox*)box24)->SetText(buffer);
		}

		Vector4f anchorPos, rowPos, rowSize;
		getPosOf(box24, anchorPos);
		uint32_t bulletCount = 0;
		PollWord_86A6A0(commonPoint, 0xA76, bulletCount);
		Node* const lastRow = listNode(0x34, (int)bulletCount - 1);
		getPosOf(lastRow, rowPos);
		getSizeOf(lastRow, rowSize);
		if (box24)
			box24->SetPos(Vector4f(rowPos.x - rowSize.x - 5.0f, anchorPos.y, anchorPos.z, 0.0f));

		Vector4f pos28;
		getPosOf(box28, pos28);
		if (box28)
			box28->SetPos(Vector4f(pos28.x + 1.0f, pos28.y - 1.0f, pos28.z, 0.0f));

		if (box24 && box28)
		{
			const char* const boxText = ((TextBox*)box24)->GetText();
			if (boxText)
				((TextBox*)box28)->SetText(boxText);
		}

		if (flagClear(0x24))
			return;
		flagClear(0x28);
	}

	//  Purpose: native @0x691A10 local (objdump + REA). Purpose:
	//  ammo-bar visibility/refresh walker, run by methods
	//  0x22D/0x2BE (State_6954E0), 0x13D (State_695590), 0x461
	//  (State_695520) and Handler_6955B0 (method 0x4D6): clear the
	//  flags of every bullet-row entry (params+0x34/0x38 lists,
	//  journal 0xA/0xB before each entry) through Helper_62E140
	//  under Common. Then, unless Common+0x48's property word
	//  (+0x6C->+0x28) is 0x2B with params+0xD0 clear, resolve
	//  availability through Helper_68FDE0 (pair[1] = Common+0x20's
	//  property 1): when unavailable, flag params+0x1C/0x20 off
	//  (Helper_62E110), clear params+0xD0 (journal 0x25), read
	//  Common+0x20's flags word (+0x28: bit 0 and & 0xFFF), and
	//  unless bit 0 is set and property 0x10F2 != 7, flag
	//  0x24/0x28 on, re-anchor 0x2C/0x30 by the first bullet entry
	//  (x - size.x - 5, then +1 in x) and flag them off; when
	//  property 0x10F2 == 8, send the Cache+0x578 element (indexed
	//  by the AmmoList value at the property-1 poll) via script
	//  0xD0 to params+0x1C first, then (property 1 == 0x10) the
	//  same re-anchor with off flags, else on flags for 0x2C/0x30,
	//  and run Helper_68F0D0 when property 1 reads 0xF or after
	//  the mode-8 send. In the 0x2B/clear case it runs
	//  Local_68C670 and flags params+0x1C..0x30 on. Every flag
	//  step bails on a saved callstack ref.
	static void Local_691A10(ScriptThread* thread, void*)
	{
		const ScriptExecutionContext callerContext;
		Node* const cur = ScriptThread::CurrentScriptNode;
		if (!cur || !cur->m_Parameters)
			return;
		uint32_t* const P = cur->m_Parameters;

		//  Do not let the normal refresh hide the opening fallback's widgets
		//  while the weapon inventory is still uninitialised. Once a real
		//  inventory appears, resume the native flag logic.
		if (OpeningAmmoFallbackActive())
		{
			Node* const weaponCtrl = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x6C);
			if (!weaponCtrl || !weaponCtrl->m_Parameters ||
			    weaponCtrl->m_Parameters[0x14 / sizeof(uint32_t)] == 0)
				return;
			OpeningAmmoFallbackActive() = false;
		}

		auto flagEntry140 = [&](const int listOff, const int idx) -> bool
		{
			int target = (int)ListWordAt(P[listOff / sizeof(uint32_t)], 65, idx);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			return thread->HasCallStackRef();
		};
		auto flagPair140 = [&](const int off) -> bool
		{
			int target = (int)P[off / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			return thread->HasCallStackRef();
		};
		auto flagPair110 = [&](const int off) -> bool
		{
			int target = (int)P[off / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &target);
			return thread->HasCallStackRef();
		};

		const int bulletCount = P[0x34 / sizeof(uint32_t)]
			? EntityListCount(P[0x34 / sizeof(uint32_t)]) : 0;
		for (int i = 0; i < bulletCount; ++i)
		{
			cur->_86B4B0(0xA);
			if (flagEntry140(0x34, i))
				return;
			cur->_86B4B0(0xB);
			if (flagEntry140(0x38, i))
				return;
		}

		Node* const common48 = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48);
		Node* const common6c = ParamNode(common48, 0x6C);
		const uint32_t availWord = common6c && common6c->m_Parameters
			? common6c->m_Parameters[0x28 / sizeof(uint32_t)] : 0;

		if ((int)availWord != 0x2B || P[0xD0 / sizeof(uint32_t)] != 0)
		{
			Node* const common20 = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x6C);
			Node* const commonPoint = common20 ? ParamNode(common20, 0x20) : nullptr;

			uint32_t mode = 0;
			PollWord_869E80(commonPoint, 1, mode);
			uint32_t pair[2] = { 0, mode };
			ScriptThread::CurrentScriptNode = cur;
			Helper_68FDE0(thread, pair);

			if (pair[0] == 0)
			{
				if (flagPair110(0x1C))
					return;
				if (flagPair110(0x20))
					return;

				cur->_86B4B0(0x25);
				P[0xD0 / sizeof(uint32_t)] = 0;

				const uint32_t flagsWord = commonPoint && commonPoint->m_Parameters
					? commonPoint->m_Parameters[0x28 / sizeof(uint32_t)] : 0;
				const uint32_t flagBit = flagsWord & 1;

				bool runTail = false;
				if ((flagBit & 1) != 0)
				{
					if (flagPair140(0x24))
						return;
					if (flagPair140(0x28))
						return;
				}
				else
				{
					uint32_t propResult = flagsWord & 0xFFF;
					if (commonPoint)
						commonPoint->GetScriptEntityPropertyValue(0x10F2, (uint8_t*)&propResult);

					if ((int)propResult != 7)
					{
						uint32_t propResult2 = flagsWord & 0xFFF;
						if (commonPoint)
							commonPoint->GetScriptEntityPropertyValue(0x10F2, (uint8_t*)&propResult2);

						if ((int)propResult2 == 8)
						{
							Node* const cache578 = ParamNode(CacheScriptNode, 0x578);
							if (CacheScriptNode)
								CacheScriptNode->_86B4B0(0x13E);
							cur->_86B4B0(0x1C);

							uint32_t ammoIdx = 0;
							PollWord_869E80(commonPoint, 1, ammoIdx);
							const uint32_t ammoVal = ListWordAt(
								P[0xAC / sizeof(uint32_t)], 216, (int)ammoIdx);
							const uint32_t element = ListWordAt(
								cache578 && cache578->m_Parameters ? cache578->m_Parameters[0] : 0,
								65, (int)ammoVal);
							uint32_t elementWord = element;
							if (Node* const dest1c = ParamNode(cur, 0x1C))
								dest1c->TriggerGlobalScript(0xD0, &elementWord);
							if (thread->HasCallStackRef())
								return;

							if (flagPair140(0x24))
								return;
							if (flagPair140(0x28))
								return;

							uint32_t mode1 = 0;
							PollWord_869E80(commonPoint, 1, mode1);
							if ((int)mode1 == 0x10)
							{
								Vector4f pos2c, sizeRow, posRow;
								Node* const row0 = (Node*)(uintptr_t)ListWordAt(
									P[0x34 / sizeof(uint32_t)], 65, 0);
								Node* const node2c = (Node*)(uintptr_t)P[0x2C / sizeof(uint32_t)];
								Node* const node30 = (Node*)(uintptr_t)P[0x30 / sizeof(uint32_t)];
								if (node2c)
									node2c->GetPos(pos2c);
								if (row0)
									row0->GetPos(posRow);
								if (row0)
									((Sprite*)row0)->GetSpriteSize(sizeRow);
								if (node2c)
									node2c->SetPos(Vector4f(posRow.x - sizeRow.x - 5.0f, pos2c.y, pos2c.z, 0.0f));
								Vector4f pos30b, size30b;
								if (node30)
									node30->GetPos(pos30b);
								if (node2c)
									node2c->GetPos(size30b);
								if (node30)
									node30->SetPos(Vector4f(size30b.x + 1.0f, pos30b.y, pos30b.z, 0.0f));

								if (flagPair110(0x2C))
									return;
								if (flagPair110(0x30))
									return;
							}
							else
							{
								if (flagPair140(0x2C))
									return;
								if (flagPair140(0x30))
									return;
							}

							uint32_t modeF = 0;
							PollWord_869E80(commonPoint, 1, modeF);
							runTail = (int)modeF == 0xF;
						}
						else
						{
							Node* const cache578 = ParamNode(CacheScriptNode, 0x578);
							if (CacheScriptNode)
								CacheScriptNode->_86B4B0(0x13E);
							cur->_86B4B0(0x1C);

							uint32_t ammoIdx = 0;
							PollWord_869E80(commonPoint, 1, ammoIdx);
							const uint32_t ammoVal = ListWordAt(
								P[0xAC / sizeof(uint32_t)], 216, (int)ammoIdx);
							const uint32_t element = ListWordAt(
								cache578 && cache578->m_Parameters ? cache578->m_Parameters[0] : 0,
								65, (int)ammoVal);
							uint32_t elementWord = element;
							if (Node* const dest1c = ParamNode(cur, 0x1C))
								dest1c->TriggerGlobalScript(0xD0, &elementWord);

							runTail = !thread->HasCallStackRef();
						}
					}
					else
					{
						if (flagPair140(0x24))
							return;
						if (flagPair140(0x28))
							return;

						Vector4f pos2c, sizeRow, posRow;
						Node* const row0 = (Node*)(uintptr_t)ListWordAt(
							P[0x34 / sizeof(uint32_t)], 65, 0);
						Node* const node2c = (Node*)(uintptr_t)P[0x2C / sizeof(uint32_t)];
						Node* const node30 = (Node*)(uintptr_t)P[0x30 / sizeof(uint32_t)];
						if (node2c)
							node2c->GetPos(pos2c);
						if (row0)
							row0->GetPos(posRow);
						if (row0)
							((Sprite*)row0)->GetSpriteSize(sizeRow);
						if (node2c)
							node2c->SetPos(Vector4f(posRow.x - sizeRow.x - 5.0f, pos2c.y, pos2c.z, 0.0f));
						Vector4f pos30b, size30b;
						if (node30)
							node30->GetPos(pos30b);
						if (node2c)
							node2c->GetPos(size30b);
						if (node30)
							node30->SetPos(Vector4f(size30b.x + 1.0f, pos30b.y, pos30b.z, 0.0f));

						if (flagPair110(0x2C))
							return;
						if (flagPair110(0x30))
							return;

						Node* const cache578 = ParamNode(CacheScriptNode, 0x578);
						if (CacheScriptNode)
							CacheScriptNode->_86B4B0(0x13E);
						uint32_t firstElem = 0;
						if (cache578 && cache578->m_Parameters)
						{
							const uint32_t listWord = cache578->m_Parameters[0];
							firstElem = ListWordAt(listWord, 65, 0);
						}
						uint32_t elementWord = firstElem;
						if (Node* const dest1c = ParamNode(cur, 0x1C))
							dest1c->TriggerGlobalScript(0xD0, &elementWord);
						return;
					}
				}

				if (runTail)
				{
					ScriptThread::CurrentScriptNode = cur;
					Helper_68F0D0(thread, nullptr);
				}
				return;
			}
		}

		ScriptThread::CurrentScriptNode = cur;
		Local_68C670(thread, nullptr);
		if (thread->HasCallStackRef())
			return;

		if (flagPair140(0x1C))
			return;
		if (flagPair140(0x20))
			return;
		if (flagPair140(0x24))
			return;
		if (flagPair140(0x28))
			return;
		if (flagPair140(0x2C))
			return;
		flagPair140(0x30);
	}

	//  Purpose: native @0x629A10 pair advance (per-file copy of the
	//  database_player_status helper): pair[0] = pair[1], or its
	//  next sibling when pair[1] is named "NodeCursor"; null
	//  input yields 0.
	static void Helper_629A10(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const input = (Node*)(uintptr_t)pair[1];
		if (!input)
		{
			pair[0] = 0;
			return;
		}
		const char* const name = input->GetName();
		if (name && std::strcmp(name, "NodeCursor") == 0)
			pair[0] = (uint32_t)(uintptr_t)input->m_NextSibling;
		else
			pair[0] = pair[1];
	}

	//  Purpose: native @0x695640 local (objdump + REA). Purpose:
	//  weapon-select text refresh, run by State_695CC0/State_695D40
	//  (methods 0x4D4/0x4D5): the branch mirror is selected by
	//  params+0xC0. Forward (clear): Helper_692510 scan -> its
	//  Helper_68FC60 availability -> 0xD0 send to params+0x40,
	//  then Helper_692860 scan, the text-slot block (property
	//  0x55 of the Cache params+0x3BC row into params+0x50's slot,
	//  then its +0xD8 word masked ((w << 5) >> 21)), a
	//  Helper_68FC60 for params+0xBC -> 0xD0 send to +0x3C, and a
	//  Helper_68FC60 for the second scan -> 0xD0 send to +0x44.
	//  Reverse (set): Helper_692860 scan -> 0x40 send, then
	//  Helper_692510 scan, the same slot block, the +0xBC send
	//  to +0x3C and the second-scan send to +0x44. Sends pick
	//  the Cache+0x56C (journal 0x13B, indexed by the slot),
	//  +0x574 (0x13D, indexed by the Common tag word when the
	//  slot is 0xE) or +0x570 (0x13C) element by availability.
	//  Every step bails on a saved callstack ref.
	static void Local_695640(ScriptThread* thread, void*)
	{
		Node* const cur = ScriptThread::CurrentScriptNode;
		if (!cur || !cur->m_Parameters)
			return;
		uint32_t* const P = cur->m_Parameters;

		const uint32_t initialTag = InventoryListWord(CommonScriptNode, 0x74);

		auto listElem65 = [&](const int cacheOff, const int idx) -> uint32_t
		{
			Node* const holder = ParamNode(CacheScriptNode, cacheOff);
			const uint32_t listWord = holder && holder->m_Parameters ? holder->m_Parameters[0] : 0;
			return ListWordAt(listWord, 65, idx);
		};
		auto availabilityFor = [&](const uint32_t index) -> uint32_t
		{
			uint32_t pair[2] = { index, 0 };
			ScriptThread::CurrentScriptNode = cur;
			Helper_68FC60(thread, pair);
			return pair[0];
		};
		auto sendElement = [&](const uint32_t avail, const uint32_t index, const int destOff) -> void
		{
			uint32_t element = 0;
			if (avail == 0)
			{
				if (index != 0xE)
				{
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0x13B);
					element = listElem65(0x56C, (int)index);
				}
				else
				{
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0x13D);
					element = listElem65(0x574, (int)initialTag);
				}
			}
			else
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0x13C);
				element = listElem65(0x570, (int)index);
			}
			uint32_t elementWord = element;
			if (Node* const dest = (Node*)(uintptr_t)P[destOff / sizeof(uint32_t)])
				dest->TriggerGlobalScript(0xD0, &elementWord);
		};
		auto scanResolve = [&](const bool forward, uint32_t& resolved) -> bool
		{
			ScriptThread::CurrentScriptNode = cur;
			if (forward)
				Helper_692510(thread, &resolved);
			else
				Helper_692860(thread, &resolved);
			return !thread->HasCallStackRef();
		};
		auto slotBlock = [&]() -> void
		{
			Node* const source = ParamNode(CacheScriptNode, 0x3BC);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xCF);
			uint32_t slotWord = 0;
			if (source)
				source->GetScriptEntityPropertyValue(0x55, (uint8_t*)&slotWord);
			Node* const descr = (Node*)(uintptr_t)P[0x50 / sizeof(uint32_t)];
			if (descr)
				((TextBox*)descr)->SetTextSlotIndex((int)slotWord);
			const uint32_t slotRaw = descr ? *(const uint32_t*)((const char*)descr + 0xD8) : 0;
			if (descr)
				((TextBox*)descr)->SetTextSlotIndex((int)(((int32_t)(slotRaw << 5)) >> 21));
		};

		const bool forward = P[0xC0 / sizeof(uint32_t)] == 0;

		//  First scan (forward Helper_692510 / reverse Helper_692860) -> +0x40.
		uint32_t firstScan = 0;
		if (!scanResolve(forward, firstScan))
			return;
		sendElement(availabilityFor(firstScan), firstScan, 0x40);
		if (thread->HasCallStackRef())
			return;

		//  Second scan (opposite direction); its result is held
		//  for the final +0x44 send. Then the slot block.
		uint32_t secondScan = 0;
		if (!scanResolve(!forward, secondScan))
			return;

		slotBlock();

		//  params+0xBC send to +0x3C.
		sendElement(availabilityFor(P[0xBC / sizeof(uint32_t)]), P[0xBC / sizeof(uint32_t)], 0x3C);
		if (thread->HasCallStackRef())
			return;

		//  Second-scan send to +0x44.
		sendElement(availabilityFor(secondScan), secondScan, 0x44);
	}

	//  Native 0x68C670 (objdump + REA). Purpose: refresh walker invoked
	//  with a null second argument by State_68D1C0 / State_695520.
	//  Clears the flag bit 0 of the six cached nodes at params
	//  0x3C/0x40/0x44/0x48/0x50/0x54 through Helper_62E140 (with
	//  CurrentScriptNode swapped to CommonScriptNode, not restored),
	//  bailing after any step that leaves a saved callstack ref;
	//  then sets property 0x28 to 0.0f on params 0x3C/0x40/0x44/
	//  0x50/0x54 (0x48 is skipped by the native).
	static void Local_68C670(ScriptThread* thread, void*)
	{
		const ScriptExecutionContext callerContext;
		Node* const holder = ScriptThread::CurrentScriptNode;
		if (!holder || !holder->m_Parameters)
			return;

		static const int flagOffsets[6] = { 0x3C, 0x40, 0x44, 0x48, 0x50, 0x54 };
		for (int i = 0; i < 6; ++i)
		{
			int target = (int)(uintptr_t)ParamNode(holder, flagOffsets[i]);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (thread->HasCallStackRef())
				return;
		}

		static const int setterOffsets[5] = { 0x3C, 0x40, 0x44, 0x50, 0x54 };
		for (int i = 0; i < 5; ++i)
			SetPropFloat(ParamNode(holder, setterOffsets[i]), 0x28, 0.0f);
	}

	//  Native 0x690020 (objdump + REA). Purpose: ammo-bar widget
	//  relayout. Sizes/positions the ammo, weapon and text widgets
	//  (params 0x1C..0x54) relative to each other and to the cached HUD
	//  screen params, then walks the bullet-row entity lists at params
	//  0x34/0x38 (GlobalScriptsArray[65] element stride) placing each row
	//  entry, and finally re-anchors the weapon-description widgets.
	//  Every call receiver resolved from the assembly.
	static void Local_690020(ScriptThread* thread, void*)
	{
		const ScriptExecutionContext callerContext;
		(void)thread;
		Node* const cur = ScriptThread::CurrentScriptNode;
		if (!cur || !cur->m_Parameters)
			return;
		uint32_t* const P = cur->m_Parameters;
		uint32_t* const C = CacheScriptNode ? CacheScriptNode->m_Parameters : nullptr;
		const uint32_t stride65 = GlobalScriptsArray[65]
			? *(const uint32_t*)((char*)GlobalScriptsArray[65] + 0x24) : 0;

		auto N = [P](const int off) { return (Node*)(uintptr_t)P[off / 4]; };
		auto PF = [P](const int off) -> float& { return *(float*)&P[off / 4]; };
		auto CF = [C](const int off) { return C ? *(float*)&C[off / 4] : 0.0f; };
		auto ListSize = [](const uint32_t list) { return EntityListCount(list); };
		auto ListElem = [](const uint32_t list, const uint32_t, const int idx) -> uint32_t
		{
			return ListWordAt(list, 65, idx);
		};
		auto LN = [&](const int listOff, const int idx) { return (Node*)(uintptr_t)ListElem(P[listOff / 4], stride65, idx); };
		auto getPos = [](Node* n, Vector4f& v) { v = Vector4f(); if (n) n->GetPos(v); };
		auto setPos = [](Node* n, const Vector4f& v) { if (n) n->SetPos(v); };
		auto getSize = [](Node* n, Vector4f& v) { v = Vector4f(); if (n) ((Sprite*)n)->GetSpriteSize(v); };
		auto getPosG = [](Node* n, float& x, float& y, float& z, float& w) { Vector4f v; if (n) n->GetPos(v); x = v.x; y = v.y; z = v.z; w = v.a; };
		auto getSizeG = [](Node* n, float& x, float& y, float& z, float& w) { Vector4f v; if (n) ((Sprite*)n)->GetSpriteSize(v); x = v.x; y = v.y; z = v.z; w = v.a; };

		float local_1cc = 0, local_1c8 = 0, local_1c4 = 0, local_1c0 = 0;
		float local_1bc = 0, local_1b8 = 0, local_1b4 = 0, local_1b0 = 0;
		float local_1ac = 0, local_1a8 = 0, local_1a4 = 0, local_1a0 = 0;
		float local_19c = 0, local_198 = 0, local_194 = 0, local_190 = 0;
		float local_18c = 0, local_188 = 0, local_184 = 0, local_180 = 0;
		float local_17c = 0, local_178 = 0, local_174 = 0, local_170 = 0;
		float local_16c = 0, local_168 = 0, local_164 = 0, local_160 = 0;
		float local_15c = 0, local_158 = 0, local_154 = 0, local_150 = 0;
		float local_14c = 0, local_148 = 0, local_144 = 0, local_140 = 0;
		float local_13c = 0, local_138 = 0, local_134 = 0, local_130 = 0;
		float local_12c = 0, local_128 = 0, local_124 = 0, local_120 = 0;
		float local_11c = 0, local_118 = 0, local_114 = 0, local_110 = 0;
		float local_10c = 0, local_108 = 0, local_104 = 0, local_100 = 0;
		float local_fc = 0, local_f8 = 0, local_f4 = 0, local_f0 = 0;
		float local_ec = 0, local_e8 = 0, local_e4 = 0, local_e0 = 0;
		float local_dc = 0, local_d8 = 0, local_d4 = 0, local_d0 = 0;
		float local_cc = 0, local_c8 = 0, local_c4 = 0, local_c0 = 0;
		float local_bc = 0, local_b8 = 0, local_b4 = 0, local_b0 = 0;
		float local_ac = 0, local_a8 = 0, local_a4 = 0, local_a0 = 0;
		float local_9c = 0, local_98 = 0, local_94 = 0, local_90 = 0;
		float local_8c = 0, local_88 = 0, local_84 = 0, local_80 = 0;
		float local_7c = 0, local_78 = 0, local_74 = 0;
		Vector4f local_70, local_60, local_50, local_40, local_30, local_20, local_10;

		local_13c = CF(0x80);
		local_138 = CF(0x94);
		getSizeG(N(0x1C), local_190, local_18c, local_188, local_184);
		local_180 = local_190;
		local_17c = local_18c;
		local_178 = local_188;
		local_1cc = (local_13c - local_138) - local_180;
		local_174 = 0;
		local_1c8 = CF(0x98);
		local_1c4 = 0.0f;
		local_1c0 = 0;
		setPos(N(0x1C), Vector4f(local_1cc, local_1c8, local_1c4, local_1c0));

		getPosG(N(0x1C), local_190, local_18c, local_188, local_184);
		local_19c = local_190;
		local_198 = local_18c;
		local_194 = local_188;
		getSizeG(N(0x20), local_190, local_18c, local_188, local_184);
		local_160 = local_190;
		local_15c = local_18c;
		local_158 = local_188;
		getSizeG(N(0x1C), local_190, local_18c, local_188, local_184);
		local_148 = local_190;
		local_144 = local_18c;
		local_140 = local_188;
		getPosG(N(0x1C), local_190, local_18c, local_188, local_184);
		local_154 = local_190;
		local_150 = local_18c;
		local_14c = local_188;
		getSizeG(N(0x20), local_190, local_18c, local_188, local_184);
		local_180 = local_190;
		local_17c = local_18c;
		local_178 = local_188;
		getSizeG(N(0x1C), local_190, local_18c, local_188, local_184);
		local_124 = local_190;
		local_120 = local_18c;
		local_11c = local_188;
		local_114 = local_154;
		local_110 = local_150;
		local_10c = local_14c;
		local_108 = 0;
		local_134 = local_180;
		local_130 = local_17c;
		local_12c = local_178;
		local_128 = 0;
		local_118 = 0;
		local_170 = local_19c;
		local_16c = local_198;
		local_168 = local_194;
		local_164 = 0;
		local_1bc = local_148;
		local_1b8 = local_144;
		local_1b4 = local_140;
		local_1ac = local_148;
		local_1cc = local_19c - (local_160 * 0.5f - local_148 * 0.5f);
		local_1a8 = local_144;
		local_1b0 = 0;
		local_1a4 = local_140;
		local_1c8 = local_150 - (local_17c * 0.5f - local_120 * 0.5f);
		local_1a0 = 0;
		local_1c4 = 0.0f;
		local_1c0 = 0;
		setPos(N(0x20), Vector4f(local_1cc, local_1c8, local_1c4, local_1c0));

		local_13c = CF(0x80);
		local_138 = CF(0x94);
		getSizeG(N(0x3C), local_190, local_18c, local_188, local_184);
		local_19c = local_190;
		local_198 = local_18c;
		local_194 = local_188;
		local_f4 = CF(0x98);
		getSizeG(N(0x1C), local_190, local_18c, local_188, local_184);
		local_1ac = local_190;
		local_1a8 = local_18c;
		local_1a4 = local_188;
		local_1bc = local_19c;
		local_1b8 = local_198;
		local_1b4 = local_194;
		local_1cc = (local_13c - local_138) - local_19c;
		local_1c8 = local_1a8 + local_f4 + 45.0f;
		local_1b0 = 0;
		local_1a0 = 0;
		local_1c4 = 0.0f;
		local_1c0 = 0;
		setPos(N(0x3C), Vector4f(local_1cc, local_1c8, local_1c4, local_1c0));

		getPosG(N(0x3C), local_190, local_18c, local_188, local_184);
		local_1bc = local_190;
		local_1b8 = local_18c;
		local_1b4 = local_188;
		cur->_86B4B0(0x13);
		PF(0x58) = local_1bc;
		PF(0x5C) = local_1b8;
		PF(0x60) = local_1b4;

		local_13c = CF(0x80);
		local_138 = CF(0x94);
		getSizeG(N(0x40), local_190, local_18c, local_188, local_184);
		local_19c = local_190;
		local_198 = local_18c;
		local_194 = local_188;
		getPosG(N(0x3C), local_190, local_18c, local_188, local_184);
		local_160 = local_190;
		local_15c = local_18c;
		local_158 = local_188;
		getSizeG(N(0x3C), local_190, local_18c, local_188, local_184);
		local_1ac = local_190;
		local_1a8 = local_18c;
		local_1a4 = local_188;
		local_170 = local_160;
		local_16c = local_15c;
		local_168 = local_158;
		local_164 = 0;
		local_1cc = (local_13c - local_138) - local_19c;
		local_1c8 = (local_1a8 + local_15c) - 24.0f;
		local_1a0 = 0;
		local_1c4 = 0.0f;
		local_1c0 = 0;
		setPos(N(0x40), Vector4f(local_1cc, local_1c8, local_1c4, local_1c0));

		getPosG(N(0x40), local_190, local_18c, local_188, local_184);
		local_1bc = local_190;
		local_1b8 = local_18c;
		local_1b4 = local_188;
		cur->_86B4B0(0x14);
		PF(0x64) = local_1bc;
		PF(0x68) = local_1b8;
		PF(0x6C) = local_1b4;

		local_13c = CF(0x80);
		local_138 = CF(0x94);
		getSizeG(N(0x44), local_190, local_18c, local_188, local_184);
		local_19c = local_190;
		local_198 = local_18c;
		local_194 = local_188;
		getPosG(N(0x40), local_190, local_18c, local_188, local_184);
		local_160 = local_190;
		local_15c = local_18c;
		local_158 = local_188;
		getSizeG(N(0x40), local_190, local_18c, local_188, local_184);
		local_1ac = local_190;
		local_1a8 = local_18c;
		local_1a4 = local_188;
		local_170 = local_160;
		local_16c = local_15c;
		local_168 = local_158;
		local_164 = 0;
		local_1a0 = 0;
		local_1cc = (local_13c - local_138) - local_19c;
		local_1c8 = (local_1a8 + local_15c) - 24.0f;
		local_1c4 = 0.0f;
		local_1c0 = 0;
		setPos(N(0x44), Vector4f(local_1cc, local_1c8, local_1c4, local_1c0));

		getPosG(N(0x44), local_190, local_18c, local_188, local_184);
		local_1bc = local_190;
		local_1b8 = local_18c;
		local_1b4 = local_188;
		cur->_86B4B0(0x15);
		PF(0x70) = local_1bc;
		PF(0x74) = local_1b8;
		PF(0x78) = local_1b4;

		getPosG(N(0x44), local_190, local_18c, local_188, local_184);
		local_19c = local_190;
		local_198 = local_18c;
		local_194 = local_188;
		getSizeG(N(0x48), local_190, local_18c, local_188, local_184);
		local_148 = local_190;
		local_144 = local_18c;
		local_140 = local_188;
		getSizeG(N(0x44), local_190, local_18c, local_188, local_184);
		local_154 = local_190;
		local_150 = local_18c;
		local_14c = local_188;
		getSizeG(N(0x48), local_190, local_18c, local_188, local_184);
		local_180 = local_190;
		local_17c = local_18c;
		local_178 = local_188;
		getSizeG(N(0x44), local_190, local_18c, local_188, local_184);
		local_134 = local_190;
		local_130 = local_18c;
		local_12c = local_188;
		local_16c = local_17c;
		local_170 = local_180;
		local_168 = local_178;
		local_164 = 0;
		local_128 = 0;
		local_180 = local_19c;
		local_17c = local_198;
		local_178 = local_194;
		local_174 = 0;
		local_1cc = local_19c - (local_148 - local_154) * 0.5f;
		local_1c8 = local_198 - (local_17c - local_130) * 0.5f;
		local_1c4 = local_194 - 1.0f;
		local_1a0 = 0;
		local_1c0 = 0;
		local_1ac = local_1cc;
		local_1a8 = local_1c8;
		local_1a4 = local_1c4;
		setPos(N(0x48), Vector4f(local_1cc, local_1c8, local_1c4, local_1c0));

		getPosG(N(0x48), local_190, local_18c, local_188, local_184);
		local_19c = local_190;
		local_198 = local_18c;
		local_194 = local_188;
		getSizeG(N(0x50), local_190, local_18c, local_188, local_184);
		local_160 = local_190;
		local_15c = local_18c;
		local_158 = local_188;
		getPosG(N(0x50), local_190, local_18c, local_188, local_184);
		local_148 = local_190;
		local_144 = local_18c;
		local_140 = local_188;
		getSizeG(N(0x50), local_190, local_18c, local_188, local_184);
		local_154 = local_190;
		local_150 = local_18c;
		local_14c = local_188;
		getSizeG(N(0x48), local_190, local_18c, local_188, local_184);
		local_124 = local_190;
		local_120 = local_18c;
		local_11c = local_188;
		local_134 = local_148;
		local_130 = local_144;
		local_12c = local_140;
		local_128 = 0;
		local_170 = local_154;
		local_16c = local_150;
		local_168 = local_14c;
		local_164 = 0;
		local_118 = 0;
		local_1ac = local_160;
		local_1cc = local_19c - local_160;
		local_1a8 = local_15c;
		local_1a4 = local_158;
		local_1a0 = 0;
		local_1c8 = (local_150 * 0.5f + local_144) - local_120 * 0.5f;
		local_1c4 = 0.0f;
		local_1c0 = 0;
		setPos(N(0x50), Vector4f(local_1cc, local_1c8, local_1c4, local_1c0));

		getPosG(N(0x50), local_190, local_18c, local_188, local_184);
		local_180 = local_190;
		local_17c = local_18c;
		local_1c4 = local_188;
		local_1cc = local_180 + 1.0f;
		local_1c8 = local_17c + 1.0f;
		local_174 = 0;
		local_1a0 = 0;
		local_1c0 = 0;
		local_1ac = local_1cc;
		local_1a8 = local_1c8;
		local_1a4 = local_1c4;
		local_178 = local_1c4;
		setPos(N(0x54), Vector4f(local_1cc, local_1c8, local_1c4, local_1c0));

		int iVar5 = 0;
		cur->_86B4B0(10);
		int listEnd = stride65 ? ListSize(P[0x34]) / (int)stride65 - 1 : -1;
		if (listEnd >= 0)
		{
			local_174 = 0;
			local_e4 = 0;
			local_f8 = 0;
			local_108 = 0;
			local_118 = 0;
			local_128 = 0;
			do
			{
				cur->_86B4B0(10);
				getPos(N(0x1C), local_60);
				local_19c = local_60.x;
				local_198 = local_60.y;
				local_194 = local_60.z;
				cur->_86B4B0(10);
				getSize(LN(0x34, iVar5), local_10);
				local_160 = local_10.x;
				local_15c = local_10.y;
				local_158 = local_10.z;
				getPos(N(0x1C), local_40);
				local_148 = local_40.x;
				local_144 = local_40.y;
				local_140 = local_40.z;
				getSize(N(0x1C), local_20);
				local_154 = local_20.x;
				local_150 = local_20.y;
				local_14c = local_20.z;
				cur->_86B4B0(10);
				getSize(LN(0x34, iVar5), local_50);
				local_f0 = local_50.x;
				local_ec = local_50.y;
				local_e8 = local_50.z;
				local_c0 = local_148;
				local_bc = local_144;
				local_b8 = local_140;
				local_104 = local_19c;
				local_100 = local_198;
				local_180 = local_154;
				local_b0 = local_154;
				local_fc = local_194;
				local_a4 = local_174;
				local_114 = local_160;
				local_b4 = 0;
				local_110 = local_15c;
				local_17c = local_150;
				local_10c = local_158;
				local_178 = local_14c;
				local_a8 = local_14c;
				local_7c = local_198;
				local_ac = local_150;
				local_e0 = local_160;
				local_80 = local_19c;
				local_cc = (local_150 + local_144) - local_ec;
				local_d0 = (local_19c - (local_160 - 2.0f) * (float)(iVar5 + 1)) - 5.0f;
				local_84 = local_e4;
				local_74 = local_f8;
				local_78 = local_194;
				local_d8 = local_158;
				local_c8 = 0;
				local_c4 = 0;
				local_d4 = local_108;
				local_dc = local_15c;
				local_90 = local_f0;
				local_8c = local_ec;
				local_88 = local_e8;
				setPos(LN(0x34, iVar5), Vector4f(local_d0, local_cc, local_c8, local_c4));
				cur->_86B4B0(0xB);
				cur->_86B4B0(10);
				getPos(LN(0x34, iVar5), local_30);
				local_19c = local_30.x;
				local_198 = local_30.y;
				local_194 = local_30.z;
				cur->_86B4B0(0xB);
				getSize(LN(0x34, iVar5), local_70);
				local_124 = local_70.x;
				local_120 = local_70.y;
				local_11c = local_70.z;
				local_134 = local_19c;
				local_130 = local_198;
				local_12c = local_194;
				local_170 = local_19c;
				local_94 = local_118;
				local_16c = local_198;
				local_1ac = local_19c;
				local_1c8 = local_198 - (local_120 + 1.0f);
				local_168 = local_194;
				local_164 = local_128;
				local_1a4 = local_194;
				local_1a0 = local_128;
				local_1cc = local_19c;
				local_1c4 = local_194;
				local_1c0 = local_128;
				local_190 = local_19c;
				local_188 = local_194;
				local_184 = 0;
				local_1a8 = local_1c8;
				local_18c = local_1c8;
				local_a0 = local_124;
				local_9c = local_120;
				local_98 = local_11c;
				setPos(LN(0x38, iVar5), Vector4f(local_190, local_18c, local_188, local_184));
				cur->_86B4B0(10);
				++iVar5;
			} while (iVar5 <= listEnd);
		}

		getPos(N(0x24), local_70);
		local_19c = local_70.x;
		local_194 = local_70.z;
		cur->_86B4B0(10);
		getPos(N(0x3C), local_70);
		local_1a8 = local_70.y;
		local_1ac = local_70.x;
		local_1a4 = local_70.z;
		local_1b8 = local_1a8 + 1.0f;
		local_1a0 = 0;
		local_1bc = local_19c;
		local_190 = local_19c;
		local_1b4 = local_194;
		local_188 = local_194;
		local_184 = 0;
		local_198 = local_1b8;
		local_18c = local_1b8;
		setPos(N(0x24), Vector4f(local_190, local_18c, local_188, local_184));

		getPos(N(0x24), local_70);
		local_170 = local_70.x;
		local_16c = local_70.y;
		local_1c4 = local_70.z;
		local_1cc = local_170 + 1.0f;
		local_1c8 = local_16c + 1.0f;
		local_164 = 0;
		local_1a0 = 0;
		local_1c0 = 0;
		local_184 = 0;
		local_1ac = local_1cc;
		local_1a8 = local_1c8;
		local_1a4 = local_1c4;
		local_190 = local_1cc;
		local_18c = local_1c8;
		local_188 = local_1c4;
		local_168 = local_1c4;
		setPos(N(0x28), Vector4f(local_190, local_18c, local_188, local_184));
	}

	//  Purpose: float-vector base of the current script frame's local
	//  slots (native [thread+8]->data + CurrentLocalOffset*4).
	static float* LocalVector(ScriptThread* thread)
	{
		return (float*)&thread->CurrentLocalSlot(0);
	}

	//  Purpose: direct script send (@869E60 thunk, per-file copy of the
	//  database_mission_specific helper): forwards to the target node's
	//  script _48A7E0(node, scriptId, args).
	static void SendScript_869E60(Node* node, const int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one script-entity property word (@86A6A0):
	//  Node::GetScriptEntityPropertyValue(id, &out). Out is zeroed
	//  first (database_mission_specific PollWord_86A6A0 precedent).
	static void PollWord_86A6A0(Node* node, const int propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyIndex, (uint8_t*)&out);
	}

	//  Purpose: per-file copy of the @62E110 counterpart of
	//  Local_68C670 (native @0x68C540). Clears the flag through
	//  Helper_62E110 on params 0x3C/0x40/0x44/0x48 and, when the Cache
	//  0x254 chain's [0x38]->[0x18]->+4 word is set, on 0x50/0x54,
	//  stopping as soon as a step leaves a saved callstack ref.
	static void Local_68C540(ScriptThread* thread, void*)
	{
		Node* const holder = ScriptThread::CurrentScriptNode;
		if (!holder || !holder->m_Parameters)
			return;

		static const int flagOffsets[6] = { 0x3C, 0x40, 0x44, 0x48, 0x50, 0x54 };
		for (int i = 0; i < 6; ++i)
		{
			if (i == 4)
			{
				Node* const chain = CacheScriptNode
					? (Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x254) : nullptr;
				Node* const inner = chain ? (Node*)(uintptr_t)ParamWord(chain, 0x18) : nullptr;
				Node* const target = inner ? (Node*)(uintptr_t)ParamWord(inner, 0x38) : nullptr;
				if (!target || ParamWord(target, 0x18 + 4) == 0)
					return;
			}

			int target = (int)ParamWord(holder, flagOffsets[i]);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &target);
			if (thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: native @0x692B90 local (objdump + REA). Purpose:
	//  one-time ammo-bar widget resolution + first layout, run by
	//  State_695490 on method 0x11F/0x13A: FindNode_Impl resolves
	//  the fourteen named widgets (Ammo Sprite/BG, Ammo TB/BG,
	//  Ammo Unlimited TB/BG, Top/Middle/Bottom Weapon Sprite,
	//  Focus Background Sprite, TempSprite, Weapon Descr TB/BG
	//  into params+0x1C..0x54, journals 4,5,6,7,8,9,0xC..0x12),
	//  then resolves "TextSlots" under GetScene and a
	//  "HUD_TextSlot" template under it, TriggerScript(0x48, 0xD3)
	//  on params+0x50/0x54 with the template, sizes the widgets
	//  (32x32, 50x50, 96x48, 128x64, 170x110, 200x100), anchors them
	//  to the Cache 0x80/0x94/0x98 screen params (top-right minus
	//  own width; +45/+48 offsets; -24 steps), zeroes their alpha
	//  property 0x28, snapshots positions into params+0x58..0x9C
	//  (journals 0x13,0x14,0x15 and 0x16..0x18), styles the
	//  description boxes (text scale 0.66, cleared text, copied
	//  text scale/colour/alignment from BG to FG), seeds the
	//  fade params 0xA0/0xA4/0xA8 = 0.25/1.0/0.25 (journals
	//  0x19,0x1A,0x1B), builds the ammo table via Helper_68C800,
	//  seeds 0xB0/0xB4/0xB8 = 2.0/0.5/0.25 (journals 0x1D,0x1E,0x1F)
	//  and params+0xC4 = 1 (journal 0x22), then fills the bullet
	//  rows: clear params+0x34 (op 3), walk "Bullet Row"
	//  siblings via Helper_629A10 pushing each (op 9) and placing
	//  8x16 bullets (journal 0xA, alpha 1.0); reset params+0x38
	//  the same way (journal 0xB) and walk "Sec Bullet Row"
	//  siblings, each cloned 64x16 at 0.66 text scale with the
	//  Common+0x1C8 colour, alignment 1 and the description
	//  styling; finally style the last bullet as the description
	//  template (TriggerScript 0x48/0xD3 with Cache+0x2DC, text
	//  slot index 0xF4, copied size/scale/colour/alignment/pos),
	//  journal 0x25, clear params+0xD0 and write 1 to *outValue.
	//  Every FindNode/layout step bails on a saved callstack ref.
	static void Local_692B90(ScriptThread* thread, uint32_t* outValue)
	{
		const ScriptExecutionContext callerContext;
		Node* const cur = ScriptThread::CurrentScriptNode;
		if (!cur || !cur->m_Parameters)
			return;
		uint32_t* const P = cur->m_Parameters;

		auto bail = [&]() { return thread->HasCallStackRef(); };
		auto findStore = [&](Node* from, const char* name, const int journal, const int off) -> bool
		{
			int buf[2] = { 0, (int)(uintptr_t)name };
			if (from)
				from->FindNode_Impl(buf);
			cur->_86B4B0((uint32_t)journal);
			P[off / sizeof(uint32_t)] = (uint32_t)buf[0];
			return buf[0] != 0;
		};
		auto getPosOf = [](Node* n, Vector4f& v) { v = Vector4f(); if (n) n->GetPos(v); };
		auto getSizeOf = [](Node* n, Vector4f& v) { v = Vector4f(); if (n) ((Sprite*)n)->GetSpriteSize(v); };
		auto setPosOf = [](Node* n, const Vector4f& v) { if (n) n->SetPos(v); };
		auto setSizeOf = [](Node* n, const Vector4f& v) { if (n) ((Sprite*)n)->SetSpriteSize(v); };
		auto nodeAt = [&](const int off) -> Node* { return (Node*)(uintptr_t)P[off / sizeof(uint32_t)]; };
		auto pf = [&](const int off) -> float& { return *(float*)&P[off / sizeof(uint32_t)]; };
		auto cacheFloat = [&](const int off) -> float
		{
			return CacheScriptNode && CacheScriptNode->m_Parameters
				? *(const float*)&CacheScriptNode->m_Parameters[off / sizeof(uint32_t)] : 0.0f;
		};

		if (!findStore(cur, "Ammo Sprite", 4, 0x1C) || bail())
			return;
		if (!findStore(cur, "Ammo Sprite BG", 5, 0x20) || bail())
			return;
		if (!findStore(cur, "Ammo TB", 6, 0x24) || bail())
			return;
		if (!findStore(cur, "Ammo TB BG", 7, 0x28) || bail())
			return;
		if (!findStore(cur, "Ammo Unlimited TB", 8, 0x2C) || bail())
			return;
		if (!findStore(cur, "Ammo Unlimited TB BG", 9, 0x30) || bail())
			return;
		if (!findStore(cur, "Top Weapon Sprite", 0xC, 0x3C) || bail())
			return;
		if (!findStore(cur, "Middle Weapon Sprite", 0xD, 0x40) || bail())
			return;
		if (!findStore(cur, "Bottom Weapon Sprite", 0xE, 0x44) || bail())
			return;
		if (!findStore(cur, "Focus Background Sprite", 0xF, 0x48) || bail())
			return;
		if (!findStore(cur, "TempSprite", 0x10, 0x4C) || bail())
			return;
		if (!findStore(cur, "Weapon Descr TB", 0x11, 0x50) || bail())
			return;
		if (!findStore(cur, "Weapon Descr TB BG", 0x12, 0x54) || bail())
			return;

		Node* textSlots = nullptr;
		{
			Node* const scene = cur->GetScene();
			int buf[2] = { 0, (int)(uintptr_t)"TextSlots" };
			if (scene)
				scene->FindNode_Impl(buf);
			textSlots = (Node*)(uintptr_t)buf[0];
		}
		if (bail())
			return;

		Node* textSlotTemplate = nullptr;
		{
			int buf[2] = { 0, (int)(uintptr_t)"HUD_TextSlot" };
			if (textSlots)
				textSlots->FindNode_Impl(buf);
			textSlotTemplate = (Node*)(uintptr_t)buf[0];
		}
		if (bail())
			return;

		{
			Node* const descr = nodeAt(0x50);
			if (descr)
				descr->TriggerScript(0x48, 0xD3, (const uint8_t*)&textSlotTemplate);
		}
		if (bail())
			return;
		{
			Node* const descrBg = nodeAt(0x54);
			if (descrBg)
				descrBg->TriggerScript(0x48, 0xD3, (const uint8_t*)&textSlotTemplate);
		}
		if (bail())
			return;

		//  Ammo sprite (params+0x1C): 32x32 at the top-right anchor.
		setSizeOf(nodeAt(0x1C), Vector4f(32.0f, 32.0f, 0.0f, 0.0f));
		{
			Vector4f size;
			getSizeOf(nodeAt(0x1C), size);
			setPosOf(nodeAt(0x1C), Vector4f(cacheFloat(0x80) - cacheFloat(0x94) - size.x, cacheFloat(0x98), 0.0f, 0.0f));
		}
		{
			int target = (int)P[0x1C / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
		}
		if (bail())
			return;

		//  Ammo sprite BG (params+0x20): 50x50 centred over the ammo sprite.
		setSizeOf(nodeAt(0x20), Vector4f(50.0f, 50.0f, 0.0f, 0.0f));
		{
			Vector4f posA, sizeBg, sizeA;
			getPosOf(nodeAt(0x1C), posA);
			getSizeOf(nodeAt(0x20), sizeBg);
			getSizeOf(nodeAt(0x1C), sizeA);
			setPosOf(nodeAt(0x20), Vector4f(
				posA.x - (sizeBg.x * 0.5f - sizeA.x * 0.5f),
				posA.y - (sizeBg.y * 0.5f - sizeA.y * 0.5f), 0.0f, 0.0f));
		}
		{
			int target = (int)P[0x20 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
		}
		if (bail())
			return;

		//  Top weapon sprite (params+0x3C): 96x48 under the ammo sprite.
		setSizeOf(nodeAt(0x3C), Vector4f(96.0f, 48.0f, 0.0f, 0.0f));
		{
			Vector4f size, sizeAmmo;
			getSizeOf(nodeAt(0x3C), size);
			getSizeOf(nodeAt(0x1C), sizeAmmo);
			setPosOf(nodeAt(0x3C), Vector4f(
				cacheFloat(0x80) - cacheFloat(0x94) - size.x,
				cacheFloat(0x98) + sizeAmmo.y + 45.0f, 0.0f, 0.0f));
		}
		SetPropFloat(nodeAt(0x3C), 0x28, 0.0f);
		{
			Vector4f pos;
			getPosOf(nodeAt(0x3C), pos);
			cur->_86B4B0(0x13);
			pf(0x58) = pos.x; pf(0x5C) = pos.y; pf(0x60) = pos.z;
		}
		{
			Vector4f size;
			getSizeOf(nodeAt(0x3C), size);
			cur->_86B4B0(0x16);
			pf(0x7C) = size.x; pf(0x80) = size.y; pf(0x84) = size.z;
		}

		//  Middle weapon sprite (params+0x40): 128x64, -24 below top.
		setSizeOf(nodeAt(0x40), Vector4f(128.0f, 64.0f, 0.0f, 0.0f));
		{
			Vector4f size, posTop, sizeTop;
			getSizeOf(nodeAt(0x40), size);
			getPosOf(nodeAt(0x3C), posTop);
			getSizeOf(nodeAt(0x3C), sizeTop);
			setPosOf(nodeAt(0x40), Vector4f(
				cacheFloat(0x80) - cacheFloat(0x94) - size.x,
				sizeTop.y + posTop.y - 24.0f, 0.0f, 0.0f));
		}
		SetPropFloat(nodeAt(0x40), 0x28, 0.0f);
		{
			Vector4f pos;
			getPosOf(nodeAt(0x40), pos);
			cur->_86B4B0(0x14);
			pf(0x64) = pos.x; pf(0x68) = pos.y; pf(0x6C) = pos.z;
		}
		{
			Vector4f size;
			getSizeOf(nodeAt(0x40), size);
			cur->_86B4B0(0x17);
			pf(0x88) = size.x; pf(0x8C) = size.y; pf(0x90) = size.z;
		}

		//  Bottom weapon sprite (params+0x44): 96x48, -24 below middle.
		setSizeOf(nodeAt(0x44), Vector4f(96.0f, 48.0f, 0.0f, 0.0f));
		{
			Vector4f size, posMid, sizeMid;
			getSizeOf(nodeAt(0x44), size);
			getPosOf(nodeAt(0x40), posMid);
			getSizeOf(nodeAt(0x40), sizeMid);
			setPosOf(nodeAt(0x44), Vector4f(
				cacheFloat(0x80) - cacheFloat(0x94) - size.x,
				sizeMid.y + posMid.y - 24.0f, 0.0f, 0.0f));
		}
		SetPropFloat(nodeAt(0x44), 0x28, 0.0f);
		{
			Vector4f pos;
			getPosOf(nodeAt(0x44), pos);
			cur->_86B4B0(0x15);
			pf(0x70) = pos.x; pf(0x74) = pos.y; pf(0x78) = pos.z;
		}
		{
			Vector4f size;
			getSizeOf(nodeAt(0x44), size);
			cur->_86B4B0(0x18);
			pf(0x94) = size.x; pf(0x98) = size.y; pf(0x9C) = size.z;
		}

		//  Focus background (params+0x48): 170x110 centred on the bottom sprite.
		setSizeOf(nodeAt(0x48), Vector4f(170.0f, 110.0f, 0.0f, 0.0f));
		{
			Vector4f posBot, sizeFocus, sizeBot;
			getPosOf(nodeAt(0x44), posBot);
			getSizeOf(nodeAt(0x48), sizeFocus);
			getSizeOf(nodeAt(0x44), sizeBot);
			setPosOf(nodeAt(0x48), Vector4f(
				posBot.x - (sizeFocus.x - sizeBot.x) * 0.5f,
				posBot.y - (sizeFocus.y - sizeBot.y) * 0.5f,
				posBot.z - 1.0f, 0.0f));
		}
		SetPropFloat(nodeAt(0x48), 0x28, 0.0f);

		//  Weapon description (params+0x50): 200x100 left of its slot.
		setSizeOf(nodeAt(0x50), Vector4f(200.0f, 100.0f, 0.0f, 0.0f));
		{
			Vector4f posDescr, posSlot, sizeSlot, sizeFocus;
			getPosOf(nodeAt(0x50), posDescr);
			getPosOf(nodeAt(0x44), posSlot);
			getSizeOf(nodeAt(0x44), sizeSlot);
			getSizeOf(nodeAt(0x48), sizeFocus);
			setPosOf(nodeAt(0x50), Vector4f(
				posDescr.x - sizeSlot.x,
				(sizeSlot.y * 0.5f + posSlot.y) - sizeFocus.y * 0.5f, 0.0f, 0.0f));
		}
		{
			const float scaleArr[4] = { 0.66f, 0.66f, 0.0f, 0.0f };
			if (Node* const descr = nodeAt(0x50))
				((TextBox*)descr)->SetTextScale(scaleArr);
		}
		SetPropFloat(nodeAt(0x50), 0x28, 0.0f);
		if (Node* const descr = nodeAt(0x50))
			((TextBox*)descr)->SetText("");

		//  Description BG (params+0x54) mirrors the description sprite.
		{
			Vector4f sizeDescr;
			getSizeOf(nodeAt(0x50), sizeDescr);
			setSizeOf(nodeAt(0x54), Vector4f(sizeDescr.x, sizeDescr.y, sizeDescr.z, 0.0f));
		}
		{
			Vector4f posDescr;
			getPosOf(nodeAt(0x50), posDescr);
			setPosOf(nodeAt(0x54), Vector4f(posDescr.x + 1.0f, posDescr.y + 1.0f, posDescr.z, 0.0f));
		}
		{
			Vector4f scale;
			if (Node* const descr = nodeAt(0x50))
				((TextBox*)descr)->GetTextScale(scale);
			if (Node* const descrBg = nodeAt(0x54))
				((TextBox*)descrBg)->SetTextScale((const float*)&scale);
		}
		SetPropFloat(nodeAt(0x54), 0x28, 0.0f);
		if (Node* const descrBg = nodeAt(0x54))
			((TextBox*)descrBg)->SetText("");
		if (Node* const descrBg = nodeAt(0x54))
			((TextBox*)descrBg)->SetTextColor(ColorRGB(0.0f, 0.0f, 0.0f, 0.0f));

		cur->_86B4B0(0x19);
		pf(0xA0) = 0.25f;
		cur->_86B4B0(0x1A);
		pf(0xA4) = 1.0f;
		cur->_86B4B0(0x1B);
		pf(0xA8) = 0.25f;

		ScriptThread::CurrentScriptNode = cur;
		Helper_68C800(thread, nullptr);
		if (bail())
			return;

		cur->_86B4B0(0x1D);
		pf(0xB0) = 2.0f;
		cur->_86B4B0(0x1E);
		pf(0xB4) = 0.5f;
		cur->_86B4B0(0x1F);
		pf(0xB8) = 0.25f;
		cur->_86B4B0(0x22);
		P[0xC4 / sizeof(uint32_t)] = 1;

		DataType* const listType = (DataType*)GlobalScriptsArray[65];

		//  Bullet row (params+0x34): clear, then clone "Bullet Row"
		//  siblings as 8x16 bullets marching left from row entry 0.
		{
			Node* rowNode = nullptr;
			{
				int buf[2] = { 0, (int)(uintptr_t)"Bullet Row" };
				cur->FindNode_Impl(buf);
                Node* const rowGroup = (Node*)(uintptr_t)buf[0];
                // @6945F5 lays out the group's children, not the Node
                // container itself (which is not a Sprite).
                rowNode = rowGroup ? rowGroup->m_FirstChild : nullptr;
			}
			if (bail())
				return;

			cur->_86B4B0(0xA);
			if (listType)
			{
				uint32_t work = P[0x34 / sizeof(uint32_t)];
				int* pp[1] = { (int*)&work };
				listType->PerformOperation(3, pp);
				P[0x34 / sizeof(uint32_t)] = work;
			}

			float step = 1.0f;
			while (rowNode)
			{
				Vector4f anchorPos, rowPos, rowSize, size0;
				getPosOf(nodeAt(0x1C), anchorPos);
				getPosOf(rowNode, rowPos);
				getSizeOf(rowNode, rowSize);
				getSizeOf((Node*)(uintptr_t)ListWordAt(P[0x34 / sizeof(uint32_t)], 65, 0), size0);

				setSizeOf(rowNode, Vector4f(8.0f, 16.0f, 0.0f, 0.0f));
				setPosOf(rowNode, Vector4f(
					(rowPos.x - (rowSize.x - 2.0f) * step) - 5.0f,
					(rowSize.y + anchorPos.y) - size0.x, 0.0f, 0.0f));
				SetPropFloat(rowNode, 0x28, 1.0f);

				cur->_86B4B0(0xA);
				if (listType)
				{
					uint32_t elem = (uint32_t)(uintptr_t)rowNode;
					static_cast<ListType*>(listType)->AppendElementWords(P[0x34 / sizeof(uint32_t)], (const int*)&elem);
				}

				// @694A05 advances to the sibling before skipping NodeCursor.
				uint32_t cursor = (uint32_t)(uintptr_t)rowNode->m_NextSibling;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				uint32_t pair[2] = {0, cursor};
				Helper_629A10(thread, pair);
				rowNode = (Node*)(uintptr_t)pair[0];
				++step;
				if (bail())
					return;
			}
		}

		//  Secondary bullet row (params+0x38): clone "Sec Bullet Row"
		//  siblings as 64x16 bullets styled from the description box.
		{
			Node* secRow = nullptr;
			{
				int buf[2] = { 0, (int)(uintptr_t)"Sec Bullet Row" };
				cur->FindNode_Impl(buf);
                Node* const rowGroup = (Node*)(uintptr_t)buf[0];
                secRow = rowGroup ? rowGroup->m_FirstChild : nullptr;
			}
			if (bail())
				return;

			cur->_86B4B0(0xB);
			if (listType)
			{
				uint32_t work = P[0x38 / sizeof(uint32_t)];
				int* pp[1] = { (int*)&work };
				listType->PerformOperation(3, pp);
				P[0x38 / sizeof(uint32_t)] = work;
			}

			if (secRow)
			{
				int index = 0;
				uint32_t cursor = (uint32_t)(uintptr_t)secRow;
				for (;;)
				{
					setSizeOf(secRow, Vector4f(64.0f, 16.0f, 0.0f, 0.0f));

					uint32_t pair[2] = {0, (uint32_t)(uintptr_t)secRow->m_NextSibling};
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_629A10(thread, pair);
					if (bail())
						return;

					//  First clone consumes the found row; later
					//  clones build on the previously pushed entry.
					Node* const cloneNode = index == 0
						? secRow
						: (Node*)(uintptr_t)ListWordAt(P[0x34 / sizeof(uint32_t)], 65, index - 1);
					Vector4f clonePos, cloneSize;
					getPosOf(cloneNode, clonePos);
					getSizeOf(cloneNode, cloneSize);
					setPosOf(secRow, Vector4f(clonePos.x + 1.0f, clonePos.y - cloneSize.y - 1.0f, clonePos.z, 0.0f));
					SetPropFloat(secRow, 0x28, 1.0f);

					cur->_86B4B0(0xB);
					if (listType)
					{
						uint32_t elem = (uint32_t)(uintptr_t)secRow;
						static_cast<ListType*>(listType)->AppendElementWords(P[0x38 / sizeof(uint32_t)], (const int*)&elem);
					}

					++index;
					cursor = pair[0];
					if (cursor == 0)
						break;
					secRow = (Node*)(uintptr_t)cursor;
				}
			}
		}

		// @694D99..695459 styles the separate ammo text boxes. Bullet-row
		// children are Sprites; TextBox writes there overrun their allocation.
		{
			TextBox* const box24 = dynamic_cast<TextBox*>(nodeAt(0x24));
			TextBox* const box28 = dynamic_cast<TextBox*>(nodeAt(0x28));
			TextBox* const box2c = dynamic_cast<TextBox*>(nodeAt(0x2C));
			TextBox* const box30 = dynamic_cast<TextBox*>(nodeAt(0x30));
			if (box24)
			{
				box24->SetSpriteSize(Vector4f(64.f, 16.f, 0.f, 0.f));
				const float scale[4] = {.66f, .66f, 0.f, 0.f};
				box24->SetTextScale(scale);
				box24->SetTextColor(ColorRGB(
					CommonScriptNode && CommonScriptNode->m_Parameters ? *(float*)&CommonScriptNode->m_Parameters[0x1C8 / 4] : 0.f,
					CommonScriptNode && CommonScriptNode->m_Parameters ? *(float*)&CommonScriptNode->m_Parameters[0x1CC / 4] : 0.f,
					CommonScriptNode && CommonScriptNode->m_Parameters ? *(float*)&CommonScriptNode->m_Parameters[0x1D0 / 4] : 0.f, 0.f));
				box24->SetHorizontalAlignment((eHorizontalAlign)1);
				Vector4f pos, firstPos;
				box24->GetPos(pos);
				getPosOf((Node*)(uintptr_t)ListWordAt(P[0x34 / 4], 65, 0), firstPos);
				box24->SetPos(Vector4f(pos.x, firstPos.y + 1.f, pos.z, 0.f));
				box24->SetText("");
			}
			// Copy the authored text-box presentation to its background and
			// resource-backed description boxes without touching bullet sprites.
			auto copyBox = [&](TextBox* dst, TextBox* src, bool shadow) {
				if (!dst || !src)
					return;
				Vector4f size, scale, pos;
				ColorRGB color;
				src->GetSpriteSize(size);
				src->GetTextScale(scale);
				src->GetTextColor(color);
				src->GetPos(pos);
				dst->SetSpriteSize(size);
				dst->SetTextScale((const float*)&scale);
				dst->SetTextColor(shadow ? ColorRGB(0.f, 0.f, 0.f, 0.f) : color);
				dst->SetHorizontalAlignment(src->GetHorizontalAlignment());
				if (shadow) { pos.x += 1.f; pos.y += 1.f; }
				dst->SetPos(pos);
			};
			copyBox(box28, box24, true);
			if (box28) box28->SetText("");
			copyBox(box2c, box24, false);
			uint32_t cache2dc = CacheScriptNode && CacheScriptNode->m_Parameters
				? CacheScriptNode->m_Parameters[0x2DC / 4] : 0;
			if (box2c) box2c->TriggerScript(0x48, 0xD3, (const uint8_t*)&cache2dc);
			if (bail()) return;
			if (box2c) box2c->SetTextSlotIndex(0xF4);
			copyBox(box30, box28, false);
			if (box30) box30->TriggerScript(0x48, 0xD3, (const uint8_t*)&cache2dc);
			if (bail()) return;
			if (box30) box30->SetTextSlotIndex(0xF4);
		}

		//  Opening presentation fallback: MM010 starts with a weapon but the
		//  inventory script state is not initialized yet, so the ammo widgets
		//  stay hidden even though the weapon models resolve. Use the authored
		//  HUD widgets and the reference's starting ammo until that state is
		//  ported. Never override a real inventory.
		{
			Node* const weaponCtrl = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x6C);
			const bool inventoryMissing = !weaponCtrl || !weaponCtrl->m_Parameters ||
				weaponCtrl->m_Parameters[0x14 / sizeof(uint32_t)] == 0;
			static bool openingAmmoSeeded = false;
			if (inventoryMissing && !openingAmmoSeeded && ParamNode(weaponCtrl, 0x20))
			{
				openingAmmoSeeded = true;
				OpeningAmmoFallbackActive() = true;
				auto showWidget = [](Node* widget) {
					if (!widget)
						return;
					// Both the Disable bit and bit 16 gate Node::_88C310's
					// render walk; SetFlags only maintains the low 12 bits.
					widget->m_Flags.m_Flags &= ~0x10001u;
				};

				Node* const ammoSprite = nodeAt(0x1C);
				Node* const ammoBg = nodeAt(0x20);
				if (Node* const scene = cur->GetScene() ? (Node*)cur->GetScene() : nullptr)
				{
					if (Node* const icon = scene->FindNode("Gun_Ammo"))
					{
						if (Sprite* const sprite = dynamic_cast<Sprite*>(ammoSprite))
						{
							Sprite* const iconSprite = dynamic_cast<Sprite*>(icon);
							int source = (int)(uintptr_t)icon;
							sprite->SetTextureFromSprite(&source);
							// The ammo icons share one atlas; the texture alone
							// samples the wrong cell without the source UVs.
							if (iconSprite)
							{
								sprite->SetV1U(iconSprite->GetV1U()); sprite->SetV1V(iconSprite->GetV1V());
								sprite->SetV2U(iconSprite->GetV2U()); sprite->SetV2V(iconSprite->GetV2V());
								sprite->SetV3U(iconSprite->GetV3U()); sprite->SetV3V(iconSprite->GetV3V());
								sprite->SetV4U(iconSprite->GetV4U()); sprite->SetV4V(iconSprite->GetV4V());
							}
						}
					}
				}
				if (ammoSprite)
				{
					setSizeOf(ammoSprite, Vector4f(32.0f, 32.0f, 0.0f, 0.0f));
					setPosOf(ammoSprite, Vector4f(cacheFloat(0x80) - cacheFloat(0x94) - 32.0f,
					                              cacheFloat(0x98), 0.0f, 0.0f));
					SetPropFloat(ammoSprite, 0x28, 1.0f);
					showWidget(ammoSprite);
				}
				if (ammoBg)
				{
					setSizeOf(ammoBg, Vector4f(50.0f, 50.0f, 0.0f, 0.0f));
					setPosOf(ammoBg, Vector4f(cacheFloat(0x80) - cacheFloat(0x94) - 41.0f,
					                          cacheFloat(0x98) - 9.0f, 0.0f, 0.0f));
					SetPropFloat(ammoBg, 0x28, 1.0f);
					showWidget(ammoBg);
				}

				for (int i = 0; i < EntityListCount(P[0x34 / sizeof(uint32_t)]); ++i)
				{
					Node* const bullet = (Node*)(uintptr_t)ListWordAt(P[0x34 / sizeof(uint32_t)], 65, i);
					if (!bullet)
						continue;
					setSizeOf(bullet, Vector4f(8.0f, 16.0f, 0.0f, 0.0f));
					setPosOf(bullet, Vector4f((cacheFloat(0x80) - cacheFloat(0x94) - 32.0f) -
					                         6.0f * (float)(i + 1) - 5.0f,
					                         cacheFloat(0x98) + 8.0f, 0.0f, 0.0f));
					SetPropFloat(bullet, 0x28, 1.0f);
					showWidget(bullet);
				}

				TextBox* const countBox = dynamic_cast<TextBox*>(nodeAt(0x24));
				TextBox* const countShadow = dynamic_cast<TextBox*>(nodeAt(0x28));
				if (countBox)
				{
					countBox->SetTextresMode(0);
					countBox->SetText("60");
					countBox->SetTextColor(ColorRGB(1.0f, 1.0f, 1.0f, 0.0f));
					const float countScale[4] = { 0.9f, 0.9f, 0.0f, 0.0f };
					countBox->SetTextScale(countScale);
					countBox->SetSpriteSize(Vector4f(64.0f, 20.0f, 0.0f, 0.0f));
					countBox->SetPos(Vector4f(cacheFloat(0x80) - cacheFloat(0x94) - 32.0f -
					                          6.0f * (float)EntityListCount(P[0x34 / sizeof(uint32_t)]) - 69.0f,
					                          cacheFloat(0x98) + 10.0f, 0.0f, 0.0f));
					SetPropFloat(countBox, 0x28, 1.0f);
					showWidget(countBox);
				}
				if (countShadow)
				{
					countShadow->SetTextresMode(0);
					countShadow->SetText("60");
					countShadow->SetTextColor(ColorRGB(0.0f, 0.0f, 0.0f, 0.0f));
					const float shadowScale[4] = { 0.9f, 0.9f, 0.0f, 0.0f };
					countShadow->SetTextScale(shadowScale);
					countShadow->SetSpriteSize(Vector4f(64.0f, 20.0f, 0.0f, 0.0f));
					if (countBox)
					{
						Vector4f pos;
						countBox->GetPos(pos);
						countShadow->SetPos(Vector4f(pos.x + 1.0f, pos.y + 1.0f, pos.z, 0.0f));
					}
					SetPropFloat(countShadow, 0x28, 1.0f);
					showWidget(countShadow);
				}
			}
		}

		cur->_86B4B0(0x25);
		P[0xD0 / sizeof(uint32_t)] = 0;
		if (outValue)
			*outValue = 1;
	}



	//  Native 0x6919B0 (objdump). Purpose: method 0x11E state —
	//  register the staged pair (Handler_68C4F0 / Handler_68D100)
	//  against the current script node via StoreMethodInformation
	//  (@0x48CDF0) with the Scriptbaked* slot GlobalScriptsArray[44].
	//  Tail: DecreaseStateMessageCount.
	static void State_6919B0(ScriptThread* thread)
	{
		thread->StoreMethodInformation(&Handler_68C4F0, 0, &Handler_68D100,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[44]);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x695490 (objdump). Purpose: method 0x11F state — kick
	//  Local_692B90 with the address of a local that receives one
	//  uint32_t; when the out value is zero, make space for field 0
	//  (@0x86B4B0) and zero the script-entity holder's [0x0C] word.
	//  Tail: DecreaseStateMessageCount.
	static void State_695490(ScriptThread* thread, void*)
	{
		// Native [esi+0x18] is the current node's parameter block.
		Node* const owner = ScriptThread::CurrentScriptNode;
		uint32_t local = 0;
		Local_692B90(thread, &local);
		if (local == 0 && owner && owner->m_Parameters)
		{
			owner->_86B4B0(0);
			owner->m_Parameters[0x0C / sizeof(uint32_t)] = 0;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x6954E0 (objdump). Purpose: methods 0x22D / 0x2BE
	//  state — kick Local_691A10 (refresh walker) with no argument.
	//  Tail: DecreaseStateMessageCount.
	static void State_6954E0(ScriptThread* thread, void*)
	{
		Local_691A10(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x68CC60 (objdump). Purpose: method 0x13B state — when
	//  the current script node's script-entity holder has a non-zero
	//  [0x0C] word, register the staged pair (Handler_68C480 /
	//  Handler_68C4F0) against the current script node via
	//  StoreMethodInformation (@0x48CE10) with the Scriptbaked* slot
	//  GlobalScriptsArray[44]. Tail: DecreaseStateMessageCount.
	static void State_68CC60(ScriptThread* thread)
	{
		Node* const holder = ScriptThread::CurrentScriptNode;

		if (holder && holder->m_Parameters[0x0C / sizeof(uint32_t)])
		{
			thread->StoreMethodInformation(&Handler_68C480, 0, &Handler_68C4F0,
			                               ScriptThread::CurrentScriptNode,
			                               (Scriptbaked*)GlobalScriptsArray[44]);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x695590 (objdump). Purpose: method 0x13D state — kick
	//  Local_691A10 (refresh walker) with no argument. Tail:
	//  DecreaseStateMessageCount. (Native @0x695500 is byte-identical
	//  and referenced by no method; it is not registered.)
	static void State_695590(ScriptThread* thread, void*)
	{
		Local_691A10(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x6919E0 (objdump). Purpose: method 0x392 state —
	//  register the staged pair (Handler_68D100 / Handler_68D220)
	//  against the current script node via StoreMethodInformation
	//  (@0x48CDF0) with the Scriptbaked* slot GlobalScriptsArray[44].
	//  Tail: DecreaseStateMessageCount.
	static void State_6919E0(ScriptThread* thread)
	{
		thread->StoreMethodInformation(&Handler_68D100, 0, &Handler_68D220,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[44]);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x68D1C0 (objdump). Purpose: method 0x48D state — kick
	//  Local_68C670 (colour/alpha refresh) with no argument. Tail:
	//  DecreaseStateMessageCount.
	static void State_68D1C0(ScriptThread* thread, void*)
	{
		Local_68C670(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x695CC0 (objdump). Purpose: method 0x4D4 state — make
	//  space for field 0x20, read the first stack word into the
	//  script-entity holder's [0xBC] slot, make space for field 0x21,
	//  set the holder's [0xC0] word to 1, kick Local_695640 (restoring
	//  CurrentScriptNode from the saved value first) and, when the
	//  thread has no saved callstack ref, register the staged pair
	//  (Handler_68D100 / Handler_68D220) via StoreMethodInformation
	//  (@0x48CE10). Tail: DecreaseStateMessageCount.
	static void State_695CC0(ScriptThread* thread, void* scriptParams)
	{
		Node* const edi = ScriptThread::CurrentScriptNode;
		ScriptThread* const saved = thread;

		ScriptThread::CurrentScriptNode->_86B4B0(0x20);
		edi->m_Parameters[0xBC / sizeof(uint32_t)] = scriptParams
			? *(uint32_t*)scriptParams
			: 0;
		ScriptThread::CurrentScriptNode->_86B4B0(0x21);
		edi->m_Parameters[0xC0 / sizeof(uint32_t)] = 1;

		Local_695640(saved, nullptr);

		if (!saved->HasCallStackRef())
			saved->StoreMethodInformation(&Handler_68D100, 0, &Handler_68D220,
			                              ScriptThread::CurrentScriptNode,
			                              (Scriptbaked*)GlobalScriptsArray[44]);

		saved->DecreaseStateMessageCount();
	}

	//  Native 0x695D40 (objdump). Purpose: method 0x4D5 state —
	//  identical to State_695CC0 except the holder's [0xC0] word is
	//  set to 0. Tail: DecreaseStateMessageCount.
	static void State_695D40(ScriptThread* thread, void* scriptParams)
	{
		Node* const edi = ScriptThread::CurrentScriptNode;
		ScriptThread* const saved = thread;

		ScriptThread::CurrentScriptNode->_86B4B0(0x20);
		edi->m_Parameters[0xBC / sizeof(uint32_t)] = scriptParams
			? *(uint32_t*)scriptParams
			: 0;
		ScriptThread::CurrentScriptNode->_86B4B0(0x21);
		edi->m_Parameters[0xC0 / sizeof(uint32_t)] = 0;

		Local_695640(saved, nullptr);

		if (!saved->HasCallStackRef())
			saved->StoreMethodInformation(&Handler_68D100, 0, &Handler_68D220,
			                              ScriptThread::CurrentScriptNode,
			                              (Scriptbaked*)GlobalScriptsArray[44]);

		saved->DecreaseStateMessageCount();
	}

	//  Native 0x695DC0 (objdump). Purpose: method 0x4D6 state —
	//  register the staged pair (Handler_68D100 / Handler_6955B0)
	//  against the current script node via StoreMethodInformation
	//  (@0x48CDF0) with the Scriptbaked* slot GlobalScriptsArray[44].
	//  Tail: DecreaseStateMessageCount.
	static void State_695DC0(ScriptThread* thread)
	{
		thread->StoreMethodInformation(&Handler_68D100, 0, &Handler_6955B0,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[44]);
		thread->DecreaseStateMessageCount();
	}

	//  Native 0x68D1E0 (objdump). Purpose: method 0x4D7 state — make
	//  space for field 0x25, set the script-entity holder's [0xD0]
	//  word to 1 and fire TriggerGlobalScript(0x22D) on the current
	//  script node (@0x86A340). Tail: DecreaseStateMessageCount.
	static void State_68D1E0(ScriptThread* thread, void*)
	{
		Node* const edi = ScriptThread::CurrentScriptNode;

		ScriptThread::CurrentScriptNode->_86B4B0(0x25);
		edi->m_Parameters[0xD0 / sizeof(uint32_t)] = 1;
		ScriptThread::CurrentScriptNode->TriggerGlobalScript(0x22D, nullptr);

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x695520 (objdump). Purpose: method 0x461 state —
	//  staged chain of refresh kicks: Local_68C670, then Local_690020,
	//  then Local_691A10 (each restoring CurrentScriptNode from the
	//  saved value between steps and stopping when the thread gains a
	//  saved callstack ref), then TriggerGlobalScript(0x392) on the
	//  saved node. Tail: DecreaseStateMessageCount.
	static void State_695520(ScriptThread* thread, void*)
	{
		Node* const savedNode = ScriptThread::CurrentScriptNode;

		Local_68C670(thread, nullptr);

		if (!thread->HasCallStackRef())
		{
			ScriptThread::CurrentScriptNode = savedNode;
			Local_690020(thread, nullptr);

			if (!thread->HasCallStackRef())
			{
				ScriptThread::CurrentScriptNode = savedNode;
				Local_691A10(thread, nullptr);

				if (!thread->HasCallStackRef())
					savedNode->TriggerGlobalScript(0x392, nullptr);
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: native @0x62E180 pair-flag helper (per-file copy of
	//  the HUD_countdown / HUD_combo_meter helper): when pair[0] (a
	//  node handle) is non-null, SetFlags((flags & 0xFFF) | pair[1]).
	static void Helper_62E180(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: native @0x62E1B0 pair-flag helper (per-file copy):
	//  when pair[0] is non-null, SetFlags((flags & ~pair[1]) & 0xFFF).
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & ~pair[1]) & 0xFFF));
	}

	//  Purpose: build the {value, 4} flag pair, point CurrentScriptNode
	//  at CommonScriptNode (the native does not restore it), run the
	//  pair helper and report whether the thread gained a saved
	//  callstack ref (the native's early-out gate at [thread+0x3C]).
	typedef void (*FlagPairHelper)(ScriptThread*, uint32_t[2]);

	static bool CallFlagPair(ScriptThread* thread, FlagPairHelper helper, const uint32_t value)
	{
		uint32_t pair[2] = { value, 0x4 };

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		helper(thread, pair);

		return thread->HasCallStackRef() != 0;
	}

	//  Purpose: resolve element `chain->[0x18]` of the counted row at
	//  `chain->[arrayOffset]` — stride comes from the global list
	//  object's [0x24] word (GlobalScriptsArray[65] @0xA3B8A8), the
	//  row is reached through two [x+4] indirections, then the
	//  counter-scaled index (native 0x68D039/0x68D087 pattern).
	static uint32_t StrideValue(Node* chain, const uint32_t arrayOffset)
	{
		if (!chain || !GlobalScriptsArray[65])
			return 0;

		return ListWordAt(ParamWord(chain, arrayOffset), 65,
		                  (int)ParamWord(chain, 0x18));
	}

	//  Purpose: shared body of the two 29-entry flag walkers
	//  (@0x68CCA0 helper 0x62E180 / @0x68CED0 helper 0x62E1B0). Six
	//  fixed chain words (0x1C..0x30) are pushed as pairs first, then
	//  the counted rows at chain->[0x34] and chain->[0x38] are walked
	//  0..0x1D (the counter lives in chain->[0x18]), each step making
	//  space via Node::_86B4B0 before pushing. Any step that leaves a
	//  saved callstack ref stops the walk immediately; the tail is
	//  DecreaseStateMessageCount (@0x48CD50).
	static void FlagWalk(ScriptThread* thread, FlagPairHelper helper)
	{
		const ScriptExecutionContext callerContext;
		Node* const holder = ScriptThread::CurrentScriptNode;
		if (!holder)
			return;

		Node* const chain = holder; // Native node+0x18 is its parameter block.
		if (!chain)
			return;

		static const uint32_t fixedOffsets[6] = { 0x1C, 0x20, 0x24, 0x28, 0x2C, 0x30 };

		for (int i = 0; i < 6; ++i)
		{
			if (CallFlagPair(thread, helper, chain->m_Parameters[fixedOffsets[i] / sizeof(uint32_t)]))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		holder->_86B4B0(0x3);
		chain->m_Parameters[0x18 / sizeof(uint32_t)] = 0;

		for (;;)
		{
			holder->_86B4B0(0xA);
			if (CallFlagPair(thread, helper, StrideValue(chain, 0x34)))
				break;

			holder->_86B4B0(0xB);
			if (CallFlagPair(thread, helper, StrideValue(chain, 0x38)))
				break;

			holder->_86B4B0(0x3);

			const uint32_t counter = chain->m_Parameters[0x18 / sizeof(uint32_t)] + 1;
			chain->m_Parameters[0x18 / sizeof(uint32_t)] = counter;

			if (counter > 0x1D)
				break;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Native 0x68CCA0 (objdump). Purpose: method 0x4B7 state — run
	//  the 29-entry flag walker with the ON helper (@0x62E180).
	static void State_68CCA0(ScriptThread* thread)
	{
		FlagWalk(thread, &Helper_62E180);
	}

	//  Native 0x68CED0 (objdump). Purpose: method 0x344 state — the
	//  0x62E1B0 counterpart of State_68CCA0.
	static void State_68CED0(ScriptThread* thread)
	{
		FlagWalk(thread, &Helper_62E1B0);
	}

	//  Native 0x68D220 (objdump + REA). Purpose: staged handler
	//  registered for methods 0x392/0x396/0x4D4/0x4D5/0x4D6.
	//  State 0 sizes the local frame (AdjustStackSize(0xC)), journals
	//  0x24/0x23, resets the fill timers at params+0xCC/+0xC8 and
	//  local stack +8/+4, polls property 4 of the Cache 0x264 widget
	//  and fires script 0x48E on it. State 1 gates pop(1) then either
	//  sleeps (when the Cache 0x254 chain's [0x38] node has a live
	//  params+4) or fires 0x396 and falls into state 2. State 2 gates
	//  pop(2), advances local +8 by real time, fires 0x392 when it
	//  passes params+0xB0, then state 3 gates pop(3); all paths end
	//  with state 4 and a one-frame wait. States 4/5 gate pop(5) and
	//  re-enter the 0x396 path; 6/7 gate pop(7); the default drops
	//  0xC stack words and releases the callstack.
	static void Handler_68D220(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

		auto* const element = thread->GetCurrentStackElement();
		Node* const node = element->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;

		const int state = (int)element->m_Current;
		float* timer = nullptr;

		switch (state)
		{
		case 0:
			break;
		case 1:
			goto Case1;
		case 2:
			goto Case2;
		case 3:
			goto Case3;
		case 4:
		case 5:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(5);
				if (result == -1)
					goto Release;
				if (result == 1)
					return;
			}
			goto Trigger396;
		case 6:
		case 7:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(7);
				if (result == -1)
					goto Release;
				if (result == 1)
					return;
			}
			// fall through
		default:
			goto Release;
		}

		thread->AdjustStackSize(0xC);
		node->_86B4B0(0x24);
		ParamWord(node, 0xCC) = 1;
		*(uint32_t*)&thread->CurrentLocalSlot(2) = 0;
		*(uint32_t*)&thread->CurrentLocalSlot(1) = 0;
		node->_86B4B0(0x23);
		ParamWord(node, 0xC8) = 0;
		{
			Node* const widget = CacheScriptNode
				? (Node*)(uintptr_t)ParamNode(CacheScriptNode, 0x264)
				: nullptr;
			Node* const target = widget ? (Node*)(uintptr_t)ParamNode(widget, 0x18) : nullptr;
			Node* const propertyNode = target ? (Node*)(uintptr_t)ParamWord(target, 0x10) : nullptr;
			uint32_t word = 0;
			PollWord_869E80(propertyNode, 4, word);
			if (propertyNode)
				propertyNode->TriggerGlobalScript(0x48E, nullptr);
		}

	Case1:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto Release;
			if (result == 1)
				return;
		}
		{
			Node* const chain = CacheScriptNode
				? (Node*)(uintptr_t)ParamNode(CacheScriptNode, 0x254) : nullptr;
			Node* const inner = chain ? (Node*)(uintptr_t)ParamNode(chain, 0x18) : nullptr;
			Node* const target = inner ? (Node*)(uintptr_t)ParamNode(inner, 0x38) : nullptr;
			if (target && ParamWord(target, 4) != 0)
			{
				element->m_Current = 6;
				thread->SetSleepTime(-1.0f, false);
				return;
			}
		}

	Trigger396:
		node->TriggerGlobalScript(0x396, nullptr);

	Case2:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto Release;
			if (result == 1)
				return;
		}
		timer = (float*)&thread->CurrentLocalSlot(2);
		*timer += Scene::RealTimePassed;
		if (ParamFloat(node, 0xB0) <= *timer)
		{
			node->TriggerGlobalScript(0x392, nullptr);

	Case3:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(3);
				if (result == -1)
					goto Release;
				if (result == 1)
					return;
			}
		}

		element->m_Current = 4;
		FrameWaitTail(thread);
		return;

	Release:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Native 0x68EE90 (objdump + REA). Purpose: local handler
	//  registered by the ctor twice. State 0 sizes two local words
	//  (AdjustStackSize(2)) and clears local 0; states 1/2 gate
	//  pop(2); state 3 jumps to the flag-refresh tail; anything else
	//  releases. When the local timer is below params+0xB8 it lerps
	//  the cached widget alphas (params 0xA0/0xA4/0xA8) and fades
	//  params 0x3C/0x40/0x44/0x48/0x50/0x54, advances the timer by
	//  real time, sets state 1 and waits a frame; otherwise it runs
	//  Local_68C670 and journals 0x22 (params+0xC4 = 1) before
	//  dropping two stack words and releasing.
	static void Handler_68EE90(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

		auto* const element = thread->GetCurrentStackElement();
		Node* const node = element->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;

		uint32_t* const params = node->m_Parameters;
		const int state = (int)element->m_Current;

		switch (state)
		{
		case 0:
			thread->AdjustStackSize(2);
			*(float*)&thread->CurrentLocalSlot(0) = 0.0f;
			break;
		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
					goto Release;
				if (result == 1)
					return;
			}
			break;
		case 3:
			goto State3;
		default:
			goto Release;
		}

		{
			float& timer = *(float*)&thread->CurrentLocalSlot(0);
			const float threshold = ParamFloat(node, 0xB8);
			if (timer <= threshold && threshold != timer)
			{
				float ratio = timer / threshold;
				*(float*)&thread->CurrentLocalSlot(1) = ratio;
				if (ratio > 1.0f)
					ratio = 1.0f;
				*(float*)&thread->CurrentLocalSlot(1) = ratio;

				SetPropFloat(ParamNode(node, 0x3C), 0x28,
				             ParamFloat(node, 0xA0) - ParamFloat(node, 0xA0) * ratio);
				SetPropFloat(ParamNode(node, 0x40), 0x28,
				             ParamFloat(node, 0xA4) - ratio * ParamFloat(node, 0xA4));
				SetPropFloat(ParamNode(node, 0x44), 0x28,
				             ParamFloat(node, 0xA8) - ratio * ParamFloat(node, 0xA8));

				float half = 0.0f;
				GetPropFloat(ParamNode(node, 0x40), 0x28, half);
				SetPropFloat(ParamNode(node, 0x48), 0x28, half * 0.5f);
				SetPropFloat(ParamNode(node, 0x50), 0x28, 1.0f - ratio);
				SetPropFloat(ParamNode(node, 0x54), 0x28, 1.0f - ratio);

				timer += Scene::RealTimePassed;
				element->m_Current = 1;
				FrameWaitTail(thread);
				return;
			}
		}

		ScriptThread::CurrentScriptNode = node;
		Local_68C670(thread, nullptr);

	State3:
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto Release;
			if (result == 1)
				return;
		}
		node->_86B4B0(0x22);
		ParamWord(node, 0xC4) = 1;

	Release:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Native 0x6955B0 (objdump + REA). Purpose: staged handler
	//  registered for method 0x4D6. State 0 points CurrentScriptNode at
	//  the element node, runs Local_691A10 (refresh walker) and falls
	//  into state 1. State 1 gates pop(1), then marks state 2 and
	//  sleeps one real-time frame (-1.0f). States 2/3 gate pop(3);
	//  any other state releases the callstack.
	static void Handler_6955B0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

		auto* const element = thread->GetCurrentStackElement();
		const int state = (int)element->m_Current;

		switch (state)
		{
		case 0:
			ScriptThread::CurrentScriptNode = element->m_NodePtr;
			Local_691A10(thread, nullptr);
			// fall through
		case 1:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);
				if (result == -1)
					goto Release;
				if (result == 1)
					return;
			}
			element->m_Current = 2;
			thread->SetSleepTime(-1.0f, false);
			return;
		case 2:
		case 3:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(3);
				if (result == -1)
					goto Release;
				if (result == 1)
					return;
			}
			// fall through
		default:
			goto Release;
		}

	Release:
		thread->PopFromCallstack();
	}

	//  Native 0x68D450 (objdump + REA). Purpose: method 0x396 state --
	//  per-frame ammo-bar update. When params+0xCC is set it re-resolves
	//  the cached widget handles through the Cache 0x254 chain, builds
	//  the current/target size deltas in local-slot words 3..0xB, clears
	//  the flags via Local_68C540 and resets the done word. Then, once
	//  the local fill level passes params+0xB8, it hard-sets the widget
	//  sizes/positions/alphas and stores half the polled alpha;
	//  otherwise it interpolates every widget's size/position by the
	//  fill ratio, rescales the alphas, and advances the local level by
	//  Scene::RealTimePassed. Every call receiver was resolved from the
	//  assembly (scripts/ecx_stack_tracker.py).
	static void State_68D450(ScriptThread* thread, void*)
	{
		Node* const cur = ScriptThread::CurrentScriptNode;
		if (!cur || !cur->m_Parameters)
			return;
		uint32_t* const P = cur->m_Parameters;
		float* const pf = LocalVector(thread);

		float fStack_88 = 0.0f, fStack_84 = 0.0f, fStack_80 = 0.0f, uStack_7c = 0.0f;
		float fStack_78 = 0.0f, fStack_74 = 0.0f, fStack_70 = 0.0f, uStack_6c = 0.0f;
		float fStack_68 = 0.0f, fStack_64 = 0.0f, fStack_60 = 0.0f, fStack_5c = 0.0f;
		float uStack_58 = 0.0f, fStack_54 = 0.0f, uStack_50 = 0.0f, uStack_4c = 0.0f;
		float fStack_48 = 0.0f, fStack_44 = 0.0f, uStack_40 = 0.0f, uStack_3c = 0.0f;
		float fStack_34 = 0.0f, fStack_30 = 0.0f, fStack_2c = 0.0f, uStack_28 = 0.0f;
		float fStack_20 = 0.0f, fStack_1c = 0.0f, uStack_18 = 0.0f, uStack_14 = 0.0f;
		float fStack_10 = 0.0f, fStack_c = 0.0f, uStack_8 = 0.0f, uStack_4 = 0.0f;
		float uStack_24 = 0.0f;
		uint32_t iStack_38 = 0;

		auto N = [P](const int off) { return (Node*)(uintptr_t)P[off / 4]; };
		auto PF = [P](const int off) { return *(float*)&P[off / 4]; };
		auto PW = [P](const int off) { return P[off / 4]; };
		auto B = [](const float f) { uint32_t w; std::memcpy(&w, &f, 4); return w; };

		if (PW(0xCC) != 0)
		{
			Node* const cache254 = CacheScriptNode
				? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / 4] : nullptr;
			Node* const sendTarget = cache254
				? (Node*)(uintptr_t)cache254->m_Parameters[0x3C / 4] : nullptr;

			fStack_54 = 1.38729e-43f;   //  0x63
			uStack_50 = 1.0f;
			uint32_t args[2] = { B(fStack_54), B(uStack_50) };
			SendScript_869E60(sendTarget, -0x13, args);

			if (thread->HasCallStackRef())
				goto Tail;

			if (PW(0xC0) == 0)
			{
				pf[3] = PF(0x64) - PF(0x58);
				pf[4] = PF(0x68) - PF(0x5C);
				pf[5] = PF(0x6C) - PF(0x60);
				pf[6] = PF(0x70) - PF(0x64);
				pf[7] = PF(0x74) - PF(0x68);
				pf[8] = PF(0x78) - PF(0x6C);
				fStack_88 = PF(0x70);
				fStack_84 = PF(0x74);
				fStack_70 = PF(0x78);
				fStack_78 = PF(0x58);
				fStack_74 = PF(0x5C);
				fStack_5c = PF(0x60);
			}
			else
			{
				pf[3] = PF(0x70) - PF(0x58);
				pf[4] = PF(0x74) - PF(0x5C);
				pf[5] = PF(0x78) - PF(0x60);
				pf[6] = PF(0x58) - PF(0x64);
				pf[7] = PF(0x5C) - PF(0x68);
				pf[8] = PF(0x60) - PF(0x6C);
				fStack_88 = PF(0x70);
				fStack_84 = PF(0x74);
				fStack_70 = PF(0x78);
				fStack_78 = PF(0x64);
				fStack_74 = PF(0x68);
				fStack_5c = PF(0x6C);
			}

			fStack_64 = fStack_78;
			fStack_88 = fStack_78 - fStack_88;
			fStack_60 = fStack_74;
			fStack_84 = fStack_74 - fStack_84;
			fStack_80 = fStack_5c - fStack_70;
			uStack_58 = 0.0f;
			uStack_6c = 0.0f;
			pf[9] = fStack_88;
			pf[10] = fStack_84;
			pf[0xB] = fStack_80;
			uStack_7c = 0.0f;

			ScriptThread::CurrentScriptNode = cur;
			fStack_78 = fStack_88;
			fStack_74 = fStack_84;
			fStack_70 = fStack_80;
			Local_68C540(thread, nullptr);
			if (thread->HasCallStackRef())
				goto Tail;

			pf[1] = 0.0f;
			cur->_86B4B0(0x24);
			P[0xCC / 4] = 0;
		}

		if (PF(0xB8) <= pf[1])
		{
			if (PW(0xC8) != 0)
				goto Tail;

			cur->_86B4B0(0x22);
			P[0xC4 / 4] = 0;
			cur->_86B4B0(0x23);
			P[0xC8 / 4] = 1;

			fStack_68 = 1.0f;
			SetPropFloat(N(0x50), 0x28, fStack_68);
			fStack_68 = 1.0f;
			SetPropFloat(N(0x54), 0x28, fStack_68);

			if (PW(0xC0) == 0)
			{
				iStack_38 = PW(0x3C);
				if (N(0x4C)) N(0x4C)->TriggerGlobalScript(0xD0, &iStack_38);
				if (thread->HasCallStackRef()) goto Tail;
				iStack_38 = PW(0x44);
				if (N(0x3C)) N(0x3C)->TriggerGlobalScript(0xD0, &iStack_38);
				if (thread->HasCallStackRef()) goto Tail;

				fStack_54 = PF(0x7C);
				uStack_50 = PF(0x80);
				uStack_4c = PF(0x84);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x3C)) ((Sprite*)N(0x3C))->SetSpriteSize(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_54 = PF(0x58);
				uStack_50 = PF(0x5C);
				uStack_4c = PF(0x60);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x3C)) N(0x3C)->SetPos(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_68 = PF(0xA0);
				SetPropFloat(N(0x3C), 0x28, fStack_68);

				iStack_38 = PW(0x40);
				if (N(0x44)) N(0x44)->TriggerGlobalScript(0xD0, &iStack_38);
				if (thread->HasCallStackRef()) goto Tail;

				fStack_54 = PF(0x94);
				uStack_50 = PF(0x98);
				uStack_4c = PF(0x9C);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x44)) ((Sprite*)N(0x44))->SetSpriteSize(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_54 = PF(0x70);
				uStack_50 = PF(0x74);
				uStack_4c = PF(0x78);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x44)) N(0x44)->SetPos(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_68 = PF(0xA8);
				SetPropFloat(N(0x44), 0x28, fStack_68);

				iStack_38 = PW(0x4C);
				if (N(0x40)) N(0x40)->TriggerGlobalScript(0xD0, &iStack_38);
				if (thread->HasCallStackRef()) goto Tail;

				fStack_54 = PF(0x88);
				uStack_50 = PF(0x8C);
				uStack_4c = PF(0x90);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x40)) ((Sprite*)N(0x40))->SetSpriteSize(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_54 = PF(0x64);
				uStack_50 = PF(0x68);
				uStack_4c = PF(0x6C);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x40)) N(0x40)->SetPos(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_68 = PF(0xA4);
				SetPropFloat(N(0x40), 0x28, fStack_68);
				GetPropFloat(N(0x40), 0x28, fStack_34);
			}
			else
			{
				iStack_38 = PW(0x44);
				if (N(0x44)) N(0x44)->TriggerGlobalScript(0xD0, &iStack_38);
				if (thread->HasCallStackRef()) goto Tail;
				iStack_38 = PW(0x3C);
				if (N(0x3C)) N(0x3C)->TriggerGlobalScript(0xD0, &iStack_38);
				if (thread->HasCallStackRef()) goto Tail;

				fStack_54 = PF(0x94);
				uStack_50 = PF(0x98);
				uStack_4c = PF(0x9C);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x44)) ((Sprite*)N(0x44))->SetSpriteSize(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_54 = PF(0x70);
				uStack_50 = PF(0x74);
				uStack_4c = PF(0x78);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x44)) N(0x44)->SetPos(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_68 = PF(0xA8);
				SetPropFloat(N(0x44), 0x28, fStack_68);

				iStack_38 = PW(0x40);
				if (N(0x40)) N(0x40)->TriggerGlobalScript(0xD0, &iStack_38);
				if (thread->HasCallStackRef()) goto Tail;

				fStack_54 = PF(0x7C);
				uStack_50 = PF(0x80);
				uStack_4c = PF(0x84);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x3C)) ((Sprite*)N(0x3C))->SetSpriteSize(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_54 = PF(0x58);
				uStack_50 = PF(0x5C);
				uStack_4c = PF(0x60);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x3C)) N(0x3C)->SetPos(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_68 = PF(0xA0);
				SetPropFloat(N(0x3C), 0x28, fStack_68);

				iStack_38 = PW(0x4C);
				if (N(0x44)) N(0x44)->TriggerGlobalScript(0xD0, &iStack_38);
				if (thread->HasCallStackRef()) goto Tail;

				fStack_54 = PF(0x88);
				uStack_50 = PF(0x8C);
				uStack_4c = PF(0x90);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x40)) ((Sprite*)N(0x40))->SetSpriteSize(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_54 = PF(0x64);
				uStack_50 = PF(0x68);
				uStack_4c = PF(0x6C);
				uStack_3c = 0.0f;
				fStack_48 = fStack_54;
				fStack_44 = uStack_50;
				uStack_40 = uStack_4c;
				if (N(0x40)) N(0x40)->SetPos(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

				fStack_68 = PF(0xA4);
				SetPropFloat(N(0x40), 0x28, fStack_68);
				GetPropFloat(N(0x40), 0x28, fStack_34);
			}

			fStack_68 = fStack_34 * 0.5f;
			SetPropFloat(N(0x48), 0x28, fStack_68);
			goto Tail;
		}

		{
			float fVar7 = pf[1] / PF(0xB8);
			pf[0] = fVar7;
			if (fVar7 > 1.0f)
				pf[0] = 1.0f;

			fStack_60 = pf[0];
			fStack_64 = pf[3] * fStack_60;
			fStack_5c = fStack_60 * pf[5];
			fStack_60 = fStack_60 * pf[4];
			fStack_88 = fStack_64 + PF(0x58);
			fStack_84 = fStack_60 + PF(0x5C);
			fStack_80 = fStack_5c + PF(0x60);
			uStack_58 = 0.0f;
			uStack_7c = 0.0f;
			uStack_6c = 0.0f;
			fStack_78 = fStack_88;
			fStack_74 = fStack_84;
			fStack_70 = fStack_80;
			if (N(0x54)) N(0x54)->SetPos(Vector4f(fStack_78, fStack_74, fStack_70, uStack_6c));

			fStack_64 = PF(0x64);
			fStack_60 = PF(0x68);
			fStack_5c = PF(0x6C);
			fVar7 = pf[0];
			fStack_88 = pf[6] * fVar7 + fStack_64;
			fStack_84 = fVar7 * pf[7] + fStack_60;
			uStack_58 = 0.0f;
			fStack_80 = fVar7 * pf[8] + fStack_5c;
			uStack_6c = 0.0f;
			uStack_7c = 0.0f;
			fStack_78 = fStack_88;
			fStack_74 = fStack_84;
			fStack_70 = fStack_80;
			if (N(0x58)) N(0x58)->SetPos(Vector4f(fStack_78, fStack_74, fStack_70, uStack_6c));

			fStack_64 = PF(0x70);
			fStack_60 = PF(0x74);
			fStack_5c = PF(0x78);
			fVar7 = pf[0];
			fStack_88 = pf[9] * fVar7 + fStack_64;
			uStack_58 = 0.0f;
			fStack_84 = fVar7 * pf[10] + fStack_60;
			fStack_80 = fVar7 * pf[0xB] + fStack_5c;
			uStack_6c = 0.0f;
			uStack_7c = 0.0f;
			fStack_78 = fStack_88;
			fStack_74 = fStack_84;
			fStack_70 = fStack_80;
			if (N(0x5C)) N(0x5C)->SetPos(Vector4f(fStack_78, fStack_74, fStack_70, uStack_6c));

			fStack_20 = PF(0x88);
			fStack_1c = PF(0x8C);
			uStack_18 = PF(0x90);
			fStack_30 = PF(0x7C);
			fStack_2c = PF(0x80);
			uStack_28 = PF(0x84);
			fStack_10 = PF(0x88);
			fStack_c = PF(0x8C);
			uStack_8 = PF(0x90);
			uStack_14 = 0.0f;
			fStack_78 = PF(0x88);
			fStack_74 = PF(0x8C);
			fStack_70 = PF(0x90);
			uStack_24 = 0.0f;
			fStack_88 = PF(0x7C);
			fStack_84 = PF(0x80);
			uStack_4 = 0.0f;
			fStack_80 = PF(0x84);
			uStack_6c = 0.0f;
			uStack_7c = 0.0f;
			fStack_48 = fStack_10 - (fStack_78 - fStack_88) * pf[0];
			uStack_58 = 0.0f;
			fStack_44 = PF(0x8C) - (fStack_1c - fStack_2c) * pf[0];
			uStack_40 = 0.0f;
			uStack_3c = 0.0f;
			fStack_64 = fStack_88;
			fStack_60 = fStack_84;
			fStack_5c = fStack_80;
			if (N(0x58)) ((Sprite*)N(0x58))->SetSpriteSize(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));

			float fVar7b = 0.0f;
			if (PW(0xC0) == 0)
			{
				fStack_64 = PF(0x7C);
				fStack_60 = PF(0x80);
				fStack_5c = PF(0x84);
				fStack_10 = PF(0x88);
				fStack_c = PF(0x8C);
				uStack_8 = PF(0x90);
				fStack_78 = PF(0x7C);
				fStack_74 = PF(0x80);
				fStack_70 = PF(0x84);
				uStack_58 = 0.0f;
				fStack_20 = PF(0x7C);
				fStack_1c = PF(0x80);
				uStack_18 = PF(0x84);
				uStack_4 = 0.0f;
				uStack_6c = 0.0f;
				fStack_88 = PF(0x7C);
				fStack_84 = PF(0x80);
				uStack_14 = 0.0f;
				fStack_80 = PF(0x84);
				uStack_7c = 0.0f;
				fStack_44 = (fStack_c - fStack_74) * pf[0] + fStack_60;
				fStack_48 = (PF(0x88) - fStack_88) * pf[0] + fStack_20;
				uStack_24 = 0.0f;
				uStack_40 = 0.0f;
				uStack_3c = 0.0f;
				fStack_30 = fStack_88;
				fStack_2c = fStack_84;
				uStack_28 = fStack_80;
				if (N(0x54)) ((Sprite*)N(0x54))->SetSpriteSize(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));
				if (PW(0xC4) == 0)
				{
					fStack_68 = (PF(0xA4) - PF(0xA0)) * pf[0] + PF(0xA0);
					SetPropFloat(N(0x54), 0x28, fStack_68);
					fVar7b = PF(0xA4) - PF(0xA0);
					goto Lab68E6ED;
				}
			}
			else
			{
				fStack_64 = PF(0x94);
				fStack_60 = PF(0x98);
				fStack_5c = PF(0x9C);
				fStack_10 = PF(0x88);
				fStack_c = PF(0x8C);
				uStack_8 = PF(0x90);
				fStack_78 = PF(0x94);
				fStack_74 = PF(0x98);
				fStack_70 = PF(0x9C);
				uStack_58 = 0.0f;
				fStack_20 = PF(0x94);
				fStack_1c = PF(0x98);
				uStack_18 = PF(0x9C);
				uStack_4 = 0.0f;
				uStack_6c = 0.0f;
				fStack_88 = PF(0x94);
				fStack_84 = PF(0x98);
				uStack_14 = 0.0f;
				fStack_80 = PF(0x9C);
				uStack_7c = 0.0f;
				fStack_44 = (fStack_c - fStack_74) * pf[0] + fStack_60;
				fStack_48 = (PF(0x88) - fStack_88) * pf[0] + fStack_20;
				uStack_24 = 0.0f;
				uStack_40 = 0.0f;
				uStack_3c = 0.0f;
				fStack_30 = fStack_88;
				fStack_2c = fStack_84;
				uStack_28 = fStack_80;
				if (N(0x44)) ((Sprite*)N(0x44))->SetSpriteSize(Vector4f(fStack_48, fStack_44, uStack_40, uStack_3c));
				if (PW(0xC4) == 0)
				{
					fStack_68 = (PF(0xA4) - PF(0xA8)) * pf[0] + PF(0xA8);
					SetPropFloat(N(0x44), 0x28, fStack_68);
					fVar7b = PF(0xA4) - PF(0xA8);
					goto Lab68E6ED;
				}
			}

			goto Common;

		Lab68E6ED:
			fStack_68 = PF(0xA4) - fVar7b * pf[0];
			SetPropFloat(N(0x58), 0x28, fStack_68);
			if (PW(0xC4) == 0)
				goto Done;

		Common:
			fStack_68 = PF(0xA0) * pf[0];
			SetPropFloat(N(0x54), 0x28, fStack_68);
			fStack_68 = PF(0xA4) * pf[0];
			SetPropFloat(N(0x58), 0x28, fStack_68);
			fStack_68 = PF(0xA8) * pf[0];
			SetPropFloat(N(0x5C), 0x28, fStack_68);
			GetPropFloat(N(0x58), 0x28, fStack_34);
			fStack_68 = fStack_34 * 0.5f;
			SetPropFloat(N(0x60), 0x28, fStack_68);
			fStack_68 = pf[0];
			SetPropFloat(N(0x68), 0x28, fStack_68);
			fStack_68 = pf[0];
			SetPropFloat(N(0x6C), 0x28, fStack_68);
		}

	Done:
		pf[1] = Scene::RealTimePassed + pf[1];
	Tail:
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_ammo_bar", "Node", false, true);

		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x10d4, nullptr, 0);
		inst->AddMember(0x10d5, nullptr, 0);
		inst->AddMember(0x10d6, nullptr, 0);
		inst->AddMember(0x10d7, nullptr, 0);
		inst->AddMember(0x10d8, nullptr, 0);
		inst->AddMember(0x10d9, nullptr, 0);
		inst->AddMember(0x10da, nullptr, 0);
		inst->AddMember(0x10db, nullptr, 0);
		inst->AddMember(0x10dc, nullptr, 0);
		inst->AddMember(0x10dd, nullptr, 0);
		inst->AddMember(0x10de, nullptr, 0);
		inst->AddMember(0x10df, nullptr, 0);
		inst->AddMember(0xf1f, nullptr, 0);
		inst->AddMember(0x10e0, nullptr, 0);
		inst->AddMember(0x10e1, nullptr, 0);
		inst->AddMember(0x10e2, nullptr, 0);
		inst->AddMember(0xf03, nullptr, 0);
		inst->AddMember(0xf04, nullptr, 0);
		inst->AddMember(0x10e3, nullptr, 0);
		inst->AddMember(0x10e4, nullptr, 0);
		inst->AddMember(0xf1e, nullptr, 0);
		inst->AddMember(0x10e5, nullptr, 0);
		inst->AddMember(0x10e6, nullptr, 0);
		inst->AddMember(0x10e7, nullptr, 0);
		inst->AddMember(0x10e8, nullptr, 0);
		inst->AddMember(0x10e9, nullptr, 0);
		inst->AddMember(0x10ea, nullptr, 0);
		inst->AddMember(0x10eb, nullptr, 0);
		inst->AddMember(0xef9, nullptr, 0);
		inst->AddMember(0x1077, nullptr, 0);
		inst->AddMember(0xefb, nullptr, 0);
		inst->AddMember(0x10ec, nullptr, 0);
		inst->AddMember(0x10ed, nullptr, 0);
		inst->AddMember(0x10ee, nullptr, 0);
		inst->AddMember(0x10ef, nullptr, 0);
		inst->AddMember(0x10f0, nullptr, 0);
		inst->AddMember(0x10f1, nullptr, 0);

		inst->SetField60(&Handler_68C480);

		inst->AddMethod(0x11E, &Handler_68C4F0, &State_6919B0);
		inst->AddMethod(0x11F, &Handler_68D100, &State_695490);
		inst->AddMethod(0x13A, &Handler_68C480, &State_695490);
		inst->AddMethod(0x13B, &Handler_68C480, &State_68CC60);
		inst->AddMethod(0x13D, &Handler_68C480, &State_695590);
		inst->AddMethod(0x22D, &Handler_68D100, &State_6954E0);
		inst->AddMethod(0x2BE, &Handler_68C480, &State_6954E0);
		inst->AddMethod(0x344, &Handler_68C480, &State_68CED0);
		inst->AddMethod(0x392, &Handler_68D220, &State_6919E0);
		inst->AddMethod(0x396, &Handler_68D220, &State_68D450);
		inst->AddMethod(0x461, &Handler_68C480, &State_695520);
		inst->AddMethod(0x48D, &Handler_68D100, &State_68D1C0);
		inst->AddMethod(0x4B7, &Handler_68C480, &State_68CCA0);
		inst->AddMethod(0x4D4, &Handler_68D100, &State_695CC0);
		inst->AddMethod(0x4D5, &Handler_68D100, &State_695D40);
		inst->AddMethod(0x4D6, &Handler_68D100, &State_695DC0);
		inst->AddMethod(0x4D7, &Handler_68D100, &State_68D1E0);

		inst->AddLocal(&Handler_68C480, nullptr);
		inst->AddLocal(&Handler_68C4F0, nullptr);
		inst->AddLocal(&Handler_68D100, nullptr);
		inst->AddLocal(&Handler_68D220, nullptr);
		inst->AddLocal(&Handler_68D220, nullptr);
		inst->AddLocal(&Handler_68D220, nullptr);
		inst->AddLocal(&Handler_68D220, nullptr);
		inst->AddLocal(&Handler_68D220, nullptr);
		inst->AddLocal(&Handler_68D220, nullptr);
		inst->AddLocal(&Handler_68EE90, nullptr);
		inst->AddLocal(&Handler_68EE90, nullptr);
		inst->AddLocal(&Handler_6955B0, nullptr);

		inst->CalculateSize();

		return inst;
	};
};

HUD_ammo_bar::Create();
