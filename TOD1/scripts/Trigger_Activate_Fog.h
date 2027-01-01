class Trigger_Activate_Fog : public Scriptbaked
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

	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (bird_root SendScript precedent).
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: raw word read from a list/vector chain (native
	//  transliteration, master_control_resource_ctrl RawWordAt
	//  precedent): read (address + byteOffset) when the address
	//  looks like a live heap pointer; 0 otherwise (port guard).
	static uint32_t RawWordAt(const uint32_t address, const int byteOffset)
	{
		if (address < 0x1000000)
			return 0;
		return *(const uint32_t*)(uintptr_t)(address + (uint32_t)byteOffset);
	}

	//  Purpose: element scale (word count) of a list type at
	//  +0x24, as native reads it for the [403]/[336] walks.
	static int32_t ListScale24(DataType* type)
	{
		return type ? *(const int32_t*)((const char*)type + 0x24) : 0;
	}

	//  Purpose: s_genericres slot operations (GlobalScriptsArray
	//  [255] {pResource, pPlaceholder}) on one local slot:
	//  ReturnNew (@0x87AE70) allocates a zeroed 2-word buffer,
	//  Delete (@0x87AE10) frees it, Clone (@0x87AD80) copies the
	//  2 words (database_mission_specific GenericRes precedent;
	//  the port zeroes the slot after Delete, native does not).
	static void GenericResReturnNew(uint32_t& slot)
	{
		slot = (uint32_t)(uintptr_t)new uint32_t[2]();
	}

	static void GenericResDelete(uint32_t& slot)
	{
		uint32_t* buf = (uint32_t*)(uintptr_t)slot;
		if (buf)
			delete[] buf;
		slot = 0;
	}

	static void GenericResCloneInto(uint32_t& slot, const uint32_t* srcWords)
	{
		if (!srcWords)
			return;
		uint32_t* buf = (uint32_t*)(uintptr_t)slot;
		if (!buf)
		{
			buf = new uint32_t[2]();
			slot = (uint32_t)(uintptr_t)buf;
		}
		buf[0] = srcWords[0];
		buf[1] = srcWords[1];
	}

	//  Purpose: poll one entity property word (@0x86A6A0
	//  GetScriptEntityPropertyValue) and return it (zeroed first;
	//  Trigger_Activate_Prop PollWord_86A6A0 precedent).
	static uint32_t PollWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (Trigger_Activate_Prop PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: model the native tSTRING PerformOperation(1)
	//  (AreEqual) used by @0x631940: true when the string word is
	//  empty (empty-string constant @0x9B3356; StringType has no
	//  PerformOperation override in the repo,
	//  Trigger_Activate_Lever StringIsEmpty_631940 precedent). A
	//  null word counts as empty (port-side guard; native
	//  dereferences it).
	static bool StringIsEmpty_631940(const uint32_t word)
	{
		const char* text = (const char*)(uintptr_t)word;
		return !text || text[0] == '\0';
	}

	//  Purpose: run one operation of GlobalScriptsArray[65]
	//  (list(entity), @A3B8A8) through the DataType virtual so
	//  the port's ListType implementation owns the params layout.
	static void ListOp_Entity(const int operationId, uint32_t* params)
	{
		if (GlobalScriptsArray[65])
			((DataType*)GlobalScriptsArray[65])->PerformOperation(operationId, params);
	}

	//  Purpose: fire TriggerGlobalScript 0x277 on the Cache fog node
	//  with the 7-word argument block FOG_Controller State_682050
	//  reads: {fog entity property 8 (3 words), 9, 10, 11, this
	//  node's params+0x28}. The native polls property 8 into a
	//  3-word slot and copies it in (master_control_load_ctrl
	//  Helper_745BB0 buf[7] precedent, which models the slots the
	//  native never writes as zero).
	static void SendFogProperties277_7E5720(Node* fogNode, uint32_t* params)
	{
		uint32_t vec[3] = {0, 0, 0};
		if (fogNode && fogNode->m_ScriptEntity && fogNode->m_ScriptEntity->Script)
			fogNode->m_ScriptEntity->Script->PollPropertyWord_869E80(fogNode, 8, (int*)vec);

		uint32_t buf[7] = {0};
		buf[0] = vec[0];
		buf[1] = vec[1];
		buf[2] = vec[2];
		PollWord_869E80(fogNode, 9, buf[3]);
		PollWord_869E80(fogNode, 10, buf[4]);
		PollWord_869E80(fogNode, 11, buf[5]);
		buf[6] = params[0x28 / sizeof(uint32_t)];
		fogNode->TriggerGlobalScript(0x277, buf);
	}

	//  Purpose: fog mode dispatcher @0x7E5720 (cdecl (thread, 0);
	//  called by VmCall_7E5BA0). Reads this node's params+0x08
	//  mode and drives the Cache fog record (params+0x2CC node,
	//  params+0x560 counter):
	//   - 0x57 (fog on/refresh): counter++, journals 0x138; when
	//     the fog node exists, fires TriggerGlobalScript 0x277 with
	//     a block of this node's params words (see the buffer note
	//     below); bails on a saved callstack ref. Then sends -13
	//     {params+0x2C} to the Common params+0x84 node, bails
	//     again, and walks outer element 1 of the Cache254
	//     params+0x40 node's params+0x14 [403] list: for each
	//     inner [336] s_genericres element it journals 4 on Cache,
	//     clones the element into a fresh s_genericres slot and,
	//     when its first word is nonzero, fires
	//     TriggerGlobalScript 0x278 {params+0x2C} on it (bailing on
	//     a saved ref), then re-reads the list;
	//   - 0x69 (fog off): counter--, journals 0x138; a still
	//     positive counter ends, else journals 0x138 again, clears
	//     the counter and, when the fog node exists, fires 0x277
	//     with the fog node's properties 8..11 plus params+0x28;
	//   - 0x7F (fog reset): journals 0x138, clears the counter and,
	//     when the fog node exists, fires 0x277 the same way.
	//  Always deletes the s_genericres slot at the common exit.
	//  Null guards are port-side (native dereferences unchecked).
	static void Sub_7E5720(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;
		Node* cache = CacheScriptNode;
		uint32_t* cacheParams = (cache && cache->m_Parameters)
			? cache->m_Parameters : nullptr;

		uint32_t genericSlot = 0;
		uint32_t counter = 0;
		GenericResReturnNew(genericSlot);

		auto run = [&]()
		{
			const uint32_t mode = params[0x08 / sizeof(uint32_t)];

			if (mode == 0x57)
			{
				if (!cacheParams)
					return;
				{
					const uint32_t next =
						cacheParams[0x560 / sizeof(uint32_t)] + 1;
					cache->_86B4B0(0x138);
					cacheParams[0x560 / sizeof(uint32_t)] = next;
				}

				if (Node* fogNode = ParamNode(cache, 0x2CC))
				{
					//  Native fills a contiguous 7-word block at the args
					//  pointer with params [0x10],[0x14],[0x18],[0x1C],
					//  [0x20],[0x24],[0x28] -- the same 7-word shape
					//  FOG_Controller State_682050 reads (colour xyz,
					//  density, start, end, duration).
					uint32_t buf[7] = {
						params[0x10 / sizeof(uint32_t)],
						params[0x14 / sizeof(uint32_t)],
						params[0x18 / sizeof(uint32_t)],
						params[0x1C / sizeof(uint32_t)],
						params[0x20 / sizeof(uint32_t)],
						params[0x24 / sizeof(uint32_t)],
						params[0x28 / sizeof(uint32_t)],
					};
					fogNode->TriggerGlobalScript(0x277, buf);
					if (thread->HasCallStackRef())
						return;
				}

				{
					uint32_t word = params[0x2C / sizeof(uint32_t)];
					Node* common = CommonScriptNode;
					Node* target = (common && common->m_Parameters)
						? (Node*)(uintptr_t)common->m_Parameters[0x84 / sizeof(uint32_t)]
						: nullptr;
					SendScript(target, -13, &word);
				}
				if (thread->HasCallStackRef())
					return;

				//  Native deletes the s_genericres slot and reallocates it,
				//  setting the list cursor local to -1 so the loop's
				//  pre-increment starts at element 0.
				GenericResDelete(genericSlot);
				GenericResReturnNew(genericSlot);
				counter = 0xFFFFFFFFu;

				Node* listNode = ParamNode(ParamNode(cache, 0x254), 0x40);
				uint32_t listWord = listNode ? ParamWord(listNode, 0x14) : 0;
				cache->_86B4B0(4);

				for (;;)
				{
					++counter;

					const int32_t scale336 =
						ListScale24((DataType*)GlobalScriptsArray[336]);
					int count = 0;
					if (listWord && scale336 != 0)
					{
						const int32_t scale403 =
							ListScale24((DataType*)GlobalScriptsArray[403]);
						const uint32_t mid = RawWordAt(listWord, 4);
						const uint32_t base = RawWordAt(mid, 4);
						const uint32_t outer =
							RawWordAt(base + 4 * (uint32_t)scale403, 0);
						count = (int)((int32_t)RawWordAt(outer, 8) / scale336);
					}
					if ((int)counter >= count)
						return;

					GenericResDelete(genericSlot);
					{
						const int32_t scale336b =
							ListScale24((DataType*)GlobalScriptsArray[336]);
						const int32_t scale403 =
							ListScale24((DataType*)GlobalScriptsArray[403]);
						const uint32_t mid = RawWordAt(listWord, 4);
						const uint32_t base = RawWordAt(mid, 4);
						const uint32_t outer =
							RawWordAt(base + 4 * (uint32_t)scale403, 0);
						const uint32_t innerList = RawWordAt(outer, 4);
						const uint32_t innerBase = RawWordAt(innerList, 4);
						const uint32_t* src = (const uint32_t*)(uintptr_t)
							(innerBase + 4 * (uint32_t)scale336b * counter);
						GenericResCloneInto(genericSlot, src);
					}
					{
						uint32_t* words = (uint32_t*)(uintptr_t)genericSlot;
						if (words && words[0] != 0)
						{
							uint32_t word = params[0x2C / sizeof(uint32_t)];
							((Node*)(uintptr_t)words[0])->TriggerGlobalScript(0x278, &word);
							if (thread->HasCallStackRef())
								return;
						}
					}

					listNode = ParamNode(ParamNode(cache, 0x254), 0x40);
					listWord = listNode ? ParamWord(listNode, 0x14) : 0;
					cache->_86B4B0(4);
				}
			}
			else if (mode == 0x69)
			{
				if (!cacheParams)
					return;
				{
					const uint32_t next =
						cacheParams[0x560 / sizeof(uint32_t)] - 1;
					cache->_86B4B0(0x138);
					cacheParams[0x560 / sizeof(uint32_t)] = next;
				}
				if ((int32_t)cacheParams[0x560 / sizeof(uint32_t)] > 0)
					return;
				cache->_86B4B0(0x138);
				cacheParams[0x560 / sizeof(uint32_t)] = 0;
				if (Node* fogNode = ParamNode(cache, 0x2CC))
					SendFogProperties277_7E5720(fogNode, params);
			}
			else if (mode == 0x7F)
			{
				if (!cacheParams)
					return;
				cache->_86B4B0(0x138);
				cacheParams[0x560 / sizeof(uint32_t)] = 0;
				if (Node* fogNode = ParamNode(cache, 0x2CC))
					SendFogProperties277_7E5720(fogNode, params);
			}
		};
		run();

		GenericResDelete(genericSlot);
	}

	//  Purpose: fog activation call @0x7E5BA0 (cdecl (thread, int
	//  unused); invoked by State_7E5C20 and Helper_7E5C70 with
	//  (thread, 0) under this node; GOG has the real body in place
	//  at the VA, the old dump only had a SecuROM slot thunk):
	//  runs the fog mode dispatcher Sub_7E5720, bails on a saved
	//  callstack ref, probes this node through VmPair_631E90
	//  (pair {node, 0}) under CommonTriggerScriptNode, bails on
	//  another saved ref, and finally, when the parent's 0x5B9
	//  word is nonzero, journals _86B4B0(0xF) on this node and
	//  clears params+0x4C. Null guards are port-side (native
	//  dereferences unchecked).
	static void VmCall_7E5BA0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;

		Sub_7E5720(thread, 0);
		if (thread->HasCallStackRef())
			return;

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631E90(thread, pair);
		if (thread->HasCallStackRef())
			return;

		if (PollWord_86A6A0(node->m_Parent, 0x5B9) == 0)
			return;

		node->_86B4B0(0xF);
		params[0x4C / sizeof(uint32_t)] = 0;
	}

	//  Purpose: fog pair probe @0x631F90 (cdecl (thread, pair);
	//  pair[0] = node; called by Helper_7E5C70 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA (the old dump only had a SecuROM slot thunk): sets
	//  0x5BE = 1 on the node (@0x86A6C0), then, when its 0x5B5 word
	//  is 1, copies the parent's (node+0x40) 0x5BF word into 0x5B4.
	//  pair is not written. Null guards are port-side (native
	//  dereferences the parent unchecked; a missing parent leaves
	//  the copied value 0). Trigger_Activate_Prop VmPair_631F90
	//  precedent, re-verified @0x631F90.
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

	//  Purpose: fog-activate pair helper @0x631E90 (cdecl
	//  (thread, pair); pair[0] = node; called by VmCall_7E5BA0
	//  under CommonTriggerScriptNode). GOG has the real body in
	//  place at the VA. When the node's 0x5BA word is nonzero it
	//  sends script -5 with that word (@0x869E60) to the Cache
	//  params+0x254 node's params+0x3C node (gating on a callstack
	//  ref). Then, when the node has "APBonus" (@0x9C04E0,
	//  @0x86A0E0) and its 0x5BC word is positive, it fires
	//  TriggerGlobalScript 0x127 with that word (@0x86A340) on the
	//  Cache params+0x268 node's params+0x20 node. pair is not
	//  written. Null guards are port-side. Trigger_Activate_Prop
	//  VmPair_631E90 precedent, re-verified @0x631E90.
	static void VmPair_631E90(ScriptThread* thread, uint32_t* pair)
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

	//  Purpose: fog-target pair resolve @0x631940 (cdecl (thread,
	//  pair); pair[1] = node; called by VmCall_7E5490 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA, so this is a full port:
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5, re-polled before every
	//     comparison as native: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the
	//     name resolve below; any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string
	//     (tSTRING op1 AreEqual, vtable+0x38); an EMPTY name also
	//     needs 0x5B7 == 0xB, otherwise pair[0] = 0 (native
	//     `je find` on the op1 result @0x631A84). Then re-polls/
	//     re-journals 0x5B6 and finds that name below the base node
	//     (the parent for case 5, the CurrentScriptNode's scene for
	//     case 3), stores the result into 0x5B4 and gates on a
	//     saved callstack ref. 0x5B4 nonzero, or 0x5B7 in
	//     {0xB, 0xE}, continues to the tail; otherwise pair[0] = 0;
	//   - tail: when the node has "ActionList" (@0x9C04D4),
	//     clears the 0x5B8 list (ListType op 3), walks the children
	//     that have the Cache params+0xD4 property and pushes those
	//     whose property word (index ebx) is 0 or 2 into the 0x5B8
	//     list (ListType op 9); then, when the parent has
	//     "Reactivate" (@0x9C04C8), copies the parent's 0x5B9
	//     word into the node's 0x5B9.
	//  pair[0] is written as ebx or 0 and left untouched on the
	//  callstack-ref returns. ebx is 1 on every reachable write
	//  (@0x631CED restores it), the 0xB flag only distinguishing
	//  the case-3/5 name gate. Null guards are port-side.
	//  Trigger_Activate_Radar VmPair_631940 precedent.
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

			//  Native re-polls and re-journals 0x5B6 before the find.
			word = PollWord_86A6A0(node, 0x5B6);
			node->_86BB80(0x5B6, &word);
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
	//  pair); pair[1] = node): always writes pair[0] = 1 at the
	//  common exit. When the node's first child exists, its name
	//  gates on length (> 10, the tSTRING op8/op7 result slot),
	//  the first 11 chars (tSTRING op10 substr) are compared
	//  against "actionsound" (@0x9C04E8, tSTRING op1), and an
	//  equal prefix fires CallPropertySetter(0x5BA, &firstChild)
	//  on the node (@0x86A6C0). The repo StringType has no
	//  PerformOperation override, so the ops are modelled
	//  directly (Trigger_Activate_Radar Helper_632060 precedent).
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

	//  Purpose: fog-target resolve @0x7E5490 (cdecl (thread,
	//  &out); called by State_7E55B0 and State_7E56E0 with
	//  CurrentScriptNode = this node; GOG has the real body in
	//  place at the VA, the old dump only had a SecuROM slot
	//  thunk): probes this node under CommonTriggerScriptNode
	//  through VmPair_631940 (pair {0, node}); a zero pair[0]
	//  writes *out = 0. Then Helper_632060 runs under
	//  CommonTriggerScriptNode (pair {pair[0], node}) and a zero
	//  pair[0] also writes *out = 0; otherwise *out = 1. The
	//  CurrentScriptNode swap is not restored (native). Null
	//  guards are port-side (native dereferences unchecked).
	static void VmCall_7E5490(ScriptThread* thread, int* out)
	{
		if (!thread || !out)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631940(thread, pair);
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}

		pair[1] = (uint32_t)(uintptr_t)node;
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Helper_632060(thread, pair);
		*out = pair[0] != 0 ? 1 : 0;
	}

	//  Purpose: fog-fire helper @0x7E5C70 (cdecl (thread, 0);
	//  called by State_7E5D10): swaps CurrentScriptNode to
	//  CommonTriggerScriptNode ([0xA3B598]), probes it through
	//  VmPair_631F90 (pair {node, 0}: the native stores the saved
	//  node into the first pair word), and bails
	//  on a saved callstack ref (leaving CurrentScriptNode
	//  swapped, as native). When this node's params+0x38
	//  float is positive, sends -10 with buffer
	//  {node, 0x13, params+0x38 float} (@0x869E60) to the
	//  Cache params+0x254 node's params+0x50 node and returns
	//  with CurrentScriptNode left at CommonTrigger (native);
	//  otherwise restores this node and runs VmCall_7E5BA0
	//  (above). Null guards are port-side.
	static void Helper_7E5C70(ScriptThread* thread, int)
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

		const float value38 = *(const float*)&params[0x38 / sizeof(uint32_t)];
		if (value38 > 0.0f)
		{
			uint32_t buf[3] = {
				(uint32_t)(uintptr_t)node,
				0x13,
				*(const uint32_t*)&value38,
			};
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			SendScript(target, -10, buf);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			VmCall_7E5BA0(thread, 0);
		}
	}

	//  Purpose: park thread handler @0x7E5520 (field_60; thread
	//  handler for methods 0x13B/0x13C/0x1A0/0x1D7/0x1E7/0x1FB):
	//  AdjustStackSize(1) on state 0, states 1/2 gate pop(2)
	//  with a one-slot decrement on the pop paths, then the
	//  park epilogue (state 1, Sleeping set / SleepRealTime
	//  clear, GetSceneTime, deadline -1); default pops
	//  (objdump shape identical to Trigger_Activate_Color).
	static void Handler_7E5520(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x7E55A0,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7E55A0(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7E55B0,
	//  objdump): probes through VmCall_7E5490 (above);
	//  a nonzero probe bails straight to the tail. Otherwise
	//  journals _86B4B0(0x0C) clearing params+0x40, then zeroes
	//  local slot 0 when the Cache params+0x254 node's
	//  params+0x90 word is nonzero, or this node is not
	//  disabled (IsDisabled @0x88C8D0 polls false); journals
	//  _86B4B0(0x10) clearing params+0x50. Ends with
	//  DecreaseStateMessageCount. Null guards port-side.
	static void State_7E55B0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		int probeOut = 0;
		VmCall_7E5490(thread, &probeOut);
		if (probeOut != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0x0C);
		params[0x40 / sizeof(uint32_t)] = 0;

		if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) != 0)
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

		node->_86B4B0(0x10);
		params[0x50 / sizeof(uint32_t)] = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7E5670,
	//  objdump): resolves params+0x40 through the
	//  ClearNodePairIfTaggedForUnload helper (@0x629490) under
	//  CommonScriptNode (left set as native), journals
	//  _86B4B0(0x0C), stores the resolved word back, and when
	//  the thread has no saved callstack ref and the resolved
	//  word is zero, journals _86B4B0(0x10) and zeroes
	//  params+0x50. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7E5670(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		uint32_t pair[2] = {0, params[0x40 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);

		node->_86B4B0(0x0C);
		const uint32_t resolved = pair[0];
		params[0x40 / sizeof(uint32_t)] = resolved;

		if (!thread->HasCallStackRef() && resolved == 0)
		{
			node->_86B4B0(0x10);
			params[0x50 / sizeof(uint32_t)] = 0;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E56E0,
	//  objdump): when params+0x50 is zero, probes through
	//  VmCall_7E5490 (above), journals _86B4B0(0x10)
	//  and stores the probe word into params+0x50. Ends with a
	//  tail DecreaseStateMessageCount. Null guards port-side.
	static void State_7E56E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread)
			return;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x50 / sizeof(uint32_t)] == 0)
			{
				int probeOut = 0;
				VmCall_7E5490(thread, &probeOut);
				node->_86B4B0(0x10);
				params[0x50 / sizeof(uint32_t)] = (uint32_t)probeOut;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E5C20,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node;
	//  when args[0] == 0x13 and not disabled, restores this
	//  node as CurrentScriptNode and runs VmCall_7E5BA0
	//  (above). Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences unchecked).
	static void State_7E5C20(ScriptThread* thread, void* args)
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
			VmCall_7E5BA0(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7E5D10,
	//  objdump): when params+0x4C is zero and params+0x50 is
	//  set, runs Helper_7E5C70 (the fog-fire helper above).
	//  Ends with a tail DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7E5D10(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread)
			return;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x4C / sizeof(uint32_t)] == 0 &&
		    node->m_Parameters[0x50 / sizeof(uint32_t)] != 0)
		{
			Helper_7E5C70(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Fog", "Node", false, false);

		//  *(inst+0x60) = @0x7E5520 (objdump @0x7E5D8B).
		inst->SetField60(&Handler_7E5520);

		//  Member registrations in Create @0x7E5D40 (objdump,
		//  verified against the binary; 18 members).
		inst->AddMember(0x837, (char*)"87", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x8dc, (char*)"-1.000000 -1.000000 -1.000000", 0);
		inst->AddMember(0x8dd, (char*)"-1.000000", 0);
		inst->AddMember(0x8de, (char*)"-1.000000", 0);
		inst->AddMember(0x8df, (char*)"-1.000000", 0);
		inst->AddMember(0x8e0, (char*)"-1.000000", 0);
		inst->AddMember(0x8e1, (char*)"false", 0);
		inst->AddMember(0x5b7, (char*)"87", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b5, nullptr, 0);

		//  Method registrations in Create @0x7E5D40 (objdump):
		//  0x13B (thread @7E5520, state @7E55B0), 0x13C
		//  (@7E5520/@7E5670), 0x1A0 (@7E5520/@7E5C20), 0x1D7
		//  (@7E5520/@7E56E0), 0x1E7 (@7E5520/@7E55A0), 0x1FB
		//  (@7E5520/@7E5D10). All 6 method registrations are
		//  ported here.
		inst->AddMethod(0x13b, &Handler_7E5520, &State_7E55B0);
		inst->AddMethod(0x13c, &Handler_7E5520, &State_7E5670);
		inst->AddMethod(0x1a0, &Handler_7E5520, &State_7E5C20);
		inst->AddMethod(0x1d7, &Handler_7E5520, &State_7E56E0);
		inst->AddMethod(0x1e7, &Handler_7E5520, &State_7E55A0);
		inst->AddMethod(0x1fb, &Handler_7E5520, &State_7E5D10);

		//  Local registration in Create @0x7E5D40 (objdump):
		//  (@7E5520, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7E5520, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Fog::Create();
