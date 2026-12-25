//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x68C060, Handler_68B500 @0x68B500 (field_60; methods
//    0x105/0x13A/0x13C/0x144/0x161/0x1D7/0x1E7/0x249/0x300),
//    Handler_68B720 @0x68B720 (methods 0x24A/0x2AB/0x302),
//    Local_68B220 @0x68B220 and Local_68B2D0 @0x68B2D0 (installed
//    pairs), State_68B6B0 @0x68B6B0 (0x105), State_68BFF0 @0x68BFF0
//    (0x13A), State_68B610 @0x68B610 (0x13C), State_68BD50 @0x68BD50
//    (0x144), State_68B590 @0x68B590 (0x161), State_68BC80 @0x68BC80
//    (0x1D7), State_68B580 @0x68B580 (0x1E7), State_68B6D0 @0x68B6D0
//    (0x249), State_68B920 @0x68B920 (0x24A), State_68BE00 @0x68BE00
//    (0x2AB), State_68BD70 @0x68BD70 (0x300), State_68BE40 @0x68BE40
//    (0x302), plus unregistered helpers Helper_68B3B0 @0x68B3B0,
//    Helper_68B970 @0x68B970, Helper_68BA70 @0x68BA70 and
//    Helper_68BB10 @0x68BB10 (the @0x68BEC0 setup helper is inlined
//    in State_68BFF0's description below).
//
//  Goodie placeholder: the reaction id lives in the node fields at
//  +0x114 (bits 3..7) and +0x10C (lock bit 6). Method 0x161 fires
//  script 0x46 on the Cache params+0x430 entry for the reaction.
//  Helper_68BB10 reports whether the reaction's Cache+0x2B0 slot
//  is empty (modes 0x14/0x15/2/0x12/0x13) which gates the
//  Helper_68B970 lock+trigger sequence, the Helper_68B3B0
//  world-transform copy, and the Local_68B220/Local_68B2D0
//  transition pairs. Handler_68B720 broadcasts script 0x24C over
//  the params+0x14 list. Null guards are port-side (native
//  dereferences directly).
class goodie_placeholder : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters
	//  byteOffset (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)];
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: read a scalar parameter word at a node's parameters
	//  byteOffset.
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return 0;
		return node->m_Parameters[byteOffset / sizeof(uint32_t)];
	}

	//  Purpose: element word of a list handle. Native reads the inline list
	//  header ([[list+4]+4] + index*elemSize), but the port stores lists as
	//  ListType::ListStorage (std::vector<char>), so use the checked ListType
	//  accessor (same port fix as default_prop::EntityListElem65).
	static uint32_t ListElemWord(const uint32_t listHandle, DataType* type, const int index)
	{
		if (!listHandle || !type || type->TypeId != DataType::TYPE_LIST)
			return 0;
		return static_cast<ListType*>(type)->ReadElementWord(listHandle, index);
	}

	//  Purpose: element count of a list handle through ListType's size
	//  operation (PerformOperation op 5), matching default_prop's
	//  EntityListCount65. Native read [handle+8] / elemScale from the inline
	//  header, which is not the port's ListStorage layout.
	static int ListCount(const uint32_t listHandle, DataType* type)
	{
		if (!listHandle || !type || type->TypeId != DataType::TYPE_LIST)
			return 0;
		int count = 0;
		uint32_t handle = listHandle;
		int* args[] = { &count, (int*)&handle };
		type->PerformOperation(5, args);
		return count;
	}

	//  Purpose: run a list PerformOperation (vtable+0x44) on
	//  GlobalScriptsArray[65] (list(entity) @0xA3B8A8) with the
	//  native buffer passed as pointers to the caller-owned buf
	//  words (default_GFX EntityListOp65 copy).
	static void ListOp65(const int op, uint32_t* buf, const int count)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType)
			return;
		int* pp[2];
		for (int i = 0; i < count && i < 2; ++i)
			pp[i] = (int*)&buf[i];
		listType->PerformOperation(op, pp);
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk);
	//  out zeroed first, routed through the node's baked script.
	static void PollWord_869E80(Node* node, const int propertyId, int& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyId, &out);
	}

	//  Purpose: direct-send journal (@0x869E60) with a negative
	//  synthetic property id and an optional args slot
	//  (HUD_combo_reaction_sign DirectSend_869E60 precedent).
	static void DirectSend_869E60(Node* node, const int propertyId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, propertyId, args);
	}

	//  Purpose: native @0x62E140 flag helper (HUD_mission
	//  Helper_62E140 copy): set the target node's Disable bit via
	//  SetFlags((flags & 0xFFE) | 1) unless target is this node's
	//  params+0x84, params+0x88 is set, or target is null.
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

	//  Purpose: native @0x62E110 flag helper (HUD_health_effects_bar
	//  Helper_62E110 copy): clear the target node's Disable bit via
	//  SetFlags(flags & 0xFFE) unless Common params+0x88 is set.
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

	//  Purpose: native @0x62E180 pair-flag helper (HUD_ammo_bar
	//  Helper_62E180 copy): when pair[0] (a node handle) is
	//  non-null, SetFlags((flags & 0xFFF) | pair[1]).
	static void Helper_62E180(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: native @0x62E1B0 pair-flag helper (HUD_ammo_bar
	//  Helper_62E1B0 copy): when pair[0] is non-null,
	//  SetFlags((flags & ~pair[1]) & 0xFFF).
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & ~pair[1]) & 0xFFF));
	}

	//  Purpose: NodeSpatial bound-radius setter @0x5C1560 on a node.
	//  Asm shim to the repo NodeSpatial method (mangled name from
	//  NodeSpatial.cpp.o; NodeSpatial.h is not included in this TU),
	//  called with the node as this.
	static void SetBoundRadius_5C1560(Node* target, const float radius)
	{
		((goodie_placeholder*)(void*)target)->SetBoundRadius_5C1560(radius);
	}
	void SetBoundRadius_5C1560(const float radius)
		asm("_ZN11NodeSpatial14SetBoundRadiusEf");

	//  Purpose: GoodiePlaceHolder/PlaceHolder methods on the goodie
	//  node (@0x68B150 SetIsLocked, @0x68B1A0 SetPriority, @0x67B8F0
	//  SetStatus, @0x67B8A0 UseModelBound, @0x5407D0 SetBoundRadius).
	//  Asm shims to the repo methods (mangled names from
	//  GoodiePlaceHolder.cpp.o/Placeholder.cpp.o; those headers are
	//  not included in this TU), called with the node as this.
	static void SetIsLocked_68B150(Node* target, const bool value)
	{
		((goodie_placeholder*)(void*)target)->SetIsLocked_68B150(value);
	}
	void SetIsLocked_68B150(const bool value)
		asm("_ZN17GoodiePlaceHolder11SetIsLockedEb");

	static void SetPriority_68B1A0(Node* target, const int value)
	{
		((goodie_placeholder*)(void*)target)->SetPriority_68B1A0(value);
	}
	void SetPriority_68B1A0(const int value)
		asm("_ZN17GoodiePlaceHolder11SetPriorityEi");

	static void SetStatus_67B8F0(Node* target, const int value)
	{
		((goodie_placeholder*)(void*)target)->SetStatus_67B8F0(value);
	}
	void SetStatus_67B8F0(const int value)
		asm("_ZN17GoodiePlaceHolder9SetStatusEi");

	static void UseModelBound_67B8A0(Node* target, const bool value)
	{
		((goodie_placeholder*)(void*)target)->UseModelBound_67B8A0(value);
	}
	void UseModelBound_67B8A0(const bool value)
		asm("_ZN11PlaceHolder13UseModelBoundEb");

	static void SetBoundRadius_5407D0(Node* target, const float radius)
	{
		((goodie_placeholder*)(void*)target)->SetBoundRadius_5407D0(radius);
	}
	void SetBoundRadius_5407D0(const float radius)
		asm("_ZN11PlaceHolder14SetBoundRadiusEf");

	//  Purpose: frame-wait tail (native @0x68B8BD block): wait on
	//  Scene::TotalFrames + 1 (@A3DCE4) when the thread is
	//  scene-time synced, else Scene::NewFrameNumber + 1 (@A3DCE0).
	static void FrameWaitTail(ScriptThread* thread)
	{
		if (thread->IsSceneTimeSynced())
			thread->SetFrameWait(Scene::TotalFrames + 1);
		else
			thread->SetFrameWait(Scene::NewFrameNumber + 1);
	}

	//  Purpose: lock helper @0x68B970 (objdump): SetIsLocked(1)
	//  (@0x68B150 GoodiePlaceHolder method on the current node);
	//  when params+0x10 is set, OR user-type bit 0x8000, journal 5
	//  and fire script 0x24D with {node} on every entry of the
	//  params+0x18 list (journal 5 after each, bailouts on a saved
	//  callstack ref), then journal 5 and clear the list (op 3 on
	//  GlobalScriptsArray[65]). When params+0x10 is clear,
	//  SetStatus(0) (@0x67B8F0) and OR user-type bit 0x8000.
	static void Helper_68B970(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		SetIsLocked_68B150(node, 1);
		if (params[0x10 / sizeof(uint32_t)] != 0)
		{
			node->SetUserType(node->GetUserType() | 0x8000);
			node->_86B4B0(5);
			const uint32_t listWord = params[0x18 / sizeof(uint32_t)];
			for (int i = 0; i < ListCount(listWord, list65); ++i)
			{
				Node* const entry = (Node*)(uintptr_t)ListElemWord(listWord, list65, i);
				if (entry)
				{
					int arg = (int)(uintptr_t)node;
					entry->TriggerGlobalScript(0x24D, &arg);
				}
				if (thread && thread->HasCallStackRef())
					return;
				node->_86B4B0(5);
			}
			node->_86B4B0(5);
			uint32_t buf[1] = {listWord};
			ListOp65(3, buf, 1);
		}
		else
		{
			SetStatus_67B8F0(node, 0);
			node->SetUserType(node->GetUserType() | 0x8000);
		}
	}

	//  Purpose: lock/trigger helper @0x68BA70 (called by
	//  State_68BD50 with a null second argument): when the mode
	//  bits ((node+0x10C >> 4) & 3) are 2 or 3, run Helper_68B970
	//  (bail on a callstack ref), then direct-send -10
	//  (@0x869E60) with {params+0x10} to the Cache params+0x254
	//  node's params+0x40 node (bail on a ref). Otherwise (and as
	//  fallthrough) direct-send -12 with {node} to that node.
	static void Helper_68BA70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		uint32_t* const cacheParams = CacheScriptNode ? CacheScriptNode->m_Parameters : nullptr;
		Node* const target = cacheParams ? ParamNode((Node*)(uintptr_t)cacheParams[0x254 / sizeof(uint32_t)], 0x40) : nullptr;

		const uint32_t rawModes = *(const uint32_t*)((const char*)node + 0x10C);
		const int mode = (int)((rawModes >> 4) & 3);
		if (mode == 2 || mode == 3)
		{
			Helper_68B970(thread, nullptr);
			if (thread && thread->HasCallStackRef())
				return;
			int arg = (int)params[0x10 / sizeof(uint32_t)];
			DirectSend_869E60(target, -10, &arg);
			if (thread && thread->HasCallStackRef())
				return;
		}
		{
			int arg = (int)(uintptr_t)node;
			DirectSend_869E60(target, -12, &arg);
		}
	}

	//  Purpose: empty-slot probe @0x68BB10 (called with an out
	//  slot): mode = (node+0x114 >> 3) & 0x1F. Modes 0x14/0x15:
	//  list = Cache params+0x2B0 node's params+0x34 (journal 5 on
	//  that node); out = 0 when params+0x1C is past the count or
	//  -1, or the entry is non-null; when the entry is null, out =
	//  1 when Cache params+0x25C node's params+0x38 index is -1 or
	//  the GlobalScriptsArray[290] entry is null/not type 2.
	//  Modes 2/0x12/0x13: same shape on params+0x38 (journal 6),
	//  out = 1 exactly when the entry is null. Other modes: out = 1.
	static void Helper_68BB10(ScriptThread*, int* out)
	{
		if (!out)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		*out = 0;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const int mode = (int)((ParamWord(node, 0x114) >> 3) & 0x1F);
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		DataType* const type290 = (DataType*)GlobalScriptsArray[290];

		if (mode == 0x14 || mode == 0x15)
		{
			Node* const listNode = ParamNode(CacheScriptNode, 0x2B0);
			const uint32_t listWord = listNode ? ParamWord(listNode, 0x34) : 0;
			if (listNode)
				listNode->_86B4B0(5);
			const int count = ListCount(listWord, type334);
			const int index = (int)params[0x1C / sizeof(uint32_t)];
			if (index >= count || index == -1)
				return;
			if (listNode)
				listNode->_86B4B0(5);
			if (ListElemWord(listWord, type334, index) != 0)
				return;
			Node* const info = ParamNode(CacheScriptNode, 0x25C);
			const int infoIndex = info ? (int)ParamWord(info, 0x38) : -1;
			if (infoIndex == -1)
			{
				*out = 1;
				return;
			}
			if (info)
				info->_86B4B0(4);
			const uint32_t infoList = info ? ParamWord(info, 0x1C) : 0;
			//  The Global[290] entry is an s_mission_data struct, not a pointer
			//  to its first word: read the element's word 2 (Mission_type) in
			//  place through ListType instead of dereferencing word 0 + 8.
			const void* const checked =
				(type290 && type290->TypeId == DataType::TYPE_LIST)
					? static_cast<ListType*>(type290)->ReadElementAddress(infoList, infoIndex)
					: nullptr;
			if (!checked || *(const int*)((const char*)checked + 8) != 2)
			{
				*out = 1;
				return;
			}
			return;
		}

		if (mode == 2 || mode == 0x12 || mode == 0x13)
		{
			Node* const listNode = ParamNode(CacheScriptNode, 0x2B0);
			const uint32_t listWord = listNode ? ParamWord(listNode, 0x38) : 0;
			if (listNode)
				listNode->_86B4B0(6);
			const int count = ListCount(listWord, type334);
			const int index = (int)params[0x1C / sizeof(uint32_t)];
			if (index >= count || index == -1)
				return;
			if (listNode)
				listNode->_86B4B0(6);
			if (ListElemWord(listWord, type334, index) == 0)
				*out = 1;
			return;
		}

		*out = 1;
	}

	//  Purpose: world-copy helper @0x68B3B0 (called by State_68BD70
	//  with a null second argument): SetIsLocked(1), clear
	//  user-type bit 0x8000; mode word (node+0x114>>3)&0x1F
	//  journaled 0x15 on the params+0x10 node and stored at its
	//  params+0x5C; direct-send -4 (@0x869E60) to it (bail on a
	//  callstack ref); SetBoundRadius(node+0x104 float, @0x5C1560),
	//  SetLodThreshold(0.04f) (@0x5406A0) and SetFadeThreshold(node's
	//  fade threshold, @0x53FA50/@0x540730) on it; zero its
	//  params+0x18 child's thresholds; copy this node's world
	//  pos/orient (@0x88CA80/@0x88CAE0) onto it via SetWorldPos
	//  (@0x88E600)/SetWorldOrient (@0x88E660); ForceLodCalculation
	//  (@0x88D0F0). Callstack-ref bailouts between segments.
	static void Helper_68B3B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		SetIsLocked_68B150(node, 1);
		node->SetUserType(node->GetUserType() & ~0x8000);
		Node* const target = ParamNode(node, 0x10);
		if (!target)
			return;
		const int mode = (int)((ParamWord(node, 0x114) >> 3) & 0x1F);
		target->_86B4B0(0x15);
		if (target->m_Parameters)
			target->m_Parameters[0x5C / sizeof(uint32_t)] = (uint32_t)mode;
		DirectSend_869E60(target, -4, nullptr);
		if (thread && thread->HasCallStackRef())
			return;

		SetBoundRadius_5C1560(target, *(const float*)((const char*)node + 0x104));
		target->SetLodThreshold(0.04f);
		target->SetFadeThreshold(node->GetFadeThreshold());
		if (Node* const child = ParamNode(target, 0x18))
		{
			child->SetLodThreshold(0.0f);
			child->SetFadeThreshold(0.0f);
		}

		{
			Vector4f pos;
			node->GetWorldPos(pos);
			int posWords[4] = {
				(int)*(const uint32_t*)&pos.x,
				(int)*(const uint32_t*)&pos.y,
				(int)*(const uint32_t*)&pos.z, 0
			};
			target->SetWorldPos(posWords);
		}
		{
			int quatWords[4] = {0, 0, 0, 0};
			node->GetWorldOrient(quatWords);
			target->SetWorldOrient(*reinterpret_cast<Orientation*>(quatWords));
		}
		if (thread && thread->HasCallStackRef())
			return;
		target->ForceLodCalculation();
	}

	//  Purpose: setup helper @0x68BEC0 (called by State_68BFF0 with
	//  an out slot): runs Helper_68BB10; when it reports 0, out = 0
	//  and returns. Else journal 7, params+0x20 = -1, OR user-type
	//  bits 0x1000 then 0x8000, flag pair {node, 2} through
	//  Helper_62E180 under Common (bail on a callstack ref),
	//  UseModelBound(false) (@0x67B8A0), SetBoundRadius(1.75f)
	//  (@0x5407D0), SetLodThreshold(0.04f), SetFadeThreshold(0.04f),
	//  journal 3, params+0x10 = 0, SetPriority(2) (@0x68B1A0),
	//  SetPriority(3) when node+0x10C bit 9 is set, and
	//  SetPriority(node+0x114 & 7). Out = 1 unless a callstack ref
	//  appeared meanwhile.
	static void Helper_68BEC0(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		uint32_t* const params = node->m_Parameters;

		int probe = 0;
		Helper_68BB10(thread, &probe);
		if (probe == 0)
		{
			*out = 0;
			return;
		}

		node->_86B4B0(7);
		params[0x20 / sizeof(uint32_t)] = (uint32_t)-1;
		node->SetUserType(node->GetUserType() | 0x1000);
		node->SetUserType(node->GetUserType() | 0x8000);
		{
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 2};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(thread, pair);
		}
		if (thread && thread->HasCallStackRef())
			return;

		UseModelBound_67B8A0(node, false);
		SetBoundRadius_5407D0(node, 1.75f);
		node->SetLodThreshold(0.04f);
		node->SetFadeThreshold(0.04f);
		node->_86B4B0(3);
		params[0x10 / sizeof(uint32_t)] = 0;
		SetPriority_68B1A0(node, 2);
		if ((((uint32_t)*(const uint32_t*)((const char*)node + 0x10C)) >> 9) & 1)
			SetPriority_68B1A0(node, 3);
		SetPriority_68B1A0(node, (int)(ParamWord(node, 0x114) & 7));
		if (thread && thread->HasCallStackRef())
			return;
		*out = 1;
	}

	//  Purpose: park handler @0x68B500 (field_60; thread handler for
	//  methods 0x105/0x13A/0x13C/0x144/0x161/0x1D7/0x1E7/0x249/0x300):
	//  state 0 adjusts by 4 locals; states 1/2 gate
	//  PopFromStackAndSetCurrent(2) when a saved callstack ref
	//  exists, any other state releases. Release drops four stack
	//  words then pops. Park epilogue: state 1, Sleeping set /
	//  SleepRealTime cleared, scene time read, sleep until -1.
	static void Handler_68B500(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;

		auto release = [&]()
		{
			for (int i = 0; i < 4; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(4);
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					release();
					return;
				}
				if (result == 1)
					return;
			}
			break;

		default:
			release();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: lock-clear thread handler @0x68B220 (installed as a
	//  state by the 0x13A/0x1D7/0x2AB/0x302 pairs): state 0 runs
	//  SetIsLocked(0) (@0x68B150) and flag pair {node, 4} through
	//  Helper_62E1B0 under Common; state 1 gates pop(1) then
	//  journals 4 on the node and clears the params+0x14 list
	//  (op 3 on GlobalScriptsArray[65]). Release pops the callstack
	//  with no stack-size decrement.
	static void Local_68B220(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			if (node)
				SetIsLocked_68B150(node, 0);
			{
				uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 4};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E1B0(thread, pair);
			}
			break;

		case 1:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);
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

		if (node)
		{
			node->_86B4B0(4);
			uint32_t buf[1] = {ParamWord(node, 0x14)};
			ListOp65(3, buf, 1);
		}
		thread->PopFromCallstack();
	}

	//  Purpose: delayed lock-clear thread handler @0x68B2D0
	//  (installed by State_68BE40; jump table states 0..3): state 0
	//  parks (state 1) with SetSleepTime(params+0x118 float, false)
	//  (@0x48F2E0); states 1/2 gate pop(2) then install the
	//  Local_68B2D0/Local_68B220 pair in phase -1 (@0x48CDF0)
	//  against GlobalScriptsArray[295]; state 3 gates pop(3).
	//  Release pops the callstack with no stack-size decrement.
	static void Local_68B2D0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			if (node && node->m_Parameters)
				thread->SetSleepTime(*(const float*)&node->m_Parameters[0x118 / sizeof(uint32_t)], false);
			return;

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
			thread->StoreMethodInformation(&Local_68B2D0, -1, &Local_68B220,
			                               node, (Scriptbaked*)GlobalScriptsArray[295]);
			//  Fall through to the gate-3 check below.
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(3);
				if (result == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		case 3:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(3);
				if (result == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: broadcast thread handler @0x68B720 (thread handler
	//  of methods 0x24A/0x2AB/0x302; jump table states 0..4, locals:
	//  0 = index, 1 = entity, 2 = counter). State 0 adjusts by 3
	//  locals, flag pair {node, 4} through Helper_62E180 under
	//  Common (gate 1), journal 5, clear the params+0x18 list
	//  (op 3), SetIsLocked(0), counter = -1; loop (journal 4):
	//  increment counter, fire script 0x24C with {entry} on each
	//  params+0x14 list entry (gate 2), until the count is
	//  exhausted: journal 4, clear the list (op 3, journal 4 path),
	//  gate 4. Parks in state 3 with a frame wait. Release drops
	//  three stack words then pops.
	static void Handler_68B720(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const unsigned int localOffset = (unsigned int)thread->GetCurrentStackElement()->m_LocalOffset;
		auto local = [&](int index) -> int& { return thread->StackSlotAt(localOffset + (unsigned int)index); };
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		auto gate = [&](int words) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int r = thread->PopFromStackAndSetCurrent(words);
			if (r == -1)
				return -1;
			if (r == 1)
				return 1;
			return 0;
		};
		auto release = [&]()
		{
			for (int i = 0; i < 3; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gated = [&](int words) -> bool
		{
			const int r = gate(words);
			if (r == 1)
				return true;
			if (r == -1)
			{
				release();
				return true;
			}
			return false;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(3);
			{
				uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 4};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E180(thread, pair);
			}
			if (gated(1))
				return;
			node->_86B4B0(5);
			{
				uint32_t buf[1] = {params[0x18 / sizeof(uint32_t)]};
				ListOp65(3, buf, 1);
			}
			SetIsLocked_68B150(node, 0);
			local(2) = -1;
			break;

		case 3:
		case 4:
			if (gated(4))
				return;
			break;

		default:
			break;
		}

		for (;;)
		{
			node->_86B4B0(4);
			++local(2);
			const uint32_t listWord = params[0x14 / sizeof(uint32_t)];
			if (local(2) >= ListCount(listWord, list65))
				break;
			local(1) = (int)ListElemWord(listWord, list65, local(2));
			if (Node* const entry = (Node*)(uintptr_t)(uint32_t)local(1))
			{
				int arg = local(1);
				entry->TriggerGlobalScript(0x24C, &arg);
			}
			if (gated(2))
				return;
		}

		node->_86B4B0(4);
		{
			uint32_t buf[1] = {params[0x14 / sizeof(uint32_t)]};
			ListOp65(3, buf, 1);
		}
		if (gated(4))
			return;

		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0x105 (@0x68B6B0, objdump):
	//  *(uint32_t*)args = params+0x0C (the args word is also the
	//  thread's Decrecrease target). Decrease tail.
	static void State_68B6B0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (args && node && node->m_Parameters)
			*(uint32_t*)args = node->m_Parameters[0x0C / sizeof(uint32_t)];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x68BFF0, objdump):
	//  Helper_68BEC0(thread, &out); when out is set, install the
	//  Handler_68B500/Local_68B220 pair in phase 0 (@0x48CE10)
	//  against GlobalScriptsArray[295]; else Helper_62E140 under
	//  Common on {node}. Decrease tail.
	static void State_68BFF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int out = 0;
		Helper_68BEC0(thread, &out);
		if (out != 0)
		{
			thread->StoreMethodInformation(&Handler_68B500, 0, &Local_68B220,
			                               node, (Scriptbaked*)GlobalScriptsArray[295]);
		}
		else
		{
			int target = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x68B610, objdump):
	//  when params+0x10 names a node tagged for unload
	//  (@0x88D490), journal 3, clear params+0x10, Helper_62E140 on
	//  the old word under Common (saved-callstack bail to the
	//  Decrease tail); then clear params+0x0C's unload pair
	//  (@0x629490 under Common), journal 2, store it back. Decrease
	//  tail.
	static void State_68B610(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		if (Node* const candidate = ParamNode(node, 0x10))
		{
			if (candidate->GetIsTaggedForUnload())
			{
				node->_86B4B0(3);
				const uint32_t oldWord = params[0x10 / sizeof(uint32_t)];
				params[0x10 / sizeof(uint32_t)] = 0;
				int target = (int)oldWord;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &target);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}

		uint32_t inOut[2] = {0, params[0x0C / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, inOut);
		node->_86B4B0(2);
		params[0x0C / sizeof(uint32_t)] = inOut[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x68BD50, objdump):
	//  Helper_68BA70(thread, 0); Decrease tail.
	static void State_68BD50(ScriptThread* thread, void*)
	{
		Helper_68BA70(thread, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x68B590, objdump):
	//  journal 0xEC on Cache; entry = Cache params+0x430 list at
	//  index ((node+0x114 >> 3) & 0x1F) stored to local1 (thread
	//  stack slot); when non-null, fire script 0x46 with {entry}
	//  on the current node (@0x86A340). Decrease tail.
	static void State_68B590(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xEC);
		const int index = (int)((ParamWord(node, 0x114) >> 3) & 0x1F);
		const uint32_t listWord = CacheScriptNode ? ParamWord(CacheScriptNode, 0x430) : 0;
		const uint32_t entry = ListElemWord(listWord, list65, index);
		if (entry != 0)
		{
			int arg = (int)entry;
			node->TriggerGlobalScript(0x46, &arg);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@0x68BC80, objdump):
	//  for reaction modes 0x14/0x15/2/0x12/0x13 only: run
	//  Helper_68BB10; when it reports set, Helper_62E110 under
	//  Common on {node}; else Helper_68B970 (bail on a callstack
	//  ref), Helper_62E140 under Common on {node} (bail likewise),
	//  and install the Handler_68B500/Local_68B220 pair in phase 0
	//  (@0x48CE10) against GlobalScriptsArray[295]. Decrease tail.
	static void State_68BC80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			const int mode = (int)((ParamWord(node, 0x114) >> 3) & 0x1F);
			if (mode == 0x14 || mode == 0x15 || mode == 2 || mode == 0x12 || mode == 0x13)
			{
				int out = 0;
				Helper_68BB10(thread, &out);
				if (out != 0)
				{
					int target = (int)(uintptr_t)node;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E110(thread, &target);
				}
				else
				{
					Helper_68B970(thread, nullptr);
					if (!thread->HasCallStackRef())
					{
						int target = (int)(uintptr_t)node;
						ScriptThread::CurrentScriptNode = CommonScriptNode;
						Helper_62E140(thread, &target);
						if (!thread->HasCallStackRef())
							thread->StoreMethodInformation(&Handler_68B500, 0, &Local_68B220,
							                               node, (Scriptbaked*)GlobalScriptsArray[295]);
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x68B580, objdump):
	//  bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x68b580 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_68B580(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x249 (@0x68B6D0, objdump):
	//  journal 4 on the current node; op 9 on GlobalScriptsArray[65]
	//  with {args[0], params+0x14}. Decrease tail.
	static void State_68B6D0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(4);
		uint32_t buf[2] = {args ? *(const uint32_t*)args : 0,
		                   node->m_Parameters[0x14 / sizeof(uint32_t)]};
		ListOp65(9, buf, 2);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x24A (@0x68B920, objdump):
	//  journal 5 on the current node; op 9 on GlobalScriptsArray[65]
	//  with {args[0], params+0x18}. Decrease tail.
	static void State_68B920(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(5);
		uint32_t buf[2] = {args ? *(const uint32_t*)args : 0,
		                   node->m_Parameters[0x18 / sizeof(uint32_t)]};
		ListOp65(9, buf, 2);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2AB (@0x68BE00, objdump):
	//  Helper_68B970(thread, 0); when no callstack ref, install
	//  the Handler_68B720/Local_68B220 pair in phase -1
	//  (@0x48CDF0) against GlobalScriptsArray[295]. Decrease tail.
	static void State_68BE00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_68B970(thread, nullptr);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_68B720, -1, &Local_68B220,
			                               node, (Scriptbaked*)GlobalScriptsArray[295]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x300 (@0x68BD70, objdump):
	//  Helper_68BB10(thread, &out); when out is set, Helper_68B3B0
	//  (bail on a callstack ref) and install the
	//  Handler_68B500/Handler_68B720 pair in phase 0 (@0x48CE10)
	//  against GlobalScriptsArray[295]; else Helper_62E140 under
	//  Common on {node}. Decrease tail.
	static void State_68BD70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int out = 0;
		Helper_68BB10(thread, &out);
		if (out != 0)
		{
			Helper_68B3B0(thread, nullptr);
			if (!thread->HasCallStackRef())
				thread->StoreMethodInformation(&Handler_68B500, 0, &Handler_68B720,
				                               node, (Scriptbaked*)GlobalScriptsArray[295]);
		}
		else
		{
			int target = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x302 (@0x68BE40, objdump):
	//  Helper_68B970(thread, 0) (bail on a callstack ref); when
	//  node+0x114 bit 8 is clear, Helper_62E140 under Common on
	//  {node} (bail likewise) and install the
	//  Handler_68B720/Local_68B220 pair in phase -1 (@0x48CDF0);
	//  else install Handler_68B720/Local_68B2D0 in phase -1, both
	//  against GlobalScriptsArray[295]. Decrease tail.
	static void State_68BE40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_68B970(thread, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node && ((ParamWord(node, 0x114) >> 8) & 1) == 0)
		{
			int target = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (!thread->HasCallStackRef())
				thread->StoreMethodInformation(&Handler_68B720, -1, &Local_68B220,
				                               node, (Scriptbaked*)GlobalScriptsArray[295]);
		}
		else if (node)
		{
			thread->StoreMethodInformation(&Handler_68B720, -1, &Local_68B2D0,
			                               node, (Scriptbaked*)GlobalScriptsArray[295]);
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("goodie_placeholder", "GoodiePlaceHolder", false, true);
		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"4", 0);
		inst->AddMember(0xaad, nullptr, 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0xa7f, nullptr, 0);
		inst->AddMember(0xa80, nullptr, 0);
		inst->AddMember(0xaae, (char*)"-1", 0);
		inst->AddMember(0xaaf, (char*)"-1", 0);
		inst->SetField60(&Handler_68B500);
		inst->AddMethod(0x105, &Handler_68B500, &State_68B6B0);
		inst->AddMethod(0x13a, &Handler_68B500, &State_68BFF0);
		inst->AddMethod(0x13c, &Handler_68B500, &State_68B610);
		inst->AddMethod(0x144, &Handler_68B500, &State_68BD50);
		inst->AddMethod(0x161, &Handler_68B500, &State_68B590);
		inst->AddMethod(0x1d7, &Handler_68B500, &State_68BC80);
		inst->AddMethod(0x1e7, &Handler_68B500, &State_68B580);
		inst->AddMethod(0x249, &Handler_68B500, &State_68B6D0);
		inst->AddMethod(0x24a, &Handler_68B720, &State_68B920);
		inst->AddMethod(0x2ab, &Handler_68B720, &State_68BE00);
		inst->AddMethod(0x300, &Handler_68B500, &State_68BD70);
		inst->AddMethod(0x302, &Handler_68B720, &State_68BE40);
		inst->AddLocal(&Handler_68B500, tEntity);
		inst->AddLocal(&Handler_68B500, tEntity);
		inst->AddLocal(&Handler_68B500, tEntity);
		inst->AddLocal(&Handler_68B500, tEntity);
		inst->AddLocal(&Local_68B220, nullptr);
		inst->AddLocal(&Handler_68B720, tINTEGER);
		inst->AddLocal(&Handler_68B720, tEntity);
		inst->AddLocal(&Handler_68B720, tINTEGER);
		inst->AddLocal(&Local_68B2D0, nullptr);
		inst->CalculateSize();
		return inst;
	};
};

goodie_placeholder::Create();
