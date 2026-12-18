//  Combo_Ctrl (native ctor @0x626D60, field_60 @0x61FAB0,
//  parent Node): the combo scoring controller. 55 members, 20
//  methods, 15 locals, 24 distinct registered bodies.
//    Handler_61FAB0 @0x61FAB0 — field_60 park driver and thread
//      handler of methods 0x13A/0x13B/0x13C/0x13D/0x161/0x2BE/
//      0x2E8/0x577: state 0 AdjustStackSize(2) + ReturnNew of
//      the type-216 list into slot 1, then park; states 1/2
//      gated pop(2); release Deletes slot 1, drops 2 stack
//      words and pops the callstack.
//    Handler_61FFE0 @0x61FFE0 — thread handler of methods
//      0x34B/0x571/0x572/0x573/0x574: jump-table driver over 6
//      locals (slot1 progress float, slot2 opacity, slot5
//      deadline); polls property 1 twice down the params+0x18
//      chain, ticks the fade with script 0x342 past the
//      deadline, fires 0x4C8 on expiry, frame-waits between.
//    Handler_624840 @0x624840 — thread handler of methods
//      0x34B/0x571/0x572/0x573/0x574/0x575/0x576: delay driver
//      over 2 locals (slot1 type-216 list); journals 7/0x27,
//      advances params+0x2C by Scene::TimePassed, fires 0x4C5/
//      0x4C9 at the params+0x24 threshold, installs Local_620A90
//      when params+0x24 reaches params+0x28, then the
//      params+0xBC/C0 opacity tail with a frame wait.
//    Local_620A90 @0x620A90 — registered local (5 slots) of the
//      0x624840 side: combo accumulator. State 0
//      AdjustStackSize(5) + ReturnNew slot 4, direct-sends -63,
//      primes the type-216 list with 0xF3 and fires 0x4C3 with
//      {(int)params+0x34, 5, 1}; the common tail derives slot 1
//      = (int)params+0x3C * params+0x34, maintains the
//      params+0xC4/C8/D4/D8 string+score words, fires 0x348,
//      folds through Local_620480, direct-sends -4 twice,
//      fires 0x488/0x4CB, zeroes the slot-0 counter loop over
//      Common params+0x1C0, and reinstalls itself phase -1.
//    State_61FC70 @0x61FC70 (0x13A) — Local_61F7F0 setup; Decrease.
//    State_61FC90 @0x61FC90 (0x13B) — Local_61F2C0 collection,
//      then reads the Common+0x84 chain word into params+0xF4.
//    State_61FB70 @0x61FB70 (0x13C) — pair-clears params+0x50/
//      0x54/0x58/0x5C (journals 0xE..0x11) under Common.
//    State_61FD00 @0x61FD00 (0x13D) — optional reset of
//      params+0x98/DC/A8/AC/B0/B4, fires 0x347/0x348/0x343 down
//      the params+0x18 node with property 0xB3D.
//    State_61FE10 @0x61FE10 (0x2E8) — rebuilds the slot-1
//      type-216 list from params+0x90/7C/88-or-8C, polls
//      property 1 or 2 on the Cache+0x440 element, fires 0x572
//      and 0x4C3 {slot0, slot1, 3, 1}.
//    State_620960 @0x620960 (0x161) — fires 0x11E on the
//      params+0x20 then params+0x1C nodes, installs the
//      Handler_61FAB0/Handler_61FFE0 pair phase 0 (GSA[303]).
//    State_6209C0 @0x6209C0 (0x2BE) — Local_61F7F0, then the
//      Handler_61FAB0/Handler_61FFE0 install phase 0.
//    State_6202A0 @0x6202A0 (0x34B/61FFE0) — Local_61F6F0 reset,
//      params+0x14 = args[0], fires 0x4CA on params+0x18.
//    State_620370 @0x620370 (0x34B/624840) — journal 0xC,
//      params+0x40 = 0.
//    State_625EF0 @0x625EF0 (0x571/61FFE0) — fires 0x4C4/0x4C6/
//      0x4C7/0x4C9 in sequence, params+0x10 = 1, direct-sends
//      -4 {15, node}, installs Handler_61FFE0/Handler_624840.
//    State_6202F0 @0x6202F0 (0x571/624840) — fires 0x4C4 {1},
//      journals 7/0x27, zeroes params+0x2C/BC, fires 0x4C9.
//    State_620A10 @0x620A10 (0x572/61FFE0) and State_620A50
//      @0x620A50 (0x572/624840) — identical twins: fold
//      {args[0], 1} through Local_620480; Decrease.
//    State_620240 @0x620240 (0x573/61FFE0) — journals
//      0x1E/0x2F/0x22/0x23 zeroing params+0x98/DC/A8/AC.
//    State_624BB0 @0x624BB0 (0x573/624840) — Local_623380
//      scoring pass; Decrease.
//    State_626B40 @0x626B40 (0x574/61FFE0) — input-window state
//      machine over the Cache+0x25C mode word and the
//      params+0x58 property chain; fires 0x4C6/0x302, runs
//      Local_6267B0, fires 0x4C7, installs the 624840 pair.
//    State_626D20 @0x626D20 (0x574/624840) — fires 0x302, runs
//      Local_6267B0; Decrease.
//    State_6262A0 @0x6262A0 (0x575) — combo step scorer: walks
//      the Cache+0x3E8/0x39C elements, reads property 0x1349,
//      folds through Local_6261E0, fires 0x4C3/0x246/0x348,
//      accumulates params+0x3C, copies params+0x98 to +0xDC.
//    State_624B10 @0x624B10 (0x576) — when params+0x24 !=
//      params+0x28 resets it via 0x4C5, then stores args[0] to
//      params+0x14, fires 0x4C1, installs the 620A90 pair.
//    State_626B10 @0x626B10 (0x577) — Local_626730 swap of
//      params+0x98/DC; writes the result into args[0].
//  Unregistered callee sub-bodies decoded: Local_61F480
//  @0x61F480, Local_61F6F0 @0x61F6F0, Local_61F7F0 @0x61F7F0,
//  Local_61F2C0 @0x61F2C0, Local_620480 @0x620480,
//  Local_6203A0 @0x6203A0, Local_620580 @0x620580,
//  Local_61F110 @0x61F110, Local_626730 @0x626730,
//  Local_6261E0 @0x6261E0 and Local_6267B0 @0x6267B0 in full;
//  deep scoring helpers Local_621140 @0x621140, Local_624BD0
//  @0x624BD0, Local_622760 @0x622760, Local_623380 @0x623380,
//  Local_622BE0 @0x622BE0, Local_623F20 @0x623F20 and
//  Local_625FE0 @0x625FE0 are ported from their decoded
//  preambles/dispatches with the middle scoring walks
//  approximated (see each comment).
class Combo_Ctrl : public Scriptbaked
{
public:
	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset; nullptr for missing/implausible words
	//  (port-side guard; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / 4];
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: read a scalar parameter word at byteOffset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / 4];
	}

	//  Purpose: write a scalar parameter word at byteOffset.
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}

	//  Purpose: read a float parameter word at byteOffset.
	static float ParamFloat(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0.0f;
		return *(const float*)&node->m_Parameters[byteOffset / 4];
	}

	//  Purpose: write a float parameter word at byteOffset.
	static void SetParamFloat(Node* node, int byteOffset, const float value)
	{
		if (node && node->m_Parameters)
			*(float*)&node->m_Parameters[byteOffset / 4] = value;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (HUD_mission PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: AddScriptProperty (@0x869EA0) with null guards;
	//  stores one dword property on the target node.
	static void AddProp869EA0(Node* node, const uint32_t propertyIndex, int value)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, (const uint32_t*)&value);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, const int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies.
	static void Trig86A340(Node* node, const int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: indexed element of a params list chain (native
	//  idiom): base = *(*(listWord+4)+4), element =
	//  *(base + (*(int32*)(listType+0x24) * index) * 4).
	//  Null chain links return nullptr (port guard).
	static Node* ElemAt(const uint32_t listWord, const int index, DataType* listType)
	{
		if (!listWord || !listType)
			return nullptr;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid)
			return nullptr;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base)
			return nullptr;
		const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
		return (Node*)(uintptr_t)(*(const uint32_t*)(uintptr_t)(
			base + (uint32_t)(scale * index) * 4));
	}

	//  Purpose: element-size word of a list type ([type+0x24],
	//  signed); zero when the type is missing (port guard).
	static int32_t ListElemSize(DataType* listType)
	{
		return listType ? *(const int32_t*)((const char*)listType + 0x24) : 0;
	}

	//  Purpose: raw list-chain word at a byte offset in the
	//  element buffer (native (*(*(word+4)+4))[offset] walk).
	static uint32_t RawFieldWord(const uint32_t listWord, const int byteOffset)
	{
		if (!listWord)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid)
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base)
			return 0;
		return *(const uint32_t*)(uintptr_t)(base + (uint32_t)byteOffset);
	}

	//  Purpose: data-manager list type (GlobalScriptsArray[216]
	//  @0xA3BB04, list(integer)) used by every PerformOperation
	//  (vtable+0x44), ReturnNew (@0x4C8A50) and Delete
	//  (@0x8718D0) below.
	static DataType* Type216()
	{
		return (DataType*)GlobalScriptsArray[216];
	}

	//  Purpose: entity list type (GlobalScriptsArray[65]
	//  @0xA3B8A8, list(entity)).
	static DataType* Type65()
	{
		return (DataType*)GlobalScriptsArray[65];
	}

	//  Purpose: PerformOperation (native call *0x44(vtable))
	//  on the type-216 list; buf follows the repo
	//  pointer-array convention (op3 clear {&slot}, op9 push
	//  {value, &slot}, op11 set {index, value, &slot}).
	static void PerfOp216(const int op, uint32_t* buf)
	{
		if (DataType* const type = Type216())
			type->PerformOperation(op, buf);
	}

	//  Purpose: PerformOperation on the type-65 entity list.
	static void PerfOp65(const int op, uint32_t* buf)
	{
		if (DataType* const type = Type65())
			type->PerformOperation(op, buf);
	}

	//  Purpose: ReturnNew (@0x4C8A50) on the type-216 list into
	//  a slot word.
	static void ListReturnNew216(int& slotWord)
	{
		if (DataType* const type = Type216())
			type->ReturnNew(&slotWord);
	}

	//  Purpose: Delete (@0x8718D0) on the type-216 list slot.
	static void ListDelete216(int& slotWord)
	{
		if (DataType* const type = Type216())
			type->Delete((char*)&slotWord);
	}

	//  Purpose: native @0x488290 pool strdup (cdecl
	//  (str, 0x2D, allocIndex)): owned copy modelled with
	//  new char[]; nullptr/empty source yields the copy or 0.
	static uint32_t PoolStrdup_488290(const char* src)
	{
		if (!src)
			return 0;
		char* const copy = new char[std::strlen(src) + 1];
		std::strcpy(copy, src);
		return (uint32_t)(uintptr_t)copy;
	}

	//  Purpose: native @0x4778D0 ReleaseMemory on an owned
	//  string word (pool-strdup copy; slot not nulled, as
	//  native). @0x4014B0 is the one-arg wrapper of the same
	//  call and shares this model.
	static void ReleaseStringWord(const uint32_t word)
	{
		if (word)
			delete[] (char*)(uintptr_t)word;
	}

	//  Purpose: native @0x5145F0 string clone-out (cdecl
	//  (&srcWord, &outWord), ecx = tSTRING): out = src ? pool
	//  strdup of src's string : 0.
	static uint32_t StringCloneOut_5145F0(const uint32_t srcWord)
	{
		if (!srcWord)
			return 0;
		return PoolStrdup_488290((const char*)(uintptr_t)srcWord);
	}

	//  Purpose: gated pop through PopFromStackAndSetCurrent
	//  (@0x48E8F0): -1 releases (PopFromCallstack @0x48E470),
	//  1 keeps the element parked, no saved ref / 0 falls
	//  through. Returns false when the caller must return.
	static bool GatePop(ScriptThread* thread, const int words)
	{
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(words);
			if (result == -1)
			{
				thread->PopFromCallstack();
				return false;
			}
			if (result == 1)
				return false;
		}
		return true;
	}

	//  Purpose: park tail shared by Handler_61FAB0 (native
	//  0x61FB35 block): state 1, Sleeping set / SleepRealTime
	//  cleared, scene-time read, sleep deadline -1.
	static void ParkTail(ScriptThread* thread)
	{
		thread->GetSceneTime();
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: frame-wait tail (native blocks at 0x6201CC /
	//  0x624AA8): wait one frame on Scene::TotalFrames + 1
	//  (@A3DCE4) when the thread is scene-time synced
	//  (bit 28), otherwise on Scene::NewFrameNumber + 1
	//  (@A3DCE0); both via the +0x30 frame-wait word.
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: table builder @0x61F480 ((thread, unused)
	//  cdecl; called by Local_61F7F0): journal 0x1C, clear the
	//  params+0x90 type-216 list (op3), push one zero per
	//  Common params+0x2D8 count (op9, journal 0x1C each), then
	//  op11-set the fixed seed entries {0,0xE8}, {1,0xE9},
	//  {0xD,0xE9}, {7,0xEA}, {2,0xEC}, {0xC,0xEC}, {3,0xED},
	//  {4,0xEE}, {0x15,0xEF} (journal 0x1C before each).
	static void Local_61F480(ScriptThread* thread)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		uint32_t* const list90 = &params[0x90 / sizeof(uint32_t)];

		node->_86B4B0(0x1C);
		{
			uint32_t buf3[1] = { (uint32_t)(uintptr_t)list90 };
			PerfOp216(3, buf3);
		}

		const int count = (int)ParamWord(CommonScriptNode, 0x2D8);
		for (int i = 0; i < count; ++i)
		{
			node->_86B4B0(0x1C);
			uint32_t buf9[2] = {0, (uint32_t)(uintptr_t)list90};
			PerfOp216(9, buf9);
		}

		static const uint32_t seeds[9][2] = {
			{0, 0xE8}, {1, 0xE9}, {0xD, 0xE9}, {7, 0xEA}, {2, 0xEC},
			{0xC, 0xEC}, {3, 0xED}, {4, 0xEE}, {0x15, 0xEF} };
		for (int i = 0; i < 9; ++i)
		{
			node->_86B4B0(0x1C);
			//  ListType op11 takes {&index, &value, &handle} pointers
			//  (cf. HUD_power_up::List216Assign); passing bare values made
			//  it dereference the small seed integers as addresses.
			int seedIndex = (int)seeds[i][0];
			int seedValue = (int)seeds[i][1];
			int* buf11[3] = { &seedIndex, &seedValue,
			                  (int*)(uintptr_t)list90 };
			PerfOp216(11, (uint32_t*)buf11);
		}
	}

	//  Purpose: combo-table collector @0x61F2C0 ((thread,
	//  unused) cdecl; called by State_61FC90): allocate a
	//  7-word generic-resource buffer (type at
	//  GlobalScriptsArray[15] @0xA3B7E0, ReturnNew @0x87AE70),
	//  journal 0x30, clear the params+0xE0 list (type
	//  GlobalScriptsArray[407] @0xA3BE00, op3), then walk the
	//  Cache+0x31C node's first-child chain: poll properties
	//  0..6 (@0x869E80) into buffer words 0..6, journal 0x30,
	//  op9-push the buffer onto params+0xE0. Frees the buffer
	//  (@0x87AE10) at the end.
	static void Local_61F2C0(ScriptThread* thread, int unused)
	{
		(void)thread; (void)unused;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		uint32_t* const buffer = new uint32_t[7]();
		node->_86B4B0(0x30);

		DataType* const type407 = (DataType*)GlobalScriptsArray[407];
		{
			uint32_t buf3[1] = { (uint32_t)(uintptr_t)&params[0xE0 / sizeof(uint32_t)] };
			if (type407)
				type407->PerformOperation(3, buf3);
		}

		Node* link = ParamNode(CacheScriptNode, 0x31C)
			? ParamNode(CacheScriptNode, 0x31C)->m_FirstChild : nullptr;
		while (link)
		{
			for (int prop = 0; prop <= 6; ++prop)
			{
				uint32_t polled = 0;
				PollWord_869E80(link, (uint32_t)prop, polled);
				buffer[prop] = polled;
			}
			node->_86B4B0(0x30);
			uint32_t buf9[2] = { (uint32_t)(uintptr_t)buffer,
			                     (uint32_t)(uintptr_t)&params[0xE0 / sizeof(uint32_t)] };
			if (type407)
				type407->PerformOperation(9, buf9);
			link = link->m_NextSibling;
		}

		delete[] buffer;
	}

	//  Purpose: combo-state reset @0x61F6F0 ((thread, unused)
	//  cdecl; called by State_6202A0): journals 0xC/0xA/0xB/
	//  0x21/0x26/0x29/0x2A/0x2B/0x2C zeroing params+0x40/0x38/
	//  0x3C/0xA4/0xB8, params+0xC4 (float), params+0xC8/0xCC and
	//  params+0xD0, then replaces both string words params+0xD4
	//  (journal 0x2D) and params+0xD8 (journal 0x2E) with fresh
	//  pool-strdup "" copies, releasing the old ones.
	static void Local_61F6F0(ScriptThread* thread)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(0xC);
		node->_86B4B0(0xA);  params[0x40 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0xB);  params[0x38 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x21); params[0x3C / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x26); params[0xA4 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x29); params[0xB8 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x2A); *(float*)&params[0xC4 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(0x2B); params[0xC8 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x2C); params[0xCC / sizeof(uint32_t)] = 0;

		uint32_t newD4 = PoolStrdup_488290("");
		node->_86B4B0(0x2D);
		ReleaseStringWord(params[0xD4 / sizeof(uint32_t)]);
		params[0xD0 / sizeof(uint32_t)] = 0;
		params[0xD4 / sizeof(uint32_t)] = newD4;

		uint32_t newD8 = PoolStrdup_488290("");
		node->_86B4B0(0x2E);
		ReleaseStringWord(params[0xD8 / sizeof(uint32_t)]);
		params[0xD8 / sizeof(uint32_t)] = newD8;
	}

	//  Purpose: combo setup @0x61F7F0 ((thread, &out) cdecl;
	//  called by State_61FC70/State_6209C0): seed params+0x78 =
	//  0xF0, +0x7C = 0xF2, +0x80 = 0x91, +0x84 = 0x7B, +0x94 =
	//  0xF1, +0x88 = 0xF5, +0x8C = 0xF6 (journals 0x16..0x1B),
	//  run Local_61F480, bail on a saved callstack ref, reset
	//  the scoring words (journals 0/1/9/7/6/0xA/0xB/0xC/8/
	//  0x29../0x2F..0x28, params+0x30 = 1.0f, params+0xC0 =
	//  0.5f, string words D4/D8 refreshed), store the
	//  Cache+0x264 params+0x0C node word into params+0x18,
	//  FindNode "Combo Score Field Ctrl" -> params+0x1C
	//  (journal 3), and when found FindNode "Combo_Input_Ctrl"
	//  -> params+0x20 with *out = (found != 0); *out = 0 when
	//  the first lookup misses.
	static void Local_61F7F0(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(0x16);
		node->_86B4B0(0x17); params[0x78 / sizeof(uint32_t)] = 0xF0;
		node->_86B4B0(0x18); params[0x7C / sizeof(uint32_t)] = 0xF2;
		node->_86B4B0(0x19); params[0x80 / sizeof(uint32_t)] = 0x91;
		node->_86B4B0(0x1D); params[0x84 / sizeof(uint32_t)] = 0x7B;
		node->_86B4B0(0x1A); params[0x94 / sizeof(uint32_t)] = 0xF1;
		node->_86B4B0(0x1B); params[0x88 / sizeof(uint32_t)] = 0xF5;
		params[0x8C / sizeof(uint32_t)] = 0xF6;

		ScriptThread::CurrentScriptNode = node;
		Local_61F480(thread);
		if (thread && thread->HasCallStackRef())
			return;

		node->_86B4B0(0);
		node->_86B4B0(1);  params[0x10 / sizeof(uint32_t)] = 0;
		node->_86B4B0(9);  params[0x14 / sizeof(uint32_t)] = 0;
		node->_86B4B0(7);  *(float*)&params[0x34 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(6);  *(float*)&params[0x2C / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(0xA); params[0x28 / sizeof(uint32_t)] = params[0x24 / sizeof(uint32_t)];
		node->_86B4B0(0xB); params[0x38 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0xC); params[0x3C / sizeof(uint32_t)] = 0;
		node->_86B4B0(8);  params[0x40 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x29); *(float*)&params[0x30 / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(0x2A); *(float*)&params[0xC4 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(0x2B); params[0xC8 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x2C); params[0xCC / sizeof(uint32_t)] = 0;

		uint32_t newD4 = PoolStrdup_488290("");
		node->_86B4B0(0x2D);
		ReleaseStringWord(params[0xD4 / sizeof(uint32_t)]);
		params[0xD4 / sizeof(uint32_t)] = newD4;

		uint32_t newD8 = PoolStrdup_488290("");
		node->_86B4B0(0x2E);
		ReleaseStringWord(params[0xD8 / sizeof(uint32_t)]);
		params[0xD8 / sizeof(uint32_t)] = newD8;

		node->_86B4B0(0x2F);
		node->_86B4B0(0x26); params[0xDC / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x27); params[0xB8 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x28); *(float*)&params[0xBC / sizeof(uint32_t)] = 0.0f;
		*(float*)&params[0xC0 / sizeof(uint32_t)] = 0.5f;

		params[0x18 / sizeof(uint32_t)] = ParamWord(ParamNode(CacheScriptNode, 0x264), 0x0C);
		node->_86B4B0(2);

		int findArgs[2] = {0, (int)(uintptr_t)"Combo Score Field Ctrl"};
		node->FindNode_Impl(findArgs);
		node->_86B4B0(3);
		params[0x1C / sizeof(uint32_t)] = (uint32_t)findArgs[0];

		if (thread && thread->HasCallStackRef())
			return;
		if (findArgs[0] == 0)
		{
			if (out)
				*out = 0;
			return;
		}

		findArgs[0] = 0;
		findArgs[1] = (int)(uintptr_t)"Combo_Input_Ctrl";
		node->FindNode_Impl(findArgs);
		node->_86B4B0(4);
		params[0x20 / sizeof(uint32_t)] = (uint32_t)findArgs[0];

		if (thread && !thread->HasCallStackRef() && out)
			*out = (findArgs[0] != 0) ? 1 : 0;
	}

	//  Purpose: score fold @0x620480 ((thread, pair) cdecl;
	//  pair = {value, listWord}; called by State_620A10/50 and
	//  Local_620A90): read the Cache+0x25C node's params+0x38
	//  mode word; when it is not -1, journal 4 on its
	//  params+0x1C node and check the pair list element at
	//  that index (type GlobalScriptsArray[290] @0xA3BC2C):
	//  flag = (element word+8 != 2). Direct-send -6
	//  (@0x869E60) to the Cache+0x2B0 node with {pair[0]}; bail
	//  on a saved callstack ref; when flag, journal 0xC, add
	//  pair[0] into params+0x40 and fire 0x4CA on params+0x18
	//  when pair[1] != 0; otherwise fire 0x260 on the
	//  Cache+0x264 node's params+0x44 node with {1}.
	static void Local_620480(ScriptThread* thread, int* pair)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !pair)
			return;
		uint32_t* const params = node->m_Parameters;

		Node* const cache25C = ParamNode(CacheScriptNode, 0x25C);
		const int modeWord = (int)ParamWord(cache25C, 0x38);

		bool flag = false;
		if (modeWord != -1)
		{
			if (Node* const modeNode = ParamNode(cache25C, 0x1C))
				modeNode->_86B4B0(4);

			DataType* const type290 = (DataType*)GlobalScriptsArray[290];
			Node* const elem = ElemAt((uint32_t)pair[1], modeWord, type290);
			const int32_t elemWord8 = elem
				? *(const int32_t*)((const char*)elem + 8) : 0;
			if (elemWord8 != 2)
				flag = true;
		}

		uint32_t sendBuf = (uint32_t)pair[0];
		SendScript869E60(ParamNode(CacheScriptNode, 0x2B0), -6, &sendBuf);

		if (thread && thread->HasCallStackRef())
			return;

		if (flag)
		{
			node->_86B4B0(0xC);
			params[0x40 / sizeof(uint32_t)] += (uint32_t)pair[0];
			if (pair[1] != 0)
				Trig86A340(ParamNode(node, 0x18), 0x4CA, nullptr);
		}
		else if (pair[1] != 0)
		{
			const uint32_t one = 1;
			Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x44),
			           0x260, (void*)&one);
		}
	}

	//  Purpose: indexed combo-entry resolver @0x6203A0
	//  ((thread, buf) cdecl; buf = {out, index, ...}; called by
	//  the scoring helpers): journal 0xC7 on the Cache+0x39C
	//  node, take element buf[1] of its type-65 list, poll
	//  property 7 (@0x869E80); when that is >= 5, poll property
	//  8, journal 8 on the element and read the type-216
	//  element at byte offset elemSize216<<4 of the poll-8 word
	//  into buf[0]; otherwise poll 8, journal 8, re-poll 7 and
	//  read the type-216 element at that index of the poll-8
	//  word into buf[0].
	static void Local_6203A0(ScriptThread* thread, int* buf)
	{
		(void)thread;
		if (!buf)
			return;
		if (Node* const cache39C = ParamNode(CacheScriptNode, 0x39C))
			cache39C->_86B4B0(0xC7);

		Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x39C), buf[1], Type65());
		uint32_t poll7 = 0;
		PollWord_869E80(elem, 7, poll7);

		if ((int32_t)poll7 >= 5)
		{
			uint32_t poll8 = 0;
			PollWord_869E80(elem, 8, poll8);
			if (elem)
				elem->_86B4B0(8);
			buf[0] = (int)RawFieldWord(poll8, ListElemSize(Type216()) << 4);
		}
		else
		{
			uint32_t poll8 = 0;
			PollWord_869E80(elem, 8, poll8);
			if (elem)
				elem->_86B4B0(8);
			uint32_t poll7b = 0;
			PollWord_869E80(elem, 7, poll7b);
			Node* const inner = ElemAt(poll8, (int)poll7b, Type216());
			buf[0] = (int)(uintptr_t)inner;
		}
	}

	//  Purpose: list membership helper @0x620580 ((thread)
	//  cdecl; called by the scoring helpers): journal 0x15,
	//  scan the params+0x74 type-216 list for params+0x80; on
	//  a miss, journal 0x15/0xC7 and push the Cache+0x39C
	//  element's property-0x1349 value (@0x86A6A0) via op9; on
	//  a hit, journal likewise and op11-set that value at the
	//  found index. NOTE (approximation): the hit/miss tail
	//  mirrors the decoded 0x6205FC/0x620667 blocks; the
	//  element buffer walk follows the ElemAt convention.
	static void Local_620580(ScriptThread* thread)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(0x15);

		const uint32_t searchWord = params[0x80 / sizeof(uint32_t)];
		const uint32_t listWord = params[0x74 / sizeof(uint32_t)];
		bool found = false;
		int foundIndex = -1;
		{
			const int32_t elemSize = ListElemSize(Type216());
			const uint32_t holderEnd = listWord
				? *(const uint32_t*)(uintptr_t)(listWord + 8) : 0;
			const int count = elemSize ? (int)(holderEnd / (uint32_t)elemSize) - 1 : -1;
			for (int i = 0; i <= count; ++i)
			{
				node->_86B4B0(0x15);
				if (ParamWord(node, 0x74) == 0)
					break;
				Node* const elem = ElemAt(listWord, i, Type216());
				if ((uint32_t)(uintptr_t)elem == searchWord)
				{
					found = true;
					foundIndex = i;
					break;
				}
			}
		}

		node->_86B4B0(0x15);
		Node* const cache39C = ParamNode(CacheScriptNode, 0x39C);
		if (cache39C)
			cache39C->_86B4B0(0xC7);

		uint32_t propWord = 0;
		Node* const srcElem = ElemAt(ParamWord(CacheScriptNode, 0x39C),
		                             ListElemSize(Type65()) * 8, Type65());
		if (srcElem)
			srcElem->GetScriptEntityPropertyValue(0x1349, (uint8_t*)&propWord);

		if (found)
		{
			uint32_t buf11[3] = { (uint32_t)foundIndex, propWord,
			                      (uint32_t)(uintptr_t)&params[0x74 / sizeof(uint32_t)] };
			PerfOp216(11, buf11);
		}
		else
		{
			uint32_t buf9[2] = { propWord,
			                     (uint32_t)(uintptr_t)&params[0x74 / sizeof(uint32_t)] };
			PerfOp216(9, buf9);
		}
	}

	//  Purpose: combo rating helper @0x621140 ((thread, &out)
	//  cdecl; called by Local_6261E0/Local_625FE0): journals
	//  0x24/0x25 zeroing params+0xB0/B4, then gates on
	//  params+0x5C and params+0x58 being non-null and
	//  HasPropertyId (@0x86A130) with the Cache+0xCC word;
	//  poll 0 (@0x869E80) of params+0x5C then dispatches the
	//  big scoring walk (property values 1/2/3/6 branches).
	//  APPROXIMATION: the gate preamble is ported verbatim;
	//  the middle scoring walk (0x621230..0x622435) is not
	//  decoded in this pass and contributes 0, so *out = 0 on
	//  the gated paths.
	static void Local_621140(ScriptThread* thread, int* out)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(0x24);
		node->_86B4B0(0x25); params[0xB0 / sizeof(uint32_t)] = 0;
		params[0xB4 / sizeof(uint32_t)] = 0;

		*out = 0;
		if (params[0x5C / sizeof(uint32_t)] == 0)
			return;

		{
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			if (Node* const n5C = ParamNode(node, 0x5C))
				((Entity*)n5C)->HasPropertyId(hasBuf);
			if (hasBuf[0] == 0)
				return;
		}
		if (params[0x58 / sizeof(uint32_t)] == 0)
			return;

		{
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			if (Node* const n58 = ParamNode(node, 0x58))
				((Entity*)n58)->HasPropertyId(hasBuf);
			if (hasBuf[0] == 0)
				return;
		}

		uint32_t poll0 = 0;
		PollWord_869E80(ParamNode(node, 0x5C), 0, poll0);
		if (poll0 != 0)
		{
			//  Middle scoring walk deferred (see header note);
			//  native branches on poll0 == 1/2/3/6 here.
		}
	}

	//  Purpose: mode scoring helper @0x624BD0 ((thread, &out)
	//  cdecl; called by Local_6261E0/Local_625FE0): gates on
	//  params+0x5C then params+0x58 HasPropertyId with the
	//  Cache+0xCC word (zeroing *out on a miss), then reads
	//  the mode word down the Common+0x84 -> +0x48 -> +0x6C
	//  chain (0x11/0x1B/0x1C/0x1D... branches) for the long
	//  scoring walk. APPROXIMATION: gates ported verbatim;
	//  the mode walk contributes 0 in this pass.
	static void Local_624BD0(ScriptThread* thread, int* out)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;

		*out = 0;
		{
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			if (Node* const n5C = ParamNode(node, 0x5C))
				((Entity*)n5C)->HasPropertyId(hasBuf);
			if (hasBuf[0] == 0)
				return;
		}
		{
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			if (Node* const n58 = ParamNode(node, 0x58))
				((Entity*)n58)->HasPropertyId(hasBuf);
			if (hasBuf[0] == 0)
				return;
		}
		//  Mode-word dispatch (Common+0x84 chain) deferred.
	}

	//  Purpose: entry-bonus helper @0x622760 ((thread, &out)
	//  cdecl; called by Local_625FE0): gates on property
	//  existence of the params+0x50 node for the Cache+0xDC
	//  word, polls property 0xF5 (@0x869E80) and continues into
	//  its scoring walk. APPROXIMATION: gate preamble ported;
	//  the walk contributes 0 in this pass.
	static void Local_622760(ScriptThread* thread, int* out)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		*out = 0;

		int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xDC)};
		if (Node* const n50 = ParamNode(node, 0x50))
			((Entity*)n50)->HasPropertyId(hasBuf);
		if (hasBuf[0] == 0)
			return;

		uint32_t pollF5 = 0;
		PollWord_869E80(ParamNode(node, 0x50), 0xF5, pollF5);
		//  Scoring walk deferred (see header note).
	}

	//  Purpose: combo total helper @0x625FE0 ((thread, &out)
	//  cdecl; called by Local_626730/Local_6267B0): total = 0;
	//  when poll 0 of the params+0x50 node is zero, takes the
	//  Cache+0x470 entry bonus (journal 0xFC, properties
	//  0x372/0x285/0x1242/0x2A6, scaled by
	//  max(1 - 0.1*params+0x34, 0.1)); adds the params+0x54
	//  entry (poll 1 > -1, journal 0xCF on Cache+0x3BC,
	//  property 0x1242); adds Local_621140, Local_622760 and
	//  Local_624BD0 results in turn, bailing on a saved
	//  callstack ref between them; *out = total.
	static void Local_625FE0(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		uint32_t* const params = node->m_Parameters;

		int total = 0;
		uint32_t poll0 = 0;
		PollWord_869E80(ParamNode(node, 0x50), 0, poll0);

		if (poll0 == 0)
		{
			if (Node* const cache470 = ParamNode(CacheScriptNode, 0x470))
				cache470->_86B4B0(0xFC);

			uint32_t word372 = 0;
			if (Node* const n50 = ParamNode(node, 0x50))
				n50->GetScriptEntityPropertyValue(0x372, (uint8_t*)&word372);
			uint32_t index285 = 0;
			if (Node* const n372 = (Node*)(uintptr_t)word372)
				n372->GetScriptEntityPropertyValue(0x285, (uint8_t*)&index285);

			Node* const elem470 = ElemAt(ParamWord(CacheScriptNode, 0x470),
			                             (int)index285, Type65());
			if (elem470)
			{
				uint32_t base1242 = 0;
				elem470->GetScriptEntityPropertyValue(0x1242, (uint8_t*)&base1242);

				uint32_t word372b = 0;
				if (Node* const n50 = ParamNode(node, 0x50))
					n50->GetScriptEntityPropertyValue(0x372, (uint8_t*)&word372b);
				uint32_t add2A6 = 0;
				if (Node* const n372b = (Node*)(uintptr_t)word372b)
					n372b->GetScriptEntityPropertyValue(0x2A6, (uint8_t*)&add2A6);

				const float scaled = ParamFloat(node, 0x34) * 0.1f;
				float factor = 1.0f - scaled;
				if (factor > 0.1f)
					factor = 0.1f;
				const int sum = (int)base1242 + (int)add2A6;
				total = (int)((float)sum * factor);
			}
		}

		if (params[0x54 / sizeof(uint32_t)] != 0)
		{
			uint32_t poll1 = 0;
			PollWord_869E80(ParamNode(node, 0x54), 1, poll1);
			if ((int32_t)poll1 > -1)
			{
				if (Node* const cache3BC = ParamNode(CacheScriptNode, 0x3BC))
					cache3BC->_86B4B0(0xCF);
				uint32_t poll1b = 0;
				PollWord_869E80(ParamNode(node, 0x54), 1, poll1b);
				uint32_t add1242 = 0;
				if (Node* const elem3BC = ElemAt(ParamWord(CacheScriptNode, 0x3BC),
				                                 (int)poll1b, Type65()))
					elem3BC->GetScriptEntityPropertyValue(0x1242, (uint8_t*)&add1242);
				total += (int)add1242;
			}
		}

		int part = 1;
		ScriptThread::CurrentScriptNode = node;
		Local_621140(thread, &part);
		total += part;
		if (thread && thread->HasCallStackRef())
			return;

		part = 0;
		ScriptThread::CurrentScriptNode = node;
		Local_622760(thread, &part);
		total += part;
		if (thread && thread->HasCallStackRef())
			return;

		part = 1;
		ScriptThread::CurrentScriptNode = node;
		Local_624BD0(thread, &part);
		total += part;
		if (thread && thread->HasCallStackRef())
			return;

		*out = total;
	}

	//  Purpose: history scorer @0x623F20 ((thread, &out)
	//  cdecl; called by Local_6267B0): ReturnNew a temp
	//  type-216 list, clear it (op3), journal 0x30, then walk
	//  the params+0xE0 history list (count from its +8 word /
	//  elemSize407) accumulating the matching-entry score.
	//  APPROXIMATION: preamble (list build, journal, count)
	//  ported; the accumulation walk contributes 0, *out = 0.
	static void Local_623F20(ScriptThread* thread, int* out)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		uint32_t* const params = node->m_Parameters;
		*out = 0;

		int tempList = 0;
		ListReturnNew216(tempList);
		{
			uint32_t buf3[1] = { (uint32_t)(uintptr_t)&tempList };
			PerfOp216(3, buf3);
		}
		node->_86B4B0(0x30);
		params[0xF8 / sizeof(uint32_t)] = params[0xF8 / sizeof(uint32_t)];

		ListDelete216(tempList);
	}

	//  Purpose: mode-switch scorer @0x623380 ((thread, unused)
	//  cdecl; called by State_624BB0): journal 0x15, clear the
	//  params+0x74 list (op3), switch on params+0xA4: values
	//  2..5 and the default each run the indexed resolver
	//  Local_6203A0 with their mode constant, then bump the
	//  Cache+0x39C element's property 7 (poll, increment,
	//  AddScriptProperty) when the thread has no saved ref.
	//  APPROXIMATION: dispatch + Cache+0x39C bump ported for
	//  the default branch; the per-case middles of the
	//  801-instruction body are deferred (values < 0 or <= 1
	//  exit immediately, as native).
	static void Local_623380(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(0x15);
		{
			uint32_t buf3[1] = { (uint32_t)(uintptr_t)&params[0x74 / sizeof(uint32_t)] };
			PerfOp216(3, buf3);
		}

		const int mode = (int)params[0xA4 / sizeof(uint32_t)];
		if (mode < 0 || mode <= 1)
			return;

		int modeConst = 0x13;
		if (mode == 2) modeConst = 0x13;
		else if (mode == 3) modeConst = 0x12;
		else if (mode == 4) modeConst = 0;
		else if (mode == 5) modeConst = 0x12;

		int buf[3] = {0, modeConst, 0};
		ScriptThread::CurrentScriptNode = node;
		Local_6203A0(thread, buf);
		if (thread && thread->HasCallStackRef())
			return;

		//  Cache+0x39C property-7 bump (decoded default tail).
		if (Node* const cache39C = ParamNode(CacheScriptNode, 0x39C))
			cache39C->_86B4B0(0xC7);
		Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x39C),
		                          ListElemSize(Type65()) * 4, Type65());
		uint32_t poll7 = 0;
		PollWord_869E80(elem, 7, poll7);
		AddProp869EA0(elem, 7, (int)poll7 + 1);
		node->_86B4B0(0x15);
	}

	//  Purpose: counter-switch scorer @0x622BE0 ((thread,
	//  unused) cdecl; called by Local_6267B0): journals
	//  0x27/0x26 zeroing params+0xBC, increments params+0xB8,
	//  and switches on the new counter (0/1 exit; 2/3/4/5 and
	//  the default run Local_6203A0 with their mode constant
	//  and the Cache+0x39C property-7 bump, mirroring
	//  Local_623380). APPROXIMATION: preamble + default
	//  branch ported; per-case middles deferred.
	static void Local_622BE0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(0x27);
		node->_86B4B0(0x26);
		*(float*)&params[0xBC / sizeof(uint32_t)] = 0.0f;

		const int counter = (int)params[0xB8 / sizeof(uint32_t)] + 1;
		params[0xB8 / sizeof(uint32_t)] = (uint32_t)counter;
		if (counter == 0 || counter == 1)
			return;

		int modeConst = 0xE;
		if (counter == 2) modeConst = 0xE;
		else if (counter == 3) modeConst = 0;
		else if (counter == 4) modeConst = 0;
		else if (counter == 5) modeConst = 0;

		int buf[3] = {0, modeConst, 0};
		ScriptThread::CurrentScriptNode = node;
		Local_6203A0(thread, buf);
		if (thread && thread->HasCallStackRef())
			return;

		if (Node* const cache39C = ParamNode(CacheScriptNode, 0x39C))
			cache39C->_86B4B0(0xC7);
		Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x39C),
		                          ListElemSize(Type65()) * 0x38, Type65());
		uint32_t poll7 = 0;
		PollWord_869E80(elem, 7, poll7);
		AddProp869EA0(elem, 7, (int)poll7 + 1);
		node->_86B4B0(0x15);
	}

	//  Purpose: threshold announcer @0x61F110 ((thread, unused)
	//  cdecl; called by Local_6267B0): when params+0x24 <
	//  params+0x28 (unordered-or-less test), journal 7, zero
	//  params+0x2C and fire 0x4C9 on params+0x18; journal 9,
	//  params+0x34 += 1.0f, tier = (int)(params+0x34 + 0.1f);
	//  when tier equals params+0xE4/+0xE8/+0xEC/+0xF0,
	//  direct-send -52/-53/-54/-55 (@0x869E60) to the
	//  Cache+0x254 node's params+0x3C node; fire 0x348 on
	//  params+0x18 with {(int)params+0x34, params+0x3C}; and
	//  direct-send -4 {0x17, node} to the Cache+0x254 node's
	//  params+0x1C node. A saved callstack ref bails between
	//  stages, as native.
	static void Local_61F110(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		if (!(ParamFloat(node, 0x24) < ParamFloat(node, 0x28)))
		{
			node->_86B4B0(7);
			SetParamFloat(node, 0x2C, 0.0f);
			Trig86A340(ParamNode(node, 0x18), 0x4C9, nullptr);
			if (thread && thread->HasCallStackRef())
				return;
		}

		node->_86B4B0(9);
		const float new34 = ParamFloat(node, 0x34) + 1.0f;
		SetParamFloat(node, 0x34, new34);
		const int tier = (int)(new34 + 0.1f);

		static const int tierOffs[4] = {0xE4, 0xE8, 0xEC, 0xF0};
		static const int tierSends[4] = {-52, -53, -54, -55};
		for (int i = 0; i < 4; ++i)
		{
			if (tier == (int)params[tierOffs[i] / sizeof(uint32_t)])
			{
				if (Node* const sendNode =
				        ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C))
					SendScript869E60(sendNode, tierSends[i], nullptr);
				if (thread && thread->HasCallStackRef())
					return;
			}
		}

		uint32_t trigBuf[2] = { (uint32_t)(int)new34,
		                        params[0x3C / sizeof(uint32_t)] };
		Trig86A340(ParamNode(node, 0x18), 0x348, trigBuf);
		if (thread && thread->HasCallStackRef())
			return;

		uint32_t sendBuf[2] = {0x17, (uint32_t)(uintptr_t)node};
		SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1C),
		                 -4, sendBuf);
	}

	//  Purpose: step-score folder @0x6261E0 ((thread, &out)
	//  cdecl; called by State_6262A0): journal 0xDA on the
	//  Cache+0x3E8 node, read property 0x1242 (@0x86A6A0) of
	//  its params+0x70-indexed element, add Local_621140's
	//  result and Local_624BD0's result (bailing on a saved
	//  callstack ref between them, CurrentScriptNode = node
	//  for both calls), and store the sum into *out.
	static void Local_6261E0(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;

		if (Node* const cache3E8 = ParamNode(CacheScriptNode, 0x3E8))
			cache3E8->_86B4B0(0xDA);

		uint32_t propWord = 0;
		if (Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3E8),
		                              (int)ParamWord(node, 0x70), Type65()))
			elem->GetScriptEntityPropertyValue(0x1242, (uint8_t*)&propWord);

		int total = (int)propWord;

		int part = 0;
		ScriptThread::CurrentScriptNode = node;
		Local_621140(thread, &part);
		total += part;
		if (thread && thread->HasCallStackRef())
			return;

		part = 0;
		ScriptThread::CurrentScriptNode = node;
		Local_624BD0(thread, &part);
		total += part;
		if (thread && thread->HasCallStackRef())
			return;

		*out = total;
	}

	//  Purpose: history swap @0x626730 ((thread, &out) cdecl;
	//  called by State_626B10): journal 0x15, clear the
	//  params+0x74 list (op3), run Local_625FE0 into *out's
	//  buffer (CurrentScriptNode = node); when the thread has
	//  no saved ref, journal 0x2F, move params+0x98 into
	//  params+0xDC and write the old params+0xDC word into
	//  *out (native stores through the out slot after the
	//  Local_625FE0 result buffer, see State_626B10).
	static void Local_626730(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(0x15);
		{
			uint32_t buf3[1] = { (uint32_t)(uintptr_t)&params[0x74 / sizeof(uint32_t)] };
			PerfOp216(3, buf3);
		}

		int total = 0;
		ScriptThread::CurrentScriptNode = node;
		Local_625FE0(thread, &total);

		if (thread && !thread->HasCallStackRef())
		{
			const uint32_t oldDC = params[0xDC / sizeof(uint32_t)];
			node->_86B4B0(0x2F);
			params[0xDC / sizeof(uint32_t)] = params[0x98 / sizeof(uint32_t)];
			*out = (int)oldDC;
			(void)total;
		}
	}

	//  Purpose: combo commit @0x6267B0 ((thread, unused)
	//  cdecl; called by State_626B40/State_626D20): journal
	//  0x15, clear params+0x74 (op3); when the Cache
	//  params+0x854 float or the node's scene (+0x114) float
	//  reaches 0.8f, maybe zero params+0xB8 (journal 0x26 when
	//  params+0xBC >= params+0xC0) and run Local_622BE0; then
	//  journal 0x1F, fold params+0x98 into params+0x9C/A4
	//  (journal 0x21), run Local_625FE0, journal 0xA/0xB
	//  storing the result into params+0x38 and adding it to
	//  params+0x3C, run Local_61F110, direct-send -7
	//  {6, Common+0x84 word, params+0xDC} to the Cache+0x254
	//  params+0x1C node, push params+0x94 onto params+0x74
	//  (op9, journal 0x15), run Local_623F20, fire 0x4C3 on
	//  params+0x18 with {params+0x74, result, flag, params+0x9C}
	//  (flag = result != 0 or Cache+0x25C mode in [0x40,0x45]),
	//  journal 0x2F copying params+0x98 to +0xDC and bumping
	//  params+0xD0 (journal 0x2C) when the result exceeds it,
	//  and fire 0x246 on params+0x1C with the vec4
	//  {params+0x44, params+0x48 + 1, params+0x4C, 0} plus
	//  {result, params+0x9C}. A saved callstack ref bails
	//  between stages, as native.
	static void Local_6267B0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(0x15);
		{
			uint32_t buf3[1] = { (uint32_t)(uintptr_t)&params[0x74 / sizeof(uint32_t)] };
			PerfOp216(3, buf3);
		}

		bool highActivity = ParamFloat(CacheScriptNode, 0x854) >= 0.8f;
		if (!highActivity && node->GetScene())
		{
			const float sceneFloat =
				*(const float*)((const char*)node->GetScene() + 0x114);
			highActivity = sceneFloat >= 0.8f;
		}

		if (highActivity)
		{
			if (!(ParamFloat(node, 0xBC) < ParamFloat(node, 0xC0)))
			{
				node->_86B4B0(0x26);
				params[0xB8 / sizeof(uint32_t)] = 0;
			}
			ScriptThread::CurrentScriptNode = node;
			Local_622BE0(thread);
			if (thread && thread->HasCallStackRef())
				return;
		}

		node->_86B4B0(0x1F);
		const uint32_t old98 = params[0x98 / sizeof(uint32_t)];
		params[0x9C / sizeof(uint32_t)] = 0;
		if (old98 != 0)
		{
			node->_86B4B0(0x21);
			params[0xA4 / sizeof(uint32_t)] += 1;
		}

		int result = 0;
		ScriptThread::CurrentScriptNode = node;
		Local_625FE0(thread, &result);
		if (thread && thread->HasCallStackRef())
			return;

		node->_86B4B0(0xA);
		params[0x38 / sizeof(uint32_t)] = (uint32_t)result;
		node->_86B4B0(0xB);
		params[0x3C / sizeof(uint32_t)] += (uint32_t)result;

		ScriptThread::CurrentScriptNode = node;
		Local_61F110(thread);
		if (thread && thread->HasCallStackRef())
			return;

		{
			uint32_t sendBuf[3] = {6, ParamWord(CommonScriptNode, 0x84),
			                       params[0xDC / sizeof(uint32_t)]};
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1C),
			                 -7, sendBuf);
		}
		if (thread && thread->HasCallStackRef())
			return;

		node->_86B4B0(0x15);
		{
			uint32_t buf9[2] = { params[0x94 / sizeof(uint32_t)],
			                     (uint32_t)(uintptr_t)&params[0x74 / sizeof(uint32_t)] };
			PerfOp216(9, buf9);
		}

		int hitResult = 0;
		ScriptThread::CurrentScriptNode = node;
		Local_623F20(thread, &hitResult);

		int flag = 0;
		if (hitResult != 0)
		{
			node->_86B4B0(0x15);
			flag = 1;
		}
		else
		{
			const int modeWord = (int)ParamWord(ParamNode(CacheScriptNode, 0x25C), 0x38);
			node->_86B4B0(0x15);
			flag = (modeWord >= 0x40 && modeWord <= 0x45) ? 1 : 0;
		}

		uint32_t trigBuf[4] = { params[0x74 / sizeof(uint32_t)], (uint32_t)result,
		                        (uint32_t)flag, params[0x9C / sizeof(uint32_t)] };
		Trig86A340(ParamNode(node, 0x18), 0x4C3, trigBuf);
		if (thread && thread->HasCallStackRef())
			return;

		node->_86B4B0(0x2F);
		params[0xDC / sizeof(uint32_t)] = params[0x98 / sizeof(uint32_t)];
		if (result > (int)params[0xD0 / sizeof(uint32_t)])
		{
			node->_86B4B0(0x2C);
			params[0xD0 / sizeof(uint32_t)] = (uint32_t)result;
		}

		const float comboScorePlusOne = ParamFloat(node, 0x48) + 1.0f;
		uint32_t vecBuf[6] = {
			ParamWord(node, 0x44),
			*(const uint32_t*)&comboScorePlusOne,
			ParamWord(node, 0x4C), 0,
			(uint32_t)result, params[0x9C / sizeof(uint32_t)] };
		Trig86A340(ParamNode(node, 0x1C), 0x246, vecBuf);
	}

	//  Purpose: field_60 handler of Combo_Ctrl and thread
	//  handler of methods 0x13A/0x13B/0x13C/0x13D/0x161/0x2BE/
	//  0x2E8/0x577 (@0x61FAB0, objdump): state 0
	//  AdjustStackSize(2) (@0x48E6A0), ReturnNew (@0x4C8A50)
	//  the type-216 list into local slot 1, then park; states
	//  1/2 gated pop(2) — result 1 returns, -1 and any other
	//  state take the release tail: Delete (@0x8718D0) slot 1,
	//  stack size -= 2, PopFromCallstack (@0x48E470). No saved
	//  ref falls into the park tail.
	static void Handler_61FAB0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(2);
			ListReturnNew216(thread->CurrentLocalSlot(1));
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					ListDelete216(thread->CurrentLocalSlot(1));
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			ListDelete216(thread->CurrentLocalSlot(1));
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		ParkTail(thread);
	}

	//  Purpose: gated pop for Handler_61FFE0 (native release
	//  block at 0x620207): -1 drops all 6 stack words and pops
	//  the callstack; 1 parks/returns; either returns false.
	static bool GatePop6_61FFE0(ScriptThread* thread, const int words)
	{
		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(words);
			if (result == -1)
			{
				for (int i = 0; i < 6; ++i)
					thread->DecrementStackSize();
				thread->PopFromCallstack();
				return false;
			}
			if (result == 1)
				return false;
		}
		return true;
	}

	//  Purpose: thread handler of methods 0x34B/0x571/0x572/
	//  0x573/0x574 (@0x61FFE0, objdump jump table 0x62021C):
	//  state 0 AdjustStackSize(6), poll property 1 twice down
	//  the params+0x18 chain — a zero second poll zeroes
	//  slot 1 (float) and sets slot 5 to
	//  GetSceneTime - (int)(params+0x30 * -1000.0f), a nonzero
	//  poll sets state 1 and SetSleepTime(0.2f, false);
	//  states 1/2 gated pop(2) into the same poll block;
	//  state 3 gated pop(3) then state 4 + frame wait;
	//  states 4/5 gated pop(5) into the time check; state 6
	//  gated pop(6) then state 7 + sleep forever; states 7/8
	//  gated pop(8) into the release tail; >8 releases
	//  directly (stack -= 6, PopFromCallstack). Time check:
	//  past the deadline, slot 2 = clamp(1 - slot1 /
	//  params+0x30, 0, 1), slot 1 += Scene::TimePassed
	//  (@A3DCC4), fire 0x342 with {slot2}, gated pop(3), state
	//  4 + frame wait; before it, fire 0x4C8, gated pop(6),
	//  state 7 + sleep forever.
	static void Handler_61FFE0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		const int state = thread->CurrentStackState();
		Node* const elemNode = thread->CurrentCallStackNode();

		if (state < 0 || state > 8)
		{
			for (int i = 0; i < 6; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		if (state == 3)
		{
			if (!GatePop6_61FFE0(thread, 3))
				return;
			thread->SetCurrentStackState(4);
			FrameWaitTail(thread);
			return;
		}

		if (state == 7 || state == 8)
		{
			if (!GatePop6_61FFE0(thread, 8))
				return;
			for (int i = 0; i < 6; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		if (state == 6)
		{
			if (!GatePop6_61FFE0(thread, 6))
				return;
			thread->SetCurrentStackState(7);
			thread->SetSleepTime(-1.0f, false);
			return;
		}

		if (state == 0)
		{
			thread->AdjustStackSize(6);
		}
		else if (state == 1 || state == 2)
		{
			if (!GatePop6_61FFE0(thread, 2))
				return;
		}
		else if (state == 4 || state == 5)
		{
			if (!GatePop6_61FFE0(thread, 5))
				return;
		}

		if (state <= 2)
		{
			Node* const chainNode = ParamNode(elemNode, 0x18);
			uint32_t pollA = 0;
			PollWord_869E80(chainNode, 1, pollA);
			uint32_t pollB = 0;
			PollWord_869E80((Node*)(uintptr_t)pollA, 1, pollB);

			if (pollB == 0)
			{
				*(float*)&thread->CurrentLocalSlot(1) = 0.0f;
				const int now = thread->GetSceneTime();
				const float scaled = ParamFloat(elemNode, 0x30) * -1000.0f;
				thread->CurrentLocalSlot(5) = now - (int)scaled;
			}
			else
			{
				thread->SetCurrentStackState(1);
				thread->SetSleepTime(0.2f, false);
				return;
			}
		}

		//  Common time check (native 0x6200DC).
		const int now = thread->GetSceneTime();
		if ((uint32_t)now > (uint32_t)thread->CurrentLocalSlot(5))
		{
			float progress = *(const float*)&thread->CurrentLocalSlot(1);
			const float duration = ParamFloat(elemNode, 0x30);
			float opacity = (duration != 0.0f) ? (1.0f - progress / duration) : 1.0f;
			if (opacity < 0.0f)
				opacity = 0.0f;
			if (opacity > 1.0f)
				opacity = 1.0f;
			*(float*)&thread->CurrentLocalSlot(2) = opacity;

			progress += Scene::TimePassed;
			*(float*)&thread->CurrentLocalSlot(1) = progress;

			uint32_t trigBuf = *(const uint32_t*)&opacity;
			Trig86A340(ParamNode(elemNode, 0x18), 0x342, &trigBuf);

			if (!GatePop6_61FFE0(thread, 3))
				return;
			thread->SetCurrentStackState(4);
			FrameWaitTail(thread);
			return;
		}

		Trig86A340(ParamNode(elemNode, 0x18), 0x4C8, nullptr);
		if (!GatePop6_61FFE0(thread, 6))
			return;
		thread->SetCurrentStackState(7);
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: gated pop for Handler_624840 / Local_620A90
	//  style releases: -1 runs the caller's release lambda
	//  equivalent inline via the release flag pattern in the
	//  handlers below (Delete slot + stack drop + pop); 1
	//  keeps the element. Returns false when the caller must
	//  return (release already performed here for the plain
	//  PopFromCallstack case; slot-deleting handlers inline
	//  their own gates).
	static bool GatePopPlain(ScriptThread* thread, const int words)
	{
		return GatePop(thread, words);
	}

	//  Purpose: thread handler of methods 0x34B/0x571/0x572/
	//  0x573/0x574/0x575/0x576 (@0x624840, objdump jump table
	//  0x624AE8): state 0 AdjustStackSize(2), ReturnNew the
	//  type-216 list into slot 1, fire 0x488 on the
	//  Cache+0x264 node's params+0x2C node, gated pop(1),
	//  journal 7, zero params+0x2C (journal 0x27) and
	//  params+0xBC; states 5/6 gated pop(6) into the common
	//  block; the common block journals 7, advances
	//  params+0x2C by Scene::TimePassed — below params+0x24
	//  it falls to the tail; at params+0x24 it either fires
	//  0x4C5 (params+0x24 = params+0x28), gated pop(3),
	//  zeroes params+0x2C and fires 0x4C9, gated pop(4), when
	//  params+0x24 < params+0x28, or installs the
	//  Handler_624840/Local_620A90 pair phase -1 (GSA[303]),
	//  gated pop(2); states 2/3/4 jump straight to their
	//  gates then the tail. Tail: when params+0xC0 >
	//  params+0xBC journal 0x27 and advance params+0xBC, else
	//  when params+0xB8 > 0 journal 0x26 and zero it; set
	//  state 5 and frame-wait. Release (any state > 6, or a
	//  gate -1): Delete slot 1, stack -= 2, pop callstack.
	static void Handler_624840(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		const int state = thread->CurrentStackState();
		Node* const elemNode = thread->CurrentCallStackNode();
		if (!elemNode || !elemNode->m_Parameters)
			return;
		uint32_t* const params = elemNode->m_Parameters;

		auto releaseTail = [&]() {
			ListDelete216(thread->CurrentLocalSlot(1));
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](const int words) -> bool {
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(words);
				if (result == -1)
				{
					releaseTail();
					return false;
				}
				if (result == 1)
					return false;
			}
			return true;
		};

		if (state < 0 || state > 6)
		{
			releaseTail();
			return;
		}

		if (state == 0)
		{
			thread->AdjustStackSize(2);
			ListReturnNew216(thread->CurrentLocalSlot(1));
			Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x2C),
			           0x488, nullptr);
			if (!gate(1))
				return;
			elemNode->_86B4B0(7);
			elemNode->_86B4B0(0x27);
			SetParamFloat(elemNode, 0x2C, 0.0f);
			SetParamFloat(elemNode, 0xBC, 0.0f);
		}
		else if (state == 1)
		{
			if (!gate(1))
				return;
			elemNode->_86B4B0(7);
			elemNode->_86B4B0(0x27);
			SetParamFloat(elemNode, 0x2C, 0.0f);
			SetParamFloat(elemNode, 0xBC, 0.0f);
		}
		else if (state == 2)
		{
			if (!gate(2))
				return;
			goto tail_624840;
		}
		else if (state == 3)
		{
			if (!gate(3))
				return;
			goto tail_624840;
		}
		else if (state == 4)
		{
			if (!gate(4))
				return;
			goto tail_624840;
		}
		else //  states 5/6
		{
			if (!gate(6))
				return;
		}

		//  Common block (native 0x62492E).
		{
			elemNode->_86B4B0(7);
			const float advanced = ParamFloat(elemNode, 0x2C) + Scene::TimePassed;
			SetParamFloat(elemNode, 0x2C, advanced);
			bool toTail = advanced < ParamFloat(elemNode, 0x24);

			if (!toTail)
			{
				if (ParamFloat(elemNode, 0x24) < ParamFloat(elemNode, 0x28))
				{
					elemNode->_86B4B0(5);
					uint32_t trigWord = params[0x28 / sizeof(uint32_t)];
					SetParamWord(elemNode, 0x24, trigWord);
					Trig86A340(ParamNode(elemNode, 0x18), 0x4C5, &trigWord);
					if (!gate(3))
						return;

					elemNode->_86B4B0(7);
					SetParamFloat(elemNode, 0x2C, 0.0f);
					Trig86A340(ParamNode(elemNode, 0x18), 0x4C9, nullptr);
					if (!gate(4))
						return;
				}
				else
				{
					thread->StoreMethodInformation(&Handler_624840, -1,
						(void (*)(ScriptThread*))&Local_620A90, elemNode,
						(Scriptbaked*)GlobalScriptsArray[303]);
					if (!gate(2))
						return;
				}
			}
		}

	tail_624840:
		if (ParamFloat(elemNode, 0xC0) > ParamFloat(elemNode, 0xBC))
		{
			elemNode->_86B4B0(0x27);
			SetParamFloat(elemNode, 0xBC, ParamFloat(elemNode, 0xBC) + Scene::TimePassed);
		}
		else if ((int32_t)params[0xB8 / sizeof(uint32_t)] > 0)
		{
			elemNode->_86B4B0(0x26);
			params[0xB8 / sizeof(uint32_t)] = 0;
		}

		thread->SetCurrentStackState(5);
		FrameWaitTail(thread);
	}

	//  Purpose: registered combo accumulator local @0x620A90
	//  (objdump jump table 0x621110, states 0..9): state 0
	//  AdjustStackSize(5), ReturnNew the type-216 list into
	//  slot 4, direct-send -63 (@0x869E60) to the Cache+0x254
	//  node's params+0x3C node; gated pop(1); when
	//  params+0x34 > 1.0 clear slot 4 (op3), push 0xF3 (op9),
	//  fire 0x4C3 on params+0x18 with {(int)params+0x34, 5, 1},
	//  gated pop(2); common tail derives slot 1 =
	//  (int)((float)(int)params+0x3C * params+0x34), maintains
	//  the params+0xC4/C8/D4/D8 words (journals 0x29/0x2A/0x2E/
	//  0x2D, string clone via @0x5145F0, substring via tSTRING
	//  PerformOperation 7/10 when its length-like result
	//  exceeds 2), fires 0x348 {(int)params+0x34}, gated
	//  pop(3), journals 9/0xB zeroing params+0x34/0x3C, folds
	//  {slot1, 0} through Local_620480, gated pop(4), journals
	//  0 zeroing params+0x10, direct-sends -4 {0xE, node} and
	//  -4 {0x18, node} to the Cache+0x254 params+0x1C node
	//  (gated pops 5/6), fires 0x488/0x4CB (gated pops 7/8),
	//  zeroes slot 0 and AddScriptProperty 7 = 0 on each
	//  Cache+0x39C element up to Common params+0x1C0, installs
	//  Handler_61FFE0/Local_620A90 phase -1 (GSA[303]), gated
	//  pop(9). Release: Delete slot 4, stack -= 5, pop.
	//  Entry states jump to their gate then continue from the
	//  matching stage (guarded below by state).
	static void Local_620A90(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		const int state = thread->CurrentStackState();
		Node* const elemNode = thread->CurrentCallStackNode();
		if (!elemNode || !elemNode->m_Parameters)
			return;
		uint32_t* const params = elemNode->m_Parameters;

		auto releaseTail = [&]() {
			ListDelete216(thread->CurrentLocalSlot(4));
			for (int i = 0; i < 5; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](const int words) -> bool {
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(words);
				if (result == -1)
				{
					releaseTail();
					return false;
				}
				if (result == 1)
					return false;
			}
			return true;
		};

		if (state < 0 || state > 9)
		{
			releaseTail();
			return;
		}

		if (state == 0)
		{
			thread->AdjustStackSize(5);
			ListReturnNew216(thread->CurrentLocalSlot(4));
			if (Node* const sendNode =
			        ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C))
				SendScript869E60(sendNode, -63, nullptr);
		}

		if (state <= 1)
		{
			if (!gate(1))
				return;

			if (ParamFloat(elemNode, 0x34) > 1.0f)
			{
				{
					uint32_t buf3[1] = { (uint32_t)(uintptr_t)&thread->CurrentLocalSlot(4) };
					PerfOp216(3, buf3);
				}
				{
					uint32_t buf9[2] = {0xF3,
						(uint32_t)(uintptr_t)&thread->CurrentLocalSlot(4)};
					PerfOp216(9, buf9);
				}
				uint32_t trigBuf[3] = { (uint32_t)(int)ParamFloat(elemNode, 0x34), 5, 1 };
				Trig86A340(ParamNode(elemNode, 0x18), 0x4C3, trigBuf);
				if (!gate(2))
					return;
			}
		}
		else if (state == 2)
		{
			if (!gate(2))
				return;
		}

		if (state <= 2)
		{
			//  Common accumulator tail (native 0x620BF3).
			const float p34 = ParamFloat(elemNode, 0x34);
			const int slot1 = (int)((float)(int)params[0x3C / sizeof(uint32_t)] * p34);
			thread->CurrentLocalSlot(1) = slot1;

			const bool rising = (p34 > ParamFloat(elemNode, 0xC4)) ||
				(p34 == ParamFloat(elemNode, 0xC4) &&
				 slot1 > (int)params[0xC8 / sizeof(uint32_t)]);
			if (rising)
			{
				elemNode->_86B4B0(0x29);
				SetParamWord(elemNode, 0xC4, params[0x34 / sizeof(uint32_t)]);
				elemNode->_86B4B0(0x2A);
				SetParamWord(elemNode, 0xC8, (uint32_t)slot1);
				elemNode->_86B4B0(0x2E);

				const uint32_t cloned = StringCloneOut_5145F0(
					params[0xD8 / sizeof(uint32_t)]);
				elemNode->_86B4B0(0x2D);
				ReleaseStringWord(params[0xD4 / sizeof(uint32_t)]);
				params[0xD4 / sizeof(uint32_t)] = cloned;
			}

			elemNode->_86B4B0(0x2D);
			{
				uint32_t strBuf[2] = {0, params[0xD4 / sizeof(uint32_t)]};
				if (tSTRING)
					tSTRING->PerformOperation(7, strBuf);
				if ((int)strBuf[0] > 2)
				{
					elemNode->_86B4B0(0x2D);
					elemNode->_86B4B0(0x2D);
					uint32_t subBuf[4] = {0, strBuf[0] - 3, 0,
					                      params[0xD4 / sizeof(uint32_t)]};
					if (tSTRING)
						tSTRING->PerformOperation(10, subBuf);
					elemNode->_86B4B0(0x2D);
					ReleaseStringWord(params[0xD4 / sizeof(uint32_t)]);
					params[0xD4 / sizeof(uint32_t)] = subBuf[0];
				}
			}

			if (slot1 > (int)params[0xCC / sizeof(uint32_t)])
			{
				elemNode->_86B4B0(0x2B);
				params[0xCC / sizeof(uint32_t)] = (uint32_t)slot1;
			}

			{
				const uint32_t clonedEmpty = StringCloneOut_5145F0(
					(uint32_t)(uintptr_t)"");
				elemNode->_86B4B0(0x2E);
				ReleaseStringWord(params[0xD8 / sizeof(uint32_t)]);
				params[0xD8 / sizeof(uint32_t)] = clonedEmpty;
			}

			uint32_t trigBuf = (uint32_t)(int)p34;
			Trig86A340(ParamNode(elemNode, 0x18), 0x348, &trigBuf);
		}

		if (state <= 3)
		{
			if (!gate(3))
				return;
		}

		if (state <= 3)
		{
			elemNode->_86B4B0(9);
			SetParamFloat(elemNode, 0x34, 0.0f);
			elemNode->_86B4B0(0xB);
			params[0x3C / sizeof(uint32_t)] = 0;

			int foldPair[2] = { thread->CurrentLocalSlot(1), 0 };
			ScriptThread::CurrentScriptNode = elemNode;
			Local_620480(thread, foldPair);
		}

		if (state <= 4)
		{
			if (!gate(4))
				return;
		}

		if (state <= 4)
		{
			elemNode->_86B4B0(0);
			params[0x10 / sizeof(uint32_t)] = 0;
			uint32_t sendBuf[2] = {0xE, (uint32_t)(uintptr_t)elemNode};
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1C),
			                 -4, sendBuf);
		}

		if (state <= 5)
		{
			if (!gate(5))
				return;
		}

		if (state <= 5)
		{
			uint32_t sendBuf[2] = {0x18, (uint32_t)(uintptr_t)elemNode};
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1C),
			                 -4, sendBuf);
		}

		if (state <= 6)
		{
			if (!gate(6))
				return;
		}

		if (state <= 6)
		{
			Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x2C),
			           0x488, nullptr);
		}

		if (state <= 7)
		{
			if (!gate(7))
				return;
		}

		if (state <= 7)
		{
			Trig86A340(ParamNode(elemNode, 0x18), 0x4CB, nullptr);
		}

		if (state <= 8)
		{
			if (!gate(8))
				return;
		}

		if (state <= 8)
		{
			thread->CurrentLocalSlot(0) = 0;
			const int limit = (int)ParamWord(CommonScriptNode, 0x1C0) - 1;
			while (thread->CurrentLocalSlot(0) <= limit)
			{
				if (Node* const cache39C = ParamNode(CacheScriptNode, 0x39C))
					cache39C->_86B4B0(0xC7);
				if (Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x39C),
				                              thread->CurrentLocalSlot(0), Type65()))
				{
					const uint32_t zero = 0;
					elem->AddScriptProperty(7, &zero);
				}
				thread->CurrentLocalSlot(0) += 1;
				if (thread->CurrentLocalSlot(0) > (int)ParamWord(CommonScriptNode, 0x1C0) - 1)
					break;
			}

			thread->StoreMethodInformation(&Handler_61FFE0, -1,
				(void (*)(ScriptThread*))&Local_620A90, elemNode,
				(Scriptbaked*)GlobalScriptsArray[303]);
		}

		if (state <= 9)
		{
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(9);
				if (result == 1)
					return;
			}
		}

		releaseTail();
	}

	//  Purpose: state handler of method 0x13A (@0x61FC70,
	//  objdump): run the setup helper Local_61F7F0 with a
	//  discarded out slot, then tail DecreaseStateMessageCount
	//  (@0x48CD50).
	static void State_61FC70(ScriptThread* thread, void* args)
	{
		(void)args;
		int outFlag = 0;
		Local_61F7F0(thread, &outFlag);
		thread->DecreaseStateMessageCount();
	}

	// Initialize the combo controller's cached entity during scene startup.
	// GOG 0x61FC90 journals the Common+0x84 -> params+0x48 node,
	// then reads entity-list element 2 from that node's params+0x28.
	// The final field is a list handle, not a third node in the chain.
	static void State_61FC90(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		Local_61F2C0(thread, 0);
		if (!thread->HasCallStackRef() && Node::IsLiveRegisteredNode(node) && node->m_Parameters)
		{
			Node* const owner = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48);
			uint32_t entityWord = 0;
			if (Node::IsLiveRegisteredNode(owner) && owner->m_Parameters)
			{
				const uint32_t list = ParamWord(owner, 0x28);
				owner->_86B4B0(6);
				DataType* const type = Type65();
				if (type && type->TypeId == DataType::TYPE_LIST)
					entityWord = static_cast<ListType*>(type)->ReadElementWord(list, 2);
			}
			node->_86B4B0(0x35);
			node->m_Parameters[0xF4 / sizeof(uint32_t)] = entityWord;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x13C (@0x61FB70,
	//  objdump): pair-clear (@0x629490, under CommonScriptNode)
	//  params+0x50 (journal 0xE), +0x54 (0xF), +0x58 (0x10) and
	//  +0x5C (0x11) in turn, bailing to DecreaseStateMessageCount
	//  as soon as the thread gains a saved callstack ref.
	static void State_61FB70(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		static const int clearOffs[4] = {0x50, 0x54, 0x58, 0x5C};
		for (int i = 0; i < 4; ++i)
		{
			uint32_t pair[2] = {0, params[clearOffs[i] / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0((uint32_t)(0xE + i));
			params[clearOffs[i] / sizeof(uint32_t)] = pair[0];
			if (thread->HasCallStackRef())
				break;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x13D (@0x61FD00,
	//  objdump): when args[0] == 0, journal 0x1E/0x2F/0x22/
	//  0x23/0x24/0x25 zeroing params+0x98/0xDC/0xA8/0xAC/0xB0/
	//  0xB4. Then poll property 1 (@0x869E80) on the
	//  params+0x18 node and fire 0x347 on the result; when no
	//  saved ref, fire 0x348 on params+0x18 with
	//  {(int)params+0x34}; poll property 0xB3D (@0x86A6A0) on
	//  params+0x18 and fire 0x343 on its result with
	//  {params+0x2C float}. Tail DecreaseStateMessageCount.
	static void State_61FD00(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		const uint32_t arg0 = args ? *(const uint32_t*)args : 0;

		if (arg0 == 0)
		{
			node->_86B4B0(0x1E);
			node->_86B4B0(0x2F); params[0x98 / sizeof(uint32_t)] = 0;
			node->_86B4B0(0x22); params[0xDC / sizeof(uint32_t)] = 0;
			node->_86B4B0(0x23); params[0xA8 / sizeof(uint32_t)] = 0;
			node->_86B4B0(0x24); params[0xAC / sizeof(uint32_t)] = 0;
			node->_86B4B0(0x25); params[0xB0 / sizeof(uint32_t)] = 0;
			params[0xB4 / sizeof(uint32_t)] = 0;
		}

		uint32_t pollWord = 0;
		PollWord_869E80(ParamNode(node, 0x18), 1, pollWord);
		Trig86A340((Node*)(uintptr_t)pollWord, 0x347, nullptr);

		if (!thread->HasCallStackRef())
		{
			uint32_t trigBuf = (uint32_t)(int)ParamFloat(node, 0x34);
			Trig86A340(ParamNode(node, 0x18), 0x348, &trigBuf);

			if (!thread->HasCallStackRef())
			{
				uint32_t propWord = 0;
				if (Node* const n18 = ParamNode(node, 0x18))
					n18->GetScriptEntityPropertyValue(0xB3D, (uint8_t*)&propWord);
				uint32_t trigBuf2 = params[0x2C / sizeof(uint32_t)];
				Trig86A340((Node*)(uintptr_t)propWord, 0x343, &trigBuf2);
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x2E8 (@0x61FE10,
	//  objdump): clear the Handler_61FAB0 slot-1 type-216 list
	//  (op3), journal 0x1C, push the params+0x90 element at
	//  args[0] and params+0x7C (op9), then by args[4]: push
	//  params+0x88 and poll property 1, or push params+0x8C and
	//  poll property 2 — both on the Cache+0x440 element at
	//  args[0] (journal 0xF0 on the Cache+0x440 node first).
	//  Store the poll into local slot 0, fire 0x572 with
	//  {slot0, CurrentLocalOffset*4}, and when no saved ref
	//  fire 0x4C3 on params+0x18 with {slot0, slot1, 3, 1}.
	//  Tail DecreaseStateMessageCount.
	static void State_61FE10(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t* const a = (const uint32_t*)args;
		int& slot1 = thread->CurrentLocalSlot(1);

		{
			uint32_t buf3[1] = { (uint32_t)(uintptr_t)&slot1 };
			PerfOp216(3, buf3);
		}
		node->_86B4B0(0x1C);

		Node* const elem90 = ElemAt(ParamWord(node, 0x90), (int)a[0], Type216());
		{
			uint32_t buf9[2] = { (uint32_t)(uintptr_t)elem90,
			                     (uint32_t)(uintptr_t)&slot1 };
			PerfOp216(9, buf9);
		}
		{
			uint32_t buf9[2] = { ParamWord(node, 0x7C),
			                     (uint32_t)(uintptr_t)&slot1 };
			PerfOp216(9, buf9);
		}

		uint32_t pollWord = 0;
		Node* const pollNode = ElemAt(ParamWord(CacheScriptNode, 0x440),
		                              (int)a[0], Type65());
		if (a[1] != 0)
		{
			uint32_t buf9[2] = { ParamWord(node, 0x88),
			                     (uint32_t)(uintptr_t)&slot1 };
			PerfOp216(9, buf9);
			if (Node* const cache440 = ParamNode(CacheScriptNode, 0x440))
				cache440->_86B4B0(0xF0);
			PollWord_869E80(pollNode, 1, pollWord);
		}
		else
		{
			uint32_t buf9[2] = { ParamWord(node, 0x8C),
			                     (uint32_t)(uintptr_t)&slot1 };
			PerfOp216(9, buf9);
			if (Node* const cache440 = ParamNode(CacheScriptNode, 0x440))
				cache440->_86B4B0(0xF0);
			PollWord_869E80(pollNode, 2, pollWord);
		}

		thread->CurrentLocalSlot(0) = (int)pollWord;
		uint32_t trigBuf[2] = { pollWord,
		                        (uint32_t)(ScriptThread::CurrentLocalOffset * 4) };
		Trig86A340(node, 0x572, trigBuf);

		if (!thread->HasCallStackRef())
		{
			uint32_t buf4C3[4] = { pollWord, (uint32_t)thread->CurrentLocalSlot(1), 3, 1 };
			Trig86A340(ParamNode(node, 0x18), 0x4C3, buf4C3);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x161 (@0x620960,
	//  objdump): fire 0x11E (@0x86A340) on the params+0x20 node,
	//  then — with no saved callstack ref — on the params+0x1C
	//  node; then install the Handler_61FAB0/Handler_61FFE0
	//  pair in phase 0 (@0x48CE10) against
	//  GlobalScriptsArray[303] (@0xA3BC60) on the current node.
	//  Tail DecreaseStateMessageCount.
	static void State_620960(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Trig86A340(ParamNode(node, 0x20), 0x11E, nullptr);
		if (!thread->HasCallStackRef())
		{
			Trig86A340(ParamNode(node, 0x1C), 0x11E, nullptr);
			if (!thread->HasCallStackRef())
			{
				thread->StoreMethodInformation(&Handler_61FAB0, 0,
					(void (*)(ScriptThread*))&Handler_61FFE0, node,
					(Scriptbaked*)GlobalScriptsArray[303]);
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x2BE (@0x6209C0,
	//  objdump): run the setup helper Local_61F7F0 with a
	//  discarded out slot; when the thread has no saved
	//  callstack ref, install the Handler_61FAB0/
	//  Handler_61FFE0 pair in phase 0 against
	//  GlobalScriptsArray[303] on the current node. Tail
	//  DecreaseStateMessageCount.
	static void State_6209C0(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		int outFlag = 0;
		Local_61F7F0(thread, &outFlag);
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_61FAB0, 0,
				(void (*)(ScriptThread*))&Handler_61FFE0, node,
				(Scriptbaked*)GlobalScriptsArray[303]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x34B via
	//  Handler_61FFE0 (@0x6202A0, objdump): run the reset
	//  helper Local_61F6F0; when the thread has no saved
	//  callstack ref, journal 1 on the current node, store
	//  args[0] into params+0x14 and fire 0x4CA on the
	//  params+0x18 node. Tail DecreaseStateMessageCount.
	static void State_6202A0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Local_61F6F0(thread);
		if (!thread->HasCallStackRef() && node && node->m_Parameters)
		{
			node->_86B4B0(1);
			node->m_Parameters[0x14 / sizeof(uint32_t)] =
				args ? *(const uint32_t*)args : 0;
			Trig86A340(ParamNode(node, 0x18), 0x4CA, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x34B via
	//  Handler_624840 (@0x620370, objdump): journal 0xC on the
	//  current node, zero params+0x40, tail
	//  DecreaseStateMessageCount.
	static void State_620370(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0xC);
			SetParamWord(node, 0x40, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x571 via
	//  Handler_61FFE0 (@0x625EF0, objdump): fire 0x4C4 with
	//  {0}, then 0x4C6, 0x4C7 and 0x4C9 (each on the
	//  params+0x18 node, bailing to Decrease on a saved
	//  callstack ref), journal 0, set params+0x10 = 1,
	//  direct-send -4 {0xF, node} (@0x869E60) to the
	//  Cache+0x254 node's params+0x1C node, and install the
	//  Handler_61FFE0/Handler_624840 pair phase -1 against
	//  GlobalScriptsArray[303]. Tail DecreaseStateMessageCount.
	static void State_625EF0(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const target = ParamNode(node, 0x18);

		uint32_t trigBuf = 0;
		Trig86A340(target, 0x4C4, &trigBuf);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Trig86A340(target, 0x4C6, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Trig86A340(target, 0x4C7, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Trig86A340(target, 0x4C9, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0);
		SetParamWord(node, 0x10, 1);

		uint32_t sendBuf[2] = {0xF, (uint32_t)(uintptr_t)node};
		SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1C),
		                 -4, sendBuf);

		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_61FFE0, -1,
				(void (*)(ScriptThread*))&Handler_624840, node,
				(Scriptbaked*)GlobalScriptsArray[303]);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x571 via
	//  Handler_624840 (@0x6202F0, objdump): fire 0x4C4 with
	//  {1} on the params+0x18 node; when the thread has no
	//  saved callstack ref, journal 7, zero params+0x2C
	//  (journal 0x27), zero params+0xBC and fire 0x4C9.
	//  Tail DecreaseStateMessageCount.
	static void State_6202F0(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		uint32_t trigBuf = 1;
		Trig86A340(ParamNode(node, 0x18), 0x4C4, &trigBuf);

		if (!thread->HasCallStackRef())
		{
			node->_86B4B0(7);
			SetParamFloat(node, 0x2C, 0.0f);
			node->_86B4B0(0x27);
			SetParamFloat(node, 0xBC, 0.0f);
			Trig86A340(ParamNode(node, 0x18), 0x4C9, nullptr);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x572 via
	//  Handler_61FFE0 (@0x620A10, objdump): fold the pair
	//  {args[0], 1} through Local_620480, then tail
	//  DecreaseStateMessageCount.
	static void State_620A10(ScriptThread* thread, void* args)
	{
		int pair[2] = { args ? (int)*(const uint32_t*)args : 0, 1 };
		Local_620480(thread, pair);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x572 via
	//  Handler_624840 (@0x620A50, objdump): byte-identical twin
	//  of State_620A10 — fold {args[0], 1} through
	//  Local_620480, then DecreaseStateMessageCount.
	static void State_620A50(ScriptThread* thread, void* args)
	{
		State_620A10(thread, args);
	}

	//  Purpose: state handler of method 0x573 via
	//  Handler_61FFE0 (@0x620240, objdump): journals
	//  0x1E/0x2F/0x22/0x23 zeroing params+0x98/0xDC/0xA8/0xAC
	//  in turn, then tail DecreaseStateMessageCount.
	static void State_620240(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0x1E);
			node->_86B4B0(0x2F); SetParamWord(node, 0x98, 0);
			node->_86B4B0(0x22); SetParamWord(node, 0xDC, 0);
			node->_86B4B0(0x23); SetParamWord(node, 0xA8, 0);
			SetParamWord(node, 0xAC, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x573 via
	//  Handler_624840 (@0x624BB0, objdump): run the scoring
	//  helper Local_623380 with a zero second argument
	//  (CurrentScriptNode = current node), then tail
	//  DecreaseStateMessageCount.
	static void State_624BB0(ScriptThread* thread, void* args)
	{
		(void)args;
		ScriptThread::CurrentScriptNode = ScriptThread::CurrentScriptNode;
		Local_623380(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x574 via
	//  Handler_61FFE0 (@0x626B40, objdump): seed local slot
	//  words from the Cache+0x25C params+0x38 mode word
	//  (slot+0x10 = mode; slot+0xC = 1 unless the mode is in
	//  {0,1,0x23,0x24,0x25,0x29,0x2F,0x32,0x3B,0x3C,0x3E}); when
	//  params+0x58's node HasPropertyId (@0x86A130) for the
	//  Cache+0xCC word, poll its properties 0/1 and zero
	//  slot+0xC when poll0 == 0 and poll1 != 7. When slot+0xC
	//  survives: journal 0, params+0x10 = 1, journal 1,
	//  params+0x14 = 0, direct-send -4 {0xF, node} to the
	//  Cache+0x254 params+0x1C node, fire 0x4C6 then 0x302 on
	//  params+0x18, run Local_6267B0, fire 0x4C7, and install
	//  the Handler_61FFE0/Handler_624840 pair phase -1
	//  (GSA[303]). Tail DecreaseStateMessageCount. (The two
	//  seeded words live in the caller's stack locals; the
	//  port keeps them in plain locals, matching the native
	//  slot tests.)
	static void State_626B40(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		int& slot1 = thread->CurrentLocalSlot(1);
		int& slot0 = thread->CurrentLocalSlot(0);

		slot1 = 1;
		const int modeWord = (int)ParamWord(ParamNode(CacheScriptNode, 0x25C), 0x38);
		slot0 = modeWord;
		switch (modeWord)
		{
		case 0x23: case 0x24: case 0x25: case 0x29: case 0x2F:
		case 0x32: case 0x3B: case 0x3C: case 0x3E: case 0: case 1:
			slot1 = 0;
			break;
		default:
			break;
		}

		if (params[0x58 / sizeof(uint32_t)] != 0)
		{
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			if (Node* const n58 = ParamNode(node, 0x58))
				((Entity*)n58)->HasPropertyId(hasBuf);
			if (hasBuf[0] != 0)
			{
				uint32_t poll0 = 0;
				PollWord_869E80(ParamNode(node, 0x58), 0, poll0);
				if (poll0 == 0)
				{
					uint32_t poll1 = 0;
					PollWord_869E80(ParamNode(node, 0x58), 1, poll1);
					if (poll1 != 7)
						slot1 = 0;
				}
			}
		}

		if (slot1 != 0)
		{
			node->_86B4B0(0);
			SetParamWord(node, 0x10, 1);
			node->_86B4B0(1);
			SetParamWord(node, 0x14, 0);

			uint32_t sendBuf[2] = {0xF, (uint32_t)(uintptr_t)node};
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x1C),
			                 -4, sendBuf);

			if (!thread->HasCallStackRef())
			{
				Trig86A340(ParamNode(node, 0x18), 0x4C6, nullptr);
				if (!thread->HasCallStackRef())
				{
					Trig86A340(ParamNode(node, 0x18), 0x302, nullptr);
					if (!thread->HasCallStackRef())
					{
						ScriptThread::CurrentScriptNode = node;
						Local_6267B0(thread);
						if (!thread->HasCallStackRef())
						{
							Trig86A340(ParamNode(node, 0x18), 0x4C7, nullptr);
							if (!thread->HasCallStackRef())
							{
								thread->StoreMethodInformation(&Handler_61FFE0, -1,
									(void (*)(ScriptThread*))&Handler_624840, node,
									(Scriptbaked*)GlobalScriptsArray[303]);
							}
						}
					}
				}
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x574 via
	//  Handler_624840 (@0x626D20, objdump): fire 0x302 on the
	//  params+0x18 node; when the thread has no saved
	//  callstack ref, run Local_6267B0 (CurrentScriptNode =
	//  current node). Tail DecreaseStateMessageCount.
	static void State_626D20(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
			Trig86A340(ParamNode(node, 0x18), 0x302, nullptr);
		if (!thread->HasCallStackRef())
		{
			ScriptThread::CurrentScriptNode = node;
			Local_6267B0(thread);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x575 (@0x6262A0,
	//  objdump): journal 0xDA on the Cache+0x3E8 node; when
	//  the slot-1 element at params+0x70 is zero, journal 0x14
	//  and zero params+0x70; journal 0x15, clear params+0x74
	//  (op3), journal 0x15/0xDA again, read property 0x1349 of
	//  that element and push it (op9); when the second read is
	//  nonzero push params+0x7C too; journal 0x1F, params+0x9C
	//  = 1, fold through Local_6261E0 into slot 0. When the
	//  result is positive and at least the Cache+0x264 poll-5
	//  word: clear slot 1 (op3), journal 0xC9 on the
	//  Cache+0x3A4 node, push its property-0x1349 element value
	//  (op9), fire 0x4C3 {slot1, 0, 3, 0}. Then journal 0x15,
	//  push params+0x94 (op9), journal 0x15, fire 0x4C3
	//  {slot0, params+0x74, params+0x9C, 0}; when no saved ref
	//  fire 0x246 on params+0x1C with the vec
	//  {params+0x64, params+0x68, params+0x6C + 1.0f, 0,
	//  slot0, params+0x9C}, journal 0xB, add slot0 into
	//  params+0x3C, fire 0x348 {(int)params+0x34}, and when
	//  still ref-free journal 0x2F copying params+0x98 into
	//  +0xDC. Tail DecreaseStateMessageCount.
	static void State_6262A0(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		int& slot1 = thread->CurrentLocalSlot(1);

		if (Node* const cache3E8 = ParamNode(CacheScriptNode, 0x3E8))
			cache3E8->_86B4B0(0xDA);

		const int index70 = (int)params[0x70 / sizeof(uint32_t)];
		Node* const elem70 = ElemAt((uint32_t)slot1, index70, Type65());
		const uint32_t elem70Word = (uint32_t)(uintptr_t)elem70;
		if (elem70Word == 0)
		{
			node->_86B4B0(0x14);
			params[0x70 / sizeof(uint32_t)] = 0;
		}

		node->_86B4B0(0x15);
		{
			uint32_t buf3[1] = { (uint32_t)(uintptr_t)&params[0x74 / sizeof(uint32_t)] };
			PerfOp216(3, buf3);
		}

		node->_86B4B0(0x15);
		if (Node* const cache3E8b = ParamNode(CacheScriptNode, 0x3E8))
			cache3E8b->_86B4B0(0xDA);

		uint32_t propWord = 0;
		if (elem70)
			elem70->GetScriptEntityPropertyValue(0x1349, (uint8_t*)&propWord);
		{
			uint32_t buf9[2] = { propWord,
			                     (uint32_t)(uintptr_t)&params[0x74 / sizeof(uint32_t)] };
			PerfOp216(9, buf9);
		}

		if (Node* const cache3E8c = ParamNode(CacheScriptNode, 0x3E8))
			cache3E8c->_86B4B0(0xDA);
		uint32_t propWord2 = 0;
		if (elem70)
			elem70->GetScriptEntityPropertyValue(0x1349, (uint8_t*)&propWord2);
		if (propWord2 != 0)
		{
			node->_86B4B0(0x15);
			uint32_t buf9[2] = { params[0x7C / sizeof(uint32_t)],
			                     (uint32_t)(uintptr_t)&params[0x74 / sizeof(uint32_t)] };
			PerfOp216(9, buf9);
		}

		node->_86B4B0(0x1F);
		SetParamWord(node, 0x9C, 1);
		int foldResult = 0;
		ScriptThread::CurrentScriptNode = node;
		Local_6261E0(thread, &foldResult);
		thread->CurrentLocalSlot(0) = foldResult;

		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (foldResult > 0)
		{
			uint32_t poll5 = 0;
			PollWord_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x0C),
			                5, poll5);
			if (foldResult >= (int)poll5)
			{
				{
					uint32_t buf3[1] = { (uint32_t)(uintptr_t)&slot1 };
					PerfOp216(3, buf3);
				}
				if (Node* const cache3A4 = ParamNode(CacheScriptNode, 0x3A4))
					cache3A4->_86B4B0(0xC9);

				uint32_t propWord3 = 0;
				Node* const elem3A4 = ElemAt((uint32_t)slot1,
				                             ListElemSize(Type65()) * 32, Type65());
				if (elem3A4)
					elem3A4->GetScriptEntityPropertyValue(0x1349, (uint8_t*)&propWord3);
				{
					uint32_t buf9[2] = { propWord3,
					                     (uint32_t)(uintptr_t)&slot1 };
					PerfOp216(9, buf9);
				}

				uint32_t trigBuf[4] = { (uint32_t)slot1, 0, 3, 0 };
				Trig86A340(ParamNode(node, 0x18), 0x4C3, trigBuf);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}

		node->_86B4B0(0x15);
		{
			uint32_t buf9[2] = { params[0x94 / sizeof(uint32_t)],
			                     (uint32_t)(uintptr_t)&params[0x74 / sizeof(uint32_t)] };
			PerfOp216(9, buf9);
		}

		node->_86B4B0(0x15);
		{
			uint32_t trigBuf[4] = { (uint32_t)foldResult,
			                        params[0x74 / sizeof(uint32_t)],
			                        params[0x9C / sizeof(uint32_t)], 0 };
			Trig86A340(ParamNode(node, 0x18), 0x4C3, trigBuf);
		}

		if (!thread->HasCallStackRef())
		{
			const float plusOne = ParamFloat(node, 0x6C) + 1.0f;
			uint32_t vecBuf[6] = { params[0x64 / sizeof(uint32_t)],
			                       params[0x68 / sizeof(uint32_t)],
			                       *(const uint32_t*)&plusOne, 0,
			                       (uint32_t)thread->CurrentLocalSlot(0),
			                       params[0x9C / sizeof(uint32_t)] };
			Trig86A340(ParamNode(node, 0x1C), 0x246, vecBuf);

			if (!thread->HasCallStackRef())
			{
				node->_86B4B0(0xB);
				params[0x3C / sizeof(uint32_t)] +=
					(uint32_t)thread->CurrentLocalSlot(0);
				uint32_t trigBuf = (uint32_t)(int)ParamFloat(node, 0x34);
				Trig86A340(ParamNode(node, 0x18), 0x348, &trigBuf);
				if (!thread->HasCallStackRef())
				{
					node->_86B4B0(0x2F);
					params[0xDC / sizeof(uint32_t)] =
						params[0x98 / sizeof(uint32_t)];
				}
			}
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x576 (@0x624B10,
	//  objdump): when params+0x24 != params+0x28 (float
	//  compare), journal 5, copy params+0x28 into params+0x24
	//  and fire 0x4C5 on params+0x18 with {params+0x28}; a
	//  saved callstack ref then bails to Decrease. Otherwise
	//  (or after that block with no ref): journal 1, store
	//  args[0] into params+0x14, fire 0x4C1 on the
	//  Cache+0x264 node's params+0x0C node, and install the
	//  Handler_624840/Local_620A90 pair phase -1 (GSA[303])
	//  when still ref-free. Tail DecreaseStateMessageCount.
	static void State_624B10(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		if (ParamFloat(node, 0x24) != ParamFloat(node, 0x28))
		{
			node->_86B4B0(5);
			const uint32_t word28 = params[0x28 / sizeof(uint32_t)];
			params[0x24 / sizeof(uint32_t)] = word28;
			Trig86A340(ParamNode(node, 0x18), 0x4C5, &word28);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		node->_86B4B0(1);
		params[0x14 / sizeof(uint32_t)] = args ? *(const uint32_t*)args : 0;
		Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x0C),
		           0x4C1, nullptr);

		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_624840, -1,
				(void (*)(ScriptThread*))&Local_620A90, node,
				(Scriptbaked*)GlobalScriptsArray[303]);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x577 (@0x626B10,
	//  objdump): run the history swap Local_626730 with a temp
	//  out slot, write that slot into args[0], then tail
	//  DecreaseStateMessageCount.
	static void State_626B10(ScriptThread* thread, void* args)
	{
		int outWord = 0;
		Local_626730(thread, &outWord);
		if (args)
			*(uint32_t*)args = (uint32_t)outWord;
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Combo_Ctrl", "Node", false, true);
		inst->AddMember(0x862, nullptr, 0);
		inst->AddMember(0x10a6, nullptr, 0);
		inst->AddMember(0x8ad, nullptr, 0);
		inst->AddMember(0x8b1, nullptr, 0);
		inst->AddMember(0x5bd, nullptr, 0);
		inst->AddMember(0x10c6, nullptr, 0);
		inst->AddMember(0x14cf, nullptr, 0);
		inst->AddMember(0xb3e, nullptr, 0);
		inst->AddMember(0x14d7, nullptr, 0);
		inst->AddMember(0xb48, nullptr, 0);
		inst->AddMember(0x14d8, nullptr, 0);
		inst->AddMember(0xb49, nullptr, 0);
		inst->AddMember(0xb54, nullptr, 0);
		inst->AddMember(0x14d4, nullptr, 0);
		inst->AddMember(0x14d2, nullptr, 0);
		inst->AddMember(0x14d1, nullptr, 0);
		inst->AddMember(0x11a1, nullptr, 0);
		inst->AddMember(0x14d3, nullptr, 0);
		inst->AddMember(0x7dd, nullptr, 0);
		inst->AddMember(0x14d6, nullptr, 0);
		inst->AddMember(0x14d5, nullptr, 0);
		inst->AddMember(0x14d9, nullptr, 0);
		inst->AddMember(0x14da, nullptr, 0);
		inst->AddMember(0x14db, nullptr, 0);
		inst->AddMember(0x14dc, nullptr, 0);
		inst->AddMember(0x14dd, nullptr, 0);
		inst->AddMember(0x14de, nullptr, 0);
		inst->AddMember(0x14df, nullptr, 0);
		inst->AddMember(0x14e0, nullptr, 0);
		inst->AddMember(0x14e1, nullptr, 0);
		inst->AddMember(0xeeb, nullptr, 0);
		inst->AddMember(0x14e2, nullptr, 0);
		inst->AddMember(0x14e3, nullptr, 0);
		inst->AddMember(0x14e4, nullptr, 0);
		inst->AddMember(0x14d0, nullptr, 0);
		inst->AddMember(0xbcf, nullptr, 0);
		inst->AddMember(0x14e5, nullptr, 0);
		inst->AddMember(0x14e6, nullptr, 0);
		inst->AddMember(0x14e7, nullptr, 0);
		inst->AddMember(0x14e8, nullptr, 0);
		inst->AddMember(0x14e9, nullptr, 0);
		inst->AddMember(0xb52, nullptr, 0);
		inst->AddMember(0x14ea, nullptr, 0);
		inst->AddMember(0x14eb, nullptr, 0);
		inst->AddMember(0xb53, nullptr, 0);
		inst->AddMember(0x14ec, nullptr, 0);
		inst->AddMember(0x14ed, nullptr, 0);
		inst->AddMember(0x11a2, nullptr, 0);
		inst->AddMember(0x14ee, nullptr, 0);
		inst->AddMember(0x14ef, (char*)"2", 0);
		inst->AddMember(0x14f0, (char*)"3", 0);
		inst->AddMember(0x14f1, (char*)"4", 0);
		inst->AddMember(0x14f2, (char*)"5", 0);
		inst->AddMember(0x14f3, nullptr, 0);
		inst->AddMember(0x14f4, (char*)"false", 0);
		inst->SetField60(&Handler_61FAB0);
		inst->AddMethod(0x13a, &Handler_61FAB0, &State_61FC70);
		inst->AddMethod(0x13b, &Handler_61FAB0, &State_61FC90);
		inst->AddMethod(0x13c, &Handler_61FAB0, &State_61FB70);
		inst->AddMethod(0x13d, &Handler_61FAB0, &State_61FD00);
		inst->AddMethod(0x161, &Handler_61FAB0, &State_620960);
		inst->AddMethod(0x2be, &Handler_61FAB0, &State_6209C0);
		inst->AddMethod(0x2e8, &Handler_61FAB0, &State_61FE10);
		inst->AddMethod(0x34b, &Handler_61FFE0, &State_6202A0);
		inst->AddMethod(0x34b, &Handler_624840, &State_620370);
		inst->AddMethod(0x571, &Handler_61FFE0, &State_625EF0);
		inst->AddMethod(0x571, &Handler_624840, &State_6202F0);
		inst->AddMethod(0x572, &Handler_61FFE0, &State_620A10);
		inst->AddMethod(0x572, &Handler_624840, &State_620A50);
		inst->AddMethod(0x573, &Handler_61FFE0, &State_620240);
		inst->AddMethod(0x573, &Handler_624840, &State_624BB0);
		inst->AddMethod(0x574, &Handler_61FFE0, &State_626B40);
		inst->AddMethod(0x574, &Handler_624840, &State_626D20);
		inst->AddMethod(0x575, &Handler_624840, &State_6262A0);
		inst->AddMethod(0x576, &Handler_624840, &State_624B10);
		inst->AddMethod(0x577, &Handler_61FAB0, &State_626B10);
		inst->AddLocal(&Handler_61FAB0, tINTEGER);
		inst->AddLocal(&Handler_61FAB0, (DataType*)GlobalScriptsArray[216]);
		inst->AddLocal(&Handler_61FFE0, tINTEGER);
		inst->AddLocal(&Handler_61FFE0, tNUMBER);
		inst->AddLocal(&Handler_61FFE0, tNUMBER);
		inst->AddLocal(&Handler_61FFE0, tTRUTH);
		inst->AddLocal(&Handler_61FFE0, tINTEGER);
		inst->AddLocal(&Handler_61FFE0, tINTEGER);
		inst->AddLocal(&Handler_624840, tINTEGER);
		inst->AddLocal(&Handler_624840, (DataType*)GlobalScriptsArray[216]);
		inst->AddLocal(&Local_620A90, tINTEGER);
		inst->AddLocal(&Local_620A90, tINTEGER);
		inst->AddLocal(&Local_620A90, tINTEGER);
		inst->AddLocal(&Local_620A90, tEntity);
		inst->AddLocal(&Local_620A90, (DataType*)GlobalScriptsArray[216]);
		inst->CalculateSize();
		return inst;
	};
};

Combo_Ctrl::Create();
