// Trigger_Lock_To_Mounted_Weapon script class. Native ctor @0x7FC520: Scriptbaked
// ctor 0x48A530 ("Trigger_Lock_To_Mounted_Weapon", "Node", 0, 1),
// field_60 = 0x7FBE30, 14 AddMember calls (native order),
// 5 AddMethod calls (push order state, thread, id) and
// 2 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7FBE30, state 0x7FC280
//   method 0x13c: thread 0x7FBE30, state 0x7FBEB0
//   method 0x1d7: thread 0x7FBE30, state 0x7FC2F0
//   method 0x1e7: thread 0x7FBE30, state 0x7FBEA0
//   method 0x1fb: thread 0x7FBE30, state 0x7FC4E0
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x7FBE30.
class Trigger_Lock_To_Mounted_Weapon : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x7FBE30 when park-shaped,
	//  plus any byte-identical siblings): state 0 falls through,
	//  states 1/2 pop-wait via @48E8F0(2) (-1 pops the callstack,
	//  1 returns), any other state pops the callstack; park
	//  epilogue state=1, sleep flags, scene-time read, sleep-until
	//  -1 (HUD_menues Handler_6D8360 shape, same as
	//  Trigger_Root_Menu::ParkHandler).
	static void ParkHandler(ScriptThread* thread)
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
				if (result == -1)
				{
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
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

	//  Purpose: park field_60 and thread handler and local proc @0x7FBE30 (methods 0x13a, 0x13c, 0x1d7, 0x1e7, 0x1fb). Native body is the shared park shape; body in ParkHandler.
	static void Handler_7FBE30(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: lock thread handler @0x7FC340 (AddLocal proc;
	//  also the StoreMethodInformation target of State_7FC4E0):
	//  6-state machine on the current stack element's m_Current
	//  (jump table @0x7FC4BC). State 0 runs the SecuROM pair
	//  thunk @0x631F90 under CommonTriggerScriptNode (pair word
	//  aliases the thread argument slot natively; the port
	//  passes {0, node}) and gates pop(1); state 1 gates pop(1);
	//  states 2/3 gate pop(3), journal _86B4B0(6) on the stack
	//  node and subtract Scene::RealTimePassed (@0xA3DCC0) from
	//  the params+0x1C float timer. States 0-3 then share the
	//  timer check: timer > 0 re-arms state 2 with a frame wait
	//  (Scene::TotalFrames/NewFrameNumber + 1 by
	//  SceneTimeSynced); otherwise Helper_7FC0F0 runs under this
	//  node. State 4 (and the helper path) gates pop(4), runs
	//  the @0x631E90 pair thunk under CommonTriggerScriptNode
	//  and gates pop(5); state 5 enters at the pop(5) gate. The
	//  tail polls script-entity property 0x5B9 (@0x86A6A0) on the
	//  node+0x40 object: zero pops the callstack; nonzero
	//  journals _86B4B0(0xB), zeroes params+0x30 and pops. Gates
	//  call PopFromStackAndSetCurrent(k) (@0x48E8F0) when a saved
	//  callstack ref exists (-1 pops, 1 returns). Both thunks
	//  are documented no-op stubs. Null guard is port-side.
	static void Handler_7FC340(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;

		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			Thunk_631F90(thread, pair);
			const int r = gate(1);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			goto TIMER_CHECK;
		}

		case 1:
		{
			const int r = gate(1);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			goto TIMER_CHECK;
		}

		case 2:
		case 3:
		{
			const int r = gate(3);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			if (node)
				node->_86B4B0(6);
			if (params)
				*reinterpret_cast<float*>(&params[0x1C / sizeof(uint32_t)]) -= Scene::RealTimePassed;
			goto TIMER_CHECK;
		}

		case 4:
			goto POP4_GATE;

		case 5:
			goto POP5_GATE;

		default:
			goto POP_EXIT;
		}

	TIMER_CHECK:
		if (params &&
		    *reinterpret_cast<float*>(&params[0x1C / sizeof(uint32_t)]) > 0.0f)
		{
			thread->GetCurrentStackElement()->m_Current = 2;
			thread->SetFrameWait(thread->IsSceneTimeSynced()
				? Scene::TotalFrames + 1
				: Scene::NewFrameNumber + 1);
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_7FC0F0(thread);

	POP4_GATE:
	{
		const int r = gate(4);
		if (r == -1)
			goto POP_EXIT;
		if (r == 1)
			return;
	}
	{
		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Thunk_631E90(thread, pair);
	}

	POP5_GATE:
	{
		const int r = gate(5);
		if (r == -1)
			goto POP_EXIT;
		if (r == 1)
			return;
	}
	{
		Node* node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		uint32_t out5B9 = 0;
		if (node40)
			node40->GetScriptEntityPropertyValue(0x5B9, (uint8_t*)&out5B9);
		if (out5B9 == 0)
			goto POP_EXIT;
		if (node)
			node->_86B4B0(0xB);
		if (params)
			params[0x30 / sizeof(uint32_t)] = 0;
	}

	POP_EXIT:
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13A (@0x7FC280, objdump):
	//  runs Helper_7FBFE0 into a temp; when the result is zero
	//  and the CacheScriptNode params+0x254 node's params+0x90
	//  word is zero, polls IsDisabled (@0x88C8D0) on this node
	//  (result discarded), then journals _86B4B0(0xC) and zeroes
	//  params+0x34; tail decrease (@0x48CD50).
	static void State_7FC280(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_7FBFE0(thread, &tmp);
		if (tmp == 0 && node)
		{
			if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) == 0)
			{
				bool disabled = false;
				node->IsDisabled(&disabled);
			}
			node->_86B4B0(0xC);
			if (node->m_Parameters)
				node->m_Parameters[0x34 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7FBEB0, objdump):
	//  clears four params slots through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode — params+0x24 (journal 8), params+0x28
	//  (journal 9), params+0x2C (journal 0xA), params+0x10
	//  (journal 3) — writing each pair[0] back, with a saved-
	//  callstack-ref bail to the tail decrease between slots;
	//  a zeroed +0x24 or +0x10 slot also journals 0xC and zeroes
	//  params+0x34; tail decrease (@0x48CD50).
	static void State_7FBEB0(ScriptThread* thread, void*)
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

		const uint32_t cleared24 = clearSlot(0x24, 8);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (cleared24 == 0)
		{
			node->_86B4B0(0xC);
			params[0x34 / sizeof(uint32_t)] = 0;
		}

		clearSlot(0x28, 9);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		clearSlot(0x2C, 0xA);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		const uint32_t cleared10 = clearSlot(0x10, 3);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (cleared10 == 0)
		{
			node->_86B4B0(0xC);
			params[0x34 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7FC2F0, objdump):
	//  when params+0x34 is zero, runs Helper_7FBFE0 into a temp,
	//  journals _86B4B0(0xC) on this node and stores the result
	//  into params+0x34; tail decrease (@0x48CD50).
	static void State_7FC2F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x34 / sizeof(uint32_t)] == 0)
		{
			int tmp = 0;
			Helper_7FBFE0(thread, &tmp);
			node->_86B4B0(0xC);
			node->m_Parameters[0x34 / sizeof(uint32_t)] = (uint32_t)tmp;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7FBEA0, objdump):
	//  two-instruction tail decrease only (@0x48CD50).
	//  Verified faithful: native @0x7fbea0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_7FBEA0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7FC4E0, objdump):
	//  when CommonScriptNode params+0x30 is zero and params+0x34
	//  is nonzero, stores method information pairing
	//  Handler_7FBE30 -> Handler_7FC340 on CommonScriptNode with
	//  GlobalScriptsArray[327] (@0xA3BCC0) via the @0x48CE10
	//  wrapper (StoreMethodInformation field_4 = 0); tail
	//  decrease (@0x48CD50).
	static void State_7FC4E0(ScriptThread* thread, void*)
	{
		uint32_t* const params = CommonScriptNode ? CommonScriptNode->m_Parameters : nullptr;
		if (params && params[0x30 / sizeof(uint32_t)] == 0 &&
		    params[0x34 / sizeof(uint32_t)] != 0)
		{
			thread->StoreMethodInformation(&Handler_7FBE30, 0, &Handler_7FC340,
			                               CommonScriptNode,
			                               (Scriptbaked*)GlobalScriptsArray[327]);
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

	//  Purpose: AddScriptProperty (@0x869EA0) with null guards;
	//  stores one dword property on the target node.
	static void AddProp869EA0(Node* node, uint32_t propertyIndex, int value)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, (const uint32_t*)&value);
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

	//  Purpose: SecuROM slot thunk @0x631F90 (jmp *[0x12B0240]):
	//  paired-word resolve helper called by Handler_7FC340 state 0
	//  under CommonTriggerScriptNode with pair {thread-word, node}
	//  (native pair[0] aliases the thread argument slot; the port
	//  passes pair {0, node}); documented no-op stub
	//  (Trigger_Activate_Camera Thunk_631F90 precedent).
	static void Thunk_631F90(ScriptThread*, uint32_t*)
	{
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

	//  Purpose: lock-resolve helper @0x7FBFE0 (cdecl (thread,
	//  &out); called by states 0x7FC280/0x7FC2F0): probes this
	//  node under CommonTriggerScriptNode through the SecuROM
	//  pair thunk @0x631940 (documented no-op stub above); a zero
	//  pair[0] writes *out = 0. Otherwise the @0x632060
	//  name-resolve pair helper runs (always pair[0] = 1 in the
	//  port's structural copy), then FindNode_Impl (@0x88EB60)
	//  runs on this node with args {params+0x0C} between journals
	//  _86B4B0(2)/_86B4B0(3); the found word is stored to
	//  params+0x10. A saved callstack ref bails without writing
	//  *out; a nonzero found word writes *out = 1. When zero, the
	//  same find repeats on the GetScene() node (@0x88C570):
	//  nonzero writes *out = 1, zero writes *out = 0. While the
	//  VmPair stub leaves pair[0] = 0, the port takes the
	//  *out = 0 path (documented deviation). Null guards are
	//  port-side.
	static void Helper_7FBFE0(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* const params = node->m_Parameters;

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
		if (pair2[0] == 0)
		{
			*out = 0;
			return;
		}

		node->_86B4B0(2);
		int findArgs[1] = { (int)params[0x0C / sizeof(uint32_t)] };
		node->FindNode_Impl(findArgs);
		node->_86B4B0(3);
		params[0x10 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread->HasCallStackRef())
			return;
		if (findArgs[0] != 0)
		{
			*out = 1;
			return;
		}

		Entity* const scene = node->GetScene();
		node->_86B4B0(2);
		int findArgs2[1] = { (int)params[0x0C / sizeof(uint32_t)] };
		if (scene)
			((Node*)scene)->FindNode_Impl(findArgs2);
		node->_86B4B0(3);
		params[0x10 / sizeof(uint32_t)] = (uint32_t)findArgs2[0];
		if (thread->HasCallStackRef())
			return;
		*out = (findArgs2[0] != 0) ? 1 : 0;
	}

	//  Purpose: lock-mode helper @0x7FC0F0 (cdecl (thread, 0);
	//  called by Handler_7FC340's timer path under this node):
	//  mode = params+0x04. The params+0x10 node gets script
	//  property 0x20 (AddScriptProperty @0x869EA0): 0 in mode 0
	//  (bails first when params+0x10 is zero), 1 in mode 2 and in
	//  every other mode. Mode 0 then sends script -14
	//  (@0x869E60, arg word = the params+0x10 node) to the
	//  CacheScriptNode params+0x254 node, bails on a saved
	//  callstack ref, journals _86B4B0(0x2E) on the
	//  CacheScriptNode params+0x258 node, stores 1 into its
	//  params+0xFC and triggers global script 0x21C
	//  (@0x86A340) on the params+0x10 node. Mode 2 journals the
	//  0x258 node, stores 0 into its params+0xFC, sends script -7
	//  to the Cache254 node, bails on a saved callstack ref and
	//  triggers global script 0x21D on the params+0x10 node.
	//  Other modes only journal the 0x258 node and store 0 into
	//  its params+0xFC. Null guards are port-side.
	static void Helper_7FC0F0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const target = ParamNode(node, 0x10);
		const uint32_t mode = params[0x04 / sizeof(uint32_t)];

		Node* const cache258 = ParamNode(CacheScriptNode, 0x258);
		auto store258 = [&](uint32_t value)
		{
			if (cache258)
			{
				cache258->_86B4B0(0x2E);
				if (cache258->m_Parameters)
					cache258->m_Parameters[0xFC / sizeof(uint32_t)] = value;
			}
		};

		if (mode == 0)
		{
			if (!target)
				return;
			AddProp869EA0(target, 0x20, 0);
			int sendWord = (int)(uintptr_t)target;
			SendScript869E60(ParamNode(CacheScriptNode, 0x254), -14, &sendWord);
			if (thread->HasCallStackRef())
				return;
			store258(1);
			Trig86A340(target, 0x21C, nullptr);
			return;
		}

		AddProp869EA0(target, 0x20, 1);
		store258(0);
		if (mode == 2)
		{
			SendScript869E60(ParamNode(CacheScriptNode, 0x254), -7, nullptr);
			if (thread->HasCallStackRef())
				return;
			Trig86A340(target, 0x21D, nullptr);
		}
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Lock_To_Mounted_Weapon", "Node", false, true);

		//  *(inst+0x60) = 0x7FBE30 (native ctor).
		inst->SetField60(&Handler_7FBE30);

		inst->AddMember(0x837, (char*)"0", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x838, nullptr, 0);
		inst->AddMember(0x839, nullptr, 0);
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

		inst->AddMethod(0x13a, &Handler_7FBE30, &State_7FC280);
		inst->AddMethod(0x13c, &Handler_7FBE30, &State_7FBEB0);
		inst->AddMethod(0x1d7, &Handler_7FBE30, &State_7FC2F0);
		inst->AddMethod(0x1e7, &Handler_7FBE30, &State_7FBEA0);
		inst->AddMethod(0x1fb, &Handler_7FBE30, &State_7FC4E0);

		inst->AddLocal(&Handler_7FBE30, nullptr);
		inst->AddLocal(&Handler_7FC340, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Lock_To_Mounted_Weapon::Create();
