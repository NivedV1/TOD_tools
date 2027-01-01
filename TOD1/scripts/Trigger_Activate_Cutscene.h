class Trigger_Activate_Cutscene : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (bird_root SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one entity property word (@0x86A6A0
	//  GetScriptEntityPropertyValue) and return it (zeroed first;
	//  camera_system PollPropNode precedent).
	static uint32_t PollWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: raw list(entity) reads for the params+0x50 result
	//  list in Handler_7E1690's sweep (Trigger_Activate_Area_Damage
	//  EntityList precedent): count = [storage+8] / elemSizeDwords
	//  (GlobalScriptsArray[65] type +0x24), buffer =
	//  [[storage+4]+4]. Null/empty storage reads as count 0.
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

	//  Purpose: poll one entity property into a three-word vector
	//  (@0x869E80, Script->PollPropertyWord_869E80(node, id, out));
	//  out zeroed first (Trigger_Activate_Color PollVec3_869E80
	//  precedent).
	static void PollVec3_869E80(Node* node, uint32_t propertyIndex, uint32_t out[3])
	{
		out[0] = out[1] = out[2] = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)out);
	}

	//  Purpose: poll one entity property word (@0x869E80
	//  GetEntityPropertyValue) into out (Trigger_Activate_Prop
	//  PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: model the native tSTRING PerformOperation(1) used
	//  by @0x631940: true when the string word is empty (compared
	//  with the empty-string constant @0x9B3356; the repo StringType
	//  has no PerformOperation override, Trigger_Activate_Prop
	//  StringIsEmpty_631940 precedent). A null word counts as empty
	//  (port-side guard). The 0x631940 name gate also requires
	//  property 0x5B7 == 0xB for an empty name.
	static bool StringIsEmpty_631940(const uint32_t word)
	{
		const char* text = (const char*)(uintptr_t)word;
		return !text || text[0] == '\0';
	}

	//  Purpose: run one operation of GlobalScriptsArray[65]
	//  (list(entity), @0xA3B8A8) through the DataType virtual so the
	//  port's ListType implementation owns the params layout
	//  (Trigger_Activate_Prop ListOp_Entity precedent).
	static void ListOp_Entity(const int operationId, uint32_t* params)
	{
		if (GlobalScriptsArray[65])
			((DataType*)GlobalScriptsArray[65])->PerformOperation(operationId, params);
	}

	//  Purpose: cutscene pair resolve @0x631940 (cdecl (thread,
	//  pair); pair[1] = node; called by Helper_7E1210 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA (the old dump only had a SecuROM slot jump), so this
	//  is a full port (Trigger_Activate_Prop VmPair_631940
	//  precedent):
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5, re-polled before every
	//     comparison as native: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the
	//     name resolve below; any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string; an
	//     empty name also needs 0x5B7 == 0xB. Then finds that name
	//     below the base node (the parent for case 5, the
	//     CurrentScriptNode's scene for case 3), stores the result
	//     into 0x5B4 and gates on a saved callstack ref. 0x5B4
	//     nonzero, or 0x5B7 in {0xB, 0xE}, continues to the tail;
	//     otherwise pair[0] = 0;
	//   - tail: when the node has "ActionList" (@0x9C04D4), clears
	//     the 0x5B8 list (ListType op 3), walks the children that
	//     have the Cache params+0xD4 property and pushes those whose
	//     property word (index ebx) is 0 or 2 into the 0x5B8 list
	//     (ListType op 9); then, when the parent has "Reactivate"
	//     (@0x9C04C8), copies the parent's 0x5B9 word into the
	//     node's 0x5B9.
	//  pair[0] is written as ebx or 0 and left untouched on the
	//  callstack-ref returns. ebx is 1 on every reachable write
	//  (@0x631CED restores it), the 0xB flag only distinguishing
	//  the case-3/5 name gate. Null guards are port-side.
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

	//  Purpose: cutscene pair probe @0x631F90 (cdecl (thread, pair);
	//  pair[0] = node; called by Local_7E2110 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA: sets 0x5BE = 1 on the node (@0x86A6C0), then, when its
	//  0x5B5 word is 1, copies the parent's (node+0x40) 0x5BF word
	//  into 0x5B4. The native stores the 0x5B5 poll into pair[0]; the
	//  pair output is dead at the call site, so the precedents model
	//  it as not written (Trigger_Activate_Prop/Radar/Lever
	//  VmPair_631F90). Null guards are port-side (native dereferences
	//  the parent unchecked; a missing parent leaves the copied
	//  value 0).
	static void VmPair_631F90(ScriptThread*, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[0];
		if (!node)
			return;

		uint32_t one = 1;
		node->CallPropertySetter(0x5BE, &one);
		if (PollWord_86A6A0(node, 0x5B5) != 1)
			return;

		uint32_t word = 0;
		Node* parent = node->m_Parent;
		if (parent)
			word = PollWord_86A6A0(parent, 0x5BF);
		node->CallPropertySetter(0x5B4, &word);
	}

	//  Purpose: plaintext pair helper @0x632060 (cdecl (thread,
	//  pair); pair[1] = node): always writes pair[0] = 1 at the
	//  common exit. When the node's first child exists, it pools a
	//  copy of the child's name (@0x488290), gates on its length
	//  (> 10, the tSTRING op8/op7 result slot), takes the first 11
	//  chars (tSTRING op10 substr {out, 0, 11, copy}) and compares
	//  them against "actionsound" (@0x9C04E8, tSTRING op1): equal
	//  fires CallPropertySetter(0x5BA, &firstChild) on the node
	//  (@0x86A6C0). The owned copy is released (@0x4778D0, modelled
	//  with delete[] per the ReleaseStringWord precedent). The
	//  repo StringType has no PerformOperation override, so the
	//  ops are modelled directly (DoorRoot StringEqual precedent).
	//  Null guards are port-side (native dereferences unchecked).
	static void Helper_632060(ScriptThread*, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[1];
		Node* firstChild = node ? node->m_FirstChild : nullptr;
		if (firstChild)
		{
			const char* name = firstChild->GetName();
			if (name && std::strlen(name) > 10 &&
			    std::strncmp(name, "actionsound", 11) == 0)
			{
				uint32_t word = (uint32_t)(uintptr_t)firstChild;
				node->CallPropertySetter(0x5BA, &word);
			}
		}
		pair[0] = 1;
	}

	//  Purpose: resolve this node's cutscene-movie node and report
	//  success in *out (script-local helper @0x7E1210, cdecl
	//  (thread, &out); called by State_7E1470/State_7E1610).
	//  Validates the node under CommonTriggerScriptNode via the pair
	//  helper (VmPair_631940 full port; its pair output is dead
	//  here), gates on thread+0x3C, finds "GameplayEssentials" on
	//  the scene
	//  (GetScene @0x88C570 + FindNode_Impl @0x88EB60), journals
	//  _86B4B0(3), formats "<params+0x14>_movie" (the @0x485E20
	//  formatter is a VM thunk; snprintf is the derived
	//  replacement, Introcutscene_ctrl precedent), finds that node
	//  under GameplayEssentials, and when found journals
	//  _86B4B0(0xD) into params+0x3C. A zero params+0x3C writes
	//  *out = 0 and returns. Otherwise journals _86B4B0(8); when
	//  params+0x28 (tSTRING op2 != "" test, modelled directly)
	//  is non-empty, finds the params+0x28 node on the scene,
	//  journals _86B4B0(0x17) into params+0x64 and gates. Then the
	//  plaintext pair helper Helper_632060 runs under
	//  CommonTriggerScriptNode: a zero pair[0] writes *out = 0;
	//  otherwise, unless params+0x20 == -1, sends -4 {node} to the
	//  Cache params+0x25C node (@0x869E60) and gates. Success
	//  writes *out = 1. Null guards are port-side.
	static void Helper_7E1210(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* parameters = node->m_Parameters;

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631940(thread, pair);
		if (thread->HasCallStackRef())
			return;

		int findArgs[2] = {0, (int)"GameplayEssentials"};
		if (Entity* scene = node->GetScene())
			((Node*)scene)->FindNode_Impl(findArgs);

		node->_86B4B0(3);

		char movieName[128] = {};
		std::snprintf(movieName, sizeof(movieName), "%s_movie",
		              (const char*)(uintptr_t)parameters[0x14 / sizeof(uint32_t)]);

		int movieArgs[2] = {0, (int)movieName};
		Node* essentials = (Node*)(uintptr_t)(uint32_t)findArgs[0];
		if (essentials)
			essentials->FindNode_Impl(movieArgs);
		Node* movieNode = (Node*)(uintptr_t)(uint32_t)movieArgs[0];

		if (thread->HasCallStackRef())
			return;

		if (movieNode)
		{
			node->_86B4B0(0xD);
			parameters[0x3C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)movieNode;
		}

		if (parameters[0x3C / sizeof(uint32_t)] == 0)
		{
			*out = 0;
			return;
		}

		node->_86B4B0(8);
		const char* subName = (const char*)(uintptr_t)parameters[0x28 / sizeof(uint32_t)];
		if (subName && subName[0] != '\0')
		{
			int subArgs[2] = {0, (int)subName};
			if (Entity* scene2 = node->GetScene())
				((Node*)scene2)->FindNode_Impl(subArgs);
			node->_86B4B0(0x17);
			parameters[0x64 / sizeof(uint32_t)] = (uint32_t)subArgs[0];
			if (thread->HasCallStackRef())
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

		if ((int)parameters[0x20 / sizeof(uint32_t)] != -1)
		{
			Node* cache25C = ParamNode(CacheScriptNode, 0x25C);
			uint32_t arg = (uint32_t)(uintptr_t)node;
			SendScript(cache25C, -4, &arg);
			if (thread->HasCallStackRef())
				return;
		}

		*out = 1;
	}

	//  Purpose: park thread handler @0x7E13E0 (field_60; thread
	//  handler for methods 0x13B/0x13C/0x1A0/0x1D7/0x1E7/0x1FB):
	//  AdjustStackSize(1) on state 0, states 1/2 gate pop(2) with a
	//  one-slot decrement on the pop paths, park epilogue (state 1,
	//  Sleeping set / SleepRealTime clear, GetSceneTime, deadline
	//  -1); default decrements and pops.
	static void Handler_7E13E0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x7E1460, objdump):
	//  the native body is a bare tail-jump to
	//  DecreaseStateMessageCount (@0x48CD50); no other work.
	static void State_7E1460(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7E1470, objdump):
	//  activation entry. Journals _86B4B0(0xD) on this node, zeroes
	//  params+0x3C, runs Helper_7E1210 (movie resolution) under
	//  this node; a nonzero helper result bails straight to the
	//  DecreaseStateMessageCount tail. Otherwise, when the Cache
	//  params+0x254 node's params+0x90 word is nonzero, or this
	//  node is not disabled (IsDisabled @0x88C8D0), zeroes thread
	//  local slot 0; then journals _86B4B0(0x11) and zeroes
	//  params+0x4C. Null guards on the cache chain are port-side.
	static void State_7E1470(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(0xD);
		parameters[0x3C / sizeof(uint32_t)] = 0;

		int resolved = 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_7E1210(thread, &resolved);
		if (resolved != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* cache254 = ParamNode(CacheScriptNode, 0x254);
		const uint32_t gate90 = cache254 && cache254->m_Parameters
			? cache254->m_Parameters[0x90 / sizeof(uint32_t)] : 0;
		if (gate90 != 0)
		{
			thread->CurrentLocalSlot(0) = 0;
		}
		else
		{
			bool disabled = false;
			node->IsDisabled(&disabled);
			if (!disabled)
				thread->CurrentLocalSlot(0) = 0;
		}

		node->_86B4B0(0x11);
		parameters[0x4C / sizeof(uint32_t)] = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7E1530, objdump):
	//  drops tagged-for-unload nodes from params+0x3C/+0x40/+0x44
	//  through ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(0xD/0xE/0xF) on this node after each step and storing
	//  pair[0] back; a zeroed params+0x3C also zeroes params+0x4C
	//  (journal _86B4B0(0x11)); thread+0x3C gates bail to the tail
	//  DecreaseStateMessageCount (@0x48CD50).
	static void State_7E1530(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		auto clearStep = [&](int byteOffset, int journalAfter) -> uint32_t
		{
			uint32_t pair[2] = {0, parameters[byteOffset / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(journalAfter);
			parameters[byteOffset / sizeof(uint32_t)] = pair[0];
			return pair[0];
		};

		const uint32_t cleared3C = clearStep(0x3C, 0xD);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (cleared3C == 0)
		{
			node->_86B4B0(0x11);
			parameters[0x4C / sizeof(uint32_t)] = 0;
		}

		clearStep(0x40, 0xE);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		clearStep(0x44, 0xF);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E1610, objdump):
	//  when params+0x4C is still zero, runs Helper_7E1210 (movie
	//  resolution), journals _86B4B0(0x11) on this node and stores
	//  the helper result into params+0x4C; always ends with the
	//  DecreaseStateMessageCount tail (@0x48CD50).
	static void State_7E1610(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		if (parameters[0x4C / sizeof(uint32_t)] == 0)
		{
			int resolved = 0;
			Helper_7E1210(thread, &resolved);
			node->_86B4B0(0x11);
			parameters[0x4C / sizeof(uint32_t)] = (uint32_t)resolved;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E1650, objdump):
	//  when args[0] == 0x13 and this node is not disabled
	//  (IsDisabled @0x88C8D0), wakes the thread (Sleeping cleared,
	//  frame-wait deadline -1, thread+0x30/0x34 words); ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7E1650(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && args && *(const int*)args == 0x13)
		{
			bool disabled = false;
			node->IsDisabled(&disabled);
			if (!disabled && thread)
				thread->ClearSleepingAndFrameWait();
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: cutscene playback thread handler @0x7E1690 (thread
	//  handler for method 0x285; locals slot0 tNUMBER timer,
	//  slot1 tEntity movie node, slot2 tINTEGER sweep index):
	//  31-state linear fallthrough machine (jump table @0x7E203C)
	//  over the Cache params+0x254/0x258/0x25C/0x264/0x314 node
	//  chain. State 0 (AdjustStackSize(3)) journals
	//  _86B4B0(0x26) on the Cache254 node, sets its params+0xAC = 1,
	//  journals _86B4B0(0x2E) on its params+0x30 node and sets that
	//  node's params+0xC8 from this node's params+0x6C, journals
	//  (0x18) into params+0x68 = 1, fires TriggerGlobalScript 0x1EE
	//  (@0x86A340) on the Cache264 params+0x20 node, gates pop(1),
	//  fires 0x1EE again on its params+0x24 node, gates pop(2),
	//  sends -5 (null args, @0x869E60) to the Cache264 node, gates
	//  pop(3) and parks at state 4 in the frame-wait epilogue
	//  (SceneTimeSynced ? TotalFrames+1 : NewFrameNumber+1 into
	//  thread+0x30). States 4/5 gate pop(5); a zero Cache254
	//  params+0xA8 installs the (@0x48CDF0, field_4=-1) self-pair
	//  (this handler -> null) and gates pop(6). The params+0x3C
	//  "%s_player" resolution chunk (states 6-9): when params+0x3C
	//  is nonzero, journals _86B4B0(3), formats "<params+0x14>_player"
	//  (the @0x485E20 formatter is a VM thunk; snprintf is the
	//  derived replacement), finds it under the params+0x3C node into
	//  local slot 1 and gates pop(7); a zero slot1 journals 0x16 and
	//  sets params+0x60 = 1. Otherwise sends -16 {0.5f} to the
	//  Cache254 node, gates pop(8), sets property 0x28 = 1.0f on the
	//  Cache314 node and sends it -4 {0.3f}, gates pop(9) and loads
	//  slot0 = 0.3f at state 10. The state 16/17 reset chunk gates
	//  pop(17), journals 0x26 on Cache254 and zeroes its params+0xAC,
	//  polls property 3 of slot1 into a vec3 (@0x869E80), journals
	//  0x18, stores vec[0] into params+0x68 and fires
	//  TriggerGlobalScript 0x282 {this node} on slot1; state 18 gates
	//  pop(18), clears slot1, journals 0x16 and zeroes params+0x60
	//  before the tail.
	//  States 10/11 count slot0 down by Scene::RealTimePassed;
	//  still positive re-parks at state 10, otherwise fires
	//  CallPropertySetter(0x28, &1.0f) on the Cache314 node and
	//  parks at state 12. States 12/13 and 14/15 gate pop(13)/
	//  pop(15) into frame-wait parks at 14/16. The tail (states
	//  19-21) waits on params+0x60, sends -20 {params+0x64} to the
	//  Common params+0x84 node's params+0x48 node, then polls
	//  properties 0x5BF/0x7FD on this node's parent (@0x86A6A0)
	//  into params+0x58/+0x5C (journals 0x14/0x15) and zeroes
	//  slot2. The sweep (state 22) walks the params+0x50
	//  list(entity), firing TriggerGlobalScript 0x1FB (null args)
	//  on each element. The exit tail (states 23-27) sends
	//  -7/-10/-5 to the Cache258/25C/264/314 nodes by
	//  params+0x18/+0x1C/+0x20/+0x68 and parks at state 28;
	//  states 28/29 gate pop(29) and fire
	//  TriggerScript(0x47, 0x4C, null) (@0x86A2B0) on the scene,
	//  then gate pop(30) into the pop exit (stack size -3 + pop).
	//  Null guards on the cache chains are port-side.
	static void Handler_7E1690(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		auto popExit = [&]()
		{
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		//  Returns true when the handler must return now (yielded
		//  or popped); native gates pop(N): -1 pops, 1 returns.
		auto doGate = [&](int gateState) -> bool
		{
			if (!thread->HasCallStackRef())
				return false;
			const int result = thread->PopFromStackAndSetCurrent(gateState);
			if (result == -1)
			{
				popExit();
				return true;
			}
			return result == 1;
		};
		//  Exit-style gate (states 24/25): only a yield (1) returns;
		//  every other outcome, including no callstack ref, pops.
		auto doGateExit = [&](int gateState) -> bool
		{
			if (!thread->HasCallStackRef())
			{
				popExit();
				return true;
			}
			const int result = thread->PopFromStackAndSetCurrent(gateState);
			if (result == 1)
				return true;
			popExit();
			return true;
		};
		auto frameWait = [&](int nextState)
		{
			thread->GetCurrentStackElement()->m_Current = (unsigned int)nextState;
			thread->SetFrameWait(thread->IsSceneTimeSynced()
				? Scene::TotalFrames + 1
				: Scene::NewFrameNumber + 1);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};

		Node* cache254 = ParamNode(CacheScriptNode, 0x254);
		Node* cache264 = ParamNode(CacheScriptNode, 0x264);

		switch (state)
		{
		case 0: goto Body0;
		case 1: goto Gate1;
		case 2: goto Gate2;
		case 3: goto Gate3;
		case 4:
		case 5: goto Gate5;
		case 6: goto Gate6;
		case 7: goto Gate7;
		case 8: goto Gate8;
		case 9: goto Gate9;
		case 10:
		case 11: goto Gate11;
		case 12:
		case 13: goto Gate13;
		case 14:
		case 15: goto Gate15;
		case 16:
		case 17: goto Gate17;
		case 18: goto Gate18;
		case 19:
		case 20: goto Gate20;
		case 21: goto Gate21;
		case 22: goto SweepGate;
		case 23: goto TailResume23;
		case 24: doGateExit(24); return;
		case 25: doGateExit(25); return;
		case 26: goto TailResume26;
		case 27: goto Gate27;
		case 28:
		case 29: goto Gate29;
		case 30: goto Gate30;
		default: popExit(); return;
		}

	Body0:
		thread->AdjustStackSize(3);
		if (cache254)
			cache254->_86B4B0(0x26);
		if (cache254 && cache254->m_Parameters)
			cache254->m_Parameters[0xAC / sizeof(uint32_t)] = 1;
		{
			Node* cache254P30 = ParamNode(cache254, 0x30);
			if (cache254P30)
				cache254P30->_86B4B0(0x2E);
			if (cache254P30 && cache254P30->m_Parameters)
				cache254P30->m_Parameters[0xC8 / sizeof(uint32_t)] =
					parameters[0x6C / sizeof(uint32_t)] != 0 ? 0 : 1;
		}
		node->_86B4B0(0x18);
		parameters[0x68 / sizeof(uint32_t)] = 1;
		if (Node* target = ParamNode(cache264, 0x20))
			target->TriggerGlobalScript(0x1EE, nullptr);

	Gate1:
		if (doGate(1))
			return;
		if (Node* target = ParamNode(cache264, 0x24))
			target->TriggerGlobalScript(0x1EE, nullptr);

	Gate2:
		if (doGate(2))
			return;
		SendScript(cache264, -5, nullptr);

	Gate3:
		if (doGate(3))
			return;
		frameWait(4);
		return;

	Gate5:
		if (doGate(5))
			return;
		if (cache254 && cache254->m_Parameters &&
		    cache254->m_Parameters[0xA8 / sizeof(uint32_t)] == 0)
		{
			thread->StoreMethodInformation(&Handler_7E1690, -1, nullptr,
			                               node, nullptr);
	Gate6:
			if (doGate(6))
				return;
		}
	MiddleFind:
		if (parameters[0x3C / sizeof(uint32_t)] == 0)
		{
			node->_86B4B0(0x16);
			parameters[0x60 / sizeof(uint32_t)] = 1;
			goto Tail19;
		}
		{
			node->_86B4B0(3);
			char playerName[128] = {};
			std::snprintf(playerName, sizeof(playerName), "%s_player",
			              (const char*)(uintptr_t)parameters[0x14 / sizeof(uint32_t)]);
			int findArgs[2] = {0, (int)playerName};
			Node* base = (Node*)(uintptr_t)parameters[0x3C / sizeof(uint32_t)];
			if (base)
				base->FindNode_Impl(findArgs);
			thread->CurrentLocalSlot(1) = (uint32_t)findArgs[0];
		}

	Gate7:
		if (doGate(7))
			return;
		if (thread->CurrentLocalSlot(1) == 0)
		{
			node->_86B4B0(0x16);
			parameters[0x60 / sizeof(uint32_t)] = 1;
			goto Tail19;
		}
		{
			float half = 0.5f;
			uint32_t arg = *(uint32_t*)&half;
			SendScript(ParamNode(CacheScriptNode, 0x254), -16, &arg);
		}

	Gate8:
		if (doGate(8))
			return;
		{
			Node* cache314 = ParamNode(CacheScriptNode, 0x314);
			float one = 1.0f;
			if (cache314)
				cache314->CallPropertySetter(0x28, &one);
			float point3 = 0.3f;
			uint32_t arg = *(uint32_t*)&point3;
			SendScript(cache314, -4, &arg);
		}

	Gate9:
		if (doGate(9))
			return;
		slotF(0) = 0.3f;
		frameWait(10);
		return;

	Gate11:
		if (doGate(11))
			return;
		slotF(0) -= Scene::RealTimePassed;
		if (slotF(0) > 0.0f)
		{
			frameWait(10);
			return;
		}
		if (Node* cache314 = ParamNode(CacheScriptNode, 0x314))
		{
			float one = 1.0f;
			cache314->CallPropertySetter(0x28, &one);
		}
		frameWait(12);
		return;

	Gate13:
		if (doGate(13))
			return;
		frameWait(14);
		return;

	Gate15:
		if (doGate(15))
			return;
		frameWait(16);
		return;

	Gate17:
		if (doGate(17))
			return;
		if (cache254)
			cache254->_86B4B0(0x26);
		if (cache254 && cache254->m_Parameters)
			cache254->m_Parameters[0xAC / sizeof(uint32_t)] = 0;
		{
			Node* movieNode = (Node*)(uintptr_t)thread->CurrentLocalSlot(1);
			uint32_t prop[3];
			PollVec3_869E80(movieNode, 3, prop);
			node->_86B4B0(0x18);
			parameters[0x68 / sizeof(uint32_t)] = prop[0];
			if (movieNode)
			{
				uint32_t arg = (uint32_t)(uintptr_t)node;
				movieNode->TriggerGlobalScript(0x282, &arg);
			}
		}

	Gate18:
		if (doGate(18))
			return;
		thread->CurrentLocalSlot(1) = 0;
		node->_86B4B0(0x16);
		parameters[0x60 / sizeof(uint32_t)] = 0;
		goto Tail19;

	Gate20:
		if (doGate(20))
			return;

	Tail19:
		if (parameters[0x60 / sizeof(uint32_t)] == 0)
		{
			frameWait(19);
			return;
		}
		if (parameters[0x64 / sizeof(uint32_t)] != 0)
		{
			Node* common84 = ParamNode(CommonScriptNode, 0x84);
			Node* target = ParamNode(common84, 0x48);
			uint32_t arg = parameters[0x64 / sizeof(uint32_t)];
			SendScript(target, -20, &arg);
			goto Gate21;
		}
		goto Polls;

	Gate21:
		if (doGate(21))
			return;

	Polls:
	{
		const uint32_t poll5BF = PollWord_86A6A0(node->m_Parent, 0x5BF);
		node->_86B4B0(0x14);
		parameters[0x58 / sizeof(uint32_t)] = poll5BF;
		const uint32_t poll7FD = PollWord_86A6A0(node->m_Parent, 0x7FD);
		node->_86B4B0(0x15);
		parameters[0x5C / sizeof(uint32_t)] = poll7FD;
	}
		thread->CurrentLocalSlot(2) = 0;
		goto SweepCheck;

	SweepGate:
		if (doGate(22))
			return;
		++thread->CurrentLocalSlot(2);

	SweepCheck:
		node->_86B4B0(0x18);
		if (thread->CurrentLocalSlot(2) >
		    EntityListCount(parameters[0x50 / sizeof(uint32_t)]) - 1)
			goto SweepEnd;
		node->_86B4B0(0x18);
		{
			Node* element = (Node*)(uintptr_t)EntityListElemWord(
				parameters[0x50 / sizeof(uint32_t)], thread->CurrentLocalSlot(2));
			if (element)
				element->TriggerGlobalScript(0x1FB, nullptr);
			//  Native recomputes the flat local base here (the
			//  TriggerGlobalScript may have rewritten the stack).
			goto SweepGate;
		}

	SweepEnd:
		if ((int)parameters[0x18 / sizeof(uint32_t)] == 1)
		{
			if ((int)parameters[0x2C / sizeof(uint32_t)] == 1)
			{
				uint32_t arg = 1;
				SendScript(ParamNode(CacheScriptNode, 0x258), -7, &arg);
				if (doGate(23))
					return;
			}
			{
				uint32_t arg = parameters[0x1C / sizeof(uint32_t)];
				SendScript(ParamNode(CacheScriptNode, 0x25C), -10, &arg);
			}
			doGateExit(24);
			return;
		}
		if ((int)parameters[0x20 / sizeof(uint32_t)] != -1)
		{
			uint32_t arg = parameters[0x20 / sizeof(uint32_t)];
			SendScript(ParamNode(CacheScriptNode, 0x25C), -5, &arg);
			doGateExit(25);
			return;
		}
		{
			int argWord = 1;
			if (parameters[0x68 / sizeof(uint32_t)] != 0)
			{
				float point3 = 0.3f;
				uint32_t arg = *(uint32_t*)&point3;
				Node* ignored = ParamNode(cache254, 0x60);
				(void)ignored;
				SendScript(ParamNode(CacheScriptNode, 0x314), -5, &arg);
				if (doGate(26))
					return;
			}
			SendScript(cache264, -7, &argWord);
		}
	Gate27:
		if (doGate(27))
			return;
		frameWait(28);
		return;

	TailResume23:
		if (doGate(23))
			return;
		{
			uint32_t arg = parameters[0x1C / sizeof(uint32_t)];
			SendScript(ParamNode(CacheScriptNode, 0x25C), -10, &arg);
		}
		doGateExit(24);
		return;

	TailResume26:
		if (doGate(26))
			return;
		{
			int argWord = 1;
			SendScript(cache264, -7, &argWord);
		}
		goto Gate27;

	Gate29:
		if (doGate(29))
			return;
		if (Entity* scene = node->GetScene())
			((Node*)scene)->TriggerScript(0x47, 0x4C, nullptr);

	Gate30:
		if (doGate(30))
			return;
		popExit();
	}

	//  Purpose: paired state for method 0x285 (@0x7E20C0, objdump):
	//  journals _86B4B0(0x16) on this node, sets params+0x60 = 1,
	//  journals _86B4B0(0x2E) on the Cache params+0x254 node's
	//  params+0x30 node and sets its params+0xC8 = 1; ends with the
	//  DecreaseStateMessageCount tail (@0x48CD50).
	static void State_7E20C0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0x16);
		node->m_Parameters[0x60 / sizeof(uint32_t)] = 1;

		Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x30);
		if (target)
		{
			target->_86B4B0(0x2E);
			if (target->m_Parameters)
				target->m_Parameters[0xC8 / sizeof(uint32_t)] = 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: cutscene-activation local @0x7E2110 (null local;
	//  transition target installed by State_7E22B0): state 0 runs
	//  the pair helper under CommonTriggerScriptNode on a {node, 0}
	//  pair (VmPair_631F90 reads pair[0]; its pair output is dead
	//  here) and gates pop(1); while params+0x34 (float) > 0 it sends
	//  -6 {node, 0x13, params+0x34} (@0x869E60) to the Cache254
	//  params+0x50 node and gates pop(2), then parks at state 3 with
	//  SetSleepTime(-1.0f, false) (@0x48F2E0). States 3/4 gate
	//  pop(4) into state 5 + PushToCallStack (@0x48E700) of
	//  Handler_7E1690 with this node and dummy
	//  GlobalScriptsArray[362] (native [0xA3BD4C]). States 5/6 gate
	//  pop(6); a nonzero property 0x5B9 poll (@0x86A6A0) on this
	//  node's parent journals _86B4B0(0x10) and zeroes
	//  params+0x48 before popping; other states pop.
	static void Local_7E2110(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;

		auto doGate = [&](int gateState, bool& popped) -> bool
		{
			popped = false;
			if (!thread->HasCallStackRef())
				return false;
			const int result = thread->PopFromStackAndSetCurrent(gateState);
			if (result == -1)
			{
				thread->PopFromCallstack();
				popped = true;
				return true;
			}
			return result == 1;
		};

		switch (state)
		{
		case 0:
		{
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			VmPair_631F90(thread, pair);
			bool popped = false;
			if (doGate(1, popped))
				return;
			const float value = *(const float*)&parameters[0x34 / sizeof(uint32_t)];
			// GOG @7E217F branches directly to execution (@7E2212)
			// for zero delay. Only scheduled delays park for a timer wake.
			if (value <= 0.0f)
			{
				thread->GetCurrentStackElement()->m_Current = 5;
				thread->PushToCallStack(&Handler_7E1690, 0, node,
				                        (void*)GlobalScriptsArray[362]);
				return;
			}
			if (value > 0.0f)
			{
				Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
				uint32_t args[3] = {(uint32_t)(uintptr_t)node, 0x13,
				                    *(const uint32_t*)&value};
				SendScript(target, -6, args);
				if (doGate(2, popped))
					return;
			}
			thread->GetCurrentStackElement()->m_Current = 3;
			thread->SetSleepTime(-1.0f, false);
			return;
		}

		case 1:
		{
			bool popped = false;
			if (doGate(1, popped))
				return;
			const float value = *(const float*)&parameters[0x34 / sizeof(uint32_t)];
			if (value <= 0.0f)
			{
				thread->GetCurrentStackElement()->m_Current = 5;
				thread->PushToCallStack(&Handler_7E1690, 0, node,
				                        (void*)GlobalScriptsArray[362]);
				return;
			}
			if (value > 0.0f)
			{
				Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
				uint32_t args[3] = {(uint32_t)(uintptr_t)node, 0x13,
				                    *(const uint32_t*)&value};
				SendScript(target, -6, args);
				if (doGate(2, popped))
					return;
			}
			thread->GetCurrentStackElement()->m_Current = 3;
			thread->SetSleepTime(-1.0f, false);
			return;
		}

		case 2:
		{
			bool popped = false;
			if (doGate(2, popped))
				return;
			thread->GetCurrentStackElement()->m_Current = 3;
			thread->SetSleepTime(-1.0f, false);
			return;
		}

		case 3:
		case 4:
		{
			bool popped = false;
			if (doGate(4, popped))
				return;
			thread->GetCurrentStackElement()->m_Current = 5;
			thread->PushToCallStack(&Handler_7E1690, 0, node,
			                        (void*)GlobalScriptsArray[362]);
			return;
		}

		case 5:
		case 6:
		{
			bool popped = false;
			if (doGate(6, popped))
				return;
			if (PollWord_86A6A0(node->m_Parent, 0x5B9) != 0)
			{
				node->_86B4B0(0x10);
				parameters[0x48 / sizeof(uint32_t)] = 0;
			}
			thread->PopFromCallstack();
			return;
		}

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: paired state for method 0x1FB (@0x7E22B0, objdump):
	//  when params+0x48 == 0 and params+0x4C != 0, installs the
	//  Handler_7E13E0 -> Local_7E2110 transition (@0x48CE10,
	//  field_4=0) on this node with the global script at
	//  GlobalScriptsArray[362] (native [0xA3BD4C]); ends with
	//  DecreaseStateMessageCount.
	static void State_7E22B0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x48 / sizeof(uint32_t)] == 0 &&
			    parameters[0x4C / sizeof(uint32_t)] != 0)
			{
				thread->StoreMethodInformation(&Handler_7E13E0, 0, &Local_7E2110,
				                               node, (Scriptbaked*)GlobalScriptsArray[362]);
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Cutscene", "Node", false, true);

		//  *(inst+0x60) = @0x7E13E0 (objdump @0x7E233B).
		inst->SetField60(&Handler_7E13E0);

		//  Member registrations in Create @0x7E22F0 (objdump,
		//  verified against the binary; 26 members).
		inst->AddMember(0x5b7, (char*)"14", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"3", 0);
		inst->AddMember(0x5b6, (char*)"", 0);
		inst->AddMember(0x910, (char*)"false", 0);
		inst->AddMember(0x8cc, (char*)"1", 0);
		inst->AddMember(0x7fe, (char*)"-1", 0);
		inst->AddMember(0x7ff, (char*)"-1", 0);
		inst->AddMember(0x8d5, (char*)"", 0);
		inst->AddMember(0x911, (char*)"false", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b8, nullptr, 0);
		inst->AddMember(0x5b9, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x7fd, nullptr, 0);
		inst->AddMember(0x8aa, nullptr, 0);
		inst->AddMember(0x8b6, nullptr, 0);
		inst->AddMember(0x912, nullptr, 0);
		inst->AddMember(0x913, (char*)"false", 0);

		//  Method registrations in Create @0x7E22F0 (objdump):
		//  0x13B (thread @7E13E0, state @7E1470), 0x13C
		//  (@7E13E0/@7E1530), 0x1A0 (@7E13E0/@7E1650), 0x1D7
		//  (@7E13E0/@7E1610), 0x1E7 (@7E13E0/@7E1460), 0x1FB
		//  (@7E13E0/@7E22B0), 0x285 (thread @7E1690, state
		//  @7E20C0). All 7 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_7E13E0, &State_7E1470);
		inst->AddMethod(0x13c, &Handler_7E13E0, &State_7E1530);
		inst->AddMethod(0x1a0, &Handler_7E13E0, &State_7E1650);
		inst->AddMethod(0x1d7, &Handler_7E13E0, &State_7E1610);
		inst->AddMethod(0x1e7, &Handler_7E13E0, &State_7E1460);
		inst->AddMethod(0x1fb, &Handler_7E13E0, &State_7E22B0);
		inst->AddMethod(0x285, &Handler_7E1690, &State_7E20C0);

		//  Local registrations in Create @0x7E22F0 (objdump):
		//  (@7E13E0, tINTEGER), (@7E2110, null), (@7E1690,
		//  tNUMBER), (@7E1690, tEntity), (@7E1690, tINTEGER).
		inst->AddLocal(&Handler_7E13E0, tINTEGER);
		inst->AddLocal(&Local_7E2110, nullptr);
		inst->AddLocal(&Handler_7E1690, tNUMBER);
		inst->AddLocal(&Handler_7E1690, tEntity);
		inst->AddLocal(&Handler_7E1690, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Cutscene::Create();
