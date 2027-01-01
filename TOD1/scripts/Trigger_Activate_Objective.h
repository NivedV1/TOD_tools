class Trigger_Activate_Objective : public Scriptbaked
{
public:
	//  Purpose: node word at a byte offset in a node's parameter
	//  block as a Node* (params walks). Null guards are port-side
	//  (native dereferences unchecked; Trigger_Activate_Combo
	//  ParamNode precedent).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (camera_system SendScript).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (trailer_ctrl PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll one entity property word (@0x86A6A0
	//  GetScriptEntityPropertyValue) and return it (zeroed first;
	//  Trigger_Activate_Door PollWord_86A6A0 precedent).
	static uint32_t PollWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: model the native tSTRING PerformOperation(1) used by
	//  @0x631940: true when the string word is empty. Op 1
	//  (@0x87A4A1) calls AreEqual(params[1], params[2]) through
	//  vtable+0x38 and stores the bool result (1 = equal); the
	//  empty-string constant is @0x9B3356. The repo StringType has
	//  no PerformOperation override, so this is modelled directly
	//  (Trigger_Activate_Prop StringIsEmpty_631940 precedent). A
	//  null word counts as empty (port-side guard; native
	//  dereferences it).
	static bool StringIsEmpty_631940(const uint32_t word)
	{
		const char* text = (const char*)(uintptr_t)word;
		return !text || text[0] == '\0';
	}

	//  Purpose: run one operation of GlobalScriptsArray[65]
	//  (list(entity), @0xA3B8A8) through the DataType virtual so
	//  the port's ListType implementation owns the params layout
	//  (Trigger_Activate_Prop ListOp_Entity precedent).
	static void ListOp_Entity(const int operationId, uint32_t* params)
	{
		if (GlobalScriptsArray[65])
			((DataType*)GlobalScriptsArray[65])->PerformOperation(operationId, params);
	}

	//  Purpose: pair resolve @0x631940 (cdecl (thread, pair);
	//  pair[1] = node; called by Helper_7E8E80 below under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA, so this is a full port:
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5, re-polled before every
	//     comparison as native: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the
	//     name resolve below; any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string (@0x9B3356,
	//     op1 = AreEqual). An EMPTY name also needs 0x5B7 == 0xB,
	//     otherwise pair[0] = 0 (native: `je find` on the op1 result,
	//     i.e. find when the name is non-empty; see @0x631A84). Then
	//     finds that name below the base node (the parent for case 5,
	//     the CurrentScriptNode's scene for case 3), stores the result
	//     into 0x5B4 and gates on a saved callstack ref. 0x5B4
	//     nonzero, or 0x5B7 in {0xB, 0xE}, continues to the tail;
	//     otherwise pair[0] = 0;
	//   - tail: when the node has "ActionList" (@0x9C04D4,
	//     @0x86A0E0), clears the 0x5B8 list (ListType op 3), walks
	//     the children that have the Cache params+0xD4 property
	//     (@0x86A130) and pushes those whose property word is 0 or 2
	//     into the 0x5B8 list (ListType op 9); then, when the parent
	//     has "Reactivate" (@0x9C04C8), copies the parent's 0x5B9
	//     word into the node's 0x5B9.
	//  pair[0] is written as ebx or 0 and left untouched on the
	//  callstack-ref returns. ebx is 1 on every reachable write
	//  (@0x631CED restores it), the 0xB flag only distinguishing the
	//  case-3/5 name gate. Null guards are port-side.
	static void VmPair_631940(ScriptThread* thread, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[1];
		if (!node || !node->m_Parameters)
			return;

		uint32_t one = 1;
		node->CallPropertySetter(0x5B3, &one);
		uint32_t zero = 0;
		node->CallPropertySetter(0x5B4, &zero);

		uint32_t ebx = 1;
		bool tail = false;

		//  0x631AA2 / 0x631BAE: name resolve shared by cases 3/5.
		//  Returns 0 = return without writing pair[0], 1 = pair[0]
		//  = 0, 2 = continue at the tail with ebx = 1.
		auto doPropCase = [&](const bool fromScene) -> int
		{
			uint32_t word = PollWord_86A6A0(node, 0x5B6);
			node->_86BB80(0x5B6, &word);
			ebx = 0xB;
			if (StringIsEmpty_631940(word) &&
			    PollWord_86A6A0(node, 0x5B7) != ebx)
				return 1;

			Node* base = nullptr;
			if (fromScene)
			{
				Node* current = ScriptThread::CurrentScriptNode;
				base = current ? (Node*)current->GetScene() : nullptr;
			}
			else
			{
				base = node->m_Parent;
			}

			int findArgs[2] = {0, (int)word};
			if (base)
				base->FindNode_Impl(findArgs);
			const uint32_t found = (uint32_t)findArgs[0];
			node->CallPropertySetter(0x5B4, &found);

			if (thread && thread->HasCallStackRef())
				return 0;
			if (PollWord_86A6A0(node, 0x5B4) != 0)
				return 2;
			const uint32_t v7a = PollWord_86A6A0(node, 0x5B7);
			const uint32_t v7b = PollWord_86A6A0(node, 0x5B7);
			return (v7a == 0xB || v7b == 0xE) ? 2 : 1;
		};

		int code = -1;
		if (PollWord_86A6A0(node, 0x5B5) == 0)
		{
			Node* common = CommonScriptNode;
			uint32_t word = (common && common->m_Parameters)
				? common->m_Parameters[0x84 / sizeof(uint32_t)] : 0;
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 1)
		{
			zero = 0;
			node->CallPropertySetter(0x5B4, &zero);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 2)
		{
			Node* parent = node->m_Parent;
			uint32_t word = (uint32_t)(uintptr_t)(parent ? parent->m_Parent : nullptr);
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 4)
		{
			Node* parent = node->m_Parent;
			parent = parent ? parent->m_Parent : nullptr;
			uint32_t word = (uint32_t)(uintptr_t)(parent ? parent->m_Parent : nullptr);
			node->CallPropertySetter(0x5B4, &word);
			tail = true;
		}
		else if (PollWord_86A6A0(node, 0x5B5) == 3)
			code = doPropCase(true);
		else if (PollWord_86A6A0(node, 0x5B5) == 5)
			code = doPropCase(false);
		else
			tail = true;

		if (code == 0)
			return;
		if (code == 1)
		{
			pair[0] = 0;
			return;
		}
		if (code == 2)
		{
			ebx = 1;
			tail = true;
		}
		if (!tail)
			return;

		//  0x631CF2: tail.
		int args[2] = {0, (int)"ActionList"};
		node->HasProperty(args);
		if (args[0] != 0)
		{
			uint32_t list = PollWord_86A6A0(node, 0x5B8);
			node->_86BB80(0x5B8, &list);
			uint32_t clearParams[2] = {list, 0};
			ListOp_Entity(3, clearParams);

			for (Node* child = node->m_FirstChild; child; child = child->m_NextSibling)
			{
				Node* cache = CacheScriptNode;
				const uint32_t cacheProp = (cache && cache->m_Parameters)
					? cache->m_Parameters[0xD4 / sizeof(uint32_t)] : 0;
				int propArgs[2] = {0, (int)cacheProp};
				child->HasPropertyId(propArgs);
				if (propArgs[0] == 0)
					continue;

				uint32_t value = 0;
				PollWord_869E80(child, ebx, value);
				if (value != 0)
				{
					PollWord_869E80(child, ebx, value);
					if (value != 2)
						continue;
				}

				uint32_t itemList = PollWord_86A6A0(node, 0x5B8);
				node->_86BB80(0x5B8, &itemList);
				uint32_t pushParams[2] = {(uint32_t)(uintptr_t)child, itemList};
				ListOp_Entity(9, pushParams);
			}

			Node* parent = node->m_Parent;
			int reactArgs[2] = {0, (int)"Reactivate"};
			if (parent)
				parent->HasProperty(reactArgs);
			if (reactArgs[0] != 0)
			{
				const uint32_t value = PollWord_86A6A0(parent, 0x5B9);
				node->CallPropertySetter(0x5B9, &value);
			}
		}

		pair[0] = ebx;
	}

	//  Purpose: objective-target resolve helper @0x7E8E80
	//  (cdecl (thread, &out); called by State_7E94B0/State_7E95C0):
	//  a mode (params+0x04) of 0x4F resolves immediately (*out = 1).
	//  Otherwise probes this node under CommonTriggerScriptNode
	//  through VmPair_631940 (stub above); a zero pair[0] writes
	//  *out = 0. When params+0x30 is zero, *out = 1. Otherwise
	//  polls property 0xB (@0x869E80) on the params+0x30 node,
	//  journals _86B4B0(0xB) on that node, and runs list(entity)
	//  op7 (index-of this node in the polled list,
	//  GlobalScriptsArray[65] @0xA3B8A8, vtable+0x44) on it: a
	//  found index (>= 0) writes *out = 1. When absent, polls
	//  0xB again (journal 0xB again) and op9-pushes this node
	//  onto the freshly polled list, then writes *out = 1.
	//  VmPair_631940 above is a full port, so pair[0] carries the
	//  resolved flag (0 = no target, the *out = 0 path;
	//  Enable_Disable Helper_7E3830 precedent). Null guards are
	//  port-side.
	static void Helper_7E8E80(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* parameters = node->m_Parameters;

		if (parameters[0x04 / sizeof(uint32_t)] == 0x4F)
		{
			*out = 1;
			return;
		}

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631940(thread, pair);
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}

		if (parameters[0x04 / sizeof(uint32_t)] == 0x4F)
		{
			*out = 1;
			return;
		}

		Node* node30 = ParamNode(node, 0x30);
		if (!node30)
		{
			*out = 1;
			return;
		}

		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		const uint32_t nodeWord = (uint32_t)(uintptr_t)node;

		uint32_t poll = 0;
		PollWord_869E80(node30, 0xB, poll);
		node30->_86B4B0(0xB);

		int index = -1;
		uint32_t valWord = nodeWord;
		uint32_t listWord = poll;
		if (listType && listWord)
		{
			int* pp[3] = {&index, (int*)&valWord, (int*)&listWord};
			listType->PerformOperation(7, pp);
		}
		if (index >= 0)
		{
			*out = 1;
			return;
		}

		uint32_t poll2 = 0;
		PollWord_869E80(node30, 0xB, poll2);
		node30->_86B4B0(0xB);

		uint32_t listWord2 = poll2;
		if (listType && listWord2)
		{
			int* pp[2] = {(int*)(uintptr_t)nodeWord, (int*)&listWord2};
			listType->PerformOperation(9, pp);
		}
		*out = 1;
	}

	//  Purpose: objective mode-fire helper @0x7E8F60 (cdecl
	//  (thread, 0) under this node; reached through the @0x48F360
	//  trampoline from State_7E9600/Helper_7E9330, which sets
	//  CurrentScriptNode to this node and calls it synchronously;
	//  master_control_load_ctrl trampoline precedent). Dispatches
	//  on params+0x0C, then on mode params+0x04. Fires
	//  TriggerGlobalScript (@0x86A340) on the params+0x30 node:
	//  with params+0x0C zero the float argument is params+0x14
	//  and the state returns right after firing (modes 0x48-0x4E
	//  -> ids 0x261/0x262/0x263/0x264 with the prefix words in
	//  the switch below, mode 0x76 -> 0x265 with null args);
	//  with params+0x0C set the float argument is 0.0f and,
	//  after the same fire (mode 0x76: id 0x265 null), the flow
	//  reaches the tail only when the thread has no saved
	//  callstack ref ([thread+0x3C] gate). Mode 0x4F (and any
	//  unlisted mode in the set-flag dispatch) goes straight to
	//  the tail. The tail fires TriggerGlobalScript 0x1C9 on
	//  the Cache params+0x264 node's params+0x24 node with args
	//  {params+0x10, params+0x14 float, Cache params+0x2F0 word,
	//  1, 1} (the native edi word is 1 on every tail path).
	//  Null guards on the targets are port-side.
	static void Helper_7E8F60(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* parameters = node->m_Parameters;

		auto floatWord = [&](int byteOffset) -> uint32_t
		{
			const float value = *(const float*)&parameters[byteOffset / sizeof(uint32_t)];
			return *(const uint32_t*)&value;
		};
		Node* target30 = ParamNode(node, 0x30);
		auto fire30 = [&](int scriptId, void* args)
		{
			if (target30)
				target30->TriggerGlobalScript(scriptId, args);
		};

		auto tail = [&]()
		{
			uint32_t buf[5];
			buf[0] = parameters[0x10 / sizeof(uint32_t)];
			buf[1] = floatWord(0x14);
			buf[2] = (CacheScriptNode && CacheScriptNode->m_Parameters)
				? CacheScriptNode->m_Parameters[0x2F0 / sizeof(uint32_t)] : 0;
			buf[3] = 1;
			buf[4] = 1;
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x24);
			if (target)
				target->TriggerGlobalScript(0x1C9, buf);
		};

		const uint32_t mode = parameters[0x04 / sizeof(uint32_t)];

		if (parameters[0x0C / sizeof(uint32_t)] == 0)
		{
			switch (mode)
			{
			case 0x48:
			{
				uint32_t buf[3] = {2, 1, floatWord(0x14)};
				fire30(0x261, buf);
				return;
			}
			case 0x49:
			{
				uint32_t buf[3] = {0, 1, floatWord(0x14)};
				fire30(0x261, buf);
				return;
			}
			case 0x4A:
			{
				uint32_t buf[3] = {1, 1, floatWord(0x14)};
				fire30(0x261, buf);
				return;
			}
			case 0x4B:
			{
				uint32_t buf[3] = {1, 1, floatWord(0x14)};
				fire30(0x262, buf);
				return;
			}
			case 0x4C:
			{
				uint32_t buf[3] = {0, 1, floatWord(0x14)};
				fire30(0x262, buf);
				return;
			}
			case 0x4D:
			{
				uint32_t buf[2] = {1, floatWord(0x14)};
				fire30(0x263, buf);
				return;
			}
			case 0x4E:
			{
				uint32_t buf[2] = {1, floatWord(0x14)};
				fire30(0x264, buf);
				return;
			}
			case 0x4F:
				tail();
				return;
			case 0x76:
				fire30(0x265, nullptr);
				return;
			default:
				return;
			}
		}

		//  params+0x0C set: the fired forms carry a 0.0f float
		//  word (both numeric slots zero except the mode word),
		//  and the tail runs only with no saved callstack ref.
		switch (mode)
		{
		case 0x48:
		{
			uint32_t buf[3] = {2, 0, 0};
			fire30(0x261, buf);
			break;
		}
		case 0x49:
		{
			uint32_t buf[3] = {0, 0, 0};
			fire30(0x261, buf);
			break;
		}
		case 0x4A:
		{
			uint32_t buf[3] = {1, 0, 0};
			fire30(0x261, buf);
			break;
		}
		case 0x4B:
		{
			uint32_t buf[3] = {0, 0, 0};
			fire30(0x262, buf);
			break;
		}
		case 0x4C:
		{
			uint32_t buf[3] = {0, 0, 0};
			fire30(0x262, buf);
			break;
		}
		case 0x4D:
		{
			uint32_t buf[2] = {0, 0};
			fire30(0x263, buf);
			break;
		}
		case 0x4E:
		{
			uint32_t buf[2] = {0, 0};
			fire30(0x264, buf);
			break;
		}
		case 0x76:
			fire30(0x265, nullptr);
			break;
		default:
			tail();
			return;
		}
		if (thread->HasCallStackRef())
			return;
		tail();
	}

	//  Purpose: objective fire helper @0x7E9330 (cdecl (thread, 0);
	//  called by State_7E9480): when the scene word at
	//  [scene+0x5C] (GetScene @0x88C570) is not 1, journals
	//  _86B4B0(9) on this node and sets params+0x28 = 1. When
	//  params+0x24 (float) is positive, sends -6 with buffer
	//  {node, 0x13, params+0x24 float} (@0x869E60) to the Cache
	//  params+0x254 node's params+0x50 node and returns.
	//  Otherwise runs Helper_7E8F60 (mode fire) through the
	//  @0x48F360 trampoline under this node (global-scripts
	//  dummy word [0xA3BB44] = GlobalScriptsArray[232], unused
	//  by the trampoline), then, with no saved callstack ref,
	//  polls property 0x5B9 (@0x86A6A0) on this node's parent;
	//  a nonzero poll journals _86B4B0(9) and zeroes
	//  params+0x28. Null guards are port-side (native
	//  dereferences unchecked).
	static void Helper_7E9330(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* parameters = node->m_Parameters;

		Entity* scene = node->GetScene();
		const int sceneField = scene ? *(const int*)((const char*)scene + 0x5C) : 0;
		if (sceneField != 1)
		{
			node->_86B4B0(9);
			parameters[0x28 / sizeof(uint32_t)] = 1;
		}

		const float value24 = *(const float*)&parameters[0x24 / sizeof(uint32_t)];
		if (value24 > 0.0f)
		{
			uint32_t buf[3] = {
				(uint32_t)(uintptr_t)node,
				0x13,
				*(const uint32_t*)&value24,
			};
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			SendScript(target, -6, buf);
			return;
		}

		ScriptThread::CurrentScriptNode = node;
		Helper_7E8F60(thread, 0);
		if (thread->HasCallStackRef())
			return;
		if (PollWord_86A6A0(node->m_Parent, 0x5B9) != 0)
		{
			node->_86B4B0(9);
			parameters[0x28 / sizeof(uint32_t)] = 0;
		}
	}

	//  Purpose: park thread handler @0x7E9400 (field_60; thread
	//  handler for all six methods): AdjustStackSize(1) on state
	//  0, states 1/2 gate pop(2) with a one-slot decrement on the
	//  pop paths, then the park epilogue (state 1, Sleeping set /
	//  SleepRealTime clear, GetSceneTime, deadline -1); default
	//  decrements and pops (objdump shape identical to Combo
	//  Handler_7DF670).
	static void Handler_7E9400(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			break;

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

	//  Purpose: paired state for method 0x1FB (@0x7E9480,
	//  objdump): when params+0x28 is zero and params+0x2C is
	//  set, runs Helper_7E9330 (objective fire). Ends with a
	//  tail DecreaseStateMessageCount (@0x48CD50).
	static void State_7E9480(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x28 / sizeof(uint32_t)] == 0 &&
			    parameters[0x2C / sizeof(uint32_t)] != 0)
				Helper_7E9330(thread, 0);
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x7E94B0,
	//  objdump): resolves this node's objective through
	//  Helper_7E8E80; a nonzero result ends the state at the
	//  DecreaseStateMessageCount tail. Otherwise zeroes thread
	//  local slot 0 (Cache params+0x254 node's params+0x90
	//  word nonzero, or this node not disabled via IsDisabled
	//  @0x88C8D0), journals _86B4B0(0xA) and clears params+0x2C.
	//  Null guards are port-side.
	static void State_7E94B0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		int resolved = 0;
		Helper_7E8E80(thread, &resolved);
		if (resolved != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* cache254 = ParamNode(CacheScriptNode, 0x254);
		const uint32_t gate90 = (cache254 && cache254->m_Parameters)
			? cache254->m_Parameters[0x90 / sizeof(uint32_t)]
			: 0;
		bool zeroSlot = true;
		if (gate90 == 0)
		{
			bool disabled = false;
			node->IsDisabled(&disabled);
			zeroSlot = !disabled;
		}
		if (zeroSlot)
			thread->CurrentLocalSlot(0) = 0;

		node->_86B4B0(0xA);
		parameters[0x2C / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7E9550,
	//  objdump): runs the params+0x30 node through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journals
	//  _86B4B0(0xB) on this node before the store-back, and
	//  bails to the DecreaseStateMessageCount tail on a saved
	//  callstack ref; a zero result also journals _86B4B0(0xA)
	//  and clears params+0x2C. Null guards are port-side.
	static void State_7E9550(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		ScriptThread::CurrentScriptNode = CommonScriptNode;
		uint32_t pair[2] = {0, parameters[0x30 / sizeof(uint32_t)]};
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(0xB);
		parameters[0x30 / sizeof(uint32_t)] = pair[0];
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (pair[0] == 0)
		{
			node->_86B4B0(0xA);
			parameters[0x2C / sizeof(uint32_t)] = 0;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E95C0,
	//  objdump): when params+0x2C is still zero, resolves this
	//  node's objective through Helper_7E8E80, journals
	//  _86B4B0(0xA) and stores the result into params+0x2C.
	//  Ends with a tail DecreaseStateMessageCount (@0x48CD50).
	//  Null guards are port-side.
	static void State_7E95C0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x2C / sizeof(uint32_t)] == 0)
			{
				int resolved = 0;
				Helper_7E8E80(thread, &resolved);
				node->_86B4B0(0xA);
				parameters[0x2C / sizeof(uint32_t)] = (uint32_t)resolved;
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E9600,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node;
	//  when args[0] == 0x13 and not disabled, runs
	//  Helper_7E8F60 (mode fire) through the @0x48F360
	//  trampoline under this node (global-scripts dummy word
	//  GlobalScriptsArray[232], unused by the trampoline);
	//  then, with no saved callstack ref, polls property
	//  0x5B9 (@0x86A6A0) on this node's parent and, when
	//  nonzero, journals _86B4B0(9) and zeroes params+0x28
	//  (the tail shared with the @0x7E92E0 wrapper). Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7E9600(ScriptThread* thread, void* args)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		const int* data = (const int*)args;
		if (node && node->m_Parameters && data && data[0] == 0x13 && !disabled)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_7E8F60(thread, 0);
			if (!thread->HasCallStackRef() &&
			    PollWord_86A6A0(node->m_Parent, 0x5B9) != 0)
			{
				node->_86B4B0(9);
				node->m_Parameters[0x28 / sizeof(uint32_t)] = 0;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x7E9690,
	//  objdump): when params+0x30 is set, fires
	//  TriggerGlobalScript 0x13E (@0x86A340, null args) on the
	//  params+0x30 node. Ends with a tail
	//  DecreaseStateMessageCount (@0x48CD50). Null guards are
	//  port-side.
	static void State_7E9690(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			if (node->m_Parameters[0x30 / sizeof(uint32_t)] != 0)
			{
				Node* target = ParamNode(node, 0x30);
				if (target)
					target->TriggerGlobalScript(0x13E, nullptr);
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Objective", "Node", false, false);

		//  *(inst+0x60) = @0x7E9400 (objdump @0x7E970B).
		inst->SetField60(&Handler_7E9400);

		//  Member registrations in Create @0x7E96C0 (objdump,
		//  verified against the binary; 13 members).
		inst->AddMember(0x5b7, (char*)"0", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x8c7, (char*)"false", 0);
		inst->AddMember(0x8c8, nullptr, 0);
		inst->AddMember(0x882, (char*)"3.000000", 0);
		inst->AddMember(0x5b5, (char*)"3", 0);
		inst->AddMember(0x5b6, (char*)"", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x883, (char*)"0", 0);

		//  Method registrations in Create @0x7E96C0 (objdump):
		//  0x13A (@7E9400/@7E94B0), 0x13C (@7E9400/@7E9550),
		//  0x144 (@7E9400/@7E9690), 0x1A0 (@7E9400/@7E9600),
		//  0x1D7 (@7E9400/@7E95C0), 0x1FB (@7E9400/@7E9480).
		//  All 6 method registrations are ported here.
		inst->AddMethod(0x13a, &Handler_7E9400, &State_7E94B0);
		inst->AddMethod(0x13c, &Handler_7E9400, &State_7E9550);
		inst->AddMethod(0x144, &Handler_7E9400, &State_7E9690);
		inst->AddMethod(0x1a0, &Handler_7E9400, &State_7E9600);
		inst->AddMethod(0x1d7, &Handler_7E9400, &State_7E95C0);
		inst->AddMethod(0x1fb, &Handler_7E9400, &State_7E9480);

		//  Local registration in Create (objdump @0x7E9873):
		//  (@7E9400, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7E9400, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Objective::Create();
