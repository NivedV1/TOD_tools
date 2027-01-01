class target_ctrl : public Scriptbaked
{
public:
	//  Purpose: node word at a byte offset in a node's parameter
	//  block as a Node* (Common/Cache walks in State_7B29C0).
	//  Null guards are port-side (native dereferences unchecked).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (camera_system PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: native @0x869E60 thunk: node->m_ScriptEntity->
	//  Script->_48A7E0(node, scriptId, args) -- direct script send,
	//  no TriggerGlobalScript fallback. Null guards are port-side
	//  (bird_root SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: clear the list(entity) word at a params offset
	//  via GlobalScriptsArray[65] operation 3 (clear) with the
	//  repo pointer-array convention (bd807ca); used by
	//  State_7AD310 on params+0x58.
	static void ParamEntityListClear(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return;
		uint32_t listWord = node->m_Parameters[byteOffset / sizeof(uint32_t)];
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType && listWord)
		{
			int* pp[1] = {(int*)&listWord};
			listType->PerformOperation(3, pp);
			node->m_Parameters[byteOffset / sizeof(uint32_t)] = listWord;
		}
	}

	//  Purpose: raw list(entity) count/elem reads for
	//  State_7AD230's params+0x20 sweep (camera_sound_ctrl
	//  RawList* precedent): count = [storage+8] / elemSizeDwords
	//  (GlobalScriptsArray[65] type +0x24), buffer =
	//  [[storage+4]+4].
	static int EntityListCount(uint32_t storageWord)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[65];
		const int elemSize = type ? *(const int*)((const char*)type + 0x24) : 0;
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0)
			return 0;
		const auto* list = (const std::vector<char>*)(uintptr_t)storageWord;
		return (int)(list->size() / ((size_t)elemSize * 4));
	}

	static uint32_t EntityListElemWord(uint32_t storageWord, int index)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[65];
		const int elemSize = type ? *(const int*)((const char*)type + 0x24) : 0;
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0 || index < 0)
			return 0;
		auto* list = (std::vector<char>*)(uintptr_t)storageWord;
		const size_t stride = (size_t)elemSize * 4;
		if (((size_t)index + 1) * stride > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * stride);
	}

	//  Purpose: native @0x7ACE90 (called by @0x7AD010): resolves the
	//  "Default_Target" child of the current node into params+0x18
	//  (falling back to the node itself) and "Head_Sub_Target" into
	//  params+0x1C (falling back to params+0x18), journalling 4/5,
	//  then clears the params+0x20 entity list (Global65 op3) and
	//  re-adds every child except params+0x18 (journal 6 + op9 per
	//  element). Each resolve block bails when a saved callstack ref
	//  is set (native checks [thread+0x3C]).
	static void Sub_7ACE90(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		auto findStore = [&](const char* name, int journal, int off) -> uint32_t
		{
			int findArgs[2] = {0, (int)(uintptr_t)name};
			node->FindNode_Impl(findArgs);
			node->_86B4B0((uint32_t)journal);
			params[off / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			return (uint32_t)findArgs[0];
		};

		if (findStore("Default_Target", 4, 0x18) == 0)
		{
			if (thread && thread->HasCallStackRef())
				return;
			node->_86B4B0(4);
			params[0x18 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)node;
		}
		else if (thread && thread->HasCallStackRef())
			return;

		if (findStore("Head_Sub_Target", 5, 0x1c) == 0)
		{
			if (thread && thread->HasCallStackRef())
				return;
			node->_86B4B0(5);
			params[0x1c / sizeof(uint32_t)] = params[0x18 / sizeof(uint32_t)];
		}
		else if (thread && thread->HasCallStackRef())
			return;

		node->_86B4B0(6);
		ParamEntityListClear(node, 0x20);
		for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
		{
			if ((uint32_t)(uintptr_t)child == params[0x18 / sizeof(uint32_t)])
				continue;
			node->_86B4B0(6);
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			uint32_t childWord = (uint32_t)(uintptr_t)child;
			uint32_t listWord = params[0x20 / sizeof(uint32_t)];
			int* pp[2] = {(int*)&childWord, (int*)&listWord};
			if (listType && listWord)
				listType->PerformOperation(9, pp);
		}
	}

	//  Purpose: native @0x7AD010 (helper for state 0x13A): journals
	//  0x11, zeroes params+0x4C, runs Sub_7ACE90, then (bailing on a
	//  saved callstack ref) resolves the target parent from
	//  Cache params+0xD4 (node->m_Parent when it has that property,
	//  else its parent), journals 0x15, stores it to params+0x5C and
	//  ORs 0x40 into its user type; finally, when the parent has
	//  Cache params+0xCC and its property 0 equals 1 and Cache
	//  params+0xA8 equals 2, journals 1 and zeroes params+0xC.
	static void Sub_7AD010(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(0x11);
		params[0x4c / sizeof(uint32_t)] = 0;
		Sub_7ACE90(thread);
		if (thread && thread->HasCallStackRef())
			return;

		Node* const parent = node->m_Parent;
		int has[2] = {0, 0};
		has[1] = (int)ParamWord(CacheScriptNode, 0xd4);
		if (parent)
			parent->HasPropertyId(has);
		Node* const found = has[0] ? parent : (parent ? parent->m_Parent : nullptr);
		node->_86B4B0(0x15);
		params[0x5c / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found;
		if (found)
			found->SetUserType(found->GetUserType() | 0x40);

		has[1] = (int)ParamWord(CacheScriptNode, 0xcc);
		if (parent)
			parent->HasPropertyId(has);
		if (has[0])
		{
			uint32_t prop0 = 0;
			PollWord_869E80(parent, 0, prop0);
			if (prop0 == 1 && ParamWord(CacheScriptNode, 0xa8) == 2)
			{
				node->_86B4B0(1);
				params[0xc / sizeof(uint32_t)] = 0;
			}
		}
	}

	//  Purpose: native @0x7ACF90 (helper for state 0x144): sends
	//  scriptId -8 to the Cache params+0x26C node with {params+0x5C},
	//  then -- when no saved callstack ref is set -- scriptId -5 to
	//  the Cache params+0x27C node with {params+0x5C}.
	static void Sub_7ACF90(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		uint32_t arg = params[0x5c / sizeof(uint32_t)];
		SendScript((Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x26c), -8, &arg);
		if (!thread || !thread->HasCallStackRef())
		{
			arg = params[0x5c / sizeof(uint32_t)];
			SendScript((Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x27c), -5, &arg);
		}
	}

	//  Purpose: native @0x7AF7A0 (helper for state 0x2D0): sets
	//  property 5 = 0 on the params+0x18 node (@0x869EA0
	//  AddScriptProperty), journals 6, then walks the params+0x20
	//  entity list and does the same on each element with journal 6
	//  per element (count re-read from the list every iteration).
	static void Sub_7AF7A0(ScriptThread* thread)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		uint32_t zero = 0;
		Node* const first = (Node*)(uintptr_t)params[0x18 / sizeof(uint32_t)];
		if (first)
			first->AddScriptProperty(5, &zero);
		node->_86B4B0(6);
		for (int i = 0; i < EntityListCount(params[0x20 / sizeof(uint32_t)]); ++i)
		{
			Node* const elem =
				(Node*)(uintptr_t)EntityListElemWord(params[0x20 / sizeof(uint32_t)], i);
			zero = 0;
			if (elem)
				elem->AddScriptProperty(5, &zero);
			node->_86B4B0(6);
		}
	}

	//  Purpose: documented no-op stub for the SecuROM VM-thunked
	//  (thread, &tmpWord) resolve helpers @0x7AFC20, @0x7AFCB0,
	//  @0x7AFD50, @0x7AFDF0, @0x7B1B80, @0x7B1C50, @0x7B1D10,
	//  @0x7B1DB0, @0x7B1E40 and @0x7AE410, leaving *tmp unchanged.
	//  In the GOG image these have real bodies (they read property
	//  0x2A8, send a negative scriptId through @0x869E60 and then run
	//  a further targeting core, @0x7AE1E0 or @0x7AFE90); porting
	//  them requires porting those cores (@0x7AE1E0/@0x7ACAC0,
	//  @0x7AFE90) as well, so they stay stubs here pending that
	//  deeper pass. The real-bodied helpers
	//  @0x7AD400 (0x2DB), @0x7AD9B0 (0x2DC), @0x7ADF60 (0x2DE),
	//  @0x7B1F50 (0x2DD) and @0x7AE410 are likewise large native
	//  bodies (0x271-0x138E bytes each) modelled by the same stub.
	static void VmCallTmp(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: no-Adjust park thread handler @0x7AC850
	//  (field_60; thread handler for methods
	//  0x13A/0x13C/0x144): state 0 parks directly; states 1/2
	//  gate pop(2); -1/default pops the callstack with no
	//  stack-size decrement; gate result 1 returns; otherwise
	//  parks (Handler_61DDE0 precedent in CollisionWarning.h).
	static void Handler_7AC850(ScriptThread* thread)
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

	//  Purpose: sleep thread handler @0x7ACA20 (thread for
	//  method 0x11E): state 0 writes state 1 and sleeps -1.0 s
	//  (SetSleepTime @48F2E0); states 1/2 gate pop(2) — only a
	//  result of 1 returns quietly, every other path (including
	//  no saved ref) pops the callstack with no decrement.
	static void Handler_7ACA20(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				if (thread->PopFromStackAndSetCurrent(2) == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: Adjust(5) park thread handler @0x7AD160 (thread
	//  for methods 0x13E and 0x2CD-0x2DF; locals tVECTOR,
	//  tEntity, tINTEGER span 5 dwords): state 0 adjusts 5 then
	//  parks; states 1/2 gate pop(2) with a five-slot decrement
	//  on the pop paths; park epilogue as in Handler_7AC850.
	static void Handler_7AD160(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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
					for (int i = 0; i < 5; ++i)
						thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			for (int i = 0; i < 5; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x11E (@0x7AF830,
	//  objdump): installs the Handler_7ACA20 -> Handler_7AD160
	//  transition pair (@0x48CDF0, field_4=-1) on the current
	//  node with dummy GlobalScriptsArray[90] ([0xA3B90C]).
	//  Ends with DecreaseStateMessageCount.
	static void State_7AF830(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7ACA20, -1, &Handler_7AD160,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[90]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x7AD120,
	//  objdump): runs the native helper Sub_7AD010, then, when no
	//  saved callstack ref is set, installs the
	//  Handler_7AC850 -> Handler_7ACA20 transition pair
	//  (@0x48CE10, field_4=0) with dummy GlobalScriptsArray[90].
	//  Ends with DecreaseStateMessageCount.
	static void State_7AD120(ScriptThread* thread, void*)
	{
		Sub_7AD010(thread);
		if (thread && !thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_7AC850, 0, &Handler_7ACA20,
			                               ScriptThread::CurrentScriptNode,
			                               (Scriptbaked*)GlobalScriptsArray[90]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x7ACFF0,
	//  objdump): runs the native helper Sub_7ACF90, then the
	//  DecreaseStateMessageCount tail.
	static void State_7ACFF0(ScriptThread* thread, void*)
	{
		Sub_7ACF90(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7AC8C0,
	//  objdump): refreshes the params+0x4C/+0x48/+0x2C/+0x30
	//  node words through ClearNodePairIfTaggedForUnload
	//  (@629490) under the Common node (journals 0x11/0x10/0x9/
	//  0xA, bailing to the Decrease tail when a saved callstack
	//  ref appears), then refreshes the params+0x58 entity list
	//  through FilterListPairEraseTaggedForUnload (@62F310)
	//  with journal 0x14 bracketing and a Global65 list Delete.
	//  Ends with DecreaseStateMessageCount.
	static void State_7AC8C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			auto refreshPair = [&](int offset, int journal) {
				uint32_t pair[2] = {0, params[offset / sizeof(uint32_t)]};
				ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
				node->_86B4B0(journal);
				params[offset / sizeof(uint32_t)] = pair[0];
			};

			refreshPair(0x4c, 0x11);
			if (!thread->HasCallStackRef())
			{
				refreshPair(0x48, 0x10);
				if (!thread->HasCallStackRef())
				{
					refreshPair(0x2c, 0x9);
					if (!thread->HasCallStackRef())
					{
						refreshPair(0x30, 0xa);
						if (!thread->HasCallStackRef())
						{
							node->_86B4B0(0x14);
							uint32_t pair[2] = {0, params[0x58 / sizeof(uint32_t)]};
							ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
							node->_86B4B0(0x14);
							DataType* const listType = (DataType*)GlobalScriptsArray[65];
							if (listType)
								listType->Delete((char*)&params[0x58 / sizeof(uint32_t)]);
							params[0x58 / sizeof(uint32_t)] = pair[0];
						}
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x7AD310,
	//  objdump): journals 9, zeroes params+0x2C, journals 0x14
	//  and clears the params+0x58 entity list (Global65 op3).
	//  Ends with DecreaseStateMessageCount.
	static void State_7AD310(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(9);
			node->m_Parameters[0x2c / sizeof(uint32_t)] = 0;
			node->_86B4B0(0x14);
			ParamEntityListClear(node, 0x58);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2CD (@0x7AD1E0,
	//  objdump): snapshots the current node's world position
	//  (@88CA80) into local slots 0-2. Ends with the
	//  DecreaseStateMessageCount tail.
	static void State_7AD1E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && thread)
		{
			Vector4f worldPos;
			node->GetWorldPos(worldPos);
			thread->CurrentLocalSlot(0) = *(const int*)&worldPos.x;
			thread->CurrentLocalSlot(1) = *(const int*)&worldPos.y;
			thread->CurrentLocalSlot(2) = *(const int*)&worldPos.z;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2CF (@0x7AD230,
	//  objdump): triggers global script 0x13A on the
	//  params+0x18 node (TriggerGlobalScript @86A340), then
	//  sweeps the params+0x20 entity list (slot4 from -1,
	//  journalling 6 per element into slot3) triggering 0x13A
	//  on each element node; a set saved callstack ref bails
	//  to the Decrease tail. Ends with DecreaseStateMessageCount.
	static void State_7AD230(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			Node* const first = (Node*)(uintptr_t)params[0x18 / sizeof(uint32_t)];
			if (first)
				first->TriggerGlobalScript(0x13a, nullptr);

			if (!thread->HasCallStackRef())
			{
				thread->CurrentLocalSlot(4) = -1;
				node->_86B4B0(6);
				++thread->CurrentLocalSlot(4);
				while (thread->CurrentLocalSlot(4) <
					EntityListCount(params[0x20 / sizeof(uint32_t)]))
				{
					const uint32_t elem = EntityListElemWord(
						params[0x20 / sizeof(uint32_t)], thread->CurrentLocalSlot(4));
					thread->CurrentLocalSlot(3) = (int)elem;
					Node* const elemNode = (Node*)(uintptr_t)elem;
					if (elemNode)
						elemNode->TriggerGlobalScript(0x13a, nullptr);
					if (thread->HasCallStackRef())
						break;
					node->_86B4B0(6);
					++thread->CurrentLocalSlot(4);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2D0 (@0x7AF860,
	//  objdump): runs the native helper Sub_7AF7A0, then the
	//  DecreaseStateMessageCount tail.
	static void State_7AF860(ScriptThread* thread, void*)
	{
		Sub_7AF7A0(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: shared body of the one-argument resolve states
	//  0x2D3 (@0x7B1A40, helper @7AFC20), 0x2D7 (@0x7B1A90,
	//  helper @7AFCB0), 0x2D8 (@0x7B1AE0, helper @7AFD50) and
	//  0x2D9 (@0x7B1B30, helper @7AFDF0), all SecuROM VM thunks
	//  modelled by VmCallTmp: journal 0xF, params+0x44 =
	//  args[0], run the helper on a tmp word seeded with
	//  args[0], journal 8, params+0x28 = tmp. Ends with
	//  DecreaseStateMessageCount.
	static void ResolveOneArgState(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0xf);
			uint32_t tmp = args ? *(const uint32_t*)args : 0;
			params[0x44 / sizeof(uint32_t)] = tmp;
			VmCallTmp(thread, &tmp);
			node->_86B4B0(8);
			params[0x28 / sizeof(uint32_t)] = tmp;
		}
		thread->DecreaseStateMessageCount();
	}

	static void State_7B1A40(ScriptThread* thread, void* args) { ResolveOneArgState(thread, args); }
	static void State_7B1A90(ScriptThread* thread, void* args) { ResolveOneArgState(thread, args); }
	static void State_7B1AE0(ScriptThread* thread, void* args) { ResolveOneArgState(thread, args); }
	static void State_7B1B30(ScriptThread* thread, void* args) { ResolveOneArgState(thread, args); }

	//  Purpose: shared body of the two/three-argument resolve
	//  states 0x2D2 (@0x7B2A90, helper @7B1C50), 0x2D4
	//  (@0x7B2AE0, helper @7B1D10), 0x2D5 (@0x7B2B40, helper
	//  @7B1DB0, also stores args[2] under journal 0x10) and
	//  0x2D6 (@0x7B2BB0, helper @7B1E40), all SecuROM VM thunks
	//  modelled by VmCallTmp: journal 0xE, params+0x40 =
	//  args[0]; journal 0xF, params+0x44 = args[1]; run the
	//  helper; journal 8, params+0x28 = tmp. Ends with
	//  DecreaseStateMessageCount.
	static void ResolveArgsState(ScriptThread* thread, void* args, bool threeArgs)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			const uint32_t* const argWords = (const uint32_t*)args;
			node->_86B4B0(0xe);
			params[0x40 / sizeof(uint32_t)] = args ? argWords[0] : 0;
			node->_86B4B0(0xf);
			params[0x44 / sizeof(uint32_t)] = args ? argWords[1] : 0;
			if (threeArgs)
			{
				node->_86B4B0(0x10);
				params[0x48 / sizeof(uint32_t)] = args ? argWords[2] : 0;
			}
			uint32_t tmp = 0;
			VmCallTmp(thread, &tmp);
			node->_86B4B0(8);
			params[0x28 / sizeof(uint32_t)] = tmp;
		}
		thread->DecreaseStateMessageCount();
	}

	static void State_7B2A90(ScriptThread* thread, void* args) { ResolveArgsState(thread, args, false); }
	static void State_7B2AE0(ScriptThread* thread, void* args) { ResolveArgsState(thread, args, false); }
	static void State_7B2B40(ScriptThread* thread, void* args) { ResolveArgsState(thread, args, true); }
	static void State_7B2BB0(ScriptThread* thread, void* args) { ResolveArgsState(thread, args, false); }

	//  Purpose: paired state for method 0x2D1 (@0x7B29C0,
	//  objdump): two-argument resolve like ResolveArgsState,
	//  but the helper is selected by a gate chain — the
	//  Common params+0x84 node equals params+0x5C, Cache
	//  params+0xA8 == 2 and that node's params+0x48 node's
	//  params+0x6C != 0x11 selects helper @7B1E40, otherwise
	//  helper @7B1B80 (both VM thunks, VmCallTmp stub).
	//  Journals 0xE/0xF store args, journal 8 stores the result
	//  to params+0x28. Ends with DecreaseStateMessageCount.
	static void State_7B29C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			const uint32_t* const argWords = (const uint32_t*)args;
			node->_86B4B0(0xe);
			params[0x40 / sizeof(uint32_t)] = args ? argWords[0] : 0;
			node->_86B4B0(0xf);
			params[0x44 / sizeof(uint32_t)] = args ? argWords[1] : 0;

			Node* const common84 = ParamNode(CommonScriptNode, 0x84);
			const bool mainPath =
				common84 && (uint32_t)(uintptr_t)common84 == params[0x5c / sizeof(uint32_t)] &&
				ParamWord(CacheScriptNode, 0xa8) == 2 &&
				ParamWord(ParamNode(common84, 0x48), 0x6c) != 0x11;
			(void)mainPath; //  selects @7B1E40 vs @7B1B80; both VmCallTmp stubs

			uint32_t tmp = 0;
			VmCallTmp(thread, &tmp);
			node->_86B4B0(8);
			params[0x28 / sizeof(uint32_t)] = tmp;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: native @0x7AD360 (helper for state 0x2DA): writes
	//  params+0x48 to *out when it is zero (no journal); otherwise
	//  journals 0x14 and scans the params+0x58 entity list, returning
	//  params+0x48 as soon as it finds that node in the list (journal
	//  0x14 per element checked), else params+0x2C.
	static void Sub_7AD360(ScriptThread* thread, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		uint32_t* const params = node->m_Parameters;
		if (!params[0x48 / sizeof(uint32_t)])
		{
			*out = params[0x2c / sizeof(uint32_t)];
			return;
		}
		node->_86B4B0(0x14);
		for (int i = 0; i < EntityListCount(params[0x58 / sizeof(uint32_t)]); ++i)
		{
			const uint32_t elem = EntityListElemWord(params[0x58 / sizeof(uint32_t)], i);
			if (elem == params[0x48 / sizeof(uint32_t)])
			{
				*out = params[0x48 / sizeof(uint32_t)];
				return;
			}
			node->_86B4B0(0x14);
		}
		*out = params[0x2c / sizeof(uint32_t)];
	}

	//  Purpose: shared body of the poll states 0x2DA
	//  (@0x7AF880, helper @7AD360), 0x2DB (@0x7AF940, helper
	//  @0x7AD400), 0x2DC (@0x7AFA00, helper @7AD9B0), 0x2DD
	//  (@0x7B2C10, helper @7B1F50) and 0x2DE (@0x7AFAC0, helper
	//  @7ADF60): journal 0x10, params+0x48 = args[0], run the
	//  helper on a tmp word seeded with args[0] (@7AD360 ported as
	//  Sub_7AD360; the other four are large native bodies still
	//  modelled by the VmCallTmp stub), journal 9, params+0x2C =
	//  tmp; bail on a saved callstack ref or a zero params+0x2C;
	//  poll property 6 on that node (bail on zero), poll 6 and 4
	//  again, journal 0xA, params+0x30 = the property-4 result.
	//  Ends with DecreaseStateMessageCount.
	static void PollResolveState(ScriptThread* thread, void* args, void (*helper)(ScriptThread*, uint32_t*))
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0x10);
			uint32_t tmp = args ? *(const uint32_t*)args : 0;
			params[0x48 / sizeof(uint32_t)] = tmp;
			helper(thread, &tmp);
			node->_86B4B0(9);
			params[0x2c / sizeof(uint32_t)] = tmp;

			Node* const target = (Node*)(uintptr_t)params[0x2c / sizeof(uint32_t)];
			if (!thread->HasCallStackRef() && target)
			{
				uint32_t out = 0;
				PollWord_869E80(target, 6, out);
				if (out != 0)
				{
					PollWord_869E80(target, 6, out);
					PollWord_869E80(target, 4, out);
					node->_86B4B0(0xa);
					params[0x30 / sizeof(uint32_t)] = out;
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	static void State_7AF880(ScriptThread* thread, void* args) { PollResolveState(thread, args, &Sub_7AD360); }
	static void State_7AF940(ScriptThread* thread, void* args) { PollResolveState(thread, args, &VmCallTmp); }
	static void State_7AFA00(ScriptThread* thread, void* args) { PollResolveState(thread, args, &VmCallTmp); }
	static void State_7AFAC0(ScriptThread* thread, void* args) { PollResolveState(thread, args, &VmCallTmp); }
	static void State_7B2C10(ScriptThread* thread, void* args) { PollResolveState(thread, args, &VmCallTmp); }

	//  Purpose: paired state for method 0x2DF (@0x7AFB80,
	//  objdump): polls properties 6 and 4 on the args[0] node,
	//  builds the five-word buffer {args[2] float, property-4
	//  result, 0, args[1] float, 1} (stack offsets @0x7AFBB5-
	//  @0x7AFBDD) and runs the VM-thunked helper @7AE410 stub
	//  on it, journals 8 and stores buf[0] to params+0x28.
	//  Ends with DecreaseStateMessageCount.
	static void State_7AFB80(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* const params = node->m_Parameters;
			const uint32_t* const argWords = (const uint32_t*)args;
			Node* const argNode = args ? (Node*)(uintptr_t)argWords[0] : nullptr;
			uint32_t out6 = 0, out4 = 0;
			PollWord_869E80(argNode, 6, out6);
			PollWord_869E80(argNode, 4, out4);
			uint32_t buf[5] = {
				args ? argWords[2] : 0,
				out4,
				0,
				args ? argWords[1] : 0,
				1,
			};
			VmCallTmp(thread, buf);
			node->_86B4B0(8);
			params[0x28 / sizeof(uint32_t)] = buf[0];
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("target_ctrl", "Node", false, true);

		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0xa0c, (char*)"1", 0);
		inst->AddMember(0xa0d, (char*)"1", 0);
		inst->AddMember(0xa0e, (char*)"0.100000", 0);
		inst->AddMember(0xa0f, nullptr, 0);
		inst->AddMember(0xa10, nullptr, 0);
		inst->AddMember(0xa11, nullptr, 0);
		inst->AddMember(0xa12, (char*)"false", 0);
		inst->AddMember(0xa13, nullptr, 0);
		inst->AddMember(0xa14, nullptr, 0);
		inst->AddMember(0xa15, nullptr, 0);
		inst->AddMember(0xa0b, (char*)"false", 0);
		inst->AddMember(0xa16, nullptr, 0);
		inst->AddMember(0xa17, nullptr, 0);
		inst->AddMember(0x10e, nullptr, 0);
		inst->AddMember(0xf3, nullptr, 0);
		inst->AddMember(0xa18, nullptr, 0);
		inst->AddMember(0xa19, nullptr, 0);
		inst->AddMember(0xa1a, nullptr, 0);
		inst->AddMember(0xa1b, nullptr, 0);
		inst->AddMember(0xa1c, nullptr, 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0xa1e, (char*)"-1.000000", 0);
		inst->AddMember(0xa1f, (char*)"10000.000000", 0);
		inst->AddMember(0xa20, (char*)"0", 0);
		inst->AddMember(0xa21, (char*)"0", 0);
		inst->AddMember(0xa22, (char*)"-1", 0);
		inst->AddMember(0xa23, (char*)"0", 0);
		inst->AddMember(0xa24, (char*)"-100000", 0);
		//  *(inst+0x60) = @0x7AC850 (objdump @0x7B2D1B).
		inst->SetField60(&Handler_7AC850);

		//  Method registrations in Create (objdump): 0x11E
		//  (thread @7ACA20, state @7AF830), 0x13A (@7AC850/
		//  @7AD120), 0x13C (@7AC850/@7AC8C0), 0x13E (@7AD160/
		//  @7AD310), 0x144 (@7AC850/@7ACFF0), 0x2CD (@7AD160/
		//  @7AD1E0), 0x2CF (@7AD160/@7AD230), 0x2D0 (@7AD160/
		//  @7AF860), 0x2D1 (@7AD160/@7B29C0), 0x2D2 (@7AD160/
		//  @7B2A90), 0x2D3 (@7AD160/@7B1A40), 0x2D4 (@7AD160/
		//  @7B2AE0), 0x2D5 (@7AD160/@7B2B40), 0x2D6 (@7AD160/
		//  @7B2BB0), 0x2D7 (@7AD160/@7B1A90), 0x2D8 (@7AD160/
		//  @7B1AE0), 0x2D9 (@7AD160/@7B1B30), 0x2DA (@7AD160/
		//  @7AF880), 0x2DB (@7AD160/@7AF940), 0x2DC (@7AD160/
		//  @7AFA00), 0x2DD (@7AD160/@7B2C10), 0x2DE (@7AD160/
		//  @7AFAC0), 0x2DF (@7AD160/@7AFB80).
		inst->AddMethod(0x11e, &Handler_7ACA20, &State_7AF830);
		inst->AddMethod(0x13a, &Handler_7AC850, &State_7AD120);
		inst->AddMethod(0x13c, &Handler_7AC850, &State_7AC8C0);
		inst->AddMethod(0x13e, &Handler_7AD160, &State_7AD310);
		inst->AddMethod(0x144, &Handler_7AC850, &State_7ACFF0);
		inst->AddMethod(0x2cd, &Handler_7AD160, &State_7AD1E0);
		inst->AddMethod(0x2cf, &Handler_7AD160, &State_7AD230);
		inst->AddMethod(0x2d0, &Handler_7AD160, &State_7AF860);
		inst->AddMethod(0x2d1, &Handler_7AD160, &State_7B29C0);
		inst->AddMethod(0x2d2, &Handler_7AD160, &State_7B2A90);
		inst->AddMethod(0x2d3, &Handler_7AD160, &State_7B1A40);
		inst->AddMethod(0x2d4, &Handler_7AD160, &State_7B2AE0);
		inst->AddMethod(0x2d5, &Handler_7AD160, &State_7B2B40);
		inst->AddMethod(0x2d6, &Handler_7AD160, &State_7B2BB0);
		inst->AddMethod(0x2d7, &Handler_7AD160, &State_7B1A90);
		inst->AddMethod(0x2d8, &Handler_7AD160, &State_7B1AE0);
		inst->AddMethod(0x2d9, &Handler_7AD160, &State_7B1B30);
		inst->AddMethod(0x2da, &Handler_7AD160, &State_7AF880);
		inst->AddMethod(0x2db, &Handler_7AD160, &State_7AF940);
		inst->AddMethod(0x2dc, &Handler_7AD160, &State_7AFA00);
		inst->AddMethod(0x2dd, &Handler_7AD160, &State_7B2C10);
		inst->AddMethod(0x2de, &Handler_7AD160, &State_7AFAC0);
		inst->AddMethod(0x2df, &Handler_7AD160, &State_7AFB80);

		//  Local registrations in Create (objdump): (@7AC850,
		//  null), (@7ACA20, null), (@7AD160, tVECTOR
		//  [0xA3CEB4]), (@7AD160, tEntity [0xA3CEE0]),
		//  (@7AD160, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7AC850, nullptr);
		inst->AddLocal(&Handler_7ACA20, nullptr);
		inst->AddLocal(&Handler_7AD160, tVECTOR);
		inst->AddLocal(&Handler_7AD160, tEntity);
		inst->AddLocal(&Handler_7AD160, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

target_ctrl::Create();
