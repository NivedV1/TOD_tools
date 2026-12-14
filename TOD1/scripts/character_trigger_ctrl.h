class character_trigger_ctrl : public Scriptbaked
{
public:
	static bool IsRegisteredNode(Node* node)
	{
		if (!node)
			return false;
		for (int b = 0; b < 6; ++b)
			for (Entity* e : g_AssetManager->m_NodesList[b])
				if ((Node*)e == node)
					return true;
		return false;
	}
	static Node* ParamNode(Node* node, int byteOffset)
	{
		if (!node || !node->m_Parameters)
			return nullptr;
		Node* const result = (Node*)(uintptr_t)node->m_Parameters[byteOffset / 4];
		return IsRegisteredNode(result) ? result : nullptr;
	}
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters) ? node->m_Parameters[byteOffset / 4] : 0;
	}
	static void SetParamWord(Node* node, int byteOffset, const uint32_t value)
	{
		if (node && node->m_Parameters)
			node->m_Parameters[byteOffset / 4] = value;
	}
	static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	static void PollEntityProp_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: VM pair helper @0x62E110 (character_player_ai
	//  copy): unless Common params[0x88] is set, clear the
	//  target node's Disable bit via SetFlags(flags & 0xFFE).
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || ParamWord(CommonScriptNode, 0x88) != 0)
			return;
		Node* const target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target || !IsRegisteredNode(target))
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: VM pair helper @0x62E140 (HUD_mission copy):
	//  node = CurrentScriptNode (native sets it to Common
	//  before the call); target = *targetSlot. Bail when
	//  target == node params[0x84], node params[0x88] != 0,
	//  or target == 0; else target
	//  SetFlags((flags & 0xFFE) | 1).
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

	//  Purpose: list-filter clone helper @0x62F310
	//  (pseudocode). Clones pair[1]'s list (ListType::Clone
	//  @0x8717D0 on the GlobalScriptsArray[65] list type),
	//  erases every element whose node is tagged for unload
	//  (Node::GetIsTaggedForUnload @0x88D490; list op 4),
	//  clones again, deletes the old pair[1] list, stores
	//  the filtered clone at pair[0]. Native scratch buffers
	//  are modelled with local words (ReturnNew/Delete on
	//  the list type, @0x4C8A50/@0x8718D0).
	static void Helper_62F310(ScriptThread*, int* pairBuf)
	{
		if (!pairBuf)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		auto listCount = [&](const uint32_t listWord) -> int {
			if (!listWord || !listType)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
			if (scale <= 0)
				return 0;
			return (int)(*(const int32_t*)(uintptr_t)(listWord + 8) / scale);
		};
		auto listElem = [&](const uint32_t listWord, const int index) -> uint32_t {
			if (!listWord || !listType)
				return 0;
			const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
			if (!mid)
				return 0;
			const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
			if (!base)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
			return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
		};
		uint32_t cloneWord = 0;
		if (listType)
			listType->ReturnNew((char*)&cloneWord);
		uint32_t sourceWord = (uint32_t)pairBuf[1];
		if (listType)
			listType->Clone((const int*)&sourceWord, (int*)&sourceWord);
		if (listType)
			listType->Delete((char*)&cloneWord);
		cloneWord = sourceWord;
		for (int idx = 0; idx < listCount(cloneWord); ++idx)
		{
			const uint32_t elem = listElem(cloneWord, idx);
			if (elem == 0)
				continue;
			Node* const elemNode = (Node*)(uintptr_t)elem;
			if (!elemNode->GetIsTaggedForUnload())
				continue;
			if (listType)
			{
				int idxVar = idx;
				uint32_t listVar = cloneWord;
				int* pp[2] = { &idxVar, (int*)&listVar };
				listType->PerformOperation(4, pp);
				cloneWord = listVar;
			}
		}
		sourceWord = cloneWord;
		if (listType)
			listType->Clone((const int*)&sourceWord, (int*)&sourceWord);
		if (listType)
			listType->Delete((char*)pairBuf);
		pairBuf[0] = (int)sourceWord;
		if (listType)
			listType->Delete((char*)&cloneWord);
	}

	//  Purpose: property-0x372 suspend probe helper
	//  @0x60C050 (cdecl (thread, slot); objdump receivers).
	//  Polls property 0x372 (@0x86A6A0) on buf[1]'s parent
	//  node (buf = *slot's pair buffer: buf[1] is the node
	//  word), then IsSuspended (@0x88E430) on the poll
	//  result node: when suspended, *slot = 0 and return.
	//  Else re-polls 0x372 on the parent, then
	//  TriggerGlobalScript(0x197, {suspendedWord}) on the
	//  second poll result node and *slot = that buffer word.
	static void Helper_60C050(ScriptThread*, int* slot)
	{
		if (!slot)
			return;
		int* const buf = slot;
		Node* const bufNode = (Node*)(uintptr_t)(uint32_t)buf[1];
		Node* const parent = bufNode ? bufNode->m_Parent : nullptr;
		uint32_t pollWord = 0;
		if (parent)
			parent->GetScriptEntityPropertyValue(0x372, (uint8_t*)&pollWord);
		uint32_t suspendedWord = 0;
		{
			Node* const pollNode = (Node*)(uintptr_t)pollWord;
			if (pollNode)
				pollNode->IsSuspended((bool*)&suspendedWord);
		}
		if (suspendedWord != 0)
		{
			*slot = 0;
			return;
		}
		pollWord = 0;
		if (parent)
			parent->GetScriptEntityPropertyValue(0x372, (uint8_t*)&pollWord);
		{
			Node* const pollNode = (Node*)(uintptr_t)pollWord;
			if (pollNode)
				pollNode->TriggerGlobalScript(0x197, &suspendedWord);
		}
		*slot = (int)suspendedWord;
	}

	//  Purpose: vehicle-trigger name probe @0x60BFD0 (cdecl
	//  (thread, slot); objdump receivers). buf[1] is a node
	//  word; its parent is tested with HasPropertyId
	//  (@0x86A130) against the Cache params[0xCC] word; when
	//  the property is present, poll property 0 (@0x869E80)
	//  on the parent -- when that equals 4, poll property
	//  0x6BB (@0x86A6A0) on the parent. *slot = 1 only when
	//  that last poll is nonzero, else 0.
	static void Helper_60BFD0(ScriptThread*, uint32_t* slot)
	{
		if (!slot)
			return;
		uint32_t result = 0;
		Node* const bufNode = (Node*)(uintptr_t)slot[1];
		Node* const parent = bufNode ? bufNode->m_Parent : nullptr;
		if (parent)
		{
			int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xCC) };
			parent->HasPropertyId(ga);
			if (ga[0] != 0)
			{
				uint32_t poll0 = 0;
				PollEntityProp_869E80(parent, 0, poll0);
				if (poll0 == 4)
				{
					uint32_t poll6BB = 0;
					parent->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&poll6BB);
					if (poll6BB != 0)
						result = 1;
				}
			}
		}
		slot[0] = result;
	}

	//  Purpose: trigger-node disable chain @0x60C0C0
	//  (pseudocode). Runs Helper_62E140 under Common on this
	//  node's params[0x34], then [0x30], [0x54], [0x58]
	//  (saved-callstack bail between each); when all four
	//  complete unsaved, journal marker 7 on this node and
	//  clear params[0x24].
	static void Helper_60C0C0(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		auto runStep = [&](const int off) {
			int word = (int)ParamWord(node, off);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &word);
		};
		runStep(0x34);
		if (thread && thread->HasSavedCallStack())
			return;
		runStep(0x30);
		if (thread && thread->HasSavedCallStack())
			return;
		runStep(0x54);
		if (thread && thread->HasSavedCallStack())
			return;
		runStep(0x58);
		if (thread && thread->HasSavedCallStack())
			return;
		node->_86B4B0(7);
		SetParamWord(node, 0x24, 0);
	}

	//  Purpose: trigger-node disable chain @0x60C190
	//  (pseudocode). Runs Helper_62E140 under Common on this
	//  node's params[0x44], [0x40], [0x4C], [0x48], [0x54],
	//  [0x58] (saved-callstack bail between each); when all
	//  six complete unsaved, journal marker 0xC on this
	//  node and clear params[0x38].
	static void Helper_60C190(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		auto runStep = [&](const int off) {
			int word = (int)ParamWord(node, off);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &word);
		};
		runStep(0x44);
		if (thread && thread->HasSavedCallStack())
			return;
		runStep(0x40);
		if (thread && thread->HasSavedCallStack())
			return;
		runStep(0x4C);
		if (thread && thread->HasSavedCallStack())
			return;
		runStep(0x48);
		if (thread && thread->HasSavedCallStack())
			return;
		runStep(0x54);
		if (thread && thread->HasSavedCallStack())
			return;
		runStep(0x58);
		if (thread && thread->HasSavedCallStack())
			return;
		node->_86B4B0(0xC);
		SetParamWord(node, 0x38, 0);
	}

	//  Purpose: trigger-text refresh helper @0x60C990
	//  (cdecl (thread, 0); pseudocode + objdump receivers).
	//  Twice: journal markers 0xCD/0xCE on the Cache node,
	//  poll property 0x15 (@0x869E80) on the Cache
	//  params[0x398] node, read that-index element of the
	//  Cache params[0x3B8] list (scale from
	//  GlobalScriptsArray[50] @0xA3B86C), run list op 7 on
	//  the GlobalScriptsArray[218] (@0xA3BB0C) type with
	//  buffer {out, elem, CacheParams[0x3B4]}, then
	//  TriggerScript(0x47, 0xD2, {out}) (@0x86A2B0) on the
	//  params[0x54] node (first) / params[0x58] node
	//  (second). Bails on a saved callstack. Finishes with
	//  TextBox::SetTextSlotIndex (@0x60FA50) of the extracted
	//  ((params[0x54] node word+0xD8 << 5) >> 0x15) value on
	//  the params[0x58] node, then on the params[0x54] node.
	static void Helper_60C990(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		DataType* const type50 = (DataType*)GlobalScriptsArray[50];
		DataType* const type218 = (DataType*)GlobalScriptsArray[218];
		//  Purpose: element word of the Cache params+0x3B8 list
		//  (the dict key string pointer). Native reads the three-level
		//  chain [[word+4]+4] + elemSize*index*4, but the port's
		//  list(entity) DataType stores a std::vector<char>* directly
		//  (ListType::ReturnNew; character_player_ai ListStorageElemWord
		//  precedent). Decode with the port representation; a bogus
		//  element used as a char* key crashed DictType op7 after
		//  the MM092 load (observed SIGSEGV at DictType.cpp:388).
		auto listElem50 = [&](const uint32_t listWord, const int index) -> uint32_t {
			if (!listWord || !type50 || listWord < 0x1000000 || index < 0)
				return 0;
			const int stride = *(const int*)((const char*)type50 + 0x24);
			if (stride <= 0)
				return 0;
			auto* list = reinterpret_cast<const std::vector<char>*>((uintptr_t)listWord);
			if (((size_t)index + 1) * (size_t)stride * 4 > list->size())
				return 0;
			return *(const uint32_t*)(list->data() + (size_t)index * (size_t)stride * 4);
		};
		auto cacheBlock = [&]() -> uint32_t {
			const uint32_t cache2D8 = ParamWord(CacheScriptNode, 0x2D8);
			const uint32_t cache3B4 = ParamWord(CacheScriptNode, 0x3B4);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xCD);
			const uint32_t list3B8 = ParamWord(CacheScriptNode, 0x3B8);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xCE);
			uint32_t poll15 = 0;
			PollEntityProp_869E80(ParamNode(CacheScriptNode, 0x398), 0x15, poll15);
			const uint32_t elem = listElem50(list3B8, (int)poll15);
			//  Port DictType ops take an array of pointers to the
			//  arguments ({out, key, dict}); the former call passed
			//  the values directly, so op7 dereferenced the key word
			//  itself as a char** and crashed after the MM092 load.
			uint32_t outWord = 0;
			uint32_t elemWord = elem;
			uint32_t dictWord = cache3B4;
			int* pp[3] = { (int*)&outWord, (int*)&elemWord, (int*)&dictWord };
			if (type218)
				type218->PerformOperation(7, pp);
			return outWord;
		};
		{
			const uint32_t first = cacheBlock();
			uint32_t trigBuf[1] = { first };
			if (Node* const target54 = ParamNode(node, 0x54))
				target54->TriggerScript(0x47, 0xD2, (const uint8_t*)trigBuf);
		}
		if (thread && thread->HasSavedCallStack())
			return;
		{
			const uint32_t second = cacheBlock();
			uint32_t trigBuf[1] = { second };
			if (Node* const target58 = ParamNode(node, 0x58))
				target58->TriggerScript(0x47, 0xD2, (const uint8_t*)trigBuf);
		}
		if (thread && thread->HasSavedCallStack())
			return;
		{
			const uint32_t word54 = ParamWord(node, 0x54);
			const uint32_t rawD8 = word54 ? *(const uint32_t*)((const char*)(uintptr_t)word54 + 0xD8) : 0;
			const int slotIndex = (int)((int32_t)(rawD8 << 5) >> 0x15);
			if (Node* const target58 = ParamNode(node, 0x58))
				((TextBox*)target58)->SetTextSlotIndex(slotIndex);
			if (Node* const target54 = ParamNode(node, 0x54))
				((TextBox*)target54)->SetTextSlotIndex(slotIndex);
		}
	}

	//  Purpose: trigger enable chain @0x60D630
	//  (pseudocode). Journals marker 7 on this node, sets
	//  params[0x24] = 1, runs Helper_62E110 on
	//  params[0x34] (under Common), Helper_62E140 on
	//  params[0x34] and [0x30], then (CurrentScriptNode
	//  restored) Helper_60C990, then Helper_62E110 on
	//  params[0x54] and [0x58] -- saved-callstack bail
	//  between each step.
	static void Helper_60D630(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		node->_86B4B0(7);
		SetParamWord(node, 0x24, 1);
		auto step110 = [&](const int off) {
			int word = (int)ParamWord(node, off);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &word);
		};
		auto step140 = [&](const int off) {
			int word = (int)ParamWord(node, off);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &word);
		};
		step110(0x34);
		if (thread && thread->HasSavedCallStack())
			return;
		step140(0x34);
		if (thread && thread->HasSavedCallStack())
			return;
		step140(0x30);
		if (thread && thread->HasSavedCallStack())
			return;
		ScriptThread::CurrentScriptNode = node;
		Helper_60C990(thread, 0);
		if (thread && thread->HasSavedCallStack())
			return;
		step110(0x54);
		if (thread && thread->HasSavedCallStack())
			return;
		step110(0x58);
	}

	//  Purpose: trigger enable chain @0x60D740
	//  (pseudocode + objdump receiver). Polls IsDisabled
	//  (@0x88C8D0) on the params[0x54] node; when disabled:
	//  Helper_60C990 (CurrentScriptNode restored), then
	//  Helper_62E110 on params[0x54] and [0x58] under
	//  Common (saved-callstack bail between).
	static void Helper_60D740(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t disabledWord = 0;
		if (Node* const target54 = ParamNode(node, 0x54))
			target54->IsDisabled((bool*)&disabledWord);
		if (disabledWord == 0)
			return;
		ScriptThread::CurrentScriptNode = node;
		Helper_60C990(thread, 0);
		if (thread && thread->HasSavedCallStack())
			return;
		auto step110 = [&](const int off) {
			int word = (int)ParamWord(node, off);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &word);
		};
		step110(0x54);
		if (thread && thread->HasSavedCallStack())
			return;
		step110(0x58);
	}

	//  Purpose: trigger disable/reset chain @0x60D7D0
	//  (cdecl (thread, slot); pseudocode). Bail at once
	//  when the Common84->params[0x48] node's params[0x6C]
	//  is 0x2C/0x2F/0x30. Journal marker 0xC, params[0x38]
	//  = 1. When *slot == 0: Helper_62E140 under Common on
	//  params[0x44]/[0x40]/[0x54]/[0x58], then the shared
	//  tail with params[0x4C]. Else: Helper_62E110 on
	//  params[0x44], Helper_62E140 on [0x48]/[0x4C]/
	//  [0x44]/[0x40], Helper_60C990 (restored), Helper_
	//  62E110 on [0x54], tail with params[0x58]. Tail:
	//  Helper_62E110 under Common on the carried word.
	//  Saved-callstack bail between each step.
	static void Helper_60D7D0(ScriptThread* thread, int* slot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !slot)
			return;
		{
			const uint32_t word6C = ParamWord(ParamNode(ParamNode(CommonScriptNode, 0x84), 0x48), 0x6C);
			if (word6C == 0x2C || word6C == 0x2F || word6C == 0x30)
				return;
		}
		node->_86B4B0(0xC);
		SetParamWord(node, 0x38, 1);
		auto step110 = [&](int& word) {
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &word);
		};
		auto step140 = [&](int& word) {
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &word);
		};
		auto saved = [&]() { return thread && thread->HasSavedCallStack(); };
		int word = (int)ParamWord(node, 0x44);
		if (*slot == 0)
		{
			step140(word);
			if (saved())
				return;
			word = (int)ParamWord(node, 0x40);
			step140(word);
			if (saved())
				return;
			word = (int)ParamWord(node, 0x54);
			step140(word);
			if (saved())
				return;
			word = (int)ParamWord(node, 0x58);
			step140(word);
			if (saved())
				return;
			word = (int)ParamWord(node, 0x4C);
		}
		else
		{
			step110(word);
			if (saved())
				return;
			word = (int)ParamWord(node, 0x48);
			step140(word);
			if (saved())
				return;
			word = (int)ParamWord(node, 0x4C);
			step140(word);
			if (saved())
				return;
			word = (int)ParamWord(node, 0x44);
			step140(word);
			if (saved())
				return;
			word = (int)ParamWord(node, 0x40);
			step140(word);
			if (saved())
				return;
			ScriptThread::CurrentScriptNode = node;
			Helper_60C990(thread, 0);
			if (saved())
				return;
			word = (int)ParamWord(node, 0x54);
			step110(word);
			if (saved())
				return;
			word = (int)ParamWord(node, 0x58);
		}
		step110(word);
	}

	//  Purpose: vehicle-trigger gather helper @0x60C470
	//  (cdecl (thread, slot); REA pseudocode + objdump
	//  receivers). Builds two fresh lists (ReturnNew
	//  @0x4C8A50 on the GlobalScriptsArray[65] type), sends
	//  -8 {Common84->8C word} to the Common params[0x84]
	//  node's params[0x8C] node; the body runs when the
	//  send buffer word is 0 or that node's params[0x20]
	//  is outside {1, 3, 4}. Walks this node's
	//  params[0x08] list (marker 0 per element): an element
	//  whose GetName (@0x48C3E0) tSTRING-matches
	//  "UseVehicleTrigger" or "UseVehicleTriggerAlternative"
	//  (tSTRING op 2, result 0 = match) is appended to the
	//  second list (op 9); else, when it HasPropertyId
	//  (@0x86A130) the Cache params[0x180] word and polls
	//  property 2 (@0x869E80) == 1, it is appended to the
	//  first list when list op 7 finds it absent. Then,
	//  when property 4 on the params[0x1C] node polls 0:
	//  walk *slot == 0 ? first list : second list, polling
	//  properties 0x618/0x619 (@0x86A6A0) on the
	//  params[0x1C] node; when 0x618 < 0x619 (floats) and
	//  Cache params[0x848] == 0, TriggerGlobalScript
	//  (0x20B, {parent word}) on the element (saved bail
	//  to exit). Finally clear both lists (op 3) and
	//  Delete them (@0x8718D0).
	static void Helper_60C470(ScriptThread* thread, int* slot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		auto listCount = [&](const uint32_t listWord) -> int {
			if (!listWord || !listType)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
			if (scale <= 0)
				return 0;
			return (int)(*(const int32_t*)(uintptr_t)(listWord + 8) / scale);
		};
		auto listElem = [&](const uint32_t listWord, const int index) -> uint32_t {
			if (!listWord || !listType)
				return 0;
			const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
			if (!mid)
				return 0;
			const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
			if (!base)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
			return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
		};
		uint32_t listA = 0;
		uint32_t listB = 0;
		if (listType)
		{
			listType->ReturnNew((char*)&listA);
			listType->ReturnNew((char*)&listB);
		}
		Node* const common84_8C = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x8C);
		uint32_t sendBuf[1] = { 0 };
		SendScript(common84_8C, -8, sendBuf);
		const uint32_t word20 = ParamWord(common84_8C, 0x20);
		if (!(sendBuf[0] == 0 || (word20 != 1 && word20 != 3 && word20 != 4)))
		{
			if (listType)
			{
				listType->Delete((char*)&listA);
				listType->Delete((char*)&listB);
			}
			return;
		}
		Node* const parent = node->m_Parent;
		for (int idx = -1;;)
		{
			node->_86B4B0(0);
			++idx;
			const uint32_t elemWord = listElem(ParamWord(node, 0x08), idx);
			if (idx >= listCount(ParamWord(node, 0x08)))
				break;
			Node* const elemNode = (Node*)(uintptr_t)elemWord;
			const char* const elemName = elemNode ? elemNode->GetName() : "";
			int strBufA[2] = { (int)(uintptr_t)elemName, (int)(uintptr_t)"UseVehicleTrigger" };
			if (tSTRING)
				tSTRING->PerformOperation(2, strBufA);
			const char* const elemNameB = elemNode ? elemNode->GetName() : "";
			int strBufB[2] = { (int)(uintptr_t)elemNameB, (int)(uintptr_t)"UseVehicleTriggerAlternative" };
			if (tSTRING)
				tSTRING->PerformOperation(2, strBufB);
			if (strBufA[0] == 0 || strBufB[0] == 0)
			{
				if (listType)
				{
					int* pp[2] = { (int*)(uintptr_t)elemWord, (int*)&listB };
					listType->PerformOperation(9, pp);
				}
			}
			else if (elemNode)
			{
				int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0x180) };
				elemNode->HasPropertyId(ga);
				if (ga[0] != 0)
				{
					uint32_t poll2 = 0;
					PollEntityProp_869E80(elemNode, 2, poll2);
					if (poll2 == 1 && listType)
					{
						int indexResult = 0;
						uint32_t elemVar = elemWord;
						uint32_t listVar = listA;
						int* pp[3] = { &indexResult, (int*)&elemVar, (int*)&listVar };
						listType->PerformOperation(7, pp);
						if (indexResult == -1)
						{
							int* pp9[2] = { (int*)(uintptr_t)elemWord, (int*)&listA };
							listType->PerformOperation(9, pp9);
						}
					}
				}
			}
		}
		uint32_t poll4 = 0;
		PollEntityProp_869E80(ParamNode(node, 0x1C), 4, poll4);
		if (poll4 == 0)
		{
			auto scanList = [&](const uint32_t listWord) -> bool {
				const int count = listCount(listWord);
				for (int i = 0; i < count; ++i)
				{
					const uint32_t elemWord = listElem(listWord, i);
					Node* const elemNode = (Node*)(uintptr_t)elemWord;
					uint32_t poll618 = 0;
					uint32_t poll619 = 0;
					if (Node* const target1C = ParamNode(node, 0x1C))
					{
						target1C->GetScriptEntityPropertyValue(0x618, (uint8_t*)&poll618);
						target1C->GetScriptEntityPropertyValue(0x619, (uint8_t*)&poll619);
					}
					float f618, f619;
					std::memcpy(&f618, &poll618, sizeof(f618));
					std::memcpy(&f619, &poll619, sizeof(f619));
					if (f618 < f619 && ParamWord(CacheScriptNode, 0x848) == 0)
					{
						uint32_t buf[1] = { (uint32_t)(uintptr_t)parent };
						if (elemNode)
							elemNode->TriggerGlobalScript(0x20B, buf);
						if (thread && thread->HasSavedCallStack())
							return false;
					}
				}
				return true;
			};
			bool completed = true;
			if (slot && *slot == 0)
				completed = scanList(listA);
			else
				completed = scanList(listB);
			if (!completed)
			{
				if (listType)
				{
					listType->Delete((char*)&listA);
					listType->Delete((char*)&listB);
				}
				return;
			}
		}
		if (listType)
		{
			{
				int* pp[1] = { (int*)&listA };
				listType->PerformOperation(3, pp);
			}
			{
				int* pp[1] = { (int*)&listB };
				listType->PerformOperation(3, pp);
			}
			listType->Delete((char*)&listA);
			listType->Delete((char*)&listB);
		}
	}

	//  Purpose: trigger prompt setup helper @0x60CB50
	//  (cdecl (thread, 0); REA pseudocode + objdump
	//  receivers). Copies parent params[0x58]/[0x48] into
	//  params[0x1C]/[0x20] (markers 5/6), clears
	//  params[0x10] (marker 2), then resolves eight scene
	//  sprites via GetScene (@0x88C570) + FindNode_Impl
	//  (@0x88EB60) -- Use_Button_Up/Down, Use_Vehicle_Button_
	//  Up/Down, LockedButton_Up_Pc/Down_Pc, PC_Use_TB,
	//  PC_Use_TB_BG -- into params[0x30]/[0x34]/[0x40]/
	//  [0x44]/[0x48]/[0x4C]/[0x54]/[0x58] with markers
	//  0xA/0xB/0xE/0xF/0x10/0x11/0x13/0x14 (saved bail
	//  between each). Styles params[0x54]: SetSpriteSize
	//  {Cache[0x80], 36, 0, 0}, SetPos {0, 120, 0, 0},
	//  SetHorizontalAlignment(2), SetTextScale
	//  {0.66, 0.66, 1, 0}, TriggerScript(0x48, 0xD3,
	//  {Cache[0x2E0]}), SetTextSlotIndex(0x57), SetTextColor
	//  from Common [0x1C8..0x1D0], CallPropertySetter(0x28,
	//  {1.0}). Copies its sprite size to params[0x58]
	//  (SetSpriteSize), its position +1/+1 to params[0x58]
	//  (SetPos), alignment and text scale across, then
	//  TriggerScript on params[0x58], SetTextSlotIndex of
	//  the extracted params[0x54]+0xD8 value, zero text
	//  color, poll/set property 0x28 across, Helper_62E140
	//  on params[0x54]/[0x58] under Common. Sizes
	//  params[0x30] to {36, 36} and centers it and
	//  params[0x34] at {Cache[0x80]*0.5 - size.x*0.5,
	//  (Cache[0x98]+45) - size.y*0.5, 0, 0} (GetSpriteSize
	//  @0x5422D0 / SetPos @0x88D6C0), then copies
	//  size/position from [0x30] to [0x40] and [0x48] and
	//  position from [0x34] to [0x44] and [0x4C]. Any saved
	//  callstack bails to the @0x4778D0 ReleaseMemory(0,0,0)
	//  tail (also the normal exit).
	static void Helper_60CB50(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		auto paramFloat = [&](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto bail = [&]() { return thread && thread->HasSavedCallStack(); };
		Node* const parent = node->m_Parent;
		{
			const uint32_t word58 = ParamWord(parent, 0x58);
			node->_86B4B0(5);
			SetParamWord(node, 0x1C, word58);
		}
		{
			const uint32_t word48 = ParamWord(parent, 0x48);
			node->_86B4B0(6);
			SetParamWord(node, 0x20, word48);
		}
		node->_86B4B0(2);
		SetParamWord(node, 0x10, 0);
		auto findOnScene = [&](const char* name) -> uint32_t {
			Entity* scene = node->GetScene();
			int findArgs[2] = { 0, (int)(uintptr_t)name };
			if (scene)
				((Node*)scene)->FindNode_Impl(findArgs);
			return (uint32_t)findArgs[0];
		};
		struct FindStore { const char* name; uint32_t marker; int off; };
		const FindStore finds[] = {
			{ "Use_Button_Up", 0xA, 0x30 },
			{ "Use_Button_Down", 0xB, 0x34 },
			{ "Use_Vehicle_Button_Up", 0xE, 0x40 },
			{ "Use_Vehicle_Button_Down", 0xF, 0x44 },
			{ "LockedButton_Up_Pc", 0x10, 0x48 },
			{ "LockedButton_Down_Pc", 0x11, 0x4C },
			{ "PC_Use_TB", 0x13, 0x54 },
			{ "PC_Use_TB_BG", 0x14, 0x58 },
		};
		for (const FindStore& f : finds)
		{
			const uint32_t found = findOnScene(f.name);
			node->_86B4B0(f.marker);
			SetParamWord(node, f.off, found);
			if (bail())
				goto ReleaseTail;
		}
		{
			Node* const node54 = ParamNode(node, 0x54);
			Sprite* const sprite54 = (Sprite*)node54;
			TextBox* const text54 = (TextBox*)node54;
			if (sprite54)
			{
				Vector4f vec;
				vec.x = paramFloat(CacheScriptNode, 0x80);
				vec.y = 36.0f;
				vec.z = 0.0f;
				vec.a = 0.0f;
				sprite54->SetSpriteSize(vec);
				vec.x = 0.0f;
				vec.y = 120.0f;
				vec.z = 0.0f;
				vec.a = 0.0f;
				node54->SetPos(vec);
			}
			if (text54)
				text54->SetHorizontalAlignment((eHorizontalAlign)2);
			if (text54)
			{
				const float scaleVec[4] = { 0.66f, 0.66f, 1.0f, 0.0f };
				text54->SetTextScale(scaleVec);
			}
			if (node54)
			{
				uint32_t trigBuf[1] = { ParamWord(CacheScriptNode, 0x2E0) };
				node54->TriggerScript(0x48, 0xD3, (const uint8_t*)trigBuf);
			}
		}
		if (bail())
			goto ReleaseTail;
		{
			Node* const node54 = ParamNode(node, 0x54);
			Node* const node58 = ParamNode(node, 0x58);
			TextBox* const text54 = (TextBox*)node54;
			TextBox* const text58 = (TextBox*)node58;
			Sprite* const sprite54 = (Sprite*)node54;
			Sprite* const sprite58 = (Sprite*)node58;
			if (text54)
				text54->SetTextSlotIndex(0x57);
			if (text54)
			{
				ColorRGB color(paramFloat(CommonScriptNode, 0x1C8),
				               paramFloat(CommonScriptNode, 0x1CC),
				               paramFloat(CommonScriptNode, 0x1D0), 0.0f);
				text54->SetTextColor(color);
			}
			if (node54)
			{
				float one = 1.0f;
				node54->CallPropertySetter(0x28, &one);
			}
			Vector4f sizeVec;
			if (sprite54)
			{
				sprite54->GetSpriteSize(sizeVec);
				Vector4f copyVec;
				copyVec.x = sizeVec.x;
				copyVec.y = sizeVec.y;
				copyVec.z = sizeVec.z;
				copyVec.a = 0.0f;
				if (sprite58)
					sprite58->SetSpriteSize(copyVec);
			}
			Vector4f posVec;
			if (node54)
			{
				node54->GetPos(posVec);
				Vector4f shifted;
				shifted.x = posVec.x + 1.0f;
				shifted.y = posVec.y + 1.0f;
				shifted.z = posVec.z;
				shifted.a = 0.0f;
				if (node58)
					node58->SetPos(shifted);
			}
			if (text54 && text58)
			{
				const eHorizontalAlign align = text54->GetHorizontalAlignment();
				text58->SetHorizontalAlignment(align);
			}
			if (text54 && text58)
			{
				Vector4f scaleVec;
				text54->GetTextScale(scaleVec);
				text58->SetTextScale((const float*)&scaleVec);
			}
			if (node58)
			{
				uint32_t trigBuf[1] = { ParamWord(CacheScriptNode, 0x2E0) };
				node58->TriggerScript(0x48, 0xD3, (const uint8_t*)trigBuf);
			}
			if (bail())
				goto ReleaseTail;
			if (text58)
			{
				const uint32_t word54 = ParamWord(node, 0x54);
				const uint32_t rawD8 = word54 ? *(const uint32_t*)((const char*)(uintptr_t)word54 + 0xD8) : 0;
				text58->SetTextSlotIndex((int)((int32_t)(rawD8 << 5) >> 0x15));
			}
			if (text58)
			{
				ColorRGB zeroColor(0.0f, 0.0f, 0.0f, 0.0f);
				text58->SetTextColor(zeroColor);
			}
			{
				uint32_t poll28 = 0;
				if (node54)
					node54->GetScriptEntityPropertyValue(0x28, (uint8_t*)&poll28);
				if (node58)
					node58->CallPropertySetter(0x28, &poll28);
			}
			{
				int word = (int)ParamWord(node, 0x54);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &word);
			}
			if (bail())
				goto ReleaseTail;
			{
				int word = (int)ParamWord(node, 0x58);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &word);
			}
			if (bail())
				goto ReleaseTail;
		}
		{
			Node* const node30 = ParamNode(node, 0x30);
			Node* const node34 = ParamNode(node, 0x34);
			Sprite* const sprite30 = (Sprite*)node30;
			if (sprite30)
			{
				Vector4f vec;
				vec.x = 36.0f;
				vec.y = 36.0f;
				vec.z = 0.0f;
				vec.a = 0.0f;
				sprite30->SetSpriteSize(vec);
			}
			auto centerNode = [&](Node* target, Sprite* spriteSrc) {
				if (!target || !spriteSrc)
					return;
				Vector4f sizeVec;
				spriteSrc->GetSpriteSize(sizeVec);
				Vector4f centered;
				centered.x = paramFloat(CacheScriptNode, 0x80) * 0.5f - sizeVec.x * 0.5f;
				centered.y = (paramFloat(CacheScriptNode, 0x98) + 45.0f) - sizeVec.y * 0.5f;
				centered.z = 0.0f;
				centered.a = 0.0f;
				target->SetPos(centered);
			};
			centerNode(node30, sprite30);
			centerNode(node34, (Sprite*)node34);
			auto copySizePos = [&](Node* src, Node* sizeDst, Node* posDst) {
				if (!src)
					return;
				if (sizeDst)
				{
					Vector4f sizeVec;
					((Sprite*)src)->GetSpriteSize(sizeVec);
					Vector4f copyVec;
					copyVec.x = sizeVec.x;
					copyVec.y = sizeVec.y;
					copyVec.z = sizeVec.z;
					copyVec.a = 0.0f;
					((Sprite*)sizeDst)->SetSpriteSize(copyVec);
				}
				if (posDst)
				{
					Vector4f posVec;
					src->GetPos(posVec);
					Vector4f copyPos;
					copyPos.x = posVec.x;
					copyPos.y = posVec.y;
					copyPos.z = posVec.z;
					copyPos.a = 0.0f;
					posDst->SetPos(copyPos);
				}
			};
			copySizePos(node30, ParamNode(node, 0x40), ParamNode(node, 0x40));
			copySizePos(node34, nullptr, ParamNode(node, 0x44));
			copySizePos(node30, ParamNode(node, 0x48), ParamNode(node, 0x48));
			copySizePos(node34, nullptr, ParamNode(node, 0x4C));
		}
	ReleaseTail:
		MemoryManager::ReleaseMemory(nullptr, false);
	}

	//  Purpose: park thread handler @0x60BF80 (REA
	//  pseudocode + objdump): state 0 sets state 1 and
	//  SetSleepTime(-1) (@0x48F2E0, no AdjustStackSize);
	//  states 1/2 gate pop(2) -- anything but result 1
	//  pops the callstack (@0x48E470, objdump-verified
	//  fallthrough); any other state pops the same way.
	static void Handler_60BF80(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		if (state == 0)
		{
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		if (state == 1 || state == 2)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
			}
			thread->PopFromCallstack();
			return;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: field_60 park thread handler @0x60C2D0
	//  (REA pseudocode): state 0 AdjustStackSize(2);
	//  states 1/2 gate pop(2); other states pop
	//  (StackSize -= 2, PopFromCallstack @0x48E470). Park
	//  tail: state 1, sleep flags, scene-time read,
	//  sleep-until -1. No self-push in the native body.
	static void Handler_60C2D0(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state == 0)
		{
			thread->AdjustStackSize(2);
		}
		else if (state == 1 || state == 2)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
		}
		else
		{
			popTail();
			return;
		}
		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: trampoline thread handler @0x60F260 (REA
	//  pseudocode). State 0: AdjustStackSize(2), then push
	//  Handler_60DA20 (@0x48E700, node = current stack node,
	//  script GlobalScriptsArray[358] from [0xA3BD3C]) with
	//  state 1. States 1/2 gate pop(2): pass sets state 3
	//  and SetSleepTime(-1) (@0x48F2E0). States 3/4 gate
	//  pop(4): pass falls into the same state-1+push tail.
	//  Any gate -1 (and any other state) pops the 2-word
	//  frame (StackSize -= 2, PopFromCallstack).
	static void Handler_60F260(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto pushTail = [&]() {
			thread->SetCurrentStackState(1);
			thread->PushToCallStack(&Handler_60DA20, 0, node, (void*)GlobalScriptsArray[358]);
		};
		if (state == 0)
		{
			thread->AdjustStackSize(2);
			pushTail();
			return;
		}
		if (state == 1 || state == 2)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
			thread->SetCurrentStackState(3);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		if (state == 3 || state == 4)
		{
			if (thread->HasSavedCallStack())
			{
				const int result = thread->PopFromStackAndSetCurrent(4);
				if (result == -1)
				{
					popTail();
					return;
				}
				if (result == 1)
					return;
			}
			pushTail();
			return;
		}
		popTail();
	}

	//  Purpose: collision-probe thread handler @0x60DA20
	//  (REA pseudocode + objdump receivers; Adjust(0x18)
	//  with 20 locals: slots 0/1 are GlobalScriptsArray[65]
	//  lists, 2-4 a VECTOR, 5 a TRUTH, 6/7 INTEGERs,
	//  8/9/10 ENTITYs, 11/12 INTEGERs, 13 ENTITY, 14 TRUTH,
	//  15 INTEGER, 16/17 TRUTHs, 18 INTEGER, 19-21 VECTOR,
	//  22 ENTITY, 23 INTEGER). State 0 ReturnNews slots
	//  0/1 and frame-waits at state 1. The post-switch body
	//  polls property 0xA7A on params[0x1C] (==0x1C ->
	//  state 3 frame-wait), clears slot 0 (op 3), sets
	//  slot 5 from the Cache254->0x30->0xD4/DC words and
	//  props 0x618/0x619 on the parent params[0x58] node,
	//  then (slot 5) copies positions across and probes
	//  with ResolveObjectUsingProbe (@0x88D0A0) on the
	//  parent68 params[0x1F0] node (raw +0xE8 write),
	//  SetPos on parent68 params[0x254], SetContactFilter
	//  (@0x88CD10) on the parent, walks Contacts
	//  (@0x88CD30) / GetRealNode (@0x88CF00) appending to
	//  slot 0 (op 9), then polls prop 4 into slot 10 and
	//  walks slot 0 / params[0x08] / params[0x0C] lists
	//  with op 7/op 9/op 4, HasPropertyId (@0x86A130)
	//  gates and TriggerGlobalScript 0x204/0x205/0x20A/
	//  0x20C/0x21A/0x19F, AuxQuadTreeQuery (@0x4865A0 on
	//  tBuiltin) into slot 1, polls 0x618/0x619 with
	//  Helper_60BFD0/Helper_60C050/Helper_60D630/Helper_
	//  60C190/Helper_60C0C0/Helper_60D7D0/Helper_60D740
	//  finishes, ending at state 0x23 frame-wait. Gates
	//  1..0x24 step the body; any gate -1 (the shared
	//  caseD_1c tail) Deletes both list locals, drops the
	//  0x18-word frame and pops. List ops use the repo
	//  PerformOperation conventions (op 3 clear, op 4
	//  erase, op 6 count, op 7 index, op 9 append).
	static void Handler_60DA20(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		auto slotWord = [&](const int index) -> uint32_t {
			return (uint32_t)thread->CurrentLocalSlot(index);
		};
		auto setSlotWord = [&](const int index, const uint32_t value) {
			thread->CurrentLocalSlot(index) = (int)value;
		};
		auto paramFloat = [&](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto listCount = [&](const uint32_t listWord) -> int {
			if (!listWord || !listType)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
			if (scale <= 0)
				return 0;
			return (int)(*(const int32_t*)(uintptr_t)(listWord + 8) / scale);
		};
		auto listElem = [&](const uint32_t listWord, const int index) -> uint32_t {
			if (!listWord || !listType)
				return 0;
			const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
			if (!mid)
				return 0;
			const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
			if (!base)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
			return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
		};
		auto listOp3 = [&](uint32_t listVar) {
			if (listType)
			{
				int* pp[1] = { (int*)&listVar };
				listType->PerformOperation(3, pp);
			}
		};
		auto listOp4 = [&](int indexVar, uint32_t listVar) {
			if (listType)
			{
				int* pp[2] = { &indexVar, (int*)&listVar };
				listType->PerformOperation(4, pp);
			}
		};
		auto listOp6 = [&](const uint32_t elemWord, const uint32_t listWord) -> int {
			int result = 0;
			if (listType)
			{
				uint32_t elemVar = elemWord;
				uint32_t listVar = listWord;
				int* pp[3] = { &result, (int*)&elemVar, (int*)&listVar };
				listType->PerformOperation(6, pp);
			}
			return result;
		};
		auto listOp7 = [&](const uint32_t elemWord, const uint32_t listWord) -> int {
			int result = 0;
			if (listType)
			{
				uint32_t elemVar = elemWord;
				uint32_t listVar = listWord;
				int* pp[3] = { &result, (int*)&elemVar, (int*)&listVar };
				listType->PerformOperation(7, pp);
			}
			return result;
		};
		auto listOp9 = [&](const uint32_t elemWord, uint32_t listVar) {
			if (listType)
			{
				int* pp[2] = { (int*)(uintptr_t)elemWord, (int*)&listVar };
				listType->PerformOperation(9, pp);
			}
		};
		auto popTail = [&]() {
			if (listType)
			{
				listType->Delete((char*)&thread->CurrentLocalSlot(0));
				listType->Delete((char*)&thread->CurrentLocalSlot(1));
			}
			for (int i = 0; i < 0x18; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](const int gateIndex) -> bool {
			if (!thread->HasSavedCallStack())
				return true;
			const int result = thread->PopFromStackAndSetCurrent(gateIndex);
			if (result == -1)
			{
				popTail();
				return false;
			}
			return result != 1;
		};
		auto frameWaitTail = [&]() {
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		uint32_t gateTrigBuf[2] = { 0, 0 };
		uint32_t gatePollWord = 0;
		Node* gateAuxNode = nullptr;
		Vector4f gateWorldVec;
		int gateIntBuf[1] = { 0 };
		Node* parent = node ? node->m_Parent : nullptr;
		Node* parent68_254 = nullptr;
		Vector4f posVec;
		Node* cache260 = nullptr;
		Vector4f worldVec;
		Node* slot10Node = nullptr;
		Node* slot9Node = nullptr;
		float slot10Float = 0.0f;
		Node* slot13Node = nullptr;
		Node* slot22Node = nullptr;
		int ga[2] = { 0, 0 };
		uint32_t poll3 = 0;
		int c050Buf[2] = { 0, 0 };
		bool brokeOut2 = false;
		if (state < 0 || state > 0x24)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 0: break;
		case 1:
		case 2:
			if (!gate(2))
				return;
			goto PostSwitch;
		case 3:
		case 4:
			if (!gate(4))
				return;
			goto PostSwitch;
		case 5: goto CaseD5;
		case 6: goto LabDcd7;
		case 7: goto Gate7Flow;
		case 8: goto Gate8Flow;
		case 9: goto CaseD9;
		case 0xA: goto Gate10Flow;
		case 0xB: goto Gate11Flow;
		case 0xC: goto Gate12Flow;
		case 0xD: goto Gate13Flow;
		case 0xE: goto Gate14Flow;
		case 0xF: goto Gate15Flow;
		case 0x10: goto Gate16Flow;
		case 0x11: goto Gate17Flow;
		case 0x12: goto Gate18Flow;
		case 0x13: goto Gate19Flow;
		case 0x14:
			if (!gate(0x14))
				return;
			goto LabE8c5;
		case 0x15: goto Gate21Flow;
		case 0x16:
			if (!gate(0x16))
				return;
			goto LabE930;
		case 0x17: goto Gate23Flow;
		case 0x18: goto Gate24Flow;
		case 0x19: goto Gate25Flow;
		case 0x1A: goto Gate26Flow;
		case 0x1B: goto Gate27Flow;
		case 0x1D: goto Gate29Flow;
		case 0x1E: goto Gate30Flow;
		case 0x1F: goto Gate31Flow;
		case 0x20: goto Gate32Flow;
		case 0x21: goto Gate33Flow;
		case 0x22: goto Gate34Flow;
		case 0x23:
		case 0x24:
			if (!gate(0x24))
				return;
			goto PostSwitch;
		default:
			popTail();
			return;
		}
		// State 0 body.
		thread->AdjustStackSize(0x18);
		if (listType)
		{
			listType->ReturnNew((char*)&thread->CurrentLocalSlot(0));
			listType->ReturnNew((char*)&thread->CurrentLocalSlot(1));
		}
		thread->SetCurrentStackState(1);
		frameWaitTail();
		return;
	PostSwitch:
		{
			uint32_t pollA7A = 0;
			if (Node* const target1C = ParamNode(node, 0x1C))
				target1C->GetScriptEntityPropertyValue(0xA7A, (uint8_t*)&pollA7A);
			if (pollA7A == 0x1C)
			{
				thread->SetCurrentStackState(3);
				frameWaitTail();
				return;
			}
		}
		listOp3(slotWord(0));
		{
			const uint32_t chainWord = ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x30), 0xD4);
			const float chainFloat = paramFloat(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x30), 0xDC);
			Node* const parent58 = ParamNode(parent, 0x58);
			uint32_t poll618 = 0;
			uint32_t poll619 = 0;
			if (parent58)
			{
				parent58->GetScriptEntityPropertyValue(0x618, (uint8_t*)&poll618);
				parent58->GetScriptEntityPropertyValue(0x619, (uint8_t*)&poll619);
			}
			float f618, f619;
			std::memcpy(&f618, &poll618, sizeof(f618));
			std::memcpy(&f619, &poll619, sizeof(f619));
			setSlotWord(5, (chainWord != 0 && chainFloat != 0.0f && f619 > f618) ? 1 : 0);
		}
		if (slotWord(5) != 0)
		{
			parent68_254 = ParamNode(ParamNode(parent, 0x68), 0x254);
			if (parent68_254)
			{
				parent68_254->GetPos(posVec);
				setSlotWord(2, *reinterpret_cast<const uint32_t*>(&posVec.x));
				setSlotWord(3, *reinterpret_cast<const uint32_t*>(&posVec.y));
				setSlotWord(4, *reinterpret_cast<const uint32_t*>(&posVec.z));
			}
			cache260 = ParamNode(CacheScriptNode, 0x260);
			if (cache260)
			{
				cache260->GetWorldPos(worldVec);
				int worldBuf[3] = {
					*reinterpret_cast<const int*>(&worldVec.x),
					*reinterpret_cast<const int*>(&worldVec.y),
					*reinterpret_cast<const int*>(&worldVec.z),
				};
				cache260->SetWorldPos(worldBuf);
			}
		CaseD5:
			if (!gate(5))
				return;
		}
	LabDcd7:
		{
			Node* const probeNode = ParamNode(ParamNode(parent, 0x68), 0x1F0);
			if (probeNode)
			{
				*(uint32_t*)((char*)probeNode + 0xE8) = ParamWord(CommonScriptNode, 0xD8)
					+ (uint32_t)(int32_t)paramFloat(CommonScriptNode, 0xCC);
			}
			if (!gate(6))
				return;
			Node* const parent68_1F0 = ParamNode(ParamNode(parent, 0x68), 0x1F0);
			{
				uint32_t probeBuf[3] = {
					ParamWord(CommonScriptNode, 0xCC) | ParamWord(CommonScriptNode, 0xD8),
					(uint32_t)(uintptr_t)parent68_1F0,
					0,
				};
				if (parent68_1F0)
					parent68_1F0->ResolveObjectUsingProbe((int*)probeBuf);
			}
		}
	Gate7Flow:
		if (!gate(7))
			return;
		if (slotWord(5) != 0)
		{
			parent68_254 = ParamNode(ParamNode(parent, 0x68), 0x254);
			float vec3[3] = {
				*reinterpret_cast<const float*>(slotWord(2)),
				*reinterpret_cast<const float*>(slotWord(3)),
				*reinterpret_cast<const float*>(slotWord(4)),
			};
			uint32_t setPosBuf[4] = {
				slotWord(2), slotWord(3), slotWord(4), 0,
			};
			(void)vec3;
			if (parent68_254)
			{
				Vector4f posNow;
				std::memcpy(&posNow, setPosBuf, sizeof(posNow));
				parent68_254->SetPos(posNow);
			}
		}
		{
			uint32_t filterBuf[3] = {
				ParamWord(CommonScriptNode, 0xCC),
				ParamWord(CommonScriptNode, 0xCC),
				0,
			};
			if (parent)
				parent->SetContactFilter((int*)filterBuf);
		}
	Gate8Flow:
		if (!gate(8))
			return;
		setSlotWord(6, 0);
	ContactsLoop:
		while (true)
		{
			{
				uint32_t contactsBuf[1] = { 0 };
				uint32_t countWord = 0;
				if (parent)
					parent->Contacts((int*)contactsBuf);
				countWord = contactsBuf[0];
				if ((int32_t)((int32_t)countWord - 1) < (int32_t)slotWord(6))
					break;
			}
			{
				const float indexFloat = (float)(int32_t)slotWord(6);
				uint32_t grnBuf[2] = { 0, *reinterpret_cast<const uint32_t*>(&indexFloat) };
				if (parent)
					parent->GetRealNode((int*)grnBuf);
				listOp9(grnBuf[0], slotWord(0));
			}
		CaseD9:
			if (!gate(9))
				return;
			setSlotWord(6, slotWord(6) + 1);
		}
	Gate10Flow:
		if (!gate(0xA))
			return;
		{
			Node* const probeNode = ParamNode(ParamNode(parent, 0x68), 0x1F0);
			if (probeNode)
			{
				*(uint32_t*)((char*)probeNode + 0xE8) = ParamWord(CommonScriptNode, 0xC0)
					+ (uint32_t)(int32_t)paramFloat(CommonScriptNode, 0xBC);
			}
		}
	Gate11Flow:
		if (!gate(0xB))
			return;
		{
			uint32_t poll4 = 0;
			PollEntityProp_869E80(ParamNode(node, 0x1C), 4, poll4);
			setSlotWord(10, poll4);
		}
		setSlotWord(11, 0xFFFFFFFF);
	Loop1Head:
		setSlotWord(11, slotWord(11) + 1);
		if (listCount(slotWord(0)) <= (int32_t)slotWord(11))
		{
			setSlotWord(12, 0);
			goto LabLoop2;
		}
		setSlotWord(9, listElem(slotWord(0), (int)slotWord(11)));
		if (node)
			node->_86B4B0(0);
		setSlotWord(13, slotWord(9));
		if (listOp7(slotWord(13), ParamWord(node, 0x08)) < 0)
		{
			if (node)
				node->_86B4B0(0);
			listOp9(slotWord(9), ParamWord(node, 0x0C));
			if (slotWord(10) == 0)
				goto LabTrig204;
			{
				slot10Node = (Node*)(uintptr_t)slotWord(10);
				gatePollWord = 0;
				PollEntityProp_869E80(slot10Node, 0x1C, gatePollWord);
				slot9Node = (Node*)(uintptr_t)slotWord(9);
				if (gatePollWord == 0)
				{
					slot10Float = (float)(int32_t)slotWord(10);
					gateTrigBuf[0] = (uint32_t)(uintptr_t)parent;
					gateTrigBuf[1] = *reinterpret_cast<const uint32_t*>(&slot10Float);
					if (slot9Node)
						slot9Node->TriggerGlobalScript(0x205, gateTrigBuf);
				Gate13Flow:
					if (!gate(0xD))
						return;
				}
				else
				{
					gatePollWord = 0;
					PollEntityProp_869E80(slot10Node, 5, gatePollWord);
					gateTrigBuf[0] = (uint32_t)(uintptr_t)parent;
					gateTrigBuf[1] = gatePollWord;
					if (slot9Node)
						slot9Node->TriggerGlobalScript(0x205, gateTrigBuf);
				Gate12Flow:
					if (!gate(0xC))
						return;
				}
			}
		}
		goto Loop1Head;
	Gate14Flow:
		if (!gate(0xE))
			return;
		goto Loop1Head;
	LabTrig204:
		{
			Node* const slot9Node = (Node*)(uintptr_t)slotWord(9);
			gateTrigBuf[0] = (uint32_t)(uintptr_t)parent;
			gateTrigBuf[1] = 0;
			if (slot9Node)
				slot9Node->TriggerGlobalScript(0x204, gateTrigBuf);
		}
		if (!gate(0xE))
			return;
		goto Loop1Head;
	LabLoop2:
		while (true)
		{
			if (node)
				node->_86B4B0(0);
			if (listCount(ParamWord(node, 0x08)) <= (int32_t)slotWord(12))
			{
				setSlotWord(12, 0);
				setSlotWord(14, 0);
				Node* const cache254_2C = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2C);
				if (cache254_2C)
					cache254_2C->_86B4B0(0x4A);
				SetParamWord(cache254_2C, 0x148, 0);
				if (node)
					node->_86B4B0(0);
				if (slotWord(12) < (uint32_t)listCount(ParamWord(node, 0x08)))
					goto LabE4b5;
				goto LabE5e4;
			}
			if (node)
				node->_86B4B0(0);
			setSlotWord(13, listElem(ParamWord(node, 0x08), (int)slotWord(12)));
			if (listOp7(slotWord(13), slotWord(0)) < 0)
				break;
			if (ParamWord(node, 0x10) != 0)
			{
				slot13Node = (Node*)(uintptr_t)slotWord(13);
				ga[0] = 0; ga[1] = (int)ParamWord(CacheScriptNode, 0x120);
				if (slot13Node)
					slot13Node->HasPropertyId(ga);
				if (ga[0] != 0)
				{
					gatePollWord = 0;
					PollEntityProp_869E80(slot13Node, 7, gatePollWord);
					if (gatePollWord != 0)
					{
						gateTrigBuf[0] = (uint32_t)(uintptr_t)parent;
						gateTrigBuf[1] = 0;
						if (slot13Node)
							slot13Node->TriggerGlobalScript(0x21A, gateTrigBuf);
					Gate15Flow:
						if (!gate(0xF))
							return;
					}
				}
			}
			setSlotWord(12, slotWord(12) + 1);
		}
		{
			slot13Node = (Node*)(uintptr_t)slotWord(13);
			if (slotWord(10) == 0)
			{
				gateTrigBuf[0] = (uint32_t)(uintptr_t)parent;
				gateTrigBuf[1] = 0;
				if (slot13Node)
					slot13Node->TriggerGlobalScript(0x20A, gateTrigBuf);
			Gate18Flow:
				if (!gate(0x12))
					return;
			}
			else
			{
				slot10Node = (Node*)(uintptr_t)slotWord(10);
				gatePollWord = 0;
				PollEntityProp_869E80(slot10Node, 0x1C, gatePollWord);
				if (gatePollWord == 0)
				{
					gateTrigBuf[0] = (uint32_t)(uintptr_t)parent;
					gateTrigBuf[1] = slotWord(10);
					if (slot13Node)
						slot13Node->TriggerGlobalScript(0x20C, gateTrigBuf);
				Gate17Flow:
					if (!gate(0x11))
						return;
				}
				else
				{
					gatePollWord = 0;
					PollEntityProp_869E80(slot10Node, 5, gatePollWord);
					gateTrigBuf[0] = (uint32_t)(uintptr_t)parent;
					gateTrigBuf[1] = gatePollWord;
					if (slot13Node)
						slot13Node->TriggerGlobalScript(0x20C, gateTrigBuf);
				Gate16Flow:
					if (!gate(0x10))
						return;
				}
			}
		}
		if (node)
			node->_86B4B0(0);
		listOp4((int)slotWord(12), ParamWord(node, 0x08));
		goto LabLoop2;
	LabE4b5:
		do
		{
			if (node)
				node->_86B4B0(0);
			setSlotWord(9, listElem(ParamWord(node, 0x08), (int)slotWord(12)));
			slot9Node = (Node*)(uintptr_t)slotWord(9);
			ga[0] = 0; ga[1] = (int)ParamWord(CacheScriptNode, 0x180);
			if (slot9Node)
				slot9Node->HasPropertyId(ga);
			bool brokeOut = false;
			if (ga[0] != 0)
			{
				uint32_t poll2 = 0;
				PollEntityProp_869E80(slot9Node, 2, poll2);
				if (poll2 == 1)
				{
					uint32_t poll802 = 0;
					if (slot9Node)
						slot9Node->GetScriptEntityPropertyValue(0x802, (uint8_t*)&poll802);
					if (poll802 == 0)
					{
						uint32_t bfd0Buf[2] = { 0, slotWord(9) };
						ScriptThread::CurrentScriptNode = node;
						Helper_60BFD0(thread, bfd0Buf);
						if (bfd0Buf[0] == 0)
						{
							setSlotWord(14, 1);
							Node* const cache254_2C = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2C);
							if (cache254_2C)
								cache254_2C->_86B4B0(0x4A);
							SetParamWord(cache254_2C, 0x148, 1);
							brokeOut = true;
						}
					}
					else
					{
						setSlotWord(15, 0);
					}
				}
			}
			if (brokeOut)
				break;
			setSlotWord(12, slotWord(12) + 1);
			if (node)
				node->_86B4B0(0);
		} while ((int32_t)slotWord(12) < listCount(ParamWord(node, 0x08)));
	LabE5e4:
		setSlotWord(12, 0);
		setSlotWord(16, 0);
		if (node)
			node->_86B4B0(0x12);
		SetParamWord(node, 0x50, 0);
		{
			Node* const cache254_2C = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2C);
			if (cache254_2C)
				cache254_2C->_86B4B0(0x4B);
			SetParamWord(cache254_2C, 0x14C, 0);
		}
		while (true)
		{
			if (node)
				node->_86B4B0(0);
			if ((int32_t)slotWord(12) >= listCount(ParamWord(node, 0x08)))
				break;
			if (node)
				node->_86B4B0(0);
			setSlotWord(9, listElem(ParamWord(node, 0x08), (int)slotWord(12)));
			slot9Node = (Node*)(uintptr_t)slotWord(9);
			ga[0] = 0; ga[1] = (int)ParamWord(CacheScriptNode, 0x190);
			if (slot9Node)
				slot9Node->HasPropertyId(ga);
			brokeOut2 = false;
			if (ga[0] != 0)
			{
				poll3 = 0;
				PollEntityProp_869E80(slot9Node, 3, poll3);
				if (poll3 == 1)
				{
					c050Buf[0] = 0; c050Buf[1] = (int)slotWord(9);
					ScriptThread::CurrentScriptNode = node;
					Helper_60C050(thread, c050Buf);
					setSlotWord(16, (uint32_t)c050Buf[0]);
				Gate19Flow:
					if (!gate(0x13))
						return;
					if (slotWord(16) != 0)
					{
						Node* const cache254_2C = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2C);
						if (cache254_2C)
							cache254_2C->_86B4B0(0x4B);
						SetParamWord(cache254_2C, 0x14C, 1);
						break;
					}
					if (node)
						node->_86B4B0(0x12);
					SetParamWord(node, 0x50, 1);
					brokeOut2 = true;
				}
			}
			(void)brokeOut2;
			setSlotWord(12, slotWord(12) + 1);
		}
		{
			const uint32_t word6C = ParamWord(ParamNode(node, 0x20), 0x6C);
			setSlotWord(17, (word6C == 0x2B || word6C == 0x12 || word6C == 0x11 || word6C == 0x14) ? 0 : 1);
		}
		{
			Node* const common84_8C = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x8C);
			uint32_t sendBuf[1] = { 0 };
			SendScript(common84_8C, -8, sendBuf);
			if (sendBuf[0] != 0)
			{
				const uint32_t word20 = ParamWord(common84_8C, 0x20);
				if (word20 == 1 || word20 == 3 || word20 == 4)
					setSlotWord(17, 0);
			}
		}
		if (slotWord(14) == 0 || slotWord(17) == 0)
		{
			if (ParamWord(node, 0x24) == 1)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_60C0C0(thread, 0);
			Gate22Flow:
				if (!gate(0x16))
					return;
				goto LabE930;
			}
			goto LabE930;
		}
		if (ParamWord(node, 0x24) == 0)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_60D630(thread, 0);
		Gate20Flow:
			if (!gate(0x14))
				return;
		}
	LabE8c5:
		if (ParamWord(node, 0x38) != 0)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_60C190(thread, 0);
		Gate21Flow:
			if (!gate(0x15))
				return;
			goto LabE9e8;
		}
		goto LabE9e8;
	LabE930:
		{
			if (!(slotWord(16) == 0 && ParamWord(node, 0x50) == 0))
			{
				if (slotWord(17) != 0)
				{
					if (ParamWord(node, 0x38) == 0)
					{
						gateIntBuf[0] = (int)slotWord(16);
						ScriptThread::CurrentScriptNode = node;
						Helper_60D7D0(thread, gateIntBuf);
					Gate23Flow:
						if (!gate(0x17))
							return;
						goto LabE9e8;
					}
					goto LabE9e8;
				}
			}
		}
		if (ParamWord(node, 0x38) != 0)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_60C190(thread, 0);
		Gate24Flow:
			if (!gate(0x18))
				return;
		}
	LabE9e8:
		listOp3(slotWord(0));
		setSlotWord(18, 0x800);
		{
			Node* const common84 = ParamNode(CommonScriptNode, 0x84);
			if (common84)
			{
				common84->GetWorldPos(worldVec);
				setSlotWord(19, *reinterpret_cast<const uint32_t*>(&worldVec.x));
				setSlotWord(20, *reinterpret_cast<const uint32_t*>(&worldVec.y));
				setSlotWord(21, *reinterpret_cast<const uint32_t*>(&worldVec.z));
			}
		}
	Gate25Flow:
		if (!gate(0x19))
			return;
		if (node)
			*(uint32_t*)((char*)node + 0xB4) = 0x3F800000;
		{
			ga[0] = 0; ga[1] = (int)ParamWord(CacheScriptNode, 0xE8);
			if (parent)
				parent->HasPropertyId(ga);
			if (ga[0] != 0)
			{
				gateAuxNode = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x50);
				if (gateAuxNode)
				{
					gateAuxNode->GetWorldPos(gateWorldVec);
					setSlotWord(19, *reinterpret_cast<const uint32_t*>(&gateWorldVec.x));
					const float adjustedY = gateWorldVec.y - 0.4f;
					setSlotWord(20, *reinterpret_cast<const uint32_t*>(&adjustedY));
					setSlotWord(21, *reinterpret_cast<const uint32_t*>(&gateWorldVec.z));
				}
			Gate26Flow:
				if (!gate(0x1A))
					return;
			}
		}
		if (slotWord(10) != 0)
		{
			gateAuxNode = (Node*)(uintptr_t)slotWord(10);
			if (gateAuxNode)
			{
				gateAuxNode->GetWorldPos(gateWorldVec);
				setSlotWord(19, *reinterpret_cast<const uint32_t*>(&gateWorldVec.x));
				setSlotWord(20, *reinterpret_cast<const uint32_t*>(&gateWorldVec.y));
				setSlotWord(21, *reinterpret_cast<const uint32_t*>(&gateWorldVec.z));
			}
		Gate27Flow:
			if (!gate(0x1B))
				return;
			if (node)
				*(uint32_t*)((char*)node + 0xB4) = 0x40000000;
		}
		{
			const float weight = node ? *(const float*)((const char*)node + 0xB4) : 0.0f;
			int auxBuf[7] = {
				0,
				(int)slotWord(19),
				(int)slotWord(20),
				(int)slotWord(21),
				*reinterpret_cast<const int*>(&weight),
				(int)slotWord(18),
				1,
			};
			if (tBuiltin)
				tBuiltin->AuxQuadTreeQuery(auxBuf);
			if (listType)
				listType->Delete((char*)&thread->CurrentLocalSlot(1));
			setSlotWord(1, (uint32_t)auxBuf[0]);
		}
		setSlotWord(23, 0xFFFFFFFF);
	LoopAHead:
		setSlotWord(23, slotWord(23) + 1);
		if (listCount(slotWord(1)) <= (int32_t)slotWord(23))
			goto LoopBInit;
		setSlotWord(22, listElem(slotWord(1), (int)slotWord(23)));
		if (node)
			node->_86B4B0(1);
		if (listOp6(slotWord(22), ParamWord(node, 0x0C)) == 0)
		{
			if (node)
				node->_86B4B0(1);
			listOp9(slotWord(22), ParamWord(node, 0x08));
			slot22Node = (Node*)(uintptr_t)slotWord(22);
			ga[0] = 0; ga[1] = (int)ParamWord(CacheScriptNode, 0xAC);
			if (slot22Node)
				slot22Node->HasPropertyId(ga);
			if (ga[0] == 0)
			{
				gateTrigBuf[0] = (uint32_t)(uintptr_t)parent;
				gateTrigBuf[1] = 1;
				if (slot22Node)
					slot22Node->TriggerGlobalScript(0x19F, gateTrigBuf);
			Gate28Flow:
				if (!gate(0x1E))
					return;
			}
			else
			{
				gatePollWord = 0;
				if (slot22Node)
					slot22Node->GetScriptEntityPropertyValue(0x372, (uint8_t*)&gatePollWord);
				gateTrigBuf[0] = (uint32_t)(uintptr_t)parent;
				gateTrigBuf[1] = 1;
				if (slot22Node)
					slot22Node->TriggerGlobalScript(0x19F, gateTrigBuf);
			Gate29Flow:
				if (!gate(0x1D))
					return;
			}
		}
		goto LoopAHead;
	Gate30Flow:
		goto Gate28Flow;
	LoopBInit:
		setSlotWord(12, 0);
	LoopBHead:
		if (node)
			node->_86B4B0(1);
		if ((int32_t)slotWord(12) >= listCount(ParamWord(node, 0x0C)))
			goto AfterLoops;
		if (node)
			node->_86B4B0(1);
		setSlotWord(13, listElem(ParamWord(node, 0x0C), (int)slotWord(12)));
		if (listOp7(slotWord(13), slotWord(1)) < 0)
		{
			slot13Node = (Node*)(uintptr_t)slotWord(13);
			ga[0] = 0; ga[1] = (int)ParamWord(CacheScriptNode, 0xAC);
			if (slot13Node)
				slot13Node->HasPropertyId(ga);
			if (ga[0] == 0)
			{
				gateTrigBuf[0] = (uint32_t)(uintptr_t)parent;
				gateTrigBuf[1] = 0;
				if (slot13Node)
					slot13Node->TriggerGlobalScript(0x19F, gateTrigBuf);
			Gate32Flow:
				if (!gate(0x20))
					return;
			}
			else
			{
				gatePollWord = 0;
				if (slot13Node)
					slot13Node->GetScriptEntityPropertyValue(0x372, (uint8_t*)&gatePollWord);
				gateTrigBuf[0] = (uint32_t)(uintptr_t)parent;
				gateTrigBuf[1] = 0;
				if (slot13Node)
					slot13Node->TriggerGlobalScript(0x19F, gateTrigBuf);
			Gate31Flow:
				if (!gate(0x1F))
					return;
			}
			if (node)
				node->_86B4B0(1);
			listOp4((int)slotWord(12), ParamWord(node, 0x0C));
			goto LoopBHead;
		}
		setSlotWord(12, slotWord(12) + 1);
		goto LoopBHead;
	AfterLoops:
		setSlotWord(8, 0);
		setSlotWord(9, 0);
		setSlotWord(13, 0);
		setSlotWord(22, 0);
		listOp3(slotWord(0));
		listOp3(slotWord(1));
		if (ParamWord(node, 0x24) != 0)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_60D740(thread, 0);
		Gate33Flow:
			if (!gate(0x21))
				return;
		}
		else if (ParamWord(node, 0x38) != 0)
		{
			ScriptThread::CurrentScriptNode = node;
		Gate34Flow:
			if (!gate(0x22))
				return;
		}
		thread->SetCurrentStackState(0x23);
		frameWaitTail();
	}

	//  Paired method states (native addresses in names).
	//  Native 0x60F230 (method id 0x93, thread
	//  Handler_60DA20) (objdump). Purpose:
	//  StoreMethodInformation (@0x48CDF0, a2=-1) with a null
	//  target handler and null script pointer. Decrease
	//  tail.
	static void State_60F230(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_60DA20, -1, nullptr,
		                               node,
		                               nullptr);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x60F500 (method id 0x11E, thread
	//  Handler_60BF80) (objdump). Purpose:
	//  StoreMethodInformation (@0x48CDF0, a2=-1) to
	//  Handler_60F260. Decrease tail.
	static void State_60F500(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_60BF80, -1, &Handler_60F260,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[358]);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x60F320 (method id 0x11F, thread
	//  Handler_60F260) (objdump). Purpose:
	//  StoreMethodInformation (@0x48CDF0, a2=-1) to
	//  Handler_60BF80. Decrease tail.
	static void State_60F320(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_60F260, -1, &Handler_60BF80,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[358]);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x60D5B0 (method id 0x13A, thread
	//  Handler_60C2D0) (objdump). Purpose: run
	//  Helper_60CB50(thread, 0); when no saved callstack,
	//  StoreMethodInformation (@0x48CE10, a2=0) to
	//  Handler_60BF80. Decrease tail either way.
	static void State_60D5B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_60CB50(thread, 0);
		if (!thread->HasSavedCallStack())
		{
			thread->StoreMethodInformation(&Handler_60C2D0, 0, &Handler_60BF80,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[358]);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x60C350 (method id 0x13B, thread
	//  Handler_60C2D0) (objdump). Purpose: when this
	//  node's parent word equals Common params[0x84]:
	//  journal marker 2 on this node, params[0x10] = 1.
	//  Decrease tail.
	static void State_60C350(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parent == (Node*)(uintptr_t)ParamWord(CommonScriptNode, 0x84))
		{
			node->_86B4B0(2);
			SetParamWord(node, 0x10, 1);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x60F380 (method id 0x13C, thread
	//  Handler_60C2D0) (objdump). Purpose: journal 0;
	//  slot 0 = count(params[0x08] list); journal 1;
	//  slot 1 = count(params[0x0C] list); journal 0;
	//  Helper_62F310 {params[0x08] word, 0} under Common;
	//  journal 0; Delete the old params[0x08] list
	//  (@0x8718D0); params[0x08] = filtered clone; when no
	//  saved callstack: journal 1, Helper_62F310
	//  {params[0x0C] word, 0} under Common; journal 1;
	//  Delete the old params[0x0C] list; params[0x0C] =
	//  filtered clone; when no saved callstack: journal 0;
	//  when either list count changed from slot 0/1,
	//  StoreMethodInformation (@0x48CE10, a2=0) to
	//  Handler_60F260. Decrease tail.
	static void State_60F380(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		auto listCount = [&](const uint32_t listWord) -> int {
			if (!listWord || !listType)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
			if (scale <= 0)
				return 0;
			return (int)(*(const int32_t*)(uintptr_t)(listWord + 8) / scale);
		};
		node->_86B4B0(0);
		thread->CurrentLocalSlot(0) = listCount(ParamWord(node, 0x08));
		node->_86B4B0(1);
		thread->CurrentLocalSlot(1) = listCount(ParamWord(node, 0x0C));
		node->_86B4B0(0);
		{
			int pairBuf[2] = { (int)ParamWord(node, 0x08), 0 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62F310(thread, pairBuf);
			node->_86B4B0(0);
			if (listType)
				listType->Delete((char*)&node->m_Parameters[0x08 / sizeof(uint32_t)]);
			SetParamWord(node, 0x08, (uint32_t)pairBuf[0]);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(1);
		{
			int pairBuf[2] = { (int)ParamWord(node, 0x0C), 0 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62F310(thread, pairBuf);
			node->_86B4B0(1);
			if (listType)
				listType->Delete((char*)&node->m_Parameters[0x0C / sizeof(uint32_t)]);
			SetParamWord(node, 0x0C, (uint32_t)pairBuf[0]);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0);
		if (listCount(ParamWord(node, 0x08)) != thread->CurrentLocalSlot(0)
			|| listCount(ParamWord(node, 0x0C)) != thread->CurrentLocalSlot(1))
		{
			thread->StoreMethodInformation(&Handler_60C2D0, 0, &Handler_60F260,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[358]);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x60D610 (method id 0x1D6, thread
	//  Handler_60C2D0) (objdump). Purpose: run
	//  Helper_60C990(thread, 0). Decrease tail.
	static void State_60D610(ScriptThread* thread, void*)
	{
		Helper_60C990(thread, 0);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x60D5F0 (method id 0x4A3, thread
	//  Handler_60C2D0) (objdump). Purpose: run
	//  Helper_60C990(thread, 0). Decrease tail.
	static void State_60D5F0(ScriptThread* thread, void*)
	{
		Helper_60C990(thread, 0);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x60C390 (method id 0x518, thread
	//  Handler_60F260) (objdump). Purpose: slot 1 = -1;
	//  journal marker 0; loop over the params[0x08] list:
	//  slot 0 = element; TriggerGlobalScript(0x19F,
	//  {parent word, 0xD}) (@0x86A340) on it; when no saved
	//  callstack, journal 0 and advance. Decrease tail
	//  (call form).
	static void State_60C390(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		auto listCount = [&](const uint32_t listWord) -> int {
			if (!listWord || !listType)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
			if (scale <= 0)
				return 0;
			return (int)(*(const int32_t*)(uintptr_t)(listWord + 8) / scale);
		};
		auto listElem = [&](const uint32_t listWord, const int index) -> uint32_t {
			if (!listWord || !listType)
				return 0;
			const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
			if (!mid)
				return 0;
			const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
			if (!base)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
			return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
		};
		thread->CurrentLocalSlot(1) = -1;
		node->_86B4B0(0);
		while (true)
		{
			thread->CurrentLocalSlot(1) += 1;
			const uint32_t listWord = ParamWord(node, 0x08);
			if ((int32_t)thread->CurrentLocalSlot(1) >= listCount(listWord))
				break;
			const uint32_t elemWord = listElem(listWord, thread->CurrentLocalSlot(1));
			thread->CurrentLocalSlot(0) = (int)elemWord;
			Node* const elemNode = (Node*)(uintptr_t)elemWord;
			{
				uint32_t trigBuf[2] = { (uint32_t)(uintptr_t)node->m_Parent, 0xD };
				if (elemNode)
					elemNode->TriggerGlobalScript(0x19F, trigBuf);
			}
			if (thread->HasSavedCallStack())
				break;
			node->_86B4B0(0);
		}
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x60C930 (method id 0x59F, thread
	//  Handler_60F260) (objdump). Purpose: run
	//  Helper_60C470(thread, {0}). Decrease tail (call
	//  form).
	static void State_60C930(ScriptThread* thread, void*)
	{
		int tmp = 0;
		Helper_60C470(thread, &tmp);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x60C960 (method id 0x5A0, thread
	//  Handler_60F260) (objdump). Purpose: run
	//  Helper_60C470(thread, {1}). Decrease tail (call
	//  form).
	static void State_60C960(ScriptThread* thread, void*)
	{
		int tmp = 1;
		Helper_60C470(thread, &tmp);
		thread->DecreaseStateMessageCount();
	}
	//  Native 0x60F350 (method id 0x5A1, thread
	//  Handler_60F260) (objdump). Purpose:
	//  StoreMethodInformation (@0x48CE10, a2=0) to
	//  Handler_60DA20. Decrease tail.
	static void State_60F350(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_60F260, 0, &Handler_60DA20,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[358]);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_trigger_ctrl", "CollisionProbe", false, true);

		inst->AddMember(0x12b9, nullptr, 0);
		inst->AddMember(0x1522, nullptr, 0);
		inst->AddMember(0x12bb, nullptr, 0);
		inst->AddMember(0x1523, (char*)"false", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0x1524, (char*)"false", 0);
		inst->AddMember(0x1525, (char*)"0.150000", 0);
		inst->AddMember(0x1526, (char*)"0.000000", 0);
		inst->AddMember(0x1527, nullptr, 0);
		inst->AddMember(0x1528, nullptr, 0);
		inst->AddMember(0x1529, (char*)"false", 0);
		inst->AddMember(0x152a, (char*)"0.000000", 0);
		inst->AddMember(0x152b, nullptr, 0);
		inst->AddMember(0x152c, nullptr, 0);
		inst->AddMember(0x152d, nullptr, 0);
		inst->AddMember(0x152e, nullptr, 0);
		inst->AddMember(0x152f, nullptr, 0);
		inst->AddMember(0x1530, nullptr, 0);
		inst->AddMember(0x1531, nullptr, 0);
		//  field_60 = Handler_60C2D0 (native ctor @0x60F530
		//  store at 0x60F578).
		inst->SetField60(&Handler_60C2D0);
		inst->AddMethod(0x93, &Handler_60DA20, &State_60F230);
		inst->AddMethod(0x11E, &Handler_60BF80, &State_60F500);
		inst->AddMethod(0x11F, &Handler_60F260, &State_60F320);
		inst->AddMethod(0x13A, &Handler_60C2D0, &State_60D5B0);
		inst->AddMethod(0x13B, &Handler_60C2D0, &State_60C350);
		inst->AddMethod(0x13C, &Handler_60C2D0, &State_60F380);
		inst->AddMethod(0x1D6, &Handler_60C2D0, &State_60D610);
		inst->AddMethod(0x4A3, &Handler_60C2D0, &State_60D5F0);
		inst->AddMethod(0x518, &Handler_60F260, &State_60C390);
		inst->AddMethod(0x59F, &Handler_60F260, &State_60C930);
		inst->AddMethod(0x5A0, &Handler_60F260, &State_60C960);
		inst->AddMethod(0x5A1, &Handler_60F260, &State_60F350);
		inst->AddLocal(&Handler_60C2D0, tINTEGER);
		inst->AddLocal(&Handler_60C2D0, tINTEGER);
		inst->AddLocal(&Handler_60BF80, nullptr);
		inst->AddLocal(&Handler_60F260, tEntity);
		inst->AddLocal(&Handler_60F260, tINTEGER);
		inst->AddLocal(&Handler_60DA20, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_60DA20, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_60DA20, tVECTOR);
		inst->AddLocal(&Handler_60DA20, tTRUTH);
		inst->AddLocal(&Handler_60DA20, tINTEGER);
		inst->AddLocal(&Handler_60DA20, tINTEGER);
		inst->AddLocal(&Handler_60DA20, tEntity);
		inst->AddLocal(&Handler_60DA20, tEntity);
		inst->AddLocal(&Handler_60DA20, tEntity);
		inst->AddLocal(&Handler_60DA20, tINTEGER);
		inst->AddLocal(&Handler_60DA20, tINTEGER);
		inst->AddLocal(&Handler_60DA20, tEntity);
		inst->AddLocal(&Handler_60DA20, tTRUTH);
		inst->AddLocal(&Handler_60DA20, tINTEGER);
		inst->AddLocal(&Handler_60DA20, tTRUTH);
		inst->AddLocal(&Handler_60DA20, tTRUTH);
		inst->AddLocal(&Handler_60DA20, tINTEGER);
		inst->AddLocal(&Handler_60DA20, tVECTOR);
		inst->AddLocal(&Handler_60DA20, tEntity);
		inst->AddLocal(&Handler_60DA20, tINTEGER);

		inst->CalculateSize();

		return inst;
	};
};

character_trigger_ctrl::Create();
