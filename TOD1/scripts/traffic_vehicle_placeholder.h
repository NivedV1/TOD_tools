class traffic_vehicle_placeholder : public Scriptbaked
{
public:
	//  Purpose: node word at a byte offset in a node's parameter
	//  block as a Node* (params walks). Null guards are port-side
	//  (native dereferences unchecked).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* word = (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)];
		//  Port-side registered-node filter: unresolved slots hold
		//  serialized ids/small ints (native holds resolved pointers);
		//  dereferencing them (e.g. State_7C55A0 raw +0xC8 store)
		//  segfaults. Node::IsLiveRegisteredNode compares pointers only.
		return Node::IsLiveRegisteredNode(word) ? word : nullptr;
	}

	//  Purpose: read one entity property word (Node::
	//  GetScriptEntityPropertyValue @0x86A6A0): out is zeroed first and
	//  the node/entity are guarded (port-side; native dereferences).
	static void PollProp_86A6A0(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity)
			node->GetScriptEntityPropertyValue((int)propertyIndex, (uint8_t*)&out);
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
		if (Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (camera_system PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: raw list(entity) element reads for the
	//  Cache params+0x3EC/+0x414 sweeps in Handler_7C5910
	//  (target_ctrl EntityListElemWord precedent): buffer =
	//  [[storage+4]+4], element = buffer[elemSizeDwords*index*4].
	static int Global65ElemSize()
	{
		DataType* const type = (DataType*)GlobalScriptsArray[65];
		return type ? *(const int*)((const char*)type + 0x24) : 0;
	}

	static uint32_t ListBufferWord(char* buffer, int index, int elemSizeDwords)
	{
		if (!buffer || elemSizeDwords == 0)
			return 0;
		return *(const uint32_t*)(buffer + (size_t)elemSizeDwords * (size_t)index * 4);
	}

	static char* ListStorageBuffer(uint32_t storageWord)
	{
		//  Port ListType storage is a std::vector<char>* (ReturnNew);
		//  the native [[storage+4]+4] buffer does not exist here.
		if (!storageWord || storageWord < 0x1000000)
			return nullptr;
		auto* list = (std::vector<char>*)(uintptr_t)storageWord;
		return list->data();
	}

	static uint32_t ListStorageElemWord(uint32_t storageWord, int index, int elemSizeDwords)
	{
		if (!storageWord || storageWord < 0x1000000 || elemSizeDwords == 0 || index < 0)
			return 0;
		auto* list = (std::vector<char>*)(uintptr_t)storageWord;
		const size_t stride = (size_t)elemSizeDwords * 4;
		if (((size_t)index + 1) * stride > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * stride);
	}

	//  Purpose: element word of a CacheScriptNode list-typed
	//  parameter (Global65 element size), 0 on missing links
	//  (port-side guards; native dereferences unchecked).
	static uint32_t CacheListElemWord(int byteOffset, int index)
	{
		return ListStorageElemWord(ParamWord(CacheScriptNode, byteOffset), index, Global65ElemSize());
	}

	//  Purpose: mirror of Model::SetOpacity (@0x883FB0, private
	//  in Model.h so script code cannot call it directly): the
	//  port body from Model.cpp against the raw flag word at
	//  node+0x6C (Opacity = low byte, _25 = bit 25), journalling
	//  StoreProperty(12, oldOpacity, tNUMBER) on change. Native
	//  scales by 255.0f ([0x9B3558]) / (1/255) in [0x9B38E8].
	static void ModelSetOpacity(Node* node, float op)
	{
		if (!node)
			return;
		uint32_t& flagsWord = *(uint32_t*)((char*)node + 0x6C);
		op *= 255.0f;
		if (op != (float)(flagsWord & 0xFF))
		{
			flagsWord |= (1u << 25);
			const float v = (float)(flagsWord & 0xFF) * (1.0f / 255.0f);
			node->StoreProperty(12, &v, tNUMBER);
		}
		flagsWord = (flagsWord & ~0xFFu) | ((unsigned int)op & 0xFFu);
	}

	//  Purpose: mirror of Model::GetOpacity (@0x883F90, private
	//  in Model.h): low byte of the flag word at node+0x6C times
	//  the native 1/255 factor ([0x9B38E8] 0.0039215689f).
	static float ModelGetOpacity(Node* node)
	{
		if (!node)
			return 0.0f;
		const uint32_t flagsWord = *(const uint32_t*)((const char*)node + 0x6C);
		return (float)(flagsWord & 0xFF) * 0.0039215686f;
	}

	//  Purpose: element size (dwords) of a registered script DataType,
	//  read from the ListType layout field at +0x24.
	static int ScriptTypeElemSize(int globalIndex)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[globalIndex];
		return type ? *(const int*)((const char*)type + 0x24) : 0;
	}

	//  Purpose: Model::GetPivotHideList (@0x67B890) on a node. The
	//  mangled Model member is declared on this class so the script TU
	//  can call it through the shared Node/Model layout
	//  (destructable_object_placeholder precedent).
	static const int* ModelGetPivotHideList(Node* target)
	{
		return target ? ((traffic_vehicle_placeholder*)(void*)target)->ModelGetPivotHideList() : nullptr;
	}
	const int* ModelGetPivotHideList()
		asm("_ZN5Model16GetPivotHideListEv");

	//  Purpose: Placeholder::SetCollisionPivot (@0x67FC40) on a node
	//  (same declaration idiom as above).
	static void PlaceSetCollisionPivot(Node* target, const short value)
	{
		if (target)
			((traffic_vehicle_placeholder*)(void*)target)->PlaceSetCollisionPivot(value);
	}
	void PlaceSetCollisionPivot(const short value)
		asm("_ZN11PlaceHolder17SetCollisionPivotEs");

	//  Purpose: mirror of Model::GetActiveTextureSet (@0x884140,
	//  private in Model.h): sign-extended low byte of the active
	//  texture set at node+0x64.
	static int ModelGetActiveTextureSet(Node* node)
	{
		if (!node)
			return 0;
		return (int)*(const int8_t*)((const char*)node + 0x64);
	}

	//  Purpose: mirror of Model::SetActiveTextureSet (@0x884150,
	//  private in Model.h): when the byte at node+0x64 changes,
	//  journals StoreProperty(0xB, oldValue, tINTEGER), stores the
	//  new byte and marks m_Id._3 (byte node+0x14 bit 3).
	static void ModelSetActiveTextureSet(Node* node, unsigned int set)
	{
		if (!node)
			return;
		int8_t& current = *(int8_t*)((char*)node + 0x64);
		if ((int)current == (int)set)
			return;
		uint32_t oldValue = (uint32_t)(int)current;
		node->StoreProperty(0xB, &oldValue, tINTEGER);
		current = (int8_t)set;
		*(uint8_t*)((char*)node + 0x14) |= 8;
	}

	//  Purpose: mirror of PlaceHolder::SetBoundRadius
	//  (@0x5407D0; the PlaceHolder type is not complete in this
	//  TU): journals StoreProperty(15, &boundRadius, tNUMBER)
	//  at the raw field node+0x104, stores the radius, and
	//  refreshes the quad tree at node+0x30 when present
	//  (Placeholder.cpp body).
	static void PlaceHolderSetBoundRadius(Node* node, float radius)
	{
		if (!node)
			return;
		float& boundRadius = *(float*)((char*)node + 0x104);
		node->StoreProperty(15, &boundRadius, tNUMBER);
		boundRadius = radius;
		AuxQuadTree* quadTree = *(AuxQuadTree**)((char*)node + 0x30);
		if (quadTree)
			quadTree->Refresh();
	}

	//  Purpose: mirror of PlaceHolder::UseModelBound (@0x67B8A0;
	//  the PlaceHolder type is not complete in this TU): journals
	//  StoreProperty(0xE, &modelBound, tTRUTH) from the raw flag
	//  word node+0x100 bit 0, stores the new bit, and refreshes the
	//  quad tree at node+0x30 when present (Placeholder.cpp body).
	static void PlaceHolderUseModelBound(Node* node, bool use)
	{
		if (!node)
			return;
		uint32_t& flagsWord = *(uint32_t*)((char*)node + 0x100);
		uint32_t modelBound = flagsWord & 1u;
		node->StoreProperty(0xE, &modelBound, tTRUTH);
		flagsWord = (flagsWord & ~1u) | (use ? 1u : 0u);
		AuxQuadTree* quadTree = *(AuxQuadTree**)((char*)node + 0x30);
		if (quadTree)
			quadTree->Refresh();
	}

	//  Purpose: native @0x62E140 helper ((thread, targetSlot)
	//  cdecl; bird_root Helper_62E140 copy): under the current
	//  node (callers set CommonScriptNode first), bail when the
	//  target equals params+0x84, params+0x88 != 0, or target is
	//  null; else SetFlags((flags & 0xFFE) | 1) (Disable bit 0,
	//  via the @0x500BE0 thunk).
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
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xffe) | 1));
	}

	//  Purpose: native @0x62E1B0 flag helper (cdecl (thread,
	//  pair) with pair={nodeWord, maskWord}; camera_sound_ctrl
	//  Helper_62E1B0 copy): when pair[0] is non-null, node
	//  SetFlags((flags & ~mask) & 0xFFF) via @0x500BE0.
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		const uint32_t mask = pair[1];
		target->SetFlags((int)((target->m_Flags.m_Flags & ~mask) & 0xFFF));
	}

	//  Purpose: native @0x62E180 flag helper (sibling of
	//  @0x62E1B0, objdump): when pair[0] is non-null, node
	//  SetFlags((flags & 0xFFF) | pair[1]) via @0x500BE0.
	static void Helper_62E180(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: script-local helper @0x7C5350 (cdecl (thread, 0);
	//  called by State_7C5560, objdump): initialises this node --
	//  UseModelBound(true) (@0x67B8A0 mirror), SetLodThreshold /
	//  SetFadeThreshold(0.11f) twice, SetLodThreshold(0.01f) when
	//  Cache params+0xA4 == 2, SetShouldSlowFade(true), user type
	//  |= 0x1000 then |= 4; pair-flag 62E180 {node, 2} under
	//  Common (saved-ref gated), then 62E1B0 {node, Common
	//  params+0xAC} (gated); journals 3/6/6 and zeroes params+0x10,
	//  sets params+0x1C = 2 twice, then resolves the child nodes
	//  "TrafficCollisionProbe" (journal 8, params+0x24) and
	//  "TrafficData" (journal 7, params+0x20) via
	//  FindNode_Impl, gated between steps.
	static void VmCall_7C5350(ScriptThread* thread, int)
	{
		// Preserve the vehicle receiver while the Common helpers temporarily
		// publish their own node. State_7C5560 resumes on this placeholder;
		// leaving Common current writes its radius into another scene node.
		const ScriptExecutionContext callerContext;
		Node* node = ScriptThread::CurrentScriptNode;
		if (!thread || !node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;

		PlaceHolderUseModelBound(node, true);
		node->SetLodThreshold(0.11f);
		node->SetFadeThreshold(0.11f);
		node->SetFadeThreshold(0.11f);
		if (ParamWord(CacheScriptNode, 0xA4) == 2)
			node->SetLodThreshold(0.01f);
		node->SetShouldSlowFade(true);
		node->SetUserType(node->GetUserType() | 0x1000);
		node->SetUserType(node->GetUserType() | 4);

		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 2};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E180(thread, pair);
		if (thread->HasCallStackRef())
			return;

		uint32_t pair2[2] = {(uint32_t)(uintptr_t)node, ParamWord(CommonScriptNode, 0xAC)};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E1B0(thread, pair2);
		if (thread->HasCallStackRef())
			return;

		node->_86B4B0(3);
		params[0x10 / sizeof(uint32_t)] = 0;
		node->_86B4B0(6);
		params[0x1C / sizeof(uint32_t)] = 2;
		node->_86B4B0(6);
		params[0x1C / sizeof(uint32_t)] = 2;
		if (thread->HasCallStackRef())
			return;

		//  Native @0x7C5485-@0x7C54D1 fills two parameter slots, in this
		//  order: params+0x24 = FindNode("TrafficCollisionProbe") and
		//  params+0x20 = FindNode("TrafficData"). The first is a real
		//  CollisionProbe (State_7C55A0 writes its dynamic/collision mask
		//  fields through the raw +0xC8/+0xE8 offsets), the second is the
		//  trafficsystem_vehicledata node the journal-9/0xA copies read.
		//  Keeping them in native order matters: the two slots have
		//  different layouts and writing probe offsets into the data node
		//  runs past its 80-byte NodeLogical allocation.
		int findArgs[2] = {0, (int)(uintptr_t)"TrafficCollisionProbe"};
		node->FindNode_Impl(findArgs);
		node->_86B4B0(8);
		params[0x24 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (thread->HasCallStackRef())
			return;

		findArgs[0] = 0;
		findArgs[1] = (int)(uintptr_t)"TrafficData";
		node->FindNode_Impl(findArgs);
		node->_86B4B0(7);
		params[0x20 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
	}

	//  Purpose: script-local helper @0x7C7A20 (cdecl (thread, 0);
	//  called by State_7C7BF0, objdump): sends -6 with {this} to the
	//  Cache params+0x290 node (@0x869E60); gated. When this node's
	//  params+0x40 word is 2 or 3 and the params+0x10 node's
	//  params+0x20 word equals the Cache params+0x258 node's
	//  params+0x24 word, sends -20 with that word to the Cache
	//  params+0x254 node, gated. Then restores this node as current,
	//  runs Helper_7C73A0 (gated), sends -10 with the params+0x10
	//  node and -12 with {this} to the Cache params+0x254 node's
	//  params+0x40 node (@0x869E60), gated between sends.
	static void VmCall_7C7A20(ScriptThread* thread, int)
	{
		if (!thread)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		uint32_t nodeWord = (uint32_t)(uintptr_t)node;
		SendScript(ParamNode(CacheScriptNode, 0x290), -6, &nodeWord);
		if (thread->HasCallStackRef())
			return;

		const uint32_t kind = params[0x40 / sizeof(uint32_t)];
		if (kind == 2 || kind == 3)
		{
			Node* const subNode = ParamNode(node, 0x10);
			const uint32_t subWord = subNode && subNode->m_Parameters
				? subNode->m_Parameters[0x20 / sizeof(uint32_t)] : 0;
			const uint32_t cacheWord = ParamWord(ParamNode(CacheScriptNode, 0x258), 0x24);
			if (subWord != 0 && subWord == cacheWord)
			{
				uint32_t tmp = cacheWord;
				SendScript(ParamNode(CacheScriptNode, 0x254), -20, &tmp);
				if (thread->HasCallStackRef())
					return;
			}
		}

		ScriptThread::CurrentScriptNode = node;
		Helper_7C73A0(thread, 0);
		if (thread->HasCallStackRef())
			return;

		Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40);
		uint32_t subNodeWord = (uint32_t)(uintptr_t)ParamNode(node, 0x10);
		SendScript(target, -10, &subNodeWord);
		if (thread->HasCallStackRef())
			return;

		uint32_t thisWord = (uint32_t)(uintptr_t)node;
		SendScript(target, -12, &thisWord);
	}

	//  Purpose: script-local helper @0x7C69F0 (cdecl (thread, 0);
	//  called by State_7C7B30 / State_7C7C10 / Helper_7C6DE0):
	//  rebuilds the Global[334] truth list via Helper_62F5D0 for the
	//  probe node at Cache params+0x3EC[params+0x3C] (journal 0xDB on
	//  Cache), seeded with the -2 send result to Cache params+0x290.
	//  It hides the pivot subtree with type-216 op 3 and, for every
	//  false entry of the truth list up to Common params+0x1B0, runs
	//  type-216 op 9 {poll-0x2B element, pivot list}. Finally, when the
	//  node has the Cache params+0x168 property and user-type bit 2, it
	//  sets the collision pivot (@0x67FC40) from element 100 of the
	//  poll-0x2B list. The working list is deleted on every path; the
	//  saved node stays in use after Helper_62F5D0 switches
	//  CurrentScriptNode to Common (native esi).
	static void VmCall_7C69F0(ScriptThread* thread, int)
	{
		if (!thread)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		if (!type334 || !type216)
			return;
		const int elem334 = ScriptTypeElemSize(334);
		const int elem216 = ScriptTypeElemSize(216);

		uint32_t listSlot = 0;        //  native L+0x30
		type334->ReturnNew(&listSlot);

		auto finish = [&]()
		{
			type334->Delete((char*)&listSlot);
		};

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xDB);
		Node* const probe =
			(Node*)(uintptr_t)CacheListElemWord(0x3EC, (int)params[0x3C / sizeof(uint32_t)]);
		if (!probe)
		{
			finish();
			return;
		}

		uint32_t pollList = 0;       //  native L+0x00
		PollWord_869E80(probe, 0x2B, pollList);
		probe->_86B4B0(0x2B);
		std::vector<char>* const pollVec = (std::vector<char>*)(uintptr_t)pollList;
		const int count = (pollVec && elem216 > 0)
			? (int)(pollVec->size() / (4 * (size_t)elem216)) : 0;
		if (count <= 0)
		{
			finish();
			return;
		}

		uint32_t sendResult = 0;     //  native L+0x04
		SendScript(ParamNode(CacheScriptNode, 0x290), -2, &sendResult);

		uint32_t helperBuf[3] = { 0, (uint32_t)(uintptr_t)node, sendResult };
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		vehicle_placeholder::Helper_62F5D0(thread, helperBuf);
		type334->Delete((char*)&listSlot);
		listSlot = helperBuf[0];

		if (thread->HasCallStackRef())
		{
			finish();
			return;
		}

		uint32_t pivotWord = (uint32_t)(uintptr_t)ModelGetPivotHideList(node);
		type216->PerformOperation(3, &pivotWord);

		const int bound = (int)ParamWord(CommonScriptNode, 0x1B0);
		for (int i = 0; i < bound; ++i)
		{
			if (ListStorageElemWord(listSlot, i, elem334) != 0)
				continue;
			pivotWord = (uint32_t)(uintptr_t)ModelGetPivotHideList(node);
			PollWord_869E80(probe, 0x2B, pollList);
			probe->_86B4B0(0x2B);
			const uint32_t pollElem = ListStorageElemWord(pollList, i, elem216);
			uint32_t op9[2] = { pollElem, (uint32_t)(uintptr_t)&pivotWord };
			type216->PerformOperation(9, op9);
		}

		int hasArgs[2] = {
			(int)sendResult,
			(int)ParamWord(CacheScriptNode, 0x168)
		};
		node->HasPropertyId(hasArgs);
		if (hasArgs[0] == 0 || (node->GetUserType() & 4) == 0)
		{
			finish();
			return;
		}

		PollWord_869E80(probe, 0x2B, pollList);
		probe->_86B4B0(0x2B);
		PlaceSetCollisionPivot(node, (short)ListStorageElemWord(pollList, 100, elem216));
		finish();
	}

	//  Purpose: real-bodied helper @0x62BF90 (cdecl (thread, buf);
	//  called by State_7C7C10 with the second buffer, objdump):
	//  buf[1] is the probe node, buf[0] the verdict. Writes 0 when
	//  buf[1] is null, else polls properties 0x2AF and 0x2D
	//  (@0x86A6A0) and writes 1 when the pair is (0, 8) or
	//  (0x12, 6), otherwise 0. The thread argument is unused.
	static void VmCall_62BF90(ScriptThread*, uint32_t* buf)
	{
		uint32_t result = 0;
		Node* const node = buf ? (Node*)(uintptr_t)buf[1] : nullptr;
		if (node && node->m_ScriptEntity)
		{
			uint32_t prop2AF = 0;
			uint32_t prop2D = 0;
			node->GetScriptEntityPropertyValue(0x2AF, (uint8_t*)&prop2AF);
			node->GetScriptEntityPropertyValue(0x2D, (uint8_t*)&prop2D);
			if ((prop2AF == 0 && prop2D == 8) || (prop2AF == 0x12 && prop2D == 6))
				result = 1;
		}
		if (buf)
			buf[0] = result;
	}

	//  Purpose: script-local helper @0x62F090 (cdecl (thread, buf);
	//  called by State_7C7C10 under CommonScriptNode): buf[1] is the
	//  probe node and buf[0] the verdict (1 for a null probe). Polls
	//  property 1 on the probe: when it is 2 and property 0x12 is 0 the
	//  verdict becomes 0 and it returns. Otherwise it converts the
	//  probe's forward direction to world space (@0x88C9C0) and bails
	//  with 0 unless the world y is > 0.01f. It restores
	//  CurrentScriptNode and runs Helper_62E230 (vehicle_ai) on
	//  {dir.x, probe, dir.z}; the verdict starts as (pair[0] == 0) and is
	//  cleared by a nonzero 0x122/0x123 trigger result while poll(1)==2,
	//  poll(0x34)==0 and poll(3) is set. Finally buf[0] = verdict.
	//  Null-chain guards are port-side (native dereferences unchecked).
	static void Helper_62F090(ScriptThread* thread, uint32_t* buf)
	{
		if (!thread || !buf)
			return;
		Node* const saved = ScriptThread::CurrentScriptNode;
		if (buf[1] == 0)
		{
			buf[0] = 1;
			return;
		}
		Node* const probe = (Node*)(uintptr_t)buf[1];
		uint32_t poll = 0;
		PollWord_869E80(probe, 1, poll);
		if (poll == 2)
		{
			PollWord_869E80(probe, 0x12, poll);
			if (poll == 0)
			{
				buf[0] = 0;
				return;
			}
		}

		const float one = 1.0f;
		int dirArgs[6] = { 0, 0, 0, 0, *(int*)&one, 0 };
		if (probe && (uintptr_t)probe >= 0x1000000 && ((uintptr_t)probe & 3) == 0)
			probe->ConvertDirectionToWorldSpace(dirArgs);
		if (!(0.01f < *(const float*)&dirArgs[1]))
		{
			buf[0] = 0;
			return;
		}

		auto pollProp = [](Node* n, uint32_t id, uint32_t& out)
		{
			out = 0;
			if (Node::IsLiveRegisteredNode(n) && n->m_ScriptEntity)
				n->GetScriptEntityPropertyValue((int)id, (uint8_t*)&out);
		};
		auto trigGlobal = [](Node* n, int id, void* args)
		{
			if (n)
				n->TriggerGlobalScript(id, args);
		};

		uint32_t pair[4] = { (uint32_t)dirArgs[0], buf[1], (uint32_t)dirArgs[2], 0 };
		ScriptThread::CurrentScriptNode = saved;
		vehicle_ai::Helper_62E230(thread, pair);
		bool ok = (pair[0] == 0);

		PollWord_869E80(probe, 1, poll);
		if (poll == 2)
		{
			PollWord_869E80(probe, 0x34, poll);
			if (poll == 0)
			{
				uint32_t probe3 = 0;
				PollWord_869E80(probe, 3, probe3);
				if (probe3 != 0)
				{
					PollWord_869E80(probe, 3, probe3);
					uint32_t prop372 = 0;
					pollProp((Node*)(uintptr_t)probe3, 0x372, prop372);
					trigGlobal((Node*)(uintptr_t)prop372, 0x122, &pair[0]);
					if (pair[0] != 0)
						ok = false;

					uint32_t probe3b = 0;
					PollWord_869E80(probe, 3, probe3b);
					uint32_t poll1 = 0;
					PollWord_869E80((Node*)(uintptr_t)probe3b, 1, poll1);
					bool proceed = (poll1 == 2);
					if (!proceed)
					{
						PollWord_869E80(probe, 3, probe3b);
						PollWord_869E80((Node*)(uintptr_t)probe3b, 1, poll1);
						proceed = (poll1 == 0x19);
					}
					if (proceed)
					{
						PollWord_869E80(probe, 3, probe3b);
						uint32_t prop372b = 0;
						pollProp((Node*)(uintptr_t)probe3b, 0x372, prop372b);
						trigGlobal((Node*)(uintptr_t)prop372b, 0x123, &pair[0]);
						if (pair[0] != 0)
							ok = false;
					}
				}
			}
		}
		buf[0] = ok ? 1u : 0u;
	}

	//  Purpose: script-local helper @0x7C6480 (cdecl (thread, 0);
	//  called by Helper_7C6840, objdump): copies this node's active
	//  texture set onto the params+0x10 node and journals 0x29/0x2A
	//  with it into that node's params+0xD4/+0xD8; copies this
	//  node's params+0x2C/+0x30/+0x34 vector into that node's
	//  params+0x3C; journals 0xF and stores params+0x30 into
	//  params+0x48; when params+0x48 and params+0x20 are set, copies
	//  the property words 0x28/0x2C/4/8/0xC/0x10/0x14/0x18/0x20/
	//  0x24 between them (journals 9/0xA/0/1/2/3/4/5/7/8); journals
	//  9 and stores params+0x28 into that node's params+0x38;
	//  journals 0x34 and zeroes its params+0x100; when the Cache
	//  params+0x3EC element at index params+0x3C exists (journal
	//  0xDB on Cache) polls its property 0x619 and journals 0x2D
	//  with the float into params+0xE4; journals 0x2C and zeroes
	//  params+0xE0; journals 0x33 and sets params+0xFC=1; journals
	//  0x20/0x21/0x36/0x22 copying params+0x3C into params
	//  0xB0/+0xB4/+0x108 and params+0x38 into +0xB8; sends -8 and
	//  -37 (@0x869E60) then TriggerScript(0x44, 0xAE, null) on the
	//  params+0x34 node when set, gated between steps.
	static void Helper_7C6480(ScriptThread* thread, int)
	{
		if (!thread)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const node10 = ParamNode(node, 0x10);
		if (!node10 || !node10->m_Parameters)
			return;
		uint32_t* const p10 = node10->m_Parameters;

		ModelSetActiveTextureSet(node10, (unsigned int)ModelGetActiveTextureSet(node));
		const uint32_t texSet29 = (uint32_t)ModelGetActiveTextureSet(node);
		node10->_86B4B0(0x29);
		p10[0xD4 / sizeof(uint32_t)] = texSet29;
		const uint32_t texSet2A = (uint32_t)ModelGetActiveTextureSet(node);
		node10->_86B4B0(0x2A);
		p10[0xD8 / sizeof(uint32_t)] = texSet2A;
		p10[0x3C / sizeof(uint32_t)] = params[0x2C / sizeof(uint32_t)];
		p10[0x40 / sizeof(uint32_t)] = params[0x30 / sizeof(uint32_t)];
		p10[0x44 / sizeof(uint32_t)] = params[0x34 / sizeof(uint32_t)];

		node->_86B4B0(0xF);
		params[0x48 / sizeof(uint32_t)] = p10[0x30 / sizeof(uint32_t)];

		Node* const node48 = ParamNode(node, 0x48);
		Node* const node20 = ParamNode(node, 0x20);
		if (node48 && node48->m_Parameters && node20 && node20->m_Parameters)
		{
			uint32_t* const p48 = node48->m_Parameters;
			uint32_t* const p20 = node20->m_Parameters;
			const int offsets[] = {0x28, 0x2C, 0x04, 0x08, 0x0C, 0x10, 0x14, 0x18, 0x20, 0x24};
			const uint32_t properties[] = {9, 0xA, 0, 1, 2, 3, 4, 5, 7, 8};
			for (int i = 0; i < 10; ++i)
			{
				const uint32_t value = p20[offsets[i] / sizeof(uint32_t)];
				node48->_86B4B0(properties[i]);
				p48[offsets[i] / sizeof(uint32_t)] = value;
			}
		}

		node10->_86B4B0(9);
		p10[0x38 / sizeof(uint32_t)] = params[0x28 / sizeof(uint32_t)];
		node10->_86B4B0(0x34);
		p10[0x100 / sizeof(uint32_t)] = 0;

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xDB);
		const uint32_t element = CacheListElemWord(0x3EC, (int)params[0x3C / sizeof(uint32_t)]);
		if (element != 0)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDB);
			Node* const elemNode = (Node*)(uintptr_t)element;
			float prop619 = 0.0f;
			if (elemNode && elemNode->m_ScriptEntity)
				elemNode->GetScriptEntityPropertyValue(0x619, (uint8_t*)&prop619);
			node10->_86B4B0(0x2D);
			p10[0xE4 / sizeof(uint32_t)] = *(const uint32_t*)&prop619;
		}

		node10->_86B4B0(0x2C);
		p10[0xE0 / sizeof(uint32_t)] = 0;
		node10->_86B4B0(0x33);
		p10[0xFC / sizeof(uint32_t)] = 1;

		node10->_86B4B0(0x20);
		p10[0xB0 / sizeof(uint32_t)] = params[0x3C / sizeof(uint32_t)];
		node10->_86B4B0(0x21);
		p10[0xB4 / sizeof(uint32_t)] = params[0x3C / sizeof(uint32_t)];
		node10->_86B4B0(0x36);
		p10[0x108 / sizeof(uint32_t)] = params[0x3C / sizeof(uint32_t)];
		node10->_86B4B0(0x22);
		p10[0xB8 / sizeof(uint32_t)] = params[0x38 / sizeof(uint32_t)];

		SendScript(node10, -8, nullptr);
		if (thread->HasCallStackRef())
			return;
		SendScript(node10, -37, nullptr);
		if (thread->HasCallStackRef())
			return;

		Node* const triggerNode = ParamNode(node10, 0x34);
		if (triggerNode)
			triggerNode->TriggerScript(0x44, 0xAE, nullptr);
	}

	//  Purpose: native @0x7C6130 (recursive, cdecl (thread, pair)):
	//  walks the vehicle slot list at Cache params+0x438 and resolves
	//  pair[0] to the next usable slot index (or 0x18 when none).
	//  pair = {out, currentIndex, forced}. Bumps the scene through
	//  TriggerScript(0x49,0x4E,{scene,4}), then for each slot applies
	//  the native occupancy/random filters. Receivers resolved from
	//  objdump: scene for the 0xA9F poll, Cache for the 0xEE journals,
	//  and ParamNode(ParamNode(cur,0x20),0x2C)->m_Parent for the
	//  property-3 poll.
	static void Helper_7C6130(ScriptThread* thread, int* pair)
	{
		if (!thread || !pair)
			return;
		Node* const cur = ScriptThread::CurrentScriptNode;
		if (!cur || !cur->m_Parameters)
			return;
		const int startIndex = pair[1];
		int result = -1;

		Entity* const scene = cur->GetScene();
		uint32_t buf[2] = { (uint32_t)(uintptr_t)scene, 4 };
		if (scene)
			((Node*)scene)->TriggerScript(0x49, 0x4E, (const uint8_t*)buf);
		if (thread->HasCallStackRef())
			return;
		if (buf[0] != 0)
		{
			Entity* const scene2 = cur->GetScene();
			uint32_t buf2[2] = { (uint32_t)(uintptr_t)scene2, 4 };
			if (scene2)
				((Node*)scene2)->TriggerScript(0x49, 0x4E, (const uint8_t*)buf2);
			uint32_t v = 0;
			PollWord_869E80((Node*)scene2, 0xA9F, v);
			result = (int)v;
			if (thread->HasCallStackRef())
				return;
		}

		int index = startIndex;
		uint32_t listWord = ParamWord(CacheScriptNode, 0x438);
		if (CacheScriptNode) CacheScriptNode->_86B4B0(0xEE);
		if (ListStorageElemWord(listWord, index, Global65ElemSize()) == 0 &&
		    result != index && pair[2] == 0)
		{
			ScriptThread::CurrentScriptNode = cur;
			int recPair[3] = { 0, index, 1 };
			Helper_7C6130(thread, recPair);
			result = recPair[0];
			index = recPair[0];
			if (thread->HasCallStackRef())
				return;
		}

		bool done = false;
		do
		{
			++index;
			bool generic = false;
			if (index < (int)ParamWord(CommonScriptNode, 0x1AC))
			{
				if (index == 0 || index == 8 || index == 10 || index == 0x11 ||
				    index == 0xE || index == 0x12 || index == 0xB)
				{
					generic = true;
				}
				else if (index == 0xC || index == 0x15 || index == 0x1C)
				{
					listWord = ParamWord(CacheScriptNode, 0x438);
					if (CacheScriptNode) CacheScriptNode->_86B4B0(0xEE);
					const bool occupied =
						ListStorageElemWord(listWord, index, Global65ElemSize()) != 0 ||
						result == index;
					float r = 0.0f;
					tBuiltin->Rand_number(&r);
					if (occupied && r < 0.1f)
					{
						done = true;
						Node* const n20 = ParamNode(cur, 0x20);
						Node* const n2c = n20
							? (Node*)(uintptr_t)ParamWord(n20, 0x2C) : nullptr;
						if (n2c && n2c->m_Parent)
						{
							Node* const recv = n2c->m_Parent;
							int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0x188) };
							recv->HasPropertyId(ga);
							if (ga[0] != 0)
							{
								uint32_t p = 0;
								PollWord_869E80(recv, 3, p);
								done = (int)p != 0;
							}
						}
					}
				}
				else if (index == 4 || index == 0x13)
				{
					listWord = ParamWord(CacheScriptNode, 0x438);
					if (CacheScriptNode) CacheScriptNode->_86B4B0(0xEE);
					const bool occupied =
						ListStorageElemWord(listWord, index, Global65ElemSize()) != 0 ||
						result == index;
					float r = 0.0f;
					tBuiltin->Rand_number(&r);
					if (occupied && r < 0.01f)
						done = true;
				}
				else
				{
					generic = true;
				}
			}
			else
			{
				index = 0;
				generic = true;
			}

			if (generic)
			{
				listWord = ParamWord(CacheScriptNode, 0x438);
				if (CacheScriptNode) CacheScriptNode->_86B4B0(0xEE);
				if (!(ListStorageElemWord(listWord, index, Global65ElemSize()) == 0 &&
				      result != index))
					done = true;
			}
		} while (index != startIndex && !done);

		listWord = ParamWord(CacheScriptNode, 0x438);
		if (CacheScriptNode) CacheScriptNode->_86B4B0(0xEE);
		if (ListStorageElemWord(listWord, index, Global65ElemSize()) == 0 && result != index)
			index = 0x18;
		*pair = index;
	}

	//  Purpose: script-local helper @0x7C6DE0 (cdecl (thread, 0);
	//  called by State_7C7B30 and State_7C7C10): resolves a free vehicle
	//  slot with Helper_7C6130 starting at Cache params+0x590 (the chosen
	//  index is journalled 0xC on this node and stored back into
	//  params+0x3C and Cache params+0x590). It then reads the Cache
	//  params+0x438 element at that index (journal 0xEE): a nonzero
	//  element triggers global 0x46 and finds its
	//  "kapowgroundplacement" child; a zero element runs the scene
	//  0x49/0x4E sends, polls 0xA9F against params+0x3C, and on a match
	//  re-sends and resolves the scene node's +0x44 parent, triggering
	//  global 0x46 with it. Both paths copy the negative world position of
	//  the resolved node into params+0x2C/0x30/0x34 (journal 0xA). It
	//  finishes by polling 0x21 on the Cache params+0x3EC element
	//  (journal 0xDB), picking a random texture set in [0, poll(0x2E)-1]
	//  (@0x484F80), applying the 7→8 / 3→4 / 1→4 texture-set fixups for
	//  params+0x3C 0/0xA/0x12, storing another random in params+0x38
	//  (journal 0xB), running VmCall_7C69F0, and firing
	//  TriggerScript(0x47, 0x48, null). Callstack gates return between
	//  the steps, as in the native body.
	static void Helper_7C6DE0(ScriptThread* thread, int)
	{
		if (!thread)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		int pair[3] = { 0, (int)ParamWord(CacheScriptNode, 0x590), 0 };
		Helper_7C6130(thread, pair);
		const int index = pair[0];
		node->_86B4B0(0xC);
		params[0x3C / sizeof(uint32_t)] = (uint32_t)index;
		if (thread->HasCallStackRef())
			return;

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x144);
		if (CacheScriptNode && CacheScriptNode->m_Parameters)
			CacheScriptNode->m_Parameters[0x590 / sizeof(uint32_t)] = (uint32_t)index;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xEE);
		uint32_t element = CacheListElemWord(0x438, index);

		uint32_t pollWord = 0;
		int trigBuf[2] = { 0, 0 };
		Node* node44 = nullptr;
		int findArgs[2] = { 0, 0 };
		int randBuf[2] = { 0, 0 };

		auto negatePosIntoParams = [&](Node* target)
		{
			Vector4f pos(0.0f, 0.0f, 0.0f, 0.0f);
			if (target)
				target->GetPos(pos);
			node->_86B4B0(0xA);
			const float nx = -pos.x;
			const float ny = -pos.y;
			const float nz = -pos.z;
			params[0x2C / sizeof(uint32_t)] = *(const uint32_t*)&nx;
			params[0x30 / sizeof(uint32_t)] = *(const uint32_t*)&ny;
			params[0x34 / sizeof(uint32_t)] = *(const uint32_t*)&nz;
		};

		if (element == 0)
		{
			trigBuf[0] = pair[0];
			trigBuf[1] = 4;
			Entity* const scene = node->GetScene();
			if (scene)
				((Node*)scene)->TriggerScript(0x49, 0x4E, (const uint8_t*)trigBuf);
			if (thread->HasCallStackRef())
				return;
			if (trigBuf[0] == 0)
				goto TAIL;

			PollProp_86A6A0((Node*)(uintptr_t)trigBuf[0], 0xA9F, pollWord);
			if ((int)pollWord != (int)params[0x3C / sizeof(uint32_t)])
				goto TAIL;

			trigBuf[1] = 4;
			Entity* const scene2 = node->GetScene();
			if (scene2)
				((Node*)scene2)->TriggerScript(0x49, 0x4E, (const uint8_t*)trigBuf);
			if (thread->HasCallStackRef())
				return;
			{
				Node* const trigNode = (Node*)(uintptr_t)trigBuf[0];
				node44 = trigNode ? trigNode->m_FirstChild : nullptr;
			}
			{
				uint32_t trigArgs[2] = { (uint32_t)(uintptr_t)node44, 4 };
				node->TriggerGlobalScript(0x46, trigArgs);
			}
			if (thread->HasCallStackRef())
				return;
			findArgs[0] = 0;
			findArgs[1] = (int)(uintptr_t)"kapowgroundplacement";
			if (node44)
				node44->FindNode_Impl(findArgs);
			negatePosIntoParams((Node*)(uintptr_t)findArgs[0]);
		}
		else
		{
			uint32_t trigArgs[2] = { element, 0 };
			node->TriggerGlobalScript(0x46, trigArgs);
			if (thread->HasCallStackRef())
				return;
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xEE);
			findArgs[0] = 0;
			findArgs[1] = (int)(uintptr_t)"kapowgroundplacement";
			{
				Node* const elemNode = (Node*)(uintptr_t)CacheListElemWord(0x438, index);
				if (elemNode)
					elemNode->FindNode_Impl(findArgs);
			}
			negatePosIntoParams((Node*)(uintptr_t)findArgs[0]);
		}
		if (thread->HasCallStackRef())
			return;

	TAIL:
		int range = 0;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xEE);
		{
			Node* const elemNode = (Node*)(uintptr_t)CacheListElemWord(0x438, index);
			if (elemNode)
			{
				uint32_t poll2E = 0;
				PollProp_86A6A0(elemNode, 0x2E, poll2E);
				range = (int)poll2E - 1;
			}
		}
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xDB);
		{
			Node* const elemNode = (Node*)(uintptr_t)CacheListElemWord(0x3EC, index);
			if (elemNode)
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xDB);
				PollWord_869E80(elemNode, 0x21, pollWord);
			}
		}

		int textureSet = 0;
		if (range > 0 && tBuiltin)
		{
			randBuf[0] = 0;
			randBuf[1] = range;
			tBuiltin->Rand_integer(randBuf);
			textureSet = randBuf[0];
		}
		ModelSetActiveTextureSet(node, (unsigned int)textureSet);
		if (params[0x3C / sizeof(uint32_t)] == 0 && ModelGetActiveTextureSet(node) == 7)
			ModelSetActiveTextureSet(node, 8);
		if (params[0x3C / sizeof(uint32_t)] == 0xA && ModelGetActiveTextureSet(node) == 3)
			ModelSetActiveTextureSet(node, 4);
		if (params[0x3C / sizeof(uint32_t)] == 0x12 && ModelGetActiveTextureSet(node) == 1)
			ModelSetActiveTextureSet(node, 4);

		randBuf[0] = 0;
		randBuf[1] = 3;
		if (tBuiltin)
			tBuiltin->Rand_integer(randBuf);
		node->_86B4B0(0xB);
		params[0x38 / sizeof(uint32_t)] = (uint32_t)randBuf[0];
		ScriptThread::CurrentScriptNode = node;
		VmCall_7C69F0(thread, 0);
		if (thread->HasCallStackRef())
			return;
		node->TriggerScript(0x47, 0x48, nullptr);
	}

	//  Purpose: script-local helper @0x7C73A0 (cdecl (thread, 0);
	//  called by State_7C7D20): journals 4 and sets params+0x14 = 1;
	//  with no params+0x10 node it journals 0xD and zeroes params+0x40.
	//  Otherwise it copies the fade threshold from params+0x10 onto this
	//  node (@0x53FA50/@0x540730), fires global 0x67 on that node's
	//  params+0x88 when set, and sends -33 / -10 through the
	//  params+0x10 and Cache params+0x254 chains when the params+0x20
	//  words differ. When the params+0x10 user type is clear and the
	//  node is not disabled it copies params+0x10's 0x3C/0x40/0x44 words
	//  into params+0x2C/0x30/0x34 (journal 0xA) and mirrors the
	//  params+0x48 node's words 0x28,0x2C,4..0x24 onto params+0x20
	//  (journals 9,0xA,0..8), then copies 0x38/0x108/0xB8 and the active
	//  texture set from params+0x10. The Cache params+0x438 element drives
	//  a global-0x46 argument (scene 0x49/0x4E send and 0xA9F poll when the
	//  slot is empty, falling back to slot 0x18). It then runs
	//  VmCall_7C69F0, TriggerScript(0x47,0x48,null), forces the LOD,
	//  copies world position/orientation from params+0x10 onto this node,
	//  sends -19/-6/-11 to Cache params+0x290, and finally sets user-type
	//  bit 2. Callstack gates return between the steps.
	static void Helper_7C73A0(ScriptThread* thread, int)
	{
		if (!thread)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		node->_86B4B0(4);
		params[0x14 / sizeof(uint32_t)] = 1;
		if (!ParamNode(node, 0x10))
		{
			node->_86B4B0(0xD);
			params[0x40 / sizeof(uint32_t)] = 0;
			return;
		}

		{
			Node* const node10 = ParamNode(node, 0x10);
			node->SetFadeThreshold(node10->GetFadeThreshold());
		}
		{
			Node* const node10 = ParamNode(node, 0x10);
			Node* const fadeNode = node10 ? ParamNode(node10, 0x88) : nullptr;
			if (fadeNode)
			{
				fadeNode->TriggerGlobalScript(0x67, nullptr);
				if (thread->HasCallStackRef())
					return;
			}
		}

		uint32_t word20 = 0;
		{
			Node* const node10 = ParamNode(node, 0x10);
			word20 = ParamWord(node10, 0x20);
		}
		if (word20 != 0 && word20 != ParamWord(ParamNode(CacheScriptNode, 0x258), 0x24))
		{
			Node* const node10 = ParamNode(node, 0x10);
			SendScript(node10, -33, nullptr);
			if (thread->HasCallStackRef())
				return;
			uint32_t arg = ParamWord(ParamNode(node, 0x10), 0x20);
			SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -10, &arg);
			if (thread->HasCallStackRef())
				return;
		}

		uint32_t userType10 = ParamWord(ParamNode(node, 0x10), 0x100);
		bool disabled = false;
		if (userType10 == 0)
		{
			node->IsDisabled(&disabled);
			userType10 = disabled ? 1u : 0u;
			if (!disabled)
				goto POSITION_COPY;
		}

		//  params+0x10 is typed/disabled: run the -6/-11 pair path.
		if (!ParamNode(CacheScriptNode, 0x290))
			goto TAIL;

		{
			uint32_t slot = (uint32_t)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			vehicle_ai::Helper_62E110AI(thread, (int*)&slot);
			if (thread->HasCallStackRef())
				return;
			slot = (uint32_t)(uintptr_t)ParamNode(node, 0x10);
			SendScript(ParamNode(CacheScriptNode, 0x290), -6, &slot);
			if (thread->HasCallStackRef())
				return;
			Node* const node20 = ParamNode(node, 0x20);
			if (node20)
			{
				node20->_86B4B0(9);
				if (node20->m_Parameters)
					node20->m_Parameters[0x28 / sizeof(uint32_t)] = 0;
			}
			slot = (uint32_t)(uintptr_t)node;
			SendScript(ParamNode(CacheScriptNode, 0x290), -11, &slot);
			if (thread->HasCallStackRef())
				return;
			goto TAIL;
		}

	POSITION_COPY:
		{
			uint32_t* const p10 =
				ParamNode(node, 0x10) ? ParamNode(node, 0x10)->m_Parameters : nullptr;
			const uint32_t a = p10 ? p10[0x3C / sizeof(uint32_t)] : 0;
			const uint32_t b = p10 ? p10[0x40 / sizeof(uint32_t)] : 0;
			const uint32_t c = p10 ? p10[0x44 / sizeof(uint32_t)] : 0;
			node->_86B4B0(0xA);
			params[0x2C / sizeof(uint32_t)] = a;
			params[0x30 / sizeof(uint32_t)] = b;
			params[0x34 / sizeof(uint32_t)] = c;
		}
		{
			Node* const node10 = ParamNode(node, 0x10);
			const uint32_t v30 = ParamWord(node10, 0x30);
			node->_86B4B0(0xF);
			params[0x48 / sizeof(uint32_t)] = v30;
			Node* const node48 = ParamNode(node, 0x48);
			Node* const node20 = ParamNode(node, 0x20);
			if (v30 != 0 && node48 && node20 && node48->m_Parameters && node20->m_Parameters)
			{
				const int offsets[] = {0x28, 0x2C, 4, 8, 0xC, 0x10, 0x14, 0x18, 0x1C, 0x20, 0x24};
				const uint32_t journals[] = {9, 0xA, 0, 1, 2, 3, 4, 5, 6, 7, 8};
				for (int i = 0; i < 11; ++i)
				{
					const uint32_t value =
						node48->m_Parameters[offsets[i] / sizeof(uint32_t)];
					node20->_86B4B0(journals[i]);
					node20->m_Parameters[offsets[i] / sizeof(uint32_t)] = value;
				}
			}
		}
		{
			Node* const node10 = ParamNode(node, 0x10);
			const uint32_t v38 = ParamWord(node10, 0x38);
			node->_86B4B0(9);
			params[0x28 / sizeof(uint32_t)] = v38;
			const uint32_t v108 = ParamWord(node10, 0x108);
			node->_86B4B0(0xC);
			params[0x3C / sizeof(uint32_t)] = v108;
			ModelSetActiveTextureSet(node, (unsigned int)ModelGetActiveTextureSet(node10));
			const uint32_t vB8 = ParamWord(node10, 0xB8);
			node->_86B4B0(0xB);
			params[0x38 / sizeof(uint32_t)] = vB8;
		}

		{
			uint32_t trigArg = 0;
			uint32_t sceneBuf[2] = { 0, 0 };
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xEE);
			uint32_t element = CacheListElemWord(0x438, (int)params[0x3C / sizeof(uint32_t)]);
			if (element != 0)
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xEE);
				trigArg = CacheListElemWord(0x438, (int)params[0x3C / sizeof(uint32_t)]);
			}
			else
			{
				Entity* const scene = node->GetScene();
				sceneBuf[0] = 0;
				sceneBuf[1] = 4;
				if (scene)
					((Node*)scene)->TriggerScript(0x49, 0x4E, (const uint8_t*)sceneBuf);
				if (thread->HasCallStackRef())
					return;
				Node* const trigNode = (Node*)(uintptr_t)sceneBuf[0];
				bool useChild = false;
				if (trigNode)
				{
					uint32_t poll = 0;
					PollProp_86A6A0(trigNode, 0xA9F, poll);
					if ((int)poll == (int)params[0x3C / sizeof(uint32_t)])
					{
						trigArg = (uint32_t)(uintptr_t)trigNode->m_FirstChild;
						useChild = true;
					}
				}
				if (!useChild)
				{
					node->_86B4B0(0xC);
					params[0x3C / sizeof(uint32_t)] = 0x18;
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0xEE);
					trigArg = CacheListElemWord(0x438, 0x18);
				}
			}
			node->TriggerGlobalScript(0x46, &trigArg);
		}
		if (thread->HasCallStackRef())
			return;

		ScriptThread::CurrentScriptNode = node;
		VmCall_7C69F0(thread, 0);
		if (thread->HasCallStackRef())
			return;
		node->TriggerScript(0x47, 0x48, nullptr);
		if (thread->HasCallStackRef())
			return;
		node->ForceLodCalculation();
		if (thread->HasCallStackRef())
			return;

		{
			Node* const node10 = ParamNode(node, 0x10);
			Vector4f pos(0.0f, 0.0f, 0.0f, 0.0f);
			if (node10)
				node10->GetWorldPos(pos);
			node->SetWorldPos((int*)&pos);
		}
		if (thread->HasCallStackRef())
			return;
		{
			Node* const node10 = ParamNode(node, 0x10);
			Orientation orient = {};
			if (node10)
				node10->GetWorldOrient((int*)&orient);
			node->SetWorldOrient(orient);
		}
		if (thread->HasCallStackRef())
			return;

		if (ParamNode(CacheScriptNode, 0x290))
		{
			uint32_t buf[2] = { (uint32_t)(uintptr_t)ParamNode(node, 0x10), (uint32_t)(uintptr_t)node };
			SendScript(ParamNode(CacheScriptNode, 0x290), -19, buf);
			if (thread->HasCallStackRef())
				return;
			buf[0] = (uint32_t)(uintptr_t)ParamNode(node, 0x10);
			buf[1] = (uint32_t)(uintptr_t)node;
			SendScript(ParamNode(CacheScriptNode, 0x290), -6, buf);
			if (thread->HasCallStackRef())
				return;
			buf[0] = (uint32_t)(uintptr_t)node;
			buf[1] = (uint32_t)(uintptr_t)node;
			SendScript(ParamNode(CacheScriptNode, 0x290), -11, buf);
			if (thread->HasCallStackRef())
				return;
		}

	TAIL:
		node->SetUserType((int)(node->GetUserType() | 4));
	}

	//  Purpose: script-local helper @0x7C6840 (cdecl
	//  (thread, 0); called by State_7C6D80, objdump): polls
	//  IsDisabled (@0x88C8D0, result overwritten dead by the
	//  GetWorldPos buffer), journals _86B4B0(4) and sets
	//  params+0x14 = 1, clears user-type bit 2
	//  (GetUserType @0x48F390 / SetUserType @0x48F3A0 on this
	//  node), copies this node's world pos/orient onto the
	//  params+0x10 node (SetWorldPos @0x88E600 /
	//  SetWorldOrient @0x88E660), gated; forces its LOD
	//  (ForceLodCalculation @0x88D0F0), gated; copies this
	//  node's LOD/fade thresholds onto it (GetLodThreshold
	//  @0x53FA20 / SetLodThreshold @0x5406A0, GetFadeThreshold
	//  @0x53FA50 / SetFadeThreshold @0x540730) and sets its
	//  slow-fade flag (@0x5A1890); runs Helper_7C6480, gated;
	//  when the Cache params+0x290 node exists, sends it -19
	//  with {this, params+0x10 node}, gated, then -6 with
	//  {this}, gated, then -11 with {params+0x10 node}
	//  (@0x869E60 sends). Null guards are port-side.
	static void Helper_7C6840(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;

		bool disabled = false;
		node->IsDisabled(&disabled);
		(void)disabled; //  overwritten dead by the pos buffer below
		node->_86B4B0(4);
		params[0x14 / sizeof(uint32_t)] = 1;
		node->SetUserType(node->GetUserType() & ~4);

		Node* subNode = ParamNode(node, 0x10);
		Vector4f worldPos;
		node->GetWorldPos(worldPos);
		if (subNode)
			subNode->SetWorldPos((int*)&worldPos);
		if (thread->HasCallStackRef())
			return;

		Orientation orient;
		node->GetWorldOrient((int*)&orient);
		if (subNode)
			subNode->SetWorldOrient(orient);
		if (thread->HasCallStackRef())
			return;

		if (subNode)
			subNode->ForceLodCalculation();
		if (thread->HasCallStackRef())
			return;

		if (subNode)
		{
			subNode->SetLodThreshold(node->GetLodThreshold());
			subNode->SetFadeThreshold(node->GetFadeThreshold());
			subNode->SetShouldSlowFade(true);
		}

		ScriptThread::CurrentScriptNode = node;
		Helper_7C6480(thread, 0);
		if (thread->HasCallStackRef())
			return;

		Node* cacheNode = ParamNode(CacheScriptNode, 0x290);
		if (!cacheNode)
			return;

		uint32_t buf[2] = {(uint32_t)(uintptr_t)node, (uint32_t)(uintptr_t)subNode};
		SendScript(cacheNode, -19, buf);
		if (thread->HasCallStackRef())
			return;

		uint32_t buf2[1] = {(uint32_t)(uintptr_t)node};
		SendScript(cacheNode, -6, buf2);
		if (thread->HasCallStackRef())
			return;

		uint32_t buf3[1] = {(uint32_t)(uintptr_t)subNode};
		SendScript(cacheNode, -11, buf3);
	}

	//  Purpose: park thread handler @0x7C54E0 (field_60;
	//  thread handler for methods 0x13A/0x13B/0x13C/0x144/
	//  0x161/0x2A9): AdjustStackSize(3) on state 0, states 1/2
	//  gate pop(2) with a stack-size decrement of 3 on the pop
	//  paths, park epilogue (state 1, Sleeping set /
	//  SleepRealTime clear, GetSceneTime, deadline -1).
	static void Handler_7C54E0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(3);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->DecrementStackSize();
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
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x13A (@0x7C5560,
	//  objdump): runs the helper @0x7C5350,
	//  then, when no saved callstack ref is set, sets this
	//  node's bound radius to 4.5f (PlaceHolder
	//  SetBoundRadius @0x5407D0) and slow-fade on
	//  (@0x5A1890). Ends with DecreaseStateMessageCount.
	static void State_7C5560(ScriptThread* thread, void*)
	{
		if (thread)
		{
			VmCall_7C5350(thread, 0);
			if (!thread->HasCallStackRef())
			{
				Node* node = ScriptThread::CurrentScriptNode;
				PlaceHolderSetBoundRadius(node, 4.5f);
				if (node)
					node->SetShouldSlowFade(true);
			}
			thread->DecreaseStateMessageCount();
		}
	}

	//  Purpose: paired state for method 0x13B (@0x7C55A0,
	//  objdump): when the params+0x24 sub-node exists, sets
	//  its raw word at +0xC8 to 1, calls property setter
	//  0xF3 = 15.0f ([0x9BEE9C], @0x86A6C0) on it, copies the
	//  Common params+0xD4 word into its raw word at +0xE8,
	//  gated; fires TriggerScript(0x3A, 0x3A, {this}) on it
	//  (@0x86A2B0), gated; then fires TriggerGlobalScript
	//  0x15C with {this} on the Cache params+0x254 node's
	//  params+0x70 node (@0x86A340). Ends with
	//  DecreaseStateMessageCount. Raw +0xC8/+0xE8 stores are
	//  native (trailer_ctrl probe precedent); null guards on
	//  the chain are port-side.
	static void State_7C55A0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			//  params+0x24 is the "TrafficCollisionProbe" child (VmCall_7C5350
			//  stores it first, in native order), a real CollisionProbe with
			//  m_DynamicMask at +0xC8 and the collision-mask word at +0xE8, so
			//  both raw stores below are in-bounds native accesses.
			Node* subNode = ParamNode(node, 0x24);
			if (subNode)
			{
				*(uint32_t*)((char*)subNode + 0xC8) = 1;
				float setterValue = 15.0f;
				subNode->CallPropertySetter(0xF3, &setterValue);
				if (CommonScriptNode && CommonScriptNode->m_Parameters)
					*(uint32_t*)((char*)subNode + 0xE8) =
						CommonScriptNode->m_Parameters[0xD4 / sizeof(uint32_t)];

				if (!thread->HasCallStackRef())
				{
					uint32_t buf = (uint32_t)(uintptr_t)node;
					subNode->TriggerScript(0x3a, 0x3a, (const uint8_t*)&buf);

					if (!thread->HasCallStackRef())
					{
						Node* target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x70);
						if (target)
							target->TriggerGlobalScript(0x15c, &buf);
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: fade-in thread handler @0x7C5660 (thread
	//  handler for methods 0x2AA/0x300; jump table
	//  @0x7C5898, objdump): state 0 adjusts 1 slot, zeroes
	//  slot 0 (the opacity accumulator), sets user-type bit
	//  2, traverse distance 200.0f, journals _86B4B0(4),
	//  zeroes params+0x14, clears flag mask 4 on this node
	//  under Common (Helper_62E1B0), then gate pop(1) entry
	//  applies mask Common params+0xAC; gate pop(2) entry
	//  falls to the params+0x44 check: clear -> exit body;
	//  set -> slot 0 = 0 and the accumulate path. States 3/4
	//  gate pop(4): slot 0 >= 1.0f -> exit body, else
	//  slot 0 += TimePassed * 2.0f clamped to 1.0f,
	//  ModelSetOpacity (@0x883FB0 mirror), state 3 frame-wait
	//  epilogue. States 5/6 gate pop(6) into the params+0x44
	//  check. Exit body: SetOpacity(1.0f), journal
	//  _86B4B0(0xE), params+0x44 = 0, state 5 +
	//  SetSleepTime(-1.0f, false). Pop paths decrement the
	//  stack size once and pop the callstack.
	static void Handler_7C5660(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;
		auto slotF0 = [&]() -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(0));
		};
		int result = 0;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(1);
			slotF0() = 0.0f;
			node->SetUserType(node->GetUserType() | 4);
			node->SetTraverseDistance(200.0f);
			node->_86B4B0(4);
			params[0x14 / sizeof(uint32_t)] = 0;

			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 4};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair);
			goto GATE1;
		}

		case 1:
			goto GATE1;

		case 2:
			goto GATE2;

		case 3:
		case 4:
			goto GATE4;

		case 5:
		case 6:
			goto GATE6;

		default:
			goto POP_EXIT;
		}

	GATE1:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, ParamWord(CommonScriptNode, 0xAC)};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair);
		}

	GATE2:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto CHECK44;

	GATE4:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		if (1.0f <= slotF0())
			goto EXIT_BODY;
		goto ACCUMULATE;

	GATE6:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(6);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	CHECK44:
		if (params[0x44 / sizeof(uint32_t)] == 0)
			goto EXIT_BODY;
		slotF0() = 0.0f;

	ACCUMULATE:
	{
		float value = Scene::TimePassed * 2.0f + slotF0();
		if (value > 1.0f)
			value = 1.0f;
		slotF0() = value;
		ModelSetOpacity(node, slotF0());
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;
	}

	EXIT_BODY:
		ModelSetOpacity(node, 1.0f);
		node->_86B4B0(0xE);
		params[0x44 / sizeof(uint32_t)] = 0;
		thread->GetCurrentStackElement()->m_Current = 5;
		thread->SetSleepTime(-1.0f, false);
		return;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x2AA (@0x7C58C0,
	//  objdump): journals _86B4B0(0xE) on this node, sets
	//  params+0x44 = 1, zeroes local slot 0, clears the
	//  Sleeping flag and sets the frame-wait deadline -1
	//  (thread+0x34 bit 24 / +0x30), then the
	//  DecreaseStateMessageCount tail.
	static void State_7C58C0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			node->_86B4B0(0xE);
			node->m_Parameters[0x44 / sizeof(uint32_t)] = 1;
			thread->CurrentLocalSlot(0) = 0;
			thread->ClearSleepingAndFrameWait();
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: opacity-init block of Handler_7C5910 at
	//  @0x7C5BA2 (objdump): SetOpacity(1.0f) on the
	//  params+0x10 node (ModelSetOpacity mirror), poll
	//  property 0x28 on its params+0x148 node
	//  (GetScriptEntityPropertyValue @0x86A6A0, seeded 1.0f)
	//  into local slot 0, then CallPropertySetter
	//  0x28 = 0.0f (@0x86A6C0) on that node. Null guards are
	//  port-side (native dereferences params+0x10 unchecked).
	static void OpacityInit_7C5BA2(ScriptThread* thread, Node* node)
	{
		Node* subNode = ParamNode(node, 0x10);
		if (!subNode || !thread)
			return;
		ModelSetOpacity(subNode, 1.0f);

		Node* propNode = ParamNode(subNode, 0x148);
		float value = 1.0f;
		if (propNode)
			propNode->GetScriptEntityPropertyValue(0x28, (uint8_t*)&value);
		thread->CurrentLocalSlot(0) = *(const int*)&value;

		float zero = 0.0f;
		if (propNode)
			propNode->CallPropertySetter(0x28, &zero);
	}

	//  Purpose: shared Cache-list trigger block of
	//  Handler_7C5910 (@0x7C5B1F and @0x7C5E62, objdump):
	//  polls property 1 on the Cache params+0x3EC element
	//  (index = params+0x10 node's params+0x108, via
	//  @0x869E80), takes the element at that index of the
	//  Cache params+0x414 list (GlobalScriptsArray[203]
	//  element size), then the Global65 element 8 of the
	//  buffer at [[element+4]+4], and fires
	//  TriggerGlobalScript(0xE6, {element, -1}) on the
	//  given params+0x88 node. Null guards are port-side.
	static void FireListTriggerE6(Node* subNode, Node* target88)
	{
		if (!subNode || !target88)
			return;
		const int index108 = (int)ParamWord(subNode, 0x108);
		Node* listElement = (Node*)(uintptr_t)CacheListElemWord(0x3EC, index108);

		uint32_t pollOut = 0;
		PollWord_869E80(listElement, 1, pollOut);

		DataType* const type203 = (DataType*)GlobalScriptsArray[203];
		const int elemSize203 = type203 ? *(const int*)((const char*)type203 + 0x24) : 0;
		uint32_t element2 = ListStorageElemWord(ParamWord(CacheScriptNode, 0x414),
		                                        (int)pollOut, elemSize203);

		const uint32_t element3 = ListStorageElemWord(element2, 8, Global65ElemSize());

		int buf[2] = {(int)element3, -1};
		target88->TriggerGlobalScript(0xE6, buf);
	}

	//  Purpose: main thread handler @0x7C5910 (thread handler
	//  for method 0x2AB; jump table @0x7C60F4, 15 states,
	//  objdump): documented structural skeleton with faithful
	//  gates/journals/calls. State 0 adjusts 5 slots, clears
	//  flag mask Common params+0xAC and mask 4 on this node
	//  under Common (Helper_62E180), gated; when
	//  params+0x10 is null it installs the 0x5910 -> 0x5660
	//  transition (@0x48CDF0, field_4=-1, dummy
	//  GlobalScriptsArray[168] [0xA3BA44]), gated. The
	//  fall-through journals _86B4B0(4), zeroes
	//  params+0x14, and when params+0x10 exists sweeps the
	//  Cache 0x3EC/0x414 lists (journals 0xDB/0xE5/0xDB on
	//  Cache, TriggerGlobalScript 0xE6 on its params+0x88
	//  node, gate pop(4)) then runs OpacityInit_7C5BA2;
	//  slot 1 cleared. The params+0x10-null path runs
	//  Helper_62E140 under Common, gate pop(5), state 6
	//  sleep -1. Otherwise the world-copy path mirrors the
	//  params+0x10 node's world pos/orient back onto this
	//  node (gates pop(7)/pop(8)), then the state-9 list
	//  re-check (property 4 poll, Cache 0x3EC element,
	//  params+0x20 chain word == 2, journals 0xE5/0xDB,
	//  0xE6 trigger, gate pop(10)). Slot 2 then records
	//  slot0 > property 0x28 of the params+0x148 node.
	//  States 11/12 (gate pop(12)) and the fall-through run
	//  the fade: slot 4 >= 1.0f -> journal 0xE,
	//  params+0x44 = 0, slot 1 = 1, back to the params+0x10
	//  check; else slot 4 += TimePassed * 2.0f clamped,
	//  SetOpacity(slot3 + slot4 clamped) on params+0x10
	//  when params+0x44 is set, CallPropertySetter
	//  0x28 = min(slot4, slot0) when slot 2 is set, state 11
	//  frame-wait epilogue. Pop paths decrement 5 slots and
	//  pop. Pure stack-slot temporaries of the native body
	//  (dead stores) are omitted.
	static void Handler_7C5910(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* params = node->m_Parameters;
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->CurrentLocalSlot(index));
		};
		auto slotI = [&](int index) -> int&
		{
			return thread->CurrentLocalSlot(index);
		};
		int result = 0;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(5);
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, ParamWord(CommonScriptNode, 0xAC)};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(thread, pair);
			goto GATE1;
		}

		case 1:
			goto GATE1;

		case 2:
			goto GATE2;

		case 3:
			goto GATE3_ONLY;

		case 4:
			goto GATE4_CASE;

		case 5:
			goto GATE5;

		case 6:
		case 7:
			goto GATE7;

		case 8:
			goto GATE8;

		case 9:
			goto GATE9;

		case 10:
			goto GATE10;

		case 11:
		case 12:
			goto GATE12;

		case 13:
		case 14:
			goto GATE14;

		default:
			goto POP_EXIT;
		}

	GATE1:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		{
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 4};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(thread, pair);
		}

	GATE2:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(2);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		if (ParamNode(node, 0x10) == nullptr)
		{
			thread->StoreMethodInformation(&Handler_7C5910, -1, &Handler_7C5660,
			                               node, (Scriptbaked*)GlobalScriptsArray[168]);
			if (thread->HasCallStackRef())
			{
				result = thread->PopFromStackAndSetCurrent(3);
				if (result == -1)
					goto POP_EXIT;
				if (result == 1)
					return;
			}
		}

	BODY_A:
		//  Fall-through body @0x7C5A37.
		node->_86B4B0(4);
		params[0x14 / sizeof(uint32_t)] = 0;
		{
			Node* subNode = ParamNode(node, 0x10);
			if (subNode)
			{
				Node* node88 = ParamNode(subNode, 0x88);
				if (node88)
				{
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0xDB);
					const uint32_t element = CacheListElemWord(0x3EC,
						(int)ParamWord(subNode, 0x108));
					if (element != 0)
					{
						if (CacheScriptNode)
						{
							CacheScriptNode->_86B4B0(0xE5);
							CacheScriptNode->_86B4B0(0xDB);
						}
						FireListTriggerE6(subNode, node88);
						if (thread->HasCallStackRef())
						{
							result = thread->PopFromStackAndSetCurrent(4);
							if (result == -1)
								goto POP_EXIT;
							if (result == 1)
								return;
						}
					}
				}
				OpacityInit_7C5BA2(thread, node);
			}
		}
		slotI(1) = 0;
		goto CHECK10;

	GATE3_ONLY:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto BODY_A;

	GATE4_CASE:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(4);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		OpacityInit_7C5BA2(thread, node);
		slotI(1) = 0;
		goto CHECK10;

	GATE5:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		thread->GetCurrentStackElement()->m_Current = 6;
		thread->SetSleepTime(-1.0f, false);
		return;

	GATE7:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(7);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto WORLD_POS;

	GATE8:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(8);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto WORLD_ORIENT;

	GATE9:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(9);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto LIST_RECHECK;

	GATE10:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(10);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto SLOT2_BLOCK;

	GATE12:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(12);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto FADE_CHECK;

	GATE14:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(14);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	CHECK10:
		if (ParamNode(node, 0x10) == nullptr)
		{
			uint32_t targetWord = (uint32_t)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, (int*)&targetWord);
			goto GATE5;
		}

	WORLD_POS:
	{
		Node* subNode = ParamNode(node, 0x10);
		if (!subNode)
			goto SLOT2_BLOCK;
		Vector4f worldPos;
		subNode->GetWorldPos(worldPos);
		node->SetWorldPos((int*)&worldPos);
	}

	GATE8_9:
		goto GATE8;

	WORLD_ORIENT:
	{
		Node* subNode = ParamNode(node, 0x10);
		if (subNode)
		{
			Orientation orient;
			subNode->GetWorldOrient((int*)&orient);
			node->SetWorldOrient(orient);
		}
	}

	LIST_RECHECK:
	{
		Node* subNode = ParamNode(node, 0x10);
		Node* node88 = subNode ? ParamNode(subNode, 0x88) : nullptr;
		if (!node88)
			goto SLOT2_BLOCK;

		uint32_t out4 = 0;
		PollWord_869E80(node88, 4, out4);
		if (out4 != 0)
			goto SLOT2_BLOCK;

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xDB);
		const uint32_t element = CacheListElemWord(0x3EC, (int)ParamWord(subNode, 0x108));
		if (element == 0)
			goto SLOT2_BLOCK;

		Node* node20 = ParamNode(subNode, 0x20);
		if (!node20)
			goto SLOT2_BLOCK;
		Node* node4C = ParamNode(node20, 0x4C);
		Node* node18a = node4C ? ParamNode(node4C, 0x18) : nullptr;
		const uint32_t chainWord = node18a ? ParamWord(node18a, 0x18) : 0;
		if (chainWord != 2)
			goto SLOT2_BLOCK;

		if (CacheScriptNode)
		{
			CacheScriptNode->_86B4B0(0xE5);
			CacheScriptNode->_86B4B0(0xDB);
		}
		FireListTriggerE6(subNode, node88);
		goto GATE10;
	}

	SLOT2_BLOCK:
		slotI(2) = 0;
	{
		Node* subNode = ParamNode(node, 0x10);
		Node* propNode = subNode ? ParamNode(subNode, 0x148) : nullptr;
		if (propNode)
		{
			float value = 0.0f;
			propNode->GetScriptEntityPropertyValue(0x28, (uint8_t*)&value);
			slotI(2) = (slotF(0) > value) ? 1 : 0;
		}
	}

		if (params[0x44 / sizeof(uint32_t)] == 1 || slotI(2) != 0)
		{
			if (slotI(1) == 0)
			{
				slotF(3) = ModelGetOpacity(node);
				slotF(4) = 0.0f;
				goto FADE_CHECK;
			}
		}

	SLEEP13:
		thread->GetCurrentStackElement()->m_Current = 13;
		thread->SetSleepTime(0.5f, false);
		return;

	FADE_CHECK:
		if (1.0f > slotF(4))
		{
			float value = Scene::TimePassed * 2.0f + slotF(4);
			if (value > 1.0f)
				value = 1.0f;
			slotF(4) = value;

			Node* subNode = ParamNode(node, 0x10);
			if (subNode)
			{
				if (params[0x44 / sizeof(uint32_t)] != 0)
				{
					float op = slotF(3) + slotF(4);
					if (op < 0.0f)
						op = 0.0f;
					if (op > 1.0f)
						op = 1.0f;
					ModelSetOpacity(subNode, op);
				}
				if (slotI(2) != 0)
				{
					Node* propNode = ParamNode(subNode, 0x148);
					if (propNode)
					{
						const float setterValue = slotF(4) < slotF(0) ? slotF(4) : slotF(0);
						propNode->CallPropertySetter(0x28, &setterValue);
					}
				}
			}

			thread->GetCurrentStackElement()->m_Current = 11;
			thread->SetFrameWait(thread->IsSceneTimeSynced()
				? Scene::TotalFrames + 1
				: Scene::NewFrameNumber + 1);
			return;
		}
		node->_86B4B0(0xE);
		params[0x44 / sizeof(uint32_t)] = 0;
		slotI(1) = 1;
		goto CHECK10;

	POP_EXIT:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x13C (@0x7C6C70,
	//  objdump): when params+0x10 holds a node tagged for
	//  unload (GetIsTaggedForUnload @0x88D490), journals
	//  _86B4B0(3), zeroes params+0x10, runs Helper_62E140 on
	//  this node under CommonScriptNode (disabling it), gated;
	//  journals 0xEE on Cache, reads element 24 of the Cache
	//  params+0x438 list into local slot 0, fires
	//  TriggerGlobalScript 0x46 with {element} on this node,
	//  gated; restores this node as current and runs
	//  Helper_7C69F0, gated; fires
	//  TriggerScript(0x47, 0x48, null), gated; then journals
	//  0xF and zeroes params+0x48. When params+0x10 is null
	//  or not tagged, jumps straight to the 0xF journal tail.
	//  Ends with DecreaseStateMessageCount.
	static void State_7C6C70(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		Node* target = ParamNode(node, 0x10);
		const bool tagged = target && target->GetIsTaggedForUnload();
		if (!tagged)
		{
			node->_86B4B0(0xF);
			params[0x48 / sizeof(uint32_t)] = 0;
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(3);
		params[0x10 / sizeof(uint32_t)] = 0;
		{
			uint32_t targetWord = (uint32_t)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, (int*)&targetWord);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xEE);
		const uint32_t element = CacheListElemWord(0x438, 24);
		thread->CurrentLocalSlot(0) = (int)element;
		node->TriggerGlobalScript(0x46, &element);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		ScriptThread::CurrentScriptNode = node;
		VmCall_7C69F0(thread, 0);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->TriggerScript(0x47, 0x48, nullptr);
		if (!thread->HasCallStackRef())
		{
			node->_86B4B0(0xF);
			params[0x48 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x300 (@0x7C6D80,
	//  objdump): SetOpacity(1.0f) on this node
	//  (ModelSetOpacity mirror of @0x883FB0), runs
	//  Helper_7C6840, then, when no saved callstack ref is
	//  set, installs the 0x5660 -> 0x5910 transition pair
	//  (@0x48CDF0, field_4=-1) with dummy
	//  GlobalScriptsArray[168] ([0xA3BA44]). Ends with
	//  DecreaseStateMessageCount.
	static void State_7C6D80(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && thread)
		{
			ModelSetOpacity(node, 1.0f);
			ScriptThread::CurrentScriptNode = node;
			Helper_7C6840(thread, 0);
			if (!thread->HasCallStackRef())
			{
				thread->StoreMethodInformation(&Handler_7C5660, -1, &Handler_7C5910,
				                               node, (Scriptbaked*)GlobalScriptsArray[168]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x7C7B30,
	//  objdump): when the params+0x20 sub-node exists,
	//  journals _86B4B0(9) on it and zeroes its
	//  params+0x28, then journals _86B4B0(0xA) on it and
	//  zeroes its params+0x2C. When the Cache params+0x290
	//  node exists, sends it -11 with {this} (@0x869E60),
	//  gated. Restores this node as current, runs
	//  Helper_7C6DE0, gated, restores current, runs
	//  Helper_7C69F0, gated, then installs
	//  the 0x54E0 -> 0x5660 transition pair (@0x48CE10,
	//  field_4=0) with dummy GlobalScriptsArray[168].
	//  Ends with DecreaseStateMessageCount.
	static void State_7C7B30(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			Node* subNode = ParamNode(node, 0x20);
			if (subNode)
			{
				subNode->_86B4B0(9);
				if (subNode->m_Parameters)
					subNode->m_Parameters[0x28 / sizeof(uint32_t)] = 0;
				subNode->_86B4B0(0xA);
				if (subNode->m_Parameters)
					subNode->m_Parameters[0x2C / sizeof(uint32_t)] = 0;
			}

			bool proceed = true;
			Node* cacheNode = ParamNode(CacheScriptNode, 0x290);
			if (cacheNode)
			{
				uint32_t buf = (uint32_t)(uintptr_t)node;
				SendScript(cacheNode, -11, &buf);
				proceed = !thread->HasCallStackRef();
			}

			if (proceed)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_7C6DE0(thread, 0);
				if (!thread->HasCallStackRef())
				{
					ScriptThread::CurrentScriptNode = node;
					VmCall_7C69F0(thread, 0);
					if (!thread->HasCallStackRef())
					{
						thread->StoreMethodInformation(&Handler_7C54E0, 0, &Handler_7C5660,
						                               node, (Scriptbaked*)GlobalScriptsArray[168]);
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x7C7BF0,
	//  objdump): runs the helper @0x7C7A20,
	//  then the DecreaseStateMessageCount tail.
	static void State_7C7BF0(ScriptThread* thread, void*)
	{
		if (thread)
		{
			VmCall_7C7A20(thread, 0);
			thread->DecreaseStateMessageCount();
		}
	}

	//  Purpose: paired state for method 0x2A9 (@0x7C7C10,
	//  objdump): when the Cache params+0x25C node's
	//  params+0x38 word equals 0x15, zeroes local slots 1/2
	//  and loops up to 20 times: increments slot 1, runs
	//  Helper_7C6DE0, gated to the Decrease tail;
	//  runs Helper_62F090 then @0x62BF90 on
	//  {out, node} buffers under Common; when
	//  the second result is nonzero and the first is zero,
	//  sets slot 2 = 1 and exits the loop. Otherwise a
	//  single Helper_7C6DE0 run. Both paths end with the
	//  fade tail: SetFadeThreshold(0.11f) ([0x3DE147AE])
	//  twice on this node (@0x540730). Ends with
	//  DecreaseStateMessageCount.
	static void State_7C7C10(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}

		Node* cache25C = ParamNode(CacheScriptNode, 0x25C);
		const bool mode15 = cache25C && ParamWord(cache25C, 0x38) == 0x15;
		if (!mode15)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_7C6DE0(thread, 0);
			if (!thread->HasCallStackRef())
			{
				const uint32_t fadeBits = 0x3DE147AE;
				const float fade = *(const float*)&fadeBits;
				node->SetFadeThreshold(fade);
				node->SetFadeThreshold(fade);
			}
			thread->DecreaseStateMessageCount();
			return;
		}

		thread->CurrentLocalSlot(1) = 0;
		thread->CurrentLocalSlot(2) = 0;
		while (thread->CurrentLocalSlot(2) == 0)
		{
			++thread->CurrentLocalSlot(1);
			ScriptThread::CurrentScriptNode = node;
			Helper_7C6DE0(thread, 0);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}

			//  Native buffers are {out, node} (probe node in word 1).
			uint32_t buf[2] = {0, (uint32_t)(uintptr_t)node};
			uint32_t buf2[2] = {0, (uint32_t)(uintptr_t)node};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62F090(thread, buf);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			VmCall_62BF90(thread, buf2);
			ScriptThread::CurrentScriptNode = node;

			if (buf2[0] != 0 && buf[0] == 0)
				thread->CurrentLocalSlot(2) = 1;
			if (thread->CurrentLocalSlot(1) >= 0x14)
				break;
		}

		const uint32_t fadeBits = 0x3DE147AE;
		const float fade = *(const float*)&fadeBits;
		node->SetFadeThreshold(fade);
		node->SetFadeThreshold(fade);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2AB (@0x7C7D20,
	//  objdump): runs Helper_7C73A0 with this node
	//  current, then, when no saved callstack ref is set,
	//  installs the 0x5910 -> 0x5660 transition pair
	//  (@0x48CDF0, field_4=-1) with dummy
	//  GlobalScriptsArray[168] ([0xA3BA44]). Ends with
	//  DecreaseStateMessageCount.
	static void State_7C7D20(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && thread)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_7C73A0(thread, 0);
			if (!thread->HasCallStackRef())
			{
				thread->StoreMethodInformation(&Handler_7C5910, -1, &Handler_7C5660,
				                               node, (Scriptbaked*)GlobalScriptsArray[168]);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("traffic_vehicle_placeholder", "PlaceHolder", false, true);

		//  *(inst+0x60) = @0x7C54E0 (objdump @0x7C7DAB).
		inst->SetField60(&Handler_7C54E0);

		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"8", 0);
		inst->AddMember(0x27f, (char*)"10", 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x281, (char*)"0", 0);
		inst->AddMember(0x1f0, nullptr, 0);
		inst->AddMember(0x626, nullptr, 0);
		inst->AddMember(0x627, nullptr, 0);
		inst->AddMember(0x628, (char*)"-10000", 0);
		inst->AddMember(0x629, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x36d, nullptr, 0);
		inst->AddMember(0x2af, (char*)"-1", 0);
		inst->AddMember(0x280, (char*)"0", 0);
		inst->AddMember(0xaa2, (char*)"false", 0);
		inst->AddMember(0x984, nullptr, 0);

		//  Method registrations in Create @0x7C7D60 (objdump):
		//  0x13A (thread @7C54E0, state @7C5560), 0x13B
		//  (@7C54E0/@7C55A0), 0x13C (@7C54E0/@7C6C70), 0x144
		//  (@7C54E0/@7C7BF0), 0x161 (@7C54E0/@7C7B30), 0x2A9
		//  (@7C54E0/@7C7C10), 0x2AA (@7C5660/@7C58C0), 0x2AB
		//  (@7C5910/@7C7D20), 0x300 (@7C5660/@7C6D80).
		//  All 9 method registrations are ported here.
		inst->AddMethod(0x13a, &Handler_7C54E0, &State_7C5560);
		inst->AddMethod(0x13b, &Handler_7C54E0, &State_7C55A0);
		inst->AddMethod(0x13c, &Handler_7C54E0, &State_7C6C70);
		inst->AddMethod(0x144, &Handler_7C54E0, &State_7C7BF0);
		inst->AddMethod(0x161, &Handler_7C54E0, &State_7C7B30);
		inst->AddMethod(0x2a9, &Handler_7C54E0, &State_7C7C10);
		inst->AddMethod(0x2aa, &Handler_7C5660, &State_7C58C0);
		inst->AddMethod(0x2ab, &Handler_7C5910, &State_7C7D20);
		inst->AddMethod(0x300, &Handler_7C5660, &State_7C6D80);

		//  Local registrations in Create (objdump):
		//  (@7C54E0, tEntity [0xA3CEE0]), (@7C54E0, tINTEGER
		//  [0xA3CEB8]), (@7C54E0, tTRUTH [0xA3CEC4]),
		//  (@7C5660, tNUMBER [0xA3CEC0]), (@7C5910, tNUMBER),
		//  (@7C5910, tTRUTH), (@7C5910, tTRUTH),
		//  (@7C5910, tNUMBER), (@7C5910, tNUMBER).
		inst->AddLocal(&Handler_7C54E0, tEntity);
		inst->AddLocal(&Handler_7C54E0, tINTEGER);
		inst->AddLocal(&Handler_7C54E0, tTRUTH);
		inst->AddLocal(&Handler_7C5660, tNUMBER);
		inst->AddLocal(&Handler_7C5910, tNUMBER);
		inst->AddLocal(&Handler_7C5910, tTRUTH);
		inst->AddLocal(&Handler_7C5910, tTRUTH);
		inst->AddLocal(&Handler_7C5910, tNUMBER);
		inst->AddLocal(&Handler_7C5910, tNUMBER);

		inst->CalculateSize();

		return inst;
	};
};

traffic_vehicle_placeholder::Create();
