//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x654660, Handler_6527A0 @0x6527A0 (field_60; methods
//    0x13A/0x13B/0x1F4/0x1F5/0x233/0x379), State_652810 @0x652810
//    (0x13A), State_652900 @0x652900 (0x13B), State_652940 @0x652940
//    (0x1F4), State_652970 @0x652970 (0x1F5), State_6529A0 @0x6529A0
//    (0x233), State_654610 @0x654610 (0x379), and the taxi driver
//    thread Local_6529D0 @0x6529D0 (installed by State_654610).
//
//  Taxi point data script (parent Node): eleven members
//  (0xEA2 null, 0x1392 "1", 0xE9F "2", 0x1393 true, 0x5B6/0xBD5
//  null, 0x1394..0x1397 null, 0xBD4 false) and thirteen locals
//  (slot 0 under the park handler, then the driver's twelve-word
//  frame). Method 0x13A resolves "Teleport_Taxi_Leaving_after_
//  drop_off" under the parent and "TAXIspeech" under this node,
//  copying the found node's world position/orientation into
//  params+0x1C/+0x28. The driver Local_6529D0 (12-word frame,
//  list local at slot 5) drives the taxi speech/presence flow:
//  scene triggers build the speaker, colour/list checks gate the
// .Cache254 speech sends, a QuadTreeQuery gathers nearby nodes to
//  retarget, the found taxi node is repositioned and user-typed,
//  and the speech names in params+0x14 are refreshed from the
//  Cache+0x460/+0x464 lists before the timed slot-9 wait cycle.
//  Null guards are port-side (native dereferences directly).
class database_taxipoint : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)];
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: read a scalar parameter word at a node's parameters
	//  byteOffset (0 when the node has no parameters).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out), out zeroed first.
	static void PollWord_869E80(Node* node, const int propertyId, int& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyId, &out);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to the
	//  target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: native @0x62E110 flag helper (HUD_countdown copy):
	//  clear the target node's Disable bit via SetFlags(flags &
	//  0xFFE) unless Common params+0x88 is set.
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

	//  Purpose: native @0x62E140 flag helper (character_root copy):
	//  set the target node's Disable bit via SetFlags((flags &
	//  0xFFE) | 1) unless target is this node's params+0x84,
	//  params+0x88 is set, or target is null. This node's word is
	//  CommonScriptNode here (the driver swaps it before calling).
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

	//  Purpose: element word of a list handle: [[list+4]+4] plus
	//  index*elemSize words (Goodie_Default ListElemWord shape).
	static uint32_t ListElemWord(const uint32_t listHandle, DataType* type, const int index)
	{
		if (!listHandle || listHandle < 0x1000000)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listHandle + 4);
		if (!mid || mid < 0x1000000)
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base || base < 0x1000000)
			return 0;
		const int scale = type ? *(const int*)((const char*)type + 0x24) : 0;
		return *(const uint32_t*)(uintptr_t)(base + 4 * index * scale);
	}

	//  Purpose: pool strdup model for native @0x488290 (Combo_Ctrl
	//  PoolStrdup_488290 copy), used by StringCloneOut_5145F0.
	static uint32_t PoolStrdup_488290(const char* src)
	{
		if (!src)
			return 0;
		char* const copy = new char[std::strlen(src) + 1];
		std::strcpy(copy, src);
		return (uint32_t)(uintptr_t)copy;
	}

	//  Purpose: native @0x5145F0 string clone-out (cdecl
	//  (&srcWord, &outWord), ecx = tSTRING): out = src ? pool strdup
	//  of the source string : 0 (Combo_Ctrl copy).
	static uint32_t StringCloneOut_5145F0(const uint32_t srcWord)
	{
		if (!srcWord)
			return 0;
		return PoolStrdup_488290((const char*)(uintptr_t)srcWord);
	}

	//  Purpose: native @0x4014B0 string-word release (one-arg
	//  wrapper of @0x4778D0 ReleaseMemory, Combo_Ctrl copy): frees
	//  the owned string copy; the slot is overwritten by callers.
	static void ReleaseStringWord_4014B0(const uint32_t word)
	{
		if (word)
			delete[] (char*)(uintptr_t)word;
	}

	//  Purpose: park handler @0x6527A0 (field_60; thread handler for
	//  all six methods): state 0 falls into the park epilogue,
	//  states 1/2 gate PopFromStackAndSetCurrent(2) when a saved
	//  callstack ref exists (-1 releases, 1 returns), any other
	//  state releases. No AdjustStackSize and no stack-size drop.
	//  Park epilogue: state = 1, Sleeping set / SleepRealTime
	//  cleared, scene time read, sleep until -1.
	static void Handler_6527A0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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

	//  Purpose: paired state for method 0x13A (@0x652810, objdump):
	//  FindNode_Impl under the parent for
	//  "Teleport_Taxi_Leaving_after_drop_off" (journal 5, stored to
	//  params+0x18); when a saved callstack ref appears, bail to the
	//  Decrease tail. When found, copy its world position (@0x88CA80,
	//  journal 6) to params+0x1C..+0x24 and its world orientation
	//  (@0x88CAE0, journal 7) to params+0x28..+0x34, bailing after
	//  each when a saved ref appears. Finally FindNode_Impl under
	//  this node for "TAXIspeech" (journal 8, stored to params+0x38).
	//  Decrease tail.
	static void State_652810(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		int findArgs[2] = {0, (int)(uintptr_t)"Teleport_Taxi_Leaving_after_drop_off"};
		if (node->m_Parent)
			node->m_Parent->FindNode_Impl(findArgs);
		node->_86B4B0(5);
		params[0x18 / sizeof(uint32_t)] = (uint32_t)findArgs[0];

		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (findArgs[0] != 0)
		{
			Node* const found = (Node*)(uintptr_t)findArgs[0];
			Vector4f pos;
			found->GetWorldPos(pos);
			node->_86B4B0(6);
			params[0x1C / sizeof(uint32_t)] = *(const uint32_t*)&pos.x;
			params[0x20 / sizeof(uint32_t)] = *(const uint32_t*)&pos.y;
			params[0x24 / sizeof(uint32_t)] = *(const uint32_t*)&pos.z;

			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			uint32_t orientWords[4] = {0, 0, 0, 0};
			found->GetWorldOrient((int*)orientWords);
			node->_86B4B0(7);
			params[0x28 / sizeof(uint32_t)] = orientWords[0];
			params[0x2C / sizeof(uint32_t)] = orientWords[1];
			params[0x30 / sizeof(uint32_t)] = orientWords[2];
			params[0x34 / sizeof(uint32_t)] = orientWords[3];

			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		int findArgs2[2] = {0, (int)(uintptr_t)"TAXIspeech"};
		node->FindNode_Impl(findArgs2);
		node->_86B4B0(8);
		params[0x38 / sizeof(uint32_t)] = (uint32_t)findArgs2[0];

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x652900, objdump):
	//  when the raw word at node+0x28 has bit 0 clear, send script
	//  -5 (@0x869E60) to the Cache params+0x294 node with {this
	//  node}; Decrease tail.
	static void State_652900(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t flagWord = 0;
		if (node)
			flagWord = *(const uint32_t*)((const char*)node + 0x28);
		if ((flagWord & 1) == 0)
		{
			int sendBuf = (int)(uintptr_t)node;
			SendScript869E60(ParamNode(CacheScriptNode, 0x294), -5, &sendBuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1F4 (@0x652940, objdump):
	//  send script -5 (@0x869E60) to the Cache params+0x294 node
	//  with {this node}; Decrease tail.
	static void State_652940(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int sendBuf = (int)(uintptr_t)node;
		SendScript869E60(ParamNode(CacheScriptNode, 0x294), -5, &sendBuf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1F5 (@0x652970, objdump):
	//  send script -6 (@0x869E60) to the Cache params+0x294 node
	//  with {this node}; Decrease tail.
	static void State_652970(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int sendBuf = (int)(uintptr_t)node;
		SendScript869E60(ParamNode(CacheScriptNode, 0x294), -6, &sendBuf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x233 (@0x6529A0, objdump):
	//  send script -7 (@0x869E60) to the Cache params+0x294 node
	//  with the caller's first args word; Decrease tail.
	static void State_6529A0(ScriptThread* thread, void* args)
	{
		int sendBuf = args ? *(const int*)args : 0;
		SendScript869E60(ParamNode(CacheScriptNode, 0x294), -7, &sendBuf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x379 (@0x654610, objdump):
	//  journals 9 on the current node, stores the first args word
	//  to params+0x3C, installs the Handler_6527A0 ->
	//  Local_6529D0 pair in phase 0 (@0x48CE10) against
	//  GlobalScriptsArray[12] (@0xA3B7D4) on the current node;
	//  Decrease tail.
	static void State_654610(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(9);
		if (node && node->m_Parameters && args)
			node->m_Parameters[0x3C / sizeof(uint32_t)] = *(const uint32_t*)args;
		thread->StoreMethodInformation(&Handler_6527A0, 0, &Local_6529D0,
		                               node, (Scriptbaked*)GlobalScriptsArray[12]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: taxi driver thread @0x6529D0 (installed by
	//  State_654610 via StoreMethodInformation; jump table
	//  @0x654510, states 0..0x3E): a 12-word frame (slot 5 is the
	//  GlobalScriptsArray[65] list local, slot 9 a float timer).
	//  Every gate pops its index when a saved callstack ref exists
	//  (-1 releases: Delete slot 5, drop 12 words, pop; 1 returns).
	//  State 0 adjusts by 12, ReturnNews slot 5, sends script -60
	//  to the Cache+0x254 params+0x3C node with {that node} and
	//  stores the returned buffer word in slot 0. States 1-6 build
	//  the scene speaker (scene TriggerScript 0x49/0x4E {scene,1}
	//  -> slot 2), compare it against the Cache+0x464 list element
	//  at params+0x0C (journal 0xF9 on Cache), and conditionally
	//  fire 0xDB and sends -5/-14/-51 to the Cache+0x254
	//  params+0x3C node (journal 0x40 + params+0x114 = 1 there).
	//  States 7-8 fire TriggerScript 0x53/0xAB on the Cache+0x254
	//  params+0x30 node's params+0x10 and send -9 {1} to the
	//  Cache+0x258 node. States 9-0x13, when params+0x18 is set,
	//  poll its property 3 into slot 3, fire 0x2AB on it, send -10
	//  to the Cache+0x254 params+0x40 node, clear its script
	//  properties 0x31/0x3A, QuadTreeQuery over
	//  {params+0x1C..+0x24, property 0x1F, 0x300204, 1} into slot 5,
	//  and walk the results (property-0 == 9 or property 5 nodes
	//  get 0x2AB, a -10 send, and Helper_62E140 unless they are the
	//  Common params+0x84 node); then SetWorldPos/Orient the
	//  params+0x18 node from params+0x1C/+0x28, set its user type
	//  | 0x200, property 0x287 = 0, fire 0x161, and Helper_62E140 it
	//  unless it is the Common params+0x84 node. States 0x14-0x1A
	//  send -20 {this} to the Cache+0x254 params+0x48 node, rebuild
	//  the scene speaker into slots 8/2 (selectors 0/1), refresh
	//  params+0x14 from the Cache+0x460/+0x464 elements' names
	//  (journal 0xF8/0xF9 on Cache, journal 4 on the clone word,
	//  fire 0x273 on the Cache+0x254 params+0x4C node) when they
	//  differ, fire 0x407 there, set its property 0x12 = 0, then
	//  frame-wait in state 0x1A. States 0x1B-0x25 disable-flag the
	//  Cache+0x314 node (Helper_62E110), set its property 0x28 =
	//  1.0, send -9 with decay floats, send -20/-9 onward, zero
	//  slot 9, fire 0x236 on the params+0x18 node and the
	//  property-0x27F/-13/0x280/-14/0x300 chain on the Cache+0x254
	//  params+0x40 node. The slot-9 timed cycle (states 0x26-0x35
	//  and 0x36-0x38) accumulates Scene::TimePassed while slot 9 <
	//  0.6 (polling property 3 gate sends -14/-9), sleeps 0.1s in
	//  state 0x2C, 0.5s in state 0x2F and 1.0s in state 0x32 (with
	//  the -8 decay sends), sets slot 9 = 1000 above 1000.0, and
	//  converges on the tail: slot 10 = 10.0/slot 11 = 1.0, property
	//  0x34 = 0 and fire 0x19D on the params+0x18 node, the
	//  Cache+0x3D8 element-550 send -15 when params+0x10 is set
	//  (journal 0xD6 on Cache), scene TriggerScript 0x47/0x4C,
	//  sends -15/-9, and gate 0x3E falls into the release tail.
	static void Local_6529D0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto slot = [&](int index) -> int& { return thread->StackSlotAt(localOffset + (unsigned int)index); };
		auto slotF = [&](int index) -> float& { return *(float*)&thread->StackSlotAt(localOffset + (unsigned int)index); };
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		auto release = [&]()
		{
			if (list65)
				list65->Delete((char*)&slot(5));
			for (int i = 0; i < 12; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		//  0 = continue, 1 = plain return, -1 = release (native gate).
		auto gate = [&](int words) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(words);
			if (r == -1)
				return -1;
			if (r == 1)
				return 1;
			return 0;
		};
		auto gateDone = [&](int words) -> bool
		{
			const int r = gate(words);
			if (r == 0)
				return false;
			if (r == -1)
				release();
			return true;
		};
		auto frameWait = [&](int state)
		{
			thread->GetCurrentStackElement()->m_Current = (unsigned int)state;
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};

		const int entry = (int)thread->GetCurrentStackElement()->m_Current;
		if (entry == 0) goto L0;
		if (entry == 1) goto L1;
		if (entry == 2) goto L2;
		if (entry == 3) goto L3;
		if (entry == 4) goto L4;
		if (entry == 5) goto L5;
		if (entry == 6) goto L6;
		if (entry == 7) goto L7;
		if (entry == 8) goto L8;
		if (entry == 9) goto L9;
		if (entry == 10) goto L10;
		if (entry == 11) goto Lloop;
		if (entry == 12) goto Lloop;
		if (entry == 13) goto Lloop;
		if (entry == 14) goto Lloop;
		if (entry == 15) goto Lloop;
		if (entry == 16) goto L16;
		if (entry == 17) goto L17;
		if (entry == 18) goto L18;
		if (entry == 19) goto L19;
		if (entry == 20) goto L20;
		if (entry == 21) goto L21;
		if (entry == 22) goto Lgate22;
		if (entry == 23) goto L23;
		if (entry == 24) goto L24;
		if (entry == 25) goto L25;
		if (entry == 26) goto L26;
		if (entry == 27) goto L27;
		if (entry == 28) goto L28;
		if (entry == 29) goto L29;
		if (entry == 30) goto L30;
		if (entry == 31) goto L31;
		if (entry == 32) goto L32;
		if (entry == 33) goto L33;
		if (entry == 34) goto L34;
		if (entry == 35) goto L35;
		if (entry == 36) goto L36;
		if (entry == 37) goto L37;
		if (entry == 38) goto L38;
		if (entry == 39) goto L39;
		if (entry == 40) goto L40;
		if (entry == 41) goto L41;
		if (entry == 42) goto L42;
		if (entry == 43) goto L43;
		if (entry == 44) goto L44;
		if (entry == 45) goto L45;
		if (entry == 46) goto L46;
		if (entry == 47) goto L47;
		if (entry == 48) goto L48;
		if (entry == 49) goto L49;
		if (entry == 50) goto L50;
		if (entry == 51) goto L51;
		if (entry == 52) goto L52;
		if (entry == 53) goto L53;
		if (entry == 54) goto L54;
		if (entry == 55) goto L55;
		if (entry == 56) goto L56;
		if (entry == 57) goto L57;
		if (entry == 58) goto L58;
		if (entry == 59) goto L59;
		if (entry == 60) goto L60;
		if (entry == 61) goto L61;
		if (entry == 62) goto L62;
		goto Lrelease;

	L0:
		thread->AdjustStackSize(12);
		if (list65)
			list65->ReturnNew((char*)&slot(5));
		{
			uint32_t sendWord = ParamWord(ParamNode(CacheScriptNode, 0x254), 0x3C);
			SendScript869E60((Node*)(uintptr_t)sendWord, -60, &sendWord);
			slot(0) = (int)sendWord;
		}
	L1:
		if (gateDone(1)) return;
		slot(1) = 0;
		{
			Entity* const scene = node->GetScene();
			int buf[2] = {(int)(uintptr_t)scene, 1};
			if (scene)
				((Node*)scene)->TriggerScript(0x49, 0x4E, (const uint8_t*)buf);
			slot(2) = buf[0];
		}
	L2:
		if (gateDone(2)) return;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xF9);
		slot(1) = (slot(2) != (int)ListElemWord(ParamWord(CacheScriptNode, 0x464), list65,
		                                         (int)params[0x0C / sizeof(uint32_t)])) ? 1 : slot(1);
		if (slot(2) != (int)ListElemWord(ParamWord(CacheScriptNode, 0x464), list65,
		                                  (int)params[0x0C / sizeof(uint32_t)]) &&
		    params[0x38 / sizeof(uint32_t)] != 0 && slot(0) == 0)
		{
			if (Node* const t = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C))
				t->TriggerGlobalScript(0xDB, nullptr);
			goto L3;
		}
		goto Lslot1;
	L3:
		if (gateDone(3)) return;
		{
			int sendBuf = (int)params[0x38 / sizeof(uint32_t)];
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C), -5, &sendBuf);
		}
		goto L4;
	L4:
		if (gateDone(4)) return;
		slot(0) = 1;
	Lslot1:
		if (slot(1) != 0)
		{
			int sendBuf = 0;
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C), -14, &sendBuf);
			goto L5;
		}
		goto Lslot0;
	L5:
		if (gateDone(5)) return;
		if (Node* const t = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C))
		{
			t->_86B4B0(0x40);
			if (t->m_Parameters)
				t->m_Parameters[0x114 / sizeof(uint32_t)] = 1;
		}
	Lslot0:
		if (slot(0) != 0)
		{
			int sendBuf = 0;
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C), -51, &sendBuf);
			goto L6;
		}
		goto L7;
	L6:
		if (gateDone(6)) return;
	L7:
		if (gateDone(7)) return;
		{
			Node* const t = ParamNode(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x30), 0x10);
			int buf = 0;
			if (t)
				t->TriggerScript(0x53, 0xAB, (const uint8_t*)&buf);
		}
	L8:
		if (gateDone(8)) return;
		if (params[0x18 / sizeof(uint32_t)] != 0)
		{
			Node* const node18 = ParamNode(node, 0x18);
			PollWord_869E80(node18, 3, slot(3));
			if (node18)
				node18->TriggerGlobalScript(0x2AB, nullptr);
			goto L9;
		}
		goto L20blk;
	L9:
		if (gateDone(9)) return;
		if (slot(3) != 0)
		{
			int sendBuf = slot(3);
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -10, &sendBuf);
			goto L10;
		}
		goto L10tail;
	L10:
		if (gateDone(10)) return;
	L10tail:
		if (Node* const node18 = ParamNode(node, 0x18))
		{
			int zero = 0;
			node18->AddScriptProperty(0x31, (const uint32_t*)&zero);
			node18->AddScriptProperty(0x3A, (const uint32_t*)&zero);
		}
		slot(4) = 0x300204;
		{
			int poll1F = 0;
			if (Node* const node18 = ParamNode(node, 0x18))
				node18->GetScriptEntityPropertyValue(0x1F, (uint8_t*)&poll1F);
			int query[7] = {0, (int)params[0x1C / sizeof(uint32_t)],
			                (int)params[0x20 / sizeof(uint32_t)],
			                (int)params[0x24 / sizeof(uint32_t)], poll1F, 0x300204, 1};
			if (tBuiltin)
				tBuiltin->QuadTreeQuery(query);
			if (list65)
				list65->Delete((char*)&slot(5));
			slot(5) = query[0];
			slot(6) = 0;
		}
		while (true)
		{
		Lloop:
			const int count = ListElemWordSlotCount(slot(5), list65);
			if (slot(6) >= count)
				break;
			const uint32_t elemWord = ListElemWord((uint32_t)slot(5), list65, slot(6));
			if (elemWord != (uint32_t)(uintptr_t)node)
			{
				Node* const elem = (Node*)(uintptr_t)elemWord;
				int poll0 = 0;
				PollWord_869E80(elem, 0, poll0);
				if (poll0 == 9)
				{
					PollWord_869E80(elem, 3, slot(3));
					if (elem)
						elem->TriggerGlobalScript(0x2AB, nullptr);
					if (gateDone(11)) return;
					if (slot(3) != 0)
					{
						int sendBuf = slot(3);
						SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -10, &sendBuf);
						if (gateDone(12)) return;
					}
					{
						const uint32_t common84 = ParamWord(CommonScriptNode, 0x84);
						if (elemWord != common84)
						{
							int elemSlot = (int)elemWord;
							ScriptThread::CurrentScriptNode = CommonScriptNode;
							Helper_62E140(thread, &elemSlot);
							if (gateDone(13)) return;
						}
					}
				}
				else
				{
					PollWord_869E80(elem, 5, slot(7));
					if (slot(7) != 0)
					{
						if (elem)
							elem->TriggerGlobalScript(0x2AB, nullptr);
						if (gateDone(14)) return;
						int sendBuf = (int)elemWord;
						SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -10, &sendBuf);
						if (gateDone(15)) return;
					}
				}
			}
			slot(6)++;
		}
		if (Node* const node18 = ParamNode(node, 0x18))
		{
			int vec[3] = {(int)params[0x1C / sizeof(uint32_t)],
			              (int)params[0x20 / sizeof(uint32_t)],
			              (int)params[0x24 / sizeof(uint32_t)]};
			node18->SetWorldPos(vec);
		}
	L16:
		if (gateDone(16)) return;
		if (Node* const node18 = ParamNode(node, 0x18))
		{
			uint32_t orientWords[4] = {params[0x28 / sizeof(uint32_t)], params[0x2C / sizeof(uint32_t)],
			                           params[0x30 / sizeof(uint32_t)], params[0x34 / sizeof(uint32_t)]};
			node18->SetWorldOrient(*reinterpret_cast<Orientation*>(orientWords));
		}
	L17:
		if (gateDone(17)) return;
		if (Node* const node18 = ParamNode(node, 0x18))
		{
			node18->SetUserType(node18->GetUserType() | 0x200);
			float zeroF = 0.0f;
			node18->CallPropertySetter(0x287, &zeroF);
			node18->TriggerGlobalScript(0x161, nullptr);
		}
	L18:
		if (gateDone(18)) return;
		if (params[0x18 / sizeof(uint32_t)] != ParamWord(CommonScriptNode, 0x84))
		{
			int target = (int)params[0x18 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			goto L19;
		}
		goto L20blk;
	L19:
		if (gateDone(19)) return;
	L20blk:
	L20:
		if (gateDone(20)) return;
		{
			int sendBuf = (int)(uintptr_t)node;
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x48), -20, &sendBuf);
		}
	L21:
		if (gateDone(21)) return;
		{
			Entity* const scene = node->GetScene();
			int buf[2] = {(int)(uintptr_t)scene, 0};
			if (scene)
				((Node*)scene)->TriggerScript(0x49, 0x4E, (const uint8_t*)buf);
			slot(8) = buf[0];
		}
	L22blk:
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xF8);
		if (slot(8) != (int)ListElemWord(ParamWord(CacheScriptNode, 0x460), list65,
		                                  (int)params[0x08 / sizeof(uint32_t)]))
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xF8);
			const uint32_t elemWord = ListElemWord(ParamWord(CacheScriptNode, 0x460), list65,
			                                       (int)params[0x08 / sizeof(uint32_t)]);
			Node* const elem = (Node*)(uintptr_t)elemWord;
			if (elem)
			{
				const uint32_t cloned = StringCloneOut_5145F0((uint32_t)(uintptr_t)elem->GetName());
				if (cloned >= 0x1000000)
					((Node*)(uintptr_t)cloned)->_86B4B0(4);
				ReleaseStringWord_4014B0(params[0x14 / sizeof(uint32_t)]);
				params[0x14 / sizeof(uint32_t)] = cloned;
			}
			{
				int sendBuf = (int)(uintptr_t)node;
				if (Node* const t = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4C))
					t->TriggerGlobalScript(0x273, &sendBuf);
			}
			goto Lgate22;
		}
		goto Lscene2;
	Lgate22:
		if (gateDone(22)) return;
	Lscene2:
		{
			Entity* const scene = node->GetScene();
			int buf[2] = {(int)(uintptr_t)scene, 1};
			if (scene)
				((Node*)scene)->TriggerScript(0x49, 0x4E, (const uint8_t*)buf);
			slot(2) = buf[0];
		}
	L23:
		if (gateDone(23)) return;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xF9);
		if (slot(2) != (int)ListElemWord(ParamWord(CacheScriptNode, 0x464), list65,
		                                  (int)params[0x0C / sizeof(uint32_t)]))
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xF9);
			const uint32_t elemWord = ListElemWord(ParamWord(CacheScriptNode, 0x464), list65,
			                                       (int)params[0x0C / sizeof(uint32_t)]);
			Node* const elem = (Node*)(uintptr_t)elemWord;
			if (elem)
			{
				const uint32_t cloned = StringCloneOut_5145F0((uint32_t)(uintptr_t)elem->GetName());
				if (cloned >= 0x1000000)
					((Node*)(uintptr_t)cloned)->_86B4B0(4);
				ReleaseStringWord_4014B0(params[0x14 / sizeof(uint32_t)]);
				params[0x14 / sizeof(uint32_t)] = cloned;
			}
			{
				int sendBuf = (int)(uintptr_t)node;
				if (Node* const t = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4C))
					t->TriggerGlobalScript(0x273, &sendBuf);
			}
			goto L24;
		}
		goto L25blk;
	L24:
		if (gateDone(24)) return;
	L25blk:
		if (Node* const t = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4C))
			t->TriggerGlobalScript(0x407, nullptr);
	L25:
		if (gateDone(25)) return;
		if (Node* const t = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x4C))
		{
			int zero = 0;
			t->AddScriptProperty(0x12, (const uint32_t*)&zero);
		}
		frameWait(26);
		return;
	L26:
	L27:
		if (gateDone(27)) return;
		{
			Node* const t = ParamNode(CacheScriptNode, 0x264);
			const uint32_t targetWord = t ? ParamWord(t, 0x3C) : 0;
			int sendBuf = 0;
			SendScript869E60((Node*)(uintptr_t)targetWord, -9, &sendBuf);
		}
	L28:
		if (gateDone(28)) return;
		{
			int target = (int)ParamWord(CacheScriptNode, 0x314);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &target);
		}
	L29:
		if (gateDone(29)) return;
		{
			Node* const t = ParamNode(CacheScriptNode, 0x314);
			float one = 1.0f;
			if (t)
				t->CallPropertySetter(0x28, &one);
			int sendBuf[3] = {(int)ParamWord(CacheScriptNode, 0x314), 0x3E4CCCCD, 0x3E99999A};
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x60), -9, sendBuf);
		}
	L30:
		if (gateDone(30)) return;
		{
			int target = (int)params[0x18 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &target);
		}
	L31:
		if (gateDone(31)) return;
		{
			int sendBuf = (int)(uintptr_t)node;
			SendScript869E60(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48), -20, &sendBuf);
		}
	L32:
		if (gateDone(32)) return;
		{
			int sendBuf[2] = {(int)(uintptr_t)node, 0};
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -9, sendBuf);
		}
	L33:
		if (gateDone(33)) return;
		slotF(9) = 0.0f;
		if (params[0x18 / sizeof(uint32_t)] != 0)
		{
			if (Node* const node18 = ParamNode(node, 0x18))
				node18->TriggerGlobalScript(0x236, nullptr);
			goto L34;
		}
		goto L38;
	L34:
		if (gateDone(34)) return;
		{
			int poll = 0;
			if (Node* const t = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40))
				t->GetScriptEntityPropertyValue(0x27F, (uint8_t*)&poll);
			int sendBuf = poll;
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -13, &sendBuf);
		}
	L35:
		if (gateDone(35)) return;
		if (Node* const t = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40))
		{
			if (ParamWord(t, 0x0C) != 0)
			{
				int one = 1;
				t->CallPropertySetter(0x280, &one);
				int sendBuf[2] = {(int)params[0x18 / sizeof(uint32_t)], (int)ParamWord(t, 0x10)};
				SendScript869E60(t, -14, sendBuf);
				goto L36;
			}
		}
		goto Ltimer;
	L36:
		if (gateDone(36)) return;
		if (Node* const t = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40))
		{
			if (ParamWord(t, 0x0C) != 0)
			{
				t->TriggerGlobalScript(0x300, nullptr);
				goto L37;
			}
		}
		goto Ltimer;
	L37:
		if (gateDone(37)) return;
	Ltimer:
		if (0.6f > slotF(9))
			goto Laccum;
		if (slotF(9) <= 1000.0f)
			goto Ltail39;
		{
			int sendBuf[5] = {(int)ParamWord(CommonScriptNode, 0x84), 0, 0x3F19999A, 0x3E99999A, 0x3F800000};
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -8, sendBuf);
		}
		goto L54;
	Laccum:
		slotF(9) += Scene::TimePassed;
		{
			int poll = 0;
			PollWord_869E80(ParamNode(node, 0x18), 3, poll);
			if (poll == 0)
			{
				frameWait(52);
				return;
			}
		}
		{
			Node* const t = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48);
			int poll = 0;
			PollWord_869E80(t, 3, poll);
			int sendBuf[2] = {poll, 1};
			SendScript869E60(t, -14, sendBuf);
		}
		if (gateDone(38)) return;
	Laccum38:
		{
			Node* const t = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
			int poll = 0;
			PollWord_869E80(t, 3, poll);
			int sendBuf[2] = {poll, 0};
			SendScript869E60(t, -9, sendBuf);
		}
		if (gateDone(39)) return;
	Laccum39:
		if (Node* const t = ParamNode(CacheScriptNode, 0x264))
			t->TriggerGlobalScript(0x4B0, nullptr);
		if (gateDone(40)) return;
	Laccum40:
		if (Node* const t = ParamNode(CacheScriptNode, 0x264))
		{
			int buf[6] = {0, 0, 0, 0, 0, 0x3F800000};
			t->TriggerGlobalScript(0x1B5, buf);
		}
		if (gateDone(41)) return;
	Laccum41:
		thread->GetCurrentStackElement()->m_Current = 42;
		thread->SetSleepTime(0.1f, false);
		return;
	L38:
		if (gateDone(38)) return;
		goto Laccum38;
	L39:
		if (gateDone(39)) return;
		goto Laccum39;
	L40:
		if (gateDone(40)) return;
		goto Laccum40;
	L41:
		if (gateDone(41)) return;
		goto Laccum41;
	L42:
	L43:
		if (gateDone(43)) return;
		thread->GetCurrentStackElement()->m_Current = 44;
		thread->SetSleepTime(1.0f, false);
		return;
	L44:
	L45:
		if (gateDone(45)) return;
		{
			int sendBuf = 0;
			SendScript869E60(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48), -15, &sendBuf);
		}
	L46:
		if (gateDone(46)) return;
		thread->GetCurrentStackElement()->m_Current = 47;
		thread->SetSleepTime(0.5f, false);
		return;
	L47:
	L48:
		if (gateDone(48)) return;
		{
			int sendBuf[5] = {(int)ParamWord(CommonScriptNode, 0x84), 0, 0x3F19999A, 0x3E99999A, 0x3F800000};
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14), -8, sendBuf);
		}
	L49:
		if (gateDone(49)) return;
		thread->GetCurrentStackElement()->m_Current = 50;
		thread->SetSleepTime(1.0f, false);
		return;
	L50:
	L51:
		if (gateDone(51)) return;
		slotF(9) = 1000.0f;
		goto Ltimer;
	L52:
		if (gateDone(53)) return;
		goto Ltimer;
	L53:
		if (gateDone(53)) return;
		goto Ltimer;
	Ltail39:
		if (params[0x18 / sizeof(uint32_t)] != 0)
		{
			Node* const node18 = ParamNode(node, 0x18);
			int sendBuf[3] = {(int)params[0x18 / sizeof(uint32_t)], 0x13, 0x41200000};
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50), -4, sendBuf);
			goto L57;
		}
		goto L60blk;
	L54:
		if (gateDone(54)) return;
		if (Node* const t = ParamNode(CacheScriptNode, 0x264))
			t->TriggerGlobalScript(0x4B0, nullptr);
	L55:
		if (gateDone(55)) return;
		if (Node* const t = ParamNode(CacheScriptNode, 0x264))
		{
			int buf[6] = {0, 0, 0, 0, 0, 0x3F800000};
			t->TriggerGlobalScript(0x1B5, buf);
		}
	L56:
		if (gateDone(56)) return;
		goto Ltail39;
	L57:
		if (gateDone(57)) return;
		slotF(10) = 10.0f;
		slotF(11) = 1.0f;
		if (Node* const node18 = ParamNode(node, 0x18))
		{
			int zero = 0;
			node18->AddScriptProperty(0x34, (const uint32_t*)&zero);
			int buf[4] = {(int)slotF(10), (int)slotF(11), 1, 0};
			node18->TriggerGlobalScript(0x19D, buf);
		}
	L58:
		if (gateDone(58)) return;
		if (params[0x10 / sizeof(uint32_t)] != 0)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xD6);
			const uint32_t elemWord = ListElemWord(ParamWord(CacheScriptNode, 0x3D8), list65, 0x22C);
			int sendBuf[2] = {(int)elemWord, (int)params[0x18 / sizeof(uint32_t)]};
			SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C), -15, sendBuf);
			goto L59;
		}
		goto L60blk;
	L59:
		if (gateDone(59)) return;
	L60blk:
		{
			Entity* const scene = node->GetScene();
			if (scene)
				((Node*)scene)->TriggerScript(0x47, 0x4C, nullptr);
		}
	L60:
		if (gateDone(60)) return;
		SendScript869E60(ParamNode(CacheScriptNode, 0x254), -15, nullptr);
	L61:
		if (gateDone(61)) return;
		SendScript869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2C), -9, nullptr);
	L62:
		if (gateDone(62)) return;
	Lrelease:
		release();
		return;
	}

	//  Purpose: element count of a list local: [list+8] / elemSize
	//  (native idiv at the list type's +0x24 word), minus one as
	//  the driver's loop bound (count + -1 < slot 6 breaks).
	static int ListElemWordSlotCount(const int listWord, DataType* type)
	{
		if (!listWord || listWord < 0x1000000 || !type)
			return 0;
		const int scale = *(const int*)((const char*)type + 0x24);
		if (scale == 0)
			return 0;
		return (int)*(const int*)(uintptr_t)((uint32_t)listWord + 8) / scale - 1;
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_taxipoint", "Node", false, true);
		inst->AddMember(0xea2, nullptr, 0);
		inst->AddMember(0x1392, (char*)"1", 0);
		inst->AddMember(0xe9f, (char*)"2", 0);
		inst->AddMember(0x1393, (char*)"true", 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0xbd5, nullptr, 0);
		inst->AddMember(0x1394, nullptr, 0);
		inst->AddMember(0x1395, nullptr, 0);
		inst->AddMember(0x1396, nullptr, 0);
		inst->AddMember(0x1397, nullptr, 0);
		inst->AddMember(0xbd4, (char*)"false", 0);
		inst->SetField60(&Handler_6527A0);
		inst->AddMethod(0x13a, &Handler_6527A0, &State_652810);
		inst->AddMethod(0x13b, &Handler_6527A0, &State_652900);
		inst->AddMethod(0x1f4, &Handler_6527A0, &State_652940);
		inst->AddMethod(0x1f5, &Handler_6527A0, &State_652970);
		inst->AddMethod(0x233, &Handler_6527A0, &State_6529A0);
		inst->AddMethod(0x379, &Handler_6527A0, &State_654610);
		inst->AddLocal(&Handler_6527A0, nullptr);
		inst->AddLocal(&Local_6529D0, tTRUTH);
		inst->AddLocal(&Local_6529D0, tTRUTH);
		inst->AddLocal(&Local_6529D0, tEntity);
		inst->AddLocal(&Local_6529D0, tEntity);
		inst->AddLocal(&Local_6529D0, tINTEGER);
		inst->AddLocal(&Local_6529D0, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Local_6529D0, tINTEGER);
		inst->AddLocal(&Local_6529D0, tEntity);
		inst->AddLocal(&Local_6529D0, tEntity);
		inst->AddLocal(&Local_6529D0, tNUMBER);
		inst->AddLocal(&Local_6529D0, tNUMBER);
		inst->AddLocal(&Local_6529D0, tNUMBER);
		inst->CalculateSize();
		return inst;
	};
};

database_taxipoint::Create();
