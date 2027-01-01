class Trigger_Activate_Camera : public Scriptbaked
{
public:
	//  Purpose: read a Node* stored at a node's parameters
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

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (camera_system PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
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

	//  Purpose: AddScriptProperty (@0x869EA0) storing one word on
	//  a node (camera_basic_ai AddProp869EA0 precedent; port-side
	//  null guards).
	static void AddProp869EA0(Node* node, int propertyIndex, uint32_t value)
	{
		if (node && node->m_ScriptEntity)
			node->AddScriptPropertyWord(propertyIndex, (const uint32_t)value);
	}

	//  Purpose: raw list(entity) reads for the params+0xD4 list in
	//  Helper_7DBFE0 (Trigger_Activate_Area_Damage EntityListCount
	//  precedent): count = [storage+8] / elemSizeDwords
	//  (GlobalScriptsArray[65] type +0x24), buffer =
	//  [[storage+4]+4]. Null/empty storage reads as count 0.
	static int ListCount_7DBFE0(uint32_t storageWord)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[65];
		const int elemSize = type ? *(const int*)((const char*)type + 0x24) : 0;
		if (!storageWord || storageWord < 0x1000000 || elemSize == 0)
			return 0;
		const auto* list = (const std::vector<char>*)(uintptr_t)storageWord;
		return (int)(list->size() / ((size_t)elemSize * 4));
	}

	static uint32_t ListElem_7DBFE0(uint32_t storageWord, int index)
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

	//  Purpose: VM pair helper @0x62E140 (Lever_Root Helper_62E140,
	//  objdump-verified there): set the target node's Disable bit
	//  (SetFlags((flags & 0xFFE) | 1)) unless the target is the
	//  current-node params+0x84 word, params+0x88 is set, or the
	//  target is null. Operates on *targetSlot as a Node*.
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

	//  Purpose: VM pair helper @0x62E110 (barrel_respawn_manager
	//  Helper_62E110, objdump-verified there): clear the target
	//  node's Disable bit (SetFlags(flags & 0xFFE)) unless the
	//  CommonScriptNode params+0x88 word is set. Operates on
	//  *targetSlot as a Node*; CurrentScriptNode must already be
	//  CommonScriptNode (callers set it, as native).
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

	//  Purpose: property resolve helper @0x631F90 (cdecl
	//  (thread, pair); pair[0] = node, objdump-verified in
	//  TOD-GOG.exe where the slot thunk target body sits at the
	//  thunk VA itself): sets property 0x5BE = 1 on pair[0] and,
	//  when its 0x5B5 property reads 1, copies the node's parent
	//  (+0x40) property 0x5BF into the node's 0x5B4 property.
	//  pair[1] is not touched. Null guards are port-side.
	static void Thunk_631F90(ScriptThread*, uint32_t* pair)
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
					// the list-handle word (camera_sound_ctrl
					// EntityListClear precedent).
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
	//  (thread, pair); pair[1] = node, called by Helper_7DBFE0):
	//  reads the raw node+0x44 word of pair[1], pools its name
	//  (@488290), runs tSTRING PerformOperation 8/7 on the name
	//  word and, when the index result exceeds 10, operations
	//  10/1 (the latter against the "actionsound" literal at
	//  [0x9C04E8]); when the operation-10 word is nonzero it
	//  calls CallPropertySetter(0x5BA, {0, node+0x44 word}) on
	//  pair[1]. Always writes pair[0] = 1 and frees the pooled
	//  name (@4778D0) on exit. Structural port: tSTRING
	//  PerformOperation is the DataType base no-op in the port,
	//  so the buffers stay zero-initialized and the 0x5BA setter
	//  is not reached here (documented deviation); the gates,
	//  journals and pair[0] = 1 store are faithful.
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

	//  Purpose: script-local camera-reset helper @0x7DBB60
	//  (cdecl (thread, 0); called by State_7DBF20 and by
	//  Handler_7DC8F0's final block): sends script -27 (0xE5
	//  negated) to the CacheScriptNode params+0x254 node's
	//  params+0x3C node; bails on a saved callstack ref. Sets
	//  bone-control on the CommonScriptNode params+0x84 node's
	//  params+0x50 node from (current params+0xEC != 0) via
	//  Character::SetIsBoneControl (@50B410); polls property 4
	//  on that node's params+0x58 node and, when zero, triggers
	//  global script 0x295 on the CacheScriptNode params+0x264
	//  node's params+0x10 node. Then journals _86B4B0(0x48) on
	//  the Cache254->params+0x2C node and sets its params+0x140
	//  to 1; triggers 0x296 on the CacheScriptNode
	//  params+0x268 node's params+0x20 node; reads the
	//  Cache254->2C node's params+0x168 word (bails when zero),
	//  triggers 0x297 on the 264->0x10 node; when the
	//  ControlSetup node word at the 2C node's params+0x18
	//  reports the params+0x94 control down (@925880
	//  IsControlDown_Impl), triggers 0x298 on the 0x168 word
	//  node; finally sends script -32 to the
	//  Common84 node's params+0x48 node. Every step is gated
	//  on the saved callstack ref. Null guards are port-side.
	static void Helper_7DBB60(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;

		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C), -27, nullptr);
		if (thread->HasCallStackRef())
			return;

		Node* common84 = ParamNode(CommonScriptNode, 0x84);
		Node* boneNode = ParamNode(common84, 0x50);
		if (boneNode)
			((Character*)boneNode)->SetIsBoneControl(params[0xEC / sizeof(uint32_t)] != 0);

		uint32_t poll4 = 0;
		PollWord_869E80(ParamNode(common84, 0x58), 4, poll4);
		if (poll4 == 0)
		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
			if (target)
				target->TriggerGlobalScript(0x295, nullptr);
			if (thread->HasCallStackRef())
				return;
		}

		Node* node2C = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2C);
		if (node2C)
		{
			node2C->_86B4B0(0x48);
			if (node2C->m_Parameters)
				node2C->m_Parameters[0x140 / sizeof(uint32_t)] = 1;
		}

		Node* target268 = ParamNode(ParamNode(CacheScriptNode, 0x268), 0x20);
		if (target268)
			target268->TriggerGlobalScript(0x296, nullptr);
		if (thread->HasCallStackRef())
			return;

		const uint32_t word168 = ParamWord(node2C, 0x168);
		if (word168 == 0)
			return;

		Node* target264 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
		if (target264)
			target264->TriggerGlobalScript(0x297, nullptr);
		if (thread->HasCallStackRef())
			return;

		//  ControlSetup poll (@925880 IsControlDown_Impl(float),
		//  private in ControlSetup.h): reached through the
		//  2C node's params+0x18 word with the params+0x94 float
		//  as the control id. Modelled via the asm-label member
		//  declaration below (master_control IsControlDown
		//  precedent); a null setup word reads as not-down.
		bool controlDown = false;
		{
			Node* setupNode = ParamNode(node2C, 0x18);
			if (setupNode)
			{
				const uint32_t controlWord = ParamWord(node2C, 0x94);
				const float controlId = *(const float*)&controlWord;
				controlDown = IsControlDown_Impl_925880(setupNode, controlId);
			}
		}
		if (!controlDown)
			return;

		Node* word168Node = (Node*)(uintptr_t)word168;
		word168Node->TriggerGlobalScript(0x298, nullptr);
		if (thread->HasCallStackRef())
			return;

		SendScript(ParamNode(common84, 0x48), -32, nullptr);
	}

	//  Purpose: asm-label binding for ControlSetup::IsControlDown_Impl
	//  (@925880, private): the mangled-name member declaration routes
	//  the call to the port's IsControlDown_Impl implementation
	//  (master_control.h IsControlDown_610000 precedent); the static
	//  wrapper forwards a setup word and control id to it.
	bool IsControlDown_Impl(float controlId) const
		asm("_ZNK12ControlSetup18IsControlDown_ImplEf");

	static bool IsControlDown_Impl_925880(const void* setup, float controlId)
	{
		if (!setup)
			return false;
		return ((const Trigger_Activate_Camera*)setup)->
			IsControlDown_Impl(controlId);
	}

	//  Purpose: script-local sprite reset helper @0x7DB690
	//  (cdecl (thread, 0); called twice by Handler_7DC8F0):
	//  bails unless both CacheScriptNode params+0x2F8 and
	//  +0x2FC nodes exist. When the current params+0x98 word is
	//  nonzero: sends script -5 to the Cache264 node, zeroes
	//  the 2F8 node position and sets the 2FC node position to
	//  {800, 0, 510, 0}, triggers 0x292 on both sprite nodes,
	//  CallPropertySetter(0x28, 1.0f) on both ([0x9B33EC]),
	//  then Helper_62E110 on 2FC and 2F8 under
	//  CommonScriptNode (gated after the first). When
	//  params+0x98 is zero: sends script -7 with buf {1} to the
	//  Cache264 node and triggers 0x293 on both sprite nodes.
	//  Gates on the saved callstack ref between steps.
	static void Helper_7DB690(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;

		Node* sprite2F8 = ParamNode(CacheScriptNode, 0x2F8);
		Node* sprite2FC = ParamNode(CacheScriptNode, 0x2FC);
		if (!sprite2F8 || !sprite2FC)
			return;

		Node* node264 = ParamNode(CacheScriptNode, 0x264);
		if (params[0x98 / sizeof(uint32_t)] != 0)
		{
			SendScript(node264, -5, nullptr);
			if (thread->HasCallStackRef())
				return;

			sprite2F8->SetPos(Vector4f(0.0f, 0.0f, 0.0f, 0.0f));
			sprite2FC->SetPos(Vector4f(800.0f, 0.0f, 510.0f, 0.0f));

			sprite2F8->TriggerGlobalScript(0x292, nullptr);
			if (thread->HasCallStackRef())
				return;
			sprite2FC->TriggerGlobalScript(0x292, nullptr);
			if (thread->HasCallStackRef())
				return;

			const float one = 1.0f;
			sprite2FC->CallPropertySetter(0x28, &one);
			sprite2F8->CallPropertySetter(0x28, &one);

			int targetWord = (int)(uintptr_t)sprite2FC;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &targetWord);
			if (thread->HasCallStackRef())
				return;

			targetWord = (int)(uintptr_t)sprite2F8;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &targetWord);
			return;
		}

		uint32_t buf[1] = {1};
		SendScript(node264, -7, buf);
		if (thread->HasCallStackRef())
			return;
		sprite2F8->TriggerGlobalScript(0x293, nullptr);
		if (thread->HasCallStackRef())
			return;
		sprite2FC->TriggerGlobalScript(0x293, nullptr);
	}

	//  Purpose: script-local camera/Cache helper @0x7DC3C0 (cdecl
	//  (thread, 0); objdump + REA pseudocode verified in TOD-GOG.exe):
	//  allocates one s_GenericRes slot (GlobalScriptsArray[255]
	//  ReturnNew @87AE70, freed @87AE10 at exit) and sends script -26
	//  to the Cache254 node's params+0x3C node (bails on a saved
	//  callstack ref). Then, on params+0xBC == CommonScriptNode
	//  params+0x84: polls property 5 (@869E80) on Cache264->0x10 and
	//  triggers 0x28D on the polled node; sends -9 {0} to Cache254->0x40;
	//  journals 0x1D and clears params+0x94; sends -15 to Cache254; and
	//  sends -17 {current, 0} to Cache254. Otherwise: when params+0xA0
	//  sends -9 {1} to Cache254->0x40; when params+0x94 sends
	//  -18 {current} to Cache254, journals 0x33 and stores Cache254 into
	//  Cache254->0x30's params+0xDC, else TriggerScript(0x53, 0xAB,
	//  {0}) on Cache254->0x30; then when params+0x9C sends -17
	//  {current, 1} to Cache254 and sweeps the list(list(s_genericres))
	//  at Cache254->0x40 params+0x14 (journal 4 per pass; element count
	//  and base via the raw storage walk of character_sound_ctrl
	//  State_5EACD0, [403] stride / [336] count), cloning each element
	//  into the slot (Delete+Clone @87AE10/@87AD80); when slot[0] is not
	//  disabled, triggers 0x291 on its 0x372 property node and bails out
	//  of the sweep on a saved ref; else sends -17 {current, 0}.
	//  Documented deviation: the native keeps the sweep index in the
	//  second word of the slot (which Clone overwrites); the port keeps
	//  it in a separate local. Null guards are port-side.
	static void Helper_7DC3C0(ScriptThread* thread, int)
	{
		if (!thread)
			return;
		Node* const current = ScriptThread::CurrentScriptNode;
		if (!current || !current->m_Parameters)
			return;
		uint32_t* const params = current->m_Parameters;

		DataType* const genericType = (DataType*)GlobalScriptsArray[255];
		uint32_t slot[2] = {0, 0};
		int counter = -1;
		if (genericType)
			genericType->ReturnNew(slot);

		{
			Node* const node254 = ParamNode(CacheScriptNode, 0x254);
			SendScript(ParamNode(node254, 0x3C), -26, nullptr);

			if (!thread->HasCallStackRef())
			{
				if (params[0xBC / sizeof(uint32_t)] == ParamWord(CommonScriptNode, 0x84))
				{
					uint32_t poll5 = 0;
					PollWord_869E80(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10), 5, poll5);
					if (Node* const polled = (Node*)(uintptr_t)poll5)
						polled->TriggerGlobalScript(0x28D, nullptr);
					if (thread->HasCallStackRef())
						goto DONE;

					{
						uint32_t arg = 0;
						SendScript(ParamNode(node254, 0x40), -9, &arg);
					}
					if (thread->HasCallStackRef())
						goto DONE;

					current->_86B4B0(0x1D);
					params[0x94 / sizeof(uint32_t)] = 0;
					SendScript(node254, -15, nullptr);
					if (thread->HasCallStackRef())
						goto DONE;

					{
						uint32_t args[2] = {(uint32_t)(uintptr_t)current, 0};
						SendScript(node254, -17, args);
					}
				}
				else
				{
					if (params[0xA0 / sizeof(uint32_t)] != 0)
					{
						uint32_t arg = 1;
						SendScript(ParamNode(node254, 0x40), -9, &arg);
						if (thread->HasCallStackRef())
							goto DONE;
					}

					if (params[0x94 / sizeof(uint32_t)] != 0)
					{
						uint32_t arg = (uint32_t)(uintptr_t)current;
						SendScript(node254, -18, &arg);
						if (thread->HasCallStackRef())
							goto DONE;

						Node* const node30 = ParamNode(node254, 0x30);
						if (node30)
						{
							node30->_86B4B0(0x33);
							if (node30->m_Parameters)
								node30->m_Parameters[0xDC / sizeof(uint32_t)] =
									(uint32_t)(uintptr_t)node254;
						}
					}
					else
					{
						Node* const node30 = ParamNode(node254, 0x30);
						if (node30)
						{
							//  Native passes {0} (the params+0x10 word is
							//  stored just below the argument block).
							uint32_t arg = 0;
							node30->TriggerScript(0x53, 0xAB, (const uint8_t*)&arg);
						}
						if (thread->HasCallStackRef())
							goto DONE;
					}

					if (params[0x9C / sizeof(uint32_t)] != 0)
					{
						{
							uint32_t args[2] = {(uint32_t)(uintptr_t)current, 1};
							SendScript(node254, -17, args);
						}
						if (thread->HasCallStackRef())
							goto DONE;

						for (;;)
						{
							Node* const listNode = ParamNode(CacheScriptNode, 0x254);
							Node* const node40 = ParamNode(listNode, 0x40);
							if (node40)
								node40->_86B4B0(4);
							++counter;

							int count = 0;
							uint32_t elemBase = 0;
							int scale336 = 0;
							{
								const uint32_t listWord = ParamWord(node40, 0x14);
								DataType* const outerType = (DataType*)GlobalScriptsArray[403];
								DataType* const innerType = (DataType*)GlobalScriptsArray[336];
								const int scale403 = outerType
									? *(const int*)((const char*)outerType + 0x24) : 0;
								scale336 = innerType
									? *(const int*)((const char*)innerType + 0x24) : 0;
								if (listWord && scale336 != 0)
								{
									const uint32_t midWord =
										*(const uint32_t*)(uintptr_t)(listWord + 4);
									const uint32_t strideWord = midWord
										? *(const uint32_t*)(uintptr_t)(midWord + 4 + (uint32_t)scale403 * 4)
										: 0;
									if (strideWord)
									{
										count = (int)(*(const uint32_t*)(uintptr_t)(strideWord + 8)) / scale336;
										elemBase = *(const uint32_t*)(uintptr_t)(strideWord + 4);
									}
								}
							}
							if (!(counter < count))
								break;

							if (genericType)
							{
								genericType->Delete((char*)slot);
								genericType->Clone(
									(const int*)(uintptr_t)(elemBase + (uint32_t)(scale336 * counter) * 4),
									(int*)slot);
							}

							Node* const slotNode = (Node*)(uintptr_t)slot[0];
							int disabled = 0;
							if (slotNode)
								slotNode->IsDisabled((bool*)&disabled);
							if (disabled == 0)
							{
								uint32_t prop372 = 0;
								if (slotNode)
									slotNode->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372);
								if (Node* const propNode = (Node*)(uintptr_t)prop372)
									propNode->TriggerGlobalScript(0x291, nullptr);
								if (thread->HasCallStackRef())
									break;
							}
						}
					}
					else
					{
						uint32_t args[2] = {(uint32_t)(uintptr_t)current, 0};
						SendScript(node254, -17, args);
					}
				}
			}
		}

	DONE:
		if (genericType)
			genericType->Delete((char*)slot);
	}

	//  Purpose: script-local angle helper @0x7DB910 (cdecl
	//  (thread, outFloat); objdump-verified in TOD-GOG.exe): takes
	//  the world position (@88CA80) of the current node's params+0xBC
	//  node, converts the params+0x34 vector into world space through
	//  the params+0x30 node (@88C900 ConvertToWorldSpace), forms the
	//  delta and its length, then computes a signed angle:
	//    len = |delta|
	//    len = len / sqrt(len*len + 1.0)        ([0x9B33EC] = 1.0)
	//    k   = (acos(len) / params+0x80) * params+0x84   (@465C80
	//          acos leaf, modelled as acosf)
	//    s1  = sin(pi/2 - k), s2 = sin(k)        (@465AA0 sin leaf,
	//          modelled as sinf; pi/2 = [0x9BE5A8])
	//    *outFloat = (params+0x84 > params+0x80) ? -(s1/s2) : s1/s2
	//  A saved callstack ref returns before *outFloat is written.
	//  Null guards are port-side.
	static void Helper_7DB910(ScriptThread* thread, float* outFloat)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		auto paramF = [&](int byteOffset) -> float
		{
			return *reinterpret_cast<const float*>(&node->m_Parameters[byteOffset / sizeof(uint32_t)]);
		};

		Vector4f worldPos;
		if (Node* bcNode = ParamNode(node, 0xBC))
			bcNode->GetWorldPos(worldPos);

		const Vector4f inVec(paramF(0x34), paramF(0x38), paramF(0x3C), 0.0f);
		Vector4f convVec = inVec;
		if (Node* owner30 = ParamNode(node, 0x30))
			owner30->ConvertToWorldSpace(convVec, inVec);

		const float dx = worldPos.x - convVec.x;
		const float dy = worldPos.y - convVec.y;
		const float dz = worldPos.z - convVec.z;
		float len = std::sqrt(dx * dx + dy * dy + dz * dz);
		if (thread->HasCallStackRef())
			return;

		len = len / std::sqrt(len * len + 1.0f);
		const float angle = acosf(len);
		const float k = (angle / paramF(0x80)) * paramF(0x84);
		const float s1 = sinf(1.5707964f - k);
		const float s2 = sinf(k);
		const float value = s1 / s2;
		if (outFloat)
			*outFloat = (paramF(0x84) > paramF(0x80)) ? -value : value;
	}

	//  Purpose: trigger-volume resolve helper @0x7DBFE0 (cdecl
	//  (thread, outInt*); called by States 0x13B/0x1D7): mode
	//  fixup on params+0x10 (0x22 -> journal _86B4B0(0) + 0x20;
	//  outside {0x20,0x21,0x22} -> journal _86B4B0(3) + clear
	//  params+0x1C); runs the @631940 helper on a {0,node} pair
	//  under CommonTriggerScriptNode and, only when pair[0] is
	//  nonzero, Helper_632060 on the same pair -- zero pair[0] at
	//  either check writes *outInt = 0 and returns. Main path: sweeps the
	//  params+0xD4 list(entity) (journals _86B4B0(0x2D) around
	//  each HasPropertyId (@86A130, Cache params+0x164) test),
	//  on the first hit journals _86B4B0(0x2E), stores the
	//  element into params+0xD8, erases it (list operation 4);
	//  resets both Cache sprite nodes (SetSpriteSize @8F3AA0
	//  {800,90,0,0} then SetPos {800,0,0,0} / {800,0,510,0});
	//  Helper_62E140 on both under CommonScriptNode (gated);
	//  journals _86B4B0(0x2F), sets params+0xDC = 1 and, when
	//  params+0x28 is nonzero, FindNode_Impl (@88EB60) on the
	//  scene node for params+0x2C into params+0x30 (zero
	//  result writes *outInt = 0 and returns); finally clears
	//  params+0xA0 / params+0x98 to 0 (journals 0x20 / 0x1E)
	//  when params+0xBC equals the Common params+0x84 word and
	//  writes *outInt = 1.
	static void Helper_7DBFE0(ScriptThread* thread, int* outInt)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (outInt)
				*outInt = 0;
			return;
		}
		uint32_t* params = node->m_Parameters;

		if (params[0x10 / sizeof(uint32_t)] == 0x22)
		{
			node->_86B4B0(0);
			params[0x10 / sizeof(uint32_t)] = 0x20;
		}
		const uint32_t mode10 = params[0x10 / sizeof(uint32_t)];
		if (mode10 != 0x20 && mode10 != 0x21 && mode10 != 0x22)
		{
			node->_86B4B0(3);
			params[0x1C / sizeof(uint32_t)] = 0;
		}

		uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Thunk_631940(thread, pair);
		if (pair[0] == 0)
		{
			if (outInt)
				*outInt = 0;
			return;
		}

		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Helper_632060(thread, pair);
		if (pair[0] == 0)
		{
			if (outInt)
				*outInt = 0;
			return;
		}

		const uint32_t storage = params[0xD4 / sizeof(uint32_t)];
		const int count = ListCount_7DBFE0(storage);
		node->_86B4B0(0x2D);
		for (int index = 0; index < count; ++index)
		{
			node->_86B4B0(0x2D);
			Node* element = (Node*)(uintptr_t)ListElem_7DBFE0(storage, index);
			const int has = HasPropId_86A130(element, ParamWord(CacheScriptNode, 0x164));
			node->_86B4B0(0x2D);
			if (has == 0)
				continue;

			node->_86B4B0(0x2E);
			params[0xD8 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)element;
			node->_86B4B0(0x2D);
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			uint32_t listWord = storage;
			if (listType)
			{
				int eraseIndex = index;
				int* opArgs[2] = {&eraseIndex, (int*)&listWord};
				listType->PerformOperation(4, opArgs);
			}
			break;
		}

		Node* sprite2F8 = ParamNode(CacheScriptNode, 0x2F8);
		Node* sprite2FC = ParamNode(CacheScriptNode, 0x2FC);
		if (sprite2F8)
		{
			static_cast<Sprite*>(sprite2F8)->SetSpriteSize(Vector4f(800.0f, 90.0f, 0.0f, 0.0f));
			sprite2F8->SetPos(Vector4f(800.0f, 0.0f, 0.0f, 0.0f));
		}
		if (sprite2FC)
		{
			static_cast<Sprite*>(sprite2FC)->SetSpriteSize(Vector4f(800.0f, 90.0f, 0.0f, 0.0f));
			sprite2FC->SetPos(Vector4f(800.0f, 0.0f, 510.0f, 0.0f));
		}

		int targetWord = (int)(uintptr_t)sprite2F8;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, &targetWord);
		if (thread->HasCallStackRef())
			return;

		targetWord = (int)(uintptr_t)sprite2FC;
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E140(thread, &targetWord);
		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(0x2F);
		//  Native gate is params+0x28 (tested nonzero) and the FindNode name
		// is params+0x2C (GOG @0x7DC2E2 then @0x7DC305); the old port passed
		// the gate word 0x1 to FindNode as a string pointer.
		const uint32_t gate28 = params[0x28 / sizeof(uint32_t)];
		const uint32_t name2C = params[0x2C / sizeof(uint32_t)];
		params[0xDC / sizeof(uint32_t)] = 1;
		if (gate28 != 0)
		{
			Entity* scene = node->GetScene();
			node->_86B4B0(7);
			int findArgs[2] = {0, (int)name2C};
			if (scene && name2C)
				((Node*)scene)->FindNode_Impl(findArgs);
			node->_86B4B0(8);
			const uint32_t found = (uint32_t)findArgs[0];
			params[0x30 / sizeof(uint32_t)] = found;
			if (thread->HasCallStackRef())
				return;
			if (found == 0)
			{
				if (outInt)
					*outInt = 0;
				return;
			}
		}

		const uint32_t common84 = ParamWord(CommonScriptNode, 0x84);
		if (params[0xA0 / sizeof(uint32_t)] != 0 &&
		    params[0xBC / sizeof(uint32_t)] == common84)
		{
			node->_86B4B0(0x20);
			params[0xA0 / sizeof(uint32_t)] = 0;
		}
		if (params[0x98 / sizeof(uint32_t)] != 0 &&
		    params[0xBC / sizeof(uint32_t)] == common84)
		{
			node->_86B4B0(0x1E);
			params[0x98 / sizeof(uint32_t)] = 0;
		}

		if (outInt)
			*outInt = 1;
	}

	//  Purpose: park thread handler @0x7DBD60 (field_60; thread
	//  handler for methods 0x13B/0x13C/0x1A0/0x1D7/0x1E7/0x1FB):
	//  AdjustStackSize(1) on state 0, states 1/2 gate pop(2)
	//  with a one-slot decrement on the pop paths, then the
	//  park epilogue (state 1, Sleeping set / SleepRealTime
	//  clear, GetSceneTime, deadline -1); default pops.
	static void Handler_7DBD60(ScriptThread* thread)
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

	//  Purpose: one-shot local proc @0x7DE1A0 (tNUMBER local;
	//  transition target stored by State_7DE680): a 17-state
	//  countdown/activate sequence. State 0 reserves one slot,
	//  runs the @631F90 helper on a {node} pair under
	//  CommonTriggerScriptNode and gates pop(1); when
	//  params+0xB4 (float) is positive it sends script -10 to
	//  the Cache254 node's params+0x50 node with
	//  {node, 0x13, params+0xB4}, gates pop(2), sets state 3
	//  and sleeps -1.0 s. The <= 0 / resumed path (states
	//  3/4, gate pop(4)) polls IsDisabled (@88C8D0) on the
	//  Cache params+0x314 node; nonzero-from-1 falls to the
	//  exit block (state 14, PushToCallStack of
	//  Handler_7DC8F0 with dummy GlobalScriptsArray[297]).
	//  Otherwise params+0x58/0x5C/0x60 select: trigger 0x29A
	//  on the Cache264->params+0x3C node (gate pop(5), slot0 =
	//  0.2, state 6), trigger 0x29B (gate pop(8), slot0 = 0.2,
	//  state 9), or trigger 0x1B5 with the params vec buffer
	//  {0x64,0x68,0x6C,0x70,0x78,0x74} (gate pop(11), slot0 =
	//  params+0x70). States 6/7 and 9/10 decrement slot0 by
	//  Scene::RealTimePassed ([0xA3DCC0]) per frame-wait,
	//  re-entering state 6/9 while positive; state 12/13
	//  (gate pop(13)) decrements and rechecks at the common
	//  slot0 > 0 test (-> state 12 frame-wait, else exit).
	//  Frame-wait epilogue is the SecuROM thunk at @7DE57A
	//  (jmp *[0x12AE988]) to the splice blocks implementing
	//  WaitForFrame = counter+1 by SceneTimeSynced. States
	//  14/15 gate pop(15), run the @631E90 helper under
	//  CommonTriggerScriptNode, gate pop(16), poll property
	//  0x5B9 on the raw node+0x40 word node; nonzero journals
	//  _86B4B0(0x2A) and clears params+0xC8, then pops
	//  (one-slot decrement). Default pops. Null guards are
	//  port-side.
	static void Handler_7DE1A0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* params = nullptr;
		if (!node || !node->m_Parameters)
		{
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}
		params = node->m_Parameters;
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&params[byteOffset / sizeof(uint32_t)]);
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto frameWait = [&]()
		{
			thread->SetFrameWait(thread->IsSceneTimeSynced()
				? Scene::TotalFrames + 1
				: Scene::NewFrameNumber + 1);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(1);
			//  Native builds the pair in its outgoing argument slots:
			//  pair[0] = node (the object the @631F90 helper resolves
			//  against), pair[1] = untouched. Port sets pair[1] = 0.
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			Thunk_631F90(thread, pair);
			const int r = gate(1);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			goto CHECK_B4;
		}

		case 1:
		{
			const int r = gate(1);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			goto CHECK_B4;
		}

		case 2:
		{
			const int r = gate(2);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			goto SLEEP_MINUS1;
		}

		case 3:
		case 4:
		{
			const int r = gate(4);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			goto POLL_DISABLED;
		}

		case 5:
		{
			const int r = gate(5);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			slotF(0) = 0.2f;
			thread->GetCurrentStackElement()->m_Current = 6;
			frameWait();
			return;
		}

		case 6:
		case 7:
		{
			const int r = gate(7);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			slotF(0) = slotF(0) - Scene::RealTimePassed;
			if (slotF(0) <= 0.0f)
				goto EXIT_TO_7DC8F0;
			thread->GetCurrentStackElement()->m_Current = 6;
			frameWait();
			return;
		}

		case 8:
		{
			const int r = gate(8);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			slotF(0) = 0.2f;
			thread->GetCurrentStackElement()->m_Current = 9;
			frameWait();
			return;
		}

		case 9:
		case 10:
		{
			const int r = gate(10);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			slotF(0) = slotF(0) - Scene::RealTimePassed;
			if (slotF(0) <= 0.0f)
				goto EXIT_TO_7DC8F0;
			thread->GetCurrentStackElement()->m_Current = 9;
			frameWait();
			return;
		}

		case 11:
		{
			const int r = gate(11);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			slotF(0) = paramF(0x70);
			goto CHECK_SLOT0;
		}

		case 12:
		case 13:
		{
			const int r = gate(13);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			slotF(0) = slotF(0) - Scene::RealTimePassed;
			goto CHECK_SLOT0;
		}

		case 14:
		case 15:
		{
			const int r = gate(15);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			//  Same pair layout as state 0: pair[0] = node.
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
			ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
			Thunk_631E90(thread, pair);
			goto GATE16;
		}

		case 16:
			goto GATE16;

		default:
			goto POP_EXIT;
		}

	CHECK_B4:
		if (paramF(0xB4) > 0.0f)
		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			uint32_t buf[3] = {(uint32_t)(uintptr_t)node, 0x13,
				*(const uint32_t*)&paramF(0xB4)};
			SendScript(target, -10, buf);
			const int r = gate(2);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			goto SLEEP_MINUS1;
		}
		goto POLL_DISABLED;

	SLEEP_MINUS1:
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(-1.0f, false);
		return;

	POLL_DISABLED:
	{
		Node* disabledNode = ParamNode(CacheScriptNode, 0x314);
		int disabled = 0;
		if (disabledNode)
			disabledNode->IsDisabled((bool*)&disabled);
		if (disabled != 1)
			goto EXIT_TO_7DC8F0;

		if (params[0x58 / sizeof(uint32_t)] != 0)
		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x3C);
			if (target)
				target->TriggerGlobalScript(0x29A, nullptr);
			const int r = gate(5);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			slotF(0) = 0.2f;
			thread->GetCurrentStackElement()->m_Current = 6;
			frameWait();
			return;
		}

		if (params[0x5C / sizeof(uint32_t)] != 0)
		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x3C);
			if (target)
				target->TriggerGlobalScript(0x29B, nullptr);
			const int r = gate(8);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			slotF(0) = 0.2f;
			thread->GetCurrentStackElement()->m_Current = 9;
			frameWait();
			return;
		}

		if (params[0x60 / sizeof(uint32_t)] == 0)
			goto EXIT_TO_7DC8F0;

		uint32_t buf[6] = {params[0x64 / sizeof(uint32_t)],
		                   params[0x68 / sizeof(uint32_t)],
		                   params[0x6C / sizeof(uint32_t)],
		                   params[0x70 / sizeof(uint32_t)],
		                   params[0x78 / sizeof(uint32_t)],
		                   params[0x74 / sizeof(uint32_t)]};
		Node* target1B5 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x3C);
		if (target1B5)
			target1B5->TriggerGlobalScript(0x1B5, buf);
		const int r = gate(11);
		if (r == -1)
			goto POP_EXIT;
		if (r == 1)
			return;
		slotF(0) = paramF(0x70);
		goto CHECK_SLOT0;
	}

	CHECK_SLOT0:
		if (slotF(0) > 0.0f)
		{
			thread->GetCurrentStackElement()->m_Current = 12;
			frameWait();
			return;
		}
		goto EXIT_TO_7DC8F0;

	GATE16:
	{
		const int r = gate(16);
		if (r == -1)
			goto POP_EXIT;
		if (r == 1)
			return;
		Node* node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		uint32_t out5B9 = 0;
		if (node40)
			node40->GetScriptEntityPropertyValue(0x5B9, (uint8_t*)&out5B9);
		if (out5B9 == 0)
			goto POP_EXIT;
		node->_86B4B0(0x2A);
		params[0xC8 / sizeof(uint32_t)] = 0;
		goto POP_EXIT;
	}

	EXIT_TO_7DC8F0:
		thread->GetCurrentStackElement()->m_Current = 14;
		thread->PushToCallStack(&Handler_7DC8F0, 0, node,
		                        (void*)GlobalScriptsArray[297]);
		return;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->PopFromCallstack();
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

	//  Purpose: main camera-activate thread handler @0x7DC8F0
	//  (thread handler for method 0x2A6; 46-state jump table at
	//  [0x7DE0E0], 11 stack words: slot0 entity, slot1 truth,
	//  slot2 entity, slot3 vector, slot4 vector, slot5/6
	//  integers): state 0 reserves 11 slots, journals
	//  _86B4B0(0x26) on the Cache254 node and stores 1 into its
	//  params+0xAC, sets state 1 and frame-waits
	//  (counter+1 by SceneTimeSynced). States 1/2 gate pop(2);
	//  when the Cache254 node's params+0xA8 is zero it stores
	//  the self transition (StoreMethodInformation @48CDF0,
	//  field_4=-1, node, null dummy/state) and gates pop(3).
	//  The fall-through body (decoded here) journals 0x26
	//  again (params+0xAC = 0), stores (params+0xA4==1 ? 0 : 1)
	//  into the Cache254->params+0x30 node's params+0xC8
	//  (journal 0x2E), journals 0xE on Common storing
	//  params+0xA8 into Common params+0x90, polls the
	//  Cache260-adjacent Cache params+0x25C node's disabled
	//  state and property 0x28 (send -5 {node314, 0.3f} to the
	//  Cache254->0x60 node when enabled and != 1.0, gate
	//  pop(4)), polls property 5 and triggers 0x29D/0x297/0x29E
	//  on the Cache264->0x10 node (gates 5/6/7), sends -2 to
	//  the Common84->0x6C node (gate 8), resolves the bone
	//  flag from the raw node+0x40 node's property 0x33 (or
	//  the Common84->0x50 node's params+0x64 bit 15) into
	//  params+0xEC (journal 0x33) with SetIsBoneControl(false),
	//  snapshots the Cache254->0x2C node's params+0x168 word
	//  into slot0, triggers 0x267 on it when params+0xDC is
	//  set (gate 9), sends -33 to the Common84->0x48 node
	//  (gate 10), then dispatches on params+0xDC/params+0x10
	//  mode (0x20/0x21/0x23/0x24/0x63; gates 11-38 in native
	//  order, Helper_7DC3C0/Helper_7DB690 calls, float sends
	//  -4..-13 to the Cache260 nodes; state 19's vector math
	//  is a documented skeleton around Helper_7DB910), the
	//  common tail (send -6 {node,0x13,params20} when
	//  params+0xDC==1, gate 38, state 39, sleep -1.0 s), and
	//  the final block (states 39-45: gate 40, params+0xD8
	//  list sweep triggering 0x1FB per element (gate 43
	//  loop), tail journals, gate 44/45 with pop-on-non-1).
	//  Resume entries for states 4-45 (yielded mid-sequence)
	//  are a documented structural skeleton: they re-run only
	//  their gate pop(state) and frame-wait, preserving stack
	//  accounting (pop paths decrement all 11 slots) without
	//  the step bodies, which run on the fresh fall-through
	//  path. Default (>45) pops. Null guards are port-side.
	static void Handler_7DC8F0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* params = nullptr;
		if (!node || !node->m_Parameters)
		{
			for (int i = 0; i < 11; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}
		params = node->m_Parameters;
		auto slot = [&](int index) -> int&
		{
			return thread->CurrentLocalSlot(index);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&params[byteOffset / sizeof(uint32_t)]);
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto frameWait = [&]()
		{
			thread->SetFrameWait(thread->IsSceneTimeSynced()
				? Scene::TotalFrames + 1
				: Scene::NewFrameNumber + 1);
		};
		const int entryState = (int)thread->GetCurrentStackElement()->m_Current;

		if (entryState == 0)
		{
			thread->AdjustStackSize(11);
			Node* node254 = ParamNode(CacheScriptNode, 0x254);
			if (node254)
			{
				node254->_86B4B0(0x26);
				if (node254->m_Parameters)
					node254->m_Parameters[0xAC / sizeof(uint32_t)] = 1;
			}
			thread->GetCurrentStackElement()->m_Current = 1;
			frameWait();
			return;
		}
		if (entryState > 45)
			goto POP_EXIT;
		if (entryState >= 4)
		{
			//  Documented skeleton for yielded resumes (see the
			//  Purpose comment): gate pop(entryState), then a
			//  one-frame wait; gates 36/44/45 pop on any result
			//  other than 1 in native, handled by the same -1/1
			//  split here except that their result-0 path also
			//  continues to the frame-wait skeleton tail.
			const int r = gate(entryState);
			if (r == -1)
				goto POP_EXIT;
			if (r == 1)
				return;
			frameWait();
			return;
		}

		//  Fresh fall-through: states 1/2 (gate 2, then the
		//  self-transition store + gate 3 only when the
		//  Cache254 params+0xA8 word is zero), state 3 (gate 3).
		if (entryState == 1 || entryState == 2)
		{
			const int r2 = gate(2);
			if (r2 == -1)
				goto POP_EXIT;
			if (r2 == 1)
				return;
			if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0xA8) == 0)
			{
				thread->StoreMethodInformation(&Handler_7DC8F0, -1, nullptr,
				                               node, nullptr);
				const int r3 = gate(3);
				if (r3 == -1)
					goto POP_EXIT;
				if (r3 == 1)
					return;
			}
		}
		else
		{
			const int r3 = gate(3);
			if (r3 == -1)
				goto POP_EXIT;
			if (r3 == 1)
				return;
		}

		//  Body at @7DCA0D.
		{
			Node* node254 = ParamNode(CacheScriptNode, 0x254);
			if (node254)
			{
				node254->_86B4B0(0x26);
				if (node254->m_Parameters)
					node254->m_Parameters[0xAC / sizeof(uint32_t)] = 0;
			}
			Node* node30 = ParamNode(node254, 0x30);
			if (node30)
			{
				node30->_86B4B0(0x2E);
				if (node30->m_Parameters)
					node30->m_Parameters[0xC8 / sizeof(uint32_t)] =
						(params[0xA4 / sizeof(uint32_t)] == 1) ? 0 : 1;
			}
			if (CommonScriptNode)
			{
				CommonScriptNode->_86B4B0(0xE);
				if (CommonScriptNode->m_Parameters)
					CommonScriptNode->m_Parameters[0x90 / sizeof(uint32_t)] =
						params[0xA8 / sizeof(uint32_t)];
			}

			Node* node25C = ParamNode(CacheScriptNode, 0x25C);
			if (node25C && ParamWord(node25C, 0x80) == 0)
			{
				Node* node314 = ParamNode(CacheScriptNode, 0x314);
				int disabled = 0;
				if (node314)
					node314->IsDisabled((bool*)&disabled);
				float prop28 = 0.0f;
				if (node314)
					node314->GetScriptEntityPropertyValue(0x28, (uint8_t*)&prop28);
				if (disabled == 0 && prop28 != 1.0f)
				{
					Node* target60 = ParamNode(node254, 0x60);
					const float point3 = 0.3f;
					uint32_t buf[2] = {(uint32_t)(uintptr_t)node314,
						*(const uint32_t*)&point3};
					SendScript(target60, -5, buf);
					const int r = gate(4);
					if (r == -1)
						goto POP_EXIT;
					if (r == 1)
						return;
				}
			}

			Node* node264_10 = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
			uint32_t poll5 = 0;
			PollWord_869E80(node264_10, 5, poll5);
			if (Node* pollNode = (Node*)(uintptr_t)poll5)
				pollNode->TriggerGlobalScript(0x29D, nullptr);
			{
				const int r = gate(5);
				if (r == -1)
					goto POP_EXIT;
				if (r == 1)
					return;
			}
			if (node264_10)
				node264_10->TriggerGlobalScript(0x297, nullptr);
			{
				const int r = gate(6);
				if (r == -1)
					goto POP_EXIT;
				if (r == 1)
					return;
			}
			if (node264_10)
				node264_10->TriggerGlobalScript(0x29E, nullptr);
			{
				const int r = gate(7);
				if (r == -1)
					goto POP_EXIT;
				if (r == 1)
					return;
			}
			SendScript(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x6C), -2, nullptr);
			{
				const int r = gate(8);
				if (r == -1)
					goto POP_EXIT;
				if (r == 1)
					return;
			}

			Node* node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			const int has = HasPropId_86A130(node40, ParamWord(CacheScriptNode, 0x1D4));
			uint32_t boneWord = 0;
			Node* common50 = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x50);
			if (has != 0)
			{
				PollWord_869E80(node40, 0x33, boneWord);
			}
			else if (common50)
			{
				boneWord = (ParamWord(common50, 0x64) >> 15) & 1;
			}
			node->_86B4B0(0x33);
			params[0xEC / sizeof(uint32_t)] = boneWord;
			if (common50)
				((Character*)common50)->SetIsBoneControl(false);

			const uint32_t word168 =
				ParamWord(ParamNode(node254, 0x2C), 0x168);
			slot(0) = (int)word168;
			if (word168 != 0 && params[0xDC / sizeof(uint32_t)] != 0)
			{
				if (Node* wordNode = (Node*)(uintptr_t)word168)
					wordNode->TriggerGlobalScript(0x267, nullptr);
				const int r9 = gate(9);
				if (r9 == -1)
					goto POP_EXIT;
				if (r9 == 1)
					return;
				SendScript(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48),
				           -33, nullptr);
				const int r10 = gate(10);
				if (r10 == -1)
					goto POP_EXIT;
				if (r10 == 1)
					return;
			}
		}

		goto DISPATCH;

	MODE63:
	{
		Node* node260 = ParamNode(CacheScriptNode, 0x260);
		uint32_t buf[2] = {*(const uint32_t*)&paramF(0x84),
		                   *(const uint32_t*)&paramF(0x88)};
		SendScript(node260, -4, buf);
		const int r = gate(0x25);
		if (r == -1)
			goto POP_EXIT;
		if (r == 1)
			return;
		goto COMMON;
	}

	MODE24:
	{
		Node* node280 = ParamNode(CacheScriptNode, 0x280);
		const float one = 1.0f;
		uint32_t buf[1] = {*(const uint32_t*)&one};
		SendScript(node280, -7, buf);
		const int r35 = gate(0x23);
		if (r35 == -1)
			goto POP_EXIT;
		if (r35 == 1)
			return;
		SendScript(node280, -9, nullptr);
		const int r36 = gate(0x24);
		if (r36 == -1)
			goto POP_EXIT;
		if (r36 == 1)
			return;
		goto COMMON;
	}

	MODE23:
	{
		Node* node280 = ParamNode(CacheScriptNode, 0x280);
		uint32_t buf[1] = {*(const uint32_t*)&paramF(0x8C)};
		SendScript(node280, -7, buf);
		const int r33 = gate(0x21);
		if (r33 == -1)
			goto POP_EXIT;
		if (r33 == 1)
			return;
		uint32_t buf8[3] = {*(const uint32_t*)&paramF(0x8C),
		                    *(const uint32_t*)&paramF(0x90),
		                    (uint32_t)(uintptr_t)params};
		SendScript(node280, -8, buf8);
		const int r34 = gate(0x22);
		if (r34 == -1)
			goto POP_EXIT;
		if (r34 == 1)
			return;
		goto COMMON;
	}

	MODE21_TAIL:
	{
		Node* node260_14 = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
		SendScript(node260_14, -10, nullptr);
		const int r29 = gate(0x1D);
		if (r29 == -1)
			goto POP_EXIT;
		if (r29 == 1)
			return;
		Node* node260 = ParamNode(CacheScriptNode, 0x260);
		uint32_t buf80[2] = {*(const uint32_t*)&paramF(0x80), 0};
		SendScript(node260, -4, buf80);
		const int r30 = gate(0x1E);
		if (r30 == -1)
			goto POP_EXIT;
		if (r30 == 1)
			return;
		uint32_t buf84[2] = {*(const uint32_t*)&paramF(0x84),
		                     *(const uint32_t*)&paramF(0x88)};
		SendScript(node260, -4, buf84);
		const int r31 = gate(0x1F);
		if (r31 == -1)
			goto POP_EXIT;
		if (r31 == 1)
			return;
		const uint32_t common84 = ParamWord(CommonScriptNode, 0x84);
		const uint32_t computed =
			(params[0xBC / sizeof(uint32_t)] == common84)
				? ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2C), 0x150)
				: params[0xBC / sizeof(uint32_t)];
		uint32_t buf8[5] = {computed,
		                    *(const uint32_t*)&paramF(0x40),
		                    *(const uint32_t*)&paramF(0x44),
		                    0,
		                    *(const uint32_t*)&paramF(0x48)};
		SendScript(node260_14, -8, buf8);
		const int r32 = gate(0x20);
		if (r32 == -1)
			goto POP_EXIT;
		if (r32 == 1)
			return;
		goto COMMON;
	}

	MODE21:
	{
		ScriptThread::CurrentScriptNode = node;
		Helper_7DC3C0(thread, 0);
		const int r25 = gate(0x19);
		if (r25 == -1)
			goto POP_EXIT;
		if (r25 == 1)
			return;
		ScriptThread::CurrentScriptNode = node;
		Helper_7DB690(thread, 0);
		const int r26 = gate(0x1A);
		if (r26 == -1)
			goto POP_EXIT;
		if (r26 == 1)
			return;
		ScriptThread::CurrentScriptNode = node;
		if (paramF(0x54) > 0.0f)
		{
			Node* node260_14 = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
			const float minusOne = -1.0f;
			uint32_t buf[2] = {*(const uint32_t*)&paramF(0x54),
			                   *(const uint32_t*)&minusOne};
			SendScript(node260_14, -12, buf);
			const int r27 = gate(0x1B);
			if (r27 == -1)
				goto POP_EXIT;
			if (r27 == 1)
				return;
		}
		if (params[0x28 / sizeof(uint32_t)] == 0)
			goto MODE21_TAIL;
		{
			Node* node260_14 = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
			uint32_t buf[4] = {params[0x30 / sizeof(uint32_t)],
			                   params[0x34 / sizeof(uint32_t)],
			                   params[0x38 / sizeof(uint32_t)],
			                   params[0x3C / sizeof(uint32_t)]};
			SendScript(node260_14, -7, buf);
			const int r28 = gate(0x1C);
			if (r28 == -1)
				goto POP_EXIT;
			if (r28 == 1)
				return;
		}
		goto MODE21_TAIL;
	}

	MODE20:
	{
		ScriptThread::CurrentScriptNode = node;
		Helper_7DC3C0(thread, 0);
		const int r11 = gate(11);
		if (r11 == -1)
			goto POP_EXIT;
		if (r11 == 1)
			return;
		ScriptThread::CurrentScriptNode = node;
		Helper_7DB690(thread, 0);
		const int r12 = gate(12);
		if (r12 == -1)
			goto POP_EXIT;
		if (r12 == 1)
			return;
		ScriptThread::CurrentScriptNode = node;
		Node* node260_14 = ParamNode(ParamNode(CacheScriptNode, 0x260), 0x14);
		Node* node260 = ParamNode(CacheScriptNode, 0x260);
		if (paramF(0x4C) > 0.0f)
		{
			uint32_t buf[2] = {*(const uint32_t*)&paramF(0x4C),
			                   *(const uint32_t*)&paramF(0x50)};
			SendScript(node260_14, -12, buf);
			const int r13 = gate(13);
			if (r13 == -1)
				goto POP_EXIT;
			if (r13 == 1)
				return;
		}
		if (params[0x28 / sizeof(uint32_t)] == 0)
		{
			SendScript(node260_14, -10, nullptr);
			const int r15 = gate(15);
			if (r15 == -1)
				goto POP_EXIT;
			if (r15 == 1)
				return;
		}
		else
		{
			uint32_t buf[4] = {params[0x30 / sizeof(uint32_t)],
			                   params[0x34 / sizeof(uint32_t)],
			                   params[0x38 / sizeof(uint32_t)],
			                   params[0x3C / sizeof(uint32_t)]};
			SendScript(node260_14, -7, buf);
			const int r14 = gate(14);
			if (r14 == -1)
				goto POP_EXIT;
			if (r14 == 1)
				return;
		}
		{
			uint32_t buf[2] = {*(const uint32_t*)&paramF(0x80), 0};
			SendScript(node260, -4, buf);
			const int r16 = gate(16);
			if (r16 == -1)
				goto POP_EXIT;
			if (r16 == 1)
				return;
		}
		if (params[0x7C / sizeof(uint32_t)] == 0)
		{
			uint32_t buf[2] = {*(const uint32_t*)&paramF(0x84),
			                   *(const uint32_t*)&paramF(0x88)};
			SendScript(node260, -4, buf);
			const int r17 = gate(17);
			if (r17 == -1)
				goto POP_EXIT;
			if (r17 == 1)
				return;
		}
		{
			const uint32_t common84 = ParamWord(CommonScriptNode, 0x84);
			const uint32_t computed =
				(params[0xBC / sizeof(uint32_t)] == common84)
					? ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2C), 0x150)
					: params[0xBC / sizeof(uint32_t)];
			uint32_t buf[2] = {computed, 0};
			SendScript(node260_14, -9, buf);
			const int r18 = gate(18);
			if (r18 == -1)
				goto POP_EXIT;
			if (r18 == 1)
				return;
		}
		if (params[0x7C / sizeof(uint32_t)] == 0 ||
		    params[0x28 / sizeof(uint32_t)] == 0 ||
		    paramF(0x88) <= 0.0f)
		{
			goto COMMON;
		}
		SendScript(node260_14, -11, nullptr);
		const int r19 = gate(19);
		if (r19 == -1)
			goto POP_EXIT;
		if (r19 == 1)
			return;

		//  State 19 skeleton (see Purpose comment): poll
		//  0x1E on the Cache260->0x14 node's params+0xC node
		//  into slot2; when nonzero, convert params+0x34 vec
		//  through the params+0x30 node into slot3, run the
		//  Helper_7DB910 angle helper, and copy slot3 to slot4
		//  (native rotation/normalization omitted).
		{
			Node* pollNode = ParamNode(node260_14, 0xC);
			uint32_t poll1E = 0;
			PollWord_869E80(pollNode, 0x1E, poll1E);
			slot(2) = (int)poll1E;
			if (poll1E == 0)
				goto COMMON;
			Vector4f worldPos;
			if (Node* bcNode = ParamNode(node, 0xBC))
				bcNode->GetWorldPos(worldPos);
			Vector4f inVec(paramF(0x34), paramF(0x38), paramF(0x3C), 0.0f);
			Vector4f convVec = inVec;
			if (Node* owner30 = ParamNode(node, 0x30))
				owner30->ConvertToWorldSpace(convVec, inVec);
			const float* cf = (const float*)&convVec;
			slotF(3) = cf[0];
			slotF(4) = cf[1];
			slotF(5) = cf[2];
			float angleLocal = 0.0f;
			Helper_7DB910(thread, &angleLocal);
			(void)angleLocal;
			slotF(6) = cf[0];
			slotF(7) = cf[1];
			slotF(8) = cf[2];
		}
		const int r20 = gate(20);
		if (r20 == -1)
			goto POP_EXIT;
		if (r20 == 1)
			return;
		{
			Node* slot2Node = (Node*)(uintptr_t)(uint32_t)slot(2);
			float vec3[3] = {slotF(6), slotF(7), slotF(8)};
			if (slot2Node)
				slot2Node->SetWorldPos((int*)vec3);
		}
		const int r22 = gate(22);
		if (r22 == -1)
			goto POP_EXIT;
		if (r22 == 1)
			return;
		{
			const uint32_t common84 = ParamWord(CommonScriptNode, 0x84);
			const uint32_t computed =
				(params[0xBC / sizeof(uint32_t)] == common84)
					? ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2C), 0x150)
					: params[0xBC / sizeof(uint32_t)];
			uint32_t buf[5] = {computed, (uint32_t)slot(2),
			                   *(const uint32_t*)&paramF(0x40),
			                   *(const uint32_t*)&paramF(0x44),
			                   *(const uint32_t*)&paramF(0x48)};
			SendScript(node260_14, -8, buf);
		}
		const int r23 = gate(23);
		if (r23 == -1)
			goto POP_EXIT;
		if (r23 == 1)
			return;
		SendScript(node260_14, -13, nullptr);
		const int r24 = gate(24);
		if (r24 == -1)
			goto POP_EXIT;
		if (r24 == 1)
			return;
		goto COMMON;
	}

	DISPATCH:
		if (params[0xDC / sizeof(uint32_t)] != 1)
			goto FINAL;
		switch (params[0x10 / sizeof(uint32_t)])
		{
		case 0x20:
			goto MODE20;
		case 0x21:
			goto MODE21;
		case 0x23:
			goto MODE23;
		case 0x24:
			goto MODE24;
		case 0x63:
			goto MODE63;
		default:
			goto COMMON;
		}

	COMMON:
		if (params[0xDC / sizeof(uint32_t)] == 1)
		{
			Node* node254_50 = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			uint32_t buf[3] = {(uint32_t)(uintptr_t)node, 0x13,
			                   *(const uint32_t*)&paramF(0x20)};
			SendScript(node254_50, -6, buf);
			const int r38 = gate(0x26);
			if (r38 == -1)
				goto POP_EXIT;
			if (r38 == 1)
				return;
			thread->GetCurrentStackElement()->m_Current = 0x27;
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		goto FINAL;

	FINAL:
	{
		const int r40 = gate(0x28);
		if (r40 == -1)
			goto POP_EXIT;
		if (r40 == 1)
			return;
		if (params[0xD8 / sizeof(uint32_t)] != 0)
		{
			slot(9) = 0;
			slot(10) = 0;
			goto LOOPHEAD;
		}
		node->_86B4B0(0x27);
		params[0xBC / sizeof(uint32_t)] = ParamWord(CommonScriptNode, 0x84);
		ScriptThread::CurrentScriptNode = node;
		Helper_7DBB60(thread, 0);
		const int r41 = gate(0x29);
		if (r41 == -1)
			goto POP_EXIT;
		if (r41 == 1)
			return;
		ScriptThread::CurrentScriptNode = node;
		Helper_7DC3C0(thread, 0);
		const int r42 = gate(0x2A);
		if (r42 == -1)
			goto POP_EXIT;
		if (r42 == 1)
			return;
		slot(9) = 0;
	}

	LOOPHEAD:
	{
		const int r43 = gate(0x2B);
		if (r43 == -1)
			goto POP_EXIT;
		if (r43 == 1)
			return;
		++slot(9);
		node->_86B4B0(0x2D);
		const uint32_t storage = params[0xD4 / sizeof(uint32_t)];
		const int countMinus1 = ListCount_7DBFE0(storage) - 1;
		if (slot(9) > countMinus1)
			goto TAIL94;
		node->_86B4B0(0x2D);
		Node* element = (Node*)(uintptr_t)ListElem_7DBFE0(storage, slot(9));
		if (element)
			element->TriggerGlobalScript(0x1FB, nullptr);
		goto LOOPHEAD;
	}

	TAIL94:
	{
		Node* node254 = ParamNode(CacheScriptNode, 0x254);
		Node* node30 = ParamNode(node254, 0x30);
		if (node30)
		{
			node30->_86B4B0(0x2E);
			if (node254 && node254->m_Parameters)
				node254->m_Parameters[0xC8 / sizeof(uint32_t)] =
					(uint32_t)(uintptr_t)node30;
		}
		if (CommonScriptNode)
		{
			CommonScriptNode->_86B4B0(0xE);
			if (CommonScriptNode->m_Parameters)
				CommonScriptNode->m_Parameters[0x90 / sizeof(uint32_t)] = 0;
		}
	}
		if (params[0xD8 / sizeof(uint32_t)] == 0)
			goto POP_EXIT;
		if (params[0xDC / sizeof(uint32_t)] == 1)
		{
			Node* nodeD8 = ParamNode(node, 0xD8);
			if (nodeD8)
				nodeD8->TriggerGlobalScript(0x1FB, nullptr);
			if (!thread->HasCallStackRef())
				goto POP_EXIT;
			const int r44 = thread->PopFromStackAndSetCurrent(0x2C);
			if (r44 == -1)
				goto POP_EXIT;
			if (r44 == 1)
				return;
			goto POP_EXIT;
		}
		{
			Node* nodeD8 = ParamNode(node, 0xD8);
			uint32_t zero = 0;
			if (nodeD8)
				nodeD8->CallPropertySetter(0x8FC, &zero);
			AddProp869EA0(nodeD8, 0x10, 0);
			AddProp869EA0(nodeD8, 0x11, 0);
			AddProp869EA0(nodeD8, 0x12, 0);
			if (nodeD8)
				nodeD8->TriggerGlobalScript(0x1FB, nullptr);
			if (!thread->HasCallStackRef())
				goto POP_EXIT;
			const int r45 = thread->PopFromStackAndSetCurrent(0x2D);
			if (r45 == -1)
				goto POP_EXIT;
			if (r45 == 1)
				return;
			goto POP_EXIT;
		}

	POP_EXIT:
		for (int i = 0; i < 11; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13B (@0x7DC7E0,
	//  objdump): runs Helper_7DBFE0 on local slot 0 with an
	//  out word; when the helper reports zero it journals
	//  _86B4B0(0x27), zeroes params+0xBC, and when the
	//  Cache254 node's params+0x90 word is zero polls
	//  IsDisabled (@88C8D0) on the current node (zeroing slot
	//  0 on a zero poll), then journals _86B4B0(0x2B) and
	//  zeroes params+0xCC. Ends with DecreaseStateMessageCount.
	static void State_7DC7E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		int resolved = 0;
		Helper_7DBFE0(thread, &resolved);
		if (resolved != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0x27);
		params[0xBC / sizeof(uint32_t)] = 0;

		if (ParamWord(ParamNode(CacheScriptNode, 0x254), 0x90) == 0)
		{
			int disabled = 0;
			node->IsDisabled((bool*)&disabled);
			if (disabled == 0)
				thread->CurrentLocalSlot(0) = 0;
		}

		node->_86B4B0(0x2B);
		params[0xCC / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7DBDF0,
	//  objdump): resolves params+0xBC, +0xC0 and +0xC4 in turn
	//  through ClearNodePairIfTaggedForUnload (@629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(0x27/0x28/0x29) on the current node before each
	//  store; when the first resolves to zero (and no saved
	//  callstack ref) it journals _86B4B0(0x2B) and zeroes
	//  params+0xCC; saved-ref gates bail to the
	//  DecreaseStateMessageCount tail between resolves.
	static void State_7DBDF0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		uint32_t pairBC[2] = {0, params[0xBC / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pairBC);
		node->_86B4B0(0x27);
		params[0xBC / sizeof(uint32_t)] = pairBC[0];
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (pairBC[0] == 0)
		{
			node->_86B4B0(0x2B);
			params[0xCC / sizeof(uint32_t)] = 0;
		}

		uint32_t pairC0[2] = {0, params[0xC0 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pairC0);
		node->_86B4B0(0x28);
		params[0xC0 / sizeof(uint32_t)] = pairC0[0];
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		uint32_t pairC4[2] = {0, params[0xC4 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pairC4);
		node->_86B4B0(0x29);
		params[0xC4 / sizeof(uint32_t)] = pairC4[0];

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7DBEE0,
	//  objdump): polls IsDisabled (@88C8D0) on the current node
	//  into a local word; when the first args word equals
	//  0x13 and the poll reads zero, clears the Sleeping flag
	//  (thread flags bit 24) and sets the frame-wait deadline
	//  (thread+0x30) to -1. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences unchecked).
	static void State_7DBEE0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread)
			return;
		if (node && args && *(const int*)args == 0x13)
		{
			int disabled = 0;
			node->IsDisabled((bool*)&disabled);
			if (disabled == 0)
				thread->ClearSleepingAndFrameWait();
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7DC8A0,
	//  objdump): when params+0xCC is zero, runs Helper_7DBFE0
	//  into a local word, journals _86B4B0(0x2B) on the
	//  current node and stores the word into params+0xCC.
	//  Ends with DecreaseStateMessageCount (tail jump).
	static void State_7DC8A0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		if (params[0xCC / sizeof(uint32_t)] == 0)
		{
			int resolved = 0;
			Helper_7DBFE0(thread, &resolved);
			node->_86B4B0(0x2B);
			params[0xCC / sizeof(uint32_t)] = (uint32_t)resolved;
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x7DBDE0,
	//  objdump): bare tail jump to DecreaseStateMessageCount.
	static void State_7DBDE0(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7DE680,
	//  objdump): when the current params+0xC8 word is zero
	//  and params+0xCC is nonzero, installs the
	//  Handler_7DBD60 -> Handler_7DE1A0 transition pair
	//  (StoreMethodInformation @48CE10, field_4=0) with the
	//  current node and the global script at
	//  GlobalScriptsArray[297] ([0xA3BC48]). Ends with
	//  DecreaseStateMessageCount (tail jump).
	static void State_7DE680(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread)
			return;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0xC8 / sizeof(uint32_t)] == 0 &&
		    node->m_Parameters[0xCC / sizeof(uint32_t)] != 0)
		{
			thread->StoreMethodInformation(&Handler_7DBD60, 0, &Handler_7DE1A0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[297]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2A6 (@0x7DBF20,
	//  objdump; thread Handler_7DC8F0): sends script -28 to
	//  the Cache254 node's params+0x3C node (null args);
	//  gates on the saved callstack ref; sends script -5 to
	//  the Cache254 node's params+0x50 node with
	//  {current node, 0x13}; gates; runs Helper_7DBB60 under
	//  the current node; gates; journals _86B4B0(0x2F) and
	//  zeroes params+0xDC; clears the Sleeping flag and sets
	//  the frame-wait deadline -1. Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7DBF20(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3C), -28, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			uint32_t buf[2] = {(uint32_t)(uintptr_t)node, 0x13};
			SendScript(target, -5, buf);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		ScriptThread::CurrentScriptNode = node;
		Helper_7DBB60(thread, 0);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0x2F);
		params[0xDC / sizeof(uint32_t)] = 0;
		thread->ClearSleepingAndFrameWait();

		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Camera", "Node", false, true);

		//  *(inst+0x60) = @0x7DBD60 (objdump @0x7DE71B).
		inst->SetField60(&Handler_7DBD60);

		inst->AddMember(0x5b7, (char*)"32", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x926, (char*)"false", 0);
		inst->AddMember(0x5b5, (char*)"3", 0);
		inst->AddMember(0x927, (char*)"5.000000", 0);
		inst->AddMember(0x5b6, (char*)"", 0);
		inst->AddMember(0x928, (char*)"false", 0);
		inst->AddMember(0x929, (char*)"", 0);
		inst->AddMember(0x92a, nullptr, 0);
		inst->AddMember(0x92b, nullptr, 0);
		inst->AddMember(0x92c, (char*)"0.500000", 0);
		inst->AddMember(0x92d, (char*)"0.500000", 0);
		inst->AddMember(0x92e, (char*)"2.000000", 0);
		inst->AddMember(0x92f, (char*)"0.000000", 0);
		inst->AddMember(0x930, (char*)"0.000000", 0);
		inst->AddMember(0x931, (char*)"0.000000", 0);
		inst->AddMember(0x932, (char*)"true", 0);
		inst->AddMember(0x933, (char*)"false", 0);
		inst->AddMember(0x934, (char*)"false", 0);
		inst->AddMember(0x935, nullptr, 0);
		inst->AddMember(0x229, (char*)"0.200000", 0);
		inst->AddMember(0x936, (char*)"0.300000", 0);
		inst->AddMember(0x22a, (char*)"0.200000", 0);
		inst->AddMember(0x937, (char*)"false", 0);
		inst->AddMember(0x938, (char*)"64.000000", 0);
		inst->AddMember(0x939, (char*)"64.000000", 0);
		inst->AddMember(0x93a, (char*)"5.000000", 0);
		inst->AddMember(0x93b, (char*)"0.100000", 0);
		inst->AddMember(0x93c, (char*)"0.200000", 0);
		inst->AddMember(0x93d, (char*)"true", 0);
		inst->AddMember(0x93e, (char*)"true", 0);
		inst->AddMember(0x93f, (char*)"true", 0);
		inst->AddMember(0x940, (char*)"true", 0);
		inst->AddMember(0x913, (char*)"false", 0);
		inst->AddMember(0x941, (char*)"false", 0);
		inst->AddMember(0x942, (char*)"true", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x8fa, nullptr, 0);
		inst->AddMember(0x5b8, nullptr, 0);
		inst->AddMember(0x8fb, nullptr, 0);
		inst->AddMember(0x8fc, nullptr, 0);
		inst->AddMember(0x5b9, nullptr, 0);
		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x7fd, nullptr, 0);
		inst->AddMember(0x943, (char*)"true", 0);

		//  Method registrations in Create @0x7DE6D0 (objdump):
		//  0x13B (thread @7DBD60, state @7DC7E0), 0x13C
		//  (@7DBD60/@7DBDF0), 0x1A0 (@7DBD60/@7DBEE0), 0x1D7
		//  (@7DBD60/@7DC8A0), 0x1E7 (@7DBD60/@7DBDE0), 0x1FB
		//  (@7DBD60/@7DE680), 0x2A6 (thread @7DC8F0, state
		//  @7DBF20). All 7 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_7DBD60, &State_7DC7E0);
		inst->AddMethod(0x13c, &Handler_7DBD60, &State_7DBDF0);
		inst->AddMethod(0x1a0, &Handler_7DBD60, &State_7DBEE0);
		inst->AddMethod(0x1d7, &Handler_7DBD60, &State_7DC8A0);
		inst->AddMethod(0x1e7, &Handler_7DBD60, &State_7DBDE0);
		inst->AddMethod(0x1fb, &Handler_7DBD60, &State_7DE680);
		inst->AddMethod(0x2a6, &Handler_7DC8F0, &State_7DBF20);

		//  Local registrations in Create (objdump @0x7DEB5D):
		//  (@7DBD60, tINTEGER), (@7DE1A0, tNUMBER),
		//  (@7DC8F0, tEntity), (@7DC8F0, tTRUTH),
		//  (@7DC8F0, tEntity), (@7DC8F0, tVECTOR),
		//  (@7DC8F0, tVECTOR), (@7DC8F0, tINTEGER),
		//  (@7DC8F0, tINTEGER).
		inst->AddLocal(&Handler_7DBD60, tINTEGER);
		inst->AddLocal(&Handler_7DE1A0, tNUMBER);
		inst->AddLocal(&Handler_7DC8F0, tEntity);
		inst->AddLocal(&Handler_7DC8F0, tTRUTH);
		inst->AddLocal(&Handler_7DC8F0, tEntity);
		inst->AddLocal(&Handler_7DC8F0, tVECTOR);
		inst->AddLocal(&Handler_7DC8F0, tVECTOR);
		inst->AddLocal(&Handler_7DC8F0, tINTEGER);
		inst->AddLocal(&Handler_7DC8F0, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Camera::Create();
