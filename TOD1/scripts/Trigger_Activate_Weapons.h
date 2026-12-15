// Trigger_Activate_Weapons script class. Native ctor @0x7F3DD0: Scriptbaked
// ctor 0x48A530 ("Trigger_Activate_Weapons", "Node", 0, 0),
// field_60 = 0x7F2DD0, 14 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 1 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x7F2DD0, state 0x7F2E60
//   method 0x13c: thread 0x7F2DD0, state 0x7F2F20
//   method 0x1a0: thread 0x7F2DD0, state 0x7F3CB0
//   method 0x1d7: thread 0x7F2DD0, state 0x7F3000
//   method 0x1e7: thread 0x7F2DD0, state 0x7F2E50
//   method 0x1fb: thread 0x7F2DD0, state 0x7F3DA0
class Trigger_Activate_Weapons : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x7F2DD0
	//  (field_60 and AddLocal proc; thread handler for all
	//  Weapons methods, objdump): states 1/2 pop-wait via
	//  @0x48E8F0(2) when a saved callstack ref exists (-1 and
	//  the default state decrement the stack size word and pop
	//  the callstack, 1 returns); state 0 adjusts the stack by
	//  1 (@0x48E6A0) into the park epilogue (state=1, sleep
	//  flags, scene-time read, sleep-until -1).
	static void Handler_7F2DD0(ScriptThread* thread)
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
				if (result == 1)
					return;
				if (result != -1)
					break;
			}
			else
			{
				break;
			}
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;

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

	//  Purpose: paired state for method 0x13B (@0x7F2E60,
	//  objdump): runs Helper_7F2D40 into a temp; a nonzero
	//  result goes straight to the tail decrease. Otherwise
	//  journals 9, zeroes params+0x28; when the
	//  CacheScriptNode params+0x254 node's params+0x90 word is
	//  zero, polls IsDisabled (@0x88C8D0) and zeroes thread
	//  local slot 0 when not disabled; journals 0xD, zeroes
	//  params+0x38; tail decrease (@0x48CD50).
	static void State_7F2E60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7F2D40(thread, &tmp);
		if (tmp == 0 && node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(9);
			params[0x28 / sizeof(uint32_t)] = 0;
			if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) == 0)
			{
				bool disabled = false;
				node->IsDisabled(&disabled);
				if (!disabled)
					thread->CurrentLocalSlot(0) = 0;
			}
			node->_86B4B0(0xD);
			params[0x38 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7F2F20,
	//  objdump): clears params slots through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode — +0x28 (journal 9; a zeroed slot also
	//  journals 0xD and zeroes params+0x38), +0x2C (0xA),
	//  +0x30 (0xB) — writing each pair[0] back, with a
	//  saved-callstack-ref bail to the tail decrease between
	//  slots; tail decrease (@0x48CD50).
	static void State_7F2F20(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		auto clearSlot = [&](int offset, uint32_t journal) -> uint32_t
		{
			uint32_t pair[2] = {0, params[offset / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(journal);
			params[offset / sizeof(uint32_t)] = pair[0];
			return pair[0];
		};

		const uint32_t cleared28 = clearSlot(0x28, 9);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (cleared28 == 0)
		{
			node->_86B4B0(0xD);
			params[0x38 / sizeof(uint32_t)] = 0;
		}
		clearSlot(0x2C, 0xA);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x30, 0xB);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7F3CB0,
	//  objdump): polls IsDisabled (@0x88C8D0); when
	//  ArgWord(args) == 0x13 and not disabled, runs
	//  Helper_7F3C30(thread, 0) under this node; tail decrease
	//  (@0x48CD50).
	static void State_7F3CB0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		if (ArgWord(args) == 0x13 && !disabled)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_7F3C30(thread);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7F3000,
	//  objdump): when params+0x38 is zero, runs Helper_7F2D40
	//  into a temp, journals 0xD and stores the result into
	//  params+0x38; tail decrease (@0x48CD50).
	static void State_7F3000(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x38 / sizeof(uint32_t)] == 0)
		{
			int tmp = 0;
			Helper_7F2D40(thread, &tmp);
			node->_86B4B0(0xD);
			node->m_Parameters[0x38 / sizeof(uint32_t)] = (uint32_t)tmp;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7F2E50,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	//  Verified faithful: native @0x7f2e50 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7F2E50(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7F3DA0,
	//  objdump): when params+0x34 is zero and params+0x38 is
	//  nonzero, runs Helper_7F3D00(thread, 0); tail decrease
	//  (@0x48CD50).
	static void State_7F3DA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x34 / sizeof(uint32_t)] == 0 &&
		    node->m_Parameters[0x38 / sizeof(uint32_t)] != 0)
		{
			Helper_7F3D00(thread);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: read one parameters word (byte offset) of a node;
	//  zero when the node or its parameters are missing (port
	//  guard; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset; nullptr when the slot holds no plausible node
	//  pointer (template slots can still hold serialized ids;
	//  Node::TriggerGlobalScript guard precedent).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		Node* result = (Node*)(uintptr_t)ParamWord(node, byteOffset);
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: first args word of a method call (zero for null
	//  args; native dereferences directly).
	static uint32_t ArgWord(void* args) { return args ? *(const uint32_t*)args : 0; }

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (camera_basic_ai PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies (see Node.cpp).
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: indexed element of a params list chain (native
	//  idiom shared by the Root helpers): base = *(*(listWord+4)+4),
	//  element = *(base + (*(int32*)(listType+0x24) * index) * 4).
	//  Null chain links return nullptr (port guard; native
	//  dereferences directly).
	static Node* ElemAt(uint32_t listWord, int index, DataType* listType)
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

	//  Purpose: native @0x488290 pool strdup (master_control_load_ctrl
	//  PoolStrdup_488290 precedent): give a string word its own
	//  owned copy (new char[len+1] + strcpy here, paired with
	//  ReleaseStringWord_4778D0 below).
	static uint32_t PoolStrdup_488290(const char* src)
	{
		if (!src)
			return 0;
		char* const copy = new char[std::strlen(src) + 1];
		std::strcpy(copy, src);
		return (uint32_t)(uintptr_t)copy;
	}

	//  Purpose: native @0x4778D0 ReleaseMemory (master_control_load_ctrl
	//  ReleaseStringWord_4778D0 precedent): free an owned string
	//  word before it is replaced; the slot is zeroed here
	//  (native leaves the slot unchanged, freeing only).
	static void ReleaseStringWord_4778D0(uint32_t& word)
	{
		if (word)
		{
			delete[] (char*)(uintptr_t)word;
			word = 0;
		}
	}

	//  Purpose: SecuROM-wrapped pair resolve helper @0x631940
	//  (entry jumps through slot [0x12AE8F8]; continuation at
	//  @631954 sets properties 0x5B3=1 / 0x5B4=0 on pair[1] then
	//  continues behind the slot): documented no-op stub
	//  (Lever_Root / Trigger_Activate_Camera Thunk_631940
	//  precedent). pair[1] is left untouched and pair[0] keeps
	//  its caller-set value (0 in Helper_7FBFE0), so the caller
	//  takes its zero-out early path here; the native main path
	//  behind the stub is not recoverable.
	static void Thunk_631940(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: name-resolve pair helper @0x632060 (cdecl
	//  (thread, pair); pair[1] = node): reads the raw node+0x44
	//  word of pair[1], pools its name (@488290), runs tSTRING
	//  PerformOperation 8/7 on the name word and, when the index
	//  result exceeds 10, operations 10/1 (the latter against
	//  the "actionsound" literal); when the operation-10 word is
	//  nonzero it calls CallPropertySetter(0x5BA, {0, node+0x44
	//  word}) on pair[1]. Always writes pair[0] = 1 and frees the
	//  pooled name (@4778D0) on exit. Structural port:
	//  tSTRING PerformOperation is the DataType base no-op in the
	//  port, so the buffers stay zero-initialized and the 0x5BA
	//  setter is not reached here (documented deviation;
	//  Trigger_Activate_Camera Helper_632060 precedent).
	static void Helper_632060(ScriptThread*, uint32_t pair[2])
	{
		Node* pairNode = pair ? (Node*)(uintptr_t)pair[1] : nullptr;
		uint32_t nameWord = 0;
		if (pairNode)
		{
			const uint32_t node44 = *(const uint32_t*)((const char*)pairNode + 0x44);
			Node* node44Ptr = (Node*)(uintptr_t)node44;
			if (node44Ptr)
			{
				const char* name = node44Ptr->GetName();
				nameWord = name ? PoolStrdup_488290(name) : 0;

				DataType* const stringType = tSTRING;
				if (stringType)
				{
					int buf8[2] = {0, (int)nameWord};
					stringType->PerformOperation(8, buf8);
					int buf7[2] = {0, (int)nameWord};
					stringType->PerformOperation(7, buf7);
					if (buf7[0] > 10)
					{
						int buf10[3] = {0, 0xB, (int)nameWord};
						stringType->PerformOperation(10, buf10);
						int buf1[2] = {0, (int)(uintptr_t)"actionsound"};
						stringType->PerformOperation(1, buf1);
						uint32_t released = (uint32_t)buf1[0];
						ReleaseStringWord_4778D0(released);
						if (buf10[0] != 0)
						{
							uint32_t setterPair[2] = {0, node44};
							pairNode->CallPropertySetter(0x5BA, setterPair);
						}
					}
				}
			}
		}
		ReleaseStringWord_4778D0(nameWord);
		if (pair)
			pair[0] = 1;
	}

	//  Purpose: SecuROM slot thunk @0x631E90 (jmp *[0x12AF5A0]):
	//  pair resolve helper called by Handler_7FC340 after the
	//  pop(4) gate under CommonTriggerScriptNode with pair
	//  {thread-word, node} (native pair[0] aliases the thread
	//  argument slot; the port passes pair {0, node}; the
	//  Trigger_Activate_Camera precedent declares the second
	//  parameter Node* for its own call shape); documented no-op
	//  stub (Lever_Root precedent).
	static void Thunk_631E90(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: SecuROM slot thunk @0x631F90 (jmp *[0x12B0240]):
	//  paired-word resolve helper called by Handler_7FC340 state 0
	//  under CommonTriggerScriptNode with pair {thread-word, node}
	//  (native pair[0] aliases the thread argument slot; the port
	//  passes pair {0, node}); documented no-op stub
	//  (Trigger_Activate_Camera Thunk_631F90 precedent).
	static void Thunk_631F90(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: weapons pair-resolve helper @0x7F2D40 (cdecl
	//  (thread, &out)): probes this node under
	//  CommonTriggerScriptNode through the SecuROM pair thunk
	//  @0x631940 (documented no-op stub above); zero pair[0]
	//  writes *out = 0. Otherwise Helper_632060 runs (always
	//  pair[0] = 1 in the port's structural copy) and writes
	//  *out = 1. While the VmPair stub leaves pair[0] = 0, the
	//  port takes the *out = 0 path (documented deviation,
	//  Lock Helper_7FBFE0 precedent).
	static void Helper_7F2D40(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Thunk_631940(thread, pair);
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}
		uint32_t pair2[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Helper_632060(thread, pair2);
		*out = pair2[0] != 0 ? 1 : 0;
	}

	//  Purpose: weapons mode dispatcher @0x7F3040 (cdecl
	//  (thread, 0); called by helper 7F3C30): switches on
	//  params+0x04 (0x32/0x33/0x34/0x35/0x36/0x7B/0x7C/0x7D/0x7E;
	//  other values return). Common idioms: poll pairs on the
	//  params+0x28 object (property 0x17, then property 2 on
	//  the first result, journal 2 on the first result); list
	//  op11 pushes (GlobalScriptsArray[334] @0xA3BCDC for modes
	//  0x32/0x34, GlobalScriptsArray[216] @0xA3BB04 otherwise)
	//  of {indexOrWord, 0, direct word at poll-object+off};
	//  indexed chain reads *(base + scale*index*4) through
	//  poll-object +0xC/+8 words. Mode 0x7E/0x7D: Cache2B0
	//  object sanity chain (Common84 -> +0x6C -> +0x28 zero
	//  exits; +0x6C -> +0x20 -> +0x14 == params+0x10), journal
	//  0xC, list334 op11 {params+0x10, 0, 0-or-1 (0x7E/0x7D),
	//  Cache2B0 params+0x50}, poll 0 on the Cache264 params+0x10
	//  object, trigger 0x22D on the poll result. Mode 0x7C:
	//  send -17 to the Common84 +0x6C object. Mode 0x7B: send
	//  -16 to it with {object, 0}. Mode 0x36: two poll pairs,
	//  list216 op11 {params+0x10, params+0x14, [poll2+8]}, two
	//  more poll pairs, compare +0xC-chain element vs +8-chain
	//  element at index params+0x10 (<= exits), two more poll
	//  pairs, list216 op11 {params+0x10, +0xC-chain element,
	//  [poll+8]}. Mode 0x35: loop over CommonScriptNode
	//  params+0x16C count: two poll pairs, list216 op11
	//  {index, +8-chain element + params+0x14, [poll+8]}, two
	//  poll pairs, +8/+0xC compare at params+0x10 (<= skips the
	//  second push), second list216 op11, trig 0x22A on the
	//  poll-0x17 result with {0, params+0x10, index, 1, 0},
	//  saved-ref bail exits. Mode 0x34: journal 0xCF on
	//  CacheScriptNode, property 0x1F0 poll on the
	//  Cache3BC-chain element at params+0x10, two poll pairs,
	//  two list334 op11 pushes {poll0x1F0result, 0, [poll+0] /
	//  [poll+4]}. Mode 0x33: two poll pairs, list216 op11
	//  {params+0x10, +8-chain element + params+0x14,
	//  [poll+8]}, two poll pairs, +0xC/+8 compare at
	//  params+0x10 (<= skips), second list216 op11, trig 0x22A
	//  on the poll-0x17 result with {0, params+0x10, 0, 1,
	//  params+0x18 word}. Mode 0x32: flag word from
	//  Cache25C params+0x88/+0x38 and Cache270 params+0x0C
	//  (both zero exits); polls 0x17/5 on the params+0x28
	//  object, property 0x6C0 on the Cache270 word, trig 0x188
	//  on its result (saved-ref bail), poll 0x17 + trig 0x93 on
	//  the params+0x28 object (saved-ref bail), then a
	//  Common16C-count loop of five poll pairs each pushing
	//  {index, 0, [poll+0/+4/+8/+0x10/+0x14]} (list334 for the
	//  first two, list216 after), poll 0x17 + trig 0x229,
	//  saved-ref bail exits per iteration. Native op11/trig
	//  buffers have uninitialized slots (zero-initialized
	//  reconstruction). Null guards are port-side.
	static void Helper_7F3040(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list216 = (DataType*)GlobalScriptsArray[216];
		DataType* const list334 = (DataType*)GlobalScriptsArray[334];
		Node* const obj28 = (Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)];

		auto pollPair = [&](uint32_t& outA, uint32_t& outB)
		{
			PollWord_869E80(obj28, 0x17, outA);
			Node* const nodeA = (Node*)(uintptr_t)outA;
			PollWord_869E80(nodeA, 2, outB);
			if (nodeA)
				nodeA->_86B4B0(2);
		};
		auto elemAtOff = [&](uint32_t word, int off1, int index, DataType* lt) -> uint32_t
		{
			if (!word || !lt)
				return 0;
			const uint32_t w1 = *(const uint32_t*)(uintptr_t)(word + off1);
			if (!w1)
				return 0;
			const uint32_t w2 = *(const uint32_t*)(uintptr_t)(w1 + 4);
			if (!w2)
				return 0;
			const uint32_t base = *(const uint32_t*)(uintptr_t)(w2 + 4);
			if (!base)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)lt + 0x24);
			return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
		};
		auto directWord = [&](uint32_t obj, int off) -> uint32_t
		{
			return obj ? *(const uint32_t*)(uintptr_t)(obj + off) : 0;
		};
		auto send254_3C = [&](int scriptId, void* buf)
		{
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C),
			                 scriptId, buf);
		};
		(void)send254_3C;

		switch (params[0x04 / sizeof(uint32_t)])
		{
		case 0x7E:
		case 0x7D:
		{
			const bool is7D = params[0x04 / sizeof(uint32_t)] == 0x7D;
			Node* const w2B0 = ParamNode(CacheScriptNode, 0x2B0);
			if (w2B0)
				w2B0->_86B4B0(0xC);
			{
				int buf[4] = { (int)params[0x10 / sizeof(uint32_t)], 0,
				               is7D ? 1 : 0, 0 };
				if (w2B0 && w2B0->m_Parameters)
					buf[3] = (int)w2B0->m_Parameters[0x50 / sizeof(uint32_t)];
				if (list334)
					list334->PerformOperation(11, buf);
			}
			Node* const w84 = ParamNode(CommonScriptNode, 0x84);
			Node* const w6C = w84 ? (Node*)(uintptr_t)ParamWord(w84, 0x6C) : nullptr;
			if (!w6C || ParamWord(w6C, 0x28) == 0)
				return;
			Node* const w20 = w6C ? (Node*)(uintptr_t)ParamWord(w6C, 0x20) : nullptr;
			if (!w20 || ParamWord(w20, 0x14) != params[0x10 / sizeof(uint32_t)])
				return;
			Node* const obj264 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
			uint32_t poll0 = 0;
			PollWord_869E80(obj264, 0, poll0);
			Trig86A340((Node*)(uintptr_t)poll0, 0x22D, nullptr);
			return;
		}

		case 0x7C:
		{
			Node* const w84 = ParamNode(CommonScriptNode, 0x84);
			Node* const obj = w84 ? (Node*)(uintptr_t)ParamWord(w84, 0x6C) : nullptr;
			SendScript869E60(obj, -17, nullptr);
			return;
		}

		case 0x7B:
		{
			Node* const w84 = ParamNode(CommonScriptNode, 0x84);
			Node* const obj = w84 ? (Node*)(uintptr_t)ParamWord(w84, 0x6C) : nullptr;
			int buf[2] = { (int)(uintptr_t)obj, 0 };
			SendScript869E60(obj, -16, buf);
			return;
		}

		case 0x36:
		{
			uint32_t a1 = 0, b1 = 0, a2 = 0, b2 = 0;
			pollPair(a1, b1);
			pollPair(a2, b2);
			{
				int buf[3] = { (int)params[0x10 / sizeof(uint32_t)],
				               (int)params[0x14 / sizeof(uint32_t)],
				               (int)directWord(b1, 8) };
				if (list216)
					list216->PerformOperation(11, buf);
			}
			uint32_t a3 = 0, b3 = 0, a4 = 0, b4 = 0;
			pollPair(a3, b3);
			pollPair(a4, b4);
			const uint32_t wordC = elemAtOff(b3, 0xC, (int)params[0x10 / sizeof(uint32_t)], list216);
			const uint32_t word8 = elemAtOff(b4, 8, (int)params[0x10 / sizeof(uint32_t)], list216);
			if ((int32_t)word8 <= (int32_t)wordC)
				return;
			uint32_t a5 = 0, b5 = 0, a6 = 0, b6 = 0;
			pollPair(a5, b5);
			pollPair(a6, b6);
			int buf[3] = { (int)params[0x10 / sizeof(uint32_t)],
			               (int)elemAtOff(b6, 0xC, (int)params[0x10 / sizeof(uint32_t)], list216),
			               (int)directWord(b6, 8) };
			if (list216)
				list216->PerformOperation(11, buf);
			return;
		}

		case 0x35:
		{
			for (int i = 0; ; ++i)
			{
				if (i == 0 && (int32_t)ParamWord(CommonScriptNode, 0x16C) <= 0)
					return;
				if (i > 0 && i > (int32_t)ParamWord(CommonScriptNode, 0x16C) - 1)
					return;
				uint32_t a1 = 0, b1 = 0, a2 = 0, b2 = 0;
				pollPair(a1, b1);
				pollPair(a2, b2);
				int buf[3] = { i,
				               (int)(elemAtOff(b2, 8, i, list216) + params[0x14 / sizeof(uint32_t)]),
				               (int)directWord(b1, 8) };
				if (list216)
					list216->PerformOperation(11, buf);
				uint32_t a3 = 0, b3 = 0, a4 = 0, b4 = 0;
				pollPair(a3, b3);
				pollPair(a4, b4);
				const uint32_t word8 = elemAtOff(b4, 8, (int)params[0x10 / sizeof(uint32_t)], list216);
				const uint32_t wordC = elemAtOff(b3, 0xC, (int)params[0x10 / sizeof(uint32_t)], list216);
				if ((int32_t)word8 > (int32_t)wordC)
				{
					uint32_t a5 = 0, b5 = 0, a6 = 0, b6 = 0;
					pollPair(a5, b5);
					pollPair(a6, b6);
					int buf2[3] = { (int)params[0x10 / sizeof(uint32_t)],
					                (int)elemAtOff(b6, 0xC, (int)params[0x10 / sizeof(uint32_t)], list216),
					                (int)directWord(b6, 8) };
					if (list216)
						list216->PerformOperation(11, buf2);
				}
				uint32_t pollA = 0;
				PollWord_869E80(obj28, 0x17, pollA);
				int tbuf[5] = {0, (int)params[0x10 / sizeof(uint32_t)], i, 1, 0};
				Trig86A340((Node*)(uintptr_t)pollA, 0x22A, tbuf);
				if (thread && thread->HasCallStackRef())
					return;
			}
			return;
		}

		case 0x34:
		{
			Node* const w3BC = ParamNode(CacheScriptNode, 0x3BC);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xCF);
			uint32_t out1F0 = 0;
			{
				Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3BC),
				                          (int)params[0x10 / sizeof(uint32_t)],
				                          (DataType*)GlobalScriptsArray[65]);
				if (elem)
					elem->GetScriptEntityPropertyValue(0x1F0, (uint8_t*)&out1F0);
			}
			uint32_t a1 = 0, b1 = 0, a2 = 0, b2 = 0;
			pollPair(a1, b1);
			{
				int buf[3] = { (int)out1F0, 0, (int)directWord(b1, 0) };
				if (list334)
					list334->PerformOperation(11, buf);
			}
			pollPair(a2, b2);
			{
				int buf[3] = { (int)out1F0, 0, (int)directWord(b2, 4) };
				if (list334)
					list334->PerformOperation(11, buf);
			}
			return;
		}

		case 0x33:
		{
			uint32_t a1 = 0, b1 = 0, a2 = 0, b2 = 0;
			pollPair(a1, b1);
			pollPair(a2, b2);
			{
				int buf[3] = {
					(int)params[0x10 / sizeof(uint32_t)],
					(int)(elemAtOff(b2, 8, (int)params[0x10 / sizeof(uint32_t)], list216)
					      + params[0x14 / sizeof(uint32_t)]),
					(int)directWord(b1, 8) };
				if (list216)
					list216->PerformOperation(11, buf);
			}
			uint32_t a3 = 0, b3 = 0, a4 = 0, b4 = 0;
			pollPair(a3, b3);
			pollPair(a4, b4);
			const uint32_t wordC = elemAtOff(b4, 0xC, (int)params[0x10 / sizeof(uint32_t)], list216);
			const uint32_t word8 = elemAtOff(b3, 8, (int)params[0x10 / sizeof(uint32_t)], list216);
			if ((int32_t)word8 > (int32_t)wordC)
			{
				uint32_t a5 = 0, b5 = 0, a6 = 0, b6 = 0;
				pollPair(a5, b5);
				pollPair(a6, b6);
				int buf[3] = { (int)params[0x10 / sizeof(uint32_t)],
				               (int)elemAtOff(b6, 0xC, (int)params[0x10 / sizeof(uint32_t)], list216),
				               (int)directWord(b6, 8) };
				if (list216)
					list216->PerformOperation(11, buf);
			}
			uint32_t pollA = 0;
			PollWord_869E80(obj28, 0x17, pollA);
			int tbuf[5] = {0, (int)params[0x10 / sizeof(uint32_t)], 0, 1,
			               (int)params[0x18 / sizeof(uint32_t)]};
			Trig86A340((Node*)(uintptr_t)pollA, 0x22A, tbuf);
			return;
		}

		case 0x32:
		{
			Node* const w25C = ParamNode(CacheScriptNode, 0x25C);
			int32_t flag = 1;
			if (ParamWord(w25C, 0x88) != 0 &&
			    ParamWord(w25C, 0x38) != 0x1C)
			{
				flag = 0;
			}
			Node* const w270 = ParamNode(CacheScriptNode, 0x270);
			const uint32_t word0C = w270 ? ParamWord(w270, 0x0C) : 0;
			if (word0C != 0)
				flag = 1;
			if (word0C == 0 && flag == 0)
				return;
			uint32_t pollA = 0, pollB = 0;
			PollWord_869E80(obj28, 0x17, pollA);
			PollWord_869E80(obj28, 5, pollB);
			uint32_t out6C0 = 0;
			if (w270)
				((Node*)(uintptr_t)word0C)->GetScriptEntityPropertyValue(0x6C0, (uint8_t*)&out6C0);
			Trig86A340((Node*)(uintptr_t)out6C0, 0x188, nullptr);
			if (!thread || thread->HasCallStackRef())
				return;
			PollWord_869E80(obj28, 0x17, pollA);
			Trig86A340(obj28, 0x93, nullptr);
			if (thread->HasCallStackRef())
				return;
			for (int i = 0; ; ++i)
			{
				if (i == 0 && (int32_t)ParamWord(CommonScriptNode, 0x16C) <= 0)
					return;
				if (i > 0 && i > (int32_t)ParamWord(CommonScriptNode, 0x16C) - 1)
					return;
				uint32_t a1 = 0, b1 = 0, a2 = 0, b2 = 0, a3 = 0, b3 = 0;
				uint32_t a4 = 0, b4 = 0, a5 = 0, b5 = 0;
				pollPair(a1, b1);
				{
					int buf[3] = {i, 0, (int)directWord(b1, 0)};
					if (list334)
						list334->PerformOperation(11, buf);
				}
				pollPair(a2, b2);
				{
					int buf[3] = {i, 0, (int)directWord(b2, 4)};
					if (list334)
						list334->PerformOperation(11, buf);
				}
				pollPair(a3, b3);
				{
					int buf[3] = {i, 0, (int)directWord(b3, 8)};
					if (list216)
						list216->PerformOperation(11, buf);
				}
				pollPair(a4, b4);
				{
					int buf[3] = {i, 0, (int)directWord(b4, 0x10)};
					if (list216)
						list216->PerformOperation(11, buf);
				}
				pollPair(a5, b5);
				{
					int buf[3] = {i, 0, (int)directWord(b5, 0x14)};
					if (list216)
						list216->PerformOperation(11, buf);
				}
				uint32_t pollR = 0;
				PollWord_869E80(obj28, 0x17, pollR);
				Trig86A340((Node*)(uintptr_t)pollR, 0x229, nullptr);
				if (thread->HasCallStackRef())
					return;
			}
			return;
		}

		default:
			return;
		}
	}

	//  Purpose: weapons settle helper @0x7F3C30 (cdecl (thread,
	//  0); called by State_7F3CB0 and Helper_7F3D00): runs
	//  Helper_7F3040; a saved callstack ref returns. Runs the
	//  @0x631E90 pair thunk under CommonTriggerScriptNode
	//  (documented no-op stub, pair {0, node} in the port); a
	//  saved callstack ref returns. Polls script-entity
	//  property 0x5B9 (@0x86A6A0) on the node+0x40 object: zero
	//  returns; nonzero journals 0xC and zeroes params+0x34.
	static void Helper_7F3C30(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		Helper_7F3040(thread);
		if (thread->HasCallStackRef())
			return;
		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Thunk_631E90(thread, pair);
		if (thread->HasCallStackRef())
			return;
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		uint32_t out5B9 = 0;
		if (node40)
			node40->GetScriptEntityPropertyValue(0x5B9, (uint8_t*)&out5B9);
		if (out5B9 == 0)
			return;
		node->_86B4B0(0xC);
		node->m_Parameters[0x34 / sizeof(uint32_t)] = 0;
	}

	//  Purpose: weapons timer helper @0x7F3D00 (cdecl (thread,
	//  0); called by State_7F3DA0): runs the @0x631F90 pair
	//  thunk under CommonTriggerScriptNode (documented no-op
	//  stub, pair {0, node} in the port); a saved callstack ref
	//  returns. params+0x20 float timer > 0 sends script -6
	//  (@0x869E60) to the CacheScriptNode params+0x254 node's
	//  params+0x50 object with {this node, 0x13, timer};
	//  otherwise runs Helper_7F3C30 under this node.
	static void Helper_7F3D00(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Thunk_631F90(thread, pair);
		if (thread->HasCallStackRef())
			return;
		uint32_t* const params = node->m_Parameters;
		const float timer = *reinterpret_cast<const float*>(&params[0x20 / sizeof(uint32_t)]);
		if (timer > 0.0f)
		{
			int buf[3] = { (int)(uintptr_t)node, 0x13, 0 };
			*(float*)&buf[2] = timer;
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50),
			                 -6, buf);
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_7F3C30(thread);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Weapons", "Node", false, false);

		//  *(inst+0x60) = 0x7F2DD0 (native ctor).
		inst->SetField60(&Handler_7F2DD0);

		inst->AddMember(0x5b7, (char*)"51", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"0", 0);
		inst->AddMember(0x86f, (char*)"0", 0);
		inst->AddMember(0x870, (char*)"10", 0);
		inst->AddMember(0x871, (char*)"false", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);

		inst->AddMethod(0x13b, &Handler_7F2DD0, &State_7F2E60);
		inst->AddMethod(0x13c, &Handler_7F2DD0, &State_7F2F20);
		inst->AddMethod(0x1a0, &Handler_7F2DD0, &State_7F3CB0);
		inst->AddMethod(0x1d7, &Handler_7F2DD0, &State_7F3000);
		inst->AddMethod(0x1e7, &Handler_7F2DD0, &State_7F2E50);
		inst->AddMethod(0x1fb, &Handler_7F2DD0, &State_7F3DA0);

		inst->AddLocal(&Handler_7F2DD0, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Weapons::Create();
