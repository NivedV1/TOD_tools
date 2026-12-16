//  animal_placeholder — ported from TOD-GOG.exe (native ctor
//  @0x495A50, parent "PlaceHolder", 19 members, 10 methods, 7 locals,
//  13 distinct registered bodies).
//
//  Animal placeholder AI: Handler_495200 (field_60) parks the thread
//  with five entity/integer locals; Handler_495370 copies the
//  params+0x14 animal's world transform onto this node and sleeps
//  0.5 s. The paired states drive the animal lifecycle:
//  State_4958E0 runs the placement Helper_495650 (flag pair sets,
//  user-type bits, Cache params+0x448 list pick, world-pos lift) and
//  re-seats this node; State_495280 clears a tagged-for-unload
//  animal; the 495050/494EC0 helpers attach/detach the animal
//  (user-type bit, direct sends, world transform copy, texture set)
//  and Local_494E90 is the detach transition target.
class animal_placeholder : public Scriptbaked
{
public:
	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args)
	//  (wear_placeholder SendScript869E60 precedent).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: native @0x62E140 flag helper (HUD_mission copy):
	//  node = CurrentScriptNode (native sets it to
	//  CommonScriptNode before the call); target = *targetSlot.
	//  Bail when target == node params+0x84, params+0x88 != 0, or
	//  target == 0; else target SetFlags((flags & 0xFFE) | 1).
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

	//  Purpose: native @0x62E180 pair-flag helper (HUD_countdown
	//  copy): when pair[0] is non-null,
	//  SetFlags((flags & 0xFFF) | pair[1]) on that node.
	static void Helper_62E180(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: detach local @0x494E90 (registered null local;
	//  transition target of State_4954C0 / State_4958E0): state 0
	//  journals _86B4B0(4) on the current stack node and zeroes its
	//  params+0x18; every path then pops the callstack
	//  (PopFromCallstack @0x48E470).
	static void Local_494E90(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (thread->GetCurrentStackElement()->m_Current == 0 && node && node->m_Parameters)
		{
			node->_86B4B0(4);
			node->m_Parameters[0x18 / sizeof(uint32_t)] = 0;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: field_60 / shared park handler @0x495200 (objdump):
	//  state 0 adjusts by five locals (tEntity/tINTEGER/tEntity x3)
	//  then parks; states 1/2 pop(2) when a saved callstack ref
	//  exists (-1 drops five stack words and releases, 1 returns,
	//  else parks); other states drop five words and release.
	//  Park: current = 1, Sleeping set / SleepRealTime cleared,
	//  scene time read (dead bit-25 guard), sleep deadline -1.
	static void Handler_495200(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		auto popExit = [&]()
		{
			for (int i = 0; i < 5; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(5);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popExit();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			popExit();
			return;
		}

		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: animal attach helper @0x495050 (objdump; called by
	//  State_4954C0 / State_495540 / Helper_495170 with a null
	//  second argument the native ignores): journals _86B4B0(4) on
	//  the current node and sets params+0x18 = 1; when
	//  params+0x14 (the animal) is null it journals 12 and zeroes
	//  params+0x38 instead. Otherwise sets user-type bit 0x20000,
	//  direct-sends -11 (@0x869E60) to the animal with a zero float,
	//  direct-sends -8 to the CacheScriptNode params+0x26C node with
	//  the animal word, journals 18 (gated on the thread ref) and
	//  copies the animal's params+0x2C float into params+0x50.
	static void Helper_495050(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(4);
		Node* const animal = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
		params[0x18 / sizeof(uint32_t)] = 1;
		if (!animal)
		{
			node->_86B4B0(12);
			params[0x38 / sizeof(uint32_t)] = 0;
			return;
		}

		node->SetUserType(node->GetUserType() | 0x20000);
		{
			float zeroBuf[1] = { 0.0f };
			SendScript869E60(animal, -11, zeroBuf);
		}
		if (thread && thread->HasCallStackRef())
			return;

		{
			uint32_t wordBuf[1] = { params[0x14 / sizeof(uint32_t)] };
			Node* const cache26c = (CacheScriptNode && CacheScriptNode->m_Parameters)
				? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x26C / sizeof(uint32_t)]
				: nullptr;
			SendScript869E60(cache26c, -8, wordBuf);
		}
		if (thread && thread->HasCallStackRef())
			return;

		float animalFloat50 = 0.0f;
		if (animal->m_Parameters)
			animalFloat50 = *(const float*)&animal->m_Parameters[0x2C / sizeof(uint32_t)];
		node->_86B4B0(18);
		*(float*)&params[0x50 / sizeof(uint32_t)] = animalFloat50;
	}

	//  Purpose: animal detach helper @0x494EC0 (objdump; called by
	//  State_495A10 with a null second argument): journals
	//  _86B4B0(4), sets params+0x18 = 1, clears user-type bit
	//  0x20000, direct-sends -12 (@0x869E60, null args) to the
	//  params+0x14 animal, sets its active texture set
	//  (Character::SetActiveTextureSet @0x90B380) from params+0x24,
	//  journals 10 on the animal and copies params+0x50 into the
	//  animal's params+0x2C, direct-sends -10 with {0.5f, 0} (native
	//  second word is leftover stack, zeroed here), copies this
	//  node's world pos/orient (@0x88CA80/@0x88CAE0) onto the animal
	//  (SetWorldPos @0x88E600 / SetWorldOrient @0x88E660), forces
	//  its LOD (@0x88D0F0), then direct-sends -6 to the Cache
	//  params+0x26C node and -7 to the Cache params+0x27C node.
	//  Each segment stops when the thread gains a callstack ref.
	static void Helper_494EC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const animal = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];

		node->_86B4B0(4);
		params[0x18 / sizeof(uint32_t)] = 1;
		node->SetUserType(node->GetUserType() & ~0x20000);
		SendScript869E60(animal, -12, nullptr);
		if (thread && thread->HasCallStackRef())
			return;
		if (!animal)
			return;

		((Character*)animal)->SetActiveTextureSet((int)params[0x24 / sizeof(uint32_t)]);
		{
			const float copyF = *(const float*)&params[0x50 / sizeof(uint32_t)];
			animal->_86B4B0(10);
			if (animal->m_Parameters)
				*(float*)&animal->m_Parameters[0x2C / sizeof(uint32_t)] = copyF;
		}
		{
			float buf[2] = { 0.5f, 0.0f };
			SendScript869E60(animal, -10, buf);
		}
		if (thread && thread->HasCallStackRef())
			return;

		{
			Vector4f pos;
			node->GetWorldPos(pos);
			int posWords[4] = {
				(int)*(const uint32_t*)&pos.x,
				(int)*(const uint32_t*)&pos.y,
				(int)*(const uint32_t*)&pos.z, 0
			};
			animal->SetWorldPos(posWords);
		}
		if (thread && thread->HasCallStackRef())
			return;

		{
			int quatWords[4] = { 0, 0, 0, 0 };
			node->GetWorldOrient(quatWords);
			animal->SetWorldOrient(*reinterpret_cast<Orientation*>(quatWords));
		}
		if (thread && thread->HasCallStackRef())
			return;

		animal->ForceLodCalculation();
		if (thread && thread->HasCallStackRef())
			return;

		{
			uint32_t wordBuf[1] = { params[0x14 / sizeof(uint32_t)] };
			Node* const cache26c = (CacheScriptNode && CacheScriptNode->m_Parameters)
				? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x26C / sizeof(uint32_t)]
				: nullptr;
			SendScript869E60(cache26c, -6, wordBuf);
		}
		if (thread && thread->HasCallStackRef())
			return;

		{
			uint32_t pair[2] = { params[0x14 / sizeof(uint32_t)], 0 };
			Node* const cache27c = (CacheScriptNode && CacheScriptNode->m_Parameters)
				? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x27C / sizeof(uint32_t)]
				: nullptr;
			SendScript869E60(cache27c, -7, pair);
		}
	}

	//  Purpose: mode dispatch helper @0x495170 (objdump; called by
	//  State_495320 with a null second argument): when
	//  params+0x38 is 2 or 3 it runs Helper_495050 and direct-sends
	//  (@0x869E60, -10) to the Cache params+0x254 node's
	//  params+0x40 node with the params+0x14 word; the common tail
	//  direct-sends -12 to that same node with the current node
	//  word. Each send is skipped when the thread gains a ref.
	static void Helper_495170(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		auto cache254Target = [&]() -> Node*
		{
			if (!CacheScriptNode || !CacheScriptNode->m_Parameters)
				return nullptr;
			Node* const mid = (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x254 / sizeof(uint32_t)];
			return (mid && mid->m_Parameters)
				? (Node*)(uintptr_t)mid->m_Parameters[0x40 / sizeof(uint32_t)]
				: nullptr;
		};

		const uint32_t mode = params[0x38 / sizeof(uint32_t)];
		if (mode == 2 || mode == 3)
		{
			Helper_495050(thread, nullptr);
			if (thread && thread->HasCallStackRef())
				return;
			uint32_t wordBuf[1] = { params[0x14 / sizeof(uint32_t)] };
			SendScript869E60(cache254Target(), -10, wordBuf);
			if (thread && thread->HasCallStackRef())
				return;
		}

		uint32_t wordBuf[1] = { (uint32_t)(uintptr_t)node };
		SendScript869E60(cache254Target(), -12, wordBuf);
	}

	//  Purpose: paired state for method 0x144 (@0x495320, objdump):
	//  run Helper_495170(thread, null), then
	//  DecreaseStateMessageCount (@0x48CD50 tail).
	static void State_495320(ScriptThread* thread, void*)
	{
		Helper_495170(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x105 (@0x495340, objdump):
	//  zero the thread's current local slot 0 (flat stack word at
	//  CurrentLocalOffset @0xA3B760) and the first word of the
	//  script-params block (args), then DecreaseStateMessageCount.
	static void State_495340(ScriptThread* thread, void* args)
	{
		thread->CurrentLocalSlot(0) = 0;
		if (args)
			*(uint32_t*)args = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x495280, objdump):
	//  when params+0x14 is a node tagged for unload
	//  (GetIsTaggedForUnload @0x88D490), journal _86B4B0(3), zero
	//  params+0x14 and run Helper_62E140 on this node under
	//  CommonScriptNode; then (unless the thread gained a ref) run
	//  the pair-clear ClearNodePairIfTaggedForUnload (@0x629490) on
	//  {0, params+0x3C} under CommonScriptNode, journal 13 on this
	//  node and store pair[0] back to params+0x3C. Tail:
	//  DecreaseStateMessageCount.
	static void State_495280(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		Node* const animal = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];

		if (animal && animal->GetIsTaggedForUnload())
		{
			node->_86B4B0(3);
			params[0x14 / sizeof(uint32_t)] = 0;
			int slot = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		uint32_t pair[2] = { 0, params[0x3C / sizeof(uint32_t)] };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(13);
		params[0x3C / sizeof(uint32_t)] = pair[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: world-transform copy handler @0x495370 (methods
	//  0xD7/0x17B/0x184/0x2AB/0x302 thread handler; objdump, jump
	//  table @0x4954AC): state 0 adjusts by one tINTEGER local,
	//  journals _86B4B0(4) and zeroes params+0x18; states 3/4 gate
	//  pop(4) into the body. Body: when params+0x14 (the animal)
	//  is set, copy its world pos (GetWorldPos @0x88CA80 ->
	//  SetWorldPos @0x88E600) and world orient (GetWorldOrient
	//  @0x88CAE0 -> SetWorldOrient @0x88E660) onto this node,
	//  gating pop(1) then pop(2) between the copies (state 1/2
	//  entries resume at those gates); otherwise fall straight to
	//  the sleep tail: state 3, SetSleepTime(0.5f, false)
	//  (@0x48F2E0). Other states decrement the stack size by one
	//  and release.
	static void Handler_495370(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (!node || !params)
			return;

		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef() ? thread->PopFromStackAndSetCurrent(k) : 0;
		};
		auto popExit = [&]()
		{
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			node->_86B4B0(4);
			params[0x18 / sizeof(uint32_t)] = 0;
			break;

		case 1:
			goto GATE1;

		case 2:
			goto GATE2;

		case 3:
		case 4:
			{
				const int r = gate(4);
				if (r == -1) { popExit(); return; }
				if (r == 1) return;
			}
			break;

		default:
			popExit();
			return;
		}

		{
			Node* const animal = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
			if (!animal)
				goto SLEEP;

			Vector4f pos;
			animal->GetWorldPos(pos);
			int posWords[4] = {
				(int)*(const uint32_t*)&pos.x,
				(int)*(const uint32_t*)&pos.y,
				(int)*(const uint32_t*)&pos.z,
				(int)*(const uint32_t*)&pos.a
			};
			node->SetWorldPos(posWords);
		}
		goto GATE1;

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto ORIENT;

	ORIENT:
		{
			Node* const animal = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
			if (!animal)
				goto SLEEP;
			int quatWords[4] = { 0, 0, 0, 0 };
			animal->GetWorldOrient(quatWords);
			node->SetWorldOrient(*reinterpret_cast<Orientation*>(quatWords));
		}
		goto GATE2;

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SLEEP:
		thread->SetCurrentStackState(3);
		thread->SetSleepTime(0.5f, false);
		return;
	}

	//  Purpose: paired state for method 0x2AB (@0x4954C0, objdump):
	//  run Helper_495050(thread, null); when the thread has no
	//  saved callstack ref, store the Handler_495370 ->
	//  Local_494E90 pair (@0x48CDF0, field_4 = -1) on the current
	//  node with GlobalScriptsArray[53] (@0xA3B878). Tail:
	//  DecreaseStateMessageCount.
	static void State_4954C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_495050(thread, nullptr);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_495370, -1, &Local_494E90,
			                               node, (Scriptbaked*)GlobalScriptsArray[53]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x17B (@0x4955A0, objdump):
	//  when params+0x3C is non-zero, TriggerGlobalScript(0x227)
	//  (@0x86A340, null args) on that node. Tail:
	//  DecreaseStateMessageCount.
	static void State_4955A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			if (Node* const target = (Node*)(uintptr_t)node->m_Parameters[0x3C / sizeof(uint32_t)])
				if ((uint32_t)(uintptr_t)target != 0)
					target->TriggerGlobalScript(0x227, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x184 (@0x495500, objdump):
	//  when params+0x3C is non-zero, TriggerGlobalScript(0x216)
	//  (@0x86A340) on that node with the pair {current node, 3}.
	//  Tail: DecreaseStateMessageCount.
	static void State_495500(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			if (Node* const target = (Node*)(uintptr_t)node->m_Parameters[0x3C / sizeof(uint32_t)])
			{
				uint32_t buf[2] = { (uint32_t)(uintptr_t)node, 3 };
				target->TriggerGlobalScript(0x216, buf);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x302 (@0x495540, objdump):
	//  run Helper_495050(thread, null); when the thread has no
	//  saved callstack ref, run Helper_62E140 on this node under
	//  CommonScriptNode and then, still ref-free, store the
	//  Handler_495370 -> null pair (@0x48CDF0, field_4 = -1, null
	//  script) on this node. Tail: DecreaseStateMessageCount.
	static void State_495540(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_495050(thread, nullptr);
		if (!thread->HasCallStackRef())
		{
			int slot = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			if (!thread->HasCallStackRef())
				thread->StoreMethodInformation(&Handler_495370, -1, nullptr,
				                               node, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xD7 (@0x4955D0, objdump):
	//  copy the eleven script-param words (args) into a local
	//  buffer and direct-send (@0x869E60, -2) that buffer to the
	//  params+0x14 animal node. Tail: DecreaseStateMessageCount.
	static void State_4955D0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[11] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
		if (args)
		{
			const uint32_t* const src = (const uint32_t*)args;
			for (int i = 0; i < 11; ++i)
				buf[i] = src[i];
		}
		if (node && node->m_Parameters)
		{
			Node* const animal = (Node*)(uintptr_t)node->m_Parameters[0x14 / sizeof(uint32_t)];
			SendScript869E60(animal, -2, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: indexed element of the Cache params+0x448 list
	//  (Helper_495650 stride idiom): index scaled by the
	//  GlobalScriptsArray[65] type word at +0x24, walked through
	//  two [+4] indirections from the list word. Null chain links
	//  return 0 (port guard; native dereferences directly).
	static uint32_t Cache448Elem(const uint32_t indexWord)
	{
		if (!CacheScriptNode || !CacheScriptNode->m_Parameters)
			return 0;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		if (!list65)
			return 0;
		const uint32_t index = ((const uint32_t*)list65)[0x24 / sizeof(uint32_t)] * indexWord;
		const uint32_t listWord = CacheScriptNode->m_Parameters[0x448 / sizeof(uint32_t)];
		if (listWord < 0x1000000)
			return 0;
		const uint32_t* const p1 = (const uint32_t*)(uintptr_t)*(const uint32_t*)(uintptr_t)(listWord + 4);
		if ((uintptr_t)p1 < 0x1000000)
			return 0;
		const uint32_t* const p2 = (const uint32_t*)(uintptr_t)p1[0x4 / sizeof(uint32_t)];
		if ((uintptr_t)p2 < 0x1000000)
			return 0;
		return p2[index];
	}

	//  Purpose: placement helper @0x495650 (objdump; called by
	//  State_4958E0 with a null second argument): flag-pairs
	//  Helper_62E180 {node, 4}, then {node, 2} (each under
	//  CommonScriptNode, ref-gated), sets user-type bits 0x1000
	//  and 0x20000 on this node, flag-pairs {node,
	//  CommonParams+0xAC}; then journals 0xF2 on CacheScriptNode
	//  and reads the Cache params+0x448 list element at
	//  params+0x20 — when non-zero it journals 0xF2 again,
	//  TriggerGlobalScript(0x46) (@0x86A340) on this node with the
	//  element word, rolls Rand_integer (@0x484F80, max 6) into
	//  params+0x24, polls the element's property 0x2E
	//  (@0x86A6A0) and decrements params+0x24 when it covers the
	//  roll. Tail (also on a zero element): journals 15/13/3/18,
	//  sets params+0x44 = 1, zeroes params+0x3C/+0x14/+0x50,
	//  restores CurrentScriptNode to this node and derives
	//  params+0x30 = 2 (3 when params+0x28 != 0), journaling 10
	//  around each step.
	static void Helper_495650(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		{
			uint32_t pair[2] = { (uint32_t)(uintptr_t)node, 4 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(thread, pair);
		}
		if (thread && thread->HasCallStackRef())
			return;

		node->SetUserType(node->GetUserType() | 0x1000);
		node->SetUserType(node->GetUserType() | 0x20000);

		{
			uint32_t pair[2] = { (uint32_t)(uintptr_t)node, 2 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(thread, pair);
		}
		if (thread && thread->HasCallStackRef())
			return;

		{
			uint32_t commonWord = (CommonScriptNode && CommonScriptNode->m_Parameters)
				? CommonScriptNode->m_Parameters[0xAC / sizeof(uint32_t)]
				: 0;
			uint32_t pair[2] = { (uint32_t)(uintptr_t)node, commonWord };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(thread, pair);
		}
		if (thread && thread->HasCallStackRef())
			return;

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xF2);
		const uint32_t elemWord = Cache448Elem(params[0x20 / sizeof(uint32_t)]);
		if (elemWord != 0)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xF2);
			uint32_t elemBuf[1] = { elemWord };
			node->TriggerGlobalScript(0x46, elemBuf);
			if (thread && thread->HasCallStackRef())
				return;

			int randBuf[2] = { 0, 6 };
			if (tBuiltin)
				tBuiltin->Rand_integer(randBuf);
			node->_86B4B0(7);
			params[0x24 / sizeof(uint32_t)] = (uint32_t)randBuf[0];

			Node* const elem = (Node*)(uintptr_t)elemWord;
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xF2);
			uint32_t prop2e = elemWord;
			if (elem)
				elem->GetScriptEntityPropertyValue(0x2E, (uint8_t*)&prop2e);
			if (!((int32_t)params[0x24 / sizeof(uint32_t)] < (int32_t)prop2e))
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xF2);
				uint32_t prop2e2 = elemWord;
				if (elem)
					elem->GetScriptEntityPropertyValue(0x2E, (uint8_t*)&prop2e2);
				node->_86B4B0(7);
				params[0x24 / sizeof(uint32_t)] = prop2e2 - 1;
			}
		}

		node->_86B4B0(15);
		params[0x44 / sizeof(uint32_t)] = 1;
		node->_86B4B0(13);
		params[0x3C / sizeof(uint32_t)] = 0;
		node->_86B4B0(3);
		params[0x14 / sizeof(uint32_t)] = 0;
		node->_86B4B0(18);
		*(float*)&params[0x50 / sizeof(uint32_t)] = 0.0f;
		ScriptThread::CurrentScriptNode = node;
		node->_86B4B0(10);
		params[0x30 / sizeof(uint32_t)] = 2;
		if (params[0x28 / sizeof(uint32_t)] != 0)
		{
			node->_86B4B0(10);
			params[0x30 / sizeof(uint32_t)] = 3;
		}
		node->_86B4B0(10);
	}

	//  Purpose: paired state for method 0x13A (@0x4958E0, objdump):
	//  run Helper_495650(thread, null); when the thread has no
	//  saved callstack ref, lift this node by 0.13f on Y
	//  (two GetPos @0x483620 reads, SetPos @0x88D6C0) and store the
	//  Handler_495200 -> Local_494E90 pair (@0x48CE10, field_4 = 0)
	//  on this node with GlobalScriptsArray[53] (@0xA3B878). Tail:
	//  DecreaseStateMessageCount.
	static void State_4958E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_495650(thread, nullptr);
		if (!thread->HasCallStackRef())
		{
			if (node)
			{
				Vector4f pos1;
				Vector4f pos2;
				node->GetPos(pos1);
				node->GetPos(pos2);
				node->SetPos(Vector4f(pos1.x, pos2.y + 0.13f, pos1.z, 0.0f));
			}
			thread->StoreMethodInformation(&Handler_495200, 0, &Local_494E90,
			                               node, (Scriptbaked*)GlobalScriptsArray[53]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x300 (@0x495A10, objdump):
	//  run Helper_494EC0(thread, null); when the thread has no
	//  saved callstack ref, store the Handler_495200 ->
	//  Handler_495370 pair (@0x48CE10, field_4 = 0) on this node
	//  with GlobalScriptsArray[53] (@0xA3B878). Tail:
	//  DecreaseStateMessageCount.
	static void State_495A10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_494EC0(thread, nullptr);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_495200, 0, &Handler_495370,
			                               node, (Scriptbaked*)GlobalScriptsArray[53]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("animal_placeholder", "PlaceHolder", false, true);
		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"6", 0);
		inst->AddMember(0x27f, (char*)"8", 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x281, (char*)"0", 0);
		inst->AddMember(0xaff, (char*)"0", 0);
		inst->AddMember(0x286, nullptr, 0);
		inst->AddMember(0x283, (char*)"false", 0);
		inst->AddMember(0x284, (char*)"0.000000", 0);
		inst->AddMember(0x1f0, nullptr, 0);
		inst->AddMember(0x2b7, (char*)"0", 0);
		inst->AddMember(0x280, (char*)"0", 0);
		inst->AddMember(0xa7d, nullptr, 0);
		inst->AddMember(0xa89, (char*)"false", 0);
		inst->AddMember(0xa8a, nullptr, 0);
		inst->AddMember(0xafa, (char*)"false", 0);
		inst->AddMember(0x288, nullptr, 0);
		inst->AddMember(0x287, nullptr, 0);
		inst->SetField60(&Handler_495200);
		inst->AddMethod(0xd7, &Handler_495370, &State_4955D0);
		inst->AddMethod(0x105, &Handler_495200, &State_495340);
		inst->AddMethod(0x13a, &Handler_495200, &State_4958E0);
		inst->AddMethod(0x13c, &Handler_495200, &State_495280);
		inst->AddMethod(0x144, &Handler_495200, &State_495320);
		inst->AddMethod(0x17b, &Handler_495370, &State_4955A0);
		inst->AddMethod(0x184, &Handler_495370, &State_495500);
		inst->AddMethod(0x2ab, &Handler_495370, &State_4954C0);
		inst->AddMethod(0x300, &Handler_495200, &State_495A10);
		inst->AddMethod(0x302, &Handler_495370, &State_495540);
		inst->AddLocal(&Handler_495200, tEntity);
		inst->AddLocal(&Handler_495200, tINTEGER);
		inst->AddLocal(&Handler_495200, tEntity);
		inst->AddLocal(&Handler_495200, tEntity);
		inst->AddLocal(&Handler_495200, tEntity);
		inst->AddLocal(&Local_494E90, nullptr);
		inst->AddLocal(&Handler_495370, tINTEGER);
		inst->CalculateSize();
		return inst;
	};
};

animal_placeholder::Create();
