class Trigger_Activate_Particle : public Scriptbaked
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

	//  Purpose: node word at a byte offset in a node's parameter
	//  block (read side of the ParamNode accessor above).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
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
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (Trigger_Activate_Prop PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: model the native tSTRING PerformOperation(1)
	//  used by @0x631940: true when the string word is empty.
	//  The native compares against the empty-string constant
	//  @0x9B3356 (Trigger_Activate_Prop StringIsEmpty_631940
	//  precedent). A null word counts as empty (port-side guard;
	//  native dereferences it).
	static bool StringIsEmpty_631940(const uint32_t word)
	{
		const char* text = (const char*)(uintptr_t)word;
		return !text || text[0] == '\0';
	}

	//  Purpose: run one operation of GlobalScriptsArray[65]
	//  (list(entity), @0xA3B8A8) through the DataType virtual so
	//  the port's ListType implementation owns the params layout.
	static void ListOp_Entity(const int operationId, uint32_t* params)
	{
		if (GlobalScriptsArray[65])
			((DataType*)GlobalScriptsArray[65])->PerformOperation(operationId, params);
	}

	//  Purpose: element word of a list handle at scaled index imm
	//  (native: type word at +0x24 times imm, then two [+4]
	//  indirections; destructable_object_placeholder
	//  ListElemFromWord precedent). Port-side guards reject
	//  unregistered handles.
	static uint32_t ListElemFromWord(const uint32_t listWord, DataType* type, const uint32_t imm)
	{
		if (!type || listWord < 0x1000000)
			return 0;
		const uint32_t index = ((const uint32_t*)type)[0x24 / sizeof(uint32_t)] * imm;
		const uint32_t* const p1 = (const uint32_t*)(uintptr_t)*(const uint32_t*)(uintptr_t)(listWord + 4);
		if ((uintptr_t)p1 < 0x1000000)
			return 0;
		const uint32_t* const p2 = (const uint32_t*)(uintptr_t)p1[0x4 / sizeof(uint32_t)];
		if ((uintptr_t)p2 < 0x1000000)
			return 0;
		return p2[index];
	}

	//  Purpose: particle pair helper @0x631F90 (cdecl (thread,
	//  pair); pair[0] = node; called by Helper_7EA1D0 under
	//  CommonTriggerScriptNode). GOG has the real body in place at
	//  the VA: sets 0x5BE = 1 on the node, then, when its 0x5B5
	//  word is 1, copies the parent's 0x5BF word into 0x5B4. pair
	//  is not written. Same native helper as Trigger_Activate_Prop
	//  VmPair_631F90 (per-file copy). Null guards are port-side
	//  (native dereferences the parent unchecked; a missing parent
	//  leaves the copied value 0).
	static void VmCall_631F90(ScriptThread*, int* pair)
	{
		if (!pair)
			return;
		Node* node = (Node*)(uintptr_t)(uint32_t)pair[0];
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

	//  Purpose: particle-target pair resolve @0x631940 (cdecl
	//  (thread, pair); pair[1] = node; called by Helper_7EA4A0
	//  under CommonTriggerScriptNode). GOG has the real body in
	//  place at the VA. Same native helper as Trigger_Activate_Prop
	//  VmPair_631940 (per-file copy; full behaviour documented
	//  there):
	//   - sets 0x5B3 = 1 and 0x5B4 = 0 on the node;
	//   - dispatches on property 0x5B5, re-polled before every
	//     comparison as native: 0 stores CommonScriptNode's
	//     params+0x84 into 0x5B4; 1 stores 0; 2 stores the
	//     grandparent; 4 the great-grandparent; 3 and 5 run the
	//     name resolve below; any other value falls into the tail;
	//   - name resolve (3/5): polls 0x5B6, journals it back
	//     (@0x86BB80) and compares it with the empty string; a
	//     non-empty name also needs 0x5B7 == 0xB. Then finds that
	//     name below the base node (the parent for case 5, the
	//     CurrentScriptNode's scene for case 3), stores the result
	//     into 0x5B4 and gates on a saved callstack ref. 0x5B4
	//     nonzero, or 0x5B7 in {0xB, 0xE}, continues to the tail;
	//     otherwise pair[0] = 0;
	//   - tail: when the node has "ActionList" (@0x9C04D4),
	//     clears the 0x5B8 list (ListType op 3), walks the children
	//     that have the Cache params+0xD4 property and pushes those
	//     whose property word (index ebx) is 0 or 2 into the 0x5B8
	//     list (ListType op 9); then, when the parent has
	//     "Reactivate" (@0x9C04C8), copies the parent's 0x5B9
	//     word into the node's 0x5B9.
	//  pair[0] is written as ebx or 0 and left untouched on the
	//  callstack-ref returns. Null guards are port-side.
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
			if (!StringIsEmpty_631940(word) &&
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
	//  pair); pair[1] = node): always writes pair[0] = 1 at the
	//  common exit. When the node's first child exists, its name
	//  gates on length (> 10, the tSTRING op8/op7 result slot),
	//  the first 11 chars (tSTRING op10 substr) are compared
	//  against "actionsound" (@0x9C04E8, tSTRING op1), and an
	//  equal prefix fires CallPropertySetter(0x5BA, &firstChild)
	//  on the node (@0x86A6C0). The repo StringType has no
	//  PerformOperation override, so the ops are modelled
	//  directly (Trigger_Activate_Prop Helper_632060 precedent).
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

	//  Purpose: particle-activate pair helper @0x631E90 (cdecl
	//  (thread, pair); pair[0] = node; called by VmCall_7EA150
	//  under CommonTriggerScriptNode). GOG has the real body in
	//  place at the VA. Same native helper as Trigger_Activate_Prop
	//  VmPair_631E90 (per-file copy): when the node's 0x5BA word is
	//  nonzero it sends script -5 with that word to the Cache
	//  params+0x254 node's params+0x3C node (gating on a callstack
	//  ref). Then, when the node has "APBonus" (@0x9C04E0) and its
	//  0x5BC word is positive, it fires TriggerGlobalScript 0x127
	//  with that word on the Cache params+0x268 node's params+0x20
	//  node. pair is not written. Null guards are port-side.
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

	//  Purpose: particle spawn helper @0x7E9F70 (cdecl (thread,
	//  unused); called by VmCall_7EA150). GOG has the real body in
	//  place at the VA:
	//   - bails when params+0x24 or params+0x38 is zero;
	//   - params+0x8 == 0: TriggerGlobalScript 0xF7 {params+0x38}
	//     (@0x86A340) on the params+0x24 node, gate, poll property
	//     0x8C4 on it; when that float is positive (or NaN) it takes
	//     tBuiltin GetZeroVector (@0x487F70) and sends -3
	//     (@0x869E60) to the Cache params+0x254 node's params+0x18
	//     node with the 7-word buffer {+0x24 node, +0x24 node,
	//     params+0x38, zeroVec.xyz, params+0x18}, gate; then sends
	//     -6 {params+0x10, params+0x38} to the Cache params+0x2AC
	//     node and gates;
	//   - params+0x8 == 1: TriggerScript (index 0x49, key 0xFB)
	//     {params+0x38} (@0x86A2B0) on the params+0x24 node, gate,
	//     poll 0x8C4 and, when positive, send -2 {params+0x38} to
	//     Cache params+0x254's params+0x18 node, gate; finally sends
	//     -2 {params+0x38} to Cache params+0x2AC.
	//  The positive-float test is the native ucomiss/lahf/jnp form
	//  (NaN enters the block), modelled as !(value <= 0.0f).
	//  Null guards are port-side.
	static void Helper_7E9F70(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* parameters = node->m_Parameters;
		Node* const p24 = (Node*)(uintptr_t)parameters[0x24 / sizeof(uint32_t)];
		if (!p24 || parameters[0x38 / sizeof(uint32_t)] == 0)
			return;

		if (parameters[0x8 / sizeof(uint32_t)] == 0)
		{
			uint32_t arg = parameters[0x38 / sizeof(uint32_t)];
			p24->TriggerGlobalScript(0xF7, &arg);
			if (thread && thread->HasCallStackRef())
				return;

			uint32_t poll = PollWord_86A6A0(p24, 0x8C4);
			const float pollFloat = *(const float*)&poll;
			if (!(pollFloat <= 0.0f))
			{
				Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				uint32_t buffer[7] = {
					(uint32_t)(uintptr_t)p24,
					(uint32_t)(uintptr_t)p24,
					parameters[0x38 / sizeof(uint32_t)],
					*(const uint32_t*)&zeroVec.x,
					*(const uint32_t*)&zeroVec.y,
					*(const uint32_t*)&zeroVec.z,
					parameters[0x18 / sizeof(uint32_t)],
				};
				SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x18), -3, buffer);
				if (thread && thread->HasCallStackRef())
					return;
			}

			uint32_t buffer6[2] = {
				parameters[0x10 / sizeof(uint32_t)],
				parameters[0x38 / sizeof(uint32_t)],
			};
			SendScript(ParamNode(CacheScriptNode, 0x2AC), -6, buffer6);
			if (thread && thread->HasCallStackRef())
				return;
		}

		if (parameters[0x8 / sizeof(uint32_t)] == 1)
		{
			uint32_t arg = parameters[0x38 / sizeof(uint32_t)];
			p24->TriggerScript(0x49, 0xFB, (const uint8_t*)&arg);
			if (thread && thread->HasCallStackRef())
				return;

			uint32_t poll = PollWord_86A6A0(p24, 0x8C4);
			const float pollFloat = *(const float*)&poll;
			if (!(pollFloat <= 0.0f))
			{
				uint32_t buffer[1] = {parameters[0x38 / sizeof(uint32_t)]};
				SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x18), -2, buffer);
				if (thread && thread->HasCallStackRef())
					return;
			}

			uint32_t buffer2[1] = {parameters[0x38 / sizeof(uint32_t)]};
			SendScript(ParamNode(CacheScriptNode, 0x2AC), -2, buffer2);
		}
	}

	//  Purpose: particle restore/wake call @0x7EA150 (cdecl
	//  (thread, unused); called by Helper_7EA1D0 and
	//  State_7EA450 with CurrentScriptNode = this node). GOG has
	//  the real body in place at the VA: runs Helper_7E9F70(thread,
	//  0), gates on a saved callstack ref, then probes this node
	//  through VmPair_631E90 (pair {node, 0}) under
	//  CommonTriggerScriptNode, gates again, and, when the parent's
	//  0x5B9 word (@0x86A6A0) is nonzero, journals _86B4B0(0xF) and
	//  clears params+0x44. Null guards are port-side.
	static void VmCall_7EA150(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* parameters = node->m_Parameters;

		Helper_7E9F70(thread, 0);
		if (thread->HasCallStackRef())
			return;

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 0};
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmPair_631E90(thread, pair);
		if (thread->HasCallStackRef())
			return;

		if (PollWord_86A6A0(node->m_Parent, 0x5B9) != 0)
		{
			node->_86B4B0(0xF);
			parameters[0x44 / sizeof(uint32_t)] = 0;
		}
	}

	//  Purpose: resolve this node's particle target and report
	//  success in *out (script-local helper @0x7EA4A0, cdecl
	//  (thread, &out); called by State_7EA580/State_7EA640).
	//  GOG has the real body in place at the VA:
	//   - journals _86B4B0(0x11) on this node, copies
	//     params+0x14 into params+0x4C, journals _86B4B0(0xDC)
	//     on CacheScriptNode, then _86B4B0(7) on this node;
	//   - looks up Cache params+0x3F0 at index params+0x10
	//     through the GlobalScriptsArray[65] list(entity) type
	//     (stride at type+0x24, two [+4] indirections) and stores
	//     the element into params+0x24; a zero element writes
	//     *out = 0 and returns;
	//   - probes pair {0, node} through VmPair_631940 under
	//     CommonTriggerScriptNode; a zero pair[0] writes *out = 0;
	//   - probes pair {0, node} through Helper_632060 under
	//     CommonTriggerScriptNode; a zero pair[0] writes *out = 0,
	//     otherwise *out = 1.
	//  Null guards are port-side.
	static void Helper_7EA4A0(ScriptThread* thread, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(0x11);
		parameters[0x4C / sizeof(uint32_t)] = parameters[0x14 / sizeof(uint32_t)];

		const uint32_t listWord = ParamWord(CacheScriptNode, 0x3F0);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xDC);
		node->_86B4B0(7);

		const uint32_t element = ListElemFromWord(
			listWord, (DataType*)GlobalScriptsArray[65],
			parameters[0x10 / sizeof(uint32_t)]);
		parameters[0x24 / sizeof(uint32_t)] = element;
		if (element == 0)
		{
			*out = 0;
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

		pair[1] = (uint32_t)(uintptr_t)node;
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		Helper_632060(thread, pair);
		if (pair[0] == 0)
		{
			*out = 0;
			return;
		}

		*out = 1;
	}

	//  Purpose: particle-fire helper @0x7EA1D0 (cdecl
	//  (thread, 0); called by State_7EA310/State_7EA640):
	//  bails when this node IsDisabled (@0x88C8D0). Otherwise
	//  journals _86B4B0(8), zeroes params+0x28, probes the
	//  node through VmCall_631F90 under
	//  CommonTriggerScriptNode with the slot preset to this
	//  node, and bails on a saved callstack ref. When
	//  params+0x30 (float) is positive, sends -6 with buffer
	//  {node, 0x13, params+0x30 float} (@0x869E60) to the
	//  Cache params+0x254 node's params+0x50 node and leaves
	//  CurrentScriptNode at CommonTrigger (native);
	//  otherwise restores this node and runs the
	//  VmCall_7EA150 wake call. Plain ret on every path (no
	//  DecreaseStateMessageCount here; callers own the tail).
	//  Null guards are port-side (native dereferences unchecked).
	static void Helper_7EA1D0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* parameters = node->m_Parameters;

		bool disabled = false;
		node->IsDisabled(&disabled);
		if (disabled)
			return;

		node->_86B4B0(8);
		parameters[0x28 / sizeof(uint32_t)] = 0;

		int slotWord = (int)(uintptr_t)node;
		ScriptThread::CurrentScriptNode = CommonTriggerScriptNode;
		VmCall_631F90(thread, &slotWord);
		if (thread->HasCallStackRef())
			return;

		const float value30 =
			*(const float*)&parameters[0x30 / sizeof(uint32_t)];
		if (value30 > 0.0f)
		{
			uint32_t buf[3] = {
				(uint32_t)(uintptr_t)node,
				0x13,
				*(const uint32_t*)&value30,
			};
			Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x50);
			SendScript(target, -6, buf);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			VmCall_7EA150(thread, 0);
		}
	}

	//  Purpose: park thread handler @0x7EA290 (field_60; thread
	//  handler for all six methods): AdjustStackSize(1) on
	//  state 0, states 1/2 gate pop(2) with a one-slot
	//  decrement on the pop paths, then the park epilogue
	//  (state 1, Sleeping set / SleepRealTime clear,
	//  GetSceneTime, deadline -1); default pops (objdump
	//  shape identical to Combo Handler_7DF670).
	static void Handler_7EA290(ScriptThread* thread)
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

	//  Purpose: paired state for method 0x1E7 (@0x7EA360,
	//  objdump): bare tail-jump to DecreaseStateMessageCount
	//  (@0x48CD50); no other work.
	static void State_7EA360(ScriptThread* thread, void*)
	{
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1FB (@0x7EA310,
	//  objdump): a set params+0x44 ends the state. Otherwise
	//  a set params+0x48 runs the fire helper Helper_7EA1D0;
	//  a zero params+0x48 journals _86B4B0(8) and sets
	//  params+0x28 = 1. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7EA310(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x44 / sizeof(uint32_t)] == 0)
			{
				if (parameters[0x48 / sizeof(uint32_t)] != 0)
				{
					Helper_7EA1D0(thread, 0);
				}
				else
				{
					node->_86B4B0(8);
					parameters[0x28 / sizeof(uint32_t)] = 1;
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7EA370,
	//  objdump): runs params+0x38/+0x3C/+0x40 nodes through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (left set as native), journaling
	//  _86B4B0(0xC/0xD/0xE) on this node before each
	//  store-back and bailing to the
	//  DecreaseStateMessageCount tail on a saved callstack
	//  ref after the first two stores; a zero first result
	//  also journals _86B4B0(0x10) and clears params+0x48.
	//  Null guards are port-side.
	static void State_7EA370(ScriptThread* thread, void*)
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

		auto clearPair = [&](int byteOffset) -> uint32_t
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair[2] = {0, parameters[byteOffset / sizeof(uint32_t)]};
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			return pair[0];
		};

		uint32_t result = clearPair(0x38);
		node->_86B4B0(0xC);
		parameters[0x38 / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;
		if (result == 0)
		{
			node->_86B4B0(0x10);
			parameters[0x48 / sizeof(uint32_t)] = 0;
		}

		result = clearPair(0x3C);
		node->_86B4B0(0xD);
		parameters[0x3C / sizeof(uint32_t)] = result;
		if (thread->HasCallStackRef())
			goto DECREASE;

		result = clearPair(0x40);
		node->_86B4B0(0xE);
		parameters[0x40 / sizeof(uint32_t)] = result;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x7EA450,
	//  objdump): polls IsDisabled (@0x88C8D0) on this node;
	//  when args[0] == 0x13 and not disabled, restores this
	//  node as CurrentScriptNode and runs the VmCall_7EA150
	//  wake call. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side (native dereferences unchecked).
	static void State_7EA450(ScriptThread* thread, void* args)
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
			VmCall_7EA150(thread, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7EA580,
	//  objdump): resolves this node's particle target through
	//  Helper_7EA4A0 above; a nonzero result ends
	//  the state. Otherwise journals _86B4B0(0xC) clearing
	//  params+0x38, then zeroes local slot 0 unless the Cache
	//  params+0x254 node's params+0x90 word is zero AND this
	//  node IsDisabled (@0x88C8D0) reports true (the native
	//  store-0 paths), and journals _86B4B0(0x10) clearing
	//  params+0x48. Ends with DecreaseStateMessageCount.
	//  Null guards are port-side.
	static void State_7EA580(ScriptThread* thread, void*)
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
		Helper_7EA4A0(thread, &resolved);
		if (resolved != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0xC);
		parameters[0x38 / sizeof(uint32_t)] = 0;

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

		node->_86B4B0(0x10);
		parameters[0x48 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x7EA640,
	//  objdump): when params+0x48 is still zero, resolves
	//  this node's particle target through Helper_7EA4A0 (VM
	//  above), journals _86B4B0(0x10) and stores the
	//  result into params+0x48; a saved callstack ref or a
	//  zero result bails to the tail. Otherwise a set
	//  params+0x44 journals _86B4B0(0xA) and zeroes the
	//  params+0x30 float before running the fire helper
	//  Helper_7EA1D0 under this node; a zero params+0x44
	//  requires params+0x28 != 0 to run it. Ends with
	//  DecreaseStateMessageCount. Null guards are port-side.
	static void State_7EA640(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* parameters = node->m_Parameters;
			if (parameters[0x48 / sizeof(uint32_t)] == 0)
			{
				int resolved = 0;
				Helper_7EA4A0(thread, &resolved);
				node->_86B4B0(0x10);
				parameters[0x48 / sizeof(uint32_t)] = (uint32_t)resolved;
				if (thread->HasCallStackRef() || resolved == 0)
				{
					thread->DecreaseStateMessageCount();
					return;
				}

				if (parameters[0x44 / sizeof(uint32_t)] != 0)
				{
					node->_86B4B0(0xA);
					parameters[0x30 / sizeof(uint32_t)] = 0;
				}
				else if (parameters[0x28 / sizeof(uint32_t)] == 0)
				{
					thread->DecreaseStateMessageCount();
					return;
				}

				ScriptThread::CurrentScriptNode = node;
				Helper_7EA1D0(thread, 0);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Particle", "Node", false, false);

		//  *(inst+0x60) = @0x7EA290 (objdump @0x7EA70B).
		inst->SetField60(&Handler_7EA290);

		//  Member registrations in Create @0x7EA6C0 (objdump,
		//  verified against the binary; 18 members).
		inst->AddMember(0x837, (char*)"0", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x8c0, (char*)"11", 0);
		inst->AddMember(0x8c1, nullptr, 0);
		inst->AddMember(0x8c2, (char*)"-1.000000", 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0x5b7, (char*)"28", 0);
		inst->AddMember(0x8c3, nullptr, 0);
		inst->AddMember(0x88c, (char*)"false", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x801, nullptr, 0);
		inst->AddMember(0x5bc, (char*)"0", 0);
		inst->AddMember(0x5b4, nullptr, 0);
		inst->AddMember(0x5ba, nullptr, 0);
		inst->AddMember(0x83a, nullptr, 0);
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x5b5, nullptr, 0);

		//  Method registrations in Create @0x7EA6C0 (objdump):
		//  0x13B (@7EA290/@7EA580), 0x13C (@7EA290/@7EA370),
		//  0x1A0 (@7EA290/@7EA450), 0x1D7 (@7EA290/@7EA640),
		//  0x1E7 (@7EA290/@7EA360), 0x1FB (@7EA290/@7EA310).
		//  All 6 method registrations are ported here.
		inst->AddMethod(0x13b, &Handler_7EA290, &State_7EA580);
		inst->AddMethod(0x13c, &Handler_7EA290, &State_7EA370);
		inst->AddMethod(0x1a0, &Handler_7EA290, &State_7EA450);
		inst->AddMethod(0x1d7, &Handler_7EA290, &State_7EA640);
		inst->AddMethod(0x1e7, &Handler_7EA290, &State_7EA360);
		inst->AddMethod(0x1fb, &Handler_7EA290, &State_7EA310);

		//  Local registration in Create (objdump @0x7EA8C3):
		//  (@7EA290, tINTEGER [0xA3CEB8]).
		inst->AddLocal(&Handler_7EA290, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

Trigger_Activate_Particle::Create();
