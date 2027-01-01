//  Combo_Input_Ctrl (native ctor @0x627C30, parent Node,
//  field_60 @0x627400): combo button-input controller. 2
//  members, 14 methods, 3 locals, 17 distinct registered bodies.
//    Handler_627400 @0x627400 — field_60 park driver (thread
//      handler of method 0x13A): state 0 parks, states 1/2
//      gated pop(2) fall into the park tail, else release.
//    Handler_627470 @0x627470 — thread handler of method 0x11E:
//      state 0 sets state 1 and sleeps forever; states 1/2
//      gated pop(2), keeping the element only on result 1.
//    Handler_6274F0 @0x6274F0 — thread handler of the remaining
//      twelve methods: state 0 AdjustStackSize(1), sets state
//      1 and sleeps forever; states 1/2 gated pop(2); release
//      drops one stack word then pops the callstack.
//    State_6274C0 @0x6274C0 (0x13A) — installs the
//      Handler_627400/Handler_627470 pair in phase 0 against
//      GlobalScriptsArray[398] (@0xA3BDDC); Decreases.
//    State_627C00 @0x627C00 (0x11E) — installs the
//      Handler_627470/Handler_6274F0 pair in phase -1 against
//      GlobalScriptsArray[398]; Decreases.
//    State_6275E0 @0x6275E0 (0x127) — fires script 0x572 on the
//      current node with {args[0]}; Decreases.
//    State_627610 @0x627610 (0x579) — AddScriptProperty 0x22 = 1
//      on the current node; Decreases.
//    State_627640 @0x627640 (0x57A) — AddScriptProperty 0x23 = 1;
//      Decreases.
//    State_627670 @0x627670 (0x57B) — property setter 0xEEB =
//      args[0], then property 0x2F |= args[0]; Decreases.
//    State_6276D0 @0x6276D0 (0x296) — fires script 0x573;
//      Decreases.
//    State_627550 @0x627550 (0x578) — scaled property compare:
//      when params+0x08 * poll(6) > poll(5), store
//      params+0x08 * poll(5) back into property 5; fires
//      script 0x571; Decreases.
//    State_6276F0 @0x6276F0 (0x1FF) — stores args words into
//      properties 0xF/0xE/0x11/0x10/0xD(triple) and setter
//      0x7DD = args+0x1C, fires 0x574; Decreases.
//    State_6277C0 @0x6277C0 (0x535) — stores args words into
//      properties 0x14/0x11/0x10/0x13(triple) and setter
//      0x7DD = 1, fires 0x575; Decreases.
//    State_627870 @0x627870 (0x484) — layer-flag suspend: runs
//      Local_62EF90 on the Cache+0x264 node's params+0x0C node,
//      polls property 0xB3D twice down the chain, TriggerScript
//      (0x4E, 0x101, {1}) on it, then sets bit 27 (thread
//      exists) or bit 26 on the current node's script thread
//      flags word; Decreases.
//    State_627970 @0x627970 (0x481) — mirror of State_627870
//      with Local_62F020, TriggerScript (0x4E, 0x101, {0}), and
//      bits 24/25 cleared on the script thread flags; Decreases.
//    State_627A50 @0x627A50 (0x269) — polls property 0xB3D
//      twice down the Cache+0x264 chain, TriggerScript
//      (0x4D, 0x100, nullptr) on the result, fires 0x576 on the
//      current node with {*result}; Decreases.
//    State_627AE0 @0x627AE0 (0x1F9) — stores args+8 words into
//      properties 0xF/0xE/0x11/0x10/0xD(triple) and setter 0x7DD
//      = args+0x24, fires 0x577, writes the trigger buffer word
//      into local slot 0 and computes args[0] from args+0x28 /
//      args+4 against it; Decreases.
//  Unregistered callees decoded as sub-bodies: Local_62EF90
//  @0x62EF90 and Local_62F020 @0x62F020 (recursive layer-flag
//  walks over the first-child chain).
class Combo_Input_Ctrl : public Scriptbaked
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

	//  Purpose: read a float parameter word at byteOffset.
	static float ParamFloat(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0.0f;
		return *(const float*)&node->m_Parameters[byteOffset / 4];
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (HUD_mission PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: AddScriptProperty (@0x869EA0) with null guards;
	//  stores one dword property on the target node.
	static void AddProp869EA0(Node* node, const uint32_t propertyIndex, int value)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptPropertyWord(propertyIndex, (const uint32_t)value);
	}

	//  Purpose: AddScriptProperty of a multi-word buffer
	//  (@0x869EA0 with a stack buffer), null-guarded.
	static void AddPropBuf869EA0(Node* node, const uint32_t propertyIndex, const uint32_t* words)
	{
		if (node && words && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, words);
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies.
	static void Trig86A340(Node* node, const int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: park tail shared by Handler_627400 (native
	//  0x627430 block): state 1, Sleeping set / SleepRealTime
	//  cleared, scene-time read, sleep deadline -1.
	static void ParkTail(ScriptThread* thread)
	{
		thread->GetSceneTime();
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: recursive layer-flag helper @0x62F020 (native
	//  (thread, &slot), slot[0] = node word): walk the node's
	//  child list (m_FirstChild @+0x44, m_NextSibling @+0x34),
	//  resetting CurrentScriptNode to the entry node before
	//  each recursive call and bailing when the thread gains a
	//  saved callstack; finally clear bits 24/25 (mask
	//  0xF3FFFFFF) of the +0x34 thread-flags word reached via
	//  node->m_ScriptData->m_ScriptThread on the original node
	//  (character_player_ai Helper_62F020 precedent).
	static void Local_62F020(ScriptThread* thread, int* slot)
	{
		if (!thread || !slot)
			return;
		Node* const savedNode = ScriptThread::CurrentScriptNode;
		Node* const node = (Node*)(uintptr_t)(uint32_t)*slot;
		Node* child = node ? node->m_FirstChild : nullptr;
		while (child)
		{
			ScriptThread::CurrentScriptNode = savedNode;
			int childSlot = (int)(uintptr_t)child;
			Local_62F020(thread, &childSlot);
			if (thread->HasSavedCallStack())
				return;
			child = child->m_NextSibling;
		}
		if (node && node->m_ScriptData && node->m_ScriptData->m_ScriptThread)
		{
			uint32_t* const flagWord = (uint32_t*)((char*)node->m_ScriptData->m_ScriptThread + 0x34);
			*flagWord &= 0xf3ffffff;
		}
	}

	//  Purpose: recursive layer-flag setter @0x62EF90 (native
	//  (thread, &slot), slot[0] = node word): walk the node's
	//  child list (m_FirstChild @+0x44, m_NextSibling @+0x34),
	//  resetting CurrentScriptNode to the entry node before
	//  each recursive call and bailing when the thread gains a
	//  saved callstack; finally, on the original node's script
	//  thread (+0x34 flags word via m_ScriptData->m_ScriptThread),
	//  set bit 27 (0x8000000) when IsThreadExists (@0x48CC50)
	//  finds that thread, else set bit 26 (0x4000000).
	static void Local_62EF90(ScriptThread* thread, int* slot)
	{
		if (!thread || !slot)
			return;
		Node* const savedNode = ScriptThread::CurrentScriptNode;
		Node* const node = (Node*)(uintptr_t)(uint32_t)*slot;
		Node* child = node ? node->m_FirstChild : nullptr;
		while (child)
		{
			ScriptThread::CurrentScriptNode = savedNode;
			int childSlot = (int)(uintptr_t)child;
			Local_62EF90(thread, &childSlot);
			if (thread->HasSavedCallStack())
				return;
			child = child->m_NextSibling;
		}
		if (node && node->m_ScriptData && node->m_ScriptData->m_ScriptThread)
		{
			ScriptThread* const scriptThread = node->m_ScriptData->m_ScriptThread;
			uint32_t* const flagWord = (uint32_t*)((char*)scriptThread + 0x34);
			if (ScriptThread::IsThreadExists(scriptThread))
				*flagWord |= 0x8000000u;
			else
				*flagWord |= 0x4000000u;
		}
	}

	//  Purpose: field_60 handler of Combo_Input_Ctrl and thread
	//  handler of method 0x13A (@0x627400, objdump): state 0
	//  parks; states 1/2 gated pop(2) (no saved ref or result 0
	//  falls into the park tail, -1 releases, 1 keeps running);
	//  any other state releases via PopFromCallstack.
	static void Handler_627400(ScriptThread* thread)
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

		ParkTail(thread);
	}

	//  Purpose: thread handler of method 0x11E (@0x627470,
	//  objdump): state 0 sets the element state to 1 and sleeps
	//  forever via SetSleepTime(-1.0f, false); states 1/2 gated
	//  pop(2) — only result 1 keeps running, everything else
	//  (including -1, no saved ref, other states) releases via
	//  PopFromCallstack.
	static void Handler_627470(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: shared thread handler of methods
	//  0x127/0x1F9/0x1FF/0x269/0x296/0x481/0x484/0x535/0x578/
	//  0x579/0x57A/0x57B (@0x6274F0, objdump): state 0
	//  AdjustStackSize(1), sets the element state to 1 and
	//  sleeps forever; states 1/2 gated pop(2) (result 1
	//  returns); -1, other results, no saved ref and any other
	//  state take the release tail: stack size -= 1
	//  (decw [thread+0x34]) then PopFromCallstack.
	static void Handler_6274F0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			break;

		default:
			break;
		}

		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: state handler of method 0x13A (@0x6274C0,
	//  objdump): install the Handler_627400/Handler_627470 pair
	//  in phase 0 (@0x48CE10) against GlobalScriptsArray[398]
	//  (@0xA3BDDC) on the current node, then tail
	//  DecreaseStateMessageCount (@0x48CD50).
	static void State_6274C0(ScriptThread* thread, void* args)
	{
		(void)args;
		thread->StoreMethodInformation(&Handler_627400, 0,
			(void (*)(ScriptThread*))&Handler_627470,
			ScriptThread::CurrentScriptNode,
			(Scriptbaked*)GlobalScriptsArray[398]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x11E (@0x627C00,
	//  objdump): install the Handler_627470/Handler_6274F0 pair
	//  in phase -1 (@0x48CDF0) against GlobalScriptsArray[398]
	//  on the current node, then tail DecreaseStateMessageCount.
	static void State_627C00(ScriptThread* thread, void* args)
	{
		(void)args;
		thread->StoreMethodInformation(&Handler_627470, -1,
			(void (*)(ScriptThread*))&Handler_6274F0,
			ScriptThread::CurrentScriptNode,
			(Scriptbaked*)GlobalScriptsArray[398]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x127 (@0x6275E0,
	//  objdump): fire script 0x572 (@0x86A340) on the current
	//  node with a one-word buffer holding args[0], then tail
	//  DecreaseStateMessageCount. (CurrentScriptNode is read
	//  for the trigger node; the thread comes from arg 1.)
	static void State_6275E0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf = args ? *(const uint32_t*)args : 0;
		Trig86A340(node, 0x572, &buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x579 (@0x627610,
	//  objdump): AddScriptProperty 0x22 = 1 (@0x869EA0) on the
	//  current node, then DecreaseStateMessageCount.
	static void State_627610(ScriptThread* thread, void* args)
	{
		(void)args;
		AddProp869EA0(ScriptThread::CurrentScriptNode, 0x22, 1);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x57A (@0x627640,
	//  objdump): AddScriptProperty 0x23 = 1 (@0x869EA0) on the
	//  current node, then DecreaseStateMessageCount.
	static void State_627640(ScriptThread* thread, void* args)
	{
		(void)args;
		AddProp869EA0(ScriptThread::CurrentScriptNode, 0x23, 1);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x57B (@0x627670,
	//  objdump): CallPropertySetter 0xEEB (@0x86A6C0) on the
	//  current node with {args[0]}, poll property 0x2F
	//  (@0x869E80), then AddScriptProperty 0x2F =
	//  args[0] | polled; tail DecreaseStateMessageCount.
	static void State_627670(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t arg0 = args ? *(const uint32_t*)args : 0;
		if (node)
			node->CallPropertySetter(0xEEB, &arg0);

		uint32_t polled = 0;
		PollWord_869E80(node, 0x2F, polled);
		AddProp869EA0(node, 0x2F, (int)(arg0 | polled));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x296 (@0x6276D0,
	//  objdump): fire script 0x573 (@0x86A340) on the current
	//  node with no args, then tail DecreaseStateMessageCount.
	static void State_6276D0(ScriptThread* thread, void* args)
	{
		(void)args;
		Trig86A340(ScriptThread::CurrentScriptNode, 0x573, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x578 (@0x627550,
	//  objdump): poll properties 6 and 5 (@0x869E80) as floats;
	//  when params+0x08 * poll6 > poll5 (re-polling 5), store
	//  params+0x08 * poll5 into property 5; fire script 0x571
	//  on the current node; tail DecreaseStateMessageCount.
	static void State_627550(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		const float scale = ParamFloat(node, 0x08);

		uint32_t word6 = 0, word5 = 0;
		PollWord_869E80(node, 6, word6);
		PollWord_869E80(node, 5, word5);

		if (scale * *(const float*)&word6 > *(const float*)&word5)
		{
			uint32_t word5b = 0;
			PollWord_869E80(node, 5, word5b);
			const float stored = scale * *(const float*)&word5b;
			AddProp869EA0(node, 5, (int)*(const uint32_t*)&stored);
		}

		Trig86A340(node, 0x571, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x1FF (@0x6276F0,
	//  objdump): AddScriptProperty (@0x869EA0) args[0] -> 0xF,
	//  args[4] -> 0xE, args[8] -> 0x11, args[0xC] -> 0x10 and
	//  the args+0x10 triple -> 0xD on the current node;
	//  CallPropertySetter 0x7DD (@0x86A6C0) with {args+0x1C};
	//  fire script 0x574; tail DecreaseStateMessageCount.
	static void State_6276F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t* const a = args ? (const uint32_t*)args : nullptr;

		if (a)
		{
			AddProp869EA0(node, 0xF, (int)a[0]);
			AddProp869EA0(node, 0xE, (int)a[1]);
			AddProp869EA0(node, 0x11, (int)a[2]);
			AddProp869EA0(node, 0x10, (int)a[3]);
			AddPropBuf869EA0(node, 0xD, a + 4);
			if (node)
				node->CallPropertySetter(0x7DD, &a[7]);
		}

		Trig86A340(node, 0x574, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x535 (@0x6277C0,
	//  objdump): AddScriptProperty (@0x869EA0) args[0] -> 0x14,
	//  args[4] -> 0x11, args[8] -> 0x10 and the args+0xC triple
	//  -> 0x13 on the current node; CallPropertySetter 0x7DD
	//  (@0x86A6C0) with {1}; fire script 0x575; tail
	//  DecreaseStateMessageCount.
	static void State_6277C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t* const a = args ? (const uint32_t*)args : nullptr;

		if (a)
		{
			AddProp869EA0(node, 0x14, (int)a[0]);
			AddProp869EA0(node, 0x11, (int)a[1]);
			AddProp869EA0(node, 0x10, (int)a[2]);
			AddPropBuf869EA0(node, 0x13, a + 3);
			const uint32_t one = 1;
			if (node)
				node->CallPropertySetter(0x7DD, &one);
		}

		Trig86A340(node, 0x575, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x484 (@0x627870,
	//  objdump): run the recursive flag setter Local_62EF90 on
	//  the Cache+0x264 node's params+0x0C node word (with
	//  CurrentScriptNode set to CommonScriptNode for the call);
	//  bail to Decrease on a saved callstack ref; poll property
	//  0xB3D (@0x86A6A0) on that node, then again on the result
	//  node; TriggerScript (0x4E, 0x101, {1}) (@0x86A2B0) on the
	//  second result; then — when the current node's script
	//  thread exists — set bit 27 on its +0x34 flags word when
	//  IsThreadExists (@0x48CC50) hits, else bit 26 (both paths
	//  end in DecreaseStateMessageCount).
	static void State_627870(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const cacheChild = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x0C);

		int slot = (int)(uintptr_t)cacheChild;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Local_62EF90(thread, &slot);

		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (cacheChild)
		{
			uint32_t wordA = 0;
			cacheChild->GetScriptEntityPropertyValue(0xB3D, (uint8_t*)&wordA);
			Node* const nodeA = (Node*)(uintptr_t)wordA;
			uint32_t wordB = 0;
			if (nodeA)
				nodeA->GetScriptEntityPropertyValue(0xB3D, (uint8_t*)&wordB);

			const uint32_t one = 1;
			if (Node* const nodeB = (Node*)(uintptr_t)wordB)
				nodeB->TriggerScript(0x4E, 0x101, (const uint8_t*)&one);
		}

		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (node && node->m_ScriptData && node->m_ScriptData->m_ScriptThread)
		{
			ScriptThread* const scriptThread = node->m_ScriptData->m_ScriptThread;
			uint32_t* const flagWord = (uint32_t*)((char*)scriptThread + 0x34);
			if (ScriptThread::IsThreadExists(scriptThread))
				*flagWord |= 0x8000000u;
			else
				*flagWord |= 0x4000000u;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x481 (@0x627970,
	//  objdump): mirror of State_627870 with the clearing
	//  helper Local_62F020, TriggerScript (0x4E, 0x101, {0}),
	//  and bits 24/25 cleared (mask 0xF3FFFFFF) on the current
	//  node's script thread +0x34 flags word; tail
	//  DecreaseStateMessageCount.
	static void State_627970(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const cacheChild = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x0C);

		int slot = (int)(uintptr_t)cacheChild;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Local_62F020(thread, &slot);

		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (cacheChild)
		{
			uint32_t wordA = 0;
			cacheChild->GetScriptEntityPropertyValue(0xB3D, (uint8_t*)&wordA);
			Node* const nodeA = (Node*)(uintptr_t)wordA;
			uint32_t wordB = 0;
			if (nodeA)
				nodeA->GetScriptEntityPropertyValue(0xB3D, (uint8_t*)&wordB);

			const uint32_t zero = 0;
			if (Node* const nodeB = (Node*)(uintptr_t)wordB)
				nodeB->TriggerScript(0x4E, 0x101, (const uint8_t*)&zero);
		}

		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (node && node->m_ScriptData && node->m_ScriptData->m_ScriptThread)
		{
			uint32_t* const flagWord =
				(uint32_t*)((char*)node->m_ScriptData->m_ScriptThread + 0x34);
			*flagWord &= 0xf3ffffffu;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x269 (@0x627A50,
	//  objdump): poll property 0xB3D (@0x86A6A0) on the
	//  Cache+0x264 node's params+0x0C node, then again on the
	//  result node; TriggerScript (0x4D, 0x100, nullptr)
	//  (@0x86A2B0) on the second result; then, when the thread
	//  has no saved callstack ref, fire script 0x576
	//  (@0x86A340) on the current node with {*firstResult};
	//  tail DecreaseStateMessageCount.
	static void State_627A50(ScriptThread* thread, void* args)
	{
		(void)args;
		Node* const node = ScriptThread::CurrentScriptNode;

		uint32_t wordA = 0;
		if (Node* const cacheChild = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x0C))
			cacheChild->GetScriptEntityPropertyValue(0xB3D, (uint8_t*)&wordA);

		uint32_t wordB = 0;
		Node* const nodeA = (Node*)(uintptr_t)wordA;
		if (nodeA)
			nodeA->GetScriptEntityPropertyValue(0xB3D, (uint8_t*)&wordB);

		Node* const nodeB = (Node*)(uintptr_t)wordB;
		if (nodeB)
			nodeB->TriggerScript(0x4D, 0x100, nullptr);

		if (!thread->HasCallStackRef())
		{
			uint32_t trigWord = nodeA ? *(const uint32_t*)(uintptr_t)nodeA : 0;
			Trig86A340(node, 0x576, &trigWord);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state handler of method 0x1F9 (@0x627AE0,
	//  objdump): AddScriptProperty (@0x869EA0) args+8 words ->
	//  0xF/0xE/0x11/0x10 and the args+0x18 triple -> 0xD on the
	//  current node; CallPropertySetter 0x7DD (@0x86A6C0) with
	//  {args+0x24}; fire script 0x577 with a stack buffer word;
	//  store that buffer word into local slot 0 (at
	//  CurrentLocalOffset @0xA3B760); then, when the thread has
	//  no saved callstack ref, compute args[0]: when args+0x28
	//  != 0, args[0] = (args[4] == slot0Word); else
	//  args[0] = ((args[4] & slot0Word) > 0) (native setg on the
	//  test flags). Tail DecreaseStateMessageCount.
	static void State_627AE0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const a = args ? (uint32_t*)args : nullptr;

		uint32_t trigWord = 0;
		if (a)
		{
			AddProp869EA0(node, 0xF, (int)a[2]);
			AddProp869EA0(node, 0xE, (int)a[3]);
			AddProp869EA0(node, 0x11, (int)a[4]);
			AddProp869EA0(node, 0x10, (int)a[5]);
			AddPropBuf869EA0(node, 0xD, a + 6);
			if (node)
				node->CallPropertySetter(0x7DD, &a[9]);
		}

		Trig86A340(node, 0x577, &trigWord);
		thread->CurrentLocalSlot(0) = (int)trigWord;

		if (a && !thread->HasCallStackRef())
		{
			if (a[0x28 / sizeof(uint32_t)] != 0)
				a[0] = (a[1] == trigWord) ? 1 : 0;
			else
				a[0] = ((int32_t)(a[1] & trigWord) > 0) ? 1 : 0;
		}

		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Combo_Input_Ctrl", "Node", false, true);
		inst->AddMember(0x14ce, nullptr, 0);
		inst->AddMember(0xb48, nullptr, 0);
		inst->SetField60(&Handler_627400);
		inst->AddMethod(0x11e, &Handler_627470, &State_627C00);
		inst->AddMethod(0x127, &Handler_6274F0, &State_6275E0);
		inst->AddMethod(0x13a, &Handler_627400, &State_6274C0);
		inst->AddMethod(0x1f9, &Handler_6274F0, &State_627AE0);
		inst->AddMethod(0x1ff, &Handler_6274F0, &State_6276F0);
		inst->AddMethod(0x269, &Handler_6274F0, &State_627A50);
		inst->AddMethod(0x296, &Handler_6274F0, &State_6276D0);
		inst->AddMethod(0x481, &Handler_6274F0, &State_627970);
		inst->AddMethod(0x484, &Handler_6274F0, &State_627870);
		inst->AddMethod(0x535, &Handler_6274F0, &State_6277C0);
		inst->AddMethod(0x578, &Handler_6274F0, &State_627550);
		inst->AddMethod(0x579, &Handler_6274F0, &State_627610);
		inst->AddMethod(0x57a, &Handler_6274F0, &State_627640);
		inst->AddMethod(0x57b, &Handler_6274F0, &State_627670);
		inst->AddLocal(&Handler_627400, nullptr);
		inst->AddLocal(&Handler_627470, nullptr);
		inst->AddLocal(&Handler_6274F0, tINTEGER);
		inst->CalculateSize();
		return inst;
	};
};

Combo_Input_Ctrl::Create();
