// master_control_object_fade_ctrl script class.
//
// Native ctor 0x74EB50 in the unpacked EXE (objdump: the
// "master_control_object_fade_ctrl" string at 0x9C6C2C is pushed at
// 0x74EB7B and Scriptbaked ctor 0x48A530 is called at 0x74EB82 with
// ("master_control_object_fade_ctrl" @0x9C6C2C, "Node" @0x9BDE64, 0,
// 1), i.e. ("master_control_object_fade_ctrl", "Node", false, true)
// as below; field_60 is stored at 0x74EB9B:
// movl $0x74D9C0,0x60(%esi)). Then 5 AddMember calls (0x48AF10;
// order/defaults verified against the ctor push triples and
// unchanged: 0xF6 default "false" (@0x9B36E4), 0xCDC/0xCDD/0xCDE/
// 0xB29 null), 6 AddMethod calls (0x48A690; push order per triple is
// state, thread, id -- port AddMethod(id, thread, state)) and 3
// AddLocal calls (0x48A700; push order is type, proc). Local types
// are the DataType* globals the ctor loads: [0xA3CEB8]=tINTEGER,
// [0xA3B7F4]=GlobalScriptsArray[20] ("s_fadeentity",
// ScriptDatabase.cpp).
//
// Dispatched from init_cache Handler_713440 Case16 via
// DispatchNeg869E60(MasterControl params[0x60], -7, args): negative
// ids map to method-list index -2-id (ScriptDatabase.cpp _48A7E0),
// so index 5 (id 0x3FD, thread Proc_74DA80, state State_74DFD0) is
// the priority state. It calls the SecuROM-entry helper 0x74D790
// and is ported below (FadeStateScan + Helper_74D790).
//
// All handler bodies are ported below: Proc_74D9C0 (field_60),
// Proc_74DA80 (park handlers with s_fadeentity struct-local
// init/cleanup), State_74E8D0/Helper_74D960, State_74E920,
// State_74DB40/State_74DD80/State_74DFD0 (FadeStateScan with
// Helper_74D590/Helper_74D790) and State_74EB30/Helper_74E220.
// Each comment carries its native bounds and callee census. Native
// code dereferences the current node and params unchecked; null
// guards here are port-side.

