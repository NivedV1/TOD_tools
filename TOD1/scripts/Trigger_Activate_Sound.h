// Trigger_Activate_Sound script class. Native ctor @0x7EFBC0: Scriptbaked
// ctor 0x48A530 ("Trigger_Activate_Sound", "Node", 0, 0),
// field_60 = 0x7EF340, 21 AddMember calls (native order),
// 6 AddMethod calls (push order state, thread, id) and
// 1 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x7EF340, state 0x7EF3D0
//   method 0x13c: thread 0x7EF340, state 0x7EF490
//   method 0x1a0: thread 0x7EF340, state 0x7EFAA0
//   method 0x1d7: thread 0x7EF340, state 0x7EF5E0
//   method 0x1e7: thread 0x7EF340, state 0x7EF3C0
//   method 0x1fb: thread 0x7EF340, state 0x7EFB90
class Trigger_Activate_Sound : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x7EF340
	//  (field_60; thread handler for all Sound methods,
	//  objdump): states 1/2 pop-wait via @0x48E8F0(2) when a
	//  saved callstack ref exists (-1 and the default state
	//  decrement the stack size word and pop the callstack, 1
	//  returns); state 0 adjusts the stack by 1 (@0x48E6A0)
	//  into the park epilogue (state=1, sleep flags, scene-time
	//  read, sleep-until -1).
	static void Handler_7EF340(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x13B (@0x7EF3D0,
	//  objdump): runs Helper_7EF140 into a temp; a nonzero
	//  result goes straight to the tail decrease. Otherwise
	//  journals 0xF, zeroes params+0x44; when the
	//  CacheScriptNode params+0x254 node's params+0x90 word is
	//  zero, polls IsDisabled (@0x88C8D0) and zeroes thread
	//  local slot 0 when not disabled; journals 0x13, zeroes
	//  params+0x54; tail decrease (@0x48CD50).
	static void State_7EF3D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7EF140(thread, &tmp);
		if (tmp == 0 && node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0xF);
			params[0x44 / sizeof(uint32_t)] = 0;
			if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) == 0)
			{
				bool disabled = false;
				node->IsDisabled(&disabled);
				if (!disabled)
					thread->CurrentLocalSlot(0) = 0;
			}
			node->_86B4B0(0x13);
			params[0x54 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7EF490,
	//  objdump): clears five params slots through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode — +0x44 (journal 0xF; a zeroed slot also
	//  journals 0x13 and zeroes params+0x54), +0x48 (0x10),
	//  +0x4C (0x11), +0x28 (8), +0x30 (0xA) — writing each
	//  pair[0] back, with a saved-callstack-ref bail to the
	//  tail decrease between slots; tail decrease
	//  (@0x48CD50).
	static void State_7EF490(ScriptThread* thread, void*)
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

		const uint32_t cleared44 = clearSlot(0x44, 0xF);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (cleared44 == 0)
		{
			node->_86B4B0(0x13);
			params[0x54 / sizeof(uint32_t)] = 0;
		}
		clearSlot(0x48, 0x10);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x4C, 0x11);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x28, 8);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		clearSlot(0x30, 0xA);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7EFAA0,
	//  objdump): polls IsDisabled (@0x88C8D0); when
	//  ArgWord(args) == 0x13 and not disabled, runs
	//  Helper_7EFA20(thread, 0) under this node; tail decrease
	//  (@0x48CD50).
	static void State_7EFAA0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		if (ArgWord(args) == 0x13 && !disabled)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_7EFA20(thread);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7EF5E0,
	//  objdump): when params+0x54 is zero, runs Helper_7EF140
	//  into a temp, journals 0x13 and stores the result into
	//  params+0x54; tail decrease (@0x48CD50).
	static void State_7EF5E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x54 / sizeof(uint32_t)] == 0)
		{
			int tmp = 0;
			Helper_7EF140(thread, &tmp);
			node->_86B4B0(0x13);
			node->m_Parameters[0x54 / sizeof(uint32_t)] = (uint32_t)tmp;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7EF3C0,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	//  Verified faithful: native @0x7ef3c0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7EF3C0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7EFB90,
	//  objdump): when params+0x50 is zero and params+0x54 is
	//  nonzero, runs Helper_7EFAF0(thread, 0); tail decrease
	//  (@0x48CD50).
	static void State_7EFB90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x50 / sizeof(uint32_t)] == 0 &&
		    node->m_Parameters[0x54 / sizeof(uint32_t)] != 0)
		{
			Helper_7EFAF0(thread);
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

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: sound-activate mode dispatcher @0x7EF620 (cdecl
	//  (thread, 0); called by Helper_7EFA20): switches on
	//  params+0x08. Common send target is the CacheScriptNode
	//  params+0x254 node's params+0x3C object (@0x869E60).
	//  Mode 0/5: journal 0x150 on CacheScriptNode, store
	//  params+0x24 into Cache params+0x5C0, send -20 with
	//  {0, params+0x28, params+0x18 word, 0} (mode 5 first
	//  requires Cache params+0x5B4 < 1). Mode 1: params+0x30
	//  object gates HasPropertyId(Cache params+0xCC), poll
	//  property 0 == 9 and property 1 == 2, then global script
	//  0x23C on it with {0, params+0x28}; otherwise send -15
	//  with {params+0x28, params+0x30}. Mode 2: params+0x2C
	//  nonzero sends -16 with {params+0x2C} (saved-ref bail
	//  exits), then params+0x28 nonzero sends -16 with
	//  {0, params+0x28}. Mode 3 sends -21 with {params+0x2C,
	//  params+0x28}. Mode 4: params+0x30 nonzero journals 0xD6
	//  on CacheScriptNode and sends -3 to the Cache params+0x2AC
	//  object with {params+0x3D8-chain element at params+0x20,
	//  params+0x30}. Mode 6 (Cache params+0x5B4 > 0) sends -22
	//  null; mode 7 sends -23 null; mode 8 sends -24 null.
	//  Mode 9: params+0x30 zero sends -25 with {0, params+0x20,
	//  -1.0f}; otherwise GetWorldPos (@0x88CA80) on
	//  CacheScriptNode builds {x, y, z, 0} SetPos (@0x88D6C0) on
	//  the Cache params+0x284 object (saved-ref bail exits),
	//  journals 0xD6, then _86A250(0x48, {params+0x3D8-chain
	//  element, -1}) on it. Other modes return. Null guards are
	//  port-side.
	static void Helper_7EF620(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		auto send254 = [&](int scriptId, void* buf)
		{
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C),
			                 scriptId, buf);
		};
		auto journalCache150 = [&]()
		{
			if (CacheScriptNode)
			{
				CacheScriptNode->_86B4B0(0x150);
				if (CacheScriptNode->m_Parameters)
					CacheScriptNode->m_Parameters[0x5C0 / sizeof(uint32_t)] =
						params[0x24 / sizeof(uint32_t)];
			}
		};

		switch (params[0x08 / sizeof(uint32_t)])
		{
		case 0:
			journalCache150();
			{
				int buf[4] = {0, (int)params[0x28 / sizeof(uint32_t)],
				              (int)params[0x18 / sizeof(uint32_t)], 0};
				send254(-20, buf);
			}
			return;

		case 1:
		{
			bool triggered = false;
			Node* const obj30 = (Node*)(uintptr_t)params[0x30 / sizeof(uint32_t)];
			if (obj30)
			{
				int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
				((Entity*)obj30)->HasPropertyId(hasBuf);
				if (hasBuf[0] != 0)
				{
					uint32_t poll0 = 0;
					PollWord_869E80(obj30, 0, poll0);
					if (poll0 == 9)
					{
						uint32_t poll1 = 0;
						PollWord_869E80(obj30, 1, poll1);
						if (poll1 == 2)
						{
							int buf[2] = {0, (int)params[0x28 / sizeof(uint32_t)]};
							Trig86A340(obj30, 0x23C, buf);
							triggered = true;
						}
					}
				}
			}
			if (!triggered)
			{
				int buf[2] = { (int)params[0x28 / sizeof(uint32_t)],
				               (int)params[0x30 / sizeof(uint32_t)] };
				send254(-15, buf);
			}
			return;
		}

		case 2:
		{
			if (params[0x2C / sizeof(uint32_t)] != 0)
			{
				int sendWord = (int)params[0x2C / sizeof(uint32_t)];
				send254(-16, &sendWord);
				if (thread && thread->HasCallStackRef())
					return;
			}
			const uint32_t word28 = params[0x28 / sizeof(uint32_t)];
			if (word28 == 0)
				return;
			int buf[2] = {0, (int)word28};
			send254(-16, buf);
			return;
		}

		case 3:
		{
			int buf[2] = { (int)params[0x2C / sizeof(uint32_t)],
			               (int)params[0x28 / sizeof(uint32_t)] };
			send254(-21, buf);
			return;
		}

		case 4:
		{
			if (params[0x30 / sizeof(uint32_t)] == 0)
				return;
			Node* const target2AC = ParamNode(CacheScriptNode, 0x2AC);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xD6);
			Node* const obj = ElemAt(ParamWord(CacheScriptNode, 0x3D8),
			                         (int)params[0x20 / sizeof(uint32_t)], list65);
			int buf[2] = { (int)(uintptr_t)obj,
			               (int)params[0x30 / sizeof(uint32_t)] };
			SendScript869E60(target2AC, -3, buf);
			return;
		}

		case 5:
			if ((int32_t)ParamWord(CacheScriptNode, 0x5B4) >= 1)
				return;
			journalCache150();
			{
				int buf[4] = {0, (int)params[0x28 / sizeof(uint32_t)],
				              (int)params[0x18 / sizeof(uint32_t)], 0};
				send254(-20, buf);
			}
			return;

		case 6:
			if ((int32_t)ParamWord(CacheScriptNode, 0x5B4) <= 0)
				return;
			send254(-22, nullptr);
			return;

		case 7:
			send254(-23, nullptr);
			return;

		case 8:
			send254(-24, nullptr);
			return;

		case 9:
		{
			if (params[0x30 / sizeof(uint32_t)] == 0)
			{
				int buf[3] = {0, (int)params[0x20 / sizeof(uint32_t)],
				              (int)0xBF800000 /* -1.0f */};
				send254(-25, buf);
				return;
			}
			Node* const target284 = ParamNode(CacheScriptNode, 0x284);
			if (!target284 || !CacheScriptNode)
				return;
			Vector4f worldPos;
			CacheScriptNode->GetWorldPos(worldPos);
			Vector4f pos4(worldPos.x, worldPos.y, worldPos.z, 0.0f);
			target284->SetPos(pos4);
			if (thread && thread->HasCallStackRef())
				return;
			CacheScriptNode->_86B4B0(0xD6);
			Node* const obj = ElemAt(ParamWord(CacheScriptNode, 0x3D8),
			                         (int)params[0x20 / sizeof(uint32_t)], list65);
			int buf[2] = { (int)(uintptr_t)obj, -1 };
			target284->_86A250(0x48, buf);
			return;
		}

		default:
			return;
		}
	}

	//  Purpose: sound-settle helper @0x7EFA20 (cdecl (thread, 0);
	//  called by State_7EFAA0 and Helper_7EFAF0): runs
	//  Helper_7EF620; a saved callstack ref returns. Runs the
	//  @0x631E90 pair thunk under CommonTriggerScriptNode
	//  (documented no-op stub, pair {0, node} in the port);
	//  a saved callstack ref returns. Polls script-entity
	//  property 0x5B9 (@0x86A6A0) on the node+0x40 object: zero
	//  returns; nonzero journals 0x12 and zeroes params+0x50.
	static void Helper_7EFA20(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		Helper_7EF620(thread);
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
		node->_86B4B0(0x12);
		node->m_Parameters[0x50 / sizeof(uint32_t)] = 0;
	}

	//  Purpose: sound-activate helper @0x7EFAF0 (cdecl (thread,
	//  0); called by State_7EFB90): runs the @0x631F90 pair
	//  thunk under CommonTriggerScriptNode (documented no-op
	//  stub, pair {0, node} in the port); a saved callstack ref
	//  returns. params+0x3C float timer > 0 sends script -6
	//  (@0x869E60) to the CacheScriptNode params+0x254 node's
	//  params+0x50 object with {this node, 0x13, timer};
	//  otherwise runs Helper_7EFA20 under this node.
	static void Helper_7EFAF0(ScriptThread* thread)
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
			int buf[3] = { (int)(uintptr_t)node, 0x13, (int)0 };
			*(float*)&buf[2] = timer;
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50),
			                 -6, buf);
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_7EFA20(thread);
	}

	//  Purpose: sound-resolve helper @0x7EF140 (cdecl (thread,
	//  &out); called by states 0x7EF3D0/0x7EF5E0): three
	//  FindNode_Impl (@0x88EB60) phases on this node (journals
	//  2/8 for params+0x10 -> params+0x28, 3/0xA for
	//  params+0x14 -> params+0x30, 5/9 for params+0x1C ->
	//  params+0x2C), each repeated on the GetScene() node
	//  (@0x88C570) when the first find is zero; a saved
	//  callstack ref bails without writing *out. Then the
	//  @0x631940 pair thunk under CommonTriggerScriptNode
	//  (documented no-op stub): zero pair[0] writes *out = 0.
	//  Otherwise Helper_632060 (always pair[0] = 1 in the
	//  port's structural copy) writes *out = 1. While the
	//  VmPair stub leaves pair[0] = 0, the port takes the
	//  *out = 0 path (documented deviation, Lock Helper_7FBFE0
	//  precedent). Null guards are port-side.
	static void Helper_7EF140(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* const params = node->m_Parameters;

		auto findPhase = [&](int srcOffset, int dstOffset,
		                     uint32_t journalBefore, uint32_t journalAfter) -> bool
		{
			node->_86B4B0(journalBefore);
			{
				static const bool p0Log = std::getenv("TOD_P0_TRACE") != nullptr;
				if (p0Log)
					LogDump::LogA((char*)"P07EF140 node=%s srcOff=0x%x word=0x%x\n",
					              node->GetName() ? node->GetName() : "(null)", srcOffset,
					              params[srcOffset / sizeof(uint32_t)]);
			}
			int findArgs[2] = { 0, (int)params[srcOffset / sizeof(uint32_t)] };
			node->FindNode_Impl(findArgs);
			node->_86B4B0(journalAfter);
			params[dstOffset / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
				return false;
			if (findArgs[0] != 0)
				return true;
			Entity* const scene = node->GetScene();
			node->_86B4B0(journalBefore);
			int findArgs2[2] = { 0, (int)params[srcOffset / sizeof(uint32_t)] };
			if (scene)
				((Node*)scene)->FindNode_Impl(findArgs2);
			node->_86B4B0(journalAfter);
			params[dstOffset / sizeof(uint32_t)] = (uint32_t)findArgs2[0];
			return !thread->HasCallStackRef();
		};

		if (!findPhase(0x10, 0x28, 2, 8) && thread->HasCallStackRef())
			return;
		if (!findPhase(0x14, 0x30, 3, 0xA) && thread->HasCallStackRef())
			return;
		if (!findPhase(0x1C, 0x2C, 5, 9) && thread->HasCallStackRef())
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

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Sound", "Node", false, false);

		//  *(inst+0x60) = 0x7EF340 (native ctor).
		inst->SetField60(&Handler_7EF340);

		inst->AddMember(0x837, (char*)"0", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x896, nullptr, 0);
		inst->AddMember(0x897, nullptr, 0);
		inst->AddMember(0x898, (char*)"false", 0);
		inst->AddMember(0x899, nullptr, 0);
		inst->AddMember(0x89a, nullptr, 0);
		inst->AddMember(0x89b, (char*)"true", 0);
		inst->AddMember(0x89c, nullptr, 0);
		inst->AddMember(0x89d, nullptr, 0);
		inst->AddMember(0x89e, nullptr, 0);
		inst->AddMember(0x5b7, (char*)"56", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b5, nullptr, 0);

		inst->AddMethod(0x13b, &Handler_7EF340, &State_7EF3D0);
		inst->AddMethod(0x13c, &Handler_7EF340, &State_7EF490);
		inst->AddMethod(0x1a0, &Handler_7EF340, &State_7EFAA0);
		inst->AddMethod(0x1d7, &Handler_7EF340, &State_7EF5E0);
		inst->AddMethod(0x1e7, &Handler_7EF340, &State_7EF3C0);
		inst->AddMethod(0x1fb, &Handler_7EF340, &State_7EFB90);

		inst->AddLocal(&Handler_7EF340, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Sound::Create();
