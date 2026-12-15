// Trigger_Activate_Text_Effect script class. Native ctor @0x7F0340: Scriptbaked
// ctor 0x48A530 ("Trigger_Activate_Text_Effect", "Node", 0, 0),
// field_60 = 0x7F0050, 18 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 1 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x7F0050, state 0x7F0110
//   method 0x13c: thread 0x7F0050, state 0x7F01D0
//   method 0x1a0: thread 0x7F0050, state 0x7F02F0
//   method 0x1d7: thread 0x7F0050, state 0x7F02B0
//   method 0x1e7: thread 0x7F0050, state 0x7F0100
//   method 0x1fb: thread 0x7F0050, state 0x7F00D0
class Trigger_Activate_Text_Effect : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x7F0050
	//  (field_60; thread handler for all Text_Effect methods,
	//  objdump): states 1/2 pop-wait via @0x48E8F0(2) when a
	//  saved callstack ref exists (-1 and the default state
	//  decrement the stack size word and pop the callstack, 1
	//  returns); state 0 adjusts the stack by 1 (@0x48E6A0)
	//  into the park epilogue (state=1, sleep flags, scene-time
	//  read, sleep-until -1).
	static void Handler_7F0050(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13B (@0x7F0110,
	//  objdump): runs Helper_7EFE10 into a temp; a nonzero
	//  result goes straight to the tail decrease. Otherwise
	//  journals 0xC, zeroes params+0x40; when the
	//  CacheScriptNode params+0x254 node's params+0x90 word is
	//  zero, polls IsDisabled (@0x88C8D0) and zeroes thread
	//  local slot 0 when not disabled; journals 0x10, zeroes
	//  params+0x50; tail decrease (@0x48CD50).
	static void State_7F0110(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7EFE10(thread, &tmp);
		if (tmp == 0 && node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0xC);
			params[0x40 / sizeof(uint32_t)] = 0;
			if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) == 0)
			{
				bool disabled = false;
				node->IsDisabled(&disabled);
				if (!disabled)
					thread->CurrentLocalSlot(0) = 0;
			}
			node->_86B4B0(0x10);
			params[0x50 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7F01D0,
	//  objdump): clears params slots through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode — +0x40 (journal 0xC; a zeroed slot
	//  also journals 0x10 and zeroes params+0x50), +0x44
	//  (0xD), +0x48 (0xE) — writing each pair[0] back, with a
	//  saved-callstack-ref bail to the tail decrease between
	//  slots; tail decrease (@0x48CD50).
	static void State_7F01D0(ScriptThread* thread, void*)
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

		const uint32_t cleared40 = clearSlot(0x40, 0xC);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (cleared40 == 0)
		{
			node->_86B4B0(0x10);
			params[0x50 / sizeof(uint32_t)] = 0;
		}
		clearSlot(0x44, 0xD);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x48, 0xE);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7F02F0,
	//  objdump): polls IsDisabled (@0x88C8D0); when
	//  ArgWord(args) == 0x13 and not disabled, runs
	//  Helper_7EFF30(thread, 0) under this node; tail decrease
	//  (@0x48CD50).
	static void State_7F02F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		if (ArgWord(args) == 0x13 && !disabled)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_7EFF30(thread);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7F02B0,
	//  objdump): when params+0x50 is zero, runs Helper_7EFE10
	//  into a temp, journals 0x10 and stores the result into
	//  params+0x50; tail decrease (@0x48CD50).
	static void State_7F02B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x50 / sizeof(uint32_t)] == 0)
		{
			int tmp = 0;
			Helper_7EFE10(thread, &tmp);
			node->_86B4B0(0x10);
			node->m_Parameters[0x50 / sizeof(uint32_t)] = (uint32_t)tmp;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7F0100,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	//  Verified faithful: native @0x7f0100 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7F0100(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7F00D0,
	//  objdump): when params+0x4C is zero and params+0x50 is
	//  nonzero, runs Helper_7EFFB0(thread, 0); tail decrease
	//  (@0x48CD50).
	static void State_7F00D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x4C / sizeof(uint32_t)] == 0 &&
		    node->m_Parameters[0x50 / sizeof(uint32_t)] != 0)
		{
			Helper_7EFFB0(thread);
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

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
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

	//  Purpose: text pair-resolve helper @0x7EFE10 (cdecl
	//  (thread, &out)): probes this node under
	//  CommonTriggerScriptNode through the SecuROM pair thunk
	//  @0x631940 (documented no-op stub above); zero pair[0]
	//  writes *out = 0. Otherwise Helper_632060 runs (always
	//  pair[0] = 1 in the port's structural copy) and writes
	//  *out = 1. While the VmPair stub leaves pair[0] = 0, the
	//  port takes the *out = 0 path (documented deviation,
	//  Lock Helper_7FBFE0 precedent).
	static void Helper_7EFE10(ScriptThread* thread, int* out)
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

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies (see Node.cpp).
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: text-effect trigger helper @0x7EFE90 (cdecl
	//  (thread, 0); called by Helper_7EFF30): builds a 10-word
	//  buffer {params+0x08, params+0x18, params+0x1C,
	//  params+0x20, float params+0x24, float params+0x28,
	//  params+0x10, params+0x14, CacheScriptNode params+0x2E0,
	//  params+0x2C} and triggers global script 0x23A
	//  (@0x86A340) on the CacheScriptNode params+0x264 node's
	//  params+0x14 object.
	static void Helper_7EFE90(ScriptThread* thread)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		int buf[10] = {
			(int)params[0x08 / sizeof(uint32_t)],
			(int)params[0x18 / sizeof(uint32_t)],
			(int)params[0x1C / sizeof(uint32_t)],
			(int)params[0x20 / sizeof(uint32_t)],
			0, 0,
			(int)params[0x10 / sizeof(uint32_t)],
			(int)params[0x14 / sizeof(uint32_t)],
			(int)ParamWord(CacheScriptNode, 0x2E0),
			(int)params[0x2C / sizeof(uint32_t)]
		};
		*(float*)&buf[4] = *reinterpret_cast<const float*>(&params[0x24 / sizeof(uint32_t)]);
		*(float*)&buf[5] = *reinterpret_cast<const float*>(&params[0x28 / sizeof(uint32_t)]);
		Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x14), 0x23A, buf);
	}

	//  Purpose: text settle helper @0x7EFF30 (cdecl (thread, 0);
	//  called by State_7F02F0 and Helper_7EFFB0): runs
	//  Helper_7EFE90; a saved callstack ref returns. Runs the
	//  @0x631E90 pair thunk under CommonTriggerScriptNode
	//  (documented no-op stub, pair {0, node} in the port); a
	//  saved callstack ref returns. Polls script-entity
	//  property 0x5B9 (@0x86A6A0) on the node+0x40 object: zero
	//  returns; nonzero journals 0xF and zeroes params+0x4C.
	static void Helper_7EFF30(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		Helper_7EFE90(thread);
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
		node->_86B4B0(0xF);
		node->m_Parameters[0x4C / sizeof(uint32_t)] = 0;
	}

	//  Purpose: text timer helper @0x7EFFB0 (cdecl (thread, 0);
	//  called by State_7F00D0): runs the @0x631F90 pair thunk
	//  under CommonTriggerScriptNode (documented no-op stub,
	//  pair {0, node} in the port); a saved callstack ref
	//  returns. params+0x3C float timer > 0 sends script -6
	//  (@0x869E60) to the CacheScriptNode params+0x254 node's
	//  params+0x50 object with {this node, 0x13, timer};
	//  otherwise runs Helper_7EFF30 under this node.
	static void Helper_7EFFB0(ScriptThread* thread)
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
		const float timer = *reinterpret_cast<const float*>(&params[0x3C / sizeof(uint32_t)]);
		if (timer > 0.0f)
		{
			int buf[3] = { (int)(uintptr_t)node, 0x13, 0 };
			*(float*)&buf[2] = timer;
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50),
			                 -6, buf);
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_7EFF30(thread);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Text_Effect", "Node", false, false);

		//  *(inst+0x60) = 0x7F0050 (native ctor).
		inst->SetField60(&Handler_7F0050);

		inst->AddMember(0x88e, nullptr, 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x88f, nullptr, 0);
		inst->AddMember(0x890, nullptr, 0);
		inst->AddMember(0x891, nullptr, 0);
		inst->AddMember(0x892, (char*)"1.000000", 0);
		inst->AddMember(0x893, nullptr, 0);
		inst->AddMember(0x894, (char*)"false", 0);
		inst->AddMember(0x5b7, (char*)"62", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b5, nullptr, 0);

		inst->AddMethod(0x13b, &Handler_7F0050, &State_7F0110);
		inst->AddMethod(0x13c, &Handler_7F0050, &State_7F01D0);
		inst->AddMethod(0x1a0, &Handler_7F0050, &State_7F02F0);
		inst->AddMethod(0x1d7, &Handler_7F0050, &State_7F02B0);
		inst->AddMethod(0x1e7, &Handler_7F0050, &State_7F0100);
		inst->AddMethod(0x1fb, &Handler_7F0050, &State_7F00D0);

		inst->AddLocal(&Handler_7F0050, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Text_Effect::Create();
