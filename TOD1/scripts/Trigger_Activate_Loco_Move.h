class Trigger_Activate_Loco_Move : public Scriptbaked
{
public:
	//  Purpose: node word at a byte offset in a node's parameter
	//  block as a Node* (params walks). Null guards are port-side
	//  (native dereferences unchecked; Area_Damage precedent).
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

	//  Purpose: raw parameter word at a byte offset (port-side
	//  null guard; native dereferences unchecked).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (camera_system PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: test HasPropertyId (@0x86A130) for a property id
	//  word on a node, returning ga[0] (Trigger_Activate_Area_Damage
	//  HasPropId_86A130 precedent; port-side null guard).
	static int HasPropId_86A130(Node* node, uint32_t propertyId)
	{
		int ga[2] = {0, (int)propertyId};
		if (node)
			node->HasPropertyId(ga);
		return ga[0];
	}

	//  Purpose: native @0x488290 pool strdup (cdecl (str, 0x2D, 0)
	//  at the Helper_632060 site; master_control_load_ctrl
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

	//  Purpose: element size (dwords) of a GlobalScriptsArray list
	//  type: *(type + 0x24) ([0xA3B8A8]=65, [0xA3BB04]=216).
	static int32_t ListTypeScale(const int typeIndex)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[typeIndex];
		if (!type)
			return 0;
		return *(const int32_t*)((const char*)type + 0x24);
	}

	//  Purpose: element word of a list at index for the given type:
	//  buffer = *(*(list+4)+4), element = *(buffer + scale*index*4).
	static uint32_t ListElemByType(const int typeIndex, const uint32_t listWord, const int index)
	{
		if (!listWord)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid)
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base)
			return 0;
		const int32_t scale = ListTypeScale(typeIndex);
		return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
	}

	//  Purpose: property/pair resolve helper @0x631940 (cdecl
	//  (thread, pair); pair[1] = node, pair[0] = result out word;
	//  objdump-verified in TOD-GOG.exe): sets properties 0x5B3 = 1
	//  and 0x5B4 = 0 on the pair node, then resolves 0x5B4 from the
	//  node's 0x5B5 mode:
	//    0 -> CommonScriptNode params+0x84
	//    1 -> 0
	//    2 -> node->parent->parent
	//    4 -> node->parent->parent->parent
	//    3 / 5 -> name lookup: 0x5B6 property word through tSTRING
	//           PerformOperation(1, {out, "", word}) ([0x9B3356] is
	//           the empty string); a nonzero result requires 0x5B7
	//           to be 0xB. Then FindNode_Impl (@88EB60) of the 0x5B6
	//           name on CurrentScriptNode's scene (mode 3) or on
	//           node->parent (mode 5), stored back into 0x5B4; a
	//           saved callstack ref bails; a nonzero 0x5B4 or a
	//           0x5B7 reading of 0xB/0xE continues, anything else
	//           writes pair[0] = 0 and returns.
	//  Final block: when the node HasProperty("ActionList")
	//  (@86A0E0, [0x9C04D4]) the 0x5B8 list handle is re-read per use
	//  (_86BB80) and cleared (list op 3); every child (+0x44/+0x34)
	//  that HasPropertyId the CacheScriptNode params+0xD4 id and whose
	//  property 1 is 0 or 2 is push_back'ed (list op 9); then, when the
	//  parent HasProperty("Reactivate") ([0x9C04C8]), the parent's
	//  0x5B9 property is copied onto the node. pair[0] = 1 on this path.
	//  tSTRING PerformOperation is the DataType base no-op in the port,
	//  so the op-1 result stays 0 (documented deviation, Helper_632060
	//  precedent). Null guards are port-side.
	static void Thunk_631940(ScriptThread* thread, uint32_t pair[2])
	{
		Node* const node = pair ? (Node*)(uintptr_t)pair[1] : nullptr;
		if (!node)
			return;

		const uint32_t one = 1;
		const uint32_t zero = 0;
		node->CallPropertySetter(0x5B3, &one);
		node->CallPropertySetter(0x5B4, &zero);

		uint32_t mode = 0;
		node->GetScriptEntityPropertyValue(0x5B5, (uint8_t*)&mode);
		if (mode == 0)
		{
			const uint32_t common84 = ParamWord(CommonScriptNode, 0x84);
			node->CallPropertySetter(0x5B4, &common84);
		}
		else if (mode == 1)
		{
			const uint32_t value = 0;
			node->CallPropertySetter(0x5B4, &value);
		}
		else if (mode == 2)
		{
			Node* const parent = node->m_Parent;
			const uint32_t value = (parent && parent->m_Parent)
				? (uint32_t)(uintptr_t)parent->m_Parent : 0;
			node->CallPropertySetter(0x5B4, &value);
		}
		else if (mode == 4)
		{
			Node* const parent = node->m_Parent;
			Node* const grand = parent ? parent->m_Parent : nullptr;
			const uint32_t value = grand ? (uint32_t)(uintptr_t)grand->m_Parent : 0;
			node->CallPropertySetter(0x5B4, &value);
		}
		else if (mode == 3 || mode == 5)
		{
			uint32_t nameWord = 0;
			node->GetScriptEntityPropertyValue(0x5B6, (uint8_t*)&nameWord);
			node->_86BB80(0x5B6, &nameWord);

			//  tSTRING PerformOperation(1) on {out, "", nameWord}:
			//  the port's StringType inherits the base no-op, so
			//  eq[0] stays 0 (documented deviation).
			int eq[3] = {0, (int)(uintptr_t)"", (int)nameWord};
			if (tSTRING)
				tSTRING->PerformOperation(1, eq);
			const int eqResult = eq[0];

			uint32_t prop5B7 = 0;
			node->GetScriptEntityPropertyValue(0x5B7, (uint8_t*)&prop5B7);
			if (eqResult != 0 && prop5B7 != 0xB)
			{
				pair[0] = 0;
				return;
			}

			Node* findRoot = nullptr;
			if (mode == 5)
			{
				findRoot = node->m_Parent;
			}
			else
			{
				Node* const current = ScriptThread::CurrentScriptNode;
				findRoot = current ? (Node*)current->GetScene() : nullptr;
			}

			uint32_t nameWord2 = 0;
			node->GetScriptEntityPropertyValue(0x5B6, (uint8_t*)&nameWord2);
			node->_86BB80(0x5B6, &nameWord2);
			int findArgs[2] = {0, (int)nameWord2};
			if (findRoot)
				findRoot->FindNode_Impl(findArgs);
			const uint32_t found = (uint32_t)findArgs[0];
			node->CallPropertySetter(0x5B4, &found);
			if (thread && thread->HasCallStackRef())
				return;

			uint32_t prop5B4 = 0;
			node->GetScriptEntityPropertyValue(0x5B4, (uint8_t*)&prop5B4);
			if (prop5B4 != 0)
				goto FINAL;

			uint32_t first5B7 = 0;
			uint32_t second5B7 = 0;
			node->GetScriptEntityPropertyValue(0x5B7, (uint8_t*)&first5B7);
			node->GetScriptEntityPropertyValue(0x5B7, (uint8_t*)&second5B7);
			if (first5B7 != 0xB && second5B7 != 0xE)
			{
				pair[0] = 0;
				return;
			}
		}

	FINAL:
		{
			int hasActionList[2] = {0, (int)(uintptr_t)"ActionList"};
			node->HasProperty(hasActionList);
			if (hasActionList[0] != 0)
			{
				DataType* const listType = (DataType*)GlobalScriptsArray[65];

				uint32_t handle = 0;
				node->GetScriptEntityPropertyValue(0x5B8, (uint8_t*)&handle);
				node->_86BB80(0x5B8, &handle);
				if (listType)
				{
					//  Repo op 3 convention: p[0] holds the address of
					//  the list-handle word.
					int* clearArgs[1] = {(int*)&handle};
					listType->PerformOperation(3, clearArgs);   //  clear
				}

				const uint32_t elementId = ParamWord(CacheScriptNode, 0xD4);
				for (Node* child = (Node*)node->GetFirstChild(); child != nullptr;
				     child = (Node*)child->GetNextSibling())
				{
					if (HasPropId_86A130(child, elementId) == 0)
						continue;
					uint32_t polled = 0;
					PollWord_869E80(child, 1, polled);
					if (polled != 0)
					{
						PollWord_869E80(child, 1, polled);
						if (polled != 2)
							continue;
					}
					uint32_t pushHandle = 0;
					node->GetScriptEntityPropertyValue(0x5B8, (uint8_t*)&pushHandle);
					node->_86BB80(0x5B8, &pushHandle);
					if (!listType)
						continue;
					//  Repo op 9 convention: handle pointer at p[1].
					int pushArgs[2] = {(int)(uintptr_t)child, (int)&pushHandle};
					listType->PerformOperation(9, pushArgs);   //  push_back
				}

				Node* const parent = node->m_Parent;
				int hasReactivate[2] = {0, (int)(uintptr_t)"Reactivate"};
				if (parent)
					parent->HasProperty(hasReactivate);
				if (hasReactivate[0] != 0)
				{
					uint32_t prop5B9 = 0;
					if (parent)
						parent->GetScriptEntityPropertyValue(0x5B9, (uint8_t*)&prop5B9);
					node->CallPropertySetter(0x5B9, &prop5B9);
				}
			}
		}
		pair[0] = 1;
	}

	//  Purpose: name-resolve pair helper @0x632060 (cdecl
	//  (thread, pair); pair[1] = node): reads the raw node+0x44
	//  word of pair[1], pools its name (@488290), runs tSTRING
	//  PerformOperation 8/7 on the name word and, when the index
	//  result exceeds 10, operations 10/1 (the latter against
	//  the "actionsound" literal); when the operation-10 word is
	//  nonzero it calls CallPropertySetter(0x5BA, {0, node+0x44
	//  word}) on pair[1]. Always writes pair[0] = 1 and frees the
	//  pooled name (@4778D0) on exit. Structural port: tSTRING
	//  PerformOperation is the DataType base no-op in the port,
	//  so the buffers stay zero-initialized and the 0x5BA setter
	//  is not reached here (documented deviation,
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

	//  Purpose: VM probe @0x7E70C0 (cdecl (thread, int* out);
	//  called by State_7E71E0/State_7E7380): saves
	//  CurrentScriptNode into pair[1], switches CurrentScriptNode to
	//  CommonTriggerScriptNode and runs Thunk_631940 on the pair.
	//  When pair[0] comes back nonzero it re-enters with
	//  Helper_632060 on the same pair. Finally writes 1 to *out when
	//  pair[0] is nonzero, else 0. Null guards are port-side.
	static void Probe_7E70C0(ScriptThread* thread, int* out)
	{
		if (!thread || !out)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Thunk_631940(thread, pair);
		if (pair[0] != 0)
		{
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			Helper_632060(thread, pair);
		}
		*out = pair[0] != 0 ? 1 : 0;
	}

	//  Purpose: property/name resolve helper @0x631E90 (cdecl
	//  (thread, pair); pair[0] = node, objdump-verified in
	//  TOD-GOG.exe): reads property 0x5BA on pair[0]; when nonzero
	//  re-reads it and sends script -5 with that word to the
	//  CacheScriptNode params+0x254 node's params+0x3C node (bails on
	//  a saved callstack ref). Then, when pair[0] HasProperty
	//  ("APBonus", @86A0E0) and property 0x5BC reads positive,
	//  triggers global script 0x127 on the CacheScriptNode
	//  params+0x268 node's params+0x20 node with the 0x5BC word as its
	//  single argument. Null guards are port-side.
	static void Thunk_631E90(ScriptThread* thread, uint32_t* pair)
	{
		Node* const pairNode = pair ? (Node*)(uintptr_t)pair[0] : nullptr;
		if (!pairNode)
			return;

		uint32_t word5BA = 0;
		pairNode->GetScriptEntityPropertyValue(0x5BA, (uint8_t*)&word5BA);
		if (word5BA != 0)
		{
			Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C);
			uint32_t arg = 0;
			pairNode->GetScriptEntityPropertyValue(0x5BA, (uint8_t*)&arg);
			SendScript(target, -5, &arg);
			if (thread && thread->HasCallStackRef())
				return;
		}

		int hasAPBonus[2] = {0, (int)(uintptr_t)"APBonus"};
		pairNode->HasProperty(hasAPBonus);
		if (hasAPBonus[0] == 0)
			return;

		uint32_t word5BC = 0;
		pairNode->GetScriptEntityPropertyValue(0x5BC, (uint8_t*)&word5BC);
		if (word5BC == 0)
			return;
		pairNode->GetScriptEntityPropertyValue(0x5BC, (uint8_t*)&word5BC);
		if ((int)word5BC <= 0)
			return;

		Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
		uint32_t arg = 0;
		pairNode->GetScriptEntityPropertyValue(0x5BC, (uint8_t*)&arg);
		if (target)
			target->TriggerGlobalScript(0x127, &arg);
	}

	//  Purpose: script-event dispatch helper @0x7E73C0 (cdecl
	//  (thread, 0); called by VmCall_7E7540 first): switches on this
	//  node's params+0x04 word.
	//    0x80: sends -8 with an out buffer to
	//      Common84->params+0x8C; zero reply returns. Reads that
	//      node's params+0x20 (mode20). When mode20 == 4, journals 6
	//      on Common84->params+0x48 and triggers global 0x26F on
	//      element 2 of its params+0x28 list(65) (a saved callstack
	//      ref returns). Then sends -0xC with {mode20} to
	//      Common84->0x8C; a saved ref or a zero params+0x14 word
	//      returns; journals 4 on Common84->0x8C and assigns
	//      list216[*struct(params+0x14)] [mode20] = 0 (list op 0xB
	//      with {&index, &value, &list}). 
	//    0x77: sends -6 with {params+0x10} to Common84->0x8C.
	//  Other modes return. Null guards are port-side.
	static void Helper_7E73C0(ScriptThread* thread, int)
	{
		if (!thread)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		const uint32_t mode = params[4 / sizeof(uint32_t)];
		if (mode == 0x77)
		{
			uint32_t value = ParamWord(node, 0x10);
			SendScript(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x8C), -6, &value);
			return;
		}
		if (mode != 0x80)
			return;

		Node* const common84_8C = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x8C);
		uint32_t reply = 0;
		SendScript(common84_8C, -8, &reply);
		if (reply == 0)
			return;

		const uint32_t mode20 = ParamWord(common84_8C, 0x20);
		if (mode20 == 4)
		{
			Node* const params48 = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48);
			if (params48)
				params48->_86B4B0(6);
			Node* const elemNode = (Node*)(uintptr_t)ListElemByType(
				65, ParamWord(params48, 0x28), 2);
			if (elemNode)
				elemNode->TriggerGlobalScript(0x26F, nullptr);
			if (thread->HasCallStackRef())
				return;
		}

		uint32_t buf[1] = { mode20 };
		SendScript(common84_8C, -0xC, buf);
		if (thread->HasCallStackRef())
			return;
		if (ParamWord(node, 0x14) == 0)
			return;

		const uint32_t structWord = ParamWord(common84_8C, 0x14);
		if (common84_8C)
			common84_8C->_86B4B0(4);

		DataType* const list216 = (DataType*)GlobalScriptsArray[216];
		uint32_t index = mode20;
		uint32_t value = 0;
		uint32_t listWord = structWord ? *(const uint32_t*)(uintptr_t)structWord : 0;
		int* pp[3] = {(int*)&index, (int*)&value, (int*)&listWord};
		if (list216)
			list216->PerformOperation(0xB, pp);
	}

	//  Purpose: VM wake helper @0x7E7540 (cdecl (thread, 0);
	//  called by Helper_7E7610 and State_7E75C0 after restoring this
	//  node as CurrentScriptNode): runs Helper_7E73C0 (event
	//  dispatch) and bails on a saved callstack ref. Switches
	//  CurrentScriptNode to CommonTriggerScriptNode and runs
	//  Thunk_631E90 on pair {node}, bailing on a saved ref. Then
	//  polls property 0x5B9 on the node's parent (+0x40): zero
	//  returns; nonzero journals _86B4B0(0xB) and clears
	//  params+0x30. Null guards are port-side.
	static void VmCall_7E7540(ScriptThread* thread, int)
	{
		if (!thread)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		Helper_7E73C0(thread, 0);
		if (thread->HasCallStackRef())
			return;

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Thunk_631E90(thread, pair);
		if (thread->HasCallStackRef())
			return;

		Node* const parent = node->m_Parent;
		uint32_t out5B9 = 0;
		if (parent)
			parent->GetScriptEntityPropertyValue(0x5B9, (uint8_t*)&out5B9);
		if (out5B9 == 0)
			return;
		node->_86B4B0(0xB);
		params[0x30 / sizeof(uint32_t)] = 0;
	}

	//  Purpose: property resolve helper @0x631F90 (cdecl
	//  (thread, pair); pair[0] = node, objdump-verified in
	//  TOD-GOG.exe): sets property 0x5BE = 1 on pair[0] and,
	//  when its 0x5B5 property reads 1, copies the node's parent
	//  (+0x40) property 0x5BF into the node's 0x5B4 property.
	//  pair[1] is not touched. Null guards are port-side.
	static void VmPair_631F90(ScriptThread*, uint32_t* pair)
	{
		Node* const pairNode = pair ? (Node*)(uintptr_t)pair[0] : nullptr;
		if (!pairNode)
			return;
		const uint32_t one = 1;
		pairNode->CallPropertySetter(0x5BE, &one);

		uint32_t mode = 0;
		pairNode->GetScriptEntityPropertyValue(0x5B5, (uint8_t*)&mode);
		if (mode == 1)
		{
			Node* const parent = pairNode->m_Parent;
			uint32_t parentWord = 0;
			if (parent)
				parent->GetScriptEntityPropertyValue(0x5BF, (uint8_t*)&parentWord);
			pairNode->CallPropertySetter(0x5B4, &parentWord);
		}
	}

	//  Purpose: loco-fire helper @0x7E7610 (cdecl (thread, 0);
	//  called by State_7E76B0): probes this node through
	//  VmPair_631F90 (pair[0] = this node)
	//  under CommonTriggerScriptNode and bails plain on a saved
	//  callstack ref. When this node's params+0x1C float is
	//  positive, sends -6 with buffer {node, 0x13,
	//  params+0x1C float} (@0x869E60) to the Cache
	//  params+0x254 node's params+0x50 node and leaves
	//  CurrentScriptNode at CommonTrigger (native); otherwise
	//  restores this node and runs the VmCall_7E7540 wake helper.
	//  Plain ret on every path (no DecreaseStateMessageCount
	//  here; the caller owns the tail). Null guards are
	//  port-side (native dereferences unchecked).
	static void Helper_7E7610(ScriptThread* thread, int)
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

		const float value1C = *(const float*)&params[0x1C / sizeof(uint32_t)];
		if (value1C > 0.0f)
		{
			uint32_t buf[3] = {
				(uint32_t)(uintptr_t)node,
				0x13,
				*(const uint32_t*)&value1C,
			};
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			SendScript(target, -6, buf);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			VmCall_7E7540(thread, 0);
		}
	}

	//  Purpose: park thread handler @0x7E7150 (field_60; thread
	//  handler for all six methods): AdjustStackSize(1) on
	//  state 0, states 1/2 gate pop(2) with a one-slot decrement
	//  on the pop paths, then the park epilogue (state 1,
	//  Sleeping set / SleepRealTime clear, GetSceneTime,
	//  deadline -1); default pops (objdump shape identical to
	//  Combo Handler_7DF670).
	static void Handler_7E7150(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x7E71D0,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7E71D0(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7E71E0,
	//  objdump): probes through Probe_7E70C0;
	//  a nonzero probe ends the state. Otherwise journals
	//  _86B4B0(8) clearing params+0x24, then zeroes local slot
	//  0 unless the Cache params+0x254 node's params+0x90 word
	//  is zero AND this node IsDisabled (@0x88C8D0) reports
	//  true (the native store-0 paths), and journals
	//  _86B4B0(0xC) clearing params+0x34. Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7E71E0(ScriptThread* thread, void*)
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
		Probe_7E70C0(thread, &probeOut);
		if (probeOut != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(8);
		params[0x24 / sizeof(uint32_t)] = 0;

		Node* cache254 = ParamNode(CacheScriptNode, 0x254);
		const uint32_t chain90 = (cache254 && cache254->m_Parameters)
			? cache254->m_Parameters[0x90 / sizeof(uint32_t)]
			: 0;
		bool zeroSlot = true;
		if (chain90 == 0)
		{
			bool disabled = false;
			node->IsDisabled(&disabled);
			zeroSlot = !disabled;
		}
		if (zeroSlot)
			thread->CurrentLocalSlot(0) = 0;

		node->_86B4B0(0xC);
		params[0x34 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7E72A0,
	//  objdump): runs params+0x24/+0x28/+0x2C nodes through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode, journaling _86B4B0(8/9/0xA) on this
	//  node before each store-back and bailing to the
	//  DecreaseStateMessageCount tail on a saved callstack ref
	//  after the first two stores; a zero first result also
	//  journals _86B4B0(0xC) and clears params+0x34. Leaves
	//  CurrentScriptNode at CommonScriptNode (native).
	//  Null guards are port-side.
	static void State_7E72A0(ScriptThread* thread, void*)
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

		uint32_t result = clearPair(0x24);
		node->_86B4B0(8);
		params[0x24 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0xC);
			params[0x34 / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x28);
		node->_86B4B0(9);
		params[0x28 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x2C);
		node->_86B4B0(0xA);
		params[0x2C / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7E7380,
	//  objdump): when params+0x34 is zero, probes through
	//  Probe_7E70C0, journals _86B4B0(0xC) and
	//  stores the probe word into params+0x34. Ends with a
	//  tail DecreaseStateMessageCount. Null guards are
	//  port-side.
	static void State_7E7380(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x34 / sizeof(uint32_t)] == 0)
			{
				int probeOut = 0;
				Probe_7E70C0(thread, &probeOut);
				node->_86B4B0(0xC);
				params[0x34 / sizeof(uint32_t)] = (uint32_t)probeOut;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7E75C0,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node;
	//  when args[0] == 0x13 and not disabled, restores this
	//  node as CurrentScriptNode and runs VmCall_7E7540 (the
	//  wake helper). Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences
	//  unchecked).
	static void State_7E75C0(ScriptThread* thread, void* args)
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
			VmCall_7E7540(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7E76B0,
	//  objdump): when params+0x30 is zero and params+0x34 is
	//  set, runs Helper_7E7610 (loco fire). Ends with
	//  DecreaseStateMessageCount (tail jmp @0x48CD50).
	static void State_7E76B0(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0x30 / sizeof(uint32_t)] == 0 &&
			    params[0x34 / sizeof(uint32_t)] != 0)
				Helper_7E7610(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Loco_Move", "Node", false, false);

		//  *(inst+0x60) = @0x7E7150 (objdump @0x7E772B).
		inst->SetField60(&Handler_7E7150);

		//  Member registrations in Create @0x7E76E0 (objdump,
		//  verified against the binary; 14 members).
		inst->AddMember(0x5b7, (char*)"119", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x5b6, (char*)"", 0);
		inst->AddMember(0x8d0, (char*)"0", 0);
		inst->AddMember(0x8d1, (char*)"false", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b5, (char*)"0", 0);

		//  Method registrations in Create @0x7E76E0 (objdump):
		//  0x13B (@7E7150/@7E71E0), 0x13C (@7E7150/@7E72A0),
		//  0x1A0 (@7E7150/@7E75C0), 0x1D7 (@7E7150/@7E7380),
		//  0x1E7 (@7E7150/@7E71D0), 0x1FB (@7E7150/@7E76B0).
		//  All 6 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_7E7150, &State_7E71E0);
		inst->AddMethod(0x13c, &Handler_7E7150, &State_7E72A0);
		inst->AddMethod(0x1a0, &Handler_7E7150, &State_7E75C0);
		inst->AddMethod(0x1d7, &Handler_7E7150, &State_7E7380);
		inst->AddMethod(0x1e7, &Handler_7E7150, &State_7E71D0);
		inst->AddMethod(0x1fb, &Handler_7E7150, &State_7E76B0);

		//  Local registration in Create (objdump @0x7E78A3):
		//  (@7E7150, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7E7150, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Loco_Move::Create();
