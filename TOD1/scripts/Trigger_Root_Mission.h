// Trigger_Root_Mission script class. Native ctor @0x800440: Scriptbaked
// ctor 0x48A530 ("Trigger_Root_Mission", "Node", 0, 1),
// field_60 = 0x7FFB60, 11 AddMember calls (native order),
// 8 AddMethod calls (push order state, thread, id) and
// 5 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x7FFB60, state 0x8003D0
//   method 0x1d7: thread 0x7FFB60, state 0x800080
//   method 0x204: thread 0x7FFCF0, state 0x7FFEA0
//   method 0x205: thread 0x7FFCF0, state 0x7FFFC0
//   method 0x209: thread 0x7FFBD0, state 0x7FFE70
//   method 0x20a: thread 0x7FFCF0, state 0x7FFF00
//   method 0x20b: thread 0x7FFCF0, state 0x7FFF60
//   method 0x20c: thread 0x7FFCF0, state 0x800020
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x7FFB60, 0x7FFCF0, 0x7FFBD0.
class Trigger_Root_Mission : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x7FFB60 when park-shaped,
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

	//  Purpose: park field_60 and thread handler and local proc @0x7FFB60 (methods 0x13a, 0x1d7). Native body is the shared park shape; body in ParkHandler.
	static void Handler_7FFB60(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: park thread handler and local proc @0x7FFCF0 (methods 0x204, 0x205, 0x20a, 0x20b, 0x20c). Native body is the shared park shape; body in ParkHandler.
	static void Handler_7FFCF0(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: park thread handler and local proc @0x7FFBD0 (methods 0x209). Native body is the shared park shape; body in ParkHandler.
	static void Handler_7FFBD0(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: local proc @0x7FFC40 (AddLocal; transition target
	//  of State_7FFE70): 4-state machine on the current stack
	//  element's m_Current (jump table @0x7FFCDC). State 0 sets
	//  m_Current = 1 and sleeps SetSleepTime(params+0x20 float,
	//  false) (@0x48F2E0). States 1/2 gate pop(2)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1 pops, 1 returns), send script -5
	//  (@0x869E60, arg word = params+0x24) to the CacheScriptNode
	//  params+0x254 node's params+0x3C object, then gate pop(3)
	//  the same way before popping. State 3 enters at the pop(3)
	//  gate. Every fall-through pops the callstack
	//  (@0x48E470).
	static void Handler_7FFC40(ScriptThread* thread)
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
			thread->GetCurrentStackElement()->m_Current = 1;
			if (params)
			{
				const float sleepTime = *reinterpret_cast<const float*>(&params[0x20 / sizeof(uint32_t)]);
				thread->SetSleepTime(sleepTime, false);
			}
			return;

		case 1:
		case 2:
		{
			const int r = gate(2);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			int sendWord = params ? (int)params[0x24 / sizeof(uint32_t)] : 0;
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C), -5, &sendWord);
			goto POP3_GATE;
		}

		case 3:
			goto POP3_GATE;

		default:
			goto POP_EXIT;
		}

	POP3_GATE:
	{
		const int r = gate(3);
		if (r == -1)
			goto POP_EXIT;
		if (r == 1)
			return;
	}

	POP_EXIT:
		thread->PopFromCallstack();
	}

	//  Purpose: local proc @0x7FFD60 (AddLocal; transition target
	//  of the mode states): 3-state machine on the current stack
	//  element's m_Current. State 0 requires this node's
	//  params+0x04 to equal CommonScriptNode params+0x84, then:
	//  params+0x1C == 0 with params+0x08 == 1 or 0xB sends
	//  script -5 (@0x869E60, args {params+0x14, 1}) to the
	//  CacheScriptNode params+0x25C node and falls into the
	//  state-1 gate; params+0x1C == 1 with params+0x08 == 2
	//  sends -5 the same way and falls into the state-2 gate;
	//  anything else pops. State 1 gates pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists): result 1 returns, anything else
	//  pops. State 2 gates pop(2) the same way. Every pop is
	//  PopFromCallstack (@0x48E470).
	static void Handler_7FFD60(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (!params)
		{
			thread->PopFromCallstack();
			return;
		}

		auto sendTo25C = [&]()
		{
			int buf[2] = { (int)params[0x14 / sizeof(uint32_t)], 1 };
			SendScript869E60(ParamNode(CacheScriptNode, 0x25C), -5, buf);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			if (params[0x04 / sizeof(uint32_t)] != ParamWord(CommonScriptNode, 0x84))
				goto POP_EXIT;
			if (params[0x1C / sizeof(uint32_t)] == 0)
			{
				if (params[0x08 / sizeof(uint32_t)] != 1 &&
				    params[0x08 / sizeof(uint32_t)] != 0xB)
					goto POP_EXIT;
				sendTo25C();
				goto GATE1;
			}
			if (params[0x1C / sizeof(uint32_t)] != 1 ||
			    params[0x08 / sizeof(uint32_t)] != 2)
				goto POP_EXIT;
			sendTo25C();
			goto GATE2;

		case 1:
			goto GATE1;

		case 2:
			goto GATE2;

		default:
			goto POP_EXIT;
		}

	GATE1:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(1);
			if (r == 1)
				return;
		}
		goto POP_EXIT;

	GATE2:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(2);
			if (r == 1)
				return;
		}

	POP_EXIT:
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13A (@0x8003D0,
	//  objdump): runs Helper_8001F0 into a temp; when the
	//  result is nonzero, stores method information pairing
	//  Handler_7FFB60 -> Handler_7FFBD0 (params+0x1C == 2) or
	//  Handler_7FFCF0 (otherwise) on this node with
	//  GlobalScriptsArray[327] via the @0x48CE10 wrapper
	//  (field_4 = 0); tail decrease (@0x48CD50). The native
	//  temp slot is uninitialized stack; the port zeroes it
	//  (port-side init).
	static void State_8003D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int tmp = 0;
		Helper_8001F0(thread, &tmp);
		if (tmp != 0)
		{
			const uint32_t mode1C = node && node->m_Parameters
				? node->m_Parameters[0x1C / sizeof(uint32_t)] : 0;
			thread->StoreMethodInformation(&Handler_7FFB60, 0,
			                               mode1C == 2 ? &Handler_7FFBD0 : &Handler_7FFCF0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[327]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x800080,
	//  objdump): when params+0x14 is 0x46, the CacheScriptNode
	//  params+0x25C index (params+0x38) is not -1 and the
	//  indexed chain object word at +0x08 is 2: journals
	//  _86B4B0(4) on the 0x25C node (twice), triggers global
	//  script 0x207 (@0x86A340) on the CacheScriptNode
	//  params+0x264 node's params+0x2C object with args
	//  {this node, 0xE, indexed-chain word at +0x20}, bails to
	//  the tail decrease on a saved callstack ref, else runs
	//  Helper_62E110 on this node's +0x40 word under
	//  CommonScriptNode. Otherwise the same 0x264 node's +0x2C
	//  object gets global script 0x200 with args {this node};
	//  a saved callstack ref or a +0x40 word equal to
	//  CommonScriptNode params+0x84 bails to the tail decrease,
	//  else Helper_62E140 runs on the +0x40 word under
	//  CommonScriptNode. The index scales by
	//  *(int32*)(GlobalScriptsArray[290] @0xA3BC2C + 0x24);
	//  the 0x207 word indexes by scale * 0x118 bytes into the
	//  params+0x1C chain's second level. Tail decrease
	//  (@0x48CD50) on every path. Null/index-chain guards are
	//  port-side.
	static void State_800080(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x14 / sizeof(uint32_t)] == 0x46)
		{
			Node* const cache25C = ParamNode(CacheScriptNode, 0x25C);
			const uint32_t index = ParamWord(cache25C, 0x38);
			if ((int32_t)index != -1)
			{
				if (cache25C)
					cache25C->_86B4B0(4);
				const uint32_t word1C = ParamWord(cache25C, 0x1C);
				const int32_t scale = *(const int32_t*)((const char*)GlobalScriptsArray[290] + 0x24);
				const int32_t scaled = (int32_t)index * scale;
				uint32_t obj = 0;
				if (word1C)
				{
					const uint32_t mid = *(const uint32_t*)(uintptr_t)(word1C + 4);
					if (mid)
					{
						const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
						if (base)
							obj = *(const uint32_t*)(uintptr_t)(base + (uint32_t)scaled * 4);
					}
				}
				if (obj && *(const uint32_t*)(uintptr_t)(obj + 8) == 2)
				{
					Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x2C);
					if (cache25C)
						cache25C->_86B4B0(4);
					const int32_t scaled118 = scale * 0x118;
					uint32_t word = 0;
					if (word1C)
					{
						const uint32_t mid = *(const uint32_t*)(uintptr_t)(word1C + 4);
						if (mid)
						{
							const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
							if (base)
							{
								const uint32_t slotPtr = *(const uint32_t*)(uintptr_t)(base + (uint32_t)scaled118);
								if (slotPtr)
									word = *(const uint32_t*)(uintptr_t)(slotPtr + 0x20);
							}
						}
					}
					int buf[3] = { (int)(uintptr_t)node, 0xE, (int)word };
					Trig86A340(target, 0x207, buf);
					if (!thread->HasCallStackRef())
					{
						int slot = (int)*(const uint32_t*)((const char*)node + 0x40);
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E110(thread, &slot);
					}
					thread->DecreaseStateMessageCount();
					return;
				}

				int slot = (int)(uintptr_t)node;
				Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x2C), 0x200, &slot);
				if (!thread->HasCallStackRef())
				{
					const uint32_t node40 = *(const uint32_t*)((const char*)node + 0x40);
					if (ParamWord(CommonScriptNode, 0x84) != node40)
					{
						int slot40 = (int)node40;
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E140(thread, &slot40);
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x204 (@@0x7FFEA0, objdump):
	//  journals _86B4B0(0) on this node, stores ArgWord(args)
	//  into params+0x04, journals _86B4B0(1), stores 1 into
	//  params+0x08, stores method information pairing
	//  Handler_7FFCF0 -> Handler_7FFD60 on this node with
	//  GlobalScriptsArray[327] (@0xA3BCF0) via the @0x48CE10
	//  wrapper (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7FFEA0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0);
			node->m_Parameters[0x04 / sizeof(uint32_t)] = ArgWord(args);
			node->_86B4B0(1);
			node->m_Parameters[0x08 / sizeof(uint32_t)] = 1;
		}
		thread->StoreMethodInformation(&Handler_7FFCF0, 0, &Handler_7FFD60,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[327]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x205 (@@0x7FFFC0, objdump):
	//  journals _86B4B0(0) on this node, stores ArgWord(args)
	//  into params+0x04, journals _86B4B0(1), stores 0xB into
	//  params+0x08, stores method information pairing
	//  Handler_7FFCF0 -> Handler_7FFD60 on this node with
	//  GlobalScriptsArray[327] (@0xA3BCF0) via the @0x48CE10
	//  wrapper (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7FFFC0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0);
			node->m_Parameters[0x04 / sizeof(uint32_t)] = ArgWord(args);
			node->_86B4B0(1);
			node->m_Parameters[0x08 / sizeof(uint32_t)] = 0xB;
		}
		thread->StoreMethodInformation(&Handler_7FFCF0, 0, &Handler_7FFD60,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[327]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x209 (@0x7FFE70,
	//  objdump): stores method information pairing
	//  Handler_7FFBD0 -> Handler_7FFC40 on this node with
	//  GlobalScriptsArray[327] (@0xA3BCF0) via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_7FFE70(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7FFBD0, -1, &Handler_7FFC40,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[327]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x20A (@@0x7FFF00, objdump):
	//  journals _86B4B0(0) on this node, stores ArgWord(args)
	//  into params+0x04, journals _86B4B0(1), stores 0 into
	//  params+0x08, stores method information pairing
	//  Handler_7FFCF0 -> Handler_7FFD60 on this node with
	//  GlobalScriptsArray[327] (@0xA3BCF0) via the @0x48CE10
	//  wrapper (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7FFF00(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0);
			node->m_Parameters[0x04 / sizeof(uint32_t)] = ArgWord(args);
			node->_86B4B0(1);
			node->m_Parameters[0x08 / sizeof(uint32_t)] = 0;
		}
		thread->StoreMethodInformation(&Handler_7FFCF0, 0, &Handler_7FFD60,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[327]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x20B (@@0x7FFF60, objdump):
	//  journals _86B4B0(0) on this node, stores ArgWord(args)
	//  into params+0x04, journals _86B4B0(1), stores 2 into
	//  params+0x08, stores method information pairing
	//  Handler_7FFCF0 -> Handler_7FFD60 on this node with
	//  GlobalScriptsArray[327] (@0xA3BCF0) via the @0x48CE10
	//  wrapper (field_4 = 0); tail decrease (@0x48CD50).
	static void State_7FFF60(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0);
			node->m_Parameters[0x04 / sizeof(uint32_t)] = ArgWord(args);
			node->_86B4B0(1);
			node->m_Parameters[0x08 / sizeof(uint32_t)] = 2;
		}
		thread->StoreMethodInformation(&Handler_7FFCF0, 0, &Handler_7FFD60,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[327]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x20C (@@0x800020, objdump):
	//  journals _86B4B0(0) on this node, stores ArgWord(args)
	//  into params+0x04, journals _86B4B0(1), stores 0xC into
	//  params+0x08, stores method information pairing
	//  Handler_7FFCF0 -> Handler_7FFD60 on this node with
	//  GlobalScriptsArray[327] (@0xA3BCF0) via the @0x48CE10
	//  wrapper (field_4 = 0); tail decrease (@0x48CD50).
	static void State_800020(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0);
			node->m_Parameters[0x04 / sizeof(uint32_t)] = ArgWord(args);
			node->_86B4B0(1);
			node->m_Parameters[0x08 / sizeof(uint32_t)] = 0xC;
		}
		thread->StoreMethodInformation(&Handler_7FFCF0, 0, &Handler_7FFD60,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[327]);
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

	//  Purpose: VM pair helper @0x62E110 (barrel_respawn_manager
	//  Helper_62E110 precedent): clear the target node's
	//  Disable bit via SetFlags(flags & 0xFFE), unless the
	//  CommonScriptNode parameter at +0x88 is set. Runs on
	//  *targetSlot as a Node*; the thread argument is unused
	//  and CurrentScriptNode has been set to CommonScriptNode
	//  by the caller.
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		if (CommonScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;

		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;

		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: disable-flag helper @0x62E140 (bird_root
	//  Helper_62E140 precedent): node = CurrentScriptNode
	//  (native sets it to CommonScriptNode before the call);
	//  target = *targetSlot. Bail when target == node
	//  params+0x84, node params+0x88 != 0, or target == 0;
	//  else target SetFlags((flags & 0xFFE) | 1) (sets the
	//  Disable bit 0).
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	//  Purpose: mission-resolve helper @0x8001F0 (cdecl (thread,
	//  &out); called by State_8003D0): mode = params+0x14.
	//  Mode 0x46 resolves the CacheScriptNode params+0x25C node's
	//  params+0x38 index: -1 falls straight to the name phase.
	//  Otherwise journals _86B4B0(4) on the 0x25C node and
	//  indexes the params+0x1C chain by (index *
	//  *(int32*)(GlobalScriptsArray[290] @0xA3BC2C + 0x24)):
	//  an object whose +0x08 word is 2 sends script -4
	//  (@0x869E60, arg word = this node) to the 0x25C node;
	//  otherwise, when this node's +0x40 word differs from
	//  CommonScriptNode params+0x84, Helper_62E140 runs on it
	//  under CommonScriptNode. The send and disable paths bail
	//  to the epilogue (freeing the pooled name word, *out
	//  untouched) on a saved callstack ref; equality goes
	//  straight to the name phase. Modes other than 0x46 send
	//  -4 directly, then bail on a saved callstack ref. Name
	//  phase: pools the name of the node+0x44 object
	//  (GetName @0x48C3E0, PoolStrdup @0x488290(., 0x2D, 0)),
	//  runs tSTRING PerformOperation 8/7 on the name word and,
	//  when the index result exceeds 10, operations 10/1 (the
	//  latter against the "actionsound" literal), frees the
	//  released word (@0x4778D0) and, when the operation-10 word
	//  is nonzero, journals _86B4B0(8) on this node and stores
	//  the node+0x44 word into params+0x24. Writes *out = 1 and
	//  frees the pooled name on exit. Structural port:
	//  tSTRING PerformOperation is the DataType base no-op in
	//  the port, so the buffers stay zero-initialized and the
	//  params+0x24 store is not reached here (documented
	//  deviation; Trigger_Activate_Camera Helper_632060
	//  precedent). Null/index-chain guards are port-side.
	static void Helper_8001F0(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* const params = node->m_Parameters;
		uint32_t nameWord = 0;

		auto sendTo25C = [&]()
		{
			int sendWord = (int)(uintptr_t)node;
			SendScript869E60(ParamNode(CacheScriptNode, 0x25C), -4, &sendWord);
		};
		auto bailToEpilogue = [&]() -> bool
		{
			if (!thread->HasCallStackRef())
				return false;
			ReleaseStringWord_4778D0(nameWord);
			return true;
		};

		if (params[0x14 / sizeof(uint32_t)] == 0x46)
		{
			Node* const cache25C = ParamNode(CacheScriptNode, 0x25C);
			const uint32_t index = ParamWord(cache25C, 0x38);
			if ((int32_t)index != -1)
			{
				if (cache25C)
					cache25C->_86B4B0(4);
				const uint32_t word1C = ParamWord(cache25C, 0x1C);
				const int32_t scale = *(const int32_t*)((const char*)GlobalScriptsArray[290] + 0x24);
				const int32_t scaled = (int32_t)index * scale;
				uint32_t obj = 0;
				if (word1C)
				{
					const uint32_t mid = *(const uint32_t*)(uintptr_t)(word1C + 4);
					if (mid)
					{
						const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
						if (base)
							obj = *(const uint32_t*)(uintptr_t)(base + (uint32_t)scaled * 4);
					}
				}
				const uint32_t objWord8 = obj ? *(const uint32_t*)(uintptr_t)(obj + 8) : 0;
				if (objWord8 == 2)
				{
					sendTo25C();
					if (bailToEpilogue())
						return;
				}
				else
				{
					const uint32_t node40 = *(const uint32_t*)((const char*)node + 0x40);
					if (ParamWord(CommonScriptNode, 0x84) != node40)
					{
						int slot = (int)node40;
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E140(thread, &slot);
						if (bailToEpilogue())
							return;
					}
				}
			}
		}
		else
		{
			sendTo25C();
			if (bailToEpilogue())
				return;
		}

		const uint32_t node44 = *(const uint32_t*)((const char*)node + 0x44);
		if (node44 != 0)
		{
			const char* const nodeName = ((Node*)(uintptr_t)node44)->GetName();
			nameWord = nodeName ? PoolStrdup_488290(nodeName) : 0;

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
						node->_86B4B0(8);
						params[0x24 / sizeof(uint32_t)] = node44;
					}
				}
			}
		}

		*out = 1;
		ReleaseStringWord_4778D0(nameWord);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Root_Mission", "Node", false, true);

		//  *(inst+0x60) = 0x7FFB60 (native ctor).
		inst->SetField60(&Handler_7FFB60);

		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x7fd, nullptr, 0);
		inst->AddMember(0x6a8, (char*)"true", 0);
		inst->AddMember(0x6a9, (char*)"false", 0);
		inst->AddMember(0x7fe, (char*)"-1", 0);
		inst->AddMember(0x7ff, (char*)"-1", 0);
		inst->AddMember(0x800, (char*)"0", 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x5b9, (char*)"false", 0);
		inst->AddMember(0x802, (char*)"false", 0);

		inst->AddMethod(0x13a, &Handler_7FFB60, &State_8003D0);
		inst->AddMethod(0x1d7, &Handler_7FFB60, &State_800080);
		inst->AddMethod(0x204, &Handler_7FFCF0, &State_7FFEA0);
		inst->AddMethod(0x205, &Handler_7FFCF0, &State_7FFFC0);
		inst->AddMethod(0x209, &Handler_7FFBD0, &State_7FFE70);
		inst->AddMethod(0x20a, &Handler_7FFCF0, &State_7FFF00);
		inst->AddMethod(0x20b, &Handler_7FFCF0, &State_7FFF60);
		inst->AddMethod(0x20c, &Handler_7FFCF0, &State_800020);

		inst->AddLocal(&Handler_7FFB60, nullptr);
		inst->AddLocal(&Handler_7FFBD0, nullptr);
		inst->AddLocal(&Handler_7FFC40, nullptr);
		inst->AddLocal(&Handler_7FFCF0, nullptr);
		inst->AddLocal(&Handler_7FFD60, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Root_Mission::Create();
