//  destructable_object_placeholder -- native ctor @0x67F6D0
//  (field_60 handler @0x67BD80, parent "HavocPlaceHolder").
//  Members 12, methods 18, locals 24, distinct bodies 22
//  (+ unregistered helpers @0x67BB20, @0x67BCB0, @0x67DE10,
//  @0x67E320, @0x67E3E0, @0x67E5A0).
//
//  Purpose of the class: destructible placeholder state machine.
//  Handler_67BD80 parks with a 20-word frame holding a list(entity)
//  local; Handler_67D800 is the 14-state swap/broken pipeline
//  (Local_67BA90 restores opacity/lock, Local_67EF00 re-seats the
//  shared probe and collision pivot); the 0xD7 state sweeps a
//  QuadTreeQuery result list and fires 0xF6/0xF7/0xD7 on elements;
//  states 0x13A/0x300 install the partner handler after running
//  Helper_67E3E0 / Helper_67DE10. Global slot 375 (@0xA3BD80) is the
//  baked script the method pairs install against. Globals: Cache
//  @0xA3B58C, Common @0xA3B590, Current @0xA3B75C. List type 65
//  (@0xA3B8A8) and type 216 (@0xA3BB04) element walks use the
//  [[list+4]+4] + scale*index shape. Null guards are port-side
//  (native dereferences directly).
class destructable_object_placeholder : public Scriptbaked
{
public:
	//  Purpose: read the uint32_t at a node's parameters byteOffset
	//  (0 when node/params are null; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)] : 0;
	}

	//  Purpose: destructable_object_placeholder accessor shims whose headers are not visible in
	//  the script TU (or whose Model methods are private): asm-label
	//  shims to the repo implementations (mangled names verified with
	//  nm on the engine objects; goodie_placeholder precedent), called
	//  with the node as this.
	static void HavocSetIsLocked(Node* target, const bool value)
	{
		((destructable_object_placeholder*)(void*)target)->HavocSetIsLocked(value);
	}
	void HavocSetIsLocked(const bool value)
		asm("_ZN16HavocPlaceHolder11SetIsLockedEb");

	static void HavocSetPriority(Node* target, const int value)
	{
		((destructable_object_placeholder*)(void*)target)->HavocSetPriority(value);
	}
	void HavocSetPriority(const int value)
		asm("_ZN16HavocPlaceHolder11SetPriorityEi");

	static int HavocGetReplacePivotID(Node* target)
	{
		return ((destructable_object_placeholder*)(void*)target)->HavocGetReplacePivotID();
	}
	int HavocGetReplacePivotID()
		asm("_ZNK16HavocPlaceHolder17GetReplacePivotIDEv");

	static int HavocGetComID(Node* target)
	{
		return ((destructable_object_placeholder*)(void*)target)->HavocGetComID();
	}
	int HavocGetComID()
		asm("_ZNK16HavocPlaceHolder8GetComIDEv");

	static void HavocSetReplacePivotID(Node* target, const int value)
	{
		((destructable_object_placeholder*)(void*)target)->HavocSetReplacePivotID(value);
	}
	void HavocSetReplacePivotID(const int value)
		asm("_ZN16HavocPlaceHolder17SetReplacePivotIDEi");

	static void HavocSetComID(Node* target, const int value)
	{
		((destructable_object_placeholder*)(void*)target)->HavocSetComID(value);
	}
	void HavocSetComID(const int value)
		asm("_ZN16HavocPlaceHolder8SetComIDEi");

	static void HavocSetIsBroken(Node* target, const bool value)
	{
		((destructable_object_placeholder*)(void*)target)->HavocSetIsBroken(value);
	}
	void HavocSetIsBroken(const bool value)
		asm("_ZN16HavocPlaceHolder11SetIsBrokenEb");

	static void HavocSetDefaultParticleEffect(Node* target, const int value)
	{
		((destructable_object_placeholder*)(void*)target)->HavocSetDefaultParticleEffect(value);
	}
	void HavocSetDefaultParticleEffect(const int value)
		asm("_ZN16HavocPlaceHolder24SetDefaultParticleEffectE15eParticleEffect");

	static void PlaceUseModelBound(Node* target, const bool value)
	{
		((destructable_object_placeholder*)(void*)target)->PlaceUseModelBound(value);
	}
	void PlaceUseModelBound(const bool value)
		asm("_ZN11PlaceHolder13UseModelBoundEb");

	static void PlaceSetCollisionPivot(Node* target, const short value)
	{
		((destructable_object_placeholder*)(void*)target)->PlaceSetCollisionPivot(value);
	}
	void PlaceSetCollisionPivot(const short value)
		asm("_ZN11PlaceHolder17SetCollisionPivotEs");

	static void ModelSetActiveTextureSet(Node* target, const unsigned int value)
	{
		((destructable_object_placeholder*)(void*)target)->ModelSetActiveTextureSet(value);
	}
	void ModelSetActiveTextureSet(const unsigned int value)
		asm("_ZN5Model19SetActiveTextureSetEj");

	static short ModelGetActiveTextureSet(Node* target)
	{
		return ((destructable_object_placeholder*)(void*)target)->ModelGetActiveTextureSet();
	}
	short ModelGetActiveTextureSet()
		asm("_ZNK5Model19GetActiveTextureSetEv");

	static const int* ModelGetPivotHideList(Node* target)
	{
		return ((destructable_object_placeholder*)(void*)target)->ModelGetPivotHideList();
	}
	const int* ModelGetPivotHideList()
		asm("_ZN5Model16GetPivotHideListEv");

	static void ModelSetOpacity(Node* target, const float value)
	{
		((destructable_object_placeholder*)(void*)target)->ModelSetOpacity(value);
	}
	void ModelSetOpacity(const float value)
		asm("_ZN5Model10SetOpacityEf");

	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null when the slot is 0 or unaligned; port guard).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		const uint32_t word = ParamWord(node, byteOffset);
		if (word < 0x1000000 || (word & 3) != 0)
			return nullptr;
		return (Node*)(uintptr_t)word;
	}

	//  Purpose: interpret a raw word as a Node* (port guard).
	static Node* WordNode(const uint32_t word)
	{
		if (word < 0x1000000 || (word & 3) != 0)
			return nullptr;
		return (Node*)(uintptr_t)word;
	}

	//  Purpose: raw word at a native node byte offset (+0x10C/+0x114
	//  flag words, +0x11F broken byte) as the native bodies read them.
	static uint32_t RawWord(Node* node, int byteOffset)
	{
		return node ? *(const uint32_t*)((const char*)node + byteOffset) : 0;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk);
	//  out zeroed first, routed through the node's baked script.
	static void PollWord_869E80(Node* node, const int propertyId, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyId, (int*)&out);
	}

	//  Purpose: read one script-entity property word via
	//  GetScriptEntityPropertyValue (@0x86A6A0); out zeroed first.
	static void Poll86A6A0(Node* node, const int propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity)
			node->GetScriptEntityPropertyValue(propertyIndex, (uint8_t*)&out);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to the
	//  target node's script _48A7E0(node, scriptId, args).
	static void SendScript_869E60(Node* node, const int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: float bits of a value (for int-shaped script buffers).
	static uint32_t FBits(const float value)
	{
		return *(const uint32_t*)&value;
	}

	//  Purpose: one word of the current thread-local frame slot.
	static uint32_t& FrameWord(ScriptThread* thread, const int byteOffset)
	{
		return (uint32_t&)thread->CurrentLocalSlot(byteOffset / sizeof(uint32_t));
	}

	//  Purpose: float alias of a thread-local frame word.
	static float& FrameFloat(ScriptThread* thread, const int byteOffset)
	{
		return *(float*)&thread->CurrentLocalSlot(byteOffset / sizeof(uint32_t));
	}

	// Read the cached placeholder entry through the port's list storage.
	// The native header indirections do not describe its vector-backed lists.
	static uint32_t ListElemFromWord(const uint32_t listWord, DataType* type, const uint32_t imm)
	{
		if (!type || type->TypeId != DataType::TYPE_LIST)
			return 0;
		return static_cast<ListType*>(type)->ReadElementWord(listWord, (int)imm);
	}

	//  Purpose: Cache params+0x3F0 list element at scaled index imm,
	//  journaling 0xDC on CacheScriptNode first.
	static uint32_t Cache3F0Elem(const uint32_t imm)
	{
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xDC);
		return ListElemFromWord(ParamWord(CacheScriptNode, 0x3F0),
		                        (DataType*)GlobalScriptsArray[65], imm);
	}

	//  Purpose: native @0x62E110 enable-flag helper (per-file copy):
	//  bail when Common params+0x88 is set or target null; else
	//  SetFlags(flags & 0xFFE) on the target.
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		if (CommonScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: native @0x62E140 disable-flag helper (per-file copy):
	//  bail when target equals the current node's params+0x84,
	//  params+0x88 != 0, or target null; else
	//  SetFlags((flags & 0xFFE) | 1) on the target.
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	//  Purpose: native @0x62E180 pair-flag helper (per-file copy):
	//  when pair[0] is non-null, SetFlags((flags & 0xFFF) | pair[1]).
	static void Helper_62E180(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: native @0x62E1B0 pair-flag helper (per-file copy):
	//  when pair[0] is non-null, SetFlags((flags & ~mask) & 0xFFF).
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & ~pair[1]) & 0xFFF));
	}

	//  Purpose: native @0x48CE10 phase-0 StoreMethodInformation
	//  install against global slot 375 (@0xA3BD80).
	static void Install_48CE10(ScriptThread* thread, void (*threadFn)(ScriptThread*),
	                           void (*stateFn)(ScriptThread*), Node* node)
	{
		thread->StoreMethodInformation(threadFn, 0, stateFn, node,
		                               (Scriptbaked*)GlobalScriptsArray[375]);
	}

	//  Purpose: native @0x48CDF0 phase-(-1) StoreMethodInformation
	//  install against global slot 375 (@0xA3BD80).
	static void Install_48CDF0(ScriptThread* thread, void (*threadFn)(ScriptThread*),
	                           void (*stateFn)(ScriptThread*), Node* node)
	{
		thread->StoreMethodInformation(threadFn, -1, stateFn, node,
		                               (Scriptbaked*)GlobalScriptsArray[375]);
	}

	//  Purpose: park epilogue shared by Handler_67BD80: state=1,
	//  Sleeping set / SleepRealTime cleared, scene time read (native
	//  bit-25 test is dead after the flag update), sleep until -1.
	static void ParkEpilogue(ScriptThread* thread)
	{
		thread->SetCurrentStackState(1);
		thread->GetSceneTime();
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: frame-wait tail (native [0xA3DCE4]/[0xA3DCE0] selects):
	//  TotalFrames+1 when scene-time synced, else NewFrameNumber+1.
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: unregistered helper @0x67BB20 (called by
	//  Helper_67BCB0, State_67F570, State_67F600 with
	//  (thread, 0)): pair-flag 62E1B0 {node, CommonParams+0xAC}
	//  under CommonScriptNode; SetIsLocked(true) on the node; when
	//  params+0x18 node exists and its params+0x4C word node exists,
	//  fire 0x318 {0} on it; user-type |= 0x400 on the node; send -8
	//  {params+0x18 word} to the Cache+0x26C chain node; copy the
	//  journal 7 then stores the params+0x18 word bits into
	//  params+0x28 (native behaviour);
	//  mirror the active texture set onto the params+0x18 node; when
	//  that node's params+0x80 node exists, copy its world
	//  pos/orient onto this node. Saved-ref gates bail throughout.
	static void Helper_67BB20(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		uint32_t pair[2] = {(uint32_t)(uintptr_t)node,
		                    ParamWord(CommonScriptNode, 0xAC)};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E1B0(thread, pair);
		if (thread->HasCallStackRef())
			return;
		HavocSetIsLocked(node, true);
		Node* const node18 = ParamNode(node, 0x18);
		if (node18)
		{
			Node* const node18Params = ParamNode(node18, 0x18);
			Node* const node4C = node18Params ? ParamNode(node18Params, 0x4C) : nullptr;
			if (node4C)
			{
				uint32_t zero = 0;
				node4C->TriggerGlobalScript(0x318, &zero);
				if (thread->HasCallStackRef())
					return;
			}
		}
		node->SetUserType(node->GetUserType() | 0x400);
		{
			Node* const chain = ParamNode(ParamNode(CacheScriptNode, 0x26C), 0x18);
			uint32_t argsBuf[2] = {params[0x18 / sizeof(uint32_t)], 0};
			SendScript_869E60(chain, -8, argsBuf);
		}
		if (thread->HasCallStackRef())
			return;
		if (node18)
		{
			node->_86B4B0(7);
			params[0x28 / sizeof(uint32_t)] = params[0x18 / sizeof(uint32_t)];
		}
		ModelSetActiveTextureSet(node, ModelGetActiveTextureSet(node));
		if (node18)
		{
			Node* const node18Params = ParamNode(node18, 0x18);
			Node* const node80 = node18Params ? ParamNode(node18Params, 0x80) : nullptr;
			if (node80)
			{
				Vector4f wp;
				node80->GetWorldPos(wp);
				float posBuf[4] = {wp.x, wp.y, wp.z, 0.0f};
				node->SetWorldPos((int*)posBuf);
				if (thread->HasCallStackRef())
					return;
				float orientBuf[4] = {0.0f, 0.0f, 0.0f, 1.0f};
				node18->GetWorldOrient((int*)orientBuf);
				Orientation orient;
				((float*)&orient)[0] = orientBuf[0];
				((float*)&orient)[1] = orientBuf[1];
				((float*)&orient)[2] = orientBuf[2];
				((float*)&orient)[3] = orientBuf[3];
				node->SetWorldOrient(orient);
			}
		}
	}

	//  Purpose: unregistered helper @0x67BCB0 (called by
	//  State_67D6E0 with (thread, 0)): when the node's user-type
	//  bits ([node+0x10C]>>4 & 3) are 2 or 3, run Helper_67BB20 and
	//  send -10 {params+0x18 word} to the Cache+0x254 chain node
	//  (saved-ref gated); then send -12 {node} to the same chain.
	static void Helper_67BCB0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		const uint32_t selector = (RawWord(node, 0x10C) >> 4) & 3;
		if (selector == 2 || selector == 3)
		{
			Helper_67BB20(thread);
			if (thread->HasCallStackRef())
				return;
			Node* const chain = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x18);
			uint32_t argsBuf[2] = {node->m_Parameters[0x18 / sizeof(uint32_t)], 0};
			SendScript_869E60(chain, -10, argsBuf);
			if (thread->HasCallStackRef())
				return;
		}
		Node* const chain = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x18);
		uint32_t argsBuf[2] = {(uint32_t)(uintptr_t)node, 0};
		SendScript_869E60(chain, -12, argsBuf);
	}

	//  Purpose: unregistered helper @0x67E320 (called by
	//  Helper_67E3E0 with (thread, &out)): journal 0xDA on Cache,
	//  reads Cache+0x3E8 list element at the node index
	//  (([node+0x114]>>3)&0xFF), polls its property 0xAB9; sets
	//  priority 2 on the node (twice when the poll hit, 3 when user
	//  bit 9 ([node+0x10C]>>9 & 1) set); *out = [node+0x114] & 7.
	static void Helper_67E320(ScriptThread*, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xDA);
		uint32_t pollWord = 0;
		if (node)
		{
			const uint32_t idx = (RawWord(node, 0x114) >> 3) & 0xFF;
			const uint32_t elemWord = ListElemFromWord(
				ParamWord(CacheScriptNode, 0x3E8),
				(DataType*)GlobalScriptsArray[65], idx);
			if (elemWord != 0)
				Poll86A6A0(WordNode(elemWord), 0xAB9, pollWord);
			HavocSetPriority(node, 2);
			if (pollWord != 0)
				HavocSetPriority(node, 2);
			if (((RawWord(node, 0x10C) >> 9) & 1) != 0)
				HavocSetPriority(node, 3);
		}
		if (out)
			*out = (int)(RawWord(node, 0x114) & 7);
	}

	//  Purpose: unregistered helper @0x67E5A0 (called by
	//  State_67E690, State_67EDD0, Local_67EF00-block): journal 0xF1
	//  on Cache, reads Cache+0x444 list element at the node index;
	//  when present, type-216 op 3 on the node's pivot-hide list
	//  (@0x67B890), then type-216 op 9 {pivotHide, ReplacePivotID
	//  ([node+0x11F] bit0 set) or ComID}. No thread gates inside.
	static void Helper_67E5A0(ScriptThread*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xF1);
		if (!node)
			return;
		const uint32_t idx = (RawWord(node, 0x114) >> 3) & 0xFF;
		const uint32_t elemWord = ListElemFromWord(
			ParamWord(CacheScriptNode, 0x444),
			(DataType*)GlobalScriptsArray[65], idx);
		if (elemWord == 0)
			return;
		DataType* const type216 = (DataType*)GlobalScriptsArray[216];
		uint32_t pivotWord = (uint32_t)(uintptr_t)ModelGetPivotHideList(node);
		if (type216)
			type216->PerformOperation(3, &pivotWord);
		uint32_t idWord;
		if ((RawWord(node, 0x11F) & 1) != 0)
		{
			pivotWord = (uint32_t)(uintptr_t)ModelGetPivotHideList(node);
			idWord = (uint32_t)HavocGetReplacePivotID(node);
		}
		else
		{
			pivotWord = (uint32_t)(uintptr_t)ModelGetPivotHideList(node);
			idWord = (uint32_t)HavocGetComID(node);
		}
		uint32_t buf[2] = {idWord, (uint32_t)(uintptr_t)&pivotWord};
		if (type216)
			type216->PerformOperation(9, buf);
	}

	//  Purpose: unregistered helper @0x67E3E0 (called by
	//  State_67E650 with (thread, 0)): SetTraverseDistance(100) on
	//  the node, user-type |= 0x1000 then |= 0x400, pair-flag
	//  62E180 {node, 2} under CommonScriptNode (saved-ref gated);
	//  Cache+0x3E8 element at the node index: poll its 0x619 into
	//  params+0x24 (journal 0xDA on Cache, journal 6 on node),
	//  UseModelBound(true); when params+0x40 slot is 0, poll the
	//  element's 0x1A/0x1B into SetFadeThreshold/SetLodThreshold;
	//  journals 3/7 zero params+0x18/+0x28; Helper_67E320 then
	//  SetPriority(out); texture set 1 when ([node+0x114]&0x7F8)
	//  == 0x1A8 (saved-ref gated).
	static void Helper_67E3E0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		node->SetTraverseDistance(100.0f);
		node->SetUserType(node->GetUserType() | 0x1000);
		node->SetUserType(node->GetUserType() | 0x400);
		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 2};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E180(thread, pair);
		if (thread->HasCallStackRef())
			return;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xDA);
		const uint32_t idx = (RawWord(node, 0x114) >> 3) & 0xFF;
		const uint32_t elemWord = ListElemFromWord(
			ParamWord(CacheScriptNode, 0x3E8),
			(DataType*)GlobalScriptsArray[65], idx);
		uint32_t prop619 = 0;
		Poll86A6A0(WordNode(elemWord), 0x619, prop619);
		node->_86B4B0(6);
		params[0x24 / sizeof(uint32_t)] = prop619;
		PlaceUseModelBound(node, true);
		if (params[0x40 / sizeof(uint32_t)] == 0)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDA);
			uint32_t w1A = 0, w1B = 0;
			PollWord_869E80(WordNode(elemWord), 0x1A, w1A);
			node->SetFadeThreshold(*(const float*)&w1A);
			PollWord_869E80(WordNode(elemWord), 0x1B, w1B);
			node->SetLodThreshold(*(const float*)&w1B);
		}
		node->_86B4B0(3);
		params[0x18 / sizeof(uint32_t)] = 0;
		node->_86B4B0(7);
		params[0x28 / sizeof(uint32_t)] = 0;
		int outWord = 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_67E320(thread, &outWord);
		HavocSetPriority(node, outWord);
		if (thread->HasCallStackRef())
			return;
		if ((RawWord(node, 0x114) & 0x7F8) == 0x1A8)
			ModelSetActiveTextureSet(node, 1);
	}

	//  Purpose: unregistered helper @0x67DE10 (called by
	//  State_67EEC0 with (thread, 0)): pair-flag 62E180 {node,
	//  CommonParams+0xAC} under Common; SetIsLocked(true); clears
	//  user-type 0x400 bit; when params+0x18 node exists: reads its
	//  property 0x45 (_86A250 dispatch), sends -11 to it, journals
	//  0x2A on it, copies its params+0xBC float into its own
	//  params+0xBC, normalizes this node's world orientation onto
	//  it (SetWorldOrient), copies world pos onto it, forces its
	//  LOD, sets its render-order group from params+0x28 4-bit
	//  field ((word<<16)>>28), mirrors fade/lod thresholds and the
	//  active texture set, swaps 62E110/62E140 on its
	//  params+0x140/+0x13C nodes by the broken byte bit, sends -14
	//  {index} to it; when not broken, sends -6 {params+0x18} to
	//  the Cache+0x26C chain, then -7 {params+0x18, poll0xAB9!=0}
	//  to the Cache+0x27C chain via the Cache+0x3E8 element poll.
	//  Saved-ref gates bail throughout (native returns).
	static void Helper_67DE10(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		uint32_t pair[2] = {(uint32_t)(uintptr_t)node,
		                    ParamWord(CommonScriptNode, 0xAC)};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E180(thread, pair);
		if (thread->HasCallStackRef())
			return;
		HavocSetIsLocked(node, true);
		node->SetUserType(node->GetUserType() & ~0x400);
		Node* const node18 = ParamNode(node, 0x18);
		if (!node18)
			return;
		uint32_t buf45[2] = {0, 0};
		node18->_86A250(0x45, buf45);
		if (thread->HasCallStackRef())
			return;
		SendScript_869E60(node18, -11, nullptr);
		if (thread->HasCallStackRef())
			return;
		{
			const uint32_t bcWord = ParamWord(ParamNode(node18, 0x18), 0xBC);
			node18->_86B4B0(0x2A);
			if (node18->m_Parameters)
				node18->m_Parameters[0xBC / sizeof(uint32_t)] = buf45[0];
			(void)bcWord;
		}
		float orientBuf[4] = {0.0f, 0.0f, 0.0f, 1.0f};
		node->GetWorldOrient((int*)orientBuf);
		const float olen = sqrtf(orientBuf[0] * orientBuf[0] + orientBuf[1] * orientBuf[1] +
		                         orientBuf[2] * orientBuf[2] + orientBuf[3] * orientBuf[3]);
		if (olen > 0.0f)
		{
			const float inv = 1.0f / olen;
			orientBuf[0] *= inv; orientBuf[1] *= inv;
			orientBuf[2] *= inv; orientBuf[3] *= inv;
		}
		if (thread->HasCallStackRef())
			return;
		{
			Orientation orient;
			((float*)&orient)[0] = orientBuf[0];
			((float*)&orient)[1] = orientBuf[1];
			((float*)&orient)[2] = orientBuf[2];
			((float*)&orient)[3] = orientBuf[3];
			node18->SetWorldOrient(orient);
		}
		if (thread->HasCallStackRef())
			return;
		{
			Vector4f wp;
			node->GetWorldPos(wp);
			float posBuf[4] = {wp.x, wp.y, wp.z, 0.0f};
			node18->SetWorldPos((int*)posBuf);
		}
		if (thread->HasCallStackRef())
			return;
		node18->ForceLodCalculation();
		if (thread->HasCallStackRef())
			return;
		const int orderGroup = (int)(int32_t)(params[0x28 / sizeof(uint32_t)] << 16) >> 28;
		node18->SetRenderOrderGroup(orderGroup);
		node18->SetFadeThreshold(node->GetFadeThreshold());
		node18->SetFadeThreshold(node->GetFadeThreshold());
		node18->SetLodThreshold(node->GetLodThreshold());
		ModelSetActiveTextureSet(node18, ModelGetActiveTextureSet(node));
		const bool brokenBit = (RawWord(node, 0x11F) & 1) != 0;
		Node* const params18Node = ParamNode(node18, 0x18);
		uint32_t target140 = ParamWord(params18Node, 0x140);
		uint32_t target13C = ParamWord(params18Node, 0x13C);
		if (brokenBit)
		{
			int slot140 = (int)target140;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot140);
			if (thread->HasCallStackRef())
				return;
			int slot13C = (int)target13C;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot13C);
		}
		else
		{
			int slot140 = (int)target140;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot140);
			if (thread->HasCallStackRef())
				return;
			int slot13C = (int)target13C;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &slot13C);
		}
		if (thread->HasCallStackRef())
			return;
		{
			const uint32_t idx = (RawWord(node, 0x114) >> 3) & 0xFF;
			uint32_t argsBuf[2] = {idx, 0};
			SendScript_869E60(node18, -14, argsBuf);
		}
		if (thread->HasCallStackRef())
			return;
		if (brokenBit)
			return;
		{
			Node* const chain = ParamNode(ParamNode(CacheScriptNode, 0x26C), 0x18);
			uint32_t argsBuf[2] = {params[0x18 / sizeof(uint32_t)], 0};
			SendScript_869E60(chain, -6, argsBuf);
			(void)argsBuf;
		}
		if (thread->HasCallStackRef())
			return;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xDA);
		{
			const uint32_t idx = (RawWord(node, 0x114) >> 3) & 0xFF;
			const uint32_t elemWord = ListElemFromWord(
				ParamWord(CacheScriptNode, 0x3E8),
				(DataType*)GlobalScriptsArray[65], idx);
			Node* const chain = ParamNode(ParamNode(CacheScriptNode, 0x27C), 0x18);
			uint32_t pollAB9 = 0;
			if (elemWord != 0)
				Poll86A6A0(WordNode(elemWord), 0xAB9, pollAB9);
			uint32_t argsBuf[3] = {params[0x18 / sizeof(uint32_t)],
			                       (pollAB9 != 0) ? 1u : 0u, 0};
			SendScript_869E60(chain, -7, argsBuf);
		}
	}

	//  Purpose: thread handler @0x67BA90 (registered local; objdump):
	//  state 0 sets opacity 1.0 on the element node (@0x883FB0),
	//  pair-flag 62E1B0 {node, 4} under CommonScriptNode, then gates
	//  pop(1): saved-ref==0 falls into SetIsLocked(false) on the
	//  element node (@0x68B150) then PopFromCallstack; -1 pops, 1
	//  returns; state 1 enters at the gate; other states pop.
	static void Local_67BA90(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;
		if (state == 0)
		{
			if (node)
				ModelSetOpacity(node, 1.0f);
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 4};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair);
		}
		else if (state != 1)
		{
			thread->PopFromCallstack();
			return;
		}
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(1);
			if (r == 1)
				return;
			if (r == -1)
			{
				thread->PopFromCallstack();
				return;
			}
		}
		if (node)
			HavocSetIsLocked(node, false);
		thread->PopFromCallstack();
	}

	//  Purpose: field_60 / shared park handler @0x67BD80 (methods
	//  0xD7 first/0x105/0x13A/0x13B/0x13C/0x13D/0x144/0x161/0x300/
	//  0x319/0x31B/0x31C; objdump): state 0 adjusts by 20 words,
	//  ReturnNews a list(entity) local at frame+0x18
	//  (@0x4C8A50 on GlobalScriptsArray[65]), then parks; states
	//  1/2 gate pop(2): -1 -> special release (Delete the frame
	//  list @0x8718D0, stack -= 20, PopFromCallstack @0x48E470),
	//  1 -> parked return, no-ref/0 -> park; any other state takes
	//  the special release directly.
	static void Handler_67BD80(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		auto releaseSpecial = [&]() {
			if (list65)
				list65->Delete((char*)&FrameWord(thread, 0x18));
			for (int i = 0; i < 20; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		switch ((int)thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(20);
			if (list65)
				list65->ReturnNew((void*)&FrameWord(thread, 0x18));
			break;
		case 1:
		case 2:
			if (!thread->HasCallStackRef())
				break;
			{
				const int r = thread->PopFromStackAndSetCurrent(2);
				if (r == -1) { releaseSpecial(); return; }
				if (r == 1) return;
			}
			break;
		default:
			releaseSpecial();
			return;
		}
		ParkEpilogue(thread);
	}

	//  Purpose: paired state for method 0x13B @0x67BE40 (objdump):
	//  FindNode_Impl("chicken") on the current node, journal 5,
	//  params+0x20 = found word; when no saved callstack ref and a
	//  node was found, clears its user-type bit 0x20000; Decrease.
	static void State_67BE40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		int findArgs[2] = {0, (int)(uintptr_t)"chicken"};
		node->FindNode_Impl(findArgs);
		node->_86B4B0(5);
		node->m_Parameters[0x20 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (!thread->HasCallStackRef() && findArgs[0] != 0)
		{
			Node* const found = (Node*)(uintptr_t)findArgs[0];
			found->SetUserType(found->GetUserType() & ~0x20000);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xD7 (first) @0x67BEB0
	//  (objdump): switches on ([node+0x10C]>>4)&3 / args[0] float:
	//  ==2 sends -4 with args[4..0x28] (10 words) to the
	//  params+0x18 node and Decreases; float 0 runs Helper_62E140
	//  {node} under Common and Decreases. Otherwise: IsDisabled
	//  gate, node index ([node+0x114]>>3)&0xFF must be 0;
	//  Cache+0x3F0 elements 0x44/0x74 captured at frame+0x08 and
	//  fired 0xF6 {worldPos, worldOrient} / 0xF7 {node};
	//  QuadTreeQuery radius 4.0 ([0x9B355C]) / 0x440 into the
	//  frame+0x18 list; Helper_62E140 {node} under Common; sweep:
	//  per element IsDisabled and self-reference skips,
	//  frame+0x1C = 1.0 (15.0 [0x9BEE9C] when HasPropertyId
	//  Cache+0xE8 hits and dir from property 0x69F node), dir =
	//  wp(elem)-wp(node) at frame+0x20, |dir| frame+0x2C; when
	//  |dir| < frame+0x10 (4.0): jitter dir by
	//  (rand-0.5)*2 + y+3.5 ([0x9BE228]), frame+0x1C ==
	//  (4-|dir|)/4 * frame+0x1C, Cache+0x458 el5 property 0x191
	//  via journal 0xF6, normalized dir * frame+0x1C at
	//  frame+0x30; HasPropertyId Cache+0xCC gate: property 0 == 6
	//  fires 0xD7 {args0,args4,node,frame30vec,wp,1}; property 0
	//  == 0/0x13 fires 0xD7 with wp + dir*0.3 ([0x9B74EC]);
	//  property 0 == 0x13-other fires 0xD7 {args, wp, 1}. Saved-ref
	//  gates bail to Decrease; ends Decrease.
	static void State_67BEB0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto done = [&]() { thread->DecreaseStateMessageCount(); };
		const uint32_t selector = node ? (RawWord(node, 0x10C) >> 4) & 3 : 0;
		const uint32_t* const argsW = (const uint32_t*)args;
		const float argsFloat = argsW ? *(const float*)&argsW[0] : 0.0f;
		if (selector == 2)
		{
			uint32_t buf[11] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
			for (int i = 0; i < 10; ++i)
				buf[i] = argsW ? argsW[1 + i] : 0;
			Node* const node18 = node ? ParamNode(node, 0x18) : nullptr;
			SendScript_869E60(node18, -4, buf);
			done();
			return;
		}
		if (argsFloat == 0.0f)
		{
			int slot = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
			done();
			return;
		}
		if (!node || !node->m_Parameters)
		{
			done();
			return;
		}
		bool disabled = false;
		node->IsDisabled(&disabled);
		if (disabled)
		{
			done();
			return;
		}
		if (((RawWord(node, 0x114) >> 3) & 0xFF) != 0)
		{
			done();
			return;
		}
		uint32_t elemWord = Cache3F0Elem(0x44);
		FrameWord(thread, 0x08) = elemWord;
		if (elemWord != 0)
		{
			Vector4f wp;
			node->GetWorldPos(wp);
			float orientBuf[4] = {0.0f, 0.0f, 0.0f, 1.0f};
			node->GetWorldOrient((int*)orientBuf);
			float buf[7] = {wp.x, wp.y, wp.z, orientBuf[0],
			                orientBuf[1], orientBuf[2], orientBuf[3]};
			if (Node* elem = WordNode(elemWord))
				elem->TriggerGlobalScript(0xF6, buf);
			if (thread->HasCallStackRef())
			{
				done();
				return;
			}
		}
		elemWord = Cache3F0Elem(0x74);
		FrameWord(thread, 0x08) = elemWord;
		if (elemWord != 0)
		{
			int arg = (int)(uintptr_t)node;
			if (Node* elem = WordNode(elemWord))
				elem->TriggerGlobalScript(0xF7, &arg);
			if (thread->HasCallStackRef())
			{
				done();
				return;
			}
		}
		FrameFloat(thread, 0x10) = 4.0f;
		FrameWord(thread, 0x14) = 0x440;
		{
			Vector4f wp;
			node->GetWorldPos(wp);
			int query[8] = {0, (int)FBits(wp.x), (int)FBits(wp.y), (int)FBits(wp.z),
			                (int)FBits(FrameFloat(thread, 0x10)), FrameWord(thread, 0x14), 1, 0};
			if (tBuiltin)
				tBuiltin->QuadTreeQuery(query);
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (list65)
				list65->Delete((char*)&FrameWord(thread, 0x18));
			FrameWord(thread, 0x18) = (uint32_t)query[0];
		}
		if (thread->HasCallStackRef())
		{
			done();
			return;
		}
		{
			int slot = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
		if (thread->HasCallStackRef())
		{
			done();
			return;
		}
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		const uint32_t listWord = FrameWord(thread, 0x18);
		const uint32_t elemSize = list65
			? ((const uint32_t*)list65)[0x24 / sizeof(uint32_t)] : 0;
		const int count = (listWord >= 0x1000000 && elemSize != 0)
			? (int)(*(const uint32_t*)(uintptr_t)(listWord + 8) / elemSize) : 0;
		FrameWord(thread, 0x3C) = (uint32_t)-1;
		while (true)
		{
			const int counter = (int)FrameWord(thread, 0x3C) + 1;
			FrameWord(thread, 0x3C) = (uint32_t)counter;
			if (counter >= count)
				break;
			const uint32_t elemW = ListElemFromWord(listWord, list65, (uint32_t)counter);
			FrameWord(thread, 0x0C) = elemW;
			Node* const elem = WordNode(elemW);
			bool elemDisabled = false;
			if (elem)
				elem->IsDisabled(&elemDisabled);
			if (elemDisabled)
				continue;
			if (elemW == (argsW ? argsW[2] : 0))
				continue;
			FrameFloat(thread, 0x1C) = 1.0f;
			int hasArgs[2] = {0, (int)ParamWord(CacheScriptNode, 0xE8)};
			if (elem)
				elem->HasPropertyId(hasArgs);
			Vector4f vecA, vecB;
			if (hasArgs[0] != 0)
			{
				FrameFloat(thread, 0x1C) = 15.0f;
				uint32_t word69F = 0;
				Poll86A6A0(elem, 0x69F, word69F);
				if (Node* node69F = WordNode(word69F))
					node69F->GetWorldPos(vecA);
				node->GetWorldPos(vecB);
			}
			else
			{
				if (elem)
					elem->GetWorldPos(vecA);
				node->GetWorldPos(vecB);
			}
			FrameFloat(thread, 0x20) = vecA.x - vecB.x;
			FrameFloat(thread, 0x24) = vecA.y - vecB.y;
			FrameFloat(thread, 0x28) = vecA.z - vecB.z;
			if (thread->HasCallStackRef())
			{
				done();
				return;
			}
			const float dx = FrameFloat(thread, 0x20), dy = FrameFloat(thread, 0x24);
			const float dz = FrameFloat(thread, 0x28);
			const float len = sqrtf(dx * dx + dy * dy + dz * dz);
			FrameFloat(thread, 0x2C) = len;
			if (!(FrameFloat(thread, 0x10) > len))
				continue;
			float rand1 = 0.0f, rand2 = 0.0f;
			if (tBuiltin)
			{
				tBuiltin->Rand_number(&rand1);
				tBuiltin->Rand_number(&rand2);
			}
			FrameFloat(thread, 0x20) = dx + (rand1 - 0.5f) * 2.0f;
			FrameFloat(thread, 0x24) = dy + 3.5f;
			FrameFloat(thread, 0x28) = dz + (rand2 - 0.5f) * 2.0f;
			FrameFloat(thread, 0x1C) = ((FrameFloat(thread, 0x10) - len) /
			                            FrameFloat(thread, 0x10)) * FrameFloat(thread, 0x1C);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xF6);
			{
				Node* const list458 = ParamNode(CacheScriptNode, 0x458);
				const uint32_t elem458 = ListElemFromWord(
					(uint32_t)(uintptr_t)list458,
					(DataType*)GlobalScriptsArray[65], 5);
				uint32_t prop191 = 0;
				Poll86A6A0(WordNode(elem458), 0x191, prop191);
				(void)prop191;
			}
			{
				float nx = FrameFloat(thread, 0x20), ny = FrameFloat(thread, 0x24);
				float nz = FrameFloat(thread, 0x28);
				const float nlen = sqrtf(nx * nx + ny * ny + nz * nz);
				if (nlen > 0.0f)
				{
					const float inv = 1.0f / nlen;
					nx *= inv; ny *= inv; nz *= inv;
				}
				FrameFloat(thread, 0x30) = nx * FrameFloat(thread, 0x1C);
				FrameFloat(thread, 0x34) = ny * FrameFloat(thread, 0x1C);
				FrameFloat(thread, 0x38) = nz * FrameFloat(thread, 0x1C);
			}
			int hasArgs2[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			if (elem)
				elem->HasPropertyId(hasArgs2);
			if (hasArgs2[0] == 0)
				continue;
			uint32_t prop0 = 0;
			PollWord_869E80(elem, 0, prop0);
			if (prop0 == 6)
			{
				Vector4f wpE;
				if (elem)
					elem->GetWorldPos(wpE);
				uint32_t buf[11] = {FBits(argsFloat), argsW ? argsW[1] : 0,
					(uint32_t)(uintptr_t)node, FBits(FrameFloat(thread, 0x30)),
					FBits(FrameFloat(thread, 0x34)), FBits(FrameFloat(thread, 0x38)),
					FBits(wpE.x), FBits(wpE.y), FBits(wpE.z), 1, 0};
				if (elem)
					elem->TriggerGlobalScript(0xD7, buf);
			}
			else
			{
				uint32_t prop0b = 0;
				PollWord_869E80(elem, 0, prop0b);
				if (prop0b == 0)
				{
					uint32_t w698 = 0, w69D = 0;
					Poll86A6A0(elem, 0x698, w698);
					Poll86A6A0(elem, 0x69D, w69D);
					Vector4f wpE;
					if (elem)
						elem->GetWorldPos(wpE);
					float ndx = FrameFloat(thread, 0x20), ndy = FrameFloat(thread, 0x24);
					float ndz = FrameFloat(thread, 0x28);
					const float nlen = sqrtf(ndx * ndx + ndy * ndy + ndz * ndz);
					if (nlen > 0.0f)
					{
						const float inv = 1.0f / nlen;
						ndx *= inv; ndy *= inv; ndz *= inv;
					}
					uint32_t buf[4] = {FBits(wpE.x + ndx * 0.3f),
					                   FBits(wpE.y + ndy * 0.3f),
					                   FBits(wpE.z + ndz * 0.3f), 1};
					if (elem)
						elem->TriggerGlobalScript(0xD7, buf);
					(void)w698; (void)w69D;
				}
				else
				{
					uint32_t prop0c = 0;
					PollWord_869E80(elem, 0, prop0c);
					if (prop0c != 0x13)
						continue;
					Vector4f wpE;
					if (elem)
						elem->GetWorldPos(wpE);
					uint32_t buf[11] = {FBits(argsFloat), argsW ? argsW[1] : 0,
						(uint32_t)(uintptr_t)node, FBits(FrameFloat(thread, 0x30)),
						FBits(FrameFloat(thread, 0x34)), FBits(FrameFloat(thread, 0x38)),
						FBits(wpE.x), FBits(wpE.y), FBits(wpE.z), 1, 0};
					if (elem)
						elem->TriggerGlobalScript(0xD7, buf);
				}
			}
			if (thread->HasCallStackRef())
			{
				done();
				return;
			}
		}
		done();
	}

	//  Purpose: shared tier-map helper for States 0x67D420/0x67D520:
	//  tier = ([node+0x114]>>14)&3 -> frame index {0:0, 1:0xA,
	//  2:0x30, 3:0x9A} (native setne/dec/and 0x9A shape), stored
	//  at frame+0x40. Returns false when the flag bits
	//  ([node+0x114] ah & 0xC0) are clear (native skips the body).
	static bool TierIndex(ScriptThread* thread, Node* node)
	{
		if (!node)
			return false;
		const uint32_t flags = RawWord(node, 0x114);
		if (((flags >> 8) & 0xC0) == 0)
			return false;
		const uint32_t tier = (flags >> 14) & 3;
		uint32_t mapped = 0;
		if (tier == 1)
			mapped = 0xA;
		else if (tier == 2)
			mapped = 0x30;
		else if (tier == 3)
			mapped = 0x9A;
		FrameWord(thread, 0x40) = mapped;
		return true;
	}

	//  Purpose: paired state for method 0x319 @0x67D420 (objdump):
	//  when the node's flag tier bits are set, journals 0xDC on
	//  Cache, takes Cache+0x3F0 element at the tier index and
	//  fires 0xF8 {node, params+0x0C vec, 0,0,0, 1.0f} on it;
	//  Decrease tail either way.
	static void State_67D420(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && TierIndex(thread, node))
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			const uint32_t elemWord = ListElemFromWord(
				ParamWord(CacheScriptNode, 0x3F0),
				(DataType*)GlobalScriptsArray[65], FrameWord(thread, 0x40));
			uint32_t buf[8] = {(uint32_t)(uintptr_t)node,
				ParamWord(node, 0x0C), ParamWord(node, 0x10), ParamWord(node, 0x14),
				0, 0, 0, FBits(1.0f)};
			if (Node* elem = WordNode(elemWord))
				elem->TriggerGlobalScript(0xF8, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x31B @0x67D520 (objdump):
	//  when the node's flag tier bits are set, journals 0xDC on
	//  Cache, takes Cache+0x3F0 element at the tier index,
	//  TriggerScript(0x49, 0xFB, {node}) on it, and when no saved
	//  callstack ref, SetDefaultParticleEffect(0) on the node
	//  (@0x67B960); Decrease tail.
	static void State_67D520(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && TierIndex(thread, node))
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xDC);
			const uint32_t elemWord = ListElemFromWord(
				ParamWord(CacheScriptNode, 0x3F0),
				(DataType*)GlobalScriptsArray[65], FrameWord(thread, 0x40));
			int arg = (int)(uintptr_t)node;
			if (Node* elem = WordNode(elemWord))
				elem->TriggerScript(0x49, 0xFB, (const uint8_t*)&arg);
			if (!thread->HasCallStackRef())
				HavocSetDefaultParticleEffect(node, 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C @0x67D5F0 (objdump):
	//  when the params+0x18 node is tagged for unload
	//  (@0x88D490), journal 3, zero params+0x18, Helper_62E140
	//  {0,node} under Common (saved-ref gated to Decrease); then
	//  journal 4, FilterListPairEraseTaggedForUnload (@0x62F310)
	//  on {0, params+0x1C}, journal 4, Delete the params+0x1C list
	//  (@0x8718D0), store pair[0] back (saved-ref gated); then
	//  ClearNodePairIfTaggedForUnload (@0x629490) on
	//  {params+0x20} under Common, journal 5, store back; Decrease.
	static void State_67D5F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		Node* const node18 = ParamNode(node, 0x18);
		if (node18 && node18->GetIsTaggedForUnload())
		{
			node->_86B4B0(3);
			params[0x18 / sizeof(uint32_t)] = 0;
			uint32_t pair[2] = {0, (uint32_t)(uintptr_t)node};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, (int*)pair);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		node->_86B4B0(4);
		{
			uint32_t pair[2] = {0, params[0x1C / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			node->_86B4B0(4);
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			if (list65)
				list65->Delete((char*)&params[0x1C / sizeof(uint32_t)]);
			params[0x1C / sizeof(uint32_t)] = pair[0];
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t pair[2] = {0, params[0x20 / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(5);
			params[0x20 / sizeof(uint32_t)] = pair[0];
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 @0x67D6E0 (objdump):
	//  Helper_67BCB0(thread); Decrease tail.
	static void State_67D6E0(ScriptThread* thread, void*)
	{
		Helper_67BCB0(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x105 @0x67D700 (objdump):
	//  frame+0x44 = 0, *args = 0; Decrease tail (native tail-jumps
	//  to DecreaseStateMessageCount with the thread in ecx).
	static void State_67D700(ScriptThread* thread, void* args)
	{
		FrameWord(thread, 0x44) = 0;
		if (args)
			*(uint32_t*)args = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x31C @0x67D730 (objdump):
	//  Cache+0x444 element at the node index (journal 0xF1 on
	//  Cache); when the element exists: type-216 op 3 on the
	//  pivot-hide list, op 9 {pivotHide, ComID}, SetIsBroken(true)
	//  (@0x67BA40), SetCollisionPivot(ReplacePivotID when
	//  [node+0x11F] bit0 set else ComID) (@0x67FC40); Decrease.
	static void State_67D730(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xF1);
		if (node)
		{
			const uint32_t idx = (RawWord(node, 0x114) >> 3) & 0xFF;
			const uint32_t elemWord = ListElemFromWord(
				ParamWord(CacheScriptNode, 0x444),
				(DataType*)GlobalScriptsArray[65], idx);
			if (elemWord != 0)
			{
				DataType* const type216 = (DataType*)GlobalScriptsArray[216];
				uint32_t pivotWord = (uint32_t)(uintptr_t)ModelGetPivotHideList(node);
				if (type216)
					type216->PerformOperation(3, &pivotWord);
				const int comId = HavocGetComID(node);
				uint32_t pivotWord2 = (uint32_t)(uintptr_t)ModelGetPivotHideList(node);
				uint32_t buf[2] = {(uint32_t)comId, (uint32_t)(uintptr_t)&pivotWord2};
				if (type216)
					type216->PerformOperation(9, buf);
				HavocSetIsBroken(node, true);
				const int pivot = (RawWord(node, 0x11F) & 1)
					? HavocGetReplacePivotID(node)
					: HavocGetComID(node);
				PlaceSetCollisionPivot(node, (short)pivot);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: thread handler @0x67D800 (methods 0xD7 second/0x17B/
	//  0x184/0x2AB/0x302/0x31D thread; objdump jump table @0x67DB34,
	//  states 0x00..0x0D): state 0 adjusts by 4 words, pair-flag
	//  62E180 {node, 4} under Common; gate pop(1) -> frame-wait
	//  (state 2). States 2/3 gate pop(3): params+0x18 clear fires
	//  0x302 {0} on the node, gate pop(4), state 5 sleep -1; else
	//  the texture block: params+0x18 node SetActiveTextureSet
	//  (node's), send -15 {index} to it, gate pop(7),
	//  SetIsLocked(false). States 5/6 gate pop(6) into the texture
	//  block; state 4 enters the pop(4) tail; state 7 the pop(7)
	//  tail; states 0xC/0xD gate pop(0xD) into the install block.
	//  Install block: selector ([node+0x10C]>>4)&3 in {0,1} installs
	//  (Handler_67D800, Local_67BA90) phase -1 against slot 375
	//  (gate pop(8)); params+0x18 clear reinstalls (gate pop(9));
	//  params+0x18 params+0x80 node world pos/orient copy (gates
	//  pop(0xA)/pop(0xB)); ends state 0xC sleep 0.5s. Releases drop
	//  4 stack words then PopFromCallstack; parked returns are 1.
	static void Handler_67D800(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;
		auto release = [&]() {
			for (int i = 0; i < 4; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](const int words) -> int {
			if (!thread->HasCallStackRef())
				return 0;
			return thread->PopFromStackAndSetCurrent(words);
		};
		if (state > 0xD)
		{
			release();
			return;
		}
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (!params)
		{
			release();
			return;
		}

		if (state == 0)
		{
			thread->AdjustStackSize(4);
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 4};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(thread, pair);
		}
		if (state <= 1)
		{
			const int r = gate(1);
			if (r == -1) { release(); return; }
			if (r == 1) return;
			thread->SetCurrentStackState(2);
			FrameWaitTail(thread);
			return;
		}

		Node* const node18 = ParamNode(node, 0x18);
		if (state == 2 || state == 3)
		{
			const int r = gate(3);
			if (r == -1) { release(); return; }
			if (r == 1) return;
			if (!node18)
			{
				uint32_t zero = 0;
				node->TriggerGlobalScript(0x302, &zero);
				const int r4 = gate(4);
				if (r4 == -1) { release(); return; }
				if (r4 == 1) return;
				thread->SetCurrentStackState(5);
				thread->SetSleepTime(-1.0f, false);
				return;
			}
		}
		if (state == 4)
		{
			const int r = gate(4);
			if (r == -1) { release(); return; }
			if (r == 1) return;
			thread->SetCurrentStackState(5);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		if (state == 5 || state == 6)
		{
			const int r = gate(6);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}

		//  Texture block (states 2/3 with params+0x18, 5/6, 7).
		if (state == 2 || state == 3 || state == 5 || state == 6 || state == 7)
		{
			if (node18)
				ModelSetActiveTextureSet(node18, ModelGetActiveTextureSet(node));
			{
				const uint32_t idx = (RawWord(node, 0x114) >> 3) & 0xFF;
				uint32_t argsBuf[2] = {idx, 0};
				SendScript_869E60(node18, -15, argsBuf);
			}
			const int r = gate(7);
			if (r == -1) { release(); return; }
			if (r == 1) return;
			HavocSetIsLocked(node, false);
		}

		if (state == 0xC || state == 0xD)
		{
			const int r = gate(0xD);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}

		//  Install block.
		if (state <= 0xB || state == 0xC || state == 0xD)
		{
			const uint32_t selector = (RawWord(node, 0x10C) >> 4) & 3;
			if (selector == 0 || selector == 1)
			{
				Install_48CDF0(thread, &Handler_67D800, &Local_67BA90, node);
				const int r = gate(8);
				if (r == -1) { release(); return; }
				if (r == 1) return;
			}
			if (!node18)
			{
				Install_48CDF0(thread, &Handler_67D800, &Local_67BA90, node);
				const int r = gate(9);
				if (r == -1) { release(); return; }
				if (r == 1) return;
			}
			if (node18)
			{
				Node* const node80 = ParamNode(ParamNode(node18, 0x18), 0x80);
				if (node80)
				{
					Vector4f wp;
					node80->GetWorldPos(wp);
					float posBuf[4] = {wp.x, wp.y, wp.z, 0.0f};
					node->SetWorldPos((int*)posBuf);
					const int r = gate(0xA);
					if (r == -1) { release(); return; }
					if (r == 1) return;
					float orientBuf[4] = {0.0f, 0.0f, 0.0f, 1.0f};
					node18->GetWorldOrient((int*)orientBuf);
					Orientation orient;
					((float*)&orient)[0] = orientBuf[0];
					((float*)&orient)[1] = orientBuf[1];
					((float*)&orient)[2] = orientBuf[2];
					((float*)&orient)[3] = orientBuf[3];
					node->SetWorldOrient(orient);
					const int r2 = gate(0xB);
					if (r2 == -1) { release(); return; }
					if (r2 == 1) return;
				}
			}
			thread->SetCurrentStackState(0xC);
			thread->SetSleepTime(0.5f, false);
			return;
		}
		release();
	}

	//  Purpose: paired state for method 0x184 @0x67DB70 (objdump):
	//  fires 0x200 on the Cache+0x264->+0x18->+0x2C chain node with
	//  {node} (saved-ref gated); sweeps params+0x1C list (frame
	//  +0x08 counter, frame+0x04 element) firing 0x216 {3} per
	//  element, journaling 4 per pass (saved-ref gated); Decrease.
	static void State_67DB70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto done = [&]() { thread->DecreaseStateMessageCount(); };
		if (!node || !node->m_Parameters)
		{
			done();
			return;
		}
		{
			uint32_t* const cacheParams = CacheScriptNode ? CacheScriptNode->m_Parameters : nullptr;
			Node* target = nullptr;
			if (cacheParams)
			{
				Node* const n264 = (Node*)(uintptr_t)cacheParams[0x264 / sizeof(uint32_t)];
				Node* const n18 = ParamNode(n264, 0x18);
				target = n18 ? ParamNode(n18, 0x2C) : nullptr;
			}
			int arg = (int)(uintptr_t)node;
			if (target)
				target->TriggerGlobalScript(0x200, &arg);
		}
		if (thread->HasCallStackRef())
		{
			done();
			return;
		}
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		const uint32_t listWord = node->m_Parameters[0x1C / sizeof(uint32_t)];
		const uint32_t elemSize = list65
			? ((const uint32_t*)list65)[0x24 / sizeof(uint32_t)] : 0;
		const int count = (listWord >= 0x1000000 && elemSize != 0)
			? (int)(*(const uint32_t*)(uintptr_t)(listWord + 8) / elemSize) : 0;
		node->_86B4B0(4);
		FrameWord(thread, 0x08) = (uint32_t)-1;
		while (true)
		{
			const int counter = (int)FrameWord(thread, 0x08) + 1;
			FrameWord(thread, 0x08) = (uint32_t)counter;
			if (counter >= count)
				break;
			const uint32_t elemW = ListElemFromWord(listWord, list65, (uint32_t)counter);
			FrameWord(thread, 0x04) = elemW;
			int arg = 3;
			if (Node* elem = WordNode(elemW))
				elem->TriggerGlobalScript(0x216, &arg);
			if (thread->HasCallStackRef())
			{
				done();
				return;
			}
			node->_86B4B0(4);
		}
		done();
	}

	//  Purpose: paired state for method 0x31D @0x67DC80 (objdump):
	//  sends -8 {params+0x18 word} to the Cache+0x26C chain node;
	//  Decrease tail.
	static void State_67DC80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t word18 = ParamWord(node, 0x18);
		Node* const chain = ParamNode(ParamNode(CacheScriptNode, 0x26C), 0x18);
		SendScript_869E60(chain, -8, &word18);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x17B @0x67DCC0 (objdump):
	//  sweeps params+0x1C list (frame+0x0C counter, frame+0x04
	//  element) firing 0x227 {0} per element, journaling 4 before
	//  the counter seed and per pass (saved-ref gated); Decrease.
	static void State_67DCC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto done = [&]() { thread->DecreaseStateMessageCount(); };
		if (!node || !node->m_Parameters)
		{
			done();
			return;
		}
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		const uint32_t listWord = node->m_Parameters[0x1C / sizeof(uint32_t)];
		const uint32_t elemSize = list65
			? ((const uint32_t*)list65)[0x24 / sizeof(uint32_t)] : 0;
		const int count = (listWord >= 0x1000000 && elemSize != 0)
			? (int)(*(const uint32_t*)(uintptr_t)(listWord + 8) / elemSize) : 0;
		node->_86B4B0(4);
		FrameWord(thread, 0x0C) = (uint32_t)-1;
		while (true)
		{
			const int counter = (int)FrameWord(thread, 0x0C) + 1;
			FrameWord(thread, 0x0C) = (uint32_t)counter;
			if (counter >= count)
				break;
			const uint32_t elemW = ListElemFromWord(listWord, list65, (uint32_t)counter);
			FrameWord(thread, 0x04) = elemW;
			uint32_t zero = 0;
			if (Node* elem = WordNode(elemW))
				elem->TriggerGlobalScript(0x227, &zero);
			if (thread->HasCallStackRef())
			{
				done();
				return;
			}
			node->_86B4B0(4);
		}
		done();
	}

	//  Purpose: paired state for method 0xD7 (second) @0x67DD90
	//  (objdump): copies the 11-word args block verbatim and sends
	//  script -4 with it to the params+0x18 node; Decrease tail.
	static void State_67DD90(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t* const argsW = (const uint32_t*)args;
		uint32_t buf[11] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
		for (int i = 0; i < 11; ++i)
			buf[i] = argsW ? argsW[i] : 0;
		SendScript_869E60(node ? ParamNode(node, 0x18) : nullptr, -4, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A @0x67E650 (objdump):
	//  Helper_67E3E0(thread); when no saved callstack ref, installs
	//  (Handler_67BD80, Local_67BA90) phase 0 against slot 375 on
	//  the current node; Decrease tail.
	static void State_67E650(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_67E3E0(thread);
		if (!thread->HasCallStackRef())
			Install_48CE10(thread, &Handler_67BD80, &Local_67BA90, node);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 @0x67E690 (objdump):
	//  Cache+0x444 element at the node index (journal 0xF1 on
	//  Cache twice); when present fires 0x46 {elem} on the node,
	//  journals 8, zeroes params+0x2C vec, finds
	//  "KapowGroundPlacement" under the element into frame+0x00;
	//  when found: params+0x2C = its GetPos, SetPos(node,
	//  world-converted GetPos(node) - frame vec); then finds "CM"
	//  under the element into frame+0x00; when tier bits set and
	//  found: finds "Special_Pivot_01" under it into frame+0x04,
	//  params+0x0C vec = GetPos(frame0)+GetPos(frame4), fires
	//  0x319 {0} on the node; then TriggerScript(0x44,0x45,
	//  {frame0 word}) on the Cache+0x444 element twice, feeding
	//  SetReplacePivotID / SetComID on the node; Helper_67E5A0;
	//  SetCollisionPivot(ReplacePivotID|ComID by broken bit).
	//  When the first element is absent, fires 0x46 {element
	//  0xEC} instead. Saved-ref gates bail to Decrease; ends
	//  Decrease.
	static void State_67E690(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		auto done = [&]() { thread->DecreaseStateMessageCount(); };
		if (!node || !node->m_Parameters)
		{
			done();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		auto cache444Elem = [&]() -> Node* {
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xF1);
			const uint32_t idx = (RawWord(node, 0x114) >> 3) & 0xFF;
			return WordNode(ListElemFromWord(ParamWord(CacheScriptNode, 0x444),
			                                 (DataType*)GlobalScriptsArray[65], idx));
		};
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xF1);
		{
			const uint32_t idx = (RawWord(node, 0x114) >> 3) & 0xFF;
			const uint32_t elemWord = ListElemFromWord(
				ParamWord(CacheScriptNode, 0x444),
				(DataType*)GlobalScriptsArray[65], idx);
			if (elemWord == 0)
			{
				const uint32_t fallback = ListElemFromWord(
					ParamWord(CacheScriptNode, 0x444),
					(DataType*)GlobalScriptsArray[65], 0xEC);
				int arg = (int)fallback;
				node->TriggerGlobalScript(0x46, &arg);
				done();
				return;
			}
		}
		Node* const elem444 = cache444Elem();
		{
			int arg = (int)(uintptr_t)elem444;
			node->TriggerGlobalScript(0x46, &arg);
		}
		if (thread->HasCallStackRef())
		{
			done();
			return;
		}
		node->_86B4B0(8);
		params[0x2C / sizeof(uint32_t)] = 0;
		params[0x30 / sizeof(uint32_t)] = 0;
		params[0x34 / sizeof(uint32_t)] = 0;
		{
			Node* const elemAgain = cache444Elem();
			int findArgs[2] = {0, (int)(uintptr_t)"KapowGroundPlacement"};
			if (elemAgain)
				elemAgain->FindNode_Impl(findArgs);
			FrameWord(thread, 0x00) = (uint32_t)findArgs[0];
		}
		if (thread->HasCallStackRef())
		{
			done();
			return;
		}
		if (Node* found = WordNode(FrameWord(thread, 0x00)))
		{
			Vector4f posA;
			found->GetPos(posA);
			node->_86B4B0(8);
			params[0x2C / sizeof(uint32_t)] = FBits(posA.x);
			params[0x30 / sizeof(uint32_t)] = FBits(posA.y);
			params[0x34 / sizeof(uint32_t)] = FBits(posA.z);
			Vector4f posB;
			node->GetPos(posB);
			uint32_t conv[6] = {0, 0, 0, FBits(posB.x), FBits(posB.y), FBits(posB.z)};
			node->ConvertDirectionToWorldSpace((int*)conv);
			Vector4f outPos(*(const float*)&conv[0] - posA.x,
			                *(const float*)&conv[1] - posA.y,
			                *(const float*)&conv[2] - posA.z, 0.0f);
			node->SetPos(outPos);
			if (thread->HasCallStackRef())
			{
				done();
				return;
			}
		}
		{
			Node* const elemAgain = cache444Elem();
			int findArgs[2] = {0, (int)(uintptr_t)"CM"};
			if (elemAgain)
				elemAgain->FindNode_Impl(findArgs);
			FrameWord(thread, 0x00) = (uint32_t)findArgs[0];
		}
		if (thread->HasCallStackRef())
		{
			done();
			return;
		}
		if (((RawWord(node, 0x114) >> 8) & 0xC0) != 0 &&
		    FrameWord(thread, 0x00) != 0)
		{
			Node* const found2 = WordNode(FrameWord(thread, 0x00));
			int findArgs[2] = {0, (int)(uintptr_t)"Special_Pivot_01"};
			if (found2)
				found2->FindNode_Impl(findArgs);
			FrameWord(thread, 0x04) = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
			{
				done();
				return;
			}
			if (FrameWord(thread, 0x00) != 0)
			{
				Vector4f posA, posB;
				if (found2)
					found2->GetPos(posA);
				if (Node* found3 = WordNode(FrameWord(thread, 0x04)))
					found3->GetPos(posB);
				node->_86B4B0(2);
				params[0x0C / sizeof(uint32_t)] = FBits(posA.x + posB.x);
				params[0x10 / sizeof(uint32_t)] = FBits(posA.y + posB.y);
				params[0x14 / sizeof(uint32_t)] = FBits(posA.z + posB.z);
				uint32_t zero = 0;
				node->TriggerGlobalScript(0x319, &zero);
				if (thread->HasCallStackRef())
				{
					done();
					return;
				}
			}
		}
		{
			//  Model::FindPivot(@88A110) reads args[1] as the pivot name and
			//  writes the pivot index to args[0]. GOG @0x67EC78/@0x67EC98
			//  passes {"Replace_Model"} then {"CM"} in a two-word buffer.
			Node* const elemAgain = cache444Elem();
			int trigBuf[2] = { 0, (int)(uintptr_t)"Replace_Model" };
			if (elemAgain)
				elemAgain->TriggerScript(0x44, 0x45, (const uint8_t*)trigBuf);
			HavocSetReplacePivotID(node, trigBuf[0]);
		}
		if (thread->HasCallStackRef())
		{
			done();
			return;
		}
		{
			Node* const elemAgain = cache444Elem();
			int trigBuf[2] = { 0, (int)(uintptr_t)"CM" };
			if (elemAgain)
				elemAgain->TriggerScript(0x44, 0x45, (const uint8_t*)trigBuf);
			HavocSetComID(node, trigBuf[0]);
		}
		if (thread->HasCallStackRef())
		{
			done();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_67E5A0(thread);
		if (thread->HasCallStackRef())
		{
			done();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		{
			const int pivot = (RawWord(node, 0x11F) & 1)
				? HavocGetReplacePivotID(node)
				: HavocGetComID(node);
			PlaceSetCollisionPivot(node, (short)pivot);
		}
		done();
	}

	//  Purpose: paired state for method 0x13D @0x67EDD0 (objdump):
	//  Helper_67E5A0(thread); when no saved callstack ref and
	//  params+0x18 exists, swaps 62E110/62E140 on its
	//  params+0x140/+0x13C nodes under CommonScriptNode by the
	//  broken byte bit ([node+0x11F]&1: 110 then 140, else 140 then
	//  110), saved-ref gated; Decrease tail.
	static void State_67EDD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_67E5A0(thread);
		if (!thread->HasCallStackRef() && node && node->m_Parameters &&
		    node->m_Parameters[0x18 / sizeof(uint32_t)] != 0)
		{
			Node* const node18 = ParamNode(node, 0x18);
			Node* const params18Node = node18 ? ParamNode(node18, 0x18) : nullptr;
			const bool brokenBit = (RawWord(node, 0x11F) & 1) != 0;
			uint32_t target140 = ParamWord(params18Node, 0x140);
			uint32_t target13C = ParamWord(params18Node, 0x13C);
			if (brokenBit)
			{
				int slot140 = (int)target140;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, &slot140);
				if (!thread->HasCallStackRef())
				{
					int slot13C = (int)target13C;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E140(thread, &slot13C);
				}
			}
			else
			{
				int slot140 = (int)target140;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &slot140);
				if (!thread->HasCallStackRef())
				{
					int slot13C = (int)target13C;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E110(thread, &slot13C);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x300 @0x67EEC0 (objdump):
	//  Helper_67DE10(thread); when no saved callstack ref, installs
	//  (Handler_67BD80, Handler_67D800) phase 0 against slot 375 on
	//  the current node; Decrease tail.
	static void State_67EEC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_67DE10(thread);
		if (!thread->HasCallStackRef())
			Install_48CE10(thread, &Handler_67BD80, &Handler_67D800, node);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: thread handler @0x67EF00 (registered local, 7-word
	//  frame; objdump jump table @0x67F528, states 0x00..0x10):
	//  state 0 adjusts by 7, clears user-type 0x400 on the element
	//  node, then the shared tail: GetLod > 6 runs
	//  SetIsBroken(false), journal 7, params+0x28 = 0,
	//  Helper_67E5A0, SetCollisionPivot, gate pop(2), state 3
	//  frame-wait; GetLod <= 6 sets state 0xE sleep -1. Gates
	//  pop(4)/pop(5) bracket GetSharedProbe(&frame+0) and firing
	//  0xB8 {0} on the probe node; gate pop(6): SetPos(probe,
	//  elemNode pos), probe+0xF0 float = 0.2 ([0x9B3B90]); gate
	//  pop(7): CallPropertySetter(0xF3, {5.0f} [0x9BBEC8]) on the
	//  probe, probe+0xE8 = CommonParams+0xBC word; gate pop(8):
	//  TriggerScript(0x3A,0x3A,{node}) on the probe; gate pop(9):
	//  TriggerScript(0x44,0xAE,nullptr); gate pop(0xA):
	//  frame+0x04 = GetWorldPos(node); gate pop(0xB):
	//  frame+0x10 = frame+0x04 - up*3.6 ([0x9C23E0]);
	//  TriggerScript(0x47,0xB1,{-1,frame+0x10 vec,probe word}) on
	//  the probe; when the result word is 0: SetUserType |= 0x400,
	//  installs (Local_67EF00, Local_67BA90) phase -1, gate
	//  pop(0x10) then release; else SetIsBroken(true),
	//  Helper_67E5A0, SetCollisionPivot (gates pop(0xC)/pop(0xD)),
	//  state 0xE sleep -1. Releases drop 7 words then pop.
	static void Local_67EF00(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		const int state = (int)thread->GetCurrentStackElement()->m_Current;
		auto release = [&]() {
			for (int i = 0; i < 7; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](const int words) -> int {
			if (!thread->HasCallStackRef())
				return 0;
			return thread->PopFromStackAndSetCurrent(words);
		};
		if (state > 0x10 || !node)
		{
			release();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		if (state == 0)
		{
			thread->AdjustStackSize(7);
			node->SetUserType(node->GetUserType() & ~0x400);
		}

		if (state == 0 || state == 1 || state == 2 || state == 0xE || state == 0xF)
		{
			if (state == 0xE || state == 0xF)
			{
				const int r = gate(0xF);
				if (r == -1) { release(); return; }
				if (r == 1) return;
			}
			if (state == 0 || state == 0xE || state == 0xF)
			{
				if (node->GetLod() <= 6)
				{
					thread->SetCurrentStackState(0xE);
					thread->SetSleepTime(-1.0f, false);
					return;
				}
				HavocSetIsBroken(node, false);
				node->_86B4B0(7);
				if (params)
					params[0x28 / sizeof(uint32_t)] = 0;
				ScriptThread::CurrentScriptNode = node;
				Helper_67E5A0(thread);
			}
			if (state <= 1)
			{
				const int r = gate(1);
				if (r == -1) { release(); return; }
				if (r == 1) return;
			}
			if (state <= 1 || state == 0xE || state == 0xF)
			{
				const int pivot = (RawWord(node, 0x11F) & 1)
					? HavocGetReplacePivotID(node)
					: HavocGetComID(node);
				PlaceSetCollisionPivot(node, (short)pivot);
			}
			if (state <= 2)
			{
				const int r = gate(2);
				if (r == -1) { release(); return; }
				if (r == 1) return;
			}
			if (state <= 2 || state == 0xE || state == 0xF)
			{
				thread->SetCurrentStackState(3);
				FrameWaitTail(thread);
				return;
			}
		}

		if (state == 3 || state == 4)
		{
			const int r = gate(4);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}
		if (state <= 4)
		{
			CollisionProbe* probePtr = nullptr;
			node->GetSharedProbe(&probePtr);
			FrameWord(thread, 0x00) = (uint32_t)(uintptr_t)probePtr;
		}
		if (state == 5)
		{
			const int r = gate(5);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}
		if (state <= 5)
		{
			uint32_t zero = 0;
			if (Node* probe = WordNode(FrameWord(thread, 0x00)))
				probe->TriggerGlobalScript(0xB8, &zero);
		}
		if (state == 6)
		{
			const int r = gate(6);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}
		if (state <= 6)
		{
			Vector4f pos;
			node->GetPos(pos);
			if (Node* probe = WordNode(FrameWord(thread, 0x00)))
			{
				probe->SetPos(pos);
				*(float*)((char*)probe + 0xF0) = 0.2f;
			}
		}
		if (state == 7)
		{
			const int r = gate(7);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}
		if (state <= 7)
		{
			const float five = 5.0f;
			if (Node* probe = WordNode(FrameWord(thread, 0x00)))
			{
				probe->CallPropertySetter(0xF3, &five);
				*(uint32_t*)((char*)probe + 0xE8) = ParamWord(CommonScriptNode, 0xBC);
			}
		}
		if (state == 8)
		{
			const int r = gate(8);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}
		if (state <= 8)
		{
			int arg = (int)(uintptr_t)node;
			if (Node* probe = WordNode(FrameWord(thread, 0x00)))
				probe->TriggerScript(0x3A, 0x3A, (const uint8_t*)&arg);
		}
		if (state == 9)
		{
			const int r = gate(9);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}
		if (state <= 9)
		{
			if (Node* probe = WordNode(FrameWord(thread, 0x00)))
				probe->TriggerScript(0x44, 0xAE, nullptr);
		}
		if (state == 0xA)
		{
			const int r = gate(0xA);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}
		if (state <= 0xA)
		{
			Vector4f wp;
			node->GetWorldPos(wp);
			FrameFloat(thread, 0x04) = wp.x;
			FrameFloat(thread, 0x08) = wp.y;
			FrameFloat(thread, 0x0C) = wp.z;
		}
		if (state == 0xB)
		{
			const int r = gate(0xB);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}
		if (state <= 0xB)
		{
			Vector4f up;
			if (tBuiltin)
				tBuiltin->GetUpVector(up);
			FrameFloat(thread, 0x10) = FrameFloat(thread, 0x04) - up.x * 3.6f;
			FrameFloat(thread, 0x14) = FrameFloat(thread, 0x08) - up.y * 3.6f;
			FrameFloat(thread, 0x18) = FrameFloat(thread, 0x0C) - up.z * 3.6f;
			int trigBuf[6] = {-1, (int)FBits(FrameFloat(thread, 0x10)),
			                  (int)FBits(FrameFloat(thread, 0x14)),
			                  (int)FBits(FrameFloat(thread, 0x18)),
			                  (int)FrameWord(thread, 0x00), 0};
			if (Node* probe = WordNode(FrameWord(thread, 0x00)))
				probe->TriggerScript(0x47, 0xB1, (const uint8_t*)trigBuf);
			if (trigBuf[0] == 0)
			{
				node->SetUserType(node->GetUserType() | 0x400);
				Install_48CDF0(thread, &Local_67EF00, &Local_67BA90, node);
				const int r = gate(0x10);
				if (r == 1)
					return;
				release();
				return;
			}
			HavocSetIsBroken(node, true);
			ScriptThread::CurrentScriptNode = node;
			Helper_67E5A0(thread);
		}
		if (state == 0xC)
		{
			const int r = gate(0xC);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}
		if (state <= 0xC)
		{
			ScriptThread::CurrentScriptNode = node;
			const int pivot = (RawWord(node, 0x11F) & 1)
				? HavocGetReplacePivotID(node)
				: HavocGetComID(node);
			PlaceSetCollisionPivot(node, (short)pivot);
		}
		if (state == 0xD)
		{
			const int r = gate(0xD);
			if (r == -1) { release(); return; }
			if (r == 1) return;
		}
		if (state <= 0xD)
		{
			thread->SetCurrentStackState(0xE);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		if (state == 0x10)
		{
			const int r = gate(0x10);
			if (r == 1)
				return;
			release();
			return;
		}
		release();
	}

	//  Purpose: paired state for method 0x2AB @0x67F570 (objdump):
	//  Helper_67BB20(thread) (saved-ref gated to Decrease); when
	//  the node index is 0xE/0xF and the broken byte bit is set,
	//  installs (Handler_67D800, Local_67EF00) phase -1 against
	//  slot 375; else Helper_67BB20 again (gated) and installs
	//  (Handler_67D800, Local_67BA90) phase -1; Decrease tail.
	static void State_67F570(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_67BB20(thread);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t idx = node ? (RawWord(node, 0x114) >> 3) & 0xFF : 0;
		if ((idx == 0xE || idx == 0xF) && node && (RawWord(node, 0x11F) & 1))
		{
			Install_48CDF0(thread, &Handler_67D800, &Local_67EF00, node);
		}
		else
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_67BB20(thread);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			Install_48CDF0(thread, &Handler_67D800, &Local_67BA90, node);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x302 @0x67F600 (objdump):
	//  Helper_67BB20(thread) (saved-ref gated); index 0xE/0xF
	//  installs (Handler_67D800, Local_67EF00) phase -1 against
	//  slot 375; else pair-flag 62E1B0 {node, 4} under Common,
	//  SetIsLocked(false) (@0x68B150), Helper_62E140 {node, 4}
	//  under Common (saved-ref gated), then StoreMethodInformation
	//  phase -1 with a null state function and null baked script
	//  (native pushes 0/0: (Handler_67D800, nullptr, node, null));
	//  Decrease tail.
	static void State_67F600(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_67BB20(thread);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const uint32_t idx = node ? (RawWord(node, 0x114) >> 3) & 0xFF : 0;
		if (idx == 0xE || idx == 0xF)
		{
			Install_48CDF0(thread, &Handler_67D800, &Local_67EF00, node);
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 4};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62E1B0(thread, pair);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			HavocSetIsLocked(node, false);
		{
			int slot = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		thread->StoreMethodInformation(&Handler_67D800, -1, nullptr, node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("destructable_object_placeholder", "HavocPlaceHolder", false, true);
		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"3", 0);
		inst->AddMember(0xab2, nullptr, 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0x853, nullptr, 0);
		inst->AddMember(0xab3, nullptr, 0);
		inst->AddMember(0x288, nullptr, 0);
		inst->AddMember(0x287, nullptr, 0);
		inst->AddMember(0xab4, nullptr, 0);
		inst->AddMember(0xab5, (char*)"-1", 0);
		inst->AddMember(0xab6, nullptr, 0);
		inst->AddMember(0xa9a, (char*)"false", 0);
		inst->SetField60(&Handler_67BD80);
		inst->AddMethod(0xd7, &Handler_67BD80, &State_67BEB0);
		inst->AddMethod(0xd7, &Handler_67D800, &State_67DD90);
		inst->AddMethod(0x105, &Handler_67BD80, &State_67D700);
		inst->AddMethod(0x13a, &Handler_67BD80, &State_67E650);
		inst->AddMethod(0x13b, &Handler_67BD80, &State_67BE40);
		inst->AddMethod(0x13c, &Handler_67BD80, &State_67D5F0);
		inst->AddMethod(0x13d, &Handler_67BD80, &State_67EDD0);
		inst->AddMethod(0x144, &Handler_67BD80, &State_67D6E0);
		inst->AddMethod(0x161, &Handler_67BD80, &State_67E690);
		inst->AddMethod(0x17b, &Handler_67D800, &State_67DCC0);
		inst->AddMethod(0x184, &Handler_67D800, &State_67DB70);
		inst->AddMethod(0x2ab, &Handler_67D800, &State_67F570);
		inst->AddMethod(0x300, &Handler_67BD80, &State_67EEC0);
		inst->AddMethod(0x302, &Handler_67D800, &State_67F600);
		inst->AddMethod(0x319, &Handler_67BD80, &State_67D420);
		inst->AddMethod(0x31b, &Handler_67BD80, &State_67D520);
		inst->AddMethod(0x31c, &Handler_67BD80, &State_67D730);
		inst->AddMethod(0x31d, &Handler_67D800, &State_67DC80);
		inst->AddLocal(&Handler_67BD80, tEntity);
		inst->AddLocal(&Handler_67BD80, tEntity);
		inst->AddLocal(&Handler_67BD80, tEntity);
		inst->AddLocal(&Handler_67BD80, tEntity);
		inst->AddLocal(&Handler_67BD80, tNUMBER);
		inst->AddLocal(&Handler_67BD80, tINTEGER);
		inst->AddLocal(&Handler_67BD80, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_67BD80, tNUMBER);
		inst->AddLocal(&Handler_67BD80, tVECTOR);
		inst->AddLocal(&Handler_67BD80, tNUMBER);
		inst->AddLocal(&Handler_67BD80, tVECTOR);
		inst->AddLocal(&Handler_67BD80, tINTEGER);
		inst->AddLocal(&Handler_67BD80, tINTEGER);
		inst->AddLocal(&Handler_67BD80, tEntity);
		inst->AddLocal(&Handler_67BD80, tEntity);
		inst->AddLocal(&Handler_67BD80, tEntity);
		inst->AddLocal(&Local_67BA90, nullptr);
		inst->AddLocal(&Handler_67D800, tINTEGER);
		inst->AddLocal(&Handler_67D800, tEntity);
		inst->AddLocal(&Handler_67D800, tINTEGER);
		inst->AddLocal(&Handler_67D800, tINTEGER);
		inst->AddLocal(&Local_67EF00, tEntity);
		inst->AddLocal(&Local_67EF00, tVECTOR);
		inst->AddLocal(&Local_67EF00, tVECTOR);
		inst->CalculateSize();
		return inst;
	};
};

destructable_object_placeholder::Create();