class master_control_object_fade_ctrl : public Scriptbaked
{
public:
	static void Trace(const char* label)
	{
		static int logged = 0;
		static const bool enabled = std::getenv("TOD_SCRIPT_TRACE") != nullptr;
		if (enabled && logged < 400)
		{
			++logged;
			LogDump::LogA((char*)label);
		}
	}

	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}

	// Script-local modelling of the native StructType ops on the
	// s_fadeentity locals (GlobalScriptsArray[20]): ReturnNew
	// (0x87AE70, allocate Size dwords zeroed, store into the slot)
	// and Delete (0x87AE10, per-field Delete then free -- the slot
	// is NOT nulled), as in master_control's WaitingStructNew/Delete.
	// s_fadeentity = entity,number,number,number (4 plain dwords,
	// ScriptDatabase.cpp: Object/StartOpacity/paPerSec/DelayTimer),
	// so per-field ReturnNew on a zeroed buffer is a no-op and
	// zero-init is exact. Buffers are new[]'d here and delete[]'d in
	// Delete (native uses the game allocator; not script-observable).
	static uint32_t* FadeStructNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[20];
		const unsigned int size = type ? type->Size : 0;
		uint32_t* const buf = new uint32_t[size]();
		slot = (int)(uintptr_t)buf;
		return buf;
	}
	static void FadeStructDelete(int& slot)
	{
		uint32_t* const buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		delete[] buf;
	}

	// Native 0x74D9C0 (field_60; thread handler for methods
	// 0x13A/0x13C, AddLocal x2: slot0 tINTEGER, slot1 s_fadeentity),
	// 0x74D9C0-0x74DA76 ret, int3 pad to 0x74DA80; no jump table
	// (cmp/dec chain on [thread+0x40]+8 state; edi = stack base +
	// CurrentLocalOffset*4 throughout).
	// state 0: AdjustStackSize(2) (0x48E6A0); StructType ReturnNew
	//   (0x87AE70) on slot 1; then park.
	// states 1/2: saved-callstack gate index 2 (0x48E8F0);
	//   -1 -> pop tail, 1 -> return, else park.
	// any other state: pop tail. Pop tail @0x74DA01: struct Delete
	//   (0x87AE10) on slot 1, StackSize -= 2 ([thread+0x34] addw $-2,
	//   matching the state-0 Adjust(2)), then PopFromCallstack
	//   (0x48E470 tail jmp). Park @0x74DA45: state=1, clear
	//   SleepRealTime/set Sleeping, deadline -1 at [thread+0x2c]
	//   (native also calls GetSceneTime 0x48CD00 when bit 25 was
	//   clear and discards the result; omitted here, as in
	//   master_control Proc_72BCE0).
	static void Proc_74D9C0(ScriptThread* t)
	{
		Trace("[master_control_object_fade_ctrl] thread 0x74D9C0\n");
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			FadeStructDelete(t->CurrentLocalSlot(1));
			t->DecrementStackSize();
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		if (state == 0)
		{
			t->AdjustStackSize(2);
			FadeStructNew(t->CurrentLocalSlot(1));
		}
		else if (state == 1 || state == 2)
		{
			if (t->HasSavedCallStack())
			{
				const int result = t->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			popTail();
			return;
		}
		t->SetCurrentStackState(1);
		t->MarkSleepingNoFrameWait();
	}

	// Native 0x74DA80 (thread handler for methods
	// 0x281/0x283/0x3FC/0x3FD, AddLocal x1: slot0 s_fadeentity),
	// 0x74DA80-0x74DB30 ret, int3 pad to 0x74DB40; no jump table
	// (cmp/dec chain; edi = stack base + CurrentLocalOffset*4).
	// state 0: AdjustStackSize(1) (0x48E6A0); StructType ReturnNew
	//   (0x87AE70) on slot 0; then park.
	// states 1/2: saved-callstack gate index 2 (0x48E8F0);
	//   -1 -> pop tail, 1 -> return, else park.
	// any other state: pop tail. Pop tail @0x74DAC1: struct Delete
	//   (0x87AE10) on slot 0, StackSize -= 1 ([thread+0x34] decw,
	//   matching the state-0 Adjust(1)), then PopFromCallstack
	//   (0x48E470 tail jmp). Park @0x74DAFF: state=1, clear
	//   SleepRealTime/set Sleeping, deadline -1 (GetSceneTime
	//   discarded as in Proc_74D9C0).
	static void Proc_74DA80(ScriptThread* t)
	{
		Trace("[master_control_object_fade_ctrl] thread 0x74DA80\n");
		const int state = t->CurrentStackState();
		auto popTail = [&]() {
			FadeStructDelete(t->CurrentLocalSlot(0));
			t->DecrementStackSize();
			t->PopFromCallstack();
		};
		if (state == 0)
		{
			t->AdjustStackSize(1);
			FadeStructNew(t->CurrentLocalSlot(0));
		}
		else if (state == 1 || state == 2)
		{
			if (t->HasSavedCallStack())
			{
				const int result = t->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			popTail();
			return;
		}
		t->SetCurrentStackState(1);
		t->MarkSleepingNoFrameWait();
	}

	// Native 0x74D960 (script-local helper called only from
	// State_74E8D0 with (thread, &out); the thread argument is never
	// read), 0x74D960-0x74D9BD ret, int3 pad to 0x74D9C0. Callees:
	// _86B4B0 (0x86B4B0) x2, vtable+0x44 PerformOperation(3) x2 on
	// GlobalScriptsArray[182] list(s_fadeentity). Logic:
	// CurrentScriptNode _86B4B0(1); PerformOperation(3) clear on a
	// copy of the params[0x08] word; _86B4B0(2); PerformOperation(3)
	// clear on a copy of the params[0x0C] word; *out = 1
	// unconditionally. The native passes stack copies of the words
	// (list contents freed through the copy, slots unchanged);
	// mirrored with the repo PerformOperation pointer-array
	// adaptation as in master_control Helper_72B530.
	static void Helper_74D960(ScriptThread*, uint32_t* out)
	{
		if (!out)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(1);
			DataType* const listType = (DataType*)GlobalScriptsArray[182];
			uint32_t word = ParamWord(node, 0x8);
			if (listType && word)
			{
				int* pp[1] = { (int*)&word };
				listType->PerformOperation(3, pp);
			}
			node->_86B4B0(2);
			word = ParamWord(node, 0xc);
			if (listType && word)
			{
				int* pp[1] = { (int*)&word };
				listType->PerformOperation(3, pp);
			}
		}
		*out = 1;
	}

	// Native 0x74E8D0 (method id 0x13A, thread Proc_74D9C0),
	// 0x74E8D0-0x74E90F (tail jmp 0x48CD50), int3 pad to 0x74E920.
	// Callees: Helper_74D960 above, StoreMethodInformation via the
	// 0x48CE10 phase-0 wrapper, Decrease tail. Logic: helper
	// (thread, &out); out != 0 (the helper always sets 1) ->
	// Store(Proc_74D9C0, 0, Proc_74DA80, CurrentScriptNode
	// ([0xA3B75C]), [0xA3BA08]); then the tail. [0xA3BA08] is
	// GlobalScriptsArray[153] (a real script pointer,
	// GetGlobalScriptById(141) in ScriptDatabase.cpp), so it is
	// preserved rather than nulled, as in master_control
	// State_72EDE0.
	static void State_74E8D0(ScriptThread* t, void*)
	{
		Trace("[master_control_object_fade_ctrl] state 0x74E8D0\n");
		uint32_t out = 0;
		Helper_74D960(t, &out);
		if (out != 0)
			t->StoreMethodInformation(&Proc_74D9C0, 0, &Proc_74DA80,
			                          ScriptThread::CurrentScriptNode,
			                          (Scriptbaked*)GlobalScriptsArray[153]);
		if (t)
			t->DecreaseStateMessageCount();
	}

	//  Purpose: element count of a list(s_fadeentity) handle
	//  (PerformOperation 5 on GlobalScriptsArray[182];
	//  master_mission_ctrl MissionListCount convention).
	static int FadeListCount(uint32_t listWord)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[182];
		if (!listType || !listWord)
			return 0;
		int count = 0;
		uint32_t word = listWord;
		int* pp[2] = { &count, (int*)&word };
		listType->PerformOperation(5, pp);
		return count;
	}

	//  Purpose: clone the s_fadeentity element at index into
	//  outWords[4] (PerformOperation 10 on Global[182]).
	static void FadeListIndexWords(uint32_t listWord, int index, uint32_t* outWords)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[182];
		if (!listType || !listWord || !outWords)
			return;
		int idx = index;
		uint32_t word = listWord;
		int* pp[3] = { (int*)outWords, &idx, (int*)&word };
		listType->PerformOperation(10, pp);
	}

	//  Purpose: replace the slot-0 s_fadeentity local with a
	//  fresh copy of srcWords (native Clone 0x87AD80 into a temp,
	//  Delete 0x87AE10 on the slot, slot = clone word).
	static void FadeStructAssignClone(int& slot, const uint32_t* srcWords)
	{
		FadeStructDelete(slot);
		uint32_t* const buf = new uint32_t[4]();
		for (int i = 0; i < 4; ++i)
			buf[i] = srcWords[i];
		slot = (int)(uintptr_t)buf;
	}

	//  Purpose: push one s_fadeentity (plain dwords) onto a
	//  list(s_fadeentity) handle: op9 placeholder push of the
	//  clone's word 0, then op11 assign of all four words at
	//  count-1 (BlockLoadListPushClone model in load_ctrl,
	//  whose op11 step is repo-only).
	static void FadeListPushStruct(uint32_t listWord, const uint32_t* srcWords)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[182];
		if (!listType || !listWord || !srcWords)
			return;
		uint32_t clone[4];
		for (int i = 0; i < 4; ++i)
			clone[i] = srcWords[i];
		uint32_t word = listWord;
		//  Placeholder array sized to the element (Clone reads Size
		//  words from the params array); zero-filled so no stack
		//  garbage enters the placeholder (op11 overwrites it all;
		//  StructType Delete is the no-op base in the port).
		const int elemSize = *(const int*)((const char*)listType + 0x24);
		std::vector<int*> ppStorage(elemSize > 2 ? (size_t)elemSize : 2, nullptr);
		ppStorage[0] = (int*)(intptr_t)clone[0];
		ppStorage[1] = (int*)&word;
		listType->PerformOperation(9, ppStorage.data());
		const int idx = FadeListCount(listWord) - 1;
		if (idx >= 0)
		{
			int* pp11[3] = { &idx, (int*)clone, (int*)&word };
			listType->PerformOperation(11, pp11);
		}
	}

	//  Purpose: poll one float property (@0x86A6A0
	//  GetScriptEntityPropertyValue) on a node; 0 when the node
	//  is missing/invalid (port guard).
	static float PollPropFloat(Node* node, int propertyId)
	{
		float out = 0.0f;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
		return out;
	}

	//  Purpose: true when word holds a plausible live Node*
	//  (heap range + alignment; serialized ids on template
	//  slots are rejected, Node::TriggerGlobalScript precedent).
	static bool IsPlausibleNode(uint32_t word)
	{
		return word >= 0x1000000 && (word & 3) == 0;
	}

	//  Purpose: first-child chain walk shared by the fade
	//  registration helpers (native @0x74D723 / @0x74D8F4):
	//  iterate [entity+0x44] (first child) then [node+0x34]
	//  (next sibling) links -- modelled with the repo
	//  m_FirstChild/m_NextSibling members -- recursively
	//  calling helper(thread, {linkWord, buf[1], buf[2]}) with
	//  CurrentScriptNode = this node restored per call; bails
	//  when the thread gains a callstack ref.
	static bool FadeChainWalk(ScriptThread* thread, Node* entity, uint32_t* buf,
	                          void (*helper)(ScriptThread*, uint32_t*))
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		for (Node* link = entity ? entity->m_FirstChild : nullptr; link; link = link->m_NextSibling)
		{
			uint32_t linkBuf[3] = { (uint32_t)(uintptr_t)link, buf[1], buf[2] };
			ScriptThread::CurrentScriptNode = node;
			helper(thread, linkBuf);
			if (thread->HasCallStackRef())
				return true;
		}
		return false;
	}

	//  Purpose: fade registration helper @0x74D590 (called by
	//  State_74DB40 with buf {entity, rate}): when the entity
	//  has Cache params+0xFC property id (@0x86A130), build an
	//  s_fadeentity {entity, currentOpacity(prop 0x28),
	//  opacity/rate, unused}, zero the entity opacity (setter
	//  @0x86A6C0), clear its Disable bit via the @0x62E110 VM
	//  helper under CommonScriptNode unless Common+0x88 set,
	//  journal 1, and push the struct onto params+0x08 list.
	//  The UberBlackScreen entity (== Cache params+0x314) also
	//  journals 0x1F2 on Cache, sets Cache params+0x848 = 1 and
	//  TriggerScript(0x53, 0xAB, {0}) on the Cache+0x254->+0x30->
	//  +0x10 node, bailing on a callstack ref; otherwise journal
	//  0 and params+0x04 = 1. Always finishes with the
	//  first-child chain walk (FadeChainWalk).
	static void Helper_74D590(ScriptThread* thread, uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const parameters = node->m_Parameters;

		int tempSlot = 0;
		uint32_t* const temp = FadeStructNew(tempSlot);
		auto cleanup = [&]() { FadeStructDelete(tempSlot); };

		Node* const entity = (Node*)(uintptr_t)buf[0];
		if (!IsPlausibleNode(buf[0]))
		{
			cleanup();
			return;
		}

		int ga[2] = { 0, CacheScriptNode ? ParamWord(CacheScriptNode, 0xfc) : 0 };
		entity->HasPropertyId(ga);
		if (ga[0] != 0)
		{
			temp[0] = buf[0];
			{ const float f = PollPropFloat(entity, 0x28); temp[1] = *(const uint32_t*)&f; }
			{
				const float opacity = PollPropFloat(entity, 0x28);
				const float rate = *(const float*)&buf[1];
				{ const float q = opacity / rate; temp[2] = *(const uint32_t*)&q; }
			}
			{
				const float zero = 0.0f;
				entity->CallPropertySetter(0x28, &zero);
			}
			//  @0x62E110 VM pair helper, inlined as in
			//  character_physic_ctrl::Helper_62E110.
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			if (CommonScriptNode && ParamWord(CommonScriptNode, 0x88) == 0)
				entity->SetFlags((int)(entity->m_Flags.m_Flags & 0xFFE));
			if (thread->HasCallStackRef())
			{
				cleanup();
				return;
			}

			node->_86B4B0(1);
			FadeListPushStruct(parameters[0x08 / sizeof(uint32_t)], temp);

			//  Port-only diagnostic (TOD_RT_TRACE): name every fade-in
			//  registration so a missing push explains a fade that never runs.
			if (std::getenv("TOD_RT_TRACE"))
			{
				static int regs = 0;
				if (regs < 40)
				{
					++regs;
					LogDump::LogA((char*)"FADEREGIN entity=%s(%p) from=%s opacity=%.4f rate=%.4f uber=%d\n",
					              (entity->m_Name ? entity->m_Name : "?"), (const void*)entity,
					              (node->m_Name ? node->m_Name : "?"),
					              PollPropFloat(entity, 0x28), *(const float*)&buf[1],
					              (temp[0] == (CacheScriptNode ? ParamWord(CacheScriptNode, 0x314) : 0)) ? 1 : 0);
				}
			}

			const uint32_t uberWord = CacheScriptNode ? ParamWord(CacheScriptNode, 0x314) : 0;
			if (temp[0] == uberWord && CacheScriptNode && CacheScriptNode->m_Parameters)
			{
				CacheScriptNode->_86B4B0(0x1f2);
				CacheScriptNode->m_Parameters[0x848 / sizeof(uint32_t)] = 1;
				Node* const cache254 = (Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x254);
				Node* const mid = (cache254 && IsPlausibleNode(ParamWord(cache254, 0x30)))
				                    ? (Node*)(uintptr_t)ParamWord(cache254, 0x30) : nullptr;
				Node* const target = mid ? (Node*)(uintptr_t)ParamWord(mid, 0x10) : nullptr;
				uint32_t trigBuf = 0;
				if (target && IsPlausibleNode((uint32_t)(uintptr_t)target))
					target->TriggerScript(0x53, 0xab, (const uint8_t*)&trigBuf);
				if (thread->HasCallStackRef())
				{
					cleanup();
					return;
				}
			}
			else
			{
				node->_86B4B0(0);
				parameters[0x04 / sizeof(uint32_t)] = 1;
			}
		}

		FadeChainWalk(thread, entity, buf, &Helper_74D590);
		cleanup();
	}

	//  Purpose: fade registration helper @0x74D790 (SecuROM thunk
	//  entry; plaintext continuation @0x74D799 ported here;
	//  called by State_74DD80/State_74DFD0 with buf {entity,
	//  seconds, delay}): when the entity has Cache params+0xFC
	//  property id, build {entity, currentOpacity(prop 0x28),
	//  -(opacity/seconds), delay} and push onto params+0x0C
	//  list (_86B4B0(2) journalled). The UberBlackScreen entity
	//  (== Cache params+0x314) also journals 0x1F2 on Cache,
	//  sets Cache params+0x848 = 1 and TriggerScript(0x53,
	//  0xAB, {0}) on Cache+0x254->+0x30->+0x10, bailing on a
	//  callstack ref; otherwise journal 0 and params+0x04 = 1.
	//  Always finishes with the first-child chain walk.
	static void Helper_74D790(ScriptThread* thread, uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const parameters = node->m_Parameters;

		int tempSlot = 0;
		uint32_t* const temp = FadeStructNew(tempSlot);
		auto cleanup = [&]() { FadeStructDelete(tempSlot); };

		Node* const entity = (Node*)(uintptr_t)buf[0];
		if (!IsPlausibleNode(buf[0]))
		{
			cleanup();
			return;
		}

		int ga[2] = { 0, CacheScriptNode ? ParamWord(CacheScriptNode, 0xfc) : 0 };
		entity->HasPropertyId(ga);
		if (ga[0] != 0)
		{
			temp[0] = buf[0];
			{ const float f = PollPropFloat(entity, 0x28); temp[1] = *(const uint32_t*)&f; }
			temp[3] = buf[2];
			{
				const float opacity = PollPropFloat(entity, 0x28);
				const float seconds = *(const float*)&buf[1];
				{ const float q = -(opacity / seconds); temp[2] = *(const uint32_t*)&q; }
			}
			node->_86B4B0(2);
			FadeListPushStruct(parameters[0x0c / sizeof(uint32_t)], temp);

			//  Port-only diagnostic (TOD_RT_TRACE): fade-out registrations
			//  carry the delay that decides when the opacity starts dropping.
			if (std::getenv("TOD_RT_TRACE"))
			{
				static int regs = 0;
				if (regs < 40)
				{
					++regs;
					LogDump::LogA((char*)"FADEREGOUT entity=%s(%p) from=%s opacity=%.4f sec=%.4f delay=%.4f uber=%d\n",
					              (entity->m_Name ? entity->m_Name : "?"), (const void*)entity,
					              (node->m_Name ? node->m_Name : "?"),
					              PollPropFloat(entity, 0x28), *(const float*)&buf[1],
					              *(const float*)&buf[2],
					              (temp[0] == (CacheScriptNode ? ParamWord(CacheScriptNode, 0x314) : 0)) ? 1 : 0);
				}
			}

			const uint32_t uberWord = CacheScriptNode ? ParamWord(CacheScriptNode, 0x314) : 0;
			if (temp[0] == uberWord && CacheScriptNode && CacheScriptNode->m_Parameters)
			{
				CacheScriptNode->_86B4B0(0x1f2);
				CacheScriptNode->m_Parameters[0x848 / sizeof(uint32_t)] = 1;
				Node* const cache254 = (Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x254);
				Node* const mid = (cache254 && IsPlausibleNode(ParamWord(cache254, 0x30)))
				                    ? (Node*)(uintptr_t)ParamWord(cache254, 0x30) : nullptr;
				Node* const target = mid ? (Node*)(uintptr_t)ParamWord(mid, 0x10) : nullptr;
				uint32_t trigBuf = 0;
				if (target && IsPlausibleNode((uint32_t)(uintptr_t)target))
					target->TriggerScript(0x53, 0xab, (const uint8_t*)&trigBuf);
				if (thread->HasCallStackRef())
				{
					cleanup();
					return;
				}
			}
			else
			{
				node->_86B4B0(0);
				parameters[0x04 / sizeof(uint32_t)] = 1;
			}
		}

		FadeChainWalk(thread, entity, buf, &Helper_74D790);
		cleanup();
	}

	//  Purpose: shared body of the three fade states
	//  (@0x74DB40/@0x74DD80/@0x74DFD0, objdump-verified
	//  identical template): journal 3, params+0x10 = 1, journal
	//  4, params+0x14 = 0, journal firstLoopMarker; scan the
	//  first list (params+firstListOff) cloning each element
	//  into local slot 0 -- on a word-0 match with args[0],
	//  journal the loop marker again and erase the element
	//  (PerformOperation 4, Global[182]) -- then when
	//  params+0x10 is still 1, journal 4, params+0x14 = 0,
	//  journal secondLoopMarker, and scan the second list the
	//  same way except a match journals 3 and clears
	//  params+0x10 instead of erasing. Returns true when the
	//  entity was found in the second list (params+0x10 clear).
	static bool FadeStateScan(ScriptThread* thread, Node* node, const uint32_t* args,
	                          const int firstListOff, const uint32_t firstMarker,
	                          const int secondListOff, const uint32_t secondMarker)
	{
		uint32_t* const parameters = node->m_Parameters;
		node->_86B4B0(3);
		parameters[0x10 / sizeof(uint32_t)] = 1;
		node->_86B4B0(4);
		parameters[0x14 / sizeof(uint32_t)] = 0;
		node->_86B4B0(firstMarker);

		auto scanList = [&](const int listOff, const uint32_t marker, const bool eraseOnFound) -> bool /*found*/ {
			DataType* const listType = (DataType*)GlobalScriptsArray[182];
			const uint32_t listWord = parameters[listOff / sizeof(uint32_t)];
			while ((int32_t)parameters[0x14 / sizeof(uint32_t)] <= FadeListCount(listWord) - 1)
			{
				node->_86B4B0(marker);
				uint32_t elem[4] = {};
				FadeListIndexWords(listWord, (int)parameters[0x14 / sizeof(uint32_t)], elem);
				FadeStructAssignClone(thread->CurrentLocalSlot(0), elem);
				if (elem[0] == args[0])
				{
					if (eraseOnFound)
					{
						node->_86B4B0(marker);
						if (listType && listWord)
						{
							int idx = (int)parameters[0x14 / sizeof(uint32_t)];
							uint32_t word = listWord;
							int* pp[2] = { &idx, (int*)&word };
							listType->PerformOperation(4, pp);
						}
					}
					else
					{
						node->_86B4B0(3);
						parameters[0x10 / sizeof(uint32_t)] = 0;
					}
					return true;
				}
				node->_86B4B0(4);
				parameters[0x14 / sizeof(uint32_t)] += 1;
				node->_86B4B0(marker);
			}
			return false;
		};

		scanList(firstListOff, firstMarker, true);
		if (parameters[0x10 / sizeof(uint32_t)] != 1)
			return true;
		node->_86B4B0(4);
		parameters[0x14 / sizeof(uint32_t)] = 0;
		node->_86B4B0(secondMarker);
		scanList(secondListOff, secondMarker, false);
		return parameters[0x10 / sizeof(uint32_t)] != 1;
	}

	// Native 0x74E920 (method id 0x13C, thread Proc_74D9C0),
	// 0x74E920-0x74EB2B ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x74EB30: PORTED below. Callees: _86B4B0 x8
	// (markers 1/2), StructType Clone (0x87AD80) x2 / Delete
	// (0x87AE10) x2 on the slot-1 s_fadeentity local,
	// GetIsTaggedForUnload (0x88D490) x2 on each element's entity
	// word, vtable+0x44 PerformOperation (op 4, erase) x2,
	// StoreMethodInformation via 0x48CE10 (Proc_74D9C0, 0,
	// Proc_74DA80, node, [0xA3BA08]) @ 0x74EB18. Logic: for list
	// params+0x08 (marker 1) then params+0x0C (marker 2), reset the
	// slot-0 tINTEGER counter, clone each element into local slot 1
	// and erase it (op 4) when its entity word is tagged for unload
	// (zeroing the slot buffer's word 0 first, and NOT advancing the
	// counter); untagged elements just advance the counter.
	static void State_74E920(ScriptThread* t, void*)
	{
		Trace("[master_control_object_fade_ctrl] state 0x74E920\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !t)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		DataType* const listType = (DataType*)GlobalScriptsArray[182];

		auto scanTagged = [&](const int listOff, const uint32_t marker) {
			const uint32_t listWord = parameters[listOff / sizeof(uint32_t)];
			t->CurrentLocalSlot(0) = 0;
			node->_86B4B0(marker);
			while (t->CurrentLocalSlot(0) < FadeListCount(listWord))
			{
				node->_86B4B0(marker);
				uint32_t elem[4] = {};
				FadeListIndexWords(listWord, t->CurrentLocalSlot(0), elem);
				FadeStructAssignClone(t->CurrentLocalSlot(1), elem);
				Node* const entity = (Node*)(uintptr_t)elem[0];
				if (entity && IsPlausibleNode((uint32_t)(uintptr_t)entity) &&
				    entity->GetIsTaggedForUnload())
				{
					uint32_t* const slotBuf =
						(uint32_t*)(uintptr_t)(uint32_t)t->CurrentLocalSlot(1);
					if (slotBuf)
						slotBuf[0] = 0;
					node->_86B4B0(marker);
					if (listType && listWord)
					{
						int eraseIndex = t->CurrentLocalSlot(0);
						uint32_t word = listWord;
						int* pp[2] = { &eraseIndex, (int*)&word };
						listType->PerformOperation(4, pp);
					}
				}
				else
				{
					t->CurrentLocalSlot(0) += 1;
				}
				node->_86B4B0(marker);
			}
		};

		scanTagged(0x08, 1);
		scanTagged(0x0c, 2);

		t->StoreMethodInformation(&Proc_74D9C0, 0, &Proc_74DA80,
		                          ScriptThread::CurrentScriptNode,
		                          (Scriptbaked*)GlobalScriptsArray[153]);
		t->DecreaseStateMessageCount();
	}

	// Native 0x74DB40 (method id 0x281, thread Proc_74DA80),
	// 0x74DB40-0x74DD77 ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x74DD80: PORTED (FadeStateScan + Helper_74D590 below). Callees: _86B4B0 x13, StructType
	// Clone (0x87AD80) x2 / Delete (0x87AE10) x2, vtable+0x44
	// PerformOperation x1, script-local helper 0x74D590 (thread,
	// ..) (0x74D590-0x74D780 ret, pad 0x74D790; callees: ReturnNew
	// 0x87AE70, HasPropertyId 0x86A130, polls 0x86A6A0 x2, setter
	// 0x86A6C0, VM helper 0x62E110, _86B4B0 x3, TriggerScript
	// 0x86A2B0, Delete 0x87AE10; self-recursive x1). Needs the
	static void State_74DB40(ScriptThread* t, void* args)
	{
		Trace("[master_control_object_fade_ctrl] state 0x74DB40\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		const uint32_t* const argWords = (const uint32_t*)args;
		//  First list params+0xC (marker 2, erase on found), then
		//  params+0x08 (marker 1, found clears params+0x10);
		//  not found anywhere -> Helper_74D590(thread, {arg0,
		//  arg1 float}).
		if (!FadeStateScan(t, node, argWords, 0x0c, 2, 0x08, 1))
		{
			uint32_t buf[3] = { argWords[0], argWords[1], 0 };
			ScriptThread::CurrentScriptNode = node;
			Helper_74D590(t, buf);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x74DD80 (method id 0x283, thread Proc_74DA80),
	// 0x74DD80-0x74DFC0 ret (DecreaseStateMessageCount call tail),
	// int3 pad to 0x74DFD0: PORTED (FadeStateScan + Helper_74D790 below). Same template as State_74DB40
	// (_86B4B0 x13, Clone/Delete x2, PerformOperation x1) but calls
	// helper 0x74D790 whose entry is sub $0x24,%esp; jmp
	// *[0x12AEC54] -- a .securom VM thunk with plaintext
	// continuation @0x74D799 (0x74D799-0x74D95C ret, pad 0x74D960).
	static void State_74DD80(ScriptThread* t, void* args)
	{
		Trace("[master_control_object_fade_ctrl] state 0x74DD80\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		const uint32_t* const argWords = (const uint32_t*)args;
		//  First list params+0x08 (marker 1, erase on found), then
		//  params+0x0C (marker 2, found clears params+0x10);
		//  not found anywhere -> Helper_74D790(thread, {arg0,
		//  arg1 float, 0.0f}).
		if (!FadeStateScan(t, node, argWords, 0x08, 1, 0x0c, 2))
		{
			uint32_t buf[3] = { argWords[0], argWords[1], 0 };
			ScriptThread::CurrentScriptNode = node;
			Helper_74D790(t, buf);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x74EB30 (method id 0x3FC, thread Proc_74DA80),
	// 0x74EB30-0x74EB43 (tail jmp 0x48CD50), int3 pad to ctor
	// 0x74EB50: PORTED below (Helper_74E220 animator; wrapper
	// calls it and tails to DecreaseStateMessageCount).
	//  Purpose: set the opacity property 0x28 on an entity
	//  (CallPropertySetter @0x86A6C0; port-side plausible-node
	//  guard, native dereferences unchecked).
	static void SetProp28(Node* entity, float value)
	{
		if (entity && IsPlausibleNode((uint32_t)(uintptr_t)entity))
			entity->CallPropertySetter(0x28, &value);
	}

	//  Purpose: fade animator @0x74E220 (called by State_74EB30,
	//  method 0x3FC): advance both fade lists by
	//  Scene::RealTimePassed (@0xA3DCC0). The shared index
	//  counter is never reset between phases (native quirk,
	//  preserved). Phase 1 (list params+0x08, journal 1):
	//  entries whose StartOpacity exceeds current opacity step
	//  by paPerSec*dt, clamped to StartOpacity (setter 0x28).
	//  Phase 1b: entries now exactly at StartOpacity (or NaN)
	//  are skipped (idx++); others -- the UberBlackScreen
	//  entity first restored to opacity 1.0 (@0x9B33EC),
	//  Cache+0x1F2 journalled, Cache params+0x848 cleared and
	//  TriggerScript(0x53, 0xAB, {1}) fired -- are erased.
	//  Phase 2 (list params+0x0C, journal 2): entries with
	//  DelayTimer > 0 count it down (op11 write-back, clamped
	//  at 0); expired entries step opacity by paPerSec*dt,
	//  floored at 0 (samples re-polled per branch as native).
	//  Phase 3: entries whose opacity reached exactly 0.0
	//  (@0x9B3490) or NaN are skipped; others get the uber
	//  treatment, Helper_62E140 Disable-bit set under Common,
	//  and are erased. When both lists drain empty, journal 0
	//  and params+0x04 = 0. Bails to cleanup on a callstack ref
	//  after the uber TriggerScript / 62E140 calls.
	static void Helper_74E220(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const parameters = node->m_Parameters;
		DataType* const listType = (DataType*)GlobalScriptsArray[182];

		int tempSlot = 0;
		uint32_t* temp = FadeStructNew(tempSlot);
		auto tempF = [&]() -> float* { return (float*)temp; };
		auto assignClone = [&](uint32_t listWord, int idx) {
			uint32_t elem[4] = {};
			FadeListIndexWords(listWord, idx, elem);
			FadeStructAssignClone(tempSlot, elem);
			temp = (uint32_t*)(uintptr_t)(uint32_t)tempSlot;
		};
		auto entityOf = [&]() -> Node* { return (Node*)(uintptr_t)temp[0]; };
		auto eraseIdx = [&](uint32_t listWord, int idx) {
			if (listType && listWord)
			{
				int eraseIndex = idx;
				uint32_t word = listWord;
				int* pp[2] = { &eraseIndex, (int*)&word };
				listType->PerformOperation(4, pp);
			}
		};
		const float dt = Scene::RealTimePassed;
		int idx = 0;

		//  Port-only diagnostic (TOD_RT_TRACE): the animator tick itself. A
		//  paused scene still walks the realtime folder, so this proves the
		//  fade lists are pumped at all while the menu mode is open, and the
		//  counts show whether a registration ever landed on either list.
		if (std::getenv("TOD_RT_TRACE"))
		{
			static int ticks = 0;
			if (ticks < 40)
			{
				++ticks;
				LogDump::LogA((char*)"FADETICK node=%s fadeIn=%d fadeOut=%d dt=%.5f\n",
				              (node->m_Name ? node->m_Name : "?"),
				              FadeListCount(parameters[0x08 / sizeof(uint32_t)]),
				              FadeListCount(parameters[0x0c / sizeof(uint32_t)]), dt);
			}
		}

		node->_86B4B0(1);
		//  Phase 1: step fade-in entries toward StartOpacity.
		while (idx <= FadeListCount(parameters[0x08 / sizeof(uint32_t)]) - 1)
		{
			node->_86B4B0(1);
			assignClone(parameters[0x08 / sizeof(uint32_t)], idx);
			Node* const entity = entityOf();
			const float cur1 = PollPropFloat(entity, 0x28);
			if (!(tempF()[1] > cur1))
			{
				idx += 1;
				node->_86B4B0(1);
				continue;
			}
			const float cur2 = PollPropFloat(entity, 0x28);
			float setVal = cur2 + tempF()[2] * dt;
			if (tempF()[1] > setVal)
			{
				const float cur3 = PollPropFloat(entity, 0x28);
				setVal = cur3 + tempF()[2] * dt;
			}
			else
			{
				setVal = tempF()[1];
			}
			SetProp28(entity, setVal);
			idx += 1;
			node->_86B4B0(1);
		}
		//  Phase 1b: erase entries that reached StartOpacity.
		//  Native resets the entry cursor at every phase head (0x74e387,
		//  0x74e526, 0x74e6bb all store 0 into the index slot), so each pass
		//  walks its own list from element 0. The port used to carry the
		//  index over from the previous phase, which left phase 1b and phase
		//  3 with a start index >= list count and made both passes dead code.
		idx = 0;
		node->_86B4B0(1);
		while (idx < FadeListCount(parameters[0x08 / sizeof(uint32_t)]))
		{
			node->_86B4B0(1);
			assignClone(parameters[0x08 / sizeof(uint32_t)], idx);
			Node* const entity = entityOf();
			const float cur = PollPropFloat(entity, 0x28);
			//  Native @0x74e413-0x74e421 compares the polled opacity with the
			//  entry's StartOpacity through ucomiss/lahf/test $0x44,%ah/jp.
			//  That parity branch is taken when the operands DIFFER (or are
			//  unordered), and it lands on the `incl idx` skip at 0x74e4fc, so
			//  the erase path only runs for an entry whose fade-in actually
			//  reached its target. The port tested the opposite, so finished
			//  fade-ins were skipped forever and the list never drained.
			if (!(cur == tempF()[1]))
			{
				idx += 1;
				node->_86B4B0(1);
				continue;
			}
			node->_86B4B0(1);
			{
				uint32_t again[4] = {};
				FadeListIndexWords(parameters[0x08 / sizeof(uint32_t)], idx, again);
				const uint32_t uberWord = CacheScriptNode ? ParamWord(CacheScriptNode, 0x314) : 0;
				if (again[0] == uberWord && CacheScriptNode && CacheScriptNode->m_Parameters)
				{
					SetProp28(entity, 1.0f); //  @0x9B33EC
					CacheScriptNode->_86B4B0(0x1f2);
					CacheScriptNode->m_Parameters[0x848 / sizeof(uint32_t)] = 0;
					Node* const cache254 = (Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x254);
					Node* const mid = (cache254 && IsPlausibleNode(ParamWord(cache254, 0x30)))
					                    ? (Node*)(uintptr_t)ParamWord(cache254, 0x30) : nullptr;
					Node* const target = mid ? (Node*)(uintptr_t)ParamWord(mid, 0x10) : nullptr;
					uint32_t trigBuf = 1;
					if (target && IsPlausibleNode((uint32_t)(uintptr_t)target))
						target->TriggerScript(0x53, 0xab, (const uint8_t*)&trigBuf);
					if (thread->HasCallStackRef())
					{
						FadeStructDelete(tempSlot);
						return;
					}
				}
			}
			node->_86B4B0(1);
			eraseIdx(parameters[0x08 / sizeof(uint32_t)], idx);
			node->_86B4B0(1);
		}
		//  Phase 2: delay countdown, then step fade-out entries.
		idx = 0;
		node->_86B4B0(2);
		while (idx <= FadeListCount(parameters[0x0c / sizeof(uint32_t)]) - 1)
		{
			node->_86B4B0(2);
			assignClone(parameters[0x0c / sizeof(uint32_t)], idx);
			Node* const entity = entityOf();
			const float cur = PollPropFloat(entity, 0x28);
			if (cur > 0.0f)
			{
				if (tempF()[3] > 0.0f)
				{
					tempF()[3] -= dt;
					if (tempF()[3] < 0.0f)
						temp[3] = 0;
					node->_86B4B0(2);
					if (listType)
					{
						uint32_t word = parameters[0x0c / sizeof(uint32_t)];
						int* pp[3] = { &idx, (int*)temp, (int*)&word };
						listType->PerformOperation(11, pp);
					}
				}
				else
				{
					const float cur2 = PollPropFloat(entity, 0x28);
					float setVal = tempF()[2] * dt + cur2;
					if (setVal > 0.0f)
					{
						const float cur3 = PollPropFloat(entity, 0x28);
						setVal = cur3 + tempF()[2] * dt;
					}
					else
					{
						setVal = 0.0f;
					}
					SetProp28(entity, setVal);
				}
			}
			idx += 1;
			node->_86B4B0(2);
		}
		//  Phase 3: erase entries whose opacity reached 0.
		idx = 0;
		node->_86B4B0(2);
		while (idx < FadeListCount(parameters[0x0c / sizeof(uint32_t)]))
		{
			node->_86B4B0(2);
			assignClone(parameters[0x0c / sizeof(uint32_t)], idx);
			Node* const entity = entityOf();
			const float cur = PollPropFloat(entity, 0x28);
			//  Port-only diagnostic (TOD_RT_TRACE): phase 3 is the only place
			//  that sets an entity's Disable bit after a fade-out, so log the
			//  polled opacity of each entry and whether it is skipped. A fade
			//  that finished (opacity 0) but never got here leaves the menu
			//  mode parked forever at Proc_758D60 state 15.
			if (std::getenv("TOD_RT_TRACE"))
			{
				static int seen = 0;
				if (seen < 60)
				{
					++seen;
					LogDump::LogA((char*)"FADEP3 idx=%d entity=%s(%p) cur=%.5f skip=%d\n",
					              idx, (entity->m_Name ? entity->m_Name : "?"), (const void*)entity,
					              cur, !(cur == 0.0f) ? 1 : 0);
				}
			}
			//  Native @0x74e742-0x74e753 compares the polled opacity with 0.0f
			//  through ucomiss/lahf/test $0x44,%ah/jp, which is set after that
			//  mask only when ZF != PF: equal gives 0x40 (odd parity, no jump),
			//  while greater, unordered and less all give an even parity. The
			//  parity branch is therefore "opacity is not exactly 0", landing
			//  on the `incl idx` skip at 0x74e840, so only a fully faded-out
			//  entry reaches the Disable-bit path below.
			if (!(cur == 0.0f))
			{
				idx += 1;
				node->_86B4B0(2);
				continue;
			}
			node->_86B4B0(2);
			{
				uint32_t again[4] = {};
				FadeListIndexWords(parameters[0x0c / sizeof(uint32_t)], idx, again);
				const uint32_t uberWord = CacheScriptNode ? ParamWord(CacheScriptNode, 0x314) : 0;
				if (again[0] == uberWord && CacheScriptNode && CacheScriptNode->m_Parameters)
				{
					CacheScriptNode->_86B4B0(0x1f2);
					CacheScriptNode->m_Parameters[0x848 / sizeof(uint32_t)] = 0;
					Node* const cache254 = (Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x254);
					Node* const mid = (cache254 && IsPlausibleNode(ParamWord(cache254, 0x30)))
					                    ? (Node*)(uintptr_t)ParamWord(cache254, 0x30) : nullptr;
					Node* const target = mid ? (Node*)(uintptr_t)ParamWord(mid, 0x10) : nullptr;
					uint32_t trigBuf = 1;
					if (target && IsPlausibleNode((uint32_t)(uintptr_t)target))
						target->TriggerScript(0x53, 0xab, (const uint8_t*)&trigBuf);
					if (thread->HasCallStackRef())
					{
						FadeStructDelete(tempSlot);
						return;
					}
				}
			}
			//  Helper_62E140 (@0x62E140) under CommonScriptNode:
			//  set the Disable bit unless target == Common+0x84
			//  or Common+0x88 != 0 (bird_root Helper_62E140).
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			if (entity && IsPlausibleNode((uint32_t)(uintptr_t)entity) &&
			    (uint32_t)(uintptr_t)entity != ParamWord(CommonScriptNode, 0x84) &&
			    ParamWord(CommonScriptNode, 0x88) == 0)
				entity->SetFlags((int)((entity->m_Flags.m_Flags & 0xFFE) | 1));
			if (thread->HasCallStackRef())
			{
				ScriptThread::CurrentScriptNode = node;
				FadeStructDelete(tempSlot);
				return;
			}
			ScriptThread::CurrentScriptNode = node;
			node->_86B4B0(2);
			eraseIdx(parameters[0x0c / sizeof(uint32_t)], idx);
			node->_86B4B0(2);
		}
		//  Both lists drained: clear the busy flag.
		node->_86B4B0(1);
		node->_86B4B0(2);
		if (FadeListCount(parameters[0x08 / sizeof(uint32_t)]) == 0 &&
		    FadeListCount(parameters[0x0c / sizeof(uint32_t)]) == 0)
		{
			node->_86B4B0(0);
			parameters[0x04 / sizeof(uint32_t)] = 0;
		}
		FadeStructDelete(tempSlot);
	}

	//  Purpose: paired state for method 0x3FC (@0x74EB30,
	//  piggybacked on the fade animator above): run
	//  Helper_74E220; tail decrease. Native sender is
	//  SecuROM/VM-virtualized (no plaintext send site in the
	//  image); see the Scene::Update bridge note.
	static void State_74EB30(ScriptThread* t, void*)
	{
		Trace("[master_control_object_fade_ctrl] state 0x74EB30\n");
		Helper_74E220(t);
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x74DFD0 (method id 0x3FD, thread Proc_74DA80; index 5,
	// the -7 dispatch target from init_cache Case16, args
	// {uberBlackScreen, 0.5f, 0.3f, uberBlackScreen} to MasterControl
	// params[0x60]), 0x74DFD0-0x74E212 ret (DecreaseStateMessageCount
	// call tail), int3 pad to 0x74E220: PORTED (FadeStateScan + Helper_74D790 below). Same template as
	// State_74DD80 (_86B4B0 x13, Clone/Delete x2, PerformOperation
	// x1) calling SecuROM-entry helper 0x74D790 (continuation @0x74D799).
	static void State_74DFD0(ScriptThread* t, void* args)
	{
		Trace("[master_control_object_fade_ctrl] state 0x74DFD0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		const uint32_t* const argWords = (const uint32_t*)args;
		//  Port-only diagnostic (TOD_RT_TRACE): the -7 fade call from
		//  init_cache Case16 is what registers the UberBlackScreen fade-out
		//  whose completion sets the node's Disable bit. Log the target and
		//  the timings so a missing or odd call is visible.
		if (std::getenv("TOD_RT_TRACE"))
		{
			static int calls = 0;
			if (calls < 40)
			{
				++calls;
				const uint32_t w0 = argWords[0];
				const Node* const target = IsPlausibleNode(w0) ? (const Node*)(uintptr_t)w0 : nullptr;
				LogDump::LogA((char*)"FADECALL 3FD node=%s target=%p(%s) sec=%.4f delay=%.4f arg3=0x%X\n",
				              (node->m_Name ? node->m_Name : "?"), (const void*)target,
				              (target && target->m_Name) ? target->m_Name : "?",
				              *(const float*)&argWords[1], *(const float*)&argWords[2], argWords[3]);
			}
		}
		//  The init_cache Case16 fade-in target (dispatch -7):
		//  first list params+0x08 (marker 1, erase on found),
		//  then params+0x0C (marker 2, found clears
		//  params+0x10); not found anywhere ->
		//  Helper_74D790(thread, {arg0, arg1 float, arg2 float}),
		//  registering the UberBlackScreen fade-out
		//  (-(opacity/seconds) per second after delay).
		if (!FadeStateScan(t, node, argWords, 0x08, 1, 0x0c, 2))
		{
			uint32_t buf[3] = { argWords[0], argWords[1], argWords[2] };
			ScriptThread::CurrentScriptNode = node;
			Helper_74D790(t, buf);
		}
		t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control_object_fade_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x74D9C0 at 0x74EB9B in native ctor 0x74EB50.
		inst->SetField60(&Proc_74D9C0);

		inst->AddMember(0xf6, (char*)"false", 0);
		inst->AddMember(0xcdc, nullptr, 0);
		inst->AddMember(0xcdd, nullptr, 0);
		inst->AddMember(0xcde, nullptr, 0);
		inst->AddMember(0xb29, nullptr, 0);
		//	Registrations extracted from native ctor 0x74EB50
		//	(field_60 0x74D9C0 above; 6 methods and 3 locals below in
		//	native order). Proc_74D9C0/Proc_74DA80 are the thread
		//	handlers paired with the six state bodies, all ported
		//	above. Index 5 (0x3FD/74DFD0) is the -7 dispatch target
		//	from init_cache.
		inst->AddMethod(0x13a, &Proc_74D9C0, &State_74E8D0);
		inst->AddMethod(0x13c, &Proc_74D9C0, &State_74E920);
		inst->AddMethod(0x281, &Proc_74DA80, &State_74DB40);
		inst->AddMethod(0x283, &Proc_74DA80, &State_74DD80);
		inst->AddMethod(0x3fc, &Proc_74DA80, &State_74EB30);
		inst->AddMethod(0x3fd, &Proc_74DA80, &State_74DFD0);

		inst->AddLocal(&Proc_74D9C0, tINTEGER);
		inst->AddLocal(&Proc_74D9C0, (DataType*)GlobalScriptsArray[20]);
		inst->AddLocal(&Proc_74DA80, (DataType*)GlobalScriptsArray[20]);

		inst->CalculateSize();

		return inst;
	};
};

master_control_object_fade_ctrl::Create();
