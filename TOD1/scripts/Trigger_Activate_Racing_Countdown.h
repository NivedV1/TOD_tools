class Trigger_Activate_Racing_Countdown : public Scriptbaked
{
public:
	//  Purpose: node word at a byte offset in a node's parameter
	//  block as a Node* (params walks). Null guards are port-side
	//  (native dereferences unchecked); Area_Damage precedent.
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

	//  Purpose: poll one entity property word (@0x86A6A0
	//  GetScriptEntityPropertyValue) and return it (zeroed first;
	//  Trigger_Activate_Door PollWord_86A6A0 precedent). Null
	//  guard is port-side (native dereferences unchecked).
	static uint32_t PollWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (Trigger_Activate_Weapons PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: model the native tSTRING PerformOperation(1)
	//  used by @0x631940: true when the string word is empty
	//  (Trigger_Activate_Prop StringIsEmpty_631940 precedent).
	static bool StringIsEmpty_631940(const uint32_t word)
	{
		const char* text = (const char*)(uintptr_t)word;
		return !text || text[0] == '\0';
	}

	//  Purpose: run one operation of GlobalScriptsArray[65]
	//  (list(entity), @0xA3B8A8) through the DataType virtual
	//  (Trigger_Activate_Prop ListOp_Entity precedent).
	static void ListOp_Entity(const int operationId, uint32_t* params)
	{
		if (GlobalScriptsArray[65])
			((DataType*)GlobalScriptsArray[65])->PerformOperation(operationId, params);
	}

	//  Purpose: pair resolve helper @0x631940 (cdecl (thread,
	//  pair); pair[1] = node): full port (GOG has the real body in
	//  place at the VA; the old dump's SecuROM slot jump is gone).
	//  Sets 0x5B3 = 1 / 0x5B4 = 0, dispatches on 0x5B5 (0: Common
	//  params+0x84; 1: 0; 2: grandparent; 4: great-grandparent;
	//  3/5: name resolve below; else tail), then the tail clears
	//  and rebuilds the 0x5B8 list from children carrying the Cache
	//  params+0xD4 property and copies the parent's 0x5B9 word when
	//  the parent has "Reactivate". pair[0] is written as 1 (or 0
	//  on the name-gate failure). See Trigger_Activate_Prop
	//  VmPair_631940 for the per-branch notes; null guards are
	//  port-side.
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
		//  0 = return without writing pair[0], 1 = pair[0] = 0,
		//  2 = continue at the tail with ebx = 1.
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

	//  Purpose: plaintext pair helper @0x632060 (cdecl (thread,
	//  pair); pair[1] = node): full port (GOG has the real body in
	//  place at the VA). When the node's first child exists, its
	//  name gates on length (> 10) and the first 11 chars equal
	//  "actionsound" (@0x9C04E8); on a match fires
	//  CallPropertySetter(0x5BA, &firstChild) on the node. Always
	//  writes pair[0] = 1 at the common exit. The repo StringType
	//  has no PerformOperation override, so the tSTRING ops are
	//  modelled directly (Trigger_Activate_Prop Helper_632060
	//  precedent). Null guards are port-side.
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

	//  Purpose: probe helper @0x7ED1B0 (cdecl (thread, out)):
	//  full port (GOG has the real body in place at the VA).
	//  Resolves this node under CommonTriggerScriptNode through
	//  VmPair_631940; a zero pair[0] writes *out = 0. Otherwise
	//  Helper_632060 runs on the same pair; a zero pair[0] again
	//  writes *out = 0. Then polls property 1 (@0x869E80) on the
	//  Cache params+0x264 node's params+0x0C node, journals
	//   _86B4B0(0x14), stores the poll into params+0x58 and writes
	//  *out = (poll != 0). pair[0] is zero-initialized (the native
	//  stack slot is uninitialized before VmPair_631940 writes it;
	//  the callstack-ref early path leaves it unwritten). Null
	//  guards are port-side.
	static void VmCall_7ED1B0(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !out)
			return;
		uint32_t* params = node->m_Parameters;

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631940(thread, pair);
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}

		uint32_t pair2[2] = {pair[0], (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Helper_632060(thread, pair2);
		if (pair2[0] == 0)
		{
			*out = 0;
			return;
		}

		uint32_t poll = 0;
		PollWord_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x0C), 1, poll);
		node->_86B4B0(0x14);
		params[0x58 / sizeof(uint32_t)] = poll;
		*out = poll != 0 ? 1 : 0;
	}

	//  Purpose: countdown wake helper @0x7ED270 (cdecl (thread,
	//  unused); called by VmCall_7ED3C0 with 0): full port (GOG has
	//  the real body in place at the VA). Switches on this node's
	//  params+0x08 mode word:
	//   0x52: triggers 0x245 on params+0x58 with {params+0x18,
	//         this node, params+0x1C as float bits};
	//   0x53: polls properties 5 then 7 (@0x869E80) on
	//         params+0x58; when 5 is zero returns. Adds property 7
	//         = params+0x18 * 0.01f + poll7 (@0x869EA0), then
	//         triggers 0x246 on the Cache params+0x268 node's
	//         params+0x1C node with {params+0x18, worldpos xyz
	//         (@0x88CA80) of Common params+0x84, 4};
	//   0x54: polls property 5 on params+0x58; when nonzero
	//         triggers 0x247 there with {0}.
	//  Other modes return. Null guards are port-side (native
	//  dereferences unchecked).
	static void Helper_7ED270(ScriptThread*, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;

		switch (params[2])
		{
		case 0x52:
		{
			Node* const target = (Node*)(uintptr_t)params[0x58 / sizeof(uint32_t)];
			uint32_t args[3] = {
				params[6],
				(uint32_t)(uintptr_t)node,
				params[7],
			};
			if (target)
				target->TriggerGlobalScript(0x245, args);
			return;
		}
		case 0x53:
		{
			Node* const target = (Node*)(uintptr_t)params[0x58 / sizeof(uint32_t)];
			uint32_t poll5 = 0;
			PollWord_869E80(target, 5, poll5);
			if (poll5 == 0)
				return;

			uint32_t poll7 = 0;
			PollWord_869E80(target, 7, poll7);
			const float sum = (float)(int)params[6] * 0.01f +
			                  *reinterpret_cast<const float*>(&poll7);
			const uint32_t sumBits = *reinterpret_cast<const uint32_t*>(&sum);
			if (target)
				target->AddScriptProperty(7, &sumBits);

			Node* const y = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x1C);
			Node* const z = ParamNode(CommonScriptNode, 0x84);
			Vector4f pos;
			if (z)
				z->GetWorldPos(pos);
			uint32_t vec[5] = {
				params[6],
				*reinterpret_cast<const uint32_t*>(&pos.x),
				*reinterpret_cast<const uint32_t*>(&pos.y),
				*reinterpret_cast<const uint32_t*>(&pos.z),
				4,
			};
			if (y)
				y->TriggerGlobalScript(0x246, vec);
			return;
		}
		case 0x54:
		{
			Node* const target = (Node*)(uintptr_t)params[0x58 / sizeof(uint32_t)];
			uint32_t poll5 = 0;
			PollWord_869E80(target, 5, poll5);
			if (poll5 == 0)
				return;
			uint32_t args[1] = {0};
			if (target)
				target->TriggerGlobalScript(0x247, args);
			return;
		}
		default:
			return;
		}
	}

	//  Purpose: pair helper @0x631E90 (cdecl (thread, pair);
	//  pair[0] = node): full port (GOG has the real body in place
	//  at the VA). When the node's 0x5BA word is nonzero it sends
	//  script -5 with that word to the Cache params+0x254 node's
	//  params+0x3C node (gating on a saved callstack ref). Then,
	//  when the node has "APBonus" (@0x9C04E0) and its 0x5BC word
	//  is positive, it fires TriggerGlobalScript 0x127 with that
	//  word on the Cache params+0x268 node's params+0x20 node.
	//  pair is not written. Null guards are port-side
	//  (Trigger_Activate_Prop VmPair_631E90 precedent).
	static void Helper_631E90(ScriptThread* thread, uint32_t* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)pair[0];
		if (!node)
			return;

		if (PollWord_86A6A0(node, 0x5BA) != 0)
		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C);
			uint32_t args[1] = {PollWord_86A6A0(node, 0x5BA)};
			SendScript(target, -5, args);
			if (thread && thread->HasCallStackRef())
				return;
		}

		int args[2] = {0, (int)"APBonus"};
		node->HasProperty(args);
		if (args[0] == 0)
			return;

		if ((int)PollWord_86A6A0(node, 0x5BC) <= 0)
			return;

		Node* target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
		uint32_t value = PollWord_86A6A0(node, 0x5BC);
		if (target)
			target->TriggerGlobalScript(0x127, &value);
	}

	//  Purpose: wake call @0x7ED3C0 (cdecl (thread, unused)):
	//  full port (GOG has the real body in place at the VA).
	//  Runs Helper_7ED270, bails on a saved callstack ref, runs
	//  Helper_631E90 under CommonTriggerScriptNode (pair
	//  {this node, 0}), bails again on a saved ref, then polls the
	//  parent's 0x5B9 word (@0x86A6A0): nonzero journals
	//  _86B4B0(0xC) and zeroes params+0x38. Null guards are
	//  port-side.
	static void VmCall_7ED3C0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;

		Helper_7ED270(thread, 0);
		if (thread->HasCallStackRef())
			return;

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Helper_631E90(thread, pair);
		if (thread->HasCallStackRef())
			return;

		Node* parent = node->m_Parent;
		uint32_t prop5b9 = 0;
		if (parent)
			parent->GetScriptEntityPropertyValue(0x5B9, (uint8_t*)&prop5b9);
		if (prop5b9 == 0)
			return;
		node->_86B4B0(0xC);
		params[0x38 / sizeof(uint32_t)] = 0;
	}

	//  Purpose: pair probe @0x631F90 (cdecl (thread, pair);
	//  pair[0] = node): full port (GOG has the real body in place
	//  at the VA; the old dump's SecuROM slot jump is gone). Sets
	//  0x5BE = 1 on the node, then, when its 0x5B5 word is 1,
	//  copies the parent's 0x5BF word into 0x5B4. pair is not
	//  written. Null guards are port-side (native dereferences the
	//  parent unchecked; a missing parent leaves the copied value
	//  0) (Trigger_Activate_Prop VmPair_631F90 precedent).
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

	//  Purpose: countdown-fire helper @0x7ED440 (cdecl (thread,
	//  0); called by State_7ED560 when params+0x38 is zero and
	//  params+0x3C is set): probes this node through
	//  VmPair_631F90 (pair preset {node, 0}; native pair[0] is the
	//  node, pair[1] is the overwritten thread-argument slot) under
	//  CommonTriggerScriptNode and bails on a saved callstack
	//  ref (thread+0x3C). When this node's params+0x24 float is
	//  positive, sends -6 with buffer {node, 0x13, params+0x24
	//  float} (@0x869E60) to the Cache params+0x254 node's
	//  params+0x50 node and leaves CurrentScriptNode set to
	//  CommonTrigger (native); otherwise restores this node and
	//  runs the VmCall_7ED3C0 wake helper. Plain ret on every path
	//  (no DecreaseStateMessageCount here; caller owns the tail).
	//  Null guards are port-side (native dereferences unchecked).
	static void Helper_7ED440(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631F90(thread, pair);
		if (thread->HasCallStackRef())
			return;

		const float value24 = *(const float*)&params[0x24 / sizeof(uint32_t)];
		if (value24 > 0.0f)
		{
			uint32_t buf[3] = {
				(uint32_t)(uintptr_t)node,
				0x13,
				*(const uint32_t*)&value24,
			};
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			SendScript(target, -6, buf);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			VmCall_7ED3C0(thread, 0);
		}
	}

	//  Purpose: raw list(entity) reads for the params+0x40 list
	//  swept by State_7ED700 (Trigger_Activate_Countdown
	//  EntityList precedent): count = [storage+8] / elemSizeDwords
	//  (Global65 type +0x24), buffer = [[storage+4]+4]. Null/empty
	//  storage reads as count 0.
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

	//  Purpose: park thread handler @0x7ED4E0 (field_60; thread
	//  handler for all six methods): AdjustStackSize(1) on state
	//  0, states 1/2 gate pop(2) with a one-slot decrement on the
	//  pop paths, then the park epilogue (state 1, Sleeping set /
	//  SleepRealTime clear, GetSceneTime, deadline -1); default
	//  decrements and pops (objdump shape identical to Combo
	//  Handler_7DF670).
	static void Handler_7ED4E0(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1FB (@0x7ED560,
	//  objdump): when params+0x38 is zero and params+0x3C is set,
	//  runs Helper_7ED440 (countdown fire). Ends with a tail
	//  DecreaseStateMessageCount (@0x48CD50). Null guards are
	//  port-side.
	static void State_7ED560(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x38 / sizeof(uint32_t)] == 0 &&
			    params[0x3C / sizeof(uint32_t)] != 0)
				Helper_7ED440(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7ED590,
	//  objdump): probes through VmCall_7ED1B0 (full port above); a
	//  nonzero probe ends the state straight at the tail.
	//  Otherwise journals _86B4B0(9) clearing params+0x2C, then
	//  journals _86B4B0(0xD) clearing params+0x3C. Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7ED590(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		int probeOut = 0;
		VmCall_7ED1B0(thread, &probeOut);
		if (probeOut != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(9);
		params[0x2C / sizeof(uint32_t)] = 0;
		node->_86B4B0(0xD);
		params[0x3C / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7ED5E0,
	//  objdump): runs params+0x2C/+0x30/+0x34 nodes through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(9/0xA/0xB) on this node before each store-back and
	//  bailing to the DecreaseStateMessageCount tail on a saved
	//  callstack ref after the first two stores; a zero first
	//  result also journals _86B4B0(0xD) and clears params+0x3C.
	//  Null guards are port-side.
	static void State_7ED5E0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		auto clearPair = [&](int byteOffset) -> uint32_t
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair[2] = {0, params[byteOffset / sizeof(uint32_t)]};
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			return pair[0];
		};

		uint32_t result = clearPair(0x2C);
		node->_86B4B0(9);
		params[0x2C / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0xD);
			params[0x3C / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x30);
		node->_86B4B0(0xA);
		params[0x30 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x34);
		node->_86B4B0(0xB);
		params[0x34 / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7ED6C0,
	//  objdump): when params+0x3C is zero, probes through
	//  VmCall_7ED1B0 (full port above), journals _86B4B0(0xD) and
	//  stores the probe word into params+0x3C. Ends with a tail
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7ED6C0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x3C / sizeof(uint32_t)] == 0)
			{
				int probeOut = 0;
				VmCall_7ED1B0(thread, &probeOut);
				node->_86B4B0(0xD);
				params[0x3C / sizeof(uint32_t)] = (uint32_t)probeOut;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x248 (@0x7ED700,
	//  objdump): polls properties 0x5BF then 0x7FD (@0x86A6A0) on
	//  this node's parent, journaling _86B4B0(0x10/0x11) before
	//  storing each poll into params+0x48/+0x4C, then journals
	//  _86B4B0(0xE) and zeroes thread local slot 0 (the sweep
	//  index, [[thread+8]+4][CurrentLocalOffset] in the native;
	//  read/written in place below). Sweeps the params+0x40
	//  list(entity) firing TriggerGlobalScript 0x1FB (args null,
	//  journal _86B4B0(0xE) per step, thread+0x3C gate exits to
	//  the tail) while the index stays within the recomputed
	//  count. Ends with DecreaseStateMessageCount. Null guards
	//  are port-side (native dereferences unchecked).
	static void State_7ED700(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;
		Node* nodeParent = node->m_Parent;

		const uint32_t prop5BF = PollWord_86A6A0(nodeParent, 0x5BF);
		node->_86B4B0(0x10);
		params[0x48 / sizeof(uint32_t)] = prop5BF;
		const uint32_t prop7FD = PollWord_86A6A0(nodeParent, 0x7FD);
		node->_86B4B0(0x11);
		params[0x4C / sizeof(uint32_t)] = prop7FD;

		node->_86B4B0(0xE);
		int& indexSlot = thread->CurrentLocalSlot(0);
		indexSlot = 0;
		if (indexSlot > EntityListCount(params[0x40 / sizeof(uint32_t)]) - 1)
			goto DECREASE;

		for (;;)
		{
			node->_86B4B0(0xE);
			Node* element = (Node*)(uintptr_t)EntityListElemWord(
				params[0x40 / sizeof(uint32_t)], indexSlot);
			if (element)
				element->TriggerGlobalScript(0x1FB, nullptr);
			if (thread->HasCallStackRef())
				goto DECREASE;
			++indexSlot;
			node->_86B4B0(0xE);
			if (indexSlot > EntityListCount(params[0x40 / sizeof(uint32_t)]) - 1)
				break;
		}

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7ED810,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node; when
	//  args[0] == 0x13 and not disabled, restores this node as
	//  CurrentScriptNode and runs the VmCall_7ED3C0 wake helper.
	//  Ends with DecreaseStateMessageCount. Null guards are
	//  port-side (native dereferences unchecked).
	static void State_7ED810(ScriptThread* thread, void* args)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		bool disabled = false;
		if (node)
			node->IsDisabled(&disabled);
		const int* data = (const int*)args;
		if (node && data && data[0] == 0x13 && !disabled)
		{
			ScriptThread::CurrentScriptNode = node;
			VmCall_7ED3C0(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Racing_Countdown", "Node", false, false);

		//  *(inst+0x60) = @0x7ED4E0 (objdump @0x7ED8AB).
		inst->SetField60(&Handler_7ED4E0);

		//  Member registrations in Create @0x7ED860 (objdump,
		//  verified against the binary; 21 members).
		inst->AddMember(0x5b7, (char*)"23", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b5, (char*)"0", 0);
		inst->AddMember(0x5b6, (char*)"", 0);
		inst->AddMember(0x8a8, (char*)"100", 0);
		inst->AddMember(0x8a9, (char*)"1.000000", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"1", 0);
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
		inst->AddMember(0x8ab, nullptr, 0);
		inst->AddMember(0x8ac, nullptr, 0);

		//  Method registrations in Create @0x7ED860 (objdump):
		//  0x13B (@7ED4E0/@7ED590), 0x13C (@7ED4E0/@7ED5E0),
		//  0x1A0 (@7ED4E0/@7ED810), 0x1D7 (@7ED4E0/@7ED6C0),
		//  0x1FB (@7ED4E0/@7ED560), 0x248 (@7ED4E0/@7ED700).
		//  All 6 method registrations are ported here; there is
		//  no 0x1E7 method in this file.
		inst->AddMethod(0x13b, &Handler_7ED4E0, &State_7ED590);
		inst->AddMethod(0x13c, &Handler_7ED4E0, &State_7ED5E0);
		inst->AddMethod(0x1a0, &Handler_7ED4E0, &State_7ED810);
		inst->AddMethod(0x1d7, &Handler_7ED4E0, &State_7ED6C0);
		inst->AddMethod(0x1fb, &Handler_7ED4E0, &State_7ED560);
		inst->AddMethod(0x248, &Handler_7ED4E0, &State_7ED700);

		//  Local registration in Create (objdump @0x7EDA93):
		//  (@7ED4E0, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7ED4E0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Racing_Countdown::Create();
